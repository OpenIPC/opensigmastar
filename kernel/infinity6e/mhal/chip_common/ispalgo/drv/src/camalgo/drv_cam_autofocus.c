#include "../../common/ispalgo_types.h"
#include "cam_os_wrapper.h"
#include "../../../../isp/hal/infinity6e/pub/hal_isp_af.h"
#include "../../pub/drv_ms_rwcfg.h"
#include "../../../hal/infinity6e/inc/camalgo/iq_apiset.h"
#include "../../pub/mi_isp_3a_datatype.h"
#include "../../pub/isp_3a_if.h"
#include "../../../hal/infinity6e/pub/mi_isp_iq_datatype.h"
#include "../../inc/camalgo/drv_cam_autofocus.h"
#include "../../../hal/infinity6e/inc/camalgo/hal_cam_autofocus.h"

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

MS_S32 pAF_QueryInfo(cam_af_handle_t *handle, MI_ISP_AF_QUERY_INFO_TYPE_t *strQueryInfo);
MS_S32 pAF_ForceTrigger(cam_af_handle_t *handle, MS_CAM_BOOL *bEnable);
MS_S32 pAF_SetHWRoiMode(cam_af_handle_t *handle, MI_ISP_AF_HW_ROI_MODE_TYPE_t *strHWRoiMode);
MS_S32 pAF_GetHWRoiMode(cam_af_handle_t *handle, MI_ISP_AF_HW_ROI_MODE_TYPE_t *strHWRoiMode);
MS_S32 pAF_SetHWWin(cam_af_handle_t *handle, MI_ISP_AF_HW_WIN_TYPE_t *strHWWin);
MS_S32 pAF_GetHWWin(cam_af_handle_t *handle, MI_ISP_AF_HW_WIN_TYPE_t *strHWWin);
MS_S32 pAF_SetHWFilterAttr(cam_af_handle_t *handle, MI_ISP_AF_HW_FILTER_ATTR_TYPE_t *strHWFilterAttr);
MS_S32 pAF_GetHWFilterAttr(cam_af_handle_t *handle, MI_ISP_AF_HW_FILTER_ATTR_TYPE_t *strHWFilterAttr);
MS_S32 pAF_SetHWFilterSq(cam_af_handle_t *handle, MI_ISP_AF_HW_FILTERSQ_TYPE_t *strHWFilterSq);
MS_S32 pAF_GetHWFilterSq(cam_af_handle_t *handle, MI_ISP_AF_HW_FILTERSQ_TYPE_t *strHWFilterSq);
MS_S32 pAF_SetAttr(cam_af_handle_t *handle, MI_ISP_AF_ATTR_TYPE_t *strAttr);
MS_S32 pAF_GetAttr(cam_af_handle_t *handle, MI_ISP_AF_ATTR_TYPE_t *strAttr);
MS_S32 pAF_SetMotor(cam_af_handle_t *handle, MI_ISP_AF_MOTOR_TYPE_t *strMotor);
MS_S32 pAF_GetMotor(cam_af_handle_t *handle, MI_ISP_AF_MOTOR_TYPE_t *strMotor);
MS_S32 pAF_SetAccWeight(cam_af_handle_t *handle, MI_ISP_AF_ACC_WEIGHT_TYPE_t *strAccWeight);
MS_S32 pAF_GetAccWeight(cam_af_handle_t *handle, MI_ISP_AF_ACC_WEIGHT_TYPE_t *strAccWeight);
MS_S32 pAF_SetOneShot(cam_af_handle_t *handle, MI_ISP_AF_ONESHOT_TYPE_t *strOneShot);
MS_S32 pAF_GetOneShot(cam_af_handle_t *handle, MI_ISP_AF_ONESHOT_TYPE_t *strOneShot);
MS_S32 pAF_SetSceneChange(cam_af_handle_t *handle, MI_ISP_AF_SCENE_CHANGE_TYPE_t *strSceneChange);
MS_S32 pAF_GetSceneChange(cam_af_handle_t *handle, MI_ISP_AF_SCENE_CHANGE_TYPE_t *strSceneChange);
MS_S32 pAF_SetSearchStart(cam_af_handle_t *handle, MI_ISP_AF_SEARCH_START_TYPE_t *strSearchStart);
MS_S32 pAF_GetSearchStart(cam_af_handle_t *handle, MI_ISP_AF_SEARCH_START_TYPE_t *strSearchStart);
MS_S32 pAF_SetSearch(cam_af_handle_t *handle, MI_ISP_AF_SEARCH_TYPE_t *strSearch);
MS_S32 pAF_GetSearch(cam_af_handle_t *handle, MI_ISP_AF_SEARCH_TYPE_t *strSearch);
void AF_Motor_MoveByDirAndStep(cam_af_handle_t *handle);
void AF_Motor_MoveToTargetPos(cam_af_handle_t *handle, MS_U16 TargetPos, MS_U16 MaxMotorStep);
void AF_Motor_UpdateStatus(cam_af_handle_t *handle);
void AF_Motor_UpdateHistPos(cam_af_handle_t *handle);
void AF_Motor_UpdateEverPos(cam_af_handle_t *handle);
void AF_Motor_ResetEverPos(cam_af_handle_t *handle);
void AF_Acc_UpdateAllValue(cam_af_handle_t *handle);
void AF_Acc_UpdateOneValue(cam_af_handle_t *handle);
void *AF_Acc_GetAccPtr(cam_af_handle_t *handle, MS_U8 AccFormat, MI_ISP_AF_ACC_SEL_TYPE_e AccSel);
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
void AF_UpdateUpDownStatus(cam_af_handle_t *handle);
MS_U8 AF_CheckPeakCandidate(cam_af_handle_t *handle);
MS_U8 AF_CheckSearchAllPos(cam_af_handle_t *handle);
MS_U8 AF_CheckWrongDir(cam_af_handle_t *handle);
void AF_FSM_Search(cam_af_handle_t *handle);
void AF_FSM_Focused(cam_af_handle_t *handle);
MS_U32 AF_LIB_BigRatio(MS_U32 x, MS_U32 n, MS_U32 m);
void AF_Calc4ptSlope(cam_af_handle_t *handle);
void AF_SlowDownStepBy1(cam_af_handle_t *handle, MS_U32 LsSlopeH);
void AF_Step1Check(cam_af_handle_t *handle);
void AF_StepSpeedCtrl(cam_af_handle_t *handle);
void AF_FSM_Wobbling(cam_af_handle_t *handle);
void AF_WobbingReturnPeak(cam_af_handle_t *handle);
void AF_WobbingMoveBySlope(cam_af_handle_t *handle);
void AF_WobbingMoveByMaxAcc(cam_af_handle_t *handle);
void AF_FSM_Check_AFaccState(cam_af_handle_t *handle);
void AF_ALGO_Continuous(cam_af_handle_t *handle);
void AF_ALGO_OneShot(cam_af_handle_t *handle);
MS_S32 pAF_Trigger(cam_af_handle_t *handle);
void AF_InitParameters(cam_af_handle_t *handle);
void AF_InitFuncPtr(cam_af_handle_t *handle);
void AF_UpdateInputParameters(cam_af_handle_t *handle);
void AF_UpdateOutputParameters(cam_af_handle_t *handle);
MS_S32 DoAf(AfHandle Handle, AfInput_t *input_param, AfOutput_t *output_param);
AfHandle AfInit(ISP_DBGBUF_HANDLE CfgHandle, AfInitParam_t *init_param, AfInput_t *input_param, AfOutput_t *output_param);
MS_S32 AfRelease(AfHandle Handle);

