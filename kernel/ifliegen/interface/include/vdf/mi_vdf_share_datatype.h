#ifndef _MI_VDF_SHARE_DATATYPE_H_
#define _MI_VDF_SHARE_DATATYPE_H_

typedef struct MI_SYS_BufInfo_s MI_SYS_BufInfo_t;
typedef struct MI_VDF_BufInfo_s MI_VDF_BufInfo_t;
typedef struct MI_VDF_DebugShareInfo_t MI_VDF_DebugShareInfo_t;
typedef struct MI_VDF_InputPortAttr_s MI_VDF_InputPortAttr_t;
typedef struct MI_VDF_Mma_s MI_VDF_Mma_t;
typedef struct MI_VDF_OutputPortAttr_s MI_VDF_OutputPortAttr_t;
typedef struct MI_VDF_PortBufRes_s MI_VDF_PortBufRes_t;
typedef struct MI_VDF_TimeTrace_s MI_VDF_TimeTrace_t;
typedef struct MI_VDF_Time_s MI_VDF_Time_t;
struct CamOsListHead_t;

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"

typedef enum
{
    E_MI_VDF_CALLBACK_EVENT_ON_DUMP_DEVATTR = 0,
    E_MI_VDF_CALLBACK_EVENT_ONHELP = 1,
    E_MI_VDF_CALLBACK_EVENT_DUMPMAX = 2,
    E_MI_VDF_CALLBACK_EVENT_CMDWORKMODEENABLE = 3,
    E_MI_VDF_CALLBACK_EVENT_CMDCHNENABLE = 4,
    E_MI_VDF_CALLBACK_EVENT_CMDDUMPIMAGE = 5,
    E_MI_VDF_CALLBACK_EVENT_CMDMAX = 6,
    E_MI_VDF_CALLBACK_EVENT_EXIT = 7,
    E_MI_VDF_CALLBACK_EVENT_TIMEOUT = 8,
    E_MI_VDF_CALLBACK_EVENT_MAX = 9,
} MI_VDF_CALLBACK_EVENT_e;

struct MI_VDF_InputPortAttr_s
{
    MI_U32 u32Height;
    MI_U32 u32Width;
};

typedef struct MI_VDF_InputPortAttr_s MI_VDF_InputPortAttr_t;

struct MI_VDF_OutputPortAttr_s
{
    MI_SYS_BufDataType_e eBufType;
    MI_U32 u32Size;
};

typedef struct MI_VDF_OutputPortAttr_s MI_VDF_OutputPortAttr_t;

typedef enum
{
    E_MI_VDF_STATUS_DESTROY = 0,
    E_MI_VDF_STATUS_CREATED = 1,
    E_MI_VDF_STATUS_START = 2,
    E_MI_VDF_STATUS_STOP = 3,
    E_MI_VDF_STATUS_MAX = 4,
} MI_VDF_ChnStauts_e;

struct MI_VDF_Mma_s
{
    void *pVirAddr;
    MI_PHY phyAddr;
    MI_U32 u32BufSize;
    void *pUsrVirAddr;
};

typedef struct MI_VDF_Mma_s MI_VDF_Mma_t;

typedef enum
{
    E_MI_VDF_BUF_READY = 0,
    E_MI_VDF_BUF_GETED = 1,
    E_MI_VDF_BUF_DROP = 2,
    E_MI_VDF_BUF_DONE = 3,
    E_MI_VDF_BUF_DEL = 4,
    E_MI_VDF_BUF_MAX = 5,
} MI_VDF_BufType_e;

struct MI_VDF_BufInfo_s
{
    MI_VDF_BufType_e eBufStatus;
    MI_U64 u64Pts;
    MI_VDF_Mma_t stBuf;
    void *pMapBufHandle;
    MI_SYS_BufInfo_t *pstSysBufInfo;
};

typedef struct MI_VDF_BufInfo_s MI_VDF_BufInfo_t;

struct MI_VDF_TimeTrace_s
{
    CamOsTimespec_t stTraceStart;
    CamOsTimespec_t stTraceTemp;
    CamOsTimespec_t stTraceEnd;
};

typedef struct MI_VDF_TimeTrace_s MI_VDF_TimeTrace_t;

struct MI_VDF_Time_s
{
    MI_VDF_TimeTrace_t stProcessInTime;
    MI_VDF_TimeTrace_t stProcessOutTime;
    MI_VDF_TimeTrace_t stGetBufDoneTime;
};

typedef struct MI_VDF_Time_s MI_VDF_Time_t;

struct MI_VDF_PortBufRes_s
{
    MI_BOOL bInited;
    MI_VDF_BufInfo_t stInBufInfo;
    MI_VDF_BufInfo_t stOutBufInfo;
    MI_U32 u32SequenceNumber;
    MI_VDF_Time_t stDebugTraceTime;
    struct CamOsListHead_t nod;
};

typedef struct MI_VDF_PortBufRes_s MI_VDF_PortBufRes_t;

enum MI_VDF_Debug_status_e
{
    E_MI_VDF_DBG_STATUS_IDLE = 0,
    E_MI_VDF_DBG_STATUS_RUNNING = 1,
    E_MI_VDF_DBG_STATUS_DROP = 2,
    E_MI_VDF_DBG_STATUS_DONE = 3,
    E_MI_VDF_DBG_STATUS_MAX = 4,
};

typedef enum MI_VDF_Debug_status_e MI_VDF_Debug_status_e;

struct MI_VDF_DebugShareInfo_t
{
    MI_BOOL bCreate;
    MI_VDF_CALLBACK_EVENT_e eEvent;
    MI_VDF_Debug_status_e eStatus;
    MI_U8 u8Stringcnt;
    MI_S8 as8Cmd[8][32];
    MI_VDF_Mma_t stDumpBuf;
};

typedef struct MI_VDF_DebugShareInfo_t MI_VDF_DebugShareInfo_t;

#endif
