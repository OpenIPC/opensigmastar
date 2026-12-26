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

MI_S32 MI_SCL_TRANS_GetSclRamSize(MI_U16 u16RingLineCnt, MI_SYS_PixelFormat_e ePixelFormat, MI_SYS_WindowSize_t *pstSCLOutputSize, MI_U32 u32InputStride,
                                  MI_SYS_FrameBufExtraConfig_t *pstOutputSizeBufAlign, MI_U32 *pu32RamSize)
{
    MI_S32 s32Ret        = MI_SUCCESS;
    MI_U8 u8BytePerPixel = 0;
    MI_U32 u32Stride     = u32InputStride;
    MI_U16 u16LineCnt    = 0;
    HAL_SCL_CHIP_RamType_e eRam;

    if (u32Stride == 0)
    {
        if (pstSCLOutputSize->u16Width)
        {
            if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY)
            {
                u8BytePerPixel = 2;
            }
            else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
            {
                u8BytePerPixel = 1;
            }
            u32Stride = pstSCLOutputSize->u16Width * u8BytePerPixel;
        }
        else
        {
            DBG_ERR(55, "param error\n");
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
            goto EXIT;
        }
    }
    eRam = HAL_SCL_PLATFORM_SupportEmiImi();
    MI_SCL_DRVCFG_GetRingLineCnt(u16RingLineCnt, eRam, ePixelFormat, pstSCLOutputSize->u16Height, &u16LineCnt);
    if (pstOutputSizeBufAlign->u16BufHAlignment)
    {
        u32Stride = ALIGN_UP_DIV(u32Stride, pstOutputSizeBufAlign->u16BufHAlignment);
    }
    if (pstOutputSizeBufAlign->u16BufVAlignment)
    {
        u16LineCnt = ALIGN_UP_DIV(u16LineCnt, pstOutputSizeBufAlign->u16BufVAlignment);
    }

    if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY)
    {
        *pu32RamSize = u32Stride * u16LineCnt;
    }
    else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        *pu32RamSize = u32Stride * u16LineCnt * 3 / 2;
    }
    else
    {
        DBG_ERR(81, "pixel %d no support\n", ePixelFormat);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        goto EXIT;
    }

EXIT:
    return s32Ret;
}

MI_S32 MI_SCL_TRANS_PixelStorage(MI_SYS_PixelFormat_e ePixelFormat, MI_SCL_IMPL_PixelStorageType_e *pePixelStorageType)
{
    if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
        || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
    {
        *pePixelStorageType = E_MI_SCL_PIXEL_STORAGE_YUV_PACKED;
    }
    else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)
    {
        *pePixelStorageType = E_MI_SCL_PIXEL_STORAGE_YUV_PLANAR;
    }
    else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420
             || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21)
    {
        *pePixelStorageType = E_MI_SCL_PIXEL_STORAGE_YUV_SEMIPLANAR;
    }
    else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_ARGB8888 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_ABGR8888
             || ePixelFormat == E_MI_SYS_PIXEL_FRAME_BGRA8888)
    {
        *pePixelStorageType = E_MI_SCL_PIXEL_STORAGE_ARGB_8888;
    }
    else
    {
        *pePixelStorageType = E_MI_SCL_PIXEL_STORAGE_INVALID;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_TRANS_ByteWritePixelOffsetByte(MI_SYS_PixelFormat_e ePixelFormat, MI_U16 *pPixelOffsetByte)
{
    MI_SCL_IMPL_PixelStorageType_e ePixelStorageType = E_MI_SCL_PIXEL_STORAGE_INVALID;

    MI_SCL_TRANS_PixelStorage(ePixelFormat, &ePixelStorageType);
    switch (ePixelStorageType)
    {
        case E_MI_SCL_PIXEL_STORAGE_YUV_PACKED:
            *pPixelOffsetByte = 2;
            break;
        case E_MI_SCL_PIXEL_STORAGE_YUV_SEMIPLANAR:
        case E_MI_SCL_PIXEL_STORAGE_YUV_PLANAR:
            *pPixelOffsetByte = 1;
            break;
        case E_MI_SCL_PIXEL_STORAGE_ARGB_8888:
            *pPixelOffsetByte = 4;
            break;
        default:
            *pPixelOffsetByte = 1;
            DBG_ERR(148, "pixel %d storage type %d,no support\n", ePixelFormat, ePixelStorageType);
            break;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_TRANS_PixelToBit(MI_SYS_PixelFormat_e ePixel, MI_U32 u32Width, MI_U32 *pu32Bit)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (ePixel)
    {
        case E_MI_SYS_PIXEL_FRAME_RGB565:
        case E_MI_SYS_PIXEL_FRAME_ARGB1555:
        case E_MI_SYS_PIXEL_FRAME_ARGB4444:
            *pu32Bit = u32Width * 16;
            break;
        case E_MI_SYS_PIXEL_FRAME_I2:
            *pu32Bit = u32Width * 2;
            break;
        case E_MI_SYS_PIXEL_FRAME_I4:
            *pu32Bit = u32Width * 4;
            break;
        case E_MI_SYS_PIXEL_FRAME_I8:
            *pu32Bit = u32Width * 8;
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
            *pu32Bit = u32Width * 32;
            break;
        default:
            DBG_ERR(191, " pixel %d,not support\n", ePixel);
            *pu32Bit = 0;
            s32Ret   = MI_ERR_SCL_ILLEGAL_PARAM;
            break;
    }

    return s32Ret;
}

MI_S32 MI_SCL_TRANS_MIPixelToMHal(MI_SCL_IMPL_OutputRes_t *pstOutputPortRes, MI_SYS_PixelFormat_e ePixel, MHAL_COMMON_PixelFormat_e *peMhalPixel)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (ePixel)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            if (pstOutputPortRes->bEnableTileMode == TRUE)
            {
                *peMhalPixel = E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420_SSTILE;
            }
            else
            {
                *peMhalPixel = E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420;
            }
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
        case E_MI_SYS_PIXEL_FRAME_ABGR8888:
        case E_MI_SYS_PIXEL_FRAME_BGRA8888:
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
        case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
        case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
        case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
        case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
        case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
            *peMhalPixel = (MHAL_COMMON_PixelFormat_e)ePixel;
            break;
        default:
            DBG_ERR(236, " pixel %d,not support\n", ePixel);
            *peMhalPixel = E_MHAL_PIXEL_FRAME_FORMAT_MAX;
            s32Ret       = MI_ERR_SCL_ILLEGAL_PARAM;
            break;
    }

    return s32Ret;
}

