#include "cam_os_wrapper.h"
#include "../pub/drv_sensor_if.h"
#include "../../../../include/common/mhal_common.h"
#include "../../../../include/sensorif/mhal_sensorif_datatype.h"
#include "../inc/sensorif_log.h"
#include "../inc/sensorif_earlyinit.h"
#include "../../../vif/drv/inc/drv_vif.h"

u32 DrvVif_GetDevIDBySNRPadID(u32 nSNRPadID);
s32 DrvVif_Dev2GroupID(u8 nDevID, u8 *pGroupID);

MS_S32 MHal_SNR_GetInfo(MHal_SNR_PAD_ID_e eSNRPADId, MHal_SNR_Info_t *pstSnrInfo)
{
    u32 fps = 0;
    u32 cur_idx = 0;
    SensorInfo_t tInfo;
    SensorCamRes_t res;

    memset(&tInfo, 0, sizeof(tInfo));
    memset(&res, 0, sizeof(res));

    if (eSNRPADId > E_MHAL_SNR_PAD_ID_3)
        return -1;

    if (DrvSensorGetInfo(eSNRPADId, &tInfo) != 0)
        return -1;

    if (DrvSensorGetFPS(eSNRPADId, &fps) != 0)
        return -1;

    if (DrvSensorGetCurRes(eSNRPADId, &cur_idx, &res) != 0)
        return -1;

    switch (tInfo.eIfBusType)
    {
    case SENSOR_SENIF_BUS_PARL:
        pstSnrInfo->eIntfMode = E_MHAL_VIF_MODE_DIGITAL_CAMERA;
        pstSnrInfo->stIntfAttr.MHal_SNR_AttrParallel.tSyncAttr.eVsyncPolarity = tInfo.eVsyncPol;
        pstSnrInfo->stIntfAttr.MHal_SNR_AttrParallel.tSyncAttr.eHsyncPolarity = tInfo.eHsyncPol;
        pstSnrInfo->stIntfAttr.MHal_SNR_AttrParallel.tSyncAttr.ePclkPolarity = tInfo.ePclkPol;
        break;
    case SENSOR_SENIF_BUS_MIPI:
        pstSnrInfo->eIntfMode = E_MHAL_VIF_MODE_MIPI;
        switch (tInfo.eHDRSupport)
        {
        case SENSOR_HDR_MODE_NONE:
            pstSnrInfo->stIntfAttr.MHal_SNR_MipiAttr_t.mipi_hdr_mode = MHAL_SNR_HDR_HW_MODE_NONE;
            break;
        case SENSOR_HDR_MODE_SONY_DOL:
            pstSnrInfo->stIntfAttr.MHal_SNR_MipiAttr_t.mipi_hdr_mode = MHAL_SNR_HDR_HW_MODE_SONY_DOL;
            break;
        case SENSOR_HDR_MODE_DCG:
            pstSnrInfo->stIntfAttr.MHal_SNR_MipiAttr_t.mipi_hdr_mode = MHAL_SNR_HDR_HW_MODE_DCG;
            break;
        case SENSOR_HDR_MODE_EMBEDDED_RAW8:
            pstSnrInfo->stIntfAttr.MHal_SNR_MipiAttr_t.mipi_hdr_mode = MHAL_SNR_HDR_HW_MODE_EMBEDDED_RAW8;
            break;
        case SENSOR_HDR_MODE_EMBEDDED_RAW10:
            pstSnrInfo->stIntfAttr.MHal_SNR_MipiAttr_t.mipi_hdr_mode = MHAL_SNR_HDR_HW_MODE_EMBEDDED_RAW10;
            break;
        case SENSOR_HDR_MODE_EMBEDDED_RAW12:
            pstSnrInfo->stIntfAttr.MHal_SNR_MipiAttr_t.mipi_hdr_mode = MHAL_SNR_HDR_HW_MODE_EMBEDDED_RAW12;
            break;
        case SENSOR_HDR_MODE_EMBEDDED_RAW16:
            pstSnrInfo->stIntfAttr.MHal_SNR_MipiAttr_t.mipi_hdr_mode = MHAL_SNR_HDR_HW_MODE_EMBEDDED_RAW16;
            break;
        case SENSOR_HDR_MODE_EMBEDDED_RAW14:
            pstSnrInfo->stIntfAttr.MHal_SNR_MipiAttr_t.mipi_hdr_mode = MHAL_SNR_HDR_HW_MODE_EMBEDDED_RAW14;
            break;
        default:
            break;
        }
        break;
    case SENSOR_SENIF_BUS_BT601:
    case SENSOR_SENIF_BUS_BT656:
    case SENSOR_SENIF_BUS_BT1120:
        if (tInfo.eIfBusType == SENSOR_SENIF_BUS_BT1120)
            pstSnrInfo->eIntfMode = E_MHAL_VIF_MODE_BT1120_STANDARD;
        else
            pstSnrInfo->eIntfMode = E_MHAL_VIF_MODE_BT656;
        pstSnrInfo->stIntfAttr.MHal_SNR_AttrBt656.eClkEdge = tInfo.uIfAttr.attr_bt656.bt656_clkedge;
        break;
    default:
        pstSnrInfo->eIntfMode = E_MHAL_VIF_MODE_MAX;
        break;
    }

    switch (tInfo.eHDRSupport)
    {
    case SENSOR_HDR_MODE_NONE:
        pstSnrInfo->eHDRMode = E_MHAL_HDR_TYPE_OFF;
        break;
    case SENSOR_HDR_MODE_SONY_DOL:
        pstSnrInfo->eHDRMode = E_MHAL_HDR_TYPE_DOL;
        break;
    case SENSOR_HDR_MODE_DCG:
        pstSnrInfo->eHDRMode = E_MHAL_HDR_TYPE_VC;
        break;
    case SENSOR_HDR_MODE_EMBEDDED_RAW8:
    case SENSOR_HDR_MODE_EMBEDDED_RAW10:
    case SENSOR_HDR_MODE_EMBEDDED_RAW12:
    case SENSOR_HDR_MODE_EMBEDDED_RAW14:
    case SENSOR_HDR_MODE_EMBEDDED_RAW16:
        pstSnrInfo->eHDRMode = E_MHAL_HDR_TYPE_EMBEDDED;
        break;
    case SENSOR_HDR_MODE_LI:
        pstSnrInfo->eHDRMode = E_MHAL_HDR_TYPE_LI;
        break;
    default:
        pstSnrInfo->eHDRMode = E_MHAL_HDR_TYPE_MAX;
        break;
    }

    pstSnrInfo->u32PlaneCount = tInfo.nPlaneCount;
    pstSnrInfo->bEarlyInit = DrvSensorIsEarlyInitEnabled(eSNRPADId) ? 1 : 0;

    pstSnrInfo->stActiveRect.u16X = res.crop_start_x;
    pstSnrInfo->stActiveRect.u16Y = res.crop_start_y;
    pstSnrInfo->stActiveRect.u16Width = res.width;
    pstSnrInfo->stActiveRect.u16Height = res.height;
    pstSnrInfo->u32FrameActiveLine = res.height;
    pstSnrInfo->u32FrameRate = (fps < 1000) ? fps * 1000 : fps;

    return 0;
}
EXPORT_SYMBOL(MHal_SNR_GetInfo);

