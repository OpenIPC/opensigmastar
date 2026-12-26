#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_SSTAR_V5_VENC_INC_HAL_VENC_COMMON_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_SSTAR_V5_VENC_INC_HAL_VENC_COMMON_H_

#include "../../../../../common/inc/mhve_def.h"
#include "../../../inc/fwRiscvIf.h"
#include "../../../inc/reg/reg_av1.h"
#include "../../../inc/reg/reg_avc.h"
#include "../../../inc/reg/reg_hevc.h"
#include "../../../inc/reg/reg_ven0.h"
#include "../../../inc/reg/reg_ven1.h"
#include "../../../inc/reg/reg_ven_udma.h"
#include "cam_os_wrapper.h"
#include "hal_venc_extend_syntax.h"

typedef enum
{
    E_HAL_PART_UPDATE_FRAME = 0,
    E_HAL_PART_UPDATE_SEQ = 1,
    E_HAL_PART_UPDATE_IFC = 2,
    E_HAL_PART_UPDATE_TMVP = 4,
    E_HAL_PART_UPDATE_SLICE_TILE = 8,
    E_HAL_PART_UPDATE_PPS_PARAM = 16,
    E_HAL_PART_UPDATE_PENALTY = 32,
    E_HAL_PART_UPDATE_SPS_PARAM = 64,
    E_HAL_PART_UPDATE_DUMPBLOCK = 128,
    E_HAL_PART_UPDATE_CUSTOMER_MAP = 256,
    E_HAL_PART_UPDATE_CDEF = 512,
    E_HAL_PART_UPDATE_AV1_DBK = 1024,
    E_HAL_PART_UPDATE_SFRAME = 2048,
    E_HAL_PART_UPDATE_EARLY_TERMINATE = 4096,
    E_HAL_PART_UPDATE_DEFLICKER = 8192,
    E_HAL_PART_UPDATE_MAX = 0xffffffffffffffff,
} E_HAL_PART_UPDATE_BITMAP;

typedef enum
{
    E_HAL_ONE_SLICE = 0,
    E_HAL_MULTI_TILE = 1,
    E_HAL_MULTI_SLICE = 2,
} E_HAL_SLICE_MODE;

typedef enum
{
    E_HAL_SCALING_LIST_OFF = 0,
    E_HAL_SCALING_LIST_SEMI = 1,
    E_HAL_SCALING_LIST_ON = 2,
    E_HAL_SCALING_LIST_DYNAMIC_SEMI = 3,
} E_HAL_SCALING_LIST_MODE;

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
    E_DEFLOAT_MODE_CLOSE = 0,
    E_DEFLOAT_MODE_LEVEL_1 = 1,
    E_DEFLOAT_MODE_LEVEL_2 = 2,
    E_DEFLOAT_MODE_LEVEL_3 = 3,
    E_DEFLOAT_MODE_LEVEL_4 = 4,
    E_DEFLOAT_MODE_LEVEL_5 = 5,
    E_DEFLOAT_MODE_LEVEL_6 = 6,
    E_DEFLOAT_MODE_LEVEL_7 = 7,
    E_DEFLOAT_MODE_MAX = 8,
} E_DEFLOAT_MODE;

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
} E_INPUT_RING_BUFFER;

typedef enum
{
    E_COMPRESS_MODE_NONE = 0,
    E_COMPRESS_MODE_VFC = 1,
    E_COMPRESS_MODE_IFC = 2,
} E_COMPRESS_MODE;

typedef enum
{
    E_DUMP_BLOCK_MV = 1,
    E_DUMP_BLOCK_TMV = 2,
    E_DUMP_BLOCK_ENCTYPE = 4,
    E_DUMP_BLOCK_PSNR = 8,
    E_DUMP_BLOCK_GRAD = 16,
    E_DUMP_BLOCK_QP = 32,
    E_DUMP_BLOCK_BITS = 64,
    E_DUMP_BLOCK_SAD = 128,
    E_DUMP_BLOCK_MV_IDX = 0,
    E_DUMP_BLOCK_ENCTYPE_IDX = 1,
    E_DUMP_BLOCK_GRAD_IDX = 2,
    E_DUMP_BLOCK_QP_IDX = 3,
    E_DUMP_BLOCK_BITS_IDX = 4,
    E_DUMP_BLOCK_SAD_IDX = 5,
    E_DUMP_BLOCK_PSNR_IDX = 6,
    E_DUMP_BLOCK_NUM = 7,
} E_DUMP_BLOCK_INFO;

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