MI_S32 MI_SCL_TRANS_StrideToWidth(MI_U32 u32Stride, MI_SYS_PixelFormat_e ePixel, MI_U32 *pu32Width)
{
    MI_U8 u8BytePerPixel = 1;

    if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
        || ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
    {
        u8BytePerPixel = 2;
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422 || ePixel == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420
             || ePixel == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21 || ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR
             || ePixel == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR || ePixel == E_MI_SYS_PIXEL_FRAME_FBC_420 || ePixel == E_MI_SYS_PIXEL_FRAME_GRAY8)
    {
        u8BytePerPixel = 1;
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_ARGB8888 || ePixel == E_MI_SYS_PIXEL_FRAME_ABGR8888 || ePixel == E_MI_SYS_PIXEL_FRAME_BGRA8888)
    {
        u8BytePerPixel = 4;
    }
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_RGB565)
    {
        u8BytePerPixel = 2;
    }
    else
    {
        DBG_ERR(272, "pixel %d no support \n", ePixel);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }

    *pu32Width = u32Stride / u8BytePerPixel;

    return MI_SUCCESS;
}

MI_S32 MI_SCL_TRANS_MISclIdToMhalDmaPort(MI_SCL_HWSclId_e eMISclId, MHalSclDmaPort_e *peMhalDmaPort)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (eMISclId)
    {
        case E_MI_SCL_HWSCL0:
            *peMhalDmaPort = E_MHAL_SCL_OUTPUT_PORT0;
            break;
        case E_MI_SCL_HWSCL1:
            *peMhalDmaPort = E_MHAL_SCL_OUTPUT_PORT1;
            break;
        case E_MI_SCL_HWSCL2:
            *peMhalDmaPort = E_MHAL_SCL_OUTPUT_PORT2;
            break;
        case E_MI_SCL_HWSCL3:
            *peMhalDmaPort = E_MHAL_SCL_OUTPUT_PORT3;
            break;
        case E_MI_SCL_HWSCL4:
            *peMhalDmaPort = E_MHAL_SCL_OUTPUT_PORT4;
            break;
        case E_MI_SCL_HWSCL5:
            *peMhalDmaPort = E_MHAL_SCL_OUTPUT_PORT5;
            break;
        case E_MI_SCL_HWSCL6:
            *peMhalDmaPort = E_MHAL_SCL_OUTPUT_PORT6;
            break;
        case E_MI_SCL_HWSCL7:
            *peMhalDmaPort = E_MHAL_SCL_OUTPUT_PORT7;
            break;
        case E_MI_SCL_HWSCL8:
            *peMhalDmaPort = E_MHAL_SCL_OUTPUT_PORT8;
            break;
        default:
            DBG_ERR(313, "MI HW SclId %d invalid, find wdma id fail \n", eMISclId);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;

            break;
    }

    return s32Ret;
}

MI_S32 MI_SCL_TRANS_MhalDmaPortToRgnSclId(MHalSclDmaPort_e eDmaPort, MI_S32 *ps32RgnSclId)
{
    mi_rgn_ProcessSclId_e eRgnSclId = E_MI_RGN_SCL_MAX;

    switch (eDmaPort)
    {
        case E_MHAL_SCL_OUTPUT_PORT0:
            eRgnSclId = E_MI_RGN_SCL0;
            break;
        case E_MHAL_SCL_OUTPUT_PORT1:
            eRgnSclId = E_MI_RGN_SCL1;
            break;
        case E_MHAL_SCL_OUTPUT_PORT2:
            eRgnSclId = E_MI_RGN_SCL2;
            break;
        case E_MHAL_SCL_OUTPUT_PORT3:
            eRgnSclId = E_MI_RGN_SCL3;
            break;
        case E_MHAL_SCL_OUTPUT_PORT4:
            eRgnSclId = E_MI_RGN_SCL4;
            break;
        case E_MHAL_SCL_OUTPUT_PORT5:
            eRgnSclId = E_MI_RGN_SCL5;
            break;
        case E_MHAL_SCL_OUTPUT_PORT6:
            eRgnSclId = E_MI_RGN_SCL6;
            break;
        case E_MHAL_SCL_OUTPUT_PORT7:
            eRgnSclId = E_MI_RGN_SCL7;
            break;
        case E_MHAL_SCL_OUTPUT_PORT8:
            eRgnSclId = E_MI_RGN_SCL8;
            break;
        case E_MHAL_SCL_OUTPUT_PORTROT:
            eRgnSclId = E_MI_RGN_SCL_MAX;
            break;
        default:
            DBG_ERR(357, "mhal wdma id  %d invalid\n", eDmaPort);
            eRgnSclId = E_MI_RGN_SCL_MAX;
            break;
    }
    *ps32RgnSclId = eRgnSclId;

    return MI_SUCCESS;
}

