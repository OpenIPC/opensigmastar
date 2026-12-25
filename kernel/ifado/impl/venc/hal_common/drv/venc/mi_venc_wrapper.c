#include "../pub/mi_venc_wrapper.h"
#include "../../../../../interface/include/common/mi_common_modparam.h"
#include "../../../../../linux/init/venc/venc_init.h"
#include "../../../../sys/hal_common/hal_cmdq_internal.h"
#include "../../hal/common/inc/hal_math.h"
#include "../../hal/common/inc/hal_vcodec_common.h"
#include "../../hal/ifado/venc/inc/hal_venc_rc.h"
#include "../../hal/ifado/venc/sstar_v5/venc/inc/hal_venc_ops.h"
#include "cam_os_wrapper.h"
#include "inc/drv_venc50_common.h"
#include "inc/drv_venc_ctx.h"
#include "inc/drv_venc_dev.h"
#include "inc/drv_venc_dev_resource.h"
#include "inc/drv_venc_ramlog.h"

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
uint32 g_u32ScdnMode               = 0x20;
uint8  g_u16OnlyRingChnSetBlockScl = 1;
uint8  g_u8VenParaCfgPath[VENC_CFG_PATH_LEN]     = "/config/venc_fw/ven_para.cfg";
uint16 g_u16VenMiuPChn             = 4;

static uint64 _DrvVencTimespecDiffNs(CamOsTimespec_t *pstStart, CamOsTimespec_t *pstStop)
{
    return (pstStop->nSec - pstStart->nSec) * 1000000000LL + pstStop->nNanoSec - pstStart->nNanoSec;
}

void MI_VENC_Wrapper_SetModParam(void)
{
    uint16 u16OnlyRingBlockScl = g_u16OnlyRingChnSetBlockScl;

    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC", "CUST_AVC_SPS", E_MI_MODPARAMTYPE_MI_U32, &g_u32CustAvcSps);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC", "SCDN_MODE", E_MI_MODPARAMTYPE_MI_U32, &g_u32ScdnMode);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC", "FullRangRoiQpMap", E_MI_MODPARAMTYPE_MI_U16, &g_u16FullRangRoiQpMap);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC", "OnlyRingBlockScl", E_MI_MODPARAMTYPE_MI_U16, &u16OnlyRingBlockScl);
    g_u16OnlyRingChnSetBlockScl = u16OnlyRingBlockScl ? 1 : 0;
    MI_COMMON_MODPARAM_GETSTRING("E_MI_MODULE_ID_VENC", "VenParaCfg", sizeof(g_u8VenParaCfgPath), g_u8VenParaCfgPath);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC", "VenMiuPChn", E_MI_MODPARAMTYPE_MI_U16, &g_u16VenMiuPChn);
    if (g_u16VenMiuPChn == 0)
    {
        g_u16VenMiuPChn = 4;
    }
}

static uint8 _DrvVencCheckMheDisable(void)
{
    return 0;
}

static uint8 _DrvVencCheckMfeDisable(void)
{
    return (*(volatile uint16 *)0xfd0045c0 >> 6) & 0x1;
}

static void _VencWrapperIsrProcess(int32 s32Irq, void *pPriv)
{
    ST_DrvVencDev *       pstDrvVencDev = (ST_DrvVencDev *)pPriv;
    MI_VENC_IMPL_Status_t stStatus;
    ST_HalVencIsrStatus   stIsrStatus;
    ST_DrvVencCtx *       pstCtx;
    ST_HalFrameParam *    pstFrameParam;
    ST_VencBuf *          pstReEncodeRegMapBuf = NULL;

    CamOsMemset(&stIsrStatus, 0, sizeof(stIsrStatus));
    if (pstDrvVencDev == NULL)
    {
        return;
    }
    if (HalVencIsrHandlerPartA(pstDrvVencDev->pstVencIos, &stIsrStatus) != E_CODEC_RET_SUCCESS)
    {
        return;
    }
    pstDrvVencDev->u32DevIsrCnt++;
    if (pstDrvVencDev->pIsrCB == NULL)
    {
        return;
    }

    if ((stIsrStatus.eCodecStatus == CODEC_STATE_BSBUF_EMPTY || stIsrStatus.eCodecStatus == CODEC_STATE_SLICE_DONE || stIsrStatus.eCodecStatus == CODEC_STATE_RE_ENCODE)
        && pstDrvVencDev->pContext[stIsrStatus.u32InstId] == NULL)
    {
        VenLogE("%s %d. isr status %d of unknown chn %d\n", VENC_FILE_NAME, 150, stIsrStatus.eCodecStatus, stIsrStatus.u32InstId);
        return;
    }
    switch (stIsrStatus.eCodecStatus)
    {
        case CODEC_STATE_DONE:
            stStatus.eIrqSts = E_MI_VENC_IMPL_FRM_DONE;
            pstDrvVencDev->u32DevDoneIsrCnt++;
            break;
        case CODEC_STATE_DROP_FRAME:
            stStatus.eIrqSts = E_MI_VENC_IMPL_RING_DROP;
            break;
        case CODEC_STATE_BSBUF_EMPTY:
        case CODEC_STATE_SLICE_DONE:
            pstCtx        = (ST_DrvVencCtx *)pstDrvVencDev->pContext[stIsrStatus.u32InstId];
            pstFrameParam = &pstCtx->stFrameParam;
            if (stIsrStatus.eCodecStatus == CODEC_STATE_SLICE_DONE)
            {
                stStatus.eIrqSts                = E_MI_VENC_IMPL_SLICE_DONE;
                pstCtx->eInstStatus             = E_DRV_INST_STATUS_BUSY_WITH_SLICE_DONE;
                pstDrvVencDev->s8SliceDoneCtxId = stIsrStatus.u32InstId;
            }
            else
            {
                stStatus.eIrqSts    = E_MI_VENC_IMPL_BUF_RDY_UNDER_RUN;
                pstCtx->eInstStatus = E_DRV_INST_STATUS_BUSY_WITH_BUF_FULL;
            }
            stStatus.phyCurrInBuf      = stIsrStatus.u64CurrInBuf;
            stStatus.u32CurrOutBufSize = (stIsrStatus.u32CurrOutBufSize >> 3) + (pstFrameParam->u8FirstAddBuf == 1 ? pstFrameParam->u16ReserveHeaderLen : 0);
            stStatus.phyCurrOutBuf     = pstFrameParam->u8FirstAddBuf == 1 ? stIsrStatus.u64CurrOutBuf - pstFrameParam->u16ReserveHeaderLen : stIsrStatus.u64CurrOutBuf;
            stStatus.pstTaskInfo       = pstCtx->pstTaskInfo;
            pstCtx->u32BuffulIsrCnt++;
            pstFrameParam->u8FirstAddBuf = 0;
            pstFrameParam->stCurFrameDoneInfo.u32TotalAddBufferSize += stIsrStatus.u32CurrOutBufSize;
            break;
        case CODEC_STATE_HW_TIMEOUT:
            stStatus.eIrqSts              = E_MI_VENC_IMPL_HW_TIMEOUT;
            pstDrvVencDev->pHwTimeoutInst = pstDrvVencDev->pContext[stIsrStatus.u32InstId];
            break;
        case CODEC_STATE_RE_ENCODE:
            pstCtx                     = (ST_DrvVencCtx *)pstDrvVencDev->pContext[stIsrStatus.u32InstId];
            pstFrameParam              = &pstCtx->stFrameParam;
            stStatus.phyCurrInBuf      = stIsrStatus.u64CurrInBuf;
            stStatus.u32CurrOutBufSize = (stIsrStatus.u32CurrOutBufSize >> 3) + (pstFrameParam->u8FirstAddBuf == 1 ? pstFrameParam->u16ReserveHeaderLen : 0);
            stStatus.phyCurrOutBuf     = pstFrameParam->u8FirstAddBuf == 1 ? stIsrStatus.u64CurrOutBuf - pstFrameParam->u16ReserveHeaderLen : stIsrStatus.u64CurrOutBuf;
            pstCtx->eInstStatus        = E_DRV_INST_STATUS_RE_ENCODE;
            stStatus.eIrqSts           = E_MI_VENC_IMPL_RE_ENCODE;
            stStatus.pstTaskInfo       = pstCtx->pstTaskInfo;
            pstReEncodeRegMapBuf       = pstCtx->stSeqParam.stReEncodeRegMapBuf;
            pstCtx->u32ReencodeIsrCnt++;
            break;
        default:
            stStatus.eIrqSts = E_MI_VENC_IMPL_OTHERS;
            VenLogE("%s %d. error isr status %d, chn id %d, dev id %d\n", VENC_FILE_NAME, 221, stIsrStatus.eCodecStatus, stIsrStatus.u32InstId, pstDrvVencDev->u32DevId);
            return;
    }

    stStatus.phDev = pstDrvVencDev;
    pstDrvVencDev->pIsrCB(s32Irq, &stStatus);
    HalVencIsrHandlerPartB(pstDrvVencDev->pstVencIos, stIsrStatus, pstReEncodeRegMapBuf);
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
            _VencWrapperDestroyCmdq(pstDrvVencDev);
            return -1;
        }
    }
    return 0;
}

