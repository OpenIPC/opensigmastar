#include <linux/delay.h>
#include "cam_os_wrapper.h"
#include "../../../../common/hal_isp_cmdq_if.h"
#include "../../inc/mload_common.h"

int MloadSetMemAllocator(MloadMemAllocator_t *ptMemAllocator);
void _MloadClearMemAllocator(void);
void *_MloadAllocMemAllocator(int size, unsigned int *u32pRetPhyAddr);
int _MloadFreeMemAllocator(int size, void *pVir_addr, unsigned int u32PhyAddr);
int _MloadFlushMemAllocator(void *pVir_addr, unsigned int u32Size);
unsigned int _MloadMiuAddrMemAllocator(unsigned int u32PhyAddr);
void *MloadMalloc(int size);
void MloadFree(void *pVir_addr);
void *MloadMallocNonCache(int size, int align, unsigned int *u32pRetPhyAddr);
void MloadFreeNonCache(int size, void *pVir_addr, unsigned int u32PhyAddr);
void MloadFlushNonCache(void *pVir_addr, unsigned int u32Size);
unsigned int MloadHalUtilPHY2MIUAddr(unsigned int phyaddr);
void *MloadVA2PA(void *pVir_addr);
void MloadRegW(MloadCmdqIf_t *pCmqInterface_t, unsigned int uBank, unsigned int uOffset, short unsigned int uVal, short unsigned int Mask);
void MloadRegR(MloadCmdqIf_t *pCmqInterface_t, unsigned int uBank, unsigned int uOffset, short unsigned int *uValue);
unsigned int MloadPollRegBit(MloadCmdqIf_t *pCmqInterface_t, unsigned int uBank, unsigned int uOffset, short unsigned int uValue, short unsigned int Mask, unsigned int bPollEq);
void MloadDelayNs(MloadCmdqIf_t *pCmqInterface_t, unsigned int uTimeNs);

void *gpIoBase;

static MloadMemAllocator_t gtMloadMemAllocator;
static int giMloadMemAllocatedCounter;

int MloadSetMemAllocator(MloadMemAllocator_t *ptMemAllocator)
{
    if (ptMemAllocator == NULL || ptMemAllocator->flush_cache == NULL || ptMemAllocator->alloc == NULL
        || ptMemAllocator->free == NULL || ptMemAllocator->map == NULL || ptMemAllocator->unmap == NULL)
    {
        return -1;
    }

    if (gtMloadMemAllocator.alloc != NULL || gtMloadMemAllocator.free != NULL || gtMloadMemAllocator.map != NULL
        || gtMloadMemAllocator.unmap != NULL || gtMloadMemAllocator.flush_cache != NULL
        || giMloadMemAllocatedCounter != 0)
    {
        return -1;
    }

    memcpy(&gtMloadMemAllocator, ptMemAllocator, sizeof(MloadMemAllocator_t));

    return 0;
}

void _MloadClearMemAllocator(void)
{
    gtMloadMemAllocator.alloc = NULL;
    gtMloadMemAllocator.free = NULL;
    gtMloadMemAllocator.map = NULL;
    gtMloadMemAllocator.unmap = NULL;
    gtMloadMemAllocator.flush_cache = NULL;
}

void *_MloadAllocMemAllocator(int size, unsigned int *u32pRetPhyAddr)
{
    u64 u64Phy_addr = 0;
    void *pVir_addr = NULL;

    if (gtMloadMemAllocator.alloc == NULL || gtMloadMemAllocator.free == NULL || gtMloadMemAllocator.map == NULL || gtMloadMemAllocator.unmap == NULL || gtMloadMemAllocator.flush_cache == NULL)
    {
        *u32pRetPhyAddr = 0;
        return NULL;
    }
    if (gtMloadMemAllocator.alloc((u8 *)"ISP_MLOAD", size, &u64Phy_addr) != 0)
    {
        *u32pRetPhyAddr = 0xFFFFFFFF;
        CamOsPrintf("\n~[Mload-A]AllocMemFail!\n");
        return NULL;
    }
    pVir_addr = gtMloadMemAllocator.map(u64Phy_addr, size, 0);
    if (pVir_addr != NULL)
    {
        *u32pRetPhyAddr = u64Phy_addr;
        return pVir_addr;
    }
    *u32pRetPhyAddr = 0xFFFFFFFF;
    gtMloadMemAllocator.free(u64Phy_addr);
    CamOsPrintf("\n~[Mload-A]MapMemFail!\n");
    return NULL;
}

int _MloadFreeMemAllocator(int size, void *pVir_addr, unsigned int u32PhyAddr)
{
    if (gtMloadMemAllocator.alloc == NULL || gtMloadMemAllocator.free == NULL || gtMloadMemAllocator.map == NULL
        || gtMloadMemAllocator.unmap == NULL || gtMloadMemAllocator.flush_cache == NULL)
    {
        return -1;
    }

    if (pVir_addr != NULL && u32PhyAddr != 0)
    {
        gtMloadMemAllocator.unmap(pVir_addr);
        gtMloadMemAllocator.free((u64)u32PhyAddr);
    }

    return 0;
}

