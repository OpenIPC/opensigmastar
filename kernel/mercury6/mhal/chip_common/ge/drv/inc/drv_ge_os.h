#ifndef _CHIP_COMMON_GE_DRV_INC_DRV_GE_OS_H_
#define _CHIP_COMMON_GE_DRV_INC_DRV_GE_OS_H_

#include "../../../common/mhal_common.h"
#include "cam_os_wrapper.h"
#include <linux/spinlock_types.h>
#include <linux/wait.h>
#include <linux/workqueue.h>

struct _DDI
{
    MS_U8 tag[4];
    MS_U8 type[2];
    MS_U16 customer;
    MS_U16 model;
    MS_U16 chip;
    MS_U8 cpu;
    MS_U8 name[4];
    MS_U8 version[2];
    MS_U8 build[2];
    MS_U8 change[8];
    MS_U8 os;
};

struct _MW
{
    MS_U8 tag[4];
    MS_U8 type[2];
    MS_U16 customer;
    MS_U16 mod;
    MS_U16 chip;
    MS_U8 cpu;
    MS_U8 name[4];
    MS_U8 version[2];
    MS_U8 build[2];
    MS_U8 changelist[8];
    MS_U8 os;
};

struct _APP
{
    MS_U8 tag[4];
    MS_U8 type[2];
    MS_U8 id[4];
    MS_U8 quality;
    MS_U8 version[4];
    MS_U8 time[6];
    MS_U8 changelist[8];
    MS_U8 reserve[3];
};

union _MSIF_Version
{
    struct _DDI DDI;
    struct _MW MW;
    struct _APP APP;
};

typedef union _MSIF_Version MSIF_Version;

typedef MS_U32 (*FUtopiaOpen)(void **, const void *const );

typedef MS_U32 (*FUtopiaIOctl)(void *, MS_U32, void *const );

typedef MS_U32 (*FUtopiaClose)(void *);

typedef MS_U32 (*FUtopiaSTR)(MS_U32, void *);

typedef struct
{
    MS_S32 s32Id;
    CamOsTimer_t stTimerCfg;
    MS_U32 u32TimerOut;
    void (*pfnFunc)(MS_U32, MS_U32);
} DrvGeOsTimerConfig_t;

typedef struct
{
    MS_S32 s32Id;
    CamOsMutex_t stMutxCfg;
} DrvGeOsMutexConfig_t;

typedef struct
{
    MS_S32 s32Id;
    CamOsTsem_t stSemCfg;
} DrvGeOsSemConfig_t;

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
} DrvGeOsEventGroupInfoConfig_t;

typedef void (*InterruptCallBack)(MS_U32);

typedef void *(*TaskEntryCb)(void *);

typedef struct
{
    MS_S32 s32Id;
    CamOsThread stThreadCfg;
} DrvGeOsTaskConfig_t;

typedef enum
{
    E_GE_OS_MMIO_PM = 0,
    E_GE_OS_MMIO_NONEPM = 1,
} DrvGeOsMmioType_e;

typedef struct
{
    void *pPrivate;
    MS_U32 u32ModuleVersion;
    MS_U32 u32AppRequireModuleVersion;
} UTOPIA_INSTANCE;

MS_BOOL DrvGeOsCreateMutex(DrvGeOsMutexConfig_t *pstMutexCfg);

MS_BOOL DrvGeOsDestroyMutex(DrvGeOsMutexConfig_t *pstMutexCfg);

MS_BOOL DrvGeOsObtainMutex(DrvGeOsMutexConfig_t *pstMutexCfg);

MS_BOOL DrvGeOsReleaseMutex(DrvGeOsMutexConfig_t *pstMutexCfg);

MS_BOOL DrvGeOsSetDeviceNode(void *pPlatFormDev);

int DrvDeOsSetClk(MS_U32 GE_Clk);

MS_BOOL DrvGeOsSetClkOff(void);

MS_BOOL OSAL_GE_GetMapBase(MS_U32 *VAddr, MS_PHY *puSize);

MS_BOOL OSAL_GE_GetMapBase2(MS_U32 *VAddr, MS_PHY *puSize);

MS_U32 UtopiaInstanceGetPrivate(void *pInstance, void **ppPrivate);

MS_U32 UtopiaInstanceCreate(MS_U32 u32PrivateSize, void **ppInstance);

MS_U32 UtopiaInstanceDelete(void *pInstance);

MS_U32 UtopiaModuleAddResourceEnd(void *pModuleTmp, MS_U32 u32RPoolID);

MS_U32 UtopiaResourceCreate(char *resourceName, MS_U32 u32PrivateSize, void **ppResource);

MS_U32 UtopiaResourceRegister(void *pModuleTmp, void *pResourceTmp, MS_U32 u32RPoolID);

MS_U32 UtopiaModuleAddResourceStart(void *psModuleTmp, MS_U32 u32PoolID);

MS_U32 UtopiaModuleSetSTRPrivate(void *pModule, MS_U32 u32STRPrivateSize);

MS_U32 UtopiaModuleSetupSTRFunctionPtr(void *pModuleTmp, FUtopiaSTR fpSTR);

MS_U32 UtopiaModuleSetupFunctionPtr(void *pModuleTmp, FUtopiaOpen fpOpen, FUtopiaClose fpClose, FUtopiaIOctl fpIoctl);

MS_U32 UtopiaModuleRegister(void *pModuleTmp);

MS_U32 UtopiaModuleCreate(MS_U32 u32ModuleID, MS_U32 u32PrivateSize, void **ppModule);

MS_U32 UtopiaInstanceGetModule(void *pInstance, void **ppModule);

MS_U32 UtopiaOpen(MS_U32 u32ModuleID, void **ppInstanceTmp, MS_U32 u32ModuleVersion, const void *const pAttribute);

#endif
