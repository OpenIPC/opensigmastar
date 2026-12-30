#include "cam_os_wrapper.h"
#include "../pub/drv_sensor_if.h"
#include "../../../../include/common/mhal_common.h"
#include "../../../../include/sensorif/mhal_sensorif_datatype.h"
#include "../inc/sensorif_log.h"
#include "../../../../sensordriver/drv_sensor_earlyinit.h"
#include "../inc/sensorif_earlyinit.h"
#include "../../../vif/drv/inc/drv_vif.h"

MS_S32 MHal_SNR_GetInfo(MHal_SNR_PAD_ID_e eSNRPADId, MHal_SNR_Info_t *pstSnrInfo);
MS_S32 MHal_SNR_GetPlaneInfo(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 u32PlaneID, MHal_SNR_PlaneInfo_t *pstSnrPlaneInfo);
MS_S32 MHal_SNR_SetOrien(MHal_SNR_PAD_ID_e eSNRPADId, MS_BOOL bMirror, MS_BOOL bFlip);
MS_S32 MHal_SNR_GetOrien(MHal_SNR_PAD_ID_e eSNRPADId, MS_BOOL *bMirror, MS_BOOL *bFlip);
MS_S32 MHal_SNR_SetFPS(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 fps);
MS_S32 MHal_SNR_GetFPS(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 *fps);
MS_S32 MHal_SNR_SetFPS_x1000(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 fps);
MS_S32 MHal_SNR_GetFPS_x1000(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 *fps);
MS_S32 MHal_SNR_SetRes(MHal_SNR_PAD_ID_e eSNRPADId, MS_U8 u8ResIdx);
MS_S32 MHal_SNR_GetCurRes(MHal_SNR_PAD_ID_e eSNRPADId, MS_U8 *u8CurResIdx, MHal_SNR_Res_t *pstCurRes);
MS_S32 MHal_SNR_GetRes(MHal_SNR_PAD_ID_e eSNRPADId, MS_U8 u8ResIdx, MHal_SNR_Res_t *pstRes);
MS_S32 MHal_SNR_QueryResCount(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 *pResCount);
MS_S32 MHal_SNR_SensorEnable(MHal_SNR_PAD_ID_e eSNRPADId);
MS_S32 MHal_SNR_SensorDisable(MHal_SNR_PAD_ID_e eSNRPADId);
MS_S32 MHal_SNR_SetPlaneMode(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 u32Enable);
MS_S32 MHal_SNR_GetBT656SrcType(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 u32PlaneID, MHal_SNR_Anadec_SrcType_e *psrc_type);
MS_S32 MHal_SNR_CustFunction(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 u32CmdID, void *pParam);
MS_S32 MHal_SNR_GetEarlyInitSnrInfo(MHal_SNR_PAD_ID_e eSNRPADId, Mhal_SNR_EarlyInitInfo *pInfo);
MS_S32 MHal_SNR_SwitchSensor(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 u32SensorId);
MS_S32 MHal_SNR_GetSwitchSensorId(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 *pu32SensorId);

u32 DrvVif_GetDevIDBySNRPadID(u32 nSNRPadID);
s32 DrvVif_Dev2GroupID(u8 nDevID, u8 *pGroupID);

