#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mhal_cmdq.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_common_modparam.h"
#include "mi_sys_datatype.h"
#include "mi_venc_internal.h"
#include "mi_venc_datatype.h"
#include "mi_venc_impl.h"
#include "mi_venc_drvcfg.h"
#include "mi_venc_modparam.h"
#include "mi_venc_wrapper.h"
#include "hal_math.h"
#include "hal_vcodec_common.h"
#include "drv_venc50_common.h"
#include "drv_venc_ctx.h"
#include "drv_venc_dev.h"
#include "drv_venc_dev_resource.h"
#include "drv_venc_proc.h"
#include "drv_venc_ramlog.h"
#include "drv_venc_rc.h"
#include "drv_venc_top_risc_host.h"
#include "ms_platform.h"
#include "venc_init.h"
#include "venc_macros.h"

#define VENC_FILE_NAME "mi_venc_wrapper.c"

#define VENC_MIN_WIDTH          114
#define VENC_MIN_HEIGHT         114
#define VENC_MAX_WIDTH_26X      3840
#define VENC_MAX_HEIGHT_26X     3840
#define VENC_GROUP_REGISTER_NUM 0xee
#define VENC_CHN_REGISTER_NUM   0x124
#define VENC_USER_DATA_MAX_LEN  1024
#define VENC_USER_DATA_MAX_CNT  1
#define VENC_USER_DATA_BUF_SIZE 0x2000
#define VENC_CMDQ_BUF_LEN       0x100
#define VENC_REGMAP_BASE_SIZE   0x860
#define VENC_DUMP_REG_SIZE      (sizeof(ST_HAL_CUR_FRAME_DONE_INFO) * 2)
#define VENC_FRAME_DUMP_SIZE    0x1000U
#define VENC_RISC_COMMON_SIZE   0x1840
#define VENC_VUI_UNITS_IN_TICK  1001
#define VENC_CFG_PATH_LEN       128

#define VENC_MIN(a, b)      ((a) < (b) ? (a) : (b))
#define VENC_ALIGN_UP(v, a) ((((v) + (a)-1) / (a)) * (a))
#define VENC_ALIGN16(v)     (((v) + 15) & ~15)

#define VENC_FLUSH(pfnFlush, pVirtAddr, u32Size)   \
    do                                             \
    {                                              \
        if ((pfnFlush) != NULL)                    \
        {                                          \
            (pfnFlush)((pVirtAddr), (u32Size));    \
        }                                          \
        else                                       \
        {                                          \
            CamOsMemFlush((pVirtAddr), (u32Size)); \
        }                                          \
    } while (0)

uint32 g_u32ScdnMode = 0x23;
uint32 g_u32CustAvcSps;
uint32 g_u32TmvpEnable = 1;
uint16 g_u16FullRangRoiQpMap;
uint16 g_u16MaxFrameSizeRatio = 18;
uint8  g_u8TopRiscUartEn      = 1;
uint8  g_u8TopRiscDumpLogEn;
uint8  g_u8VenParaCfgPath[VENC_CFG_PATH_LEN] = "/config/venc_fw/ven_para.cfg";

static uint64 _MI_VENC_WRAPPER_TimespecDiffNs(CamOsTimespec_t *pstStart, CamOsTimespec_t *pstStop)
{
    return (pstStop->nSec - pstStart->nSec) * 1000000000LL + pstStop->nNanoSec - pstStart->nNanoSec;
}

static void _MI_VENC_WRAPPER_SetInternalDebugModParam(void)
{
    uint32 u32UartEn    = g_u8TopRiscUartEn;
    uint32 u32DumpLogEn = g_u8TopRiscDumpLogEn;

    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC", "CUST_AVC_SPS", E_MI_MODPARAMTYPE_MI_U32, &g_u32CustAvcSps);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC", "SCDN_MODE", E_MI_MODPARAMTYPE_MI_U32, &g_u32ScdnMode);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC", "TMVP_ENABLE", E_MI_MODPARAMTYPE_MI_U32, &g_u32TmvpEnable);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC", "FullRangRoiQpMap", E_MI_MODPARAMTYPE_MI_U16, &g_u16FullRangRoiQpMap);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC", "MaxFrameSizeRatio", E_MI_MODPARAMTYPE_MI_U16, &g_u16MaxFrameSizeRatio);
    if (g_u16MaxFrameSizeRatio < 5 || g_u16MaxFrameSizeRatio > 150)
    {
        g_u16MaxFrameSizeRatio = 18;
    }
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC", "VenTopRiscUartLog", E_MI_MODPARAMTYPE_MI_U32, &u32UartEn);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VENC", "VenTopRiscDumpLog", E_MI_MODPARAMTYPE_MI_U32, &u32DumpLogEn);
    g_u8TopRiscUartEn    = u32UartEn ? 1 : 0;
    g_u8TopRiscDumpLogEn = u32DumpLogEn ? 1 : 0;
    DRV_VENC_RAMLOG_DumplogCtrl(g_u8TopRiscUartEn, g_u8TopRiscDumpLogEn);
}

void MI_VENC_WRAPPER_SetModParam(void)
{
    MI_COMMON_MODPARAM_GETSTRING("E_MI_MODULE_ID_VENC", "VenParaCfg", sizeof(g_u8VenParaCfgPath), g_u8VenParaCfgPath);
    _MI_VENC_WRAPPER_SetInternalDebugModParam();
}

static uint8 _MI_VENC_WRAPPER_CheckMheDisable(void)
{
    return 0;
}

static uint8 _MI_VENC_WRAPPER_CheckMfeDisable(void)
{
    return 0;
}

static int _MI_VENC_WRAPPER_Rbsp2Ebsp(char *u8NaluBuf, char *u8RbspSrc, int s32SrcLen)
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

static int _MI_VENC_WRAPPER_GenSeiNalu(char *pUserData, int s32Len, int s32Idx, char *pSeiData, E_VCODEC_TYPE eCodeType)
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
    for (i = s32TotalLen; i <= s32TotalLen + 15; i++)
    {
        if (s32Idx == 0)
        {
            pSeiData[i] = 0xaa;
        }
    }
    s32Offset   = s32TotalLen + 16;
    s32RenLen   = _MI_VENC_WRAPPER_Rbsp2Ebsp(&pSeiData[s32Offset], pUserData, s32Len);
    s32TotalLen = s32Offset + s32RenLen;

    pSeiData[s32TotalLen++] = 0x80;
    return s32TotalLen;
}

static int _MI_VENC_WRAPPER_PutUserData(DRV_VENC_CTX_S_t *pstCtx, void *pUserData, uint32 u32Size, E_VCODEC_TYPE eCodeType)
{
    int             s32Err;
    void *          pDst;
    ST_HAL_SEQ_PARAM *pstSeqParam = &pstCtx->stSeqParam;
    DRV_VENC_DEV_S_t * pstVencDev  = (DRV_VENC_DEV_S_t *)pstCtx->pDrvVencDev;

    if (pstVencDev == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("_PutUserData pstVencDev == NULL.\n");
        return -1;
    }
    if (pstSeqParam->s16UserDataCnt >= VENC_USER_DATA_MAX_CNT)
    {
        return -1;
    }
    if (pstSeqParam->stUserDataBuf.u32Size - pstSeqParam->s16UserDataSize < (u32Size / 2) * 2 + (u32Size >> 1) + 32)
    {
        HAL_VCODEC_COMMON_VenLogE("id %d user data no buffer\n", pstSeqParam->u8CtxId);
        return -1;
    }
    pDst   = pstSeqParam->stUserDataBuf.pVirtAddr + pstSeqParam->s16UserDataSize;
    s32Err = _MI_VENC_WRAPPER_GenSeiNalu(pUserData, u32Size, pstSeqParam->s16UserDataCnt, pDst, eCodeType);
    pstSeqParam->s16UserDataSize += s32Err;
    pstSeqParam->s16UserDataCnt++;
    return 0;
}

