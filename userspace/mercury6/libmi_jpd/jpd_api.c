#define SIGMASTAR_MODULE_VERSION Sigmastar Module mi_jpd version: project_commit.4314ad5 sdk_commit.0912413 build_time.20211116181510
#define MI_MODULE_NAME "jpd"

#include "mi_common_datatype.h"
#include "mi_syscall.h"
#include "mi_sys_datatype.h"
#include "mi_jpd_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_print.h"
#include "mi_sys.h"
#include "jpd_ioctl.h"

#define MI_JPD_CHECK_POINTER(line, pointer)               \
    do                                                    \
    {                                                     \
        if (pointer == NULL)                              \
        {                                                 \
            DBG_ERR(line, "%s is null pointer\n", #pointer); \
            return MI_ERR_JPD_NULL_PTR;                   \
        }                                                 \
    } while (0)

MI_MODULE_DEFINE()

typedef struct _MI_JPD_RingPoolInfo_s
{
    MI_HANDLE hHandle;
    MI_PHY PA;
    void *VA;
    MI_U32 u32Length;
} _MI_JPD_RingPoolInfo_t;

typedef struct _MI_JPD_UsrChnInfo_s
{
    _MI_JPD_RingPoolInfo_t stRingPoolInfo;
    CamOsMutex_t stMutex;
} _MI_JPD_UsrChnInfo_t;

static _MI_JPD_UsrChnInfo_t _astUsrChnInfo[16];

MI_S32 MI_JPD_CreateDev(MI_U32 JpdDev, MI_JPD_InitParam_t *pstInitParam)
{
    printf("not support yet\n");
    return MI_ERR_JPD_NOT_SUPPORT;
}

MI_S32 MI_JPD_DestroyDev(MI_U32 JpdDev)
{
    printf("not support yet\n");
    return MI_ERR_JPD_NOT_SUPPORT;
}

MI_S32 MI_JPD_CreateChn(MI_U32 JpdDev, MI_U32 JpdChn, MI_JPD_ChnCreatConf_t *pstChnCreatConf)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_JPD_CreateChn_t stCreateChn;

    MI_JPD_CHECK_POINTER(102, pstChnCreatConf);

    if (JpdChn >= sizeof(_astUsrChnInfo) / sizeof(_astUsrChnInfo[0]))
    {
        return MI_ERR_JPD_INVALID_CHNID;
    }

    stCreateChn.JpdChn = JpdChn;
    memcpy(&stCreateChn.stChnCreatConf, pstChnCreatConf, sizeof(MI_JPD_ChnCreatConf_t));

    s32Ret = MI_SYSCALL(MI_JPD_CREATE_CHN, &stCreateChn);
    if (s32Ret == MI_SUCCESS)
    {
        memset(&_astUsrChnInfo[JpdChn], 0, sizeof(_MI_JPD_UsrChnInfo_t));
        CamOsMutexInit(&_astUsrChnInfo[JpdChn].stMutex);
    }
    else if (s32Ret == MI_ERR_JPD_CHN_EXIST)
    {
        s32Ret = MI_SUCCESS;
    }

    return s32Ret;
}

MI_S32 MI_JPD_DestroyChn(MI_U32 JpdDev, MI_U32 JpdChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (JpdChn >= sizeof(_astUsrChnInfo) / sizeof(_astUsrChnInfo[0]))
    {
        return MI_ERR_JPD_INVALID_CHNID;
    }

    CamOsMutexLock(&_astUsrChnInfo[JpdChn].stMutex);
    if (_astUsrChnInfo[JpdChn].stRingPoolInfo.VA != NULL)
    {
        s32Ret = MI_SYS_Munmap(_astUsrChnInfo[JpdChn].stRingPoolInfo.VA, _astUsrChnInfo[JpdChn].stRingPoolInfo.u32Length);
        if (s32Ret != MI_SUCCESS)
        {
            s32Ret = MI_ERR_JPD_FAILED;
            goto EXIT;
        }
        _astUsrChnInfo[JpdChn].stRingPoolInfo.VA = NULL;
    }

    s32Ret = MI_SYSCALL(MI_JPD_DESTROY_CHN, &JpdChn);
    if (s32Ret == MI_SUCCESS)
    {
        memset(&_astUsrChnInfo[JpdChn].stRingPoolInfo, 0, sizeof(_MI_JPD_RingPoolInfo_t));
    }

EXIT:
    CamOsMutexUnlock(&_astUsrChnInfo[JpdChn].stMutex);
    if (s32Ret == MI_SUCCESS)
    {
        CamOsMutexDestroy(&_astUsrChnInfo[JpdChn].stMutex);
    }

    return s32Ret;
}

