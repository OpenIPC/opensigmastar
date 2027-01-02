#include <string.h>
#include "ispalgo_types.h"
#include "sgs_isp_general.h"
#include "isp_3a_if.h"
#include "mi_isp_cus3a_api.h"
#include "mi_isp_ae.h"
#include "mi_isp_awb.h"
#include "mi_common_datatype.h"
#include "mi_isp_hw_dep_datatype.h"
#include "drv_cam_af.h"
#include "cam_os_wrapper.h"
#include "hal_cam_autofocus.h"
#include "mi_isp_cus3a_api.h"

#define AF_HIST_NUM 4
#define AF_WIN_NUM 16
#define AF_FINE_STEP 5

#define AF_MIN(a, b) (((a) < (b)) ? (a) : (b))
#define AF_MAX(a, b) (((a) > (b)) ? (a) : (b))
#define AF_ABS(a) (((a) < 0) ? -(a) : (a))
#define AF_DIFF(a, b) (((a) > (b)) ? ((a) - (b)) : ((b) - (a)))
#define AF_FACE_VALID(h)                                    \
    (((h)->UserSetting.strFDAF.bEnable == E_SS_AF_TRUE) \
     && ((h)->UserSetting.strFDAFInfo.u8FaceDetection == 1))
#define AF_FSM_BUSY(h)                                    \
    (((h)->eFSMState == E_AF_FSM_STATE_UNSTABLE_STOP) \
     || ((h)->eFSMState == E_AF_FSM_STATE_SEARCH_START) || ((h)->eFSMState == E_AF_FSM_STATE_WOBBLING))
#define AF_CLIP(v, lo, hi) (((v) < (lo)) ? (lo) : (((v) > (hi)) ? (hi) : (v)))

