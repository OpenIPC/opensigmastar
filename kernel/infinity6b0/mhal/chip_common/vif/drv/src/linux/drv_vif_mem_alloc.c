#include "../../../../../include/common/mhal_common.h"
#include "cam_os_wrapper.h"
#include "../../pub/mhal_vif_datatype.h"
#include "../../inc/drv_vif_mem_alloc.h"

static MS_S32 _DrvVifSysMalloc(MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr);
static MS_S32 _DrvVifSysMfree(MS_PHYADDR phyAddr);
static MS_S32 _DrvVifSysFlashCache(void *pVirtAddr, MS_U32 u32Size);
static void *_DrvVifSysMemMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache);
static void _DrvVifSysMemUnMap(void *pVirtAddr);
int DrvVifGetSysMemAlloc(MHalAllocPhyMem_t *pAllocator);

struct _DrvVifMemHandle_t
{
    void *pVirt;
    void *pPhys;
    void *pMiu;
    u32 nSize;
};

typedef struct _DrvVifMemHandle_t _DrvVifMemHandle_t;

static MS_S32 _DrvVifSysMalloc(MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr)
{
    void *pVirt;
    void *pPhys;
    void *pMiu;

    if (CamOsDirectMemAlloc((const char *)pu8Name, u32Size + sizeof(_DrvVifMemHandle_t), &pVirt, &pPhys, &pMiu) == CAM_OS_OK)
    {
        _DrvVifMemHandle_t *pHnd = (_DrvVifMemHandle_t *)pVirt;

        pHnd->nSize = u32Size + sizeof(_DrvVifMemHandle_t);
        pHnd->pMiu = pMiu;
        pHnd->pPhys = pPhys;
        pHnd->pVirt = pVirt;
        *phyAddr = (MS_PHYADDR)(u32)pMiu + sizeof(_DrvVifMemHandle_t);
        CamOsPrintf("CamOsDirectMemAlloc miu=0x%X, virt=0x%X\n", pPhys, pMiu);
        return 0;
    }

    return -1;
}

static MS_S32 _DrvVifSysMfree(MS_PHYADDR phyAddr)
{
    void *pVirt = CamOsDirectMemPhysToVirt(CamOsDirectMemMiuToPhys((void *)(u32)phyAddr));
    _DrvVifMemHandle_t *pHnd = (_DrvVifMemHandle_t *)((u8 *)pVirt - sizeof(_DrvVifMemHandle_t));

    CamOsPrintf("CamOsDirectMemRelease Phys=0x%X, Size=0x%X\n", pHnd->pPhys, pHnd->nSize);
    CamOsDirectMemRelease(pHnd->pPhys, pHnd->nSize);
    return 0;
}

static MS_S32 _DrvVifSysFlashCache(void *pVirtAddr, MS_U32 u32Size)
{
    return 0;
}

static void *_DrvVifSysMemMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache)
{
    return NULL;
}

static void _DrvVifSysMemUnMap(void *pVirtAddr)
{
}

int DrvVifGetSysMemAlloc(MHalAllocPhyMem_t *pAllocator)
{
    if (!pAllocator)
        return -1;

    pAllocator->alloc = _DrvVifSysMalloc;
    pAllocator->free = _DrvVifSysMfree;
    pAllocator->map = _DrvVifSysMemMap;
    pAllocator->unmap = _DrvVifSysMemUnMap;
    pAllocator->flush_cache = _DrvVifSysFlashCache;

    return 0;
}
