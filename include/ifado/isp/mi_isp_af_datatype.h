#ifndef _MI_ISP_AF_DATATYPE_H_
#define _MI_ISP_AF_DATATYPE_H_

#include "mi_common.h"

#define MI_ISP_AF_WIN_CNT 256
#define AF_HW_WIN_NUM 16
#define AF_FILTER_SQ_TBL_X_NUM 12
#define AF_FILTER_SQ_TBL_Y_NUM 13
#define AF_BNR_LUMA_DIST_NUM 11
#define AF_BNR_LUMA_GAIN_NUM 12
#define AF_BNR_WEIGHT_Y_NUM 32
#define AF_YMAP_X_NUM 8
#define AF_YMAP_Y_NUM 9
#define AF_LDG_LUT_NUM 6

typedef enum
{
    E_SS_AF_FALSE,
    E_SS_AF_TRUE,
    E_SS_AF_BOOL_MAX,
} MI_ISP_AF_Bool_e;

typedef enum
{
    E_SS_AF_OP_TYP_AUTO,
    E_SS_AF_OP_TYP_MANUAL,
    E_SS_AF_OP_TYP_MODE_MAX,
} MI_ISP_AF_OpType_e;

typedef enum
{
    E_SS_AF_STATE_NORMAL,
    E_SS_AF_STATE_PAUSE,
    E_SS_AF_STATE_MAX,
} MI_ISP_AF_SmStateType_e;

typedef struct MI_ISP_AF_QueryInfoType_s
{
    MI_ISP_AF_Bool_e bIsStable;
    MI_U16 u16CurMotorPos;
} MI_ISP_AF_QueryInfoType_t;

typedef enum
{
    E_SS_AF_ALGO_ONESHOT,
    E_SS_AF_ALGO_CONTINUOUS,
} MI_ISP_AF_AlgoType_e;

typedef enum
{
    E_SS_AF_ACC_IIRH,
    E_SS_AF_ACC_IIRL,
    E_SS_AF_ACC_SBLV,
    E_SS_AF_ACC_SBLH,
    E_SS_AF_ACC_LUMA,
    E_SS_AF_ACC_MAX = 0xffffffff,
} MI_ISP_AF_AccSelType_e;

typedef struct MI_ISP_AF_AdjustIIIType_s
{
    MI_ISP_AF_AccSelType_e eFDAccSel;
    MI_ISP_AF_AccSelType_e eNoFDAccSel;
    MI_ISP_AF_AccSelType_e eSearchLowLuxAccSel;
    MI_U16 u16BlendLowLuxFilterTh;
    MI_U16 u16ProtectTh_Low;
    MI_U16 u16ProtectTh_High;
    MI_U16 u16StableAWBTh;
    MI_U8 u8CompensationRatio;
    MI_U8 u8SearchParamScaleUp;
    MI_U8 u8LocalBlurDetectAfThUp;
    MI_U8 u8LocalStableAfTh;
    MI_U8 u8LocalStableAeTh;
    MI_U8 u8FaceToNoFaceCntTh;
} MI_ISP_AF_AdjustIIIType_t;

typedef struct MI_ISP_AF_FDAEInfoType_s
{
    MI_U8 u8IsStable;
} MI_ISP_AF_FDAEInfoType_t;

typedef struct MI_ISP_AF_AWBInfoType_s
{
    MI_U16 u16CurAWBCT;
} MI_ISP_AF_AWBInfoType_t;

typedef struct MI_ISP_AF_BackUpPositionType_s
{
    MI_ISP_AF_Bool_e bEnable;
    MI_U8 u8Step;
} MI_ISP_AF_BackUpPositionType_t;

typedef enum
{
    E_SS_AF_POS_MIN,
    E_SS_AF_POS_MAX,
    E_SS_AF_POS_CUSTOMIZE,
} MI_ISP_AF_StartVCMPosModeType_e;

typedef struct MI_ISP_AF_OffsetType_s
{
    MI_ISP_AF_Bool_e bEnable;
    MI_S16 s16Offset;
} MI_ISP_AF_OffsetType_t;

