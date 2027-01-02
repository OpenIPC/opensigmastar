#include <linux/string.h>
#include "../pub/mi_venc_wrapper.h"
#include "common/mi_common_modparam.h"
#include "venc_init.h"
#include "../../../../sys/hal_common/hal_cmdq_internal.h"
#include "../../hal/common/inc/hal_math.h"
#include "../../hal/common/inc/hal_vcodec_common.h"
#include "../../hal/iford/venc/inc/hal_venc_rc.h"
#include "../../hal/iford/venc/sstar_v5/venc/inc/hal_venc_ops.h"
#include "cam_os_wrapper.h"
#include "inc/drv_venc50_common.h"
#include "inc/drv_venc_ctx.h"
#include "inc/drv_venc_dev.h"
#include "inc/drv_venc_dev_resource.h"
#include "inc/drv_venc_ramlog.h"

static void _VencWrapperIsrProcess(int32 s32Irq, void *pPriv);

#define VENC_FILE_NAME "mi_venc_wrapper.c"

#define VENC_MIN_WIDTH            114
#define VENC_MIN_HEIGHT           114
#define VENC_MAX_WIDTH_26X        2560
#define VENC_MAX_HEIGHT_26X       1440
#define VENC_REGISTER_NUM         0x20f
#define VENC_USER_DATA_MAX_LEN    1024
#define VENC_USER_DATA_MAX_CNT    1
#define VENC_USER_DATA_BUF_SIZE   0x620
#define VENC_ROI_NUM              16
#define VENC_CMDQ_WAIT_REG        0x162874
#define VENC_CMDQ_WAIT_VALUE      0xc3d9
#define VENC_CMDQ_BASE_MAX        0xfffff
#define VENC_CMDQ_BUF_LEN         0x400
#define VENC_CMDQ_BUF_LEN_FILTER  0x1800
#define VENC_REENC_NUM            4
#define VENC_REENC_REG_SIZE       0x2000
#define VENC_REENC_DUMP_SIZE      0x1000
#define VENC_REENC_RISCV_SIZE     0x200
#define VENC_REC_FULL_NONE        0x3ff
#define VENC_IMI_ENTROPY_SIZE     0xcc00
#define VENC_IMI_BS_SIZE          0x2000
#define VENC_IMI_LF0_SIZE         0x2800
#define VENC_IMI_LF1_SIZE         0x2800
#define VENC_IMI_LF2_SIZE         0x1400
#define VENC_IMI_LF3_SIZE         0x5000
#define VENC_IMI_LF4_SIZE         0x2000
#define VENC_IMI_LF5_SIZE         0x4000
#define VENC_IMI_BS_OFFSET        (VENC_IMI_ENTROPY_SIZE)
#define VENC_IMI_LF0_OFFSET       (VENC_IMI_BS_OFFSET + VENC_IMI_BS_SIZE)
#define VENC_IMI_LF1_OFFSET       (VENC_IMI_LF0_OFFSET + VENC_IMI_LF0_SIZE)
#define VENC_IMI_LF2_OFFSET       (VENC_IMI_LF1_OFFSET + VENC_IMI_LF1_SIZE)
#define VENC_IMI_LF3_OFFSET       (VENC_IMI_LF2_OFFSET + VENC_IMI_LF2_SIZE)
#define VENC_IMI_LF4_OFFSET       (VENC_IMI_LF3_OFFSET + VENC_IMI_LF3_SIZE)
#define VENC_IMI_LF5_OFFSET       (VENC_IMI_LF4_OFFSET + VENC_IMI_LF4_SIZE)
#define VENC_IMI_SIZE             (VENC_IMI_LF5_OFFSET + VENC_IMI_LF5_SIZE)
#define VENC_REC_Y_RATIO_MIN      90
#define VENC_REC_Y_RATIO_MAX      100
#define VENC_REC_Y_RATIO_DEFAULT  98
#define VENC_REC_UV_RATIO_MIN     60
#define VENC_REC_UV_RATIO_MAX     100
#define VENC_REC_UV_RATIO_DEFAULT 60
#define VENC_VUI_UNITS_IN_TICK    1001
#define VENC_CFG_PATH_LEN         128

#define VENC_MIN(a, b)      ((a) < (b) ? (a) : (b))
#define VENC_ALIGN_UP(v, a) ((((v) + (a)-1) / (a)) * (a))
#define VENC_ALIGN16(v)     (((v) + 15) & ~15)
#define VENC_MAP_SIZE(cnt)  (((uint32)(cnt) + 127) & 0x1ffff80)

#define VENC_FLUSH(pfnFlush, pVirtAddr, u32Size)  \
    do                                            \
    {                                             \
        if ((pfnFlush) != NULL)                   \
        {                                         \
            (pfnFlush)((pVirtAddr), (u32Size));   \
        }                                         \
        else                                      \
        {                                         \
            CamOsMemFlush((pVirtAddr), (u32Size)); \
        }                                         \
    } while (0)

#define VENC_CLEAN_BUF(pfnFlush, stBuf)                         \
    do                                                          \
    {                                                           \
        CamOsMemset((stBuf).pVirtAddr, 0, (stBuf).u32Size);     \
        VENC_FLUSH(pfnFlush, (stBuf).pVirtAddr, (stBuf).u32Size); \
    } while (0)

uint32 g_u32CustAvcSps;
uint16 g_u16FullRangRoiQpMap;
uint32 g_u32ScdnMode = 32;
uint16 g_u16VenMiuPChn = 8;

int g_s32VencHandshakeEnable = -1;

uint16 g_u16BwLv = 9;

uint16 g_u16MaxFrameSizeRatio = 18;

static uint64 _DrvVencTimespecDiffNs(CamOsTimespec_t *pstStart, CamOsTimespec_t *pstStop)
{
    return (pstStop->nSec - pstStart->nSec) * 1000000000LL + pstStop->nNanoSec - pstStart->nNanoSec;
}

void MI_VENC_Wrapper_SetModParam(void)
{
    uint16 u16TempValue = 0;

    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC","VencHandshakeEnable",6,&g_s32VencHandshakeEnable);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC","VenBwLv",1,&g_u16BwLv);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC","CUST_AVC_SPS",2,&g_u32CustAvcSps);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC","SCDN_MODE",2,&g_u32ScdnMode);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC","FullRangRoiQpMap",1,&g_u16FullRangRoiQpMap);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC","MaxFrameSizeRatio",1,&g_u16MaxFrameSizeRatio);
    u16TempValue = 0;
    if (0x91 < g_u16MaxFrameSizeRatio - 5U)
        g_u16MaxFrameSizeRatio = 0x12;
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC","VenMiuPChn",1,&u16TempValue);
    if (u16TempValue - 1U < 8)
        g_u16VenMiuPChn = u16TempValue;
    return;
}

static uint8 _DrvVencCheckMheDisable(void)
{
    return 0;
}

static uint8 _DrvVencCheckMfeDisable(void)
{
    return 0;
}

static void _VencWrapperIsrProcess(int32 s32Irq, void *pPriv)
{
    ST_HalVencIsrStatus stStatus_00;
    E_CODEC_RET EVar1;
    u32 uVar2;
    void *pvVar3;
    ST_HalVencIsrStatus stIsrStatus;
    MI_VENC_IMPL_Status_t stStatus;
    ST_DrvVencDev *pstDrvVencDev = pPriv;

    CamOsMemset(&stIsrStatus,0,0x20);
    if (((pstDrvVencDev != NULL) && (EVar1 = HalVencIsrHandlerPartA(pstDrvVencDev->pstVencIos,&stIsrStatus), EVar1 == E_CODEC_RET_SUCCESS) ) && (pstDrvVencDev->u32DevIsrCnt = pstDrvVencDev->u32DevIsrCnt + 1, pstDrvVencDev->pIsrCB != NULL))
    {
        switch (stIsrStatus.eCodecStatus)
        {
            case CODEC_STATE_DONE:
                stStatus.eIrqSts = E_MI_VENC_IMPL_FRM_DONE;
                pstDrvVencDev->u32DevDoneIsrCnt = pstDrvVencDev->u32DevDoneIsrCnt + 1;
                break;
            case CODEC_STATE_HW_TIMEOUT:
                stStatus.eIrqSts = E_MI_VENC_IMPL_HW_TIMEOUT;
                pstDrvVencDev->pHwTimeoutInst = pstDrvVencDev->pContext[stIsrStatus.u32InstId];
                break;
            case CODEC_STATE_BSBUF_EMPTY:
            case CODEC_STATE_SLICE_DONE:
                if (stIsrStatus.eCodecStatus != CODEC_STATE_SLICE_DONE)
                {
                    stStatus.eIrqSts = E_MI_VENC_IMPL_BUF_RDY_UNDER_RUN;
                }
                else
                    stStatus.eIrqSts = E_MI_VENC_IMPL_SLICE_DONE;
                pvVar3 = pstDrvVencDev->pContext[stIsrStatus.u32InstId];
                *(u32 *)((int)pvVar3 + 0x14) = 3;
                if (stIsrStatus.eCodecStatus == CODEC_STATE_SLICE_DONE)
                    pstDrvVencDev->s8SliceDoneCtxId = (int8)stIsrStatus.u32InstId;
                uVar2 = 0;
                if (*(s8 *)((int)pvVar3 + 0x1c05) == 1)
                    uVar2 = (u32)*(u16 *)((int)pvVar3 + 0x1c22);
                stStatus.phyCurrInBuf = stIsrStatus.u64CurrInBuf;
                stStatus.u32CurrOutBufSize = uVar2 + (stIsrStatus.u32CurrOutBufSize >> 3);
                stStatus.phyCurrOutBuf = stIsrStatus.u64CurrOutBuf;
                if (*(s8 *)((int)pvVar3 + 0x1c05) == 1)
                {
                    *(u32 *)&stStatus.phyCurrOutBuf = (u32)stIsrStatus.u64CurrOutBuf - *(u16 *)((int)pvVar3 + 0x1c22);
                    *(u32 *)((char *)&stStatus.phyCurrOutBuf + 4) = *(u32 *)((char *)&stIsrStatus.u64CurrOutBuf + 4) - (u32)((u32)stIsrStatus.u64CurrOutBuf < *(u16 *)((int)pvVar3 + 0x1c22));
                }
                stStatus.pstTaskInfo = *(void **)((int)pvVar3 + 0x23dc);
                *(int *)((int)pvVar3 + 0x23c0) = *(int *)((int)pvVar3 + 0x23c0) + 1;
                *(uint32 *)((int)pvVar3 + 0x1f14) = *(int *)((int)pvVar3 + 0x1f14) + stIsrStatus.u32CurrOutBufSize;
                *(u8 *)((int)pvVar3 + 0x1c05) = 0;
                break;
            default:
                stStatus.eIrqSts = E_MI_VENC_IMPL_OTHERS;
                VenLogE("%s %d. error isr status %d, chn id %d, dev id %d\n","mi_venc_wrapper.c",0xd1, stIsrStatus.eCodecStatus,stIsrStatus.u32InstId,pstDrvVencDev->u32DevId);
                return;
            case CODEC_STATE_DROP_FRAME:
                stStatus.eIrqSts = E_MI_VENC_IMPL_RING_DROP;
                break;
            case CODEC_STATE_RE_ENCODE:
                pvVar3 = pstDrvVencDev->pContext[stIsrStatus.u32InstId];
                uVar2 = 0;
                if (*(s8 *)((int)pvVar3 + 0x1c05) == 1)
                    uVar2 = (u32)*(u16 *)((int)pvVar3 + 0x1c22);
                stStatus.u32CurrOutBufSize = uVar2 + (stIsrStatus.u32CurrOutBufSize >> 3);
                stStatus.phyCurrInBuf = stIsrStatus.u64CurrInBuf;
                *(u32 *)((char *)&stStatus.phyCurrOutBuf + 4) = *(u32 *)((char *)&stIsrStatus.u64CurrOutBuf + 4);
                *(u32 *)&stStatus.phyCurrOutBuf = (u32)stIsrStatus.u64CurrOutBuf;
                if (*(s8 *)((int)pvVar3 + 0x1c05) == 1)
                {
                    *(u32 *)&stStatus.phyCurrOutBuf = (u32)stIsrStatus.u64CurrOutBuf - *(u16 *)((int)pvVar3 + 0x1c22);
                    *(u32 *)((char *)&stStatus.phyCurrOutBuf + 4) = *(u32 *)((char *)&stIsrStatus.u64CurrOutBuf + 4) - (u32)((u32)stIsrStatus.u64CurrOutBuf < *(u16 *)((int)pvVar3 + 0x1c22));
                }
                *(u32 *)((int)pvVar3 + 0x14) = 5;
                stStatus.eIrqSts = E_MI_VENC_IMPL_RE_ENCODE;
                stStatus.pstTaskInfo = *(void **)((int)pvVar3 + 0x23dc);
                *(int *)((int)pvVar3 + 0x23c8) = *(int *)((int)pvVar3 + 0x23c8) + 1;
        }
        stStatus.phDev = pstDrvVencDev;
        (*pstDrvVencDev->pIsrCB)(s32Irq,&stStatus);
        stStatus_00.u32InstId = stIsrStatus.u32InstId;
        stStatus_00.eCodecStatus = stIsrStatus.eCodecStatus;
        *(u32 *)((char *)&stStatus_00 + 12) = *(u32 *)((char *)&stIsrStatus + 12);
        stStatus_00.u32CurrOutBufSize = stIsrStatus.u32CurrOutBufSize;
        stStatus_00.u64CurrInBuf = stIsrStatus.u64CurrInBuf;
        stStatus_00.u64CurrOutBuf = stIsrStatus.u64CurrOutBuf;
        HalVencIsrHandlerPartB(pstDrvVencDev->pstVencIos,stStatus_00);
    }
}

static int32 _VencWrapperDestroyCmdq(ST_DrvVencDev *pstDrvVencDev)
{
    if (pstDrvVencDev != NULL && pstDrvVencDev->pCmdq != NULL)
    {
        HAL_CMDQ_GetInternalApis()->mhal_cmdq_ReleaseSysCmdqService(pstDrvVencDev->s32CmdqId);
        HAL_CMDQ_GetInternalApis()->mhal_cmdq_ReleaseId(pstDrvVencDev->s32CmdqId);
        pstDrvVencDev->pCmdq          = NULL;
        pstDrvVencDev->s32CmdqId      = -1;
        pstDrvVencDev->u32CmdqRegBase = 0;
        VenLogOut("release cmdq\n");
    }
    return 0;
}

static int32 _VencWrapperCreateCmdq(ST_DrvVencDev *pstDrvVencDev)
{
    if (pstDrvVencDev->pCmdq == NULL)
    {
        MHAL_CMDQ_CmdqInterface_t *pstCmdqInf;
        MHAL_CMDQ_BufDescript_t    stCmdqBufDesp;
        s32                        s32CmdqId;

        s32CmdqId = HAL_CMDQ_GetInternalApis()->mhal_cmdq_GetFreeId();
        if (s32CmdqId < 0)
        {
            VenLogE("no more cmdq id\n");
            return -1;
        }
        stCmdqBufDesp.u32CmdqBufSize      = 0x100;
        stCmdqBufDesp.u32CmdqBufSizeAlign = 16;
        pstCmdqInf                        = HAL_CMDQ_GetInternalApis()->mhal_cmdq_GetSysCmdqService(s32CmdqId, &stCmdqBufDesp, FALSE);
        if (pstCmdqInf == NULL)
        {
            HAL_CMDQ_GetInternalApis()->mhal_cmdq_ReleaseId(s32CmdqId);
            pstDrvVencDev->s32CmdqId = -1;
            VenLogE("getsyscmdqservice error\n");
            return -1;
        }
        pstDrvVencDev->pCmdq     = pstCmdqInf;
        pstDrvVencDev->s32CmdqId = s32CmdqId;
        pstCmdqInf->MHAL_CMDQ_GetBankAddress(pstCmdqInf, &pstDrvVencDev->u32CmdqRegBase);
        if (pstDrvVencDev->u32CmdqRegBase == 0 || pstDrvVencDev->u32CmdqRegBase > VENC_CMDQ_BASE_MAX)
        {
            VenLogE("get cmdq base error %x\n", pstDrvVencDev->u32CmdqRegBase);
            return -1;
        }
    }
    return 0;
}

static void _VencWrapperPrepareMemCmdqBuffAddress(MHAL_CMDQ_CmdqInterface_t *pstCmdqInf, u32 u32CmdqRegBase, ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    u32 v0;
    uint32 uVar2;
    u64 u64CmdqBufStartAddr;

    uVar2 = pstSeqParam->stCmdqBufInfo.u32CmdCnt;
    u64CmdqBufStartAddr = 0;
    if (uVar2 != 0)
        (*pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMaskMulti) (pstCmdqInf,pstSeqParam->stCmdqBufInfo.stCmdqBuf.pVirtAddr,(MS_U16)uVar2);
    (*pstCmdqInf->MHAL_CMDQ_WriteRegCmdq)(pstCmdqInf,0x168a0a,0xc3d9);
    HAL_CMDQ_GetInternalApis()->mhal_cmdq_GetMemCmdqBufAddr(pstCmdqInf,&u64CmdqBufStartAddr);
    v0 = (*pstCmdqInf->MHAL_CMDQ_GetMemCmdqUsedSize)(pstCmdqInf);
    if ((int)v0 < 0)
        VenLogE("buf used error\n");
    if ((v0 & 0xf) != 0)
    {
        (*pstCmdqInf->MHAL_CMDQ_WriteRegCmdq)(pstCmdqInf,u32CmdqRegBase << 8 | 0xf0,0);
        v0 = (*pstCmdqInf->MHAL_CMDQ_GetMemCmdqUsedSize)(pstCmdqInf);
        if ((int)v0 < 0)
            VenLogE("cmdq buff used size(%d)<0\n",v0);
    }
    pstFrameParam->u16CmdqHwBankBase = (uint16)u32CmdqRegBase;
    pstFrameParam->u32MemCmdqStartAddr = (u32)u64CmdqBufStartAddr >> 4 | *(u32 *)((char *)&u64CmdqBufStartAddr + 4) << 0x1c;
    pstFrameParam->u32MemCmdqEndAddr = ((u32)u64CmdqBufStartAddr + v0) >> 4 | (*(u32 *)((char *)&u64CmdqBufStartAddr + 4) + ((int)v0 >> 0x1f) + (u32)((u32)((u32)u64CmdqBufStartAddr) + (u32)(v0) < (u32)((u32)u64CmdqBufStartAddr))) * 0x10000000;
}

static int _VencWrapperRbsp2Ebsp(char *u8NaluBuf, char *u8RbspSrc, int s32SrcLen)
{
    int i;
    int u32Count = 0;
    int u32Idx   = 0;

    for (i = 0; i < s32SrcLen; i++)
    {
        if (u32Count == 2 && !(u8RbspSrc[i] & 0xfc))
        {
            u8NaluBuf[u32Idx++] = 3;
            u32Count            = 0;
        }
        u8NaluBuf[u32Idx] = u8RbspSrc[i];
        if (u8RbspSrc[i] == 0)
        {
            u32Count++;
        }
        else
        {
            u32Count = 0;
        }
        u32Idx++;
    }
    return u32Idx;
}

static int _VencWrapperGenSeiNalu(char *pUserData, int s32Len, int s32Idx, char *pSeiData, E_VCODEC_TYPE eCodeType)
{
    int i;
    int s32DataLen;
    int s32TotalLen = 0;
    int s32RenLen;
    int s32Offset;

    if (eCodeType == E_VCODEC_TYPE_ENC_AVC)
    {
        pSeiData[0] = pSeiData[1] = pSeiData[2] = 0;
        pSeiData[3]                             = 1;
        pSeiData[4]                             = 6;
        pSeiData[5]                             = 5;
        s32TotalLen                             = 6;
    }
    else if (eCodeType == E_VCODEC_TYPE_ENC_HEVC)
    {
        pSeiData[0] = pSeiData[1] = pSeiData[2] = 0;
        pSeiData[3]                             = 1;
        pSeiData[4]                             = 0x4e;
        pSeiData[5]                             = 1;
        pSeiData[6]                             = 5;
        s32TotalLen                             = 7;
    }
    else
    {
        return 0;
    }

    s32DataLen = s32Len + 16;
    while (s32DataLen >= 255)
    {
        pSeiData[s32TotalLen++] = 0xff;
        s32DataLen -= 255;
    }
    pSeiData[s32TotalLen++] = s32DataLen;
    s32Offset               = s32TotalLen + 16;
    for (i = s32TotalLen; i < s32Offset; i++)
    {
        if (s32Idx == 0)
        {
            pSeiData[i] = 0xaa;
        }
    }
    s32RenLen   = _VencWrapperRbsp2Ebsp(&pSeiData[s32Offset], pUserData, s32Len);
    s32TotalLen = s32Offset + s32RenLen;

    pSeiData[s32TotalLen++] = 0x80;
    return s32TotalLen;
}

static int _VencWrapperPutUserData(ST_DrvVencCtx *pstCtx, void *pUserData, uint32 u32Size, E_VCODEC_TYPE eCodeType)
{
    int             s32Err;
    void *          pDst;
    ST_HalSeqParam *pstSeqParam = &pstCtx->stSeqParam;
    ST_DrvVencDev * pstVencDev  = (ST_DrvVencDev *)pstCtx->pDrvVencDev;

    if (pstVencDev == NULL)
    {
        VenLogE("_PutUserData pstVencDev == NULL.\n");
        return -1;
    }
    if (pstSeqParam->s16UserDataCnt >= VENC_USER_DATA_MAX_CNT)
    {
        return -1;
    }
    if (pstSeqParam->s16UserDataTotalSize - pstSeqParam->s16UserDataSize < (u32Size / 2) * 2 + (u32Size >> 1) + 32)
    {
        VenLogE("id %d user data no buffer\n", pstSeqParam->u8CtxId);
        return -1;
    }
    pDst   = pstSeqParam->pUserData + pstSeqParam->s16UserDataSize;
    s32Err = _VencWrapperGenSeiNalu(pUserData, u32Size, pstSeqParam->s16UserDataCnt, pDst, eCodeType);
    pstSeqParam->s16UserDataSize += s32Err;
    pstSeqParam->s16UserDataCnt++;
    return 0;
}

static int32 _VencWrapperUserData(ST_DrvVencCtx *pstCtx, E_VCODEC_TYPE eType, MI_VENC_IMPL_UserData_t *pVEncUserData)
{
    u8 bVar1;
    char *pu8Fmt;
    u8 *p0;
    int iVar2;
    MI_U8 *pMVar3;
    MI_U32 MVar4;

    pMVar3 = (MI_U8 *)(int)pstCtx->stSeqParam.s16UserDataCnt;
    if ((int)pMVar3 < 1)
    {
        pMVar3 = pVEncUserData->pu8Data;
        MVar4 = pVEncUserData->u32Len;
        if ((MVar4 - 1 < 0x400) && (pMVar3 != NULL))
        {
            if (pstCtx->stSeqParam.pUserData == NULL)
            {
                pstCtx->stSeqParam.s16UserDataTotalSize = 0x620;
                p0 = CamOsMemCalloc(1,0x620);
                pstCtx->stSeqParam.pUserData = p0;
                if (p0 == NULL)
                {
                    CamOsPrintf("[%s:%u] MemAlloc ERR\n","_VencWrapperUserData",0x1e1);
                }
                else
                {
                    g_s32VenMemAllcReleaseCnt = g_s32VenMemAllcReleaseCnt + 1;
                    CamOsMemset(p0,0,(int)pstCtx->stSeqParam.s16UserDataTotalSize);
                }
                pstCtx->stSeqParam.s16UserDataSize = 0;
                pstCtx->stSeqParam.s16UserDataCnt = 0;
                if (pstCtx->stSeqParam.pUserData == NULL)
                {
                    VenLogE("id %d MEM_ALLC stUserData error.\n",(u32)pstCtx->stSeqParam.u8CtxId);
                    return 0xc;
                }
            }
            iVar2 = _VencWrapperPutUserData(pstCtx,pVEncUserData->pu8Data,pVEncUserData->u32Len,eType);
            if (iVar2 != 0)
            {
                VenLogE("id %d _PutUserData error.\n",(u32)pstCtx->stSeqParam.u8CtxId);
                return 3;
            }
            return 0;
        }
        bVar1 = pstCtx->stSeqParam.u8CtxId;
        pu8Fmt = "id %d invalid input buffer:%p len:%d Range[1, 1024]\n";
    }
    else
    {
        bVar1 = pstCtx->stSeqParam.u8CtxId;
        MVar4 = 1;
        pu8Fmt = "id %d Cnt:%d  overflow max (%d)\n";
    }
    VenLogE(pu8Fmt,(u32)bVar1,pMVar3,MVar4);
    return 3;
}

static uint32 _VencWrapperGetIfcSize(uint32 u32Width, uint32 u32Height, E_VENC_IFC_FILE eIfcFile)
{
    uint32 u32Size = ((u32Width + 127) & ~127) * ((u32Height + 7) & ~7);

    switch (eIfcFile)
    {
        case E_VENC_IFC_FILE_Y_HEADER:
            u32Size = u32Size * 16 / 256;
            break;
        case E_VENC_IFC_FILE_UV_HEADER:
            u32Size = u32Size * 16 / 1024;
            break;
        case E_VENC_IFC_FILE_UV:
            u32Size = u32Size / 2;
            break;
        default:
            break;
    }
    return VENC_ALIGN16(u32Size);
}

static int32 _VencWrapperCheckAddrReasonable(int32 s32Addr, int32 s32Size)
{
    if (s32Addr < s32Size)
    {
        return 1;
    }
    VenLogW("addr(%d) out of (%d)\n", s32Addr, s32Size);
    return 0;
}

static void _VencWrapperHevcFileOneRow(EncCustomMap *pstCustomMapBuf, int32 s32SubCtuStartX, int32 s32SubCtuStartY, uint8 u8RoiQp, int32 s32MbWidth, int32 s32SubRoiWidth, int32 s32LastOffset)
{
    int32 s32Idx;
    int   i;

    s32Idx = ((s32SubCtuStartY >> 1) * s32MbWidth + ((s32SubCtuStartX >> 1) << 1)) * 2 + (((s32SubCtuStartY & 1) << 1) | (s32SubCtuStartX & 1));
    if (s32SubCtuStartX & 1)
    {
        pstCustomMapBuf[s32Idx].field.u8Qp        = u8RoiQp;
        pstCustomMapBuf[s32Idx].field.u8ForceMode = 0;
        s32SubCtuStartX++;
        s32SubRoiWidth--;
        s32Idx += 3;
    }
    if ((s32SubCtuStartX + s32SubRoiWidth) & 1)
    {
        int32 s32TmpIdx;

        s32SubRoiWidth--;
        s32TmpIdx                                    = s32Idx + s32SubRoiWidth * 2 + s32LastOffset * (s32SubCtuStartY & 1);
        pstCustomMapBuf[s32TmpIdx].field.u8Qp        = u8RoiQp;
        pstCustomMapBuf[s32TmpIdx].field.u8ForceMode = 0;
    }
    for (i = 0; i < s32SubRoiWidth / 2; i++)
    {
        pstCustomMapBuf[s32Idx].field.u8Qp            = u8RoiQp;
        pstCustomMapBuf[s32Idx].field.u8ForceMode     = 0;
        pstCustomMapBuf[s32Idx + 1].field.u8Qp        = u8RoiQp;
        pstCustomMapBuf[s32Idx + 1].field.u8ForceMode = 0;
        s32Idx += 4;
    }
}