typedef struct
{
    E_HAL_PART_UPDATE_BITMAP eBitFlag;
    E_HAL_PART_UPDATE_BITMAP eBitFlagKeep;
} ST_PartUpdateBitMap;

typedef struct
{
    uint32 u32Size;
    uint32 u32Stride;
    void *pVirtAddr;
    uint64 u64PhyAddr;
} ST_VencBuf;

typedef struct
{
    ST_VencBuf stBaseBuf;
    uint32 u32Size;
    uint32 u32Offset;
    uint64 u64PhyAddr;
} ST_HalSadPicBuf;

typedef struct
{
    s8 s8PocInGop;
    s8 s8RefPoc[2];
} ST_HalGopRefSet;

typedef struct
{
    int8 s8GopSize;
    ST_HalGopRefSet stGopRefEntry[4];
} ST_HalShortTermGopRefSet;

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
} ST_HalShortTermEntry;

typedef struct
{
    uint8 u8LongTermRefUpdate;
    uint16 u16LongTermPeriod;
    uint16 u16PocOfLongTermRefPic;
} ST_HalLongTermEntry;

typedef struct
{
    int8 s8VaildShortTermNum;
    int8 s8ExtraShortTermNum;
    ST_HalShortTermGopRefSet stShortTermGopRefSet;
    ST_HalShortTermEntry stShortTerm[9];
    ST_HalLongTermEntry stLongTerm;
    ST_HalShortTermEntry stDeflickerTerm;
} ST_HalDpbRps;

typedef struct
{
    uint8 u8IsUsed;
    uint16 u16Poc;
    ST_VencBuf stDpbBuf[2];
    uint64 u64DpbWriteStartAddr[2];
    uint64 u64DpbReadStartAddr[2];
    ST_VencBuf stIfcHeaderBuf[2];
    uint64 u64IfcWriteStartAddr[2];
    uint64 u64IfcReadStartAddr[2];
    uint8 u8OrderHint;
    uint16 u16RecFullBlkX[2];
    uint16 u16RecFullBlkY[2];
    uint64 u64SadWriteStartAddr;
    uint64 u64SadReadStartAddr;
} ST_HalDpbBufMap;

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
    ST_HalDpbBufMap stVirBufMap[4];
    ST_HalDpbBufMap stPhyBufMap[4];
} ST_HalDpbBufPool;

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
} ST_HalCurFrameRpsInfo;

typedef struct
{
    uint8 u8IfbcLevel0Flag;
    uint8 u8ScalingListMode;
    int8 s8QpOffset;
    uint8 u8MaxReEncodeTimes;
    uint8 u8QIndex;
    uint8 u8SliceQp;
    uint32 u32TargetBit;
    uint32 u32ExGrad;
    ST_VencBuf stReEncodeParam[4];
    ST_VencBuf stAlgLutBuf;
} ST_HalCurFrameRcInfo;

typedef enum
{
    E_FRAME_DONE_SUCCESS = 0,
    E_FRAME_DONE_DROP = 1,
    E_FRAME_DONE_OFLOW = 2,
} E_FRAME_DONE_STATUS;

