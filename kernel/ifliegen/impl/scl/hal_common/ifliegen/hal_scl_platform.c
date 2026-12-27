#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_scl_datatype.h"
#include "mi_common_internal.h"
#include "mi_print.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal.h"
#include "mi_scl_impl_datatype.h"
#include "mi_scl_trans.h"
#include "hal_scl_platform.h"
#include "scl_macros.h"

#define HAL_SCL_PLATFORM_FRAME_NUM 3

MI_BOOL HAL_SCL_PLATFORM_SupportRdmaCrop(MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_U32 u32BindMode, MI_SYS_CompressMode_e eCompressMode)
{
    MI_BOOL bSupport = (eSrcSelect == E_MI_SCL_SRC_FROM_RDMA0 || eSrcSelect == E_MI_SCL_SRC_FROM_RDMA1 || eSrcSelect == E_MI_SCL_SRC_FROM_RDMA2)
                       && u32BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE && eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE;

    return bSupport;
}

MI_BOOL HAL_SCL_PLATFORM_SupportOutputCrop(MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    MI_BOOL bSupport = eSrcSelect != E_MI_SCL_SRC_FROM_RDMA_ROT;

    return bSupport;
}

MI_BOOL HAL_SCL_PLATFORM_DevSupportRot(MI_U32 u32SclSrcMask)
{
    MI_BOOL bSupport = (u32SclSrcMask & (1 << E_MI_SCL_SRC_FROM_RDMA_ROT)) ? TRUE : FALSE;

    return bSupport;
}

MI_BOOL HAL_SCL_PLATFORM_DevSupportInputCE(MI_U32 u32SclSrcMask, MI_SYS_CompressMode_e eCompressMode)
{
    MI_BOOL bSupport = FALSE;

    switch (eCompressMode)
    {
        case E_MI_SYS_COMPRESS_MODE_NONE:
            if (u32SclSrcMask != (1 << E_MI_SCL_SRC_FROM_RDMA_MAP))
            {
                bSupport = TRUE;
            }
            else
            {
                DBG_ERR(71, "scl input SrcMask %d only have MAP dev, not support compress %d \n", u32SclSrcMask, eCompressMode);
            }
            break;
        default:
            DBG_ERR(85, "scl input not support compress %d \n", eCompressMode);
            break;
    }

    return bSupport;
}

MI_BOOL HAL_SCL_PLATFORM_SupportInputCE(MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_SYS_CompressMode_e eCompressMode)
{
    MI_BOOL bSupport = FALSE;

    switch (eCompressMode)
    {
        case E_MI_SYS_COMPRESS_MODE_NONE:
            if (eSrcSelect != E_MI_SCL_SRC_FROM_RDMA_MAP)
            {
                bSupport = TRUE;
            }
            else
            {
                DBG_ERR(103, "scl input Src %d, not support compress %d \n", eSrcSelect, eCompressMode);
            }
            break;
        default:
            DBG_ERR(116, "scl input not support compress %d \n", eCompressMode);
            break;
    }

    return bSupport;
}

MI_BOOL HAL_SCL_PLATFORM_SupportOutputCE(MI_SYS_CompressMode_e eCompressMode)
{
    MI_BOOL bSupport = FALSE;

    switch (eCompressMode)
    {
        case E_MI_SYS_COMPRESS_MODE_NONE:
            bSupport = TRUE;
            break;
        default:
            DBG_ERR(139, "scl output not support compress %d \n", eCompressMode);
            break;
    }

    return bSupport;
}

MI_BOOL HAL_SCL_PLATFORM_SupportInputBufferConfig(MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    MI_BOOL bSupport = eSrcSelect == E_MI_SCL_SRC_FROM_RDMA0;

    return bSupport;
}

MI_BOOL HAL_SCL_PLATFORM_SupportInputImiEmiMode(MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    MI_BOOL bSupport = eSrcSelect == E_MI_SCL_SRC_FROM_RDMA0;

    return bSupport;
}

