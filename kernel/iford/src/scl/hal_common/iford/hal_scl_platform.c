#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_scl_datatype.h"
#include "internal/kernel/mi_common_internal.h"
#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal.h"
#include "../../mi_scl_impl_datatype.h"
#include "../../mi_scl_local.h"
#include "hal_scl_platform.h"
MI_S32 MI_SCL_TRANS_PixelStorage(MI_SYS_PixelFormat_e ePixelFormat, MI_SCL_IMPL_PixelStorageType_e *pePixelStorageType);

#define HAL_SCL_PLATFORM_DEV_NUM   2
#define HAL_SCL_PLATFORM_CLK_NUM   3
#define HAL_SCL_PLATFORM_FRAME_NUM 3
#define HAL_SCL_PLATFORM_MAX_WIDTH 2560

MI_BOOL HAL_SCL_PLATFORM_SupportRdmaCrop(MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_U32 u32BindMode, MI_SYS_CompressMode_e eCompressMode)
{
    if (((eSrcSelect < E_MI_SCL_SRC_FROM_YUV_REALTIME1) && ((~(0x134U >> (eSrcSelect & 0xff)) & 1) == 0)) && (u32BindMode == 1))
        return eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE;
    return 0;
}

MI_BOOL HAL_SCL_PLATFORM_SupportOutputCrop(MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    return eSrcSelect != E_MI_SCL_SRC_FROM_RDMA_ROT;
}

MI_BOOL HAL_SCL_PLATFORM_DevSupportRot(MI_U32 u32SclSrcMask)
{
    return (MI_BOOL)((u32SclSrcMask << 0x1a) >> 0x1f);
}

MI_BOOL HAL_SCL_PLATFORM_DevSupportInputCE(MI_U32 u32SclSrcMask, MI_SYS_CompressMode_e eCompressMode)
{
    if (eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE)
    {
        if (u32SclSrcMask != 0x40)
            return 1;
        DBG_ERR(71, "scl input SrcMask %d only have MAP dev, not support compress %d \n", 0x40, 0);
    }
    else
        DBG_ERR(85, "scl input not support compress %d \n", eCompressMode);
    return 0;
}

MI_BOOL HAL_SCL_PLATFORM_SupportInputCE(MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_SYS_CompressMode_e eCompressMode)
{
    if (eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE)
    {
        if (eSrcSelect != E_MI_SCL_SRC_FROM_RDMA_MAP)
            return 1;
        DBG_ERR(103, "scl input Src %d, not support compress %d \n", 6, 0);
    }
    else
        DBG_ERR(116, "scl input not support compress %d \n", eCompressMode);
    return 0;
}

MI_BOOL HAL_SCL_PLATFORM_SupportOutputCE(MI_SYS_CompressMode_e eCompressMode)
{
    if (eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE)
        return eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE;
    DBG_ERR(139, "scl output not support compress %d \n", eCompressMode);
    return eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE;
}

MI_BOOL HAL_SCL_PLATFORM_SupportInputBufferConfig(MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    u8 bVar1;

    if (eSrcSelect < E_MI_SCL_SRC_FROM_YUV_REALTIME1)
    {
        bVar1 = ~(u8)(0x174 >> (eSrcSelect & 0xff)) & 1;
    }
    else
        bVar1 = 1;
    return bVar1 ^ 1;
}

MI_BOOL HAL_SCL_PLATFORM_SupportInputImiEmiMode(MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    u8 bVar1;

    if (eSrcSelect < E_MI_SCL_SRC_FROM_YUV_REALTIME1)
    {
        bVar1 = ~(u8)(0x114 >> (eSrcSelect & 0xff)) & 1;
    }
    else
        bVar1 = 1;
    return bVar1 ^ 1;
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
    if (eSrcSelect != E_MI_SCL_SRC_FROM_YUV_REALTIME)
        return eSrcSelect == E_MI_SCL_SRC_FROM_YUV_REALTIME1;
    return 1;
}

MI_BOOL HAL_SCL_PLATFORM_SupportInputRingMode(MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    return eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_MAP;
}

MI_BOOL HAL_SCL_PLATFORM_SupportInputLowlatency(MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    if (eSrcSelect != E_MI_SCL_SRC_FROM_RDMA0)
        return eSrcSelect == E_MI_SCL_SRC_FROM_RDMA1;
    return 1;
}

