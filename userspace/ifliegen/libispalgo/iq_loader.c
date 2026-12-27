#include <string.h>
#include "drv_ms_rwcfg.h"
#include "cam_os_wrapper.h"

int IQ_LOADER_IspLoadIqCfg(ISP_CFG_BUF_HANDLE *pHandle, void *pCfg, unsigned int Len);
void IQ_LOADER_IspFreeIqCfg(ISP_CFG_BUF_HANDLE *pHandle);

int IQ_LOADER_IspLoadIqCfg(ISP_CFG_BUF_HANDLE *pHandle, void *pCfg, unsigned int Len)
{
    int nIqSize;
    int nChecksum;

    DRV_IQ_RWCFG_InitDbgBuf(pHandle);
    nIqSize = DRV_IQ_RWCFG_GetDbgBufSize(*pHandle);
    if (Len < 8 || nIqSize > Len - 8)
    {
        IQ_LOADER_IspFreeIqCfg(pHandle);
        return -1;
    }

    nChecksum = DRV_IQ_RWCFG_InitBinInfo(*pHandle, pCfg);
    if (*(int *)pCfg != nChecksum)
    {
        IQ_LOADER_IspFreeIqCfg(pHandle);
        return -1;
    }

    return 0;
}

void IQ_LOADER_IspFreeIqCfg(ISP_CFG_BUF_HANDLE *pHandle)
{
    if (*pHandle)
    {
        DRV_IQ_RWCFG_ReleaseDBGInfo((ISP_CFG_BUF_HANDLE **)pHandle);
    }
    *pHandle = NULL;
}
