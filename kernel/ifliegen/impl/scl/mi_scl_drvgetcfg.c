#include <linux/errno.h>
#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_print.h"
#include "mhal_common.h"
#include "mi_sys_datatype.h"
#include "mi_scl_datatype.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_internal.h"
#include "mi_common_modparam.h"
#include "mi_rgn_datatype_internal.h"
#include "mi_rgn_internal.h"
#include "hal_scl_platform.h"
#include "hal_scl_utility.h"
#include "hal_scl_irq.h"
#include "hal_scl_chip.h"
#include "mi_scl_impl_datatype.h"
#include "mi_scl_impl.h"
#include "mi_scl_trans.h"
#include "mi_scl_check.h"
#include "mi_scl_drvcfg.h"
#include "mi_scl_drvgetcfg.h"
#include "mi_scl_modparam.h"
#include "mi_scl_pass.h"
#include "scl_macros.h"

#define MI_SCL_HVSP_RATIO_1X         0x100000

#define MI_SCL_GET_LINE_OFFSET(eFormat, pu32Stride, u32Plane)                                                             \
    (((eFormat) == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || (eFormat) == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY                      \
      || (eFormat) == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || (eFormat) == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)                  \
         ? (pu32Stride)[u32Plane] / 2                                                                                     \
         : ((eFormat) == E_MI_SYS_PIXEL_FRAME_ARGB8888 || (eFormat) == E_MI_SYS_PIXEL_FRAME_ABGR8888                      \
            || (eFormat) == E_MI_SYS_PIXEL_FRAME_BGRA8888)                                                                \
               ? (pu32Stride)[u32Plane] / 4                                                                               \
               : ((eFormat) == E_MI_SYS_PIXEL_FRAME_RGB565)                                                               \
                     ? (pu32Stride)[u32Plane] / 2                                                                         \
                     : ((eFormat) == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR || (eFormat) == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR) \
                           ? ((u32Plane) == 0 ? (pu32Stride)[0] : (pu32Stride)[u32Plane] * 2)                             \
                           : (pu32Stride)[u32Plane])