typedef struct
{
    E_FRAME_DONE_STATUS eFrameDoneStatus;
    int32 s32BitStreamSize;
    uint32 u32Bw;
    uint32 u32TotalAddBufferSize;
    uint32 u32DpbLastAddr[2];
    uint32 u32IfcLastAddr[2];
    uint32 u32SadLastAddr;
    uint64 s64Sse;
    uint32 u32AvgQp;
    uint32 u32AccQp;
    uint32 u32SkipAccQp;
    uint32 u32AccGmb;
    uint32 u32SkipCnt;
    uint16 u16RoiCnt;
    uint8 u8RingDropCnt;
    uint8 u8FrameBitsExceed;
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
    uint32 u32CdefSumDist[8];
    uint8 u8ReEncodeTimes;
    uint32 u32HwEncodeFrameCycle;
    uint16 u16SadPercent[5];
    uint16 u16SadResult[5];
    uint32 u32RcStatus[16];
    uint64 u64BsStartAddr;
    uint32 u32TileSize[16];
    uint32 u32TileEndAlign16Addr[16];
    uint32 u32NextAlign16Addr[16];
    uint8 u8TileEndAddrOffset[16];
    uint16 u16FbcdDbg;
    uint16 u16BspCrc;
    uint32 u32Pu32EtSkipNumber;
    uint64 u64Pu32EtSkipCost;
    uint64 u64TotalEmi;
    uint64 u64BsEmi;
} ST_HalCurFrameDoneInfo;

typedef struct
{
    uint8 u8QpMapEnable;
    uint8 u8FullRangQpMap;
    uint8 u8QpMode;
    uint8 u8BaseQp;
    uint8 u8ForceTypeEnable;
    ST_VencBuf *pstQpMapBuf;
    uint8 u8LambdaMapEnable;
    ST_VencBuf *pstLambdaMapBuf;
    uint8 u8LambdaTableEnable;
    uint16 *pstLambdaTable;
    uint8 u8BgSkip;
    uint32 u32QpMapBlockCnt;
    uint8 u8QpMapPingPongCnt;
    uint32 u32LambdaMapAddrStayeFraNum;
    uint32 u32CusMapAddrStayeFraNum;
} ST_HalCurFrameMapInfo;

typedef struct
{
    E_HAL_RC_MODE eRcMode;
    uint32 u32IntraPeriod;
    uint32 u32SrcFrmRateNum;
    uint32 u32SrcFrmRateDen;
    uint8 u8IQp;
    uint8 u8PQp;
    uint32 u32BitRate;
    uint8 u8MaxIQp;
    uint8 u8MinIQp;
    uint8 u8MaxPQp;
    uint8 u8MinPQp;
    int8 s8IQPDelta;
    uint16 u16MaxIPProp;
    uint32 u32MaxISize;
    uint32 u32MaxPSize;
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
    uint8 u8HvsqpEnable;
    uint8 u8IfbcEnable;
} ST_HalRcParam;

typedef struct
{
    int8 s8IfbcLevel;
    uint8 u8HvsAdaptiveEn;
    int8 s8HvsLevel;
    int8 s8RegCuIncDeltaQp;
    int8 s8RegCuDecDeltaQp;
    int8 s8LambdaCalAlg;
    int8 s8LambdaFactorI;
    int8 s8LambdaFactorP;
    int8 s8DeflickerMode;
    int8 s8QualityStyle;
    int8 s8DeflickerRcMinIntraBitRatio;
    int8 s8DeflickerRcMinIntraBitRatioEx;
    int8 s8DeflickerRcMaxIntraBitDecQp;
    int8 s8DeflickerRcMaxIntraBitIncQp;
    int8 s8BitTolerance;
    int32 s32VbvBufferSize;
    int8 s8VbvBufferInitLevel;
    int8 s8IntitalQp;
    int8 s8MaxIncQp;
    int8 s8MaxDecQp;
    int8 s8AdvanceOptions;
    int8 s8IBitReferPeriod;
    int8 s8MDResponseSpeed;
    int8 s8MDDownSpeedRatio;
    int8 s8StillBRCompensate;
} ST_HalProcAdvanceRcParam;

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
} ST_HalResParam;

typedef struct
{
    uint8 u8EntropyMode;
    uint8 u8Transform8x8Flag;
    E_AVC_PROFILE eProfile;
} ST_HalProfileFeature;

typedef struct
{
    uint32 u32IFrmSizeThr;
    uint32 u32PFrmSizeThr;
} ST_HalFrmThrParam;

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
} ST_HalDblkParam;

