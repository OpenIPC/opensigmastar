#ifndef _DRV_CAM_AF_H_
#define _DRV_CAM_AF_H_

typedef struct DRV_CAM_AF_Handle_s cam_af_handle_t;

#include "isp_3a_if.h"
#include "ispalgo_types.h"
#include "mi_isp_af_datatype.h"
#include "mi_isp_hw_dep_datatype.h"
#include "sgs_isp_general.h"

typedef struct
{
    MI_ISP_AF_QueryInfoType_t strQueryInfo;
} AF_INFO;

typedef struct
{
    CusAFWin_t strHWWin;
    CusAFFilter_t strHWFilterAttr;
    CusAFFilterSq_t strHWFilterSq;
    CusAFBNR_t strHWBNR;
    CusAFYParam_t strHWYParam;
    CusAFSource_e strHWSource;
    CusAFPreFilter_t strHWPreFilter;
    CusAFYMap_t strHWYMap;
    CusAFLdg_t strHWLdg;
    CusAFPeakMode_t strHWPeakMode;
    MI_ISP_AF_AdjustIIIType_t strAdjustIII;
    MI_ISP_AF_FDAEInfoType_t strFDAEInfo;
    MI_ISP_AF_AWBInfoType_t strAWBInfo;
    MI_ISP_AF_BackUpPositionType_t strBackUpPosition;
    MI_ISP_AF_OffsetType_t strOffset;
    MI_ISP_AF_AdjustIIType_t strAdjustII;
    MI_ISP_AF_StartVCMPosType_t strStartVCMPos;
    MI_ISP_AF_StatusType_t strStatus;
    MI_ISP_AF_AFVerInfoType_t strAFVerInfo;
    MI_ISP_AF_FDAFInfoType_t strFDAFInfo;
    MI_ISP_AF_FDAFType_t strFDAF;
    MI_ISP_AF_DetectFlatZoneType_t strDetectFlatZone;
    MI_ISP_AF_AdjustType_t strAdjust;
    MI_ISP_AF_AttrType_t strAttr;
    MI_ISP_AF_MotorType_t strMotor;
    MI_ISP_AF_AccWeightType_t strAccWeight;
    MI_ISP_AF_OneShotType_t strOneShot;
    MI_ISP_AF_SceneChangeType_t strSceneChange;
    MS_U16 SpeedRatio;
    MS_U16 Speedstep1_0;
    MS_U16 Speedstep1_1;
    MS_U16 Speedstep1_2;
    MS_U16 Speedstep1_4;
    MS_U16 SpeedCtrlMethod;
    MS_U16 SpeedCtrlStartstep;
    MS_U16 maxSpeedstep;
    MI_ISP_AF_SearchStartType_t strSearchStart;
    MI_ISP_AF_SearchType_t strSearch;
    MS_U16 WobblingMaxPosFPeriod;
    MS_U16 WobblingFlatSlopeTh;
} AF_USER_SETTING;

typedef MS_S32 (*AF_SET_ADJUST_III)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_AdjustIIIType_t *);

typedef MS_S32 (*AF_GET_ADJUST_III)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_AdjustIIIType_t *);

typedef MS_S32 (*AF_SET_FDAE_INFO)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_FDAEInfoType_t *);

typedef MS_S32 (*AF_GET_FDAE_INFO)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_FDAEInfoType_t *);

typedef MS_S32 (*AF_SET_AWB_INFO)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_AWBInfoType_t *);

typedef MS_S32 (*AF_GET_AWB_INFO)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_AWBInfoType_t *);

typedef MS_S32 (*AF_SET_BACK_UP_POSITION)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_BackUpPositionType_t *);

typedef MS_S32 (*AF_GET_BACK_UP_POSITION)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_BackUpPositionType_t *);

typedef MS_S32 (*AF_SET_OFFSET)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_OffsetType_t *);

typedef MS_S32 (*AF_GET_OFFSET)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_OffsetType_t *);

typedef MS_S32 (*AF_SET_ADJUST_II)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_AdjustIIType_t *);

typedef MS_S32 (*AF_GET_ADJUST_II)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_AdjustIIType_t *);

typedef MS_S32 (*AF_SET_START_VCM_POS)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_StartVCMPosType_t *);

typedef MS_S32 (*AF_GET_START_VCM_POS)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_StartVCMPosType_t *);

typedef MS_S32 (*AF_SET_STATUS)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_StatusType_t *);

typedef MS_S32 (*AF_GET_STATUS)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_StatusType_t *);

typedef MS_S32 (*AF_GET_AF_VER_INFO)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_AFVerInfoType_t *);

typedef MS_S32 (*AF_SET_FDAF_INFO)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_FDAFInfoType_t *);

typedef MS_S32 (*AF_GET_FDAF_INFO)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_FDAFInfoType_t *);

