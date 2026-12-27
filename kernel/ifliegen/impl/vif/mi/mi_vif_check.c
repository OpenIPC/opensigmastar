#include "mi_vif_impl_datatype.h"
#include "mi_vif_impl.h"
#include "mi_vif_check.h"
#include "mi_vif_debug.h"
#include "mi_vif_trans.h"
#include "mi_vif_platform.h"
#include "vif_macros.h"

#define MI_VIF_ALIGN_DOWN(val, align) ((val) / (align) * (align))
#define MI_VIF_CHECK_MIN_SIZE  16
#define MI_VIF_CHECK_FIFO_SIZE 8
#define MI_VIF_CHECK_SKIP_MAX  7

extern MI_VIF_IMPL_ModRes_t *gp_stVifModRes;


MI_BOOL MI_VIF_CHECK_IsYuv422(MI_SYS_PixelFormat_e ePixelFormat)
{
    MI_BOOL isYuv422 = FALSE;

    if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY
        || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
    {
        isYuv422 = TRUE;
    }
    return isYuv422;
}

MI_BOOL MI_VIF_CHECK_IsBayer(MI_SYS_PixelFormat_e ePixelFormat)
{
    MI_BOOL isBayer = FALSE;

    if (ePixelFormat >= E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE && ePixelFormat <= E_MI_SYS_PIXEL_FRAME_RGB_BAYER_NUM)
    {
        isBayer = TRUE;
    }
    return isBayer;
}

static MI_S32 _MI_VIF_CHECK_WorkModeValid(MI_VIF_WorkMode_e eWorkMode)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (eWorkMode >= E_MI_VIF_WORK_MODE_MAX)
    {
        DBG_ERR(55, "%d para too big! [%d %d]\n", eWorkMode, 0, E_MI_VIF_WORK_MODE_MAX);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }
    return s32Ret;
}

static MI_S32 _MI_VIF_CHECK_ClkEdgeValid(MI_VIF_ClkEdge_e eClkEdge)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (eClkEdge >= E_MI_VIF_CLK_EDGE_MAX)
    {
        DBG_ERR(64, "%d para too big! [%d %d]\n", eClkEdge, 0, E_MI_VIF_CLK_EDGE_MAX);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }
    return s32Ret;
}

static MI_S32 _MI_VIF_CHECK_RectValid(MI_U16 u16Width, MI_U16 u16Height)
{
    MI_S32        s32Ret   = MI_SUCCESS;
    VifChnCap_t * stChnCap = &gp_stVifModRes->stDrvRes.stDrvChnRes[0].stDrvChnCap;

    if (u16Width < MI_VIF_CHECK_MIN_SIZE || u16Height < MI_VIF_CHECK_MIN_SIZE)
    {
        DBG_ERR(77, "rect err (%d,%d) miniwxh(%u,%u)\n", u16Width, u16Height, MI_VIF_CHECK_MIN_SIZE, MI_VIF_CHECK_MIN_SIZE);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }
    if (u16Width > stChnCap->size_cap.u16Width || u16Height > stChnCap->size_cap.u16Height)
    {
        DBG_ERR(83, "rect err (%d,%d) max wxh(%u,%u)\n", u16Width, u16Height, stChnCap->size_cap.u16Width, stChnCap->size_cap.u16Height);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }
    if (u16Width == stChnCap->size_cap.u16Width || u16Height == stChnCap->size_cap.u16Height)
    {
        DBG_WRN(89, "HW limit, VIF crop can not support rect (%d,%d) and will turn off!\n", u16Width, u16Height);
    }
    return s32Ret;
}

static MI_S32 _MI_VIF_CHECK_FieldValid(MI_SYS_FieldType_e eField, MI_SYS_PixelFormat_e ePixel)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (eField >= E_MI_SYS_FIELDTYPE_NUM)
    {
        DBG_ERR(98, "%d para too big! [%d %d]\n", eField, 0, E_MI_SYS_FIELDTYPE_NUM);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }
    else if (eField == E_MI_SYS_FIELDTYPE_BOTH && !MI_VIF_CHECK_IsYuv422(ePixel))
    {
        DBG_ERR(102, "set Field %d, Pixel %d no suppot, Field only support yuv in \n", eField, ePixel);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }
    return s32Ret;
}

static MI_S32 _MI_VIF_CHECK_HdnValid(MI_BOOL bEnH2T1PMode, MI_SYS_PixelFormat_e ePixel)
{
    MI_S32          s32Ret      = MI_SUCCESS;
    VifOutputCap_t *stOutputCap = &gp_stVifModRes->stDrvRes.stDrvOutputRes[0].stDrvOutputCap;

    if (bEnH2T1PMode)
    {
        if (!stOutputCap->bHdn || !MI_VIF_CHECK_IsYuv422(ePixel))
        {
            DBG_ERR(118, "set bEnH2T1PMode %d, Pixel %d no suppot, bEnH2T1PMode only support yuv in \n", bEnH2T1PMode, ePixel);
            s32Ret = MI_ERR_VIF_INVALID_PARA;
        }
    }
    return s32Ret;
}

static MI_S32 _MI_VIF_CHECK_FrameRateVaild(MI_VIF_FrameRate_e eFrameRate)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (eFrameRate >= E_MI_VIF_FRAMERATE_MAX)
    {
        DBG_ERR(133, "%d para too big! [%d %d]\n", eFrameRate, 0, E_MI_VIF_FRAMERATE_MAX);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }
    return s32Ret;
}

