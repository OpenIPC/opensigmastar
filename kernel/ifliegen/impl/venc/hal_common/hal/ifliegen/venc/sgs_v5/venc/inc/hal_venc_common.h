#ifndef _HAL_VENC_COMMON_H_
#define _HAL_VENC_COMMON_H_

typedef struct FWRISCVIF_AlgFwFrameDump_s FWRISCVIF_AlgFwFrameDump_t;
typedef struct HAL_VENC_COMMON_IntraRefresh_s HAL_VENC_COMMON_IntraRefresh_t;
typedef struct HAL_VENC_COMMON_RcParam_s HAL_VENC_COMMON_RcParam_t;
typedef struct _reg_reg_preloadwp_ reg_reg_preloadwp;
typedef struct _reg_reg_ringwp_ reg_reg_ringwp;
typedef struct _reg_reg_ven0_ reg_reg_ven0;
typedef struct _reg_reg_ven1_ reg_reg_ven1;
typedef struct _reg_reg_ven2_0_ reg_reg_ven2_0;
typedef struct _reg_reg_ven2_1_ reg_reg_ven2_1;
typedef struct _reg_reg_ven2_2_ reg_reg_ven2_2;

#include "cam_os_wrapper.h"
#include "fwRiscvIf.h"
#include "hal_vcodec_common.h"
#include "hal_venc_extend_syntax.h"
#include "mhve_def.h"
#include "reg_preloadwp.h"
#include "reg_ringwp.h"
#include "reg_ven0.h"
#include "reg_ven1.h"
#include "reg_ven2_0.h"
#include "reg_ven2_1.h"
#include "reg_ven2_2.h"

typedef enum
{
    E_HAL_VENC_GROUPMODE_MAIN_A = 0,
    E_HAL_VENC_GROUPMODE_SUB_B = 1,
    E_HAL_VENC_GROUPMODE_SUB_C = 2,
} E_HAL_VENC_GROUPMODE;

typedef enum
{
    E_HAL_DROP_POS_1 = 1,
    E_HAL_DROP_POS_2 = 2,
    E_HAL_DROP_POS_3 = 3,
    E_HAL_DROP_POS_4 = 4,
    E_HAL_DROP_POS_5 = 5,
    E_HAL_DROP_POS_6 = 6,
    E_HAL_DROP_POS_7 = 7,
    E_HAL_DROP_POS_8 = 8,
    E_HAL_DROP_POS_9 = 9,
    E_HAL_DROP_POS_10 = 10,
    E_HAL_DROP_POS_11 = 11,
    E_HAL_DROP_POS_12 = 12,
    E_HAL_DROP_POS_13 = 13,
    E_HAL_DROP_POS_14 = 14,
} E_HAL_DROP_POS;

typedef enum
{
    E_HAL_PART_UPDATE_FRAME = 0,
    E_HAL_PART_UPDATE_SEQ = 1,
    E_HAL_PART_UPDATE_IFC = 2,
    E_HAL_PART_UPDATE_TMVP = 4,
    E_HAL_PART_UPDATE_SLICE_TILE = 8,
    E_HAL_PART_UPDATE_FPS = 32,
    E_HAL_PART_UPDATE_DUMPBLOCK = 128,
    E_HAL_PART_UPDATE_CDEF = 512,
    E_HAL_PART_UPDATE_AV1_DBK = 1024,
    E_HAL_PART_UPDATE_SFRAME = 2048,
    E_HAL_PART_UPDATE_EARLY_TERMINATE = 4096,
    E_HAL_PART_UPDATE_DEFLICKER = 8192,
    E_HAL_PART_UPDATE_DUMPBUFFER = 16384,
    E_HAL_PART_UPDATE_MAX = 0xffffffffffffffff,
} E_HAL_PART_UPDATE_BITMAP;

typedef enum
{
    E_TOP_RISC_CMD_CREATE_INST = 1,
    E_TOP_RISC_CMD_DESTROY_INST = 2,
    E_TOP_RISC_CMD_DUMP_BUFFER = 3,
    E_TOP_RISC_CMD_HW_TIMEOUT = 4,
    E_TOP_RISC_CMD_SLICE_DONE = 5,
    E_TOP_RISC_CMD_UPDATE_RCPARA = 6,
    E_TOP_RISC_CMD_DUMP_RCPARA = 7,
    E_TOP_RISC_CMD_WAIT_SYNC_MAX = 8,
    E_TOP_RISC_CMD_ENCODE_FRAME = 8,
    E_TOP_RISC_CMD_ENCODE_DONE = 9,
    E_TOP_RISC_CMD_MAX = 255,
} E_TOP_RISC_CMD;

typedef enum
{
    E_HAL_ONE_SLICE = 0,
    E_HAL_MULTI_TILE = 1,
    E_HAL_MULTI_SLICE = 2,
} E_HAL_SLICE_MODE;

typedef enum
{
    E_VENC_UBR_MODE_DEFAULT = 0,
    E_VENC_UBR_MODE_PIC_BIT_DISABLE = 1,
    E_VENC_UBR_MODE_FIXED_BLOCK_QP = 2,
    E_VENC_UBR_MODE_MAX = 3,
} E_VENC_UBR_MODE;