typedef MS_S32 (*AF_SET_FDAF)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_FDAFType_t *);

typedef MS_S32 (*AF_GET_FDAF)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_FDAFType_t *);

typedef MS_S32 (*AF_SET_DETECT_FLAT_ZONE)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_DetectFlatZoneType_t *);

typedef MS_S32 (*AF_GET_DETECT_FLAT_ZONE)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_DetectFlatZoneType_t *);

typedef MS_S32 (*AF_SET_ADJUST)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_AdjustType_t *);

typedef MS_S32 (*AF_GET_ADJUST)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_AdjustType_t *);

typedef MS_S32 (*AF_QUERY_INFO)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_QueryInfoType_t *);

typedef MS_S32 (*AF_TRIGGER)(struct DRV_CAM_AF_Handle_s *);

typedef MS_S32 (*AF_FORCE_TRIGGER)(struct DRV_CAM_AF_Handle_s *, MS_CAM_BOOL *);

typedef MS_S32 (*AF_SET_HW_WIN)(struct DRV_CAM_AF_Handle_s *, CusAFWin_t *);

typedef MS_S32 (*AF_GET_HW_WIN)(struct DRV_CAM_AF_Handle_s *, CusAFWin_t *);

typedef MS_S32 (*AF_SET_HW_FILTER_ATTR)(struct DRV_CAM_AF_Handle_s *, CusAFFilter_t *);

typedef MS_S32 (*AF_GET_HW_FILTER_ATTR)(struct DRV_CAM_AF_Handle_s *, CusAFFilter_t *);

typedef MS_S32 (*AF_SET_HW_FILTER_SQ)(struct DRV_CAM_AF_Handle_s *, CusAFFilterSq_t *);

typedef MS_S32 (*AF_GET_HW_FILTER_SQ)(struct DRV_CAM_AF_Handle_s *, CusAFFilterSq_t *);

typedef MS_S32 (*AF_SET_HWBNR)(struct DRV_CAM_AF_Handle_s *, CusAFBNR_t *);

typedef MS_S32 (*AF_GET_HWBNR)(struct DRV_CAM_AF_Handle_s *, CusAFBNR_t *);

typedef MS_S32 (*AF_SET_HWY_PARAM)(struct DRV_CAM_AF_Handle_s *, CusAFYParam_t *);

typedef MS_S32 (*AF_GET_HWY_PARAM)(struct DRV_CAM_AF_Handle_s *, CusAFYParam_t *);

typedef MS_S32 (*AF_SET_HW_SOURCE)(struct DRV_CAM_AF_Handle_s *, CusAFSource_e *);

typedef MS_S32 (*AF_GET_HW_SOURCE)(struct DRV_CAM_AF_Handle_s *, CusAFSource_e *);

typedef MS_S32 (*AF_SET_HW_PRE_FILTER)(struct DRV_CAM_AF_Handle_s *, CusAFPreFilter_t *);

typedef MS_S32 (*AF_GET_HW_PRE_FILTER)(struct DRV_CAM_AF_Handle_s *, CusAFPreFilter_t *);

typedef MS_S32 (*AF_SET_HWY_MAP)(struct DRV_CAM_AF_Handle_s *, CusAFYMap_t *);

typedef MS_S32 (*AF_GET_HWY_MAP)(struct DRV_CAM_AF_Handle_s *, CusAFYMap_t *);

typedef MS_S32 (*AF_SET_HW_LDG)(struct DRV_CAM_AF_Handle_s *, CusAFLdg_t *);

typedef MS_S32 (*AF_GET_HW_LDG)(struct DRV_CAM_AF_Handle_s *, CusAFLdg_t *);

typedef MS_S32 (*AF_SET_HW_PEAK_MODE)(struct DRV_CAM_AF_Handle_s *, CusAFPeakMode_t *);

typedef MS_S32 (*AF_GET_HW_PEAK_MODE)(struct DRV_CAM_AF_Handle_s *, CusAFPeakMode_t *);

typedef MS_S32 (*AF_SET_ATTR)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_AttrType_t *);

typedef MS_S32 (*AF_GET_ATTR)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_AttrType_t *);

typedef MS_S32 (*AF_SET_MOTOR)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_MotorType_t *);

typedef MS_S32 (*AF_GET_MOTOR)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_MotorType_t *);

typedef MS_S32 (*AF_SET_ACC_WEIGHT)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_AccWeightType_t *);

typedef MS_S32 (*AF_GET_ACC_WEIGHT)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_AccWeightType_t *);

typedef MS_S32 (*AF_SET_ONE_SHOT)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_OneShotType_t *);

typedef MS_S32 (*AF_GET_ONE_SHOT)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_OneShotType_t *);

