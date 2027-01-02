#ifndef _I2M_MHAL_VENC_H_
#define _I2M_MHAL_VENC_H_

typedef unsigned char MS_U8;
typedef unsigned short MS_U16;
typedef unsigned int MS_U32;
typedef unsigned long long MS_U64;
typedef signed char MS_S8;
typedef short MS_S16;
typedef int MS_S32;
typedef unsigned char MS_BOOL;
typedef void VOID;

typedef enum
{
    MHAL_SUCCESS = 0,
    E_MHAL_ERR_ILLEGAL_PARAM = 3,
    E_MHAL_ERR_NULL_PTR = 6,
    E_MHAL_ERR_NOT_SUPPORT = 8,
    E_MHAL_ERR_NOT_PERM = 9,
    E_MHAL_ERR_NOMEM = 12,
    E_MHAL_ERR_BUF_FULL = 15,
    E_MHAL_ERR_BADADDR = 17,
    E_MHAL_ERR_BUSY = 18,
} MHAL_ErrCode_e;

typedef enum
{
    E_MHAL_VENC_IDX = 0x80030000,
    E_MHAL_VENC_HW_IRQ_NUM = 0x80030001,
    E_MHAL_VENC_HW_CMDQ_BUF_LEN = 0x80030002,
    E_MHAL_VENC_HW_RESOLUTION_ALIGN = 0x80030003,
    E_MHAL_VENC_IDX_STREAM_ON = 0x80030004,
    E_MHAL_VENC_IDX_STREAM_OFF = 0x80030005,
    E_MHAL_VENC_PARTIAL_NOTIFY = 0x80030006,
    E_MHAL_VENC_FRAME_CFG = 0x8003000c,
    E_MHAL_VENC_HW_RESOLUTION_SPEC = 0x8003000e,
    E_MHAL_VENC_EXTRA_CAPABILITY = 0x8003001a,
    E_MHAL_VENC_MD_INFO = 0x8003001b,
    E_MHAL_VENC_IDX_MAX = 0x8003001c,
    E_MHAL_VENC_JPEG_IDX = 0x80020000,
    E_MHAL_VENC_JPEG_RESOLUTION = 0x80020001,
    E_MHAL_VENC_JPEG_CROP = 0x80020002,
    E_MHAL_VENC_JPEG_RC = 0x80020003,
    E_MHAL_VENC_JPEG_RESTART_INTERVAL = 0x80020004,
    E_MHAL_VENC_JPEG_HEADER_REMOVE = 0x80020005,
} MHAL_VENC_Idx_e;

typedef enum
{
    E_MHAL_VENC_RC_MODE_H264CBR = 1,
    E_MHAL_VENC_RC_MODE_H264VBR = 2,
    E_MHAL_VENC_RC_MODE_H264FIXQP = 3,
    E_MHAL_VENC_RC_MODE_H265CBR = 4,
    E_MHAL_VENC_RC_MODE_H265VBR = 5,
    E_MHAL_VENC_RC_MODE_H265FIXQP = 6,
    E_MHAL_VENC_RC_MODE_JPEGFIXQP = 7,
    E_MHAL_VENC_RC_MODE_JPEGCBR = 8,
    E_MHAL_VENC_RC_MODE_MAX = 9,
} MHAL_VENC_RCMode_e;

typedef enum
{
    E_MHAL_VENC_FMT_NV12 = 0,
    E_MHAL_VENC_FMT_NV21 = 1,
    E_MHAL_VENC_FMT_YUYV = 2,
    E_MHAL_VENC_FMT_YVYU = 3,
} MHAL_VENC_InputFmt_e;

typedef enum
{
    E_MHAL_VENC_FRM_DONE = 0,
    E_MHAL_VENC_BUF_RDY_UNDER_RUN = 1,
    E_MHAL_VENC_BUF_RDY = 2,
    E_MHAL_VENC_SLICE_DONE = 3,
    E_MHAL_VENC_RING_FULL = 4,
    E_MHAL_VENC_OTHERS = 5,
    E_MHAL_VENC_RING_DROP = 6,
    E_MHAL_VENC_RE_ENCODE = 7,
} MHAL_VENC_IrqStatus_e;

typedef enum
{
    E_MHAL_VENC_INPUT_NORMAL = 0,
    E_MHAL_VENC_INPUT_HANDSHAKE = 1,
    E_MHAL_VENC_INPUT_RING = 2,
    E_MHAL_VENC_INPUT_IMI = 3,
    E_MHAL_VENC_INPUT_EMI = 4,
} MHAL_VENC_InputMode_e;