MI_BOOL HAL_SCL_PLATFORM_SupportInputIspRealTime(MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    MI_BOOL bSupport = eSrcSelect == E_MI_SCL_SRC_FROM_ISP_REALTIME || eSrcSelect == E_MI_SCL_SRC_FROM_ISP_REALTIME1;

    return bSupport;
}

MI_BOOL HAL_SCL_PLATFORM_SupportInputHvpRealTime(MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    return FALSE;
}

MI_BOOL HAL_SCL_PLATFORM_SupportInputYuvRealTime(MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    MI_BOOL bSupport = eSrcSelect == E_MI_SCL_SRC_FROM_YUV_REALTIME || eSrcSelect == E_MI_SCL_SRC_FROM_YUV_REALTIME1;

    return bSupport;
}

MI_BOOL HAL_SCL_PLATFORM_SupportInputRingMode(MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    MI_BOOL bSupport = eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_MAP;

    return bSupport;
}

MI_BOOL HAL_SCL_PLATFORM_SupportInputLowlatency(MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    MI_BOOL bSupport = eSrcSelect == E_MI_SCL_SRC_FROM_RDMA0;

    return bSupport;
}

MI_BOOL HAL_SCL_PLATFORM_SupportOutputTileMode(MI_SCL_HWSclId_e eHWSclId)
{
    return FALSE;
}

MI_S32 HAL_SCL_PLATFORM_GetOsdHwLimitStride(MI_U32 *pOsdHwLimitStride)
{
    *pOsdHwLimitStride = 0xFFFF;

    return MI_SUCCESS;
}

MI_BOOL HAL_SCL_PLATFORM_SupportMirrorPixel(MI_BOOL bMirror, MI_SYS_PixelFormat_e ePixelFormat)
{
    MI_BOOL bSupport = TRUE;

    if (bMirror == TRUE
        && (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY
            || ePixelFormat == E_MI_SYS_PIXEL_FRAME_RGB565))
    {
        DBG_ERR(245, "pixel %d,not support Mirror enable\n", ePixelFormat);
        bSupport = FALSE;
    }

    return bSupport;
}

MI_S32 HAL_SCL_PLATFORM_GetOutputByteWriteAlign(MI_SYS_PixelFormat_e ePixelFormat, MI_U32 *pHwLimitByteAlign)
{
    MI_SCL_IMPL_PixelStorageType_e ePixelStorageType = E_MI_SCL_PIXEL_STORAGE_INVALID;

    MI_SCL_TRANS_PixelStorage(ePixelFormat, &ePixelStorageType);
    switch (ePixelStorageType)
    {
        case E_MI_SCL_PIXEL_STORAGE_YUV_SEMIPLANAR:
        case E_MI_SCL_PIXEL_STORAGE_YUV_PLANAR:
            *pHwLimitByteAlign = 2;
            break;
        case E_MI_SCL_PIXEL_STORAGE_YUV_PACKED:
        case E_MI_SCL_PIXEL_STORAGE_ARGB_8888:
            *pHwLimitByteAlign = 4;
            break;
        default:
            *pHwLimitByteAlign = 16;
            break;
    }

    return MI_SUCCESS;
}

MI_BOOL HAL_SCL_PLATFORM_SupportOutputRing(MHalSclDmaPort_e eSclId)
{
    MI_BOOL bSupport = TRUE;
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = gp_stSclModDbgParams->pstModuleDbgAttr;

    if (pstModuleDbgAttr->bEnableMultiRing == TRUE)
    {
        bSupport = eSclId == E_MHAL_SCL_OUTPUT_PORT0;
    }

    return bSupport;
}