static int32 _MI_VENC_WRAPPER_UserData(DRV_VENC_CTX_S_t *pstCtx, E_VCODEC_TYPE eType, MI_VENC_IMPL_UserData_t *pVEncUserData)
{
    MHAL_COMMON_ErrCode_e eError      = 0;
    ST_HAL_SEQ_PARAM *    pstSeqParam = &pstCtx->stSeqParam;

    if (pstSeqParam->s16UserDataCnt >= VENC_USER_DATA_MAX_CNT)
    {
        HAL_VCODEC_COMMON_VenLogE("id %d Cnt:%d  overflow max (%d)\n", pstSeqParam->u8CtxId, pstSeqParam->s16UserDataCnt, VENC_USER_DATA_MAX_CNT);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    if (pVEncUserData->u32Len < 1 || pVEncUserData->u32Len > VENC_USER_DATA_MAX_LEN || pVEncUserData->pu8Data == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("id %d invalid input buffer:%p len:%d Range[1, 1024]\n", pstSeqParam->u8CtxId, pVEncUserData->pu8Data, pVEncUserData->u32Len);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    if (pstSeqParam->stUserDataBuf.pVirtAddr == NULL)
    {
        pstSeqParam->stUserDataBuf.u32Size = VENC_USER_DATA_BUF_SIZE;
        if (DRV_VENC50_COMMON_50AllocateBuf(pstCtx->pDrvVencDev, pstCtx->u8CtxId, &pstSeqParam->stUserDataBuf, NULL, "usrdata", 1) != E_CODEC_RET_SUCCESS)
        {
            HAL_VCODEC_COMMON_VenLogE("id %d alloc stUserData error.\n", pstSeqParam->u8CtxId);
            return E_MHAL_ERR_ILLEGAL_PARAM;
        }
        pstSeqParam->s16UserDataSize = 0;
        pstSeqParam->s16UserDataCnt  = 0;
    }
    if (_MI_VENC_WRAPPER_PutUserData(pstCtx, pVEncUserData->pu8Data, pVEncUserData->u32Len, eType) != 0)
    {
        HAL_VCODEC_COMMON_VenLogE("id %d _PutUserData error.\n", pstSeqParam->u8CtxId);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    return eError;
}

static uint32 _MI_VENC_WRAPPER_GetIfcSize(uint32 u32Width, uint32 u32Height, E_VENC_IFC_FILE eIfcFile)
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

static void _MI_VENC_WRAPPER_SetFrameMapInfoBuf(ST_HAL_SEQ_PARAM *pstSeqParam, MI_VENC_IMPL_MapInfoBuf_t *pstMapInfoBuf)
{
    const u16 au16IdxMapping[3] = {2, 3, 1};
    u8        i;

    for (i = 0; i < 3; i++)
    {
        ST_BLOCK_INFO_PARAM *pstBlockInfo = &pstSeqParam->stBlockInfoParam[au16IdxMapping[i]];

        if (pstBlockInfo->stInfoBuffer.u64PhyAddr != pstMapInfoBuf->phyAddr[i] || pstMapInfoBuf->u32Size[i] != pstBlockInfo->stInfoBuffer.u32Size)
        {
            pstSeqParam->stPartialUpdate.eBitFlag |= E_HAL_PART_UPDATE_DUMPBLOCK;
        }
        if (pstMapInfoBuf->phyAddr[i])
        {
            pstBlockInfo->bDumpEnable             = 1;
            pstBlockInfo->stInfoBuffer.u64PhyAddr = pstMapInfoBuf->phyAddr[i];
            pstBlockInfo->stInfoBuffer.u32Size    = pstMapInfoBuf->u32Size[i];
        }
        else
        {
            pstBlockInfo->bDumpEnable             = 0;
            pstBlockInfo->stInfoBuffer.u64PhyAddr = 0;
            pstBlockInfo->stInfoBuffer.u32Size    = 0;
        }
    }
}

static E_CODEC_RET _MI_VENC_WRAPPER_SetEncPicParam(DRV_VENC_CTX_S_t *pstCtx, ST_HAL_SEQ_PARAM *pstSeqParam, ST_HAL_FRAME_PARAM *pstFrameParam, MI_VENC_IMPL_InOutBuf_t *pstInOutBuf, u8 u8HskMode, u32 u32IsoLevel)
{
    ST_HAL_RES_PARAM *pstResParam = &pstSeqParam->stResParam;
    ST_VENC_BUF *    pstBuf;
    u64              u64InputPhyAddr;

    pstBuf            = &pstFrameParam->stInputBuf[0];
    pstBuf->u32Stride = pstInOutBuf->u32InputYUVBuf1Stride;
    u64InputPhyAddr   = pstInOutBuf->phyInputYUVBuf1 + pstResParam->u16CropX + pstResParam->u16CropY * pstBuf->u32Stride;
    if (pstSeqParam->stInputRing.eInputRingBufMode == E_INPUT_RING_BUFFER_UDMA || pstSeqParam->stInputRing.eInputRingBufMode == E_INPUT_RING_BUFFER_UDMA_REALTIME)
    {
        if ((pstBuf->u64PhyAddr && pstBuf->u64PhyAddr != u64InputPhyAddr) || (pstInOutBuf->phyInputYUVBuf1 & 0xf))
        {
            HAL_VCODEC_COMMON_VenLogE("udma ring mode can't change y payload buff phy %llx to phy %llx. dev %d, ctx %d\n", pstBuf->u64PhyAddr, pstInOutBuf->phyInputYUVBuf1, pstCtx->u8VenDevId, pstCtx->stSeqParam.u8CtxId);
            return E_CODEC_RET_FAIL;
        }
        if (pstBuf->u32Size && pstBuf->u32Size != pstInOutBuf->u32InputYUVBuf1Size)
        {
            HAL_VCODEC_COMMON_VenLogE("udma ring mode can't change y payload buff size %x to %x. dev %d, ctx %d\n", pstBuf->u32Size, pstInOutBuf->u32InputYUVBuf1Size, pstCtx->u8VenDevId, pstCtx->stSeqParam.u8CtxId);
            return E_CODEC_RET_FAIL;
        }
    }
    pstBuf->u64PhyAddr = u64InputPhyAddr;
    pstBuf->u32Size    = pstInOutBuf->u32InputYUVBuf1Size;

    pstBuf            = &pstFrameParam->stInputBuf[1];
    pstBuf->u32Stride = pstFrameParam->stInputBuf[0].u32Stride;
    u64InputPhyAddr   = pstInOutBuf->phyInputYUVBuf2 + pstResParam->u16CropX + pstResParam->u16CropY * pstBuf->u32Stride / 2;
    if (pstSeqParam->stInputRing.eInputRingBufMode == E_INPUT_RING_BUFFER_UDMA)
    {
        if ((pstBuf->u64PhyAddr && pstBuf->u64PhyAddr != u64InputPhyAddr) || (pstInOutBuf->phyInputYUVBuf2 & 0xf))
        {
            HAL_VCODEC_COMMON_VenLogE("udma ring mode can't change c payload buff phy %llx to phy %llx. dev %d, ctx %d\n", pstBuf->u64PhyAddr, pstInOutBuf->phyInputYUVBuf2, pstCtx->u8VenDevId, pstCtx->stSeqParam.u8CtxId);
            return E_CODEC_RET_FAIL;
        }
        if (pstBuf->u32Size && pstBuf->u32Size != pstInOutBuf->u32InputYUVBuf2Size)
        {
            HAL_VCODEC_COMMON_VenLogE("udma ring mode can't change c payload buff size %x to %x. dev %d, ctx %d\n", pstBuf->u32Size, pstInOutBuf->u32InputYUVBuf2Size, pstCtx->u8VenDevId, pstCtx->stSeqParam.u8CtxId);
            return E_CODEC_RET_FAIL;
        }
    }
    pstBuf->u64PhyAddr = u64InputPhyAddr;
    pstBuf->u32Size    = pstInOutBuf->u32InputYUVBuf2Size;

    if (pstSeqParam->eInputCompressMode == E_COMPRESS_MODE_IFC)
    {
        int i;

        for (i = 0; i < 2; i++)
        {
            pstBuf = &pstFrameParam->stInputCompressHeaderBuf[i];
            if (pstSeqParam->stInputRing.eInputRingBufMode == E_INPUT_RING_BUFFER_UDMA)
            {
                uint32 u32BufSize = _MI_VENC_WRAPPER_GetIfcSize(pstResParam->u16EncWidth, pstResParam->u16EncHeight, i + E_VENC_IFC_FILE_Y_HEADER);

                if ((pstBuf->u64PhyAddr && pstBuf->u64PhyAddr != pstInOutBuf->stInputCompressHeaderBuf[i].u64phyAddress) || (pstInOutBuf->stInputCompressHeaderBuf[i].u64phyAddress & 0xf))
                {
                    HAL_VCODEC_COMMON_VenLogE("udma ring mode can't change %s header buff phy %llx to phy %llx. dev %d, ctx %d\n", i == 0 ? "y" : "c", pstBuf->u64PhyAddr, pstInOutBuf->stInputCompressHeaderBuf[i].u64phyAddress, pstCtx->u8VenDevId, pstCtx->stSeqParam.u8CtxId);
                    return E_CODEC_RET_FAIL;
                }
                if (pstBuf->u32Size && pstBuf->u32Size != pstInOutBuf->stInputCompressHeaderBuf[i].u32Size)
                {
                    HAL_VCODEC_COMMON_VenLogE("udma ring mode can't change %s header buff size %x to %x. dev %d, ctx %d\n", i == 0 ? "y" : "c", pstBuf->u32Size, pstInOutBuf->stInputCompressHeaderBuf[i].u32Size, pstCtx->u8VenDevId, pstCtx->stSeqParam.u8CtxId);
                    return E_CODEC_RET_FAIL;
                }
                u32BufSize = u32BufSize / 2;
                if (pstInOutBuf->stInputCompressHeaderBuf[i].u32Size < VENC_ALIGN16(u32BufSize))
                {
                    HAL_VCODEC_COMMON_VenLogW("%s %d.ctx%d buf size %d<%d\n", VENC_FILE_NAME, 466, pstCtx->stSeqParam.u8CtxId, pstInOutBuf->stInputCompressHeaderBuf[i].u32Size, u32BufSize);
                }
            }
            pstBuf->u64PhyAddr = pstInOutBuf->stInputCompressHeaderBuf[i].u64phyAddress;
            pstBuf->pVirtAddr  = pstInOutBuf->stInputCompressHeaderBuf[i].pVirtualAddress;
            pstBuf->u32Size    = pstInOutBuf->stInputCompressHeaderBuf[i].u32Size;
        }
    }

    pstFrameParam->u16InputRingIdx      = pstInOutBuf->u16FrameIdx;
    pstFrameParam->u32GlobalSequenceNum = pstInOutBuf->u32GlobalSequenceNum;
    pstFrameParam->u32IsoLevel          = u32IsoLevel;
    pstFrameParam->u32ValidSensorCnt    = pstInOutBuf->u32ValidSensorCnt;
    if (pstFrameParam->u32ValidSensorCnt)
    {
        uint32 u32MaxSnrCnt = HAL_MATH_UintMin(sizeof(pstFrameParam->u32HistDelayIndex) / sizeof(pstFrameParam->u32HistDelayIndex[0]), sizeof(pstInOutBuf->u32HistDelayIndex) / sizeof(pstInOutBuf->u32HistDelayIndex[0]));

        if (pstInOutBuf->u32ValidSensorCnt > u32MaxSnrCnt)
        {
            HAL_VCODEC_COMMON_VenLogW("ctx%d ValidSnrCnt=%d > MaxSnrCnt=%d, force to u32MaxSnrCnt\n", pstCtx->u8CtxId, pstInOutBuf->u32ValidSensorCnt, u32MaxSnrCnt);
            pstInOutBuf->u32ValidSensorCnt   = u32MaxSnrCnt;
            pstFrameParam->u32ValidSensorCnt = u32MaxSnrCnt;
        }
        CamOsMemcpy(pstFrameParam->u32HistDelayIndex, pstInOutBuf->u32HistDelayIndex, pstInOutBuf->u32ValidSensorCnt * sizeof(pstInOutBuf->u32HistDelayIndex[0]));
    }

    if (pstInOutBuf->phyOutputBuf)
    {
        pstFrameParam->u8OutputEs = 1;
        if (pstCtx->eVencEngType != E_VCODEC_TYPE_ENC_AV1)
        {
            pstFrameParam->stOutputBuf.u64PhyAddr = pstInOutBuf->phyOutputBuf;
            pstFrameParam->stOutputBuf.pVirtAddr  = pstInOutBuf->pVirtOutputBuf;
            pstFrameParam->stOutputBuf.u32Size    = pstInOutBuf->u32OutputBufSize;
        }
        _MI_VENC_WRAPPER_SetFrameMapInfoBuf(pstSeqParam, &pstInOutBuf->stMapInfoBuf);
    }
    else
    {
        pstFrameParam->u8OutputEs = 0;
        CamOsMemset(&pstFrameParam->stOutputBuf, 0, sizeof(pstFrameParam->stOutputBuf));
    }

    if (pstInOutBuf->stOutputYuvBuf[0].u64phyAddress && pstInOutBuf->stOutputYuvBuf[1].u64phyAddress)
    {
        pstFrameParam->u8OutputYuv                   = 1;
        pstSeqParam->stScdnInfo.u64OutputBuffBaseY   = pstInOutBuf->stOutputYuvBuf[0].u64phyAddress;
        pstSeqParam->stScdnInfo.u64OutputBuffBaseC   = pstInOutBuf->stOutputYuvBuf[1].u64phyAddress;
        pstSeqParam->stScdnInfo.u32OutputBuffSizeY   = pstInOutBuf->stOutputYuvBuf[0].u32Size;
        pstSeqParam->stScdnInfo.u32OutputBuffSizeC   = pstInOutBuf->stOutputYuvBuf[1].u32Size;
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

    if (pstSeqParam->stRcParam.eRcMode == E_HAL_RC_MODE_UBR)
    {
        pstFrameParam->u32UbrPicTargetBits = pstInOutBuf->stUserRcFrame.u32PicTargetBits;
        pstFrameParam->u8UbrFrameQP        = pstInOutBuf->stUserRcFrame.u8FrameQP;
    }
    pstFrameParam->s8QpOffset = pstInOutBuf->s8QpOffset;

    pstFrameParam->u8ForceIFlag |= pstInOutBuf->bRequestI;
    pstFrameParam->u8ForceSkip             = pstInOutBuf->bForceSkip;
    pstFrameParam->u8QpmapEn               = pstInOutBuf->stCustomerMap.u8QpmapEn;
    pstFrameParam->u8ModeMapEn             = pstInOutBuf->stCustomerMap.u8ModeMapEn;
    pstFrameParam->u8SmatrtVcEn            = pstInOutBuf->stCustomerMap.u8SmatrtVcEn;
    pstFrameParam->u8AbsRoi                = pstInOutBuf->stCustomerMap.u8AbsRoi;
    pstFrameParam->u64CustomerMapPhyAddr[0] = pstInOutBuf->stCustomerMap.u64PhyAddr[0];
    pstFrameParam->u64CustomerMapPhyAddr[1] = pstInOutBuf->stCustomerMap.u64PhyAddr[1];
    if (pstFrameParam->u8QpmapEn || pstFrameParam->u8ModeMapEn)
    {
        int s32MbWidth = 0, s32MbHeight = 0;

        if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_AVC || pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_HEVC)
        {
            s32MbWidth  = ((uint32)pstResParam->u16EncWidth + 31) >> 5;
            s32MbHeight = ((uint32)pstResParam->u16EncHeight + 31) >> 5;
        }
        pstFrameParam->u32QpMapBlockCnt = s32MbWidth * s32MbHeight;
    }

    if ((pstSeqParam->stInputRing.eInputRingBufMode == E_INPUT_RING_BUFFER_UDMA || pstSeqParam->stInputRing.eInputRingBufMode == E_INPUT_RING_BUFFER_UDMA_REALTIME) && u8HskMode)
    {
        uint32 u32SafetySizeRes, u32SafetySizeBuf;

        u32SafetySizeRes                    = _MI_VENC_WRAPPER_GetIfcSize(1920, 64, E_VENC_IFC_FILE_Y);
        u32SafetySizeBuf                    = pstInOutBuf->u32InputYUVBuf1Size / 10;
        pstCtx->stFrameParam.u16YPayloadSafetySize = (VENC_MIN(u32SafetySizeRes, u32SafetySizeBuf) + 255) >> 8;
        if (pstSeqParam->eInputCompressMode == E_COMPRESS_MODE_IFC)
        {
            u32SafetySizeRes                    = _MI_VENC_WRAPPER_GetIfcSize(1920, 64, E_VENC_IFC_FILE_Y_HEADER);
            u32SafetySizeBuf                    = pstInOutBuf->stInputCompressHeaderBuf[0].u32Size / 10;
            pstCtx->stFrameParam.u16YHeaderSafetySize = (VENC_MIN(u32SafetySizeRes, u32SafetySizeBuf) + 255) >> 8;
            u32SafetySizeRes                    = _MI_VENC_WRAPPER_GetIfcSize(1920, 64, E_VENC_IFC_FILE_UV_HEADER);
            u32SafetySizeBuf                    = pstInOutBuf->stInputCompressHeaderBuf[1].u32Size / 10;
            pstCtx->stFrameParam.u16CHeaderSafetySize = (VENC_MIN(u32SafetySizeRes, u32SafetySizeBuf) + 255) >> 8;
        }
        else
        {
            pstCtx->stFrameParam.u16YHeaderSafetySize = 0;
            pstCtx->stFrameParam.u16CHeaderSafetySize = 0;
        }
    }
    if (pstCtx->u8OneEsRingEnable)
    {
        pstFrameParam->stBspEntryBuf     = pstSeqParam->stBspRingInfo[0].stEntryBuffer;
        pstCtx->stFrameParam.u8OneEsRingEnable = 1;
    }
    else
    {
        pstCtx->stFrameParam.u8OneEsRingEnable = 0;
    }
    if (pstFrameParam->u8OutputYuv)
    {
        pstCtx->stFrameParam.u32ScdnMode = g_u32ScdnMode;
        if (DRV_VENC_CTX_SetScdnConfig(pstCtx, pstSeqParam, pstFrameParam) != E_CODEC_RET_SUCCESS)
        {
            HAL_VCODEC_COMMON_VenLogE("[%s_%d]set scdn config failed\n", __FUNCTION__, 636);
            return E_CODEC_RET_FAIL;
        }
    }
    return E_CODEC_RET_SUCCESS;
}

static void _MI_VENC_WRAPPER_ForgetInputBuf(ST_HAL_FRAME_PARAM *pstFrameParam)
{
    CamOsMemset(pstFrameParam->stInputBuf, 0, sizeof(pstFrameParam->stInputBuf));
    CamOsMemset(pstFrameParam->stInputCompressHeaderBuf, 0, sizeof(pstFrameParam->stInputCompressHeaderBuf));
}

static int32 _MI_VENC_WRAPPER_SetBspRingBuffer(DRV_VENC_CTX_S_t *pstCtx, MI_VENC_IMPL_InternalBuf_t *pstVencBuf)
{
    ST_HAL_SEQ_PARAM *pstSeqParam = &pstCtx->stSeqParam;

    CamOsMemset(pstSeqParam->stBspRingBuf, 0, sizeof(pstSeqParam->stBspRingBuf));
    if (pstVencBuf->stOutputEsRringBuf.pVirtualAddress != NULL)
    {
        pstSeqParam->stBspRingBuf[0].pVirtAddr  = pstVencBuf->stOutputEsRringBuf.pVirtualAddress;
        pstSeqParam->stBspRingBuf[0].u64PhyAddr = pstVencBuf->stOutputEsRringBuf.u64phyAddress;
        pstSeqParam->stBspRingBuf[0].u32Size    = pstVencBuf->stOutputEsRringBuf.u32Size;
        pstCtx->u8OneEsRingEnable               = 1;
        if (pstVencBuf->stTmpOutputEsRringBuf.pVirtualAddress != NULL)
        {
            pstSeqParam->stBspRingBuf[1].pVirtAddr  = pstVencBuf->stTmpOutputEsRringBuf.pVirtualAddress;
            pstSeqParam->stBspRingBuf[1].u64PhyAddr = pstVencBuf->stTmpOutputEsRringBuf.u64phyAddress;
            pstSeqParam->stBspRingBuf[1].u32Size    = pstVencBuf->stTmpOutputEsRringBuf.u32Size;
        }
    }
    else
    {
        pstCtx->u8OneEsRingEnable = 0;
    }
    return 0;
}

static int32 _MI_VENC_WRAPPER_SetModuleParam(ST_DRV_VENC_MODULE_PARAM *pstCtxModuleParam)
{
    CamOsMemset(pstCtxModuleParam, 0, sizeof(ST_DRV_VENC_MODULE_PARAM));
    pstCtxModuleParam->u8CustAvcSps = g_u32CustAvcSps;
    return 0;
}

static int32 _MI_VENC_WRAPPER_SetCropInfo(ST_HAL_RES_PARAM *pstResParam, uint32 u32CropX, uint32 u32CropY, uint32 u32CropW, uint32 u32CropH)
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
    DRV_VENC_DEV_S_t *pstDrvVencDev;
    uint32         u32DevId = 0;

    pstDrvVencDev = DRV_VENC_DEV_GetDev(u32DevId);
    if (pstDrvVencDev == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s %d] dev is 0\n", VENC_FILE_NAME, 703);
        return E_CODEC_RET_FAIL;
    }
    DRV_VENC_RAMLOG_DeInit();
    DRV_VENC_DEV_ResourceFreeIrq(&pstDrvVencDev->stDrvVencEnv, pstDrvVencDev);
    DRV_VENC_DEV_ResourceDeInit(&pstDrvVencDev->stDrvVencEnv);
    DRV_VENC_DEV_ReleaseDev(u32DevId);
    DRV_VENC50_COMMON_MmaAttrParametersDeinit();
    HAL_VCODEC_COMMON_VenLogOut("%s:%d venc driver is removed.\n", VENC_FILE_NAME, 713);
    return E_CODEC_RET_SUCCESS;
}

MS_S32 MI_VENC_WRAPPER_DriverProbe(void)
{
    E_CODEC_RET    eRet;
    DRV_VENC_DEV_S_t *pstDrvVencDev;
    uint32         u32DevId = 0;
    void *         pstPlatformDevice;

    pstPlatformDevice = DrvVencOfFindCompatibleNode(NULL, NULL, "sgs,venc");
    if (!DrvVencOfDeviceIsAvailable(pstPlatformDevice))
    {
        HAL_VCODEC_COMMON_VenLogE("venc hardware device is unavailable\n");
        return -19;
    }
    pstDrvVencDev = DRV_VENC_DEV_AllocDev(u32DevId);
    if (pstDrvVencDev == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s %d] dev allocat fail\n", VENC_FILE_NAME, 738);
        goto PROBE_FAIL;
    }
    eRet = DRV_VENC_DEV_ResourceInit(pstPlatformDevice, &pstDrvVencDev->stDrvVencEnv, u32DevId);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s %d] dev[%d] fail\n", VENC_FILE_NAME, 744, u32DevId);
        goto RELEASE_RESOURCE;
    }
    eRet = DRV_VENC_DEV_ResourceRequestIrq(&pstDrvVencDev->stDrvVencEnv, DRV_VENC_TOP_RiscHostReciveMbx, pstDrvVencDev);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s %d] dev[%d] fail\n", VENC_FILE_NAME, 751, u32DevId);
        goto RELEASE_RESOURCE;
    }
    g_s32VenMemProbeAllcCnt = g_s32VenMemAllcReleaseCnt;
    DRV_VENC_RAMLOG_Init();
    DRV_VENC50_COMMON_MmaAttrParametersInit();
    HAL_VCODEC_COMMON_VenLogOut("%s:%d venc prob sucess.\n", VENC_FILE_NAME, 765);
    return E_CODEC_RET_SUCCESS;