MS_S32 MHal_SNR_GetInfo(MHal_SNR_PAD_ID_e eSNRPADId, MHal_SNR_Info_t *pstSnrInfo)
{
    MHal_VIF_IntfMode_e MVar3;
    MHalHDRType_e MVar4;
    u32 cur_idx = 0;
    u32 fps = 0;
    SensorInfo_t tInfo;
    SensorCamRes_t tRes;

    if (eSNRPADId > E_MHAL_SNR_PAD_ID_3)
        return -1;
    if (DrvSensorGetInfo(eSNRPADId, &tInfo) != 0)
        return -1;
    if (DrvSensorGetFPS(eSNRPADId, &fps) != 0)
        return -1;
    if (DrvSensorGetCurRes(eSNRPADId, &cur_idx, &tRes) != 0)
        return -1;
    switch (tInfo.eIfBusType)
    {
        case SENSOR_SENIF_BUS_PARL:
            pstSnrInfo->eIntfMode = E_MHAL_VIF_MODE_DIGITAL_CAMERA;
            (pstSnrInfo->stIntfAttr).MHal_SNR_AttrParallel.tSyncAttr.eVsyncPolarity = tInfo.eVsyncPol;
            (pstSnrInfo->stIntfAttr).MHal_SNR_AttrParallel.tSyncAttr.eHsyncPolarity = tInfo.eHsyncPol;
            (pstSnrInfo->stIntfAttr).MHal_SNR_AttrParallel.tSyncAttr.ePclkPolarity = tInfo.ePclkPol;
            goto code_r0x00031854;
        case SENSOR_SENIF_BUS_MIPI:
            MVar3 = E_MHAL_VIF_MODE_MIPI;
            break;
        case SENSOR_SENIF_BUS_BT601:
            pstSnrInfo->eIntfMode = E_MHAL_VIF_MODE_BT601;
            (pstSnrInfo->stIntfAttr).MHal_SNR_AttrParallel.tSyncAttr.eVsyncPolarity = tInfo.eVsyncPol;
            (pstSnrInfo->stIntfAttr).MHal_SNR_AttrParallel.tSyncAttr.eHsyncPolarity = tInfo.eHsyncPol;
            (pstSnrInfo->stIntfAttr).MHal_SNR_AttrParallel.tSyncAttr.ePclkPolarity = tInfo.ePclkPol;
            goto code_r0x00031854;
        case SENSOR_SENIF_BUS_BT656:
            MVar3 = E_MHAL_VIF_MODE_BT656;
            break;
        case SENSOR_SENIF_BUS_BT1120:
            MVar3 = E_MHAL_VIF_MODE_BT1120_STANDARD;
            break;
        default:
            MVar3 = E_MHAL_VIF_MODE_MAX;
    }
    pstSnrInfo->eIntfMode = MVar3;
code_r0x00031854:
    switch (tInfo.eHDRSupport)
    {
        case SENSOR_HDR_MODE_NONE:
            MVar4 = E_MHAL_HDR_TYPE_OFF;
            break;
        case SENSOR_HDR_MODE_SONY_DOL:
            MVar4 = E_MHAL_HDR_TYPE_DOL;
            break;
        case SENSOR_HDR_MODE_DCG:
            MVar4 = E_MHAL_HDR_TYPE_VC;
            break;
        case SENSOR_HDR_MODE_EMBEDDED_RAW8:
        case SENSOR_HDR_MODE_EMBEDDED_RAW10:
        case SENSOR_HDR_MODE_EMBEDDED_RAW12:
        case SENSOR_HDR_MODE_EMBEDDED_RAW16:
            MVar4 = E_MHAL_HDR_TYPE_EMBEDDED;
            break;
        case SENSOR_HDR_MODE_LI:
            MVar4 = E_MHAL_HDR_TYPE_LI;
            break;
        default:
            MVar4 = E_MHAL_HDR_TYPE_MAX;
    }
    pstSnrInfo->eHDRMode = MVar4;
    pstSnrInfo->u32PlaneCount = tInfo.nPlaneCount;
    pstSnrInfo->bEarlyInit = DrvSensorIsEarlyInitEnabled(eSNRPADId) != 0;
    pstSnrInfo->stActiveRect.u16X = tRes.crop_start_x;
    pstSnrInfo->stActiveRect.u16Y = tRes.crop_start_y;
    pstSnrInfo->stActiveRect.u16Width = tRes.width;
    pstSnrInfo->stActiveRect.u16Height = tRes.height;
    pstSnrInfo->u32FrameLengthLine = tRes.nMinFrameLengthLine;
    pstSnrInfo->u32FrameActiveLine = tRes.height;
    pstSnrInfo->u32RowTime = tRes.nRowTime;
    pstSnrInfo->u32FrameRate = (fps < 1000) ? fps * 1000 : fps;
    pstSnrInfo->u32PixelSize = tInfo.nPixelSize;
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

MS_S32 MHal_SNR_SetOrien(MHal_SNR_PAD_ID_e pad, MS_BOOL mirror, MS_BOOL flip)
{
    u32 orien;
    if (pad > 3)
        return -1;
    orien = (!mirror) ? flip ? 2 : 0 : flip ? 3 : 1;
    DrvSensorSetOrien(pad, orien);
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
    u8 u8DevID;
    u8 u8SNRPadID;
    u8 u8PlaneID;

    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s] eSNRPADId %d, u32Enable %d\n",__FUNCTION__,eSNRPADId,u32Enable);
    if (E_MHAL_SNR_PAD_ID_3 < eSNRPADId || DrvSensorSetPlaneMode(eSNRPADId,u32Enable) != 0)
        return -1;
    if (eSNRPADId == E_MHAL_SNR_PAD_ID_0)
    {
        u8SNRPadID = 0;
        if (u32Enable == 0)
        {
            u8PlaneID = 0xff;
            u8DevID = 0;
            DrvVif_SetDev2SNRPadMap(u8DevID,u8SNRPadID,u8PlaneID);
            return 0;
        }
        DrvVif_SetDev2SNRPadMap(0,0,1);
        u8SNRPadID = 0;
        u8PlaneID = 0;
    }
    else
    {
        if (eSNRPADId == E_MHAL_SNR_PAD_ID_1)
        {
            u8PlaneID = 0xff;
            u8SNRPadID = 1;
            u8DevID = 2;
            DrvVif_SetDev2SNRPadMap(u8DevID,u8SNRPadID,u8PlaneID);
            return 0;
        }
        if (eSNRPADId != E_MHAL_SNR_PAD_ID_2)
            return 0;
        u8PlaneID = 0xff;
        u8SNRPadID = 2;
    }
    u8DevID = 1;
    DrvVif_SetDev2SNRPadMap(u8DevID,u8SNRPadID,u8PlaneID);
    return 0;
}
EXPORT_SYMBOL(MHal_SNR_SetPlaneMode);