MI_S32 MI_JPD_GetChnAttr(MI_U32 JpdDev, MI_U32 JpdChn, MI_JPD_ChnAttr_t *pstChnAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_JPD_GetChnAttr_t stGetChnAttr;

    MI_JPD_CHECK_POINTER(148, pstChnAttr);

    memset(&stGetChnAttr.stChnAttr, 0, sizeof(MI_JPD_ChnAttr_t));
    stGetChnAttr.JpdChn = JpdChn;

    s32Ret = MI_SYSCALL(MI_JPD_GET_CHN_ATTR, &stGetChnAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstChnAttr, &stGetChnAttr.stChnAttr, sizeof(MI_JPD_ChnAttr_t));
    }

    return s32Ret;
}

MI_S32 MI_JPD_StartChn(MI_U32 JpdDev, MI_U32 JpdChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(MI_JPD_START_CHN, &JpdChn);

    return s32Ret;
}

MI_S32 MI_JPD_StopChn(MI_U32 JpdDev, MI_U32 JpdChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(MI_JPD_STOP_CHN, &JpdChn);

    return s32Ret;
}

MI_S32 MI_JPD_GetChnStatus(MI_U32 JpdDev, MI_U32 JpdChn, MI_JPD_ChnStatus_t *pstChnStatus)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_JPD_GetChnStatus_t stGetChnStatus;

    MI_JPD_CHECK_POINTER(185, pstChnStatus);

    memset(&stGetChnStatus.stChnStatus, 0, sizeof(MI_JPD_ChnStatus_t));
    stGetChnStatus.JpdChn = JpdChn;

    s32Ret = MI_SYSCALL(MI_JPD_GET_CHN_STATUS, &stGetChnStatus);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstChnStatus, &stGetChnStatus.stChnStatus, sizeof(MI_JPD_ChnStatus_t));
    }

    return s32Ret;
}

MI_S32 MI_JPD_ResetChn(MI_U32 JpdDev, MI_U32 JpdChn)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(MI_JPD_RESET_CHN, &JpdChn);

    return s32Ret;
}

MI_S32 MI_JPD_GetStreamBuf(MI_U32 JpdDev, MI_U32 JpdChn, MI_U32 u32RequiredLength, MI_JPD_StreamBuf_t *pstRetStreamBuf, MI_S32 s32MilliSecToWait)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_JPD_RingPoolGetHandle_t stRingPoolHandle;
    MI_JPD_RingPoolGetInfo_t stRingPoolInfo;
    MI_JPD_GetStreamBuf_t stGetStreamBuf;

    MI_JPD_CHECK_POINTER(216, pstRetStreamBuf);

    if (JpdChn >= sizeof(_astUsrChnInfo) / sizeof(_astUsrChnInfo[0]))
    {
        return MI_ERR_JPD_INVALID_CHNID;
    }

    CamOsMutexLock(&_astUsrChnInfo[JpdChn].stMutex);
    memset(&stRingPoolInfo, 0, sizeof(MI_JPD_RingPoolGetInfo_t));
    memset(&stRingPoolHandle, 0, sizeof(MI_JPD_RingPoolGetHandle_t));

    if (_astUsrChnInfo[JpdChn].stRingPoolInfo.hHandle == 0)
    {
        stRingPoolHandle.JpdChn = JpdChn;
        s32Ret = MI_SYSCALL(MI_JPD_GET_RINGPOOL_HANDLE, &stRingPoolHandle);
        if (s32Ret != MI_SUCCESS)
        {
            s32Ret = MI_ERR_JPD_FAILED;
            goto EXIT;
        }
        _astUsrChnInfo[JpdChn].stRingPoolInfo.hHandle = stRingPoolHandle.hHandle;
    }

    if (_astUsrChnInfo[JpdChn].stRingPoolInfo.VA == NULL)
    {
        stRingPoolInfo.hHandle = _astUsrChnInfo[JpdChn].stRingPoolInfo.hHandle;
        s32Ret = MI_SYSCALL(MI_JPD_GET_RINGPOOL_INFO, &stRingPoolInfo);
        if (s32Ret != MI_SUCCESS)
        {
            s32Ret = MI_ERR_JPD_FAILED;
            goto EXIT;
        }

        _astUsrChnInfo[JpdChn].stRingPoolInfo.PA = stRingPoolInfo.PA;
        _astUsrChnInfo[JpdChn].stRingPoolInfo.u32Length = stRingPoolInfo.u32Length;
        s32Ret = MI_SYS_Mmap(stRingPoolInfo.PA, stRingPoolInfo.u32Length, &_astUsrChnInfo[JpdChn].stRingPoolInfo.VA, FALSE);
        if (s32Ret != MI_SUCCESS)
        {
            s32Ret = MI_ERR_JPD_FAILED;
            goto EXIT;
        }
    }

    memset(&stGetStreamBuf, 0, sizeof(MI_JPD_GetStreamBuf_t));
    stGetStreamBuf.JpdChn = JpdChn;
    stGetStreamBuf.u32RequiredLength = u32RequiredLength;
    stGetStreamBuf.s32MilliSecToWait = s32MilliSecToWait;
    s32Ret = MI_SYSCALL(MI_JPD_GET_STREAM_BUF, &stGetStreamBuf);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstRetStreamBuf, &stGetStreamBuf.stRetStreamBuf, sizeof(MI_JPD_StreamBuf_t));
        pstRetStreamBuf->pu8HeadVirtAddr = (MI_U8 *)_astUsrChnInfo[JpdChn].stRingPoolInfo.VA
                                           + (pstRetStreamBuf->u64HeadPhyAddr - _astUsrChnInfo[JpdChn].stRingPoolInfo.PA);
        if (pstRetStreamBuf->u32TailLength > 0)
        {
            pstRetStreamBuf->pu8TailVirtAddr = (MI_U8 *)_astUsrChnInfo[JpdChn].stRingPoolInfo.VA
                                               + (pstRetStreamBuf->u64TailPhyAddr - _astUsrChnInfo[JpdChn].stRingPoolInfo.PA);
        }
    }
    else if (s32Ret == MI_ERR_JPD_BUF_FULL)
    {
        CamOsMsSleep(30);
    }

