#include "cam_os_wrapper.h"
#include "../../../drv/inc/ispscl_log.h"
#include "../inc/hal_ispscl_clkpad.h"
#include "../../../../common/hal_isp_cmdq_if.h"
#include "../pub/Mercury6_reg_isp_3dnr0.h"
#include "../pub/Mercury6_reg_isp_3dnr1.h"
#include "../pub/Mercury6_reg_isp_3dnr2.h"
#include "../pub/Mercury6_reg_isp_3dnr3.h"
#include "../pub/Mercury6_reg_isp_3dnr4.h"
#include "../pub/Mercury6_reg_isp_3dnr5.h"
#include "../pub/Mercury6_reg_isp_af.h"
#include "../pub/Mercury6_reg_isp_af1.h"
#include "../pub/Mercury6_reg_isp_alsc.h"
#include "../pub/Mercury6_reg_isp_bnr.h"
#include "../pub/Mercury6_reg_isp_bpfc.h"
#include "../pub/Mercury6_reg_isp_ci.h"
#include "../pub/Mercury6_reg_isp_ct_spk.h"
#include "../pub/Mercury6_reg_isp_decomp.h"
#include "../pub/Mercury6_reg_isp_dma_fbc.h"
#include "../pub/Mercury6_reg_isp_dma0.h"
#include "../pub/Mercury6_reg_isp_dma1.h"
#include "../pub/Mercury6_reg_isp_dma420.h"
#include "../pub/Mercury6_reg_isp_dpc.h"
#include "../pub/Mercury6_reg_isp_fbcd.h"
#include "../pub/Mercury6_reg_isp_gain0.h"
#include "../pub/Mercury6_reg_isp_gain1.h"
#include "../pub/Mercury6_reg_isp_hdr.h"
#include "../pub/Mercury6_reg_isp_log.h"
#include "../pub/Mercury6_reg_isp_lsc.h"
#include "../pub/Mercury6_reg_isp_mlnr0.h"
#include "../pub/Mercury6_reg_isp_mlnr1.h"
#include "../pub/Mercury6_reg_isp_mload.h"
#include "../pub/Mercury6_reg_isp_pxl0.h"
#include "../pub/Mercury6_reg_isp_pxl1.h"
#include "../pub/Mercury6_reg_isp_rgbir.h"
#include "../pub/Mercury6_reg_isp_rot.h"
#include "../pub/Mercury6_reg_isp_shp.h"
#include "../pub/Mercury6_reg_isp_sta.h"
#include "../pub/Mercury6_reg_isp_wdr0.h"
#include "../pub/Mercury6_reg_isp_wdr1.h"
#include "../pub/Mercury6_reg_isp_xnr.h"
#include "../pub/Mercury6_reg_isp_xvr.h"
#include "../pub/Mercury6_reg_isp_yee0.h"
#include "../pub/Mercury6_reg_isp_yee1.h"
#include "../pub/Mercury6_reg_isp_yee2.h"
#include "../pub/Mercury6_reg_isp_yuv.h"
#include "../pub/Mercury6_reg_isp0.h"
#include "../pub/Mercury6_reg_isp1.h"
#include "../pub/Mercury6_reg_isp_scl.h"
#include "../pub/Mercury6_reg_isp_yuv2bay.h"
#include "../inc/hal_ispscl_private.h"
#include "../../../common/drv_ispscl_general.h"
#include "../pub/hal_ispscl.h"
#include "../inc/hal_ispscl_reg_rw.h"
#include "../../../common/ispscl_mem_api.h"

IspScl_Hal_Handle_t *_s_pIspSclHalHandler = NULL;

inline volatile Mercury6_reg_isp_yuv2bay *HalIspScl_Yuv2BayerBase(ISPSCL_HAL_HANDLE pIspSclHalHnd, IspSclDmaId_e eIspSclDmaId)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    if (pIspSclHalHandle == NULL)
        return NULL;

    switch (eIspSclDmaId)
    {
    case ISPSCL_DMA_PIPE0:
        return pIspSclHalHandle->isp_yuv2bayer0_cfg;
    case ISPSCL_DMA_PIPE1:
        return pIspSclHalHandle->isp_yuv2bayer1_cfg;
    case ISPSCL_DMA_PIPE2:
        return pIspSclHalHandle->isp_yuv2bayer2_cfg;
    case ISPSCL_DMA_PIPE3:
        return pIspSclHalHandle->isp_yuv2bayer3_cfg;
    case ISPSCL_DMA_PIPE4:
        return pIspSclHalHandle->isp_yuv2bayer4_cfg;
    case ISPSCL_DMA_PIPE5:
        return pIspSclHalHandle->isp_yuv2bayer5_cfg;
    case ISPSCL_DMA_PIPE6:
        return pIspSclHalHandle->isp_yuv2bayer6_cfg;
    case ISPSCL_DMA_PIPE7:
        return pIspSclHalHandle->isp_yuv2bayer7_cfg;
    default:
        ISPSCL_LOG(ISPSCL_LOG_INFO, "[%s] %d does not exist.\n", __FUNCTION__, eIspSclDmaId);
        return NULL;
    }
}

