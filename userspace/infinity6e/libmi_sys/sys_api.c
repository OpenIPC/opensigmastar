#define MI_MODULE_NAME "sys"

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys.h"
#include "mi_syscall.h"
#include "sys_ioctl.h"


#define min(x, y)                      \
    ({                                 \
        typeof(x) _min1 = (x);         \
        typeof(y) _min2 = (y);         \
        (void)(&_min1 == &_min2);      \
        _min1 < _min2 ? _min1 : _min2; \
    })

MI_MODULE_DEFINE()

MI_S32 MI_SYS_Init(void)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;
    MI_U32 u32Value = 0;

    s32Ret = MI_SYSCALL(MI_SYS_INIT, &u32Value);
    return s32Ret;
}

MI_S32 MI_SYS_Exit(void)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;
    MI_U32 u32Value = 0;

    s32Ret = MI_SYSCALL(MI_SYS_EXIT, &u32Value);
    return s32Ret;
}

MI_S32 MI_SYS_BindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort, MI_U32 u32SrcFrmrate, MI_U32 u32DstFrmrate)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;
    MI_SYS_ChnPortArg_t stChnPortArg;

    memcpy(&stChnPortArg.stSrcChnPort, pstSrcChnPort, sizeof(MI_SYS_ChnPort_t));
    memcpy(&stChnPortArg.stDstChnPort, pstDstChnPort, sizeof(MI_SYS_ChnPort_t));
    stChnPortArg.u32DstFrmrate = u32DstFrmrate;
    stChnPortArg.u32SrcFrmrate = u32SrcFrmrate;
    s32Ret = MI_SYSCALL(MI_SYS_BIND_CHN_PORT, &stChnPortArg);
    return s32Ret;
}

MI_S32 MI_SYS_BindChnPort2(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort, MI_U32 u32SrcFrmrate, MI_U32 u32DstFrmrate, MI_SYS_BindType_e eBindType, MI_U32 u32BindParam)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;
    MI_SYS_ChnPortArg_t stChnPortArg;

    memcpy(&stChnPortArg.stSrcChnPort, pstSrcChnPort, sizeof(MI_SYS_ChnPort_t));
    memcpy(&stChnPortArg.stDstChnPort, pstDstChnPort, sizeof(MI_SYS_ChnPort_t));
    stChnPortArg.u32DstFrmrate = u32DstFrmrate;
    stChnPortArg.u32SrcFrmrate = u32SrcFrmrate;
    stChnPortArg.eBindType = eBindType;
    stChnPortArg.u32BindParam = u32BindParam;
    s32Ret = MI_SYSCALL(MI_SYS_BIND_CHN_PORT2, &stChnPortArg);
    return s32Ret;
}

MI_S32 MI_SYS_UnBindChnPort(MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;
    MI_SYS_ChnPortArg_t stChnPortArg;

    memcpy(&stChnPortArg.stSrcChnPort, pstSrcChnPort, sizeof(MI_SYS_ChnPort_t));
    memcpy(&stChnPortArg.stDstChnPort, pstDstChnPort, sizeof(MI_SYS_ChnPort_t));
    s32Ret = MI_SYSCALL(MI_SYS_UN_BIND_CHN_PORT, &stChnPortArg);
    return s32Ret;
}

MI_S32 MI_SYS_GetVersion(MI_SYS_Version_t *pstVersion)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;

    s32Ret = MI_SYSCALL(MI_SYS_GET_VERSION, pstVersion);
    return s32Ret;
}

MI_S32 MI_SYS_GetCurPts(MI_U64 *pu64Pts)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;

    s32Ret = MI_SYSCALL(MI_SYS_GET_CUR_PTS, pu64Pts);
    return s32Ret;
}

MI_S32 MI_SYS_InitPtsBase(MI_U64 u64PtsBase)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;

    s32Ret = MI_SYSCALL(MI_SYS_INIT_PTS_BASE, &u64PtsBase);
    return s32Ret;
}

MI_S32 MI_SYS_ReadUuid(MI_U64 *u64Uuid)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;

    s32Ret = MI_SYSCALL(MI_SYS_READ_UUID, u64Uuid);
    return s32Ret;
}

MI_S32 MI_SYS_SyncPts(MI_U64 u64Pts)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;

    s32Ret = MI_SYSCALL(MI_SYS_SYNC_PTS, &u64Pts);
    return s32Ret;
}

MI_S32 MI_SYS_Mmap(MI_PHY phyAddr, MI_U32 u32Size, void **ppVirtualAddress, MI_BOOL bCache)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;
    MI_SYS_Mmap_t stMmap;

    stMmap.phyAddr = phyAddr;
    stMmap.u32Size = u32Size;
    stMmap.bCache = bCache;
    s32Ret = MI_SYSCALL(MI_SYS_MMAP, &stMmap);
    *ppVirtualAddress = stMmap.pVirtualAddress;
    return s32Ret;
}

