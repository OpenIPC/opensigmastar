#include "../../hal/common/inc/MsCommon.h"
#include "../inc/vdi.h"
#include "cam_os_wrapper.h"

#undef inline
#define inline inline __attribute__((unused)) notrace

inline JPD_MMA_info_t *get_Allocate_info(long unsigned int coreIdx);
int Allocate_MMA_alloc(void *pmhalHandle, Jpd_AddrBuffer_t *pDevBuf, MS_U8 *pMmaHeapName, char *name, bool bNeedVmap);
void Allocate_MMA_free(void *pmhalHandle, Jpd_AddrBuffer_t *pDevBuf);
MS_U64 map_phys_addr_to_virt_base(void *pmhalHandle, MS_U64 phys_addr, MS_U32 size);
void ummap_virt_base(long unsigned int virt_addr);

static JPD_MMA_info_t s_jpdmma_info[2];

inline JPD_MMA_info_t *get_Allocate_info(long unsigned int coreIdx)
{
    if (coreIdx > 0)
    {
        return NULL;
    }

    return &s_jpdmma_info[coreIdx];
}

int Allocate_MMA_alloc(void *pmhalHandle, Jpd_AddrBuffer_t *pDevBuf, MS_U8 *pMmaHeapName, char *name, bool bNeedVmap)
{
    MS_PHY phy_addr;
    MS_U32 ret;
    JPD_MMA_info_t *pJpdMMA_device = get_Allocate_info(0);

    ret = pJpdMMA_device->JpdMMACB.AllocMma(pmhalHandle, pMmaHeapName,
                                            (MS_U8 *)(name ? name : "jpd_dma"), pDevBuf->size, &phy_addr);
    if (ret)
    {
        pDevBuf->phys_addr = -1;
        CamOsPrintf("alloc cma fail %s %d Name:%s size:0x%x\n", __FUNCTION__, 50, name ? name : "jpd_dma", pDevBuf->size);
        return -1;
    }

    pDevBuf->phys_addr = phy_addr;
    if (bNeedVmap)
    {
        pDevBuf->virt_addr = (unsigned long)pJpdMMA_device->JpdMMACB.Map(phy_addr, pDevBuf->size, 0);
        if (!pDevBuf->virt_addr)
        {
            pJpdMMA_device->JpdMMACB.FreeMma(pmhalHandle, phy_addr);
            pDevBuf->phys_addr = -1;
            CamOsPrintf("cma map fail %s %d Name:%s size:0x%x\n", __FUNCTION__, 62, name ? name : "jpd_dma", pDevBuf->size);
            return -1;
        }
    }
    else
    {
        pDevBuf->virt_addr = 0;
    }

    return ret;
}

void Allocate_MMA_free(void *pmhalHandle, Jpd_AddrBuffer_t *pDevBuf)
{
    JPD_MMA_info_t *pJpdMMA_device = get_Allocate_info(0);

    if (pDevBuf->virt_addr)
        pJpdMMA_device->JpdMMACB.Unmap((void *)pDevBuf->virt_addr);
    pDevBuf->virt_addr = 0;
    if (pDevBuf->phys_addr == (unsigned long)-1)
    {
        CamOsPrintf("allocate_MMA_free pDevBuf->phys_addr invalid\n");
    }
    pJpdMMA_device->JpdMMACB.FreeMma(pmhalHandle, pDevBuf->phys_addr);
    pDevBuf->phys_addr = -1;
}

MS_U64 map_phys_addr_to_virt_base(void *pmhalHandle, MS_U64 phys_addr, MS_U32 size)
{
    MS_PHY Vir_addr;
    MS_PHY Phy_addr;
    JPD_MMA_info_t *pJpdMMA_device = get_Allocate_info(0);

    Phy_addr = phys_addr;

    if (size == 0)
    {
        CamOsPrintf("size invaild,pls check\n");
        return -1;
    }

    Vir_addr = (MS_PHY)(unsigned long)pJpdMMA_device->JpdMMACB.Map(Phy_addr, size, 0);
    if (Vir_addr)
    {
        return Vir_addr;
    }

    pJpdMMA_device->JpdMMACB.FreeMma(pmhalHandle, Phy_addr);
    CamOsPrintf("cma map fail %s %d size:0x%x\n", __FUNCTION__, 110, size);

    return -1;
}

void ummap_virt_base(long unsigned int virt_addr)
{
    JPD_MMA_info_t *pJpdMMA_device = get_Allocate_info(0);

    if (virt_addr)
        pJpdMMA_device->JpdMMACB.Unmap((void *)virt_addr);
}