MS_S32 MHal_SNR_GetBT656SrcType(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 u32PlaneID, MHal_SNR_Anadec_SrcType_e *psrc_type)
{
    s32 sVar2;
    MHal_SNR_Anadec_SrcType_e MVar3;
    SensorAnadecSrcType_e local_c;

    if (eSNRPADId < E_MHAL_SNR_PAD_ID_MAX && (local_c = u32PlaneID, sVar2 = DrvSensorGetBT656SrcType(eSNRPADId,u32PlaneID,&local_c), sVar2 == 0))
    {
        switch (local_c)
        {
            case SENSOR_ANADEC_SRC_NO_READY:
                MVar3 = E_MHAL_SNR_ANADEC_SRC_NO_READY;
                break;
            case SENSOR_ANADEC_SRC_DISCNT:
                MVar3 = E_MHAL_SNR_ANADEC_SRC_DISCNT;
                break;
            case SENSOR_ANADEC_SRC_PAL:
                MVar3 = E_MHAL_SNR_ANADEC_SRC_PAL;
                break;
            case SENSOR_ANADEC_SRC_NTSC:
                MVar3 = E_MHAL_SNR_ANADEC_SRC_NTSC;
                break;
            case SENSOR_ANADEC_SRC_HD_25P:
                MVar3 = E_MHAL_SNR_ANADEC_SRC_HD_25P;
                break;
            case SENSOR_ANADEC_SRC_HD_30P:
                MVar3 = E_MHAL_SNR_ANADEC_SRC_HD_30P;
                break;
            case SENSOR_ANADEC_SRC_HD_50P:
                MVar3 = E_MHAL_SNR_ANADEC_SRC_HD_50P;
                break;
            case SENSOR_ANADEC_SRC_HD_60P:
                MVar3 = E_MHAL_SNR_ANADEC_SRC_HD_60P;
                break;
            case SENSOR_ANADEC_SRC_FHD_25P:
                MVar3 = E_MHAL_SNR_ANADEC_SRC_FHD_25P;
                break;
            case SENSOR_ANADEC_SRC_FHD_30P:
                MVar3 = E_MHAL_SNR_ANADEC_SRC_FHD_30P;
                break;
            default:
                return 0;
        }
        *psrc_type = MVar3;
        return 0;
    }
    return -1;
}

MS_S32 MHal_SNR_CustFunction(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 u32CmdID, void *pParam)
{
    if (eSNRPADId > E_MHAL_SNR_PAD_ID_3)
        return -1;

    if (DrvSensorCustFunction(eSNRPADId, u32CmdID, pParam) != 0)
        return -1;

    return 0;
}
EXPORT_SYMBOL(MHal_SNR_CustFunction);

