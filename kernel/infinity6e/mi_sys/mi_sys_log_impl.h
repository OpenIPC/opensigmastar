#ifndef _MI_SYS_LOG_IMPL_H_
#define _MI_SYS_LOG_IMPL_H_

#include "cam_os_condition.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"

struct RingBufferInfo_s
{
    MI_U8 *pu8StartAddrVir;
    MI_U32 u32BufSize;
    MI_U32 u32WriteAddr;
    MI_U32 u32ReadAddr;
    MI_U32 u32ResetFlag;
    MI_U64 u64ReadCount;
    MI_U64 u64WriteCount;
};

typedef struct RingBufferInfo_s RingBufferInfo_t;

struct MI_SYS_LogBufferInfo_S
{
    MI_PHY phyStartAddrPhy;
    RingBufferInfo_t stRingBufInfo;
    CamOsCondition_t wqNoData;
    CamOsTsem_t semWrite;
};

typedef struct MI_SYS_LogBufferInfo_S MI_SYS_LogBufferInfo_t;

typedef enum
{
    E_MI_SYS_LOG_OUTPUT_SERIAL = 0,
    E_MI_SYS_LOG_OUTPUT_NETWORK = 1,
    E_MI_SYS_LOG_OUTPUT_UDISK = 2,
} MI_SYS_LogOutputPos_e;

struct MI_SYS_LogConfigInfo_S
{
    MI_U8 u8ModName[28];
    MI_DBG_LEVEL_e eLogLevel;
    MI_SYS_LogOutputPos_e eLogPrintPos;
    MI_U8 u8UdiskFlag;
    MI_U8 reserved;
};

typedef struct MI_SYS_LogConfigInfo_S MI_SYS_LogConfigInfo_t;

MI_S32 MI_SYS_LOG_IMPL_Init(void);

MI_S32 MI_SYS_LOG_IMPL_Exit(void);

void MI_SYS_LOG_IMPL_PrintLog(const char *format, ...);

#endif
