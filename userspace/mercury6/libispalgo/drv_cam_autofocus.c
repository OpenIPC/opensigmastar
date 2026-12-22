#include "ispalgo_types.h"
#include "sigma_isp_general.h"
#include "mi_isp_3a_datatype.h"
#include "isp_3a_if.h"
#include "mi_isp_iq_datatype.h"
#include "mi_common_datatype.h"
#include "mi_isp_hw_dep_datatype.h"
#include "drv_cam_autofocus.h"
#include "cam_os_wrapper.h"
#include "hal_cam_autofocus.h"
#include "mi_isp_cus3a_api.h"
#define AF_ACC_DELAY 1
#define AF_HIST_NUM 4

#define AF_MIN(a, b) (((a) < (b)) ? (a) : (b))
#define AF_MAX(a, b) (((a) > (b)) ? (a) : (b))
#define AF_ABS(a) (((a) < 0) ? -(a) : (a))
#define AF_DIFF(a, b) (((a) > (b)) ? ((a) - (b)) : ((b) - (a)))
#define AF_CLIP(v, lo, hi) (((v) < (lo)) ? (lo) : (((v) > (hi)) ? (hi) : (v)))

#define AF_ERR(line, fmt, args...) CamOsPrintf("[%s-%04d] " fmt, __FUNCTION__, line, ##args)
#define AF_DBG(mask, line, fmt, args...)                                         \
    do                                                                           \
    {                                                                            \
        if (handle->u16DbgLevel & (mask))                                        \
            CamOsPrintf("[%s-%04d] " fmt, __FUNCTION__, line, ##args);          \
    } while (0)

inline MS_S32 pAF_ForceTrigger(cam_af_handle_t *handle, MS_CAM_BOOL *bEnable);
MS_S32 pAF_SetHWRoiMode(cam_af_handle_t *handle, MI_ISP_AF_HW_ROI_MODE_TYPE_t *strHWRoiMode);
MS_S32 pAF_GetHWRoiMode(cam_af_handle_t *handle, MI_ISP_AF_HW_ROI_MODE_TYPE_t *strHWRoiMode);
MS_S32 pAF_SetHWWin(cam_af_handle_t *handle, MI_ISP_AF_HW_WIN_TYPE_t *strHWWin);
MS_S32 pAF_GetHWWin(cam_af_handle_t *handle, MI_ISP_AF_HW_WIN_TYPE_t *strHWWin);
MS_S32 pAF_SetHWFilterAttr(cam_af_handle_t *handle, MI_ISP_AF_HW_FILTER_ATTR_TYPE_t *strHWFilterAttr);
MS_S32 pAF_GetHWFilterAttr(cam_af_handle_t *handle, MI_ISP_AF_HW_FILTER_ATTR_TYPE_t *strHWFilterAttr);
MS_S32 pAF_SetHWFilterSq(cam_af_handle_t *handle, MI_ISP_AF_HW_FILTERSQ_TYPE_t *strHWFilterSq);
MS_S32 pAF_GetHWFilterSq(cam_af_handle_t *handle, MI_ISP_AF_HW_FILTERSQ_TYPE_t *strHWFilterSq);
MS_S32 pAF_SetHWYParam(cam_af_handle_t *handle, MI_ISP_AF_HW_YPARAM_TYPE_t *strHWYParam);
MS_S32 pAF_GetHWYParam(cam_af_handle_t *handle, MI_ISP_AF_HW_YPARAM_TYPE_t *strHWYParam);
MS_S32 pAF_SetHWSource(cam_af_handle_t *handle, MI_ISP_AF_HW_SOURCE_TYPE_e *strHWSource);
MS_S32 pAF_GetHWSource(cam_af_handle_t *handle, MI_ISP_AF_HW_SOURCE_TYPE_e *strHWSource);
MS_S32 pAF_SetHWPreFilter(cam_af_handle_t *handle, MI_ISP_AF_HW_PREFILTER_TYPE_t *strHWPreFilter);
MS_S32 pAF_GetHWPreFilter(cam_af_handle_t *handle, MI_ISP_AF_HW_PREFILTER_TYPE_t *strHWPreFilter);
MS_S32 pAF_SetHWYMap(cam_af_handle_t *handle, MI_ISP_AF_HW_YMAP_TYPE_t *strHWYMap);
MS_S32 pAF_GetHWYMap(cam_af_handle_t *handle, MI_ISP_AF_HW_YMAP_TYPE_t *strHWYMap);
MS_S32 pAF_SetHWLdg(cam_af_handle_t *handle, MI_ISP_AF_HW_LDG_TYPE_t *strHWLdg);
MS_S32 pAF_GetHWLdg(cam_af_handle_t *handle, MI_ISP_AF_HW_LDG_TYPE_t *strHWLdg);
MS_S32 pAF_SetAttr(cam_af_handle_t *handle, MI_ISP_AF_ATTR_TYPE_t *strAttr);
MS_S32 pAF_GetAttr(cam_af_handle_t *handle, MI_ISP_AF_ATTR_TYPE_t *strAttr);
MS_S32 pAF_SetMotor(cam_af_handle_t *handle, MI_ISP_AF_MOTOR_TYPE_t *strMotor);
MS_S32 pAF_GetMotor(cam_af_handle_t *handle, MI_ISP_AF_MOTOR_TYPE_t *strMotor);
MS_S32 pAF_SetAccWeight(cam_af_handle_t *handle, MI_ISP_AF_ACC_WEIGHT_TYPE_t *strAccWeight);
MS_S32 pAF_GetAccWeight(cam_af_handle_t *handle, MI_ISP_AF_ACC_WEIGHT_TYPE_t *strAccWeight);
inline MS_S32 pAF_SetOneShot(cam_af_handle_t *handle, MI_ISP_AF_ONESHOT_TYPE_t *strOneShot);
MS_S32 pAF_GetOneShot(cam_af_handle_t *handle, MI_ISP_AF_ONESHOT_TYPE_t *strOneShot);
inline MS_S32 pAF_SetSceneChange(cam_af_handle_t *handle, MI_ISP_AF_SCENE_CHANGE_TYPE_t *strSceneChange);
MS_S32 pAF_GetSceneChange(cam_af_handle_t *handle, MI_ISP_AF_SCENE_CHANGE_TYPE_t *strSceneChange);
MS_S32 pAF_SetSearchStart(cam_af_handle_t *handle, MI_ISP_AF_SEARCH_START_TYPE_t *strSearchStart);
MS_S32 pAF_GetSearchStart(cam_af_handle_t *handle, MI_ISP_AF_SEARCH_START_TYPE_t *strSearchStart);
inline MS_S32 pAF_SetSearch(cam_af_handle_t *handle, MI_ISP_AF_SEARCH_TYPE_t *strSearch);
MS_S32 pAF_GetSearch(cam_af_handle_t *handle, MI_ISP_AF_SEARCH_TYPE_t *strSearch);
void AF_Motor_MoveByDirAndStep(cam_af_handle_t *handle);
void AF_Motor_MoveToTargetPos(cam_af_handle_t *handle, MS_U16 TargetPos, MS_U16 MaxMotorStep);
void AF_Motor_UpdateStatus(cam_af_handle_t *handle);
void AF_Motor_UpdateHistPos(cam_af_handle_t *handle);
void AF_Motor_UpdateEverPos(cam_af_handle_t *handle);
inline void AF_Motor_ResetEverPos(cam_af_handle_t *handle);
void AF_Acc_UpdateAllValue(cam_af_handle_t *handle);
void AF_Acc_UpdateOneValue(cam_af_handle_t *handle);
inline void *AF_Acc_GetAccPtr(cam_af_handle_t *handle, MS_U8 AccFormat, MI_ISP_AF_ACC_SEL_TYPE_e AccSel);
void AF_Acc_UpdatePreAllValue(cam_af_handle_t *handle, MI_ISP_AF_ACC_SEL_TYPE_e AccSel);
void AF_Acc_ResetPreAllValue(cam_af_handle_t *handle);
void AF_Acc_UpdateFocusAllValue(cam_af_handle_t *handle, MI_ISP_AF_ACC_SEL_TYPE_e AccSel);
void AF_Acc_ResetFocusAllValue(cam_af_handle_t *handle);
void AF_Acc_UpdateHistOneValue(cam_af_handle_t *handle);
void AF_Acc_ResetHistOneValue(cam_af_handle_t *handle);
void AF_Acc_UpdateLocalOneValue(cam_af_handle_t *handle, MI_ISP_AF_ACC_SEL_TYPE_e AccSel);
void AF_Acc_ResetLocalOneValue(cam_af_handle_t *handle);
MS_U8 AF_Acc_CheckUnstable(cam_af_handle_t *handle, MS_U32 *ACC, MS_U32 *PreAcc, MS_U32 DiffTh, MS_U32 CntTh);
MS_U8 AF_CheckScene(cam_af_handle_t *handle);
void AF_FSM_SearchStart(cam_af_handle_t *handle);
void AF_CalcAccRatio(cam_af_handle_t *handle);
inline void AF_UpdateUpDownStatus(cam_af_handle_t *handle);
MS_U8 AF_CheckPeakCandidate(cam_af_handle_t *handle);
inline MS_U8 AF_CheckSearchAllPos(cam_af_handle_t *handle);
MS_U8 AF_CheckWrongDir(cam_af_handle_t *handle);
void AF_FSM_Search(cam_af_handle_t *handle);
inline void AF_FSM_Focused(cam_af_handle_t *handle);
MS_U32 AF_LIB_BigRatio(MS_U32 x, MS_U32 n, MS_U32 m);
void AF_Calc4ptSlope(cam_af_handle_t *handle);
inline void AF_SlowDownStepBy1(cam_af_handle_t *handle, MS_U32 LsSlopeH);
void AF_Step1Check(cam_af_handle_t *handle);
void AF_StepSpeedCtrl(cam_af_handle_t *handle);
void AF_FSM_Wobbling(cam_af_handle_t *handle);
void AF_WobbingReturnPeak(cam_af_handle_t *handle);
void AF_WobbingMoveBySlope(cam_af_handle_t *handle);
void AF_WobbingMoveByMaxAcc(cam_af_handle_t *handle);
void AF_FSM_Check_AFaccState(cam_af_handle_t *handle);
inline void AF_ALGO_Continuous(cam_af_handle_t *handle);
inline void AF_ALGO_OneShot(cam_af_handle_t *handle);
MS_S32 pAF_Trigger(cam_af_handle_t *handle);
void AF_InitParameters(cam_af_handle_t *handle);
void AF_InitFuncPtr(cam_af_handle_t *handle);
void AF_UpdateInputParameters(cam_af_handle_t *handle);
inline void AF_UpdateOutputParameters(cam_af_handle_t *handle);
void AF_UpdateInfo(cam_af_handle_t *handle)
{
    handle->Info.strQueryInfo.u16CurMotorPos = handle->u16CurPos;
}

MS_S32 DoAf(AfHandle Handle, AfInput_t *input_param, AfOutput_t *output_param);
AfHandle AfInit(ISP_DBGBUF_HANDLE CfgHandle, AfInitParam_t *init_param, AfInput_t *input_param, AfOutput_t *output_param);
MS_S32 AfRelease(AfHandle Handle);

inline MS_S32 pAF_ForceTrigger(cam_af_handle_t *handle, MS_CAM_BOOL *bEnable)
{
    if (*bEnable)
    {
        handle->pAF_Trigger(handle);
        *bEnable = MS_FALSE;
    }

    return 0;
}

MS_S32 pAF_SetHWRoiMode(cam_af_handle_t *handle, MI_ISP_AF_HW_ROI_MODE_TYPE_t *strHWRoiMode)
{
    handle->UserSetting.strHWRoiMode = *strHWRoiMode;

    return MI_ISP_CUS3A_SetAFRoiMode(handle->nDev, handle->nCh, (CusAFRoiMode_t *)strHWRoiMode);
}

MS_S32 pAF_GetHWRoiMode(cam_af_handle_t *handle, MI_ISP_AF_HW_ROI_MODE_TYPE_t *strHWRoiMode)
{
    *strHWRoiMode = handle->UserSetting.strHWRoiMode;
    return 0;
}

MS_S32 pAF_SetHWWin(cam_af_handle_t *handle, MI_ISP_AF_HW_WIN_TYPE_t *strHWWin)
{
    MS_U8 i;
    CusAFWin_t af_win;

    handle->UserSetting.strHWWin = *strHWWin;

    for (i = 0; i < 16; i++)
    {
        af_win.u8WindowIndex = i;
        af_win.stParaAPI.u32StartX = strHWWin->stParaAPI[i].u16StartX;
        af_win.stParaAPI.u32StartY = strHWWin->stParaAPI[i].u16StartY;
        af_win.stParaAPI.u32EndX = strHWWin->stParaAPI[i].u16EndX;
        af_win.stParaAPI.u32EndY = strHWWin->stParaAPI[i].u16EndY;
        if (MI_ISP_CUS3A_SetAFWindow(handle->nDev, handle->nCh, &af_win) != 0)
        {
            return -1;
        }
    }

    return 0;
}

MS_S32 pAF_GetHWWin(cam_af_handle_t *handle, MI_ISP_AF_HW_WIN_TYPE_t *strHWWin)
{
    *strHWWin = handle->UserSetting.strHWWin;
    return 0;
}

MS_S32 pAF_SetHWFilterAttr(cam_af_handle_t *handle, MI_ISP_AF_HW_FILTER_ATTR_TYPE_t *strHWFilterAttr)
{
    handle->UserSetting.strHWFilterAttr = *strHWFilterAttr;

    return MI_ISP_CUS3A_SetAFFilter(handle->nDev, handle->nCh, (CusAFFilter_t *)strHWFilterAttr);
}

MS_S32 pAF_GetHWFilterAttr(cam_af_handle_t *handle, MI_ISP_AF_HW_FILTER_ATTR_TYPE_t *strHWFilterAttr)
{
    *strHWFilterAttr = handle->UserSetting.strHWFilterAttr;
    return 0;
}

MS_S32 pAF_SetHWFilterSq(cam_af_handle_t *handle, MI_ISP_AF_HW_FILTERSQ_TYPE_t *strHWFilterSq)
{
    handle->UserSetting.strHWFilterSq = *strHWFilterSq;

    return MI_ISP_CUS3A_SetAFFilterSq(handle->nDev, handle->nCh, (CusAFFilterSq_t *)strHWFilterSq);
}

MS_S32 pAF_GetHWFilterSq(cam_af_handle_t *handle, MI_ISP_AF_HW_FILTERSQ_TYPE_t *strHWFilterSq)
{
    *strHWFilterSq = handle->UserSetting.strHWFilterSq;
    return 0;
}

MS_S32 pAF_SetHWYParam(cam_af_handle_t *handle, MI_ISP_AF_HW_YPARAM_TYPE_t *strHWYParam)
{
    handle->UserSetting.strHWYParam = *strHWYParam;

    return MI_ISP_CUS3A_SetAFYParam(handle->nDev, handle->nCh, (CusAFYParam_t *)strHWYParam);
}

MS_S32 pAF_GetHWYParam(cam_af_handle_t *handle, MI_ISP_AF_HW_YPARAM_TYPE_t *strHWYParam)
{
    *strHWYParam = handle->UserSetting.strHWYParam;
    return 0;
}

MS_S32 pAF_SetHWSource(cam_af_handle_t *handle, MI_ISP_AF_HW_SOURCE_TYPE_e *strHWSource)
{
    handle->UserSetting.strHWSource = *strHWSource;

    return MI_ISP_CUS3A_SetAFSource(handle->nDev, handle->nCh, (CusAFSource_e *)strHWSource);
}

MS_S32 pAF_GetHWSource(cam_af_handle_t *handle, MI_ISP_AF_HW_SOURCE_TYPE_e *strHWSource)
{
    *strHWSource = handle->UserSetting.strHWSource;
    return 0;
}

MS_S32 pAF_SetHWPreFilter(cam_af_handle_t *handle, MI_ISP_AF_HW_PREFILTER_TYPE_t *strHWPreFilter)
{
    handle->UserSetting.strHWPreFilter = *strHWPreFilter;

    return MI_ISP_CUS3A_SetAFPreFilter(handle->nDev, handle->nCh, (CusAFPreFilter_t *)strHWPreFilter);
}

MS_S32 pAF_GetHWPreFilter(cam_af_handle_t *handle, MI_ISP_AF_HW_PREFILTER_TYPE_t *strHWPreFilter)
{
    *strHWPreFilter = handle->UserSetting.strHWPreFilter;
    return 0;
}

MS_S32 pAF_SetHWYMap(cam_af_handle_t *handle, MI_ISP_AF_HW_YMAP_TYPE_t *strHWYMap)
{
    handle->UserSetting.strHWYMap = *strHWYMap;

    return MI_ISP_CUS3A_SetAFYMap(handle->nDev, handle->nCh, (CusAFYMap_t *)strHWYMap);
}

MS_S32 pAF_GetHWYMap(cam_af_handle_t *handle, MI_ISP_AF_HW_YMAP_TYPE_t *strHWYMap)
{
    *strHWYMap = handle->UserSetting.strHWYMap;
    return 0;
}

MS_S32 pAF_SetHWLdg(cam_af_handle_t *handle, MI_ISP_AF_HW_LDG_TYPE_t *strHWLdg)
{
    handle->UserSetting.strHWLdg = *strHWLdg;

    return MI_ISP_CUS3A_SetAFLdg(handle->nDev, handle->nCh, (CusAFLdg_t *)strHWLdg);
}

MS_S32 pAF_GetHWLdg(cam_af_handle_t *handle, MI_ISP_AF_HW_LDG_TYPE_t *strHWLdg)
{
    *strHWLdg = handle->UserSetting.strHWLdg;
    return 0;
}

MS_S32 pAF_SetAttr(cam_af_handle_t *handle, MI_ISP_AF_ATTR_TYPE_t *strAttr)
{
    if ((strAttr->eType == SS_OP_TYP_MANUAL)
        && ((strAttr->u16ManualMotorPos < handle->UserSetting.strMotor.u16MinMotorPos)
            || (strAttr->u16ManualMotorPos > handle->UserSetting.strMotor.u16MaxMotorPos)))
    {
        AF_ERR(199, "Error paramters!! u16ManualMotorPos = %d, u16MinMotorPos = %d, u16MaxMotorPos = %d \n",
               strAttr->u16ManualMotorPos, handle->UserSetting.strMotor.u16MinMotorPos,
               handle->UserSetting.strMotor.u16MaxMotorPos);
        return -1;
    }

    handle->UserSetting.strAttr = *strAttr;
    handle->pAF_Trigger(handle);
    return 0;
}

MS_S32 pAF_GetAttr(cam_af_handle_t *handle, MI_ISP_AF_ATTR_TYPE_t *strAttr)
{
    *strAttr = handle->UserSetting.strAttr;
    return 0;
}

MS_S32 pAF_SetMotor(cam_af_handle_t *handle, MI_ISP_AF_MOTOR_TYPE_t *strMotor)
{
    if ((strMotor->u16MinMotorPos < handle->strMotorHWLimit.u16MinMotorPos)
        || (strMotor->u16MinMotorPos > handle->strMotorHWLimit.u16MaxMotorPos)
        || (strMotor->u16MaxMotorPos < handle->strMotorHWLimit.u16MinMotorPos)
        || (strMotor->u16MaxMotorPos > handle->strMotorHWLimit.u16MaxMotorPos)
        || (strMotor->u16MinMotorPos > strMotor->u16MaxMotorPos))
    {
        AF_ERR(223,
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
        AF_ERR(234,
               "Error paramters!! u16MinMotorStep = %d, u16MaxMotorStep = %d, u16HWMinMotorStep = %d, u16HWMaxMotorStep = %d \n",
               strMotor->u16MinMotorStep, strMotor->u16MaxMotorStep, handle->strMotorHWLimit.u16MinMotorStep,
               handle->strMotorHWLimit.u16MaxMotorStep);
        return -1;
    }

    handle->UserSetting.strMotor = *strMotor;
    handle->pAF_Trigger(handle);
    return 0;
}

MS_S32 pAF_GetMotor(cam_af_handle_t *handle, MI_ISP_AF_MOTOR_TYPE_t *strMotor)
{
    *strMotor = handle->UserSetting.strMotor;
    return 0;
}

MS_S32 pAF_SetAccWeight(cam_af_handle_t *handle, MI_ISP_AF_ACC_WEIGHT_TYPE_t *strAccWeight)
{
    if (strAccWeight->u8WinNumX > 16 || strAccWeight->u8WinNumY > 16)
        return -1;
    if (strAccWeight->u8WinNumY > 1)
    {
        if ((handle->UserSetting.strHWRoiMode.eMode == IQ_AF_ROI_MODE_NORMAL)
            || (strAccWeight->u8WinNumY > handle->UserSetting.strHWRoiMode.u32VerticalBlockNumber))
        {
            AF_ERR(257, "Error paramters!! u8WinNumY = %d, eMode = %d, u32VerticalBlockNumber = %d \n",
                   strAccWeight->u8WinNumY, handle->UserSetting.strHWRoiMode.eMode,
                   handle->UserSetting.strHWRoiMode.u32VerticalBlockNumber);
            return -1;
        }
    }

    handle->UserSetting.strAccWeight = *strAccWeight;
    handle->pAF_Trigger(handle);
    return 0;
}

MS_S32 pAF_GetAccWeight(cam_af_handle_t *handle, MI_ISP_AF_ACC_WEIGHT_TYPE_t *strAccWeight)
{
    *strAccWeight = handle->UserSetting.strAccWeight;
    return 0;
}

inline MS_S32 pAF_SetOneShot(cam_af_handle_t *handle, MI_ISP_AF_ONESHOT_TYPE_t *strOneShot)
{
    if ((strOneShot->u16MotorStep < handle->UserSetting.strMotor.u16MinMotorStep)
        || (strOneShot->u16MotorStep > handle->UserSetting.strMotor.u16MaxMotorStep))
    {
        AF_ERR(279, "Error paramters!! u16MotorStep = %d, u16MinMotorStep = %d, u16MaxMotorStep = %d \n",
               strOneShot->u16MotorStep, handle->UserSetting.strMotor.u16MinMotorStep,
               handle->UserSetting.strMotor.u16MaxMotorStep);
        return -1;
    }

    handle->UserSetting.strOneShot = *strOneShot;
    if (handle->UserSetting.strAttr.eAlgo == SS_AF_ALGO_ONESHOT)
        handle->pAF_Trigger(handle);
    return 0;
}

MS_S32 pAF_GetOneShot(cam_af_handle_t *handle, MI_ISP_AF_ONESHOT_TYPE_t *strOneShot)
{
    *strOneShot = handle->UserSetting.strOneShot;
    return 0;
}

inline MS_S32 pAF_SetSceneChange(cam_af_handle_t *handle, MI_ISP_AF_SCENE_CHANGE_TYPE_t *strSceneChange)
{
    handle->UserSetting.strSceneChange = *strSceneChange;
    if (handle->UserSetting.strAttr.eAlgo == SS_AF_ALGO_CONTINUOUS)
        handle->pAF_Trigger(handle);

    return 0;
}

MS_S32 pAF_GetSceneChange(cam_af_handle_t *handle, MI_ISP_AF_SCENE_CHANGE_TYPE_t *strSceneChange)
{
    *strSceneChange = handle->UserSetting.strSceneChange;
    return 0;
}

MS_S32 pAF_SetSearchStart(cam_af_handle_t *handle, MI_ISP_AF_SEARCH_START_TYPE_t *strSearchStart)
{
    if ((strSearchStart->u16SearchMotorStep < handle->UserSetting.strMotor.u16MinMotorStep)
        || (strSearchStart->u16SearchMotorStep > handle->UserSetting.strMotor.u16MaxMotorStep))
    {
        AF_ERR(315, "Error paramters!! u16SearchMotorStep = %d, u16MinMotorStep = %d, u16MaxMotorStep = %d \n",
               strSearchStart->u16SearchMotorStep, handle->UserSetting.strMotor.u16MinMotorStep,
               handle->UserSetting.strMotor.u16MaxMotorStep);
        return -1;
    }

    if ((strSearchStart->u16SearchMotorDirByPosTh < handle->UserSetting.strMotor.u16MinMotorPos)
        || (strSearchStart->u16SearchMotorDirByPosTh > handle->UserSetting.strMotor.u16MaxMotorPos))
    {
        AF_ERR(322, "Error paramters!! u16SearchMotorDirByPosTh = %d, u16MinMotorPos = %d, u16MaxMotorPos = %d \n",
               strSearchStart->u16SearchMotorDirByPosTh, handle->UserSetting.strMotor.u16MinMotorPos,
               handle->UserSetting.strMotor.u16MaxMotorPos);
        return -1;
    }

    handle->UserSetting.strSearchStart = *strSearchStart;
    if (handle->UserSetting.strAttr.eAlgo == SS_AF_ALGO_CONTINUOUS)
        handle->pAF_Trigger(handle);
    return 0;
}

MS_S32 pAF_GetSearchStart(cam_af_handle_t *handle, MI_ISP_AF_SEARCH_START_TYPE_t *strSearchStart)
{
    *strSearchStart = handle->UserSetting.strSearchStart;
    return 0;
}

inline MS_S32 pAF_SetSearch(cam_af_handle_t *handle, MI_ISP_AF_SEARCH_TYPE_t *strSearch)
{
    handle->UserSetting.strSearch = *strSearch;
    if (handle->UserSetting.strAttr.eAlgo == SS_AF_ALGO_CONTINUOUS)
        handle->pAF_Trigger(handle);

    return 0;
}

MS_S32 pAF_GetSearch(cam_af_handle_t *handle, MI_ISP_AF_SEARCH_TYPE_t *strSearch)
{
    *strSearch = handle->UserSetting.strSearch;
    return 0;
}

void AF_Motor_MoveByDirAndStep(cam_af_handle_t *handle)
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

void AF_Motor_MoveToTargetPos(cam_af_handle_t *handle, MS_U16 TargetPos, MS_U16 MaxMotorStep)
{
    MS_U16 CurPos = handle->u16CurPos;
    MS_U16 Step = AF_ABS(TargetPos - CurPos);
    MS_S8 Dir = (TargetPos > CurPos) ? 1 : -1;
    MS_U16 MaxMotorPos = handle->UserSetting.strMotor.u16MaxMotorPos;
    MS_U16 MinMotorPos = handle->UserSetting.strMotor.u16MinMotorPos;

    handle->u16TarPos = AF_CLIP(CurPos + Dir * AF_MIN(Step, MaxMotorStep), MinMotorPos, MaxMotorPos);
}

void AF_Motor_UpdateStatus(cam_af_handle_t *handle)
{
    if ((handle->u16CurPos >= handle->UserSetting.strMotor.u16MinMotorPos)
        && (handle->u16CurPos <= handle->UserSetting.strMotor.u16MaxMotorPos))
    {
        handle->bCurPosInRange = MS_TRUE;
    }
    else
    {
        handle->bCurPosInRange = MS_FALSE;
    }

    if ((handle->u16CurPos == handle->UserSetting.strMotor.u16MinMotorPos)
        || (handle->u16CurPos == handle->UserSetting.strMotor.u16MaxMotorPos))
    {
        handle->bCurPosIsBoundary = MS_TRUE;
    }
    else
    {
        handle->bCurPosIsBoundary = MS_FALSE;
    }
}

void AF_Motor_UpdateHistPos(cam_af_handle_t *handle)
{
    MS_U8 i;

    for (i = AF_HIST_NUM - 1; i > 0; i--)
        handle->u16HistPos[i] = handle->u16HistPos[i - 1];

    handle->u16HistPos[0] = handle->u16CurPos;
}

void AF_Motor_UpdateEverPos(cam_af_handle_t *handle)
{
    if (handle->u16CurPos < handle->u16EverMinPos)
        handle->u16EverMinPos = handle->u16CurPos;
    if (handle->u16CurPos > handle->u16EverMaxPos)
        handle->u16EverMaxPos = handle->u16CurPos;
}

inline void AF_Motor_ResetEverPos(cam_af_handle_t *handle)
{
    handle->u16EverMinPos = handle->UserSetting.strMotor.u16MaxMotorPos;
    handle->u16EverMaxPos = handle->UserSetting.strMotor.u16MinMotorPos;
}

void AF_Acc_UpdateAllValue(cam_af_handle_t *handle)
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

            AF_DBG(0x4, 494,
                   "u16HistPos[AF_ACC_DELAY] = %d, index = %d, u32IIRH_All = %04d, u32IIRL_All = %04d, u32SBLV_All = %0d, u32SBLH_All = %04d, u32Luma_All = %04d \n",
                   handle->u16HistPos[AF_ACC_DELAY], index, handle->u32IIRH_All[index], handle->u32IIRL_All[index],
                   handle->u32SBLV_All[index], handle->u32SBLH_All[index], handle->u32Luma_All[index]);
        }
    }
}