typedef struct
{
    int16 s16Intra4x4Penalty;
    int16 s16Intra8x8Penalty;
    int16 s16Intra16x16Penalty;
    int16 s16Intra32x32Penalty;
    int16 s16Inter8x8Penalty;
    int16 s16Inter16x16Penalty;
    int16 s16Inter32x32Penalty;
    int16 s16Skip8x8Penalty;
    int16 s16Skip16x16Penalty;
    int16 s16Skip32x32Penalty;
    int16 s16Cu16SplitPenalty;
    int16 s16Cu32SplitPenalty;
} ST_HalPenaltyParam;

typedef struct
{
    ST_VencBuf stInfoBuffer;
    int8 bDumpEnable;
    E_DUMP_BLOCK_INFO eBlockInfo;
    char s8FileName[64];
} ST_BlockInfoParam;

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
} ST_HalTransParam;

typedef struct
{
    uint8 u8InputRingEnable;
    E_INPUT_RING_BUFFER eInputRingBufMode;
} ST_HalInputRing;

typedef struct
{
    uint8 u8SliceIrqEnable;
    uint8 u8SliceNum;
    uint8 u8EncSliceNum;
    uint16 u16SliceRowCount;
    E_HAL_SLICE_MODE eSliceMode;
} ST_MulitSlice;

typedef struct
{
    int32 s32CdefBits;
    int32 s32CdefDamping;
    int32 s32YStrIdx[8];
    int32 s32UvStrIdx[8];
} ST_HalCdefParam;

typedef struct
{
    uint8 u8LevelYVert;
    uint8 u8LevelYHorz;
    uint8 u8LevelU;
    uint8 u8LevelV;
} ST_HalLpLevelParam;

typedef struct
{
    E_DEFLOAT_MODE enDefloatMode;
    uint16 u16GradThr;
    uint16 u16MvdThr;
    int16 s16Intra32Penalty;
    int16 s16Intra16Penalty;
    int16 s16Intra8Penalty;
} ST_HalDefloatParam;

typedef struct
{
    uint8 u8CurFrameDeflickerEn;
    uint8 u8PreIFrameDeflickerEn;
    uint8 u8BlendAlpha;
    uint8 u8SaoOffset;
    uint8 u8IFrameStableNum;
    int8 s8LastRecPhyIdx;
    int8 s8LastRecVirIdx;
    uint16 u16MsseMaxThr;
    uint16 u16MsseMinThr;
    uint16 u16SadThr;
    uint16 u16GradThr;
    uint16 u16UvdeltaThr;
} ST_HalHwDeflickerFrameParam;

typedef struct
{
    uint8 u8SeqDeflickerEnable;
    uint8 u8DeflickerRightFactor;
    uint8 u8DeflickerBottomFactor;
    uint8 u8DeflickerRightBottomFactor;
    uint8 u8DeflickerRcMaxIntraBitDecQp;
    uint8 u8DeflickerRcMaxIntraBitIncQp;
    uint8 u8RcDeflickerLevel;
    uint8 u8DeflickerRcMinIntraBitRatioEx;
    E_DEFLICKER_MODE eDeflickerHwLevel;
} ST_HalDeflickerSeqParam;

typedef struct
{
    ST_HalLpLevelParam stLpLevel;
    uint8 u8Sharpness;
} ST_HalLoopFilterParam;

typedef struct
{
    int32 s32ScaleEn;
    int32 s32ScaleUseTmv;
    int32 s32ScaleFactorH;
    int32 s32ScaleFactorV;
    int32 s32ScaleFactorHRecip;
    int32 s32ScaleFactorVRecip;
} ST_HalSFrameScaleParam;

typedef struct
{
    uint32 u32AvgCost;
    uint32 u32Pu32SkipNumber;
    uint64 u64Pu32SkipCost;
} ST_HalEarlyTerminateInfo;

