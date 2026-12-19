#ifndef _CHIP_COMMON_VPE_DRV_SCL_INC_LINUX_DRV_SCL_OS_H_
#define _CHIP_COMMON_VPE_DRV_SCL_INC_LINUX_DRV_SCL_OS_H_

#include "../../../../../common/mhal_common.h"
#include "../../../../../../include/common/mhal_cmdq.h"
#include "../../../../hal/mercury6/scl/inc/hal_scl_capability.h"
#include <linux/fs.h>
#include <linux/irqreturn.h>
#include <linux/platform_device.h>
#include <linux/types.h>

typedef void *(*TaskEntry)(void *);

typedef irqreturn_t (*InterruptCb)(unsigned int, void *);

typedef dma_addr_t DrvSclOsDmemBusType_t;

typedef enum
{
    E_DRV_SCLOS_PRIORITY = 0,
    E_DRV_SCLOS_FIFO = 1,
} DrvSclOsAttributeType_e;

typedef struct
{
    int (*SclOsAlloc)(unsigned char *, unsigned int, long long unsigned int *);
    int (*SclOsFree)(long long unsigned int);
    void *(*SclOsmap)(long long unsigned int, unsigned int, unsigned char);
    void (*SclOsunmap)(void *);
    int (*SclOsflush_cache)(void *, unsigned int);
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
    unsigned int argc;
    unsigned char **argv;
} DrvSclOsStringConfig_t;

extern DrvSclOsInitType_e genScinit;

unsigned char DrvSclOsInit(void);

void DrvSclOsExit(void);

unsigned int DrvSclOsSetSclIrqIDFormSys(MSOS_ST_PLATFORMDEVICE *pstPlatformDev, unsigned char u8Idx, HalSclIrqScTopType_e enIrqType);

unsigned int DrvSclOsGetSclIrqID(HalSclIrqScTopType_e enIrqType);

void DrvSclOsDelayTask(unsigned int u32Ms);

int DrvSclOsCreateMutex(DrvSclOsAttributeType_e eAttribute, unsigned char *pMutexName1, unsigned int u32Flag);

int DrvSclOsCreateSpinlock(DrvSclOsAttributeType_e eAttribute, unsigned char *pMutexName1, unsigned int u32Flag);

unsigned char DrvSclOsDeleteMutex(int s32MutexId);

unsigned char DrvSclOsDeleteSpinlock(int s32MutexId);

unsigned char DrvSclOsObtainMutexIrq(int s32MutexId);

unsigned char DrvSclOsReleaseMutexIrq(int s32MutexId);

int DrvSclOsTsemInit(unsigned int nVal);

unsigned char DrvSclOsReleaseTsem(int s32Id);

unsigned char DrvSclOsObtainTsem(int s32Id);

int DrvSclOsTsemDeinit(int s32Id);

void *DrvSclOsMemalloc(unsigned int size, unsigned int flags);

void DrvSclOsMemFree(void *pVirAddr);

void *DrvSclOsVirMemalloc(unsigned int size);

void *DrvSclOsMemcpy(void *pstCfg, const void *pstInformCfg, unsigned int size);

void *DrvSclOsMemset(void *pstCfg, unsigned int val, unsigned int size);

DrvSclOsAccessRegType_e DrvSclOsGetAccessRegMode(void);

void DrvSclOsSetAccessRegMode(DrvSclOsAccessRegType_e enAccMode);

long long unsigned int DrvSclOsGetSystemTimeStamp(void);

void DrvSclOsKeepAllocFunction(DrvSclOsAllocPhyMem_t *pstAlloc);

void DrvSclOsSplitString(unsigned char *str, DrvSclOsStringConfig_t *pstStrCfg);

unsigned int DrvSclOsStrToL(unsigned char *str, short unsigned int u16Base, unsigned int *pValue);

unsigned int DrvSclOsStrcmp(unsigned char *str, const unsigned char *dstr);

void DrvSclModulePreSetClkRate(unsigned int u32ClockRate);

unsigned int DrvSclModuleGetClk(void);

struct file *DrvSclFsOpenFile(unsigned char *path, unsigned int flag, unsigned int mode);

unsigned int DrvSclFsGetSize(struct file *fp);

unsigned int DrvSclFsReadFile(struct file *fp, unsigned char *buf, unsigned int readlen);

unsigned int DrvSclFsCloseFile(struct file *fp);

unsigned int DrvSclOsInitFclk1(MSOS_ST_PLATFORMDEVICE *pstPlatformDev, unsigned int u32MaxClkIdx);

unsigned int DrvSclOsDeInitFclk1(MSOS_ST_PLATFORMDEVICE *pstPlatformDev);

void DrvSclOsSetFclk1(MSOS_ST_PLATFORMDEVICE *pstPlatformDev, unsigned int u32SclFclk);

void DrvSclOsSetFclk1ByIndex(MSOS_ST_PLATFORMDEVICE *pstPlatformDev, unsigned int u32ClkIdx);

void DrvSclOsCloseFclk1(MSOS_ST_PLATFORMDEVICE *pstPlatformDev);

unsigned int DrvSclOsGetFclk1Rate(void);

#endif
