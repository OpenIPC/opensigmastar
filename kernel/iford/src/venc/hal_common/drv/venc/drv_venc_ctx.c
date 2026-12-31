#include <linux/string.h>
#include "../../hal/common/inc/hal_math.h"
#include "../../hal/common/inc/hal_vcodec_common.h"
#include "../../hal/iford/venc/inc/hal_venc_rc.h"
#include "../../hal/iford/venc/inc/reg/reg_dumpreg.h"
#include "../../hal/iford/venc/sstar_v5/mfe/inc/hal_mfe_ops.h"
#include "../../hal/iford/venc/sstar_v5/mhe/inc/hal_mhe_ops.h"
#include "../../hal/iford/venc/sstar_v5/venc/inc/hal_venc_dpb.h"
#include "../../hal/iford/venc/sstar_v5/venc/inc/hal_venc_ops.h"
#include "../pub/mi_venc_wrapper.h"
#include "cam_os_wrapper.h"
#include "cam_fs_wrapper.h"
#include "inc/drv_venc50_common.h"
#include "inc/drv_venc_ctx.h"
#include "inc/drv_venc_dev.h"

uint8 DrvVencCtxTransSadScaleRatio(E_VENC_SAD_SCALEDOWN eSclDownMode);

static E_CODEC_RET _DrvVencAllocRefBuf(ST_DrvVencCtx *pstCtx, ST_HalSeqParam *pstSeqParam, ST_HalDpbBufPool *pstDpbBufPool);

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
    u16 uVar1;
    MI_BOOL bVar2;
    ST_HalDpbBufPool *pSVar3;
    E_CODEC_RET EVar4;
    int iVar5;
    uint32 uVar6;
    uint32 uVar7;
    u32 uVar8;
    u32 uVar9;
    u32 uVar10;
    int iVar11;
    uint32 uVar12;
    u32 uVar13;
    ST_VencBuf *pSVar14;
    u32 uVar15;
    int iVar16;
    u32 uVar17;
    MI_BOOL bVar18;
    ST_VencBuf *local_94;
    ST_VencBuf stAlgMixBuf;
    char u8BufName[32];

    u8BufName[0] = 0;
    u8BufName[1] = 0;
    u8BufName[2] = 0;
    u8BufName[3] = 0;
    memset(u8BufName + 4,0,0x1c);
    memset(&stAlgMixBuf,0,0x18);
    bVar2 = 1;
    if ((pstSeqParam->u8TmvpEnable != 1) && (bVar2 = 0, pstSeqParam->stVenDefloatParam.enDefloatMode != E_DEFLOAT_MODE_CLOSE))
        bVar2 = 1;
    if (pstSeqParam->u8RefIfcEnable != 0 || bVar2)
    {
        if (pstSeqParam->u8RefIfcEnable == 0)
            goto LAB_60019d4a;
        uVar1 = pstSeqParam->stResParam.u16EncHeightAlign;
        bVar18 = pstSeqParam->u8RecRefRingEnable != 0;
        uVar9 = (u32)pstSeqParam->stResParam.u16EncWidthAlign;
        uVar15 = (uVar1 + 0x3f) & 0xffffffc0;
        if (bVar18)
        {
            iVar11 = 0x80;
        }
        else
            iVar11 = 0;
        iVar5 = (int)(uVar9 + 0x1f) >> 5;
        uVar17 = iVar5 << 5;
        iVar16 = (int)(uVar9 + 0x3f) >> 6;
        uVar9 = ((uVar1 >> 1) + 0x3f) & 0xffffffc0;
        uVar10 = iVar16 << 6;
        uVar13 = iVar5 * ((iVar11 + uVar15) >> 3) * 0x10;
        if (bVar18)
        {
            iVar11 = 0x40;
        }
        else
            iVar11 = 0;
        uVar8 = ((iVar11 + uVar9) >> 3) * iVar16 * 0x10;
    }
    else
    {
        if (pstSeqParam->stDeflickerSeqParam.u8SeqDeflickerEnable == 0)
            return E_CODEC_RET_SUCCESS;
    LAB_60019d4a:
        uVar15 = 0;
        uVar8 = uVar15;
        uVar9 = uVar15;
        uVar10 = uVar15;
        uVar13 = uVar15;
        uVar17 = uVar15;
    }
    if (bVar2)
    {
        if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_HEVC)
        {
            iVar11 = ((int)(pstSeqParam->stResParam.u16EncWidthAlign + 0x3f) >> 6) * 8 * ((int)(pstSeqParam->stResParam.u16EncHeightAlign + 0x3f) >> 6) * 8;
        }
        else
        {
            if (pstCtx->eVencEngType != E_VCODEC_TYPE_ENC_AV1)
                goto LAB_60019d6e;
            iVar11 = ((int)(pstSeqParam->stResParam.u16EncWidthAlign + 0x3f) >> 6) * 8 * ((int)(pstSeqParam->stResParam.u16EncHeightAlign + 0x3f) >> 6) * 0x20;
        }
        uVar12 = ((iVar11 + 0xfff) >> 0xc) * 0x1000;
        if (uVar12 < 0x2000)
            uVar12 = 0x2000;
    }
    else
    {
    LAB_60019d6e:
        uVar12 = 0;
    }
    iVar11 = (uVar15 >> 3) * (uVar17 >> 5);
    bVar18 = 0;
    iVar5 = ((int)(pstSeqParam->stResParam.u16EncWidth + 0x1f) >> 5) * ((int)(pstSeqParam->stResParam.u16EncHeight + 0x1f) >> 5);
    iVar16 = iVar5 * 0x1000;
    if (iVar16 < 0)
        iVar16 = iVar16 + 0x3ff;
    uVar15 = (iVar16 >> 10) + 0x3f;
    if ((int)uVar15 < 0)
        uVar15 = (iVar16 >> 10) + 0x7eU;
    iVar5 = iVar5 * 0x400;
    if (iVar5 < 0)
        iVar5 = iVar5 + 0x1ff;
    uVar17 = (iVar5 >> 9) + 0x3f;
    if ((int)uVar17 < 0)
        uVar17 = (iVar5 >> 9) + 0x7eU;
    uVar6 = (uVar10 >> 6) * (uVar9 >> 3) * 0x10;
    uVar7 = 0;
    pSVar3 = pstDpbBufPool;
    local_94 = pstSeqParam->stTmvpBuf;
    for (iVar5 = 0; iVar5 < pstDpbBufPool->s8PhyBufNum; iVar5 = iVar5 + 1)
    {
        if (pstSeqParam->u8RefIfcEnable == 0)
        {
            pSVar3->stPhyBufMap[0].stIfcHeaderBuf[0].u32Size = 0;
            pSVar3->stPhyBufMap[0].stIfcHeaderBuf[1].u32Size = 0;
        }
        else if (((pstSeqParam->stDpbRps.stLongTerm.u8LongTermRefUpdate == 0) && (pstSeqParam->stDpbRps.stLongTerm.u16LongTermPeriod != 0)) && (iVar5 == 0))
        {
            uVar7 = uVar7 + uVar6 + iVar11 * 0x10;
            pstDpbBufPool->stPhyBufMap[0].stIfcHeaderBuf[0].u32Size = iVar11 * 0x10;
            pstDpbBufPool->stPhyBufMap[0].stIfcHeaderBuf[1].u32Size = uVar6;
        }
        else
        {
            pSVar3->stPhyBufMap[0].stIfcHeaderBuf[0].u32Size = uVar13;
            uVar7 = uVar7 + uVar13 + uVar8;
            pSVar3->stPhyBufMap[0].stIfcHeaderBuf[1].u32Size = uVar8;
        }
        if (bVar2)
        {
            uVar7 = uVar7 + uVar12;
            local_94->u32Size = uVar12;
        }
        pSVar3 = (ST_HalDpbBufPool *)(pSVar3->stVirBufMap[0].u64IfcReadStartAddr + 1);
        bVar18 = 1;
        local_94[0x16].u32Size = uVar15 & 0xffffffc0;
        local_94[0x1a].u32Size = uVar17 & 0xffffffc0;
        uVar7 = uVar7 + (uVar15 & 0xffffffc0) + (uVar17 & 0xffffffc0);
        local_94 = local_94 + 1;
    }
    if (bVar18)
        stAlgMixBuf.u32Size = uVar7;
    stAlgMixBuf.u32Size = (stAlgMixBuf.u32Size + 0xfff) & 0xfffff000;
    if (stAlgMixBuf.u32Size < 0x2000)
        stAlgMixBuf.u32Size = 0x2000;
    CamOsSnprintf(u8BufName,0x20,"%s_%d_%d","ven_id2",(u32)pstCtx->u8VenDevId, (u32)pstCtx->stSeqParam.u8CtxId);
    EVar4 = DrvVenc50AllocateBuf(pstCtx->pDrvVencDev,(u32)pstCtx->u8CtxId,&stAlgMixBuf,NULL,u8BufName, 0);
    if (EVar4 == E_CODEC_RET_SUCCESS)
    {
        pstSeqParam->stAlgMixBuf.u32Size = stAlgMixBuf.u32Size;
        pstSeqParam->stAlgMixBuf.u32Stride = stAlgMixBuf.u32Stride;
        pstSeqParam->stAlgMixBuf.pVirtAddr = stAlgMixBuf.pVirtAddr;
        *(u32 *)((u8 *)&(pstSeqParam->stAlgMixBuf) + 0xc) = *(u32 *)((char *)&stAlgMixBuf + 12);
        pstSeqParam->stAlgMixBuf.u64PhyAddr = stAlgMixBuf.u64PhyAddr;
        pSVar14 = pstSeqParam->stTmvpBuf;
        pSVar3 = pstDpbBufPool;
        for (iVar11 = 0; iVar11 < pstDpbBufPool->s8PhyBufNum; iVar11 = iVar11 + 1)
        {
            iVar5 = *(u32 *)((char *)&stAlgMixBuf.u64PhyAddr + 4);
            uVar15 = (u32)stAlgMixBuf.u64PhyAddr;
            if (pstSeqParam->u8RefIfcEnable == 0)
            {
                iVar5 = 0;
                uVar15 = 0;
            }
            *(u32 *)&pSVar3->stPhyBufMap[0].stIfcHeaderBuf[0].u64PhyAddr = uVar15;
            *(int *)((int)&pSVar3->stPhyBufMap[0].stIfcHeaderBuf[0].u64PhyAddr + 4) = iVar5;
            uVar15 = pSVar3->stPhyBufMap[0].stIfcHeaderBuf[0].u32Size;
            pSVar3->stPhyBufMap[0].stIfcHeaderBuf[0].pVirtAddr = NULL;
            uVar9 = (u32)stAlgMixBuf.u64PhyAddr + uVar15;
            iVar16 = *(u32 *)((char *)&stAlgMixBuf.u64PhyAddr + 4) + (u32)((u32)((u32)stAlgMixBuf.u64PhyAddr) + (u32)(uVar15) < (u32)((u32)stAlgMixBuf.u64PhyAddr));
            iVar5 = iVar16;
            uVar15 = uVar9;
            if (pstSeqParam->u8RefIfcEnable == 0)
            {
                iVar5 = 0;
                uVar15 = 0;
            }
            *(u32 *)&pSVar3->stPhyBufMap[0].stIfcHeaderBuf[1].u64PhyAddr = uVar15;
            *(int *)((int)&pSVar3->stPhyBufMap[0].stIfcHeaderBuf[1].u64PhyAddr + 4) = iVar5;
            uVar15 = pSVar3->stPhyBufMap[0].stIfcHeaderBuf[1].u32Size;
            pSVar3->stPhyBufMap[0].stIfcHeaderBuf[1].pVirtAddr = NULL;
            uVar10 = uVar9 + uVar15;
            iVar16 = iVar16 + (u32)((u32)(uVar9) + (u32)(uVar15) < (u32)(uVar9));
            iVar5 = iVar16;
            uVar15 = uVar10;
            if (!bVar2)
            {
                iVar5 = 0;
                uVar15 = 0;
            }
            *(u32 *)&pSVar14->u64PhyAddr = uVar15;
            *(int *)((int)&pSVar14->u64PhyAddr + 4) = iVar5;
            pSVar3 = (ST_HalDpbBufPool *)(pSVar3->stVirBufMap[0].u64IfcReadStartAddr + 1);
            pSVar14->pVirtAddr = NULL;
            uVar15 = uVar10 + pSVar14->u32Size;
            uVar13 = pSVar14[0x16].u32Size;
            iVar16 = iVar16 + (u32)((u32)(uVar10) + (u32)(pSVar14->u32Size) < (u32)(uVar10));
            *(u32 *)&pSVar14[0x16].u64PhyAddr = uVar15;
            *(int *)((int)&pSVar14[0x16].u64PhyAddr + 4) = iVar16;
            uVar9 = uVar15 + uVar13;
            uVar10 = pSVar14[0x1a].u32Size;
            iVar16 = iVar16 + (u32)((u32)(uVar15) + (u32)(uVar13) < (u32)(uVar15));
            *(u32 *)&pSVar14[0x1a].u64PhyAddr = uVar9;
            *(int *)((int)&pSVar14[0x1a].u64PhyAddr + 4) = iVar16;
            *(u32 *)&stAlgMixBuf.u64PhyAddr = uVar9 + uVar10;
            pSVar14[0x16].pVirtAddr = NULL;
            pSVar14[0x1a].pVirtAddr = NULL;
            *(u32 *)((char *)&stAlgMixBuf.u64PhyAddr + 4) = iVar16 + (u32)((u32)(uVar9) + (u32)(uVar10) < (u32)(uVar9));
            pSVar14 = pSVar14 + 1;
        }
        return E_CODEC_RET_SUCCESS;
    }
    VenLogE("%s %d. alloc fbcd&tmvp buffer fail, size %x, name %s\n","drv_venc_ctx.c",0x224, stAlgMixBuf.u32Size,u8BufName);
    return EVar4;
}

