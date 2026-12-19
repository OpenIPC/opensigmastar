#ifndef _CHIP_COMMON_VCODEC_DRV_PUB_MHAL_VDEC_H_
#define _CHIP_COMMON_VCODEC_DRV_PUB_MHAL_VDEC_H_

#include "../../../../include/common/mhal_common.h"
#include "mhal_vcodec.h"

typedef enum
{
    E_MHAL_VDEC_MOD_TYPE_264E = 0,
    E_MHAL_VDEC_MOD_TYPE_265E = 1,
    E_MHAL_VDEC_MOD_TYPE_MAX = 2,
} MHAL_VDEC_ModeType_e;

typedef enum
{
    E_MHAL_VDEC_FMT_NV12 = 0,
    E_MHAL_VDEC_FMT_NV21 = 1,
    E_MHAL_VDEC_FMT_YUYV = 2,
    E_MHAL_VDEC_FMT_YVYU = 3,
} MHAL_VDEC_OutputFmt_e;

typedef enum
{
    E_MHAL_VDEC_INPUT_INTERRUPT = 0,
    E_MHAL_VDEC_INPUT_PIC_END = 1,
} MHAL_VDEC_InputMode_e;

typedef enum
{
    E_MHAL_VDEC_REC_REF_RING_MODE_OFF = 0,
    E_MHAL_VDEC_REC_REF_RING_MODE_SHORTTERM = 1,
    E_MHAL_VDEC_REC_REF_RING_MODE_LONGTERM = 2,
} MHAL_VDEC_RecRefRingMode_e;

typedef enum
{
    E_MHAL_VDEC_SKIP_NONE = 0,
    E_MHAL_VDEC_SKIP_NON_IRAP = 1,
    E_MHAL_VDEC_SKIP_NON_REF = 2,
} MHAL_VDEC_SkipMode_e;

typedef enum
{
    E_MHAL_VDEC_Result_SUCCESS = 0,
    E_MHAL_VDEC_Result_WARN_INIT_SEQ_VCL_NOT_FOUND = 1,
    E_MHAL_VDEC_Result_WARN_MISSING_REFERENCE_PICTURE = 2,
    E_MHAL_VDEC_Result_WARN_WRONG_TEMPORAL_ID = 4,
    E_MHAL_VDEC_Result_WARN_WRONG_FRAME_NUM = 8,
    E_MHAL_VDEC_Result_WARN_ERROR_PICTURE_IS_REFERENCED = 16,
    E_MHAL_VDEC_Result_WARN_OVER_PROFILE = 32,
    E_MHAL_VDEC_Result_WARN_OVER_LEVEL = 64,
    E_MHAL_VDEC_Result_WARN_REFERENCE_FRAME_CNT_OVERFLOW = 128,
    E_MHAL_VDEC_Result_WARN_OTHER = 65536,
    E_MHAL_VDEC_Result_ERROR_INIT_SEQ_SPS_NOT_FOUND = 131072,
    E_MHAL_VDEC_Result_ERROR_DEC_PIC_VCL_NOT_FOUND = 131073,
    E_MHAL_VDEC_Result_ERROR_NO_VALID_SLICE_IN_AU = 131074,
    E_MHAL_VDEC_Result_ERROR_INPLACE_V = 131075,
    E_MHAL_VDEC_Result_ERROR_TIMEOUT = 131076,
    E_MHAL_VDEC_Result_ERROR_TIMEOUT_VCPU = 131077,
    E_MHAL_VDEC_Result_ERROR_OVER_MULTISLICE_NUM = 131078,
    E_MHAL_VDEC_Result_ERROR_OTHER = 1048575,
} MHAL_VDEC_DecResultStatus_e;

typedef VOID *MHAL_VDEC_DEV_HANDLE;

typedef VOID *MHAL_VDEC_INST_HANDLE;