MI_S32 MI_SYS_Munmap(void *pVirtualAddress, MI_U32 u32Size)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;
    MI_SYS_Munmap_t stMunmap;

    stMunmap.pVirtualAddress = pVirtualAddress;
    stMunmap.u32Size = u32Size;
    s32Ret = MI_SYSCALL(MI_SYS_MUNMAP, &stMunmap);
    return s32Ret;
}

MI_S32 MI_SYS_Va2Pa(void *pVirtualAddress, MI_PHY *pPhyAddr)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;
    MI_SYS_VA2PA_t stVA2PA;

    stVA2PA.pVirtualAddress = pVirtualAddress;
    stVA2PA.phyAddr = -1;
    s32Ret = MI_SYSCALL(MI_SYS_VA2PA, &stVA2PA);
    if (s32Ret == MI_SUCCESS)
    {
        *pPhyAddr = stVA2PA.phyAddr;
    }
    return s32Ret;
}

MI_S32 MI_SYS_SetReg(MI_U32 u32RegAddr, MI_U16 u16Value, MI_U16 u16Mask)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;
    MI_SYS_SetReg_t stSetReg;

    stSetReg.u32RegAddr = u32RegAddr;
    stSetReg.u16Value = u16Value;
    stSetReg.u16Mask = u16Mask;
    s32Ret = MI_SYSCALL(MI_SYS_SET_REG, &stSetReg);
    return s32Ret;
}

MI_S32 MI_SYS_GetReg(MI_U32 u32RegAddr, MI_U16 *pu16Value)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;
    MI_SYS_GetReg_t stGetReg;

    stGetReg.u32RegAddr = u32RegAddr;
    s32Ret = MI_SYSCALL(MI_SYS_GET_REG, &stGetReg);
    *pu16Value = stGetReg.u16Value;
    return s32Ret;
}

MI_S32 MI_SYS_SetChnMMAConf(MI_ModuleId_e eModId, MI_U32 u32DevId, MI_U32 u32ChnId, MI_U8 *pu8MMAHeapName)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;
    MI_SYS_SetChnPortMMAConf_t stMmaConf;

    stMmaConf.eModId = eModId;
    stMmaConf.u32DevId = u32DevId;
    stMmaConf.u32ChnId = u32ChnId;
    if (pu8MMAHeapName == NULL || strlen(pu8MMAHeapName) >= sizeof(stMmaConf.u8MMAHeapName))
        return MI_ERR_SYS_ILLEGAL_PARAM;
    memcpy(stMmaConf.u8MMAHeapName, pu8MMAHeapName, strlen(pu8MMAHeapName) + 1);
    s32Ret = MI_SYSCALL(MI_SYS_SET_CHN_MMA_CONF, &stMmaConf);
    return s32Ret;
}

MI_S32 MI_SYS_GetChnMMAConf(MI_ModuleId_e eModId, MI_U32 u32DevId, MI_U32 u32ChnId, void *pu8MMAHeapName, MI_U32 u32Length)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;
    MI_SYS_GetChnPortMMAConf_t stMmaConf;

    stMmaConf.eModId = eModId;
    stMmaConf.u32DevId = u32DevId;
    stMmaConf.u32ChnId = u32ChnId;
    stMmaConf.u32Length = u32Length;
    s32Ret = MI_SYSCALL(MI_SYS_GET_CHN_MMA_CONF, &stMmaConf);
    memcpy(pu8MMAHeapName, stMmaConf.u8Data, min(u32Length, sizeof(stMmaConf.u8Data)));
    return s32Ret;
}

MI_S32 MI_SYS_ChnInputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufConf_t *pstBufConf, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *pBufHandle, MI_S32 s32TimeOutMs)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;
    MI_SYS_ChnInputPortGetBuf_t stChnPortGetBuf;

    stChnPortGetBuf.s32TimeOutMs = s32TimeOutMs;
    memcpy(&stChnPortGetBuf.stChnPort, pstChnPort, sizeof(MI_SYS_ChnPort_t));
    memcpy(&stChnPortGetBuf.stBufConf, pstBufConf, sizeof(MI_SYS_BufConf_t));
    stChnPortGetBuf.u32ExtraFlags = 0x80000000;
    s32Ret = MI_SYSCALL(MI_SYS_CHN_INPUT_PORT_GET_BUF, &stChnPortGetBuf);
    memcpy(pstBufInfo, &stChnPortGetBuf.stBufInfo, sizeof(MI_SYS_BufInfo_t));
    *pBufHandle = stChnPortGetBuf.BufHandle;
    return s32Ret;
}