static E_CODEC_RET _DrvVencAllocInstMixBuf(ST_DrvVencCtx *pstCtx, ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam)
{
    E_CODEC_RET EVar1;
    void *pvVar2;
    u32 uVar3;
    u32 uVar4;
    ST_HalFrameParam *pSVar5;
    uint16 *puVar6;
    u32 uVar7;
    u32 uVar8;
    int iVar9;
    MI_BOOL bVar10;
    ST_VencBuf stInstMixBuf;
    char u8BufName[32];

    u8BufName[0] = 0;
    u8BufName[1] = 0;
    u8BufName[2] = 0;
    u8BufName[3] = 0;
    memset(u8BufName + 4,0,0x1c);
    memset(&stInstMixBuf.u32Stride,0,0x14);
    pstSeqParam->stHeaderBuf.u32Size = 0x1000;
    pstSeqParam->stRiscvFrameBuf.u32Size = 0x200;
    pstFrameParam->stCurFrameRcInfo.stAlgLutBuf.u32Size = 0x200;
    pstFrameParam->stCurFrameRcInfo.stReEncodeParam[0].u32Size = 0x100;
    pstFrameParam->stCurFrameRcInfo.stReEncodeParam[1].u32Size = 0x100;
    pstFrameParam->stCurFrameRcInfo.stReEncodeParam[2].u32Size = 0x100;
    pstFrameParam->stCurFrameRcInfo.stReEncodeParam[3].u32Size = 0x100;
    pstSeqParam->stScalingListBuf.u32Size = 0x180;
    pstSeqParam->stCmdqBufInfo.stCmdqBuf.u32Size = 0x2000;
    pstSeqParam->stSadResultBuf.u32Size = 0x40;
    stInstMixBuf.u32Size = 0x39c0;
    if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_HEVC)
    {
        uVar3 = (((((pstSeqParam->stResParam.u16EncWidthAlign + 0x1f) >> 5) * ((int)(pstSeqParam->stResParam.u16EncHeightAlign + 0x1f) >> 5) + 0x7f) & 0xffffff80) + 0x107f) & 0x3fff000;
        pstSeqParam->stPmvBufInfo.u32Size = uVar3;
        stInstMixBuf.u32Size = uVar3 + 0x39c0;
    }
    else
        CamOsMemset(&pstSeqParam->stPmvBufInfo,0,0x18);
    stInstMixBuf.u32Size = (stInstMixBuf.u32Size + 0xfff) & 0xfffff000;
    if (stInstMixBuf.u32Size < 0x2000)
        stInstMixBuf.u32Size = 0x2000;
    CamOsSnprintf(u8BufName,0x20,"%s_%d_%d","ven_id3",(u32)pstCtx->u8VenDevId, (u32)pstCtx->stSeqParam.u8CtxId);
    EVar1 = DrvVenc50AllocateBuf(pstCtx->pDrvVencDev,(u32)pstCtx->u8CtxId,&stInstMixBuf,NULL,u8BufName, 1);
    if (EVar1 == E_CODEC_RET_SUCCESS)
    {
        pstSeqParam->stInstMixBuf.u32Size = stInstMixBuf.u32Size;
        pstSeqParam->stInstMixBuf.u32Stride = stInstMixBuf.u32Stride;
        pstSeqParam->stInstMixBuf.pVirtAddr = stInstMixBuf.pVirtAddr;
        *(u32 *)((u8 *)&(pstSeqParam->stInstMixBuf) + 0xc) = *(u32 *)((char *)&stInstMixBuf + 12);
        pstSeqParam->stInstMixBuf.u64PhyAddr = stInstMixBuf.u64PhyAddr;
        CamOsMemset(stInstMixBuf.pVirtAddr,0,pstSeqParam->stInstMixBuf.u32Size);
        uVar3 = pstSeqParam->stInstMixBuf.u32Size;
        pvVar2 = pstSeqParam->stInstMixBuf.pVirtAddr;
        if (pstSeqParam->funcFlushCacheCb == NULL)
        {
            CamOsMemFlush(pvVar2,uVar3);
        }
        else
            (*pstSeqParam->funcFlushCacheCb)(pvVar2,uVar3);
        pstSeqParam->stHeaderBuf.u64PhyAddr = stInstMixBuf.u64PhyAddr;
        pstSeqParam->stHeaderBuf.pVirtAddr = stInstMixBuf.pVirtAddr;
        uVar3 = pstSeqParam->stHeaderBuf.u32Size;
        uVar7 = (u32)stInstMixBuf.u64PhyAddr + uVar3;
        iVar9 = *(u32 *)((char *)&stInstMixBuf.u64PhyAddr + 4) + (u32)((u32)((u32)stInstMixBuf.u64PhyAddr) + (u32)(uVar3) < (u32)((u32)stInstMixBuf.u64PhyAddr));
        *(u32 *)&pstSeqParam->stRiscvFrameBuf.u64PhyAddr = uVar7;
        *(int *)((int)&pstSeqParam->stRiscvFrameBuf.u64PhyAddr + 4) = iVar9;
        pstSeqParam->stRiscvFrameBuf.pVirtAddr = (void *)((int)stInstMixBuf.pVirtAddr + uVar3);
        uVar4 = pstSeqParam->stRiscvFrameBuf.u32Size;
        uVar8 = uVar7 + uVar4;
        pvVar2 = (void *)((int)((int)stInstMixBuf.pVirtAddr + uVar3) + uVar4);
        uVar3 = pstFrameParam->stCurFrameRcInfo.stAlgLutBuf.u32Size;
        iVar9 = iVar9 + (u32)((u32)(uVar7) + (u32)(uVar4) < (u32)(uVar7));
        pstFrameParam->stCurFrameRcInfo.stAlgLutBuf.pVirtAddr = pvVar2;
        *(u32 *)&pstFrameParam->stCurFrameRcInfo.stAlgLutBuf.u64PhyAddr = uVar8;
        *(int *)((int)&pstFrameParam->stCurFrameRcInfo.stAlgLutBuf.u64PhyAddr + 4) = iVar9;
        pvVar2 = (void *)((int)pvVar2 + uVar3);
        uVar4 = uVar8 + uVar3;
        iVar9 = iVar9 + (u32)((u32)(uVar8) + (u32)(uVar3) < (u32)(uVar8));
        pstFrameParam->stCurFrameRcInfo.stReEncodeParam[0].pVirtAddr = pvVar2;
        *(u32 *)&pstFrameParam->stCurFrameRcInfo.stReEncodeParam[0].u64PhyAddr = uVar4;
        *(int *)((int)&pstFrameParam->stCurFrameRcInfo.stReEncodeParam[0].u64PhyAddr + 4) = iVar9;
        pSVar5 = pstFrameParam;
        do
        {
            uVar3 = pSVar5->stCurFrameRcInfo.stReEncodeParam[0].u32Size;
            puVar6 = &pSVar5->u16ColRefPoc;
            bVar10 = ((u32)(uVar4) + (u32)(uVar3) < (u32)(uVar4));
            uVar4 = uVar4 + uVar3;
            pvVar2 = (void *)((int)pvVar2 + uVar3);
            iVar9 = iVar9 + (u32)bVar10;
            pSVar5->stCurFrameRcInfo.stReEncodeParam[1].pVirtAddr = pvVar2;
            *(u32 *)&pSVar5->stCurFrameRcInfo.stReEncodeParam[1].u64PhyAddr = uVar4;
            *(int *)((int)&pSVar5->stCurFrameRcInfo.stReEncodeParam[1].u64PhyAddr + 4) = iVar9;
            pSVar5 = (ST_HalFrameParam *)puVar6;
        } while ((uint32 *)puVar6 != pstFrameParam->u32MultiTileStartPhyAddr + 4);
        uVar3 = pstFrameParam->stCurFrameRcInfo.stReEncodeParam[3].u32Size;
        uVar7 = uVar4 + uVar3;
        iVar9 = iVar9 + (u32)((u32)(uVar4) + (u32)(uVar3) < (u32)(uVar4));
        *(u32 *)&pstSeqParam->stScalingListBuf.u64PhyAddr = uVar7;
        *(int *)((int)&pstSeqParam->stScalingListBuf.u64PhyAddr + 4) = iVar9;
        pstSeqParam->stScalingListBuf.pVirtAddr = (void *)((int)pvVar2 + uVar3);
        uVar4 = pstSeqParam->stScalingListBuf.u32Size;
        uVar8 = uVar7 + uVar4;
        pvVar2 = (void *)((int)((int)pvVar2 + uVar3) + uVar4);
        iVar9 = iVar9 + (u32)((u32)(uVar7) + (u32)(uVar4) < (u32)(uVar7));
        *(u32 *)&pstSeqParam->stCmdqBufInfo.stCmdqBuf.u64PhyAddr = uVar8;
        *(int *)((int)&pstSeqParam->stCmdqBufInfo.stCmdqBuf.u64PhyAddr + 4) = iVar9;
        pstSeqParam->stCmdqBufInfo.stCmdqBuf.pVirtAddr = pvVar2;
        uVar3 = pstSeqParam->stCmdqBufInfo.stCmdqBuf.u32Size;
        uVar4 = uVar8 + uVar3;
        pvVar2 = (void *)((int)pvVar2 + uVar3);
        iVar9 = iVar9 + (u32)((u32)(uVar8) + (u32)(uVar3) < (u32)(uVar8));
        *(u32 *)&pstSeqParam->stSadResultBuf.u64PhyAddr = uVar4;
        *(int *)((int)&pstSeqParam->stSadResultBuf.u64PhyAddr + 4) = iVar9;
        pstSeqParam->stSadResultBuf.pVirtAddr = pvVar2;
        uVar3 = pstSeqParam->stSadResultBuf.u32Size;
        CamOsMemset(pstSeqParam->stRdoCdfTableBuf,0,0x30);
        CamOsMemset(pstSeqParam->stEntropyCdfTableBuf,0,0x30);
        if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_HEVC)
        {
            uVar7 = pstSeqParam->stEntropyCdfTableBuf[1].u32Size;
            *(u32 *)&pstSeqParam->stPmvBufInfo.u64PhyAddr = uVar7 + uVar3 + uVar4;
            *(u32 *)((int)&pstSeqParam->stPmvBufInfo.u64PhyAddr + 4) = iVar9 + (u32)((u32)(uVar7) + (u32)(uVar3) < (u32)(uVar7)) + (u32)((u32)(uVar7 + uVar3) + (u32)(uVar4) < (u32)(uVar7 + uVar3));
            pstSeqParam->stPmvBufInfo.pVirtAddr = (void *)((int)pvVar2 + uVar3 + uVar7);
        }
    }
    else
        VenLogE("%s %d. alloc dump reg buffer fail, size %x, name %s\n","drv_venc_ctx.c",0x30f, stInstMixBuf.u32Size,u8BufName);
    return EVar1;
}