static MI_S32 _MI_VIF_CHECK_PortCropRectIsValid(MI_SYS_WindowRect_t *pstCropRect, MI_U16 u16InputWidth, MI_U16 u16InputHeight)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstCropRect->u16X + pstCropRect->u16Width > u16InputWidth || pstCropRect->u16Width < 2)
    {
        DBG_ERR(146, "Crop out of range, x:%d, width:%d, Inputwidth:%d\n", pstCropRect->u16X, pstCropRect->u16Width, u16InputWidth);
        return MI_ERR_VIF_INVALID_PARA;
    }
    if (pstCropRect->u16Y + pstCropRect->u16Height > u16InputHeight || pstCropRect->u16Height < 1)
    {
        DBG_ERR(153, "Crop out of range, y:%d, height:%d, Inputheight:%d\\n", pstCropRect->u16Y, pstCropRect->u16Height, u16InputHeight);
        return MI_ERR_VIF_INVALID_PARA;
    }

    if (pstCropRect->u16X % 4)
    {
        DBG_WRN(160, "Crop x:%d not align 4, force align down to %d\n", pstCropRect->u16X, MI_VIF_ALIGN_DOWN(pstCropRect->u16X, 4));
        pstCropRect->u16X = MI_VIF_ALIGN_DOWN(pstCropRect->u16X, 4);
    }
    if (pstCropRect->u16Width % 4)
    {
        if (u16InputWidth % 2 || pstCropRect->u16X + pstCropRect->u16Width != u16InputWidth)
        {
            DBG_WRN(170, "Crop width:%d, Input width:%d, force align down to %d\n", pstCropRect->u16Width, u16InputWidth,
                    MI_VIF_ALIGN_DOWN(pstCropRect->u16Width, 4));
            pstCropRect->u16Width = MI_VIF_ALIGN_DOWN(pstCropRect->u16Width, 4);
            if (pstCropRect->u16Width == 0)
            {
                pstCropRect->u16Width = 4;
            }
        }
    }
    return s32Ret;
}

static MI_S32 _MI_VIF_CHECK_CapRectVaild(MI_VIF_PORT PortId, MI_SYS_WindowRect_t *pstCapRect, MI_SYS_WindowRect_t *pstInputRect)
{
    MI_S32          s32Ret      = MI_SUCCESS;
    VifOutputCap_t *stOutputCap = &gp_stVifModRes->stDrvRes.stDrvOutputRes[0].stDrvOutputCap;

    if (_MI_VIF_CHECK_RectValid(pstCapRect->u16Width, pstCapRect->u16Height))
    {
        DBG_ERR(191, "PortId %u, check cap w/h invalid\n", PortId);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }
    if (!stOutputCap->bCrop)
    {
        DBG_ERR(196, "PortId %u, not support crop\n", PortId);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
        return s32Ret;
    }
    if (PortId == 0)
    {
        if (_MI_VIF_CHECK_PortCropRectIsValid(pstCapRect, pstInputRect->u16Width, pstInputRect->u16Height))
        {
            s32Ret = MI_ERR_VIF_INVALID_PARA;
        }
    }
    else if (PortId == 1)
    {
        if (pstCapRect->u16X + pstCapRect->u16Width > pstInputRect->u16Width
            || pstCapRect->u16Y + pstCapRect->u16Height > pstInputRect->u16Height)
        {
            DBG_ERR(214, "port%d, caprect(%d,%d,%d,%d) > srcwin(%dx%d)\n", PortId, pstCapRect->u16X, pstCapRect->u16Y, pstCapRect->u16Width,
                    pstCapRect->u16Height, pstInputRect->u16Width, pstInputRect->u16Height);
            pstCapRect->u16X      = 0;
            pstCapRect->u16Y      = 0;
            pstCapRect->u16Width  = pstInputRect->u16Width;
            pstCapRect->u16Height = pstInputRect->u16Height;
            s32Ret                = MI_ERR_VIF_INVALID_PARA;
        }
    }
    return s32Ret;
}

MI_S32 MI_VIF_CHECK_NeedCrop(MI_SYS_WindowRect_t *pstSrcRect, MI_SYS_WindowSize_t *pstDestSize)
{
    DBG_KMSG(232, "src size w%u h%u dest size w%u h%u\n", pstSrcRect->u16Width, pstSrcRect->u16Height, pstDestSize->u16Width, pstDestSize->u16Height);
    if (pstDestSize->u16Height < pstSrcRect->u16Height)
    {
        return TRUE;
    }
    if (pstDestSize->u16Width < pstSrcRect->u16Width)
    {
        return TRUE;
    }
    return FALSE;
}

MI_S32 MI_VIF_CHECK_DevIdVaild(MI_VIF_DEV devId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (devId >= MI_VIF_DEV_NUM_MAX)
    {
        DBG_ERR(249, "dev %d not support\n", devId);
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
    }
    return s32Ret;
}

