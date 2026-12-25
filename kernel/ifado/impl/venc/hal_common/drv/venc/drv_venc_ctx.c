#include "../../hal/common/inc/hal_math.h"
#include "../../hal/common/inc/hal_vcodec_common.h"
#include "../../hal/ifado/venc/inc/hal_venc_rc.h"
#include "../../hal/ifado/venc/inc/reg/reg_dumpreg.h"
#include "../../hal/ifado/venc/sstar_v5/mfe/inc/hal_mfe_ops.h"
#include "../../hal/ifado/venc/sstar_v5/mhe/inc/hal_mhe_ops.h"
#include "../../hal/ifado/venc/sstar_v5/venc/inc/hal_venc_dpb.h"
#include "../../hal/ifado/venc/sstar_v5/venc/inc/hal_venc_ops.h"
#include "../pub/mi_venc_wrapper.h"
#include "cam_os_wrapper.h"
#include "cam_fs_wrapper.h"
#include "inc/drv_venc50_common.h"
#include "inc/drv_venc_ctx.h"
#include "inc/drv_venc_dev.h"

#define VENC_FILE_NAME "drv_venc_ctx.c"

#define DRV_VENC_BUF_NAME_LEN      32
#define DRV_VENC_FILE_NAME_LEN     192
#define DRV_VENC_PATH_LEN          128
#define DRV_VENC_REG_BUF_SIZE      0x2000
#define DRV_VENC_DUMP_REG_SIZE     0x300
#define DRV_VENC_FRAME_DUMP_SIZE   0x1000
#define DRV_VENC_HW_MAP_SIZE       0x4000
#define DRV_VENC_HEADER_SIZE       0x1000
#define DRV_VENC_RISCV_FRAME_SIZE  0x200
#define DRV_VENC_REENCODE_SIZE     0x100
#define DRV_VENC_SCALING_LIST_SIZE 0x180
#define DRV_VENC_ALG_LUT_SIZE      0x1000
#define DRV_VENC_REENC_NUM         4
#define DRV_VENC_SAD_PIC_NUM       4
#define DRV_VENC_SCDN_MIN_SIZE     64
#define DRV_VENC_SCDN_MAX_SCALE    16
#define DRV_VENC_SCDN_MAX_WIDTH    2048
#define DRV_VENC_DDA_LINE_WIDTH    1024
#define DRV_VENC_HVSD_TABLE_NUM    2
#define DRV_VENC_LTR_UV_RATIO      0x44
#define DRV_VENC_RIU_PHY_BASE      0x1f000000

#define DRV_VENC_ALIGN(size, align) (((size) + (align) - 1) & ~((align) - 1))
#define DRV_VENC_MIN_4K_NUM(size)   ((size) < 0x2000 ? 0x2000 : (size))
#define DRV_VENC_BUF_SIZE(size)     DRV_VENC_MIN_4K_NUM(DRV_VENC_ALIGN(size, 0x1000))

#define DRV_VENC_FLUSH(cb, addr, size) \
    do                                 \
    {                                  \
        if ((cb) != NULL)              \
        {                              \
            (cb)((addr), (size));      \
        }                              \
        else                           \
        {                              \
            CamOsMemFlush((addr), (size)); \
        }                              \
    } while (0)

static void _DrvVencCtxSetDdaConfig(ST_HalSeqParam *pstSeqParam)
{
    uint32 u32InWidth   = pstSeqParam->stScdnInfo.u16InputWidth;
    uint32 u32InHeight  = pstSeqParam->stScdnInfo.u16InputHeight;
    uint32 u32OutWidth  = pstSeqParam->stScdnInfo.stDdaInfo.u16DdaOutWidth;
    uint32 u32OutHeight = pstSeqParam->stScdnInfo.stDdaInfo.u16DdaOutHeight;

    if (u32InWidth != u32OutWidth)
    {
        pstSeqParam->stScdnInfo.stDdaInfo.u16DdaHsclRatio = (u32OutWidth << 16) / u32InWidth + 1;
    }
    if (u32InHeight != u32OutHeight && u32InHeight != 0)
    {
        pstSeqParam->stScdnInfo.stDdaInfo.u16DdaVsclRatio = (u32OutHeight << 16) / u32InHeight + 1;
    }
}

static uint8 _DrvVencCtxGetHvsdTableIdx(ST_DrvVencCtx *pstCtx, uint32 u32Ratio)
{
    int           i;
    uint32        u32RatioCompare;
    uint32        u32RatioSelect = 0;
    uint8         u8Tbl          = 0xff;
    ST_DrvVencDev *pstDrvVencDev = pstCtx->pDrvVencDev;

    for (i = 0; i < DRV_VENC_HVSD_TABLE_NUM; i++)
    {
        if (pstDrvVencDev->pau8VencHvsdFilterTable[i][0] != NULL)
        {
            u32RatioCompare = ((pstDrvVencDev->au16Ratio[i] >> 8) << 20) / (pstDrvVencDev->au16Ratio[i] & 0xff);
            if (u32Ratio >= u32RatioCompare)
            {
                if (u8Tbl == 0xff || u32RatioCompare > u32RatioSelect)
                {
                    u8Tbl          = i;
                    u32RatioSelect = u32RatioCompare;
                }
            }
        }
    }
    return u8Tbl;
}

static void _DrvVencCtxResetGopParams(ST_HalShortTermGopRefSet *pstShortTermGopRefSet)
{
    pstShortTermGopRefSet->s8GopSize                    = 1;
    pstShortTermGopRefSet->stGopRefEntry[0].s8PocInGop  = 1;
    pstShortTermGopRefSet->stGopRefEntry[0].s8RefPoc[0] = 0;
    pstShortTermGopRefSet->stGopRefEntry[0].s8RefPoc[1] = 0;
}

static uint8 _DrvVencCtxCalcFactor(uint8 u8RemainPixel)
{
    uint8 u8Factor;
    uint8 u8Left;
    uint8 u8Decimal = 0;
    int   i;
    uint8 u8BasePixel = 64;

    if (u8RemainPixel == 0)
    {
        return 16;
    }
    if (u8RemainPixel <= 4)
    {
        return 255;
    }
    u8Factor = (u8BasePixel / u8RemainPixel) << 4;
    u8Left   = u8BasePixel % u8RemainPixel;
    for (i = 3; i >= 0; i--)
    {
        u8Left = u8Left << 1;
        if (u8Left >= u8RemainPixel)
        {
            u8Left -= u8RemainPixel;
            u8Decimal += 1 << i;
        }
    }
    return u8Factor + u8Decimal;
}

static void DrvVencCtxCalcSadFactor(uint32 u32SclWidth, uint32 u32SclHeight, uint8 *pu8RightFactor, uint8 *pu8BottomFactor, uint8 *pu8LastFactor)
{
    uint8 u8RightPixel  = u32SclWidth & 7;
    uint8 u8BottomPixel = u32SclHeight & 7;

    *pu8RightFactor  = _DrvVencCtxCalcFactor(u8RightPixel << 3);
    *pu8BottomFactor = _DrvVencCtxCalcFactor(u8BottomPixel << 3);
    if (u8RightPixel && u8BottomPixel)
    {
        *pu8LastFactor = _DrvVencCtxCalcFactor(u8RightPixel * u8BottomPixel);
    }
    else if (u8RightPixel)
    {
        *pu8LastFactor = *pu8RightFactor;
    }
    else if (u8BottomPixel)
    {
        *pu8LastFactor = *pu8BottomFactor;
    }
    else
    {
        *pu8LastFactor = 16;
    }
}

static E_VENC_SAD_SCALEDOWN _DrvVencCtxTransSadScaleMode(uint8 u8ScRatio)
{
    E_VENC_SAD_SCALEDOWN eSclRatio;

    switch (u8ScRatio)
    {
        case 1:
            eSclRatio = E_VENC_SAD_SC_MODE_0;
            break;
        case 2:
            eSclRatio = E_VENC_SAD_SC_MODE_1;
            break;
        case 4:
            eSclRatio = E_VENC_SAD_SC_MODE_2;
            break;
        case 8:
            eSclRatio = E_VENC_SAD_SC_MODE_3;
            break;
        default:
            VenLogE("trans sad scld mode %d invalid.\n", u8ScRatio);
            eSclRatio = E_VENC_SAD_SC_MODE_INVALID;
            break;
    }
    return eSclRatio;
}

static E_CODEC_RET _DrvVencAllocAligMixBuf(ST_DrvVencCtx *pstCtx, ST_HalSeqParam *pstSeqParam, ST_HalDpbBufPool *pstDpbBufPool)
{
    char           u8BufName[DRV_VENC_BUF_NAME_LEN] = {0};
    E_CODEC_RET    eRet                             = E_CODEC_RET_SUCCESS;
    int32          i;
    uint32         u32YWidthAlign        = 0;
    uint32         u32YHeighthAlign      = 0;
    uint32         u32YHeaderSize        = 0;
    uint32         u32UvWidthAlign       = 0;
    uint32         u32UvHeighthAlign     = 0;
    uint32         u32UvHeaderSize       = 0;
    uint32         u32YHeaderSizeBuf0    = 0;
    uint32         u32UvHeaderSizeBuf0   = 0;
    uint32         u32TmvpBufSize        = 0;
    uint32         u32SseBufSize         = 0;
    uint32         u32GopFaceFlagBufSize = 0;
    ST_VencBuf     stAlgMixBuf           = {0};
    ST_HalResParam *pstResParam          = &pstSeqParam->stResParam;
    uint8          u8TmvBuf              = pstSeqParam->u8TmvpEnable;
    uint64         u64PhyAddr;

    if (u8TmvBuf != 1 && !pstSeqParam->u8RefIfcEnable && !pstSeqParam->stDeflickerSeqParam.u8SeqDeflickerEnable)
    {
        return eRet;
    }
    if (pstSeqParam->u8RefIfcEnable)
    {
        u32YWidthAlign    = ((pstResParam->u16EncWidthAlign + 31) >> 5) << 5;
        u32YHeighthAlign  = DRV_VENC_ALIGN(pstResParam->u16EncHeightAlign, 64);
        u32UvWidthAlign   = ((pstResParam->u16EncWidthAlign + 63) >> 6) << 6;
        u32UvHeighthAlign = DRV_VENC_ALIGN(pstResParam->u16EncHeightAlign / 2, 64);
        u32YHeaderSize    = (u32YWidthAlign >> 5) * ((u32YHeighthAlign + (pstSeqParam->u8RecRefRingEnable ? 128 : 0)) >> 3) * 16;
        u32UvHeaderSize   = (u32UvWidthAlign >> 6) * ((u32UvHeighthAlign + (pstSeqParam->u8RecRefRingEnable ? 64 : 0)) >> 3) * 16;
    }
    if (u8TmvBuf == 1)
    {
        if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_HEVC)
        {
            u32TmvpBufSize = DRV_VENC_MIN_4K_NUM(((((pstResParam->u16EncWidthAlign + 63) >> 6) * 8 * ((pstResParam->u16EncHeightAlign + 63) >> 6) * 8 + 0xfff) >> 12) << 12);
        }
        else if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_AV1)
        {
            u32TmvpBufSize = DRV_VENC_MIN_4K_NUM(((((pstResParam->u16EncWidthAlign + 63) >> 6) * 8 * ((pstResParam->u16EncHeightAlign + 63) >> 6) * 32 + 0xfff) >> 12) << 12);
        }
    }
    u32YHeaderSizeBuf0    = (u32YWidthAlign >> 5) * (u32YHeighthAlign >> 3) * 16;
    u32UvHeaderSizeBuf0   = (u32UvWidthAlign >> 6) * (u32UvHeighthAlign >> 3) * 16;
    u32SseBufSize         = (((pstResParam->u16EncWidth + 31) >> 5) * ((pstResParam->u16EncHeight + 31) >> 5) * 4096 / 1024 + 63) / 64 * 64;
    u32GopFaceFlagBufSize = (((pstResParam->u16EncWidth + 31) >> 5) * ((pstResParam->u16EncHeight + 31) >> 5) * 1024 / 512 + 63) / 64 * 64;
    for (i = 0; i < pstDpbBufPool->s8PhyBufNum; i++)
    {
        if (pstSeqParam->u8RefIfcEnable)
        {
            if (!pstSeqParam->stDpbRps.stLongTerm.u8LongTermRefUpdate && pstSeqParam->stDpbRps.stLongTerm.u16LongTermPeriod && i == 0)
            {
                pstDpbBufPool->stPhyBufMap[i].stIfcHeaderBuf[0].u32Size = u32YHeaderSizeBuf0;
                pstDpbBufPool->stPhyBufMap[i].stIfcHeaderBuf[1].u32Size = u32UvHeaderSizeBuf0;
                stAlgMixBuf.u32Size += DRV_VENC_ALIGN(u32YHeaderSizeBuf0 + u32UvHeaderSizeBuf0, 64);
            }
            else
            {
                pstDpbBufPool->stPhyBufMap[i].stIfcHeaderBuf[0].u32Size = u32YHeaderSize;
                pstDpbBufPool->stPhyBufMap[i].stIfcHeaderBuf[1].u32Size = u32UvHeaderSize;
                stAlgMixBuf.u32Size += u32YHeaderSize + u32UvHeaderSize;
            }
        }
        else
        {
            pstDpbBufPool->stPhyBufMap[i].stIfcHeaderBuf[0].u32Size = 0;
            pstDpbBufPool->stPhyBufMap[i].stIfcHeaderBuf[1].u32Size = 0;
        }
        if (u8TmvBuf == 1)
        {
            pstSeqParam->stTmvpBuf[i].u32Size = u32TmvpBufSize;
            stAlgMixBuf.u32Size += u32TmvpBufSize;
        }
        pstSeqParam->stSseBuf[i].u32Size         = u32SseBufSize;
        pstSeqParam->stGopFaceFlagBuf[i].u32Size = u32GopFaceFlagBufSize;
        stAlgMixBuf.u32Size += u32SseBufSize + u32GopFaceFlagBufSize;
    }
    stAlgMixBuf.u32Size = DRV_VENC_BUF_SIZE(stAlgMixBuf.u32Size);
    CamOsSnprintf(u8BufName, sizeof(u8BufName), "%s_%d_%d", "ven_id2", pstCtx->u8VenDevId, pstCtx->stSeqParam.u8CtxId);
    eRet = DrvVenc50AllocateBuf(pstCtx->pDrvVencDev, pstCtx->u8CtxId, &stAlgMixBuf, NULL, u8BufName, 0);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogE("%s %d. alloc fbcd&tmvp buffer fail, size %x, name %s\n", VENC_FILE_NAME, 542, stAlgMixBuf.u32Size, u8BufName);
        return eRet;
    }
    pstSeqParam->stAlgMixBuf = stAlgMixBuf;
    u64PhyAddr               = stAlgMixBuf.u64PhyAddr;
    for (i = 0; i < pstDpbBufPool->s8PhyBufNum; i++)
    {
        pstDpbBufPool->stPhyBufMap[i].stIfcHeaderBuf[0].u64PhyAddr = pstSeqParam->u8RefIfcEnable ? u64PhyAddr : 0;
        pstDpbBufPool->stPhyBufMap[i].stIfcHeaderBuf[0].pVirtAddr  = NULL;
        u64PhyAddr += pstDpbBufPool->stPhyBufMap[i].stIfcHeaderBuf[0].u32Size;
        pstDpbBufPool->stPhyBufMap[i].stIfcHeaderBuf[1].u64PhyAddr = pstSeqParam->u8RefIfcEnable ? u64PhyAddr : 0;
        pstDpbBufPool->stPhyBufMap[i].stIfcHeaderBuf[1].pVirtAddr  = NULL;
        u64PhyAddr += pstDpbBufPool->stPhyBufMap[i].stIfcHeaderBuf[1].u32Size;
        pstSeqParam->stTmvpBuf[i].u64PhyAddr = (u8TmvBuf == 1) ? u64PhyAddr : 0;
        pstSeqParam->stTmvpBuf[i].pVirtAddr  = NULL;
        u64PhyAddr += pstSeqParam->stTmvpBuf[i].u32Size;
        pstSeqParam->stSseBuf[i].u64PhyAddr = u64PhyAddr;
        pstSeqParam->stSseBuf[i].pVirtAddr  = NULL;
        u64PhyAddr += pstSeqParam->stSseBuf[i].u32Size;
        pstSeqParam->stGopFaceFlagBuf[i].u64PhyAddr = u64PhyAddr;
        pstSeqParam->stGopFaceFlagBuf[i].pVirtAddr  = NULL;
        u64PhyAddr += pstSeqParam->stGopFaceFlagBuf[i].u32Size;
    }
    return eRet;
}

