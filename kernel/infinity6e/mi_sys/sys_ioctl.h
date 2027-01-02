#ifndef _SYS_IOCTL_H_
#define _SYS_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"

struct MI_SYS_ChnPortArg_s
{
    MI_SYS_ChnPort_t stSrcChnPort;
    MI_SYS_ChnPort_t stDstChnPort;
    MI_U32 u32SrcFrmrate;
    MI_U32 u32DstFrmrate;
    MI_SYS_BindType_e eBindType;
    MI_U32 u32BindParam;
};

typedef struct MI_SYS_ChnPortArg_s MI_SYS_ChnPortArg_t;

struct MI_SYS_Mmap_s
{
    MI_BOOL bCache;
    MI_U32 u32Size;
    void *pVirtualAddress;
    MI_PHY phyAddr;
};

typedef struct MI_SYS_Mmap_s MI_SYS_Mmap_t;

struct MI_SYS_Munmap_s
{
    void *pVirtualAddress;
    MI_U32 u32Size;
};

typedef struct MI_SYS_Munmap_s MI_SYS_Munmap_t;

struct MI_SYS_VA_PA_s
{
    void *pVirtualAddress;
    MI_PHY phyAddr;
};

typedef struct MI_SYS_VA_PA_s MI_SYS_VA2PA_t;

struct MI_SYS_SetReg_s
{
    MI_U32 u32RegAddr;
    MI_U16 u16Value;
    MI_U16 u16Mask;
};

typedef struct MI_SYS_SetReg_s MI_SYS_SetReg_t;

struct MI_SYS_GetReg_s
{
    MI_U32 u32RegAddr;
    MI_U16 u16Value;
};

typedef struct MI_SYS_GetReg_s MI_SYS_GetReg_t;

struct MI_SYS_SetChnPortMMAConf_s
{
    MI_ModuleId_e eModId;
    MI_U32 u32DevId;
    MI_U32 u32ChnId;
    MI_U8 u8MMAHeapName[64];
};

typedef struct MI_SYS_SetChnPortMMAConf_s MI_SYS_SetChnPortMMAConf_t;

struct MI_SYS_GetChnPortMMAConf_s
{
    MI_ModuleId_e eModId;
    MI_U32 u32DevId;
    MI_U32 u32ChnId;
    MI_U8 u8Data[64];
    MI_U32 u32Length;
};

typedef struct MI_SYS_GetChnPortMMAConf_s MI_SYS_GetChnPortMMAConf_t;

struct MI_SYS_ChnInputPortGetBuf_s
{
    MI_SYS_ChnPort_t stChnPort;
    MI_SYS_BufConf_t stBufConf;
    MI_SYS_BufInfo_t stBufInfo;
    MI_SYS_BUF_HANDLE BufHandle;
    MI_S32 s32TimeOutMs;
    MI_U32 u32ExtraFlags;
};

typedef struct MI_SYS_ChnInputPortGetBuf_s MI_SYS_ChnInputPortGetBuf_t;

struct MI_SYS_ChnInputPortPutBuf_s
{
    MI_SYS_BUF_HANDLE BufHandle;
    MI_SYS_BufInfo_t stBufInfo;
    MI_BOOL bDropBuf;
};

typedef struct MI_SYS_ChnInputPortPutBuf_s MI_SYS_ChnInputPortPutBuf_t;

struct MI_SYS_ChnOutputPortGetBuf_s
{
    MI_SYS_ChnPort_t stChnPort;
    MI_SYS_BufInfo_t stBufInfo;
    MI_SYS_BUF_HANDLE BufHandle;
    MI_U32 u32TimeoutMs;
    MI_U32 u32ExtraFlags;
};

typedef struct MI_SYS_ChnOutputPortGetBuf_s MI_SYS_ChnOutputPortGetBuf_t;

struct MI_SYS_SetChnOutputPortDepth_s
{
    MI_SYS_ChnPort_t stChnPort;
    MI_U32 u32UserFrameDepth;
    MI_U32 u32BufQueueDepth;
};

typedef struct MI_SYS_SetChnOutputPortDepth_s MI_SYS_SetChnOutputPortDepth_t;