typedef enum
{
    E_HAL_RC_MODE_CBR = 1,
    E_HAL_RC_MODE_VBR = 2,
    E_HAL_RC_MODE_AVBR = 3,
    E_HAL_RC_MODE_UBR = 4,
    E_HAL_RC_MODE_CVBR = 5,
    E_HAL_RC_MODE_FIXQP = 6,
    E_HAL_RC_MODE_MAX = 7,
} E_HAL_RC_MODE;

typedef enum
{
    E_HAL_GOP_LAYER_NORMAL = 0,
    E_HAL_GOP_LAYER_TWO = 1,
    E_HAL_GOP_LAYER_THREE = 2,
} E_HAL_GOP_LAYER;

typedef enum
{
    E_HAL_VENC_FMT_NV12 = 0,
    E_HAL_VENC_FMT_NV21 = 1,
} E_HAL_VENC_FMT;

typedef enum
{
    E_AVC_PROFILE_BP = 66,
    E_AVC_PROFILE_MP = 77,
    E_AVC_PROFILE_HP = 100,
} E_AVC_PROFILE;

typedef enum
{
    E_AV1_DBK_MODE_CLOSE = 0,
    E_AV1_DBK_MODE_OPEN_AUTO = 1,
    E_AV1_DBK_MODE_OPEN_CUSTOMER = 2,
} E_AV1_DBK_MODE;

typedef enum
{
    E_DEFLICKER_MODE_LEVEL_0 = 0,
    E_DEFLICKER_MODE_LEVEL_1 = 1,
    E_DEFLICKER_MODE_LEVEL_2 = 2,
    E_DEFLICKER_MODE_LEVEL_3 = 3,
    E_DEFLICKER_MODE_LEVEL_4 = 4,
    E_DEFLICKER_MODE_LEVEL_5 = 5,
    E_DEFLICKER_MODE_LEVEL_6 = 6,
    E_DEFLICKER_MODE_LEVEL_7 = 7,
} E_DEFLICKER_MODE;

typedef enum
{
    E_INPUT_RING_BUFFER_ONE = 0,
    E_INPUT_RING_BUFFER_HALF = 1,
    E_INPUT_RING_BUFFER_TWO = 2,
    E_INPUT_RING_BUFFER_AUTO = 3,
    E_INPUT_RING_BUFFER_WITHIN_ONE_ANY = 4,
    E_INPUT_RING_BUFFER_UDMA = 5,
    E_INPUT_RING_BUFFER_UDMA_REALTIME = 6,
} E_INPUT_RING_BUFFER;

typedef enum
{
    E_COMPRESS_MODE_NONE = 0,
    E_COMPRESS_MODE_VFC = 1,
    E_COMPRESS_MODE_IFC = 2,
} E_COMPRESS_MODE;

typedef enum
{
    E_VENC_SAD_SC_MODE_0 = 0,
    E_VENC_SAD_SC_MODE_1 = 1,
    E_VENC_SAD_SC_MODE_2 = 2,
    E_VENC_SAD_SC_MODE_3 = 3,
    E_VENC_SAD_SC_MODE_INVALID = 255,
} E_VENC_SAD_SCALEDOWN;

typedef enum
{
    E_VENC_HVSD_FILTER_MODE_BYPASS = 0,
    E_VENC_HVSD_FILTER_MODE_BILINEAR = 1,
    E_VENC_HVSD_FILTER_MODE_BICUBIC = 2,
} E_VENC_HVSD_FILTER_MODE;

typedef enum
{
    E_VENC_HVSD_FILTER_SRC_FIXED_LUT = 0,
    E_VENC_HVSD_FILTER_SRC_FROM_SRAM = 1,
} E_VENC_HVSD_FILTER_SRC;

typedef enum
{
    E_VENC_SCDN_MODE_AUTO = 0,
    E_VENC_SCDN_MODE_FORCE_DDA = 1,
    E_VENC_SCDN_MODE_FORCE_HVSD = 2,
    E_VENC_SCDN_MODE_SYNC_SCL = 3,
} E_VENC_SCDN_MODE;

typedef enum
{
    E_VENC_REF_TYPE_BASE_IDR = 0,
    E_VENC_REF_TYPE_BASE_P_REFTOIDR = 1,
    E_VENC_REF_TYPE_BASE_P_REFBYBASE = 2,
    E_VENC_REF_TYPE_BASE_P_REFBYENHANCE = 3,
    E_VENC_REF_TYPE_ENHANCE_P_REFBYENHANCE = 4,
    E_VENC_REF_TYPE_ENHANCE_P_NOTFORREF = 5,
    E_VENC_REF_TYPE_BASE_SWITCH = 6,
    E_VENC_REF_TYPE_MAX = 7,
} E_VENC_REF_TYPE;

