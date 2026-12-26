#ifndef _SGS_IMG_HDR_H_
#define _SGS_IMG_HDR_H_

#include <stdint.h>

#define SGS_MAX_BATCH_TYPE_NUM 10

typedef enum
{
    E_TENSOR_TYPE_FLOAT32 = 0,
    E_TENSOR_TYPE_FLOAT16 = 1,
    E_TENSOR_TYPE_INT32 = 2,
    E_TENSOR_TYPE_UINT8 = 3,
    E_TENSOR_TYPE_INT64 = 4,
    E_TENSOR_TYPE_STRING = 5,
    E_TENSOR_TYPE_BOOL = 6,
    E_TENSOR_TYPE_INT16 = 7,
    E_TENSOR_TYPE_COMPLEX64 = 8,
    E_TENSOR_TYPE_INT8 = 9,
    E_TENSOR_TYPE_INT4 = 10,
    E_TENSOR_TYPE_UINT4 = 11,
    E_TENSOR_TYPE_UINT16 = 12,
    E_TENSOR_TYPE_UINT12 = 13,
    E_TENSOR_TYPE_FLOAT8_E4M3 = 14,
    E_TENSOR_TYPE_FLOAT8_E5M2 = 15,
    E_TENSOR_TYPE_BF16 = 16,
    E_TENSOR_TYPE_MAX = 17,
} SGS_TensorType_e;

typedef enum
{
    E_TENSOR_DDR_TYPE_INVALID = 0,
    E_TENSOR_DDR_TYPE_RGB = 1,
    E_TENSOR_DDR_TYPE_BGR = 2,
    E_TENSOR_DDR_TYPE_RGBA = 3,
    E_TENSOR_DDR_TYPE_BGRA = 4,
    E_TENSOR_DDR_TYPE_YUV420 = 5,
    E_TENSOR_DDR_TYPE_IPU_U8_NHWX = 6,
    E_TENSOR_DDR_TYPE_IPU_U8_NHWC = 7,
    E_TENSOR_DDR_TYPE_IPU_S8_NHWX = 8,
    E_TENSOR_DDR_TYPE_IPU_S8_NHWC = 9,
    E_TENSOR_DDR_TYPE_IPU_S8_KB = 10,
    E_TENSOR_DDR_TYPE_IPU_S16_NHWX = 11,
    E_TENSOR_DDR_TYPE_IPU_S16_NHWC = 12,
    E_TENSOR_DDR_TYPE_IPU_S16_KB = 13,
    E_TENSOR_DDR_TYPE_IPU_S32_NHWC = 14,
    E_TENSOR_DDR_TYPE_ARGB = 15,
    E_TENSOR_DDR_TYPE_ABGR = 16,
    E_TENSOR_DDR_TYPE_GRAY = 17,
    E_TENSOR_DDR_TYPE_IPU_U4_NHWX = 18,
    E_TENSOR_DDR_TYPE_IPU_U4_NHWC = 19,
    E_TENSOR_DDR_TYPE_IPU_S4_KB = 20,
    E_TENSOR_DDR_TYPE_IPU_FLOAT32_NHWC = 21,
    E_TENSOR_DDR_TYPE_IPU_COMPLEX64_NHWC = 22,
    E_TENSOR_DDR_TYPE_IPU_U16_NHWC = 23,
    E_TENSOR_DDR_TYPE_IPU_S16_HNWX = 24,
    E_TENSOR_DDR_TYPE_IPU_U8_HNWX = 25,
    E_TENSOR_DDR_TYPE_IPU_U4_HNWX = 26,
    E_TENSOR_DDR_TYPE_UINT12 = 27,
    E_TENSOR_DDR_TYPE_IPU_S8_HNWX = 28,
    E_TENSOR_DDR_TYPE_IPU_FP16_NHWC = 29,
    E_TENSOR_DDR_TYPE_IPU_FP16_NHWX = 30,
    E_TENSOR_DDR_TYPE_IPU_FP16_HNWX = 31,
    E_TENSOR_DDR_TYPE_IPU_FP16_KB = 32,
    E_TENSOR_DDR_TYPE_IPU_U8_KB = 33,
    E_TENSOR_DDR_TYPE_IPU_U4_KB = 34,
    E_TENSOR_DDR_TYPE_IPU_FP8_E4M3_NHWC = 35,
    E_TENSOR_DDR_TYPE_IPU_FP8_E5M2_NHWC = 36,
    E_TENSOR_DDR_TYPE_IPU_FP8_E4M3_NHWX = 37,
    E_TENSOR_DDR_TYPE_IPU_FP8_E5M2_NHWX = 38,
    E_TENSOR_DDR_TYPE_IPU_FP8_E4M3_HNWX = 39,
    E_TENSOR_DDR_TYPE_IPU_FP8_E5M2_HNWX = 40,
    E_TENSOR_DDR_TYPE_IPU_S4_NHWC = 41,
    E_TENSOR_DDR_TYPE_IPU_S4_NHWX = 42,
    E_TENSOR_DDR_TYPE_IPU_S4_HNWX = 43,
    E_TENSOR_DDR_TYPE_IPU_FP8_E4M3_KB = 44,
    E_TENSOR_DDR_TYPE_IPU_FP8_E5M2_KB = 45,
    E_TENSOR_DDR_TYPE_IPU_BF16_NHWC = 46,
    E_TENSOR_DDR_TYPE_IPU_BF16_NHWX = 47,
    E_TENSOR_DDR_TYPE_IPU_BF16_HNWX = 48,
    E_TENSOR_DDR_TYPE_IPU_BF16_KB = 49,
} SGS_TensorDDRType_e;