typedef struct MI_ISP_AF_AdjustIIType_s
{
    MI_U16 u16VariationTh;
    MI_U16 u16FocusAfAccCntTh_ByGain[16];
    MI_U16 u16FocusAfAccDiffTh_ByGain[16];
    MI_U8 u8DetectFlatTh;
    MI_U8 u8FlatStep;
    MI_U8 u8AddStep;
    MI_U8 u8DecStep;
    MI_U8 u8LocalMotionAfTh;
    MI_U8 u8LocalMotionAeTh;
    MI_U8 u8LocalBlurDetectAfTh;
    MI_U8 u8LocalBlurDetectAeTh;
    MI_U8 u8AvoidAccJumpTh;
    MI_U8 u8AvoidFlatTh;
} MI_ISP_AF_AdjustIIType_t;

typedef struct MI_ISP_AF_StartVCMPosType_s
{
    MI_ISP_AF_StartVCMPosModeType_e eMode;
    MI_U16 u16Pos;
} MI_ISP_AF_StartVCMPosType_t;

typedef struct MI_ISP_AF_StatusType_s
{
    MI_U32 u32FocusArea;
    MI_U32 u32FaceArea;
    MI_U32 u32PreFaceArea;
    MI_U32 u32FocusFaceFV;
    MI_U32 u32FaceFV;
    MI_U32 u32PreFaceFV;
    MI_U32 u32FocusFaceLuma;
    MI_U32 u32FaceLuma;
    MI_U32 u32PreFaceLuma;
    MI_U32 u32IIRL_Max;
    MI_U32 u32IIRH_Max;
    MI_U32 u32SBLV_Max;
    MI_U32 u32SBLH_Max;
    MI_U16 u16DetectMotion1;
    MI_U16 u16DetectMotion2;
    MI_U16 u16DetectMotion3;
    MI_U16 u16FDAFTrigger;
    MI_U16 u16FDAFUnStableCnt;
    MI_U16 u16FDAFReTrigger;
    MI_U16 u16PointX;
    MI_U16 u16PointY;
    MI_U16 u16FDAE_MinX;
    MI_U16 u16FDAE_MinY;
    MI_U16 u16FDAE_MaxX;
    MI_U16 u16FDAE_MaxY;
    MI_U8 u8FirstSearchPeakDone;
    MI_U8 u8NoFaceToFace;
    MI_U8 u8NoFaceToFaceMoveInAdvance;
    MI_U8 u8StopUpDatePosition;
    MI_U8 u8FVDetectMotion;
    MI_U8 u8UpdateFDCoor;
    MI_U8 u8UpdateLegacyCoor;
    MI_U8 u8FaceMaybe;
} MI_ISP_AF_StatusType_t;

typedef struct MI_ISP_AF_AFVerInfoType_s
{
    MI_U32 u32Release_date;
    MI_U32 u32ReportID;
    MI_U8 u8TestVer;
    MI_U8 u8Major;
    MI_U8 u8Minor;
    MI_U8 u8Reserve;
} MI_ISP_AF_AFVerInfoType_t;

typedef struct MI_ISP_AF_FDAFInfoType_s
{
    MI_U16 u16MinX;
    MI_U16 u16MinY;
    MI_U16 u16MaxX;
    MI_U16 u16MaxY;
    MI_U16 u16PreMinX;
    MI_U16 u16PreMinY;
    MI_U16 u16PreMaxX;
    MI_U16 u16PreMaxY;
    MI_U8 u8WinWgt[256];
    MI_U8 u8FDStableCntTh;
    MI_U8 u8FaceDetection;
} MI_ISP_AF_FDAFInfoType_t;

