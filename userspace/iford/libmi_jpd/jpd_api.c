#define MI_MODULE_NAME "jpd"

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_jpd_datatype.h"
#include "jpd_ioctl.h"
#include "mi_print.h"
#include "mi_syscall.h"

#define MI_JPD_CREATE_DEV          _IOW('i', 0, MI_JPD_CreateDev_t)
#define MI_JPD_DESTROY_DEV         _IOW('i', 1, MI_JPD_DestroyDev_t)
#define MI_JPD_CREATE_CHN          _IOW('i', 2, MI_JPD_CreateChn_t)
#define MI_JPD_DESTROY_CHN         _IOW('i', 3, MI_JPD_DestroyChn_t)
#define MI_JPD_GET_CHN_ATTR        _IOWR('i', 4, MI_JPD_GetChnAttr_t)
#define MI_JPD_START_CHN           _IOW('i', 5, MI_JPD_StartChn_t)
#define MI_JPD_STOP_CHN            _IOW('i', 6, MI_JPD_StopChn_t)
#define MI_JPD_GET_CHN_STATUS      _IOWR('i', 7, MI_JPD_GetChnStatus_t)
#define MI_JPD_RESET_CHN           _IOW('i', 8, MI_JPD_ResetChn_t)
#define MI_JPD_GET_STREAM_BUF      _IOWR('i', 9, MI_JPD_GetStreamBuf_t)
#define MI_JPD_PUT_STREAM_BUF      _IOW('i', 10, MI_JPD_PutStreamBuf_t)
#define MI_JPD_DROP_STREAM_BUF     _IOW('i', 11, MI_JPD_DropStreamBuf_t)
#define MI_JPD_QUERY_STREAM_INFO   _IOWR('i', 12, MI_JPD_QueryStreamInfo_t)
#define MI_JPD_DIRECT_BUF_DECODE   _IOW('i', 13, MI_JPD_DirectBuf_t)
#define MI_JPD_GET_RINGPOOL_INFO   _IOWR('i', 14, MI_JPD_RingPoolGetInfo_t)
#define MI_JPD_GET_RINGPOOL_HANDLE _IOWR('i', 15, MI_JPD_RingPoolGetHandle_t)

#define MI_JPD_MAX_DEV_NUM 1
#define MI_JPD_MAX_CHN_NUM 16

#define MI_JPD_CHECK_DEV(dev)                        \
    do                                               \
    {                                                \
        if (dev >= MI_JPD_MAX_DEV_NUM)               \
        {                                            \
            DBG_ERR("dev%u is invalid\n", dev);      \
            return MI_ERR_JPD_INVALID_DEVID;         \
        }                                            \
    } while (0)

#define MI_JPD_CHECK_CHN(chn)                        \
    do                                               \
    {                                                \
        if (chn >= MI_JPD_MAX_CHN_NUM)               \
        {                                            \
            DBG_ERR("chn%u is invalid\n", chn);      \
            return MI_ERR_JPD_INVALID_CHNID;         \
        }                                            \
    } while (0)