typedef enum
{
    E_FRAME_STATUS_NO_ERROR = 0,
    E_FRAME_STATUS_RING_BUFF_OVERFLOW_HW = 1,
    E_FRAME_STATUS_RING_STATUS_OVERFLOW_HW = 2,
    E_FRAME_STATUS_IFC_ERR_HW = 3,
    E_FRAME_STATUS_PRE_CHN_ERROR_SW = 4,
    E_FRAME_STATUS_ENTRY_STATUS_INVALID_1ST_SW = 5,
    E_FRAME_STATUS_ENTRY_STATUS_INVALID_2ND_SW = 6,
    E_FRAME_STATUS_ENTRY_SIZE_OVERFLOW_1ST_SW = 7,
    E_FRAME_STATUS_ENTRY_SIZE_OVERFLOW_2ND_SW = 8,
    E_FRAME_STATUS_ENTRY_BUFF_OVERWRITE_1ST_SW = 9,
    E_FRAME_STATUS_ENTRY_BUFF_OVERWRITE_2ND_SW = 10,
    E_FRAME_STATUS_ENTRY_FRMIDX_INVALID_SW = 11,
    E_FRAME_STATUS_ENTRY_CHNIDX_INVALID_SW = 12,
    E_FRAME_STATUS_ENTRY_START_ADDR_INVALID_SW = 13,
    E_FRAME_STATUS_WAIT_SCL_WRITE_SW = 14,
    E_FRAME_STATUS_WAIT_SCL_WRITE_SW_ENTRY = 15,
    E_FRAME_STATUS_ENTRY_ACCUMULATED_OFLOW_1ST_SW = 16,
    E_FRAME_STATUS_ENTRY_ACCUMULATED_OFLOW_2ND_SW = 17,
} E_FRAME_STATUS;

typedef struct
{
    E_HAL_PART_UPDATE_BITMAP eBitFlag;
    E_HAL_PART_UPDATE_BITMAP eBitFlagKeep;
} ST_PART_UPDATE_BIT_MAP;

typedef struct
{
    uint32 u32Size;
    uint32 u32Stride;
    void *pVirtAddr;
    uint64 u64PhyAddr;
} ST_VENC_BUF;

typedef struct
{
    ST_VENC_BUF stVenBuf;
    uint32 u32Size;
    void *pAccessVirtAddr;
    uint64 u64AccessPhyAddr;
} ST_VENC_ALIGN_BUF;

typedef struct
{
    int8 s8PocInGop;
    int8 s8RefPoc[2];
} ST_HAL_GOP_REF_SET;

typedef struct
{
    int8 s8GopSize;
    ST_HAL_GOP_REF_SET stGopRefEntry[4];
} ST_HAL_SHORT_TERM_GOP_REF_SET;

typedef struct
{
    int8 s8PocInGop;
    uint8 u8RefNumOfCurrPic;
    uint8 u8RefNumInRps;
    int8 s8DeltaPoc[16];
    int8 s8DeltaFrameNum[16];
    uint8 u8IsRefPic;
    uint8 u8NegNum;
    uint8 u8PosNum;
    uint8 u8RefedByCurrPic[16];
    uint8 u8RefedIdx[2];
    uint8 u8RpsPrediction;
    int8 s8DeltaRps;
    uint8 u8RefIdcNum;
    uint8 u8RefIdc[16];
} ST_HAL_SHORT_TERM_ENTRY;

typedef struct
{
    uint8 u8LongTermRefUpdate;
    uint16 u16LongTermPeriod;
    uint16 u16PocOfLongTermRefPic;
} ST_HAL_LONG_TERM_ENTRY;

typedef struct
{
    int8 s8VaildShortTermNum;
    int8 s8ExtraShortTermNum;
    ST_HAL_SHORT_TERM_GOP_REF_SET stShortTermGopRefSet;
    ST_HAL_SHORT_TERM_ENTRY stShortTerm[9];
    ST_HAL_LONG_TERM_ENTRY stLongTerm;
    ST_HAL_SHORT_TERM_ENTRY stDeflickerTerm;
} ST_HAL_DPB_RPS;

typedef struct
{
    uint8 u8IsUsed;
    uint16 u16Poc;
    ST_VENC_BUF stDpbBuf[2];
    uint64 u64DpbWriteStartAddr[2];
    uint64 u64DpbReadStartAddr[2];
    ST_VENC_BUF stIfcHeaderBuf[2];
    uint64 u64IfcWriteStartAddr[2];
    uint64 u64IfcReadStartAddr[2];
    uint8 u8OrderHint;
    uint16 u16RecFullBlkX[2];
    uint16 u16RecFullBlkY[2];
    uint64 u64SadDsWriteStartAddr;
    uint64 u64SadDsReadStartAddr;
} ST_HAL_DPB_BUF_MAP;

typedef struct
{
    int8 s8VirBufNum;
    int8 s8PhyBufNum;
    uint8 u8LtrISaveBuf;
    uint8 u8SaveBuf;
    uint32 u32ReconFbYSize;
    uint32 u32ReconFbUvSize;
    uint32 u32ReconFbYSizeBuf0;
    uint32 u32ReconFbUvSizeBuf0;
    ST_HAL_DPB_BUF_MAP stVirBufMap[4];
    ST_HAL_DPB_BUF_MAP stPhyBufMap[4];
} ST_HAL_DPB_BUF_POOL;

typedef struct
{
    int8 s8CurRpsIdx;
    int8 s8NextRpsIdx;
    int8 s8CurStRpsIdx;
    int8 s8RecBufIdx;
    int8 s8LastRefBufIdx;
    int8 s8GoldenRefBufIdx;
    uint8 u8RefGoldenFrm;
    uint8 u8RefLongterm;
    uint8 u8LongTermRefUpdate;
    uint8 u8NalRefIdc;
    uint16 u16PocOfLongTermRefPic;
} ST_HAL_CUR_FRAME_RPS_INFO;

