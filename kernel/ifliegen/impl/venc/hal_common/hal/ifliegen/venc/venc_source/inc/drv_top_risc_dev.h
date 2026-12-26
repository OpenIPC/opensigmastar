#ifndef _DRV_TOP_RISC_DEV_H_
#define _DRV_TOP_RISC_DEV_H_


#include "cam_os_wrapper.h"
#include "mhve_def.h"
#include "top_risc_if.h"

typedef enum
{
    E_TOP_RISC_DEV_IDLE = 0,
    E_TOP_RISC_DEV_WAIT_KICK = 1,
    E_TOP_RISC_DEV_WAIT_DUMP_BUFFER = 2,
    E_TOP_RISC_DEV_BUSY = 3,
    E_TOP_RISC_DEV_KICK_STATE_MAX = 255,
} E_TOP_RISC_DEV_KICK_STATUS;

typedef struct
{
    uint8 u8Start;
    uint8 u8End;
    uint8 u8CtxId[10];
    uint32 u32Size;
} ST_TOP_RISC_MAIN_Queue_t;

typedef struct
{
    u8 u8IsBusy;
    uint8 u8GpTaskCnt;
    int8 s8TopRiscRdPtr;
    int8 s8TopRiscRdPtrLast;
    ST_TOP_RISC_MAIN_Queue_t stTaskQ;
    ST_TOP_RISC_DEV_EXTRA_CMD_WITH_ARM stDevExtraCmd;
    E_TOP_RISC_DEV_KICK_STATUS eKickStatus;
    uint32 u32DevIsrCnt;
    uint32 u32DevDoneIsrCnt;
    ST_TOP_RISC_INIT_PARAM stInitParam;
    ST_HAL_VENC_HW_REG stDefaultRegBuf __attribute__((aligned(16)));
    ST_HAL_VENC_IOS *pstVencIos;
    void *pstTopRiscCtxPtr[32];
} __attribute__((aligned(64))) ST_DRV_TOP_RISC_DEV;

#endif
