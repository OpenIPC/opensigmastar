#ifndef _IMPL_VENC_MI_VENC_IMPL_H_
#define _IMPL_VENC_MI_VENC_IMPL_H_

#include "mi_common_datatype.h"
#include "mi_venc_datatype.h"

typedef void *MHAL_VENC_DEV_HANDLE;

typedef void *MHAL_VENC_INST_HANDLE;

typedef enum
{
    E_MI_ONE_SLICE = 0,
    E_MI_MULTI_TILE = 1,
    E_MI_MULTI_SLICE = 2,
} MI_VENC_SLICE_MODE_e;

typedef enum
{
    E_MI_VENC_CHNOPS_GET_STREAM = 0,
    E_MI_VENC_CHNOPS_MAX = 1,
} MI_VENC_IMPL_CHNOPS_e;

typedef enum
{
    E_MI_VENC_BASE_CFG_START = 0,
    E_MI_VENC_BASE_MAX_STREAM_CNT = 1,
    E_MI_VENC_BASE_POOL_DATA = 2,
    E_MI_VENC_BASE_RING_POOL_HANDLE = 3,
    E_MI_VENC_BASE_RC_PRIORITY = 4,
    E_MI_VENC_BASE_RC = 5,
    E_MI_VENC_BASE_CROP = 6,
    E_MI_VENC_BASE_CHN_ATTR = 7,
    E_MI_VENC_BASE_FRAME_LOST_STRATEGY = 8,
    E_MI_VENC_BASE_SUPER_FRAME_CFG = 9,
    E_MI_VENC_BASE_USER_DATA = 10,
    E_MI_VENC_BASE_IDX_MAX = 11,
    E_MI_VENC_CFG_START = 256,
    E_MI_VENC_REQUEST_IDR = 257,
    E_MI_VENC_REFERENCE_TYPE = 258,
    E_MI_VENC_INTRA_REFRESH = 259,
    E_MI_VENC_ROI_AREA = 260,
    E_MI_VENC_ROI_QPMAP = 261,
    E_MI_VENC_ROI_BG_FPS = 262,
    E_MI_VENC_GET_AVALIABLE_CUSTMAP = 263,
    E_MI_VENC_APPLY_CUSTMAP = 264,
    E_MI_VENC_ALLOC_CUSTMAP = 265,
    E_MI_VENC_DEFLICKER = 266,
    E_MI_VENC_SET_OUTPUT_PORT_PARAM = 267,
    E_MI_VENC_GET_OUTPUT_PORT_PARAM = 268,
    E_MI_VENC_ENABLE_OUTPUT_PORT = 269,
    E_MI_VENC_DISABLE_OUTPUT_PORT = 270,
    E_MI_VENC_I_SPLIT_CTL = 271,
    E_MI_VENC_DBLK = 272,
    E_MI_VENC_VUI = 273,
    E_MI_VENC_IDX_MAX = 274,
    E_MI_VENC_JPEG_CFG_START = 512,
    E_MI_VENC_JPEG_RESOLUTION = 513,
    E_MI_VENC_JPEG_RC = 514,
    E_MI_VENC_JPEG_RESTART_INTERVAL = 515,
    E_MI_VENC_JPEG_HEADER_REMOVE = 516,
    E_MI_VENC_JPEG_IDX_MAX = 517,
    E_MI_VENC_H264_CFG_START = 768,
    E_MI_VENC_264_VUI = 769,
    E_MI_VENC_264_DBLK = 770,
    E_MI_VENC_264_ENTROPY = 771,
    E_MI_VENC_264_TRANS = 772,
    E_MI_VENC_264_I_SPLIT_CTL = 773,
    E_MI_VENC_264_PROFILE = 774,
    E_MI_VENC_264_IDX_MAX = 775,
    E_MI_VENC_H265_CFG_START = 1024,
    E_MI_VENC_265_VUI = 1025,
    E_MI_VENC_265_DBLK = 1026,
    E_MI_VENC_265_TRANS = 1027,
    E_MI_VENC_265_I_SPLIT_CTL = 1028,
    E_MI_VENC_265_IDX_MAX = 1029,
} MI_VENC_IMPL_CmdType_e;

