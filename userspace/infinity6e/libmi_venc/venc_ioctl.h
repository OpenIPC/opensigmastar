#ifndef _VENC_IOCTL_H_
#define _VENC_IOCTL_H_

#include <sys/ioctl.h>

typedef struct MI_VENC_CreateChn_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ChnAttr_t stAttr;
} MI_VENC_CreateChn_t;

typedef struct MI_VENC_StartRecvPicEx_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_RecvPicParam_t stRecvParam;
} MI_VENC_StartRecvPicEx_t;

typedef struct MI_VENC_Query_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ChnStat_t stStat;
} MI_VENC_Query_t;

typedef struct MI_VENC_SetChnAttr_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ChnAttr_t stAttr;
} MI_VENC_SetChnAttr_t;

typedef struct MI_VENC_GetChnAttr_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ChnAttr_t stAttr;
} MI_VENC_GetChnAttr_t;

typedef struct MI_VENC_GetStream_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_Stream_t stStream;
    MI_S32 s32MilliSec;
} MI_VENC_GetStream_t;

typedef struct MI_VENC_ReleaseStream_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_Stream_t stStream;
} MI_VENC_ReleaseStream_t;

typedef struct MI_VENC_InsertUserData_s
{
    MI_VENC_CHN VeChn;
    MI_U8 *u8Data;
    MI_U32 u32Len;
} MI_VENC_InsertUserData_t;

typedef struct MI_VENC_SetMaxStreamCnt_s
{
    MI_VENC_CHN VeChn;
    MI_U32 u32MaxStrmCnt;
} MI_VENC_SetMaxStreamCnt_t;

typedef struct MI_VENC_GetMaxStreamCnt_s
{
    MI_VENC_CHN VeChn;
    MI_U32 u32MaxStrmCnt;
} MI_VENC_GetMaxStreamCnt_t;

typedef struct MI_VENC_RequestIdr_s
{
    MI_VENC_CHN VeChn;
    MI_BOOL bInstant;
} MI_VENC_RequestIdr_t;

typedef struct MI_VENC_EnableIdr_s
{
    MI_VENC_CHN VeChn;
    MI_BOOL bEnableIdr;
} MI_VENC_EnableIdr_t;

typedef struct MI_VENC_SetH264IdrPicId_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_H264IdrPicIdCfg_t stH264eIdrPicIdCfg;
} MI_VENC_SetH264IdrPicId_t;

typedef struct MI_VENC_GetH264IdrPicId_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_H264IdrPicIdCfg_t stH264eIdrPicIdCfg;
} MI_VENC_GetH264IdrPicId_t;

typedef struct MI_VENC_SetRoiCfg_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_RoiCfg_t stVencRoiCfg;
} MI_VENC_SetRoiCfg_t;

typedef struct MI_VENC_GetRoiCfg_s
{
    MI_VENC_CHN VeChn;
    MI_U32 u32Index;
    MI_VENC_RoiCfg_t stVencRoiCfg;
} MI_VENC_GetRoiCfg_t;

typedef struct MI_VENC_SetRoiBgFrameRate_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_RoiBgFrameRate_t pstRoiBgFrmRate;
} MI_VENC_SetRoiBgFrameRate_t;

typedef struct MI_VENC_GetRoiBgFrameRate_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_RoiBgFrameRate_t stRoiBgFrmRate;
} MI_VENC_GetRoiBgFrameRate_t;

typedef struct MI_VENC_SetH264SliceSplit_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264SliceSplit_t stSliceSplit;
} MI_VENC_SetH264SliceSplit_t;

typedef struct MI_VENC_GetH264SliceSplit_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264SliceSplit_t stSliceSplit;
} MI_VENC_GetH264SliceSplit_t;

typedef struct MI_VENC_SetH264InterPred_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264InterPred_t stH264InterPred;
} MI_VENC_SetH264InterPred_t;

typedef struct MI_VENC_GetH264InterPred_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264InterPred_t stH264InterPred;
} MI_VENC_GetH264InterPred_t;

typedef struct MI_VENC_SetH264IntraPred_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264IntraPred_t stH264IntraPred;
} MI_VENC_SetH264IntraPred_t;

typedef struct MI_VENC_GetH264IntraPred_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264IntraPred_t stH264IntraPred;
} MI_VENC_GetH264IntraPred_t;

typedef struct MI_VENC_SetH264Trans_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264Trans_t stH264Trans;
} MI_VENC_SetH264Trans_t;