MI_BOOL HAL_SCL_PLATFORM_SupportJpeRealTimePixel(MI_SYS_PixelFormat_e eLockPixel, MI_SYS_PixelFormat_e eJpePixel)
{
    MI_BOOL bSupport = FALSE;

    if (eJpePixel == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || eJpePixel == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        if (eLockPixel != E_MI_SYS_PIXEL_FRAME_FORMAT_MAX && eJpePixel != eLockPixel)
        {
            DBG_ERR(313, "already bind jpeg realtiem pixel %d,not support bind pixel %d \n", eLockPixel, eJpePixel);
        }
        else
        {
            bSupport = TRUE;
        }
    }

    return bSupport;
}

MI_BOOL HAL_SCL_PLATFORM_SupportInputPixel(MI_SCL_DEV devId, MI_SYS_Rotate_e eRotate, MI_SYS_CompressMode_e eCompressMode,
                                           MI_SYS_PixelFormat_e ePixelFormat)
{
    MI_BOOL bSupport = FALSE;

    switch (eCompressMode)
    {
        case E_MI_SYS_COMPRESS_MODE_NONE:
            switch (ePixelFormat)
            {
                case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
                case E_MI_SYS_PIXEL_FRAME_ARGB8888:
                case E_MI_SYS_PIXEL_FRAME_ABGR8888:
                case E_MI_SYS_PIXEL_FRAME_BGRA8888:
                case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
                case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
                case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
                case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
                case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
                case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
                case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
                case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
                    bSupport = TRUE;
                    break;
                case E_MI_SYS_PIXEL_FRAME_GRAY8:
                    bSupport = devId != 3;
                    break;
                case E_MI_SYS_PIXEL_FRAME_RGB565:
                    bSupport = devId == 3;
                    break;
                default:
                    DBG_ERR(383, "scl input compress mode %d not support pixelformat %d \n", eCompressMode, ePixelFormat);
                    break;
            }
            break;
        default:
            DBG_ERR(415, "scl input not support compress mode %d \n", eCompressMode);
            break;
    }

    return bSupport;
}

MI_BOOL HAL_SCL_PLATFORM_SupportOutputPixel(MI_SCL_HWSclId_e eHWSclId, MI_SYS_CompressMode_e eCompressMode, MI_SYS_PixelFormat_e ePixelFormat)
{
    MI_BOOL bSupport = FALSE;

    switch (eCompressMode)
    {
        case E_MI_SYS_COMPRESS_MODE_NONE:
            switch (ePixelFormat)
            {
                case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
                case E_MI_SYS_PIXEL_FRAME_ARGB8888:
                case E_MI_SYS_PIXEL_FRAME_ABGR8888:
                case E_MI_SYS_PIXEL_FRAME_BGRA8888:
                case E_MI_SYS_PIXEL_FRAME_RGB565:
                case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
                case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
                case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
                case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
                case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
                case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
                case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
                case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
                case E_MI_SYS_PIXEL_FRAME_GRAY8:
                    bSupport = TRUE;
                    break;
                default:
                    DBG_ERR(449, "scl output compress mode %d not support pixelformat %d \n", eCompressMode, ePixelFormat);
                    break;
            }
            break;
        default:
            DBG_ERR(481, "scl output not support compress mode %d\n", eCompressMode);
            break;
    }

    return bSupport;
}

MI_BOOL HAL_SCL_PLATFORM_SupportClk(MI_SCL_IMPL_ClkType_e enClk)
{
    MI_BOOL bRet = enClk == E_MI_SCL_IMPL_CLKTYPE_FCLK1 || enClk == E_MI_SCL_IMPL_CLKTYPE_VEN_SC_IF;

    return bRet;
}

MI_S32 HAL_SCL_PLATFORM_GetFrameIndex(MHalSclWDMAType_e enWdmaType, MI_U32 u32SequenceNumber, MI_U32 *pu32FrameIndex)
{
    if (enWdmaType == E_MHAL_SCL_WDMA_TYPE_HANDSHAKE_MULTI_RING)
    {
        MI_U8 u8newFrameIndex = 1 << (u32SequenceNumber % HAL_SCL_PLATFORM_FRAME_NUM);
        MI_U8 u8OldFrameIndex = u32SequenceNumber & 0xFF;

        *pu32FrameIndex = (u8newFrameIndex << 8) | u8OldFrameIndex;
    }
    else
    {
        *pu32FrameIndex = 1 << (u32SequenceNumber % HAL_SCL_PLATFORM_FRAME_NUM);
    }

    return MI_SUCCESS;
}