void AF_Acc_UpdateOneValue(cam_af_handle_t *handle)
{
    MS_U8 i, j;
    MS_U8 WinWgt;
    MS_U16 SumWinWgt = 0;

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

            if (handle->UserSetting.strAccWeight.bEqualWinWgt == SS_TRUE)
                WinWgt = 1;
            else
                WinWgt = handle->UserSetting.strAccWeight.u8WinWgt[i * 16 + j];

            handle->u64IIRH += handle->u32IIRH_All[index] * WinWgt;
            handle->u64IIRL += handle->u32IIRL_All[index] * WinWgt;
            handle->u64SBLV += handle->u32SBLV_All[index] * WinWgt;
            handle->u64SBLH += handle->u32SBLH_All[index] * WinWgt;
            handle->u64Luma += handle->u32Luma_All[index] * WinWgt;

            SumWinWgt += WinWgt;
        }
    }

    if (SumWinWgt == 0)
        SumWinWgt = 1;
    handle->u64IIRH = handle->u64IIRH / SumWinWgt;
    handle->u64IIRL = handle->u64IIRL / SumWinWgt;
    handle->u64SBLV = handle->u64SBLV / SumWinWgt;
    handle->u64SBLH = handle->u64SBLH / SumWinWgt;
    handle->u64Luma = handle->u64Luma / SumWinWgt;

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

    AF_DBG(0x8, 553,
           "u16HistPos[AF_ACC_DELAY] = %d, u64IIRH = %04llu, u64IIRL = %04llu, u64SBLV = %04llu, u64SBLH = %04llu, u64Luma = %04llu \n",
           handle->u16HistPos[AF_ACC_DELAY], handle->u64IIRH, handle->u64IIRL, handle->u64SBLV, handle->u64SBLH,
           handle->u64Luma);
}