struct MI_SYS_GetChnOutputPortDepth_s
{
    MI_SYS_ChnPort_t stChnPort;
    MI_U32 u32UserFrameDepth;
    MI_U32 u32BufQueueDepth;
};

typedef struct MI_SYS_GetChnOutputPortDepth_s MI_SYS_GetChnOutputPortDepth_t;

struct MI_SYS_ChnPortInjectBuf_s
{
    MI_SYS_BUF_HANDLE BufHandle;
    MI_SYS_ChnPort_t stChnPort;
};

typedef struct MI_SYS_ChnPortInjectBuf_s MI_SYS_ChnPortInjectBuf_t;

struct MI_SYS_Mma_Alloc_s
{
    char szMMAHeapName[32];
    char *szBufName;
    unsigned int blkSize;
    long long unsigned int pu64PhyAddr;
};

typedef struct MI_SYS_Mma_Alloc_s MI_SYS_Mma_Alloc_t;

struct MI_SYS_Mma_Free_s
{
    MI_PHY phyAddr;
};

typedef struct MI_SYS_Mma_Free_s MI_SYS_Mma_Free_t;

struct MI_SYS_FlushInvCache_s
{
    void *pVirtualAddress;
    long unsigned int length;
};

typedef struct MI_SYS_FlushInvCache_s MI_SYS_FlushInvCache_t;

struct MI_SYS_ConfDevPubPools_s
{
    MI_ModuleId_e eModule;
    MI_U32 u32DevId;
    MI_VB_PoolListConf_t stPoolListConf;
};

typedef struct MI_SYS_ConfDevPubPools_s MI_SYS_ConfDevPubPools_t;

struct MI_SYS_RelDevPubPools_t
{
    MI_ModuleId_e eModule;
    MI_U32 u32DevId;
};

typedef struct MI_SYS_RelDevPubPools_t MI_SYS_RelDevPubPools_t;

struct MI_SYS_ConfGloPubPools_s
{
    MI_VB_PoolListConf_t stPoolListConf;
};

typedef struct MI_SYS_ConfGloPubPools_s MI_SYS_ConfGloPubPools_t;

struct MI_SYS_GetPollData_s
{
    MI_SYS_ChnPort_t stChnPort;
    void *pPrivateData;
};

typedef struct MI_SYS_GetPollData_s MI_SYS_GetPollData_t;

struct MI_SYS_ChnPort_Fd_s
{
    MI_SYS_ChnPort_t stChnPort;
    MI_S32 s32Fd;
};

typedef struct MI_SYS_ChnPort_Fd_s MI_SYS_ChnPort_Fd_t;

struct MI_SYS_ConfigPrivateHeap_s
{
    MI_SYS_InsidePrivatePoolType_e eInsidePrivatePoolType;
    MI_ModuleId_e eModule;
    MI_BOOL bCreate;
    MI_U32 u32DevId;
    MI_U32 u32ChnId;
    MI_U32 u32Port;
    MI_U32 u32PrivateHeapSize;
    MI_U8 u8MMAHeapName[32];
};

typedef struct MI_SYS_ConfigPrivateHeap_s MI_SYS_ConfigPrivateHeap_t;

struct MI_SYS_MemsetPaPara_s
{
    MI_PHY phyPa;
    MI_U32 u32Val;
    MI_U32 u32Lenth;
};

typedef struct MI_SYS_MemsetPaPara_s MI_SYS_MemsetPaPara_t;

struct MI_SYS_MemcpyPaPara_s
{
    MI_PHY phyDst;
    MI_PHY phySrc;
    MI_U32 u32Lenth;
};

typedef struct MI_SYS_MemcpyPaPara_s MI_SYS_MemcpyPaPara_t;

struct MI_SYS_BufFillPaPara_s
{
    MI_SYS_FrameData_t stBuf;
    MI_U32 u32Val;
    MI_SYS_WindowRect_t stRect;
};

typedef struct MI_SYS_BufFillPaPara_s MI_SYS_BufFillPaPara_t;