typedef enum
{
    E_MI_VENC_IMPL_ROI_MODE_ROIAREA = 0,
    E_MI_VENC_IMPL_ROI_MODE_QPMAP = 1,
    E_MI_VENC_IMPL_ROI_MODE_BGFPS = 2,
    E_MI_VENC_IMPL_ROI_MODE_LAMBDAMAP = 3,
} MI_VENC_IMPL_RoiMode_e;

typedef enum
{
    E_MI_VENC_IMPL_INPUT_NORMAL = 0,
    E_MI_VENC_IMPL_INPUT_RING = 1,
    E_MI_VENC_IMPL_INPUT_IMI = 2,
} MI_VENC_IMPL_InputMode_e;

typedef enum
{
    E_MI_VENC_IMPL_FRM_DONE = 0,
    E_MI_VENC_IMPL_BUF_RDY_UNDER_RUN = 1,
    E_MI_VENC_IMPL_BUF_RDY = 2,
    E_MI_VENC_IMPL_SLICE_DONE = 3,
    E_MI_VENC_IMPL_RING_FULL = 4,
    E_MI_VENC_IMPL_OTHERS = 5,
    E_MI_VENC_IMPL_RING_DROP = 6,
    E_MI_VENC_IMPL_RE_ENCODE = 7,
    E_MI_VENC_IMPL_HW_TIMEOUT = 8,
    E_MI_VENC_IMPL_INIT_SEQ = 9,
    E_MI_VENC_IMPL_INSUFF_VLC = 10,
    E_MI_VENC_IMPL_IRQ_STATUS_MAX = 11,
} MI_VENC_IMPL_IrqStatus_e;

typedef enum
{
    E_MI_VENC_IMPL_TASK_NORMAL = 0,
    E_MI_VENC_IMPL_TASK_TIMEOUT = 1,
    E_MI_VENC_IMPL_TASK_RESET = 2,
    E_MI_VENC_IMPL_DEV_HANG = 3,
    E_MI_VENC_IMPL_DEV_PRE_RESET_SUCCEED = 4,
    E_MI_VENC_IMPL_DEV_RESET_SUCCEED = 5,
} MI_VENC_IMPL_ResetStatus_e;

typedef enum
{
    E_MI_VENC_IMPL_Result_DEFAULT = 0,
    E_MI_VENC_IMPL_Result_Requset_I = 1,
    E_MI_VENC_IMPL_Result_INPUT_RING_OVERFLOW = 8388608,
} MI_VENC_IMPL_EncResultStatus_e;

typedef enum
{
    E_MI_VENC_IMPL_REF_TYPE_BASE_IDR = 0,
    E_MI_VENC_IMPL_REF_TYPE_BASE_P_REFTOIDR = 1,
    E_MI_VENC_IMPL_REF_TYPE_BASE_P_REFBYBASE = 2,
    E_MI_VENC_IMPL_REF_TYPE_BASE_P_REFBYENHANCE = 3,
    E_MI_VENC_IMPL_REF_TYPE_ENHANCE_P_REFBYENHANCE = 4,
    E_MI_VENC_IMPL_REF_TYPE_ENHANCE_P_NOTFORREF = 5,
    E_MI_VENC_IMPL_REF_TYPE_BASE_SWITCH_FRAME = 6,
    E_MI_VENC_IMPL_REF_TYPE_MAX = 7,
} MI_VENC_IMPL_REF_TYPE_e;

typedef enum
{
    E_MI_VENC_IMPL_TASK_IDLE = 0,
    E_MI_VENC_IMPL_TASK_BUSY = 1,
    E_MI_VENC_IMPL_TASK_DONE = 2,
    E_MI_VENC_IMPL_TASK_HW_TIMEOUT = 3,
    E_MI_VENC_IMPL_TASK_DROP = 4,
} MI_VENC_IMPL_InstanceStatus_e;