MS_S32 MHal_SNR_GetPlaneInfo(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 u32PlaneID, MHal_SNR_PlaneInfo_t *pstSnrPlaneInfo)
{
    SensorPlaneInfo_t tPlaneInfo;

    if (eSNRPADId > E_MHAL_SNR_PAD_ID_3)
        return -1;

    if (DrvSensorGetPlaneInfo(eSNRPADId, u32PlaneID, &tPlaneInfo) != 0)
        return -1;

    pstSnrPlaneInfo->u32PlaneID = 0;
    pstSnrPlaneInfo->stCapRect.u16Height = tPlaneInfo.nHeight;
    pstSnrPlaneInfo->stCapRect.u16Width = tPlaneInfo.nWidth;
    pstSnrPlaneInfo->stCapRect.u16X = tPlaneInfo.nCropStartX;
    pstSnrPlaneInfo->stCapRect.u16Y = tPlaneInfo.nCropStartY;
    pstSnrPlaneInfo->eHDRSrc = tPlaneInfo.nVCNum;
    strcpy(pstSnrPlaneInfo->strSensorStreamName, tPlaneInfo.aModelID);
    pstSnrPlaneInfo->u32ShutterUs = tPlaneInfo.u32ShutterUs;
    pstSnrPlaneInfo->u32SensorGainX1024 = tPlaneInfo.u32SensorGainX1024;
    pstSnrPlaneInfo->u32CompGain = tPlaneInfo.u32CompGain;

    switch (tPlaneInfo.eDataPrec)
    {
    case SENSOR_FMT_RGB_BAYER8:
        pstSnrPlaneInfo->ePixPrecision = E_MHAL_DATA_PRECISION_8BPP;
        break;
    case SENSOR_FMT_RGB_BAYER10:
        pstSnrPlaneInfo->ePixPrecision = E_MHAL_DATA_PRECISION_10BPP;
        break;
    case SENSOR_FMT_RGB_BAYER12:
        pstSnrPlaneInfo->ePixPrecision = E_MHAL_DATA_PRECISION_12BPP;
        break;
    case SENSOR_FMT_RGB_BAYER16:
        pstSnrPlaneInfo->ePixPrecision = E_MHAL_DATA_PRECISION_16BPP;
        break;
    case SENSOR_FMT_RGB_BAYER14:
        pstSnrPlaneInfo->ePixPrecision = E_MHAL_DATA_PRECISION_14BPP;
        break;
    default:
        break;
    }

    if (tPlaneInfo.u8RgbOrYuv == 1)
    {
        switch (tPlaneInfo.eRGBIRID)
        {
        case SENSOR_RGBIR_R0:
            pstSnrPlaneInfo->ePixFormat = E_MHAL_PIXEL_FRAME_RGBIR_R0;
            break;
        case SENSOR_RGBIR_G0:
            pstSnrPlaneInfo->ePixFormat = E_MHAL_PIXEL_FRAME_RGBIR_G0;
            break;
        case SENSOR_RGBIR_B0:
            pstSnrPlaneInfo->ePixFormat = E_MHAL_PIXEL_FRAME_RGBIR_B0;
            break;
        case SENSOR_RGBIR_G1:
            pstSnrPlaneInfo->ePixFormat = E_MHAL_PIXEL_FRAME_RGBIR_G1;
            break;
        case SENSOR_RGBIR_G2:
            pstSnrPlaneInfo->ePixFormat = E_MHAL_PIXEL_FRAME_RGBIR_G2;
            break;
        case SENSOR_RGBIR_I0:
            pstSnrPlaneInfo->ePixFormat = E_MHAL_PIXEL_FRAME_RGBIR_I0;
            break;
        case SENSOR_RGBIR_G3:
            pstSnrPlaneInfo->ePixFormat = E_MHAL_PIXEL_FRAME_RGBIR_G3;
            break;
        case SENSOR_RGBIR_I1:
            pstSnrPlaneInfo->ePixFormat = E_MHAL_PIXEL_FRAME_RGBIR_I1;
            break;
        case SENSOR_RGBIR_NONE:
            switch (tPlaneInfo.eBayerID)
            {
            case SENSOR_BAYER_RG:
                pstSnrPlaneInfo->ePixFormat = E_MHAL_PIXEL_FRAME_RGB_BAYER_RG;
                break;
            case SENSOR_BAYER_GR:
                pstSnrPlaneInfo->ePixFormat = E_MHAL_PIXEL_FRAME_RGB_BAYER_GR;
                break;
            case SENSOR_BAYER_BG:
                pstSnrPlaneInfo->ePixFormat = E_MHAL_PIXEL_FRAME_RGB_BAYER_BG;
                break;
            case SENSOR_BAYER_GB:
                pstSnrPlaneInfo->ePixFormat = E_MHAL_PIXEL_FRAME_RGB_BAYER_GB;
                break;
            default:
                break;
            }
            break;
        default:
            break;
        }
    }
    else
    {
        switch (tPlaneInfo.eYuvOder)
        {
        case SENSOR_YUV_ORDER_YUYV:
        default:
            pstSnrPlaneInfo->ePixFormat = E_MHAL_PIXEL_FRAME_YUV422_YUYV;
            break;
        case SENSOR_YUV_ORDER_YVYU:
            pstSnrPlaneInfo->ePixFormat = E_MHAL_PIXEL_FRAME_YUV422_YVYU;
            break;
        case SENSOR_YUV_ORDER_UYVY:
            pstSnrPlaneInfo->ePixFormat = E_MHAL_PIXEL_FRAME_YUV422_UYVY;
            break;
        case SENSOR_YUV_ORDER_VYUY:
            pstSnrPlaneInfo->ePixFormat = E_MHAL_PIXEL_FRAME_YUV422_VYUY;
            break;
        }
    }

    return 0;
}
EXPORT_SYMBOL(MHal_SNR_GetPlaneInfo);

