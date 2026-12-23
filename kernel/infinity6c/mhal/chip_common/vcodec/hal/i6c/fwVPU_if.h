#ifndef _MHAL_CHIP_COMMON_VCODEC_HAL_I6C_FWVPU_IF_H_
#define _MHAL_CHIP_COMMON_VCODEC_HAL_I6C_FWVPU_IF_H_


typedef enum
{
    CHIP_ID_NONE = 0,
    CHIP_ID_I6E = 1,
    CHIP_ID_I6B0 = 2,
    CHIP_ID_M6 = 3,
    CHIP_ID_I7 = 4,
    CHIP_ID_M6P = 5,
    CHIP_ID_I6C = 6,
    CHIP_ID_P5 = 7,
    CHIP_ID_MAX = 8,
} chip_id_t;

typedef enum
{
    STATE_PREPARE = 0,
    STATE_PREPARE_DONE = 1,
    STATE_INIT = 2,
    STATE_RUN = 3,
    STATE_DONE = 4,
    STATE_INVALID = 5,
} hw_state_t;

typedef enum
{
    E_RING_OVERFLOW_BUF_OVERFLOW_HW = 0,
    E_RING_OVERFLOW_STATUS_OVERFLOW_HW = 1,
    E_RING_OVERFLOW_NOT_START_SW = 2,
    E_RING_OVERFLOW_IFC_ERR_HW = 3,
    E_RING_OVERFLOW_TIMEOUT_HW = 4,
    E_RING_OVERFLOW_PRE_CHN_ERROR_SW = 5,
    E_RING_OVERFLOW_2ND_CHECK_SW = 6,
} E_RING_OVERFLOW;

typedef struct
{
    short unsigned int u16MinQpScaling;
    short unsigned int u16RcSceneRecover;
    short unsigned int u16RcBitrateTolerance;
    unsigned char u8ChangeRcForceI;
    unsigned char u8VpsTimeInfoEn;
    unsigned char u8CustAvcSps;
    unsigned char u8MoreIQpClipRange;
} __attribute__((aligned(64))) shm_in_param_t;

typedef struct
{
    shm_in_param_t stInParam __attribute__((aligned(64)));
    long long int s64LongTermBufSize;
    long long int s64LongTermCurrLevel;
    long long int s64LongTermMaxLevel;
    long long int s64LongTermMinLevel;
    long long int s64LongTermUseShortMaxLevel;
    long long int s64LongTermResetLevel;
    int s32LongTermState;
    int s32Grad;
    int s32Md;
    int s32StillPercent;
    short unsigned int id;
    short unsigned int u16Reserve0;
    int s32NumProcessedMb;
    int runStage;
    int doneStage;
    int status;
    int cmd;
    int s32FrameNum;
    hw_state_t state;
    int reason;
    int s32NumSubframeDropped;
    int s32NumSubframeForceOff;
    short unsigned int u16CmdNextStageFixCnt;
    short unsigned int u16CmdTimeoutCnt;
    short unsigned int u16WaitCmdqFailedCnt;
    unsigned int u32DramEnqueueCnt;
    unsigned int u32VlcNewCheckCnt;
    unsigned int u32IfcErrCnt;
    unsigned int u32IfcLastErrValue;
    unsigned int u32PayloadSize[4][2];
} __attribute__((aligned(64))) shm_inst_t;

typedef struct
{
    unsigned int u32VpuClk;
    char criticalMsg[128];
    unsigned int u32DumpLogCnt;
    unsigned int u32BufferAlignErr;
    unsigned int u32VuiDataError[2];
} shm_dev_t;

struct h264_hrd
{
    int s32NalHrdParametersPresentFlag;
    int s32NalCpbCntMinus1;
    int s32NalBitRateScale;
    int s32NalCpbSizeScale;
    int s32NalBitRateValueMinus1[4];
    int s32NalCpbSizeValueMinus1[4];
    int s32NalVbrCbrFlag[4];
    int s32NalInitialCpbRemovalDelayLengthMinus1;
    int s32NalCpbRemovalDelayLengthMinus1;
    int s32NalDpbOutputDelayLengthMinus1;
    int s32NalTimeOffsetLength;
};

typedef struct h264_hrd h264_hrd_t;

struct h264_bit_restric
{
    int s32BitstreamRestrictionFlag;
    int s32MotionVectorsOverPicBoundariesFlag;
    int s32MaxBytesPerPicDenom;
    int s32MaxBitsPerMbDenom;
    int s32Log2MaxMvLengthVertical;
    int s32Log2MaxMvLengthHorizontal;
    int s32NumReorderFrames;
    int s32MaxDecFrameBuffering;
};

typedef struct h264_bit_restric h264_bit_restric_t;