MI_S32 MI_VIF_CHECK_GroupCreateDevSupport(MI_VIF_DEV devId)
{
    MI_S32       s32Ret  = MI_SUCCESS;
    MI_VIF_GROUP groupId = MI_VIF_GROUP_OF(devId);

    if (MI_VIF_CHECK_DevIdVaild(devId))
    {
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
        return s32Ret;
    }
    if (groupId >= MI_VIF_GROUP_NUM_MAX || gp_stVifModRes->stGroupRes[groupId].bCreate != TRUE)
    {
        DBG_ERR(269, "Group %d not create\n", groupId);
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
    }
    return s32Ret;
}

MI_S32 MI_VIF_CHECK_GroupCreateDevPortSupport(MI_VIF_DEV devId, MI_VIF_PORT u32PortId)
{
    MI_S32       s32Ret  = MI_SUCCESS;
    MI_VIF_GROUP groupId = MI_VIF_GROUP_OF(devId);

    if (MI_VIF_CHECK_DevIdVaild(devId))
    {
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
        return s32Ret;
    }
    if (groupId >= MI_VIF_GROUP_NUM_MAX || gp_stVifModRes->stGroupRes[groupId].bCreate != TRUE)
    {
        DBG_ERR(291, "Group %d not create\n", groupId);
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
        return s32Ret;
    }
    if (!MI_VIF_PLATFORM_OutputPortSupport(u32PortId))
    {
        DBG_ERR(298, "PortId %d, no support \n", u32PortId);
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
    }
    return s32Ret;
}

static MI_BOOL _MI_VIF_CHECK_HdrTypeValid(MI_VIF_HDRType_e eHDRType)
{
    MI_U8   uCheckBit = 0;
    MI_U8   uBitCnt   = 0;
    MI_BOOL ret       = TRUE;

    if (eHDRType > E_MI_VIF_HDR_TYPE_MAX)
    {
        ret = FALSE;
        return ret;
    }
    for (uCheckBit = E_MI_VIF_HDR_TYPE_VC; uCheckBit < E_MI_VIF_HDR_TYPE_MAX; uCheckBit <<= 1)
    {
        if (uCheckBit & eHDRType)
        {
            uBitCnt++;
        }
    }
    if (uBitCnt > 1)
    {
        ret = FALSE;
    }
    return ret;
}

MI_S32 MI_VIF_CHECK_GroupAttr(MI_VIF_GroupAttr_t *pstGroupAttr, MI_VIF_GROUP GroupId)
{
    MI_S32         s32Ret     = MI_SUCCESS;
    VifInputCap_t *stInputCap = &gp_stVifModRes->stDrvRes.stDrvInputRes[GroupId].stDrvInputCap;

    if (GroupId >= MI_VIF_GROUP_NUM_MAX)
    {
        DBG_ERR(346, "group %d, no support \n", GroupId);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
        return s32Ret;
    }
    if (pstGroupAttr->eIntfMode >= E_MI_VIF_MODE_MAX || !(stInputCap->intf_cap & (1 << pstGroupAttr->eIntfMode)))
    {
        DBG_ERR(353, "group %d, IntfMode %d invaild\n", GroupId, pstGroupAttr->eIntfMode);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }
    if (!_MI_VIF_CHECK_HdrTypeValid(pstGroupAttr->eHDRType))
    {
        DBG_ERR(359, "group %d, hdr %d invaild\n", GroupId, pstGroupAttr->eHDRType);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }
    if (pstGroupAttr->eHDRType != E_MI_VIF_HDR_TYPE_OFF && pstGroupAttr->eHDRFusionTpye >= E_MI_VIF_HDR_FUSION_TYPE_MAX)
    {
        DBG_ERR(359, "group %d, hdr fusion %d invaild\n", GroupId, pstGroupAttr->eHDRFusionTpye);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }
    if (pstGroupAttr->u32GroupStitchMask >> MI_VIF_GROUP_NUM_MAX)
    {
        DBG_ERR(359, "group %d, stitch mask 0x%x invaild\n", GroupId, pstGroupAttr->u32GroupStitchMask);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }
    if (_MI_VIF_CHECK_WorkModeValid(pstGroupAttr->eWorkMode))
    {
        DBG_ERR(365, "group %d, workmode %d invaild\n", GroupId, pstGroupAttr->eWorkMode);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }
    if (_MI_VIF_CHECK_ClkEdgeValid(pstGroupAttr->eClkEdge))
    {
        DBG_ERR(371, "group %d, ClkEdge %d invaild\n", GroupId, pstGroupAttr->eClkEdge);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }
    return s32Ret;
}

MI_S32 MI_VIF_CHECK_DestroyDevGroup(MI_VIF_GROUP GroupId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32DevId;

    if (GroupId >= MI_VIF_GROUP_NUM_MAX)
    {
        DBG_ERR(386, "group %d, check group support fail\n", GroupId);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
        return s32Ret;
    }
    for (u32DevId = 0; u32DevId < MI_VIF_DEV_NUM_PER_GROUP; u32DevId++)
    {
        MI_VIF_DEV            devId     = GroupId * MI_VIF_DEV_NUM_PER_GROUP + u32DevId;
        MI_VIF_IMPL_DevRes_t *pstDevRes = MI_VIF_DEV_RES(devId);

        if (pstDevRes->bEnable == TRUE)
        {
            DBG_ERR(397, "group %d, DevInGroup %d, still enable, need first disable all dev by MI_VIF_IMPL_DisableDev \n", GroupId, u32DevId);
            s32Ret = MI_ERR_VIF_FAILED_DEVNOTDISABLE;
            return s32Ret;
        }
    }
    return s32Ret;
}