int HalIspScl_Yuv2Bayer_DownSampleSwapYC(ISPSCL_HAL_HANDLE pIspSclHalHnd, IspSclDmaId_e eIspSclDmaId, unsigned char bEn)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;
    static u16 s_nYuv2BayerDpSwapYC = 0;

    if (eIspSclDmaId >= ISPSCL_DMA_PIPE8)
        return -1;

    if (bEn)
        s_nYuv2BayerDpSwapYC |= (1 << eIspSclDmaId);
    else
        s_nYuv2BayerDpSwapYC &= ~(1 << eIspSclDmaId);

    ISPSCL_RegWM(pIspSclHalHnd, (void *)pIspSclHalHandle->isp1_cfg, 0x82, s_nYuv2BayerDpSwapYC, 0xFF00);

    return 0;
}

int HalIspScl_Yuv2BayerDownSampleEnable(ISPSCL_HAL_HANDLE pIspSclHalHnd, IspSclDmaId_e eIspSclDmaId, unsigned char bEn)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;
    static u16 s_nYuv2BayerDp = 0;

    if (eIspSclDmaId >= ISPSCL_DMA_PIPE8)
        return -1;

    if (bEn)
        s_nYuv2BayerDp |= (1 << eIspSclDmaId);
    else
        s_nYuv2BayerDp &= ~(1 << eIspSclDmaId);

    ISPSCL_RegWM(pIspSclHalHnd, (void *)pIspSclHalHandle->isp1_cfg, 0x82, s_nYuv2BayerDp, 0x00FF);

    return 0;
}

int HalIspScl_Yuv2BayerDownSampleStatus(ISPSCL_HAL_HANDLE pIspSclHalHnd, IspSclDmaId_e eIspSclDmaId)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    if (eIspSclDmaId >= ISPSCL_DMA_PIPE8)
        return -1;

    return (pIspSclHalHandle->isp1_cfg->reg_dp_en >> eIspSclDmaId) & 0x1;
}

int HalIspScl_Yuv2BayerEnable(ISPSCL_HAL_HANDLE pIspSclHalHnd, IspSclDmaId_e eIspSclDmaId, unsigned char bEn)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;
    volatile Mercury6_reg_isp_yuv2bay *pRegBaseIspYuv2Bayer = HalIspScl_Yuv2BayerBase(pIspSclHalHnd, eIspSclDmaId);
    unsigned short nMask;

    if (pRegBaseIspYuv2Bayer == NULL)
    {
        ISPSCL_LOG(ISPSCL_LOG_INFO, "[%s] FAIL", __FUNCTION__);
        return -1;
    }

    switch (eIspSclDmaId)
    {
    case ISPSCL_DMA_PIPE0:
        nMask = 0x0001;
        break;
    case ISPSCL_DMA_PIPE1:
        nMask = 0x0002;
        break;
    case ISPSCL_DMA_PIPE2:
        nMask = 0x0004;
        break;
    case ISPSCL_DMA_PIPE3:
        nMask = 0x0008;
        break;
    case ISPSCL_DMA_PIPE4:
        nMask = 0x0010;
        break;
    case ISPSCL_DMA_PIPE5:
        nMask = 0x0020;
        break;
    case ISPSCL_DMA_PIPE6:
        nMask = 0x0040;
        break;
    case ISPSCL_DMA_PIPE7:
        nMask = 0x0080;
        break;
    default:
        ISPSCL_LOG(ISPSCL_LOG_INFO, "[%s] %d does not exist.\n", __FUNCTION__, eIspSclDmaId);
        return -1;
    }

    ISPSCL_RegWM(pIspSclHalHnd, (void *)pIspSclHalHandle->isp_xvr_cfg, 0x80, 1, nMask);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pIspSclHalHandle->isp_xvr_cfg, 0x8A, 0, nMask);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pIspSclHalHandle->isp_xvr_cfg, 0x8A, 1, nMask);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspYuv2Bayer, 0x00, bEn, 0x0001);

    return 0;
}