enum
{
    E_MHAL_VDEC_264_RESOLUTION = 0x80000000,
    E_MHAL_VDEC_265_RESOLUTION = 0x80010000,
    E_MHAL_VDEC_IDX = 0x80020000,
    E_MHAL_VDEC_REC_REF_RING,
    E_MHAL_VDEC_CLK,
    E_MHAL_VDEC_MMA_CB,
    E_MHAL_VDEC_INPUT_MODE,
    E_MHAL_VDEC_MAX_DECODE_RESOLUTION,
    E_MHAL_VDEC_CLK_2NDPU,
    E_MHAL_VDEC_SET_FW_PATH,
    E_MHAL_VDEC_ISR_CB,
    E_MHAL_VDEC_HW_RESET,
    E_MHAL_VDEC_OUTPUT_SCALE,
    E_MHAL_VDEC_DEV_HW_PRERESET,
    E_MHAL_VDEC_RESET_CB,
    E_MHAL_VDEC_DEV_MAX_SRAM_SIZE,
    E_MHAL_VDEC_DEV_SUPPORT,
    E_MHAL_VDEC_IDX_MAX,
};

typedef MS_U32 MHAL_VDEC_IDX;

struct MHAL_VDEC_Resoluton_s
{
    MHAL_VCODEC_Version_t stVerCtl;
    MS_U32 u32Width;
    MS_U32 u32Height;
    MHAL_VDEC_OutputFmt_e eFmt;
};

typedef struct MHAL_VDEC_Resoluton_s MHAL_VDEC_Resoluton_t;

struct MHAL_VDEC_InternalBuf_s
{
    MHAL_VCODEC_Version_t stVerCtl;
    MS_U8 *pu8IntrAlVirBuf;
    MS_U64 phyIntrAlPhyBuf;
    MS_U32 u32IntrAlBufSize;
    MS_U64 phyIntrRefPhyBuf;
    MS_U32 u32IntrRefBufSize;
    MS_U32 u32RefBufNum;
    MHAL_VCODEC_Buffer_t stRefBuf[6];
    MHAL_VCODEC_Buffer_t stMfcodec;
};

typedef struct MHAL_VDEC_InternalBuf_s MHAL_VDEC_InternalBuf_t;

struct MHAL_VDEC_InOutBuf_s
{
    MHAL_VCODEC_Version_t stVerCtl;
    MS_BOOL bEnableTileMode;
    MS_BOOL bRepeatFrame;
    MHAL_VDEC_SkipMode_e eSkipMode;
    MHAL_VCODEC_Buffer_t stInputBSBuf1;
    MHAL_VCODEC_Buffer_t stInputBSBuf2;
    MHAL_VCODEC_Buffer_t stOutputYUVBufY;
    MHAL_VCODEC_Buffer_t stOutputYUVBufCb;
    MHAL_VCODEC_Buffer_t stOutputYUVBufCr;
    MHAL_VDEC_Resoluton_t stOutputRes;
    MHAL_VCODEC_Rect_t stCropRect;
    MHAL_VCODEC_ImiInfo_t stImiInfo;
};

typedef struct MHAL_VDEC_InOutBuf_s MHAL_VDEC_InOutBuf_t;

struct MHAL_VDEC_DecodedFrmInfo_s
{
    MS_U32 u32NalType;
    MS_BOOL bUsedLongtermRef;
    MS_U32 u32ErrMBNum;
    MS_U32 u32TotMBNum;
    MS_U32 u32FrmStartPos;
    MS_U32 u32FrmEndPos;
    MS_S32 s32FrmDecodedIdx;
    MS_S32 s32FrmDisplayIdx;
};

typedef struct MHAL_VDEC_DecodedFrmInfo_s MHAL_VDEC_DecodedFrmInfo_t;

