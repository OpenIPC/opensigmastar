#ifndef _MHAL_CHIP_COMMON_MLOAD_DRV_INC_DRV_MLOAD_H_
#define _MHAL_CHIP_COMMON_MLOAD_DRV_INC_DRV_MLOAD_H_

#include "../../hal/infinity6b0/inc/hal_mload.h"
#include "cam_os_wrapper.h"
#include "mload_common.h"

typedef void *MLOAD_HANDLE;

typedef struct
{
    MLOAD_IQ_MEM *mload_mem_cfg;
    MloadCmdqIf_t *pCmqInterface_t;
    MLOAD_IQ_MEM *ptMload_mem_cfg[6];
    int iMloadWorkingQueueIndex;
    int iMloadAvailableCounter;
    int iMloadAllocatedCounter;
    CamOsMutex_t tMloadLock;
    int iDbgTempCounter;
    int iDbgMaxAllocated;
    int iDbgIsSetOrApply;
    int iDbgErrorFlag;
} mload_handle;

int DrvIsp_MLoadInit(MLOAD_HANDLE *handle);

int DrvIsp_MLoadFreeHandle(MLOAD_HANDLE handle);

int DrvIsp_MLoadNextFrame(MLOAD_HANDLE handle);

int DrvIsp_MLoadFreeFrame(MLOAD_HANDLE handle, int iToFreeFrameIndex);

int DrvIsp_MLoadTableShadSet(MLOAD_HANDLE handle, void *pMloadShd, IC_MLOAD_ID_ACT_ENUM eMloadIdActType);

int DrvScl_MLoadTableShadSet(MLOAD_HANDLE handle, void *pMloadShd, IC_MLOAD_ID_ACT_ENUM eMloadIdActType);

int DrvIsp_MLoadTableSet(MLOAD_HANDLE handle, int idx, const short unsigned int *table);

const short unsigned int *DrvIsp_MLoadTableGet(MLOAD_HANDLE handle, int idx);

int DrvIsp_MLoadGetMaxShdNum(void);

int DrvIsp_MLoadApply(MLOAD_HANDLE handle);

int DrvScl_MLoadApply(MLOAD_HANDLE handle);

MloadCmdqIf_t *DrvIsp_MLoadChangeCmdQ(MLOAD_HANDLE handle, MloadCmdqIf_t *pNewCmdQ);

int DrvScl_MLoadRead(int nDataWidth, int id, int sram_offset, ISP_MLOAD_OUTPUT *output);

int DrvIsp_MLoadRead(int nDataWidth, int id, int sram_offset, ISP_MLOAD_OUTPUT *output);

int DrvMloadGetIdTableAmount(MLOAD_HANDLE handle, int id);

int DrvMloadGetWdrSize(void);

int DrvMloadUT_InitShdContent(void *pMloadShd, char cPattern);

int DrvMloadGetMaxShdId(void);

int DrvMloadGetSize(int nMloadId);

int DrvMloadConvertIDs(int nMloadShdEnumId);

void *DrvMloadConvertBuffAddr(int nMloadId, void *pMloadLayoutShd);

#endif