MI_S32 MI_SYS_ChnInputPortPutBuf(MI_SYS_BUF_HANDLE bufHandle, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bDropBuf)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;
    MI_SYS_ChnInputPortPutBuf_t stChnPortPutBuf;

    stChnPortPutBuf.BufHandle = bufHandle;
    stChnPortPutBuf.stBufInfo = *pstBufInfo;
    stChnPortPutBuf.bDropBuf = bDropBuf;
    s32Ret = MI_SYSCALL(MI_SYS_CHN_INPUT_PORT_PUT_BUF, &stChnPortPutBuf);
    return s32Ret;
}

MI_S32 MI_SYS_ChnOutputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *pBufHandle)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;
    MI_SYS_ChnOutputPortGetBuf_t stChnPortGetBuf;

    memcpy(&stChnPortGetBuf.stChnPort, pstChnPort, sizeof(MI_SYS_ChnPort_t));
    stChnPortGetBuf.u32ExtraFlags = MI_ERR_ID;
    s32Ret = MI_SYSCALL(MI_SYS_CHN_OUTPUT_PORT_GET_BUF, &stChnPortGetBuf);
    memcpy(pstBufInfo, &stChnPortGetBuf.stBufInfo, sizeof(MI_SYS_BufInfo_t));
    *pBufHandle = stChnPortGetBuf.BufHandle;
    return s32Ret;
}

MI_S32 MI_SYS_DupBuf(MI_SYS_BUF_HANDLE srcBufHandle, MI_SYS_BUF_HANDLE *pDupTargetBufHandle)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;
    MI_SYS_ChnDupBufHandle_t stDupBufHandle;

    memset(&stDupBufHandle, 0, sizeof(MI_SYS_ChnDupBufHandle_t));
    stDupBufHandle.srcBufHandle = srcBufHandle;
    s32Ret = MI_SYSCALL(MI_SYS_DUP_BUF, &stDupBufHandle);
    *pDupTargetBufHandle = stDupBufHandle.dupTargetBufHandle;
    return s32Ret;
}

MI_S32 MI_SYS_EnableChnOutputPortLowLatency(MI_SYS_ChnPort_t *pstChnPort, MI_BOOL bEnable, MI_U32 u32Param)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;
    MI_SYS_ChnOutputPortLowLatency_t stChnOutputPortLowLatency;

    memset(&stChnOutputPortLowLatency, 0, sizeof(MI_SYS_ChnOutputPortLowLatency_t));
    memcpy(&stChnOutputPortLowLatency.stChnPort, pstChnPort, sizeof(MI_SYS_ChnPort_t));
    stChnOutputPortLowLatency.bEnable = bEnable;
    stChnOutputPortLowLatency.u32Param = u32Param;
    s32Ret = MI_SYSCALL(MI_SYS_ENABLE_CHN_OUTPUT_PORT_LOW_LATENCY, &stChnOutputPortLowLatency);
    return s32Ret;
}

MI_S32 MI_SYS_ChnOutputPortPutBuf(MI_SYS_BUF_HANDLE bufHandle)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;

    s32Ret = MI_SYSCALL(MI_SYS_CHN_OUTPUT_PORT_PUT_BUF, &bufHandle);
    return s32Ret;
}

MI_S32 MI_SYS_SetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U32 u32UserFrameDepth, MI_U32 u32BufQueueDepth)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;
    MI_SYS_SetChnOutputPortDepth_t stChnPortDepth;

    memcpy(&stChnPortDepth.stChnPort, pstChnPort, sizeof(MI_SYS_ChnPort_t));
    stChnPortDepth.u32BufQueueDepth = u32BufQueueDepth;
    stChnPortDepth.u32UserFrameDepth = u32UserFrameDepth;
    s32Ret = MI_SYSCALL(MI_SYS_SET_CHN_OUTPUT_PORT_DEPTH, &stChnPortDepth);
    return s32Ret;
}

MI_S32 MI_SYS_GetChnOutputPortDepth(MI_SYS_ChnPort_t *pstChnPort, MI_U32 *pu32UserFrameDepth, MI_U32 *pu32BufQueueDepth)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;
    MI_SYS_GetChnOutputPortDepth_t stChnPortDepth;

    memcpy(&stChnPortDepth.stChnPort, pstChnPort, sizeof(MI_SYS_ChnPort_t));
    s32Ret = MI_SYSCALL(MI_SYS_GET_CHN_OUTPUT_PORT_DEPTH, &stChnPortDepth);
    if (pu32UserFrameDepth != NULL)
    {
        *pu32UserFrameDepth = stChnPortDepth.u32UserFrameDepth;
    }
    if (pu32BufQueueDepth != NULL)
    {
        *pu32BufQueueDepth = stChnPortDepth.u32BufQueueDepth;
    }
    return s32Ret;
}

