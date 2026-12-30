#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/fs.h>
#include <linux/clk.h>
#include <linux/uaccess.h>
#include <linux/jiffies.h>
#include <linux/wait.h>
#include "cam_os_wrapper.h"
#include "../../inc/linux/drv_scl_os.h"
#include "../../../../../../include/vpe/mhal_vpe.h"
#include "../../inc/scl_dbg.h"
#include "../../inc/drv_scl_debug.h"
#include "cam_clkgen.h"
#include "cam_sysfs.h"
#include "../../../../../../include/common/mhal_cmdq.h"
#include "../../../../../../include/vpe/mhal_vpe_common.h"
#include "../../../../../common/mhal_common.h"

unsigned char MHalVpeCreateIqInstance(const MHalAllocPhyMem_t *pstAlloc, const MHalVpeSclWinSize_t *pstMaxWin, MHalVpeTopInputMode_e eMode, void **pCtx);
unsigned char MHalVpeDestroyIqInstance(void *pCtx);
unsigned char MHalVpeIqProcess(void *pCtx, const MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo);
unsigned char MHalVpeIqConfig(void *pCtx, const MHalVpeIqConfig_t *pCfg);
unsigned char MHalVpeIqOnOff(void *pCtx, const MHalVpeIqOnOff_t *pCfg);
unsigned char MHalVpeIqGetWdrRoiHist(void *pCtx, MHalVpeIqWdrRoiReport_t *pstRoiReport);
unsigned char MHalVpeIqRead3DNRTbl(void *pCtx);
unsigned char MHalVpeIqSetWdrRoiHist(void *pCtx, const MHalVpeIqWdrRoiHist_t *pCfg);
unsigned char MHalVpeIqSetWdrRoiMask(void *pCtx, const unsigned char bEnMask, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo);
unsigned char MHalVpeIqSetDnrTblMask(void *pCtx, const unsigned char bEnMask, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo);
unsigned char MHalVpeSclCropConfig(void *pvCtx, const MHalVpeSclCropConfig_t *pstCropCfg);
unsigned char MHalVpeSclInputConfig(void *pvCtx, const MHalVpeSclInputSizeConfig_t *pstInputCfg);
unsigned char MHalVpeSclSetSwTriggerIrq(MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo);
void MHalVpeGetCaps(MHalVpeGetCap_t *pstCaps);
unsigned char MHalVpeInit(const MHalAllocPhyMem_t *pstAlloc, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf);
unsigned char MHalVpeDeInit(void);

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
    long unsigned int u32flag;
} DrvSclOsSpinlockInfoConfig_t;

typedef struct
{
    unsigned char bUsed;
    long unsigned int u32EventGroup;
    CamOsSpinlock_t stMutexEvent;
    CamOsTcond_t stSemaphore;
} DrvSclOsEventGroupInfoConfig_t;

typedef struct
{
    unsigned char bUsed;
    CamOsThread pstThreadInfo;
} DrvSclOsTaskInfoConfig_t;

unsigned char MHalVpeSclPortSizeConfig(void *pvCtx, const MHalVpeSclOutputSizeConfig_t *pstSizeCfg);

unsigned char MHalVpeSclGetIrqNum(unsigned int *piIrqNum, long unsigned int u32MhalIrqMode);
unsigned char MHalVpeSclEnableIrq(long unsigned int u32MhalIrqMode);
MHalVpeIrqStatus_e MHalVpeSclCheckIrq(long unsigned int u32MhalIrqMode);

struct _SclClk_t
{
    struct clk *pstClocks[8];
    int iClkRateHz[8];
    int iClkEnable;
    int iCurClkIdx;
    int iMaxClkIdx;
    int iCurClkRateHz;
};

typedef struct _SclClk_t SclClk_t;

void DrvSclModuleSetClk(unsigned int u32Clock);
unsigned char MHalVpeCreateSclInstance(void **ppvCtx);
unsigned char MHalVpeDestroySclInstance(void *pvCtx);
unsigned char MHalVpeSclClearIrq(unsigned int u32MhalIrqMode);
unsigned char MHalVpeSclDmaPortConfig(void *pvCtx, const MHalVpeSclDmaConfig_t *pstDmaCfg);
unsigned char MHalVpeSclGetActiveBuf(MHalVpeSclOutputBufferConfig_t *pstBuffer);
unsigned char MHalVpeSclGetQpHistogram(void *pvCtx, MHalVpeDmaPort_e enMhalPortId, unsigned int *pu32QpHistogram);
unsigned char MHalVpeSclPortMirrorFlipConfig(void *pvCtx, const MHalVpeSclPortMirrorFlipConfig_t *pstMFCfg);
unsigned char MHalVpeSclPreCropConfig(void *pvCtx, const MHalVpeSclPreCropConfig_t *pstPreCropCfg);
unsigned char MHalVpeSclProcess(void *pvCtx, MHAL_CMDQ_CmdqInterface_t *pstCmdQInf, const MHalVpeSclOutputBufferConfig_t *pstBuffer);
unsigned char MHalVpeSclReset(void *pvCtx);
unsigned char MHalVpeSclRotationConfig(void *pvCtx, const MHalVpeSclRotationConfig_t *pstRotCfg);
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

