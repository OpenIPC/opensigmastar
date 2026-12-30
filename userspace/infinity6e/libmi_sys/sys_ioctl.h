#ifndef _SYS_IOCTL_H_
#define _SYS_IOCTL_H_

#include <sys/ioctl.h>

typedef struct MI_SYS_ChnPortArg_s
{
    MI_SYS_ChnPort_t stSrcChnPort;
    MI_SYS_ChnPort_t stDstChnPort;
    MI_U32 u32SrcFrmrate;
    MI_U32 u32DstFrmrate;
    MI_SYS_BindType_e eBindType;
    MI_U32 u32BindParam;
} MI_SYS_ChnPortArg_t;

typedef struct MI_SYS_Mmap_s
{
    MI_BOOL bCache;
    MI_U32 u32Size;
    void *pVirtualAddress;
    MI_PHY phyAddr;
} MI_SYS_Mmap_t;

typedef struct MI_SYS_Munmap_s
{
    void *pVirtualAddress;
    MI_U32 u32Size;
} MI_SYS_Munmap_t;

typedef struct MI_SYS_VA_PA_s
{
    void *pVirtualAddress;
    MI_PHY phyAddr;
} MI_SYS_VA2PA_t;

typedef struct MI_SYS_SetReg_s
{
    MI_U32 u32RegAddr;
    MI_U16 u16Value;
    MI_U16 u16Mask;
} MI_SYS_SetReg_t;

typedef struct MI_SYS_GetReg_s
{
    MI_U32 u32RegAddr;
    MI_U16 u16Value;
} MI_SYS_GetReg_t;

typedef struct MI_SYS_SetChnPortMMAConf_s
{
    MI_ModuleId_e eModId;
    MI_U32 u32DevId;
    MI_U32 u32ChnId;
    MI_U8 u8MMAHeapName[64];
} MI_SYS_SetChnPortMMAConf_t;

typedef struct MI_SYS_GetChnPortMMAConf_s
{
    MI_ModuleId_e eModId;
    MI_U32 u32DevId;
    MI_U32 u32ChnId;
    MI_U8 u8Data[64];
    MI_U32 u32Length;
} MI_SYS_GetChnPortMMAConf_t;

typedef struct MI_SYS_ChnInputPortGetBuf_s
{
    MI_SYS_ChnPort_t stChnPort;
    MI_SYS_BufConf_t stBufConf;
    MI_SYS_BufInfo_t stBufInfo;
    MI_SYS_BUF_HANDLE BufHandle;
    MI_S32 s32TimeOutMs;
    MI_U32 u32ExtraFlags;
} MI_SYS_ChnInputPortGetBuf_t;

typedef struct MI_SYS_ChnInputPortPutBuf_s
{
    MI_SYS_BUF_HANDLE BufHandle;
    MI_SYS_BufInfo_t stBufInfo;
    MI_BOOL bDropBuf;
} MI_SYS_ChnInputPortPutBuf_t;

typedef struct MI_SYS_ChnOutputPortGetBuf_s
{
    MI_SYS_ChnPort_t stChnPort;
    MI_SYS_BufInfo_t stBufInfo;
    MI_SYS_BUF_HANDLE BufHandle;
    MI_U32 u32TimeoutMs;
    MI_U32 u32ExtraFlags;
} MI_SYS_ChnOutputPortGetBuf_t;

typedef struct MI_SYS_SetChnOutputPortDepth_s
{
    MI_SYS_ChnPort_t stChnPort;
    MI_U32 u32UserFrameDepth;
    MI_U32 u32BufQueueDepth;
} MI_SYS_SetChnOutputPortDepth_t;

typedef struct MI_SYS_GetChnOutputPortDepth_s
{
    MI_SYS_ChnPort_t stChnPort;
    MI_U32 u32UserFrameDepth;
    MI_U32 u32BufQueueDepth;
} MI_SYS_GetChnOutputPortDepth_t;

typedef struct MI_SYS_ChnPortInjectBuf_s
{
    MI_SYS_BUF_HANDLE BufHandle;
    MI_SYS_ChnPort_t stChnPort;
} MI_SYS_ChnPortInjectBuf_t;