MI_S32 MI_SYS_GetFd(MI_SYS_ChnPort_t *pstChnPort, MI_S32 *ps32Fd)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;
    MI_SYS_ChnPort_Fd_t stChnPort_Fd;

    stChnPort_Fd.stChnPort = *pstChnPort;
    s32Ret = MI_SYSCALL(MI_SYS_GET_FD_FROM_CHN_PORT, &stChnPort_Fd);
    if (s32Ret != MI_SUCCESS)
    {
        MI_SYS_GetPollData_t stGetPollData;
        stGetPollData.stChnPort = *pstChnPort;
        MI_S32 s32fd = -1;
        s32fd = open("/dev/mi_poll", 2);
        if (s32fd < 0)
        {
            return MI_ERR_SYS_FAILED;
        }
        s32Ret = MI_SYSCALL(MI_SYS_GET_POLL_PRIVATE_POLL, &stGetPollData);
        if (s32Ret != MI_SUCCESS)
        {
            close(s32fd);
            return MI_ERR_SYS_FAILED;
        }
        s32Ret = ioctl(s32fd, 0, stGetPollData.pPrivateData);
        if (s32Ret != MI_SUCCESS)
        {
            MI_SYS_CloseFd(s32fd);
            return MI_ERR_SYS_FAILED;
        }
        stChnPort_Fd.s32Fd = s32fd;
        s32Ret = MI_SYSCALL(MI_SYS_SET_FD_TO_CHN_PORT, &stChnPort_Fd);
        if (s32Ret != MI_SUCCESS)
        {
            MI_SYS_CloseFd(s32fd);
            return MI_ERR_SYS_FAILED;
        }
    }
    *ps32Fd = stChnPort_Fd.s32Fd;
    return s32Ret;
}

MI_S32 MI_SYS_CloseFd(MI_S32 s32ChnPortFd)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_SYSCALL(MI_SYS_PUT_POLL_PRIVATE_POLL, &s32ChnPortFd);
    if (close(s32ChnPortFd) != 0)
    {
        s32Ret |= MI_ERR_SYS_FAILED;
    }
    return s32Ret;
}

MI_S32 MI_SYS_ChnPortInjectBuf(MI_SYS_BUF_HANDLE hBufHandle, MI_SYS_ChnPort_t *pstChnPort)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;
    MI_SYS_ChnPortInjectBuf_t stChnBufBlk;

    stChnBufBlk.BufHandle = hBufHandle;
    stChnBufBlk.stChnPort = *pstChnPort;
    s32Ret = MI_SYSCALL(MI_SYS_CHN_PORT_INJECT_BUF, &stChnBufBlk);
    return s32Ret;
}

MI_S32 MI_SYS_GetBindbyDest(MI_SYS_ChnPort_t *pstDstChnPort, MI_SYS_ChnPort_t *pstSrcChnPort)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;
    MI_SYS_ChnPortArg_t stChnPortArg;

    memcpy(&stChnPortArg.stDstChnPort, pstDstChnPort, sizeof(MI_SYS_ChnPort_t));
    s32Ret = MI_SYSCALL(MI_SYS_GET_BINDBY_DEST, &stChnPortArg);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstSrcChnPort, &stChnPortArg.stSrcChnPort, sizeof(MI_SYS_ChnPort_t));
    }
    return s32Ret;
}

MI_S32 MI_SYS_MMA_Alloc(MI_U8 *szMMAHeapName, MI_U32 blkSize, MI_PHY *pu64PhyAddr)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;
    MI_SYS_Mma_Alloc_t stMmaAlloc;
    char *strtoken;

    memset(&stMmaAlloc, 0, 32);
    if (szMMAHeapName != NULL)
    {
        if (strlen(szMMAHeapName) > 31)
        {
            strncpy(&stMmaAlloc.szMMAHeapName[0], szMMAHeapName, 31);
        }
        else
        {
            strncpy(&stMmaAlloc.szMMAHeapName[0], szMMAHeapName, strlen(szMMAHeapName));
        }
    }
    stMmaAlloc.szBufName = NULL;
    stMmaAlloc.blkSize = blkSize;
    strtoken = strchr(&stMmaAlloc.szMMAHeapName[0], 35);
    if (strtoken != NULL && strtoken != (char *)stMmaAlloc.szMMAHeapName + sizeof(stMmaAlloc.szMMAHeapName))
    {
        stMmaAlloc.szBufName = (MI_U8 *)(strtoken - (char *)stMmaAlloc.szMMAHeapName + 1);
        *strtoken = 0;
    }
    s32Ret = MI_SYSCALL(MI_SYS_MMA_ALLOC, &stMmaAlloc);
    if (s32Ret == MI_SUCCESS)
    {
        *pu64PhyAddr = stMmaAlloc.pu64PhyAddr;
    }
    return s32Ret;
}

