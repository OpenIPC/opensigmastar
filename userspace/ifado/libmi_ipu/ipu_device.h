#ifndef _IPU_DEVICE_H_
#define _IPU_DEVICE_H_

#include "mi_sys_share.h"

#define MI_IPU_GET_CHANNEL_ID   _IOWR('i', 0, MI_IPU_CHN)
#define MI_IPU_PUT_CHANNEL_ID   _IOWR('i', 1, MI_IPU_CHN)
#define MI_IPU_CREATE_DEV       _IOWR('i', 3, MI_IPU_DevParam_t)
#define MI_IPU_DESTROY_DEV      _IOWR('i', 4, MI_IPU_DestroyParam_t)
#define MI_IPU_RESET_DEV        _IOWR('i', 5, MI_U32)
#define MI_IPU_CREATE_CHN       _IOWR('i', 6, MI_IPU_Model_Info_t)
#define MI_IPU_DESTROY_CHN      _IOWR('i', 7, MI_IPU_CHN)
#define MI_IPU_INVOKE           _IOWR('i', 8, MI_IPU_InOutTensorVector_t)
#define MI_IPU_SET_LIB_VER      _IOWR('i', 9, MI_IPU_LibVer_t)
#define MI_IPU_RECOVER_DEV_STAT _IOWR('i', 12, MI_U32)
#define MI_IPU_CHECK_IMG_EFUSE  _IOWR('i', 13, MI_U32)
#define MI_IPU_CANCEL_INVOKE    _IOWR('i', 14, MI_IPU_CancelInvokeParam_t)

_Static_assert(sizeof(MI_IPU_Model_Info_t) == 296, "model information");
_Static_assert(sizeof(MI_IPU_InOutTensorVector_t) == 280, "invoke parameters");

#define EXT_HEADER_NON_STACK_ALIGN 6
#define EXT_HEADER_EFUSE           7

static CamOsMutex_t g_stDevLock;

static inline void _MI_IPU_InitDeviceLock(void)
{
    CamOsMutexInit(&g_stDevLock);
}

void __attribute__((destructor)) __MI_IPU_LibDeInit__(void)
{
    CamOsMutexDestroy(&g_stDevLock);
}

static inline void _MI_IPU_DeviceLock(void)
{
    CamOsMutexLock(&g_stDevLock);
}

static inline void _MI_IPU_DeviceUnlock(void)
{
    CamOsMutexUnlock(&g_stDevLock);
}

static MI_S32 _MI_IPU_InvokeOnce(MI_IPU_InOutTensorVector_t *pstVector)
{
    MI_S32 s32Ret = MI_SYSCALL(0, MI_IPU_INVOKE, pstVector);

    if (s32Ret == E_IPU_ERR_INVOKE_INTERRUPT)
        s32Ret = MI_SYSCALL(0, MI_IPU_INVOKE, pstVector);

    return s32Ret;
}

static MI_S32 _MI_IPU_Invoke(MI_IPU_InOutTensorVector_t *pstVector)
{
    MI_S32 s32Ret;
    MI_SYS_Share_t stShare;
    MI_SYS_ShareResult_e eResult;
    MI_IPU_TensorInternal_t *pstArrayTensors = pstVector->pstArrayTensors;

    if (!MI_SYS_IsBesideRtos())
        return _MI_IPU_InvokeOnce(pstVector);

    eResult = MI_SYS_ShareData(&stShare, pstArrayTensors,
                               (pstVector->u32TotalInputTensors + pstVector->u32TotalOutputTensors) * sizeof(*pstArrayTensors));
    if (eResult != E_MI_SYS_SHARE_OK)
    {
        CamOsPrintf("Error: no shared buffer for the tensor addresses\n");
        return eResult == E_MI_SYS_SHARE_NO_MEMORY ? E_IPU_ERR_NOBUF : E_IPU_ERR_MAP;
    }

    pstVector->pstArrayTensors = stShare.pVirAddr;
    pstVector->u64ArrayTensorsPhyAddr = stShare.phyAddr;
    s32Ret = _MI_IPU_InvokeOnce(pstVector);
    pstVector->pstArrayTensors = pstArrayTensors;
    pstVector->u64ArrayTensorsPhyAddr = 0;
    MI_SYS_UnshareData(&stShare);

    return s32Ret;
}

/* The RTOS side has neither variable groups nor a choice of cores. */
static inline void _MI_IPU_LimitDevAttr(MI_U32 *pu32Ipu, MI_U32 *pu32VariableGroup)
{
    if (MI_SYS_IsBesideRtos())
    {
        *pu32Ipu = 0;
        *pu32VariableGroup = 0;
    }
}

static MI_S32 _MI_IPU_UseExtHeader(MI_IPU_Model_Info_t *pstModelInfo, const SGS_ImgHdrExt_t *pstExtHead)
{
    MI_U32 u32Efuse;

    if (pstExtHead->u32FeatureVersion >= EXT_HEADER_NON_STACK_ALIGN)
        pstModelInfo->u32NonStackAlign = pstExtHead->au32Reserved[4];
    if (pstExtHead->u32FeatureVersion < EXT_HEADER_EFUSE)
        return MI_SUCCESS;

    u32Efuse = pstExtHead->au32Reserved[5];

    return u32Efuse ? MI_SYSCALL(0, MI_IPU_CHECK_IMG_EFUSE, &u32Efuse) : MI_SUCCESS;
}

#endif