typedef struct MI_ISP_AF_FDAFType_s
{
    MI_ISP_AF_Bool_e bEnable;
    MI_U16 u16LegacyAF[4];
    MI_U16 u16FDStableArea[4];
    MI_U8 u8FDSensitivity;
    MI_U8 u8FDYSensitivity;
    MI_U8 u8FDReTriggerSensitivity;
    MI_U8 u8FDStableCntTh;
    MI_U8 u8FDAreaStableTh;
    MI_U8 u8FDAccStableTh;
    MI_U8 u8FDYStableTh;
    MI_U8 u8FDCoorXInStableTh;
    MI_U8 u8FDCoorYInStableTh;
    MI_U8 u8FDCoorXOutStableTh;
    MI_U8 u8FDCoorYOutStableTh;
    MI_U8 u8PreFDAccStableTh;
    MI_U8 u8PreFDMotionStableTh;
    MI_U8 u8PreFDYStableTh;
    MI_U8 u8PreFDAreaDetectMotion;
    MI_U8 u8PreFDCoorDetectMotion;
} MI_ISP_AF_FDAFType_t;

typedef struct MI_ISP_AF_DetectFlatZoneType_s
{
    MI_ISP_AF_Bool_e bEnable;
    MI_U16 u16Th;
    MI_U16 u16MotorPos;
} MI_ISP_AF_DetectFlatZoneType_t;

typedef struct MI_ISP_AF_AdjustType_s
{
    MI_U16 u16AFTable[5];
    MI_U16 u16SearchMotorStep_ADJ[5];
    MI_U16 u16FocusAfAccCntTh_ADJ[5];
    MI_U16 u16FocusAfAccDiffTh_ADJ[5];
    MI_U8 u8CheckMotionCnt;
    MI_U8 u8MotionAeAccDiffTh;
    MI_U8 u8MotionAeAccCntTh;
    MI_U8 u8MotionAfAccDiffTh;
    MI_U8 u8MotionAfAccCntTh;
    MI_U8 u8TriggerWinWgt[256];
    MI_U8 u8UnStableCntTh;
    MI_U8 u8AEStableCntTh;
    MI_U8 u8AfAccDelay;
} MI_ISP_AF_AdjustType_t;

typedef struct MI_ISP_AF_AttrType_s
{
    MI_ISP_AF_SmStateType_e eState;
    MI_ISP_AF_OpType_e eType;
    MI_U16 u16ManualMotorPos;
    MI_ISP_AF_AlgoType_e eAlgo;
} MI_ISP_AF_AttrType_t;

typedef struct MI_ISP_AF_MotorType_s
{
    MI_U16 u16MinMotorPos;
    MI_U16 u16MaxMotorPos;
    MI_U16 u16MinMotorStep;
    MI_U16 u16MaxMotorStep;
} MI_ISP_AF_MotorType_t;

typedef struct MI_ISP_AF_AccWeightType_s
{
    MI_U8 u8WinNumX;
    MI_U8 u8WinNumY;
    MI_ISP_AF_Bool_e bEqualWinWgt;
    MI_U8 u8WinWgt[256];
    MI_ISP_AF_Bool_e bIIRHBlendEn;
    MI_U8 u8IIRHWgt_FirstBlendIIRL;
    MI_U8 u8IIRHWgt_SecondBlendSBLV;
    MI_U8 u8IIRHWgt_ThirdBlendSBLH;
} MI_ISP_AF_AccWeightType_t;

typedef struct MI_ISP_AF_OneShotType_s
{
    MI_ISP_AF_AccSelType_e eAccSel;
    MI_U16 u16MotorStep;
} MI_ISP_AF_OneShotType_t;

typedef struct MI_ISP_AF_SceneChangeType_s
{
    MI_ISP_AF_AccSelType_e ePreAfAccSel;
    MI_U8 u8PreAeAccDiffThOft;
    MI_U8 u8PreAeAccDiffThSlp;
    MI_U8 u8PreAeAccCntThOft;
    MI_U8 u8PreAeAccCntThSlp;
    MI_U8 u8PreAfAccDiffThOft;
    MI_U8 u8PreAfAccDiffThSlp;
    MI_U8 u8PreAfAccCntThOft;
    MI_U8 u8PreAfAccCntThSlp;
    MI_ISP_AF_AccSelType_e eFocusAfAccSel;
    MI_U8 u8FocusAeAccDiffTh;
    MI_U8 u8FocusAeAccCntTh;
    MI_U8 u8FocusAfAccDiffTh;
    MI_U8 u8FocusAfAccCntTh;
    MI_U8 u8StableCntTh;
} MI_ISP_AF_SceneChangeType_t;