long unsigned int DrvSclOsGetSystemTime(void);
long long unsigned int DrvSclOsGetSystemTimeStamp(void);
long unsigned int DrvSclOsTimerDiffTimeFromNow(long unsigned int u32TaskTimer);
void DrvSclOsDelayTask(long unsigned int u32Ms);
void DrvSclOsDelayTaskUs(long unsigned int u32Us);
void DrvSclOsGetCap(DrvSclOsGetCap_t *pstCaps);
unsigned char DrvSclOsAttachInterrupt(long unsigned int eIntNum, InterruptCb pIntCb, long unsigned int flags, const char *name);
unsigned char DrvSclOsDetachInterrupt(long unsigned int eIntNum);
unsigned char DrvSclOsEnableInterrupt(long unsigned int eIntNum);
unsigned char DrvSclOsDisableInterrupt(long unsigned int eIntNum);
long int DrvSclOsCreateMutex(DrvSclOsAttributeType_e eAttribute, unsigned char *pMutexName1, long unsigned int u32Flag);
long int DrvSclOsTsemInit(long unsigned int nVal);
long int DrvSclOsTsemDeinit(long int s32Id);
unsigned char DrvSclOsReleaseTsem(long int s32Id);
unsigned char DrvSclOsObtainTsem(long int s32Id);
long int DrvSclOsCreateSpinlock(DrvSclOsAttributeType_e eAttribute, unsigned char *pMutexName1, long unsigned int u32Flag);
unsigned char DrvSclOsDeleteMutex(long int s32MutexId);
unsigned char DrvSclOsDeleteSpinlock(long int s32MutexId);
unsigned char DrvSclOsObtainMutexIrq(long int s32MutexId);
unsigned char DrvSclOsObtainMutex(long int s32MutexId, long unsigned int u32WaitMs);
unsigned char DrvSclOsReleaseMutexIrq(long int s32MutexId);
unsigned char DrvSclOsReleaseMutex(long int s32MutexId);
unsigned char DrvSclOsSleepTaskWork(long int s32TaskId);
unsigned char DrvSclOsSetTaskWork(long int s32TaskId);
long int DrvSclOsCreateTask(TaskEntry pTaskEntry, long unsigned int u32TaskEntryData, unsigned char bAutoStart, char *pTaskName);
unsigned char DrvSclOsDeleteTask(long int s32TaskId);
inline void *DrvSclOsGetOfNode(MSOS_ST_PLATFORMDEVICE *pdev);
int DrvSclOsGetSclIrqID(E_DRV_SCLOS_SCLIRQ_TYPE enIrqType);
int DrvSclOsSetSclIrqIDFormSys(MSOS_ST_PLATFORMDEVICE *pstPlatformDev, unsigned char u8Idx, E_DRV_SCLOS_SCLIRQ_TYPE enIrqType);
unsigned char DrvSclOsInit(void);
void DrvSclOsExit(void);
long int DrvSclOsCreateEventGroup(char *pEventName);
unsigned char DrvSclOsDeleteEventGroup(long int s32EventGroupId);
unsigned char DrvSclOsSetEventIrq(long int s32EventGroupId, long unsigned int u32EventFlag);
unsigned char DrvSclOsSetEvent(long int s32EventGroupId, long unsigned int u32EventFlag);
long unsigned int DrvSclOsGetEvent(long int s32EventGroupId);
unsigned char DrvSclOsClearEvent(long int s32EventGroupId, long unsigned int u32EventFlag);
unsigned char DrvSclOsClearEventIRQ(long int s32EventGroupId, long unsigned int u32EventFlag);
unsigned char DrvSclOsWaitEvent(long int s32EventGroupId, long unsigned int u32WaitEventFlag, long unsigned int *pu32RetrievedEventFlag, DrvSclOsEventWaitMoodeType_e eWaitMode, long unsigned int u32WaitMs);
void *DrvSclOsMemalloc(long unsigned int size, long unsigned int flags);
void DrvSclOsMemFree(void *pVirAddr);
void *DrvSclOsVirMemalloc(long unsigned int size);
void DrvSclOsVirMemFree(void *pVirAddr);
void *DrvSclOsMemcpy(void *pstCfg, const void *pstInformCfg, long unsigned int size);
inline void *DrvSclOsMemset(void *pstCfg, int val, long unsigned int size);
void DrvSclOsStrcat(char *pstCfg, char *name);
long unsigned int DrvSclOsCopyFromUser(void *to, const void *from, long unsigned int n);
long unsigned int DrvSclOsCopyToUser(void *to, const void *from, long unsigned int n);
void DrvSclOsChipFlushCacheRange(DrvSclOsDmemBusType_t DmemAddr, long unsigned int u32Size);
DrvSclOsAccessRegType_e DrvSclOsGetAccessRegMode(void);
void DrvSclOsSetAccessRegMode(DrvSclOsAccessRegType_e enAccMode);
long unsigned int DrvSclOsPa2Miu(DrvSclOsDmemBusType_t addr);
DrvSclOsDmemBusType_t DrvSclOsMiu2Pa(DrvSclOsDmemBusType_t addr);
void DrvSclOsKeepAllocFunction(DrvSclOsAllocPhyMem_t *pstAlloc);
void DrvSclOsDirectMemFlush(DrvSclOsDmemBusType_t DmemAddr, long unsigned int u32Size);
void *_DrvSclOsDirectMemMap(void *pPhyAddr, long unsigned int u32Size);
void *DrvSclOsDirectMemMap(DrvSclOsDmemBusType_t DmemAddr, long unsigned int u32Size);
void DrvSclOsDirectMemUnmap(DrvSclOsDmemBusType_t DmemAddr, long unsigned int u32Size);
inline void *DrvSclOsDirectMemAlloc(char *name, long unsigned int size, DrvSclOsDmemBusType_t *ptAddr);
void DrvSclOsDirectMemFree(const char *name, long unsigned int size, void *virt, DrvSclOsDmemBusType_t addr);
int _DrvSclOsSplit(char **arr, char *str, char *del);
void DrvSclOsSplitString(char *str, DrvSclOsStringConfig_t *pstStrCfg);
int DrvSclOsStrToL(char *str, short unsigned int u16Base, long unsigned int *pValue);
int DrvSclOsStrcmp(char *str, const char *dstr);
inline struct file *DrvSclFsOpenFile(char *path, int flag, int mode);
inline long unsigned int DrvSclFsGetSize(struct file *fp);
int DrvSclFsReadFile(struct file *fp, char *buf, int readlen);
int DrvSclFsWriteFile(struct file *fp, char *buf, int writelen);
int DrvSclFsCloseFile(struct file *fp);
int DrvSclOsInitFclk1(MSOS_ST_PLATFORMDEVICE *pstPlatformDev, long unsigned int u32MaxClkIdx);
int DrvSclOsDeInitFclk1(MSOS_ST_PLATFORMDEVICE *pstPlatformDev);
void DrvSclOsSetFclk1(MSOS_ST_PLATFORMDEVICE *pstPlatformDev, long unsigned int u32SclFclk);
void DrvSclOsSetFclk1ByIndex(MSOS_ST_PLATFORMDEVICE *pstPlatformDev, long unsigned int u32ClkIdx);
void DrvSclOsCloseFclk1(MSOS_ST_PLATFORMDEVICE *pstPlatformDev);
long unsigned int DrvSclOsGetFclk1Rate(void);
long unsigned int DrvSclOsGetFclk1Enable(void);