typedef struct
{
    uint8 u8DeflickerEn;
    uint8 u8ScalingListMode;
    int8 s8QpOffset;
    uint8 u8MaxReEncodeTimes;
    uint8 u8QIndex;
    uint8 u8SliceQp;
    uint32 u32TargetBit;
    int32 s32BppShift;
} ST_HAL_CUR_FRAME_RC_INFO;

typedef enum
{
    E_FRAME_DONE_SUCCESS = 0,
    E_FRAME_DONE_DROP = 1,
    E_FRAME_DONE_DROP_BSP_OVERFLOW = 2,
    E_FRAME_DONE_OFLOW = 3,
} E_FRAME_DONE_STATUS;

typedef struct
{
    E_FRAME_DONE_STATUS eFrameDoneStatus;
    E_FRAME_STATUS eFrameStatus;
    uint8 u8SliceQp;
    uint8 u8YHit;
    uint8 u8UvHit;
    uint8 u8MhalOutputEs;
    uint16 u16Poc;
    uint16 u16RingLastEncEntryGlobalSeqIdxFromScl;
    uint64 u64BsBufStartAddr;
    int32 s32BitStreamSize;
    uint32 u32Bw;
    uint32 u32TotalAddBufferSize;
    uint32 u32HwEncodeFrameCycle;
    uint32 u32AccGmb;
    uint32 u32AvgQp;
    uint64 u64Sse;
    uint32 u32Intra32x32Count;
    uint32 u32Intra16x16Count;
    uint32 u32Intra8x8Count;
    uint32 u32Intra4x4Count;
    uint32 u32Inter32x32Count;
    uint32 u32Inter16x16Count;
    uint32 u32Inter8x8Count;
    uint32 u32SkipCount;
    uint32 u32IntraCount;
    uint32 u32InterCount;
    uint32 u32MergeCount;
    uint16 u16SadHist[5];
    uint16 u16SadResult[5];
    uint64 u64TotalEmi;
    uint64 u64BsEmi;
    uint32 u32RecYsize;
    uint32 u32RecUvsize;
    uint32 u32TargetBit;
    E_VENC_REF_TYPE eRefType;
    E_VENC_REF_TYPE eNextFrameRefType;
    uint8 u8CurSliceIdx;
    uint64 u64SliceDoneStartAddr[16];
    uint32 u32SliceSize[16];
    codec_status_e eCodecStatus;
} __attribute__((aligned(64))) ST_HAL_CUR_FRAME_DONE_INFO;

struct HAL_VENC_COMMON_RcParam_s
{
    E_HAL_RC_MODE eRcMode;
    uint32 u32IntraPeriod;
    uint32 u32SrcFrmRateNum;
    uint32 u32SrcFrmRateDen;
    uint8 u8HvsqpEnable;
    uint8 u8IfbcEnable;
    uint8 u8IQp;
    uint8 u8PQp;
    uint8 u8MaxIQp;
    uint8 u8MinIQp;
    uint8 u8MaxPQp;
    uint8 u8MinPQp;
    int8 s8IQPDelta;
    uint16 u16MaxIPProp;
    uint32 u32MaxISize;
    uint32 u32MaxPSize;
    uint32 u32BitRate;
    E_VENC_UBR_MODE eUbrMode;
    uint8 u8AttrMaxQp;
    uint8 u8AttrMinQp;
    uint8 u8ChangePos;
    uint8 u8MinStillPercent;
    uint8 u8MaxStillQp;
    uint8 u8MotionSensitivity;
    uint32 u32StatTime;
    uint32 u32ShortTermStatsTime;
    uint32 u32LongTermStatsTime;
    uint32 u32LongTermMaxBitRate;
    uint32 u32LongTermMinBitRate;
};

typedef struct HAL_VENC_COMMON_RcParam_s HAL_VENC_COMMON_RcParam_t;

typedef struct
{
    E_HAL_VENC_FMT eVencFmt;
    uint16 u16SourceWidth;
    uint16 u16SourceHeight;
    uint16 u16CropX;
    uint16 u16CropY;
    uint16 u16EncWidth;
    uint16 u16EncHeight;
    uint16 u16EncWidthAlign;
    uint16 u16EncHeightAlign;
    uint16 u16EncWidthInMinBlock;
    uint16 u16EncHeightInMinBlock;
    uint8 u8BlockSize;
    uint8 u8MinEncBlockSize;
    uint16 u16RefWidth;
    uint16 u16RefHeight;
} ST_HAL_RES_PARAM;

typedef struct
{
    uint8 u8EntropyMode;
    uint8 u8Transform8x8Flag;
    E_AVC_PROFILE eProfile;
} ST_HAL_PROFILE_FEATURE;

typedef struct
{
    uint32 u32IFrmSizeThr;
    uint32 u32PFrmSizeThr;
} ST_HAL_FRM_THR_PARAM;

typedef struct
{
    uint8 u8DblkFilterIdc;
    uint8 u8DisableDblk;
    uint8 u8LfCrossSliceBoundaryEnable;
    int8 s8AlphaOffsetDiv2;
    int8 s8BetaOffsetDiv2;
    E_AV1_DBK_MODE enDbkMode;
    uint8 u8LumaVertLevel;
    uint8 u8LumaHorzLevel;
    uint8 u8ChromaLevel;
    uint8 u8Sharpness;
} ST_HAL_DBLK_PARAM;

typedef struct
{
    ST_VENC_BUF stInfoBuffer;
    int8 bDumpEnable;
} ST_BLOCK_INFO_PARAM;

