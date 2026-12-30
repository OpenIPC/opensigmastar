#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_scl_datatype.h"
#include "../../../../interface/include/internal/kernel/mi_common_internal.h"
#include "../../../../interface/include/internal/kernel/mi_print.h"
#include "../../../../interface/include/sys/mi_sys_internal.h"
#include "../../mi_scl_impl_datatype.h"
#include "../../mi_scl_local.h"
#include "hal_scl_platform.h"


#define HAL_SCL_PLATFORM_DEV_NUM   2
#define HAL_SCL_PLATFORM_CLK_NUM   3
#define HAL_SCL_PLATFORM_FRAME_NUM 3
#define HAL_SCL_PLATFORM_MAX_WIDTH 2560

MI_BOOL HAL_SCL_PLATFORM_SupportRdmaCrop(MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_U32 u32BindMode, MI_SYS_CompressMode_e eCompressMode)
{
    return eSrcSelect == E_MI_SCL_SRC_FROM_RDMA0 && u32BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE && eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE;
}

MI_BOOL HAL_SCL_PLATFORM_SupportOutputCrop(MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    return eSrcSelect != E_MI_SCL_SRC_FROM_RDMA_ROT;
}

MI_BOOL HAL_SCL_PLATFORM_DevSupportRot(MI_U32 u32SclSrcMask)
{
    return FALSE;
}

MI_BOOL HAL_SCL_PLATFORM_DevSupportInputCE(MI_U32 u32SclSrcMask, MI_SYS_CompressMode_e eCompressMode)
{
    if (eCompressMode != E_MI_SYS_COMPRESS_MODE_NONE)
    {
        DBG_ERR(59, "not support compress mode\n");
        return FALSE;
    }

    return TRUE;
}

MI_BOOL HAL_SCL_PLATFORM_SupportInputCE(MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_SYS_CompressMode_e eCompressMode)
{
    if (eCompressMode != E_MI_SYS_COMPRESS_MODE_NONE)
    {
        DBG_ERR(70, "not support compress mode\n");
        return FALSE;
    }

    return TRUE;
}

MI_BOOL HAL_SCL_PLATFORM_SupportOutputCE(MI_SYS_CompressMode_e eCompressMode)
{
    if (eCompressMode != E_MI_SYS_COMPRESS_MODE_NONE)
    {
        DBG_ERR(81, "not support compress mode\n");
        return FALSE;
    }

    return TRUE;
}

MI_BOOL HAL_SCL_PLATFORM_SupportInputBufferConfig(MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    return eSrcSelect == E_MI_SCL_SRC_FROM_RDMA0;
}

MI_BOOL HAL_SCL_PLATFORM_SupportInputImiEmiMode(MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    return FALSE;
}

MI_BOOL HAL_SCL_PLATFORM_SupportInputIspRealTime(MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    return eSrcSelect == E_MI_SCL_SRC_FROM_ISP_REALTIME || eSrcSelect == E_MI_SCL_SRC_FROM_ISP_REALTIME1;
}

MI_BOOL HAL_SCL_PLATFORM_SupportInputHvpRealTime(MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    return FALSE;
}

MI_BOOL HAL_SCL_PLATFORM_SupportInputYuvRealTime(MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    return FALSE;
}

MI_BOOL HAL_SCL_PLATFORM_SupportInputRingMode(MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    return FALSE;
}

MI_BOOL HAL_SCL_PLATFORM_SupportInputLowlatency(MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    return FALSE;
}

MI_BOOL HAL_SCL_PLATFORM_SupportOutputTileMode(MI_SCL_HWSclId_e eHWSclId)
{
    return FALSE;
}

MI_S32 HAL_SCL_PLATFORM_GetOsdHwLimitStride(MI_U32 *pOsdHwLimitStride)
{
    *pOsdHwLimitStride = 0xffff;

    return MI_SUCCESS;
}

