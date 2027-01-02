#ifndef _MI_IPU_INTERNAL_H_
#define _MI_IPU_INTERNAL_H_

#include <stdint.h>

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#ifndef CHIP_IFADO
#include "ipu/maruko/mi_ipu_datatype.h"
#else
#include <ipu_chip.h>
#endif

#define MI_IPU_MAX_CHN_NUM        48
#define MI_IPU_MAX_DEV_NUM        1
#define MI_IPU_MAX_VARIABLE_GROUP 4

#ifdef CHIP_IFORD
#include "cam_fs_wrapper.h"
#else
typedef void *CamFsFd;

int  CamFsOpen(CamFsFd *ptFd, const char *szPath, unsigned int nFlag, unsigned int nMode);
int  CamFsClose(CamFsFd tFd);
int  CamFsRead(CamFsFd tFd, void *pBuf, unsigned int nCount);
int  CamFsSeek(CamFsFd tFd, unsigned int nOffset, unsigned int nWhence);
#endif

MI_S32 MI_SYS_Mmap(MI_PHY phyAddr, MI_U32 u32Size, void **ppVirtualAddress, MI_BOOL bCache);
MI_S32 MI_SYS_Munmap(void *pVirtualAddress, MI_U32 u32Size);
MI_S32 MI_SYS_FlushInvCache(void *pVirtualAddress, MI_U32 u32Length);
MI_S32 MI_SYS_ConfigPrivateMMAPool(MI_U16 u16SocId, MI_SYS_GlobalPrivPoolConfig_t *pstGlobalPrivPoolConf);
MI_S32 MI_SYS_PrivateDevChnHeapAlloc(MI_U16 u16SocId, MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId,
                                     MI_U8 *pu8BufName, MI_U32 u32blkSize, MI_PHY *pphyAddr, MI_BOOL bTailAlloc);
MI_S32 MI_SYS_PrivateDevChnHeapFree(MI_U16 u16SocId, MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId,
                                    MI_PHY phyAddr);

struct MI_IPU_VarInfo_s
{
    MI_PHY u64VariableAddr;
    MI_U32 u32MaxVariableBufSize;
};

typedef struct MI_IPU_VarInfo_s MI_IPU_VarInfo_t;

typedef struct
{
    MI_PHY u64IpuLfwPhyAddr;
    MI_U32 u32FwSize;
} MI_IPU_Fw_Info_t;

struct MI_IPU_DevParam_s
{
    MI_U32 u32BootArg;
    MI_U32 u32VariableGroup;
    MI_U32 u32VariableSize;
};

typedef struct MI_IPU_DevParam_s MI_IPU_DevParam_t;

struct MI_IPU_DestroyParam_s
{
    MI_U32 u32Ipu;
    MI_U32 u32VariableGroup;
};

typedef struct MI_IPU_DestroyParam_s MI_IPU_DestroyParam_t;

struct MI_IPU_Model_Info_s
{
    uint8_t  u8ChnId;
    uint8_t  u8IpuAffinity;
    uint8_t  u8HeavyTask;
    uint32_t u32ModelPhyAddr;
    uint32_t u32ModelSize;
    uint32_t au32OfflineCmdAddr[10];
    uint32_t au32OfflineCmdSize[10];
    uint32_t u32IpuFwPhyAddrExt;
    uint32_t u32IpuFwSize;
    uint32_t u32SwdispDataPhyAddr;
    uint32_t u32SwdispDataSize;
    uint32_t au32MmuCfgAddr[10];
    uint32_t au32MmuCfgSize[10];
    uint32_t u32ImgSize;
    int32_t  s32HashAlg;
    uint32_t u32Hash[8];
    MI_U32   u32TotalBatchTypes;
    MI_U32   au32BatchMode[10];
    MI_U32   u32NonStackSize;
    MI_U32   u32StackSize;
    MI_U32   u32UserModelAddr;
    MI_U8    u8Classic;
#ifdef CHIP_IFADO
    IPU_MODEL_INFO_EXTRA
#endif
};

typedef struct MI_IPU_Model_Info_s MI_IPU_Model_Info_t;

struct MI_IPU_TensorInternal_s
{
    MI_U32 u32PhyTensorAddr;
    MI_U32 u32TensorSize;
};

typedef struct MI_IPU_TensorInternal_s MI_IPU_TensorInternal_t;

struct MI_IPU_InOutTensorVector_s
{
    MI_U32                   u32Chn;
    MI_S32                   s32TaskPrio;
    MI_U32                   u32IpuAffinity;
    MI_U32                   u32ResetIpu;
    MI_U32                   u32TaskCnt;
    MI_U32                   u32TotalInputTensors;
    MI_U32                   u32TotalOutputTensors;
    MI_U32                   au32InputTensorCnt[10];
    MI_U32                   au32OutputTensorCnt[10];
    MI_U32                   au32BatchGroup[10];
    MI_U32                   au32BatchModeIndex[10];
    MI_IPU_TensorInternal_t *pstArrayTensors;
    MI_IPU_RuntimeInfo_t     stRuntimeInfo;
    MI_U32                   u32VariableAddr;
    MI_U32                   u32VariableSize;
    MI_U32                   u32BatchN;
#ifdef CHIP_IFADO
    IPU_VECTOR_EXTRA
#endif
};

typedef struct MI_IPU_InOutTensorVector_s MI_IPU_InOutTensorVector_t;

typedef struct
{
    char lib_ver[32];
} MI_IPU_LibVer_t;

struct MI_IPU_DevAttrInternal_s
{
    MI_U32 u32MaxVariableBufSize;
    MI_U32 u32Ipu;
    MI_U32 u32VariableGroup;
};