inline MS_S32 MHal_SNR_SetOrien(MHal_SNR_PAD_ID_e eSNRPADId, MS_BOOL bMirror, MS_BOOL bFlip)
{
    SensorIfOrit_e eOrit;

    if (eSNRPADId > E_MHAL_SNR_PAD_ID_3)
        return -1;

    if (!bMirror && !bFlip)
        eOrit = SENSOR_ORIT_M0F0;
    else if (bMirror && !bFlip)
        eOrit = SENSOR_ORIT_M1F0;
    else if (!bMirror && bFlip)
        eOrit = SENSOR_ORIT_M0F1;
    else
        eOrit = SENSOR_ORIT_M1F1;

    DrvSensorSetOrien(eSNRPADId, eOrit);

    return 0;
}
EXPORT_SYMBOL(MHal_SNR_SetOrien);

MS_S32 MHal_SNR_GetOrien(MHal_SNR_PAD_ID_e eSNRPADId, MS_BOOL *bMirror, MS_BOOL *bFlip)
{
    SensorIfOrit_e eOrit;

    if (eSNRPADId > E_MHAL_SNR_PAD_ID_3)
        return -1;

    DrvSensorGetOrien(eSNRPADId, &eOrit);

    switch (eOrit)
    {
    case SENSOR_ORIT_M0F0:
        *bMirror = 0;
        *bFlip = 0;
        break;
    case SENSOR_ORIT_M1F0:
        *bMirror = 1;
        *bFlip = 0;
        break;
    case SENSOR_ORIT_M0F1:
        *bMirror = 0;
        *bFlip = 1;
        break;
    case SENSOR_ORIT_M1F1:
        *bMirror = 1;
        *bFlip = 1;
        break;
    default:
        break;
    }

    return 0;
}
EXPORT_SYMBOL(MHal_SNR_GetOrien);

