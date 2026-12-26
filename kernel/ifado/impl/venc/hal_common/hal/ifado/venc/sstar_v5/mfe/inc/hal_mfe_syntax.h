#ifndef _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_SSTAR_V5_MFE_INC_HAL_MFE_SYNTAX_H_
#define _IMPL_VENC_HAL_COMMON_HAL_IFADO_VENC_SSTAR_V5_MFE_INC_HAL_MFE_SYNTAX_H_

#include "../../../../../common/inc/mhve_def.h"
#include "../../venc/inc/hal_venc_common.h"
#include "../../venc/inc/hal_venc_extend_syntax.h"

typedef enum
{
    E_AVC_NAL_TYPE_SLICE = 1,
    E_AVC_NAL_TYPE_DPA = 2,
    E_AVC_NAL_TYPE_DPB = 3,
    E_AVC_NAL_TYPE_DPC = 4,
    E_AVC_NAL_TYPE_IDR = 5,
    E_AVC_NAL_TYPE_SEI = 6,
    E_AVC_NAL_TYPE_SPS = 7,
    E_AVC_NAL_TYPE_PPS = 8,
    E_AVC_NAL_TYPE_AUD = 9,
    E_AVC_NAL_TYPE_EOSEQ = 10,
    E_AVC_NAL_TYPE_EOSTREAM = 11,
    E_AVC_NAL_TYPE_FILL = 12,
} E_AVC_NAL_TYPE;

typedef enum
{
    E_AVC_SCALING_LIST_MATRIX_ID_4x4_INTRA_Y = 0,
    E_AVC_SCALING_LIST_MATRIX_ID_4x4_INTRA_CB = 1,
    E_AVC_SCALING_LIST_MATRIX_ID_4x4_INTRA_CR = 2,
    E_AVC_SCALING_LIST_MATRIX_ID_4x4_INTER_Y = 3,
    E_AVC_SCALING_LIST_MATRIX_ID_4x4_INTER_CB = 4,
    E_AVC_SCALING_LIST_MATRIX_ID_4x4_INTER_CR = 5,
    E_AVC_SCALING_LIST_MATRIX_ID_8x8_INTRA_Y = 6,
    E_AVC_SCALING_LIST_MATRIX_ID_8x8_INTER_Y = 7,
    E_AVC_SCALING_LIST_MATRIX_ID_8x8_INTRA_CB = 8,
    E_AVC_SCALING_LIST_MATRIX_ID_8x8_INTRA_CR = 9,
    E_AVC_SCALING_LIST_MATRIX_ID_8x8_INTER_CB = 10,
    E_AVC_SCALING_LIST_MATRIX_ID_8x8_INTER_CR = 11,
} E_AVC_SCALING_LIST_MATRIX_ID;

typedef enum
{
    E_AVC_SLICE_TYPE_P = 0,
    E_AVC_SLICE_TYPE_B = 1,
    E_AVC_SLICE_TYPE_I = 2,
} E_AVC_SLICE_TYPE;

typedef struct
{
    uint8 *pu8CurrPos;
    uint8 u8LeftCnt;
    uint8 u8ZeroCnt;
    uint32 u32BitsPos;
    uint32 u32CodeBit;
    uint32 u32EmulationCnt;
} ST_HalMfeBs;

typedef struct
{
    uint8 u8ConstraintSet0;
    uint8 u8ConstraintSet1;
    uint8 u8ConstraintSet2;
    uint8 u8ConstraintSet3;
    uint8 u8CropFlag;
    uint8 u8VuiParamPres;
    uint8 u8ScalingListFlag;
    uint8 u8SpsId;
    uint8 u8ProfileIdc;
    uint8 u8LevelIdc;
    uint8 u8Log2MaxFrameNum;
    uint8 u8PocType;
    uint8 u8Log2MaxPocLsb;
    uint8 u8NumRefFrames;
    uint16 u16PicWidthMbAlign;
    uint16 u16PicHeightMbAlign;
    uint16 u16CropLeft;
    uint16 u16CropRight;
    uint16 u16CropTop;
    uint16 u16CropBottom;
    ST_HalMfeVui stVui;
} ST_HalMfeSps;