MS_S32 pAF_QueryInfo(cam_af_handle_t *handle, MI_ISP_AF_QUERY_INFO_TYPE_t *strQueryInfo)
{
    strQueryInfo->bIsStable = (handle->Info).strQueryInfo.bIsStable;
    return 0;
}

MS_S32 pAF_ForceTrigger(cam_af_handle_t *handle, MS_CAM_BOOL *bEnable)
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
    handle->bHWRegChanged = MS_TRUE;

    return 0;
}

MS_S32 pAF_GetHWRoiMode(cam_af_handle_t *handle, MI_ISP_AF_HW_ROI_MODE_TYPE_t *strHWRoiMode)
{
    *strHWRoiMode = handle->UserSetting.strHWRoiMode;
    return 0;
}

MS_S32 pAF_SetHWWin(cam_af_handle_t *handle, MI_ISP_AF_HW_WIN_TYPE_t *strHWWin)
{
    memcpy(&(handle->UserSetting).strHWWin,strHWWin,0x80);
    handle->bHWRegChanged = MS_TRUE;
    return 0;
}

MS_S32 pAF_GetHWWin(cam_af_handle_t *handle, MI_ISP_AF_HW_WIN_TYPE_t *strHWWin)
{
    *strHWWin = handle->UserSetting.strHWWin;
    return 0;
}

MS_S32 pAF_SetHWFilterAttr(cam_af_handle_t *handle, MI_ISP_AF_HW_FILTER_ATTR_TYPE_t *strHWFilterAttr)
{
    memcpy(&(handle->UserSetting).strHWFilterAttr,strHWFilterAttr,0x54);
    handle->bHWRegChanged = MS_TRUE;
    return 0;
}

MS_S32 pAF_GetHWFilterAttr(cam_af_handle_t *handle, MI_ISP_AF_HW_FILTER_ATTR_TYPE_t *strHWFilterAttr)
{
    *strHWFilterAttr = handle->UserSetting.strHWFilterAttr;
    return 0;
}

MS_S32 pAF_SetHWFilterSq(cam_af_handle_t *handle, MI_ISP_AF_HW_FILTERSQ_TYPE_t *strHWFilterSq)
{
    handle->UserSetting.strHWFilterSq = *strHWFilterSq;
    handle->bHWRegChanged = MS_TRUE;

    return 0;
}

MS_S32 pAF_GetHWFilterSq(cam_af_handle_t *handle, MI_ISP_AF_HW_FILTERSQ_TYPE_t *strHWFilterSq)
{
    *strHWFilterSq = handle->UserSetting.strHWFilterSq;
    return 0;
}