#define AF_ERR(line, fmt, args...) CamOsPrintf("[%s-%04d] " fmt, __FUNCTION__, line, ##args)
#define AF_DBG(mask, line, fmt, args...)                                         \
    do                                                                           \
    {                                                                            \
        if (handle->u16DbgLevel & (mask))                                        \
            CamOsPrintf("[%s-%04d] " fmt, __FUNCTION__, line, ##args);          \
    } while (0)

#define AF_LOG(mask, fmt, args...)         \
    do                                     \
    {                                      \
        if (handle->u16DbgLevel & (mask))  \
            CamOsPrintf(fmt, ##args);      \
    } while (0)

static void AF_SetFaceWin(cam_af_handle_t *handle)
{
    CusAFWin_t *pWin = &handle->UserSetting.strHWWin;

    pWin->stParaAPI[0].u32StartX = handle->UserSetting.strStatus.u16FDAE_MinX;
    pWin->stParaAPI[0].u32StartY = handle->UserSetting.strStatus.u16FDAE_MinY;
    pWin->stParaAPI[0].u32EndX = handle->UserSetting.strStatus.u16FDAE_MaxX;
    pWin->stParaAPI[0].u32EndY = handle->UserSetting.strStatus.u16FDAE_MaxY;
    pWin->stParaAPI[1].u32StartX = handle->UserSetting.strFDAFInfo.u16MinX;
    pWin->stParaAPI[1].u32StartY = handle->UserSetting.strFDAFInfo.u16MinY;
    pWin->stParaAPI[1].u32EndX = handle->UserSetting.strFDAFInfo.u16MaxX;
    pWin->stParaAPI[1].u32EndY = handle->UserSetting.strFDAFInfo.u16MaxY;

    handle->pAF_SetHWWin(handle, pWin);
}

static MS_CAM_BOOL AF_SetLegacyWin(cam_af_handle_t *handle, MS_CAM_BOOL bResetStable)
{
    CusAFWin_t *pWin = &handle->UserSetting.strHWWin;
    MI_U16 *pLegacy = handle->UserSetting.strFDAF.u16LegacyAF;

    if ((pWin->stParaAPI[1].u32StartX == pLegacy[0]) && (pWin->stParaAPI[1].u32StartY == pLegacy[1])
        && (pWin->stParaAPI[1].u32EndX == pLegacy[2]) && (pWin->stParaAPI[1].u32EndY == pLegacy[3]))
        return E_MS_FALSE;

    pWin->stParaAPI[0].u32StartX = handle->UserSetting.strStatus.u16FDAE_MinX;
    pWin->stParaAPI[0].u32StartY = handle->UserSetting.strStatus.u16FDAE_MinY;
    pWin->stParaAPI[0].u32EndX = handle->UserSetting.strStatus.u16FDAE_MaxX;
    pWin->stParaAPI[0].u32EndY = handle->UserSetting.strStatus.u16FDAE_MaxY;
    pWin->stParaAPI[1].u32StartX = pLegacy[0];
    pWin->stParaAPI[1].u32StartY = pLegacy[1];
    pWin->stParaAPI[1].u32EndX = pLegacy[2];
    pWin->stParaAPI[1].u32EndY = pLegacy[3];

    if (bResetStable)
        handle->UserSetting.strFDAFInfo.u8FDStableCntTh = handle->UserSetting.strFDAF.u8FDStableCntTh / 6;

    handle->pAF_SetHWWin(handle, pWin);

    return E_MS_TRUE;
}

static void AF_SetMaxAcc(cam_af_handle_t *handle, MI_ISP_AF_AccSelType_e AccSel, MS_U32 NowAcc, MS_U32 IIRH,
                         MS_U32 IIRL, MS_U32 SBLV, MS_U32 SBLH)
{
    handle->u32MaxAcc = NowAcc;
    switch (AccSel)
    {
        case E_SS_AF_ACC_IIRH:
            handle->u32MaxAcc1 = IIRL;
            handle->u32MaxAcc2 = SBLV;
            handle->u32MaxAcc3 = SBLH;
            break;
        case E_SS_AF_ACC_IIRL:
            handle->u32MaxAcc1 = IIRH;
            handle->u32MaxAcc2 = SBLV;
            handle->u32MaxAcc3 = SBLH;
            break;
        case E_SS_AF_ACC_SBLV:
            handle->u32MaxAcc1 = IIRH;
            handle->u32MaxAcc2 = IIRL;
            handle->u32MaxAcc3 = SBLH;
            break;
        case E_SS_AF_ACC_SBLH:
            handle->u32MaxAcc1 = IIRH;
            handle->u32MaxAcc2 = IIRL;
            handle->u32MaxAcc3 = SBLV;
            break;
        default:
            break;
    }
}

static MS_U8 AF_GetGainIdx(MS_U32 Gain)
{
    MS_U8 i = 0;

    while ((i < 8) && (Gain > (1u << i)))
        i++;

    return i;
}

static MS_U8 AF_ScaleByGain(cam_af_handle_t *handle, MS_U32 SensorGain, MS_U8 Value)
{
    MS_U32 Th = handle->UserSetting.strAdjustIII.u16BlendLowLuxFilterTh;
    MS_U32 Scale = handle->UserSetting.strAdjustIII.u8SearchParamScaleUp;

    if (SensorGain > Th * 2)
        return Value * Scale;
    if (SensorGain > Th)
        return ((SensorGain - Th) * (Scale * Value) + Value * (Th * 2 - SensorGain)) / Th;

    return Value;
}

void DRV_CAM_AF_UpdateInfo(cam_af_handle_t *handle)
{
    handle->Info.strQueryInfo.u16CurMotorPos = handle->u16CurPos;
}

MS_S32 DRV_CAM_AF_ForceTrigger(cam_af_handle_t *handle, MS_CAM_BOOL *bEnable)
{
    if (*bEnable)
    {
        handle->pAF_Trigger(handle);
        *bEnable = E_MS_FALSE;
    }

    return 0;
}

MS_S32 DRV_CAM_AF_SetAdjustIII(cam_af_handle_t *handle, MI_ISP_AF_AdjustIIIType_t *strAdjustIII)
{
    handle->UserSetting.strAdjustIII = *strAdjustIII;
    return 0;
}

MS_S32 DRV_CAM_AF_GetAdjustIII(cam_af_handle_t *handle, MI_ISP_AF_AdjustIIIType_t *strAdjustIII)
{
    *strAdjustIII = handle->UserSetting.strAdjustIII;
    return 0;
}

MS_S32 DRV_CAM_AF_SetFDAEInfo(cam_af_handle_t *handle, MI_ISP_AF_FDAEInfoType_t *strFDAEInfo)
{
    handle->UserSetting.strFDAEInfo = *strFDAEInfo;
    return 0;
}

MS_S32 DRV_CAM_AF_GetFDAEInfo(cam_af_handle_t *handle, MI_ISP_AF_FDAEInfoType_t *strFDAEInfo)
{
    *strFDAEInfo = handle->UserSetting.strFDAEInfo;
    return 0;
}

MS_S32 DRV_CAM_AF_SetAwbInfo(cam_af_handle_t *handle, MI_ISP_AF_AWBInfoType_t *strAWBInfo)
{
    handle->UserSetting.strAWBInfo = *strAWBInfo;
    return 0;
}

MS_S32 DRV_CAM_AF_GetAwbInfo(cam_af_handle_t *handle, MI_ISP_AF_AWBInfoType_t *strAWBInfo)
{
    *strAWBInfo = handle->UserSetting.strAWBInfo;
    return 0;
}

MS_S32 DRV_CAM_AF_SetBackUpPosition(cam_af_handle_t *handle, MI_ISP_AF_BackUpPositionType_t *strBackUpPosition)
{
    handle->UserSetting.strBackUpPosition = *strBackUpPosition;
    return 0;
}

MS_S32 DRV_CAM_AF_GetBackUpPosition(cam_af_handle_t *handle, MI_ISP_AF_BackUpPositionType_t *strBackUpPosition)
{
    *strBackUpPosition = handle->UserSetting.strBackUpPosition;
    return 0;
}

MS_S32 DRV_CAM_AF_SetOffset(cam_af_handle_t *handle, MI_ISP_AF_OffsetType_t *strOffset)
{
    handle->UserSetting.strOffset = *strOffset;
    return 0;
}

MS_S32 DRV_CAM_AF_GetOffset(cam_af_handle_t *handle, MI_ISP_AF_OffsetType_t *strOffset)
{
    *strOffset = handle->UserSetting.strOffset;
    return 0;
}

MS_S32 DRV_CAM_AF_SetAdjustII(cam_af_handle_t *handle, MI_ISP_AF_AdjustIIType_t *strAdjustII)
{
    handle->UserSetting.strAdjustII = *strAdjustII;
    return 0;
}

MS_S32 DRV_CAM_AF_GetAdjustII(cam_af_handle_t *handle, MI_ISP_AF_AdjustIIType_t *strAdjustII)
{
    *strAdjustII = handle->UserSetting.strAdjustII;
    return 0;
}

MS_S32 DRV_CAM_AF_SetStartVCMPos(cam_af_handle_t *handle, MI_ISP_AF_StartVCMPosType_t *strStartVCMPos)
{
    handle->UserSetting.strStartVCMPos = *strStartVCMPos;
    return 0;
}

MS_S32 DRV_CAM_AF_GetStartVCMPos(cam_af_handle_t *handle, MI_ISP_AF_StartVCMPosType_t *strStartVCMPos)
{
    *strStartVCMPos = handle->UserSetting.strStartVCMPos;
    return 0;
}

MS_S32 DRV_CAM_AF_SetStatus(cam_af_handle_t *handle, MI_ISP_AF_StatusType_t *strStatus)
{
    handle->UserSetting.strStatus = *strStatus;
    return 0;
}

MS_S32 DRV_CAM_AF_GetStatus(cam_af_handle_t *handle, MI_ISP_AF_StatusType_t *strStatus)
{
    *strStatus = handle->UserSetting.strStatus;
    return 0;
}

MS_S32 DRV_CAM_AF_SetFDAFInfo(cam_af_handle_t *handle, MI_ISP_AF_FDAFInfoType_t *strFDAFInfo)
{
    handle->UserSetting.strFDAFInfo = *strFDAFInfo;
    return 0;
}

MS_S32 DRV_CAM_AF_GetFDAFInfo(cam_af_handle_t *handle, MI_ISP_AF_FDAFInfoType_t *strFDAFInfo)
{
    *strFDAFInfo = handle->UserSetting.strFDAFInfo;
    return 0;
}

MS_S32 DRV_CAM_AF_SetFDAF(cam_af_handle_t *handle, MI_ISP_AF_FDAFType_t *strFDAF)
{
    handle->UserSetting.strFDAF = *strFDAF;
    return 0;
}

MS_S32 DRV_CAM_AF_GetFDAF(cam_af_handle_t *handle, MI_ISP_AF_FDAFType_t *strFDAF)
{
    *strFDAF = handle->UserSetting.strFDAF;
    return 0;
}

MS_S32 DRV_CAM_AF_SetDetectFlatZone(cam_af_handle_t *handle, MI_ISP_AF_DetectFlatZoneType_t *strDetectFlatZone)
{
    handle->UserSetting.strDetectFlatZone = *strDetectFlatZone;
    return 0;
}

MS_S32 DRV_CAM_AF_GetDetectFlatZone(cam_af_handle_t *handle, MI_ISP_AF_DetectFlatZoneType_t *strDetectFlatZone)
{
    *strDetectFlatZone = handle->UserSetting.strDetectFlatZone;
    return 0;
}

MS_S32 DRV_CAM_AF_SetAdjust(cam_af_handle_t *handle, MI_ISP_AF_AdjustType_t *strAdjust)
{
    /* The delay and the one after it are looked up in u16HistPos. */
    if (strAdjust->u8AfAccDelay > 2)
        return -1;

    handle->UserSetting.strAdjust = *strAdjust;
    return 0;
}

MS_S32 DRV_CAM_AF_GetAdjust(cam_af_handle_t *handle, MI_ISP_AF_AdjustType_t *strAdjust)
{
    *strAdjust = handle->UserSetting.strAdjust;
    return 0;
}

MS_S32 DRV_CAM_AF_GetAfVerInfo(cam_af_handle_t *handle, MI_ISP_AF_AFVerInfoType_t *strAFVerInfo)
{
    *strAFVerInfo = handle->UserSetting.strAFVerInfo;
    return 0;
}

MS_S32 DRV_CAM_AF_SetHwWin(cam_af_handle_t *handle, CusAFWin_t *strHWWin)
{
    handle->UserSetting.strHWWin = *strHWWin;

    if (handle->bInited == E_MS_TRUE)
        return MI_ISP_CUS3A_SetAFWindow(handle->nDev, handle->nCh, strHWWin);

    return 0;
}

MS_S32 DRV_CAM_AF_GetHwWin(cam_af_handle_t *handle, CusAFWin_t *strHWWin)
{
    *strHWWin = handle->UserSetting.strHWWin;
    return 0;
}

MS_S32 DRV_CAM_AF_SetHwFilterAttr(cam_af_handle_t *handle, CusAFFilter_t *strHWFilterAttr)
{
    handle->UserSetting.strHWFilterAttr = *strHWFilterAttr;

    if (handle->bInited == E_MS_TRUE)
        return MI_ISP_CUS3A_SetAFFilter(handle->nDev, handle->nCh, strHWFilterAttr);

    return 0;
}

MS_S32 DRV_CAM_AF_GetHwFilterAttr(cam_af_handle_t *handle, CusAFFilter_t *strHWFilterAttr)
{
    *strHWFilterAttr = handle->UserSetting.strHWFilterAttr;
    return 0;
}

MS_S32 DRV_CAM_AF_SetHwFilterSq(cam_af_handle_t *handle, CusAFFilterSq_t *strHWFilterSq)
{
    handle->UserSetting.strHWFilterSq = *strHWFilterSq;

    if (handle->bInited == E_MS_TRUE)
        return MI_ISP_CUS3A_SetAFFilterSq(handle->nDev, handle->nCh, strHWFilterSq);

    return 0;
}

MS_S32 DRV_CAM_AF_GetHwFilterSq(cam_af_handle_t *handle, CusAFFilterSq_t *strHWFilterSq)
{
    *strHWFilterSq = handle->UserSetting.strHWFilterSq;
    return 0;
}

MS_S32 DRV_CAM_AF_SetHwBnr(cam_af_handle_t *handle, CusAFBNR_t *strHWBNR)
{
    handle->UserSetting.strHWBNR = *strHWBNR;

    if (handle->bInited == E_MS_TRUE)
        return MI_ISP_CUS3A_SetAFBNR(handle->nDev, handle->nCh, strHWBNR);

    return 0;
}

MS_S32 DRV_CAM_AF_GetHwBnr(cam_af_handle_t *handle, CusAFBNR_t *strHWBNR)
{
    *strHWBNR = handle->UserSetting.strHWBNR;
    return 0;
}

MS_S32 DRV_CAM_AF_SetHwYParam(cam_af_handle_t *handle, CusAFYParam_t *strHWYParam)
{
    handle->UserSetting.strHWYParam = *strHWYParam;

    if (handle->bInited == E_MS_TRUE)
        return MI_ISP_CUS3A_SetAFYParam(handle->nDev, handle->nCh, strHWYParam);

    return 0;
}

MS_S32 DRV_CAM_AF_GetHwYParam(cam_af_handle_t *handle, CusAFYParam_t *strHWYParam)
{
    *strHWYParam = handle->UserSetting.strHWYParam;
    return 0;
}

MS_S32 DRV_CAM_AF_SetHwSource(cam_af_handle_t *handle, CusAFSource_e *strHWSource)
{
    handle->UserSetting.strHWSource = *strHWSource;

    if (handle->bInited == E_MS_TRUE)
        return MI_ISP_CUS3A_SetAFSource(handle->nDev, handle->nCh, strHWSource);

    return 0;
}

MS_S32 DRV_CAM_AF_GetHwSource(cam_af_handle_t *handle, CusAFSource_e *strHWSource)
{
    *strHWSource = handle->UserSetting.strHWSource;
    return 0;
}

MS_S32 DRV_CAM_AF_SetHwPreFilter(cam_af_handle_t *handle, CusAFPreFilter_t *strHWPreFilter)
{
    handle->UserSetting.strHWPreFilter = *strHWPreFilter;

    if (handle->bInited == E_MS_TRUE)
        return MI_ISP_CUS3A_SetAFPreFilter(handle->nDev, handle->nCh, strHWPreFilter);

    return 0;
}

MS_S32 DRV_CAM_AF_GetHwPreFilter(cam_af_handle_t *handle, CusAFPreFilter_t *strHWPreFilter)
{
    *strHWPreFilter = handle->UserSetting.strHWPreFilter;
    return 0;
}

MS_S32 DRV_CAM_AF_SetHwYMap(cam_af_handle_t *handle, CusAFYMap_t *strHWYMap)
{
    handle->UserSetting.strHWYMap = *strHWYMap;

    if (handle->bInited == E_MS_TRUE)
        return MI_ISP_CUS3A_SetAFYMap(handle->nDev, handle->nCh, strHWYMap);

    return 0;
}

MS_S32 DRV_CAM_AF_GetHwYMap(cam_af_handle_t *handle, CusAFYMap_t *strHWYMap)
{
    *strHWYMap = handle->UserSetting.strHWYMap;
    return 0;
}

MS_S32 DRV_CAM_AF_SetHwLdg(cam_af_handle_t *handle, CusAFLdg_t *strHWLdg)
{
    handle->UserSetting.strHWLdg = *strHWLdg;

    if (handle->bInited == E_MS_TRUE)
        return MI_ISP_CUS3A_SetAFLdg(handle->nDev, handle->nCh, strHWLdg);

    return 0;
}

MS_S32 DRV_CAM_AF_GetHwLdg(cam_af_handle_t *handle, CusAFLdg_t *strHWLdg)
{
    *strHWLdg = handle->UserSetting.strHWLdg;
    return 0;
}

MS_S32 DRV_CAM_AF_SetHwPeakMode(cam_af_handle_t *handle, CusAFPeakMode_t *strHWPeakMode)
{
    handle->UserSetting.strHWPeakMode = *strHWPeakMode;

    if (handle->bInited == E_MS_TRUE)
        return MI_ISP_CUS3A_SetAFPeakMode(handle->nDev, handle->nCh, strHWPeakMode);

    return 0;
}

MS_S32 DRV_CAM_AF_GetHwPeakMode(cam_af_handle_t *handle, CusAFPeakMode_t *strHWPeakMode)
{
    *strHWPeakMode = handle->UserSetting.strHWPeakMode;
    return 0;
}

MS_S32 DRV_CAM_AF_SetAttr(cam_af_handle_t *handle, MI_ISP_AF_AttrType_t *strAttr)
{
    if ((strAttr->eType == E_SS_AF_OP_TYP_MANUAL)
        && ((strAttr->u16ManualMotorPos < handle->UserSetting.strMotor.u16MinMotorPos)
            || (strAttr->u16ManualMotorPos > handle->UserSetting.strMotor.u16MaxMotorPos)))
    {
        AF_ERR(415, "Error paramters!! u16ManualMotorPos = %d, u16MinMotorPos = %d, u16MaxMotorPos = %d \n",
               strAttr->u16ManualMotorPos, handle->UserSetting.strMotor.u16MinMotorPos,
               handle->UserSetting.strMotor.u16MaxMotorPos);
        return -1;
    }

    handle->UserSetting.strAttr = *strAttr;
    handle->pAF_Trigger(handle);
    return 0;
}

MS_S32 DRV_CAM_AF_GetAttr(cam_af_handle_t *handle, MI_ISP_AF_AttrType_t *strAttr)
{
    *strAttr = handle->UserSetting.strAttr;
    return 0;
}

MS_S32 DRV_CAM_AF_SetMotor(cam_af_handle_t *handle, MI_ISP_AF_MotorType_t *strMotor)
{
    if ((strMotor->u16MinMotorPos < handle->strMotorHWLimit.u16MinMotorPos)
        || (strMotor->u16MinMotorPos > handle->strMotorHWLimit.u16MaxMotorPos)
        || (strMotor->u16MaxMotorPos < handle->strMotorHWLimit.u16MinMotorPos)
        || (strMotor->u16MaxMotorPos > handle->strMotorHWLimit.u16MaxMotorPos)
        || (strMotor->u16MinMotorPos > strMotor->u16MaxMotorPos))
    {
        AF_ERR(442,
               "Error paramters!! u16MinMotorPos = %d, u16MaxMotorPos = %d, u16HWMinMotorPos = %d, u16HWMaxMotorPos = %d \n",
               strMotor->u16MinMotorPos, strMotor->u16MaxMotorPos, handle->strMotorHWLimit.u16MinMotorPos,
               handle->strMotorHWLimit.u16MaxMotorPos);
        return -1;
    }

    if ((strMotor->u16MinMotorStep < handle->strMotorHWLimit.u16MinMotorStep)
        || (strMotor->u16MinMotorStep > handle->strMotorHWLimit.u16MaxMotorStep)
        || (strMotor->u16MaxMotorStep < handle->strMotorHWLimit.u16MinMotorStep)
        || (strMotor->u16MaxMotorStep > handle->strMotorHWLimit.u16MaxMotorStep)
        || (strMotor->u16MinMotorStep > strMotor->u16MaxMotorStep))
    {
        AF_ERR(456,
               "Error paramters!! u16MinMotorStep = %d, u16MaxMotorStep = %d, u16HWMinMotorStep = %d, u16HWMaxMotorStep = %d \n",
               strMotor->u16MinMotorStep, strMotor->u16MaxMotorStep, handle->strMotorHWLimit.u16MinMotorStep,
               handle->strMotorHWLimit.u16MaxMotorStep);
        return -1;
    }

    handle->UserSetting.strMotor = *strMotor;
    handle->pAF_Trigger(handle);
    return 0;
}

MS_S32 DRV_CAM_AF_GetMotor(cam_af_handle_t *handle, MI_ISP_AF_MotorType_t *strMotor)
{
    *strMotor = handle->UserSetting.strMotor;
    return 0;
}

MS_S32 DRV_CAM_AF_SetAccWeight(cam_af_handle_t *handle, MI_ISP_AF_AccWeightType_t *strAccWeight)
{
    if (strAccWeight->u8WinNumY > 1)
    {
        if ((handle->UserSetting.strHWWin.mode == AF_ROI_MODE_NORMAL)
            || (strAccWeight->u8WinNumY > handle->UserSetting.strHWWin.u32_vertical_block_number))
        {
            AF_ERR(480, "Error paramters!! u8WinNumY = %d, eMode = %d, u32VerticalBlockNumber = %d \n",
                   strAccWeight->u8WinNumY, handle->UserSetting.strHWWin.mode,
                   handle->UserSetting.strHWWin.u32_vertical_block_number);
            return -1;
        }
    }

    if (strAccWeight->u8WinNumX > 16 || strAccWeight->u8WinNumY > 16)
        return -1;

    handle->UserSetting.strAccWeight = *strAccWeight;
    handle->pAF_Trigger(handle);
    return 0;
}

MS_S32 DRV_CAM_AF_GetAccWeight(cam_af_handle_t *handle, MI_ISP_AF_AccWeightType_t *strAccWeight)
{
    *strAccWeight = handle->UserSetting.strAccWeight;
    return 0;
}

MS_S32 DRV_CAM_AF_SetOneShot(cam_af_handle_t *handle, MI_ISP_AF_OneShotType_t *strOneShot)
{
    if ((strOneShot->u16MotorStep < handle->UserSetting.strMotor.u16MinMotorStep)
        || (strOneShot->u16MotorStep > handle->UserSetting.strMotor.u16MaxMotorStep))
    {
        AF_ERR(503, "Error paramters!! u16MotorStep = %d, u16MinMotorStep = %d, u16MaxMotorStep = %d \n",
               strOneShot->u16MotorStep, handle->UserSetting.strMotor.u16MinMotorStep,
               handle->UserSetting.strMotor.u16MaxMotorStep);
        return -1;
    }

    handle->UserSetting.strOneShot = *strOneShot;
    if (handle->UserSetting.strAttr.eAlgo == E_SS_AF_ALGO_ONESHOT)
        handle->pAF_Trigger(handle);
    return 0;
}

MS_S32 DRV_CAM_AF_GetOneShot(cam_af_handle_t *handle, MI_ISP_AF_OneShotType_t *strOneShot)
{
    *strOneShot = handle->UserSetting.strOneShot;
    return 0;
}

MS_S32 DRV_CAM_AF_SetSceneChange(cam_af_handle_t *handle, MI_ISP_AF_SceneChangeType_t *strSceneChange)
{
    handle->UserSetting.strSceneChange = *strSceneChange;
    if (handle->UserSetting.strAttr.eAlgo == E_SS_AF_ALGO_CONTINUOUS)
        handle->pAF_Trigger(handle);

    return 0;
}

MS_S32 DRV_CAM_AF_GetSceneChange(cam_af_handle_t *handle, MI_ISP_AF_SceneChangeType_t *strSceneChange)
{
    *strSceneChange = handle->UserSetting.strSceneChange;
    return 0;
}

MS_S32 DRV_CAM_AF_SetSearchStart(cam_af_handle_t *handle, MI_ISP_AF_SearchStartType_t *strSearchStart)
{
    if ((strSearchStart->u16SearchMotorStep < handle->UserSetting.strMotor.u16MinMotorStep)
        || (strSearchStart->u16SearchMotorStep > handle->UserSetting.strMotor.u16MaxMotorStep))
    {
        AF_ERR(544, "Error paramters!! u16SearchMotorStep = %d, u16MinMotorStep = %d, u16MaxMotorStep = %d \n",
               strSearchStart->u16SearchMotorStep, handle->UserSetting.strMotor.u16MinMotorStep,
               handle->UserSetting.strMotor.u16MaxMotorStep);
        return -1;
    }

    if ((strSearchStart->u16SearchMotorDirByPosTh < handle->UserSetting.strMotor.u16MinMotorPos)
        || (strSearchStart->u16SearchMotorDirByPosTh > handle->UserSetting.strMotor.u16MaxMotorPos))
    {
        AF_ERR(553, "Error paramters!! u16SearchMotorDirByPosTh = %d, u16MinMotorPos = %d, u16MaxMotorPos = %d \n",
               strSearchStart->u16SearchMotorDirByPosTh, handle->UserSetting.strMotor.u16MinMotorPos,
               handle->UserSetting.strMotor.u16MaxMotorPos);
        return -1;
    }

    handle->UserSetting.strSearchStart = *strSearchStart;
    if (handle->UserSetting.strAttr.eAlgo == E_SS_AF_ALGO_CONTINUOUS)
        handle->pAF_Trigger(handle);
    return 0;
}

MS_S32 DRV_CAM_AF_GetSearchStart(cam_af_handle_t *handle, MI_ISP_AF_SearchStartType_t *strSearchStart)
{
    *strSearchStart = handle->UserSetting.strSearchStart;
    return 0;
}

MS_S32 DRV_CAM_AF_SetSearch(cam_af_handle_t *handle, MI_ISP_AF_SearchType_t *strSearch)
{
    handle->UserSetting.strSearch = *strSearch;
    if (handle->UserSetting.strAttr.eAlgo == E_SS_AF_ALGO_CONTINUOUS)
        handle->pAF_Trigger(handle);

    return 0;
}

MS_S32 DRV_CAM_AF_GetSearch(cam_af_handle_t *handle, MI_ISP_AF_SearchType_t *strSearch)
{
    *strSearch = handle->UserSetting.strSearch;
    return 0;
}

MS_S32 DRV_CAM_AF_GetVersionInfo(cam_af_handle_t *handle, MI_ISP_AF_VerInfoType_t *strAfVerInfo)
{
    memcpy(strAfVerInfo, &handle->strAfVerInfo, sizeof(MI_ISP_AF_VerInfoType_t));
    return 0;
}

void DRV_CAM_AF_MotorMoveByDirAndStep(cam_af_handle_t *handle)
{
    MS_U16 CurPos = handle->u16CurPos;
    MS_U16 Step = handle->u16Step;
    MS_S8 Dir = handle->s8Dir;
    MS_U16 MaxMotorPos = handle->UserSetting.strMotor.u16MaxMotorPos;
    MS_U16 MinMotorPos = handle->UserSetting.strMotor.u16MinMotorPos;
    MS_U16 MaxMotorStep = handle->UserSetting.strMotor.u16MaxMotorStep;

    Step = AF_MIN(Step, MaxMotorStep);

    handle->u16TarPos = AF_CLIP(CurPos + Dir * Step, MinMotorPos, MaxMotorPos);
}

void DRV_CAM_AF_MotorMoveToTargetPos(cam_af_handle_t *handle, MS_U16 TargetPos, MS_U16 MaxMotorStep)
{
    MS_U16 CurPos = handle->u16CurPos;
    MS_U16 Step = AF_ABS(TargetPos - CurPos);
    MS_S8 Dir = (TargetPos > CurPos) ? 1 : -1;
    MS_U16 MaxMotorPos = handle->UserSetting.strMotor.u16MaxMotorPos;
    MS_U16 MinMotorPos = handle->UserSetting.strMotor.u16MinMotorPos;

    handle->u16TarPos = AF_CLIP(CurPos + Dir * AF_MIN(Step, MaxMotorStep), MinMotorPos, MaxMotorPos);
}

void DRV_CAM_AF_MotorMoveToDefaultTargetPos(cam_af_handle_t *handle, MS_U16 TargetPos, MS_U16 MaxMotorStep)
{
    MS_U16 CurPos = handle->AfInputParameter->CurPos;
    MS_U16 Step = AF_DIFF(TargetPos, CurPos);
    MS_S8 Dir = (TargetPos > CurPos) ? 1 : -1;

    handle->u16TarPos = AF_CLIP(CurPos + Dir * AF_MIN(Step, MaxMotorStep), 0, handle->UserSetting.strMotor.u16MaxMotorPos);
}

void DRV_CAM_AF_MotorUpdateStatus(cam_af_handle_t *handle)
{
    if ((handle->u16CurPos >= handle->UserSetting.strMotor.u16MinMotorPos)
        && (handle->u16CurPos <= handle->UserSetting.strMotor.u16MaxMotorPos))
    {
        handle->bCurPosInRange = E_MS_TRUE;
    }
    else
    {
        handle->bCurPosInRange = E_MS_FALSE;
    }

    if ((handle->u16CurPos == handle->UserSetting.strMotor.u16MinMotorPos)
        || (handle->u16CurPos == handle->UserSetting.strMotor.u16MaxMotorPos))
    {
        handle->bCurPosIsBoundary = E_MS_TRUE;
    }
    else
    {
        handle->bCurPosIsBoundary = E_MS_FALSE;
    }
}

void DRV_CAM_AF_MotorUpdateHistPos(cam_af_handle_t *handle)
{
    MS_U8 i;

    for (i = AF_HIST_NUM - 1; i > 0; i--)
        handle->u16HistPos[i] = handle->u16HistPos[i - 1];

    handle->u16HistPos[0] = handle->u16CurPos;
}

void DRV_CAM_AF_MotorUpdateEverPos(cam_af_handle_t *handle)
{
    if (handle->u16CurPos < handle->u16EverMinPos)
        handle->u16EverMinPos = handle->u16CurPos;
    if (handle->u16CurPos > handle->u16EverMaxPos)
        handle->u16EverMaxPos = handle->u16CurPos;
}

void DRV_CAM_AF_MotorResetEverPos(cam_af_handle_t *handle)
{
    handle->u16EverMinPos = handle->UserSetting.strMotor.u16MaxMotorPos;
    handle->u16EverMaxPos = handle->UserSetting.strMotor.u16MinMotorPos;
}

void DRV_CAM_AF_AccUpdateAllValue(cam_af_handle_t *handle)
{
    MS_U8 i, j;

    for (i = 0; i < handle->UserSetting.strAccWeight.u8WinNumY; i++)
    {
        for (j = 0; j < handle->UserSetting.strAccWeight.u8WinNumX; j++)
        {
            MS_U8 index = i * 16 + j;

            handle->u32IIRH_All[index] =
                (handle->AfInputParameter->af_stats->stParaAPI[i].high_iir[j * 5 + 4] << 24)
                + (handle->AfInputParameter->af_stats->stParaAPI[i].high_iir[j * 5 + 3] << 16)
                + (handle->AfInputParameter->af_stats->stParaAPI[i].high_iir[j * 5 + 2] << 8)
                + (handle->AfInputParameter->af_stats->stParaAPI[i].high_iir[j * 5 + 1]);

            handle->u32IIRL_All[index] =
                (handle->AfInputParameter->af_stats->stParaAPI[i].low_iir[j * 5 + 4] << 24)
                + (handle->AfInputParameter->af_stats->stParaAPI[i].low_iir[j * 5 + 3] << 16)
                + (handle->AfInputParameter->af_stats->stParaAPI[i].low_iir[j * 5 + 2] << 8)
                + (handle->AfInputParameter->af_stats->stParaAPI[i].low_iir[j * 5 + 1]);

            handle->u32SBLV_All[index] =
                (handle->AfInputParameter->af_stats->stParaAPI[i].sobel_v[j * 5 + 4] << 24)
                + (handle->AfInputParameter->af_stats->stParaAPI[i].sobel_v[j * 5 + 3] << 16)
                + (handle->AfInputParameter->af_stats->stParaAPI[i].sobel_v[j * 5 + 2] << 8)
                + (handle->AfInputParameter->af_stats->stParaAPI[i].sobel_v[j * 5 + 1]);

            handle->u32SBLH_All[index] =
                (handle->AfInputParameter->af_stats->stParaAPI[i].sobel_h[j * 5 + 4] << 24)
                + (handle->AfInputParameter->af_stats->stParaAPI[i].sobel_h[j * 5 + 3] << 16)
                + (handle->AfInputParameter->af_stats->stParaAPI[i].sobel_h[j * 5 + 2] << 8)
                + (handle->AfInputParameter->af_stats->stParaAPI[i].sobel_h[j * 5 + 1]);

            handle->u32Luma_All[index] =
                (handle->AfInputParameter->af_stats->stParaAPI[i].luma_iir[j * 5 + 4] << 24)
                + (handle->AfInputParameter->af_stats->stParaAPI[i].luma_iir[j * 5 + 3] << 16)
                + (handle->AfInputParameter->af_stats->stParaAPI[i].luma_iir[j * 5 + 2] << 8)
                + (handle->AfInputParameter->af_stats->stParaAPI[i].luma_iir[j * 5 + 1]);

            handle->u32YSat_All[index] =
                (handle->AfInputParameter->af_stats->stParaAPI[i].ysat[j * 4 + 2] << 16)
                + (handle->AfInputParameter->af_stats->stParaAPI[i].ysat[j * 4 + 1] << 8)
                + (handle->AfInputParameter->af_stats->stParaAPI[i].ysat[j * 4 + 0]);

            AF_DBG(0x4, 774,
                   "u16HistPos[AF_ACC_DELAY] = %d, index = %d, u32IIRH_All = %04d, u32IIRL_All = %04d, u32SBLV_All = %0d, u32SBLH_All = %04d, u32Luma_All = %04d \n",
                   handle->u16HistPos[2], index, handle->u32IIRH_All[index], handle->u32IIRL_All[index],
                   handle->u32SBLV_All[index], handle->u32SBLH_All[index], handle->u32Luma_All[index]);
        }
    }
}

static MS_U64 AF_BlendLowLux(MS_U64 Acc, MS_U64 LowLuxAcc, MS_U32 SensorGain, MS_U32 Th)
{
    if (SensorGain >= Th * 2)
        return LowLuxAcc;
    if (SensorGain >= Th)
        return (Acc * (Th * 2 - SensorGain) + LowLuxAcc * (SensorGain - Th)) / (Th + 1);

    return Acc;
}

void DRV_CAM_AF_AccUpdateOneValue(cam_af_handle_t *handle)
{
    MS_U8 i, j;
    MS_U8 WinWgt;
    MS_U16 SumWinWgt = 0;
    MS_U32 *AccPtr = DRV_CAM_AF_AccGetAccPtr(handle, 1, handle->UserSetting.strSearchStart.eSearchAccSel);
    MS_U32 NowAcc = AccPtr[0];
    MS_U32 LowLuxTh;
    MS_U32 SensorGain;
    MS_S32 Area;
    MS_S32 CenterX;
    MS_S32 DiffX;
    float FaceFV;
    MI_ISP_AF_AccSelType_e AccSel;
    MI_ISP_AE_ExpoInfoType_t aeExpoInfor;
    MI_ISP_AF_StatusType_t *pStatus = &handle->UserSetting.strStatus;

    memset(&aeExpoInfor, 0, sizeof(aeExpoInfor));
    MI_ISP_AE_QueryExposureInfo(handle->nDev, handle->nCh, &aeExpoInfor);

    handle->u64IIRH = 0;
    handle->u64IIRL = 0;
    handle->u64SBLV = 0;
    handle->u64SBLH = 0;
    handle->u64Luma = 0;

    for (i = 0; i < handle->UserSetting.strAccWeight.u8WinNumY; i++)
    {
        for (j = 0; j < handle->UserSetting.strAccWeight.u8WinNumX; j++)
        {
            MS_U8 index = i * 16 + j;

            if (handle->UserSetting.strAccWeight.bEqualWinWgt == E_SS_AF_TRUE)
                WinWgt = 1;
            else
                WinWgt = handle->UserSetting.strAccWeight.u8WinWgt[i * 16 + j];

            if (AF_FACE_VALID(handle))
            {
                handle->u64IIRH = handle->u32IIRH_All[1];
                handle->u64IIRL = handle->u32IIRL_All[1];
                handle->u64SBLV = handle->u32SBLV_All[1];
                handle->u64SBLH = handle->u32SBLH_All[1];
            }
            else
            {
                handle->u64IIRH += (MS_U64)handle->u32IIRH_All[index] * WinWgt;
                handle->u64IIRL += (MS_U64)handle->u32IIRL_All[index] * WinWgt;
                handle->u64SBLV += (MS_U64)handle->u32SBLV_All[index] * WinWgt;
                handle->u64SBLH += (MS_U64)handle->u32SBLH_All[index] * WinWgt;
            }
            if (WinWgt != 0)
                handle->u64Luma += handle->u32Luma_All[index];

            SumWinWgt += WinWgt;
        }
    }

    if (SumWinWgt == 0)
        SumWinWgt = 1;
    handle->u64IIRH = handle->u64IIRH / SumWinWgt;
    handle->u64IIRL = handle->u64IIRL / SumWinWgt;
    handle->u64SBLV = handle->u64SBLV / SumWinWgt;
    handle->u64SBLH = handle->u64SBLH / SumWinWgt;

    switch (handle->UserSetting.strAdjustIII.eSearchLowLuxAccSel)
    {
        case E_SS_AF_ACC_IIRH:
            handle->u64LowLuxAcc = handle->u64IIRH;
            break;
        case E_SS_AF_ACC_IIRL:
            handle->u64LowLuxAcc = handle->u64IIRL;
            break;
        case E_SS_AF_ACC_SBLV:
            handle->u64LowLuxAcc = handle->u64SBLV;
            break;
        case E_SS_AF_ACC_SBLH:
            handle->u64LowLuxAcc = handle->u64SBLH;
            break;
        default:
            break;
    }

    SensorGain = aeExpoInfor.stExpoValueLong.u32SensorGain;
    LowLuxTh = handle->UserSetting.strAdjustIII.u16BlendLowLuxFilterTh;
    AccSel = AF_FACE_VALID(handle) ? handle->UserSetting.strAdjustIII.eFDAccSel
                                   : handle->UserSetting.strAdjustIII.eNoFDAccSel;
    switch (AccSel)
    {
        case E_SS_AF_ACC_IIRH:
            handle->u64IIRH = AF_BlendLowLux(handle->u64IIRH, handle->u64LowLuxAcc, SensorGain, LowLuxTh);
            break;
        case E_SS_AF_ACC_IIRL:
            handle->u64IIRL = AF_BlendLowLux(handle->u64IIRL, handle->u64LowLuxAcc, SensorGain, LowLuxTh);
            break;
        case E_SS_AF_ACC_SBLV:
            handle->u64SBLV = AF_BlendLowLux(handle->u64SBLV, handle->u64LowLuxAcc, SensorGain, LowLuxTh);
            break;
        case E_SS_AF_ACC_SBLH:
            handle->u64SBLH = AF_BlendLowLux(handle->u64SBLH, handle->u64LowLuxAcc, SensorGain, LowLuxTh);
            break;
        default:
            break;
    }

    if (handle->UserSetting.strAccWeight.bIIRHBlendEn)
    {
        handle->u64IIRH = (handle->u64IIRH * handle->UserSetting.strAccWeight.u8IIRHWgt_FirstBlendIIRL
                           + handle->u64IIRL * (256 - handle->UserSetting.strAccWeight.u8IIRHWgt_FirstBlendIIRL) + 128)
                          >> 8;
        handle->u64IIRH = (handle->u64IIRH * handle->UserSetting.strAccWeight.u8IIRHWgt_SecondBlendSBLV
                           + handle->u64SBLV * (256 - handle->UserSetting.strAccWeight.u8IIRHWgt_SecondBlendSBLV) + 128)
                          >> 8;
        handle->u64IIRH = (handle->u64IIRH * handle->UserSetting.strAccWeight.u8IIRHWgt_ThirdBlendSBLH
                           + handle->u64SBLH * (256 - handle->UserSetting.strAccWeight.u8IIRHWgt_ThirdBlendSBLH) + 128)
                          >> 8;
    }

    if (pStatus->u8FirstSearchPeakDone == 0)
        AF_LOG(0x1000, "CurPos = %d,IIRH = %04llu,IIRL = %04llu,SBLV = %04llu,SBLH = %04llu,Luma = %04llu\n",
               handle->u16HistPos[0], handle->u64IIRH, handle->u64IIRL, handle->u64SBLV, handle->u64SBLH,
               handle->u64Luma);

    Area = (MS_U16)(handle->UserSetting.strHWWin.stParaAPI[1].u32EndY - handle->UserSetting.strHWWin.stParaAPI[1].u32StartY)
           * (MS_U16)(handle->UserSetting.strHWWin.stParaAPI[1].u32EndX - handle->UserSetting.strHWWin.stParaAPI[1].u32StartX);
    if (Area == 0)
        Area = 1;

    CenterX = (handle->UserSetting.strFDAFInfo.u16MinX + handle->UserSetting.strFDAFInfo.u16MaxX) >> 1;
    DiffX = AF_DIFF(CenterX, 512);
    FaceFV = (float)NowAcc / (float)Area * 1000000.0f;
    FaceFV = (float)DiffX * FaceFV * (float)handle->UserSetting.strAdjustIII.u8CompensationRatio / 10240.0f + FaceFV;

    pStatus->u32PreFaceFV = pStatus->u32FaceFV;
    pStatus->u32FaceFV = (MS_U32)FaceFV;
    pStatus->u32PreFaceLuma = pStatus->u32FaceLuma;
    pStatus->u32FaceLuma = (handle->u32Luma_All[1] + ((MS_U32)Area >> 1)) / (MS_U32)Area;
    handle->u64Luma = handle->u64Luma / (MS_U32)Area;

    handle->u32NowFVValue_IIRH = 0;
    handle->u32NowFVValue_IIRL = 0;
    handle->u32NowFVValue_SBLV = 0;
    handle->u32NowFVValue_SBLH = 0;
    for (i = 2; i < AF_WIN_NUM; i++)
    {
        handle->u32NowFVValue_IIRH += handle->u32IIRH_All[i];
        handle->u32NowFVValue_IIRL += handle->u32IIRL_All[i];
        handle->u32NowFVValue_SBLV += handle->u32SBLV_All[i];
        handle->u32NowFVValue_SBLH += handle->u32SBLH_All[i];
    }

    AF_DBG(0x8, 1156,
           "u16HistPos[AF_ACC_DELAY] = %d, u64IIRH = %04llu, u64IIRL = %04llu, u64SBLV = %04llu, u64SBLH = %04llu, u64Luma = %04llu \n",
           handle->u16HistPos[2], handle->u64IIRH, handle->u64IIRL, handle->u64SBLV, handle->u64SBLH, handle->u64Luma);
    AF_LOG(0x1000, "a %d b %d c %d,%d,%d,%d d %d e %04llu f %04llu g %d,j %04llu,k %04llu,l %04llu n %d\n",
           pStatus->u32FaceFV, pStatus->u32FaceArea, handle->UserSetting.strHWWin.stParaAPI[1].u32StartX,
           handle->UserSetting.strHWWin.stParaAPI[1].u32StartY, handle->UserSetting.strHWWin.stParaAPI[1].u32EndX,
           handle->UserSetting.strHWWin.stParaAPI[1].u32EndY, handle->u16HistPos[0], handle->u64IIRH, handle->u64SBLV,
           handle->eFSMState, handle->u64Luma, handle->u64SBLH, handle->u64IIRL,
           handle->UserSetting.strAWBInfo.u16CurAWBCT);
}

void *DRV_CAM_AF_AccGetAccPtr(cam_af_handle_t *handle, MS_U8 AccFormat, MI_ISP_AF_AccSelType_e AccSel)
{
    void *AccPtr = handle->u32IIRH_All;

    if (AccFormat == 0)
    {
        switch (AccSel)
        {
            case E_SS_AF_ACC_IIRH:
                AccPtr = handle->u32IIRH_All;
                break;
            case E_SS_AF_ACC_IIRL:
                AccPtr = handle->u32IIRL_All;
                break;
            case E_SS_AF_ACC_SBLV:
                AccPtr = handle->u32SBLV_All;
                break;
            case E_SS_AF_ACC_SBLH:
                AccPtr = handle->u32SBLH_All;
                break;
            case E_SS_AF_ACC_LUMA:
                AccPtr = handle->u32Luma_All;
                break;
            default:
                AccPtr = handle->u32IIRH_All;
                break;
        }
    }
    else if (AccFormat == 1)
    {
        switch (AccSel)
        {
            case E_SS_AF_ACC_IIRH:
                AccPtr = handle->u32HistIIRH;
                break;
            case E_SS_AF_ACC_IIRL:
                AccPtr = handle->u32HistIIRL;
                break;
            case E_SS_AF_ACC_SBLV:
                AccPtr = handle->u32HistSBLV;
                break;
            case E_SS_AF_ACC_SBLH:
                AccPtr = handle->u32HistSBLH;
                break;
            case E_SS_AF_ACC_LUMA:
                AccPtr = handle->u32HistLUMA;
                break;
            default:
                AccPtr = handle->u32HistIIRH;
                break;
        }
    }

    return AccPtr;
}

void DRV_CAM_AF_AccUpdatePreAllValue(cam_af_handle_t *handle, MI_ISP_AF_AccSelType_e AccSel)
{
    MS_U32 *PreAeAcc = handle->u32Luma_All;
    MS_U32 *PreAfAcc = DRV_CAM_AF_AccGetAccPtr(handle, 0, AccSel);
    MS_U8 i, j;

    handle->ePreAfAccSel = AccSel;
    for (i = 0; i < handle->UserSetting.strAccWeight.u8WinNumY; i++)
    {
        for (j = 0; j < handle->UserSetting.strAccWeight.u8WinNumX; j++)
        {
            MS_U8 index = i * 16 + j;

            handle->u32PreAeAcc_All[index] = PreAeAcc[index];
            handle->u32PreAfAcc_All[index] = PreAfAcc[index];
        }
    }
}

void DRV_CAM_AF_AccResetPreAllValue(cam_af_handle_t *handle)
{
    MS_U8 i, j;

    handle->ePreAfAccSel = E_SS_AF_ACC_MAX;
    for (i = 0; i < handle->UserSetting.strAccWeight.u8WinNumY; i++)
    {
        for (j = 0; j < handle->UserSetting.strAccWeight.u8WinNumX; j++)
        {
            MS_U8 index = i * 16 + j;

            handle->u32PreAeAcc_All[index] = 0;
            handle->u32PreAfAcc_All[index] = 0;
        }
    }
}

void DRV_CAM_AF_AccUpdateFocusAllValue(cam_af_handle_t *handle, MI_ISP_AF_AccSelType_e AccSel)
{
    MS_U32 *FocusAeAcc = handle->u32Luma_All;
    MS_U32 *FocusAfAcc = DRV_CAM_AF_AccGetAccPtr(handle, 0, AccSel);
    MS_U8 i, j;

    handle->eFocusAfAccSel = AccSel;
    for (i = 0; i < handle->UserSetting.strAccWeight.u8WinNumY; i++)
    {
        for (j = 0; j < handle->UserSetting.strAccWeight.u8WinNumX; j++)
        {
            MS_U8 index = i * 16 + j;

            handle->u32FocusAeAcc_All[index] = FocusAeAcc[index];
            handle->u32FocusAfAcc_All[index] = FocusAfAcc[index];
        }
    }
}

void DRV_CAM_AF_AccResetFocusAllValue(cam_af_handle_t *handle)
{
    MS_U8 i, j;

    handle->eFocusAfAccSel = E_SS_AF_ACC_MAX;
    for (i = 0; i < handle->UserSetting.strAccWeight.u8WinNumY; i++)
    {
        for (j = 0; j < handle->UserSetting.strAccWeight.u8WinNumX; j++)
        {
            MS_U8 index = i * 16 + j;

            handle->u32FocusAeAcc_All[index] = 0;
            handle->u32FocusAfAcc_All[index] = 0;
        }
    }
}

void DRV_CAM_AF_AccUpdateHistOneValue(cam_af_handle_t *handle)
{
    MS_U8 i;

    for (i = AF_HIST_NUM - 1; i > 0; i--)
    {
        handle->u32HistIIRH[i] = handle->u32HistIIRH[i - 1];
        handle->u32HistIIRL[i] = handle->u32HistIIRL[i - 1];
        handle->u32HistSBLV[i] = handle->u32HistSBLV[i - 1];
        handle->u32HistSBLH[i] = handle->u32HistSBLH[i - 1];
        handle->u32HistLUMA[i] = handle->u32HistLUMA[i - 1];
        handle->u32HistStep[i] = handle->u32HistStep[i - 1];
    }

    handle->u32HistIIRH[0] = handle->u64IIRH;
    handle->u32HistIIRL[0] = handle->u64IIRL;
    handle->u32HistSBLV[0] = handle->u64SBLV;
    handle->u32HistSBLH[0] = handle->u64SBLH;
    handle->u32HistLUMA[0] = handle->u64Luma;
    handle->u32HistStep[0] = AF_DIFF(handle->u16HistPos[0], handle->u16HistPos[1]);
}

void DRV_CAM_AF_AccResetHistOneValue(cam_af_handle_t *handle)
{
    MS_U8 i;

    for (i = 0; i < AF_HIST_NUM; i++)
    {
        handle->u32HistIIRH[i] = 0;
        handle->u32HistIIRL[i] = 0;
        handle->u32HistSBLV[i] = 0;
        handle->u32HistSBLH[i] = 0;
        handle->u32HistLUMA[i] = 0;
        handle->u32HistStep[i] = 0;
    }
}

void DRV_CAM_AF_AccUpdateLocalOneValue(cam_af_handle_t *handle, MI_ISP_AF_AccSelType_e AccSel)
{
    MS_U32 *AccPtr = DRV_CAM_AF_AccGetAccPtr(handle, 1, AccSel);
    MS_U32 *HistIIRH = DRV_CAM_AF_AccGetAccPtr(handle, 1, E_SS_AF_ACC_IIRH);
    MS_U32 *HistSBLV = DRV_CAM_AF_AccGetAccPtr(handle, 1, E_SS_AF_ACC_SBLV);
    MS_U32 *HistSBLH = DRV_CAM_AF_AccGetAccPtr(handle, 1, E_SS_AF_ACC_SBLH);
    MS_U32 IIRH = ((MS_U32 *)DRV_CAM_AF_AccGetAccPtr(handle, 0, E_SS_AF_ACC_IIRH))[1];
    MS_U32 IIRL = ((MS_U32 *)DRV_CAM_AF_AccGetAccPtr(handle, 0, E_SS_AF_ACC_IIRL))[1];
    MS_U32 SBLV = ((MS_U32 *)DRV_CAM_AF_AccGetAccPtr(handle, 0, E_SS_AF_ACC_SBLV))[1];
    MS_U32 SBLH = ((MS_U32 *)DRV_CAM_AF_AccGetAccPtr(handle, 0, E_SS_AF_ACC_SBLH))[1];
    MS_U32 NowAcc = AccPtr[0];
    MS_U32 PreAcc = AccPtr[1];
    MS_U32 SumSBL = HistSBLV[0] + HistSBLH[0];
    MS_U32 IIRH_SBHV = (SumSBL != 0) ? (HistIIRH[0] * 100 / SumSBL) : 0;
    MS_U8 AccDelay = handle->UserSetting.strAdjust.u8AfAccDelay;
    MS_U16 NowPos = handle->u16HistPos[AccDelay];
    MS_U16 PrePos = handle->u16HistPos[AccDelay + 1];
    MI_ISP_AF_StatusType_t *pStatus = &handle->UserSetting.strStatus;

    if (handle->bUpdateMaxPostValue == E_MS_TRUE)
    {
        handle->u32MaxPostAcc = NowAcc;
        handle->u16MaxPostAccPos = NowPos;
        handle->bUpdateMaxPostValue = E_MS_FALSE;
    }

    if (NowAcc > handle->u32MaxAcc)
    {
        AF_SetMaxAcc(handle, AccSel, NowAcc, IIRH, IIRL, SBLV, SBLH);
        handle->u16MaxAccPos = NowPos;
        handle->u32MaxPreAcc = PreAcc;
        handle->u16MaxPreAccPos = PrePos;

        handle->bUpdateMaxPostValue = E_MS_TRUE;
    }

    handle->u32MinAcc = AF_MIN(handle->u32MinAcc, NowAcc);
    handle->u32FakeMaxAcc = AF_MAX(handle->u32FakeMaxAcc, NowAcc);
    handle->u32MaxIIRH_SBHV = AF_MAX(handle->u32MaxIIRH_SBHV, IIRH_SBHV);

    if (handle->u16CurPos == handle->UserSetting.strMotor.u16MinMotorPos)
        handle->bEverIsMinBoundary = E_MS_TRUE;
    if (handle->u16CurPos == handle->UserSetting.strMotor.u16MaxMotorPos)
        handle->bEverIsMaxBoundary = E_MS_TRUE;

    handle->u32MaxFaceFV = AF_MAX(handle->u32MaxFaceFV, pStatus->u32FaceFV);
    pStatus->u32IIRL_Max = AF_MAX(pStatus->u32IIRL_Max, IIRL);
    pStatus->u32IIRH_Max = AF_MAX(pStatus->u32IIRH_Max, IIRH);
    pStatus->u32SBLH_Max = AF_MAX(pStatus->u32SBLH_Max, SBLH);
    pStatus->u32SBLV_Max = AF_MAX(pStatus->u32SBLV_Max, SBLV);
}

void DRV_CAM_AF_AccResetLocalOneValue(cam_af_handle_t *handle)
{
    handle->eLocalAfAccSel = E_SS_AF_ACC_MAX;
    handle->u32MaxAcc = 0;
    handle->u32MaxAcc1 = 0;
    handle->u32MaxAcc2 = 0;
    handle->u32MaxAcc3 = 0;
    handle->u16MaxAccPos = handle->UserSetting.strMotor.u16MinMotorPos;
    handle->u32MaxPreAcc = 0;
    handle->u16MaxPreAccPos = handle->UserSetting.strMotor.u16MinMotorPos;
    handle->u32MaxPostAcc = 0;
    handle->u16MaxPostAccPos = handle->UserSetting.strMotor.u16MinMotorPos;
    handle->bUpdateMaxPostValue = E_MS_FALSE;
    handle->u32MinAcc = 0xFFFFFFFF;
    handle->u32FakeMaxAcc = 0;
    handle->bEverAccDecrease = E_MS_FALSE;
    handle->u32MaxIIRH_SBHV = 0;
}

MS_U8 DRV_CAM_AF_AccCheckUnstable(cam_af_handle_t *handle, MS_U32 *ACC, MS_U32 *PreAcc, MS_U32 DiffTh, MS_U32 CntTh,
                                  MS_U32 FocusAFAE)
{
    MS_U8 ret;
    MS_U8 i, j;
    MS_U8 SumWinWgt = 0;
    MS_U8 GainIdx;
    MS_U32 DiffCnt = 0;
    MI_ISP_AE_ExpoInfoType_t aeExpoInfor;

    memset(&aeExpoInfor, 0, sizeof(aeExpoInfor));
    MI_ISP_AE_QueryExposureInfo(handle->nDev, handle->nCh, &aeExpoInfor);
    GainIdx = AF_GetGainIdx(((aeExpoInfor.stExpoValueLong.u32ISPGain * (aeExpoInfor.stExpoValueLong.u32SensorGain >> 10))
                             & 0x3FFFF)
                            >> 10);

    for (i = 0; i < handle->UserSetting.strAccWeight.u8WinNumY; i++)
    {
        for (j = 0; j < handle->UserSetting.strAccWeight.u8WinNumX; j++)
        {
            MS_U8 index = i * 16 + j;

            MS_U8 WinWgt = 1;

            if (FocusAFAE == 1)
                WinWgt = handle->UserSetting.strAdjust.u8TriggerWinWgt[index];

            DiffTh = DiffTh * handle->UserSetting.strAdjustII.u16FocusAfAccDiffTh_ByGain[GainIdx] / 100;

            if ((FocusAFAE != 1) && (index < 2))
                continue;

            SumWinWgt += WinWgt;
            if (AF_DIFF(ACC[index], PreAcc[index]) > (MS_U64)AF_MAX(ACC[index], PreAcc[index]) * DiffTh / 100)
                DiffCnt += WinWgt;
        }
    }

    ret = (DiffCnt > SumWinWgt * (CntTh * handle->UserSetting.strAdjustII.u16FocusAfAccCntTh_ByGain[GainIdx] / 100) / 100)
              ? 1
              : 0;
    if (ret)
    {
        if (FocusAFAE == 2)
            AF_LOG(0x1000, "AE DiffCnt %d\n", DiffCnt);
        else if (FocusAFAE == 3)
            AF_LOG(0x1000, "AF DiffCnt %d\n", DiffCnt);
    }

    {
        MS_U8 DiffRatio;
        MS_U8 DiffRatioInterval;
        MS_U8 DiffRatioNum[11] = {0};

        for (i = 0; i < handle->UserSetting.strAccWeight.u8WinNumY; i++)
        {
            for (j = 0; j < handle->UserSetting.strAccWeight.u8WinNumX; j++)
            {
                MS_U8 index = i * 16 + j;

                DiffRatio = (MS_U64)AF_DIFF(ACC[index], PreAcc[index]) * 100
                            / AF_MAX(AF_MAX(ACC[index], PreAcc[index]), 1);

                DiffRatioInterval = AF_MIN(DiffRatio / 5, 10);
                DiffRatioNum[DiffRatioInterval]++;
            }
        }

        for (i = 0; i < 11; i++)
        {
            DiffRatioNum[i] = DiffRatioNum[i] * 100
                              / AF_MAX(handle->UserSetting.strAccWeight.u8WinNumX * handle->UserSetting.strAccWeight.u8WinNumY, 1);
            if (DiffRatioNum[i] > 99)
                DiffRatioNum[i] = 99;
        }

        AF_DBG(0x10, 1807,
               "u16CurPos = %03d, [Diff(%%): Cnt(%%)] 0~9: %02d,%02d; 10~19: %02d,%02d; 20~29: %02d,%02d; 30~39: %02d,%02d; 40~49: %02d,%02d; >50: %02d \n",
               handle->u16CurPos, DiffRatioNum[0], DiffRatioNum[1], DiffRatioNum[2], DiffRatioNum[3], DiffRatioNum[4],
               DiffRatioNum[5], DiffRatioNum[6], DiffRatioNum[7], DiffRatioNum[8], DiffRatioNum[9], DiffRatioNum[10]);
    }

    return ret;
}

static MS_CAM_BOOL AF_FDMove(MS_U16 Min, MS_U16 PreMin, MS_U16 Max, MS_U16 PreMax, MS_U8 Th, MS_U8 *bMove)
{
    if (((Min > PreMin) && (Max > PreMax)) || ((Min < PreMin) && (Max < PreMax)))
    {
        *bMove = ((AF_DIFF(Min, PreMin) > Th) && (AF_DIFF(Max, PreMax) > Th)) ? 1 : 0;
        return E_MS_TRUE;
    }

    *bMove = 0;
    return E_MS_FALSE;
}

static MS_CAM_BOOL AF_FDOutOfStableArea(cam_af_handle_t *handle)
{
    MI_ISP_AF_FDAFInfoType_t *pInfo = &handle->UserSetting.strFDAFInfo;
    MI_U16 *pArea = handle->UserSetting.strFDAF.u16FDStableArea;

    return ((pInfo->u16MinX < pArea[0]) || (pInfo->u16MaxX > pArea[2]) || (pInfo->u16MinY < pArea[1])
            || (pInfo->u16MaxY > pArea[3]))
               ? E_MS_TRUE
               : E_MS_FALSE;
}

MS_U8 DRV_CAM_AF_CheckFDXMove(cam_af_handle_t *handle)
{
    MI_ISP_AF_FDAFInfoType_t *pInfo = &handle->UserSetting.strFDAFInfo;
    MS_U8 Th = AF_FDOutOfStableArea(handle) ? handle->UserSetting.strFDAF.u8FDCoorXOutStableTh
                                            : handle->UserSetting.strFDAF.u8FDCoorXInStableTh;
    MS_U8 ret;

    if (AF_FDMove(pInfo->u16MinX, pInfo->u16PreMinX, pInfo->u16MaxX, pInfo->u16PreMaxX, Th, &ret))
        AF_LOG(0x1000, "DiffX %d\n", AF_DIFF(pInfo->u16MinX, pInfo->u16PreMinX));

    return ret;
}

MS_U8 DRV_CAM_AF_CheckFDYMove(cam_af_handle_t *handle)
{
    MI_ISP_AF_FDAFInfoType_t *pInfo = &handle->UserSetting.strFDAFInfo;
    MS_U8 Th = AF_FDOutOfStableArea(handle) ? handle->UserSetting.strFDAF.u8FDCoorYOutStableTh
                                            : handle->UserSetting.strFDAF.u8FDCoorYInStableTh;
    MS_U8 ret;

    if (AF_FDMove(pInfo->u16MinY, pInfo->u16PreMinY, pInfo->u16MaxY, pInfo->u16PreMaxY, Th, &ret))
        AF_LOG(0x1000, "DiffY %d\n", AF_DIFF(pInfo->u16MinY, pInfo->u16PreMinY));

    return ret;
}

void DRV_CAM_AF_CheckFDFaceNoFaceSwitch(cam_af_handle_t *handle)
{
    MI_ISP_AF_StatusType_t *pStatus = &handle->UserSetting.strStatus;

    if (!AF_FACE_VALID(handle))
    {
        handle->u8FaceMode = 0;
        return;
    }

    if ((pStatus->u8UpdateFDCoor != 1) && AF_FSM_BUSY(handle))
        return;

    if (handle->u8FaceMode == 0)
    {
        handle->UserSetting.strFDAFInfo.u8FDStableCntTh = handle->UserSetting.strFDAF.u8FDStableCntTh / 6;
        pStatus->u8NoFaceToFaceMoveInAdvance = (pStatus->u8NoFaceToFace == 0) ? 1 : 0;
    }
    handle->u8FaceMode = 1;
}

MS_U8 DRV_CAM_AF_CheckSceneWaitFDStable(cam_af_handle_t *handle)
{
    MI_ISP_AF_StatusType_t *pStatus = &handle->UserSetting.strStatus;
    MI_ISP_AF_FDAFInfoType_t *pInfo = &handle->UserSetting.strFDAFInfo;
    MS_U8 CntTh = handle->UserSetting.strFDAF.u8FDStableCntTh;
    MS_U8 AreaTh = handle->UserSetting.strFDAF.u8FDAreaStableTh;
    MS_U8 bMoveX = DRV_CAM_AF_CheckFDXMove(handle);
    MS_U8 bMoveY = DRV_CAM_AF_CheckFDYMove(handle);
    MS_S32 AreaRatio = 100;
    MS_CAM_BOOL bStable;
    MS_U8 ret = 0;

    if (!AF_FACE_VALID(handle))
        return 0;
    if ((pStatus->u8UpdateFDCoor != 1) && AF_FSM_BUSY(handle))
        return 0;
    if (pInfo->u8FDStableCntTh == 0)
        return 0;

    if (pStatus->u32PreFaceArea != 0)
        AreaRatio = pStatus->u32FaceArea * 100 / pStatus->u32PreFaceArea;

    bStable = (pStatus->u32PreFaceArea == 0) || ((AreaRatio >= 100 - AreaTh) && (AreaRatio <= 100 + AreaTh));
    if (bMoveX || bMoveY || pStatus->u8FVDetectMotion)
        bStable = E_MS_FALSE;

    if (bStable)
        pInfo->u8FDStableCntTh--;
    else if (pInfo->u8FDStableCntTh < (CntTh >> 1))
        pInfo->u8FDStableCntTh += CntTh >> 1;
    else
        pInfo->u8FDStableCntTh = CntTh;

    if (pInfo->u8FDStableCntTh == 0)
    {
        pStatus->u16FDAFUnStableCnt = 0;
        AF_SetFaceWin(handle);
        ret = 1;
    }

    if (handle->eFSMState != E_AF_FSM_STATE_UNSTABLE_STOP)
    {
        handle->eFSMPreState = handle->eFSMState;
        handle->eFSMState = E_AF_FSM_STATE_UNSTABLE_STOP;
    }

    AF_LOG(0x1000, "WaitFDStable a %d b %d c %d d %d e %d f %d\n", pInfo->u8FDStableCntTh, AreaRatio,
           pStatus->u8FVDetectMotion, bMoveX, bMoveY, handle->UserSetting.strFDAEInfo.u8IsStable);

    return ret;
}

void DRV_CAM_AF_CheckSceneWaitLegacyStable(cam_af_handle_t *handle)
{
    MI_ISP_AF_StatusType_t *pStatus = &handle->UserSetting.strStatus;
    MI_ISP_AE_ExpoInfoType_t aeExpoInfor;
    MI_ISP_AE_ExpoLimitType_t aeExpoLimit;
    MI_ISP_AE_ModeType_e aeModeInfor = E_SS_AE_MODE_A;
    MS_U8 bMoveX, bMoveY;
    MS_U8 IsStable = handle->UserSetting.strFDAEInfo.u8IsStable;
    MS_U8 AreaTh = handle->UserSetting.strFDAF.u8FDAreaStableTh;
    MS_U8 HalfTh;
    MS_S32 AreaRatio = 0;
    MS_CAM_BOOL bAeLimit;

    memset(&aeExpoInfor, 0, sizeof(aeExpoInfor));
    memset(&aeExpoLimit, 0, sizeof(aeExpoLimit));

    bMoveX = DRV_CAM_AF_CheckFDXMove(handle);
    bMoveY = DRV_CAM_AF_CheckFDYMove(handle);

    MI_ISP_AE_GetExpoMode(handle->nDev, handle->nCh, &aeModeInfor);
    MI_ISP_AE_GetExposureLimit(handle->nDev, handle->nCh, &aeExpoLimit);
    MI_ISP_AE_QueryExposureInfo(handle->nDev, handle->nCh, &aeExpoInfor);

    bAeLimit = ((aeExpoInfor.stExpoValueLong.u32SensorGain == aeExpoLimit.u32MaxSensorGain)
                && (aeExpoInfor.stHistWeightY.u32LumY <= 1000))
               || (aeModeInfor != E_SS_AE_MODE_A);

    if (AF_FACE_VALID(handle))
    {
        if ((pStatus->u8UpdateLegacyCoor == 1) || !AF_FSM_BUSY(handle))
        {
            AreaRatio = 100;
            if (pStatus->u32PreFaceArea != 0)
                AreaRatio = pStatus->u32FaceArea * 100 / pStatus->u32PreFaceArea;

            HalfTh = handle->UserSetting.strFDAF.u8FDStableCntTh >> 1;
            if (bAeLimit
                || ((IsStable == 1) && (AreaRatio >= 100 - AreaTh) && (AreaRatio <= 100 + AreaTh) && !bMoveX && !bMoveY
                    && !pStatus->u8FVDetectMotion))
                handle->u8StableCnt++;
            else
                handle->u8StableCnt = (handle->u8StableCnt >= HalfTh) ? (handle->u8StableCnt - HalfTh) : 0;
        }
        pStatus->u8UpdateLegacyCoor = 0;
    }
    else
    {
        HalfTh = handle->UserSetting.strSceneChange.u8StableCntTh >> 1;
        if (bAeLimit || (IsStable == 1))
            handle->u8StableCnt++;
        else
            handle->u8StableCnt = (handle->u8StableCnt >= HalfTh) ? (handle->u8StableCnt - HalfTh) : 0;
    }

    AF_LOG(0x1000, "WaitStable a %d b %d c %d d %d e %d f %d\n", handle->u8StableCnt, IsStable, AreaRatio,
           pStatus->u8FVDetectMotion, bMoveX, bMoveY);
}

static MS_CAM_BOOL AF_CoorChanged(MS_S32 MinX, MS_S32 MinY, MS_S32 MaxX, MS_S32 MaxY, MS_S32 Th)
{
    return ((MinX < 100 - Th) || (MinX > 100 + Th) || (MinY < 100 - Th) || (MinY > 100 + Th) || (MaxX < 100 - Th)
            || (MaxX > 100 + Th) || (MaxY < 100 - Th) || (MaxY > 100 + Th))
               ? E_MS_TRUE
               : E_MS_FALSE;
}

static void AF_CheckFDReTrigger(cam_af_handle_t *handle, MS_S32 MinX, MS_S32 MinY, MS_S32 MaxX, MS_S32 MaxY)
{
    MI_ISP_AF_StatusType_t *pStatus = &handle->UserSetting.strStatus;
    MI_ISP_AF_FDAFType_t *pFDAF = &handle->UserSetting.strFDAF;
    MS_U32 FVRatio;

    if (pStatus->u32PreFaceFV == 0)
        return;

    FVRatio = pStatus->u32FaceFV * 100 / pStatus->u32PreFaceFV;

    if (AF_CoorChanged(MinX, MinY, MaxX, MaxY, pFDAF->u8PreFDCoorDetectMotion >> 1))
    {
        if ((FVRatio >= (MS_U32)(200 - pFDAF->u8PreFDMotionStableTh)) || (FVRatio <= pFDAF->u8PreFDMotionStableTh))
        {
            handle->UserSetting.strFDAFInfo.u8FDStableCntTh = pFDAF->u8FDStableCntTh;
            pStatus->u16FDAFReTrigger = 1;
            AF_LOG(0x1000, "FDReTrigger1 a %d b %d c %d d %d e %d f %d\n", MinX, MinY, MaxX, MaxY, pStatus->u32FaceFV,
                   pStatus->u32PreFaceFV);
        }
    }
    else if (AF_CoorChanged(MinX, MinY, MaxX, MaxY, pFDAF->u8PreFDCoorDetectMotion))
    {
        handle->UserSetting.strFDAFInfo.u8FDStableCntTh = pFDAF->u8FDStableCntTh;
        pStatus->u16FDAFReTrigger = 1;
        AF_LOG(0x1000, "FDReTrigger2 a %d b %d c %d d %d\n", MinX, MinY, MaxX, MaxY);
    }
    else if ((FVRatio >= (MS_U32)(200 - pFDAF->u8PreFDAccStableTh)) || (FVRatio <= pFDAF->u8PreFDAccStableTh))
    {
        handle->UserSetting.strFDAFInfo.u8FDStableCntTh = pFDAF->u8FDStableCntTh;
        pStatus->u16FDAFReTrigger = 1;
        AF_LOG(0x1000, "FDReTrigger3 a %d b %d\n", pStatus->u32FaceFV, pStatus->u32PreFaceFV);
    }
}

static MS_U8 AF_CheckNoFDScene(cam_af_handle_t *handle)
{
    MI_ISP_AF_StatusType_t *pStatus = &handle->UserSetting.strStatus;
    MI_ISP_AF_FDAFInfoType_t *pInfo = &handle->UserSetting.strFDAFInfo;

    if (pInfo->u16MinX || pInfo->u16MinY || pInfo->u16MaxX || pInfo->u16MaxY)
    {
        pStatus->u16PointX = (pInfo->u16MinX + pInfo->u16MaxX) >> 1;
        pStatus->u16PointY = (pInfo->u16MinY + pInfo->u16MaxY) >> 1;
    }

    AF_SetLegacyWin(handle, E_MS_TRUE);

    pInfo->u16MinX = 0;
    pInfo->u16MinY = 0;
    pInfo->u16MaxX = 0;
    pInfo->u16MaxY = 0;
    pInfo->u16PreMinX = 0;
    pInfo->u16PreMinY = 0;
    pInfo->u16PreMaxX = 0;
    pInfo->u16PreMaxY = 0;

    if (handle->UserSetting.strFDAF.bEnable != E_SS_AF_TRUE)
        pStatus->u32FocusArea = 0;
    pStatus->u32FaceArea = 0;
    pStatus->u32PreFaceArea = 0;
    pStatus->u16DetectMotion1 = 0;
    pStatus->u16DetectMotion2 = 0;
    pStatus->u16DetectMotion3 = 0;
    pStatus->u16FDAFTrigger = 0;
    pStatus->u16FDAFUnStableCnt = 0;
    pStatus->u8FVDetectMotion = 0;
    pStatus->u8NoFaceToFaceMoveInAdvance = 0;
    pStatus->u8StopUpDatePosition = 1;

    if (pInfo->u8FDStableCntTh == 0)
        return 0;

    if (handle->UserSetting.strFDAEInfo.u8IsStable == 1)
        pInfo->u8FDStableCntTh--;
    else
        pInfo->u8FDStableCntTh = handle->UserSetting.strFDAF.u8FDStableCntTh / 6;

    return (pInfo->u8FDStableCntTh == 0) ? 1 : 0;
}

static MS_CAM_BOOL AF_InRatio(MS_U32 Now, MS_U32 Pre, MS_U32 Unit, MS_U32 Th)
{
    MS_U32 Ratio;

    if (Pre == 0)
        return E_MS_TRUE;

    Ratio = Now * Unit / Pre;
    return ((Ratio <= Unit + Th) && (Ratio >= Unit - Th)) ? E_MS_TRUE : E_MS_FALSE;
}

MS_U8 DRV_CAM_AF_CheckFDScene(cam_af_handle_t *handle)
{
    MI_ISP_AF_StatusType_t *pStatus = &handle->UserSetting.strStatus;
    MI_ISP_AF_FDAFInfoType_t *pInfo = &handle->UserSetting.strFDAFInfo;
    MI_ISP_AF_FDAFType_t *pFDAF = &handle->UserSetting.strFDAF;
    MI_ISP_AE_ExpoInfoType_t aeExpoInfor;
    MS_U8 IsStable = handle->UserSetting.strFDAEInfo.u8IsStable;
    MS_U8 bMoveX, bMoveY;
    MS_U8 HalfTh = pFDAF->u8FDStableCntTh >> 1;
    MS_S32 MinX = 100, MinY = 100, MaxX = 100, MaxY = 100, AreaRatio = 100;
    MS_U8 ret = 0;

    memset(&aeExpoInfor, 0, sizeof(aeExpoInfor));
    MI_ISP_AE_QueryExposureInfo(handle->nDev, handle->nCh, &aeExpoInfor);

    bMoveX = DRV_CAM_AF_CheckFDXMove(handle);
    bMoveY = DRV_CAM_AF_CheckFDYMove(handle);

    if (!AF_FACE_VALID(handle))
        return AF_CheckNoFDScene(handle);

    if ((pStatus->u8UpdateFDCoor != 1) && AF_FSM_BUSY(handle))
        return 0;

    if (pInfo->u16PreMinX != 0)
        MinX = pInfo->u16MinX * 100 / pInfo->u16PreMinX;
    if (pInfo->u16PreMinY != 0)
        MinY = pInfo->u16MinY * 100 / pInfo->u16PreMinY;
    if (pInfo->u16PreMaxX != 0)
        MaxX = pInfo->u16MaxX * 100 / pInfo->u16PreMaxX;
    if (pInfo->u16PreMaxY != 0)
        MaxY = pInfo->u16MaxY * 100 / pInfo->u16PreMaxY;
    if (pStatus->u32PreFaceArea != 0)
        AreaRatio = pStatus->u32FaceArea * 100 / pStatus->u32PreFaceArea;

    if (handle->Info.strQueryInfo.bIsStable != E_SS_AF_TRUE)
    {
        AF_CheckFDReTrigger(handle, MinX, MinY, MaxX, MaxY);
    }
    else
    {
        AF_LOG(0x1000, "FaceArea a %d b %d c %d d %d e %d f %d g %d h %d\n", pStatus->u32FaceArea, pStatus->u32FocusArea,
               IsStable, MinX, MinY, MaxX, MaxY, AreaRatio);

        pStatus->u16DetectMotion1 = 0;
        if (((pStatus->u32FaceArea < pStatus->u32FocusArea * pFDAF->u8FDSensitivity / 100)
             || (pStatus->u32FaceArea > pStatus->u32FocusArea * (200 - pFDAF->u8FDSensitivity) / 100))
            && (pStatus->u32FocusArea != 0) && (IsStable == 1))
        {
            AF_LOG(0x1000, "FDTrigger1 a %d b %d\n", pStatus->u32FaceArea, pStatus->u32FocusArea);
            if (AF_InRatio(pStatus->u32FaceArea, pStatus->u32PreFaceArea, 100, pFDAF->u8FDAreaStableTh))
                pStatus->u16DetectMotion1 = 1;
        }

        pStatus->u16DetectMotion2 = 0;
        if (((pStatus->u32FaceLuma < pStatus->u32FocusFaceLuma * (100 - pFDAF->u8FDYSensitivity) / 100)
             || (pStatus->u32FaceLuma > pStatus->u32FocusFaceLuma * (100 + pFDAF->u8FDYSensitivity) / 100))
            && (pStatus->u32FocusFaceLuma != 0) && (IsStable == 1))
        {
            AF_LOG(0x1000, "FDTrigger2 a %d b %d\n", pStatus->u32FaceLuma, pStatus->u32FocusFaceLuma);
            if (AF_InRatio(pStatus->u32FaceLuma, pStatus->u32PreFaceLuma, 1000, pFDAF->u8FDYStableTh))
                pStatus->u16DetectMotion2 = 1;
        }

        pStatus->u16DetectMotion3 = 0;
        if ((pStatus->u32FocusFaceFV != 0)
            && (pStatus->u32FaceFV < pStatus->u32FocusFaceFV * (100 - pFDAF->u8FDReTriggerSensitivity) / 100)
            && (IsStable == 1))
        {
            AF_LOG(0x1000, "FDTrigger3 a %d b %d\n", pStatus->u32FaceArea, pStatus->u32FocusArea);
            if (AF_InRatio(pStatus->u32FaceArea, pStatus->u32PreFaceArea, 100, pFDAF->u8FDAreaStableTh))
                pStatus->u16DetectMotion3 = 1;
        }

        if (!pStatus->u16DetectMotion1 && !pStatus->u16DetectMotion2 && !pStatus->u16DetectMotion3)
        {
            pStatus->u16FDAFUnStableCnt = 0;
        }
        else
        {
            if ((AreaRatio < 100 - pFDAF->u8FDAreaStableTh) || (AreaRatio > 100 + pFDAF->u8FDAreaStableTh) || bMoveX
                || bMoveY || pStatus->u8FVDetectMotion)
            {
                pStatus->u16FDAFUnStableCnt =
                    (pStatus->u16FDAFUnStableCnt > HalfTh) ? (pStatus->u16FDAFUnStableCnt - HalfTh) : 0;
            }
            else if (pStatus->u16FDAFUnStableCnt > pFDAF->u8FDStableCntTh)
            {
                pStatus->u16FDAFUnStableCnt = 0;
                pInfo->u8FDStableCntTh = 0;
                AF_SetFaceWin(handle);
                ret = 1;
            }
            else
            {
                pStatus->u16FDAFUnStableCnt++;
            }

            AF_LOG(0x1000, "FDTrigger a %d b %d c %d d %d e %d f %d g %d h %d\n", pStatus->u16FDAFUnStableCnt,
                   pStatus->u16DetectMotion1, pStatus->u16DetectMotion2, pStatus->u16DetectMotion3, AreaRatio,
                   pStatus->u8FVDetectMotion, bMoveX, bMoveY);
        }
    }

    if (pStatus->u8StopUpDatePosition == 0)
        AF_SetFaceWin(handle);

    return ret;
}

static MS_CAM_BOOL AF_AccBlurred(cam_af_handle_t *handle, MS_U32 NowAcc)
{
    MI_ISP_AF_AdjustIIIType_t *pAdjIII = &handle->UserSetting.strAdjustIII;
    MS_U32 IIRH = handle->u32IIRH_All[1];
    MS_U32 IIRL = handle->u32IIRL_All[1];
    MS_U32 SBLV = handle->u32SBLV_All[1];
    MS_U32 SBLH = handle->u32SBLH_All[1];
    MS_S32 CurCT = handle->UserSetting.strAWBInfo.u16CurAWBCT;
    MS_S32 DiffCT = AF_DIFF(CurCT, handle->u16FocusAWB);
    MS_U32 Acc1, Acc2, Acc3;
    MS_U32 Low = 100 - handle->UserSetting.strAdjustII.u8LocalBlurDetectAfTh;
    MS_U32 High = 100 + pAdjIII->u8LocalBlurDetectAfThUp;

    switch (handle->UserSetting.strSearchStart.eSearchAccSel)
    {
        case E_SS_AF_ACC_IIRH:
            Acc1 = IIRL;
            Acc2 = SBLV;
            Acc3 = SBLH;
            break;
        case E_SS_AF_ACC_IIRL:
            Acc1 = IIRH;
            Acc2 = SBLV;
            Acc3 = SBLH;
            break;
        case E_SS_AF_ACC_SBLV:
            Acc1 = IIRH;
            Acc2 = IIRL;
            Acc3 = SBLH;
            break;
        case E_SS_AF_ACC_SBLH:
            Acc1 = IIRH;
            Acc2 = IIRL;
            Acc3 = SBLV;
            break;
        default:
            return E_MS_FALSE;
    }

    if (((NowAcc < handle->u32MaxAcc * Low / 100) || (Acc1 < handle->u32MaxAcc1 * Low / 100)
         || (Acc2 < handle->u32MaxAcc2 * Low / 100) || (Acc3 < handle->u32MaxAcc3 * Low / 100))
        && (DiffCT > pAdjIII->u16ProtectTh_Low))
        return E_MS_TRUE;

    if (((NowAcc > handle->u32MaxAcc * High / 100) || (Acc1 > handle->u32MaxAcc1 * High / 100)
         || (Acc2 > handle->u32MaxAcc2 * High / 100) || (Acc3 > handle->u32MaxAcc3 * High / 100))
        && (DiffCT > pAdjIII->u16ProtectTh_High))
        return E_MS_TRUE;

    return E_MS_FALSE;
}

static MS_CAM_BOOL AF_OutOfRatio(MS_U32 Now, MS_U32 Pre, MS_U32 Th)
{
    MS_U32 Ratio;

    if (Pre == 0)
        return E_MS_FALSE;

    Ratio = Now * 100 / Pre;
    return ((Ratio >= 100 + Th) || (Ratio <= 100 - Th)) ? E_MS_TRUE : E_MS_FALSE;
}

MS_U8 DRV_CAM_AF_CheckScene(cam_af_handle_t *handle)
{
    MS_U8 ret = 0;
    MS_U8 i;
    MS_U8 bPreAeAccUnstable = 0, bPreAfAccUnstable = 0;
    MS_U8 bFocusAeAccUnstable = 0, bFocusAfAccUnstable = 0;
    MS_U8 bLocalAfUnstable = 0, bLocalAeUnstable = 0;
    MS_U8 bBlurAf = 0, bBlurAe = 0;
    MS_U8 bAwbUnstable;
    MS_U32 AeDiffTh, AeCntTh, AfDiffTh, AfCntTh;
    MI_ISP_AF_SceneChangeType_t *pScene = &handle->UserSetting.strSceneChange;
    MI_ISP_AF_AdjustType_t *pAdjust = &handle->UserSetting.strAdjust;
    MI_ISP_AF_AdjustIIType_t *pAdjII = &handle->UserSetting.strAdjustII;
    MI_ISP_AF_AdjustIIIType_t *pAdjIII = &handle->UserSetting.strAdjustIII;
    MI_ISP_AF_FDAFType_t *pFDAF = &handle->UserSetting.strFDAF;
    MI_ISP_AF_StatusType_t *pStatus = &handle->UserSetting.strStatus;
    MS_U32 *PreAfAccPtr = DRV_CAM_AF_AccGetAccPtr(handle, 0, pScene->ePreAfAccSel);
    MS_U32 *FocusAfAccPtr = DRV_CAM_AF_AccGetAccPtr(handle, 0, pScene->eFocusAfAccSel);
    MS_U32 *HistAcc = DRV_CAM_AF_AccGetAccPtr(handle, 1, handle->UserSetting.strSearchStart.eSearchAccSel);
    MS_U32 *HistLuma = DRV_CAM_AF_AccGetAccPtr(handle, 1, E_SS_AF_ACC_LUMA);
    MS_U32 NowAcc = HistAcc[0], PreAcc = HistAcc[1];
    MS_U32 NowLuma = HistLuma[0], PreLuma = HistLuma[1];
    MS_U16 DiffPos = AF_DIFF(handle->u16HistPos[0], handle->u16HistPos[1]);
    MS_U16 PosRange = handle->UserSetting.strMotor.u16MaxMotorPos - handle->UserSetting.strMotor.u16MinMotorPos;
    MS_S32 CurCT = handle->UserSetting.strAWBInfo.u16CurAWBCT;
    MS_U32 NextStableCnt = handle->u8StableCnt + 1;
    MS_U8 StableCnt;
    MS_CAM_BOOL bCheckFocus;
    MS_CAM_BOOL bUnstable = E_MS_FALSE;
    MI_ISP_AE_ExpoInfoType_t aeExpoInfor;
    MI_ISP_AE_ExpoLimitType_t aeExpoLimit;
    MI_ISP_AE_ModeType_e aeModeInfor = E_SS_AE_MODE_A;

    memset(&aeExpoInfor, 0, sizeof(aeExpoInfor));
    memset(&aeExpoLimit, 0, sizeof(aeExpoLimit));
    MI_ISP_AE_QueryExposureInfo(handle->nDev, handle->nCh, &aeExpoInfor);

    if ((handle->u8CheckMotionCnt != pAdjust->u8CheckMotionCnt) && (handle->eFSMState == E_AF_FSM_STATE_WOBBLING))
    {
        handle->u8CheckMotionCnt++;
        return 0;
    }
    handle->u8CheckMotionCnt = 0;

    if (handle->ePreAfAccSel == pScene->ePreAfAccSel)
    {
        if (handle->eFSMState == E_AF_FSM_STATE_WOBBLING)
        {
            AeDiffTh = pAdjust->u8MotionAeAccDiffTh;
            AeCntTh = pAdjust->u8MotionAeAccCntTh;
            AfDiffTh = pAdjust->u8MotionAfAccDiffTh;
            AfCntTh = pAdjust->u8MotionAfAccCntTh;
        }
        else if ((handle->eFSMState == E_AF_FSM_STATE_FOCUSED)
                 && (handle->UserSetting.strOffset.bEnable == E_SS_AF_TRUE) && (handle->u8OffsetDown == 1))
        {
            AeDiffTh = 100;
            AeCntTh = 100;
            AfDiffTh = 100;
            AfCntTh = 100;
        }
        else
        {
            AeDiffTh = AF_MIN(DiffPos * pScene->u8PreAeAccDiffThSlp + pScene->u8PreAeAccDiffThOft, 99);
            AeCntTh = AF_MIN(DiffPos * pScene->u8PreAeAccCntThSlp + pScene->u8PreAeAccCntThOft, 99);
            AfDiffTh = AF_MIN(DiffPos * pScene->u8PreAfAccDiffThSlp + pScene->u8PreAfAccDiffThOft, 99);
            AfCntTh = AF_MIN(DiffPos * pScene->u8PreAfAccCntThSlp + pScene->u8PreAfAccCntThOft, 99);
        }

        bPreAeAccUnstable =
            DRV_CAM_AF_AccCheckUnstable(handle, handle->u32Luma_All, handle->u32PreAeAcc_All, AeDiffTh, AeCntTh, 2);
        bPreAfAccUnstable =
            DRV_CAM_AF_AccCheckUnstable(handle, PreAfAccPtr, handle->u32PreAfAcc_All, AfDiffTh, AfCntTh, 3);

        pStatus->u8FVDetectMotion = (AF_OutOfRatio(NowAcc, PreAcc, pFDAF->u8FDAccStableTh)
                                     || AF_OutOfRatio(NowLuma, PreLuma, pFDAF->u8FDYStableTh))
                                        ? 1
                                        : 0;

        if (!AF_FACE_VALID(handle))
        {
            if ((handle->eFSMState == E_AF_FSM_STATE_SEARCH) || (handle->eFSMState == E_AF_FSM_STATE_FOCUSED))
            {
                bLocalAfUnstable =
                    ((PreAcc != 0) && (NowAcc * 100 / PreAcc >= (MS_U32)pAdjII->u8LocalMotionAfTh + 100)) ? 1 : 0;
                bLocalAeUnstable = AF_OutOfRatio(NowLuma, PreLuma, pAdjII->u8LocalMotionAeTh) ? 1 : 0;
            }
            else
            {
                bLocalAfUnstable = AF_OutOfRatio(NowAcc, PreAcc, pAdjIII->u8LocalStableAfTh) ? 1 : 0;
                bLocalAeUnstable = AF_OutOfRatio(NowLuma, PreLuma, pAdjIII->u8LocalStableAeTh) ? 1 : 0;
            }
        }
    }

    bAwbUnstable = (AF_DIFF(CurCT, handle->u16PreAWB) > pAdjIII->u16StableAWBTh) ? 1 : 0;

    DRV_CAM_AF_AccUpdatePreAllValue(handle, pScene->ePreAfAccSel);
    handle->u16PreAWB = CurCT;

    bCheckFocus = (handle->eFocusAfAccSel == pScene->eFocusAfAccSel) || (NextStableCnt >= pScene->u8StableCntTh)
                  || (AF_FACE_VALID(handle) && (pStatus->u8NoFaceToFace == 0)
                      && (NextStableCnt >= pFDAF->u8FDStableCntTh / 6));

    if (bCheckFocus)
    {
        AeDiffTh = AF_MIN(pScene->u8FocusAeAccDiffTh, 99);
        AeCntTh = AF_MIN(pScene->u8FocusAeAccCntTh, 99);
        AfDiffTh = AF_MIN(pScene->u8FocusAfAccDiffTh, 99);
        AfCntTh = AF_MIN(pScene->u8FocusAfAccCntTh, 99);

        bFocusAeAccUnstable =
            DRV_CAM_AF_AccCheckUnstable(handle, handle->u32Luma_All, handle->u32FocusAeAcc_All, AeDiffTh, AeCntTh, 0);

        for (i = 0; i < 5; i++)
        {
            if (handle->u16CurPos
                < handle->UserSetting.strMotor.u16MaxMotorPos - PosRange * pAdjust->u16AFTable[i] / 100)
                break;
        }
        if (i != 0)
        {
            AfDiffTh = AfDiffTh * pAdjust->u16FocusAfAccDiffTh_ADJ[i - 1] / 100;
            AfCntTh = AfCntTh * pAdjust->u16FocusAfAccCntTh_ADJ[i - 1] / 100;
        }
        bFocusAfAccUnstable =
            DRV_CAM_AF_AccCheckUnstable(handle, FocusAfAccPtr, handle->u32FocusAfAcc_All, AfDiffTh, AfCntTh, 1);

        if (!AF_FACE_VALID(handle))
        {
            bBlurAf = AF_AccBlurred(handle, NowAcc) ? 1 : 0;
            bBlurAe = ((NowLuma < handle->u32FocusLuma * (100 - pAdjII->u8LocalBlurDetectAeTh) / 100)
                       || (NowLuma > handle->u32FocusLuma * (100 + pAdjII->u8LocalBlurDetectAeTh) / 100))
                          ? 1
                          : 0;
        }
    }

    if ((handle->eFocusAfAccSel == pScene->eFocusAfAccSel) && (handle->eFSMState == E_AF_FSM_STATE_WOBBLING))
    {
        if (AF_FACE_VALID(handle))
        {
            handle->bCurUnstable = E_MS_FALSE;
            return 0;
        }

        if (bPreAfAccUnstable || bLocalAfUnstable || bLocalAeUnstable || bAwbUnstable)
        {
            handle->u8UnStableCnt = 0;
            handle->bCurUnstable = E_MS_TRUE;
            return 0;
        }

        AF_LOG(0x2000, "UnStableCnt %d\n", handle->u8UnStableCnt);

        if (bFocusAfAccUnstable || bFocusAeAccUnstable || bBlurAf || bBlurAe)
        {
            if (handle->u8UnStableCnt > pAdjust->u8UnStableCntTh)
            {
                handle->u8UnStableCnt = 0;
                handle->bCurUnstable = E_MS_TRUE;
                bUnstable = E_MS_TRUE;
            }
            else
            {
                handle->u8UnStableCnt++;
                handle->bCurUnstable = E_MS_FALSE;
            }
        }
        else
        {
            handle->u8UnStableCnt = 0;
            handle->bCurUnstable = E_MS_FALSE;
        }
    }
    else if (AF_FACE_VALID(handle))
    {
        handle->bCurUnstable = E_MS_FALSE;
    }
    else if (bPreAeAccUnstable || bPreAfAccUnstable || bLocalAfUnstable || bLocalAeUnstable || bAwbUnstable)
    {
        MI_ISP_AE_GetExpoMode(handle->nDev, handle->nCh, &aeModeInfor);
        MI_ISP_AE_GetExposureLimit(handle->nDev, handle->nCh, &aeExpoLimit);

        if (((aeExpoInfor.stExpoValueLong.u32SensorGain == aeExpoLimit.u32MaxSensorGain)
             && (aeExpoInfor.stHistWeightY.u32LumY <= 1000))
            || (aeModeInfor == E_SS_AE_MODE_A))
            handle->bCurUnstable = E_MS_TRUE;

        bUnstable = (handle->bCurUnstable == E_MS_TRUE);
    }
    else
    {
        handle->bCurUnstable = E_MS_FALSE;
    }

    if (bUnstable)
    {
        handle->bEverUnstable = E_MS_TRUE;
        handle->u8StableCnt = 0;
        handle->eFocusAfAccSel = E_SS_AF_ACC_MAX;

        if (handle->eFSMState != E_AF_FSM_STATE_UNSTABLE_STOP)
        {
            handle->eFSMPreState = handle->eFSMState;
            handle->eFSMState = E_AF_FSM_STATE_UNSTABLE_STOP;
        }
    }
    else if (handle->bEverUnstable == E_MS_TRUE)
    {
        DRV_CAM_AF_CheckSceneWaitLegacyStable(handle);
    }

    StableCnt = handle->u8StableCnt;
    if ((StableCnt >= pScene->u8StableCntTh)
        || (AF_FACE_VALID(handle) && (pStatus->u8NoFaceToFace == 0) && (StableCnt >= pFDAF->u8FDStableCntTh / 6)))
    {
        handle->bEverUnstable = E_MS_FALSE;
        handle->u8StableCnt = 0;

        if (handle->eFSMPreState == E_AF_FSM_STATE_WOBBLING)
        {
            AF_LOG(0x2000, "Check Trigger a %d b %d c %d d %d\n", bFocusAeAccUnstable, bFocusAfAccUnstable, bBlurAf,
                   bBlurAe);

            if (bFocusAeAccUnstable || bFocusAfAccUnstable || bBlurAf || bBlurAe)
            {
                ret = 1;
            }
            else
            {
                handle->eFSMState = handle->eFSMPreState;
                handle->eFocusAfAccSel = pScene->eFocusAfAccSel;
            }
        }
        else
        {
            handle->u32ReTriggerFlag = 1;
            handle->u32ReTriggerFaceArea = pStatus->u32FaceArea;
            ret = 1;
        }
    }

    AF_DBG(0x80, 2647, "Return = %d \n", ret);
    AF_DBG(0x80, 2650, "bCurUnstable = %d, bEverUnstable = %d, u8StableCnt = %d, u8StableCntTh = %d \n",
           handle->bCurUnstable, handle->bEverUnstable, handle->u8StableCnt, pScene->u8StableCntTh);
    AF_DBG(0x80, 2655,
           "bPreAeAccUnstable = %d, bPreAfAccUnstable = %d, bFocusAeAccUnstable = %d, bFocusAfAccUnstable = %d \n",
           bPreAeAccUnstable, bPreAfAccUnstable, bFocusAeAccUnstable, bFocusAfAccUnstable);
    if (handle->eFSMState != E_AF_FSM_STATE_WOBBLING)
        AF_LOG(0x1000, "Trigger a %d b %d c %d d %d e %d f %d g %d h %d i %d\n", bFocusAeAccUnstable, bFocusAfAccUnstable,
               bBlurAf, bBlurAe, bPreAeAccUnstable, bPreAfAccUnstable, bLocalAfUnstable, bLocalAeUnstable, bAwbUnstable);

    return ret;
}

static MS_CAM_BOOL AF_FaceAreaChanged(MS_U32 Flag, MS_U32 Area, MS_U32 FaceArea)
{
    return ((Flag == 1) && ((Area >= FaceArea * 21 / 20) || (Area <= FaceArea * 19 / 20))) ? E_MS_TRUE : E_MS_FALSE;
}

static MS_S8 AF_GetSearchDir(cam_af_handle_t *handle)
{
    MI_ISP_AF_StatusType_t *pStatus = &handle->UserSetting.strStatus;
    MI_U16 *pLegacy = handle->UserSetting.strFDAF.u16LegacyAF;
    MS_S8 DirByPos = (handle->u16CurPos < handle->UserSetting.strSearchStart.u16SearchMotorDirByPosTh) ? 1 : -1;
    MS_U32 RefArea;

    if (handle->UserSetting.strFDAF.bEnable != E_SS_AF_TRUE)
        return DirByPos;

    if ((pStatus->u8NoFaceToFaceMoveInAdvance == 1) && (handle->UserSetting.strBackUpPosition.bEnable == E_SS_AF_TRUE))
    {
        if (handle->u16BackUpFocusPos != handle->u16CurPos)
            return (handle->u16BackUpFocusPos < handle->u16CurPos) ? -1 : 1;

        if (AF_FaceAreaChanged(handle->u32ReTriggerFlag, handle->u32ReTriggerFaceArea, pStatus->u32FaceArea))
            RefArea = handle->u32ReTriggerFaceArea;
        else if (AF_FaceAreaChanged(handle->u32FDReTriggerFlag, handle->u32FDReTriggerFaceArea, pStatus->u32FaceArea))
            RefArea = handle->u32FDReTriggerFaceArea;
        else
            RefArea = pStatus->u32FocusArea;

        return (RefArea < pStatus->u32FaceArea) ? 1 : -1;
    }

    if ((pStatus->u16PointX >= pLegacy[0]) && (pStatus->u16PointX <= pLegacy[2]) && (pStatus->u16PointY >= pLegacy[1])
        && (pStatus->u16PointY <= pLegacy[3]) && (handle->UserSetting.strFDAFInfo.u8FaceDetection == 0))
        return 1;

    if (pStatus->u32FocusArea == 0)
        return DirByPos;

    return (pStatus->u32FaceArea <= pStatus->u32FocusArea) ? -1 : 1;
}

static MS_CAM_BOOL AF_SameFV(cam_af_handle_t *handle, MS_U32 NowFV, MS_U32 FocusFV)
{
    MS_U8 Th = handle->UserSetting.strAdjustII.u8DetectFlatTh;

    return ((NowFV > FocusFV * (100 - Th) / 100) && (NowFV < FocusFV * (100 + Th) / 100)) ? E_MS_TRUE : E_MS_FALSE;
}

void DRV_CAM_AF_FSMSearchStart(cam_af_handle_t *handle)
{
    MS_U32 *AccPtr = DRV_CAM_AF_AccGetAccPtr(handle, 1, handle->UserSetting.strSearchStart.eSearchAccSel);
    MS_U32 NowAcc = AccPtr[0];
    MS_U32 IIRH = ((MS_U32 *)DRV_CAM_AF_AccGetAccPtr(handle, 0, E_SS_AF_ACC_IIRH))[1];
    MS_U32 IIRL = ((MS_U32 *)DRV_CAM_AF_AccGetAccPtr(handle, 0, E_SS_AF_ACC_IIRL))[1];
    MS_U32 SBLV = ((MS_U32 *)DRV_CAM_AF_AccGetAccPtr(handle, 0, E_SS_AF_ACC_SBLV))[1];
    MS_U32 SBLH = ((MS_U32 *)DRV_CAM_AF_AccGetAccPtr(handle, 0, E_SS_AF_ACC_SBLH))[1];
    MI_ISP_AF_StatusType_t *pStatus = &handle->UserSetting.strStatus;
    MI_ISP_AF_FDAFInfoType_t *pInfo = &handle->UserSetting.strFDAFInfo;
    MS_U8 i;

    DRV_CAM_AF_MotorResetEverPos(handle);

    DRV_CAM_AF_AccResetLocalOneValue(handle);

    handle->u8MinMaxAccRatio = 0;
    handle->u8StartMaxAccRatio = 0;
    handle->u8NowMaxAccRatio = 0;
    handle->u8NowFakeMaxAccRatio = 0;
    handle->u8MinMaxAccRatioPeakTh = 0;

    handle->eAccHillType = E_AF_ACC_NULLHILL;
    handle->u8AccIncCnt = 0;
    handle->u8AccDecCnt = 0;

    handle->bEverChangeDir = E_MS_FALSE;
    handle->bAccPeak = E_MS_FALSE;
    handle->bEverIsMaxBoundary = E_MS_FALSE;
    handle->bEverIsMinBoundary = E_MS_FALSE;

    handle->s8Dir = AF_GetSearchDir(handle);

    handle->u8CheckDir = 0;
    if ((handle->u16CurPos == handle->UserSetting.strMotor.u16MaxMotorPos)
        || (handle->u16CurPos == handle->UserSetting.strMotor.u16MinMotorPos))
    {
        handle->bEverChangeDir = E_MS_TRUE;
        handle->u8CheckDir = 1;
    }

    if (handle->u8EverIntoSearchStart == 0)
    {
        for (i = 0; i < AF_HIST_NUM; i++)
            handle->u16HistPos[i] = handle->u16CurPos;
    }

    handle->u8DetectFlatZoneEnable = 1;
    if ((handle->u8EverIntoSearchStart != 0) && AF_SameFV(handle, handle->u32NowFVValue_IIRH, handle->u32FocusFVValue_IIRH)
        && AF_SameFV(handle, handle->u32NowFVValue_IIRL, handle->u32FocusFVValue_IIRL)
        && AF_SameFV(handle, handle->u32NowFVValue_SBLV, handle->u32FocusFVValue_SBLV)
        && AF_SameFV(handle, handle->u32NowFVValue_SBLH, handle->u32FocusFVValue_SBLH))
        handle->u8DetectFlatZoneEnable = 0;
    if ((pStatus->u32FocusFaceFV != 0)
        && (pStatus->u32FaceFV
            < pStatus->u32FocusFaceFV * (100 - handle->UserSetting.strAdjustII.u8DetectFlatTh) / 100))
        handle->u8DetectFlatZoneEnable = 1;

    DRV_CAM_AF_AccUpdateLocalOneValue(handle, handle->UserSetting.strSearchStart.eSearchAccSel);
    handle->u32StartAcc = NowAcc;
    handle->u16StartPos = handle->u16HistPos[handle->UserSetting.strAdjust.u8AfAccDelay];

    handle->eFSMPreState = handle->eFSMState;
    handle->eFSMState = E_AF_FSM_STATE_SEARCH;

    handle->CheckDir = 0;
    handle->u32PeakValue = 0;
    handle->u32NowFVVariation = 0;
    handle->u32PreFVVariation = 0;
    handle->u32PeakFVVariation = 0;
    handle->u32PeakFVVariationPos = 0;
    handle->u32MaxFaceFV = pStatus->u32FaceFV;
    handle->u32StartFaceArea = pStatus->u32FaceArea;
    handle->u16StartMinX = pInfo->u16MinX;
    handle->u16StartMaxX = pInfo->u16MaxX;
    handle->u16StartMinY = pInfo->u16MinY;
    handle->u16StartMaxY = pInfo->u16MaxY;
    pStatus->u32IIRL_Max = IIRL;
    pStatus->u32IIRH_Max = IIRH;
    pStatus->u32SBLV_Max = SBLV;
    pStatus->u32SBLH_Max = SBLH;
    handle->u8EverIntoSearchStart = 1;
    handle->u8OverCoarseSearchPeak = 0;
    handle->u8DetectFlatZoneCnt = 0;
    handle->u8EverDetectFlatZone = 0;
    handle->u8ReachBoundaryCnt = 0;
    handle->u8ReachBoundaryCntFlag = 0;
    handle->u8OffsetDown = 0;
    handle->u16FineSearchDown = 0;
    handle->u32ReTriggerFlag = 0;
    handle->u32FDReTriggerFlag = 0;

    handle->u16Step = handle->UserSetting.strSearchStart.u16SearchMotorStep;
    DRV_CAM_AF_MotorMoveByDirAndStep(handle);

    pStatus->u8NoFaceToFaceMoveInAdvance = 0;
    pStatus->u16PointX = 0;
    pStatus->u16PointY = 0;

    if (pStatus->u8FirstSearchPeakDone == 0)
        AF_LOG(0x1000, "Into AF SearchStart\n");
    AF_LOG(0x1000, "Set a %d b %d c %d d %d e %d f %d g %d h %d\n", handle->u32NowFVValue_IIRH,
           handle->u32FocusFVValue_IIRH, handle->u32NowFVValue_IIRL, handle->u32FocusFVValue_IIRL,
           handle->u32NowFVValue_SBLV, handle->u32FocusFVValue_SBLV, handle->u32NowFVValue_SBLH,
           handle->u32FocusFVValue_SBLH);
}

void DRV_CAM_AF_CalcAccRatio(cam_af_handle_t *handle)
{
    MS_U32 *AccPtr = DRV_CAM_AF_AccGetAccPtr(handle, 1, handle->UserSetting.strSearchStart.eSearchAccSel);
    MS_U32 NowAcc = AccPtr[0];
    MS_U16 EverMotorDist = handle->u16EverMaxPos - handle->u16EverMinPos;
    MS_U16 MaxMotorDist = handle->UserSetting.strMotor.u16MaxMotorPos - handle->UserSetting.strMotor.u16MinMotorPos;

    if (handle->u32MaxAcc != 0)
    {
        handle->u8MinMaxAccRatio = (MS_U64)(handle->u32MaxAcc - handle->u32MinAcc) * 100 / handle->u32MaxAcc;
        handle->u8StartMaxAccRatio = (MS_U64)(handle->u32MaxAcc - handle->u32StartAcc) * 100 / handle->u32MaxAcc;
        handle->u8NowMaxAccRatio = (MS_U64)(handle->u32MaxAcc - NowAcc) * 100 / handle->u32MaxAcc;
    }
    if (handle->u32FakeMaxAcc != 0)
    {
        handle->u8NowFakeMaxAccRatio = (MS_U64)(handle->u32FakeMaxAcc - NowAcc) * 100 / handle->u32FakeMaxAcc;
    }

    handle->u8MinMaxAccRatioPeakTh =
        AF_CLIP((MaxMotorDist - EverMotorDist) * handle->UserSetting.strSearch.u8MinMaxAccRatioPeakThSlp / AF_MAX(MaxMotorDist, 1)
                    + handle->UserSetting.strSearch.u8MinMaxAccRatioPeakThOft + handle->u8ThByFPS,
                0, 99);

    AF_DBG(0x100, 3533,
           "u8MinMaxAccRatio = %d, u8StartMaxAccRatio = %d, u8NowMaxAccRatio = %d, u8NowFakeMaxAccRatio = %d \n",
           handle->u8MinMaxAccRatio, handle->u8StartMaxAccRatio, handle->u8NowMaxAccRatio,
           handle->u8NowFakeMaxAccRatio);
    AF_DBG(0x100, 3537, "u32MaxAcc = %d, u32MinAcc = %d, u32StartAcc = %d, NowAcc = %d, u32FakeMaxAcc = %d \n",
           handle->u32MaxAcc, handle->u32MinAcc, handle->u32StartAcc, NowAcc, handle->u32FakeMaxAcc);

    AF_DBG(0x100, 3540, "u8MinMaxAccRatioPeakTh = %d \n", handle->u8MinMaxAccRatioPeakTh);
    AF_DBG(0x100, 3545,
           "u8MinMaxAccRatioPeakThOft = %d, u8MinMaxAccRatioPeakThSlp = %d, u16EverMinPos = %d, u16EverMaxPos = %d \n",
           handle->UserSetting.strSearch.u8MinMaxAccRatioPeakThOft,
           handle->UserSetting.strSearch.u8MinMaxAccRatioPeakThSlp, handle->u16EverMinPos, handle->u16EverMaxPos);
}

static MS_U16 AF_GetSearchStep(cam_af_handle_t *handle)
{
    MI_ISP_AF_AdjustType_t *pAdjust = &handle->UserSetting.strAdjust;
    MS_U16 MaxPos = handle->UserSetting.strMotor.u16MaxMotorPos;
    MS_U16 PosRange = MaxPos - handle->UserSetting.strMotor.u16MinMotorPos;
    MS_U16 SearchStep = handle->UserSetting.strSearchStart.u16SearchMotorStep;
    MS_U32 RefStep = AF_MAX(handle->u32HistStep[0], SearchStep);
    MS_U16 Step;
    MS_U8 i;

    if (handle->u16CurPos < MaxPos - PosRange * pAdjust->u16AFTable[0] / 100)
        return SearchStep;

    if (handle->u32NowFVVariation > handle->u32PreFVVariation)
    {
        for (i = 1; i < 5; i++)
        {
            if (handle->u16CurPos < MaxPos - PosRange * pAdjust->u16AFTable[i] / 100)
                break;
        }
        Step = RefStep + handle->UserSetting.strAdjustII.u8AddStep;
        return AF_MIN(Step, SearchStep + pAdjust->u16SearchMotorStep_ADJ[i - 1]);
    }

    Step = RefStep / AF_MAX(handle->UserSetting.strAdjustII.u8DecStep, 1);
    return AF_MAX(Step, SearchStep);
}

void DRV_CAM_AF_UpdateUpDownStatus(cam_af_handle_t *handle)
{
    MS_U32 *AccPtr = DRV_CAM_AF_AccGetAccPtr(handle, 1, handle->UserSetting.strSearchStart.eSearchAccSel);
    MI_ISP_AF_AdjustIIType_t *pAdjII = &handle->UserSetting.strAdjustII;
    MS_U32 NowAcc = AccPtr[0];
    MS_U32 PreAcc = AccPtr[1];
    MS_U16 AccRatio = 1000;
    MS_U16 DiffPos = AF_DIFF(handle->u16HistPos[0], handle->u16HistPos[1]);
    MS_CAM_BOOL bFlat = E_MS_FALSE;

    if (PreAcc != 0)
        AccRatio = NowAcc * 1000 / PreAcc;

    if ((handle->u8DetectFlatZoneEnable == 1) && (AccRatio <= 1000 + pAdjII->u16VariationTh)
        && (AccRatio >= 1000 - pAdjII->u16VariationTh))
        bFlat = E_MS_TRUE;

    if (handle->u32PeakValue == 0)
        handle->u32PeakValue = PreAcc;

    handle->u32PreFVVariation = handle->u32NowFVVariation;

    if (handle->eAccHillType == E_AF_ACC_DOWNHILL)
    {
        if (NowAcc > handle->u32PeakValue)
        {
            handle->eAccHillType = E_AF_ACC_UPHILL;
            handle->u8AccDecCnt = 0;
            handle->u32PeakValue = NowAcc;
            handle->u32NowFVVariation = 0;
            handle->u32PeakFVVariation = 0;
            handle->u32PeakFVVariationPos = handle->u16HistPos[0];
        }
        else if (NowAcc < handle->u32PeakValue)
        {
            handle->u8AccIncCnt = 0;
            handle->u8AccDecCnt++;
            handle->u32NowFVVariation = 0;
        }
    }
    else if (NowAcc > PreAcc)
    {
        handle->eAccHillType = E_AF_ACC_UPHILL;
        handle->u8AccDecCnt = 0;
        handle->u32PeakValue = NowAcc;
        handle->u32NowFVVariation = (DiffPos != 0) ? ((NowAcc - PreAcc) / DiffPos) : 0;
        handle->u32PeakFVVariation = handle->u32NowFVVariation;
        handle->u32PeakFVVariationPos = handle->u16HistPos[0];
    }
    else if (NowAcc < PreAcc)
    {
        handle->eAccHillType = E_AF_ACC_DOWNHILL;
        handle->u8AccIncCnt = 0;
        handle->u8AccDecCnt++;
        handle->u32NowFVVariation = 0;
    }

    if (bFlat)
    {
        if ((handle->u8DetectFlatZoneCnt < 3) && (handle->u8EverDetectFlatZone == 0))
            handle->u8DetectFlatZoneCnt++;
    }
    else if (handle->u8DetectFlatZoneCnt != 0)
    {
        handle->u8DetectFlatZoneCnt--;
    }

    if (handle->u8AccDecCnt != 0)
    {
        handle->u16Step = handle->UserSetting.strSearchStart.u16SearchMotorStep;
    }
    else if ((handle->u8DetectFlatZoneCnt >= 3) && (handle->u8StartMaxAccRatio <= pAdjII->u8AvoidFlatTh))
    {
        handle->u8EverDetectFlatZone = 1;
        handle->u16Step = pAdjII->u8FlatStep;
    }
    else
    {
        handle->u16Step = AF_GetSearchStep(handle);
    }

    AF_DBG(0x100, 4093, "eAccHillType = %d, u8AccIncCnt = %d, u8AccDecCnt = %d \n", handle->eAccHillType,
           handle->u8AccIncCnt, handle->u8AccDecCnt);
    AF_LOG(0x1000, "Search a %d b %d c %d d %d\n", handle->u8DetectFlatZoneEnable, AccRatio, handle->u8DetectFlatZoneCnt,
           handle->u8StartMaxAccRatio);
}

static void AF_ReverseSearchDir(cam_af_handle_t *handle)
{
    handle->s8Dir = -handle->s8Dir;
    handle->bEverChangeDir = E_MS_TRUE;
    handle->u8AccDecCnt = 0;
    handle->u8NowFakeMaxAccRatio = 0;
    handle->u32FakeMaxAcc = 0;
    handle->u16Step = handle->UserSetting.strSearchStart.u16SearchMotorStep;
}

MS_U8 DRV_CAM_AF_CheckPeakCandidate(cam_af_handle_t *handle)
{
    MS_U8 ret = 0;
    MS_U32 *AccPtr = DRV_CAM_AF_AccGetAccPtr(handle, 1, handle->UserSetting.strSearchStart.eSearchAccSel);
    MS_U32 NowAcc = AccPtr[0];
    MI_ISP_AF_SearchType_t *pSearch = &handle->UserSetting.strSearch;
    MI_ISP_AE_ExpoInfoType_t aeExpoInfor;
    MS_U32 SensorGain;
    MS_U8 MinMaxTh, DecCntTh, NowFakeTh;

    memset(&aeExpoInfor, 0, sizeof(aeExpoInfor));
    MI_ISP_AE_QueryExposureInfo(handle->nDev, handle->nCh, &aeExpoInfor);

    SensorGain = aeExpoInfor.stExpoValueLong.u32SensorGain;
    MinMaxTh = AF_ScaleByGain(handle, SensorGain, handle->u8MinMaxAccRatioPeakTh);
    DecCntTh = AF_ScaleByGain(handle, SensorGain, pSearch->u8AccDecCntPeakTh);
    NowFakeTh = AF_ScaleByGain(handle, SensorGain, pSearch->u8NowFakeMaxAccRatioPeakTh);

    if ((handle->u8MinMaxAccRatio >= MinMaxTh)
        && ((handle->u8StartMaxAccRatio > handle->UserSetting.strAdjustII.u8AvoidAccJumpTh)
            || (handle->bEverChangeDir == E_MS_TRUE))
        && ((handle->u8AccDecCnt >= DecCntTh + handle->u8ThByFPS) || (handle->u8NowFakeMaxAccRatio >= NowFakeTh)))
    {
        ret = 1;
        if (handle->UserSetting.strStatus.u8FirstSearchPeakDone == 0)
            AF_LOG(0x1000,
                   "AFCheckPeakCandi: AccDecCnt = %d,NowFakeMaxAccRatio = %d,StartMaxAccRatio = %d,MaxAccPos = %d\n",
                   handle->u8AccDecCnt, handle->u8NowFakeMaxAccRatio, handle->u8StartMaxAccRatio, handle->u16MaxAccPos);
    }
    else if (((handle->u16CurPos == handle->UserSetting.strMotor.u16MaxMotorPos)
              || (handle->u16CurPos == handle->UserSetting.strMotor.u16MinMotorPos))
             && ((handle->bEverIsMaxBoundary != E_MS_TRUE) || (handle->bEverIsMinBoundary != E_MS_TRUE)))
    {
        handle->u32PeakValue = NowAcc;
        AF_ReverseSearchDir(handle);
    }

    AF_DBG(0x200, 4179, "Return = %d \n", ret);
    AF_DBG(0x200, 4181, "Condition 1: u8MinMaxAccRatio = %d, u8MinMaxAccRatioPeakTh = %d \n",
           handle->u8MinMaxAccRatio, handle->u8MinMaxAccRatioPeakTh);
    AF_DBG(0x200, 4184, "Condition 2: u8StartMaxAccRatio = %d, bEverChangeDir = %d \n", handle->u8StartMaxAccRatio,
           handle->bEverChangeDir);
    AF_DBG(0x200, 4188,
           "Condition 3: u8AccDecCnt = %d, u8AccDecCntPeakTh = %d, u8NowFakeMaxAccRatio = %d, u8NowFakeMaxAccRatioPeakTh = %d \n",
           handle->u8AccDecCnt, pSearch->u8AccDecCntPeakTh, handle->u8NowFakeMaxAccRatio,
           pSearch->u8NowFakeMaxAccRatioPeakTh);

    return ret;
}

MS_U8 DRV_CAM_AF_CheckSearchAllPos(cam_af_handle_t *handle)
{
    MS_U8 ret = 0;

    if (handle->u8CheckDir == 1)
    {
        if (handle->u16CurPos
            == ((handle->s8Dir == 1) ? handle->UserSetting.strMotor.u16MaxMotorPos
                                     : handle->UserSetting.strMotor.u16MinMotorPos))
            ret = 1;
    }
    else if ((handle->bEverIsMaxBoundary == E_MS_TRUE) && (handle->bEverIsMinBoundary == E_MS_TRUE))
    {
        ret = 1;
    }

    if ((ret == 1) && (handle->UserSetting.strStatus.u8FirstSearchPeakDone == 0))
        AF_LOG(0x1000, "AFSearchAll\n");

    AF_DBG(0x400, 4233, "Return = %d \n", ret);
    AF_DBG(0x400, 4235, "Condition 1,2: bEverChangeDir = %d, bCurPosIsBoundary = %d \n", handle->bEverChangeDir,
           handle->bCurPosIsBoundary);

    return ret;
}

MS_U8 DRV_CAM_AF_CheckWrongDir(cam_af_handle_t *handle)
{
    MS_U8 ret = 0;
    MS_U32 *AccPtr = DRV_CAM_AF_AccGetAccPtr(handle, 1, handle->UserSetting.strSearchStart.eSearchAccSel);
    MS_U32 NowAcc = AccPtr[0];
    MI_ISP_AF_SearchType_t *pSearch = &handle->UserSetting.strSearch;
    MI_ISP_AE_ExpoInfoType_t aeExpoInfor;
    MS_U32 SensorGain;
    MS_U8 DecCntTh, NowFakeTh;

    memset(&aeExpoInfor, 0, sizeof(aeExpoInfor));
    MI_ISP_AE_QueryExposureInfo(handle->nDev, handle->nCh, &aeExpoInfor);

    SensorGain = aeExpoInfor.stExpoValueLong.u32SensorGain;
    DecCntTh = AF_ScaleByGain(handle, SensorGain, pSearch->u8AccDecCntWrongDirTh);
    NowFakeTh = AF_ScaleByGain(handle, SensorGain, pSearch->u8NowFakeMaxAccRatioWrongDirTh);

    if ((handle->u8CheckDir == 0) && (handle->bEverChangeDir == E_MS_FALSE))
    {
        if (((handle->u8AccDecCnt >= DecCntTh + handle->u8ThByFPS) && (handle->u8NowFakeMaxAccRatio >= NowFakeTh)
             && (NowAcc < handle->u32StartAcc))
            || ((handle->u16CurPos == handle->UserSetting.strMotor.u16MaxMotorPos) && (handle->s8Dir == 1))
            || ((handle->u16CurPos == handle->UserSetting.strMotor.u16MinMotorPos) && (handle->s8Dir == -1)))
        {
            ret = 1;
            handle->u32PeakValue = NowAcc;
            if (handle->UserSetting.strStatus.u8FirstSearchPeakDone == 0)
                AF_LOG(0x1000, "AFCheckWrongDir: AccDecCnt = %d,NowFakeMaxAccRatio = %d\n", handle->u8AccDecCnt,
                       handle->u8NowFakeMaxAccRatio);
        }
    }

    AF_DBG(0x800, 4306, "Return = %d \n", ret);
    AF_DBG(0x800, 4307, "Condition 0: bEverChangeDir = %d \n", handle->bEverChangeDir);
    AF_DBG(0x800, 4312,
           "Condition 1: u8AccDecCnt = %d, u8AccDecCntWrongDirTh = %d, u8NowFakeMaxAccRatio = %d, u8NowFakeMaxAccRatioWrongDirTh = %d \n",
           handle->u8AccDecCnt, pSearch->u8AccDecCntWrongDirTh, handle->u8NowFakeMaxAccRatio,
           pSearch->u8NowFakeMaxAccRatioWrongDirTh);
    AF_DBG(0x800, 4315, "Condition 2: u16CurPos = %d, s8Dir = %d \n", handle->u16CurPos, handle->s8Dir);

    return ret;
}

void DRV_CAM_AF_FSMSearch(cam_af_handle_t *handle)
{
    MS_U16 TargetPos;

    DRV_CAM_AF_AccUpdateLocalOneValue(handle, handle->UserSetting.strSearchStart.eSearchAccSel);

    DRV_CAM_AF_CalcAccRatio(handle);

    DRV_CAM_AF_UpdateUpDownStatus(handle);

    if (((handle->u16CurPos == handle->UserSetting.strMotor.u16MinMotorPos)
         || (handle->u16CurPos == handle->UserSetting.strMotor.u16MaxMotorPos))
        && (handle->u8ReachBoundaryCntFlag == 0))
    {
        handle->u8ReachBoundaryCntFlag = 1;
        handle->u8ReachBoundaryCnt = 1;
        return;
    }

    if (handle->u8ReachBoundaryCnt != 0)
    {
        handle->u8ReachBoundaryCnt--;
        return;
    }

    if (DRV_CAM_AF_CheckWrongDir(handle) == 1)
        AF_ReverseSearchDir(handle);

    if (DRV_CAM_AF_CheckPeakCandidate(handle) == 1)
    {
        handle->bAccPeak = E_MS_TRUE;
    }
    else if (DRV_CAM_AF_CheckSearchAllPos(handle) != 1)
    {
        DRV_CAM_AF_MotorMoveByDirAndStep(handle);
        return;
    }

    handle->eFSMPreState = handle->eFSMState;
    handle->eFSMState = E_AF_FSM_STATE_FOCUSED;
    handle->u16MaxAccPos_tmp = handle->u16MaxAccPos;

    TargetPos = handle->u16MaxAccPos;
    if ((handle->UserSetting.strDetectFlatZone.bEnable != E_SS_AF_FALSE)
        && (handle->u32MaxIIRH_SBHV < handle->UserSetting.strDetectFlatZone.u16Th))
        TargetPos = handle->UserSetting.strDetectFlatZone.u16MotorPos;
    DRV_CAM_AF_MotorMoveToTargetPos(handle, TargetPos, AF_FINE_STEP);

    handle->s8FineSearchDir = (handle->u16MaxAccPos < handle->u16CurPos) ? -1 : 1;
}

static MS_CAM_BOOL AF_FineMove(cam_af_handle_t *handle)
{
    if ((handle->s8FineSearchDir == 1) && (handle->u16CurPos != handle->UserSetting.strMotor.u16MaxMotorPos))
    {
        DRV_CAM_AF_MotorMoveToTargetPos(handle, handle->u16CurPos + AF_FINE_STEP, AF_FINE_STEP);
        return E_MS_TRUE;
    }
    if ((handle->s8FineSearchDir == -1) && (handle->u16CurPos != handle->UserSetting.strMotor.u16MinMotorPos))
    {
        DRV_CAM_AF_MotorMoveToTargetPos(handle, handle->u16CurPos - AF_FINE_STEP, AF_FINE_STEP);
        return E_MS_TRUE;
    }

    return E_MS_FALSE;
}

static MS_CAM_BOOL AF_FineMoveTo(cam_af_handle_t *handle, MS_U16 TargetPos)
{
    if (handle->u16CurPos == TargetPos)
        return E_MS_FALSE;

    DRV_CAM_AF_MotorMoveToTargetPos(handle, TargetPos, AF_FINE_STEP);
    return E_MS_TRUE;
}

static MS_CAM_BOOL AF_FineSearch(cam_af_handle_t *handle, MS_U32 NowAcc, MS_U32 PreAcc)
{
    MI_ISP_AF_StatusType_t *pStatus = &handle->UserSetting.strStatus;
    MS_U16 CurPos = handle->u16CurPos;
    MS_CAM_BOOL bAtEnd;

    if (handle->UserSetting.strDetectFlatZone.bEnable != E_SS_AF_FALSE)
        return AF_FineMoveTo(handle, (handle->u32MaxIIRH_SBHV < handle->UserSetting.strDetectFlatZone.u16Th)
                                         ? handle->UserSetting.strDetectFlatZone.u16MotorPos
                                         : handle->u16MaxAccPos);

    pStatus->u32IIRL_Max = AF_MAX(pStatus->u32IIRL_Max, handle->u32IIRL_All[1]);
    pStatus->u32IIRH_Max = AF_MAX(pStatus->u32IIRH_Max, handle->u32IIRH_All[1]);
    pStatus->u32SBLV_Max = AF_MAX(pStatus->u32SBLV_Max, handle->u32SBLV_All[1]);
    pStatus->u32SBLH_Max = AF_MAX(pStatus->u32SBLH_Max, handle->u32SBLH_All[1]);

    if (NowAcc > handle->u32MaxAcc)
    {
        AF_SetMaxAcc(handle, handle->UserSetting.strSearchStart.eSearchAccSel, NowAcc, handle->u32IIRH_All[1],
                     handle->u32IIRL_All[1], handle->u32SBLV_All[1], handle->u32SBLH_All[1]);
        handle->u16MaxAccPos_tmp = CurPos;

        if (CurPos != handle->u16MaxAccPos)
            return (handle->u16FineSearchDown == 1) ? E_MS_FALSE : AF_FineMove(handle);
    }
    else if (handle->u16MaxAccPos_tmp != handle->u16MaxAccPos)
    {
        if (NowAcc < handle->u32MaxAcc)
            handle->u16FineSearchDown = 1;
        else if (handle->u16FineSearchDown != 1)
            return AF_FineMove(handle);

        return AF_FineMoveTo(handle, handle->u16MaxAccPos_tmp);
    }

    bAtEnd = ((handle->s8FineSearchDir == 1) && (CurPos == handle->UserSetting.strMotor.u16MaxMotorPos))
             || ((handle->s8FineSearchDir == -1) && (CurPos == handle->UserSetting.strMotor.u16MinMotorPos));
    if (((NowAcc < PreAcc) || bAtEnd) && (handle->u8OverCoarseSearchPeak == 1))
    {
        handle->u16FineSearchDown = 1;
        return AF_FineMoveTo(handle, handle->u16MaxAccPos);
    }

    if (CurPos != handle->u16MaxAccPos)
    {
        if ((handle->u8OverCoarseSearchPeak == 0) || (handle->u16FineSearchDown == 1))
            return AF_FineMoveTo(handle, handle->u16MaxAccPos);
    }

    if (handle->u16FineSearchDown == 0)
    {
        handle->u8OverCoarseSearchPeak = 1;
        return AF_FineMove(handle);
    }

    return E_MS_FALSE;
}

static void AF_CheckFocusReTrigger(cam_af_handle_t *handle, MS_U32 NowAcc)
{
    MI_ISP_AF_StatusType_t *pStatus = &handle->UserSetting.strStatus;
    MI_ISP_AF_FDAFInfoType_t *pInfo = &handle->UserSetting.strFDAFInfo;
    MI_ISP_AF_FDAFType_t *pFDAF = &handle->UserSetting.strFDAF;
    MS_U32 IIRH = handle->u32IIRH_All[1];
    MS_U32 IIRL = handle->u32IIRL_All[1];
    MS_U32 SBLH = handle->u32SBLH_All[1];
    MS_U32 Low = 100 - handle->UserSetting.strAdjustII.u8LocalBlurDetectAfTh;
    MS_U16 MinX = 100, MinY = 100, MaxX = 100, MaxY = 100;

    if (pInfo->u16MinX != 0)
        MinX = handle->u16StartMinX * 100 / pInfo->u16MinX;
    if (pInfo->u16MaxX != 0)
        MaxX = handle->u16StartMaxX * 100 / pInfo->u16MaxX;
    if (pInfo->u16MinY != 0)
        MinY = handle->u16StartMinY * 100 / pInfo->u16MinY;
    if (pInfo->u16MaxY != 0)
        MaxY = handle->u16StartMaxY * 100 / pInfo->u16MaxY;

    if ((pFDAF->bEnable == E_SS_AF_FALSE) || (pInfo->u8FaceDetection != 1))
    {
        if (NowAcc < handle->u32MaxAcc * Low / 100)
        {
            pInfo->u8FDStableCntTh = pFDAF->u8FDStableCntTh;
            pStatus->u16FDAFReTrigger = 1;
            AF_LOG(0x1000, "ReTrigger3 a %d b %d\n", NowAcc, handle->u32MaxAcc);
        }
    }
    else if ((pStatus->u32FaceFV < handle->u32MaxFaceFV * Low / 100) || (NowAcc < handle->u32MaxAcc * Low / 100)
             || (IIRL < pStatus->u32IIRL_Max * Low / 100) || (IIRH < pStatus->u32IIRH_Max * Low / 100)
             || (SBLH < pStatus->u32SBLH_Max * Low / 100)
             || AF_CoorChanged(MinX, MinY, MaxX, MaxY, pFDAF->u8PreFDCoorDetectMotion))
    {
        pInfo->u8FDStableCntTh = pFDAF->u8FDStableCntTh;
        pStatus->u16FDAFReTrigger = 1;
        AF_LOG(0x1000, "ReTrigger1 a %d b %d c %d d %d e %d f %d g %d h %d i %d j %d k %d l %d m %d n %d\n",
               pStatus->u32FaceFV, handle->u32MaxFaceFV, NowAcc, handle->u32MaxAcc, IIRL, pStatus->u32IIRL_Max, IIRH,
               pStatus->u32IIRH_Max, SBLH, pStatus->u32SBLH_Max, MinX, MinY, MaxX, MaxY);
    }
    else if ((pStatus->u32FaceArea != 0)
             && ((pStatus->u32FaceArea < handle->u32StartFaceArea * (100 - pFDAF->u8FDAreaStableTh) / 100)
                 || (pStatus->u32FaceArea > handle->u32StartFaceArea * (100 + pFDAF->u8FDAreaStableTh) / 100)))
    {
        pInfo->u8FDStableCntTh = pFDAF->u8FDStableCntTh;
        pStatus->u16FDAFReTrigger = 1;
        AF_LOG(0x1000, "ReTrigger2 a %d b %d\n", pStatus->u32FaceArea, handle->u32StartFaceArea);
    }
}

void DRV_CAM_AF_FSMFocused(cam_af_handle_t *handle)
{
    MS_U32 *AccPtr = DRV_CAM_AF_AccGetAccPtr(handle, 1, handle->UserSetting.strSearchStart.eSearchAccSel);
    MS_U32 *LumaPtr = DRV_CAM_AF_AccGetAccPtr(handle, 1, E_SS_AF_ACC_LUMA);
    MS_U32 NowAcc = AccPtr[0];
    MS_U32 PreAcc = AccPtr[1];
    MS_U32 NowLuma = LumaPtr[0];
    MI_ISP_AF_StatusType_t *pStatus = &handle->UserSetting.strStatus;
    MS_CAM_BOOL bOffset = (handle->UserSetting.strOffset.bEnable != E_SS_AF_FALSE) ? E_MS_TRUE : E_MS_FALSE;
    MS_U8 i;

    if (!bOffset || (handle->u8OffsetDown != 1))
    {
        if (AF_FineSearch(handle, NowAcc, PreAcc))
            return;

        if (handle->u8FocusDelayCnt > 0)
        {
            handle->u8FocusDelayCnt--;
            return;
        }
        handle->u8FocusDelayCnt = 2;

        AF_CheckFocusReTrigger(handle, NowAcc);

        if (bOffset)
        {
            if (handle->u8OffsetDown == 0)
            {
                handle->u8OffsetDown = 1;
                handle->u16MaxAccPos = handle->u16CurPos + handle->UserSetting.strOffset.s16Offset;
                DRV_CAM_AF_MotorMoveToTargetPos(handle, handle->u16MaxAccPos,
                                                handle->UserSetting.strMotor.u16MaxMotorPos);
            }
            else
            {
                handle->u8FocusDelayCnt--;
            }
            return;
        }
    }
    else
    {
        if (handle->u8FocusDelayCnt > 0)
        {
            handle->u8FocusDelayCnt--;
            return;
        }
        handle->u8FocusDelayCnt = 2;

        AF_SetMaxAcc(handle, handle->UserSetting.strSearchStart.eSearchAccSel, NowAcc, handle->u32IIRH_All[1],
                     handle->u32IIRL_All[1], handle->u32SBLV_All[1], handle->u32SBLH_All[1]);
    }

    pStatus->u8NoFaceToFace = 0;
    if ((handle->UserSetting.strFDAF.bEnable != E_SS_AF_FALSE) && (handle->UserSetting.strFDAFInfo.u8FaceDetection == 1))
    {
        handle->u16BackUpFocusPos = handle->u16MaxAccPos;
        pStatus->u32FocusFaceFV = pStatus->u32FaceFV;
        pStatus->u32FocusFaceLuma = pStatus->u32FaceLuma;
        pStatus->u8NoFaceToFace = 1;
    }

    DRV_CAM_AF_AccUpdateFocusAllValue(handle, handle->UserSetting.strSceneChange.eFocusAfAccSel);

    handle->bFirstSearch = E_MS_FALSE;
    handle->eFSMPreState = handle->eFSMState;
    handle->eFSMState = E_AF_FSM_STATE_WOBBLING;
    handle->u8UnStableCnt = 0;
    handle->u32ReTriggerFlag = 0;
    handle->u32FDReTriggerFlag = 0;
    pStatus->u8FirstSearchPeakDone = 1;
    handle->u32FocusLuma = NowLuma;
    handle->u16FocusAWB = handle->UserSetting.strAWBInfo.u16CurAWBCT;
    pStatus->u32FocusArea = pStatus->u32FaceArea;

    handle->u32FocusFVValue_IIRH = 0;
    handle->u32FocusFVValue_IIRL = 0;
    handle->u32FocusFVValue_SBLV = 0;
    handle->u32FocusFVValue_SBLH = 0;
    for (i = 2; i < AF_WIN_NUM; i++)
    {
        handle->u32FocusFVValue_IIRH += handle->u32IIRH_All[i];
        handle->u32FocusFVValue_IIRL += handle->u32IIRL_All[i];
        handle->u32FocusFVValue_SBLV += handle->u32SBLV_All[i];
        handle->u32FocusFVValue_SBLH += handle->u32SBLH_All[i];
    }
}

MS_U32 DRV_CAM_AF_LibBigRatio(MS_U32 x, MS_U32 n, MS_U32 m)
{
    while ((x != 0) && (n != 0))
    {
        if ((((MS_U64)n * x) >> 32) == 0)
        {
            if (m == 0)
                return 0xFFFFFFFF;

            return n * x / m;
        }

        if (x > n)
            x >>= 1;
        else
            n >>= 1;
        m >>= 1;
    }

    return 0;
}

void DRV_CAM_AF_Calc4ptSlope(cam_af_handle_t *handle)
{
    MS_S32 LsCoeff[4];
    MS_S32 i, sum = 0;
    MS_S32 LsSlopeH;
    MS_U16 avg4 = 0;
    MS_U32 accAvg4 = 0;

    for (i = 0; i < 4; i++)
    {
        avg4 += handle->u16HistPos[i];
        accAvg4 += handle->u32HistSBLV[i];
    }
    avg4 = avg4 / 4;
    accAvg4 = accAvg4 / 4;

    for (i = 0; i < 4; i++)
    {
        LsCoeff[i] = handle->u16HistPos[i] - avg4;
        sum += LsCoeff[i] * LsCoeff[i];
    }

    if (sum == 0)
        sum = 1;

    LsSlopeH = 0;
    for (i = 0; i < 4; i++)
    {
        if (handle->u32HistSBLV[i] > accAvg4)
            LsSlopeH += DRV_CAM_AF_LibBigRatio(handle->u32HistSBLV[i] - accAvg4, LsCoeff[i], sum);
        else
            LsSlopeH -= DRV_CAM_AF_LibBigRatio(accAvg4 - handle->u32HistSBLV[i], LsCoeff[i], sum);
    }

    handle->slope = AF_CLIP(LsSlopeH, -3000, 3000);
}

void DRV_CAM_AF_SlowDownStepBy1(cam_af_handle_t *handle, MS_U32 LsSlopeH)
{
    if (LsSlopeH > 100)
    {
        if (handle->u16Step < 4)
            handle->u16Step = handle->u16Step + 1;
        else
            handle->u16Step = 4;
    }
    else
    {
        if (handle->u16Step > 4)
            handle->u16Step = 2;
        else if (handle->u16Step > 1)
            handle->u16Step = handle->u16Step - 1;
        else
            handle->u16Step = 1;
    }
}

void DRV_CAM_AF_Step1Check(cam_af_handle_t *handle)
{
    handle->u16Step = 1;
    handle->Speed1Cnt++;

    if (handle->Speed1Cnt > 24)
    {
        handle->Speed1Cnt = 49;
        handle->u16Step = 5;
    }
    else if (handle->Speed1Cnt > 20)
    {
        handle->u16Step = 4;
    }
    else if (handle->Speed1Cnt > 16)
    {
        handle->u16Step = 3;
    }
    else if (handle->Speed1Cnt > 12)
    {
        handle->u16Step = 2;
    }
}

void DRV_CAM_AF_StepSpeedCtrl(cam_af_handle_t *handle)
{
    int t;
    MS_S8 dir[3], dirSum = 0;
    MS_U8 correctDir;
    MS_U32 LsSlopeH, LsSlopeH2;
    MS_U16 step;

    if (handle->bFirstSearch == E_MS_TRUE)
        return;

    if (handle->u32HistSBLV[3] == 0)
    {
        handle->u16Step = handle->UserSetting.SpeedCtrlStartstep;
        handle->SpeedSlowdownFlag = 0;
        handle->SpeedSlowdownCnt = 0;
        handle->Speed1Cnt = 0;
        return;
    }

    DRV_CAM_AF_Calc4ptSlope(handle);

    for (t = 3; t > 0; t--)
        handle->IdxSlope[t] = handle->IdxSlope[t - 1];
    handle->IdxSlope[0] = handle->slope;

    for (t = 0; t < 3; t++)
    {
        if (handle->u16HistPos[t] > handle->u16HistPos[t + 1])
            dir[t] = 1;
        else if (handle->u16HistPos[t] < handle->u16HistPos[t + 1])
            dir[t] = -1;
        else
            dir[t] = 0;

        dirSum += dir[t];
    }

    correctDir = (((dirSum <= -3) && (handle->IdxSlope[0] <= 0)) || ((dirSum >= 3) && (handle->IdxSlope[0] >= 0))) ? 1 : 0;
    handle->IdxCorrectDir = (handle->IdxCorrectDir << 1) + correctDir;

    if (handle->u8AccDecCnt > 1)
        step = ((handle->u16Step + 1) * 12) >> 4;
    else
        step = ((handle->u16Step + 1) * handle->UserSetting.SpeedRatio) >> 4;

    if ((dirSum > -3) && (dirSum < 3))
    {
        handle->u16Step = handle->UserSetting.SpeedCtrlStartstep;
    }
    else if ((correctDir == 1) && ((handle->IdxCorrectDir & 0x3) == 0x3))
    {
        LsSlopeH = AF_ABS(handle->IdxSlope[0]);
        LsSlopeH2 = AF_ABS(handle->IdxSlope[1]);

        handle->Speed1Cnt = 0;
        if ((LsSlopeH > 30) || (LsSlopeH2 > 30))
        {
            if (handle->SpeedSlowdownFlag)
            {
                DRV_CAM_AF_SlowDownStepBy1(handle, LsSlopeH);
                handle->SpeedSlowdownCnt++;
                if (handle->SpeedSlowdownCnt > 3)
                {
                    handle->SpeedSlowdownCnt = 0;
                    handle->SpeedSlowdownFlag = 0;
                }
            }
            else if (LsSlopeH * 100 < LsSlopeH2 * 80)
            {
                if (handle->u16Step > 11)
                    handle->SpeedSlowdownFlag = 1;
                DRV_CAM_AF_SlowDownStepBy1(handle, LsSlopeH);
            }
            else if (LsSlopeH < LsSlopeH2)
            {
                handle->u16Step = AF_MIN(step, handle->UserSetting.Speedstep1_4);
            }
            else if (LsSlopeH > 100)
            {
                if (handle->u16Step > 11)
                    handle->SpeedSlowdownFlag = 1;
                DRV_CAM_AF_SlowDownStepBy1(handle, LsSlopeH);
            }
            else if (LsSlopeH > 60)
            {
                handle->u16Step = AF_MIN(step, handle->UserSetting.Speedstep1_2);
            }
            else
            {
                handle->u16Step = AF_MIN(step, handle->UserSetting.Speedstep1_1);
            }
        }
        else
        {
            handle->u16Step = AF_MIN(step, handle->UserSetting.Speedstep1_0);
        }
    }
    else
    {
        DRV_CAM_AF_Step1Check(handle);
    }

    handle->u16Step = AF_MIN(handle->u16Step, handle->UserSetting.maxSpeedstep);
}

void DRV_CAM_AF_FSMWobbling(cam_af_handle_t *handle)
{
    if (handle->ss_state == 0)
    {
        handle->u16Step = handle->wobbingStep;
        handle->ss_state = 1;
    }
    else if (handle->ss_state == 1)
    {
        handle->u16Step = handle->wobbingStep;
        handle->ss_state = 2;
    }
    else if (handle->ss_state == 3)
    {
        handle->ss_state = 0;
        handle->eFSMPreState = handle->eFSMState;
        handle->eFSMState = E_AF_FSM_STATE_CHECK_SCENE;
    }
    else
    {
        handle->ss_state++;
    }

    DRV_CAM_AF_MotorMoveByDirAndStep(handle);
}

void DRV_CAM_AF_WobbingReturnPeak(cam_af_handle_t *handle)
{
    handle->s8Dir = -handle->s8Dir;
    handle->u16Step = handle->wobbingStep * 2;
    DRV_CAM_AF_MotorMoveByDirAndStep(handle);
}

void DRV_CAM_AF_WobbingMoveBySlope(cam_af_handle_t *handle)
{
    if (handle->slope <= -handle->UserSetting.WobblingFlatSlopeTh)
    {
        if (handle->s8Dir == 1)
        {
            if (AF_ABS(handle->slope) > 10)
                handle->s8Dir = -1;
            handle->u16CurPos = handle->u16CurPos - handle->wobbingStep * 3;
        }
        else
        {
            handle->u16Step = 0;
            DRV_CAM_AF_MotorMoveByDirAndStep(handle);
        }
    }
    else if (handle->slope >= handle->UserSetting.WobblingFlatSlopeTh)
    {
        if (handle->s8Dir == 1)
        {
            handle->u16Step = 0;
            DRV_CAM_AF_MotorMoveByDirAndStep(handle);
        }
        else
        {
            if (AF_ABS(handle->slope) > 10)
                handle->s8Dir = 1;
            handle->u16CurPos = handle->u16CurPos + handle->wobbingStep * 3;
        }
    }
    else
    {
        handle->s8Dir = -handle->s8Dir;
        handle->u16Step = handle->wobbingStep * 2;
        DRV_CAM_AF_MotorMoveByDirAndStep(handle);
    }
}

void DRV_CAM_AF_WobbingMoveByMaxAcc(cam_af_handle_t *handle)
{
    MS_U32 max = handle->u32HistIIRH[0];
    MS_U16 pos = handle->u16HistPos[0];
    MS_U8 i;

    for (i = 1; i < AF_HIST_NUM; i++)
    {
        if (handle->u32HistIIRH[i] > max)
        {
            max = handle->u32HistIIRH[i];
            pos = handle->u16HistPos[i];
        }
    }

    handle->ss_state = 0;
    handle->eFSMState = E_AF_FSM_STATE_WOBBLING;

    if (handle->u16CurPos > pos)
        handle->s8Dir = -1;
    else
        handle->s8Dir = 1;

    if (AF_ABS(handle->u16CurPos - pos) > 8)
        DRV_CAM_AF_WobbingReturnPeak(handle);
    else
        handle->u16CurPos = pos;
}

void DRV_CAM_AF_FSMCheckAFaccState(cam_af_handle_t *handle)
{
    int t;

    DRV_CAM_AF_Calc4ptSlope(handle);

    handle->avg8Slope = 0;
    for (t = 3; t > 0; t--)
    {
        handle->IdxSlope[t] = handle->IdxSlope[t - 1];
        handle->avg8Slope += handle->IdxSlope[t];
    }
    handle->IdxSlope[0] = handle->slope;
    handle->avg8Slope += handle->IdxSlope[0];
    handle->avg8Slope = handle->avg8Slope / 4;

    handle->WobblingMaxPosFrameCnt++;
    if (handle->UserSetting.WobblingMaxPosFPeriod != 0)
    {
        if (handle->WobblingMaxPosFrameCnt >= handle->UserSetting.WobblingMaxPosFPeriod)
        {
            handle->WobblingMaxPosFrameCnt = 0;
            DRV_CAM_AF_WobbingMoveByMaxAcc(handle);
        }
        else
        {
            DRV_CAM_AF_WobbingMoveBySlope(handle);
        }
    }
    else
    {
        DRV_CAM_AF_WobbingMoveByMaxAcc(handle);
    }

    handle->ss_state = 1;
    handle->eFSMState = E_AF_FSM_STATE_WOBBLING;

    if (handle->WobblingCnt < 2)
    {
        handle->wobbingStep = 1;
        handle->WobblingCnt++;
    }
    else
    {
        handle->WobblingCnt = 255;
        handle->wobbingStep = 0;
    }
}

static void AF_StartSearch(cam_af_handle_t *handle)
{
    handle->eFSMPreState = handle->eFSMState;
    handle->eFSMState = E_AF_FSM_STATE_SEARCH_START;
}

static void AF_CheckTrigger(cam_af_handle_t *handle)
{
    MI_ISP_AF_StatusType_t *pStatus = &handle->UserSetting.strStatus;
    MI_ISP_AF_FDAFInfoType_t *pInfo = &handle->UserSetting.strFDAFInfo;
    MI_ISP_AF_FDAFType_t *pFDAF = &handle->UserSetting.strFDAF;

    if (DRV_CAM_AF_CheckScene(handle) == 1)
    {
        AF_LOG(0x40, "[%s-%04d] AF_CheckScene == 1 \n", "DRV_CAM_AF_AlgoContinuous", 5317);

        if ((pFDAF->bEnable != E_SS_AF_FALSE) && (pInfo->u8FaceDetection == 1))
            AF_SetFaceWin(handle);

        AF_StartSearch(handle);
        pStatus->u16FDAFTrigger = 0;
        pStatus->u16FDAFUnStableCnt = 0;
        pInfo->u8FDStableCntTh = 0;
        handle->bForceTrigger = E_MS_FALSE;
        AF_LOG(0x1000, "Trigger1\n");
    }
    else if ((pStatus->u16FDAFTrigger == 1) || (handle->bForceTrigger == E_MS_TRUE))
    {
        AF_LOG(0x40, "[%s-%04d] AF_CheckScene == 1 \n", "DRV_CAM_AF_AlgoContinuous", 5343);

        AF_StartSearch(handle);
        pStatus->u16FDAFTrigger = 0;
        pInfo->u8FDStableCntTh = 0;
        handle->bForceTrigger = E_MS_FALSE;
        AF_LOG(0x1000, "Trigger2\n");
    }
    else if (pStatus->u16FDAFReTrigger == 1)
    {
        pStatus->u16FDAFReTrigger = 0;
        AF_StartSearch(handle);

        if ((pFDAF->bEnable == E_SS_AF_FALSE) || (pInfo->u8FaceDetection == 0))
        {
            pStatus->u16FDAFTrigger = 0;
            pInfo->u8FDStableCntTh = 0;
            handle->bForceTrigger = E_MS_FALSE;
        }
        else
        {
            pInfo->u8FDStableCntTh =
                (pStatus->u8NoFaceToFace == 0) ? (pFDAF->u8FDStableCntTh / 6) : pFDAF->u8FDStableCntTh;
            handle->u32FDReTriggerFaceArea = pStatus->u32FaceArea;
            handle->u32FDReTriggerFlag = 1;
        }
        AF_LOG(0x1000, "Trigger3\n");
    }
    else if ((pStatus->u8NoFaceToFaceMoveInAdvance == 1) && (pFDAF->bEnable == E_SS_AF_TRUE)
             && (handle->UserSetting.strBackUpPosition.bEnable == E_SS_AF_TRUE))
    {
        if (handle->u16CurPos == handle->u16BackUpFocusPos)
            pStatus->u8NoFaceToFaceMoveInAdvance = 0;
        else
            DRV_CAM_AF_MotorMoveToTargetPos(handle, handle->u16BackUpFocusPos,
                                            handle->UserSetting.strBackUpPosition.u8Step);
        AF_LOG(0x1000, "Trigger4\n");
    }
}

/* Only the continuous algorithm starts the auto exposure again, so do it here when another one or none runs. */
static void AF_ResumeAe(cam_af_handle_t *handle)
{
    MI_ISP_AE_SmStateType_e aeStateInfor = E_SS_AE_STATE_NORMAL;

    if (!handle->u8PausedAe)
        return;
    if ((handle->UserSetting.strAttr.eState == E_SS_AF_STATE_NORMAL)
        && (handle->UserSetting.strAttr.eType == E_SS_AF_OP_TYP_AUTO)
        && (handle->UserSetting.strAttr.eAlgo == E_SS_AF_ALGO_CONTINUOUS))
        return;

    MI_ISP_AE_SetState(handle->nDev, handle->nCh, &aeStateInfor);
    handle->u8PausedAe = 0;
}

static void AF_UpdateAeState(cam_af_handle_t *handle)
{
    MI_ISP_AE_SmStateType_e aeStateInfor = E_SS_AE_STATE_NORMAL;
    MI_ISP_AE_ModeType_e aeModeInfor = E_SS_AE_MODE_A;
    MI_ISP_AE_ExpoInfoType_t aeExpoInfor;
    MS_CAM_BOOL bSearching;

    memset(&aeExpoInfor, 0, sizeof(aeExpoInfor));
    MI_ISP_AE_GetState(handle->nDev, handle->nCh, &aeStateInfor);
    MI_ISP_AE_GetExpoMode(handle->nDev, handle->nCh, &aeModeInfor);
    MI_ISP_AE_QueryExposureInfo(handle->nDev, handle->nCh, &aeExpoInfor);

    if (aeExpoInfor.stHistWeightY.u32AvgY < 6)
    {
        handle->UserSetting.strAttr.eState = E_SS_AF_STATE_PAUSE;
        handle->u8DetectDarkPreview = 1;
        return;
    }

    bSearching = (handle->eFSMState == E_AF_FSM_STATE_SEARCH) || (handle->eFSMState == E_AF_FSM_STATE_FOCUSED);
    if (bSearching && (aeStateInfor == E_SS_AE_STATE_NORMAL))
    {
        aeStateInfor = E_SS_AE_STATE_PAUSE;
        MI_ISP_AE_SetState(handle->nDev, handle->nCh, &aeStateInfor);
        handle->u8PausedAe = 1;
    }
    else if (!bSearching && (aeStateInfor == E_SS_AE_STATE_PAUSE))
    {
        aeStateInfor = E_SS_AE_STATE_NORMAL;
        MI_ISP_AE_SetState(handle->nDev, handle->nCh, &aeStateInfor);
        handle->u8PausedAe = 0;
    }
    handle->Info.strQueryInfo.bIsStable = bSearching ? E_SS_AF_FALSE : E_SS_AF_TRUE;
}

void DRV_CAM_AF_AlgoContinuous(cam_af_handle_t *handle)
{
    if (handle->bCurPosInRange == E_MS_FALSE)
    {
        AF_DBG(0x40, 5294, "current position is out of range, move to nearest position in range \n");
        DRV_CAM_AF_MotorMoveToTargetPos(handle,
                                        AF_CLIP(handle->u16CurPos, handle->UserSetting.strMotor.u16MinMotorPos,
                                                handle->UserSetting.strMotor.u16MaxMotorPos),
                                        handle->UserSetting.strMotor.u16MaxMotorStep);
        return;
    }

    if (handle->u16CurPos != handle->u16TarPos)
    {
        AF_DBG(0x40, 5305, "motor has not reach previous target position, move to previous target position again \n");
        DRV_CAM_AF_MotorMoveToTargetPos(handle, handle->u16TarPos, handle->UserSetting.strMotor.u16MaxMotorStep);
        return;
    }

    DRV_CAM_AF_AccUpdateHistOneValue(handle);

    AF_CheckTrigger(handle);
    AF_UpdateAeState(handle);

    AF_DBG(0x40, 5489, "Dev = %d Ch = %d eFSMState = %d\n", handle->nDev, handle->nCh, handle->eFSMState);

    switch (handle->eFSMState)
    {
        case E_AF_FSM_STATE_SEARCH_START:
            if ((handle->UserSetting.strFDAF.bEnable == E_SS_AF_FALSE)
                || (handle->UserSetting.strFDAFInfo.u8FDStableCntTh == 0))
                DRV_CAM_AF_FSMSearchStart(handle);
            break;
        case E_AF_FSM_STATE_SEARCH:
            DRV_CAM_AF_FSMSearch(handle);
            break;
        case E_AF_FSM_STATE_FOCUSED:
            DRV_CAM_AF_FSMFocused(handle);
            break;
        case E_AF_FSM_STATE_UNSTABLE_STOP:
        case E_AF_FSM_STATE_WOBBLING:
        case E_AF_FSM_STATE_CHECK_SCENE:
            handle->u16Step = 0;
            break;
        default:
            break;
    }
}

void DRV_CAM_AF_AlgoOneShot(cam_af_handle_t *handle)
{
    if (handle->bReachStartPos == E_MS_FALSE)
    {
        if (handle->u16CurPos != handle->UserSetting.strMotor.u16MinMotorPos)
        {
            AF_DBG(0x20, 5548, "move to min motor position, u16MinMotorPos = %d, u16CurPos = %d \n",
                   handle->UserSetting.strMotor.u16MinMotorPos, handle->u16CurPos);
            DRV_CAM_AF_MotorMoveToTargetPos(handle, handle->UserSetting.strMotor.u16MinMotorPos,
                                     handle->UserSetting.strMotor.u16MaxMotorStep);
            return;
        }

        handle->bReachStartPos = E_MS_TRUE;
        DRV_CAM_AF_AccResetHistOneValue(handle);
        DRV_CAM_AF_AccResetLocalOneValue(handle);
    }

    if (handle->bFinishOneLoop == E_MS_FALSE)
    {
        if (handle->u16CurPos != handle->UserSetting.strMotor.u16MaxMotorPos)
        {
            AF_DBG(0x20, 5566, "move from min motor position to max motor position, u16CurPos = %d \n",
                   handle->u16CurPos);

            DRV_CAM_AF_AccUpdateHistOneValue(handle);
            DRV_CAM_AF_AccUpdateLocalOneValue(handle, handle->UserSetting.strOneShot.eAccSel);

            handle->u16Step = handle->UserSetting.strOneShot.u16MotorStep;
            handle->s8Dir = 1;

            DRV_CAM_AF_MotorMoveByDirAndStep(handle);
            return;
        }

        handle->bFinishOneLoop = E_MS_TRUE;
        handle->Info.strQueryInfo.bIsStable = E_SS_AF_TRUE;
    }

    if (handle->u16CurPos != handle->u16MaxAccPos)
    {
        AF_DBG(0x20, 5587, "move to max acc position, u16MaxAccPos = %d, u16CurPos = %d \n", handle->u16MaxAccPos,
               handle->u16CurPos);
        DRV_CAM_AF_MotorMoveToTargetPos(handle, handle->u16MaxAccPos, handle->UserSetting.strMotor.u16MaxMotorStep);
    }
}

MS_S32 DRV_CAM_AF_QueryInfo(cam_af_handle_t *handle, MI_ISP_AF_QueryInfoType_t *strQueryInfo)
{
    *strQueryInfo = handle->Info.strQueryInfo;

    return 0;
}

MS_S32 DRV_CAM_AF_Trigger(cam_af_handle_t *handle)
{
    handle->bReachStartPos = E_MS_FALSE;
    handle->bFinishOneLoop = E_MS_FALSE;

    handle->bCurUnstable = E_MS_FALSE;
    handle->bEverUnstable = E_MS_FALSE;
    handle->u8StableCnt = 0;

    DRV_CAM_AF_AccResetPreAllValue(handle);
    DRV_CAM_AF_AccResetFocusAllValue(handle);
    DRV_CAM_AF_AccResetHistOneValue(handle);
    DRV_CAM_AF_AccResetLocalOneValue(handle);

    handle->eFSMPreState = handle->eFSMState;
    handle->eFSMState = E_AF_FSM_STATE_SEARCH_START;
    handle->Info.strQueryInfo.bIsStable = E_SS_AF_FALSE;

    return 0;
}

void DRV_CAM_AF_InitParameters(cam_af_handle_t *handle)
{
    MS_U16 i;

    handle->strAfVerInfo.u32ReleaseDate = 20240530;
    handle->strAfVerInfo.u32ReportID = 0;
    handle->strAfVerInfo.u8Major = 1;
    handle->strAfVerInfo.u8Minor = 1;
    handle->strAfVerInfo.u8TestVer = 0;
    handle->strAfVerInfo.u8Reserve = 0;

    handle->nDev = handle->AfInitParameter->nDev;
    handle->nCh = handle->AfInitParameter->nCh;

    if ((handle->AfInitParameter->MaxMotorPos == 0) || (handle->AfInitParameter->MaxMotorStep == 0)
        || (handle->AfInitParameter->InitPos < handle->AfInitParameter->MinMotorPos)
        || (handle->AfInitParameter->InitPos > handle->AfInitParameter->MaxMotorPos))
    {
        AF_ERR(5645, "Error!! Initial motor parameters got from motor driver are unreasonable. \n");
        AF_ERR(5647, "InitPos = %d, MinMotorPos = %d, MaxMotorPos = %d, MinMotorStep = %d, MaxMotorStep = %d \n",
               handle->AfInitParameter->InitPos, handle->AfInitParameter->MinMotorPos,
               handle->AfInitParameter->MaxMotorPos, handle->AfInitParameter->MinMotorStep,
               handle->AfInitParameter->MaxMotorStep);
    }

    handle->AfOutputParameter->Change_Motor = 0;
    handle->AfOutputParameter->FocusPos = handle->AfInitParameter->InitPos;

    HAL_CAM_AfInitParametersHWWin(&handle->UserSetting.strHWWin);
    HAL_CAM_AfInitParametersHWFilterAttr(&handle->UserSetting.strHWFilterAttr);
    HAL_CAM_AfInitParametersHWFilterSq(&handle->UserSetting.strHWFilterSq);
    HAL_CAM_AfInitParametersHWBNR(&handle->UserSetting.strHWBNR);
    HAL_CAM_AfInitParametersHWYParam(&handle->UserSetting.strHWYParam);
    HAL_CAM_AfInitParametersHWSource(&handle->UserSetting.strHWSource);
    HAL_CAM_AfInitParametersHWPreFilter(&handle->UserSetting.strHWPreFilter);
    HAL_CAM_AfInitParametersHWYMap(&handle->UserSetting.strHWYMap);
    HAL_CAM_AfInitParametersHWLdg(&handle->UserSetting.strHWLdg);
    HAL_CAM_AfInitParametersHWPeakMode(&handle->UserSetting.strHWPeakMode);

    handle->pAF_SetHWWin(handle, &handle->UserSetting.strHWWin);
    handle->pAF_SetHWFilterAttr(handle, &handle->UserSetting.strHWFilterAttr);
    handle->pAF_SetHWFilterSq(handle, &handle->UserSetting.strHWFilterSq);
    handle->pAF_SetHWBNR(handle, &handle->UserSetting.strHWBNR);
    handle->pAF_SetHWYParam(handle, &handle->UserSetting.strHWYParam);
    handle->pAF_SetHWSource(handle, &handle->UserSetting.strHWSource);
    handle->pAF_SetHWPreFilter(handle, &handle->UserSetting.strHWPreFilter);
    handle->pAF_SetHWYMap(handle, &handle->UserSetting.strHWYMap);
    handle->pAF_SetHWLdg(handle, &handle->UserSetting.strHWLdg);
    handle->pAF_SetHWPeakMode(handle, &handle->UserSetting.strHWPeakMode);

    handle->Info.strQueryInfo.bIsStable = E_SS_AF_FALSE;
    handle->Info.strQueryInfo.u16CurMotorPos = 320;

    handle->UserSetting.strAttr.eState = E_SS_AF_STATE_NORMAL;
    handle->UserSetting.strAttr.eType = E_SS_AF_OP_TYP_AUTO;
    handle->UserSetting.strAttr.u16ManualMotorPos = handle->AfInitParameter->MinMotorPos;
    handle->UserSetting.strAttr.eAlgo = E_SS_AF_ALGO_CONTINUOUS;

    handle->UserSetting.strMotor.u16MinMotorPos = 320;
    handle->UserSetting.strMotor.u16MaxMotorPos = 700;
    handle->UserSetting.strMotor.u16MinMotorStep = handle->AfInitParameter->MinMotorStep;
    handle->UserSetting.strMotor.u16MaxMotorStep = 50;

    handle->UserSetting.strAccWeight.u8WinNumX = 16;
    handle->UserSetting.strAccWeight.u8WinNumY = 1;
    handle->UserSetting.strAccWeight.bEqualWinWgt = E_SS_AF_TRUE;
    for (i = 0; i < 256; i++)
        handle->UserSetting.strAccWeight.u8WinWgt[i] = 255;
    handle->UserSetting.strAccWeight.bIIRHBlendEn = E_SS_AF_FALSE;
    handle->UserSetting.strAccWeight.u8IIRHWgt_FirstBlendIIRL = 255;
    handle->UserSetting.strAccWeight.u8IIRHWgt_SecondBlendSBLV = 255;
    handle->UserSetting.strAccWeight.u8IIRHWgt_ThirdBlendSBLH = 255;

    handle->UserSetting.strOneShot.eAccSel = E_SS_AF_ACC_SBLV;
    handle->UserSetting.strOneShot.u16MotorStep = 10;

    handle->UserSetting.strSceneChange.ePreAfAccSel = E_SS_AF_ACC_IIRH;
    handle->UserSetting.strSceneChange.u8PreAeAccDiffThOft = 20;
    handle->UserSetting.strSceneChange.u8PreAeAccDiffThSlp = 5;
    handle->UserSetting.strSceneChange.u8PreAeAccCntThOft = 20;
    handle->UserSetting.strSceneChange.u8PreAeAccCntThSlp = 0;
    handle->UserSetting.strSceneChange.u8PreAfAccDiffThOft = 20;
    handle->UserSetting.strSceneChange.u8PreAfAccDiffThSlp = 0;
    handle->UserSetting.strSceneChange.u8PreAfAccCntThOft = 20;
    handle->UserSetting.strSceneChange.u8PreAfAccCntThSlp = 0;
    handle->UserSetting.strSceneChange.eFocusAfAccSel = E_SS_AF_ACC_IIRL;
    handle->UserSetting.strSceneChange.u8FocusAeAccDiffTh = 100;
    handle->UserSetting.strSceneChange.u8FocusAeAccCntTh = 20;
    handle->UserSetting.strSceneChange.u8FocusAfAccDiffTh = 10;
    handle->UserSetting.strSceneChange.u8FocusAfAccCntTh = 20;
    handle->UserSetting.strSceneChange.u8StableCntTh = 15;

    handle->UserSetting.SpeedRatio = 24;
    handle->UserSetting.Speedstep1_0 = 12;
    handle->UserSetting.Speedstep1_1 = 26;
    handle->UserSetting.Speedstep1_2 = 16;
    handle->UserSetting.Speedstep1_4 = 13;
    handle->UserSetting.SpeedCtrlMethod = 1;
    handle->UserSetting.SpeedCtrlStartstep = 2;
    handle->UserSetting.maxSpeedstep = 26;

    handle->UserSetting.strSearchStart.u16SearchMotorStep = 10;
    handle->UserSetting.strSearchStart.u16SearchMotorDirByPosTh = 400;
    handle->UserSetting.strSearchStart.eSearchAccSel = E_SS_AF_ACC_SBLV;

    handle->UserSetting.strSearch.u8MinMaxAccRatioPeakThOft = 1;
    handle->UserSetting.strSearch.u8MinMaxAccRatioPeakThSlp = 0;
    handle->UserSetting.strSearch.u8AccDecCntPeakTh = 20;
    handle->UserSetting.strSearch.u8NowFakeMaxAccRatioPeakTh = 5;
    handle->UserSetting.strSearch.u8AccDecCntWrongDirTh = 20;
    handle->UserSetting.strSearch.u8NowFakeMaxAccRatioWrongDirTh = 5;

    handle->UserSetting.WobblingMaxPosFPeriod = 0;
    handle->UserSetting.WobblingFlatSlopeTh = 5;

    handle->u8InitialSkipFrames = 10;
    handle->bFirstSearch = E_MS_TRUE;
    handle->eFSMState = E_AF_FSM_STATE_SEARCH_START;
    handle->eFSMPreState = E_AF_FSM_STATE_INIT;
    handle->u16CurFPSx10 = 300;
    handle->u8ThByFPS = 0;

    handle->strMotorHWLimit.u16MinMotorPos = handle->AfInitParameter->MinMotorPos;
    handle->strMotorHWLimit.u16MaxMotorPos = handle->AfInitParameter->MaxMotorPos;
    handle->strMotorHWLimit.u16MinMotorStep = handle->AfInitParameter->MinMotorStep;
    handle->strMotorHWLimit.u16MaxMotorStep = handle->AfInitParameter->MaxMotorStep;
    handle->u16CurPos = handle->AfInitParameter->InitPos;
    handle->u16TarPos = handle->AfInitParameter->InitPos;
    handle->u16EverMinPos = handle->AfInitParameter->MaxMotorPos;
    handle->u16EverMaxPos = handle->AfInitParameter->MinMotorPos;
    handle->u16TempPos = handle->AfInitParameter->MinMotorPos;
    handle->u16Step = handle->AfInitParameter->MinMotorStep;
    handle->s8Dir = 1;
    handle->bCurPosInRange = E_MS_FALSE;
    handle->bCurPosIsBoundary = E_MS_FALSE;

    handle->ePreAfAccSel = E_SS_AF_ACC_MAX;
    handle->eFocusAfAccSel = E_SS_AF_ACC_MAX;
    DRV_CAM_AF_AccResetPreAllValue(handle);
    DRV_CAM_AF_AccResetFocusAllValue(handle);
    DRV_CAM_AF_AccResetHistOneValue(handle);
    DRV_CAM_AF_AccResetLocalOneValue(handle);

    handle->bReachStartPos = E_MS_FALSE;
    handle->bFinishOneLoop = E_MS_FALSE;

    handle->bCurUnstable = E_MS_FALSE;
    handle->bEverUnstable = E_MS_FALSE;
    handle->u8StableCnt = 0;

    handle->u32MaxFaceFV = 0;
    handle->u32PreFVVariation = 0;
    handle->u32StartAcc = 0;
    handle->u16StartPos = handle->AfInitParameter->InitPos;

    handle->u8MinMaxAccRatio = 0;
    handle->u8StartMaxAccRatio = 0;
    handle->u8NowMaxAccRatio = 0;
    handle->u8NowFakeMaxAccRatio = 0;
    handle->u8MinMaxAccRatioPeakTh = 0;

    handle->eAccHillType = E_AF_ACC_NULLHILL;
    handle->u8AccIncCnt = 0;
    handle->u8AccDecCnt = 0;

    handle->bEverChangeDir = E_MS_FALSE;
    handle->bAccPeak = E_MS_FALSE;

    handle->u8FocusDelayCnt = 2;
    handle->ss_state = 0;

    handle->wobbingStep = 1;

    handle->u8FaceMode = 0;
    handle->bForceTrigger = E_MS_FALSE;
    handle->u8FirstCheckFDFrameStable = 0;
    handle->u8EverIntoSearchStart = 0;
    handle->u8EverDoAF = 0;
    handle->u8DetectFlatZoneEnable = 0;
    handle->u8DetectDarkPreview = 0;
    handle->u8DetectDarkToBrightCnt = 0;
    handle->u16BackUpFocusPos = 408;
    handle->u32PeakValue = 0;
    handle->u32NowFVVariation = 0;
    handle->u32PeakFVVariation = 0;
    handle->u32PeakFVVariationPos = 0;
    handle->u32FocusLuma = 0;
    handle->u16FocusAWB = 0;
    handle->u16PreAWB = 2300;
    handle->u32FocusFVValue_IIRH = 0;
    handle->u32FocusFVValue_IIRL = 0;
    handle->u32FocusFVValue_SBLV = 0;
    handle->u32FocusFVValue_SBLH = 0;
    handle->u32NowFVValue_IIRH = 0;
    handle->u32NowFVValue_IIRL = 0;
    handle->u32NowFVValue_SBLV = 0;
    handle->u32NowFVValue_SBLH = 0;
    handle->u32ReTriggerFaceArea = 0;
    handle->u32ReTriggerFlag = 0;
    handle->u32FDReTriggerFaceArea = 0;
    handle->u32FDReTriggerFlag = 0;
    handle->u8CheckMotionCnt = 0;
    handle->u8UnStableCnt = 0;
    handle->u8CheckDir = 0;
    handle->u8AEStableCnt = 0;
    handle->u8DetectFlatZoneCnt = 0;
    handle->u8EverDetectFlatZone = 0;
    handle->u8ReachBoundaryCnt = 0;
    handle->u8ReachBoundaryCntFlag = 0;
    handle->CheckDir = 0;

    handle->UserSetting.strAdjustIII.eFDAccSel = E_SS_AF_ACC_SBLV;
    handle->UserSetting.strAdjustIII.eNoFDAccSel = E_SS_AF_ACC_IIRL;
    handle->UserSetting.strAdjustIII.eSearchLowLuxAccSel = E_SS_AF_ACC_IIRH;
    handle->UserSetting.strAdjustIII.u16BlendLowLuxFilterTh = 8192;
    handle->UserSetting.strAdjustIII.u16ProtectTh_Low = 25;
    handle->UserSetting.strAdjustIII.u16ProtectTh_High = 100;
    handle->UserSetting.strAdjustIII.u16StableAWBTh = 300;
    handle->UserSetting.strAdjustIII.u8CompensationRatio = 11;
    handle->UserSetting.strAdjustIII.u8SearchParamScaleUp = 1;
    handle->UserSetting.strAdjustIII.u8LocalBlurDetectAfThUp = 180;
    handle->UserSetting.strAdjustIII.u8LocalStableAfTh = 2;
    handle->UserSetting.strAdjustIII.u8LocalStableAeTh = 2;

    handle->UserSetting.strFDAEInfo.u8IsStable = 0;

    handle->UserSetting.strAWBInfo.u16CurAWBCT = 0;

    handle->UserSetting.strBackUpPosition.bEnable = E_SS_AF_FALSE;
    handle->UserSetting.strBackUpPosition.u8Step = 10;

    handle->UserSetting.strOffset.bEnable = E_SS_AF_FALSE;
    handle->UserSetting.strOffset.s16Offset = 0;

    handle->UserSetting.strAdjustII.u16VariationTh = 100;
    handle->UserSetting.strAdjustII.u8DetectFlatTh = 40;
    handle->UserSetting.strAdjustII.u8FlatStep = 30;
    handle->UserSetting.strAdjustII.u8AddStep = 3;
    handle->UserSetting.strAdjustII.u8DecStep = 3;
    handle->UserSetting.strAdjustII.u8LocalMotionAfTh = 90;
    handle->UserSetting.strAdjustII.u8LocalMotionAeTh = 20;
    handle->UserSetting.strAdjustII.u8LocalBlurDetectAfTh = 30;
    handle->UserSetting.strAdjustII.u8LocalBlurDetectAeTh = 30;
    handle->UserSetting.strAdjustII.u8AvoidAccJumpTh = 30;
    handle->UserSetting.strAdjustII.u8AvoidFlatTh = 25;

    handle->UserSetting.strStartVCMPos.eMode = E_SS_AF_POS_CUSTOMIZE;
    handle->UserSetting.strStartVCMPos.u16Pos = 345;

    handle->UserSetting.strStatus.u32FocusArea = 0;
    handle->UserSetting.strStatus.u32FaceArea = 0;
    handle->UserSetting.strStatus.u32PreFaceArea = 0;
    handle->UserSetting.strStatus.u32FocusFaceFV = 0;
    handle->UserSetting.strStatus.u32FaceFV = 0;
    handle->UserSetting.strStatus.u32PreFaceFV = 0;
    handle->UserSetting.strStatus.u32FocusFaceLuma = 0;
    handle->UserSetting.strStatus.u32FaceLuma = 0;
    handle->UserSetting.strStatus.u32PreFaceLuma = 0;
    handle->UserSetting.strStatus.u32IIRL_Max = 0;
    handle->UserSetting.strStatus.u32IIRH_Max = 0;
    handle->UserSetting.strStatus.u32SBLV_Max = 0;
    handle->UserSetting.strStatus.u32SBLH_Max = 0;
    handle->UserSetting.strStatus.u16DetectMotion1 = 0;
    handle->UserSetting.strStatus.u16DetectMotion2 = 0;
    handle->UserSetting.strStatus.u16DetectMotion3 = 0;
    handle->UserSetting.strStatus.u16FDAFTrigger = 0;
    handle->UserSetting.strStatus.u16FDAFUnStableCnt = 0;
    handle->UserSetting.strStatus.u16FDAFReTrigger = 0;
    handle->UserSetting.strStatus.u16PointX = 0;
    handle->UserSetting.strStatus.u16PointY = 0;
    handle->UserSetting.strStatus.u8FirstSearchPeakDone = 0;
    handle->UserSetting.strStatus.u8NoFaceToFace = 0;
    handle->UserSetting.strStatus.u8NoFaceToFaceMoveInAdvance = 0;
    handle->UserSetting.strStatus.u8StopUpDatePosition = 1;
    handle->UserSetting.strStatus.u8FVDetectMotion = 0;

    handle->UserSetting.strFDAFInfo.u16MinX = 0;
    handle->UserSetting.strFDAFInfo.u16MinY = 0;
    handle->UserSetting.strFDAFInfo.u16MaxX = 0;
    handle->UserSetting.strFDAFInfo.u16MaxY = 0;
    handle->UserSetting.strFDAFInfo.u16PreMinX = 0;
    handle->UserSetting.strFDAFInfo.u16PreMinY = 0;
    handle->UserSetting.strFDAFInfo.u16PreMaxX = 0;
    handle->UserSetting.strFDAFInfo.u16PreMaxY = 0;
    handle->UserSetting.strFDAFInfo.u8FDStableCntTh = 0;
    handle->UserSetting.strFDAFInfo.u8FaceDetection = 0;

    handle->UserSetting.strFDAF.bEnable = E_SS_AF_FALSE;
    handle->UserSetting.strFDAF.u16LegacyAF[0] = 443;
    handle->UserSetting.strFDAF.u16LegacyAF[1] = 350;
    handle->UserSetting.strFDAF.u16LegacyAF[2] = 581;
    handle->UserSetting.strFDAF.u16LegacyAF[3] = 700;
    handle->UserSetting.strFDAF.u16FDStableArea[0] = 120;
    handle->UserSetting.strFDAF.u16FDStableArea[1] = 200;
    handle->UserSetting.strFDAF.u16FDStableArea[2] = 900;
    handle->UserSetting.strFDAF.u16FDStableArea[3] = 850;
    handle->UserSetting.strFDAF.u8FDSensitivity = 75;
    handle->UserSetting.strFDAF.u8FDYSensitivity = 80;
    handle->UserSetting.strFDAF.u8FDReTriggerSensitivity = 50;
    handle->UserSetting.strFDAF.u8FDStableCntTh = 10;
    handle->UserSetting.strFDAF.u8FDAreaStableTh = 10;
    handle->UserSetting.strFDAF.u8FDAccStableTh = 20;
    handle->UserSetting.strFDAF.u8FDYStableTh = 20;
    handle->UserSetting.strFDAF.u8FDCoorXInStableTh = 20;
    handle->UserSetting.strFDAF.u8FDCoorYInStableTh = 30;
    handle->UserSetting.strFDAF.u8FDCoorXOutStableTh = 40;
    handle->UserSetting.strFDAF.u8FDCoorYOutStableTh = 50;
    handle->UserSetting.strFDAF.u8PreFDAccStableTh = 10;
    handle->UserSetting.strFDAF.u8PreFDMotionStableTh = 20;
    handle->UserSetting.strFDAF.u8PreFDYStableTh = 20;
    handle->UserSetting.strFDAF.u8PreFDAreaDetectMotion = 15;
    handle->UserSetting.strFDAF.u8PreFDCoorDetectMotion = 15;

    handle->UserSetting.strDetectFlatZone.bEnable = E_SS_AF_FALSE;
    handle->UserSetting.strDetectFlatZone.u16Th = 50;
    handle->UserSetting.strDetectFlatZone.u16MotorPos = 347;

    handle->UserSetting.strAdjust.u16AFTable[0] = 80;
    handle->UserSetting.strAdjust.u16AFTable[1] = 78;
    handle->UserSetting.strAdjust.u16AFTable[2] = 74;
    handle->UserSetting.strAdjust.u16AFTable[3] = 68;
    handle->UserSetting.strAdjust.u16AFTable[4] = 50;
    handle->UserSetting.strAdjust.u8CheckMotionCnt = 3;
    handle->UserSetting.strAdjust.u8MotionAeAccDiffTh = 15;
    handle->UserSetting.strAdjust.u8MotionAeAccCntTh = 20;
    handle->UserSetting.strAdjust.u8MotionAfAccDiffTh = 10;
    handle->UserSetting.strAdjust.u8MotionAfAccCntTh = 15;
    handle->UserSetting.strAdjust.u8UnStableCntTh = 0;
    handle->UserSetting.strAdjust.u8AEStableCntTh = 10;
    handle->UserSetting.strAdjust.u8AfAccDelay = 1;

    for (i = 0; i < 16; i++)
    {
        handle->UserSetting.strAdjustII.u16FocusAfAccCntTh_ByGain[i] = 100;
        handle->UserSetting.strAdjustII.u16FocusAfAccDiffTh_ByGain[i] = 100;
    }

    for (i = 0; i < 256; i++)
    {
        handle->UserSetting.strFDAFInfo.u8WinWgt[i] = 255;
        handle->UserSetting.strAdjust.u8TriggerWinWgt[i] = 1;
    }

    for (i = 0; i < 5; i++)
    {
        handle->UserSetting.strAdjust.u16SearchMotorStep_ADJ[i] = 0;
        handle->UserSetting.strAdjust.u16FocusAfAccCntTh_ADJ[i] = 100;
        handle->UserSetting.strAdjust.u16FocusAfAccDiffTh_ADJ[i] = 100;
    }
}

void DRV_CAM_AF_InitFuncPtr(cam_af_handle_t *handle)
{
    handle->pAF_SetAdjustIII = DRV_CAM_AF_SetAdjustIII;
    handle->pAF_GetAdjustIII = DRV_CAM_AF_GetAdjustIII;
    handle->pAF_SetFDAEInfo = DRV_CAM_AF_SetFDAEInfo;
    handle->pAF_GetFDAEInfo = DRV_CAM_AF_GetFDAEInfo;
    handle->pAF_SetAWBInfo = DRV_CAM_AF_SetAwbInfo;
    handle->pAF_GetAWBInfo = DRV_CAM_AF_GetAwbInfo;
    handle->pAF_SetBackUpPosition = DRV_CAM_AF_SetBackUpPosition;
    handle->pAF_GetBackUpPosition = DRV_CAM_AF_GetBackUpPosition;
    handle->pAF_SetOffset = DRV_CAM_AF_SetOffset;
    handle->pAF_GetOffset = DRV_CAM_AF_GetOffset;
    handle->pAF_SetAdjustII = DRV_CAM_AF_SetAdjustII;
    handle->pAF_GetAdjustII = DRV_CAM_AF_GetAdjustII;
    handle->pAF_SetStartVCMPos = DRV_CAM_AF_SetStartVCMPos;
    handle->pAF_GetStartVCMPos = DRV_CAM_AF_GetStartVCMPos;
    handle->pAF_SetStatus = DRV_CAM_AF_SetStatus;
    handle->pAF_GetStatus = DRV_CAM_AF_GetStatus;
    handle->pAF_GetAFVerInfo = DRV_CAM_AF_GetAfVerInfo;
    handle->pAF_SetFDAFInfo = DRV_CAM_AF_SetFDAFInfo;
    handle->pAF_GetFDAFInfo = DRV_CAM_AF_GetFDAFInfo;
    handle->pAF_SetFDAF = DRV_CAM_AF_SetFDAF;
    handle->pAF_GetFDAF = DRV_CAM_AF_GetFDAF;
    handle->pAF_SetDetectFlatZone = DRV_CAM_AF_SetDetectFlatZone;
    handle->pAF_GetDetectFlatZone = DRV_CAM_AF_GetDetectFlatZone;
    handle->pAF_SetAdjust = DRV_CAM_AF_SetAdjust;
    handle->pAF_GetAdjust = DRV_CAM_AF_GetAdjust;
    handle->pAF_QueryInfo = DRV_CAM_AF_QueryInfo;
    handle->pAF_Trigger = DRV_CAM_AF_Trigger;
    handle->pAF_ForceTrigger = DRV_CAM_AF_ForceTrigger;
    handle->pAF_SetHWWin = DRV_CAM_AF_SetHwWin;
    handle->pAF_GetHWWin = DRV_CAM_AF_GetHwWin;
    handle->pAF_SetHWFilterAttr = DRV_CAM_AF_SetHwFilterAttr;
    handle->pAF_GetHWFilterAttr = DRV_CAM_AF_GetHwFilterAttr;
    handle->pAF_SetHWFilterSq = DRV_CAM_AF_SetHwFilterSq;
    handle->pAF_GetHWFilterSq = DRV_CAM_AF_GetHwFilterSq;
    handle->pAF_SetHWBNR = DRV_CAM_AF_SetHwBnr;
    handle->pAF_GetHWBNR = DRV_CAM_AF_GetHwBnr;
    handle->pAF_SetHWYParam = DRV_CAM_AF_SetHwYParam;
    handle->pAF_GetHWYParam = DRV_CAM_AF_GetHwYParam;
    handle->pAF_SetHWSource = DRV_CAM_AF_SetHwSource;
    handle->pAF_GetHWSource = DRV_CAM_AF_GetHwSource;
    handle->pAF_SetHWPreFilter = DRV_CAM_AF_SetHwPreFilter;
    handle->pAF_GetHWPreFilter = DRV_CAM_AF_GetHwPreFilter;
    handle->pAF_SetHWYMap = DRV_CAM_AF_SetHwYMap;
    handle->pAF_GetHWYMap = DRV_CAM_AF_GetHwYMap;
    handle->pAF_SetHWLdg = DRV_CAM_AF_SetHwLdg;
    handle->pAF_GetHWLdg = DRV_CAM_AF_GetHwLdg;
    handle->pAF_SetHWPeakMode = DRV_CAM_AF_SetHwPeakMode;
    handle->pAF_GetHWPeakMode = DRV_CAM_AF_GetHwPeakMode;
    handle->pAF_SetAttr = DRV_CAM_AF_SetAttr;
    handle->pAF_GetAttr = DRV_CAM_AF_GetAttr;
    handle->pAF_SetMotor = DRV_CAM_AF_SetMotor;
    handle->pAF_GetMotor = DRV_CAM_AF_GetMotor;
    handle->pAF_SetAccWeight = DRV_CAM_AF_SetAccWeight;
    handle->pAF_GetAccWeight = DRV_CAM_AF_GetAccWeight;
    handle->pAF_SetOneShot = DRV_CAM_AF_SetOneShot;
    handle->pAF_GetOneShot = DRV_CAM_AF_GetOneShot;
    handle->pAF_SetSceneChange = DRV_CAM_AF_SetSceneChange;
    handle->pAF_GetSceneChange = DRV_CAM_AF_GetSceneChange;
    handle->pAF_SetSearchStart = DRV_CAM_AF_SetSearchStart;
    handle->pAF_GetSearchStart = DRV_CAM_AF_GetSearchStart;
    handle->pAF_SetSearch = DRV_CAM_AF_SetSearch;
    handle->pAF_GetSearch = DRV_CAM_AF_GetSearch;
    handle->pAF_GetVersionInfo = DRV_CAM_AF_GetVersionInfo;
}

void DRV_CAM_AF_UpdateInputParameters(cam_af_handle_t *handle)
{
    AF_DBG(0x1, 6100, "fps = %d, CurPos = %d \n", handle->AfInputParameter->fps, handle->AfInputParameter->CurPos);

    handle->u16DbgLevel = handle->AfInputParameter->tAFDebug->AF_DEBUG_LEVEL;
    handle->u16CurPos = handle->AfInputParameter->CurPos;
    handle->u16CurFPSx10 = handle->AfInputParameter->fps * 10;
    handle->u8ThByFPS = AF_CLIP(3 - handle->u16CurFPSx10 / 100, 0, 2);

    DRV_CAM_AF_MotorUpdateStatus(handle);
    DRV_CAM_AF_MotorUpdateHistPos(handle);
    DRV_CAM_AF_MotorUpdateEverPos(handle);
    DRV_CAM_AF_AccUpdateAllValue(handle);
    DRV_CAM_AF_AccUpdateOneValue(handle);
}

void DRV_CAM_AF_UpdateOutputParameters(cam_af_handle_t *handle)
{
    if (handle->u16TarPos != handle->u16CurPos)
    {
        handle->AfOutputParameter->Change_Motor = 1;
    }
    else
    {
        handle->AfOutputParameter->Change_Motor = 0;
    }
    handle->AfOutputParameter->FocusPos = handle->u16TarPos;

    AF_DBG(0x2, 6129, "Change_Motor = %d, FocusPos = %d \n", handle->AfOutputParameter->Change_Motor,
           handle->AfOutputParameter->FocusPos);
}

static void AF_InitialSkip(cam_af_handle_t *handle)
{
    MI_ISP_AF_StatusType_t *pStatus = &handle->UserSetting.strStatus;

    if (pStatus->u8FirstSearchPeakDone != 0)
    {
        handle->u8InitialSkipFrames--;
    }
    else
    {
        handle->Info.strQueryInfo.bIsStable = E_SS_AF_TRUE;

        if ((handle->UserSetting.strFDAFInfo.u8FaceDetection == 0)
            || (handle->UserSetting.strFDAF.bEnable == E_SS_AF_FALSE))
        {
            AF_SetLegacyWin(handle, E_MS_FALSE);

            if (handle->UserSetting.strFDAEInfo.u8IsStable != 1)
            {
                handle->u8InitialSkipFrames = 10;
                handle->u8AEStableCnt = 0;
            }
            else if (handle->u8AEStableCnt < 11)
            {
                handle->u8InitialSkipFrames--;
                handle->u8AEStableCnt++;
            }
            else
            {
                handle->u8InitialSkipFrames = 0;
                handle->u8AEStableCnt = 0;
            }
            AF_LOG(0x1000, "AFSkipNoFaceFrame\n");
        }
        else
        {
            if (handle->u8FirstCheckFDFrameStable != 0)
            {
                handle->u8InitialSkipFrames--;
            }
            else if (handle->UserSetting.strFDAFInfo.u8FDStableCntTh == 0)
            {
                handle->u8InitialSkipFrames = 3;
                handle->u8FirstCheckFDFrameStable = 1;
            }
            else
            {
                handle->u8InitialSkipFrames = 10;
            }
            AF_LOG(0x1000, "AFSkipFaceFrame\n");
        }

        if (handle->u8InitialSkipFrames == 0)
        {
            AF_LOG(0x1000, "InitialSkipFrames\n");
            handle->eFSMState = E_AF_FSM_STATE_SEARCH_START;
        }
    }

    pStatus->u8UpdateFDCoor = 0;
    AF_LOG(0x1000, "SkipFaceFrameDec %d\n", handle->u8InitialSkipFrames);
}

static void AF_ForceSearch(cam_af_handle_t *handle)
{
    handle->bForceTrigger = E_MS_FALSE;
    handle->bEverUnstable = E_MS_FALSE;
    handle->u8StableCnt = 0;
    handle->UserSetting.strStatus.u16FDAFTrigger = 0;
    AF_StartSearch(handle);
}

MS_S32 DoAf(AfHandle Handle, AfInput_t *input_param, AfOutput_t *output_param)
{
    cam_af_handle_t *handle = (cam_af_handle_t *)Handle;
    MI_ISP_AF_StatusType_t *pStatus = &handle->UserSetting.strStatus;
    MI_ISP_AE_ExpoInfoType_t aeExpoInfor;
    MI_ISP_AE_FDParamType_t fdAe;
    MI_ISP_AWB_QueryInfoType_t awbInfo;
    MI_ISP_AE_ExpoValueType_t aeExpo;
    MI_ISP_AE_SmStateType_e aeStateInfor = E_SS_AE_STATE_NORMAL;
    MI_ISP_AE_ModeType_e aeModeInfor = E_SS_AE_MODE_A;
    MS_U16 StartPos;

    memset(&aeExpoInfor, 0, sizeof(aeExpoInfor));
    memset(&fdAe, 0, sizeof(fdAe));
    memset(&awbInfo, 0, sizeof(awbInfo));
    memset(&aeExpo, 0, sizeof(aeExpo));

    handle->AfInputParameter = input_param;
    handle->AfOutputParameter = output_param;
    handle->nDev = input_param->nDev;
    handle->nCh = input_param->nCh;

    MI_ISP_AE_GetFaceDetectParam(handle->nDev, handle->nCh, &fdAe);
    MI_ISP_AE_QueryExposureInfo(handle->nDev, handle->nCh, &aeExpoInfor);
    handle->UserSetting.strFDAEInfo.u8IsStable = aeExpoInfor.bIsStable;
    MI_ISP_AWB_QueryInfo(handle->nDev, handle->nCh, &awbInfo);
    handle->UserSetting.strAWBInfo.u16CurAWBCT = awbInfo.u16ColorTemp;

    if ((fdAe.bEnable == E_SS_AE_FALSE)
        || ((pStatus->u16FDAE_MinX == 0) && (pStatus->u16FDAE_MinY == 0) && (pStatus->u16FDAE_MaxX == 0) && (pStatus->u16FDAE_MaxY == 0)))
    {
        pStatus->u16FDAE_MinX = handle->UserSetting.strHWWin.stParaAPI[0].u32StartX;
        pStatus->u16FDAE_MinY = handle->UserSetting.strHWWin.stParaAPI[0].u32StartY;
        pStatus->u16FDAE_MaxX = handle->UserSetting.strHWWin.stParaAPI[0].u32EndX;
        pStatus->u16FDAE_MaxY = handle->UserSetting.strHWWin.stParaAPI[0].u32EndY;
    }

    if ((handle->u8InitialSkipFrames != 0) && (handle->UserSetting.strAttr.eType != E_SS_AF_OP_TYP_MANUAL)
        && (pStatus->u8FirstSearchPeakDone == 0) && (handle->u8EverIntoSearchStart == 0))
    {
        if (handle->UserSetting.strStartVCMPos.eMode == E_SS_AF_POS_MIN)
            StartPos = handle->UserSetting.strMotor.u16MinMotorPos;
        else if (handle->UserSetting.strStartVCMPos.eMode == E_SS_AF_POS_MAX)
            StartPos = handle->UserSetting.strMotor.u16MaxMotorPos;
        else
            StartPos = handle->UserSetting.strStartVCMPos.u16Pos;

        DRV_CAM_AF_MotorMoveToDefaultTargetPos(handle, StartPos, handle->UserSetting.strMotor.u16MaxMotorStep);
        handle->u16CurPos = handle->AfInputParameter->CurPos;
        DRV_CAM_AF_UpdateOutputParameters(handle);
    }

    if (handle->AfInputParameter->tAFDebug->AF_DEBUG_ENABLE_AF == 0)
        return 0;

    if (handle->bInited == E_MS_FALSE)
    {
        handle->bInited = E_MS_TRUE;
        handle->pAF_SetHWWin(handle, &handle->UserSetting.strHWWin);
        handle->pAF_SetHWFilterAttr(handle, &handle->UserSetting.strHWFilterAttr);
        handle->pAF_SetHWFilterSq(handle, &handle->UserSetting.strHWFilterSq);
        handle->pAF_SetHWBNR(handle, &handle->UserSetting.strHWBNR);
        handle->pAF_SetHWYParam(handle, &handle->UserSetting.strHWYParam);
        handle->pAF_SetHWPreFilter(handle, &handle->UserSetting.strHWPreFilter);
        handle->pAF_SetHWLdg(handle, &handle->UserSetting.strHWLdg);
        handle->pAF_SetHWPeakMode(handle, &handle->UserSetting.strHWPeakMode);
    }
    handle->u8EverDoAF = 1;

    handle->UserSetting.strSearchStart.eSearchAccSel = AF_FACE_VALID(handle)
                                                           ? handle->UserSetting.strAdjustIII.eFDAccSel
                                                           : handle->UserSetting.strAdjustIII.eNoFDAccSel;

    if (DRV_CAM_AF_CheckFDScene(handle) == 1)
    {
        AF_DBG(0x40, 6240, "AF_CheckFDScene == 1 \n");
        AF_ForceSearch(handle);
        AF_LOG(0x1000, "Trigger5\n");
    }

    DRV_CAM_AF_CheckFDFaceNoFaceSwitch(handle);

    if (DRV_CAM_AF_CheckSceneWaitFDStable(handle) == 1)
    {
        AF_DBG(0x40, 6255, "AF_CheckScene_WaitFDStable == 1 \n");
        AF_ForceSearch(handle);
        AF_LOG(0x1000, "Trigger6\n");
    }

    if (AF_FACE_VALID(handle) && (handle->eFSMState != E_AF_FSM_STATE_SEARCH_START)
        && (handle->eFSMState != E_AF_FSM_STATE_SEARCH) && (handle->eFSMState != E_AF_FSM_STATE_FOCUSED))
        pStatus->u8StopUpDatePosition = 0;
    else
        pStatus->u8StopUpDatePosition = 1;

    DRV_CAM_AF_UpdateInputParameters(handle);
    DRV_CAM_AF_UpdateInfo(handle);
    MI_ISP_AE_QueryExposureInfo(handle->nDev, handle->nCh, &aeExpoInfor);

    if (handle->u8InitialSkipFrames != 0)
    {
        if (handle->UserSetting.strAttr.eType != E_SS_AF_OP_TYP_MANUAL)
        {
            AF_InitialSkip(handle);
            return 0;
        }
        handle->u8InitialSkipFrames = 0;
    }
    pStatus->u8UpdateFDCoor = 0;

    AF_ResumeAe(handle);
    if (handle->UserSetting.strAttr.eState == E_SS_AF_STATE_NORMAL)
    {
        if (handle->UserSetting.strAttr.eType == E_SS_AF_OP_TYP_AUTO)
        {
            if (handle->UserSetting.strAttr.eAlgo == E_SS_AF_ALGO_ONESHOT)
            {
                DRV_CAM_AF_AlgoOneShot(handle);
            }
            else if (handle->UserSetting.strAttr.eAlgo == E_SS_AF_ALGO_CONTINUOUS)
            {
                DRV_CAM_AF_AlgoContinuous(handle);
            }
        }
        else if (handle->UserSetting.strAttr.eType == E_SS_AF_OP_TYP_MANUAL)
        {
            handle->u16TarPos = handle->UserSetting.strAttr.u16ManualMotorPos;

            MI_ISP_AE_GetState(handle->nDev, handle->nCh, &aeStateInfor);
            if (aeStateInfor != E_SS_AE_STATE_NORMAL)
            {
                aeStateInfor = E_SS_AE_STATE_NORMAL;
                MI_ISP_AE_SetState(handle->nDev, handle->nCh, &aeStateInfor);
            }
        }
    }
    else if ((handle->UserSetting.strAttr.eState == E_SS_AF_STATE_PAUSE) && (handle->u8DetectDarkPreview == 1))
    {
        MI_ISP_AE_GetState(handle->nDev, handle->nCh, &aeStateInfor);
        aeStateInfor = E_SS_AE_STATE_NORMAL;
        MI_ISP_AE_SetState(handle->nDev, handle->nCh, &aeStateInfor);

        if ((aeExpoInfor.stHistWeightY.u32AvgY < 6) || (handle->UserSetting.strFDAEInfo.u8IsStable != 1)
            || (aeExpoInfor.stHistWeightY.u32LumY == 2520))
        {
            handle->u8DetectDarkToBrightCnt = 0;
        }
        else
        {
            handle->u8DetectDarkToBrightCnt++;
            if (handle->u8DetectDarkToBrightCnt > 9)
            {
                handle->u8DetectDarkPreview = 0;
                handle->UserSetting.strAttr.eState = E_SS_AF_STATE_NORMAL;
            }
        }
    }

    MI_ISP_AE_GetExpoMode(handle->nDev, handle->nCh, &aeModeInfor);
    if (aeModeInfor == E_SS_AE_MODE_M)
    {
        MI_ISP_AE_GetManualExpo(handle->nDev, handle->nCh, &aeExpo);
        if ((aeExpoInfor.stExpoValueLong.u32ISPGain != aeExpo.u32ISPGain)
            || (aeExpoInfor.stExpoValueLong.u32US != aeExpo.u32US))
            MI_ISP_AE_SetExpoMode(handle->nDev, handle->nCh, &aeModeInfor);
    }

    DRV_CAM_AF_UpdateOutputParameters(handle);

    return 0;
}

AfHandle AfInit(ISP_CFG_BUF_HANDLE CfgHandle, AfInitParam_t *init_param, AfInput_t *input_param, AfOutput_t *output_param)
{
    cam_af_handle_t *af_handle = (cam_af_handle_t *)CamOsMemCalloc(1, sizeof(cam_af_handle_t));

    if (af_handle == NULL)
    {
        CamOsPrintf("[%s] alloc buffer fail!! \n", __FUNCTION__);
        return NULL;
    }

    af_handle->AfInitParameter = init_param;
    af_handle->AfInputParameter = input_param;
    af_handle->AfOutputParameter = output_param;

    DRV_CAM_AF_InitFuncPtr(af_handle);
    DRV_CAM_AF_InitParameters(af_handle);

    return (AfHandle)af_handle;
}

MS_S32 AfRelease(AfHandle Handle)
{
    cam_af_handle_t *af_handle = (cam_af_handle_t *)Handle;

    if (af_handle)
    {
        CamOsMemRelease(af_handle);
    }

    return 0;
}