static void _VencWrapperPrepareMemCmdqBuffAddress(MHAL_CMDQ_CmdqInterface_t *pstCmdqInf, u32 u32CmdqRegBase, ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    u32   u32WriteCnt  = pstSeqParam->stCmdqBufInfo.u32CmdCnt;
    void *pWriteBuf    = pstSeqParam->stCmdqBufInfo.stCmdqBuf.pVirtAddr;
    s32   s32CmdqBuffUsed;
    u64   u64CmdqBufStartAddr = 0;

    if (u32WriteCnt)
    {
        pstCmdqInf->MHAL_CMDQ_WriteRegCmdqMaskMulti(pstCmdqInf, pWriteBuf, u32WriteCnt);
    }
    pstCmdqInf->MHAL_CMDQ_WriteRegCmdq(pstCmdqInf, VENC_CMDQ_WAIT_REG, VENC_CMDQ_WAIT_VALUE);
    HAL_CMDQ_GetInternalApis()->mhal_cmdq_GetMemCmdqBufAddr(pstCmdqInf, (ss_miu_addr_t *)&u64CmdqBufStartAddr);
    s32CmdqBuffUsed = pstCmdqInf->MHAL_CMDQ_GetMemCmdqUsedSize(pstCmdqInf);
    if (s32CmdqBuffUsed < 0)
    {
        VenLogE("buf used error\n");
    }
    if (s32CmdqBuffUsed & 0xf)
    {
        pstCmdqInf->MHAL_CMDQ_WriteRegCmdq(pstCmdqInf, (u32CmdqRegBase << 8) | 0xf0, 0);
        s32CmdqBuffUsed = pstCmdqInf->MHAL_CMDQ_GetMemCmdqUsedSize(pstCmdqInf);
        if (s32CmdqBuffUsed < 0)
        {
            VenLogE("cmdq buff used size(%d)<0\n", s32CmdqBuffUsed);
        }
    }
    pstFrameParam->u32MemCmdqStartAddr = u64CmdqBufStartAddr >> 4;
    pstFrameParam->u32MemCmdqEndAddr   = (u64CmdqBufStartAddr + s32CmdqBuffUsed) >> 4;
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
    ST_HalSeqParam *pstSeqParam = &pstCtx->stSeqParam;

    if (pstSeqParam->s16UserDataCnt >= VENC_USER_DATA_MAX_CNT)
    {
        VenLogE("id %d Cnt:%d  overflow max (%d)\n", pstSeqParam->u8CtxId, pstSeqParam->s16UserDataCnt, VENC_USER_DATA_MAX_CNT);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    if (pVEncUserData->u32Len < 1 || pVEncUserData->u32Len > VENC_USER_DATA_MAX_LEN || pVEncUserData->pu8Data == NULL)
    {
        VenLogE("id %d invalid input buffer:%p len:%d Range[1, 1024]\n", pstSeqParam->u8CtxId, pVEncUserData->pu8Data, pVEncUserData->u32Len);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    if (pstSeqParam->pUserData == NULL)
    {
        pstSeqParam->s16UserDataTotalSize = VENC_USER_DATA_BUF_SIZE;
        VEN_MEM_ALLOC(pstSeqParam->pUserData, pstSeqParam->s16UserDataTotalSize, 492);
        pstSeqParam->s16UserDataSize = 0;
        pstSeqParam->s16UserDataCnt  = 0;
        if (pstSeqParam->pUserData == NULL)
        {
            VenLogE("id %d MEM_ALLC stUserData error.\n", pstSeqParam->u8CtxId);
            return E_MHAL_ERR_NOMEM;
        }
    }
    if (_VencWrapperPutUserData(pstCtx, pVEncUserData->pu8Data, pVEncUserData->u32Len, eType) != 0)
    {
        VenLogE("id %d _PutUserData error.\n", pstSeqParam->u8CtxId);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    return 0;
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
    ST_HalCustomMapCfg *   pstCustomMapCfg    = &pstSeqParam->stCustomMapCfg;
    ST_HalCurFrameMapInfo *pstCurFrameMapInfo = &pstCtx->stFrameParam.stCurFrameMapInfo;
    int32                  s32CurBufSize = 0, s32MbWidth = 0, s32MbHeight = 0, s32MbCnt = 0;

    if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_AVC || pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_HEVC)
    {
        s32MbWidth    = (pstCtx->stSeqParam.stResParam.u16EncWidth + 31) >> 5;
        s32MbHeight   = (pstCtx->stSeqParam.stResParam.u16EncHeight + 31) >> 5;
        s32MbCnt      = s32MbWidth * s32MbHeight;
        s32CurBufSize = VENC_MAP_SIZE(s32MbCnt);
    }

    if (pstCurFrameMapInfo->u8BgSkip)
    {
        CamOsMemset(pstCustomMapCfg->stQpMapBuf.pVirtAddr, pstCustomMapCfg->u8AbsRoi ? 0x40 : 0x60, s32CurBufSize);
    }
    else if (pstCustomMapCfg->u32RoiEnable)
    {
        CamOsMemset(pstCustomMapCfg->stQpMapBuf.pVirtAddr, pstCustomMapCfg->u8AbsRoi ? 0 : 0x20, s32CurBufSize);
    }

    if (pstCustomMapCfg->u32RoiEnable && pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_AVC)
    {
        EncCustomMap *pstCustomMapBuf = (EncCustomMap *)pstCustomMapCfg->stQpMapBuf.pVirtAddr;
        int32         s32Idx, s32X, s32Y, s32StartX, s32StartY, s32Width, s32Height, s32MbAddr, s32MbAddrHor;
        int32         s32WidthAln16  = (pstCtx->stSeqParam.stResParam.u16EncWidth + 15) >> 4;
        int32         s32HeightAln16 = (pstCtx->stSeqParam.stResParam.u16EncHeight + 15) >> 4;

        for (s32Idx = 0; s32Idx < VENC_ROI_NUM; s32Idx++)
        {
            if (!pstCustomMapCfg->stRoiIndex[s32Idx].u16Enable)
            {
                continue;
            }
            s32StartX = HalVcodecMathIntClip3(0, s32WidthAln16, pstCustomMapCfg->stRoiIndex[s32Idx].u16PosX);
            s32StartY = HalVcodecMathIntClip3(0, s32HeightAln16, pstCustomMapCfg->stRoiIndex[s32Idx].u16PosY);
            s32Width  = HalVcodecMathIntClip3(0, s32WidthAln16 - s32StartX, pstCustomMapCfg->stRoiIndex[s32Idx].u16RecW);
            s32Height = HalVcodecMathIntClip3(0, s32HeightAln16 - s32StartY, pstCustomMapCfg->stRoiIndex[s32Idx].u16RecH);
            if ((s32StartX + s32Width) & 1)
            {
                s32Width++;
            }
            if ((s32StartY + s32Height) & 1)
            {
                s32Height++;
            }
            if (s32StartX & 1)
            {
                s32StartX--;
            }
            if (s32StartY & 1)
            {
                s32StartY--;
            }
            s32StartX >>= 1;
            s32StartY >>= 1;
            s32Width >>= 1;
            s32Height >>= 1;
            s32MbAddr = s32StartY * s32MbWidth + s32StartX;
            for (s32X = s32StartX; s32X < s32StartX + s32Width; s32X++)
            {
                s32MbAddrHor = s32StartY * s32MbWidth + s32X;
                if (_VencWrapperCheckAddrReasonable(s32MbAddrHor, s32MbCnt))
                {
                    pstCustomMapBuf[s32MbAddrHor].field.u8Qp        = pstCustomMapCfg->stRoiIndex[s32Idx].u16RoiQp;
                    pstCustomMapBuf[s32MbAddrHor].field.u8ForceMode = 0;
                }
            }
            s32MbAddrHor = s32MbAddr;
            for (s32Y = s32StartY + 1; s32Y < s32StartY + s32Height; s32Y++)
            {
                s32MbAddr += s32MbWidth;
                if (_VencWrapperCheckAddrReasonable(s32MbAddr, s32MbCnt))
                {
                    CamOsMemcpy(&pstCustomMapBuf[s32MbAddr], &pstCustomMapBuf[s32MbAddrHor], s32Width);
                }
            }
        }
    }
    else if (pstCustomMapCfg->u32RoiEnable && pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_HEVC)
    {
        EncCustomMap *pstCustomMapBuf = (EncCustomMap *)pstCustomMapCfg->stQpMapBuf.pVirtAddr;
        int32         s32Idx, s32SubCtuStartX, s32SubCtuStartY, s32SubCtuWidth, s32SubCtuHeight;
        int32         s32LastOffset;
        uint8         u8RoiQp, i;
        int           s32MapIdx;

        for (s32Idx = 0; s32Idx < VENC_ROI_NUM; s32Idx++)
        {
            int32 s32SubRoiWidth;
            int32 s32SubRoiHeight;

            if (!pstCustomMapCfg->stRoiIndex[s32Idx].u16Enable)
            {
                continue;
            }
            s32SubCtuStartX = HalVcodecMathIntClip3(0, s32MbWidth, pstCustomMapCfg->stRoiIndex[s32Idx].u16PosX);
            s32SubCtuStartY = HalVcodecMathIntClip3(0, s32MbHeight, pstCustomMapCfg->stRoiIndex[s32Idx].u16PosY);
            s32SubCtuWidth  = HalVcodecMathIntClip3(0, s32MbWidth - s32SubCtuStartX, pstCustomMapCfg->stRoiIndex[s32Idx].u16RecW);
            s32SubCtuHeight = HalVcodecMathIntClip3(0, s32MbHeight - s32SubCtuStartY, pstCustomMapCfg->stRoiIndex[s32Idx].u16RecH);
            u8RoiQp         = pstCustomMapCfg->stRoiIndex[s32Idx].u16RoiQp;
            s32SubRoiWidth  = s32SubCtuWidth;
            s32SubRoiHeight = s32SubCtuHeight;
            if (s32SubRoiWidth == 0 || s32SubRoiHeight == 0)
            {
                continue;
            }
            s32LastOffset = (s32MbWidth & 1) && s32SubCtuStartX + s32SubRoiWidth == s32MbWidth ? -1 : 0;
            if (s32SubRoiHeight == 1)
            {
                _VencWrapperHevcFileOneRow(pstCustomMapBuf, s32SubCtuStartX, s32SubCtuStartY, u8RoiQp, s32MbWidth, s32SubRoiWidth, s32LastOffset);
            }
            else
            {
                int32 xoffset = 0;
                int32 yoffset = 0;

                if (s32SubCtuStartY & 1)
                {
                    _VencWrapperHevcFileOneRow(pstCustomMapBuf, s32SubCtuStartX, s32SubCtuStartY, u8RoiQp, s32MbWidth, s32SubRoiWidth, s32LastOffset);
                    s32SubCtuStartY++;
                    s32SubRoiHeight--;
                }
                if ((s32SubCtuStartY + s32SubRoiHeight) & 1)
                {
                    _VencWrapperHevcFileOneRow(pstCustomMapBuf, s32SubCtuStartX, s32SubCtuStartY + s32SubRoiHeight - 1, u8RoiQp, s32MbWidth, s32SubRoiWidth, s32LastOffset);
                    s32SubRoiHeight--;
                }
                if (s32SubCtuStartX & 1)
                {
                    s32SubCtuStartX++;
                    s32SubRoiWidth--;
                    xoffset = -3;
                }
                if ((s32SubCtuStartX + s32SubRoiWidth) & 1)
                {
                    s32SubRoiWidth--;
                    yoffset = 1;
                }
                s32MapIdx = ((s32SubCtuStartY >> 1) * s32MbWidth + ((s32SubCtuStartX >> 1) << 1)) * 2 + (((s32SubCtuStartY & 1) << 1) | (s32SubCtuStartX & 1));
                for (i = 0; i < s32SubRoiHeight / 2; i++)
                {
                    int32 s32RoiIdx = s32MapIdx + xoffset;

                    if (s32RoiIdx < 0 || s32RoiIdx >= pstCustomMapCfg->stQpMapBuf.u32Size)
                    {
                        VenLogE("invalid s32RoiIdx:%d stQpMapBuf.u32Size:%d\n", s32RoiIdx, pstCustomMapCfg->stQpMapBuf.u32Size);
                        return;
                    }
                    pstCustomMapBuf[s32RoiIdx].field.u8Qp            = u8RoiQp;
                    pstCustomMapBuf[s32RoiIdx].field.u8ForceMode     = 0;
                    pstCustomMapBuf[s32RoiIdx + 2].field.u8Qp        = u8RoiQp;
                    pstCustomMapBuf[s32RoiIdx + 2].field.u8ForceMode = 0;
                    if (s32MapIdx < 0 || s32MapIdx >= pstCustomMapCfg->stQpMapBuf.u32Size)
                    {
                        VenLogE("invalid s32MapIdx:%d stQpMapBuf.u32Size:%d\n", s32MapIdx, pstCustomMapCfg->stQpMapBuf.u32Size);
                        return;
                    }
                    if (s32SubRoiWidth < 0 || s32MapIdx + s32SubRoiWidth * 2 > pstCustomMapCfg->stQpMapBuf.u32Size)
                    {
                        VenLogE("invalid s32SubRoiWidth:%d s32MapIdx:%d stQpMapBuf.u32Size:%d\n", s32SubRoiWidth, s32MapIdx, pstCustomMapCfg->stQpMapBuf.u32Size);
                        return;
                    }
                    CamOsMemset(&pstCustomMapBuf[s32MapIdx], u8RoiQp, s32SubRoiWidth * 2);
                    s32RoiIdx                                    = s32MapIdx + s32SubRoiWidth * 2 - 1 + yoffset;
                    pstCustomMapBuf[s32RoiIdx].field.u8Qp        = u8RoiQp;
                    pstCustomMapBuf[s32RoiIdx].field.u8ForceMode = 0;
                    s32RoiIdx                                    = s32MapIdx + s32SubRoiWidth * 2 - 1 + yoffset * 3 + s32LastOffset;
                    pstCustomMapBuf[s32RoiIdx].field.u8Qp        = u8RoiQp;
                    pstCustomMapBuf[s32RoiIdx].field.u8ForceMode = 0;
                    s32MapIdx += s32MbWidth * 2;
                }
            }
        }
    }
    VENC_FLUSH(((ST_DrvVencDev *)pstCtx->pDrvVencDev)->stVencMmaCb.Flush, pstCustomMapCfg->stQpMapBuf.pVirtAddr, s32CurBufSize);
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
    pstCurFrameMapInfo->pstQpMapBuf       = NULL;
    pstCurFrameMapInfo->u8BgSkip          = 0;
    pstCurFrameMapInfo->u8QpMapEnable     = 0;
    pstCurFrameMapInfo->u8FullRangQpMap   = 0;
    pstCurFrameMapInfo->u8QpMode          = 0;
    pstCurFrameMapInfo->u8BaseQp          = 0;
    pstCurFrameMapInfo->u8ForceTypeEnable = 0;
}

static void _VencWrapperSetRoiFrameInfo(ST_DrvVencCtx *pstCtx, ST_HalSeqParam *pstSeqParam, uint32 u32FrameIdx)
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
    {
        return;
    }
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
    _VencWrapperSetRoiFrameInfo(pstCtx, pstSeqParam, u32FrameIdx);
    _VencWrapperSetQpMapFrameInfo(pstCtx, pstSeqParam);
    _VencWrapperSetLambdaFrameInfo(pstCtx, pstSeqParam);
}

static E_CODEC_RET _VencWrapperSetEncPicParam(ST_DrvVencCtx *pstCtx, ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, MI_VENC_IMPL_InOutBuf_t *pstInOutBuf, u8 u8HskMode, u32 u32IsoLevel)
{
    ST_HalResParam *pstResParam = &pstSeqParam->stResParam;
    ST_HalRcParam * pstRcParam  = &pstSeqParam->stRcParam;
    ST_VencBuf *    pstBuf;

    pstBuf            = &pstFrameParam->stInputBuf[0];
    pstBuf->u32Stride = pstInOutBuf->u32InputYUVBuf1Stride;
    if (pstSeqParam->stInputRing.eInputRingBufMode == E_INPUT_RING_BUFFER_UDMA)
    {
        if ((pstBuf->u64PhyAddr && pstBuf->u64PhyAddr != pstInOutBuf->phyInputYUVBuf1) || (pstInOutBuf->phyInputYUVBuf1 & 0xf))
        {
            VenLogE("udma ring mode can't change y payload buff phy %llx to phy %llx. dev %d, ctx %d\n", pstBuf->u64PhyAddr, pstInOutBuf->phyInputYUVBuf1, pstCtx->u8VenDevId, pstCtx->stSeqParam.u8CtxId);
            return E_MHAL_ERR_ILLEGAL_PARAM;
        }
        if (pstBuf->u32Size && pstBuf->u32Size != pstInOutBuf->u32InputYUVBuf1Size)
        {
            VenLogE("udma ring mode can't change y payload buff size %x to %x. dev %d, ctx %d\n", pstBuf->u32Size, pstInOutBuf->u32InputYUVBuf1Size, pstCtx->u8VenDevId, pstCtx->stSeqParam.u8CtxId);
            return E_MHAL_ERR_ILLEGAL_PARAM;
        }
        if (pstSeqParam->eInputCompressMode == E_COMPRESS_MODE_IFC)
        {
            uint32 u32BufSize = _VencWrapperGetIfcSize(pstResParam->u16EncWidth, pstResParam->u16EncHeight, E_VENC_IFC_FILE_Y) / 4;

            if (pstInOutBuf->u32InputYUVBuf1Size < VENC_ALIGN16(u32BufSize))
            {
                VenLogW("%s %d.ctx%d buf size %d<%d\n", VENC_FILE_NAME, 1094, pstCtx->stSeqParam.u8CtxId, pstInOutBuf->u32InputYUVBuf1Size, u32BufSize);
            }
        }
    }
    pstBuf->u64PhyAddr = pstInOutBuf->phyInputYUVBuf1 + pstResParam->u16CropX + pstResParam->u16CropY * pstBuf->u32Stride;
    pstBuf->u32Size    = pstInOutBuf->u32InputYUVBuf1Size;

    pstBuf            = &pstFrameParam->stInputBuf[1];
    pstBuf->u32Stride = pstFrameParam->stInputBuf[0].u32Stride;
    if (pstSeqParam->stInputRing.eInputRingBufMode == E_INPUT_RING_BUFFER_UDMA)
    {
        if ((pstBuf->u64PhyAddr && pstBuf->u64PhyAddr != pstInOutBuf->phyInputYUVBuf2) || (pstInOutBuf->phyInputYUVBuf2 & 0xf))
        {
            VenLogE("udma ring mode can't change c payload buff phy %llx to phy %llx. dev %d, ctx %d\n", pstBuf->u64PhyAddr, pstInOutBuf->phyInputYUVBuf2, pstCtx->u8VenDevId, pstCtx->stSeqParam.u8CtxId);
            return E_MHAL_ERR_ILLEGAL_PARAM;
        }
        if (pstBuf->u32Size && pstBuf->u32Size != pstInOutBuf->u32InputYUVBuf2Size)
        {
            VenLogE("udma ring mode can't change c payload buff size %x to %x. dev %d, ctx %d\n", pstBuf->u32Size, pstInOutBuf->u32InputYUVBuf2Size, pstCtx->u8VenDevId, pstCtx->stSeqParam.u8CtxId);
            return E_MHAL_ERR_ILLEGAL_PARAM;
        }
        if (pstSeqParam->eInputCompressMode == E_COMPRESS_MODE_IFC)
        {
            uint32 u32BufSize = _VencWrapperGetIfcSize(pstResParam->u16EncWidth, pstResParam->u16EncHeight, E_VENC_IFC_FILE_UV) / 4;

            if (pstInOutBuf->u32InputYUVBuf2Size < VENC_ALIGN16(u32BufSize))
            {
                VenLogW("%s %d.ctx%d buf size %d<%d\n", VENC_FILE_NAME, 1125, pstCtx->stSeqParam.u8CtxId, pstInOutBuf->u32InputYUVBuf2Size, u32BufSize);
            }
        }
    }
    pstBuf->u64PhyAddr = pstInOutBuf->phyInputYUVBuf2 + pstResParam->u16CropX + pstResParam->u16CropY * pstBuf->u32Stride / 2;
    pstBuf->u32Size    = pstInOutBuf->u32InputYUVBuf2Size;

    if (pstSeqParam->eInputCompressMode == E_COMPRESS_MODE_IFC)
    {
        int i;

        for (i = 0; i < 2; i++)
        {
            pstBuf = &pstFrameParam->stInputCompressHeaderBuf[i];
            if (pstSeqParam->stInputRing.eInputRingBufMode == E_INPUT_RING_BUFFER_UDMA)
            {
                uint32 u32BufSize = _VencWrapperGetIfcSize(pstResParam->u16EncWidth, pstResParam->u16EncHeight, i + E_VENC_IFC_FILE_Y_HEADER) / 2;

                if ((pstBuf->u64PhyAddr && pstBuf->u64PhyAddr != pstInOutBuf->stInputCompressHeaderBuf[i].u64phyAddress) || (pstInOutBuf->stInputCompressHeaderBuf[i].u64phyAddress & 0xf))
                {
                    VenLogE("udma ring mode can't change %s header buff phy %llx to phy %llx. dev %d, ctx %d\n", i == 0 ? "y" : "c", pstBuf->u64PhyAddr, pstInOutBuf->stInputCompressHeaderBuf[i].u64phyAddress, pstCtx->u8VenDevId, pstCtx->stSeqParam.u8CtxId);
                    return E_MHAL_ERR_ILLEGAL_PARAM;
                }
                if (pstBuf->u32Size && pstBuf->u32Size != pstInOutBuf->stInputCompressHeaderBuf[i].u32Size)
                {
                    VenLogE("udma ring mode can't change %s header buff size %x to %x. dev %d, ctx %d\n", i == 0 ? "y" : "c", pstBuf->u32Size, pstInOutBuf->stInputCompressHeaderBuf[i].u32Size, pstCtx->u8VenDevId, pstCtx->stSeqParam.u8CtxId);
                    return E_MHAL_ERR_ILLEGAL_PARAM;
                }
                if (pstInOutBuf->stInputCompressHeaderBuf[i].u32Size < VENC_ALIGN16(u32BufSize))
                {
                    VenLogW("%s %d.ctx%d buf size %d<%d\n", VENC_FILE_NAME, 1162, pstCtx->stSeqParam.u8CtxId, pstInOutBuf->stInputCompressHeaderBuf[i].u32Size, u32BufSize);
                }
            }
            pstBuf->u64PhyAddr = pstInOutBuf->stInputCompressHeaderBuf[i].u64phyAddress;
            pstBuf->pVirtAddr  = pstInOutBuf->stInputCompressHeaderBuf[i].pVirtualAddress;
            pstBuf->u32Size    = pstInOutBuf->stInputCompressHeaderBuf[i].u32Size;
        }
    }

    pstFrameParam->u16InputRingIdx             = pstInOutBuf->u16FrameIdx;
    pstFrameParam->u32IsoLevel                 = u32IsoLevel;
    pstFrameParam->stCurFrameRcInfo.s8QpOffset = HalVcodecMathUintMax(pstFrameParam->u8NextFrameQpOffset, pstInOutBuf->s8QpOffset);

    if (pstInOutBuf->phyOutputBuf)
    {
        pstFrameParam->u8OutputEs = 1;
        if (pstCtx->eVencEngType != E_VCODEC_TYPE_ENC_AV1)
        {
            pstFrameParam->stOutputBuf.u64PhyAddr = pstInOutBuf->phyOutputBuf;
            pstFrameParam->stOutputBuf.pVirtAddr  = pstInOutBuf->pVirtOutputBuf;
            pstFrameParam->stOutputBuf.u32Size    = pstInOutBuf->u32OutputBufSize;
            pstFrameParam->u16ReserveHeaderLen    = 0;
            pstFrameParam->u8FirstAddBuf          = 0;
        }
    }
    else
    {
        pstFrameParam->u8OutputEs = 0;
        CamOsMemset(&pstFrameParam->stOutputBuf, 0, sizeof(pstFrameParam->stOutputBuf));
        pstFrameParam->u16ReserveHeaderLen = 0;
        pstFrameParam->u8FirstAddBuf       = 0;
    }

    if (pstInOutBuf->stOutputYuvBuf[0].u64phyAddress && pstInOutBuf->stOutputYuvBuf[1].u64phyAddress)
    {
        pstFrameParam->u8OutputYuv                  = 1;
        pstSeqParam->stScdnInfo.u64OutputBuffBaseY   = pstInOutBuf->stOutputYuvBuf[0].u64phyAddress;
        pstSeqParam->stScdnInfo.u64OutputBuffBaseC   = pstInOutBuf->stOutputYuvBuf[1].u64phyAddress;
        pstSeqParam->stScdnInfo.u16OutputBuffStrideY = pstInOutBuf->stOutputYuvBuf[0].u32Srtide;
        pstSeqParam->stScdnInfo.u16OutputBuffStrideC = pstInOutBuf->stOutputYuvBuf[1].u32Srtide;
    }
    else
    {
        pstFrameParam->u8OutputYuv = 0;
        CamOsMemset(&pstSeqParam->stScdnInfo, 0, sizeof(pstSeqParam->stScdnInfo));
    }
    pstFrameParam->u16OutputWidth  = pstInOutBuf->stOutputYuvResolution.u32Width;
    pstFrameParam->u16OutputHeight = pstInOutBuf->stOutputYuvResolution.u32Height;

    if (pstInOutBuf->stImiBuffer.u32Size < VENC_IMI_SIZE || (pstInOutBuf->stImiBuffer.u64phyAddress & 0xf))
    {
        VenLogE("%s %d. id %d dy imi info phy:0x%llx size:0x%x vs 0x%x\n", VENC_FILE_NAME, 1240, pstCtx->stSeqParam.u8CtxId, pstInOutBuf->stImiBuffer.u64phyAddress, pstInOutBuf->stImiBuffer.u32Size, VENC_IMI_SIZE);
        return E_CODEC_RET_FAIL;
    }
    pstFrameParam->stImiBuf.u64PhyAddr      = pstInOutBuf->stImiBuffer.u64phyAddress;
    pstFrameParam->stImiBuf.u32Size         = pstInOutBuf->stImiBuffer.u32Size;
    pstFrameParam->stEntoryImiBuf.u64PhyAddr = pstFrameParam->stImiBuf.u64PhyAddr;
    pstFrameParam->stEntoryImiBuf.u32Size   = VENC_IMI_ENTROPY_SIZE;
    pstFrameParam->stBsImiBuf.u64PhyAddr    = pstFrameParam->stImiBuf.u64PhyAddr + VENC_IMI_BS_OFFSET;
    pstFrameParam->stBsImiBuf.u32Size       = VENC_IMI_BS_SIZE;
    pstFrameParam->stLf0ImiBuf.u64PhyAddr   = pstFrameParam->stImiBuf.u64PhyAddr + VENC_IMI_LF0_OFFSET;
    pstFrameParam->stLf0ImiBuf.u32Size      = VENC_IMI_LF0_SIZE;
    pstFrameParam->stLf1ImiBuf.u64PhyAddr   = pstFrameParam->stImiBuf.u64PhyAddr + VENC_IMI_LF1_OFFSET;
    pstFrameParam->stLf1ImiBuf.u32Size      = VENC_IMI_LF1_SIZE;
    pstFrameParam->stLf2ImiBuf.u64PhyAddr   = pstFrameParam->stImiBuf.u64PhyAddr + VENC_IMI_LF2_OFFSET;
    pstFrameParam->stLf2ImiBuf.u32Size      = VENC_IMI_LF2_SIZE;
    pstFrameParam->stLf3ImiBuf.u64PhyAddr   = pstFrameParam->stImiBuf.u64PhyAddr + VENC_IMI_LF3_OFFSET;
    pstFrameParam->stLf3ImiBuf.u32Size      = VENC_IMI_LF3_SIZE;
    pstFrameParam->stLf4ImiBuf.u64PhyAddr   = pstFrameParam->stImiBuf.u64PhyAddr + VENC_IMI_LF4_OFFSET;
    pstFrameParam->stLf4ImiBuf.u32Size      = VENC_IMI_LF4_SIZE;
    pstFrameParam->stLf5ImiBuf.u64PhyAddr   = pstFrameParam->stImiBuf.u64PhyAddr + VENC_IMI_LF5_OFFSET;
    pstFrameParam->stLf5ImiBuf.u32Size      = VENC_IMI_LF5_SIZE;

    if (pstRcParam->eRcMode == E_HAL_RC_MODE_UBR)
    {
        pstFrameParam->stCurFrameRcInfo.u32TargetBit = pstInOutBuf->stUserRcFrame.u32PicTargetBits;
        pstFrameParam->stCurFrameRcInfo.u8SliceQp    = pstInOutBuf->stUserRcFrame.u8FrameQP;
    }
    if (pstCtx->stFrameParam.stCurFrameDoneInfo.eFrameDoneStatus != E_FRAME_DONE_SUCCESS && !pstInOutBuf->bRequestI)
    {
        VenLogW("%s %d. force I\n", VENC_FILE_NAME, 1284);
        pstFrameParam->u8ForceIFlag = 1;
    }
    pstFrameParam->u8ForceIFlag |= pstInOutBuf->bRequestI;
    if (pstFrameParam->u8ForceSkip != pstInOutBuf->bForceSkip)
    {
        pstCtx->stSeqParam.stPartialUpdate.eBitFlag |= E_HAL_PART_UPDATE_CUSTOMER_MAP;
    }
    pstFrameParam->u8ForceSkip = pstInOutBuf->bForceSkip;

    if (pstSeqParam->stCustomMapCfg.u32RoiEnable)
    {
        _VencWrapperCheckBackGroundSkip(&pstSeqParam->stCustomMapCfg, &pstCtx->stFrameParam.stCurFrameMapInfo, pstCtx->stFrameParam.u32FrameCnt);
    }
    if (pstSeqParam->stCustomMapCfg.u8MapCfgChanged || pstSeqParam->stCustomMapCfg.u32QpMapBufReset)
    {
        _VencWrapperSetCustomerMap(pstCtx, &pstCtx->stSeqParam, pstCtx->stFrameParam.u32FrameCnt);
        pstSeqParam->stCustomMapCfg.u8MapCfgChanged  = 0;
        pstSeqParam->stCustomMapCfg.u32QpMapBufReset = 0;
        pstCtx->stSeqParam.stPartialUpdate.eBitFlag |= E_HAL_PART_UPDATE_CUSTOMER_MAP;
    }

    if (pstSeqParam->stInputRing.eInputRingBufMode == E_INPUT_RING_BUFFER_UDMA && u8HskMode)
    {
        uint32         u32SafetySizeRes, u32SafetySizeBuf;
        ST_DrvVencDev *pstDrvVencDev = (ST_DrvVencDev *)pstCtx->pDrvVencDev;

        u32SafetySizeRes = _VencWrapperGetIfcSize(1920, 64, E_VENC_IFC_FILE_Y);
        u32SafetySizeBuf = pstInOutBuf->u32InputYUVBuf1Size / 10;

        pstDrvVencDev->pstVencIos->u16YPayloadSafetySize = (VENC_MIN(u32SafetySizeRes, u32SafetySizeBuf) + 255) >> 8;
        if (pstSeqParam->eInputCompressMode == E_COMPRESS_MODE_IFC)
        {
            u32SafetySizeRes = _VencWrapperGetIfcSize(1920, 64, E_VENC_IFC_FILE_Y_HEADER);
            u32SafetySizeBuf = pstInOutBuf->stInputCompressHeaderBuf[0].u32Size / 10;

            pstDrvVencDev->pstVencIos->u16YHeaderSafetySize = (VENC_MIN(u32SafetySizeRes, u32SafetySizeBuf) + 255) >> 8;

            u32SafetySizeRes = _VencWrapperGetIfcSize(1920, 64, E_VENC_IFC_FILE_UV_HEADER);
            u32SafetySizeBuf = pstInOutBuf->stInputCompressHeaderBuf[1].u32Size / 10;

            pstDrvVencDev->pstVencIos->u16CHeaderSafetySize = (VENC_MIN(u32SafetySizeRes, u32SafetySizeBuf) + 255) >> 8;
        }
        else
        {
            pstDrvVencDev->pstVencIos->u16YHeaderSafetySize = 0;
            pstDrvVencDev->pstVencIos->u16CHeaderSafetySize = 0;
        }
    }
    pstCtx->stFrameParam.stCurFrameMapInfo.u32CusMapAddrStayeFraNum++;
    pstCtx->stFrameParam.stCurFrameMapInfo.u32LambdaMapAddrStayeFraNum++;
    return E_CODEC_RET_SUCCESS;
}

static void _VencWrapperForgetInputBuf(ST_HalFrameParam *pstFrameParam)
{
    CamOsMemset(pstFrameParam->stInputBuf, 0, sizeof(pstFrameParam->stInputBuf));
    CamOsMemset(pstFrameParam->stInputCompressHeaderBuf, 0, sizeof(pstFrameParam->stInputCompressHeaderBuf));
}

static void _VencWrapperSetModuleParam(ST_DrvVencUserCfg *pstUserCfg)
{
    pstUserCfg->u8AvcNoReorder = g_u32CustAvcSps;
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
        VenLogE("[%s %d] dev is 0\n", VENC_FILE_NAME, 1394);
        return E_CODEC_RET_FAIL;
    }
    eRet = DrvVencDevResourceFreeIrq(&pstDrvVencDev->stDrvVencEnv, pstDrvVencDev);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogE("[%s %d] dev[%d] fail\n", VENC_FILE_NAME, 1400, u32DevId);
        return E_CODEC_RET_FAIL;
    }
    DrvVencDevResourceDeInit(&pstDrvVencDev->stDrvVencEnv);
    DrvVenc50ReleaseDev(u32DevId);
    DrvVenc50MmaAttrParametersDeinit();
    VenLogOut("%s:%d venc driver is removed.\n", VENC_FILE_NAME, 1408);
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
        VenLogE("[%s %d] dev allocat fail\n", VENC_FILE_NAME, 1434);
        goto PROBE_FAIL;
    }
    eRet = DrvVencDevResourceInit(pstPlatformDevice, &pstDrvVencDev->stDrvVencEnv, u32DevId);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogE("[%s %d] dev[%d] fail\n", VENC_FILE_NAME, 1440, u32DevId);
        goto RELEASE_RESOURCE;
    }
    eRet = DrvVencDevResourceRequestIrq(&pstDrvVencDev->stDrvVencEnv, _VencWrapperIsrProcess, pstDrvVencDev);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogE("[%s %d] dev[%d] fail\n", VENC_FILE_NAME, 1446, u32DevId);
        goto RELEASE_RESOURCE;
    }
    g_s32VenMemProbeAllcCnt = g_s32VenMemAllcReleaseCnt;
    DrvVencRamlogInit();
    DrvVenc50MmaAttrParametersInit();
    VenLogOut("%s:%d venc prob sucess.\n", VENC_FILE_NAME, 1459);
    return E_CODEC_RET_SUCCESS;

