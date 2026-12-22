#ifndef _VENC_IOCTL_H_
#define _VENC_IOCTL_H_

#include <sys/ioctl.h>

#include "mi_common_datatype.h"
#include "mi_venc_datatype.h"

#define MI_VENC_IOCTL_MAGIC 'i'
#define E_MI_VENC_CMD_SET_MOD_PARAM 0
#define E_MI_VENC_CMD_GET_MOD_PARAM 1
#define E_MI_VENC_CMD_CREATE_CHN 2
#define E_MI_VENC_CMD_DESTROY_CHN 3
#define E_MI_VENC_CMD_RESET_CHN 4
#define E_MI_VENC_CMD_START_RECV_PIC 5
#define E_MI_VENC_CMD_START_RECV_PIC_EX 6
#define E_MI_VENC_CMD_STOP_RECV_PIC 7
#define E_MI_VENC_CMD_QUERY 8
#define E_MI_VENC_CMD_SET_CHN_ATTR 9
#define E_MI_VENC_CMD_GET_CHN_ATTR 10
#define E_MI_VENC_CMD_GET_STREAM 11
#define E_MI_VENC_CMD_RELEASE_STREAM 12
#define E_MI_VENC_CMD_INSERT_USER_DATA 13
#define E_MI_VENC_CMD_SET_MAX_STREAM_CNT 14
#define E_MI_VENC_CMD_GET_MAX_STREAM_CNT 15
#define E_MI_VENC_CMD_REQUEST_IDR 16
#define E_MI_VENC_CMD_ENABLE_IDR 17
#define E_MI_VENC_CMD_SET_H264_IDR_PIC_ID 18
#define E_MI_VENC_CMD_GET_H264_IDR_PIC_ID 19
#define E_MI_VENC_CMD_GET_POLL_DATA 20
#define E_MI_VENC_CMD_PUT_POLL_DATA 21
#define E_MI_VENC_CMD_SET_ROI_CFG 22
#define E_MI_VENC_CMD_GET_ROI_CFG 23
#define E_MI_VENC_CMD_SET_ROI_BG_FRAME_RATE 24
#define E_MI_VENC_CMD_GET_ROI_BG_FRAME_RATE 25
#define E_MI_VENC_CMD_SET_H264_SLICE_SPLIT 26
#define E_MI_VENC_CMD_GET_H264_SLICE_SPLIT 27
#define E_MI_VENC_CMD_SET_H264_INTER_PRED 28
#define E_MI_VENC_CMD_GET_H264_INTER_PRED 29
#define E_MI_VENC_CMD_SET_H264_INTRA_PRED 30
#define E_MI_VENC_CMD_GET_H264_INTRA_PRED 31
#define E_MI_VENC_CMD_SET_H264_TRANS 32
#define E_MI_VENC_CMD_GET_H264_TRANS 33
#define E_MI_VENC_CMD_SET_H264_ENTROPY 34
#define E_MI_VENC_CMD_GET_H264_ENTROPY 35
#define E_MI_VENC_CMD_SET_H264_DBLK 36
#define E_MI_VENC_CMD_GET_H264_DBLK 37
#define E_MI_VENC_CMD_SET_H264_VUI 38
#define E_MI_VENC_CMD_GET_H264_VUI 39
#define E_MI_VENC_CMD_SET_H265_SLICE_SPLIT 40
#define E_MI_VENC_CMD_GET_H265_SLICE_SPLIT 41
#define E_MI_VENC_CMD_SET_H265_INTER_PRED 42
#define E_MI_VENC_CMD_GET_H265_INTER_PRED 43
#define E_MI_VENC_CMD_SET_H265_INTRA_PRED 44
#define E_MI_VENC_CMD_GET_H265_INTRA_PRED 45
#define E_MI_VENC_CMD_SET_H265_TRANS 46
#define E_MI_VENC_CMD_GET_H265_TRANS 47
#define E_MI_VENC_CMD_SET_H265_DBLK 48
#define E_MI_VENC_CMD_GET_H265_DBLK 49
#define E_MI_VENC_CMD_SET_H265_VUI 50
#define E_MI_VENC_CMD_GET_H265_VUI 51
#define E_MI_VENC_CMD_SET_JPEG_PARAM 52
#define E_MI_VENC_CMD_GET_JPEG_PARAM 53
#define E_MI_VENC_CMD_SET_RC_PARAM 54
#define E_MI_VENC_CMD_GET_RC_PARAM 55
#define E_MI_VENC_CMD_SET_REF_PARAM 56
#define E_MI_VENC_CMD_GET_REF_PARAM 57
#define E_MI_VENC_CMD_GET_CROP 58
#define E_MI_VENC_CMD_SET_CROP 59
#define E_MI_VENC_CMD_SET_FRAME_LOST_STRATEGY 60
#define E_MI_VENC_CMD_GET_FRAME_LOST_STRATEGY 61
#define E_MI_VENC_CMD_SET_SUPER_FRAME_CFG 62
#define E_MI_VENC_CMD_GET_SUPER_FRAME_CFG 63
#define E_MI_VENC_CMD_SET_RC_PRIORITY 64
#define E_MI_VENC_CMD_GET_RC_PRIORITY 65
#define E_MI_VENC_CMD_GET_RING_POOL_HANDLE 66
#define E_MI_VENC_CMD_RING_POOL_GET_RING_POOL_INFO 67
#define E_MI_VENC_CMD_RING_POOL_GET_FREE_SPACE 68
#define E_MI_VENC_CMD_RING_POOL_GET_HEAD_RECORD 69
#define E_MI_VENC_CMD_RING_POOL_APPEND_TAIL_RECORD 70
#define E_MI_VENC_CMD_RING_POOL_UNFINISH_TAIL_RECORD 71
#define E_MI_VENC_CMD_RING_POOL_RELEASE_HEAD_RECORD 72
#define E_MI_VENC_CMD_SET_INPUT_SOURCE_CONFIG 73
#define E_MI_VENC_CMD_ALLOC_CUSTOM_MAPS 74
#define E_MI_VENC_CMD_GET_ASYNC_CUSTOM_MAP 75
#define E_MI_VENC_CMD_APPLY_CUSTOM_MAP 76
#define E_MI_VENC_CMD_SET_ADV_CUST_RC_ATTR 77
#define E_MI_VENC_CMD_GET_LAST_HISTO_STATIC_INFO 78
#define E_MI_VENC_CMD_FREE_CUST_MAP 79
#define E_MI_VENC_CMD_SET_SMART_DET_INFO 80
#define E_MI_VENC_CMD_SET_INTRA_REFRESH 81
#define E_MI_VENC_CMD_GET_INTRA_REFRESH 82
#define E_MI_VENC_CMD_INIT_DEV 83
#define E_MI_VENC_CMD_DEINIT_DEV 84
#define E_MI_VENC_CMD_MAX 85