static void _VencWrapperSetMapData(ST_DrvVencCtx *pstCtx, ST_HalSeqParam *pstSeqParam)
{
    u8 u8RoiQp;
    short sVar1;
    EncCustomMap EVar2;
    void *p0;
    u32 uVar3;
    int iVar4;
    int iVar5;
    int32 iVar6;
    int iVar7;
    EncCustomMap *pstCustomMapBuf;
    u32 uVar8;
    int32 (*pfnFlush)(void *, uint32);
    int iVar9;
    u32 s32High;
    EncCustomMap *pEVar10;
    u32 p2;
    u8 bVar11;
    ST_HalSeqParam *pSVar12;
    int32 s32Size;
    u32 uVar13;
    int s32Addr;
    EncCustomMap *pEVar14;
    MI_BOOL bVar15;
    int local_4c;
    u32 local_48;

    if (pstCtx->eVencEngType - E_VCODEC_TYPE_ENC_AVC < 2)
    {
        s32High = (pstCtx->stSeqParam.stResParam.u16EncWidth + 0x1f) >> 5;
        local_48 = (pstCtx->stSeqParam.stResParam.u16EncHeight + 0x1f) >> 5;
        s32Size = local_48 * s32High;
        p2 = (s32Size + 0x7fU) & 0xffffff80;
    }
    else
    {
        s32Size = 0;
        s32High = 0;
        local_48 = 0;
        p2 = s32High;
    }
    if (pstCtx->stFrameParam.stCurFrameMapInfo.u8BgSkip == 0)
    {
        if (pstSeqParam->stCustomMapCfg.u32RoiEnable == 0)
            goto LAB_60015bcc;
        iVar7 = 0;
        if (pstSeqParam->stCustomMapCfg.u8AbsRoi == 0)
            iVar7 = 0x20;
    }
    else if (pstSeqParam->stCustomMapCfg.u8AbsRoi == 0)
    {
        iVar7 = 0x60;
    }
    else
        iVar7 = 0x40;
    CamOsMemset(pstSeqParam->stCustomMapCfg.stQpMapBuf.pVirtAddr,iVar7,p2);
    if (pstSeqParam->stCustomMapCfg.u32RoiEnable != 0)
    {
        pstCustomMapBuf = pstSeqParam->stCustomMapCfg.stQpMapBuf.pVirtAddr;
        if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_AVC)
        {
            uVar8 = (pstCtx->stSeqParam.stResParam.u16EncWidth + 0xf) >> 4;
            uVar13 = (pstCtx->stSeqParam.stResParam.u16EncHeight + 0xf) >> 4;
            pSVar12 = pstSeqParam;
            do
            {
                if (pSVar12->stCustomMapCfg.stRoiIndex[0].u16Enable != 0)
                {
                    uVar3 = HalVcodecMathIntClip3(0,uVar8,(int)pSVar12->stCustomMapCfg.stRoiIndex[0].u16PosX);
                    iVar7 = HalVcodecMathIntClip3(0,uVar13,(int)pSVar12->stCustomMapCfg.stRoiIndex[0].u16PosY);
                    iVar4 = HalVcodecMathIntClip3(0,uVar8,(int)pSVar12->stCustomMapCfg.stRoiIndex[0].u16RecW);
                    iVar5 = HalVcodecMathIntClip3(0,uVar13,(int)pSVar12->stCustomMapCfg.stRoiIndex[0].u16RecH);
                    if ((int)((uVar3 + iVar4) * (-0x7fffffff - 1)) < 0)
                        iVar4 = iVar4 + 1;
                    if ((iVar7 + iVar5) * (-0x7fffffff - 1U) < 0)
                        iVar5 = iVar5 + 1;
                    if ((uVar3 & 1) != 0)
                        uVar3 = uVar3 - 1;
                    if (iVar7 << 0x1f < 0)
                        iVar7 = iVar7 + -1;
                    iVar7 = iVar7 >> 1;
                    s32Addr = iVar7 * s32High + ((int)uVar3 >> 1);
                    for (iVar9 = s32Addr; (int)(iVar9 - iVar7 * s32High) < (iVar4 >> 1) + ((int)uVar3 >> 1); iVar9 = iVar9 + 1)
                    {
                        iVar6 = _VencWrapperCheckAddrReasonable(iVar9,s32Size);
                        if (iVar6 != 0)
                            pstCustomMapBuf[iVar9] = (EncCustomMap){.field.u8Qp = (u8)pSVar12->stCustomMapCfg.stRoiIndex[0].u16RoiQp & 0x3f};
                    }
                    iVar5 = (iVar5 >> 1) + iVar7;
                    pEVar10 = pstCustomMapBuf + s32Addr;
                    while (iVar7 = iVar7 + 1, iVar7 < iVar5)
                    {
                        s32Addr = s32Addr + s32High;
                        iVar6 = _VencWrapperCheckAddrReasonable(s32Addr,s32Size);
                        if (iVar6 != 0)
                            CamOsMemcpy(pstCustomMapBuf + s32Addr,pEVar10,iVar4 >> 1);
                    }
                }
                pSVar12 = (ST_HalSeqParam *)&pSVar12->stResParam.u16CropX;
            } while ((ST_HalSeqParam *)&pstSeqParam->stBlockInfoParam[0].stInfoBuffer.pVirtAddr != pSVar12 );
        }
        else if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_HEVC)
        {
            local_4c = 0;
            pSVar12 = pstSeqParam;
            do
            {
                if (pSVar12->stCustomMapCfg.stRoiIndex[0].u16Enable != 0)
                {
                    uVar8 = HalVcodecMathIntClip3(0,s32High,(int)pSVar12->stCustomMapCfg.stRoiIndex[0].u16PosX);
                    uVar13 = HalVcodecMathIntClip3(0,local_48,(int)pSVar12->stCustomMapCfg.stRoiIndex[0].u16PosY);
                    iVar7 = HalVcodecMathIntClip3(0,s32High,(int)pSVar12->stCustomMapCfg.stRoiIndex[0].u16RecW);
                    iVar4 = HalVcodecMathIntClip3(0,local_48,(int)pSVar12->stCustomMapCfg.stRoiIndex[0].u16RecH);
                    sVar1 = pSVar12->stCustomMapCfg.stRoiIndex[0].u16RoiQp;
                    u8RoiQp = (u8)pSVar12->stCustomMapCfg.stRoiIndex[0].u16RoiQp;
                    if (((s32High & 1) != 0) && (uVar8 + iVar7 == s32High))
                        local_4c = -1;
                    if (iVar4 == 1)
                    {
                        _VencWrapperHevcFileOneRow(pstCustomMapBuf,uVar8,uVar13,u8RoiQp,s32High,iVar7,local_4c);
                    }
                    else
                    {
                        if ((int)(uVar13 << 0x1f) < 0)
                        {
                            iVar4 = iVar4 + -1;
                            _VencWrapperHevcFileOneRow(pstCustomMapBuf,uVar8,uVar13,u8RoiQp,s32High,iVar7,local_4c);
                            uVar13 = uVar13 + 1;
                        }
                        iVar5 = uVar13 + iVar4;
                        if (iVar5 * (-0x7fffffff - 1) < 0)
                        {
                            iVar4 = iVar4 + -1;
                            _VencWrapperHevcFileOneRow(pstCustomMapBuf,uVar8,iVar5 + -1,u8RoiQp,s32High,iVar7,local_4c);
                        }
                        bVar15 = (uVar8 & 1) != 0;
                        if (bVar15)
                        {
                            uVar8 = uVar8 + 1;
                            iVar7 = iVar7 + -1;
                        }
                        iVar5 = 0;
                        if (bVar15)
                            iVar5 = -3;
                        uVar3 = (uVar8 + iVar7) & 1;
                        if (uVar3 != 0)
                            iVar7 = iVar7 + -1;
                        EVar2 = (EncCustomMap){.field.u8Qp = (u8)sVar1 & 0x3f};
                        iVar9 = ((uVar13 & 1) << 1 | (uVar8 & 1)) + (s32High * ((int)uVar13 >> 1) + (uVar8 & 0xfffffffe)) * 2;
                        uVar8 = iVar7 * 2;
                        bVar11 = 0;
                        pEVar14 = pstCustomMapBuf + iVar5 + iVar9;
                        pEVar10 = pstCustomMapBuf + iVar9;
                        while (uVar13 = (u32)bVar11, bVar11 = bVar11 + 1, (int)uVar13 < iVar4 / 2)
                        {
                            *pEVar14 = EVar2;
                            pEVar14[2] = EVar2;
                            CamOsMemset(pEVar10,(u32)u8RoiQp,uVar8);
                            pEVar10[(uVar3 - 1) + uVar8] = EVar2;
                            pEVar10[uVar3 * 3 + local_4c + -1 + uVar8] = EVar2;
                            pEVar14 = pEVar14 + s32High * 2;
                            pEVar10 = pEVar10 + s32High * 2;
                        }
                    }
                }
                pSVar12 = (ST_HalSeqParam *)&pSVar12->stResParam.u16CropX;
            } while (pSVar12 != (ST_HalSeqParam *)&pstSeqParam->stBlockInfoParam[0].stInfoBuffer.pVirtAddr );
        }
    }
LAB_60015bcc:
    p0 = pstSeqParam->stCustomMapCfg.stQpMapBuf.pVirtAddr;
    pfnFlush = ((ST_DrvVencDev *)pstCtx->pDrvVencDev)->stVencMmaCb.Flush;
    if (pfnFlush == NULL)
    {
        CamOsMemFlush(p0,p2);
        return;
    }
    (*pfnFlush)(p0,p2);
}

static void _VencWrapperCheckBackGroundSkip(ST_HalCustomMapCfg *pstCustomMapCfg, ST_HalCurFrameMapInfo *pstCurFrameMapInfo, int32 s32FrameIdx)
{
    int32 s32BgSkip;

    if (pstCustomMapCfg->stBgFps.s32SrcFrameRate <= 0 || pstCustomMapCfg->stBgFps.s32DstFrameRate < 0
        || pstCustomMapCfg->stBgFps.s32DstFrameRate >= pstCustomMapCfg->stBgFps.s32SrcFrameRate)
    {
        pstCurFrameMapInfo->u8BgSkip = 0;
        return;
    }
    if (s32FrameIdx > 0)
    {
        int32 srcframerate = pstCustomMapCfg->stBgFps.s32SrcFrameRate * 2;
        int32 dstframerate = pstCustomMapCfg->stBgFps.s32DstFrameRate * 2;
        int32 data1, data0;

        if (srcframerate != dstframerate)
        {
            if (dstframerate == 0)
            {
                s32BgSkip = 1;
            }
            else
            {
                data0     = (s32FrameIdx - 1) % srcframerate * dstframerate / srcframerate;
                data1     = s32FrameIdx % srcframerate * dstframerate / srcframerate;
                s32BgSkip = data0 == data1;
            }
            if (pstCurFrameMapInfo->u8BgSkip != s32BgSkip)
            {
                pstCurFrameMapInfo->u8BgSkip       = s32BgSkip;
                pstCustomMapCfg->u32QpMapBufReset = 1;
            }
        }
    }
}

static int _VencWrapperCheckCustomerMapSize(ST_DrvVencCtx *pstCtx, ST_HalSeqParam *pstSeqParam, uint32 u32BufferSize, uint32 u32BufReset, int32 *pu32StayeFraNum)
{
    int32                  s32CurBufSize = 0, s32MbWidth, s32MbHeight, s32MbCnt;
    ST_HalCurFrameMapInfo *pstCurFrameMapInfo = &pstCtx->stFrameParam.stCurFrameMapInfo;

    if (u32BufReset == 1)
    {
        if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_AVC || pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_HEVC)
        {
            s32MbWidth                          = (pstSeqParam->stResParam.u16EncWidth + 31) >> 5;
            s32MbHeight                         = (pstSeqParam->stResParam.u16EncHeight + 31) >> 5;
            s32MbCnt                            = s32MbWidth * s32MbHeight;
            pstCurFrameMapInfo->u32QpMapBlockCnt = s32MbCnt;
            s32CurBufSize                       = VENC_MAP_SIZE(s32MbCnt);
        }
        if (s32CurBufSize > u32BufferSize)
        {
            VenLogE("customer map buf not enough, need(%d) given(%d)\n", s32CurBufSize, u32BufferSize);
            return -1;
        }
        pstCurFrameMapInfo->u8QpMapPingPongCnt = (s32CurBufSize >> 7) - 1;
        *pu32StayeFraNum                       = 0;
    }
    return 0;
}

static void _VencWrapperResetRoiFrameInfo(ST_HalCurFrameMapInfo *pstCurFrameMapInfo)
{
    pstCurFrameMapInfo->u8QpMapEnable = 0;
    pstCurFrameMapInfo->u8QpMode = 0;
    pstCurFrameMapInfo->u8BaseQp = 0;
    pstCurFrameMapInfo->u8ForceTypeEnable = 0;
    pstCurFrameMapInfo->pstQpMapBuf = NULL;
    pstCurFrameMapInfo->u8BgSkip = 0;
}

static void _VencWrapperSetRoiFrameInfo(ST_DrvVencCtx *pstCtx, ST_HalSeqParam *pstSeqParam)
{
    ST_HalCustomMapCfg *   pstCustomMapCfg    = &pstSeqParam->stCustomMapCfg;
    ST_HalCurFrameMapInfo *pstCurFrameMapInfo = &pstCtx->stFrameParam.stCurFrameMapInfo;
    if (pstCustomMapCfg->u32RoiEnable)
    {
        if (pstCustomMapCfg->stQpMapBuf.pVirtAddr == NULL || pstCustomMapCfg->stQpMapBuf.u32Size == 0)
        {
            VenLogW("roi on without mapbuf\n");
            _VencWrapperResetRoiFrameInfo(pstCurFrameMapInfo);
            return;
        }
        if (_VencWrapperCheckCustomerMapSize(pstCtx, pstSeqParam, pstCustomMapCfg->stQpMapBuf.u32Size, pstCustomMapCfg->u32QpMapBufReset, (int32 *)&pstCurFrameMapInfo->u32CusMapAddrStayeFraNum) != 0)
        {
            _VencWrapperResetRoiFrameInfo(pstCurFrameMapInfo);
            return;
        }
        pstCurFrameMapInfo->u8QpMapEnable     = 1;
        pstCurFrameMapInfo->u8ForceTypeEnable = 1;
        pstCurFrameMapInfo->u8QpMode          = pstCustomMapCfg->u8AbsRoi + 1;
        pstCurFrameMapInfo->u8BaseQp          = pstCustomMapCfg->u8AbsRoi ? 0 : 32;
        pstCurFrameMapInfo->pstQpMapBuf       = &pstCustomMapCfg->stQpMapBuf;
        _VencWrapperSetMapData(pstCtx, pstSeqParam);
        pstCurFrameMapInfo->u32CusMapAddrStayeFraNum = 0;
        return;
    }
    _VencWrapperResetRoiFrameInfo(pstCurFrameMapInfo);
}

static void _VencWrapperSetQpMapFrameInfo(ST_DrvVencCtx *pstCtx, ST_HalSeqParam *pstSeqParam)
{
    ST_HalCustomMapCfg *   pstCustomMapCfg    = &pstSeqParam->stCustomMapCfg;
    ST_HalCurFrameMapInfo *pstCurFrameMapInfo = &pstCtx->stFrameParam.stCurFrameMapInfo;
    if (pstCustomMapCfg->u32RoiEnable)
        return;
    if (!pstCustomMapCfg->u8QpmapEnable && !pstCustomMapCfg->u8ForceModeEnable)
    {
        _VencWrapperResetRoiFrameInfo(pstCurFrameMapInfo);
        return;
    }
    if (pstCustomMapCfg->stQpMapBuf.pVirtAddr == NULL || pstCustomMapCfg->stQpMapBuf.u32Size == 0)
    {
        VenLogW("qpmap on widthout mapbuf\n");
        _VencWrapperResetRoiFrameInfo(pstCurFrameMapInfo);
        return;
    }
    if (_VencWrapperCheckCustomerMapSize(pstCtx, pstSeqParam, pstCustomMapCfg->stQpMapBuf.u32Size, pstCustomMapCfg->u32QpMapBufReset, (int32 *)&pstCurFrameMapInfo->u32CusMapAddrStayeFraNum) != 0)
    {
        _VencWrapperResetRoiFrameInfo(pstCurFrameMapInfo);
        return;
    }
    pstCurFrameMapInfo->u8QpMapEnable     = pstCustomMapCfg->u8QpmapEnable;
    pstCurFrameMapInfo->u8FullRangQpMap   = pstCustomMapCfg->u8FullRangQpMap;
    pstCurFrameMapInfo->u8ForceTypeEnable = pstCustomMapCfg->u8ForceModeEnable;
    pstCurFrameMapInfo->u8QpMode          = pstCustomMapCfg->u8AbsQpmap + 1;
    pstCurFrameMapInfo->u8BaseQp          = pstCustomMapCfg->u8AbsQpmap ? 0 : 32;
    pstCurFrameMapInfo->pstQpMapBuf       = &pstCustomMapCfg->stQpMapBuf;
    pstCustomMapCfg->u32QpMapBufReset     = 0;
}

static void _VencWrapperSetLambdaFrameInfo(ST_DrvVencCtx *pstCtx, ST_HalSeqParam *pstSeqParam)
{
    ST_HalCustomMapCfg *   pstCustomMapCfg    = &pstSeqParam->stCustomMapCfg;
    ST_HalCurFrameMapInfo *pstCurFrameMapInfo = &pstCtx->stFrameParam.stCurFrameMapInfo;

    if (pstCustomMapCfg->u8LambdaMapEnable)
    {
        if (pstCustomMapCfg->stLambdaMapBuf.pVirtAddr == NULL || pstCustomMapCfg->stLambdaMapBuf.u32Size == 0)
        {
            VenLogW("Lambdamap on without mapbuf\n");
            pstCurFrameMapInfo->u8LambdaMapEnable = 0;
            return;
        }
        if (_VencWrapperCheckCustomerMapSize(pstCtx, pstSeqParam, pstCustomMapCfg->stLambdaMapBuf.u32Size, pstCustomMapCfg->u8LambdaMapBufReset, (int32 *)&pstCurFrameMapInfo->u32LambdaMapAddrStayeFraNum) != 0)
        {
            pstCurFrameMapInfo->u8LambdaMapEnable = 0;
            return;
        }
        pstCurFrameMapInfo->u8LambdaMapEnable = 1;
        pstCurFrameMapInfo->pstLambdaMapBuf   = &pstCustomMapCfg->stLambdaMapBuf;
        pstCustomMapCfg->u8LambdaMapBufReset  = 0;
    }
    else
    {
        pstCurFrameMapInfo->u8LambdaMapEnable = 0;
        pstCurFrameMapInfo->pstLambdaMapBuf   = NULL;
        pstCustomMapCfg->u8LambdaMapBufReset  = 0;
    }
    if (pstCustomMapCfg->u8LambdaTableEnable)
    {
        pstCurFrameMapInfo->u8LambdaTableEnable = 1;
        pstCurFrameMapInfo->pstLambdaTable      = pstCustomMapCfg->u16LambdaTable;
    }
    else
    {
        pstCurFrameMapInfo->u8LambdaTableEnable = 0;
        pstCurFrameMapInfo->pstLambdaTable      = NULL;
    }
}

static void _VencWrapperSetCustomerMap(ST_DrvVencCtx *pstCtx, ST_HalSeqParam *pstSeqParam, uint32 u32FrameIdx)
{
    _VencWrapperSetRoiFrameInfo(pstCtx,pstSeqParam);
    _VencWrapperSetQpMapFrameInfo(pstCtx,pstSeqParam);
    _VencWrapperSetLambdaFrameInfo(pstCtx,pstSeqParam);
}

