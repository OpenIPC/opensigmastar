#ifndef _VENC_IOCTL_H_
#define _VENC_IOCTL_H_

typedef struct MI_VENC_AdvCustRcAttr_s MI_VENC_AdvCustRcAttr_t;
typedef struct MI_VENC_ChnAttr_s MI_VENC_ChnAttr_t;
typedef struct MI_VENC_ChnStat_s MI_VENC_ChnStat_t;
typedef struct MI_VENC_CreateChn_s MI_VENC_CreateChn_t;
typedef struct MI_VENC_CreateDev_s MI_VENC_CreateDev_t;
typedef struct MI_VENC_CropCfg_s MI_VENC_CropCfg_t;
typedef struct MI_VENC_CustomMap_s MI_VENC_CustomMap_t;
typedef struct MI_VENC_GetCustomMaps_s MI_VENC_CustomMaps_t;
typedef struct MI_VENC_DeBreathCfg_s MI_VENC_DeBreathCfg_t;
typedef struct MI_VENC_DestroyChn_s MI_VENC_DestoryChn_t;
typedef struct MI_VENC_DestroyDev_s MI_VENC_DestroyDev_t;
typedef struct MI_VENC_FrameMapAttr_s MI_VENC_FrameMapAttr_t;
typedef struct MI_VENC_GetChnAttr_s MI_VENC_GetChnAttr_t;
typedef struct MI_VENC_GetCrop_s MI_VENC_GetCrop_t;
typedef struct MI_VENC_GetFrameLostStrategy_s MI_VENC_GetFrameLostStrategy_t;
typedef struct MI_VENC_GetH264Dblk_s MI_VENC_GetH264Dblk_t;
typedef struct MI_VENC_GetH264SliceSplit_s MI_VENC_GetH264SliceSplit_t;
typedef struct MI_VENC_GetH264Trans_s MI_VENC_GetH264Trans_t;
typedef struct MI_VENC_GetH264Vui_s MI_VENC_GetH264Vui_t;
typedef struct MI_VENC_GetH265Dblk_s MI_VENC_GetH265Dblk_t;
typedef struct MI_VENC_GetH265SliceSplit_s MI_VENC_GetH265SliceSplit_t;
typedef struct MI_VENC_GetH265Trans_s MI_VENC_GetH265Trans_t;
typedef struct MI_VENC_GetH265Vui_s MI_VENC_GetH265Vui_t;
typedef struct MI_VENC_GetIntraRefresh_s MI_VENC_GetIntraRefresh_t;
typedef struct MI_VENC_GetJpeRoiCfg_s MI_VENC_GetJpeRoiCfg_t;
typedef struct MI_VENC_GetJpegParam_s MI_VENC_GetJpegParam_t;
typedef struct MI_VENC_GetMapInfo_s MI_VENC_GetMapInfo_t;
typedef struct MI_VENC_GetMaxStreamCnt_s MI_VENC_GetMaxStreamCnt_t;
typedef struct MI_VENC_GetPollData_s MI_VENC_GetPollData_t;
typedef struct MI_VENC_GetRcParam_s MI_VENC_GetRcParam_t;
typedef struct MI_VENC_GetRcPriority_s MI_VENC_GetRcPriority_t;
typedef struct MI_VENC_GetRefParam_s MI_VENC_GetRefParam_t;
typedef struct MI_VENC_GetRoiBgFrameRate_s MI_VENC_GetRoiBgFrameRate_t;
typedef struct MI_VENC_GetRoiCfg_s MI_VENC_GetRoiCfg_t;
typedef struct MI_VENC_GetStream_s MI_VENC_GetStream_t;
typedef struct MI_VENC_GetSuperFrameCfg_s MI_VENC_GetSuperFrameCfg_t;
typedef struct MI_VENC_DevChnPortId_s MI_VENC_IOCTL_DevChnPortId_t;
typedef struct MI_VENC_SetOutputPortParam_s MI_VENC_IOCTL_OutputPortParam_t;
typedef struct MI_VENC_InitParam_s MI_VENC_InitParam_t;
typedef struct MI_VENC_InsertUserData_s MI_VENC_InsertUserData_t;
typedef struct MI_VENC_IntraRefresh_s MI_VENC_IntraRefresh_t;
typedef struct MI_VENC_IoctlDeBreathCfg_s MI_VENC_IoctlDeBreathCfg_t;
typedef struct MI_VENC_JpegRoiCfg_s MI_VENC_JpegRoiCfg_t;
typedef struct MI_VENC_MapInfoAttr_s MI_VENC_MapInfoAttr_t;
typedef struct MI_VENC_MdInfo_s MI_VENC_MdInfo_t;
typedef struct MI_VENC_OutPortParam_s MI_VENC_OutPortParam_t;
typedef struct MI_VENC_ParamFrameLost_s MI_VENC_ParamFrameLost_t;
typedef struct MI_VENC_ParamH264Dblk_s MI_VENC_ParamH264Dblk_t;
typedef struct MI_VENC_ParamH264SliceSplit_s MI_VENC_ParamH264SliceSplit_t;
typedef struct MI_VENC_ParamH264Trans_s MI_VENC_ParamH264Trans_t;
typedef struct MI_VENC_ParamH264Vui_s MI_VENC_ParamH264Vui_t;
typedef struct MI_VENC_ParamH265Dblk_s MI_VENC_ParamH265Dblk_t;
typedef struct MI_VENC_ParamH265SliceSplit_s MI_VENC_ParamH265SliceSplit_t;
typedef struct MI_VENC_ParamH265Trans_s MI_VENC_ParamH265Trans_t;
typedef struct MI_VENC_ParamH265Vui_s MI_VENC_ParamH265Vui_t;
typedef struct MI_VENC_ParamJpeg_s MI_VENC_ParamJpeg_t;
typedef struct MI_VENC_ParamRef_s MI_VENC_ParamRef_t;
typedef struct MI_VENC_PutPollData_s MI_VENC_PutPollData_t;
typedef struct MI_VENC_Query_s MI_VENC_Query_t;
typedef struct MI_VENC_RcParam_s MI_VENC_RcParam_t;
typedef struct MI_VENC_RecvPicParam_s MI_VENC_RecvPicParam_t;
typedef struct MI_VENC_ReleaseMapInfo_s MI_VENC_ReleaseMapInfo_t;
typedef struct MI_VENC_ReleaseStream_s MI_VENC_ReleaseStream_t;
typedef struct MI_VENC_RequestIdr_s MI_VENC_RequestIdr_t;
typedef struct MI_VENC_ResetChn_s MI_VENC_ResetChn_t;
typedef struct MI_VENC_RingPoolGetHeadRecord_s MI_VENC_RingPoolGetHeadRecord_t;
typedef struct MI_VENC_RingPoolGetInfo_s MI_VENC_RingPoolGetInfo_t;
typedef struct MI_VENC_RingPoolReleaseHeadRecord_s MI_VENC_RingPoolReleaseHeadRecord_t;
typedef struct MI_VENC_RoiBgFrameRate_s MI_VENC_RoiBgFrameRate_t;
typedef struct MI_VENC_RoiCfg_s MI_VENC_RoiCfg_t;
typedef struct MI_VENC_SetAdvCustRcAttr_s MI_VENC_SetAdvCustRcAttr_t;
typedef struct MI_VENC_SetChnAttr_s MI_VENC_SetChnAttr_t;
typedef struct MI_VENC_SetCrop_s MI_VENC_SetCrop_t;
typedef struct MI_VENC_SetFrameLostStrategy_s MI_VENC_SetFrameLostStrategy_t;
typedef struct MI_VENC_SetH264Dblk_s MI_VENC_SetH264Dblk_t;
typedef struct MI_VENC_SetH264SliceSplit_s MI_VENC_SetH264SliceSplit_t;
typedef struct MI_VENC_SetH264Trans_s MI_VENC_SetH264Trans_t;
typedef struct MI_VENC_SetH264Vui_s MI_VENC_SetH264Vui_t;
typedef struct MI_VENC_SetH265Dblk_s MI_VENC_SetH265Dblk_t;
typedef struct MI_VENC_SetH265SliceSplit_s MI_VENC_SetH265SliceSplit_t;
typedef struct MI_VENC_SetH265Trans_s MI_VENC_SetH265Trans_t;
typedef struct MI_VENC_SetH265Vui_s MI_VENC_SetH265Vui_t;
typedef struct MI_VENC_SetIntraRefresh_s MI_VENC_SetIntraRefresh_t;
typedef struct MI_VENC_SetJpeRoiCfg_s MI_VENC_SetJpeRoiCfg_t;
typedef struct MI_VENC_SetJpegParam_s MI_VENC_SetJpegParam_t;
typedef struct MI_VENC_SetMaxStreamCnt_s MI_VENC_SetMaxStreamCnt_t;
typedef struct MI_VENC_SetRcParam_s MI_VENC_SetRcParam_t;
typedef struct MI_VENC_SetRcPriority_s MI_VENC_SetRcPriority_t;
typedef struct MI_VENC_SetRefParam_s MI_VENC_SetRefParam_t;
typedef struct MI_VENC_SetRoiBgFrameRate_s MI_VENC_SetRoiBgFrameRate_t;
typedef struct MI_VENC_SetRoiCfg_s MI_VENC_SetRoiCfg_t;
typedef struct MI_VENC_SetSmartVideoCoding_s MI_VENC_SetSmartVideoCoding_t;
typedef struct MI_VENC_SetSuperFrameCfg_s MI_VENC_SetSuperFrameCfg_t;
typedef struct MI_VENC_SmartVideoCoding_s MI_VENC_SmartVideoCoding_t;
typedef struct MI_VENC_StartRecvPicEx_s MI_VENC_StartRecvPicEx_t;
typedef struct MI_VENC_StartRecvPic_s MI_VENC_StartRecvPic_t;
typedef struct MI_VENC_StopRecvPic_s MI_VENC_StopRecvPic_t;
typedef struct MI_VENC_Stream_s MI_VENC_Stream_t;
typedef struct MI_VENC_SuperFrameCfg_s MI_VENC_SuperFrameCfg_t;

