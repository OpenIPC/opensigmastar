#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/fs.h>
#include <linux/clk.h>
#include <linux/uaccess.h>
#include <linux/jiffies.h>
#include <linux/wait.h>
#include "cam_os_wrapper.h"
#include "cam_clkgen.h"
#include "cam_sysfs.h"
#include "../../../../hal/common/inc/hal_scl_common_all.h"
#include "../../../../hal/mercury6/scl/inc/hal_scl_capability.h"
#include "../../inc/linux/drv_scl_os.h"
#include "../../../../../../include/vpe/mhal_vpe.h"
#include "../../inc/scl_dbg.h"
#include "../../inc/drv_scl_debug.h"
#include "../../../../../../include/common/mhal_cmdq.h"
#include "../../../../../../include/vpe/mhal_vpe_common.h"
#include "../../../../../common/mhal_common.h"

void DrvSclModuleSetClk(unsigned int u32Clock);
unsigned char MHalVpeCreateSclInstance(void **ppvCtx);
unsigned char MHalVpeDestroySclInstance(void *pvCtx);
MHalVpeIrqStatus_e MHalVpeSclCheckIrq(MHalVpeSclIrq_t *pCfg);
unsigned char MHalVpeSclClearIrq(unsigned int u32MhalIrqMode);
unsigned char MHalVpeSclDeInit(void);
unsigned char MHalVpeSclDmaPortConfig(void *pvCtx, const MHalVpeSclDmaConfig_t *pstDmaCfg);
unsigned char MHalVpeSclEnableIrq(MHalVpeSclIrq_t *pCfg);
unsigned char MHalVpeSclGetActiveBuf(MHalVpeSclOutputBufferConfig_t *pstBuffer);
unsigned char MHalVpeSclGetIrqNum(unsigned int *piIrqNum, MHalVpeSclIrq_t *pCfg);
unsigned char MHalVpeSclGetQpHistogram(void *pvCtx, MHalVpeDmaPort_e enMhalPortId, unsigned int *pu32QpHistogram);
unsigned char MHalVpeSclInit(const MHalAllocPhyMem_t *pstAlloc, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);
MS_BOOL MHalVpeSclInstanceAttach(void *pCtx, const MHalVpeSclAttach_t *pstCreateCfg);
MS_BOOL MHalVpeSclInstanceDetach(void *pCtx);
unsigned char MHalVpeSclPortMirrorFlipConfig(void *pvCtx, const MHalVpeSclPortMirrorFlipConfig_t *pstMFCfg);
unsigned char MHalVpeSclPortSizeConfig(void *pvCtx, const MHalVpeSclPortSizeConfig_t *pstSizeCfg);
unsigned char MHalVpeSclPreCropConfig(void *pvCtx, const MHalVpeSclPreCropConfig_t *pstPreCropCfg);
unsigned char MHalVpeSclProcess(void *pvCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf, const MHalVpeSclOutputBufferConfig_t *pstBuffer);
unsigned char MHalVpeSclReceiveSwMessage(void *pvCtx, MHalVpeSclMessage_t *pCfg);
unsigned char MHalVpeSclReset(void *pvCtx);
unsigned char MHalVpeSclRotationConfig(void *pvCtx, const MHalVpeSclRotationConfig_t *pstRotCfg);
unsigned char MHalVpeSclSendSwMessage(void *pvCtx, MHalVpeSclMessage_t *pCfg);
unsigned char MHalVpeSclSetWaitDone(void *pvCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf, MHalVpeWaitDoneType_e enWait);

#define SCLOS_ID_PREFIX      0x76540000
#define SCLOS_ID_PREFIX_MASK 0xFFFF0000
#define SCLOS_ID_MASK        0x0000FFFF

#define SCLOS_MUTEX_MAX       4
#define SCLOS_TSEM_MAX        4
#define SCLOS_SPINLOCK_MAX    2
#define SCLOS_TASK_MAX        2
#define SCLOS_EVENTGROUP_MAX  2
#define SCLOS_MUTEX_NAME_LENGTH 16

#define SCLOS_WAIT_FOREVER 0xFFFFFF00