typedef MS_S32 (*AF_SET_SCENE_CHANGE)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_SceneChangeType_t *);

typedef MS_S32 (*AF_GET_SCENE_CHANGE)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_SceneChangeType_t *);

typedef MS_S32 (*AF_SET_SEARCH_START)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_SearchStartType_t *);

typedef MS_S32 (*AF_GET_SEARCH_START)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_SearchStartType_t *);

typedef MS_S32 (*AF_SET_SEARCH)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_SearchType_t *);

typedef MS_S32 (*AF_GET_SEARCH)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_SearchType_t *);

typedef MS_S32 (*AF_GET_VERSION_INFO)(struct DRV_CAM_AF_Handle_s *, MI_ISP_AF_VerInfoType_t *);

typedef enum
{
    E_AF_FSM_STATE_INIT = 0,
    E_AF_FSM_STATE_MOVE_TO = 1,
    E_AF_FSM_STATE_UNSTABLE_STOP = 2,
    E_AF_FSM_STATE_SEARCH_START = 3,
    E_AF_FSM_STATE_SEARCH = 4,
    E_AF_FSM_STATE_FOCUSED = 5,
    E_AF_FSM_STATE_WOBBLING = 6,
    E_AF_FSM_STATE_CHECK_SCENE = 7,
} AF_FSM_STATE;

typedef enum
{
    E_AF_ACC_NULLHILL = 0,
    E_AF_ACC_DOWNHILL = 1,
    E_AF_ACC_UPHILL = 2,
} AF_ACC_HILL_TYPE;