inline void *AF_Acc_GetAccPtr(cam_af_handle_t *handle, MS_U8 AccFormat, MI_ISP_AF_ACC_SEL_TYPE_e AccSel)
{
    void *AccPtr = handle->u32IIRH_All;

    if (AccFormat == 0)
    {
        switch (AccSel)
        {
            case SS_AF_ACC_IIRH:
                AccPtr = handle->u32IIRH_All;
                break;
            case SS_AF_ACC_IIRL:
                AccPtr = handle->u32IIRL_All;
                break;
            case SS_AF_ACC_SBLV:
                AccPtr = handle->u32SBLV_All;
                break;
            case SS_AF_ACC_SBLH:
                AccPtr = handle->u32SBLH_All;
                break;
            case SS_AF_ACC_LUMA:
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
            case SS_AF_ACC_IIRH:
                AccPtr = handle->u32HistIIRH;
                break;
            case SS_AF_ACC_IIRL:
                AccPtr = handle->u32HistIIRL;
                break;
            case SS_AF_ACC_SBLV:
                AccPtr = handle->u32HistSBLV;
                break;
            case SS_AF_ACC_SBLH:
                AccPtr = handle->u32HistSBLH;
                break;
            default:
                AccPtr = handle->u32HistIIRH;
                break;
        }
    }

    return AccPtr;
}

