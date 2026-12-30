#include "../../../../common/hal_isp_cmdq_if.h"
#include "../../inc/mload_common.h"
#include "../../../hal/infinity6b0/inc/hal_mload.h"
#include "../../pub/mdrv_mload.h"
#include "../../inc/drv_mload.h"

#define MLOAD_MAX_HANDLE 4
#define SYSFS_COMBIE_STATUS_NUM 60
#define MLOAD_DOMAIN_SCL 0x1
#define MLOAD_DOMAIN_ISP 0x2
#define MLOAD_DOMAIN_UT 0x80

typedef struct
{
    void *handle;
    void *pMloadShd;
    int iTypes;
    int IDs[15];
} SYSFS_COMBIE_STATUS_T;

void *IspMLoadInit(void);
int IspMLoadDeInit(void *handle);
void IspMLoadReleaseModule(void);
int IspMLoadNextFrame(void *handle);
int IspMLoadFreeFrame(void *handle, int iToFreeFrameIndex);
int IspMLoadSetMemAllocator(MloadMemAllocator_t *ptMemAllocator);
MloadCmdqIf_t *IspMLoadChangeCmdqIF(void *handle, MloadCmdqIf_t *pNew);
int IspMLoadTableSet(void *handle, int id, void *table);
const short unsigned int *IspMLoadTableGet(void *handle, int id);
int IspMLoadApply(void *handle, int nReserved);
int SclMLoadApply(void *handle);
int IspMLoadGetWdrSize(void);
int IspMLoadGetMaxShdId(void);
int IspMLoadGetSize(int nMloadId);
int IspMLoadConvertIDs(int nMloadShdEnumId);
void *IspMLoadConvertBuffAddr(int nMloadId, void *pMloadLayoutShd);
int IspMloadCombieSet(void *handle, void *pMloadShd, MloadCmdqIf_t *pCmdqIF, MLOAD_ID_ACT_ENUM eMloadIdActType);

extern SYSFS_COMBIE_STATUS_T g_tSysfsCombieStatus[SYSFS_COMBIE_STATUS_NUM];
extern int g_iSysfsCombieStatusIndex;
extern int g_iSysfsCombieFlag;
extern int g_iIoctl_Mload_Domain;
extern MLOAD_HANDLE g_MloadUT_hnd;

void *g_tBakMloadHandle[4];

void *IspMLoadInit(void)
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

int IspMLoadDeInit(void *handle)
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

int IspMLoadNextFrame(void *handle)
{
    return DrvIsp_MLoadNextFrame(handle);
}

int IspMLoadFreeFrame(void *handle, int iToFreeFrameIndex)
{
    return DrvIsp_MLoadFreeFrame(handle, iToFreeFrameIndex);
}

int IspMLoadSetMemAllocator(MloadMemAllocator_t *ptMemAllocator)
{
    return MloadSetMemAllocator(ptMemAllocator);
}

MloadCmdqIf_t *IspMLoadChangeCmdqIF(void *handle, MloadCmdqIf_t *pNew)
{
    return DrvIsp_MLoadChangeCmdQ(handle, pNew);
}

int IspMLoadTableSet(void *handle, int id, void *table)
{
    return DrvIsp_MLoadTableSet(handle, id, table);
}

const short unsigned int *IspMLoadTableGet(void *handle, int id)
{
    return DrvIsp_MLoadTableGet(handle, id);
}

int IspMLoadApply(void *handle, int nReserved)
{
    if (g_iIoctl_Mload_Domain & MLOAD_DOMAIN_ISP)
    {
        return DrvIsp_MLoadApply(handle);
    }

    return -1;
}

int SclMLoadApply(void *handle)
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

int IspMloadCombieSet(void *handle, void *pMloadShd, MloadCmdqIf_t *pCmdqIF, MLOAD_ID_ACT_ENUM eMloadIdActType)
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
            if (((I6B0_tDrvMloadShd_t *)pMloadShd)->iDirty[i] == 1)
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
