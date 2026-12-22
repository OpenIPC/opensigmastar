#ifndef _MI_IPU_INTERNAL_H_
#define _MI_IPU_INTERNAL_H_

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_ipu_common.h"
#include "mi_ipu_datatype.h"

struct MI_IPU_FW_s
{
    MI_U8 *pcharFWName;
    MI_U8 *pcharFWVersion;
    MI_U32 u32FWSize;
    MI_PHY pFWBuf;
    void *pVirAddrFW;
    char charURL[128];
    SerializedReadFunc pFileReader;
    MI_PHY variableTensorBufPhyAddr;
    MI_PHY heap_start;
    MI_PHY heap_end;
    char aIpuSdkVer[128];
};

typedef struct MI_IPU_FW_s MI_IPU_FW_t;

struct MI_IPU_Dev_s
{
    MI_IPU_FW_t stFW;
    MI_IPU_DevAttr_t stDevAttr;
    CamOsMutex_t CHNLock;
    MI_S32 s32RefCnt;
};

typedef struct MI_IPU_Dev_s MI_IPU_Dev_t;

struct MI_IPU_FirmwareAttr_s
{
    MI_IPU_FW_t stFW;
    MI_IPU_DevAttr_t stDevAttr;
};

typedef struct MI_IPU_FirmwareAttr_s MI_IPU_FirmwareAttr_t;

struct MI_IPU_SingleGroup_s
{
    MI_PHY phyAddr[61];
    void *virAddr[61];
    MI_BOOL bAvailable;
};

typedef struct MI_IPU_SingleGroup_s MI_IPU_SingleGroup_t;

struct MI_IPU_PrivatePool_s
{
    MI_IPU_SingleGroup_t singleGroup[3];
};

typedef struct MI_IPU_PrivatePool_s MI_IPU_PrivatePool_t;

struct MI_IPU_CHN_s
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
    MI_U32 u32CRC32Value;
};

typedef struct MI_IPU_CHN_s MI_IPU_CHN_t;

struct IPU_info_s
{
    int count;
    unsigned int info[8];
};

typedef struct IPU_info_s IPU_info_t;

typedef enum
{
    E_TF_TENSOR_TYPE_FLOAT32 = 0,
    E_TF_TENSOR_TYPE_FLOAT16 = 1,
    E_TF_TENSOR_TYPE_INT32 = 2,
    E_TF_TENSOR_TYPE_UINT8 = 3,
    E_TF_TENSOR_TYPE_INT64 = 4,
    E_TF_TENSOR_TYPE_STRING = 5,
    E_TF_TENSOR_TYPE_BOOL = 6,
    E_TF_TENSOR_TYPE_INT16 = 7,
    E_TF_TENSOR_TYPE_COMPLEX64 = 8,
    E_TF_TENSOR_TYPE_INT8 = 9,
    E_TF_TENSOR_TYPE_MAX = 10,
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
    SGS_ENCRYPTION_MODE_CTR = 0,
    SGS_ENCRYPTION_MODE_CBC = 1,
    SGS_ENCRYPTION_MODE_ECB = 2,
} SGS_ENCRYPTION_MODE_e;

typedef enum
{
    SGS_HASH_UNKNOWN = -1,
    SGS_HASH_SHA1 = 0,
    SGS_HASH_SHA256 = 1,
} SGS_HASH_ALG_e;

struct sgs_img_hdr
{
    MI_U8 u8Magic[4];
    SGS_Tensor_t stInputs[61];
    MI_S32 s32InputNum;
    SGS_Tensor_t stOutputs[61];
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
    long long unsigned int u64Macs;
    char u8Version[50];
    MI_U32 u32FastRunModelSize;
} __attribute__((packed));

typedef void (*neon_vector)(short int *, float *, float *);

struct vector_struct_s
{
    int vector_size;
    int vector_cnt;
    neon_vector neon_func;
};

typedef struct vector_struct_s vector_struct_t;

struct MI_IPU_FirmwareSize_s
{
    MI_U32 codeSize;
    MI_U32 dataSize;
    MI_U32 heapSize;
};

typedef struct MI_IPU_FirmwareSize_s MI_IPU_FirmwareSize_t;

struct MI_IPU_InitFirmware_s
{
    MI_PHY phyFirmware;
    MI_PHY firmware_heap_start;
    MI_PHY firmware_heap_end;
};

typedef struct MI_IPU_InitFirmware_s MI_IPU_InitFirmware_t;

typedef struct
{
    void *virAddr;
    MI_PHY phyAddr;
    MI_U32 size;
} MI_IPU_Version_t;

typedef struct
{
    MI_U8 name[64];
} MI_IPU_MmaName_t;

typedef struct
{
    char header_file_ver[48];
    char lib_ver[32];
} MI_IPU_LibVer_t;

#endif
