#define MI_MODULE_NAME "sys"

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_datatype.h"
#include "sys_ioctl.h"
#include "mi_syscall.h"

#define MI_SYS_INIT                               _IOR('i', 0, MI_U32)
#define MI_SYS_EXIT                               _IOR('i', 1, MI_U32)
#define MI_SYS_BIND_CHN_PORT                      _IOW('i', 2, MI_SYS_ChnPortArg_t)
#define MI_SYS_BIND_CHN_PORT2                     _IOW('i', 3, MI_SYS_ChnPortArg_t)
#define MI_SYS_UNBIND_CHN_PORT                    _IOW('i', 4, MI_SYS_ChnPortArg_t)
#define MI_SYS_GET_BIND_BY_DEST                   _IOWR('i', 5, MI_SYS_ChnPortArg_t)
#define MI_SYS_GET_VERSION                        _IOR('i', 6, MI_SYS_Version_t)
#define MI_SYS_GET_CUR_PTS                        _IOR('i', 7, MI_U64)
#define MI_SYS_INIT_PTS_BASE                      _IOW('i', 8, MI_U64)
#define MI_SYS_SYNC_PTS                           _IOW('i', 9, MI_U64)
#define MI_SYS_MMAP                               _IOWR('i', 10, MI_SYS_Mmap_t)
#define MI_SYS_MUNMAP                             _IOW('i', 11, MI_SYS_Munmap_t)
#define MI_SYS_VA2PA                              _IOWR('i', 12, MI_SYS_VA2PA_t)
#define MI_SYS_SET_REG                            _IOW('i', 13, MI_SYS_SetReg_t)
#define MI_SYS_GET_REG                            _IOWR('i', 14, MI_SYS_GetReg_t)
#define MI_SYS_SET_CHN_MMA_CONF                   _IOW('i', 15, MI_SYS_SetChnPortMMAConf_t)
#define MI_SYS_GET_CHN_MMA_CONF                   _IOWR('i', 16, MI_SYS_GetChnPortMMAConf_t)
#define MI_SYS_CHN_INPUT_PORT_GET_BUF             _IOWR('i', 17, MI_SYS_ChnInputPortGetBuf_t)
#define MI_SYS_CHN_INPUT_PORT_PUT_BUF             _IOW('i', 18, MI_SYS_ChnInputPortPutBuf_t)
#define MI_SYS_CHN_OUTPUT_PORT_GET_BUF            _IOWR('i', 19, MI_SYS_ChnOutputPortGetBuf_t)
#define MI_SYS_CHN_OUTPUT_PORT_PUT_BUF            _IOW('i', 20, MI_SYS_BUF_HANDLE)
#define MI_SYS_SET_CHN_OUTPUT_PORT_DEPTH          _IOW('i', 21, MI_SYS_SetChnOutputPortDepth_t)
#define MI_SYS_GET_CHN_OUTPUT_PORT_DEPTH          _IOWR('i', 22, MI_SYS_GetChnOutputPortDepth_t)
#define MI_SYS_GET_POLL_PRIVATE_DATA              _IOWR('i', 23, MI_SYS_GetPollData_t)
#define MI_SYS_PUT_POLL_PRIVATE_POLL              _IOW('i', 24, MI_S32)
#define MI_SYS_GET_FD_FROM_CHN_PORT               _IOWR('i', 25, MI_SYS_ChnPortFd_t)
#define MI_SYS_ADD_FD_TO_CHN_PORT                 _IOW('i', 26, MI_SYS_ChnPortFd_t)
#define MI_SYS_CHN_PORT_INJECT_BUF                _IOW('i', 27, MI_SYS_ChnPortInjectBuf_t)
#define MI_SYS_MMA_ALLOC                          _IOWR('i', 28, MI_SYS_Mma_Alloc_t)
#define MI_SYS_MMA_FREE                           _IOW('i', 29, MI_SYS_Mma_Free_t)
#define MI_SYS_FLUSH_INV_CACHE                    _IOW('i', 30, MI_SYS_FlushInvCache_t)
#define MI_SYS_READ_UUID                          _IOR('i', 31, MI_U64)
#define MI_SYS_CONFIG_PRIVATE_MMA_HEAP            _IOW('i', 32, MI_SYS_ConfigPrivateHeap_t)
#define MI_SYS_MEMSET_PA                          _IOW('i', 33, MI_SYS_MemsetPaPara_t)
#define MI_SYS_MEMCPY_PA                          _IOW('i', 34, MI_SYS_MemcpyPaPara_t)
#define MI_SYS_BUF_FILL_PA                        _IOW('i', 35, MI_SYS_BufFillPaPara_t)
#define MI_SYS_BUF_BLIT_PA                        _IOW('i', 36, MI_SYS_BufBlitPaPara_t)
#define MI_SYS_PRIVATE_DEV_CHN_HEAP_ALLOC         _IOWR('i', 37, MI_SYS_PrivateDevChnHeapAlloc_t)
#define MI_SYS_PRIVATE_DEV_CHN_HEAP_FREE          _IOW('i', 38, MI_SYS_PrivateDevChnHeapFree_t)
#define MI_SYS_ENABLE_CHN_OUTPUT_PORT_LOW_LATENCY _IOW('i', 39, MI_SYS_ChnOutputPortLowLatency_t)
#define MI_SYS_CHN_DUP_BUF_HANDLE                 _IOWR('i', 40, MI_SYS_ChnDupBufHandle_t)
#define MI_SYS_SET_CHN_OUTPUT_PORT_USER_FRC       _IOW('i', 41, MI_SYS_ChnPortArg_t)
#define MI_SYS_SET_CHN_OUTPUT_PORT_BUF_EXT_CONF   _IOW('i', 42, MI_SYS_SetOutputPortBufExtConf_t)
#define MI_SYS_SET_CHN_INPUT_PORT_FRC             _IOW('i', 43, MI_SYS_ChnPortArg_t)
#define MI_SYS_EXIT                                _IOR('i', 1, MI_U32)

