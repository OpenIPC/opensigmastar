#ifndef _IPU_DEVICE_H_
#define _IPU_DEVICE_H_

#include "mi_sys.h"
#include "mi_sys_env.h"

#define MI_IPU_GET_CHANNEL_ID    _IOWR('i', 0, MI_IPU_CHN)
#define MI_IPU_PUT_CHANNEL_ID    _IOWR('i', 1, MI_IPU_CHN)
#define MI_IPU_CREATE_DEV        _IOWR('i', 3, MI_IPU_DevParam_t)
#define MI_IPU_DESTROY_DEV       _IOWR('i', 4, MI_IPU_DestroyParam_t)
#define MI_IPU_RESET_DEV         _IOWR('i', 5, MI_U32)
#define MI_IPU_CREATE_CHN        _IOWR('i', 6, MI_IPU_Model_Info_t)
#define MI_IPU_DESTROY_CHN       _IOWR('i', 7, MI_IPU_CHN)
#define MI_IPU_INVOKE            _IOWR('i', 8, MI_IPU_InOutTensorVector_t)
#define MI_IPU_SET_LIB_VER       _IOWR('i', 9, MI_IPU_LibVer_t)
#define MI_IPU_RECOVER_DEV_STAT  _IOWR('i', 12, MI_U32)
#define MI_IPU_CHECK_IMG_EFUSE   _IOWR('i', 13, MI_U32)
#define MI_IPU_CANCEL_INVOKE     _IOWR('i', 14, MI_IPU_CancelInvokeParam_t)
#define MI_IPU_SYNC_INTERPROCESS _IOWR('i', 15, MI_IPU_SyncInterProcessRes_t)

#define EXT_HEADER_NON_STACK_ALIGN 6
#define EXT_HEADER_EFUSE           7

typedef MI_S32 (*MI_IPU_TensorsFunc_t)(MI_IPU_CHN u32ChnId, MI_IPU_TensorVector_t *pstTensorVector);
typedef MI_S32 (*MI_IPU_Tensors2Func_t)(MI_IPU_CHN u32ChnId, MI_IPU_BatchInvokeParam_t *pstInvokeParam);

typedef struct
{
    MI_U32                      u32InputTensorCount;
    MI_U32                      u32OutputTensorCount;
    MI_IPU_TensorDescInternal_t astMI_InputTensorShapes[MI_IPU_MAX_INPUT_TENSOR_CNT];
    MI_IPU_TensorDescInternal_t astMI_OutputTensorShapes[MI_IPU_MAX_OUTPUT_TENSOR_CNT];
} MI_IPU_SubNet_InputOutputDescShare_t;

typedef struct
{
    MI_U32                               u32ChnId;
    MI_U32                               modelFileSize;
    MI_PHY                               phyAddrModel;
    MI_IPU_SubNet_InputOutputDescShare_t stChnInOutDesc;
    MI_S32                               s32HashAlg;
    MI_U32                               u32Hash[8];
    MI_U32                               u32TotalBatchTypes;
    MI_U32                               au32BatchMode[MI_IPU_MAX_BATCH_TYPE_NUM];
    MI_U32                               u32VariableSize;
    MI_PHY                               u64UserModelPhyAddr;
    MI_PHY                               u64IpuFwPhyAddrExt;
    MI_U8                                u8Classic;
    MI_BOOL                              bUseXor;
    MI_U32                               u32ModelXorVal;
    MI_IPU_TensorsFunc_t                 apfnTensors[4];
    MI_IPU_Tensors2Func_t                apfnTensors2[4];
} MI_IPU_CHN_Share_t;

_Static_assert(sizeof(MI_IPU_Model_Info_t) == 296, "model information");
_Static_assert(sizeof(MI_IPU_InOutTensorVector_t) == 280, "invoke parameters");
_Static_assert(sizeof(MI_IPU_CHN_t) == 208, "channel");
_Static_assert(sizeof(MI_IPU_CHN_Share_t) == 42408, "shared channel");
_Static_assert(sizeof(MI_IPU_SyncInterProcessRes_t) == 24, "inter process request");

static inline void _MI_IPU_InitDeviceLock(void)
{
    CamOsMutexInit(&g_stDev.stDevLock);
}