int HalIspScl_Yuv2BayerSetYuvSwap(ISPSCL_HAL_HANDLE pIspSclHalHnd, IspSclDmaId_e eIspSclDmaId, unsigned char bYcSwap, unsigned char bUvSwap)
{
    volatile Mercury6_reg_isp_yuv2bay *pRegBaseIspYuv2Bayer = HalIspScl_Yuv2BayerBase(pIspSclHalHnd, eIspSclDmaId);

    if (pRegBaseIspYuv2Bayer == NULL)
    {
        ISPSCL_LOG(ISPSCL_LOG_INFO, "[%s] FAIL", __FUNCTION__);
        return -1;
    }

    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspYuv2Bayer, 0x04, bYcSwap, 0x0001);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspYuv2Bayer, 0x04, bUvSwap, 0x0002);

    return 0;
}

int HalIspScl_Yuv2BayerSetBayerFmt(ISPSCL_HAL_HANDLE pIspSclHalHnd, IspSclDmaId_e eIspSclDmaId, ISPSCL_BAYER_ID_e eBayer)
{
    volatile Mercury6_reg_isp_yuv2bay *pRegBaseIspYuv2Bayer = HalIspScl_Yuv2BayerBase(pIspSclHalHnd, eIspSclDmaId);
    int nVal;

    if (pRegBaseIspYuv2Bayer == NULL)
    {
        ISPSCL_LOG(ISPSCL_LOG_INFO, "[%s] FAIL", __FUNCTION__);
        return -1;
    }

    switch (eBayer)
    {
    case eIspSclBayerID_RG:
        nVal = 0;
        break;
    case eIspSclBayerID_GR:
        nVal = 1;
        break;
    case eIspSclBayerID_BG:
        nVal = 3;
        break;
    case eIspSclBayerID_GB:
        nVal = 2;
        break;
    default:
        return -1;
    }

    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspYuv2Bayer, 0x04, nVal, 0x000C);

    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspYuv2Bayer, 0x06, 1, 0x0001);

    return 0;
}

int HalIspScl_Yuv2BayerSetWidth(ISPSCL_HAL_HANDLE pIspSclHalHnd, IspSclDmaId_e eIspSclDmaId, int nWidth)
{
    volatile Mercury6_reg_isp_yuv2bay *pRegBaseIspYuv2Bayer = HalIspScl_Yuv2BayerBase(pIspSclHalHnd, eIspSclDmaId);

    if (pRegBaseIspYuv2Bayer == NULL)
    {
        ISPSCL_LOG(ISPSCL_LOG_INFO, "[%s] FAIL", __FUNCTION__);
        return -1;
    }

    if (nWidth & 0x1)
    {
        nWidth = nWidth - 1;
        ISPSCL_LOG(ISPSCL_LOG_INFO, "[%s] Warning! nWidth size is Odd! Change to %d", __FUNCTION__, nWidth);
    }

    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspYuv2Bayer, 0x02, ((nWidth + 3) >> 2) - 1, 0x0FFF);

    return 0;
}

int HalIspScl_Yuv2BayerSetPipeGuardCycle(ISPSCL_HAL_HANDLE pIspSclHalHnd, IspSclDmaId_e eIspSclDmaId, int nWidth, IspSclRuningMode_e eRunningMode)
{
    volatile Mercury6_reg_isp_yuv2bay *pRegBaseIspYuv2Bayer = HalIspScl_Yuv2BayerBase(pIspSclHalHnd, eIspSclDmaId);

    if (pRegBaseIspYuv2Bayer == NULL)
    {
        ISPSCL_LOG(ISPSCL_LOG_INFO, "[%s] FAIL", __FUNCTION__);
        return -1;
    }

    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspYuv2Bayer, 0x04, (eRunningMode == eIspSclFrameMode) ? 0 : 6, 0x07F0);

    return 0;
}