EXIT:
    CamOsMutexUnlock(&_astUsrChnInfo[JpdChn].stMutex);

    return s32Ret;
}

MI_S32 MI_JPD_PutStreamBuf(MI_U32 JpdDev, MI_U32 JpdChn, MI_JPD_StreamBuf_t *pstRetStreamBuf)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_JPD_PutStreamBuf_t stPutStreamBuf;

    MI_JPD_CHECK_POINTER(280, pstRetStreamBuf);

    memset(&stPutStreamBuf, 0, sizeof(MI_JPD_PutStreamBuf_t));
    stPutStreamBuf.JpdChn = JpdChn;
    memcpy(&stPutStreamBuf.stRetStreamBuf, pstRetStreamBuf, sizeof(MI_JPD_StreamBuf_t));

    s32Ret = MI_SYSCALL(MI_JPD_PUT_STREAM_BUF, &stPutStreamBuf);

    return s32Ret;
}

MI_S32 MI_JPD_DropStreamBuf(MI_U32 JpdDev, MI_U32 JpdChn, MI_JPD_StreamBuf_t *pstRetStreamBuf)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_JPD_DropStreamBuf_t stDropStreamBuf;

    MI_JPD_CHECK_POINTER(296, pstRetStreamBuf);

    memset(&stDropStreamBuf, 0, sizeof(MI_JPD_DropStreamBuf_t));
    stDropStreamBuf.JpdChn = JpdChn;
    memcpy(&stDropStreamBuf.stRetStreamBuf, pstRetStreamBuf, sizeof(MI_JPD_StreamBuf_t));

    s32Ret = MI_SYSCALL(MI_JPD_DROP_STREAM_BUF, &stDropStreamBuf);

    return s32Ret;
}

MI_S32 MI_JPD_QueryStreamInfo(MI_U32 JpdDev, MI_U32 JpdChn, MI_JPD_DirectInputBuf_t *pstInputBuf, MI_JPD_StreamInfo_t *pstStreamInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_JPD_QueryStreamInfo_t stQueryStreamInfo;

    MI_JPD_CHECK_POINTER(312, pstInputBuf);
    MI_JPD_CHECK_POINTER(313, pstStreamInfo);

    memset(&stQueryStreamInfo, 0, sizeof(MI_JPD_QueryStreamInfo_t));
    stQueryStreamInfo.JpdChn = JpdChn;
    memcpy(&stQueryStreamInfo.stInputBuf, pstInputBuf, sizeof(MI_JPD_DirectInputBuf_t));
    s32Ret = MI_SYSCALL(MI_JPD_QUERY_STREAM_INFO, &stQueryStreamInfo);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstStreamInfo, &stQueryStreamInfo.stStreamInfo, sizeof(MI_JPD_StreamInfo_t));
    }

    return s32Ret;
}

MI_S32 MI_JPD_DirectBufDecode(MI_U32 JpdDev, MI_U32 JpdChn, MI_JPD_DirectInputBuf_t *pstInputBuf, MI_JPD_DirectOutputBuf_t *pstOutputBuf)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_JPD_DirectBuf_t stDirectBuf;

    MI_JPD_CHECK_POINTER(332, pstInputBuf);
    MI_JPD_CHECK_POINTER(333, pstOutputBuf);

    memset(&stDirectBuf, 0, sizeof(MI_JPD_DirectBuf_t));
    stDirectBuf.JpdChn = JpdChn;
    memcpy(&stDirectBuf.stInputBuf, pstInputBuf, sizeof(MI_JPD_DirectInputBuf_t));
    memcpy(&stDirectBuf.stOutputBuf, pstOutputBuf, sizeof(MI_JPD_DirectOutputBuf_t));

    s32Ret = MI_SYSCALL(MI_JPD_DIRECT_BUF_DECODE, &stDirectBuf);

    return s32Ret;
}