RELEASE_RESOURCE:
    DRV_VENC_DEV_ResourceDeInit(&pstDrvVencDev->stDrvVencEnv);
    DRV_VENC_DEV_ReleaseDev(u32DevId);
PROBE_FAIL:
    HAL_VCODEC_COMMON_VenLogE("venc driver probe failed\n");
    return E_CODEC_RET_FAIL;
}

MS_S32 MI_VENC_WRAPPER_StreamOn(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_InternalBuf_t *pstParam)
{
    DRV_VENC_CTX_S_t * pstCtx      = (DRV_VENC_CTX_S_t *)pstInstHandle;
    ST_HAL_SEQ_PARAM *pstSeqParam = &pstCtx->stSeqParam;
    E_CODEC_RET     eRet;

    if (pstCtx->eInstStatus != E_DRV_INST_STATUS_CREATE)
    {
        HAL_VCODEC_COMMON_VenLogE("%s %d. ctx %u stream on again, status 0x%x\n", VENC_FILE_NAME, 783, pstSeqParam->u8CtxId, pstCtx->eInstStatus);
        return E_MHAL_ERR_BUSY;
    }
    _MI_VENC_WRAPPER_SetBspRingBuffer(pstCtx, pstParam);
    eRet = DRV_VENC_CTX_StreamOn(pstCtx);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        HAL_VCODEC_COMMON_VenLogE("%s %d. ctx %u stream on fail. codc 0x%x\n", VENC_FILE_NAME, 790, pstSeqParam->u8CtxId, pstCtx->eVencEngType);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    return 0;
}

MS_S32 MI_VENC_WRAPPER_StreamOff(MHAL_VENC_INST_HANDLE pstInstHandle)
{
    DRV_VENC_CTX_S_t *pstCtx        = (DRV_VENC_CTX_S_t *)pstInstHandle;
    DRV_VENC_DEV_S_t *pstDrvVencDev = (DRV_VENC_DEV_S_t *)pstCtx->pDrvVencDev;
    E_CODEC_RET    eRet;
    MS_S32         i;

    if (pstCtx->eInstStatus == E_DRV_INST_STATUS_BUSY && !pstDrvVencDev->u8ResetFlag)
    {
        HAL_VCODEC_COMMON_VenLogE("%s %d. stream off with inst busy\n", VENC_FILE_NAME, 805);
        return E_MHAL_ERR_BUSY;
    }
    eRet = DRV_VENC_CTX_StreamOff(pstCtx, pstDrvVencDev->u8ResetFlag);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        HAL_VCODEC_COMMON_VenLogE("%s %d. stream off fail. codc 0x%x\n", VENC_FILE_NAME, 810, pstCtx->eVencEngType);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    _MI_VENC_WRAPPER_ForgetInputBuf(&pstCtx->stFrameParam);
    for (i = 0; i < 3; i++)
    {
        CamOsMemset(&pstCtx->stCompInfo[i], 0, sizeof(ST_CTX_COMP_BUFF_INFO));
    }
    return 0;
}

MS_S32 MI_VENC_WRAPPER_SetResolution(MHAL_VENC_INST_HANDLE pstInstHandle, MI_U32 u32Width, MI_U32 u32Height, MI_SYS_PixelFormat_e eInputFormat)
{
    DRV_VENC_CTX_S_t * pstCtx      = (DRV_VENC_CTX_S_t *)pstInstHandle;
    ST_HAL_RES_PARAM *pstResParam = &pstCtx->stSeqParam.stResParam;
    uint8           u8MinEncBlockSize;
    DRV_VENC_DEV_S_t * pstDrvVencDev = (DRV_VENC_DEV_S_t *)pstCtx->pDrvVencDev;
    uint8           u8CodecIdx    = pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_AV1 ? 1 : 0;

    if (u32Width > pstDrvVencDev->u16MaxWidth[u8CodecIdx] || (uint64)u32Width * u32Height > pstDrvVencDev->u16MaxWidth[u8CodecIdx] * pstDrvVencDev->u16MaxHeight[u8CodecIdx]
        || u32Width < VENC_MIN_WIDTH || u32Height < VENC_MIN_HEIGHT)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s %d] width(%u) height(%u) out of range. codec is %d\n", VENC_FILE_NAME, 843, u32Width, u32Height, pstCtx->eVencEngType);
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

MS_S32 MI_VENC_WRAPPER_SetCompRatio(MHAL_VENC_INST_HANDLE pstInstHandle, MI_U32 u32YBuffRatio, MI_U32 u32UvBuffRatio)
{
    DRV_VENC_CTX_S_t *pstCtx      = (DRV_VENC_CTX_S_t *)pstInstHandle;
    ST_HAL_SEQ_PARAM *pstSeqParam = &pstCtx->stSeqParam;

    pstSeqParam->u8YBuffRatio  = u32YBuffRatio;
    pstSeqParam->u8UvBuffRatio = u32UvBuffRatio;
    return 0;
}

MS_S32 MI_VENC_WRAPPER_SetCrop(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_Rect_t *pstCropRect)
{
    DRV_VENC_CTX_S_t * pstCtx      = (DRV_VENC_CTX_S_t *)pstInstHandle;
    ST_HAL_SEQ_PARAM *pstSeqParam = &pstCtx->stSeqParam;

    if (pstSeqParam->eInputCompressMode == E_COMPRESS_MODE_IFC)
    {
        HAL_VCODEC_COMMON_VenLogE("open input ifc, can't support crop\n");
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    _MI_VENC_WRAPPER_SetCropInfo(&pstSeqParam->stResParam, pstCropRect->u32Left, pstCropRect->u32Top, pstCropRect->u32Width, pstCropRect->u32Height);
    _MI_VENC_WRAPPER_ForgetInputBuf(&pstCtx->stFrameParam);
    pstSeqParam->stPartialUpdate.eBitFlag |= E_HAL_PART_UPDATE_SEQ;
    return 0;
}

MS_S32 MI_VENC_WRAPPER_SetParamRef(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_ParamRef_t *pVEncRef)
{
    DRV_VENC_CTX_S_t * pstCtx      = (DRV_VENC_CTX_S_t *)pstInstHandle;
    ST_HAL_SEQ_PARAM *pstSeqParam = &pstCtx->stSeqParam;
    ST_HAL_DPB_RPS *  pstDpbRps   = &pstSeqParam->stDpbRps;
    ST_HAL_MFE_VUI *  pstVui   = NULL;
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
            HAL_VCODEC_COMMON_VenLogW("[%s %d]set IntraRefresh off\n", VENC_FILE_NAME, 930);
        }
        if (pVEncRef->bEnablePred == TRUE)
        {
            if (pVEncRef->u32Enhance == 1 && pVEncRef->u32Base == 1)
            {
                eRefLayerMode = E_HAL_GOP_LAYER_TWO;
                u8LtrEnable   = 0;
            }
            else if (pVEncRef->u32Enhance == 1 && pVEncRef->u32Base == 0)
            {
                HAL_VCODEC_COMMON_VenLogOut("[%s %d]new reference type all p ref p, not tsvc2!!!\n", VENC_FILE_NAME, 940);
                eRefLayerMode         = E_HAL_GOP_LAYER_NORMAL;
                u8LtrEnable           = 1;
                pVEncRef->bEnablePred = FALSE;
                pVEncRef->u32Base     = 0;
                pVEncRef->u32Enhance  = 0;
            }
            else if (pVEncRef->u32Enhance == 3 && pVEncRef->u32Base == 1)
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
        else
        {
            eRefLayerMode = E_HAL_GOP_LAYER_NORMAL;
            u8LtrEnable   = 1;
        }
    }

    if (pstSeqParam->eRefLayerMode != eRefLayerMode && !u8LtrEnable)
    {
        CamOsMemset(pstDpbRps, 0, sizeof(ST_HAL_DPB_RPS));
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
    if (pstSeqParam->u8CustAvcSps == 2)
    {
        pstVui                                                = &pstSeqParam->stMfeVui;
        pstVui->stBitRestric.u8MaxDecFrameBuffering = 1;
        pstCtx->stFrameParam.u8EncHeaderFlag                     = 1;
    }
    if (eRefLayerMode == E_HAL_GOP_LAYER_NORMAL && u8LtrEnable == 0)
    {
        pstDpbRps->stShortTermGopRefSet.s8GopSize                  = 1;
        pstDpbRps->stShortTermGopRefSet.stGopRefEntry[0].s8PocInGop  = 1;
        pstDpbRps->stShortTermGopRefSet.stGopRefEntry[0].s8RefPoc[0] = 0;
        pstDpbRps->stShortTermGopRefSet.stGopRefEntry[0].s8RefPoc[1] = 0;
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
    else if (eRefLayerMode == E_HAL_GOP_LAYER_THREE)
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
        if (pstSeqParam->u8CustAvcSps == 2)
        {
            pstVui->stBitRestric.u8MaxDecFrameBuffering = 2;
            pstCtx->stFrameParam.u8EncHeaderFlag                     = 1;
        }
    }
    else
    {
        if (pVEncRef->bEnablePred)
        {
            pstDpbRps->stLongTerm.u16LongTermPeriod   = pVEncRef->u32Enhance + 1;
            pstDpbRps->stLongTerm.u8LongTermRefUpdate = 1;
        }
        else
        {
            pstDpbRps->stLongTerm.u16LongTermPeriod   = pVEncRef->u32Enhance + 1;
            pstDpbRps->stLongTerm.u8LongTermRefUpdate = 0;
        }
        pstDpbRps->stShortTermGopRefSet.s8GopSize                  = 1;
        pstDpbRps->stShortTermGopRefSet.stGopRefEntry[0].s8PocInGop  = 1;
        pstDpbRps->stShortTermGopRefSet.stGopRefEntry[0].s8RefPoc[0] = 0;
        pstDpbRps->stShortTermGopRefSet.stGopRefEntry[0].s8RefPoc[1] = 0;
        if (pstSeqParam->u8CustAvcSps == 2)
        {
            pstVui->stBitRestric.u8MaxDecFrameBuffering = 2;
            pstCtx->stFrameParam.u8EncHeaderFlag                     = 1;
        }
    }
    pstSeqParam->u8RcChanged = 1;
    return 0;
}

MI_S32 MI_VENC_WRAPPER_SetParamRc(MHAL_VENC_INST_HANDLE pstInstHandle, HAL_VENC_COMMON_RcParam_t *pstMiRc)
{
    DRV_VENC_CTX_S_t * pstCtx      = (DRV_VENC_CTX_S_t *)pstInstHandle;
    ST_HAL_SEQ_PARAM *pstSeqParam = &pstCtx->stSeqParam;
    HAL_VENC_COMMON_RcParam_t * pstRcParam  = &pstSeqParam->stRcParam;

    if (CamOsMemcmp(pstRcParam, pstMiRc, sizeof(HAL_VENC_COMMON_RcParam_t)))
    {
        *pstRcParam              = *pstMiRc;
        pstSeqParam->u8RcChanged = 1;
    }
    return 0;
}

MI_S32 MI_VENC_WRAPPER_SetParamRcAdvance(MHAL_VENC_INST_HANDLE pstInstHandle, HAL_VENC_COMMON_RcParam_t *pVEncParamRcInfo)
{
    DRV_VENC_CTX_S_t * pstCtx       = (DRV_VENC_CTX_S_t *)pstInstHandle;
    ST_HAL_SEQ_PARAM *pstSeqParam  = &pstCtx->stSeqParam;
    HAL_VENC_COMMON_RcParam_t * pstHalRcParam = &pstSeqParam->stRcParam;

    *pstHalRcParam           = *pVEncParamRcInfo;
    pstSeqParam->u8RcChanged = 1;
    return 0;
}

MI_S32 MI_VENC_WRAPPER_SetRecRefRing(MHAL_VENC_INST_HANDLE pstInstHandle, MI_BOOL bRecRefRingEnable)
{
    DRV_VENC_CTX_S_t * pstCtx      = (DRV_VENC_CTX_S_t *)pstInstHandle;
    ST_HAL_SEQ_PARAM *pstSeqParam = &pstCtx->stSeqParam;

    pstSeqParam->u8RecRefRingEnable = bRecRefRingEnable;
    pstSeqParam->stPartialUpdate.eBitFlag |= E_HAL_PART_UPDATE_SEQ;
    return 0;
}

MI_S32 MI_VENC_WRAPPER_SetFrameConfig(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_FrameCfg_t *pstVEncFrameCfg)
{
    DRV_VENC_CTX_S_t *    pstCtx         = (DRV_VENC_CTX_S_t *)pstInstHandle;
    ST_HAL_FRM_THR_PARAM *pstFrmThrParam = &pstCtx->stSeqParam.stFrmThrParam;

    pstFrmThrParam->u32IFrmSizeThr = pstVEncFrameCfg->u32IFrmSizeThr;
    pstFrmThrParam->u32PFrmSizeThr = pstVEncFrameCfg->u32PFrmSizeThr;
    pstCtx->stSeqParam.stPartialUpdate.eBitFlag |= E_HAL_PART_UPDATE_SEQ;
    return 0;
}

MI_S32 MI_VENC_WRAPPER_SetUserData(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_UserData_t *pstVencUserData)
{
    DRV_VENC_CTX_S_t *pstCtx = (DRV_VENC_CTX_S_t *)pstInstHandle;

    return _MI_VENC_WRAPPER_UserData(pstCtx, pstCtx->eVencEngType, pstVencUserData);
}

MI_S32 MI_VENC_WRAPPER_SetBindNextInst(MHAL_VENC_INST_HANDLE pstInstHandle, MS_BOOL bBind, MHAL_VENC_INST_HANDLE phNextInst)
{
    return 0;
}

MI_S32 MI_VENC_WRAPPER_SetBindNextInst2(MHAL_VENC_INST_HANDLE pstInstHandle, MS_BOOL bBind, MI_VENC_DRVCFG_SetBindNextInst_t *pstSetBindNextInst)
{
    MHAL_COMMON_ErrCode_e eError          = 0;
    DRV_VENC_CTX_S_t *    pstCtx          = (DRV_VENC_CTX_S_t *)pstInstHandle;
    DRV_VENC_CTX_S_t *    pstNextCtx      = (DRV_VENC_CTX_S_t *)pstSetBindNextInst->phNextInst;
    ST_HAL_SEQ_PARAM *    pstSeqParam     = &pstCtx->stSeqParam;
    ST_HAL_SEQ_PARAM *    pstNextSeqParam = &pstNextCtx->stSeqParam;
    ST_HAL_RES_PARAM *    pstResParam     = &pstSeqParam->stResParam;

    if (pstNextCtx == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("NULL channel. id=%d\n", pstSeqParam->u8CtxId);
        eError = E_MHAL_ERR_NOT_SUPPORT;
        goto FAIL;
    }
    if (bBind)
    {
        pstCtx->pstNextCtx           = pstNextCtx;
        pstNextCtx->pstPrevCtx       = pstCtx;
        pstSeqParam->u8NextCtxId     = pstNextCtx->u8CtxId;
        pstNextSeqParam->u8PrevCtxId = pstSeqParam->u8CtxId;
        if (pstSetBindNextInst->eMiVencImplInputMod == E_MI_VENC_IMPL_INPUT_RELTIME)
        {
            pstSeqParam->u8GroupModeEn++;
            pstNextSeqParam->u8GroupModeEn++;
        }
        if (pstResParam->u16EncWidth != pstResParam->u16SourceWidth || pstResParam->u16EncHeight != pstResParam->u16SourceHeight)
        {
            HAL_VCODEC_COMMON_VenLogW("close crop in sub ring.ctx %d next bind %d\n", pstSeqParam->u8CtxId, pstNextCtx->u8CtxId);
            _MI_VENC_WRAPPER_SetCropInfo(pstResParam, 0, 0, pstResParam->u16SourceWidth, pstResParam->u16SourceHeight);
        }
    }
    else
    {
        pstCtx->pstNextCtx           = NULL;
        pstNextCtx->pstPrevCtx       = NULL;
        pstSeqParam->u8NextCtxId     = 0xff;
        pstNextSeqParam->u8PrevCtxId = 0xff;
        if (pstSetBindNextInst->eMiVencImplInputMod == E_MI_VENC_IMPL_INPUT_RELTIME)
        {
            pstSeqParam->u8GroupModeEn--;
            pstNextSeqParam->u8GroupModeEn--;
        }
    }
FAIL:
    return eError;
}

MS_S32 MI_VENC_WRAPPER_SetProfile(MHAL_VENC_INST_HANDLE pstInstHandle, MS_U32 u32Profile)
{
    E_AVC_PROFILE         eProfile;
    DRV_VENC_CTX_S_t *       pstCtx            = (DRV_VENC_CTX_S_t *)pstInstHandle;
    ST_HAL_SEQ_PARAM *      pstSeqParam       = &pstCtx->stSeqParam;
    ST_HAL_FRAME_PARAM *    pstFrameParam     = &pstCtx->stFrameParam;
    ST_HAL_PROFILE_FEATURE *pstProfileFeature = &pstSeqParam->stProfileFeature;

    if (u32Profile == 0)
    {
        eProfile = E_AVC_PROFILE_BP;
    }
    else if (u32Profile == 1)
    {
        eProfile = E_AVC_PROFILE_MP;
    }
    else if (u32Profile == 2)
    {
        eProfile = E_AVC_PROFILE_HP;
    }
    else
    {
        HAL_VCODEC_COMMON_VenLogW("%s %d.set avc profile %d error, use hp\n", VENC_FILE_NAME, 1211, u32Profile);
        eProfile = E_AVC_PROFILE_HP;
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
        pstFrameParam->u8EncHeaderFlag = 1;
        pstFrameParam->u8ForceIFlag    = 1;
        pstSeqParam->stPartialUpdate.eBitFlag |= E_HAL_PART_UPDATE_SEQ;
    }
    return 0;
}

MS_S32 MI_VENC_WRAPPER_SetDevClk(MS_U32 u32DevId, MS_U32 u32ClkRate, MS_U32 u32ClkIdx)
{
    DRV_VENC_DEV_S_t *pstDrvVencDev = DRV_VENC_DEV_GetDev(u32DevId);
    DRV_VENC_DEV_ResourceEnv_t *pstDrvVencEnv = &pstDrvVencDev->stDrvVencEnv;

    if (pstDrvVencDev == NULL || u32ClkRate == 0)
    {
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    if (u32ClkIdx == 0)
    {
        if (DRV_VENC_DEV_ResourceClkSet(pstDrvVencEnv, u32ClkIdx, u32ClkRate) != 0)
        {
            HAL_VCODEC_COMMON_VenLogE("dev[%d] error: set ven clk %d type %d failed\n", u32DevId, u32ClkRate, u32ClkIdx);
            return -1;
        }
    }
    return 0;
}

MS_S32 MI_VENC_WRAPPER_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *ppstDevHandle)
{
    DRV_VENC_DEV_S_t *pstDrvVencDev = DRV_VENC_DEV_GetDev(u32DevId);
    u32            i;
    ST_TOP_RISC_INIT_PARAM *pstInitParam;
    int32          s32MaxChnNum = g_stMiVencModParam.max_chn_num;

    if (pstDrvVencDev == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s %d] dev is 0]\n", VENC_FILE_NAME, 1309);
        return E_MHAL_ERR_INVALID_CHNID;
    }
    if (pstDrvVencDev->u8DevInited)
    {
        pstDrvVencDev->u8UserCnt++;
        *ppstDevHandle = pstDrvVencDev;
        return 0;
    }
    pstInitParam                      = &pstDrvVencDev->stInitParam;
    pstInitParam->u16GroupRegisterNum = VENC_GROUP_REGISTER_NUM;
    pstInitParam->u16ChnRegisterNum   = VENC_CHN_REGISTER_NUM;
    DRV_VENC_RC_GetRcTag(pstInitParam->s8TagInArm);
    for (i = 0; i < pstDrvVencDev->stDrvVencEnv.u8MaxClockNum; i++)
    {
        if (DRV_VENC_DEV_ResourceClkSet(&pstDrvVencDev->stDrvVencEnv, i, pstDrvVencDev->stDrvVencEnv.u32CurClockRate[i]) != 0)
        {
            HAL_VCODEC_COMMON_VenLogE("[%s %d] dev[%d] fail\n", VENC_FILE_NAME, 1339, u32DevId);
            return -1;
        }
    }
    if (DRV_VENC_DEV_ResourceClkOn(&pstDrvVencDev->stDrvVencEnv, 1) != 0)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s %d] dev[%d] fail\n", VENC_FILE_NAME, 1346, u32DevId);
        return -1;
    }
    if (s32MaxChnNum < 1 || s32MaxChnNum > VENC_CTX_MAX)
    {
        s32MaxChnNum = VENC_CTX_MAX;
    }
    if (DRV_VENC_DEV_DevInit(pstDrvVencDev, u32DevId, s32MaxChnNum) != E_CODEC_RET_SUCCESS)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s %d] dev[%d] fail\n", VENC_FILE_NAME, 1352, u32DevId);
        goto CLK_OFF;
    }
    if (DRV_VENC_DEV_Init(pstDrvVencDev) != E_CODEC_RET_SUCCESS)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s %d] dev[%d] init fail\n", VENC_FILE_NAME, 1358, u32DevId);
        DRV_VENC_DEV_Release(pstDrvVencDev);
        goto CLK_OFF;
    }
    pstDrvVencDev->u8DevInited = 1;
    pstDrvVencDev->u8UserCnt++;
    *ppstDevHandle = pstDrvVencDev;
    return 0;