void AF_Acc_UpdatePreAllValue(cam_af_handle_t *handle, MI_ISP_AF_ACC_SEL_TYPE_e AccSel)
{
    MS_U32 *PreAeAcc = handle->u32Luma_All;
    MS_U32 *PreAfAcc = AF_Acc_GetAccPtr(handle, 0, AccSel);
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

void AF_Acc_ResetPreAllValue(cam_af_handle_t *handle)
{
    MS_U8 i, j;

    handle->ePreAfAccSel = SS_AF_ACC_MAX;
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

void AF_Acc_UpdateFocusAllValue(cam_af_handle_t *handle, MI_ISP_AF_ACC_SEL_TYPE_e AccSel)
{
    MS_U32 *FocusAeAcc = handle->u32Luma_All;
    MS_U32 *FocusAfAcc = AF_Acc_GetAccPtr(handle, 0, AccSel);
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

void AF_Acc_ResetFocusAllValue(cam_af_handle_t *handle)
{
    MS_U8 i, j;

    handle->eFocusAfAccSel = SS_AF_ACC_MAX;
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

void AF_Acc_UpdateHistOneValue(cam_af_handle_t *handle)
{
    MS_U8 i;

    for (i = AF_HIST_NUM - 1; i > 0; i--)
    {
        handle->u32HistIIRH[i] = handle->u32HistIIRH[i - 1];
        handle->u32HistIIRL[i] = handle->u32HistIIRL[i - 1];
        handle->u32HistSBLV[i] = handle->u32HistSBLV[i - 1];
        handle->u32HistSBLH[i] = handle->u32HistSBLH[i - 1];
    }

    handle->u32HistIIRH[0] = handle->u64IIRH;
    handle->u32HistIIRL[0] = handle->u64IIRL;
    handle->u32HistSBLV[0] = handle->u64SBLV;
    handle->u32HistSBLH[0] = handle->u64SBLH;
}

void AF_Acc_ResetHistOneValue(cam_af_handle_t *handle)
{
    MS_U8 i;

    for (i = 0; i < AF_HIST_NUM; i++)
    {
        handle->u32HistIIRH[i] = 0;
        handle->u32HistIIRL[i] = 0;
        handle->u32HistSBLV[i] = 0;
        handle->u32HistSBLH[i] = 0;
    }
}

void AF_Acc_UpdateLocalOneValue(cam_af_handle_t *handle, MI_ISP_AF_ACC_SEL_TYPE_e AccSel)
{
    MS_U32 *AccPtr = AF_Acc_GetAccPtr(handle, 1, AccSel);
    MS_U32 NowAcc = AccPtr[0];
    MS_U32 PreAcc = AccPtr[1];
    MS_U16 NowPos = handle->u16HistPos[AF_ACC_DELAY];
    MS_U16 PrePos = handle->u16HistPos[AF_ACC_DELAY + 1];

    if (handle->bUpdateMaxPostValue == MS_TRUE)
    {
        handle->u32MaxPostAcc = NowAcc;
        handle->u16MaxPostAccPos = NowPos;
        handle->bUpdateMaxPostValue = MS_FALSE;
    }

    if (NowAcc > handle->u32MaxAcc)
    {
        handle->u32MaxAcc = NowAcc;
        handle->u16MaxAccPos = NowPos;
        handle->u32MaxPreAcc = PreAcc;
        handle->u16MaxPreAccPos = PrePos;

        handle->bUpdateMaxPostValue = MS_TRUE;
    }

    if (NowAcc < handle->u32MinAcc)
    {
        handle->u32MinAcc = NowAcc;
    }

    if (NowAcc > handle->u32FakeMaxAcc)
    {
        handle->u32FakeMaxAcc = NowAcc;
    }
}

void AF_Acc_ResetLocalOneValue(cam_af_handle_t *handle)
{
    handle->eLocalAfAccSel = SS_AF_ACC_MAX;
    handle->u32MaxAcc = 0;
    handle->u16MaxAccPos = handle->UserSetting.strMotor.u16MinMotorPos;
    handle->u32MaxPreAcc = 0;
    handle->u16MaxPreAccPos = handle->UserSetting.strMotor.u16MinMotorPos;
    handle->u32MaxPostAcc = 0;
    handle->u16MaxPostAccPos = handle->UserSetting.strMotor.u16MinMotorPos;
    handle->bUpdateMaxPostValue = MS_FALSE;
    handle->u32MinAcc = 0xFFFFFFFF;
    handle->u32FakeMaxAcc = 0;
    handle->bEverAccDecrease = MS_FALSE;
}

MS_U8 AF_Acc_CheckUnstable(cam_af_handle_t *handle, MS_U32 *ACC, MS_U32 *PreAcc, MS_U32 DiffTh, MS_U32 CntTh)
{
    MS_U8 ret;
    MS_U8 i, j;
    MS_U32 DiffCnt = 0;

    for (i = 0; i < handle->UserSetting.strAccWeight.u8WinNumY; i++)
    {
        for (j = 0; j < handle->UserSetting.strAccWeight.u8WinNumX; j++)
        {
            MS_U8 index = i * 16 + j;

            if (AF_DIFF(ACC[index], PreAcc[index]) > (MS_U64)AF_MAX(ACC[index], PreAcc[index]) * DiffTh / 100)
                DiffCnt++;
        }
    }

    ret = (DiffCnt > CntTh * handle->UserSetting.strAccWeight.u8WinNumX * handle->UserSetting.strAccWeight.u8WinNumY / 100)
              ? 1
              : 0;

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

        AF_DBG(0x10, 844,
               "u16CurPos = %03d, [Diff(%%): Cnt(%%)] 0~9: %02d,%02d; 10~19: %02d,%02d; 20~29: %02d,%02d; 30~39: %02d,%02d; 40~49: %02d,%02d; >50: %02d \n",
               handle->u16CurPos, DiffRatioNum[0], DiffRatioNum[1], DiffRatioNum[2], DiffRatioNum[3], DiffRatioNum[4],
               DiffRatioNum[5], DiffRatioNum[6], DiffRatioNum[7], DiffRatioNum[8], DiffRatioNum[9], DiffRatioNum[10]);
    }

    return ret;
}

MS_U8 AF_CheckScene(cam_af_handle_t *handle)
{
    MS_U8 ret = 0;
    MS_U8 bPreAeAccUnstable = 0, bPreAfAccUnstable = 0;
    MS_U8 bFocusAeAccUnstable = 0, bFocusAfAccUnstable = 0;
    MS_U8 u8PreAeAccDiffTh;
    MS_U8 u8PreAeAccCntTh;
    MS_U8 u8PreAfAccDiffTh;
    MS_U8 u8PreAfAccCntTh;
    MS_U8 u8FocusAeAccDiffTh;
    MS_U8 u8FocusAeAccCntTh;
    MS_U8 u8FocusAfAccDiffTh;
    MS_U8 u8FocusAfAccCntTh;
    MS_U32 *PreAfAccPtr = AF_Acc_GetAccPtr(handle, 0, handle->UserSetting.strSceneChange.ePreAfAccSel);
    MS_U32 *FocusAfAccPtr = AF_Acc_GetAccPtr(handle, 0, handle->UserSetting.strSceneChange.eFocusAfAccSel);
    MS_U16 DiffPos = AF_DIFF(handle->u16HistPos[AF_ACC_DELAY], handle->u16HistPos[AF_ACC_DELAY + 1]);

    if (handle->UserSetting.strSceneChange.eFocusAfAccSel == handle->eFocusAfAccSel)
    {
        u8FocusAeAccDiffTh = AF_MIN(handle->UserSetting.strSceneChange.u8FocusAeAccDiffTh, 99);
        u8FocusAeAccCntTh = AF_MIN(handle->UserSetting.strSceneChange.u8FocusAeAccCntTh, 99);
        u8FocusAfAccDiffTh = AF_MIN(handle->UserSetting.strSceneChange.u8FocusAfAccDiffTh, 99);
        u8FocusAfAccCntTh = AF_MIN(handle->UserSetting.strSceneChange.u8FocusAfAccCntTh, 99);

        bFocusAeAccUnstable = AF_Acc_CheckUnstable(handle, handle->u32Luma_All, handle->u32FocusAeAcc_All,
                                                   u8FocusAeAccDiffTh, u8FocusAeAccCntTh);
        bFocusAfAccUnstable = AF_Acc_CheckUnstable(handle, FocusAfAccPtr, handle->u32FocusAfAcc_All,
                                                   u8FocusAfAccDiffTh, u8FocusAfAccCntTh);
    }
    else
    {
        u8PreAeAccDiffTh = AF_MIN(DiffPos * handle->UserSetting.strSceneChange.u8PreAeAccDiffThSlp
                                      + handle->UserSetting.strSceneChange.u8PreAeAccDiffThOft,
                                  99);
        u8PreAeAccCntTh = AF_MIN(DiffPos * handle->UserSetting.strSceneChange.u8PreAeAccCntThSlp
                                     + handle->UserSetting.strSceneChange.u8PreAeAccCntThOft,
                                 99);
        u8PreAfAccDiffTh = AF_MIN(DiffPos * handle->UserSetting.strSceneChange.u8PreAfAccDiffThSlp
                                      + handle->UserSetting.strSceneChange.u8PreAfAccDiffThOft,
                                  99);
        u8PreAfAccCntTh = AF_MIN(DiffPos * handle->UserSetting.strSceneChange.u8PreAfAccCntThSlp
                                     + handle->UserSetting.strSceneChange.u8PreAfAccCntThOft,
                                 99);

        bPreAeAccUnstable = AF_Acc_CheckUnstable(handle, handle->u32Luma_All, handle->u32PreAeAcc_All,
                                                 u8PreAeAccDiffTh, u8PreAeAccCntTh);
        bPreAfAccUnstable = AF_Acc_CheckUnstable(handle, PreAfAccPtr, handle->u32PreAfAcc_All, u8PreAfAccDiffTh,
                                                 u8PreAfAccCntTh);
    }

    AF_Acc_UpdatePreAllValue(handle, handle->UserSetting.strSceneChange.ePreAfAccSel);

    handle->bCurUnstable =
        (bPreAeAccUnstable | bPreAfAccUnstable | bFocusAeAccUnstable | bFocusAfAccUnstable) ? MS_TRUE : MS_FALSE;

    if (handle->bCurUnstable == MS_TRUE)
    {
        handle->bEverUnstable = MS_TRUE;
        handle->u8StableCnt = 0;
        AF_Acc_ResetFocusAllValue(handle);

        if (handle->eFSMState != AF_FSM_STATE_UNSTABLE_STOP)
        {
            handle->eFSMPreState = handle->eFSMState;
            handle->eFSMState = AF_FSM_STATE_UNSTABLE_STOP;
        }
    }
    else
    {
        handle->u8StableCnt++;
    }

    if ((handle->bEverUnstable == MS_TRUE)
        && (handle->u8StableCnt == handle->UserSetting.strSceneChange.u8StableCntTh))
    {
        handle->bEverUnstable = MS_FALSE;
        ret = 1;
    }

    AF_DBG(0x80, 983, "Return = %d \n", ret);
    AF_DBG(0x80, 984, "bCurUnstable = %d, bEverUnstable = %d, u8StableCnt = %d, u8StableCntTh = %d \n",
           handle->bCurUnstable, handle->bEverUnstable, handle->u8StableCnt,
           handle->UserSetting.strSceneChange.u8StableCntTh);
    AF_DBG(0x80, 985,
           "bPreAeAccUnstable = %d, bPreAfAccUnstable = %d, bFocusAeAccUnstable = %d, bFocusAfAccUnstable = %d \n",
           bPreAeAccUnstable, bPreAfAccUnstable, bFocusAeAccUnstable, bFocusAfAccUnstable);

    return ret;
}

void AF_FSM_SearchStart(cam_af_handle_t *handle)
{
    MS_U32 *AccPtr = AF_Acc_GetAccPtr(handle, 1, handle->UserSetting.strSearchStart.eSearchAccSel);
    MS_U32 NowAcc = AccPtr[0];

    AF_Motor_ResetEverPos(handle);

    AF_Acc_ResetLocalOneValue(handle);

    handle->u8MinMaxAccRatio = 0;
    handle->u8StartMaxAccRatio = 0;
    handle->u8NowMaxAccRatio = 0;
    handle->u8NowFakeMaxAccRatio = 0;
    handle->u8MinMaxAccRatioPeakTh = 0;

    handle->eAccHillType = AF_ACC_NULLHILL;
    handle->u8AccIncCnt = 0;
    handle->u8AccDecCnt = 0;

    handle->bEverChangeDir = MS_FALSE;
    handle->bAccPeak = MS_FALSE;

    handle->u16Step = handle->UserSetting.strSearchStart.u16SearchMotorStep;
    if (handle->u16CurPos < handle->UserSetting.strSearchStart.u16SearchMotorDirByPosTh)
        handle->s8Dir = 1;
    else
        handle->s8Dir = -1;

    AF_Acc_UpdateLocalOneValue(handle, handle->UserSetting.strSearchStart.eSearchAccSel);
    handle->u32StartAcc = NowAcc;
    handle->u16StartPos = handle->u16HistPos[AF_ACC_DELAY];

    handle->eFSMPreState = handle->eFSMState;
    handle->eFSMState = AF_FSM_STATE_SEARCH;
}

void AF_CalcAccRatio(cam_af_handle_t *handle)
{
    MS_U32 *AccPtr = AF_Acc_GetAccPtr(handle, 1, handle->UserSetting.strSearchStart.eSearchAccSel);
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

    AF_DBG(0x100, 1064,
           "u8MinMaxAccRatio = %d, u8StartMaxAccRatio = %d, u8NowMaxAccRatio = %d, u8NowFakeMaxAccRatio = %d \n",
           handle->u8MinMaxAccRatio, handle->u8StartMaxAccRatio, handle->u8NowMaxAccRatio,
           handle->u8NowFakeMaxAccRatio);
    AF_DBG(0x100, 1066, "u32MaxAcc = %d, u32MinAcc = %d, u32StartAcc = %d, NowAcc = %d, u32FakeMaxAcc = %d \n",
           handle->u32MaxAcc, handle->u32MinAcc, handle->u32StartAcc, NowAcc, handle->u32FakeMaxAcc);

    AF_DBG(0x100, 1069, "u8MinMaxAccRatioPeakTh = %d \n", handle->u8MinMaxAccRatioPeakTh);
    AF_DBG(0x100, 1071,
           "u8MinMaxAccRatioPeakThOft = %d, u8MinMaxAccRatioPeakThSlp = %d, u16EverMinPos = %d, u16EverMaxPos = %d \n",
           handle->UserSetting.strSearch.u8MinMaxAccRatioPeakThOft,
           handle->UserSetting.strSearch.u8MinMaxAccRatioPeakThSlp, handle->u16EverMinPos, handle->u16EverMaxPos);
}

inline void AF_UpdateUpDownStatus(cam_af_handle_t *handle)
{
    MS_U32 *AccPtr = AF_Acc_GetAccPtr(handle, 1, handle->UserSetting.strSearchStart.eSearchAccSel);
    MS_U32 NowAcc = AccPtr[0];
    MS_U32 PreAcc = AccPtr[1];

    if (NowAcc < PreAcc)
    {
        handle->eAccHillType = AF_ACC_DOWNHILL;
        handle->u8AccIncCnt = 0;
        handle->u8AccDecCnt++;
    }
    else if (NowAcc > PreAcc)
    {
        handle->u8AccDecCnt = 0;
        if (NowAcc >= handle->u32MaxAcc)
        {
            handle->eAccHillType = AF_ACC_UPHILL;
            handle->u8AccIncCnt++;
        }
    }

    AF_DBG(0x100, 1098, "eAccHillType = %d, u8AccIncCnt = %d, u8AccDecCnt = %d \n", handle->eAccHillType,
           handle->u8AccIncCnt, handle->u8AccDecCnt);
}

MS_U8 AF_CheckPeakCandidate(cam_af_handle_t *handle)
{
    MS_U8 ret = 0;

    if ((handle->u8MinMaxAccRatio >= handle->u8MinMaxAccRatioPeakTh)
        && ((handle->u8StartMaxAccRatio != 0) || (handle->bEverChangeDir == MS_TRUE))
        && ((handle->u8AccDecCnt >= handle->UserSetting.strSearch.u8AccDecCntPeakTh + handle->u8ThByFPS)
            || (handle->u8NowFakeMaxAccRatio >= handle->UserSetting.strSearch.u8NowFakeMaxAccRatioPeakTh)))
    {
        ret = 1;
    }

    AF_DBG(0x200, 1115, "Return = %d \n", ret);
    AF_DBG(0x200, 1116, "Condition 1: u8MinMaxAccRatio = %d, u8MinMaxAccRatioPeakTh = %d \n",
           handle->u8MinMaxAccRatio, handle->u8MinMaxAccRatioPeakTh);
    AF_DBG(0x200, 1118, "Condition 2: u8StartMaxAccRatio = %d, bEverChangeDir = %d \n", handle->u8StartMaxAccRatio,
           handle->bEverChangeDir);
    AF_DBG(0x200, 1120,
           "Condition 3: u8AccDecCnt = %d, u8AccDecCntPeakTh = %d, u8NowFakeMaxAccRatio = %d, u8NowFakeMaxAccRatioPeakTh = %d \n",
           handle->u8AccDecCnt, handle->UserSetting.strSearch.u8AccDecCntPeakTh, handle->u8NowFakeMaxAccRatio,
           handle->UserSetting.strSearch.u8NowFakeMaxAccRatioPeakTh);

    return ret;
}

inline MS_U8 AF_CheckSearchAllPos(cam_af_handle_t *handle)
{
    MS_U8 ret = 0;

    if ((handle->bEverChangeDir == MS_TRUE) && (handle->bCurPosIsBoundary == MS_TRUE))
    {
        ret = 1;
    }

    AF_DBG(0x400, 1136, "Return = %d \n", ret);
    AF_DBG(0x400, 1137, "Condition 1,2: bEverChangeDir = %d, bCurPosIsBoundary = %d \n", handle->bEverChangeDir,
           handle->bCurPosIsBoundary);

    return ret;
}

MS_U8 AF_CheckWrongDir(cam_af_handle_t *handle)
{
    MS_U8 ret = 0;

    if (handle->bEverChangeDir == MS_FALSE)
    {
        if ((handle->u8AccDecCnt >= handle->UserSetting.strSearch.u8AccDecCntWrongDirTh + handle->u8ThByFPS)
            || (handle->u8NowFakeMaxAccRatio >= handle->UserSetting.strSearch.u8NowFakeMaxAccRatioWrongDirTh)
            || ((handle->u16CurPos == handle->UserSetting.strMotor.u16MaxMotorPos) && (handle->s8Dir == 1))
            || ((handle->u16CurPos == handle->UserSetting.strMotor.u16MinMotorPos) && (handle->s8Dir == -1)))
        {
            ret = 1;
        }
    }

    AF_DBG(0x800, 1157, "Return = %d \n", ret);
    AF_DBG(0x800, 1158, "Condition 0: bEverChangeDir = %d \n", handle->bEverChangeDir);
    AF_DBG(0x800, 1160,
           "Condition 1: u8AccDecCnt = %d, u8AccDecCntWrongDirTh = %d, u8NowFakeMaxAccRatio = %d, u8NowFakeMaxAccRatioWrongDirTh = %d \n",
           handle->u8AccDecCnt, handle->UserSetting.strSearch.u8AccDecCntWrongDirTh, handle->u8NowFakeMaxAccRatio,
           handle->UserSetting.strSearch.u8NowFakeMaxAccRatioWrongDirTh);
    AF_DBG(0x800, 1162, "Condition 2: u16CurPos = %d, s8Dir = %d \n", handle->u16CurPos, handle->s8Dir);

    return ret;
}

void AF_FSM_Search(cam_af_handle_t *handle)
{
    AF_Acc_UpdateLocalOneValue(handle, handle->UserSetting.strSearchStart.eSearchAccSel);

    AF_CalcAccRatio(handle);

    AF_UpdateUpDownStatus(handle);

    if (AF_CheckPeakCandidate(handle) == 1)
    {
        handle->bAccPeak = MS_TRUE;
    }
    else if (AF_CheckSearchAllPos(handle) != 1)
    {
        if (AF_CheckWrongDir(handle) == 1)
        {
            handle->s8Dir = -handle->s8Dir;
            handle->bEverChangeDir = MS_TRUE;
            handle->u32FakeMaxAcc = 0;
        }

        AF_Motor_MoveByDirAndStep(handle);
        return;
    }

    handle->eFSMPreState = handle->eFSMState;
    handle->eFSMState = AF_FSM_STATE_FOCUSED;

    if (handle->u16CurPos < handle->u16MaxAccPos)
        handle->u16TempPos = AF_MIN(handle->u16MaxAccPos + AF_MAX(handle->u16Step >> 1, 1),
                                    handle->UserSetting.strMotor.u16MaxMotorPos);
    else
        handle->u16TempPos = AF_MAX(handle->u16MaxAccPos - AF_MAX(handle->u16Step >> 1, 1),
                                    handle->UserSetting.strMotor.u16MinMotorPos);

    AF_Acc_ResetLocalOneValue(handle);
    AF_Acc_UpdateLocalOneValue(handle, handle->UserSetting.strSceneChange.eFocusAfAccSel);

    AF_Motor_MoveToTargetPos(handle, handle->u16TempPos, AF_MAX(handle->u16Step >> 1, 1));
}

inline void AF_FSM_Focused(cam_af_handle_t *handle)
{
    AF_Acc_UpdateLocalOneValue(handle, handle->UserSetting.strSceneChange.eFocusAfAccSel);

    if (handle->u16CurPos == handle->u16TempPos)
    {
        if (handle->u16CurPos != handle->u16MaxAccPos)
        {
            handle->u16TempPos = handle->u16MaxAccPos;
        }
    }

    if (handle->u16CurPos != handle->u16TempPos)
    {
        AF_Motor_MoveToTargetPos(handle, handle->u16TempPos, AF_MAX(handle->u16Step >> 1, 1));
    }
    else if (handle->u8FocusDelayCnt > 0)
    {
        handle->u8FocusDelayCnt--;
    }
    else
    {
        handle->u8FocusDelayCnt = 2;

        AF_Acc_UpdateFocusAllValue(handle, handle->UserSetting.strSceneChange.eFocusAfAccSel);

        handle->bFirstSearch = MS_FALSE;

        handle->eFSMPreState = handle->eFSMState;
        handle->eFSMState = AF_FSM_STATE_WOBBLING;
    }
}

MS_U32 AF_LIB_BigRatio(MS_U32 x, MS_U32 n, MS_U32 m)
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

void AF_Calc4ptSlope(cam_af_handle_t *handle)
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
            LsSlopeH += AF_LIB_BigRatio(handle->u32HistSBLV[i] - accAvg4, LsCoeff[i], sum);
        else
            LsSlopeH -= AF_LIB_BigRatio(accAvg4 - handle->u32HistSBLV[i], LsCoeff[i], sum);
    }

    handle->slope = AF_CLIP(LsSlopeH, -3000, 3000);
}

inline void AF_SlowDownStepBy1(cam_af_handle_t *handle, MS_U32 LsSlopeH)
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

void AF_Step1Check(cam_af_handle_t *handle)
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

void AF_StepSpeedCtrl(cam_af_handle_t *handle)
{
    int t;
    MS_S8 dir[3], dirSum = 0;
    MS_U8 correctDir;
    MS_U32 LsSlopeH, LsSlopeH2;
    MS_U16 step;

    if (handle->bFirstSearch == MS_TRUE)
        return;

    if (handle->u32HistSBLV[3] == 0)
    {
        handle->u16Step = handle->UserSetting.SpeedCtrlStartstep;
        handle->SpeedSlowdownFlag = 0;
        handle->SpeedSlowdownCnt = 0;
        handle->Speed1Cnt = 0;
        return;
    }

    AF_Calc4ptSlope(handle);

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
                AF_SlowDownStepBy1(handle, LsSlopeH);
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
                AF_SlowDownStepBy1(handle, LsSlopeH);
            }
            else if (LsSlopeH < LsSlopeH2)
            {
                handle->u16Step = AF_MIN(step, handle->UserSetting.Speedstep1_4);
            }
            else if (LsSlopeH > 100)
            {
                if (handle->u16Step > 11)
                    handle->SpeedSlowdownFlag = 1;
                AF_SlowDownStepBy1(handle, LsSlopeH);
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
        AF_Step1Check(handle);
    }

    handle->u16Step = AF_MIN(handle->u16Step, handle->UserSetting.maxSpeedstep);
}

