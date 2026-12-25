#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_SSTAR_V5_VENC_INC_HAL_VENC_EXTEND_SYNTAX_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_SSTAR_V5_VENC_INC_HAL_VENC_EXTEND_SYNTAX_H_

#include "../../../../../common/inc/mhve_def.h"

typedef enum
{
    E_AV1_LEVEL_SEQ_LEVEL_2_0 = 0,
    E_AV1_LEVEL_SEQ_LEVEL_2_1 = 1,
    E_AV1_LEVEL_SEQ_LEVEL_2_2 = 2,
    E_AV1_LEVEL_SEQ_LEVEL_2_3 = 3,
    E_AV1_LEVEL_SEQ_LEVEL_3_0 = 4,
    E_AV1_LEVEL_SEQ_LEVEL_3_1 = 5,
    E_AV1_LEVEL_SEQ_LEVEL_3_2 = 6,
    E_AV1_LEVEL_SEQ_LEVEL_3_3 = 7,
    E_AV1_LEVEL_SEQ_LEVEL_4_0 = 8,
    E_AV1_LEVEL_SEQ_LEVEL_4_1 = 9,
    E_AV1_LEVEL_SEQ_LEVEL_4_2 = 10,
    E_AV1_LEVEL_SEQ_LEVEL_4_3 = 11,
    E_AV1_LEVEL_SEQ_LEVEL_5_0 = 12,
    E_AV1_LEVEL_SEQ_LEVEL_5_1 = 13,
    E_AV1_LEVEL_SEQ_LEVEL_5_2 = 14,
    E_AV1_LEVEL_SEQ_LEVEL_5_3 = 15,
    E_AV1_LEVEL_SEQ_LEVEL_6_0 = 16,
    E_AV1_LEVEL_SEQ_LEVEL_6_1 = 17,
    E_AV1_LEVEL_SEQ_LEVEL_6_2 = 18,
    E_AV1_LEVEL_SEQ_LEVEL_6_3 = 19,
    E_AV1_LEVEL_SEQ_LEVEL_7_0 = 20,
    E_AV1_LEVEL_SEQ_LEVEL_7_1 = 21,
    E_AV1_LEVEL_SEQ_LEVEL_7_2 = 22,
    E_AV1_LEVEL_SEQ_LEVEL_7_3 = 23,
    E_AV1_LEVEL_SEQ_LEVELS = 24,
    E_AV1_LEVEL_SEQ_LEVEL_MAX = 31,
} E_AV1_LEVEL;

typedef enum
{
    E_HAL_AV1E_CP_RESERVED_0 = 0,
    E_HAL_AV1E_CP_BT_709 = 1,
    E_HAL_AV1E_CP_UNSPECIFIED = 2,
    E_HAL_AV1E_CP_RESERVED_3 = 3,
    E_HAL_AV1E_CP_BT_470_M = 4,
    E_HAL_AV1E_CP_BT_470_B_G = 5,
    E_HAL_AV1E_CP_BT_601 = 6,
    E_HAL_AV1E_CP_SMPTE_240 = 7,
    E_HAL_AV1E_CP_GENERIC_FILM = 8,
    E_HAL_AV1E_CP_BT_2020 = 9,
    E_HAL_AV1E_CP_XYZ = 10,
    E_HAL_AV1E_CP_SMPTE_431 = 11,
    E_HAL_AV1E_CP_SMPTE_432 = 12,
    E_HAL_AV1E_CP_RESERVED_13 = 13,
    E_HAL_AV1E_CP_EBU_3213 = 22,
    E_HAL_AV1E_CP_RESERVED_23 = 23,
} E_HAL_AV1E_COLOR_PRIMARIES;