#define min(x, y)              \
    ({                         \
        typeof(x) _min1 = (x); \
        typeof(y) _min2 = (y); \
        _min1 < _min2 ? _min1 : _min2; \
    })

MI_S32 MI_SYS_CloseFd(MI_S32 s32ChnPortFd);

CamOsTsem_t g_mi_fd_semalock;
int g_mi_fd_table[MI_FD_TABLE_SIZE];
int g_last_fd_index = -1;

MI_MODULE_DEFINE()

__attribute__((constructor)) static void _MI_SYS_InitFdLock(void)
{
    CamOsTsemInit(&g_mi_fd_semalock, 1);
}

MI_S32 MI_SYS_Init(MI_U16 u16SocId)
{
    MI_S32 s32Ret;
    MI_U32 u32Value = 0;

    CamOsTsemInit(&g_mi_fd_semalock, 1);
    s32Ret = MI_SYSCALL(u16SocId, MI_SYS_INIT, &u32Value);

    return s32Ret;
}

MI_S32 MI_SYS_Exit(MI_U16 u16SocId)
{
    MI_S32 s32Ret;
    MI_U32 u32Value = 0;

    s32Ret = MI_SYSCALL(u16SocId, MI_SYS_EXIT, &u32Value);
    CamOsTsemDeinit(&g_mi_fd_semalock);

    return s32Ret;
}

MI_S32 MI_SYS_BindChnPort(MI_U16 u16SocId, MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort,
                          MI_SYS_BindAttr_t *pstBindAttr)
{
    MI_S32 s32Ret;
    MI_SYS_ChnPortArg_t stChnPortArg;

    memset(&stChnPortArg, 0, sizeof(MI_SYS_ChnPortArg_t));
    memcpy(&stChnPortArg.stSrcChnPort, pstSrcChnPort, sizeof(stChnPortArg.stSrcChnPort));
    memcpy(&stChnPortArg.stDstChnPort, pstDstChnPort, sizeof(stChnPortArg.stDstChnPort));
    memcpy(&stChnPortArg.stBindAttr, pstBindAttr, sizeof(stChnPortArg.stBindAttr));

    s32Ret = MI_SYSCALL(u16SocId, MI_SYS_BIND_CHN_PORT, &stChnPortArg);

    return s32Ret;
}

MI_S32 MI_SYS_BindChnPort2(MI_U16 u16SocId, MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort,
                           MI_U32 u32SrcFrmrate, MI_U32 u32DstFrmrate, MI_SYS_BindType_e eBindType,
                           MI_U32 u32BindParam)
{
    MI_S32 s32Ret;
    MI_SYS_ChnPortArg_t stChnPortArg;

    stChnPortArg.stSrcChnPort = *pstSrcChnPort;
    stChnPortArg.stDstChnPort = *pstDstChnPort;
    stChnPortArg.stFrcAttr.eType = E_MI_SYS_FRC_TYPE_PIPELINE;
    stChnPortArg.stFrcAttr.eStrategy = E_MI_SYS_FRC_STRATEGY_BY_PERIOD;
    stChnPortArg.stFrcAttr.u32SrcFrameRate = u32SrcFrmrate;
    stChnPortArg.stFrcAttr.u32DstFrameRate = u32DstFrmrate;
    stChnPortArg.stBindAttr.eBindType = eBindType;
    stChnPortArg.u32BindParam = u32BindParam;

    s32Ret = MI_SYSCALL(u16SocId, MI_SYS_BIND_CHN_PORT2, &stChnPortArg);

    return s32Ret;
}

MI_S32 MI_SYS_UnBindChnPort(MI_U16 u16SocId, MI_SYS_ChnPort_t *pstSrcChnPort, MI_SYS_ChnPort_t *pstDstChnPort)
{
    MI_S32 s32Ret;
    MI_SYS_ChnPortArg_t stChnPortArg;

    memcpy(&stChnPortArg.stSrcChnPort, pstSrcChnPort, sizeof(stChnPortArg.stSrcChnPort));
    memcpy(&stChnPortArg.stDstChnPort, pstDstChnPort, sizeof(stChnPortArg.stDstChnPort));

    s32Ret = MI_SYSCALL(u16SocId, MI_SYS_UNBIND_CHN_PORT, &stChnPortArg);

    return s32Ret;
}

MI_S32 MI_SYS_GetVersion(MI_U16 u16SocId, MI_SYS_Version_t *pstVersion)
{
    MI_S32 s32Ret;

    s32Ret = MI_SYSCALL(u16SocId, MI_SYS_GET_VERSION, pstVersion);

    return s32Ret;
}

MI_S32 MI_SYS_GetCurPts(MI_U16 u16SocId, MI_U64 *pu64Pts)
{
    MI_S32 s32Ret;

    s32Ret = MI_SYSCALL(u16SocId, MI_SYS_GET_CUR_PTS, pu64Pts);

    return s32Ret;
}

MI_S32 MI_SYS_InitPtsBase(MI_U16 u16SocId, MI_U64 u64PtsBase)
{
    MI_S32 s32Ret;

    s32Ret = MI_SYSCALL(u16SocId, MI_SYS_INIT_PTS_BASE, &u64PtsBase);

    return s32Ret;
}

MI_S32 MI_SYS_ReadUuid(MI_U16 u16SocId, MI_U64 *u64Uuid)
{
    MI_S32 s32Ret;

    s32Ret = MI_SYSCALL(u16SocId, MI_SYS_READ_UUID, u64Uuid);

    return s32Ret;
}