MI_S32 MI_SYS_MMA_Free(MI_PHY phyAddr)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;
    MI_SYS_Mma_Free_t stMmaFree;

    stMmaFree.phyAddr = phyAddr;
    s32Ret = MI_SYSCALL(MI_SYS_MMA_FREE, &stMmaFree);
    return s32Ret;
}

MI_S32 MI_SYS_FlushInvCache(void *pVirtualAddress, MI_U32 u32Length)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;
    MI_SYS_FlushInvCache_t stFlushInvCache;

    stFlushInvCache.pVirtualAddress = pVirtualAddress;
    stFlushInvCache.length = u32Length;
    s32Ret = MI_SYSCALL(MI_SYS_FLUSH_INV_CACHE, &stFlushInvCache);
    return s32Ret;
}

MI_S32 MI_SYS_ConfDevPubPools(MI_ModuleId_e eModule, MI_U32 u32DevId, MI_VB_PoolListConf_t stPoolListConf)
{
    static MI_SYS_ConfDevPubPools_t stConfDevPubPools;
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;

    stConfDevPubPools.eModule = eModule;
    memcpy(&stConfDevPubPools.stPoolListConf, &stPoolListConf, sizeof(MI_VB_PoolListConf_t));
    stConfDevPubPools.u32DevId = u32DevId;
    s32Ret = MI_SYSCALL(MI_SYS_CONF_DEV_PUB_POOLS, &stConfDevPubPools);
    return s32Ret;
}

MI_S32 MI_SYS_ReleaseDevPubPools(MI_ModuleId_e eModule, MI_U32 u32DevId)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;
    MI_SYS_RelDevPubPools_t stRelDevPubPools;

    stRelDevPubPools.eModule = eModule;
    stRelDevPubPools.u32DevId = u32DevId;
    s32Ret = MI_SYSCALL(MI_SYS_RELEASE_DEV_PUB_POOLS, &stRelDevPubPools);
    return s32Ret;
}

MI_S32 MI_SYS_ConfGloPubPools(MI_VB_PoolListConf_t stPoolListConf)
{
    static MI_SYS_ConfGloPubPools_t stConfGloPubPools;
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;

    stConfGloPubPools.stPoolListConf = stPoolListConf;
    s32Ret = MI_SYSCALL(MI_SYS_CONF_GLO_PUB_POOLS, &stConfGloPubPools);
    return s32Ret;
}

MI_S32 MI_SYS_ReleaseGloPubPools(void)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;
    MI_U32 no_use = 0;

    s32Ret = MI_SYSCALL(MI_SYS_RELEASE_GLO_PUB_POOLS, &no_use);
    return s32Ret;
}

MI_S32 MI_SYS_Set_Vdec_UseVbPool_Flag(MI_U32 u32Value)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;

    s32Ret = MI_SYSCALL(MI_SYS_SET_VDEC_USE_VB_POOL_FLAG, &u32Value);
    return s32Ret;
}