typedef enum
{
    E_MI_VENC_IMPL_FMT_NV12 = 0,
    E_MI_VENC_IMPL_FMT_NV21 = 1,
    E_MI_VENC_IMPL_FMT_YUYV = 2,
    E_MI_VENC_IMPL_FMT_YVYU = 3,
} MI_VENC_IMPL_InputFmt_e;

typedef enum
{
    E_MI_VENC_IMPL_RESET_FAIL = 0,
    E_MI_VENC_IMPL_RESET_SUCCEED = 1,
    E_MI_VENC_IMPL_RESET_WAIT_CB = 2,
} MI_VENC_IMPL_ResetResult_e;

typedef enum
{
    E_MI_VENC_IMPL_PRE_RESET_FAIL = 0,
    E_MI_VENC_IMPL_PRE_RESET_SUCCEED = 1,
    E_MI_VENC_IMPL_PRE_RESET_WAIT_CB = 2,
} MI_VENC_IMPL_PreResetResult_e;

typedef enum
{
    E_MI_VENC_IMPL_UT_DUMP_TYPE_OFF = 0,
    E_MI_VENC_IMPL_UT_DUMP_TYPE_CFG = 1,
    E_MI_VENC_IMPL_UT_DUMP_TYPE_PATTERN = 2,
    E_MI_VENC_IMPL_UT_DUMP_TYPE_ALL = 3,
} MI_VENC_IMPL_UT_DUMP_TYPE_e;

struct MI_VENC_IMPL_UserData_S
{
    MI_U8 *pu8Data;
    MI_U32 u32Len;
};

typedef struct MI_VENC_IMPL_UserData_S MI_VENC_IMPL_UserData_t;

struct MI_VENC_IMPL_ParamSplit_s
{
    MI_BOOL bSplitEnable;
    MI_U32 u32SliceRowCount;
    MI_BOOL bSliceIrqEnable;
    MI_U8 u8SliceNum;
    MI_VENC_SLICE_MODE_e eSliceMode;
};

typedef struct MI_VENC_IMPL_ParamSplit_s MI_VENC_IMPL_ParamSplit_t;

struct MI_VENC_IMPL_MjpegRcInfo_s
{
    MI_VENC_RcMode_e eRcMode;
    MI_U8 u8Qfactor;
    MI_U8 u8MaxQfactor;
    MI_U8 u8MinQfactor;
    MI_U32 u32BitRate;
    MI_U32 u32SrcFrmRateNum;
    MI_U32 u32SrcFrmRateDen;
    MI_S32 s32ChangePos;
    MI_U8 au8YQt[64];
    MI_U8 au8CbCrQt[64];
};

typedef struct MI_VENC_IMPL_MjpegRcInfo_s MI_VENC_IMPL_MjpegRcInfo_t;

struct MI_VENC_IMPL_FrameCfg_s
{
    MI_U32 u32IFrmSizeThr;
    MI_U32 u32PFrmSizeThr;
};

typedef struct MI_VENC_IMPL_FrameCfg_s MI_VENC_IMPL_FrameCfg_t;

struct MI_VENC_IMPL_AllocCustMaps_s
{
    MI_U32 *pu32MaxSize;
    MI_PHY **phyAddr;
};

typedef struct MI_VENC_IMPL_AllocCustMaps_s MI_VENC_IMPL_AllocCustMaps_t;

struct MI_VENC_IMPL_InputBufAlign_s
{
    MI_U32 u32AlignBufW;
    MI_U32 u32AlignBufH;
};

typedef struct MI_VENC_IMPL_InputBufAlign_s MI_VENC_IMPL_InputBufAlign_t;

