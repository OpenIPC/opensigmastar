#include <linux/module.h>
#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"
#include "../../../common/hal_common/hal_isp_cmdq_if.h"
#include "../mload_common.h"
#include "../ifado/hal_mload.h"
#include "../mdrv_mload.h"
#include "../drv_mload.h"

#define MLOAD_MAX_HANDLE 32

void IspMLoadReleaseModule(void);
inline MloadCmdqIf_t *IspMLoadChangeCmdqIF(MLOAD_HANDLE handle, MloadCmdqIf_t *pNew);
int IspMLoadTableSet(MLOAD_HANDLE handle, int id, void *table);
int IspMLoadApply(MLOAD_HANDLE handle, int nReserved);
int SclMLoadApply(MLOAD_HANDLE handle);
int IspMLoadGetWdrSize(void);

MLOAD_HANDLE g_tBakMloadHandle[MLOAD_MAX_HANDLE] = {0};

u16 IspMLoadGetLayoutSize(void)
{
    return DrvIspMloadGetLayoutSize();
}
EXPORT_SYMBOL(IspMLoadGetLayoutSize);

MLOAD_HANDLE IspMLoadInit(u32 nDevId)
{
    int i;
    MLOAD_HANDLE hnd = NULL;

    for (i = 0; i < MLOAD_MAX_HANDLE; i++)
    {
        if (g_tBakMloadHandle[i] == NULL)
        {
            MloadWarperInit();
            DrvIspMloadInit(&hnd, nDevId);
            g_tBakMloadHandle[i] = hnd;
            break;
        }
    }

    return hnd;
}
EXPORT_SYMBOL(IspMLoadInit);

int IspMLoadDeInit(MLOAD_HANDLE handle)
{
    int i;

    if (handle)
    {
        for (i = 0; i < MLOAD_MAX_HANDLE; i++)
        {
            if (g_tBakMloadHandle[i] == handle)
            {
                g_tBakMloadHandle[i] = NULL;
                break;
            }
        }
    }

    return DrvIspMloadFreeHandle(handle);
}
EXPORT_SYMBOL(IspMLoadDeInit);

void IspMLoadReleaseModule(void)
{
    int i;

    for (i = 0; i < MLOAD_MAX_HANDLE; i++)
    {
        IspMLoadDeInit(g_tBakMloadHandle[i]);
    }

    MloadClearMemAllocator();
    MloadWarperDeInit();
}
EXPORT_SYMBOL(IspMLoadReleaseModule);

int IspMLoadNextFrame(MLOAD_HANDLE handle)
{
    return DrvIspMloadNextFrame(handle);
}
EXPORT_SYMBOL(IspMLoadNextFrame);

int IspMLoadFreeFrame(MLOAD_HANDLE handle, int iToFreeFrameIndex)
{
    return DrvIspMloadFreeFrame(handle, iToFreeFrameIndex);
}
EXPORT_SYMBOL(IspMLoadFreeFrame);

int IspMLoadSetMemAllocator(MloadMemAllocator_t *ptMemAllocator)
{
    return MloadSetMemAllocator(ptMemAllocator);
}
EXPORT_SYMBOL(IspMLoadSetMemAllocator);

inline MloadCmdqIf_t *IspMLoadChangeCmdqIF(MLOAD_HANDLE handle, MloadCmdqIf_t *pNew)
{
    return DrvIspMloadChangeCmdQ(handle, pNew);
}
EXPORT_SYMBOL(IspMLoadChangeCmdqIF);

int IspMLoadTableSet(MLOAD_HANDLE handle, int id, void *table)
{
    return DrvIspMloadTableSet(handle, id, table);
}
EXPORT_SYMBOL(IspMLoadTableSet);

const u16 *IspMLoadTableGet(MLOAD_HANDLE handle, int id)
{
    return DrvIspMloadTableGet(handle, id);
}
EXPORT_SYMBOL(IspMLoadTableGet);

int IspMLoadApply(MLOAD_HANDLE handle, int nReserved)
{
    return DrvIspMloadApply(handle);
}
EXPORT_SYMBOL(IspMLoadApply);

int SclMLoadApply(MLOAD_HANDLE handle)
{
    return DrvSclMloadApply(handle);
}
EXPORT_SYMBOL(SclMLoadApply);

int IspMLoadGetWdrSize(void)
{
    return DrvMloadGetWdrSize();
}
EXPORT_SYMBOL(IspMLoadGetWdrSize);

int IspMLoadGetMaxShdId(void)
{
    return DrvMloadGetMaxShdId();
}
EXPORT_SYMBOL(IspMLoadGetMaxShdId);

int IspMLoadGetSize(int nMloadId)
{
    return DrvMloadGetSize(nMloadId);
}
EXPORT_SYMBOL(IspMLoadGetSize);

int IspMLoadConvertIDs(int nMloadShdEnumId)
{
    return DrvMloadConvertIDs(nMloadShdEnumId);
}
EXPORT_SYMBOL(IspMLoadConvertIDs);

void *IspMLoadConvertBuffAddr(int nMloadId, void *pMloadLayoutShd)
{
    return DrvMloadConvertBuffAddr(nMloadId, pMloadLayoutShd);
}
EXPORT_SYMBOL(IspMLoadConvertBuffAddr);

int IspMloadCombieSet(MLOAD_HANDLE handle, void *pMloadShd, MloadCmdqIf_t *pCmdqIF, u32 nMloadIdActType)
{
    MloadCmdqIf_t *pPreCmdq;
    int iResult = -1;

    if (DrvSclMloadTableShadSet(handle, pMloadShd, nMloadIdActType) == 0)
    {
        pPreCmdq = IspMLoadChangeCmdqIF(handle, pCmdqIF);
        iResult = DrvSclMloadApply(handle) ? -1 : 0;
        IspMLoadChangeCmdqIF(handle, pPreCmdq);
    }

    if (DrvIspMloadTableShadSet(handle, pMloadShd, nMloadIdActType) == 0)
    {
        pPreCmdq = IspMLoadChangeCmdqIF(handle, pCmdqIF);
        if (DrvIspMloadApply(handle) == 0)
            iResult = 0;
        IspMLoadChangeCmdqIF(handle, pPreCmdq);
    }

    return iResult;
}
EXPORT_SYMBOL(IspMloadCombieSet);