MI_S32 MI_SYS_ConfigPrivateMMAPool(MI_SYS_GlobalPrivPoolConfig_t *pstGlobalPrivPoolConf)
{
    MI_SYS_ConfigPrivateHeap_t stConfigMMAHeap;
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;
    MI_U32 u32Length = 0;

    memset(&stConfigMMAHeap, 0, sizeof(MI_SYS_ConfigPrivateHeap_t));
    stConfigMMAHeap.eInsidePrivatePoolType = pstGlobalPrivPoolConf->eConfigType;
    stConfigMMAHeap.bCreate = pstGlobalPrivPoolConf->bCreate;
    switch (stConfigMMAHeap.eInsidePrivatePoolType)
    {
        case E_MI_SYS_VPE_TO_VENC_PRIVATE_RING_POOL:
            u32Length = strlen(&pstGlobalPrivPoolConf->uConfig.stPreVpe2VencRingPrivPoolConfig.u8MMAHeapName[0]);
            if (u32Length != 0)
            {
                u32Length = u32Length >= 31 ? 31 : u32Length;
                memcpy(stConfigMMAHeap.u8MMAHeapName, &pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u32Devid, u32Length);
            }
            stConfigMMAHeap.u32PrivateHeapSize = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.eModule;
            break;
        case E_MI_SYS_PER_CHN_PRIVATE_POOL:
            u32Length = strlen(&pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u8MMAHeapName[0]);
            if (u32Length != 0)
            {
                u32Length = u32Length >= 31 ? 31 : u32Length;
                memcpy(stConfigMMAHeap.u8MMAHeapName, pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u8MMAHeapName, u32Length);
            }
            stConfigMMAHeap.u32PrivateHeapSize = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u32PrivateHeapSize;
            stConfigMMAHeap.eModule = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.eModule;
            stConfigMMAHeap.u32DevId = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u32Devid;
            stConfigMMAHeap.u32ChnId = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u32Channel;
            break;
        case E_MI_SYS_PER_DEV_PRIVATE_POOL:
            u32Length = strlen(&pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u8MMAHeapName[0]);
            if (u32Length != 0)
            {
                u32Length = u32Length >= 31 ? 31 : u32Length;
                memcpy(stConfigMMAHeap.u8MMAHeapName, pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u8MMAHeapName, u32Length);
            }
            stConfigMMAHeap.u32PrivateHeapSize = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u32PrivateHeapSize;
            stConfigMMAHeap.eModule = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.eModule;
            stConfigMMAHeap.u32DevId = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u32Devid;
            break;
        case E_MI_SYS_PER_CHN_PORT_OUTPUT_POOL:
            u32Length = strlen(&pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u8MMAHeapName[4]);
            if (u32Length != 0)
            {
                u32Length = u32Length >= 32 ? 32 : u32Length;
                memcpy(stConfigMMAHeap.u8MMAHeapName, &pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u8MMAHeapName[4], u32Length);
            }
            stConfigMMAHeap.u32PrivateHeapSize = pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u32PrivateHeapSize;
            stConfigMMAHeap.eModule = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.eModule;
            stConfigMMAHeap.u32DevId = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u32Devid;
            stConfigMMAHeap.u32ChnId = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u32Channel;
            stConfigMMAHeap.u32Port = pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u32Port;
            break;
        default:
            return MI_ERR_SYS_FAILED;
    }
    s32Ret = MI_SYSCALL(MI_SYS_CONFIG_PRIVATE_MMA_POOL, &stConfigMMAHeap);
    return s32Ret;
}

MI_S32 MI_SYS_MemsetPa(MI_PHY phyPa, MI_U32 u32Val, MI_U32 u32Lenth)
{
    MI_S32 s32Ret = MI_ERR_SYS_BUSY;
    MI_SYS_MemsetPaPara_t stMemsetPa;

    memset(&stMemsetPa, 0, sizeof(MI_SYS_MemsetPaPara_t));
    stMemsetPa.phyPa = phyPa;
    stMemsetPa.u32Val = u32Val;
    stMemsetPa.u32Lenth = u32Lenth;
    s32Ret = MI_SYSCALL(MI_SYS_MEMSET_PA, &stMemsetPa);
    return s32Ret;
}

MI_S32 MI_SYS_MemcpyPa(MI_PHY phyDst, MI_PHY phySrc, MI_U32 u32Lenth)
{
    MI_S32 s32Ret = MI_ERR_SYS_BUSY;
    MI_SYS_MemcpyPaPara_t stMemcpyPa;

    memset(&stMemcpyPa, 0, sizeof(MI_SYS_MemcpyPaPara_t));
    stMemcpyPa.phyDst = phyDst;
    stMemcpyPa.phySrc = phySrc;
    stMemcpyPa.u32Lenth = u32Lenth;
    s32Ret = MI_SYSCALL(MI_SYS_MEMCPY_PA, &stMemcpyPa);
    return s32Ret;
}

MI_S32 MI_SYS_BufFillPa(MI_SYS_FrameData_t *pstBuf, MI_U32 u32Val, MI_SYS_WindowRect_t *pstRect)
{
    MI_S32 s32Ret = MI_ERR_SYS_BUSY;
    MI_SYS_BufFillPaPara_t stBufFillPa;

    memset(&stBufFillPa, 0, sizeof(MI_SYS_BufFillPaPara_t));
    memcpy(&stBufFillPa.stBuf, pstBuf, sizeof(MI_SYS_FrameData_t));
    stBufFillPa.u32Val = u32Val;
    memcpy(&stBufFillPa.stRect, pstRect, sizeof(MI_SYS_WindowRect_t));
    s32Ret = MI_SYSCALL(MI_SYS_BUF_FILL_PA, &stBufFillPa);
    return s32Ret;
}

