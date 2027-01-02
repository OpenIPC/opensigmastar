#ifndef _DRV_CAM_AUTOFOCUS_H_
#define _DRV_CAM_AUTOFOCUS_H_

#include "isp_3a_if.h"
#include "mi_isp_af_datatype.h"
#include "sigma_isp_general.h"

struct __cam_af_handle_t;

typedef struct
{
    MI_ISP_AF_QueryInfoType_t strQueryInfo;
} AF_INFO;

typedef struct
{
    MI_ISP_AF_HwWinType_t strHWWin;
    MI_ISP_AF_HwFilterAttrType_t strHWFilterAttr;
    MI_ISP_AF_HwFilterSqType_t strHWFilterSq;
    MI_ISP_AF_HwBnrType_t strHWBNR;
    MI_ISP_AF_HwYParamType_t strHWYParam;
    MI_ISP_AF_HwSourceType_e strHWSource;
    MI_ISP_AF_HwPrefilterType_t strHWPreFilter;
    MI_ISP_AF_HwYMapType_t strHWYMap;
    MI_ISP_AF_HwLdgType_t strHWLdg;
    MI_ISP_AF_HwPeakModeType_t strHWPeakMode;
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

typedef MS_S32 (*AF_SetAdjustIII)(struct __cam_af_handle_t *, MI_ISP_AF_AdjustIIIType_t *);

typedef MS_S32 (*AF_GetAdjustIII)(struct __cam_af_handle_t *, MI_ISP_AF_AdjustIIIType_t *);

typedef MS_S32 (*AF_SetFDAEInfo)(struct __cam_af_handle_t *, MI_ISP_AF_FDAEInfoType_t *);

typedef MS_S32 (*AF_GetFDAEInfo)(struct __cam_af_handle_t *, MI_ISP_AF_FDAEInfoType_t *);

typedef MS_S32 (*AF_SetAWBInfo)(struct __cam_af_handle_t *, MI_ISP_AF_AWBInfoType_t *);

typedef MS_S32 (*AF_GetAWBInfo)(struct __cam_af_handle_t *, MI_ISP_AF_AWBInfoType_t *);

typedef MS_S32 (*AF_SetBackUpPosition)(struct __cam_af_handle_t *, MI_ISP_AF_BackUpPositionType_t *);

typedef MS_S32 (*AF_GetBackUpPosition)(struct __cam_af_handle_t *, MI_ISP_AF_BackUpPositionType_t *);

typedef MS_S32 (*AF_SetOffset)(struct __cam_af_handle_t *, MI_ISP_AF_OffsetType_t *);

typedef MS_S32 (*AF_GetOffset)(struct __cam_af_handle_t *, MI_ISP_AF_OffsetType_t *);

typedef MS_S32 (*AF_SetAdjustII)(struct __cam_af_handle_t *, MI_ISP_AF_AdjustIIType_t *);

typedef MS_S32 (*AF_GetAdjustII)(struct __cam_af_handle_t *, MI_ISP_AF_AdjustIIType_t *);

typedef MS_S32 (*AF_SetStartVCMPos)(struct __cam_af_handle_t *, MI_ISP_AF_StartVCMPosType_t *);

typedef MS_S32 (*AF_GetStartVCMPos)(struct __cam_af_handle_t *, MI_ISP_AF_StartVCMPosType_t *);

typedef MS_S32 (*AF_SetStatus)(struct __cam_af_handle_t *, MI_ISP_AF_StatusType_t *);

typedef MS_S32 (*AF_GetStatus)(struct __cam_af_handle_t *, MI_ISP_AF_StatusType_t *);

typedef MS_S32 (*AF_GetAFVerInfo)(struct __cam_af_handle_t *, MI_ISP_AF_AFVerInfoType_t *);

typedef MS_S32 (*AF_SetFDAFInfo)(struct __cam_af_handle_t *, MI_ISP_AF_FDAFInfoType_t *);

typedef MS_S32 (*AF_GetFDAFInfo)(struct __cam_af_handle_t *, MI_ISP_AF_FDAFInfoType_t *);

typedef MS_S32 (*AF_SetFDAF)(struct __cam_af_handle_t *, MI_ISP_AF_FDAFType_t *);

typedef MS_S32 (*AF_GetFDAF)(struct __cam_af_handle_t *, MI_ISP_AF_FDAFType_t *);

typedef MS_S32 (*AF_SetDetectFlatZone)(struct __cam_af_handle_t *, MI_ISP_AF_DetectFlatZoneType_t *);

typedef MS_S32 (*AF_GetDetectFlatZone)(struct __cam_af_handle_t *, MI_ISP_AF_DetectFlatZoneType_t *);

typedef MS_S32 (*AF_SetAdjust)(struct __cam_af_handle_t *, MI_ISP_AF_AdjustType_t *);

typedef MS_S32 (*AF_GetAdjust)(struct __cam_af_handle_t *, MI_ISP_AF_AdjustType_t *);

typedef MS_S32 (*AF_QueryInfo)(struct __cam_af_handle_t *, MI_ISP_AF_QueryInfoType_t *);

typedef MS_S32 (*AF_Trigger)(struct __cam_af_handle_t *);

typedef MS_S32 (*AF_ForceTrigger)(struct __cam_af_handle_t *, MS_CAM_BOOL *);

typedef MS_S32 (*AF_SetHWWin)(struct __cam_af_handle_t *, MI_ISP_AF_HwWinType_t *);

typedef MS_S32 (*AF_GetHWWin)(struct __cam_af_handle_t *, MI_ISP_AF_HwWinType_t *);

typedef MS_S32 (*AF_SetHWFilterAttr)(struct __cam_af_handle_t *, MI_ISP_AF_HwFilterAttrType_t *);

typedef MS_S32 (*AF_GetHWFilterAttr)(struct __cam_af_handle_t *, MI_ISP_AF_HwFilterAttrType_t *);

typedef MS_S32 (*AF_SetHWFilterSq)(struct __cam_af_handle_t *, MI_ISP_AF_HwFilterSqType_t *);

typedef MS_S32 (*AF_GetHWFilterSq)(struct __cam_af_handle_t *, MI_ISP_AF_HwFilterSqType_t *);

typedef MS_S32 (*AF_SetHWBNR)(struct __cam_af_handle_t *, MI_ISP_AF_HwBnrType_t *);

typedef MS_S32 (*AF_GetHWBNR)(struct __cam_af_handle_t *, MI_ISP_AF_HwBnrType_t *);

typedef MS_S32 (*AF_SetHWYParam)(struct __cam_af_handle_t *, MI_ISP_AF_HwYParamType_t *);

typedef MS_S32 (*AF_GetHWYParam)(struct __cam_af_handle_t *, MI_ISP_AF_HwYParamType_t *);

typedef MS_S32 (*AF_SetHWSource)(struct __cam_af_handle_t *, MI_ISP_AF_HwSourceType_e *);

typedef MS_S32 (*AF_GetHWSource)(struct __cam_af_handle_t *, MI_ISP_AF_HwSourceType_e *);

typedef MS_S32 (*AF_SetHWPreFilter)(struct __cam_af_handle_t *, MI_ISP_AF_HwPrefilterType_t *);

typedef MS_S32 (*AF_GetHWPreFilter)(struct __cam_af_handle_t *, MI_ISP_AF_HwPrefilterType_t *);

typedef MS_S32 (*AF_SetHWYMap)(struct __cam_af_handle_t *, MI_ISP_AF_HwYMapType_t *);

typedef MS_S32 (*AF_GetHWYMap)(struct __cam_af_handle_t *, MI_ISP_AF_HwYMapType_t *);

typedef MS_S32 (*AF_SetHWLdg)(struct __cam_af_handle_t *, MI_ISP_AF_HwLdgType_t *);

typedef MS_S32 (*AF_GetHWLdg)(struct __cam_af_handle_t *, MI_ISP_AF_HwLdgType_t *);

typedef MS_S32 (*AF_SetHWPeakMode)(struct __cam_af_handle_t *, MI_ISP_AF_HwPeakModeType_t *);

typedef MS_S32 (*AF_GetHWPeakMode)(struct __cam_af_handle_t *, MI_ISP_AF_HwPeakModeType_t *);

typedef MS_S32 (*AF_SetAttr)(struct __cam_af_handle_t *, MI_ISP_AF_AttrType_t *);

typedef MS_S32 (*AF_GetAttr)(struct __cam_af_handle_t *, MI_ISP_AF_AttrType_t *);

typedef MS_S32 (*AF_SetMotor)(struct __cam_af_handle_t *, MI_ISP_AF_MotorType_t *);

typedef MS_S32 (*AF_GetMotor)(struct __cam_af_handle_t *, MI_ISP_AF_MotorType_t *);

typedef MS_S32 (*AF_SetAccWeight)(struct __cam_af_handle_t *, MI_ISP_AF_AccWeightType_t *);

typedef MS_S32 (*AF_GetAccWeight)(struct __cam_af_handle_t *, MI_ISP_AF_AccWeightType_t *);

typedef MS_S32 (*AF_SetOneShot)(struct __cam_af_handle_t *, MI_ISP_AF_OneShotType_t *);

typedef MS_S32 (*AF_GetOneShot)(struct __cam_af_handle_t *, MI_ISP_AF_OneShotType_t *);

typedef MS_S32 (*AF_SetSceneChange)(struct __cam_af_handle_t *, MI_ISP_AF_SceneChangeType_t *);

typedef MS_S32 (*AF_GetSceneChange)(struct __cam_af_handle_t *, MI_ISP_AF_SceneChangeType_t *);

typedef MS_S32 (*AF_SetSearchStart)(struct __cam_af_handle_t *, MI_ISP_AF_SearchStartType_t *);

typedef MS_S32 (*AF_GetSearchStart)(struct __cam_af_handle_t *, MI_ISP_AF_SearchStartType_t *);

typedef MS_S32 (*AF_SetSearch)(struct __cam_af_handle_t *, MI_ISP_AF_SearchType_t *);

typedef MS_S32 (*AF_GetSearch)(struct __cam_af_handle_t *, MI_ISP_AF_SearchType_t *);

typedef MS_S32 (*AF_GetVersionInfo)(struct __cam_af_handle_t *, MI_ISP_AF_VerInfoType_t *);

typedef enum
{
    AF_FSM_STATE_INIT,
    AF_FSM_STATE_MOVE_TO,
    AF_FSM_STATE_UNSTABLE_STOP,
    AF_FSM_STATE_SEARCH_START,
    AF_FSM_STATE_SEARCH,
    AF_FSM_STATE_FOCUSED,
    AF_FSM_STATE_WOBBLING,
    AF_FSM_STATE_CHECK_SCENE,
} AF_FSM_STATE;

typedef enum
{
    AF_ACC_NULLHILL,
    AF_ACC_DOWNHILL,
    AF_ACC_UPHILL,
} AF_ACC_HILL_TYPE;

typedef struct __cam_af_handle_t
{
    AF_SetAdjustIII pAF_SetAdjustIII;
    AF_GetAdjustIII pAF_GetAdjustIII;
    AF_SetFDAEInfo pAF_SetFDAEInfo;
    AF_GetFDAEInfo pAF_GetFDAEInfo;
    AF_SetAWBInfo pAF_SetAWBInfo;
    AF_GetAWBInfo pAF_GetAWBInfo;
    AF_SetBackUpPosition pAF_SetBackUpPosition;
    AF_GetBackUpPosition pAF_GetBackUpPosition;
    AF_SetOffset pAF_SetOffset;
    AF_GetOffset pAF_GetOffset;
    AF_SetAdjustII pAF_SetAdjustII;
    AF_GetAdjustII pAF_GetAdjustII;
    AF_SetStartVCMPos pAF_SetStartVCMPos;
    AF_GetStartVCMPos pAF_GetStartVCMPos;
    AF_SetStatus pAF_SetStatus;
    AF_GetStatus pAF_GetStatus;
    AF_GetAFVerInfo pAF_GetAFVerInfo;
    AF_SetFDAFInfo pAF_SetFDAFInfo;
    AF_GetFDAFInfo pAF_GetFDAFInfo;
    AF_SetFDAF pAF_SetFDAF;
    AF_GetFDAF pAF_GetFDAF;
    AF_SetDetectFlatZone pAF_SetDetectFlatZone;
    AF_GetDetectFlatZone pAF_GetDetectFlatZone;
    AF_SetAdjust pAF_SetAdjust;
    AF_GetAdjust pAF_GetAdjust;
    AF_QueryInfo pAF_QueryInfo;
    AF_Trigger pAF_Trigger;
    AF_ForceTrigger pAF_ForceTrigger;
    AF_SetHWWin pAF_SetHWWin;
    AF_GetHWWin pAF_GetHWWin;
    AF_SetHWFilterAttr pAF_SetHWFilterAttr;
    AF_GetHWFilterAttr pAF_GetHWFilterAttr;
    AF_SetHWFilterSq pAF_SetHWFilterSq;
    AF_GetHWFilterSq pAF_GetHWFilterSq;
    AF_SetHWBNR pAF_SetHWBNR;
    AF_GetHWBNR pAF_GetHWBNR;
    AF_SetHWYParam pAF_SetHWYParam;
    AF_GetHWYParam pAF_GetHWYParam;
    AF_SetHWSource pAF_SetHWSource;
    AF_GetHWSource pAF_GetHWSource;
    AF_SetHWPreFilter pAF_SetHWPreFilter;
    AF_GetHWPreFilter pAF_GetHWPreFilter;
    AF_SetHWYMap pAF_SetHWYMap;
    AF_GetHWYMap pAF_GetHWYMap;
    AF_SetHWLdg pAF_SetHWLdg;
    AF_GetHWLdg pAF_GetHWLdg;
    AF_SetHWPeakMode pAF_SetHWPeakMode;
    AF_GetHWPeakMode pAF_GetHWPeakMode;
    AF_SetAttr pAF_SetAttr;
    AF_GetAttr pAF_GetAttr;
    AF_SetMotor pAF_SetMotor;
    AF_GetMotor pAF_GetMotor;
    AF_SetAccWeight pAF_SetAccWeight;
    AF_GetAccWeight pAF_GetAccWeight;
    AF_SetOneShot pAF_SetOneShot;
    AF_GetOneShot pAF_GetOneShot;
    AF_SetSceneChange pAF_SetSceneChange;
    AF_GetSceneChange pAF_GetSceneChange;
    AF_SetSearchStart pAF_SetSearchStart;
    AF_GetSearchStart pAF_GetSearchStart;
    AF_SetSearch pAF_SetSearch;
    AF_GetSearch pAF_GetSearch;
    AF_GetVersionInfo pAF_GetVersionInfo;
    MS_CAM_BOOL bInited;
    MS_U8 u8FaceMode;
    MS_U8 u8FaceToNoFaceCnt;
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
    MS_U64 u64IIRH_All_1[256];
    MS_U64 u64IIRH_All_2[256];
    MS_U32 u32IIRL_All[256];
    MS_U64 u64IIRL_All_1[256];
    MS_U64 u64IIRL_All_2[256];
    MS_U32 u32SBLV_All[256];
    MS_U64 u64SBLV_All_1[256];
    MS_U64 u64SBLV_All_2[256];
    MS_U32 u32SBLH_All[256];
    MS_U64 u64SBLH_All_1[256];
    MS_U64 u64SBLH_All_2[256];
    MS_U32 u32Luma_All[256];
    MS_U64 u64Luma_All_1[256];
    MS_U64 u64Luma_All_2[256];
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
    MS_U32 nDev;
    MS_U32 nCh;
    AF_USER_SETTING UserSetting;
    AF_INFO Info;
    MI_ISP_AF_VerInfoType_t strAfVerInfo;
    AfInitParam_t *AfInitParameter;
    AfInput_t *AfInputParameter;
    AfOutput_t *AfOutputParameter;
} cam_af_handle_t;

#endif
