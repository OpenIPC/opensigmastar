#ifndef _CHIP_COMMON_HDMITX_DRV_HDMITX_INC_LINUX_DRV_HDMITX_OS_HEADER_H_
#define _CHIP_COMMON_HDMITX_DRV_HDMITX_INC_LINUX_DRV_HDMITX_OS_HEADER_H_

#include "../../../../../../include/common/mhal_common.h"
#include "cam_os_wrapper.h"
#include <linux/irqreturn.h>
#include <linux/spinlock_types.h>
#include <linux/types.h>
#include <linux/wait.h>
#include <linux/workqueue.h>

typedef struct
{
    MS_S32 s32Id;
    spinlock_t sem_lock;
    CamOsTimer_t stTimerCfg;
    bool bCycle;
    bool bStop;
    MS_U32 u32TimerOut;
    void (*pfnFunc)(MS_U32, MS_U32);
} DrvHdmitxOsTimerConfig_t;

typedef struct
{
    MS_S32 s32Id;
    CamOsMutex_t stMutxCfg;
} DrvHdmitxOsMutexConfig_t;

typedef struct
{
    MS_S32 s32Id;
    CamOsTsem_t stSemCfg;
} DrvHdmitxOsSemConfig_t;

typedef enum
{
    E_DRV_HDMITX_OS_EVENT_MD_AND = 0,
    E_DRV_HDMITX_OS_EVENT_MD_OR = 1,
    E_DRV_HDMITX_OS_EVENT_MD_AND_CLEAR = 2,
    E_DRV_HDMITX_OS_EVENT_MD_OR_CLEAR = 3,
} DrvHdmitxOsEventWaitMoodeType_e;

struct work_data
{
    struct work_struct stWork;
    MS_U32 u32EventFlag;
};

typedef struct
{
    MS_BOOL bUsed;
    MS_U32 u32Waiting;
    MS_U32 u32EventGroup;
    spinlock_t stMutexEvent;
    wait_queue_head_t stEventWaitQueue;
    struct work_data stWorkData;
} DrvHdmitxOsEventGroupInfoConfig_t;

typedef void (*InterruptCallBack)(MS_U32);

typedef irqreturn_t (*InterruptCb)(int, void *);

typedef void *(*TaskEntryCb)(void *);

typedef struct
{
    MS_S32 s32Id;
    CamOsThread stThreadCfg;
} DrvHdmitxOsTaskConfig_t;

typedef enum
{
    E_HDMITX_OS_MMIO_PM = 0,
    E_HDMITX_OS_MMIO_NONEPM = 1,
} DrvHdmitxOsMmioType_e;

#endif
