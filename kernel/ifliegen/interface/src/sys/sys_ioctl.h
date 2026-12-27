#ifndef _SYS_IOCTL_H_
#define _SYS_IOCTL_H_

typedef struct MI_SYS_BindAttr_s MI_SYS_BindAttr_t;
typedef struct MI_SYS_BufBlitPaPara_s MI_SYS_BufBlitPaPara_t;
typedef struct MI_SYS_BufConf_s MI_SYS_BufConf_t;
typedef struct MI_SYS_BufFillPaPara_s MI_SYS_BufFillPaPara_t;
typedef struct MI_SYS_BufInfo_s MI_SYS_BufInfo_t;
typedef struct MI_SYS_ChnDupBufHandle_s MI_SYS_ChnDupBufHandle_t;
typedef struct MI_SYS_ChnInputPortGetBuf_s MI_SYS_ChnInputPortGetBuf_t;
typedef struct MI_SYS_ChnInputPortPutBuf_s MI_SYS_ChnInputPortPutBuf_t;
typedef struct MI_SYS_ChnInputPortUserPicture_s MI_SYS_ChnInputPortUserPicture_t;
typedef struct MI_SYS_ChnOutputPortGetBuf_s MI_SYS_ChnOutputPortGetBuf_t;
typedef struct MI_SYS_ChnOutputPortLowLatency_s MI_SYS_ChnOutputPortLowLatency_t;
typedef struct MI_SYS_ChnPortArg_s MI_SYS_ChnPortArg_t;
typedef struct MI_SYS_ChnPortFrcAttr_s MI_SYS_ChnPortFrcAttr_t;
typedef struct MI_SYS_ChnPortInjectBuf_s MI_SYS_ChnPortInjectBuf_t;
typedef struct MI_SYS_ChnPortState_s MI_SYS_ChnPortState_t;
typedef struct MI_SYS_ChnPort_s MI_SYS_ChnPort_t;
typedef struct MI_SYS_ConfigPrivateHeap_s MI_SYS_ConfigPrivateHeap_t;
typedef struct MI_SYS_FlushInvCache_s MI_SYS_FlushInvCache_t;
typedef struct MI_SYS_FrameBufExtraConfig_s MI_SYS_FrameBufExtraConfig_t;
typedef struct MI_SYS_FrameData_s MI_SYS_FrameData_t;
typedef struct MI_SYS_GetChnOutputPortDepth_s MI_SYS_GetChnOutputPortDepth_t;
typedef struct MI_SYS_GetChnPortMMAConf_s MI_SYS_GetChnPortMMAConf_t;
typedef struct MI_SYS_GetPollData_s MI_SYS_GetPollData_t;
typedef struct MI_SYS_GetReg_s MI_SYS_GetReg_t;
typedef struct MI_SYS_GetSidebandData_s MI_SYS_GetSidebandData_t;
typedef struct MI_SYS_MemcpyPaPara_s MI_SYS_MemcpyPaPara_t;
typedef struct MI_SYS_MemsetPaPara_s MI_SYS_MemsetPaPara_t;
typedef struct MI_SYS_MmaAlloc_s MI_SYS_MmaAlloc_t;
typedef struct MI_SYS_MmaFree_s MI_SYS_MmaFree_t;
typedef struct MI_SYS_Mmap_s MI_SYS_Mmap_t;
typedef struct MI_SYS_Munmap_s MI_SYS_Munmap_t;
typedef struct MI_SYS_PrivateDevChnHeapAlloc_s MI_SYS_PrivateDevChnHeapAlloc_t;
typedef struct MI_SYS_PrivateDevChnHeapFree_s MI_SYS_PrivateDevChnHeapFree_t;
typedef struct MI_SYS_QueryDevChnPortState_s MI_SYS_QueryDevChnPortState_t;
typedef struct MI_SYS_SetChnOutputPortDepth_s MI_SYS_SetChnOutputPortDepth_t;
typedef struct MI_SYS_SetChnPortMMAConf_s MI_SYS_SetChnPortMMAConf_t;
typedef struct MI_SYS_SetOutputPortBufExtConf_s MI_SYS_SetOutputPortBufExtConf_t;
typedef struct MI_SYS_SetReg_s MI_SYS_SetReg_t;
typedef struct MI_SYS_SidebandData_s MI_SYS_SidebandData_t;
typedef struct MI_SYS_UserPictureInfo_s MI_SYS_UserPictureInfo_t;
typedef struct MI_SYS_VA2PA_s MI_SYS_VA2PA_t;
typedef struct MI_SYS_WindowRect_s MI_SYS_WindowRect_t;

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"

struct MI_SYS_ChnPortArg_s
{
    MI_SYS_ChnPort_t stSrcChnPort;
    MI_SYS_ChnPort_t stDstChnPort;
    MI_U32 u32BindParam;
    MI_SYS_BindAttr_t stBindAttr;
    MI_SYS_ChnPortFrcAttr_t stFrcAttr;
};

typedef struct MI_SYS_ChnPortArg_s MI_SYS_ChnPortArg_t;

struct MI_SYS_Mmap_s
{
    MI_BOOL bCache;
    MI_U32 u32Size;
    MI_PTR64 p64VirtualAddress;
    MI_PHY phyAddr;
};

typedef struct MI_SYS_Mmap_s MI_SYS_Mmap_t;

struct MI_SYS_Munmap_s
{
    MI_PTR64 p64VirtualAddress;
    MI_U32 u32Size;
};

typedef struct MI_SYS_Munmap_s MI_SYS_Munmap_t;

struct MI_SYS_VA2PA_s
{
    MI_PTR64 p64VirtualAddress;
    MI_PHY phyAddr;
};