typedef struct
{
    union
    {
        struct
        {
            int8 s8CbQpOffset;
            int8 s8CrQpOffset;
        };
        int8 s8ChromaQpOffset;
    };
} ST_HAL_TRANS_PARAM;

typedef struct
{
    uint8 u8InputRingEnable;
    E_INPUT_RING_BUFFER eInputRingBufMode;
} ST_HAL_INPUT_RING;

typedef struct
{
    uint8 u8SliceIrqEnable;
    uint8 u8SliceNum;
    uint8 u8EncSliceNum;
    uint16 u16SliceRowCount;
    E_HAL_SLICE_MODE eSliceMode;
} ST_MULIT_SLICE;

typedef struct
{
    uint8 u8SeqDeflickerEnable;
    uint8 u8DeflickerRightFactor;
    uint8 u8DeflickerBottomFactor;
    uint8 u8DeflickerRightBottomFactor;
    uint8 u8DeflickerRcMaxIntraBitDecQp;
    uint8 u8DeflickerRcMaxIntraBitIncQp;
    uint8 u8RcDeflickerLevel;
    E_DEFLICKER_MODE eDeflickerHwLevel;
} HAL_VENC_COMMON_DeflickerSeqParam_t;

typedef struct
{
    uint8 u8CtxId;
    uint8 u8TaskIdx;
    uint8 u8EncHeaderFlag;
    uint8 u8ForceIFlag;
    uint8 u8OutputYuv;
    uint8 u8OutputEs;
    uint8 u8DumpCfg;
    uint8 u8DumpBuffer;
    uint8 u8FlushCmd;
    uint8 u8UpdateSeqParam;
    uint8 u8VenBlockScl;
    uint8 u8VenBlockWithIfc;
    uint8 u8UbrFrameQP;
    int8 s8QpOffset;
    uint8 u8ForceSkip;
    uint8 u8OneEsRingEnable;
    E_TOP_RISC_CMD eTopRiscCmd;
    uint16 u16InputRingIdx;
    uint16 u16OutputWidth;
    uint16 u16OutputHeight;
    uint32 u32ScdnMode;
    uint32 u32GlobalSequenceNum;
    uint32 u32FrameCnt;
    uint32 u32IsoLevel;
    uint8 u8QpmapEn;
    uint8 u8ModeMapEn;
    uint8 u8SmatrtVcEn;
    uint8 u8AbsRoi;
    uint32 u32QpMapBlockCnt;
    uint64 u64CustomerMapPhyAddr[2];
    ST_VENC_BUF stInputBuf[2];
    ST_VENC_BUF stInputCompressHeaderBuf[2];
    ST_VENC_BUF stOutputBuf;
    ST_VENC_BUF stBspEntryBuf;
    ST_VENC_BUF stRcCfgBuf;
    ST_VENC_BUF stRcCfgOutBuf;
    ST_VENC_BUF stRgnBuf;
    uint16 u16YPayloadSafetySize;
    uint16 u16YHeaderSafetySize;
    uint16 u16CHeaderSafetySize;
    uint32 u32UbrPicTargetBits;
    uint32 u32RgnBufUsedSize;
    uint32 u32ValidSensorCnt;
    uint32 u32HistDelayIndex[8];
} __attribute__((aligned(64))) ST_HAL_FRAME_PARAM;

typedef union
{
    struct
    {
        uint8 u8Qp : 6;
        uint8 u8ForceMode : 2;
    } field;
} ST_HAL_ENC_CUSTOMER_MAP;

struct HAL_VENC_COMMON_IntraRefresh_s
{
    uint8 u8IntraRefreshSeqEn;
    uint32 u8IntraRefreshLineNum;
    uint8 u8IntraRefreshFrameSliceNum;
    uint8 u8IntraRefreshMb;
    uint8 u8IntraRefreshPictureYPosEnd;
    uint8 u8IntraRefreshPosFactor;
};

typedef struct HAL_VENC_COMMON_IntraRefresh_s HAL_VENC_COMMON_IntraRefresh_t;

typedef struct
{
    uint8 u8SADEnable;
    uint8 u8FrmCalcSADEn;
    uint8 u8FrmValidSadResult;
    uint8 u8HwThrehold0;
    uint8 u8HwThrehold1;
    uint8 u8HwThrehold2;
    uint8 u8HwThrehold3;
    uint8 u8SwThrehold0;
    uint8 u8SwThrehold1;
    uint8 u8SwThrehold2;
    uint8 u8SwThrehold3;
    uint8 u8HScaleRatio;
    uint8 u8VScaleRatio;
    E_VENC_SAD_SCALEDOWN eHScaleDownMode;
    E_VENC_SAD_SCALEDOWN eVScaleDownMode;
    uint8 u8RightFactor;
    uint8 u8BottomFactor;
    uint8 u8RightBottomFactor;
    uint8 u8Sad8x8DumpEnable;
    uint32 u32MaxSadBlockCnt;
} ST_HAL_SAD_INFO;

typedef struct
{
    uint16 u16DdaHsclRatio;
    uint16 u16DdaVsclRatio;
    uint16 u16DdaOutWidth;
    uint16 u16DdaOutHeight;
} ST_HAL_ENC_DDA_INFO;