typedef struct
{
    int8 s8RefFrameType;
    int8 s8LastRecPhyIdx;
    int8 s8LastRecVirIdx;
    uint8 u8EncHeaderFlag;
    uint8 u8ForceIFlag;
    uint8 u8ForceSkip;
    uint8 u8CdfQCtx;
    uint8 u8FirstAddBuf;
    uint8 u8OffTmvForLongTerm;
    uint8 u8OutputYuv;
    uint8 u8OutputEs;
    uint8 u8DumpCfg;
    uint8 u8DumpBuffer;
    uint8 u8EncodeTileCnt;
    uint8 u8SFrame;
    uint8 u8NextFrameRefLtr;
    uint8 u8NextFrameQpOffset;
    uint8 u8FlushReg;
    uint16 u16InputRingIdx;
    uint16 u16Poc;
    uint16 u16RefPoc;
    uint16 u16ColPoc;
    uint16 u16ColRefPoc;
    uint16 u16LastPoc;
    uint16 u16FrameNum;
    int16 s16scale;
    uint16 u16HeaderLen;
    uint16 u16ReserveHeaderLen;
    uint16 u16OutputWidth;
    uint16 u16OutputHeight;
    uint16 u16ReEncodeHeaderLen[4];
    uint32 u32FrameCnt;
    uint32 u32MemCmdqStartAddr;
    uint32 u32MemCmdqEndAddr;
    uint32 u32MultiTileStartPhyAddr[15];
    uint32 u32IsoLevel;
    uint32 u32RecYsize;
    uint32 u32RecUvsize;
    uint8 u8ReEncodeSliceHeaderBitCnt[4][15];
    uint8 u8ReEncodeSliceHeader[4][15][16];
    ST_HalCurFrameRpsInfo stCurFrameRpsInfo;
    ST_HalCurFrameRcInfo stCurFrameRcInfo;
    ST_HalCurFrameMapInfo stCurFrameMapInfo;
    ST_VencBuf stInputBuf[2];
    ST_VencBuf stInputCompressHeaderBuf[2];
    ST_VencBuf stOutputBuf;
    ST_VencBuf stImiBuf;
    ST_VencBuf stEntoryImiBuf;
    ST_VencBuf stBsImiBuf;
    ST_VencBuf stLf0ImiBuf;
    ST_VencBuf stLf1ImiBuf;
    ST_VencBuf stLf2ImiBuf;
    ST_VencBuf stLf3ImiBuf;
    ST_VencBuf stLf4ImiBuf;
    ST_VencBuf stLf5ImiBuf;
    ST_HalDpbBufMap *pstRefBufMap;
    ST_HalDpbBufMap *pstRecBufMap;
    ST_VencBuf *pstTmvpRefBuf;
    ST_VencBuf *pstTmvpRecBuf;
    ST_VencBuf *pstSseRefBuf;
    ST_VencBuf *pstSseRecBuf;
    ST_VencBuf *pstGopFaceFlagRefBuf;
    ST_VencBuf *pstGopFaceFlagRecBuf;
    ST_HalSadPicBuf *pstSadRefBuf;
    ST_HalSadPicBuf *pstSadRecBuf;
    ST_VencBuf *pstRdoCdfReadBuf;
    ST_VencBuf *pstEntropyCdfReadBuf;
    ST_VencBuf *pstRdoCdfWriteBuf;
    ST_VencBuf *pstEntropyCdfWriteBuf;
    ST_HalCurFrameDoneInfo stCurFrameDoneInfo;
    ST_HalCdefParam stCdefParam;
    ST_HalLoopFilterParam stLoopFilterParam;
    ST_HalSFrameScaleParam stSFrmScaleParam;
    ST_HalEarlyTerminateInfo stHalEarlyTerminateInfo;
    E_VENC_REF_TYPE eRefType;
    E_VENC_REF_TYPE eNextFrameRefType;
} ST_HalFrameParam;

typedef union
{
    struct
    {
        uint8 u8Qp : 6;
        uint8 u8ForceMode : 2;
    } field;
} EncCustomMap;

typedef struct
{
    short int u16Enable;
    short int u16RoiQp;
    short int u16PosX;
    short int u16PosY;
    short int u16RecW;
    short int u16RecH;
} ST_HalRoiIdx;