static E_CODEC_RET _VencWrapperSetEncPicParam(ST_DrvVencCtx *pstCtx, ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, MI_VENC_IMPL_InOutBuf_t *pstInOutBuf, u8 u8HskMode, u32 u32IsoLevel)
{
    uint64 *puVar1;
    u8 bVar2;
    u8 bVar3;
    char *pcVar4;
    E_CODEC_RET EVar5;
    uint32 uVar6;
    u32 uVar7;
    u32 uVar8;
    uint32 uVar9;
    u32 uVar10;
    u32 uVar11;
    int iVar12;
    u32 uVar13;
    u32 uVar14;
    int iVar15;
    void *pvVar16;
    ST_HalFrameParam *pSVar17;
    MI_VENC_IMPL_InOutBuf_t *pMVar18;
    u32 uVar19;

    pstFrameParam->stInputBuf[0].u32Stride = pstInOutBuf->u32InputYUVBuf1Stride;
    if (pstSeqParam->stInputRing.eInputRingBufMode == E_INPUT_RING_BUFFER_UDMA)
    {
        uVar7 = (u32)pstFrameParam->stInputBuf[0].u64PhyAddr;
        iVar12 = *(int *)((int)&pstFrameParam->stInputBuf[0].u64PhyAddr + 4);
        uVar8 = (u32)pstInOutBuf->phyInputYUVBuf1;
        if (((uVar7 == 0 && iVar12 == 0) || (iVar12 == *(int *)((int)&pstInOutBuf->phyInputYUVBuf1 + 4) && uVar7 == uVar8)) && ((uVar8 & 0xf) == 0))
        {
            uVar6 = pstFrameParam->stInputBuf[0].u32Size;
            if ((uVar6 == 0) || (uVar9 = pstInOutBuf->u32InputYUVBuf1Size, uVar6 == uVar9))
            {
                if (pstSeqParam->eInputCompressMode != E_COMPRESS_MODE_IFC)
                {
                    uVar6 = _VencWrapperGetIfcSize((u32)pstSeqParam->stResParam.u16EncWidth, (u32)pstSeqParam->stResParam.u16EncHeight,E_VENC_IFC_FILE_Y);
                    if (pstInOutBuf->u32InputYUVBuf1Size < (((uVar6 >> 2) + 0xf) & 0xfffffff0))
                        VenLogW("%s %d.ctx%d buf size %d<%d\n","mi_venc_wrapper.c",0x42b, (u32)pstCtx->stSeqParam.u8CtxId,pstInOutBuf->u32InputYUVBuf1Size,uVar6 >> 2);
                }
                goto LAB_60015fb0;
            }
            bVar3 = pstCtx->stSeqParam.u8CtxId;
            pcVar4 = "udma ring mode can\'t change y payload buff size %x to %x. dev %d, ctx %d\n";
            bVar2 = pstCtx->u8VenDevId;
        LAB_60015f72:
            VenLogE(pcVar4,uVar6,uVar9,(u32)bVar2,(u32)bVar3);
        }
        else
        {
            VenLogE("udma ring mode can't change y payload buff phy %llx to phy %llx. dev %d, ctx %d\n", pstFrameParam->stInputBuf[0].u64PhyAddr, pstInOutBuf->phyInputYUVBuf1, pstCtx->u8VenDevId, pstCtx->stSeqParam.u8CtxId);
        }
    LAB_60015f54:
        EVar5 = 3;
    }
    else
    {
    LAB_60015fb0:
        uVar6 = pstFrameParam->stInputBuf[0].u32Stride;
        uVar10 = (u32)pstSeqParam->stResParam.u16CropX;
        uVar7 = uVar6 * pstInOutBuf->u16RingBufStartline;
        uVar11 = uVar10 + uVar7;
        uVar8 = (u32)pstInOutBuf->phyInputYUVBuf1;
        uVar19 = uVar11 + uVar8;
        iVar12 = *(int *)((int)&pstInOutBuf->phyInputYUVBuf1 + 4);
        uVar13 = uVar6 * pstSeqParam->stResParam.u16CropY;
        *(u32 *)&pstFrameParam->stInputBuf[0].u64PhyAddr = uVar19 + uVar13;
        *(u32 *)((int)&pstFrameParam->stInputBuf[0].u64PhyAddr + 4) = (u32)((u32)(uVar10) + (u32)(uVar7) < (u32)(uVar10)) + iVar12 + (u32)((u32)(uVar11) + (u32)(uVar8) < (u32)(uVar11)) + (u32)((u32)(uVar19) + (u32)(uVar13) < (u32)(uVar19));
        uVar9 = pstInOutBuf->u32InputYUVBuf1Size;
        pstFrameParam->stInputBuf[1].u32Stride = uVar6;
        pstFrameParam->stInputBuf[0].u32Size = uVar9;
        if (pstSeqParam->stInputRing.eInputRingBufMode == E_INPUT_RING_BUFFER_UDMA)
        {
            uVar7 = (u32)pstFrameParam->stInputBuf[1].u64PhyAddr;
            iVar12 = *(int *)((int)&pstFrameParam->stInputBuf[1].u64PhyAddr + 4);
            uVar8 = (u32)pstInOutBuf->phyInputYUVBuf2;
            if (((uVar7 != 0 || iVar12 != 0) && (iVar12 != *(int *)((int)&pstInOutBuf->phyInputYUVBuf2 + 4) || uVar7 != uVar8)) || ((uVar8 & 0xf) != 0))
            {
                VenLogE("udma ring mode can't change c payload buff phy %llx to phy %llx. dev %d, ctx %d\n", pstFrameParam->stInputBuf[1].u64PhyAddr, pstInOutBuf->phyInputYUVBuf2, pstCtx->u8VenDevId, pstCtx->stSeqParam.u8CtxId);
                goto LAB_60015f54;
            }
            uVar6 = pstFrameParam->stInputBuf[1].u32Size;
            if ((uVar6 != 0) && (uVar9 = pstInOutBuf->u32InputYUVBuf2Size, uVar6 != uVar9))
            {
                bVar3 = pstCtx->stSeqParam.u8CtxId;
                pcVar4 = "udma ring mode can\'t change c payload buff size %x to %x. dev %d, ctx %d\n";
                bVar2 = pstCtx->u8VenDevId;
                goto LAB_60015f72;
            }
            if (pstSeqParam->eInputCompressMode != E_COMPRESS_MODE_IFC)
            {
                uVar6 = _VencWrapperGetIfcSize((u32)pstSeqParam->stResParam.u16EncWidth, (u32)pstSeqParam->stResParam.u16EncHeight,E_VENC_IFC_FILE_UV);
                if (pstInOutBuf->u32InputYUVBuf2Size < (((uVar6 >> 2) + 0xf) & 0xfffffff0))
                    VenLogW("%s %d.ctx%d buf size %d<%d\n","mi_venc_wrapper.c",1099, (u32)pstCtx->stSeqParam.u8CtxId,pstInOutBuf->u32InputYUVBuf2Size,uVar6 >> 2);
            }
        }
        uVar11 = (u32)pstSeqParam->stResParam.u16CropX;
        uVar7 = (u32)pstInOutBuf->phyInputYUVBuf2;
        uVar6 = pstFrameParam->stInputBuf[1].u32Stride;
        uVar8 = uVar11 + uVar7;
        iVar12 = *(int *)((int)&pstInOutBuf->phyInputYUVBuf2 + 4);
        uVar10 = uVar6 * pstInOutBuf->u16RingBufStartline >> 1;
        uVar13 = uVar8 + uVar10;
        uVar19 = uVar6 * pstSeqParam->stResParam.u16CropY >> 1;
        *(u32 *)&pstFrameParam->stInputBuf[1].u64PhyAddr = uVar13 + uVar19;
        *(u32 *)((int)&pstFrameParam->stInputBuf[1].u64PhyAddr + 4) = iVar12 + (u32)((u32)(uVar11) + (u32)(uVar7) < (u32)(uVar11)) + (u32)((u32)(uVar8) + (u32)(uVar10) < (u32)(uVar8)) + (u32)((u32)(uVar13) + (u32)(uVar19) < (u32)(uVar13));
        pstFrameParam->stInputBuf[1].u32Size = pstInOutBuf->u32InputYUVBuf2Size;
        if (pstSeqParam->eInputCompressMode == E_COMPRESS_MODE_IFC)
        {
            iVar12 = 0;
            pSVar17 = pstFrameParam;
            pMVar18 = pstInOutBuf;
            while ( 1 )
            {
                if (pstSeqParam->stInputRing.eInputRingBufMode == E_INPUT_RING_BUFFER_UDMA)
                {
                    uVar6 = _VencWrapperGetIfcSize((u32)pstSeqParam->stResParam.u16EncWidth, (u32)pstSeqParam->stResParam.u16EncHeight, iVar12 + E_VENC_IFC_FILE_Y_HEADER);
                    puVar1 = &pSVar17->stInputCompressHeaderBuf[0].u64PhyAddr;
                    uVar8 = (u32)*puVar1;
                    iVar15 = *(int *)((int)&pSVar17->stInputCompressHeaderBuf[0].u64PhyAddr + 4);
                    uVar7 = (u32)pMVar18->stInputCompressHeaderBuf[0].u64phyAddress;
                    if (((iVar15 != 0 || uVar8 != 0) && (iVar15 != *(int *)((int)&pMVar18->stInputCompressHeaderBuf[0].u64phyAddress + 4) || uVar8 != uVar7)) || ((uVar7 & 0xf) != 0))
                    {
                        pcVar4 = "y";
                        if (iVar12 != 0)
                            pcVar4 = "c";
                        VenLogE("udma ring mode can\'t change %s header buff phy %llx to phy %llx. dev %d, ctx %d\n" ,pcVar4,*puVar1,pMVar18->stInputCompressHeaderBuf[0].u64phyAddress, (u32)pstCtx->u8VenDevId,(u32)pstCtx->stSeqParam.u8CtxId);
                        goto LAB_60015f54;
                    }
                    uVar7 = pSVar17->stInputCompressHeaderBuf[0].u32Size;
                    uVar8 = pMVar18->stInputCompressHeaderBuf[0].u32Size;
                    if ((uVar7 != 0) && (uVar7 != uVar8))
                    {
                        pcVar4 = "c";
                        if (iVar12 == 0)
                            pcVar4 = "y";
                        VenLogE("udma ring mode can\'t change %s header buff size %x to %x. dev %d, ctx %d\n", pcVar4,uVar7,uVar8,(u32)pstCtx->u8VenDevId,(u32)pstCtx->stSeqParam.u8CtxId);
                        goto LAB_60015f54;
                    }
                    if (uVar8 < (((uVar6 >> 1) + 0xf) & 0xfffffff0))
                        VenLogW("%s %d.ctx%d buf size %d<%d\n","mi_venc_wrapper.c",0x471, (u32)pstCtx->stSeqParam.u8CtxId,uVar8,uVar6 >> 1);
                }
                uVar14 = *(u32 *)((int)&pMVar18->stInputCompressHeaderBuf[0].u64phyAddress + 4);
                *(int *)&pSVar17->stInputCompressHeaderBuf[0].u64PhyAddr = (int)pMVar18->stInputCompressHeaderBuf[0].u64phyAddress;
                *(u32 *)((int)&pSVar17->stInputCompressHeaderBuf[0].u64PhyAddr + 4) = uVar14;
                pSVar17->stInputCompressHeaderBuf[0].pVirtAddr = pMVar18->stInputCompressHeaderBuf[0].pVirtualAddress;
                pSVar17->stInputCompressHeaderBuf[0].u32Size = pMVar18->stInputCompressHeaderBuf[0].u32Size;
                if (iVar12 != 0)
                    break;
                iVar12 = 1;
                pSVar17 = (ST_HalFrameParam *)&pSVar17->u16ColRefPoc;
                pMVar18 = (MI_VENC_IMPL_InOutBuf_t *)&pMVar18->u16RingBufStartline;
            }
        }
        pstFrameParam->u16InputRingIdx = pstInOutBuf->u16FrameIdx;
        pstFrameParam->u32IsoLevel = u32IsoLevel;
        uVar6 = HalVcodecMathUintMax((u32)pstFrameParam->u8NextFrameQpOffset,(int)pstInOutBuf->s8QpOffset);
        pstFrameParam->stCurFrameRcInfo.s8QpOffset = (int8)uVar6;
        if (pstInOutBuf->phyOutputBuf == 0)
        {
            pstFrameParam->u8OutputEs = 0;
            CamOsMemset(&pstFrameParam->stOutputBuf,0,0x18);
            pstFrameParam->u16ReserveHeaderLen = 0;
            pstFrameParam->u8FirstAddBuf = 0;
        }
        else
        {
            pstFrameParam->u8OutputEs = 1;
            if (pstCtx->eVencEngType != E_VCODEC_TYPE_ENC_AV1)
            {
                uVar14 = *(u32 *)((int)&pstInOutBuf->phyOutputBuf + 4);
                *(int *)&pstFrameParam->stOutputBuf.u64PhyAddr = (int)pstInOutBuf->phyOutputBuf;
                *(u32 *)((int)&pstFrameParam->stOutputBuf.u64PhyAddr + 4) = uVar14;
                pstFrameParam->stOutputBuf.pVirtAddr = pstInOutBuf->pVirtOutputBuf;
                pstFrameParam->stOutputBuf.u32Size = pstInOutBuf->u32OutputBufSize;
                pstFrameParam->u16ReserveHeaderLen = 0;
                pstFrameParam->u8FirstAddBuf = 0;
            }
        }
        if ((pstInOutBuf->stOutputYuvBuf[0].u64phyAddress == 0) || (pstInOutBuf->stOutputYuvBuf[1].u64phyAddress == 0))
        {
            pstFrameParam->u8OutputYuv = 0;
            CamOsMemset(&pstSeqParam->stScdnInfo,0,0x58);
        }
        else
        {
            pstFrameParam->u8OutputYuv = 1;
            uVar14 = *(u32 *)((int)&pstInOutBuf->stOutputYuvBuf[0].u64phyAddress + 4);
            *(int *)&pstSeqParam->stScdnInfo.u64OutputBuffBaseY = (int)pstInOutBuf->stOutputYuvBuf[0].u64phyAddress;
            *(u32 *)((int)&pstSeqParam->stScdnInfo.u64OutputBuffBaseY + 4) = uVar14;
            uVar14 = *(u32 *)((int)&pstInOutBuf->stOutputYuvBuf[1].u64phyAddress + 4);
            *(int *)&pstSeqParam->stScdnInfo.u64OutputBuffBaseC = (int)pstInOutBuf->stOutputYuvBuf[1].u64phyAddress;
            *(u32 *)((int)&pstSeqParam->stScdnInfo.u64OutputBuffBaseC + 4) = uVar14;
            pstSeqParam->stScdnInfo.u16OutputBuffStrideY = (uint16)pstInOutBuf->stOutputYuvBuf[0].u32Srtide;
            pstSeqParam->stScdnInfo.u16OutputBuffStrideC = (uint16)pstInOutBuf->stOutputYuvBuf[1].u32Srtide;
        }
        pstFrameParam->u16OutputWidth = (uint16)pstInOutBuf->stOutputYuvResolution.u32Width;
        pstFrameParam->u16OutputHeight = (uint16)pstInOutBuf->stOutputYuvResolution.u32Height;
        uVar7 = (u32)pstSeqParam->stResParam.u16EncWidthAlign;
        uVar8 = pstInOutBuf->stImiBuffer.u32Size;
        iVar15 = ((int)(uVar7 * 4 + 0xf) >> 4) + 0x900 + ((uVar7 + 0x1f) >> 5) * 2;
        uVar7 = (u32)pstInOutBuf->stImiBuffer.u64phyAddress;
        iVar12 = *(int *)((int)&pstInOutBuf->stImiBuffer.u64phyAddress + 4);
        if ((uVar8 < (u32)(iVar15 * 0x20)) || ((uVar7 & 0xf) != 0))
        {
            VenLogE("%s %d. id %d dy imi info phy:0x%llx size:0x%x vs 0x%x\n","mi_venc_wrapper.c",0x4bf, (u32)pstCtx->stSeqParam.u8CtxId,pstInOutBuf->stImiBuffer.u64phyAddress,uVar8, iVar15 * 0x20);
            EVar5 = E_CODEC_RET_FAIL;
        }
        else
        {
            *(u32 *)&pstFrameParam->stImiBuf.u64PhyAddr = uVar7;
            *(int *)((int)&pstFrameParam->stImiBuf.u64PhyAddr + 4) = iVar12;
            uVar6 = pstInOutBuf->stImiBuffer.u32Size;
            *(u32 *)&pstFrameParam->stEntoryImiBuf.u64PhyAddr = uVar7;
            *(int *)((int)&pstFrameParam->stEntoryImiBuf.u64PhyAddr + 4) = iVar12;
            pstFrameParam->stImiBuf.u32Size = uVar6;
            pstFrameParam->stEntoryImiBuf.u32Size = 0x10000;
            *(u32 *)&pstFrameParam->stBsImiBuf.u64PhyAddr = uVar7 + 0x10000;
            *(u32 *)((int)&pstFrameParam->stBsImiBuf.u64PhyAddr + 4) = iVar12 + (u32)(0xfffeffff < uVar7);
            pstFrameParam->stBsImiBuf.u32Size = 0x2000;
            uVar8 = uVar7 + 0x12000;
            iVar12 = iVar12 + (u32)(0xfffedfff < uVar7);
            *(u32 *)&pstFrameParam->stLf0ImiBuf.u64PhyAddr = uVar8;
            *(int *)((int)&pstFrameParam->stLf0ImiBuf.u64PhyAddr + 4) = iVar12;
            uVar10 = ((int)((u32)pstSeqParam->stResParam.u16EncWidthAlign * 4 + 0xf) >> 4) * 0x10;
            pstFrameParam->stLf0ImiBuf.u32Size = uVar10;
            uVar7 = uVar8 + uVar10;
            iVar12 = iVar12 + (u32)((u32)(uVar8) + (u32)(uVar10) < (u32)(uVar8));
            *(u32 *)&pstFrameParam->stLf1ImiBuf.u64PhyAddr = uVar7;
            *(int *)((int)&pstFrameParam->stLf1ImiBuf.u64PhyAddr + 4) = iVar12;
            uVar8 = ((int)((u32)pstSeqParam->stResParam.u16EncWidthAlign * 4 + 0xf) >> 4) * 0x10;
            pstFrameParam->stLf1ImiBuf.u32Size = uVar8;
            *(u32 *)&pstFrameParam->stLf2ImiBuf.u64PhyAddr = uVar7 + uVar8;
            *(u32 *)((int)&pstFrameParam->stLf2ImiBuf.u64PhyAddr + 4) = iVar12 + (u32)((u32)(uVar7) + (u32)(uVar8) < (u32)(uVar7));
            pstFrameParam->stLf2ImiBuf.u32Size = ((pstSeqParam->stResParam.u16EncWidthAlign + 0x1f) >> 5) << 6;
            if (pstSeqParam->stRcParam.eRcMode == E_HAL_RC_MODE_UBR)
            {
                pstFrameParam->stCurFrameRcInfo.u32TargetBit = pstInOutBuf->stUserRcFrame.u32PicTargetBits;
                pstFrameParam->stCurFrameRcInfo.u8SliceQp = pstInOutBuf->stUserRcFrame.u8FrameQP;
            }
            if ((pstCtx->stFrameParam.stCurFrameDoneInfo.eFrameDoneStatus != E_FRAME_DONE_SUCCESS) && (pstInOutBuf->bRequestI == 0))
            {
                VenLogW("%s %d. force I\n","mi_venc_wrapper.c",0x4e0);
                pstFrameParam->u8ForceIFlag = 1;
            }
            pstFrameParam->u8ForceIFlag = pstFrameParam->u8ForceIFlag | pstInOutBuf->bRequestI;
            if (pstFrameParam->u8ForceSkip != pstInOutBuf->bForceSkip)
                *(u32 *)&pstCtx->stSeqParam.stPartialUpdate.eBitFlag = (int)pstCtx->stSeqParam.stPartialUpdate.eBitFlag | E_HAL_PART_UPDATE_CUSTOMER_MAP;
            pstFrameParam->u8ForceSkip = pstInOutBuf->bForceSkip;
            if (pstSeqParam->stCustomMapCfg.u32RoiEnable != 0)
                _VencWrapperCheckBackGroundSkip(&pstSeqParam->stCustomMapCfg,&pstCtx->stFrameParam.stCurFrameMapInfo, pstCtx->stFrameParam.u32FrameCnt);
            if ((pstSeqParam->stCustomMapCfg.u8MapCfgChanged != 0) || (pstSeqParam->stCustomMapCfg.u32QpMapBufReset != 0))
            {
                _VencWrapperSetCustomerMap(pstCtx,&pstCtx->stSeqParam,pstCtx->stFrameParam.u32FrameCnt);
                pstSeqParam->stCustomMapCfg.u8MapCfgChanged = 0;
                pstSeqParam->stCustomMapCfg.u32QpMapBufReset = 0;
                *(u32 *)&pstCtx->stSeqParam.stPartialUpdate.eBitFlag = (int)pstCtx->stSeqParam.stPartialUpdate.eBitFlag | E_HAL_PART_UPDATE_CUSTOMER_MAP;
            }
            if ((pstSeqParam->stInputRing.eInputRingBufMode == E_INPUT_RING_BUFFER_UDMA) && (u8HskMode != 0))
            {
                uVar6 = _VencWrapperGetIfcSize(0x780,0x40,E_VENC_IFC_FILE_Y);
                pvVar16 = pstCtx->pDrvVencDev;
                uVar7 = pstInOutBuf->u32InputYUVBuf1Size / 10;
                if (uVar6 <= uVar7)
                    uVar7 = uVar6;
                *(short *)(*(int *)((int)pvVar16 + 0x670) + 0x30) = (short)((uVar7 + 0xff) >> 8);
                iVar12 = *(int *)((int)pvVar16 + 0x670);
                if (pstSeqParam->eInputCompressMode == E_COMPRESS_MODE_IFC)
                {
                    uVar6 = _VencWrapperGetIfcSize(0x780,0x40,E_VENC_IFC_FILE_Y_HEADER);
                    uVar7 = pstInOutBuf->stInputCompressHeaderBuf[0].u32Size / 10;
                    if (uVar6 <= uVar7)
                        uVar7 = uVar6;
                    *(short *)(iVar12 + 0x32) = (short)((uVar7 + 0xff) >> 8);
                    uVar6 = _VencWrapperGetIfcSize(0x780,0x40,E_VENC_IFC_FILE_UV_HEADER);
                    uVar7 = pstInOutBuf->stInputCompressHeaderBuf[1].u32Size / 10;
                    if (uVar6 <= uVar7)
                        uVar7 = uVar6;
                    *(short *)(*(int *)((int)pvVar16 + 0x670) + 0x34) = (short)((uVar7 + 0xff) >> 8);
                }
                else
                {
                    *(u16 *)(iVar12 + 0x32) = 0;
                    *(u16 *)(*(int *)((int)pvVar16 + 0x670) + 0x34) = 0;
                }
            }
            EVar5 = E_CODEC_RET_SUCCESS;
            pstCtx->stFrameParam.stCurFrameMapInfo.u32CusMapAddrStayeFraNum = pstCtx->stFrameParam.stCurFrameMapInfo.u32CusMapAddrStayeFraNum + 1;
            pstCtx->stFrameParam.stCurFrameMapInfo.u32LambdaMapAddrStayeFraNum = pstCtx->stFrameParam.stCurFrameMapInfo.u32LambdaMapAddrStayeFraNum + 1;
        }
    }
    return EVar5;
}

static int32 _VencWrapperSetModuleParam(ST_DrvVencCtx *pstCtx, ST_HalSeqParam *pstSeqParam)
{
    uint8 uVar1;

    uVar1 = (uint8)g_u32CustAvcSps;
    if (pstCtx->eVencEngType != E_VCODEC_TYPE_ENC_AVC)
        uVar1 = 0;
    pstSeqParam->u8AvcPocType = uVar1;
    return 0;
}

static int32 _VencWrapperSetCropInfo(ST_HalResParam *pstResParam, uint32 u32CropX, uint32 u32CropY, uint32 u32CropW, uint32 u32CropH)
{
    uint8 u8MinEncBlockSize = pstResParam->u8MinEncBlockSize;

    pstResParam->u16CropX               = u32CropX;
    pstResParam->u16CropY               = u32CropY;
    pstResParam->u16EncWidth            = u32CropW;
    pstResParam->u16EncHeight           = u32CropH;
    pstResParam->u16EncWidthAlign       = VENC_ALIGN_UP(u32CropW, u8MinEncBlockSize);
    pstResParam->u16EncHeightAlign      = VENC_ALIGN_UP(u32CropH, u8MinEncBlockSize);
    pstResParam->u16EncWidthInMinBlock  = pstResParam->u16EncWidthAlign / u8MinEncBlockSize;
    pstResParam->u16EncHeightInMinBlock = pstResParam->u16EncHeightAlign / u8MinEncBlockSize;
    pstResParam->u16RefWidth            = pstResParam->u16EncWidthAlign;
    pstResParam->u16RefHeight           = pstResParam->u16EncHeightAlign;
    return 0;
}

MS_S32 MI_VENC_WRAPPER_DriverRemove(void)
{
    E_CODEC_RET    eRet;
    ST_DrvVencDev *pstDrvVencDev;
    uint32         u32DevId = 0;

    DrvVencRamlogDeInit();
    pstDrvVencDev = DrvVenc50GetDev(u32DevId);
    if (pstDrvVencDev == NULL)
    {
        VenLogE("[%s %d] dev is 0\n", VENC_FILE_NAME, 0x556);
        return E_CODEC_RET_FAIL;
    }
    eRet = DrvVencDevResourceFreeIrq(&pstDrvVencDev->stDrvVencEnv, pstDrvVencDev);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogE("[%s %d] dev[%d] fail\n", VENC_FILE_NAME, 0x55c, u32DevId);
        return E_CODEC_RET_FAIL;
    }
    DrvVencDevResourceDeInit(&pstDrvVencDev->stDrvVencEnv);
    DrvVenc50ReleaseDev(u32DevId);
    DrvVenc50MmaAttrParametersDeinit();
    VenLogOut("%s:%d venc driver is removed.\n", VENC_FILE_NAME, 0x564);
    return E_CODEC_RET_SUCCESS;
}

MS_S32 MI_VENC_WRAPPER_DriverProbe(void)
{
    E_CODEC_RET    eRet;
    ST_DrvVencDev *pstDrvVencDev;
    uint32         u32DevId = 0;
    void *         pstPlatformDevice;

    pstPlatformDevice = DrvVencOfFindCompatibleNode(NULL, NULL, "sstar,venc");
    if (!DrvVencOfDeviceIsAvailable(pstPlatformDevice))
    {
        VenLogE("venc hardware device is unavailable\n");
        return -19;
    }
    pstDrvVencDev = DrvVenc50AllocDev(u32DevId);
    if (pstDrvVencDev == NULL)
    {
        VenLogE("[%s %d] dev allocat fail\n", VENC_FILE_NAME, 0x57e);
        goto PROBE_FAIL;
    }
    eRet = DrvVencDevResourceInit(pstPlatformDevice, &pstDrvVencDev->stDrvVencEnv, u32DevId);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogE("[%s %d] dev[%d] fail\n", VENC_FILE_NAME, 0x584, u32DevId);
        goto PROBE_FAIL;
    }
    eRet = DrvVencDevResourceRequestIrq(&pstDrvVencDev->stDrvVencEnv, _VencWrapperIsrProcess, pstDrvVencDev);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogE("[%s %d] dev[%d] fail\n", VENC_FILE_NAME, 0x58a, u32DevId);
        goto PROBE_FAIL;
    }
    g_s32VenMemProbeAllcCnt = g_s32VenMemAllcReleaseCnt;
    DrvVencRamlogInit();
    DrvVenc50MmaAttrParametersInit();
    VenLogOut("%s:%d venc prob sucess.\n", VENC_FILE_NAME, 0x597);
    return E_CODEC_RET_SUCCESS;

PROBE_FAIL:
    MI_VENC_WRAPPER_DriverRemove();
    VenLogE("venc driver probe failed\n");
    return E_CODEC_RET_FAIL;
}

MS_S32 MI_VENC_wrapper_StreamOn(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_InternalBuf_t *pstParam)
{
    MS_S32 MVar1;
    E_CODEC_RET EVar2;
    ST_DrvVencCtx *pstCtx = (void *)pstInstHandle;

    if (pstCtx->eInstStatus == E_DRV_INST_STATUS_CREATE)
    {
        EVar2 = DrvVencCtxStreamOn(pstCtx);
        if (EVar2 == E_CODEC_RET_SUCCESS)
        {
            _VencWrapperSetModuleParam(pstCtx,&pstCtx->stSeqParam);
            MVar1 = 0;
        }
        else
        {
            VenLogE("%s %d. ctx %u stream on fail. codc 0x%x\n","mi_venc_wrapper.c",0x5b1, (u32)pstCtx->stSeqParam.u8CtxId,pstCtx->eVencEngType);
            MVar1 = 3;
        }
    }
    else
    {
        VenLogE("%s %d. ctx %u stream on again, status 0x%x\n","mi_venc_wrapper.c",0x5aa, (u32)pstCtx->stSeqParam.u8CtxId,pstCtx->eInstStatus);
        MVar1 = 0x12;
    }
    return MVar1;
}

MS_S32 MI_VENC_wrapper_StreamOff(MHAL_VENC_INST_HANDLE pstInstHandle)
{
    MS_S32 MVar1;
    E_CODEC_RET EVar2;
    ST_DrvVencCtx *pstCtx = (void *)pstInstHandle;

    if ((pstCtx->eInstStatus == E_DRV_INST_STATUS_BUSY) && (*(s8 *)((int)pstCtx->pDrvVencDev + 0x118) == 0))
    {
        VenLogE("%s %d. stream off with inst busy\n","mi_venc_wrapper.c",0x5bf);
        MVar1 = 0x12;
    }
    else
    {
        EVar2 = DrvVencCtxStreamOff(pstCtx);
        if (EVar2 == E_CODEC_RET_SUCCESS)
        {
            DrvVencDevStreamOff(pstCtx->pDrvVencDev);
            MVar1 = 0;
        }
        else
        {
            VenLogE("%s %d. stream off fail. codc 0x%x\n","mi_venc_wrapper.c",0x5c4, pstCtx->eVencEngType);
            MVar1 = 3;
        }
    }
    return MVar1;
}