MI_S32 HAL_SCL_PLATFORM_GetInCropXYPixelAlign(MI_SYS_BindType_e eBindType, MI_SYS_PixelFormat_e ePixelFormat, MI_SYS_CompressMode_e eCompressMode,
                                              MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_SYS_WindowSize_t *pstWinAlign)
{
    MI_S32 s32Ret = MI_SUCCESS;

    pstWinAlign->u16Height = 2;
    switch (eBindType)
    {
        case E_MI_SYS_BIND_TYPE_FRAME_BASE:
            if (eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE)
            {
                switch (ePixelFormat)
                {
                    case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
                    case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
                    case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
                    case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
                    case E_MI_SYS_PIXEL_FRAME_RGB565:
                        pstWinAlign->u16Width = 8;
                        pstWinAlign->u16Height = 1;
                        break;
                    case E_MI_SYS_PIXEL_FRAME_ARGB8888:
                    case E_MI_SYS_PIXEL_FRAME_ABGR8888:
                    case E_MI_SYS_PIXEL_FRAME_BGRA8888:
                        pstWinAlign->u16Width = 4;
                        pstWinAlign->u16Height = 1;
                        break;
                    case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
                    case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
                    case E_MI_SYS_PIXEL_FRAME_GRAY8:
                        pstWinAlign->u16Width = 16;
                        break;
                    case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
                        pstWinAlign->u16Width = 16;
                        pstWinAlign->u16Height = 1;
                        break;
                    case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
                        pstWinAlign->u16Width = 32;
                        pstWinAlign->u16Height = 1;
                        break;
                    case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
                        pstWinAlign->u16Width = 32;
                        break;
                    default:
                        pstWinAlign->u16Width = 1;
                        DBG_ERR(577, "scl bindtype %d compress mode %d not support pixelformat %d \n", eBindType, eCompressMode, ePixelFormat);
                        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
                        break;
                }
            }
            break;
        default:
            pstWinAlign->u16Width = 2;
            break;
    }

    return s32Ret;
}

MI_S32 HAL_SCL_PLATFORM_GetInWidthPixelAlign(MI_SYS_BindType_e eBindType, MI_SYS_PixelFormat_e ePixelFormat, MI_SYS_CompressMode_e eCompressMode,
                                             MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_SYS_WindowSize_t *pstWinAlign)
{
    MI_S32 s32Ret = MI_SUCCESS;

    pstWinAlign->u16Height = 2;
    switch (eBindType)
    {
        case E_MI_SYS_BIND_TYPE_FRAME_BASE:
            if (eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE)
            {
                switch (ePixelFormat)
                {
                    case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
                    case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
                    case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
                    case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
                    case E_MI_SYS_PIXEL_FRAME_RGB565:
                    case E_MI_SYS_PIXEL_FRAME_ARGB8888:
                    case E_MI_SYS_PIXEL_FRAME_ABGR8888:
                    case E_MI_SYS_PIXEL_FRAME_BGRA8888:
                    case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
                    case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
                        pstWinAlign->u16Width = 2;
                        pstWinAlign->u16Height = 1;
                        break;
                    case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
                    case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
                    case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
                    case E_MI_SYS_PIXEL_FRAME_GRAY8:
                        pstWinAlign->u16Width = 2;
                        break;
                    default:
                        pstWinAlign->u16Width = 1;
                        DBG_ERR(639, "scl bindtype %d compress mode %d not support pixelformat %d \n", eBindType, eCompressMode, ePixelFormat);
                        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
                        break;
                }
            }
            else
            {
                pstWinAlign->u16Width = 1;
                DBG_ERR(648, "scl bindtype %d not support compress mode %d \n", eBindType, eCompressMode);
                s32Ret = MI_ERR_SCL_NOT_SUPPORT;
            }
            break;
        default:
            pstWinAlign->u16Width = 2;
            break;
    }

    return s32Ret;
}

