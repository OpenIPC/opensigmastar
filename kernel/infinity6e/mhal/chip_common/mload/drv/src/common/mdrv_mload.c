#include "cam_os_wrapper.h"
#include "../../../../common/hal_isp_cmdq_if.h"
#include "../../inc/mload_common.h"
#include "../../../hal/infinity6e/inc/hal_mload.h"
#include "../../pub/mdrv_mload.h"
#include "../../inc/drv_mload.h"

#define MLOAD_MAX_HANDLE 4
#define SYSFS_COMBIE_STATUS_NUM 60
#define MLOAD_DOMAIN_SCL 0x1
#define MLOAD_DOMAIN_ISP 0x2
#define MLOAD_DOMAIN_UT 0x80

typedef struct
{
    MLOAD_HANDLE handle;
    void *pMloadShd;
    int iTypes;
    int IDs[15];
} SYSFS_COMBIE_STATUS_T;

MLOAD_HANDLE IspMLoadInit(void);
int IspMLoadDeInit(MLOAD_HANDLE handle);
void IspMLoadReleaseModule(void);
int IspMLoadNextFrame(MLOAD_HANDLE handle);
int IspMLoadFreeFrame(MLOAD_HANDLE handle, int iToFreeFrameIndex);
int IspMLoadSetMemAllocator(MloadMemAllocator_t *ptMemAllocator);
MloadCmdqIf_t *IspMLoadChangeCmdqIF(MLOAD_HANDLE handle, MloadCmdqIf_t *pNew);
int IspMLoadTableSet(MLOAD_HANDLE handle, int id, void *table);
const u16 *IspMLoadTableGet(MLOAD_HANDLE handle, int id);
int IspMLoadApply(MLOAD_HANDLE handle, int nReserved);
int SclMLoadApply(MLOAD_HANDLE handle);
int IspMLoadGetWdrSize(void);
int IspMLoadGetMaxShdId(void);
int IspMLoadGetSize(int nMloadId);
int IspMLoadConvertIDs(int nMloadShdEnumId);
void *IspMLoadConvertBuffAddr(int nMloadId, void *pMloadLayoutShd);
int IspMloadCombieSet(MLOAD_HANDLE handle, void *pMloadShd, MloadCmdqIf_t *pCmdqIF, MLOAD_ID_ACT_ENUM eMloadIdActType);

extern SYSFS_COMBIE_STATUS_T g_tSysfsCombieStatus[SYSFS_COMBIE_STATUS_NUM];
extern int g_iSysfsCombieStatusIndex;
extern int g_iSysfsCombieFlag;
extern int g_iIoctl_Mload_Domain;
extern MLOAD_HANDLE g_MloadUT_hnd;

MLOAD_HANDLE g_tBakMloadHandle[MLOAD_MAX_HANDLE] = {0};