MS_S32 MI_VENC_Wrapper_SetResolution(MHAL_VENC_INST_HANDLE pstInstHandle, MI_U32 u32Width, MI_U32 u32Height, MI_SYS_PixelFormat_e eInputFormat)
{
    ST_DrvVencCtx * pstCtx      = (ST_DrvVencCtx *)pstInstHandle;
    ST_HalResParam *pstResParam = &pstCtx->stSeqParam.stResParam;
    uint8           u8MinEncBlockSize;
    ST_DrvVencDev * pstDrvVencDev = (ST_DrvVencDev *)pstCtx->pDrvVencDev;
    uint8           u8CodecIdx    = pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_AV1 ? 1 : 0;

    if (u32Width > pstDrvVencDev->u16MaxWidth[u8CodecIdx] || u32Width * u32Height > pstDrvVencDev->u16MaxWidth[u8CodecIdx] * pstDrvVencDev->u16MaxHeight[u8CodecIdx]
        || u32Width < VENC_MIN_WIDTH || u32Height < VENC_MIN_HEIGHT)
    {
        VenLogE("[%s %d] width(%u) height(%u) out of range. codec is %d\n", VENC_FILE_NAME, 0x5e1, u32Width, u32Height, pstCtx->eVencEngType);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    u8MinEncBlockSize = pstResParam->u8MinEncBlockSize;
    if (eInputFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21)
    {
        pstResParam->eVencFmt = E_HAL_VENC_FMT_NV21;
    }
    else if (eInputFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        pstResParam->eVencFmt = E_HAL_VENC_FMT_NV12;
    }
    if (pstResParam->u16SourceWidth != u32Width || pstResParam->u16SourceHeight != u32Height
        || (!pstResParam->u16CropX && !pstResParam->u16CropY && !pstResParam->u16EncWidth && !pstResParam->u16EncHeight))
    {
        pstResParam->u16CropX          = 0;
        pstResParam->u16CropY          = 0;
        pstResParam->u16EncWidth       = u32Width;
        pstResParam->u16EncHeight      = u32Height;
        pstResParam->u16EncWidthAlign  = VENC_ALIGN_UP(u32Width, u8MinEncBlockSize);
        pstResParam->u16EncHeightAlign = VENC_ALIGN_UP(u32Height, u8MinEncBlockSize);
    }
    pstResParam->u16SourceWidth         = u32Width;
    pstResParam->u16SourceHeight        = u32Height;
    pstResParam->u16EncWidthInMinBlock  = pstResParam->u16EncWidthAlign / u8MinEncBlockSize;
    pstResParam->u16EncHeightInMinBlock = pstResParam->u16EncHeightAlign / u8MinEncBlockSize;
    pstResParam->u16RefWidth            = pstResParam->u16EncWidthAlign;
    pstResParam->u16RefHeight           = pstResParam->u16EncHeightAlign;
    pstCtx->stSeqParam.stPartialUpdate.eBitFlag |= E_HAL_PART_UPDATE_SEQ;
    return 0;
}

MS_S32 MI_VENC_Wrapper_SetCrop(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_Rect_t *pstCropRect)
{
    ST_DrvVencCtx * pstCtx      = (ST_DrvVencCtx *)pstInstHandle;
    ST_HalSeqParam *pstSeqParam = &pstCtx->stSeqParam;

    if (pstSeqParam->eInputCompressMode == E_COMPRESS_MODE_IFC)
    {
        VenLogE("open input ifc, can't support crop\n");
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    _VencWrapperSetCropInfo(&pstSeqParam->stResParam, pstCropRect->u32Left, pstCropRect->u32Top, pstCropRect->u32Width, pstCropRect->u32Height);
    pstSeqParam->stPartialUpdate.eBitFlag |= E_HAL_PART_UPDATE_SEQ;
    return 0;
}

MS_S32 MI_VENC_Wrapper_SetParamRef(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_ParamRef_t *pVEncRef)
{
    MI_BOOL MVar1;
    ST_HalDpbRps *pSVar2;
    ST_HalShortTermGopRefSet *pSVar3;
    E_HAL_GOP_LAYER EVar4;
    uint8 uVar5;
    ST_DrvVencCtx *pstCtx = (void *)pstInstHandle;

    EVar4 = E_HAL_GOP_LAYER_NORMAL;
    if (pVEncRef->u32Enhance == 0)
    {
    LAB_60016952:
        uVar5 = 0;
    }
    else
    {
        if (pstCtx->stSeqParam.stIntraRefresh.u8IntraRefreshSeqEn != 0)
        {
            CamOsMemset(&pstCtx->stSeqParam.stIntraRefresh,0,0x10);
            VenLogW("[%s %d]set IntraRefresh off\n","mi_venc_wrapper.c",0x62b);
        }
        if (pVEncRef->bEnablePred == 1)
        {
            EVar4 = E_HAL_GOP_LAYER_TWO;
            if (pVEncRef->u32Enhance == 1)
                goto LAB_60016952;
            uVar5 = 1;
            if (pVEncRef->u32Enhance == 3)
            {
                if (pVEncRef->u32Base == 1)
                {
                    uVar5 = 0;
                    EVar4 = E_HAL_GOP_LAYER_THREE;
                }
                else
                    EVar4 = E_HAL_GOP_LAYER_NORMAL;
                goto LAB_60016902;
            }
        }
        uVar5 = 1;
        EVar4 = E_HAL_GOP_LAYER_NORMAL;
    }
LAB_60016902:
    if ((pstCtx->stSeqParam.eRefLayerMode == EVar4) || (uVar5 != 0))
    {
        if ((pstCtx->stSeqParam.u8LongTermFlag == uVar5) && (((u32)pstCtx->stSeqParam.stDpbRps.stLongTerm.u16LongTermPeriod == pVEncRef->u32Enhance + 1 && (pstCtx->stSeqParam.stDpbRps.stLongTerm.u8LongTermRefUpdate == pVEncRef->bEnablePred))))
            return 0;
        pstCtx->stSeqParam.stDpbRps.stLongTerm.u16LongTermPeriod = 0;
        pstCtx->stSeqParam.stDpbRps.stLongTerm.u8LongTermRefUpdate = 0;
    }
    else
        CamOsMemset(&pstCtx->stSeqParam.stDpbRps,0,0x304);
    pstCtx->stSeqParam.eRefLayerMode = EVar4;
    pstCtx->stSeqParam.u8LongTermFlag = uVar5;
    if (EVar4 == E_HAL_GOP_LAYER_NORMAL)
    {
        if (uVar5 != 0)
        {
            MVar1 = pVEncRef->bEnablePred;
            pstCtx->stSeqParam.stDpbRps.stLongTerm.u16LongTermPeriod = (short)pVEncRef->u32Enhance + 1;
            if (MVar1 == 0)
            {
                pstCtx->stSeqParam.stDpbRps.stLongTerm.u8LongTermRefUpdate = 0;
            }
            else
                pstCtx->stSeqParam.stDpbRps.stLongTerm.u8LongTermRefUpdate = 1;
        }
        pstCtx->stSeqParam.stDpbRps.stShortTermGopRefSet.s8GopSize = 1;
        pstCtx->stSeqParam.stDpbRps.stShortTermGopRefSet.stGopRefEntry[0].s8PocInGop = 1;
        pSVar2 = &pstCtx->stSeqParam.stDpbRps;
        pSVar2->stShortTermGopRefSet.stGopRefEntry[0].s8RefPoc[0] = 0;
        pSVar2->stShortTermGopRefSet.stGopRefEntry[0].s8RefPoc[1] = 0;
    }
    else if (EVar4 == E_HAL_GOP_LAYER_TWO)
    {
        pstCtx->stSeqParam.stDpbRps.stShortTermGopRefSet.s8GopSize = 2;
        pstCtx->stSeqParam.stDpbRps.stShortTermGopRefSet.stGopRefEntry[0].s8PocInGop = 1;
        pSVar2 = &pstCtx->stSeqParam.stDpbRps;
        pSVar2->stShortTermGopRefSet.stGopRefEntry[0].s8RefPoc[0] = 0;
        pSVar2->stShortTermGopRefSet.stGopRefEntry[0].s8RefPoc[1] = 0;
        pSVar2 = &pstCtx->stSeqParam.stDpbRps;
        pSVar2->stShortTermGopRefSet.stGopRefEntry[1].s8PocInGop = 2;
        pSVar2->stShortTermGopRefSet.stGopRefEntry[1].s8RefPoc[0] = 0;
        pstCtx->stSeqParam.stDpbRps.stShortTermGopRefSet.stGopRefEntry[1].s8RefPoc[1] = 0;
    }
    else
    {
        pstCtx->stSeqParam.stDpbRps.stShortTermGopRefSet.s8GopSize = 4;
        pstCtx->stSeqParam.stDpbRps.stShortTermGopRefSet.stGopRefEntry[0].s8PocInGop = 1;
        pSVar2 = &pstCtx->stSeqParam.stDpbRps;
        pSVar2->stShortTermGopRefSet.stGopRefEntry[0].s8RefPoc[0] = 0;
        pSVar2->stShortTermGopRefSet.stGopRefEntry[0].s8RefPoc[1] = 0;
        pSVar2 = &pstCtx->stSeqParam.stDpbRps;
        pSVar2->stShortTermGopRefSet.stGopRefEntry[1].s8PocInGop = 2;
        pSVar2->stShortTermGopRefSet.stGopRefEntry[1].s8RefPoc[0] = 0;
        *(u16 *) (pstCtx->stSeqParam.stDpbRps.stShortTermGopRefSet.stGopRefEntry[1].s8RefPoc + 1) = 0x300;
        pSVar3 = &pstCtx->stSeqParam.stDpbRps.stShortTermGopRefSet;
        pSVar3->stGopRefEntry[2].s8RefPoc[0] = 2;
        pSVar3->stGopRefEntry[2].s8RefPoc[1] = 2;
        pSVar2 = &pstCtx->stSeqParam.stDpbRps;
        pSVar2->stShortTermGopRefSet.stGopRefEntry[3].s8PocInGop = 4;
        pSVar2->stShortTermGopRefSet.stGopRefEntry[3].s8RefPoc[0] = 0;
        pstCtx->stSeqParam.stDpbRps.stShortTermGopRefSet.stGopRefEntry[3].s8RefPoc[1] = 0;
    }
    pstCtx->stSeqParam.u8RcChanged = 1;
    return 0;
}

MS_S32 MI_VENC_Wrapper_SetRoiCfg(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_RoiMode_e eRoiMode, void *pstParam)
{
    ST_DrvVencCtx *     pstCtx          = (ST_DrvVencCtx *)pstInstHandle;
    ST_HalCustomMapCfg *pstCustomMapCfg = &pstCtx->stSeqParam.stCustomMapCfg;
    int32               s32RoiBlockAlignment;
    if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_AVC)
    {
        s32RoiBlockAlignment = 4;
    }
    else if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_HEVC)
    {
        s32RoiBlockAlignment = 5;
    }
    else if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_AV1)
    {
        s32RoiBlockAlignment = 6;
    }
    else
        s32RoiBlockAlignment = 4;
    switch (eRoiMode)
    {
        case E_MI_VENC_IMPL_ROI_MODE_ROIAREA:
            {
                MI_VENC_RoiCfg_t *pVEncRoiCfg = (MI_VENC_RoiCfg_t *)pstParam;
                if (pVEncRoiCfg->bEnable)
                {
                    ST_HalRoiIdx *pstRoiIdx = &pstCustomMapCfg->stRoiIndex[pVEncRoiCfg->u32Index];
                    pstRoiIdx->u16RoiQp = pVEncRoiCfg->bAbsQp ? pVEncRoiCfg->s32Qp : pVEncRoiCfg->s32Qp + 32;
                    pstCustomMapCfg->u32RoiEnable |= 1 << pVEncRoiCfg->u32Index;
                    pstCustomMapCfg->u8AbsRoi = pVEncRoiCfg->bAbsQp;
                    pstRoiIdx->u16Enable      = 1;
                    pstRoiIdx->u16PosX        = pVEncRoiCfg->stRect.u32Left >> s32RoiBlockAlignment;
                    pstRoiIdx->u16PosY        = pVEncRoiCfg->stRect.u32Top >> s32RoiBlockAlignment;
                    pstRoiIdx->u16RecW        = pVEncRoiCfg->stRect.u32Width >> s32RoiBlockAlignment;
                    pstRoiIdx->u16RecH        = pVEncRoiCfg->stRect.u32Height >> s32RoiBlockAlignment;
                }
                else
                {
                    ST_HalRoiIdx *pstRoiIdx = &pstCustomMapCfg->stRoiIndex[pVEncRoiCfg->u32Index];
                    pstCustomMapCfg->u32RoiEnable &= ~(1 << pVEncRoiCfg->u32Index);
                    pstRoiIdx->u16Enable = 0;
                    pstRoiIdx->u16RoiQp  = 0;
                    pstRoiIdx->u16PosX   = 0;
                    pstRoiIdx->u16PosY   = 0;
                    pstRoiIdx->u16RecW   = 0;
                    pstRoiIdx->u16RecH   = 0;
                }
                pstCustomMapCfg->u8FullRangQpMap  = pstCustomMapCfg->u32RoiEnable && g_u16FullRangRoiQpMap ? 1 : 0;
                pstCustomMapCfg->u32QpMapBufReset = 1;
                break;
            }
        case E_MI_VENC_IMPL_ROI_MODE_QPMAP:
            {
                MI_VENC_AdvCustRcAttr_t *pstAdvCustRcAttr = (MI_VENC_AdvCustRcAttr_t *)pstParam;
                pstCustomMapCfg->u8QpmapEnable     = pstAdvCustRcAttr->bEnableQPMap;
                pstCustomMapCfg->u8AbsQpmap        = pstAdvCustRcAttr->bAbsQP;
                pstCustomMapCfg->u8ForceModeEnable = pstAdvCustRcAttr->bEnableModeMap;
                pstCustomMapCfg->u32QpMapBufReset  = 1;
                pstCustomMapCfg->u8FullRangQpMap   = pstCustomMapCfg->u32RoiEnable && g_u16FullRangRoiQpMap ? 1 : 0;
                break;
            }
        case E_MI_VENC_IMPL_ROI_MODE_BGFPS:
            {
                MI_VENC_RoiBgFrameRate_t *pstRoiBgFrmRate = (MI_VENC_RoiBgFrameRate_t *)pstParam;
                pstCustomMapCfg->stBgFps.s32SrcFrameRate = pstRoiBgFrmRate->s32SrcFrmRate;
                pstCustomMapCfg->stBgFps.s32DstFrameRate = pstRoiBgFrmRate->s32DstFrmRate;
                pstCustomMapCfg->u32QpMapBufReset        = 1;
                break;
            }
        case E_MI_VENC_IMPL_ROI_MODE_LAMBDAMAP:
            VenLogW("LAMBDAMAP not support need impl\n");
            break;
        default:
            VenLogW("invalid eRoiMode:%d\n", eRoiMode);
            return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    return 0;
}

MS_S32 MI_VENC_Wrapper_SetCustomerMapBuffer(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_CORE_CustMap_t stCustMap)
{
    ST_DrvVencCtx *         pstCtx          = (ST_DrvVencCtx *)pstInstHandle;
    ST_HalSeqParam *        pstSeqParam     = &pstCtx->stSeqParam;
    MI_VENC_CORE_CustMap_t *pstCustMap      = &stCustMap;
    ST_HalCustomMapCfg *    pstCustomMapCfg = &pstSeqParam->stCustomMapCfg;
    if (pstCtx->eInstStatus >= E_DRV_INST_STATUS_BUSY)
    {
        VenLogW("set customer map in encoding\n");
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    if (pstCustMap->enCustomerMapBufType == E_MI_VENC_CUSTOME_ROI_QP_TYPE)
    {
        if (pstCustomMapCfg->stQpMapBuf.pVirtAddr != pstCustMap->pVirAddr || pstCustomMapCfg->stQpMapBuf.u64PhyAddr != pstCustMap->phyAddr || pstCustomMapCfg->stQpMapBuf.u32Size != pstCustMap->u32Size)
        {
            pstCustomMapCfg->stQpMapBuf.pVirtAddr  = pstCustMap->pVirAddr;
            pstCustomMapCfg->stQpMapBuf.u64PhyAddr = pstCustMap->phyAddr;
            pstCustomMapCfg->stQpMapBuf.u32Size    = pstCustMap->u32Size;
            pstCustomMapCfg->u32QpMapBufReset      = 1;
            pstSeqParam->stPartialUpdate.eBitFlag |= E_HAL_PART_UPDATE_CUSTOMER_MAP;
            pstCustomMapCfg->u8MapCfgChanged = 1;
        }
    }
    else if (pstCustMap->enCustomerMapBufType == E_MI_VENC_CUSTOME_ROI_LAMDA_TYPE)
    {
        if (pstCustomMapCfg->stLambdaMapBuf.pVirtAddr != pstCustMap->pVirAddr || pstCustomMapCfg->stLambdaMapBuf.u64PhyAddr != pstCustMap->phyAddr || pstCustomMapCfg->stLambdaMapBuf.u32Size != pstCustMap->u32Size)
        {
            pstCustomMapCfg->stLambdaMapBuf.pVirtAddr  = pstCustMap->pVirAddr;
            pstCustomMapCfg->stLambdaMapBuf.u64PhyAddr = pstCustMap->phyAddr;
            pstCustomMapCfg->stLambdaMapBuf.u32Size    = pstCustMap->u32Size;
            pstCustomMapCfg->u8LambdaMapBufReset       = 1;
            pstSeqParam->stPartialUpdate.eBitFlag |= E_HAL_PART_UPDATE_CUSTOMER_MAP;
            pstCustomMapCfg->u8MapCfgChanged = 1;
        }
    }
    return 0;
}

MI_S32 MI_VENC_Wrapper_SetParamRc(MHAL_VENC_INST_HANDLE pstInstHandle, ST_HalRcParam *pstMiRc)
{
    ST_DrvVencCtx * pstCtx      = (ST_DrvVencCtx *)pstInstHandle;
    ST_HalSeqParam *pstSeqParam = &pstCtx->stSeqParam;
    ST_HalRcParam * pstRcParam  = &pstSeqParam->stRcParam;

    if (CamOsMemcmp(pstRcParam, pstMiRc, sizeof(ST_HalRcParam)))
    {
        *pstRcParam              = *pstMiRc;
        pstSeqParam->u8RcChanged = 1;
    }
    return 0;
}

MI_S32 MI_VENC_Wrapper_SetParamRcAdvance(MHAL_VENC_INST_HANDLE pstInstHandle, ST_HalRcParam *pVEncParamRcInfo)
{
    ST_DrvVencCtx * pstCtx       = (ST_DrvVencCtx *)pstInstHandle;
    ST_HalSeqParam *pstSeqParam  = &pstCtx->stSeqParam;
    ST_HalRcParam * pstHalRcParam = &pstSeqParam->stRcParam;

    *pstHalRcParam           = *pVEncParamRcInfo;
    pstSeqParam->u8RcChanged = 1;
    return 0;
}

MI_S32 MI_VENC_Wrapper_SetRecRefRing(MHAL_VENC_INST_HANDLE pstInstHandle, MI_BOOL bRecRefRingEnable)
{
    ST_DrvVencCtx * pstCtx      = (ST_DrvVencCtx *)pstInstHandle;
    ST_HalSeqParam *pstSeqParam = &pstCtx->stSeqParam;

    pstSeqParam->u8RecRefRingEnable = bRecRefRingEnable;
    pstSeqParam->stPartialUpdate.eBitFlag |= E_HAL_PART_UPDATE_SEQ;
    return 0;
}

MI_S32 MI_VENC_Wrapper_SetFrameConfig(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_FrameCfg_t *pstVEncFrameCfg)
{
    *(MI_U32 *)((int)pstInstHandle + 0x6c) = pstVEncFrameCfg->u32IFrmSizeThr;
    *(MI_U32 *)((int)pstInstHandle + 0x70) = pstVEncFrameCfg->u32PFrmSizeThr;
    *(u32 *)((int)pstInstHandle + 0xe58) = *(u32 *)((int)pstInstHandle + 0xe58) | 1;
    return 0;
}

MI_S32 MI_VENC_Wrapper_SetUserData(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_UserData_t *pstVencUserData)
{
    ST_DrvVencCtx *pstCtx = (ST_DrvVencCtx *)pstInstHandle;

    return _VencWrapperUserData(pstCtx, pstCtx->eVencEngType, pstVencUserData);
}

MI_S32 MI_VENC_Wrapper_SetBindNextInst(MHAL_VENC_INST_HANDLE pstInstHandle, MS_BOOL bBind, MHAL_VENC_INST_HANDLE phNextInst)
{
    u32 v3;
    int iVar1;
    u32 v2;
    void *pvVar2;
    int iVar3;
    u32 v4;
    u32 v5;
    ST_DrvVencCtx *pstCtx = (void *)pstInstHandle;
    ST_DrvVencCtx *pstNextCtx = (void *)phNextInst;

    if (pstNextCtx == NULL)
    {
        VenLogE("NULL channel. id=%d\n",(u32)pstCtx->stSeqParam.u8CtxId);
    }
    else
    {
        v2 = (u32)pstCtx->stSeqParam.stResParam.u16EncWidth;
        v3 = (u32)pstNextCtx->stSeqParam.stResParam.u16EncWidth;
        v4 = (u32)pstCtx->stSeqParam.stResParam.u16EncHeight;
        v5 = (u32)pstNextCtx->stSeqParam.stResParam.u16EncHeight;
        if ((v3 <= v2) && (v5 <= v4))
        {
            pvVar2 = pstCtx->pDrvVencDev;
            if (bBind != 0)
            {
                pstCtx->pstNextCtx = pstNextCtx;
                pstNextCtx->pstPrevCtx = pstCtx;
                pstCtx->stSeqParam.u8NextCtxId = pstNextCtx->u8CtxId;
                pstNextCtx->stSeqParam.u8PrevCtxId = pstCtx->stSeqParam.u8CtxId;
                *(u32 *)((int)pvVar2 + 0x7f4) = *(u32 *)((int)pvVar2 + 0x7f4) | 2;
                *(u16 *)((char *)&iVar1 + 0) = pstCtx->stSeqParam.stResParam.u16EncWidth;
                *(u16 *)((char *)&iVar1 + 2) = pstCtx->stSeqParam.stResParam.u16EncHeight;
                *(u16 *)((char *)&iVar3 + 0) = pstCtx->stSeqParam.stResParam.u16SourceWidth;
                *(u16 *)((char *)&iVar3 + 2) = pstCtx->stSeqParam.stResParam.u16SourceHeight;
                if (iVar1 != iVar3)
                {
                    VenLogW("close crop in sub ring.ctx %d next bind %d\n", (u32)pstCtx->stSeqParam.u8CtxId,(u32)pstNextCtx->u8CtxId);
                    _VencWrapperSetCropInfo(&pstCtx->stSeqParam.stResParam,0,0, (u32)pstCtx->stSeqParam.stResParam.u16SourceWidth, (u32)pstCtx->stSeqParam.stResParam.u16SourceHeight);
                }
                return 0;
            }
            pstCtx->pstNextCtx = NULL;
            pstNextCtx->pstPrevCtx = NULL;
            pstCtx->stSeqParam.u8NextCtxId = 0xff;
            pstNextCtx->stSeqParam.u8PrevCtxId = 0xff;
            *(u32 *)((int)pvVar2 + 0x7f4) = *(u32 *)((int)pvVar2 + 0x7f4) & 0xfffffffd;
            return 0;
        }
        VenLogE("bind %d and %d resolution invalid. prev res(%d, %d), next res(%d, %d)\n", (u32)pstCtx->stSeqParam.u8CtxId,(u32)pstNextCtx->u8CtxId,v2,v3,v4,v5);
    }
    return 8;
}

MS_S32 MI_VENC_Wrapper_SetProfile(MHAL_VENC_INST_HANDLE pstInstHandle, MS_U32 u32Profile)
{
    u16 uVar1;
    E_AVC_PROFILE EVar2;
    ST_DrvVencCtx *pstCtx = (void *)pstInstHandle;

    if (u32Profile == 0)
    {
        EVar2 = E_AVC_PROFILE_BP;
    }
    else if (u32Profile == 1)
    {
        EVar2 = E_AVC_PROFILE_MP;
    }
    else
    {
        if (u32Profile != 2)
            VenLogW("%s %d.set avc profile %d error, use hp\n","mi_venc_wrapper.c",0x7ce,u32Profile);
        EVar2 = E_AVC_PROFILE_HP;
    }
    if (pstCtx->stSeqParam.stProfileFeature.eProfile == EVar2)
        return 0;
    pstCtx->stSeqParam.stProfileFeature.eProfile = EVar2;
    if (EVar2 == E_AVC_PROFILE_BP)
    {
        uVar1 = 0;
    }
    else if (EVar2 == E_AVC_PROFILE_MP)
    {
        uVar1 = 1;
    }
    else
    {
        if (EVar2 != E_AVC_PROFILE_HP)
            goto LAB_60016d48;
        uVar1 = 0x101;
    }
    pstCtx->stSeqParam.stProfileFeature.u8EntropyMode = (s8)uVar1;
    pstCtx->stSeqParam.stProfileFeature.u8Transform8x8Flag = (s8)((u16)uVar1 >> 8);
LAB_60016d48:
    pstCtx->stFrameParam.u8ForceIFlag = 1;
    pstCtx->stFrameParam.u8EncHeaderFlag = 1;
    *(u32 *)&pstCtx->stSeqParam.stPartialUpdate.eBitFlag = (int)pstCtx->stSeqParam.stPartialUpdate.eBitFlag | E_HAL_PART_UPDATE_SEQ;
    return 0;
}

MS_S32 MI_VENC_Wrapper_SetDevClk(MS_U32 u32DevId, MS_U32 u32ClkRate, MS_U32 u32ClkIdx)
{
    ST_DrvVencDev *pSVar1;
    int iVar2;
    ST_DrvVencEnv *pstDrvVencEnv;

    pSVar1 = DrvVenc50GetDev(u32DevId);
    pstDrvVencEnv = &pSVar1->stDrvVencEnv;
    if (u32ClkRate == 0)
        return 3;
    if (u32ClkIdx == 0)
    {
        iVar2 = DrvVencDevResourceClkSet(pstDrvVencEnv,0,u32ClkRate);
        if (iVar2 == 0)
        {
            iVar2 = DrvVencDevResourceClkSet(pstDrvVencEnv,2,u32ClkRate);
            if (iVar2 == 0)
            {
                iVar2 = DrvVencDevResourceClkSet(pstDrvVencEnv,3,u32ClkRate);
                if (iVar2 == 0)
                    return 0;
                iVar2 = 3;
            }
            else
                iVar2 = 2;
        }
        else
            iVar2 = 0;
        VenLogE("dev[%d] error: set ven clk %d type %d failed\n",u32DevId,u32ClkRate,iVar2);
    }
    else
    {
        if ((u32ClkIdx != 1) || (iVar2 = DrvVencDevResourceClkSet(pstDrvVencEnv,1,u32ClkRate), iVar2 == 0))
            return 0;
        VenLogE("dev[%d] error: set risc clk %d failed\n",u32DevId,u32ClkRate);
    }
    return -1;
}

MS_S32 MI_VENC_Wrapper_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *ppstDevHandle)
{
    ST_DrvVencDev *pstDrvVencDev;
    int iVar1;
    MS_S32 MVar2;
    uint32 u32ClkIdx;
    uint32 *puVar3;

    pstDrvVencDev = DrvVenc50GetDev(u32DevId);
    if (pstDrvVencDev == NULL)
    {
        MVar2 = 2;
        VenLogE("[%s %d] dev is 0]\n","mi_venc_wrapper.c",0x86c);
    }
    else if (pstDrvVencDev->u8DevInited == 0)
    {
        pstDrvVencDev->u16RegisterNum = 0x1a5;
        u32ClkIdx = 0;
        puVar3 = pstDrvVencDev->stDrvVencEnv.u32CurClockRate;
        do
        {
            iVar1 = DrvVencDevResourceClkSet(&pstDrvVencDev->stDrvVencEnv,u32ClkIdx,*puVar3);
            if (iVar1 != 0)
            {
                VenLogE("[%s %d] dev[%d] fail\n","mi_venc_wrapper.c",0x883,u32DevId);
                return -1;
            }
            u32ClkIdx = u32ClkIdx + 1;
            puVar3 = puVar3 + 1;
        } while (u32ClkIdx != 5);
        iVar1 = DrvVencDevResourceClkOn(&pstDrvVencDev->stDrvVencEnv,1);
        MVar2 = 0;
        if (iVar1 == 0)
        {
            DrvVencDevInit(pstDrvVencDev,u32DevId);
            DrvVencDev50Init(pstDrvVencDev);
            pstDrvVencDev->u8DevInited = 1;
            pstDrvVencDev->u8UserCnt = pstDrvVencDev->u8UserCnt + 1;
            *ppstDevHandle = pstDrvVencDev;
        }
        else
            VenLogE("[%s %d] dev[%d] fail\n","mi_venc_wrapper.c",0x88a,u32DevId);
    }
    else
    {
        MVar2 = 0;
        pstDrvVencDev->u8UserCnt = pstDrvVencDev->u8UserCnt + 1;
        *ppstDevHandle = pstDrvVencDev;
    }
    return MVar2;
}

MS_S32 MI_VENC_Wrapper_DestroyDevice(MHAL_VENC_DEV_HANDLE pstDevHandle)
{
    ST_DrvVencDev *pstDrvVencDev = (ST_DrvVencDev *)pstDevHandle;

    if (pstDrvVencDev == NULL)
    {
        VenLogE("[%s %d] dev null]\n", VENC_FILE_NAME, 0x8a7);
        return E_MHAL_ERR_INVALID_CHNID;
    }
    pstDrvVencDev->u8UserCnt--;
    if (pstDrvVencDev->u8UserCnt == 0)
    {
        _VencWrapperDestroyCmdq(pstDrvVencDev);
        DrvVencDev50Release(pstDrvVencDev);
        pstDrvVencDev->u8DevInited = 0;
        if (DrvVencDevResourceClkOn(&pstDrvVencDev->stDrvVencEnv, 0) != 0)
        {
            VenLogE("[%s %d] dev[%d] fail\n", VENC_FILE_NAME, 0x8b5, pstDrvVencDev->u32DevId);
            return E_MHAL_ERR_SYS_NOTREADY;
        }
        if (g_s32VenMemAllcReleaseCnt != g_s32VenMemProbeAllcCnt)
        {
            VenLogW("%s %d.err relase=%d, probet=%d\n", VENC_FILE_NAME, 0x8bc, g_s32VenMemAllcReleaseCnt, g_s32VenMemProbeAllcCnt);
        }
    }
    return 0;
}

MS_S32 MI_VENC_Wrapper_Suspend(MHAL_VENC_DEV_HANDLE pstDevHandle)
{
    ST_DrvVencDev *pstDrvVencDev = (ST_DrvVencDev *)pstDevHandle;

    DrvVencDevSuspend(pstDrvVencDev);
    if (DrvVencDevResourceClkOn(&pstDrvVencDev->stDrvVencEnv, 0) != 0)
    {
        VenLogE("[%s %d] dev[%d] fail\n", VENC_FILE_NAME, 0x8cf, pstDrvVencDev->u32DevId);
        return E_MHAL_ERR_SYS_NOTREADY;
    }
    return 0;
}

MS_S32 MI_VENC_Wrapper_Resume(MHAL_VENC_DEV_HANDLE pstDevHandle)
{
    ST_DrvVencDev *pstDrvVencDev = (ST_DrvVencDev *)pstDevHandle;

    if (DrvVencDevResourceClkOn(&pstDrvVencDev->stDrvVencEnv, 1) != 0)
    {
        VenLogE("[%s %d] dev[%d] fail\n", VENC_FILE_NAME, 0x8dd, pstDrvVencDev->u32DevId);
        return 0;
    }
    DrvVencDevResume(pstDrvVencDev);
    return 0;
}

MS_S32 MI_VENC_Wrapper_SetDevMmaCb(MS_U32 u32DevId, MI_VENC_DRVCFG_DevConfig_t *pstDevCfg)
{
    ST_DrvVencDev *pstVencDev = DrvVenc50GetDev(u32DevId);

    if (pstDevCfg->Map == NULL || pstDevCfg->Unmap == NULL || pstDevCfg->AllocMma == NULL || pstDevCfg->FreeMma == NULL || pstDevCfg->Flush == NULL)
    {
        VenLogE("MMA cb func is 0\n");
        return E_MHAL_ERR_NULL_PTR;
    }
    pstVencDev->stVencMmaCb.Alloc            = (void *)pstDevCfg->AllocMma;
    pstVencDev->stVencMmaCb.Free             = (void *)pstDevCfg->FreeMma;
    pstVencDev->stVencMmaCb.Map              = (void *)pstDevCfg->Map;
    pstVencDev->stVencMmaCb.Unmap            = (void *)pstDevCfg->Unmap;
    pstVencDev->stVencMmaCb.Flush            = (void *)pstDevCfg->Flush;
    pstVencDev->stVencMmaCb.GetMMaHeapName   = (void *)pstDevCfg->GetMMaHeapName;
    pstVencDev->stVencMmaCb.SetMiuProtectMMa = (void *)pstDevCfg->SetMiuProtectMMa;
    pstVencDev->stVencMmaCb.pMmaHandle       = pstDevCfg->pMmaHandle;
    return 0;
}