MS_S32 MHal_SNR_GetEarlyInitSnrInfo(MHal_SNR_PAD_ID_e eSNRPADId, Mhal_SNR_EarlyInitInfo *pInfo)
{
    MHalPixelFormat_e MVar2;
    MHalDataPrecision_e MVar3;
    EarlyInitSensorInfo_t tSnrInfo;

    DrvSensorGetEarlyInitInfo(eSNRPADId,&tSnrInfo);
    pInfo->bEarlyInit = (DrvSensorIsEarlyInitEnabled(eSNRPADId) != -1);
    switch (tSnrInfo.eBayerID)
    {
        case E_EARLYINIT_SNR_BAYER_RG:
            MVar2 = E_MHAL_PIXEL_FRAME_RGB_BAYER_RG;
            break;
        case E_EARLYINIT_SNR_BAYER_GR:
            MVar2 = E_MHAL_PIXEL_FRAME_RGB_BAYER_GR;
            break;
        case E_EARLYINIT_SNR_BAYER_BG:
            MVar2 = E_MHAL_PIXEL_FRAME_RGB_BAYER_BG;
            break;
        case E_EARLYINIT_SNR_BAYER_GB:
            MVar2 = E_MHAL_PIXEL_FRAME_RGB_BAYER_GB;
            break;
        default:
            return -1;
    }
    pInfo->eBayerID = MVar2;
    switch (tSnrInfo.ePixelDepth)
    {
        case EARLYINIT_DATAPRECISION_8:
            MVar3 = E_MHAL_DATA_PRECISION_8BPP;
            break;
        case EARLYINIT_DATAPRECISION_10:
            MVar3 = E_MHAL_DATA_PRECISION_10BPP;
            break;
        case EARLYINIT_DATAPRECISION_12:
            MVar3 = E_MHAL_DATA_PRECISION_12BPP;
            break;
        case EARLYINIT_DATAPRECISION_14:
            MVar3 = E_MHAL_DATA_PRECISION_14BPP;
            break;
        default:
            return -1;
    }
    pInfo->ePixelDepth = MVar3;
    pInfo->u32Width = tSnrInfo.u32Width;
    pInfo->u32Height = tSnrInfo.u32Height;
    pInfo->u32FpsX1000 = tSnrInfo.u32FpsX1000;
    pInfo->u32ShutterUs = tSnrInfo.u32ShutterUs;
    pInfo->u32GainX1024 = tSnrInfo.u32GainX1024;
    return 0;
}
EXPORT_SYMBOL(MHal_SNR_GetEarlyInitSnrInfo);

MS_S32 MHal_SNR_SwitchSensor(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 u32SensorId)
{
    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]:%d, pad%d, sensor %d \n", __FUNCTION__, 622, eSNRPADId, u32SensorId);
    if (eSNRPADId > E_MHAL_SNR_PAD_ID_3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s]:%d, pad%d > max %d, sensor %d\n", __FUNCTION__, 624, eSNRPADId, E_MHAL_SNR_PAD_ID_MAX, u32SensorId);
        return -1;
    }
    if (DrvSensorSwitchId(eSNRPADId, u32SensorId) != 0)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s]:%d, pad%d, sensor %d switch fail\n", __FUNCTION__, 629, eSNRPADId, u32SensorId);
        return -1;
    }
    return 0;
}
EXPORT_SYMBOL(MHal_SNR_SwitchSensor);

MS_S32 MHal_SNR_GetSwitchSensorId(MHal_SNR_PAD_ID_e eSNRPADId, MS_U32 *pu32SensorId)
{
    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]:%d, pad%d \n", __FUNCTION__, 640, eSNRPADId);
    if (eSNRPADId > E_MHAL_SNR_PAD_ID_3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s]:%d, pad%d > max %d\n", __FUNCTION__, 642, eSNRPADId, E_MHAL_SNR_PAD_ID_MAX);
        return -1;
    }
    if (DrvSensorGetCurSwitchId(eSNRPADId, pu32SensorId) != 0)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s]:%d, pad%d, get sensor id fail\n", __FUNCTION__, 647, eSNRPADId);
        return -1;
    }
    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]:%d, pad%d, get sensor %d \n", __FUNCTION__, 651, eSNRPADId, *pu32SensorId);
    return 0;
}
EXPORT_SYMBOL(MHal_SNR_GetSwitchSensorId);
EXPORT_SYMBOL(MHal_SNR_GetBT656SrcType);