inline volatile Mercury6_reg_isp_scl *HalIspScl_IspSclBase(ISPSCL_HAL_HANDLE pIspSclHalHnd, IspSclDmaId_e eIspSclDmaId)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    if (pIspSclHalHandle == NULL)
        return NULL;

    switch (eIspSclDmaId)
    {
    case ISPSCL_DMA_PIPE8:
        return pIspSclHalHandle->isp_scl0_cfg;
    case ISPSCL_DMA_PIPE9:
        return pIspSclHalHandle->isp_scl1_cfg;
    case ISPSCL_DMA_PIPE10:
        return pIspSclHalHandle->isp_scl2_cfg;
    case ISPSCL_DMA_PIPE11:
        return pIspSclHalHandle->isp_scl3_cfg;
    case ISPSCL_DMA_PIPE12:
        return pIspSclHalHandle->isp_scl4_cfg;
    case ISPSCL_DMA_PIPE13:
        return pIspSclHalHandle->isp_scl5_cfg;
    case ISPSCL_DMA_PIPE14:
        return pIspSclHalHandle->isp_scl6_cfg;
    case ISPSCL_DMA_PIPE15:
        return pIspSclHalHandle->isp_scl7_cfg;
    default:
        ISPSCL_LOG(ISPSCL_LOG_INFO, "[%s] %d does not exist.\n", __FUNCTION__, eIspSclDmaId);
        return NULL;
    }
}

int HalIspScl_IspSclEnable(ISPSCL_HAL_HANDLE pIspSclHalHnd, IspSclDmaId_e eIspSclDmaId, unsigned char bEn)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;
    volatile Mercury6_reg_isp_scl *pRegBaseIspScl = HalIspScl_IspSclBase(pIspSclHalHnd, eIspSclDmaId);
    unsigned short nMask;

    if (pRegBaseIspScl == NULL)
    {
        ISPSCL_LOG(ISPSCL_LOG_INFO, "[%s] FAIL", __FUNCTION__);
        return -1;
    }

    switch (eIspSclDmaId)
    {
    case ISPSCL_DMA_PIPE8:
        nMask = 0x0001;
        break;
    case ISPSCL_DMA_PIPE9:
        nMask = 0x0002;
        break;
    case ISPSCL_DMA_PIPE10:
        nMask = 0x0004;
        break;
    case ISPSCL_DMA_PIPE11:
        nMask = 0x0008;
        break;
    case ISPSCL_DMA_PIPE12:
        nMask = 0x0010;
        break;
    case ISPSCL_DMA_PIPE13:
        nMask = 0x0020;
        break;
    case ISPSCL_DMA_PIPE14:
        nMask = 0x0040;
        break;
    case ISPSCL_DMA_PIPE15:
        nMask = 0x0080;
        break;
    default:
        ISPSCL_LOG(ISPSCL_LOG_INFO, "[%s] %d does not exist.\n", __FUNCTION__, eIspSclDmaId);
        return -1;
    }

    ISPSCL_RegWM(pIspSclHalHnd, (void *)pIspSclHalHandle->isp_xvr_cfg, 0x82, 1, nMask);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pIspSclHalHandle->isp_xvr_cfg, 0x8C, 0, nMask);
    if (bEn)
        ISPSCL_RegWM(pIspSclHalHnd, (void *)pIspSclHalHandle->isp_xvr_cfg, 0x8C, 1, nMask);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x02, bEn ? 0 : 1, 0x8000);

    return 0;
}

int HalIspScl_IspSclSetYuvSwap(ISPSCL_HAL_HANDLE pIspSclHalHnd, IspSclDmaId_e eIspSclDmaId, unsigned char bYcSwap, unsigned char bUvSwap)
{
    volatile Mercury6_reg_isp_scl *pRegBaseIspScl = HalIspScl_IspSclBase(pIspSclHalHnd, eIspSclDmaId);

    if (pRegBaseIspScl == NULL)
    {
        ISPSCL_LOG(ISPSCL_LOG_INFO, "[%s] FAIL", __FUNCTION__);
        return -1;
    }

    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x02, bYcSwap, 0x0004);

    return 0;
}

int HalIspScl_IspSclSetBayerFmt(ISPSCL_HAL_HANDLE pIspSclHalHnd, IspSclDmaId_e eIspSclDmaId, ISPSCL_BAYER_ID_e eBayer)
{
    volatile Mercury6_reg_isp_scl *pRegBaseIspScl = HalIspScl_IspSclBase(pIspSclHalHnd, eIspSclDmaId);
    int nVal;

    if (pRegBaseIspScl == NULL)
    {
        ISPSCL_LOG(ISPSCL_LOG_INFO, "[%s] FAIL", __FUNCTION__);
        return -1;
    }

    switch (eBayer)
    {
    case eIspSclBayerID_RG:
        nVal = 0;
        break;
    case eIspSclBayerID_GR:
        nVal = 1;
        break;
    case eIspSclBayerID_BG:
        nVal = 3;
        break;
    case eIspSclBayerID_GB:
        nVal = 2;
        break;
    default:
        return -1;
    }

    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x04, nVal, 0x0003);

    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x02, 2, 0x0003);

    return 0;
}