static E_CODEC_RET _DrvVencCtxCheckScdnParam(ST_HalSeqParam *pstSeqParam, uint16 u16OutYuvWidth, uint16 u16OutYuvHeight)
{
    char *pcVar1;
    u32 v2;
    u32 v0;
    u32 uVar2;
    u32 v1;
    u32 v3;
    u32 uVar3;

    v3 = (u32)u16OutYuvHeight;
    v2 = (u32)u16OutYuvWidth;
    if ((v2 == 0) || (v3 == 0))
    {
        uVar2 = 0x89;
        pcVar1 = "%s %d. output yuv res(%dx%d) invalid\n";
    }
    else
    {
        if ((0x3f < v2) && (0x3f < v3))
        {
            v0 = (u32)pstSeqParam->stResParam.u16EncWidth;
            v1 = (u32)pstSeqParam->stResParam.u16EncHeight;
            if ((v0 < v2) || (v1 < v3))
            {
                pcVar1 = "%s %d. not support scaling up, (%dx%d)->(%dx%d)\n";
                uVar2 = 0x95;
                uVar3 = v3;
            }
            else
            {
                if ((0x800 < v2) && (pstSeqParam->stScdnInfo.u8ByPassMode == 0))
                {
                    v3 = 0x800;
                    uVar2 = 0x9b;
                    pcVar1 = "%s %d. output yuv width:%d>%d\n";
                    goto LAB_6001a4ce;
                }
                if (((u16OutYuvWidth | u16OutYuvHeight) & 1) == 0)
                {
                    if ((v0 <= v2 * 0x10) && (v1 <= v3 * 0x10))
                        return (u16OutYuvWidth | u16OutYuvHeight) & E_CODEC_RET_FAIL;
                    VenLogW("input (%dx%d) output(%dx%d), and scaling w/h ratio only support max %d times\n", v0,v1,v2,v3,0x10);
                    return ~E_CODEC_RET_SUCCESS;
                }
                uVar3 = 2;
                v1 = 2;
                uVar2 = 0xa1;
                pcVar1 = "%s %d. output yuv width:%d need be %d pixel align, height:%d need be %d pixel align\n";
                v0 = v2;
                v2 = v3;
            }
            VenLogW(pcVar1,"drv_venc_ctx.c",uVar2,v0,v1,v2,uVar3);
            return E_CODEC_RET_FAIL;
        }
        uVar2 = 0x8f;
        pcVar1 = "%s %d. scaling output (%dx%d) is too small\n";
    }
LAB_6001a4ce:
    VenLogW(pcVar1,"drv_venc_ctx.c",uVar2,v2,v3);
    return E_CODEC_RET_FAIL;
}