#define MI_JPD_CHECK_POINTER(pointer)                  \
    do                                                 \
    {                                                  \
        if (pointer == NULL)                           \
        {                                              \
            DBG_ERR("%s is null pointer\n", #pointer); \
            return MI_ERR_JPD_NULL_PTR;                \
        }                                              \
    } while (0)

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

MI_S32 MI_SYS_Mmap(MI_PHY phyAddr, MI_U32 u32Size, void **ppVirtualAddress, MI_BOOL bCache);
MI_S32 MI_SYS_Munmap(void *pVirtualAddress, MI_U32 u32Size);

static _MI_JPD_UsrChnInfo_t _astUsrChnInfo[MI_JPD_MAX_DEV_NUM][MI_JPD_MAX_CHN_NUM];

MI_MODULE_DEFINE()

MI_S32 MI_JPD_CreateDev(MI_U32 JpdDev, MI_JPD_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_ERR_JPD_FAILED;
    MI_JPD_CreateDev_t stCreateDev;

    MI_JPD_CHECK_DEV(JpdDev);

    memset(&stCreateDev, 0, sizeof(MI_JPD_CreateDev_t));
    stCreateDev.JpdDev = JpdDev;
    stCreateDev.stInitParam = *pstInitParam;
    s32Ret = MI_SYSCALL(MI_JPD_CREATE_DEV, &stCreateDev);

    return s32Ret;
}

MI_S32 MI_JPD_DestroyDev(MI_U32 JpdDev)
{
    MI_S32 s32Ret = MI_ERR_JPD_FAILED;
    MI_JPD_DestroyDev_t stDestroyDev;

    MI_JPD_CHECK_DEV(JpdDev);

    memset(&stDestroyDev, 0, sizeof(MI_JPD_DestroyDev_t));
    stDestroyDev.JpdDev = JpdDev;
    s32Ret = MI_SYSCALL(MI_JPD_DESTROY_DEV, &stDestroyDev);

    return s32Ret;
}

MI_S32 MI_JPD_CreateChn(MI_U32 JpdDev, MI_U32 JpdChn, MI_JPD_ChnCreatConf_t *pstChnCreatConf)
{
    MI_S32 s32Ret = MI_ERR_JPD_FAILED;
    MI_JPD_CreateChn_t stCreateChn;

    MI_JPD_CHECK_DEV(JpdDev);
    MI_JPD_CHECK_CHN(JpdChn);
    MI_JPD_CHECK_POINTER(pstChnCreatConf);

    memset(&stCreateChn, 0, sizeof(MI_JPD_CreateChn_t));
    stCreateChn.JpdDev = JpdDev;
    stCreateChn.JpdChn = JpdChn;
    memcpy(&stCreateChn.stChnCreatConf, pstChnCreatConf, sizeof(stCreateChn.stChnCreatConf));
    s32Ret = MI_SYSCALL(MI_JPD_CREATE_CHN, &stCreateChn);
    if (s32Ret == MI_SUCCESS)
    {
        memset(&_astUsrChnInfo[JpdDev][JpdChn], 0, sizeof(_MI_JPD_UsrChnInfo_t));
        CamOsMutexInit(&_astUsrChnInfo[JpdDev][JpdChn].stMutex);
    }
    else if (s32Ret == MI_ERR_JPD_CHN_EXIST)
    {
        s32Ret = MI_SUCCESS;
    }

    return s32Ret;
}

MI_S32 MI_JPD_DestroyChn(MI_U32 JpdDev, MI_U32 JpdChn)
{
    MI_S32 s32Ret = MI_ERR_JPD_FAILED;
    MI_JPD_DestroyChn_t stDestroyChn;

    MI_JPD_CHECK_DEV(JpdDev);
    MI_JPD_CHECK_CHN(JpdChn);

    CamOsMutexLock(&_astUsrChnInfo[JpdDev][JpdChn].stMutex);
    if (_astUsrChnInfo[JpdDev][JpdChn].stRingPoolInfo.VA != NULL)
    {
        s32Ret = MI_SYS_Munmap(_astUsrChnInfo[JpdDev][JpdChn].stRingPoolInfo.VA,
                               _astUsrChnInfo[JpdDev][JpdChn].stRingPoolInfo.u32Length);
        if (s32Ret != MI_SUCCESS)
        {
            s32Ret = MI_ERR_JPD_FAILED;
            goto EXIT;
        }
    }

    memset(&stDestroyChn, 0, sizeof(MI_JPD_DestroyChn_t));
    stDestroyChn.JpdDev = JpdDev;
    stDestroyChn.JpdChn = JpdChn;
    s32Ret = MI_SYSCALL(MI_JPD_DESTROY_CHN, &stDestroyChn);

EXIT:
    CamOsMutexUnlock(&_astUsrChnInfo[JpdDev][JpdChn].stMutex);
    CamOsMutexDestroy(&_astUsrChnInfo[JpdDev][JpdChn].stMutex);

    return s32Ret;
}

MI_S32 MI_JPD_GetChnAttr(MI_U32 JpdDev, MI_U32 JpdChn, MI_JPD_ChnAttr_t *pstChnAttr)
{
    MI_S32 s32Ret = MI_ERR_JPD_FAILED;
    MI_JPD_GetChnAttr_t stGetChnAttr;

    MI_JPD_CHECK_DEV(JpdDev);
    MI_JPD_CHECK_CHN(JpdChn);
    MI_JPD_CHECK_POINTER(pstChnAttr);

    memset(&stGetChnAttr, 0, sizeof(MI_JPD_GetChnAttr_t));
    stGetChnAttr.JpdDev = JpdDev;
    stGetChnAttr.JpdChn = JpdChn;
    s32Ret = MI_SYSCALL(MI_JPD_GET_CHN_ATTR, &stGetChnAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstChnAttr, &stGetChnAttr.stChnAttr, sizeof(stGetChnAttr.stChnAttr));
    }

    return s32Ret;
}