struct MHAL_VDEC_DecResult_s
{
    MHAL_VCODEC_Version_t stVerCtl;
    MHAL_VDEC_DecResultStatus_e eStatus;
    MS_U32 u32SeqChanged;
    MHAL_VCODEC_Rect_t stDecRect;
    MHAL_VCODEC_Rect_t stDispRect;
    MS_U32 decPicWidth;
    MS_U32 decPicHeight;
    MS_U32 dispPicWidth;
    MS_U32 dispPicHeight;
    MS_U32 phyBSRdPtr;
    MS_U32 phyBSWrPtr;
    MHAL_VCODEC_Buffer_t stOutputYUVBufY;
    MHAL_VCODEC_Buffer_t stOutputYUVBufCb;
    MHAL_VCODEC_Buffer_t stOutputYUVBufCr;
    MHAL_VDEC_DecodedFrmInfo_t stDecodedInfo;
};

typedef struct MHAL_VDEC_DecResult_s MHAL_VDEC_DecResult_t;

struct MHAL_VDEC_RecRefRing_s
{
    MHAL_VCODEC_Version_t stVerCtl;
    MHAL_VDEC_RecRefRingMode_e eRecRefRingMode;
    MS_U32 u32MaxVerticalMV;
};

typedef struct MHAL_VDEC_RecRefRing_s MHAL_VDEC_RecRefRing_t;

struct MHAL_VDEC_AddInBuf_s
{
    MS_U64 phyInBuff;
    MS_U32 u32InBuffSize;
};

typedef struct MHAL_VDEC_AddInBuf_s MHAL_VDEC_AddInBuf_t;

struct MHAL_VDEC_BSBuf_s
{
    MHAL_VCODEC_Version_t stVerCtl;
    MS_U64 u64BSBufPhyAddr;
    MS_U32 u32BSBufVirAddr;
    MS_U32 u32BSBufSize;
    MS_U32 u32BSBufRdPtr;
    MS_U32 u32BSBufWrPtr;
    MS_U32 u32BSBufRoom;
};

typedef struct MHAL_VDEC_BSBuf_s MHAL_VDEC_BSBuf_t;

struct MHAL_VDEC_InPutMode_s
{
    MHAL_VCODEC_Version_t stVerCtl;
    MHAL_VDEC_InputMode_e eInputMode;
};

typedef struct MHAL_VDEC_InPutMode_s MHAL_VDEC_InPutMode_t;

struct MHAL_VDEC_OUTPUT_SCALE_s
{
    MHAL_VCODEC_Version_t stVerCtl;
    MS_BOOL bEnableScale;
    MS_U32 u32ScaleWidth;
    MS_U32 u32ScaleHeight;
};

typedef struct MHAL_VDEC_OUTPUT_SCALE_s MHAL_VDEC_OUTPUT_SCALE_t;

struct MHAL_VDEC_SequenceInfo_s
{
    MHAL_VCODEC_Version_t stVerCtl;
    MS_U32 u32PicWidth;
    MS_U32 u32PicHeight;
    MHAL_VCODEC_Rect_t stPicCropRect;
    MS_U32 u32FrmRateNum;
    MS_U32 u32FrmRateDen;
    MS_S32 s32Profile;
    MS_S32 s32Level;
    MS_U8 u8Tier;
    MS_U8 u8Interlace;
    MS_U64 u64BSBufPhyAddr;
    MS_U32 u32BSBufVirAddr;
    MS_U32 u32BSBufSize;
    MS_U32 u32BSUpdateSize;
    MS_U32 u32BSRdPtr;
    MS_U32 u32BSWrPtr;
    MS_U32 u32SequenceNo;
    MS_U32 u32LinearFrmBufCount;
    MS_U32 u32RefRecFrmBufCount;
    MHAL_VDEC_DecResultStatus_e eStatus;
};

typedef struct MHAL_VDEC_SequenceInfo_s MHAL_VDEC_SequenceInfo_t;

struct MHAL_VDEC_OpenInfo_s
{
    MHAL_VCODEC_Version_t stVerCtl;
    MHAL_VDEC_BSBuf_t stBSBuf;
    MS_BOOL bCustomDpbDisable;
    MS_U32 u32MaxRefNum;
};

typedef struct MHAL_VDEC_OpenInfo_s MHAL_VDEC_OpenInfo_t;

#endif