MI_S32 MI_VIF_CHECK_DevAttr(MI_VIF_DEV devId, MI_VIF_DevAttr_t *pstDevAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (MI_VIF_CHECK_GroupCreateDevSupport(devId))
    {
        DBG_ERR(416, "dev %d check groupcreate devsupport fail\n", devId);
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
        return s32Ret;
    }
    if (!MI_VIF_PLATFORM_DevPixelSupport(pstDevAttr->eInputPixel))
    {
        DBG_ERR(423, "Dev %d, inputpixel %d not support\n", devId, pstDevAttr->eInputPixel);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }
    if (_MI_VIF_CHECK_RectValid(pstDevAttr->stInputRect.u16Width, pstDevAttr->stInputRect.u16Height))
    {
        DBG_ERR(429, "Dev %d, check input rect invalid\n", devId);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }
    if (_MI_VIF_CHECK_FieldValid(pstDevAttr->eField, pstDevAttr->eInputPixel))
    {
        DBG_ERR(435, "Dev %d, check Field invalid\n", devId);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }
    if (_MI_VIF_CHECK_HdnValid(pstDevAttr->bEnH2T1PMode, pstDevAttr->eInputPixel))
    {
        DBG_ERR(441, "Dev %d, check bEnH2T1PMode invalid\n", devId);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }
    return s32Ret;
}

MI_S32 MI_VIF_CHECK_EnableDev(MI_VIF_DEV devId)
{
    MI_S32                s32Ret = MI_SUCCESS;
    MI_VIF_IMPL_DevRes_t *pstDevRes;

    if (MI_VIF_CHECK_GroupCreateDevSupport(devId))
    {
        DBG_ERR(458, "dev %d check groupcreate devsupport fail\n", devId);
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
        return s32Ret;
    }
    pstDevRes = MI_VIF_DEV_RES(devId);
    if (!pstDevRes->bEnable)
    {
        if (_MI_VIF_CHECK_RectValid(pstDevRes->stDevAttr.stInputRect.u16Width, pstDevRes->stDevAttr.stInputRect.u16Height))
        {
            DBG_ERR(471, "dev%d DevAttr input width %d, height %d, invalid, need MI_VIF_SetDevAttr first\n", devId,
                    pstDevRes->stDevAttr.stInputRect.u16Width, pstDevRes->stDevAttr.stInputRect.u16Height);
            s32Ret = MI_ERR_VIF_INVALID_PARA;
        }
    }
    return s32Ret;
}

MI_S32 MI_VIF_CHECK_DisableDev(MI_VIF_DEV devId, MI_BOOL *pbHavePortEnable)
{
    MI_S32                  s32Ret  = MI_SUCCESS;
    MI_VIF_GROUP            groupId = MI_VIF_GROUP_OF(devId);
    MI_VIF_PORT             u8PortId;
    MI_VIF_IMPL_GroupRes_t *pstGroupRes;
    MI_VIF_IMPL_DevRes_t   *pstDevRes;

    if (MI_VIF_CHECK_GroupCreateDevSupport(devId))
    {
        DBG_ERR(494, "dev %d check groupcreate devsupport fail\n", devId);
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
        return s32Ret;
    }
    pstGroupRes = &gp_stVifModRes->stGroupRes[groupId];
    pstDevRes   = &pstGroupRes->stDevRes[MI_VIF_DEV_OF(devId)];
    if (!pstGroupRes->bEnable || !pstDevRes->bEnable)
    {
        DBG_WRN(503, "Group %d isEnable %d ,devId %d isEnable %d\n", groupId, pstGroupRes->bEnable, devId, pstDevRes->bEnable);
        s32Ret = E_MI_ERR_EXIST;
        return s32Ret;
    }
    for (u8PortId = 0; u8PortId < MI_VIF_PORT_NUM_MAX; u8PortId++)
    {
        MI_VIF_IMPL_PortRes_t *pstPortRes = &pstDevRes->stPortRes[u8PortId];

        if (pstPortRes->bEnable == TRUE)
        {
            *pbHavePortEnable = TRUE;
            break;
        }
    }
    return s32Ret;
}

MI_S32 MI_VIF_CHECK_EnableOutputPort(MI_VIF_DEV devId, MI_VIF_PORT PortId)
{
    MI_S32                  s32Ret  = MI_SUCCESS;
    MI_VIF_GROUP            groupId = MI_VIF_GROUP_OF(devId);
    MI_VIF_IMPL_GroupRes_t *pstGroupRes;
    MI_VIF_IMPL_DevRes_t   *pstDevRes;
    MI_VIF_IMPL_PortRes_t  *pstPortRes;

    if (MI_VIF_CHECK_GroupCreateDevPortSupport(devId, PortId))
    {
        DBG_ERR(533, "devId %d, PortId %d no support \n", devId, PortId);
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
        return s32Ret;
    }
    pstGroupRes = &gp_stVifModRes->stGroupRes[groupId];
    pstDevRes   = &pstGroupRes->stDevRes[MI_VIF_DEV_OF(devId)];
    pstPortRes  = &pstDevRes->stPortRes[PortId];
    if (!pstGroupRes->bEnable || !pstDevRes->bEnable)
    {
        DBG_ERR(544, "Group %d dev %d not enabled!\n", groupId, devId);
        s32Ret = MI_ERR_VIF_FAILED_DEVNOTENABLE;
        return s32Ret;
    }
    if (pstPortRes->stOrgOutputPortAttr.stDestSize.u16Width == 0 || pstPortRes->stOrgOutputPortAttr.stDestSize.u16Height == 0)
    {
        DBG_ERR(552, "Dev %d port %d not set output attr!\n", devId, PortId);
        s32Ret = MI_ERR_VIF_FAILED_NOTCONFIG;
        return s32Ret;
    }
    if (PortId == 1)
    {
        if (pstDevRes->stDevAttr.eField == E_MI_SYS_FIELDTYPE_BOTH)
        {
            DBG_ERR(561, "Dev%d Field is both, not support port1 out \n", devId);
            s32Ret = E_MI_VIF_ERR_INVALID_PORTID;
        }
    }
    return s32Ret;
}