struct MI_SYS_BufBlitPaPara_s
{
    MI_SYS_FrameData_t stDstBuf;
    MI_SYS_WindowRect_t stDstRect;
    MI_SYS_FrameData_t stSrcBuf;
    MI_SYS_WindowRect_t stSrcRect;
};

typedef struct MI_SYS_BufBlitPaPara_s MI_SYS_BufBlitPaPara_t;

struct MI_SYS_PrivateDevChnHeapAlloc_s
{
    MI_U8 pu8BufName[32];
    MI_U8 *pu8MmaName;
    MI_U32 u32BlkSize;
    MI_PHY phyAddr;
    MI_ModuleId_e eModule;
    MI_U32 u32DevId;
    MI_S32 s32ChnId;
    MI_BOOL bTailAlloc;
};

typedef struct MI_SYS_PrivateDevChnHeapAlloc_s MI_SYS_PrivateDevChnHeapAlloc_t;

struct MI_SYS_PrivateDevChnHeapFree_s
{
    MI_PHY phyAddr;
    MI_ModuleId_e eModule;
    MI_U32 u32DevId;
    MI_S32 s32ChnId;
};

typedef struct MI_SYS_PrivateDevChnHeapFree_s MI_SYS_PrivateDevChnHeapFree_t;

struct MI_SYS_ChnOutputPortLowLatency_s
{
    MI_SYS_ChnPort_t stChnPort;
    MI_BOOL bEnable;
    MI_U32 u32Param;
};

typedef struct MI_SYS_ChnOutputPortLowLatency_s MI_SYS_ChnOutputPortLowLatency_t;

struct MI_SYS_ChnDupBufHandle_s
{
    MI_SYS_BUF_HANDLE srcBufHandle;
    MI_SYS_BUF_HANDLE dupTargetBufHandle;
};

typedef struct MI_SYS_ChnDupBufHandle_s MI_SYS_ChnDupBufHandle_t;

typedef enum
{
    E_MI_SYS_CMD_INIT = 0,
    E_MI_SYS_CMD_EXIT,
    E_MI_SYS_CMD_BIND_CHN_PORT,
    E_MI_SYS_CMD_BIND_CHN_PORT2,
    E_MI_SYS_CMD_UNBIND_CHN_PORT,
    E_MI_SYS_CMD_GET_BIND_BY_DEST,
    E_MI_SYS_CMD_GET_VERSION,
    E_MI_SYS_CMD_GET_CUR_PTS,
    E_MI_SYS_CMD_INIT_PTS_BASE,
    E_MI_SYS_CMD_SYNC_PTS,
    E_MI_SYS_CMD_MMAP,
    E_MI_SYS_CMD_MUNMAP,
    E_MI_SYS_CMD_VA2PA,
    E_MI_SYS_CMD_SET_REG,
    E_MI_SYS_CMD_GET_REG,
    E_MI_SYS_CMD_SET_CHN_MMA_CONF,
    E_MI_SYS_CMD_GET_CHN_MMA_CONF,
    E_MI_SYS_CMD_CHN_INPUT_PORT_GET_BUF,
    E_MI_SYS_CMD_CHN_INPUT_PORT_PUT_BUF,
    E_MI_SYS_CMD_CHN_OUTPUT_PORT_GET_BUF,
    E_MI_SYS_CMD_CHN_OUTPUT_PORT_PUT_BUF,
    E_MI_SYS_CMD_SET_CHN_OUTPUT_PORT_DEPTH,
    E_MI_SYS_CMD_GET_CHN_OUTPUT_PORT_DEPTH,
    E_MI_SYS_CMD_GET_POLL_PRIVATE_POLL,
    E_MI_SYS_CMD_PUT_POLL_PRIVATE_POLL,
    E_MI_SYS_CMD_GET_FD_FROM_CHN_PORT,
    E_MI_SYS_CMD_SET_FD_TO_CHN_PORT,
    E_MI_SYS_CMD_CHN_PORT_INJECT_BUF,
    E_MI_SYS_CMD_MMA_ALLOC,
    E_MI_SYS_CMD_MMA_FREE,
    E_MI_SYS_CMD_FLUSH_INV_CACHE,
    E_MI_SYS_CMD_CONF_DEV_PUB_POOLS,
    E_MI_SYS_CMD_REL_DEV_PUB_POOLS,
    E_MI_SYS_CMD_CONF_GLO_PUB_POOLS,
    E_MI_SYS_CMD_REL_GLO_PUB_POOLS,
    E_MI_SYS_CMD_SET_VDEC_USE_VBPOOL_FLAG,
    E_MI_SYS_CMD_READ_UUID,
    E_MI_SYS_CMD_CONFIG_PRIVATE_MMA_HEAP,
    E_MI_SYS_CMD_MEMSET_PA,
    E_MI_SYS_CMD_MEMCPY_PA,
    E_MI_SYS_CMD_BUF_FILL_PA,
    E_MI_SYS_CMD_BUF_BLIT_PA,
    E_MI_SYS_CMD_PRIVATE_DEV_CHN_HEAP_ALLOC,
    E_MI_SYS_CMD_PRIVATE_DEV_CHN_HEAP_FREE,
    E_MI_SYS_CMD_ENABLE_CHN_OUTPUT_PORT_LOW_LATENCY,
    E_MI_SYS_CMD_CHN_DUP_BUF_HANDLE,
    E_MI_SYS_CMD_SET_CHN_OUTPUT_PORT_USER_FRC,
    E_MI_SYS_CMD_MAX,
} MI_SYS_CMD_e;