int HalIspScl_IspSclSetInOutSize(ISPSCL_HAL_HANDLE pIspSclHalHnd, IspSclDmaId_e eIspSclDmaId, int nInWidth, int nInHeight, ISPSCL_CROP_WIN_t tInCropWin, int nOutWidth, int nOutHeight)
{
    volatile Mercury6_reg_isp_scl *pRegBaseIspScl = HalIspScl_IspSclBase(pIspSclHalHnd, eIspSclDmaId);

    if (pRegBaseIspScl == NULL)
    {
        ISPSCL_LOG(ISPSCL_LOG_INFO, "[%s] FAIL", __FUNCTION__);
        return -1;
    }

    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x20, 0, 0x0006);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x22, nInWidth, 0xFFFF);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x24, nInHeight, 0xFFFF);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x2E, nInWidth, 0xFFFF);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x30, nInHeight, 0xFFFF);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x26, tInCropWin.x_start, 0xFFFF);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x28, tInCropWin.width, 0xFFFF);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x2A, tInCropWin.y_start, 0xFFFF);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x2C, tInCropWin.height, 0xFFFF);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x20, 1, 0x0001);

    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x64, tInCropWin.width, 0xFFFF);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x66, tInCropWin.height, 0xFFFF);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x68, nOutWidth, 0xFFFF);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x6A, nOutHeight, 0xFFFF);

    if (nInWidth != tInCropWin.width)
    {
        if ((tInCropWin.x_start + tInCropWin.width >= nInWidth - 4)
            && (tInCropWin.y_start + tInCropWin.height == nInHeight))
        {
            ISPSCL_LOG(ISPSCL_LOG_ERR, "[%s] Warning: Last 4 pixels of last_line can't be crop by design SPEC.\n", __FUNCTION__);
        }
    }

    if ((tInCropWin.width & 0x1) || (tInCropWin.height & 0x1))
    {
        ISPSCL_LOG(ISPSCL_LOG_ERR, "[%s] Warning: Crop Width & Height must be even number by design SPEC.\n", __FUNCTION__);
    }

    if (nOutWidth != tInCropWin.width)
    {
        ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x60, 1, 0x8000);
        ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x60, ((nOutWidth << 12) / tInCropWin.width) + (((nOutWidth << 12) % tInCropWin.width) ? 1 : 0), 0x1FFF);
        if (nOutWidth > tInCropWin.width)
            ISPSCL_LOG(ISPSCL_LOG_ERR, "[%s] Warning: Out_W(%d) is bigger than In_W(%d)\n", __FUNCTION__, nOutWidth, tInCropWin.width);
    }
    else
    {
        ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x60, 0, 0x8000);
    }

    if (nOutHeight != tInCropWin.height)
    {
        ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x62, 1, 0x8000);
        ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x62, ((nOutHeight << 12) / tInCropWin.height) + (((nOutHeight << 12) % tInCropWin.height) ? 1 : 0), 0x1FFF);
        if (nOutHeight > tInCropWin.height)
            ISPSCL_LOG(ISPSCL_LOG_ERR, "[%s] Warning: Out_H(%d) is bigger than In_H(%d)\n", __FUNCTION__, nOutHeight, tInCropWin.height);
        if (nOutWidth > 960)
            ISPSCL_LOG(ISPSCL_LOG_ERR, "[%s] Warning: Out_W(%d) is bigger than 960.\n", __FUNCTION__, nOutWidth);
    }
    else
    {
        ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x62, 0, 0x8000);
    }

    return 0;
}

int HalIspScl_IspSclSetCSC(ISPSCL_HAL_HANDLE pIspSclHalHnd, IspSclDmaId_e eIspSclDmaId)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;
    volatile Mercury6_reg_isp_scl *pRegBaseIspScl = HalIspScl_IspSclBase(pIspSclHalHnd, eIspSclDmaId);

    if (pRegBaseIspScl == NULL)
    {
        ISPSCL_LOG(ISPSCL_LOG_INFO, "[%s] FAIL", __FUNCTION__);
        return -1;
    }

    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x40, 1, 0x0001);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x40, 0, 0x0100);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x40, 1, 0x8000);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x42, 0x80, 0x00FF);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x44, 0x10, 0xFF00);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x46, 0x80, 0x00FF);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x46, 0x80, 0xFF00);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x48, 0x0CC4, 0x3FFF);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x4A, 0x0950, 0x3FFF);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x4C, 0x3FFC, 0x3FFF);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x4E, 0x397E, 0x3FFF);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x50, 0x0950, 0x3FFF);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x52, 0x3CDE, 0x3FFF);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x54, 0x3FFE, 0x3FFF);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x56, 0x0950, 0x3FFF);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pRegBaseIspScl, 0x58, 0x1024, 0x3FFF);

    ISPSCL_RegWM(pIspSclHalHnd, (void *)pIspSclHalHandle->isp1_cfg, 0x84, 0x10, 0x00FF);

    return 0;
}