static E_CODEC_RET _DrvVencAllocInstMixBuf(ST_DrvVencCtx *pstCtx, ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    ST_HalCurFrameRcInfo *pstCurFrameRcInfo               = &pstFrameParam->stCurFrameRcInfo;
    char                 u8BufName[DRV_VENC_BUF_NAME_LEN] = {0};
    E_CODEC_RET          eRet;
    ST_VencBuf           stInstMixBuf = {0};
    int                  i;
    uint64               u64PhyAddr;
    void                 *pVirAddr;

    pstSeqParam->stHeaderBuf.u32Size = DRV_VENC_HEADER_SIZE;
    stInstMixBuf.u32Size += pstSeqParam->stHeaderBuf.u32Size;
    pstSeqParam->stRiscvFrameBuf.u32Size = DRV_VENC_RISCV_FRAME_SIZE;
    stInstMixBuf.u32Size += pstSeqParam->stRiscvFrameBuf.u32Size;
    for (i = 0; i < DRV_VENC_REENC_NUM; i++)
    {
        pstCurFrameRcInfo->stReEncodeParam[i].u32Size = DRV_VENC_REENCODE_SIZE;
        stInstMixBuf.u32Size += pstCurFrameRcInfo->stReEncodeParam[i].u32Size;
    }
    pstSeqParam->stScalingListBuf.u32Size = DRV_VENC_SCALING_LIST_SIZE;
    stInstMixBuf.u32Size += pstSeqParam->stScalingListBuf.u32Size;
    pstSeqParam->stCmdqBufInfo.stCmdqBuf.u32Size = 0;
    stInstMixBuf.u32Size += pstSeqParam->stCmdqBufInfo.stCmdqBuf.u32Size;
    pstSeqParam->stSadResultBuf.u32Size = 0;
    stInstMixBuf.u32Size += pstSeqParam->stSadResultBuf.u32Size;
    if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_AVC || pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_HEVC)
    {
        ST_HalResParam *pstResParam = &pstSeqParam->stResParam;
        u32            u32Size;

        u32Size                             = ((pstResParam->u16EncWidthAlign + 31) >> 5) * ((pstResParam->u16EncHeightAlign + 31) >> 5);
        u32Size                             = ((u32Size + 127) >> 7) * 128 * 128 / 128;
        pstSeqParam->stPmvBufInfo.u32Size   = DRV_VENC_ALIGN(u32Size + 128, 0x1000);
        stInstMixBuf.u32Size += pstSeqParam->stPmvBufInfo.u32Size;
    }
    else
    {
        CamOsMemset(&pstSeqParam->stPmvBufInfo, 0, sizeof(ST_VencBuf));
    }
    stInstMixBuf.u32Size = DRV_VENC_BUF_SIZE(stInstMixBuf.u32Size);
    CamOsSnprintf(u8BufName, sizeof(u8BufName), "%s_%d_%d", "ven_id3", pstCtx->u8VenDevId, pstCtx->stSeqParam.u8CtxId);
    eRet = DrvVenc50AllocateBuf(pstCtx->pDrvVencDev, pstCtx->u8CtxId, &stInstMixBuf, NULL, u8BufName, 1);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogE("%s %d. alloc dump reg buffer fail, size %x, name %s\n", VENC_FILE_NAME, 774, stInstMixBuf.u32Size, u8BufName);
        return eRet;
    }
    pstSeqParam->stInstMixBuf = stInstMixBuf;
    u64PhyAddr                = stInstMixBuf.u64PhyAddr;
    pVirAddr                  = stInstMixBuf.pVirtAddr;
    CamOsMemset(pVirAddr, 0, pstSeqParam->stInstMixBuf.u32Size);
    DRV_VENC_FLUSH(pstSeqParam->funcFlushCacheCb, pstSeqParam->stInstMixBuf.pVirtAddr, pstSeqParam->stInstMixBuf.u32Size);
    pstSeqParam->stHeaderBuf.u64PhyAddr = u64PhyAddr;
    pstSeqParam->stHeaderBuf.pVirtAddr  = pVirAddr;
    u64PhyAddr += pstSeqParam->stHeaderBuf.u32Size;
    pVirAddr += pstSeqParam->stHeaderBuf.u32Size;
    pstSeqParam->stRiscvFrameBuf.u64PhyAddr = u64PhyAddr;
    pstSeqParam->stRiscvFrameBuf.pVirtAddr  = pVirAddr;
    u64PhyAddr += pstSeqParam->stRiscvFrameBuf.u32Size;
    pVirAddr += pstSeqParam->stRiscvFrameBuf.u32Size;
    pstCurFrameRcInfo->stReEncodeParam[0].u64PhyAddr = u64PhyAddr;
    pstCurFrameRcInfo->stReEncodeParam[0].pVirtAddr  = pVirAddr;
    for (i = 1; i < DRV_VENC_REENC_NUM; i++)
    {
        u64PhyAddr += pstCurFrameRcInfo->stReEncodeParam[i - 1].u32Size;
        pVirAddr += pstCurFrameRcInfo->stReEncodeParam[i - 1].u32Size;
        pstCurFrameRcInfo->stReEncodeParam[i].u64PhyAddr = u64PhyAddr;
        pstCurFrameRcInfo->stReEncodeParam[i].pVirtAddr  = pVirAddr;
    }
    u64PhyAddr += pstCurFrameRcInfo->stReEncodeParam[3].u32Size;
    pVirAddr += pstCurFrameRcInfo->stReEncodeParam[3].u32Size;
    pstSeqParam->stScalingListBuf.u64PhyAddr = u64PhyAddr;
    pstSeqParam->stScalingListBuf.pVirtAddr  = pVirAddr;
    u64PhyAddr += pstSeqParam->stScalingListBuf.u32Size;
    pVirAddr += pstSeqParam->stScalingListBuf.u32Size;
    pstSeqParam->stCmdqBufInfo.stCmdqBuf.u64PhyAddr = u64PhyAddr;
    pstSeqParam->stCmdqBufInfo.stCmdqBuf.pVirtAddr  = pVirAddr;
    u64PhyAddr += pstSeqParam->stCmdqBufInfo.stCmdqBuf.u32Size;
    pVirAddr += pstSeqParam->stCmdqBufInfo.stCmdqBuf.u32Size;
    pstSeqParam->stSadResultBuf.u64PhyAddr = u64PhyAddr;
    pstSeqParam->stSadResultBuf.pVirtAddr  = pVirAddr;
    u64PhyAddr += pstSeqParam->stSadResultBuf.u32Size;
    pVirAddr += pstSeqParam->stSadResultBuf.u32Size;
    CamOsMemset(pstSeqParam->stRdoCdfTableBuf, 0, sizeof(pstSeqParam->stRdoCdfTableBuf));
    CamOsMemset(pstSeqParam->stEntropyCdfTableBuf, 0, sizeof(pstSeqParam->stEntropyCdfTableBuf));
    if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_AVC || pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_HEVC)
    {
        u64PhyAddr += pstSeqParam->stEntropyCdfTableBuf[1].u32Size;
        pVirAddr += pstSeqParam->stEntropyCdfTableBuf[1].u32Size;
        pstSeqParam->stPmvBufInfo.u64PhyAddr = u64PhyAddr;
        pstSeqParam->stPmvBufInfo.pVirtAddr  = pVirAddr;
    }
    return eRet;
}

