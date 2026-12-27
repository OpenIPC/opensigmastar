#ifndef _VDF_IOCTL_H_
#define _VDF_IOCTL_H_

typedef struct MI_SYS_BufInfo_s MI_SYS_BufInfo_t;
typedef struct MI_SYS_FrameBufExtraConfig_s MI_SYS_FrameBufExtraConfig_t;
typedef struct MI_VDF_CreateChn_s MI_VDF_CreateChn_t;
typedef struct MI_VDF_DestroyChn_s MI_VDF_DestroyChn_t;
typedef struct MI_VDF_DropBuf_s MI_VDF_DropBuf_t;
typedef struct MI_VDF_InputPortAttr_s MI_VDF_InputPortAttr_t;
typedef struct MI_VDF_MapBufToUser_s MI_VDF_MapBufToUser_t;
typedef struct MI_VDF_Mma_s MI_VDF_Mma_t;
typedef struct MI_VDF_OutputPortAttr_s MI_VDF_OutputPortAttr_t;
typedef struct MI_VDF_RegisterDev_s MI_VDF_RegisterDev_t;
typedef struct MI_VDF_StartChn_s MI_VDF_StartChn_t;
typedef struct MI_VDF_StopChn_s MI_VDF_StopChn_t;
typedef struct MI_VDF_UnMapBufToUser_s MI_VDF_UnMapBufToUser_t;
typedef struct MI_VDF_UnRegisterDev_s MI_VDF_UnRegisterDev_t;

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_vdf_share_datatype.h"

struct MI_VDF_RegisterDev_s
{
    MI_U32 u32DevId;
    MI_VDF_Mma_t stDebugShareMma;
};

typedef struct MI_VDF_RegisterDev_s MI_VDF_RegisterDev_t;

struct MI_VDF_UnRegisterDev_s
{
    MI_U32 u32DevId;
};

typedef struct MI_VDF_UnRegisterDev_s MI_VDF_UnRegisterDev_t;

struct MI_VDF_CreateChn_s
{
    MI_U32 u32DevId;
    MI_U32 u32ChnId;
    MI_VDF_InputPortAttr_t stInputPortAttr;
    MI_VDF_OutputPortAttr_t stOutputPortAttr;
};

typedef struct MI_VDF_CreateChn_s MI_VDF_CreateChn_t;

struct MI_VDF_DestroyChn_s
{
    MI_U32 u32DevId;
    MI_U32 u32ChnId;
};

typedef struct MI_VDF_DestroyChn_s MI_VDF_DestroyChn_t;

struct MI_VDF_StartChn_s
{
    MI_U32 u32DevId;
    MI_U32 u32ChnId;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;
};

typedef struct MI_VDF_StartChn_s MI_VDF_StartChn_t;

struct MI_VDF_StopChn_s
{
    MI_U32 u32DevId;
    MI_U32 u32ChnId;
};

typedef struct MI_VDF_StopChn_s MI_VDF_StopChn_t;

struct MI_VDF_DropBuf_s
{
    MI_U32 u32DevId;
    MI_U32 u32ChnId;
};

typedef struct MI_VDF_DropBuf_s MI_VDF_DropBuf_t;

struct MI_VDF_MapBufToUser_s
{
    MI_U32 u32DevId;
    MI_U32 u32ChnId;
    MI_SYS_BufInfo_t stInBufInfo;
    MI_SYS_BufInfo_t stOutBufInfo;
};

typedef struct MI_VDF_MapBufToUser_s MI_VDF_MapBufToUser_t;

struct MI_VDF_UnMapBufToUser_s
{
    MI_U32 u32DevId;
    MI_U32 u32ChnId;
    MI_BOOL bDrop;
};

typedef struct MI_VDF_UnMapBufToUser_s MI_VDF_UnMapBufToUser_t;

#endif