RELEASE_RESOURCE:
    DrvVencDevResourceDeInit(&pstDrvVencDev->stDrvVencEnv);
    DrvVenc50ReleaseDev(u32DevId);
PROBE_FAIL:
    VenLogE("venc driver probe failed\n");
    return E_CODEC_RET_FAIL;
}

MS_S32 MI_VENC_wrapper_StreamOn(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_InternalBuf_t *pstParam)
{
    ST_DrvVencCtx * pstCtx      = (ST_DrvVencCtx *)pstInstHandle;
    ST_HalSeqParam *pstSeqParam = &pstCtx->stSeqParam;
    E_CODEC_RET     eRet;

    if (pstCtx->eInstStatus != E_DRV_INST_STATUS_CREATE)
    {
        VenLogE("%s %d. ctx %u stream on again, status 0x%x\n", VENC_FILE_NAME, 1476, pstSeqParam->u8CtxId, pstCtx->eInstStatus);
        return E_MHAL_ERR_BUSY;
    }
    eRet = DrvVencCtxStreamOn(pstCtx);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogE("%s %d. ctx %u stream on fail. codc 0x%x\n", VENC_FILE_NAME, 1483, pstSeqParam->u8CtxId, pstCtx->eVencEngType);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    return 0;
}

MS_S32 MI_VENC_wrapper_StreamOff(MHAL_VENC_INST_HANDLE pstInstHandle)
{
    ST_DrvVencCtx *pstCtx        = (ST_DrvVencCtx *)pstInstHandle;
    ST_DrvVencDev *pstDrvVencDev = (ST_DrvVencDev *)pstCtx->pDrvVencDev;
    E_CODEC_RET    eRet;

    if (pstCtx->eInstStatus == E_DRV_INST_STATUS_BUSY && !pstDrvVencDev->u8PreReset)
    {
        VenLogE("%s %d. stream off with inst busy\n", VENC_FILE_NAME, 1497);
        return E_MHAL_ERR_BUSY;
    }
    eRet = DrvVencCtxStreamOff(pstCtx);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogE("%s %d. stream off fail. codc 0x%x\n", VENC_FILE_NAME, 1502, pstCtx->eVencEngType);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    DrvVencDevStreamOff((ST_DrvVencDev *)pstCtx->pDrvVencDev);
    _VencWrapperForgetInputBuf(&pstCtx->stFrameParam);
    CamOsMemset(&pstCtx->stRecStat[0], 0, sizeof(VcodecCtxRecStatic_t));
    CamOsMemset(&pstCtx->stRecStat[1], 0, sizeof(VcodecCtxRecStatic_t));
    CamOsMemset(&pstCtx->stRecStat[2], 0, sizeof(VcodecCtxRecStatic_t));
    return 0;
}