CamOsSpinlock_t _SclOs_EventGroup_Mutex;

CamOsSpinlock_t _SclOs_Task_Mutex;

CamOsSpinlock_t _SclOs_Mutex_Mutex;

static DrvSclOsMutexInfoConfig_t _SclOs_Mutex_Info[4];

static DrvSclOsTsemInfoConfig_t _SclOs_Tsem_Info[4];

static DrvSclOsSpinlockInfoConfig_t _SclOs_Spinlock_Info[2];

static DrvSclOsAccessRegType_e gbAccessRegMode;

static DrvSclOsTaskInfoConfig_t _SclOs_Task_Info[2];

static DrvSclOsEventGroupInfoConfig_t _SclOs_EventGroup_Info[2];

static long unsigned int m_u32SclIrqID[3] = {251, 289, 290};

long unsigned int gu32Init;

unsigned char gbInit;

DrvSclOsAllocPhyMem_t gstSclOsAlloc;

long unsigned int DrvSclOsGetSystemTime(void)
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

long unsigned int DrvSclOsTimerDiffTimeFromNow(long unsigned int u32TaskTimer)
{
    return (DrvSclOsGetSystemTime() - u32TaskTimer);
}

void DrvSclOsDelayTask(long unsigned int u32Ms)
{
    CamOsMsSleep(u32Ms);
}