typedef struct MI_IPU_DevAttrInternal_s MI_IPU_DevAttrInternal_t;

struct MI_IPU_DestroyDevAttr_s
{
    MI_U32 u32Ipu;
    MI_U32 u32VariableGroup;
};

typedef struct MI_IPU_DestroyDevAttr_s MI_IPU_DestroyDevAttr_t;

struct MI_IPU_ChnAttrInternal_s
{
    MI_U32 u32SubNetId;
    MI_U32 u32OutputBufDepth;
    MI_U32 u32InputBufDepth;
    MI_U32 u32BatchMax;
    MI_U32 u32IpuAffinity;
    MI_PHY u64UserModelPhyAddr;
};

typedef struct MI_IPU_ChnAttrInternal_s MI_IPU_ChnAttrInternal_t;

typedef struct
{
    MI_U32 au32MaxVariableBufSize[MI_IPU_MAX_DEV_NUM];
    MI_S32 as32VariableRefCnt[MI_IPU_MAX_DEV_NUM];
} MI_IPU_VariableGroup_Size_t;

struct MI_IPU_Dev_s
{
    MI_IPU_DevAttrInternal_t    stDevAttr;
#ifdef CHIP_IFORD
    CamOsMutex_t                stDevLock;
#endif
    CamOsMutex_t                CHNLock;
    MI_S32                      as32RefCnt[MI_IPU_MAX_DEV_NUM];
    MI_IPU_Fw_Info_t            stFwInfo;
    MI_IPU_VariableGroup_Size_t astVariableSizeInfo[MI_IPU_MAX_VARIABLE_GROUP];
};

typedef struct MI_IPU_Dev_s MI_IPU_Dev_t;

struct MI_IPU_TensorDescInternal_s
{
    MI_U32                u32TensorDim;
    MI_U32                u32InnerMostStride;
    MI_S32                s32AlignedBufSize;
    MI_IPU_ELEMENT_FORMAT eElmFormat;
    MI_BOOL               bFp32Out;
    MI_BOOL               bFp2s16;
    float                 fScalar;
    MI_S64                s64ZeroPoint;
    MI_U32                u32TensorShape[MI_IPU_MAX_TENSOR_DIM];
    MI_S8                 name[MAX_TENSOR_NAME_LEN];
    MI_U32                u32BufSize;
    MI_U32                u32RealBufSize;
    MI_U32                u32InputWidthAlignment;
    MI_U32                u32InputHeightAlignment;
    MI_BOOL               bLayoutNCHW;
};

typedef struct MI_IPU_TensorDescInternal_s MI_IPU_TensorDescInternal_t;

struct MI_IPU_SubNet_InputOutputDescInternal_s
{
    MI_U32                      u32InputTensorCount;
    MI_U32                      u32OutputTensorCount;
#ifndef CHIP_IFORD
    MI_IPU_TensorDescInternal_t astMI_InputTensorShapes[MI_IPU_MAX_INPUT_TENSOR_CNT];
    MI_IPU_TensorDescInternal_t astMI_OutputTensorShapes[MI_IPU_MAX_OUTPUT_TENSOR_CNT];
#else
    MI_IPU_TensorDescInternal_t *astMI_InputTensorShapes;
    MI_IPU_TensorDescInternal_t *astMI_OutputTensorShapes;
#endif
};

typedef struct MI_IPU_SubNet_InputOutputDescInternal_s MI_IPU_SubNet_InputOutputDescInternal_t;

typedef struct
{
    MI_PHY u64PhyAddr;
    void  *pVirAddr;
} MI_IPU_TensorBuffer_t;

struct MI_IPU_PrivatePool_s
{
    MI_U32                 u32TotalDepth;
    MI_U32                 u32TotalAvailable;
    MI_BOOL               *pbAvailable;
    MI_IPU_TensorBuffer_t *pstTensorBuffer;
};

typedef struct MI_IPU_PrivatePool_s MI_IPU_PrivatePool_t;

struct MI_IPU_CHN_s
{
    MI_U32                                  u32ChnId;
    MI_U32                                  modelFileSize;
    MI_PHY                                  phyAddrModel;
    void                                   *pVirtualAddress;
    MI_IPU_SubNet_InputOutputDescInternal_t stChnInOutDesc;
    MI_IPU_PrivatePool_t                    privateInputPool;
    MI_IPU_PrivatePool_t                    privateOutputPool;
    MI_U32                                  u32InputBufDepth;
    MI_U32                                  u32OutputBufDepth;
    MI_U32                                  u32BatchMax;
    CamOsMutex_t                            inputBufferLock;
    CamOsMutex_t                            outputBufferLock;
    MI_U32                                  privatePoolSize;
    MI_S32                                  s32HashAlg;
    MI_U32                                  u32Hash[8];
    MI_U32                                  u32TotalBatchTypes;
    MI_U32                                  au32BatchMode[MI_IPU_MAX_BATCH_TYPE_NUM];
    MI_U32                                  u32VariableSize;
    MI_PHY                                  u64UserModelPhyAddr;
    MI_PHY                                  u64IpuFwPhyAddrExt;
    MI_U8                                   u8Classic;
    MI_BOOL                                 bUseXor;
    MI_U32                                  u32ModelXorVal;
#ifdef CHIP_IFORD
    MI_BOOL                                 bDupChn;
    void                                   *pstCHNShare;
#endif
};

typedef struct MI_IPU_CHN_s MI_IPU_CHN_t;

typedef void (*neon_vector)(short int *, float *, float *);

struct vector_struct_s
{
    int         vector_size;
    int         vector_cnt;
    neon_vector neon_func;
};

typedef struct vector_struct_s vector_struct_t;

#endif