int _MloadFlushMemAllocator(void *pVir_addr, unsigned int u32Size)
{
    if (gtMloadMemAllocator.alloc == NULL || gtMloadMemAllocator.free == NULL || gtMloadMemAllocator.map == NULL
        || gtMloadMemAllocator.unmap == NULL || gtMloadMemAllocator.flush_cache == NULL)
    {
        return -1;
    }

    if (pVir_addr != NULL && u32Size != 0)
    {
        gtMloadMemAllocator.flush_cache(pVir_addr, u32Size);
    }

    return 0;
}

unsigned int _MloadMiuAddrMemAllocator(unsigned int u32PhyAddr)
{
    if (gtMloadMemAllocator.alloc == NULL || gtMloadMemAllocator.free == NULL || gtMloadMemAllocator.map == NULL
        || gtMloadMemAllocator.unmap == NULL || gtMloadMemAllocator.flush_cache == NULL)
    {
        return 0xFFFFFFFF;
    }

    if (u32PhyAddr == 0xFFFFFFFF)
    {
        return 0;
    }

    return u32PhyAddr;
}

void *MloadMalloc(int size)
{
    void *pVir_addr;

    pVir_addr = CamOsMemAlloc(size);

    return pVir_addr;
}

void MloadFree(void *pVir_addr)
{
    CamOsMemRelease(pVir_addr);
}

void *MloadMallocNonCache(int size, int align, unsigned int *u32pRetPhyAddr)
{
    void *pVir_addr;

    pVir_addr = _MloadAllocMemAllocator(size, u32pRetPhyAddr);
    if (pVir_addr == NULL && *u32pRetPhyAddr == 0)
    {
        CamOsRet_e eRet;
        void *_pVirtPtr;
        void *_pPhysPtr;
        void *_pMiuPtr;
        char szMemName[16];
        CamOsTimespec_t tRes;
        CamOsGetTimeOfDay(&tRes);
        CamOsSnprintf(szMemName, sizeof(szMemName), "MloadMem%.6d", tRes.nNanoSec);
        eRet = CamOsDirectMemAlloc(szMemName, size, &_pVirtPtr, &_pPhysPtr, &_pMiuPtr);
        if (eRet == CAM_OS_OK)
        {
            *u32pRetPhyAddr = _pPhysPtr;
            pVir_addr = _pVirtPtr;
        }
    }
    if (pVir_addr != NULL)
        giMloadMemAllocatedCounter++;
    return pVir_addr;
}

void MloadFreeNonCache(int size, void *pVir_addr, unsigned int u32PhyAddr)
{
    if (pVir_addr != NULL || u32PhyAddr != 0)
    {
        if (_MloadFreeMemAllocator(size, pVir_addr, u32PhyAddr) == -1)
        {
            CamOsDirectMemRelease(pVir_addr, size);
        }
        giMloadMemAllocatedCounter--;
    }
}

void MloadFlushNonCache(void *pVir_addr, unsigned int u32Size)
{
}

unsigned int MloadHalUtilPHY2MIUAddr(unsigned int phyaddr)
{
    u32 u32Result;

    u32Result = _MloadMiuAddrMemAllocator(phyaddr);
    if (u32Result == 0xFFFFFFFF)
    {
        u32Result = (u32)CamOsDirectMemPhysToMiu((void *)phyaddr);
    }

    return u32Result;
}

void *MloadVA2PA(void *pVir_addr)
{
    return NULL;
}

void MloadRegW(MloadCmdqIf_t *pCmqInterface_t, unsigned int uBank, unsigned int uOffset, short unsigned int uVal, short unsigned int Mask)
{
    if (pCmqInterface_t)
    {
        pCmqInterface_t->RegWM(pCmqInterface_t, (uBank << 8) + (uOffset << 1), uVal, Mask);
    }
    else if (gpIoBase)
    {
        volatile u16 *regAddr = (volatile u16 *)(gpIoBase + (uBank << 9) + (uOffset << 2));
        u16 regVal = *regAddr;
        regVal = (regVal & ~Mask) | (uVal & Mask);
        *regAddr = regVal;
    }
}

void MloadRegR(MloadCmdqIf_t *pCmqInterface_t, unsigned int uBank, unsigned int uOffset, short unsigned int *uValue)
{
    if (pCmqInterface_t == NULL && gpIoBase)
    {
        *uValue = *(volatile u16 *)(gpIoBase + uBank * 0x200 + uOffset * 4);
    }
    else
        *uValue = 0;
}

unsigned int MloadPollRegBit(MloadCmdqIf_t *pCmqInterface_t, unsigned int uBank, unsigned int uOffset, short unsigned int uValue, short unsigned int Mask, unsigned int bPollEq)
{
    if (pCmqInterface_t)
    {
        return pCmqInterface_t->RegPollWait(pCmqInterface_t, (uBank << 8) + (uOffset << 1), uValue, Mask, 1000);
    }

    return 0xFFFFFFFF;
}

void MloadDelayNs(MloadCmdqIf_t *pCmqInterface_t, unsigned int uTimeNs)
{
    if (pCmqInterface_t)
    {
        pCmqInterface_t->CmdDelay(pCmqInterface_t, uTimeNs);
    }
    else
    {
        udelay(uTimeNs / 1000);
    }
}