struct MI_VENC_IMPL_ResolutionAlign_s
{
    MI_U32 u32AlignW;
    MI_U32 u32AlignH;
    MI_U32 u32AlignCropX;
    MI_U32 u32AlignCropY;
    MI_U32 u32AlighRingH420;
    MI_U32 u32AlighRingH422;
    MI_VENC_IMPL_InputBufAlign_t stInputFrame420;
    MI_VENC_IMPL_InputBufAlign_t stInputFrame422;
    MI_VENC_IMPL_InputBufAlign_t stInputRing420;
    MI_VENC_IMPL_InputBufAlign_t stInputRing422;
};

typedef struct MI_VENC_IMPL_ResolutionAlign_s MI_VENC_IMPL_ResolutionAlign_t;

typedef enum
{
    E_MI_VENC_IMPL_DEV_H264 = 0,
    E_MI_VENC_IMPL_DEV_H265 = 1,
    E_MI_VENC_IMPL_DEV_AV1 = 2,
    E_MI_VENC_IMPL_DEV_JPEG = 3,
    E_MI_VENC_IMPL_DEV_MAX = 4,
} MI_VENC_IMPL_Dev_e;

struct MI_VENC_IMPL_ResolutionSpec_s
{
    MI_U32 u32MinWidth;
    MI_U32 u32MinHeight;
    MI_U32 u32MaxWidth;
    MI_U32 u32MaxPixel;
};

typedef struct MI_VENC_IMPL_ResolutionSpec_s MI_VENC_IMPL_ResolutionSpec_t;

struct MI_VENC_IMPL_EXTRA_CAPABILITY_s
{
    MI_BOOL bInputRingSupport;
    MI_BOOL bInputRealtimeSupport;
    MI_U8 u8MaxCountPerChn;
    MI_U8 u8MaxCountPerDev;
    MI_BOOL bParallelChannelInqueue;
    MI_BOOL bGopSupport;
    MI_BOOL bBspRingSupport;
};

typedef struct MI_VENC_IMPL_EXTRA_CAPABILITY_s MI_VENC_IMPL_EXTRA_CAPABILITY_t;

struct MI_VENC_IMPL_DEV_SW_SPEC_s
{
    MI_U32 u32MaxQp;
    MI_U32 u32MinQp;
    MI_S32 s32RelativeQpMax;
    MI_S32 s32RelativeQpMin;
};

typedef struct MI_VENC_IMPL_DEV_SW_SPEC_s MI_VENC_IMPL_DEV_SW_SPEC_t;

struct MI_VENC_IMPL_DevSupport_s
{
    MI_U32 u32CodecType;
};

typedef struct MI_VENC_IMPL_DevSupport_s MI_VENC_IMPL_DevSupport_t;

struct MI_VENC_IMPL_Status_s
{
    MI_VENC_IMPL_IrqStatus_e eIrqSts;
    MI_U64 phyCurrInBuf;
    MI_U64 phyCurrOutBuf;
    MI_U32 u32CurrOutBufSize;
    MHAL_VENC_DEV_HANDLE phDev;
    MI_U8 u8PicQp;
    void *pstTaskInfo;
};

typedef struct MI_VENC_IMPL_Status_s MI_VENC_IMPL_Status_t;

struct MI_VENC_IMPL_Reset_Status_s
{
    MI_VENC_IMPL_ResetStatus_e eResetSts;
    MHAL_VENC_INST_HANDLE phInst;
    MHAL_VENC_DEV_HANDLE phDev;
};

typedef struct MI_VENC_IMPL_Reset_Status_s MI_VENC_IMPL_Reset_Status_t;

struct MI_VENC_IMPL_NextFrameAttr_s
{
    MI_VENC_IMPL_REF_TYPE_e eFrameType;
    MI_U32 u32FrameIdx;
    MI_BOOL bLTRFrame;
};

typedef struct MI_VENC_IMPL_NextFrameAttr_s MI_VENC_IMPL_NextFrameAttr_t;