MI_BOOL HAL_SCL_PLATFORM_SupportMirrorPixel(MI_BOOL bMirror, MI_SYS_PixelFormat_e ePixelFormat)
{
    if (bMirror == TRUE)
    {
        if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
        {
            DBG_ERR(161, "pixel %d,not support Mirror enable\n", ePixelFormat);
            return FALSE;
        }
    }

    return TRUE;
}

MI_BOOL HAL_SCL_PLATFORM_SupportOutputRing(MHalVpeDmaPort_e eSclId)
{
    if (gp_stSclModDbgParams->pstModuleDbgAttr->bEnableMultiRing == TRUE)
        return eSclId == E_MHAL_SCL_OUTPUT_PORT0;

    return TRUE;
}

MI_BOOL HAL_SCL_PLATFORM_SupportJpeRealTimePixel(MI_SYS_PixelFormat_e eLockPixel, MI_SYS_PixelFormat_e eJpePixel)
{
    if (eJpePixel != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV && eJpePixel != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
        return FALSE;

    if (eLockPixel != E_MI_SYS_PIXEL_FRAME_FORMAT_MAX && eJpePixel != eLockPixel)
    {
        DBG_ERR(229, "already bind jpeg realtiem pixel %d,not support bind pixel %d \n", eLockPixel, eJpePixel);
        return FALSE;
    }

    return TRUE;
}

MI_BOOL HAL_SCL_PLATFORM_SupportInputPixel(MI_SCL_DEV devId, MI_SYS_Rotate_e eRot, MI_SYS_CompressMode_e eCompressMode, MI_SYS_PixelFormat_e ePixelFormat)
{
    if (eRot || eCompressMode != E_MI_SYS_COMPRESS_MODE_NONE)
    {
        DBG_ERR(252, "input not support rotate and compress mode \n");
        return FALSE;
    }

    switch (ePixelFormat)
    {
    case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
    case E_MI_SYS_PIXEL_FRAME_ARGB8888:
    case E_MI_SYS_PIXEL_FRAME_ABGR8888:
    case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
    case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
    case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
    case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
    case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
    case E_MI_SYS_PIXEL_FRAME_GRAY8:
        break;
    case E_MI_SYS_PIXEL_FRAME_RGB565:
        if (devId == 1)
        {
            DBG_ERR(277, "dev%d not support pixel %d \n", devId, ePixelFormat);
            return FALSE;
        }
        break;
    case E_MI_SYS_PIXEL_FRAME_BGRA8888:
    case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
    case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
    case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
        if (devId == 1)
        {
            DBG_ERR(289, "dev%d not support pixel %d \n", devId, ePixelFormat);
            return FALSE;
        }
        break;
    default:
        DBG_ERR(307, "not support pixel %d \n", ePixelFormat);
        return FALSE;
    }

    return TRUE;
}

MI_BOOL HAL_SCL_PLATFORM_SupportOutputPixel(MI_SCL_HWSclId_e eHWSclId, MI_SYS_CompressMode_e eCompressMode, MI_SYS_PixelFormat_e ePixelFormat)
{
    if (eCompressMode != E_MI_SYS_COMPRESS_MODE_NONE)
    {
        DBG_ERR(383, "not support compress mode %d\n", eCompressMode);
        return FALSE;
    }

    switch (ePixelFormat)
    {
    case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
    case E_MI_SYS_PIXEL_FRAME_ARGB8888:
    case E_MI_SYS_PIXEL_FRAME_ABGR8888:
    case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
    case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
    case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
    case E_MI_SYS_PIXEL_FRAME_GRAY8:
        break;
    case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
    case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
        if (eHWSclId == E_MI_SCL_HWSCL0 || eHWSclId == E_MI_SCL_HWSCL1)
        {
            DBG_ERR(338, "hwscl 0x%x output not support pixel %d \n", eHWSclId, ePixelFormat);
            return FALSE;
        }
        break;
    case E_MI_SYS_PIXEL_FRAME_RGB565:
        if (eHWSclId == E_MI_SCL_HWSCL2)
        {
            DBG_ERR(355, "hwscl 0x%x output not support pixel %d \n", eHWSclId, ePixelFormat);
            return FALSE;
        }
        break;
    case E_MI_SYS_PIXEL_FRAME_BGRA8888:
    case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
    case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
    case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
        if (eHWSclId == E_MI_SCL_HWSCL2)
        {
            DBG_ERR(367, "hwscl 0x%x output not support pixel %d \n", eHWSclId, ePixelFormat);
            return FALSE;
        }
        break;
    default:
        DBG_ERR(377, "not support pixel %d \n", ePixelFormat);
        return FALSE;
    }

    return TRUE;
}

MI_BOOL HAL_SCL_PLATFORM_SupportClk(MI_U32 u32ClkIdx)
{
    return u32ClkIdx < HAL_SCL_PLATFORM_CLK_NUM;
}

MI_S32 HAL_SCL_PLATFORM_GetFrameIndex(MHalVpeWDMAType_e enWdmaType, MI_U32 u32SequenceNumber, MI_U32 *pu32FrameIndex)
{
    if (enWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_MULTI_RING)
        *pu32FrameIndex = (u32SequenceNumber & 0xff) | (0x100 << (u32SequenceNumber % HAL_SCL_PLATFORM_FRAME_NUM));
    else if (enWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_HW_AUTOSYNC)
        *pu32FrameIndex = u32SequenceNumber & 0xff;
    else
        *pu32FrameIndex = 1 << (u32SequenceNumber % HAL_SCL_PLATFORM_FRAME_NUM);

    return MI_SUCCESS;
}

MI_S32 HAL_SCL_PLATFORM_GetInWidthPixelAlign(MI_SYS_BindType_e eBindType, MI_SYS_PixelFormat_e ePixelFormat, MI_SYS_CompressMode_e eCompressMode, MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_SYS_WindowSize_t *pstWinAlign)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (eBindType)
    {
    case E_MI_SYS_BIND_TYPE_FRAME_BASE:
        if (eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE)
        {
            switch (ePixelFormat)
            {
            case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
            case E_MI_SYS_PIXEL_FRAME_RGB565:
            case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
            case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
            case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
                pstWinAlign->u16Width = 8;
                break;
            case E_MI_SYS_PIXEL_FRAME_ARGB8888:
            case E_MI_SYS_PIXEL_FRAME_ABGR8888:
            case E_MI_SYS_PIXEL_FRAME_BGRA8888:
                pstWinAlign->u16Width = 4;
                break;
            case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
            case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
            case E_MI_SYS_PIXEL_FRAME_GRAY8:
                pstWinAlign->u16Width = 16;
                break;
            case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
            case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
                pstWinAlign->u16Width = 32;
                break;
            default:
                pstWinAlign->u16Width = 1;
                DBG_ERR(471, "scl bindtype %d not support pixel %d \n", eBindType, ePixelFormat);
                s32Ret = MI_ERR_SCL_NOT_SUPPORT;
                break;
            }
        }
        else
        {
            pstWinAlign->u16Width = 1;
            DBG_ERR(479, "scl bindtype %d not support compress mode %d \n", eBindType, eCompressMode);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        }
        break;
    case E_MI_SYS_BIND_TYPE_HW_RING:
        pstWinAlign->u16Width = 1;
        DBG_ERR(486, "not support bindtype %d \n", eBindType);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        break;
    default:
        pstWinAlign->u16Width = 2;
        break;
    }

    pstWinAlign->u16Height = 2;

    return s32Ret;
}