void MI_SCL_DRVGETCFG_CombineHvspHVBlockCfg(MI_SCL_IMPL_BlockCfg_t *pstMainBlockCfg, MI_SCL_IMPL_BlockCfg_t *pstVBlockCfg,
                                              MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U16 u16HLoop = 0, u16VLoop = 0;
    MI_U16 u16Plane = 0, au16InAddrAlign[3] = {0}, au16OutAddrAlign[3] = {0};
    MI_SCL_IMPL_BlockCfg_t *pstHBlockCfgSave = NULL;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDbgInfo  = &pstCtx->stChnDbgInfo;

    pstHBlockCfgSave = CamOsMemAlloc(sizeof(MI_SCL_IMPL_BlockCfg_t));
    CamOsMemcpy(pstHBlockCfgSave, pstMainBlockCfg, sizeof(MI_SCL_IMPL_BlockCfg_t));
    HAL_SCL_CHIP_GetPlaneAlign(pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.eFormat, au16InAddrAlign);
    HAL_SCL_CHIP_GetPlaneAlign(pstCtx->astHalPipeRes[E_MHAL_SCL_OUTPUT_PORT0].stAttr.eFormat, au16OutAddrAlign);
    for (u16VLoop = 0; u16VLoop < pstVBlockCfg->u32BlockNum; u16VLoop++)
    {
        for (u16HLoop = 0; u16HLoop < pstMainBlockCfg->u32BlockNum; u16HLoop++)
        {
            MI_U16 u16BlockId = u16VLoop * pstMainBlockCfg->u32BlockNum + u16HLoop;

            if (u16VLoop != 0)
            {
                CamOsMemcpy(&pstMainBlockCfg->astBlkInfo[u16BlockId], &pstHBlockCfgSave->astBlkInfo[u16HLoop], sizeof(MI_SCL_IMPL_BlockInfo_t));
            }
            pstMainBlockCfg->astBlkInfo[u16BlockId].stPortCrop.u16Y = pstVBlockCfg->astBlkInfo[u16VLoop].stPortCrop.u16Y;
            pstMainBlockCfg->astBlkInfo[u16BlockId].stPortCrop.u16Height = pstVBlockCfg->astBlkInfo[u16VLoop].stPortCrop.u16Height;
            pstMainBlockCfg->astBlkInfo[u16BlockId].u16HvspInHeight = pstVBlockCfg->astBlkInfo[u16VLoop].u16HvspInHeight;
            pstMainBlockCfg->astBlkInfo[u16BlockId].u16HvspOutHeight = pstVBlockCfg->astBlkInfo[u16VLoop].u16HvspOutHeight;
            pstMainBlockCfg->astBlkInfo[u16BlockId].u16RdmaHeight = pstVBlockCfg->astBlkInfo[u16VLoop].u16RdmaHeight;
            pstMainBlockCfg->astBlkInfo[u16BlockId].u16WdmaHeight = pstVBlockCfg->astBlkInfo[u16VLoop].u16WdmaHeight;
            pstMainBlockCfg->astBlkInfo[u16BlockId].u32HvspIniFactorVe = pstVBlockCfg->astBlkInfo[u16VLoop].u32HvspIniFactorVe;
            for (u16Plane = 0; u16Plane < 3; u16Plane++)
            {
                if (au16InAddrAlign[u16Plane])
                {
                    pstMainBlockCfg->astBlkInfo[u16BlockId].u32RdmaStartAddrOffset[u16Plane] += pstVBlockCfg->astBlkInfo[u16VLoop].u32RdmaStartAddrOffset[u16Plane];
                }
                if (au16OutAddrAlign[u16Plane])
                {
                    pstMainBlockCfg->astBlkInfo[u16BlockId].u32WdmaStartAddrOffset[u16Plane] += pstVBlockCfg->astBlkInfo[u16VLoop].u32WdmaStartAddrOffset[u16Plane];
                }
            }
        }
    }
    MI_SCL_DBG(88, pstChnDbgInfo->u32Dbglev, MI_SCL_CHN_DBG_BLOCKBASE, "pstMainBlockCfg->u32BlockNum %d   pstVBlockCfg->u32BlockNum %d \n",
               pstMainBlockCfg->u32BlockNum,
               pstVBlockCfg->u32BlockNum);
    pstMainBlockCfg->u32BlockNum = pstMainBlockCfg->u32BlockNum * pstVBlockCfg->u32BlockNum;
    MI_SCL_DBG(93, pstChnDbgInfo->u32Dbglev, MI_SCL_CHN_DBG_BLOCKBASE, "--------------------------- final block info, num[%d]----------------------  \n",
               pstMainBlockCfg->u32BlockNum);
    for (u16HLoop = 0; u16HLoop < pstMainBlockCfg->u32BlockNum; u16HLoop++)
    {
        MI_SCL_DBG(98, pstChnDbgInfo->u32Dbglev, MI_SCL_CHN_DBG_BLOCKBASE, "------------------final block[%d]------------------\n",
                   u16HLoop);
        MI_SCL_DBG(100, pstChnDbgInfo->u32Dbglev, MI_SCL_CHN_DBG_BLOCKBASE, "OBKWN(WDMA_WIDTH)[%d], OBKWHN(WDMA_HEIGHT)[%d]\n",
                   pstMainBlockCfg->astBlkInfo[u16HLoop].u16WdmaWidth,
                   pstMainBlockCfg->astBlkInfo[u16HLoop].u16WdmaHeight);
        MI_SCL_DBG(103, pstChnDbgInfo->u32Dbglev, MI_SCL_CHN_DBG_BLOCKBASE, "RDMA_WIDTH[%d] RDMA_HEIGHT[%d]\n",
                   pstMainBlockCfg->astBlkInfo[u16HLoop].u16RdmaWidth,
                   pstMainBlockCfg->astBlkInfo[u16HLoop].u16RdmaHeight);
        MI_SCL_DBG(106, pstChnDbgInfo->u32Dbglev, MI_SCL_CHN_DBG_BLOCKBASE, "^pi Ho[%d] Ve[%d]\n",
                   pstMainBlockCfg->astBlkInfo[u16HLoop].u32HvspIniFactorHo,
                   pstMainBlockCfg->astBlkInfo[u16HLoop].u32HvspIniFactorVe);
        MI_SCL_DBG(110, pstChnDbgInfo->u32Dbglev, MI_SCL_CHN_DBG_BLOCKBASE, "HVSP Inwidth[%d] Outwidth[%d]\n",
                   pstMainBlockCfg->astBlkInfo[u16HLoop].u16HvspInWidth,
                   pstMainBlockCfg->astBlkInfo[u16HLoop].u16HvspOutWidth);
        MI_SCL_DBG(113, pstChnDbgInfo->u32Dbglev, MI_SCL_CHN_DBG_BLOCKBASE, "HVSP Inheight[%d] Outheight[%d]\n",
                   pstMainBlockCfg->astBlkInfo[u16HLoop].u16HvspInHeight,
                   pstMainBlockCfg->astBlkInfo[u16HLoop].u16HvspOutHeight);
        MI_SCL_DBG(117, pstChnDbgInfo->u32Dbglev, MI_SCL_CHN_DBG_BLOCKBASE, "H crop_str[%d] crop_end[%d]\n",
                   pstMainBlockCfg->astBlkInfo[u16HLoop].stPortCrop.u16X,
                   pstMainBlockCfg->astBlkInfo[u16HLoop].stPortCrop.u16Width);
        MI_SCL_DBG(120, pstChnDbgInfo->u32Dbglev, MI_SCL_CHN_DBG_BLOCKBASE, "V crop_str[%d] crop_end[%d]\n",
                   pstMainBlockCfg->astBlkInfo[u16HLoop].stPortCrop.u16Y,
                   pstMainBlockCfg->astBlkInfo[u16HLoop].stPortCrop.u16Height);
        MI_SCL_DBG(124, pstChnDbgInfo->u32Dbglev, MI_SCL_CHN_DBG_BLOCKBASE, "RDMA start address(%x, %x, %x)\n",
                   pstMainBlockCfg->astBlkInfo[u16HLoop].u32RdmaStartAddrOffset[0],
                   pstMainBlockCfg->astBlkInfo[u16HLoop].u32RdmaStartAddrOffset[1],
                   pstMainBlockCfg->astBlkInfo[u16HLoop].u32RdmaStartAddrOffset[2]);
        MI_SCL_DBG(128, pstChnDbgInfo->u32Dbglev, MI_SCL_CHN_DBG_BLOCKBASE, "WDMA start address(%x, %x, %x)\n",
                   pstMainBlockCfg->astBlkInfo[u16HLoop].u32WdmaStartAddrOffset[0],
                   pstMainBlockCfg->astBlkInfo[u16HLoop].u32WdmaStartAddrOffset[1],
                   pstMainBlockCfg->astBlkInfo[u16HLoop].u32WdmaStartAddrOffset[2]);
        MI_SCL_DBG(132, pstChnDbgInfo->u32Dbglev, MI_SCL_CHN_DBG_BLOCKBASE, "------------------final block[%d] end---------------\n\n",
                   u16HLoop);
    }
    CamOsMemRelease(pstHBlockCfgSave);
}