#define MI_VENC_CREATE_CHN _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_CREATE_CHN, MI_VENC_CreateChn_t)
#define MI_VENC_DESTROY_CHN _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_DESTROY_CHN, MI_VENC_DevChn_t)
#define MI_VENC_RESET_CHN _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_RESET_CHN, MI_VENC_DevChn_t)
#define MI_VENC_START_RECV_PIC _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_START_RECV_PIC, MI_VENC_DevChn_t)
#define MI_VENC_START_RECV_PIC_EX _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_START_RECV_PIC_EX, MI_VENC_StartRecvPicEx_t)
#define MI_VENC_STOP_RECV_PIC _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_STOP_RECV_PIC, MI_VENC_DevChn_t)
#define MI_VENC_QUERY _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_QUERY, MI_VENC_Query_t)
#define MI_VENC_SET_CHN_ATTR _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_SET_CHN_ATTR, MI_VENC_SetChnAttr_t)
#define MI_VENC_GET_CHN_ATTR _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_GET_CHN_ATTR, MI_VENC_GetChnAttr_t)
#define MI_VENC_GET_STREAM _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_GET_STREAM, MI_VENC_GetStream_t)
#define MI_VENC_RELEASE_STREAM _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_RELEASE_STREAM, MI_VENC_ReleaseStream_t)
#define MI_VENC_INSERT_USER_DATA _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_INSERT_USER_DATA, MI_VENC_InsertUserData_t)
#define MI_VENC_SET_MAX_STREAM_CNT _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_SET_MAX_STREAM_CNT, MI_VENC_SetMaxStreamCnt_t)
#define MI_VENC_GET_MAX_STREAM_CNT _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_GET_MAX_STREAM_CNT, MI_VENC_GetMaxStreamCnt_t)
#define MI_VENC_REQUEST_IDR _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_REQUEST_IDR, MI_VENC_RequestIdr_t)
#define MI_VENC_ENABLE_IDR _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_ENABLE_IDR, MI_VENC_EnableIdr_t)
#define MI_VENC_SET_H264_IDR_PIC_ID _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_SET_H264_IDR_PIC_ID, MI_VENC_SetH264IdrPicId_t)
#define MI_VENC_GET_H264_IDR_PIC_ID _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_GET_H264_IDR_PIC_ID, MI_VENC_GetH264IdrPicId_t)
#define MI_VENC_GET_POLL_DATA _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_GET_POLL_DATA, MI_VENC_GetPollData_t)
#define MI_VENC_PUT_POLL_DATA _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_PUT_POLL_DATA, MI_VENC_DevChn_t)
#define MI_VENC_SET_ROI_CFG _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_SET_ROI_CFG, MI_VENC_SetRoiCfg_t)
#define MI_VENC_GET_ROI_CFG _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_GET_ROI_CFG, MI_VENC_GetRoiCfg_t)
#define MI_VENC_SET_ROI_BG_FRAME_RATE _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_SET_ROI_BG_FRAME_RATE, MI_VENC_SetRoiBgFrameRate_t)
#define MI_VENC_GET_ROI_BG_FRAME_RATE _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_GET_ROI_BG_FRAME_RATE, MI_VENC_GetRoiBgFrameRate_t)
#define MI_VENC_SET_H264_SLICE_SPLIT _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_SET_H264_SLICE_SPLIT, MI_VENC_SetH264SliceSplit_t)
#define MI_VENC_GET_H264_SLICE_SPLIT _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_GET_H264_SLICE_SPLIT, MI_VENC_GetH264SliceSplit_t)
#define MI_VENC_SET_H264_INTER_PRED _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_SET_H264_INTER_PRED, MI_VENC_SetH264InterPred_t)
#define MI_VENC_GET_H264_INTER_PRED _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_GET_H264_INTER_PRED, MI_VENC_GetH264InterPred_t)
#define MI_VENC_SET_H264_INTRA_PRED _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_SET_H264_INTRA_PRED, MI_VENC_SetH264IntraPred_t)
#define MI_VENC_GET_H264_INTRA_PRED _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_GET_H264_INTRA_PRED, MI_VENC_GetH264IntraPred_t)
#define MI_VENC_SET_H264_TRANS _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_SET_H264_TRANS, MI_VENC_SetH264Trans_t)
#define MI_VENC_GET_H264_TRANS _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_GET_H264_TRANS, MI_VENC_GetH264Trans_t)
#define MI_VENC_SET_H264_ENTROPY _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_SET_H264_ENTROPY, MI_VENC_SetH264Entropy_t)
#define MI_VENC_GET_H264_ENTROPY _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_GET_H264_ENTROPY, MI_VENC_GetH264Entropy_t)
#define MI_VENC_SET_H264_DBLK _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_SET_H264_DBLK, MI_VENC_SetH264Dblk_t)
#define MI_VENC_GET_H264_DBLK _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_GET_H264_DBLK, MI_VENC_GetH264Dblk_t)
#define MI_VENC_SET_H264_VUI _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_SET_H264_VUI, MI_VENC_SetH264Vui_t)
#define MI_VENC_GET_H264_VUI _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_GET_H264_VUI, MI_VENC_GetH264Vui_t)
#define MI_VENC_SET_H265_SLICE_SPLIT _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_SET_H265_SLICE_SPLIT, MI_VENC_SetH265SliceSplit_t)
#define MI_VENC_GET_H265_SLICE_SPLIT _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_GET_H265_SLICE_SPLIT, MI_VENC_GetH265SliceSplit_t)
#define MI_VENC_SET_H265_INTER_PRED _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_SET_H265_INTER_PRED, MI_VENC_SetH265InterPred_t)
#define MI_VENC_GET_H265_INTER_PRED _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_GET_H265_INTER_PRED, MI_VENC_GetH265InterPred_t)
#define MI_VENC_SET_H265_INTRA_PRED _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_SET_H265_INTRA_PRED, MI_VENC_SetH265IntraPred_t)
#define MI_VENC_GET_H265_INTRA_PRED _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_GET_H265_INTRA_PRED, MI_VENC_GetH265IntraPred_t)
#define MI_VENC_SET_H265_TRANS _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_SET_H265_TRANS, MI_VENC_SetH265Trans_t)
#define MI_VENC_GET_H265_TRANS _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_GET_H265_TRANS, MI_VENC_GetH265Trans_t)
#define MI_VENC_SET_H265_DBLK _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_SET_H265_DBLK, MI_VENC_SetH265Dblk_t)
#define MI_VENC_GET_H265_DBLK _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_GET_H265_DBLK, MI_VENC_GetH265Dblk_t)
#define MI_VENC_SET_H265_VUI _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_SET_H265_VUI, MI_VENC_SetH265Vui_t)
#define MI_VENC_GET_H265_VUI _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_GET_H265_VUI, MI_VENC_GetH265Vui_t)
#define MI_VENC_SET_JPEG_PARAM _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_SET_JPEG_PARAM, MI_VENC_SetJpegParam_t)
#define MI_VENC_GET_JPEG_PARAM _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_GET_JPEG_PARAM, MI_VENC_GetJpegParam_t)
#define MI_VENC_SET_RC_PARAM _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_SET_RC_PARAM, MI_VENC_SetRcParam_t)
#define MI_VENC_GET_RC_PARAM _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_GET_RC_PARAM, MI_VENC_GetRcParam_t)
#define MI_VENC_SET_REF_PARAM _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_SET_REF_PARAM, MI_VENC_SetRefParam_t)
#define MI_VENC_GET_REF_PARAM _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_GET_REF_PARAM, MI_VENC_GetRefParam_t)
#define MI_VENC_GET_CROP _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_GET_CROP, MI_VENC_GetCrop_t)
#define MI_VENC_SET_CROP _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_SET_CROP, MI_VENC_SetCrop_t)
#define MI_VENC_SET_FRAME_LOST_STRATEGY _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_SET_FRAME_LOST_STRATEGY, MI_VENC_SetFrameLostStrategy_t)
#define MI_VENC_GET_FRAME_LOST_STRATEGY _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_GET_FRAME_LOST_STRATEGY, MI_VENC_GetFrameLostStrategy_t)
#define MI_VENC_SET_SUPER_FRAME_CFG _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_SET_SUPER_FRAME_CFG, MI_VENC_SetSuperFrameCfg_t)
#define MI_VENC_GET_SUPER_FRAME_CFG _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_GET_SUPER_FRAME_CFG, MI_VENC_GetSuperFrameCfg_t)
#define MI_VENC_SET_RC_PRIORITY _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_SET_RC_PRIORITY, MI_VENC_SetRcPriority_t)
#define MI_VENC_GET_RC_PRIORITY _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_GET_RC_PRIORITY, MI_VENC_GetRcPriority_t)
#define MI_VENC_GET_RING_POOL_HANDLE _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_GET_RING_POOL_HANDLE, MI_VENC_RingPoolGetHandle_t)
#define MI_VENC_RING_POOL_GET_RING_POOL_INFO _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_RING_POOL_GET_RING_POOL_INFO, MI_VENC_RingPoolGetInfo_t)
#define MI_VENC_RING_POOL_GET_HEAD_RECORD _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_RING_POOL_GET_HEAD_RECORD, MI_VENC_RingPoolGetHeadRecord_t)
#define MI_VENC_RING_POOL_RELEASE_HEAD_RECORD _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_RING_POOL_RELEASE_HEAD_RECORD, MI_VENC_RingPoolReleaseHeadRecord_t)
#define MI_VENC_SET_INPUT_SOURCE_CONFIG _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_SET_INPUT_SOURCE_CONFIG, MI_VENC_SetInputSourceConfig_t)
#define MI_VENC_ALLOC_CUSTOM_MAPS _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_ALLOC_CUSTOM_MAPS, MI_VENC_CustomMaps_t)
#define MI_VENC_GET_ASYNC_CUSTOM_MAP _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_GET_ASYNC_CUSTOM_MAP, MI_VENC_CustomMap_t)
#define MI_VENC_APPLY_CUSTOM_MAP _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_APPLY_CUSTOM_MAP, MI_VENC_CustomMap_t)
#define MI_VENC_SET_ADV_CUST_RC_ATTR _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_SET_ADV_CUST_RC_ATTR, MI_VENC_SetAdvCustRcAttr_t)
#define MI_VENC_GET_LAST_HISTO_STATIC_INFO _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_GET_LAST_HISTO_STATIC_INFO, MI_VENC_GetLastHistoStaticInfo_t)
#define MI_VENC_SET_SMART_DET_INFO _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_SET_SMART_DET_INFO, MI_VENC_SetSmartDetInfo_t)
#define MI_VENC_SET_INTRA_REFRESH _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_SET_INTRA_REFRESH, MI_VENC_SetIntraRefresh_t)
#define MI_VENC_GET_INTRA_REFRESH _IOWR(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_GET_INTRA_REFRESH, MI_VENC_GetIntraRefresh_t)
#define MI_VENC_INIT_DEV _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_INIT_DEV, MI_VENC_CreateDev_t)
#define MI_VENC_DEINIT_DEV _IOW(MI_VENC_IOCTL_MAGIC, E_MI_VENC_CMD_DEINIT_DEV, MI_VENC_DEV)