void AF_FSM_Wobbling(cam_af_handle_t *handle)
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
        handle->eFSMState = AF_FSM_STATE_CHECK_SCENE;
    }
    else
    {
        handle->ss_state++;
    }

    AF_Motor_MoveByDirAndStep(handle);
}

void AF_WobbingReturnPeak(cam_af_handle_t *handle)
{
    handle->s8Dir = -handle->s8Dir;
    handle->u16Step = handle->wobbingStep * 2;
    AF_Motor_MoveByDirAndStep(handle);
}

void AF_WobbingMoveBySlope(cam_af_handle_t *handle)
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
            AF_Motor_MoveByDirAndStep(handle);
        }
    }
    else if (handle->slope >= handle->UserSetting.WobblingFlatSlopeTh)
    {
        if (handle->s8Dir == 1)
        {
            handle->u16Step = 0;
            AF_Motor_MoveByDirAndStep(handle);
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
        AF_Motor_MoveByDirAndStep(handle);
    }
}

void AF_WobbingMoveByMaxAcc(cam_af_handle_t *handle)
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
    handle->eFSMState = AF_FSM_STATE_WOBBLING;

    if (handle->u16CurPos > pos)
        handle->s8Dir = -1;
    else
        handle->s8Dir = 1;

    if (AF_ABS(handle->u16CurPos - pos) > 8)
        AF_WobbingReturnPeak(handle);
    else
        handle->u16CurPos = pos;
}