void MI_SCL_DRVGETCFG_CombineDdaHVBlockCfg(MI_SCL_IMPL_BlockCfg_t *pstMainBlockCfg, MI_SCL_IMPL_BlockCfg_t *pstVBlockCfg,
                                              MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U16 u16HLoop = 0, u16VLoop = 0;
    MI_U16 u16Plane = 0, au16InAddrAlign[3] = {0}, au16OutAddrAlign[3] = {0};
    MI_SCL_IMPL_BlockCfg_t *pstHBlockCfgSave = NULL;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDbgInfo  = &pstCtx->stChnDbgInfo;

    pstHBlockCfgSave = CamOsMemAlloc(sizeof(MI_SCL_IMPL_BlockCfg_t));
    CamOsMemcpy(pstHBlockCfgSave, pstMainBlockCfg, sizeof(MI_SCL_IMPL_BlockCfg_t));
    HAL_SCL_CHIP_GetPlaneAlign(pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.eFormat, au16InAddrAlign);
    HAL_SCL_CHIP_GetPlaneAlign(pstCtx->astHalPipeRes[E_MHAL_SCL_OUTPUT_PORT0].stAttr.eFormat, au16OutAddrAlign);
    for (u16VLoop = 0; u16VLoop < pstVBlockCfg->u32BlockNum; u16VLoop++)
    {
        for (u16HLoop = 0; u16HLoop < pstMainBlockCfg->u32BlockNum; u16HLoop++)
        {
            MI_U16 u16BlockId = u16VLoop * pstMainBlockCfg->u32BlockNum + u16HLoop;

            if (u16VLoop != 0)
            {
                CamOsMemcpy(&pstMainBlockCfg->astBlkInfo[u16BlockId], &pstHBlockCfgSave->astBlkInfo[u16HLoop], sizeof(MI_SCL_IMPL_BlockInfo_t));
            }
            pstMainBlockCfg->astBlkInfo[u16BlockId].stPortCrop.u16Y = pstVBlockCfg->astBlkInfo[u16VLoop].stPortCrop.u16Y;
            pstMainBlockCfg->astBlkInfo[u16BlockId].stPortCrop.u16Height = pstVBlockCfg->astBlkInfo[u16VLoop].stPortCrop.u16Height;
            pstMainBlockCfg->astBlkInfo[u16BlockId].u16DdaInHeight = pstVBlockCfg->astBlkInfo[u16VLoop].u16DdaInHeight;
            pstMainBlockCfg->astBlkInfo[u16BlockId].u16DdaOutHeight = pstVBlockCfg->astBlkInfo[u16VLoop].u16DdaOutHeight;
            pstMainBlockCfg->astBlkInfo[u16BlockId].u16RdmaHeight = pstVBlockCfg->astBlkInfo[u16VLoop].u16RdmaHeight;
            pstMainBlockCfg->astBlkInfo[u16BlockId].u16WdmaHeight = pstVBlockCfg->astBlkInfo[u16VLoop].u16WdmaHeight;
            pstMainBlockCfg->astBlkInfo[u16BlockId].u16DdaIniFactorVe = pstVBlockCfg->astBlkInfo[u16VLoop].u16DdaIniFactorVe;
            for (u16Plane = 0; u16Plane < 3; u16Plane++)
            {
                if (au16InAddrAlign[u16Plane])
                {
                    pstMainBlockCfg->astBlkInfo[u16BlockId].u32RdmaStartAddrOffset[u16Plane] += pstVBlockCfg->astBlkInfo[u16VLoop].u32RdmaStartAddrOffset[u16Plane];
                }
                if (au16OutAddrAlign[u16Plane])
                {
                    pstMainBlockCfg->astBlkInfo[u16BlockId].u32WdmaStartAddrOffset[u16Plane] += pstVBlockCfg->astBlkInfo[u16VLoop].u32WdmaStartAddrOffset[u16Plane];
                }
            }
        }
    }
    pstMainBlockCfg->u32BlockNum = pstMainBlockCfg->u32BlockNum * pstVBlockCfg->u32BlockNum;
    MI_SCL_DBG(200, pstChnDbgInfo->u32Dbglev, MI_SCL_CHN_DBG_BLOCKBASE, "--------------------------- final block info, num[%d]----------------------  \n",
               pstMainBlockCfg->u32BlockNum);
    for (u16HLoop = 0; u16HLoop < pstMainBlockCfg->u32BlockNum; u16HLoop++)
    {
        MI_SCL_DBG(205, pstChnDbgInfo->u32Dbglev, MI_SCL_CHN_DBG_BLOCKBASE, "------------------final block[%d]------------------\n",
                   u16HLoop);
        MI_SCL_DBG(207, pstChnDbgInfo->u32Dbglev, MI_SCL_CHN_DBG_BLOCKBASE, "OBKWN(WDMA_WIDTH)[%d], OBKWHN(WDMA_HEIGHT)[%d]\n",
                   pstMainBlockCfg->astBlkInfo[u16HLoop].u16WdmaWidth,
                   pstMainBlockCfg->astBlkInfo[u16HLoop].u16WdmaHeight);
        MI_SCL_DBG(210, pstChnDbgInfo->u32Dbglev, MI_SCL_CHN_DBG_BLOCKBASE, "RDMA_WIDTH[%d] RDMA_HEIGHT[%d]\n",
                   pstMainBlockCfg->astBlkInfo[u16HLoop].u16RdmaWidth,
                   pstMainBlockCfg->astBlkInfo[u16HLoop].u16RdmaHeight);
        MI_SCL_DBG(213, pstChnDbgInfo->u32Dbglev, MI_SCL_CHN_DBG_BLOCKBASE, "^pi Ho[%d] Ve[%d]\n",
                   pstMainBlockCfg->astBlkInfo[u16HLoop].u16DdaIniFactorHo,
                   pstMainBlockCfg->astBlkInfo[u16HLoop].u16DdaIniFactorVe);
        MI_SCL_DBG(217, pstChnDbgInfo->u32Dbglev, MI_SCL_CHN_DBG_BLOCKBASE, "DDa Inwidth[%d] Outwidth[%d]\n",
                   pstMainBlockCfg->astBlkInfo[u16HLoop].u16DdaInWidth,
                   pstMainBlockCfg->astBlkInfo[u16HLoop].u16DdaOutWidth);
        MI_SCL_DBG(220, pstChnDbgInfo->u32Dbglev, MI_SCL_CHN_DBG_BLOCKBASE, "DDA Inheight[%d] Outheight[%d]\n",
                   pstMainBlockCfg->astBlkInfo[u16HLoop].u16DdaInHeight,
                   pstMainBlockCfg->astBlkInfo[u16HLoop].u16DdaOutHeight);
        MI_SCL_DBG(224, pstChnDbgInfo->u32Dbglev, MI_SCL_CHN_DBG_BLOCKBASE, "H crop_str[%d] crop_end[%d]\n",
                   pstMainBlockCfg->astBlkInfo[u16HLoop].stPortCrop.u16X,
                   pstMainBlockCfg->astBlkInfo[u16HLoop].stPortCrop.u16Width);
        MI_SCL_DBG(227, pstChnDbgInfo->u32Dbglev, MI_SCL_CHN_DBG_BLOCKBASE, "V crop_str[%d] crop_end[%d]\n",
                   pstMainBlockCfg->astBlkInfo[u16HLoop].stPortCrop.u16Y,
                   pstMainBlockCfg->astBlkInfo[u16HLoop].stPortCrop.u16Height);
        MI_SCL_DBG(231, pstChnDbgInfo->u32Dbglev, MI_SCL_CHN_DBG_BLOCKBASE, "RDMA start address(%x, %x, %x)\n",
                   pstMainBlockCfg->astBlkInfo[u16HLoop].u32RdmaStartAddrOffset[0],
                   pstMainBlockCfg->astBlkInfo[u16HLoop].u32RdmaStartAddrOffset[1],
                   pstMainBlockCfg->astBlkInfo[u16HLoop].u32RdmaStartAddrOffset[2]);
        MI_SCL_DBG(235, pstChnDbgInfo->u32Dbglev, MI_SCL_CHN_DBG_BLOCKBASE, "WDMA start address(%x, %x, %x)\n",
                   pstMainBlockCfg->astBlkInfo[u16HLoop].u32WdmaStartAddrOffset[0],
                   pstMainBlockCfg->astBlkInfo[u16HLoop].u32WdmaStartAddrOffset[1],
                   pstMainBlockCfg->astBlkInfo[u16HLoop].u32WdmaStartAddrOffset[2]);
        MI_SCL_DBG(239, pstChnDbgInfo->u32Dbglev, MI_SCL_CHN_DBG_BLOCKBASE, "------------------final block[%d] end---------------\n\n",
                   u16HLoop);
    }
    CamOsMemRelease(pstHBlockCfgSave);
}