static E_CODEC_RET _DrvVencCtxCheckScdnParam(ST_HalSeqParam *pstSeqParam, uint16 u16OutYuvWidth, uint16 u16OutYuvHeight)
{
    uint16 u16InWidth;
    uint16 u16InHeight;

    if (u16OutYuvWidth == 0 || u16OutYuvHeight == 0)
    {
        VenLogW("%s %d. output yuv res(%dx%d) invalid\n", VENC_FILE_NAME, 131, u16OutYuvWidth, u16OutYuvHeight);
        return E_CODEC_RET_FAIL;
    }
    if (u16OutYuvWidth < DRV_VENC_SCDN_MIN_SIZE || u16OutYuvHeight < DRV_VENC_SCDN_MIN_SIZE)
    {
        VenLogW("%s %d. scaling output (%dx%d) is too small\n", VENC_FILE_NAME, 137, u16OutYuvWidth, u16OutYuvHeight);
        return E_CODEC_RET_FAIL;
    }
    u16InWidth  = pstSeqParam->stResParam.u16EncWidth;
    u16InHeight = pstSeqParam->stResParam.u16EncHeight;
    if (u16InWidth < u16OutYuvWidth || u16InHeight < u16OutYuvHeight)
    {
        VenLogW("%s %d. not support scaling up, (%dx%d)->(%dx%d)\n", VENC_FILE_NAME, 143, u16InWidth, u16InHeight, u16OutYuvWidth, u16OutYuvHeight);
        return E_CODEC_RET_FAIL;
    }
    if (u16OutYuvWidth % 2 || u16OutYuvHeight % 2)
    {
        VenLogW("%s %d. output yuv width:%d need be %d pixel align, height:%d need be %d pixel align\n", VENC_FILE_NAME, 149, u16OutYuvWidth, 2, u16OutYuvHeight, 2);
        return E_CODEC_RET_FAIL;
    }
    if (u16InWidth > u16OutYuvWidth * DRV_VENC_SCDN_MAX_SCALE || u16InHeight > u16OutYuvHeight * DRV_VENC_SCDN_MAX_SCALE)
    {
        VenLogW("input (%dx%d) output(%dx%d), and scaling w/h ratio only support max %d times\n", u16InWidth, u16InHeight, u16OutYuvWidth, u16OutYuvHeight, DRV_VENC_SCDN_MAX_SCALE);
        return -1;
    }
    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _DrvVencCtxCheckScdnOutputBuff(ST_HalSeqParam *pstSeqParam, uint16 u16OutYuvWidth, uint16 u16OutYuvHeight)
{
    ST_HalEncScdnInfo *pstScdnInfo = &pstSeqParam->stScdnInfo;

    if (pstScdnInfo->u16OutputBuffStrideY == 0 || pstScdnInfo->u16OutputBuffStrideC == 0)
    {
        VenLogW("%s %d. output stride %u %u is 0!\n", VENC_FILE_NAME, 79, pstScdnInfo->u16OutputBuffStrideY, pstScdnInfo->u16OutputBuffStrideC);
        return E_CODEC_RET_FAIL;
    }
    if (pstScdnInfo->u16OutputBuffStrideY % 16 || pstScdnInfo->u16OutputBuffStrideC % 16)
    {
        VenLogW("%s %d. output stride %u %u need 16 align\n", VENC_FILE_NAME, 87, pstScdnInfo->u16OutputBuffStrideY, pstScdnInfo->u16OutputBuffStrideC);
        return E_CODEC_RET_FAIL;
    }
    if (pstScdnInfo->u16OutputBuffStrideY < u16OutYuvWidth || pstScdnInfo->u16OutputBuffStrideC < u16OutYuvWidth)
    {
        VenLogW("%s %d. output stride %u %u need > output width %d\n", VENC_FILE_NAME, 94, pstScdnInfo->u16OutputBuffStrideY, pstScdnInfo->u16OutputBuffStrideC, u16OutYuvWidth);
        return E_CODEC_RET_FAIL;
    }
    if (pstScdnInfo->u64OutputBuffBaseY == 0 || pstScdnInfo->u64OutputBuffBaseC == 0)
    {
        VenLogW("%s %d. output buf addr 0x%llx 0x%llx is 0!\n", VENC_FILE_NAME, 101, pstScdnInfo->u64OutputBuffBaseY, pstScdnInfo->u64OutputBuffBaseC);
        return E_CODEC_RET_FAIL;
    }
    if ((pstScdnInfo->u64OutputBuffBaseY < pstScdnInfo->u64OutputBuffBaseC && pstScdnInfo->u64OutputBuffBaseY + (uint64)pstScdnInfo->u16OutputBuffStrideY * u16OutYuvHeight > pstScdnInfo->u64OutputBuffBaseC)
        || (pstScdnInfo->u64OutputBuffBaseC < pstScdnInfo->u64OutputBuffBaseY && pstScdnInfo->u64OutputBuffBaseC + (uint64)pstScdnInfo->u16OutputBuffStrideC * u16OutYuvHeight / 2 > pstScdnInfo->u64OutputBuffBaseY))
    {
        VenLogW("%s %d. output buff y addr:0x%llx stride:%d height:%d, buff c add:0x%llx stride:%d overlay.\n", VENC_FILE_NAME, 111, pstScdnInfo->u64OutputBuffBaseY, pstScdnInfo->u16OutputBuffStrideY, u16OutYuvHeight,
                pstScdnInfo->u64OutputBuffBaseC, pstScdnInfo->u16OutputBuffStrideC);
        return E_CODEC_RET_FAIL;
    }
    return E_CODEC_RET_SUCCESS;
}

static void _DrvVencCtxGetDdaOutSize(ST_HalSeqParam *pstSeqParam)
{
    ST_HalEncScdnInfo *pstScdnInfo = &pstSeqParam->stScdnInfo;
    uint16            u16InWidth   = pstScdnInfo->u16InputWidth;
    uint16            u16InHeight  = pstScdnInfo->u16InputHeight;
    uint16            u16OutWidth  = pstScdnInfo->u16OutputWidth;
    uint16            u16OutHeight = pstScdnInfo->u16OutputHeight;
    uint8             u8HDdaMode;
    uint8             u8VDdaMode;

    if (pstScdnInfo->eScdnMode == E_VENC_SCDN_MODE_FORCE_DDA)
    {
        pstScdnInfo->stDdaInfo.u16DdaOutWidth  = u16OutWidth;
        pstScdnInfo->stDdaInfo.u16DdaOutHeight = u16OutHeight;
    }
    else if (pstScdnInfo->eScdnMode == E_VENC_SCDN_MODE_AUTO || pstScdnInfo->eScdnMode == E_VENC_SCDN_MODE_FORCE_HVSD)
    {
        u8HDdaMode = u16InWidth > u16OutWidth * 4;
        u8VDdaMode = u16InHeight > u16OutHeight * 4;
        if (!u8HDdaMode && !u8VDdaMode)
        {
            pstScdnInfo->stDdaInfo.u16DdaOutWidth  = u16InWidth;
            pstScdnInfo->stDdaInfo.u16DdaOutHeight = u16InHeight;
        }
        else if (u16OutWidth >= DRV_VENC_DDA_LINE_WIDTH)
        {
            pstScdnInfo->stDdaInfo.u16DdaOutWidth  = u16OutWidth;
            pstScdnInfo->stDdaInfo.u16DdaOutHeight = u16OutHeight;
            VenLogW("%s %d. output width %d>=%d, force dda\n", VENC_FILE_NAME, 203, u16OutWidth, DRV_VENC_DDA_LINE_WIDTH);
        }
        else
        {
            if (u8HDdaMode)
            {
                pstScdnInfo->stDdaInfo.u16DdaOutWidth = u16OutWidth * 4 > DRV_VENC_DDA_LINE_WIDTH ? DRV_VENC_DDA_LINE_WIDTH : u16OutWidth * 4;
            }
            else
            {
                pstScdnInfo->stDdaInfo.u16DdaOutWidth = u16InWidth > DRV_VENC_DDA_LINE_WIDTH ? DRV_VENC_DDA_LINE_WIDTH : u16InWidth;
            }
            pstScdnInfo->stDdaInfo.u16DdaOutHeight = u8VDdaMode ? u16OutHeight * 4 : u16InHeight;
        }
    }
    else if (pstScdnInfo->eScdnMode == E_VENC_SCDN_MODE_SYNC_SCL)
    {
        u8HDdaMode                             = u16InWidth > u16OutWidth * 2;
        u8VDdaMode                             = u16InHeight > u16OutHeight * 2;
        pstScdnInfo->stDdaInfo.u16DdaOutWidth  = u8HDdaMode ? u16OutWidth : u16InWidth;
        pstScdnInfo->stDdaInfo.u16DdaOutHeight = u8VDdaMode ? u16OutHeight : u16InHeight;
        if (!u8HDdaMode && u8VDdaMode && u16InWidth != u16OutWidth && u16InWidth > DRV_VENC_DDA_LINE_WIDTH)
        {
            pstScdnInfo->stDdaInfo.u16DdaOutWidth = u16OutWidth;
        }
        else if (u8HDdaMode && !u8VDdaMode && u16InHeight != u16OutHeight && u16OutWidth > DRV_VENC_DDA_LINE_WIDTH)
        {
            pstScdnInfo->stDdaInfo.u16DdaOutHeight = u16OutHeight;
        }
    }
}

static uint32 _DrvVencCtxCalcHvsdBestRatio(uint16 u16HvsdIn, uint16 u16HvsdOut)
{
    uint64 u64Temp;
    uint64 u64Temp2 = 0;

    u64Temp = (uint64)(u16HvsdIn - 1) << 20;
    return CamOsMathDivU64(u64Temp, u16HvsdOut - 1, &u64Temp2) - 1;
}

static void _DrvVencCtxSetHvsdSubInfo(ST_DrvVencCtx *pstCtx, ST_HalEncHvsdSubInfo *pstSubInfo, uint16 u16InSize, uint16 u16OutSize, uint32 u32ScdnMode, uint8 u8Idx)
{
    ST_DrvVencDev *pstVencDev;
    uint8         u8TableIdx;

    if (u16InSize != u16OutSize && u16InSize != 0)
    {
        pstVencDev              = pstCtx->pDrvVencDev;
        pstSubInfo->u32Ratio    = _DrvVencCtxCalcHvsdBestRatio(u16InSize, u16OutSize);
        pstSubInfo->eFilterMode = (u32ScdnMode >> 4) & 0xf;
        if (pstSubInfo->eFilterMode == E_VENC_HVSD_FILTER_MODE_BICUBIC)
        {
            pstSubInfo->eFilterSource = (u32ScdnMode >> 8) & 0x3;
        }
        if (pstSubInfo->eFilterSource == E_VENC_HVSD_FILTER_SRC_FROM_SRAM)
        {
            u8TableIdx = _DrvVencCtxGetHvsdTableIdx(pstCtx, (u16InSize << 20) / u16OutSize);
            if (u8TableIdx < DRV_VENC_HVSD_TABLE_NUM)
            {
                pstSubInfo->u8TableId = u8TableIdx;
                pstSubInfo->pu8Table  = pstVencDev->pau8VencHvsdFilterTable[u8TableIdx][u8Idx];
            }
            else
            {
                pstSubInfo->eFilterSource = E_VENC_HVSD_FILTER_SRC_FIXED_LUT;
            }
        }
    }
}

static void _DrvVencCtxSetHvsdConfig(ST_DrvVencCtx *pstCtx, ST_HalSeqParam *pstSeqParam, uint32 u32ScdnMode)
{
    ST_HalEncScdnInfo *pstScdnInfo = &pstSeqParam->stScdnInfo;

    _DrvVencCtxSetHvsdSubInfo(pstCtx, &pstScdnInfo->stHvsdInfo.stHsdInfo, pstScdnInfo->stDdaInfo.u16DdaOutWidth, pstScdnInfo->stHvsdInfo.stHsdInfo.u16OutSize, u32ScdnMode, 0);
    _DrvVencCtxSetHvsdSubInfo(pstCtx, &pstScdnInfo->stHvsdInfo.stVsdInfo, pstScdnInfo->stDdaInfo.u16DdaOutHeight, pstScdnInfo->stHvsdInfo.stVsdInfo.u16OutSize, u32ScdnMode, 1);
}

static E_CODEC_RET _DrvVencCtxSetScdnConfig(ST_DrvVencCtx *pstCtx, ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    uint16            u16OutputWidth  = pstFrameParam->u16OutputWidth;
    uint16            u16OutputHeight = pstFrameParam->u16OutputHeight;
    E_CODEC_RET       eRet;
    ST_HalEncScdnInfo *pstScdnInfo = &pstSeqParam->stScdnInfo;

    eRet = _DrvVencCtxCheckScdnParam(pstSeqParam, u16OutputWidth, u16OutputHeight);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogW("%s %d. need check ctx:%d bind inst or output yuv resolution\n", VENC_FILE_NAME, 368, pstCtx->stSeqParam.u8CtxId);
        CamOsMemset(pstScdnInfo, 0, sizeof(ST_HalEncScdnInfo));
        pstFrameParam->u8OutputYuv = 0;
        return eRet;
    }
    eRet = _DrvVencCtxCheckScdnOutputBuff(pstSeqParam, u16OutputWidth, u16OutputHeight);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogW("%s %d. need check ctx:%d output yuv buff\n", VENC_FILE_NAME, 376, pstCtx->stSeqParam.u8CtxId);
        CamOsMemset(pstScdnInfo, 0, sizeof(ST_HalEncScdnInfo));
        pstFrameParam->u8OutputYuv = 0;
        return eRet;
    }
    if (pstScdnInfo->u16InputWidth == pstSeqParam->stResParam.u16EncWidth && pstScdnInfo->u16InputHeight == pstSeqParam->stResParam.u16EncHeight && pstScdnInfo->u16OutputWidth == u16OutputWidth
        && pstScdnInfo->u16OutputHeight == u16OutputHeight)
    {
        return eRet;
    }
    CamOsMemset(&pstScdnInfo->stDdaInfo, 0, sizeof(ST_HalEncDdaInfo));
    CamOsMemset(&pstScdnInfo->stHvsdInfo, 0, sizeof(ST_HalEncHvsdInfo));
    pstScdnInfo->u8ByPassMode = pstSeqParam->stResParam.u16EncWidth == u16OutputWidth && pstSeqParam->stResParam.u16EncHeight == u16OutputHeight;
    if (u16OutputWidth > DRV_VENC_SCDN_MAX_WIDTH && !pstScdnInfo->u8ByPassMode)
    {
        VenLogW("%s %d. output yuv width:%d>%d\n", VENC_FILE_NAME, 412, u16OutputWidth, DRV_VENC_SCDN_MAX_WIDTH);
        CamOsMemset(pstScdnInfo, 0, sizeof(ST_HalEncScdnInfo));
        pstFrameParam->u8OutputYuv = 0;
        return E_CODEC_RET_FAIL;
    }
    pstScdnInfo->u16InputWidth   = pstSeqParam->stResParam.u16EncWidth;
    pstScdnInfo->u16InputHeight  = pstSeqParam->stResParam.u16EncHeight;
    pstScdnInfo->u16OutputWidth  = u16OutputWidth;
    pstScdnInfo->u16OutputHeight = u16OutputHeight;
    pstScdnInfo->eScdnMode       = g_u32ScdnMode & 0xf;
    if (!pstScdnInfo->u8ByPassMode)
    {
        _DrvVencCtxGetDdaOutSize(pstSeqParam);
        _DrvVencCtxSetDdaConfig(pstSeqParam);
        pstScdnInfo->stHvsdInfo.stHsdInfo.u16OutSize = pstScdnInfo->u16OutputWidth;
        pstScdnInfo->stHvsdInfo.stVsdInfo.u16OutSize = pstScdnInfo->u16OutputHeight;
        _DrvVencCtxSetHvsdConfig(pstCtx, pstSeqParam, g_u32ScdnMode);
    }
    pstScdnInfo->u8Avg444To420 = 1;
    return eRet;
}