void __attribute__((destructor)) __MI_IPU_LibDeInit__(void)
{
    CamOsMutexDestroy(&g_stDev.stDevLock);
}

static inline void _MI_IPU_DeviceLock(void)
{
    CamOsMutexLock(&g_stDev.stDevLock);
}

static inline void _MI_IPU_DeviceUnlock(void)
{
    CamOsMutexUnlock(&g_stDev.stDevLock);
}

static inline MI_S32 _MI_IPU_Invoke(MI_IPU_InOutTensorVector_t *pstVector)
{
    MI_S32 s32Ret = MI_SYSCALL(0, MI_IPU_INVOKE, pstVector);

    if (s32Ret == E_IPU_ERR_INVOKE_INTERRUPT)
        s32Ret = MI_SYSCALL(0, MI_IPU_INVOKE, pstVector);

    return s32Ret;
}

/* The RTOS side has neither variable groups nor a choice of cores. */
static inline void _MI_IPU_LimitDevAttr(MI_SYS_RunEnv_e eRunEnv, MI_U32 *pu32Ipu, MI_U32 *pu32VariableGroup)
{
    if (eRunEnv <= E_MI_SYS_RUN_ON_RTOS_SIDE)
    {
        *pu32Ipu = 0;
        *pu32VariableGroup = 0;
    }
}

static inline MI_S32 _MI_IPU_UseExtHeader(MI_IPU_Model_Info_t *pstModelInfo, const SGS_ImgHdrExt_t *pstExtHead)
{
    MI_U32 u32Efuse;

    if (pstExtHead->u32FeatureVersion >= EXT_HEADER_NON_STACK_ALIGN)
        pstModelInfo->u32NonStackAlign = pstExtHead->au32Reserved[4];
    if (pstExtHead->u32FeatureVersion < EXT_HEADER_EFUSE)
        return MI_SUCCESS;

    u32Efuse = pstExtHead->au32Reserved[5];

    return u32Efuse ? MI_SYSCALL(0, MI_IPU_CHECK_IMG_EFUSE, &u32Efuse) : MI_SUCCESS;
}

static MI_S32 _MI_IPU_AllocSyncBuffer(MI_U32 u32Size, MI_PHY *pu64PhyAddr, void *ppVirAddr)
{
    if (MI_SYS_MMA_Alloc(0, NULL, u32Size, pu64PhyAddr) != MI_SUCCESS)
    {
        CamOsPrintf("Error: out of buffer when allocate temp buffer\n");
        return E_IPU_ERR_NOBUF;
    }

    if (MI_SYS_Mmap(*pu64PhyAddr, u32Size, ppVirAddr, TRUE) != MI_SUCCESS)
    {
        MI_SYS_MMA_Free(0, *pu64PhyAddr);
        CamOsPrintf("Error: mapping temp buffer\n");
        return E_IPU_ERR_MAP;
    }

    return MI_SUCCESS;
}

static void _MI_IPU_FreeSyncBuffer(MI_U32 u32Size, MI_PHY u64PhyAddr, void *pVirAddr)
{
    MI_SYS_Munmap(pVirAddr, u32Size);
    MI_SYS_MMA_Free(0, u64PhyAddr);
}

static MI_S32 _MI_IPU_SyncInterProcess(MI_IPU_CHN u32ChnId, MI_IPU_InterProcess_ResType_e eResType,
                                       MI_IPU_InterProcess_OpType_e eOpType, void *pBuffer, MI_U32 u32Size, MI_PHY u64PhyAddr)
{
    MI_IPU_SyncInterProcessRes_t stSyncChn;

    MI_SYS_FlushInvCache(pBuffer, u32Size);
    memset(&stSyncChn, 0, sizeof(stSyncChn));
    stSyncChn.u32ChnId = u32ChnId;
    stSyncChn.u64PhyAddr = u64PhyAddr;
    stSyncChn.eResType = eResType;
    stSyncChn.eOpType = eOpType;

    return MI_SYSCALL(0, MI_IPU_SYNC_INTERPROCESS, &stSyncChn);
}