MS_S32 MI_VENC_Wrapper_SetVui(MHAL_VENC_INST_HANDLE pstInstHandle, void *pstParam)
{
    ST_DrvVencCtx * pstCtx      = (ST_DrvVencCtx *)pstInstHandle;
    ST_HalSeqParam *pstSeqParam = &pstCtx->stSeqParam;

    if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_AVC)
    {
        ST_HalMfeVui *          pstMfeVui  = &pstSeqParam->stMfeVui;
        MI_VENC_ParamH264Vui_t *pstH264Vui = (MI_VENC_ParamH264Vui_t *)pstParam;

        pstMfeVui->stAspectRatioInfo.u8AspectRatioInfoPresentFlag = pstH264Vui->stVuiAspectRatio.u8AspectRatioInfoPresentFlag;
        pstMfeVui->stAspectRatioInfo.u8AspectRatioIdc             = pstH264Vui->stVuiAspectRatio.u8AspectRatioIdc;
        pstMfeVui->stAspectRatioInfo.u16SarW                      = pstH264Vui->stVuiAspectRatio.u16SarWidth;
        pstMfeVui->stAspectRatioInfo.u16SarH                      = pstH264Vui->stVuiAspectRatio.u16SarHeight;
        pstMfeVui->stOverscanInfo.s8OverscanInfoPresentFlag       = pstH264Vui->stVuiAspectRatio.u8OverscanInfoPresentFlag;
        pstMfeVui->stOverscanInfo.s8OverscanAppropriateFlag       = pstH264Vui->stVuiAspectRatio.u8OverscanAppropriateFlag;
        pstMfeVui->stTimingInfo.u8TimingInfoPres                  = pstH264Vui->stVuiTimeInfo.u8TimingInfoPresentFlag;
        pstMfeVui->stTimingInfo.u32NumUnitsInTick                 = pstH264Vui->stVuiTimeInfo.u32NumUnitsInTick;
        pstMfeVui->stTimingInfo.u32TimeScale                      = pstH264Vui->stVuiTimeInfo.u32TimeScale;
        pstMfeVui->stTimingInfo.u8FixedFrameRate                  = pstH264Vui->stVuiTimeInfo.u8FixedFrameRateFlag;
        pstMfeVui->stVideoSignal.s8VideoSignalPres                = pstH264Vui->stVuiVideoSignal.u8VideoSignalTypePresentFlag;
        pstMfeVui->stVideoSignal.s8VideoFormat                    = pstH264Vui->stVuiVideoSignal.u8VideoFormat;
        pstMfeVui->stVideoSignal.s8VideoFullRange                 = pstH264Vui->stVuiVideoSignal.u8VideoFullRangeFlag;
        pstMfeVui->stVideoSignal.s8ColourDescPres                 = pstH264Vui->stVuiVideoSignal.u8ColourDescriptionPresentFlag;
        pstMfeVui->stVideoSignal.s8ColourPrimaries                = pstH264Vui->stVuiVideoSignal.u8ColourPrimaries;
        pstMfeVui->stVideoSignal.s8TransfCharacter                = pstH264Vui->stVuiVideoSignal.u8TransferCharacteristics;
        pstMfeVui->stVideoSignal.s8MatrixCoeffs                   = pstH264Vui->stVuiVideoSignal.u8MatrixCoefficients;
        if (pstMfeVui->stTimingInfo.u8TimingInfoPres && (pstMfeVui->stTimingInfo.u32NumUnitsInTick == 0 || pstMfeVui->stTimingInfo.u32TimeScale == 0))
        {
            uint32 u32FrameRateNum = pstSeqParam->stRcParam.u32SrcFrmRateNum;
            uint32 u32FrameRateDen = pstSeqParam->stRcParam.u32SrcFrmRateDen;

            pstMfeVui->stTimingInfo.u32NumUnitsInTick = VENC_VUI_UNITS_IN_TICK;
            pstMfeVui->stTimingInfo.u32TimeScale      = u32FrameRateNum * VENC_VUI_UNITS_IN_TICK / u32FrameRateDen * 2;
        }
    }
    else if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_HEVC)
    {
        ST_HalMheVui *          pstMheVui  = &pstSeqParam->stMheVui;
        MI_VENC_ParamH265Vui_t *pstH265Vui = (MI_VENC_ParamH265Vui_t *)pstParam;

        pstMheVui->stAspectRatioInfo.s8AspectRatioInfoPresentFlag = pstH265Vui->stVuiAspectRatio.u8AspectRatioInfoPresentFlag;
        pstMheVui->stAspectRatioInfo.u8AspectRatioIdc             = pstH265Vui->stVuiAspectRatio.u8AspectRatioIdc;
        pstMheVui->stAspectRatioInfo.u16SarW                      = pstH265Vui->stVuiAspectRatio.u16SarWidth;
        pstMheVui->stAspectRatioInfo.u16SarH                      = pstH265Vui->stVuiAspectRatio.u16SarHeight;
        pstMheVui->stOverscanInfo.s8OverscanInfoPresentFlag       = pstH265Vui->stVuiAspectRatio.u8OverscanInfoPresentFlag;
        pstMheVui->stOverscanInfo.s8OverscanAppropriateFlag       = pstH265Vui->stVuiAspectRatio.u8OverscanAppropriateFlag;
        pstMheVui->stTimingInfo.u8TimingInfoPres                  = pstH265Vui->stVuiTimeInfo.u8TimingInfoPresentFlag;
        pstMheVui->stTimingInfo.u32NumUnitsInTick                 = pstH265Vui->stVuiTimeInfo.u32NumUnitsInTick;
        pstMheVui->stTimingInfo.u32TimeScale                      = pstH265Vui->stVuiTimeInfo.u32TimeScale;
        pstMheVui->stVideoSignal.s8VideoSignalPres                = pstH265Vui->stVuiVideoSignal.u8VideoSignalTypePresentFlag;
        pstMheVui->stVideoSignal.s8VideoFormat                    = pstH265Vui->stVuiVideoSignal.u8VideoFormat;
        pstMheVui->stVideoSignal.s8VideoFullRange                 = pstH265Vui->stVuiVideoSignal.u8VideoFullRangeFlag;
        pstMheVui->stVideoSignal.s8ColourDescPres                 = pstH265Vui->stVuiVideoSignal.u8ColourDescriptionPresentFlag;
        pstMheVui->stVideoSignal.s8ColourPrimaries                = pstH265Vui->stVuiVideoSignal.u8ColourPrimaries;
        pstMheVui->stVideoSignal.s8TransfCharacter                = pstH265Vui->stVuiVideoSignal.u8TransferCharacteristics;
        pstMheVui->stVideoSignal.s8MatrixCoeffs                   = pstH265Vui->stVuiVideoSignal.u8MatrixCoefficients;
        if (pstMheVui->stTimingInfo.u8TimingInfoPres && (pstMheVui->stTimingInfo.u32NumUnitsInTick == 0 || pstMheVui->stTimingInfo.u32TimeScale == 0))
        {
            uint32 u32FrameRateNum = pstSeqParam->stRcParam.u32SrcFrmRateNum;
            uint32 u32FrameRateDen = pstSeqParam->stRcParam.u32SrcFrmRateDen;

            pstMheVui->stTimingInfo.u32NumUnitsInTick = VENC_VUI_UNITS_IN_TICK;
            pstMheVui->stTimingInfo.u32TimeScale      = u32FrameRateNum * VENC_VUI_UNITS_IN_TICK / u32FrameRateDen;
        }
    }
    pstCtx->stFrameParam.u8EncHeaderFlag = 1;
    return 0;
}

MS_S32 MI_VENC_Wrapper_SetParamDefloat(MHAL_VENC_INST_HANDLE pstInstHandle, MS_U8 u8DefloatLevel)
{
    E_DEFLOAT_MODE v3;
    u32 uVar1;
    u32 uVar2;
    ST_DrvVencCtx *pstCtx = (void *)pstInstHandle;

    v3 = (E_DEFLOAT_MODE)u8DefloatLevel;
    if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_HEVC)
    {
        if (v3 < E_DEFLOAT_MODE_MAX)
        {
            pstCtx->stSeqParam.stVenDefloatParam.enDefloatMode = v3;
            uVar1 = (u32)pstCtx->stSeqParam.stPartialUpdate.eBitFlagKeep;
            *(u32 *)&pstCtx->stSeqParam.stPartialUpdate.eBitFlag = (int)pstCtx->stSeqParam.stPartialUpdate.eBitFlag | E_HAL_PART_UPDATE_SEQ;
            uVar2 = *(u32 *)((int)&pstCtx->stSeqParam.stPartialUpdate.eBitFlagKeep + 4);
            if ((v3 == E_DEFLOAT_MODE_CLOSE) && (pstCtx->stSeqParam.u8TmvpEnable == 0))
            {
                *(u32 *)&pstCtx->stSeqParam.stPartialUpdate.eBitFlagKeep = uVar1 & 0xfffffffb;
            }
            else
            {
                *(u32 *)&pstCtx->stSeqParam.stPartialUpdate.eBitFlagKeep = uVar1 | E_HAL_PART_UPDATE_TMVP;
                *(u32 *)((int)&pstCtx->stSeqParam.stPartialUpdate.eBitFlagKeep + 4) = uVar2;
            }
            return 0;
        }
        VenLogE("%s %d. id %d defloat param %d invalid\n","mi_venc_wrapper.c",0x9ab, (u32)pstCtx->stSeqParam.u8CtxId,v3);
    }
    else
        VenLogE("[%s %d] codec:0x%x not support defloat\n","mi_venc_wrapper.c",0x998, pstCtx->eVencEngType);
    return 3;
}

MS_S32 MI_VENC_Wrapper_SetParamDeflicker(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_DeBreathCfg_t *pstVencDeflicker)
{
    ST_DrvVencCtx *          pstCtx               = (ST_DrvVencCtx *)pstInstHandle;
    ST_HalSeqParam *         pstSeqParam          = &pstCtx->stSeqParam;
    ST_HalDeflickerSeqParam *pstDeflickerSeqParam = &pstSeqParam->stDeflickerSeqParam;

    pstDeflickerSeqParam->u8SeqDeflickerEnable = pstVencDeflicker->bEnable;
    pstDeflickerSeqParam->eDeflickerHwLevel    = 7 - pstVencDeflicker->u8Strength0;
    if (pstVencDeflicker->bEnable && pstDeflickerSeqParam->u8RcDeflickerLevel != pstVencDeflicker->u8Strength1)
    {
        pstSeqParam->u8RcChanged = 1;
    }
    pstDeflickerSeqParam->u8RcDeflickerLevel = pstVencDeflicker->u8Strength1;
    pstSeqParam->stPartialUpdate.eBitFlag |= E_HAL_PART_UPDATE_DEFLICKER;
    if (pstDeflickerSeqParam->u8SeqDeflickerEnable)
    {
        pstSeqParam->stPartialUpdate.eBitFlagKeep |= E_HAL_PART_UPDATE_DEFLICKER;
    }
    else
    {
        pstSeqParam->stPartialUpdate.eBitFlagKeep &= ~E_HAL_PART_UPDATE_DEFLICKER;
    }
    return 0;
}

MS_S32 MI_VENC_Wrapper_SetDevIsrCb(MHAL_VENC_DEV_HANDLE pstDevHandle, void *funcIsrCb)
{
    ST_DrvVencDev *pstVencDev = (ST_DrvVencDev *)pstDevHandle;

    if (pstVencDev)
    {
        pstVencDev->pIsrCB = funcIsrCb;
    }
    return 0;
}

MS_S32 MI_VENC_Wrapper_SetDevResetCb(MHAL_VENC_DEV_HANDLE pstDevHandle, void *funcResetCb)
{
    MS_S32 MVar1;

    if (funcResetCb == NULL)
    {
        VenLogE("%s %d. venc param is 0\n","mi_venc_wrapper.c",0x9de);
        MVar1 = 6;
    }
    else
    {
        MVar1 = 0;
        if (pstDevHandle != (MHAL_VENC_DEV_HANDLE)0x0)
        {
            *(void **)((int)pstDevHandle + 0x698) = funcResetCb;
            MVar1 = 0;
        }
    }
    return MVar1;
}

MS_S32 MI_VENC_Wrapper_SetDevMaxRes(MS_U32 u32DevId, MI_VENC_IMPL_Dev_e eType, MS_U32 u32MaxWidth, MS_U32 u32MaxHeight)
{
    ST_DrvVencDev *pSVar1;
    short sVar2;
    u32 v2;
    int v3;

    pSVar1 = DrvVenc50GetDev(u32DevId);
    if ((pSVar1 == NULL) || (pSVar1->u8DevInited == 0))
    {
        if (eType < E_MI_VENC_IMPL_DEV_AV1)
        {
            sVar2 = 0;
            v3 = 0x880;
            v2 = 0xf00;
        }
        else if (eType == E_MI_VENC_IMPL_DEV_AV1)
        {
            v3 = 0;
            v2 = 0;
            sVar2 = 1;
        }
        else
        {
            VenLogW("unknown codec type %d, set to 26x\n",eType);
            sVar2 = 0;
            v3 = 0;
            v2 = 0;
        }
        if ((v2 < u32MaxWidth) || (v2 * v2 <= u32MaxHeight * u32MaxWidth && u32MaxHeight * u32MaxWidth - v2 * v2 != 0))
        {
            VenLogW("illegal w&h (%d %d). use default(%d %d)\n",u32MaxWidth,u32MaxHeight,v2,v3);
            pSVar1->u16MaxWidth[sVar2] = (uint16)v2;
            pSVar1->u16MaxHeight[sVar2] = (uint16)v3;
        }
        else
        {
            pSVar1->u16MaxWidth[sVar2] = (uint16)u32MaxWidth;
            pSVar1->u16MaxHeight[sVar2] = (uint16)u32MaxHeight;
        }
    }
    else
        VenLogW("not support set E_MHAL_VENC_MAX_ENCODE_RESOLUTION,set before createdev\n");
    return 0;
}

MS_S32 MI_VENC_Wrapper_DevPreReset(MHAL_VENC_DEV_HANDLE pstDevHandle, MI_VENC_IMPL_PreResetResult_e *pePreResetResult)
{
    E_CODEC_RET EVar1;
    int iVar2;
    MI_VENC_IMPL_Reset_Status_t stResetStatus;
    ST_DrvVencDev *pstVencDev = (void *)pstDevHandle;

    EVar1 = DrvVencPreReset(pstVencDev);
    if (EVar1 == E_CODEC_RET_SUCCESS)
    {
        iVar2 = DrvVencDevResourceClkOn(&pstVencDev->stDrvVencEnv,0);
        if (iVar2 == 0)
        {
            pstVencDev->u8PreReset = 1;
            *pePreResetResult = E_MI_VENC_IMPL_PRE_RESET_SUCCEED;
            stResetStatus.eResetSts = E_MI_VENC_IMPL_DEV_PRE_RESET_SUCCEED;
            EVar1 = E_CODEC_RET_SUCCESS;
            if (pstVencDev->pResetCB != NULL)
            {
                stResetStatus.phDev = pstVencDev;
                (*pstVencDev->pResetCB)(0,&stResetStatus);
            }
        }
        else
        {
            VenLogE("[%s %d] dev[%d] fail\n","mi_venc_wrapper.c",0xa2c,pstVencDev->u32DevId);
            *pePreResetResult = E_MI_VENC_IMPL_PRE_RESET_FAIL;
        }
    }
    else
    {
        VenLogE("[%s %d] dev[%d] pre reset fail\n","mi_venc_wrapper.c",0xa26,pstVencDev->u32DevId);
        *pePreResetResult = E_MI_VENC_IMPL_PRE_RESET_FAIL;
    }
    return EVar1;
}

MS_S32 MI_VENC_Wrapper_DevReset(MHAL_VENC_DEV_HANDLE pstDevHandle, MI_VENC_IMPL_ResetResult_e *peResetResult)
{
    E_CODEC_RET EVar1;
    char *pu8Fmt;
    u32 uVar2;
    void *pvVar3;
    MS_S32 MVar4;
    MI_VENC_IMPL_Reset_Status_t stResetStatus;
    ST_DrvVencDev *pstVencDev = (void *)pstDevHandle;

    pvVar3 = pstVencDev->pHwTimeoutInst;
    stResetStatus.phDev = pstVencDev;
    if (pvVar3 == NULL)
    {
        if (pstVencDev->u8PreReset == 0)
        {
            uVar2 = 0xa64;
            pu8Fmt = "[%s %d] dev reset without pre reset\n";
        }
        else
        {
            stResetStatus.phInst = (MHAL_VENC_INST_HANDLE)DrvVencDevResourceClkOn(&pstVencDev->stDrvVencEnv,1);
            if (stResetStatus.phInst == (MHAL_VENC_INST_HANDLE)0x0)
            {
                DrvVencDev50Init(pstVencDev);
                *peResetResult = E_MI_VENC_IMPL_RESET_SUCCEED;
                stResetStatus.eResetSts = E_MI_VENC_IMPL_DEV_RESET_SUCCEED;
                pstVencDev->pHwTimeoutInst = NULL;
                pstVencDev->u8PreReset = 0;
                if (pstVencDev->pResetCB != NULL)
                {
                    (*pstVencDev->pResetCB)(0,&stResetStatus);
                    return 0;
                }
                goto LAB_600173c6;
            }
            uVar2 = 0xa69;
            pu8Fmt = "[%s %d] dev fail\n";
        }
        VenLogE(pu8Fmt,"mi_venc_wrapper.c",uVar2);
        MVar4 = 1;
    }
    else
    {
        *(int *)((int)pvVar3 + 0x23c4) = *(int *)((int)pvVar3 + 0x23c4) + 1;
        EVar1 = DrvVencAbortFrame(pstVencDev, (*(u8 *)((int)pvVar3 + 0xe2c) & 0x3f) | (u8)(*(int *)((int)pvVar3 + 0x1c2c) << 6), (ST_HalFrameParam *)((int)pvVar3 + 0x1c00));
        pstVencDev->pHwTimeoutInst = NULL;
        if (EVar1 == E_CODEC_RET_SUCCESS)
        {
            CamOsMemset(*(void **)((int)pvVar3 + 0x1810),0,*(u32 *)((int)pvVar3 + 0x1808));
            if (*(void **)((int)pvVar3 + 0x40) == NULL)
            {
                CamOsMemFlush(*(void **)((int)pvVar3 + 0x1810),*(u32 *)((int)pvVar3 + 0x1808));
            }
            else
                ((int (*)(void *, u32))*(void **)((int)pvVar3 + 0x40))(*(void **)((int)pvVar3 + 0x1810), *(u32 *)((int)pvVar3 + 0x1808));
            *peResetResult = E_MI_VENC_IMPL_RESET_SUCCEED;
            stResetStatus.eResetSts = E_MI_VENC_IMPL_TASK_NORMAL;
        }
        else
        {
            *peResetResult = E_MI_VENC_IMPL_RESET_FAIL;
            stResetStatus.eResetSts = E_MI_VENC_IMPL_DEV_HANG;
            VenLogE("[%s %d] cancel ctx[%d] frame%d fail\n","mi_venc_wrapper.c",0xa4e, (u32)*(u8 *)((int)pvVar3 + 0xe2c),*(int *)((int)pvVar3 + 0x1c2c));
        }
        if (pstVencDev->pResetCB != NULL)
        {
            stResetStatus.phInst = pvVar3;
            (*pstVencDev->pResetCB)(0,&stResetStatus);
        }
    LAB_600173c6:
        MVar4 = 0;
    }
    return MVar4;
}

MS_S32 MI_VENC_Wrapper_GetDevCmdqBufLen(MS_U32 *pu32CmdqBufLen)
{
    ST_DrvVencDev *pstDrvVencDev = DrvVenc50GetDev(0);
    uint32         u32CmdqBufLen = VENC_CMDQ_BUF_LEN;
    int            i;

    if (pstDrvVencDev != NULL)
    {
        for (i = 0; i < 2; i++)
        {
            if (pstDrvVencDev->pau8VencHvsdFilterTable[i][0] != NULL)
            {
                u32CmdqBufLen = VENC_CMDQ_BUF_LEN_FILTER;
                break;
            }
        }
    }
    *pu32CmdqBufLen = u32CmdqBufLen;
    return 0;
}

static E_CODEC_RET _DrvVencGetMapBuf(ST_DrvVencCtx *pstCtx)
{
    ST_VencMiuProtectAttr *pSVar1;
    E_CODEC_RET EVar2;
    u32 uVar3;
    u32 uVar4;
    void *pvVar5;
    ST_VencBuf *pSVar6;
    u32 uVar7;
    int iVar8;
    ST_VencBuf stTempBuf;
    char u8BufName[32];

    pvVar5 = pstCtx->pDrvVencDev;
    pSVar1 = DrvVenc50MmaGetST_VencMiuProtectAttr();
    uVar4 = (u32)pstCtx->stSeqParam.u8CtxId;
    pSVar6 = &pstCtx->stSeqParam.stRegMapBuf;
    if (uVar4 < pSVar1->u32VencMaxMiuProtectChn)
    {
        uVar3 = uVar4 * 0x1000;
        pstCtx->stSeqParam.stRegMapBuf.pVirtAddr = (void *)(*(int *)((int)pvVar5 + 0x6a8) + uVar4 * 0x1000);
        uVar4 = uVar4 * 0x300;
        uVar7 = *(u32 *)((int)pvVar5 + 0x6b0);
        iVar8 = *(int *)((int)pvVar5 + 0x6b4);
        pSVar6->u32Size = 0x1000;
        *(u32 *)&pstCtx->stSeqParam.stRegMapBuf.u64PhyAddr = uVar7 + uVar3;
        *(u32 *)((int)&pstCtx->stSeqParam.stRegMapBuf.u64PhyAddr + 4) = iVar8 + (u32)((u32)(uVar7) + (u32)(uVar3) < (u32)(uVar7));
        pstCtx->stSeqParam.stDumpRegMapBuf.pVirtAddr = (void *)(*(int *)((int)pvVar5 + 0x6c0) + uVar4) ;
        uVar7 = *(u32 *)((int)pvVar5 + 0x6c8);
        iVar8 = *(int *)((int)pvVar5 + 0x6cc);
        *(u32 *)&pstCtx->stSeqParam.stDumpRegMapBuf.u64PhyAddr = uVar7 + uVar4;
        *(u32 *)((int)&pstCtx->stSeqParam.stDumpRegMapBuf.u64PhyAddr + 4) = iVar8 + (u32)((u32)(uVar7) + (u32)(uVar4) < (u32)(uVar7));
        pstCtx->stSeqParam.stDumpRegMapBuf.u32Size = 0x300;
        pstCtx->stSeqParam.stFrameDumpMapBuf.pVirtAddr = (void *)(*(int *)((int)pvVar5 + 0x6d8) + uVar3);
        uVar4 = *(u32 *)((int)pvVar5 + 0x6e0);
        iVar8 = *(int *)((int)pvVar5 + 0x6e4);
        *(u32 *)&pstCtx->stSeqParam.stFrameDumpMapBuf.u64PhyAddr = uVar4 + uVar3;
        *(u32 *)((int)&pstCtx->stSeqParam.stFrameDumpMapBuf.u64PhyAddr + 4) = iVar8 + (u32)((u32)(uVar4) + (u32)(uVar3) < (u32)(uVar4));
        pstCtx->stSeqParam.stFrameDumpMapBuf.u32Size = 0x1000;
    }
    else
    {
        u8BufName[0] = 0;
        u8BufName[1] = 0;
        u8BufName[2] = 0;
        u8BufName[3] = 0;
        memset(u8BufName + 4,0,0x1c);
        stTempBuf.u32Size = 0x2300;
        CamOsSnprintf(u8BufName,0x20,"%s_%d_%d","ven_id10",(u32)pstCtx->u8VenDevId, (u32)pstCtx->u8CtxId);
        EVar2 = DrvVenc50AllocateBuf(pstCtx->pDrvVencDev,(u32)pstCtx->u8CtxId,&stTempBuf,NULL,u8BufName, 1);
        if (EVar2 != E_CODEC_RET_SUCCESS)
        {
            VenLogE("%s %d. buffer fail, size %x, name %s\n","mi_venc_wrapper.c",0xabc,pSVar6->u32Size, u8BufName);
            return EVar2;
        }
        pstCtx->stSeqParam.stHwMapBuf.u32Size = stTempBuf.u32Size;
        pstCtx->stSeqParam.stHwMapBuf.u32Stride = stTempBuf.u32Stride;
        pstCtx->stSeqParam.stHwMapBuf.pVirtAddr = stTempBuf.pVirtAddr;
        *(u32 *)((u8 *)&pstCtx->stSeqParam.stHwMapBuf + 0xc) = *(u32 *)((char *)&stTempBuf + 12);
        pstCtx->stSeqParam.stHwMapBuf.u64PhyAddr = stTempBuf.u64PhyAddr;
        pstCtx->stSeqParam.stRegMapBuf.pVirtAddr = stTempBuf.pVirtAddr;
        pstCtx->stSeqParam.stRegMapBuf.u64PhyAddr = stTempBuf.u64PhyAddr;
        pSVar6->u32Size = 0x1000;
        pstCtx->stSeqParam.stDumpRegMapBuf.pVirtAddr = (void *)((int)stTempBuf.pVirtAddr + 0x1000);
        *(u32 *)&pstCtx->stSeqParam.stDumpRegMapBuf.u64PhyAddr = (u32)stTempBuf.u64PhyAddr + 0x1000;
        *(u32 *)((int)&pstCtx->stSeqParam.stDumpRegMapBuf.u64PhyAddr + 4) = *(u32 *)((char *)&stTempBuf.u64PhyAddr + 4) + (u32)(0xffffefff < (u32)stTempBuf.u64PhyAddr);
        pstCtx->stSeqParam.stDumpRegMapBuf.u32Size = 0x300;
        pstCtx->stSeqParam.stFrameDumpMapBuf.pVirtAddr = (void *)((int)stTempBuf.pVirtAddr + 0x1300);
        *(u32 *)&pstCtx->stSeqParam.stFrameDumpMapBuf.u64PhyAddr = (u32)stTempBuf.u64PhyAddr + 0x1300;
        *(u32 *)((int)&pstCtx->stSeqParam.stFrameDumpMapBuf.u64PhyAddr + 4) = *(u32 *)((char *)&stTempBuf.u64PhyAddr + 4) + (u32)(0xffffecff < (u32)stTempBuf.u64PhyAddr);
        pstCtx->stSeqParam.stFrameDumpMapBuf.u32Size = 0x1000;
        VenLogW("%s %d. dev%d ctx%d get reg_map_mm without protect\n","mi_venc_wrapper.c",0xad2, (u32)pstCtx->u8VenDevId,(u32)pstCtx->u8CtxId);
    }
    DrvVencCtxInitRegMapBufAddr(pstCtx);
    return E_CODEC_RET_SUCCESS;
}

MS_S32 MI_VENC_Wrapper_CreateInstance(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_INST_HANDLE *ppstInstHandle, MI_VENC_IMPL_Dev_e eCodecType, MI_U32 u32InstId)
{
    uint16 uVar1;
    uint8 uVar2;
    MS_S32 MVar3;
    char *pu8Fmt;
    E_CODEC_RET EVar4;
    E_VCODEC_TYPE eVencEngType;
    u32 uVar5;
    ST_DrvVencCtx *pstCtx;
    ST_DrvVencDev *pstDrvVencDev_0 = (void *)pstDevHandle;

    pstCtx = NULL;
    if (pstDrvVencDev_0 == NULL)
    {
        VenLogE("[%s_%d]pstDrvVencDev is 0\n","MI_VENC_Wrapper_CreateInstance",0xae4);
        MVar3 = 3;
        goto LAB_600174da;
    }
    if (eCodecType == E_MI_VENC_IMPL_DEV_H265)
    {
        uVar2 = _DrvVencCheckMheDisable();
        if (uVar2 != 1)
        {
            eVencEngType = E_VCODEC_TYPE_ENC_HEVC;
        LAB_6001753c:
            EVar4 = DrvVencCtxAcquire(&pstCtx,eVencEngType);
            if (EVar4 == E_CODEC_RET_SUCCESS)
            {
                CamOsMutexLock((void **)pstDrvVencDev_0);
                pstCtx->stSeqParam.u8PrevCtxId = 0xff;
                pstCtx->stSeqParam.u8NextCtxId = 0xff;
                pstCtx->u8CtxId = (uint8)u32InstId;
                pstCtx->stSeqParam.u8CtxId = (uint8)u32InstId;
                pstDrvVencDev_0->pContext[pstCtx->stSeqParam.u8CtxId] = pstCtx;
                pstDrvVencDev_0->u8ContextCnt = pstDrvVencDev_0->u8ContextCnt + 1;
                CamOsMutexUnlock((void **)pstDrvVencDev_0);
                pstCtx->u8VenDevId = (uint8)pstDrvVencDev_0->u32DevId;
                pstCtx->stSeqParam.pstEntropyBuf1 = &pstDrvVencDev_0->stEntropyBuf1;
                uVar1 = pstDrvVencDev_0->u16RegisterNum;
                pstCtx->pDrvVencDev = pstDrvVencDev_0;
                pstCtx->stSeqParam.u16RegisterNum = uVar1;
                pstCtx->pstDefaultRegBuf = pstDrvVencDev_0->pstDefaultRegBuf;
                pstCtx->stSeqParam.funcFlushCacheCb = (void *)pstDrvVencDev_0->stVencMmaCb.Flush;
                pstCtx->stSeqParam.pVenSadFbcdRingBase = pstDrvVencDev_0->pstVencIos->pVenSadFbcdRingBase;
                pstCtx->stSeqParam.pVenScdnBase = pstDrvVencDev_0->pstVencIos->pVenScndBase;
                pstCtx->stSeqParam.pGpctrlBase = pstDrvVencDev_0->pstVencIos->pEncGpCtrlBase;
                pstCtx->stSeqParam.pstRdoCdfInitValBuf = &pstDrvVencDev_0->stRdoCdfInitValBuf;
                pstCtx->stSeqParam.pstEntropyCdfInitValBuf = &pstDrvVencDev_0->stEntropyCdfInitValBuf;
                pstCtx->stSeqParam.u16MaxFrameSizeRatio = g_u16MaxFrameSizeRatio;
                EVar4 = _DrvVencGetMapBuf(pstCtx);
                if (EVar4 == E_CODEC_RET_SUCCESS)
                {
                    *ppstInstHandle = pstCtx;
                    MVar3 = 0;
                    goto LAB_600174da;
                }
                VenLogE("%s %d. split reg map buffer fail\n","mi_venc_wrapper.c",0xb38);
                pstCtx->pDrvVencDev = NULL;
            LAB_60017536:
                MVar3 = 3;
            }
            else
            {
                MVar3 = 2;
                VenLogE("[%s_%d]MheCtxAcquire fail\n","MI_VENC_Wrapper_CreateInstance",0xb1a);
            }
            if (pstCtx != NULL)
                DrvVencCtxRelease(pstCtx);
            goto LAB_600174da;
        }
        uVar5 = 0xaf0;
        pu8Fmt = "%s:%d not support 265.\n";
    }
    else if (eCodecType == E_MI_VENC_IMPL_DEV_AV1)
    {
        uVar5 = 0xb03;
        pu8Fmt = "%s:%d not support av1.\n";
    }
    else
    {
        if (eCodecType != E_MI_VENC_IMPL_DEV_H264)
        {
            VenLogE("[%s_%d] Unkonw eCodecType 0x%x\n","MI_VENC_Wrapper_CreateInstance",0xb13,eCodecType);
            goto LAB_60017536;
        }
        uVar2 = _DrvVencCheckMfeDisable();
        if (uVar2 != 1)
        {
            eVencEngType = E_VCODEC_TYPE_ENC_AVC;
            goto LAB_6001753c;
        }
        uVar5 = 0xafa;
        pu8Fmt = "%s:%d not support 264.\n";
    }
    VenLogE(pu8Fmt,"mi_venc_wrapper.c",uVar5);
    MVar3 = 8;
LAB_600174da:
    return MVar3;
}