static E_CODEC_RET _DrvVencFreeInstBuf(ST_DrvVencCtx *pstCtx)
{
    ST_HalSeqParam   *pstSeqParam   = &pstCtx->stSeqParam;
    ST_HalDpbBufPool *pstDpbBufPool = &pstSeqParam->stDpbBufPool;
    int32            i;
    int8             s8BufNum = pstDpbBufPool->s8PhyBufNum;

    if (pstSeqParam->stAlgMixBuf.u32Size != 0)
    {
        DrvVenc50FreeBuf(pstCtx->pDrvVencDev, pstCtx->u8CtxId, &pstSeqParam->stAlgMixBuf, NULL);
    }
    CamOsMemset(&pstSeqParam->stAlgMixBuf, 0, sizeof(ST_VencBuf));
    if (pstDpbBufPool->u8LtrISaveBuf)
    {
        if (pstDpbBufPool->stPhyBufMap[0].stDpbBuf[1].u32Size != 0)
        {
            DrvVenc50FreeBuf(pstCtx->pDrvVencDev, pstCtx->u8CtxId, &pstDpbBufPool->stPhyBufMap[0].stDpbBuf[1], NULL);
        }
        pstDpbBufPool->u8LtrISaveBuf = 0;
    }
    else
    {
        for (i = 0; i < s8BufNum; i++)
        {
            if (pstDpbBufPool->stPhyBufMap[i].stDpbBuf[1].u32Size != 0)
            {
                DrvVenc50FreeBuf(pstCtx->pDrvVencDev, pstCtx->u8CtxId, &pstDpbBufPool->stPhyBufMap[i].stDpbBuf[1], NULL);
            }
        }
    }
    for (i = 0; i < s8BufNum; i++)
    {
        CamOsMemset(&pstDpbBufPool->stPhyBufMap[i].stIfcHeaderBuf[0], 0, sizeof(ST_VencBuf));
        CamOsMemset(&pstDpbBufPool->stPhyBufMap[i].stIfcHeaderBuf[1], 0, sizeof(ST_VencBuf));
        CamOsMemset(&pstSeqParam->stTmvpBuf[i], 0, sizeof(ST_VencBuf));
        CamOsMemset(&pstDpbBufPool->stPhyBufMap[i].stDpbBuf[0], 0, sizeof(ST_VencBuf));
        CamOsMemset(&pstDpbBufPool->stPhyBufMap[i].stDpbBuf[1], 0, sizeof(ST_VencBuf));
        CamOsMemset(&pstSeqParam->stSseBuf[i], 0, sizeof(ST_VencBuf));
        CamOsMemset(&pstSeqParam->stGopFaceFlagBuf[i], 0, sizeof(ST_VencBuf));
    }
    if (pstSeqParam->stInstMixBuf.u32Size != 0)
    {
        DrvVenc50FreeBuf(pstCtx->pDrvVencDev, pstCtx->u8CtxId, &pstSeqParam->stInstMixBuf, NULL);
    }
    CamOsMemset(&pstSeqParam->stInstMixBuf, 0, sizeof(ST_VencBuf));
    CamOsMemset(&pstSeqParam->stHeaderBuf, 0, sizeof(ST_VencBuf));
    CamOsMemset(&pstSeqParam->stSadResultBuf, 0, sizeof(ST_VencBuf));
    if (pstSeqParam->pUserData != NULL)
    {
        VEN_MEM_FREE(pstSeqParam->pUserData, 1);
        pstSeqParam->s16UserDataTotalSize = 0;
        pstSeqParam->s16UserDataSize      = 0;
        pstSeqParam->s16UserDataCnt       = 0;
    }
    if (pstSeqParam->pUserData != NULL)
    {
        VEN_MEM_FREE(pstSeqParam->pUserData, 1);
        pstSeqParam->s16UserDataTotalSize = 0;
        pstSeqParam->s16UserDataSize      = 0;
        pstSeqParam->s16UserDataCnt       = 0;
    }
    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _DrvVencAllocRefBuf(ST_DrvVencCtx *pstCtx, ST_HalSeqParam *pstSeqParam, ST_HalDpbBufPool *pstDpbBufPool)
{
    ST_HalResParam *pstResParam = &pstSeqParam->stResParam;
    uint32         u32ReconFbYSize;
    uint32         u32ReconFbUvSize;
    uint32         u32ReconFbYSizeBuf0;
    uint32         u32ReconFbUvSizeBuf0;
    uint32         u32YRatio, u32UvRatio;
    int            i;
    char           u8BufName[DRV_VENC_BUF_NAME_LEN] = {0};
    E_CODEC_RET    eRet                             = E_CODEC_RET_SUCCESS;
    ST_VencBuf     stRefBuf;

    pstDpbBufPool->u8SaveBuf = pstSeqParam->u8RefIfcEnable;
    if (pstSeqParam->u8RefIfcEnable && pstSeqParam->u8RecRefRingEnable && !pstSeqParam->stDpbRps.stLongTerm.u8LongTermRefUpdate && pstSeqParam->stDpbRps.stLongTerm.u16LongTermPeriod)
    {
        pstDpbBufPool->u8LtrISaveBuf = 1;
        u32YRatio                    = 100;
        u32UvRatio                   = DRV_VENC_LTR_UV_RATIO;
    }
    else
    {
        pstDpbBufPool->u8LtrISaveBuf = 0;
        if (pstDpbBufPool->u8SaveBuf)
        {
            u32YRatio  = pstSeqParam->u8RecYRatio;
            u32UvRatio = pstSeqParam->u8RecUvRatio;
        }
        else
        {
            u32YRatio  = 100;
            u32UvRatio = 100;
        }
    }
    u32ReconFbYSize = ((pstResParam->u16EncWidthAlign + 31) >> 5) * ((pstResParam->u16EncHeightAlign + 31) >> 5) * 1024;
    if (u32YRatio != 100)
    {
        u32ReconFbYSize = u32ReconFbYSize / 100 * u32YRatio;
    }
    u32ReconFbYSizeBuf0 = DRV_VENC_ALIGN(u32ReconFbYSize, 64);
    u32ReconFbUvSize    = (((pstResParam->u16EncWidthAlign + 63) >> 6) << 6) * (((pstResParam->u16EncHeightAlign + 31) >> 5) << 4);
    if (u32UvRatio != 100)
    {
        u32ReconFbUvSize = u32ReconFbUvSize / 100 * u32UvRatio;
    }
    u32ReconFbUvSizeBuf0 = DRV_VENC_ALIGN(u32ReconFbUvSize, 64);
    u32ReconFbYSize      = u32ReconFbYSizeBuf0 + (pstSeqParam->u8RecRefRingEnable ? 128 : 0) * ((pstResParam->u16EncWidthAlign + 31) >> 5) * 32;
    u32ReconFbUvSize     = DRV_VENC_ALIGN(u32ReconFbUvSizeBuf0 + (((pstSeqParam->u8RecRefRingEnable ? 128 : 0) * (((pstResParam->u16EncWidthAlign + 63) >> 6) << 6)) >> 1), 64);
    if (u32ReconFbYSize < u32ReconFbUvSize)
    {
        VenLogOut("u32ReconFbYSize must >= u32ReconFbUvSize, y%u vs uv%u\n", u32ReconFbYSize, u32ReconFbUvSize);
        return E_CODEC_RET_FAIL;
    }
    pstDpbBufPool->u32ReconFbYSizeBuf0  = u32ReconFbYSizeBuf0;
    pstDpbBufPool->u32ReconFbUvSizeBuf0 = u32ReconFbUvSizeBuf0;
    pstDpbBufPool->u32ReconFbYSize      = u32ReconFbYSize;
    pstDpbBufPool->u32ReconFbUvSize     = u32ReconFbUvSize;
    if (pstDpbBufPool->u8LtrISaveBuf)
    {
        uint32 u32YSize  = DRV_VENC_BUF_SIZE(u32ReconFbYSizeBuf0 + u32ReconFbYSize);
        uint32 u32UvSize = DRV_VENC_BUF_SIZE(u32ReconFbUvSizeBuf0 + u32ReconFbUvSize);

        CamOsSnprintf(u8BufName, sizeof(u8BufName), "%s_%d_%d_%d", "ven_id0", pstCtx->u8VenDevId, pstCtx->stSeqParam.u8CtxId, 0);
        stRefBuf.u32Size = u32YSize + u32UvSize;
        eRet             = DrvVenc50AllocateBuf(pstCtx->pDrvVencDev, pstCtx->u8CtxId, &stRefBuf, NULL, u8BufName, 0);
        if (eRet != E_CODEC_RET_SUCCESS)
        {
            VenLogE("%s %d. alloc rec buffer fail, size %x, name %s\n", VENC_FILE_NAME, 645, stRefBuf.u32Size, u8BufName);
            return eRet;
        }
        pstDpbBufPool->stPhyBufMap[0].stDpbBuf[1].u32Size    = u32UvSize;
        pstDpbBufPool->stPhyBufMap[0].stDpbBuf[1].u64PhyAddr = stRefBuf.u64PhyAddr;
        pstDpbBufPool->stPhyBufMap[1].stDpbBuf[1].u32Size    = u32ReconFbUvSize;
        pstDpbBufPool->stPhyBufMap[1].stDpbBuf[1].u64PhyAddr = stRefBuf.u64PhyAddr + u32ReconFbUvSizeBuf0;
        pstDpbBufPool->stPhyBufMap[0].stDpbBuf[0].u32Size    = u32YSize;
        pstDpbBufPool->stPhyBufMap[0].stDpbBuf[0].u64PhyAddr = stRefBuf.u64PhyAddr + u32UvSize;
        pstDpbBufPool->stPhyBufMap[1].stDpbBuf[0].u32Size    = u32ReconFbYSize;
        pstDpbBufPool->stPhyBufMap[1].stDpbBuf[0].u64PhyAddr = pstDpbBufPool->stPhyBufMap[0].stDpbBuf[0].u64PhyAddr + u32ReconFbYSizeBuf0;
    }
    else
    {
        for (i = 0; i < pstDpbBufPool->s8PhyBufNum; i++)
        {
            CamOsSnprintf(u8BufName, sizeof(u8BufName), "%s_%d_%d_%d", "ven_id0", pstCtx->u8VenDevId, pstCtx->stSeqParam.u8CtxId, i);
            if (!pstSeqParam->stDpbRps.stLongTerm.u8LongTermRefUpdate && pstSeqParam->stDpbRps.stLongTerm.u16LongTermPeriod && i == 0)
            {
                pstDpbBufPool->stPhyBufMap[i].stDpbBuf[1].u32Size = u32ReconFbUvSizeBuf0;
                stRefBuf.u32Size                                  = DRV_VENC_BUF_SIZE(u32ReconFbYSizeBuf0 + u32ReconFbUvSizeBuf0);
                pstDpbBufPool->stPhyBufMap[i].stDpbBuf[0].u32Size = u32ReconFbYSizeBuf0;
            }
            else
            {
                pstDpbBufPool->stPhyBufMap[i].stDpbBuf[1].u32Size = u32ReconFbUvSize;
                stRefBuf.u32Size                                  = DRV_VENC_BUF_SIZE(u32ReconFbYSize + u32ReconFbUvSize);
                pstDpbBufPool->stPhyBufMap[i].stDpbBuf[0].u32Size = u32ReconFbYSize;
            }
            eRet = DrvVenc50AllocateBuf(pstCtx->pDrvVencDev, pstCtx->u8CtxId, &stRefBuf, NULL, u8BufName, 0);
            if (eRet != E_CODEC_RET_SUCCESS)
            {
                CamOsMemset(&pstDpbBufPool->stPhyBufMap[i], 0, sizeof(pstDpbBufPool->stPhyBufMap[i]));
                VenLogE("%s %d. alloc rec buffer fail, size %x, name %s\n", VENC_FILE_NAME, 690, stRefBuf.u32Size, u8BufName);
                return eRet;
            }
            pstDpbBufPool->stPhyBufMap[i].stDpbBuf[1].pVirtAddr  = NULL;
            pstDpbBufPool->stPhyBufMap[i].stDpbBuf[1].u64PhyAddr = stRefBuf.u64PhyAddr;
            pstDpbBufPool->stPhyBufMap[i].stDpbBuf[0].pVirtAddr  = NULL;
            pstDpbBufPool->stPhyBufMap[i].stDpbBuf[0].u64PhyAddr = stRefBuf.u64PhyAddr + pstDpbBufPool->stPhyBufMap[i].stDpbBuf[1].u32Size;
        }
    }
    return eRet;
}

static E_CODEC_RET _DrvVencAllocInstBuf(ST_DrvVencCtx *pstCtx)
{
    ST_HalSeqParam   *pstSeqParam   = &pstCtx->stSeqParam;
    ST_HalFrameParam *pstFrameParam = &pstCtx->stFrameParam;
    ST_HalDpbBufPool *pstDpbBufPool = &pstSeqParam->stDpbBufPool;
    E_CODEC_RET      eRet;

    eRet = _DrvVencAllocAligMixBuf(pstCtx, pstSeqParam, pstDpbBufPool);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        return eRet;
    }
    eRet = _DrvVencAllocRefBuf(pstCtx, pstSeqParam, pstDpbBufPool);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        return eRet;
    }
    return _DrvVencAllocInstMixBuf(pstCtx, pstSeqParam, pstFrameParam);
}