MI_BOOL HAL_SCL_PLATFORM_SupportOutputTileMode(MI_SCL_HWSclId_e eHWSclId)
{
    DBG_ERR(224, "scl HWSclId %d not support tilemode\n", eHWSclId);
    return 0;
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
            DBG_ERR(0xf4, "pixel %d,not support Mirror enable\n", ePixelFormat);
            return FALSE;
        }
    }

    return TRUE;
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
        DBG_ERR(0x138, "already bind jpeg realtiem pixel %d,not support bind pixel %d \n", eLockPixel, eJpePixel);
        return FALSE;
    }

    return TRUE;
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

MI_S32 HAL_SCL_PLATFORM_GetInputWHAlign(MI_SYS_BindType_e eBindType, MI_SYS_PixelFormat_e ePixelFormat, MI_SYS_CompressMode_e eCompressMode, MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_SYS_WindowSize_t *pstWinAlign)
{
    MI_U16 MVar3;
    int v2;

    pstWinAlign->u16Height = 2;
    if (eBindType == E_MI_SYS_BIND_TYPE_FRAME_BASE)
    {
        if (eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE)
        {
            if (eSrcSelect != E_MI_SCL_SRC_FROM_RDMA_ROT)
            {
                if (ePixelFormat < E_MI_SYS_PIXEL_FRAME_FBC_420)
                {
                    switch (ePixelFormat)
                    {
                        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
                        case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
                        case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
                        case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
                            MVar3 = 8;
                            break;
                        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
                        case E_MI_SYS_PIXEL_FRAME_ABGR8888:
                        case E_MI_SYS_PIXEL_FRAME_BGRA8888:
                            MVar3 = 4;
                            break;
                        default:
                            goto LAB_6000f3d2;
                        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
                            MVar3 = 0x10;
                            break;
                        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
                        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
                        LAB_6000f41c:
                            MVar3 = 0x10;
                            goto LAB_6000f3aa;
                        case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
                            MVar3 = 0x20;
                            break;
                        case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
                        code_r0x6000f420:
                            MVar3 = 0x20;
                            goto LAB_6000f3aa;
                    }
                    pstWinAlign->u16Width = MVar3;
                    pstWinAlign->u16Height = 1;
                    return 0;
                }
                if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_GRAY8)
                    goto LAB_6000f41c;
            LAB_6000f3d2:
                pstWinAlign->u16Width = 1;
                v2 = 1;
                eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
                DBG_ERR(405, "scl bindtype %d compress mode %d not support pixelformat %d \n", 1, eCompressMode, ePixelFormat);
                return MI_ERR_SCL_NOT_SUPPORT;
            }
        }
        else
        {
            v2 = 1;
            if (eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT)
            {
                if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
                {
                    pstWinAlign->u16Height = 1;
                    pstWinAlign->u16Width = 0x20;
                    return 0;
                }
                if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
                {
                    MVar3 = 0x40;
                    goto LAB_6000f3aa;
                }
                pstWinAlign->u16Width = 1;
                DBG_ERR(426, "scl bindtype %d compress mode %d not support pixelformat %d \n", v2, eCompressMode, ePixelFormat);
                return MI_ERR_SCL_NOT_SUPPORT;
            }
            if (eCompressMode != E_MI_SYS_COMPRESS_MODE_SFBC2)
            {
                pstWinAlign->u16Width = 1;
                DBG_ERR(448, "scl bindtype %d not support compress mode %d \n", eBindType, eCompressMode);
                return MI_ERR_SCL_NOT_SUPPORT;
            }
            if (ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
            {
                pstWinAlign->u16Width = 1;
                DBG_ERR(440, "scl bindtype %d compress mode %d not support pixelformat %d \n", v2, eCompressMode, ePixelFormat);
                return MI_ERR_SCL_NOT_SUPPORT;
            }
        }
    }
    else if (eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
    {
        if (eCompressMode != E_MI_SYS_COMPRESS_MODE_SFBC2)
        {
            pstWinAlign->u16Width = 1;
            DBG_ERR(470, "scl eBindType %d not support compress mode %d \n", eBindType, eCompressMode);
            return MI_ERR_SCL_NOT_SUPPORT;
        }
        if (ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
        {
            pstWinAlign->u16Width = 1;
            eBindType = E_MI_SYS_BIND_TYPE_HW_AUTOSYNC|E_MI_SYS_BIND_TYPE_FRAME_BASE;
            eCompressMode = ePixelFormat;
            DBG_ERR(463, "scl RDMA compress mode %d not support pixelformat %d \n", eBindType, eCompressMode);
            return MI_ERR_SCL_NOT_SUPPORT;
        }
    }
    else if (eBindType == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
    {
        if (eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE)
        {
            switch (ePixelFormat)
            {
                case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
                case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
                case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
                case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
                    MVar3 = 8;
                    break;
                case E_MI_SYS_PIXEL_FRAME_ARGB8888:
                case E_MI_SYS_PIXEL_FRAME_ABGR8888:
                case E_MI_SYS_PIXEL_FRAME_BGRA8888:
                    MVar3 = 4;
                    break;
                default:
                    pstWinAlign->u16Width = 1;
                    v2 = 8;
                    eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
                    DBG_ERR(502, "scl bindtype %d compress mode %d not support pixelformat %d \n", 8, eCompressMode, ePixelFormat);
                    return MI_ERR_SCL_NOT_SUPPORT;
                case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
                case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
                case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
                    goto LAB_6000f41c;
                case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
                case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
                    goto code_r0x6000f420;
            }
            goto LAB_6000f3aa;
        }
        pstWinAlign->u16Width = 1;
        DBG_ERR(511, "scl eBindType %d not support compress mode %d \n", eBindType, eCompressMode);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    MVar3 = 2;
LAB_6000f3aa:
    pstWinAlign->u16Width = MVar3;
    return 0;
}

MI_S32 HAL_SCL_PLATFORM_GetBufferWinAlign(MI_SYS_BindType_e eBindType, MI_SYS_PixelFormat_e ePixelFormat, MI_SYS_CompressMode_e eCompressMode, MI_SYS_WindowSize_t *pstBufferWinAlign)
{
    MI_U16 MVar2;

    if (eBindType == E_MI_SYS_BIND_TYPE_FRAME_BASE)
    {
        if (eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE)
        {
            if ((1 < ePixelFormat - E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420) && (ePixelFormat != E_MI_SYS_PIXEL_FRAME_GRAY8))
            {
                if (ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)
                {
                    if (ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR)
                    {
                        pstBufferWinAlign->u16Height = 1;
                        pstBufferWinAlign->u16Width = 0x10;
                        return 0;
                    }
                    goto LAB_6000f5d4;
                }
                goto LAB_6000f5cc;
            }
        }
        else
        {
            if (eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT)
            {
                if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
                {
                LAB_6000f5d4:
                    pstBufferWinAlign->u16Width = 0x20;
                    MVar2 = 1;
                    goto LAB_6000f5da;
                }
                if (ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
                {
                    pstBufferWinAlign->u16Width = 1;
                    pstBufferWinAlign->u16Height = 1;
                    DBG_ERR(570, "scl eBindType %d compress mode %d not support pixelformat %d \n", eBindType, eCompressMode, ePixelFormat);
                    return MI_ERR_SCL_NOT_SUPPORT;
                }
                MVar2 = 0x40;
                goto LAB_6000f5c2;
            }
            if (eCompressMode != E_MI_SYS_COMPRESS_MODE_SFBC2)
            {
                if (eCompressMode != E_MI_SYS_COMPRESS_MODE_IFC)
                {
                    pstBufferWinAlign->u16Width = 1;
                    pstBufferWinAlign->u16Height = 1;
                    DBG_ERR(612, "scl eBindType %d not support compress mode %d \n", eBindType, eCompressMode);
                    return MI_ERR_SCL_NOT_SUPPORT;
                }
                if (ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
                {
                    pstBufferWinAlign->u16Width = 1;
                    pstBufferWinAlign->u16Height = 1;
                    DBG_ERR(603, "scl eBindType %d compress mode %d not support pixelformat %d \n", eBindType, eCompressMode, ePixelFormat);
                    return MI_ERR_SCL_NOT_SUPPORT;
                }
            LAB_6000f650:
                pstBufferWinAlign->u16Width = 0x80;
                MVar2 = 8;
                goto LAB_6000f5da;
            }
            if (ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
            {
                pstBufferWinAlign->u16Width = 1;
                pstBufferWinAlign->u16Height = 1;
                DBG_ERR(586, "scl eBindType %d compress mode %d not support pixelformat %d \n", eBindType, eCompressMode, ePixelFormat);
                return MI_ERR_SCL_NOT_SUPPORT;
            }
        }
    LAB_6000f5c0:
        MVar2 = 0x10;
    }
    else
    {
        if (eBindType == E_MI_SYS_BIND_TYPE_HW_RING)
        {
            if (eCompressMode == E_MI_SYS_COMPRESS_MODE_SFBC2)
            {
                if (ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
                {
                    pstBufferWinAlign->u16Width = 1;
                    pstBufferWinAlign->u16Height = 1;
                    DBG_ERR(629, "scl eBindType %d compress mode %d not support pixelformat %d \n", eBindType, eCompressMode, ePixelFormat);
                    return MI_ERR_SCL_NOT_SUPPORT;
                }
                goto LAB_6000f5c0;
            }
            if (eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC)
            {
                if (ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
                {
                    pstBufferWinAlign->u16Width = 1;
                    pstBufferWinAlign->u16Height = 1;
                    DBG_ERR(646, "scl eBindType %d compress mode %d not support pixelformat %d \n", eBindType, eCompressMode, ePixelFormat);
                    return MI_ERR_SCL_NOT_SUPPORT;
                }
                goto LAB_6000f650;
            }
            if (eCompressMode != E_MI_SYS_COMPRESS_MODE_NONE)
            {
                pstBufferWinAlign->u16Width = 1;
                pstBufferWinAlign->u16Height = 1;
                DBG_ERR(669, "scl eBindType %d not support compress mode %d \n", eBindType, eCompressMode);
                return MI_ERR_SCL_NOT_SUPPORT;
            }
        }
        else
        {
            if (eBindType != E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
            {
                MVar2 = 2;
                pstBufferWinAlign->u16Width = 2;
                goto LAB_6000f5da;
            }
            if (eCompressMode != E_MI_SYS_COMPRESS_MODE_NONE)
            {
                pstBufferWinAlign->u16Width = 1;
                pstBufferWinAlign->u16Height = 1;
                DBG_ERR(693, "scl eBindType %d not support compress mode %d \n", eBindType, eCompressMode);
                return MI_ERR_SCL_NOT_SUPPORT;
            }
        }
        if (1 < ePixelFormat - E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR)
            goto LAB_6000f5c0;
    LAB_6000f5cc:
        MVar2 = 0x20;
    }
LAB_6000f5c2:
    pstBufferWinAlign->u16Width = MVar2;
    MVar2 = 2;
LAB_6000f5da:
    pstBufferWinAlign->u16Height = MVar2;
    return 0;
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
        DBG_ERR(0x2d3, "Dev %d err, max %d not support \n", devId, HAL_SCL_PLATFORM_DEV_NUM);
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

    DBG_ERR(0x2e6, "not support subdev %d\n", u32SubDevIndex);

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
            *pu16InputMaxWidth = 0xFFFF;
            break;
        case E_MI_SCL_SRC_FROM_RDMA0:
            *pu16InputMaxWidth = 3840;
            break;
        default:
            *pu16InputMaxWidth = 0;
            DBG_ERR(782, "Src %d not support \n", eSrcSelect);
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
            *pu16OutputMaxWidth = 3840;
            break;
        case E_MI_SCL_HWSCL2:
            *pu16OutputMaxWidth = 1920;
            break;
        default:
            *pu16OutputMaxWidth = 0;
            DBG_ERR(806, "HWscl %d,not support \n", eHWSclId);
            break;
    }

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
            DBG_ERR(831, "src %d not support pattern source\n", eSrcSelect);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
            break;
    }

    return s32Ret;
}

MI_S32 HAL_SCL_PLATFORM_GetOutPutRealTimeRamType(MI_SYS_RAM_e *peRam)
{
    *peRam = E_MI_SYS_DRAM;

    return MI_SUCCESS;
}

MI_BOOL HAL_SCL_PLATFORM_SupportDDALineBufMd(void)
{
    return 1;
}

MI_BOOL HAL_SCL_PLATFORM_SupportMultiRing(void)
{
    return TRUE;
}

MI_BOOL HAL_SCL_PLATFORM_SupportDfsClk(void)
{
    return HAL_SCL_PLATFORM_SupportDDALineBufMd();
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