struct MI_VENC_DevChn_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
};

typedef struct MI_VENC_DevChn_s MI_VENC_DevChn_t;

struct MI_VENC_CreateDev_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_InitParam_t stInitParam;
};

typedef struct MI_VENC_CreateDev_s MI_VENC_CreateDev_t;

struct MI_VENC_CreateChn_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ChnAttr_t stAttr;
};

typedef struct MI_VENC_CreateChn_s MI_VENC_CreateChn_t;

struct MI_VENC_StartRecvPicEx_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_RecvPicParam_t stRecvParam;
};

typedef struct MI_VENC_StartRecvPicEx_s MI_VENC_StartRecvPicEx_t;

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

struct MI_VENC_EnableIdr_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_BOOL bEnableIdr;
};

typedef struct MI_VENC_EnableIdr_s MI_VENC_EnableIdr_t;

struct MI_VENC_SetH264IdrPicId_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_H264IdrPicIdCfg_t stH264eIdrPicIdCfg;
};

typedef struct MI_VENC_SetH264IdrPicId_s MI_VENC_SetH264IdrPicId_t;

struct MI_VENC_GetH264IdrPicId_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_H264IdrPicIdCfg_t stH264eIdrPicIdCfg;
};

typedef struct MI_VENC_GetH264IdrPicId_s MI_VENC_GetH264IdrPicId_t;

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