typedef struct MI_ISP_AF_SearchStartType_s
{
    MI_U16 u16SearchMotorStep;
    MI_U16 u16SearchMotorDirByPosTh;
    MI_ISP_AF_AccSelType_e eSearchAccSel;
} MI_ISP_AF_SearchStartType_t;

typedef struct MI_ISP_AF_SearchType_s
{
    MI_U8 u8MinMaxAccRatioPeakThOft;
    MI_U8 u8MinMaxAccRatioPeakThSlp;
    MI_U8 u8AccDecCntPeakTh;
    MI_U8 u8NowFakeMaxAccRatioPeakTh;
    MI_U8 u8AccDecCntWrongDirTh;
    MI_U8 u8NowFakeMaxAccRatioWrongDirTh;
} MI_ISP_AF_SearchType_t;

typedef enum
{
    E_IQ_AF_ROI_MODE_NORMAL,
    E_IQ_AF_ROI_MODE_MATRIX,
} MI_ISP_AF_HwRoiModeType_e;

typedef struct MI_ISP_AF_WinType_s
{
    MI_U32 u16StartX;
    MI_U32 u16StartY;
    MI_U32 u16EndX;
    MI_U32 u16EndY;
} MI_ISP_AF_WinType_t;

typedef struct MI_ISP_AF_HwWinType_s
{
    MI_ISP_AF_HwRoiModeType_e eMode;
    MI_U32 u32VerticalBlockNumber;
    MI_ISP_AF_WinType_t stParaAPI[AF_HW_WIN_NUM];
} MI_ISP_AF_HwWinType_t;

typedef struct MI_ISP_AF_HwFilterAttrType_s
{
    MI_U16 u16IIR1_a0;
    MI_U16 u16IIR1_a1;
    MI_U16 u16IIR1_a2;
    MI_U16 u16IIR1_b1;
    MI_U16 u16IIR1_b2;
    MI_U16 u16IIR1_1st_low_clip;
    MI_U16 u16IIR1_1st_high_clip;
    MI_U16 u16IIR1_2nd_low_clip;
    MI_U16 u16IIR1_2nd_high_clip;
    MI_U16 u16IIR2_a0;
    MI_U16 u16IIR2_a1;
    MI_U16 u16IIR2_a2;
    MI_U16 u16IIR2_b1;
    MI_U16 u16IIR2_b2;
    MI_U16 u16IIR2_1st_low_clip;
    MI_U16 u16IIR2_1st_high_clip;
    MI_U16 u16IIR2_2nd_low_clip;
    MI_U16 u16IIR2_2nd_high_clip;
    MI_U16 u16IIR1_e1_en;
    MI_U16 u16IIR1_e1_a0;
    MI_U16 u16IIR1_e1_a1;
    MI_U16 u16IIR1_e1_a2;
    MI_U16 u16IIR1_e1_b1;
    MI_U16 u16IIR1_e1_b2;
    MI_U16 u16IIR1_e2_en;
    MI_U16 u16IIR1_e2_a0;
    MI_U16 u16IIR1_e2_a1;
    MI_U16 u16IIR1_e2_a2;
    MI_U16 u16IIR1_e2_b1;
    MI_U16 u16IIR1_e2_b2;
    MI_U16 u16IIR2_e1_en;
    MI_U16 u16IIR2_e1_a0;
    MI_U16 u16IIR2_e1_a1;
    MI_U16 u16IIR2_e1_a2;
    MI_U16 u16IIR2_e1_b1;
    MI_U16 u16IIR2_e1_b2;
    MI_U16 u16IIR2_e2_en;
    MI_U16 u16IIR2_e2_a0;
    MI_U16 u16IIR2_e2_a1;
    MI_U16 u16IIR2_e2_a2;
    MI_U16 u16IIR2_e2_b1;
    MI_U16 u16IIR2_e2_b2;
} MI_ISP_AF_HwFilterAttrType_t;