typedef struct MI_VENC_GetH264Trans_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264Trans_t stH264Trans;
} MI_VENC_GetH264Trans_t;

typedef struct MI_VENC_SetH264Entropy_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264Entropy_t stH264EntropyEnc;
} MI_VENC_SetH264Entropy_t;

typedef struct MI_VENC_GetH264Entropy_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264Entropy_t stH264EntropyEnc;
} MI_VENC_GetH264Entropy_t;

typedef struct MI_VENC_SetH264Dblk_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264Dblk_t stH264Dblk;
} MI_VENC_SetH264Dblk_t;

typedef struct MI_VENC_GetH264Dblk_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264Dblk_t stH264Dblk;
} MI_VENC_GetH264Dblk_t;

typedef struct MI_VENC_SetH264Vui_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264Vui_t stH264Vui;
} MI_VENC_SetH264Vui_t;

typedef struct MI_VENC_GetH264Vui_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264Vui_t stH264Vui;
} MI_VENC_GetH264Vui_t;

typedef struct MI_VENC_SetH265SliceSplit_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265SliceSplit_t stSliceSplit;
} MI_VENC_SetH265SliceSplit_t;

typedef struct MI_VENC_GetH265SliceSplit_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265SliceSplit_t stSliceSplit;
} MI_VENC_GetH265SliceSplit_t;

typedef struct MI_VENC_SetH265InterPred_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265InterPred_t stH265InterPred;
} MI_VENC_SetH265InterPred_t;

typedef struct MI_VENC_GetH265InterPred_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265InterPred_t stH265InterPred;
} MI_VENC_GetH265InterPred_t;

typedef struct MI_VENC_SetH265IntraPred_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265IntraPred_t stH265IntraPred;
} MI_VENC_SetH265IntraPred_t;

typedef struct MI_VENC_GetH265IntraPred_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265IntraPred_t stH265IntraPred;
} MI_VENC_GetH265IntraPred_t;

typedef struct MI_VENC_SetH265Trans_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265Trans_t stH265Trans;
} MI_VENC_SetH265Trans_t;

typedef struct MI_VENC_GetH265Trans_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265Trans_t stH265Trans;
} MI_VENC_GetH265Trans_t;

typedef struct MI_VENC_SetH265Dblk_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265Dblk_t stH265Dblk;
} MI_VENC_SetH265Dblk_t;

typedef struct MI_VENC_GetH265Dblk_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265Dblk_t stH265Dblk;
} MI_VENC_GetH265Dblk_t;

typedef struct MI_VENC_SetH265Vui_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265Vui_t stH265Vui;
} MI_VENC_SetH265Vui_t;

typedef struct MI_VENC_GetH265Vui_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265Vui_t stH265Vui;
} MI_VENC_GetH265Vui_t;

typedef struct MI_VENC_SetJpegParam_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamJpeg_t stParamJpeg;
} MI_VENC_SetJpegParam_t;

typedef struct MI_VENC_GetJpegParam_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamJpeg_t stParamJpeg;
} MI_VENC_GetJpegParam_t;

typedef struct MI_VENC_SetRcParam_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_RcParam_t stRcParam;
} MI_VENC_SetRcParam_t;

typedef struct MI_VENC_GetRcParam_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_RcParam_t stRcParam;
} MI_VENC_GetRcParam_t;

typedef struct MI_VENC_SetRefParam_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamRef_t stRefParam;
} MI_VENC_SetRefParam_t;

typedef struct MI_VENC_GetRefParam_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamRef_t stRefParam;
} MI_VENC_GetRefParam_t;

typedef struct MI_VENC_SetCrop_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_CropCfg_t stCropCfg;
} MI_VENC_SetCrop_t;

typedef struct MI_VENC_GetCrop_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_CropCfg_t stCropCfg;
} MI_VENC_GetCrop_t;

typedef struct MI_VENC_SetFrameLostStrategy_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamFrameLost_t stFrmLostParam;
} MI_VENC_SetFrameLostStrategy_t;

typedef struct MI_VENC_GetFrameLostStrategy_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_ParamFrameLost_t stFrmLostParam;
} MI_VENC_GetFrameLostStrategy_t;

typedef struct MI_VENC_SetSuperFrameCfg_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_SuperFrameCfg_t stSuperFrmParam;
} MI_VENC_SetSuperFrameCfg_t;

typedef struct MI_VENC_GetSuperFrameCfg_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_SuperFrameCfg_t stSuperFrmParam;
} MI_VENC_GetSuperFrameCfg_t;