int HalIspScl_YuvPipe_InputImageResolution(ISPSCL_HAL_HANDLE pIspSclHalHnd, int nWidth, int nHeight)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    ISPSCL_RegWM(pIspSclHalHnd, (void *)pIspSclHalHandle->isp1_cfg, 0x48, nWidth - 1, 0x1FFF);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pIspSclHalHandle->isp1_cfg, 0x4A, nHeight - 1, 0x1FFF);

    return 0;
}

int HalIspScl_YuvPipe_SetIspOutputLineCountInt(ISPSCL_HAL_HANDLE pIspSclHalHnd, int nLine)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    if (nLine > 0x1FFF)
        nLine = 0x1FFF;

    ISPSCL_RegWM(pIspSclHalHnd, (void *)pIspSclHalHandle->isp0_cfg, 0x3C, nLine - 1, 0x1FFF);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pIspSclHalHandle->isp0_cfg, 0x3E, nLine - 1, 0x1FFF);

    return 0;
}

int HalIspScl_YuvPipe_ICPASync(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned char nEnable)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    ISPSCL_RegWM(pIspSclHalHnd, (void *)pIspSclHalHandle->isp0_cfg, 0x2C, nEnable ? 1 : 0, 0x0010);

    return 0;
}

int HalIspScl_YuvPipe_Isp2SclEnable(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned char nEnable)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    ISPSCL_RegWM(pIspSclHalHnd, (void *)pIspSclHalHandle->isp0_cfg, 0x06, nEnable ? 1 : 0, 0x0002);

    return 0;
}

int HalIspScl_YuvPipe_InterfaceClkEnable(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned char nEnable)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    ISPSCL_RegWM(pIspSclHalHnd, (void *)pIspSclHalHandle->isp0_cfg, 0x0A, nEnable ? 1 : 0, 0x0004);

    return 0;
}

int HalIspScl_YuvPipe_IrqResetSwIf(ISPSCL_HAL_HANDLE pIspSclHalHnd, unsigned char nEnable)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    ISPSCL_RegWM(pIspSclHalHnd, (void *)pIspSclHalHandle->isp0_cfg, 0x12, nEnable ? 0 : 1, 0x0004);

    return 0;
}