MS_S32 MI_VENC_Wrapper_DestoryInstance(MHAL_VENC_INST_HANDLE pstInstHandle)
{
    ST_DrvVencCtx *pstCtx = (ST_DrvVencCtx *)pstInstHandle;
    ST_DrvVencDev *pstDrvVencDev;

    if (pstCtx == NULL)
    {
        VenLogE("[%s_%d]destory instance, ctx = 0\n", __FUNCTION__, 0xb55);
        return E_MHAL_ERR_INVALID_CHNID;
    }
    if (pstCtx->eInstStatus != E_DRV_INST_STATUS_CREATE)
    {
        VenLogW("%s:%d Force StreamOff u8CtxId=%d state:%d invalid\n", VENC_FILE_NAME, 0xb5b, pstCtx->stSeqParam.u8CtxId, pstCtx->eInstStatus);
        MI_VENC_wrapper_StreamOff(pstCtx);
    }
    pstDrvVencDev = (ST_DrvVencDev *)pstCtx->pDrvVencDev;
    if (pstDrvVencDev == NULL)
    {
        VenLogE("[%s_%d]destory instance vencdev = 0, id = %d\n", __FUNCTION__, 0xb61, pstCtx->stSeqParam.u8CtxId);
        return E_MHAL_ERR_INVALID_CHNID;
    }
    CamOsMutexLock(&pstDrvVencDev->stDevUserMutex);
    pstDrvVencDev->u8ContextCnt--;
    pstDrvVencDev->pContext[pstCtx->stSeqParam.u8CtxId] = NULL;
    CamOsMutexUnlock(&pstDrvVencDev->stDevUserMutex);
    DrvVencCtxRelease(pstCtx);
    return 0;
}

MS_S32 MI_VENC_Wrapper_SetIntraRefresh(MHAL_VENC_INST_HANDLE pstInstHandle, ST_HalIntraRefresh *pstVEncIntraRefreshCfg)
{
    ST_DrvVencCtx *     pstCtx          = (ST_DrvVencCtx *)pstInstHandle;
    ST_HalIntraRefresh *pstIntraRefresh = &pstCtx->stSeqParam.stIntraRefresh;

    if (pstIntraRefresh->u8IntraRefreshSeqEn != pstVEncIntraRefreshCfg->u8IntraRefreshSeqEn || pstIntraRefresh->u8IntraRefreshLineNum != pstVEncIntraRefreshCfg->u8IntraRefreshLineNum)
    {
        *pstIntraRefresh = *pstVEncIntraRefreshCfg;
        pstCtx->stSeqParam.stPartialUpdate.eBitFlag |= E_HAL_PART_UPDATE_CUSTOMER_MAP;
        pstCtx->stSeqParam.stCustomMapCfg.u8MapCfgChanged = 1;
    }
    return 0;
}

MS_S32 MI_VENC_Wrapper_SetDblk(MHAL_VENC_INST_HANDLE pstInstHandle, void *pstParam)
{
    int iVar1;

    if (*(int *)((int)pstInstHandle + 4) == 1)
    {
        *(s8 *)((int)pstInstHandle + 0x74) = (s8)*(u32 *)pstParam;
    }
    else
    {
        if (*(int *)((int)pstInstHandle + 4) != 2)
            return 0;
        iVar1 = *(int *)pstParam;
        *(s8 *)((int)pstInstHandle + 0x75) = (s8)iVar1;
        *(MI_BOOL *)((int)pstInstHandle + 0x76) = iVar1 == 0;
    }
    *(s8 *)((int)pstInstHandle + 0x77) = (s8)*(u32 *)((int)pstParam + 4);
    *(s8 *)((int)pstInstHandle + 0x78) = (s8)*(u32 *)((int)pstParam + 8);
    *(u32 *)((int)pstInstHandle + 0xe58) = *(u32 *)((int)pstInstHandle + 0xe58) | 0x10;
    return 0;
}

MS_S32 MI_VENC_Wrapper_SetSplitCtl(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_ParamSplit_t *pstSliceSplit)
{
    MI_U8 MVar1;
    MI_BOOL MVar2;

    if (*(int *)((int)pstInstHandle + 4) != 4)
        *(short *)((int)pstInstHandle + 0x8c) = (short)(pstSliceSplit->u32SliceRowCount >> 1);
    *(MI_VENC_SLICE_MODE_e *)((int)pstInstHandle + 0x90) = pstSliceSplit->eSliceMode;
    MVar1 = pstSliceSplit->u8SliceNum;
    *(MI_U8 *)((int)pstInstHandle + 0x89) = MVar1;
    MVar2 = pstSliceSplit->bSliceIrqEnable;
    *(MI_U8 *)((int)pstInstHandle + 0x8a) = MVar1;
    *(MI_BOOL *)((int)pstInstHandle + 0x88) = MVar2;
    *(u32 *)((int)pstInstHandle + 0xe58) = *(u32 *)((int)pstInstHandle + 0xe58) | 8;
    return 0;
}

MS_S32 MI_VENC_Wrapper_SetTrans(MHAL_VENC_INST_HANDLE pstInstHandle, MS_S32 s32CbQpOffset, MS_S32 s32CrQpOffset)
{
    E_VCODEC_TYPE v0;
    ST_DrvVencCtx *pstCtx = (void *)pstInstHandle;

    v0 = pstCtx->eVencEngType;
    if (v0 == E_VCODEC_TYPE_ENC_AVC)
    {
        pstCtx->stSeqParam.stTransParam.s8CbQpOffset = (int8)s32CbQpOffset;
    }
    else
    {
        if (v0 != E_VCODEC_TYPE_ENC_HEVC)
        {
            VenLogE("error codetype %d\n",v0);
            return 0;
        }
        pstCtx->stSeqParam.stTransParam.s8CbQpOffset = (int8)s32CbQpOffset;
        pstCtx->stSeqParam.stTransParam.s8CrQpOffset = (int8)s32CrQpOffset;
    }
    *(u32 *)&pstCtx->stSeqParam.stPartialUpdate.eBitFlag = (int)pstCtx->stSeqParam.stPartialUpdate.eBitFlag | E_HAL_PART_UPDATE_PPS_PARAM;
    return 0;
}

MS_S32 MI_VENC_Wrapper_SetRealTimeFps(MHAL_VENC_INST_HANDLE pstInstHandle, MI_U32 u32SourceRealtimeFps)
{
    ST_DrvVencCtx * pstCtx      = (ST_DrvVencCtx *)pstInstHandle;
    ST_HalSeqParam *pstSeqParam = &pstCtx->stSeqParam;

    if (pstSeqParam->u8RealTimeFps != u32SourceRealtimeFps)
    {
        pstSeqParam->u8RealTimeFps = u32SourceRealtimeFps;
    }
    return 0;
}

MS_S32 MI_VENC_Wrapper_SetInputMode(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_InputMode_e eInputMode)
{
    ST_DrvVencCtx * pstCtx      = (ST_DrvVencCtx *)pstInstHandle;
    ST_HalSeqParam *pstSeqParam = &pstCtx->stSeqParam;

    if (eInputMode == E_MI_VENC_IMPL_INPUT_RING)
    {
        pstSeqParam->stInputRing.u8InputRingEnable = 1;
        pstSeqParam->stInputRing.eInputRingBufMode = E_INPUT_RING_BUFFER_UDMA;
    }
    else
    {
        pstSeqParam->stInputRing.u8InputRingEnable = 0;
    }
    pstSeqParam->stPartialUpdate.eBitFlag |= E_HAL_PART_UPDATE_SEQ;
    return 0;
}

MS_S32 MI_VENC_Wrapper_SetInputCompressMode(MHAL_VENC_INST_HANDLE pstInstHandle, MI_SYS_CompressMode_e eCompressMode)
{
    MHAL_ErrCode_e  eErrCode    = 0;
    ST_DrvVencCtx * pstCtx      = (ST_DrvVencCtx *)pstInstHandle;
    ST_HalResParam *pstResParam = &pstCtx->stSeqParam.stResParam;
    ST_HalSeqParam *pstSeqParam = &pstCtx->stSeqParam;
    switch (eCompressMode)
    {
        case E_MI_SYS_COMPRESS_MODE_NONE:
            pstSeqParam->eInputCompressMode = E_COMPRESS_MODE_NONE;
            break;
        case E_MI_SYS_COMPRESS_MODE_IFC:
            pstSeqParam->eInputCompressMode = E_COMPRESS_MODE_IFC;
            if (pstResParam->u16EncWidth != pstResParam->u16SourceWidth || pstResParam->u16EncHeight != pstResParam->u16SourceHeight)
            {
                VenLogW("close crop in input ifc\n");
                _VencWrapperSetCropInfo(pstResParam, 0, 0, pstResParam->u16SourceWidth, pstResParam->u16SourceHeight);
            }
            pstResParam->u16CropX     = 0;
            pstResParam->u16CropY     = 0;
            pstResParam->u16EncWidth  = pstResParam->u16SourceWidth;
            pstResParam->u16EncHeight = pstResParam->u16SourceHeight;
            break;
        default:
            pstSeqParam->eInputCompressMode = E_COMPRESS_MODE_NONE;
            VenLogW("compress %d not support\n", eCompressMode);
            eErrCode = E_MHAL_ERR_NOT_SUPPORT;
            break;
    }
    pstSeqParam->stPartialUpdate.eBitFlag |= E_HAL_PART_UPDATE_SEQ;
    return eErrCode;
}

MS_S32 MI_VENC_Wrapper_GetResolution(MHAL_VENC_INST_HANDLE pstInstHandle, MI_U32 *pu32PicWidth, MI_U32 *pu32PicHeight)
{
    ST_DrvVencCtx * pstCtx      = (ST_DrvVencCtx *)pstInstHandle;
    ST_HalResParam *pstResParam = &pstCtx->stSeqParam.stResParam;

    *pu32PicWidth  = pstResParam->u16SourceWidth;
    *pu32PicHeight = pstResParam->u16SourceHeight;
    return 0;
}

MS_S32 MI_VENC_Wrapper_SetHskMode(MS_U32 u32DevId, uint8 u8EnableHskMode)
{
    ST_DrvVencDev *pstVencDev = DrvVenc50GetDev(u32DevId);

    DrvVencEnableHskMode(pstVencDev, u8EnableHskMode);
    return 0;
}

MS_S32 MI_VENC_Wrapper_GetNextFrameAttr(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_NextFrameAttr_t *pstVEncFrmAttr)
{
    ST_DrvVencCtx *   pstCtx        = (ST_DrvVencCtx *)pstInstHandle;
    ST_HalSeqParam *  pstSeqParam   = &pstCtx->stSeqParam;
    ST_HalFrameParam *pstFrameParam = &pstCtx->stFrameParam;

    pstVEncFrmAttr->eFrameType  = (MI_VENC_IMPL_REF_TYPE_e)pstFrameParam->eNextFrameRefType;
    pstVEncFrmAttr->u32FrameIdx = pstFrameParam->u16Poc;
    pstVEncFrmAttr->bLTRFrame   = pstSeqParam->u8LongTermFlag && pstVEncFrmAttr->eFrameType <= E_MI_VENC_IMPL_REF_TYPE_BASE_P_REFBYBASE ? TRUE : FALSE;
    return 0;
}

MS_S32 MI_VENC_Wrapper_EncodeOneFrame(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_InOutBuf_t *pstInOutBuf)
{
    int iVar1;
    E_CODEC_RET EVar2;
    char *pu8Fmt;
    int32 iVar3;
    char *pcVar4;
    u32 uVar5;
    u32 uVar6;
    ST_DrvVencDev *pstDrvVencDev;
    CamOsTimespec_t *pstStop;
    MI_U8 u8HskMode;
    ST_HalSeqParam *pstSeqParam;
    ST_HalFrameParam *pstFrameParam;
    uint64 uVar7;
    CamOsTimespec_t stTimer;
    ST_DrvVencCtx *pstCtx = (void *)pstInstHandle;

    if (g_s32VencHandshakeEnable == -1)
    {
        u8HskMode = pstInOutBuf->u8HskMode;
    }
    else
        u8HskMode = (MI_U8)g_s32VencHandshakeEnable;
    if (pstCtx == NULL)
    {
        VenLogE("[%s_%d]encOneFrame,ctx=NULL\n","MI_VENC_Wrapper_EncodeOneFrame",0xc6d);
        return 2;
    }
    pstDrvVencDev = pstCtx->pDrvVencDev;
    if ((pstCtx->eInstStatus == E_DRV_INST_STATUS_CREATE) || (pstDrvVencDev->u8PreReset == 1))
    {
        VenLogE("%s %d. err status 0x%x 0x%x\n","mi_venc_wrapper.c",0xc75,pstCtx->eInstStatus, (u32)pstDrvVencDev->u8PreReset);
        return 0x10;
    }
    pstStop = &pstCtx->stVencStat.stStartTime;
    pstCtx->u32FireinCnt = pstCtx->u32FireinCnt + 1;
    CamOsGetMonotonicTime(pstStop);
    if (pstCtx->u32DoneoutCnt != 0)
    {
        uVar7 = _DrvVencTimespecDiffNs(&pstCtx->stVencStat.stUtilizationEnd,pstStop);
        uVar5 = (u32)pstCtx->stRcStat[0].u64TotalDoneStartTime;
        iVar1 = *(int *)((int)&pstCtx->stRcStat[0].u64TotalDoneStartTime + 4);
        *(u32 *)&pstCtx->stRcStat[0].u64TotalDoneStartTime = uVar5 + (u32)uVar7;
        *(u32 *)((int)&pstCtx->stRcStat[0].u64TotalDoneStartTime + 4) = iVar1 + (int)(uVar7 >> 0x20) + (u32)((u32)(uVar5) + (u32)((u32)uVar7) < (u32)(uVar5));
        uVar7 = _DrvVencTimespecDiffNs(&pstCtx->stVencStat.stUtilizationEnd,pstStop);
        uVar5 = (u32)pstCtx->stRcStat[1].u64TotalDoneStartTime;
        iVar1 = *(int *)((int)&pstCtx->stRcStat[1].u64TotalDoneStartTime + 4);
        *(u32 *)&pstCtx->stRcStat[1].u64TotalDoneStartTime = uVar5 + (u32)uVar7;
        *(u32 *)((int)&pstCtx->stRcStat[1].u64TotalDoneStartTime + 4) = iVar1 + (int)(uVar7 >> 0x20) + (u32)((u32)(uVar5) + (u32)((u32)uVar7) < (u32)(uVar5));
    }
    pstSeqParam = &pstCtx->stSeqParam;
    pstFrameParam = &pstCtx->stFrameParam;
    pstCtx->pstTaskInfo = pstInOutBuf->pstTaskInfo;
    EVar2 = _VencWrapperSetEncPicParam(pstCtx,pstSeqParam,pstFrameParam,pstInOutBuf,u8HskMode, pstInOutBuf->u32IsoLevel);
    if (EVar2 == E_CODEC_RET_FAIL)
    {
        pcVar4 = "MI_VENC_Wrapper_EncodeOneFrame";
        uVar6 = 0xc87;
        pu8Fmt = "[%s_%d]SetEncPicParam fail\n";
    }
    else
    {
        EVar2 = DrvVencCtxEncFire(pstCtx);
        if (EVar2 == E_CODEC_RET_FAIL)
        {
            pcVar4 = "MI_VENC_Wrapper_EncodeOneFrame";
            uVar6 = 0xc8e;
            pu8Fmt = "[%s_%d]encfire fail\n";
        }
        else
        {
            pstCtx->u32FireCnt = pstCtx->u32FireCnt + 1;
            iVar3 = _VencWrapperCreateCmdq(pstDrvVencDev);
            if (iVar3 == -1)
            {
                VenLogE("[%s %d] dev[%d] create cmdq\n","mi_venc_wrapper.c",0xc96,pstDrvVencDev->u32DevId);
                return 5;
            }
            if (pstInOutBuf->pCmdQ == NULL)
            {
                if ((((pstDrvVencDev->enNeedCmdq != E_VENC_CMDQ_OFF) || (pstInOutBuf->stOutputYuvResolution.u32Width != 0)) || (pstInOutBuf->stOutputYuvResolution.u32Height != 0)) && (1 < pstDrvVencDev->u8ContextCnt))
                {
                    pcVar4 = "mi_venc_wrapper.c";
                    uVar6 = 0xca5;
                    pu8Fmt = "%s %d. multi channel with wrapper feature, but close cmdq\n";
                    goto LAB_60017986;
                }
                pstCtx->stFrameParam.u32MemCmdqStartAddr = 0;
                pstCtx->stFrameParam.u32MemCmdqEndAddr = 0;
            }
            else
                _VencWrapperPrepareMemCmdqBuffAddress(pstInOutBuf->pCmdQ,pstDrvVencDev->u32CmdqRegBase,pstSeqParam,pstFrameParam);
            EVar2 = DrvVencCtxEncRiscCfg(pstCtx);
            if (EVar2 == E_CODEC_RET_FAIL)
            {
                pcVar4 = "MI_VENC_Wrapper_EncodeOneFrame";
                uVar6 = 0xcb1;
                pu8Fmt = "[%s %d]DrvVencCtxEncRiscCfg fail\n";
            }
            else
            {
                if (pstCtx->stFrameParam.u8DumpBuffer == 1)
                    DrvVencDumpBuffer(pstCtx,pstCtx->stSeqParam.u8DumpPath);
                pstDrvVencDev->pstVencIos->u8VenBlockScl = pstInOutBuf->u8HskMode;
                pstDrvVencDev->pstVencIos->u8VenBlockWithIfc = pstInOutBuf->u8HskModeWithIfc;
                EVar2 = DrvVencDevFire(pstDrvVencDev,pstSeqParam,pstFrameParam);
                if (EVar2 != E_CODEC_RET_FAIL)
                {
                    pstInOutBuf->eRefType = pstCtx->stFrameParam.eRefType;
                    pstCtx->eInstStatus = E_DRV_INST_STATUS_BUSY;
                    CamOsGetMonotonicTime(&stTimer);
                    uVar7 = _DrvVencTimespecDiffNs(pstStop,&stTimer);
                    pstCtx->stRcStat[0].u64TotalFireTime = uVar7 + pstCtx->stRcStat[0].u64TotalFireTime;
                    uVar7 = _DrvVencTimespecDiffNs(pstStop,&stTimer);
                    pstCtx->stRcStat[1].u64TotalFireTime = uVar7 + pstCtx->stRcStat[1].u64TotalFireTime;
                    pstCtx->u32FireoutCnt = pstCtx->u32FireoutCnt + 1;
                    return 0;
                }
                pcVar4 = "MI_VENC_Wrapper_EncodeOneFrame";
                uVar6 = 0xcc0;
                pu8Fmt = "[%s_%d]DrvVencDevFire fail\n";
            }
        }
    }
LAB_60017986:
    VenLogE(pu8Fmt,pcVar4,uVar6);
    return 3;
}

MS_S32 MI_VENC_Wrapper_GetHalDefaultParam(MHAL_VENC_INST_HANDLE pstInstHandle, void *pstVencHalParam, E_VENC_HalDefaultParamType_e eHalDefaultParamType)
{
    E_CODEC_RET EVar1;
    MS_S32 MVar2;

    EVar1 = HalVencRcGetHalDefaultParam(pstVencHalParam,eHalDefaultParamType);
    if (EVar1 == E_CODEC_RET_SUCCESS)
    {
        MVar2 = 0;
    }
    else
        MVar2 = 3;
    return MVar2;
}