#include "mi_common_datatype.h"
#include "mi_venc_datatype.h"

struct MI_VENC_CreateDev_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_InitParam_t stInitParam;
};

typedef struct MI_VENC_CreateDev_s MI_VENC_CreateDev_t;

struct MI_VENC_DestroyDev_s
{
    MI_VENC_DEV VeDev;
};

typedef struct MI_VENC_DestroyDev_s MI_VENC_DestroyDev_t;

struct MI_VENC_CreateChn_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ChnAttr_t stAttr;
};

typedef struct MI_VENC_CreateChn_s MI_VENC_CreateChn_t;

struct MI_VENC_DestroyChn_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
};

typedef struct MI_VENC_DestroyChn_s MI_VENC_DestoryChn_t;

struct MI_VENC_ResetChn_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
};

typedef struct MI_VENC_ResetChn_s MI_VENC_ResetChn_t;

struct MI_VENC_DevChnPortId_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_U8 PortId;
};

typedef struct MI_VENC_DevChnPortId_s MI_VENC_IOCTL_DevChnPortId_t;

struct MI_VENC_SetOutputPortParam_s
{
    MI_VENC_IOCTL_DevChnPortId_t stDevChnPortId;
    MI_VENC_OutPortParam_t stOutPortParam;
};

typedef struct MI_VENC_SetOutputPortParam_s MI_VENC_IOCTL_OutputPortParam_t;

