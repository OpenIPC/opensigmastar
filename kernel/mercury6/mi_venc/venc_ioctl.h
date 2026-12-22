#ifndef _VENC_IOCTL_H_
#define _VENC_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_venc_datatype.h"

struct MI_VENC_CreateChn_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ChnAttr_t stAttr;
};

typedef struct MI_VENC_CreateChn_s MI_VENC_CreateChn_t;

struct MI_VENC_StartRecvPicEx_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_RecvPicParam_t stRecvParam;
};

typedef struct MI_VENC_StartRecvPicEx_s MI_VENC_StartRecvPicEx_t;

struct MI_VENC_Query_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ChnStat_t stStat;
};

typedef struct MI_VENC_Query_s MI_VENC_Query_t;

struct MI_VENC_SetChnAttr_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ChnAttr_t stAttr;
};

typedef struct MI_VENC_SetChnAttr_s MI_VENC_SetChnAttr_t;

struct MI_VENC_GetChnAttr_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ChnAttr_t stAttr;
};

typedef struct MI_VENC_GetChnAttr_s MI_VENC_GetChnAttr_t;

struct MI_VENC_GetStream_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_Stream_t stStream;
    MI_S32 s32MilliSec;
};

typedef struct MI_VENC_GetStream_s MI_VENC_GetStream_t;

struct MI_VENC_ReleaseStream_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_Stream_t stStream;
};

typedef struct MI_VENC_ReleaseStream_s MI_VENC_ReleaseStream_t;

struct MI_VENC_InsertUserData_s
{
    MI_VENC_CHN VeChn;
    MI_U8 *u8Data;
    MI_U32 u32Len;
};

typedef struct MI_VENC_InsertUserData_s MI_VENC_InsertUserData_t;

struct MI_VENC_SetMaxStreamCnt_s
{
    MI_VENC_CHN VeChn;
    MI_U32 u32MaxStrmCnt;
};

typedef struct MI_VENC_SetMaxStreamCnt_s MI_VENC_SetMaxStreamCnt_t;

struct MI_VENC_GetMaxStreamCnt_s
{
    MI_VENC_CHN VeChn;
    MI_U32 u32MaxStrmCnt;
};

typedef struct MI_VENC_GetMaxStreamCnt_s MI_VENC_GetMaxStreamCnt_t;

struct MI_VENC_RequestIdr_s
{
    MI_VENC_CHN VeChn;
    MI_BOOL bInstant;
};

typedef struct MI_VENC_RequestIdr_s MI_VENC_RequestIdr_t;

struct MI_VENC_EnableIdr_s
{
    MI_VENC_CHN VeChn;
    MI_BOOL bEnableIdr;
};

typedef struct MI_VENC_EnableIdr_s MI_VENC_EnableIdr_t;

struct MI_VENC_SetH264IdrPicId_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_H264IdrPicIdCfg_t stH264eIdrPicIdCfg;
};

typedef struct MI_VENC_SetH264IdrPicId_s MI_VENC_SetH264IdrPicId_t;

struct MI_VENC_GetH264IdrPicId_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_H264IdrPicIdCfg_t stH264eIdrPicIdCfg;
};

typedef struct MI_VENC_GetH264IdrPicId_s MI_VENC_GetH264IdrPicId_t;

struct MI_VENC_SetRoiCfg_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_RoiCfg_t stVencRoiCfg;
};

typedef struct MI_VENC_SetRoiCfg_s MI_VENC_SetRoiCfg_t;

struct MI_VENC_GetRoiCfg_s
{
    MI_VENC_CHN VeChn;
    MI_U32 u32Index;
    MI_VENC_RoiCfg_t stVencRoiCfg;
};

typedef struct MI_VENC_GetRoiCfg_s MI_VENC_GetRoiCfg_t;

struct MI_VENC_SetRoiBgFrameRate_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_RoiBgFrameRate_t pstRoiBgFrmRate;
};

typedef struct MI_VENC_SetRoiBgFrameRate_s MI_VENC_SetRoiBgFrameRate_t;

struct MI_VENC_GetRoiBgFrameRate_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_RoiBgFrameRate_t stRoiBgFrmRate;
};

typedef struct MI_VENC_GetRoiBgFrameRate_s MI_VENC_GetRoiBgFrameRate_t;

struct MI_VENC_SetH264SliceSplit_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264SliceSplit_t stSliceSplit;
};

