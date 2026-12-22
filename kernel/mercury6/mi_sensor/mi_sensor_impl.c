#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/uaccess.h>

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal.h"
#include "mi_sensor_datatype.h"
#include "mi_sensor_impl_datatype.h"
#include "mhal_sensorif_datatype.h"
#include "mi_print.h"
#include "mhal_sensorif.h"
#include "mi_sensor_impl.h"
#include "mi_sys_debug.h"

#define DBG_API_ENTER(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_API, line, "\033[1;36m>>>%s[%d] ", fmt, ##args)
#define DBG_API_EXIT_OK(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_API, line, "\033[1;36m<<<%s[%d] ", fmt, ##args)
#define DBG_API_EXIT_ERR(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_ERR, line, "\033[1;31m<<<%s[%d] ", fmt, ##args)

#define ExecFunc(line, _func_, _ret_)                                          \
    do                                                                         \
    {                                                                          \
        if ((_func_) != (_ret_))                                               \
            DBG_ERR(line, "[%s %d]exec function failed\n", __FUNCTION__, line); \
        else                                                                   \
            DBG_INFO(line, "(%s %d)exec function pass\n", __FUNCTION__, line); \
    } while (0)

#define MI_SENSOR_PAD_MAX  E_MHAL_SNR_PAD_ID_MAX
#define MI_SENSOR_PLANE_MAX 4

static MI_SENSOR_IMPL_PadInfo_t g_stSnrPadInfo[MI_SENSOR_PAD_MAX];
static MI_U8 g_u8SnrInitCnt;

static inline MHal_SNR_PAD_ID_e _MI_SENSOR_IMPL_TransSnrPadIdToMhal(MI_SNR_PADID eMiSnrPadId)
{
    MHal_SNR_PAD_ID_e eMhalSnrPadId;

    switch (eMiSnrPadId)
    {
        case 0:
            eMhalSnrPadId = E_MHAL_SNR_PAD_ID_0;
            break;
        case 1:
            eMhalSnrPadId = E_MHAL_SNR_PAD_ID_1;
            break;
        case 2:
            eMhalSnrPadId = E_MHAL_SNR_PAD_ID_2;
            break;
        case 3:
            eMhalSnrPadId = E_MHAL_SNR_PAD_ID_3;
            break;
        default:
            DBG_ERR(120, "SNR padid %d >= %d, use default set\n", eMiSnrPadId, MI_SENSOR_PAD_MAX);
            eMhalSnrPadId = E_MHAL_SNR_PAD_ID_MAX;
            break;
    }

    return eMhalSnrPadId;
}

static inline MI_SYS_BayerId_e _MI_SENSOR_IMPL_TransMhalPixelToBayerId(MHalPixelFormat_e eMhalPixelFormat)
{
    MI_SYS_BayerId_e eMiBayerId;

    switch (eMhalPixelFormat)
    {
        case E_MHAL_PIXEL_FRAME_RGB_BAYER_RG:
            eMiBayerId = E_MI_SYS_PIXEL_BAYERID_RG;
            break;
        case E_MHAL_PIXEL_FRAME_RGB_BAYER_GR:
            eMiBayerId = E_MI_SYS_PIXEL_BAYERID_GR;
            break;
        case E_MHAL_PIXEL_FRAME_RGB_BAYER_BG:
            eMiBayerId = E_MI_SYS_PIXEL_BAYERID_BG;
            break;
        case E_MHAL_PIXEL_FRAME_RGB_BAYER_GB:
            eMiBayerId = E_MI_SYS_PIXEL_BAYERID_GB;
            break;
        case E_MHAL_PIXEL_FRAME_RGBIR_R0:
            eMiBayerId = E_MI_SYS_PIXEL_RGBIR_R0;
            break;
        case E_MHAL_PIXEL_FRAME_RGBIR_G0:
            eMiBayerId = E_MI_SYS_PIXEL_RGBIR_G0;
            break;
        case E_MHAL_PIXEL_FRAME_RGBIR_B0:
            eMiBayerId = E_MI_SYS_PIXEL_RGBIR_B0;
            break;
        case E_MHAL_PIXEL_FRAME_RGBIR_G1:
            eMiBayerId = E_MI_SYS_PIXEL_RGBIR_G1;
            break;
        case E_MHAL_PIXEL_FRAME_RGBIR_G2:
            eMiBayerId = E_MI_SYS_PIXEL_RGBIR_G2;
            break;
        case E_MHAL_PIXEL_FRAME_RGBIR_I0:
            eMiBayerId = E_MI_SYS_PIXEL_RGBIR_I0;
            break;
        case E_MHAL_PIXEL_FRAME_RGBIR_G3:
            eMiBayerId = E_MI_SYS_PIXEL_RGBIR_G3;
            break;
        case E_MHAL_PIXEL_FRAME_RGBIR_I1:
            eMiBayerId = E_MI_SYS_PIXEL_RGBIR_I1;
            break;
        default:
            DBG_INFO(173, "SENSOR mhalPixelFormat %d err not bayer\n", eMhalPixelFormat);
            eMiBayerId = E_MI_SYS_PIXEL_BAYERID_MAX;
            break;
    }

    return eMiBayerId;
}