#define MI_SCL_DDA_FUNC_EN       3
#define MI_SCL_DDA_H_RATIO_NUM   4
#define MI_SCL_DDA_H_RATIO_DEN   5
#define MI_SCL_DDA_V_RATIO_NUM   6
#define MI_SCL_DDA_V_RATIO_DEN   7
#define MI_SCL_HVSP_FUNC_BYPASS  8

#define MI_SCL_IS_BILINEAR(eMhalFilterType)                          \
    ({                                                               \
        MI_BOOL _bRet = FALSE;                                       \
        if ((eMhalFilterType) == E_MHAL_SCL_FILTER_AUTO              \
            || (eMhalFilterType) == E_MHAL_SCL_FILTER_BILINEAR)      \
        {                                                            \
            _bRet = TRUE;                                            \
        }                                                            \
        _bRet;                                                       \
    })

#define MI_SCL_HVSP_LINEBUF(enPortId) ((enPortId) < E_MHAL_SCL_OUTPUT_PORT2 ? 1920 : 640)

void MI_SCL_DRVGETCFG_GetDdaCfg(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MHalSclDdaHvspConfig_t *pstSize      = &pstChnRes->astHalPipeRes[enPortId].stDdaHvspCfg;
    MI_U16 u16InW                        = 0;
    MI_U16 u16OutW                       = 0;
    MI_U16 u16InH                        = 0;
    MI_U16 u16OutH                       = 0;
    MI_U32 u32HvspRatio                  = 0;
    MI_U16 u16Linebuf                    = MI_SCL_HVSP_LINEBUF(enPortId);
    MI_SCL_IMPL_PipeAttr_t *pstOutPipeAttr = &pstChnRes->astHalPipeRes[enPortId].stAttr;
    MI_SCL_IMPL_PipeAttr_t *pstInPipeAttr  = &pstChnRes->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr;
    MI_U16 u16useVDDA = FALSE;
    MI_U16 u16useHDDA = FALSE;

    pstChnRes->bUseDDA = FALSE;
    if (pstOutPipeAttr->bCropEn)
    {
        u16InW = pstOutPipeAttr->stPreCrop.u16Width;
        u16InH = pstOutPipeAttr->stPreCrop.u16Height;
    }
    else
    {
        u16InW = pstInPipeAttr->stSize.u16Width;
        u16InH = pstInPipeAttr->stSize.u16Height;
    }
    pstSize->u16DdaInW  = u16InW;
    pstSize->u16DdaInH  = u16InH;
    pstSize->u16DdaOutW = u16InW;
    pstSize->u16DdaOutH = u16InH;
    u16OutW             = pstOutPipeAttr->stSize.u16Width;
    u16OutH             = pstOutPipeAttr->stSize.u16Height;
    if (gp_stSclModDbgParams->pstModuleDbgAttr->au8Func[MI_SCL_DDA_FUNC_EN])
    {
        if (MI_SCL_IS_BILINEAR(pstOutPipeAttr->eMhalFilterType))
        {
            u32HvspRatio = CamOsMathDivU64((MI_U64)u16InW << 20, u16OutW, NULL);
            if (u32HvspRatio > (gp_stSclModDbgParams->pstModuleDbgAttr->au8Func[MI_SCL_DDA_H_RATIO_NUM] << 20)
                                   / gp_stSclModDbgParams->pstModuleDbgAttr->au8Func[MI_SCL_DDA_H_RATIO_DEN])
            {
                pstSize->u16DdaOutW = u16OutW;
                u16useHDDA          = TRUE;
            }
            u32HvspRatio = CamOsMathDivU64((MI_U64)u16InH << 20, u16OutH, NULL);
            if (u32HvspRatio > (gp_stSclModDbgParams->pstModuleDbgAttr->au8Func[MI_SCL_DDA_V_RATIO_NUM] << 20)
                                   / gp_stSclModDbgParams->pstModuleDbgAttr->au8Func[MI_SCL_DDA_V_RATIO_DEN])
            {
                pstSize->u16DdaOutH = u16OutH;
                u16useVDDA          = TRUE;
            }
        }
        pstSize->bDdaLineBufMd = FALSE;
        if (pstSize->u16DdaOutH < u16InH)
        {
            if (HAL_SCL_PLATFORM_SupportDDALineBufMd(pstSize, u16Linebuf))
            {
                pstSize->bDdaLineBufMd = TRUE;
            }
            else
            {
                u16Linebuf = u16Linebuf / 2;
            }
        }
        else if (MI_SCL_IS_BILINEAR(pstOutPipeAttr->eMhalFilterType))
        {
            u16Linebuf = u16Linebuf * 2;
        }
    }
    pstSize->u16DdaOutW = pstSize->u16DdaOutW > u16Linebuf ? u16Linebuf : pstSize->u16DdaOutW;
    pstSize->u16DdaOutW = gp_stSclModDbgParams->pstModuleDbgAttr->u32DdaOutW ? gp_stSclModDbgParams->pstModuleDbgAttr->u32DdaOutW : pstSize->u16DdaOutW;
    pstSize->u16DdaOutH = gp_stSclModDbgParams->pstModuleDbgAttr->u32DdaOutH ? gp_stSclModDbgParams->pstModuleDbgAttr->u32DdaOutH : pstSize->u16DdaOutH;
    if (!pstSize->bDdaLineBufMd)
    {
        pstSize->u16DdaOutW = pstSize->u16DdaOutW / 2 * 2;
    }
    if (pstChnRes->bBlockBase)
    {
        u16Linebuf = MI_SCL_HVSP_LINEBUF(enPortId);
        if (u16useHDDA && u16useVDDA)
        {
            pstChnRes->bUseDDA = TRUE;
        }
        if (u16useHDDA && u16InH >= u16OutH)
        {
            pstChnRes->bUseDDA = TRUE;
        }
        if (u16useVDDA && u16InW >= u16OutW)
        {
            pstChnRes->bUseDDA = TRUE;
        }
        if (pstChnRes->bUseDDA)
        {
            pstSize->bDdaLineBufMd = TRUE;
            pstSize->u16DdaOutW    = u16OutW;
            pstSize->u16DdaOutH    = u16OutH;
            HAL_SCL_CHIP_GetDdaHBlockBaseCfg(enPortId, pstChnRes, u16Linebuf);
            HAL_SCL_CHIP_GetDdaVBlockBaseCfg(enPortId, pstChnRes, u16Linebuf);
            MI_SCL_DRVGETCFG_CombineDdaHVBlockCfg(&pstChnRes->astBlockCfg[enPortId], &pstChnRes->astVBlockCfg[enPortId], pstChnRes);
        }
        else
        {
            pstSize->bDdaLineBufMd = FALSE;
            pstSize->u16DdaOutW    = u16InW;
            pstSize->u16DdaOutH    = u16InH;
        }
    }
    DBG_INFO(395, " Port [%d] Size [%d, %d]\n", enPortId, pstSize->u16DdaOutW, pstSize->u16DdaOutH);
}

