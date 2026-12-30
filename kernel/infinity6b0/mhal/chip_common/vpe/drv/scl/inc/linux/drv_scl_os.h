#ifndef _MHAL_CHIP_COMMON_VPE_DRV_SCL_INC_LINUX_DRV_SCL_OS_H_
#define _MHAL_CHIP_COMMON_VPE_DRV_SCL_INC_LINUX_DRV_SCL_OS_H_

#include "../../../../../../include/common/mhal_cmdq.h"
#include <linux/fs.h>
#include <linux/irqreturn.h>
#include <linux/platform_device.h>
#include <linux/types.h>

typedef void *(*TaskEntry)(void *);

typedef irqreturn_t (*InterruptCb)(long unsigned int, void *);

typedef dma_addr_t DrvSclOsDmemBusType_t;

typedef enum
{
    E_DRV_SCLOS_PRIORITY = 0,
    E_DRV_SCLOS_FIFO = 1,
} DrvSclOsAttributeType_e;

typedef struct
{
    long int (*SclOsAlloc)(unsigned char *, long unsigned int, long long unsigned int *);
    long int (*SclOsFree)(long long unsigned int);
    void *(*SclOsmap)(long long unsigned int, long unsigned int, unsigned char);
    void (*SclOsunmap)(void *);
    long int (*SclOsflush_cache)(void *, long unsigned int);
} DrvSclOsAllocPhyMem_t;

typedef struct MHAL_CMDQ_CmdqInterface_s DrvSclOsCmdqInterface_t;

typedef enum
{
    E_DRV_SCLOS_EVENT_MD_AND = 0,
    E_DRV_SCLOS_EVENT_MD_OR = 1,
    E_DRV_SCLOS_EVENT_MD_AND_CLEAR = 2,
    E_DRV_SCLOS_EVENT_MD_OR_CLEAR = 3,
} DrvSclOsEventWaitMoodeType_e;

typedef struct platform_device MSOS_ST_PLATFORMDEVICE;

typedef enum
{
    E_DRV_SCLOS_AccessReg_CPU = 0,
    E_DRV_SCLOS_AccessReg_CMDQ = 1,
    E_DRV_SCLOS_AccessReg_MLOAD = 2,
} DrvSclOsAccessRegType_e;

typedef enum
{
    E_DRV_SCLOS_SCLIRQ_SC0 = 0,
    E_DRV_SCLOS_SCLIRQ_SC1 = 1,
    E_DRV_SCLOS_SCLIRQ_SC2 = 2,
    E_DRV_SCLOS_SCLIRQ_MAX = 3,
} E_DRV_SCLOS_SCLIRQ_TYPE;

typedef struct
{
    short unsigned int nbFrmBufDvr : 1;
    short unsigned int nbFrmBufCam : 1;
    short unsigned int nbRealTime : 1;
    short unsigned int nReserved : 13;
} DrvSclOsGetCap_t;

typedef enum
{
    E_SCLOS_INIT_DEINIT = 0,
    E_SCLOS_INIT_BY_PROBE = 1,
    E_SCLOS_INIT_BY_CREATE = 2,
    E_SCLOS_INIT_TYPE = 3,
} DrvSclOsInitType_e;

typedef struct
{
    int argc;
    char **argv;
} DrvSclOsStringConfig_t;

extern DrvSclOsInitType_e genScinit;

unsigned char DrvSclOsInit(void);

void DrvSclOsExit(void);

int DrvSclOsSetSclIrqIDFormSys(MSOS_ST_PLATFORMDEVICE *pstPlatformDev, unsigned char u8Idx, E_DRV_SCLOS_SCLIRQ_TYPE enIrqType);

int DrvSclOsGetSclIrqID(E_DRV_SCLOS_SCLIRQ_TYPE enIrqType);

void DrvSclOsDelayTask(long unsigned int u32Ms);

long int DrvSclOsCreateMutex(DrvSclOsAttributeType_e eAttribute, unsigned char *pMutexName1, long unsigned int u32Flag);

long int DrvSclOsCreateSpinlock(DrvSclOsAttributeType_e eAttribute, unsigned char *pMutexName1, long unsigned int u32Flag);

unsigned char DrvSclOsDeleteMutex(long int s32MutexId);

unsigned char DrvSclOsDeleteSpinlock(long int s32MutexId);

unsigned char DrvSclOsObtainMutexIrq(long int s32MutexId);

unsigned char DrvSclOsReleaseMutexIrq(long int s32MutexId);

long int DrvSclOsTsemInit(long unsigned int nVal);

unsigned char DrvSclOsReleaseTsem(long int s32Id);

unsigned char DrvSclOsObtainTsem(long int s32Id);

long int DrvSclOsTsemDeinit(long int s32Id);

void *DrvSclOsMemalloc(long unsigned int size, long unsigned int flags);

void DrvSclOsMemFree(void *pVirAddr);

void *DrvSclOsMemcpy(void *pstCfg, const void *pstInformCfg, long unsigned int size);

void *DrvSclOsMemset(void *pstCfg, int val, long unsigned int size);

DrvSclOsAccessRegType_e DrvSclOsGetAccessRegMode(void);

void DrvSclOsSetAccessRegMode(DrvSclOsAccessRegType_e enAccMode);

long long unsigned int DrvSclOsGetSystemTimeStamp(void);

void DrvSclOsKeepAllocFunction(DrvSclOsAllocPhyMem_t *pstAlloc);

void DrvSclOsGetCap(DrvSclOsGetCap_t *pstCaps);

void DrvSclOsSplitString(char *str, DrvSclOsStringConfig_t *pstStrCfg);

int DrvSclOsStrToL(char *str, short unsigned int u16Base, long unsigned int *pValue);

int DrvSclOsStrcmp(char *str, const char *dstr);

void DrvSclModulePreSetClkRate(long unsigned int u32ClockRate);

long unsigned int DrvSclModuleGetClk(void);

struct file *DrvSclFsOpenFile(char *path, int flag, int mode);

long unsigned int DrvSclFsGetSize(struct file *fp);

int DrvSclFsReadFile(struct file *fp, char *buf, int readlen);

int DrvSclFsCloseFile(struct file *fp);

int DrvSclOsInitFclk1(MSOS_ST_PLATFORMDEVICE *pstPlatformDev, long unsigned int u32MaxClkIdx);

int DrvSclOsDeInitFclk1(MSOS_ST_PLATFORMDEVICE *pstPlatformDev);

void DrvSclOsSetFclk1(MSOS_ST_PLATFORMDEVICE *pstPlatformDev, long unsigned int u32SclFclk);

void DrvSclOsSetFclk1ByIndex(MSOS_ST_PLATFORMDEVICE *pstPlatformDev, long unsigned int u32ClkIdx);

void DrvSclOsCloseFclk1(MSOS_ST_PLATFORMDEVICE *pstPlatformDev);

long unsigned int DrvSclOsGetFclk1Rate(void);

#endif