MI_S32 MI_SYS_SyncPts(MI_U16 u16SocId, MI_U64 u64Pts)
{
    MI_S32 s32Ret;

    s32Ret = MI_SYSCALL(u16SocId, MI_SYS_SYNC_PTS, &u64Pts);

    return s32Ret;
}

MI_S32 MI_SYS_Mmap(MI_PHY phyAddr, MI_U32 u32Size, void **ppVirtualAddress, MI_BOOL bCache)
{
    MI_S32 s32Ret;
    MI_SYS_Mmap_t stMmap;

    stMmap.phyAddr = phyAddr;
    stMmap.u32Size = u32Size;
    stMmap.bCache = bCache;
    s32Ret = MI_SYSCALL(0, MI_SYS_MMAP, &stMmap);
    *ppVirtualAddress = stMmap.pVirtualAddress;

    return s32Ret;
}

MI_S32 MI_SYS_Munmap(void *pVirtualAddress, MI_U32 u32Size)
{
    MI_S32 s32Ret;
    MI_SYS_Munmap_t stMunmap;

    stMunmap.pVirtualAddress = pVirtualAddress;
    stMunmap.u32Size = u32Size;

    s32Ret = MI_SYSCALL(0, MI_SYS_MUNMAP, &stMunmap);

    return s32Ret;
}

MI_S32 MI_SYS_Va2Pa(void *pVirtualAddress, MI_PHY *pPhyAddr)
{
    MI_S32 s32Ret;
    MI_SYS_VA2PA_t stVA2PA;

    stVA2PA.pVirtualAddress = pVirtualAddress;
    stVA2PA.phyAddr = (MI_PHY)-1;

    s32Ret = MI_SYSCALL(0, MI_SYS_VA2PA, &stVA2PA);
    if (s32Ret == MI_SUCCESS)
    {
        *pPhyAddr = stVA2PA.phyAddr;
    }

    return s32Ret;
}

MI_S32 MI_SYS_SetReg(MI_U16 u16SocId, MI_U32 u32RegAddr, MI_U16 u16Value, MI_U16 u16Mask)
{
    MI_S32 s32Ret;
    MI_SYS_SetReg_t stSetReg;

    stSetReg.u32RegAddr = u32RegAddr;
    stSetReg.u16Value = u16Value;
    stSetReg.u16Mask = u16Mask;

    s32Ret = MI_SYSCALL(u16SocId, MI_SYS_SET_REG, &stSetReg);

    return s32Ret;
}

MI_S32 MI_SYS_GetReg(MI_U16 u16SocId, MI_U32 u32RegAddr, MI_U16 *pu16Value)
{
    MI_S32 s32Ret;
    MI_SYS_GetReg_t stGetReg;

    stGetReg.u32RegAddr = u32RegAddr;

    s32Ret = MI_SYSCALL(u16SocId, MI_SYS_GET_REG, &stGetReg);
    *pu16Value = stGetReg.u16Value;

    return s32Ret;
}

MI_S32 MI_SYS_SetChnMMAConf(MI_U16 u16SocId, MI_ModuleId_e eModId, MI_U32 u32DevId, MI_U32 u32ChnId,
                            MI_U8 *pu8MMAHeapName)
{
    MI_S32 s32Ret;
    MI_SYS_SetChnPortMMAConf_t stMmaConf;
    MI_U32 u32Length;

    stMmaConf.eModId = eModId;
    stMmaConf.u32DevId = u32DevId;
    stMmaConf.u32ChnId = u32ChnId;

    u32Length = strlen((char *)pu8MMAHeapName);
    if (u32Length > sizeof(stMmaConf.u8MMAHeapName) - 1)
    {
        u32Length = sizeof(stMmaConf.u8MMAHeapName) - 1;
    }
    memcpy(stMmaConf.u8MMAHeapName, pu8MMAHeapName, u32Length);
    stMmaConf.u8MMAHeapName[u32Length] = 0;
    s32Ret = MI_SYSCALL(u16SocId, MI_SYS_SET_CHN_MMA_CONF, &stMmaConf);

    return s32Ret;
}

MI_S32 MI_SYS_GetChnMMAConf(MI_U16 u16SocId, MI_ModuleId_e eModId, MI_U32 u32DevId, MI_U32 u32ChnId,
                            void *pu8MMAHeapName, MI_U32 u32Length)
{
    MI_S32 s32Ret;
    MI_SYS_GetChnPortMMAConf_t stMmaConf;

    stMmaConf.eModId = eModId;
    stMmaConf.u32DevId = u32DevId;
    stMmaConf.u32ChnId = u32ChnId;

    stMmaConf.u32Length = u32Length;
    s32Ret = MI_SYSCALL(u16SocId, MI_SYS_GET_CHN_MMA_CONF, &stMmaConf);
    memcpy(pu8MMAHeapName, stMmaConf.u8Data, min(u32Length, sizeof(stMmaConf.u8Data)));

    return s32Ret;
}

MI_S32 MI_SYS_ChnInputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufConf_t *pstBufConf,
                                 MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *pBufHandle, MI_S32 s32TimeOutMs)
{
    MI_S32 s32Ret;
    MI_SYS_ChnInputPortGetBuf_t stChnPortGetBuf;

    memcpy(&stChnPortGetBuf.stChnPort, pstChnPort, sizeof(stChnPortGetBuf.stChnPort));
    memcpy(&stChnPortGetBuf.stBufConf, pstBufConf, sizeof(stChnPortGetBuf.stBufConf));
    stChnPortGetBuf.s32TimeOutMs = s32TimeOutMs;
    stChnPortGetBuf.u32ExtraFlags = MI_SYS_MAP_VA;
    s32Ret = MI_SYSCALL(0, MI_SYS_CHN_INPUT_PORT_GET_BUF, &stChnPortGetBuf);
    *pstBufInfo = stChnPortGetBuf.stBufInfo;
    *pBufHandle = stChnPortGetBuf.BufHandle;

    return s32Ret;
}