MS_S32 MHal_SNR_SetFPS(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 fps)
{
    if (eSNRPADId > E_MHAL_SNR_PAD_ID_3)
        return -1;

    if (DrvSensorSetFPS(eSNRPADId, fps) != 0)
        return -1;

    return 0;
}
EXPORT_SYMBOL(MHal_SNR_SetFPS);

MS_S32 MHal_SNR_GetFPS(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 *fps)
{
    if (eSNRPADId > E_MHAL_SNR_PAD_ID_3)
        return -1;

    if (DrvSensorGetFPS(eSNRPADId, fps) != 0)
        return -1;

    return 0;
}
EXPORT_SYMBOL(MHal_SNR_GetFPS);

MS_S32 MHal_SNR_SetFPS_x1000(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 fps)
{
    if (eSNRPADId > E_MHAL_SNR_PAD_ID_3)
        return -1;

    if (fps < 1000)
        return -1;

    if (DrvSensorSetFPS(eSNRPADId, fps) != 0)
        return -1;

    return 0;
}
EXPORT_SYMBOL(MHal_SNR_SetFPS_x1000);

MS_S32 MHal_SNR_GetFPS_x1000(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 *fps)
{
    if (eSNRPADId > E_MHAL_SNR_PAD_ID_3)
        return -1;

    if (DrvSensorGetFPS(eSNRPADId, fps) != 0)
        return -1;

    return 0;
}
EXPORT_SYMBOL(MHal_SNR_GetFPS_x1000);

MS_S32 MHal_SNR_SetRes(MHal_SNR_PAD_ID_e eSNRPADId, MS_U8 u8ResIdx)
{
    if (eSNRPADId > E_MHAL_SNR_PAD_ID_3)
        return -1;

    if (DrvSensorSetRes(eSNRPADId, u8ResIdx) != 0)
        return -1;

    return 0;
}
EXPORT_SYMBOL(MHal_SNR_SetRes);