typedef struct
{
    int s32SrcFrameRate;
    int s32DstFrameRate;
} ST_HalBgfps;

typedef struct
{
    uint8 u8AbsRoi;
    uint32 u32RoiEnable;
    ST_HalRoiIdx stRoiIndex[16];
    ST_HalBgfps stBgFps;
    uint8 u8ForceModeEnable;
    uint8 u8QpmapEnable;
    uint8 u8AbsQpmap;
    uint8 u8FullRangQpMap;
    ST_VencBuf stQpMapBuf;
    uint32 u32QpMapBufReset;
    uint8 u8LambdaMapEnable;
    ST_VencBuf stLambdaMapBuf;
    uint8 u8LambdaMapBufReset;
    uint8 u8LambdaTableEnable;
    uint16 u16LambdaTable[52];
    uint8 u8MapCfgChanged;
} ST_HalCustomMapCfg;

typedef struct
{
    uint8 u8IntraRefreshSeqEn;
    uint32 u8IntraRefreshLineNum;
    uint8 u8IntraRefreshFrameEn;
    uint8 u8IntraRefreshFrameSliceNum;
    uint8 u8IntraRefreshMb;
    uint8 u8IntraRefreshPictureYPosEnd;
    uint8 u8IntraRefreshYPosMin;
    uint8 u8IntraRefreshYPosMax;
    uint8 u8IntraRefreshPosFactor;
} ST_HalIntraRefresh;

typedef struct
{
    ST_VencBuf stCmdqBuf;
    uint32 u32CmdCnt;
} ST_HalVencCmdqBufInfo;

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
    uint8 u8HScaleFactor;
    uint8 u8VScaleFactor;
    E_VENC_SAD_SCALEDOWN eHScaleDownMode;
    E_VENC_SAD_SCALEDOWN eVScaleDownMode;
    uint8 u8RightFactor;
    uint8 u8BottomFactor;
    uint8 u8RightBottomFactor;
    uint8 u8Sad8x8DumpEnable;
    uint32 u32MaxSadBlockCnt;
} ST_HalSadInfo;

typedef struct
{
    uint32 u32FixedRead;
    uint32 u32SadRead;
    uint32 u32SadRefRead;
    uint32 u32TmvpRead;
    uint32 u32GopFlagRead;
    uint32 u32SseRead;
    uint32 u32SadWrite;
    uint32 u32TmvpWrite;
    uint32 u32GopFlagWrite;
    uint32 u32SseWrite;
} ST_HalFixedBw;

typedef struct
{
    uint16 u16DdaHsclRatio;
    uint16 u16DdaVsclRatio;
    uint16 u16DdaOutWidth;
    uint16 u16DdaOutHeight;
} ST_HalEncDdaInfo;

typedef struct
{
    uint8 u8TableId;
    uint16 u16OutSize;
    uint32 u32Ratio;
    uint8 *pu8Table;
    E_VENC_HVSD_FILTER_MODE eFilterMode;
    E_VENC_HVSD_FILTER_SRC eFilterSource;
} ST_HalEncHvsdSubInfo;

typedef struct
{
    ST_HalEncHvsdSubInfo stHsdInfo;
    ST_HalEncHvsdSubInfo stVsdInfo;
} ST_HalEncHvsdInfo;

typedef struct
{
    E_VENC_SCDN_MODE eScdnMode;
    ST_HalEncDdaInfo stDdaInfo;
    ST_HalEncHvsdInfo stHvsdInfo;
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
} ST_HalEncScdnInfo;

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
} ST_HalScalingListInfo;