static MI_BOOL _MI_VIF_CHECK_CompressValid(MI_SYS_CompressMode_e eCompressMode)
{
    MI_BOOL bSupport = TRUE;

    switch (eCompressMode)
    {
        case E_MI_SYS_COMPRESS_MODE_NONE:
        case E_MI_SYS_COMPRESS_MODE_TO_8BIT:
        case E_MI_SYS_COMPRESS_MODE_TO_6BIT:
        case E_MI_SYS_COMPRESS_MODE_SFBC0:
            break;
        default:
            DBG_ERR(596, "vif not support compress %d \n", eCompressMode);
            bSupport = FALSE;
            break;
    }
    return bSupport;
}

static MI_BOOL _MI_VIF_CHECK_CompressRelyOnPixel(MI_SYS_CompressMode_e eCompressMode, MI_SYS_PixelFormat_e eInputPixel,
                                                 MI_SYS_PixelFormat_e eOutputPixel)
{
    MI_BOOL          bSupport   = FALSE;
    MI_SYS_BayerId_e eMIBayerId = E_MI_SYS_PIXEL_BAYERID_MAX;

    if (eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_6BIT || eCompressMode == E_MI_SYS_COMPRESS_MODE_SFBC0)
    {
        if (eInputPixel == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY)
        {
            bSupport = TRUE;
        }
    }
    else if (eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT)
    {
        MI_SYS_DataPrecision_e eMIDataPrec = E_MI_SYS_DATA_PRECISION_MAX;

        if (MI_VIF_TRANS_PixelFormatToDataPrec(eOutputPixel, &eMIBayerId, &eMIDataPrec) == MI_SUCCESS)
        {
            if (eMIDataPrec == E_MI_SYS_DATA_PRECISION_10BPP || eMIDataPrec == E_MI_SYS_DATA_PRECISION_12BPP)
            {
                bSupport = TRUE;
            }
        }
    }
    else if (eCompressMode == E_MI_SYS_COMPRESS_MODE_NONE)
    {
        bSupport = TRUE;
    }
    return bSupport;
}

MI_S32 MI_VIF_CHECK_PortAttr(MI_VIF_DEV devId, MI_VIF_PORT u32PortId, MI_VIF_OutputPortAttr_t *pstAttr)
{
    MI_S32                s32Ret = MI_SUCCESS;
    MI_VIF_IMPL_DevRes_t *pstDevRes;
    MI_VIF_DevAttr_t     *pstDevCfgAttr;
    MI_SYS_WindowRect_t   stAfterHdnInputRect;
    VifOutputCap_t       *stOutputCap = &gp_stVifModRes->stDrvRes.stDrvOutputRes[0].stDrvOutputCap;

    CamOsMemset(&stAfterHdnInputRect, 0, sizeof(MI_SYS_WindowRect_t));
    if (MI_VIF_CHECK_GroupCreateDevPortSupport(devId, u32PortId))
    {
        DBG_ERR(647, "devId %d, PortId %d no support \n", devId, u32PortId);
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
        return s32Ret;
    }
    pstDevRes     = MI_VIF_DEV_RES(devId);
    pstDevCfgAttr = &pstDevRes->stDevAttr;
    if (!_MI_VIF_CHECK_CompressValid(pstAttr->eCompressMode))
    {
        DBG_ERR(657, "CompressMode %d not support\n", pstAttr->eCompressMode);
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
    }
    if (!MI_VIF_PLATFORM_OutputPortPixelSupport(u32PortId, pstAttr->ePixFormat))
    {
        DBG_ERR(663, "dev %d, port %d, outputpixel %d no support\n", devId, u32PortId, pstAttr->ePixFormat);
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
    }
    if (!_MI_VIF_CHECK_CompressRelyOnPixel(pstAttr->eCompressMode, pstDevCfgAttr->eInputPixel, pstAttr->ePixFormat))
    {
        DBG_ERR(670, "dev %d,port %d  CompressMode %d inputpixel %d outputpixel %d invaild\n", devId, u32PortId, pstAttr->eCompressMode,
                pstDevCfgAttr->eInputPixel, pstAttr->ePixFormat);
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
    }
    if (_MI_VIF_CHECK_FrameRateVaild(pstAttr->eFrameRate))
    {
        DBG_ERR(677, "devId %d PortId %d, FrameRate %d invaild\n", devId, u32PortId, pstAttr->eFrameRate);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }
    stAfterHdnInputRect.u16Width =
        pstDevCfgAttr->bEnH2T1PMode == TRUE ? pstDevCfgAttr->stInputRect.u16Width / 2 : pstDevCfgAttr->stInputRect.u16Width;
    stAfterHdnInputRect.u16Height = pstDevCfgAttr->stInputRect.u16Height;
    if (pstDevCfgAttr->eField == E_MI_SYS_FIELDTYPE_BOTH)
    {
        if (u32PortId == 0)
        {
            pstAttr->ePixFormat = pstDevCfgAttr->eInputPixel;
        }
        else
        {
            DBG_ERR(699, "Dev %d Field is both, not support port1 out \n", devId);
            s32Ret = MI_ERR_VIF_INVALID_PARA;
        }
    }
    if (MI_VIF_CHECK_IsYuv422(pstDevCfgAttr->eInputPixel) == TRUE && MI_VIF_CHECK_IsBayer(pstAttr->ePixFormat) == TRUE && !stOutputCap->bY2B)
    {
        DBG_ERR(708, "devId %d PortId %d not support Yuv2Bayer, inputpixel %d, outputpixel %d\n", devId, u32PortId, pstDevCfgAttr->eInputPixel,
                pstAttr->ePixFormat);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }
    if (_MI_VIF_CHECK_CapRectVaild(u32PortId, &pstAttr->stCapRect, &stAfterHdnInputRect))
    {
        DBG_ERR(718, "dev %d, port %d, check CapRect w/h %dx%d invalid\n", devId, u32PortId, pstAttr->stCapRect.u16Width,
                pstAttr->stCapRect.u16Height);
        s32Ret = MI_ERR_VIF_INVALID_PARA;
    }
    return s32Ret;
}