void AF_FSM_Check_AFaccState(cam_af_handle_t *handle)
{
    int t;

    AF_Calc4ptSlope(handle);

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
            AF_WobbingMoveByMaxAcc(handle);
        }
        else
        {
            AF_WobbingMoveBySlope(handle);
        }
    }
    else
    {
        AF_WobbingMoveByMaxAcc(handle);
    }

    handle->ss_state = 1;
    handle->eFSMState = AF_FSM_STATE_WOBBLING;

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

inline void AF_ALGO_Continuous(cam_af_handle_t *handle)
{
    MS_U16 TargetPos;

    if (handle->bCurPosInRange == MS_FALSE)
    {
        AF_DBG(0x40, 1692, "current position is out of range, move to nearest position in range \n");
        TargetPos = AF_CLIP(handle->u16CurPos, handle->UserSetting.strMotor.u16MinMotorPos,
                            handle->UserSetting.strMotor.u16MaxMotorPos);
        AF_Motor_MoveToTargetPos(handle, TargetPos, handle->UserSetting.strMotor.u16MaxMotorStep);
    }
    else if (handle->u16CurPos != handle->u16TarPos)
    {
        AF_DBG(0x40, 1700, "motor has not reach previous target position, move to previous target position again \n");
        AF_Motor_MoveToTargetPos(handle, handle->u16TarPos, handle->UserSetting.strMotor.u16MaxMotorStep);
    }
    else
    {
        AF_Acc_UpdateHistOneValue(handle);

        if (AF_CheckScene(handle) == 1)
        {
            AF_DBG(0x40, 1712, "AF_CheckScene == 1 \n");
            handle->eFSMPreState = handle->eFSMState;
            handle->eFSMState = AF_FSM_STATE_SEARCH_START;
            handle->Info.strQueryInfo.bIsStable = SS_FALSE;
        }

        AF_DBG(0x40, 1769, "eFSMState = %d \n", handle->eFSMState);

        switch (handle->eFSMState)
        {
            case AF_FSM_STATE_UNSTABLE_STOP:
                handle->u16Step = 0;
                break;
            case AF_FSM_STATE_SEARCH_START:
                AF_FSM_SearchStart(handle);
                break;
            case AF_FSM_STATE_SEARCH:
                AF_FSM_Search(handle);
                break;
            case AF_FSM_STATE_FOCUSED:
                AF_FSM_Focused(handle);
                break;
            case AF_FSM_STATE_WOBBLING:
                handle->u16Step = 0;
                handle->Info.strQueryInfo.bIsStable = SS_TRUE;
                break;
            case AF_FSM_STATE_CHECK_SCENE:
                handle->u16Step = 0;
                handle->Info.strQueryInfo.bIsStable = SS_TRUE;
                break;
            default:
                break;
        }
    }
}