MS_S32 MHal_SNR_GetCurRes(MHal_SNR_PAD_ID_e eSNRPADId, MS_U8 *u8CurResIdx, MHal_SNR_Res_t *pstCurRes)
{
    u32 cur_idx;
    SensorCamRes_t res;

    if (eSNRPADId > E_MHAL_SNR_PAD_ID_3)
        return -1;

    if (DrvSensorGetCurRes(eSNRPADId, &cur_idx, &res) != 0)
        return -1;

    pstCurRes->width = res.width;
    pstCurRes->height = res.height;
    pstCurRes->max_fps = res.max_fps;
    pstCurRes->min_fps = res.min_fps;
    pstCurRes->crop_start_x = res.crop_start_x;
    pstCurRes->crop_start_y = res.crop_start_y;
    pstCurRes->nOutputWidth = res.nOutputWidth;
    pstCurRes->nOutputHeight = res.nOutputHeight;
    strcpy((char *)pstCurRes->strResDesc, res.strResDesc);
    *u8CurResIdx = cur_idx;

    return 0;
}
EXPORT_SYMBOL(MHal_SNR_GetCurRes);

MS_S32 MHal_SNR_GetRes(MHal_SNR_PAD_ID_e eSNRPADId, MS_U8 u8ResIdx, MHal_SNR_Res_t *pstRes)
{
    SensorCamRes_t res;

    if (eSNRPADId > E_MHAL_SNR_PAD_ID_3)
        return -1;

    if (DrvSensorGetRes(eSNRPADId, u8ResIdx, &res) != 0)
        return -1;

    pstRes->width = res.width;
    pstRes->height = res.height;
    pstRes->max_fps = res.max_fps;
    pstRes->min_fps = res.min_fps;
    pstRes->crop_start_x = res.crop_start_x;
    pstRes->crop_start_y = res.crop_start_y;
    pstRes->nOutputWidth = res.nOutputWidth;
    pstRes->nOutputHeight = res.nOutputHeight;
    strcpy((char *)pstRes->strResDesc, res.strResDesc);

    return 0;
}
EXPORT_SYMBOL(MHal_SNR_GetRes);

MS_S32 MHal_SNR_QueryResCount(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 *pResCount)
{
    if (eSNRPADId > E_MHAL_SNR_PAD_ID_3)
        return -1;

    if (DrvSensorQueryResCount(eSNRPADId, pResCount) != 0)
        return -1;

    return 0;
}
EXPORT_SYMBOL(MHal_SNR_QueryResCount);

MS_S32 MHal_SNR_SensorEnable(MHal_SNR_PAD_ID_e eSNRPADId)
{
    if (eSNRPADId > E_MHAL_SNR_PAD_ID_3)
        return -1;

    if (DrvSensorInit(eSNRPADId) != 0)
        return -1;

    return 0;
}
EXPORT_SYMBOL(MHal_SNR_SensorEnable);

MS_S32 MHal_SNR_SensorDisable(MHal_SNR_PAD_ID_e eSNRPADId)
{
    if (eSNRPADId > E_MHAL_SNR_PAD_ID_3)
        return -1;

    if (DrvSensorDeInit(eSNRPADId) != 0)
        return -1;

    return 0;
}
EXPORT_SYMBOL(MHal_SNR_SensorDisable);