int HalIspScl_Init(ISPSCL_HAL_HANDLE *pIspSclHalHnd)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle;

    if (_s_pIspSclHalHandler)
    {
        if (pIspSclHalHnd)
            *pIspSclHalHnd = _s_pIspSclHalHandler;
        return 0;
    }

    if (IspSclSysGetRegBase() == NULL)
        return -1;

    pIspSclHalHandle = CamOsMemAlloc(sizeof(IspScl_Hal_Handle_t));
    if (pIspSclHalHandle == NULL)
        return -1;

    memset(pIspSclHalHandle, 0, sizeof(IspScl_Hal_Handle_t));

    pIspSclHalHandle->isp0_cfg = (volatile Mercury6_reg_isp0 *)(IspSclSysGetRegBase() + 0x260400);
    pIspSclHalHandle->isp1_cfg = (volatile Mercury6_reg_isp1 *)(IspSclSysGetRegBase() + 0x260600);

    pIspSclHalHandle->isp_xvr_cfg = (volatile Mercury6_reg_isp_xvr *)(IspSclSysGetRegBase() + 0x268400);
    pIspSclHalHandle->isp_yuv_cfg = (volatile Mercury6_reg_isp_yuv *)(IspSclSysGetRegBase() + 0x267C00);

    pIspSclHalHandle->wdma0_cfg = (volatile Mercury6_reg_isp_dma0 *)(IspSclSysGetRegBase() + 0x261000);
    pIspSclHalHandle->wdma1_cfg = (volatile Mercury6_reg_isp_dma0 *)(IspSclSysGetRegBase() + 0x261080);
    pIspSclHalHandle->wdma2_cfg = (volatile Mercury6_reg_isp_dma0 *)(IspSclSysGetRegBase() + 0x261100);
    pIspSclHalHandle->wdma3_cfg = (volatile Mercury6_reg_isp_dma0 *)(IspSclSysGetRegBase() + 0x261180);
    pIspSclHalHandle->dma_fbc0_cfg = (volatile Mercury6_reg_isp_dma_fbc *)(IspSclSysGetRegBase() + 0x2611E0);
    pIspSclHalHandle->rdma0_cfg = (volatile Mercury6_reg_isp_dma1 *)(IspSclSysGetRegBase() + 0x261400);
    pIspSclHalHandle->rdma1_cfg = (volatile Mercury6_reg_isp_dma1 *)(IspSclSysGetRegBase() + 0x261480);
    pIspSclHalHandle->wdma4_cfg = (volatile Mercury6_reg_isp_dma0 *)(IspSclSysGetRegBase() + 0x261600);
    pIspSclHalHandle->wdma5_cfg = (volatile Mercury6_reg_isp_dma0 *)(IspSclSysGetRegBase() + 0x261680);
    pIspSclHalHandle->wdma6_cfg = (volatile Mercury6_reg_isp_dma0 *)(IspSclSysGetRegBase() + 0x261700);
    pIspSclHalHandle->wdma7_cfg = (volatile Mercury6_reg_isp_dma0 *)(IspSclSysGetRegBase() + 0x261780);
    pIspSclHalHandle->dma_fbc1_cfg = (volatile Mercury6_reg_isp_dma_fbc *)(IspSclSysGetRegBase() + 0x2617E0);
    pIspSclHalHandle->wdma8_cfg = (volatile Mercury6_reg_isp_dma0 *)(IspSclSysGetRegBase() + 0x269000);
    pIspSclHalHandle->wdma9_cfg = (volatile Mercury6_reg_isp_dma0 *)(IspSclSysGetRegBase() + 0x269080);
    pIspSclHalHandle->wdma10_cfg = (volatile Mercury6_reg_isp_dma0 *)(IspSclSysGetRegBase() + 0x269100);
    pIspSclHalHandle->wdma11_cfg = (volatile Mercury6_reg_isp_dma0 *)(IspSclSysGetRegBase() + 0x269180);
    pIspSclHalHandle->dma_fbc2_cfg = (volatile Mercury6_reg_isp_dma_fbc *)(IspSclSysGetRegBase() + 0x2691E0);
    pIspSclHalHandle->wdma12_cfg = (volatile Mercury6_reg_isp_dma0 *)(IspSclSysGetRegBase() + 0x269200);
    pIspSclHalHandle->wdma13_cfg = (volatile Mercury6_reg_isp_dma0 *)(IspSclSysGetRegBase() + 0x269280);
    pIspSclHalHandle->wdma14_cfg = (volatile Mercury6_reg_isp_dma0 *)(IspSclSysGetRegBase() + 0x269300);
    pIspSclHalHandle->wdma15_cfg = (volatile Mercury6_reg_isp_dma0 *)(IspSclSysGetRegBase() + 0x269380);
    pIspSclHalHandle->dma_fbc3_cfg = (volatile Mercury6_reg_isp_dma_fbc *)(IspSclSysGetRegBase() + 0x2693E0);
    pIspSclHalHandle->dma420_cfg = (volatile Mercury6_reg_isp_dma420 *)(IspSclSysGetRegBase() + 0x261800);
    pIspSclHalHandle->fbcd0_cfg = (volatile Mercury6_reg_isp_fbcd *)(IspSclSysGetRegBase() + 0x261C00);
    pIspSclHalHandle->fbcd1_cfg = (volatile Mercury6_reg_isp_fbcd *)(IspSclSysGetRegBase() + 0x261E00);
    pIspSclHalHandle->fbcd2_cfg = (volatile Mercury6_reg_isp_fbcd *)(IspSclSysGetRegBase() + 0x269400);
    pIspSclHalHandle->fbcd3_cfg = (volatile Mercury6_reg_isp_fbcd *)(IspSclSysGetRegBase() + 0x269600);

    pIspSclHalHandle->isp_scl0_cfg = (volatile Mercury6_reg_isp_scl *)(IspSclSysGetRegBase() + 0x269800);
    pIspSclHalHandle->isp_scl1_cfg = (volatile Mercury6_reg_isp_scl *)(IspSclSysGetRegBase() + 0x269900);
    pIspSclHalHandle->isp_scl2_cfg = (volatile Mercury6_reg_isp_scl *)(IspSclSysGetRegBase() + 0x269A00);
    pIspSclHalHandle->isp_scl3_cfg = (volatile Mercury6_reg_isp_scl *)(IspSclSysGetRegBase() + 0x269B00);
    pIspSclHalHandle->isp_scl4_cfg = (volatile Mercury6_reg_isp_scl *)(IspSclSysGetRegBase() + 0x269C00);
    pIspSclHalHandle->isp_scl5_cfg = (volatile Mercury6_reg_isp_scl *)(IspSclSysGetRegBase() + 0x269D00);
    pIspSclHalHandle->isp_scl6_cfg = (volatile Mercury6_reg_isp_scl *)(IspSclSysGetRegBase() + 0x269E00);
    pIspSclHalHandle->isp_scl7_cfg = (volatile Mercury6_reg_isp_scl *)(IspSclSysGetRegBase() + 0x269F00);

    pIspSclHalHandle->isp_yuv2bayer0_cfg = (volatile Mercury6_reg_isp_yuv2bay *)(IspSclSysGetRegBase() + 0x261200);
    pIspSclHalHandle->isp_yuv2bayer1_cfg = (volatile Mercury6_reg_isp_yuv2bay *)(IspSclSysGetRegBase() + 0x261240);
    pIspSclHalHandle->isp_yuv2bayer2_cfg = (volatile Mercury6_reg_isp_yuv2bay *)(IspSclSysGetRegBase() + 0x261280);
    pIspSclHalHandle->isp_yuv2bayer3_cfg = (volatile Mercury6_reg_isp_yuv2bay *)(IspSclSysGetRegBase() + 0x2612C0);
    pIspSclHalHandle->isp_yuv2bayer4_cfg = (volatile Mercury6_reg_isp_yuv2bay *)(IspSclSysGetRegBase() + 0x261300);
    pIspSclHalHandle->isp_yuv2bayer5_cfg = (volatile Mercury6_reg_isp_yuv2bay *)(IspSclSysGetRegBase() + 0x261340);
    pIspSclHalHandle->isp_yuv2bayer6_cfg = (volatile Mercury6_reg_isp_yuv2bay *)(IspSclSysGetRegBase() + 0x261380);
    pIspSclHalHandle->isp_yuv2bayer7_cfg = (volatile Mercury6_reg_isp_yuv2bay *)(IspSclSysGetRegBase() + 0x2613C0);

    pIspSclHalHandle->isp_xvr_cfg = (volatile Mercury6_reg_isp_xvr *)(IspSclSysGetRegBase() + 0x268400);

    pIspSclHalHandle->pIspSclHalRegCmdQ = NULL;

    if (pIspSclHalHnd)
        *pIspSclHalHnd = pIspSclHalHandle;

    _s_pIspSclHalHandler = pIspSclHalHandle;

    return 0;
}