typedef struct MI_VENC_SetH264SliceSplit_s MI_VENC_SetH264SliceSplit_t;

struct MI_VENC_GetH264SliceSplit_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264SliceSplit_t stSliceSplit;
};

typedef struct MI_VENC_GetH264SliceSplit_s MI_VENC_GetH264SliceSplit_t;

struct MI_VENC_SetH264InterPred_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264InterPred_t stH264InterPred;
};

typedef struct MI_VENC_SetH264InterPred_s MI_VENC_SetH264InterPred_t;

struct MI_VENC_GetH264InterPred_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264InterPred_t stH264InterPred;
};

typedef struct MI_VENC_GetH264InterPred_s MI_VENC_GetH264InterPred_t;

struct MI_VENC_SetH264IntraPred_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264IntraPred_t stH264IntraPred;
};

typedef struct MI_VENC_SetH264IntraPred_s MI_VENC_SetH264IntraPred_t;

struct MI_VENC_GetH264IntraPred_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264IntraPred_t stH264IntraPred;
};

typedef struct MI_VENC_GetH264IntraPred_s MI_VENC_GetH264IntraPred_t;

struct MI_VENC_SetH264Trans_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264Trans_t stH264Trans;
};

typedef struct MI_VENC_SetH264Trans_s MI_VENC_SetH264Trans_t;

struct MI_VENC_GetH264Trans_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264Trans_t stH264Trans;
};

typedef struct MI_VENC_GetH264Trans_s MI_VENC_GetH264Trans_t;

struct MI_VENC_SetH264Entropy_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264Entropy_t stH264EntropyEnc;
};

typedef struct MI_VENC_SetH264Entropy_s MI_VENC_SetH264Entropy_t;

struct MI_VENC_GetH264Entropy_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264Entropy_t stH264EntropyEnc;
};

typedef struct MI_VENC_GetH264Entropy_s MI_VENC_GetH264Entropy_t;

struct MI_VENC_SetH264Dblk_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264Dblk_t stH264Dblk;
};

typedef struct MI_VENC_SetH264Dblk_s MI_VENC_SetH264Dblk_t;

struct MI_VENC_GetH264Dblk_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264Dblk_t stH264Dblk;
};

typedef struct MI_VENC_GetH264Dblk_s MI_VENC_GetH264Dblk_t;

struct MI_VENC_SetH264Vui_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264Vui_t stH264Vui;
};

typedef struct MI_VENC_SetH264Vui_s MI_VENC_SetH264Vui_t;

struct MI_VENC_GetH264Vui_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264Vui_t stH264Vui;
};

typedef struct MI_VENC_GetH264Vui_s MI_VENC_GetH264Vui_t;

struct MI_VENC_SetH265SliceSplit_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265SliceSplit_t stSliceSplit;
};

typedef struct MI_VENC_SetH265SliceSplit_s MI_VENC_SetH265SliceSplit_t;

struct MI_VENC_GetH265SliceSplit_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265SliceSplit_t stSliceSplit;
};

typedef struct MI_VENC_GetH265SliceSplit_s MI_VENC_GetH265SliceSplit_t;

struct MI_VENC_SetH265InterPred_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265InterPred_t stH265InterPred;
};

typedef struct MI_VENC_SetH265InterPred_s MI_VENC_SetH265InterPred_t;

struct MI_VENC_GetH265InterPred_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265InterPred_t stH265InterPred;
};

typedef struct MI_VENC_GetH265InterPred_s MI_VENC_GetH265InterPred_t;

struct MI_VENC_SetH265IntraPred_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265IntraPred_t stH265IntraPred;
};

typedef struct MI_VENC_SetH265IntraPred_s MI_VENC_SetH265IntraPred_t;

struct MI_VENC_GetH265IntraPred_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265IntraPred_t stH265IntraPred;
};

typedef struct MI_VENC_GetH265IntraPred_s MI_VENC_GetH265IntraPred_t;

struct MI_VENC_SetH265Trans_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265Trans_t stH265Trans;
};

typedef struct MI_VENC_SetH265Trans_s MI_VENC_SetH265Trans_t;

struct MI_VENC_GetH265Trans_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265Trans_t stH265Trans;
};

typedef struct MI_VENC_GetH265Trans_s MI_VENC_GetH265Trans_t;

struct MI_VENC_SetH265Dblk_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265Dblk_t stH265Dblk;
};