MI_S32 MI_VIF_CHECK_BufferListAvailable(MI_VIF_DEV u32DevId, MI_VIF_PORT u32PortId, MI_PHY *phyAddr)
{
    MI_U8                     u8SkipBufferCnt  = 0;
    MI_U8                     u8ValidBufferCnt = 0;
    MI_VIF_IMPL_DevRes_t     *pstDevRes        = MI_VIF_DEV_RES(u32DevId);
    MI_VIF_IMPL_PortRes_t    *pstPortRes       = &pstDevRes->stPortRes[u32PortId];
    MI_S32                    s32Ret           = MI_SUCCESS;
    MI_VIF_IMPL_BufferInfo_t *pstVifBufferInfo, *n;

    if (!CAM_OS_LIST_EMPTY(&pstPortRes->stBufferListHead))
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstVifBufferInfo, n, &pstPortRes->stBufferListHead, stBufferListNode)
        {
            if (pstVifBufferInfo)
            {
                if (pstVifBufferInfo->bSkipFrame != TRUE)
                {
                    u8ValidBufferCnt++;
                }
                else
                {
                    u8SkipBufferCnt++;
                }
            }
        }
    }
    if (u8SkipBufferCnt + u8ValidBufferCnt >= MI_VIF_CHECK_FIFO_SIZE)
    {
        MI_VIF_DEV_DBG(u32DevId, MI_VIF_DBG_DEV, 758, "dev:%d, port:%d, not queue addr, already max VIF_FIFO_SIZE %u \n", u32DevId, u32PortId,
                       u8SkipBufferCnt + u8ValidBufferCnt, MI_VIF_CHECK_FIFO_SIZE);
        s32Ret = MI_ERR_VIF_BUF_FULL;
        return s32Ret;
    }
    if (*phyAddr == 0)
    {
        if (u8SkipBufferCnt >= MI_VIF_CHECK_SKIP_MAX)
        {
            MI_VIF_DEV_DBG(u32DevId, MI_VIF_DBG_DEV, 771, "dev:%d, port:%d, not queue skip addr, SkipAddressCnt:%d \n", u32DevId, u32PortId,
                           u8SkipBufferCnt);
            s32Ret = MI_ERR_VIF_BUF_FULL;
            return s32Ret;
        }
        pstPortRes->u64Addr0Cnt++;
    }
    return s32Ret;
}

