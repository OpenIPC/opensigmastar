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

#define MI_SCL_CROP_MIN_WIDTH  16
#define MI_SCL_CROP_MIN_HEIGHT 16

MI_BOOL MI_SCL_CHECK_IsOutputRealTimeJpeg(MI_U32 u32BindMode, mi_sys_BindChnPort_t *pstBindModeInfo)
{
    return (u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME && pstBindModeInfo->eModId == E_MI_MODULE_ID_VENC
            && pstBindModeInfo->u8DevId == MI_SCL_VENC_JPE_DEV_ID);
}

MI_BOOL MI_SCL_CHECK_IsOutputHWRingH26x(MI_U32 u32BindMode, mi_sys_BindChnPort_t *pstBindModeInfo)
{
    return (u32BindMode == E_MI_SYS_BIND_TYPE_HW_RING && pstBindModeInfo->u8DevId == 0);
}

MI_BOOL MI_SCL_CHECK_IsOutputRealtimeH26x(MI_U32 u32BindMode, mi_sys_BindChnPort_t *pstBindModeInfo)
{
    MI_BOOL bRet = FALSE;

    if (HAL_SCL_PLATFORM_SupportRealtimeH26x())
    {
        bRet = (u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME && pstBindModeInfo->eModId == E_MI_MODULE_ID_VENC
                && pstBindModeInfo->u8DevId == 0);
    }
    return bRet;
}

MI_BOOL MI_SCL_CHECK_IsYUV420(MI_SYS_PixelFormat_e ePixelFormat)
{
    MI_BOOL bIsYuv420 = FALSE;

    if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21
        || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_TILE_420 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR
        || ePixelFormat == E_MI_SYS_PIXEL_FRAME_FBC_420 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_GRAY8)
    {
        bIsYuv420 = TRUE;
    }

    return bIsYuv420;
}

MI_BOOL MI_SCL_CHECK_IsExternChn(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId)
{
    return (DevId == MI_SCL_EXTERN_CHN_DEV_ID && (ChnId == MI_SCL_USER_CHN_NUM || ChnId == MI_SCL_USER_CHN_NUM + 1));
}

MI_BOOL MI_SCL_CHECK_DoOsdStridePatch(MI_SCL_DirectOsdBuf_t *pstSrcOsdBuf)
{
    MI_U32 u32OsdHwLimitStride = 0;
    MI_U8 i;

    HAL_SCL_PLATFORM_GetOsdHwLimitStride(&u32OsdHwLimitStride);
    for (i = 0; i < pstSrcOsdBuf->u8OsdBufCnt; i++)
    {
        if (pstSrcOsdBuf->astOsdBuf[i].u32Stride > u32OsdHwLimitStride)
        {
            return TRUE;
        }
    }

    return FALSE;
}

MI_S32 MI_SCL_CHECK_GetPixelPlaneNum(MI_SYS_PixelFormat_e ePixelFormat, MI_U8 *pu8PlaneNum)
{
    if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_ARGB8888
        || ePixelFormat == E_MI_SYS_PIXEL_FRAME_ABGR8888 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_BGRA8888 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_RGB565
        || ePixelFormat == E_MI_SYS_PIXEL_FRAME_ARGB1555
        || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU
        || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY || ePixelFormat == E_MI_SYS_PIXEL_FRAME_GRAY8)
    {
        *pu8PlaneNum = 1;
    }
    else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420
             || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_TILE_420)
    {
        *pu8PlaneNum = 2;
    }
    else if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)
    {
        *pu8PlaneNum = 3;
    }
    else
    {
        DBG_ERR(153, "no support pixel %d \n", ePixelFormat);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    return MI_SUCCESS;
}

MI_BOOL MI_SCL_CHECK_AddrValid(MI_SYS_PixelFormat_e ePixelFormat, MI_PHY *phyBufferAddr, MI_U8 u8AddrPlaneNum, MI_BOOL bOutputAddr)
{
    MI_BOOL bAddrValid = TRUE;
    MI_U8 u8PixelPlaneNum = 0, i = 0;

    MI_SCL_CHECK_GetPixelPlaneNum(ePixelFormat, &u8PixelPlaneNum);
    if (u8PixelPlaneNum > u8AddrPlaneNum)
    {
        DBG_ERR(168, "%s pixel %d pixel plane %d > addr plane %d \n", bOutputAddr == TRUE ? "output" : "input", ePixelFormat, u8PixelPlaneNum,
                u8AddrPlaneNum);
        bAddrValid = FALSE;
        goto EXIT;
    }

    for (i = 0; i < u8PixelPlaneNum; i++)
    {
        MI_U64 u64AddrSurplus = 0;
        MI_PHY phyAddr        = phyBufferAddr[i];

        CamOsMathDivU64(phyAddr, MI_SCL_ADDR_ALIGN, &u64AddrSurplus);
        if (phyAddr == 0)
        {
            DBG_ERR(182, "%s plane %d addr 0x%llx,invalid\n", bOutputAddr == TRUE ? "output" : "input", i, phyAddr);
            bAddrValid = FALSE;
        }
        else if (phyAddr == MI_SCL_FAKE_ADDR)
        {
            continue;
        }
        else if (u64AddrSurplus)
        {
            if (bOutputAddr == TRUE)
            {
                if (i == 0)
                {
                    MI_U32 u32HwLimitByteAlign = 1;
                    MI_U64 u64ByteWriteSurplus = 1;

                    HAL_SCL_PLATFORM_GetOutputByteWriteAlign(ePixelFormat, &u32HwLimitByteAlign);
                    CamOsMathDivU64(u64AddrSurplus, u32HwLimitByteAlign, &u64ByteWriteSurplus);
                    if (u64ByteWriteSurplus)
                    {
                        DBG_INFO(206, "%s plane %d addr 0x%llx, bytewrite not align %d\n", bOutputAddr == TRUE ? "output" : "input", i, phyAddr,
                                 u32HwLimitByteAlign);
                        bAddrValid = FALSE;
                    }
                }
            }
            else
            {
                DBG_WRN(220, "%s plane %d addr 0x%llx, not align %d\n", bOutputAddr == TRUE ? "output" : "input", i, phyAddr, MI_SCL_ADDR_ALIGN);
                bAddrValid = FALSE;
            }
        }
    }

EXIT:
    return bAddrValid;
}