struct MI_VENC_IMPL_FrameInfo_s
{
    MI_U32 u32HeaderSize;
    MI_U32 u32Psnr;
    MI_U32 u32MseMul256;
    MI_U64 u64Sse;
    void *pDumpInfo;
    MI_U32 u32Intra32x32Count;
    MI_U32 u32Intra16x16Count;
    MI_U32 u32Intra8x8Count;
    MI_U32 u32Intra4x4Count;
    MI_U32 u32Inter32x32Count;
    MI_U32 u32Inter16x16Count;
    MI_U32 u32Inter8x8Count;
    MI_U32 u32InterCount;
    MI_U32 u32SkipCount;
    MI_U32 u32MergeCount;
    MI_U32 u32IntraCount;
    MI_VENC_IMPL_REF_TYPE_e eRefType;
    MI_S32 s32Poc;
    MI_U8 u8PicQp;
    MI_U16 u16SadResult[16];
    MI_U32 u32DropCnt;
    MI_U64 u64TotalEmi;
    MI_U64 u64BsEmi;
    MI_U8 u8SclFrmIdx;
};

typedef struct MI_VENC_IMPL_FrameInfo_s MI_VENC_IMPL_FrameInfo_t;

struct MI_VENC_IMPL_EncResult_s
{
    MI_VENC_IMPL_EncResultStatus_e eStatus;
    MI_U64 phyOutputBuf;
    MI_U64 phyBstStart;
    MI_U32 u32OutputBufUsed;
    void *pUserPtr;
    MI_VENC_IMPL_FrameInfo_t stFrameInfo;
};

typedef struct MI_VENC_IMPL_EncResult_s MI_VENC_IMPL_EncResult_t;

struct MI_VENC_IMPL_Buffer_s
{
    MI_U64 u64phyAddress;
    void *pVirtualAddress;
    MI_U32 u32Size;
    MI_U32 u32Srtide;
};

typedef struct MI_VENC_IMPL_Buffer_s MI_VENC_IMPL_Buffer_t;

struct MI_VENC_IMPL_InternalBuf_s
{
    MI_VENC_IMPL_Buffer_t stChannelBuf;
    MI_VENC_IMPL_Buffer_t stOutputEsRringBuf;
    MI_VENC_IMPL_Buffer_t stTmpOutputEsRringBuf;
};

typedef struct MI_VENC_IMPL_InternalBuf_s MI_VENC_IMPL_InternalBuf_t;

struct MI_VENC_IMPL_UserRcFrameParam_s
{
    MI_U8 u8FrameQP;
    MI_U32 u32PicTargetBits;
};

typedef struct MI_VENC_IMPL_UserRcFrameParam_s MI_VENC_IMPL_UserRcFrameParam_t;

struct MI_VENC_IMPL_Resolution_s
{
    MI_U32 u32Width;
    MI_U32 u32Height;
    MI_VENC_IMPL_InputFmt_e eFmt;
};

typedef struct MI_VENC_IMPL_Resolution_s MI_VENC_IMPL_Resolution_t;

struct MI_VENC_IMPL_InOutBuf_s
{
    MI_S8 s8QpOffset;
    MI_U8 u8HskMode;
    MI_U8 u8RgnAttached;
    MI_U8 u8HskModeWithIfc;
    void *pCmdQ;
    MI_BOOL bRequestI;
    MI_VENC_IMPL_InputMode_e eInputMode;
    MI_U16 u16RingBufHeight;
    MI_U16 u16FrameIdx;
    MI_U32 u32SourceSeqNum;
    MI_U16 u16RingBufStartline;
    MI_U64 phyInputYUVBuf1;
    MI_U64 u64phyInputYUVBuf1End;
    MI_U32 u32InputYUVBuf1Size;
    MI_U32 u32InputYUVBuf1Stride;
    MI_U64 phyInputYUVBuf2;
    MI_U64 u64phyInputYUVBuf2End;
    MI_U32 u32InputYUVBuf2Size;
    MI_U32 u32InputYUVBuf2Stride;
    MI_U64 phyOutputBuf;
    void *pVirtOutputBuf;
    MI_U32 u32OutputBufSize;
    MI_VENC_IMPL_REF_TYPE_e eRefType;
    MI_U32 u32Gradient;
    MI_U32 u32IsoLevel;
    MI_BOOL bForceSkip;
    MI_VENC_IMPL_UserRcFrameParam_t stUserRcFrame;
    MI_VENC_IMPL_Buffer_t stImiBuffer;
    MI_VENC_IMPL_Buffer_t stInputCompressHeaderBuf[2];
    MI_VENC_IMPL_Buffer_t stOutputYuvBuf[2];
    MI_VENC_IMPL_Resolution_t stOutputYuvResolution;
    void *pstTaskInfo;
};