void DrvSclOsDelayTaskUs(long unsigned int u32Us)
{
    CamOsUsDelay(u32Us);
}

void DrvSclOsGetCap(DrvSclOsGetCap_t *pstCaps)
{
    pstCaps->nbFrmBufDvr = 0;
    pstCaps->nbFrmBufCam = 1;
    pstCaps->nbRealTime  = 1;
}

unsigned char DrvSclOsAttachInterrupt(long unsigned int eIntNum, InterruptCb pIntCb, long unsigned int flags, const char *name)
{
    return CamOsIrqRequest(eIntNum, (CamOsIrqHandler)pIntCb, (const char *)name, NULL);
}

unsigned char DrvSclOsDetachInterrupt(long unsigned int eIntNum)
{
    CamOsIrqFree(eIntNum, NULL);

    return TRUE;
}

unsigned char DrvSclOsEnableInterrupt(long unsigned int eIntNum)
{
    CamOsIrqEnable(eIntNum);

    return TRUE;
}

unsigned char DrvSclOsDisableInterrupt(long unsigned int eIntNum)
{
    CamOsIrqDisable(eIntNum);

    return TRUE;
}

long int DrvSclOsCreateMutex(DrvSclOsAttributeType_e eAttribute, unsigned char *pMutexName1, long unsigned int u32Flag)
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

long int DrvSclOsTsemInit(long unsigned int nVal)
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

long int DrvSclOsTsemDeinit(long int s32Id)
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

unsigned char DrvSclOsReleaseTsem(long int s32Id)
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

unsigned char DrvSclOsObtainTsem(long int s32Id)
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

long int DrvSclOsCreateSpinlock(DrvSclOsAttributeType_e eAttribute, unsigned char *pMutexName1, long unsigned int u32Flag)
{
    size_t sVar1;
    int iVar2;
    u32 uVar3;
    u8 pMutexName[16];

    if (pMutexName1 == NULL)
    {
        return -1;
    }
    sVar1 = strlen((char *)pMutexName1);
    if (0xe < sVar1)
    {
        CamOsPrintf("\0014%s: Warning strlen(%s) is longer than SCLOS_MUTEX_NAME_LENGTH(%d). Oversize char will be discard.\n",__FUNCTION__,pMutexName1,0x10);
    }
    sVar1 = strlen((char *)pMutexName1);
    if (sVar1 < 0xf)
    {
        if (sVar1 == 0)
        {
            return -1;
        }
    }
    else
    {
        sVar1 = 0xf;
    }
    strncpy((char *)pMutexName,(char *)pMutexName1,sVar1);
    pMutexName[sVar1] = 0;
    CamOsSpinLockIrqSave(&_SclOs_Mutex_Mutex);
    if (_SclOs_Spinlock_Info[0].bUsed == 1)
    {
        iVar2 = strcmp((char *)_SclOs_Spinlock_Info[0].u8Name,(char *)pMutexName);
        uVar3 = 0;
        if (iVar2 == 0) goto LAB_0001971c;
        uVar3 = 2;
    }
    else if (_SclOs_Spinlock_Info[0].bUsed == 0)
    {
        uVar3 = 0;
    }
    else
    {
        uVar3 = 2;
    }
    if (_SclOs_Spinlock_Info[1].bUsed == 1)
    {
        iVar2 = strcmp((char *)_SclOs_Spinlock_Info[1].u8Name,(char *)pMutexName);
        if (iVar2 == 0)
        {
            uVar3 = 1;
            goto LAB_0001971c;
        }
LAB_00019774:
        if (uVar3 == 2) goto LAB_0001971c;
    }
    else
    {
        if (_SclOs_Spinlock_Info[1].bUsed != 0) goto LAB_00019774;
        if (uVar3 == 2)
        {
            uVar3 = 1;
        }
    }
    _SclOs_Spinlock_Info[uVar3].bUsed = 1;
    strcpy((char *)_SclOs_Spinlock_Info[uVar3].u8Name,(char *)pMutexName);
    CamOsSpinInit(uVar3 * 0x30 + (int)&_SclOs_Spinlock_Info[0].stMutex);
LAB_0001971c:
    CamOsSpinUnlockIrqRestore(&_SclOs_Mutex_Mutex);
    if (uVar3 == 2)
    {
        return -1;
    }
    return uVar3 | 0x76540000;
}

unsigned char DrvSclOsDeleteMutex(long int s32MutexId)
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

unsigned char DrvSclOsDeleteSpinlock(long int s32MutexId)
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

unsigned char DrvSclOsObtainMutexIrq(long int s32MutexId)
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