struct MI_VENC_SetH264InterPred_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264InterPred_t stH264InterPred;
};

typedef struct MI_VENC_SetH264InterPred_s MI_VENC_SetH264InterPred_t;

struct MI_VENC_GetH264InterPred_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264InterPred_t stH264InterPred;
};

typedef struct MI_VENC_GetH264InterPred_s MI_VENC_GetH264InterPred_t;

struct MI_VENC_SetH264IntraPred_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264IntraPred_t stH264IntraPred;
};

typedef struct MI_VENC_SetH264IntraPred_s MI_VENC_SetH264IntraPred_t;

struct MI_VENC_GetH264IntraPred_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264IntraPred_t stH264IntraPred;
};

typedef struct MI_VENC_GetH264IntraPred_s MI_VENC_GetH264IntraPred_t;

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

struct MI_VENC_SetH264Entropy_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264Entropy_t stH264EntropyEnc;
};

typedef struct MI_VENC_SetH264Entropy_s MI_VENC_SetH264Entropy_t;

struct MI_VENC_GetH264Entropy_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH264Entropy_t stH264EntropyEnc;
};

typedef struct MI_VENC_GetH264Entropy_s MI_VENC_GetH264Entropy_t;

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

struct MI_VENC_SetH265InterPred_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265InterPred_t stH265InterPred;
};