MI_S32 MI_SENSOR_IMPL_Enable(MI_SNR_PADID ePADId)
{
    MHal_SNR_PAD_ID_e eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = &g_stSnrPadInfo[eMhalSnrPadId];

    DBG_API_ENTER(187, "\nPadId %d\n", ePADId);
    if (eMhalSnrPadId >= MI_SENSOR_PAD_MAX)
        return MI_ERR_SNR_INVALID_PARA;
    mi_sys_RecodeTimeStamp(188, "MI_SENSOR_IMPL_Enable");

    if (MHal_SNR_SensorEnable(eMhalSnrPadId) != 0)
    {
        DBG_API_EXIT_ERR(198, "SENSOR pad %d enable fail\n", ePADId);
        return MI_ERR_SNR_FAIL;
    }

    mi_sys_RecodeTimeStamp(202, "MI_SENSOR_IMPL_Enable end");
    pstSnrPadInfo->bEnable = TRUE;

    DBG_API_EXIT_OK(204, "\n");

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_Disable(MI_SNR_PADID ePADId)
{
    MHal_SNR_PAD_ID_e eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;

    DBG_API_ENTER(213, "\nPadId %d\n", ePADId);

    if (eMhalSnrPadId >= MI_SENSOR_PAD_MAX)
    {
        DBG_ERR(217, "Parameters of the cross,PadId %d >= PadIdMax %d\n", eMhalSnrPadId, MI_SENSOR_PAD_MAX);
        return MI_ERR_SNR_FAIL;
    }

    pstSnrPadInfo = &g_stSnrPadInfo[eMhalSnrPadId];

    if (pstSnrPadInfo->bEnable == TRUE)
    {
        if (MHal_SNR_SensorDisable(eMhalSnrPadId) != 0)
        {
            DBG_API_EXIT_ERR(226, "SENSOR pad %d disable fail\n", ePADId);
            return MI_ERR_SNR_FAIL;
        }
        pstSnrPadInfo->bEnable = FALSE;
    }
    else
    {
        DBG_API_EXIT_ERR(233, "PadId %d, not enable\n", eMhalSnrPadId);
    }

    DBG_API_EXIT_OK(236, "\n");

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_GetPadInfo(MI_SNR_PADID ePADId, MI_SNR_PADInfo_t *pstPadInfo)
{
    MHal_SNR_PAD_ID_e eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = &g_stSnrPadInfo[eMhalSnrPadId];
    MHal_SNR_Info_t stSnrPadInfo;

    memset(&stSnrPadInfo, 0, sizeof(MHal_SNR_Info_t));

    DBG_API_ENTER(248, "\nPadId %d\n", eMhalSnrPadId);

    if (eMhalSnrPadId >= MI_SENSOR_PAD_MAX)
        return MI_ERR_SNR_INVALID_PARA;

    if (pstPadInfo == NULL)
    {
        DBG_ERR(250, "NULL pointer!!!\n");
        return MI_ERR_SNR_INVALID_NULL_PTR;
    }

    if (MHal_SNR_GetInfo(eMhalSnrPadId, &stSnrPadInfo) != 0)
    {
        DBG_API_EXIT_ERR(254, "SENSOR pad %d GetPadInfo fail\n", eMhalSnrPadId);
        return MI_ERR_SNR_FAIL;
    }

    pstPadInfo->eHDRMode = (MI_SNR_HDRType_e)stSnrPadInfo.eHDRMode;
    pstPadInfo->eIntfMode = (MI_SNR_IntfMode_e)stSnrPadInfo.eIntfMode;
    memcpy(&pstPadInfo->unIntfAttr, &stSnrPadInfo.stIntfAttr, sizeof(MI_SNR_IntfAttr_u));
    pstPadInfo->u32PlaneCount = stSnrPadInfo.u32PlaneCount;
    pstPadInfo->bEarlyInit = stSnrPadInfo.bEarlyInit;

    memcpy(&pstSnrPadInfo->stPadInfo, pstPadInfo, sizeof(MI_SNR_PADInfo_t));

    DBG_API_EXIT_OK(265, "\npad %d, hdrmode %d, intfmode %d, planecount %d, bEarlyInit %d\n", eMhalSnrPadId,
                    pstPadInfo->eHDRMode, pstPadInfo->eIntfMode, pstPadInfo->u32PlaneCount, pstPadInfo->bEarlyInit);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_GetPlaneInfo(MI_SNR_PADID ePADId, MI_U32 u32PlaneID, MI_SNR_PlaneInfo_t *pstPlaneInfo)
{
    MHal_SNR_PAD_ID_e eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);
    MI_SENSOR_IMPL_PlaneInfo_t *pstMIPlaneInfo = NULL;
    MHal_SNR_PlaneInfo_t stSnrPlaneInfo;

    memset(&stSnrPlaneInfo, 0, sizeof(MHal_SNR_PlaneInfo_t));

    DBG_API_ENTER(278, "\nPadId %d, planeid %d \n", eMhalSnrPadId, u32PlaneID);

    if (pstPlaneInfo == NULL)
    {
        DBG_ERR(280, "NULL pointer!!!\n");
        return MI_ERR_SNR_INVALID_NULL_PTR;
    }

    if (u32PlaneID >= MI_SENSOR_PLANE_MAX || eMhalSnrPadId >= MI_SENSOR_PAD_MAX)
    {
        DBG_ERR(284, "Parameters of the cross,Planeid:PlaneidMax (%d:%d),PadId:PadIdMax(%d:%d)\n", u32PlaneID,
                MI_SENSOR_PLANE_MAX, eMhalSnrPadId, MI_SENSOR_PAD_MAX);
        return MI_ERR_SNR_FAIL;
    }

    pstMIPlaneInfo = &g_stSnrPadInfo[eMhalSnrPadId].stPlane[u32PlaneID];

    if (MHal_SNR_GetPlaneInfo(eMhalSnrPadId, u32PlaneID, &stSnrPlaneInfo) != 0)
    {
        DBG_API_EXIT_ERR(293, "SNR pad %d planeid %d GetPlaneInfo fail\n", eMhalSnrPadId, u32PlaneID);
        return MI_ERR_SNR_FAIL;
    }

    pstPlaneInfo->eBayerId = _MI_SENSOR_IMPL_TransMhalPixelToBayerId(stSnrPlaneInfo.ePixFormat);
    pstPlaneInfo->ePixPrecision = (MI_SYS_DataPrecision_e)stSnrPlaneInfo.ePixPrecision;
    memcpy(pstPlaneInfo->s8SensorName, stSnrPlaneInfo.strSensorStreamName, sizeof(pstPlaneInfo->s8SensorName));
    pstPlaneInfo->u32PlaneID = stSnrPlaneInfo.u32PlaneID;
    pstPlaneInfo->eHdrSrc = (MI_SNR_HDRSrc_e)stSnrPlaneInfo.eHDRSrc;
    pstPlaneInfo->stCapRect.u16X = stSnrPlaneInfo.stCapRect.u16X;
    pstPlaneInfo->stCapRect.u16Y = stSnrPlaneInfo.stCapRect.u16Y;
    pstPlaneInfo->stCapRect.u16Width = stSnrPlaneInfo.stCapRect.u16Width;
    pstPlaneInfo->stCapRect.u16Height = stSnrPlaneInfo.stCapRect.u16Height;
    pstPlaneInfo->u32ShutterUs = stSnrPlaneInfo.u32ShutterUs;
    pstPlaneInfo->u32SensorGainX1024 = stSnrPlaneInfo.u32SensorGainX1024;
    pstPlaneInfo->u32CompGain = stSnrPlaneInfo.u32CompGain;
    pstPlaneInfo->ePixel = (MI_SYS_PixelFormat_e)stSnrPlaneInfo.ePixFormat;

    memcpy(&pstMIPlaneInfo->stPlaneInfo, pstPlaneInfo, sizeof(MI_SNR_PlaneInfo_t));

    DBG_API_EXIT_OK(309,
                    "\npad %d, plane %d, bayerid %d, pixprec %d, sensorname %s, planeid %d,HDRsrc %d, caprect(%d,%d,%d,%d), shutter %d, Gain %d, CompGain %d\n",
                    eMhalSnrPadId, u32PlaneID, pstPlaneInfo->eBayerId, pstPlaneInfo->ePixPrecision, pstPlaneInfo->s8SensorName,
                    pstPlaneInfo->u32PlaneID, pstPlaneInfo->eHdrSrc, pstPlaneInfo->stCapRect.u16X, pstPlaneInfo->stCapRect.u16Y,
                    pstPlaneInfo->stCapRect.u16Width, pstPlaneInfo->stCapRect.u16Height, pstPlaneInfo->u32ShutterUs,
                    pstPlaneInfo->u32SensorGainX1024, pstPlaneInfo->u32CompGain);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_GetFps(MI_SNR_PADID ePADId, MI_U32 *pFps)
{
    MHal_SNR_PAD_ID_e eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = &g_stSnrPadInfo[eMhalSnrPadId];
    MI_U32 u32Fps = 0;

    DBG_API_ENTER(325, "\nPadId %d\n", ePADId);

    if (eMhalSnrPadId >= MI_SENSOR_PAD_MAX)
        return MI_ERR_SNR_INVALID_PARA;

    if (pFps == NULL)
    {
        DBG_ERR(327, "NULL pointer!!!\n");
        return MI_ERR_SNR_INVALID_NULL_PTR;
    }

    if (MHal_SNR_GetFPS(eMhalSnrPadId, &u32Fps) != 0)
    {
        DBG_API_EXIT_ERR(331, "SNR pad %d GetFps fail\n", eMhalSnrPadId);
        return MI_ERR_SNR_FAIL;
    }

    *pFps = u32Fps;
    pstSnrPadInfo->u32Fps = u32Fps;

    DBG_API_EXIT_OK(338, "\nPad %d, getfps %d\n", ePADId, u32Fps);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_SetFps(MI_SNR_PADID ePADId, MI_U32 u32Fps)
{
    MHal_SNR_PAD_ID_e eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = &g_stSnrPadInfo[eMhalSnrPadId];

    DBG_API_ENTER(347, "\nPadId %d, fps %d\n", ePADId, u32Fps);

    if (eMhalSnrPadId >= MI_SENSOR_PAD_MAX)
        return MI_ERR_SNR_INVALID_PARA;

    if (MHal_SNR_SetFPS(eMhalSnrPadId, u32Fps) != 0)
    {
        DBG_API_EXIT_ERR(351, "SNR pad %d SetFps fail\n", eMhalSnrPadId);
        return MI_ERR_SNR_FAIL;
    }

    pstSnrPadInfo->u32Fps = u32Fps;

    DBG_API_EXIT_OK(356, "\n");

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_GetAnadecSrcType(MI_SNR_PADID ePADId, MI_U32 u32PlaneID, MI_SNR_Anadec_SrcAttr_t *pstSrcAttr)
{
    MHal_SNR_PAD_ID_e eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);
    MI_SENSOR_IMPL_PlaneInfo_t *pstMIPlaneInfo = NULL;
    MHal_SNR_Anadec_SrcAttr_t stBT656SrcAttr;

    memset(&stBT656SrcAttr, 0, sizeof(MHal_SNR_Anadec_SrcAttr_t));

    DBG_API_ENTER(368, "\nPadId %d,PlaneId %d\n", ePADId, u32PlaneID);

    if (pstSrcAttr == NULL)
    {
        DBG_ERR(370, "NULL pointer!!!\n");
        return MI_ERR_SNR_INVALID_NULL_PTR;
    }

    if (u32PlaneID >= MI_SENSOR_PLANE_MAX || eMhalSnrPadId >= MI_SENSOR_PAD_MAX)
    {
        DBG_ERR(374, "Parameters of the cross,Planeid:PlaneidMax (%d:%d),PadId:PadIdMax(%d:%d)\n", u32PlaneID,
                MI_SENSOR_PLANE_MAX, eMhalSnrPadId, MI_SENSOR_PAD_MAX);
        return MI_ERR_SNR_FAIL;
    }

    pstMIPlaneInfo = &g_stSnrPadInfo[eMhalSnrPadId].stPlane[u32PlaneID];

    if (MHal_SNR_GetAnadecSrcAttr(eMhalSnrPadId, u32PlaneID, &stBT656SrcAttr) != 0)
    {
        DBG_API_EXIT_ERR(383, "SNR pad %d plane %d GetBt656SrcType fail\n", eMhalSnrPadId, u32PlaneID);
        return MI_ERR_SNR_FAIL;
    }

    pstSrcAttr->eStatus = (MI_SNR_Anadec_Status_e)stBT656SrcAttr.eStatus;
    pstSrcAttr->eTransferMode = (MI_SNR_Anadec_TransferMode_e)stBT656SrcAttr.eTransferMode;
    pstSrcAttr->eFormat = (MI_SNR_Anadec_Format_e)stBT656SrcAttr.eFormat;
    pstSrcAttr->stRes.u16Width = stBT656SrcAttr.u32width;
    pstSrcAttr->stRes.u16Height = stBT656SrcAttr.u32height;
    pstSrcAttr->u32Fps = stBT656SrcAttr.u32Fps;

    pstMIPlaneInfo->stBT656SrcAttr = *pstSrcAttr;

    DBG_API_EXIT_OK(396, "\nPad %d, Plane %d, status %d Transformat %d, format %d, res(%dx%d), fps %d %d\n", ePADId, u32PlaneID,
                    pstSrcAttr->eStatus, pstSrcAttr->eTransferMode, pstSrcAttr->eFormat, pstSrcAttr->stRes.u16Width,
                    pstSrcAttr->stRes.u16Height, pstSrcAttr->u32Fps);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_SetAnadecSrcType(MI_SNR_PADID ePADId, MI_U32 u32PlaneID, MI_SNR_Anadec_SrcAttr_t *pstSrcAttr)
{
    MHal_SNR_PAD_ID_e eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);
    MI_SENSOR_IMPL_PlaneInfo_t *pstMIPlaneInfo = NULL;
    MHal_SNR_Anadec_SrcAttr_t stBT656SrcAttr;

    memset(&stBT656SrcAttr, 0, sizeof(MHal_SNR_Anadec_SrcAttr_t));

    if (pstSrcAttr == NULL)
    {
        DBG_ERR(409, "NULL pointer!!!\n");
        return MI_ERR_SNR_INVALID_NULL_PTR;
    }

    DBG_API_ENTER(411, "\nPad %d, Plane %d, status %d Transformat %d, format %d, res(%dx%d), fps %d\n", ePADId, u32PlaneID,
                  pstSrcAttr->eStatus, pstSrcAttr->eTransferMode, pstSrcAttr->eFormat, pstSrcAttr->stRes.u16Width,
                  pstSrcAttr->stRes.u16Height, pstSrcAttr->u32Fps);

    if (u32PlaneID >= MI_SENSOR_PLANE_MAX || eMhalSnrPadId >= MI_SENSOR_PAD_MAX)
    {
        DBG_ERR(417, "Parameters of the cross,Planeid:PlaneidMax (%d:%d),PadId:PadIdMax(%d:%d)\n", u32PlaneID,
                MI_SENSOR_PLANE_MAX, eMhalSnrPadId, MI_SENSOR_PAD_MAX);
        return MI_ERR_SNR_FAIL;
    }

    pstMIPlaneInfo = &g_stSnrPadInfo[eMhalSnrPadId].stPlane[u32PlaneID];

    stBT656SrcAttr.eStatus = (MHal_SNR_Anadec_Status_e)pstSrcAttr->eStatus;
    stBT656SrcAttr.eTransferMode = (MHal_SNR_Anadec_TransferMode_e)pstSrcAttr->eTransferMode;
    stBT656SrcAttr.eFormat = (MHal_SNR_Anadec_Format_e)pstSrcAttr->eFormat;
    stBT656SrcAttr.u32width = pstSrcAttr->stRes.u16Width;
    stBT656SrcAttr.u32height = pstSrcAttr->stRes.u16Height;
    stBT656SrcAttr.u32Fps = pstSrcAttr->u32Fps;

    if (MHal_SNR_SetAnadecSrcAttr(eMhalSnrPadId, u32PlaneID, &stBT656SrcAttr) != 0)
    {
        DBG_API_EXIT_ERR(432, "SNR pad %d plane %d GetBt656SrcType fail\n", eMhalSnrPadId, u32PlaneID);
        return MI_ERR_SNR_FAIL;
    }

    pstMIPlaneInfo->stBT656SrcAttr = *pstSrcAttr;

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_QueryResCount(MI_SNR_PADID ePADId, MI_U32 *pResCount)
{
    MHal_SNR_PAD_ID_e eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = &g_stSnrPadInfo[eMhalSnrPadId];
    MI_U32 u32ResCount = 0;

    DBG_API_ENTER(447, "\nPadId %d\n", ePADId);

    if (eMhalSnrPadId >= MI_SENSOR_PAD_MAX)
        return MI_ERR_SNR_INVALID_PARA;

    if (pResCount == NULL)
    {
        DBG_ERR(449, "NULL pointer!!!\n");
        return MI_ERR_SNR_INVALID_NULL_PTR;
    }

    if (MHal_SNR_QueryResCount(eMhalSnrPadId, &u32ResCount) != 0)
    {
        DBG_API_EXIT_ERR(452, "SNR pad %d query res count fail\n", eMhalSnrPadId);
        return MI_ERR_SNR_FAIL;
    }

    *pResCount = u32ResCount;
    pstSnrPadInfo->u32ResCount = u32ResCount;

    DBG_API_EXIT_OK(459, "\nPad %d, ResCount %d\n", ePADId, u32ResCount);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_GetRes(MI_SNR_PADID ePADId, MI_U8 u8ResIdx, MI_SNR_Res_t *pstRes)
{
    MHal_SNR_PAD_ID_e eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);
    MHal_SNR_Res_t stSnrRes;

    memset(&stSnrRes, 0, sizeof(MHal_SNR_Res_t));

    DBG_API_ENTER(469, "\nPadId %d, ResIndex %d\n", ePADId, u8ResIdx);

    if (pstRes == NULL)
    {
        DBG_ERR(471, "NULL pointer!!!\n");
        return MI_ERR_SNR_INVALID_NULL_PTR;
    }

    if (MHal_SNR_GetRes(eMhalSnrPadId, u8ResIdx, &stSnrRes) != 0)
    {
        DBG_API_EXIT_ERR(475, "SNR pad %d residx %d, getRes fail\n", eMhalSnrPadId, u8ResIdx);
        return MI_ERR_SNR_FAIL;
    }

    pstRes->stCropRect.u16X = stSnrRes.crop_start_x;
    pstRes->stCropRect.u16Y = stSnrRes.crop_start_y;
    pstRes->stCropRect.u16Width = stSnrRes.width;
    pstRes->stCropRect.u16Height = stSnrRes.height;
    pstRes->stOutputSize.u16Width = stSnrRes.nOutputWidth;
    pstRes->stOutputSize.u16Height = stSnrRes.nOutputHeight;
    pstRes->u32MaxFps = stSnrRes.max_fps;
    pstRes->u32MinFps = stSnrRes.min_fps;
    memcpy(pstRes->strResDesc, stSnrRes.strResDesc, sizeof(pstRes->strResDesc));

    DBG_API_EXIT_OK(489,
                    "\nPad %d, ResIndex %d, ResCrop(%d,%d,%d,%d), ResOutputsize(%d,%d), maxfps %d, minfps %d, ResDec %s\n",
                    ePADId, u8ResIdx, pstRes->stCropRect.u16X, pstRes->stCropRect.u16Y, pstRes->stCropRect.u16Width,
                    pstRes->stCropRect.u16Height, pstRes->stOutputSize.u16Width, pstRes->stOutputSize.u16Height,
                    pstRes->u32MaxFps, pstRes->u32MinFps, pstRes->strResDesc);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_GetCurRes(MI_SNR_PADID ePADId, MI_U8 *pu8CurResIdx, MI_SNR_Res_t *pstCurRes)
{
    MHal_SNR_PAD_ID_e eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = &g_stSnrPadInfo[eMhalSnrPadId];
    MI_U8 u8CurResIndx = 0;
    MHal_SNR_Res_t stSnrCurRes;

    memset(&stSnrCurRes, 0, sizeof(MHal_SNR_Res_t));

    DBG_API_ENTER(504, "\nPadId %d\n", ePADId);

    if (eMhalSnrPadId >= MI_SENSOR_PAD_MAX)
        return MI_ERR_SNR_INVALID_PARA;

    if (pstCurRes == NULL)
    {
        DBG_ERR(506, "NULL pointer!!!\n");
        return MI_ERR_SNR_INVALID_NULL_PTR;
    }

    if (MHal_SNR_GetCurRes(eMhalSnrPadId, &u8CurResIndx, &stSnrCurRes) != 0)
    {
        DBG_API_EXIT_ERR(510, "SNR pad %d GetCurRes fail\n", eMhalSnrPadId);
        return MI_ERR_SNR_FAIL;
    }

    *pu8CurResIdx = u8CurResIndx;
    pstCurRes->stCropRect.u16X = stSnrCurRes.crop_start_x;
    pstCurRes->stCropRect.u16Y = stSnrCurRes.crop_start_y;
    pstCurRes->stCropRect.u16Width = stSnrCurRes.width;
    pstCurRes->stCropRect.u16Height = stSnrCurRes.height;
    pstCurRes->stOutputSize.u16Width = stSnrCurRes.nOutputWidth;
    pstCurRes->stOutputSize.u16Height = stSnrCurRes.nOutputHeight;
    pstCurRes->u32MaxFps = stSnrCurRes.max_fps;
    pstCurRes->u32MinFps = stSnrCurRes.min_fps;
    memcpy(pstCurRes->strResDesc, stSnrCurRes.strResDesc, sizeof(pstCurRes->strResDesc));

    pstSnrPadInfo->u8CurResIndex = u8CurResIndx;
    pstSnrPadInfo->stCurRes = *pstCurRes;

    DBG_API_EXIT_OK(528,
                    "\nPad %d, CurResIndex %d, CurResCrop(%d,%d,%d,%d), CurResOutputsize(%d,%d), maxfps %d, minfps %d, ResDec %s\n",
                    ePADId, u8CurResIndx, pstCurRes->stCropRect.u16X, pstCurRes->stCropRect.u16Y,
                    pstCurRes->stCropRect.u16Width, pstCurRes->stCropRect.u16Height, pstCurRes->stOutputSize.u16Width,
                    pstCurRes->stOutputSize.u16Height, pstCurRes->u32MaxFps, pstCurRes->u32MinFps, pstCurRes->strResDesc);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_SetRes(MI_SNR_PADID ePADId, MI_U8 u8ResIdx)
{
    MHal_SNR_PAD_ID_e eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = &g_stSnrPadInfo[eMhalSnrPadId];

    DBG_API_ENTER(542, "\nPadId %d, ResIndex %d\n", ePADId, u8ResIdx);

    if (eMhalSnrPadId >= MI_SENSOR_PAD_MAX)
        return MI_ERR_SNR_INVALID_PARA;

    if (MHal_SNR_SetRes(eMhalSnrPadId, u8ResIdx) != 0)
    {
        DBG_API_EXIT_ERR(546, "SNR pad %d index %d setRes fail\n", eMhalSnrPadId, u8ResIdx);
        return MI_ERR_SNR_FAIL;
    }

    pstSnrPadInfo->u8SetResIndex = u8ResIdx;

    DBG_API_EXIT_OK(551, "\n");

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_SetOrien(MI_SNR_PADID ePADId, MI_BOOL bMirror, MI_BOOL bFlip)
{
    MHal_SNR_PAD_ID_e eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = &g_stSnrPadInfo[eMhalSnrPadId];

    DBG_API_ENTER(560, "\nPadId %d, bMirror %d, bFlip %d\n", ePADId, bMirror, bFlip);

    if (eMhalSnrPadId >= MI_SENSOR_PAD_MAX)
        return MI_ERR_SNR_INVALID_PARA;

    if (MHal_SNR_SetOrien(eMhalSnrPadId, bMirror, bFlip) != 0)
    {
        DBG_API_EXIT_ERR(564, "SNR pad %d mirror %d, flip %d, setorien fail\n", eMhalSnrPadId, bMirror, bFlip);
        return MI_ERR_SNR_FAIL;
    }

    pstSnrPadInfo->bMirror = bMirror;
    pstSnrPadInfo->bFlip = bFlip;

    DBG_API_EXIT_OK(571, "\n");

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_GetOrien(MI_SNR_PADID ePADId, MI_BOOL *pbMirror, MI_BOOL *pbFlip)
{
    MHal_SNR_PAD_ID_e eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = &g_stSnrPadInfo[eMhalSnrPadId];
    MI_BOOL bMirror = FALSE;
    MI_BOOL bFlip = FALSE;

    DBG_API_ENTER(583, "\nPadId %d\n", eMhalSnrPadId);

    if (eMhalSnrPadId >= MI_SENSOR_PAD_MAX)
        return MI_ERR_SNR_INVALID_PARA;

    if (pbMirror == NULL)
    {
        DBG_ERR(585, "NULL pointer!!!\n");
        return MI_ERR_SNR_INVALID_NULL_PTR;
    }
    if (pbFlip == NULL)
    {
        DBG_ERR(586, "NULL pointer!!!\n");
        return MI_ERR_SNR_INVALID_NULL_PTR;
    }

    if (MHal_SNR_GetOrien(eMhalSnrPadId, &bMirror, &bFlip) != 0)
    {
        DBG_API_EXIT_ERR(590, "SNR pad %d getorien fail\n", eMhalSnrPadId);
        return MI_ERR_SNR_FAIL;
    }

    *pbMirror = bMirror;
    *pbFlip = bFlip;
    pstSnrPadInfo->bMirror = bMirror;
    pstSnrPadInfo->bFlip = bFlip;

    DBG_API_EXIT_OK(599, "\npad %d, bmirror %d, bFlip %d\n", eMhalSnrPadId, bMirror, bFlip);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_SetPlaneMode(MI_SNR_PADID ePADId, MI_BOOL bEnable)
{
    MHal_SNR_PAD_ID_e eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = &g_stSnrPadInfo[eMhalSnrPadId];

    DBG_API_ENTER(609, "\nPadId %d, enable %d\n", eMhalSnrPadId, bEnable);

    if (eMhalSnrPadId >= MI_SENSOR_PAD_MAX)
        return MI_ERR_SNR_INVALID_PARA;

    if (MHal_SNR_SetPlaneMode(eMhalSnrPadId, bEnable) != 0)
    {
        DBG_API_EXIT_ERR(613, "SNR pad %d benable %d, setplanemode faile\n", eMhalSnrPadId, bEnable);
        return MI_ERR_SNR_FAIL;
    }

    pstSnrPadInfo->bPlaneMode = bEnable;

    DBG_API_EXIT_OK(619, "\n");

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_GetPlaneMode(MI_SNR_PADID ePADId, MI_BOOL *pbEnable)
{
    MHal_SNR_PAD_ID_e eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;

    DBG_API_ENTER(629, "\nPadId %d\n", eMhalSnrPadId);

    if (eMhalSnrPadId >= MI_SENSOR_PAD_MAX)
    {
        DBG_ERR(633, "Parameters of the cross,PadId %d >= PadIdMax %d\n", eMhalSnrPadId, MI_SENSOR_PAD_MAX);
        return MI_ERR_SNR_FAIL;
    }

    pstSnrPadInfo = &g_stSnrPadInfo[eMhalSnrPadId];

    if (pbEnable == NULL)
    {
        DBG_ERR(638, "NULL pointer!!!\n");
        return MI_ERR_SNR_INVALID_NULL_PTR;
    }

    *pbEnable = pstSnrPadInfo->bPlaneMode;

    DBG_API_EXIT_OK(641, "\npadid %d, get planemode %d\n", *pbEnable);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_CustFunction(MI_SNR_PADID ePADId, MI_U32 u32CmdId, MI_U32 u32DataSize, void *pCustData, MI_SNR_CUST_DIR_e eDir)
{
    MHal_SNR_PAD_ID_e eMhalSnrPadId = _MI_SENSOR_IMPL_TransSnrPadIdToMhal(ePADId);
    void *pDriverData = NULL;
    MI_S32 s32Ret = MI_SUCCESS;

    if (pCustData == NULL)
    {
        DBG_ERR(654, "NULL pointer!!!\n");
        return MI_ERR_SNR_INVALID_NULL_PTR;
    }

    DBG_API_ENTER(656, "\nPadid %d, cmdid %d, paramsize %d, dir %d \n", ePADId, u32CmdId, u32DataSize, eDir);

    if (eDir > E_MI_SNR_CUSTDATA_MAX)
    {
        s32Ret = MI_ERR_SNR_INVALID_PARA;
        DBG_ERR(661, "edir %d, parame err > max %d \n", eDir, E_MI_SNR_CUSTDATA_MAX);
    }

    pDriverData = CamOsMemAlloc(u32DataSize);
    if (!pDriverData)
    {
        DBG_ERR(666, "alloc %d fail\n", u32DataSize);
        return MI_ERR_SNR_NOMEM;
    }
    if (copy_from_user(pDriverData, pCustData, u32DataSize))
    {
        DBG_ERR(667, "copy %d from user fail\n", u32DataSize);
        s32Ret = MI_ERR_SNR_FAIL;
        goto EXIT;
    }

    if (MHal_SNR_CustFunction(eMhalSnrPadId, u32CmdId, pDriverData) != 0)
    {
        DBG_ERR(669, "pad %d cmdid %d fail\n", ePADId, u32CmdId);
        s32Ret = MI_ERR_SNR_FAIL;
        goto EXIT;
    }

    if (eDir == E_MI_SNR_CUSTDATA_TO_USER && copy_to_user(pCustData, pDriverData, u32DataSize))
    {
        DBG_ERR(673, "copy %d to user fail\n", u32DataSize);
        s32Ret = MI_ERR_SNR_FAIL;
    }

EXIT:
    CamOsMemRelease(pDriverData);

    return s32Ret;
}

static MI_SYS_DRV_HANDLE gp_ghSnrSYShandle = NULL;

static MI_S32 _MI_SENSOR_IMPL_ProcOnDumpPadAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SNR_PADID eSnrPadId = 0;
    MI_U32 u32Fps = 0;
    MI_U32 u32ResCount = 0;
    MI_U8 u8ResIndex = 0;
    MI_BOOL bMirror = FALSE;
    MI_BOOL bFlip = FALSE;
    MI_SNR_PADInfo_t stSnrPadInfo;
    MI_SNR_Res_t stRes;
    MI_SNR_Res_t stCurRes;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;

    MI_SYS_BUG_ON(706, handle.OnPrintOut == NULL);
    memset(&stSnrPadInfo, 0, sizeof(MI_SNR_PADInfo_t));
    memset(&stRes, 0, sizeof(MI_SNR_Res_t));
    memset(&stCurRes, 0, sizeof(MI_SNR_Res_t));

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump Pad info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%11s%9s%9s%7s%5s%8s%10s%9s%10s\n", "PadId", "PlaneMode", "bEnable", "bmirror", "bflip", "fps",
                      "ResCnt", "intfmode", "hdrmode", "planecnt");

    for (eSnrPadId = 0; eSnrPadId < MI_SENSOR_PAD_MAX; eSnrPadId++)
    {
        pstSnrPadInfo = &g_stSnrPadInfo[eSnrPadId];
        if (pstSnrPadInfo->bEnable == TRUE)
        {
            MI_SENSOR_IMPL_GetPadInfo(eSnrPadId, &stSnrPadInfo);
            MI_SENSOR_IMPL_GetFps(eSnrPadId, &u32Fps);
            MI_SENSOR_IMPL_QueryResCount(eSnrPadId, &u32ResCount);
            MI_SENSOR_IMPL_GetOrien(eSnrPadId, &bMirror, &bFlip);

            handle.OnPrintOut(handle, "%7d", eSnrPadId);
            handle.OnPrintOut(handle, "%11d", pstSnrPadInfo->bPlaneMode);
            handle.OnPrintOut(handle, "%9d", pstSnrPadInfo->bEnable);
            handle.OnPrintOut(handle, "%9d", pstSnrPadInfo->bMirror);
            handle.OnPrintOut(handle, "%7d", pstSnrPadInfo->bFlip);
            handle.OnPrintOut(handle, "%5d", pstSnrPadInfo->u32Fps);
            handle.OnPrintOut(handle, "%8d", pstSnrPadInfo->u32ResCount);
            handle.OnPrintOut(handle, "%10s",
                              pstSnrPadInfo->stPadInfo.eIntfMode == E_MI_SNR_MODE_BT656              ? "BT656"
                              : pstSnrPadInfo->stPadInfo.eIntfMode == E_MI_SNR_MODE_DIGITAL_CAMERA     ? "DIG_CAM"
                              : pstSnrPadInfo->stPadInfo.eIntfMode == E_MI_SNR_MODE_BT1120_STANDARD    ? "BT1120_ST"
                              : pstSnrPadInfo->stPadInfo.eIntfMode == E_MI_SNR_MODE_BT1120_INTERLEAVED ? "BT1120_INTE"
                              : pstSnrPadInfo->stPadInfo.eIntfMode == E_MI_SNR_MODE_MIPI               ? "MIPI"
                              : pstSnrPadInfo->stPadInfo.eIntfMode == E_MI_SNR_MODE_MAX                ? "MAX"
                                                                                                        : "ERROR");
            handle.OnPrintOut(handle, "%9d", pstSnrPadInfo->stPadInfo.eHDRMode);
            handle.OnPrintOut(handle, "%10d\n", pstSnrPadInfo->stPadInfo.u32PlaneCount);

            if (pstSnrPadInfo->stPadInfo.eIntfMode == E_MI_SNR_MODE_MIPI)
            {
                handle.OnPrintOut(handle, "%15s%11s%9s%11s%11s%9s%11s%11s%10s\n", "MipiAttr", "HdrHwMode", "DataFmt", "HdrVchNum",
                                  "HsyncMode", "LaneNum", "LPackType0", "LPackType1", "samDelay");
                handle.OnPrintOut(handle, "%26d", pstSnrPadInfo->stPadInfo.unIntfAttr.stMipiAttr.eHdrHWmode);
                handle.OnPrintOut(handle, "%9d", pstSnrPadInfo->stPadInfo.unIntfAttr.stMipiAttr.u32DataFormat);
                handle.OnPrintOut(handle, "%11d", pstSnrPadInfo->stPadInfo.unIntfAttr.stMipiAttr.u32Hdr_Virchn_num);
                handle.OnPrintOut(handle, "%11d", pstSnrPadInfo->stPadInfo.unIntfAttr.stMipiAttr.u32HsyncMode);
                handle.OnPrintOut(handle, "%9d", pstSnrPadInfo->stPadInfo.unIntfAttr.stMipiAttr.u32LaneNum);
                handle.OnPrintOut(handle, "%11d", pstSnrPadInfo->stPadInfo.unIntfAttr.stMipiAttr.u32Long_packet_type[0]);
                handle.OnPrintOut(handle, "%11d", pstSnrPadInfo->stPadInfo.unIntfAttr.stMipiAttr.u32Long_packet_type[1]);
                handle.OnPrintOut(handle, "%10d\n", pstSnrPadInfo->stPadInfo.unIntfAttr.stMipiAttr.u32Sampling_delay);
            }
            else if (pstSnrPadInfo->stPadInfo.eIntfMode == E_MI_SNR_MODE_BT656)
            {
                handle.OnPrintOut(handle, "%16s%9s%9s%10s%6s%7s%6s%8s%8s%9s\n", "BT656Attr", "BitSwap", "ClkEdge", "Multinum", "HPol",
                                  "PcPol", "VPol", "HDelay", "VDelay", "PcDelay");
                handle.OnPrintOut(handle, "%25d", pstSnrPadInfo->stPadInfo.unIntfAttr.stBt656Attr.eBitSwap);
                handle.OnPrintOut(handle, "%9d", pstSnrPadInfo->stPadInfo.unIntfAttr.stBt656Attr.eClkEdge);
                handle.OnPrintOut(handle, "%10d", pstSnrPadInfo->stPadInfo.unIntfAttr.stBt656Attr.u32Multiplex_num);
                handle.OnPrintOut(handle, "%6d", pstSnrPadInfo->stPadInfo.unIntfAttr.stBt656Attr.stSyncAttr.eHsyncPolarity);
                handle.OnPrintOut(handle, "%7d", pstSnrPadInfo->stPadInfo.unIntfAttr.stBt656Attr.stSyncAttr.ePclkPolarity);
                handle.OnPrintOut(handle, "%6d", pstSnrPadInfo->stPadInfo.unIntfAttr.stBt656Attr.stSyncAttr.eVsyncPolarity);
                handle.OnPrintOut(handle, "%8d", pstSnrPadInfo->stPadInfo.unIntfAttr.stBt656Attr.stSyncAttr.HsyncDelay);
                handle.OnPrintOut(handle, "%8d", pstSnrPadInfo->stPadInfo.unIntfAttr.stBt656Attr.stSyncAttr.VsyncDelay);
                handle.OnPrintOut(handle, "%9d\n", pstSnrPadInfo->stPadInfo.unIntfAttr.stBt656Attr.stSyncAttr.PclkDelay);
            }
            else
            {
                handle.OnPrintOut(handle, "%19s%6s%7s%6s%8s%8s%9s\n", "ParallelAttr", "HPol", "PcPol", "VPol", "HDelay", "VDelay",
                                  "PcDelay");
                handle.OnPrintOut(handle, "%25d", pstSnrPadInfo->stPadInfo.unIntfAttr.stParallelAttr.stSyncAttr.eHsyncPolarity);
                handle.OnPrintOut(handle, "%7d", pstSnrPadInfo->stPadInfo.unIntfAttr.stParallelAttr.stSyncAttr.ePclkPolarity);
                handle.OnPrintOut(handle, "%6d", pstSnrPadInfo->stPadInfo.unIntfAttr.stParallelAttr.stSyncAttr.eVsyncPolarity);
                handle.OnPrintOut(handle, "%8d", pstSnrPadInfo->stPadInfo.unIntfAttr.stParallelAttr.stSyncAttr.HsyncDelay);
                handle.OnPrintOut(handle, "%8d", pstSnrPadInfo->stPadInfo.unIntfAttr.stParallelAttr.stSyncAttr.VsyncDelay);
                handle.OnPrintOut(handle, "%9d\n", pstSnrPadInfo->stPadInfo.unIntfAttr.stParallelAttr.stSyncAttr.PclkDelay);
            }

            handle.OnPrintOut(handle, "%10s%18s%7s%7s%7s%7s%6s%6s%8s%8s\n", "Res", "strResDesc", "CropX", "CropY", "CropW", "CropH",
                              "OutW", "OutH", "MaxFps", "MinFps");
            for (u8ResIndex = 0; u8ResIndex < u32ResCount; u8ResIndex++)
            {
                MI_SENSOR_IMPL_GetRes(eSnrPadId, u8ResIndex, &stRes);
                handle.OnPrintOut(handle, "%28s", stRes.strResDesc);
                handle.OnPrintOut(handle, "%7d", stRes.stCropRect.u16X);
                handle.OnPrintOut(handle, "%7d", stRes.stCropRect.u16Y);
                handle.OnPrintOut(handle, "%7d", stRes.stCropRect.u16Width);
                handle.OnPrintOut(handle, "%7d", stRes.stCropRect.u16Height);
                handle.OnPrintOut(handle, "%6d", stRes.stOutputSize.u16Width);
                handle.OnPrintOut(handle, "%6d", stRes.stOutputSize.u16Height);
                handle.OnPrintOut(handle, "%8d", stRes.u32MaxFps);
                handle.OnPrintOut(handle, "%8d\n", stRes.u32MinFps);
            }

            MI_SENSOR_IMPL_GetCurRes(eSnrPadId, &u8ResIndex, &stCurRes);
            handle.OnPrintOut(handle, "%10s%18s", "Cur", stCurRes.strResDesc);
            handle.OnPrintOut(handle, "%7d", stCurRes.stCropRect.u16X);
            handle.OnPrintOut(handle, "%7d", stCurRes.stCropRect.u16Y);
            handle.OnPrintOut(handle, "%7d", stCurRes.stCropRect.u16Width);
            handle.OnPrintOut(handle, "%7d", stCurRes.stCropRect.u16Height);
            handle.OnPrintOut(handle, "%6d", stCurRes.stOutputSize.u16Width);
            handle.OnPrintOut(handle, "%6d", stCurRes.stOutputSize.u16Height);
            handle.OnPrintOut(handle, "%8d", stCurRes.u32MaxFps);
            handle.OnPrintOut(handle, "%8d\n", stCurRes.u32MinFps);
        }
    }

    handle.OnPrintOut(handle, "-------------------------- End dump Pad  info --------------------------------\n");

    return s32Ret;
}

static MI_S32 _MI_SENSOR_IMPL_ProcOnDumpPlaneAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_SNR_PADID eSnrPadId = 0;
    MI_U32 u32PlaneId = 0;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;
    MI_SNR_PlaneInfo_t stPlaneInfo;

    MI_SYS_BUG_ON(830, handle.OnPrintOut == NULL);

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump plane info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%9s%20s%9s%10s%9s%7s%7s%7s%7s\n", "Padid", "Planeid", "SnrName", "BayerId", "ePixPrec", "eHdrSrc",
                      "CropX", "CropY", "CropW", "CropH");

    for (eSnrPadId = 0; eSnrPadId < MI_SENSOR_PAD_MAX; eSnrPadId++)
    {
        pstSnrPadInfo = &g_stSnrPadInfo[eSnrPadId];
        if (pstSnrPadInfo->bEnable == TRUE)
        {
            for (u32PlaneId = 0; u32PlaneId < 3; u32PlaneId++)
            {
                memset(&stPlaneInfo, 0, sizeof(MI_SNR_PlaneInfo_t));
                MI_SENSOR_IMPL_GetPlaneInfo(eSnrPadId, u32PlaneId, &stPlaneInfo);

                handle.OnPrintOut(handle, "%7d", eSnrPadId);
                handle.OnPrintOut(handle, "%9d", stPlaneInfo.u32PlaneID);
                handle.OnPrintOut(handle, "%20s", stPlaneInfo.s8SensorName);
                handle.OnPrintOut(handle, "%9s",
                                  stPlaneInfo.eBayerId == E_MI_SYS_PIXEL_BAYERID_RG ? "RG"
                                  : stPlaneInfo.eBayerId == E_MI_SYS_PIXEL_BAYERID_GR ? "GR"
                                  : stPlaneInfo.eBayerId == E_MI_SYS_PIXEL_BAYERID_BG ? "BG"
                                  : stPlaneInfo.eBayerId == E_MI_SYS_PIXEL_BAYERID_GB ? "GB"
                                  : stPlaneInfo.eBayerId == E_MI_SYS_PIXEL_RGBIR_R0 ? "R0"
                                  : stPlaneInfo.eBayerId == E_MI_SYS_PIXEL_RGBIR_G0 ? "G0"
                                  : stPlaneInfo.eBayerId == E_MI_SYS_PIXEL_RGBIR_B0 ? "B0"
                                  : stPlaneInfo.eBayerId == E_MI_SYS_PIXEL_RGBIR_G1 ? "G1"
                                  : stPlaneInfo.eBayerId == E_MI_SYS_PIXEL_RGBIR_G2 ? "G2"
                                  : stPlaneInfo.eBayerId == E_MI_SYS_PIXEL_RGBIR_I0 ? "I0"
                                  : stPlaneInfo.eBayerId == E_MI_SYS_PIXEL_RGBIR_G3 ? "G3"
                                  : stPlaneInfo.eBayerId == E_MI_SYS_PIXEL_RGBIR_I1 ? "I1"
                                  : stPlaneInfo.eBayerId == E_MI_SYS_PIXEL_BAYERID_MAX ? "MAX"
                                                                                       : "ERROR");
                handle.OnPrintOut(handle, "%10s",
                                  stPlaneInfo.ePixPrecision == E_MI_SYS_DATA_PRECISION_8BPP ? "8BPP"
                                  : stPlaneInfo.ePixPrecision == E_MI_SYS_DATA_PRECISION_10BPP ? "10BPP"
                                  : stPlaneInfo.ePixPrecision == E_MI_SYS_DATA_PRECISION_12BPP ? "12BPP"
                                  : stPlaneInfo.ePixPrecision == E_MI_SYS_DATA_PRECISION_14BPP ? "14BPP"
                                  : stPlaneInfo.ePixPrecision == E_MI_SYS_DATA_PRECISION_16BPP ? "16BPP"
                                  : stPlaneInfo.ePixPrecision == E_MI_SYS_DATA_PRECISION_MAX ? "MAX"
                                                                                             : "ERROR");
                handle.OnPrintOut(handle, "%9d", stPlaneInfo.eHdrSrc);
                handle.OnPrintOut(handle, "%7d", stPlaneInfo.stCapRect.u16X);
                handle.OnPrintOut(handle, "%7d", stPlaneInfo.stCapRect.u16Y);
                handle.OnPrintOut(handle, "%7d", stPlaneInfo.stCapRect.u16Width);
                handle.OnPrintOut(handle, "%7d\n", stPlaneInfo.stCapRect.u16Height);
            }
        }
    }

    return s32Ret;
}

static inline MI_S32 _MI_SENSOR_IMPL_ProcOnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_SYS_BUG_ON(876, handle.OnPrintOut == NULL);
    handle.OnPrintOut(handle, "\r\n setmirrorflip      [PadId, bMirror, bFlip];\n");
    handle.OnPrintOut(handle, "\r\n setfps             [Padid, fps];\n");

    return s32Ret;
}

static MI_S32 _MI_SENSOR_IMPL_ProcSetMirrorFlip(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SNR_PADID eSnrPadId = 0;
    MI_U32 bMirror = 0;
    MI_U32 bFlip = 0;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;
    MI_BOOL bRedMirror = FALSE;
    MI_BOOL bRedFlip = FALSE;

    eSnrPadId = CamOsStrtoul((const char *)argv[1], NULL, 10);
    bMirror = CamOsStrtoul((const char *)argv[2], NULL, 10);
    bFlip = CamOsStrtoul((const char *)argv[3], NULL, 10);

    if (eSnrPadId >= MI_SENSOR_PAD_MAX)
    {
        handle.OnPrintOut(handle, "not support Padid %d\n", eSnrPadId);
        return MI_ERR_SNR_NOT_SUPPORT;
    }

    pstSnrPadInfo = &g_stSnrPadInfo[eSnrPadId];

    if (pstSnrPadInfo->bEnable == FALSE)
    {
        handle.OnPrintOut(handle, "eSnrPadId %d, not enable\n", eSnrPadId);
        return MI_ERR_SNR_INVALID_DEVID;
    }

    s32Ret = MHal_SNR_SetOrien(eSnrPadId, bMirror, bFlip);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(916, "Dev %d, Set Mirror %d, Flip %d, Fail\n");
    }

    s32Ret = MHal_SNR_GetOrien(eSnrPadId, &bRedMirror, &bRedFlip);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(921, "Dev %d. getMirror Fail \n", eSnrPadId);
    }

    pstSnrPadInfo->bMirror = bRedMirror;
    pstSnrPadInfo->bFlip = bRedFlip;

    return MI_SUCCESS;
}

static MI_S32 _MI_SENSOR_IMPL_ProcSetFps(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SNR_PADID eSnrPadId = 0;
    MI_U32 u32Fps = 0;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;

    eSnrPadId = CamOsStrtoul((const char *)argv[1], NULL, 10);
    u32Fps = CamOsStrtoul((const char *)argv[2], NULL, 10);

    if (eSnrPadId >= MI_SENSOR_PAD_MAX)
    {
        handle.OnPrintOut(handle, "not support Padid %d\n", eSnrPadId);
        return MI_ERR_SNR_NOT_SUPPORT;
    }

    pstSnrPadInfo = &g_stSnrPadInfo[eSnrPadId];

    if (pstSnrPadInfo->bEnable == FALSE)
    {
        handle.OnPrintOut(handle, "eSnrPadId %d, not enable\n", eSnrPadId);
        return MI_ERR_SNR_INVALID_DEVID;
    }

    s32Ret = MI_SENSOR_IMPL_SetFps(eSnrPadId, u32Fps);
    if (s32Ret != MI_SUCCESS)
    {
        handle.OnPrintOut(handle, "eSnrPadId %d, setfps %d fail\n", eSnrPadId, u32Fps);
        return MI_ERR_SNR_FAIL;
    }

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_Init(void)
{
    mi_sys_ModuleDevProcfsOps_t pstModuleProcfsOps;
    mi_sys_ModuleDevInfo_t stModInfo;

    mi_sys_RecodeTimeStamp(973, "MI_SENSOR_IMPL_Init");
    if (g_u8SnrInitCnt++ > 0)
    {
        DBG_WRN(976, "SNR have init \n");
        return MI_SUCCESS;
    }

    memset(&stModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    stModInfo.eModuleId = E_MI_MODULE_ID_SNR;
    stModInfo.u32DevId = 0;
    stModInfo.u32DevInputPortNum = 0;
    stModInfo.u32DevOutputPortNum = 1;
    stModInfo.u32DevChnNum = 1;
    stModInfo.u32DevPassNum = 1;

    pstModuleProcfsOps.OnDumpInputPortAttr = NULL;
    pstModuleProcfsOps.OnDumpOutPortAttr = NULL;
    pstModuleProcfsOps.OnDumpDevAttr = _MI_SENSOR_IMPL_ProcOnDumpPadAttr;
    pstModuleProcfsOps.OnDumpChannelAttr = _MI_SENSOR_IMPL_ProcOnDumpPlaneAttr;
    pstModuleProcfsOps.OnHelp = _MI_SENSOR_IMPL_ProcOnHelp;

    {
        extern struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
        extern struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *proc_dir_entry);

        gp_ghSnrSYShandle = mi_sys_RegisterDev(&stModInfo, NULL, &pstModuleProcfsOps, MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
    }

    mi_sys_RegistCommand((MI_U8 *)"setmirrorflip", 3, _MI_SENSOR_IMPL_ProcSetMirrorFlip, gp_ghSnrSYShandle);
    mi_sys_RegistCommand((MI_U8 *)"setfps", 2, _MI_SENSOR_IMPL_ProcSetFps, gp_ghSnrSYShandle);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_IMPL_DeInit(void)
{
    MI_SNR_PADID eSnrPadId = 0;
    MI_SENSOR_IMPL_PadInfo_t *pstSnrPadInfo = NULL;

    if (g_u8SnrInitCnt == 0)
    {
        DBG_ERR(1027, "-------------------MI_SENSOR already DeInit, return ok !-----------------------\n");
        return MI_SUCCESS;
    }

    g_u8SnrInitCnt--;
    if (g_u8SnrInitCnt != 0)
    {
        DBG_WRN(1033, "have another bin connect MI_SENSOR not Deinit\n");
        return MI_SUCCESS;
    }

    for (eSnrPadId = 0; eSnrPadId < MI_SENSOR_PAD_MAX; eSnrPadId++)
    {
        pstSnrPadInfo = &g_stSnrPadInfo[eSnrPadId];
        if (pstSnrPadInfo->bEnable == TRUE)
        {
            DBG_WRN(1042, "snr padid %d, force disable\n", eSnrPadId);
            MI_SENSOR_IMPL_Disable(eSnrPadId);
            pstSnrPadInfo->bEnable = FALSE;
        }
    }

    mi_sys_UnRegisterDev(gp_ghSnrSYShandle);
    gp_ghSnrSYShandle = NULL;

    memset(g_stSnrPadInfo, 0, sizeof(g_stSnrPadInfo));

    return MI_SUCCESS;
}