typedef enum
{
    SGS_HASH_UNKNOWN = -1,
    SGS_HASH_SHA1 = 0,
    SGS_HASH_SHA256 = 1,
} SGS_HASH_ALG_e;

typedef struct
{
    int32_t s32Tensorshape[10];
    int32_t s32Stride;
    SGS_TensorType_e eTensorType;
    uint32_t u32RootInnermostStride;
    SGS_TensorDDRType_e eDDRType;
    int32_t s32ExtFlag;
    float fScalar;
    int32_t s32TensorDim;
    SGS_TensorDDRType_e eTrainingFormat;
    uint32_t u32WidthAlignment;
    uint32_t u32HeightAlignment;
    int64_t s64AlignedBufSize;
    uint64_t u64TensorNameLength;
    uint64_t u64TensorNameOffset;
    int64_t s64ZeroPoint;
    uint8_t au8Reserved[16];
} SGS_Tensor_t;

typedef struct
{
    uint8_t au8Magic[4];
    uint32_t u32FeatureVersion;
    int32_t s32InputNum;
    int32_t s32OutputNum;
    uint8_t au8Version[64];
    uint64_t u64PureModelOffset;
    uint64_t u64PureModelSize;
    uint64_t u64ImageSize;
    uint64_t u64VariableBuffer0Size;
    uint64_t u64VariableBuffer1Size;
    uint64_t u64RunTimeConfigOffset;
    uint64_t u64ConstBufOffset;
    uint64_t u64ConstBufSize;
    uint64_t u64ModelPrivateOffset;
    uint64_t u64SwdispSize;
    uint64_t u64SwdispOffset;
    uint64_t u64Macs;
    uint64_t u64BandWidth;
    uint64_t u64InputOffset;
    uint64_t u64OutputOffset;
    SGS_HASH_ALG_e eHashAlg;
    uint32_t au32Hash[8];
    uint32_t u32ImgDataAlignment;
    uint32_t u32IPUWorkMode;
    uint32_t u32MiscOnehot;
    uint32_t u32ModelType;
    uint32_t u32CoreLayout;
    uint32_t u32IPULogBufSizeInBytes;
    uint32_t u32UserMaxBatchNum;
    uint32_t u32ExtraInputBufSize;
    uint32_t u32NoStackAlignment;
    uint64_t u64LfwOffset;
    uint64_t u64LfwSize;
    uint32_t u32ThreadType;
    uint32_t u32ModelProperty;
    uint32_t u32ThreadAffinity;
    uint8_t au8Reserved[7892];
} sgs_img_hdr;

typedef struct
{
    uint32_t u32NbatchCount;
    uint32_t u32BatchModel;
    uint32_t u32DataBufL3Size;
    uint32_t u32InstBufL3Size;
    uint64_t u64StaticInfBufOffset;
    uint32_t au32NBatchNum[10];
    uint64_t au64NBatchInstOffset[10];
    uint32_t au32OfflineInstSize[10];
    uint64_t au64MMUCFGOffset[10];
    uint32_t au32MMUCFGSize[10];
    uint8_t au8Reserved[16];
} SGS_ImgRuntimeContext_t;

typedef struct
{
    uint32_t u32BlockNum;
    uint32_t u32BiasBufSizeToL2;
    uint32_t u32ConstBufSizeToL3;
    uint32_t u32PrefetchBufSize;
    uint32_t u32LazyStoreBufSize;
    uint32_t u32StaticInstBufSize;
    uint64_t u64StaticInstOffset;
    uint64_t u64InTensorExtraInfoOffset;
    uint64_t u64OutTensorExtraInfoOffset;
    uint64_t u64BiasParamOffset;
    uint32_t u32VarBufOffsetInL3;
    uint32_t u32ConstBufOffsetInL3;
    uint32_t u32PrefetchBufOffsetInL3;
    uint32_t u32LazyStoreBufOffsetInL3;
    uint32_t u32StaticInstBufOffsetInL3;
    uint16_t u16AiIspType;
    uint16_t u16RingMode;
    union
    {
        uint32_t u32FeedbackType;
        uint32_t u32GeneralInfoRelOffset;
    };
    int32_t s32AiIspAttrSizeInBytes;
    uint64_t u64AiIspAttrOffset;
} SGS_ASAIInfo_t;