MS_S32 MHal_SNR_SetPlaneMode(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 u32Enable)
{
    SensorInfo_t tInfo;
    u8 nDevID;
    u8 nGroupID;
    s32 ret;

    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s] eSNRPADId %d, u32Enable %d\n", __FUNCTION__, eSNRPADId, u32Enable);

    if (eSNRPADId > E_MHAL_SNR_PAD_ID_3)
        return -1;

    if (DrvSensorGetInfo(eSNRPADId, &tInfo) != 0)
        return -1;

    if (DrvSensorSetPlaneMode(eSNRPADId, u32Enable) != 0)
        return -1;

    nDevID = DrvVif_GetDevIDBySNRPadID(eSNRPADId);
    if (nDevID == 0xff)
        return -1;

    ret = DrvVif_Dev2GroupID(nDevID, &nGroupID);
    if (ret != 0)
        return -1;

    switch (tInfo.eIfBusType)
    {
    case SENSOR_SENIF_BUS_PARL:
        DrvVif_SetDev2SNRPadMap(nGroupID, nDevID, eSNRPADId, 0xff);
        break;
    case SENSOR_SENIF_BUS_MIPI:
        if (u32Enable)
        {
            DrvVif_SetDev2SNRPadMap(nGroupID, nDevID, eSNRPADId, 1);
            DrvVif_SetDev2SNRPadMap(nGroupID, nDevID + 1, eSNRPADId, 0);
        }
        else
        {
            DrvVif_SetDev2SNRPadMap(nGroupID, nDevID, eSNRPADId, 0xff);
        }
        break;
    case SENSOR_SENIF_BUS_BT601:
        break;
    case SENSOR_SENIF_BUS_BT656:
    case SENSOR_SENIF_BUS_BT1120:
        DrvVif_SetDev2SNRPadMap(nGroupID, nDevID, eSNRPADId, 0xff);
        DrvVif_SetDev2SNRPadMap(nGroupID, nDevID + 1, eSNRPADId, 0xff);
        DrvVif_SetDev2SNRPadMap(nGroupID, nDevID + 2, eSNRPADId, 0xff);
        DrvVif_SetDev2SNRPadMap(nGroupID, nDevID + 3, eSNRPADId, 0xff);
        break;
    default:
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] Get IfBusType Error\n", __FUNCTION__);
        break;
    }

    return ret;
}
EXPORT_SYMBOL(MHal_SNR_SetPlaneMode);

MS_S32 MHal_SNR_GetAnadecSrcAttr(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 u32PlaneID, MHal_SNR_Anadec_SrcAttr_t *psrcAttr)
{
    SensorAnadecSrcAttr_t stSrcType;

    memset(&stSrcType, 0, sizeof(stSrcType));

    if (eSNRPADId > E_MHAL_SNR_PAD_ID_3)
        return -1;

    if (DrvSensorGetAnadecSrcAttr(eSNRPADId, u32PlaneID, &stSrcType) != 0)
        return -1;

    psrcAttr->u32width = stSrcType.width;
    psrcAttr->u32height = stSrcType.height;
    psrcAttr->u32Fps = stSrcType.u32Fps;

    switch (stSrcType.eStatus)
    {
    case SENSOR_ANADEC_STATUS_NO_READY:
        psrcAttr->eStatus = MHAL_SNR_ANADEC_STATUS_NO_READY;
        break;
    case SENSOR_ANADEC_STATUS_DISCNT:
        psrcAttr->eStatus = MHAL_SNR_ANADEC_STATUS_DISCNT;
        break;
    case SENSOR_ANADEC_STATUS_CONNECT:
        psrcAttr->eStatus = MHAL_SNR_ANADEC_STATUS_CONNECT;
        break;
    default:
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s]  Error BT656 Src status err %d\n", __FUNCTION__, stSrcType.eStatus);
        psrcAttr->eStatus = MHAL_SNR_ANADEC_STATUS_NUM;
        break;
    }

    switch (stSrcType.eTransferMode)
    {
    case SENSOR_ANADEC_TRANSFERMODE_CVBS:
        psrcAttr->eTransferMode = MHAL_SNR_ANADEC_TRANSFERMODE_CVBS;
        break;
    case SENSOR_ANADEC_TRANSFERMODE_CVI:
        psrcAttr->eTransferMode = MHAL_SNR_ANADEC_TRANSFERMODE_CVI;
        break;
    case SENSOR_ANADEC_TRANSFERMODE_TVI:
        psrcAttr->eTransferMode = MHAL_SNR_ANADEC_TRANSFERMODE_TVI;
        break;
    case SENSOR_ANADEC_TRANSFERMODE_AHD:
        psrcAttr->eTransferMode = MHAL_SNR_ANADEC_TRANSFERMODE_AHD;
        break;
    default:
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s]  Error BT656 Src Transformat err %d\n", __FUNCTION__, stSrcType.eTransferMode);
        psrcAttr->eTransferMode = MHAL_SNR_ANADEC_TRANSFERMODE_NUM;
        break;
    }

    switch (stSrcType.eFormat)
    {
    case SENSOR_ANADEC_FORMAT_NTSC:
        psrcAttr->eFormat = MHAL_SNR_ANADEC_FORMAT_NTSC;
        break;
    case SENSOR_ANADEC_FORMAT_PAL:
        psrcAttr->eFormat = MHAL_SNR_ANADEC_FORMAT_PAL;
        break;
    default:
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s]  Error BT656 Src format err %d\n", __FUNCTION__, stSrcType.eFormat);
        psrcAttr->eFormat = MHAL_SNR_ANADEC_FORMAT_NUM;
        break;
    }

    return 0;
}
EXPORT_SYMBOL(MHal_SNR_GetAnadecSrcAttr);

