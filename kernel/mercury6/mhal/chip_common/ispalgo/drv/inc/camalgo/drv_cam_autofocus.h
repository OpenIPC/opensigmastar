#ifndef _CHIP_COMMON_ISPALGO_DRV_INC_CAMALGO_DRV_CAM_AUTOFOCUS_H_
#define _CHIP_COMMON_ISPALGO_DRV_INC_CAMALGO_DRV_CAM_AUTOFOCUS_H_

#include "../../../hal/mercury6/inc/camalgo/iq_apiset.h"
#include "../../../hal/mercury6/pub/mi_isp_iq_datatype.h"
#include "../../common/ispalgo_types.h"
#include "../../pub/isp_3a_if.h"
#include "../../pub/mi_isp_3a_datatype.h"

struct __cam_af_handle_t;

typedef struct
{
    MI_ISP_AF_HW_ROI_MODE_TYPE_t strHWRoiMode;
    MI_ISP_AF_HW_WIN_TYPE_t strHWWin;
    MI_ISP_AF_HW_FILTER_ATTR_TYPE_t strHWFilterAttr;
    MI_ISP_AF_HW_FILTERSQ_TYPE_t strHWFilterSq;
    MI_ISP_AF_HW_YPARAM_TYPE_t strHWYParam;
    MI_ISP_AF_HW_SOURCE_TYPE_e strHWSource;
    MI_ISP_AF_HW_PREFILTER_TYPE_t strHWPreFilter;
    MI_ISP_AF_HW_YMAP_TYPE_t strHWYMap;
    MI_ISP_AF_HW_LDG_TYPE_t strHWLdg;
    MI_ISP_AF_ATTR_TYPE_t strAttr;
    MI_ISP_AF_MOTOR_TYPE_t strMotor;
    MI_ISP_AF_ACC_WEIGHT_TYPE_t strAccWeight;
    MI_ISP_AF_ONESHOT_TYPE_t strOneShot;
    MI_ISP_AF_SCENE_CHANGE_TYPE_t strSceneChange;
    MS_U16 SpeedRatio;
    MS_U16 Speedstep1_0;
    MS_U16 Speedstep1_1;
    MS_U16 Speedstep1_2;
    MS_U16 Speedstep1_4;
    MS_U16 SpeedCtrlMethod;
    MS_U16 SpeedCtrlStartstep;
    MS_U16 maxSpeedstep;
    MI_ISP_AF_SEARCH_START_TYPE_t strSearchStart;
    MI_ISP_AF_SEARCH_TYPE_t strSearch;
    MS_U16 WobblingMaxPosFPeriod;
    MS_U16 WobblingFlatSlopeTh;
} AF_USER_SETTING;

typedef struct
{
    MI_ISP_AF_QUERY_INFO_TYPE_t strQueryInfo;
} AF_INFO;

typedef MS_S32 (*AF_QueryInfo)(struct __cam_af_handle_t *, MI_ISP_AF_QUERY_INFO_TYPE_t *);

typedef MS_S32 (*AF_Trigger)(struct __cam_af_handle_t *);

typedef MS_S32 (*AF_ForceTrigger)(struct __cam_af_handle_t *, MS_CAM_BOOL *);

typedef MS_S32 (*AF_SetHWRoiMode)(struct __cam_af_handle_t *, MI_ISP_AF_HW_ROI_MODE_TYPE_t *);

typedef MS_S32 (*AF_GetHWRoiMode)(struct __cam_af_handle_t *, MI_ISP_AF_HW_ROI_MODE_TYPE_t *);

typedef MS_S32 (*AF_SetHWWin)(struct __cam_af_handle_t *, MI_ISP_AF_HW_WIN_TYPE_t *);

typedef MS_S32 (*AF_GetHWWin)(struct __cam_af_handle_t *, MI_ISP_AF_HW_WIN_TYPE_t *);

typedef MS_S32 (*AF_SetHWFilterAttr)(struct __cam_af_handle_t *, MI_ISP_AF_HW_FILTER_ATTR_TYPE_t *);

typedef MS_S32 (*AF_GetHWFilterAttr)(struct __cam_af_handle_t *, MI_ISP_AF_HW_FILTER_ATTR_TYPE_t *);

typedef MS_S32 (*AF_SetHWFilterSq)(struct __cam_af_handle_t *, MI_ISP_AF_HW_FILTERSQ_TYPE_t *);

typedef MS_S32 (*AF_GetHWFilterSq)(struct __cam_af_handle_t *, MI_ISP_AF_HW_FILTERSQ_TYPE_t *);