typedef struct MI_VENC_SetH265InterPred_s MI_VENC_SetH265InterPred_t;

struct MI_VENC_GetH265InterPred_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265InterPred_t stH265InterPred;
};

typedef struct MI_VENC_GetH265InterPred_s MI_VENC_GetH265InterPred_t;

struct MI_VENC_SetH265IntraPred_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265IntraPred_t stH265IntraPred;
};

typedef struct MI_VENC_SetH265IntraPred_s MI_VENC_SetH265IntraPred_t;

struct MI_VENC_GetH265IntraPred_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_ParamH265IntraPred_t stH265IntraPred;
};

typedef struct MI_VENC_GetH265IntraPred_s MI_VENC_GetH265IntraPred_t;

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

struct MI_VENC_GetChnDevid_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_U32 u32DevId;
};

typedef struct MI_VENC_GetChnDevid_s MI_VENC_GetChnDevid_t;

struct MI_VENC_RingPoolGetHandle_s
{
    MI_VENC_DEV VeDev;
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
    MI_VENC_DEV VeDev;
    MI_S32 s32ChnId;
    MI_U8 u8PicQP;
    MI_S32 s32PocNum;
    MI_U32 u32Gradient;
};

typedef struct MI_VENC_RingPoolGetHeadRecord_s MI_VENC_RingPoolGetHeadRecord_t;