typedef struct
{
    uint64_t u64EmiStartAddr;
    uint32_t u32ImiStartAddr;
    uint32_t u32PaddingNum;
    uint32_t u32FBDMode;
    uint32_t u32MergeMode;
    uint32_t u32EmiExtract;
    uint32_t u32EmiPri;
    uint32_t u32ImiPri;
    uint32_t u32LineNumInImi;
    uint32_t u32PixelNum;
    uint32_t u32EmiLength0;
    uint32_t u32EmiLength1;
    uint32_t u32EmiLength2;
    uint32_t u32EmiLength3;
    int32_t s32EmiStride0;
    int32_t s32EmiStride1_0;
    int32_t s32EmiStride1_1;
    int32_t s32EmiStride1_2;
    int32_t s32EmiStride2;
} SGS_PrefetchInfo_t;

typedef struct
{
    int32_t s32SharedBufIdx;
    uint32_t u32ExternalC;
    uint32_t u32ExternalW;
    uint32_t u32ExternalH;
    uint32_t u32ExternalMemW;
    uint32_t u32ExternalMemH;
    uint32_t u32ExternalMemLineElement;
    int32_t s32ChannelId;
    uint32_t u32MinRingBufSize;
} SGS_ASAITensorDescInfo_t;

typedef struct
{
    uint32_t u32BlockNumber;
    uint32_t u32BlockOverlap;
    SGS_ASAITensorDescInfo_t stTensorDescInfo;
    SGS_PrefetchInfo_t stEvenFrameInfo;
    SGS_PrefetchInfo_t stOddFrameInfo;
} SGS_ASAIInTensorExtraInfo_t;

typedef struct
{
    uint64_t u64EmiStartAddr;
    uint32_t u32ImiStartAddr;
    uint32_t u32ReverseFlag;
    uint32_t u32FBCMode;
    uint32_t u32SplitMode;
    uint32_t u32EmiExtract;
    uint32_t u32EmiPri;
    uint32_t u32ImiPri;
    uint32_t u32LineNumInImi;
    uint32_t u32PixelNum_E0;
    uint32_t u32PixelNum_E1;
    uint32_t u32ImiLength0;
    uint32_t u32EmiLength0_E0;
    uint32_t u32EmiLength0_E1;
    uint32_t u32EmiLength1;
    uint32_t u32EmiLength2;
    uint32_t u32EmiLength3;
    int32_t s32EmiStride0_0;
    int32_t s32EmiStride0_1;
    int32_t s32EmiStride1_0;
    int32_t s32EmiStride1_1;
    int32_t s32EmiStride2;
} SGS_LazyStoreInfo_t;

typedef struct
{
    uint32_t u32BlockNumber;
    uint32_t u32BlockOverlap;
    SGS_ASAITensorDescInfo_t stTensorDescInfo;
    SGS_LazyStoreInfo_t stEvenFrameInfo;
    SGS_LazyStoreInfo_t stOddFrameInfo;
} SGS_ASAIOutTensorExtraInfo_t;

typedef struct
{
    uint32_t u32BlockNum_W;
    uint32_t u32BlockNum_H;
    uint32_t u32SubGraphNumInH;
    SGS_ASAIInfo_t stAsaiInfo;
    uint32_t u32DyInstBufSize;
    uint32_t u32DyInstBufOffsetInL3;
    uint32_t u32IsDyInstInL3[3];
} SGS_ASAIInfoV2_t;

