#include <linux/kernel.h>
#include "../../../../../include/common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "mi_common_datatype.h"
#include "../../../drv/pub/mhal_vpe_common.h"
#include "../../../drv/pub/mhal_vpe.h"
#include "../../../drv/inc/hal_scl_common.h"
#include "../../../drv/inc/hal_scl_ctx.h"
#include "../../../drv/inc/hal_scl_debug.h"
#include "../inc/hal_scl_utility.h"
#include "../inc/hal_scl_irq.h"
#include "../inc/hal_scl_chip.h"
#include "cam_os_wrapper.h"

#define HAL_SCL_CHIP_RATIO_1X           0x100000
#define HAL_SCL_CHIP_RATIO_MAX          0xB00000
#define HAL_SCL_CHIP_HVSP_TBL_NUM       64
#define HAL_SCL_CHIP_HVSP_TBL_SIZE      (HAL_SCL_CHIP_HVSP_TBL_NUM * 5)
#define HAL_SCL_CHIP_CMDQ_IDLE_CNT      50
#define HAL_SCL_CHIP_CMDQ_IDLE_SLEEP_MS 2
#define HAL_SCL_CHIP_GARB_RESET_CNT     22
#define HAL_SCL_CHIP_DEFAULT_RING_H     16

#define HAL_SCL_CHIP_ALIGN_UP(val, align) (((val) + ((align)-1)) / (align) * (align))

#define HAL_SCL_CHIP_IS_VALID_PORT(enPortId) \
    ((enPortId) < E_MHAL_SCL_OUTPUT_PORT4 || (enPortId) == E_MHAL_SCL_INPUT_PORT)

#define HAL_SCL_CHIP_IS_YUYV(enFmt)                                                                \
    ((enFmt) == E_MHAL_PIXEL_FRAME_YUV422_YUYV || (enFmt) == E_MHAL_PIXEL_FRAME_YUV422_UYVY        \
     || (enFmt) == E_MHAL_PIXEL_FRAME_YUV422_YVYU || (enFmt) == E_MHAL_PIXEL_FRAME_YUV422_VYUY)

#define HAL_SCL_CHIP_IS_ARGB(enFmt)                                                         \
    ((enFmt) == E_MHAL_PIXEL_FRAME_ARGB8888 || (enFmt) == E_MHAL_PIXEL_FRAME_ABGR8888       \
     || (enFmt) == E_MHAL_PIXEL_FRAME_BGRA8888)

#define HAL_SCL_CHIP_IS_PLANAR(enFmt) \
    ((enFmt) == E_MHAL_PIXEL_FRAME_YUV422_PLANAR || (enFmt) == E_MHAL_PIXEL_FRAME_YUV420_PLANAR)

#define HAL_SCL_CHIP_IS_420(enFmt)                                                                              \
    ((enFmt) == E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420 || (enFmt) == E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21  \
     || (enFmt) == E_MHAL_PIXEL_FRAME_YUV420_PLANAR || (enFmt) == E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420_SSTILE)

#define HAL_SCL_CHIP_IS_RDMA_MODE(enHalInMode) \
    ((enHalInMode) == E_HAL_SCL_COMMON_INMODE_RDMA || (enHalInMode) == E_HAL_SCL_COMMON_INMODE_RDMA1)

#define HAL_SCL_CHIP_IS_BILINEAR(enType) \
    ((enType) == E_MHAL_VPE_SCL_FILTER_AUTO || (enType) == E_MHAL_VPE_SCL_FILTER_BILINEAR)

#define HAL_SCL_CHIP_LINEBUF(enPortId) (((enPortId) < E_MHAL_SCL_OUTPUT_PORT2) ? 1920 : 960)

#define HAL_SCL_CHIP_W_ALIGN(enFmt)                                    \
    (((enFmt) == E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420_SSTILE) ? 128   \
     : HAL_SCL_CHIP_IS_PLANAR(enFmt)                           ? 32    \
     : HAL_SCL_CHIP_IS_YUYV(enFmt)                             ? 8     \
     : HAL_SCL_CHIP_IS_ARGB(enFmt)                             ? 4     \
                                                               : 16)

#define HAL_SCL_CHIP_IFC_H_ALIGN(enFmt) (((enFmt) == E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420) ? 8 : 4)

#define HAL_SCL_CHIP_RDMA_REG(enHalInMode, ofst) \
    (((enHalInMode) == E_HAL_SCL_COMMON_INMODE_RDMA1) ? (0x121300 + (ofst)) : (0x121200 + (ofst)))

#define HAL_SCL_CHIP_RDMA_DMA_REG(enHalInMode, u16Plane, ofst)                                              \
    ((((enHalInMode) == E_HAL_SCL_COMMON_INMODE_RDMA1) ? (0x125C00 + (ofst)) : (0x125100 + (ofst)))         \
     + (u16Plane)*0x40)

#define HAL_SCL_CHIP_WDMA_DMA_REG(enPortId, u16Plane, ofst)           \
    ((((enPortId) == E_MHAL_SCL_OUTPUT_PORT0)   ? (0x125300 + (ofst)) \
      : ((enPortId) == E_MHAL_SCL_OUTPUT_PORT1) ? (0x125400 + (ofst)) \
      : ((enPortId) == E_MHAL_SCL_OUTPUT_PORT2) ? (0x125500 + (ofst)) \
      : ((enPortId) == E_MHAL_SCL_OUTPUT_PORT3) ? (0x125600 + (ofst)) \
                                                : (0x125300 + (ofst))) \
     + (u16Plane)*0x40)

#define HAL_SCL_CHIP_DMA_REG(enPortId, enHalInMode, u16Plane, ofst)                                      \
    (((enPortId) == E_MHAL_SCL_INPUT_PORT) ? HAL_SCL_CHIP_RDMA_DMA_REG(enHalInMode, u16Plane, ofst)      \
                                           : HAL_SCL_CHIP_WDMA_DMA_REG(enPortId, u16Plane, ofst))

#define HAL_SCL_CHIP_GARB_REG(enPortId)                    \
    (0x166900                                              \
     + (((enPortId) == E_MHAL_SCL_OUTPUT_PORT0)   ? 0x16   \
        : ((enPortId) == E_MHAL_SCL_OUTPUT_PORT1) ? 0x19   \
        : ((enPortId) == E_MHAL_SCL_OUTPUT_PORT2) ? 0x1A   \
                                                  : 0x10)  \
           * 2)

typedef enum
{
    E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_V = 0,
    E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_1_V = 1,
    E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_2_V = 2,
    E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_3_V = 3,
    E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_H = 4,
    E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_1_H = 5,
    E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_2_H = 6,
    E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_3_H = 7,
    E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_MAX = 8,
} HAL_SCL_CHIP_HvspSramDumpType_e;

typedef enum
{
    E_HAL_SCL_CHIP_HVSP_COLOR_Y = 0,
    E_HAL_SCL_CHIP_HVSP_COLOR_C = 1,
    E_HAL_SCL_CHIP_HVSP_COLOR_MAX = 2,
} HAL_SCL_CHIP_HvspColorType_e;

extern HAL_SCL_IRQ_Stastic_t g_astIrqSt[E_HAL_SCL_COMMON_INMODE_MAX];

void *g_apvFilterTbl[E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_MAX] = {NULL};
MI_BOOL g_abForceSram[E_MHAL_SCL_PORT_MAX] = {0};
MI_BOOL g_abForceUp[E_MHAL_SCL_PORT_MAX] = {0};
MI_BOOL g_bLimitRangeEn = 0;
MI_U8 g_au8Func[E_HAL_SCL_COMMON_FUNC_MAX] = {1, 1, 1, 1, 2, 1, 2, 1};
MI_U32 g_u32DdaOutW = 0;
MI_U32 g_u32DdaOutH = 0;
MI_U8 g_u8HvspBypassEn = 3;
MI_BOOL g_bReqLen = 1;
MI_BOOL g_abMringFirst[E_MHAL_SCL_PORT_MAX] = {1};

MI_BOOL _HAL_SCL_CHIP_GetVencLock(MHalVpeDmaPort_e enPortId, MI_U8 *pu8LockFlag, HAL_SCL_CTX_Config_t *pstCtx);
MI_BOOL _HAL_SCL_CHIP_GetJpeLock(MHalVpeDmaPort_e enPortId, MI_U8 *pu8LockFlag, HAL_SCL_CTX_Config_t *pstCtx);

static inline u8 _HAL_SCL_CHIP_GetPlaneNum(MHalPixelFormat_e enFmt, MHalPixelCompressMode_e enComp)
{
    if (enComp == E_MHAL_COMPRESS_MODE_IFC)
    {
        return 4;
    }
    switch (enFmt)
    {
        case E_MHAL_PIXEL_FRAME_YUV422_YUYV:
        case E_MHAL_PIXEL_FRAME_YUV422_UYVY:
        case E_MHAL_PIXEL_FRAME_YUV422_YVYU:
        case E_MHAL_PIXEL_FRAME_YUV422_VYUY:
        case E_MHAL_PIXEL_FRAME_ARGB8888:
        case E_MHAL_PIXEL_FRAME_ABGR8888:
        case E_MHAL_PIXEL_FRAME_BGRA8888:
            return 1;
        case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_422:
        case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420:
        case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
            return 2;
        case E_MHAL_PIXEL_FRAME_YUV422_PLANAR:
        case E_MHAL_PIXEL_FRAME_YUV420_PLANAR:
            return 3;
        default:
            return 0;
    }
}

static inline void _HAL_SCL_CHIP_GetDdaCfg(MHalVpeDmaPort_e enPortId, HAL_SCL_CTX_Config_t *pstCtx)
{
    HAL_SCL_COMMON_SetSizeConfig_t *pstSize = &pstCtx->astHalSizeCfg[enPortId];
    MI_U16 u16InW;
    MI_U16 u16OutW;
    MI_U16 u16InH;
    MI_U16 u16OutH;
    MI_U32 u32HvspRatio;
    MI_U16 u16Linebuf = HAL_SCL_CHIP_LINEBUF(enPortId);
    MI_BOOL bDdaVspEn = false;

    if (pstCtx->astPreCrop[enPortId].stCropInfo.bCropEn)
    {
        u16InW = pstCtx->astPreCrop[enPortId].stCropInfo.stCropWin.u16Width;
        u16InH = pstCtx->astPreCrop[enPortId].stCropInfo.stCropWin.u16Height;
    }
    else
    {
        u16InW = pstCtx->astSize[E_MHAL_SCL_INPUT_PORT].u16Width;
        u16InH = pstCtx->astSize[E_MHAL_SCL_INPUT_PORT].u16Height;
    }
    u16OutW = pstCtx->astSize[enPortId].u16Width;
    u16OutH = pstCtx->astSize[enPortId].u16Height;

    pstSize->u16DdaInW = u16InW;
    pstSize->u16DdaInH = u16InH;
    pstSize->u16DdaOutW = u16InW;
    pstSize->u16DdaOutH = u16InH;

    if (g_au8Func[E_HAL_SCL_COMMON_FUNC_DDA_EN])
    {
        if (HAL_SCL_CHIP_IS_BILINEAR(pstCtx->astSize[enPortId].stCfg.enType) && !g_abForceSram[enPortId])
        {
            u32HvspRatio = CamOsMathDivU64((MI_U64)u16InW << 20, u16OutW, NULL);
            if (u32HvspRatio > (g_au8Func[E_HAL_SCL_COMMON_FUNC_DDA_HTH_MULT] << 20)
                                   / g_au8Func[E_HAL_SCL_COMMON_FUNC_DDA_HTH_DIV])
            {
                pstSize->u16DdaOutW = u16OutW;
            }
            u32HvspRatio = CamOsMathDivU64((MI_U64)u16InH << 20, u16OutH, NULL);
            if (u32HvspRatio > (g_au8Func[E_HAL_SCL_COMMON_FUNC_DDA_VTH_MULT] << 20)
                                   / g_au8Func[E_HAL_SCL_COMMON_FUNC_DDA_VTH_DIV])
            {
                pstSize->u16DdaOutH = u16OutH;
                bDdaVspEn = true;
            }
        }
        if (pstSize->u16DdaOutH < u16InH)
        {
            pstSize->u16DdaOutW = min_t(MI_U16, pstSize->u16DdaOutW, u16Linebuf / 2);
        }
        else if (HAL_SCL_CHIP_IS_BILINEAR(pstCtx->astSize[enPortId].stCfg.enType) && !g_abForceSram[enPortId])
        {
            pstSize->u16DdaOutW = min_t(MI_U16, pstSize->u16DdaOutW, u16Linebuf * 2);
        }
        else
        {
            pstSize->u16DdaOutW = min_t(MI_U16, pstSize->u16DdaOutW, u16Linebuf);
        }
    }
    else
    {
        pstSize->u16DdaOutW = min_t(MI_U16, pstSize->u16DdaOutW, u16Linebuf);
    }

    if (HAL_SCL_CHIP_IS_BILINEAR(pstCtx->astSize[enPortId].stCfg.enType) && !g_abForceSram[enPortId])
    {
        u16Linebuf = (enPortId < E_MHAL_SCL_OUTPUT_PORT2) ? 3840 : 1920;
    }

    if (u16InW > pstSize->u16DdaOutW && u16OutW > pstSize->u16DdaOutW
        && CamOsMathDivU64((MI_U64)u16InW << 20, u16OutW, NULL) <= HAL_SCL_CHIP_RATIO_MAX
        && CamOsMathDivU64((MI_U64)u16InH << 20, u16OutH, NULL) <= HAL_SCL_CHIP_RATIO_MAX && bDdaVspEn)
    {
        pstSize->u16DdaOutH = u16InH;
        pstSize->u16DdaOutW = min_t(MI_U16, u16InW, u16Linebuf);
    }

    pstSize->u16DdaOutW = g_u32DdaOutW ? g_u32DdaOutW : pstSize->u16DdaOutW;
    pstSize->u16DdaOutH = g_u32DdaOutH ? g_u32DdaOutH : pstSize->u16DdaOutH;
}

static inline MI_BOOL _HAL_SCL_CHIP_GetHvspEn(MHalVpeDmaPort_e enPortId, HAL_SCL_CHIP_HvspSramDumpType_e enType, HAL_SCL_CTX_Config_t *pstCtx)
{
    MI_U16 u16In;
    MI_U16 u16Out;

    if (enType == E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_H)
    {
        u16In = pstCtx->astHalSizeCfg[enPortId].u16DdaOutW;
        u16Out = pstCtx->astSize[enPortId].u16Width;
    }
    else
    {
        u16In = pstCtx->astHalSizeCfg[enPortId].u16DdaOutH;
        u16Out = pstCtx->astSize[enPortId].u16Height;
    }

    if (!HAL_SCL_CHIP_IS_BILINEAR(pstCtx->astSize[enPortId].stCfg.enType) || u16In != u16Out
        || g_abForceSram[enPortId])
    {
        return true;
    }
    return false;
}

static inline MI_U8 _HAL_SCL_CHIP_GetHvspFixedTblId(MHalVpeDmaPort_e enPortId, HAL_SCL_CHIP_HvspSramDumpType_e enType, HAL_SCL_CTX_Config_t *pstCtx)
{
    MI_U32 u32Ratio;
    MI_U8 u8Id;

    if (enType == E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_H)
    {
        u32Ratio = pstCtx->astHalSizeCfg[enPortId].u32HvspHRatio;
    }
    else
    {
        u32Ratio = pstCtx->astHalSizeCfg[enPortId].u32HvspVRatio;
    }

    if (u32Ratio < 0x80000)
    {
        u8Id = 1;
    }
    else if (u32Ratio < 0xAAAAA)
    {
        u8Id = 2;
    }
    else if (u32Ratio < 0x100000)
    {
        u8Id = 3;
    }
    else if (u32Ratio < 0x140000)
    {
        u8Id = 5;
    }
    else if (u32Ratio < 0x155555)
    {
        u8Id = 6;
    }
    else
    {
        u8Id = 7;
    }
    return u8Id;
}