MI_S32 MI_JPD_StartChn(MI_U32 JpdDev, MI_U32 JpdChn)
{
    MI_S32 s32Ret = MI_ERR_JPD_FAILED;
    MI_JPD_StartChn_t stStartChn;

    MI_JPD_CHECK_DEV(JpdDev);
    MI_JPD_CHECK_CHN(JpdChn);

    memset(&stStartChn, 0, sizeof(MI_JPD_StartChn_t));
    stStartChn.JpdDev = JpdDev;
    stStartChn.JpdChn = JpdChn;
    s32Ret = MI_SYSCALL(MI_JPD_START_CHN, &stStartChn);

    return s32Ret;
}

MI_S32 MI_JPD_StopChn(MI_U32 JpdDev, MI_U32 JpdChn)
{
    MI_S32 s32Ret = MI_ERR_JPD_FAILED;
    MI_JPD_StopChn_t stStopChn;

    MI_JPD_CHECK_DEV(JpdDev);
    MI_JPD_CHECK_CHN(JpdChn);

    memset(&stStopChn, 0, sizeof(MI_JPD_StopChn_t));
    stStopChn.JpdDev = JpdDev;
    stStopChn.JpdChn = JpdChn;
    s32Ret = MI_SYSCALL(MI_JPD_STOP_CHN, &stStopChn);

    return s32Ret;
}

MI_S32 MI_JPD_GetChnStatus(MI_U32 JpdDev, MI_U32 JpdChn, MI_JPD_ChnStatus_t *pstChnStatus)
{
    MI_S32 s32Ret = MI_ERR_JPD_FAILED;
    MI_JPD_GetChnStatus_t stGetChnStatus;

    MI_JPD_CHECK_DEV(JpdDev);
    MI_JPD_CHECK_CHN(JpdChn);
    MI_JPD_CHECK_POINTER(pstChnStatus);

    memset(&stGetChnStatus, 0, sizeof(MI_JPD_GetChnStatus_t));
    stGetChnStatus.JpdDev = JpdDev;
    stGetChnStatus.JpdChn = JpdChn;
    s32Ret = MI_SYSCALL(MI_JPD_GET_CHN_STATUS, &stGetChnStatus);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstChnStatus, &stGetChnStatus.stChnStatus, sizeof(stGetChnStatus.stChnStatus));
    }

    return s32Ret;
}

MI_S32 MI_JPD_ResetChn(MI_U32 JpdDev, MI_U32 JpdChn)
{
    MI_S32 s32Ret = MI_ERR_JPD_FAILED;
    MI_JPD_ResetChn_t stResetChn;

    MI_JPD_CHECK_DEV(JpdDev);
    MI_JPD_CHECK_CHN(JpdChn);

    memset(&stResetChn, 0, sizeof(MI_JPD_ResetChn_t));
    stResetChn.JpdDev = JpdDev;
    stResetChn.JpdChn = JpdChn;
    s32Ret = MI_SYSCALL(MI_JPD_RESET_CHN, &stResetChn);

    return s32Ret;
}

