#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_SSTAR_V5_MHE_INC_HAL_MHE_SYNTAX_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_SSTAR_V5_MHE_INC_HAL_MHE_SYNTAX_H_

#include "../../../../../common/inc/mhve_def.h"
#include "../../venc/inc/hal_venc_common.h"
#include "../../venc/inc/hal_venc_extend_syntax.h"

typedef enum
{
    E_HEVC_NAL_TYPE_TRAIL_N = 0,
    E_HEVC_NAL_TYPE_TRAIL_R = 1,
    E_HEVC_NAL_TYPE_TSA_N = 2,
    E_HEVC_NAL_TYPE_TSA_R = 3,
    E_HEVC_NAL_TYPE_STSA_N = 4,
    E_HEVC_NAL_TYPE_STSA_R = 5,
    E_HEVC_NAL_TYPE_RADL_N = 6,
    E_HEVC_NAL_TYPE_RADL_R = 7,
    E_HEVC_NAL_TYPE_RASL_N = 8,
    E_HEVC_NAL_TYPE_RASL_R = 9,
    E_HEVC_NAL_TYPE_RSV_VCL_N10 = 10,
    E_HEVC_NAL_TYPE_RSV_VCL_R11 = 11,
    E_HEVC_NAL_TYPE_RSV_VCL_N12 = 12,
    E_HEVC_NAL_TYPE_RSV_VCL_R13 = 13,
    E_HEVC_NAL_TYPE_RSV_VCL_N14 = 14,
    E_HEVC_NAL_TYPE_RSV_VCL_R15 = 15,
    E_HEVC_NAL_TYPE_BLA_W_LP = 16,
    E_HEVC_NAL_TYPE_BLA_W_RADL = 17,
    E_HEVC_NAL_TYPE_BLA_N_LP = 18,
    E_HEVC_NAL_TYPE_IDR_W_RADL = 19,
    E_HEVC_NAL_TYPE_IDR_N_LP = 20,
    E_HEVC_NAL_TYPE_CRA_NUT = 21,
    E_HEVC_NAL_TYPE_RSV_IRAP_VCL22 = 22,
    E_HEVC_NAL_TYPE_RSV_IRAP_VCL23 = 23,
    E_HEVC_NAL_TYPE_VPS_NUT = 32,
    E_HEVC_NAL_TYPE_SPS_NUT = 33,
    E_HEVC_NAL_TYPE_PPS_NUT = 34,
    E_HEVC_NAL_TYPE_EOS_NUT = 36,
    E_HEVC_NAL_TYPE_EOB_NUT = 37,
    E_HEVC_NAL_TYPE_FD_NUT = 38,
    E_HEVC_NAL_TYPE_PREFIX_SEI_NUT = 39,
    E_HEVC_NAL_TYPE_SUFFIX_SEI_NUT = 40,
    E_HEVC_NAL_TYPE_RSV_NVCL41 = 41,
    E_HEVC_NAL_TYPE_UNSPEC48 = 48,
    E_HEVC_NAL_TYPE_MAX = 64,
} E_HEVC_NAL_TYPE;

typedef enum
{
    E_HEVC_LEVEL_1 = 30,
    E_HEVC_LEVEL_2 = 60,
    E_HEVC_LEVEL_2_1 = 63,
    E_HEVC_LEVEL_3 = 90,
    E_HEVC_LEVEL_3_1 = 93,
    E_HEVC_LEVEL_4 = 120,
    E_HEVC_LEVEL_4_1 = 123,
    E_HEVC_LEVEL_5 = 150,
    E_HEVC_LEVEL_5_1 = 153,
    E_HEVC_LEVEL_5_2 = 156,
    E_HEVC_LEVEL_6 = 180,
    E_HEVC_LEVEL_6_1 = 183,
    E_HEVC_LEVEL_6_2 = 186,
} E_HEVC_LEVEL_IDC;

typedef enum
{
    E_HEVC_SLICE_TYPE_B = 0,
    E_HEVC_SLICE_TYPE_P = 1,
    E_HEVC_SLICE_TYPE_I = 2,
} E_HEVC_SLICE_TYPE;

typedef enum
{
    E_HEVC_SCALING_LIST_SIZE_ID_4x4 = 0,
    E_HEVC_SCALING_LIST_SIZE_ID_8x8 = 1,
    E_HEVC_SCALING_LIST_SIZE_ID_16x16 = 2,
    E_HEVC_SCALING_LIST_SIZE_ID_32x32 = 3,
    E_HEVC_SCALING_LIST_SIZE_ID_MAX = 4,
} E_HEVC_SCALING_LIST_SIZE_ID;

typedef enum
{
    E_HEVC_SCALING_LIST_MATRIX_ID_INTRA_Y = 0,
    E_HEVC_SCALING_LIST_MATRIX_ID_INTRA_CB = 1,
    E_HEVC_SCALING_LIST_MATRIX_ID_INTRA_CR = 2,
    E_HEVC_SCALING_LIST_MATRIX_ID_INTER_Y = 3,
    E_HEVC_SCALING_LIST_MATRIX_ID_INTER_CB = 4,
    E_HEVC_SCALING_LIST_MATRIX_ID_INTER_CR = 5,
    E_HEVC_SCALING_LIST_MATRIX_ID_MAX = 6,
} E_HEVC_SCALING_LIST_MATRIX_ID;