#define MI_SYS_IOCTL_MAGIC 'i'
#define MI_SYS_INIT _IOR(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_INIT, MI_U32)
#define MI_SYS_EXIT _IOR(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_EXIT, MI_U32)
#define MI_SYS_BIND_CHN_PORT _IOW(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_BIND_CHN_PORT, MI_SYS_ChnPortArg_t)
#define MI_SYS_BIND_CHN_PORT2 _IOW(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_BIND_CHN_PORT2, MI_SYS_ChnPortArg_t)
#define MI_SYS_UNBIND_CHN_PORT _IOW(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_UNBIND_CHN_PORT, MI_SYS_ChnPortArg_t)
#define MI_SYS_GET_BIND_BY_DEST _IOWR(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_GET_BIND_BY_DEST, MI_SYS_ChnPortArg_t)
#define MI_SYS_GET_VERSION _IOR(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_GET_VERSION, MI_SYS_Version_t)
#define MI_SYS_GET_CUR_PTS _IOR(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_GET_CUR_PTS, MI_U64)
#define MI_SYS_INIT_PTS_BASE _IOW(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_INIT_PTS_BASE, MI_U64)
#define MI_SYS_SYNC_PTS _IOW(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_SYNC_PTS, MI_U64)
#define MI_SYS_MMAP _IOWR(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_MMAP, MI_SYS_Mmap_t)
#define MI_SYS_MUNMAP _IOW(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_MUNMAP, MI_SYS_Munmap_t)
#define MI_SYS_VA2PA _IOWR(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_VA2PA, MI_SYS_VA2PA_t)
#define MI_SYS_SET_REG _IOW(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_SET_REG, MI_SYS_SetReg_t)
#define MI_SYS_GET_REG _IOWR(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_GET_REG, MI_SYS_GetReg_t)
#define MI_SYS_SET_CHN_MMA_CONF _IOW(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_SET_CHN_MMA_CONF, MI_SYS_SetChnPortMMAConf_t)
#define MI_SYS_GET_CHN_MMA_CONF _IOWR(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_GET_CHN_MMA_CONF, MI_SYS_GetChnPortMMAConf_t)
#define MI_SYS_CHN_INPUT_PORT_GET_BUF _IOWR(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_CHN_INPUT_PORT_GET_BUF, MI_SYS_ChnInputPortGetBuf_t)
#define MI_SYS_CHN_INPUT_PORT_PUT_BUF _IOW(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_CHN_INPUT_PORT_PUT_BUF, MI_SYS_ChnInputPortPutBuf_t)
#define MI_SYS_CHN_OUTPUT_PORT_GET_BUF _IOWR(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_CHN_OUTPUT_PORT_GET_BUF, MI_SYS_ChnOutputPortGetBuf_t)
#define MI_SYS_CHN_OUTPUT_PORT_PUT_BUF _IOW(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_CHN_OUTPUT_PORT_PUT_BUF, MI_SYS_BUF_HANDLE)
#define MI_SYS_SET_CHN_OUTPUT_PORT_DEPTH _IOW(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_SET_CHN_OUTPUT_PORT_DEPTH, MI_SYS_SetChnOutputPortDepth_t)
#define MI_SYS_GET_CHN_OUTPUT_PORT_DEPTH _IOWR(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_GET_CHN_OUTPUT_PORT_DEPTH, MI_SYS_GetChnOutputPortDepth_t)
#define MI_SYS_GET_POLL_PRIVATE_POLL _IOWR(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_GET_POLL_PRIVATE_POLL, MI_SYS_GetPollData_t)
#define MI_SYS_PUT_POLL_PRIVATE_POLL _IOW(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_PUT_POLL_PRIVATE_POLL, MI_S32)
#define MI_SYS_GET_FD_FROM_CHN_PORT _IOWR(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_GET_FD_FROM_CHN_PORT, MI_SYS_ChnPort_Fd_t)
#define MI_SYS_SET_FD_TO_CHN_PORT _IOW(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_SET_FD_TO_CHN_PORT, MI_SYS_ChnPort_Fd_t)
#define MI_SYS_CHN_PORT_INJECT_BUF _IOW(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_CHN_PORT_INJECT_BUF, MI_SYS_ChnPortInjectBuf_t)
#define MI_SYS_MMA_ALLOC _IOWR(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_MMA_ALLOC, MI_SYS_Mma_Alloc_t)
#define MI_SYS_MMA_FREE _IOW(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_MMA_FREE, MI_SYS_Mma_Free_t)
#define MI_SYS_FLUSH_INV_CACHE _IOW(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_FLUSH_INV_CACHE, MI_SYS_FlushInvCache_t)
#define MI_SYS_READ_UUID _IOR(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_READ_UUID, MI_U64)
#define MI_SYS_CONFIG_PRIVATE_MMA_HEAP _IOW(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_CONFIG_PRIVATE_MMA_HEAP, MI_SYS_ConfigPrivateHeap_t)
#define MI_SYS_MEMSET_PA _IOW(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_MEMSET_PA, MI_SYS_MemsetPaPara_t)
#define MI_SYS_MEMCPY_PA _IOW(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_MEMCPY_PA, MI_SYS_MemcpyPaPara_t)
#define MI_SYS_BUF_FILL_PA _IOW(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_BUF_FILL_PA, MI_SYS_BufFillPaPara_t)
#define MI_SYS_BUF_BLIT_PA _IOW(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_BUF_BLIT_PA, MI_SYS_BufBlitPaPara_t)
#define MI_SYS_PRIVATE_DEV_CHN_HEAP_ALLOC _IOWR(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_PRIVATE_DEV_CHN_HEAP_ALLOC, MI_SYS_PrivateDevChnHeapAlloc_t)
#define MI_SYS_PRIVATE_DEV_CHN_HEAP_FREE _IOW(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_PRIVATE_DEV_CHN_HEAP_FREE, MI_SYS_PrivateDevChnHeapFree_t)
#define MI_SYS_ENABLE_CHN_OUTPUT_PORT_LOW_LATENCY _IOW(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_ENABLE_CHN_OUTPUT_PORT_LOW_LATENCY, MI_SYS_ChnOutputPortLowLatency_t)
#define MI_SYS_CHN_DUP_BUF_HANDLE _IOWR(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_CHN_DUP_BUF_HANDLE, MI_SYS_ChnDupBufHandle_t)
#define MI_SYS_SET_CHN_OUTPUT_PORT_USER_FRC _IOW(MI_SYS_IOCTL_MAGIC, E_MI_SYS_CMD_SET_CHN_OUTPUT_PORT_USER_FRC, MI_SYS_ChnPortArg_t)

MI_S32 MI_COMMON_CreatePollDev(void);
void MI_COMMON_DestoryPollDev(void);

extern const struct file_operations mi_device_mma_heap_file_ops;

#endif