MI_S32 MI_SCL_CHECK_DevChnCreate(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId)
{
    if (!MI_SCL_MAIN_DEV_CREATED(DevId) || !MI_SCL_CHN_CREATED(DevId, ChnId))
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_CHECK_DevChnCreateOutPortSupport(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (!MI_SCL_DEV_CREATED(DevId))
    {
        DBG_ERR(248, "DevId %d, no create \n", DevId);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    if (!(MI_SCL_DEV_CREATED(DevId) && MI_SCL_CHN_CREATED(DevId, ChnId)))
    {
        DBG_ERR(254, "dev %d chnid %d, no create \n", DevId, ChnId);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    if (PortId >= MI_SCL_OUTPUT_PORT_MAX_NUM)
    {
        DBG_ERR(260, "dev %d chnid %d, port %d no support \n", DevId, ChnId, PortId);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 MI_SCL_CHECK_InputPhylayoutTypeVaild(MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_SYS_FrameData_PhySignalType ePhylayoutType)
{
    if (ePhylayoutType == NORMAL_FRAME_DATA)
    {
        if (HAL_SCL_PLATFORM_SupportInputBufferConfig(eSrcSelect) != TRUE)
        {
            DBG_ERR(281, "Src %d, not support PhylayoutType %d\n", eSrcSelect, ePhylayoutType);
            return MI_ERR_SCL_NOT_SUPPORT;
        }
    }
    else if (ePhylayoutType == RINGBUF_FRAME_DATA)
    {
        if (HAL_SCL_PLATFORM_SupportInputRingMode(eSrcSelect) != TRUE)
        {
            DBG_ERR(293, "Src %d, not support PhylayoutType %d\n", eSrcSelect, ePhylayoutType);
            return MI_ERR_SCL_NOT_SUPPORT;
        }
    }
    else if (ePhylayoutType == REALTIME_FRAME_DATA)
    {
        return MI_SUCCESS;
    }
    else if (ePhylayoutType == AUTOSYNC_FRAME_DATA)
    {
        if (HAL_SCL_PLATFORM_SupportInputLowlatency(eSrcSelect) != TRUE)
        {
            DBG_ERR(309, "Src %d, not support PhylayoutType %d\n", eSrcSelect, ePhylayoutType);
            return MI_ERR_SCL_NOT_SUPPORT;
        }
    }
    else
    {
        DBG_ERR(315, "scl input not support PhylayoutType %d \n", ePhylayoutType);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SCL_CHECK_CropSizeValid(MI_SYS_WindowRect_t *pstCropRect)
{
    if (pstCropRect->u16Width && pstCropRect->u16Height)
    {
        if (pstCropRect->u16Width < MI_SCL_CROP_MIN_WIDTH || pstCropRect->u16Height < MI_SCL_CROP_MIN_HEIGHT)
        {
            DBG_WRN(330, "Crop size(%u, %u) less than min size(%u, %u) \n", pstCropRect->u16Width, pstCropRect->u16Height, MI_SCL_CROP_MIN_WIDTH,
                    MI_SCL_CROP_MIN_HEIGHT);
            return MI_ERR_SCL_ILLEGAL_PARAM;
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_CHECK_CropValid(MI_SYS_WindowRect_t *pstCropRect, MI_SYS_WindowRect_t *pstSrcBuffRect)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstCropRect->u16Width == 0 || pstCropRect->u16Height == 0)
    {
        pstCropRect->u16X      = 0;
        pstCropRect->u16Y      = 0;
        pstCropRect->u16Width  = pstSrcBuffRect->u16Width;
        pstCropRect->u16Height = pstSrcBuffRect->u16Height;
    }
    if (pstCropRect->u16X + pstCropRect->u16Width > pstSrcBuffRect->u16Width)
    {
        DBG_WRN(388, "Crop x %d, width %d > src width %d \n", pstCropRect->u16X, pstCropRect->u16Width, pstSrcBuffRect->u16Width);
        pstCropRect->u16X     = 0;
        pstCropRect->u16Width = pstSrcBuffRect->u16Width;
        s32Ret                = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (pstCropRect->u16Y + pstCropRect->u16Height > pstSrcBuffRect->u16Height)
    {
        DBG_WRN(399, "Crop y %d, height %d > src height %d \n", pstCropRect->u16Y, pstCropRect->u16Height, pstSrcBuffRect->u16Height);
        pstCropRect->u16Y      = 0;
        pstCropRect->u16Height = pstSrcBuffRect->u16Height;
        s32Ret                 = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (_MI_SCL_CHECK_CropSizeValid(pstCropRect) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }

    return s32Ret;
}

MI_S32 MI_SCL_CHECK_MirrorFlipVaild(MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_SCL_OutPortParam_t *pstOutPortParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstOutPortParam->bMirror > TRUE || pstOutPortParam->bFlip > TRUE)
    {
        DBG_ERR(537, "mirror flip param invaild, mirror %d flip %d \n", pstOutPortParam->bMirror, pstOutPortParam->bFlip);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_ROT && (pstOutPortParam->bMirror == TRUE || pstOutPortParam->bFlip == TRUE))
    {
        DBG_ERR(546, "Src %d,only support rotation,Mirror %d,Flip %d\n", eSrcSelect, pstOutPortParam->bMirror, pstOutPortParam->bFlip);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    if (!HAL_SCL_PLATFORM_SupportMirrorPixel(pstOutPortParam->bMirror, pstOutPortParam->ePixelFormat))
    {
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    if (pstOutPortParam->bMirror == TRUE
        && (pstOutPortParam->eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT || pstOutPortParam->eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC))
    {
        DBG_ERR(560, "Src %d, mirror %d, compress %d not support\n", eSrcSelect, pstOutPortParam->bMirror, pstOutPortParam->eCompressMode);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    if (pstOutPortParam->bFlip == TRUE && pstOutPortParam->eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC)
    {
        DBG_ERR(567, "Src %d, Flip %d, compress %d no support\n", eSrcSelect, pstOutPortParam->bFlip, pstOutPortParam->eCompressMode);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 MI_SCL_CHECK_InputSizeValid(MI_SCL_IMPL_ChnRes_t *pstCurChnRes, MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_SYS_PixelFormat_e ePixelFormat,
                                   MI_SYS_WindowRect_t *pstInputRect)
{
    MI_S32 s32Ret           = MI_SUCCESS;
    MI_U16 u16InputMaxWidth = pstInputRect->u16Width;

    if (pstInputRect->u16Width < MI_SCL_CROP_MIN_WIDTH || pstInputRect->u16Height < MI_SCL_CROP_MIN_HEIGHT)
    {
        DBG_ERR(585, "Src %d,pixel %d,input size (%u,%u) must be larger than (%u,%u) \n", eSrcSelect, ePixelFormat, pstInputRect->u16Width,
                pstInputRect->u16Height, MI_SCL_CROP_MIN_WIDTH, MI_SCL_CROP_MIN_HEIGHT);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (!MI_SCL_CHECK_IsYUV420(ePixelFormat) || HAL_SCL_PLATFORM_SupportBlockBase() == TRUE)
    {
        return s32Ret;
    }
    HAL_SCL_PLATFORM_GetInputMaxWidth(eSrcSelect, &u16InputMaxWidth);
    if (pstInputRect->u16Width > u16InputMaxWidth)
    {
        DBG_ERR(618, "Src %d,pixel %d,inputwidth %d must be smaller than %d \n", eSrcSelect, ePixelFormat, pstInputRect->u16Width, u16InputMaxWidth);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }

    return s32Ret;
}

MI_S32 MI_SCL_CHECK_OutputSizeValid(MI_SCL_IMPL_ChnRes_t *pstCurChnRes, MI_SCL_HWSclId_e eHWSclId, MI_SCL_OutPortParam_t *pstOutPortParam)
{
    MI_S32 s32Ret             = MI_SUCCESS;
    MI_U16 u16OutputMaxWidth  = 0;
    MI_U16 u16OutputMinWidth  = 0;
    MI_U16 u16OutputMinHeight = 0;

    HAL_SCL_PLATFORM_GetOutputMinSize(eHWSclId, &u16OutputMinWidth, &u16OutputMinHeight);
    if (pstOutPortParam->stSCLOutputSize.u16Width < u16OutputMinWidth || pstOutPortParam->stSCLOutputSize.u16Height < u16OutputMinHeight)
    {
        DBG_ERR(642, "dest w/h(%d,%d) must larger than (%u,%u)\n", pstOutPortParam->stSCLOutputSize.u16Width, pstOutPortParam->stSCLOutputSize.u16Height,
                u16OutputMinWidth, u16OutputMinHeight);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (!MI_SCL_CHECK_IsYUV420(pstOutPortParam->ePixelFormat) || HAL_SCL_PLATFORM_SupportBlockBase() == TRUE)
    {
        goto EXIT;
    }
    HAL_SCL_PLATFORM_GetOutputMaxWidth(eHWSclId, pstOutPortParam->eCompressMode, &u16OutputMaxWidth);
    if (pstOutPortParam->stSCLOutputSize.u16Width > u16OutputMaxWidth)
    {
        DBG_ERR(676, "HWscl %d,pixel %d,inputwidth %d must be smaller than %d \n", eHWSclId, pstOutPortParam->ePixelFormat,
                pstOutPortParam->stSCLOutputSize.u16Width, u16OutputMaxWidth);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }

EXIT:
    return s32Ret;
}

static MI_S32 _MI_SCL_CHECK_DevSourceConfig(MI_SCL_DEV DevId, MI_U32 u32NeedUseHWOutPortMask)
{
    MI_S32 s32Ret                      = MI_SUCCESS;
    MI_U32 u32HWSrcMask                = 0;
    MI_U32 u32OtherDevUseHWOutPortMask = 0;
    MI_SCL_IMPL_DevRes_t *pstDevRes    = &g_stSclModRes.stDevRes[DevId];
    MI_SCL_IMPL_ModuleRes_t *pstModRes = &g_stSclModRes;

    u32OtherDevUseHWOutPortMask = pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask ^ pstModRes->u32HaveUsedHWScl;
    HAL_SCL_PLATFORM_GetDevSrcSelectMask(DevId, &u32HWSrcMask);
    if (!(u32HWSrcMask & MI_SCL_SUPPORT_SRC_MASK))
    {
        DBG_ERR(703, "DevId %d,HWSrc 0x%x err, Support Src 0x%x\n", DevId, u32HWSrcMask, MI_SCL_SUPPORT_SRC_MASK);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        goto EXIT;
    }
    if (HAL_SCL_PLATFORM_DevSupportPort(DevId, u32NeedUseHWOutPortMask))
    {
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        goto EXIT;
    }
    if (u32NeedUseHWOutPortMask & u32OtherDevUseHWOutPortMask)
    {
        DBG_ERR(716, "scl module have use sclmask 0x%x, dev%d user set use sclmask 0x%x, scl other src have been used sclmask 0x%x\n",
                pstModRes->u32HaveUsedHWScl, DevId, u32NeedUseHWOutPortMask, u32OtherDevUseHWOutPortMask);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (pstDevRes->bCreate == TRUE)
    {
        if (pstDevRes->mainDevId != DevId)
        {
            DBG_ERR(729, "Dev %d, have create use sclmask 0x%x, current cfg 0x%x, is diffrent err. main dev id %u \n", DevId,
                    pstDevRes->stSclDevAttr.u32NeedUseHWOutPortMask, u32NeedUseHWOutPortMask, pstDevRes->mainDevId);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
            goto EXIT;
        }
        CamOsPrintf("MI_SCL Dev%d have Create\n", DevId);
        s32Ret = MI_ERR_SCL_EXIST;
    }

EXIT:
    return s32Ret;
}

MI_S32 MI_SCL_CHECK_DevAttr(MI_SCL_DEV DevId, MI_SCL_DevAttr_t *pstSclDevAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (DevId >= MI_SCL_DEV_MAX_NUM)
    {
        DBG_ERR(757, "DevId %d, no support \n", DevId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    s32Ret = _MI_SCL_CHECK_DevSourceConfig(DevId, pstSclDevAttr->u32NeedUseHWOutPortMask);
    if (s32Ret == MI_SUCCESS || s32Ret == MI_ERR_SCL_EXIST)
    {
        return s32Ret;
    }

    return MI_ERR_SCL_ILLEGAL_PARAM;
}

MI_S32 MI_SCL_CHECK_DestroyDev(MI_SCL_DEV DevId)
{
    MI_SCL_IMPL_DevRes_t *pstDevRes = NULL;

    if (!MI_SCL_MAIN_DEV_CREATED(DevId))
    {
        DBG_ERR(780, "Dev%d, check dev create fail \n", DevId);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }
    pstDevRes = &g_stSclModRes.stDevRes[DevId];
    if (pstDevRes->u32CreateRefCnt != 1)
    {
        CamOsPrintf("MI_SCL Dev%d refcnt %d not destroy\n", DevId, pstDevRes->u32CreateRefCnt);
        return MI_ERR_SCL_EXIST;
    }
    if (pstDevRes->u32CreateChnNum)
    {
        DBG_ERR(797, "Dev%d, have channel count %d not destroy, can not destroy dev \n", DevId, pstDevRes->u32CreateChnNum);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_CHECK_ChnAttr(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_ChannelAttr_t *pstChnAttr)
{
    if (!MI_SCL_MAIN_DEV_CREATED(DevId))
    {
        DBG_ERR(815, "DevId %d, no create \n", DevId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (ChnId >= MI_SCL_CHN_MAX_NUM)
    {
        DBG_ERR(822, "dev %d chnid %d, no support \n", DevId, ChnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId] != NULL && g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId]->bCreate == TRUE)
    {
        DBG_ERR(829, "dev %d chnid %d, have create \n", DevId, ChnId);
        return MI_ERR_SCL_NOT_SUPPORT;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_CHECK_ChnParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_ChnParam_t *pstChnParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (MI_SCL_CHECK_DevChnCreate(DevId, ChnId) != MI_SUCCESS)
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    if (pstChnParam->eRot != E_MI_SYS_ROTATE_NONE)
    {
        if (pstChnParam->eRot >= E_MI_SYS_ROTATE_NUM)
        {
            DBG_ERR(854, "%d out of range [%d,%d]\n", pstChnParam->eRot, E_MI_SYS_ROTATE_NONE, E_MI_SYS_ROTATE_NUM);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        }
        if (!HAL_SCL_PLATFORM_DevSupportRot(g_stSclModRes.stDevRes[DevId].u32SclSrcMask))
        {
            DBG_ERR(858, "Dev %d, chn%d ,SclSrcMask 0x%x, not support rot \n", DevId, ChnId, g_stSclModRes.stDevRes[DevId].u32SclSrcMask);
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        }
    }

    return s32Ret;
}

MI_S32 MI_SCL_CHECK_OutputCEValid(MI_SCL_IMPL_OutputRes_t *pstPortRes, MI_SYS_CompressMode_e eCompressMode)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (!HAL_SCL_PLATFORM_SupportOutputCE(eCompressMode))
    {
        DBG_ERR(878, "port %d no support CompressMode %d\n", pstPortRes->OutputPortId, eCompressMode);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    if (eCompressMode == E_MI_SYS_COMPRESS_MODE_IFC && g_stSclModRes.u32IFCSclId != MI_SCL_INVALID_SCL_ID
        && g_stSclModRes.u32IFCSclId != pstPortRes->u8SclId)
    {
        DBG_ERR(886, "port %d sclid %d, use IFC, but IFC have used by scl %d, IFC only support one scl\n", pstPortRes->OutputPortId, pstPortRes->u8SclId,
                g_stSclModRes.u32IFCSclId);
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }

    return s32Ret;
}

static MI_S32 _MI_SCL_CHECK_FilterTableAttrValid(MI_SCL_PORT portId, MI_SCL_FilterTableAttr_t *pstFilterTableAttr)
{
    MI_S32 s32Ret                                = MI_SUCCESS;
    MI_U16 u16HspIdx                             = 0;
    MI_U16 u16VspIdx                             = 0;
    MI_SCL_IMPL_HWSclDbgAttr_t *pstHWSclDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stHWSclDbgAttr[portId];

    if (pstFilterTableAttr->u8TableId >= MI_SCL_FILTER_TABLE_NUM)
    {
        DBG_ERR(347, "port %d, tableId %d exceed the maximum value %d \n", portId, pstFilterTableAttr->u8TableId, MI_SCL_FILTER_TABLE_NUM - 1);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    u16VspIdx = pstFilterTableAttr->u8TableId + portId;
    u16HspIdx = u16VspIdx + MI_SCL_FILTER_TABLE_MAX_NUM / 2;
    if (u16VspIdx >= MI_SCL_FILTER_TABLE_MAX_NUM / 2)
    {
        DBG_ERR(357, "port %d tableId %d, Filtertbl idx (%d,%d) exceed the maximum value %d \n", portId, pstFilterTableAttr->u8TableId, u16HspIdx,
                u16VspIdx, MI_SCL_FILTER_TABLE_MAX_NUM - 1);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        goto EXIT;
    }
    if (pstFilterTableAttr->bEnable == TRUE
        && (!pstHWSclDbgAttr->abTableEn[pstFilterTableAttr->u8TableId] || !g_stSclModRes.apvFilterTbl[u16HspIdx]
            || !g_stSclModRes.apvFilterTbl[u16VspIdx]))
    {
        DBG_ERR(367, "port %d, tableId %d is disable or no exist\n", portId, pstFilterTableAttr->u8TableId);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }

EXIT:
    return s32Ret;
}

MI_S32 MI_SCL_CHECK_OutputParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT portId, MI_SCL_OutPortParam_t *pstOutPortParam)
{
    MI_S32 s32Ret                       = MI_SUCCESS;
    MI_SCL_IMPL_ChnRes_t *pstChnRes     = NULL;
    MI_SCL_IMPL_OutputRes_t *pstPortRes = NULL;

    if (MI_SCL_CHECK_DevChnCreateOutPortSupport(DevId, ChnId, portId) != MI_SUCCESS)
    {
        return MI_ERR_SCL_NOT_SUPPORT;
    }
    pstChnRes  = g_stSclModRes.stDevRes[DevId].pstChnRes[ChnId];
    pstPortRes = &pstChnRes->stOutputPortRes[portId];
    if (pstPortRes->u8SclId >= MI_SCL_HWSCL_MAX_NUM)
    {
        DBG_ERR(913, "dev %d chnid %d, port %d bind sclid %d max err \n", DevId, ChnId, portId, pstPortRes->u8SclId);
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (HAL_SCL_PLATFORM_SupportOutputPixel(pstPortRes->eHWSclId, pstOutPortParam->eCompressMode, pstOutPortParam->ePixelFormat) != TRUE)
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (MI_SCL_CHECK_MirrorFlipVaild(pstChnRes->eSrcSelect, pstOutPortParam) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (MI_SCL_CHECK_OutputCEValid(pstPortRes, pstOutPortParam->eCompressMode) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    if (MI_SCL_CHECK_OutputSizeValid(pstChnRes, pstPortRes->eHWSclId, pstOutPortParam) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (_MI_SCL_CHECK_CropSizeValid(&pstOutPortParam->stSCLOutCropRect) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (_MI_SCL_CHECK_FilterTableAttrValid(portId, &pstOutPortParam->stFilterTableAttr) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }

    return s32Ret;
}

static MI_BOOL _MI_SCL_CHECK_AlignValid(MI_U16 u16Param, MI_U16 u16ParamAlign)
{
    MI_BOOL bValid = TRUE;

    if (u16Param == 0 || u16ParamAlign == 0)
    {
        DBG_WRN(960, "invalid parameter, param %d , alignment %d\n", u16Param, u16ParamAlign);
        bValid = FALSE;
    }
    else if (u16Param % u16ParamAlign)
    {
        DBG_WRN(971, " u16Param %d does not satisfy alignment %d\n", u16Param, u16ParamAlign);
        bValid = FALSE;
    }

    return bValid;
}

MI_BOOL MI_SCL_CHECK_AddrRangeValid(MI_SYS_PixelFormat_e ePixelFormat, MI_PHY *phyBufferAddr, MI_U8 u8AddrPlaneNum, MI_U32 u32Stride, MI_U32 u32Height)
{
    MI_BOOL bAddrValid = TRUE;
    MI_U8 u8PixelPlaneNum = 0, i = 0;
    MI_U32 u32BufferSize = u32Stride * u32Height;

    MI_SCL_CHECK_GetPixelPlaneNum(ePixelFormat, &u8PixelPlaneNum);
    if (u8PixelPlaneNum > u8AddrPlaneNum)
    {
        DBG_ERR(990, "pixel %d pixel plane %d > addr plane %d \n", ePixelFormat, u8PixelPlaneNum, u8AddrPlaneNum);
        bAddrValid = FALSE;
        goto EXIT;
    }

    for (i = 0; i < u8PixelPlaneNum; i++)
    {
        MI_PHY phyAddr = phyBufferAddr[i];

        if (i == 1 && (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21))
        {
            u32BufferSize = u32Stride * u32Height / 2;
        }
        else
        {
            u32BufferSize = u32Stride * u32Height;
        }
        if (!g_miSysInternalApis.mi_sys_PhyAddrIsInMmaHeapRange(phyAddr, u32BufferSize))
        {
            DBG_ERR(1008, "addr 0x%llx,  size %d not in mma range \n", phyAddr, u32BufferSize);
            bAddrValid = FALSE;
            goto EXIT;
        }
    }

EXIT:
    return bAddrValid;
}

MI_S32 MI_SCL_CHECK_StretchParam(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_DirectBuf_t *pstSrcBuf, MI_SCL_DirectBuf_t *pstDstBuf,
                                 MI_SYS_WindowRect_t *pstSrcCrop, MI_SYS_BindType_e eInBindType, MI_SYS_CompressMode_e eInCompreass,
                                 MI_SYS_CompressMode_e eOutCompreass)
{
    MI_S32 s32Ret    = MI_SUCCESS;
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[pstChnRes->devId];
    MI_SYS_WindowSize_t stSrcPixelAlign;
    MI_SYS_WindowSize_t stDstPixelAlign;
    MI_SYS_WindowSize_t stSrcBufferAlign;
    MI_SYS_WindowSize_t stDstBufferAlign;
    MI_SYS_WindowRect_t stSrcBufferRect;
    MI_SCL_OutPortParam_t stOutPortParam;

    CamOsMemset(&stOutPortParam, 0, sizeof(MI_SCL_OutPortParam_t));
    CamOsMemset(&stSrcBufferRect, 0, sizeof(MI_SYS_WindowRect_t));
    CamOsMemset(&stSrcPixelAlign, 0, sizeof(MI_SYS_WindowSize_t));
    CamOsMemset(&stDstPixelAlign, 0, sizeof(MI_SYS_WindowSize_t));
    CamOsMemset(&stSrcBufferAlign, 0, sizeof(MI_SYS_WindowSize_t));
    CamOsMemset(&stDstBufferAlign, 0, sizeof(MI_SYS_WindowSize_t));

    if (!MI_SCL_DEV_CREATED(pstChnRes->devId))
    {
        DBG_ERR(1042, "need use Device%d, need first create \n", pstChnRes->devId);
        s32Ret = MI_ERR_SCL_INVALID_DEVID;
        goto EXIT;
    }
    if (pstSrcBuf->u32BuffSize == 0 || pstDstBuf->u32BuffSize == 0 || pstSrcBuf->u32Stride[0] == 0 || pstDstBuf->u32Stride[0] == 0)
    {
        DBG_ERR(1049, "srcBuf addr 0x%llx size %d stride %d, destBuff addr 0x%llx size %d stride %d invalid \n", pstSrcBuf->phyAddr[0],
                pstSrcBuf->u32BuffSize, pstSrcBuf->u32Stride[0], pstDstBuf->phyAddr[0], pstDstBuf->u32BuffSize, pstDstBuf->u32Stride[0]);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (HAL_SCL_PLATFORM_SupportInputPixel(pstChnRes->devId, E_MI_SYS_ROTATE_NONE, eInCompreass, pstSrcBuf->ePixelFormat) != TRUE)
    {
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    if (HAL_SCL_PLATFORM_SupportOutputPixel(pstChnRes->stOutputPortRes[0].eHWSclId, eOutCompreass, pstDstBuf->ePixelFormat) != TRUE)
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (!MI_SCL_CHECK_AddrValid(pstSrcBuf->ePixelFormat, pstSrcBuf->phyAddr, 2, FALSE))
    {
        DBG_ERR(1071, "dev%d, chn %d, input addr 0x%llx,0x%llx, invalid\n", pstDevRes->devId, pstChnRes->chnId, pstSrcBuf->phyAddr[0],
                pstSrcBuf->phyAddr[1]);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (!MI_SCL_CHECK_AddrValid(pstDstBuf->ePixelFormat, pstDstBuf->phyAddr, 2, TRUE))
    {
        DBG_ERR(1078, "dev%d, chn %d, output addr 0x%llx,0x%llx, invalid\n", pstDevRes->devId, pstChnRes->chnId, pstDstBuf->phyAddr[0],
                pstDstBuf->phyAddr[1]);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (!MI_SCL_CHECK_AddrRangeValid(pstSrcBuf->ePixelFormat, pstSrcBuf->phyAddr, 2, pstSrcBuf->u32Stride[0], pstSrcBuf->u32Height))
    {
        DBG_ERR(1086, "dev%d, chn %d, output addr 0x%llx,0x%llx, invalid\n", pstDevRes->devId, pstChnRes->chnId, pstSrcBuf->phyAddr[0],
                pstSrcBuf->phyAddr[1]);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (!MI_SCL_CHECK_AddrRangeValid(pstDstBuf->ePixelFormat, pstDstBuf->phyAddr, 2, pstDstBuf->u32Stride[0], pstDstBuf->u32Height))
    {
        DBG_ERR(1094, "dev%d, chn %d, output addr 0x%llx,0x%llx, invalid\n", pstDevRes->devId, pstChnRes->chnId, pstDstBuf->phyAddr[0],
                pstDstBuf->phyAddr[1]);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    stOutPortParam.stSCLOutputSize.u16Width  = pstDstBuf->u32Width;
    stOutPortParam.stSCLOutputSize.u16Height = pstDstBuf->u32Height;
    stOutPortParam.ePixelFormat              = pstDstBuf->ePixelFormat;
    if (MI_SCL_CHECK_OutputSizeValid(pstChnRes, E_MI_SCL_HWSCL1, &stOutPortParam) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (HAL_SCL_PLATFORM_GetInWidthPixelAlign(eInBindType, pstSrcBuf->ePixelFormat, eInCompreass, pstChnRes->eSrcSelect, &stSrcPixelAlign) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    if (HAL_SCL_PLATFORM_GetBufferWinAlign(eInBindType, pstSrcBuf->ePixelFormat, eInCompreass, &stSrcBufferAlign) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    stDstPixelAlign.u16Width  = 1;
    stDstPixelAlign.u16Height = 1;
    if (HAL_SCL_PLATFORM_GetBufferWinAlign(E_MI_SYS_BIND_TYPE_FRAME_BASE, pstDstBuf->ePixelFormat, eOutCompreass, &stDstBufferAlign) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
    }
    if (!_MI_SCL_CHECK_AlignValid(pstSrcBuf->u32Stride[0], stSrcBufferAlign.u16Width)
        || !_MI_SCL_CHECK_AlignValid(pstDstBuf->u32Width, stDstPixelAlign.u16Width)
        || !_MI_SCL_CHECK_AlignValid(pstDstBuf->u32Height, stDstPixelAlign.u16Height)
        || !_MI_SCL_CHECK_AlignValid(pstDstBuf->u32Stride[0], stDstBufferAlign.u16Width))
    {
        DBG_ERR(1147, "SrcBuf stride %d, DstBuf stride %d, need align %d,%d, src WH %dX%d,need align %d,%d, dest WH %dX%d, need align %d,%d\n",
                pstSrcBuf->u32Stride[0], pstDstBuf->u32Stride[0], stSrcBufferAlign.u16Width, stDstBufferAlign.u16Width, pstSrcBuf->u32Width,
                pstSrcBuf->u32Height, stSrcPixelAlign.u16Width, stSrcPixelAlign.u16Height, pstDstBuf->u32Width, pstDstBuf->u32Height,
                stDstPixelAlign.u16Width, stDstPixelAlign.u16Height);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    stSrcBufferRect.u16Width  = pstSrcBuf->u32Width;
    stSrcBufferRect.u16Height = pstSrcBuf->u32Height;
    if (MI_SCL_CHECK_CropValid(pstSrcCrop, &stSrcBufferRect) != MI_SUCCESS)
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (!HAL_SCL_PLATFORM_DevSupportInputCE(pstDevRes->u32SclSrcMask, eInCompreass))
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (!HAL_SCL_PLATFORM_SupportOutputCE(eOutCompreass))
    {
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }

EXIT:
    return s32Ret;
}

MI_S32 MI_SCL_CHECK_InputBufferInfo(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_CommonBuffInfo_t *const pstInputBuffInfo)
{
    MI_BOOL bValid                  = TRUE;
    MI_SCL_IMPL_DevRes_t *pstDevRes = &g_stSclModRes.stDevRes[pstChnRes->devId];

    if (!MI_SCL_CHECK_AddrValid(pstInputBuffInfo->ePixelFormat, pstInputBuffInfo->stPlaneBuffInfo[0].phyAddr, 3, FALSE))
    {
        DBG_WRN(1192, "dev%d, chn %d ,input addr 0x%llx ,invalid\n", pstDevRes->devId, pstChnRes->chnId, pstInputBuffInfo->stPlaneBuffInfo[0].phyAddr[0]);
        bValid = FALSE;
    }
    if (!HAL_SCL_PLATFORM_SupportInputPixel(pstChnRes->devId, pstChnRes->stSclChnParam.eRot, pstInputBuffInfo->eCompressMode, pstInputBuffInfo->ePixelFormat))
    {
        DBG_ERR(1202, "dev%d, chn %d ,rot %d compress %d,not support pixel format %d\n", pstDevRes->devId, pstChnRes->chnId, pstChnRes->stSclChnParam.eRot,
                pstInputBuffInfo->eCompressMode, pstInputBuffInfo->ePixelFormat);
        bValid = FALSE;
    }
    if (!HAL_SCL_PLATFORM_SupportInputCE(pstChnRes->eSrcSelect, pstInputBuffInfo->eCompressMode))
    {
        DBG_ERR(1211, "dev%d, chn %d ,SclSrc %d, not support Compress %d  \n", pstDevRes->devId, pstChnRes->chnId, pstChnRes->eSrcSelect,
                pstInputBuffInfo->eCompressMode);
        bValid = FALSE;
    }
    if (pstInputBuffInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        MI_U32 u32Stride = 0;

        MI_SCL_TRANS_GetInputBufferValidStride(pstInputBuffInfo, &u32Stride);
        if (!_MI_SCL_CHECK_AlignValid(u32Stride, pstInputBuffInfo->stBufferHValign.u16Width))
        {
            MI_SYS_FrameBufExtraConfig_t pstBufExtraConf;

            CamOsMemset(&pstBufExtraConf, 0, sizeof(MI_SYS_FrameBufExtraConfig_t));
            pstBufExtraConf.u16BufHAlignment     = pstInputBuffInfo->stBufferHValign.u16Width;
            pstBufExtraConf.u16BufVAlignment     = pstInputBuffInfo->stBufferHValign.u16Height;
            pstBufExtraConf.u16BufChromaAlignment = 1;
            g_miSysInternalApis.mi_sys_SetInputPortBufExtConf(pstDevRes->hMiDev, pstChnRes->chnId, 0, 0, &pstBufExtraConf);
            DBG_WRN(1233, "dev%d, chn %d ,compress %d input pixel %d, not align %d, set align \n", pstDevRes->devId, pstChnRes->chnId,
                    pstInputBuffInfo->eCompressMode, pstInputBuffInfo->ePixelFormat, pstInputBuffInfo->stBufferHValign.u16Width);
            bValid = FALSE;
        }
    }
    if (!_MI_SCL_CHECK_AlignValid(pstInputBuffInfo->stBufferRect.u16Width, pstInputBuffInfo->stPixelWHAlign.u16Width)
        || !_MI_SCL_CHECK_AlignValid(pstInputBuffInfo->stBufferRect.u16Height, pstInputBuffInfo->stPixelWHAlign.u16Height))
    {
        DBG_WRN(1248, "dev%d, chn %d ,BuffWin %dx%d, not alignment %dx%d\n", pstDevRes->devId, pstChnRes->chnId, pstInputBuffInfo->stBufferRect.u16Width,
                pstInputBuffInfo->stBufferRect.u16Height, pstInputBuffInfo->stPixelWHAlign.u16Width, pstInputBuffInfo->stPixelWHAlign.u16Height);
        bValid = FALSE;
    }
    if (MI_SCL_CHECK_InputPhylayoutTypeVaild(pstChnRes->eSrcSelect, pstInputBuffInfo->ePhylayoutType) != MI_SUCCESS)
    {
        DBG_ERR(1257, "dev%d, chn %d ,SclSrc %d, not support PhylayoutType %d  \n", pstDevRes->devId, pstChnRes->chnId, pstChnRes->eSrcSelect,
                pstInputBuffInfo->ePhylayoutType);
        bValid = FALSE;
    }

    return bValid;
}

static MI_S32 _MI_SCL_CHECK_MultiRingOutPutParam(MI_SCL_OutPortParam_t *pstOutPortParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (!HAL_SCL_PLATFORM_SupportMultiRingMirror(pstOutPortParam->bMirror))
    {
        DBG_ERR(1272, "MultiRing not support mirror[%d]\n", pstOutPortParam->bMirror);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (!HAL_SCL_PLATFORM_SupportMultiRingFlip(pstOutPortParam->bFlip))
    {
        DBG_ERR(1278, "MultiRing not support Flip[%d]\n", pstOutPortParam->bFlip);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (!HAL_SCL_PLATFORM_SupportMultiRingPixel(pstOutPortParam->ePixelFormat))
    {
        DBG_ERR(1284, "MultiRing not support Pixel[%d]\n", pstOutPortParam->ePixelFormat);
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }

    return s32Ret;
}

MI_S32 MI_SCL_CHECK_OutputBufferInfo(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 i;

    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        MI_U32 u32BindMode                       = 0;
        MI_SCL_IMPL_OutputRes_t *pstOutputPortRes = &pstChnRes->stOutputPortRes[i];
        MI_SCL_IMPL_CommonBuffInfo_t *pstBuffInfo = &pstOutputPortRes->stOutputBufferInfo;

        if (pstOutputTask->pastOutputPortBufInfo[i] == NULL)
        {
            continue;
        }
        if (!MI_SCL_CHECK_AddrValid(pstBuffInfo->ePixelFormat, pstBuffInfo->stPlaneBuffInfo[0].phyAddr, 3, TRUE))
        {
            DBG_WRN(1313, "dev%d, chn %d ,output addr 0x%llx ,invalid,drop\n", pstDevRes->devId, pstChnRes->chnId, pstBuffInfo->stPlaneBuffInfo[0].phyAddr[0]);
            pstOutputTask->bRewindOutputPortBuf[i] = TRUE;
        }
        if (pstBuffInfo->stBufferRect.u16Width != pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Width
            || (pstBuffInfo->stBufferRect.u16Height != pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Height
                && pstBuffInfo->u16RingBufRealTotalHeight != pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Height))
        {
            DBG_WRN(1326, "Dev %d, chn %d, port %d, buffersize %dx%d, configsize %dx%d, invalid,drop \n", pstDevRes->devId, pstChnRes->chnId, i,
                    pstBuffInfo->stBufferRect.u16Width, pstBuffInfo->stBufferRect.u16Height, pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Width,
                    pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Height);
            pstOutputTask->bRewindOutputPortBuf[i] = TRUE;
        }
        MI_SCL_TRANS_LayOutToBindMode(pstBuffInfo->ePhylayoutType, &u32BindMode);
        if (pstOutputPortRes->stBindSetting.u16BindMode != u32BindMode)
        {
            DBG_WRN(1339, "Dev %d, chn %d, port %d, PhylayoutType %d, bindmode %d, fail \n", pstDevRes->devId, pstChnRes->chnId, i,
                    pstBuffInfo->ePhylayoutType, pstOutputPortRes->stBindSetting.u16BindMode);
            pstOutputTask->bRewindOutputPortBuf[i] = TRUE;
        }
        if ((MI_SCL_CHECK_IsOutputHWRingH26x(u32BindMode, &pstOutputPortRes->stBindModeInfo)
             || MI_SCL_CHECK_IsOutputRealtimeH26x(u32BindMode, &pstOutputPortRes->stBindModeInfo))
            && _MI_SCL_CHECK_MultiRingOutPutParam(&pstOutputPortRes->stOutPutParam) != MI_SUCCESS)
        {
            DBG_WRN(1350, "Dev %d, chn %d, port %d, bindmode %d not support OutPutParam\n", pstDevRes->devId, pstChnRes->chnId, i,
                    pstOutputPortRes->stBindSetting.u16BindMode);
            pstOutputTask->bRewindOutputPortBuf[i] = TRUE;
            s32Ret                                 = MI_ERR_SCL_ILLEGAL_PARAM;
        }
        if (MI_SCL_CHECK_IsOutputRealTimeJpeg(u32BindMode, &pstOutputPortRes->stBindModeInfo) && pstOutputPortRes->stOutPutParam.bFlip == TRUE)
        {
            DBG_ERR(1360, "Dev %d, chn %d, port %d, bindmode %d not support flip \n", pstDevRes->devId, pstChnRes->chnId, i, u32BindMode);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        }
        if (pstBuffInfo->ePixelFormat == E_MI_SYS_PIXEL_FRAME_GRAY8 && pstOutputPortRes->stBindSetting.u16BindMode != E_MI_SYS_BIND_TYPE_FRAME_BASE)
        {
            DBG_WRN(1368, "Dev %d, chn %d, port %d, bindmode %d not support Yonly\n", pstDevRes->devId, pstChnRes->chnId, i,
                    pstOutputPortRes->stBindSetting.u16BindMode);
            pstOutputTask->bRewindOutputPortBuf[i] = TRUE;
            s32Ret                                 = MI_ERR_SCL_ILLEGAL_PARAM;
        }
    }

    return s32Ret;
}

MI_S32 MI_SCL_CHECK_OutputTaskAllRewind(mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U32 u32BufCnt    = 0;
    MI_U32 u32RewindCnt = 0;
    MI_U32 i;

    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[i])
        {
            u32BufCnt++;
        }
        if (pstOutputTask->bRewindOutputPortBuf[i] == TRUE)
        {
            u32RewindCnt++;
        }
    }
    if (u32BufCnt && u32BufCnt == u32RewindCnt)
    {
        return MI_ERR_SCL_ILLEGAL_PARAM;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_CHECK_OutputSizeAlign(MI_SCL_IMPL_OutputRes_t *pstSclPortRes, MI_U16 u16WidthAlign, MI_U16 u16HeightAlign)
{
    if (pstSclPortRes->stOutPutParam.stSCLOutputSize.u16Width % u16WidthAlign || pstSclPortRes->stOutputSizeAlign.u16Width != u16WidthAlign)
    {
        pstSclPortRes->stOutPutParam.stSCLOutputSize.u16Width = ALIGN_UP_DIV(pstSclPortRes->stOutPutParam.stSCLOutputSize.u16Width, u16WidthAlign);
        pstSclPortRes->stOutputSizeAlign.u16Width             = u16WidthAlign;
    }
    if (pstSclPortRes->stOutPutParam.stSCLOutputSize.u16Height % u16HeightAlign || pstSclPortRes->stOutputSizeAlign.u16Height != u16HeightAlign)
    {
        pstSclPortRes->stOutPutParam.stSCLOutputSize.u16Height = ALIGN_UP_DIV(pstSclPortRes->stOutPutParam.stSCLOutputSize.u16Height, u16HeightAlign);
        pstSclPortRes->stOutputSizeAlign.u16Height             = u16HeightAlign;
    }

    return MI_SUCCESS;
}

MI_BOOL MI_SCL_CHECK_InputModeValid(HAL_SCL_COMMON_InModeType_e eInModeType)
{
    MI_BOOL bRet = FALSE;

    if (eInModeType == E_HAL_SCL_COMMON_INMODE_ISP || eInModeType == E_HAL_SCL_COMMON_INMODE_VIF || eInModeType == E_HAL_SCL_COMMON_INMODE_RDMA)
    {
        bRet = TRUE;
    }

    return bRet;
}

MI_S32 MI_SCL_CHECK_LockJpeRealTimePixel(MI_U8 u8SclId, MI_SYS_PixelFormat_e eJpePixel)
{
    if (HAL_SCL_PLATFORM_SupportJpeRealTimePixel(g_stSclModRes.stJpeEmiLockAttr[u8SclId].eLockPixel, eJpePixel))
    {
        g_stSclModRes.stJpeEmiLockAttr[u8SclId].eLockPixel = eJpePixel;
        return MI_SUCCESS;
    }
    DBG_ERR(1460, "SclId %d not support pixel %d,lockpixel %d \n", u8SclId, eJpePixel, g_stSclModRes.stJpeEmiLockAttr[u8SclId].eLockPixel);

    return MI_ERR_SCL_NOT_SUPPORT;
}

MI_S32 MI_SCL_CHECK_UnLockJpeRealTimePixel(MI_U8 u8SclId)
{
    if (!g_stSclModRes.stJpeEmiLockAttr[u8SclId].u32BindRefCnt)
    {
        g_stSclModRes.stJpeEmiLockAttr[u8SclId].eLockPixel = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_CHECK_ScalingDownMultiples(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret          = MI_SUCCESS;
    MI_U16 u16MaxMultiples = 0;
    MI_U32 i;

    HAL_SCL_PLATFORM_GetScalingdownMaxMultiples(&u16MaxMultiples);
    if (u16MaxMultiples == 0xffff)
    {
        return MI_SUCCESS;
    }
    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        MI_SCL_OutPortParam_t *stOutPutParam = &pstChnRes->stOutputPortRes[i].stOutPutParam;
        MI_U16 u16CropW;
        MI_U16 u16CropH;
        MI_U16 u16OutW;
        MI_U16 u16OutH;
        MI_U32 u32MaxFactor;
        MI_U32 u32WFactor;
        MI_U32 u32HFactor;

        if (pstChnRes->stOutputPortRes[i].bEnable != TRUE)
        {
            continue;
        }
        u16CropW     = stOutPutParam->stSCLOutCropRect.u16Width;
        u16CropH     = stOutPutParam->stSCLOutCropRect.u16Height;
        u16OutW      = stOutPutParam->stSCLOutputSize.u16Width;
        u16OutH      = stOutPutParam->stSCLOutputSize.u16Height;
        u32MaxFactor = u16MaxMultiples * 100;
        u32WFactor   = (u16CropW > u16OutW) ? (MI_U32)u16CropW * 100 / u16OutW : 0;
        u32HFactor   = (u16CropH > u16OutH) ? (MI_U32)u16CropH * 100 / u16OutH : 0;
        if (u32WFactor > u32MaxFactor || u32HFactor > u32MaxFactor)
        {
            DBG_ERR(1530, "scalingdown multiples larger than Max Multiples %d, Factor[%d, %d, %d] \n", u16MaxMultiples, u32WFactor, u32HFactor, u32MaxFactor);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
        }
    }

    return s32Ret;
}

MI_S32 MI_SCL_CHECK_OutWidthPixelAlign(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_U16 u16WidthAlign = 0;
    MI_U32 i;

    for (i = 0; i < MI_SCL_OUTPUT_PORT_MAX_NUM; i++)
    {
        MI_SCL_IMPL_OutputRes_t *pstOutputPortRes = &pstChnRes->stOutputPortRes[i];

        if (pstOutputPortRes->bEnable != TRUE)
        {
            continue;
        }
        if (HAL_SCL_PLATFORM_GetOutWidthPixelAlign(pstOutputPortRes->eHWSclId, pstOutputPortRes->stOutPutParam.ePixelFormat, &u16WidthAlign) != MI_SUCCESS)
        {
            return MI_ERR_SCL_NOT_SUPPORT;
        }
        if (_MI_SCL_CHECK_AlignValid(pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Width, u16WidthAlign) != TRUE)
        {
            return MI_ERR_SCL_NOT_SUPPORT;
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SCL_CHECK_InputOuputPixelCorresponding(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_CommonBuffInfo_t *const pstInputBuffInfo)
{
    MI_U32 portId = 0;

    if (pstInputBuffInfo->ePixelFormat != E_MI_SYS_PIXEL_FRAME_GRAY8)
    {
        return TRUE;
    }
    for (portId = 0; portId < MI_SCL_OUTPUT_PORT_MAX_NUM; portId++)
    {
        MI_SCL_IMPL_OutputRes_t *pstSclOutputPortRes = &pstChnRes->stOutputPortRes[portId];

        if (pstSclOutputPortRes->bEnable == TRUE && pstSclOutputPortRes->stOutPutParam.ePixelFormat != E_MI_SYS_PIXEL_FRAME_GRAY8)
        {
            return FALSE;
        }
    }

    return TRUE;
}

MI_BOOL MI_SCL_CHECK_IsNeedReAttachScl(MI_SCL_DEV DevId, MI_SYS_Rotate_e eRot, MI_SCL_IMPL_SourceSelect_e eSrcSelect)
{
    MI_BOOL bRet = FALSE;

    if (HAL_SCL_PLATFORM_SupportRotReAttach() != TRUE)
    {
        goto EXIT;
    }
    if (eRot == E_MI_SYS_ROTATE_NONE)
    {
        bRet = eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_ROT;
    }
    else if (eRot == E_MI_SYS_ROTATE_90 || eRot == E_MI_SYS_ROTATE_180 || eRot == E_MI_SYS_ROTATE_270)
    {
        bRet = eSrcSelect != E_MI_SCL_SRC_FROM_RDMA_ROT;
    }

EXIT:
    return bRet;
}

MI_S32 MI_SCL_CHECK_BlockbaseMode(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_S32 s32Ret                           = MI_SUCCESS;
    MI_U32 u32PortId                        = 0;
    MI_U8 u8OutPortNum                      = 0;
    MI_SCL_IMPL_ChnDbgInfo_t *pstChnDbgInfo = &pstChnRes->stChnDbgInfo;

    pstChnRes->bBlockBase = FALSE;
    if (HAL_SCL_PLATFORM_SupportBlockBase() != TRUE || pstChnRes->eSrcSelect == E_MI_SCL_SRC_FROM_RDMA_ROT)
    {
        goto EXIT;
    }
    if (HAL_SCL_CHIP_IsInputBlockbase(pstChnRes) == TRUE)
    {
        pstChnRes->bBlockBase = TRUE;
        MI_SCL_DBG(1632, pstChnDbgInfo->u32Dbglev, MI_SCL_CHN_DBG_BLOCKBASE, "current input size %dx%d crop %d,%d, change to blockbase mode\n",
                   pstChnRes->stInputPortRes[0].stInputRect.u16Width, pstChnRes->stInputPortRes[0].stInputRect.u16Height,
                   pstChnRes->stInputPortRes[0].stInputRect.u16X, pstChnRes->stInputPortRes[0].stInputRect.u16Y);
    }
    else if (HAL_SCL_PLATFORM_RdmaLimitWidth(pstChnRes->stInputPortRes[0].stInputRect.u16Width) == TRUE)
    {
        MI_SCL_DBG(1640, pstChnDbgInfo->u32Dbglev, MI_SCL_CHN_DBG_BLOCKBASE, "current input size %dx%d crop %d,%d, change to blockbase mode\n",
                   pstChnRes->stInputPortRes[0].stInputRect.u16Width, pstChnRes->stInputPortRes[0].stInputRect.u16Height,
                   pstChnRes->stInputPortRes[0].stInputRect.u16X, pstChnRes->stInputPortRes[0].stInputRect.u16Y);
        pstChnRes->bBlockBase = TRUE;
    }
    for (u32PortId = 0; u32PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; u32PortId++)
    {
        MI_SCL_IMPL_OutputRes_t *pstOutputPortRes = &pstChnRes->stOutputPortRes[u32PortId];

        if (pstOutputPortRes->bEnable != TRUE)
        {
            continue;
        }
        u8OutPortNum++;
        if (HAL_SCL_CHIP_IsOutputBlockbase(pstOutputPortRes) == TRUE)
        {
            pstChnRes->bBlockBase = TRUE;
            MI_SCL_DBG(1662, pstChnDbgInfo->u32Dbglev, MI_SCL_CHN_DBG_BLOCKBASE, "current output width %d, change to blockbase mode\n",
                       pstOutputPortRes->stOutPutParam.stSCLOutputSize.u16Width);
        }
    }
    if (pstChnRes->bBlockBase != TRUE)
    {
        goto EXIT;
    }
    if (u8OutPortNum != 1)
    {
        DBG_ERR(1671, "blockmode only support one port\n");
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        goto EXIT;
    }
    if (pstChnRes->eSrcSelect != E_MI_SCL_SRC_FROM_RDMA0 && pstChnRes->eSrcSelect != E_MI_SCL_SRC_FROM_RDMA1)
    {
        DBG_ERR(1677, "blockmode only support rdma0/rdma1\n");
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        goto EXIT;
    }
    if (pstChnRes->stInputPortRes[0].stInputBuffInfo.eCompressMode != E_MI_SYS_COMPRESS_MODE_NONE)
    {
        DBG_ERR(1683, "blockmode not support compress\n");
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        goto EXIT;
    }
    if (pstChnRes->stInputPortRes[0].stBindSetting.u16BindMode != E_MI_SYS_BIND_TYPE_FRAME_BASE)
    {
        DBG_ERR(1689, "blockmode only support framemode\n");
        s32Ret = MI_ERR_SCL_NOT_SUPPORT;
        goto EXIT;
    }
    for (u32PortId = 0; u32PortId < MI_SCL_OUTPUT_PORT_MAX_NUM; u32PortId++)
    {
        MI_SCL_IMPL_OutputRes_t *pstOutputPortRes = &pstChnRes->stOutputPortRes[u32PortId];

        if (pstOutputPortRes->bEnable != TRUE)
        {
            continue;
        }
        if (pstOutputPortRes->stBindSetting.u16BindMode != E_MI_SYS_BIND_TYPE_FRAME_BASE)
        {
            DBG_ERR(1704, "blockmode only support framemode\n");
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
            goto EXIT;
        }
        if (pstOutputPortRes->stOutPutParam.eCompressMode != E_MI_SYS_COMPRESS_MODE_NONE)
        {
            DBG_ERR(1710, "blockmode not support compress\n");
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
            goto EXIT;
        }
        if (pstOutputPortRes->stOutPutParam.bMirror || pstOutputPortRes->stOutPutParam.bFlip)
        {
            DBG_ERR(1716, "blockmode not support mirror or filp\n");
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
            goto EXIT;
        }
        if (pstOutputPortRes->stByteWriteInfo.u8Enable)
        {
            DBG_ERR(1722, "blockmode not support bytewrite\n");
            s32Ret = MI_ERR_SCL_NOT_SUPPORT;
            goto EXIT;
        }
    }

EXIT:
    return s32Ret;
}

MI_S32 MI_SCL_CHECK_MultiRingAddrSizeValid(MI_U8 u8EntryId, MI_SCL_IMPL_MultiRingInfoRes_t *pstMultRingInfo)
{
    MI_S32 s32Ret                                  = MI_SUCCESS;
    MI_U32 u32PlaneIdx                             = 0;
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = gp_stSclModDbgParams->pstModuleDbgAttr;
    MI_SCL_IMPL_MultiRingEntryInfoRes_t *pstEntry  = &pstMultRingInfo->astEntry[u8EntryId];

    for (u32PlaneIdx = 0; u32PlaneIdx < pstMultRingInfo->u32PlaneNum; u32PlaneIdx++)
    {
        if (pstEntry->au64EntryStart[u32PlaneIdx] < pstModuleDbgAttr->au64PhyRingStartAddr[u32PlaneIdx]
            || pstEntry->au64EntryStart[u32PlaneIdx]
                   >= pstModuleDbgAttr->au64PhyRingStartAddr[u32PlaneIdx] + pstModuleDbgAttr->au32RingBufSize[u32PlaneIdx])
        {
            DBG_WRN(1748, "entry %u, plane %u, entryStart 0x%llx, ringbuf(0x%llx, 0x%x)\n", u8EntryId, u32PlaneIdx,
                    pstEntry->au64EntryStart[u32PlaneIdx], pstModuleDbgAttr->au64PhyRingStartAddr[u32PlaneIdx],
                    pstModuleDbgAttr->au32RingBufSize[u32PlaneIdx]);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
            break;
        }
        if (pstEntry->eEntryStatus == E_MI_SCL_IMPL_ENTRY_DONE && pstEntry->au32EntrySize[u32PlaneIdx] == 0)
        {
            DBG_WRN(1758, "entry %u, plane %u, entrySize 0x%x\n", u8EntryId, u32PlaneIdx, pstEntry->au32EntrySize[u32PlaneIdx]);
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
            break;
        }
    }

    return s32Ret;
}

static MI_BOOL _MI_SCL_CHECK_IsDisContinuos(MI_SCL_IMPL_MultiRingEntryInfoRes_t *pstPreEntry, MI_SCL_IMPL_MultiRingEntryInfoRes_t *pstCurEntry)
{
    MI_U8 u8PlaneIdx                               = 0;
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = gp_stSclModDbgParams->pstModuleDbgAttr;

    if (pstPreEntry->eEntryStatus != E_MI_SCL_IMPL_ENTRY_DONE || pstCurEntry->eEntryStatus == E_MI_SCL_IMPL_ENTRY_IDLE)
    {
        return FALSE;
    }
    for (u8PlaneIdx = 0; u8PlaneIdx < 2; u8PlaneIdx++)
    {
        if ((pstCurEntry->au64EntryStart[u8PlaneIdx] + pstModuleDbgAttr->au32RingBufSize[u8PlaneIdx] * 8 - pstPreEntry->au64EntryStart[u8PlaneIdx]
             - pstPreEntry->au32EntrySize[u8PlaneIdx])
            % pstModuleDbgAttr->au32RingBufSize[u8PlaneIdx])
        {
            return TRUE;
        }
    }

    return FALSE;
}

MI_S32 MI_SCL_CHECK_MultiRingInfo(MI_U32 u32Dbglev, MI_SCL_IMPL_MultiRingInfoRes_t *pstMultRingInfo)
{
    MI_S32 s32Ret                       = MI_SUCCESS;
    MI_U8 u8EntryId                     = 0;
    MI_U32 u32DisContinuosNum           = 0;
    MI_BOOL bHasIdleEntry               = FALSE;
    MI_BOOL bStatusChangeIdle           = FALSE;
    MI_SCL_IMPL_ModuleRes_t *pstModuAttr = &g_stSclModRes;

    if (!pstMultRingInfo->bMultiRingOn)
    {
        return s32Ret;
    }
    for (u8EntryId = 0; u8EntryId < MI_SCL_MULTI_RING_ENTRY_NUM; u8EntryId++)
    {
        if (pstMultRingInfo->astEntry[u8EntryId].eEntryStatus == E_MI_SCL_IMPL_ENTRY_IDLE)
        {
            bHasIdleEntry = TRUE;
            if (pstModuAttr->aeEntryLastStatus[u8EntryId] != E_MI_SCL_IMPL_ENTRY_IDLE)
            {
                MI_SCL_DBG(1827, u32Dbglev, MI_SCL_DEV_DBG_RING, "cur,last status(%d , %d)\n", pstMultRingInfo->astEntry[u8EntryId].eEntryStatus,
                           pstModuAttr->aeEntryLastStatus[u8EntryId]);
                bStatusChangeIdle = TRUE;
                s32Ret            = MI_ERR_SCL_ILLEGAL_PARAM;
            }
        }
        else if (MI_SCL_CHECK_MultiRingAddrSizeValid(u8EntryId, pstMultRingInfo) != MI_SUCCESS)
        {
            s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
            break;
        }
        if (_MI_SCL_CHECK_IsDisContinuos(&pstMultRingInfo->astEntry[(u8EntryId + MI_SCL_MULTI_RING_ENTRY_NUM - 1) % MI_SCL_MULTI_RING_ENTRY_NUM],
                                         &pstMultRingInfo->astEntry[u8EntryId]))
        {
            u32DisContinuosNum++;
        }
        pstModuAttr->aeEntryLastStatus[u8EntryId] = pstMultRingInfo->astEntry[u8EntryId].eEntryStatus;
    }
    if ((bHasIdleEntry && u32DisContinuosNum > 0) || (!bHasIdleEntry && u32DisContinuosNum > 1))
    {
        MI_SCL_DBG(1847, u32Dbglev, MI_SCL_DEV_DBG_RING, "DisContinuos\n");
        pstModuAttr->u32MultiRingDisContinuos++;
        s32Ret = MI_ERR_SCL_ILLEGAL_PARAM;
    }
    if (bStatusChangeIdle)
    {
        pstModuAttr->u32MultiRingIdleNum++;
    }

    return s32Ret;
}

MI_BOOL MI_SCL_CHECK_RingLineCntValid(mi_sys_BindChnPort_t *pstBindModeInfo, MI_U32 u32RingLineCnt)
{
    MI_BOOL bRet             = FALSE;
    MI_U32 u32MinRingLineCnt = 0;

    switch (pstBindModeInfo->u8DevId)
    {
        case 0:
            u32MinRingLineCnt = 144;
            break;
        case MI_SCL_VENC_JPE_DEV_ID:
            u32MinRingLineCnt = 48;
            break;
        default:
            DBG_ERR(1876, "unsupport DevId %d\n", pstBindModeInfo->u8DevId);
            goto EXIT;
    }
    bRet = u32RingLineCnt >= u32MinRingLineCnt;

EXIT:
    return bRet;
}

MI_BOOL MI_SCL_CHECK_RingMaxWidthValid(MI_SCL_IMPL_OutputRes_t *pstOutputPortRes, MI_U32 u32RingMaxWidth)
{
    MI_BOOL bRet = FALSE;

    bRet = u32RingMaxWidth >= pstOutputPortRes->stOutputBufferInfo.stBufferRect.u16Width;

    return bRet;
}

MI_BOOL MI_SCL_CHECK_RdmaZoomCropSupport(MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_BOOL bSupport = TRUE;

    if (pstChnRes->stChnZoomCropWin.u16Width && pstChnRes->stChnZoomCropWin.u16Height && pstChnRes->u16ZoomPortMask)
    {
        bSupport = FALSE;
    }

    return bSupport;
}