struct h264_buffering_period
{
    unsigned char u8Enable;
    int s32InitialCpbRemovalDelay[4];
    int s32InitialCpbRemovalDelayOffset[4];
};

typedef struct h264_buffering_period h264_buffering_priod_t;

struct h264_pic_timing
{
    unsigned char u8Enable;
    int s32CpbRemovalDelay;
    int s32DpbOutputDelay;
    int s32PicStruct;
};

typedef struct h264_pic_timing h264_pic_timing_t;

struct h264_sei_message
{
    int s32SpsId;
    h264_buffering_priod_t stBufferingPriod;
    h264_pic_timing_t stPicTiming;
    int s32NumClockTS;
};

typedef struct h264_sei_message h264_sei_mesage_t;

struct aspect_ration_info
{
    int bAspectRatioInfoPresentFlag;
    int s32AspectRatioIdc;
    int s32SarW;
    int s32SarH;
};

typedef struct aspect_ration_info aspect_ration_info_t;

struct overscan_info
{
    int bOverscanInfoPresentFlag;
    int bOverscanAppropriateFlag;
};

typedef struct overscan_info overscan_info_t;

struct video_signal
{
    int bVideoSignalPres;
    int s32VideoFormat;
    int bVideoFullRange;
    int bColourDescPres;
    int s32ColourPrimaries;
    int s32TransfCharacter;
    int s32MatrixCoeffs;
};

typedef struct video_signal video_signal_t;

struct timing_info
{
    int bTimingInfoPres;
    unsigned int u32NumUnitsInTick;
    unsigned int u32TimeScale;
    union
    {
        int bFixedFrameRate;
        int s32NumTicksPocDiffOneMinus1;
    };
    unsigned char u8PocProportionalToTimingFlag;
    unsigned char bHrdParametersPres;
};

typedef struct timing_info st_timing_info_t;

struct h264_vui
{
    aspect_ration_info_t stAspectRatioInfo;
    overscan_info_t stOverscanInfo;
    video_signal_t stVideoSignal;
    st_timing_info_t stTimingInfo;
    h264_hrd_t stNalHrd;
    h264_hrd_t stVclHrd;
    int s32LowDelayHrdFlag;
    int s32PicStructPresentFlag;
    h264_bit_restric_t stBitRestric;
};

typedef struct h264_vui h264_vui_t;

struct h265_buffering_period
{
    unsigned char bEnable;
    unsigned char u8IrapCpbParamsPresentFlag;
    unsigned int u32CpbDelayOffset;
    unsigned int u32DpbDelayOffset;
    unsigned char u8ConcatenationFlag;
    unsigned int u32AuCpbRemovalDelayDeltaMinus1;
    unsigned int u32NalInitialCpbRemovalDelay[4];
    unsigned int u32NalInitialCpbRemovalOffset[4];
    unsigned int u32NalInitialAltCpbRemovalDelay[4];
    unsigned int u32NalInitialAltCpbRemovalOffset[4];
    unsigned int u32VclInitialCpbRemovalDelay[4];
    unsigned int u32VclInitialCpbRemovalOffset[4];
    unsigned int u32VclInitialAltCpbRemovalDelay[4];
    unsigned int u32VclInitialAltCpbRemovalOffset[4];
    unsigned char u8UseAltCpbParamsFlag;
};

typedef struct h265_buffering_period h265_buffering_priod_t;

struct h265_pic_timing
{
    unsigned char bEnable;
    unsigned char u8PicStruct;
    unsigned char u8SourceScanType;
    unsigned char u8DuplicateFlag;
    unsigned int u32AuCpbRemovalDelayMinus1;
    unsigned int u32PicDpbOutputDelay;
    unsigned int u32PicDpbOutputDuDelay;
    unsigned int u32NumDecodingUnitsMinus1;
    unsigned char u8DuCommonCpbRemovalDelayFlag;
    unsigned int u32DuCommonCpbRemovalDelayIncrementMinus1;
    unsigned int u32NumNalusInDuMinus1[4];
    unsigned int u32DuCpbRemovalDelayIncrementMinus1[4];
};

typedef struct h265_pic_timing h265_pic_timing_t;

struct h265_sei_message
{
    int s32BpSeqParameterSetId;
    h265_buffering_priod_t stBufferingPriod;
    h265_pic_timing_t stPicTiming;
};

typedef struct h265_sei_message h265_sei_mesage_t;

struct h265_bit_restric
{
    unsigned char u8BitstreamRestrictionFlag;
    unsigned char u8TilesFixedStructureFlag;
    unsigned char u8MotionVectorsOverPicBoundariesFlag;
    unsigned char u8RestrictedRefPicListsFlag;
    unsigned int u32MinSpatialSegmentationIdc;
    int s32MaxBytesPerPicDenom;
    int s32MaxBitsPerMbDenom;
    int s32Log2MaxMvLengthHorizontal;
    int s32Log2MaxMvLengthVertical;
};

