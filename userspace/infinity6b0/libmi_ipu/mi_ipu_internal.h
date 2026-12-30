#ifndef _MI_IPU_INTERNAL_H_
#define _MI_IPU_INTERNAL_H_

typedef struct MI_IPU_TensorDescInternal_s
{
    int u32TensorDim;
    int s32AlignedBufSize;
    MI_IPU_ELEMENT_FORMAT eElmFormat;
    MI_BOOL bFP32Out;
    float stScalar;
    MI_U32 u32TensorShape[8];
    MI_S8 name[256];
} MI_IPU_TensorDescInternal_t;

typedef struct MI_IPU_SubNet_InputOutputDescInternal_s
{
    MI_U32 u32InputTensorCount;
    MI_U32 u32OutputTensorCount;
    MI_IPU_TensorDescInternal_t stMI_InputTensorShapes[16];
    MI_IPU_TensorDescInternal_t stMI_OutputTensorShapes[16];
} MI_IPU_SubNet_InputOutputDescInternal_t;

typedef struct MI_IPU_TensorInternal_s
{
    MI_PHY phyTensorAddr[2];
} MI_IPU_TensorInternal_t;

typedef struct MI_IPU_TensorVectorInternal_s
{
    MI_U32 u32TensorCount;
    MI_IPU_TensorInternal_t stArrayTensors[16];
} MI_IPU_TensorVectorInternal_t;

typedef struct MI_IPU_InOutTensorVector_s
{
    MI_U32 u32Chn;
    MI_IPU_TensorVectorInternal_t inputTensorVentor;
    MI_IPU_TensorVectorInternal_t outputTensorVentor;
    MI_BOOL bForceOnlineMode;
} MI_IPU_InOutTensorVector_t;

typedef struct MI_IPU_SingleGroup_s
{
    MI_PHY phyAddr[16];
    void *virAddr[16];
    MI_BOOL bAvailable;
} MI_IPU_SingleGroup_t;

typedef struct MI_IPU_PrivatePool_s
{
    MI_IPU_SingleGroup_t singleGroup[3];
} MI_IPU_PrivatePool_t;

typedef struct MI_IPU_CHN_s
{
    MI_U32 u32ChnId;
    MI_U32 modelFileSize;
    MI_PHY phyAddrModel;
    void *pVirtualAddress;
    MI_PHY phyAddrDesc;
    MI_IPU_SubNet_InputOutputDescInternal_t *chnInOutDesc;
    MI_IPU_PrivatePool_t privateInputPool;
    MI_IPU_PrivatePool_t privateOutputPool;
    MI_U32 u32InputBufDepth;
    MI_U32 u32OutputBufDepth;
    CamOsMutex_t inputBufferLock;
    CamOsMutex_t outputBufferLock;
    MI_U32 privatePoolSize;
} MI_IPU_CHN_t;

typedef struct IPU_info_s
{
    int count;
    unsigned int info[8];
} IPU_info_t;

typedef enum
{
    E_TF_TENSOR_TYPE_FLOAT32,
    E_TF_TENSOR_TYPE_FLOAT16,
    E_TF_TENSOR_TYPE_INT32,
    E_TF_TENSOR_TYPE_UINT8,
    E_TF_TENSOR_TYPE_INT64,
    E_TF_TENSOR_TYPE_STRING,
    E_TF_TENSOR_TYPE_BOOL,
    E_TF_TENSOR_TYPE_INT16,
    E_TF_TENSOR_TYPE_COMPLEX64,
    E_TF_TENSOR_TYPE_INT8,
    E_TF_TENSOR_TYPE_MAX,
} SGS_TF_TensorType_e;

typedef struct
{
    MI_S32 s32Tensorshape[8];
    MI_S32 s32Stride;
    SGS_TF_TensorType_e eTensorType;
} SGS_Tensor_t;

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

struct sgs_img_hdr
{
    MI_U8 u8Magic[4];
    SGS_Tensor_t stInputs[6];
    MI_S32 s32InputNum;
    SGS_Tensor_t stOutputs[8];
    MI_S32 s32OutputNum;
    MI_U32 u32ModelSize;
    MI_U32 u32BufferSize;
    MI_U32 u32OfflineCmdSize;
    SGS_HASH_ALG_e eHashAlg;
    MI_U32 u32Hash[8];
    MI_U8 u8EncryptionAlg;
    SGS_ENCRYPTION_MODE_e eMode;
    MI_U8 u8IV[16];
    MI_U8 u8PaddingType;
    MI_U32 u32PageSize;
} __attribute__((packed));

typedef void (*neon_vector)(short int *, float *, float *);

typedef struct vector_struct_s
{
    int vector_size;
    int vector_cnt;
    neon_vector neon_func;
} vector_struct_t;

typedef struct MI_IPU_InitFirmware_s
{
    MI_PHY phyFirmware;
    MI_PHY firmware_heap_start;
    MI_PHY firmware_heap_end;
    MI_PHY firmware_code_addr;
    MI_PHY firmware_data_addr;
    MI_U32 firmware_code_size;
    MI_U32 firmware_data_size;
} MI_IPU_InitFirmware_t;

#endif