static MI_BOOL _MI_SCL_DRVGETCFG_GetHvspEn(MHalSclDmaPort_e enPortId, MHALSclHvspSramDumpType_e enType, MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_U16 u16In  = 0;
    MI_U16 u16Out = 0;

    if (enType == E_MHAL_SCL_HVSP_SRAM_DUMP_0_H)
    {
        u16In  = pstChnRes->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaOutW;
        u16Out = pstChnRes->astHalPipeRes[enPortId].stAttr.stSize.u16Width;
    }
    else
    {
        u16In  = pstChnRes->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaOutH;
        u16Out = pstChnRes->astHalPipeRes[enPortId].stAttr.stSize.u16Height;
    }
    if (u16In == u16Out && MI_SCL_IS_BILINEAR(pstChnRes->astHalPipeRes[enPortId].stAttr.eMhalFilterType))
    {
        return pstChnRes->bBlockBase && !pstChnRes->bUseDDA;
    }

    return TRUE;
}

static MI_U8 _MI_SCL_DRVGETCFG_GetHvspFixedTblId(MHalSclDmaPort_e enPortId, MHALSclHvspSramDumpType_e enType, MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_SCL_IMPL_PipeRes_t *pstPipeRes = &pstChnRes->astHalPipeRes[enPortId];
    MI_U32 u32Ratio;

    if (enType == E_MHAL_SCL_HVSP_SRAM_DUMP_0_H)
    {
        u32Ratio = pstPipeRes->stDdaHvspCfg.u32HvspHRatio;
    }
    else
    {
        u32Ratio = pstPipeRes->stDdaHvspCfg.u32HvspVRatio;
    }

    if (u32Ratio < 0x80000)
    {
        return 1;
    }
    else if (u32Ratio < 0xAAAAA)
    {
        return 2;
    }
    else if (u32Ratio < 0x100000)
    {
        return 3;
    }
    else if (u32Ratio < 0x140000)
    {
        return 5;
    }
    else if (u32Ratio < 0x155555)
    {
        return 6;
    }

    return 7;
}