inline void AF_ALGO_OneShot(cam_af_handle_t *handle)
{
    if (handle->bReachStartPos == MS_FALSE)
    {
        if (handle->u16CurPos != handle->UserSetting.strMotor.u16MinMotorPos)
        {
            AF_DBG(0x20, 1815, "move to min motor position, u16MinMotorPos = %d, u16CurPos = %d \n",
                   handle->UserSetting.strMotor.u16MinMotorPos, handle->u16CurPos);
            AF_Motor_MoveToTargetPos(handle, handle->UserSetting.strMotor.u16MinMotorPos,
                                     handle->UserSetting.strMotor.u16MaxMotorStep);
            return;
        }

        handle->bReachStartPos = MS_TRUE;
        AF_Acc_ResetHistOneValue(handle);
        AF_Acc_ResetLocalOneValue(handle);
    }

    if (handle->bFinishOneLoop == MS_FALSE)
    {
        if (handle->u16CurPos != handle->UserSetting.strMotor.u16MaxMotorPos)
        {
            AF_DBG(0x20, 1832, "move from min motor position to max motor position, u16CurPos = %d \n",
                   handle->u16CurPos);

            AF_Acc_UpdateHistOneValue(handle);
            AF_Acc_UpdateLocalOneValue(handle, handle->UserSetting.strOneShot.eAccSel);

            handle->u16Step = handle->UserSetting.strOneShot.u16MotorStep;
            handle->s8Dir = 1;

            AF_Motor_MoveByDirAndStep(handle);
            return;
        }

        handle->bFinishOneLoop = MS_TRUE;
        handle->Info.strQueryInfo.bIsStable = SS_TRUE;
    }

    if (handle->u16CurPos != handle->u16MaxAccPos)
    {
        AF_DBG(0x20, 1853, "move to max acc position, u16MaxAccPos = %d, u16CurPos = %d \n", handle->u16MaxAccPos,
               handle->u16CurPos);
        AF_Motor_MoveToTargetPos(handle, handle->u16MaxAccPos, handle->UserSetting.strMotor.u16MaxMotorStep);
    }
}

MS_S32 pAF_QueryInfo(cam_af_handle_t *handle, MI_ISP_AF_QUERY_INFO_TYPE_t *strQueryInfo)
{
    *strQueryInfo = handle->Info.strQueryInfo;

    return 0;
}

MS_S32 pAF_Trigger(cam_af_handle_t *handle)
{
    handle->bReachStartPos = MS_FALSE;
    handle->bFinishOneLoop = MS_FALSE;

    handle->bCurUnstable = MS_FALSE;
    handle->bEverUnstable = MS_FALSE;
    handle->u8StableCnt = 0;

    AF_Acc_ResetPreAllValue(handle);
    AF_Acc_ResetFocusAllValue(handle);
    AF_Acc_ResetHistOneValue(handle);
    AF_Acc_ResetLocalOneValue(handle);

    handle->eFSMPreState = handle->eFSMState;
    handle->eFSMState = AF_FSM_STATE_SEARCH_START;
    handle->Info.strQueryInfo.bIsStable = SS_FALSE;

    return 0;
}

void AF_InitParameters(cam_af_handle_t *handle)
{
    MS_U16 i;

    handle->nDev = handle->AfInitParameter->nDev;
    handle->nCh = handle->AfInitParameter->nCh;

    if ((handle->AfInitParameter->MaxMotorPos == 0) || (handle->AfInitParameter->MaxMotorStep == 0)
        || (handle->AfInitParameter->InitPos < handle->AfInitParameter->MinMotorPos)
        || (handle->AfInitParameter->InitPos > handle->AfInitParameter->MaxMotorPos))
    {
        AF_ERR(1893, "Error!! Initial motor parameters got from motor driver are unreasonable. \n");
        AF_ERR(1894, "InitPos = %d, MinMotorPos = %d, MaxMotorPos = %d, MinMotorStep = %d, MaxMotorStep = %d \n",
               handle->AfInitParameter->InitPos, handle->AfInitParameter->MinMotorPos,
               handle->AfInitParameter->MaxMotorPos, handle->AfInitParameter->MinMotorStep,
               handle->AfInitParameter->MaxMotorStep);
    }

    handle->AfOutputParameter->Change_Motor = 0;
    handle->AfOutputParameter->FocusPos = handle->AfInitParameter->InitPos;

    hal_AF_InitParameters_HWRoiMode(&handle->UserSetting.strHWRoiMode);
    hal_AF_InitParameters_HWWin(&handle->UserSetting.strHWWin);
    hal_AF_InitParameters_HWFilterAttr(&handle->UserSetting.strHWFilterAttr);
    hal_AF_InitParameters_HWFilterSq(&handle->UserSetting.strHWFilterSq);
    hal_AF_InitParameters_HWYParam(&handle->UserSetting.strHWYParam);
    hal_AF_InitParameters_HWSource(&handle->UserSetting.strHWSource);
    hal_AF_InitParameters_HWPreFilter(&handle->UserSetting.strHWPreFilter);
    hal_AF_InitParameters_HWYMap(&handle->UserSetting.strHWYMap);
    hal_AF_InitParameters_HWLdg(&handle->UserSetting.strHWLdg);

    handle->pAF_SetHWRoiMode(handle, &handle->UserSetting.strHWRoiMode);
    handle->pAF_SetHWWin(handle, &handle->UserSetting.strHWWin);
    handle->pAF_SetHWFilterAttr(handle, &handle->UserSetting.strHWFilterAttr);
    handle->pAF_SetHWFilterSq(handle, &handle->UserSetting.strHWFilterSq);
    handle->pAF_SetHWYParam(handle, &handle->UserSetting.strHWYParam);
    handle->pAF_SetHWSource(handle, &handle->UserSetting.strHWSource);
    handle->pAF_SetHWPreFilter(handle, &handle->UserSetting.strHWPreFilter);
    handle->pAF_SetHWYMap(handle, &handle->UserSetting.strHWYMap);
    handle->pAF_SetHWLdg(handle, &handle->UserSetting.strHWLdg);

    handle->Info.strQueryInfo.bIsStable = SS_FALSE;
    handle->Info.strQueryInfo.u16CurMotorPos = 320;

    handle->UserSetting.strAttr.eState = SS_ISP_STATE_NORMAL;
    handle->UserSetting.strAttr.eType = SS_OP_TYP_AUTO;
    handle->UserSetting.strAttr.u16ManualMotorPos = handle->AfInitParameter->MinMotorPos;
    handle->UserSetting.strAttr.eAlgo = SS_AF_ALGO_CONTINUOUS;

    handle->UserSetting.strMotor.u16MinMotorPos = 320;
    handle->UserSetting.strMotor.u16MaxMotorPos = 700;
    handle->UserSetting.strMotor.u16MinMotorStep = handle->AfInitParameter->MinMotorStep;
    handle->UserSetting.strMotor.u16MaxMotorStep = 50;

    handle->UserSetting.strAccWeight.u8WinNumX = 16;
    handle->UserSetting.strAccWeight.u8WinNumY = 1;
    handle->UserSetting.strAccWeight.bEqualWinWgt = SS_TRUE;
    for (i = 0; i < 256; i++)
        handle->UserSetting.strAccWeight.u8WinWgt[i] = 255;
    handle->UserSetting.strAccWeight.bIIRHBlendEn = SS_FALSE;
    handle->UserSetting.strAccWeight.u8IIRHWgt_FirstBlendIIRL = 255;
    handle->UserSetting.strAccWeight.u8IIRHWgt_SecondBlendSBLV = 255;
    handle->UserSetting.strAccWeight.u8IIRHWgt_ThirdBlendSBLH = 255;

    handle->UserSetting.strOneShot.eAccSel = SS_AF_ACC_SBLV;
    handle->UserSetting.strOneShot.u16MotorStep = 10;

    handle->UserSetting.strSceneChange.ePreAfAccSel = SS_AF_ACC_IIRH;
    handle->UserSetting.strSceneChange.u8PreAeAccDiffThOft = 20;
    handle->UserSetting.strSceneChange.u8PreAeAccDiffThSlp = 5;
    handle->UserSetting.strSceneChange.u8PreAeAccCntThOft = 20;
    handle->UserSetting.strSceneChange.u8PreAeAccCntThSlp = 0;
    handle->UserSetting.strSceneChange.u8PreAfAccDiffThOft = 20;
    handle->UserSetting.strSceneChange.u8PreAfAccDiffThSlp = 0;
    handle->UserSetting.strSceneChange.u8PreAfAccCntThOft = 20;
    handle->UserSetting.strSceneChange.u8PreAfAccCntThSlp = 0;
    handle->UserSetting.strSceneChange.eFocusAfAccSel = SS_AF_ACC_IIRL;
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
    handle->UserSetting.strSearchStart.eSearchAccSel = SS_AF_ACC_SBLV;

    handle->UserSetting.strSearch.u8MinMaxAccRatioPeakThOft = 1;
    handle->UserSetting.strSearch.u8MinMaxAccRatioPeakThSlp = 0;
    handle->UserSetting.strSearch.u8AccDecCntPeakTh = 20;
    handle->UserSetting.strSearch.u8NowFakeMaxAccRatioPeakTh = 5;
    handle->UserSetting.strSearch.u8AccDecCntWrongDirTh = 20;
    handle->UserSetting.strSearch.u8NowFakeMaxAccRatioWrongDirTh = 5;

    handle->UserSetting.WobblingMaxPosFPeriod = 0;
    handle->UserSetting.WobblingFlatSlopeTh = 5;

    handle->u8InitialSkipFrames = 30;
    handle->bFirstSearch = MS_TRUE;
    handle->eFSMState = AF_FSM_STATE_SEARCH_START;
    handle->eFSMPreState = AF_FSM_STATE_INIT;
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
    handle->bCurPosInRange = MS_FALSE;
    handle->bCurPosIsBoundary = MS_FALSE;

    handle->ePreAfAccSel = SS_AF_ACC_MAX;
    handle->eFocusAfAccSel = SS_AF_ACC_MAX;
    AF_Acc_ResetPreAllValue(handle);
    AF_Acc_ResetFocusAllValue(handle);
    AF_Acc_ResetHistOneValue(handle);
    AF_Acc_ResetLocalOneValue(handle);

    handle->bReachStartPos = MS_FALSE;
    handle->bFinishOneLoop = MS_FALSE;

    handle->bCurUnstable = MS_FALSE;
    handle->bEverUnstable = MS_FALSE;
    handle->u8StableCnt = 0;

    handle->u32StartAcc = 0;
    handle->u16StartPos = handle->AfInitParameter->InitPos;

    handle->u8MinMaxAccRatio = 0;
    handle->u8StartMaxAccRatio = 0;
    handle->u8NowMaxAccRatio = 0;
    handle->u8NowFakeMaxAccRatio = 0;
    handle->u8MinMaxAccRatioPeakTh = 0;

    handle->eAccHillType = AF_ACC_NULLHILL;
    handle->u8AccIncCnt = 0;
    handle->u8AccDecCnt = 0;

    handle->bEverChangeDir = MS_FALSE;
    handle->bAccPeak = MS_FALSE;

    handle->u8FocusDelayCnt = 2;
    handle->ss_state = 0;

    handle->wobbingStep = 1;
}