typedef enum
{
    E_HAL_AV1E_TC_RESERVED_0 = 0,
    E_HAL_AV1E_TC_BT_709 = 1,
    E_HAL_AV1E_TC_UNSPECIFIED = 2,
    E_HAL_AV1E_TC_RESERVED_3 = 3,
    E_HAL_AV1E_TC_BT_470_M = 4,
    E_HAL_AV1E_TC_BT_470_B_G = 5,
    E_HAL_AV1E_TC_BT_601 = 6,
    E_HAL_AV1E_TC_SMPTE_240 = 7,
    E_HAL_AV1E_TC_LINEAR = 8,
    E_HAL_AV1E_TC_LOG_100 = 9,
    E_HAL_AV1E_TC_LOG_100_SQRT10 = 10,
    E_HAL_AV1E_TC_IEC_61966 = 11,
    E_HAL_AV1E_TC_BT_1361 = 12,
    E_HAL_AV1E_TC_SRGB = 13,
    E_HAL_AV1E_TC_BT_2020_10_BIT = 14,
    E_HAL_AV1E_TC_BT_2020_12_BIT = 15,
    E_HAL_AV1E_TC_SMPTE_2084 = 16,
    E_HAL_AV1E_TC_SMPTE_428 = 17,
    E_HAL_AV1E_TC_HLG = 18,
    E_HAL_AV1E_TC_RESERVED_19 = 19,
} E_HAL_AV1E_TRANSFER_CHARACTERISTICS;

typedef enum
{
    E_HAL_AV1E_MC_IDENTITY = 0,
    E_HAL_AV1E_MC_BT_709 = 1,
    E_HAL_AV1E_MC_UNSPECIFIED = 2,
    E_HAL_AV1E_MC_RESERVED_3 = 3,
    E_HAL_AV1E_MC_FCC = 4,
    E_HAL_AV1E_MC_BT_470_B_G = 5,
    E_HAL_AV1E_MC_BT_601 = 6,
    E_HAL_AV1E_MC_SMPTE_240 = 7,
    E_HAL_AV1E_MC_SMPTE_YCGCO = 8,
    E_HAL_AV1E_MC_BT_2020_NCL = 9,
    E_HAL_AV1E_MC_BT_2020_CL = 10,
    E_HAL_AV1E_MC_SMPTE_2085 = 11,
    E_HAL_AV1E_MC_CHROMAT_NCL = 12,
    E_HAL_AV1E_MC_CHROMAT_CL = 13,
    E_HAL_AV1E_MC_ICTCP = 14,
    E_HAL_AV1E_MC_RESERVED_15 = 15,
} E_HAL_AV1E_MATRIX_COEFFICIENTS;

typedef struct
{
    uint8 s8AspectRatioInfoPresentFlag;
    uint8 u8AspectRatioIdc;
    uint16 u16SarW;
    uint16 u16SarH;
} ST_HalMheAspectRationInfo;

typedef struct
{
    int8 s8OverscanInfoPresentFlag;
    int8 s8OverscanAppropriateFlag;
} ST_MheOverscanInfo;

typedef struct
{
    int8 s8VideoSignalPres;
    int8 s8VideoFormat;
    int8 s8VideoFullRange;
    int8 s8ColourDescPres;
    int8 s8ColourPrimaries;
    int8 s8TransfCharacter;
    int8 s8MatrixCoeffs;
} ST_HalMheVideoSignal;

typedef struct
{
    uint8 u8TimingInfoPres;
    uint8 u8PocProportionalToTimingFlag;
    uint8 u8HrdParametersPres;
    uint32 u32NumUnitsInTick;
    uint32 u32TimeScale;
    uint32 u32NumTicksPocDiffOneMinus1;
} ST_HalMheTimingInfo;

typedef struct
{
    uint8 u8ChromaLocInfoPresentFlag;
    uint8 u8ChromaSampleLocTypeTopField;
    uint8 u8ChromaSampleLocTypeBottomField;
} ST_HalMheVuiChromaLocInfo;

typedef struct
{
    uint8 u8DefaultDisplayWindowFlag;
    uint16 u16DefDispWinLeftOffset;
    uint16 u16DefDispWinRightOffset;
    uint16 u16DefDispWinTopOffset;
    uint16 u16DefDispWinBottomOffset;
} ST_HalMheVuiDispWin;

typedef struct
{
    ST_HalMheAspectRationInfo stAspectRatioInfo;
    ST_MheOverscanInfo stOverscanInfo;
    ST_HalMheVideoSignal stVideoSignal;
    ST_HalMheTimingInfo stTimingInfo;
    ST_HalMheVuiChromaLocInfo StChromaLocInfo;
    ST_HalMheVuiDispWin stDispWin;
} ST_HalMheVui;