static MI_S32 _MI_IPU_SyncInterProcessTensors(MI_IPU_CHN_t *pstCHN, MI_IPU_TensorVector_t *pstTensorVector,
                                              MI_IPU_InterProcess_ResType_e eResType, MI_IPU_InterProcess_OpType_e eOpType)
{
    MI_BOOL InOut = eResType == E_INTER_PROCESS_OUTPUT_TENSORS;
    MI_U32 port, portCount;
    MI_S32 s32Ret;
    MI_PHY u64PhyAddr;
    MI_IPU_TensorVector_t *pstShared;
    MI_IPU_Tensor_t *pstTensor = pstTensorVector->astArrayTensors;
    MI_IPU_TensorDescInternal_t *shape = InOut ? pstCHN->stChnInOutDesc.astMI_OutputTensorShapes
                                               : pstCHN->stChnInOutDesc.astMI_InputTensorShapes;

    portCount = InOut ? pstCHN->stChnInOutDesc.u32OutputTensorCount : pstCHN->stChnInOutDesc.u32InputTensorCount;
    if (eOpType == E_INTER_PROCESS_PUT_TENSORS && pstTensorVector->u32TensorCount > portCount)
        return E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_PARAM;

    s32Ret = _MI_IPU_AllocSyncBuffer(sizeof(*pstShared), &u64PhyAddr, &pstShared);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("fail to allocate buffer to sync interprocess %s buffer\n", InOut ? "output" : "input");
        return s32Ret;
    }

    if (eOpType == E_INTER_PROCESS_PUT_TENSORS)
    {
        memcpy(pstShared, pstTensorVector, sizeof(*pstShared));
        for (port = 0; port < pstTensorVector->u32TensorCount; port++)
        {
            if (pstTensor[port].ptTensorData[0] != NULL)
                MI_SYS_Munmap(pstTensor[port].ptTensorData[0], shape[port].s32AlignedBufSize);
        }
    }

    s32Ret = _MI_IPU_SyncInterProcess(pstCHN->u32ChnId, eResType, eOpType, pstShared, sizeof(*pstShared), u64PhyAddr);
    if (s32Ret == MI_SUCCESS && eOpType == E_INTER_PROCESS_GET_TENSORS)
    {
        if (pstShared->u32TensorCount < portCount)
            portCount = pstShared->u32TensorCount;
        pstTensorVector->u32TensorCount = portCount;
        memcpy(pstTensor, pstShared->astArrayTensors, portCount * sizeof(*pstTensor));
        for (port = 0; port < portCount; port++)
        {
            if (MI_SYS_Mmap(pstTensor[port].phyTensorAddr[0], shape[port].s32AlignedBufSize, &pstTensor[port].ptTensorData[0],
                            TRUE)
                != MI_SUCCESS)
            {
                while (port-- > 0)
                    MI_SYS_Munmap(pstTensor[port].ptTensorData[0], shape[port].s32AlignedBufSize);
                CamOsPrintf("Error: mapping temp buffer\n");
                s32Ret = E_IPU_ERR_MAP;
                break;
            }
        }
    }

    _MI_IPU_FreeSyncBuffer(sizeof(*pstShared), u64PhyAddr, pstShared);

    return s32Ret;
}