typedef struct MI_SYS_VA2PA_s MI_SYS_VA2PA_t;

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
    MI_U8 u8DevId;
    MI_U16 u16ChnId;
    MI_U8 u8MMAHeapName[64];
};

typedef struct MI_SYS_SetChnPortMMAConf_s MI_SYS_SetChnPortMMAConf_t;

struct MI_SYS_GetChnPortMMAConf_s
{
    MI_ModuleId_e eModId;
    MI_U8 u8DevId;
    MI_U16 u16ChnId;
    MI_U8 u8Data[64];
    MI_U32 u32Length;
};

typedef struct MI_SYS_GetChnPortMMAConf_s MI_SYS_GetChnPortMMAConf_t;

struct MI_SYS_ChnInputPortGetBuf_s
{
    MI_SYS_ChnPort_t stChnPort;
    MI_SYS_BufConf_t stBufConf;
    MI_SYS_BufInfo_t stBufInfo;
    MI_SYS_BUF_HANDLE bufHandle;
    MI_S32 s32TimeOutMs;
    MI_U8 u8ExtraFlags;
};

typedef struct MI_SYS_ChnInputPortGetBuf_s MI_SYS_ChnInputPortGetBuf_t;

struct MI_SYS_ChnInputPortPutBuf_s
{
    MI_SYS_BUF_HANDLE bufHandle;
    MI_SYS_BufInfo_t stBufInfo;
    MI_BOOL bDropBuf;
};

typedef struct MI_SYS_ChnInputPortPutBuf_s MI_SYS_ChnInputPortPutBuf_t;

struct MI_SYS_ChnOutputPortGetBuf_s
{
    MI_SYS_ChnPort_t stChnPort;
    MI_SYS_BufInfo_t stBufInfo;
    MI_SYS_BUF_HANDLE bufHandle;
    MI_U32 u32TimeoutMs;
    MI_U8 u8ExtraFlags;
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
    MI_SYS_BUF_HANDLE bufHandle;
    MI_SYS_ChnPort_t stChnPort;
};

typedef struct MI_SYS_ChnPortInjectBuf_s MI_SYS_ChnPortInjectBuf_t;

struct MI_SYS_MmaAlloc_s
{
    char szMMAHeapName[32];
    MI_PTR64 szBufName;
    unsigned int blkSize;
    MI_PHY phyAddr;
};

typedef struct MI_SYS_MmaAlloc_s MI_SYS_MmaAlloc_t;

struct MI_SYS_MmaFree_s
{
    MI_PHY phyAddr;
};

typedef struct MI_SYS_MmaFree_s MI_SYS_MmaFree_t;

struct MI_SYS_FlushInvCache_s
{
    MI_PTR64 p64VirtualAddress;
    MI_U64 length;
};

typedef struct MI_SYS_FlushInvCache_s MI_SYS_FlushInvCache_t;

struct MI_SYS_GetPollData_s
{
    MI_SYS_ChnPort_t stChnPort;
    void *pPrivateData;
    MI_S32 s32Fd;
};

typedef struct MI_SYS_GetPollData_s MI_SYS_GetPollData_t;

struct MI_SYS_ConfigPrivateHeap_s
{
    MI_SYS_InsidePrivatePoolType_e eInsidePrivatePoolType;
    MI_ModuleId_e eModule;
    MI_BOOL bCreate;
    MI_U8 u8DevId;
    MI_U16 u16ChnId;
    MI_U8 u8Port;
    MI_U32 u32PrivateHeapSize;
    MI_U16 u16MaxWidth;
    MI_U16 u16MaxHeight;
    MI_U16 u16RingLine;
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
    MI_SYS_MemcpyDirect_e eDirect;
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
    MI_PTR64 szMmaName;
    MI_U32 u32BlkSize;
    MI_PHY phyAddr;
    MI_ModuleId_e eModule;
    MI_U8 u8DevId;
    MI_S16 s16ChnId;
    MI_BOOL bTailAlloc;
};

typedef struct MI_SYS_PrivateDevChnHeapAlloc_s MI_SYS_PrivateDevChnHeapAlloc_t;

struct MI_SYS_PrivateDevChnHeapFree_s
{
    MI_PHY phyAddr;
    MI_ModuleId_e eModule;
    MI_U8 u8DevId;
    MI_S16 s16ChnId;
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

struct MI_SYS_ChnInputPortUserPicture_s
{
    MI_SYS_BUF_HANDLE bufHandle;
    MI_SYS_BufInfo_t stBufInfo;
    MI_SYS_UserPictureInfo_t stUserPictureInfo;
};

typedef struct MI_SYS_ChnInputPortUserPicture_s MI_SYS_ChnInputPortUserPicture_t;

struct MI_SYS_SetOutputPortBufExtConf_s
{
    MI_SYS_ChnPort_t stDstChnPort;
    MI_SYS_FrameBufExtraConfig_t pstBufExtraConf;
};

typedef struct MI_SYS_SetOutputPortBufExtConf_s MI_SYS_SetOutputPortBufExtConf_t;

struct MI_SYS_QueryDevChnPortState_s
{
    MI_SYS_ChnPort_t stChnPort;
    MI_BOOL bIsInputPort;
    MI_SYS_ChnPortState_t stChnPortState;
};

typedef struct MI_SYS_QueryDevChnPortState_s MI_SYS_QueryDevChnPortState_t;

struct MI_SYS_GetSidebandData_s
{
    MI_SYS_SidebandData_t stSidebandData;
    MI_SYS_BUF_HANDLE bufHandle;
    MI_U32 u32DataType;
};

typedef struct MI_SYS_GetSidebandData_s MI_SYS_GetSidebandData_t;

#endif