MS_S32 MHal_SNR_CustFunction(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 u32CmdID, void *pParam)
{
    if (eSNRPADId > E_MHAL_SNR_PAD_ID_3)
        return -1;

    if (DrvSensorCustFunction(eSNRPADId, u32CmdID, pParam) != 0)
        return -1;

    return 0;
}
EXPORT_SYMBOL(MHal_SNR_CustFunction);

MS_S32 MHal_SNR_SetAnadecSrcAttr(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 u32PlaneID, MHal_SNR_Anadec_SrcAttr_t *psrcAttr)
{
    SensorAnadecSrcAttr_t stSrcType;

    memset(&stSrcType, 0, sizeof(stSrcType));

    if (eSNRPADId > E_MHAL_SNR_PAD_ID_3)
        return -1;

    stSrcType.width = psrcAttr->u32width;
    stSrcType.height = psrcAttr->u32height;
    stSrcType.u32Fps = psrcAttr->u32Fps;

    switch (psrcAttr->eStatus)
    {
    case MHAL_SNR_ANADEC_STATUS_NO_READY:
        stSrcType.eStatus = SENSOR_ANADEC_STATUS_NO_READY;
        break;
    case MHAL_SNR_ANADEC_STATUS_DISCNT:
        stSrcType.eStatus = SENSOR_ANADEC_STATUS_DISCNT;
        break;
    case MHAL_SNR_ANADEC_STATUS_CONNECT:
        stSrcType.eStatus = SENSOR_ANADEC_STATUS_CONNECT;
        break;
    default:
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s]  Error BT656 Src status err %d\n", __FUNCTION__, stSrcType.eStatus);
        stSrcType.eStatus = SENSOR_ANADEC_STATUS_NUM;
        break;
    }

    switch (psrcAttr->eTransferMode)
    {
    case MHAL_SNR_ANADEC_TRANSFERMODE_CVBS:
        stSrcType.eTransferMode = SENSOR_ANADEC_TRANSFERMODE_CVBS;
        break;
    case MHAL_SNR_ANADEC_TRANSFERMODE_CVI:
        stSrcType.eTransferMode = SENSOR_ANADEC_TRANSFERMODE_CVI;
        break;
    case MHAL_SNR_ANADEC_TRANSFERMODE_TVI:
        stSrcType.eTransferMode = SENSOR_ANADEC_TRANSFERMODE_TVI;
        break;
    case MHAL_SNR_ANADEC_TRANSFERMODE_AHD:
        stSrcType.eTransferMode = SENSOR_ANADEC_TRANSFERMODE_AHD;
        break;
    default:
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s]  Error BT656 Src Transformat err %d\n", __FUNCTION__, stSrcType.eTransferMode);
        stSrcType.eTransferMode = SENSOR_ANADEC_TRANSFERMODE_NUM;
        break;
    }

    switch (psrcAttr->eFormat)
    {
    case MHAL_SNR_ANADEC_FORMAT_NTSC:
        stSrcType.eFormat = SENSOR_ANADEC_FORMAT_NTSC;
        break;
    case MHAL_SNR_ANADEC_FORMAT_PAL:
        stSrcType.eFormat = SENSOR_ANADEC_FORMAT_PAL;
        break;
    default:
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s]  Error BT656 Src format err %d\n", __FUNCTION__, stSrcType.eFormat);
        psrcAttr->eFormat = MHAL_SNR_ANADEC_FORMAT_NUM;
        break;
    }

    if (DrvSensorSetAnadecSrcAttr(eSNRPADId, u32PlaneID, &stSrcType) != 0)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s]:%d ERR \n", __FUNCTION__, 699);
        return -1;
    }

    return 0;
}
EXPORT_SYMBOL(MHal_SNR_SetAnadecSrcAttr);