MI_S32 MI_SYS_ChnInputPortPutBuf(MI_SYS_BUF_HANDLE bufHandle, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bDropBuf)
{
    MI_S32 s32Ret;
    MI_SYS_ChnInputPortPutBuf_t stChnPortPutBuf;

    stChnPortPutBuf.BufHandle = bufHandle;
    stChnPortPutBuf.stBufInfo = *pstBufInfo;
    stChnPortPutBuf.bDropBuf = bDropBuf;
    s32Ret = MI_SYSCALL(0, MI_SYS_CHN_INPUT_PORT_PUT_BUF, &stChnPortPutBuf);

    return s32Ret;
}

MI_S32 MI_SYS_ChnInputPortGetBufPa(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufConf_t *pstBufConf,
                                   MI_SYS_BufInfo_t *pstBufInfo, MI_SYS_BUF_HANDLE *pBufHandle, MI_S32 s32TimeOutMs)
{
    MI_S32 s32Ret;
    MI_SYS_ChnInputPortGetBuf_t stChnPortGetBuf;

    memcpy(&stChnPortGetBuf.stChnPort, pstChnPort, sizeof(stChnPortGetBuf.stChnPort));
    memcpy(&stChnPortGetBuf.stBufConf, pstBufConf, sizeof(stChnPortGetBuf.stBufConf));
    stChnPortGetBuf.s32TimeOutMs = s32TimeOutMs;
    stChnPortGetBuf.u32ExtraFlags = 0;
    s32Ret = MI_SYSCALL(0, MI_SYS_CHN_INPUT_PORT_GET_BUF, &stChnPortGetBuf);
    *pstBufInfo = stChnPortGetBuf.stBufInfo;
    *pBufHandle = stChnPortGetBuf.BufHandle;

    return s32Ret;
}

MI_S32 MI_SYS_ChnInputPortPutBufPa(MI_SYS_BUF_HANDLE bufHandle, MI_SYS_BufInfo_t *pstBufInfo, MI_BOOL bDropBuf)
{
    MI_S32 s32Ret;
    MI_SYS_ChnInputPortPutBuf_t stChnPortPutBuf;

    stChnPortPutBuf.BufHandle = bufHandle;
    stChnPortPutBuf.stBufInfo = *pstBufInfo;
    stChnPortPutBuf.bDropBuf = bDropBuf;
    s32Ret = MI_SYSCALL(0, MI_SYS_CHN_INPUT_PORT_PUT_BUF, &stChnPortPutBuf);

    return s32Ret;
}

MI_S32 MI_SYS_ChnOutputPortGetBuf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufInfo_t *pstBufInfo,
                                  MI_SYS_BUF_HANDLE *pBufHandle)
{
    MI_S32 s32Ret;
    MI_SYS_ChnOutputPortGetBuf_t stChnPortGetBuf;

    memcpy(&stChnPortGetBuf.stChnPort, pstChnPort, sizeof(stChnPortGetBuf.stChnPort));
    stChnPortGetBuf.u32ExtraFlags = MI_SYS_MAP_VA | MI_SYS_MAP_CPU_READ;
    s32Ret = MI_SYSCALL(0, MI_SYS_CHN_OUTPUT_PORT_GET_BUF, &stChnPortGetBuf);
    *pstBufInfo = stChnPortGetBuf.stBufInfo;
    *pBufHandle = stChnPortGetBuf.BufHandle;

    return s32Ret;
}

MI_S32 MI_SYS_DupBuf(MI_SYS_BUF_HANDLE srcBufHandle, MI_SYS_BUF_HANDLE *pDupTargetBufHandle)
{
    MI_S32 s32Ret;
    MI_SYS_ChnDupBufHandle_t stDupBufHandle;

    stDupBufHandle.srcBufHandle = srcBufHandle;
    stDupBufHandle.dupTargetBufHandle = 0;
    s32Ret = MI_SYSCALL(0, MI_SYS_CHN_DUP_BUF_HANDLE, &stDupBufHandle);
    *pDupTargetBufHandle = stDupBufHandle.dupTargetBufHandle;

    return s32Ret;
}

MI_S32 MI_SYS_ChnOutputPortGetBufPa(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_BufInfo_t *pstBufInfo,
                                    MI_SYS_BUF_HANDLE *pBufHandle)
{
    MI_S32 s32Ret;
    MI_SYS_ChnOutputPortGetBuf_t stChnPortGetBuf;

    memcpy(&stChnPortGetBuf.stChnPort, pstChnPort, sizeof(stChnPortGetBuf.stChnPort));
    stChnPortGetBuf.u32ExtraFlags = 0;
    s32Ret = MI_SYSCALL(0, MI_SYS_CHN_OUTPUT_PORT_GET_BUF, &stChnPortGetBuf);
    *pstBufInfo = stChnPortGetBuf.stBufInfo;
    *pBufHandle = stChnPortGetBuf.BufHandle;

    return s32Ret;
}