typedef struct
{
    uint8 *pu8CurrPos;
    uint8 u8LeftCnt;
    uint8 u8ZeroCnt;
    uint32 u32BitsPos;
    uint32 u32CodeBit;
    uint32 u32EmulationCnt;
} ST_HalMheBs;

typedef struct
{
    uint8 u8Profile;
    uint8 u8Level;
} ST_HalMheProfileTileLevel;

typedef struct
{
    uint8 u8TimingInfoPres;
    uint8 u8VpsId;
    uint8 u8MaxDecPicBufferingMinus1[4];
    uint32 u32NumUnitsInTick;
    uint32 u32TimeScale;
    ST_HalMheProfileTileLevel stProfileTileLevel;
} ST_HalMheVps;

typedef struct
{
    ST_HalMheVps *pstVps;
    int8 s8ConformanceWindow;
    int8 s8SubLayersOrderingPres;
    int8 s8ScalingListEnable;
    int8 s8ScalingListDataPres;
    int8 s8AmpEnabled;
    int8 s8SaoEnabled;
    int8 s8PcmEnabled;
    int8 s8LongTermRefPicsPres;
    int8 s8TemporalMvpEnable;
    int8 s8StrongIntraSmoothingEnabled;
    int8 s8VuiParamPres;
    uint8 u8MaxNumSubLayersMinus1;
    uint8 u8SpsId;
    uint8 u8Log2MaxPocLsb;
    uint8 u8MaxDecPicBufferingMinus1[4];
    uint8 u8NumShortTermRefPicSets;
    uint16 u16PicWidthAlign;
    uint16 u16PicHeightAlign;
    uint16 u16CropLeft;
    uint16 u16CropRight;
    uint16 u16CropTop;
    uint16 u16CropBottom;
    ST_HalMheVui stVui;
    ST_HalMheProfileTileLevel stProfileTileLevel;
} ST_HalMheSps;

typedef struct
{
    ST_HalMheSps *pstSps;
    int8 s8TransformSkipEnabled;
    int8 s8SliceChromaQpOffsetsPres;
    int8 s8LoopFilterAcrossSlicesEnabled;
    int8 s8DeblockingFilterControlPres;
    int8 s8DeblockingFilterOverrideEnabled;
    int8 s8DeblockingFilterDisabled;
    int8 s8BetaOffset;
    int8 s8TcOffset;
    int8 s8ScalingListDataPresentFlag;
    int8 s8CbQpOffset;
    int8 s8CrQpOffset;
    uint8 u8PpsId;
} ST_HalMhePps;

typedef struct
{
    ST_HalMheSps *pstSps;
    ST_HalMhePps *pstPps;
    uint8 u8ShortTermRefPicSetIdx;
    uint8 u8UsedByCurrPicLtFlag[2];
    uint8 u8DeltaPocMsbPresentFlag[2];
    uint8 u8DeltaPocMsbCycleLt[2];
    uint8 u8SliceTemporalMvpEnabledFlag;
    uint8 u8DeblockingFilterOverrideFlag;
    uint8 u8SliceDeblockingFilterDisabledFlag;
    uint8 u8SliceLoopFilterAcrossSlicesEnabledFlag;
    int8 s8SliceBetaOffsetDiv2;
    int8 s8SliceTcOffsetDiv2;
    uint8 u8NumLongTermPics;
    uint8 u8Qp;
    uint8 u8TemporalId;
    uint16 u16Poc;
    uint16 u16PocLsbLt[2];
    E_HEVC_SLICE_TYPE eSliceType;
    E_HEVC_NAL_TYPE eNalType;
} ST_HalMheSliceHeader;

typedef struct
{
    uint8 u8VpsSpsPpsHeaderBuf[294];
    uint16 u16VpsSpsPpsHeaderLen;
    uint8 u8SliceHeaderBuf[16];
    uint8 u8SliceHeaderLen;
    ST_HalMheVps stVps;
    ST_HalMheSps stSps;
    ST_HalMhePps stPps;
    ST_HalMheSliceHeader stSliceHeader;
    uint8 u8ReEncodeSliceHeaderBuf[4][16];
    uint8 u8ReEncodeSliceHeaderLen[4];
} ST_HalMheEncSyntax;

E_CODEC_RET HalMheSyntaxInit(ST_HalMheEncSyntax *pstHalMheEncSyntax);

E_CODEC_RET HalMheSyntaxSeqCfg(ST_HalMheEncSyntax *pstHalMheEncSyntax, ST_HalSeqParam *pstSeqParam);

E_CODEC_RET HalMheSyntaxEncSliceHeader(ST_HalMheEncSyntax *pstHalMheEncSyntax, ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam);

#endif