MS_S32 MHal_SNR_GetEarlyInitSnrInfo(MHal_SNR_PAD_ID_e eSNRPADId, Mhal_SNR_EarlyInitInfo *pInfo)
{
    EarlyInitSensorInfo_t tSnrInfo;

    DrvSensorGetEarlyInitInfo(eSNRPADId, &tSnrInfo);
    pInfo->bEarlyInit = (DrvSensorIsEarlyInitEnabled(eSNRPADId) != -1);

    switch (tSnrInfo.eBayerID)
    {
    case E_EARLYINIT_SNR_BAYER_RG:
        pInfo->eBayerID = E_MHAL_PIXEL_FRAME_RGB_BAYER_RG;
        break;
    case E_EARLYINIT_SNR_BAYER_GR:
        pInfo->eBayerID = E_MHAL_PIXEL_FRAME_RGB_BAYER_GR;
        break;
    case E_EARLYINIT_SNR_BAYER_BG:
        pInfo->eBayerID = E_MHAL_PIXEL_FRAME_RGB_BAYER_BG;
        break;
    case E_EARLYINIT_SNR_BAYER_GB:
        pInfo->eBayerID = E_MHAL_PIXEL_FRAME_RGB_BAYER_GB;
        break;
    default:
        return -1;
    }

    switch (tSnrInfo.ePixelDepth)
    {
    case EARLYINIT_DATAPRECISION_8:
        pInfo->ePixelDepth = E_MHAL_DATA_PRECISION_8BPP;
        break;
    case EARLYINIT_DATAPRECISION_10:
        pInfo->ePixelDepth = E_MHAL_DATA_PRECISION_10BPP;
        break;
    case EARLYINIT_DATAPRECISION_12:
        pInfo->ePixelDepth = E_MHAL_DATA_PRECISION_12BPP;
        break;
    case EARLYINIT_DATAPRECISION_16:
        pInfo->ePixelDepth = E_MHAL_DATA_PRECISION_16BPP;
        break;
    case EARLYINIT_DATAPRECISION_14:
        pInfo->ePixelDepth = E_MHAL_DATA_PRECISION_14BPP;
        break;
    default:
        return -1;
    }

    pInfo->u32Width = tSnrInfo.u32Width;
    pInfo->u32Height = tSnrInfo.u32Height;
    pInfo->u32FpsX1000 = tSnrInfo.u32FpsX1000;
    pInfo->u32ShutterUs = tSnrInfo.u32ShutterUs;
    pInfo->u32GainX1024 = tSnrInfo.u32GainX1024;

    return 0;
}
EXPORT_SYMBOL(MHal_SNR_GetEarlyInitSnrInfo);

inline MS_S32 MHal_SNR_SwitchSensor(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 u32SensorId)
{
    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]:%d, pad%d, sensor %d \n", __FUNCTION__, 768, eSNRPADId, u32SensorId);
    if (eSNRPADId > E_MHAL_SNR_PAD_ID_3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s]:%d, pad%d > max %d, sensor %d\n", __FUNCTION__, 770, eSNRPADId, E_MHAL_SNR_PAD_ID_MAX, u32SensorId);
        return -1;
    }

    if (DrvSensorSwitchId(eSNRPADId, u32SensorId) != 0)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s]:%d, pad%d, sensor %d switch fail\n", __FUNCTION__, 775, eSNRPADId, u32SensorId);
        return -1;
    }

    return 0;
}
EXPORT_SYMBOL(MHal_SNR_SwitchSensor);

MS_S32 MHal_SNR_GetSwitchSensorId(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 *pu32SensorId)
{
    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]:%d, pad%d \n", __FUNCTION__, 786, eSNRPADId);
    if (eSNRPADId > E_MHAL_SNR_PAD_ID_3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s]:%d, pad%d > max %d\n", __FUNCTION__, 788, eSNRPADId, E_MHAL_SNR_PAD_ID_MAX);
        return -1;
    }

    if (DrvSensorGetCurSwitchId(eSNRPADId, pu32SensorId) != 0)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s]:%d, pad%d, get sensor id fail\n", __FUNCTION__, 793, eSNRPADId);
        return -1;
    }

    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]:%d, pad%d, get sensor %d \n", __FUNCTION__, 797, eSNRPADId, *pu32SensorId);

    return 0;
}
EXPORT_SYMBOL(MHal_SNR_GetSwitchSensorId);