static E_CODEC_RET DrvVencCtxOpenSad(ST_DrvVencCtx *pstCtx, uint32 *pu32SadBufSize)
{
    ST_HalSeqParam *pstSeqParam = &pstCtx->stSeqParam;
    ST_HalSadInfo  *pstSadInfo  = &pstSeqParam->stSadInfo;
    ST_HalResParam *pstResParam = &pstSeqParam->stResParam;
    uint8          u8HScaleDownRatio;
    uint8          u8VScaleDownRatio;
    uint32         u32Width;
    uint32         u32Height;
    uint32         u32SclDownWidth;
    uint32         u32SclDownHeight;

    u32Width  = ((pstResParam->u16EncWidth + 31) >> 5) << 5;
    u32Height = ((pstResParam->u16EncHeight + 31) >> 5) << 5;
    HalVencRcSetSadDefaultParameter(pstSadInfo);
    if (u32Width < 720)
    {
        u8HScaleDownRatio = 2;
        u32SclDownWidth   = u32Width >> 1;
    }
    else
    {
        u8HScaleDownRatio = 4;
        u32SclDownWidth   = u32Width >> 2;
        while (u32SclDownWidth > 1024)
        {
            u8HScaleDownRatio <<= 1;
            u32SclDownWidth = u32Width % u8HScaleDownRatio ? u32Width / u8HScaleDownRatio + 1 : u32Width / u8HScaleDownRatio;
        }
    }
    pstSadInfo->eHScaleDownMode = _DrvVencCtxTransSadScaleMode(u8HScaleDownRatio);
    pstSadInfo->u8HScaleFactor  = u8HScaleDownRatio;
    if (u32Height < 720)
    {
        u8VScaleDownRatio = 2;
        u32SclDownHeight  = u32Height >> 1;
    }
    else
    {
        u8VScaleDownRatio = 4;
        u32SclDownHeight  = u32Height >> 2;
        while (u32SclDownHeight > 1024)
        {
            u8VScaleDownRatio <<= 1;
            u32SclDownHeight = u32Height % u8VScaleDownRatio ? u32Height / u8VScaleDownRatio + 1 : u32Height / u8VScaleDownRatio;
        }
    }
    pstSadInfo->eVScaleDownMode = _DrvVencCtxTransSadScaleMode(u8VScaleDownRatio);
    pstSadInfo->u8VScaleFactor  = u8VScaleDownRatio;
    if (pstSadInfo->eHScaleDownMode == E_VENC_SAD_SC_MODE_INVALID || pstSadInfo->eVScaleDownMode == E_VENC_SAD_SC_MODE_INVALID)
    {
        VenLogE("sad h scale %d or v scale %d invalid. id=%d\n", pstSadInfo->eHScaleDownMode, pstSadInfo->eVScaleDownMode, pstSeqParam->u8CtxId);
        CamOsMemset(pstSadInfo, 0, sizeof(ST_HalSadInfo));
        return E_CODEC_RET_FAIL;
    }
    pstSadInfo->u32MaxSadBlockCnt = (u32Width >> 5) * (u32Height >> 5);
    *pu32SadBufSize               = DRV_VENC_ALIGN(u32SclDownWidth, 16) * DRV_VENC_ALIGN(u32SclDownHeight, 8);
    DrvVencCtxCalcSadFactor(u32SclDownWidth, u32SclDownHeight, &pstSadInfo->u8RightFactor, &pstSadInfo->u8BottomFactor, &pstSadInfo->u8RightBottomFactor);
    pstSadInfo->u8SADEnable         = 1;
    pstSadInfo->u8FrmCalcSADEn      = 0;
    pstSadInfo->u8FrmValidSadResult = 0;
    if (pstSeqParam->u8RecRefRingEnable)
    {
        *pu32SadBufSize += DRV_VENC_ALIGN(u32SclDownWidth, 16) * DRV_VENC_ALIGN(128 / u8VScaleDownRatio + (128 % u8VScaleDownRatio ? 1 : 0), 8);
    }
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET _DrvVencCtxSetDefaultSeqParam(ST_HalSeqParam *pstSeqParam, E_VCODEC_TYPE eVencEngType, ST_DrvVencUserCfg *pstUserCfg)
{
    ST_HalDpbRps             *pstDpbRps             = &pstSeqParam->stDpbRps;
    ST_HalShortTermGopRefSet *pstShortTermGopRefSet = &pstDpbRps->stShortTermGopRefSet;

    _DrvVencCtxResetGopParams(pstShortTermGopRefSet);
    if (eVencEngType == E_VCODEC_TYPE_ENC_AVC)
    {
        pstSeqParam->u8AvcPocType   = pstUserCfg->u8AvcNoReorder ? 2 : 0;
        pstSeqParam->u8AvcNoReorder = pstUserCfg->u8AvcNoReorder;
    }
    else
    {
        pstSeqParam->u8AvcPocType   = 0;
        pstSeqParam->u8AvcNoReorder = 0;
    }
    pstSeqParam->u8RecRefRingEnable        = 1;
    pstSeqParam->u8RefIfcEnable            = 1;
    pstSeqParam->u8Colorbar                = 0;
    pstSeqParam->stPartialUpdate.eBitFlag  = E_HAL_PART_UPDATE_MAX;
    pstSeqParam->stPartialUpdate.eBitFlagKeep |= E_HAL_PART_UPDATE_IFC;
    if (eVencEngType == E_VCODEC_TYPE_ENC_AVC)
    {
        pstSeqParam->stResParam.u8BlockSize              = 16;
        pstSeqParam->stResParam.u8MinEncBlockSize        = 16;
        pstSeqParam->stProfileFeature.u8EntropyMode      = 1;
        pstSeqParam->stProfileFeature.u8Transform8x8Flag = 1;
        pstSeqParam->stProfileFeature.eProfile           = E_AVC_PROFILE_HP;
        pstSeqParam->u8TmvpEnable                        = 0;
        pstSeqParam->u8EarlyTerminateEnable              = 0;
    }
    else if (eVencEngType == E_VCODEC_TYPE_ENC_HEVC)
    {
        pstSeqParam->stResParam.u8BlockSize                = 32;
        pstSeqParam->stResParam.u8MinEncBlockSize          = 8;
        pstSeqParam->stDblkParam.u8LfCrossSliceBoundaryEnable = 1;
        pstSeqParam->u8TmvpEnable                          = 1;
        pstSeqParam->u8EarlyTerminateEnable                = 0;
    }
    if (pstSeqParam->u8TmvpEnable)
    {
        pstSeqParam->stPartialUpdate.eBitFlagKeep |= E_HAL_PART_UPDATE_TMVP;
    }
    else
    {
        pstSeqParam->stPartialUpdate.eBitFlagKeep &= ~(uint64)E_HAL_PART_UPDATE_TMVP;
    }
    if (pstSeqParam->u8CdefEnable)
    {
        pstSeqParam->stPartialUpdate.eBitFlagKeep |= E_HAL_PART_UPDATE_CDEF;
    }
    else
    {
        pstSeqParam->stPartialUpdate.eBitFlagKeep &= ~(uint64)E_HAL_PART_UPDATE_CDEF;
    }
    if (pstSeqParam->u8EarlyTerminateEnable)
    {
        pstSeqParam->stPartialUpdate.eBitFlagKeep |= E_HAL_PART_UPDATE_EARLY_TERMINATE;
    }
    else
    {
        pstSeqParam->stPartialUpdate.eBitFlagKeep &= ~(uint64)E_HAL_PART_UPDATE_EARLY_TERMINATE;
    }
    pstSeqParam->u8PreLoadEnable           = 1;
    pstSeqParam->u8RealTimeFps             = 3;
    pstSeqParam->stMulitSlice.u8SliceNum   = 1;
    pstSeqParam->stMulitSlice.u8EncSliceNum = 1;
    return E_CODEC_RET_SUCCESS;
}

#define DRV_VENC_DUMP(name, buf)                                                                                        \
    do                                                                                                                  \
    {                                                                                                                   \
        CamOsSnprintf(u8FileName, DRV_VENC_PATH_LEN, "%s/%s", pu8Path, (name));                                         \
        pstVencBuf = (buf);                                                                                             \
        HalVcodecDumpBuffer(u8FileName, pstVencBuf->u32Size, pstVencBuf->u64PhyAddr, pstVencBuf->pVirtAddr, pstVencBuf->u32Size, pMMACB); \
    } while (0)

void DrvVencDumpBuffer(ST_DrvVencCtx *pstCtx, const uint8 *pu8Path)
{
    ST_HalMheOps     *pstMheOps;
    ST_HalSeqParam   *pstSeqParam;
    ST_HalFrameParam *pstFrameParam;
    ST_VencBuf       *pstVencBuf;
    ST_DrvVencDev    *pstVencDev = pstCtx->pDrvVencDev;
    EncMMACB         *pMMACB     = &pstVencDev->stVencMmaCb;
    char             u8FileName[DRV_VENC_FILE_NAME_LEN];
    uint32           i;
    uint64           *pu64CmdqWriteBuf;
    uint32           u32CmdqWriteCnt;

    if (pu8Path == NULL)
    {
        return;
    }
    pstMheOps        = pstCtx->pVencOps;
    pstSeqParam      = pstMheOps->pstSeqParam;
    pstFrameParam    = pstMheOps->pstFrameParam;
    pu64CmdqWriteBuf = pstSeqParam->stCmdqBufInfo.stCmdqBuf.pVirtAddr;
    u32CmdqWriteCnt  = pstSeqParam->stCmdqBufInfo.u32CmdCnt;
    if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_AVC || pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_HEVC)
    {
        CamOsSnprintf(u8FileName, DRV_VENC_PATH_LEN, "%s/%s", pu8Path, "pme_pmv_map.bin");
        pstVencBuf = &pstSeqParam->stPmvBufInfo;
        DRV_VENC_FLUSH(pstSeqParam->funcFlushCacheCb, pstVencBuf->pVirtAddr, pstVencBuf->u32Size);
        HalVcodecDumpBuffer(u8FileName, pstVencBuf->u32Size, pstVencBuf->u64PhyAddr, pstVencBuf->pVirtAddr, pstVencBuf->u32Size, pMMACB);
    }
    DRV_VENC_DUMP("ven_ctrl.bin", &pstVencDev->stVencCtrlBuf);
    CamOsSnprintf(u8FileName, DRV_VENC_PATH_LEN, "%s/%s", pu8Path, "reg_init_0.bin");
    pstVencBuf          = &pstSeqParam->stRegMapBuf;
    pstVencBuf->u32Size = sizeof(ST_HalVencHwReg);
    HalVcodecDumpBuffer(u8FileName, pstVencBuf->u32Size, pstVencBuf->u64PhyAddr, pstVencBuf->pVirtAddr, pstVencBuf->u32Size, pMMACB);
    DRV_VENC_DUMP("cury_buf_0.bin", &pstFrameParam->stInputBuf[0]);
    DRV_VENC_DUMP("curc_buf_0.bin", &pstFrameParam->stInputBuf[1]);
    if (pstFrameParam->stInputCompressHeaderBuf[0].u64PhyAddr != 0)
    {
        DRV_VENC_DUMP("InputCompressHeaderY.bin", &pstFrameParam->stInputCompressHeaderBuf[0]);
        DRV_VENC_DUMP("InputCompressHeaderUV.bin", &pstFrameParam->stInputCompressHeaderBuf[1]);
    }
    if (pstFrameParam->pstRefBufMap != NULL)
    {
        if (pstFrameParam->pstRefBufMap->stIfcHeaderBuf[0].u64PhyAddr != 0)
        {
            DRV_VENC_DUMP("fbdec_header_addr0.bin", &pstFrameParam->pstRefBufMap->stIfcHeaderBuf[0]);
            DRV_VENC_DUMP("fbdec_header_addr1.bin", &pstFrameParam->pstRefBufMap->stIfcHeaderBuf[1]);
        }
        DRV_VENC_DUMP("ref_y.bin", &pstFrameParam->pstRefBufMap->stDpbBuf[0]);
        DRV_VENC_DUMP("ref_c.bin", &pstFrameParam->pstRefBufMap->stDpbBuf[1]);
    }
    if (pstFrameParam->pstTmvpRefBuf != NULL)
    {
        DRV_VENC_DUMP("tmv_buf_0.bin", pstFrameParam->pstTmvpRefBuf);
    }
    DRV_VENC_DUMP("header_init_0.bin", &pstSeqParam->stHeaderBuf);
    DRV_VENC_DUMP("LambdaLutBuf.bin", &pstFrameParam->stCurFrameRcInfo.stAlgLutBuf);
    DRV_VENC_DUMP("rsv_frame_buf.bin", &pstSeqParam->stRiscvFrameBuf);
    DRV_VENC_DUMP("scaling_list_0.bin", &pstSeqParam->stScalingListBuf);
    DRV_VENC_DUMP("rsv_itcm_buf.bin", &pstVencDev->stRiskItcmBuf);
    DRV_VENC_DUMP("rsv_dtcm_buf.bin", &pstVencDev->stRiskDtcmBuf);
    if (pstFrameParam->stCurFrameMapInfo.u8QpMapEnable)
    {
        DRV_VENC_DUMP("qpmap_buf.bin", pstFrameParam->stCurFrameMapInfo.pstQpMapBuf);
    }
    if (pstFrameParam->stCurFrameMapInfo.u8LambdaMapEnable)
    {
        DRV_VENC_DUMP("lambdamap_buf.bin", pstFrameParam->stCurFrameMapInfo.pstLambdaMapBuf);
    }
    if (pstFrameParam->pstEntropyCdfReadBuf != NULL)
    {
        DRV_VENC_DUMP("entropy_cdf_read.bin", pstFrameParam->pstEntropyCdfReadBuf);
    }
    if (pstFrameParam->pstRdoCdfReadBuf != NULL)
    {
        DRV_VENC_DUMP("rdo_cdf_read.bin", pstFrameParam->pstRdoCdfReadBuf);
    }
    for (i = 0; i < DRV_VENC_REENC_NUM; i++)
    {
        CamOsSnprintf(u8FileName, DRV_VENC_PATH_LEN, "%s/%s_%d.bin", pu8Path, "reenc_params", i);
        pstVencBuf = &pstFrameParam->stCurFrameRcInfo.stReEncodeParam[i];
        HalVcodecDumpBuffer(u8FileName, pstVencBuf->u32Size, pstVencBuf->u64PhyAddr, pstVencBuf->pVirtAddr, pstVencBuf->u32Size, pMMACB);
    }
    if (pstFrameParam->pstSseRefBuf != NULL)
    {
        DRV_VENC_DUMP("sse.bin", pstFrameParam->pstSseRefBuf);
    }
    if (pstFrameParam->pstSadRefBuf != NULL)
    {
        CamOsSnprintf(u8FileName, DRV_VENC_PATH_LEN, "%s/%s", pu8Path, "sad_ref.bin");
        HalVcodecDumpBuffer(u8FileName, pstFrameParam->pstSadRefBuf->u32Size, pstFrameParam->pstSadRefBuf->u64PhyAddr, NULL, pstFrameParam->pstSadRefBuf->u32Size, pMMACB);
    }
    if (pstFrameParam->pstGopFaceFlagRefBuf != NULL)
    {
        DRV_VENC_DUMP("gop_flag.bin", pstFrameParam->pstGopFaceFlagRefBuf);
    }
    if (u32CmdqWriteCnt != 0)
    {
        u32     u32TraceAddr;
        CamFsFd pu8Fd        = NULL;
        char    tempbuf[256] = {0};

        CamOsSnprintf(u8FileName, DRV_VENC_PATH_LEN, "%s/%s", pu8Path, "cmdq_buf.cmm");
        if (CamFsOpen(&pu8Fd, u8FileName, CAM_FS_O_RDWR | CAM_FS_O_CREAT | CAM_FS_O_TRUNC, 0644) != CAM_FS_OK)
        {
            VenLogE("open %s error \n", u8FileName);
            return;
        }
        for (i = 0; i < u32CmdqWriteCnt; i++)
        {
            u32TraceAddr = DRV_VENC_RIU_PHY_BASE + ((*(u32 *)&pu64CmdqWriteBuf[i] & 0xffffff) << 1);
            CamOsMemset(tempbuf, 0, sizeof(tempbuf));
            CamOsSnprintf(tempbuf, sizeof(tempbuf), ";write %x offset: %x value:0x%x mask:0x%x\n", (*(u32 *)&pu64CmdqWriteBuf[i] >> 8) & 0xffff, (*(u32 *)&pu64CmdqWriteBuf[i] >> 1) & 0x7f, *((u32 *)&pu64CmdqWriteBuf[i] + 1) & 0xffff,
                          *((u32 *)&pu64CmdqWriteBuf[i] + 1) >> 16);
            CamFsWrite(pu8Fd, tempbuf, CamOsStrlen(tempbuf));
            CamOsMemset(tempbuf, 0, sizeof(tempbuf));
            CamOsSnprintf(tempbuf, sizeof(tempbuf), "Data.Set 0x%x %%Long 0x%x\n", u32TraceAddr, *((u32 *)&pu64CmdqWriteBuf[i] + 1) & (*((u32 *)&pu64CmdqWriteBuf[i] + 1) >> 16));
            CamFsWrite(pu8Fd, tempbuf, CamOsStrlen(tempbuf));
        }
        CamFsClose(pu8Fd);
    }
}