typedef struct
{
    union
    {
        struct
        {
            uint32 u32VenCtrlRiscClkEnInit : 1;
            uint32 u32VenEmiClkEnInit : 1;
            uint32 u32VenTmvClkEnInit : 1;
            uint32 u32VenCurClkEnInit : 1;
            uint32 u32VenRefClkEnInit : 1;
            uint32 u32VenRefSramClkEnInit : 1;
            uint32 u32VenImePmeFmeClkEnInit : 1;
            uint32 u32VenPrmdClkEnInit : 1;
            uint32 u32VenFsppClkEnInit : 1;
            uint32 u32VenIntraClkEnInit : 1;
            uint32 u32VenIntraHevcClkEnInit : 1;
            uint32 u32VenIntraAvcClkEnInit : 1;
            uint32 u32VenIntraAv1ClkEnInit : 1;
            uint32 u32VenIntraHevcAv1ClkEnInit : 1;
            uint32 u32VenMdClkEnInit : 1;
            uint32 u32VenMdInterClkEnInit : 1;
            uint32 u32VenMdHevcClkEnInit : 1;
            uint32 u32VenMdAvcClkEnInit : 1;
            uint32 u32VenMdAv1ClkEnInit : 1;
            uint32 u32VenMdHevcAv1ClkEnInit : 1;
            uint32 u32VenBsClkEnInit : 1;
            uint32 u32VenBsCabacClkEnInit : 1;
            uint32 u32VenBsCavlcClkEnInit : 1;
            uint32 u32VenBsHevcClkEnInit : 1;
            uint32 u32VenBsAvcClkEnInit : 1;
            uint32 u32VenBsAv1ClkEnInit : 1;
            uint32 u32VenLfClkEnInit : 1;
            uint32 u32VenLfHevcClkEnInit : 1;
            uint32 u32VenLfAv1ClkEnInit : 1;
            uint32 u32VenLfHevcAv1ClkEnInit : 1;
            uint32 u32VenRateClkEnInit : 1;
            uint32 u32VenRateHevcAvcClkEnInit : 1;
        };
        uint32 u32ClkSet0;
    };
    union
    {
        struct
        {
            uint32 u32VenRateAvcClkEnInit : 1;
            uint32 u32VenRateAv1ClkEnInit : 1;
            uint32 u32VenDumpClkEnInit : 1;
            uint32 u32VenDumpRiscvClkEnInit : 1;
            uint32 u32VenTraceClkEnInit : 1;
            uint32 u32VenMcClkEnInit : 1;
            uint32 u32VenMcHevcClkEnInit : 1;
            uint32 u32VenSadClkEnInit : 1;
            uint32 u32VenSadldClkEnInit : 1;
            uint32 u32VenSseldClkEnInit : 1;
            uint32 u32VenLastgopldClkEnInit : 1;
            uint32 u32VenCurFaceClkEnInit : 1;
            uint32 u32VenDebugEnInit : 1;
            uint32 u32VenSadRefldClkEnInit : 1;
            uint32 u32VenInterFrameClkEnInit : 1;
            uint32 u32VenRefBlockClkEnInit : 1;
        };
        uint32 u32ClkSet1;
    };
} ST_HalVcodecMcg;