#define SCL_DBG(dbglv, _fmt, _args...)                                          \
    do                                                                          \
    {                                                                           \
        if (dbglv)                                                              \
        {                                                                       \
            CamOsPrintf(gbDbgMessageLv[6] ? KERN_WARNING _fmt : KERN_DEBUG _fmt, \
                        ##_args);                                               \
        }                                                                       \
    } while (0)

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#define SCL_ERR(_fmt, _args...) CamOsPrintf(KERN_WARNING "\033[1;31m" _fmt "\033[m", ##_args)

unsigned int HalSclClkGetCID(unsigned char u8ClkNum);

typedef struct
{
    unsigned char bUsed;
    CamOsMutex_t stMutex;
    unsigned char u8Name[16];
} DrvSclOsMutexInfoConfig_t;

typedef struct
{
    unsigned char bUsed;
    CamOsTsem_t _SclOs_Lock_Mutex_t;
    unsigned char u8Name[16];
} DrvSclOsTsemInfoConfig_t;

typedef struct
{
    unsigned char bUsed;
    CamOsSpinlock_t stMutex;
    unsigned char u8Name[16];
    unsigned int u32flag;
} DrvSclOsSpinlockInfoConfig_t;

typedef struct
{
    unsigned char bUsed;
    unsigned int u32EventGroup;
    CamOsSpinlock_t stMutexEvent;
    CamOsCondition_t stSemaphore;
} DrvSclOsEventGroupInfoConfig_t;

typedef struct
{
    unsigned char bUsed;
    CamOsThread pstThreadInfo;
} DrvSclOsTaskInfoConfig_t;

struct _SclClk_t
{
    struct clk *pstClocks[8];
    unsigned int iClkRateHz[8];
    unsigned int iClkEnable;
    unsigned int iCurClkIdx;
    unsigned int iMaxClkIdx;
    unsigned int iCurClkRateHz;
};

typedef struct _SclClk_t SclClk_t;

unsigned int DrvSclOsGetSystemTime(void);
long long unsigned int DrvSclOsGetSystemTimeStamp(void);
unsigned int DrvSclOsTimerDiffTimeFromNow(unsigned int u32TaskTimer);
void DrvSclOsDelayTask(unsigned int u32Ms);
void DrvSclOsDelayTaskUs(unsigned int u32Us);
void DrvSclOsGetCap(DrvSclOsGetCap_t *pstCaps);
unsigned char DrvSclOsAttachInterrupt(unsigned int eIntNum, InterruptCb pIntCb, unsigned int flags, const unsigned char *name);
unsigned char DrvSclOsDetachInterrupt(unsigned int eIntNum);
unsigned char DrvSclOsEnableInterrupt(unsigned int eIntNum);
unsigned char DrvSclOsDisableInterrupt(unsigned int eIntNum);
int DrvSclOsCreateMutex(DrvSclOsAttributeType_e eAttribute, unsigned char *pMutexName1, unsigned int u32Flag);
int DrvSclOsTsemInit(unsigned int nVal);
int DrvSclOsTsemDeinit(int s32Id);
unsigned char DrvSclOsReleaseTsem(int s32Id);
unsigned char DrvSclOsObtainTsem(int s32Id);
int DrvSclOsCreateSpinlock(DrvSclOsAttributeType_e eAttribute, unsigned char *pMutexName1, unsigned int u32Flag);
unsigned char DrvSclOsDeleteMutex(int s32MutexId);
unsigned char DrvSclOsDeleteSpinlock(int s32MutexId);
unsigned char DrvSclOsObtainMutexIrq(int s32MutexId);
unsigned char DrvSclOsObtainMutex(int s32MutexId, unsigned int u32WaitMs);
unsigned char DrvSclOsReleaseMutexIrq(int s32MutexId);
unsigned char DrvSclOsReleaseMutex(int s32MutexId);
unsigned char DrvSclOsSleepTaskWork(int s32TaskId);
unsigned char DrvSclOsSetTaskWork(int s32TaskId);
int DrvSclOsCreateTask(TaskEntry pTaskEntry, unsigned int u32TaskEntryData, unsigned char bAutoStart, unsigned char *pTaskName);
unsigned char DrvSclOsDeleteTask(int s32TaskId);
inline void *DrvSclOsGetOfNode(MSOS_ST_PLATFORMDEVICE *pdev);
unsigned int DrvSclOsGetSclIrqID(HalSclIrqScTopType_e enIrqType);
unsigned int DrvSclOsSetSclIrqIDFormSys(MSOS_ST_PLATFORMDEVICE *pstPlatformDev, unsigned char u8Idx, HalSclIrqScTopType_e enIrqType);
unsigned int DrvSclOsGetSclClkID(unsigned int u32clknum);
unsigned char DrvSclOsInit(void);
void DrvSclOsExit(void);
int DrvSclOsCreateEventGroup(unsigned char *pEventName);
unsigned char DrvSclOsDeleteEventGroup(int s32EventGroupId);
unsigned char DrvSclOsSetEventIrq(int s32EventGroupId, unsigned int u32EventFlag);
unsigned char DrvSclOsSetEvent(int s32EventGroupId, unsigned int u32EventFlag);
unsigned int DrvSclOsGetEvent(int s32EventGroupId);
unsigned char DrvSclOsClearEvent(int s32EventGroupId, unsigned int u32EventFlag);
unsigned char DrvSclOsClearEventIRQ(int s32EventGroupId, unsigned int u32EventFlag);
unsigned char DrvSclOsWaitEvent(int s32EventGroupId, unsigned int u32WaitEventFlag, unsigned int *pu32RetrievedEventFlag, DrvSclOsEventWaitMoodeType_e eWaitMode, unsigned int u32WaitMs);
void *DrvSclOsMemalloc(unsigned int size, unsigned int flags);
inline void DrvSclOsMemFree(void *pVirAddr);
void *DrvSclOsVirMemalloc(unsigned int size);
void DrvSclOsVirMemFree(void *pVirAddr);
void *DrvSclOsMemcpy(void *pstCfg, const void *pstInformCfg, unsigned int size);
void *DrvSclOsMemset(void *pstCfg, unsigned int val, unsigned int size);
void DrvSclOsStrcat(unsigned char *pstCfg, unsigned char *name);
unsigned int DrvSclOsCopyFromUser(void *to, const void *from, unsigned int n);
unsigned int DrvSclOsCopyToUser(void *to, const void *from, unsigned int n);
void DrvSclOsChipFlushCacheRange(DrvSclOsDmemBusType_t DmemAddr, unsigned int u32Size);
DrvSclOsAccessRegType_e DrvSclOsGetAccessRegMode(void);
void DrvSclOsSetAccessRegMode(DrvSclOsAccessRegType_e enAccMode);
unsigned int DrvSclOsPa2Miu(DrvSclOsDmemBusType_t addr);
DrvSclOsDmemBusType_t DrvSclOsMiu2Pa(DrvSclOsDmemBusType_t addr);
void DrvSclOsKeepAllocFunction(DrvSclOsAllocPhyMem_t *pstAlloc);
void DrvSclOsDirectMemFlush(DrvSclOsDmemBusType_t DmemAddr, unsigned int u32Size);
inline void *DrvSclOsDirectMemAlloc(unsigned char *name, unsigned int size, DrvSclOsDmemBusType_t *ptAddr);
void DrvSclOsDirectMemFree(const unsigned char *name, unsigned int size, void *virt, DrvSclOsDmemBusType_t addr);
unsigned int _DrvSclOsSplit(unsigned char **arr, unsigned char *str, unsigned char *del);
void DrvSclOsSplitString(unsigned char *str, DrvSclOsStringConfig_t *pstStrCfg);
unsigned int DrvSclOsStrToL(unsigned char *str, short unsigned int u16Base, unsigned int *pValue);
unsigned int DrvSclOsStrcmp(unsigned char *str, const unsigned char *dstr);
inline struct file *DrvSclFsOpenFile(unsigned char *path, unsigned int flag, unsigned int mode);
inline unsigned int DrvSclFsGetSize(struct file *fp);
unsigned int DrvSclFsReadFile(struct file *fp, unsigned char *buf, unsigned int readlen);
unsigned int DrvSclFsWriteFile(struct file *fp, unsigned char *buf, unsigned int writelen);
unsigned int DrvSclFsCloseFile(struct file *fp);
unsigned int DrvSclOsInitFclk1(MSOS_ST_PLATFORMDEVICE *pstPlatformDev, unsigned int u32MaxClkIdx);
unsigned int DrvSclOsDeInitFclk1(MSOS_ST_PLATFORMDEVICE *pstPlatformDev);
void DrvSclOsSetFclk1(MSOS_ST_PLATFORMDEVICE *pstPlatformDev, unsigned int u32SclFclk);
void DrvSclOsSetFclk1ByIndex(MSOS_ST_PLATFORMDEVICE *pstPlatformDev, unsigned int u32ClkIdx);
void DrvSclOsCloseFclk1(MSOS_ST_PLATFORMDEVICE *pstPlatformDev);
unsigned int DrvSclOsGetFclk1Rate(void);
unsigned int DrvSclOsGetFclk1Enable(void);

CamOsSpinlock_t _SclOs_EventGroup_Mutex;

CamOsSpinlock_t _SclOs_Task_Mutex;

CamOsSpinlock_t _SclOs_Mutex_Mutex;

static DrvSclOsMutexInfoConfig_t _SclOs_Mutex_Info[SCLOS_MUTEX_MAX];

static DrvSclOsTsemInfoConfig_t _SclOs_Tsem_Info[SCLOS_TSEM_MAX];

static DrvSclOsSpinlockInfoConfig_t _SclOs_Spinlock_Info[SCLOS_SPINLOCK_MAX];

static DrvSclOsAccessRegType_e gbAccessRegMode;

static DrvSclOsTaskInfoConfig_t _SclOs_Task_Info[SCLOS_TASK_MAX];

static DrvSclOsEventGroupInfoConfig_t _SclOs_EventGroup_Info[SCLOS_EVENTGROUP_MAX];

static unsigned int m_u32SclIrqID[E_HAL_SCLIRQ_SCTOP_NUM];

unsigned int gu32Init;

unsigned char gbInit;

DrvSclOsAllocPhyMem_t gstSclOsAlloc;

unsigned int DrvSclOsGetSystemTime(void)
{
    CamOsTimespec_t ts;

    CamOsGetTimeOfDay(&ts);
    return ts.nSec * 1000 + ts.nNanoSec / 1000000;
}

long long unsigned int DrvSclOsGetSystemTimeStamp(void)
{
    long long unsigned int u64TimeStamp;
    CamOsTimespec_t stRes;

    CamOsGetMonotonicTime(&stRes);
    u64TimeStamp = (long long unsigned int)stRes.nSec * 1000000 + stRes.nNanoSec / 1000;

    return u64TimeStamp;
}

unsigned int DrvSclOsTimerDiffTimeFromNow(unsigned int u32TaskTimer)
{
    return (DrvSclOsGetSystemTime() - u32TaskTimer);
}

void DrvSclOsDelayTask(unsigned int u32Ms)
{
    CamOsMsSleep(u32Ms);
}

void DrvSclOsDelayTaskUs(unsigned int u32Us)
{
    CamOsUsDelay(u32Us);
}

void DrvSclOsGetCap(DrvSclOsGetCap_t *pstCaps)
{
    pstCaps->nbFrmBufDvr = 0;
    pstCaps->nbFrmBufCam = 1;
    pstCaps->nbRealTime  = 1;
}

unsigned char DrvSclOsAttachInterrupt(unsigned int eIntNum, InterruptCb pIntCb, unsigned int flags, const unsigned char *name)
{
    return CamOsIrqRequest(eIntNum, (CamOsIrqHandler)pIntCb, (const char *)name, NULL);
}

unsigned char DrvSclOsDetachInterrupt(unsigned int eIntNum)
{
    CamOsIrqFree(eIntNum, NULL);

    return TRUE;
}

unsigned char DrvSclOsEnableInterrupt(unsigned int eIntNum)
{
    CamOsIrqEnable(eIntNum);

    return TRUE;
}

unsigned char DrvSclOsDisableInterrupt(unsigned int eIntNum)
{
    CamOsIrqDisable(eIntNum);

    return TRUE;
}

int DrvSclOsCreateMutex(DrvSclOsAttributeType_e eAttribute, unsigned char *pMutexName1, unsigned int u32Flag)
{
    int s32Id, s32LstUnused = SCLOS_MUTEX_MAX;
    unsigned char pMutexName[SCLOS_MUTEX_NAME_LENGTH];
    unsigned int u32MaxLen;

    u32MaxLen = (strlen((const char *)pMutexName1) >= (SCLOS_MUTEX_NAME_LENGTH - 1)) ? (SCLOS_MUTEX_NAME_LENGTH - 1) : strlen((const char *)pMutexName1);
    if (u32MaxLen == 0)
    {
        return -1;
    }

    strncpy((char *)pMutexName, (const char *)pMutexName1, u32MaxLen);
    pMutexName[u32MaxLen] = '\0';

    for (s32Id = 0; s32Id < SCLOS_MUTEX_MAX; s32Id++)
    {
        if (TRUE == _SclOs_Mutex_Info[s32Id].bUsed)
        {
            if (0 == strcmp((const char *)_SclOs_Mutex_Info[s32Id].u8Name, (const char *)pMutexName))
            {
                break;
            }
        }
        else if ((FALSE == _SclOs_Mutex_Info[s32Id].bUsed) && (SCLOS_MUTEX_MAX == s32LstUnused))
        {
            s32LstUnused = s32Id;
        }
    }

    if ((SCLOS_MUTEX_MAX == s32Id) && (SCLOS_MUTEX_MAX > s32LstUnused))
    {
        _SclOs_Mutex_Info[s32LstUnused].bUsed = TRUE;
        CamOsMutexInit(&_SclOs_Mutex_Info[s32LstUnused].stMutex);
        s32Id = s32LstUnused;
    }

    s32Id |= SCLOS_ID_PREFIX;

    return s32Id;
}

int DrvSclOsTsemInit(unsigned int nVal)
{
    int s32Id, s32LstUnused = SCLOS_TSEM_MAX;
    static unsigned char u8cnt = '0';
    unsigned char u8TsemName[SCLOS_MUTEX_NAME_LENGTH] = "Tsem_Mutex";

    for (s32Id = 0; s32Id < SCLOS_TSEM_MAX; s32Id++)
    {
        if (TRUE == _SclOs_Tsem_Info[s32Id].bUsed)
        {
            if (0 == strcmp((const char *)_SclOs_Tsem_Info[s32Id].u8Name, (const char *)u8TsemName))
            {
                break;
            }
        }
        else if ((FALSE == _SclOs_Tsem_Info[s32Id].bUsed) && (SCLOS_TSEM_MAX == s32LstUnused))
        {
            s32LstUnused = s32Id;
        }
    }

    if ((SCLOS_TSEM_MAX == s32Id) && (SCLOS_TSEM_MAX > s32LstUnused))
    {
        _SclOs_Tsem_Info[s32LstUnused].bUsed = TRUE;
        CamOsTsemInit(&_SclOs_Tsem_Info[s32LstUnused]._SclOs_Lock_Mutex_t, 1);
        s32Id = s32LstUnused;
    }

    s32Id |= SCLOS_ID_PREFIX;

    u8cnt++;

    return s32Id;
}

int DrvSclOsTsemDeinit(int s32Id)
{
    if ((s32Id & SCLOS_ID_PREFIX_MASK) != SCLOS_ID_PREFIX)
    {
        return FALSE;
    }
    else
    {
        s32Id &= SCLOS_ID_MASK;
    }

    CamOsTsemDeinit(&_SclOs_Tsem_Info[s32Id]._SclOs_Lock_Mutex_t);
    _SclOs_Tsem_Info[s32Id].bUsed = FALSE;
    return TRUE;
}

unsigned char DrvSclOsReleaseTsem(int s32Id)
{
    if ((s32Id & SCLOS_ID_PREFIX_MASK) != SCLOS_ID_PREFIX)
    {
        return FALSE;
    }
    else
    {
        s32Id &= SCLOS_ID_MASK;
    }

    CamOsTsemUp(&_SclOs_Tsem_Info[s32Id]._SclOs_Lock_Mutex_t);
    return TRUE;
}

unsigned char DrvSclOsObtainTsem(int s32Id)
{
    if ((s32Id & SCLOS_ID_PREFIX_MASK) != SCLOS_ID_PREFIX)
    {
        return FALSE;
    }
    else
    {
        s32Id &= SCLOS_ID_MASK;
    }

    CamOsTsemDown(&_SclOs_Tsem_Info[s32Id]._SclOs_Lock_Mutex_t);
    return TRUE;
}

int DrvSclOsCreateSpinlock(DrvSclOsAttributeType_e eAttribute, unsigned char *pMutexName1, unsigned int u32Flag)
{
    int s32Id, s32LstUnused = SCLOS_SPINLOCK_MAX;
    unsigned char pMutexName[SCLOS_MUTEX_NAME_LENGTH];
    unsigned int u32MaxLen;

    if (NULL == pMutexName1)
    {
        return -1;
    }
    if (strlen((const char *)pMutexName1) >= (SCLOS_MUTEX_NAME_LENGTH - 1))
    {
        CamOsPrintf(KERN_WARNING "%s: Warning strlen(%s) is longer than SCLOS_MUTEX_NAME_LENGTH(%d). Oversize u8 will be discard.\n",
                    __FUNCTION__, pMutexName1, SCLOS_MUTEX_NAME_LENGTH);
    }
    if (0 == (u32MaxLen = (strlen((const char *)pMutexName1) >= (SCLOS_MUTEX_NAME_LENGTH - 1)) ? (SCLOS_MUTEX_NAME_LENGTH - 1) : strlen((const char *)pMutexName1)))
    {
        return -1;
    }
    strncpy((char *)pMutexName, (const char *)pMutexName1, u32MaxLen);
    pMutexName[u32MaxLen] = '\0';

    CamOsSpinLockIrqSave(&_SclOs_Mutex_Mutex);
    for (s32Id = 0; s32Id < SCLOS_SPINLOCK_MAX; s32Id++)
    {
        if (TRUE == _SclOs_Spinlock_Info[s32Id].bUsed)
        {
            if (0 == strcmp((const char *)_SclOs_Spinlock_Info[s32Id].u8Name, (const char *)pMutexName))
            {
                break;
            }
        }
        if ((FALSE == _SclOs_Spinlock_Info[s32Id].bUsed) && (SCLOS_SPINLOCK_MAX == s32LstUnused))
        {
            s32LstUnused = s32Id;
        }
    }
    if ((SCLOS_SPINLOCK_MAX == s32Id) && (SCLOS_SPINLOCK_MAX > s32LstUnused))
    {
        _SclOs_Spinlock_Info[s32LstUnused].bUsed = TRUE;
        strcpy((char *)_SclOs_Spinlock_Info[s32LstUnused].u8Name, (const char *)pMutexName);
        s32Id = s32LstUnused;
    }
    CamOsSpinUnlockIrqRestore(&_SclOs_Mutex_Mutex);
    if (s32LstUnused != SCLOS_SPINLOCK_MAX)
    {
        CamOsSpinInit(&_SclOs_Spinlock_Info[s32LstUnused].stMutex);
    }

    if (SCLOS_SPINLOCK_MAX <= s32Id)
    {
        return -1;
    }

    s32Id |= SCLOS_ID_PREFIX;

    return s32Id;
}

unsigned char DrvSclOsDeleteMutex(int s32MutexId)
{
    if ((s32MutexId & SCLOS_ID_PREFIX_MASK) != SCLOS_ID_PREFIX)
    {
        return FALSE;
    }
    else
    {
        s32MutexId &= SCLOS_ID_MASK;
    }

    CamOsMutexDestroy(&_SclOs_Mutex_Info[s32MutexId].stMutex);
    _SclOs_Mutex_Info[s32MutexId].bUsed = FALSE;
    return TRUE;
}

unsigned char DrvSclOsDeleteSpinlock(int s32MutexId)
{
    if ((s32MutexId & SCLOS_ID_PREFIX_MASK) != SCLOS_ID_PREFIX)
    {
        return FALSE;
    }
    else
    {
        s32MutexId &= SCLOS_ID_MASK;
    }

    CamOsSpinLockIrqSave(&_SclOs_Mutex_Mutex);

    _SclOs_Spinlock_Info[s32MutexId].bUsed     = FALSE;
    _SclOs_Spinlock_Info[s32MutexId].u8Name[0] = '\0';
    _SclOs_Spinlock_Info[s32MutexId].u32flag   = 0;
    DrvSclOsMemset(&_SclOs_Spinlock_Info[s32MutexId].stMutex, 0, sizeof(CamOsSpinlock_t));
    CamOsSpinUnlockIrqRestore(&_SclOs_Mutex_Mutex);
    return TRUE;
}

unsigned char DrvSclOsObtainMutexIrq(int s32MutexId)
{
    if ((s32MutexId & SCLOS_ID_PREFIX_MASK) != SCLOS_ID_PREFIX)
    {
        return FALSE;
    }
    else
    {
        s32MutexId &= SCLOS_ID_MASK;
    }

    CamOsSpinLockIrqSave(&_SclOs_Spinlock_Info[s32MutexId].stMutex);
    return TRUE;
}

unsigned char DrvSclOsObtainMutex(int s32MutexId, unsigned int u32WaitMs)
{
    unsigned char bRet = FALSE;

    if ((s32MutexId & SCLOS_ID_PREFIX_MASK) != SCLOS_ID_PREFIX)
    {
        return FALSE;
    }
    else
    {
        s32MutexId &= SCLOS_ID_MASK;
    }

    if (u32WaitMs == SCLOS_WAIT_FOREVER)
    {
        CamOsMutexLock(&_SclOs_Mutex_Info[s32MutexId].stMutex);
    }
    else if (u32WaitMs == 0)
    {
        bRet = (CamOsMutexTryLock(&_SclOs_Mutex_Info[s32MutexId].stMutex) == CAM_OS_OK) ? TRUE : FALSE;
    }
    else
    {
        unsigned int u32CurTime = DrvSclOsGetSystemTime();

        while (1)
        {
            if (CamOsMutexTryLock(&_SclOs_Mutex_Info[s32MutexId].stMutex) == CAM_OS_OK)
            {
                bRet = TRUE;
                break;
            }

            if ((DrvSclOsGetSystemTime() - u32CurTime) > u32WaitMs)
            {
                CamOsPrintf(KERN_WARNING "Mutext TimeOut: ID:%x \n", s32MutexId);
                bRet = FALSE;
                break;
            }
        }
    }

    return bRet;
}

unsigned char DrvSclOsReleaseMutexIrq(int s32MutexId)
{
    if ((s32MutexId & SCLOS_ID_PREFIX_MASK) != SCLOS_ID_PREFIX)
    {
        return FALSE;
    }
    else
    {
        s32MutexId &= SCLOS_ID_MASK;
    }

    CamOsSpinUnlockIrqRestore(&_SclOs_Spinlock_Info[s32MutexId].stMutex);
    return TRUE;
}

unsigned char DrvSclOsReleaseMutex(int s32MutexId)
{
    if ((s32MutexId & SCLOS_ID_PREFIX_MASK) != SCLOS_ID_PREFIX)
    {
        return FALSE;
    }
    else
    {
        s32MutexId &= SCLOS_ID_MASK;
    }

    CamOsMutexUnlock(&_SclOs_Mutex_Info[s32MutexId].stMutex);
    return TRUE;
}

unsigned char DrvSclOsSleepTaskWork(int s32TaskId)
{
    if ((s32TaskId & SCLOS_ID_PREFIX_MASK) != SCLOS_ID_PREFIX)
    {
        return FALSE;
    }
    else
    {
        s32TaskId &= SCLOS_ID_MASK;
    }

    CamOsThreadSchedule(1, CAM_OS_MAX_TIMEOUT);

    return TRUE;
}

unsigned char DrvSclOsSetTaskWork(int s32TaskId)
{
    if ((s32TaskId & SCLOS_ID_PREFIX_MASK) != SCLOS_ID_PREFIX)
    {
        return FALSE;
    }
    else
    {
        s32TaskId &= SCLOS_ID_MASK;
    }

    CamOsThreadWakeUp(_SclOs_Task_Info[s32TaskId].pstThreadInfo);
    return TRUE;
}

int DrvSclOsCreateTask(TaskEntry pTaskEntry, unsigned int u32TaskEntryData, unsigned char bAutoStart, unsigned char *pTaskName)
{
    int s32Id;
    CamOsThreadAttrb_t stCfg;

    memset(&stCfg, 0, sizeof(CamOsThreadAttrb_t));

    for (s32Id = 0; s32Id < SCLOS_TASK_MAX; s32Id++)
    {
        if (_SclOs_Task_Info[s32Id].bUsed == FALSE)
        {
            break;
        }
    }

    if (s32Id >= SCLOS_TASK_MAX)
    {
        return -1;
    }

    stCfg.nPriority = 50;
    stCfg.szName    = (char *)pTaskName;
    if (CamOsThreadCreate(&_SclOs_Task_Info[s32Id].pstThreadInfo, &stCfg, pTaskEntry, (void *)u32TaskEntryData) != CAM_OS_OK)
    {
        SCL_ERR("[SCLOS]%s create task fail\n", __FUNCTION__);
        return -1;
    }
    _SclOs_Task_Info[s32Id].bUsed = TRUE;

    if (bAutoStart)
    {
        CamOsThreadWakeUp(_SclOs_Task_Info[s32Id].pstThreadInfo);
    }
    s32Id |= SCLOS_ID_PREFIX;

    return s32Id;
}

unsigned char DrvSclOsDeleteTask(int s32TaskId)
{
    if ((s32TaskId & SCLOS_ID_PREFIX_MASK) != SCLOS_ID_PREFIX)
    {
        return FALSE;
    }
    else
    {
        s32TaskId &= SCLOS_ID_MASK;
    }

    CamOsThreadStop(_SclOs_Task_Info[s32TaskId].pstThreadInfo);
    _SclOs_Task_Info[s32TaskId].bUsed = FALSE;
    return TRUE;
}

inline void *DrvSclOsGetOfNode(MSOS_ST_PLATFORMDEVICE *pdev)
{
    void *pvofnode = pdev->dev.of_node;

    return pvofnode;
}

unsigned int DrvSclOsGetSclIrqID(HalSclIrqScTopType_e enIrqType)
{
    return m_u32SclIrqID[enIrqType];
}

unsigned int DrvSclOsSetSclIrqIDFormSys(MSOS_ST_PLATFORMDEVICE *pstPlatformDev, unsigned char u8Idx, HalSclIrqScTopType_e enIrqType)
{
    unsigned int iSclIrqId;

    iSclIrqId = CamOfIrqToResource(pstPlatformDev->dev.of_node, u8Idx, NULL);

    if (!iSclIrqId)
    {
        SCL_ERR("[%s] [%s @ %d] Can't Get scl Irq number\n", "DRV_SCL_OS", __FUNCTION__, 745);
        return -EINVAL;
    }
    else
    {
        SCL_DBG(gbDbgMessageLv[0], "[%s] Get scl Irq number = 0x%x\n", "DRV_SCL_OS", iSclIrqId);
        m_u32SclIrqID[enIrqType] = iSclIrqId;
    }
    return 0;
}

unsigned int DrvSclOsGetSclClkID(unsigned int u32clknum)
{
    return HalSclClkGetCID(u32clknum);
}

unsigned char DrvSclOsInit(void)
{
    unsigned int u32I;

    if (gbInit == FALSE)
    {
        CamOsSpinInit(&_SclOs_Task_Mutex);
        for (u32I = 0; u32I < SCLOS_TASK_MAX; u32I++)
        {
            _SclOs_Task_Info[u32I].bUsed = FALSE;
        }

        CamOsSpinInit(&_SclOs_EventGroup_Mutex);
        for (u32I = 0; u32I < SCLOS_EVENTGROUP_MAX; u32I++)
        {
            _SclOs_EventGroup_Info[u32I].bUsed = FALSE;
        }

        CamOsSpinInit(&_SclOs_Mutex_Mutex);
        for (u32I = 0; u32I < SCLOS_MUTEX_MAX; u32I++)
        {
            _SclOs_Tsem_Info[u32I].bUsed  = FALSE;
            _SclOs_Mutex_Info[u32I].bUsed = FALSE;
        }
        gbInit = TRUE;
    }
    return TRUE;
}

void DrvSclOsExit(void)
{
    gbInit = FALSE;
    DrvSclOsMemset(&_SclOs_Mutex_Mutex, 0, sizeof(CamOsSpinlock_t));
    DrvSclOsMemset(&_SclOs_Task_Mutex, 0, sizeof(CamOsSpinlock_t));
    DrvSclOsMemset(&_SclOs_EventGroup_Mutex, 0, sizeof(CamOsSpinlock_t));
}

int DrvSclOsCreateEventGroup(unsigned char *pEventName)
{
    int s32Id;

    CamOsSpinLockIrqSave(&_SclOs_EventGroup_Mutex);
    for (s32Id = 0; s32Id < SCLOS_EVENTGROUP_MAX; s32Id++)
    {
        if (_SclOs_EventGroup_Info[s32Id].bUsed == FALSE)
        {
            break;
        }
    }
    if (s32Id < SCLOS_EVENTGROUP_MAX)
    {
        _SclOs_EventGroup_Info[s32Id].bUsed         = TRUE;
        _SclOs_EventGroup_Info[s32Id].u32EventGroup = 0;
    }
    CamOsSpinUnlockIrqRestore(&_SclOs_EventGroup_Mutex);

    if (s32Id >= SCLOS_EVENTGROUP_MAX)
    {
        return -1;
    }

    CamOsConditionInit(&_SclOs_EventGroup_Info[s32Id].stSemaphore);
    CamOsSpinInit(&_SclOs_EventGroup_Info[s32Id].stMutexEvent);

    s32Id |= SCLOS_ID_PREFIX;

    return s32Id;
}

unsigned char DrvSclOsDeleteEventGroup(int s32EventGroupId)
{
    int s32Id = s32EventGroupId & SCLOS_ID_MASK;

    CamOsSpinLockIrqSave(&_SclOs_EventGroup_Mutex);
    _SclOs_EventGroup_Info[s32Id].u32EventGroup = 0;
    _SclOs_EventGroup_Info[s32Id].bUsed         = FALSE;
    CamOsSpinUnlockIrqRestore(&_SclOs_EventGroup_Mutex);

    return TRUE;
}

unsigned char DrvSclOsSetEventIrq(int s32EventGroupId, unsigned int u32EventFlag)
{
    if ((s32EventGroupId & SCLOS_ID_PREFIX_MASK) != SCLOS_ID_PREFIX)
    {
        return FALSE;
    }
    else
    {
        s32EventGroupId &= SCLOS_ID_MASK;
    }

    CamOsSpinLockIrqSave(&_SclOs_EventGroup_Info[s32EventGroupId].stMutexEvent);
    _SclOs_EventGroup_Info[s32EventGroupId].u32EventGroup |= u32EventFlag;
    CamOsSpinUnlockIrqRestore(&_SclOs_EventGroup_Info[s32EventGroupId].stMutexEvent);
    CamOsConditionWakeUpAll(&_SclOs_EventGroup_Info[s32EventGroupId].stSemaphore);

    return TRUE;
}

unsigned char DrvSclOsSetEvent(int s32EventGroupId, unsigned int u32EventFlag)
{
    if ((s32EventGroupId & SCLOS_ID_PREFIX_MASK) != SCLOS_ID_PREFIX)
    {
        return FALSE;
    }
    else
    {
        s32EventGroupId &= SCLOS_ID_MASK;
    }

    CamOsSpinLock(&_SclOs_EventGroup_Info[s32EventGroupId].stMutexEvent);
    _SclOs_EventGroup_Info[s32EventGroupId].u32EventGroup |= u32EventFlag;
    CamOsSpinUnlock(&_SclOs_EventGroup_Info[s32EventGroupId].stMutexEvent);
    CamOsConditionWakeUpAll(&_SclOs_EventGroup_Info[s32EventGroupId].stSemaphore);

    return TRUE;
}

unsigned int DrvSclOsGetEvent(int s32EventGroupId)
{
    unsigned int u32Event;

    if ((s32EventGroupId & SCLOS_ID_PREFIX_MASK) != SCLOS_ID_PREFIX)
    {
        return 0;
    }
    else
    {
        s32EventGroupId &= SCLOS_ID_MASK;
    }

    u32Event = _SclOs_EventGroup_Info[s32EventGroupId].u32EventGroup;

    return u32Event;
}

unsigned char DrvSclOsClearEvent(int s32EventGroupId, unsigned int u32EventFlag)
{
    if ((s32EventGroupId & SCLOS_ID_PREFIX_MASK) != SCLOS_ID_PREFIX)
    {
        return FALSE;
    }
    else
    {
        s32EventGroupId &= SCLOS_ID_MASK;
    }

    CamOsSpinLock(&_SclOs_EventGroup_Info[s32EventGroupId].stMutexEvent);
    _SclOs_EventGroup_Info[s32EventGroupId].u32EventGroup &= (~u32EventFlag);
    CamOsSpinUnlock(&_SclOs_EventGroup_Info[s32EventGroupId].stMutexEvent);

    return TRUE;
}

unsigned char DrvSclOsClearEventIRQ(int s32EventGroupId, unsigned int u32EventFlag)
{
    if ((s32EventGroupId & SCLOS_ID_PREFIX_MASK) != SCLOS_ID_PREFIX)
    {
        return FALSE;
    }
    else
    {
        s32EventGroupId &= SCLOS_ID_MASK;
    }

    CamOsSpinLockIrqSave(&_SclOs_EventGroup_Info[s32EventGroupId].stMutexEvent);
    _SclOs_EventGroup_Info[s32EventGroupId].u32EventGroup &= (~u32EventFlag);
    CamOsSpinUnlockIrqRestore(&_SclOs_EventGroup_Info[s32EventGroupId].stMutexEvent);

    return TRUE;
}

unsigned char DrvSclOsWaitEvent(int s32EventGroupId, unsigned int u32WaitEventFlag, unsigned int *pu32RetrievedEventFlag, DrvSclOsEventWaitMoodeType_e eWaitMode, unsigned int u32WaitMs)
{
    unsigned char bRet = FALSE;
    unsigned char bAnd;
    unsigned char bClear;
    unsigned char bTimeout = 0;
    long long unsigned int u64TimeStamp;
    int s32TimeDiff;

    u64TimeStamp            = DrvSclOsGetSystemTimeStamp();
    *pu32RetrievedEventFlag = 0;

    if (!u32WaitEventFlag)
    {
        return FALSE;
    }

    if ((s32EventGroupId & SCLOS_ID_PREFIX_MASK) != SCLOS_ID_PREFIX)
    {
        return FALSE;
    }
    else
    {
        s32EventGroupId &= SCLOS_ID_MASK;
    }

    bClear = ((E_DRV_SCLOS_EVENT_MD_AND_CLEAR == eWaitMode) || (E_DRV_SCLOS_EVENT_MD_OR_CLEAR == eWaitMode)) ? TRUE : FALSE;
    bAnd   = ((E_DRV_SCLOS_EVENT_MD_AND == eWaitMode) || (E_DRV_SCLOS_EVENT_MD_AND_CLEAR == eWaitMode)) ? TRUE : FALSE;

    if (u32WaitMs == SCLOS_WAIT_FOREVER)
    {
        if (bAnd)
        {
            CamOsConditionWait(&_SclOs_EventGroup_Info[s32EventGroupId].stSemaphore,
                               ((_SclOs_EventGroup_Info[s32EventGroupId].u32EventGroup & u32WaitEventFlag) == u32WaitEventFlag));
        }
        else
        {
            CamOsConditionWait(&_SclOs_EventGroup_Info[s32EventGroupId].stSemaphore,
                               ((_SclOs_EventGroup_Info[s32EventGroupId].u32EventGroup & u32WaitEventFlag) != 0));
        }
    }
    else
    {
        if (bAnd)
        {
            bTimeout = CamOsConditionTimedWait(&_SclOs_EventGroup_Info[s32EventGroupId].stSemaphore,
                                               ((_SclOs_EventGroup_Info[s32EventGroupId].u32EventGroup & u32WaitEventFlag) == u32WaitEventFlag),
                                               u32WaitMs);
        }
        else
        {
            bTimeout = CamOsConditionTimedWait(&_SclOs_EventGroup_Info[s32EventGroupId].stSemaphore,
                                               ((_SclOs_EventGroup_Info[s32EventGroupId].u32EventGroup & u32WaitEventFlag) != 0),
                                               u32WaitMs);
        }

        if (bTimeout)
        {
            s32TimeDiff = DrvSclOsGetSystemTimeStamp() - u64TimeStamp;
            CamOsPrintf(KERN_DEBUG "[SCLOS]wait timeout @%llu diff:@%u\n", u64TimeStamp, s32TimeDiff);
        }
    }

    *pu32RetrievedEventFlag = _SclOs_EventGroup_Info[s32EventGroupId].u32EventGroup & u32WaitEventFlag;

    bRet = (bAnd) ? (*pu32RetrievedEventFlag == u32WaitEventFlag) : (0 != *pu32RetrievedEventFlag);
    if (bRet && bClear)
    {
        CamOsSpinLock(&_SclOs_EventGroup_Info[s32EventGroupId].stMutexEvent);
        _SclOs_EventGroup_Info[s32EventGroupId].u32EventGroup &= ~*pu32RetrievedEventFlag;
        CamOsSpinUnlock(&_SclOs_EventGroup_Info[s32EventGroupId].stMutexEvent);
    }

    return bRet;
}

void *DrvSclOsMemalloc(unsigned int size, unsigned int flags)
{
    return CamOsMemAlloc(size);
}

inline void DrvSclOsMemFree(void *pVirAddr)
{
    CamOsMemRelease(pVirAddr);
}

void *DrvSclOsVirMemalloc(unsigned int size)
{
    void *vp = CamOsMemAlloc(size);

    return vp;
}

void DrvSclOsVirMemFree(void *pVirAddr)
{
    CamOsMemRelease(pVirAddr);
}

void *DrvSclOsMemcpy(void *pstCfg, const void *pstInformCfg, unsigned int size)
{
    return memcpy(pstCfg, pstInformCfg, size);
}

void *DrvSclOsMemset(void *pstCfg, unsigned int val, unsigned int size)
{
    return memset(pstCfg, val, size);
}

void DrvSclOsStrcat(unsigned char *pstCfg, unsigned char *name)
{
    strcat((char *)pstCfg, (const char *)name);
}

unsigned int DrvSclOsCopyFromUser(void *to, const void *from, unsigned int n)
{
    return CamOsCopyFromUpperLayer(to, from, n);
}

unsigned int DrvSclOsCopyToUser(void *to, const void *from, unsigned int n)
{
    return CamOsCopyToUpperLayer(to, from, n);
}

void DrvSclOsChipFlushCacheRange(DrvSclOsDmemBusType_t DmemAddr, unsigned int u32Size)
{
    CamOsMemFlush((void *)DmemAddr, u32Size);
}

DrvSclOsAccessRegType_e DrvSclOsGetAccessRegMode(void)
{
    return gbAccessRegMode;
}

void DrvSclOsSetAccessRegMode(DrvSclOsAccessRegType_e enAccMode)
{
    gbAccessRegMode = enAccMode;
}

unsigned int DrvSclOsPa2Miu(DrvSclOsDmemBusType_t addr)
{
    return (unsigned int)CamOsDirectMemPhysToMiu((void *)addr);
}

DrvSclOsDmemBusType_t DrvSclOsMiu2Pa(DrvSclOsDmemBusType_t addr)
{
    return (DrvSclOsDmemBusType_t)CamOsDirectMemMiuToPhys((void *)addr);
}

void DrvSclOsKeepAllocFunction(DrvSclOsAllocPhyMem_t *pstAlloc)
{
    if (pstAlloc)
    {
        gstSclOsAlloc.SclOsAlloc       = pstAlloc->SclOsAlloc;
        gstSclOsAlloc.SclOsFree        = pstAlloc->SclOsFree;
        gstSclOsAlloc.SclOsmap         = pstAlloc->SclOsmap;
        gstSclOsAlloc.SclOsunmap       = pstAlloc->SclOsunmap;
        gstSclOsAlloc.SclOsflush_cache = pstAlloc->SclOsflush_cache;
    }
}

void DrvSclOsDirectMemFlush(DrvSclOsDmemBusType_t DmemAddr, unsigned int u32Size)
{
    if (gstSclOsAlloc.SclOsflush_cache)
    {
        gstSclOsAlloc.SclOsflush_cache((void *)DmemAddr, u32Size);
    }
    else
    {
        CamOsMemFlush((void *)DmemAddr, u32Size);
    }
}

inline void *DrvSclOsDirectMemAlloc(unsigned char *name, unsigned int size, DrvSclOsDmemBusType_t *ptAddr)
{
    if (ptAddr == NULL)
    {
        return NULL;
    }

    if (gstSclOsAlloc.SclOsAlloc)
    {
        void *                 pv         = NULL;
        long long unsigned int u64phyAddr = 0;

        if (gstSclOsAlloc.SclOsAlloc(NULL, size, &u64phyAddr) == 0)
        {
            *ptAddr = (DrvSclOsDmemBusType_t)u64phyAddr;
            pv      = gstSclOsAlloc.SclOsmap(u64phyAddr, size, 0);
        }
        return pv;
    }
    else
    {
        DrvSclOsDmemBusType_t u64phyAddr = 0;
        DrvSclOsDmemBusType_t u64VirAddr = 0;
        DrvSclOsDmemBusType_t u64MiuAddr = 0;
        CamOsRet_e            eCamOsRet;

        eCamOsRet = CamOsDirectMemAlloc((const char *)name, size, (void **)&u64VirAddr, (void **)&u64phyAddr, (void **)&u64MiuAddr);

        if (eCamOsRet == CAM_OS_OK)
        {
            *ptAddr = u64MiuAddr;
        }
        else
        {
            CamOsPrintf(KERN_WARNING "\033[1;31m[%s @ %d] CamOsDirectMemAlloc() Fail\n\033[m", __FUNCTION__, 1262);
            *ptAddr = 0;
        }

        return (void *)u64VirAddr;
    }
}

void DrvSclOsDirectMemFree(const unsigned char *name, unsigned int size, void *virt, DrvSclOsDmemBusType_t addr)
{
    if (gstSclOsAlloc.SclOsFree)
    {
        gstSclOsAlloc.SclOsunmap(virt);
        gstSclOsAlloc.SclOsFree((long long unsigned int)addr);
    }
    else
    {
        CamOsDirectMemRelease(virt, size);
    }
}

unsigned int _DrvSclOsSplit(unsigned char **arr, unsigned char *str, unsigned char *del)
{
    unsigned char *cur   = str;
    unsigned char *token = NULL;
    unsigned int   cnt   = 0;

    token = (unsigned char *)strsep((char **)&cur, (const char *)del);
    while (token)
    {
        arr[cnt] = token;
        token    = (unsigned char *)strsep((char **)&cur, (const char *)del);
        cnt++;
    }
    return cnt;
}

void DrvSclOsSplitString(unsigned char *str, DrvSclOsStringConfig_t *pstStrCfg)
{
    unsigned char del[2] = " ";
    unsigned int  len;

    pstStrCfg->argc = _DrvSclOsSplit(pstStrCfg->argv, str, del);
    len             = strlen((const char *)pstStrCfg->argv[pstStrCfg->argc - 1]);
    pstStrCfg->argv[pstStrCfg->argc - 1][len - 1] = '\0';
}

unsigned int DrvSclOsStrToL(unsigned char *str, short unsigned int u16Base, unsigned int *pValue)
{
    *pValue = CamOsStrtol((const char *)str, NULL, u16Base);

    return 1;
}

unsigned int DrvSclOsStrcmp(unsigned char *str, const unsigned char *dstr)
{
    unsigned int ret;

    ret = strcmp((const char *)str, (const char *)dstr);
    return ret;
}

inline struct file *DrvSclFsOpenFile(unsigned char *path, unsigned int flag, unsigned int mode)
{
    struct file *filp = NULL;
    mm_segment_t oldfs;
    unsigned int err = 0;

    oldfs = get_fs();
    set_fs(get_ds());
    filp = filp_open((const char *)path, flag, mode);
    set_fs(oldfs);

    if (IS_ERR(filp))
    {
        err = PTR_ERR(filp);
        CamOsPrintf(KERN_WARNING "\033[1;31m[%s @ %d] Open File Fail\n\033[m", __FUNCTION__, 1336);
        return NULL;
    }
    return filp;
}

inline unsigned int DrvSclFsGetSize(struct file *fp)
{
    off_t  retval;
    loff_t res_cur;
    loff_t res_end;

    if (IS_ERR(fp))
    {
        CamOsPrintf(KERN_WARNING "\033[1;31m[%s - %d] NULL PTR_ERR_fp=%d\n\033[m", __FUNCTION__, 1351, PTR_ERR(fp));
        return 0;
    }

    res_cur = vfs_llseek(fp, 0, SEEK_CUR);
    if ((off_t)res_cur != res_cur)
    {
        return 0;
    }

    res_end = vfs_llseek(fp, 0, SEEK_END);
    vfs_llseek(fp, res_cur, SEEK_SET);

    if ((off_t)res_end != res_end)
    {
        return 0;
    }

    retval = res_end - res_cur;

    return retval;
}

unsigned int DrvSclFsReadFile(struct file *fp, unsigned char *buf, unsigned int readlen)
{
    mm_segment_t           oldfs;
    unsigned int           ret;
    long long unsigned int offset = 0;

    oldfs = get_fs();
    set_fs(get_ds());

    ret = vfs_read(fp, (char __user *)buf, readlen, (loff_t *)&offset);

    set_fs(oldfs);
    return ret;
}

unsigned int DrvSclFsWriteFile(struct file *fp, unsigned char *buf, unsigned int writelen)
{
    mm_segment_t           oldfs;
    unsigned int           ret;
    long long unsigned int offset = 0;

    oldfs = get_fs();
    set_fs(get_ds());

    ret = vfs_write(fp, (const char __user *)buf, writelen, (loff_t *)&offset);

    set_fs(oldfs);
    return ret;
}

unsigned int DrvSclFsCloseFile(struct file *fp)
{
    filp_close(fp, NULL);

    return 0;
}

static SclClk_t m_stSclClkCfg;

unsigned int DrvSclOsInitFclk1(MSOS_ST_PLATFORMDEVICE *pstPlatformDev, unsigned int u32MaxClkIdx)
{
    struct device_node *dev_node;
    struct clk *        clock;
    unsigned int        i;
    unsigned int        num_parents;

    if (pstPlatformDev)
    {
        dev_node = DrvSclOsGetOfNode(pstPlatformDev);
    }
    else
    {
        return -1;
    }

    num_parents = CamOfClkGetParentCount(dev_node);

    m_stSclClkCfg.iClkEnable    = 0;
    m_stSclClkCfg.iCurClkIdx    = 0;
    m_stSclClkCfg.iMaxClkIdx    = u32MaxClkIdx;
    m_stSclClkCfg.iCurClkRateHz = 0;

    for (i = 0; i < u32MaxClkIdx; i++)
    {
        if (i == 0)
        {
            clock = of_clk_get(dev_node, i);
            if (IS_ERR(clock))
            {
                SCL_ERR("[%s] [%s @ %d] of_clk_get [%d] wrong\n", "DRV_SCL_SYSFS", __FUNCTION__, 1463, i);
                return 0;
            }

            m_stSclClkCfg.pstClocks[i] = clock;

            clock = CamClkGetParentByIndex(__CamClkGetHw(clock), i)->clk;
            if (IS_ERR(clock))
            {
                SCL_ERR("[%s] [%s @ %d] CamClkGetParentByIndex [%d] wrong\n", "DRV_SCL_SYSFS", __FUNCTION__, 1471, i);
                return 0;
            }

            m_stSclClkCfg.iClkRateHz[i] = CamClkGetRate(clock);
        }
        else
        {
            clock = CamClkGetParentByIndex(__CamClkGetHw(m_stSclClkCfg.pstClocks[0]), i)->clk;
            if (IS_ERR(clock))
            {
                SCL_ERR("[%s] [%s @ %d] CamClkGetParentByIndex [%d] wrong\n", "DRV_SCL_SYSFS", __FUNCTION__, 1481, i);
                break;
            }

            m_stSclClkCfg.pstClocks[i]  = m_stSclClkCfg.pstClocks[0];
            m_stSclClkCfg.iClkRateHz[i] = CamClkGetRate(clock);
        }

        SCL_DBG(gbDbgMessageLv[0], "[%s] [%s @ %d] init clock [%d] ok [%d] Hz\n", "DRV_SCL_SYSFS", __FUNCTION__, 1488, i,
                m_stSclClkCfg.iClkRateHz[i]);
    }

    return 0;
}

unsigned int DrvSclOsDeInitFclk1(MSOS_ST_PLATFORMDEVICE *pstPlatformDev)
{
    struct clk * clock;
    unsigned int i;

    for (i = 0; i < m_stSclClkCfg.iMaxClkIdx; i++)
    {
        if (i == 0)
        {
            clock = m_stSclClkCfg.pstClocks[i];
            if (clock)
            {
                clk_put(clock);
            }
        }
        m_stSclClkCfg.pstClocks[i]  = NULL;
        m_stSclClkCfg.iClkRateHz[i] = 0;
    }

    m_stSclClkCfg.iClkEnable    = 0;
    m_stSclClkCfg.iCurClkIdx    = 0;
    m_stSclClkCfg.iMaxClkIdx    = 0;
    m_stSclClkCfg.iCurClkRateHz = 0;

    SCL_DBG(gbDbgMessageLv[0], "[%s] [%s @ %d] deinit clock ok\n", "DRV_SCL_SYSFS", __FUNCTION__, 1522);

    return 0;
}

void DrvSclOsSetFclk1(MSOS_ST_PLATFORMDEVICE *pstPlatformDev, unsigned int u32SclFclk)
{
    struct device_node *dev_node = NULL;
    struct clk *        clock;
    unsigned int        i;

    if (pstPlatformDev)
    {
        dev_node = DrvSclOsGetOfNode(pstPlatformDev);
    }

    for (i = 0; i < m_stSclClkCfg.iMaxClkIdx; i++)
    {
        if (m_stSclClkCfg.iClkRateHz[i] == u32SclFclk)
        {
            break;
        }
    }

    if (i == m_stSclClkCfg.iMaxClkIdx)
    {
        if (genScinit != E_SCLOS_INIT_BY_CREATE)
        {
            SCL_ERR("[%s] [%s @ %d] Pre-set clock rate [%d] Hz.\n", "DRV_SCL_SYSFS", __FUNCTION__, 1550, u32SclFclk);
        }
        else
        {
            SCL_ERR("[%s] [%s @ %d] Can't find clock idx, desired rate [%d] Hz\n", "DRV_SCL_SYSFS", __FUNCTION__, 1554, u32SclFclk);
        }
        return;
    }

    m_stSclClkCfg.iCurClkIdx    = i;
    m_stSclClkCfg.iCurClkRateHz = u32SclFclk;
    m_stSclClkCfg.iClkEnable    = 1;

    if (dev_node)
    {
        clock = m_stSclClkCfg.pstClocks[i];

        if (clock)
        {
            SCL_DBG(gbDbgMessageLv[0], "[%s] [%s @ %d] set clock [%d] ok [%d] Hz\n", "DRV_SCL_SYSFS", __FUNCTION__, 1569, i, u32SclFclk);
            CamClkSetParent(clock, CamClkGetParentByIndex(__CamClkGetHw(clock), i)->clk);
            CamClkSetRate(clock, m_stSclClkCfg.iCurClkRateHz);

            CamClkPrepareEnable(clock);
        }
    }
    else
    {
        DrvSclDebugSetFclk1ClockRate(u32SclFclk);
    }
}

void DrvSclOsSetFclk1ByIndex(MSOS_ST_PLATFORMDEVICE *pstPlatformDev, unsigned int u32ClkIdx)
{
    struct device_node *dev_node = NULL;
    struct clk *        clock;

    if (pstPlatformDev)
    {
        dev_node = DrvSclOsGetOfNode(pstPlatformDev);
    }

    if (m_stSclClkCfg.iMaxClkIdx == 0)
    {
        m_stSclClkCfg.iMaxClkIdx = DrvSclDebugGetSupportFclk1ClockNum();
    }

    if (u32ClkIdx >= m_stSclClkCfg.iMaxClkIdx)
    {
        SCL_ERR("[%s] [%s @ %d] clock idx [%d] over max [%d]\n", "DRV_SCL_SYSFS", __FUNCTION__, 1599, u32ClkIdx,
                m_stSclClkCfg.iMaxClkIdx);
        return;
    }

    m_stSclClkCfg.iCurClkIdx    = u32ClkIdx;
    m_stSclClkCfg.iCurClkRateHz = m_stSclClkCfg.iClkRateHz[u32ClkIdx];
    m_stSclClkCfg.iClkEnable    = 1;

    if (dev_node)
    {
        clock = m_stSclClkCfg.pstClocks[u32ClkIdx];

        if (clock)
        {
            SCL_DBG(gbDbgMessageLv[0], "[%s] [%s @ %d] set clock [%d] ok [%d] Hz\n", "DRV_SCL_SYSFS", __FUNCTION__, 1613, u32ClkIdx,
                    m_stSclClkCfg.iCurClkRateHz);
            CamClkSetParent(clock, CamClkGetParentByIndex(__CamClkGetHw(clock), u32ClkIdx)->clk);
            CamClkSetRate(clock, m_stSclClkCfg.iCurClkRateHz);

            CamClkPrepareEnable(clock);
        }
    }
    else
    {
        DrvSclDebugSetFclk1ClockRate(m_stSclClkCfg.iCurClkRateHz);
    }
}

void DrvSclOsCloseFclk1(MSOS_ST_PLATFORMDEVICE *pstPlatformDev)
{
    struct device_node *dev_node = NULL;
    struct clk *        clock;

    if (pstPlatformDev)
    {
        dev_node = DrvSclOsGetOfNode(pstPlatformDev);
    }

    m_stSclClkCfg.iClkEnable = 0;

    if (dev_node)
    {
        clock = m_stSclClkCfg.pstClocks[m_stSclClkCfg.iCurClkIdx];

        if (clock)
        {
            SCL_DBG(gbDbgMessageLv[0], "[%s] [%s @ %d] close clock [%d] ok\n", "DRV_SCL_SYSFS", __FUNCTION__, 1645,
                    m_stSclClkCfg.iCurClkIdx);
            CamClkSetParent(clock, CamClkGetParentByIndex(__CamClkGetHw(clock), 0)->clk);
            CamClkDisableUnprepare(clock);
        }
    }
    else
    {
        DrvSclDebugSetFclk1ClockRate(0);
    }
}

unsigned int DrvSclOsGetFclk1Rate(void)
{
    return m_stSclClkCfg.iCurClkRateHz;
}

unsigned int DrvSclOsGetFclk1Enable(void)
{
    return m_stSclClkCfg.iClkEnable;
}

EXPORT_SYMBOL(MHalVpeCreateSclInstance);
EXPORT_SYMBOL(MHalVpeDestroySclInstance);
EXPORT_SYMBOL(MHalVpeSclInstanceAttach);
EXPORT_SYMBOL(MHalVpeSclInstanceDetach);
EXPORT_SYMBOL(MHalVpeSclDbgLevel);
EXPORT_SYMBOL(MHalVpeSclPreCropConfig);
EXPORT_SYMBOL(MHalVpeSclPortSizeConfig);
EXPORT_SYMBOL(MHalVpeSclRotationConfig);
EXPORT_SYMBOL(MHalVpeSclPortMirrorFlipConfig);
EXPORT_SYMBOL(MHalVpeSclDmaPortConfig);
EXPORT_SYMBOL(MHalVpeSclProcess);
EXPORT_SYMBOL(MHalVpeSclSetWaitDone);
EXPORT_SYMBOL(MHalVpeSclGetQpHistogram);
EXPORT_SYMBOL(MHalVpeSclGetIrqNum);
EXPORT_SYMBOL(MHalVpeSclEnableIrq);
EXPORT_SYMBOL(MHalVpeSclClearIrq);
EXPORT_SYMBOL(MHalVpeSclCheckIrq);
EXPORT_SYMBOL(MHalVpeSclGetActiveBuf);
EXPORT_SYMBOL(MHalVpeSclInit);
EXPORT_SYMBOL(MHalVpeSclDeInit);
EXPORT_SYMBOL(MHalVpeSclReset);
EXPORT_SYMBOL(MHalVpeSclSendSwMessage);
EXPORT_SYMBOL(MHalVpeSclReceiveSwMessage);

EXPORT_SYMBOL(DrvSclOsSplitString);
EXPORT_SYMBOL(DrvSclOsStrToL);
EXPORT_SYMBOL(DrvSclOsStrcmp);
EXPORT_SYMBOL(DrvSclOsStrcat);
EXPORT_SYMBOL(DrvSclOsGetSystemTimeStamp);
EXPORT_SYMBOL(DrvSclOsDelayTask);
EXPORT_SYMBOL(DrvSclOsDirectMemAlloc);
EXPORT_SYMBOL(DrvSclOsDirectMemFree);
EXPORT_SYMBOL(DrvSclOsMemalloc);
EXPORT_SYMBOL(DrvSclOsMemset);
EXPORT_SYMBOL(DrvSclOsMemFree);
EXPORT_SYMBOL(DrvSclOsAttachInterrupt);
EXPORT_SYMBOL(DrvSclOsDetachInterrupt);
EXPORT_SYMBOL(DrvSclOsEnableInterrupt);
EXPORT_SYMBOL(DrvSclOsDisableInterrupt);

EXPORT_SYMBOL(DrvSclDebugSetPatgenEx);
EXPORT_SYMBOL(DrvSclDebugProcShow);
EXPORT_SYMBOL(DrvSclDebugStatisticShow);
EXPORT_SYMBOL(DrvSclDebugSetDbgInst);
EXPORT_SYMBOL(DrvSclDebugSetMsgDbgLevel);

EXPORT_SYMBOL(DrvSclModuleSetClk);
EXPORT_SYMBOL(DrvSclModuleGetClk);

EXPORT_SYMBOL(DrvSclFsOpenFile);
EXPORT_SYMBOL(DrvSclFsGetSize);
EXPORT_SYMBOL(DrvSclFsReadFile);
EXPORT_SYMBOL(DrvSclFsWriteFile);
EXPORT_SYMBOL(DrvSclFsCloseFile);

EXPORT_SYMBOL(gbDbgMessageLv);