unsigned char DrvSclOsObtainMutex(long int s32MutexId, long unsigned int u32WaitMs)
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

unsigned char DrvSclOsReleaseMutexIrq(long int s32MutexId)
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

unsigned char DrvSclOsReleaseMutex(long int s32MutexId)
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

unsigned char DrvSclOsSleepTaskWork(long int s32TaskId)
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

unsigned char DrvSclOsSetTaskWork(long int s32TaskId)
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

long int DrvSclOsCreateTask(TaskEntry pTaskEntry, long unsigned int u32TaskEntryData, unsigned char bAutoStart, char *pTaskName)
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

unsigned char DrvSclOsDeleteTask(long int s32TaskId)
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

int DrvSclOsGetSclIrqID(E_DRV_SCLOS_SCLIRQ_TYPE enIrqType)
{
    return m_u32SclIrqID[enIrqType];
}

int DrvSclOsSetSclIrqIDFormSys(MSOS_ST_PLATFORMDEVICE *pstPlatformDev, unsigned char u8Idx, E_DRV_SCLOS_SCLIRQ_TYPE enIrqType)
{
    unsigned int iSclIrqId;

    iSclIrqId = CamOfIrqToResource(pstPlatformDev->dev.of_node, u8Idx, NULL);

    if (!iSclIrqId)
    {
        SCL_ERR("[%s] [%s @ %d] Can't Get scl Irq number\n", "DRV_SCL_OS", __FUNCTION__, 0x2e6);
        return -EINVAL;
    }
    else
    {
        SCL_DBG(gbDbgMessageLv[0], "[%s] Get scl Irq number = 0x%x\n", "DRV_SCL_OS", iSclIrqId);
        m_u32SclIrqID[enIrqType] = iSclIrqId;
    }
    return 0;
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

long int DrvSclOsCreateEventGroup(char *pEventName)
{
    u32 uVar1;

    CamOsSpinLockIrqSave(&_SclOs_EventGroup_Mutex);
    uVar1 = 0;
    if (_SclOs_EventGroup_Info[0].bUsed != 0)
    {
        if (_SclOs_EventGroup_Info[1].bUsed != 0)
        {
            uVar1 = 2;
            goto LAB_00018f14;
        }
        uVar1 = 1;
    }
    _SclOs_EventGroup_Info[uVar1].bUsed = 1;
    _SclOs_EventGroup_Info[uVar1].u32EventGroup = 0;
LAB_00018f14:
    CamOsSpinUnlockIrqRestore(&_SclOs_EventGroup_Mutex);
    if (uVar1 != 2)
    {
        CamOsTcondInit(&_SclOs_EventGroup_Info[uVar1].stSemaphore);
        return uVar1 | 0x76540000;
    }
    return -1;
}

unsigned char DrvSclOsDeleteEventGroup(long int s32EventGroupId)
{
    int s32Id = s32EventGroupId & SCLOS_ID_MASK;

    CamOsTcondDeinit(&_SclOs_EventGroup_Info[s32Id].stSemaphore);
    CamOsSpinLockIrqSave(&_SclOs_EventGroup_Mutex);
    _SclOs_EventGroup_Info[s32Id].u32EventGroup = 0;
    _SclOs_EventGroup_Info[s32Id].bUsed         = FALSE;
    CamOsSpinUnlockIrqRestore(&_SclOs_EventGroup_Mutex);

    return TRUE;
}

unsigned char DrvSclOsSetEventIrq(long int s32EventGroupId, long unsigned int u32EventFlag)
{
    if ((s32EventGroupId & 0xffff0000U) == 0x76540000)
    {
        CamOsTcondSignalAll(&_SclOs_EventGroup_Info[s32EventGroupId & 0xffff].stSemaphore);
        return 1;
    }
    return 0;
}

unsigned char DrvSclOsSetEvent(long int s32EventGroupId, long unsigned int u32EventFlag)
{
    if ((s32EventGroupId & 0xffff0000U) == 0x76540000)
    {
        CamOsTcondSignalAll(&_SclOs_EventGroup_Info[s32EventGroupId & 0xffff].stSemaphore);
        return 1;
    }
    return 0;
}

long unsigned int DrvSclOsGetEvent(long int s32EventGroupId)
{
    return 0;
}

unsigned char DrvSclOsClearEvent(long int s32EventGroupId, long unsigned int u32EventFlag)
{
    return TRUE;
}

unsigned char DrvSclOsClearEventIRQ(long int s32EventGroupId, long unsigned int u32EventFlag)
{
    return 1;
}

unsigned char DrvSclOsWaitEvent(long int s32EventGroupId, long unsigned int u32WaitEventFlag, long unsigned int *pu32RetrievedEventFlag, DrvSclOsEventWaitMoodeType_e eWaitMode, long unsigned int u32WaitMs)
{
    u32 uVar1;
    u64 uVar2;
    u64 uVar3;
    unsigned long uVar4;
    unsigned long *puVar5;

    uVar4 = u32WaitEventFlag;
    puVar5 = pu32RetrievedEventFlag;
    uVar2 = DrvSclOsGetSystemTimeStamp();
    *pu32RetrievedEventFlag = 0;
    if ((u32WaitEventFlag != 0) && ((s32EventGroupId & 0xffff0000U) == 0x76540000))
    {
        if (u32WaitMs == 0xffffff00)
        {
            CamOsTcondWait(&_SclOs_EventGroup_Info[s32EventGroupId & 0xffffU].stSemaphore);
        }
        else
        {
            uVar1 = CamOsTcondTimedWait(&_SclOs_EventGroup_Info[s32EventGroupId & 0xffffU].stSemaphore, u32WaitMs);
            if (uVar1 & 0xff)
            {
                uVar3 = DrvSclOsGetSystemTimeStamp();
                CamOsPrintf("\0017[SCLOS]wait timeout @%llu diff:@%lu\n",uVar2, (u32)(uVar3 - uVar2));
            }
        }
        *pu32RetrievedEventFlag = u32WaitEventFlag & _SclOs_EventGroup_Info[s32EventGroupId & 0xffffU].u32EventGroup;
    }
    return 0;
}

void *DrvSclOsMemalloc(long unsigned int size, long unsigned int flags)
{
    return CamOsMemAlloc(size);
}

void DrvSclOsMemFree(void *pVirAddr)
{
    CamOsMemRelease(pVirAddr);
}

void *DrvSclOsVirMemalloc(long unsigned int size)
{
    void *vp = CamOsMemAlloc(size);

    return vp;
}

void DrvSclOsVirMemFree(void *pVirAddr)
{
    CamOsMemRelease(pVirAddr);
}

void *DrvSclOsMemcpy(void *pstCfg, const void *pstInformCfg, long unsigned int size)
{
    return memcpy(pstCfg, pstInformCfg, size);
}

inline void *DrvSclOsMemset(void *pstCfg, int val, long unsigned int size)
{
    return memset(pstCfg, val, size);
}

void DrvSclOsStrcat(char *pstCfg, char *name)
{
    strcat((char *)pstCfg, (const char *)name);
}

long unsigned int DrvSclOsCopyFromUser(void *to, const void *from, long unsigned int n)
{
    return CamOsCopyFromUpperLayer(to, from, n);
}

long unsigned int DrvSclOsCopyToUser(void *to, const void *from, long unsigned int n)
{
    return CamOsCopyToUpperLayer(to, from, n);
}

void DrvSclOsChipFlushCacheRange(DrvSclOsDmemBusType_t DmemAddr, long unsigned int u32Size)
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

long unsigned int DrvSclOsPa2Miu(DrvSclOsDmemBusType_t addr)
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

void DrvSclOsDirectMemFlush(DrvSclOsDmemBusType_t DmemAddr, long unsigned int u32Size)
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

void *_DrvSclOsDirectMemMap(void *pPhyAddr, long unsigned int u32Size)
{
    void *pvVar1;

    pvVar1 = (void *)CamOsPhyMemMap(pPhyAddr,u32Size,0);
    return pvVar1;
}

void *DrvSclOsDirectMemMap(DrvSclOsDmemBusType_t DmemAddr, long unsigned int u32Size)
{
    void *pvVar1;

    if (gstSclOsAlloc.SclOsmap != NULL)
    {
        pvVar1 = (*gstSclOsAlloc.SclOsmap)((u64)DmemAddr,u32Size,0);
        return pvVar1;
    }
    pvVar1 = _DrvSclOsDirectMemMap((void *)DmemAddr,u32Size);
    return pvVar1;
}

void DrvSclOsDirectMemUnmap(DrvSclOsDmemBusType_t DmemAddr, long unsigned int u32Size)
{
    if (gstSclOsAlloc.SclOsunmap != NULL)
    {
        (*gstSclOsAlloc.SclOsunmap)((void *)DmemAddr);
        return;
    }
    CamOsPhyMemUnMap((void *)DmemAddr,u32Size);
}

inline void *DrvSclOsDirectMemAlloc(char *name, long unsigned int size, DrvSclOsDmemBusType_t *ptAddr)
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
            CamOsPrintf(KERN_WARNING "\033[1;31m[%s @ %d] CamOsDirectMemAlloc() Fail\n\033[m", __FUNCTION__, 1296);
            *ptAddr = 0;
        }

        return (void *)u64VirAddr;
    }
}