CLK_OFF:
    DRV_VENC_DEV_ResourceClkOn(&pstDrvVencDev->stDrvVencEnv, 0);
    return E_MHAL_ERR_ILLEGAL_PARAM;
}

MS_S32 MI_VENC_WRAPPER_DestroyDevice(MHAL_VENC_DEV_HANDLE pstDevHandle)
{
    DRV_VENC_DEV_S_t *pstDrvVencDev = (DRV_VENC_DEV_S_t *)pstDevHandle;

    if (pstDrvVencDev == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s %d] dev null]\n", VENC_FILE_NAME, 1380);
        return E_MHAL_ERR_INVALID_CHNID;
    }
    pstDrvVencDev->u8UserCnt--;
    if (pstDrvVencDev->u8UserCnt == 0)
    {
        DRV_VENC_DEV_Release(pstDrvVencDev);
        pstDrvVencDev->u8DevInited = 0;
        if (DRV_VENC_DEV_ResourceClkOn(&pstDrvVencDev->stDrvVencEnv, 0) != 0)
        {
            HAL_VCODEC_COMMON_VenLogE("[%s %d] dev[%d] fail\n", VENC_FILE_NAME, 1391, pstDrvVencDev->u8DevId);
            return E_MHAL_ERR_SYS_NOTREADY;
        }
        if (g_s32VenMemAllcReleaseCnt != g_s32VenMemProbeAllcCnt)
        {
            HAL_VCODEC_COMMON_VenLogW("%s %d.err relase=%d, probet=%d\n", VENC_FILE_NAME, 1398, g_s32VenMemAllcReleaseCnt, g_s32VenMemProbeAllcCnt);
        }
    }
    return 0;
}

MS_S32 MI_VENC_WRAPPER_Suspend(MHAL_VENC_DEV_HANDLE pstDevHandle)
{
    DRV_VENC_DEV_S_t *pstDrvVencDev = (DRV_VENC_DEV_S_t *)pstDevHandle;

    pstDrvVencDev->u8TopRiscWrPtr = 0;
    if (DRV_VENC_TOP_RiscHostFwSuspend() != E_CODEC_RET_SUCCESS)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s %d] dev[%d] fail\n", VENC_FILE_NAME, 1419, pstDrvVencDev->u8DevId);
        return E_MHAL_ERR_SYS_NOTREADY;
    }
    DRV_VENC_DEV_GpCtrlDeInit(pstDrvVencDev);
    DRV_VENC_RAMLOG_UnRegist(pstDrvVencDev);
    if (DRV_VENC_DEV_ResourceClkOn(&pstDrvVencDev->stDrvVencEnv, 0) != 0)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s %d] dev[%d] fail\n", VENC_FILE_NAME, 1428, pstDrvVencDev->u8DevId);
        return E_MHAL_ERR_SYS_NOTREADY;
    }
    return 0;
}

void MI_VENC_WRAPPER_ResetFwFirmwave(MHAL_VENC_DEV_HANDLE pstDevHandle)
{
}

MS_S32 MI_VENC_WRAPPER_Resume(MHAL_VENC_DEV_HANDLE pstDevHandle)
{
    DRV_VENC_DEV_S_t *pstDrvVencDev = (DRV_VENC_DEV_S_t *)pstDevHandle;

    if (DRV_VENC_DEV_ResourceClkOn(&pstDrvVencDev->stDrvVencEnv, 1) != 0)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s %d] dev[%d] fail\n", VENC_FILE_NAME, 1454, pstDrvVencDev->u8DevId);
        return E_MHAL_ERR_SYS_NOTREADY;
    }
    DRV_VENC_RAMLOG_Regist(pstDrvVencDev);
    if (DRV_VENC_DEV_GpCtrlInit(pstDrvVencDev) != E_CODEC_RET_SUCCESS || DRV_VENC_TOP_RiscHostFwInit(pstDrvVencDev, 1) != E_CODEC_RET_SUCCESS)
    {
        HAL_VCODEC_COMMON_VenLogE("dev[%d] resume fail\n", pstDrvVencDev->u8DevId);
        return E_MHAL_ERR_SYS_NOTREADY;
    }
    return 0;
}