typedef enum
{
    E_MHAL_VENC_TASK_IDLE = 0,
    E_MHAL_VENC_TASK_BUSY = 1,
    E_MHAL_VENC_TASK_DONE = 2,
    E_MHAL_VENC_TASK_HW_TIMEOUT = 3,
    E_MHAL_VENC_TASK_DROP = 4,
} MHAL_VENC_InstanceStatus_e;

struct MHAL_VENC_Version_s
{
    MS_U32 u32Size;
    union
    {
        struct
        {
            MS_U8 u8VersionMajor;
            MS_U8 u8VersionMinor;
            MS_U8 u8Revision;
            MS_U8 u8Step;
        } s;
        MS_U32 u32Version;
    };
};

typedef struct MHAL_VENC_Version_s MHAL_VENC_Version_t;

typedef void MHAL_VENC_Param_t;

struct MHAL_VENC_PARAM_Int_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_U32 u32Val;
};

typedef struct MHAL_VENC_PARAM_Int_s MHAL_VENC_ParamInt_t;

typedef VOID *MHAL_VENC_DEV_HANDLE;

typedef VOID *MHAL_VENC_INST_HANDLE;

typedef MS_U32 MHAL_VENC_IDX;

struct MHAL_VENC_Rect_s
{
    MS_U32 u32X;
    MS_U32 u32Y;
    MS_U32 u32W;
    MS_U32 u32H;
};

typedef struct MHAL_VENC_Rect_s MHAL_VENC_Rect_t;

struct MHAL_VENC_Buffer_s
{
    MS_U64 u64phyAddress;
    void *pVirtualAddress;
    MS_U32 u32Size;
    MS_U32 u32Srtide;
};

typedef struct MHAL_VENC_Buffer_s MHAL_VENC_Buffer_t;

struct MHAL_VENC_H264Cbr_s
{
    MS_U32 u32Gop;
    MS_U32 u32StatTime;
    MS_U32 u32SrcFrmRateNum;
    MS_U32 u32SrcFrmRateDen;
    MS_U32 u32BitRate;
    MS_U32 u32FluctuateLevel;
};

typedef struct MHAL_VENC_H264Cbr_s MHAL_VENC_H264Cbr_t;

struct MHAL_VENC_H264Vbr_s
{
    MS_U32 u32Gop;
    MS_U32 u32StatTime;
    MS_U32 u32SrcFrmRateNum;
    MS_U32 u32SrcFrmRateDen;
    MS_U32 u32MaxBitRate;
    MS_U32 u32MaxQp;
    MS_U32 u32MinQp;
};

typedef struct MHAL_VENC_H264Vbr_s MHAL_VENC_H264Vbr_t;

struct MHAL_VENC_H264FixQp_s
{
    MS_U32 u32Gop;
    MS_U32 u32SrcFrmRateNum;
    MS_U32 u32SrcFrmRateDen;
    MS_U32 u32IQp;
    MS_U32 u32PQp;
};

typedef struct MHAL_VENC_H264FixQp_s MHAL_VENC_H264FixQp_t;

struct MHAL_VENC_MjpegFixQp_s
{
    MS_U32 u32Qfactor;
    MS_U8 u8YQt[64];
    MS_U8 u8CbCrQt[64];
};

typedef struct MHAL_VENC_MjpegFixQp_s MHAL_VENC_MjpegFixQp_t;

struct MHAL_VENC_MjpegCbr_s
{
    MS_U32 u32BitRate;
    MS_U8 u8YQt[64];
    MS_U8 u8CbCrQt[64];
    MS_U32 u32SrcFrmRateNum;
    MS_U32 u32SrcFrmRateDen;
    MS_U32 u32MaxQfactor;
    MS_U32 u32MinQfactor;
};

typedef struct MHAL_VENC_MjpegCbr_s MHAL_VENC_MjpegCbr_t;

struct MHAL_VENC_H265Cbr_s
{
    MS_U32 u32Gop;
    MS_U32 u32StatTime;
    MS_U32 u32SrcFrmRateNum;
    MS_U32 u32SrcFrmRateDen;
    MS_U32 u32BitRate;
    MS_U32 u32FluctuateLevel;
};

typedef struct MHAL_VENC_H265Cbr_s MHAL_VENC_H265Cbr_t;

struct MHAL_VENC_H265Vbr_s
{
    MS_U32 u32Gop;
    MS_U32 u32StatTime;
    MS_U32 u32SrcFrmRateNum;
    MS_U32 u32SrcFrmRateDen;
    MS_U32 u32MaxBitRate;
    MS_U32 u32MaxQp;
    MS_U32 u32MinQp;
};

typedef struct MHAL_VENC_H265Vbr_s MHAL_VENC_H265Vbr_t;