void DrvSclOsDirectMemFree(const char *name, long unsigned int size, void *virt, DrvSclOsDmemBusType_t addr)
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

int _DrvSclOsSplit(char **arr, char *str, char *del)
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

void DrvSclOsSplitString(char *str, DrvSclOsStringConfig_t *pstStrCfg)
{
    unsigned char del[2] = " ";
    unsigned int  len;

    pstStrCfg->argc = _DrvSclOsSplit(pstStrCfg->argv, str, del);
    len             = strlen((const char *)pstStrCfg->argv[pstStrCfg->argc - 1]);
    pstStrCfg->argv[pstStrCfg->argc - 1][len - 1] = '\0';
}

int DrvSclOsStrToL(char *str, short unsigned int u16Base, long unsigned int *pValue)
{
    *pValue = CamOsStrtol((const char *)str, NULL, u16Base);

    return 1;
}

int DrvSclOsStrcmp(char *str, const char *dstr)
{
    unsigned int ret;

    ret = strcmp((const char *)str, (const char *)dstr);
    return ret;
}

inline struct file *DrvSclFsOpenFile(char *path, int flag, int mode)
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
        CamOsPrintf(KERN_WARNING "\033[1;31m[%s @ %d] Open File Fail\n\033[m", __FUNCTION__, 1370);
        return NULL;
    }
    return filp;
}

