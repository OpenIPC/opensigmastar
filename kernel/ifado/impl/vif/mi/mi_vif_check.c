#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_vif_datatype.h"
#include "../../../interface/include/internal/kernel/mi_common_internal.h"
#include "../../../interface/include/internal/kernel/mi_print.h"
#include "../../../interface/include/sys/mi_sys_internal.h"
#include "../../../interface/include/sys/mi_sys_internal_rel.h"
#include "../drv/pub/drv_vif_datatype.h"
#include "mi_vif_impl.h"
#include "mi_vif_impl_datatype.h"
#include "mi_vif_local.h"

#define MI_VIF_ALIGN_DOWN(val, align) ((val) & ~((align) - 1))
#define MI_VIF_CHECK_MIN_SIZE  16
#define MI_VIF_CHECK_FIFO_SIZE 8
#define MI_VIF_CHECK_SKIP_MAX  7

#define MI_VIF_GROUP_OF(dev) ((dev) / MI_VIF_DEV_NUM_PER_GROUP)
#define MI_VIF_DEV_OF(dev)   ((dev) % MI_VIF_DEV_NUM_PER_GROUP)

#define MI_VIF_DEV_RES(dev) (&gp_stVifModRes->stGroupRes[MI_VIF_GROUP_OF(dev)].stDevRes[MI_VIF_DEV_OF(dev)])