typedef struct MI_VENC_SetH265Dblk_s MI_VENC_SetH265Dblk_t;

struct MI_VENC_GetH265Dblk_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265Dblk_t stH265Dblk;
};

typedef struct MI_VENC_GetH265Dblk_s MI_VENC_GetH265Dblk_t;

struct MI_VENC_SetH265Vui_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265Vui_t stH265Vui;
};

typedef struct MI_VENC_SetH265Vui_s MI_VENC_SetH265Vui_t;

struct MI_VENC_GetH265Vui_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265Vui_t stH265Vui;
};

typedef struct MI_VENC_GetH265Vui_s MI_VENC_GetH265Vui_t;

struct MI_VENC_SetJpegParam_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamJpeg_t stParamJpeg;
};

typedef struct MI_VENC_SetJpegParam_s MI_VENC_SetJpegParam_t;

struct MI_VENC_GetJpegParam_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamJpeg_t stParamJpeg;
};

typedef struct MI_VENC_GetJpegParam_s MI_VENC_GetJpegParam_t;

struct MI_VENC_SetRcParam_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_RcParam_t stRcParam;
};

typedef struct MI_VENC_SetRcParam_s MI_VENC_SetRcParam_t;

struct MI_VENC_GetRcParam_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_RcParam_t stRcParam;
};

typedef struct MI_VENC_GetRcParam_s MI_VENC_GetRcParam_t;

struct MI_VENC_SetRefParam_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamRef_t stRefParam;
};

typedef struct MI_VENC_SetRefParam_s MI_VENC_SetRefParam_t;

struct MI_VENC_GetRefParam_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamRef_t stRefParam;
};

typedef struct MI_VENC_GetRefParam_s MI_VENC_GetRefParam_t;

struct MI_VENC_SetCrop_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_CropCfg_t stCropCfg;
};

typedef struct MI_VENC_SetCrop_s MI_VENC_SetCrop_t;

struct MI_VENC_GetCrop_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_CropCfg_t stCropCfg;
};

typedef struct MI_VENC_GetCrop_s MI_VENC_GetCrop_t;

struct MI_VENC_SetFrameLostStrategy_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamFrameLost_t stFrmLostParam;
};

typedef struct MI_VENC_SetFrameLostStrategy_s MI_VENC_SetFrameLostStrategy_t;

struct MI_VENC_GetFrameLostStrategy_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamFrameLost_t stFrmLostParam;
};

typedef struct MI_VENC_GetFrameLostStrategy_s MI_VENC_GetFrameLostStrategy_t;

struct MI_VENC_SetSuperFrameCfg_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_SuperFrameCfg_t stSuperFrmParam;
};

typedef struct MI_VENC_SetSuperFrameCfg_s MI_VENC_SetSuperFrameCfg_t;

struct MI_VENC_GetSuperFrameCfg_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_SuperFrameCfg_t stSuperFrmParam;
};

typedef struct MI_VENC_GetSuperFrameCfg_s MI_VENC_GetSuperFrameCfg_t;

struct MI_VENC_SetRcPriority_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_RcPriority_e eRcPriority;
};

typedef struct MI_VENC_SetRcPriority_s MI_VENC_SetRcPriority_t;

struct MI_VENC_GetRcPriority_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_RcPriority_e eRcPriority;
};

typedef struct MI_VENC_GetRcPriority_s MI_VENC_GetRcPriority_t;

struct MI_VENC_GetChnDevid_s
{
    MI_VENC_CHN VeChn;
    MI_U32 u32DevId;
};

typedef struct MI_VENC_GetChnDevid_s MI_VENC_GetChnDevid_t;

struct MI_VENC_RingPoolGetHandle_s
{
    MI_U32 u32ChnId;
    MI_HANDLE hHandle;
};

typedef struct MI_VENC_RingPoolGetHandle_s MI_VENC_RingPoolGetHandle_t;

struct MI_VENC_RingPoolGetHeadRecord_s
{
    MI_HANDLE hHandle;
    MI_U64 u64ExtFlags;
    MI_U64 u64Pts;
    MI_U64 u64SeqNum;
    MI_U64 bEndOfStream;
    MI_U64 PA;
    MI_U32 u32Length;
    MI_U32 u32MaxMsToWait;
    MI_S32 s32ChnId;
    MI_U8 u8PicQP;
    MI_S32 s32PocNum;
    MI_U32 u32Gradient;
};