typedef struct
{
    int (*funcFlushCacheCb)(void *, unsigned int);
    ST_HalResParam stResParam;
    ST_HalProfileFeature stProfileFeature;
    ST_HalFrmThrParam stFrmThrParam;
    ST_HalDblkParam stDblkParam;
    ST_HalTransParam stTransParam;
    ST_MulitSlice stMulitSlice;
    ST_HalRcParam stRcParam;
    ST_BlockInfoParam stBlockInfoParam[7];
    uint8 u8RcChanged;
    uint8 u8RealTimeFps;
    union
    {
        ST_HalAv1eVui stAv1eVui;
        ST_HalMheVui stMheVui;
        ST_HalMfeVui stMfeVui;
    };
    u8 *pUserData;
    s16 s16UserDataTotalSize;
    s16 s16UserDataSize;
    s16 s16UserDataCnt;
    ST_HalCustomMapCfg stCustomMapCfg;
    ST_HalScalingListInfo stScalingListInfo;
    ST_HalDeflickerSeqParam stDeflickerSeqParam;
    uint8 u8CtxId;
    uint8 u8LongTermFlag;
    uint8 u8RecRefRingEnable;
    uint8 u8RefIfcEnable;
    uint8 u8SaoEnFlag;
    uint8 u8CdefEnable;
    uint8 u8TmvpEnable;
    uint8 u8IntraStrongSmooth;
    uint8 u8TransformSkip;
    uint8 u8PreLoadEnable;
    uint8 u8PrevCtxId;
    uint8 u8NextCtxId;
    uint8 u8EarlyTerminateEnable;
    uint8 u8AvcPocType;
    uint8 u8Colorbar;
    uint8 u8RecYRatio;
    uint8 u8RecUvRatio;
    uint8 u8AvcNoReorder;
    uint16 u16RegisterNum;
    uint16 u16SFramePoc;
    uint16 u16MaxFrameSizeRatio;
    ST_HalInputRing stInputRing;
    ST_PartUpdateBitMap stPartialUpdate;
    ST_HalDpbBufPool stDpbBufPool;
    ST_HalDpbRps stDpbRps;
    E_HAL_GOP_LAYER eRefLayerMode;
    ST_VencBuf stHeaderBuf;
    ST_VencBuf stRiscvFrameBuf;
    ST_VencBuf stTmvpBuf[4];
    ST_VencBuf stInstMixBuf;
    ST_VencBuf stAlgMixBuf;
    ST_VencBuf stDumpRegMapBuf;
    ST_VencBuf stEntropyBuf0;
    ST_VencBuf *pstEntropyBuf1;
    ST_VencBuf stRegMapBuf;
    ST_VencBuf stScalingListBuf;
    ST_VencBuf stFrameDumpMapBuf;
    ST_VencBuf stHwMapBuf;
    E_COMPRESS_MODE eInputCompressMode;
    ST_HalIntraRefresh stIntraRefresh;
    ST_VencBuf stRdoCdfTableBuf[2];
    ST_VencBuf stEntropyCdfTableBuf[2];
    ST_HalVencCmdqBufInfo stCmdqBufInfo;
    ST_HalSadInfo stSadInfo;
    ST_HalSadPicBuf stSadPicBuf[4];
    ST_VencBuf stSadResultBuf;
    ST_VencBuf stSseBuf[4];
    ST_VencBuf stGopFaceFlagBuf[4];
    ST_HalEncScdnInfo stScdnInfo;
    ST_VencBuf *pstRdoCdfInitValBuf;
    ST_VencBuf *pstEntropyCdfInitValBuf;
    ST_VencBuf stBsBufInfo;
    ST_VencBuf stPmvBufInfo;
    void *pVenSadFbcdRingBase;
    void *pVenScdnBase;
    void *pGpctrlBase;
    void *pVenUdmaBase;
    void *pstRcPicParam;
    void *pstRcUpdateRegIn;
    uint8 u8DumpPath[128];
    uint8 u8SeqDumpPath[128];
    ST_HalVcodecMcg stMcg;
    ST_HalFixedBw stFixedBw;
    ST_VencBuf stReEncodeMixBuf;
    ST_VencBuf stReEncodeRegMapBuf[4];
    ST_VencBuf stReEncodeDumpBuf[4];
    ST_VencBuf stReEncodeRiscvFrameBuf[4];
} ST_HalSeqParam;

typedef struct
{
    reg_reg_ven0 stRegVen0;
    reg_reg_ven1 stRegVen1;
    reg_reg_av1 stRegAv1;
    reg_reg_avc stRegAvc;
    reg_reg_hevc stRegHevc;
    reg_reg_ven_udma stRegUdma;
    reg_reg_ven_udma_ctrl stRegUdmaCtrl;
} ST_HalVencHwReg;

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
    uint64 u64TotalByte;
} VcodecCtxStatic_t;

typedef struct
{
    uint8 u8SliceQp;
    uint8 u8DoneAvgQp;
    uint32 u32TargetBit;
    int32 s32BitStreamSize;
    int64 s64RealDist;
} ST_CtxLastIPRcParam;

typedef struct
{
    uint32 u32MaxRecYSize;
    uint32 u32MaxRecUvSize;
    uint32 u32RecYOverflowCnt;
    uint32 u32RecUvOverflowCnt;
} VcodecCtxRecStatic_t;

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
    ST_PerformanceStatic stDoneStart;
} ST_CtxStartEndTime;

#endif