typedef struct
{
    ST_HalMfeSps *pstSps;
    uint8 u8CabacEnFlag;
    uint8 u8DeblockingFilterControl;
    uint8 u8Trans8x8Mode;
    uint8 u8PicScalingPresent;
    uint8 u8PpsId;
    uint8 u8NumRefIdxL0DefaultActive;
    int8 s8ChromaQpIdxOffset;
    int8 s8SecondChromaQpIdxOffset;
} ST_HalMfePps;

typedef struct
{
    uint8 u8ReorderPicNumIdc;
    union
    {
        int8 s8AbsPicDiff;
        int8 s8LongTermPicNum;
    };
} ST_HalMfeRefReorderList;

typedef struct
{
    uint8 u8MemManageCtrlOpt;
    union
    {
        int8 s8PicNumDiff;
        int8 s8LongTermFrmIdx;
    };
} ST_HalMfeMmco;

typedef struct
{
    ST_HalMfeSps *pstSps;
    ST_HalMfePps *pstPps;
    uint8 u8DirectSpatialMvPred;
    uint8 u8NumRefIdxOverride;
    uint8 u8RefPicListModificationFlagL0;
    uint8 u8RefPicListModificationFlagL1;
    uint8 u8MmcoNum;
    uint8 u8NumRefIdxL0Active;
    uint8 u8Qp;
    uint8 u8DisableDeblockingFilterIdc;
    int8 s8AlphaC0OffsetDiv2;
    int8 s8BetaOffsetDiv2;
    uint16 u16IdrPid;
    uint16 u16FramemNum;
    uint16 u16Poc;
    E_AVC_SLICE_TYPE eSliceType;
    E_AVC_NAL_TYPE eNalType;
    ST_HalMfeRefReorderList stRefReorderList[3];
    ST_HalMfeMmco stMmcoInfo[4];
} ST_HalMfeSliceHeader;

typedef struct
{
    uint8 u8SpsPpsHeaderBuf[128];
    uint16 u16SpsPpsHeaderLen;
    uint8 u8SliceHeaderBuf[16];
    uint8 u8SliceHeaderLen;
    ST_HalMfeSps stSps;
    ST_HalMfePps stPps;
    ST_HalMfeSliceHeader stSliceHeader;
    uint8 u8ReEncodeSliceHeaderBuf[4][16];
    uint8 u8ReEncodeSliceHeaderLen[4];
} ST_HalMfeEncSyntax;

E_CODEC_RET HalMfeSyntaxInit(ST_HalMfeEncSyntax *pstHalMfeEncSyntax, ST_HalSeqParam *pstSeqParam);

E_CODEC_RET HalMfeSyntaxSeqCfg(ST_HalMfeEncSyntax *pstHalMfeEncSyntax, ST_HalSeqParam *pstSeqParam);

E_CODEC_RET HalMfeSyntaxEncSliceHeader(ST_HalMfeEncSyntax *pstHalMfeEncSyntax, ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam);

E_CODEC_RET HalMfeSyntaxEncodeReorderRef(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, ST_HalMfeEncSyntax *pstHalMfeEncSyntax);

E_CODEC_RET HalMfeSyntaxEncodeMmco(ST_HalSeqParam *pstSeqParam, ST_HalFrameParam *pstFrameParam, ST_HalMfeEncSyntax *pstHalMfeEncSyntax);

uint8 HalMfeSyntaxIsStRefLt(ST_HalFrameParam *pstFrameParam, ST_HalLongTermEntry *pstActivestLongTerm, ST_HalShortTermEntry *pstCurShortTerm);

#endif