typedef MS_S32 (*AF_SetHWYParam)(struct __cam_af_handle_t *, MI_ISP_AF_HW_YPARAM_TYPE_t *);

typedef MS_S32 (*AF_GetHWYParam)(struct __cam_af_handle_t *, MI_ISP_AF_HW_YPARAM_TYPE_t *);

typedef MS_S32 (*AF_SetHWSource)(struct __cam_af_handle_t *, MI_ISP_AF_HW_SOURCE_TYPE_e *);

typedef MS_S32 (*AF_GetHWSource)(struct __cam_af_handle_t *, MI_ISP_AF_HW_SOURCE_TYPE_e *);

typedef MS_S32 (*AF_SetHWPreFilter)(struct __cam_af_handle_t *, MI_ISP_AF_HW_PREFILTER_TYPE_t *);

typedef MS_S32 (*AF_GetHWPreFilter)(struct __cam_af_handle_t *, MI_ISP_AF_HW_PREFILTER_TYPE_t *);

typedef MS_S32 (*AF_SetHWYMap)(struct __cam_af_handle_t *, MI_ISP_AF_HW_YMAP_TYPE_t *);

typedef MS_S32 (*AF_GetHWYMap)(struct __cam_af_handle_t *, MI_ISP_AF_HW_YMAP_TYPE_t *);

typedef MS_S32 (*AF_SetHWLdg)(struct __cam_af_handle_t *, MI_ISP_AF_HW_LDG_TYPE_t *);

typedef MS_S32 (*AF_GetHWLdg)(struct __cam_af_handle_t *, MI_ISP_AF_HW_LDG_TYPE_t *);

typedef MS_S32 (*AF_SetAttr)(struct __cam_af_handle_t *, MI_ISP_AF_ATTR_TYPE_t *);

typedef MS_S32 (*AF_GetAttr)(struct __cam_af_handle_t *, MI_ISP_AF_ATTR_TYPE_t *);

typedef MS_S32 (*AF_SetMotor)(struct __cam_af_handle_t *, MI_ISP_AF_MOTOR_TYPE_t *);

typedef MS_S32 (*AF_GetMotor)(struct __cam_af_handle_t *, MI_ISP_AF_MOTOR_TYPE_t *);

typedef MS_S32 (*AF_SetAccWeight)(struct __cam_af_handle_t *, MI_ISP_AF_ACC_WEIGHT_TYPE_t *);

typedef MS_S32 (*AF_GetAccWeight)(struct __cam_af_handle_t *, MI_ISP_AF_ACC_WEIGHT_TYPE_t *);

typedef MS_S32 (*AF_SetOneShot)(struct __cam_af_handle_t *, MI_ISP_AF_ONESHOT_TYPE_t *);

typedef MS_S32 (*AF_GetOneShot)(struct __cam_af_handle_t *, MI_ISP_AF_ONESHOT_TYPE_t *);

typedef MS_S32 (*AF_SetSceneChange)(struct __cam_af_handle_t *, MI_ISP_AF_SCENE_CHANGE_TYPE_t *);

typedef MS_S32 (*AF_GetSceneChange)(struct __cam_af_handle_t *, MI_ISP_AF_SCENE_CHANGE_TYPE_t *);

typedef MS_S32 (*AF_SetSearchStart)(struct __cam_af_handle_t *, MI_ISP_AF_SEARCH_START_TYPE_t *);

typedef MS_S32 (*AF_GetSearchStart)(struct __cam_af_handle_t *, MI_ISP_AF_SEARCH_START_TYPE_t *);

typedef MS_S32 (*AF_SetSearch)(struct __cam_af_handle_t *, MI_ISP_AF_SEARCH_TYPE_t *);

typedef MS_S32 (*AF_GetSearch)(struct __cam_af_handle_t *, MI_ISP_AF_SEARCH_TYPE_t *);

typedef enum
{
    AF_FSM_STATE_INIT = 0,
    AF_FSM_STATE_MOVE_TO = 1,
    AF_FSM_STATE_UNSTABLE_STOP = 2,
    AF_FSM_STATE_SEARCH_START = 3,
    AF_FSM_STATE_SEARCH = 4,
    AF_FSM_STATE_FOCUSED = 5,
    AF_FSM_STATE_WOBBLING = 6,
    AF_FSM_STATE_CHECK_SCENE = 7,
} AF_FSM_STATE;