inline long unsigned int DrvSclFsGetSize(struct file *fp)
{
    off_t  retval;
    loff_t res_cur;
    loff_t res_end;

    if (IS_ERR(fp))
    {
        CamOsPrintf(KERN_WARNING "\033[1;31m[%s - %d] NULL PTR_ERR_fp=%ld\n\033[m", __FUNCTION__, 1385, PTR_ERR(fp));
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

int DrvSclFsReadFile(struct file *fp, char *buf, int readlen)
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

int DrvSclFsWriteFile(struct file *fp, char *buf, int writelen)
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

int DrvSclFsCloseFile(struct file *fp)
{
    filp_close(fp, NULL);

    return 0;
}

static SclClk_t m_stSclClkCfg;

int DrvSclOsInitFclk1(MSOS_ST_PLATFORMDEVICE *pstPlatformDev, long unsigned int u32MaxClkIdx)
{
    struct device_node *dev_node = NULL;
    struct clk *        clock;
    unsigned int        i;

    if (pstPlatformDev)
    {
        dev_node = DrvSclOsGetOfNode(pstPlatformDev);
    }

    CamOfClkGetParentCount(dev_node);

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
                SCL_ERR("[%s] [%s @ %d] of_clk_get [%d] wrong\n", "DRV_SCL_SYSFS", __FUNCTION__, 0x5d5, i);
                return 0;
            }

            m_stSclClkCfg.pstClocks[i] = clock;

            clock = CamClkGetParentByIndex(__CamClkGetHw(clock), i)->clk;
            if (IS_ERR(clock))
            {
                SCL_ERR("[%s] [%s @ %d] CamClkGetParentByIndex [%d] wrong\n", "DRV_SCL_SYSFS", __FUNCTION__, 0x5dd, i);
                return 0;
            }

            m_stSclClkCfg.iClkRateHz[i] = CamClkGetRate(clock);
        }
        else
        {
            clock = CamClkGetParentByIndex(__CamClkGetHw(m_stSclClkCfg.pstClocks[0]), i)->clk;
            if (IS_ERR(clock))
            {
                SCL_ERR("[%s] [%s @ %d] CamClkGetParentByIndex [%d] wrong\n", "DRV_SCL_SYSFS", __FUNCTION__, 0x5e7, i);
                return 0;
            }

            m_stSclClkCfg.pstClocks[i]  = m_stSclClkCfg.pstClocks[0];
            m_stSclClkCfg.iClkRateHz[i] = CamClkGetRate(clock);
        }

        SCL_DBG(gbDbgMessageLv[0], "[%s] [%s @ %d] init clock [%d] ok [%d] Hz\n", "DRV_SCL_SYSFS", __FUNCTION__, 0x5ee, i,
                m_stSclClkCfg.iClkRateHz[i]);
    }

    return 0;
}

int DrvSclOsDeInitFclk1(MSOS_ST_PLATFORMDEVICE *pstPlatformDev)
{
    struct clk * clock;
    int i;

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

    SCL_DBG(gbDbgMessageLv[0], "[%s] [%s @ %d] deinit clock ok\n", "DRV_SCL_SYSFS", __FUNCTION__, 0x610);

    return 0;
}