struct DRV_CAM_AF_Handle_s
{
    AF_SET_ADJUST_III pAF_SetAdjustIII;
    AF_GET_ADJUST_III pAF_GetAdjustIII;
    AF_SET_FDAE_INFO pAF_SetFDAEInfo;
    AF_GET_FDAE_INFO pAF_GetFDAEInfo;
    AF_SET_AWB_INFO pAF_SetAWBInfo;
    AF_GET_AWB_INFO pAF_GetAWBInfo;
    AF_SET_BACK_UP_POSITION pAF_SetBackUpPosition;
    AF_GET_BACK_UP_POSITION pAF_GetBackUpPosition;
    AF_SET_OFFSET pAF_SetOffset;
    AF_GET_OFFSET pAF_GetOffset;
    AF_SET_ADJUST_II pAF_SetAdjustII;
    AF_GET_ADJUST_II pAF_GetAdjustII;
    AF_SET_START_VCM_POS pAF_SetStartVCMPos;
    AF_GET_START_VCM_POS pAF_GetStartVCMPos;
    AF_SET_STATUS pAF_SetStatus;
    AF_GET_STATUS pAF_GetStatus;
    AF_GET_AF_VER_INFO pAF_GetAFVerInfo;
    AF_SET_FDAF_INFO pAF_SetFDAFInfo;
    AF_GET_FDAF_INFO pAF_GetFDAFInfo;
    AF_SET_FDAF pAF_SetFDAF;
    AF_GET_FDAF pAF_GetFDAF;
    AF_SET_DETECT_FLAT_ZONE pAF_SetDetectFlatZone;
    AF_GET_DETECT_FLAT_ZONE pAF_GetDetectFlatZone;
    AF_SET_ADJUST pAF_SetAdjust;
    AF_GET_ADJUST pAF_GetAdjust;
    AF_QUERY_INFO pAF_QueryInfo;
    AF_TRIGGER pAF_Trigger;
    AF_FORCE_TRIGGER pAF_ForceTrigger;
    AF_SET_HW_WIN pAF_SetHWWin;
    AF_GET_HW_WIN pAF_GetHWWin;
    AF_SET_HW_FILTER_ATTR pAF_SetHWFilterAttr;
    AF_GET_HW_FILTER_ATTR pAF_GetHWFilterAttr;
    AF_SET_HW_FILTER_SQ pAF_SetHWFilterSq;
    AF_GET_HW_FILTER_SQ pAF_GetHWFilterSq;
    AF_SET_HWBNR pAF_SetHWBNR;
    AF_GET_HWBNR pAF_GetHWBNR;
    AF_SET_HWY_PARAM pAF_SetHWYParam;
    AF_GET_HWY_PARAM pAF_GetHWYParam;
    AF_SET_HW_SOURCE pAF_SetHWSource;
    AF_GET_HW_SOURCE pAF_GetHWSource;
    AF_SET_HW_PRE_FILTER pAF_SetHWPreFilter;
    AF_GET_HW_PRE_FILTER pAF_GetHWPreFilter;
    AF_SET_HWY_MAP pAF_SetHWYMap;
    AF_GET_HWY_MAP pAF_GetHWYMap;
    AF_SET_HW_LDG pAF_SetHWLdg;
    AF_GET_HW_LDG pAF_GetHWLdg;
    AF_SET_HW_PEAK_MODE pAF_SetHWPeakMode;
    AF_GET_HW_PEAK_MODE pAF_GetHWPeakMode;
    AF_SET_ATTR pAF_SetAttr;
    AF_GET_ATTR pAF_GetAttr;
    AF_SET_MOTOR pAF_SetMotor;
    AF_GET_MOTOR pAF_GetMotor;
    AF_SET_ACC_WEIGHT pAF_SetAccWeight;
    AF_GET_ACC_WEIGHT pAF_GetAccWeight;
    AF_SET_ONE_SHOT pAF_SetOneShot;
    AF_GET_ONE_SHOT pAF_GetOneShot;
    AF_SET_SCENE_CHANGE pAF_SetSceneChange;
    AF_GET_SCENE_CHANGE pAF_GetSceneChange;
    AF_SET_SEARCH_START pAF_SetSearchStart;
    AF_GET_SEARCH_START pAF_GetSearchStart;
    AF_SET_SEARCH pAF_SetSearch;
    AF_GET_SEARCH pAF_GetSearch;
    AF_GET_VERSION_INFO pAF_GetVersionInfo;
    MS_CAM_BOOL bInited;
    MS_U8 u8FaceMode;
    MS_U32 nDev;
    MS_U32 nCh;
    MS_U8 u8InitialSkipFrames;
    MS_CAM_BOOL bFirstSearch;
    AF_FSM_STATE eFSMState;
    AF_FSM_STATE eFSMPreState;
    MS_U16 u16DbgLevel;
    MS_U16 u16CurFPSx10;
    MS_U8 u8ThByFPS;
    MS_CAM_BOOL bForceTrigger;
    MS_U8 u8FirstCheckFDFrameStable;
    MS_U8 u8EverIntoSearchStart;
    MS_U8 u8EverDoAF;
    MS_U8 u8DetectFlatZoneEnable;
    MS_U8 u8DetectDarkPreview;
    MS_U8 u8DetectDarkToBrightCnt;
    MI_ISP_AF_MotorType_t strMotorHWLimit;
    MS_U16 u16CurPos;
    MS_U16 u16TarPos;
    MS_U16 u16HistPos[4];
    MS_U16 u16EverMinPos;
    MS_U16 u16EverMaxPos;
    MS_U16 u16TempPos;
    MS_U16 u16Step;
    MS_U16 u16BackUpFocusPos;
    MS_S8 s8Dir;
    MS_S8 s8FineSearchDir;
    MS_CAM_BOOL bCurPosInRange;
    MS_CAM_BOOL bCurPosIsBoundary;
    MS_CAM_BOOL bEverIsMaxBoundary;
    MS_CAM_BOOL bEverIsMinBoundary;
    MS_U8 u8OverCoarseSearchPeak;
    MS_U32 u32IIRH_All[256];
    MS_U32 u32IIRL_All[256];
    MS_U32 u32SBLV_All[256];
    MS_U32 u32SBLH_All[256];
    MS_U32 u32Luma_All[256];
    MS_U32 u32YSat_All[256];
    MI_ISP_AF_AccSelType_e ePreAfAccSel;
    MS_U32 u32PreAeAcc_All[256];
    MS_U32 u32PreAfAcc_All[256];
    MI_ISP_AF_AccSelType_e eFocusAfAccSel;
    MS_U32 u32FocusAeAcc_All[256];
    MS_U32 u32FocusAfAcc_All[256];
    MS_U64 u64IIRH;
    MS_U64 u64IIRL;
    MS_U64 u64SBLV;
    MS_U64 u64SBLH;
    MS_U64 u64Luma;
    MS_U64 u64LowLuxAcc;
    MS_U32 u32HistIIRH[4];
    MS_U32 u32HistIIRL[4];
    MS_U32 u32HistSBLV[4];
    MS_U32 u32HistSBLH[4];
    MS_U32 u32HistLUMA[4];
    MS_U32 u32HistStep[4];
    MS_U32 u32PeakValue;
    MS_U32 u32NowFVVariation;
    MS_U32 u32PreFVVariation;
    MS_U32 u32PeakFVVariation;
    MS_U32 u32PeakFVVariationPos;
    MI_ISP_AF_AccSelType_e eLocalAfAccSel;
    MS_U32 u32MaxAcc;
    MS_U32 u32MaxAcc1;
    MS_U32 u32MaxAcc2;
    MS_U32 u32MaxAcc3;
    MS_U32 u32FocusLuma;
    MS_U16 u16FocusAWB;
    MS_U16 u16PreAWB;
    MS_U16 u16MaxAccPos;
    MS_U16 u16MaxAccPos_tmp;
    MS_U16 u16FineSearchDown;
    MS_U32 u32MaxPreAcc;
    MS_U16 u16MaxPreAccPos;
    MS_U32 u32MaxPostAcc;
    MS_U16 u16MaxPostAccPos;
    MS_CAM_BOOL bUpdateMaxPostValue;
    MS_U32 u32MinAcc;
    MS_U32 u32FakeMaxAcc;
    MS_CAM_BOOL bEverAccDecrease;
    MS_U32 u32MaxIIRH_SBHV;
    MS_U32 u32FocusFVValue_IIRH;
    MS_U32 u32FocusFVValue_IIRL;
    MS_U32 u32FocusFVValue_SBLV;
    MS_U32 u32FocusFVValue_SBLH;
    MS_U32 u32NowFVValue_IIRH;
    MS_U32 u32NowFVValue_IIRL;
    MS_U32 u32NowFVValue_SBLV;
    MS_U32 u32NowFVValue_SBLH;
    MS_U32 u32MaxFaceFV;
    MS_U32 u32StartFaceArea;
    MS_U16 u16StartMinX;
    MS_U16 u16StartMaxX;
    MS_U16 u16StartMinY;
    MS_U16 u16StartMaxY;
    MS_U32 u32ReTriggerFaceArea;
    MS_U32 u32ReTriggerFlag;
    MS_U32 u32FDReTriggerFaceArea;
    MS_U32 u32FDReTriggerFlag;
    MS_CAM_BOOL bReachStartPos;
    MS_CAM_BOOL bFinishOneLoop;
    MS_CAM_BOOL bCurUnstable;
    MS_CAM_BOOL bEverUnstable;
    MS_U8 u8StableCnt;
    MS_U8 u8CheckMotionCnt;
    MS_U8 u8UnStableCnt;
    MS_S16 IdxSlope[4];
    MS_U8 IdxCorrectDir;
    MS_U8 SpeedSlowdownFlag;
    MS_U8 SpeedSlowdownCnt;
    MS_U8 Speed1Cnt;
    MS_U32 u32StartAcc;
    MS_U16 u16StartPos;
    MS_U8 u8MinMaxAccRatio;
    MS_U8 u8StartMaxAccRatio;
    MS_U8 u8NowMaxAccRatio;
    MS_U8 u8NowFakeMaxAccRatio;
    MS_U8 u8MinMaxAccRatioPeakTh;
    MS_U8 u8CheckDir;
    MS_U8 u8AEStableCnt;
    AF_ACC_HILL_TYPE eAccHillType;
    MS_U8 u8AccIncCnt;
    MS_U8 u8AccDecCnt;
    MS_U8 u8DetectFlatZoneCnt;
    MS_U8 u8EverDetectFlatZone;
    MS_U8 u8ReachBoundaryCnt;
    MS_U8 u8ReachBoundaryCntFlag;
    MS_U8 u8OffsetDown;
    MS_CAM_BOOL bEverChangeDir;
    MS_CAM_BOOL bAccPeak;
    MS_U8 u8FocusDelayCnt;
    MS_U8 ss_state;
    MS_S16 slope;
    MS_U8 wobbingStep;
    MS_U8 WobblingMaxPosFrameCnt;
    MS_U8 WobblingCnt;
    MS_S16 avg8Slope;
    MS_U8 CheckDir;
    AF_USER_SETTING UserSetting;
    AF_INFO Info;
    MI_ISP_AF_VerInfoType_t strAfVerInfo;
    AfInitParam_t *AfInitParameter;
    AfInput_t *AfInputParameter;
    AfOutput_t *AfOutputParameter;
    MS_U8 u8PausedAe; /* the search stopped the auto exposure */
};