typedef struct MI_VENC_IMPL_InOutBuf_s MI_VENC_IMPL_InOutBuf_t;

struct MI_VENC_IMPL_AddOutBuf_s
{
    MI_U64 phyOutBuff;
    MI_U32 u32OutBuffSize;
};

typedef struct MI_VENC_IMPL_AddOutBuf_s MI_VENC_IMPL_AddOutBuf_t;

struct MHAL_VENC_IMPL_DumpBuffer_s
{
    MI_VENC_IMPL_UT_DUMP_TYPE_e eMiVencImplUtDumpType;
    MI_U8 u8FilePath[64];
};

typedef struct MHAL_VENC_IMPL_DumpBuffer_s MHAL_VENC_IMPL_DumpBuffer_t;

struct MHAL_VENC_IMPL_Penalty_s
{
    MI_S16 s16Intra4x4Penalty;
    MI_S16 s16Intra8x8Penalty;
    MI_S16 s16Intra16x16Penalty;
    MI_S16 s16Intra32x32Penalty;
    MI_S16 s16Inter8x8Penalty;
    MI_S16 s16Inter16x16Penalty;
    MI_S16 s16Inter32x32Penalty;
    MI_S16 s16Skip8x8Penalty;
    MI_S16 s16Skip16x16Penalty;
    MI_S16 s16Skip32x32Penalty;
    MI_U64 u64ChangeMask;
};

typedef struct MHAL_VENC_IMPL_Penalty_s MHAL_VENC_IMPL_Penalty_t;

struct MHAL_VENC_ProcDebugParams_s
{
    MI_S8 s8IfbcLevel;
    MI_S8 s8HvsLevel;
    MI_S8 s8CuIncDeltaQp;
    MI_S8 s8CuDecDeltaQp;
    MI_S8 s8LambdaCalAlg;
    MI_S8 s8LambdaFactorI;
    MI_S8 s8LambdaFactorP;
    MI_S8 s8DeflickerEnable;
    MI_S8 s8DeflickerRcMinIntraBitRatio;
    MI_S8 s8DeflickerHwLevel;
    MI_S8 s8DeflickerRcMinIntraBitRatioEx;
    MI_S8 s8DeflickerRcMaxIntraBitDecQp;
    MI_S8 s8DeflickerRcMaxIntraBitIncQp;
    MI_S8 s8BitTolerance;
    MI_S8 s8VbvBufferInitLevel;
    MI_S32 s32VbvBufferSize;
    MI_S8 s8IntitalQp;
    MI_S8 s8MaxIncQp;
    MI_S8 s8MaxDecQp;
    MI_S8 s8AdvanceOptions;
    MI_S8 s8IBitReferPeriod;
    MI_S8 s8MDResponseSpeed;
    MI_S8 s8MDDownSpeedRatio;
    MI_S8 s8StillBRCompensate;
    MI_S8 s8QualityStyle;
    MI_S8 s8DefloatMode;
    MI_U8 u8SkipPenaltStren;
    MI_U8 u8DefloatSensitivity;
    MI_U8 u8DefloatInternalMvFrameCnt;
    MI_S64 s64ChangeMask;
};