struct MI_VENC_StartRecvPic_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
};

typedef struct MI_VENC_StartRecvPic_s MI_VENC_StartRecvPic_t;

struct MI_VENC_StartRecvPicEx_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_RecvPicParam_t stRecvParam;
};

typedef struct MI_VENC_StartRecvPicEx_s MI_VENC_StartRecvPicEx_t;

struct MI_VENC_StopRecvPic_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_U32 u32BuffState;
};

typedef struct MI_VENC_StopRecvPic_s MI_VENC_StopRecvPic_t;

struct MI_VENC_Query_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ChnStat_t stStat;
};

typedef struct MI_VENC_Query_s MI_VENC_Query_t;

struct MI_VENC_SetChnAttr_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ChnAttr_t stAttr;
};

typedef struct MI_VENC_SetChnAttr_s MI_VENC_SetChnAttr_t;

struct MI_VENC_GetChnAttr_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ChnAttr_t stAttr;
};

typedef struct MI_VENC_GetChnAttr_s MI_VENC_GetChnAttr_t;

struct MI_VENC_GetStream_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_Stream_t stStream;
    MI_S32 s32MilliSec;
};

typedef struct MI_VENC_GetStream_s MI_VENC_GetStream_t;

struct MI_VENC_ReleaseStream_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_Stream_t stStream;
};

typedef struct MI_VENC_ReleaseStream_s MI_VENC_ReleaseStream_t;

