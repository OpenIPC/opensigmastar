#ifndef _DUMMY_IOCTL_H_
#define _DUMMY_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_dummy_internal_datatype.h"

typedef struct MI_DUMMY_IoctlChnParams_s
{
    MI_ModuleId_e eModuleId;
    MI_U32 u32DevId;
    MI_S32 u32Chnid;
    MI_SYS_BufDataType_e eBufType;
    MI_U16 u16PipeMode;
} MI_DUMMY_IoctlChnParams_t;

typedef struct MI_DUMMY_DevParams_s
{
    MI_BOOL bNeedCmdq;
    MI_ModuleId_e eModuleId;
    MI_U32 u32DevId;
} MI_DUMMY_DevParams_t;

typedef struct MI_DUMMY_Miu_Protect_s
{
    char szMMAHeapName[32];
#ifdef CHIP_IFORD
    MI_U32 au32ClientId[32];
    MI_U32 u32ClientIdNum;
#else
    MI_U32 u32ClientId;
#endif
    MI_S32 flag;
} MI_DUMMY_Miu_Protect_t;

#ifdef CHIP_IFORD
typedef struct MI_DUMMY_IoctlMsDelayParams_s
{
    MI_U32 u32Ms;
} MI_DUMMY_IoctlMsDelayParams_t;

typedef struct MI_DUMMY_ConfigCmdqTimeoutTag_s
{
    MI_S32 s32CmdqTimeoutTagConfig;
    MI_S32 s32EventCmdConfig;
} MI_DUMMY_IoctlSetCmdqTimeoutConfig_t;

typedef struct MI_DUMMY_IoctlSetRambufConfig_s
{
    MI_S32 s32RamSizeConfig;
    MI_S32 s32RamTypeCfg;
} MI_DUMMY_IoctlSetRambufConfig_t;

typedef struct MI_DUMMY_IoctlGetRambufStauts_s
{
    MI_U8 u8DevId;
    MI_S32 s32RamSize;
    MI_S32 s32RamTypeInDev;
} MI_DUMMY_IoctlGetRambufStauts_t;
#endif

typedef struct MI_DUMMY_PrivateAllocBuf_s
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
} MI_DUMMY_PrivateAllocBuf_t;

typedef struct MI_DUMMY_PrivateFreeBuf_s
{
    MI_ModuleId_e eModuleId;
    MI_U32 u32DevId;
    MI_S32 s32Chnid;
    MI_PHY phyAddr;
} MI_DUMMY_PrivateFreeBuf_t;

typedef struct MI_DUMMY_GetModuleHeapName_s
{
    MI_ModuleId_e eModuleId;
    MI_U32 u32DevId;
    MI_U8 szMMAHeapName[32];
    MI_U32 u32Size;
} MI_DUMMY_GetModuleHeapName_t;

typedef struct MI_DUMMY_SetBufExtConf_s
{
    MI_ModuleId_e eModuleId;
    MI_U32 u32DevId;
    MI_U32 u32ChnId;
    MI_U32 u32PortId;
    MI_BOOL bClearWholeBuf;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;
} MI_DUMMY_SetBufExtConf_t;

#endif