static int32 _VencWrapperDebugCheckDumpReg(ST_DrvVencCtx *pstCtx)
{
    char *pu8Fmt;
    u32 uVar1;
    u32 uVar2;
    int (*p_Var3)(void *, unsigned int);
    void *p0;
    int *piVar4;
    void *pvVar5;

    uVar1 = pstCtx->stSeqParam.stDumpRegMapBuf.u32Size;
    pvVar5 = pstCtx->pDrvVencDev;
    p_Var3 = pstCtx->stSeqParam.funcFlushCacheCb;
    p0 = pstCtx->stSeqParam.stDumpRegMapBuf.pVirtAddr;
    piVar4 = *(int **)((int)pvVar5 + 0x670);
    if (p_Var3 == NULL)
    {
        CamOsMemFlush(p0,uVar1);
    }
    else
        (*p_Var3)(p0,uVar1);
    if (*(s8 *)((int)pvVar5 + 9) != 1)
        return 0;
    if ((u32)*(u8 *)((int)p0 + 0x20) != (*(u32 *)(*piVar4 + 0x88) & 0xffff) >> 8)
        VenLogE("dumpreg diff:reg_ven_frame_channel %d!=%d\n",(u32)*(u8 *)((int)p0 + 0x20), (*(u32 *)(*piVar4 + 0x88) & 0xffff) >> 8);
    if (*(int *)((int)p0 + 0x24) != *(int *)(*piVar4 + 0x8c))
        VenLogE("dumpreg diff: reg_ven_frame_type %d!=%d\n",*(int *)((int)p0 + 0x24), *(int *)(*piVar4 + 0x8c));
    if (*(u32 *)((int)p0 + 0x28) != (*(u32 *)(*piVar4 + 0xa8) & 0x3ffff))
        VenLogE("dumpreg diff: reg_ven_enc_blk_cnt %d!=%d\n",*(u32 *)((int)p0 + 0x28), *(u32 *)(*piVar4 + 0xa8) & 0x3ffff);
    if (*(int *)((int)p0 + 0x2c) != 1)
        VenLogE("dumpreg diff: reg_ven_intc_irq=%d\n",*(int *)((int)p0 + 0x2c));
    if (*(int *)((int)p0 + 0x34) != *(int *)(*piVar4 + 0x158))
        VenLogE("dumpreg diff: reg_ven_rec_y_header_last_addr %d!=%d\n",*(int *)((int)p0 + 0x34), *(int *)(*piVar4 + 0x158));
    if (*(int *)((int)p0 + 0x38) != *(int *)(*piVar4 + 0x168))
        VenLogE("dumpreg diff: reg_ven_rec_c_header_last_addr %d!=%d\n",*(int *)((int)p0 + 0x38), *(int *)(*piVar4 + 0x168));
    if (*(int *)((int)p0 + 0x40) != *(int *)(*piVar4 + 0x208))
        VenLogE("dumpreg diff: reg_ven_bsp_start_addr %d!=%d\n",*(int *)((int)p0 + 0x40), *(int *)(*piVar4 + 0x208));
    if (*(int *)((int)p0 + 0x44) != *(int *)(*piVar4 + 0x210))
        VenLogE("dumpreg diff: reg_ven_bsp_bit_cnt = %d!=%d\n",*(int *)((int)p0 + 0x44), *(int *)(*piVar4 + 0x210));
    if (*(int *)((int)p0 + 0x58) != *(int *)(*piVar4 + 0x178))
        VenLogE("dumpreg diff: reg_ven_rec_y_last_addr %d!=%d\n",*(int *)((int)p0 + 0x58), *(int *)(*piVar4 + 0x178));
    if (*(int *)((int)p0 + 0x5c) != *(int *)(*piVar4 + 0x194))
        VenLogE("dumpreg diff: reg_ven_rec_c_last_addr %d!=%d\n",*(int *)((int)p0 + 0x5c), *(int *)(*piVar4 + 0x194));
    if (*(int *)((int)p0 + 0xd8) != *(int *)(piVar4[1] + 0xec))
        VenLogE("dumpreg diff: reg_ven_rec_y_data_size %d!=%d\n",*(int *)((int)p0 + 0xd8), *(int *)(piVar4[1] + 0xec));
    if (*(int *)((int)p0 + 0xdc) != *(int *)(piVar4[1] + 0xf0))
        VenLogE("dumpreg diff: reg_ven_rec_y_data_size %d!=%d\n",*(int *)((int)p0 + 0xdc), *(int *)(piVar4[1] + 0xf0));
    uVar1 = *(u32 *)((int)p0 + 0xe0) & 0xfffffff;
    if (uVar1 != (*(u32 *)(*piVar4 + 0x24c) & 0x7ffffff))
        VenLogE("dumpreg diff: reg_ven_fm_acc_gmb %d!=%d\n",uVar1,*(u32 *)(*piVar4 + 0x24c) & 0x7ffffff );
    uVar1 = (u32)(*(u8 *)((int)p0 + 0xe3) >> 4) | (*(u32 *)((int)p0 + 0xe4) & 0xffffff) << 4;
    if (uVar1 != (*(u32 *)(*piVar4 + 0x234) & 0xfffffff))
        VenLogE("dumpreg diff: reg_ven_fm_skip_cnt %d!=%d\n",uVar1, *(u32 *)(*piVar4 + 0x234) & 0xfffffff);
    if ((u32)*(u8 *)((int)p0 + 0xe7) != (*(u32 *)(*piVar4 + 0x230) & 0xff))
        VenLogE("dumpreg diff: reg_ven_avg_qp %d!=%d\n",(u32)*(u8 *)((int)p0 + 0xe7), *(u32 *)(*piVar4 + 0x230) & 0xff);
    if (*(int *)((int)p0 + 0xf4) != *(int *)(*piVar4 + 0x238))
        VenLogE("dumpreg diff: reg_ven_fm_sse_h %d!=%d\n",*(int *)((int)p0 + 0xf4), *(int *)(*piVar4 + 0x238));
    if (*(int *)((int)p0 + 0xf0) != *(int *)(*piVar4 + 0x23c))
        VenLogE("dumpreg diff: reg_ven_fm_sse_l %d!=%d\n",*(int *)((int)p0 + 0xf0), *(int *)(*piVar4 + 0x23c));
    if (*(int *)((int)p0 + 0xe8) != *(int *)(*piVar4 + 0x240))
        VenLogE("dumpreg diff: reg_ven_fm_acc_qp %d!=%d\n",*(int *)((int)p0 + 0xe8), *(int *)(*piVar4 + 0x240));
    if (*(int *)((int)p0 + 0xec) != *(int *)(*piVar4 + 0x244))
        VenLogE("dumpreg diff: reg_ven_skip_acc_qp %d!=%d\n",*(int *)((int)p0 + 0xec), *(int *)(*piVar4 + 0x244));
    if (*(int *)((int)p0 + 0x100) != *(int *)(*piVar4 + 0x250))
        VenLogE("dumpreg diff: reg_ven_max_gmb %d!=%d\n",*(int *)((int)p0 + 0x100), *(int *)(*piVar4 + 0x250));
    if (*(int *)((int)p0 + 0x104) != *(int *)(*piVar4 + 0x254))
        VenLogE("dumpreg diff: reg_ven_min_gmb %d!=%d\n",*(int *)((int)p0 + 0x104), *(int *)(*piVar4 + 0x254));
    if ((u32)*(u16 *)((int)p0 + 0x110) != *(u32 *)(*piVar4 + 600) >> 0x10)
        VenLogE("dumpreg diff: reg_ven_gmb_bin0 %d!=%d\n",(u32)*(u16 *)((int)p0 + 0x110), *(u32 *)(*piVar4 + 600) >> 0x10);
    if ((u32)*(u16 *)((int)p0 + 0x112) != (*(u32 *)(*piVar4 + 600) & 0xffff))
        VenLogE("dumpreg diff: reg_ven_gmb_bin1 %d!=%d\n",(u32)*(u16 *)((int)p0 + 0x112), *(u32 *)(*piVar4 + 600) & 0xffff);
    if ((u32)*(u16 *)((int)p0 + 0x114) != *(u32 *)(*piVar4 + 0x25c) >> 0x10)
        VenLogE("dumpreg diff: reg_ven_gmb_bin2 %d!=%d\n",(u32)*(u16 *)((int)p0 + 0x114), *(u32 *)(*piVar4 + 0x25c) >> 0x10);
    if ((u32)*(u16 *)((int)p0 + 0x116) != (*(u32 *)(*piVar4 + 0x25c) & 0xffff))
        VenLogE("dumpreg diff: reg_ven_gmb_bin3 %d!=%d\n",(u32)*(u16 *)((int)p0 + 0x116), *(u32 *)(*piVar4 + 0x25c) & 0xffff);
    if ((u32)*(u16 *)((int)p0 + 0x118) != *(u32 *)(*piVar4 + 0x260) >> 0x10)
        VenLogE("dumpreg diff: reg_ven_gmb_bin4 %d!=%d\n",(u32)*(u16 *)((int)p0 + 0x118), *(u32 *)(*piVar4 + 0x260) >> 0x10);
    if ((u32)*(u16 *)((int)p0 + 0x11a) != (*(u32 *)(*piVar4 + 0x260) & 0xffff))
        VenLogE("dumpreg diff: reg_ven_gmb_bin5 %d!=%d\n",(u32)*(u16 *)((int)p0 + 0x11a), *(u32 *)(*piVar4 + 0x260) & 0xffff);
    if ((u32)*(u16 *)((int)p0 + 0x11c) != *(u32 *)(*piVar4 + 0x264) >> 0x10)
        VenLogE("dumpreg diff: reg_ven_gmb_bin6 %d!=%d\n",(u32)*(u16 *)((int)p0 + 0x11c), *(u32 *)(*piVar4 + 0x264) >> 0x10);
    if ((u32)*(u16 *)((int)p0 + 0x11e) != (*(u32 *)(*piVar4 + 0x264) & 0xffff))
        VenLogE("dumpreg diff: reg_ven_gmb_bin7 %d!=%d\n",(u32)*(u16 *)((int)p0 + 0x11e), *(u32 *)(*piVar4 + 0x264) & 0xffff);
    if ((u32)*(u16 *)((int)p0 + 0x120) != *(u32 *)(*piVar4 + 0x268) >> 0x10)
        VenLogE("dumpreg diff: reg_ven_gmb_bin8 %d!=%d\n",(u32)*(u16 *)((int)p0 + 0x120), *(u32 *)(*piVar4 + 0x268) >> 0x10);
    if ((u32)*(u16 *)((int)p0 + 0x122) != (*(u32 *)(*piVar4 + 0x268) & 0xffff))
        VenLogE("dumpreg diff: reg_ven_gmb_bin9 %d!=%d\n",(u32)*(u16 *)((int)p0 + 0x122), *(u32 *)(*piVar4 + 0x268) & 0xffff);
    if ((u32)*(u16 *)((int)p0 + 0x124) != *(u32 *)(*piVar4 + 0x26c) >> 0x10)
        VenLogE("dumpreg diff: reg_ven_gmb_bin10 %d!=%d\n",(u32)*(u16 *)((int)p0 + 0x124), *(u32 *)(*piVar4 + 0x26c) >> 0x10);
    if ((u32)*(u16 *)((int)p0 + 0x126) != (*(u32 *)(*piVar4 + 0x26c) & 0xffff))
        VenLogE("dumpreg diff: reg_ven_gmb_bin11 %d!=%d\n",(u32)*(u16 *)((int)p0 + 0x126), *(u32 *)(*piVar4 + 0x26c) & 0xffff);
    if ((u32)*(u16 *)((int)p0 + 0x128) != *(u32 *)(*piVar4 + 0x270) >> 0x10)
        VenLogE("dumpreg diff: reg_ven_gmb_bin12 %d!=%d\n",(u32)*(u16 *)((int)p0 + 0x128), *(u32 *)(*piVar4 + 0x270) >> 0x10);
    if ((u32)*(u16 *)((int)p0 + 0x12a) != (*(u32 *)(*piVar4 + 0x270) & 0xffff))
        VenLogE("dumpreg diff: reg_ven_gmb_bin13 %d!=%d\n",(u32)*(u16 *)((int)p0 + 0x12a), *(u32 *)(*piVar4 + 0x270) & 0xffff);
    if ((u32)*(u16 *)((int)p0 + 300) != *(u32 *)(*piVar4 + 0x274) >> 0x10)
        VenLogE("dumpreg diff: reg_ven_gmb_bin14 %d!=%d\n",(u32)*(u16 *)((int)p0 + 300), *(u32 *)(*piVar4 + 0x274) >> 0x10);
    if ((u32)*(u16 *)((int)p0 + 0x12e) != (*(u32 *)(*piVar4 + 0x274) & 0xffff))
        VenLogE("dumpreg diff: reg_ven_gmb_bin15 %d!=%d\n",(u32)*(u16 *)((int)p0 + 0x12e), *(u32 *)(*piVar4 + 0x274) & 0xffff);
    if ((pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_HEVC) && (pstCtx->stSeqParam.u8EarlyTerminateEnable != 0))
    {
        if (*(u32 *)((int)p0 + 0x1d8) != (*(u32 *)(*piVar4 + 0x360) & 0x1ffff))
            VenLogE("dumpreg diff: reg_ven_et_skip_num %d!=%d\n",*(u32 *)((int)p0 + 0x1d8), *(u32 *)(*piVar4 + 0x360) & 0x1ffff);
        if (*(u32 *)((int)p0 + 0x1d4) != (*(u32 *)(*piVar4 + 0x364) & 0x3fff))
            VenLogE("dumpreg diff: reg_ven_et_skip_cost_h %d!=%d\n",*(u32 *)((int)p0 + 0x1d4), *(u32 *)(*piVar4 + 0x364) & 0x3fff);
        if (*(int *)((int)p0 + 0x1d0) != *(int *)(*piVar4 + 0x368))
            VenLogE("dumpreg diff: reg_ven_et_skip_cost_l %d!=%d\n",*(int *)((int)p0 + 0x1d0), *(int *)(*piVar4 + 0x368));
    }
    if (*(int *)((int)p0 + 0x1e0) != *(int *)(piVar4[2] + 0x48))
        VenLogE("dumpreg diff: reg_av1_ro_cdef_sum_dist_uv_str0 %d!=%d\n",*(int *)((int)p0 + 0x1e0), *(int *)(piVar4[2] + 0x48));
    if (*(int *)((int)p0 + 0x1e4) != *(int *)(piVar4[2] + 0x4c))
        VenLogE("dumpreg diff: reg_av1_ro_cdef_sum_dist_uv_str1 %d!=%d\n",*(int *)((int)p0 + 0x1e4), *(int *)(piVar4[2] + 0x4c));
    if (*(int *)((int)p0 + 0x1e8) != *(int *)(piVar4[2] + 0x50))
        VenLogE("dumpreg diff: reg_av1_ro_cdef_sum_dist_uv_str2 %d!=%d\n",*(int *)((int)p0 + 0x1e8), *(int *)(piVar4[2] + 0x50));
    if (*(int *)((int)p0 + 0x1ec) != *(int *)(piVar4[2] + 0x54))
        VenLogE("dumpreg diff: reg_av1_ro_cdef_sum_dist_uv_str3 %d!=%d\n",*(int *)((int)p0 + 0x1ec), *(int *)(piVar4[2] + 0x54));
    if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_AVC)
    {
        if ((u32)*(u16 *)((int)p0 + 0x1c0) != (*(u32 *)(piVar4[1] + 0x10c) & 0xfff))
            VenLogE("dumpreg diff: reg_ven_avc_rdo_crc %x!=%x\n",(u32)*(u16 *)((int)p0 + 0x1c0), *(u32 *)(piVar4[1] + 0x10c) & 0xfff);
        if (*(u32 *)((int)p0 + 0x1c2) != *(u32 *)(piVar4[1] + 0x114))
            VenLogE("dumpreg diff: reg_ven_rec_y_crc %x!=%x\n",*(u32 *)((int)p0 + 0x1c2), *(u32 *)(piVar4[1] + 0x114));
        if (*(u32 *)(piVar4[1] + 0x118) != *(u32 *)((int)p0 + 0x1c6))
            VenLogE("dumpreg diff: reg_ven_rec_c_crc %x!=%x\n",*(u32 *)((int)p0 + 0x1c6), *(u32 *)(piVar4[1] + 0x118));
        uVar1 = (u32)*(u16 *)((int)p0 + 0x1ca);
        if (uVar1 == (*(u32 *)(piVar4[1] + 0x11c) & 0xfff))
            goto LAB_600157b0;
        uVar2 = *(u32 *)(piVar4[1] + 0x11c);
        pu8Fmt = "dumpreg diff: reg_ven_avc_bsp_crc %x!=%x\n";
    }
    else
    {
        if (pstCtx->eVencEngType != E_VCODEC_TYPE_ENC_HEVC)
            goto LAB_600157b0;
        if ((u32)*(u16 *)((int)p0 + 0x1c0) != (*(u32 *)(piVar4[1] + 0x10c) & 0xfffffff) >> 0x10)
            VenLogE("dumpreg diff: reg_ven_hevc_rdo_pu8_crc %x!=%x\n",(u32)*(u16 *)((int)p0 + 0x1c0), (*(u32 *)(piVar4[1] + 0x10c) & 0xfffffff) >> 0x10);
        if (*(u32 *)(piVar4[1] + 0x110) != *(u32 *)((int)p0 + 0x1c2))
            VenLogE("dumpreg diff: reg_ven_hevc_rdo_crc %x!=%x\n",*(u32 *)((int)p0 + 0x1c2), *(u32 *)(piVar4[1] + 0x110));
        if (*(u32 *)(piVar4[1] + 0x114) != *(u32 *)((int)p0 + 0x1c6))
            VenLogE("dumpreg diff: reg_ven_rec_y_crc = %x!=%x\n",*(u32 *)((int)p0 + 0x1c6), *(u32 *)(piVar4[1] + 0x114));
        if (*(u32 *)(piVar4[1] + 0x118) != *(u32 *)((int)p0 + 0x1ca))
            VenLogE("dumpreg diff: reg_ven_rec_c_crc %x!=%x\n",*(u32 *)((int)p0 + 0x1ca), *(u32 *)(piVar4[1] + 0x118));
        uVar1 = (u32)*(u16 *)((int)p0 + 0x1ce);
        if (uVar1 == (*(u32 *)(piVar4[1] + 0x11c) & 0xfff))
            goto LAB_600157b0;
        uVar2 = *(u32 *)(piVar4[1] + 0x11c);
        pu8Fmt = "dumpreg diff: reg_ven_hevc_bsp_crc %x!=%x\n";
    }
    VenLogE(pu8Fmt,uVar1,uVar2 & 0xfff);
LAB_600157b0:
    uVar1 = *(u32 *)(*piVar4 + 0x188);
    if ((u32)*(u16 *)((int)p0 + 0xcc) != (uVar1 & 0x3ff))
        VenLogE("dumpreg diff: reg_ven_rec_y_buf_full_blk_x %d!=%d. reg=%x\n", (u32)*(u16 *)((int)p0 + 0xcc),uVar1 & 0x3ff,*(u32 *)(*piVar4 + 0x188));
    uVar2 = (uVar1 & 0x3fffff) >> 0xc;
    if (*(u16 *)((int)p0 + 0xca) != uVar2)
        VenLogE("dumpreg diff: reg_ven_rec_y_buf_full_blk_y %d!=%d. reg=%x\n", (u32)*(u16 *)((int)p0 + 0xca),uVar2,*(u32 *)(*piVar4 + 0x188));
    uVar2 = *(u32 *)(*piVar4 + 0x1a4);
    uVar1 = (uVar2 & 0x1ffffff) >> 0x18 | (uVar1 >> 0x17 & 2) | (uVar1 >> 0x16 & 8) | (uVar2 >> 0x17 & 4);
    if ((u32)*(u16 *)((int)p0 + 200) != (uVar2 & 0x3ff))
        VenLogE("dumpreg diff: reg_ven_rec_c_buf_full_blk_x %d!=%d. reg=%x\n", (u32)*(u16 *)((int)p0 + 200),uVar2 & 0x3ff,*(u32 *)(*piVar4 + 0x1a4));
    uVar2 = (uVar2 & 0x3fffff) >> 0xc;
    if (*(u16 *)((int)p0 + 0xc6) != uVar2)
        VenLogE("dumpreg diff: reg_ven_rec_c_buf_full_blk_y %d!=%d. reg=%x\n", (u32)*(u16 *)((int)p0 + 0xc6),uVar2,*(u32 *)(*piVar4 + 0x1a4));
    if (*(u16 *)((int)p0 + 0xce) != uVar1)
        VenLogE("dumpreg diff: rec_buf_status %d!=%d. reg=%x,%x\n",(u32)*(u16 *)((int)p0 + 0xce), uVar1,*(u32 *)(*piVar4 + 0x188),*(u32 *)(*piVar4 + 0x1a4));
    return 0;
}

MS_S32 MI_VENC_Wrapper_EncodeFrameDone(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_EncResult_t *pstEncRet)
{
    uint8 uVar1;
    uint8 uVar2;
    s64 lVar3;
    s64 sVar4;
    int32 iVar5;
    char *pu8Fmt;
    void *pvVar6;
    E_CODEC_RET EVar7;
    u32 uVar8;
    u32 uVar9;
    int iVar10;
    u32 uVar11;
    u32 uVar12;
    MI_U16 *pMVar13;
    ST_DrvVencDev *pstDrvVencDev;
    ST_DrvVencCtx *pstCtx_0 = (void *)pstInstHandle;
    int (*p_Var14)(void *, unsigned int);
    E_FRAME_DONE_STATUS EVar15;
    MI_VENC_IMPL_EncResultStatus_e MVar16;
    uint16 *puVar17;
    CamOsTimespec_t *pstStart;
    CamOsTimespec_t *pstStop;
    u32 uVar19;
    MS_S32 MVar20;
    CamOsTimespec_t *pstStart_00;
    uint64 *puVar21;
    uint32 uVar22;
    MI_BOOL bVar23;
    uint64 uVar24;
    u64 uVar25;
    uint64 uVar26;
    u64 uVar27;
    u64 local_80;
    uint64 *local_6c;
    u32 local_68;
    int local_64;
    CamOsTimespec_t stTimer;
    CamOsTimespec_t stTimerStart;
    uint64 u64DiffNs[2];
    uint16 *puVar18;

    *(u32 *)&u64DiffNs[0] = 2000000000;
    *(u32 *)((char *)&u64DiffNs[0] + 4) = 0;
    *(u32 *)&u64DiffNs[1] = 0x65a0bc00;
    *(u32 *)((char *)&u64DiffNs[1] + 4) = 1;
    if (pstCtx_0 == NULL)
    {
        VenLogE("[%s_%d]frameDone,pstCtx = 0\n","MI_VENC_Wrapper_EncodeFrameDone",0xe30);
        return 2;
    }
    pstDrvVencDev = pstCtx_0->pDrvVencDev;
    if ((pstCtx_0->eInstStatus == E_DRV_INST_STATUS_CREATE) || (pstDrvVencDev->u8PreReset == 1))
    {
        VenLogE("%s %d. err status 0x%x 0x%x\n","mi_venc_wrapper.c",0xe38,pstCtx_0->eInstStatus, (u32)pstDrvVencDev->u8PreReset);
        return 0x10;
    }
    pstCtx_0->u32DoneinCnt = pstCtx_0->u32DoneinCnt + 1;
    CamOsGetMonotonicTime(&stTimerStart);
    iVar5 = _VencWrapperDebugCheckDumpReg(pstCtx_0);
    if (iVar5 == 1)
    {
        pu8Fmt = "[%s_%d]_VencWrapperDebugCheckDumpReg fail\n";
        uVar12 = 0xe4a;
    }
    else
    {
        pstCtx_0->u32DoneCnt = pstCtx_0->u32DoneCnt + 1;
        pstEncRet->stFrameInfo.s32Poc = (u32)pstCtx_0->stFrameParam.u16Poc;
        EVar7 = DrvVencDevDone(pstDrvVencDev,&pstCtx_0->stSeqParam,&pstCtx_0->stFrameParam);
        if (EVar7 == E_CODEC_RET_FAIL)
        {
            pstEncRet->eStatus = E_MI_VENC_IMPL_Result_Requset_I;
            pu8Fmt = "[%s_%d]DrvVencDevFire fail\n";
            uVar12 = 0xe57;
        }
        else
        {
            EVar7 = DrvVencCtxEncDone(pstCtx_0,&pstCtx_0->stFrameParam.stCurFrameDoneInfo);
            if (EVar7 != E_CODEC_RET_FAIL)
            {
                pstEncRet->u32OutputBufUsed = pstCtx_0->stFrameParam.stCurFrameDoneInfo.s32BitStreamSize >> 3;
                if (pstCtx_0->stSeqParam.stInputRing.eInputRingBufMode == E_INPUT_RING_BUFFER_UDMA)
                    pstEncRet->stFrameInfo.u32DropCnt = (u32)pstCtx_0->stFrameParam.stCurFrameDoneInfo.u8RingDropCnt;
                uVar12 = *(u32 *) ((int)&pstCtx_0->stFrameParam.stCurFrameDoneInfo.u64BsStartAddr + 4);
                *(int *)&pstEncRet->phyBstStart = (int)pstCtx_0->stFrameParam.stCurFrameDoneInfo.u64BsStartAddr;
                *(u32 *)((int)&pstEncRet->phyBstStart + 4) = uVar12;
                pstEncRet->stFrameInfo.u32Intra32x32Count = pstCtx_0->stFrameParam.stCurFrameDoneInfo.u32Intra32x32Count;
                pstEncRet->stFrameInfo.u32Intra16x16Count = pstCtx_0->stFrameParam.stCurFrameDoneInfo.u32Intra16x16Count;
                pstEncRet->stFrameInfo.u32Intra8x8Count = pstCtx_0->stFrameParam.stCurFrameDoneInfo.u32Intra8x8Count;
                pstEncRet->stFrameInfo.u32Intra4x4Count = pstCtx_0->stFrameParam.stCurFrameDoneInfo.u32Intra4x4Count;
                pstEncRet->stFrameInfo.u32Inter32x32Count = pstCtx_0->stFrameParam.stCurFrameDoneInfo.u32Inter32x32Count;
                pstEncRet->stFrameInfo.u32Inter16x16Count = pstCtx_0->stFrameParam.stCurFrameDoneInfo.u32Inter16x16Count;
                pstEncRet->stFrameInfo.u32Inter8x8Count = pstCtx_0->stFrameParam.stCurFrameDoneInfo.u32Inter8x8Count;
                pstEncRet->stFrameInfo.u32SkipCount = pstCtx_0->stFrameParam.stCurFrameDoneInfo.u32SkipCount;
                pstEncRet->stFrameInfo.u32IntraCount = pstCtx_0->stFrameParam.stCurFrameDoneInfo.u32IntraCount;
                pstEncRet->stFrameInfo.u32InterCount = pstCtx_0->stFrameParam.stCurFrameDoneInfo.u32InterCount;
                pstEncRet->stFrameInfo.u32MergeCount = pstCtx_0->stFrameParam.stCurFrameDoneInfo.u32MergeCount;
                pstEncRet->stFrameInfo.eRefType = pstCtx_0->stFrameParam.eRefType;
                pstEncRet->stFrameInfo.u8PicQp = pstCtx_0->stFrameParam.stCurFrameRcInfo.u8SliceQp;
                uVar12 = *(u32 *) ((int)&pstCtx_0->stFrameParam.stCurFrameDoneInfo.u64TotalEmi + 4);
                *(int *)&pstEncRet->stFrameInfo.u64TotalEmi = (int)pstCtx_0->stFrameParam.stCurFrameDoneInfo.u64TotalEmi;
                *(u32 *)((int)&pstEncRet->stFrameInfo.u64TotalEmi + 4) = uVar12;
                uVar12 = *(u32 *) ((int)&pstCtx_0->stFrameParam.stCurFrameDoneInfo.u64BsEmi + 4);
                *(int *)&pstEncRet->stFrameInfo.u64BsEmi = (int)pstCtx_0->stFrameParam.stCurFrameDoneInfo.u64BsEmi;
                *(u32 *)((int)&pstEncRet->stFrameInfo.u64BsEmi + 4) = uVar12;
                pstCtx_0->stFrameParam.u8ForceIFlag = 0;
                EVar15 = pstCtx_0->stFrameParam.stCurFrameDoneInfo.eFrameDoneStatus;
                MVar16 = E_MI_VENC_IMPL_Result_Requset_I;
                if (EVar15 == E_FRAME_DONE_DROP)
                {
                LAB_60017cc0:
                    pstEncRet->eStatus = MVar16;
                }
                else if (EVar15 == E_FRAME_DONE_OFLOW)
                {
                    MVar16 = E_MI_VENC_IMPL_Result_INPUT_RING_OVERFLOW;
                    goto LAB_60017cc0;
                }
                puVar21 = &pstCtx_0->stVencStat.u64TotalByte;
                pstCtx_0->eInstStatus = E_DRV_INST_STATUS_STREAN_ON;
                pstCtx_0->stFrameParam.u8DumpBuffer = 0;
                pstCtx_0->stFrameParam.u8DumpCfg = 0;
                uVar9 = pstEncRet->u32OutputBufUsed;
                uVar24 = *puVar21;
                iVar10 = *(int *)((int)&pstCtx_0->stVencStat.u64TotalByte + 4);
                *(u32 *)puVar21 = (u32)uVar24 + uVar9;
                *(u32 *)((int)&pstCtx_0->stVencStat.u64TotalByte + 4) = iVar10 + (u32)((u32)((u32)uVar24) + (u32)(uVar9) < (u32)((u32)uVar24));
                pMVar13 = pstEncRet->stFrameInfo.u16SadResult;
                puVar17 = pstCtx_0->stFrameParam.stCurFrameDoneInfo.u16SadResult;
                do
                {
                    puVar18 = puVar17 + 1;
                    *pMVar13 = *puVar17;
                    pMVar13 = pMVar13 + 1;
                    puVar17 = puVar18;
                } while ((uint64 *)puVar18 != &pstCtx_0->stFrameParam.stCurFrameDoneInfo.u64BsStartAddr);
                iVar10 = pstCtx_0->stFrameParam.stCurFrameDoneInfo.s32BitStreamSize;
                uVar1 = pstCtx_0->stFrameParam.stCurFrameRcInfo.u8SliceQp;
                if (iVar10 < 0)
                    iVar10 = iVar10 + 7;
                uVar22 = pstCtx_0->stFrameParam.stCurFrameRcInfo.u32TargetBit;
                uVar2 = (uint8)pstCtx_0->stFrameParam.stCurFrameDoneInfo.s32DoneAvgQp;
                uVar12 = (u32)pstCtx_0->stFrameParam.stCurFrameDoneInfo.s64RealDist;
                uVar11 = *(u32 *) ((int)&pstCtx_0->stFrameParam.stCurFrameDoneInfo.s64RealDist + 4);
                if (pstEncRet->stFrameInfo.eRefType == E_MI_VENC_IMPL_REF_TYPE_BASE_IDR)
                {
                    pstCtx_0->stLastFrameRcParam[0].u8SliceQp = uVar1;
                    pstCtx_0->stLastFrameRcParam[0].u32TargetBit = uVar22;
                    pstCtx_0->stLastFrameRcParam[0].s32BitStreamSize = iVar10 >> 3;
                    pstCtx_0->stLastFrameRcParam[0].u8DoneAvgQp = uVar2;
                    *(u32 *)&pstCtx_0->stLastFrameRcParam[0].s64RealDist = uVar12;
                    *(u32 *)((int)&pstCtx_0->stLastFrameRcParam[0].s64RealDist + 4) = uVar11;
                }
                else
                {
                    pstCtx_0->stLastFrameRcParam[1].u8SliceQp = uVar1;
                    pstCtx_0->stLastFrameRcParam[1].u32TargetBit = uVar22;
                    pstCtx_0->stLastFrameRcParam[1].s32BitStreamSize = iVar10 >> 3;
                    pstCtx_0->stLastFrameRcParam[1].u8DoneAvgQp = uVar2;
                    *(u32 *)&pstCtx_0->stLastFrameRcParam[1].s64RealDist = uVar12;
                    *(u32 *)((int)&pstCtx_0->stLastFrameRcParam[1].s64RealDist + 4) = uVar11;
                }
                CamOsGetMonotonicTime(&stTimer);
                pstStart = &pstCtx_0->stVencStat.stStartTime;
                pstStop = &pstCtx_0->stVencStat.stIsrEndTime;
                pstStart_00 = &pstCtx_0->stRcStat[0].stRcCalcStart;
                uVar24 = _DrvVencTimespecDiffNs(pstStart,pstStop);
                uVar25 = ((u64)(uVar24) / (u64)(1000));
                local_6c = u64DiffNs;
                do
                {
                    uVar9 = pstEncRet->u32OutputBufUsed;
                    uVar19 = pstDrvVencDev->stDrvVencEnv.u32CurClockRate[1];
                    uVar8 = (u32)pstStart_00[0xc].nSec;
                    iVar10 = *(int *)((int)&pstStart_00[0xc].nSec + 4);
                    *(u32 *)&pstStart_00[0xc].nSec = uVar8 + uVar9;
                    *(u32 *)((int)&pstStart_00[0xc].nSec + 4) = iVar10 + (u32)((u32)(uVar8) + (u32)(uVar9) < (u32)(uVar8));
                    uVar9 = (u32)pstStart_00[1].nSec;
                    iVar10 = *(int *)((int)&pstStart_00[1].nSec + 4);
                    *(u32 *)&pstStart_00[1].nSec = uVar9 + 1;
                    *(u32 *)((int)&pstStart_00[1].nSec + 4) = iVar10 + (u32)(0xfffffffe < uVar9);
                    uVar26 = _DrvVencTimespecDiffNs(&stTimerStart,&stTimer);
                    pstStart_00[6].nNanoSec = uVar26 + pstStart_00[6].nNanoSec;
                    uVar26 = _DrvVencTimespecDiffNs(pstStart,&stTimer);
                    local_68 = (u32)uVar24;
                    pstStart_00[2].nNanoSec = uVar26 + pstStart_00[2].nNanoSec;
                    uVar9 = (u32)pstStart_00[4].nNanoSec;
                    iVar10 = *(int *)((int)&pstStart_00[4].nNanoSec + 4);
                    local_64 = (int)(uVar24 >> 0x20);
                    *(u32 *)&pstStart_00[4].nNanoSec = uVar9 + local_68;
                    *(u32 *)((int)&pstStart_00[4].nNanoSec + 4) = local_64 + iVar10 + (u32)((u32)(uVar9) + (u32)(local_68) < (u32)(uVar9));
                    uVar26 = _DrvVencTimespecDiffNs(pstStop,&stTimer);
                    pstStart_00[5].nNanoSec = uVar26 + pstStart_00[5].nNanoSec;
                    uVar9 = pstCtx_0->stFrameParam.stCurFrameDoneInfo.u32HwEncodeFrameCycle;
                    if (pstEncRet->stFrameInfo.eRefType == E_MI_VENC_IMPL_REF_TYPE_BASE_IDR)
                    {
                        *(int *)&pstStart_00[8].nNanoSec = (int)pstStart_00[8].nNanoSec + (int)uVar25;
                        *(int *)&pstStart_00[1].nNanoSec = (int)pstStart_00[1].nNanoSec + 1;
                        *(u32 *)((int)&pstStart_00[9].nSec + 4) = *(int *)((int)&pstStart_00[9].nSec + 4) + uVar9 / 100;
                        pstCtx_0->stVencStat.u32LastIFrameCycle = uVar9;
                        if (pstCtx_0->stVencStat.u32MaxIFrameCycle < uVar9)
                            pstCtx_0->stVencStat.u32MaxIFrameCycle = uVar9;
                        if (*(u32 *)((int)&pstStart_00[10].nSec + 4) < uVar9)
                            *(u32 *)((int)&pstStart_00[10].nSec + 4) = uVar9;
                    }
                    else
                    {
                        *(int *)&pstStart_00[9].nSec = (int)pstStart_00[9].nSec + (int)uVar25;
                        iVar10 = *(int *)((int)&pstStart_00[1].nNanoSec + 4);
                        *(u32 *)&pstStart_00[9].nNanoSec = (int)pstStart_00[9].nNanoSec + uVar9 / 100;
                        *(int *)((int)&pstStart_00[1].nNanoSec + 4) = iVar10 + 1;
                        pstCtx_0->stVencStat.u32LastPFrameCycle = uVar9;
                        if (pstCtx_0->stVencStat.u32MaxPFrameCycle < uVar9)
                            pstCtx_0->stVencStat.u32MaxPFrameCycle = uVar9;
                        if ((u32)pstStart_00[10].nNanoSec < uVar9)
                            *(u32 *)&pstStart_00[10].nNanoSec = uVar9;
                    }
                    if (pstCtx_0->stFrameParam.stCurFrameDoneInfo.u8FrameBitsExceed != 0)
                        *(int *)&pstStart_00[0xb].nNanoSec = (int)pstStart_00[0xb].nNanoSec + 1;
                    uVar26 = _DrvVencTimespecDiffNs(pstStart_00,&stTimer);
                    uVar9 = (u32)(uVar26 >> 0x20);
                    bVar23 = uVar9 <= *(u32 *)((int)local_6c + 4);
                    if (*(u32 *)((int)local_6c + 4) == uVar9)
                        bVar23 = (u32)uVar26 <= (u32)*local_6c;
                    if (!bVar23)
                    {
                        uVar9 = (u32)pstStart_00[0xc].nSec;
                        lVar3 = (u64)uVar9 * 0xdcd65000;
                        *(u32 *)((char *)&local_80 + 4) = (int)((u64)lVar3 >> 0x20);
                        local_80 = (((u64)(u32)(*(int *)((int)&pstStart_00[0xc].nSec + 4) * -0x2329b000 + uVar9 + *(u32 *)((char *)&local_80 + 4)) << 32) | (u32)((int)lVar3));
                        CamOsMemcpy(pstStart_00,&stTimer,0x10);
                        uVar27 = CamOsMathDivU64(local_80,uVar26 << 10,&g_u64Remainder);
                        pstStart_00[0xc].nSec = 0;
                        *(int *)((int)&pstStart_00[0xb].nSec + 4) = (int)uVar27;
                        uVar9 = (u32)pstStart_00[1].nSec;
                        lVar3 = (u64)uVar9 * 0x4876e800;
                        uVar27 = CamOsMathDivU64((((u64)(u32)((int)((u64)lVar3 >> 0x20) + *(int *)((int)&pstStart_00[1].nSec + 4) * 0x4876e800 + uVar9 * 0x17) << 32) | (u32)((int)lVar3)),uVar26,&g_u64Remainder);
                        iVar10 = *(int *)((int)&pstStart_00[1].nSec + 4);
                        lVar3 = (u64)(u32)pstStart_00[1].nSec * 10000;
                        *(int *)&pstStart_00[2].nSec = (int)uVar27;
                        uVar27 = CamOsMathDivU64(pstStart_00[2].nNanoSec, (((u64)(u32)(iVar10 * 10000 + (int)((u64)lVar3 >> 0x20)) << 32) | (u32)((int)lVar3)),&g_u64Remainder);
                        iVar10 = *(int *)((int)&pstStart_00[1].nSec + 4);
                        lVar3 = (u64)(u32)pstStart_00[1].nSec * 10000;
                        *(int *)&pstStart_00[3].nSec = (int)uVar27;
                        uVar27 = CamOsMathDivU64(pstStart_00[3].nNanoSec, (((u64)(u32)(iVar10 * 10000 + (int)((u64)lVar3 >> 0x20)) << 32) | (u32)((int)lVar3)),&g_u64Remainder);
                        iVar10 = *(int *)((int)&pstStart_00[1].nSec + 4);
                        lVar3 = (u64)(u32)pstStart_00[1].nSec * 10000;
                        *(int *)&pstStart_00[4].nSec = (int)uVar27;
                        uVar27 = CamOsMathDivU64(pstStart_00[4].nNanoSec, (((u64)(u32)(iVar10 * 10000 + (int)((u64)lVar3 >> 0x20)) << 32) | (u32)((int)lVar3)),&g_u64Remainder);
                        iVar10 = *(int *)((int)&pstStart_00[1].nSec + 4);
                        lVar3 = (u64)(u32)pstStart_00[1].nSec * 10000;
                        *(int *)&pstStart_00[5].nSec = (int)uVar27;
                        uVar27 = CamOsMathDivU64(pstStart_00[6].nNanoSec, (((u64)(u32)(iVar10 * 10000 + (int)((u64)lVar3 >> 0x20)) << 32) | (u32)((int)lVar3)),&g_u64Remainder);
                        iVar10 = *(int *)((int)&pstStart_00[1].nSec + 4);
                        lVar3 = (u64)(u32)pstStart_00[1].nSec * 10000;
                        *(int *)&pstStart_00[7].nSec = (int)uVar27;
                        uVar27 = CamOsMathDivU64(pstStart_00[5].nNanoSec, (((u64)(u32)(iVar10 * 10000 + (int)((u64)lVar3 >> 0x20)) << 32) | (u32)((int)lVar3)),&g_u64Remainder);
                        iVar10 = *(int *)((int)&pstStart_00[1].nSec + 4);
                        lVar3 = (u64)(u32)pstStart_00[1].nSec * 10000;
                        *(int *)&pstStart_00[6].nSec = (int)uVar27;
                        uVar27 = CamOsMathDivU64(pstStart_00[7].nNanoSec, (((u64)(u32)(iVar10 * 10000 + (int)((u64)lVar3 >> 0x20)) << 32) | (u32)((int)lVar3)),&g_u64Remainder);
                        uVar9 = (u32)pstStart_00[1].nNanoSec;
                        *(int *)&pstStart_00[8].nSec = (int)uVar27;
                        if (uVar9 != 0)
                        {
                            uVar8 = ((u32)((u32)pstStart_00[8].nNanoSec) / (u32)(uVar9 * 10));
                            *(u32 *)((int)&pstStart_00[8].nSec + 4) = uVar8;
                            uVar8 = *(u32 *)((int)&pstStart_00[9].nSec + 4);
                            if (uVar8 != 0)
                            {
                                uVar9 = ((u32)(uVar8) / (u32)(uVar9));
                                uVar9 = ((u32)(uVar9 * 100) / (u32)(uVar19 / 100000));
                                *(u32 *)((int)&pstStart_00[9].nNanoSec + 4) = uVar9;
                                uVar9 = ((u32)(*(int *)((int)&pstStart_00[10].nSec + 4) * 100) / (u32)(uVar19 / 1000));
                                *(u32 *)((int)&pstStart_00[10].nNanoSec + 4) = uVar9;
                            }
                        }
                        uVar9 = *(u32 *)((int)&pstStart_00[1].nNanoSec + 4);
                        if (uVar9 != 0)
                        {
                            uVar8 = ((u32)((u32)pstStart_00[9].nSec) / (u32)(uVar9 * 10));
                            *(u32 *)((int)&pstStart_00[8].nNanoSec + 4) = uVar8;
                            uVar8 = (u32)pstStart_00[9].nNanoSec;
                            if (uVar8 != 0)
                            {
                                uVar9 = ((u32)(uVar8) / (u32)(uVar9));
                                uVar9 = ((u32)(uVar9 * 100) / (u32)(uVar19 / 100000));
                                *(u32 *)&pstStart_00[10].nSec = uVar9;
                                uVar9 = ((u32)((int)pstStart_00[10].nNanoSec * 100) / (u32)(uVar19 / 1000));
                                *(u32 *)&pstStart_00[0xb].nSec = uVar9;
                            }
                        }
                        pstStart_00[1].nSec = 0;
                        pstStart_00[2].nNanoSec = 0;
                        pstStart_00[3].nNanoSec = 0;
                        pstStart_00[4].nNanoSec = 0;
                        pstStart_00[6].nNanoSec = 0;
                        pstStart_00[5].nNanoSec = 0;
                        pstStart_00[7].nNanoSec = 0;
                        sVar4 = pstStart_00[0xb].nNanoSec;
                        pstStart_00[1].nNanoSec = 0;
                        *(u32 *)&pstStart_00[8].nNanoSec = 0;
                        pstStart_00[9].nSec = 0;
                        *(u32 *)&pstStart_00[9].nNanoSec = 0;
                        *(u32 *)((int)&pstStart_00[10].nSec + 4) = 0;
                        *(u32 *)&pstStart_00[10].nNanoSec = 0;
                        *(u32 *)&pstStart_00[0xb].nNanoSec = 0;
                        *(int *)((int)&pstStart_00[0xb].nNanoSec + 4) = (int)sVar4;
                    }
                    pstStart_00 = (CamOsTimespec_t *)&pstStart_00[0xc].nNanoSec;
                    local_6c = local_6c + 1;
                } while ((ST_CtxLastIPRcParam *)pstStart_00 != pstCtx_0->stLastFrameRcParam);
                if (pstEncRet->stFrameInfo.eRefType == E_MI_VENC_IMPL_REF_TYPE_BASE_IDR)
                {
                    iVar10 = *(int *)((int)&pstCtx_0->stVencStat.u64TotalByte + 4);
                    uVar9 = pstEncRet->u32OutputBufUsed;
                    *(u32 *)&pstCtx_0->stVencStat.u64GopByte = (u32)*puVar21 - uVar9;
                    *(u32 *)((int)&pstCtx_0->stVencStat.u64GopByte + 4) = iVar10 - (u32)((u32)*puVar21 < uVar9);
                    *(MI_U32 *)&pstCtx_0->stVencStat.u64TotalByte = pstEncRet->u32OutputBufUsed;
                    *(u32 *)((int)&pstCtx_0->stVencStat.u64TotalByte + 4) = 0;
                }
                MVar20 = 0;
                CamOsGetMonotonicTime((CamOsTimespec_t *)&pstCtx_0->stVencStat);
                pstCtx_0->u32DoneoutCnt = pstCtx_0->u32DoneoutCnt + 1;
                goto LAB_60017b94;
            }
            pstEncRet->eStatus = E_MI_VENC_IMPL_Result_Requset_I;
            pu8Fmt = "[%s_%d]DrvVencCtxEncDone fail\n";
            uVar12 = 0xe5e;
        }
    }
    VenLogE(pu8Fmt,"MI_VENC_Wrapper_EncodeFrameDone",uVar12);
    MVar20 = 3;
LAB_60017b94:
    CamOsMemset(pstCtx_0->stSeqParam.stDumpRegMapBuf.pVirtAddr,0, pstCtx_0->stSeqParam.stDumpRegMapBuf.u32Size);
    p_Var14 = pstCtx_0->stSeqParam.funcFlushCacheCb;
    uVar9 = pstCtx_0->stSeqParam.stDumpRegMapBuf.u32Size;
    pvVar6 = pstCtx_0->stSeqParam.stDumpRegMapBuf.pVirtAddr;
    if (p_Var14 == NULL)
    {
        CamOsMemFlush(pvVar6,uVar9);
    }
    else
        (*p_Var14)(pvVar6,uVar9);
    CamOsMemset(pstCtx_0->stSeqParam.stFrameDumpMapBuf.pVirtAddr,0, pstCtx_0->stSeqParam.stFrameDumpMapBuf.u32Size);
    p_Var14 = pstCtx_0->stSeqParam.funcFlushCacheCb;
    uVar9 = pstCtx_0->stSeqParam.stFrameDumpMapBuf.u32Size;
    pvVar6 = pstCtx_0->stSeqParam.stFrameDumpMapBuf.pVirtAddr;
    if (p_Var14 == NULL)
    {
        CamOsMemFlush(pvVar6,uVar9);
    }
    else
        (*p_Var14)(pvVar6,uVar9);
    return MVar20;
}