struct MI_VENC_InsertUserData_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_U8 *u8Data;
    MI_U32 u32Len;
};

typedef struct MI_VENC_InsertUserData_s MI_VENC_InsertUserData_t;

struct MI_VENC_SetMaxStreamCnt_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_U32 u32MaxStrmCnt;
};

typedef struct MI_VENC_SetMaxStreamCnt_s MI_VENC_SetMaxStreamCnt_t;

struct MI_VENC_GetMaxStreamCnt_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_U32 u32MaxStrmCnt;
};

typedef struct MI_VENC_GetMaxStreamCnt_s MI_VENC_GetMaxStreamCnt_t;

struct MI_VENC_RequestIdr_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_BOOL bInstant;
};

typedef struct MI_VENC_RequestIdr_s MI_VENC_RequestIdr_t;

struct MI_VENC_SetRoiCfg_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_RoiCfg_t stVencRoiCfg;
};

typedef struct MI_VENC_SetRoiCfg_s MI_VENC_SetRoiCfg_t;

struct MI_VENC_GetRoiCfg_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_U32 u32Index;
    MI_VENC_RoiCfg_t stVencRoiCfg;
};

typedef struct MI_VENC_GetRoiCfg_s MI_VENC_GetRoiCfg_t;

struct MI_VENC_SetJpeRoiCfg_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_JpegRoiCfg_t stVencRoiCfg;
};

typedef struct MI_VENC_SetJpeRoiCfg_s MI_VENC_SetJpeRoiCfg_t;

struct MI_VENC_GetJpeRoiCfg_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_U32 u32Index;
    MI_VENC_JpegRoiCfg_t stVencRoiCfg;
};

typedef struct MI_VENC_GetJpeRoiCfg_s MI_VENC_GetJpeRoiCfg_t;

struct MI_VENC_SetRoiBgFrameRate_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_RoiBgFrameRate_t pstRoiBgFrmRate;
};

typedef struct MI_VENC_SetRoiBgFrameRate_s MI_VENC_SetRoiBgFrameRate_t;

struct MI_VENC_GetRoiBgFrameRate_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_RoiBgFrameRate_t stRoiBgFrmRate;
};

typedef struct MI_VENC_GetRoiBgFrameRate_s MI_VENC_GetRoiBgFrameRate_t;

struct MI_VENC_SetH264SliceSplit_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264SliceSplit_t stSliceSplit;
};

typedef struct MI_VENC_SetH264SliceSplit_s MI_VENC_SetH264SliceSplit_t;

struct MI_VENC_GetH264SliceSplit_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264SliceSplit_t stSliceSplit;
};

typedef struct MI_VENC_GetH264SliceSplit_s MI_VENC_GetH264SliceSplit_t;

struct MI_VENC_SetH264Trans_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264Trans_t stH264Trans;
};

typedef struct MI_VENC_SetH264Trans_s MI_VENC_SetH264Trans_t;

struct MI_VENC_GetH264Trans_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264Trans_t stH264Trans;
};

typedef struct MI_VENC_GetH264Trans_s MI_VENC_GetH264Trans_t;

struct MI_VENC_SetH264Dblk_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264Dblk_t stH264Dblk;
};

typedef struct MI_VENC_SetH264Dblk_s MI_VENC_SetH264Dblk_t;

struct MI_VENC_GetH264Dblk_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264Dblk_t stH264Dblk;
};

typedef struct MI_VENC_GetH264Dblk_s MI_VENC_GetH264Dblk_t;

struct MI_VENC_SetH264Vui_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264Vui_t stH264Vui;
};

typedef struct MI_VENC_SetH264Vui_s MI_VENC_SetH264Vui_t;

struct MI_VENC_GetH264Vui_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264Vui_t stH264Vui;
};

typedef struct MI_VENC_GetH264Vui_s MI_VENC_GetH264Vui_t;

struct MI_VENC_SetH265SliceSplit_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265SliceSplit_t stSliceSplit;
};

typedef struct MI_VENC_SetH265SliceSplit_s MI_VENC_SetH265SliceSplit_t;

struct MI_VENC_GetH265SliceSplit_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265SliceSplit_t stSliceSplit;
};

typedef struct MI_VENC_GetH265SliceSplit_s MI_VENC_GetH265SliceSplit_t;