int HalIspScl_Deinit(ISPSCL_HAL_HANDLE pIspSclHalHnd)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;

    if (pIspSclHalHandle)
        CamOsMemRelease(pIspSclHalHandle);

    _s_pIspSclHalHandler = NULL;

    return 0;
}

int HalIspScl_InitReg(ISPSCL_HAL_HANDLE pIspSclHalHnd)
{
    IspScl_Hal_Handle_t *pIspSclHalHandle = (IspScl_Hal_Handle_t *)pIspSclHalHnd;
    IspSclDmaId_e eIspSclDmaId;
    int i;

    for (i = 0; i < ISPSCL_DMA_MAX; i++)
    {
        eIspSclDmaId = (IspSclDmaId_e)i;
        if (eIspSclDmaId < ISPSCL_DMA_PIPE8)
        {
            HalIspScl_Yuv2Bayer_DownSampleSwapYC(pIspSclHalHnd, eIspSclDmaId, 0);
            HalIspScl_Yuv2BayerDownSampleEnable(pIspSclHalHnd, eIspSclDmaId, 0);
            HalIspScl_Yuv2BayerEnable(pIspSclHalHnd, eIspSclDmaId, 0);
        }
        else
        {
            HalIspScl_IspSclSetCSC(pIspSclHalHnd, eIspSclDmaId);
            HalIspScl_IspSclEnable(pIspSclHalHnd, eIspSclDmaId, 0);
        }
    }

    ISPSCL_RegWM(pIspSclHalHnd, (void *)pIspSclHalHandle->isp0_cfg, 0xEC, 0x5757, 0xFFFF);
    ISPSCL_RegWM(pIspSclHalHnd, (void *)pIspSclHalHandle->isp0_cfg, 0xEE, 0x7A7A, 0xFFFF);

    return 0;
}