MI_S32 MI_SYS_EnableChnOutputPortLowLatency(MI_U16 u16SocId, MI_SYS_ChnPort_t *pstChnPort, MI_BOOL bEnable,
                                            MI_U32 u32Param)
{
    MI_S32 s32Ret;
    MI_SYS_ChnOutputPortLowLatency_t stChnOutputPortLowLatency;

    memset(&stChnOutputPortLowLatency, 0, sizeof(stChnOutputPortLowLatency));
    memcpy(&stChnOutputPortLowLatency.stChnPort, pstChnPort, sizeof(stChnOutputPortLowLatency.stChnPort));
    stChnOutputPortLowLatency.bEnable = bEnable;
    stChnOutputPortLowLatency.u32Param = u32Param;

    s32Ret = MI_SYSCALL(u16SocId, MI_SYS_ENABLE_CHN_OUTPUT_PORT_LOW_LATENCY, &stChnOutputPortLowLatency);

    return s32Ret;
}

MI_S32 MI_SYS_ChnOutputPortPutBuf(MI_SYS_BUF_HANDLE bufHandle)
{
    MI_S32 s32Ret;
    s32Ret = MI_SYSCALL(0, MI_SYS_CHN_OUTPUT_PORT_PUT_BUF, &bufHandle);

    return s32Ret;
}

MI_S32 MI_SYS_ChnOutputPortPutBufPa(MI_SYS_BUF_HANDLE bufHandle)
{
    MI_S32 s32Ret;
    s32Ret = MI_SYSCALL(0, MI_SYS_CHN_OUTPUT_PORT_PUT_BUF, &bufHandle);

    return s32Ret;
}

MI_S32 MI_SYS_SetChnOutputPortDepth(MI_U16 u16SocId, MI_SYS_ChnPort_t *pstChnPort, MI_U32 u32UserFrameDepth,
                                    MI_U32 u32BufQueueDepth)
{
    MI_S32 s32Ret;
    MI_SYS_SetChnOutputPortDepth_t stChnPortDepth;

    memcpy(&stChnPortDepth.stChnPort, pstChnPort, sizeof(stChnPortDepth.stChnPort));
    stChnPortDepth.u32UserFrameDepth = u32UserFrameDepth;
    stChnPortDepth.u32BufQueueDepth = u32BufQueueDepth;

    s32Ret = MI_SYSCALL(u16SocId, MI_SYS_SET_CHN_OUTPUT_PORT_DEPTH, &stChnPortDepth);

    return s32Ret;
}

MI_S32 MI_SYS_GetChnOutputPortDepth(MI_U16 u16SocId, MI_SYS_ChnPort_t *pstChnPort, MI_U32 *pu32UserFrameDepth,
                                    MI_U32 *pu32BufQueueDepth)
{
    MI_S32 s32Ret;
    MI_SYS_GetChnOutputPortDepth_t stChnPortDepth;

    memcpy(&stChnPortDepth.stChnPort, pstChnPort, sizeof(stChnPortDepth.stChnPort));
    s32Ret = MI_SYSCALL(u16SocId, MI_SYS_GET_CHN_OUTPUT_PORT_DEPTH, &stChnPortDepth);

    if (pu32UserFrameDepth)
    {
        *pu32UserFrameDepth = stChnPortDepth.u32UserFrameDepth;
    }
    if (pu32BufQueueDepth)
    {
        *pu32BufQueueDepth = stChnPortDepth.u32BufQueueDepth;
    }

    return s32Ret;
}

MI_S32 MI_SYS_GetFd(MI_SYS_ChnPort_t *pstChnPort, MI_S32 *ps32Fd)
{
    MI_S32 s32Ret;

    MI_SYS_ChnPortFd_t stChnPortFd;
    stChnPortFd.stChnPort = *pstChnPort;

    s32Ret = MI_SYSCALL(0, MI_SYS_GET_FD_FROM_CHN_PORT, &stChnPortFd);
    if (s32Ret != MI_SUCCESS)
    {
        MI_SYS_GetPollData_t stGetPollData;
        stGetPollData.stChnPort = *pstChnPort;
        MI_S32 s32fd;

        s32fd = open("/dev/mi_poll", O_RDWR);
        if (s32fd < 0)
        {
            return MI_ERR_SYS_FAILED;
        }

        s32Ret = MI_SYSCALL(0, MI_SYS_GET_POLL_PRIVATE_DATA, &stGetPollData);
        if (s32Ret != MI_SUCCESS)
        {
            close(s32fd);
            return MI_ERR_SYS_FAILED;
        }

        s32Ret = ioctl(s32fd, 0, stGetPollData.pPrivateData);
        if (s32Ret == MI_SUCCESS)
        {
            stChnPortFd.s32Fd = s32fd;
            s32Ret = MI_SYSCALL(0, MI_SYS_ADD_FD_TO_CHN_PORT, &stChnPortFd);
        }
        if (s32Ret != MI_SUCCESS)
        {
            MI_SYS_CloseFd(s32fd);
            return MI_ERR_SYS_FAILED;
        }
    }

    *ps32Fd = stChnPortFd.s32Fd;

    return MI_SUCCESS;
}

MI_S32 MI_SYS_CloseFd(MI_S32 s32ChnPortFd)
{
    MI_S32 s32Ret;
    s32Ret = MI_SYSCALL(0, MI_SYS_PUT_POLL_PRIVATE_POLL, &s32ChnPortFd);

    if (close(s32ChnPortFd))
    {
        s32Ret |= MI_ERR_SYS_FAILED;
    }

    return s32Ret;
}

MI_S32 MI_SYS_ChnPortInjectBuf(MI_SYS_BUF_HANDLE hBufHandle, MI_SYS_ChnPort_t *pstChnPort)
{
    MI_S32 s32Ret;
    MI_SYS_ChnPortInjectBuf_t stChnBufBlk;

    stChnBufBlk.BufHandle = hBufHandle;
    stChnBufBlk.stChnPort = *pstChnPort;

    s32Ret = MI_SYSCALL(0, MI_SYS_CHN_PORT_INJECT_BUF, &stChnBufBlk);

    return s32Ret;
}