static inline void _HAL_SCL_CHIP_GetHvspCfg(MHalVpeDmaPort_e enPortId, HAL_SCL_CTX_Config_t *pstCtx)
{
    HAL_SCL_COMMON_SetSizeConfig_t *pstSize = &pstCtx->astHalSizeCfg[enPortId];

    pstSize->u32HvspHRatio =
        CamOsMathDivU64((MI_U64)pstSize->u16DdaOutW << 20, pstCtx->astSize[enPortId].u16Width, NULL);
    pstSize->u32HvspVRatio =
        CamOsMathDivU64((MI_U64)pstSize->u16DdaOutH << 20, pstCtx->astSize[enPortId].u16Height, NULL);
    pstSize->bHvspHEn = _HAL_SCL_CHIP_GetHvspEn(enPortId, E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_H, pstCtx);
    pstSize->bHvspVEn = _HAL_SCL_CHIP_GetHvspEn(enPortId, E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_V, pstCtx);
    pstSize->bLineBufMd = false;

    if (g_abForceSram[enPortId])
    {
        if (g_abForceUp[enPortId] ? (pstCtx->astSize[enPortId].u16Width < pstSize->u16DdaOutW)
                                  : (pstCtx->astSize[enPortId].u16Width > pstSize->u16DdaOutW))
        {
            pstSize->bHvspHFixedTblEn = true;
            pstSize->bHvspHBicubicEn = false;
        }
        else
        {
            pstSize->bHvspHFixedTblEn = false;
            pstSize->bHvspHBicubicEn = true;
        }
        if (g_abForceUp[enPortId] ? (pstCtx->astSize[enPortId].u16Height < pstSize->u16DdaOutH)
                                  : (pstCtx->astSize[enPortId].u16Height > pstSize->u16DdaOutH))
        {
            pstSize->bHvspVFixedTblEn = true;
            pstSize->bHvspVBicubicEn = false;
        }
        else
        {
            pstSize->bHvspVFixedTblEn = false;
            pstSize->bHvspVBicubicEn = true;
        }
    }
    else if (pstCtx->astSize[enPortId].stCfg.enType == E_MHAL_VPE_SCL_FILTER_SELFDEFINED)
    {
        pstSize->bHvspHFixedTblEn = false;
        pstSize->bHvspVFixedTblEn = false;
        pstSize->bHvspHBicubicEn = true;
        pstSize->bHvspVBicubicEn = true;
    }
    else if (pstCtx->astSize[enPortId].stCfg.enType == E_MHAL_VPE_SCL_FILTER_BILINEAR)
    {
        pstSize->bHvspHFixedTblEn = false;
        pstSize->bHvspVFixedTblEn = false;
        pstSize->bHvspHBicubicEn = false;
        pstSize->bHvspVBicubicEn = false;
        if (pstSize->u16DdaOutW > HAL_SCL_CHIP_LINEBUF(enPortId))
        {
            pstSize->bLineBufMd = true;
        }
    }
    else
    {
        pstSize->bHvspHFixedTblEn = true;
        pstSize->u8HvspHFixedTblId =
            _HAL_SCL_CHIP_GetHvspFixedTblId(enPortId, E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_H, pstCtx);
        pstSize->bHvspHBicubicEn = true;
        if (pstSize->u16DdaOutW > HAL_SCL_CHIP_LINEBUF(enPortId))
        {
            pstSize->bLineBufMd = true;
            pstSize->bHvspVFixedTblEn = false;
            pstSize->bHvspVBicubicEn = false;
        }
        else
        {
            pstSize->bHvspVFixedTblEn = true;
            pstSize->u8HvspVFixedTblId =
                _HAL_SCL_CHIP_GetHvspFixedTblId(enPortId, E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_V, pstCtx);
            pstSize->bHvspVBicubicEn = true;
        }
    }

    if (pstSize->u32HvspHRatio == HAL_SCL_CHIP_RATIO_1X && pstSize->u32HvspVRatio == HAL_SCL_CHIP_RATIO_1X)
    {
        pstSize->bHvspBypassEn = true;
        if (g_u8HvspBypassEn == 1)
        {
        }
        else if (g_u8HvspBypassEn == 2)
        {
            if (HAL_SCL_CHIP_IS_RDMA_MODE(pstCtx->enHalInMode))
            {
                pstSize->bHvspBypassEn = false;
            }
        }
        else if (g_u8HvspBypassEn == 3)
        {
            if (HAL_SCL_CHIP_IS_RDMA_MODE(pstCtx->enHalInMode)
                && (pstCtx->astDma[E_MHAL_SCL_INPUT_PORT].enFormat == E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21
                    || pstCtx->astDma[E_MHAL_SCL_INPUT_PORT].enFormat == E_MHAL_PIXEL_FRAME_YUV422_YVYU))
            {
                pstSize->bHvspBypassEn = false;
            }
        }
        else
        {
            pstSize->bHvspBypassEn = false;
        }
    }
    else
    {
        pstSize->bHvspBypassEn = false;
    }
}

static inline void _HAL_SCL_CHIP_Get128BitsDiv(MHalPixelFormat_e enFmt, MI_U8 u8PlaneId, MI_U16 *pu16DivW, MI_U16 *pu16DivH)
{
    switch (enFmt)
    {
        case E_MHAL_PIXEL_FRAME_YUV422_YUYV:
        case E_MHAL_PIXEL_FRAME_YUV422_UYVY:
        case E_MHAL_PIXEL_FRAME_YUV422_YVYU:
        case E_MHAL_PIXEL_FRAME_YUV422_VYUY:
            *pu16DivW = (u8PlaneId == 0) ? 8 : 0;
            *pu16DivH = (u8PlaneId == 0) ? 1 : 0;
            break;
        case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_422:
            *pu16DivW = (u8PlaneId == 0) ? 16 : (u8PlaneId == 1) ? 16 : (u8PlaneId == 2) ? 16 : (u8PlaneId == 3) ? 16 : 0;
            *pu16DivH = (u8PlaneId == 0) ? 1 : (u8PlaneId == 1) ? 1 : (u8PlaneId == 2) ? 1 : (u8PlaneId == 3) ? 1 : 0;
            break;
        case E_MHAL_PIXEL_FRAME_YUV422_PLANAR:
            *pu16DivW = (u8PlaneId == 0) ? 16 : (u8PlaneId == 1) ? 32 : (u8PlaneId == 2) ? 32 : 0;
            *pu16DivH = (u8PlaneId == 0) ? 1 : (u8PlaneId == 1) ? 1 : (u8PlaneId == 2) ? 1 : 0;
            break;
        case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420:
        case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
        case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420_SSTILE:
            *pu16DivW = (u8PlaneId == 0) ? 16 : (u8PlaneId == 1) ? 16 : (u8PlaneId == 2) ? 16 : (u8PlaneId == 3) ? 16 : 0;
            *pu16DivH = (u8PlaneId == 0) ? 1 : (u8PlaneId == 1) ? 2 : (u8PlaneId == 2) ? 1 : (u8PlaneId == 3) ? 2 : 0;
            break;
        case E_MHAL_PIXEL_FRAME_YUV420_PLANAR:
            *pu16DivW = (u8PlaneId == 0) ? 16 : (u8PlaneId == 1) ? 32 : (u8PlaneId == 2) ? 32 : 0;
            *pu16DivH = (u8PlaneId == 0) ? 1 : (u8PlaneId == 1) ? 2 : (u8PlaneId == 2) ? 2 : 0;
            break;
        case E_MHAL_PIXEL_FRAME_ARGB8888:
        case E_MHAL_PIXEL_FRAME_ABGR8888:
        case E_MHAL_PIXEL_FRAME_BGRA8888:
            *pu16DivW = (u8PlaneId == 0) ? 4 : 0;
            *pu16DivH = (u8PlaneId == 0) ? 1 : 0;
            break;
        default:
            *pu16DivW = 0;
            *pu16DivH = 0;
            break;
    }
}

static inline void _HAL_SCL_CHIP_GetMirFlipCfg(MHalVpeDmaPort_e enPortId, HAL_SCL_CTX_Config_t *pstCtx)
{
}

static inline void _HAL_SCL_CHIP_GetDmaCfg(MHalVpeDmaPort_e enPortId, HAL_SCL_CTX_Config_t *pstCtx)
{
    pstCtx->au16Plane[enPortId] =
        _HAL_SCL_CHIP_GetPlaneNum(pstCtx->astDma[enPortId].enFormat, pstCtx->astDma[enPortId].enCompress);
}

static inline void _HAL_SCL_CHIP_GetSizeCfg(MHalVpeDmaPort_e enPortId, HAL_SCL_CTX_Config_t *pstCtx)
{
    _HAL_SCL_CHIP_GetDdaCfg(enPortId, pstCtx);
    _HAL_SCL_CHIP_GetHvspCfg(enPortId, pstCtx);
}

static inline void HAL_SCL_CHIP_GetBufCfg(MHalVpeDmaPort_e enPortId, HAL_SCL_CTX_Config_t *pstCtx)
{
    MHalVideoBufferInfo_t *pstBuf = &pstCtx->astBuf[enPortId].stBufferInfo;
    MI_U16 u16Plane;

    if (pstCtx->astMirFlip[enPortId].bFlip)
    {
        switch (pstCtx->astDma[enPortId].enFormat)
        {
            case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
            case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420_SSTILE:
                pstBuf->u64PhyAddr[0] += pstBuf->u32Stride[0] * (pstCtx->astSize[enPortId].u16Height - 1);
                pstBuf->u64PhyAddr[1] += pstBuf->u32Stride[1] * (pstCtx->astSize[enPortId].u16Height / 2 - 1);
                break;
            case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_422:
                pstBuf->u64PhyAddr[0] += pstBuf->u32Stride[0] * (pstCtx->astSize[enPortId].u16Height - 1);
                pstBuf->u64PhyAddr[1] += pstBuf->u32Stride[1] * (pstCtx->astSize[enPortId].u16Height - 1);
                break;
            case E_MHAL_PIXEL_FRAME_YUV422_PLANAR:
                pstBuf->u64PhyAddr[0] += pstBuf->u32Stride[0] * (pstCtx->astSize[enPortId].u16Height - 1);
                pstBuf->u64PhyAddr[1] += pstBuf->u32Stride[1] * (pstCtx->astSize[enPortId].u16Height - 1);
                pstBuf->u64PhyAddr[2] += pstBuf->u32Stride[2] * (pstCtx->astSize[enPortId].u16Height - 1);
                break;
            case E_MHAL_PIXEL_FRAME_YUV420_PLANAR:
                pstBuf->u64PhyAddr[0] += pstBuf->u32Stride[0] * (pstCtx->astSize[enPortId].u16Height - 1);
                pstBuf->u64PhyAddr[1] += pstBuf->u32Stride[1] * (pstCtx->astSize[enPortId].u16Height / 2 - 1);
                pstBuf->u64PhyAddr[2] += pstBuf->u32Stride[2] * (pstCtx->astSize[enPortId].u16Height / 2 - 1);
                break;
            default:
                pstBuf->u64PhyAddr[0] += pstBuf->u32Stride[0] * (pstCtx->astSize[enPortId].u16Height - 1);
                break;
        }
    }

    if (pstCtx->astMirFlip[enPortId].bMirror)
    {
        MI_U32 u32Width = pstCtx->astSize[enPortId].u16Width;
        MI_U32 u32BaseShift;

        for (u16Plane = 0; u16Plane < 3; u16Plane++)
        {
            if (pstBuf->u32Stride[u16Plane] == 0)
            {
                continue;
            }
            switch (pstCtx->astDma[enPortId].enFormat)
            {
                case E_MHAL_PIXEL_FRAME_YUV422_YUYV:
                case E_MHAL_PIXEL_FRAME_YUV422_UYVY:
                case E_MHAL_PIXEL_FRAME_YUV422_YVYU:
                case E_MHAL_PIXEL_FRAME_YUV422_VYUY:
                    u32BaseShift = HAL_SCL_CHIP_ALIGN_UP(u32Width, 8) * 2;
                    break;
                case E_MHAL_PIXEL_FRAME_ARGB8888:
                case E_MHAL_PIXEL_FRAME_ABGR8888:
                case E_MHAL_PIXEL_FRAME_BGRA8888:
                    u32BaseShift = HAL_SCL_CHIP_ALIGN_UP(u32Width, 4) * 4;
                    break;
                case E_MHAL_PIXEL_FRAME_YUV422_PLANAR:
                case E_MHAL_PIXEL_FRAME_YUV420_PLANAR:
                    u32BaseShift = HAL_SCL_CHIP_ALIGN_UP(u32Width, 32);
                    if (u16Plane != 0)
                    {
                        u32BaseShift /= 2;
                    }
                    break;
                default:
                    u32BaseShift = HAL_SCL_CHIP_ALIGN_UP(u32Width, 16);
                    break;
            }
            pstBuf->u64PhyAddr[u16Plane] += u32BaseShift - 1;
        }
    }

    pstCtx->astLineOffset[enPortId].bEn = pstBuf->u32Stride[0] != pstCtx->astSize[enPortId].u16Width;
    for (u16Plane = 0; u16Plane < 3; u16Plane++)
    {
        MHalPixelFormat_e enFmt = pstCtx->astDma[enPortId].enFormat;

        if (HAL_SCL_CHIP_IS_YUYV(enFmt))
        {
            pstCtx->astLineOffset[enPortId].u16Val[u16Plane] = pstBuf->u32Stride[u16Plane] / 2;
        }
        else if (HAL_SCL_CHIP_IS_ARGB(enFmt))
        {
            pstCtx->astLineOffset[enPortId].u16Val[u16Plane] = pstBuf->u32Stride[u16Plane] / 4;
        }
        else if (HAL_SCL_CHIP_IS_PLANAR(enFmt))
        {
            pstCtx->astLineOffset[enPortId].u16Val[u16Plane] =
                (u16Plane == 0) ? pstBuf->u32Stride[0] : pstBuf->u32Stride[u16Plane] * 2;
        }
        else
        {
            pstCtx->astLineOffset[enPortId].u16Val[u16Plane] = pstBuf->u32Stride[u16Plane];
        }
    }
}

static void _HAL_SCL_CHIP_SetVencLock(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, HAL_SCL_CTX_Config_t *pstCtx)
{
    MI_U32 u32Reg = 0x121508 + enPortId * 0x100;
    MI_U16 u16Val = bEn ? 0x2 : 0;
    MI_U16 u16Msk = 0x3;

    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
}

MI_BOOL _HAL_SCL_CHIP_GetVencLock(MHalVpeDmaPort_e enPortId, MI_U8 *pu8LockFlag, HAL_SCL_CTX_Config_t *pstCtx)
{
    MI_U32 u32Reg = 0x121120;
    MI_U16 u16Sft = 12;
    MI_U16 u16Msk = 0xF000;
    MI_BOOL bIsLocked;

    *pu8LockFlag = (HAL_SCL_COMMON_RIU(u32Reg) & u16Msk) >> u16Sft;
    bIsLocked = (*pu8LockFlag != enPortId);
    return bIsLocked;
}

static void _HAL_SCL_CHIP_SetJpeLock(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, HAL_SCL_CTX_Config_t *pstCtx)
{
    MI_U32 u32Reg = 0x121506 + enPortId * 0x100;
    MI_U16 u16Val = bEn ? (1 << pstCtx->astDma[enPortId].enEncDevNum) : 0;
    MI_U16 u16Msk = 0x3;

    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
}

MI_BOOL _HAL_SCL_CHIP_GetJpeLock(MHalVpeDmaPort_e enPortId, MI_U8 *pu8LockFlag, HAL_SCL_CTX_Config_t *pstCtx)
{
    MI_U32 u32Reg = 0x121120;
    MHalSclEncDevice_e enDev = pstCtx->astDma[enPortId].enEncDevNum;
    MI_U16 u16Sft = (enDev == E_MHAL_SCL_ENC_DEVICE_0) ? 0 : 4;
    MI_U16 u16Msk = (enDev == E_MHAL_SCL_ENC_DEVICE_0) ? 0x000F : 0x00F0;
    MI_BOOL bIsLocked;

    *pu8LockFlag = (HAL_SCL_COMMON_RIU(u32Reg) & u16Msk) >> u16Sft;
    bIsLocked = (*pu8LockFlag != enPortId);
    return bIsLocked;
}

static inline void HAL_SCL_CHIP_GetHandshakeCfg(MHalVpeDmaPort_e enPortId, HAL_SCL_CTX_Config_t *pstCtx)
{
    MI_U8 u8LockFlag = 0;

    if (enPortId == E_MHAL_SCL_INPUT_PORT)
    {
        return;
    }

    if (pstCtx->astDma[enPortId].enWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_DUAL
        || pstCtx->astDma[enPortId].enWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING)
    {
        _HAL_SCL_CHIP_SetVencLock(enPortId, true, pstCtx);
        if (_HAL_SCL_CHIP_GetVencLock(enPortId, &u8LockFlag, pstCtx))
        {
            HAL_SCL_ERR("[%s @ %d] Port [%d] Dev [%d] venc set lock fail, already be used [%d]\n", __FUNCTION__, 700,
                        enPortId, pstCtx->astDma[enPortId].enEncDevNum, u8LockFlag);
        }
    }
    else
    {
        _HAL_SCL_CHIP_SetVencLock(enPortId, false, pstCtx);
    }

    if (pstCtx->astDma[enPortId].enWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_IMI
        || pstCtx->astDma[enPortId].enWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_EMI
        || pstCtx->astDma[enPortId].enWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI)
    {
        _HAL_SCL_CHIP_SetJpeLock(enPortId, true, pstCtx);
        if (_HAL_SCL_CHIP_GetJpeLock(enPortId, &u8LockFlag, pstCtx))
        {
            HAL_SCL_ERR("[%s @ %d] Port [%d] Dev [%d] jpe set lock fail, already be used [%d]\n", __FUNCTION__, 717,
                        enPortId, pstCtx->astDma[enPortId].enEncDevNum, u8LockFlag);
        }
    }
    else
    {
        _HAL_SCL_CHIP_SetJpeLock(enPortId, false, pstCtx);
    }
}

static inline void _HAL_SCL_CHIP_GetProcessCfg(MHalVpeDmaPort_e enPortId, HAL_SCL_CTX_Config_t *pstCtx)
{
    HAL_SCL_CHIP_GetBufCfg(enPortId, pstCtx);
    HAL_SCL_CHIP_GetHandshakeCfg(enPortId, pstCtx);
}