struct MHAL_VENC_H265FixQp_s
{
    MS_U32 u32Gop;
    MS_U32 u32SrcFrmRateNum;
    MS_U32 u32SrcFrmRateDen;
    MS_U32 u32IQp;
    MS_U32 u32PQp;
};

typedef struct MHAL_VENC_H265FixQp_s MHAL_VENC_H265FixQp_t;

struct MHAL_VENC_RcInfo_s
{
    MHAL_VENC_Version_t stVerCtl;
    MHAL_VENC_RCMode_e eRcMode;
    union
    {
        MHAL_VENC_H264Cbr_t stAttrH264Cbr;
        MHAL_VENC_H264Vbr_t stAttrH264Vbr;
        MHAL_VENC_H264FixQp_t stAttrH264FixQp;
        MHAL_VENC_H265Cbr_t stAttrH265Cbr;
        MHAL_VENC_H265Vbr_t stAttrH265Vbr;
        MHAL_VENC_H265FixQp_t stAttrH265FixQp;
        MHAL_VENC_MjpegFixQp_t stAttrMJPGFixQp;
        MHAL_VENC_MjpegCbr_t stAttrMJPGCbr;
    };
    MS_U32 au32ThrdI[1];
    MS_U32 au32ThrdP[1];
    MS_U32 u32RowQpDelta;
    MS_U8 *pu8PerceptureQpMap;
};

typedef struct MHAL_VENC_RcInfo_s MHAL_VENC_RcInfo_t;

struct MHAL_VENC_RestartInterval_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_U16 u32RestartIntervalRowCount;
};

typedef struct MHAL_VENC_RestartInterval_s MHAL_VENC_RestartInterval_t;

struct MHAL_VENC_Resoluton_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_U32 u32Width;
    MS_U32 u32Height;
    MHAL_VENC_InputFmt_e eFmt;
};

typedef struct MHAL_VENC_Resoluton_s MHAL_VENC_Resoluton_t;

struct MHAL_VENC_CropCfg_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_BOOL bEnable;
    MHAL_VENC_Rect_t stRect;
};

typedef struct MHAL_VENC_CropCfg_s MHAL_VENC_CropCfg_t;

struct MHAL_VENC_FrameCfg_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_S8 s8QpOffset;
    MS_U32 u32IFrmSizeThr;
    MS_U32 u32PFrmSizeThr;
};

typedef struct MHAL_VENC_FrameCfg_s MHAL_VENC_FrameCfg_t;

struct MHAL_VENC_InternalBuf_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_U8 *pu8IntrAlVirBuf;
    MS_U64 phyIntrAlPhyBuf;
    MS_U32 u32IntrAlBufSize;
    MS_U64 phyIntrRefPhyBuf;
    MS_U32 u32IntrRefBufSize;
    MS_U32 u32RefBufNum;
    MHAL_VENC_Buffer_t stRefBuf[6];
    MHAL_VENC_Buffer_t stMfcodec;
};

typedef struct MHAL_VENC_InternalBuf_s MHAL_VENC_InternalBuf_t;

struct MHAL_VENC_PartialNotify_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_U32 u32NotifySize;
    void (*notifyFunc)(long unsigned int, long unsigned int, long unsigned int, short unsigned int);
};

typedef struct MHAL_VENC_PartialNotify_s MHAL_VENC_PartialNotify_t;

struct MHAL_VENC_JpeHeaderRemove_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_BOOL bEnable;
};

typedef struct MHAL_VENC_JpeHeaderRemove_s MHAL_VENC_JpeHeaderRemove_t;

typedef enum
{
    E_MHAL_VENC_REF_TYPE_BASE_IDR = 0,
    E_MHAL_VENC_REF_TYPE_BASE_P_REFTOIDR = 1,
    E_MHAL_VENC_REF_TYPE_BASE_P_REFBYBASE = 2,
    E_MHAL_VENC_REF_TYPE_BASE_P_REFBYENHANCE = 3,
    E_MHAL_VENC_REF_TYPE_ENHANCE_P_REFBYENHANCE = 4,
    E_MHAL_VENC_REF_TYPE_ENHANCE_P_NOTFORREF = 5,
    E_MHAL_VENC_REF_TYPE_MAX = 6,
} MHAL_VENC_REF_TYPE_e;

struct MHAL_VENC_FrameInfo_s
{
    MS_U32 u32HeaderSize;
    MS_U32 u32Psnr;
    MS_U32 u32MseMul256;
    MS_U64 u64Sse;
    VOID *pDumpInfo;
    MS_U32 u32IntraCount;
    MS_U32 u32InterCount;
    MS_U32 u32SkipCount;
    MS_U32 u32MergeCount;
    MHAL_VENC_REF_TYPE_e eRefType;
};