typedef struct MI_ISP_AF_HwFilterSqType_s
{
    MI_U8 bSobelYSatEn;
    MI_U16 u16SobelYThd;
    MI_U8 bIIRSquareAccEn;
    MI_U8 bSobelSquareAccEn;
    MI_U16 u16IIR1Thd;
    MI_U16 u16IIR2Thd;
    MI_U16 u16SobelHThd;
    MI_U16 u16SobelVThd;
    MI_U8 u8AFTbl1X[AF_FILTER_SQ_TBL_X_NUM];
    MI_U16 u16AFTbl1Y[AF_FILTER_SQ_TBL_Y_NUM];
    MI_U8 u8AFTbl2X[AF_FILTER_SQ_TBL_X_NUM];
    MI_U16 u16AFTbl2Y[AF_FILTER_SQ_TBL_Y_NUM];
} MI_ISP_AF_HwFilterSqType_t;

typedef struct MI_ISP_AF_HwBnrType_s
{
    MI_U8 u8BnrEn;
    MI_U8 u8FilterStr;
} MI_ISP_AF_HwBnrType_t;

typedef struct MI_ISP_AF_HwYParamType_s
{
    MI_U8 u8R;
    MI_U8 u8G;
    MI_U8 u8B;
} MI_ISP_AF_HwYParamType_t;

typedef enum
{
    E_IQ_AF_SOURCE_BF_3DNR_AF_HDR,
    E_IQ_AF_SOURCE_FROM_SE_OBC_BF_HDR = 2,
    E_IQ_AF_SOURCE_FROM_SE_WBG_BF_HDR,
    E_IQ_AF_SOURCE_FROM_ALSC_AF_HDR,
    E_IQ_AF_SOURCE_FROM_WBG_AF_HDR,
    E_IQ_AF_SOURCE_FROM_LE_OBC_BF_HDR,
    E_IQ_AF_SOURCE_FROM_LE_WBG_BF_HDR,
} MI_ISP_AF_HwSourceType_e;

typedef struct MI_ISP_AF_HwPrefilterType_s
{
    MI_U8 u8IIR1En;
    MI_U8 u8IIR1Cor;
    MI_U8 u8IIR1Hor;
    MI_U8 u8IIR1Vert;
    MI_U8 u8IIR1Cent;
    MI_U8 u8IIR1Div;
    MI_U8 u8IIR2En;
    MI_U8 u8IIR2Cor;
    MI_U8 u8IIR2Hor;
    MI_U8 u8IIR2Vert;
    MI_U8 u8IIR2Cent;
    MI_U8 u8IIR2Div;
} MI_ISP_AF_HwPrefilterType_t;

typedef struct MI_ISP_AF_HwYMapType_s
{
    MI_U8 u8YMapEn;
    MI_U8 u8YMapLumaSource;
    MI_U8 u8YMapX[AF_YMAP_X_NUM];
    MI_U16 u16YMapY[AF_YMAP_Y_NUM];
    MI_U8 u8LumaSrc;
} MI_ISP_AF_HwYMapType_t;

typedef struct MI_ISP_AF_HwLdgType_s
{
    MI_U8 u8IIR1En;
    MI_U8 u8IIR2En;
    MI_U8 u8FIRHEn;
    MI_U8 u8FIRVEn;
    MI_U16 u16IIRCurveX[AF_LDG_LUT_NUM];
    MI_U8 u8IIRCurveY[AF_LDG_LUT_NUM];
    MI_U16 u16FIRCurveX[AF_LDG_LUT_NUM];
    MI_U8 u8FIRCurveY[AF_LDG_LUT_NUM];
} MI_ISP_AF_HwLdgType_t;

typedef struct MI_ISP_AF_HwPeakModeType_s
{
    MI_U8 u8IIR1En;
    MI_U8 u8IIR2En;
    MI_U8 u8SubSample;
    MI_U8 u8Overlap;
} MI_ISP_AF_HwPeakModeType_t;

typedef struct MI_ISP_AF_VerInfoType_s
{
    MI_U32 u32ReleaseDate;
    MI_U32 u32ReportID;
    MI_U8 u8Major;
    MI_U8 u8Minor;
    MI_U8 u8TestVer;
    MI_U8 u8Reserve;
} MI_ISP_AF_VerInfoType_t;

#endif