MI_S32 MI_SCL_TRANS_SclSrcSelectToRgnSrcType(MI_SCL_IMPL_SourceSelect_e eSrcSelect, void *ptr)
{
    mi_rgn_ProcessSourceType_e *peSrcType = ptr;

    switch (eSrcSelect)
    {
        case E_MI_SCL_SRC_FROM_ISP_REALTIME:
            *peSrcType = E_MI_RGN_SRC_TYPE_SCL_ISP0;
            break;
        case E_MI_SCL_SRC_FROM_ISP_REALTIME1:
            *peSrcType = E_MI_RGN_SRC_TYPE_SCL_ISP1;
            break;
        case E_MI_SCL_SRC_FROM_RDMA0:
            *peSrcType = E_MI_RGN_SRC_TYPE_SCL_RDMA0;
            break;
        case E_MI_SCL_SRC_FROM_RDMA1:
            *peSrcType = E_MI_RGN_SRC_TYPE_SCL_RDMA1;
            break;
        case E_MI_SCL_SRC_FROM_RDMA2:
            *peSrcType = E_MI_RGN_SRC_TYPE_SCL_RDMA2;
            break;
        case E_MI_SCL_SRC_FROM_RDMA_ROT:
            *peSrcType = E_MI_RGN_SRC_TYPE_SCL_RDMA_ROT;
            break;
        case E_MI_SCL_SRC_FROM_RDMA_MAP:
            *peSrcType = E_MI_RGN_SRC_TYPE_SCL_RDMA_MAP;
            break;
        case E_MI_SCL_SRC_FROM_YUV_REALTIME:
            *peSrcType = E_MI_RGN_SRC_TYPE_SCL_VIF0;
            break;
        case E_MI_SCL_SRC_FROM_YUV_REALTIME1:
            *peSrcType = E_MI_RGN_SRC_TYPE_SCL_VIF1;
            break;
        case E_MI_SCL_SRC_FROM_HVP_REALTIME0:
            *peSrcType = E_MI_RGN_SRC_TYPE_SCL_HVP0;
            break;
        case E_MI_SCL_SRC_FROM_VDEC:
            *peSrcType = E_MI_RGN_SRC_TYPE_SCL_VDEC;
            break;
        default:
            *peSrcType = E_MI_RGN_SRC_TYPE_MAX;
            break;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_TRANS_SysPixelToRgnPixel(MI_SYS_PixelFormat_e eSysPixel, void *ptr)
{
    MI_S32 s32Ret             = MI_SUCCESS;
    mi_rgn_BufFmt_e *peRgnFmt = (mi_rgn_BufFmt_e *)ptr;

    switch (eSysPixel)
    {
        case E_MI_SYS_PIXEL_FRAME_ARGB1555:
            *peRgnFmt = E_MI_RGN_BUF_FMT_ARGB1555;
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB4444:
            *peRgnFmt = E_MI_RGN_BUF_FMT_ARGB4444;
            break;
        case E_MI_SYS_PIXEL_FRAME_I2:
            *peRgnFmt = E_MI_RGN_BUF_FMT_2BPP;
            break;
        case E_MI_SYS_PIXEL_FRAME_I4:
            *peRgnFmt = E_MI_RGN_BUF_FMT_4BPP;
            break;
        case E_MI_SYS_PIXEL_FRAME_I8:
            *peRgnFmt = E_MI_RGN_BUF_FMT_8BPP;
            break;
        case E_MI_SYS_PIXEL_FRAME_RGB565:
            *peRgnFmt = E_MI_RGN_BUF_FMT_RGB565;
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
            *peRgnFmt = E_MI_RGN_BUF_FMT_ARGB8888;
            break;
        default:
            DBG_ERR(489, "sys pixel %d,rgn not support\n", eSysPixel);
            *peRgnFmt = E_MI_RGN_BUF_FMT_MAX;
            s32Ret      = MI_ERR_SCL_NOT_SUPPORT;
            break;
    }

    return s32Ret;
}

MI_S32 MI_SCL_TRANS_LayOutToBindMode(MI_SYS_FrameData_PhySignalType ePhylayoutType, MI_U32 *pu32BindMode)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (ePhylayoutType)
    {
        case REALTIME_FRAME_DATA:
            *pu32BindMode = E_MI_SYS_BIND_TYPE_REALTIME;
            break;
        case RINGBUF_FRAME_DATA:
            *pu32BindMode = E_MI_SYS_BIND_TYPE_HW_RING;
            break;
        case NORMAL_FRAME_DATA:
            *pu32BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
            break;
        case AUTOSYNC_FRAME_DATA:
            *pu32BindMode = E_MI_SYS_BIND_TYPE_HW_AUTOSYNC;
            break;
        default:
            DBG_ERR(521, "ePhylayoutType %d, err \n", ePhylayoutType);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
            break;
    }

    return s32Ret;
}

MI_S32 MI_SCL_TRANS_BindModeToDmaType(MI_U32 u32BindMode, mi_sys_BindChnPort_t *pstBindModeInfo, MI_U32 u32LowLatenyParam,
                                      MI_SYS_FrameData_PhySignalType ePhylayoutType, MI_SYS_BufDataType_e eBufType, MHalSclWDMAType_e *peDmaType)
{
    MI_S32 s32Ret                                  = MI_SUCCESS;
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = gp_stSclModDbgParams->pstModuleDbgAttr;

    if (u32BindMode != E_MI_SYS_BIND_TYPE_FRAME_BASE && u32BindMode != E_MI_SYS_BIND_TYPE_HW_RING && u32BindMode != E_MI_SYS_BIND_TYPE_REALTIME
        && u32BindMode != E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
    {
        MI_SCL_TRANS_LayOutToBindMode(ePhylayoutType, &u32BindMode);
    }

    switch (u32BindMode)
    {
        case E_MI_SYS_BIND_TYPE_REALTIME:
            if (pstBindModeInfo->eModId == E_MI_MODULE_ID_DISP)
            {
                *peDmaType = E_MHAL_SCL_WDMA_TYPE_DISP;
            }
            else if (pstBindModeInfo->eModId == E_MI_MODULE_ID_JPD || pstBindModeInfo->eModId == E_MI_MODULE_ID_VENC)
            {
                *peDmaType = E_MHAL_SCL_WDMA_TYPE_HANDSHAKE_EMI_IMI;
            }
            if (pstBindModeInfo->eModId == E_MI_MODULE_ID_VENC && pstBindModeInfo->u8DevId == 0)
            {
                *peDmaType = E_MHAL_SCL_WDMA_TYPE_HANDSHAKE_MULTI_RING;
            }
            break;
        case E_MI_SYS_BIND_TYPE_HW_RING:
            if (pstBindModeInfo->eModId == E_MI_MODULE_ID_VENC)
            {
                if (pstBindModeInfo->u8DevId == MI_SCL_VENC_JPE_DEV_ID)
                {
                    *peDmaType = E_MHAL_SCL_WDMA_TYPE_HANDSHAKE_EMI_IMI;
                }
                else
                {
                    *peDmaType = pstModuleDbgAttr->bEnableMultiRing == TRUE ? E_MHAL_SCL_WDMA_TYPE_HANDSHAKE_MULTI_RING
                                                                           : E_MHAL_SCL_WDMA_TYPE_HANDSHAKE_RING;
                }
            }
            if (eBufType == E_MI_SYS_BUFDATA_FBC)
            {
                *peDmaType = E_MHAL_SCL_WDMA_TYPE_MAP_INPLACE;
            }
            break;
        case E_MI_SYS_BIND_TYPE_HW_AUTOSYNC:
            if (pstBindModeInfo->eModId == E_MI_MODULE_ID_LDC)
            {
                *peDmaType = E_MHAL_SCL_WDMA_TYPE_HANDSHAKE_HW_AUTOSYNC;
            }
            else if (pstBindModeInfo->eModId == E_MI_MODULE_ID_DISP)
            {
                *peDmaType = E_MHAL_SCL_WDMA_TYPE_NO_HANDSHAKE_HW_AUTOSYNC;
            }
            else
            {
                *peDmaType = E_MHAL_SCL_WDMA_TYPE_HANDSHAKE_RING;
            }
            break;
        case E_MI_SYS_BIND_TYPE_FRAME_BASE:
            *peDmaType = E_MHAL_SCL_WDMA_TYPE_NORMAL;
            break;
        default:
            DBG_ERR(607, "bindmode %d, err \n", u32BindMode);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
            break;
    }

    if (u32LowLatenyParam)
    {
        if (u32BindMode != E_MI_SYS_BIND_TYPE_FRAME_BASE)
        {
            DBG_ERR(615, "Err setting !! low latency mode only support normal frame mode.force Low latency mode. Match line %d,bindType is %d\n",
                    u32LowLatenyParam, u32BindMode);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        }
        *peDmaType = E_MHAL_SCL_WDMA_TYPE_LOW_LATENCY;
    }

    return s32Ret;
}

MHalSclEncDevice_e MI_SCL_TRANS_BindModuleDevidToMhalDevId(MI_U32 u8DevId, MI_ModuleId_e eModId)
{
    MHalSclEncDevice_e eEncNum = E_MHAL_SCL_ENC_DEVICE_0;

    if (eModId == E_MI_MODULE_ID_VENC)
    {
        switch (u8DevId)
        {
            case 0:
            case 8:
                eEncNum = E_MHAL_SCL_ENC_DEVICE_0;
                break;
            case 1:
            case 9:
                eEncNum = E_MHAL_SCL_ENC_DEVICE_1;
                break;
            default:
                DBG_ERR(654, "MI_VENC dev%d no support use default 0\n", u8DevId);
                break;
        }
    }
    else if (eModId == E_MI_MODULE_ID_JPD)
    {
        switch (u8DevId)
        {
            case 0:
                eEncNum = E_MHAL_SCL_ENC_DEVICE_0;
                break;
            case 1:
                eEncNum = E_MHAL_SCL_ENC_DEVICE_1;
                break;
            case 2:
                eEncNum = E_MHAL_SCL_ENC_DEVICE_2;
                break;
            case 3:
                eEncNum = E_MHAL_SCL_ENC_DEVICE_3;
                break;
            default:
                DBG_ERR(678, "MI_VENC dev%d no support use default 0\n", u8DevId);
                break;
        }
    }

    return eEncNum;
}

MI_S32 MI_SCL_TRANS_GetInputBufferValidStride(const MI_SCL_IMPL_CommonBuffInfo_t *const pstInputBuffInfo, MI_U32 *pu32Stride)
{
    if (pstInputBuffInfo->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT)
    {
        *pu32Stride = pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride[0] * 4 / 3;
    }
    else
    {
        *pu32Stride = pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride[0];
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_TRANS_GetInputBufferValidWin(MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo, MI_SYS_WindowRect_t *pstInputBuffWin,
                                                   MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    MI_S32 s32Ret        = MI_SUCCESS;
    MI_U32 u32VaildWidth = 0;
    MI_U16 u16WidthAlign  = pstInputBuffInfo->stPixelWHAlign.u16Width;
    MI_U16 u16HeightAlign = pstInputBuffInfo->stPixelWHAlign.u16Height;

    if (u16WidthAlign == 0 || u16HeightAlign == 0 || pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride[0] == 0)
    {
        DBG_ERR(714, "invalid parameter,stride %d, alignmentWH(%d,%d)\n", pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride[0], u16WidthAlign,
                u16HeightAlign);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }

    if (pstInputBuffInfo->eBufType == E_MI_SYS_BUFDATA_FRAME && eSrcSelect != E_MI_SCL_SRC_FROM_RDMA_ROT)
    {
        MI_U32 u32Stride = 0;

        MI_SCL_TRANS_GetInputBufferValidStride(pstInputBuffInfo, &u32Stride);
        s32Ret = MI_SCL_TRANS_StrideToWidth(u32Stride, pstInputBuffInfo->ePixelFormat, &u32VaildWidth);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(730, "Input compress %d, pixel %d, stride %d transWidth err\n", pstInputBuffInfo->eCompressMode, pstInputBuffInfo->ePixelFormat,
                    pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride[0]);
            return MI_ERR_SCL_ILLEGAL_PARAM;
        }
        pstInputBuffWin->u16Width  = ALIGN_DOWN_DIV(u32VaildWidth, u16WidthAlign);
        pstInputBuffWin->u16Height = ALIGN_DOWN_DIV((MI_U32)pstInputBuffWin->u16Height, (MI_U32)u16HeightAlign);
    }
    else
    {
        pstInputBuffWin->u16Width  = ALIGN_UP_DIV((MI_U32)pstInputBuffWin->u16Width, u16WidthAlign);
        pstInputBuffWin->u16Height = ALIGN_UP_DIV(pstInputBuffWin->u16Height, u16HeightAlign);
    }

    return s32Ret;
}

MI_S32 MI_SCL_TRANS_SysInputTaskToCommonBufferInfo(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                   MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo)
{
    MI_S32 s32Ret                              = MI_SUCCESS;
    MI_SYS_WindowRect_t *pstInputBuffRect      = &pstInputBuffInfo->stBufferRect;
    MI_SYS_WindowRect_t *pstContentCropRect    = &pstInputBuffInfo->stContentCropRect;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo  = &pstChnRes->stChnDbgInfo;
    MI_U32 u16BindMode                         = 0;

    if (pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        MI_SYS_FrameData_t *pstInputTaskFrameData = &pstInputTask->pastInputPortBufInfo[0]->stFrameData;

        pstInputBuffInfo->eBufType       = E_MI_SYS_BUFDATA_FRAME;
        pstInputBuffInfo->ePixelFormat   = pstInputTaskFrameData->ePixelFormat;
        pstInputBuffInfo->eCompressMode  = pstInputTaskFrameData->eCompressMode;
        pstInputBuffInfo->ePhylayoutType = pstInputTaskFrameData->ePhylayoutType;
        pstInputBuffInfo->u32BufSize     = pstInputTaskFrameData->u32BufSize;
        pstInputBuffRect->u16Height      = pstInputTaskFrameData->u16Height;
        pstInputBuffRect->u16Width       = pstInputTaskFrameData->u16Width;
        CamOsMemcpy(pstContentCropRect, &pstInputTaskFrameData->stContentCropWindow, sizeof(MI_SYS_WindowRect_t));
        CamOsMemcpy(pstInputBuffInfo->stPlaneBuffInfo[0].phyAddr, pstInputTaskFrameData->phyAddr, sizeof(pstInputTaskFrameData->phyAddr));
        CamOsMemcpy(pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride, pstInputTaskFrameData->u32Stride, sizeof(pstInputTaskFrameData->u32Stride));

        MI_SCL_DBG(778, pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_BUFFER,
                   "chn %d, buffertype %d, pixel %d, compress %d, width %d, height %d, contentcrop (%d,%d,%d,%d) \n", pstInputTask->u16ChnId,
                   pstInputBuffInfo->eBufType, pstInputBuffInfo->ePixelFormat, pstInputBuffInfo->eCompressMode, pstInputBuffRect->u16Width,
                   pstInputBuffRect->u16Height, pstContentCropRect->u16X, pstContentCropRect->u16Y, pstContentCropRect->u16Width,
                   pstContentCropRect->u16Height);
    }
    else if (pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FBC)
    {
        MI_SYS_FbcData_t *pstInputTaskFbcData = &pstInputTask->pastInputPortBufInfo[0]->stFbcData;

        pstInputBuffInfo->eBufType             = E_MI_SYS_BUFDATA_FBC;
        pstInputBuffInfo->ePixelFormat         = pstInputTaskFbcData->ePixelFormat;
        pstInputBuffInfo->eCompressMode        = pstInputTaskFbcData->eCompressMode;
        pstInputBuffInfo->ePhylayoutType       = pstInputTaskFbcData->ePhylayoutType;
        pstInputBuffInfo->u16RingHeapTotalLines = pstInputTaskFbcData->u16RingHeapTotalLines;
        pstInputBuffRect->u16Height            = pstInputTaskFbcData->u16Height;
        pstInputBuffRect->u16Width             = pstInputTaskFbcData->u16Width;
        pstContentCropRect->u16X               = 0;
        pstContentCropRect->u16Y               = 0;
        pstContentCropRect->u16Width           = pstInputTaskFbcData->u16Width;
        pstContentCropRect->u16Height          = pstInputTaskFbcData->u16Height;
        CamOsMemcpy(pstInputBuffInfo->stPlaneBuffInfo[0].phyAddr, pstInputTaskFbcData->phyAddr, sizeof(pstInputTaskFbcData->phyAddr));
        CamOsMemcpy(pstInputBuffInfo->stPlaneBuffInfo[0].u32Stride, pstInputTaskFbcData->u32Stride, sizeof(pstInputTaskFbcData->u32Stride));
        CamOsMemcpy(pstInputBuffInfo->phyFbcTableAddr, pstInputTaskFbcData->phyFbcTableAddr, sizeof(pstInputTaskFbcData->phyFbcTableAddr));
        MI_SCL_DBG(805, pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_BUFFER,
                   "chn %d, buffertype %d, pixel %d, compress %d, width %d, height %d, contentcrop (%d,%d,%d,%d) \n", pstInputTask->u16ChnId,
                   pstInputBuffInfo->eBufType, pstInputBuffInfo->ePixelFormat, pstInputBuffInfo->eCompressMode, pstInputBuffRect->u16Width,
                   pstInputBuffRect->u16Height, pstContentCropRect->u16X, pstContentCropRect->u16Y, pstContentCropRect->u16Width,
                   pstContentCropRect->u16Height);
    }
    else if (pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_META)
    {
    }
    else
    {
        DBG_ERR(848, "buffer type %d no support \n", pstInputTask->pastInputPortBufInfo[0]->eBufType);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    MI_SCL_TRANS_LayOutToBindMode(pstInputBuffInfo->ePhylayoutType, &u16BindMode);
    s32Ret = HAL_SCL_PLATFORM_GetBufferWinAlign(u16BindMode, pstInputBuffInfo->ePixelFormat, pstInputBuffInfo->eCompressMode,
                                                &pstInputBuffInfo->stBufferHValign);
    if (s32Ret != MI_SUCCESS)
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    s32Ret = HAL_SCL_PLATFORM_GetInWidthPixelAlign(u16BindMode, pstInputBuffInfo->ePixelFormat, pstInputBuffInfo->eCompressMode, pstChnRes->eSrcSelect,
                                                   &pstInputBuffInfo->stPixelWHAlign);
    if (s32Ret != MI_SUCCESS)
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (HAL_SCL_PLATFORM_SupportRdmaSetPixfmtMinAlign() == TRUE)
    {
        s32Ret = HAL_SCL_PLATFORM_GetInCropXYPixelAlign(u16BindMode, pstInputBuffInfo->ePixelFormat, pstInputBuffInfo->eCompressMode,
                                                        pstChnRes->eSrcSelect, &pstInputBuffInfo->stPixelCropXYAlign);
        if (s32Ret != MI_SUCCESS)
        {
            return MI_ERR_SCL_NOT_SUPPORT;
        }
    }
    if (pstInputBuffInfo->ePhylayoutType == NORMAL_FRAME_DATA)
    {
        s32Ret = _MI_SCL_TRANS_GetInputBufferValidWin(pstInputBuffInfo, pstInputBuffRect, pstChnRes->eSrcSelect);
        if (s32Ret != MI_SUCCESS)
        {
            return MI_ERR_SCL_NOT_SUPPORT;
        }
    }
    pstInputBuffInfo->u16TaskFence      = pstInputTask->u16TaskFence;
    pstInputBuffInfo->bCrcCheck         = pstInputTask->pastInputPortBufInfo[0]->bCrcCheck;
    pstInputBuffInfo->u32SequenceNumber = pstInputTask->pastInputPortBufInfo[0]->u32SequenceNumber;
    MI_SCL_DBG(899, pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_BUFFER, "chn %d, fence %d, bCrcCheck %d, u32SequenceNumber %d\n", pstInputTask->u16ChnId,
               pstInputBuffInfo->u16TaskFence, pstInputBuffInfo->bCrcCheck, pstInputBuffInfo->u32SequenceNumber);

    return s32Ret;
}

MI_S32 MI_SCL_TRANS_SysOutputTaskToCommonBufferInfo(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                    MI_SCL_IMPL_OutputRes_t *pstOutputPortRes)
{
    MI_S32 s32Ret                             = MI_SUCCESS;
    MI_U8 u8PortId                            = 0;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDebugInfo = &pstChnRes->stChnDbgInfo;
    MI_SCL_IMPL_DevRes_t *pstDevRes           = &g_stSclModRes.stDevRes[pstChnRes->devId];

    for (u8PortId = 0; u8PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; u8PortId++)
    {
        MI_SCL_IMPL_CommonBuffInfo_t *pstOutputBuffInfo = &pstOutputPortRes[u8PortId].stOutputBufferInfo;

        if (pstOutputTask->pastOutputPortBufInfo[u8PortId] == NULL)
        {
            continue;
        }

        pstOutputBuffInfo->bCrcCheck = pstOutputTask->pastOutputPortBufInfo[u8PortId]->bCrcCheck;
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId]->eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            MI_SYS_FrameData_t *pstOutputFrameData = &pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFrameData;

            pstOutputBuffInfo->eBufType                 = E_MI_SYS_BUFDATA_FRAME;

            pstOutputBuffInfo->ePixelFormat             = pstOutputFrameData->ePixelFormat;
            pstOutputBuffInfo->eCompressMode            = pstOutputFrameData->eCompressMode;
            pstOutputBuffInfo->ePhylayoutType           = pstOutputFrameData->ePhylayoutType;
            pstOutputBuffInfo->u32BufSize               = pstOutputFrameData->u32BufSize;
            pstOutputBuffInfo->u16RingBufRealTotalHeight = pstOutputFrameData->u16RingBufRealTotalHeight;
            pstOutputBuffInfo->stBufferRect.u16Height   = pstOutputFrameData->u16Height;
            pstOutputBuffInfo->stBufferRect.u16Width    = pstOutputFrameData->u16Width;
            CamOsMemcpy(&pstOutputBuffInfo->stContentCropRect, &pstOutputFrameData->stContentCropWindow, sizeof(MI_SYS_WindowRect_t));
            CamOsMemcpy(pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr, pstOutputFrameData->phyAddr, sizeof(pstOutputFrameData->phyAddr));
            CamOsMemcpy(pstOutputBuffInfo->stPlaneBuffInfo[0].u32Stride, pstOutputFrameData->u32Stride, sizeof(pstOutputFrameData->u32Stride));
            MI_SCL_DBG(946, pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_BUFFER,
                       "chn %d, port %d, buffertype %d, pixel %d, compress %d, width %d, height %d, contentcrop (%d,%d,%d,%d) \n", pstOutputTask->u16ChnId,
                       u8PortId, pstOutputBuffInfo->eBufType, pstOutputBuffInfo->ePixelFormat, pstOutputBuffInfo->eCompressMode,
                       pstOutputBuffInfo->stBufferRect.u16Width, pstOutputBuffInfo->stBufferRect.u16Height, pstOutputBuffInfo->stContentCropRect.u16X,
                       pstOutputBuffInfo->stContentCropRect.u16Y, pstOutputBuffInfo->stContentCropRect.u16Width,
                       pstOutputBuffInfo->stContentCropRect.u16Height);
            MI_SCL_DBG(954, pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_BUFFER, "port %d, buffer type %d addr %llx, %llx, %llx \n", u8PortId,
                       pstOutputTask->pastOutputPortBufInfo[u8PortId]->eBufType, pstOutputFrameData->phyAddr[0], pstOutputFrameData->phyAddr[1],
                       pstOutputFrameData->phyAddr[2]);
        }
        else if (pstOutputTask->pastOutputPortBufInfo[u8PortId]->eBufType == E_MI_SYS_BUFDATA_FBC)
        {
            MI_SYS_FbcData_t *pstOutputFbcData = &pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFbcData;

            pstOutputBuffInfo->eBufType               = E_MI_SYS_BUFDATA_FBC;

            pstOutputBuffInfo->ePixelFormat           = pstOutputFbcData->ePixelFormat;
            pstOutputBuffInfo->eCompressMode          = pstOutputFbcData->eCompressMode;
            pstOutputBuffInfo->ePhylayoutType         = pstOutputFbcData->ePhylayoutType;
            pstOutputBuffInfo->u32BufSize             = pstOutputFbcData->u32BufSize;
            pstOutputBuffInfo->u16RingHeapTotalLines  = pstOutputFbcData->u16RingHeapTotalLines;
            pstOutputBuffInfo->stBufferRect.u16Height = pstOutputFbcData->u16Height;
            pstOutputBuffInfo->stBufferRect.u16Width  = pstOutputFbcData->u16Width;
            CamOsMemcpy(pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr, pstOutputFbcData->phyAddr, sizeof(pstOutputFbcData->phyAddr));
            CamOsMemcpy(pstOutputBuffInfo->stPlaneBuffInfo[0].u32Stride, pstOutputFbcData->u32Stride, sizeof(pstOutputFbcData->u32Stride));
            pstOutputBuffInfo->u32BufSize = pstOutputFbcData->u32BufSize;
            CamOsMemcpy(pstOutputBuffInfo->phyFbcTableAddr, pstOutputFbcData->phyFbcTableAddr, sizeof(pstOutputFbcData->phyFbcTableAddr));
            CamOsMemcpy(pstOutputBuffInfo->u32FbcTableSize, pstOutputFbcData->u32FbcTableSize, sizeof(pstOutputFbcData->u32FbcTableSize));
            if (pstOutputFbcData->ePhylayoutType == RINGBUF_FRAME_DATA && pstOutputFbcData->eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC
                && pstDevRes->phyLastRingPoolBaseAddr != 0
                && pstDevRes->phyLastRingPoolBaseAddr != pstOutputFbcData->phyAddr[0])
            {
                DBG_WRN(986, "IFC multi ring lastbase addr %llx, curbaseaddr %llx, different not support \n",
                        pstDevRes->phyLastRingPoolBaseAddr, pstOutputFbcData->phyAddr[0]);
            }
            pstDevRes->phyLastRingPoolBaseAddr = pstOutputFbcData->phyAddr[0];
            MI_SCL_DBG(992, pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_BUFFER,
                       "chn %d, port %d, buffertype %d, pixel %d, compress %d, width %d, height %d, contentcrop (%d,%d,%d,%d) \n", pstOutputTask->u16ChnId,
                       u8PortId, pstOutputBuffInfo->eBufType, pstOutputBuffInfo->ePixelFormat, pstOutputBuffInfo->eCompressMode,
                       pstOutputBuffInfo->stBufferRect.u16Width, pstOutputBuffInfo->stBufferRect.u16Height, pstOutputBuffInfo->stContentCropRect.u16X,
                       pstOutputBuffInfo->stContentCropRect.u16Y, pstOutputBuffInfo->stContentCropRect.u16Width,
                       pstOutputBuffInfo->stContentCropRect.u16Height);
            MI_SCL_DBG(1000, pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_BUFFER, "port %d, buffer type %d addr %llx, %llx\n", u8PortId,
                       pstOutputTask->pastOutputPortBufInfo[u8PortId]->eBufType, pstOutputFbcData->phyAddr[0], pstOutputFbcData->phyAddr[1]);
        }
        else
        {
            DBG_ERR(1006, "port %d, buffer type %d no support \n", u8PortId, pstOutputTask->pastOutputPortBufInfo[u8PortId]->eBufType);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
            continue;
        }

        if (MI_SCL_CHECK_IsOutputRealTimeJpeg(pstOutputPortRes[u8PortId].stBindSetting.u16BindMode, &pstOutputPortRes[u8PortId].stBindModeInfo)
            || MI_SCL_CHECK_IsOutputRealtimeH26x(pstOutputPortRes[u8PortId].stBindSetting.u16BindMode, &pstOutputPortRes[u8PortId].stBindModeInfo))
        {
            MI_U32 u32AddrOffset = 0;

            if (pstDevRes->aphyRamAddr[u8PortId] == 0)
            {
                s32Ret = MI_SCL_IMPL_AllocRamBuf(u8PortId, pstChnRes);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(1026, "scl%d alloc rambuf fail\n", u8PortId);
                    continue;
                }
            }
            u32AddrOffset = pstDevRes->au32RamSize[u8PortId] * 2 / 3;

            pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[0] = pstDevRes->aphyRamAddr[u8PortId];
            pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[1] = pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[0] + u32AddrOffset;
            pstOutputBuffInfo->u32BufSize                    = pstDevRes->au32RamSize[u8PortId];

            pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFrameData.phyAddr[0] = pstDevRes->aphyRamAddr[u8PortId];
            pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFrameData.phyAddr[1] = pstDevRes->aphyRamAddr[u8PortId] + u32AddrOffset;
            pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFrameData.u32BufSize = pstOutputBuffInfo->u32BufSize;
            MI_SCL_DBG(1046, pstChnDebugInfo->u32Dbglev, MI_SCL_CHN_DBG_BUFFER, "port %d, phyRamAddr %llx, addroffset %d addr %llx, ramsize %d \n",
                       u8PortId, pstDevRes->aphyRamAddr[u8PortId], u32AddrOffset, pstOutputBuffInfo->stPlaneBuffInfo[0].phyAddr[0],
                       pstOutputBuffInfo->u32BufSize);
        }
    }

    return s32Ret;
}

MI_S32 MI_SCL_TRANS_MIFiltertypeToMhal(MI_SCL_FilterType_e eMiFilterType, MHalSclFilter_e *peMhalFilterType)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (eMiFilterType)
    {
        case E_MI_SCL_FILTER_TYPE_AUTO:
            *peMhalFilterType = E_MHAL_SCL_FILTER_AUTO;
            break;
        case E_MI_SCL_FILTER_TYPE_BILINEAR:
            *peMhalFilterType = E_MHAL_SCL_FILTER_BILINEAR;
            break;
        case E_MI_SCL_FILTER_TYPE_BICUBIC:
            *peMhalFilterType = E_MHAL_SCL_FILTER_BICUBIC;
            break;
        case E_MI_SCL_FILTER_TYPE_SELFDEFINED:
            *peMhalFilterType = E_MHAL_SCL_FILTER_SELFDEFINED;
            break;
        default:
            DBG_ERR(1077, "filter type %d no support \n", eMiFilterType);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
            break;
    }

    return s32Ret;
}