MI_S32 MI_SYS_BufBlitPa(MI_SYS_FrameData_t *pstDstBuf, MI_SYS_WindowRect_t *pstDstRect, MI_SYS_FrameData_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcRect)
{
    MI_S32 s32Ret = MI_ERR_SYS_BUSY;
    MI_SYS_BufBlitPaPara_t stBufBlitPa;

    memset(&stBufBlitPa, 0, sizeof(MI_SYS_BufBlitPaPara_t));
    memcpy(&stBufBlitPa.stDstBuf, pstDstBuf, sizeof(MI_SYS_FrameData_t));
    memcpy(&stBufBlitPa.stDstRect, pstDstRect, sizeof(MI_SYS_WindowRect_t));
    memcpy(&stBufBlitPa.stSrcBuf, pstSrcBuf, sizeof(MI_SYS_FrameData_t));
    memcpy(&stBufBlitPa.stSrcRect, pstSrcRect, sizeof(MI_SYS_WindowRect_t));
    s32Ret = MI_SYSCALL(MI_SYS_BUF_BLIT_PA, &stBufBlitPa);
    return s32Ret;
}

MI_S32 MI_SYS_PrivateDevChnHeapAlloc(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_U8 *pu8BufName, MI_U32 u32blkSize, MI_PHY *pphyAddr, MI_BOOL bTailAlloc)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;
    MI_SYS_PrivateDevChnHeapAlloc_t stPrivAlloc;
    MI_U32 u32BufNameCopySize;
    char *strtoken;

    memset(&stPrivAlloc, 0, sizeof(MI_SYS_PrivateDevChnHeapAlloc_t));
    stPrivAlloc.eModule = eModule;
    stPrivAlloc.u32DevId = u32Devid;
    stPrivAlloc.s32ChnId = s32ChnId;
    if (pu8BufName != NULL)
    {
        u32BufNameCopySize = strlen(pu8BufName) <= 31 ? strlen(pu8BufName) : 31;
        strncpy(&stPrivAlloc.pu8BufName[0], pu8BufName, u32BufNameCopySize);
    }
    else
    {
        strcpy(stPrivAlloc.pu8BufName, "app-privAlloc");
    }
    stPrivAlloc.pu8MmaName = NULL;
    stPrivAlloc.u32BlkSize = u32blkSize;
    stPrivAlloc.bTailAlloc = bTailAlloc;
    strtoken = strchr(&stPrivAlloc.pu8BufName[0], 35);
    if (strtoken != NULL && strtoken != (char *)stPrivAlloc.pu8BufName + sizeof(stPrivAlloc.pu8BufName))
    {
        stPrivAlloc.pu8MmaName = (MI_U8 *)(strtoken - (char *)stPrivAlloc.pu8BufName + 1);
        *strtoken = 0;
    }
    s32Ret = MI_SYSCALL(MI_SYS_PRIVATE_DEV_CHN_HEAP_ALLOC, &stPrivAlloc);
    if (s32Ret == MI_SUCCESS)
    {
        *pphyAddr = stPrivAlloc.phyAddr;
    }
    return s32Ret;
}

MI_S32 MI_SYS_PrivateDevChnHeapFree(MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId, MI_PHY phyAddr)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;
    MI_SYS_PrivateDevChnHeapFree_t stPrivFree;

    stPrivFree.phyAddr = phyAddr;
    stPrivFree.eModule = eModule;
    stPrivFree.u32DevId = u32Devid;
    stPrivFree.s32ChnId = s32ChnId;
    s32Ret = MI_SYSCALL(MI_SYS_PRIVATE_DEV_CHN_HEAP_FREE, &stPrivFree);
    return s32Ret;
}

MI_S32 MI_SYS_InitDev(MI_SYS_InitParam_t *pstInitParam)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;
    MI_U32 u32Value = 0;

    s32Ret = _MI_WRAPPER_DEVICE_Open();
    if (s32Ret < 0)
    {
        return 31;
    }
    s32Ret = MI_SYSCALL(MI_SYS_INIT, &u32Value);
    return s32Ret;
}

MI_S32 MI_SYS_DeInitDev(void)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;
    MI_U32 u32Value = 0;

    s32Ret = MI_SYSCALL(MI_SYS_EXIT, &u32Value);
    s32Ret = MI_SYSCALL_CLOSE();
    return s32Ret;
}

FILE_HANDLE open_yuv_file(const char *pathname, int open_for_write)
{
    FILE_HANDLE filehandle = fopen(pathname, open_for_write != 0 ? "w" : "r");

    if (filehandle == NULL)
    {
        printf("%s:%d fopen fail\n", __FUNCTION__, 744);
    }
    return filehandle;
}

