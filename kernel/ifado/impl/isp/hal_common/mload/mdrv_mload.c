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

int IspMLoadNextFrame(MLOAD_HANDLE handle)
{
    return DrvIspMloadNextFrame(handle);
}

int IspMLoadFreeFrame(MLOAD_HANDLE handle, int iToFreeFrameIndex)
{
    return DrvIspMloadFreeFrame(handle, iToFreeFrameIndex);
}

int IspMLoadSetMemAllocator(MloadMemAllocator_t *ptMemAllocator)
{
    return MloadSetMemAllocator(ptMemAllocator);
}

inline MloadCmdqIf_t *IspMLoadChangeCmdqIF(MLOAD_HANDLE handle, MloadCmdqIf_t *pNew)
{
    return DrvIspMloadChangeCmdQ(handle, pNew);
}

int IspMLoadTableSet(MLOAD_HANDLE handle, int id, void *table)
{
    return DrvIspMloadTableSet(handle, id, table);
}

const u16 *IspMLoadTableGet(MLOAD_HANDLE handle, int id)
{
    return DrvIspMloadTableGet(handle, id);
}

int IspMLoadApply(MLOAD_HANDLE handle, int nReserved)
{
    return DrvIspMloadApply(handle);
}

int SclMLoadApply(MLOAD_HANDLE handle)
{
    return DrvSclMloadApply(handle);
}

int IspMLoadGetWdrSize(void)
{
    return DrvMloadGetWdrSize();
}

int IspMLoadGetMaxShdId(void)
{
    return DrvMloadGetMaxShdId();
}

int IspMLoadGetSize(int nMloadId)
{
    return DrvMloadGetSize(nMloadId);
}

int IspMLoadConvertIDs(int nMloadShdEnumId)
{
    return DrvMloadConvertIDs(nMloadShdEnumId);
}

void *IspMLoadConvertBuffAddr(int nMloadId, void *pMloadLayoutShd)
{
    return DrvMloadConvertBuffAddr(nMloadId, pMloadLayoutShd);
}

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