typedef struct MI_VENC_SetRcPriority_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_RcPriority_e eRcPriority;
} MI_VENC_SetRcPriority_t;

typedef struct MI_VENC_GetRcPriority_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_RcPriority_e eRcPriority;
} MI_VENC_GetRcPriority_t;

typedef struct MI_VENC_GetChnDevid_s
{
    MI_VENC_CHN VeChn;
    MI_U32 u32DevId;
} MI_VENC_GetChnDevid_t;

typedef struct MI_VENC_RingPoolGetHandle_s
{
    MI_U32 u32ChnId;
    MI_HANDLE hHandle;
} MI_VENC_RingPoolGetHandle_t;

typedef struct MI_VENC_RingPoolGetHeadRecord_s
{
    MI_HANDLE hHandle;
    MI_U64 u64ExtFlags;
    MI_U64 u64Pts;
    MI_U64 u64SeqNum;
    MI_U64 bEndOfStream;
    MI_U64 PA;
    MI_U32 u32Length;
    MI_U32 u32MaxMsToWait;
} MI_VENC_RingPoolGetHeadRecord_t;

typedef struct MI_VENC_RingPoolGetInfo_s
{
    MI_HANDLE hHandle;
    MI_U64 PA;
    MI_U32 u32Length;
} MI_VENC_RingPoolGetInfo_t;

typedef struct MI_VENC_GetPollData_s
{
    MI_VENC_CHN VeChn;
    void *pPrivateData;
} MI_VENC_GetPollData_t;

typedef struct MI_VENC_SetInputSourceConfig_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_InputSourceConfig_t stInputSourceConfig;
} MI_VENC_SetInputSourceConfig_t;

typedef struct MI_VENC_CustomMap_s
{
    MI_VENC_CHN VeChn;
    MI_PHY phyAddr;
} MI_VENC_CustomMap_t;

typedef struct MI_VENC_GetCustomMaps_s
{
    MI_VENC_CHN VeChn;
    MI_U32 u32MaxSize;
    MI_PHY phyAddr[2];
} MI_VENC_CustomMaps_t;

typedef struct MI_VENC_GetLastHistoStaticInfo_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_FrameHistoStaticInfo_t stFrameHistoStaticInfo;
} MI_VENC_GetLastHistoStaticInfo_t;

typedef struct MI_VENC_SetAdvCustRcAttr_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_AdvCustRcAttr_t stAdvCustRcAttr;
} MI_VENC_SetAdvCustRcAttr_t;

typedef struct MI_VENC_SetSmartDetInfo_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_SmartDetInfo_t stSmartDetInfo;
} MI_VENC_SetSmartDetInfo_t;

typedef struct MI_VENC_SetIntraRefresh_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_IntraRefresh_t stIntraRefresh;
} MI_VENC_SetIntraRefresh_t;

typedef struct MI_VENC_GetIntraRefresh_s
{
    MI_VENC_CHN VeChn;
    MI_VENC_IntraRefresh_t stIntraRefresh;
} MI_VENC_GetIntraRefresh_t;