MI_S32 MI_SYS_GetBindbyDest(MI_U16 u16SocId, MI_SYS_ChnPort_t *pstDstChnPort, MI_SYS_ChnPort_t *pstSrcChnPort,
                            MI_SYS_BindType_e *peBindType)
{
    MI_S32 s32Ret;
    MI_SYS_ChnPortArg_t stChnPortArg;

    memcpy(&stChnPortArg.stDstChnPort, pstDstChnPort, sizeof(stChnPortArg.stDstChnPort));

    s32Ret = MI_SYSCALL(u16SocId, MI_SYS_GET_BIND_BY_DEST, &stChnPortArg);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstSrcChnPort, &stChnPortArg.stSrcChnPort, sizeof(stChnPortArg.stSrcChnPort));
        memcpy(peBindType, &stChnPortArg.stBindAttr.eBindType, sizeof(stChnPortArg.stBindAttr.eBindType));
    }

    return s32Ret;
}

MI_S32 MI_SYS_MMA_Alloc(MI_U16 u16SocId, MI_U8 *szMMAHeapName, MI_U32 blkSize, MI_PHY *pu64PhyAddr)
{
    MI_S32 s32Ret;
    MI_SYS_Mma_Alloc_t stMmaAlloc;

    memset(stMmaAlloc.szMMAHeapName, 0, sizeof(stMmaAlloc.szMMAHeapName));
    stMmaAlloc.szBufName = NULL;
    stMmaAlloc.blkSize = blkSize;

    if (szMMAHeapName)
    {
        strncpy((char *)stMmaAlloc.szMMAHeapName, (char *)szMMAHeapName, sizeof(stMmaAlloc.szMMAHeapName) - 1);
    }

    s32Ret = MI_SYSCALL(u16SocId, MI_SYS_MMA_ALLOC, &stMmaAlloc);

    if (s32Ret == MI_SUCCESS)
    {
        *pu64PhyAddr = stMmaAlloc.pu64PhyAddr;
    }

    return s32Ret;
}

MI_S32 MI_SYS_MMA_Free(MI_U16 u16SocId, MI_PHY phyAddr)
{
    MI_S32 s32Ret;
    MI_SYS_Mma_Free_t stMmaFree;

    stMmaFree.phyAddr = phyAddr;

    s32Ret = MI_SYSCALL(u16SocId, MI_SYS_MMA_FREE, &stMmaFree);

    return s32Ret;
}

MI_S32 MI_SYS_FlushInvCache(void *pVirtualAddress, MI_U32 u32Length)
{
    MI_S32 s32Ret;
    MI_SYS_FlushInvCache_t stFlushInvCache;

    stFlushInvCache.pVirtualAddress = pVirtualAddress;
    stFlushInvCache.length = u32Length;

    s32Ret = MI_SYSCALL(0, MI_SYS_FLUSH_INV_CACHE, &stFlushInvCache);

    return s32Ret;
}