static inline void _HAL_SCL_CHIP_GetSwWGarbResetFlag(MHalVpeDmaPort_e enPortId, MI_U16 *pu16GarbFlag)
{
    *pu16GarbFlag |= (enPortId == E_MHAL_SCL_OUTPUT_PORT0)   ? 0x40
                     : (enPortId == E_MHAL_SCL_OUTPUT_PORT1) ? 0x200
                     : (enPortId == E_MHAL_SCL_OUTPUT_PORT2) ? 0x400
                                                             : 0x1;
}

static inline void _HAL_SCL_CHIP_SetBindMux(HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MHalVpeDmaPort_e enPortId;
    MI_U32 u32Reg = 0x12101A;
    MI_U16 u16Val;
    MI_U16 u16Msk;

    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT4; enPortId++)
    {
        if (pstCtx->enOutMode & (1 << enPortId))
        {
            u16Val = (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)     ? 0
                     : (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_VIF)   ? 1
                     : (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)  ? 4
                     : (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA1) ? 5
                                                                              : 0;
            u16Val = u16Val << (enPortId * 3);
            u16Msk = 0x7 << (enPortId * 3);
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
        }
    }
}

static inline void _HAL_SCL_CHIP_SetPortClkEn(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg = 0x121504 + enPortId * 0x100;
    MI_U16 u16Val = bEn ? 0 : 0x1;
    MI_U16 u16Msk = 0x1;

    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static inline void _HAL_SCL_CHIP_SetHandshakeForce(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg = 0x121020;
    MI_U16 u16Msk = 1 << enPortId;
    MI_U16 u16Val = bEn ? u16Msk : 0;

    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetCheckFrmEndSignal(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Sft;
    MI_U16 u16Msk;

    if (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)
    {
        u32Reg = 0x121004;
    }
    else if (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_VIF)
    {
        u32Reg = 0x121006;
    }
    else if (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
    {
        u32Reg = 0x12100C;
    }
    else
    {
        return;
    }

    u16Sft = (enPortId == E_MHAL_SCL_OUTPUT_PORT0)   ? 0
             : (enPortId == E_MHAL_SCL_OUTPUT_PORT1) ? 1
             : (enPortId == E_MHAL_SCL_OUTPUT_PORT2) ? 2
             : (enPortId == E_MHAL_SCL_OUTPUT_PORT3) ? 3
             : (enPortId == E_MHAL_SCL_INPUT_PORT)   ? 9
                                                     : 0;
    u16Msk = 1 << u16Sft;
    u16Val = bEn ? u16Msk : 0;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static inline void _HAL_SCL_CHIP_SetMirrorCfg(MHalVpeDmaPort_e enPortId, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;
    MI_U16 u16Plane;
    MI_BOOL bEn = pstCtx->astMirFlip[enPortId].bMirror;

    u32Reg = 0x122704 + enPortId * 0x100;
    u16Val = bEn ? 0x2000 : 0;
    u16Msk = 0x2000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    for (u16Plane = 0; u16Plane < 3; u16Plane++)
    {
        u32Reg = HAL_SCL_CHIP_WDMA_DMA_REG(enPortId, u16Plane, 0x02);
        u16Val = bEn ? 0x4000 : 0;
        u16Msk = 0x4000;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
    }
}

static inline void _HAL_SCL_CHIP_SetFlipCfg(MHalVpeDmaPort_e enPortId, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;
    MI_U16 u16Plane;
    MI_BOOL bEn = pstCtx->astMirFlip[enPortId].bFlip;

    u32Reg = 0x122704 + enPortId * 0x100;
    u16Val = bEn ? 0x1000 : 0;
    u16Msk = 0x1000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    for (u16Plane = 0; u16Plane < 3; u16Plane++)
    {
        u32Reg = HAL_SCL_CHIP_WDMA_DMA_REG(enPortId, u16Plane, 0x02);
        u16Val = bEn ? 0x8000 : 0;
        u16Msk = 0x8000;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
    }
}

static void _HAL_SCL_CHIP_SetRdmaEn(MI_BOOL bEn, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;
    MI_U16 u16Plane;
    MI_U32 u32FifoSize[3];
    MI_U32 u32FifoStart[3];

    if (pstCtx->au16Plane[E_MHAL_SCL_INPUT_PORT] == 1)
    {
        u32FifoSize[0] = 2;
        u32FifoStart[0] = 0;
    }
    else if (pstCtx->au16Plane[E_MHAL_SCL_INPUT_PORT] == 2)
    {
        u32FifoSize[0] = 1;
        u32FifoSize[1] = 1;
        u32FifoStart[0] = 0;
        u32FifoStart[1] = 1;
    }
    else
    {
        u32FifoSize[0] = 1;
        u32FifoSize[1] = 0;
        u32FifoSize[2] = 0;
        u32FifoStart[0] = 0;
        u32FifoStart[1] = 2;
        u32FifoStart[2] = 3;
    }

    for (u16Plane = 0; u16Plane < 4; u16Plane++)
    {
        if (u16Plane < 3 && u16Plane < pstCtx->au16Plane[E_MHAL_SCL_INPUT_PORT])
        {
            u32Reg = HAL_SCL_CHIP_RDMA_DMA_REG(pstCtx->enHalInMode, u16Plane, 0x00);
            u16Val = bEn;
            u16Msk = 0x1;
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

            u32Reg = HAL_SCL_CHIP_RDMA_DMA_REG(pstCtx->enHalInMode, u16Plane, 0x02);
            u16Val = u32FifoSize[u16Plane] << 8;
            u16Msk = 0x700;
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

            u32Reg = HAL_SCL_CHIP_RDMA_DMA_REG(pstCtx->enHalInMode, u16Plane, 0x02);
            u16Val = u32FifoStart[u16Plane] << 12;
            u16Msk = 0x3000;
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

            u32Reg = HAL_SCL_CHIP_RDMA_REG(pstCtx->enHalInMode, 0x92);
            u16Msk = 0x100 << u16Plane;
            HAL_SCL_UTILITY_W2BMsk(u32Reg, 0, u16Msk, pstCtx, enRegMd);
        }
        else
        {
            u32Reg = HAL_SCL_CHIP_RDMA_DMA_REG(pstCtx->enHalInMode, u16Plane, 0x00);
            HAL_SCL_UTILITY_W2BMsk(u32Reg, 0, 0x1, pstCtx, enRegMd);

            u32Reg = HAL_SCL_CHIP_RDMA_REG(pstCtx->enHalInMode, 0x92);
            u16Msk = 0x100 << u16Plane;
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Msk, u16Msk, pstCtx, enRegMd);
        }
    }

    u32Reg = HAL_SCL_CHIP_RDMA_REG(pstCtx->enHalInMode, 0x02);
    u16Val = bEn ? 0x8000 : 0;
    u16Msk = 0x8000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetWdmaEn(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;
    MI_U16 u16Plane;
    MI_U32 u32FifoSize[4];
    MI_U32 u32FifoStart[4];

    if (pstCtx->au16Plane[enPortId] == 1)
    {
        u32FifoSize[0] = 2;
        u32FifoStart[0] = 0;
    }
    else if (pstCtx->au16Plane[enPortId] == 2)
    {
        u32FifoSize[0] = 1;
        u32FifoSize[1] = 1;
        u32FifoStart[0] = 0;
        u32FifoStart[1] = 1;
    }
    else if (pstCtx->au16Plane[enPortId] == 3)
    {
        u32FifoSize[0] = 1;
        u32FifoSize[1] = 0;
        u32FifoSize[2] = 0;
        u32FifoStart[0] = 0;
        u32FifoStart[1] = 2;
        u32FifoStart[2] = 3;
    }
    else
    {
        u32FifoSize[0] = 0;
        u32FifoSize[1] = 0;
        u32FifoSize[2] = 0;
        u32FifoSize[3] = 0;
        u32FifoStart[0] = 0;
        u32FifoStart[1] = 1;
        u32FifoStart[2] = 2;
        u32FifoStart[3] = 3;
    }

    for (u16Plane = 0; u16Plane < 4; u16Plane++)
    {
        if (u16Plane < pstCtx->au16Plane[enPortId])
        {
            u32Reg = HAL_SCL_CHIP_WDMA_DMA_REG(enPortId, u16Plane, 0x02);
            u16Val = u32FifoSize[u16Plane] << 8;
            u16Msk = 0x700;
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

            u16Val = u32FifoStart[u16Plane] << 12;
            u16Msk = 0x3000;
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
        }
        u32Reg = HAL_SCL_CHIP_WDMA_DMA_REG(enPortId, u16Plane, 0x00);
        HAL_SCL_UTILITY_W2BMsk(u32Reg, 0, 0x1, pstCtx, enRegMd);
    }

    u32Reg = 0x122702 + enPortId * 0x100;
    u16Val = bEn ? 0x8000 : 0;
    u16Msk = 0x8000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static inline void _HAL_SCL_CHIP_SetRdmaCscY2REn(MI_BOOL bEn, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;

    u32Reg = HAL_SCL_CHIP_RDMA_REG(pstCtx->enHalInMode, 0xA0);
    u16Val = bEn;
    u16Msk = 0x1;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = HAL_SCL_CHIP_RDMA_REG(pstCtx->enHalInMode, 0xA4);
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = HAL_SCL_CHIP_RDMA_REG(pstCtx->enHalInMode, 0xA6);
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = HAL_SCL_CHIP_RDMA_REG(pstCtx->enHalInMode, 0xA6);
    u16Val = bEn ? 0x10 : 0;
    u16Msk = 0x10;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static inline void _HAL_SCL_CHIP_SetAllWdmaCscY2RModeEn(MI_BOOL bEn, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val = bEn ? 0x2 : 0;
    MI_U16 u16Msk = 0x2;
    MHalVpeDmaPort_e enPortId;

    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT4; enPortId++)
    {
        u32Reg = 0x1227A0 + enPortId * 0x100;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
    }
}

static inline void _HAL_SCL_CHIP_SetRdmaCfg(HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;
    MI_U16 u16IdxMd = 0;
    MHalPixelFormat_e enFmt = pstCtx->astDma[E_MHAL_SCL_INPUT_PORT].enFormat;
    MI_BOOL b420 = HAL_SCL_CHIP_IS_420(enFmt);
    MI_BOOL b444 = HAL_SCL_CHIP_IS_ARGB(enFmt);
    MI_BOOL bUvSwap = (enFmt == E_MHAL_PIXEL_FRAME_YUV422_YVYU || enFmt == E_MHAL_PIXEL_FRAME_YUV422_VYUY
                       || enFmt == E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21);
    MI_BOOL bYcSwap = (enFmt == E_MHAL_PIXEL_FRAME_YUV422_UYVY || enFmt == E_MHAL_PIXEL_FRAME_YUV422_VYUY);
    MI_U16 u16RLoc = 0;
    MI_U16 u16GLoc = 0;
    MI_U16 u16BLoc = 0;
    MHalVpeDmaPort_e enPortId;

    if (b444)
    {
        _HAL_SCL_CHIP_SetRdmaCscY2REn(true, pstCtx, enRegMd);
        enFmt = pstCtx->astDma[E_MHAL_SCL_INPUT_PORT].enFormat;
        u16RLoc = (enFmt == E_MHAL_PIXEL_FRAME_BGRA8888)   ? 2
                  : (enFmt == E_MHAL_PIXEL_FRAME_ABGR8888) ? 1
                  : (enFmt == E_MHAL_PIXEL_FRAME_ARGB8888) ? 1
                                                           : 2;
        u16GLoc = (enFmt == E_MHAL_PIXEL_FRAME_BGRA8888)   ? 3
                  : (enFmt == E_MHAL_PIXEL_FRAME_ABGR8888) ? 2
                  : (enFmt == E_MHAL_PIXEL_FRAME_ARGB8888) ? 0
                                                           : 1;
        u16BLoc = (enFmt == E_MHAL_PIXEL_FRAME_BGRA8888)   ? 1
                  : (enFmt == E_MHAL_PIXEL_FRAME_ABGR8888) ? 0
                  : (enFmt == E_MHAL_PIXEL_FRAME_ARGB8888) ? 2
                                                           : 3;
    }
    else
    {
        _HAL_SCL_CHIP_SetRdmaCscY2REn(false, pstCtx, enRegMd);
    }

    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT4; enPortId++)
    {
        if (pstCtx->enOutMode & (1 << enPortId))
        {
            u32Reg = 0x121EAA + enPortId * 0x100;
            u16Val = bUvSwap << 3;
            u16Msk = 0x8;
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
        }
    }

    u32Reg = HAL_SCL_CHIP_RDMA_REG(pstCtx->enHalInMode, 0x04);
    HAL_SCL_UTILITY_W2BMsk(u32Reg, 0, 0x800, pstCtx, enRegMd);

    u32Reg = HAL_SCL_CHIP_RDMA_REG(pstCtx->enHalInMode, 0x04);
    u16Val = bYcSwap << 12;
    u16Msk = 0x1000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = HAL_SCL_CHIP_RDMA_REG(pstCtx->enHalInMode, 0x20);
    u16Val = u16IdxMd << 8;
    u16Msk = 0x300;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = HAL_SCL_CHIP_RDMA_REG(pstCtx->enHalInMode, 0x06);
    u16Val = u16RLoc << 8;
    u16Msk = 0x300;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = HAL_SCL_CHIP_RDMA_REG(pstCtx->enHalInMode, 0x06);
    u16Val = u16GLoc << 10;
    u16Msk = 0xC00;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = HAL_SCL_CHIP_RDMA_REG(pstCtx->enHalInMode, 0x06);
    u16Val = u16BLoc << 12;
    u16Msk = 0x3000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = HAL_SCL_CHIP_RDMA_REG(pstCtx->enHalInMode, 0x06);
    u16Val = b444 ? 0x8000 : 0;
    u16Msk = 0x8000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = HAL_SCL_CHIP_RDMA_REG(pstCtx->enHalInMode, 0x04);
    u16Val = b444 ? 0 : 0x300;
    u16Msk = 0x300;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = HAL_SCL_CHIP_RDMA_REG(pstCtx->enHalInMode, 0x04);
    u16Val = b420 << 4;
    u16Msk = 0x10;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = HAL_SCL_CHIP_RDMA_REG(pstCtx->enHalInMode, 0x04);
    u16Val = b420 << 2;
    u16Msk = 0x4;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = HAL_SCL_CHIP_RDMA_REG(pstCtx->enHalInMode, 0x04);
    enFmt = pstCtx->astDma[E_MHAL_SCL_INPUT_PORT].enFormat;
    u16Val = HAL_SCL_CHIP_IS_YUYV(enFmt) ? 0x80 : 0;
    u16Msk = 0x80;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = HAL_SCL_CHIP_RDMA_REG(pstCtx->enHalInMode, 0x04);
    u16Val = (pstCtx->astDma[E_MHAL_SCL_INPUT_PORT].enFormat == E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_422) ? 0x20 : 0;
    u16Msk = 0x20;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = HAL_SCL_CHIP_RDMA_REG(pstCtx->enHalInMode, 0x04);
    u16Val = (pstCtx->astDma[E_MHAL_SCL_INPUT_PORT].enFormat == E_MHAL_PIXEL_FRAME_YUV422_PLANAR) ? 0x40 : 0;
    u16Msk = 0x40;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = HAL_SCL_CHIP_RDMA_REG(pstCtx->enHalInMode, 0x04);
    u16Val = (pstCtx->astDma[E_MHAL_SCL_INPUT_PORT].enFormat == E_MHAL_PIXEL_FRAME_YUV420_PLANAR) ? 0x8 : 0;
    u16Msk = 0x8;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static inline void _HAL_SCL_CHIP_SetWdmaCfg(MHalVpeDmaPort_e enPortId, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;
    MI_U16 u16Yuv420Md;
    MI_U16 u16DataMd;
    MI_U16 u16W422Packet;
    MI_U16 u16RLoc;
    MI_U16 u16GLoc;
    MI_U16 u16BLoc;
    MI_U16 u16AlphaVal = 0;
    MI_U16 u16ArgbMd;
    MI_U16 u16Yuv444Md;
    MI_BOOL bUvSwap;
    MI_BOOL bYcSwap;
    MI_BOOL bY2RModeEn;
    MI_BOOL bY2REn;
    MI_U8 u8PaddingV;
    MI_U8 u8PaddingY;
    MI_U8 u8PaddingU;
    MHalPixelFormat_e enFmt = pstCtx->astDma[enPortId].enFormat;

    bUvSwap = (enFmt == E_MHAL_PIXEL_FRAME_YUV422_YVYU || enFmt == E_MHAL_PIXEL_FRAME_YUV422_VYUY
               || enFmt == E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21);
    bYcSwap = (enFmt == E_MHAL_PIXEL_FRAME_YUV422_UYVY || enFmt == E_MHAL_PIXEL_FRAME_YUV422_VYUY);
    u16Yuv420Md = HAL_SCL_CHIP_IS_420(enFmt) ? 1 : 0;
    u16DataMd = (enFmt == E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_422) ? 0x20
                : (enFmt == E_MHAL_PIXEL_FRAME_YUV422_PLANAR)    ? 0x40
                : (enFmt == E_MHAL_PIXEL_FRAME_YUV420_PLANAR)    ? 0x10
                                                                 : 0;
    if (HAL_SCL_CHIP_IS_ARGB(enFmt))
    {
        u16RLoc = (enFmt == E_MHAL_PIXEL_FRAME_BGRA8888) ? 2 : 1;
        u16GLoc = (enFmt == E_MHAL_PIXEL_FRAME_BGRA8888) ? 3 : (enFmt == E_MHAL_PIXEL_FRAME_ABGR8888) ? 2 : 0;
        u16BLoc = (enFmt == E_MHAL_PIXEL_FRAME_BGRA8888) ? 1 : (enFmt == E_MHAL_PIXEL_FRAME_ABGR8888) ? 0 : 2;
        u16ArgbMd = 0x8000;
        u16Yuv444Md = 0x4000;
        u16W422Packet = 0;
        bY2RModeEn = false;
        bY2REn = true;
        u8PaddingV = 0;
        u8PaddingY = 0;
        u8PaddingU = 0;
    }
    else
    {
        u16RLoc = 0;
        u16GLoc = 0;
        u16BLoc = 0;
        u16ArgbMd = 0;
        u16Yuv444Md = g_bLimitRangeEn ? 0x4000 : 0;
        u16W422Packet = HAL_SCL_CHIP_IS_YUYV(enFmt) ? 0x80 : 0;
        bY2RModeEn = g_bLimitRangeEn;
        bY2REn = g_bLimitRangeEn;
        u8PaddingV = 0x80;
        u8PaddingY = g_bLimitRangeEn ? 0x10 : 0;
        u8PaddingU = 0x80;
    }

    _HAL_SCL_CHIP_SetAllWdmaCscY2RModeEn(bY2RModeEn, pstCtx, enRegMd);

    u32Reg = 0x1227A0 + enPortId * 0x100;
    u16Val = bY2REn ? 0x1 : 0;
    u16Msk = 0x1;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x122704 + enPortId * 0x100;
    u16Val = u16Yuv420Md << 3;
    u16Msk = 0x8;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = 0x4 | bUvSwap | (bYcSwap << 1);
    u16Msk = 0x7;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = u16W422Packet;
    u16Msk = 0x80;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = u16DataMd;
    u16Msk = 0x20;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Msk = 0x40;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Msk = 0x10;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x122706 + enPortId * 0x100;
    u16Val = u16RLoc << 8;
    u16Msk = 0x300;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = u16GLoc << 10;
    u16Msk = 0xC00;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = u16BLoc << 12;
    u16Msk = 0x3000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = u16AlphaVal;
    u16Msk = 0xFF;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x122704 + enPortId * 0x100;
    u16Val = u16Yuv444Md;
    u16Msk = 0x4000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x122706 + enPortId * 0x100;
    u16Val = u16ArgbMd;
    u16Msk = 0x8000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x12279C + enPortId * 0x100;
    u16Val = u8PaddingV;
    u16Msk = 0xFF;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = u8PaddingY << 8;
    u16Msk = 0xFF00;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x12279E + enPortId * 0x100;
    u16Val = u8PaddingU;
    u16Msk = 0xFF;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static inline void _HAL_SCL_CHIP_SetDecompressEn(MI_BOOL bEn, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg = HAL_SCL_CHIP_RDMA_REG(pstCtx->enHalInMode, 0xC0);
    MI_U16 u16Val = bEn ? 0x8000 : 0;
    MI_U16 u16Msk = 0x8000;

    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static inline void _HAL_SCL_CHIP_SetCompressEn(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg = 0x1227C0 + enPortId * 0x100;
    MI_U16 u16Val = bEn ? 0x8000 : 0;
    MI_U16 u16Msk = 0x8000;

    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static inline void _HAL_SCL_CHIP_SetOutputMatchline(MHalVpeDmaPort_e enPortId, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;

    u32Reg = 0x1210E0;
    u16Val = 1 << enPortId;
    u16Msk = 0xFF;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x122784 + enPortId * 0x100;
    u16Val = pstCtx->astDma[enPortId].u16MatchLine;
    u16Msk = 0xFFFF;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static inline void _HAL_SCL_CHIP_SetIfcEn(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;

    u32Reg = 0x1227D6 + enPortId * 0x100;
    u16Val = bEn ? 0x1 : 0;
    u16Msk = 0x1;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x125D06;
    u16Val = bEn ? (0x11 << enPortId) : 0;
    u16Msk = 0xFFFF;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static inline void _HAL_SCL_CHIP_SetIfcSize(MHalVpeDmaPort_e enPortId, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;
    MI_U32 u32RegOffset = enPortId * 0x8;
    MI_U16 u16W;
    MI_U16 u16H;

    u32Reg = 0x1227D4 + enPortId * 0x100;
    u16Val = pstCtx->astSize[enPortId].u16Height;
    u16Msk = 0xFFFF;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16W = HAL_SCL_CHIP_ALIGN_UP(pstCtx->astSize[enPortId].u16Width, 128);
    u16H = HAL_SCL_CHIP_ALIGN_UP(pstCtx->astSize[enPortId].u16Height,
                                 HAL_SCL_CHIP_IFC_H_ALIGN(pstCtx->astDma[enPortId].enFormat));

    u32Reg = 0x125D10 + u32RegOffset;
    u16Val = u16W;
    u16Msk = 0xFFF;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x125D12 + u32RegOffset;
    u16Val = u16H;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x125D30 + u32RegOffset;
    u16Val = u16W / 2;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x125D32 + u32RegOffset;
    u16Val = (pstCtx->astDma[enPortId].enFormat == E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420) ? u16H / 2 : u16H;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static inline void _HAL_SCL_CHIP_SetCrc(MHalVpeDmaPort_e enPortId, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;
    MI_U16 u16Plane;
    MI_U32 u32CrcVal;
    MI_U32 u32CrcInfoSel;

    if (pstCtx->astDma[enPortId].enCrc == E_MHAL_VPE_SCL_CRC_NONE)
    {
        u32CrcVal = 0;
        u32CrcInfoSel = 0;
    }
    else if (pstCtx->astDma[enPortId].enCrc == E_MHAL_VPE_SCL_CRC_FRM_LAST)
    {
        u32CrcVal = (enPortId == E_MHAL_SCL_INPUT_PORT) ? 0x11 : 0x10;
        u32CrcInfoSel = 1;
    }
    else if (pstCtx->astDma[enPortId].enCrc == E_MHAL_VPE_SCL_CRC_AFTER_FRM)
    {
        u32CrcVal = (enPortId == E_MHAL_SCL_INPUT_PORT) ? 0x11 : 0x10;
        u32CrcInfoSel = 2;
    }
    else
    {
        u32CrcVal = 0x10;
        u32CrcInfoSel = 3;
    }

    for (u16Plane = 0; u16Plane < pstCtx->au16Plane[enPortId]; u16Plane++)
    {
        u32Reg = HAL_SCL_CHIP_DMA_REG(enPortId, pstCtx->enHalInMode, u16Plane, 0x18);
        u16Val = u32CrcVal << 8;
        u16Msk = 0x3F00;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        u32Reg = HAL_SCL_CHIP_DMA_REG(enPortId, pstCtx->enHalInMode, u16Plane, 0x28);
        u16Val = u32CrcInfoSel;
        u16Msk = 0x3;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
    }
}

static inline void _HAL_SCL_CHIP_SetSize(MHalVpeDmaPort_e enPortId, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U16 u16W = pstCtx->astSize[enPortId].u16Width;
    MI_U16 u16H = pstCtx->astSize[enPortId].u16Height;
    MI_U16 u16X = pstCtx->astSize[enPortId].u16HStart;
    MI_U16 u16Val;
    MI_U16 u16Msk;
    MI_U32 u32RegW;
    MI_U32 u32RegH;
    MI_U32 u32RegPix;
    MI_U32 u32RegX;
    MI_U32 u32RegWMsk = 0x1FFF;
    MI_U32 u32RegHMsk = 0xFFFF;
    MI_U32 u32RegPixMsk = 0xFFFF;
    MI_U16 u16Pix;
    MI_U16 u16FinalW;
    MI_U16 u16FinalH;
    MI_U16 u16DivW = 0;
    MI_U16 u16DivH = 0;
    MI_U16 u16Plane;

    if (enPortId != E_MHAL_SCL_INPUT_PORT)
    {
        u32RegX = HAL_SCL_CHIP_WDMA_DMA_REG(enPortId, 0, 0x2E);
        u16Val = pstCtx->astSize[enPortId].bByteWriteEn ? 0x80 : 0;
        u16Msk = 0x80;
        HAL_SCL_UTILITY_W2BMsk(u32RegX, u16Val, u16Msk, pstCtx, enRegMd);

        u16Val = u16X;
        u16Msk = 0x1F;
        HAL_SCL_UTILITY_W2BMsk(u32RegX, u16Val, u16Msk, pstCtx, enRegMd);
    }

    for (u16Plane = 0; u16Plane < pstCtx->au16Plane[enPortId]; u16Plane++)
    {
        MHalPixelFormat_e enFmt = pstCtx->astDma[enPortId].enFormat;

        _HAL_SCL_CHIP_Get128BitsDiv(enFmt, u16Plane, &u16DivW, &u16DivH);
        if (u16DivW == 0 || u16DivH == 0)
        {
            HAL_SCL_ERR("[%s @ %d] u16DivW or u16DivH is 0\n", __FUNCTION__, 1546, u16DivW, u16DivH);
            return;
        }

        enFmt = pstCtx->astDma[enPortId].enFormat;
        if (pstCtx->astDma[enPortId].enCompress == E_MHAL_COMPRESS_MODE_TO_6BIT)
        {
            u16FinalW = (u16W + u16DivW * 4 - 1) / (u16DivW * 4) * 3;
        }
        else
        {
            u16FinalW = HAL_SCL_CHIP_ALIGN_UP(u16X + u16W, HAL_SCL_CHIP_W_ALIGN(enFmt)) / u16DivW;
        }

        if (pstCtx->astDma[enPortId].enCompress == E_MHAL_COMPRESS_MODE_IFC)
        {
            u16FinalH = (HAL_SCL_CHIP_ALIGN_UP(u16H, HAL_SCL_CHIP_IFC_H_ALIGN(enFmt)) + u16DivH - 1) / u16DivH;
        }
        else
        {
            u16FinalH = (u16H + u16DivH - 1) / u16DivH;
        }

        if (HAL_SCL_CHIP_IS_PLANAR(enFmt) && (u16Plane == 1 || u16Plane == 2))
        {
            u16Pix = u16W / 2;
        }
        else
        {
            u16Pix = u16W;
        }

        u32RegW = HAL_SCL_CHIP_DMA_REG(enPortId, pstCtx->enHalInMode, u16Plane, 0x04);
        u32RegH = HAL_SCL_CHIP_DMA_REG(enPortId, pstCtx->enHalInMode, u16Plane, 0x06);
        u32RegPix = HAL_SCL_CHIP_DMA_REG(enPortId, pstCtx->enHalInMode, u16Plane, 0x0A);
        HAL_SCL_UTILITY_W2BMsk(u32RegW, u16FinalW, u32RegWMsk, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(u32RegH, u16FinalH, u32RegHMsk, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(u32RegPix, u16Pix, u32RegPixMsk, pstCtx, enRegMd);
    }

    if (pstCtx->astDma[enPortId].enCompress == E_MHAL_COMPRESS_MODE_IFC)
    {
        _HAL_SCL_CHIP_SetIfcSize(enPortId, pstCtx, enRegMd);
    }
}

static inline void _HAL_SCL_CHIP_SetHvspMode(MHalVpeDmaPort_e enPortId, HAL_SCL_CHIP_HvspColorType_e enColor, HAL_SCL_CHIP_HvspSramDumpType_e enType, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    HAL_SCL_COMMON_SetSizeConfig_t *pstSize = &pstCtx->astHalSizeCfg[enPortId];
    MI_U32 u32RegMd = 0x121E16 + enPortId * 0x100;
    MI_U32 u32RegEn = 0x121E16 + enPortId * 0x100;
    MI_U32 u32RegSel = 0x121E16 + enPortId * 0x100;
    MI_U16 u16ValMd;
    MI_U16 u16ValEn;
    MI_U16 u16ValSel = 0;
    MI_U16 u16MskMd;
    MI_U16 u16MskEn;
    MI_U16 u16MskSel;

    if (enColor == E_HAL_SCL_CHIP_HVSP_COLOR_Y && enType == E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_H)
    {
        u16MskMd = 0x1;
        u16ValMd = pstSize->bHvspHEn ? 0x1 : 0;
        u16MskEn = 0x40;
        u16ValEn = pstSize->bHvspHBicubicEn ? 0x40 : 0;
        u16MskSel = 0x80;
    }
    else if (enColor == E_HAL_SCL_CHIP_HVSP_COLOR_Y && enType == E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_V)
    {
        u16MskMd = 0x100;
        u16ValMd = pstSize->bHvspVEn ? 0x100 : 0;
        u16MskEn = 0x4000;
        u16ValEn = pstSize->bHvspVBicubicEn ? 0x4000 : 0;
        u16MskSel = 0x8000;
    }
    else if (enColor != E_HAL_SCL_CHIP_HVSP_COLOR_Y && enType == E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_H)
    {
        u16MskMd = 0xE;
        u16ValMd = pstSize->bHvspHEn ? 0x2 : 0;
        u16MskEn = 0x10;
        u16ValEn = 0;
        u16MskSel = 0x20;
    }
    else
    {
        u16MskMd = 0x600;
        u16ValMd = pstSize->bHvspVEn ? 0x200 : 0;
        u16MskEn = 0x1000;
        u16ValEn = 0;
        u16MskSel = 0x2000;
    }

    HAL_SCL_UTILITY_W2BMsk(u32RegMd, u16ValMd, u16MskMd, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(u32RegEn, u16ValEn, u16MskEn, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(u32RegSel, u16ValSel, u16MskSel, pstCtx, enRegMd);
}

static inline void _HAL_SCL_CHIP_SetHvspFactor(MHalVpeDmaPort_e enPortId, HAL_SCL_CHIP_HvspSramDumpType_e enType, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32RegFac_L;
    MI_U16 u16MskFac_L = 0xFFFF;
    MI_U32 u32RegFac_H;
    MI_U16 u16MskFac_H = 0xFF;
    MI_U32 u32RegIni_L;
    MI_U16 u16MskIni_L = 0xFFFF;
    MI_U32 u32RegIni_H;
    MI_U16 u16MskIni_H = 0xFF;
    MI_U32 u32Ratio;
    MI_U32 u32IniFac;

    if (enType == E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_H)
    {
        u32RegFac_L = 0x121E0E + enPortId * 0x100;
        u32RegFac_H = 0x121E10 + enPortId * 0x100;
        u32RegIni_L = 0x121E02 + enPortId * 0x100;
        u32RegIni_H = 0x121E04 + enPortId * 0x100;
        u32Ratio = pstCtx->astHalSizeCfg[enPortId].u32HvspHRatio;
    }
    else
    {
        u32RegFac_L = 0x121E12 + enPortId * 0x100;
        u32RegFac_H = 0x121E14 + enPortId * 0x100;
        u32RegIni_L = 0x121E06 + enPortId * 0x100;
        u32RegIni_H = 0x121E08 + enPortId * 0x100;
        u32Ratio = pstCtx->astHalSizeCfg[enPortId].u32HvspVRatio;
    }
    u32IniFac = (u32Ratio > HAL_SCL_CHIP_RATIO_1X) ? (u32Ratio / 2 - HAL_SCL_CHIP_RATIO_1X / 2) : 0;

    HAL_SCL_UTILITY_W2BMsk(u32RegFac_L, u32Ratio & 0xFFFF, u16MskFac_L, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(u32RegFac_H, u32Ratio >> 16, u16MskFac_H, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(u32RegIni_L, u32IniFac & 0xFFFF, u16MskIni_L, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(u32RegIni_H, u32IniFac >> 16, u16MskIni_H, pstCtx, enRegMd);
}

static inline void _HAL_SCL_CHIP_SetCropCfg(MHalVpeDmaPort_e enPortId, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;

    u32Reg = 0x121520 + enPortId * 0x100;
    u16Val = pstCtx->astPreCrop[enPortId].stCropInfo.bCropEn ? 0x1 : 0;
    u16Msk = 0x1;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121522 + enPortId * 0x100;
    u16Val = pstCtx->astSize[E_MHAL_SCL_INPUT_PORT].u16Width;
    u16Msk = 0xFFFF;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121524 + enPortId * 0x100;
    u16Val = pstCtx->astSize[E_MHAL_SCL_INPUT_PORT].u16Height;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121526 + enPortId * 0x100;
    u16Val = pstCtx->astPreCrop[enPortId].stCropInfo.stCropWin.u16X;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121528 + enPortId * 0x100;
    u16Val = pstCtx->astPreCrop[enPortId].stCropInfo.stCropWin.u16Width;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x12152A + enPortId * 0x100;
    u16Val = pstCtx->astPreCrop[enPortId].stCropInfo.stCropWin.u16Y;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x12152C + enPortId * 0x100;
    u16Val = pstCtx->astPreCrop[enPortId].stCropInfo.stCropWin.u16Height;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static inline void _HAL_SCL_CHIP_SetDdaCfg(MHalVpeDmaPort_e enPortId, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;
    MI_U16 u16DdaInW = pstCtx->astHalSizeCfg[enPortId].u16DdaInW;
    MI_U16 u16DdaInH = pstCtx->astHalSizeCfg[enPortId].u16DdaInH;
    MI_U16 u16DdaOutW = pstCtx->astHalSizeCfg[enPortId].u16DdaOutW;
    MI_U16 u16DdaOutH = pstCtx->astHalSizeCfg[enPortId].u16DdaOutH;

    u32Reg = 0x121EC0 + enPortId * 0x100;
    u16Val = (u16DdaInW != u16DdaOutW) ? 0x8000 : 0;
    u16Msk = 0x8000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = ((MI_U64)u16DdaOutW * 4096 + u16DdaInW - 1) / (MI_U64)u16DdaInW;
    u16Msk = 0x1FFF;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121EC2 + enPortId * 0x100;
    u16Val = (u16DdaInH != u16DdaOutH) ? 0x8000 : 0;
    u16Msk = 0x8000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = ((MI_U64)u16DdaOutH * 4096 + u16DdaInH - 1) / (MI_U64)u16DdaInH;
    u16Msk = 0x1FFF;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121EC4 + enPortId * 0x100;
    u16Msk = 0xFFFF;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16DdaInW, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121EC6 + enPortId * 0x100;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16DdaInH, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121EC8 + enPortId * 0x100;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16DdaOutW, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121ECA + enPortId * 0x100;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16DdaOutH, u16Msk, pstCtx, enRegMd);
}

static inline void _HAL_SCL_CHIP_SetHvspCfg(MHalVpeDmaPort_e enPortId, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    HAL_SCL_COMMON_SetSizeConfig_t *pstSize = &pstCtx->astHalSizeCfg[enPortId];
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;

    u32Reg = 0x121E10 + enPortId * 0x100;
    u16Val = pstSize->bHvspHEn ? 0x100 : 0;
    u16Msk = 0x100;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121E14 + enPortId * 0x100;
    u16Val = pstSize->bHvspVEn ? 0x100 : 0;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    _HAL_SCL_CHIP_SetHvspMode(enPortId, E_HAL_SCL_CHIP_HVSP_COLOR_Y, E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_H, pstCtx, enRegMd);
    _HAL_SCL_CHIP_SetHvspMode(enPortId, E_HAL_SCL_CHIP_HVSP_COLOR_C, E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_H, pstCtx, enRegMd);
    _HAL_SCL_CHIP_SetHvspMode(enPortId, E_HAL_SCL_CHIP_HVSP_COLOR_Y, E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_V, pstCtx, enRegMd);
    _HAL_SCL_CHIP_SetHvspMode(enPortId, E_HAL_SCL_CHIP_HVSP_COLOR_C, E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_V, pstCtx, enRegMd);

    u32Reg = 0x121E18 + enPortId * 0x100;
    u16Val = pstSize->bHvspHEn ? 0x200 : 0;
    u16Msk = 0x200;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = pstSize->bHvspHEn ? 0x100 : 0;
    u16Msk = 0x100;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = pstSize->bHvspVEn ? 0x800 : 0;
    u16Msk = 0x800;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = pstSize->bHvspVEn ? 0x400 : 0;
    u16Msk = 0x400;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121E1E + enPortId * 0x100;
    u16Val = pstSize->bHvspHFixedTblEn ? 0x80 : 0;
    u16Msk = 0x80;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = pstSize->bHvspHFixedTblEn ? (pstSize->u8HvspHFixedTblId << 4) : 0;
    u16Msk = 0x70;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = pstSize->bHvspVFixedTblEn ? 0x8000 : 0;
    u16Msk = 0x8000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = pstSize->bHvspVFixedTblEn ? (pstSize->u8HvspVFixedTblId << 12) : 0;
    u16Msk = 0x7000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    _HAL_SCL_CHIP_SetHvspFactor(enPortId, E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_H, pstCtx, enRegMd);
    _HAL_SCL_CHIP_SetHvspFactor(enPortId, E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_V, pstCtx, enRegMd);

    u32Reg = 0x121E10 + enPortId * 0x100;
    u16Val = pstSize->bHvspBypassEn ? 0x8000 : 0;
    u16Msk = 0x8000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121E16 + enPortId * 0x100;
    u16Val = pstSize->bLineBufMd ? 0x800 : 0;
    u16Msk = 0x800;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121E40 + enPortId * 0x100;
    u16Val = pstSize->u16DdaOutW;
    u16Msk = 0xFFFF;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121E42 + enPortId * 0x100;
    u16Val = pstSize->u16DdaOutH;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121E44 + enPortId * 0x100;
    u16Val = pstCtx->astSize[enPortId].u16Width;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = 0x121E46 + enPortId * 0x100;
    u16Val = pstCtx->astSize[enPortId].u16Height;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static inline void _HAL_SCL_CHIP_SetBufCfg(MHalVpeDmaPort_e enPortId, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U16 u16Plane;
    MI_U32 u32RegAdr0_L;
    MI_U16 u16MskAdr0_L = 0xFFFF;
    MI_U32 u32RegAdr0_H;
    MI_U16 u16MskAdr0_H = 0xFFFF;
    MI_U32 u32RegAdr1_L;
    MI_U16 u16MskAdr1_L = 0xFFFF;
    MI_U32 u32RegAdr1_H;
    MI_U16 u16MskAdr1_H = 0xFFFF;
    MI_U32 u32ValAddr;
    MI_U32 u32RegPitch;
    MI_U16 u16ValPitch;
    MI_U16 u16MskPitch = 0x7FFF;
    MI_U16 u16DivW = 0;
    MI_U16 u16DivH = 0;

    for (u16Plane = 0; u16Plane < pstCtx->au16Plane[enPortId]; u16Plane++)
    {
        u32RegAdr0_L = HAL_SCL_CHIP_DMA_REG(enPortId, pstCtx->enHalInMode, u16Plane, 0x0C);
        u32RegAdr0_H = HAL_SCL_CHIP_DMA_REG(enPortId, pstCtx->enHalInMode, u16Plane, 0x0E);
        u32RegAdr1_L = HAL_SCL_CHIP_DMA_REG(enPortId, pstCtx->enHalInMode, u16Plane, 0x10);
        u32RegAdr1_H = HAL_SCL_CHIP_DMA_REG(enPortId, pstCtx->enHalInMode, u16Plane, 0x12);
        u32RegPitch = HAL_SCL_CHIP_DMA_REG(enPortId, pstCtx->enHalInMode, u16Plane, 0x08);

        if (pstCtx->astDma[enPortId].enCompress == E_MHAL_COMPRESS_MODE_IFC)
        {
            if (u16Plane == 0)
            {
                u32ValAddr = pstCtx->astBuf[enPortId].stBufferInfo.u64PhyAddr[0] >> 4;
            }
            else if (u16Plane == 1)
            {
                u32ValAddr = pstCtx->astBuf[enPortId].stBufferInfo.u64PhyAddr[1] >> 4;
            }
            else if (u16Plane == 2)
            {
                u32ValAddr = pstCtx->astBuf[enPortId].stBufferInfo.u64HeaderBaseAddr[0] >> 4;
            }
            else
            {
                u32ValAddr = pstCtx->astBuf[enPortId].stBufferInfo.u64HeaderBaseAddr[1] >> 4;
            }
            u16ValPitch = 0;
        }
        else
        {
            u32ValAddr = pstCtx->astBuf[enPortId].stBufferInfo.u64PhyAddr[u16Plane] >> 4;
            _HAL_SCL_CHIP_Get128BitsDiv(pstCtx->astDma[enPortId].enFormat, u16Plane, &u16DivW, &u16DivH);
            if (u16DivW == 0 || u16DivH == 0)
            {
                HAL_SCL_ERR("[%s @ %d] u16DivW or u16DivH is 0\n", __FUNCTION__, 1971, u16DivW, u16DivH);
                return;
            }
            u16ValPitch = pstCtx->astLineOffset[enPortId].u16Val[u16Plane] / u16DivW;
        }

        HAL_SCL_UTILITY_W2BMsk(u32RegAdr0_L, u32ValAddr & 0xFFFF, u16MskAdr0_L, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(u32RegAdr0_H, u32ValAddr >> 16, u16MskAdr0_H, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(u32RegAdr1_L, u32ValAddr & 0xFFFF, u16MskAdr1_L, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(u32RegAdr1_H, u32ValAddr >> 16, u16MskAdr1_H, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(u32RegPitch, u16ValPitch, u16MskPitch, pstCtx, enRegMd);
    }
}

static void _HAL_SCL_CHIP_SetVencHandshakeCfg(MHalVpeDmaPort_e enPortId, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;
    MI_U16 u16Plane;
    MI_U16 u16DivW = 0;
    MI_U16 u16DivH = 0;
    MI_U64 u64MRingBufSize[4];
    MI_U64 u64MRingBufEnd[4];

    u32Reg = 0x121508 + enPortId * 0x100;
    u16Val = (pstCtx
              && (pstCtx->astDma[enPortId].enWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_DUAL
                  || pstCtx->astDma[enPortId].enWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING
                  || pstCtx->astDma[enPortId].enWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_MULTI_RING))
                 ? 0x8
                 : 0;
    u16Msk = 0xC;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    if (pstCtx
        && (pstCtx->astDma[enPortId].enWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_DUAL
            || pstCtx->astDma[enPortId].enWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING))
    {
        u16Val = (pstCtx->astDma[enPortId].enWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_DUAL) ? 0x10 : 0x20;
        u16Msk = 0x30;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        u32Reg = 0x12276E + enPortId * 0x100;
        u16Val = 0x100;
        u16Msk = 0x100;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        u16Val = (pstCtx->astBuf[enPortId].stBufferInfo.u16FrameIdx << 12) & 0xF000;
        u16Msk = 0xF000;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        for (u16Plane = 0; u16Plane < pstCtx->au16Plane[enPortId]; u16Plane++)
        {
            u32Reg = HAL_SCL_CHIP_WDMA_DMA_REG(enPortId, u16Plane, 0x26);
            _HAL_SCL_CHIP_Get128BitsDiv(pstCtx->astDma[enPortId].enFormat, u16Plane, &u16DivW, &u16DivH);
            if (u16DivW == 0 || u16DivH == 0)
            {
                HAL_SCL_ERR("[%s @ %d] u16DivW or u16DivH is 0\n", __FUNCTION__, 2036, u16DivW, u16DivH);
                return;
            }
            u16Val = pstCtx->astBuf[enPortId].stBufferInfo.u16RingBufHeight / u16DivH - 1;
            u16Msk = 0xFFFF;
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
        }
    }
    else
    {
        HAL_SCL_UTILITY_W2BMsk(u32Reg, 0, 0x30, pstCtx, enRegMd);
    }

    if (pstCtx && pstCtx->astDma[enPortId].enWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_MULTI_RING)
    {
        MHalVideoBufferInfo_t *pstBuf = &pstCtx->astBuf[enPortId].stBufferInfo;

        u32Reg = 0x12276E + enPortId * 0x100;
        u16Val = 0x100;
        u16Msk = 0x100;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        u16Val = (pstBuf->u16FrameIdx << 4) & 0xF000;
        u16Msk = 0xF000;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        u32Reg = 0x1227D8 + enPortId * 0x100;
        u16Val = pstBuf->u16FrameIdx & 0xFF;
        u16Msk = 0xFF;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        u16Val = (pstBuf->u16ChnIdx << 8) & 0xFF00;
        u16Msk = 0xFF00;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        if (pstCtx->astDma[enPortId].enCompress == E_MHAL_COMPRESS_MODE_IFC)
        {
            u64MRingBufSize[0] = pstBuf->u64PhyEndAddr[0] - pstBuf->u64PhyAddr[0];
            u64MRingBufEnd[0] = pstBuf->u64PhyEndAddr[0] - 1;
            u64MRingBufSize[1] = pstBuf->u64PhyEndAddr[1] - pstBuf->u64PhyAddr[1];
            u64MRingBufEnd[1] = pstBuf->u64PhyEndAddr[1] - 1;
            u64MRingBufSize[2] = pstBuf->u64HeaderSize[0];
            u64MRingBufEnd[2] = pstBuf->u64HeaderBaseAddr[0] + pstBuf->u64HeaderSize[0] - 1;
            u64MRingBufSize[3] = pstBuf->u64HeaderSize[1];
            u64MRingBufEnd[3] = pstBuf->u64HeaderBaseAddr[1] + pstBuf->u64HeaderSize[1] - 1;
        }
        else
        {
            for (u16Plane = 0; u16Plane < pstCtx->au16Plane[enPortId]; u16Plane++)
            {
                u64MRingBufSize[u16Plane] = pstBuf->u64PhyEndAddr[u16Plane] - pstBuf->u64PhyAddr[u16Plane];
                u64MRingBufEnd[u16Plane] = pstBuf->u64PhyEndAddr[u16Plane] - 1;
            }
        }

        for (u16Plane = 0; u16Plane < pstCtx->au16Plane[enPortId]; u16Plane++)
        {
            u32Reg = HAL_SCL_CHIP_WDMA_DMA_REG(enPortId, u16Plane, 0x00);
            HAL_SCL_UTILITY_W2BMsk(u32Reg, 0x8000, 0x8000, pstCtx, enRegMd);

            u32Reg = HAL_SCL_CHIP_WDMA_DMA_REG(enPortId, u16Plane, 0x32);
            HAL_SCL_UTILITY_W2BMsk(u32Reg, 0x8000, 0x8000, pstCtx, enRegMd);

            u32Reg = HAL_SCL_CHIP_WDMA_DMA_REG(enPortId, u16Plane, 0x34);
            HAL_SCL_UTILITY_W2BMsk(u32Reg, 0, 0xFFFF, pstCtx, enRegMd);

            u32Reg = HAL_SCL_CHIP_WDMA_DMA_REG(enPortId, u16Plane, 0x36);
            HAL_SCL_UTILITY_W2BMsk(u32Reg, 0, 0xFF, pstCtx, enRegMd);

            u32Reg = HAL_SCL_CHIP_WDMA_DMA_REG(enPortId, u16Plane, 0x30);
            u16Val = u64MRingBufSize[u16Plane] >> 4;
            u16Msk = 0xFFFF;
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

            u32Reg = HAL_SCL_CHIP_WDMA_DMA_REG(enPortId, u16Plane, 0x32);
            u16Val = u64MRingBufSize[u16Plane] >> 20;
            u16Msk = 0xFF;
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

            u32Reg = HAL_SCL_CHIP_WDMA_DMA_REG(enPortId, u16Plane, 0x38);
            u16Val = u64MRingBufEnd[u16Plane] >> 4;
            u16Msk = 0xFFFF;
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

            u32Reg = HAL_SCL_CHIP_WDMA_DMA_REG(enPortId, u16Plane, 0x3A);
            u16Val = u64MRingBufEnd[u16Plane] >> 20;
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
        }
    }
    else
    {
        for (u16Plane = 0; u16Plane < 4; u16Plane++)
        {
            u32Reg = HAL_SCL_CHIP_WDMA_DMA_REG(enPortId, u16Plane, 0x00);
            HAL_SCL_UTILITY_W2BMsk(u32Reg, 0, 0x8000, pstCtx, enRegMd);

            u32Reg = HAL_SCL_CHIP_WDMA_DMA_REG(enPortId, u16Plane, 0x32);
            HAL_SCL_UTILITY_W2BMsk(u32Reg, 0, 0x8000, pstCtx, enRegMd);
        }
    }
}

static void _HAL_SCL_CHIP_SetJpeHandshakeCfg(MHalVpeDmaPort_e enPortId, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg = 0x121506 + enPortId * 0x100;
    MI_U16 u16Val;
    MI_U16 u16Msk;
    MI_U16 u16Plane;
    MI_U16 u16DivW = 0;
    MI_U16 u16DivH = 0;
    MI_U16 u16RingH;

    if (pstCtx
        && (pstCtx->astDma[enPortId].enWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_IMI
            || pstCtx->astDma[enPortId].enWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_EMI
            || pstCtx->astDma[enPortId].enWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI))
    {
        u16Val = 0x4 << pstCtx->astDma[enPortId].enEncDevNum;
        u16Msk = 0xC;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        u16Val = 0x10;
        u16Msk = 0x10;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        u16Val = (pstCtx->astDma[enPortId].enWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_IMI) ? 0x40 : 0;
        u16Msk = 0x40;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        u32Reg = 0x12276E + enPortId * 0x100;
        u16Val = 0x100;
        u16Msk = 0x100;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        u16Val = (pstCtx->astBuf[enPortId].stBufferInfo.u16FrameIdx << 12) & 0xF000;
        u16Msk = 0xF000;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        u16RingH = pstCtx->astBuf[enPortId].stBufferInfo.u16RingBufHeight
                       ? pstCtx->astBuf[enPortId].stBufferInfo.u16RingBufHeight
                       : HAL_SCL_CHIP_DEFAULT_RING_H;
        for (u16Plane = 0; u16Plane < pstCtx->au16Plane[enPortId]; u16Plane++)
        {
            u32Reg = HAL_SCL_CHIP_WDMA_DMA_REG(enPortId, u16Plane, 0x26);
            _HAL_SCL_CHIP_Get128BitsDiv(pstCtx->astDma[enPortId].enFormat, u16Plane, &u16DivW, &u16DivH);
            if (u16DivW == 0 || u16DivH == 0)
            {
                HAL_SCL_ERR("[%s @ %d] u16DivW or u16DivH is 0\n", __FUNCTION__, 2198, u16DivW, u16DivH);
                return;
            }
            u16Val = u16RingH / u16DivH - 1;
            u16Msk = 0xFFFF;
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
        }
    }
    else
    {
        HAL_SCL_UTILITY_W2BMsk(u32Reg, 0, 0xC, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(u32Reg, 0, 0x10, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(u32Reg, 0, 0x40, pstCtx, enRegMd);
    }
}

static void _HAL_SCL_CHIP_SetRingBufMode(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32RegBuf;
    MI_U16 u16ValBuf;
    MI_U16 u16MskBuf;
    MI_U32 u32RegExt;
    MI_U16 u16ValExt;
    MI_U16 u16MskExt;
    MI_U16 u16Plane;

    for (u16Plane = 0; u16Plane < pstCtx->au16Plane[enPortId]; u16Plane++)
    {
        u32RegBuf = HAL_SCL_CHIP_DMA_REG(enPortId, pstCtx->enHalInMode, u16Plane, 0x28);
        u16ValBuf = bEn ? 0x10 : 0;
        u16MskBuf = 0x30;
        u32RegExt = u32RegBuf;
        u16ValExt = bEn ? 0x40 : 0;
        u16MskExt = 0xC0;
        HAL_SCL_UTILITY_W2BMsk(u32RegBuf, u16ValBuf, u16MskBuf, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(u32RegExt, u16ValExt, u16MskExt, pstCtx, enRegMd);
    }
}

static inline void _HAL_SCL_CHIP_SetRingEn(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg = 0x122704 + enPortId * 0x100;
    MI_U16 u16Val = bEn ? 0x100 : 0;
    MI_U16 u16Msk = 0x100;

    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static inline void _HAL_SCL_CHIP_SetHandshakeCfg(MHalVpeDmaPort_e enPortId, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    if (enPortId == E_MHAL_SCL_INPUT_PORT)
    {
        return;
    }

    switch (pstCtx->astDma[enPortId].enWdmaType)
    {
        case E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_DUAL:
        case E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING:
        case E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_IMI:
        case E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_EMI:
        case E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI:
            _HAL_SCL_CHIP_SetRingBufMode(enPortId, true, pstCtx, enRegMd);
            break;
        default:
            _HAL_SCL_CHIP_SetRingBufMode(enPortId, false, pstCtx, enRegMd);
            break;
    }

    if (pstCtx->astDma[enPortId].enWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_IMI
        || pstCtx->astDma[enPortId].enWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI)
    {
        _HAL_SCL_CHIP_SetRingEn(enPortId, true, pstCtx, enRegMd);
    }
    else
    {
        _HAL_SCL_CHIP_SetRingEn(enPortId, false, pstCtx, enRegMd);
    }

    _HAL_SCL_CHIP_SetVencHandshakeCfg(enPortId, pstCtx, enRegMd);
    _HAL_SCL_CHIP_SetJpeHandshakeCfg(enPortId, pstCtx, enRegMd);
}

static inline void _HAL_SCL_CHIP_SetReqNumCfg(MHalVpeDmaPort_e enPortId, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32ReqLen1 = 5;
    MI_U32 u32ReqLen2 = 5;
    MI_U32 u32ReqTh1 = 0x20;
    MI_U32 u32ReqTh2 = 0x20;
    MI_U32 u32ReqMax1 = 0x20;
    MI_U32 u32ReqMax2 = 0x20;
    MI_U32 u32ReqQos1 = 0x20;
    MI_U32 u32ReqQos2 = 0x20;
    MI_U16 u16Plane;
    MI_U32 u32RegLen;
    MI_U16 u16ValLen;
    MI_U16 u16MskLen = 0x7000;
    MI_U16 u16SftLen = 12;
    MI_U32 u32RegTh;
    MI_U16 u16ValTh;
    MI_U16 u16MskTh = 0x1FF;
    MI_U16 u16SftTh = 0;
    MI_U32 u32RegMax;
    MI_U16 u16ValMax;
    MI_U16 u16MskMax = 0x1FF;
    MI_U16 u16SftMax = 0;
    MI_U32 u32RegQos;
    MI_U16 u16ValQos;
    MI_U16 u16MskQos = 0x1FF;
    MI_U16 u16SftQos = 0;

    if (!g_bReqLen)
    {
        return;
    }

    if (pstCtx->astMirFlip[enPortId].bMirror)
    {
        u32ReqLen1 = 0;
        u32ReqLen2 = 0;
    }
    else if (pstCtx->astDma[enPortId].enWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_IMI)
    {
        u32ReqLen1 = 0;
        u32ReqLen2 = 0;
        u32ReqTh1 = 4;
        u32ReqTh2 = 4;
        u32ReqMax1 = 0x37;
        u32ReqMax2 = 0x37;
        u32ReqQos1 = 0x37;
        u32ReqQos2 = 0x37;
    }
    else if (pstCtx->astDma[enPortId].enCompress == E_MHAL_COMPRESS_MODE_IFC)
    {
        u32ReqLen2 = 3;
        u32ReqTh2 = 8;
        u32ReqMax2 = 8;
        u32ReqQos2 = 8;
    }

    if (pstCtx->astDma[enPortId].enWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_MULTI_RING)
    {
        u32ReqLen1 = 0;
        u32ReqLen2 = 0;
    }

    for (u16Plane = 0; u16Plane < pstCtx->au16Plane[enPortId]; u16Plane++)
    {
        u32RegLen = HAL_SCL_CHIP_DMA_REG(enPortId, pstCtx->enHalInMode, u16Plane, 0x14);
        u32RegTh = HAL_SCL_CHIP_DMA_REG(enPortId, pstCtx->enHalInMode, u16Plane, 0x14);
        u32RegMax = HAL_SCL_CHIP_DMA_REG(enPortId, pstCtx->enHalInMode, u16Plane, 0x2C);
        u32RegQos = HAL_SCL_CHIP_DMA_REG(enPortId, pstCtx->enHalInMode, u16Plane, 0x16);

        if (u16Plane < 2)
        {
            u16ValLen = u32ReqLen1 << u16SftLen;
            u16ValTh = u32ReqTh1 << u16SftTh;
            u16ValMax = u32ReqMax1 << u16SftMax;
            u16ValQos = u32ReqQos1 << u16SftQos;
        }
        else
        {
            u16ValLen = u32ReqLen2 << u16SftLen;
            u16ValTh = u32ReqTh2 << u16SftTh;
            u16ValMax = u32ReqMax2 << u16SftMax;
            u16ValQos = u32ReqQos2 << u16SftQos;
        }

        HAL_SCL_UTILITY_W2BMsk(u32RegLen, u16ValLen, u16MskLen, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(u32RegTh, u16ValTh, u16MskTh, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(u32RegMax, u16ValMax, u16MskMax, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(u32RegQos, u16ValQos, u16MskQos, pstCtx, enRegMd);
    }
}

static inline void _HAL_SCL_CHIP_SetProcessCfg(MHalVpeDmaPort_e enPortId, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    _HAL_SCL_CHIP_SetBufCfg(enPortId, pstCtx, enRegMd);
    _HAL_SCL_CHIP_SetHandshakeCfg(enPortId, pstCtx, enRegMd);
    _HAL_SCL_CHIP_SetReqNumCfg(enPortId, pstCtx, enRegMd);
}

static inline void _HAL_SCL_CHIP_SetSgwdmaTrig(MHalVpeDmaPort_e enPortId, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;
    MI_U16 u16Plane;

    for (u16Plane = 0; u16Plane < pstCtx->au16Plane[enPortId]; u16Plane++)
    {
        u32Reg = HAL_SCL_CHIP_WDMA_DMA_REG(enPortId, u16Plane, 0x00);
        u16Val = pstCtx->astBuf[enPortId].bEn ? 0x1 : 0;
        u16Msk = 0x1;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

        u16Val = pstCtx->astBuf[enPortId].bEn ? 0x10 : 0;
        u16Msk = 0x10;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
    }

    u32Reg = 0x1227D6 + enPortId * 0x100;
    u16Val = pstCtx->astBuf[enPortId].bEn ? 0x4 : 0;
    u16Msk = 0x4;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static inline void _HAL_SCL_CHIP_SetRdmaTrig(HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg = 0;
    MI_U16 u16Val = 0;
    MI_U16 u16Msk = 0;
    MI_U16 u16Plane;

    for (u16Plane = 0; u16Plane < pstCtx->au16Plane[E_MHAL_SCL_INPUT_PORT]; u16Plane++)
    {
        u32Reg = HAL_SCL_CHIP_RDMA_DMA_REG(pstCtx->enHalInMode, u16Plane, 0x00);
        u16Val = 0x10;
        u16Msk = 0x10;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
    }

    if (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
    {
        u32Reg = 0x1210A0;
        u16Val = 0x1;
        u16Msk = 0x1;
    }
    else if (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA1)
    {
        u32Reg = 0x1210A0;
        u16Val = 0x100;
        u16Msk = 0x100;
    }
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetRealtimeHkEn(MI_BOOL bEn, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg = 0;
    MI_U16 u16Val;
    MI_U16 u16Msk = 0;

    if (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)
    {
        u32Reg = 0x121004;
        u16Msk = 0x8000;
    }
    else if (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_VIF)
    {
        u32Reg = 0x121006;
        u16Msk = 0x8000;
    }
    u16Val = bEn ? u16Msk : 0;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetMultiRingHwStartClear(MHalVpeDmaPort_e enPortId, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg = 0x1227D6 + enPortId * 0x100;
    MI_U16 u16Val = 0x8;
    MI_U16 u16Msk = 0x8;

    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static inline void _HAL_SCL_CHIP_SetRegFlip(HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MHalVpeDmaPort_e enPortId;
    MI_BOOL bRdmaTrig = false;
    MI_BOOL bRealtimeHkEn = false;
    MI_U32 u32WdmaTrigFlag = 0;
    MI_U32 u32Reg;
    MI_U16 u16Val;

    HAL_SCL_UTILITY_RegFire(pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT4; enPortId++)
    {
        if ((pstCtx->enOutMode & (1 << enPortId)) && pstCtx->abSramTblUpdate[enPortId])
        {
            HAL_SCL_UTILITY_RegFire(pstCtx, E_HAL_SCL_UTILITY_REG_MODE_SRAM_TBL_BUF_0 + enPortId);
        }
    }

    u32Reg = 0x121EB2;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, 0, 1 << pstCtx->enHalInMode, pstCtx, enRegMd);
    u32Reg = HAL_SCL_COMMON_FENCE_REG(pstCtx->enHalInMode);
    u16Val = g_astIrqSt[pstCtx->enHalInMode].u16ProcCnt;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, 0xFFFF, pstCtx, enRegMd);

    if (g_au8Func[E_HAL_SCL_COMMON_FUNC_RESET])
    {
        if (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
        {
            u16Val = HAL_SCL_COMMON_RIU(0x1211AE);
            HAL_SCL_UTILITY_W2BMsk(0x1211AE, 0x10, 0x10, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x121050, 0x4, 0x4, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x121002, 0x20, 0x20, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x121002, 0, 0x20, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x121180, 0x10, 0x10, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x121180, 0x10, 0x10, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x121180, 0x10, 0x10, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x121180, 0x10, 0x10, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x121052, 0x4, 0x4, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1211AE, u16Val, 0x10, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x121050, 0, 0x4, pstCtx, enRegMd);
        }
        else if (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA1)
        {
            u16Val = HAL_SCL_COMMON_RIU(0x1211C0);
            HAL_SCL_UTILITY_W2BMsk(0x1211C0, 0x20, 0x20, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x121054, 0x4, 0x4, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x121002, 0x40, 0x40, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x121002, 0, 0x40, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x121180, 0x20, 0x20, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x121180, 0x20, 0x20, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x121180, 0x20, 0x20, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x121180, 0x20, 0x20, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x121056, 0x4, 0x4, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1211C0, u16Val, 0x20, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x121054, 0, 0x4, pstCtx, enRegMd);
        }
    }

    if (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)
    {
        HAL_SCL_UTILITY_W2BMsk(0x121002, 0, 0x2, pstCtx, enRegMd);
    }
    else if (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_VIF)
    {
        HAL_SCL_UTILITY_W2BMsk(0x121002, 0, 0x4, pstCtx, enRegMd);
    }
    HAL_SCL_IRQ_CmdqIntMskEn(true, pstCtx->enHalInMode, pstCtx, enRegMd);

    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT4; enPortId++)
    {
        if (!(pstCtx->enOutMode & (1 << enPortId)))
        {
            continue;
        }
        if (g_abMringFirst[enPortId]
            && pstCtx->astDma[enPortId].enWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_MULTI_RING)
        {
            g_abMringFirst[enPortId] = false;
            _HAL_SCL_CHIP_SetMultiRingHwStartClear(enPortId, pstCtx, enRegMd);
        }
        else if (!g_abMringFirst[enPortId]
                 && pstCtx->astDma[enPortId].enWdmaType != E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_MULTI_RING)
        {
            g_abMringFirst[enPortId] = true;
        }
        _HAL_SCL_CHIP_SetSgwdmaTrig(enPortId, pstCtx, enRegMd);
        if (pstCtx->astBuf[enPortId].bEn)
        {
            if (HAL_SCL_CHIP_IS_RDMA_MODE(pstCtx->enHalInMode))
            {
                bRdmaTrig = true;
            }
            else if (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP
                     || pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_VIF)
            {
                bRealtimeHkEn = true;
            }
            u32WdmaTrigFlag |= 1 << enPortId;
            pstCtx->bExec = true;
        }
    }

    if (bRealtimeHkEn)
    {
        _HAL_SCL_CHIP_SetRealtimeHkEn(true, pstCtx, enRegMd);
    }
    HAL_SCL_UTILITY_W2BMsk(0x121026, u32WdmaTrigFlag, u32WdmaTrigFlag, pstCtx, enRegMd);
    if (HAL_SCL_CHIP_IS_RDMA_MODE(pstCtx->enHalInMode) && bRdmaTrig)
    {
        _HAL_SCL_CHIP_SetRdmaTrig(pstCtx, enRegMd);
    }
    HAL_SCL_UTILITY_RegFire(pstCtx, enRegMd);
}

static inline void _HAL_SCL_CHIP_SetSwWGarbReset(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Offset = HAL_SCL_CHIP_GARB_REG(enPortId);

    HAL_SCL_UTILITY_W2BMsk(u32Offset, bEn ? 0x1 : 0, 0x1, pstCtx, enRegMd);
}

static inline void _HAL_SCL_CHIP_SetSwIfcReset(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32ResetBit = 0x11 << enPortId;

    HAL_SCL_UTILITY_W2BMsk(0x125D0A, bEn ? u32ResetBit : 0, u32ResetBit, pstCtx, enRegMd);
}

static inline MI_BOOL _HAL_SCL_CHIP_AddWaitCmd(HAL_SCL_CTX_Config_t *pstCtx)
{
    MI_BOOL bRet = true;
    MHAL_CMDQ_CmdqInterface_t *pstCmdqInf = pstCtx->pvCmdqHandler;
    MHAL_CMDQ_EventId_e enCmdqEvent;
    MI_U16 u16WaitBit = 0x4;
    MI_U32 u32Reg;

    if (pstCmdqInf && pstCmdqInf->MHAL_CMDQ_CmdqAddWaitEventCmd)
    {
        enCmdqEvent = (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)    ? E_MHAL_CMDQEVE_SC_LV_TRIG0
                      : (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_VIF)  ? E_MHAL_CMDQEVE_SC_LV_TRIG1
                      : (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA) ? E_MHAL_CMDQEVE_SC_LV_TRIG2
                                                                              : 0;
        if (pstCmdqInf->MHAL_CMDQ_CmdqAddWaitEventCmd(pstCmdqInf, enCmdqEvent))
        {
            bRet = false;
            HAL_SCL_ERR("[%s @ %d] Inst [%d] CmdqAddWaitEventCmd Fail!\n", __FUNCTION__, 2697, pstCtx->u16InstId);
        }
    }
    else
    {
        u32Reg = (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)     ? 0x121042
                 : (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_VIF)   ? 0x121046
                 : (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)  ? 0x121052
                 : (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA1) ? 0x121056
                                                                          : 0x121042;
        if (!HAL_SCL_UTILITY_PollWait(u32Reg, u16WaitBit, u16WaitBit, 1))
        {
            bRet = false;
        }
    }
    return bRet;
}

static inline void _HAL_SCL_CHIP_SetRegenVSyncMode(HAL_SCL_COMMON_InModeType_e enHalInMode, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;

    if (enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)
    {
        u32Reg = 0x121080;
        u16Val = 0;
        u16Msk = 0x6;
    }
    else if (enHalInMode == E_HAL_SCL_COMMON_INMODE_VIF)
    {
        u32Reg = 0x121080;
        u16Val = 0;
        u16Msk = 0x600;
    }
    else if (enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
    {
        u32Reg = 0x1210A0;
        u16Val = 0x4;
        u16Msk = 0x6;
    }
    else
    {
        return;
    }
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static inline void _HAL_SCL_CHIP_SetRegenVSyncStartPoint(HAL_SCL_COMMON_InModeType_e enHalInMode, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;

    if (enHalInMode != E_HAL_SCL_COMMON_INMODE_RDMA)
    {
        return;
    }
    u32Reg = 0x1210A4;
    u16Val = 0x700;
    u16Msk = 0xFFFF;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static inline void _HAL_SCL_CHIP_SetWdmaCscY2RMatrix(HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MHalVpeDmaPort_e enPortId;

    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT4; enPortId++)
    {
        HAL_SCL_UTILITY_W2BMsk(0x1227A2 + enPortId * 0x100, 0x1000, 0xFF00, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x1227A4 + enPortId * 0x100, 0x8000, 0xFF00, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x1227A4 + enPortId * 0x100, 0x0080, 0x00FF, pstCtx, enRegMd);
        if (g_bLimitRangeEn)
        {
            HAL_SCL_UTILITY_W2BMsk(0x1227A6 + enPortId * 0x100, 0x0707, 0x3FFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1227A8 + enPortId * 0x100, 0x0000, 0x3FFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1227AA + enPortId * 0x100, 0x0000, 0x3FFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1227AC + enPortId * 0x100, 0x0000, 0x3FFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1227AE + enPortId * 0x100, 0x06DE, 0x3FFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1227B0 + enPortId * 0x100, 0x0000, 0x3FFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1227B2 + enPortId * 0x100, 0x0000, 0x3FFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1227B4 + enPortId * 0x100, 0x0000, 0x3FFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1227B6 + enPortId * 0x100, 0x0707, 0x3FFF, pstCtx, enRegMd);
        }
        else
        {
            HAL_SCL_UTILITY_W2BMsk(0x1227A6 + enPortId * 0x100, 0x0CC4, 0x3FFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1227A8 + enPortId * 0x100, 0x0950, 0x3FFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1227AA + enPortId * 0x100, 0x3FFC, 0x3FFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1227AC + enPortId * 0x100, 0x397E, 0x3FFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1227AE + enPortId * 0x100, 0x0950, 0x3FFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1227B0 + enPortId * 0x100, 0x3CDE, 0x3FFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1227B2 + enPortId * 0x100, 0x3FFE, 0x3FFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1227B4 + enPortId * 0x100, 0x0950, 0x3FFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x1227B6 + enPortId * 0x100, 0x1024, 0x3FFF, pstCtx, enRegMd);
        }
    }
}

static inline void _HAL_SCL_CHIP_SetRdmaCscY2RMatrix(HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    HAL_SCL_COMMON_InModeType_e enHalInMode;

    for (enHalInMode = E_HAL_SCL_COMMON_INMODE_RDMA; enHalInMode < E_HAL_SCL_COMMON_INMODE_MAX; enHalInMode++)
    {
        HAL_SCL_UTILITY_W2BMsk(HAL_SCL_CHIP_RDMA_REG(enHalInMode, 0xAA), 0x01C2, 0x1FFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(HAL_SCL_CHIP_RDMA_REG(enHalInMode, 0xAC), 0x1E87, 0x1FFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(HAL_SCL_CHIP_RDMA_REG(enHalInMode, 0xAE), 0x1FB7, 0x1FFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(HAL_SCL_CHIP_RDMA_REG(enHalInMode, 0xB0), 0x0107, 0x1FFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(HAL_SCL_CHIP_RDMA_REG(enHalInMode, 0xB2), 0x0204, 0x1FFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(HAL_SCL_CHIP_RDMA_REG(enHalInMode, 0xB4), 0x0064, 0x1FFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(HAL_SCL_CHIP_RDMA_REG(enHalInMode, 0xB6), 0x1F68, 0x1FFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(HAL_SCL_CHIP_RDMA_REG(enHalInMode, 0xB8), 0x1ED6, 0x1FFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(HAL_SCL_CHIP_RDMA_REG(enHalInMode, 0xBA), 0x01C2, 0x1FFF, pstCtx, enRegMd);
    }
}

static inline void _HAL_SCL_CHIP_DmaInit(void)
{
    MHalVpeDmaPort_e enPortId;
    MI_U16 u16Val = 0;
    HAL_SCL_CTX_Config_t *pstCtx = NULL;
    HAL_SCL_UTILITY_RegModeType_e enRegMd = E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU;
    HAL_SCL_COMMON_InModeType_e enHalInMode;

    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT4; enPortId++)
    {
        _HAL_SCL_CHIP_SetHandshakeForce(enPortId, true, pstCtx, enRegMd);
        u16Val |= 1 << enPortId;
    }
    HAL_SCL_UTILITY_W2BMsk(0x121022, u16Val, u16Val, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(0x121016, 0x400, 0x400, pstCtx, enRegMd);

    for (enHalInMode = E_HAL_SCL_COMMON_INMODE_ISP; enHalInMode < E_HAL_SCL_COMMON_INMODE_MAX; enHalInMode++)
    {
        _HAL_SCL_CHIP_SetRegenVSyncMode(enHalInMode, pstCtx, enRegMd);
        _HAL_SCL_CHIP_SetRegenVSyncStartPoint(enHalInMode, pstCtx, enRegMd);
    }

    _HAL_SCL_CHIP_SetWdmaCscY2RMatrix(pstCtx, enRegMd);
    _HAL_SCL_CHIP_SetRdmaCscY2RMatrix(pstCtx, enRegMd);
}

static inline void _HAL_SCL_CHIP_SetPatTgEn(HAL_SCL_CTX_Config_t *pstCtx, const MHalVpeSclPatgenConfig_t *pPtgenCfg, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_BOOL bTimeGen = (pPtgenCfg->eType == E_MHAL_SCL_PATGEN_TYPE_STATIC_TIMEGEN
                        || pPtgenCfg->eType == E_MHAL_SCL_PATGEN_TYPE_DYNAMIC_TIMEGEN);
    MI_BOOL bDynamic = (pPtgenCfg->eType == E_MHAL_SCL_PATGEN_TYPE_DYNAMIC
                        || pPtgenCfg->eType == E_MHAL_SCL_PATGEN_TYPE_DYNAMIC_TIMEGEN);
    MI_U32 u32RegOfst = (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)    ? 0
                        : (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_VIF)  ? 0x100
                        : (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA) ? 0x200
                                                                                : 0;
    MI_U16 u16Val;
    MI_U16 u16Msk;

    u16Val = pPtgenCfg->bEnable ? 0x1 : 0;
    u16Msk = 0x1;
    HAL_SCL_UTILITY_W2BMsk(0x121030 + u32RegOfst, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = pPtgenCfg->bEnable ? 0x2 : 0;
    u16Msk = 0x2;
    HAL_SCL_UTILITY_W2BMsk(0x121030 + u32RegOfst, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = pPtgenCfg->bEnable ? 0x8000 : 0;
    u16Msk = 0x8000;
    HAL_SCL_UTILITY_W2BMsk(0x121030 + u32RegOfst, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = pPtgenCfg->bEnable ? 0x10 : 0;
    u16Msk = 0x10;
    HAL_SCL_UTILITY_W2BMsk(0x121030 + u32RegOfst, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = (bDynamic && pPtgenCfg->bEnable) ? 0x4 : 0;
    u16Msk = 0x4;
    HAL_SCL_UTILITY_W2BMsk(0x121030 + u32RegOfst, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = (bTimeGen && pPtgenCfg->bEnable) ? 0x1 : 0;
    u16Msk = 0x1;
    HAL_SCL_UTILITY_W2BMsk(0x121060 + u32RegOfst, u16Val, u16Msk, pstCtx, enRegMd);

    u16Val = pPtgenCfg->bEnable ? 0x1 : 0;
    u16Msk = 0x1;
    HAL_SCL_UTILITY_W2BMsk(0x121038 + u32RegOfst, u16Val, u16Msk, pstCtx, enRegMd);
}

static inline void _HAL_SCL_CHIP_SetHvspFilterTbl(HAL_SCL_CTX_Config_t *pstCtx, MI_U16 u16Port, HAL_SCL_CHIP_HvspSramDumpType_e enType)
{
    MI_U16 u16Addr = (enType >= E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_H) ? HAL_SCL_CHIP_HVSP_TBL_NUM : 0;
    MI_U16 u16Cnt;
    MI_U16 u16Offset = 0;
    HAL_SCL_UTILITY_RegModeType_e enRegMd = E_HAL_SCL_UTILITY_REG_MODE_SRAM_TBL_BUF_0 + u16Port;

    HAL_SCL_UTILITY_W2BMsk(0x121E82 + u16Port * 0x100, 0x1, 0x1, pstCtx, enRegMd);
    for (u16Cnt = 0; u16Cnt < HAL_SCL_CHIP_HVSP_TBL_NUM; u16Cnt++)
    {
        MI_U16 u16Val0;
        MI_U16 u16Val1;
        MI_U16 u16Val2;

        HAL_SCL_UTILITY_W2BMsk(0x121E84 + u16Port * 0x100, u16Addr, 0xFF, pstCtx, enRegMd);
        u16Val0 = ((MI_U8 *)g_apvFilterTbl[enType])[u16Offset] | (((MI_U8 *)g_apvFilterTbl[enType])[u16Offset + 1] << 8);
        HAL_SCL_UTILITY_W2BMsk(0x121E86 + u16Port * 0x100, u16Val0, 0xFFFF, pstCtx, enRegMd);
        u16Val1 =
            ((MI_U8 *)g_apvFilterTbl[enType])[u16Offset + 2] | (((MI_U8 *)g_apvFilterTbl[enType])[u16Offset + 3] << 8);
        HAL_SCL_UTILITY_W2BMsk(0x121E88 + u16Port * 0x100, u16Val1, 0xFFFF, pstCtx, enRegMd);
        u16Val2 = ((MI_U8 *)g_apvFilterTbl[enType])[u16Offset + 4];
        HAL_SCL_UTILITY_W2BMsk(0x121E8A + u16Port * 0x100, u16Val2, 0xFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x121E82 + u16Port * 0x100, 0x301, 0x301, pstCtx, enRegMd);
        u16Addr++;
        u16Offset += 5;
    }
    HAL_SCL_UTILITY_W2BMsk(0x121E82 + u16Port * 0x100, 0, 0x1, pstCtx, enRegMd);
    HAL_SCL_UTILITY_RegFire(pstCtx, enRegMd);
}

inline void HAL_SCL_CHIP_MirFlip(MHalVpeDmaPort_e enPortId, HAL_SCL_CTX_Config_t *pstCtx)
{
    if (enPortId < E_MHAL_SCL_OUTPUT_PORT4)
    {
        _HAL_SCL_CHIP_GetMirFlipCfg(enPortId, pstCtx);
        _HAL_SCL_CHIP_SetMirrorCfg(enPortId, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        _HAL_SCL_CHIP_SetFlipCfg(enPortId, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    }
}

inline void HAL_SCL_CHIP_Dma(MHalVpeDmaPort_e enPortId, HAL_SCL_CTX_Config_t *pstCtx)
{
    if (!HAL_SCL_CHIP_IS_VALID_PORT(enPortId))
    {
        return;
    }

    _HAL_SCL_CHIP_GetDmaCfg(enPortId, pstCtx);
    if (enPortId == E_MHAL_SCL_INPUT_PORT)
    {
        _HAL_SCL_CHIP_SetRdmaEn(true, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        _HAL_SCL_CHIP_SetRdmaCfg(pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        if (pstCtx->astDma[enPortId].enCompress == E_MHAL_COMPRESS_MODE_TO_6BIT)
        {
            _HAL_SCL_CHIP_SetDecompressEn(true, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        }
        else
        {
            _HAL_SCL_CHIP_SetDecompressEn(false, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        }
    }
    else
    {
        _HAL_SCL_CHIP_SetWdmaEn(enPortId, true, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        _HAL_SCL_CHIP_SetWdmaCfg(enPortId, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        if (pstCtx->astDma[enPortId].enWdmaType == E_MHAL_VPE_WDMA_TYPE_LOW_LATENCY)
        {
            _HAL_SCL_CHIP_SetOutputMatchline(enPortId, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        }
        if (pstCtx->astDma[enPortId].enCompress == E_MHAL_COMPRESS_MODE_TO_6BIT)
        {
            _HAL_SCL_CHIP_SetCompressEn(enPortId, true, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        }
        else
        {
            _HAL_SCL_CHIP_SetCompressEn(enPortId, false, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        }
        if (pstCtx->astDma[enPortId].enCompress == E_MHAL_COMPRESS_MODE_IFC)
        {
            _HAL_SCL_CHIP_SetIfcEn(enPortId, true, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        }
        else
        {
            _HAL_SCL_CHIP_SetIfcEn(enPortId, false, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        }
        if (pstCtx->abJpeUnlock[enPortId] == true)
        {
            _HAL_SCL_CHIP_SetJpeLock(enPortId, false, pstCtx);
        }
        else if (pstCtx->abVencUnlock[enPortId] == true)
        {
            _HAL_SCL_CHIP_SetVencLock(enPortId, false, pstCtx);
        }
    }
    _HAL_SCL_CHIP_SetCrc(enPortId, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
}

inline void HAL_SCL_CHIP_Size(MHalVpeDmaPort_e enPortId, HAL_SCL_CTX_Config_t *pstCtx)
{
    if (!HAL_SCL_CHIP_IS_VALID_PORT(enPortId))
    {
        return;
    }

    _HAL_SCL_CHIP_GetSizeCfg(enPortId, pstCtx);
    _HAL_SCL_CHIP_SetSize(enPortId, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    if (enPortId < E_MHAL_SCL_OUTPUT_PORT4)
    {
        _HAL_SCL_CHIP_SetCropCfg(enPortId, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        _HAL_SCL_CHIP_SetDdaCfg(enPortId, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        _HAL_SCL_CHIP_SetHvspCfg(enPortId, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    }
}

void HAL_SCL_CHIP_Process(HAL_SCL_CTX_Config_t *pstCtx, MI_BOOL bRegFlip)
{
    MHalVpeDmaPort_e enPortId;

    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_PORT_MAX; enPortId++)
    {
        if (pstCtx->enOutMode & (1 << enPortId))
        {
            _HAL_SCL_CHIP_GetProcessCfg(enPortId, pstCtx);
            _HAL_SCL_CHIP_SetProcessCfg(enPortId, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        }
    }
    if (bRegFlip)
    {
        _HAL_SCL_CHIP_SetRegFlip(pstCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
    }
}

void HAL_SCL_CHIP_CreateChannel(HAL_SCL_CTX_Config_t *pstCtx)
{
    MHalVpeDmaPort_e enPortId;

    _HAL_SCL_CHIP_SetBindMux(pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT4; enPortId++)
    {
        if (pstCtx->enOutMode & (1 << enPortId))
        {
            _HAL_SCL_CHIP_SetPortClkEn(enPortId, true, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
            _HAL_SCL_CHIP_SetHandshakeForce(enPortId, false, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
            _HAL_SCL_CHIP_SetCheckFrmEndSignal(enPortId, true, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        }
    }
    if (HAL_SCL_CHIP_IS_RDMA_MODE(pstCtx->enHalInMode))
    {
        _HAL_SCL_CHIP_SetCheckFrmEndSignal(E_MHAL_SCL_INPUT_PORT, true, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    }
    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_PORT_MAX; enPortId++)
    {
        if (pstCtx->enOutMode & (1 << enPortId))
        {
            HAL_SCL_CHIP_MirFlip(enPortId, pstCtx);
            HAL_SCL_CHIP_Dma(enPortId, pstCtx);
            HAL_SCL_CHIP_Size(enPortId, pstCtx);
        }
    }
    HAL_SCL_CHIP_Process(pstCtx, false);
}

void HAL_SCL_CHIP_WaitCmdqIdle(HAL_SCL_CTX_Config_t *pstCtx)
{
    MI_U16 u16Cnt = HAL_SCL_CHIP_CMDQ_IDLE_CNT;

    while (!((HAL_SCL_COMMON_RIU(0x121EB2) >> pstCtx->enHalInMode) & 0x1))
    {
        u16Cnt--;
        if (u16Cnt == 0)
        {
            HAL_SCL_ERR("[%s @ %d] Wait cmdq idle timeout [%d]\n", __FUNCTION__, 3130, HAL_SCL_CHIP_CMDQ_IDLE_CNT);
            break;
        }
        CamOsMsSleep(HAL_SCL_CHIP_CMDQ_IDLE_SLEEP_MS);
    }
}

void HAL_SCL_CHIP_HwClose(HAL_SCL_CTX_Config_t *pstCtx)
{
    MHalVpeDmaPort_e enPortId;
    HAL_SCL_UTILITY_RegModeType_e enRegMd = E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU;
    MHalVpeSclPatgenConfig_t stPtgenCfg;

    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT4; enPortId++)
    {
        if (pstCtx->enOutMode & (1 << enPortId))
        {
            _HAL_SCL_CHIP_SetHandshakeForce(enPortId, true, pstCtx, enRegMd);
            _HAL_SCL_CHIP_SetWdmaEn(enPortId, false, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x121EC4 + enPortId * 0x100, 0, 0xFFFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x121EC8 + enPortId * 0x100, 0, 0xFFFF, pstCtx, enRegMd);
            HAL_SCL_UTILITY_W2BMsk(0x121EC0 + enPortId * 0x100, 0, 0x8000, pstCtx, enRegMd);
            _HAL_SCL_CHIP_SetVencLock(enPortId, false, pstCtx);
            _HAL_SCL_CHIP_SetJpeLock(enPortId, false, pstCtx);
            _HAL_SCL_CHIP_SetCheckFrmEndSignal(enPortId, false, pstCtx, enRegMd);
            _HAL_SCL_CHIP_SetRingBufMode(enPortId, false, pstCtx, enRegMd);
            _HAL_SCL_CHIP_SetRingEn(enPortId, false, pstCtx, enRegMd);
            g_abMringFirst[enPortId] = true;
            _HAL_SCL_CHIP_SetMultiRingHwStartClear(enPortId, pstCtx, enRegMd);
            _HAL_SCL_CHIP_SetPortClkEn(enPortId, false, pstCtx, enRegMd);
        }
    }

    if (HAL_SCL_CHIP_IS_RDMA_MODE(pstCtx->enHalInMode))
    {
        _HAL_SCL_CHIP_SetCheckFrmEndSignal(E_MHAL_SCL_INPUT_PORT, false, pstCtx, enRegMd);
        _HAL_SCL_CHIP_SetRdmaEn(false, pstCtx, enRegMd);
        _HAL_SCL_CHIP_SetRingBufMode(E_MHAL_SCL_INPUT_PORT, false, pstCtx, enRegMd);
    }
    else if (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP || pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_VIF)
    {
        _HAL_SCL_CHIP_SetRealtimeHkEn(false, pstCtx, enRegMd);
    }

    stPtgenCfg.bEnable = false;
    stPtgenCfg.eType = E_MHAL_SCL_PATGEN_TYPE_STATIC;
    HAL_SCL_CHIP_SetPatGen(pstCtx, &stPtgenCfg);
}

void HAL_SCL_CHIP_SwReset(MI_BOOL bTotalReset, HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U16 u16WGarbFlag = 0;
    MI_U16 u16RGarbFlag = 0;
    MI_U16 u16WGarbCheck;
    MI_U16 u16RGarbCheck;
    MI_U16 u16ResetBit;
    MHalVpeDmaPort_e enPortId;
    MI_U16 u16Cnt = HAL_SCL_CHIP_GARB_RESET_CNT;

    if (bTotalReset)
    {
        u16ResetBit = 0x1;
    }
    else
    {
        u16ResetBit = (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)    ? 0x2
                      : (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_VIF)  ? 0x4
                      : (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA) ? 0x20
                                                                              : 0x40;
    }
    HAL_SCL_UTILITY_W2BMsk(0x121002, u16ResetBit, u16ResetBit, pstCtx, enRegMd);

    if (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA || bTotalReset)
    {
        HAL_SCL_UTILITY_W2BMsk(0x16694E, 0x1, 0x1, pstCtx, enRegMd);
        u16RGarbFlag |= 0x80;
    }
    if (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA1 || bTotalReset)
    {
        HAL_SCL_UTILITY_W2BMsk(0x166950, 0x1, 0x1, pstCtx, enRegMd);
        u16RGarbFlag |= 0x100;
    }
    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT4; enPortId++)
    {
        if ((pstCtx->enOutMode & (1 << enPortId)) || bTotalReset)
        {
            _HAL_SCL_CHIP_SetMultiRingHwStartClear(enPortId, pstCtx, enRegMd);
            _HAL_SCL_CHIP_SetSwWGarbReset(enPortId, true, pstCtx, enRegMd);
            _HAL_SCL_CHIP_GetSwWGarbResetFlag(enPortId, &u16WGarbFlag);
            _HAL_SCL_CHIP_SetSwIfcReset(enPortId, true, pstCtx, enRegMd);
        }
    }

    while (1)
    {
        u16WGarbCheck = HAL_SCL_COMMON_RIU(0x166960) & u16WGarbFlag;
        u16RGarbCheck = HAL_SCL_COMMON_RIU(0x166962) & u16RGarbFlag;
        if (!u16WGarbCheck && !u16RGarbCheck)
        {
            break;
        }
        u16Cnt--;
        if (u16Cnt == 0)
        {
            HAL_SCL_ERR("[%s @ %d] Garb reset timeout! Total [%d] WF [%x] WC [%x] RF [%x] RC [%x]\n", __FUNCTION__, 3236,
                        bTotalReset, u16WGarbFlag, u16WGarbCheck, u16RGarbFlag, u16RGarbCheck);
            break;
        }
        CamOsMsSleep(1);
    }

    if (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA || bTotalReset)
    {
        HAL_SCL_UTILITY_W2BMsk(0x16694E, 0, 0x1, pstCtx, enRegMd);
    }
    if (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA1 || bTotalReset)
    {
        HAL_SCL_UTILITY_W2BMsk(0x166950, 0, 0x1, pstCtx, enRegMd);
    }
    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT4; enPortId++)
    {
        if ((pstCtx->enOutMode & (1 << enPortId)) || bTotalReset)
        {
            _HAL_SCL_CHIP_SetSwWGarbReset(enPortId, false, pstCtx, enRegMd);
            _HAL_SCL_CHIP_SetSwIfcReset(enPortId, false, pstCtx, enRegMd);
        }
    }
    HAL_SCL_UTILITY_W2BMsk(0x121002, 0, u16ResetBit, pstCtx, enRegMd);
}

MI_BOOL HAL_SCL_CHIP_WaitDone(MHalVpeWaitDoneType_e enWait, HAL_SCL_CTX_Config_t *pstCtx)
{
    MI_BOOL bRet;
    MI_U32 u32Reg;
    MI_U16 u16Val;

    bRet = _HAL_SCL_CHIP_AddWaitCmd(pstCtx);
    HAL_SCL_IRQ_CmdqIntMskEn(true, pstCtx->enHalInMode, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
    u32Reg = 0x121EB2;
    u16Val = 1 << pstCtx->enHalInMode;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Val, pstCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
    HAL_SCL_UTILITY_RegFire(pstCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
    return bRet;
}

void HAL_SCL_CHIP_GetQpHistogram(MHalVpeDmaPort_e enPortId, MI_U32 *pu32QpHistogram, HAL_SCL_CTX_Config_t *pstCtx)
{
    MI_U32 u32Reg;
    MI_U16 u16Msk = 0xFFFF;
    MI_U16 u16Val_L;
    MI_U16 u16Val_H;

    u32Reg = 0x121EA4 + enPortId * 0x100;
    u16Val_L = HAL_SCL_COMMON_RIU(u32Reg) & u16Msk;
    u32Reg = 0x121EA6 + enPortId * 0x100;
    u16Val_H = HAL_SCL_COMMON_RIU(u32Reg) & u16Msk;
    *pu32QpHistogram = u16Val_L | (u16Val_H << 16);
}

void HAL_SCL_CHIP_HwInit(void)
{
    HAL_SCL_CTX_Config_t *pstCtx = NULL;
    HAL_SCL_UTILITY_RegModeType_e enRegMd = E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU;
    MHalVpeDmaPort_e enPortId;
    MI_U16 u16Plane;
    MI_U32 u32RegOfst;
    MI_U32 u32Reg;
    MI_U16 u16Val;
    HAL_SCL_COMMON_InModeType_e enHalInMode;

    u32Reg = 0x125DCC;
    u16Val = (CamOsChipRevision() > 1) ? 0x8000 : 0;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, 0x8000, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(0x12101E, 0x100, 0x100, pstCtx, enRegMd);

    for (enHalInMode = E_HAL_SCL_COMMON_INMODE_ISP; enHalInMode < E_HAL_SCL_COMMON_INMODE_RDMA; enHalInMode++)
    {
        u32RegOfst = enHalInMode * 0x100;
        HAL_SCL_UTILITY_W2BMsk(0x121034 + u32RegOfst, 0x1000, 0xFF00, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x121034 + u32RegOfst, 0x0010, 0x00FF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x121036 + u32RegOfst, 0x0008, 0x00FF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x121038 + u32RegOfst, 0, 0x0001, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x121038 + u32RegOfst, 0, 0x000E, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x121038 + u32RegOfst, 0x0C00, 0xFF00, pstCtx, enRegMd);
    }

    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT4; enPortId++)
    {
        u32RegOfst = enPortId * 0x100;
        HAL_SCL_UTILITY_W2BMsk(0x121520 + u32RegOfst, 0x80, 0x80, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x121EA2 + u32RegOfst, 0x8, 0x8, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x1215B0 + u32RegOfst, 0x8, 0x8, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x1215B0 + u32RegOfst, 0x2, 0x2, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x1227D6 + u32RegOfst, 0x1, 0x1, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x1227D6 + u32RegOfst, 0, 0x1, pstCtx, enRegMd);
    }

    _HAL_SCL_CHIP_DmaInit();

    for (u16Plane = 0; u16Plane < 4; u16Plane++)
    {
        u32RegOfst = u16Plane * 0x8;
        HAL_SCL_UTILITY_W2BMsk(0x125D16 + u32RegOfst, 0x003C, 0x003F, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x125D16 + u32RegOfst, 0, 0x3F00, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x125D36 + u32RegOfst, 0x001E, 0x003F, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x125D36 + u32RegOfst, 0, 0x3F00, pstCtx, enRegMd);
    }
    HAL_SCL_UTILITY_W2BMsk(0x121002, 0, 0xFFFF, pstCtx, enRegMd);

    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT4; enPortId++)
    {
        if (g_abForceSram[enPortId])
        {
            _HAL_SCL_CHIP_SetPortClkEn(enPortId, true, pstCtx, enRegMd);
            _HAL_SCL_CHIP_SetHvspFilterTbl(pstCtx, enPortId, E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_V + enPortId);
            _HAL_SCL_CHIP_SetHvspFilterTbl(pstCtx, enPortId, E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_H + enPortId);
            _HAL_SCL_CHIP_SetPortClkEn(enPortId, false, pstCtx, enRegMd);
        }
    }
    HAL_SCL_UTILITY_W2BMsk(0x121002, 0x6, 0x6, pstCtx, enRegMd);

    for (enHalInMode = E_HAL_SCL_COMMON_INMODE_ISP; enHalInMode < E_HAL_SCL_COMMON_INMODE_MAX; enHalInMode++)
    {
        u16Val = 1 << enHalInMode;
        HAL_SCL_UTILITY_W2BMsk(0x121EB2, u16Val, u16Val, pstCtx, enRegMd);
    }
}

void HAL_SCL_CHIP_HwDeinit(void)
{
    HAL_SCL_CTX_Config_t *pstCtx = NULL;
    HAL_SCL_UTILITY_RegModeType_e enRegMd = E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU;
    MHalVpeDmaPort_e enPortId;

    HAL_SCL_UTILITY_W2BMsk(0x121002, 0x6, 0x6, pstCtx, enRegMd);
    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT4; enPortId++)
    {
        _HAL_SCL_CHIP_SetJpeHandshakeCfg(enPortId, pstCtx, enRegMd);
        _HAL_SCL_CHIP_SetVencHandshakeCfg(enPortId, pstCtx, enRegMd);
    }
    HAL_SCL_UTILITY_W2BMsk(0x121060, 0, 0x1, pstCtx, enRegMd);
}

void HAL_SCL_CHIP_SetPatGen(HAL_SCL_CTX_Config_t *pstCtx, const MHalVpeSclPatgenConfig_t *pPtgenCfg)
{
    MI_U16 u16HFrontPorch;
    MI_U16 u16VFrontPorch;
    MI_U16 u16VSyncSt = 1;
    MI_U16 u16HSyncSt = 4;
    MI_U16 u16VSyncWidth = 5;
    MI_U16 u16HSyncWidth = 44;
    MI_U16 u16HActive;
    MI_U16 u16VActive;
    MI_U16 u16VBackPorch;
    MI_U16 u16HBackPorch;
    MI_U16 u16Htt;
    MI_U16 u16Vtt;
    MI_U16 u16PatWidth;
    MI_U16 u16PatHeight;
    MI_U32 u32RegOfst = (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)    ? 0
                        : (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_VIF)  ? 0x100
                        : (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA) ? 0x200
                                                                                : 0;
    MI_U16 u16ResetBit = (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)    ? 0x2
                         : (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_VIF)  ? 0x4
                         : (pstCtx->enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA) ? 0x20
                                                                                 : 0x40;
    HAL_SCL_UTILITY_RegModeType_e enRegMd = E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU;

    HAL_SCL_UTILITY_W2BMsk(0x121002, u16ResetBit, u16ResetBit, pstCtx, enRegMd);

    if (pPtgenCfg->bEnable)
    {
        u16HActive = pstCtx->astSize[E_MHAL_SCL_INPUT_PORT].u16Width;
        u16VActive = pstCtx->astSize[E_MHAL_SCL_INPUT_PORT].u16Height;
        u16HBackPorch = u16HActive * 8 / 20;
        u16HFrontPorch = u16HActive * 8 / 20;
        u16VBackPorch = u16VActive * 3 / 20;
        u16VFrontPorch = u16VActive * 3 / 20;
        u16Vtt = u16VSyncWidth + u16VBackPorch + u16VActive + u16VFrontPorch;
        u16Htt = u16HSyncWidth + u16HBackPorch + u16HActive + u16HFrontPorch;
        u16PatWidth = (u16HActive < 2048)   ? (u16HActive >> 3)
                      : (u16HActive < 4096) ? (u16HActive >> 4)
                      : (u16HActive < 8192) ? (u16HActive >> 5)
                                            : (u16HActive >> 6);
        u16PatHeight = (u16VActive < 2048)   ? (u16VActive >> 3)
                       : (u16VActive < 4096) ? (u16VActive >> 4)
                       : (u16HActive < 8192) ? (u16VActive >> 5)
                                             : (u16VActive >> 6);

        HAL_SCL_UTILITY_W2BMsk(0x12106E + u32RegOfst, u16Vtt, 0xFFFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x121062 + u32RegOfst, u16VSyncSt, 0xFFFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x121064 + u32RegOfst, u16VSyncSt + u16VSyncWidth - 1, 0xFFFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x12106A + u32RegOfst, u16VSyncSt + u16VSyncWidth + u16VBackPorch, 0xFFFF, pstCtx,
                               enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x12106C + u32RegOfst, u16VSyncSt + u16VSyncWidth + u16VBackPorch + u16VActive - 1,
                               0xFFFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x121066 + u32RegOfst, u16VSyncSt + u16VSyncWidth + u16VBackPorch, 0xFFFF, pstCtx,
                               enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x121068 + u32RegOfst, u16VSyncSt + u16VSyncWidth + u16VBackPorch + u16VActive - 1,
                               0xFFFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x12107E + u32RegOfst, u16Htt, 0xFFFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x121072 + u32RegOfst, u16HSyncSt, 0xFFFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x121074 + u32RegOfst, u16HSyncSt + u16HSyncWidth - 1, 0xFFFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x12107A + u32RegOfst, u16HSyncSt + u16HSyncWidth + u16HBackPorch, 0xFFFF, pstCtx,
                               enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x12107C + u32RegOfst, u16HSyncSt + u16HSyncWidth + u16HBackPorch + u16HActive - 1,
                               0xFFFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x121076 + u32RegOfst, u16HSyncSt + u16HSyncWidth + u16HBackPorch, 0xFFFF, pstCtx,
                               enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x121078 + u32RegOfst, u16HSyncSt + u16HSyncWidth + u16HBackPorch + u16HActive - 1,
                               0xFFFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x121034 + u32RegOfst, u16PatWidth, 0x00FF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x121034 + u32RegOfst, (u16PatHeight << 8) & 0xFF00, 0xFF00, pstCtx, enRegMd);
    }

    _HAL_SCL_CHIP_SetPatTgEn(pstCtx, pPtgenCfg, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(0x121002, 0, u16ResetBit, pstCtx, enRegMd);
}

void HAL_SCL_CHIP_GetHvspSramBuffer(MI_U16 u16Port, void **ppvBuf, MI_BOOL bH)
{
    HAL_SCL_CHIP_HvspSramDumpType_e enType;

    enType = bH ? (E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_H + u16Port) : (E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_V + u16Port);
    if (!g_apvFilterTbl[enType])
    {
        g_apvFilterTbl[enType] = CamOsMemAlloc(HAL_SCL_CHIP_HVSP_TBL_SIZE);
    }
    *ppvBuf = g_apvFilterTbl[enType];
}