#define MI_VENC_SET_MOD_PARAM                _IOW('i', 0, MI_VENC_ModType_e)
#define MI_VENC_GET_MOD_PARAM                _IOWR('i', 1, MI_VENC_ModType_e)
#define MI_VENC_CREATE_CHN                   _IOW('i', 2, MI_VENC_CreateChn_t)
#define MI_VENC_DESTROY_CHN                  _IOW('i', 3, MI_VENC_CHN)
#define MI_VENC_RESET_CHN                    _IOW('i', 4, MI_VENC_CHN)
#define MI_VENC_START_RECV_PIC               _IOW('i', 5, MI_VENC_CHN)
#define MI_VENC_START_RECV_PIC_EX            _IOW('i', 6, MI_VENC_StartRecvPicEx_t)
#define MI_VENC_STOP_RECV_PIC                _IOW('i', 7, MI_VENC_CHN)
#define MI_VENC_QUERY                        _IOWR('i', 8, MI_VENC_Query_t)
#define MI_VENC_SET_CHN_ATTR                 _IOW('i', 9, MI_VENC_SetChnAttr_t)
#define MI_VENC_GET_CHN_ATTR                 _IOWR('i', 10, MI_VENC_GetChnAttr_t)
#define MI_VENC_GET_STREAM_11                _IOWR('i', 11, MI_VENC_GetStream_t)
#define MI_VENC_RELEASE_STREAM               _IOW('i', 12, MI_VENC_ReleaseStream_t)
#define MI_VENC_INSERT_USER_DATA             _IOW('i', 13, MI_VENC_InsertUserData_t)
#define MI_VENC_SET_MAX_STREAM_CNT           _IOW('i', 14, MI_VENC_SetMaxStreamCnt_t)
#define MI_VENC_GET_MAX_STREAM_CNT           _IOWR('i', 15, MI_VENC_GetMaxStreamCnt_t)
#define MI_VENC_REQUEST_IDR                  _IOW('i', 16, MI_VENC_RequestIdr_t)
#define MI_VENC_ENABLE_IDR                   _IOW('i', 17, MI_VENC_EnableIdr_t)
#define MI_VENC_SET_H264_IDR_PIC_ID          _IOW('i', 18, MI_VENC_SetH264IdrPicId_t)
#define MI_VENC_GET_H264_IDR_PIC_ID          _IOWR('i', 19, MI_VENC_GetH264IdrPicId_t)
#define MI_VENC_GET_FD                       _IOWR('i', 20, MI_VENC_GetPollData_t)
#define MI_VENC_SET_ROI_CFG                  _IOW('i', 22, MI_VENC_SetRoiCfg_t)
#define MI_VENC_GET_ROI_CFG                  _IOWR('i', 23, MI_VENC_GetRoiCfg_t)
#define MI_VENC_SET_ROI_BG_FRAME_RATE        _IOW('i', 24, MI_VENC_SetRoiBgFrameRate_t)
#define MI_VENC_GET_ROI_BG_FRAME_RATE        _IOWR('i', 25, MI_VENC_GetRoiBgFrameRate_t)
#define MI_VENC_SET_H264_SLICE_SPLIT         _IOW('i', 26, MI_VENC_SetH264SliceSplit_t)
#define MI_VENC_GET_H264_SLICE_SPLIT         _IOWR('i', 27, MI_VENC_GetH264SliceSplit_t)
#define MI_VENC_SET_H264_INTER_PRED          _IOW('i', 28, MI_VENC_SetH264InterPred_t)
#define MI_VENC_GET_H264_INTER_PRED          _IOWR('i', 29, MI_VENC_GetH264InterPred_t)
#define MI_VENC_SET_H264_INTRA_PRED          _IOW('i', 30, MI_VENC_SetH264IntraPred_t)
#define MI_VENC_GET_H264_INTRA_PRED          _IOWR('i', 31, MI_VENC_GetH264IntraPred_t)
#define MI_VENC_SET_H264_TRANS               _IOW('i', 32, MI_VENC_SetH264Trans_t)
#define MI_VENC_GET_H264_TRANS               _IOWR('i', 33, MI_VENC_GetH264Trans_t)
#define MI_VENC_SET_H264_ENTROPY             _IOW('i', 34, MI_VENC_SetH264Entropy_t)
#define MI_VENC_GET_H264_ENTROPY             _IOWR('i', 35, MI_VENC_GetH264Entropy_t)
#define MI_VENC_SET_H264_DBLK                _IOW('i', 36, MI_VENC_SetH264Dblk_t)
#define MI_VENC_GET_H264_DBLK                _IOWR('i', 37, MI_VENC_GetH264Dblk_t)
#define MI_VENC_SET_H264_VUI                 _IOW('i', 38, MI_VENC_SetH264Vui_t)
#define MI_VENC_GET_H264_VUI                 _IOWR('i', 39, MI_VENC_GetH264Vui_t)
#define MI_VENC_SET_H265_SLICE_SPLIT         _IOW('i', 40, MI_VENC_SetH265SliceSplit_t)
#define MI_VENC_GET_H265_SLICE_SPLIT         _IOWR('i', 41, MI_VENC_GetH265SliceSplit_t)
#define MI_VENC_SET_H265_INTER_PRED          _IOW('i', 42, MI_VENC_SetH265InterPred_t)
#define MI_VENC_GET_H265_INTER_PRED          _IOWR('i', 43, MI_VENC_GetH265InterPred_t)
#define MI_VENC_SET_H265_INTRA_PRED          _IOW('i', 44, MI_VENC_SetH265IntraPred_t)
#define MI_VENC_GET_H265_INTRA_PRED          _IOWR('i', 45, MI_VENC_GetH265IntraPred_t)
#define MI_VENC_SET_H265_TRANS               _IOW('i', 46, MI_VENC_SetH265Trans_t)
#define MI_VENC_GET_H265_TRANS               _IOWR('i', 47, MI_VENC_GetH265Trans_t)
#define MI_VENC_SET_H265_DBLK                _IOW('i', 48, MI_VENC_SetH265Dblk_t)
#define MI_VENC_GET_H265_DBLK                _IOWR('i', 49, MI_VENC_GetH265Dblk_t)
#define MI_VENC_SET_H265_VUI                 _IOW('i', 50, MI_VENC_SetH265Vui_t)
#define MI_VENC_GET_H265_VUI                 _IOWR('i', 51, MI_VENC_GetH265Vui_t)
#define MI_VENC_SET_JPEG_PARAM               _IOW('i', 52, MI_VENC_SetJpegParam_t)
#define MI_VENC_GET_JPEG_PARAM               _IOWR('i', 53, MI_VENC_GetJpegParam_t)
#define MI_VENC_SET_RC_PARAM                 _IOW('i', 54, MI_VENC_SetRcParam_t)
#define MI_VENC_GET_RC_PARAM                 _IOWR('i', 55, MI_VENC_GetRcParam_t)
#define MI_VENC_SET_REF_PARAM                _IOW('i', 56, MI_VENC_SetRefParam_t)
#define MI_VENC_GET_REF_PARAM                _IOWR('i', 57, MI_VENC_GetRefParam_t)
#define MI_VENC_GET_CROP                     _IOWR('i', 58, MI_VENC_GetCrop_t)
#define MI_VENC_SET_CROP                     _IOW('i', 59, MI_VENC_SetCrop_t)
#define MI_VENC_SET_FRAME_LOST_STRATEGY      _IOW('i', 60, MI_VENC_SetFrameLostStrategy_t)
#define MI_VENC_GET_FRAME_LOST_STRATEGY      _IOWR('i', 61, MI_VENC_GetFrameLostStrategy_t)
#define MI_VENC_SET_SUPER_FRAME_CFG          _IOW('i', 62, MI_VENC_SetSuperFrameCfg_t)
#define MI_VENC_GET_SUPER_FRAME_CFG          _IOWR('i', 63, MI_VENC_GetSuperFrameCfg_t)
#define MI_VENC_SET_RC_PRIORITY              _IOW('i', 64, MI_VENC_SetRcPriority_t)
#define MI_VENC_GET_RC_PRIORITY              _IOWR('i', 65, MI_VENC_GetRcPriority_t)
#define MI_VENC_GET_CHN_DEVID                _IOWR('i', 66, MI_VENC_GetChnDevid_t)
#define MI_VENC_GET_STREAM                   _IOWR('i', 67, MI_VENC_RingPoolGetHandle_t)
#define MI_VENC_RING_POOL_GET_INFO           _IOWR('i', 68, MI_VENC_RingPoolGetInfo_t)
#define MI_VENC_RING_POOL_GET_HEAD_RECORD    _IOWR('i', 70, MI_VENC_RingPoolGetHeadRecord_t)
#define MI_VENC_RING_POOL_GET_HEAD_RECORD_73 _IOW('i', 73, MI_HANDLE)
#define MI_VENC_SET_INPUT_SOURCE_CONFIG      _IOW('i', 74, MI_VENC_SetInputSourceConfig_t)
#define MI_VENC_ALLOC_CUSTOM_MAP             _IOWR('i', 75, MI_VENC_CustomMaps_t)
#define MI_VENC_APPLY_CUSTOM_MAP             _IOW('i', 76, MI_VENC_CustomMap_t)
#define MI_VENC_SET_ADV_CUST_RC_ATTR         _IOW('i', 77, MI_VENC_SetAdvCustRcAttr_t)
#define MI_VENC_GET_LAST_HISTO_STATIC_INFO   _IOWR('i', 78, MI_VENC_GetLastHistoStaticInfo_t)
#define MI_VENC_SET_SMART_DET_INFO           _IOW('i', 80, MI_VENC_SetSmartDetInfo_t)
#define MI_VENC_SET_INTRA_REFRESH            _IOW('i', 81, MI_VENC_SetIntraRefresh_t)
#define MI_VENC_GET_INTRA_REFRESH            _IOWR('i', 82, MI_VENC_GetIntraRefresh_t)
#define MI_VENC_INIT_DEV                     _IOW('i', 83, MI_VENC_InitParam_t)
#define MI_VENC_DE_INIT_DEV                  _IO('i', 84)

#endif
