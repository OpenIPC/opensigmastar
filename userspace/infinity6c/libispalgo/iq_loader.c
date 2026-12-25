#include "drv_ms_rwcfg.h"
#include "cam_os_wrapper.h"

int IspLoadIqCfg(ISP_DBGBUF_HANDLE *pHandle, void *pCfg, unsigned int Len);
void IspFreeIqCfg(ISP_DBGBUF_HANDLE *pHandle);

int IspLoadIqCfg(ISP_DBGBUF_HANDLE *pHandle, void *pCfg, unsigned int Len)
{
    int nIqSize;
    int nChecksum;

    Cfg_InitDbgBuf(pHandle);
    nIqSize = Cfg_GetDbgBufSize(*pHandle);
    if (Len < 8 || nIqSize > Len - 8)
    {
        IspFreeIqCfg(pHandle);
        return -1;
    }

    nChecksum = cfg_InitBinInfo(*pHandle, pCfg);
    if (*(int *)pCfg != nChecksum)
    {
        IspFreeIqCfg(pHandle);
        return -1;
    }

    return 0;
}

void IspFreeIqCfg(ISP_DBGBUF_HANDLE *pHandle)
{
    if (*pHandle)
    {
        cfg_ReleaseDBGInfo((ISP_DBGBUF_HANDLE **)pHandle);
    }
    *pHandle = NULL;
}