MS_S32 pAF_SetAttr(cam_af_handle_t *handle, MI_ISP_AF_ATTR_TYPE_t *strAttr)
{
    if ((strAttr->eType == SS_OP_TYP_MANUAL)
        && ((strAttr->u16ManualMotorPos < handle->UserSetting.strMotor.u16MinMotorPos)
            || (strAttr->u16ManualMotorPos > handle->UserSetting.strMotor.u16MaxMotorPos)))
    {
        AF_ERR(98, "Error paramters!! u16ManualMotorPos = %d, u16MinMotorPos = %d, u16MaxMotorPos = %d \n",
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
        AF_ERR(122,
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
        AF_ERR(133,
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
    u32 uVar1;
    ISP_AF_ROI_MODE IVar2;
    u32 uVar3;

    uVar3 = (u32)strAccWeight->u8WinNumY;
    if (1 < uVar3)
    {
        IVar2 = (handle->AfOutputParameter->af_roimode).mode;
        uVar1 = (handle->AfOutputParameter->af_roimode).u32_vertical_block_number;
        if ((IVar2 == AF_ROI_MODE_NORMAL) || (uVar1 < uVar3))
        {
            CamOsPrintf("[%s-%04d] Error paramters!! u8WinNumY = %d, mode = %d, u32_vertical_block_number = %d \n" ,__FUNCTION__,0xa0,uVar3,IVar2,uVar1);
            return -1;
        }
    }
    memcpy(&(handle->UserSetting).strAccWeight,strAccWeight,0x110);
    (*handle->pAF_Trigger)(handle);
    return 0;
}

MS_S32 pAF_GetAccWeight(cam_af_handle_t *handle, MI_ISP_AF_ACC_WEIGHT_TYPE_t *strAccWeight)
{
    *strAccWeight = handle->UserSetting.strAccWeight;
    return 0;
}

MS_S32 pAF_SetOneShot(cam_af_handle_t *handle, MI_ISP_AF_ONESHOT_TYPE_t *strOneShot)
{
    if ((strOneShot->u16MotorStep < handle->UserSetting.strMotor.u16MinMotorStep)
        || (strOneShot->u16MotorStep > handle->UserSetting.strMotor.u16MaxMotorStep))
    {
        AF_ERR(182, "Error paramters!! u16MotorStep = %d, u16MinMotorStep = %d, u16MaxMotorStep = %d \n",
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

MS_S32 pAF_SetSceneChange(cam_af_handle_t *handle, MI_ISP_AF_SCENE_CHANGE_TYPE_t *strSceneChange)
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
        AF_ERR(218, "Error paramters!! u16SearchMotorStep = %d, u16MinMotorStep = %d, u16MaxMotorStep = %d \n",
               strSearchStart->u16SearchMotorStep, handle->UserSetting.strMotor.u16MinMotorStep,
               handle->UserSetting.strMotor.u16MaxMotorStep);
        return -1;
    }

    if ((strSearchStart->u16SearchMotorDirByPosTh < handle->UserSetting.strMotor.u16MinMotorPos)
        || (strSearchStart->u16SearchMotorDirByPosTh > handle->UserSetting.strMotor.u16MaxMotorPos))
    {
        AF_ERR(225, "Error paramters!! u16SearchMotorDirByPosTh = %d, u16MinMotorPos = %d, u16MaxMotorPos = %d \n",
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

MS_S32 pAF_SetSearch(cam_af_handle_t *handle, MI_ISP_AF_SEARCH_TYPE_t *strSearch)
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

void AF_Motor_ResetEverPos(cam_af_handle_t *handle)
{
    handle->u16EverMinPos = handle->UserSetting.strMotor.u16MaxMotorPos;
    handle->u16EverMaxPos = handle->UserSetting.strMotor.u16MinMotorPos;
}

void AF_Acc_UpdateAllValue(cam_af_handle_t *handle)
{
    u8 bVar1;
    IQ_ISP_AF_INFO_STATS *pIVar2;
    MS_U32 MVar3;
    MS_U32 MVar4;
    MS_U32 MVar5;
    MS_U32 MVar6;
    u8 bVar7;
    int iVar8;
    MS_U32 MVar9;
    u32 uVar10;
    u32 uVar11;
    s8 cVar12;
    AfInput_t *pAVar13;
    int iVar14;
    int iVar15;
    int iVar16;
    int iVar17;
    u32 local_40;

    cVar12 = 0;
    for (local_40 = 0; uVar11 = local_40 & 0xff, uVar11 < (handle->UserSetting).strAccWeight.u8WinNumY ; local_40 = local_40 + 1)
    {
        bVar7 = 0;
        while( true )
        {
            uVar10 = (u32)bVar7;
            if ((handle->UserSetting).strAccWeight.u8WinNumX <= uVar10) break;
            bVar1 = bVar7 + cVar12;
            iVar17 = uVar10 * 4;
            iVar8 = uVar10 * 5;
            pAVar13 = handle->AfInputParameter;
            iVar16 = iVar8 + 3;
            iVar14 = iVar8 + 4;
            iVar15 = iVar8 + 2;
            iVar8 = iVar8 + 1;
            pIVar2 = pAVar13->af_stats;
            MVar4 = (u32)pIVar2->stParaAPI[uVar11].high_iir[iVar16] * 0x10000 + (u32)pIVar2->stParaAPI[uVar11].high_iir[iVar14] * 0x1000000 + (u32)pIVar2->stParaAPI[uVar11].high_iir[iVar8] + (u32)pIVar2->stParaAPI[uVar11].high_iir[iVar15] * 0x100;
            handle->u32IIRH_All[bVar1] = MVar4;
            pIVar2 = pAVar13->af_stats;
            MVar5 = (u32)pIVar2->stParaAPI[uVar11].low_iir[iVar16] * 0x10000 + (u32)pIVar2->stParaAPI[uVar11].low_iir[iVar14] * 0x1000000 + (u32)pIVar2->stParaAPI[uVar11].low_iir[iVar8] + (u32)pIVar2->stParaAPI[uVar11].low_iir[iVar15] * 0x100;
            handle->u32IIRL_All[bVar1] = MVar5;
            pIVar2 = pAVar13->af_stats;
            MVar3 = (u32)pIVar2->stParaAPI[uVar11].sobel_v[iVar16] * 0x10000 + (u32)pIVar2->stParaAPI[uVar11].sobel_v[iVar14] * 0x1000000 + (u32)pIVar2->stParaAPI[uVar11].sobel_v[iVar8] + (u32)pIVar2->stParaAPI[uVar11].sobel_v[iVar15] * 0x100;
            handle->u32SBLV_All[bVar1] = MVar3;
            pIVar2 = pAVar13->af_stats;
            MVar9 = (u32)pIVar2->stParaAPI[uVar11].sobel_h[iVar16] * 0x10000 + (u32)pIVar2->stParaAPI[uVar11].sobel_h[iVar14] * 0x1000000 + (u32)pIVar2->stParaAPI[uVar11].sobel_h[iVar8] + (u32)pIVar2->stParaAPI[uVar11].sobel_h[iVar15] * 0x100;
            handle->u32SBLH_All[bVar1] = MVar9;
            pIVar2 = pAVar13->af_stats;
            MVar6 = (u32)pIVar2->stParaAPI[uVar11].luma_iir[iVar17 + 2] * 0x10000 + (u32)pIVar2->stParaAPI[uVar11].luma_iir[iVar17 + 3] * 0x1000000 + (u32)pIVar2->stParaAPI[uVar11].luma_iir[iVar17] + (u32)pIVar2->stParaAPI[uVar11].luma_iir[iVar17 + 1] * 0x100;
            handle->u32Luma_All[bVar1] = MVar6;
            pIVar2 = pAVar13->af_stats;
            handle->u32YSat_All[bVar1] = (u32)pIVar2->stParaAPI[uVar11].ysat[iVar17 + 1] * 0x100 + (u32)pIVar2->stParaAPI[uVar11].ysat[iVar17 + 2] * 0x10000 + (u32)pIVar2->stParaAPI[uVar11].ysat[iVar17];
            if (handle->u16DbgLevel & 0x4)
            {
                CamOsPrintf("[%s-%04d] u16HistPos[AF_ACC_DELAY] = %d, index = %d, u32IIRH_All = %04d, u32IIRL_All = %04d, u32SBLV_All = %0d, u32SBLH_All = %04d, u32Luma_All = %04d \n" ,__FUNCTION__,0x18d,handle->u16HistPos[1],bVar1,MVar4,MVar5,MVar3, MVar9,MVar6);
            }
            bVar7 = bVar7 + 1;
        }
        cVar12 = cVar12 + 16;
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

    AF_DBG(0x8, 456,
           "u16HistPos[AF_ACC_DELAY] = %d, u64IIRH = %04llu, u64IIRL = %04llu, u64SBLV = %04llu, u64SBLH = %04llu, u64Luma = %04llu \n",
           handle->u16HistPos[AF_ACC_DELAY], handle->u64IIRH, handle->u64IIRL, handle->u64SBLV, handle->u64SBLH,
           handle->u64Luma);
}

void *AF_Acc_GetAccPtr(cam_af_handle_t *handle, MS_U8 AccFormat, MI_ISP_AF_ACC_SEL_TYPE_e AccSel)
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
                              / (handle->UserSetting.strAccWeight.u8WinNumX * handle->UserSetting.strAccWeight.u8WinNumY);
            if (DiffRatioNum[i] > 99)
                DiffRatioNum[i] = 99;
        }

        AF_DBG(0x10, 747,
               "u16CurPos = %03d, [Diff(%%): Cnt(%%)] 0~9: %02d,%02d; 10~19: %02d,%02d; 20~29: %02d,%02d; 30~39: %02d,%02d; 40~49: %02d,%02d; >50: %02d \n",
               handle->u16CurPos, DiffRatioNum[0], DiffRatioNum[1], DiffRatioNum[2], DiffRatioNum[3], DiffRatioNum[4],
               DiffRatioNum[5], DiffRatioNum[6], DiffRatioNum[7], DiffRatioNum[8], DiffRatioNum[9], DiffRatioNum[10]);
    }

    return ret;
}

MS_U8 AF_CheckScene(cam_af_handle_t *handle)
{
    u16 uVar1;
    bool bVar2;
    bool bVar3;
    bool bVar4;
    bool bVar5;
    MS_U8 MVar6;
    MS_U8 MVar7;
    MS_U8 MVar8;
    MS_U8 MVar9;
    MS_U32 *pMVar10;
    u16 uVar11;
    u32 uVar12;
    MS_U32 MVar13;
    MS_CAM_BOOL MVar14;
    MS_U32 MVar15;
    MS_U32 MVar16;
    cam_af_handle_t *CntTh;
    MI_ISP_AF_ACC_SEL_TYPE_e AccSel;
    MS_U8 MVar17;
    MI_ISP_AF_ACC_SEL_TYPE_e AccSel_00;

    AccSel = (handle->UserSetting).strSceneChange.ePreAfAccSel;
    uVar1 = handle->u16HistPos[2];
    AccSel_00 = (handle->UserSetting).strSceneChange.eFocusAfAccSel;
    uVar11 = handle->u16HistPos[1];
    if (uVar1 < uVar11)
    {
        uVar11 = uVar11 - uVar1;
    }
    else
    {
        uVar11 = uVar1 - uVar11;
    }
    uVar12 = (u32)uVar11;
    if (AccSel == handle->ePreAfAccSel)
    {
        MVar16 = uVar12 * (handle->UserSetting).strSceneChange.u8PreAfAccDiffThSlp + (u32)(handle->UserSetting).strSceneChange.u8PreAfAccDiffThOft;
        if (0x62 < MVar16)
        {
            MVar16 = 99;
        }
        CntTh = (cam_af_handle_t *) (uVar12 * (handle->UserSetting).strSceneChange.u8PreAfAccCntThSlp + (u32)(handle->UserSetting).strSceneChange.u8PreAfAccCntThOft);
        if ((cam_af_handle_t *)0x62 < CntTh)
        {
            CntTh = (cam_af_handle_t *)0x63;
        }
        MVar15 = uVar12 * (handle->UserSetting).strSceneChange.u8PreAeAccDiffThSlp + (u32)(handle->UserSetting).strSceneChange.u8PreAeAccDiffThOft;
        MVar13 = uVar12 * (handle->UserSetting).strSceneChange.u8PreAeAccCntThSlp + (u32)(handle->UserSetting).strSceneChange.u8PreAeAccCntThOft;
        if (0x62 < MVar13)
        {
            MVar13 = 99;
        }
        if (0x62 < MVar15)
        {
            MVar15 = 99;
        }
        MVar6 = AF_Acc_CheckUnstable(handle,handle->u32Luma_All,handle->u32PreAeAcc_All,MVar15,MVar13);
        pMVar10 = AF_Acc_GetAccPtr(handle,0,AccSel);
        MVar7 = AF_Acc_CheckUnstable(handle,pMVar10,handle->u32PreAfAcc_All,MVar16,(MS_U32)CntTh);
    }
    else
    {
        MVar7 = 0;
        MVar6 = 0;
        CntTh = handle;
    }
    AF_Acc_UpdatePreAllValue(handle,(handle->UserSetting).strSceneChange.ePreAfAccSel);
    MVar14 = handle->eFocusAfAccSel;
    if (MVar14 == (handle->UserSetting).strSceneChange.eFocusAfAccSel)
    {
        MVar15 = (MS_U32)(handle->UserSetting).strSceneChange.u8FocusAfAccDiffTh;
        CntTh = (cam_af_handle_t *)(u32)(handle->UserSetting).strSceneChange.u8FocusAfAccCntTh;
        MVar16 = (MS_U32)(handle->UserSetting).strSceneChange.u8FocusAeAccCntTh;
        MVar13 = (MS_U32)(handle->UserSetting).strSceneChange.u8FocusAeAccDiffTh;
        if (0x62 < MVar15)
        {
            MVar15 = 99;
        }
        if ((cam_af_handle_t *)0x62 < CntTh)
        {
            CntTh = (cam_af_handle_t *)0x63;
        }
        if (0x62 < MVar16)
        {
            MVar16 = 99;
        }
        if (0x62 < MVar13)
        {
            MVar13 = 99;
        }
        MVar8 = AF_Acc_CheckUnstable(handle,handle->u32Luma_All,handle->u32FocusAeAcc_All,MVar13,MVar16) ;
        pMVar10 = AF_Acc_GetAccPtr(handle,0,AccSel_00);
        MVar9 = AF_Acc_CheckUnstable(handle,pMVar10,handle->u32FocusAfAcc_All,MVar15,(MS_U32)CntTh);
    }
    else
    {
        MVar9 = 0;
        MVar8 = 0;
    }
    bVar3 = MVar8 == 0;
    bVar4 = MVar6 == 0;
    bVar5 = MVar7 == 0;
    bVar2 = MVar9 == 0;
    if ((bVar3 && (bVar4 && bVar5)) && bVar2)
        MVar14 = MS_FALSE;
    else
        MVar14 = MS_TRUE;
    handle->bCurUnstable = MVar14;
    if ((bVar3 && (bVar4 && bVar5)) && bVar2)
    {
        handle->u8StableCnt = handle->u8StableCnt + 1;
    }
    else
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
    if (handle->bEverUnstable == MS_TRUE)
    {
        if (handle->u8StableCnt == (handle->UserSetting).strSceneChange.u8StableCntTh)
        {
            handle->bEverUnstable = MS_FALSE;
            MVar17 = 1;
        }
        else
        {
            MVar17 = 0;
        }
    }
    else
    {
        MVar17 = 0;
    }
    if ((((handle->u16DbgLevel & 0x80) != 0) && (CamOsPrintf("[%s-%04d] Return = %d \n",__FUNCTION__,0x379,MVar17), (handle->u16DbgLevel & 0x80) != 0)) && (CamOsPrintf("[%s-%04d] bCurUnstable = %d, bEverUnstable = %d, u8StableCnt = %d, u8StableCntTh = %d \n" ,__FUNCTION__,0x37a,handle->bCurUnstable,handle->bEverUnstable, handle->u8StableCnt,(handle->UserSetting).strSceneChange.u8StableCntTh), (handle->u16DbgLevel & 0x80) != 0))
    {
        CamOsPrintf("[%s-%04d] bPreAeAccUnstable = %d, bPreAfAccUnstable = %d, bFocusAeAccUnstable = %d, bFocusAfAccUnstable = %d \n" ,__FUNCTION__,0x37b,MVar6,MVar7,MVar8,MVar9);
    }
    return MVar17;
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
        AF_CLIP((MaxMotorDist - EverMotorDist) * handle->UserSetting.strSearch.u8MinMaxAccRatioPeakThSlp / MaxMotorDist
                    + handle->UserSetting.strSearch.u8MinMaxAccRatioPeakThOft + handle->u8ThByFPS,
                0, 99);

    AF_DBG(0x100, 970,
           "u8MinMaxAccRatio = %d, u8StartMaxAccRatio = %d, u8NowMaxAccRatio = %d, u8NowFakeMaxAccRatio = %d \n",
           handle->u8MinMaxAccRatio, handle->u8StartMaxAccRatio, handle->u8NowMaxAccRatio,
           handle->u8NowFakeMaxAccRatio);
    AF_DBG(0x100, 972, "u32MaxAcc = %d, u32MinAcc = %d, u32StartAcc = %d, NowAcc = %d, u32FakeMaxAcc = %d \n",
           handle->u32MaxAcc, handle->u32MinAcc, handle->u32StartAcc, NowAcc, handle->u32FakeMaxAcc);

    AF_DBG(0x100, 975, "u8MinMaxAccRatioPeakTh = %d \n", handle->u8MinMaxAccRatioPeakTh);
    AF_DBG(0x100, 977,
           "u8MinMaxAccRatioPeakThOft = %d, u8MinMaxAccRatioPeakThSlp = %d, u16EverMinPos = %d, u16EverMaxPos = %d \n",
           handle->UserSetting.strSearch.u8MinMaxAccRatioPeakThOft,
           handle->UserSetting.strSearch.u8MinMaxAccRatioPeakThSlp, handle->u16EverMinPos, handle->u16EverMaxPos);
}

void AF_UpdateUpDownStatus(cam_af_handle_t *handle)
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

    AF_DBG(0x100, 1004, "eAccHillType = %d, u8AccIncCnt = %d, u8AccDecCnt = %d \n", handle->eAccHillType,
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

    AF_DBG(0x200, 1021, "Return = %d \n", ret);
    AF_DBG(0x200, 1022, "Condition 1: u8MinMaxAccRatio = %d, u8MinMaxAccRatioPeakTh = %d \n",
           handle->u8MinMaxAccRatio, handle->u8MinMaxAccRatioPeakTh);
    AF_DBG(0x200, 1024, "Condition 2: u8StartMaxAccRatio = %d, bEverChangeDir = %d \n", handle->u8StartMaxAccRatio,
           handle->bEverChangeDir);
    AF_DBG(0x200, 1026,
           "Condition 3: u8AccDecCnt = %d, u8AccDecCntPeakTh = %d, u8NowFakeMaxAccRatio = %d, u8NowFakeMaxAccRatioPeakTh = %d \n",
           handle->u8AccDecCnt, handle->UserSetting.strSearch.u8AccDecCntPeakTh, handle->u8NowFakeMaxAccRatio,
           handle->UserSetting.strSearch.u8NowFakeMaxAccRatioPeakTh);

    return ret;
}

MS_U8 AF_CheckSearchAllPos(cam_af_handle_t *handle)
{
    MS_U8 ret = 0;

    if ((handle->bEverChangeDir == MS_TRUE) && (handle->bCurPosIsBoundary == MS_TRUE))
    {
        ret = 1;
    }

    AF_DBG(0x400, 1042, "Return = %d \n", ret);
    AF_DBG(0x400, 1043, "Condition 1,2: bEverChangeDir = %d, bCurPosIsBoundary = %d \n", handle->bEverChangeDir,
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

    AF_DBG(0x800, 1063, "Return = %d \n", ret);
    AF_DBG(0x800, 1064, "Condition 0: bEverChangeDir = %d \n", handle->bEverChangeDir);
    AF_DBG(0x800, 1066,
           "Condition 1: u8AccDecCnt = %d, u8AccDecCntWrongDirTh = %d, u8NowFakeMaxAccRatio = %d, u8NowFakeMaxAccRatioWrongDirTh = %d \n",
           handle->u8AccDecCnt, handle->UserSetting.strSearch.u8AccDecCntWrongDirTh, handle->u8NowFakeMaxAccRatio,
           handle->UserSetting.strSearch.u8NowFakeMaxAccRatioWrongDirTh);
    AF_DBG(0x800, 1068, "Condition 2: u16CurPos = %d, s8Dir = %d \n", handle->u16CurPos, handle->s8Dir);

    return ret;
}

void AF_FSM_Search(cam_af_handle_t *handle)
{
    MS_U8 MVar1;
    u16 uVar2;
    int iVar3;
    u32 uVar4;
    u32 uVar5;
    u32 uVar6;
    u32 uVar7;
    u32 uVar8;

    AF_Acc_UpdateLocalOneValue(handle,(handle->UserSetting).strSearchStart.eSearchAccSel);
    AF_CalcAccRatio(handle);
    AF_UpdateUpDownStatus(handle);
    MVar1 = AF_CheckPeakCandidate(handle);
    if (MVar1 == 1)
    {
        handle->bAccPeak = MS_TRUE;
    }
    else
    {
        MVar1 = AF_CheckSearchAllPos(handle);
        if (MVar1 != 1)
        {
            MVar1 = AF_CheckWrongDir(handle);
            if (MVar1 == 1)
            {
                handle->s8Dir = -handle->s8Dir;
                handle->bEverChangeDir = MS_TRUE;
                handle->u32FakeMaxAcc = 0;
            }
            uVar8 = (u32)(handle->UserSetting).strMotor.u16MaxMotorPos;
            uVar2 = (handle->UserSetting).strMotor.u16MinMotorPos;
            uVar6 = (u32)(handle->UserSetting).strMotor.u16MaxMotorStep;
            if (handle->u16Step <= uVar6)
            {
                uVar6 = (u32)handle->u16Step;
            }
            uVar6 = (int)handle->s8Dir * uVar6 + (u32)handle->u16CurPos;
            if ((int)(u32)uVar2 <= (int)uVar6)
            {
                if ((int)uVar8 <= (int)uVar6)
                {
                    uVar6 = uVar8;
                }
                uVar2 = (u16)uVar6;
            }
            handle->u16TarPos = uVar2;
            return;
        }
    }
    handle->eFSMPreState = handle->eFSMState;
    handle->eFSMState = AF_FSM_STATE_FOCUSED;
    uVar4 = (u32)(handle->UserSetting).strMotor.u16MaxMotorStep;
    uVar8 = (u32)handle->u16CurPos;
    uVar6 = handle->u16MaxAccPos - uVar8;
    if ((int)uVar6 < 0)
    {
        uVar6 = -uVar6;
    }
    if (uVar8 < handle->u16MaxAccPos)
    {
        iVar3 = 1;
    }
    else
    {
        iVar3 = -1;
    }
    uVar7 = (u32)(handle->UserSetting).strMotor.u16MaxMotorPos;
    uVar2 = (handle->UserSetting).strMotor.u16MinMotorPos;
    uVar5 = uVar6 & 0xffff;
    if (uVar4 <= (uVar6 & 0xffff))
    {
        uVar5 = uVar4;
    }
    uVar8 = iVar3 * uVar5 + uVar8;
    if ((int)(u32)uVar2 <= (int)uVar8)
    {
        if ((int)uVar7 <= (int)uVar8)
        {
            uVar8 = uVar7;
        }
        uVar2 = (u16)uVar8;
    }
    handle->u16TarPos = uVar2;
}

void AF_FSM_Focused(cam_af_handle_t *handle)
{
    if (handle->u16CurPos != handle->u16MaxAccPos)
    {
        AF_Motor_MoveToTargetPos (handle,handle->u16MaxAccPos,(handle->UserSetting).strMotor.u16MaxMotorStep);
        return;
    }
    if (handle->u8FocusDelayCnt == 0)
    {
        handle->u8FocusDelayCnt = 2;
        AF_Acc_UpdateFocusAllValue(handle,(handle->UserSetting).strSceneChange.eFocusAfAccSel);
        handle->bFirstSearch = MS_FALSE;
        handle->eFSMPreState = handle->eFSMState;
        handle->eFSMState = AF_FSM_STATE_WOBBLING;
    }
    else
    {
        handle->u8FocusDelayCnt = handle->u8FocusDelayCnt + 0xff;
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

void AF_SlowDownStepBy1(cam_af_handle_t *handle, MS_U32 LsSlopeH)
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

void AF_ALGO_Continuous(cam_af_handle_t *handle)
{
    MS_U16 TargetPos;

    if (handle->bCurPosInRange == MS_FALSE)
    {
        AF_DBG(0x40, 1570, "current position is out of range, move to nearest position in range \n");
        TargetPos = AF_CLIP(handle->u16CurPos, handle->UserSetting.strMotor.u16MinMotorPos,
                            handle->UserSetting.strMotor.u16MaxMotorPos);
        AF_Motor_MoveToTargetPos(handle, TargetPos, handle->UserSetting.strMotor.u16MaxMotorStep);
    }
    else if (handle->u16CurPos != handle->u16TarPos)
    {
        AF_DBG(0x40, 1578, "motor has not reach previous target position, move to previous target position again \n");
        AF_Motor_MoveToTargetPos(handle, handle->u16TarPos, handle->UserSetting.strMotor.u16MaxMotorStep);
    }
    else
    {
        AF_Acc_UpdateHistOneValue(handle);

        if (AF_CheckScene(handle) == 1)
        {
            AF_DBG(0x40, 1590, "AF_CheckScene == 1 \n");
            handle->eFSMPreState = handle->eFSMState;
            handle->eFSMState = AF_FSM_STATE_SEARCH_START;
            handle->Info.strQueryInfo.bIsStable = SS_FALSE;
        }

        AF_DBG(0x40, 1648, "eFSMState = %d \n", handle->eFSMState);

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

void AF_ALGO_OneShot(cam_af_handle_t *handle)
{
    if (handle->bReachStartPos == MS_FALSE)
    {
        if (handle->u16CurPos != handle->UserSetting.strMotor.u16MinMotorPos)
        {
            AF_DBG(0x20, 1695, "move to min motor position, u16MinMotorPos = %d, u16CurPos = %d \n",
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
            AF_DBG(0x20, 1712, "move from min motor position to max motor position, u16CurPos = %d \n",
                   handle->u16CurPos);

            AF_Acc_UpdateHistOneValue(handle);
            AF_Acc_UpdateLocalOneValue(handle, handle->UserSetting.strOneShot.eAccSel);

            handle->u16Step = handle->UserSetting.strOneShot.u16MotorStep;
            handle->s8Dir = 1;

            AF_Motor_MoveByDirAndStep(handle);
            return;
        }

        handle->bFinishOneLoop = MS_TRUE;
    }

    if (handle->u16CurPos != handle->u16MaxAccPos)
    {
        AF_DBG(0x20, 1733, "move to max acc position, u16MaxAccPos = %d, u16CurPos = %d \n", handle->u16MaxAccPos,
               handle->u16CurPos);
        AF_Motor_MoveToTargetPos(handle, handle->u16MaxAccPos, handle->UserSetting.strMotor.u16MaxMotorStep);
    }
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
    MI_U8 *pMVar7;
    AfInitParam_t *pAVar9;
    MS_U32 MVar13;
    AfOutput_t *pAVar14;
    MI_U8 *pMVar8;
    int i;

    pAVar9 = handle->AfInitParameter;
    if ((pAVar9->MaxMotorPos != 0) && (pAVar9->MaxMotorStep != 0))
    {
        if ((pAVar9->MinMotorPos <= pAVar9->InitPos) && (pAVar9->InitPos <= pAVar9->MaxMotorPos)) goto LAB_0008ffd8;
    }
    CamOsPrintf("[%s-%04d] Error!! Initial motor parameters got from motor driver are unreasonable. \n" ,__FUNCTION__,0x6ec);
    pAVar9 = handle->AfInitParameter;
    CamOsPrintf("[%s-%04d] InitPos = %d, MinMotorPos = %d, MaxMotorPos = %d, MinMotorStep = %d, MaxMotorStep = %d \n" ,__FUNCTION__,0x6ed,pAVar9->InitPos,pAVar9->MinMotorPos,pAVar9->MaxMotorPos, pAVar9->MinMotorStep,pAVar9->MaxMotorStep);
LAB_0008ffd8:
    handle->AfOutputParameter->Change_Motor = 0;
    handle->AfOutputParameter->FocusPos = handle->AfInitParameter->InitPos;
    handle->AfOutputParameter->Change_WinInfo = 1;
    hal_AF_InitParameters_HWRoiMode(&handle->AfOutputParameter->af_roimode);
    hal_AF_InitParameters_HWWin(handle->AfOutputParameter->af_win);
    hal_AF_InitParameters_HWFilterAttr((ISP_AF_FILTER_ATTR *)&handle->AfOutputParameter->af_filter);
    hal_AF_InitParameters_HWFilterSq(&handle->AfOutputParameter->af_filtersq);
    pAVar14 = handle->AfOutputParameter;
    memcpy(&handle->UserSetting.strHWRoiMode, &pAVar14->af_roimode, sizeof(pAVar14->af_roimode));
    memcpy(&handle->UserSetting.strHWFilterAttr, &pAVar14->af_filter, sizeof(handle->UserSetting.strHWFilterAttr));
    memcpy(&handle->UserSetting.strHWFilterSq, &pAVar14->af_filtersq, sizeof(pAVar14->af_filtersq));
    for (i = 0; i < 16; i++)
    {
        handle->UserSetting.strHWWin.u16Win[i * 4] = pAVar14->af_win[i].stParaAPI.x_start;
        handle->UserSetting.strHWWin.u16Win[i * 4 + 1] = pAVar14->af_win[i].stParaAPI.y_start;
        handle->UserSetting.strHWWin.u16Win[i * 4 + 2] = pAVar14->af_win[i].stParaAPI.x_end;
        handle->UserSetting.strHWWin.u16Win[i * 4 + 3] = pAVar14->af_win[i].stParaAPI.y_end;
    }
    (handle->Info).strQueryInfo.bIsStable = SS_FALSE;
    (handle->UserSetting).strAttr.eState = SS_ISP_STATE_NORMAL;
    (handle->UserSetting).strAttr.eType = SS_OP_TYP_AUTO;
    pAVar9 = handle->AfInitParameter;
    (handle->UserSetting).strAttr.u16ManualMotorPos = (MI_U16)pAVar9->MinMotorPos;
    (handle->UserSetting).strAttr.eAlgo = SS_AF_ALGO_CONTINUOUS;
    (handle->UserSetting).strMotor.u16MinMotorPos = 0x140;
    (handle->UserSetting).strMotor.u16MaxMotorPos = 700;
    (handle->UserSetting).strMotor.u16MinMotorStep = (MI_U16)pAVar9->MinMotorStep;
    (handle->UserSetting).strMotor.u16MaxMotorStep = 0x32;
    (handle->UserSetting).strAccWeight.u8WinNumX = 16;
    (handle->UserSetting).strAccWeight.u8WinNumY = 1;
    (handle->UserSetting).strAccWeight.bEqualWinWgt = SS_TRUE;
    pMVar8 = (handle->UserSetting).strAccWeight.u8WinWgt;
    do
    {
        pMVar7 = pMVar8 + 1;
        *pMVar8 = 0xff;
        pMVar8 = pMVar7;
    } while (&(handle->UserSetting).strAccWeight.bIIRHBlendEn != (MI_ISP_BOOL_e *)pMVar7);
    (handle->UserSetting).strAccWeight.bIIRHBlendEn = SS_FALSE;
    (handle->UserSetting).strAccWeight.u8IIRHWgt_FirstBlendIIRL = 0xff;
    (handle->UserSetting).strAccWeight.u8IIRHWgt_SecondBlendSBLV = 0xff;
    (handle->UserSetting).strAccWeight.u8IIRHWgt_ThirdBlendSBLH = 0xff;
    (handle->UserSetting).strOneShot.eAccSel = SS_AF_ACC_SBLV;
    (handle->UserSetting).strOneShot.u16MotorStep = 10;
    (handle->UserSetting).strSceneChange.ePreAfAccSel = SS_AF_ACC_IIRH;
    (handle->UserSetting).strSceneChange.u8PreAeAccDiffThOft = 20;
    (handle->UserSetting).strSceneChange.u8PreAeAccDiffThSlp = 5;
    (handle->UserSetting).strSceneChange.u8PreAeAccCntThOft = 20;
    (handle->UserSetting).strSceneChange.u8PreAeAccCntThSlp = 0;
    (handle->UserSetting).strSceneChange.u8PreAfAccDiffThOft = 20;
    (handle->UserSetting).strSceneChange.u8PreAfAccDiffThSlp = 20;
    (handle->UserSetting).strSceneChange.u8PreAfAccCntThOft = 20;
    (handle->UserSetting).strSceneChange.u8PreAfAccCntThSlp = 0;
    (handle->UserSetting).strSceneChange.eFocusAfAccSel = SS_AF_ACC_IIRL;
    (handle->UserSetting).strSceneChange.u8FocusAeAccDiffTh = '\n';
    (handle->UserSetting).strSceneChange.u8FocusAeAccCntTh = 20;
    (handle->UserSetting).strSceneChange.u8FocusAfAccDiffTh = '\n';
    (handle->UserSetting).strSceneChange.u8FocusAfAccCntTh = 20;
    (handle->UserSetting).strSceneChange.u8StableCntTh = 15;
    (handle->UserSetting).SpeedRatio = 0x18;
    (handle->UserSetting).Speedstep1_0 = 0xc;
    (handle->UserSetting).Speedstep1_1 = 0x1a;
    (handle->UserSetting).Speedstep1_2 = 0x10;
    (handle->UserSetting).Speedstep1_4 = 0xd;
    (handle->UserSetting).SpeedCtrlMethod = 1;
    (handle->UserSetting).SpeedCtrlStartstep = 2;
    (handle->UserSetting).maxSpeedstep = 0x1a;
    (handle->UserSetting).strSearchStart.u16SearchMotorStep = 10;
    (handle->UserSetting).strSearchStart.u16SearchMotorDirByPosTh = 400;
    (handle->UserSetting).strSearchStart.eSearchAccSel = SS_AF_ACC_SBLV;
    (handle->UserSetting).strSearch.u8MinMaxAccRatioPeakThOft = 1;
    (handle->UserSetting).strSearch.u8MinMaxAccRatioPeakThSlp = 0;
    (handle->UserSetting).strSearch.u8AccDecCntPeakTh = 20;
    (handle->UserSetting).strSearch.u8NowFakeMaxAccRatioPeakTh = 5;
    *(u32 *)&(handle->UserSetting).strSearch.u8AccDecCntWrongDirTh = 0x514;
    (handle->UserSetting).WobblingFlatSlopeTh = 5;
    handle->u8InitialSkipFrames = 30;
    handle->eFSMState = AF_FSM_STATE_SEARCH_START;
    handle->eFSMPreState = AF_FSM_STATE_INIT;
    handle->bFirstSearch = MS_TRUE;
    handle->u16CurFPSx10 = 300;
    handle->u8ThByFPS = 0;
    (handle->strMotorHWLimit).u16MinMotorPos = (MI_U16)pAVar9->MinMotorPos;
    (handle->strMotorHWLimit).u16MaxMotorPos = (MI_U16)pAVar9->MaxMotorPos;
    (handle->strMotorHWLimit).u16MinMotorStep = (MI_U16)pAVar9->MinMotorStep;
    (handle->strMotorHWLimit).u16MaxMotorStep = (MI_U16)pAVar9->MaxMotorStep;
    handle->u16CurPos = (MS_U16)pAVar9->InitPos;
    handle->u16TarPos = (MS_U16)pAVar9->InitPos;
    handle->u16EverMinPos = (MS_U16)pAVar9->MaxMotorPos;
    handle->u16EverMaxPos = (MS_U16)pAVar9->MinMotorPos;
    MVar13 = pAVar9->MinMotorStep;
    handle->s8Dir = 1;
    handle->bCurPosInRange = MS_FALSE;
    handle->bCurPosIsBoundary = MS_FALSE;
    handle->u16Step = (MS_U16)MVar13;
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
    handle->u16StartPos = (MS_U16)handle->AfInitParameter->InitPos;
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
    AF_DBG(0x1, 1980, "fps = %d, CurPos = %d \n", handle->AfInputParameter->fps, handle->AfInputParameter->CurPos);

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

void AF_UpdateOutputParameters(cam_af_handle_t *handle)
{
    int i;

    if (handle->bHWRegChanged)
    {
        handle->AfOutputParameter->Change_WinInfo = 1;
        memcpy(&handle->AfOutputParameter->af_roimode, &handle->UserSetting.strHWRoiMode, sizeof(handle->UserSetting.strHWRoiMode));
        memcpy(&handle->AfOutputParameter->af_filter, &handle->UserSetting.strHWFilterAttr, sizeof(handle->UserSetting.strHWFilterAttr));
        memcpy(&handle->AfOutputParameter->af_filtersq, &handle->UserSetting.strHWFilterSq, sizeof(handle->UserSetting.strHWFilterSq));
        for (i = 0; i < 16; i++)
        {
            handle->AfOutputParameter->af_win[i].u8WindowIndex = i;
            handle->AfOutputParameter->af_win[i].stParaAPI.x_start = handle->UserSetting.strHWWin.u16Win[i * 4];
            handle->AfOutputParameter->af_win[i].stParaAPI.y_start = handle->UserSetting.strHWWin.u16Win[i * 4 + 1];
            handle->AfOutputParameter->af_win[i].stParaAPI.x_end = handle->UserSetting.strHWWin.u16Win[i * 4 + 2];
            handle->AfOutputParameter->af_win[i].stParaAPI.y_end = handle->UserSetting.strHWWin.u16Win[i * 4 + 3];
        }
        handle->bHWRegChanged = MS_FALSE;
    }
    else
        handle->AfOutputParameter->Change_WinInfo = 0;

    handle->AfOutputParameter->Change_Motor = handle->u16TarPos != handle->u16CurPos;
    handle->AfOutputParameter->FocusPos = handle->u16TarPos;
    AF_DBG(0x2, 0x7f2, "Change_Motor = %d, FocusPos = %d, Change_WinInfo = %d \n", handle->AfOutputParameter->Change_Motor, handle->AfOutputParameter->FocusPos, handle->AfOutputParameter->Change_WinInfo);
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

    af_handle->AfInitParameter = init_param;
    af_handle->AfInputParameter = input_param;
    af_handle->AfOutputParameter = output_param;

    AF_InitParameters(af_handle);
    AF_InitFuncPtr(af_handle);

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