MI_S32 HAL_SCL_PLATFORM_GetBufferWinAlign(MI_SYS_BindType_e eBindType, MI_SYS_PixelFormat_e ePixelFormat, MI_SYS_CompressMode_e eCompressMode,
                                          MI_SYS_WindowSize_t *pstBufferWinAlign)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (eBindType == E_MI_SYS_BIND_TYPE_FRAME_BASE)
    {
        if (eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE)
        {
            if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21
                || ePixelFormat == E_MI_SYS_PIXEL_FRAME_GRAY8)
            {
                pstBufferWinAlign->u16Width = 16;
                pstBufferWinAlign->u16Height = 2;
            }
            else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)
            {
                pstBufferWinAlign->u16Width = 32;
                pstBufferWinAlign->u16Height = 2;
            }
            else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR)
            {
                pstBufferWinAlign->u16Width = 32;
                pstBufferWinAlign->u16Height = 1;
            }
            else
            {
                pstBufferWinAlign->u16Width = 16;
                pstBufferWinAlign->u16Height = 1;
            }
        }
        else
        {
            pstBufferWinAlign->u16Width = 1;
            pstBufferWinAlign->u16Height = 1;
            DBG_ERR(706, "scl eBindType %d not support compress mode %d \n", eBindType, eCompressMode);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        }
    }
    else if (eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
    {
        if (eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE)
        {
            if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR)
            {
                pstBufferWinAlign->u16Width = 32;
                pstBufferWinAlign->u16Height = 2;
            }
            else
            {
                pstBufferWinAlign->u16Width = 16;
                pstBufferWinAlign->u16Height = 2;
            }
        }
        else
        {
            pstBufferWinAlign->u16Width = 1;
            pstBufferWinAlign->u16Height = 1;
            DBG_ERR(730, "scl eBindType %d not support compress mode %d \n", eBindType, eCompressMode);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        }
    }
    else if (eBindType == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
    {
        DBG_ERR(735, "scl eBindType %d not support compress mode %d \n", eBindType, eCompressMode);
    }
    else
    {
        pstBufferWinAlign->u16Width = 2;
        pstBufferWinAlign->u16Height = 2;
    }

    return s32Ret;
}

MI_S32 HAL_SCL_PLATFORM_GetDevSrcSelectMask(MI_SCL_DEV devId, MI_U32 *pu32SrcSelectMask)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (devId)
    {
        case 0:
            *pu32SrcSelectMask = 1 << E_MI_SCL_SRC_FROM_ISP_REALTIME;
            break;
        case 1:
            *pu32SrcSelectMask = 1 << E_MI_SCL_SRC_FROM_RDMA0;
            break;
        case 2:
            *pu32SrcSelectMask = 1 << E_MI_SCL_SRC_FROM_YUV_REALTIME;
            break;
        default:
            DBG_ERR(760, "Dev %d err, max %d not support \n", devId, MI_SCL_DEV_MAX_NUM);
            s32Ret = MI_ERR_SCL_INVALID_DEVID;
            break;
    }

    return s32Ret;
}

MI_U32 HAL_SCL_PLATFORM_CalcSubDevSclHw(MI_U32 u32SubDevIndex, MI_SCL_DevAttr_t *pstOrgSclDevAttr, MI_SCL_DevAttr_t *pstSubDevSclDevAttr)
{
    MI_U32 u32Ret = MI_SUCCESS;

    if (u32SubDevIndex == 0)
    {
        pstSubDevSclDevAttr->u32NeedUseHWOutPortMask = pstOrgSclDevAttr->u32NeedUseHWOutPortMask;
    }
    else
    {
        u32Ret = MI_ERR_SCL_INVALID_DEVID;
        DBG_ERR(779, "not support subdev %d\n", u32SubDevIndex);
    }

    return u32Ret;
}