MS_S32 MI_VENC_Wrapper_SetResolution(MHAL_VENC_INST_HANDLE pstInstHandle, MI_U32 u32Width, MI_U32 u32Height, MI_SYS_PixelFormat_e eInputFormat)
{
    ST_DrvVencCtx * pstCtx      = (ST_DrvVencCtx *)pstInstHandle;
    ST_HalResParam *pstResParam = &pstCtx->stSeqParam.stResParam;
    uint8           u8MinEncBlockSize;
    ST_DrvVencDev * pstDrvVencDev = (ST_DrvVencDev *)pstCtx->pDrvVencDev;
    uint8           u8CodecIdx    = pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_AV1 ? 1 : 0;

    if (u32Width > pstDrvVencDev->u16MaxWidth[u8CodecIdx] || (uint64)u32Width * u32Height > pstDrvVencDev->u16MaxWidth[u8CodecIdx] * pstDrvVencDev->u16MaxHeight[u8CodecIdx]
        || u32Width < VENC_MIN_WIDTH || u32Height < VENC_MIN_HEIGHT)
    {
        VenLogE("[%s %d] width(%u) height(%u) out of range. codec is %d\n", VENC_FILE_NAME, 1535, u32Width, u32Height, pstCtx->eVencEngType);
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

MS_S32 MI_VENC_Wrapper_SetCompRatio(MHAL_VENC_INST_HANDLE pstInstHandle, MS_U32 u32YRatio, MS_U32 u32UvRatio)
{
    ST_DrvVencCtx * pstCtx      = (ST_DrvVencCtx *)pstInstHandle;
    ST_HalSeqParam *pstSeqParam = &pstCtx->stSeqParam;

    if (u32YRatio >= VENC_REC_Y_RATIO_MIN && u32YRatio <= VENC_REC_Y_RATIO_MAX)
    {
        pstSeqParam->u8RecYRatio = u32YRatio;
    }
    else
    {
        VenLogW("Y buffer ratio %u set by modparam out of the range [%u, %u], use defalut ratio.\n", u32YRatio, VENC_REC_Y_RATIO_MIN, VENC_REC_Y_RATIO_MAX);
        pstSeqParam->u8RecYRatio = VENC_REC_Y_RATIO_DEFAULT;
    }
    if (u32UvRatio >= VENC_REC_UV_RATIO_MIN && u32UvRatio <= VENC_REC_UV_RATIO_MAX)
    {
        pstSeqParam->u8RecUvRatio = u32UvRatio;
    }
    else
    {
        VenLogW("UV buffer ratio %u set by modparam out of the range [%u, %u], use defalut ratio.\n", u32UvRatio, VENC_REC_UV_RATIO_MIN, VENC_REC_UV_RATIO_MAX);
        pstSeqParam->u8RecUvRatio = VENC_REC_UV_RATIO_DEFAULT;
    }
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
    ST_DrvVencCtx * pstCtx      = (ST_DrvVencCtx *)pstInstHandle;
    ST_HalSeqParam *pstSeqParam = &pstCtx->stSeqParam;
    ST_HalDpbRps *  pstDpbRps   = &pstSeqParam->stDpbRps;
    ST_HalMfeVui *  pstMfeVui   = NULL;
    E_HAL_GOP_LAYER eRefLayerMode;
    uint8           u8LtrEnable;

    if (pVEncRef->u32Enhance == 0)
    {
        eRefLayerMode = E_HAL_GOP_LAYER_NORMAL;
        u8LtrEnable   = 0;
    }
    else
    {
        if (pstSeqParam->stIntraRefresh.u8IntraRefreshSeqEn)
        {
            CamOsMemset(&pstSeqParam->stIntraRefresh, 0, sizeof(pstSeqParam->stIntraRefresh));
            VenLogW("[%s %d]set IntraRefresh off\n", VENC_FILE_NAME, 1639);
        }
        if (pVEncRef->bEnablePred == TRUE && pVEncRef->u32Enhance == 1)
        {
            eRefLayerMode = E_HAL_GOP_LAYER_TWO;
            u8LtrEnable   = 0;
        }
        else if (pVEncRef->bEnablePred == TRUE && pVEncRef->u32Enhance == 3 && pVEncRef->u32Base == 1)
        {
            eRefLayerMode = E_HAL_GOP_LAYER_THREE;
            u8LtrEnable   = 0;
        }
        else
        {
            eRefLayerMode = E_HAL_GOP_LAYER_NORMAL;
            u8LtrEnable   = 1;
        }
    }

    if (pstSeqParam->eRefLayerMode != eRefLayerMode && !u8LtrEnable)
    {
        CamOsMemset(pstDpbRps, 0, sizeof(ST_HalDpbRps));
    }
    else if (pstSeqParam->u8LongTermFlag != u8LtrEnable || pstDpbRps->stLongTerm.u16LongTermPeriod != pVEncRef->u32Enhance + 1 || pstDpbRps->stLongTerm.u8LongTermRefUpdate != pVEncRef->bEnablePred)
    {
        pstDpbRps->stLongTerm.u16LongTermPeriod   = 0;
        pstDpbRps->stLongTerm.u8LongTermRefUpdate = 0;
    }
    else
    {
        return 0;
    }

    pstSeqParam->eRefLayerMode  = eRefLayerMode;
    pstSeqParam->u8LongTermFlag = u8LtrEnable;
    if (pstSeqParam->u8AvcNoReorder == 2)
    {
        pstMfeVui                                                = &pstSeqParam->stMfeVui;
        pstMfeVui->stBitstreamRestriction.u8MaxDecFrameBuffering = 1;
        pstCtx->stFrameParam.u8EncHeaderFlag                     = 1;
    }
    if (eRefLayerMode == E_HAL_GOP_LAYER_NORMAL)
    {
        if (u8LtrEnable)
        {
            pstDpbRps->stLongTerm.u16LongTermPeriod   = pVEncRef->u32Enhance + 1;
            pstDpbRps->stLongTerm.u8LongTermRefUpdate = pVEncRef->bEnablePred ? 1 : 0;
        }
        pstDpbRps->stShortTermGopRefSet.s8GopSize                  = 1;
        pstDpbRps->stShortTermGopRefSet.stGopRefEntry[0].s8PocInGop  = 1;
        pstDpbRps->stShortTermGopRefSet.stGopRefEntry[0].s8RefPoc[0] = 0;
        pstDpbRps->stShortTermGopRefSet.stGopRefEntry[0].s8RefPoc[1] = 0;
        if (u8LtrEnable && pstSeqParam->u8AvcNoReorder == 2)
        {
            pstMfeVui->stBitstreamRestriction.u8MaxDecFrameBuffering = 2;
            pstCtx->stFrameParam.u8EncHeaderFlag                     = 1;
        }
    }
    else if (eRefLayerMode == E_HAL_GOP_LAYER_TWO)
    {
        pstDpbRps->stShortTermGopRefSet.s8GopSize                  = 2;
        pstDpbRps->stShortTermGopRefSet.stGopRefEntry[0].s8PocInGop  = 1;
        pstDpbRps->stShortTermGopRefSet.stGopRefEntry[0].s8RefPoc[0] = 0;
        pstDpbRps->stShortTermGopRefSet.stGopRefEntry[0].s8RefPoc[1] = 0;
        pstDpbRps->stShortTermGopRefSet.stGopRefEntry[1].s8PocInGop  = 2;
        pstDpbRps->stShortTermGopRefSet.stGopRefEntry[1].s8RefPoc[0] = 0;
        pstDpbRps->stShortTermGopRefSet.stGopRefEntry[1].s8RefPoc[1] = 0;
    }
    else
    {
        pstDpbRps->stShortTermGopRefSet.s8GopSize                  = 4;
        pstDpbRps->stShortTermGopRefSet.stGopRefEntry[0].s8PocInGop  = 1;
        pstDpbRps->stShortTermGopRefSet.stGopRefEntry[0].s8RefPoc[0] = 0;
        pstDpbRps->stShortTermGopRefSet.stGopRefEntry[0].s8RefPoc[1] = 0;
        pstDpbRps->stShortTermGopRefSet.stGopRefEntry[1].s8PocInGop  = 2;
        pstDpbRps->stShortTermGopRefSet.stGopRefEntry[1].s8RefPoc[0] = 0;
        pstDpbRps->stShortTermGopRefSet.stGopRefEntry[1].s8RefPoc[1] = 0;
        pstDpbRps->stShortTermGopRefSet.stGopRefEntry[2].s8PocInGop  = 3;
        pstDpbRps->stShortTermGopRefSet.stGopRefEntry[2].s8RefPoc[0] = 2;
        pstDpbRps->stShortTermGopRefSet.stGopRefEntry[2].s8RefPoc[1] = 2;
        pstDpbRps->stShortTermGopRefSet.stGopRefEntry[3].s8PocInGop  = 4;
        pstDpbRps->stShortTermGopRefSet.stGopRefEntry[3].s8RefPoc[0] = 0;
        pstDpbRps->stShortTermGopRefSet.stGopRefEntry[3].s8RefPoc[1] = 0;
        if (pstSeqParam->u8AvcNoReorder == 2)
        {
            pstMfeVui->stBitstreamRestriction.u8MaxDecFrameBuffering = 2;
            pstCtx->stFrameParam.u8EncHeaderFlag                     = 1;
        }
    }
    pstSeqParam->u8RcChanged = 1;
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
    {
        s32RoiBlockAlignment = 4;
    }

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

MS_S32 MI_VENC_Wrapper_SetFrameConfig(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_FrameCfg_t *pstVEncFrameCfg)
{
    ST_DrvVencCtx *    pstCtx         = (ST_DrvVencCtx *)pstInstHandle;
    ST_HalSeqParam *   pstSeqParam    = &pstCtx->stSeqParam;
    ST_HalFrmThrParam *pstFrmThrParam = &pstSeqParam->stFrmThrParam;
    ST_VencBuf *       pstBuf         = &pstSeqParam->stReEncodeMixBuf;
    E_CODEC_RET        eRet;
    uint64             u64PhyAddr;
    void *             pVirAddr;
    int                i;

    pstFrmThrParam->u32IFrmSizeThr = pstVEncFrameCfg->u32IFrmSizeThr;
    pstFrmThrParam->u32PFrmSizeThr = pstVEncFrameCfg->u32PFrmSizeThr;
    pstSeqParam->stPartialUpdate.eBitFlag |= E_HAL_PART_UPDATE_SEQ;
    if (pstFrmThrParam->u32IFrmSizeThr || pstFrmThrParam->u32PFrmSizeThr)
    {
        char u8BufName[32] = {0};

        if (pstBuf->u32Size)
        {
            return 0;
        }
        pstBuf->u32Size = VENC_REENC_NUM * (VENC_REENC_REG_SIZE + VENC_REENC_DUMP_SIZE + VENC_REENC_RISCV_SIZE);
        CamOsSnprintf(u8BufName, sizeof(u8BufName), "%s_%d_%d", "ven_id6", pstCtx->u8VenDevId, pstSeqParam->u8CtxId);
        eRet = DrvVenc50AllocateBuf(pstCtx->pDrvVencDev, pstCtx->u8CtxId, pstBuf, NULL, u8BufName, 1);
        if (eRet != E_CODEC_RET_SUCCESS)
        {
            pstFrmThrParam->u32IFrmSizeThr = 0;
            pstFrmThrParam->u32PFrmSizeThr = 0;
            VenLogE("%s %d. alloc re-encode reg buffer fail, size %x, name %s\n", VENC_FILE_NAME, 1998, pstBuf->u32Size, u8BufName);
            CamOsMemset(pstBuf, 0, sizeof(ST_VencBuf));
            return E_MHAL_ERR_NOMEM;
        }
        u64PhyAddr = pstBuf->u64PhyAddr;
        pVirAddr   = pstBuf->pVirtAddr;
        for (i = 0; i < VENC_REENC_NUM; i++)
        {
            pstSeqParam->stReEncodeRegMapBuf[i].u32Size    = VENC_REENC_REG_SIZE;
            pstSeqParam->stReEncodeRegMapBuf[i].u64PhyAddr = u64PhyAddr + i * VENC_REENC_REG_SIZE;
            pstSeqParam->stReEncodeRegMapBuf[i].pVirtAddr  = pVirAddr + i * VENC_REENC_REG_SIZE;

            pstSeqParam->stReEncodeDumpBuf[i].u32Size    = VENC_REENC_DUMP_SIZE;
            pstSeqParam->stReEncodeDumpBuf[i].u64PhyAddr = u64PhyAddr + VENC_REENC_NUM * VENC_REENC_REG_SIZE + i * VENC_REENC_DUMP_SIZE;
            pstSeqParam->stReEncodeDumpBuf[i].pVirtAddr  = pVirAddr + VENC_REENC_NUM * VENC_REENC_REG_SIZE + i * VENC_REENC_DUMP_SIZE;

            pstSeqParam->stReEncodeRiscvFrameBuf[i].u32Size    = VENC_REENC_RISCV_SIZE;
            pstSeqParam->stReEncodeRiscvFrameBuf[i].u64PhyAddr = u64PhyAddr + VENC_REENC_NUM * (VENC_REENC_REG_SIZE + VENC_REENC_DUMP_SIZE) + i * VENC_REENC_RISCV_SIZE;
            pstSeqParam->stReEncodeRiscvFrameBuf[i].pVirtAddr  = pVirAddr + VENC_REENC_NUM * (VENC_REENC_REG_SIZE + VENC_REENC_DUMP_SIZE) + i * VENC_REENC_RISCV_SIZE;
        }
    }
    return 0;
}

MI_S32 MI_VENC_Wrapper_SetUserData(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_UserData_t *pstVencUserData)
{
    ST_DrvVencCtx *pstCtx = (ST_DrvVencCtx *)pstInstHandle;

    return _VencWrapperUserData(pstCtx, pstCtx->eVencEngType, pstVencUserData);
}

MI_S32 MI_VENC_Wrapper_SetBindNextInst(MHAL_VENC_INST_HANDLE pstInstHandle, MS_BOOL bBind, MHAL_VENC_INST_HANDLE phNextInst)
{
    ST_DrvVencCtx * pstCtx          = (ST_DrvVencCtx *)pstInstHandle;
    ST_DrvVencCtx * pstNextCtx      = (ST_DrvVencCtx *)phNextInst;
    ST_HalSeqParam *pstSeqParam     = &pstCtx->stSeqParam;
    ST_HalSeqParam *pstNextSeqParam = &pstNextCtx->stSeqParam;
    ST_HalResParam *pstResParam     = &pstSeqParam->stResParam;
    ST_DrvVencDev * pstVencDev      = (ST_DrvVencDev *)pstCtx->pDrvVencDev;

    if (pstNextCtx == NULL)
    {
        VenLogE("NULL channel. id=%d\n", pstSeqParam->u8CtxId);
        return E_MHAL_ERR_NOT_SUPPORT;
    }
    if (bBind)
    {
        pstCtx->pstNextCtx           = pstNextCtx;
        pstNextCtx->pstPrevCtx       = pstCtx;
        pstSeqParam->u8NextCtxId     = pstNextCtx->u8CtxId;
        pstNextSeqParam->u8PrevCtxId = pstSeqParam->u8CtxId;
        pstVencDev->enNeedCmdq |= E_VENC_CMDQ_SCDN;
        if (pstResParam->u16EncWidth != pstResParam->u16SourceWidth || pstResParam->u16EncHeight != pstResParam->u16SourceHeight)
        {
            VenLogW("close crop in sub ring.ctx %d next bind %d\n", pstSeqParam->u8CtxId, pstNextCtx->u8CtxId);
            _VencWrapperSetCropInfo(pstResParam, 0, 0, pstResParam->u16SourceWidth, pstResParam->u16SourceHeight);
        }
    }
    else
    {
        pstCtx->pstNextCtx           = NULL;
        pstNextCtx->pstPrevCtx       = NULL;
        pstSeqParam->u8NextCtxId     = 0xff;
        pstNextSeqParam->u8PrevCtxId = 0xff;
        pstVencDev->enNeedCmdq &= ~E_VENC_CMDQ_SCDN;
    }
    return 0;
}

MS_S32 MI_VENC_Wrapper_SetProfile(MHAL_VENC_INST_HANDLE pstInstHandle, MS_U32 u32Profile)
{
    E_AVC_PROFILE         eProfile;
    ST_DrvVencCtx *       pstCtx            = (ST_DrvVencCtx *)pstInstHandle;
    ST_HalSeqParam *      pstSeqParam       = &pstCtx->stSeqParam;
    ST_HalFrameParam *    pstFrameParam     = &pstCtx->stFrameParam;
    ST_HalProfileFeature *pstProfileFeature = &pstSeqParam->stProfileFeature;

    switch (u32Profile)
    {
        case 0:
            eProfile = E_AVC_PROFILE_BP;
            break;
        case 1:
            eProfile = E_AVC_PROFILE_MP;
            break;
        case 2:
            eProfile = E_AVC_PROFILE_HP;
            break;
        default:
            VenLogW("%s %d.set avc profile %d error, use hp\n", VENC_FILE_NAME, 2100, u32Profile);
            eProfile = E_AVC_PROFILE_HP;
            break;
    }
    if (pstProfileFeature->eProfile != eProfile)
    {
        pstProfileFeature->eProfile = eProfile;
        if (eProfile == E_AVC_PROFILE_BP)
        {
            pstProfileFeature->u8EntropyMode      = 0;
            pstProfileFeature->u8Transform8x8Flag = 0;
        }
        else if (eProfile == E_AVC_PROFILE_MP)
        {
            pstProfileFeature->u8EntropyMode      = 1;
            pstProfileFeature->u8Transform8x8Flag = 0;
        }
        else if (eProfile == E_AVC_PROFILE_HP)
        {
            pstProfileFeature->u8EntropyMode      = 1;
            pstProfileFeature->u8Transform8x8Flag = 1;
        }
        pstFrameParam->u8ForceIFlag    = 1;
        pstFrameParam->u8EncHeaderFlag = 1;
        pstSeqParam->stPartialUpdate.eBitFlag |= E_HAL_PART_UPDATE_SEQ;
    }
    return 0;
}

MS_S32 MI_VENC_Wrapper_SetDevClk(MS_U32 u32DevId, MS_U32 u32ClkRate, MS_U32 u32ClkIdx)
{
    ST_DrvVencDev *pstDrvVencDev = DrvVenc50GetDev(u32DevId);
    ST_DrvVencEnv *pstDrvVencEnv = &pstDrvVencDev->stDrvVencEnv;

    if (pstDrvVencDev == NULL || u32ClkRate == 0)
    {
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    if (u32ClkIdx == 0)
    {
        if (DrvVencDevResourceClkSet(pstDrvVencEnv, u32ClkIdx, u32ClkRate) != 0)
        {
            VenLogE("dev[%d] error: set ven clk %d type %d failed\n", u32DevId, u32ClkRate, u32ClkIdx);
            return -1;
        }
    }
    return 0;
}

MS_S32 MI_VENC_Wrapper_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *ppstDevHandle)
{
    ST_DrvVencDev *pstDrvVencDev = DrvVenc50GetDev(u32DevId);
    u32            i;

    if (pstDrvVencDev == NULL)
    {
        VenLogE("[%s %d] dev is 0]\n", VENC_FILE_NAME, 2258);
        return E_MHAL_ERR_INVALID_CHNID;
    }
    if (pstDrvVencDev->u8DevInited)
    {
        pstDrvVencDev->u8UserCnt++;
        *ppstDevHandle = pstDrvVencDev;
        return 0;
    }
    pstDrvVencDev->u16RegisterNum   = VENC_REGISTER_NUM;
    pstDrvVencDev->u8RiscvLogEnable = g_u16OnlyRingChnSetBlockScl ? 1 : 0;
    for (i = 0; i < pstDrvVencDev->stDrvVencEnv.u8MaxClockNum; i++)
    {
        if (DrvVencDevResourceClkSet(&pstDrvVencDev->stDrvVencEnv, i, pstDrvVencDev->stDrvVencEnv.u32CurClockRate[i]) != 0)
        {
            VenLogE("[%s %d] dev[%d] fail\n", VENC_FILE_NAME, 2287, u32DevId);
            return -1;
        }
    }
    if (DrvVencDevResourceClkOn(&pstDrvVencDev->stDrvVencEnv, 1) != 0)
    {
        VenLogE("[%s %d] dev[%d] fail\n", VENC_FILE_NAME, 2294, u32DevId);
        return -1;
    }
    if (_VencWrapperCreateCmdq(pstDrvVencDev) == -1)
    {
        VenLogE("[%s %d] dev[%d] create cmdq\n", VENC_FILE_NAME, 2305, u32DevId);
        goto CLK_OFF;
    }
    if (DrvVencDevInit(pstDrvVencDev, u32DevId) != E_CODEC_RET_SUCCESS)
    {
        VenLogE("[%s %d] dev[%d] init fail\n", VENC_FILE_NAME, 2310, u32DevId);
        goto DESTROY_CMDQ;
    }
    if (DrvVencDev50Init(pstDrvVencDev) != E_CODEC_RET_SUCCESS)
    {
        VenLogE("[%s %d] dev[%d] firmware init fail\n", VENC_FILE_NAME, 2312, u32DevId);
        DrvVencDev50Release(pstDrvVencDev);
        goto DESTROY_CMDQ;
    }
    pstDrvVencDev->u8DevInited = 1;
    pstDrvVencDev->u8UserCnt++;
    *ppstDevHandle = pstDrvVencDev;
    return 0;

DESTROY_CMDQ:
    _VencWrapperDestroyCmdq(pstDrvVencDev);
CLK_OFF:
    DrvVencDevResourceClkOn(&pstDrvVencDev->stDrvVencEnv, 0);
    return -1;
}

MS_S32 MI_VENC_Wrapper_DestroyDevice(MHAL_VENC_DEV_HANDLE pstDevHandle)
{
    ST_DrvVencDev *pstDrvVencDev = (ST_DrvVencDev *)pstDevHandle;

    if (pstDrvVencDev == NULL)
    {
        VenLogE("[%s %d] dev null]\n", VENC_FILE_NAME, 2330);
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
            VenLogE("[%s %d] dev[%d] fail\n", VENC_FILE_NAME, 2344, pstDrvVencDev->u32DevId);
            return E_MHAL_ERR_SYS_NOTREADY;
        }
        if (g_s32VenMemAllcReleaseCnt != g_s32VenMemProbeAllcCnt)
        {
            VenLogW("%s %d.err relase=%d, probet=%d\n", VENC_FILE_NAME, 2351, g_s32VenMemAllcReleaseCnt, g_s32VenMemProbeAllcCnt);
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
        VenLogE("[%s %d] dev[%d] fail\n", VENC_FILE_NAME, 2370, pstDrvVencDev->u32DevId);
        return E_MHAL_ERR_SYS_NOTREADY;
    }
    return 0;
}

MS_S32 MI_VENC_Wrapper_ResetFwFirmwave(MHAL_VENC_DEV_HANDLE pstDevHandle)
{
    ST_DrvVencDev *pstDrvVencDev = (ST_DrvVencDev *)pstDevHandle;

    return HalVencIosFirmWareDeInit(pstDrvVencDev->pstVencIos);
}

MS_S32 MI_VENC_Wrapper_Resume(MHAL_VENC_DEV_HANDLE pstDevHandle)
{
    ST_DrvVencDev *pstDrvVencDev = (ST_DrvVencDev *)pstDevHandle;

    if (DrvVencDevResourceClkOn(&pstDrvVencDev->stDrvVencEnv, 1) != 0)
    {
        VenLogE("[%s %d] dev[%d] fail\n", VENC_FILE_NAME, 2390, pstDrvVencDev->u32DevId);
        return E_MHAL_ERR_SYS_NOTREADY;
    }
    if (DrvVencDevResume(pstDrvVencDev) != E_CODEC_RET_SUCCESS)
    {
        VenLogE("[%s %d] dev[%d] firmware init fail\n", VENC_FILE_NAME, 2394, pstDrvVencDev->u32DevId);
        return E_MHAL_ERR_SYS_NOTREADY;
    }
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

MS_S32 MI_VENC_Wrapper_SetDevMaxRes(MS_U32 u32DevId, MI_VENC_IMPL_Dev_e eType, MS_U32 u32MaxWidth, MS_U32 u32MaxHeight)
{
    uint32         u32MaxVencWidthDefault = 0, u32MaxVencHeightDefault = 0;
    uint8          u8ResIdx;
    ST_DrvVencDev *pstVencDev = DrvVenc50GetDev(u32DevId);

    if (pstVencDev == NULL)
    {
        return E_MHAL_ERR_INVALID_CHNID;
    }
    if (pstVencDev->u8DevInited)
    {
        VenLogW("not support set E_MHAL_VENC_MAX_ENCODE_RESOLUTION,set before createdev\n");
        return 0;
    }
    if (eType == E_MI_VENC_IMPL_DEV_H264 || eType == E_MI_VENC_IMPL_DEV_H265)
    {
        u8ResIdx                = 0;
        u32MaxVencWidthDefault  = VENC_MAX_WIDTH_26X;
        u32MaxVencHeightDefault = VENC_MAX_HEIGHT_26X;
    }
    else if (eType == E_MI_VENC_IMPL_DEV_AV1)
    {
        u8ResIdx = 1;
    }
    else
    {
        VenLogW("unknown codec type %d, set to 26x\n", eType);
        u8ResIdx = 0;
    }
    if (u32MaxWidth > u32MaxVencWidthDefault || (uint64)u32MaxWidth * u32MaxHeight > u32MaxVencWidthDefault * u32MaxVencWidthDefault)
    {
        VenLogW("illegal w&h (%d %d). use default(%d %d)\n", u32MaxWidth, u32MaxHeight, u32MaxVencWidthDefault, u32MaxVencHeightDefault);
        pstVencDev->u16MaxWidth[u8ResIdx]  = u32MaxVencWidthDefault;
        pstVencDev->u16MaxHeight[u8ResIdx] = u32MaxVencHeightDefault;
        return 0;
    }
    pstVencDev->u16MaxWidth[u8ResIdx]  = u32MaxWidth;
    pstVencDev->u16MaxHeight[u8ResIdx] = u32MaxHeight;
    return 0;
}

MS_S32 MI_VENC_Wrapper_DevPreReset(MHAL_VENC_DEV_HANDLE pstDevHandle, MI_VENC_IMPL_PreResetResult_e *pePreResetResult)
{
    ST_DrvVencDev *pstVencDev = (ST_DrvVencDev *)pstDevHandle;

    *pePreResetResult      = E_MI_VENC_IMPL_PRE_RESET_SUCCEED;
    pstVencDev->u8PreReset = 1;
    if (DrvVencPreReset(pstVencDev) != E_CODEC_RET_SUCCESS)
    {
        VenLogW("[%s %d] dev[%d] drvpreset fail\n", VENC_FILE_NAME, 2667, pstVencDev->u32DevId);
        *pePreResetResult = E_MI_VENC_IMPL_PRE_RESET_FAIL;
    }
    if (DrvVencDevResourceClkOn(&pstVencDev->stDrvVencEnv, 0) != 0)
    {
        VenLogE("[%s %d] dev[%d] preset clk fail\n", VENC_FILE_NAME, 2672, pstVencDev->u32DevId);
        *pePreResetResult = E_MI_VENC_IMPL_PRE_RESET_FAIL;
    }
    return 0;
}

MS_S32 MI_VENC_Wrapper_DevReset(MHAL_VENC_DEV_HANDLE pstDevHandle, MI_VENC_IMPL_ResetResult_e *peResetResult)
{
    E_CODEC_RET       eRet;
    ST_DrvVencDev *   pstVencDev = (ST_DrvVencDev *)pstDevHandle;
    ST_DrvVencCtx *   pstCtx     = (ST_DrvVencCtx *)pstVencDev->pHwTimeoutInst;
    ST_HalFrameParam *pstFrameParam;

    VenLogOut("[%s %d] pstCtx:%p\n", VENC_FILE_NAME, 2686, pstCtx);
    if (pstCtx)
    {
        pstFrameParam = &pstCtx->stFrameParam;
        pstCtx->u32TimeoutIsrCnt++;
        eRet = DrvVencAbortFrame(pstVencDev, (pstCtx->stSeqParam.u8CtxId & 0x3f) | (pstFrameParam->u32FrameCnt << 6), pstFrameParam);

        pstVencDev->pHwTimeoutInst = NULL;
        if (eRet != E_CODEC_RET_SUCCESS)
        {
            *peResetResult = E_MI_VENC_IMPL_RESET_FAIL;
            VenLogW("[%s %d] cancel ctx[%d] frame%d fail\n", VENC_FILE_NAME, 2696, pstCtx->stSeqParam.u8CtxId, pstFrameParam->u32FrameCnt);
            return 0;
        }
        VENC_CLEAN_BUF(pstCtx->stSeqParam.funcFlushCacheCb, pstCtx->stSeqParam.stDumpRegMapBuf);
        *peResetResult = E_MI_VENC_IMPL_RESET_WAIT_CB;
        return 0;
    }
    if (!pstVencDev->u8PreReset)
    {
        VenLogW("[%s %d] dev reset without pre reset\n", VENC_FILE_NAME, 2710);
        return E_CODEC_RET_FAIL;
    }
    if (DrvVencDevResourceClkOn(&pstVencDev->stDrvVencEnv, 1) != 0)
    {
        VenLogW("[%s %d] dev fail\n", VENC_FILE_NAME, 2715);
        *peResetResult = E_MI_VENC_IMPL_RESET_FAIL;
        return 0;
    }
    VENC_CLEAN_BUF(pstVencDev->stVencMmaCb.Flush, pstVencDev->stDumpRegBuf);
    VENC_CLEAN_BUF(pstVencDev->stVencMmaCb.Flush, pstVencDev->stFrameDumpBuf);
    VENC_CLEAN_BUF(pstVencDev->stVencMmaCb.Flush, pstVencDev->stVencCtrlBuf);
    VENC_CLEAN_BUF(pstVencDev->stVencMmaCb.Flush, pstVencDev->stRiskItcmBuf);
    VENC_CLEAN_BUF(pstVencDev->stVencMmaCb.Flush, pstVencDev->stRiskDtcmBuf);
    VENC_CLEAN_BUF(pstVencDev->stVencMmaCb.Flush, pstVencDev->stRamLogBuf);
    VENC_CLEAN_BUF(pstVencDev->stVencMmaCb.Flush, pstVencDev->stEntropyBuf1);
    CamOsMemset(pstVencDev->pstVencIos, 0, sizeof(ST_HalVencIos));
    *peResetResult = E_MI_VENC_IMPL_RESET_SUCCEED;
    if (DrvVencDev50Init(pstVencDev) != E_CODEC_RET_SUCCESS)
    {
        VenLogE("[%s %d] dev[%d] firmware init fail\n", VENC_FILE_NAME, 2738, pstVencDev->u32DevId);
        *peResetResult = E_MI_VENC_IMPL_RESET_FAIL;
    }
    pstVencDev->pHwTimeoutInst = NULL;
    pstVencDev->u8PreReset     = 0;
    VenLogOut("[%s %d] out\n", VENC_FILE_NAME, 2742);
    return 0;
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

MS_S32 MI_VENC_Wrapper_CreateInstance(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_INST_HANDLE *ppstInstHandle, MI_VENC_IMPL_Dev_e eCodecType, MI_U32 u32InstId)
{
    MHAL_ErrCode_e    eErrCode;
    ST_DrvVencDev *   pstDrvVencDev = (ST_DrvVencDev *)pstDevHandle;
    E_VCODEC_TYPE     eVencEngType;
    ST_DrvVencCtx *   pstCtx = NULL;
    ST_DrvVencUserCfg stUserCfg;
    E_CODEC_RET       eRet;

    if (pstDrvVencDev == NULL)
    {
        VenLogE("[%s_%d]pstDrvVencDev is 0\n", __FUNCTION__, 2784);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    switch (eCodecType)
    {
        case E_MI_VENC_IMPL_DEV_H265:
            if (_DrvVencCheckMfeDisable() == 1)
            {
                VenLogE("%s:%d not support 265.\n", VENC_FILE_NAME, 2796);
                return E_MHAL_ERR_NOT_SUPPORT;
            }
            eVencEngType = E_VCODEC_TYPE_ENC_HEVC;
            break;
        case E_MI_VENC_IMPL_DEV_H264:
            if (_DrvVencCheckMheDisable() == 1)
            {
                VenLogE("%s:%d not support 264.\n", VENC_FILE_NAME, 2806);
                return E_MHAL_ERR_NOT_SUPPORT;
            }
            eVencEngType = E_VCODEC_TYPE_ENC_AVC;
            break;
        case E_MI_VENC_IMPL_DEV_AV1:
            VenLogE("%s:%d not support av1.\n", VENC_FILE_NAME, 2815);
            return E_MHAL_ERR_NOT_SUPPORT;
        default:
            VenLogE("[%s_%d] Unkonw eCodecType 0x%x\n", __FUNCTION__, 2831, eCodecType);
            eErrCode = E_MHAL_ERR_ILLEGAL_PARAM;
            goto CREATE_FAIL;
    }
    CamOsMemset(&stUserCfg, 0, sizeof(stUserCfg));
    _VencWrapperSetModuleParam(&stUserCfg);
    CamOsMutexLock(&pstDrvVencDev->stDevUserMutex);
    eRet = DrvVencCtxAcquire(pstDrvVencDev, &pstCtx, eVencEngType, u32InstId, &stUserCfg);
    CamOsMutexUnlock(&pstDrvVencDev->stDevUserMutex);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogE("[%s_%d]MheCtxAcquire fail\n", __FUNCTION__, 2840);
        eErrCode = E_MHAL_ERR_INVALID_CHNID;
        goto CREATE_FAIL;
    }

    CamOsMutexLock(&pstDrvVencDev->stDevUserMutex);
    pstCtx->stSeqParam.u8PrevCtxId                     = 0xff;
    pstCtx->stSeqParam.u8NextCtxId                     = 0xff;
    pstDrvVencDev->pContext[pstCtx->stSeqParam.u8CtxId] = pstCtx;
    pstDrvVencDev->u8ContextCnt++;
    CamOsMutexUnlock(&pstDrvVencDev->stDevUserMutex);
    pstCtx->stSeqParam.pstEntropyBuf1          = &pstDrvVencDev->stEntropyBuf1;
    pstCtx->stSeqParam.u16RegisterNum          = pstDrvVencDev->u16RegisterNum;
    pstCtx->stSeqParam.pVenSadFbcdRingBase     = pstDrvVencDev->pstVencIos->pVenSadFbcdRingBase;
    pstCtx->stSeqParam.pVenScdnBase            = pstDrvVencDev->pstVencIos->pVenScndBase;
    pstCtx->stSeqParam.pGpctrlBase             = pstDrvVencDev->pstVencIos->pEncGpCtrlBase;
    pstCtx->stSeqParam.pVenUdmaBase            = pstDrvVencDev->pstVencIos->pVenUdmaBase;
    pstCtx->stSeqParam.pstRdoCdfInitValBuf     = &pstDrvVencDev->stRdoCdfInitValBuf;
    pstCtx->stSeqParam.pstEntropyCdfInitValBuf = &pstDrvVencDev->stEntropyCdfInitValBuf;
    *ppstInstHandle                            = pstCtx;
    return 0;

CREATE_FAIL:
    if (pstCtx != NULL)
    {
        DrvVencCtxRelease(pstCtx);
    }
    return eErrCode;
}

MS_S32 MI_VENC_Wrapper_DestoryInstance(MHAL_VENC_INST_HANDLE pstInstHandle)
{
    ST_DrvVencCtx *pstCtx = (ST_DrvVencCtx *)pstInstHandle;
    ST_DrvVencDev *pstDrvVencDev;

    if (pstCtx == NULL)
    {
        VenLogE("[%s_%d]destory instance, ctx = 0\n", __FUNCTION__, 2886);
        return E_MHAL_ERR_INVALID_CHNID;
    }
    if (pstCtx->eInstStatus != E_DRV_INST_STATUS_CREATE)
    {
        VenLogW("%s:%d Force StreamOff u8CtxId=%d state:%d invalid\n", VENC_FILE_NAME, 2892, pstCtx->stSeqParam.u8CtxId, pstCtx->eInstStatus);
        MI_VENC_wrapper_StreamOff(pstCtx);
    }
    pstDrvVencDev = (ST_DrvVencDev *)pstCtx->pDrvVencDev;
    if (pstDrvVencDev == NULL)
    {
        VenLogE("[%s_%d]destory instance vencdev = 0, id = %d\n", __FUNCTION__, 2898, pstCtx->stSeqParam.u8CtxId);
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
    ST_DrvVencCtx *  pstCtx       = (ST_DrvVencCtx *)pstInstHandle;
    ST_HalSeqParam * pstSeqParam  = &pstCtx->stSeqParam;
    ST_HalDblkParam *pstDblkParam = &pstSeqParam->stDblkParam;

    if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_AVC)
    {
        MI_VENC_ParamH264Dblk_t *pstH264Dblk = (MI_VENC_ParamH264Dblk_t *)pstParam;

        pstDblkParam->u8DblkFilterIdc   = pstH264Dblk->disable_deblocking_filter_idc;
        pstDblkParam->s8AlphaOffsetDiv2 = pstH264Dblk->slice_alpha_c0_offset_div2;
        pstDblkParam->s8BetaOffsetDiv2  = pstH264Dblk->slice_beta_offset_div2;
        pstSeqParam->u8RcChanged        = 1;
    }
    else if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_HEVC)
    {
        MI_VENC_ParamH265Dblk_t *pstH265Dblk               = (MI_VENC_ParamH265Dblk_t *)pstParam;
        uint8                    LfCrossSliceBoundaryEnable = pstH265Dblk->disable_deblocking_filter_idc ? 0 : 1;

        pstDblkParam->u8DisableDblk               = pstH265Dblk->disable_deblocking_filter_idc;
        pstDblkParam->u8LfCrossSliceBoundaryEnable = LfCrossSliceBoundaryEnable;
        pstDblkParam->s8AlphaOffsetDiv2           = pstH265Dblk->slice_tc_offset_div2;
        pstDblkParam->s8BetaOffsetDiv2            = pstH265Dblk->slice_beta_offset_div2;
        pstSeqParam->u8RcChanged                  = 1;
    }
    return 0;
}

MS_S32 MI_VENC_Wrapper_SetSplitCtl(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_ParamSplit_t *pstSliceSplit)
{
    ST_DrvVencCtx * pstCtx        = (ST_DrvVencCtx *)pstInstHandle;
    ST_HalSeqParam *pstSeqParam   = &pstCtx->stSeqParam;
    ST_MulitSlice * pstMultiSlice = &pstSeqParam->stMulitSlice;

    if (pstCtx->eVencEngType != E_VCODEC_TYPE_ENC_AV1)
    {
        pstMultiSlice->u16SliceRowCount = pstSliceSplit->u32SliceRowCount / 2;
    }
    pstMultiSlice->eSliceMode       = pstSliceSplit->eSliceMode;
    pstMultiSlice->u8SliceNum       = pstSliceSplit->u8SliceNum;
    pstMultiSlice->u8EncSliceNum    = pstSliceSplit->u8SliceNum;
    pstMultiSlice->u8SliceIrqEnable = pstSliceSplit->bSliceIrqEnable;
    pstSeqParam->stPartialUpdate.eBitFlag |= E_HAL_PART_UPDATE_SLICE_TILE;
    return 0;
}

MS_S32 MI_VENC_Wrapper_SetTrans(MHAL_VENC_INST_HANDLE pstInstHandle, MS_S32 s32CbQpOffset, MS_S32 s32CrQpOffset)
{
    ST_DrvVencCtx * pstCtx      = (ST_DrvVencCtx *)pstInstHandle;
    ST_HalSeqParam *pstSeqParam = &pstCtx->stSeqParam;

    if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_AVC)
    {
        ST_HalTransParam *pstTransParam = &pstSeqParam->stTransParam;

        pstTransParam->s8ChromaQpOffset = s32CbQpOffset;
        pstSeqParam->u8RcChanged        = 1;
    }
    else if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_HEVC)
    {
        ST_HalTransParam *pstTransParam = &pstSeqParam->stTransParam;

        pstTransParam->s8CbQpOffset = s32CbQpOffset;
        pstTransParam->s8CrQpOffset = s32CrQpOffset;
        pstSeqParam->u8RcChanged    = 1;
    }
    else
    {
        VenLogE("error codetype %d\n", pstCtx->eVencEngType);
    }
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
        pstSeqParam->stInputRing.eInputRingBufMode = E_INPUT_RING_BUFFER_ONE;
    }
    _VencWrapperForgetInputBuf(&pstCtx->stFrameParam);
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
    E_CODEC_RET     eRet;
    ST_DrvVencCtx * pstCtx = (ST_DrvVencCtx *)pstInstHandle;
    ST_DrvVencDev * pstDrvVencDev;
    u8              u8HskMode;
    CamOsTimespec_t stTimer;

    if (pstCtx == NULL)
    {
        VenLogE("[%s_%d]encOneFrame,ctx=NULL\n", __FUNCTION__, 3167);
        return E_MHAL_ERR_INVALID_CHNID;
    }
    pstDrvVencDev = (ST_DrvVencDev *)pstCtx->pDrvVencDev;
    if (pstCtx->eInstStatus == E_DRV_INST_STATUS_CREATE || pstDrvVencDev->u8PreReset == 1)
    {
        VenLogE("%s %d. err status 0x%x 0x%x\n", VENC_FILE_NAME, 3175, pstCtx->eInstStatus, pstDrvVencDev->u8PreReset);
        return E_MHAL_ERR_SYS_NOTREADY;
    }

    pstCtx->u32FireinCnt++;
    CamOsGetMonotonicTime(&pstCtx->stVencStat.stStartTime);
    if (pstCtx->u32DoneoutCnt)
    {
        pstCtx->stRcStat[0].u64TotalDoneStartTime += _DrvVencTimespecDiffNs(&pstCtx->stVencStat.stUtilizationEnd, &pstCtx->stVencStat.stStartTime);
        pstCtx->stRcStat[1].u64TotalDoneStartTime += _DrvVencTimespecDiffNs(&pstCtx->stVencStat.stUtilizationEnd, &pstCtx->stVencStat.stStartTime);
    }

    if (pstInOutBuf->bDropFrame)
    {
        pstCtx->stFrameParam.u8FlushReg      = 1;
        pstCtx->stFrameParam.u16InputRingIdx = pstInOutBuf->u16FrameIdx;
        HalVencOpsFlushCfg(&pstCtx->stSeqParam, &pstCtx->stFrameParam);
        eRet = DrvVencDevFire(pstDrvVencDev, &pstCtx->stSeqParam, &pstCtx->stFrameParam);
        if (eRet != E_CODEC_RET_SUCCESS)
        {
            VenLogE("[%s_%d]DrvVencDevFire fail\n", __FUNCTION__, 3197);
            return E_MHAL_ERR_ILLEGAL_PARAM;
        }
        pstCtx->u32FireCnt++;
        pstCtx->u32FireoutCnt++;
        pstCtx->eInstStatus = E_DRV_INST_STATUS_BUSY;
        return 0;
    }

    pstCtx->stFrameParam.u8FlushReg = 0;
    pstCtx->pstTaskInfo             = pstInOutBuf->pstTaskInfo;
    u8HskMode                       = pstInOutBuf->u8HskMode;

    eRet = _VencWrapperSetEncPicParam(pstCtx, &pstCtx->stSeqParam, &pstCtx->stFrameParam, pstInOutBuf, u8HskMode, pstInOutBuf->u32IsoLevel);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogE("[%s_%d]SetEncPicParam fail\n", __FUNCTION__, 3210);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    eRet = DrvVencCtxEncFire(pstCtx);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogE("[%s_%d]encfire fail\n", __FUNCTION__, 3217);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    pstCtx->u32FireCnt++;

    if (pstInOutBuf->pCmdQ)
    {
        MHAL_CMDQ_CmdqInterface_t *pstCmdQInst = (MHAL_CMDQ_CmdqInterface_t *)pstInOutBuf->pCmdQ;

        _VencWrapperPrepareMemCmdqBuffAddress(pstCmdQInst, pstDrvVencDev->u32CmdqRegBase, &pstCtx->stSeqParam, &pstCtx->stFrameParam);
    }
    else
    {
        if ((pstDrvVencDev->enNeedCmdq || pstInOutBuf->stOutputYuvResolution.u32Width || pstInOutBuf->stOutputYuvResolution.u32Height) && pstDrvVencDev->u8ContextCnt > 1)
        {
            VenLogE("%s %d. multi channel with wrapper feature, but close cmdq\n", VENC_FILE_NAME, 3233);
            return E_MHAL_ERR_ILLEGAL_PARAM;
        }
        pstCtx->stFrameParam.u32MemCmdqStartAddr = 0;
        pstCtx->stFrameParam.u32MemCmdqEndAddr   = 0;
    }
    eRet = DrvVencCtxEncRiscCfg(pstCtx);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogE("[%s %d]DrvVencCtxEncRiscCfg fail\n", __FUNCTION__, 3245);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    if (pstCtx->stFrameParam.u8DumpBuffer == 1)
    {
        DrvVencDumpBuffer(pstCtx, pstCtx->stSeqParam.u8DumpPath);
    }
    pstDrvVencDev->pstVencIos->u8VenBlockScl     = pstInOutBuf->u8HskMode;
    pstDrvVencDev->pstVencIos->u8VenBlockWithIfc = pstInOutBuf->u8HskModeWithIfc;
    eRet                                         = DrvVencDevFire(pstDrvVencDev, &pstCtx->stSeqParam, &pstCtx->stFrameParam);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogE("[%s_%d]DrvVencDevFire fail\n", __FUNCTION__, 3260);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    pstInOutBuf->eRefType = (MI_VENC_IMPL_REF_TYPE_e)pstCtx->stFrameParam.eRefType;
    pstCtx->eInstStatus   = E_DRV_INST_STATUS_BUSY;
    CamOsGetMonotonicTime(&stTimer);
    pstCtx->stRcStat[0].u64TotalFireTime += _DrvVencTimespecDiffNs(&pstCtx->stVencStat.stStartTime, &stTimer);
    pstCtx->stRcStat[1].u64TotalFireTime += _DrvVencTimespecDiffNs(&pstCtx->stVencStat.stStartTime, &stTimer);
    pstCtx->u32FireoutCnt++;
    return 0;
}

MS_S32 MI_VENC_Wrapper_GetHalDefaultParam(MHAL_VENC_INST_HANDLE pstInstHandle, void *pstVencHalParam, E_VENC_HalDefaultParamType_e eHalDefaultParamType)
{
    ST_DrvVencCtx *pstCtx = (ST_DrvVencCtx *)pstInstHandle;

    if (HalVencRcGetHalDefaultParam(pstVencHalParam, pstCtx->pstRcSeqParam, eHalDefaultParamType) != E_CODEC_RET_SUCCESS)
    {
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    return 0;
}

MS_S32 MI_VENC_Wrapper_EncodeFrameDone(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_EncResult_t *pstEncRet)
{
    MHAL_ErrCode_e          eErrCode = 0;
    E_CODEC_RET             eRet;
    ST_DrvVencCtx *         pstCtx = (ST_DrvVencCtx *)pstInstHandle;
    ST_DrvVencDev *         pstDrvVencDev;
    ST_HalCurFrameDoneInfo *pstFrmDoneInfo;
    ST_HalFrameParam *      pstFrameParam;
    ST_HalSeqParam *        pstSeqParam;
    CamOsTimespec_t         stTimer;
    CamOsTimespec_t         stTimerStart;
    uint64                  u64TimerNsDiff;
    int32                   i;
    uint64                  u64DiffNs[2] = {2000000000ULL, 6000000000ULL};
    uint64                  u64EncodeTotalNs0;

    if (pstCtx == NULL)
    {
        VenLogE("[%s_%d]frameDone,pstCtx = 0\n", __FUNCTION__, 3631);
        return E_MHAL_ERR_INVALID_CHNID;
    }
    pstDrvVencDev = (ST_DrvVencDev *)pstCtx->pDrvVencDev;
    if (pstCtx->eInstStatus == E_DRV_INST_STATUS_CREATE || pstDrvVencDev->u8PreReset == 1)
    {
        VenLogE("%s %d. err status 0x%x 0x%x\n", VENC_FILE_NAME, 3639, pstCtx->eInstStatus, pstDrvVencDev->u8PreReset);
        return E_MHAL_ERR_SYS_NOTREADY;
    }
    pstSeqParam    = &pstCtx->stSeqParam;
    pstFrameParam  = &pstCtx->stFrameParam;
    pstFrmDoneInfo = &pstFrameParam->stCurFrameDoneInfo;
    pstCtx->u32DoneinCnt++;
    CamOsGetMonotonicTime(&stTimerStart);
    pstCtx->u32DoneCnt++;
    pstEncRet->stFrameInfo.s32Poc = pstFrameParam->u16Poc;
    if (pstFrameParam->u8FlushReg)
    {
        pstCtx->u32DoneoutCnt++;
        pstCtx->eInstStatus = E_DRV_INST_STATUS_STREAN_ON;
        goto DONE_EXIT;
    }

    eRet = DrvVencDevDone(pstDrvVencDev, pstSeqParam, pstFrameParam);
    if (eRet == E_CODEC_RET_FAIL)
    {
        pstEncRet->eStatus = E_MI_VENC_IMPL_Result_Requset_I;
        VenLogE("[%s_%d]DrvVencDevFire fail\n", __FUNCTION__, 3679);
        eErrCode = E_MHAL_ERR_ILLEGAL_PARAM;
        goto DONE_EXIT;
    }
    eRet = DrvVencCtxEncDone(pstCtx, pstFrmDoneInfo);
    if (eRet == E_CODEC_RET_FAIL)
    {
        pstEncRet->eStatus = E_MI_VENC_IMPL_Result_Requset_I;
        VenLogE("[%s_%d]DrvVencCtxEncDone fail\n", __FUNCTION__, 3686);
        eErrCode = E_MHAL_ERR_ILLEGAL_PARAM;
        goto DONE_EXIT;
    }

    pstEncRet->u32OutputBufUsed = pstFrmDoneInfo->s32BitStreamSize >> 3;
    if (pstSeqParam->stInputRing.eInputRingBufMode == E_INPUT_RING_BUFFER_UDMA)
    {
        pstEncRet->stFrameInfo.u32DropCnt = pstFrmDoneInfo->u8RingDropCnt;
    }
    pstEncRet->phyBstStart                    = pstFrmDoneInfo->u64BsStartAddr;
    pstEncRet->stFrameInfo.u32Intra32x32Count = pstFrmDoneInfo->u32Intra32x32Count;
    pstEncRet->stFrameInfo.u32Intra16x16Count = pstFrmDoneInfo->u32Intra16x16Count;
    pstEncRet->stFrameInfo.u32Intra8x8Count   = pstFrmDoneInfo->u32Intra8x8Count;
    pstEncRet->stFrameInfo.u32Intra4x4Count   = pstFrmDoneInfo->u32Intra4x4Count;
    pstEncRet->stFrameInfo.u32Inter32x32Count = pstFrmDoneInfo->u32Inter32x32Count;
    pstEncRet->stFrameInfo.u32Inter16x16Count = pstFrmDoneInfo->u32Inter16x16Count;
    pstEncRet->stFrameInfo.u32Inter8x8Count   = pstFrmDoneInfo->u32Inter8x8Count;
    pstEncRet->stFrameInfo.u32SkipCount       = pstFrmDoneInfo->u32SkipCount;
    pstEncRet->stFrameInfo.u32IntraCount      = pstFrmDoneInfo->u32IntraCount;
    pstEncRet->stFrameInfo.u32InterCount      = pstFrmDoneInfo->u32InterCount;
    pstEncRet->stFrameInfo.u32MergeCount      = pstFrmDoneInfo->u32MergeCount;
    pstEncRet->stFrameInfo.eRefType           = (MI_VENC_IMPL_REF_TYPE_e)pstFrameParam->eRefType;
    pstEncRet->stFrameInfo.u8PicQp            = pstFrameParam->stCurFrameRcInfo.u8SliceQp;
    pstEncRet->stFrameInfo.u64TotalEmi        = pstFrmDoneInfo->u64TotalEmi;
    pstEncRet->stFrameInfo.u64BsEmi           = pstFrmDoneInfo->u64BsEmi;
    pstFrameParam->u8ForceIFlag               = 0;
    if (pstFrmDoneInfo->eFrameDoneStatus == E_FRAME_DONE_DROP)
    {
        pstEncRet->eStatus = E_MI_VENC_IMPL_Result_Requset_I;
    }
    else if (pstFrmDoneInfo->eFrameDoneStatus == E_FRAME_DONE_OFLOW)
    {
        pstEncRet->eStatus = E_MI_VENC_IMPL_Result_INPUT_RING_OVERFLOW;
    }
    pstCtx->eInstStatus         = E_DRV_INST_STATUS_STREAN_ON;
    pstFrameParam->u8DumpBuffer = 0;
    pstFrameParam->u8DumpCfg    = 0;
    pstCtx->stVencStat.u64TotalByte += pstEncRet->u32OutputBufUsed;
    pstEncRet->stFrameInfo.u16SadResult[0] = pstFrmDoneInfo->u16SadResult[0];
    pstEncRet->stFrameInfo.u16SadResult[1] = pstFrmDoneInfo->u16SadResult[1];
    pstEncRet->stFrameInfo.u16SadResult[2] = pstFrmDoneInfo->u16SadResult[2];
    pstEncRet->stFrameInfo.u16SadResult[3] = pstFrmDoneInfo->u16SadResult[3];
    pstEncRet->stFrameInfo.u16SadResult[4] = pstFrmDoneInfo->u16SadResult[4];

    if (pstEncRet->stFrameInfo.eRefType == E_MI_VENC_IMPL_REF_TYPE_BASE_IDR)
    {
        pstCtx->stLastFrameRcParam[0].u8SliceQp        = pstFrameParam->stCurFrameRcInfo.u8SliceQp;
        pstCtx->stLastFrameRcParam[0].u32TargetBit     = pstFrameParam->stCurFrameRcInfo.u32TargetBit;
        pstCtx->stLastFrameRcParam[0].s32BitStreamSize = pstFrmDoneInfo->s32BitStreamSize / 8;
    }
    else
    {
        pstCtx->stLastFrameRcParam[1].u8SliceQp        = pstFrameParam->stCurFrameRcInfo.u8SliceQp;
        pstCtx->stLastFrameRcParam[1].u32TargetBit     = pstFrameParam->stCurFrameRcInfo.u32TargetBit;
        pstCtx->stLastFrameRcParam[1].s32BitStreamSize = pstFrmDoneInfo->s32BitStreamSize / 8;
    }

    for (i = 0; i < 3; i++)
    {
        if (pstFrameParam->u32RecYsize > pstCtx->stRecStat[i].u32MaxRecYSize)
        {
            pstCtx->stRecStat[i].u32MaxRecYSize = pstFrameParam->u32RecYsize;
        }
        if (pstFrameParam->u32RecUvsize > pstCtx->stRecStat[i].u32MaxRecUvSize)
        {
            pstCtx->stRecStat[i].u32MaxRecUvSize = pstFrameParam->u32RecUvsize;
        }
        if ((pstSeqParam->stDpbBufPool.u8SaveBuf && pstFrameParam->pstRecBufMap && pstFrameParam->pstRecBufMap->u16RecFullBlkY[0] != VENC_REC_FULL_NONE)
            || (pstSeqParam->stDpbBufPool.u8LtrISaveBuf
                && pstFrameParam->u32RecYsize + (((pstSeqParam->stResParam.u16EncWidthAlign + 31) >> 5) << 12) > pstSeqParam->stDpbBufPool.stPhyBufMap[1].stDpbBuf[0].u32Size))
        {
            pstCtx->stRecStat[i].u32RecYOverflowCnt++;
        }
        if ((pstSeqParam->stDpbBufPool.u8SaveBuf && pstFrameParam->pstRecBufMap && pstFrameParam->pstRecBufMap->u16RecFullBlkY[1] != VENC_REC_FULL_NONE)
            || (pstSeqParam->stDpbBufPool.u8LtrISaveBuf
                && pstFrameParam->u32RecUvsize + (((pstSeqParam->stResParam.u16EncWidthAlign + 63) >> 6) << 12) > pstSeqParam->stDpbBufPool.stPhyBufMap[1].stDpbBuf[1].u32Size))
        {
            pstCtx->stRecStat[i].u32RecUvOverflowCnt++;
        }
    }

    CamOsGetMonotonicTime(&stTimer);
    u64EncodeTotalNs0 = _DrvVencTimespecDiffNs(&pstCtx->stVencStat.stStartTime, &pstCtx->stVencStat.stIsrEndTime);
    for (i = 0; i < 2; i++)
    {
        uint32 u32ClockRate = pstDrvVencDev->stDrvVencEnv.u32CurClockRate[0];

        pstCtx->stRcStat[i].u64TotalByte += pstEncRet->u32OutputBufUsed;
        pstCtx->stRcStat[i].u64TotalFrame++;
        pstCtx->stRcStat[i].u64TotalDoneTime += _DrvVencTimespecDiffNs(&stTimerStart, &stTimer);
        pstCtx->stRcStat[i].u64TotalTime += _DrvVencTimespecDiffNs(&pstCtx->stVencStat.stStartTime, &stTimer);
        pstCtx->stRcStat[i].u64TotalIsrTime += u64EncodeTotalNs0;
        pstCtx->stRcStat[i].u64TotalIsrDoneTime += _DrvVencTimespecDiffNs(&pstCtx->stVencStat.stIsrEndTime, &stTimer);
        if (pstEncRet->stFrameInfo.eRefType == E_MI_VENC_IMPL_REF_TYPE_BASE_IDR)
        {
            pstCtx->stRcStat[i].u32TotalIIsrDoneTime += u64EncodeTotalNs0 / 1000;
            pstCtx->stRcStat[i].u32TotalIFrame++;
            pstCtx->stRcStat[i].u32IFrameCycleDiv100 += pstFrmDoneInfo->u32HwEncodeFrameCycle / 100;
            pstCtx->stVencStat.u32LastIFrameCycle = pstFrmDoneInfo->u32HwEncodeFrameCycle;
            if (pstFrmDoneInfo->u32HwEncodeFrameCycle > pstCtx->stVencStat.u32MaxIFrameCycle)
            {
                pstCtx->stVencStat.u32MaxIFrameCycle = pstFrmDoneInfo->u32HwEncodeFrameCycle;
            }
            if (pstFrmDoneInfo->u32HwEncodeFrameCycle > pstCtx->stRcStat[i].u32MaxICycles)
            {
                pstCtx->stRcStat[i].u32MaxICycles = pstFrmDoneInfo->u32HwEncodeFrameCycle;
            }
        }
        else
        {
            pstCtx->stRcStat[i].u32TotalPIsrDoneTime += u64EncodeTotalNs0 / 1000;
            pstCtx->stRcStat[i].u32TotalPFrame++;
            pstCtx->stRcStat[i].u32PFrameCycleDiv100 += pstFrmDoneInfo->u32HwEncodeFrameCycle / 100;
            pstCtx->stVencStat.u32LastPFrameCycle = pstFrmDoneInfo->u32HwEncodeFrameCycle;
            if (pstFrmDoneInfo->u32HwEncodeFrameCycle > pstCtx->stVencStat.u32MaxPFrameCycle)
            {
                pstCtx->stVencStat.u32MaxPFrameCycle = pstFrmDoneInfo->u32HwEncodeFrameCycle;
            }
            if (pstFrmDoneInfo->u32HwEncodeFrameCycle > pstCtx->stRcStat[i].u32MaxPCycles)
            {
                pstCtx->stRcStat[i].u32MaxPCycles = pstFrmDoneInfo->u32HwEncodeFrameCycle;
            }
        }

        u64TimerNsDiff = _DrvVencTimespecDiffNs(&pstCtx->stRcStat[i].stRcCalcStart, &stTimer);
        if (u64TimerNsDiff > u64DiffNs[i])
        {
            uint64 u64Temp = pstCtx->stRcStat[i].u64TotalByte * 8 * 1000000000;

            CamOsMemcpy(&pstCtx->stRcStat[i].stRcCalcStart, &stTimer, sizeof(stTimer));
            pstCtx->stRcStat[i].u32Kbps            = CamOsMathDivU64(u64Temp, u64TimerNsDiff << 10, &g_u64Remainder);
            pstCtx->stRcStat[i].u64TotalByte       = 0;
            pstCtx->stRcStat[i].u32FpsX100         = CamOsMathDivU64(pstCtx->stRcStat[i].u64TotalFrame * 100 * 1000000000, u64TimerNsDiff, &g_u64Remainder);
            pstCtx->stRcStat[i].u32AvTimeMs        = CamOsMathDivU64(pstCtx->stRcStat[i].u64TotalTime, pstCtx->stRcStat[i].u64TotalFrame * 10000, &g_u64Remainder);
            pstCtx->stRcStat[i].u32AvFireTimeMs    = CamOsMathDivU64(pstCtx->stRcStat[i].u64TotalFireTime, pstCtx->stRcStat[i].u64TotalFrame * 10000, &g_u64Remainder);
            pstCtx->stRcStat[i].u32AvIsrTimeMs     = CamOsMathDivU64(pstCtx->stRcStat[i].u64TotalIsrTime, pstCtx->stRcStat[i].u64TotalFrame * 10000, &g_u64Remainder);
            pstCtx->stRcStat[i].u32AvDoneTime      = CamOsMathDivU64(pstCtx->stRcStat[i].u64TotalDoneTime, pstCtx->stRcStat[i].u64TotalFrame * 10000, &g_u64Remainder);
            pstCtx->stRcStat[i].u32AvIsrDoneTime   = CamOsMathDivU64(pstCtx->stRcStat[i].u64TotalIsrDoneTime, pstCtx->stRcStat[i].u64TotalFrame * 10000, &g_u64Remainder);
            pstCtx->stRcStat[i].u32AvDoneStartTime = CamOsMathDivU64(pstCtx->stRcStat[i].u64TotalDoneStartTime, pstCtx->stRcStat[i].u64TotalFrame * 10000, &g_u64Remainder);
            if (pstCtx->stRcStat[i].u32TotalIFrame)
            {
                pstCtx->stRcStat[i].u32AvIIsrTimeMs = pstCtx->stRcStat[i].u32TotalIIsrDoneTime / (pstCtx->stRcStat[i].u32TotalIFrame * 10);
                if (pstCtx->stRcStat[i].u32IFrameCycleDiv100)
                {
                    pstCtx->stRcStat[i].u32IHwTimeMs  = pstCtx->stRcStat[i].u32IFrameCycleDiv100 / pstCtx->stRcStat[i].u32TotalIFrame * 100 / (u32ClockRate / 100000);
                    pstCtx->stRcStat[i].u32MaxITimeMs = pstCtx->stRcStat[i].u32MaxICycles * 100 / (u32ClockRate / 1000);
                }
            }
            if (pstCtx->stRcStat[i].u32TotalPFrame)
            {
                pstCtx->stRcStat[i].u32AvPIsrTimeMs = pstCtx->stRcStat[i].u32TotalPIsrDoneTime / (pstCtx->stRcStat[i].u32TotalPFrame * 10);
                if (pstCtx->stRcStat[i].u32PFrameCycleDiv100)
                {
                    pstCtx->stRcStat[i].u32PHwTimeMs  = pstCtx->stRcStat[i].u32PFrameCycleDiv100 / pstCtx->stRcStat[i].u32TotalPFrame * 100 / (u32ClockRate / 100000);
                    pstCtx->stRcStat[i].u32MaxPTimeMs = pstCtx->stRcStat[i].u32MaxPCycles * 100 / (u32ClockRate / 1000);
                }
            }
            pstCtx->stRcStat[i].u64TotalFrame         = 0;
            pstCtx->stRcStat[i].u64TotalTime          = 0;
            pstCtx->stRcStat[i].u64TotalFireTime      = 0;
            pstCtx->stRcStat[i].u64TotalIsrTime       = 0;
            pstCtx->stRcStat[i].u64TotalDoneTime      = 0;
            pstCtx->stRcStat[i].u64TotalIsrDoneTime   = 0;
            pstCtx->stRcStat[i].u64TotalDoneStartTime = 0;
            pstCtx->stRcStat[i].u32TotalIFrame        = 0;
            pstCtx->stRcStat[i].u32TotalPFrame        = 0;
            pstCtx->stRcStat[i].u32TotalIIsrDoneTime  = 0;
            pstCtx->stRcStat[i].u32TotalPIsrDoneTime  = 0;
            pstCtx->stRcStat[i].u32IFrameCycleDiv100  = 0;
            pstCtx->stRcStat[i].u32PFrameCycleDiv100  = 0;
            pstCtx->stRcStat[i].u32MaxICycles         = 0;
            pstCtx->stRcStat[i].u32MaxPCycles         = 0;
            pstCtx->stRecStat[i].u32MaxRecYSize       = 0;
            pstCtx->stRecStat[i].u32MaxRecUvSize      = 0;
            pstCtx->stRecStat[i].u32RecYOverflowCnt   = 0;
            pstCtx->stRecStat[i].u32RecUvOverflowCnt  = 0;
        }
    }
    if (pstEncRet->stFrameInfo.eRefType == E_MI_VENC_IMPL_REF_TYPE_BASE_IDR)
    {
        pstCtx->stVencStat.u64GopByte   = pstCtx->stVencStat.u64TotalByte - pstEncRet->u32OutputBufUsed;
        pstCtx->stVencStat.u64TotalByte = pstEncRet->u32OutputBufUsed;
    }
    CamOsGetMonotonicTime(&pstCtx->stVencStat.stUtilizationEnd);
    pstCtx->u32DoneoutCnt++;

DONE_EXIT:
    VENC_CLEAN_BUF(pstCtx->stSeqParam.funcFlushCacheCb, pstCtx->stSeqParam.stDumpRegMapBuf);
    VENC_CLEAN_BUF(pstCtx->stSeqParam.funcFlushCacheCb, pstCtx->stSeqParam.stFrameDumpMapBuf);
    return eErrCode;
}

MS_S32 MI_VENC_Wrapper_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE pstDevHandle, MI_VENC_IMPL_AddOutBuf_t *pstAddOutBuf)
{
    ST_DrvVencDev *pstDrvVencDev = (ST_DrvVencDev *)pstDevHandle;
    ST_VencBuf     sBspBufferInfo;

    if (pstDrvVencDev == NULL)
    {
        VenLogE("[%s %d] ERR dev\n", VENC_FILE_NAME, 3909);
        return E_MHAL_ERR_NULL_PTR;
    }
    if (pstAddOutBuf == NULL)
    {
        VenLogE("[%s %d] ERR dev\n", VENC_FILE_NAME, 3915);
        return E_MHAL_ERR_NULL_PTR;
    }
    if (pstDrvVencDev->s8SliceDoneCtxId >= 0 && pstDrvVencDev->s8SliceDoneCtxId < 64)
    {
        ST_DrvVencCtx *pstCtx = (ST_DrvVencCtx *)pstDrvVencDev->pContext[pstDrvVencDev->s8SliceDoneCtxId];

        if (pstCtx != NULL && pstCtx->stFrameParam.u8EncodeTileCnt < sizeof(pstCtx->stFrameParam.u32MultiTileStartPhyAddr) / sizeof(uint32))
        {
            pstCtx->stFrameParam.u32MultiTileStartPhyAddr[pstCtx->stFrameParam.u8EncodeTileCnt++] = pstAddOutBuf->phyOutBuff >> 4;
        }
        pstDrvVencDev->s8SliceDoneCtxId = -1;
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
        VenLogE("%s %d. err status 0x%x 0x%x\n", VENC_FILE_NAME, 3945, pstCtx->eInstStatus, pstDrvVencDev->u8PreReset);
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

MS_S32 MI_VENC_Wrapper_SetParamScalinglist(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_IMPL_Scalinglist_t *pstImplScalinglist)
{
    ST_DrvVencCtx * pstCtx      = (ST_DrvVencCtx *)pstInstHandle;
    ST_HalSeqParam *pstSeqParam = &pstCtx->stSeqParam;

    pstSeqParam->stScalingListInfo.u8UserScalinglistEn = pstImplScalinglist->s32Scalinglist;
    if (pstSeqParam->stScalingListInfo.u8UserScalinglistEn == 1)
    {
        CamOsMemcpy(pstSeqParam->stScalingListInfo.scalinglist_intra4x4_luma, pstImplScalinglist->scalinglist_intra4x4_luma, 16);
        CamOsMemcpy(pstSeqParam->stScalingListInfo.scalinglist_inter4x4_luma, pstImplScalinglist->scalinglist_inter4x4_luma, 16);
        CamOsMemcpy(pstSeqParam->stScalingListInfo.scalinglist_intra8x8_luma, pstImplScalinglist->scalinglist_intra8x8_luma, 64);
        CamOsMemcpy(pstSeqParam->stScalingListInfo.scalinglist_inter8x8_luma, pstImplScalinglist->scalinglist_inter8x8_luma, 64);
        CamOsMemcpy(pstSeqParam->stScalingListInfo.scalinglist_intra4x4_chroma, pstImplScalinglist->scalinglist_intra4x4_chroma, 16);
        CamOsMemcpy(pstSeqParam->stScalingListInfo.scalinglist_inter4x4_chroma, pstImplScalinglist->scalinglist_inter4x4_chroma, 16);
        CamOsMemcpy(pstSeqParam->stScalingListInfo.scalinglist_intra8x8_chroma, pstImplScalinglist->scalinglist_intra8x8_chroma, 64);
        CamOsMemcpy(pstSeqParam->stScalingListInfo.scalinglist_inter8x8_chroma, pstImplScalinglist->scalinglist_inter8x8_chroma, 64);
        if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_HEVC)
        {
            CamOsMemcpy(pstSeqParam->stScalingListInfo.scalinglist_intra16x16_32x32, pstImplScalinglist->scalinglist_intra16x16_32x32, 64);
            CamOsMemcpy(pstSeqParam->stScalingListInfo.scalinglist_inter16x16_32x32, pstImplScalinglist->scalinglist_inter16x16_32x32, 64);
        }
    }
    pstSeqParam->stPartialUpdate.eBitFlag |= E_HAL_PART_UPDATE_SEQ;
    return 0;
}

MS_S32 MI_VENC_Wrapper_SetRcCfgPath(char *pu8Path)
{
    if (pu8Path == NULL || CamOsStrlen(pu8Path) > VENC_CFG_PATH_LEN - 1)
    {
        VenLogW("rc config path null, use default path: %s\n", g_u8VenParaCfgPath);
        return 0;
    }
    CamOsMemcpy(g_u8VenParaCfgPath, pu8Path, CamOsStrlen(pu8Path) + 1);
    return 0;
}