typedef struct
{
    uint8 u8TableId;
    uint16 u16OutSize;
    uint32 u32Ratio;
    uint8 *pu8Table;
    E_VENC_HVSD_FILTER_MODE eFilterMode;
    E_VENC_HVSD_FILTER_SRC eFilterSource;
} ST_HAL_ENC_HVSD_SUB_INFO;

typedef struct
{
    ST_HAL_ENC_HVSD_SUB_INFO stHsdInfo;
    ST_HAL_ENC_HVSD_SUB_INFO stVsdInfo;
} ST_HAL_ENC_HVSD_INFO;

typedef struct
{
    E_VENC_SCDN_MODE eScdnMode;
    ST_HAL_ENC_DDA_INFO stDdaInfo;
    ST_HAL_ENC_HVSD_INFO stHvsdInfo;
    uint8 u8Avg444To420;
    uint8 u8ByPassMode;
    uint16 u16InputWidth;
    uint16 u16InputHeight;
    uint16 u16OutputWidth;
    uint16 u16OutputHeight;
    uint16 u16OutputBuffStrideY;
    uint16 u16OutputBuffStrideC;
    uint64 u64OutputBuffBaseY;
    uint64 u64OutputBuffBaseC;
    uint32 u32OutputBuffSizeY;
    uint32 u32OutputBuffSizeC;
} ST_HAL_ENC_SCDN_INFO;

typedef struct
{
    uint8 u8UserScalinglistEn;
    uint8 scalinglist_intra4x4_luma[16];
    uint8 scalinglist_inter4x4_luma[16];
    uint8 scalinglist_intra8x8_luma[64];
    uint8 scalinglist_inter8x8_luma[64];
    uint8 scalinglist_intra4x4_chroma[16];
    uint8 scalinglist_inter4x4_chroma[16];
    uint8 scalinglist_intra8x8_chroma[64];
    uint8 scalinglist_inter8x8_chroma[64];
    uint8 scalinglist_intra16x16_32x32[64];
    uint8 scalinglist_inter16x16_32x32[64];
} ST_HAL_SCALING_LIST_INFO;

typedef struct
{
    uint8 u8FrmWatchDogEn;
    uint8 u8BlkWatchDogEn;
    uint8 u8RsvWatchDogEn;
    uint16 u16FrmWatchDogPer;
    uint16 u16BlkWatchDogPer;
} ST_HAL_WATCH_DOG_PARAM;

typedef struct
{
    uint64 u64EndAddr;
    uint32 u32ReadOffset;
    uint64 u64BaseAddr;
    uint32 u32WriteOffset;
    void *pVirBaseAddr;
    void *pVirEndAddr;
    uint32 u32RingBufSize;
    ST_VENC_BUF stEntryBuffer;
} ST_BSP_RING_INFO;

typedef struct
{
    reg_reg_ringwp stRegRingWp __attribute__((aligned(16)));
    reg_reg_ven0 stRegVen0 __attribute__((aligned(16)));
} __attribute__((aligned(16))) ST_HAL_VENC_GROUP_HW_REG;

typedef struct
{
    reg_reg_preloadwp stRegPreloadWp __attribute__((aligned(16)));
    reg_reg_ven1 stRegVen1 __attribute__((aligned(16)));
    union
    {
        reg_reg_ven2_0 stRegVen2 __attribute__((aligned(16)));
        reg_reg_ven2_0 stRegVen2_0 __attribute__((aligned(16)));
        reg_reg_ven2_1 stRegVen2_1 __attribute__((aligned(16)));
        reg_reg_ven2_2 stRegVen2_2 __attribute__((aligned(16)));
    } __attribute__((aligned(16))) __attribute__((aligned(16)));
} __attribute__((aligned(16))) ST_HAL_VENC_CHN_HW_REG;

typedef struct
{
    ST_HAL_VENC_GROUP_HW_REG stGroupHwReg __attribute__((aligned(16)));
    ST_HAL_VENC_CHN_HW_REG stChnHwReg __attribute__((aligned(16)));
} __attribute__((aligned(16))) ST_HAL_VENC_HW_REG;