typedef struct MHAL_VENC_ProcDebugParams_s MHAL_VENC_ProcDebugParams_t;

struct MHAL_VENC_IMPL_Scalinglist_s
{
    MI_S32 s32Scalinglist;
    MI_S32 s32InputRamdomScalinglist;
    unsigned char scalinglist_intra4x4_luma[16];
    unsigned char scalinglist_inter4x4_luma[16];
    unsigned char scalinglist_intra8x8_luma[64];
    unsigned char scalinglist_inter8x8_luma[64];
    unsigned char scalinglist_intra4x4_chroma[16];
    unsigned char scalinglist_inter4x4_chroma[16];
    unsigned char scalinglist_intra8x8_chroma[64];
    unsigned char scalinglist_inter8x8_chroma[64];
    unsigned char scalinglist_intra16x16_32x32[64];
    unsigned char scalinglist_inter16x16_32x32[64];
};

typedef struct MHAL_VENC_IMPL_Scalinglist_s MHAL_VENC_IMPL_Scalinglist_t;

void MI_VENC_IMPL_Insmod(void);

void MI_VENC_IMPL_Rmmod(void);

void MI_VENC_IMPL_Init(void);

void MI_VENC_IMPL_DeInit(void);

MI_S32 MI_VENC_IMPL_CreateChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr);

MI_S32 MI_VENC_IMPL_DupChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_S32 MI_VENC_IMPL_DestroyChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_S32 MI_VENC_IMPL_ResetChn(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_S32 MI_VENC_IMPL_StartRecvPic(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_S32 MI_VENC_IMPL_StartRecvPicEx(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RecvPicParam_t *pstRecvParam);

MI_S32 MI_VENC_IMPL_StopRecvPic(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn);

MI_S32 MI_VENC_IMPL_Query(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnStat_t *pstStat);

MI_S32 MI_VENC_IMPL_SetChnAttr(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_ChnAttr_t *pstAttr);

MI_S32 MI_VENC_IMPL_GetStream(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream, MI_S32 s32MilliSec);

MI_S32 MI_VENC_IMPL_ReleaseStream(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_Stream_t *pstStream);

MI_S32 MI_VENC_IMPL_ReleaseFrame(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_HANDLE hHandle);

MI_BOOL MI_VENC_IMPL_IsRingPoolHandle(MI_HANDLE hHandle);

void MI_VENC_IMPL_StreamTaken(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_U32 u32Length);

MI_S32 MI_VENC_IMPL_InitDev(MI_VENC_DEV VeDev, MI_VENC_InitParam_t *pstInitParam);

MI_S32 MI_VENC_IMPL_DeInitDev(MI_VENC_DEV VeDev);

void MI_VENC_IMPL_UpdateStatTimeInfo(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_CHNOPS_e eOps, MI_U32 u32PipelinelatencyInUS);

MI_S32 MI_VENC_IMPL_SetParams(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_CmdType_e eType, void *pstParams);

MI_S32 MI_VENC_IMPL_GetParams(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_IMPL_CmdType_e eType, void *pstParams);

MI_S32 MI_VENC_IMPL_SetParamScalinglist(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MHAL_VENC_IMPL_Scalinglist_t *pstImplScalinglist);

MI_S32 MI_VENC_IMPL_SetParamDumpBuffer(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MHAL_VENC_IMPL_DumpBuffer_t *pstDumpBuffer);

MI_S32 MI_VENC_IMPL_GetPollData(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, void **pPrivate, MI_S32 s32Fd);

MI_S32 MI_VENC_IMPL_GetDefaultDevMaxResolution(MI_VENC_DEV VeDev, MI_U32 *pu32MaxWidth, MI_U32 *pu32MaxHeight);

MI_S32 MI_VENC_IMPL_GetParamRcAdvance(MI_VENC_DEV VeDev, MI_VENC_CHN VeChn, MI_VENC_RcMode_e eRcMode, MI_VENC_RcParam_t *pstRcParam);

#endif