typedef struct MHAL_VENC_FrameInfo_s MHAL_VENC_FrameInfo_t;

struct MHAL_VENC_InOutBuf_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_U32 *pu32RegBase0;
    MS_U32 *pu32RegBase1;
    VOID *pCmdQ;
    MS_BOOL bRequestI;
    MHAL_VENC_InputMode_e eInputMode;
    MS_U16 u16RingBufHeight;
    MS_U16 u16FrameIdx;
    MS_U16 u16RingBufStartline;
    MS_U16 u16InputSource;
    MS_U64 phyInputYUVBuf1;
    MS_U64 u64phyInputYUVBuf1End;
    MS_U32 u32InputYUVBuf1Size;
    MS_U32 u32InputYUVBuf1Stride;
    MS_U64 phyInputYUVBuf2;
    MS_U64 u64phyInputYUVBuf2End;
    MS_U32 u32InputYUVBuf2Size;
    MS_U32 u32InputYUVBuf2Stride;
    MS_U64 phyInputYUVBuf3;
    MS_U32 u32InputYUVBuf3Size;
    MS_U32 u32InputYUVBuf3Stride;
    MS_U64 phyOutputBuf;
    MS_U64 virtOutputBuf;
    MS_U32 u32OutputBufSize;
    MS_U64 phyOutputBuf2nd;
    MS_U64 virtOutputBuf2nd;
    MS_U32 u32OutputBufSize2nd;
    MS_S32 (*pFlushCacheCb)(VOID *, MS_U32);
    MHAL_VENC_REF_TYPE_e eRefType;
    MS_U32 u32Gardient;
};

typedef struct MHAL_VENC_InOutBuf_s MHAL_VENC_InOutBuf_t;

typedef enum
{
    E_MHAL_VENC_Result_DEFAULT = 0,
    E_MHAL_VENC_Result_FORCE_I = 1,
    E_MHAL_VENC_Result_INPUT_RING_OVERFLOW = 8388608,
    E_MHVE_FLAGS_SOP = 1073741824,
    E_MHVE_FLAGS_EOP = -2147483647 - 1,
} MHAL_VENC_EncResultStatus_e;

struct MHAL_VENC_EncResult_s
{
    MHAL_VENC_Version_t stVerCtl;
    MHAL_VENC_EncResultStatus_e eStatus;
    MS_U64 phyOutputBuf;
    MS_U32 u32OutputBufUsed;
    VOID *pUserPtr;
    MHAL_VENC_FrameInfo_t stFrameInfo;
};

typedef struct MHAL_VENC_EncResult_s MHAL_VENC_EncResult_t;

struct MHAL_VENC_ResolutionAlign_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_U32 u32AlignW;
    MS_U32 u32AlignH;
    MS_U32 u32AlignCropX;
    MS_U32 u32AlignCropY;
    MS_U32 u32AlignCropW;
    MS_U32 u32AlignCropH;
    MS_U32 u32AlignBufW;
    MS_U32 u32AlignBufH;
};

typedef struct MHAL_VENC_ResolutionAlign_s MHAL_VENC_ResolutionAlign_t;

struct MHAL_VENC_ResolutionSpec_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_U32 u32MinWidth;
    MS_U32 u32MinHeight;
    MS_U32 u32MaxWidth;
    MS_U32 u32MaxPixel;
};

typedef struct MHAL_VENC_ResolutionSpec_s MHAL_VENC_ResolutionSpec_t;

struct MHAL_VENC_EXTRA_CAPABILITY_s
{
    MHAL_VENC_Version_t stVerCtl;
    MS_BOOL bExternalRingSupport;
    MS_BOOL bNeedPadding;
    MS_BOOL bImiSupport;
    MS_U32 u32ImiMaxWidth420;
    MS_U32 u32ImiMaxWidth422;
};

typedef struct MHAL_VENC_EXTRA_CAPABILITY_s MHAL_VENC_EXTRA_CAPABILITY_t;

struct MHAL_VENC_EncStatus_s
{
    MHAL_VENC_IrqStatus_e eEncSts;
    MS_U64 phyCurrInBuf;
    MS_U64 phyCurrOutBuf;
    MS_U32 u32CurrOutBufSize;
    MHAL_VENC_INST_HANDLE phInst;
};

typedef struct MHAL_VENC_EncStatus_s MHAL_VENC_EncStatus_t;

struct MHAL_VENC_AddOutBuf_s
{
    MS_U64 phyOutBuff;
    MS_U32 u32OutBuffSize;
};

typedef struct MHAL_VENC_AddOutBuf_s MHAL_VENC_AddOutBuf_t;

#endif