typedef enum
{
    AF_ACC_NULLHILL = 0,
    AF_ACC_DOWNHILL = 1,
    AF_ACC_UPHILL = 2,
} AF_ACC_HILL_TYPE;

struct __cam_af_handle_t
{
    AF_QueryInfo pAF_QueryInfo;
    AF_Trigger pAF_Trigger;
    AF_ForceTrigger pAF_ForceTrigger;
    AF_SetHWRoiMode pAF_SetHWRoiMode;
    AF_GetHWRoiMode pAF_GetHWRoiMode;
    AF_SetHWWin pAF_SetHWWin;
    AF_GetHWWin pAF_GetHWWin;
    AF_SetHWFilterAttr pAF_SetHWFilterAttr;
    AF_GetHWFilterAttr pAF_GetHWFilterAttr;
    AF_SetHWFilterSq pAF_SetHWFilterSq;
    AF_GetHWFilterSq pAF_GetHWFilterSq;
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
    MS_U8 u8InitialSkipFrames;
    MS_CAM_BOOL bFirstSearch;
    AF_FSM_STATE eFSMState;
    AF_FSM_STATE eFSMPreState;
    MS_U16 u16DbgLevel;
    MS_U16 u16CurFPSx10;
    MS_U8 u8ThByFPS;
    MI_ISP_AF_MOTOR_TYPE_t strMotorHWLimit;
    MS_U16 u16CurPos;
    MS_U16 u16TarPos;
    MS_U16 u16HistPos[4];
    MS_U16 u16EverMinPos;
    MS_U16 u16EverMaxPos;
    MS_U16 u16TempPos;
    MS_U16 u16Step;
    MS_S8 s8Dir;
    MS_CAM_BOOL bCurPosInRange;
    MS_CAM_BOOL bCurPosIsBoundary;
    MS_U32 u32IIRH_All[256];
    MS_U32 u32IIRL_All[256];
    MS_U32 u32SBLV_All[256];
    MS_U32 u32SBLH_All[256];
    MS_U32 u32Luma_All[256];
    MS_U32 u32YSat_All[256];
    MI_ISP_AF_ACC_SEL_TYPE_e ePreAfAccSel;
    MS_U32 u32PreAeAcc_All[256];
    MS_U32 u32PreAfAcc_All[256];
    MI_ISP_AF_ACC_SEL_TYPE_e eFocusAfAccSel;
    MS_U32 u32FocusAeAcc_All[256];
    MS_U32 u32FocusAfAcc_All[256];
    MS_U64 u64IIRH;
    MS_U64 u64IIRL;
    MS_U64 u64SBLV;
    MS_U64 u64SBLH;
    MS_U64 u64Luma;
    MS_U32 u32HistIIRH[4];
    MS_U32 u32HistIIRL[4];
    MS_U32 u32HistSBLV[4];
    MS_U32 u32HistSBLH[4];
    MI_ISP_AF_ACC_SEL_TYPE_e eLocalAfAccSel;
    MS_U32 u32MaxAcc;
    MS_U16 u16MaxAccPos;
    MS_U32 u32MaxPreAcc;
    MS_U16 u16MaxPreAccPos;
    MS_U32 u32MaxPostAcc;
    MS_U16 u16MaxPostAccPos;
    MS_CAM_BOOL bUpdateMaxPostValue;
    MS_U32 u32MinAcc;
    MS_U32 u32FakeMaxAcc;
    MS_CAM_BOOL bEverAccDecrease;
    MS_CAM_BOOL bReachStartPos;
    MS_CAM_BOOL bFinishOneLoop;
    MS_CAM_BOOL bCurUnstable;
    MS_CAM_BOOL bEverUnstable;
    MS_U8 u8StableCnt;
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
    AF_ACC_HILL_TYPE eAccHillType;
    MS_U8 u8AccIncCnt;
    MS_U8 u8AccDecCnt;
    MS_CAM_BOOL bEverChangeDir;
    MS_CAM_BOOL bAccPeak;
    MS_U8 u8FocusDelayCnt;
    MS_U8 ss_state;
    MS_S16 slope;
    MS_U8 wobbingStep;
    MS_U8 WobblingMaxPosFrameCnt;
    MS_U8 WobblingCnt;
    MS_S16 avg8Slope;
    MS_U32 nDev;
    MS_U32 nCh;
    AF_USER_SETTING UserSetting;
    AF_INFO Info;
    AfInitParam_t *AfInitParameter;
    AfInput_t *AfInputParameter;
    AfOutput_t *AfOutputParameter;
};

typedef struct __cam_af_handle_t cam_af_handle_t;

#endif