static MI_S32 _MI_IPU_SyncInterProcessTensors2(MI_IPU_CHN_t *pstCHN, MI_IPU_BatchInvokeParam_t *pstInvokeParam,
                                               MI_IPU_InterProcess_ResType_e eResType, MI_IPU_InterProcess_OpType_e eOpType)
{
    MI_BOOL InOut = eResType != E_INTER_PROCESS_INPUT_TENSORS2;
    MI_U32 i, portCount, u32Total, u32Base;
    MI_S32 s32Ret;
    MI_PHY u64PhyAddr;
    MI_IPU_BatchInvokeParam_t *pstShared;
    MI_IPU_Tensor_t *pstTensor;
    MI_IPU_TensorDescInternal_t *shape = InOut ? pstCHN->stChnInOutDesc.astMI_OutputTensorShapes
                                               : pstCHN->stChnInOutDesc.astMI_InputTensorShapes;

    portCount = InOut ? pstCHN->stChnInOutDesc.u32OutputTensorCount : pstCHN->stChnInOutDesc.u32InputTensorCount;
    u32Total = pstInvokeParam->u32BatchN * portCount;
    u32Base = InOut ? pstInvokeParam->u32BatchN * pstCHN->stChnInOutDesc.u32InputTensorCount : 0;
    pstTensor = &pstInvokeParam->astArrayTensors[u32Base];

    s32Ret = _MI_IPU_AllocSyncBuffer(sizeof(*pstShared), &u64PhyAddr, &pstShared);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("fail to allocate batch buffer to sync interprocess %s buffer\n", "input");
        return s32Ret;
    }

    if (eOpType == E_INTER_PROCESS_PUT_TENSORS)
    {
        memcpy(pstShared, pstInvokeParam, sizeof(*pstShared));
        for (i = 0; i < u32Total; i++)
        {
            if (pstTensor[i].ptTensorData[0] != NULL)
                MI_SYS_Munmap(pstTensor[i].ptTensorData[0], shape[i % portCount].s32AlignedBufSize);
        }
    }
    else
    {
        pstShared->u32BatchN = pstInvokeParam->u32BatchN;
    }

    s32Ret = _MI_IPU_SyncInterProcess(pstCHN->u32ChnId, eResType, eOpType, pstShared, sizeof(*pstShared), u64PhyAddr);
    if (s32Ret == MI_SUCCESS && eOpType == E_INTER_PROCESS_GET_TENSORS)
    {
        memcpy(pstTensor, &pstShared->astArrayTensors[u32Base], u32Total * sizeof(*pstTensor));
        for (i = 0; i < u32Total; i++)
        {
            if (MI_SYS_Mmap(pstTensor[i].phyTensorAddr[0], shape[i % portCount].s32AlignedBufSize,
                            &pstTensor[i].ptTensorData[0], TRUE)
                != MI_SUCCESS)
            {
                while (i-- > 0)
                    MI_SYS_Munmap(pstTensor[i].ptTensorData[0], shape[i % portCount].s32AlignedBufSize);
                CamOsPrintf("Error: mapping temp buffer\n");
                s32Ret = E_IPU_ERR_MAP;
                break;
            }
        }
    }

    _MI_IPU_FreeSyncBuffer(sizeof(*pstShared), u64PhyAddr, pstShared);

    return s32Ret;
}