struct MI_VENC_SetH265Trans_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265Trans_t stH265Trans;
};

typedef struct MI_VENC_SetH265Trans_s MI_VENC_SetH265Trans_t;

struct MI_VENC_GetH265Trans_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265Trans_t stH265Trans;
};

typedef struct MI_VENC_GetH265Trans_s MI_VENC_GetH265Trans_t;

struct MI_VENC_SetH265Dblk_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265Dblk_t stH265Dblk;
};

typedef struct MI_VENC_SetH265Dblk_s MI_VENC_SetH265Dblk_t;

struct MI_VENC_GetH265Dblk_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265Dblk_t stH265Dblk;
};

typedef struct MI_VENC_GetH265Dblk_s MI_VENC_GetH265Dblk_t;

struct MI_VENC_SetH265Vui_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265Vui_t stH265Vui;
};

typedef struct MI_VENC_SetH265Vui_s MI_VENC_SetH265Vui_t;

struct MI_VENC_GetH265Vui_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265Vui_t stH265Vui;
};

typedef struct MI_VENC_GetH265Vui_s MI_VENC_GetH265Vui_t;

struct MI_VENC_SetJpegParam_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamJpeg_t stParamJpeg;
};

typedef struct MI_VENC_SetJpegParam_s MI_VENC_SetJpegParam_t;

struct MI_VENC_GetJpegParam_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamJpeg_t stParamJpeg;
};

typedef struct MI_VENC_GetJpegParam_s MI_VENC_GetJpegParam_t;

struct MI_VENC_SetRcParam_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_RcParam_t stRcParam;
};

typedef struct MI_VENC_SetRcParam_s MI_VENC_SetRcParam_t;

struct MI_VENC_GetRcParam_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_RcParam_t stRcParam;
};

typedef struct MI_VENC_GetRcParam_s MI_VENC_GetRcParam_t;

struct MI_VENC_SetRefParam_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamRef_t stRefParam;
};

typedef struct MI_VENC_SetRefParam_s MI_VENC_SetRefParam_t;

struct MI_VENC_GetRefParam_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamRef_t stRefParam;
};

typedef struct MI_VENC_GetRefParam_s MI_VENC_GetRefParam_t;

struct MI_VENC_SetCrop_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_CropCfg_t stCropCfg;
};

typedef struct MI_VENC_SetCrop_s MI_VENC_SetCrop_t;

struct MI_VENC_GetCrop_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_CropCfg_t stCropCfg;
};

typedef struct MI_VENC_GetCrop_s MI_VENC_GetCrop_t;

struct MI_VENC_SetFrameLostStrategy_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamFrameLost_t stFrmLostParam;
};

typedef struct MI_VENC_SetFrameLostStrategy_s MI_VENC_SetFrameLostStrategy_t;

struct MI_VENC_GetFrameLostStrategy_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamFrameLost_t stFrmLostParam;
};

typedef struct MI_VENC_GetFrameLostStrategy_s MI_VENC_GetFrameLostStrategy_t;

struct MI_VENC_SetSuperFrameCfg_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_SuperFrameCfg_t stSuperFrmParam;
};

typedef struct MI_VENC_SetSuperFrameCfg_s MI_VENC_SetSuperFrameCfg_t;

struct MI_VENC_GetSuperFrameCfg_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_SuperFrameCfg_t stSuperFrmParam;
};

typedef struct MI_VENC_GetSuperFrameCfg_s MI_VENC_GetSuperFrameCfg_t;

struct MI_VENC_SetRcPriority_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_RcPriority_e eRcPriority;
};

typedef struct MI_VENC_SetRcPriority_s MI_VENC_SetRcPriority_t;

struct MI_VENC_GetRcPriority_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_RcPriority_e eRcPriority;
};

typedef struct MI_VENC_GetRcPriority_s MI_VENC_GetRcPriority_t;

struct MI_VENC_RingPoolGetHeadRecord_s
{
    MI_VENC_DEV VeDev;
    MI_S32 s32ChnId;
    MI_U64 u64ExtFlags;
    MI_U64 u64Pts;
    MI_U64 u64SeqNum;
    MI_U64 PA;
    MI_U32 u32Length;
    MI_U32 u32MaxMsToWait;
    MI_U8 u8PicQP;
    MI_S32 s32PocNum;
    MI_U32 u32Gradient;
    MI_VENC_MdInfo_t stMdInfo;
    MI_U8 u8MdInfoSadRangeNum;
    MI_U32 u32SkipCount;
    MI_U32 u32Mse;
};