typedef struct
{
    int (*funcFlushCacheCb)(void *, unsigned int);
    uint8 u8CtxId;
    uint8 u8GroupModeEn;
    uint8 u8LongTermFlag;
    uint8 u8RecRefRingEnable;
    uint8 u8RefIfcEnable;
    uint8 u8CdefEnable;
    uint8 u8TmvpEnable;
    uint8 u8TmvpBufEnable;
    uint8 u8PreLoadEnable;
    uint8 u8PrevCtxId;
    uint8 u8NextCtxId;
    uint8 u8EarlyTerminateEnable;
    uint8 u8AvcPocType;
    uint8 u8Colorbar;
    uint8 u8YBuffRatio;
    uint8 u8UvBuffRatio;
    uint8 u8CustAvcSps;
    uint8 u8RcChanged;
    uint8 u8RealTimeFps;
    uint8 u8RdoqEnable;
    uint8 u8SdhEnable;
    uint8 u8ScdnYLineBufSwitchStep;
    uint8 u8ScdnCLineBufSwitchStep;
    uint8 u8VencLineBufSwitchStep;
    E_VCODEC_TYPE eVencEngType;
    E_HAL_VENC_GROUPMODE eGroupModeChn;
    E_HAL_GOP_LAYER eRefLayerMode;
    uint16 u16GroupRegisterNum;
    uint16 u16ChnRegisterNum;
    uint16 u16SFramePoc;
    uint16 u16MaxFrameSizeRatio;
    int16 s16UserDataSize;
    int16 s16UserDataCnt;
    ST_VENC_BUF stUserDataBuf;
    ST_HAL_INPUT_RING stInputRing;
    ST_PART_UPDATE_BIT_MAP stPartialUpdate;
    ST_HAL_DPB_BUF_POOL stDpbBufPool;
    ST_HAL_DPB_RPS stDpbRps;
    ST_VENC_BUF stHeaderBuf;
    ST_VENC_BUF stRiscvFrameBuf;
    ST_VENC_BUF stTmvpBuf[4];
    ST_VENC_BUF stInstMixBuf;
    ST_VENC_BUF stAlgMixBuf;
    ST_VENC_BUF stDumpRegMapBuf;
    ST_VENC_BUF stEntropyBuf1;
    ST_VENC_BUF stTraceBuf;
    ST_VENC_BUF stRegMapBuf;
    ST_VENC_BUF stScalingListBuf;
    ST_VENC_BUF stFrameDumpMapBuf;
    ST_VENC_BUF stTopRiscDumpRegBuf;
    ST_VENC_BUF stTopRiscCtxWorkBuf;
    ST_VENC_BUF stAlgLutBuf;
    ST_HAL_SAD_INFO stSadInfo;
    ST_VENC_ALIGN_BUF stSadPicBaseBuf[4];
    ST_VENC_BUF stSadResultBuf;
    ST_VENC_BUF stSseBuf[4];
    ST_VENC_BUF stGopFaceFlagBuf[4];
    ST_VENC_BUF stBspRingBuf[2];
    ST_BSP_RING_INFO stBspRingInfo[2];
    ST_HAL_ENC_SCDN_INFO stScdnInfo;
    ST_VENC_BUF stBsBufBufInfo;
    ST_VENC_BUF stPmvBufInfo;
    ST_HAL_WATCH_DOG_PARAM stWatchDogParam;
    ST_HAL_RES_PARAM stResParam;
    ST_HAL_PROFILE_FEATURE stProfileFeature;
    ST_HAL_FRM_THR_PARAM stFrmThrParam;
    ST_HAL_DBLK_PARAM stDblkParam;
    ST_HAL_TRANS_PARAM stTransParam;
    ST_MULIT_SLICE stMulitSlice;
    HAL_VENC_COMMON_RcParam_t stRcParam;
    ST_HAL_SCALING_LIST_INFO stScalingListInfo;
    HAL_VENC_COMMON_DeflickerSeqParam_t stDeflickerSeqParam;
    E_COMPRESS_MODE eInputCompressMode;
    HAL_VENC_COMMON_IntraRefresh_t stIntraRefresh;
    ST_BLOCK_INFO_PARAM stBlockInfoParam[7];
    union
    {
        ST_HAL_AV1E_VUI stAv1eVui;
        HAL_VENC_EXTEND_SYNTAX_MheVui_t stMheVui;
        ST_HAL_MFE_VUI stMfeVui;
    };
    uint8 u8DumpPath[128];
    uint8 u8SeqDumpPath[128];
    uint8 bUtTestBspWptRing;
    uint8 bUtTestBspWptRingAfterFull;
    uint8 bOverWriteBandWidthEn;
    uint16 u16OverWriteBandWidthValue;
} __attribute__((aligned(64))) ST_HAL_SEQ_PARAM;