E_CODEC_RET DrvVencCtxSetHwAdvanceConfig(ST_DrvVencCtx *pstCtx, uint8 u8RestFlag)
{
    E_CODEC_RET    eRet        = E_CODEC_RET_SUCCESS;
    ST_HalSeqParam *pstSeqParam = &pstCtx->stSeqParam;
    ST_HalSadInfo  *pstSadInfo  = &pstSeqParam->stSadInfo;
    ST_DrvVencDev  *pstVencDev  = pstCtx->pDrvVencDev;
    int            i;

    if (!u8RestFlag)
    {
        uint32     u32SadBufSize                    = 0;
        char       u8BufName[DRV_VENC_BUF_NAME_LEN] = {0};
        ST_VencBuf stSadBuf                         = {0};
        uint64     u64PhyAddr;

        eRet = DrvVencCtxOpenSad(pstCtx, &u32SadBufSize);
        if (eRet != E_CODEC_RET_SUCCESS)
        {
            VenLogE("ctx %d open sad fail\n", pstSeqParam->u8CtxId);
            return eRet;
        }
        u32SadBufSize    = DRV_VENC_ALIGN(u32SadBufSize, 256);
        stSadBuf.u32Size = DRV_VENC_BUF_SIZE(u32SadBufSize * pstSeqParam->stDpbBufPool.s8PhyBufNum + 256);
        CamOsSnprintf(u8BufName, sizeof(u8BufName), "%s_%d_%d", "ven_id4", pstCtx->u8VenDevId, pstSeqParam->u8CtxId);
        if (DrvVenc50AllocateBuf(pstCtx->pDrvVencDev, pstCtx->u8CtxId, &stSadBuf, NULL, u8BufName, 0) != E_CODEC_RET_SUCCESS)
        {
            VenLogE("alloc %s memory failed\n", u8BufName);
            CamOsMemset(pstSadInfo, 0, sizeof(ST_HalSadInfo));
            return E_CODEC_RET_FAIL;
        }
        pstSeqParam->stSadPicBuf[0].stBaseBuf = stSadBuf;
        u64PhyAddr                            = stSadBuf.u64PhyAddr;
        for (i = 0; i < DRV_VENC_SAD_PIC_NUM; i++)
        {
            if (i < pstSeqParam->stDpbBufPool.s8PhyBufNum)
            {
                u64PhyAddr                             = (u64PhyAddr + 255) & ~(uint64)255;
                pstSeqParam->stSadPicBuf[i].u32Size    = u32SadBufSize;
                pstSeqParam->stSadPicBuf[i].u32Offset  = 0;
                pstSeqParam->stSadPicBuf[i].u64PhyAddr = u64PhyAddr;
                u64PhyAddr += u32SadBufSize;
            }
        }
        pstVencDev->enNeedCmdq |= E_VENC_CMDQ_SAD;
    }
    else
    {
        if (pstSeqParam->stSadPicBuf[0].stBaseBuf.u32Size != 0)
        {
            DrvVenc50FreeBuf(pstCtx->pDrvVencDev, pstCtx->u8CtxId, &pstSeqParam->stSadPicBuf[0].stBaseBuf, NULL);
        }
        for (i = 0; i < DRV_VENC_SAD_PIC_NUM; i++)
        {
            CamOsMemset(&pstSeqParam->stSadPicBuf[i], 0, sizeof(ST_HalSadPicBuf));
        }
        pstSadInfo->u8Sad8x8DumpEnable  = 0;
        pstSadInfo->u8SADEnable         = 0;
        pstSadInfo->u8FrmCalcSADEn      = 0;
        pstSadInfo->u8FrmValidSadResult = 0;
        pstVencDev->enNeedCmdq &= ~E_VENC_CMDQ_SAD;
    }
    return eRet;
}