struct MI_VENC_RingPoolReleaseHeadRecord_s
{
    MI_HANDLE hHandle;
    MI_VENC_DEV VeDev;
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
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    void *pPrivateData;
};

typedef struct MI_VENC_GetPollData_s MI_VENC_GetPollData_t;

struct MI_VENC_SetInputSourceConfig_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_InputSourceConfig_t stInputSourceConfig;
};

typedef struct MI_VENC_SetInputSourceConfig_s MI_VENC_SetInputSourceConfig_t;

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
    MI_PHY phyAddr[2];
};

typedef struct MI_VENC_GetCustomMaps_s MI_VENC_CustomMaps_t;

struct MI_VENC_GetLastHistoStaticInfo_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_FrameHistoStaticInfo_t stFrameHistoStaticInfo;
};

typedef struct MI_VENC_GetLastHistoStaticInfo_s MI_VENC_GetLastHistoStaticInfo_t;

struct MI_VENC_SetAdvCustRcAttr_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_AdvCustRcAttr_t stAdvCustRcAttr;
};

typedef struct MI_VENC_SetAdvCustRcAttr_s MI_VENC_SetAdvCustRcAttr_t;

struct MI_VENC_SetSmartDetInfo_s
{
    MI_VENC_DEV VeDev;
    MI_VENC_CHN VeChn;
    MI_VENC_SmartDetInfo_t stSmartDetInfo;
};

typedef struct MI_VENC_SetSmartDetInfo_s MI_VENC_SetSmartDetInfo_t;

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

#endif