static MI_S32 _MI_IPU_CopySharedChannel(MI_IPU_CHN u32ChnId, const MI_IPU_CHN_Share_t *pstShare)
{
    MI_IPU_CHN_t *pstCHN;
    MI_IPU_SubNet_InputOutputDescInternal_t *pstDesc;
    MI_U32 u32InputSize, u32OutputSize;

    if (pstShare->stChnInOutDesc.u32InputTensorCount > MI_IPU_MAX_INPUT_TENSOR_CNT
        || pstShare->stChnInOutDesc.u32OutputTensorCount > MI_IPU_MAX_OUTPUT_TENSOR_CNT)
    {
        CamOsPrintf("tensor description is ERROR!!!InputCount:%d, OutputCount:%d\n",
                    pstShare->stChnInOutDesc.u32InputTensorCount, pstShare->stChnInOutDesc.u32OutputTensorCount);
        return E_IPU_ERR_ILLEGAL_INPUT_OUTPUT_DESC;
    }

    pstCHN = CamOsMemCalloc(1, sizeof(*pstCHN));
    if (pstCHN == NULL)
    {
        CamOsPrintf("fail to allocate memory to sync interprocess channel\n");
        return E_IPU_ERR_NOMEM;
    }

    pstCHN->u32ChnId = u32ChnId;
    pstDesc = &pstCHN->stChnInOutDesc;
    pstDesc->u32InputTensorCount = pstShare->stChnInOutDesc.u32InputTensorCount;
    pstDesc->u32OutputTensorCount = pstShare->stChnInOutDesc.u32OutputTensorCount;
    u32InputSize = pstDesc->u32InputTensorCount * sizeof(MI_IPU_TensorDescInternal_t);
    u32OutputSize = pstDesc->u32OutputTensorCount * sizeof(MI_IPU_TensorDescInternal_t);
    pstDesc->astMI_InputTensorShapes = CamOsMemCalloc(1, u32InputSize);
    pstDesc->astMI_OutputTensorShapes = CamOsMemCalloc(1, u32OutputSize);
    if (pstDesc->astMI_InputTensorShapes == NULL || pstDesc->astMI_OutputTensorShapes == NULL)
    {
        if (pstDesc->astMI_InputTensorShapes)
            CamOsMemRelease(pstDesc->astMI_InputTensorShapes);
        if (pstDesc->astMI_OutputTensorShapes)
            CamOsMemRelease(pstDesc->astMI_OutputTensorShapes);
        CamOsMemRelease(pstCHN);
        CamOsPrintf("out of memory when malloc channel%u's TensorShapes\n", u32ChnId);
        return E_IPU_ERR_NOMEM;
    }

    pstCHN->modelFileSize = pstShare->modelFileSize;
    pstCHN->phyAddrModel = pstShare->phyAddrModel;
    memcpy(pstDesc->astMI_InputTensorShapes, pstShare->stChnInOutDesc.astMI_InputTensorShapes, u32InputSize);
    memcpy(pstDesc->astMI_OutputTensorShapes, pstShare->stChnInOutDesc.astMI_OutputTensorShapes, u32OutputSize);
    pstCHN->s32HashAlg = pstShare->s32HashAlg;
    memcpy(pstCHN->u32Hash, pstShare->u32Hash, sizeof(pstCHN->u32Hash));
    pstCHN->u32TotalBatchTypes = pstShare->u32TotalBatchTypes;
    memcpy(pstCHN->au32BatchMode, pstShare->au32BatchMode, sizeof(pstCHN->au32BatchMode));
    pstCHN->u32VariableSize = pstShare->u32VariableSize;
    pstCHN->u64UserModelPhyAddr = pstShare->u64UserModelPhyAddr;
    pstCHN->u64IpuFwPhyAddrExt = pstShare->u64IpuFwPhyAddrExt;
    pstCHN->u8Classic = pstShare->u8Classic;
    pstCHN->bUseXor = pstShare->bUseXor;
    pstCHN->u32ModelXorVal = pstShare->u32ModelXorVal;
    CamOsMutexInit(&pstCHN->inputBufferLock);
    CamOsMutexInit(&pstCHN->outputBufferLock);
    pstCHN->bDupChn = TRUE;
    g_pstCHN[u32ChnId] = pstCHN;

    return MI_SUCCESS;
}

MI_S32 MI_IPU_DupCHN(MI_IPU_CHN u32ChnId)
{
    MI_S32 s32Ret;
    MI_PHY u64PhyAddr;
    MI_IPU_CHN_Share_t *pstShare;
    MI_SYS_RunEnv_e eRunEnv;

    if (MI_SYS_GetRunEnvOnce(0, &eRunEnv) != MI_SUCCESS)
        return E_IPU_ERR_FAILED;
    if (eRunEnv != E_MI_SYS_RUN_ON_DUAL_OS_LINUX_USER_SIDE)
        return E_IPU_ERR_PERMISSION_DENIED;
    if (u32ChnId >= MI_IPU_MAX_CHN_NUM)
    {
        CamOsPrintf("invalid Channel ID: %u\n", u32ChnId);
        return E_IPU_ERR_INVALID_CHNID;
    }

    CamOsMutexLock(&g_stDev.CHNLock);
    if (g_pstCHN[u32ChnId] != NULL)
    {
        s32Ret = E_IPU_ERR_CHNID_EXIST;
        goto EXIT;
    }

    s32Ret = _MI_IPU_AllocSyncBuffer(sizeof(*pstShare), &u64PhyAddr, &pstShare);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("fail to allocate buffer to sync interprocess channel\n");
        goto EXIT;
    }

    s32Ret = _MI_IPU_SyncInterProcess(u32ChnId, E_INTER_PROCESS_CHN_ID, E_INTER_PROCESS_GET_TENSORS, pstShare,
                                      sizeof(*pstShare), u64PhyAddr);
    if (s32Ret == MI_SUCCESS)
        s32Ret = _MI_IPU_CopySharedChannel(u32ChnId, pstShare);
    _MI_IPU_FreeSyncBuffer(sizeof(*pstShare), u64PhyAddr, pstShare);

EXIT:
    CamOsMutexUnlock(&g_stDev.CHNLock);

    return s32Ret;
}

#endif