MI_S32 MI_VIF_CHECK_AllPortbEn(MI_VIF_DEV devId, MI_BOOL bEn, MI_BOOL *pbEnStatus)
{
    MI_U32 u32PortIndex;

    MI_VIF_CHECK_POINTER(787, pbEnStatus);
    *pbEnStatus = TRUE;
    for (u32PortIndex = 0; u32PortIndex < MI_VIF_PORT_NUM_MAX; u32PortIndex++)
    {
        MI_VIF_IMPL_PortRes_t *pstPortRes = &MI_VIF_DEV_RES(devId)->stPortRes[u32PortIndex];

        if (pstPortRes->bEnable != bEn)
        {
            *pbEnStatus = FALSE;
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_VIF_CHECK_OutputBuffInfo(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_VIF_IMPL_DevRes_t *pstDevRes)
{
    MI_S32 s32Ret = MI_SUCCESS;

    return s32Ret;
}

MI_BOOL MI_VIF_CHECK_CanUnmask(MI_VIF_IMPL_DevRes_t *pstDevRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_BOOL bCanUnmask         = TRUE;
    MI_U64  u64SideBandMsg     = 0;
    MI_U64  u64SideBandMsgType = 0;
    MI_U32  u32IspEnqueue      = 0;

    if (pstOutputTask->pastOutputPortBufInfo[0] && pstOutputTask->pastOutputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FRAME
        && pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.ePhylayoutType == REALTIME_FRAME_DATA)
    {
        g_miSysInternalApis.mi_sys_GetOutputPortSidebandMsg(pstDevRes->hMiDev, pstOutputTask->u16ChnId, 0, 0, &u64SideBandMsg);
        u64SideBandMsgType = u64SideBandMsg >> 60;
        if (u64SideBandMsgType == 4)
        {
            u32IspEnqueue = u64SideBandMsg & 0x1;
        }
        bCanUnmask = u32IspEnqueue;
    }
    return bCanUnmask;
}

MI_BOOL MI_VIF_CHECK_ParamChange(MI_VIF_IMPL_DevRes_t *pstDevRes)
{
    MI_BOOL         bChange      = FALSE;
    MI_U32          u32PortIndex = 0;
    VifOutputCap_t *stOutputCap  = &gp_stVifModRes->stDrvRes.stDrvOutputRes[0].stDrvOutputCap;

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_PORT_NUM_MAX; u32PortIndex++)
    {
        MI_VIF_IMPL_PortRes_t     *pstPortRes           = &pstDevRes->stPortRes[u32PortIndex];
        MI_VIF_OutputPortAttr_t   *pstOrgOutputPortAttr = &pstPortRes->stOrgOutputPortAttr;
        MI_VIF_OutputPortAttr_t   *pstOutputPortAttr    = &pstPortRes->stOutputPortAttr;
        MI_VIF_IMPL_PortCtlAttr_t *pstPortCtlAttr       = &gp_stVifModRes->pstModuleCtlAttr->stGroupCtlAttr[MI_VIF_GROUP_OF(pstDevRes->u8DevId)]
                                                         .stDevCtlAttr[MI_VIF_DEV_OF(pstDevRes->u8DevId)]
                                                         .stPortCtlAttr[u32PortIndex];

        if (pstPortRes->stBindSetting.u16BindMode != E_MI_SYS_BIND_TYPE_REALTIME && pstPortCtlAttr->u8CompressMode == 0xff
            && pstOrgOutputPortAttr->eCompressMode != pstOutputPortAttr->eCompressMode)
        {
            DBG_WRN(951, "Dev%d, port %d eCompressMode param change!!!\n", pstDevRes->u8DevId, u32PortIndex);
            bChange = TRUE;
            break;
        }
        if (pstOrgOutputPortAttr->ePixFormat != pstOutputPortAttr->ePixFormat)
        {
            DBG_WRN(959, "Dev%d, port %d pixelformat param change!!!\n", pstDevRes->u8DevId, u32PortIndex);
            bChange = TRUE;
            break;
        }
        if (pstOrgOutputPortAttr->stDestSize.u16Width != pstOutputPortAttr->stDestSize.u16Width
            || pstOrgOutputPortAttr->stDestSize.u16Height != pstOutputPortAttr->stDestSize.u16Height)
        {
            DBG_WRN(968, "Dev%d, port %d output destsize param change !!!\n", pstDevRes->u8DevId, u32PortIndex);
            bChange = TRUE;
            break;
        }
        if (stOutputCap->bCrop
            && (pstOrgOutputPortAttr->stCapRect.u16X != pstOutputPortAttr->stCapRect.u16X
                || pstOrgOutputPortAttr->stCapRect.u16Y != pstOutputPortAttr->stCapRect.u16Y
                || pstOrgOutputPortAttr->stCapRect.u16Width != pstOutputPortAttr->stCapRect.u16Width
                || pstOrgOutputPortAttr->stCapRect.u16Height != pstOutputPortAttr->stCapRect.u16Height))
        {
            DBG_WRN(980, "Dev%d, port %d output crop param change !!!\n", pstDevRes->u8DevId, u32PortIndex);
            bChange = TRUE;
            break;
        }
    }
    return bChange;
}

MI_S32 MI_VIF_CHECK_EnqueueInfo(MI_VIF_IMPL_DevRes_t *pstDevRes)
{
    MI_S32  s32Ret          = MI_SUCCESS;
    MI_BOOL bAllPortDisable = FALSE;

    if (!pstDevRes->bEnable)
    {
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 998, "dev %d enable %d \n", pstDevRes->u8DevId, pstDevRes->bEnable);
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
        return s32Ret;
    }
    MI_VIF_CHECK_AllPortbEn(pstDevRes->u8DevId, FALSE, &bAllPortDisable);
    if (bAllPortDisable == TRUE)
    {
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 1007, "dev %d all port disable \n", pstDevRes->u8DevId);
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
        return s32Ret;
    }
    if (MI_VIF_CHECK_ParamChange(pstDevRes) == TRUE)
    {
        MI_VIF_DEV_DBG(pstDevRes->u8DevId, MI_VIF_DBG_DEV, 1014, "dev %d output param change, drop\n", pstDevRes->u8DevId);
        s32Ret = MI_ERR_VIF_NOT_SUPPORT;
        return s32Ret;
    }
    return s32Ret;
}