MI_BOOL HAL_SCL_PLATFORM_MultiDevIdSupport(MI_SCL_DEV MultiDevId)
{
    MI_BOOL bSupport = TRUE;

    if (MultiDevId & MI_SCL_MULTI_DEV_MASK)
    {
        bSupport = FALSE;
    }

    return bSupport;
}

MI_S32 HAL_SCL_PLATFORM_GetInputMaxWidth(MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_U16 *pu16InputMaxWidth)
{
    switch (eSrcSelect)
    {
        case E_MI_SCL_SRC_FROM_ISP_REALTIME:
        case E_MI_SCL_SRC_FROM_YUV_REALTIME:
        case E_MI_SCL_SRC_FROM_ISP_REALTIME1:
        case E_MI_SCL_SRC_FROM_YUV_REALTIME1:
            *pu16InputMaxWidth = 0xFFFF;
            break;
        case E_MI_SCL_SRC_FROM_RDMA0:
            *pu16InputMaxWidth = 3840;
            break;
        default:
            *pu16InputMaxWidth = 0;
            DBG_ERR(819, "Src %d not support \n", eSrcSelect);
            break;
    }

    return MI_SUCCESS;
}

MI_S32 HAL_SCL_PLATFORM_GetInputMaxHeight(MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_U16 *pu16InputMaxHeight)
{
    *pu16InputMaxHeight = 0xFFFF;

    return MI_SUCCESS;
}

MI_S32 HAL_SCL_PLATFORM_GetOutputMaxWidth(MI_SCL_HWSclId_e eHWSclId, MI_SYS_CompressMode_e eCompressMode, MI_U16 *pu16OutputMaxWidth)
{
    switch (eHWSclId)
    {
        case E_MI_SCL_HWSCL0:
        case E_MI_SCL_HWSCL1:
            *pu16OutputMaxWidth = 3840;
            break;
        case E_MI_SCL_HWSCL2:
            *pu16OutputMaxWidth = 1280;
            break;
        default:
            *pu16OutputMaxWidth = 0;
            DBG_ERR(856, "HWscl %d,not support \n", eHWSclId);
            break;
    }

    return MI_SUCCESS;
}

MI_S32 HAL_SCL_PLATFORM_GetOutputMaxHeight(MI_SCL_HWSclId_e eHWSclId, MI_SYS_CompressMode_e eCompressMode, MI_U16 *pu16OutputMaxHeight)
{
    *pu16OutputMaxHeight = 0xFFFF;

    return MI_SUCCESS;
}

MI_S32 HAL_SCL_PLATFORM_GetSourcePatternDev(MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_U32 *pu32PatDevId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (eSrcSelect)
    {
        case E_MI_SCL_SRC_FROM_ISP_REALTIME:
            *pu32PatDevId = 0;
            break;
        case E_MI_SCL_SRC_FROM_YUV_REALTIME:
            *pu32PatDevId = 1;
            break;
        case E_MI_SCL_SRC_FROM_ISP_REALTIME1:
            *pu32PatDevId = 2;
            break;
        case E_MI_SCL_SRC_FROM_YUV_REALTIME1:
            *pu32PatDevId = 3;
            break;
        default:
            DBG_ERR(891, "src %d not support pattern source\n", eSrcSelect);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
            break;
    }

    return s32Ret;
}

HAL_SCL_CHIP_RamType_e HAL_SCL_PLATFORM_SupportEmiImi(void)
{
    return E_HAL_SCL_RAM_TYPE_EMI;
}

MI_BOOL HAL_SCL_PLATFORM_SupportDDALineBufMd(MHalSclDdaHvspConfig_t *pstSize, MI_U16 u16Linebuf)
{
    MI_BOOL bSupport = pstSize->u16DdaOutW >= u16Linebuf / 2;

    return bSupport;
}