MS_S32 MI_VENC_Wrapper_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE pstDevHandle, MI_VENC_IMPL_AddOutBuf_t *pstAddOutBuf)
{
    ST_DrvVencDev *pstDrvVencDev = (ST_DrvVencDev *)pstDevHandle;
    ST_VencBuf     sBspBufferInfo;

    if (pstDrvVencDev == NULL)
    {
        VenLogE("[%s %d] ERR dev\n", VENC_FILE_NAME, 0xf29);
        return E_MHAL_ERR_NULL_PTR;
    }
    if (pstAddOutBuf == NULL)
    {
        VenLogE("[%s %d] ERR dev\n", VENC_FILE_NAME, 0xf2f);
        return E_MHAL_ERR_NULL_PTR;
    }
    if (pstDrvVencDev->s8SliceDoneCtxId != -1 && pstDrvVencDev->s8SliceDoneCtxId < 64)
    {
        ST_DrvVencCtx *   pstCtx        = (ST_DrvVencCtx *)pstDrvVencDev->pContext[pstDrvVencDev->s8SliceDoneCtxId];
        ST_HalFrameParam *pstFrameParam = &pstCtx->stFrameParam;

        pstFrameParam->u32MultiTileStartPhyAddr[pstFrameParam->u8EncodeTileCnt++] = pstAddOutBuf->phyOutBuff >> 4;
        pstDrvVencDev->s8SliceDoneCtxId                                          = -1;
    }
    sBspBufferInfo.u64PhyAddr = pstAddOutBuf->phyOutBuff;
    sBspBufferInfo.u32Size    = pstAddOutBuf->u32OutBuffSize;
    DrvVencAddOutBuffer(pstDrvVencDev, &sBspBufferInfo);
    return 0;
}

MS_S32 MI_VENC_Wrapper_CheckInstanceStatus(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_InstanceStatus_e *penStatus)
{
    ST_DrvVencCtx *pstCtx        = (ST_DrvVencCtx *)pstInstHandle;
    codec_status_e eCodecStatus  = CODEC_STATE_OTHERS;
    ST_DrvVencDev *pstDrvVencDev = (ST_DrvVencDev *)pstCtx->pDrvVencDev;

    if (pstCtx->eInstStatus == E_DRV_INST_STATUS_CREATE || pstDrvVencDev->u8PreReset == 1)
    {
        VenLogE("%s %d. err status 0x%x 0x%x\n", VENC_FILE_NAME, 0xf4d, pstCtx->eInstStatus, pstDrvVencDev->u8PreReset);
        return E_MHAL_ERR_SYS_NOTREADY;
    }
    DrvVencCtxCheckStatus(pstCtx, &eCodecStatus);
    if (eCodecStatus == CODEC_STATE_DONE)
    {
        *penStatus = E_MI_VENC_IMPL_TASK_DONE;
        CamOsGetMonotonicTime(&pstCtx->stVencStat.stIsrEndTime);
    }
    else if (eCodecStatus == CODEC_STATE_DROP_FRAME)
    {
        *penStatus = E_MI_VENC_IMPL_TASK_DROP;
    }
    else if (eCodecStatus == CODEC_STATE_RE_ENCODE)
    {
        *penStatus = E_MI_VENC_IMPL_TASK_BUSY;
    }
    else if (pstDrvVencDev->pHwTimeoutInst != NULL && pstDrvVencDev->pHwTimeoutInst == pstCtx)
    {
        *penStatus = E_MI_VENC_IMPL_TASK_HW_TIMEOUT;
    }
    else
    {
        switch (pstCtx->eInstStatus)
        {
            case E_DRV_INST_STATUS_BUSY:
            case E_DRV_INST_STATUS_BUSY_WITH_BUF_FULL:
            case E_DRV_INST_STATUS_RE_ENCODE:
                *penStatus = E_MI_VENC_IMPL_TASK_BUSY;
                break;
            case E_DRV_INST_STATUS_HW_TIMEOUT:
                *penStatus = E_MI_VENC_IMPL_TASK_HW_TIMEOUT;
                break;
            default:
                *penStatus = E_MI_VENC_IMPL_TASK_IDLE;
                break;
        }
    }
    return 0;
}

MS_S32 MI_VENC_Wrapper_SetParamDumpBuffer(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_IMPL_DumpBuffer_t *pstDumpBuffer)
{
    ST_DrvVencCtx *pstCtx  = (ST_DrvVencCtx *)pstInstHandle;
    uint32         u32Size = sizeof(pstDumpBuffer->u8FilePath);

    pstCtx->stFrameParam.u8DumpBuffer = (pstDumpBuffer->eMiVencImplUtDumpType & E_MI_VENC_IMPL_UT_DUMP_TYPE_PATTERN) ? 1 : 0;
    pstCtx->stFrameParam.u8DumpCfg    = (pstDumpBuffer->eMiVencImplUtDumpType & E_MI_VENC_IMPL_UT_DUMP_TYPE_CFG) ? 1 : 0;
    if (pstCtx->eInstStatus == E_DRV_INST_STATUS_CREATE)
    {
        CamOsMemcpy(pstCtx->stSeqParam.u8SeqDumpPath, pstDumpBuffer->u8FilePath, u32Size);
    }
    else
    {
        CamOsMemcpy(pstCtx->stSeqParam.u8DumpPath, pstDumpBuffer->u8FilePath, u32Size);
    }
    return 0;
}

MS_S32 MI_VENC_WrapperSetParamPenalty(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_IMPL_Penalty_t *pstImplPenalty)
{
    *(MI_S16 *)((int)pstInstHandle + 0x94) = pstImplPenalty->s16Intra4x4Penalty;
    *(MI_S16 *)((int)pstInstHandle + 0x96) = pstImplPenalty->s16Intra8x8Penalty;
    *(MI_S16 *)((int)pstInstHandle + 0x98) = pstImplPenalty->s16Intra16x16Penalty;
    *(MI_S16 *)((int)pstInstHandle + 0x9a) = pstImplPenalty->s16Intra32x32Penalty;
    *(MI_S16 *)((int)pstInstHandle + 0x9c) = pstImplPenalty->s16Inter8x8Penalty;
    *(MI_S16 *)((int)pstInstHandle + 0x9e) = pstImplPenalty->s16Inter16x16Penalty;
    *(MI_S16 *)((int)pstInstHandle + 0xa0) = pstImplPenalty->s16Inter32x32Penalty;
    *(MI_S16 *)((int)pstInstHandle + 0xa2) = pstImplPenalty->s16Skip8x8Penalty;
    *(MI_S16 *)((int)pstInstHandle + 0xa4) = pstImplPenalty->s16Skip16x16Penalty;
    *(MI_S16 *)((int)pstInstHandle + 0xa6) = pstImplPenalty->s16Skip32x32Penalty;
    DrvVencCtxSetSplitPenalty((ST_HalPenaltyParam *)((int)pstInstHandle + 0x94));
    *(u32 *)((int)pstInstHandle + 0xe58) = *(u32 *)((int)pstInstHandle + 0xe58) | 0x20;
    return 0;
}

MS_S32 MI_VENC_Wrapper_SetParamScalinglist(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_IMPL_Scalinglist_t *pstImplScalinglist)
{
    s8 cVar1;
    int iVar2;

    iVar2 = pstImplScalinglist->s32Scalinglist;
    *(int *)((int)pstInstHandle + 0xc58) = iVar2;
    if (((*(int *)((int)pstInstHandle + 4) == 1) && (*(int *)((int)pstInstHandle + 0x68) != 100)) && (iVar2 == 2))
    {
        *(u32 *)((int)pstInstHandle + 0xc58) = 1;
        VenLogE("AVC main/base profile not support scalinglist on,set semi\n");
    }
    cVar1 = (s8)pstImplScalinglist->s32InputRamdomScalinglist;
    *(s8 *)((int)pstInstHandle + 0xc5c) = cVar1;
    if (cVar1 == 1)
    {
        CamOsMemcpy((void *)((int)pstInstHandle + 0xc5d),pstImplScalinglist->scalinglist_intra4x4_luma, 0x10);
        CamOsMemcpy((void *)((int)pstInstHandle + 0xc6d),pstImplScalinglist->scalinglist_inter4x4_luma, 0x10);
        CamOsMemcpy((void *)((int)pstInstHandle + 0xc7d),pstImplScalinglist->scalinglist_intra8x8_luma, 0x40);
        CamOsMemcpy((void *)((int)pstInstHandle + 0xcbd),pstImplScalinglist->scalinglist_inter8x8_luma, 0x40);
        CamOsMemcpy((void *)((int)pstInstHandle + 0xcfd),pstImplScalinglist->scalinglist_intra4x4_chroma ,0x10);
        CamOsMemcpy((void *)((int)pstInstHandle + 0xd0d),pstImplScalinglist->scalinglist_inter4x4_chroma ,0x10);
        CamOsMemcpy((void *)((int)pstInstHandle + 0xd1d),pstImplScalinglist->scalinglist_intra8x8_chroma ,0x40);
        CamOsMemcpy((void *)((int)pstInstHandle + 0xd5d),pstImplScalinglist->scalinglist_inter8x8_chroma ,0x40);
        if (*(int *)((int)pstInstHandle + 4) == 2)
        {
            CamOsMemcpy((void *)((int)pstInstHandle + 0xd9d), pstImplScalinglist->scalinglist_intra16x16_32x32,0x40);
            CamOsMemcpy((void *)((int)pstInstHandle + 0xddd), pstImplScalinglist->scalinglist_inter16x16_32x32,0x40);
        }
    }
    *(u32 *)((int)pstInstHandle + 0xe58) = *(u32 *)((int)pstInstHandle + 0xe58) | 1;
    return 0;
}

int32 MI_VENC_Wrapper_DebugSetProcRcParams(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_ProcDebugParams_t *pstProcDebugParams)
{
    u32 uVar1;
    int iVar2;
    int iVar3;
    MI_BOOL bVar4;
    ST_DrvVencCtx *pstCtx = (void *)pstInstHandle;

    uVar1 = (u32)pstProcDebugParams->s64ChangeMask;
    if (uVar1 != 0 || *(int *)((int)&pstProcDebugParams->s64ChangeMask + 4) != 0)
    {
        if ((uVar1 & 1) != 0)
            pstCtx->stSeqParam.stProcAdvanceRcParam.s8IfbcLevel = pstProcDebugParams->s8IfbcLevel ;
        if ((uVar1 & 2) != 0)
            pstCtx->stSeqParam.stProcAdvanceRcParam.s8HvsLevel = pstProcDebugParams->s8HvsLevel;
        if ((uVar1 & 4) != 0)
            pstCtx->stSeqParam.stProcAdvanceRcParam.s8RegCuIncDeltaQp = pstProcDebugParams->s8CuIncDeltaQp;
        if ((uVar1 & 8) != 0)
            pstCtx->stSeqParam.stProcAdvanceRcParam.s8RegCuDecDeltaQp = pstProcDebugParams->s8CuDecDeltaQp;
        if ((uVar1 & 0x10) != 0)
            pstCtx->stSeqParam.stProcAdvanceRcParam.s8LambdaCalAlg = pstProcDebugParams->s8LambdaCalAlg;
        if ((uVar1 & 0x20) != 0)
            pstCtx->stSeqParam.stProcAdvanceRcParam.s8LambdaFactorI = pstProcDebugParams->s8LambdaFactorI;
        if ((uVar1 & 0x40) != 0)
            pstCtx->stSeqParam.stProcAdvanceRcParam.s8LambdaFactorP = pstProcDebugParams->s8LambdaFactorP;
        if ((uVar1 & 0x80) != 0)
            pstCtx->stSeqParam.stDeflickerSeqParam.u8SeqDeflickerEnable = pstProcDebugParams->s8DeflickerEnable;
        if ((uVar1 & 0x100) != 0)
            pstCtx->stSeqParam.stDeflickerSeqParam.u8RcDeflickerLevel = pstProcDebugParams->s8DeflickerRcMinIntraBitRatio;
        if ((uVar1 & 0x200) != 0)
            pstCtx->stSeqParam.stDeflickerSeqParam.eDeflickerHwLevel = E_DEFLICKER_MODE_LEVEL_7 - (int)pstProcDebugParams->s8DeflickerHwLevel;
        if ((uVar1 & 0x800000) != 0)
            pstCtx->stSeqParam.stDeflickerSeqParam.u8DeflickerRcMinIntraBitRatioEx = pstProcDebugParams->s8DeflickerRcMinIntraBitRatioEx;
        if ((uVar1 & 0x800) != 0)
            pstCtx->stSeqParam.stProcAdvanceRcParam.s8BitTolerance = pstProcDebugParams->s8BitTolerance;
        if ((uVar1 & 0x4000) != 0)
            pstCtx->stSeqParam.stProcAdvanceRcParam.s8IntitalQp = pstProcDebugParams->s8IntitalQp ;
        if ((uVar1 & 0x8000) != 0)
            pstCtx->stSeqParam.stProcAdvanceRcParam.s8MaxIncQp = pstProcDebugParams->s8MaxIncQp;
        if ((uVar1 & 0x10000) != 0)
            pstCtx->stSeqParam.stProcAdvanceRcParam.s8MaxDecQp = pstProcDebugParams->s8MaxDecQp;
        if ((uVar1 & 0x1000) != 0)
            pstCtx->stSeqParam.stProcAdvanceRcParam.s32VbvBufferSize = pstProcDebugParams->s32VbvBufferSize;
        if ((uVar1 & 0x2000) != 0)
            pstCtx->stSeqParam.stProcAdvanceRcParam.s8VbvBufferInitLevel = pstProcDebugParams->s8VbvBufferInitLevel;
        if ((uVar1 & 0x20000) != 0)
            pstCtx->stSeqParam.stProcAdvanceRcParam.s8AdvanceOptions = pstProcDebugParams->s8AdvanceOptions;
        if ((uVar1 & 0x40000) != 0)
            pstCtx->stSeqParam.stProcAdvanceRcParam.s8IBitReferPeriod = pstProcDebugParams->s8IBitReferPeriod;
        if ((uVar1 & 0x80000) != 0)
            pstCtx->stSeqParam.stProcAdvanceRcParam.s8MDResponseSpeed = pstProcDebugParams->s8MDResponseSpeed;
        if ((uVar1 & 0x100000) != 0)
            pstCtx->stSeqParam.stProcAdvanceRcParam.s8MDDownSpeedRatio = pstProcDebugParams->s8MDDownSpeedRatio;
        if ((uVar1 & 0x200000) != 0)
            pstCtx->stSeqParam.stProcAdvanceRcParam.s8StillBRCompensate = pstProcDebugParams->s8StillBRCompensate;
        iVar3 = 0;
        if ((uVar1 & 0x400000) != 0)
        {
            iVar3 = (int)pstProcDebugParams->s8QualityStyle;
            pstCtx->stSeqParam.stProcAdvanceRcParam.s8QualityStyle = pstProcDebugParams->s8QualityStyle;
        }
        bVar4 = (uVar1 & 0x1000000) != 0;
        iVar2 = 0;
        if (bVar4)
        {
            iVar3 = (int)pstProcDebugParams->s8DefloatMode;
            iVar2 = 0x1ae4;
        }
        if (bVar4)
            *(int *)(&pstCtx->u8CtxId + iVar2) = iVar3;
        if ((uVar1 & 0x2000000) != 0)
            pstCtx->stSeqParam.u8SkipPenaltStren = pstProcDebugParams->u8SkipPenaltStren;
        if ((uVar1 & 0x8000000) != 0)
            pstCtx->stSeqParam.u8DefloatSensitivity = pstProcDebugParams->u8DefloatSensitivity;
        if ((uVar1 & 0x10000000) != 0)
            pstCtx->stSeqParam.u8DefloatInternalMvFrameCnt = pstProcDebugParams->u8DefloatInternalMvFrameCnt;
        pstProcDebugParams->s64ChangeMask = 0;
        pstCtx->stSeqParam.u8RcChanged = 1;
    }
    return 0;
}