int read_yuv_file(FILE_HANDLE filehandle, MI_SYS_FrameData_t framedata)
{
    int width;
    int height;
    char *dst_buf;
    int i;

    if (filehandle == NULL)
    {
        printf("%s:%d filehandle is NULL invalid parameter!\n", __FUNCTION__, 762);
        return -1;
    }
    if (framedata.ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV && framedata.ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        printf("%s:%d ePixelFormat %d not support!\n", __FUNCTION__, 767, framedata.ePixelFormat);
        return -1;
    }
    width = framedata.u16Width;
    height = framedata.u16Height;
    switch (framedata.ePixelFormat)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
            dst_buf = framedata.pVirAddr[0];
            for (i = 0; i < height; i++)
            {
                if (fread(dst_buf, 1, width * 2, filehandle) != (width * 2))
                {
                    goto fail;
                }
                dst_buf = &dst_buf[framedata.u32Stride[0]];
            }
            return 0;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            dst_buf = framedata.pVirAddr[0];
            for (i = 0; i < height; i++)
            {
                if (fread(dst_buf, 1, width, filehandle) != width)
                {
                    goto fail;
                }
                dst_buf = &dst_buf[framedata.u32Stride[0]];
            }
            dst_buf = framedata.pVirAddr[1];
            for (i = 0; i < height; i++)
            {
                if (fread(dst_buf, 1, width, filehandle) != width)
                {
                    goto fail;
                }
                dst_buf = &dst_buf[framedata.u32Stride[1]];
            }
            return 0;
        default:
        fail:
            printf("%s:%d fail\n", __FUNCTION__, 806);
            return -1;
    }
}

int write_yuv_file(FILE_HANDLE filehandle, MI_SYS_FrameData_t framedata)
{
    int width;
    int height;
    char *dst_buf;
    int i;

    if (filehandle == NULL)
    {
        printf("%s:%d filehandle is NULL,invalid parameter!\n", __FUNCTION__, 823);
        return -1;
    }
    if (framedata.ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV && framedata.ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        printf("%s:%d ePixelFormat %d not support!\n", __FUNCTION__, 828, framedata.ePixelFormat);
        return -1;
    }
    width = framedata.u16Width;
    height = framedata.u16Height;
    switch (framedata.ePixelFormat)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
            dst_buf = framedata.pVirAddr[0];
            for (i = 0; i < height; i++)
            {
                if (fwrite(dst_buf, 1, width * 2, filehandle) != (width * 2))
                {
                    goto fail;
                }
                dst_buf = &dst_buf[framedata.u32Stride[0]];
            }
            return 0;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            dst_buf = framedata.pVirAddr[0];
            for (i = 0; i < height; i++)
            {
                if (fwrite(dst_buf, 1, width, filehandle) != width)
                {
                    goto fail;
                }
                dst_buf = &dst_buf[framedata.u32Stride[0]];
            }
            dst_buf = framedata.pVirAddr[1];
            for (i = 0; i < height; i++)
            {
                if (fwrite(dst_buf, 1, width, filehandle) != width)
                {
                    goto fail;
                }
                dst_buf = &dst_buf[framedata.u32Stride[1]];
            }
            return 0;
        default:
        fail:
            printf("%s:%d fail\n", __FUNCTION__, 865);
            return -1;
    }
}

void close_yuv_file(FILE_HANDLE filehandle)
{
    fclose(filehandle);
}

int reset_yuv_file(FILE_HANDLE filehandle)
{
    long res = fseek(filehandle, 0, 0);

    return res;
}

int is_in_yuv_file_end(FILE_HANDLE filehandle)
{
    long res_cur = fseek(filehandle, 0, 1);
    long res_end;

    if (res_cur < 0)
    {
        printf("%s:%d  fail,error", __FUNCTION__, 900);
        return 0;
    }
    res_end = fseek(filehandle, 0, 2);
    fseek(filehandle, res_cur, 0);
    if (res_end < 0)
    {
        printf("%s:%d  fail,error", __FUNCTION__, 909);
        return 0;
    }
    if (res_cur == res_end)
    {
        return 1;
    }
    return 0;
}

MI_S32 MI_SYS_SetChnOutputPortUserFrc(MI_SYS_ChnPort_t *pstChnPort, MI_U32 u32DstFrmrate)
{
    MI_S32 s32Ret = MI_ERR_SYS_FAILED;
    MI_SYS_ChnPortArg_t stChnPortArg;

    memset(&stChnPortArg, 0, sizeof(MI_SYS_ChnPortArg_t));
    memcpy(&stChnPortArg.stDstChnPort, pstChnPort, sizeof(MI_SYS_ChnPort_t));
    stChnPortArg.u32DstFrmrate = u32DstFrmrate;
    s32Ret = MI_SYSCALL(MI_SYS_SET_CHN_OUTPUT_PORT_USER_FRC, &stChnPortArg);
    return s32Ret;
}