MLOAD_HANDLE IspMLoadInit(void)
{
    int i;
    MLOAD_HANDLE hnd = NULL;

    for (i = 0; i < MLOAD_MAX_HANDLE; i++)
    {
        if (g_tBakMloadHandle[i] == NULL)
        {
            MloadWarperInit();
            DrvIsp_MLoadInit(&hnd);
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

    return DrvIsp_MLoadFreeHandle(handle);
}

void IspMLoadReleaseModule(void)
{
    int i;

    for (i = 0; i < MLOAD_MAX_HANDLE; i++)
    {
        IspMLoadDeInit(g_tBakMloadHandle[i]);
    }

    _MloadClearMemAllocator();
    MloadWarperDeInit();
}

int IspMLoadNextFrame(MLOAD_HANDLE handle)
{
    return DrvIsp_MLoadNextFrame(handle);
}

int IspMLoadFreeFrame(MLOAD_HANDLE handle, int iToFreeFrameIndex)
{
    return DrvIsp_MLoadFreeFrame(handle, iToFreeFrameIndex);
}

int IspMLoadSetMemAllocator(MloadMemAllocator_t *ptMemAllocator)
{
    return MloadSetMemAllocator(ptMemAllocator);
}

MloadCmdqIf_t *IspMLoadChangeCmdqIF(MLOAD_HANDLE handle, MloadCmdqIf_t *pNew)
{
    return DrvIsp_MLoadChangeCmdQ(handle, pNew);
}

int IspMLoadTableSet(MLOAD_HANDLE handle, int id, void *table)
{
    return DrvIsp_MLoadTableSet(handle, id, table);
}

const u16 *IspMLoadTableGet(MLOAD_HANDLE handle, int id)
{
    return DrvIsp_MLoadTableGet(handle, id);
}

int IspMLoadApply(MLOAD_HANDLE handle, int nReserved)
{
    if (g_iIoctl_Mload_Domain & MLOAD_DOMAIN_ISP)
    {
        return DrvIsp_MLoadApply(handle);
    }

    return -1;
}

int SclMLoadApply(MLOAD_HANDLE handle)
{
    if (g_iIoctl_Mload_Domain & MLOAD_DOMAIN_SCL)
    {
        return DrvScl_MLoadApply(handle);
    }

    return -1;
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

int IspMloadCombieSet(MLOAD_HANDLE handle, void *pMloadShd, MloadCmdqIf_t *pCmdqIF, MLOAD_ID_ACT_ENUM eMloadIdActType)
{
    MloadCmdqIf_t *pPreCmdq;
    int iResult = -1;

    if (g_iIoctl_Mload_Domain & MLOAD_DOMAIN_UT)
    {
        if (g_MloadUT_hnd && g_MloadUT_hnd != handle)
        {
            return -1;
        }
    }

    if (g_iSysfsCombieFlag)
    {
        int i;
        int iStatusIndex;
        int iStatusIdCounter = 0;

        iStatusIndex = g_iSysfsCombieStatusIndex++;
        if (g_iSysfsCombieStatusIndex >= SYSFS_COMBIE_STATUS_NUM)
            g_iSysfsCombieStatusIndex = 0;
        if (iStatusIndex >= SYSFS_COMBIE_STATUS_NUM)
            iStatusIndex = 0;

        g_tSysfsCombieStatus[iStatusIndex].handle = handle;
        g_tSysfsCombieStatus[iStatusIndex].pMloadShd = pMloadShd;
        g_tSysfsCombieStatus[iStatusIndex].iTypes = eMloadIdActType;

        for (i = 0; i < DrvIsp_MLoadGetMaxShdNum(); i++)
        {
            if (((I6E_tDrvMloadShd_t *)pMloadShd)->iDirty[i] == 1)
                g_tSysfsCombieStatus[iStatusIndex].IDs[iStatusIdCounter++] = i;
        }

        g_tSysfsCombieStatus[iStatusIndex].IDs[iStatusIdCounter] = -1;
    }

    if (g_iIoctl_Mload_Domain & (MLOAD_DOMAIN_UT | MLOAD_DOMAIN_SCL))
    {
        if (DrvScl_MLoadTableShadSet(handle, pMloadShd, (IC_MLOAD_ID_ACT_ENUM)eMloadIdActType) == 0)
        {
            pPreCmdq = IspMLoadChangeCmdqIF(handle, pCmdqIF);
            iResult = DrvScl_MLoadApply(handle) ? -1 : 0;
            IspMLoadChangeCmdqIF(handle, pPreCmdq);
        }
    }

    if (g_iIoctl_Mload_Domain & (MLOAD_DOMAIN_UT | MLOAD_DOMAIN_ISP))
    {
        if (DrvIsp_MLoadTableShadSet(handle, pMloadShd, (IC_MLOAD_ID_ACT_ENUM)eMloadIdActType) == 0)
        {
            pPreCmdq = IspMLoadChangeCmdqIF(handle, pCmdqIF);
            if (DrvIsp_MLoadApply(handle) == 0)
                iResult = 0;
            IspMLoadChangeCmdqIF(handle, pPreCmdq);
        }
    }

    return iResult;
}