typedef struct
{
    uint8 u8NextFrameRequestI;
    uint8 u8IsrFlag;
    uint8 u8NeedDrop;
    uint8 u8SaoEnFlag;
    uint8 u8IntraStrongSmooth;
    uint8 u8TransformSkip;
    uint8 u8Cu16DeltaQpEnable;
    uint8 u8BufferOverRide;
    uint8 u8NextFrameQpOffset;
    int8 s8LastRecPhyIdx;
    int8 s8LastRecVirIdx;
    uint8 u8ForceSkip;
    uint8 u8OffTmvForLongTerm;
    uint8 u8NextFrameRefLtr;
    uint8 u8NeedReEncode;
    uint8 u8ReEncodeTime;
    uint16 u16Poc;
    uint16 u16RefPoc;
    uint16 u16ColPoc;
    uint16 u16ColRefPoc;
    uint16 u16LastPoc;
    int16 s16scale;
    uint16 u16FrameNum;
    uint16 u16TotalHeaderLen;
    int16 s16LastFiredGlobalSeqNum;
    uint32 u32RecYsize;
    uint32 u32RecUvsize;
    uint32 u32FixedBw;
    ST_HAL_DPB_BUF_MAP *pstRefBufMap;
    ST_HAL_DPB_BUF_MAP *pstRecBufMap;
    ST_VENC_BUF *pstTmvpRefBuf;
    ST_VENC_BUF *pstTmvpRecBuf;
    ST_VENC_BUF *pstSseRefBuf;
    ST_VENC_BUF *pstSseRecBuf;
    ST_VENC_BUF *pstGopFaceFlagRefBuf;
    ST_VENC_BUF *pstGopFaceFlagRecBuf;
    ST_VENC_ALIGN_BUF *pstSadRefBuf;
    ST_VENC_ALIGN_BUF *pstSadRecBuf;
    ST_VENC_BUF *pstRdoCdfReadBuf;
    ST_VENC_BUF *pstEntropyCdfReadBuf;
    ST_VENC_BUF *pstRdoCdfWriteBuf;
    ST_VENC_BUF *pstEntropyCdfWriteBuf;
    ST_HAL_DPB_BUF_POOL stDpbBufPool;
    ST_HAL_DPB_RPS stDpbRps;
    ST_VENC_BUF stOutputBuf;
    ST_HAL_CUR_FRAME_RC_INFO stCurFrameRcInfo;
    ST_HAL_CUR_FRAME_RPS_INFO stCurFrameRpsInfo;
    ST_HAL_CUR_FRAME_DONE_INFO stCurFrameDoneInfo __attribute__((aligned(64)));
    ST_HAL_SAD_INFO stSadInfo;
    E_VENC_REF_TYPE eRefType;
    E_VENC_REF_TYPE eNextFrameRefType;
    ST_HAL_VENC_HW_REG *pstVencHwReg;
    uint8 u8IntraRefreshFrameEn;
    uint8 u8IntraRefreshYPosMin;
    uint8 u8IntraRefreshYPosMax;
    uint8 u8SliceDoneIsrCnt;
    uint8 u8LastTrigSliceDoneIsrCnt;
    uint64 u64PackStartPhyAddr;
    uint32 u32SliceSize;
    uint8 bUtTestBspWptRing;
    uint8 bUtTestBspWptRingAfterFull;
    uint16 u16RoiCnt;
    uint64 u64Sse;
    uint32 u32AvgQp;
    uint32 u32AccQp;
    uint32 u32SkipAccQp;
    uint32 u32AccGmb;
    uint32 u32SkipCnt;
    uint32 u32DpbLastAddr[2];
    uint32 u32IfcLastAddr[2];
    uint32 u32SadDsLastAddr;
    FWRISCVIF_AlgFwFrameDump_t stAlgFwFramedump __attribute__((aligned(4)));
    E_HAL_DROP_POS eMhalDropPos;
    u32 u32MhalDropCnt;
    u8 u8SclRegFrameIdx[2];
    u8 u8VencTargetFrameIdx[2];
    u8 u8RegBlockingScl[2];
    E_FRAME_STATUS eFrameStatus[2];
    u16 u16SclRegWrLine[2];
    u32 u32RingDropCntBeferKick;
    u32 u32RingDropCntAfterKick;
    u32 u32WriteOffset;
    u32 u32ReadOffset;
    u32 u32BspBufFullCnt;
    u32 u32IsrBspBufFullCnt;
    uint64 u64CheckCmdStartTime;
    uint8 bRecordCmdStartTime;
    uint8 u8ForceIFlag;
    uint8 u8EncHeaderFlag;
    uint8 u8RcChanged;
    int16 s16UserDataSize;
    int16 s16UserDataCnt;
} __attribute__((aligned(64))) ST_DRV_TOP_RISC_PRIV_PARAM;

typedef struct
{
    CamOsTimespec_t stRcCalcStart;
    uint64 u64TotalFrame;
    uint32 u32TotalIFrame;
    uint32 u32TotalPFrame;
    uint32 u32FpsX100;
    uint64 u64TotalTime;
    uint32 u32AvTimeMs;
    uint64 u64TotalFireTime;
    uint32 u32AvFireTimeMs;
    uint64 u64TotalIsrTime;
    uint32 u32AvIsrTimeMs;
    uint64 u64TotalIsrDoneTime;
    uint32 u32AvIsrDoneTime;
    uint64 u64TotalDoneTime;
    uint32 u32AvDoneTime;
    uint64 u64TotalDoneStartTime;
    uint32 u32AvDoneStartTime;
    uint32 u32AvIIsrTimeMs;
    uint32 u32TotalIIsrDoneTime;
    uint32 u32AvPIsrTimeMs;
    uint32 u32TotalPIsrDoneTime;
    uint32 u32IFrameCycleDiv100;
    uint32 u32PFrameCycleDiv100;
    uint32 u32IHwTimeMs;
    uint32 u32PHwTimeMs;
    uint32 u32MaxICycles;
    uint32 u32MaxPCycles;
    uint32 u32MaxITimeMs;
    uint32 u32MaxPTimeMs;
    uint32 u32Kbps;
    uint32 u32FrameBitsExceedCntLastCalc;
    uint64 u64TotalByte;
} VcodecCtxStatic_t;

typedef struct
{
    uint8 u8SliceQp;
    uint8 u8DoneAvgQp;
    uint32 u32TargetBit;
    int32 s32BitStreamSize;
    uint64 u64RealDist;
} ST_CTX_LAST_IP_RC_PARAM;

typedef struct
{
    CamOsTimespec_t stUtilizationEnd;
    CamOsTimespec_t stStartTime;
    CamOsTimespec_t stIsrEndTime;
    uint64 u64GopByte;
    uint64 u64TotalByte;
    uint32 u32LastIFrameCycle;
    uint32 u32MaxIFrameCycle;
    uint32 u32LastPFrameCycle;
    uint32 u32MaxPFrameCycle;
} ST_CTX_START_END_TIME;

typedef struct
{
    uint32 u32MaxRecY;
    uint32 u32MaxRecUv;
    uint32 u32YHitCnt;
    uint32 u32UvHitCnt;
} ST_CTX_COMP_BUFF_INFO;

#endif