void MI_SCL_DRVGETCFG_GetHvspCfg(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_SCL_IMPL_PipeRes_t *pstPipeRes = &pstChnRes->astHalPipeRes[enPortId];
    MHalSclDdaHvspConfig_t *stCfg = &pstPipeRes->stDdaHvspCfg;

    stCfg->u32HvspHRatio = CamOsMathDivU64((MI_U64)stCfg->u16DdaOutW << 20, pstPipeRes->stAttr.stSize.u16Width, NULL);
    stCfg->u32HvspVRatio = CamOsMathDivU64((MI_U64)stCfg->u16DdaOutH << 20, pstPipeRes->stAttr.stSize.u16Height, NULL);
    stCfg->bHvspHEn = _MI_SCL_DRVGETCFG_GetHvspEn(enPortId, E_MHAL_SCL_HVSP_SRAM_DUMP_0_H, pstChnRes);
    stCfg->bHvspVEn = _MI_SCL_DRVGETCFG_GetHvspEn(enPortId, E_MHAL_SCL_HVSP_SRAM_DUMP_0_V, pstChnRes);
    stCfg->bLineBufMd = FALSE;
    if (pstChnRes->bBlockBase)
    {
        stCfg->u32HvspHRatio     = CamOsMathDivU64((MI_S64)(stCfg->u16DdaOutW - 1) << 20, pstPipeRes->stAttr.stSize.u16Width - 1, NULL);
        stCfg->u32HvspVRatio     = CamOsMathDivU64((MI_S64)(stCfg->u16DdaOutH - 1) << 20, pstPipeRes->stAttr.stSize.u16Height - 1, NULL);
        stCfg->bHvspHFixedTblEn  = TRUE;
        stCfg->u8HvspHFixedTblId = _MI_SCL_DRVGETCFG_GetHvspFixedTblId(enPortId, E_MHAL_SCL_HVSP_SRAM_DUMP_0_H, pstChnRes);
        stCfg->bHvspHBicubicEn   = TRUE;
        stCfg->bHvspVFixedTblEn  = TRUE;
        stCfg->u8HvspVFixedTblId = _MI_SCL_DRVGETCFG_GetHvspFixedTblId(enPortId, E_MHAL_SCL_HVSP_SRAM_DUMP_0_V, pstChnRes);
        stCfg->bHvspVBicubicEn   = TRUE;
        if (g_stSclModRes.au32FilterTblState[enPortId] & 0x2)
        {
            if ((g_stSclModRes.abForceUp[enPortId] && pstPipeRes->stAttr.stSize.u16Width < stCfg->u16DdaOutW)
                || (!g_stSclModRes.abForceUp[enPortId] && pstPipeRes->stAttr.stSize.u16Width > stCfg->u16DdaOutW))
            {
                stCfg->bHvspHFixedTblEn = TRUE;
                stCfg->bHvspHBicubicEn = TRUE;
            }
            else
            {
                stCfg->bHvspHFixedTblEn = FALSE;
                stCfg->bHvspHBicubicEn = TRUE;
            }
            if ((g_stSclModRes.abForceUp[enPortId] && pstPipeRes->stAttr.stSize.u16Height < stCfg->u16DdaOutH)
                || (!g_stSclModRes.abForceUp[enPortId] && pstPipeRes->stAttr.stSize.u16Height > stCfg->u16DdaOutH))
            {
                stCfg->bHvspVFixedTblEn = TRUE;
                stCfg->bHvspVBicubicEn = TRUE;
            }
            else
            {
                stCfg->bHvspVFixedTblEn = FALSE;
                stCfg->bHvspVBicubicEn = TRUE;
            }
        }
        if (stCfg->bHvspHEn == TRUE || stCfg->bHvspVEn == TRUE)
        {
            stCfg->bHvspBypassEn = FALSE;
            stCfg->bVspBypassEn  = FALSE;
            HAL_SCL_CHIP_GetHspBlockBaseCfg(enPortId, pstChnRes);
            HAL_SCL_CHIP_GetVspBlockBaseCfg(enPortId, pstChnRes);
            MI_SCL_DRVGETCFG_CombineHvspHVBlockCfg(&pstChnRes->astBlockCfg[enPortId], &pstChnRes->astVBlockCfg[enPortId], pstChnRes);
        }
        else
        {
            stCfg->bHvspBypassEn = TRUE;
            stCfg->bVspBypassEn  = TRUE;
        }
        DBG_KMSG(555, "enPortId[%d],hvspin [%d,%d],hvspout[%d,%d] en[%d,%d] bypass[%d,%d]\n", enPortId, stCfg->u16DdaOutW, stCfg->u16DdaOutH,
                 pstPipeRes->stAttr.stSize.u16Width, pstPipeRes->stAttr.stSize.u16Height, stCfg->bHvspHEn, stCfg->bHvspVEn, stCfg->bHvspBypassEn,
                 stCfg->bVspBypassEn);
        return;
    }
    if (g_stSclModRes.au32FilterTblState[enPortId] & 0x2)
    {
        if ((g_stSclModRes.abForceUp[enPortId] && pstPipeRes->stAttr.stSize.u16Width < stCfg->u16DdaOutW)
            || (!g_stSclModRes.abForceUp[enPortId] && pstPipeRes->stAttr.stSize.u16Width > stCfg->u16DdaOutW))
        {
            stCfg->bHvspHFixedTblEn = TRUE;
            stCfg->bHvspHBicubicEn = TRUE;
        }
        else
        {
            stCfg->bHvspHFixedTblEn = FALSE;
            stCfg->bHvspHBicubicEn = TRUE;
        }
        if ((g_stSclModRes.abForceUp[enPortId] && pstPipeRes->stAttr.stSize.u16Height < stCfg->u16DdaOutH)
            || (!g_stSclModRes.abForceUp[enPortId] && pstPipeRes->stAttr.stSize.u16Height > stCfg->u16DdaOutH))
        {
            stCfg->bHvspVFixedTblEn = TRUE;
            stCfg->bHvspVBicubicEn = TRUE;
        }
        else
        {
            stCfg->bHvspVFixedTblEn = FALSE;
            stCfg->bHvspVBicubicEn = TRUE;
        }
    }
    else if (pstPipeRes->stAttr.eMhalFilterType == E_MHAL_SCL_FILTER_SELFDEFINED)
    {
        stCfg->bHvspHFixedTblEn = FALSE;
        stCfg->bHvspVFixedTblEn = FALSE;
        stCfg->bHvspHBicubicEn = TRUE;
        stCfg->bHvspVBicubicEn = TRUE;
    }
    else if (pstPipeRes->stAttr.eMhalFilterType == E_MHAL_SCL_FILTER_BILINEAR)
    {
        stCfg->bHvspHFixedTblEn = FALSE;
        stCfg->bHvspVFixedTblEn = FALSE;
        stCfg->bHvspHBicubicEn = FALSE;
        stCfg->bHvspVBicubicEn = FALSE;
    }
    else
    {
        stCfg->bHvspHFixedTblEn = TRUE;
        stCfg->bHvspVFixedTblEn = TRUE;
        stCfg->bHvspHBicubicEn = TRUE;
        stCfg->bHvspVBicubicEn = TRUE;
    }

    if (stCfg->u16DdaOutW > MI_SCL_HVSP_LINEBUF(enPortId))
    {
        stCfg->bHvspVFixedTblEn = FALSE;
        stCfg->bHvspVBicubicEn = FALSE;
        stCfg->bLineBufMd = TRUE;
    }
    if (stCfg->bHvspHFixedTblEn)
    {
        stCfg->u8HvspHFixedTblId = _MI_SCL_DRVGETCFG_GetHvspFixedTblId(enPortId, E_MHAL_SCL_HVSP_SRAM_DUMP_0_H, pstChnRes);
    }
    if (stCfg->bHvspVFixedTblEn)
    {
        stCfg->u8HvspVFixedTblId = _MI_SCL_DRVGETCFG_GetHvspFixedTblId(enPortId, E_MHAL_SCL_HVSP_SRAM_DUMP_0_V, pstChnRes);
    }
    stCfg->bHvspBypassEn = (stCfg->u32HvspHRatio == MI_SCL_HVSP_RATIO_1X && stCfg->u32HvspVRatio == MI_SCL_HVSP_RATIO_1X)
                                ? gp_stSclModDbgParams->pstModuleDbgAttr->au8Func[MI_SCL_HVSP_FUNC_BYPASS] == TRUE
                                : FALSE;
    stCfg->bVspBypassEn = stCfg->bDdaLineBufMd;
}