E_CODEC_RET DrvVencCtxInitRegMapBufAddr(ST_DrvVencCtx *pstCtx)
{
    ST_HalSeqParam  *pstSeqParam = &pstCtx->stSeqParam;
    ST_HalVencHwReg *pstHwReg    = pstSeqParam->stRegMapBuf.pVirtAddr;

    CamOsMemcpy(pstHwReg, pstCtx->pstDefaultRegBuf, DRV_VENC_REG_BUF_SIZE);
    pstHwReg->stRegUdma.reg_01_addr = pstHwReg->stRegVen0.reserved_0_addr;
    pstHwReg->stRegUdma.reg_04_addr = pstHwReg->stRegVen0.reserved_0_addr;
    pstHwReg->stRegUdma.reg_07_addr = pstHwReg->stRegVen0.reserved_0_addr;
    pstHwReg->stRegUdma.reg_0a_addr = pstHwReg->stRegVen0.reserved_0_addr;
    DRV_VENC_FLUSH(pstSeqParam->funcFlushCacheCb, pstHwReg, sizeof(ST_HalVencHwReg));
    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET _DrvVencCtxSplitRegMapBuf(ST_DrvVencCtx *pstCtx)
{
    E_CODEC_RET           eRet;
    ST_HalSeqParam        *pstSeqParam = &pstCtx->stSeqParam;
    ST_DrvVencDev         *pstVencDev  = pstCtx->pDrvVencDev;
    ST_VencMiuProtectAttr *pstAttr     = DrvVenc50MmaGetST_VencMiuProtectAttr();

    if (pstSeqParam->u8CtxId < pstAttr->u32VencMaxMiuProtectChn)
    {
        pstSeqParam->stRegMapBuf.pVirtAddr        = pstVencDev->stRegBuf.pVirtAddr + pstSeqParam->u8CtxId * DRV_VENC_REG_BUF_SIZE;
        pstSeqParam->stRegMapBuf.u64PhyAddr       = pstVencDev->stRegBuf.u64PhyAddr + pstSeqParam->u8CtxId * DRV_VENC_REG_BUF_SIZE;
        pstSeqParam->stRegMapBuf.u32Size          = DRV_VENC_REG_BUF_SIZE;
        pstSeqParam->stDumpRegMapBuf.pVirtAddr    = pstVencDev->stDumpRegBuf.pVirtAddr + pstSeqParam->u8CtxId * DRV_VENC_DUMP_REG_SIZE;
        pstSeqParam->stDumpRegMapBuf.u64PhyAddr   = pstVencDev->stDumpRegBuf.u64PhyAddr + pstSeqParam->u8CtxId * DRV_VENC_DUMP_REG_SIZE;
        pstSeqParam->stDumpRegMapBuf.u32Size      = DRV_VENC_DUMP_REG_SIZE;
        pstSeqParam->stFrameDumpMapBuf.pVirtAddr  = pstVencDev->stFrameDumpBuf.pVirtAddr + pstSeqParam->u8CtxId * DRV_VENC_FRAME_DUMP_SIZE;
        pstSeqParam->stFrameDumpMapBuf.u64PhyAddr = pstVencDev->stFrameDumpBuf.u64PhyAddr + pstSeqParam->u8CtxId * DRV_VENC_FRAME_DUMP_SIZE;
        pstSeqParam->stFrameDumpMapBuf.u32Size    = DRV_VENC_FRAME_DUMP_SIZE;
    }
    else
    {
        char       u8BufName[DRV_VENC_BUF_NAME_LEN] = {0};
        ST_VencBuf stHwMapBuf;

        stHwMapBuf.u32Size = DRV_VENC_HW_MAP_SIZE;
        CamOsSnprintf(u8BufName, sizeof(u8BufName), "%s_%d_%d", "ven_id10", pstCtx->u8VenDevId, pstCtx->u8CtxId);
        eRet = DrvVenc50AllocateBuf(pstCtx->pDrvVencDev, pstCtx->u8CtxId, &stHwMapBuf, NULL, u8BufName, 1);
        if (eRet != E_CODEC_RET_SUCCESS)
        {
            VenLogE("%s %d. buffer fail, size %x, name %s\n", VENC_FILE_NAME, 2199, stHwMapBuf.u32Size, u8BufName);
            return eRet;
        }
        pstSeqParam->stHwMapBuf                   = stHwMapBuf;
        pstSeqParam->stRegMapBuf.pVirtAddr        = stHwMapBuf.pVirtAddr;
        pstSeqParam->stRegMapBuf.u64PhyAddr       = stHwMapBuf.u64PhyAddr;
        pstSeqParam->stRegMapBuf.u32Size          = DRV_VENC_REG_BUF_SIZE;
        pstSeqParam->stDumpRegMapBuf.pVirtAddr    = pstSeqParam->stRegMapBuf.pVirtAddr + DRV_VENC_REG_BUF_SIZE;
        pstSeqParam->stDumpRegMapBuf.u64PhyAddr   = pstSeqParam->stRegMapBuf.u64PhyAddr + DRV_VENC_REG_BUF_SIZE;
        pstSeqParam->stDumpRegMapBuf.u32Size      = DRV_VENC_DUMP_REG_SIZE;
        pstSeqParam->stFrameDumpMapBuf.pVirtAddr  = pstSeqParam->stDumpRegMapBuf.pVirtAddr + DRV_VENC_DUMP_REG_SIZE;
        pstSeqParam->stFrameDumpMapBuf.u64PhyAddr = pstSeqParam->stDumpRegMapBuf.u64PhyAddr + DRV_VENC_DUMP_REG_SIZE;
        pstSeqParam->stFrameDumpMapBuf.u32Size    = DRV_VENC_FRAME_DUMP_SIZE;
        VenLogW("%s %d. dev%d ctx%d get reg_map_mm without protect\n", VENC_FILE_NAME, 2222, pstCtx->u8VenDevId, pstCtx->u8CtxId);
    }
    DrvVencCtxInitRegMapBufAddr(pstCtx);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DrvVencCtxEncRiscCfg(ST_DrvVencCtx *pstCtx)
{
    ST_HalSeqParam   *pstSeqParam;
    ST_HalFrameParam *pstFrameParam;

    if (pstCtx == NULL)
    {
        VenLogE("[%s_%d]risc cfg,pstCtx = 0\n", __FUNCTION__, 1827);
        return E_CODEC_RET_FAIL;
    }
    pstSeqParam   = &pstCtx->stSeqParam;
    pstFrameParam = &pstCtx->stFrameParam;
    HalVencOpsRiscvFrameCfg(pstSeqParam, pstFrameParam);
    if (pstFrameParam->u8OutputEs)
    {
        pstSeqParam->stPartialUpdate.eBitFlag &= pstSeqParam->stPartialUpdate.eBitFlagKeep;
    }
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DrvVencCtxEncDone(ST_DrvVencCtx *pstCtx, ST_HalCurFrameDoneInfo *pstFrmDoneInfo)
{
    if (pstCtx == NULL)
    {
        VenLogE("[%s_%d]done ctx, pstCtx =0\n", __FUNCTION__, 1848);
        return E_CODEC_RET_FAIL;
    }
    else
    {
        ST_HalSeqParam   *pstSeqParam   = &pstCtx->stSeqParam;
        ST_HalFrameParam *pstFrameParam = &pstCtx->stFrameParam;

        pstFrameParam->u8EncodeTileCnt = 0;
        DRV_VENC_FLUSH(pstSeqParam->funcFlushCacheCb, pstSeqParam->stDumpRegMapBuf.pVirtAddr, pstSeqParam->stDumpRegMapBuf.u32Size);
        DRV_VENC_FLUSH(pstSeqParam->funcFlushCacheCb, pstSeqParam->stFrameDumpMapBuf.pVirtAddr, pstSeqParam->stFrameDumpMapBuf.u32Size);
        HalVencOpsEncDone(pstSeqParam, pstFrameParam, pstFrmDoneInfo);
        if (pstFrmDoneInfo->eFrameDoneStatus != E_FRAME_DONE_SUCCESS)
        {
            ST_DumpReg          *pstDumpReg         = pstSeqParam->stDumpRegMapBuf.pVirtAddr;
            ST_FwRiscvFrameDump *pstFwRiscFrameDump = pstSeqParam->stFrameDumpMapBuf.pVirtAddr;

            pstFrmDoneInfo->u32HwEncodeFrameCycle = pstFwRiscFrameDump->u32FrameCycle;
            pstFrmDoneInfo->s32BitStreamSize      = pstDumpReg->reg_ven_bsp_bit_cnt;
            pstFrmDoneInfo->u32Intra32x32Count    = pstDumpReg->reg_hevc_intra_depth1_cnt >> 4;
            VenLogW("chn %u es %u enc_cycle %u enc_size %d enc_qp %u intra32 %u\n", pstCtx->u8CtxId, pstFrameParam->u8OutputEs, pstFrmDoneInfo->u32HwEncodeFrameCycle, pstFrmDoneInfo->s32BitStreamSize,
                    pstFrameParam->stCurFrameRcInfo.u8SliceQp, pstFrmDoneInfo->u32Intra32x32Count);
            pstFrmDoneInfo->s32BitStreamSize           = 0;
            pstFrameParam->u16LastPoc                  = 0;
            pstSeqParam->stSadInfo.u8FrmCalcSADEn      = 0;
            pstSeqParam->stSadInfo.u8FrmValidSadResult = 0;
            return E_CODEC_RET_SUCCESS;
        }
        if (!pstFrameParam->u8OutputEs)
        {
            pstFrmDoneInfo->s32BitStreamSize = 0;
            pstFrmDoneInfo->u64BsStartAddr   = 0;
            pstFrameParam->u32FrameCnt++;
            return E_CODEC_RET_SUCCESS;
        }
        if (pstCtx->funcHalVencOpsEncDone(pstCtx->pVencOps, pstFrmDoneInfo) == E_CODEC_RET_FAIL)
        {
            VenLogE("[%s_%d]funcHalVencOpsEncDone fail\n", __FUNCTION__, 1904);
            return E_CODEC_RET_FAIL;
        }
        if (pstCtx->funcHalVencRcDone(pstSeqParam, pstFrameParam, pstCtx->pstRcSeqParam, pstCtx->eVencEngType) == E_CODEC_RET_FAIL)
        {
            VenLogE("[%s_%d]funcHalVencRcDone fail\n", __FUNCTION__, 1910);
            return E_CODEC_RET_FAIL;
        }
        pstFrameParam->u32FrameCnt++;
        pstFrameParam->u16Poc++;
        pstFrameParam->u8SFrame            = 0;
        pstFrameParam->u8NextFrameQpOffset = 0;
        if (pstFrameParam->stCurFrameRpsInfo.u8NalRefIdc)
        {
            pstFrameParam->u16FrameNum++;
        }
        if (pstSeqParam->stIntraRefresh.u8IntraRefreshSeqEn == 1)
        {
            ST_MulitSlice *pstMulitSlice = &pstSeqParam->stMulitSlice;

            if (pstFrameParam->u16Poc % pstSeqParam->stRcParam.u32IntraPeriod == 0)
            {
                pstSeqParam->stIntraRefresh.u8IntraRefreshFrameEn = 1;
                pstSeqParam->stIntraRefresh.u8IntraRefreshYPosMin = 0;
                pstSeqParam->stIntraRefresh.u8IntraRefreshYPosMax = 0;
                pstMulitSlice->eSliceMode                         = E_HAL_MULTI_SLICE;
                pstMulitSlice->u8SliceNum                         = pstSeqParam->stIntraRefresh.u8IntraRefreshFrameSliceNum;
                pstMulitSlice->u8EncSliceNum                      = pstSeqParam->stIntraRefresh.u8IntraRefreshFrameSliceNum;
                pstSeqParam->u16SFramePoc                         = 0;
                pstMulitSlice->u16SliceRowCount                   = pstSeqParam->stIntraRefresh.u8IntraRefreshLineNum;
                pstSeqParam->stPartialUpdate.eBitFlag |= E_HAL_PART_UPDATE_SLICE_TILE;
            }
            if (pstSeqParam->stIntraRefresh.u8IntraRefreshYPosMax == pstSeqParam->stIntraRefresh.u8IntraRefreshPictureYPosEnd)
            {
                pstSeqParam->stIntraRefresh.u8IntraRefreshFrameEn = 0;
                pstSeqParam->stIntraRefresh.u8IntraRefreshYPosMin = 0;
                pstSeqParam->stIntraRefresh.u8IntraRefreshYPosMax = 0;
                pstMulitSlice->eSliceMode                         = E_HAL_ONE_SLICE;
                pstMulitSlice->u16SliceRowCount                   = 0;
                pstMulitSlice->u8SliceNum                         = 1;
                pstMulitSlice->u8EncSliceNum                      = 1;
                pstSeqParam->stPartialUpdate.eBitFlag |= E_HAL_PART_UPDATE_SLICE_TILE | E_HAL_PART_UPDATE_CUSTOMER_MAP;
            }
        }
        else if (pstFrameParam->u16Poc >= pstSeqParam->stRcParam.u32IntraPeriod)
        {
            pstFrameParam->u16Poc      = 0;
            pstFrameParam->u16FrameNum = 0;
            pstSeqParam->u16SFramePoc  = 0;
        }
    }
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DrvVencCtxCheckStatus(ST_DrvVencCtx *pstCtx, codec_status_e *peCodecStatus)
{
    if (pstCtx == NULL)
    {
        VenLogE("[%s_%d]check ctx status, pstCtx = 0\n", __FUNCTION__, 1986);
        return E_CODEC_RET_FAIL;
    }
    HalVencOpsCheckStatus(&pstCtx->stSeqParam, peCodecStatus);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DrvVencCtxRelease(ST_DrvVencCtx *pstCtx)
{
    ST_VencMiuProtectAttr *pstAttr;
    ST_HalSeqParam        *pstSeqParam;

    if (pstCtx == NULL)
    {
        VenLogE("[%s_%d]release,pstCtx = 0\n", __FUNCTION__, 2004);
        return E_CODEC_RET_FAIL;
    }
    pstSeqParam = &pstCtx->stSeqParam;
    _DrvVencFreeInstBuf(pstCtx);
    if (pstCtx->stFrameParam.stCurFrameRcInfo.stAlgLutBuf.u32Size != 0)
    {
        DrvVenc50FreeBuf(pstCtx->pDrvVencDev, pstCtx->u8CtxId, &pstCtx->stFrameParam.stCurFrameRcInfo.stAlgLutBuf, NULL);
    }
    CamOsMemset(&pstCtx->stFrameParam.stCurFrameRcInfo.stAlgLutBuf, 0, sizeof(ST_VencBuf));
    if (pstCtx->pVencOps != NULL)
    {
        pstCtx->funcHalVencOpsRelease(pstCtx->pVencOps);
        pstCtx->pVencOps = NULL;
    }
    pstAttr          = DrvVenc50MmaGetST_VencMiuProtectAttr();
    if (pstSeqParam->u8CtxId >= pstAttr->u32VencMaxMiuProtectChn && pstSeqParam->stHwMapBuf.u32Size != 0)
    {
        DrvVenc50FreeBuf(pstCtx->pDrvVencDev, pstCtx->u8CtxId, &pstSeqParam->stHwMapBuf, NULL);
    }
    CamOsMemset(&pstSeqParam->stHwMapBuf, 0, sizeof(ST_VencBuf));
    CamOsMemset(&pstSeqParam->stRegMapBuf, 0, sizeof(ST_VencBuf));
    CamOsMemset(&pstSeqParam->stDumpRegMapBuf, 0, sizeof(ST_VencBuf));
    CamOsMemset(&pstSeqParam->stFrameDumpMapBuf, 0, sizeof(ST_VencBuf));
    if (pstSeqParam->stReEncodeMixBuf.u32Size != 0)
    {
        DrvVenc50FreeBuf(pstCtx->pDrvVencDev, pstCtx->u8CtxId, &pstSeqParam->stReEncodeMixBuf, NULL);
    }
    CamOsMemset(&pstSeqParam->stReEncodeMixBuf, 0, sizeof(ST_VencBuf));
    if (pstCtx->pstRcSeqParam != NULL)
    {
        VEN_MEM_FREE(pstSeqParam->pstRcPicParam, 2036);
        VEN_MEM_FREE(pstSeqParam->pstRcUpdateRegIn, 2037);
        VEN_MEM_FREE(pstCtx->pstRcSeqParam, 2039);
    }
    VEN_MEM_FREE(pstCtx, 2040);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DrvVencCtxStreamOn(ST_DrvVencCtx *pstCtx)
{
    E_CODEC_RET eRet = E_CODEC_RET_FAIL;

    if (pstCtx == NULL)
    {
        VenLogE("[%s_%d]stream on ctx, pstCtx = 0\n", __FUNCTION__, 2057);
        return eRet;
    }
    else
    {
        ST_HalSeqParam   *pstSeqParam   = &pstCtx->stSeqParam;
        ST_HalFrameParam *pstFrameParam = &pstCtx->stFrameParam;
        ST_HalDpbBufPool *pstDpbBufPool = &pstSeqParam->stDpbBufPool;

        if (pstSeqParam->u8LongTermFlag || pstSeqParam->eRefLayerMode == E_HAL_GOP_LAYER_THREE)
        {
            pstDpbBufPool->s8VirBufNum = 3;
            pstDpbBufPool->s8PhyBufNum = 3;
        }
        else
        {
            pstDpbBufPool->s8VirBufNum = 2;
            pstDpbBufPool->s8PhyBufNum = 2;
        }
        if (pstSeqParam->u8RecRefRingEnable)
        {
            pstDpbBufPool->s8PhyBufNum--;
        }
        if (pstSeqParam->eRefLayerMode == E_HAL_GOP_LAYER_TWO)
        {
            pstSeqParam->stDeflickerSeqParam.u8SeqDeflickerEnable = 0;
            pstSeqParam->stPartialUpdate.eBitFlagKeep &= ~(uint64)E_HAL_PART_UPDATE_DEFLICKER;
        }
        pstSeqParam->stPartialUpdate.eBitFlag = E_HAL_PART_UPDATE_MAX;
        eRet                                  = _DrvVencAllocInstBuf(pstCtx);
        if (eRet != E_CODEC_RET_SUCCESS)
        {
            VenLogE("[%s_%d]_DrvVencAllocInstBuf fail\n", __FUNCTION__, 2093);
            goto FAIL;
        }
        if (DrvVencCtxSetHwAdvanceConfig(pstCtx, 0) != E_CODEC_RET_SUCCESS)
        {
            VenLogW("%s %d ctx %d set hw advance feature fail\n", VENC_FILE_NAME, 2100, pstSeqParam->u8CtxId);
        }
        eRet = pstCtx->funcHalVencOpsStreamOn(pstCtx->pVencOps);
        if (eRet == E_CODEC_RET_FAIL)
        {
            VenLogE("[%s_%d]funcHalVencOpsStreamOn fail\n", __FUNCTION__, 2106);
            goto FAIL;
        }
        eRet = pstCtx->funcHalVencRcSeqInit(pstSeqParam, pstFrameParam, pstCtx->pstRcSeqParam, pstFrameParam->u8DumpCfg, pstSeqParam->u8SeqDumpPath);
        if (eRet == E_CODEC_RET_FAIL)
        {
            VenLogE("[%s_%d]rc seq init fail\n", __FUNCTION__, 2113);
            goto FAIL;
        }
        pstFrameParam->u8DumpCfg                    = 0;
        pstFrameParam->u32FrameCnt                  = 0;
        pstFrameParam->stCurFrameDoneInfo.u16BspCrc = 0xfff;
        pstSeqParam->u8RcChanged                    = 0;
        pstSeqParam->u16SFramePoc                   = 0;
        pstFrameParam->u16Poc                       = 0;
        pstFrameParam->u16LastPoc                   = 0;
        pstFrameParam->u16FrameNum                  = 0;
        pstFrameParam->s8LastRecPhyIdx              = -1;
        pstFrameParam->s8LastRecVirIdx              = -1;
        pstFrameParam->u8EncHeaderFlag              = 1;
        pstCtx->eInstStatus                         = E_DRV_INST_STATUS_STREAN_ON;
    }
    return E_CODEC_RET_SUCCESS;
FAIL:
    _DrvVencFreeInstBuf(pstCtx);
    DrvVencCtxSetHwAdvanceConfig(pstCtx, 1);
    return eRet;
}

E_CODEC_RET DrvVencCtxStreamOff(ST_DrvVencCtx *pstCtx)
{
    ST_HalSeqParam *pstSeqParam;
    ST_DrvVencDev  *pstDrvVencDev;

    if (pstCtx == NULL)
    {
        VenLogE("[%s_%d]stream off ctx,pstCtx = 0\n", __FUNCTION__, 2148);
        return E_CODEC_RET_FAIL;
    }
    pstDrvVencDev = pstCtx->pDrvVencDev;
    pstSeqParam   = &pstCtx->stSeqParam;
    _DrvVencFreeInstBuf(pstCtx);
    DrvVencCtxSetHwAdvanceConfig(pstCtx, 1);
    HalVencDpbDeinit(pstSeqParam);
    CamOsMutexLock(&pstDrvVencDev->stDevUserMutex);
    CamOsMutexUnlock(&pstDrvVencDev->stDevUserMutex);
    pstCtx->eInstStatus = E_DRV_INST_STATUS_CREATE;
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DrvVencCtxAcquire(void *pstDrvVencDev, ST_DrvVencCtx **ppstCtx, E_VCODEC_TYPE eVencEngType, uint32 u32InstId, ST_DrvVencUserCfg *pstUserCfg)
{
    E_CODEC_RET      eRet    = E_CODEC_RET_SUCCESS;
    ST_DrvVencCtx    *pstCtx = NULL;
    ST_DrvVencDev    *pstDev = pstDrvVencDev;
    ST_HalSeqParam   *pstSeqParam;
    ST_HalFrameParam *pstFrameParam;
    char             u8BufName[DRV_VENC_BUF_NAME_LEN] = {0};

    VEN_MEM_ALLOC(pstCtx, sizeof(ST_DrvVencCtx), 2238);
    if (pstCtx == NULL)
    {
        VenLogE("[%s_%d]memory alloc pstCtx fail\n", __FUNCTION__, 2241);
        return E_CODEC_RET_FAIL;
    }
    pstSeqParam          = &pstCtx->stSeqParam;
    pstFrameParam        = &pstCtx->stFrameParam;
    pstCtx->eInstStatus  = E_DRV_INST_STATUS_CREATE;
    pstCtx->eVencEngType = eVencEngType;
    _DrvVencCtxSetDefaultSeqParam(pstSeqParam, eVencEngType, pstUserCfg);
    pstSeqParam->u8CtxId          = u32InstId;
    pstCtx->u8CtxId               = u32InstId;
    pstCtx->pDrvVencDev           = pstDev;
    pstCtx->u8VenDevId            = pstDev->u32DevId;
    pstCtx->pstDefaultRegBuf      = pstDev->pstDefaultRegBuf;
    pstSeqParam->funcFlushCacheCb = pstDev->stVencMmaCb.Flush;
    pstFrameParam->stCurFrameRcInfo.stAlgLutBuf.u32Size = DRV_VENC_ALG_LUT_SIZE;
    CamOsSnprintf(u8BufName, sizeof(u8BufName), "%s_%d_%d", "ven_id5", pstCtx->u8VenDevId, pstSeqParam->u8CtxId);
    eRet = DrvVenc50AllocateBuf(pstDrvVencDev, u32InstId, &pstFrameParam->stCurFrameRcInfo.stAlgLutBuf, NULL, u8BufName, 1);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogE("%s %d. alloc alg lut buffer fail, size %x, name %s\n", VENC_FILE_NAME, 2256, pstFrameParam->stCurFrameRcInfo.stAlgLutBuf.u32Size, u8BufName);
        pstFrameParam->stCurFrameRcInfo.stAlgLutBuf.u32Size = 0;
        goto FAIL;
    }
    eRet = _DrvVencCtxSplitRegMapBuf(pstCtx);
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogE("%s %d. split reg map buffer fail\n", VENC_FILE_NAME, 2269);
        goto FAIL;
    }
    pstCtx->funcHalVencRcInit    = HalVencRcInit;
    pstCtx->funcHalVencRcSeqInit = HalVencRcSeqInit;
    pstCtx->funcHalVencRcFire    = HalVencRcFire;
    pstCtx->funcHalVencRcDone    = HalVencRcDone;
    if (eVencEngType == E_VCODEC_TYPE_ENC_AVC)
    {
        eRet                           = HalMfeOpsAcquire(&pstCtx->pVencOps, pstSeqParam, pstFrameParam);
        pstCtx->funcHalVencOpsEncBuf   = HalMfeOpsEncBuf;
        pstCtx->funcHalVencOpsEncCfg   = HalMfeOpsEncCfg;
        pstCtx->funcHalVencOpsEncDone  = HalMfeOpsEncDone;
        pstCtx->funcHalVencOpsStreamOn = HalMfeOpsStreamOn;
        pstCtx->funcHalVencOpsRelease  = HalMfeOpsRelease;
    }
    else if (eVencEngType == E_VCODEC_TYPE_ENC_HEVC)
    {
        eRet                           = HalMheOpsAcquire(&pstCtx->pVencOps, pstSeqParam, pstFrameParam);
        pstCtx->funcHalVencOpsEncBuf   = HalMheOpsEncBuf;
        pstCtx->funcHalVencOpsEncCfg   = HalMheOpsEncCfg;
        pstCtx->funcHalVencOpsEncDone  = HalMheOpsEncDone;
        pstCtx->funcHalVencOpsStreamOn = HalMheOpsStreamOn;
        pstCtx->funcHalVencOpsRelease  = HalMheOpsRelease;
    }
    else
    {
        eRet = E_CODEC_RET_FAIL;
    }
    if (eRet != E_CODEC_RET_SUCCESS)
    {
        VenLogE("[%s_%d]HalVencOpsAcquire fail with codec 0x%x\n", __FUNCTION__, 2318, eVencEngType);
        goto FAIL;
    }
    if (pstCtx->funcHalVencRcInit(pstCtx->eVencEngType, pstSeqParam, &pstCtx->pstRcSeqParam, pstFrameParam, g_u8VenParaCfgPath) == E_CODEC_RET_FAIL)
    {
        VenLogE("[%s_%d]rc init fail\n", __FUNCTION__, 2327);
        eRet = E_CODEC_RET_FAIL;
        goto FAIL;
    }
    *ppstCtx = pstCtx;
    return eRet;
FAIL:
    DrvVencCtxRelease(pstCtx);
    return eRet;
}

E_CODEC_RET DrvVencCtxForceIFrame(ST_DrvVencCtx *pstCtx)
{
    ST_HalFrameParam *pstFrameParam = &pstCtx->stFrameParam;
    ST_HalSeqParam   *pstSeqParam   = &pstCtx->stSeqParam;

    pstFrameParam->u16Poc      = 0;
    pstFrameParam->u16FrameNum = 0;
    pstSeqParam->u16SFramePoc  = 0;
    if (pstFrameParam->u8SFrame)
    {
        ST_HalResParam *pstResParam = &pstSeqParam->stResParam;

        pstResParam->u16RefWidth  = pstResParam->u16EncWidth;
        pstResParam->u16RefHeight = pstResParam->u16EncHeight;
        pstSeqParam->stPartialUpdate.eBitFlag |= E_HAL_PART_UPDATE_SFRAME;
        pstFrameParam->u8SFrame = 0;
    }
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DrvVencCtxIntraRefresh(ST_DrvVencCtx *pstCtx)
{
    ST_HalSeqParam     *pstSeqParam     = &pstCtx->stSeqParam;
    ST_HalIntraRefresh *pstIntraRefresh = &pstSeqParam->stIntraRefresh;

    if (pstIntraRefresh->u8IntraRefreshFrameEn)
    {
        uint8 u8IntraRefreshYPosMin   = pstIntraRefresh->u8IntraRefreshYPosMax;
        uint8 u8IntraRefreshYPosMax;
        uint8 u8IntraRefreshPictureEnd = pstIntraRefresh->u8IntraRefreshPictureYPosEnd;

        u8IntraRefreshYPosMax                  = HalVcodecMathUintMin(u8IntraRefreshYPosMin + pstIntraRefresh->u8IntraRefreshLineNum, u8IntraRefreshPictureEnd);
        pstIntraRefresh->u8IntraRefreshYPosMin = u8IntraRefreshYPosMin;
        pstIntraRefresh->u8IntraRefreshYPosMax = u8IntraRefreshYPosMax;
        pstSeqParam->stPartialUpdate.eBitFlag |= E_HAL_PART_UPDATE_CUSTOMER_MAP;
    }
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DrvVencCtxEncFire(ST_DrvVencCtx *pstCtx)
{
    E_CODEC_RET eRet = E_CODEC_RET_FAIL;

    if (pstCtx == NULL)
    {
        VenLogE("[%s_%d]fire, pstCtx = 0\n", __FUNCTION__, 1754);
        return eRet;
    }
    else
    {
        ST_HalSeqParam         *pstSeqParam    = &pstCtx->stSeqParam;
        ST_HalFrameParam       *pstFrameParam  = &pstCtx->stFrameParam;
        ST_HalCurFrameDoneInfo *pstFrmDoneInfo = &pstFrameParam->stCurFrameDoneInfo;

        pstFrmDoneInfo->eFrameDoneStatus      = E_FRAME_DONE_SUCCESS;
        pstFrmDoneInfo->u32TotalAddBufferSize = 0;
        if (pstFrameParam->u8OutputYuv)
        {
            if (_DrvVencCtxSetScdnConfig(pstCtx, pstSeqParam, pstFrameParam) != E_CODEC_RET_SUCCESS)
            {
                VenLogE("[%s_%d]set scdn config failed\n", __FUNCTION__, 1771);
                return eRet;
            }
        }
        if (pstFrameParam->u8ForceIFlag)
        {
            DrvVencCtxForceIFrame(pstCtx);
        }
        if (pstFrameParam->u8OutputEs)
        {
            if (pstSeqParam->stIntraRefresh.u8IntraRefreshSeqEn)
            {
                DrvVencCtxIntraRefresh(pstCtx);
            }
            eRet = pstCtx->funcHalVencOpsEncBuf(pstCtx->pVencOps, pstCtx->pstRcSeqParam);
            if (eRet == E_CODEC_RET_FAIL)
            {
                VenLogE("[%s_%d]funcHalVencOpsEncBuf fail\n", __FUNCTION__, 1793);
                return eRet;
            }
        }
        eRet = pstCtx->funcHalVencOpsEncCfg(pstCtx->pVencOps);
        if (eRet == E_CODEC_RET_FAIL)
        {
            VenLogE("[%s_%d]funcHalVencOpsEncCfg fail\n", __FUNCTION__, 1801);
            return eRet;
        }
        eRet = HalVencRcEncode(pstSeqParam, pstFrameParam, pstCtx->pstRcSeqParam, pstCtx->eVencEngType);
        if (eRet != E_CODEC_RET_SUCCESS)
        {
            VenLogE("%s %d. HalVencRcEncode fail\n", VENC_FILE_NAME, 1808);
        }
    }
    return eRet;
}

E_CODEC_RET DrvVencCtxSetVenParaCfgUpdatePath(ST_DrvVencCtx *pstCtx, uint8 *pu8Path)
{
    HalVencRcSetVenParaCfgUpdatePath(&pstCtx->stSeqParam, pstCtx->pstRcSeqParam, &pstCtx->stFrameParam, pu8Path);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DrvVencCtxOutputVenParaCfg(ST_DrvVencCtx *pstCtx, uint8 *pu8Path)
{
    CamFsFd     pFd  = NULL;
    E_CODEC_RET eRet = E_CODEC_RET_FAIL;

    if (CamFsOpen(&pFd, pu8Path, CAM_FS_O_RDWR | CAM_FS_O_CREAT | CAM_FS_O_TRUNC, 0644) == CAM_FS_OK)
    {
        eRet = HalVencRcOutputVenParaCfg(&pstCtx->stSeqParam, pstCtx->pstRcSeqParam, &pFd);
        CamFsClose(pFd);
    }
    else
    {
        VenLogE("open %s failed\n", pu8Path);
    }
    return eRet;
}