MS_S32 MI_VENC_WRAPPER_SetDevMmaCb(MS_U32 u32DevId, MI_VENC_DRVCFG_DevConfig_t *pstDevCfg)
{
    DRV_VENC_DEV_S_t *pstVencDev = DRV_VENC_DEV_GetDev(u32DevId);

    if (pstVencDev == NULL)
    {
        return E_MHAL_ERR_INVALID_CHNID;
    }
    if (pstDevCfg->Map == NULL || pstDevCfg->Unmap == NULL || pstDevCfg->AllocMma == NULL || pstDevCfg->FreeMma == NULL || pstDevCfg->Flush == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("MMA cb func is 0\n");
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

MS_S32 MI_VENC_WRAPPER_SetRgnSize(MS_U32 u32DevId, MS_U32 u32RgnBufSize)
{
    DRV_VENC_DEV_S_t *      pstVencDev   = DRV_VENC_DEV_GetDev(u32DevId);
    ST_TOP_RISC_INIT_PARAM *pstInitParam = &pstVencDev->stInitParam;

    if (pstVencDev == NULL)
    {
        return E_MHAL_ERR_INVALID_CHNID;
    }
    if (pstVencDev->u8DevInited)
    {
        return 0;
    }
    pstInitParam->u32RgnBufSize = (u32RgnBufSize + 63) & ~63;
    return 0;
}

MS_S32 MI_VENC_WRAPPER_SetVui(MHAL_VENC_INST_HANDLE pstInstHandle, void *pstParam)
{
    DRV_VENC_CTX_S_t * pstCtx      = (DRV_VENC_CTX_S_t *)pstInstHandle;
    ST_HAL_SEQ_PARAM *pstSeqParam = &pstCtx->stSeqParam;

    if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_AVC)
    {
        ST_HAL_MFE_VUI *          pstMfeVui  = &pstSeqParam->stMfeVui;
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
        HAL_VENC_EXTEND_SYNTAX_MheVui_t *          pstMheVui  = &pstSeqParam->stMheVui;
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

MS_S32 MI_VENC_WRAPPER_SetParamDeflicker(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_DeBreathCfg_t *pstVencDeflicker)
{
    DRV_VENC_CTX_S_t *          pstCtx               = (DRV_VENC_CTX_S_t *)pstInstHandle;
    ST_HAL_SEQ_PARAM *         pstSeqParam          = &pstCtx->stSeqParam;
    HAL_VENC_COMMON_DeflickerSeqParam_t *pstDeflickerSeqParam = &pstSeqParam->stDeflickerSeqParam;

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

MS_S32 MI_VENC_WRAPPER_SetDevIsrCb(MHAL_VENC_DEV_HANDLE pstDevHandle, void *funcIsrCb)
{
    DRV_VENC_DEV_S_t *pstVencDev = (DRV_VENC_DEV_S_t *)pstDevHandle;

    if (pstVencDev)
    {
        pstVencDev->pIsrCB = funcIsrCb;
    }
    return 0;
}

MS_S32 MI_VENC_WRAPPER_SetDevMaxRes(MS_U32 u32DevId, MI_VENC_IMPL_Dev_e eType, MS_U32 u32MaxWidth, MS_U32 u32MaxHeight)
{
    uint32         u32MaxVencWidthDefault = 0, u32MaxVencHeightDefault = 0;
    uint8          u8ResIdx;
    DRV_VENC_DEV_S_t *pstVencDev = DRV_VENC_DEV_GetDev(u32DevId);

    if (pstVencDev == NULL)
    {
        return E_MHAL_ERR_INVALID_CHNID;
    }
    if (pstVencDev->u8DevInited)
    {
        HAL_VCODEC_COMMON_VenLogW("not support set E_MHAL_VENC_MAX_ENCODE_RESOLUTION,set before createdev\n");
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
        HAL_VCODEC_COMMON_VenLogW("unknown codec type %d, set to 26x\n", eType);
        u8ResIdx = 0;
    }
    if (u32MaxWidth <= u32MaxVencWidthDefault && (uint64)u32MaxWidth * u32MaxHeight <= u32MaxVencWidthDefault * u32MaxVencWidthDefault)
    {
        pstVencDev->u16MaxWidth[u8ResIdx]  = u32MaxWidth;
        pstVencDev->u16MaxHeight[u8ResIdx] = u32MaxHeight;
    }
    else
    {
        HAL_VCODEC_COMMON_VenLogW("illegal w&h (%d %d). use default(%d %d)\n", u32MaxWidth, u32MaxHeight, u32MaxVencWidthDefault, u32MaxVencHeightDefault);
        pstVencDev->u16MaxWidth[u8ResIdx]  = u32MaxVencWidthDefault;
        pstVencDev->u16MaxHeight[u8ResIdx] = u32MaxVencHeightDefault;
    }
    return 0;
}

MS_S32 MI_VENC_WRAPPER_DevPreReset(MHAL_VENC_DEV_HANDLE pstDevHandle, MI_VENC_IMPL_PreResetResult_e *pePreResetResult)
{
    DRV_VENC_DEV_S_t *pstVencDev = (DRV_VENC_DEV_S_t *)pstDevHandle;

    *pePreResetResult       = E_MI_VENC_IMPL_PRE_RESET_SUCCEED;
    pstVencDev->u8ResetFlag = 1;
    DRV_VENC_TOP_RiscHostFwDeInit();
    DRV_VENC_DEV_GpCtrlDeInit(pstVencDev);
    if (DRV_VENC_DEV_ResourceClkOn(&pstVencDev->stDrvVencEnv, 0) != 0)
    {
        HAL_VCODEC_COMMON_VenLogW("[%s %d] dev[%d] preset clk fail\n", VENC_FILE_NAME, 1745, pstVencDev->u8DevId);
        *pePreResetResult = E_MI_VENC_IMPL_PRE_RESET_FAIL;
    }
    return 0;
}

MS_S32 MI_VENC_WRAPPER_DevReset(MHAL_VENC_DEV_HANDLE pstDevHandle, MI_VENC_IMPL_Reset_t *pstReset)
{
    DRV_VENC_DEV_S_t *          pstVencDev    = (DRV_VENC_DEV_S_t *)pstDevHandle;
    MI_VENC_IMPL_ResetResult_e *peResetResult = &pstReset->eResetResult;

    if (pstReset->u8ForceTimeout)
    {
        DRV_VENC_DEV_TrigHwTimeOut(pstVencDev);
        *peResetResult = DRV_VENC_DEV_FlushAllTask(pstVencDev) == E_CODEC_RET_SUCCESS ? E_MI_VENC_IMPL_RESET_SMALL_SUCCEED : E_MI_VENC_IMPL_RESET_FAIL;
        return 0;
    }
    if (!pstVencDev->u8ResetFlag)
    {
        *peResetResult = E_MI_VENC_IMPL_RESET_FAIL;
        HAL_VCODEC_COMMON_VenLogW("[%s %d] dev reset without pre reset\n", VENC_FILE_NAME, 1770);
        return E_CODEC_RET_FAIL;
    }
    if (DRV_VENC_DEV_ResourceClkOn(&pstVencDev->stDrvVencEnv, 1) != 0)
    {
        HAL_VCODEC_COMMON_VenLogW("[%s %d] dev clk on fail\n", VENC_FILE_NAME, 1775);
        *peResetResult = E_MI_VENC_IMPL_RESET_FAIL;
        return E_MHAL_ERR_SYS_NOTREADY;
    }
    DRV_VENC_RAMLOG_UnRegist(pstVencDev);
    DRV_VENC_RAMLOG_DumplogDeInit();
    CamOsMemset(pstVencDev->stCommonBuf.pVirtAddr, 0, pstVencDev->stCommonBuf.u32Size);
    VENC_FLUSH(pstVencDev->stVencMmaCb.Flush, pstVencDev->stCommonBuf.pVirtAddr, pstVencDev->stCommonBuf.u32Size);
    DRV_VENC_RAMLOG_Regist(pstVencDev);
    DRV_VENC_RAMLOG_DumplogInit(pstVencDev, &pstVencDev->stInitParam.stTopRiscDumpLogBuf);
    if (DRV_VENC_DEV_Init(pstVencDev) != E_CODEC_RET_SUCCESS)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s %d] dev[%d] init fail\n", VENC_FILE_NAME, 1783, pstVencDev->u8DevId);
        *peResetResult = E_MI_VENC_IMPL_RESET_FAIL;
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    *peResetResult          = E_MI_VENC_IMPL_RESET_SUCCEED;
    pstVencDev->u8ResetFlag = 0;
    return 0;
}

MS_S32 MI_VENC_WRAPPER_GetDevCmdqBufLen(MS_U32 *pu32CmdqBufLen)
{
    *pu32CmdqBufLen = VENC_CMDQ_BUF_LEN;
    return 0;
}

MS_S32 MI_VENC_WRAPPER_GetEncTask(MHAL_VENC_INST_HANDLE pstInstHandle, void *pstTaskInfo)
{
    DRV_VENC_CTX_S_t *   pstCtx = (DRV_VENC_CTX_S_t *)pstInstHandle;
    DRV_VENC_CTX_Task_t *pstTask;

    pstTask = DRV_VENC_CTX_QueryUnusedEncTask(pstCtx);
    if (pstTask == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s_%d]QueryUnusedEncTask fail\n", __FUNCTION__, 1830);
        return E_CODEC_RET_FAIL;
    }
    pstCtx->stFrameParam.u8TaskIdx = pstTask->u32TaskIdx;
    DRV_VENC_CTX_InitEncTask(pstCtx, pstTask, pstTaskInfo);
    return 0;
}

MS_S32 MI_VENC_WRAPPER_GetRgnBufAddr(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_Buffer_t *pstBuf)
{
    DRV_VENC_CTX_S_t *   pstCtx        = (DRV_VENC_CTX_S_t *)pstInstHandle;
    DRV_VENC_CTX_Task_t *pstTask       = &pstCtx->stTaskQueue[pstCtx->stFrameParam.u8TaskIdx];

    if (pstTask == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("enc task is NULL! \n");
        return E_CODEC_RET_FAIL;
    }
    pstBuf->pVirtualAddress = pstTask->stRgnBuf.pVirtAddr;
    pstBuf->u64phyAddress   = pstTask->stRgnBuf.u64PhyAddr;
    pstBuf->u32Size         = pstTask->stRgnBuf.u32Size;
    CamOsMemcpy(&pstCtx->stFrameParam.stRgnBuf, &pstTask->stRgnBuf, sizeof(ST_VENC_BUF));
    return 0;
}

static E_CODEC_RET _MI_VENC_WRAPPER_GetMapBuf(DRV_VENC_CTX_S_t *pstCtx)
{
    E_CODEC_RET                         eRet         = E_CODEC_RET_FAIL;
    DRV_VENC_DEV_S_t *                  pstVencDev   = (DRV_VENC_DEV_S_t *)pstCtx->pDrvVencDev;
    ST_HAL_SEQ_PARAM *                  pstSeqParam  = &pstCtx->stSeqParam;
    DRV_VENC50_COMMON_MiuProtectAttr_t *pstAttr      = DRV_VENC50_COMMON_MmaGetStVencMiuProtectAttr();
    ST_TOP_RISC_INIT_PARAM *            pstInitParam = &pstVencDev->stInitParam;

    if (pstSeqParam->u8CtxId < pstAttr->u32VencMaxMiuProtectChn)
    {
        pstSeqParam->stRegMapBuf.pVirtAddr  = pstInitParam->stRegBuf.pVirtAddr + pstSeqParam->u8CtxId * (pstInitParam->u32RgnBufSize + VENC_REGMAP_BASE_SIZE) * 2;
        pstSeqParam->stRegMapBuf.u64PhyAddr = pstInitParam->stRegBuf.u64PhyAddr + pstSeqParam->u8CtxId * (pstInitParam->u32RgnBufSize + VENC_REGMAP_BASE_SIZE) * 2;
        pstSeqParam->stRegMapBuf.u32Size    = (pstInitParam->u32RgnBufSize + VENC_REGMAP_BASE_SIZE) * 2;

        pstSeqParam->stDumpRegMapBuf.pVirtAddr  = pstInitParam->stDumpRegBuf.pVirtAddr + pstSeqParam->u8CtxId * VENC_DUMP_REG_SIZE;
        pstSeqParam->stDumpRegMapBuf.u64PhyAddr = pstInitParam->stDumpRegBuf.u64PhyAddr + pstSeqParam->u8CtxId * VENC_DUMP_REG_SIZE;
        pstSeqParam->stDumpRegMapBuf.u32Size    = VENC_DUMP_REG_SIZE;

        pstSeqParam->stFrameDumpMapBuf.pVirtAddr  = pstInitParam->stFrameDumpBuf.pVirtAddr + pstSeqParam->u8CtxId * VENC_FRAME_DUMP_SIZE;
        pstSeqParam->stFrameDumpMapBuf.u64PhyAddr = pstInitParam->stFrameDumpBuf.u64PhyAddr + pstSeqParam->u8CtxId * VENC_FRAME_DUMP_SIZE;
        pstSeqParam->stFrameDumpMapBuf.u32Size    = VENC_FRAME_DUMP_SIZE;

        pstSeqParam->stTopRiscDumpRegBuf.pVirtAddr  = pstInitParam->stTopRiscDumpRegBuf.pVirtAddr + pstSeqParam->u8CtxId * VENC_DUMP_REG_SIZE;
        pstSeqParam->stTopRiscDumpRegBuf.u64PhyAddr = pstInitParam->stTopRiscDumpRegBuf.u64PhyAddr + pstSeqParam->u8CtxId * VENC_DUMP_REG_SIZE;
        pstSeqParam->stTopRiscDumpRegBuf.u32Size    = VENC_DUMP_REG_SIZE;

        pstSeqParam->stTopRiscCtxWorkBuf.pVirtAddr  = pstInitParam->stTopRiscWorkBuf.pVirtAddr + VENC_RISC_COMMON_SIZE + pstSeqParam->u8CtxId * pstInitParam->u32WorkBufSizePerChn;
        pstSeqParam->stTopRiscCtxWorkBuf.u64PhyAddr = pstInitParam->stTopRiscWorkBuf.u64PhyAddr + VENC_RISC_COMMON_SIZE + pstSeqParam->u8CtxId * pstInitParam->u32WorkBufSizePerChn;
        pstSeqParam->stTopRiscCtxWorkBuf.u32Size    = pstInitParam->u32WorkBufSizePerChn;
        eRet                                        = E_CODEC_RET_SUCCESS;
    }
    else
    {
        HAL_VCODEC_COMMON_VenLogE("%s %d. dev%d ctx%d get reg_map_mm without protect, pls check max_chn_num:%d in json\n", VENC_FILE_NAME, 1900, pstCtx->u8VenDevId, pstCtx->u8CtxId, pstAttr->u32VencMaxMiuProtectChn);
    }
    return eRet;
}

MS_S32 MI_VENC_WRAPPER_CreateInstance(MHAL_VENC_DEV_HANDLE pstDevHandle, MHAL_VENC_INST_HANDLE *ppstInstHandle, MI_VENC_IMPL_Dev_e eCodecType, MI_U32 u32InstId)
{
    MHAL_COMMON_ErrCode_e    eErrCode;
    DRV_VENC_DEV_S_t *   pstDrvVencDev = (DRV_VENC_DEV_S_t *)pstDevHandle;
    E_VCODEC_TYPE     eVencEngType;
    DRV_VENC_CTX_S_t *   pstCtx = NULL;
    ST_TOP_RISC_INIT_PARAM * pstInitParam = &pstDrvVencDev->stInitParam;
    ST_DRV_VENC_MODULE_PARAM stCtxModuleParam;

    if (pstDrvVencDev == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s_%d]pstDrvVencDev is 0\n", __FUNCTION__, 1918);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    if (u32InstId >= VENC_CTX_MAX || pstDrvVencDev->pContext[u32InstId] != NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("ctx %u is out of range or in use\n", u32InstId);
        return E_MHAL_ERR_INVALID_CHNID;
    }
    switch (eCodecType)
    {
        case E_MI_VENC_IMPL_DEV_H265:
            if (_MI_VENC_WRAPPER_CheckMfeDisable() == 1)
            {
                HAL_VCODEC_COMMON_VenLogE("%s:%d not support 265.\n", VENC_FILE_NAME, 2796);
                return E_MHAL_ERR_NOT_SUPPORT;
            }
            eVencEngType = E_VCODEC_TYPE_ENC_HEVC;
            break;
        case E_MI_VENC_IMPL_DEV_H264:
            if (_MI_VENC_WRAPPER_CheckMheDisable() == 1)
            {
                HAL_VCODEC_COMMON_VenLogE("%s:%d not support 264.\n", VENC_FILE_NAME, 2806);
                return E_MHAL_ERR_NOT_SUPPORT;
            }
            eVencEngType = E_VCODEC_TYPE_ENC_AVC;
            break;
        case E_MI_VENC_IMPL_DEV_AV1:
            HAL_VCODEC_COMMON_VenLogE("%s:%d not support av1.\n", VENC_FILE_NAME, 1949);
            return E_MHAL_ERR_NOT_SUPPORT;
        default:
            HAL_VCODEC_COMMON_VenLogE("[%s_%d] Unkonw eCodecType 0x%x\n", __FUNCTION__, 1965, eCodecType);
            eErrCode = E_MHAL_ERR_ILLEGAL_PARAM;
            goto CREATE_FAIL;
    }
    _MI_VENC_WRAPPER_SetModuleParam(&stCtxModuleParam);
    if (DRV_VENC_CTX_Acquire(&pstCtx, eVencEngType, &stCtxModuleParam) != E_CODEC_RET_SUCCESS)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s_%d]MheCtxAcquire fail\n", __FUNCTION__, 1974);
        eErrCode = E_MHAL_ERR_INVALID_CHNID;
        goto CREATE_FAIL;
    }
    DRV_VENC_CTX_SetWatchDogParam(pstCtx, g_stMiVencModParam.s32VenWatchdogMode);
    pstCtx->stSeqParam.u8PrevCtxId                      = 0xff;
    pstCtx->stSeqParam.u8NextCtxId                      = 0xff;
    pstCtx->stSeqParam.u8CtxId = u32InstId;
    pstCtx->u8CtxId            = u32InstId;
    pstCtx->u8VenDevId                      = pstDrvVencDev->u8DevId;
    pstCtx->stSeqParam.stEntropyBuf1        = pstInitParam->stEntropyBuf1;
    pstCtx->stSeqParam.stTraceBuf           = pstInitParam->stTraceBuf;
    pstCtx->stSeqParam.u16GroupRegisterNum  = pstInitParam->u16GroupRegisterNum;
    pstCtx->stSeqParam.u16ChnRegisterNum    = pstInitParam->u16ChnRegisterNum;
    pstCtx->pDrvVencDev                     = pstDrvVencDev;
    pstCtx->stSeqParam.funcFlushCacheCb     = pstDrvVencDev->stVencMmaCb.Flush;
    pstCtx->stSeqParam.u16MaxFrameSizeRatio = g_u16MaxFrameSizeRatio;
    if (DRV_VENC_CTX_AllocInstMixBuf(pstCtx, &pstCtx->stSeqParam, &pstCtx->stFrameParam) != E_CODEC_RET_SUCCESS)
    {
        eErrCode = E_MHAL_ERR_ILLEGAL_PARAM;
        goto CREATE_FAIL;
    }
    if (_MI_VENC_WRAPPER_GetMapBuf(pstCtx) != E_CODEC_RET_SUCCESS)
    {
        HAL_VCODEC_COMMON_VenLogE("%s %d. split reg map buffer fail\n", VENC_FILE_NAME, 2012);
        eErrCode = E_MHAL_ERR_ILLEGAL_PARAM;
        goto CREATE_FAIL;
    }
    CamOsMutexLock(&pstDrvVencDev->stDevUserMutex);
    pstDrvVencDev->pContext[pstCtx->u8CtxId] = pstCtx;
    pstDrvVencDev->u8ContextCnt++;
    CamOsMutexUnlock(&pstDrvVencDev->stDevUserMutex);
    *ppstInstHandle = pstCtx;
    return 0;

CREATE_FAIL:
    if (pstCtx != NULL)
    {
        DRV_VENC_CTX_Release(pstCtx);
    }
    return eErrCode;
}

MS_S32 MI_VENC_WRAPPER_DestoryInstance(MHAL_VENC_INST_HANDLE pstInstHandle)
{
    DRV_VENC_CTX_S_t *pstCtx = (DRV_VENC_CTX_S_t *)pstInstHandle;
    DRV_VENC_DEV_S_t *pstDrvVencDev;
    uint8             u8CtxId;

    if (pstCtx == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s_%d]destory instance, ctx = 0\n", __FUNCTION__, 2042);
        return E_MHAL_ERR_INVALID_CHNID;
    }
    if (pstCtx->eInstStatus != E_DRV_INST_STATUS_CREATE)
    {
        HAL_VCODEC_COMMON_VenLogW("%s:%d Force StreamOff u8CtxId=%d state:%d invalid\n", VENC_FILE_NAME, 2048, pstCtx->stSeqParam.u8CtxId, pstCtx->eInstStatus);
        MI_VENC_WRAPPER_StreamOff(pstCtx);
    }
    pstDrvVencDev = (DRV_VENC_DEV_S_t *)pstCtx->pDrvVencDev;
    u8CtxId       = pstCtx->stSeqParam.u8CtxId;
    if (pstDrvVencDev == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s_%d]destory instance vencdev = 0, id = %d\n", __FUNCTION__, 2055, u8CtxId);
        return E_MHAL_ERR_INVALID_CHNID;
    }
    CamOsMutexLock(&pstDrvVencDev->stDevUserMutex);
    pstDrvVencDev->pContext[u8CtxId] = NULL;
    pstDrvVencDev->u8ContextCnt--;
    DRV_VENC_CTX_Release(pstCtx);
    CamOsMutexUnlock(&pstDrvVencDev->stDevUserMutex);
    return 0;
}