typedef struct MI_VENC_RingPoolGetHeadRecord_s MI_VENC_RingPoolGetHeadRecord_t;

struct MI_VENC_RingPoolReleaseHeadRecord_s
{
    MI_HANDLE hHandle;
    MI_S32 s32ChnId;
};

typedef struct MI_VENC_RingPoolReleaseHeadRecord_s MI_VENC_RingPoolReleaseHeadRecord_t;

struct MI_VENC_RingPoolGetInfo_s
{
    MI_HANDLE hHandle;
    MI_U64 PA;
    MI_U32 u32Length;
};

typedef struct MI_VENC_RingPoolGetInfo_s MI_VENC_RingPoolGetInfo_t;

struct MI_VENC_GetPollData_s
{
    MI_VENC_CHN VeChn;
    void *pPrivateData;
};

typedef struct MI_VENC_GetPollData_s MI_VENC_GetPollData_t;

struct MI_VENC_SetInputSourceConfig_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_InputSourceConfig_t stInputSourceConfig;
};

typedef struct MI_VENC_SetInputSourceConfig_s MI_VENC_SetInputSourceConfig_t;

struct MI_VENC_CustomMap_s
{
    MI_VENC_CHN VeChn;
    MI_PHY phyAddr;
};

typedef struct MI_VENC_CustomMap_s MI_VENC_CustomMap_t;

struct MI_VENC_GetCustomMaps_s
{
    MI_VENC_CHN VeChn;
    MI_U32 u32MaxSize;
    MI_PHY phyAddr[2];
};

typedef struct MI_VENC_GetCustomMaps_s MI_VENC_CustomMaps_t;

struct MI_VENC_GetLastHistoStaticInfo_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_FrameHistoStaticInfo_t stFrameHistoStaticInfo;
};

typedef struct MI_VENC_GetLastHistoStaticInfo_s MI_VENC_GetLastHistoStaticInfo_t;

struct MI_VENC_SetAdvCustRcAttr_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_AdvCustRcAttr_t stAdvCustRcAttr;
};

typedef struct MI_VENC_SetAdvCustRcAttr_s MI_VENC_SetAdvCustRcAttr_t;

struct MI_VENC_SetSmartDetInfo_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_SmartDetInfo_t stSmartDetInfo;
};

typedef struct MI_VENC_SetSmartDetInfo_s MI_VENC_SetSmartDetInfo_t;

struct MI_VENC_SetIntraRefresh_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_IntraRefresh_t stIntraRefresh;
};

typedef struct MI_VENC_SetIntraRefresh_s MI_VENC_SetIntraRefresh_t;

struct MI_VENC_GetIntraRefresh_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_IntraRefresh_t stIntraRefresh;
};

typedef struct MI_VENC_GetIntraRefresh_s MI_VENC_GetIntraRefresh_t;

struct MI_VENC_RingPoolGetHeadRecordDev_s
{
    MI_HANDLE hHandle;
    MI_U64 u64ExtFlags;
    MI_U64 u64Pts;
    MI_U64 u64SeqNum;
    MI_U64 bEndOfStream;
    MI_U64 PA;
    MI_U32 u32Length;
    MI_U32 u32MaxMsToWait;
    MI_VENC_DEV VeDev;
    MI_S32 s32ChnId;
    MI_U8 u8PicQP;
    MI_S32 s32PocNum;
    MI_U32 u32Gradient;
};

typedef struct MI_VENC_RingPoolGetHeadRecordDev_s MI_VENC_RingPoolGetHeadRecordDev_t;

struct MI_VENC_RingPoolReleaseHeadRecordDev_s
{
    MI_HANDLE hHandle;
    MI_VENC_DEV VeDev;
    MI_S32 s32ChnId;
};

typedef struct MI_VENC_RingPoolReleaseHeadRecordDev_s MI_VENC_RingPoolReleaseHeadRecordDev_t;

struct MI_VENC_CustomMapDev_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_PHY phyAddr;
};

typedef struct MI_VENC_CustomMapDev_s MI_VENC_CustomMapDev_t;

struct MI_VENC_CustomMapsDev_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_U32 u32MaxSize;
    MI_PHY phyAddr[2];
};

typedef struct MI_VENC_CustomMapsDev_s MI_VENC_CustomMapsDev_t;

#endif