MI_BOOL MI_VIF_CHECK_IsFrameMode(mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_BOOL bPortHaveFrameMode = FALSE;
    MI_U32  u32PortIndex;

    for (u32PortIndex = 0; u32PortIndex < MI_VIF_PORT_NUM_MAX; u32PortIndex++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex] && !pstOutputTask->bRewindOutputPortBuf[u32PortIndex])
        {
            if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
            {
                bPortHaveFrameMode = TRUE;
                break;
            }
            else if (pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->eBufType == E_MI_SYS_BUFDATA_FRAME
                     && pstOutputTask->pastOutputPortBufInfo[u32PortIndex]->stFrameData.ePhylayoutType == NORMAL_FRAME_DATA)
            {
                bPortHaveFrameMode = TRUE;
                break;
            }
        }
    }
    return bPortHaveFrameMode;
}

MI_S32 MI_VIF_CHECK_RealtimeBindCheck(MI_VIF_IMPL_DevRes_t *pstDevRes, MI_ModuleId_e eModId)
{
    MI_VIF_IMPL_ModRes_t *pstModRes        = gp_stVifModRes;
    MI_VIF_IMPL_DrvRes_t *pstDrvRes        = &pstModRes->stDrvRes;
    MI_U32                drvResIndex      = 0;
    MI_U32                realIspOutputCnt = 0;
    MI_U32                realSclOutputCnt = 0;
    MI_VIF_IMPL_ModRes_t *pstModuleRes     = gp_stVifModRes;

    if (eModId != E_MI_MODULE_ID_ISP && eModId != E_MI_MODULE_ID_SCL)
    {
        DBG_ERR(1061, "Unsupport realtime bind mod %d!!", eModId);
        return MI_VIF_FAIL;
    }
    for (drvResIndex = 0; drvResIndex < MI_VIF_DRV_OUTPUT_NUM; drvResIndex++)
    {
        if (pstDrvRes->stDrvOutputRes[drvResIndex].stDrvOutputCap.output_type == E_DRV_VIF_OUTPUT_TYPE_REAL_ISP)
        {
            realIspOutputCnt++;
        }
        else if (pstDrvRes->stDrvOutputRes[drvResIndex].stDrvOutputCap.output_type == E_DRV_VIF_OUTPUT_TYPE_REAL_SCL)
        {
            realSclOutputCnt++;
        }
    }
    if (eModId == E_MI_MODULE_ID_ISP)
    {
        if (realIspOutputCnt >= pstDevRes->u32ChnNum)
        {
            CamOsAtomicIncReturn(&pstModuleRes->u32RealtimeBindCnt);
            pstModuleRes->u32DevMultiMask |= 1 << pstDevRes->u8DevId;
            return MI_SUCCESS;
        }
    }
    else
    {
        if (realSclOutputCnt >= pstDevRes->u32ChnNum)
        {
            return MI_SUCCESS;
        }
    }
    return MI_VIF_FAIL;
}

MI_BOOL MI_VIF_CHECK_AllDevSuspend(void)
{
    MI_BOOL    bAllDevSupend = TRUE;
    MI_VIF_DEV devId         = 0;

    if (!gp_stVifModRes)
    {
        return FALSE;
    }
    for (devId = 0; devId < MI_VIF_DEV_NUM_MAX; devId++)
    {
        MI_VIF_IMPL_DevRes_t *pstDevRes = MI_VIF_DEV_RES(devId);

        if (pstDevRes->bEnable && !pstDevRes->bStrSuspend)
        {
            bAllDevSupend = FALSE;
        }
    }
    return bAllDevSupend;
}

MI_S32 MI_VIF_CHECK_AiIspEnable(MI_VIF_IMPL_DevRes_t *pstDevRes)
{
    u32                     u32GroupId  = MI_VIF_GROUP_OF(pstDevRes->u8DevId);
    MI_VIF_IMPL_GroupRes_t *pstGroupRes = &gp_stVifModRes->stGroupRes[u32GroupId];

    if ((pstGroupRes->stGroupAttr.stAiIspAttr.stVifAiBnrAttr.eAiSourceType == E_MI_VIF_AI_BNR_SOURCE_TYPE_LINEAR
         || pstGroupRes->stGroupAttr.stAiIspAttr.stVifAiBnrAttr.eAiSourceType == E_MI_VIF_AI_BNR_SOURCE_TYPE_HDR_FUSION
         || pstGroupRes->stGroupAttr.stAiIspAttr.stVifAiBnrAttr.eAiSourceType == E_MI_VIF_AI_BNR_SOURCE_TYPE_HDR_LONG)
        || pstGroupRes->stGroupAttr.stAiIspAttr.stVifAiHdrAttr.bAiHdrEn)
    {
        return TRUE;
    }
    return FALSE;
}

MI_BOOL MI_VIF_CHECK_PortNeedCfa(MI_VIF_IMPL_DevRes_t *pstDevRes, MI_VIF_IMPL_PortRes_t *pstPortRes)
{
    MI_BOOL need = FALSE;

    if (pstPortRes->stBindModeInfo.eModId == E_MI_MODULE_ID_ISP && pstDevRes->eIspExpectFormat >= E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE
        && pstDevRes->eIspExpectFormat < E_MI_SYS_PIXEL_FRAME_RGB_BAYER_NUM
        && pstPortRes->stOutputPortAttr.ePixFormat != pstDevRes->eIspExpectFormat)
    {
        need = TRUE;
    }
    return need;
}