MS_S32 MI_VENC_WRAPPER_SetIntraRefresh(MHAL_VENC_INST_HANDLE pstInstHandle, HAL_VENC_COMMON_IntraRefresh_t *pstVEncIntraRefreshCfg)
{
    DRV_VENC_CTX_S_t *     pstCtx          = (DRV_VENC_CTX_S_t *)pstInstHandle;
    HAL_VENC_COMMON_IntraRefresh_t *pstIntraRefresh = &pstCtx->stSeqParam.stIntraRefresh;

    if (pstIntraRefresh->u8IntraRefreshSeqEn != pstVEncIntraRefreshCfg->u8IntraRefreshSeqEn || pstIntraRefresh->u8IntraRefreshLineNum != pstVEncIntraRefreshCfg->u8IntraRefreshLineNum)
    {
        *pstIntraRefresh = *pstVEncIntraRefreshCfg;
    }
    return 0;
}

MS_S32 MI_VENC_WRAPPER_SetDblk(MHAL_VENC_INST_HANDLE pstInstHandle, void *pstParam)
{
    DRV_VENC_CTX_S_t *  pstCtx       = (DRV_VENC_CTX_S_t *)pstInstHandle;
    ST_HAL_SEQ_PARAM * pstSeqParam  = &pstCtx->stSeqParam;
    ST_HAL_DBLK_PARAM *pstDblkParam = &pstSeqParam->stDblkParam;

    if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_AVC)
    {
        MI_VENC_ParamH264Dblk_t *pstH264Dblk = (MI_VENC_ParamH264Dblk_t *)pstParam;

        pstDblkParam->u8DblkFilterIdc   = pstH264Dblk->disable_deblocking_filter_idc;
        pstDblkParam->s8AlphaOffsetDiv2 = pstH264Dblk->slice_alpha_c0_offset_div2;
        pstDblkParam->s8BetaOffsetDiv2  = pstH264Dblk->slice_beta_offset_div2;
    }
    else if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_HEVC)
    {
        MI_VENC_ParamH265Dblk_t *pstH265Dblk               = (MI_VENC_ParamH265Dblk_t *)pstParam;
        uint8                    u8LfCrossSliceBoundaryEnable = pstH265Dblk->disable_deblocking_filter_idc ? 0 : 1;

        pstDblkParam->u8DisableDblk               = pstH265Dblk->disable_deblocking_filter_idc;
        pstDblkParam->u8LfCrossSliceBoundaryEnable = u8LfCrossSliceBoundaryEnable;
        pstDblkParam->s8AlphaOffsetDiv2           = pstH265Dblk->slice_tc_offset_div2;
        pstDblkParam->s8BetaOffsetDiv2            = pstH265Dblk->slice_beta_offset_div2;
    }
    pstSeqParam->u8RcChanged             = 1;
    pstCtx->stFrameParam.u8EncHeaderFlag = 1;
    pstCtx->stFrameParam.u8ForceIFlag    = 1;
    return 0;
}

MS_S32 MI_VENC_WRAPPER_SetSplitCtl(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_ParamSplit_t *pstSliceSplit)
{
    DRV_VENC_CTX_S_t * pstCtx        = (DRV_VENC_CTX_S_t *)pstInstHandle;
    ST_HAL_SEQ_PARAM *pstSeqParam   = &pstCtx->stSeqParam;
    ST_MULIT_SLICE * pstMultiSlice = &pstSeqParam->stMulitSlice;

    if (pstCtx->eVencEngType != E_VCODEC_TYPE_ENC_AV1)
    {
        pstMultiSlice->u16SliceRowCount = pstSliceSplit->u32SliceRowCount / 2;
    }
    pstMultiSlice->eSliceMode       = pstSliceSplit->eSliceMode;
    pstMultiSlice->u8SliceNum       = pstSliceSplit->u8SliceNum;
    pstMultiSlice->u8SliceIrqEnable = pstSliceSplit->bSliceIrqEnable;
    pstMultiSlice->u8EncSliceNum    = pstMultiSlice->u8SliceNum;
    pstSeqParam->stPartialUpdate.eBitFlag |= E_HAL_PART_UPDATE_SLICE_TILE;
    return 0;
}

MS_S32 MI_VENC_WRAPPER_SetTrans(MHAL_VENC_INST_HANDLE pstInstHandle, MS_S32 s32CbQpOffset, MS_S32 s32CrQpOffset)
{
    DRV_VENC_CTX_S_t * pstCtx      = (DRV_VENC_CTX_S_t *)pstInstHandle;
    ST_HAL_SEQ_PARAM *pstSeqParam = &pstCtx->stSeqParam;

    if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_AVC)
    {
        ST_HAL_TRANS_PARAM *pstTransParam = &pstSeqParam->stTransParam;

        pstTransParam->s8ChromaQpOffset = s32CbQpOffset;
    }
    else if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_HEVC)
    {
        ST_HAL_TRANS_PARAM *pstTransParam = &pstSeqParam->stTransParam;

        pstTransParam->s8CbQpOffset = s32CbQpOffset;
        pstTransParam->s8CrQpOffset = s32CrQpOffset;
    }
    else
    {
        HAL_VCODEC_COMMON_VenLogE("error codetype %d\n", pstCtx->eVencEngType);
    }
    pstSeqParam->u8RcChanged             = 1;
    pstCtx->stFrameParam.u8EncHeaderFlag = 1;
    pstCtx->stFrameParam.u8ForceIFlag    = 1;
    return 0;
}

MS_S32 MI_VENC_WRAPPER_SetRealTimeFps(MHAL_VENC_INST_HANDLE pstInstHandle, MI_U32 u32SourceRealtimeFps)
{
    DRV_VENC_CTX_S_t * pstCtx      = (DRV_VENC_CTX_S_t *)pstInstHandle;
    ST_HAL_SEQ_PARAM *pstSeqParam = &pstCtx->stSeqParam;

    if (pstSeqParam->u8RealTimeFps != u32SourceRealtimeFps)
    {
        pstSeqParam->u8RealTimeFps = u32SourceRealtimeFps;
        pstSeqParam->stPartialUpdate.eBitFlag |= E_HAL_PART_UPDATE_FPS;
    }
    return 0;
}

MS_S32 MI_VENC_WRAPPER_SetInputMode(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_InputMode_e eInputMode)
{
    DRV_VENC_CTX_S_t * pstCtx      = (DRV_VENC_CTX_S_t *)pstInstHandle;
    ST_HAL_SEQ_PARAM *pstSeqParam = &pstCtx->stSeqParam;

    if (eInputMode == E_MI_VENC_IMPL_INPUT_RING)
    {
        pstSeqParam->stInputRing.u8InputRingEnable = 1;
        pstSeqParam->stInputRing.eInputRingBufMode = E_INPUT_RING_BUFFER_UDMA;
    }
    else if (eInputMode == E_MI_VENC_IMPL_INPUT_RELTIME)
    {
        pstSeqParam->stInputRing.u8InputRingEnable = 1;
        pstSeqParam->stInputRing.eInputRingBufMode = E_INPUT_RING_BUFFER_UDMA_REALTIME;
    }
    else
    {
        pstSeqParam->stInputRing.u8InputRingEnable = 0;
        pstSeqParam->stInputRing.eInputRingBufMode = E_INPUT_RING_BUFFER_ONE;
    }
    _MI_VENC_WRAPPER_ForgetInputBuf(&pstCtx->stFrameParam);
    pstSeqParam->stPartialUpdate.eBitFlag |= E_HAL_PART_UPDATE_SEQ;
    return 0;
}

MS_S32 MI_VENC_WRAPPER_SetInputCompressMode(MHAL_VENC_INST_HANDLE pstInstHandle, MI_SYS_CompressMode_e eCompressMode)
{
    MHAL_COMMON_ErrCode_e  eErrCode    = 0;
    DRV_VENC_CTX_S_t * pstCtx      = (DRV_VENC_CTX_S_t *)pstInstHandle;
    ST_HAL_RES_PARAM *pstResParam = &pstCtx->stSeqParam.stResParam;
    ST_HAL_SEQ_PARAM *pstSeqParam = &pstCtx->stSeqParam;

    if (eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE)
    {
        pstSeqParam->eInputCompressMode = E_COMPRESS_MODE_NONE;
    }
    else if (eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC)
    {
        pstSeqParam->eInputCompressMode = E_COMPRESS_MODE_IFC;
        if (pstResParam->u16EncWidth != pstResParam->u16SourceWidth || pstResParam->u16EncHeight != pstResParam->u16SourceHeight)
        {
            HAL_VCODEC_COMMON_VenLogW("close crop in input ifc\n");
            _MI_VENC_WRAPPER_SetCropInfo(pstResParam, 0, 0, pstResParam->u16SourceWidth, pstResParam->u16SourceHeight);
        }
        pstResParam->u16CropX     = 0;
        pstResParam->u16CropY     = 0;
        pstResParam->u16EncWidth  = pstResParam->u16SourceWidth;
        pstResParam->u16EncHeight = pstResParam->u16SourceHeight;
    }
    else
    {
        pstSeqParam->eInputCompressMode = E_COMPRESS_MODE_NONE;
        HAL_VCODEC_COMMON_VenLogW("compress %d not support\n", eCompressMode);
        eErrCode = E_MHAL_ERR_NOT_SUPPORT;
    }
    pstSeqParam->stPartialUpdate.eBitFlag |= E_HAL_PART_UPDATE_SEQ;
    return eErrCode;
}

MS_S32 MI_VENC_WRAPPER_GetResolution(MHAL_VENC_INST_HANDLE pstInstHandle, MI_U32 *pu32PicWidth, MI_U32 *pu32PicHeight)
{
    DRV_VENC_CTX_S_t * pstCtx      = (DRV_VENC_CTX_S_t *)pstInstHandle;
    ST_HAL_RES_PARAM *pstResParam = &pstCtx->stSeqParam.stResParam;

    *pu32PicWidth  = pstResParam->u16SourceWidth;
    *pu32PicHeight = pstResParam->u16SourceHeight;
    return 0;
}

MS_S32 MI_VENC_WRAPPER_SetHskMode(MS_U32 u32DevId, uint8 u8EnableHskMode)
{
    DRV_VENC_DEV_S_t *pstVencDev = DRV_VENC_DEV_GetDev(u32DevId);

    DRV_VENC_DEV_EnableHskMode(pstVencDev, u8EnableHskMode);
    return 0;
}

MS_S32 MI_VENC_WRAPPER_GetNextFrameAttr(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_NextFrameAttr_t *pstVEncFrmAttr)
{
    DRV_VENC_CTX_S_t *   pstCtx        = (DRV_VENC_CTX_S_t *)pstInstHandle;
    ST_HAL_SEQ_PARAM *  pstSeqParam   = &pstCtx->stSeqParam;

    pstVEncFrmAttr->eFrameType  = (MI_VENC_IMPL_REF_TYPE_e)pstCtx->stCurFrameDoneInfo.eNextFrameRefType;
    pstVEncFrmAttr->u32FrameIdx = pstCtx->stCurFrameDoneInfo.u16Poc;
    pstVEncFrmAttr->bLTRFrame   = pstSeqParam->u8LongTermFlag && pstVEncFrmAttr->eFrameType <= E_MI_VENC_IMPL_REF_TYPE_BASE_P_REFBYBASE ? TRUE : FALSE;
    return 0;
}

MS_S32 MI_VENC_WRAPPER_ReleaseFrame(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_Buffer_t *pstBuffer)
{
    DRV_VENC_CTX_S_t *pstCtx = (DRV_VENC_CTX_S_t *)pstInstHandle;

    if (pstCtx == NULL || pstBuffer == NULL)
    {
        return E_MHAL_ERR_NULL_PTR;
    }
    if (DRV_VENC_CTX_UpdateBspRingReadPtr(pstCtx, pstBuffer->u64phyAddress, pstBuffer->u32Size) != E_CODEC_RET_SUCCESS)
    {
        return -1;
    }
    return 0;
}

MS_S32 MI_VENC_WRAPPER_ResumeBspWritePtr(MHAL_VENC_INST_HANDLE pstInstHandle, MI_U64 u64phyAddress)
{
    DRV_VENC_CTX_S_t *pstCtx = (DRV_VENC_CTX_S_t *)pstInstHandle;

    return DRV_VENC_CTX_UpdateBspRingWritePtr(pstCtx, u64phyAddress);
}