typedef struct MI_SYS_Mma_Alloc_s
{
    char szMMAHeapName[32];
    char *szBufName;
    unsigned int blkSize;
    long long unsigned int pu64PhyAddr;
} MI_SYS_Mma_Alloc_t;

typedef struct MI_SYS_Mma_Free_s
{
    MI_PHY phyAddr;
} MI_SYS_Mma_Free_t;

typedef struct MI_SYS_FlushInvCache_s
{
    void *pVirtualAddress;
    long unsigned int length;
} MI_SYS_FlushInvCache_t;

typedef struct MI_SYS_ConfDevPubPools_s
{
    MI_ModuleId_e eModule;
    MI_U32 u32DevId;
    MI_VB_PoolListConf_t stPoolListConf;
} MI_SYS_ConfDevPubPools_t;

typedef struct MI_SYS_RelDevPubPools_t
{
    MI_ModuleId_e eModule;
    MI_U32 u32DevId;
} MI_SYS_RelDevPubPools_t;

typedef struct MI_SYS_ConfGloPubPools_s
{
    MI_VB_PoolListConf_t stPoolListConf;
} MI_SYS_ConfGloPubPools_t;

typedef struct MI_SYS_GetPollData_s
{
    MI_SYS_ChnPort_t stChnPort;
    void *pPrivateData;
} MI_SYS_GetPollData_t;

typedef struct MI_SYS_ChnPort_Fd_s
{
    MI_SYS_ChnPort_t stChnPort;
    MI_S32 s32Fd;
} MI_SYS_ChnPort_Fd_t;

typedef struct MI_SYS_ConfigPrivateHeap_s
{
    MI_SYS_InsidePrivatePoolType_e eInsidePrivatePoolType;
    MI_ModuleId_e eModule;
    MI_BOOL bCreate;
    MI_U32 u32DevId;
    MI_U32 u32ChnId;
    MI_U32 u32Port;
    MI_U32 u32PrivateHeapSize;
    MI_U8 u8MMAHeapName[32];
} MI_SYS_ConfigPrivateHeap_t;

typedef struct MI_SYS_MemsetPaPara_s
{
    MI_PHY phyPa;
    MI_U32 u32Val;
    MI_U32 u32Lenth;
} MI_SYS_MemsetPaPara_t;

typedef struct MI_SYS_MemcpyPaPara_s
{
    MI_PHY phyDst;
    MI_PHY phySrc;
    MI_U32 u32Lenth;
} MI_SYS_MemcpyPaPara_t;

typedef struct MI_SYS_BufFillPaPara_s
{
    MI_SYS_FrameData_t stBuf;
    MI_U32 u32Val;
    MI_SYS_WindowRect_t stRect;
} MI_SYS_BufFillPaPara_t;

typedef struct MI_SYS_BufBlitPaPara_s
{
    MI_SYS_FrameData_t stDstBuf;
    MI_SYS_WindowRect_t stDstRect;
    MI_SYS_FrameData_t stSrcBuf;
    MI_SYS_WindowRect_t stSrcRect;
} MI_SYS_BufBlitPaPara_t;

typedef struct MI_SYS_PrivateDevChnHeapAlloc_s
{
    MI_U8 pu8BufName[32];
    MI_U8 *pu8MmaName;
    MI_U32 u32BlkSize;
    MI_PHY phyAddr;
    MI_ModuleId_e eModule;
    MI_U32 u32DevId;
    MI_S32 s32ChnId;
    MI_BOOL bTailAlloc;
} MI_SYS_PrivateDevChnHeapAlloc_t;

typedef struct MI_SYS_PrivateDevChnHeapFree_s
{
    MI_PHY phyAddr;
    MI_ModuleId_e eModule;
    MI_U32 u32DevId;
    MI_S32 s32ChnId;
} MI_SYS_PrivateDevChnHeapFree_t;

typedef struct MI_SYS_ChnOutputPortLowLatency_s
{
    MI_SYS_ChnPort_t stChnPort;
    MI_BOOL bEnable;
    MI_U32 u32Param;
} MI_SYS_ChnOutputPortLowLatency_t;