MI_BOOL HAL_SCL_PLATFORM_SupportMultiRing(void)
{
    return TRUE;
}

MI_S32 HAL_SCL_PLATFORM_GetScalingdownMaxMultiples(MI_U16 *u16MaxMultiples)
{
    *u16MaxMultiples = 0xFFFF;

    return MI_SUCCESS;
}

MI_S32 HAL_SCL_PLATFORM_GetOutputMinSize(MI_SCL_HWSclId_e eHWSclId, MI_U16 *pu16OutputMinWidth, MI_U16 *pu16OutputMinHeight)
{
    if (pu16OutputMinWidth)
    {
        *pu16OutputMinWidth = 16;
        *pu16OutputMinHeight = 16;
    }

    return MI_SUCCESS;
}

MI_S32 HAL_SCL_PLATFORM_GetOutWidthPixelAlign(MI_SCL_HWSclId_e eHwSclId, MI_SYS_PixelFormat_e ePixelFormat, MI_U16 *u16WAlign)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (ePixelFormat)
    {
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
        case E_MI_SYS_PIXEL_FRAME_ABGR8888:
        case E_MI_SYS_PIXEL_FRAME_BGRA8888:
        case E_MI_SYS_PIXEL_FRAME_RGB565:
            *u16WAlign = 1;
            break;
        default:
            *u16WAlign = 2;
            break;
    }

    return s32Ret;
}

MI_S32 HAL_SCL_PLATFORM_GetHvspInWidthPixelAlign(MI_U16 *u16WAlign)
{
    *u16WAlign = 2;

    return MI_SUCCESS;
}

MI_S32 HAL_SCL_PLATFORM_GetYOnlyPixelFmtPlaneNum(void)
{
    return 1;
}

MI_BOOL HAL_SCL_PLATFORM_SupportDfsClk(void)
{
    return TRUE;
}

MI_BOOL HAL_SCL_PLATFORM_DevSupportPort(MI_SCL_DEV DevId, MI_U32 u32NeedUseHWOutPortMask)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (u32NeedUseHWOutPortMask == 0 || u32NeedUseHWOutPortMask > (E_MI_SCL_HWSCL0 | E_MI_SCL_HWSCL1 | E_MI_SCL_HWSCL2))
    {
        DBG_ERR(1018, "Dev%d, u32NeedUseHWOutPortMask %d err \n", DevId, u32NeedUseHWOutPortMask);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        goto EXIT;
    }

EXIT:
    return s32Ret;
}

MI_BOOL HAL_SCL_PLATFORM_SupportRotReAttach(void)
{
    return FALSE;
}

MI_BOOL HAL_SCL_PLATFORM_SupportMultiRingMirror(MI_BOOL bMirror)
{
    return TRUE;
}

MI_BOOL HAL_SCL_PLATFORM_SupportMultiRingFlip(MI_BOOL bFlip)
{
    return !bFlip;
}

MI_BOOL HAL_SCL_PLATFORM_SupportMultiRingPixel(MI_SYS_PixelFormat_e ePixelFormat)
{
    return ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
}

MI_BOOL HAL_SCL_PLATFORM_SupportPtsFifo(void)
{
    return FALSE;
}

MI_BOOL HAL_SCL_PLATFORM_SupportVencEntryPts(void)
{
    return TRUE;
}

MI_BOOL HAL_SCL_PLATFORM_SupportPipeDbg(void)
{
    return TRUE;
}

MI_BOOL HAL_SCL_PLATFORM_SupportBlockBase(void)
{
    return TRUE;
}

MI_BOOL HAL_SCL_PLATFORM_RdmaLimitWidth(MI_U16 u16InputWidth)
{
    return FALSE;
}

MI_BOOL HAL_SCL_PLATFORM_SupportRdmaSetPixfmtMinAlign(void)
{
    return TRUE;
}

MI_BOOL HAL_SCL_PLATFORM_SupportRealtimeH26x(void)
{
    return TRUE;
}