MI_S32 MI_SYS_ConfigPrivateMMAPool(MI_U16 u16SocId, MI_SYS_GlobalPrivPoolConfig_t *pstGlobalPrivPoolConf)
{
    MI_SYS_ConfigPrivateHeap_t stConfigMMAHeap;
    MI_S32 s32Ret;
    MI_U32 u32Length;

    memset(&stConfigMMAHeap, 0, sizeof(stConfigMMAHeap));

    stConfigMMAHeap.eInsidePrivatePoolType = pstGlobalPrivPoolConf->eConfigType;
    stConfigMMAHeap.bCreate = pstGlobalPrivPoolConf->bCreate;
    switch (pstGlobalPrivPoolConf->eConfigType)
    {
        case E_MI_SYS_VPE_TO_VENC_PRIVATE_RING_POOL:
            u32Length = strlen((char *)pstGlobalPrivPoolConf->uConfig.stPreVpe2VencRingPrivPoolConfig.u8MMAHeapName);
            if (u32Length)
            {
                if (u32Length > MI_MAX_MMA_HEAP_LENGTH - 1)
                {
                    u32Length = MI_MAX_MMA_HEAP_LENGTH - 1;
                }
                memcpy(stConfigMMAHeap.u8MMAHeapName,
                       pstGlobalPrivPoolConf->uConfig.stPreVpe2VencRingPrivPoolConfig.u8MMAHeapName, u32Length);
            }
            stConfigMMAHeap.u32PrivateHeapSize =
                pstGlobalPrivPoolConf->uConfig.stPreVpe2VencRingPrivPoolConfig.u32VencInputRingPoolStaticSize;
            break;

        case E_MI_SYS_PER_CHN_PRIVATE_POOL:
            u32Length = strlen((char *)pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u8MMAHeapName);
            if (u32Length)
            {
                if (u32Length > MI_MAX_MMA_HEAP_LENGTH - 1)
                {
                    u32Length = MI_MAX_MMA_HEAP_LENGTH - 1;
                }
                memcpy(stConfigMMAHeap.u8MMAHeapName,
                       pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u8MMAHeapName, u32Length);
            }
            stConfigMMAHeap.u32PrivateHeapSize = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u32PrivateHeapSize;

            stConfigMMAHeap.eModule = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.eModule;
            stConfigMMAHeap.u32DevId = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u32Devid;
            stConfigMMAHeap.u32ChnId = pstGlobalPrivPoolConf->uConfig.stPreChnPrivPoolConfig.u32Channel;
            break;

        case E_MI_SYS_PER_DEV_PRIVATE_POOL:
            u32Length = strlen((char *)pstGlobalPrivPoolConf->uConfig.stPreDevPrivPoolConfig.u8MMAHeapName);
            if (u32Length)
            {
                if (u32Length > MI_MAX_MMA_HEAP_LENGTH - 1)
                {
                    u32Length = MI_MAX_MMA_HEAP_LENGTH - 1;
                }
                memcpy(stConfigMMAHeap.u8MMAHeapName,
                       pstGlobalPrivPoolConf->uConfig.stPreDevPrivPoolConfig.u8MMAHeapName, u32Length);
            }
            stConfigMMAHeap.u32PrivateHeapSize = pstGlobalPrivPoolConf->uConfig.stPreDevPrivPoolConfig.u32PrivateHeapSize;

            stConfigMMAHeap.eModule = pstGlobalPrivPoolConf->uConfig.stPreDevPrivPoolConfig.eModule;
            stConfigMMAHeap.u32DevId = pstGlobalPrivPoolConf->uConfig.stPreDevPrivPoolConfig.u32Devid;
            break;

        case E_MI_SYS_PER_CHN_PORT_OUTPUT_POOL:
            u32Length = strlen((char *)pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u8MMAHeapName);
            if (u32Length)
            {
                if (u32Length > MI_MAX_MMA_HEAP_LENGTH - 1)
                {
                    u32Length = MI_MAX_MMA_HEAP_LENGTH - 1;
                }
                memcpy(stConfigMMAHeap.u8MMAHeapName,
                       pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u8MMAHeapName, u32Length);
            }
            stConfigMMAHeap.u32PrivateHeapSize =
                pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u32PrivateHeapSize;

            stConfigMMAHeap.eModule = pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.eModule;
            stConfigMMAHeap.u32DevId = pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u32Devid;
            stConfigMMAHeap.u32ChnId = pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u32Channel;
            stConfigMMAHeap.u32Port = pstGlobalPrivPoolConf->uConfig.stPreChnPortOutputPrivPool.u32Port;
            break;

        case E_MI_SYS_PER_DEV_PRIVATE_RING_POOL:
            u32Length = strlen((char *)pstGlobalPrivPoolConf->uConfig.stpreDevPrivRingPoolConfig.u8MMAHeapName);
            if (u32Length)
            {
                if (u32Length > MI_MAX_MMA_HEAP_LENGTH - 1)
                {
                    u32Length = MI_MAX_MMA_HEAP_LENGTH - 1;
                }
                memcpy(stConfigMMAHeap.u8MMAHeapName,
                       pstGlobalPrivPoolConf->uConfig.stpreDevPrivRingPoolConfig.u8MMAHeapName, u32Length);
            }

            stConfigMMAHeap.eModule = pstGlobalPrivPoolConf->uConfig.stpreDevPrivRingPoolConfig.eModule;
            stConfigMMAHeap.u32DevId = pstGlobalPrivPoolConf->uConfig.stpreDevPrivRingPoolConfig.u32Devid;
            stConfigMMAHeap.u16MaxWidth = pstGlobalPrivPoolConf->uConfig.stpreDevPrivRingPoolConfig.u16MaxWidth;
            stConfigMMAHeap.u16MaxHeight = pstGlobalPrivPoolConf->uConfig.stpreDevPrivRingPoolConfig.u16MaxHeight;
            stConfigMMAHeap.u16RingLine = pstGlobalPrivPoolConf->uConfig.stpreDevPrivRingPoolConfig.u16RingLine;
            break;

        default:
            return MI_ERR_SYS_FAILED;
    }

    s32Ret = MI_SYSCALL(u16SocId, MI_SYS_CONFIG_PRIVATE_MMA_HEAP, &stConfigMMAHeap);

    return s32Ret;
}

MI_S32 MI_SYS_MemsetPa(MI_U16 u16SocId, MI_PHY phyPa, MI_U32 u32Val, MI_U32 u32Lenth)
{
    MI_S32 s32Ret;
    MI_SYS_MemsetPaPara_t stMemsetPa;

    stMemsetPa.phyPa = phyPa;
    stMemsetPa.u32Val = u32Val;
    stMemsetPa.u32Lenth = u32Lenth;

    s32Ret = MI_SYSCALL(u16SocId, MI_SYS_MEMSET_PA, &stMemsetPa);

    return s32Ret;
}

MI_S32 MI_SYS_MemcpyPa(MI_U16 u16SocId, MI_PHY phyDst, MI_PHY phySrc, MI_U32 u32Lenth)
{
    MI_S32 s32Ret;
    MI_SYS_MemcpyPaPara_t stMemcpyPa;

    memset(&stMemcpyPa, 0, sizeof(stMemcpyPa));
    stMemcpyPa.phyDst = phyDst;
    stMemcpyPa.phySrc = phySrc;
    stMemcpyPa.u32Lenth = u32Lenth;

    s32Ret = MI_SYSCALL(u16SocId, MI_SYS_MEMCPY_PA, &stMemcpyPa);

    return s32Ret;
}

MI_S32 MI_SYS_BufFillPa(MI_U16 u16SocId, MI_SYS_FrameData_t *pstBuf, MI_U32 u32Val, MI_SYS_WindowRect_t *pstRect)
{
    MI_S32 s32Ret;
    MI_SYS_BufFillPaPara_t stBufFillPa;

    memset(&stBufFillPa, 0, sizeof(stBufFillPa));
    stBufFillPa.stBuf = *pstBuf;
    stBufFillPa.u32Val = u32Val;
    stBufFillPa.stRect = *pstRect;
    s32Ret = MI_SYSCALL(u16SocId, MI_SYS_BUF_FILL_PA, &stBufFillPa);

    return s32Ret;
}