void AF_InitFuncPtr(cam_af_handle_t *handle)
{
    handle->pAF_QueryInfo = pAF_QueryInfo;
    handle->pAF_Trigger = pAF_Trigger;
    handle->pAF_ForceTrigger = pAF_ForceTrigger;
    handle->pAF_SetHWRoiMode = pAF_SetHWRoiMode;
    handle->pAF_GetHWRoiMode = pAF_GetHWRoiMode;
    handle->pAF_SetHWWin = pAF_SetHWWin;
    handle->pAF_GetHWWin = pAF_GetHWWin;
    handle->pAF_SetHWFilterAttr = pAF_SetHWFilterAttr;
    handle->pAF_GetHWFilterAttr = pAF_GetHWFilterAttr;
    handle->pAF_SetHWFilterSq = pAF_SetHWFilterSq;
    handle->pAF_GetHWFilterSq = pAF_GetHWFilterSq;
    handle->pAF_SetHWYParam = pAF_SetHWYParam;
    handle->pAF_GetHWYParam = pAF_GetHWYParam;
    handle->pAF_SetHWSource = pAF_SetHWSource;
    handle->pAF_GetHWSource = pAF_GetHWSource;
    handle->pAF_SetHWPreFilter = pAF_SetHWPreFilter;
    handle->pAF_GetHWPreFilter = pAF_GetHWPreFilter;
    handle->pAF_SetHWYMap = pAF_SetHWYMap;
    handle->pAF_GetHWYMap = pAF_GetHWYMap;
    handle->pAF_SetHWLdg = pAF_SetHWLdg;
    handle->pAF_GetHWLdg = pAF_GetHWLdg;
    handle->pAF_SetAttr = pAF_SetAttr;
    handle->pAF_GetAttr = pAF_GetAttr;
    handle->pAF_SetMotor = pAF_SetMotor;
    handle->pAF_GetMotor = pAF_GetMotor;
    handle->pAF_SetAccWeight = pAF_SetAccWeight;
    handle->pAF_GetAccWeight = pAF_GetAccWeight;
    handle->pAF_SetOneShot = pAF_SetOneShot;
    handle->pAF_GetOneShot = pAF_GetOneShot;
    handle->pAF_SetSceneChange = pAF_SetSceneChange;
    handle->pAF_GetSceneChange = pAF_GetSceneChange;
    handle->pAF_SetSearchStart = pAF_SetSearchStart;
    handle->pAF_GetSearchStart = pAF_GetSearchStart;
    handle->pAF_SetSearch = pAF_SetSearch;
    handle->pAF_GetSearch = pAF_GetSearch;
}

void AF_UpdateInputParameters(cam_af_handle_t *handle)
{
    AF_DBG(0x1, 2111, "fps = %d, CurPos = %d \n", handle->AfInputParameter->fps, handle->AfInputParameter->CurPos);

    handle->u16DbgLevel = handle->AfInputParameter->tAFDebug->AF_DEBUG_LEVEL;
    handle->u16CurPos = handle->AfInputParameter->CurPos;
    handle->u16CurFPSx10 = handle->AfInputParameter->fps * 10;
    handle->u8ThByFPS = AF_CLIP(3 - handle->u16CurFPSx10 / 100, 0, 2);

    AF_Motor_UpdateStatus(handle);
    AF_Motor_UpdateHistPos(handle);
    AF_Motor_UpdateEverPos(handle);
    AF_Acc_UpdateAllValue(handle);
    AF_Acc_UpdateOneValue(handle);
}

inline void AF_UpdateOutputParameters(cam_af_handle_t *handle)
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

    AF_DBG(0x2, 2139, "Change_Motor = %d, FocusPos = %d \n", handle->AfOutputParameter->Change_Motor,
           handle->AfOutputParameter->FocusPos);
}

MS_S32 DoAf(AfHandle Handle, AfInput_t *input_param, AfOutput_t *output_param)
{
    cam_af_handle_t *handle = (cam_af_handle_t *)Handle;

    handle->AfInputParameter = input_param;
    handle->AfOutputParameter = output_param;

    if (input_param->tAFDebug->AF_DEBUG_ENABLE_AF)
    {
        if (handle->u8InitialSkipFrames > 0)
        {
            handle->u8InitialSkipFrames--;
        }
        else
        {
            AF_UpdateInputParameters(handle);
            AF_UpdateInfo(handle);

            if (handle->UserSetting.strAttr.eState == SS_ISP_STATE_NORMAL)
            {
                if (handle->UserSetting.strAttr.eType == SS_OP_TYP_AUTO)
                {
                    if (handle->UserSetting.strAttr.eAlgo == SS_AF_ALGO_ONESHOT)
                    {
                        AF_ALGO_OneShot(handle);
                    }
                    else if (handle->UserSetting.strAttr.eAlgo == SS_AF_ALGO_CONTINUOUS)
                    {
                        AF_ALGO_Continuous(handle);
                    }
                }
                else if (handle->UserSetting.strAttr.eType == SS_OP_TYP_MANUAL)
                {
                    handle->u16TarPos = handle->UserSetting.strAttr.u16ManualMotorPos;
                }
            }

            AF_UpdateOutputParameters(handle);
        }
    }

    return 0;
}

AfHandle AfInit(ISP_DBGBUF_HANDLE CfgHandle, AfInitParam_t *init_param, AfInput_t *input_param, AfOutput_t *output_param)
{
    cam_af_handle_t *af_handle = (cam_af_handle_t *)CamOsMemCalloc(1, sizeof(cam_af_handle_t));

    if (af_handle == NULL)
        return NULL;

    af_handle->AfInitParameter = init_param;
    af_handle->AfInputParameter = input_param;
    af_handle->AfOutputParameter = output_param;

    AF_InitFuncPtr(af_handle);
    AF_InitParameters(af_handle);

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
