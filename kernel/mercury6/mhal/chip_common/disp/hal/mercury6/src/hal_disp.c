#define _HAL_DISP_C_

#include "hal_disp_op2.c"
#include "hal_disp_mace.c"
#include "hal_disp_color.c"
#include "hal_disp_mop.c"
#include "hal_disp_mop_if.c"
#include "hal_disp_utility.c"
#include "disp_hpq/hal_disp_hpq_main.c"
#include "disp_hpq/drv_disp_hpq_quality_mode.c"
#include "disp_hpq/hal_disp_hpq_if.c"
#include "disp_hpq/drv_disp_hpq_bin.c"
#include "disp_hpq/hal_disp_hpq.c"
#include "hal_disp_clk.c"
#include "hal_disp_dma.c"
#include "hal_disp_dma_if.c"
#include "hal_disp_picture_if.c"
#include "hal_disp_vga_timing_tbl.c"
#include "hal_disp_hdmitx_atop_tbl.c"
#include "hal_disp_cvbs_timing_tbl.c"

#include "cam_os_wrapper.h"
#include "../../../drv/disp/inc/linux/drv_disp_os_header.h"
#include "../../pub/disp_debug.h"
#include "../inc/hal_disp_util.h"
#include "../../pub/hal_disp_st.h"
#include "../pub/hal_disp.h"
#include "../../../drv/disp/inc/drv_disp_ctx.h"
#include "../../../../common/mhal_common.h"
#include "../../../drv/disp/inc/drv_disp_os.h"

#define HAL_DISP_UTILITY_CMDQ_ID_DEVICE0 0
#define HAL_DISP_UTILITY_CMDQ_ID_DEVICE1 1
#define HAL_DISP_UTILITY_CMDQ_ID_DMA     2

#define HAL_DISP_DEVICE_ID_0 0
#define HAL_DISP_DEVICE_ID_1 1
#define HAL_DISP_DMA_ID_0    0

void __HalDispGetCmdqCtxByDevId(DrvDispCtxConfig_t *pstDispCtx, long unsigned int u32DevId, void **pCmdqCtx)
{
    long int s32CmdqId = -1;

    if (HalDispGetCmdqIdByDevId(u32DevId, &s32CmdqId))
    {
        *pCmdqCtx = pstDispCtx->pstCtxContain->pstHalHwContain->pvCmdqCtx[s32CmdqId];
    }
    else
    {
        *pCmdqCtx = NULL;
        DISP_ERR("%s %d, UnSupport DevId %d \n", __FUNCTION__, 72, u32DevId);
    }
}

void __HalDispGetCmdqCtxByDmaId(DrvDispCtxConfig_t *pstDispCtx, long unsigned int u32DmaId, void **pCmdqCtx)
{
    long int s32CmdqId = -1;

    if (HalDispGetCmdqIdByDmaId(u32DmaId, &s32CmdqId))
    {
        *pCmdqCtx = pstDispCtx->pstCtxContain->pstHalHwContain->pvCmdqCtx[s32CmdqId];
    }
    else
    {
        *pCmdqCtx = NULL;
        DISP_ERR("%s %d, UnSupport DmaId %d \n", __FUNCTION__, 88, u32DmaId);
    }
}

unsigned char _HalDispGetCmdqByDevCtx(DrvDispCtxConfig_t *pstDevCtx, void **pCmdqCtx)
{
    unsigned char bRet = 1;
    DrvDispCtxDeviceContain_t *pstDevContain = NULL;

    pstDevContain = pstDevCtx->pstCtxContain->pstDevContain[pstDevCtx->u32Idx];
    __HalDispGetCmdqCtxByDevId(pstDevCtx, pstDevContain->u32DevId, pCmdqCtx);
    if (*pCmdqCtx == NULL)
    {
        bRet = 0;
        DISP_ERR("%s %d, CtxId%ld, DevId:%ld No Cmdq Handler Init\n", __FUNCTION__, 105, pstDevCtx->u32Idx,
                 pstDevContain->u32DevId);
    }

    return bRet;
}

unsigned char _HalDispGetCmdqByVideoLayerCtx(DrvDispCtxConfig_t *pstVidlayerCtx, void **pCmdqCtx)
{
    unsigned char bRet = 1;
    DrvDispCtxDeviceContain_t *pstDevContain = NULL;
    DrvDispCtxVideoLayerContain_t *pstVideoLayerContain = NULL;

    pstVideoLayerContain = pstVidlayerCtx->pstCtxContain->pstVidLayerContain[pstVidlayerCtx->u32Idx];
    pstDevContain        = (DrvDispCtxDeviceContain_t *)pstVideoLayerContain->pstDevCtx;

    if (pstDevContain)
    {
        __HalDispGetCmdqCtxByDevId(pstVidlayerCtx, pstDevContain->u32DevId, pCmdqCtx);
        if (*pCmdqCtx == NULL)
        {
            bRet = 0;
            DISP_ERR("%s %d, CtxId:%ld, VideoLayerId:%ld, DevId:%ld No Cmdq Handler Init\n", __FUNCTION__, 128,
                     pstVidlayerCtx->u32Idx, pstVideoLayerContain->u32VidLayerId, pstDevContain->u32DevId);
        }
    }
    else
    {
        *pCmdqCtx = NULL;
        bRet      = 0;
        DISP_ERR("%s %d, VideoLayer(%ld) No Bind Device \n", __FUNCTION__, 139, pstVidlayerCtx->u32Idx);
    }

    return bRet;
}