MI_S32 MI_SYS_BufBlitPa(MI_U16 u16SocId, MI_SYS_FrameData_t *pstDstBuf, MI_SYS_WindowRect_t *pstDstRect,
                        MI_SYS_FrameData_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcRect)
{
    MI_S32 s32Ret;
    MI_SYS_BufBlitPaPara_t stBufBlitPa;

    memcpy(&stBufBlitPa.stDstBuf, pstDstBuf, sizeof(stBufBlitPa.stDstBuf));
    memcpy(&stBufBlitPa.stDstRect, pstDstRect, sizeof(stBufBlitPa.stDstRect));
    memcpy(&stBufBlitPa.stSrcBuf, pstSrcBuf, sizeof(stBufBlitPa.stSrcBuf));
    memcpy(&stBufBlitPa.stSrcRect, pstSrcRect, sizeof(stBufBlitPa.stSrcRect));

    s32Ret = MI_SYSCALL(u16SocId, MI_SYS_BUF_BLIT_PA, &stBufBlitPa);

    return s32Ret;
}

MI_S32 MI_SYS_PrivateDevChnHeapAlloc(MI_U16 u16SocId, MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId,
                                     MI_U8 *pu8BufName, MI_U32 u32blkSize, MI_PHY *pphyAddr, MI_BOOL bTailAlloc)
{
    MI_S32 s32Ret;
    MI_SYS_PrivateDevChnHeapAlloc_t stPrivAlloc;

    memset(&stPrivAlloc, 0, sizeof(stPrivAlloc));

    stPrivAlloc.eModule = eModule;
    stPrivAlloc.u32DevId = u32Devid;
    stPrivAlloc.s32ChnId = s32ChnId;

    if (pu8BufName)
    {
        strncpy((char *)stPrivAlloc.pu8BufName, (char *)pu8BufName, sizeof(stPrivAlloc.pu8BufName) - 1);
    }
    else
    {
        strncpy((char *)stPrivAlloc.pu8BufName, "app-privAlloc", sizeof(stPrivAlloc.pu8BufName) - 1);
    }

    stPrivAlloc.pu8MmaName = NULL;
    stPrivAlloc.u32BlkSize = u32blkSize;
    stPrivAlloc.bTailAlloc = bTailAlloc;

    s32Ret = MI_SYSCALL(u16SocId, MI_SYS_PRIVATE_DEV_CHN_HEAP_ALLOC, &stPrivAlloc);
    if (s32Ret == MI_SUCCESS)
    {
        *pphyAddr = stPrivAlloc.phyAddr;
    }

    return s32Ret;
}

MI_S32 MI_SYS_PrivateDevChnHeapFree(MI_U16 u16SocId, MI_ModuleId_e eModule, MI_U32 u32Devid, MI_S32 s32ChnId,
                                    MI_PHY phyAddr)
{
    MI_S32 s32Ret;
    MI_SYS_PrivateDevChnHeapFree_t stPrivFree;

    stPrivFree.eModule = eModule;
    stPrivFree.u32DevId = u32Devid;
    stPrivFree.s32ChnId = s32ChnId;
    stPrivFree.phyAddr = phyAddr;

    s32Ret = MI_SYSCALL(u16SocId, MI_SYS_PRIVATE_DEV_CHN_HEAP_FREE, &stPrivFree);

    return s32Ret;
}

MI_S32 MI_SYS_SetChnOutputPortUserFrc(MI_SYS_ChnPort_t *pstChnPort, MI_U32 u32SrcFrmrate, MI_U32 u32DstFrmrate)
{
    MI_S32 s32Ret;
    MI_SYS_ChnPortArg_t stChnPortArg;

    memset(&stChnPortArg, 0, sizeof(MI_SYS_ChnPortArg_t));
    memcpy(&stChnPortArg.stDstChnPort, pstChnPort, sizeof(stChnPortArg.stDstChnPort));
    stChnPortArg.stFrcAttr.u32SrcFrameRate = u32SrcFrmrate;
    stChnPortArg.stFrcAttr.u32DstFrameRate = u32DstFrmrate;
    s32Ret = MI_SYSCALL(0, MI_SYS_SET_CHN_OUTPUT_PORT_USER_FRC, &stChnPortArg);

    return s32Ret;
}

MI_S32 MI_SYS_SetChnOutputPortBufExtConf(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_S32 s32Ret;
    MI_SYS_SetOutputPortBufExtConf_t stPortBufExtConf;

    memcpy(&stPortBufExtConf.stDstChnPort, pstChnPort, sizeof(stPortBufExtConf.stDstChnPort));
    memcpy(&stPortBufExtConf.pstBufExtraConf, pstBufExtraConf, sizeof(stPortBufExtConf.pstBufExtraConf));
    s32Ret = MI_SYSCALL(0, MI_SYS_SET_CHN_OUTPUT_PORT_BUF_EXT_CONF, &stPortBufExtConf);

    return s32Ret;
}

MI_S32 MI_SYS_SetChnInputPortFrc(MI_SYS_ChnPort_t *pstChnPort, MI_SYS_ChnPortFrcAttr_t *pstFrcAttr)
{
    MI_S32 s32Ret;
    MI_SYS_ChnPortArg_t stChnPortArg;

    memset(&stChnPortArg, 0, sizeof(MI_SYS_ChnPortArg_t));
    memcpy(&stChnPortArg.stDstChnPort, pstChnPort, sizeof(stChnPortArg.stDstChnPort));
    memcpy(&stChnPortArg.stFrcAttr, pstFrcAttr, sizeof(stChnPortArg.stFrcAttr));
    s32Ret = MI_SYSCALL(0, MI_SYS_SET_CHN_INPUT_PORT_FRC, &stChnPortArg);

    return s32Ret;
}