static E_CODEC_RET _DrvVencCtxCheckScdnOutputBuff(ST_HalSeqParam *pstSeqParam, uint16 u16OutYuvWidth, uint16 u16OutYuvHeight)
{
    ST_HalEncScdnInfo *pstScdnInfo = &pstSeqParam->stScdnInfo;

    if (pstScdnInfo->u16OutputBuffStrideY == 0 || pstScdnInfo->u16OutputBuffStrideC == 0)
    {
        VenLogW("%s %d. output stride %u %u is 0!\n", VENC_FILE_NAME, 0x55, pstScdnInfo->u16OutputBuffStrideY, pstScdnInfo->u16OutputBuffStrideC);
        return E_CODEC_RET_FAIL;
    }
    if (pstScdnInfo->u16OutputBuffStrideY % 16 || pstScdnInfo->u16OutputBuffStrideC % 16)
    {
        VenLogW("%s %d. output stride %u %u need 16 align\n", VENC_FILE_NAME, 0x5d, pstScdnInfo->u16OutputBuffStrideY, pstScdnInfo->u16OutputBuffStrideC);
        return E_CODEC_RET_FAIL;
    }
    if (pstScdnInfo->u16OutputBuffStrideY < u16OutYuvWidth || pstScdnInfo->u16OutputBuffStrideC < u16OutYuvWidth)
    {
        VenLogW("%s %d. output stride %u %u need > output width %d\n", VENC_FILE_NAME, 0x64, pstScdnInfo->u16OutputBuffStrideY, pstScdnInfo->u16OutputBuffStrideC, u16OutYuvWidth);
        return E_CODEC_RET_FAIL;
    }
    if (pstScdnInfo->u64OutputBuffBaseY == 0 || pstScdnInfo->u64OutputBuffBaseC == 0)
    {
        VenLogW("%s %d. output buf addr 0x%llx 0x%llx is 0!\n", VENC_FILE_NAME, 0x6b, pstScdnInfo->u64OutputBuffBaseY, pstScdnInfo->u64OutputBuffBaseC);
        return E_CODEC_RET_FAIL;
    }
    if ((pstScdnInfo->u64OutputBuffBaseY < pstScdnInfo->u64OutputBuffBaseC && pstScdnInfo->u64OutputBuffBaseY + (uint64)pstScdnInfo->u16OutputBuffStrideY * u16OutYuvHeight > pstScdnInfo->u64OutputBuffBaseC)
        || (pstScdnInfo->u64OutputBuffBaseC < pstScdnInfo->u64OutputBuffBaseY && pstScdnInfo->u64OutputBuffBaseC + (uint64)pstScdnInfo->u16OutputBuffStrideC * u16OutYuvHeight / 2 > pstScdnInfo->u64OutputBuffBaseY))
    {
        VenLogW("%s %d. output buff y addr:0x%llx stride:%d height:%d, buff c add:0x%llx stride:%d overlay.\n", VENC_FILE_NAME, 0x75, pstScdnInfo->u64OutputBuffBaseY, pstScdnInfo->u16OutputBuffStrideY, u16OutYuvHeight,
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
            VenLogW("%s %d. output width %d>=%d, force dda\n", VENC_FILE_NAME, 215, u16OutWidth, DRV_VENC_DDA_LINE_WIDTH);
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
    uint16 uVar1;
    uint16 uVar2;
    u8 bVar3;
    uint16 u16OutYuvWidth;
    uint16 u16OutYuvHeight;
    uint32 u32ScdnMode;
    E_CODEC_RET EVar4;
    char *pu8Fmt;
    u32 uVar5;

    u16OutYuvWidth = pstFrameParam->u16OutputWidth;
    u16OutYuvHeight = pstFrameParam->u16OutputHeight;
    EVar4 = _DrvVencCtxCheckScdnParam(pstSeqParam,u16OutYuvWidth,u16OutYuvHeight);
    if (EVar4 == E_CODEC_RET_SUCCESS)
    {
        EVar4 = _DrvVencCtxCheckScdnOutputBuff(pstSeqParam,u16OutYuvWidth,u16OutYuvHeight);
        if (EVar4 == E_CODEC_RET_SUCCESS)
        {
            if ((((pstSeqParam->stScdnInfo.u16InputWidth == pstSeqParam->stResParam.u16EncWidth) && (pstSeqParam->stScdnInfo.u16InputHeight == pstSeqParam->stResParam.u16EncHeight)) && (pstSeqParam->stScdnInfo.u16OutputWidth == u16OutYuvWidth)) && (pstSeqParam->stScdnInfo.u16OutputHeight == u16OutYuvHeight))
                return E_CODEC_RET_SUCCESS;
            CamOsMemset(&pstSeqParam->stScdnInfo.stDdaInfo,0,8);
            CamOsMemset(&pstSeqParam->stScdnInfo.stHvsdInfo,0,0x28);
            uVar1 = pstSeqParam->stResParam.u16EncWidth;
            pstSeqParam->stScdnInfo.u16InputWidth = uVar1;
            uVar2 = pstSeqParam->stResParam.u16EncHeight;
            pstSeqParam->stScdnInfo.u16OutputWidth = u16OutYuvWidth;
            pstSeqParam->stScdnInfo.u16OutputHeight = u16OutYuvHeight;
            pstSeqParam->stScdnInfo.u16InputHeight = uVar2;
            pstSeqParam->stScdnInfo.u8ByPassMode = uVar1 == u16OutYuvWidth && uVar2 == u16OutYuvHeight;
            pstSeqParam->stScdnInfo.eScdnMode = g_u32ScdnMode & 0xf;
            if (uVar1 != u16OutYuvWidth || uVar2 != u16OutYuvHeight)
            {
                _DrvVencCtxGetDdaOutSize(pstSeqParam);
                _DrvVencCtxSetDdaConfig(pstSeqParam);
                u32ScdnMode = g_u32ScdnMode;
                pstSeqParam->stScdnInfo.stHvsdInfo.stHsdInfo.u16OutSize = pstSeqParam->stScdnInfo.u16OutputWidth;
                pstSeqParam->stScdnInfo.stHvsdInfo.stVsdInfo.u16OutSize = pstSeqParam->stScdnInfo.u16OutputHeight;
                _DrvVencCtxSetHvsdConfig(pstCtx,pstSeqParam,u32ScdnMode);
            }
            pstSeqParam->stScdnInfo.u8Avg444To420 = 1;
            return E_CODEC_RET_SUCCESS;
        }
        bVar3 = pstCtx->stSeqParam.u8CtxId;
        uVar5 = 0x184;
        pu8Fmt = "%s %d. need check ctx:%d output yuv buff\n";
    }
    else
    {
        bVar3 = pstCtx->stSeqParam.u8CtxId;
        uVar5 = 0x17c;
        pu8Fmt = "%s %d. need check ctx:%d bind inst or output yuv resolution\n";
    }
    VenLogW(pu8Fmt,"drv_venc_ctx.c",uVar5,(u32)bVar3);
    CamOsMemset(&pstSeqParam->stScdnInfo,0,0x58);
    pstFrameParam->u8OutputYuv = 0;
    return EVar4;
}

static E_CODEC_RET _DrvVencAllocRefBuf(ST_DrvVencCtx *pstCtx, ST_HalSeqParam *pstSeqParam, ST_HalDpbBufPool *pstDpbBufPool)
{
    MI_BOOL bVar1;
    int iVar2;
    u32 uVar3;
    int iVar4;
    uint32 uVar5;
    u32 uVar6;
    int iVar7;
    uint32 uVar8;
    u32 uVar9;
    E_CODEC_RET EVar10;
    u32 uVar11;
    ST_VencBuf *pBuf;
    ST_HalDpbBufPool *pSVar12;
    ST_VencBuf stRefBuf;
    char u8BufName[32];

    bVar1 = 0;
    u8BufName[0] = 0;
    u8BufName[1] = 0;
    u8BufName[2] = 0;
    u8BufName[3] = 0;
    memset(u8BufName + 4,0,0x1c);
    pstDpbBufPool->u8SaveBuf = pstSeqParam->u8RefIfcEnable;
    if ((pstSeqParam->u8RefIfcEnable == 0) || (pstSeqParam->u8RecRefRingEnable == 0))
    {
        bVar1 = 0;
    }
    else if ((pstSeqParam->stDpbRps.stLongTerm.u8LongTermRefUpdate == 0) && (bVar1 = 0, pstSeqParam->stDpbRps.stLongTerm.u16LongTermPeriod != 0))
        bVar1 = 1;
    pstDpbBufPool->u8LtrISaveBuf = bVar1;
    uVar6 = (u32)pstSeqParam->stResParam.u16EncWidthAlign;
    iVar4 = (int)(uVar6 + 0x1f) >> 5;
    iVar2 = (int)(pstSeqParam->stResParam.u16EncHeightAlign + 0x1f) >> 5;
    iVar7 = ((int)(uVar6 + 0x3f) >> 6) * 0x40;
    uVar11 = iVar7 * iVar2 * 0x10;
    uVar6 = iVar4 * iVar2 * 0x400;
    if (pstSeqParam->u8RecRefRingEnable == 0)
    {
        iVar2 = 0;
    }
    else
        iVar2 = 0x80;
    pstDpbBufPool->u32ReconFbYSizeBuf0 = uVar6;
    pstDpbBufPool->u32ReconFbUvSizeBuf0 = uVar11;
    uVar8 = uVar11 + ((u32)(iVar2 * iVar7) >> 1);
    uVar5 = uVar6 + iVar2 * iVar4 * 0x20;
    pstDpbBufPool->u32ReconFbYSize = uVar5;
    pstDpbBufPool->u32ReconFbUvSize = uVar8;
    if (bVar1)
    {
        CamOsSnprintf(u8BufName,0x20,"%s_%d_%d_%d","ven_id0",(u32)pstCtx->u8VenDevId, (u32)pstCtx->stSeqParam.u8CtxId,0);
        stRefBuf.u32Size = (uVar6 + 0xfff + uVar5) & 0xfffff000;
        if (stRefBuf.u32Size < 0x2000)
            stRefBuf.u32Size = 0x2000;
        EVar10 = DrvVenc50AllocateBuf(pstCtx->pDrvVencDev,(u32)pstCtx->u8CtxId,&stRefBuf,NULL,u8BufName, 0);
        if (EVar10 == E_CODEC_RET_SUCCESS)
        {
            pstDpbBufPool->stPhyBufMap[0].stDpbBuf[0].u32Size = stRefBuf.u32Size;
            pstDpbBufPool->stPhyBufMap[1].stDpbBuf[0].u32Size = uVar5;
            pstDpbBufPool->stPhyBufMap[0].stDpbBuf[0].u64PhyAddr = stRefBuf.u64PhyAddr;
            *(u32 *)&pstDpbBufPool->stPhyBufMap[1].stDpbBuf[0].u64PhyAddr = (u32)stRefBuf.u64PhyAddr + uVar6;
            *(u32 *)((int)&pstDpbBufPool->stPhyBufMap[1].stDpbBuf[0].u64PhyAddr + 4) = *(u32 *)((char *)&stRefBuf.u64PhyAddr + 4) + (u32)((u32)((u32)stRefBuf.u64PhyAddr) + (u32)(uVar6) < (u32)((u32)stRefBuf.u64PhyAddr));
            CamOsSnprintf(u8BufName,0x20,"%s_%d_%d_%d","ven_id0",(u32)pstCtx->u8VenDevId, (u32)pstCtx->stSeqParam.u8CtxId,1);
            stRefBuf.u32Size = (uVar11 + 0xfff + uVar8) & 0xfffff000;
            if (stRefBuf.u32Size < 0x2000)
                stRefBuf.u32Size = 0x2000;
            EVar10 = DrvVenc50AllocateBuf(pstCtx->pDrvVencDev,(u32)pstCtx->u8CtxId,&stRefBuf,NULL,u8BufName ,0);
            if (EVar10 == E_CODEC_RET_SUCCESS)
            {
                pstDpbBufPool->stPhyBufMap[0].stDpbBuf[1].u32Size = stRefBuf.u32Size;
                pstDpbBufPool->stPhyBufMap[1].stDpbBuf[1].u32Size = uVar8;
                pstDpbBufPool->stPhyBufMap[0].stDpbBuf[1].u64PhyAddr = stRefBuf.u64PhyAddr;
                *(u32 *)&pstDpbBufPool->stPhyBufMap[1].stDpbBuf[1].u64PhyAddr = (u32)stRefBuf.u64PhyAddr + uVar11;
                *(u32 *)((int)&pstDpbBufPool->stPhyBufMap[1].stDpbBuf[1].u64PhyAddr + 4) = *(u32 *)((char *)&stRefBuf.u64PhyAddr + 4) + (u32)((u32)((u32)stRefBuf.u64PhyAddr) + (u32)(uVar11) < (u32)((u32)stRefBuf.u64PhyAddr));
                return E_CODEC_RET_SUCCESS;
            }
            DrvVenc50FreeBuf(pstCtx->pDrvVencDev,(u32)pstCtx->u8CtxId, pstDpbBufPool->stPhyBufMap[0].stDpbBuf,NULL);
            iVar2 = 0x291;
        }
        else
            iVar2 = 0x282;
    LAB_6001a2ce:
        VenLogE("%s %d. alloc rec buffer fail, size %x, name %s\n","drv_venc_ctx.c",iVar2, stRefBuf.u32Size,u8BufName);
    }
    else
    {
        uVar9 = (uVar5 + 0xfff + uVar8) & 0xfffff000;
        if (uVar9 < 0x2000)
            uVar9 = 0x2000;
        iVar2 = 0;
        pSVar12 = pstDpbBufPool;
    LAB_6001a262:
        if (iVar2 < pstDpbBufPool->s8PhyBufNum)
        {
            CamOsSnprintf(u8BufName,0x20,"%s_%d_%d_%d","ven_id0",(u32)pstCtx->u8VenDevId, (u32)pstCtx->stSeqParam.u8CtxId,iVar2);
            if (((pstSeqParam->stDpbRps.stLongTerm.u8LongTermRefUpdate == 0) && (pstSeqParam->stDpbRps.stLongTerm.u16LongTermPeriod != 0)) && (iVar2 == 0))
            {
                pstDpbBufPool->stPhyBufMap[0].stDpbBuf[1].u32Size = uVar11;
                stRefBuf.u32Size = (uVar6 + 0xfff + uVar11) & 0xfffff000;
                if (stRefBuf.u32Size < 0x2000)
                    stRefBuf.u32Size = 0x2000;
                pstDpbBufPool->stPhyBufMap[0].stDpbBuf[0].u32Size = uVar6;
            }
            else
            {
                pSVar12->stPhyBufMap[0].stDpbBuf[0].u32Size = uVar5;
                pSVar12->stPhyBufMap[0].stDpbBuf[1].u32Size = uVar8;
                stRefBuf.u32Size = uVar9;
            }
            EVar10 = DrvVenc50AllocateBuf(pstCtx->pDrvVencDev,(u32)pstCtx->u8CtxId,&stRefBuf,NULL,u8BufName ,0);
            if (EVar10 == E_CODEC_RET_SUCCESS)
                goto LAB_6001a444;
            pBuf = pstDpbBufPool->stPhyBufMap[0].stDpbBuf;
            for (iVar2 = 0; iVar2 < pstDpbBufPool->s8PhyBufNum; iVar2 = iVar2 + 1)
            {
                if (pBuf->u64PhyAddr != 0)
                    DrvVenc50FreeBuf(pstCtx->pDrvVencDev,(u32)pstCtx->u8CtxId,pBuf,NULL);
                pBuf = (ST_VencBuf *)&pBuf[7].u64PhyAddr;
            }
            iVar2 = 0x2b8;
            goto LAB_6001a2ce;
        }
        EVar10 = E_CODEC_RET_SUCCESS;
    }
    return EVar10;
LAB_6001a444:
    iVar2 = iVar2 + 1;
    uVar3 = pSVar12->stPhyBufMap[0].stDpbBuf[0].u32Size;
    pSVar12->stPhyBufMap[0].stDpbBuf[0].pVirtAddr = NULL;
    pSVar12->stPhyBufMap[0].stDpbBuf[0].u64PhyAddr = stRefBuf.u64PhyAddr;
    pSVar12->stPhyBufMap[0].stDpbBuf[1].pVirtAddr = NULL;
    *(u32 *)&pSVar12->stPhyBufMap[0].stDpbBuf[1].u64PhyAddr = (u32)stRefBuf.u64PhyAddr + uVar3;
    *(u32 *)((int)&pSVar12->stPhyBufMap[0].stDpbBuf[1].u64PhyAddr + 4) = *(u32 *)((char *)&stRefBuf.u64PhyAddr + 4) + (u32)((u32)((u32)stRefBuf.u64PhyAddr) + (u32)(uVar3) < (u32)((u32)stRefBuf.u64PhyAddr));
    pSVar12 = (ST_HalDpbBufPool *)(pSVar12->stVirBufMap[0].u64IfcReadStartAddr + 1);
    goto LAB_6001a262;
}

static E_CODEC_RET _DrvVencFreeInstBuf(ST_DrvVencCtx *pstCtx)
{
    u8 *puVar1;
    ST_VencBuf *pSVar2;
    ST_VencBuf *p0;
    int iVar3;
    int iVar4;

    iVar4 = (int)pstCtx->stSeqParam.stDpbBufPool.s8PhyBufNum;
    pSVar2 = &pstCtx->stSeqParam.stAlgMixBuf;
    if (pstCtx->stSeqParam.stAlgMixBuf.u32Size != 0)
        DrvVenc50FreeBuf(pstCtx->pDrvVencDev,(u32)pstCtx->u8CtxId,pSVar2,NULL);
    CamOsMemset(pSVar2,0,0x18);
    if (pstCtx->stSeqParam.stDpbBufPool.u8LtrISaveBuf == 0)
    {
        pSVar2 = pstCtx->stSeqParam.stDpbBufPool.stPhyBufMap[0].stDpbBuf;
        for (iVar3 = 0; iVar3 < iVar4; iVar3 = iVar3 + 1)
        {
            if (pSVar2->u32Size != 0)
                DrvVenc50FreeBuf(pstCtx->pDrvVencDev,(u32)pstCtx->u8CtxId,pSVar2,NULL);
            pSVar2 = (ST_VencBuf *)&pSVar2[7].u64PhyAddr;
        }
    }
    else
    {
        if (pstCtx->stSeqParam.stDpbBufPool.stPhyBufMap[0].stDpbBuf[0].u32Size != 0)
            DrvVenc50FreeBuf(pstCtx->pDrvVencDev,(u32)pstCtx->u8CtxId, pstCtx->stSeqParam.stDpbBufPool.stPhyBufMap[0].stDpbBuf,NULL);
        pSVar2 = pstCtx->stSeqParam.stDpbBufPool.stPhyBufMap[0].stDpbBuf + 1;
        if (pSVar2->u32Size != 0)
            DrvVenc50FreeBuf(pstCtx->pDrvVencDev,(u32)pstCtx->u8CtxId,pSVar2,NULL);
        pstCtx->stSeqParam.stDpbBufPool.u8LtrISaveBuf = 0;
    }
    p0 = pstCtx->stSeqParam.stDpbBufPool.stPhyBufMap[0].stIfcHeaderBuf;
    pSVar2 = &pstCtx->stSeqParam.stRiscvFrameBuf;
    for (iVar3 = 0; iVar3 < iVar4; iVar3 = iVar3 + 1)
    {
        CamOsMemset(p0,0,0x18);
        CamOsMemset(p0 + 1,0,0x18);
        CamOsMemset(pSVar2 + 1,0,0x18);
        CamOsMemset((void *)((int)(p0 + -4) + 0x10),0,0x18);
        CamOsMemset((void *)((int)(p0 + -3) + 0x10),0,0x18);
        CamOsMemset(pSVar2 + 0x17,0,0x18);
        CamOsMemset(pSVar2 + 0x1b,0,0x18);
        p0 = (ST_VencBuf *)((int)(p0 + 7) + 0x10);
        pSVar2 = pSVar2 + 1;
    }
    pSVar2 = &pstCtx->stSeqParam.stInstMixBuf;
    if (pstCtx->stSeqParam.stInstMixBuf.u32Size != 0)
        DrvVenc50FreeBuf(pstCtx->pDrvVencDev,(u32)pstCtx->u8CtxId,pSVar2,NULL);
    CamOsMemset(pSVar2,0,0x18);
    CamOsMemset(&pstCtx->stSeqParam.stHeaderBuf,0,0x18);
    CamOsMemset(&pstCtx->stSeqParam.stSadResultBuf,0,0x18);
    puVar1 = pstCtx->stSeqParam.pUserData;
    if (puVar1 != NULL)
    {
        CamOsMemRelease(puVar1);
        g_s32VenMemAllcReleaseCnt = g_s32VenMemAllcReleaseCnt + -1;
        pstCtx->stSeqParam.pUserData = NULL;
        pstCtx->stSeqParam.s16UserDataTotalSize = 0;
        pstCtx->stSeqParam.s16UserDataSize = 0;
        pstCtx->stSeqParam.s16UserDataCnt = 0;
    }
    puVar1 = pstCtx->stSeqParam.pUserData;
    if (puVar1 != NULL)
    {
        CamOsMemRelease(puVar1);
        g_s32VenMemAllcReleaseCnt = g_s32VenMemAllcReleaseCnt + -1;
        pstCtx->stSeqParam.pUserData = NULL;
        pstCtx->stSeqParam.s16UserDataTotalSize = 0;
        pstCtx->stSeqParam.s16UserDataSize = 0;
        pstCtx->stSeqParam.s16UserDataCnt = 0;
    }
    return E_CODEC_RET_SUCCESS;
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

E_CODEC_RET DrvVencCtxSetSplitPenalty(ST_HalPenaltyParam *pstPenaltyParam)
{
    int iVar1;

    iVar1 = HalVcodecMathIntMin((int)pstPenaltyParam->s16Intra8x8Penalty, (int)pstPenaltyParam->s16Inter8x8Penalty);
    iVar1 = HalVcodecMathIntMin(iVar1,(int)pstPenaltyParam->s16Skip8x8Penalty);
    iVar1 = HalVcodecMathIntMin(iVar1,(int)pstPenaltyParam->s16Intra4x4Penalty);
    pstPenaltyParam->s16Cu16SplitPenalty = (int16)(iVar1 << 2);
    iVar1 = HalVcodecMathIntMin((int)pstPenaltyParam->s16Intra16x16Penalty, (int)pstPenaltyParam->s16Inter16x16Penalty);
    iVar1 = HalVcodecMathIntMin(iVar1,(int)pstPenaltyParam->s16Skip16x16Penalty);
    iVar1 = HalVcodecMathIntMin(iVar1,(int)pstPenaltyParam->s16Cu16SplitPenalty);
    pstPenaltyParam->s16Cu32SplitPenalty = (int16)(iVar1 << 2);
    return E_CODEC_RET_SUCCESS;
}

static E_CODEC_RET DrvVencCtxOpenSad(ST_DrvVencCtx *pstCtx, uint32 *pu32SadBufSize)
{
    u16 uVar1;
    u16 uVar2;
    E_VENC_SAD_SCALEDOWN EVar3;
    E_CODEC_RET EVar4;
    E_VENC_SAD_SCALEDOWN v0;
    u32 uVar5;
    uint8 uVar6;
    u32 uVar7;
    u32 uVar8;
    u32 a;
    ST_HalSadInfo *pstSadInfo;
    u64 uVar9;

    pstSadInfo = &pstCtx->stSeqParam.stSadInfo;
    uVar1 = pstCtx->stSeqParam.stResParam.u16EncWidth;
    uVar8 = (u32)uVar1;
    uVar2 = pstCtx->stSeqParam.stResParam.u16EncHeight;
    a = (u32)uVar2;
    HalVencRcSetSadDefaultParameter(pstSadInfo);
    if (uVar8 < 0x2d0)
    {
        uVar6 = 2;
        uVar5 = (uVar8 & 1) + (u32)(uVar1 >> 1);
    }
    else
    {
        uVar5 = uVar8 & 3;
        uVar7 = 4;
        if ((uVar1 & 3) != 0)
            uVar5 = 1;
        uVar5 = uVar5 + (uVar1 >> 2);
        while (uVar6 = (uint8)uVar7, 0x400 < uVar5)
        {
            uVar7 = (uVar7 & 0x7f) << 1;
            uVar9 = (((u64)((u32)(uVar8) % (u32)(uVar7)) << 32) | ((u32)(uVar8) / (u32)(uVar7)));
            uVar5 = (u32)uVar9;
            if ((int)(uVar9 >> 0x20) != 0)
                uVar5 = uVar5 + 1;
        }
    }
    EVar3 = _DrvVencCtxTransSadScaleMode(uVar6);
    pstCtx->stSeqParam.stSadInfo.eHScaleDownMode = EVar3;
    if (a < 0x2d0)
    {
        uVar6 = 2;
        uVar8 = (a & 1) + (u32)(uVar2 >> 1);
    }
    else
    {
        uVar8 = a & 3;
        uVar7 = 4;
        if ((uVar2 & 3) != 0)
            uVar8 = 1;
        uVar8 = uVar8 + (uVar2 >> 2);
        while (uVar6 = (uint8)uVar7, 0x400 < uVar8)
        {
            uVar7 = (uVar7 & 0x7f) << 1;
            uVar9 = (((u64)((u32)(a) % (u32)(uVar7)) << 32) | ((u32)(a) / (u32)(uVar7)));
            uVar8 = (u32)uVar9;
            if ((int)(uVar9 >> 0x20) != 0)
                uVar8 = uVar8 + 1;
        }
    }
    EVar3 = _DrvVencCtxTransSadScaleMode(uVar6);
    v0 = pstCtx->stSeqParam.stSadInfo.eHScaleDownMode;
    pstCtx->stSeqParam.stSadInfo.eVScaleDownMode = EVar3;
    if ((v0 == E_VENC_SAD_SC_MODE_INVALID) || (EVar3 == E_VENC_SAD_SC_MODE_INVALID))
    {
        VenLogE("sad h scale %d or v scale %d invalid. id=%d\n",v0,EVar3, (u32)pstCtx->stSeqParam.u8CtxId);
        CamOsMemset(pstSadInfo,0,0x1c);
        EVar4 = E_CODEC_RET_FAIL;
    }
    else
    {
        DrvVencCtxCalcSadFactor(uVar5,uVar8,&pstCtx->stSeqParam.stSadInfo.u8RightFactor, &pstCtx->stSeqParam.stSadInfo.u8BottomFactor, &pstCtx->stSeqParam.stSadInfo.u8RightBottomFactor);
        uVar8 = (uVar8 + 7) & 0xfffffff8;
        EVar4 = E_CODEC_RET_SUCCESS;
        pstCtx->stSeqParam.stSadInfo.u32MaxSadBlockCnt = uVar8 * ((uVar5 + 7) & 0xfffffff8) >> 6;
        pstCtx->stSeqParam.stSadInfo.u8SADEnable = 1;
        pstCtx->stSeqParam.stSadInfo.u8FrmCalcSADEn = 0;
        pstCtx->stSeqParam.stSadInfo.u8FrmValidSadResult = 0;
        *pu32SadBufSize = ((uVar5 + 0xf) & 0xfffffff0) * uVar8;
    }
    return EVar4;
}

static E_CODEC_RET _DrvVencCtxSetDeflickerSad(ST_HalSeqParam *pstSeqParam)
{
    u8 bVar1;
    u8 bVar2;
    uint32 u32SclDownWidth;
    uint32 u32SclDownHeight;
    u64 uVar3;
    u64 uVar4;

    bVar1 = DrvVencCtxTransSadScaleRatio(pstSeqParam->stSadInfo.eHScaleDownMode);
    bVar2 = DrvVencCtxTransSadScaleRatio(pstSeqParam->stSadInfo.eVScaleDownMode);
    uVar3 = (((u64)(u32)((int)((u32)pstSeqParam->stResParam.u16EncWidth) % (int)((u32)bVar1)) << 32) | (u32)((int)((u32)pstSeqParam->stResParam.u16EncWidth) / (int)((u32)bVar1)));
    u32SclDownWidth = (uint32)uVar3;
    uVar4 = (((u64)(u32)((int)((u32)pstSeqParam->stResParam.u16EncHeight) % (int)((u32)bVar2)) << 32) | (u32)((int)((u32)pstSeqParam->stResParam.u16EncHeight) / (int)((u32)bVar2)));
    u32SclDownHeight = (uint32)uVar4;
    if ((int)(uVar4 >> 0x20) != 0)
        u32SclDownHeight = u32SclDownHeight + 1;
    if ((int)(uVar3 >> 0x20) != 0)
        u32SclDownWidth = u32SclDownWidth + 1;
    HalVencRcDeflickerInit(pstSeqParam,u32SclDownWidth,u32SclDownHeight);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET _DrvVencCtxSetDefaultSeqParam(ST_HalSeqParam *pstSeqParam, E_VCODEC_TYPE eVencEngType)
{
    u32 uVar1;
    u32 uVar2;

    _DrvVencCtxResetGopParams(&pstSeqParam->stDpbRps.stShortTermGopRefSet);
    pstSeqParam->u8RecRefRingEnable = 1;
    pstSeqParam->u8RefIfcEnable = 1;
    pstSeqParam->u8Colorbar = 0;
    *(u32 *)&pstSeqParam->stPartialUpdate.eBitFlag = 0xffffffff;
    *(u32 *)((int)&pstSeqParam->stPartialUpdate.eBitFlag + 4) = 0xffffffff;
    *(u32 *)&pstSeqParam->stPartialUpdate.eBitFlagKeep = (int)pstSeqParam->stPartialUpdate.eBitFlagKeep | E_HAL_PART_UPDATE_IFC;
    if (eVencEngType == E_VCODEC_TYPE_ENC_AVC)
    {
        pstSeqParam->stResParam.u8BlockSize = 16;
        pstSeqParam->stResParam.u8MinEncBlockSize = 16;
        pstSeqParam->stProfileFeature.eProfile = E_AVC_PROFILE_HP;
        pstSeqParam->s8AvcIntra16Penalty = -2;
        pstSeqParam->u8TmvpEnable = 0;
        pstSeqParam->stProfileFeature.u8EntropyMode = 1;
        pstSeqParam->stProfileFeature.u8Transform8x8Flag = 1;
        pstSeqParam->stScalingListInfo.eScalingListMode = E_HAL_SCALING_LIST_OFF;
        pstSeqParam->u8EarlyTerminateEnable = 0;
        pstSeqParam->stVenDefloatParam.enDefloatMode = E_DEFLOAT_MODE_CLOSE;
    }
    else if (eVencEngType == E_VCODEC_TYPE_ENC_HEVC)
    {
        pstSeqParam->stScalingListInfo.eScalingListMode = E_HAL_SCALING_LIST_OFF;
        pstSeqParam->u8EarlyTerminateEnable = 0;
        pstSeqParam->s8AvcIntra16Penalty = 0;
        pstSeqParam->stResParam.u8BlockSize = ' ';
        pstSeqParam->stResParam.u8MinEncBlockSize = '\b';
        pstSeqParam->stDblkParam.u8LfCrossSliceBoundaryEnable = 1;
        pstSeqParam->u8TmvpEnable = 1;
        pstSeqParam->stVenDefloatParam.enDefloatMode = E_DEFLOAT_MODE_LEVEL_2;
        DrvVencCtxSetSplitPenalty(&pstSeqParam->stPenaltyParam);
    }
    uVar2 = (u32)pstSeqParam->stPartialUpdate.eBitFlagKeep;
    uVar1 = *(u32 *)((int)&pstSeqParam->stPartialUpdate.eBitFlagKeep + 4);
    if ((pstSeqParam->u8TmvpEnable == 0) && (pstSeqParam->stVenDefloatParam.enDefloatMode == E_DEFLOAT_MODE_CLOSE))
    {
        uVar2 = uVar2 & 0xfffffffb;
    }
    else
        uVar2 = uVar2 | E_HAL_PART_UPDATE_TMVP;
    if (pstSeqParam->u8CdefEnable == 0)
    {
        uVar2 = uVar2 & 0xfffffdff;
    }
    else
        uVar2 = uVar2 | E_HAL_PART_UPDATE_CDEF;
    if (pstSeqParam->u8EarlyTerminateEnable == 0)
    {
        uVar2 = uVar2 & 0xffffefff;
    }
    else
        uVar2 = uVar2 | E_HAL_PART_UPDATE_EARLY_TERMINATE;
    *(u32 *)&pstSeqParam->stPartialUpdate.eBitFlagKeep = uVar2;
    *(u32 *)((int)&pstSeqParam->stPartialUpdate.eBitFlagKeep + 4) = uVar1;
    HalVencRcSetHalAlgDefaultParameter(pstSeqParam,eVencEngType);
    pstSeqParam->u8TransformSkip = 1;
    pstSeqParam->u8PreLoadEnable = 1;
    pstSeqParam->u8SaoEnFlag = 1;
    pstSeqParam->u8DynamSearchEnable = 1;
    pstSeqParam->u8SearchRangeW = 0x80;
    pstSeqParam->u8IntraStrongSmooth = 1;
    pstSeqParam->u8SearchRangeH = '0';
    pstSeqParam->stMulitSlice.u8SliceNum = 1;
    pstSeqParam->u8RealTimeFps = 3;
    pstSeqParam->stMulitSlice.u8EncSliceNum = 1;
    return E_CODEC_RET_SUCCESS;
}

void DrvVencDumpBuffer(ST_DrvVencCtx *pstCtx, const uint8 *pu8Path)
{
    CamFsFd pvVar1;
    u32 uVar2;
    uint32 u32Filelen;
    u32 uVar3;
    int iVar4;
    uint32 *puVar5;
    u32 uVar6;
    int iVar7;
    EncMMACB *pstVcodecMmaCb;
    u32 *puVar8;
    void *pvVar9;
    int v2;
    int iVar10;
    int iVar11;
    u32 uVar12;
    u32 uVar13;
    CamFsFd pu8Fd;
    char u8FileName[192];
    char tempbuf[256];

    pvVar9 = pstCtx->pDrvVencDev;
    pstVcodecMmaCb = (EncMMACB *)((int)pvVar9 + 0x674);
    if (pu8Path != NULL)
    {
        puVar8 = *(u32 **)pstCtx->pVencOps;
        iVar7 = *(int *)((int)pstCtx->pVencOps + 4);
        iVar11 = puVar8[0x638];
        uVar12 = puVar8[0x63c];
        if (pstCtx->eVencEngType == E_VCODEC_TYPE_ENC_HEVC)
        {
            CamOsSnprintf(u8FileName,0x80,"%s/%s",(char *)pu8Path,"pme_pmv_map.bin");
            if ((void *)*puVar8 == NULL)
            {
                CamOsMemFlush((void *)puVar8[0x6a2],puVar8[0x6a0]);
            }
            else
                (*(int32 (*)(void *, uint32))*puVar8)((void *)puVar8[0x6a2],puVar8[0x6a0]);
            u32Filelen = puVar8[0x6a0];
            HalVcodecDumpBuffer(u8FileName,u32Filelen,*(uint64 *)(puVar8 + 0x6a4),(void *)puVar8[0x6a2], u32Filelen,pstVcodecMmaCb);
        }
        CamOsSnprintf(u8FileName,0x80,"%s/%s",(char *)pu8Path,"ven_ctrl.bin");
        HalVcodecDumpBuffer(u8FileName,*(uint32 *)((int)pvVar9 + 0x6e8),*(uint64 *)((int)pvVar9 + 0x6f8) ,*(void **)((int)pvVar9 + 0x6f0),*(uint32 *)((int)pvVar9 + 0x6e8), pstVcodecMmaCb);
        CamOsSnprintf(u8FileName,0x80,"%s/%s",(char *)pu8Path,"reg_init_0.bin");
        puVar8[0x600] = 0xd28;
        HalVcodecDumpBuffer(u8FileName,0xd28,*(uint64 *)(puVar8 + 0x604),(void *)puVar8[0x602],0xd28, pstVcodecMmaCb);
        CamOsSnprintf(u8FileName,0x80,"%s/%s",(char *)pu8Path,"cury_buf_0.bin");
        HalVcodecDumpBuffer(u8FileName,*(uint32 *)(iVar7 + 0x1c0),*(uint64 *)(iVar7 + 0x1d0), *(void **)(iVar7 + 0x1c8),*(uint32 *)(iVar7 + 0x1c0),pstVcodecMmaCb);
        CamOsSnprintf(u8FileName,0x80,"%s/%s",(char *)pu8Path,"curc_buf_0.bin");
        HalVcodecDumpBuffer(u8FileName,*(uint32 *)(iVar7 + 0x1d8),*(uint64 *)(iVar7 + 0x1e8), *(void **)(iVar7 + 0x1e0),*(uint32 *)(iVar7 + 0x1d8),pstVcodecMmaCb);
        if (*(int *)(iVar7 + 0x204) != 0 || *(int *)(iVar7 + 0x200) != 0)
        {
            CamOsSnprintf(u8FileName,0x80,"%s/%s",(char *)pu8Path,"InputCompressHeaderY.bin");
            HalVcodecDumpBuffer(u8FileName,*(uint32 *)(iVar7 + 0x1f0),*(uint64 *)(iVar7 + 0x200), *(void **)(iVar7 + 0x1f8),*(uint32 *)(iVar7 + 0x1f0),pstVcodecMmaCb);
            CamOsSnprintf(u8FileName,0x80,"%s/%s",(char *)pu8Path,"InputCompressHeaderUV.bin");
            HalVcodecDumpBuffer(u8FileName,*(uint32 *)(iVar7 + 0x208),*(uint64 *)(iVar7 + 0x218), *(void **)(iVar7 + 0x210),*(uint32 *)(iVar7 + 0x208),pstVcodecMmaCb);
        }
        iVar4 = *(int *)(iVar7 + 0x2c8);
        if (iVar4 != 0)
        {
            if (*(int *)(iVar4 + 0x6c) != 0 || *(int *)(iVar4 + 0x68) != 0)
            {
                CamOsSnprintf(u8FileName,0x80,"%s/%s",(char *)pu8Path,"fbdec_header_addr0.bin");
                iVar4 = *(int *)(iVar7 + 0x2c8);
                HalVcodecDumpBuffer(u8FileName,*(uint32 *)(iVar4 + 0x58),*(uint64 *)(iVar4 + 0x68), *(void **)(iVar4 + 0x60),*(uint32 *)(iVar4 + 0x58),pstVcodecMmaCb);
                CamOsSnprintf(u8FileName,0x80,"%s/%s",(char *)pu8Path,"fbdec_header_addr1.bin");
                iVar4 = *(int *)(iVar7 + 0x2c8);
                HalVcodecDumpBuffer(u8FileName,*(uint32 *)(iVar4 + 0x70),*(uint64 *)(iVar4 + 0x80), *(void **)(iVar4 + 0x78),*(uint32 *)(iVar4 + 0x70),pstVcodecMmaCb);
            }
            CamOsSnprintf(u8FileName,0x80,"%s/%s",(char *)pu8Path,"ref_y.bin");
            iVar4 = *(int *)(iVar7 + 0x2c8);
            HalVcodecDumpBuffer(u8FileName,*(uint32 *)(iVar4 + 8),*(uint64 *)(iVar4 + 0x18), *(void **)(iVar4 + 0x10),*(uint32 *)(iVar4 + 8),pstVcodecMmaCb);
            CamOsSnprintf(u8FileName,0x80,"%s/%s",(char *)pu8Path,"ref_c.bin");
            iVar4 = *(int *)(iVar7 + 0x2c8);
            HalVcodecDumpBuffer(u8FileName,*(uint32 *)(iVar4 + 0x20),*(uint64 *)(iVar4 + 0x30), *(void **)(iVar4 + 0x28),*(uint32 *)(iVar4 + 0x20),pstVcodecMmaCb);
        }
        if (((*(s8 *)((int)puVar8 + 0xdf2) != 0) || (puVar8[0x6a9] != 0)) && (*(int *)(iVar7 + 0x2d0) != 0))
        {
            CamOsSnprintf(u8FileName,0x80,"%s/%s",(char *)pu8Path,"tmv_buf_0.bin");
            puVar5 = *(uint32 **)(iVar7 + 0x2d0);
            HalVcodecDumpBuffer(u8FileName,*puVar5,*(uint64 *)(puVar5 + 4),(void *)puVar5[2],*puVar5, pstVcodecMmaCb);
        }
        CamOsSnprintf(u8FileName,0x80,"%s/%s",(char *)pu8Path,"header_init_0.bin");
        HalVcodecDumpBuffer(u8FileName,puVar8[0x5c2],*(uint64 *)(puVar8 + 0x5c6),(void *)puVar8[0x5c4], puVar8[0x5c2],pstVcodecMmaCb);
        CamOsSnprintf(u8FileName,0x80,"%s/%s",(char *)pu8Path,"LambdaLutBuf.bin");
        HalVcodecDumpBuffer(u8FileName,*(uint32 *)(iVar7 + 0x170),*(uint64 *)(iVar7 + 0x180), *(void **)(iVar7 + 0x178),*(uint32 *)(iVar7 + 0x170),pstVcodecMmaCb);
        CamOsSnprintf(u8FileName,0x80,"%s/%s",(char *)pu8Path,"rsv_frame_buf.bin");
        HalVcodecDumpBuffer(u8FileName,puVar8[0x5c8],*(uint64 *)(puVar8 + 0x5cc),(void *)puVar8[0x5ca], puVar8[0x5c8],pstVcodecMmaCb);
        CamOsSnprintf(u8FileName,0x80,"%s/%s",(char *)pu8Path,"scaling_list_0.bin");
        HalVcodecDumpBuffer(u8FileName,puVar8[0x606],*(uint64 *)(puVar8 + 0x60a),(void *)puVar8[0x608], puVar8[0x606],pstVcodecMmaCb);
        CamOsSnprintf(u8FileName,0x80,"%s/%s",(char *)pu8Path,"rsv_itcm_buf.bin");
        HalVcodecDumpBuffer(u8FileName,*(uint32 *)((int)pvVar9 + 0x700),*(uint64 *)((int)pvVar9 + 0x710) ,*(void **)((int)pvVar9 + 0x708),*(uint32 *)((int)pvVar9 + 0x700), pstVcodecMmaCb);
        CamOsSnprintf(u8FileName,0x80,"%s/%s",(char *)pu8Path,"rsv_dtcm_buf.bin");
        HalVcodecDumpBuffer(u8FileName,*(uint32 *)((int)pvVar9 + 0x718),*(uint64 *)((int)pvVar9 + 0x728) ,*(void **)((int)pvVar9 + 0x720),*(uint32 *)((int)pvVar9 + 0x718), pstVcodecMmaCb);
        if (*(s8 *)(iVar7 + 400) != 0)
        {
            CamOsSnprintf(u8FileName,0x80,"%s/%s",(char *)pu8Path,"qpmap_buf.bin");
            puVar5 = *(uint32 **)(iVar7 + 0x198);
            HalVcodecDumpBuffer(u8FileName,*puVar5,*(uint64 *)(puVar5 + 4),(void *)puVar5[2],*puVar5, pstVcodecMmaCb);
        }
        if (*(s8 *)(iVar7 + 0x19c) != 0)
        {
            CamOsSnprintf(u8FileName,0x80,"%s/%s",(char *)pu8Path,"lambdamap_buf.bin");
            puVar5 = *(uint32 **)(iVar7 + 0x1a0);
            HalVcodecDumpBuffer(u8FileName,*puVar5,*(uint64 *)(puVar5 + 4),(void *)puVar5[2],*puVar5, pstVcodecMmaCb);
        }
        if (*(int *)(iVar7 + 0x2ec) != 0)
        {
            CamOsSnprintf(u8FileName,0x80,"%s/%s",(char *)pu8Path,"entropy_cdf_read.bin");
            puVar5 = *(uint32 **)(iVar7 + 0x2ec);
            HalVcodecDumpBuffer(u8FileName,*puVar5,*(uint64 *)(puVar5 + 4),(void *)puVar5[2],*puVar5, pstVcodecMmaCb);
        }
        if (*(int *)(iVar7 + 0x2e8) != 0)
        {
            CamOsSnprintf(u8FileName,0x80,"%s/%s",(char *)pu8Path,"rdo_cdf_read.bin");
            puVar5 = *(uint32 **)(iVar7 + 0x2e8);
            HalVcodecDumpBuffer(u8FileName,*puVar5,*(uint64 *)(puVar5 + 4),(void *)puVar5[2],*puVar5, pstVcodecMmaCb);
        }
        iVar4 = iVar7;
        v2 = 0;
        do
        {
            iVar10 = v2 + 1;
            CamOsSnprintf(u8FileName,0x80,"%s/%s_%d.bin",(char *)pu8Path,"reenc_params",v2);
            HalVcodecDumpBuffer(u8FileName,*(uint32 *)(iVar4 + 0x110),*(uint64 *)(iVar4 + 0x120), *(void **)(iVar4 + 0x118),*(uint32 *)(iVar4 + 0x110),pstVcodecMmaCb);
            iVar4 = iVar4 + 0x18;
            v2 = iVar10;
        } while (iVar10 != 4);
        if (*(int *)(iVar7 + 0x2d8) != 0)
        {
            CamOsSnprintf(u8FileName,0x80,"%s/%s",(char *)pu8Path,"sse.bin");
            puVar5 = *(uint32 **)(iVar7 + 0x2d8);
            HalVcodecDumpBuffer(u8FileName,*puVar5,*(uint64 *)(puVar5 + 4),(void *)puVar5[2],*puVar5, pstVcodecMmaCb);
        }
        if (uVar12 != 0)
        {
            pu8Fd = (CamFsFd)0x0;
            tempbuf[0] = 0;
            tempbuf[1] = 0;
            tempbuf[2] = 0;
            tempbuf[3] = 0;
            memset(tempbuf + 4,0,0xfc);
            CamOsSnprintf(u8FileName,0x80,"%s/%s",(char *)pu8Path,"cmdq_buf.cmm");
            uVar2 = CamFsOpen(&pu8Fd,u8FileName,0x20c020c,0x1a4);
            if (uVar2 == 0)
            {
                uVar2 = 0;
                while ( 1 )
                {
                    uVar13 = uVar2 & 0xff;
                    uVar2 = uVar2 + 1;
                    if (uVar12 <= uVar13)
                        break;
                    uVar6 = *(u32 *)(iVar11 + uVar13 * 8);
                    iVar7 = iVar11 + uVar13 * 8;
                    CamOsMemset(tempbuf,0,0x100);
                    uVar3 = *(u32 *)(iVar7 + 4);
                    uVar13 = *(u32 *)(iVar11 + uVar13 * 8);
                    CamOsSnprintf(tempbuf,0x100,";write %x offset: %x value:0x%x mask:0x%x\n", (uVar13 & 0xffffff) >> 8,(uVar13 & 0xff) >> 1,uVar3 & 0xffff,uVar3 >> 0x10);
                    pvVar1 = pu8Fd;
                    uVar13 = CamOsStrlen(tempbuf);
                    CamFsWrite(pvVar1,tempbuf,uVar13);
                    CamOsMemset(tempbuf,0,0x100);
                    uVar13 = *(u32 *)(iVar7 + 4);
                    CamOsSnprintf(tempbuf,0x100,"Data.Set 0x%x %%Long 0x%x\n", ((uVar6 & 0xffffff) + 0xf800000) * 2,uVar13 & uVar13 >> 0x10);
                    pvVar1 = pu8Fd;
                    uVar13 = CamOsStrlen(tempbuf);
                    CamFsWrite(pvVar1,tempbuf,uVar13);
                }
                CamFsClose(pu8Fd);
            }
            else
                VenLogE("open %s error \n",u8FileName);
        }
    }
}

uint8 DrvVencCtxTransSadScaleRatio(E_VENC_SAD_SCALEDOWN eSclDownMode)
{
    static const u8 CSWTCH_53[] = {1, 2, 4, 8};
    uint8 uVar1;

    if (eSclDownMode < 4)
    {
        uVar1 = CSWTCH_53[eSclDownMode];
    }
    else
    {
        VenLogE("set sad scld para %d invalid.\n",eSclDownMode);
        uVar1 = 0xff;
    }
    return uVar1;
}

E_CODEC_RET DrvVencCtxSetHwAdvanceConfig(ST_DrvVencCtx *pstCtx, uint8 u8RestFlag)
{
    E_CODEC_RET EVar1;
    uint32 uVar2;
    E_VENC_CMDQ EVar3;
    ST_DrvVencDev *pstDev;
    ST_VencBuf *pBuf;
    uint32 u32SadBufSize;
    char u8BufName[32];

    u32SadBufSize = (uint32)u8RestFlag;
    pstDev = pstCtx->pDrvVencDev;
    if (u32SadBufSize == 0)
    {
        *(u32 *)&u8BufName = u32SadBufSize;
        memset(u8BufName + 4,0,0x1c);
        EVar1 = DrvVencCtxOpenSad(pstCtx,&u32SadBufSize);
        if (EVar1 != E_CODEC_RET_SUCCESS)
        {
            VenLogE("ctx %d open sad fail\n",(u32)pstCtx->stSeqParam.u8CtxId);
            return EVar1;
        }
        _DrvVencCtxSetDeflickerSad(&pstCtx->stSeqParam);
        uVar2 = (((u32SadBufSize + 0x3f) & 0xffffffc0) + 0xfff) & 0xfffff000;
        if (uVar2 < 0x2000)
            uVar2 = 0x2000;
        pstCtx->stSeqParam.stSadPicBaseBuf.u32Size = uVar2;
        CamOsSnprintf(u8BufName,0x20,"%s_%d_%d","ven_id4",(u32)pstCtx->stSeqParam.u8CtxId, (u32)pstCtx->u8VenDevId);
        EVar1 = DrvVenc50AllocateBuf(pstCtx->pDrvVencDev,(u32)pstCtx->u8CtxId, &pstCtx->stSeqParam.stSadPicBaseBuf,NULL,u8BufName,0);
        if (EVar1 != E_CODEC_RET_SUCCESS)
        {
            VenLogE("alloc %s memory failed\n",u8BufName);
            CamOsMemset(&pstCtx->stSeqParam.stSadInfo,0,0x1c);
            return E_CODEC_RET_SUCCESS;
        }
        EVar3 = pstDev->enNeedCmdq | E_VENC_CMDQ_SAD;
    }
    else
    {
        pBuf = &pstCtx->stSeqParam.stSadPicBaseBuf;
        if (pstCtx->stSeqParam.stSadPicBaseBuf.u32Size != 0)
            DrvVenc50FreeBuf(pstDev,(u32)pstCtx->u8CtxId,pBuf,NULL);
        pstCtx->stSeqParam.stSadInfo.u8Sad8x8DumpEnable = 0;
        CamOsMemset(pBuf,0,0x18);
        pstCtx->stSeqParam.stSadInfo.u8SADEnable = 0;
        pstCtx->stSeqParam.stSadInfo.u8FrmCalcSADEn = 0;
        pstCtx->stSeqParam.stSadInfo.u8FrmValidSadResult = 0;
        EVar3 = pstDev->enNeedCmdq & ~E_VENC_CMDQ_SAD;
    }
    pstDev->enNeedCmdq = EVar3;
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DrvVencCtxInitRegMapBufAddr(ST_DrvVencCtx *pstCtx)
{
    int (*p_Var1)(void *, unsigned int);
    void *p0;

    p0 = pstCtx->stSeqParam.stRegMapBuf.pVirtAddr;
    CamOsMemcpy(p0,pstCtx->pstDefaultRegBuf,0x1000);
    p_Var1 = pstCtx->stSeqParam.funcFlushCacheCb;
    if (p_Var1 == NULL)
    {
        CamOsMemFlush(p0,0xd28);
    }
    else
        (*p_Var1)(p0,0xd28);
    return E_CODEC_RET_SUCCESS;
}

E_CODEC_RET DrvVencCtxEncFire(ST_DrvVencCtx *pstCtx)
{
    char *pcVar1;
    E_CODEC_RET EVar2;
    u32 uVar3;

    if (pstCtx == NULL)
    {
        uVar3 = 0x6e4;
        pcVar1 = "[%s_%d]fire, pstCtx = 0\n";
    LAB_6001bb68:
        VenLogE(pcVar1,"DrvVencCtxEncFire",uVar3);
        return E_CODEC_RET_FAIL;
    }
    pstCtx->stFrameParam.stCurFrameDoneInfo.eFrameDoneStatus = E_FRAME_DONE_SUCCESS;
    pstCtx->stFrameParam.stCurFrameDoneInfo.u32TotalAddBufferSize = 0;
    if ((pstCtx->stFrameParam.u8OutputYuv != 0) && (EVar2 = _DrvVencCtxSetScdnConfig(pstCtx,&pstCtx->stSeqParam,&pstCtx->stFrameParam), EVar2 != E_CODEC_RET_SUCCESS))
    {
        uVar3 = 0x6f5;
        pcVar1 = "[%s_%d]set scdn config failed\n";
        goto LAB_6001bb68;
    }
    if (pstCtx->stFrameParam.u8ForceIFlag != 0)
        DrvVencCtxForceIFrame(pstCtx);
    if (pstCtx->stFrameParam.u8OutputEs != 0)
    {
        if (pstCtx->stSeqParam.stIntraRefresh.u8IntraRefreshSeqEn != 0)
            DrvVencCtxIntraRefresh(pstCtx);
        EVar2 = (*pstCtx->funcHalVencRcFire) (&pstCtx->stSeqParam,&pstCtx->stFrameParam,pstCtx->pstRcSeqParam);
        if (EVar2 == E_CODEC_RET_FAIL)
        {
            uVar3 = 0x70b;
            pcVar1 = "[%s_%d]funcHalVencRcFire fail\n";
            goto LAB_6001bbd6;
        }
        EVar2 = (*pstCtx->funcHalVencOpsEncBuf)(pstCtx->pVencOps);
        if (EVar2 == E_CODEC_RET_FAIL)
        {
            uVar3 = 0x711;
            pcVar1 = "[%s_%d]funcHalVencOpsEncBuf fail\n";
            goto LAB_6001bbd6;
        }
    }
    EVar2 = (*pstCtx->funcHalVencOpsEncCfg)(pstCtx->pVencOps);
    if (EVar2 != E_CODEC_RET_FAIL)
        return E_CODEC_RET_SUCCESS;
    uVar3 = 0x719;
    pcVar1 = "[%s_%d]funcHalVencOpsEncCfg fail\n";
LAB_6001bbd6:
    VenLogE(pcVar1,"DrvVencCtxEncFire",uVar3);
    return E_CODEC_RET_FAIL;
}

#define DRV_VENC_DUMP(name, buf)                                                                                        \
    do                                                                                                                  \
    {                                                                                                                   \
        CamOsSnprintf(u8FileName, DRV_VENC_PATH_LEN, "%s/%s", pu8Path, (name));                                         \
        pstVencBuf = (buf);                                                                                             \
        HalVcodecDumpBuffer(u8FileName, pstVencBuf->u32Size, pstVencBuf->u64PhyAddr, pstVencBuf->pVirtAddr, pstVencBuf->u32Size, pMMACB); \
    } while (0)

E_CODEC_RET DrvVencCtxEncRiscCfg(ST_DrvVencCtx *pstCtx)
{
    ST_HalSeqParam   *pstSeqParam;
    ST_HalFrameParam *pstFrameParam;

    if (pstCtx == NULL)
    {
        VenLogE("[%s_%d]risc cfg,pstCtx = 0\n", __FUNCTION__, 0x72b);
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
    uint8 uVar1;
    uint16 uVar2;
    E_HAL_PART_UPDATE_BITMAP EVar3;
    u16 uVar4;
    char *pu8Fmt;
    void *p0;
    E_CODEC_RET EVar5;
    u32 uVar6;
    u32 uVar7;
    int (*p_Var8)(void *, unsigned int);
    uint32 uVar9;
    u64 uVar10;

    if (pstCtx == NULL)
    {
        uVar7 = 0x740;
        pu8Fmt = "[%s_%d]done ctx, pstCtx =0\n";
    }
    else
    {
        pstCtx->stFrameParam.u8EncodeTileCnt = 0;
        p_Var8 = pstCtx->stSeqParam.funcFlushCacheCb;
        p0 = pstCtx->stSeqParam.stDumpRegMapBuf.pVirtAddr;
        uVar6 = pstCtx->stSeqParam.stDumpRegMapBuf.u32Size;
        if (p_Var8 == NULL)
        {
            CamOsMemFlush(p0,uVar6);
        }
        else
            (*p_Var8)(p0,uVar6);
        HalVencOpsEncDone(&pstCtx->stSeqParam,&pstCtx->stFrameParam,pstFrmDoneInfo);
        if (pstFrmDoneInfo->eFrameDoneStatus != E_FRAME_DONE_SUCCESS)
        {
            pstFrmDoneInfo->s32BitStreamSize = 0;
            pstCtx->stFrameParam.u16LastPoc = 0;
            pstCtx->stSeqParam.stSadInfo.u8FrmCalcSADEn = 0;
            pstCtx->stSeqParam.stSadInfo.u8FrmValidSadResult = 0;
            return E_CODEC_RET_SUCCESS;
        }
        if (pstCtx->stFrameParam.u8OutputEs == 0)
        {
            pstFrmDoneInfo->s32BitStreamSize = 0;
            pstFrmDoneInfo->u64BsStartAddr = 0;
            pstCtx->stFrameParam.u32FrameCnt = pstCtx->stFrameParam.u32FrameCnt + 1;
            return E_CODEC_RET_SUCCESS;
        }
        EVar5 = (*pstCtx->funcHalVencOpsEncDone)(pstCtx->pVencOps,pstFrmDoneInfo);
        if (EVar5 == E_CODEC_RET_FAIL)
        {
            uVar7 = 0x76b;
            pu8Fmt = "[%s_%d]funcHalVencOpsEncDone fail\n";
        }
        else
        {
            EVar5 = (*pstCtx->funcHalVencRcDone) (&pstCtx->stSeqParam,&pstCtx->stFrameParam,pstCtx->pstRcSeqParam, pstCtx->eVencEngType);
            if (EVar5 != E_CODEC_RET_FAIL)
            {
                pstCtx->stFrameParam.u32FrameCnt = pstCtx->stFrameParam.u32FrameCnt + 1;
                uVar1 = pstCtx->stFrameParam.stCurFrameRpsInfo.u8NalRefIdc;
                uVar4 = pstCtx->stFrameParam.u16Poc + 1;
                pstCtx->stFrameParam.u8SFrame = 0;
                pstCtx->stFrameParam.u8NextFrameQpOffset = 0;
                pstCtx->stFrameParam.u16Poc = uVar4;
                if (uVar1 != 0)
                    pstCtx->stFrameParam.u16FrameNum = pstCtx->stFrameParam.u16FrameNum + 1;
                uVar6 = pstCtx->stSeqParam.stRcParam.u32IntraPeriod;
                if (pstCtx->stSeqParam.stIntraRefresh.u8IntraRefreshSeqEn != 1)
                {
                    if (uVar4 < uVar6)
                        return E_CODEC_RET_SUCCESS;
                    pstCtx->stFrameParam.u16Poc = 0;
                    pstCtx->stFrameParam.u16FrameNum = 0;
                    pstCtx->stSeqParam.u16SFramePoc = 0;
                    return E_CODEC_RET_SUCCESS;
                }
                uVar10 = (((u64)((u32)((u32)uVar4) % (u32)(uVar6)) << 32) | ((u32)((u32)uVar4) / (u32)(uVar6)));
                if ((int)(uVar10 >> 0x20) == 0)
                {
                    pstCtx->stSeqParam.stIntraRefresh.u8IntraRefreshFrameEn = 1;
                    uVar2 = (uint16)(uVar10 >> 0x20);
                    pstCtx->stSeqParam.stIntraRefresh.u8IntraRefreshYPosMin = (s8)uVar2;
                    pstCtx->stSeqParam.stIntraRefresh.u8IntraRefreshYPosMax = (s8)(uVar2 >> 8);
                    pstCtx->stSeqParam.stMulitSlice.eSliceMode = E_HAL_MULTI_SLICE;
                    uVar1 = pstCtx->stSeqParam.stIntraRefresh.u8IntraRefreshFrameSliceNum;
                    pstCtx->stSeqParam.stMulitSlice.u8SliceNum = uVar1;
                    pstCtx->stSeqParam.stMulitSlice.u8EncSliceNum = uVar1;
                    uVar9 = pstCtx->stSeqParam.stIntraRefresh.u8IntraRefreshLineNum;
                    pstCtx->stSeqParam.u16SFramePoc = uVar2;
                    pstCtx->stSeqParam.stMulitSlice.u16SliceRowCount = (uint16)uVar9;
                    *(u32 *)&pstCtx->stSeqParam.stPartialUpdate.eBitFlag = (int)pstCtx->stSeqParam.stPartialUpdate.eBitFlag | E_HAL_PART_UPDATE_SLICE_TILE;
                }
                if (pstCtx->stSeqParam.stIntraRefresh.u8IntraRefreshYPosMax != pstCtx->stSeqParam.stIntraRefresh.u8IntraRefreshPictureYPosEnd)
                    return E_CODEC_RET_SUCCESS;
                pstCtx->stSeqParam.stIntraRefresh.u8IntraRefreshFrameEn = 0;
                pstCtx->stSeqParam.stIntraRefresh.u8IntraRefreshYPosMin = 0;
                pstCtx->stSeqParam.stIntraRefresh.u8IntraRefreshYPosMax = 0;
                pstCtx->stSeqParam.stMulitSlice.eSliceMode = E_HAL_ONE_SLICE;
                pstCtx->stSeqParam.stMulitSlice.u16SliceRowCount = 0;
                EVar3 = pstCtx->stSeqParam.stPartialUpdate.eBitFlag;
                pstCtx->stSeqParam.stMulitSlice.u8SliceNum = 1;
                pstCtx->stSeqParam.stMulitSlice.u8EncSliceNum = 1;
                *(u32 *)&pstCtx->stSeqParam.stPartialUpdate.eBitFlag = (int)EVar3 | (E_HAL_PART_UPDATE_CUSTOMER_MAP|E_HAL_PART_UPDATE_SLICE_TILE);
                return E_CODEC_RET_SUCCESS;
            }
            uVar7 = 0x772;
            pu8Fmt = "[%s_%d]funcHalVencRcDone fail\n";
        }
    }
    VenLogE(pu8Fmt,"DrvVencCtxEncDone",uVar7);
    return E_CODEC_RET_FAIL;
}

E_CODEC_RET DrvVencCtxCheckStatus(ST_DrvVencCtx *pstCtx, codec_status_e *peCodecStatus)
{
    if (pstCtx == NULL)
    {
        VenLogE("[%s_%d]check ctx status, pstCtx = 0\n", __FUNCTION__, 0x7bd);
        return E_CODEC_RET_FAIL;
    }
    HalVencOpsCheckStatus(&pstCtx->stSeqParam, peCodecStatus);
    return E_CODEC_RET_FAIL;
}

E_CODEC_RET DrvVencCtxRelease(ST_DrvVencCtx *pstCtx)
{
    E_CODEC_RET EVar1;
    ST_VencMiuProtectAttr *pSVar2;
    ST_VencBuf *pBuf;

    if (pstCtx == NULL)
    {
        VenLogE("[%s_%d]release,pstCtx = 0\n","DrvVencCtxRelease",1999);
        EVar1 = E_CODEC_RET_FAIL;
    }
    else
    {
        _DrvVencFreeInstBuf(pstCtx);
        (*pstCtx->funcHalVencOpsRelease)(pstCtx->pVencOps);
        pstCtx->pVencOps = NULL;
        pSVar2 = DrvVenc50MmaGetST_VencMiuProtectAttr();
        pBuf = &pstCtx->stSeqParam.stHwMapBuf;
        if ((pSVar2->u32VencMaxMiuProtectChn <= (u32)pstCtx->stSeqParam.u8CtxId) && (pstCtx->stSeqParam.stHwMapBuf.u32Size != 0))
            DrvVenc50FreeBuf(pstCtx->pDrvVencDev,(u32)pstCtx->u8CtxId,pBuf,NULL);
        CamOsMemset(pBuf,0,0x18);
        CamOsMemset(&pstCtx->stSeqParam.stRegMapBuf,0,0x18);
        CamOsMemset(&pstCtx->stSeqParam.stDumpRegMapBuf,0,0x18);
        CamOsMemset(&pstCtx->stSeqParam.stFrameDumpMapBuf,0,0x18);
        if (pstCtx->pstRcSeqParam == NULL)
        {
            CamOsPrintf("[%s:%u] MemFree ERR\n","DrvVencCtxRelease",0x7e4);
        }
        else
        {
            CamOsMemRelease(pstCtx->pstRcSeqParam);
            pstCtx->pstRcSeqParam = NULL;
            g_s32VenMemAllcReleaseCnt = g_s32VenMemAllcReleaseCnt + -1;
        }
        CamOsMemRelease(pstCtx);
        EVar1 = E_CODEC_RET_SUCCESS;
        g_s32VenMemAllcReleaseCnt = g_s32VenMemAllcReleaseCnt + -1;
    }
    return EVar1;
}

E_CODEC_RET DrvVencCtxStreamOn(ST_DrvVencCtx *pstCtx)
{
    char *pu8Fmt;
    E_HAL_GOP_LAYER EVar1;
    u32 uVar2;
    u16 uVar3;
    E_CODEC_RET EVar4;

    if (pstCtx == NULL)
    {
        EVar4 = E_CODEC_RET_FAIL;
        VenLogE("[%s_%d]stream on ctx, pstCtx = 0\n","DrvVencCtxStreamOn",0x7f6);
    }
    else
    {
        EVar1 = pstCtx->stSeqParam.eRefLayerMode;
        if ((pstCtx->stSeqParam.u8LongTermFlag == 0) && (EVar1 != E_HAL_GOP_LAYER_THREE))
        {
            uVar3 = 0x202;
        }
        else
            uVar3 = 0x303;
        pstCtx->stSeqParam.stDpbBufPool.s8VirBufNum = (s8)uVar3;
        pstCtx->stSeqParam.stDpbBufPool.s8PhyBufNum = (s8)((u16)uVar3 >> 8);
        if (pstCtx->stSeqParam.u8RecRefRingEnable != 0)
            pstCtx->stSeqParam.stDpbBufPool.s8PhyBufNum = pstCtx->stSeqParam.stDpbBufPool.s8PhyBufNum + -1;
        if (EVar1 == E_HAL_GOP_LAYER_TWO)
        {
            pstCtx->stSeqParam.stDeflickerSeqParam.u8SeqDeflickerEnable = 0;
            *(u32 *)&pstCtx->stSeqParam.stPartialUpdate.eBitFlagKeep = (int)pstCtx->stSeqParam.stPartialUpdate.eBitFlagKeep & 0xffffdfff;
        }
        *(u32 *)&pstCtx->stSeqParam.stPartialUpdate.eBitFlag = 0xffffffff;
        *(u32 *)((int)&pstCtx->stSeqParam.stPartialUpdate.eBitFlag + 4) = 0xffffffff;
        EVar4 = _DrvVencAllocInstBuf(pstCtx);
        if (EVar4 == E_CODEC_RET_SUCCESS)
        {
            EVar4 = DrvVencCtxSetHwAdvanceConfig(pstCtx,0);
            if (EVar4 != E_CODEC_RET_SUCCESS)
                VenLogW("%s %d ctx %d set hw advance feature fail\n","drv_venc_ctx.c",0x821, (u32)pstCtx->stSeqParam.u8CtxId);
            EVar4 = (*pstCtx->funcHalVencOpsStreamOn)(pstCtx->pVencOps);
            if (EVar4 == E_CODEC_RET_FAIL)
            {
                uVar2 = 0x827;
                pu8Fmt = "[%s_%d]funcHalVencOpsStreamOn fail\n";
            }
            else
            {
                EVar4 = (*pstCtx->funcHalVencRcSeqInit) (&pstCtx->stSeqParam,&pstCtx->stFrameParam,pstCtx->pstRcSeqParam, pstCtx->stFrameParam.u8DumpCfg,pstCtx->stSeqParam.u8SeqDumpPath);
                if (EVar4 != E_CODEC_RET_FAIL)
                {
                    pstCtx->stFrameParam.u8DumpCfg = 0;
                    pstCtx->stFrameParam.u32FrameCnt = 0;
                    pstCtx->stFrameParam.stCurFrameDoneInfo.u16BspCrc = 0xfff;
                    pstCtx->stFrameParam.stCurFrameRcInfo.u32ExGrad = 0;
                    pstCtx->stFrameParam.stCurFrameRcInfo.u8RcDefloatSensitivity = pstCtx->stSeqParam.u8DefloatSensitivity;
                    pstCtx->stFrameParam.stCurFrameRcInfo.u32GradScalingList = 0xaa;
                    pstCtx->stFrameParam.stCurFrameRcInfo.u8NextHvsLevel = pstCtx->stSeqParam.stProcAdvanceRcParam.s8HvsLevel;
                    pstCtx->stFrameParam.stHalHwDeflickerParam.u8PreIFrameDeflickerEn = 0;
                    pstCtx->stFrameParam.stHalHwDeflickerParam.u8IFrameStableNum = 0;
                    pstCtx->stFrameParam.stHalHwDeflickerParam.s8LastRecPhyIdx = -1;
                    pstCtx->stFrameParam.stHalHwDeflickerParam.s8LastRecVirIdx = -1;
                    pstCtx->stSeqParam.u8RcChanged = 0;
                    pstCtx->stSeqParam.u16SFramePoc = 0;
                    pstCtx->stFrameParam.u16FrameNum = 0;
                    pstCtx->stFrameParam.u16Poc = 0;
                    pstCtx->stFrameParam.u16LastPoc = 0;
                    pstCtx->stFrameParam.u8EncHeaderFlag = 1;
                    pstCtx->eInstStatus = E_DRV_INST_STATUS_STREAN_ON;
                    return E_CODEC_RET_SUCCESS;
                }
                uVar2 = 0x82e;
                pu8Fmt = "[%s_%d]rc seq init fail\n";
            }
            EVar4 = E_CODEC_RET_FAIL;
            VenLogE(pu8Fmt,"DrvVencCtxStreamOn",uVar2);
        }
        else
            VenLogE("[%s_%d]_DrvVencAllocInstBuf fail\n","DrvVencCtxStreamOn",0x81a);
        _DrvVencFreeInstBuf(pstCtx);
    }
    return EVar4;
}

E_CODEC_RET DrvVencCtxStreamOff(ST_DrvVencCtx *pstCtx)
{
    ST_HalSeqParam *pstSeqParam;
    ST_DrvVencDev  *pstDrvVencDev;

    if (pstCtx == NULL)
    {
        VenLogE("[%s_%d]stream off ctx,pstCtx = 0\n", __FUNCTION__, 0x855);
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

E_CODEC_RET DrvVencCtxAcquire(ST_DrvVencCtx **ppstCtx, E_VCODEC_TYPE eVencEngType)
{
    ST_DrvVencCtx *p0;
    E_CODEC_RET (*pcVar1)(void *);
    E_CODEC_RET EVar2;
    ST_HalSeqParam *pstSeqParam;

    p0 = CamOsMemCalloc(1,0x23e0);
    if (p0 == NULL)
    {
        CamOsPrintf("[%s:%u] MemAlloc ERR\n","DrvVencCtxAcquire",0x86e);
        VenLogE("[%s_%d]memory alloc pstCtx fail\n","DrvVencCtxAcquire",0x871);
        return E_CODEC_RET_FAIL;
    }
    pstSeqParam = &p0->stSeqParam;
    g_s32VenMemAllcReleaseCnt = g_s32VenMemAllcReleaseCnt + 1;
    CamOsMemset(p0,0,0x23e0);
    p0->eInstStatus = E_DRV_INST_STATUS_CREATE;
    p0->eVencEngType = eVencEngType;
    _DrvVencCtxSetDefaultSeqParam(pstSeqParam,eVencEngType);
    p0->funcHalVencRcInit = HalVencRcInit;
    p0->funcHalVencRcSeqInit = HalVencRcSeqInit;
    p0->funcHalVencRcFire = HalVencRcFire;
    p0->funcHalVencRcDone = HalVencRcDone;
    if (eVencEngType == E_VCODEC_TYPE_ENC_AVC)
    {
        EVar2 = HalMfeOpsAcquire(&p0->pVencOps,pstSeqParam,&p0->stFrameParam);
        p0->funcHalVencOpsEncBuf = HalMfeOpsEncBuf;
        p0->funcHalVencOpsEncCfg = HalMfeOpsEncCfg;
        p0->funcHalVencOpsEncDone = HalMfeOpsEncDone;
        p0->funcHalVencOpsStreamOn = HalMfeOpsStreamOn;
        pcVar1 = HalMfeOpsRelease;
    LAB_6001ba46:
        p0->funcHalVencOpsRelease = pcVar1;
        if (EVar2 == E_CODEC_RET_SUCCESS)
        {
            CamOsMemcpy(pstSeqParam,pstSeqParam,0x1bc0);
            EVar2 = (*p0->funcHalVencRcInit)(p0->eVencEngType,p0->stSeqParam.u8CtxId,&p0->pstRcSeqParam) ;
            if (EVar2 != E_CODEC_RET_FAIL)
            {
                *ppstCtx = p0;
                return E_CODEC_RET_SUCCESS;
            }
            VenLogE("[%s_%d]rc init fail\n","DrvVencCtxAcquire",0x8ae);
            EVar2 = E_CODEC_RET_FAIL;
            goto LAB_6001b9f4;
        }
    }
    else
    {
        if (eVencEngType == E_VCODEC_TYPE_ENC_HEVC)
        {
            EVar2 = HalMheOpsAcquire(&p0->pVencOps,pstSeqParam,&p0->stFrameParam);
            p0->funcHalVencOpsEncBuf = HalMheOpsEncBuf;
            p0->funcHalVencOpsEncCfg = HalMheOpsEncCfg;
            p0->funcHalVencOpsEncDone = HalMheOpsEncDone;
            p0->funcHalVencOpsStreamOn = HalMheOpsStreamOn;
            pcVar1 = HalMheOpsRelease;
            goto LAB_6001ba46;
        }
        EVar2 = E_CODEC_RET_FAIL;
    }
    VenLogE("[%s_%d]HalVencOpsAcquire fail with codec 0x%x\n","DrvVencCtxAcquire",0x8a5,eVencEngType);
LAB_6001b9f4:
    CamOsMemRelease(p0);
    g_s32VenMemAllcReleaseCnt = g_s32VenMemAllcReleaseCnt + -1;
    return EVar2;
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