typedef struct MI_VENC_RingPoolGetHeadRecord_s MI_VENC_RingPoolGetHeadRecord_t;

struct MI_VENC_RingPoolReleaseHeadRecord_s
{
    MI_VENC_DEV VeDev;
    MI_U8 bPreLoadPoolIdle;
    MI_S32 s32ChnId;
    MI_U32 u32Length;
    MI_U64 u64PA;
};

typedef struct MI_VENC_RingPoolReleaseHeadRecord_s MI_VENC_RingPoolReleaseHeadRecord_t;

struct MI_VENC_RingPoolGetInfo_s
{
    MI_VENC_DEV VeDev;
    MI_S32 s32ChnId;
    MI_U64 PA;
    MI_U32 u32Length;
};

typedef struct MI_VENC_RingPoolGetInfo_s MI_VENC_RingPoolGetInfo_t;

struct MI_VENC_GetPollData_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_S32 s32Fd;
    void *pPrivateData;
};

typedef struct MI_VENC_GetPollData_s MI_VENC_GetPollData_t;

struct MI_VENC_CustomMap_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_PHY phyAddr;
};

typedef struct MI_VENC_CustomMap_s MI_VENC_CustomMap_t;

struct MI_VENC_GetCustomMaps_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_U32 u32MaxSize;
    MI_PHY phyAddr[3];
};

typedef struct MI_VENC_GetCustomMaps_s MI_VENC_CustomMaps_t;

struct MI_VENC_SetAdvCustRcAttr_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_AdvCustRcAttr_t stAdvCustRcAttr;
};

typedef struct MI_VENC_SetAdvCustRcAttr_s MI_VENC_SetAdvCustRcAttr_t;

struct MI_VENC_SetIntraRefresh_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_IntraRefresh_t stIntraRefresh;
};

typedef struct MI_VENC_SetIntraRefresh_s MI_VENC_SetIntraRefresh_t;

struct MI_VENC_GetIntraRefresh_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_IntraRefresh_t stIntraRefresh;
};

typedef struct MI_VENC_GetIntraRefresh_s MI_VENC_GetIntraRefresh_t;

struct MI_VENC_PutPollData_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
};

typedef struct MI_VENC_PutPollData_s MI_VENC_PutPollData_t;

struct MI_VENC_IoctlDeBreathCfg_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_DeBreathCfg_t stDeBreathCfg;
};

typedef struct MI_VENC_IoctlDeBreathCfg_s MI_VENC_IoctlDeBreathCfg_t;

struct MI_VENC_SetSmartVideoCoding_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_SmartVideoCoding_t stVencSvc;
};

typedef struct MI_VENC_SetSmartVideoCoding_s MI_VENC_SetSmartVideoCoding_t;

typedef MI_VENC_SetSmartVideoCoding_t MI_VENC_GetSmartVideoCoding_t;

struct MI_VENC_MapInfoAttr_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_FrameMapAttr_t stMapAttr;
};

typedef struct MI_VENC_MapInfoAttr_s MI_VENC_MapInfoAttr_t;

struct MI_VENC_GetMapInfo_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_PHY PhyAddrBase;
    MI_U32 u32PhyAddrSize;
    MI_PHY aFrameMapPa[3];
    MI_U32 au32FrameMapSize[3];
};

typedef struct MI_VENC_GetMapInfo_s MI_VENC_GetMapInfo_t;

struct MI_VENC_ReleaseMapInfo_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_PHY aFrameMapPa[3];
};

typedef struct MI_VENC_ReleaseMapInfo_s MI_VENC_ReleaseMapInfo_t;

struct MI_VENC_Av1TileSplit_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamAv1TileSplit_t stAv1TileSplit;
};

typedef struct MI_VENC_Av1TileSplit_s MI_VENC_Av1TileSplit_t;

struct MI_VENC_Av1Dblk_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamAv1Dblk_t stAv1Dblk;
};

typedef struct MI_VENC_Av1Dblk_s MI_VENC_Av1Dblk_t;

struct MI_VENC_Av1Vui_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamAv1Vui_t stAv1Vui;
};

typedef struct MI_VENC_Av1Vui_s MI_VENC_Av1Vui_t;

#endif