MS_S32 MI_VENC_WRAPPER_EncodeOneFrame(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_InOutBuf_t *pstInOutBuf)
{
    MHAL_COMMON_ErrCode_e       eErrCode = 0;
    E_CODEC_RET                 eRet;
    DRV_VENC_CTX_S_t *          pstCtx = (DRV_VENC_CTX_S_t *)pstInstHandle;
    DRV_VENC_DEV_S_t *          pstDrvVencDev;
    DRV_VENC_CTX_Task_t *       pstTask = NULL;
    CamOsTimespec_t             stTimer;
    ST_HAL_CUR_FRAME_DONE_INFO *pstDumpInfo;

    if (pstCtx == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s_%d]encOneFrame,ctx=NULL\n", __FUNCTION__, 2342);
        return E_MHAL_ERR_INVALID_CHNID;
    }
    pstDrvVencDev = (DRV_VENC_DEV_S_t *)pstCtx->pDrvVencDev;
    if (!pstCtx->u8UseTmpBspRing && pstInOutBuf->pVirtOutputBuf != NULL && pstInOutBuf->pVirtOutputBuf == pstCtx->stSeqParam.stBspRingBuf[1].pVirtAddr)
    {
        ST_BSP_RING_INFO stBspOutputRing;

        stBspOutputRing                     = pstCtx->stSeqParam.stBspRingInfo[0];
        pstCtx->stSeqParam.stBspRingInfo[0] = pstCtx->stSeqParam.stBspRingInfo[1];
        pstCtx->stSeqParam.stBspRingInfo[1] = stBspOutputRing;
        pstCtx->u8UseTmpBspRing             = 1;
    }
    if (pstCtx->eInstStatus == E_DRV_INST_STATUS_CREATE || pstDrvVencDev->u8ResetFlag == 1)
    {
        HAL_VCODEC_COMMON_VenLogE("%s %d. err status 0x%x 0x%x\n", VENC_FILE_NAME, 2360, pstCtx->eInstStatus, pstDrvVencDev->u8ResetFlag);
        return E_MHAL_ERR_SYS_NOTREADY;
    }

    pstCtx->u32FireinCnt++;
    CamOsGetMonotonicTime(&pstCtx->stVencStat.stStartTime);
    if (pstCtx->u32DoneoutCnt)
    {
        pstCtx->stRcStat[0].u64TotalDoneStartTime += _MI_VENC_WRAPPER_TimespecDiffNs(&pstCtx->stVencStat.stUtilizationEnd, &pstCtx->stVencStat.stStartTime);
        pstCtx->stRcStat[1].u64TotalDoneStartTime += _MI_VENC_WRAPPER_TimespecDiffNs(&pstCtx->stVencStat.stUtilizationEnd, &pstCtx->stVencStat.stStartTime);
    }

    pstTask = &pstCtx->stTaskQueue[pstCtx->stFrameParam.u8TaskIdx];
    if (pstTask == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("enc task is NULL! \n");
        eErrCode = E_MHAL_ERR_ILLEGAL_PARAM;
        goto FAIL;
    }
    if (pstInOutBuf->bFlushCmd)
    {
        pstCtx->stFrameParam.u8FlushCmd      = 1;
        pstTask->u8FlushCmd                  = 1;
        pstCtx->stFrameParam.u16InputRingIdx = pstInOutBuf->u16FrameIdx;
    }
    else
    {
        pstCtx->stFrameParam.u8FlushCmd = 0;
        eRet                            = _MI_VENC_WRAPPER_SetEncPicParam(pstCtx, &pstCtx->stSeqParam, &pstCtx->stFrameParam, pstInOutBuf, pstInOutBuf->u8HskMode, pstInOutBuf->u32IsoLevel);
        if (eRet == E_CODEC_RET_FAIL)
        {
            HAL_VCODEC_COMMON_VenLogE("[%s_%d]SetEncPicParam fail\n", __FUNCTION__, 2392);
            eErrCode = E_MHAL_ERR_ILLEGAL_PARAM;
            goto FAIL;
        }
    }
    pstTask->u32GlobalSequeenceNum = pstInOutBuf->u32GlobalSequenceNum;

    pstCtx->u32FireCnt++;
    pstCtx->stFrameParam.u32RgnBufUsedSize = pstInOutBuf->u32RgnBufUsedSize;
    pstCtx->stFrameParam.u8VenBlockScl     = pstInOutBuf->u8HskMode;
    pstCtx->stFrameParam.u8VenBlockWithIfc = pstInOutBuf->u8HskModeWithIfc;

    pstDumpInfo               = (ST_HAL_CUR_FRAME_DONE_INFO *)pstCtx->stSeqParam.stTopRiscDumpRegBuf.pVirtAddr + pstTask->u32TaskIdx;
    pstDumpInfo->eCodecStatus = E_CODEC_STATE_BUSY;
    VENC_FLUSH(pstCtx->stSeqParam.funcFlushCacheCb, &pstDumpInfo->eCodecStatus, sizeof(pstDumpInfo->eCodecStatus));

    if (DRV_VENC_CTX_TriggerTopRiscCmd(pstCtx, E_TOP_RISC_CMD_ENCODE_FRAME) != 0)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s_%d] fail\n", __FUNCTION__, 2413);
        eErrCode = E_MHAL_ERR_ILLEGAL_PARAM;
        goto FAIL;
    }
    if (pstCtx->stFrameParam.u8OutputEs)
    {
        pstCtx->stSeqParam.stPartialUpdate.eBitFlag &= pstCtx->stSeqParam.stPartialUpdate.eBitFlagKeep;
    }
    pstCtx->stSeqParam.s16UserDataSize   = 0;
    pstCtx->stSeqParam.s16UserDataCnt    = 0;
    pstCtx->stFrameParam.u8EncHeaderFlag = 0;
    pstCtx->stFrameParam.u8ForceIFlag    = 0;
    pstCtx->stFrameParam.u32FrameCnt++;
    pstCtx->u64FrmNum++;
    pstCtx->eInstStatus = E_DRV_INST_STATUS_BUSY;
    CamOsGetMonotonicTime(&stTimer);
    pstCtx->stRcStat[0].u64TotalFireTime += _MI_VENC_WRAPPER_TimespecDiffNs(&pstCtx->stVencStat.stStartTime, &stTimer);
    pstCtx->stRcStat[1].u64TotalFireTime += _MI_VENC_WRAPPER_TimespecDiffNs(&pstCtx->stVencStat.stStartTime, &stTimer);
    pstCtx->u32FireoutCnt++;
    return 0;

FAIL:
    if (pstTask)
    {
        DRV_VENC_CTX_SetEncTaskUnused(pstTask);
    }
    return eErrCode;
}

MS_S32 MI_VENC_WRAPPER_GetHalDefaultParam(MHAL_VENC_INST_HANDLE pstInstHandle, void *pstVencHalParam, E_VENC_HalDefaultParamType_e eHalDefaultParamType)
{
    DRV_VENC_CTX_S_t *      pstCtx = (DRV_VENC_CTX_S_t *)pstInstHandle;
    DRV_VENC_DEV_S_t *      pstDrvVencDev;
    ST_TOP_RISC_INIT_PARAM *pstInitParam;
    void *                  pRcParam = NULL;

    if (pstCtx == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s_%d]pstCtx = 0\n", __FUNCTION__, 2455);
        return E_MHAL_ERR_INVALID_CHNID;
    }
    pstDrvVencDev = (DRV_VENC_DEV_S_t *)pstCtx->pDrvVencDev;
    pstInitParam  = &pstDrvVencDev->stInitParam;
    if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_AVC)
    {
        pRcParam = pstInitParam->stRcParamBuf.pVirtAddr;
    }
    else if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_HEVC)
    {
        pRcParam = pstInitParam->stRcParamBuf.pVirtAddr + pstInitParam->stRcParamBuf.u32Size / 2;
    }
    if (pRcParam == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s_%d]not support enc type 0x%x\n", __FUNCTION__, 2473, pstCtx->eVencEngType);
        return E_MHAL_ERR_ILLEGAL_PARAM;
    }
    DRV_VENC_RC_GetHalDefaultParam(pstVencHalParam, pRcParam, eHalDefaultParamType);
    return 0;
}

MS_S32 MI_VENC_WRAPPER_EncodeFrameDone(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_EncResult_t *pstEncRet)
{
    MHAL_COMMON_ErrCode_e       eErrCode = 0;
    DRV_VENC_CTX_S_t *          pstCtx   = (DRV_VENC_CTX_S_t *)pstInstHandle;
    DRV_VENC_DEV_S_t *          pstDrvVencDev;
    DRV_VENC_CTX_Task_t *       pstTask;
    ST_HAL_CUR_FRAME_DONE_INFO *pstFrmDoneInfo;
    ST_HAL_FRAME_PARAM *        pstFrameParam;
    ST_HAL_SEQ_PARAM *          pstSeqParam;
    CamOsTimespec_t             stTimer;
    CamOsTimespec_t             stTimerStart;
    uint64                      u64TimerNsDiff;
    int32                       i;
    uint64                      u64DiffNs[2] = {2000000000ULL, 6000000000ULL};
    uint64                      u64EncodeTotalNs0;
    void *                      pDumpRegAddr;

    if (pstCtx == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("[%s_%d]frameDone,pstCtx = 0\n", __FUNCTION__, 2500);
        return E_MHAL_ERR_INVALID_CHNID;
    }
    pstDrvVencDev = (DRV_VENC_DEV_S_t *)pstCtx->pDrvVencDev;
    if (pstCtx->eInstStatus == E_DRV_INST_STATUS_CREATE || pstDrvVencDev->u8ResetFlag == 1)
    {
        HAL_VCODEC_COMMON_VenLogE("%s %d. err status 0x%x 0x%x\n", VENC_FILE_NAME, 2508, pstCtx->eInstStatus, pstDrvVencDev->u8ResetFlag);
        return E_MHAL_ERR_SYS_NOTREADY;
    }
    pstSeqParam    = &pstCtx->stSeqParam;
    pstFrameParam  = &pstCtx->stFrameParam;
    pstFrmDoneInfo = &pstCtx->stCurFrameDoneInfo;
    pstCtx->u32DoneinCnt++;
    CamOsGetMonotonicTime(&stTimerStart);
    pstCtx->u32DoneCnt++;

    pstTask = DRV_VENC_CTX_GetCurrEncTask(pstCtx);
    if (pstTask == NULL)
    {
        HAL_VCODEC_COMMON_VenLogE("call encode done but task is NULL! \n");
        eErrCode = E_MHAL_ERR_ILLEGAL_PARAM;
        goto DONE_EXIT;
    }
    pDumpRegAddr = pstSeqParam->stTopRiscDumpRegBuf.pVirtAddr + pstTask->u32TaskIdx * sizeof(ST_HAL_CUR_FRAME_DONE_INFO);
    VENC_FLUSH(pstDrvVencDev->stVencMmaCb.Flush, pDumpRegAddr, sizeof(ST_HAL_CUR_FRAME_DONE_INFO));
    CamOsMemcpy(pstFrmDoneInfo, pDumpRegAddr, sizeof(ST_HAL_CUR_FRAME_DONE_INFO));
    CamOsMemset(pDumpRegAddr, 0, sizeof(ST_HAL_CUR_FRAME_DONE_INFO));
    VENC_FLUSH(pstDrvVencDev->stVencMmaCb.Flush, pDumpRegAddr, sizeof(ST_HAL_CUR_FRAME_DONE_INFO));
    if (pstTask->u8FlushCmd)
    {
        pstTask->u8FlushCmd = 0;
        pstCtx->u32DoneoutCnt++;
        DRV_VENC_CTX_SetEncTaskUnused(pstTask);
        pstCtx->eInstStatus = E_DRV_INST_STATUS_STREAN_ON;
        goto DONE_EXIT;
    }

    pstEncRet->stFrameInfo.s32Poc                                 = pstFrmDoneInfo->u16Poc;
    pstEncRet->u32OutputBufUsed                                   = pstFrmDoneInfo->s32BitStreamSize >> 3;
    pstEncRet->stFrameInfo.u16RingLastEncEntryGlobalSeqIdxFromScl = pstFrmDoneInfo->u16RingLastEncEntryGlobalSeqIdxFromScl;
    pstEncRet->u8MhalOutputEs                                     = pstFrmDoneInfo->u8MhalOutputEs;
    pstEncRet->phyOutputBuf                                       = pstFrmDoneInfo->u64BsBufStartAddr;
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
    pstEncRet->stFrameInfo.eRefType           = (MI_VENC_IMPL_REF_TYPE_e)pstFrmDoneInfo->eRefType;
    pstEncRet->stFrameInfo.u8PicQp            = pstFrmDoneInfo->u8SliceQp;
    pstEncRet->stFrameInfo.u64TotalEmi        = pstFrmDoneInfo->u64TotalEmi;
    pstEncRet->stFrameInfo.u64BsEmi           = pstFrmDoneInfo->u64BsEmi;
    pstEncRet->stFrameInfo.u32HwFrameCycle    = pstFrmDoneInfo->u32HwEncodeFrameCycle;
    pstEncRet->stFrameInfo.u32MseMul16        = pstFrmDoneInfo->u64Sse / (pstSeqParam->stResParam.u16EncWidth * pstSeqParam->stResParam.u16EncHeight / 4);
    if (pstFrmDoneInfo->eFrameDoneStatus == E_FRAME_DONE_DROP)
    {
        pstEncRet->eStatus = E_MI_VENC_IMPL_RESULT_DROP;
    }
    else if (pstFrmDoneInfo->eFrameDoneStatus == E_FRAME_DONE_OFLOW)
    {
        pstEncRet->eStatus = E_MI_VENC_IMPL_RESULT_INPUT_RING_OVERFLOW;
    }
    else if (pstFrmDoneInfo->eFrameDoneStatus == E_FRAME_DONE_DROP_BSP_OVERFLOW)
    {
        pstEncRet->eStatus = E_MI_VENC_IMPL_RESULT_DROP_BSP_OVERFLOW;
    }

    if (pstCtx->stFrameParam.u8DumpBuffer)
    {
        char                      u8FileName[256];
        uint32                    u32OutSize      = pstFrmDoneInfo->s32BitStreamSize >> 3;
        HAL_VCODEC_COMMON_MMACB_t *pMMACB          = &pstDrvVencDev->stVencMmaCb;
        char *                    pDatSubPath3Chn = pstSeqParam->eGroupModeChn == E_HAL_VENC_GROUPMODE_MAIN_A ? "chna" : pstSeqParam->eGroupModeChn == E_HAL_VENC_GROUPMODE_SUB_B ? "chnb" : "chnc";

        CamOsSnprintf(u8FileName, sizeof(u8FileName), "%s/%s_%s_%u%s", pstSeqParam->u8DumpPath, pDatSubPath3Chn, "frame", pstCtx->u32DoneCnt, ".es");
        HAL_VCODEC_COMMON_DumpBuffer(u8FileName, u32OutSize, pstFrmDoneInfo->u64BsBufStartAddr, NULL, u32OutSize, pMMACB);
        CamOsSnprintf(u8FileName, sizeof(u8FileName), "%s/%s_%s_%u_trace", pstSeqParam->u8DumpPath, pDatSubPath3Chn, "frame", pstCtx->u32DoneCnt);
        HAL_VCODEC_COMMON_DumpBuffer(u8FileName, pstDrvVencDev->stInitParam.stTraceBuf.u32Size, pstDrvVencDev->stInitParam.stTraceBuf.u64PhyAddr, pstDrvVencDev->stInitParam.stTraceBuf.pVirtAddr, pstDrvVencDev->stInitParam.stTraceBuf.u32Size, pMMACB);
    }
    pstCtx->stFrameParam.u8DumpBuffer = 0;
    pstCtx->stFrameParam.u8DumpCfg    = 0;
    pstCtx->stVencStat.u64TotalByte += pstEncRet->u32OutputBufUsed;

    {
        u32 u32BlockNum;
        u32 u32BlockSize = pstCtx->eVencEngType != E_VCODEC_TYPE_ENC_AVC ? 64 : 32;

        u32BlockNum                        = (pstSeqParam->stResParam.u16EncWidthAlign / u32BlockSize) * (pstSeqParam->stResParam.u16EncHeightAlign / u32BlockSize);
        pstEncRet->stFrameInfo.u32Gradient = pstFrmDoneInfo->u32AccGmb / u32BlockNum;
    }
    pstEncRet->stFrameInfo.u16SadResult[0]    = pstFrmDoneInfo->u16SadResult[0];
    pstEncRet->stFrameInfo.u16SadResult[1]    = pstCtx->stCurFrameDoneInfo.u16SadResult[1];
    pstEncRet->stFrameInfo.u16SadResult[2]    = pstCtx->stCurFrameDoneInfo.u16SadResult[2];
    pstEncRet->stFrameInfo.u16SadResult[3]    = pstCtx->stCurFrameDoneInfo.u16SadResult[3];
    pstEncRet->stFrameInfo.u16SadResult[4]    = pstCtx->stCurFrameDoneInfo.u16SadResult[4];
    pstEncRet->stFrameInfo.u8MdInfoSadRangeNum = 5;

    if (pstEncRet->stFrameInfo.eRefType == E_MI_VENC_IMPL_REF_TYPE_BASE_IDR)
    {
        pstCtx->stLastFrameRcParam[0].u8SliceQp        = pstFrmDoneInfo->u8SliceQp;
        pstCtx->stLastFrameRcParam[0].u32TargetBit     = pstFrmDoneInfo->u32TargetBit;
        pstCtx->stLastFrameRcParam[0].s32BitStreamSize = pstFrmDoneInfo->s32BitStreamSize / 8;
        pstCtx->stLastFrameRcParam[0].u8DoneAvgQp      = pstFrmDoneInfo->u32AvgQp;
        pstCtx->stLastFrameRcParam[0].u64RealDist      = pstFrmDoneInfo->u64Sse;
    }
    else
    {
        pstCtx->stLastFrameRcParam[1].u8SliceQp        = pstFrmDoneInfo->u8SliceQp;
        pstCtx->stLastFrameRcParam[1].u32TargetBit     = pstFrmDoneInfo->u32TargetBit;
        pstCtx->stLastFrameRcParam[1].s32BitStreamSize = pstFrmDoneInfo->s32BitStreamSize / 8;
        pstCtx->stLastFrameRcParam[1].u8DoneAvgQp      = pstFrmDoneInfo->u32AvgQp;
        pstCtx->stLastFrameRcParam[1].u64RealDist      = pstFrmDoneInfo->u64Sse;
    }

    for (i = 0; i < 3; i++)
    {
        if (pstFrmDoneInfo->u32RecYsize > pstCtx->stCompInfo[i].u32MaxRecY)
        {
            pstCtx->stCompInfo[i].u32MaxRecY = pstFrmDoneInfo->u32RecYsize;
        }
        if (pstFrmDoneInfo->u32RecUvsize > pstCtx->stCompInfo[i].u32MaxRecUv)
        {
            pstCtx->stCompInfo[i].u32MaxRecUv = pstFrmDoneInfo->u32RecUvsize;
        }
        if (pstFrmDoneInfo->u8YHit)
        {
            pstCtx->stCompInfo[i].u32YHitCnt++;
        }
        if (pstFrmDoneInfo->u8UvHit)
        {
            pstCtx->stCompInfo[i].u32UvHitCnt++;
        }
    }

    CamOsGetMonotonicTime(&stTimer);
    u64EncodeTotalNs0 = _MI_VENC_WRAPPER_TimespecDiffNs(&pstCtx->stVencStat.stStartTime, &pstCtx->stVencStat.stIsrEndTime);
    for (i = 0; i < 2; i++)
    {
        uint32 u32ClockRate = pstDrvVencDev->stDrvVencEnv.u32CurClockRate[0];

        pstCtx->stRcStat[i].u64TotalByte += pstEncRet->u32OutputBufUsed;
        pstCtx->stRcStat[i].u64TotalFrame++;
        pstCtx->stRcStat[i].u64TotalDoneTime += _MI_VENC_WRAPPER_TimespecDiffNs(&stTimerStart, &stTimer);
        pstCtx->stRcStat[i].u64TotalTime += _MI_VENC_WRAPPER_TimespecDiffNs(&pstCtx->stVencStat.stStartTime, &stTimer);
        pstCtx->stRcStat[i].u64TotalIsrTime += u64EncodeTotalNs0;
        pstCtx->stRcStat[i].u64TotalIsrDoneTime += _MI_VENC_WRAPPER_TimespecDiffNs(&pstCtx->stVencStat.stIsrEndTime, &stTimer);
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

        u64TimerNsDiff = _MI_VENC_WRAPPER_TimespecDiffNs(&pstCtx->stRcStat[i].stRcCalcStart, &stTimer);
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
            pstCtx->stCompInfo[i].u32MaxRecY       = 0;
            pstCtx->stCompInfo[i].u32YHitCnt   = 0;
            pstCtx->stCompInfo[i].u32MaxRecUv      = 0;
            pstCtx->stCompInfo[i].u32UvHitCnt  = 0;
        }
    }
    if (pstEncRet->stFrameInfo.eRefType == E_MI_VENC_IMPL_REF_TYPE_BASE_IDR)
    {
        pstCtx->stVencStat.u64GopByte   = pstCtx->stVencStat.u64TotalByte - pstEncRet->u32OutputBufUsed;
        pstCtx->stVencStat.u64TotalByte = pstEncRet->u32OutputBufUsed;
    }
    DRV_VENC_CTX_SetEncTaskUnused(pstTask);
    if (DRV_VENC_CTX_GetCurrEncTask(pstCtx) == NULL)
    {
        pstCtx->eInstStatus = E_DRV_INST_STATUS_STREAN_ON;
    }
    CamOsGetMonotonicTime(&pstCtx->stVencStat.stUtilizationEnd);
    pstCtx->u32DoneoutCnt++;