typedef struct
{
    uint8 u8TimingInfoPres;
    uint8 u8FixedFrameRate;
    uint32 u32NumUnitsInTick;
    uint32 u32TimeScale;
} ST_HalMfeTimingInfo;

typedef struct
{
    uint8 u8AspectRatioInfoPresentFlag;
    uint8 u8AspectRatioIdc;
    uint16 u16SarW;
    uint16 u16SarH;
} ST_HalMfeAspectRationInfo;

typedef struct
{
    int8 s8OverscanInfoPresentFlag;
    int8 s8OverscanAppropriateFlag;
} ST_MfeOverscanInfo;

typedef struct
{
    int8 s8VideoSignalPres;
    int8 s8VideoFormat;
    int8 s8VideoFullRange;
    int8 s8ColourDescPres;
    int8 s8ColourPrimaries;
    int8 s8TransfCharacter;
    int8 s8MatrixCoeffs;
} ST_HalMfeVideoSignal;

typedef struct
{
    uint8 u8BitstreamRestrictionFlag;
    uint8 u8MvsOverPicBoundariesFlag;
    uint32 u32MaxBytesPerPicDenom;
    uint32 u32MaxBitsPerMbDenom;
    uint8 u8Log2MaxMvLengthHor;
    uint8 u8Log2MaxMvLengthVer;
    uint8 u8MaxNumReorderFrames;
    uint8 u8MaxDecFrameBuffering;
} ST_HalMfeBitstreamRestriction;

typedef struct
{
    ST_HalMfeAspectRationInfo stAspectRatioInfo;
    ST_MfeOverscanInfo stOverscanInfo;
    ST_HalMfeVideoSignal stVideoSignal;
    ST_HalMfeTimingInfo stTimingInfo;
    uint8 u8PicStructPresentFlag;
    ST_HalMfeBitstreamRestriction stBitstreamRestriction;
} ST_HalMfeVui;

typedef struct
{
    uint32 u32NumUnintsInDisplayTick;
    uint32 u32TimeScale;
    int8 s8EqualPictureInterval;
    uint32 u32NumTicksPerPictureMinus1;
} ST_HalAv1eTimingInfo;

typedef struct
{
    uint32 u32NumUnitsInDecodingTick;
    int8 s8EncoderDecoderBufferDelayLengthMinus1;
    int8 s8BufferRemovalTimeLengthMinus1;
    int8 s8FramePresentationTimeLengthMinus1;
} ST_HalAv1eDecModelInfo;

typedef struct
{
    uint32 u32BufferRemovalTime;
} ST_HalAv1eOpTimingInfo;

struct aom_dec_model_op_parameters
{
    int8 s8DecoderModelParamPresentFlag;
    int64 s64Bitrate;
    int64 s64BufferSize;
    uint32 u32DecoderBufferDelay;
    uint32 u32EncoderBufferDelay;
    int8 s8LowDelayModeFlag;
    int8 s8DisplayModelParamPresent_flag;
    int8 s8InitialDisplayDelayMinus1;
};

typedef struct aom_dec_model_op_parameters ST_HalAv1eDecModelOpPatameters;

typedef struct
{
    uint8 u8TimingInfoPresentFlag;
    ST_HalAv1eTimingInfo stAv1eTimingInfo;
    uint8 u8DecoderModelInfoPresentFlag;
    ST_HalAv1eDecModelInfo stBufferModel;
    uint8 u8InitialDisplayDelayPresentFlag;
    int s32OperatingPointsCntMinus1;
    int s32OperatingPointIdc[32];
    E_AV1_LEVEL SeqLevelIdx[32];
    uint8 u8Tier[32];
    ST_HalAv1eDecModelOpPatameters stOpParams[33];
    ST_HalAv1eOpTimingInfo stOpFrameTiming[33];
    uint8 u8ColorDescriptionPresentFlag;
    E_HAL_AV1E_COLOR_PRIMARIES eColorPrimaries;
    E_HAL_AV1E_TRANSFER_CHARACTERISTICS eTransferCharacteristics;
    E_HAL_AV1E_MATRIX_COEFFICIENTS eMatrixCoefficients;
} ST_HalAv1eVui;

#endif
