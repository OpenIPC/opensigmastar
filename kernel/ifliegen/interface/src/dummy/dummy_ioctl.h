#ifndef _DUMMY_IOCTL_H_
#define _DUMMY_IOCTL_H_

typedef struct MI_DUMMY_DevParams_s MI_DUMMY_DevParams_t;
typedef struct MI_DUMMY_GetModuleHeapName_s MI_DUMMY_GetModuleHeapName_t;
typedef struct MI_DUMMY_IoctlChnParams_s MI_DUMMY_IoctlChnParams_t;
typedef struct MI_DUMMY_IoctlGetPollfile_s MI_DUMMY_IoctlGetPollfile_t;
typedef struct MI_DUMMY_IoctlGetStream_s MI_DUMMY_IoctlGetStream_t;
typedef struct MI_DUMMY_IoctlMsDelayParams_s MI_DUMMY_IoctlMsDelayParams_t;
typedef struct MI_DUMMY_IoctlFrameRate_s MI_DUMMY_IoctlPortFrameRate_t;
typedef struct MI_DUMMY_ConfigCmdqTimeoutTag_s MI_DUMMY_IoctlSetCmdqTimeoutConfig_t;
typedef struct MI_DUMMY_MiuProtect_s MI_DUMMY_MiuProtect_t;
typedef struct MI_DUMMY_PrivateAllocBuf_s MI_DUMMY_PrivateAllocBuf_t;
typedef struct MI_DUMMY_PrivateFreeBuf_s MI_DUMMY_PrivateFreeBuf_t;
typedef struct MI_DUMMY_SetBufExtConf_s MI_DUMMY_SetBufExtConf_t;
typedef struct MI_SYS_FrameBufExtraConfig_s MI_SYS_FrameBufExtraConfig_t;

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"

struct MI_DUMMY_IoctlMsDelayParams_s
{
    MI_U32 u32Ms;
};

typedef struct MI_DUMMY_IoctlMsDelayParams_s MI_DUMMY_IoctlMsDelayParams_t;

struct MI_DUMMY_IoctlChnParams_s
{
    MI_ModuleId_e eModuleId;
    MI_U32 u32DevId;
    MI_S32 u32Chnid;
    MI_SYS_BufDataType_e eBufType;
    MI_U16 u16PipeMode;
};

typedef struct MI_DUMMY_IoctlChnParams_s MI_DUMMY_IoctlChnParams_t;

struct MI_DUMMY_DevParams_s
{
    MI_BOOL bNeedCmdq;
    MI_ModuleId_e eModuleId;
    MI_U32 u32DevId;
};

typedef struct MI_DUMMY_DevParams_s MI_DUMMY_DevParams_t;

struct MI_DUMMY_MiuProtect_s
{
    char szMMAHeapName[32];
    MI_U32 au32ClientId[32];
    MI_U32 u32ClientIdNum;
    MI_S32 flag;
};

typedef struct MI_DUMMY_MiuProtect_s MI_DUMMY_MiuProtect_t;

struct MI_DUMMY_PrivateAllocBuf_s
{
    MI_ModuleId_e eModuleId;
    MI_U32 u32DevId;
    MI_S32 s32Chnid;
    MI_U8 szMMAHeapName[32];
    MI_U8 u8BufName[32];
    MI_U32 u32blkSize;
    MI_PHY phyAddr;
    MI_BOOL bTail;
    MI_U32 u32Align;
};

typedef struct MI_DUMMY_PrivateAllocBuf_s MI_DUMMY_PrivateAllocBuf_t;

struct MI_DUMMY_PrivateFreeBuf_s
{
    MI_ModuleId_e eModuleId;
    MI_U32 u32DevId;
    MI_S32 s32Chnid;
    MI_PHY phyAddr;
};

typedef struct MI_DUMMY_PrivateFreeBuf_s MI_DUMMY_PrivateFreeBuf_t;

struct MI_DUMMY_GetModuleHeapName_s
{
    MI_ModuleId_e eModuleId;
    MI_U32 u32DevId;
    MI_U8 szMMAHeapName[32];
    MI_U32 u32Size;
};

typedef struct MI_DUMMY_GetModuleHeapName_s MI_DUMMY_GetModuleHeapName_t;

struct MI_DUMMY_SetBufExtConf_s
{
    MI_ModuleId_e eModuleId;
    MI_U32 u32DevId;
    MI_U32 u32ChnId;
    MI_U32 u32PortId;
    MI_BOOL bClearWholeBuf;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;
};

typedef struct MI_DUMMY_SetBufExtConf_s MI_DUMMY_SetBufExtConf_t;

struct MI_DUMMY_ConfigCmdqTimeoutTag_s
{
    MI_S32 s32CmdqTimeoutTagConfig;
    MI_S32 s32EventCmdConfig;
};

typedef struct MI_DUMMY_ConfigCmdqTimeoutTag_s MI_DUMMY_IoctlSetCmdqTimeoutConfig_t;

struct MI_DUMMY_IoctlGetPollfile_s
{
    MI_U32 u32ModId;
    MI_U32 u32DevId;
    MI_U32 u32ChnId;
    MI_S32 s32Fd;
    void *pPrivateData;
};

typedef struct MI_DUMMY_IoctlGetPollfile_s MI_DUMMY_IoctlGetPollfile_t;

struct MI_DUMMY_IoctlGetStream_s
{
    MI_U32 u32ModId;
    MI_U32 u32DevId;
    MI_U32 u32ChnId;
};

typedef struct MI_DUMMY_IoctlGetStream_s MI_DUMMY_IoctlGetStream_t;

struct MI_DUMMY_IoctlFrameRate_s
{
    MI_ModuleId_e eModuleId;
    MI_U32 u8DevId;
    MI_U32 u16ChnId;
    MI_U32 u32PortId;
    MI_U32 u32Num;
    MI_U32 u32Den;
};

typedef struct MI_DUMMY_IoctlFrameRate_s MI_DUMMY_IoctlPortFrameRate_t;

#endif
