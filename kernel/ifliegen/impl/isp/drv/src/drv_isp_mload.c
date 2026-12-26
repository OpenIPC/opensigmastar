#include "isp_macros.h"

int DRV_ISP_MloadCombieSet(ISP_ChnData_t *pChnData, ISP_MloadData_t *pMloadData, DrvMloadShd_t *pMloadIqShd, u32 actType, int chn)
{
    int ret;
    int startId = 0;
    int endId = -1;
    const ISP_MloadTableItemInfo_t *pMloadItem;
    ISP_MloadMemCfg_t pMloadMemCfg = {0};

    if (pMloadData == NULL || pMloadIqShd == NULL)
    {
        ISP_ERR(32, "null ptr or addr\n");
        return -1;
    }
    while (actType & 3)
    {
        if (actType & 1)
        {
            if (chn == 0)
            {
                startId = 0;
                endId = 17;
            }
            else if (chn == 1)
            {
                startId = 18;
                endId = 24;
            }
            else
            {
                return -1;
            }
            actType &= ~1;
        }
        else if (actType & 2)
        {
            endId = -1;
            actType &= ~2;
        }
        for (; startId <= endId; startId++)
        {
            pMloadItem = HAL_ISP_MloadGetTableItemInfo(startId);
            if (pMloadItem == NULL)
            {
                continue;
            }
            if ((actType & 0x80) || (pMloadIqShd->dirty & (1 << startId)))
            {
                pMloadIqShd->dirty &= ~(1 << startId);
                pMloadMemCfg.dirty |= 1 << startId;
            }
        }
        pMloadMemCfg.skipWaitHwNotBusy = (actType & 0x40) ? 1 : 0;
        pMloadMemCfg.miuAddr = pMloadData->bufInfo.miuAddr + ((int)pMloadIqShd - (int)pMloadData->pVirtMloadShd);
        if (pChnData->splitInfo.enable)
        {
            pMloadMemCfg.miuAddrPerSlice = pMloadData->bufInfo.miuAddr + ((int)&pMloadIqShd->ShdPerSlice[pMloadData->curSliceId] - (int)pMloadData->pVirtMloadShd);
        }
        else
        {
            pMloadMemCfg.miuAddrPerSlice = 0;
        }
    }
    CamOsMemFlush(pMloadIqShd, sizeof(DrvMloadShd_t));
    ret = HAL_ISP_MloadApply(gp_ispModule->ispHwDev[pChnData->dev]->halHnd, &pMloadMemCfg, 0, HAL_ISP_MloadGetShadIdMax(), chn);
    return ret;
}
