#ifndef _IMPL_ISP_HAL_COMMON_DRV_MLOAD_H_
#define _IMPL_ISP_HAL_COMMON_DRV_MLOAD_H_

#include "cam_os_wrapper.h"
#include "ifado/hal_mload.h"
#include "mload_common.h"

typedef void *MLOAD_HANDLE;

struct MloadHandle_s
{
    u32 nDevId;
    MLOAD_IQ_MEM *mload_mem_cfg;
    MloadCmdqIf_t *pCmqInterface_t;
    MLOAD_IQ_MEM *ptMload_mem_cfg[8];
    int iMloadWorkingQueueIndex;
    int iMloadAvailableCounter;
    int iMloadAllocatedCounter;
    CamOsMutex_t tMloadLock;
    int iDbgTempCounter;
    int iDbgMaxAllocated;
    int iDbgIsSetOrApply;
    int iDbgErrorFlag;
};

typedef struct MloadHandle_s MloadHandle_t;

u16 DrvIspMloadGetLayoutSize(void);

int DrvIspMloadInit(MLOAD_HANDLE *handle, u32 nDevId);

int DrvIspMloadFreeHandle(MLOAD_HANDLE handle);

int DrvIspMloadNextFrame(MLOAD_HANDLE handle);

int DrvIspMloadFreeFrame(MLOAD_HANDLE handle, int iToFreeFrameIndex);

int DrvIspMloadTableShadSet(MLOAD_HANDLE handle, void *pMloadShd, u32 nMloadIdActType);

int DrvSclMloadTableShadSet(MLOAD_HANDLE handle, void *pMloadShd, u32 nMloadIdActType);

int DrvIspMloadTableSet(MLOAD_HANDLE handle, int idx, const u16 *table);

const u16 *DrvIspMloadTableGet(MLOAD_HANDLE handle, int idx);

int DrvIspMloadApply(MLOAD_HANDLE handle);

int DrvSclMloadApply(MLOAD_HANDLE handle);

MloadCmdqIf_t *DrvIspMloadChangeCmdQ(MLOAD_HANDLE handle, MloadCmdqIf_t *pNewCmdQ);

int DrvMloadGetWdrSize(void);

int DrvMloadGetMaxShdId(void);

int DrvMloadGetSize(int nMloadId);

int DrvMloadConvertIDs(int nMloadShdEnumId);

void *DrvMloadConvertBuffAddr(int nMloadId, void *pMloadLayoutShd);

int DrvIspMloadRead(u32 nDevId, int nDataWidth, int id, int sram_offset, ISP_MLOAD_OUTPUT *output);

#endif
