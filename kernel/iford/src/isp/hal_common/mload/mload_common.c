#include <linux/module.h>
#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"
#include "../../../common/hal_common/hal_isp_cmdq_if.h"
#include "../mload_common.h"

#define MLOAD_BANK_OFFSET(nDevId) (((nDevId) == 1) ? 0x400 : 0)

#define MLOAD_MEM_ALLOCATOR_READY()                                                                    \
    (g_stMloadMemAllocator.alloc && g_stMloadMemAllocator.free && g_stMloadMemAllocator.map            \
     && g_stMloadMemAllocator.unmap && g_stMloadMemAllocator.flush_cache)

void *MloadVA2PA(void *pVirAddr);

static MloadMemAllocator_t g_stMloadMemAllocator;
static int g_s32MloadMemAllocatedCounter;
void *gp_pIoBase;

int MloadSetMemAllocator(MloadMemAllocator_t *ptMemAllocator)
{
    if (ptMemAllocator == NULL || ptMemAllocator->flush_cache == NULL || ptMemAllocator->alloc == NULL
        || ptMemAllocator->free == NULL || ptMemAllocator->map == NULL || ptMemAllocator->unmap == NULL)
    {
        return -1;
    }

    if (g_stMloadMemAllocator.alloc != NULL || g_stMloadMemAllocator.free != NULL || g_stMloadMemAllocator.map != NULL
        || g_stMloadMemAllocator.unmap != NULL || g_stMloadMemAllocator.flush_cache != NULL)
    {
        return -1;
    }

    if (g_s32MloadMemAllocatedCounter != 0)
    {
        return -1;
    }

    CamOsMemcpy(&g_stMloadMemAllocator, ptMemAllocator, sizeof(MloadMemAllocator_t));

    return 0;
}

void MloadClearMemAllocator(void)
{
    g_stMloadMemAllocator.alloc = NULL;
    g_stMloadMemAllocator.free = NULL;
    g_stMloadMemAllocator.map = NULL;
    g_stMloadMemAllocator.unmap = NULL;
    g_stMloadMemAllocator.flush_cache = NULL;
}

static inline void *_MLOAD_COMMON_AllocMemAllocator(u32 nDevId, int size, ss_miu_addr_t *u32pRetPhyAddr)
{
    u64 u64PhyAddr = 0;
    void *pVirAddr = NULL;
    s32 s32Ret;

    if (!MLOAD_MEM_ALLOCATOR_READY())
    {
        *u32pRetPhyAddr = 0;
        return NULL;
    }

    s32Ret = g_stMloadMemAllocator.alloc(nDevId, (u8 *)"ISP_MLOAD", size, &u64PhyAddr);
    if (s32Ret != 0)
    {
        *u32pRetPhyAddr = (ss_miu_addr_t)-1;
        CamOsPrintf("\n~[Mload-A]AllocMemFail!\n");
        return NULL;
    }

    pVirAddr = g_stMloadMemAllocator.map(u64PhyAddr, size, 0);
    if (pVirAddr == NULL)
    {
        *u32pRetPhyAddr = (ss_miu_addr_t)-1;
        g_stMloadMemAllocator.free(nDevId, u64PhyAddr);
        CamOsPrintf("\n~[Mload-A]MapMemFail!\n");
        return NULL;
    }

    *u32pRetPhyAddr = u64PhyAddr;

    return pVirAddr;
}

static int _MLOAD_COMMON_FreeMemAllocator(u32 nDevId, void *pVirAddr, ss_miu_addr_t u32PhyAddr)
{
    int iVar1;

    if ((((g_stMloadMemAllocator.alloc == NULL) || (g_stMloadMemAllocator.free == NULL)) || (g_stMloadMemAllocator.map == NULL)) || ((g_stMloadMemAllocator.unmap == NULL || (g_stMloadMemAllocator.flush_cache == NULL))))
    {
        iVar1 = -1;
    }
    else
    {
        iVar1 = 0;
        if (pVirAddr != NULL)
        {
            if (u32PhyAddr != 0)
            {
                (*g_stMloadMemAllocator.unmap)(pVirAddr);
                (*g_stMloadMemAllocator.free)(nDevId,u32PhyAddr);
            }
            iVar1 = 0;
        }
    }
    return iVar1;
}

static inline ss_miu_addr_t _MLOAD_COMMON_MiuAddrMemAllocator(ss_miu_addr_t u32PhyAddr)
{
    if (!MLOAD_MEM_ALLOCATOR_READY())
    {
        return (ss_miu_addr_t)-1;
    }

    if (u32PhyAddr == (ss_miu_addr_t)-1)
    {
        return 0;
    }

    return u32PhyAddr;
}

void *MloadMalloc(int size)
{
    void *pVirAddr;

    pVirAddr = CamOsMemAlloc(size);

    return pVirAddr;
}