typedef struct MI_SYS_ChnDupBufHandle_s
{
    MI_SYS_BUF_HANDLE srcBufHandle;
    MI_SYS_BUF_HANDLE dupTargetBufHandle;
} MI_SYS_ChnDupBufHandle_t;

#define MI_SYS_INIT                               _IOR('i', 0, MI_U32)
#define MI_SYS_EXIT                               _IOR('i', 1, MI_U32)
#define MI_SYS_BIND_CHN_PORT                      _IOW('i', 2, MI_SYS_ChnPortArg_t)
#define MI_SYS_BIND_CHN_PORT2                     _IOW('i', 3, MI_SYS_ChnPortArg_t)
#define MI_SYS_UN_BIND_CHN_PORT                   _IOW('i', 4, MI_SYS_ChnPortArg_t)
#define MI_SYS_GET_BINDBY_DEST                    _IOWR('i', 5, MI_SYS_ChnPortArg_t)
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
#define MI_SYS_GET_POLL_PRIVATE_POLL              _IOWR('i', 23, MI_SYS_GetPollData_t)
#define MI_SYS_PUT_POLL_PRIVATE_POLL              _IOW('i', 24, MI_S32)
#define MI_SYS_GET_FD_FROM_CHN_PORT               _IOWR('i', 25, MI_SYS_ChnPort_Fd_t)
#define MI_SYS_SET_FD_TO_CHN_PORT                 _IOW('i', 26, MI_SYS_ChnPort_Fd_t)
#define MI_SYS_CHN_PORT_INJECT_BUF                _IOW('i', 27, MI_SYS_ChnPortInjectBuf_t)
#define MI_SYS_MMA_ALLOC                          _IOWR('i', 28, MI_SYS_Mma_Alloc_t)
#define MI_SYS_MMA_FREE                           _IOW('i', 29, MI_SYS_Mma_Free_t)
#define MI_SYS_FLUSH_INV_CACHE                    _IOW('i', 30, MI_SYS_FlushInvCache_t)
#define MI_SYS_CONF_DEV_PUB_POOLS                 _IOW('i', 31, MI_SYS_ConfDevPubPools_t)
#define MI_SYS_RELEASE_DEV_PUB_POOLS              _IOW('i', 32, MI_SYS_RelDevPubPools_t)
#define MI_SYS_CONF_GLO_PUB_POOLS                 _IOW('i', 33, MI_SYS_ConfGloPubPools_t)
#define MI_SYS_RELEASE_GLO_PUB_POOLS              _IOW('i', 34, MI_U32)
#define MI_SYS_SET_VDEC_USE_VB_POOL_FLAG          _IOR('i', 35, MI_U32)
#define MI_SYS_READ_UUID                          _IOR('i', 36, MI_U64)
#define MI_SYS_CONFIG_PRIVATE_MMA_POOL            _IOW('i', 37, MI_SYS_ConfigPrivateHeap_t)
#define MI_SYS_MEMSET_PA                          _IOW('i', 38, MI_SYS_MemsetPaPara_t)
#define MI_SYS_MEMCPY_PA                          _IOW('i', 39, MI_SYS_MemcpyPaPara_t)
#define MI_SYS_BUF_FILL_PA                        _IOW('i', 40, MI_SYS_BufFillPaPara_t)
#define MI_SYS_BUF_BLIT_PA                        _IOW('i', 41, MI_SYS_BufBlitPaPara_t)
#define MI_SYS_PRIVATE_DEV_CHN_HEAP_ALLOC         _IOWR('i', 42, MI_SYS_PrivateDevChnHeapAlloc_t)
#define MI_SYS_PRIVATE_DEV_CHN_HEAP_FREE          _IOW('i', 43, MI_SYS_PrivateDevChnHeapFree_t)
#define MI_SYS_ENABLE_CHN_OUTPUT_PORT_LOW_LATENCY _IOW('i', 44, MI_SYS_ChnOutputPortLowLatency_t)
#define MI_SYS_DUP_BUF                            _IOWR('i', 45, MI_SYS_ChnDupBufHandle_t)
#define MI_SYS_SET_CHN_OUTPUT_PORT_USER_FRC       _IOW('i', 46, MI_SYS_ChnPortArg_t)

#endif