DONE_EXIT:
    return eErrCode;
}

MS_S32 MI_VENC_WRAPPER_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE pstDevHandle, MI_VENC_IMPL_AddOutBuf_t *pstAddOutBuf)
{
    return 0;
}

MS_S32 MI_VENC_WRAPPER_CheckInstanceStatus(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_CheckStatus_t *pstCheckStatus)
{
    DRV_VENC_CTX_S_t *pstCtx        = (DRV_VENC_CTX_S_t *)pstInstHandle;
    codec_status_e    eCodecStatus  = E_CODEC_STATE_OTHERS;
    DRV_VENC_DEV_S_t *pstDrvVencDev = (DRV_VENC_DEV_S_t *)pstCtx->pDrvVencDev;

    do
    {
        if (pstCtx->eInstStatus == E_DRV_INST_STATUS_CREATE || pstDrvVencDev->u8ResetFlag == 1)
        {
            HAL_VCODEC_COMMON_VenLogE("%s %d. err status 0x%x 0x%x\n", VENC_FILE_NAME, 2828, pstCtx->eInstStatus, pstDrvVencDev->u8ResetFlag);
            return E_MHAL_ERR_SYS_NOTREADY;
        }
        DRV_VENC_CTX_CheckStatus(pstCtx, &eCodecStatus);
        if (eCodecStatus == E_CODEC_STATE_DONE)
        {
            pstCheckStatus->eInstanceStatus = E_MI_VENC_IMPL_TASK_DONE;
            CamOsGetMonotonicTime(&pstCtx->stVencStat.stIsrEndTime);
        }
        else if (eCodecStatus == E_CODEC_STATE_DROP_FRAME)
        {
            pstCheckStatus->eInstanceStatus = E_MI_VENC_IMPL_TASK_DROP;
        }
        else if (eCodecStatus == E_CODEC_STATE_RE_ENCODE)
        {
            pstCheckStatus->eInstanceStatus = E_MI_VENC_IMPL_TASK_BUSY;
        }
        else if (pstDrvVencDev->pHwTimeoutInst != NULL && pstDrvVencDev->pHwTimeoutInst == pstCtx)
        {
            pstCheckStatus->eInstanceStatus = E_MI_VENC_IMPL_TASK_HW_TIMEOUT;
        }
        else
        {
            switch (pstCtx->eInstStatus)
            {
                case E_DRV_INST_STATUS_BUSY:
                case E_DRV_INST_STATUS_BUSY_WITH_BUF_FULL:
                case E_DRV_INST_STATUS_RE_ENCODE:
                    pstCheckStatus->eInstanceStatus = E_MI_VENC_IMPL_TASK_BUSY;
                    break;
                case E_DRV_INST_STATUS_HW_TIMEOUT:
                    pstCheckStatus->eInstanceStatus = E_MI_VENC_IMPL_TASK_HW_TIMEOUT;
                    break;
                default:
                    pstCheckStatus->eInstanceStatus = E_MI_VENC_IMPL_TASK_IDLE;
                    break;
            }
        }
        if (pstCheckStatus->eInstanceStatus != E_MI_VENC_IMPL_TASK_BUSY && pstCtx->stSeqParam.u8GroupModeEn && pstCtx->pstPrevCtx)
        {
            DRV_VENC_CTX_Task_t *pstTaskCur = DRV_VENC_CTX_GetCurrEncTask(pstCtx);
            DRV_VENC_CTX_Task_t *pstTaskPre = DRV_VENC_CTX_GetCurrEncTask(pstCtx->pstPrevCtx);

            if (pstTaskPre == NULL || pstTaskCur == NULL || pstTaskCur->u32GlobalSequeenceNum != pstTaskPre->u32GlobalSequeenceNum)
            {
                break;
            }
            pstCtx = pstCtx->pstPrevCtx;
        }
        else
        {
            break;
        }
    } while (pstCtx != NULL);
    return 0;
}

MS_S32 MI_VENC_WRAPPER_SetParamDumpBuffer(MHAL_VENC_INST_HANDLE pstInstHandle, MI_VENC_IMPL_DumpBuffer_t *pstDumpBuffer)
{
    DRV_VENC_CTX_S_t *pstCtx  = (DRV_VENC_CTX_S_t *)pstInstHandle;
    uint32         u32Size = sizeof(pstCtx->stSeqParam.u8DumpPath);

    pstCtx->stFrameParam.u8DumpBuffer = (pstDumpBuffer->eMiVencImplUtDumpType & E_MI_VENC_IMPL_UT_DUMP_TYPE_PATTERN) ? 1 : 0;
    pstCtx->stFrameParam.u8DumpCfg    = (pstDumpBuffer->eMiVencImplUtDumpType & E_MI_VENC_IMPL_UT_DUMP_TYPE_CFG) ? 1 : 0;
    if (pstCtx->eInstStatus == E_DRV_INST_STATUS_CREATE)
    {
        CamOsMemcpy(pstCtx->stSeqParam.u8SeqDumpPath, pstDumpBuffer->u8FilePath, u32Size);
    }
    else
    {
        CamOsMemcpy(pstCtx->stSeqParam.u8DumpPath, pstDumpBuffer->u8FilePath, u32Size);
        pstCtx->stSeqParam.stPartialUpdate.eBitFlag |= E_HAL_PART_UPDATE_DUMPBUFFER;
    }
    return 0;
}

MS_S32 MI_VENC_WRAPPER_SetParamScalinglist(MHAL_VENC_INST_HANDLE pstInstHandle, MHAL_VENC_IMPL_Scalinglist_t *pstImplScalinglist)
{
    DRV_VENC_CTX_S_t * pstCtx      = (DRV_VENC_CTX_S_t *)pstInstHandle;
    ST_HAL_SEQ_PARAM *pstSeqParam = &pstCtx->stSeqParam;

    pstSeqParam->stScalingListInfo.u8UserScalinglistEn = pstImplScalinglist->s32InputRamdomScalinglist;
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

MS_S32 MI_VENC_WRAPPER_SetRcCfgPath(MS_U8 *pu8RcCfgPath)
{
    if (pu8RcCfgPath != NULL && CamOsStrlen((char *)pu8RcCfgPath) < VENC_CFG_PATH_LEN)
    {
        CamOsMemcpy(g_u8VenParaCfgPath, pu8RcCfgPath, CamOsStrlen((char *)pu8RcCfgPath) + 1);
    }
    else
    {
        HAL_VCODEC_COMMON_VenLogW("rc config path null, use default path: %s\n", g_u8VenParaCfgPath);
    }
    return 0;
}

static DRV_VENC_CTX_S_t *_MI_VENC_WRAPPER_Venc50ProcGetCtx(uint32 u32DevId, uint32 u32ChnId)
{
    DRV_VENC_DEV_S_t *pstDrvVencDev;
    DRV_VENC_CTX_S_t *pstCtx;

    pstDrvVencDev = DRV_VENC_DEV_GetDev(u32DevId);
    if (pstDrvVencDev == NULL || u32ChnId >= VENC_CTX_MAX)
    {
        return NULL;
    }
    pstCtx = (DRV_VENC_CTX_S_t *)pstDrvVencDev->pContext[u32ChnId];
    return pstCtx;
}

void MI_VENC_WRAPPER_Venc50ProcShowVcoreClk(PROC_PRINT pFunc, void *pHandle, void *pPriv)
{
    DRV_VENC_PROC_ClkGet(pFunc, pHandle, 0);
}

void MI_VENC_WRAPPER_Venc50ProcWriteVcoreClk(uint32 u32DevId, uint32 u32ClkRate)
{
    DRV_VENC_PROC_ClkSet(u32DevId, u32ClkRate, 0);
}

int MI_VENC_WRAPPER_ProcShowDevInfo(PROC_PRINT pFunc, void *handle, void *pUsrData)
{
    return DRV_VENC_PROC_ShowDevInfo(pFunc, handle, pUsrData);
}

int MI_VENC_WRAPPER_ProcShowCtxInfo(PROC_PRINT pFunc, void *handle, void *pUsrData, uint32 u32ChannelBitMask)
{
    return DRV_VENC_PROC_ShowCtxInfo(pFunc, handle, pUsrData, u32ChannelBitMask);
}

void MI_VENC_WRAPPER_Venc50ProcShowExlog(PROC_PRINT pFunc, void *pHandle, void *pPriv)
{
    pFunc(pHandle, "mhal vcodec  dump ramlog usage\n");
    pFunc(pHandle, "echo ramlog [0 or 1] > /proc/mi_modules/mi_venc/debug_hal/ex_log 1:dump ramlog on  0: dump ramlog off\n");
    pFunc(pHandle, "echo ramlog 1 path > /proc/mi_modules/mi_venc/debug_hal/ex_log dump ramlog to specified path\n");
    pFunc(pHandle, "echo dumplog [0 or 1] [0 or 1] > /proc/mi_modules/mi_venc/debug_hal/ex_log risc uart log or dump log\n");
}

int MI_VENC_WRAPPER_Venc50ProcWriteDumplog(uint8 *u8TempTag, uint8 u8UartEn, uint8 u8DumpLog)
{
    DRV_VENC_DEV_S_t *pstDrvVencDev = DRV_VENC_DEV_GetDev(0);

    if (pstDrvVencDev == NULL)
    {
        return 0;
    }
    if (pstDrvVencDev->u8UserCnt)
    {
        HAL_VCODEC_COMMON_VenLogW("can not echo dumplog after creat dev\n");
        return 0;
    }
    g_u8TopRiscUartEn    = u8UartEn;
    g_u8TopRiscDumpLogEn = u8DumpLog;
    DRV_VENC_RAMLOG_DumplogCtrl(g_u8TopRiscUartEn, g_u8TopRiscDumpLogEn);
    return 0;
}

int MI_VENC_WRAPPER_Venc50ProcWriteRamlog(uint8 *u8TempTag, uint32 u328DumpRamCtrl, uint8 *u8Path)
{
    if (DRV_VENC_DEV_GetDev(0) == NULL)
    {
        return 0;
    }
    if (u328DumpRamCtrl == 1)
    {
        DRV_VENC_RAMLOG_Thread(u8Path);
    }
    else if (u328DumpRamCtrl == 0)
    {
        DRV_VENC_RAMLOG_StopThread();
    }
    return 0;
}

int MI_VENC_WRAPPER_Venc50ProcWriteMultiRingEntryLog(uint8 *u8TempTag, uint32 u32Enable)
{
    return 0;
}

MI_S32 MI_VENC_WRAPPER_Venc50ProcWriteVenParaCfgUpdatePath(MI_U32 u32DevId, MI_U32 u32ChnId, MI_U8 *u8RcCfg, MI_U8 *u8VenParaPath)
{
    int32             s32Ret = -1;
    DRV_VENC_CTX_S_t *pstCtx;

    pstCtx = _MI_VENC_WRAPPER_Venc50ProcGetCtx(u32DevId, u32ChnId);
    if (pstCtx != NULL)
    {
        s32Ret = DRV_VENC_CTX_SetVenParaCfgUpdatePath(pstCtx, u8VenParaPath);
    }
    return s32Ret;
}

int32 MI_VENC_WRAPPER_Venc50ProcWriteVenParaCfgOutputPath(uint32 u32DevId, uint32 u32ChnId, uint8 *u8RcCfg, uint8 *u8Path)
{
    int32             s32Ret = -1;
    DRV_VENC_CTX_S_t *pstCtx;

    pstCtx = _MI_VENC_WRAPPER_Venc50ProcGetCtx(u32DevId, u32ChnId);
    if (pstCtx != NULL)
    {
        s32Ret = DRV_VENC_CTX_DumpVenParaCfg(pstCtx, u8Path);
    }
    return s32Ret;
}

void MI_VENC_WRAPPER_Venc50ProcShowVenParaCfgPath(PROC_PRINT pFunc, void *pHandle, void *pPriv)
{
    pFunc(pHandle, "proc set ven_para_cfg usage:\n");
    pFunc(pHandle, "echo default_path path > /proc/mi_modules/mi_venc/debug_hal/ven_para_cfg set rc cfg file path\n");
    pFunc(pHandle, "echo update_path path dev_id chn_id > /proc/mi_modules/mi_venc/debug_hal/ven_para_cfg set rand cfg from file path in chn_id\n");
    pFunc(pHandle, "\nven_para_cfg_path info:\n");
    pFunc(pHandle, "ven_para_cfg path  %s\n", g_u8VenParaCfgPath);
}

int MI_VENC_WRAPPER_Venc50ProcWriteRclog(uint8 *u8TempTag, uint32 u32Enable, uint32 u32RcLogCtxNum)
{
    return 0;
}