MI_S32 MI_JPD_GetStreamBuf(MI_U32 JpdDev, MI_U32 JpdChn, MI_U32 u32RequiredLength, MI_JPD_StreamBuf_t *pstRetStreamBuf,
                           MI_S32 s32MilliSecToWait)
{
    MI_S32 s32Ret = MI_ERR_JPD_FAILED;
    MI_JPD_GetStreamBuf_t stGetStreamBuf;
    MI_JPD_RingPoolGetInfo_t stRingPoolInfo;
    MI_JPD_RingPoolGetHandle_t stRingPoolHandle;

    MI_JPD_CHECK_DEV(JpdDev);
    MI_JPD_CHECK_CHN(JpdChn);
    MI_JPD_CHECK_POINTER(pstRetStreamBuf);

    CamOsMutexLock(&_astUsrChnInfo[JpdDev][JpdChn].stMutex);
    memset(&stRingPoolInfo, 0, sizeof(MI_JPD_RingPoolGetInfo_t));
    memset(&stRingPoolHandle, 0, sizeof(MI_JPD_RingPoolGetHandle_t));

    if (_astUsrChnInfo[JpdDev][JpdChn].stRingPoolInfo.hHandle == 0)
    {
        stRingPoolHandle.JpdDev = JpdDev;
        stRingPoolHandle.JpdChn = JpdChn;
        s32Ret = MI_SYSCALL(MI_JPD_GET_RINGPOOL_HANDLE, &stRingPoolHandle);
        if (s32Ret != MI_SUCCESS)
        {
            s32Ret = MI_ERR_JPD_FAILED;
            goto EXIT;
        }
        _astUsrChnInfo[JpdDev][JpdChn].stRingPoolInfo.hHandle = stRingPoolHandle.hHandle;
    }

    if (_astUsrChnInfo[JpdDev][JpdChn].stRingPoolInfo.VA == NULL)
    {
        stRingPoolInfo.hHandle = _astUsrChnInfo[JpdDev][JpdChn].stRingPoolInfo.hHandle;
        s32Ret = MI_SYSCALL(MI_JPD_GET_RINGPOOL_INFO, &stRingPoolInfo);
        if (s32Ret != MI_SUCCESS)
        {
            s32Ret = MI_ERR_JPD_FAILED;
            goto EXIT;
        }
        _astUsrChnInfo[JpdDev][JpdChn].stRingPoolInfo.PA = stRingPoolInfo.PA;
        _astUsrChnInfo[JpdDev][JpdChn].stRingPoolInfo.u32Length = stRingPoolInfo.u32Length;
        s32Ret = MI_SYS_Mmap(stRingPoolInfo.PA, stRingPoolInfo.u32Length,
                             &_astUsrChnInfo[JpdDev][JpdChn].stRingPoolInfo.VA, FALSE);
        if (s32Ret != MI_SUCCESS)
        {
            s32Ret = MI_ERR_JPD_FAILED;
            goto EXIT;
        }
    }

    memset(&stGetStreamBuf, 0, sizeof(MI_JPD_GetStreamBuf_t));
    stGetStreamBuf.JpdDev = JpdDev;
    stGetStreamBuf.JpdChn = JpdChn;
    stGetStreamBuf.u32RequiredLength = u32RequiredLength;
    stGetStreamBuf.s32MilliSecToWait = s32MilliSecToWait;
    s32Ret = MI_SYSCALL(MI_JPD_GET_STREAM_BUF, &stGetStreamBuf);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstRetStreamBuf, &stGetStreamBuf.stRetStreamBuf, sizeof(stGetStreamBuf.stRetStreamBuf));
        pstRetStreamBuf->pu8HeadVirtAddr =
            (MI_U8 *)_astUsrChnInfo[JpdDev][JpdChn].stRingPoolInfo.VA
            + (pstRetStreamBuf->u64HeadPhyAddr - _astUsrChnInfo[JpdDev][JpdChn].stRingPoolInfo.PA);
    }
    else if (s32Ret == MI_ERR_JPD_BUF_FULL)
    {
        CamOsMsSleep(30);
    }

EXIT:
    CamOsMutexUnlock(&_astUsrChnInfo[JpdDev][JpdChn].stMutex);

    return s32Ret;
}

MI_S32 MI_JPD_PutStreamBuf(MI_U32 JpdDev, MI_U32 JpdChn, MI_JPD_StreamBuf_t *pstRetStreamBuf)
{
    MI_S32 s32Ret = MI_ERR_JPD_FAILED;
    MI_JPD_PutStreamBuf_t stPutStreamBuf;

    MI_JPD_CHECK_DEV(JpdDev);
    MI_JPD_CHECK_CHN(JpdChn);
    MI_JPD_CHECK_POINTER(pstRetStreamBuf);

    memset(&stPutStreamBuf, 0, sizeof(MI_JPD_PutStreamBuf_t));
    stPutStreamBuf.JpdDev = JpdDev;
    stPutStreamBuf.JpdChn = JpdChn;
    memcpy(&stPutStreamBuf.stRetStreamBuf, pstRetStreamBuf, sizeof(stPutStreamBuf.stRetStreamBuf));
    s32Ret = MI_SYSCALL(MI_JPD_PUT_STREAM_BUF, &stPutStreamBuf);

    return s32Ret;
}