typedef struct
{
    uint64_t u64EmiStartAddr;
    uint64_t u64RingStartAddr;
    uint32_t u32RingBufSize;
    uint32_t u32RingMode;
    uint32_t u32ImiStartAddr;
    uint32_t u32IspPipeMode;
    uint32_t u32ImageHeight;
    uint32_t u32FBDMode;
    uint32_t u32MergeMode;
    uint32_t u32EmiExtract;
    uint32_t u32EmiPri;
    uint32_t u32ImiPri;
    uint32_t u32LineNumInImi;
    uint32_t u32PixelNum;
    uint32_t u32EmiLength0;
    uint32_t u32EmiLength1_0;
    uint32_t u32EmiLength1_1;
    uint32_t u32EmiLength1_2;
    uint32_t u32EmiLength2;
    uint32_t u32EmiLength3;
    int32_t s32EmiStride0;
    int32_t s32EmiStride1_0;
    int32_t s32EmiStride1_1;
    int32_t s32EmiStride1_2;
    int32_t s32EmiStride1Off_h1_h0;
    int32_t s32EmiStride1Off_h2_h0;
    int32_t s32EmiStride2_0;
    int32_t s32EmiStride2_1;
    int32_t s32EmiStride2_2;
    uint32_t u32PaddingNum_0;
    uint32_t u32PaddingNum_1;
    uint32_t u32PaddingNum_2;
    uint32_t u32Ov_0;
    uint32_t u32Ov_1T;
    uint32_t u32Ov_1B;
    uint32_t u32ZeroMode;
    uint32_t u32ParamRemap;
    uint32_t u32FFZeroMask;
    uint32_t u32FFRemapMask;
    uint32_t u32SFZeroMask;
    uint32_t u32SFRemapMask;
} SGS_PrefetchV2Info_t;

typedef struct
{
    uint32_t u32WBlockNum;
    uint32_t u32HBlockNum;
    uint32_t u32WBlockOv;
    uint32_t u32HBlockOv_T;
    uint32_t u32HBlockOv_M;
    uint32_t u32HBlockOv_B;
    SGS_ASAITensorDescInfo_t stTensorDescInfo;
    SGS_PrefetchV2Info_t stEvenFrameInfo;
    SGS_PrefetchV2Info_t stOddFrameInfo;
} SGS_ASAIInTensorExtraInfoV2_t;

typedef struct
{
    uint64_t u64EmiStartAddr;
    uint64_t u64RingStartAddr;
    uint32_t u32RingBufSize;
    uint32_t u32RingMode;
    uint32_t u32ImiStartAddr;
    uint32_t u32IspPipeMode;
    uint32_t u32ReverseFlag;
    uint32_t u32FBCMode;
    uint32_t u32SplitMode;
    uint32_t u32EmiExtract;
    uint32_t u32EmiPri;
    uint32_t u32ImiPri;
    uint32_t u32LineNumInImi;
    uint32_t u32PixelNum_E0;
    uint32_t u32PixelNum_E1;
    uint32_t u32ImiLength0;
    uint32_t u32EmiLength0_E0;
    uint32_t u32EmiLength0_E1;
    uint32_t u32EmiLength1_E0;
    uint32_t u32EmiLength1_E1;
    uint32_t u32EmiLength1_E2;
    uint32_t u32EmiLength2;
    uint32_t u32EmiLength3;
    int32_t s32EmiStride0_0;
    int32_t s32EmiStride0_1;
    int32_t s32EmiStride1_0;
    int32_t s32EmiStride1_1;
    int32_t s32EmiStride1Off_h1_h0;
    int32_t s32EmiStride1Off_h2_h0;
    int32_t s32EmiStride2;
    uint32_t u32TopDrop_E0;
    uint32_t u32TopDrop_E1;
    uint32_t u32TopDrop_E2;
    uint32_t u32BottomDrop_E0;
    uint32_t u32BottomDrop_E1;
    uint32_t u32BottomDrop_E2;
} SGS_LazyStoreV2Info_t;

typedef struct
{
    uint32_t u32WBlockNum;
    uint32_t u32HBlockNum;
    uint32_t u32WBlockOv;
    uint32_t u32HBlockOv_T;
    uint32_t u32HBlockOv_M;
    uint32_t u32HBlockOv_B;
    SGS_ASAITensorDescInfo_t stTensorDescInfo;
    SGS_LazyStoreV2Info_t stEvenFrameInfo;
    SGS_LazyStoreV2Info_t stOddFrameInfo;
} SGS_ASAIOutTensorExtraInfoV2_t;

typedef struct
{
    int32_t  s32InputNum;
    int32_t  s32OutputNum;
    uint64_t u64InputOffset;
    uint64_t u64OutputOffset;
    uint64_t u64VariableBuffer0Size;
    uint64_t u64VariableBuffer1Size;
    uint64_t u64SubGraphNameOffset;
    uint64_t u32SubGraphNameLength;
} SGS_AICommonExtSubInfo_t;

typedef struct
{
    int32_t  s32ExtGraphNum;
    uint32_t u32SubGraph0NameLength;
    uint64_t u64SubGraph0NameOffset;
    uint64_t u64ExtGraphInfoOffset;
} SGS_AICommonMultiGraphInfo_t;

_Static_assert(sizeof(sgs_img_hdr) == 8192, "model header");
_Static_assert(sizeof(SGS_ImgRuntimeContext_t) == 320, "model runtime information");
_Static_assert(sizeof(SGS_Tensor_t) == 128, "model tensor");

#endif