MI_S32 HAL_SCL_PLATFORM_GetBufferWinAlign(MI_SYS_BindType_e eBindType, MI_SYS_PixelFormat_e ePixelFormat, MI_SYS_CompressMode_e eCompressMode, MI_SYS_WindowSize_t *pstBufferWinAlign)
{
    if (eBindType == E_MI_SYS_BIND_TYPE_FRAME_BASE)
    {
        if (eCompressMode != E_MI_SYS_COMPRESS_MODE_NONE)
        {
            pstBufferWinAlign->u16Width = 1;
            pstBufferWinAlign->u16Height = 1;
            DBG_ERR(523, "scl eBindType %d not support compress mode %d \n", eBindType, eCompressMode);
            return MI_ERR_SCL_NOT_SUPPORT;
        }

        if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)
            pstBufferWinAlign->u16Width = 32;
        else
            pstBufferWinAlign->u16Width = 16;
    }
    else if (eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
    {
        if (eCompressMode != E_MI_SYS_COMPRESS_MODE_NONE)
        {
            pstBufferWinAlign->u16Width = 1;
            pstBufferWinAlign->u16Height = 1;
            DBG_ERR(547, "scl eBindType %d not support compress mode %d \n", eBindType, eCompressMode);
            return MI_ERR_SCL_NOT_SUPPORT;
        }

        if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)
            pstBufferWinAlign->u16Width = 32;
        else
            pstBufferWinAlign->u16Width = 16;
    }
    else if (eBindType == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
    {
        pstBufferWinAlign->u16Width = 1;
        pstBufferWinAlign->u16Height = 1;
        DBG_ERR(555, "scl not support bindtype %d \n", eBindType);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    else
    {
        pstBufferWinAlign->u16Width = 2;
    }

    pstBufferWinAlign->u16Height = 2;

    return MI_SUCCESS;
}

MI_S32 HAL_SCL_PLATFORM_GetDevSrcSelectMask(MI_SCL_DEV devId, MI_U32 *pu32SrcSelectMask)
{
    switch (devId)
    {
    case 0:
        *pu32SrcSelectMask = 1 << E_MI_SCL_SRC_FROM_ISP_REALTIME;
        break;
    case 1:
        *pu32SrcSelectMask = 1 << E_MI_SCL_SRC_FROM_RDMA0;
        break;
    default:
        DBG_ERR(583, "Dev %d err, max %d not support \n", devId, HAL_SCL_PLATFORM_DEV_NUM);
        return MI_ERR_SCL_INVALID_DEVID;
    }

    return MI_SUCCESS;
}

MI_U32 HAL_SCL_PLATFORM_CalcSubDevSclHw(MI_U32 u32SubDevIndex, MI_SCL_DevAttr_t *pstOrgSclDevAttr, MI_SCL_DevAttr_t *pstSubDevSclDevAttr)
{
    if (u32SubDevIndex == 0)
    {
        pstSubDevSclDevAttr->u32NeedUseHWOutPortMask = pstOrgSclDevAttr->u32NeedUseHWOutPortMask;
        return MI_SUCCESS;
    }

    DBG_ERR(602, "not support subdev %d\n", u32SubDevIndex);

    return MI_ERR_SCL_INVALID_DEVID;
}

MI_BOOL HAL_SCL_PLATFORM_MultiDevIdSupport(MI_SCL_DEV MultiDevId)
{
    return !(MultiDevId & MI_SCL_MULTI_DEV_MASK);
}

MI_S32 HAL_SCL_PLATFORM_GetInputMaxWidth(MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_U16 *pu16InputMaxWidth)
{
    switch (eSrcSelect)
    {
    case E_MI_SCL_SRC_FROM_ISP_REALTIME:
    case E_MI_SCL_SRC_FROM_YUV_REALTIME:
    case E_MI_SCL_SRC_FROM_ISP_REALTIME1:
    case E_MI_SCL_SRC_FROM_YUV_REALTIME1:
        *pu16InputMaxWidth = 0xffff;
        break;
    case E_MI_SCL_SRC_FROM_RDMA0:
        *pu16InputMaxWidth = HAL_SCL_PLATFORM_MAX_WIDTH;
        break;
    default:
        *pu16InputMaxWidth = 0;
        DBG_ERR(642, "Src %d not support \n", eSrcSelect);
        break;
    }

    return MI_SUCCESS;
}

MI_S32 HAL_SCL_PLATFORM_GetOutputMaxWidth(MI_SCL_HWSclId_e eHWSclId, MI_SYS_CompressMode_e eCompressMode, MI_U16 *pu16OutputMaxWidth)
{
    switch (eHWSclId)
    {
    case E_MI_SCL_HWSCL0:
    case E_MI_SCL_HWSCL1:
    case E_MI_SCL_HWSCL2:
        *pu16OutputMaxWidth = HAL_SCL_PLATFORM_MAX_WIDTH;
        break;
    default:
        *pu16OutputMaxWidth = 0;
        DBG_ERR(663, "HWscl %d,not support \n", eHWSclId);
        break;
    }

    return MI_SUCCESS;
}

MI_S32 HAL_SCL_PLATFORM_GetOutPutRealTimeRamType(MI_SYS_RAM_e *peRam)
{
    *peRam = E_MI_SYS_DRAM;

    return MI_SUCCESS;
}

MI_BOOL HAL_SCL_PLATFORM_SupportDDALineBufMd(void)
{
    return FALSE;
}

MI_BOOL HAL_SCL_PLATFORM_SupportMultiRing(void)
{
    return TRUE;
}

MI_S32 HAL_SCL_PLATFORM_GetScalingdownMaxMultiples(MI_U16 *pu16Multiples)
{
    *pu16Multiples = 15;

    return MI_SUCCESS;
}

MI_S32 HAL_SCL_PLATFORM_GetInputMinSize(MI_U16 *pu16Width, MI_U16 *pu16Height)
{
    if (pu16Width)
        *pu16Width = 64;
    if (pu16Height)
        *pu16Height = 16;

    return MI_SUCCESS;
}

MI_S32 HAL_SCL_PLATFORM_GetOutputMinSize(MI_U16 *pu16Width, MI_U16 *pu16Height)
{
    if (pu16Width)
        *pu16Width = 64;
    if (pu16Height)
        *pu16Height = 16;

    return MI_SUCCESS;
}

MI_S32 HAL_SCL_PLATFORM_GetOutWidthPixelAlign(MI_SCL_HWSclId_e eHWSclId, MI_SYS_PixelFormat_e ePixelFormat, MI_U16 *pu16WidthAlign)
{
    if (eHWSclId != E_MI_SCL_HWSCL2)
    {
        *pu16WidthAlign = 2;
        return MI_SUCCESS;
    }

    switch (ePixelFormat)
    {
    case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
    case E_MI_SYS_PIXEL_FRAME_RGB565:
    case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
    case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
    case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
        *pu16WidthAlign = 8;
        break;
    case E_MI_SYS_PIXEL_FRAME_ARGB8888:
    case E_MI_SYS_PIXEL_FRAME_ABGR8888:
        *pu16WidthAlign = 4;
        break;
    case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
    case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
    case E_MI_SYS_PIXEL_FRAME_GRAY8:
        *pu16WidthAlign = 16;
        break;
    default:
        *pu16WidthAlign = 1;
        DBG_ERR(756, "dip not support pixelformat %d \n", ePixelFormat);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    return MI_SUCCESS;
}

MI_S32 HAL_SCL_PLATFORM_GetHvspInWidthPixelAlign(MI_U16 *u16WAlign)
{
    *u16WAlign = 2;

    return MI_SUCCESS;
}

MI_BOOL HAL_SCL_PLATFORM_SupportMultiRingMirror(MI_BOOL bMirror)
{
    return !bMirror;
}

MI_BOOL HAL_SCL_PLATFORM_SupportMultiRingFlip(MI_BOOL bFlip)
{
    return !bFlip;
}

MI_BOOL HAL_SCL_PLATFORM_SupportMultiRingPixel(MI_SYS_PixelFormat_e ePixelFormat)
{
    return ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
}