typedef struct DRV_CAM_AF_Handle_s cam_af_handle_t;

void DRV_CAM_AF_UpdateInfo(cam_af_handle_t *handle);
MS_S32 DRV_CAM_AF_ForceTrigger(cam_af_handle_t *handle, MS_CAM_BOOL *bEnable);
MS_S32 DRV_CAM_AF_SetHwWin(cam_af_handle_t *handle, CusAFWin_t *strHWWin);
MS_S32 DRV_CAM_AF_GetHwWin(cam_af_handle_t *handle, CusAFWin_t *strHWWin);
MS_S32 DRV_CAM_AF_SetHwFilterAttr(cam_af_handle_t *handle, CusAFFilter_t *strHWFilterAttr);
MS_S32 DRV_CAM_AF_GetHwFilterAttr(cam_af_handle_t *handle, CusAFFilter_t *strHWFilterAttr);
MS_S32 DRV_CAM_AF_SetHwFilterSq(cam_af_handle_t *handle, CusAFFilterSq_t *strHWFilterSq);
MS_S32 DRV_CAM_AF_GetHwFilterSq(cam_af_handle_t *handle, CusAFFilterSq_t *strHWFilterSq);
MS_S32 DRV_CAM_AF_SetHwBnr(cam_af_handle_t *handle, CusAFBNR_t *strHWBNR);
MS_S32 DRV_CAM_AF_GetHwBnr(cam_af_handle_t *handle, CusAFBNR_t *strHWBNR);
MS_S32 DRV_CAM_AF_SetHwYParam(cam_af_handle_t *handle, CusAFYParam_t *strHWYParam);
MS_S32 DRV_CAM_AF_GetHwYParam(cam_af_handle_t *handle, CusAFYParam_t *strHWYParam);
MS_S32 DRV_CAM_AF_SetHwSource(cam_af_handle_t *handle, CusAFSource_e *strHWSource);
MS_S32 DRV_CAM_AF_GetHwSource(cam_af_handle_t *handle, CusAFSource_e *strHWSource);
MS_S32 DRV_CAM_AF_SetHwPreFilter(cam_af_handle_t *handle, CusAFPreFilter_t *strHWPreFilter);
MS_S32 DRV_CAM_AF_GetHwPreFilter(cam_af_handle_t *handle, CusAFPreFilter_t *strHWPreFilter);
MS_S32 DRV_CAM_AF_SetHwYMap(cam_af_handle_t *handle, CusAFYMap_t *strHWYMap);
MS_S32 DRV_CAM_AF_GetHwYMap(cam_af_handle_t *handle, CusAFYMap_t *strHWYMap);
MS_S32 DRV_CAM_AF_SetHwLdg(cam_af_handle_t *handle, CusAFLdg_t *strHWLdg);
MS_S32 DRV_CAM_AF_GetHwLdg(cam_af_handle_t *handle, CusAFLdg_t *strHWLdg);
MS_S32 DRV_CAM_AF_SetHwPeakMode(cam_af_handle_t *handle, CusAFPeakMode_t *strHWPeakMode);
MS_S32 DRV_CAM_AF_GetHwPeakMode(cam_af_handle_t *handle, CusAFPeakMode_t *strHWPeakMode);
MS_S32 DRV_CAM_AF_SetAttr(cam_af_handle_t *handle, MI_ISP_AF_AttrType_t *strAttr);
MS_S32 DRV_CAM_AF_GetAttr(cam_af_handle_t *handle, MI_ISP_AF_AttrType_t *strAttr);
MS_S32 DRV_CAM_AF_SetMotor(cam_af_handle_t *handle, MI_ISP_AF_MotorType_t *strMotor);
MS_S32 DRV_CAM_AF_GetMotor(cam_af_handle_t *handle, MI_ISP_AF_MotorType_t *strMotor);
MS_S32 DRV_CAM_AF_SetAccWeight(cam_af_handle_t *handle, MI_ISP_AF_AccWeightType_t *strAccWeight);
MS_S32 DRV_CAM_AF_GetAccWeight(cam_af_handle_t *handle, MI_ISP_AF_AccWeightType_t *strAccWeight);
MS_S32 DRV_CAM_AF_SetOneShot(cam_af_handle_t *handle, MI_ISP_AF_OneShotType_t *strOneShot);
MS_S32 DRV_CAM_AF_GetOneShot(cam_af_handle_t *handle, MI_ISP_AF_OneShotType_t *strOneShot);
MS_S32 DRV_CAM_AF_SetSceneChange(cam_af_handle_t *handle, MI_ISP_AF_SceneChangeType_t *strSceneChange);
MS_S32 DRV_CAM_AF_GetSceneChange(cam_af_handle_t *handle, MI_ISP_AF_SceneChangeType_t *strSceneChange);
MS_S32 DRV_CAM_AF_SetSearchStart(cam_af_handle_t *handle, MI_ISP_AF_SearchStartType_t *strSearchStart);
MS_S32 DRV_CAM_AF_GetSearchStart(cam_af_handle_t *handle, MI_ISP_AF_SearchStartType_t *strSearchStart);
MS_S32 DRV_CAM_AF_SetSearch(cam_af_handle_t *handle, MI_ISP_AF_SearchType_t *strSearch);
MS_S32 DRV_CAM_AF_GetSearch(cam_af_handle_t *handle, MI_ISP_AF_SearchType_t *strSearch);
MS_S32 DRV_CAM_AF_GetVersionInfo(cam_af_handle_t *handle, MI_ISP_AF_VerInfoType_t *strAfVerInfo);
void DRV_CAM_AF_MotorMoveByDirAndStep(cam_af_handle_t *handle);
void DRV_CAM_AF_MotorMoveToTargetPos(cam_af_handle_t *handle, MS_U16 TargetPos, MS_U16 MaxMotorStep);
void DRV_CAM_AF_MotorUpdateStatus(cam_af_handle_t *handle);
void DRV_CAM_AF_MotorUpdateHistPos(cam_af_handle_t *handle);
void DRV_CAM_AF_MotorUpdateEverPos(cam_af_handle_t *handle);
void DRV_CAM_AF_MotorResetEverPos(cam_af_handle_t *handle);
void DRV_CAM_AF_AccUpdateAllValue(cam_af_handle_t *handle);
void DRV_CAM_AF_AccUpdateOneValue(cam_af_handle_t *handle);
void *DRV_CAM_AF_AccGetAccPtr(cam_af_handle_t *handle, MS_U8 AccFormat, MI_ISP_AF_AccSelType_e AccSel);
void DRV_CAM_AF_AccUpdatePreAllValue(cam_af_handle_t *handle, MI_ISP_AF_AccSelType_e AccSel);
void DRV_CAM_AF_AccResetPreAllValue(cam_af_handle_t *handle);
void DRV_CAM_AF_AccUpdateFocusAllValue(cam_af_handle_t *handle, MI_ISP_AF_AccSelType_e AccSel);
void DRV_CAM_AF_AccResetFocusAllValue(cam_af_handle_t *handle);
void DRV_CAM_AF_AccUpdateHistOneValue(cam_af_handle_t *handle);
void DRV_CAM_AF_AccResetHistOneValue(cam_af_handle_t *handle);
void DRV_CAM_AF_AccUpdateLocalOneValue(cam_af_handle_t *handle, MI_ISP_AF_AccSelType_e AccSel);
void DRV_CAM_AF_AccResetLocalOneValue(cam_af_handle_t *handle);
MS_U8 DRV_CAM_AF_AccCheckUnstable(cam_af_handle_t *handle, MS_U32 *ACC, MS_U32 *PreAcc, MS_U32 DiffTh, MS_U32 CntTh, MS_U32 FocusAFAE);
MS_U8 DRV_CAM_AF_CheckScene(cam_af_handle_t *handle);
void DRV_CAM_AF_FSMSearchStart(cam_af_handle_t *handle);
void DRV_CAM_AF_CalcAccRatio(cam_af_handle_t *handle);
void DRV_CAM_AF_UpdateUpDownStatus(cam_af_handle_t *handle);
MS_U8 DRV_CAM_AF_CheckPeakCandidate(cam_af_handle_t *handle);
MS_U8 DRV_CAM_AF_CheckSearchAllPos(cam_af_handle_t *handle);
MS_U8 DRV_CAM_AF_CheckWrongDir(cam_af_handle_t *handle);
void DRV_CAM_AF_FSMSearch(cam_af_handle_t *handle);
void DRV_CAM_AF_FSMFocused(cam_af_handle_t *handle);
MS_U32 DRV_CAM_AF_LibBigRatio(MS_U32 x, MS_U32 n, MS_U32 m);
void DRV_CAM_AF_Calc4ptSlope(cam_af_handle_t *handle);
void DRV_CAM_AF_SlowDownStepBy1(cam_af_handle_t *handle, MS_U32 LsSlopeH);
void DRV_CAM_AF_Step1Check(cam_af_handle_t *handle);
void DRV_CAM_AF_StepSpeedCtrl(cam_af_handle_t *handle);
void DRV_CAM_AF_FSMWobbling(cam_af_handle_t *handle);
void DRV_CAM_AF_WobbingReturnPeak(cam_af_handle_t *handle);
void DRV_CAM_AF_WobbingMoveBySlope(cam_af_handle_t *handle);
void DRV_CAM_AF_WobbingMoveByMaxAcc(cam_af_handle_t *handle);
void DRV_CAM_AF_FSMCheckAFaccState(cam_af_handle_t *handle);
void DRV_CAM_AF_AlgoContinuous(cam_af_handle_t *handle);
void DRV_CAM_AF_AlgoOneShot(cam_af_handle_t *handle);
MS_S32 DRV_CAM_AF_QueryInfo(cam_af_handle_t *handle, MI_ISP_AF_QueryInfoType_t *strQueryInfo);
MS_S32 DRV_CAM_AF_Trigger(cam_af_handle_t *handle);
void DRV_CAM_AF_InitParameters(cam_af_handle_t *handle);
void DRV_CAM_AF_InitFuncPtr(cam_af_handle_t *handle);
void DRV_CAM_AF_UpdateInputParameters(cam_af_handle_t *handle);
void DRV_CAM_AF_UpdateOutputParameters(cam_af_handle_t *handle);
MS_S32 DRV_CAM_AF_SetAdjustIII(cam_af_handle_t *handle, MI_ISP_AF_AdjustIIIType_t *strAdjustIII);
MS_S32 DRV_CAM_AF_GetAdjustIII(cam_af_handle_t *handle, MI_ISP_AF_AdjustIIIType_t *strAdjustIII);
MS_S32 DRV_CAM_AF_SetFDAEInfo(cam_af_handle_t *handle, MI_ISP_AF_FDAEInfoType_t *strFDAEInfo);
MS_S32 DRV_CAM_AF_GetFDAEInfo(cam_af_handle_t *handle, MI_ISP_AF_FDAEInfoType_t *strFDAEInfo);
MS_S32 DRV_CAM_AF_SetAwbInfo(cam_af_handle_t *handle, MI_ISP_AF_AWBInfoType_t *strAWBInfo);
MS_S32 DRV_CAM_AF_GetAwbInfo(cam_af_handle_t *handle, MI_ISP_AF_AWBInfoType_t *strAWBInfo);
MS_S32 DRV_CAM_AF_SetBackUpPosition(cam_af_handle_t *handle, MI_ISP_AF_BackUpPositionType_t *strBackUpPosition);
MS_S32 DRV_CAM_AF_GetBackUpPosition(cam_af_handle_t *handle, MI_ISP_AF_BackUpPositionType_t *strBackUpPosition);
MS_S32 DRV_CAM_AF_SetOffset(cam_af_handle_t *handle, MI_ISP_AF_OffsetType_t *strOffset);
MS_S32 DRV_CAM_AF_GetOffset(cam_af_handle_t *handle, MI_ISP_AF_OffsetType_t *strOffset);
MS_S32 DRV_CAM_AF_SetAdjustII(cam_af_handle_t *handle, MI_ISP_AF_AdjustIIType_t *strAdjustII);
MS_S32 DRV_CAM_AF_GetAdjustII(cam_af_handle_t *handle, MI_ISP_AF_AdjustIIType_t *strAdjustII);
MS_S32 DRV_CAM_AF_SetStartVCMPos(cam_af_handle_t *handle, MI_ISP_AF_StartVCMPosType_t *strStartVCMPos);
MS_S32 DRV_CAM_AF_GetStartVCMPos(cam_af_handle_t *handle, MI_ISP_AF_StartVCMPosType_t *strStartVCMPos);
MS_S32 DRV_CAM_AF_SetStatus(cam_af_handle_t *handle, MI_ISP_AF_StatusType_t *strStatus);
MS_S32 DRV_CAM_AF_GetStatus(cam_af_handle_t *handle, MI_ISP_AF_StatusType_t *strStatus);
MS_S32 DRV_CAM_AF_SetFDAFInfo(cam_af_handle_t *handle, MI_ISP_AF_FDAFInfoType_t *strFDAFInfo);
MS_S32 DRV_CAM_AF_GetFDAFInfo(cam_af_handle_t *handle, MI_ISP_AF_FDAFInfoType_t *strFDAFInfo);
MS_S32 DRV_CAM_AF_SetFDAF(cam_af_handle_t *handle, MI_ISP_AF_FDAFType_t *strFDAF);
MS_S32 DRV_CAM_AF_GetFDAF(cam_af_handle_t *handle, MI_ISP_AF_FDAFType_t *strFDAF);
MS_S32 DRV_CAM_AF_SetDetectFlatZone(cam_af_handle_t *handle, MI_ISP_AF_DetectFlatZoneType_t *strDetectFlatZone);
MS_S32 DRV_CAM_AF_GetDetectFlatZone(cam_af_handle_t *handle, MI_ISP_AF_DetectFlatZoneType_t *strDetectFlatZone);
MS_S32 DRV_CAM_AF_SetAdjust(cam_af_handle_t *handle, MI_ISP_AF_AdjustType_t *strAdjust);
MS_S32 DRV_CAM_AF_GetAdjust(cam_af_handle_t *handle, MI_ISP_AF_AdjustType_t *strAdjust);
MS_S32 DRV_CAM_AF_GetAfVerInfo(cam_af_handle_t *handle, MI_ISP_AF_AFVerInfoType_t *strAFVerInfo);
void DRV_CAM_AF_MotorMoveToDefaultTargetPos(cam_af_handle_t *handle, MS_U16 TargetPos, MS_U16 MaxMotorStep);
MS_U8 DRV_CAM_AF_CheckFDXMove(cam_af_handle_t *handle);
MS_U8 DRV_CAM_AF_CheckFDYMove(cam_af_handle_t *handle);
void DRV_CAM_AF_CheckFDFaceNoFaceSwitch(cam_af_handle_t *handle);
MS_U8 DRV_CAM_AF_CheckSceneWaitFDStable(cam_af_handle_t *handle);
void DRV_CAM_AF_CheckSceneWaitLegacyStable(cam_af_handle_t *handle);
MS_U8 DRV_CAM_AF_CheckFDScene(cam_af_handle_t *handle);

#endif