static MI_S32 _MI_VIF_CHECK_WorkModeValid(MI_VIF_WorkMode_e eWorkMode)
{
    if (eWorkMode >= E_MI_VIF_WORK_MODE_MAX)
    {
        DBG_ERR(55, "%d para too big! [%d %d]\n", eWorkMode, 0, E_MI_VIF_WORK_MODE_MAX);
        return MI_ERR_VIF_INVALID_PARA;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_CHECK_ClkEdgeValid(MI_VIF_ClkEdge_e eClkEdge)
{
    if (eClkEdge >= E_MI_VIF_CLK_EDGE_MAX)
    {
        DBG_ERR(64, "%d para too big! [%d %d]\n", eClkEdge, 0, E_MI_VIF_CLK_EDGE_MAX);
        return MI_ERR_VIF_INVALID_PARA;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_CHECK_RectValid(MI_U32 u32Width, MI_U32 u32Height)
{
    MI_VIF_IMPL_DrvRes_t *pstDrvRes = &gp_stVifModRes->stDrvRes;
    MI_S32 s32Ret = MI_SUCCESS;

    if (u32Width < MI_VIF_CHECK_MIN_SIZE || u32Height < MI_VIF_CHECK_MIN_SIZE)
    {
        DBG_ERR(77, "rect err (%d,%d) miniwxh(%u,%u)\n", u32Width, u32Height, MI_VIF_CHECK_MIN_SIZE, MI_VIF_CHECK_MIN_SIZE);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }
    if (u32Width > pstDrvRes->stDrvChnRes[0].stDrvChnCap.size_cap.u16Width || u32Height > pstDrvRes->stDrvChnRes[0].stDrvChnCap.size_cap.u16Height)
    {
        DBG_ERR(83, "rect err (%d,%d) max wxh(%u,%u)\n", u32Width, u32Height, pstDrvRes->stDrvChnRes[0].stDrvChnCap.size_cap.u16Width,
                pstDrvRes->stDrvChnRes[0].stDrvChnCap.size_cap.u16Height);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }

    return s32Ret;
}

MI_BOOL MI_VIF_CHECK_CompressValid(MI_SYS_CompressMode_e eCompressMode)
{
    switch (eCompressMode)
    {
        case E_MI_SYS_COMPRESS_MODE_NONE:
        case E_MI_SYS_COMPRESS_MODE_TO_8BIT:
        case E_MI_SYS_COMPRESS_MODE_TO_6BIT:
        case E_MI_SYS_COMPRESS_MODE_SFBC0:
            return TRUE;
        default:
            DBG_ERR(554, "vif not support compress %d \n", eCompressMode);
            return FALSE;
    }
}

static MI_S32 _MI_VIF_CHECK_FrameRateVaild(MI_VIF_FrameRate_e eFrameRate)
{
    if (eFrameRate >= E_MI_VIF_FRAMERATE_MAX)
    {
        DBG_ERR(129, "%d para too big! [%d %d]\n", eFrameRate, 0, E_MI_VIF_FRAMERATE_MAX);
        return MI_ERR_VIF_INVALID_PARA;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_CHECK_PortCropRectIsValid(MI_SYS_WindowRect_t *pstCropRect, MI_U16 u16InputWidth, MI_U16 u16InputHeight)
{
    if (pstCropRect->u16X + pstCropRect->u16Width > u16InputWidth || pstCropRect->u16Width < 2)
    {
        DBG_ERR(142, "Crop out of range, x:%d, width:%d, Inputwidth:%d\n", pstCropRect->u16X, pstCropRect->u16Width, u16InputWidth);
        return MI_ERR_VIF_INVALID_PARA;
    }
    if (pstCropRect->u16Y + pstCropRect->u16Height > u16InputHeight || !pstCropRect->u16Height)
    {
        DBG_ERR(149, "Crop out of range, y:%d, height:%d, Inputheight:%d\n", pstCropRect->u16Y, pstCropRect->u16Height, u16InputHeight);
        return MI_ERR_VIF_INVALID_PARA;
    }

    if (pstCropRect->u16X % 4)
    {
        DBG_WRN(156, "Crop x:%d not align 4, force align down to %d\n", pstCropRect->u16X, MI_VIF_ALIGN_DOWN(pstCropRect->u16X, 4));
        pstCropRect->u16X = MI_VIF_ALIGN_DOWN(pstCropRect->u16X, 4);
    }
    if (pstCropRect->u16Width % 4 && (u16InputWidth % 2 || pstCropRect->u16X + pstCropRect->u16Width != u16InputWidth))
    {
        DBG_WRN(166, "Crop width:%d, Input width:%d, force align down to %d\n", pstCropRect->u16Width, u16InputWidth, MI_VIF_ALIGN_DOWN(pstCropRect->u16Width, 4));
        pstCropRect->u16Width = MI_VIF_ALIGN_DOWN(pstCropRect->u16Width, 4);
        if (!pstCropRect->u16Width)
        {
            pstCropRect->u16Width = 4;
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_CHECK_CapRectVaild(MI_VIF_PORT PortId, MI_SYS_WindowRect_t *pstCapRect, MI_SYS_WindowRect_t *pstSrcRect)
{
    MI_VIF_IMPL_DrvRes_t *pstDrvRes = &gp_stVifModRes->stDrvRes;
    MI_S32 s32Ret = MI_SUCCESS;

    if (_MI_VIF_CHECK_RectValid(pstCapRect->u16Width, pstCapRect->u16Height))
    {
        DBG_ERR(187, "PortId %u, check cap w/h invalid\n", PortId);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }
    if (!pstDrvRes->stDrvOutputRes[0].stDrvOutputCap.bCrop)
    {
        DBG_ERR(192, "PortId %u, not support crop\n", PortId);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
        return s32Ret;
    }

    if (PortId == 0)
    {
        if (_MI_VIF_CHECK_PortCropRectIsValid(pstCapRect, pstSrcRect->u16Width, pstSrcRect->u16Height))
        {
            s32Ret = MI_ERR_VIF_INVALID_PARA;
        }
    }
    else if (PortId == 1
             && (pstCapRect->u16X + pstCapRect->u16Width > pstSrcRect->u16Width || pstCapRect->u16Y + pstCapRect->u16Height > pstSrcRect->u16Height))
    {
        DBG_ERR(210, "port%d, caprect(%d,%d,%d,%d) > srcwin(%dx%d)\n", PortId, pstCapRect->u16X, pstCapRect->u16Y, pstCapRect->u16Width,
                pstCapRect->u16Height, pstSrcRect->u16Width, pstSrcRect->u16Height);
        pstCapRect->u16X = 0;
        pstCapRect->u16Y = 0;
        pstCapRect->u16Width = pstSrcRect->u16Width;
        pstCapRect->u16Height = pstSrcRect->u16Height;
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }

    return s32Ret;
}

static MI_BOOL _MI_VIF_CHECK_CompressPixelValid(MI_SYS_CompressMode_e eCompressMode, MI_SYS_PixelFormat_e eInputPixel, MI_SYS_PixelFormat_e eOutputPixel)
{
    MI_SYS_DataPrecision_e ePrecision;

    if (eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT || eCompressMode == E_MI_SYS_COMPRESS_MODE_SFBC0)
    {
        return eInputPixel == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY;
    }
    if (eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT)
    {
        ePrecision = E_MI_SYS_DATA_PRECISION_MAX;
        if (MI_VIF_TRANS_PixelFormatToDataPrec(eOutputPixel, &ePrecision))
        {
            return FALSE;
        }
        return ePrecision == E_MI_SYS_DATA_PRECISION_10BPP || ePrecision == E_MI_SYS_DATA_PRECISION_12BPP;
    }

    return eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE;
}

MI_BOOL MI_VIF_CHECK_IsYuv422(MI_SYS_PixelFormat_e ePixelFormat)
{
    return ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
           || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY;
}

static MI_S32 _MI_VIF_CHECK_FieldValid(MI_SYS_FieldType_e eField, MI_SYS_PixelFormat_e ePixel)
{
    if (eField >= E_MI_SYS_FIELDTYPE_NUM)
    {
        DBG_ERR(94, "%d para too big! [%d %d]\n", eField, 0, E_MI_SYS_FIELDTYPE_NUM);
        return MI_ERR_VIF_INVALID_PARA;
    }
    if (eField == E_MI_SYS_FIELDTYPE_BOTH && !MI_VIF_CHECK_IsYuv422(ePixel))
    {
        DBG_ERR(98, "set Field %d, Pixel %d no suppot, Field only support yuv in \n", eField, ePixel);
        return MI_ERR_VIF_INVALID_PARA;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VIF_CHECK_HdnValid(MI_BOOL bEnH2T1PMode, MI_SYS_PixelFormat_e ePixel)
{
    if (bEnH2T1PMode && (!gp_stVifModRes->stDrvRes.stDrvOutputRes[0].stDrvOutputCap.bHdn || !MI_VIF_CHECK_IsYuv422(ePixel)))
    {
        DBG_ERR(114, "set bEnH2T1PMode %d, Pixel %d no suppot, bEnH2T1PMode only support yuv in \n", bEnH2T1PMode, ePixel);
        return MI_ERR_VIF_INVALID_PARA;
    }

    return MI_SUCCESS;
}

MI_BOOL MI_VIF_CHECK_IsBayer(MI_SYS_PixelFormat_e ePixelFormat)
{
    return ePixelFormat >= E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE && ePixelFormat <= E_MI_SYS_PIXEL_FRAME_RGB_BAYER_NUM;
}

MI_S32 MI_VIF_CHECK_NeedCrop(MI_SYS_WindowRect_t *pstSrcRect, MI_SYS_WindowSize_t *pstDestSize)
{
    DBG_KMSG(228, "src size w%u h%u dest size w%u h%u\n", pstSrcRect->u16Width, pstSrcRect->u16Height, pstDestSize->u16Width, pstDestSize->u16Height);

    if (pstSrcRect->u16Height > pstDestSize->u16Height)
    {
        return TRUE;
    }
    if (pstSrcRect->u16Width > pstDestSize->u16Width)
    {
        return TRUE;
    }

    return FALSE;
}

MI_S32 MI_VIF_CHECK_DevIdVaild(MI_VIF_DEV DevId)
{
    if (DevId >= MI_VIF_DEV_NUM_MAX)
    {
        DBG_ERR(245, "dev %d not support\n", DevId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_CHECK_GroupCreateDevSupport(MI_VIF_DEV DevId)
{
    MI_VIF_GROUP GroupId = MI_VIF_GROUP_OF(DevId);

    if (MI_VIF_CHECK_DevIdVaild(DevId))
    {
        return MI_ERR_VIF_NOT_SUPPORT;
    }
    if (GroupId >= MI_VIF_GROUP_NUM_MAX || gp_stVifModRes->stGroupRes[GroupId].bCreate != TRUE)
    {
        DBG_ERR(265, "Group %d not create\n", GroupId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_CHECK_GroupCreateDevPortSupport(MI_VIF_DEV DevId, MI_VIF_PORT u32PortId)
{
    MI_VIF_GROUP GroupId = MI_VIF_GROUP_OF(DevId);

    if (MI_VIF_CHECK_DevIdVaild(DevId))
    {
        return MI_ERR_VIF_NOT_SUPPORT;
    }
    if (GroupId >= MI_VIF_GROUP_NUM_MAX || gp_stVifModRes->stGroupRes[GroupId].bCreate != TRUE)
    {
        DBG_ERR(287, "Group %d not create\n", GroupId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }
    if (!MI_VIF_PLATFORM_OutputPortSupport(u32PortId))
    {
        DBG_ERR(294, "PortId %d, no support \n", u32PortId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_CHECK_GroupAttr(MI_VIF_GroupAttr_t *pstGroupAttr, MI_VIF_GROUP GroupId)
{
    MI_VIF_IMPL_DrvRes_t *pstDrvRes = &gp_stVifModRes->stDrvRes;
    MI_S32 s32Ret = MI_SUCCESS;

    if (GroupId >= MI_VIF_GROUP_NUM_MAX)
    {
        DBG_ERR(310, "group %d, no support \n", GroupId);
        return MI_ERR_VIF_INVALID_PARA;
    }

    if (!(pstDrvRes->stDrvInputRes[GroupId].stDrvInputCap.intf_cap & (1 << pstGroupAttr->eIntfMode)))
    {
        DBG_ERR(317, "group %d, IntfMode %d invaild\n", GroupId, pstGroupAttr->eIntfMode);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }
    if (!(pstDrvRes->stDrvInputRes[GroupId].stDrvInputCap.hdr_cap & (1 << pstGroupAttr->eHDRType)))
    {
        DBG_ERR(323, "group %d, hdr %d invaild\n", GroupId, pstGroupAttr->eHDRType);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }
    if (_MI_VIF_CHECK_WorkModeValid(pstGroupAttr->eWorkMode))
    {
        DBG_ERR(329, "group %d, workmode %d invaild\n", GroupId, pstGroupAttr->eWorkMode);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }
    if (_MI_VIF_CHECK_ClkEdgeValid(pstGroupAttr->eClkEdge))
    {
        DBG_ERR(335, "group %d, ClkEdge %d invaild\n", GroupId, pstGroupAttr->eClkEdge);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }
    if (pstGroupAttr->u32GroupStitchMask >> MI_VIF_GROUP_NUM_MAX)
    {
        DBG_ERR(341, "group %d, stitch mask 0x%x invaild\n", GroupId, pstGroupAttr->u32GroupStitchMask);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }
    if (pstGroupAttr->eHDRType != E_MI_VIF_HDR_TYPE_OFF && (MI_U32)pstGroupAttr->eHDRFusionTpye >= E_MI_VIF_HDR_FUSION_TYPE_MAX)
    {
        DBG_ERR(347, "group %d, hdr fusion %d invaild\n", GroupId, pstGroupAttr->eHDRFusionTpye);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }

    return s32Ret;
}

MI_S32 MI_VIF_CHECK_DestroyDevGroup(MI_VIF_GROUP GroupId)
{
    MI_U32 i;

    if (GroupId >= MI_VIF_GROUP_NUM_MAX)
    {
        DBG_ERR(350, "group %d, check group support fail\n", GroupId);
        return MI_ERR_VIF_INVALID_PARA;
    }

    for (i = 0; i < MI_VIF_DEV_NUM_PER_GROUP; i++)
    {
        if (MI_VIF_DEV_RES(GroupId * MI_VIF_DEV_NUM_PER_GROUP + i)->bEnable == TRUE)
        {
            DBG_ERR(361, "group %d, DevInGroup %d, still enable, need first disable all dev by MI_VIF_IMPL_DisableDev \n", GroupId, i);
            return MI_ERR_VIF_FAILED_DEVNOTDISABLE;
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_CHECK_DevAttr(MI_VIF_DEV DevId, MI_VIF_DevAttr_t *pstDevAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (MI_VIF_CHECK_GroupCreateDevSupport(DevId))
    {
        DBG_ERR(380, "dev %d check groupcreate devsupport fail\n", DevId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    if (!MI_VIF_PLATFORM_DevPixelSupport(pstDevAttr->eInputPixel))
    {
        DBG_ERR(387, "Dev %d, inputpixel %d not support\n", DevId, pstDevAttr->eInputPixel);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }
    if (_MI_VIF_CHECK_RectValid(pstDevAttr->stInputRect.u16Width, pstDevAttr->stInputRect.u16Height))
    {
        DBG_ERR(393, "Dev %d, check input rect invalid\n", DevId);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }
    if (_MI_VIF_CHECK_FieldValid(pstDevAttr->eField, pstDevAttr->eInputPixel))
    {
        DBG_ERR(399, "Dev %d, check Field invalid\n", DevId);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }
    if (_MI_VIF_CHECK_HdnValid(pstDevAttr->bEnH2T1PMode, pstDevAttr->eInputPixel))
    {
        DBG_ERR(405, "Dev %d, check bEnH2T1PMode invalid\n", DevId);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }

    return s32Ret;
}

MI_S32 MI_VIF_CHECK_EnableDev(MI_VIF_DEV DevId)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes;

    if (MI_VIF_CHECK_GroupCreateDevSupport(DevId))
    {
        DBG_ERR(422, "dev %d check groupcreate devsupport fail\n", DevId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    pstDevRes = MI_VIF_DEV_RES(DevId);
    if (!pstDevRes->bEnable && _MI_VIF_CHECK_RectValid(pstDevRes->stDevAttr.stInputRect.u16Width, pstDevRes->stDevAttr.stInputRect.u16Height))
    {
        DBG_ERR(435, "dev%d DevAttr input width %d, height %d, invalid, need MI_VIF_SetDevAttr first\n", DevId, pstDevRes->stDevAttr.stInputRect.u16Width,
                pstDevRes->stDevAttr.stInputRect.u16Height);
        return MI_ERR_VIF_INVALID_PARA;
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_CHECK_DisableDev(MI_VIF_DEV DevId, MI_BOOL *pbHavePortEnable)
{
    MI_VIF_GROUP GroupId = MI_VIF_GROUP_OF(DevId);
    MI_VIF_IMPL_GroupRes_t *pstGroupRes;
    MI_VIF_IMPL_DevRes_t *pstDevRes;

    if (MI_VIF_CHECK_GroupCreateDevSupport(DevId))
    {
        DBG_ERR(458, "dev %d check groupcreate devsupport fail\n", DevId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    pstGroupRes = &gp_stVifModRes->stGroupRes[GroupId];
    pstDevRes = &pstGroupRes->stDevRes[MI_VIF_DEV_OF(DevId)];
    if (!pstGroupRes->bEnable || !pstDevRes->bEnable)
    {
        DBG_WRN(467, "Group %d isEnable %d ,devId %d isEnable %d\n", GroupId, pstGroupRes->bEnable, DevId, pstDevRes->bEnable);
        return E_MI_ERR_EXIST;
    }

    if (pstDevRes->stPortRes[0].bEnable == TRUE)
    {
        *pbHavePortEnable = TRUE;
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_CHECK_EnableOutputPort(MI_VIF_DEV DevId, MI_VIF_PORT PortId)
{
    MI_VIF_GROUP GroupId = MI_VIF_GROUP_OF(DevId);
    MI_VIF_IMPL_GroupRes_t *pstGroupRes;
    MI_VIF_IMPL_DevRes_t *pstDevRes;
    MI_VIF_IMPL_PortRes_t *pstPortRes;

    if (MI_VIF_CHECK_GroupCreateDevPortSupport(DevId, PortId))
    {
        DBG_ERR(497, "DevId %d, PortId %d no support \n", DevId, PortId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    pstGroupRes = &gp_stVifModRes->stGroupRes[GroupId];
    pstDevRes = &pstGroupRes->stDevRes[MI_VIF_DEV_OF(DevId)];
    pstPortRes = &pstDevRes->stPortRes[PortId];
    if (!pstGroupRes->bEnable || !pstDevRes->bEnable)
    {
        DBG_ERR(508, "Group %d dev %d not enabled!\n", GroupId, DevId);
        return MI_ERR_VIF_FAILED_DEVNOTENABLE;
    }
    if (!pstPortRes->stOrgOutputPortAttr.stDestSize.u16Width || !pstPortRes->stOrgOutputPortAttr.stDestSize.u16Height)
    {
        DBG_ERR(516, "Dev %d port %d not set output attr!\n", DevId, PortId);
        return MI_ERR_VIF_FAILED_NOTCONFIG;
    }
    if (PortId == 1 && pstDevRes->stDevAttr.eField == E_MI_SYS_FIELDTYPE_BOTH)
    {
        DBG_ERR(525, "Dev%d Field is both, not support port1 out \n", DevId);
        return E_MI_VIF_ERR_INVALID_PORTID;
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_CHECK_PortAttr(MI_VIF_DEV DevId, MI_VIF_PORT u32PortId, MI_VIF_OutputPortAttr_t *pstAttr)
{
    MI_VIF_IMPL_DrvRes_t *pstDrvRes = &gp_stVifModRes->stDrvRes;
    MI_VIF_IMPL_DevRes_t *pstDevRes;
    MI_SYS_WindowRect_t stSrcRect;
    MI_S32 s32Ret = MI_SUCCESS;

    CamOsMemset(&stSrcRect, 0, sizeof(stSrcRect));
    if (MI_VIF_CHECK_GroupCreateDevPortSupport(DevId, u32PortId))
    {
        DBG_ERR(605, "DevId %d, PortId %d no support \n", DevId, u32PortId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    pstDevRes = MI_VIF_DEV_RES(DevId);
    if (!MI_VIF_CHECK_CompressValid(pstAttr->eCompressMode))
    {
        DBG_ERR(615, "CompressMode %d not support\n", pstAttr->eCompressMode);
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
    }
    if (!MI_VIF_PLATFORM_OutputPortPixelSupport(u32PortId, pstAttr->ePixFormat))
    {
        DBG_ERR(621, "dev %d, port %d, outputpixel %d no support\n", DevId, u32PortId, pstAttr->ePixFormat);
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
    }
    if (!_MI_VIF_CHECK_CompressPixelValid(pstAttr->eCompressMode, pstDevRes->stDevAttr.eInputPixel, pstAttr->ePixFormat))
    {
        DBG_ERR(628, "dev %d,port %d  CompressMode %d inputpixel outputpixel %d invaild\n", DevId, u32PortId, pstAttr->eCompressMode,
                pstDevRes->stDevAttr.eInputPixel, pstAttr->ePixFormat);
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
    }
    if (_MI_VIF_CHECK_FrameRateVaild(pstAttr->eFrameRate))
    {
        DBG_ERR(635, "DevId %d PortId %d, FrameRate %d invaild\n", DevId, u32PortId, pstAttr->eFrameRate);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }

    stSrcRect.u16Width = pstDevRes->stDevAttr.bEnH2T1PMode == TRUE ? pstDevRes->stDevAttr.stInputRect.u16Width / 2 : pstDevRes->stDevAttr.stInputRect.u16Width;
    stSrcRect.u16Height = pstDevRes->stDevAttr.stInputRect.u16Height;
    if (pstDevRes->stDevAttr.eField == E_MI_SYS_FIELDTYPE_BOTH)
    {
        if (u32PortId == 0)
        {
            pstAttr->ePixFormat = pstDevRes->stDevAttr.eInputPixel;
        }
        else
        {
            DBG_ERR(657, "Dev %d Field is both, not support port1 out \n", DevId);
            s32Ret = MI_ERR_VIF_INVALID_PARA;
        }
    }
    if (MI_VIF_CHECK_IsYuv422(pstDevRes->stDevAttr.eInputPixel) == TRUE && MI_VIF_CHECK_IsBayer(pstAttr->ePixFormat) == TRUE
        && !pstDrvRes->stDrvOutputRes[0].stDrvOutputCap.bY2B)
    {
        DBG_ERR(666, "DevId %d PortId %d not support Yuv2Bayer, inputpixel %d, outputpixel %d\n", DevId, u32PortId, pstDevRes->stDevAttr.eInputPixel,
                pstAttr->ePixFormat);
        return MI_ERR_VIF_INVALID_PARA;
    }
    if ((pstDevRes->stDevAttr.stInputRect.u16Width != pstAttr->stCapRect.u16Width || pstDevRes->stDevAttr.stInputRect.u16Height != pstAttr->stCapRect.u16Height
         || pstAttr->stCapRect.u16X || pstAttr->stCapRect.u16Y)
        && _MI_VIF_CHECK_CapRectVaild(u32PortId, &pstAttr->stCapRect, &stSrcRect))
    {
        DBG_ERR(684, "dev %d, port %d, check CapRect w/h %dx%d invalid\n", DevId, u32PortId, pstAttr->stCapRect.u16Width, pstAttr->stCapRect.u16Height);
        return MI_ERR_VIF_INVALID_PARA;
    }

    return s32Ret;
}

MI_S32 MI_VIF_CHECK_BufferListAvailable(MI_VIF_DEV u32DevId, MI_VIF_PORT u32PortId, MI_PHY *phyAddr)
{
    MI_VIF_IMPL_PortRes_t *pstPortRes = &MI_VIF_DEV_RES(u32DevId)->stPortRes[u32PortId];
    MI_VIF_IMPL_BufferInfo_t *pstNode;
    MI_VIF_IMPL_BufferInfo_t *pstNext;
    MI_U8 u8SkipCnt = 0;
    MI_U8 u8AddrCnt = 0;

    if (!CAM_OS_LIST_EMPTY(&pstPortRes->stBufferListHead))
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstNode, pstNext, &pstPortRes->stBufferListHead, stBufferListNode)
        {
            if (pstNode)
            {
                if (pstNode->bSkipFrame == TRUE)
                {
                    u8SkipCnt++;
                }
                else
                {
                    u8AddrCnt++;
                }
            }
        }
    }

    if (u8AddrCnt + u8SkipCnt >= MI_VIF_CHECK_FIFO_SIZE)
    {
        MI_VIF_DEV_DBG(u32DevId, MI_VIF_DBG_DEV, 724, "dev:%d, port:%d, not queue addr, already max VIF_FIFO_SIZE %u \n", u32DevId, u32PortId,
                       u8AddrCnt + u8SkipCnt);
        return MI_ERR_VIF_BUF_FULL;
    }

    if (!*phyAddr)
    {
        if (u8SkipCnt >= MI_VIF_CHECK_SKIP_MAX)
        {
            MI_VIF_DEV_DBG(u32DevId, MI_VIF_DBG_DEV, 737, "dev:%d, port:%d, not queue skip addr, SkipAddressCnt:%d \n", u32DevId, u32PortId, u8SkipCnt);
            return MI_ERR_VIF_BUF_FULL;
        }
        pstPortRes->u64Addr0Cnt++;
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_CHECK_AllPortbEn(MI_VIF_DEV DevId, MI_BOOL bEn, MI_BOOL *pbEnStatus)
{
    MI_VIF_IMPL_PortRes_t *pstPortRes = &MI_VIF_DEV_RES(DevId)->stPortRes[0];

    if (!pbEnStatus)
    {
        DBG_ERR(753, "NULL pointer!!!\n");
        return MI_ERR_VIF_INVALID_NULL_PTR;
    }

    *pbEnStatus = TRUE;
    if (pstPortRes->bEnable != bEn)
    {
        *pbEnStatus = FALSE;
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_CHECK_OutputBuffInfo(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_VIF_IMPL_DevRes_t *pstDevRes)
{
    return MI_SUCCESS;
}

MI_BOOL MI_VIF_CHECK_CanUnmask(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SYS_BufInfo_t *pstBufInfo;
    MI_U64 u64SidebandMsg = 0;
    MI_BOOL bCanUnmask = TRUE;

    if (pstDevRes->bNeedVifUnmask == TRUE)
    {
        pstBufInfo = pstOutputTask->pastOutputPortBufInfo[0];
        if (pstBufInfo && pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME && pstBufInfo->stFrameData.ePhylayoutType == REALTIME_FRAME_DATA)
        {
            g_mi_sys_internal_apis.mi_sys_GetOutputPortSidebandMsg(pstDevRes->hMiDev, pstOutputTask->u16ChnId, 0, 0, &u64SidebandMsg);
            bCanUnmask = u64SidebandMsg >> 60 == 4 ? u64SidebandMsg & 1 : FALSE;
        }
    }

    return bCanUnmask;
}

MI_BOOL MI_VIF_CHECK_ParamChange(MI_VIF_IMPL_DevRes_t *pstDevRes)
{
    MI_VIF_PORT PortId = 0;
    MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[PortId];
    MI_VIF_IMPL_DrvRes_t *pstDrvRes = &gp_stVifModRes->stDrvRes;
    MI_VIF_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr = gp_stVifModRes->pstModuleCtlAttr;

    if (pstPortRes->stBindSetting.u16BindMode != E_MI_SYS_BIND_TYPE_REALTIME
        && pstModuleCtlAttr->stGroupCtlAttr[MI_VIF_GROUP_OF(pstDevRes->u8DevId)].stDevCtlAttr[MI_VIF_DEV_OF(pstDevRes->u8DevId)].stPortCtlAttr[PortId].u8CompressMode == 0xff
        && pstPortRes->stOrgOutputPortAttr.eCompressMode != pstPortRes->stOutputPortAttr.eCompressMode)
    {
        DBG_WRN(918, "Dev%d, port %d eCompressMode param change!!!\n", pstDevRes->u8DevId, PortId);
        return TRUE;
    }
    if (pstPortRes->stOrgOutputPortAttr.ePixFormat != pstPortRes->stOutputPortAttr.ePixFormat)
    {
        DBG_WRN(926, "Dev%d, port %d pixelformat param change!!!\n", pstDevRes->u8DevId, PortId);
        return TRUE;
    }
    if (pstPortRes->stOrgOutputPortAttr.stDestSize.u16Width != pstPortRes->stOutputPortAttr.stDestSize.u16Width
        || pstPortRes->stOrgOutputPortAttr.stDestSize.u16Height != pstPortRes->stOutputPortAttr.stDestSize.u16Height)
    {
        DBG_WRN(935, "Dev%d, port %d output destsize param change !!!\n", pstDevRes->u8DevId, PortId);
        return TRUE;
    }
    if (pstDrvRes->stDrvOutputRes[0].stDrvOutputCap.bCrop
        && (pstPortRes->stOrgOutputPortAttr.stCapRect.u16X != pstPortRes->stOutputPortAttr.stCapRect.u16X
            || pstPortRes->stOrgOutputPortAttr.stCapRect.u16Y != pstPortRes->stOutputPortAttr.stCapRect.u16Y
            || pstPortRes->stOrgOutputPortAttr.stCapRect.u16Width != pstPortRes->stOutputPortAttr.stCapRect.u16Width
            || pstPortRes->stOrgOutputPortAttr.stCapRect.u16Height != pstPortRes->stOutputPortAttr.stCapRect.u16Height))
    {
        DBG_WRN(947, "Dev%d, port %d output crop param change !!!\n", pstDevRes->u8DevId, PortId);
        return TRUE;
    }

    return FALSE;
}

MI_S32 MI_VIF_CHECK_EnqueueInfo(MI_VIF_IMPL_DevRes_t *pstDevRes)
{
    MI_BOOL bAllDisable = FALSE;

    if (!pstDevRes->bEnable)
    {
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 965, "dev %d enable %d \n", pstDevRes->u8DevId, pstDevRes->bEnable);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    MI_VIF_CHECK_AllPortbEn(pstDevRes->u8DevId, FALSE, &bAllDisable);
    if (bAllDisable == TRUE)
    {
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 974, "dev %d all port disable \n", pstDevRes->u8DevId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    if (MI_VIF_CHECK_ParamChange(pstDevRes) == TRUE)
    {
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 981, "dev %d output param change, drop\n", pstDevRes->u8DevId);
        return MI_ERR_VIF_NOT_SUPPORT;
    }

    return MI_SUCCESS;
}

MI_BOOL MI_VIF_CHECK_IsFrameMode(mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_SYS_BufInfo_t *pstBufInfo = pstOutputTask->pastOutputPortBufInfo[0];

    if (!pstBufInfo || pstOutputTask->bRewindOutputPortBuf[0])
    {
        return FALSE;
    }
    if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        return TRUE;
    }
    if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME && pstBufInfo->stFrameData.ePhylayoutType == NORMAL_FRAME_DATA)
    {
        return TRUE;
    }

    return FALSE;
}

MI_S32 MI_VIF_CHECK_RealtimeBindCheck(MI_VIF_IMPL_DevRes_t *pstDevRes, MI_ModuleId_e eModId)
{
    MI_VIF_IMPL_DrvRes_t *pstDrvRes = &gp_stVifModRes->stDrvRes;
    MI_U32 u32IspCnt = 0;
    MI_U32 u32SclCnt = 0;
    MI_U32 i;

    if (eModId != E_MI_MODULE_ID_ISP && eModId != E_MI_MODULE_ID_SCL)
    {
        DBG_ERR(1028, "Unsupport realtime bind mod %d!!", eModId);
        return MI_VIF_FAIL;
    }

    for (i = 0; i < MI_VIF_OUTPUT_NUM_MAX; i++)
    {
        if (pstDrvRes->stDrvOutputRes[i].stDrvOutputCap.output_type == E_DRV_VIF_OUTPUT_TYPE_REAL_ISP)
        {
            u32IspCnt++;
        }
        else if (pstDrvRes->stDrvOutputRes[i].stDrvOutputCap.output_type == E_DRV_VIF_OUTPUT_TYPE_REAL_SCL)
        {
            u32SclCnt++;
        }
    }

    if (eModId == E_MI_MODULE_ID_ISP)
    {
        if (u32IspCnt < pstDevRes->u32ChnNum)
        {
            return MI_VIF_FAIL;
        }
        CamOsAtomicIncReturn(&gp_stVifModRes->u32RealtimeBindCnt);
        gp_stVifModRes->u32DevMultiMask |= 1 << pstDevRes->u8DevId;
        return MI_SUCCESS;
    }

    return u32SclCnt < pstDevRes->u32ChnNum ? MI_VIF_FAIL : MI_SUCCESS;
}

MI_BOOL MI_VIF_CHECK_AllDevSuspend(void)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes;
    MI_BOOL bSuspend = TRUE;
    MI_VIF_DEV DevId;

    if (!gp_stVifModRes)
    {
        return FALSE;
    }

    for (DevId = 0; DevId < MI_VIF_DEV_NUM_MAX; DevId++)
    {
        pstDevRes = MI_VIF_DEV_RES(DevId);
        if (pstDevRes->bEnable && !pstDevRes->bAovLastFrame)
        {
            bSuspend = FALSE;
        }
    }

    return bSuspend;
}
