#ifndef _SGS_IMG_HDR_H_
#define _SGS_IMG_HDR_H_

#include <stddef.h>
#include <stdint.h>

#define SGS_MAX_BATCH_TYPE_NUM 10

typedef enum
{
    E_TENSOR_TYPE_FLOAT32,
    E_TENSOR_TYPE_FLOAT16,
    E_TENSOR_TYPE_INT32,
    E_TENSOR_TYPE_UINT8,
    E_TENSOR_TYPE_INT64,
    E_TENSOR_TYPE_STRING,
    E_TENSOR_TYPE_BOOL,
    E_TENSOR_TYPE_INT16,
    E_TENSOR_TYPE_COMPLEX64,
    E_TENSOR_TYPE_INT8,
    E_TENSOR_TYPE_INT4,
    E_TENSOR_TYPE_UINT4,
    E_TENSOR_TYPE_MAX,
} SGS_TensorType_e;

typedef enum
{
    E_TENSOR_DDR_TYPE_INVALID,
    E_TENSOR_DDR_TYPE_RGB,
    E_TENSOR_DDR_TYPE_BGR,
    E_TENSOR_DDR_TYPE_RGBA,
    E_TENSOR_DDR_TYPE_BGRA,
    E_TENSOR_DDR_TYPE_YUV420,
    E_TENSOR_DDR_TYPE_IPU_U8_NHWX,
    E_TENSOR_DDR_TYPE_IPU_U8_NHWC,
    E_TENSOR_DDR_TYPE_IPU_S8_NHWX,
    E_TENSOR_DDR_TYPE_IPU_S8_NHWC,
    E_TENSOR_DDR_TYPE_IPU_S8_KB,
    E_TENSOR_DDR_TYPE_IPU_S16_NHWX,
    E_TENSOR_DDR_TYPE_IPU_S16_NHWC,
    E_TENSOR_DDR_TYPE_IPU_S16_KB,
    E_TENSOR_DDR_TYPE_IPU_S32_NHWC,
    E_TENSOR_DDR_TYPE_ARGB,
    E_TENSOR_DDR_TYPE_ABGR,
    E_TENSOR_DDR_TYPE_GRAY,
    E_TENSOR_DDR_TYPE_IPU_U4_NHWX,
    E_TENSOR_DDR_TYPE_IPU_U4_NHWC,
    E_TENSOR_DDR_TYPE_IPU_S4_KB,
    E_TENSOR_DDR_TYPE_IPU_FLOAT32_NHWC,
    E_TENSOR_DDR_TYPE_IPU_COMPLEX64_NHWC,
    E_TENSOR_DDR_TYPE_IPU_U16_NHWC,
} SGS_TensorDDRType_e;

typedef enum
{
    SGS_ENCRYPTION_MODE_UNKNOWN = -1,
    SGS_ENCRYPTION_MODE_CTR,
    SGS_ENCRYPTION_MODE_CBC,
    SGS_ENCRYPTION_MODE_ECB,
} SGS_ENCRYPTION_MODE_e;

typedef enum
{
    SGS_HASH_UNKNOWN = -1,
    SGS_HASH_SHA1,
    SGS_HASH_SHA256,
} SGS_HASH_ALG_e;

typedef struct
{
    int32_t s32Tensorshape[10];
    int32_t s32Stride;
    SGS_TensorType_e eTensorType;
    uint32_t u32RootInnermostStride;
    int32_t s32AlignedBufSize;
    SGS_TensorDDRType_e eDDRType;
    int32_t s32ExtFlag;
    int64_t s64ZeroPoint;
    float fScalar;
    int32_t s32TensorDim;
    uint32_t u32TensorNameLength;
    uint32_t u32TensorNameOffset;
} __attribute__((packed)) SGS_Tensor_t;

typedef struct sgs_img_hdr
{
    uint8_t u8Magic[4];
    int32_t s32InputNum;
    int32_t s32OutputNum;
    uint32_t u32ModelOffset;
    uint32_t u32ModelSize;
    uint32_t u32BufferSize;
    uint32_t u32OfflineCount;
    uint32_t u32Batch[SGS_MAX_BATCH_TYPE_NUM];
    uint32_t u32OfflineOffset[SGS_MAX_BATCH_TYPE_NUM];
    uint32_t u32OfflineCmdSize[SGS_MAX_BATCH_TYPE_NUM];
    SGS_HASH_ALG_e eHashAlg;
    uint32_t u32Hash[8];
    uint8_t u8EncryptionAlg;
    SGS_ENCRYPTION_MODE_e eMode;
    uint8_t u8IV[16];
    uint8_t u8PaddingType;
    uint32_t u32PageSize;
    uint64_t u64Macs;
    uint8_t u8Version[50];
    uint32_t u32MMUCFGOffset[SGS_MAX_BATCH_TYPE_NUM];
    uint32_t u32MMUCFGSize[SGS_MAX_BATCH_TYPE_NUM];
    uint32_t u32BufferSize1;
    uint32_t u32IPUWorkMode;
    uint32_t u32InputOffset;
    uint32_t u32InputLength;
    uint32_t u32OutputOffset;
    uint32_t u32OutputLength;
    uint32_t u32YUV420_H_Pitch_Alignment;
    uint32_t u32YUV420_V_Pitch_Alignment;
    uint32_t u32XRGB_H_Pitch_Alignment;
    uint32_t u32ConvInstNum;
    uint32_t u32VecInstNum;
    uint32_t u32DmaInstNum;
    uint32_t u32ScalarInstNum;
    uint32_t u32RiscInstNum;
    uint32_t u32L3DmaInstNum;
    uint32_t u32SetMMUInstNum;
    uint32_t u32CoreScalarInstNum;
    uint32_t u32LfwSize;
    uint32_t u32LfwOffset;
    uint32_t u32SwdispSize;
    uint32_t u32SwdispOffset;
    uint32_t u32ImageSize;
#ifndef CHIP_IFADO
} __attribute__((packed)) sgs_img_hdr;
#else
} sgs_img_hdr;

_Static_assert(sizeof(sgs_img_hdr) == 448, "model header");
#endif

typedef struct
{
    uint8_t au8Magic[4];
    uint32_t u32FeatureVersion;
    uint32_t u32TensorWHAlignOffset;
    uint32_t u32InputTrainingFormatOffset;
    uint32_t u32DumpTensorCount;
    uint32_t u32DumpTensorInfoOffset;
    uint32_t u32UserMaxBatchNum;
    uint32_t au32Reserved[1017];
} SGS_ImgHdrExt_t;

typedef struct
{
    uint32_t u32InputWidthAlignment;
    uint32_t u32InputHeightAlignment;
} SGS_InputTensorAlignInfo_t;

#endif