void DrvSclOsSetFclk1(MSOS_ST_PLATFORMDEVICE *pstPlatformDev, long unsigned int u32SclFclk)
{
    struct device_node *dev_node = NULL;
    struct clk *        clock;
    int                 i;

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

    if (i >= m_stSclClkCfg.iMaxClkIdx)
    {
        if (genScinit != E_SCLOS_INIT_BY_CREATE)
        {
            SCL_ERR("[%s] [%s @ %d] Pre-set clock rate [%ld] Hz.\n", "DRV_SCL_SYSFS", __FUNCTION__, 0x62c, u32SclFclk);
        }
        else
        {
            SCL_ERR("[%s] [%s @ %d] Can't find clock idx, desired rate [%ld] Hz\n", "DRV_SCL_SYSFS", __FUNCTION__, 0x630, u32SclFclk);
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
            SCL_DBG(gbDbgMessageLv[0], "[%s] [%s @ %d] set clock [%d] ok [%ld] Hz\n", "DRV_SCL_SYSFS", __FUNCTION__, 0x63f, i, u32SclFclk);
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

void DrvSclOsSetFclk1ByIndex(MSOS_ST_PLATFORMDEVICE *pstPlatformDev, long unsigned int u32ClkIdx)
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
        SCL_ERR("[%s] [%s @ %d] clock idx [%ld] over max [%d]\n", "DRV_SCL_SYSFS", __FUNCTION__, 0x65d, u32ClkIdx,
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
            SCL_DBG(gbDbgMessageLv[0], "[%s] [%s @ %d] set clock [%ld] ok [%d] Hz\n", "DRV_SCL_SYSFS", __FUNCTION__, 0x66b, u32ClkIdx,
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
    struct device_node *pdVar1;
    char *a0;
    void *pvVar2;
    struct clk *p0;

    if (pstPlatformDev == NULL)
    {
        pdVar1 = NULL;
    }
    else
    {
        pdVar1 = (pstPlatformDev->dev).of_node;
    }
    m_stSclClkCfg.iClkEnable = 0;
    if (pdVar1 != NULL)
    {
        p0 = m_stSclClkCfg.pstClocks[m_stSclClkCfg.iCurClkIdx];
        if (p0 != NULL)
        {
            if (gbDbgMessageLv[0] != 0)
            {
                if (gbDbgMessageLv[6] == 0)
                {
                    a0 = "\0017[%s] [%s @ %d] close clock [%d] ok\n";
                }
                else
                {
                    a0 = "\0014[%s] [%s @ %d] close clock [%d] ok\n";
                }
                CamOsPrintf(a0,"DRV_SCL_SYSFS",__FUNCTION__,0x68b,m_stSclClkCfg.iCurClkIdx);
            }
            pvVar2 = __CamClkGetHw(p0);
            pvVar2 = CamClkGetParentByIndex(pvVar2,0);
            CamClkSetParent(p0,*(void **)((int)pvVar2 + 4));
            CamClkDisable(p0);
            CamClkUnprepare(p0);
            return;
        }
        return;
    }
    DrvSclDebugSetFclk1ClockRate(0);
}

long unsigned int DrvSclOsGetFclk1Rate(void)
{
    return m_stSclClkCfg.iCurClkRateHz;
}

long unsigned int DrvSclOsGetFclk1Enable(void)
{
    return m_stSclClkCfg.iClkEnable;
}

EXPORT_SYMBOL(MHalVpeCreateSclInstance);
EXPORT_SYMBOL(MHalVpeDestroySclInstance);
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
EXPORT_SYMBOL(MHalVpeCreateIqInstance);
EXPORT_SYMBOL(MHalVpeDestroyIqInstance);
EXPORT_SYMBOL(MHalVpeIqProcess);
EXPORT_SYMBOL(MHalVpeIqDbgLevel);
EXPORT_SYMBOL(MHalVpeIqConfig);
EXPORT_SYMBOL(MHalVpeIqOnOff);
EXPORT_SYMBOL(MHalVpeIqGetWdrRoiHist);
EXPORT_SYMBOL(MHalVpeIqRead3DNRTbl);
EXPORT_SYMBOL(MHalVpeIqSetWdrRoiHist);
EXPORT_SYMBOL(MHalVpeIqSetWdrRoiMask);
EXPORT_SYMBOL(MHalVpeIqSetDnrTblMask);
EXPORT_SYMBOL(MHalVpeSclCropConfig);
EXPORT_SYMBOL(MHalVpeSclInputConfig);
EXPORT_SYMBOL(MHalVpeSclSetSwTriggerIrq);
EXPORT_SYMBOL(MHalVpeGetCaps);
EXPORT_SYMBOL(MHalVpeInit);
EXPORT_SYMBOL(MHalVpeDeInit);
EXPORT_SYMBOL(DrvSclDebugRegShow);