typedef struct h265_bit_restric h265_bit_restric_t;

struct h265_sublayer_hrd
{
    unsigned int u32BitRateValueMinus1[4];
    unsigned int u32CpbSizeValueMinus1[4];
    unsigned int u32CpbSizeDuValueMinus1[4];
    unsigned int u32BitRateDuValueMinus1[4];
    unsigned char u8CbrFlag[4];
};

typedef struct h265_sublayer_hrd h265_sublayer_hrd_t;

struct h265_vui_hrd
{
    unsigned char u8NalHrdParametersPresentFlag;
    unsigned char u8VclHrdParametersPresentFlag;
    unsigned char u8SubPicHrdParamsPresentFlag;
    unsigned int u32TickDivisorMinus2;
    unsigned int u32DuCpbRemovalDelayIncrementLengthMinus1;
    unsigned char u8SubPicCpbParamsInPicTimingSeiFlag;
    unsigned int u32DpbOutputDelayDuLengthMinus1;
    unsigned int u32BitRateScale;
    unsigned int u32CpbSizeScale;
    unsigned int u32CpbSizeDuScale;
    unsigned int u32InitialCpbRemovalDelayLengthMinus1;
    unsigned int u32AuCpbRemovalDelayLengthMinus1;
    unsigned int u32DpbOutputDelayLengthMinus1;
    unsigned char u8FixedPicRateGeneralFlag[4];
    unsigned char u8FixedPicRateWithinCvsFlag[4];
    unsigned int u32ElementalDurationInTcMinus1[4];
    unsigned char u8LowDelayHrdFlag[4];
    unsigned int u32CpbCntMinus1[4];
    h265_sublayer_hrd_t stSublayerNalHrd;
    h265_sublayer_hrd_t stSublayerVclHrd;
};

typedef struct h265_vui_hrd h265_vui_hrd_t;

struct h265_vui_chroma_loc_info
{
    unsigned char u8ChromaLocInfoPresentFlag;
    unsigned int u32ChromaSampleLocTypeTopField;
    unsigned int u32ChromaSampleLocTypeBottomField;
};

typedef struct h265_vui_chroma_loc_info h265_vui_chroma_loc_info_t;

struct h265_vui_disp_win
{
    unsigned char u8DefaultDisplayWindowFlag;
    unsigned int u32DefDispWinLeftOffset;
    unsigned int u32DefDispWinRightOffset;
    unsigned int u32DefDispWinTopOffset;
    unsigned int u32DefDispWinBottomOffset;
};

typedef struct h265_vui_disp_win h265_vui_disp_win_t;

struct h265_vui
{
    aspect_ration_info_t stAspectRatioInfo;
    overscan_info_t stOverscanInfo;
    video_signal_t stVideoSignal;
    st_timing_info_t stTimingInfo;
    h265_vui_chroma_loc_info_t stChromaLocInfo;
    unsigned char u8NeutralChromaIndicationFlag;
    unsigned char u8FieldSeqFlag;
    unsigned char u8FrameFieldInfoPresentFlag;
    h265_vui_disp_win_t stDispWin;
    h265_vui_hrd_t stHrd;
    h265_bit_restric_t stBitRestric;
};

typedef struct h265_vui h265_vui_t;

typedef enum
{
    E_RING_BUF_ONE = 0,
    E_RING_BUF_HALF = 1,
    E_RING_BUF_WITHIN_ONE_ANY = 2,
    E_RING_BUF_AUTO = 3,
    E_RING_BUF_UDMA = 4,
} RingBufMode;

typedef union
{
    struct
    {
        unsigned int u32Inst0 : 8;
        unsigned int u32Inst1 : 8;
        unsigned int u32Inst2 : 8;
        unsigned int u32ValidBits : 3;
        unsigned int u32Reserve : 1;
        unsigned int u32RdPtr : 2;
        unsigned int u32WrPtr : 2;
    } stRegInstVal;
    unsigned int u32RegInstVal;
} U_RegInstIrq;

typedef struct
{
    unsigned char u8ScalList4[6][16];
    unsigned char u8ScalList8[6][64];
} avc_enc_sl_t;

typedef struct
{
    unsigned char u8ScalList4[6][16];
    unsigned char u8ScalList8[6][64];
    unsigned char u8ScalList16[6][64];
    unsigned char u8ScalList32[6][64];
    unsigned char u8ScalList16Dc[6];
    unsigned char u8ScalList32Dc[2];
} sl_t;

#endif