MI_S32 MI_JPD_DropStreamBuf(MI_U32 JpdDev, MI_U32 JpdChn, MI_JPD_StreamBuf_t *pstRetStreamBuf)
{
    MI_S32 s32Ret = MI_ERR_JPD_FAILED;
    MI_JPD_DropStreamBuf_t stDropStreamBuf;

    MI_JPD_CHECK_DEV(JpdDev);
    MI_JPD_CHECK_CHN(JpdChn);
    MI_JPD_CHECK_POINTER(pstRetStreamBuf);

    memset(&stDropStreamBuf, 0, sizeof(MI_JPD_DropStreamBuf_t));
    stDropStreamBuf.JpdDev = JpdDev;
    stDropStreamBuf.JpdChn = JpdChn;
    memcpy(&stDropStreamBuf.stRetStreamBuf, pstRetStreamBuf, sizeof(stDropStreamBuf.stRetStreamBuf));
    s32Ret = MI_SYSCALL(MI_JPD_DROP_STREAM_BUF, &stDropStreamBuf);

    return s32Ret;
}

MI_S32 MI_JPD_QueryStreamInfo(MI_U32 JpdDev, MI_U32 JpdChn, MI_JPD_DirectInputBuf_t *pstInputBuf,
                              MI_JPD_StreamInfo_t *pstStreamInfo)
{
    MI_S32 s32Ret = MI_ERR_JPD_FAILED;
    MI_JPD_QueryStreamInfo_t stQueryStreamInfo;

    MI_JPD_CHECK_DEV(JpdDev);
    MI_JPD_CHECK_CHN(JpdChn);
    MI_JPD_CHECK_POINTER(pstInputBuf);
    MI_JPD_CHECK_POINTER(pstStreamInfo);

    memset(&stQueryStreamInfo, 0, sizeof(MI_JPD_QueryStreamInfo_t));
    stQueryStreamInfo.JpdDev = JpdDev;
    stQueryStreamInfo.JpdChn = JpdChn;
    memcpy(&stQueryStreamInfo.stInputBuf, pstInputBuf, sizeof(stQueryStreamInfo.stInputBuf));
    s32Ret = MI_SYSCALL(MI_JPD_QUERY_STREAM_INFO, &stQueryStreamInfo);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstStreamInfo, &stQueryStreamInfo.stStreamInfo, sizeof(stQueryStreamInfo.stStreamInfo));
    }

    return s32Ret;
}

MI_S32 MI_JPD_DirectBufDecode(MI_U32 JpdDev, MI_U32 JpdChn, MI_JPD_DirectInputBuf_t *pstInputBuf,
                              MI_JPD_DirectOutputBuf_t *pstOutputBuf)
{
    MI_S32 s32Ret = MI_ERR_JPD_FAILED;
    MI_JPD_DirectBuf_t stDirectBuf;

    MI_JPD_CHECK_DEV(JpdDev);
    MI_JPD_CHECK_CHN(JpdChn);
    MI_JPD_CHECK_POINTER(pstInputBuf);
    MI_JPD_CHECK_POINTER(pstOutputBuf);

    memset(&stDirectBuf, 0, sizeof(MI_JPD_DirectBuf_t));
    stDirectBuf.JpdDev = JpdDev;
    stDirectBuf.JpdChn = JpdChn;
    memcpy(&stDirectBuf.stInputBuf, pstInputBuf, sizeof(stDirectBuf.stInputBuf));
    memcpy(&stDirectBuf.stOutputBuf, pstOutputBuf, sizeof(stDirectBuf.stOutputBuf));
    s32Ret = MI_SYSCALL(MI_JPD_DIRECT_BUF_DECODE, &stDirectBuf);

    return s32Ret;
}