MI_S32 MI_SCL_TRANS_GetPlaneNum(MI_SYS_PixelFormat_e enFmt, MI_SYS_CompressMode_e enComp, MI_U16 *pu16PlaneNum)
{
    *pu16PlaneNum = enComp == E_MI_SYS_COMPRESS_MODE_IFC ? 4
                    : (enFmt == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || enFmt == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
                       || enFmt == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || enFmt == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
                        ? 1
                    : (enFmt == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422 || enFmt == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420
                       || enFmt == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21)
                        ? 2
                    : enFmt == E_MI_SYS_PIXEL_FRAME_YUV_TILE_420 ? 2
                    : (enFmt == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR || enFmt == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR) ? 3
                    : (enFmt == E_MI_SYS_PIXEL_FRAME_ARGB8888 || enFmt == E_MI_SYS_PIXEL_FRAME_ABGR8888
                       || enFmt == E_MI_SYS_PIXEL_FRAME_BGRA8888 || enFmt == E_MI_SYS_PIXEL_FRAME_RGB565)
                        ? 1
                    : enFmt == E_MI_SYS_PIXEL_FRAME_GRAY8 ? HAL_SCL_PLATFORM_GetYOnlyPixelFmtPlaneNum()
                                                          : 0;
    if (*pu16PlaneNum == 0)
    {
        DBG_ERR(1107, "[format:%d] get invalid [plannenum %d]\n", enFmt, *pu16PlaneNum);
    }

    return MI_SUCCESS;
}