void MI_SCL_DRVGETCFG_GetBufCfg(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_SCL_IMPL_PipeRes_t *pstPipeRes = &pstChnRes->astHalPipeRes[enPortId];
    MHalVideoBufferInfo_t *pstBufInfo = &pstChnRes->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo;
    MI_U16 u16Plane                   = 0;

    CamOsMemset(pstBufInfo->u32StartMirrorAddrShift, 0, sizeof(pstBufInfo->u32StartMirrorAddrShift));
    if (enPortId == E_MHAL_SCL_PORT_MAX)
    {
        DBG_ERR(666, "enPortID beyond max,invalid param!\n");
        return;
    }
    if (pstPipeRes->stAttr.bFlip)
    {
        pstBufInfo->u64PhyAddr[0] += pstBufInfo->u32Stride[0] * (pstPipeRes->stAttr.stSize.u16Height - 1);
        switch (pstPipeRes->stAttr.eFormat)
        {
            case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
                pstBufInfo->u64PhyAddr[1] += pstBufInfo->u32Stride[1] * (pstPipeRes->stAttr.stSize.u16Height - 1);
                break;
            case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
            case E_MI_SYS_PIXEL_FRAME_YUV_TILE_420:
            case E_MI_SYS_PIXEL_FRAME_GRAY8:
                pstBufInfo->u64PhyAddr[1] += pstBufInfo->u32Stride[1] * ((pstPipeRes->stAttr.stSize.u16Height >> 1) - 1);
                break;
            case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
                pstBufInfo->u64PhyAddr[1] += pstBufInfo->u32Stride[1] * (pstPipeRes->stAttr.stSize.u16Height - 1);
                pstBufInfo->u64PhyAddr[2] += pstBufInfo->u32Stride[2] * (pstPipeRes->stAttr.stSize.u16Height - 1);
                break;
            case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
                pstBufInfo->u64PhyAddr[1] += pstBufInfo->u32Stride[1] * ((pstPipeRes->stAttr.stSize.u16Height >> 1) - 1);
                pstBufInfo->u64PhyAddr[2] += pstBufInfo->u32Stride[2] * ((pstPipeRes->stAttr.stSize.u16Height >> 1) - 1);
                break;
            default:
                break;
        }
    }

    if (pstPipeRes->stAttr.bMirror)
    {
        MI_U32 u32Width     = pstPipeRes->stAttr.stSize.u16Width;
        MI_U32 u32BaseShift = 0;

        for (u16Plane = 0; u16Plane < 3; u16Plane++)
        {
            if (pstBufInfo->u32Stride[u16Plane] == 0)
            {
                continue;
            }
            switch (pstPipeRes->stAttr.eFormat)
            {
                case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
                case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
                case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
                case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
                    u32BaseShift = ALIGN_UP_DIV(u32Width, 8) * 2;
                    break;
                case E_MI_SYS_PIXEL_FRAME_ARGB8888:
                case E_MI_SYS_PIXEL_FRAME_ABGR8888:
                case E_MI_SYS_PIXEL_FRAME_BGRA8888:
                    u32BaseShift = ALIGN_UP_DIV(u32Width, 4) * 4;
                    break;
                case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
                case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
                    u32BaseShift = u16Plane == 0 ? ALIGN_UP_DIV(u32Width, 32) : ALIGN_UP_DIV(u32Width, 32) / 2;
                    break;
                default:
                    u32BaseShift = ALIGN_UP_DIV(u32Width, 16);
                    break;
            }
            pstBufInfo->u64PhyAddr[u16Plane] += u32BaseShift - 1;
            pstBufInfo->u32StartMirrorAddrShift[u16Plane] = u32BaseShift;
        }
    }

    pstPipeRes->stLineOffset.bEn = pstBufInfo->u32Stride[0] != pstPipeRes->stAttr.stSize.u16Width;
    for (u16Plane = 0; u16Plane < 3; u16Plane++)
    {
        pstPipeRes->stLineOffset.u16Val[u16Plane] = MI_SCL_GET_LINE_OFFSET(pstPipeRes->stAttr.eFormat, pstBufInfo->u32Stride, u16Plane);
    }
    DBG_INFO(798, "Port [%d] Buf addr [%llx %llx %llx] LnOffsetEn [%d] LnOffset [%d %d %d]\n", enPortId, pstBufInfo->u64PhyAddr[0],
             pstBufInfo->u64PhyAddr[1], pstBufInfo->u64PhyAddr[2], pstPipeRes->stLineOffset.bEn, pstPipeRes->stLineOffset.u16Val[0],
             pstPipeRes->stLineOffset.u16Val[1], pstPipeRes->stLineOffset.u16Val[2]);
}