unsigned char _HalDispGetCmdqByInputPortCtx(DrvDispCtxConfig_t *pstInputPortCtx, void **pCmdqCtx)
{
    unsigned char bRet = 1;
    DrvDispCtxDeviceContain_t *pstDevContain = NULL;
    DrvDispCtxVideoLayerContain_t *pstVidLayerContain = NULL;
    DrvDispCtxInputPortContain_t *pstInputPortContain = NULL;

    pstInputPortContain = pstInputPortCtx->pstCtxContain->pstInputPortContain[pstInputPortCtx->u32Idx];
    pstVidLayerContain  = (DrvDispCtxVideoLayerContain_t *)pstInputPortContain->pstVidLayerContain;
    if (pstVidLayerContain)
    {
        pstDevContain = (DrvDispCtxDeviceContain_t *)pstVidLayerContain->pstDevCtx;
        if (pstDevContain)
        {
            __HalDispGetCmdqCtxByDevId(pstInputPortCtx, pstDevContain->u32DevId, pCmdqCtx);
            if (*pCmdqCtx == NULL)
            {
                bRet = 0;
                DISP_ERR(
                    "%s %d, CtxId:%ld, InputportId:%ld, VideoayerId:%ld, DevId:%ld, No Cmdq Handler Init\n",
                    __FUNCTION__, 165, pstInputPortCtx->u32Idx, pstInputPortContain->u32PortId,
                    pstVidLayerContain->u32VidLayerId, pstDevContain->u32DevId);
            }
        }
        else
        {
            bRet      = 0;
            *pCmdqCtx = NULL;
            DISP_ERR("%s %d, VideoLayer(%ld) No Bind Device \n", __FUNCTION__, 177,
                     pstVidLayerContain->u32VidLayerId);
        }
    }
    else
    {
        bRet      = 0;
        *pCmdqCtx = NULL;
        DISP_ERR("%s %d, Inputport(%ld), VideoLayerContain is NULL\n", __FUNCTION__, 185,
                 pstInputPortCtx->u32Idx);
    }

    return bRet;
}

unsigned char _HalDispGetCmdqByDmaCtx(DrvDispCtxConfig_t *pstDmaCtx, void **pCmdqCtx)
{
    unsigned char bRet = 1;
    DrvDispCtxDmaContain_t *pstDmaContain = NULL;

    pstDmaContain = pstDmaCtx->pstCtxContain->pstDmaContain[pstDmaCtx->u32Idx];
    __HalDispGetCmdqCtxByDmaId(pstDmaCtx, pstDmaContain->u32DmaId, pCmdqCtx);
    if (*pCmdqCtx == NULL)
    {
        bRet = 0;
        DISP_ERR("%s %d, CtxId%ld, DevId:%ld No Cmdq Handler Init\n", __FUNCTION__, 203, pstDmaCtx->u32Idx,
                 pstDmaContain->u32DmaId);
    }

    return bRet;
}

unsigned char HalDispGetCmdqByCtx(void *pCtx, void **pCmdqCtx)
{
    DrvDispCtxConfig_t *pstDispCtx = (DrvDispCtxConfig_t *)pCtx;
    unsigned char bRet = 1;

    if (pstDispCtx->enCtxType == E_DISP_CTX_TYPE_DEVICE)
    {
        bRet = _HalDispGetCmdqByDevCtx(pstDispCtx, pCmdqCtx);
    }
    else if (pstDispCtx->enCtxType == E_DISP_CTX_TYPE_VIDLAYER)
    {
        bRet = _HalDispGetCmdqByVideoLayerCtx(pstDispCtx, pCmdqCtx);
    }
    else if (pstDispCtx->enCtxType == E_DISP_CTX_TYPE_INPUTPORT)
    {
        bRet = _HalDispGetCmdqByInputPortCtx(pstDispCtx, pCmdqCtx);
    }
    else if (pstDispCtx->enCtxType == E_DISP_CTX_TYPE_DMA)
    {
        bRet = _HalDispGetCmdqByDmaCtx(pstDispCtx, pCmdqCtx);
    }
    else
    {
        bRet      = 0;
        *pCmdqCtx = NULL;
        DISP_ERR("%s %d, Unknown Ctx Type %d\n", __FUNCTION__, 236, pstDispCtx->enCtxType);
    }
    return bRet;
}

unsigned char HalDispGetCmdqIdByDevId(long unsigned int u32DevId, long int *ps32CmdqId)
{
    unsigned char bRet = 1;

    if (u32DevId == HAL_DISP_DEVICE_ID_0)
    {
        *ps32CmdqId = HAL_DISP_UTILITY_CMDQ_ID_DEVICE0;
    }
    else if (u32DevId == HAL_DISP_DEVICE_ID_1)
    {
        *ps32CmdqId = HAL_DISP_UTILITY_CMDQ_ID_DEVICE1;
    }
    else
    {
        bRet        = 0;
        *ps32CmdqId = -1;
        DISP_ERR("%s %d, UnSupport DevId: %d\n", __FUNCTION__, 250, u32DevId);
    }
    return bRet;
}

unsigned char HalDispGetCmdqIdByDmaId(long unsigned int u32DmaId, long int *ps32CmdqId)
{
    unsigned char bRet = 1;

    if (u32DmaId == HAL_DISP_DMA_ID_0)
    {
        *ps32CmdqId = HAL_DISP_UTILITY_CMDQ_ID_DMA;
    }
    else
    {
        bRet        = 0;
        *ps32CmdqId = -1;
        DISP_ERR("%s %d, UnSupport DmaId: %d\n", __FUNCTION__, 265, u32DmaId);
    }
    return bRet;
}