void MloadFree(void *pVirAddr)
{
    CamOsMemRelease(pVirAddr);
}

void *MloadMallocNonCache(u32 nDevId, int size, int align, ss_miu_addr_t *u32pRetPhyAddr)
{
    void *pVirAddr;

    pVirAddr = _MLOAD_COMMON_AllocMemAllocator(nDevId, size, u32pRetPhyAddr);
    if (pVirAddr == NULL && *u32pRetPhyAddr == 0)
    {
        void *pVirtPtr;
        ss_phys_addr_t u64PhyAddr;
        ss_miu_addr_t u64MiuAddr;
        char szMemName[16];
        CamOsTimespec_t tRes;

        CamOsGetTimeOfDay(&tRes);
        CamOsSnprintf(szMemName, sizeof(szMemName), "MloadMem%.6d", tRes.nNanoSec);
        u64PhyAddr = CamOsContiguousMemAlloc(size);
        u64MiuAddr = CamOsMemPhysToMiu(u64PhyAddr);
        pVirtPtr = CamOsMemMap(u64PhyAddr, size, 0);
        *u32pRetPhyAddr = u64PhyAddr;
        pVirAddr = pVirtPtr;
    }

    if (pVirAddr != NULL)
    {
        g_s32MloadMemAllocatedCounter++;
    }

    return pVirAddr;
}

void MloadFreeNonCache(u32 nDevId, int size, void *pVirAddr, ss_miu_addr_t u32PhyAddr)
{
    int iVar1;
    u64 p0;

    if ((pVirAddr != NULL) || (u32PhyAddr != 0))
    {
        iVar1 = _MLOAD_COMMON_FreeMemAllocator(nDevId,pVirAddr,u32PhyAddr);
        if (iVar1 == -1)
        {
            p0 = CamOsMemMiuToPhys(u32PhyAddr);
            CamOsContiguousMemRelease(p0);
        }
        g_s32MloadMemAllocatedCounter = g_s32MloadMemAllocatedCounter + -1;
    }
}

void MloadFlushNonCache(void *pVirAddr, u32 u32Size)
{
}

ss_miu_addr_t MloadHalUtilPHY2MIUAddr(ss_miu_addr_t phyaddr)
{
    ss_miu_addr_t u32Result;

    u32Result = _MLOAD_COMMON_MiuAddrMemAllocator(phyaddr);
    if (u32Result == (ss_miu_addr_t)-1)
    {
        u32Result = CamOsMemPhysToMiu(phyaddr);
    }

    return u32Result;
}

void *MloadVA2PA(void *pVirAddr)
{
    return NULL;
}

void MloadRegW(u32 nDevId, MloadCmdqIf_t *pCmqInterface_t, u32 uBank, u32 uOffset, u16 uVal, u16 Mask)
{
    u32 nBankOffset = MLOAD_BANK_OFFSET(nDevId);

    if (pCmqInterface_t)
    {
        pCmqInterface_t->RegWM(nDevId, pCmqInterface_t, ((uBank + nBankOffset) << 8) + (uOffset << 1), uVal, Mask);
    }
    else if (gp_pIoBase)
    {
        u16 *regAddr = (u16 *)(gp_pIoBase + ((uBank + nBankOffset) << 9) + (uOffset << 2));
        u16 regVal = *regAddr;

        regVal = (regVal & ~Mask) | (uVal & Mask);
        *regAddr = regVal;
    }
}

void MloadRegR(u32 nDevId, MloadCmdqIf_t *pCmqInterface_t, u32 uBank, u32 uOffset, u16 *uValue)
{
    u32 nBankOffset = MLOAD_BANK_OFFSET(nDevId);

    if (pCmqInterface_t)
    {
        *uValue = 0;
    }
    else if (gp_pIoBase)
    {
        *uValue = *(u16 *)(gp_pIoBase + ((uBank + nBankOffset) << 9) + (uOffset << 2));
    }
    else
    {
        *uValue = 0;
    }
}

u32 MloadPollRegBit(u32 nDevId, MloadCmdqIf_t *pCmqInterface_t, u32 uBank, u32 uOffset, u16 uValue, u16 Mask, u32 bPollEq)
{
    u32 nBankOffset = MLOAD_BANK_OFFSET(nDevId);

    if (pCmqInterface_t)
    {
        return pCmqInterface_t->RegPollWait(nDevId, pCmqInterface_t, ((uBank + nBankOffset) << 8) + (uOffset << 1), uValue, Mask, 1000);
    }

    return 0xFFFFFFFF;
}

void MloadDelayNs(u32 nDevId, MloadCmdqIf_t *pCmqInterface_t, u32 uTimeNs)
{
    if (pCmqInterface_t)
    {
        pCmqInterface_t->CmdDelay(nDevId, pCmqInterface_t, uTimeNs);
    }
    else
    {
        CamOsUsDelay(uTimeNs / 1000);
    }
}
