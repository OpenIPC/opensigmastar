#ifndef _MHAL_CHIP_COMMON_MLOAD_DRV_PUB_MDRV_MLOAD_H_
#define _MHAL_CHIP_COMMON_MLOAD_DRV_PUB_MDRV_MLOAD_H_

#include "../inc/mload_common.h"

typedef void *MLOAD_HANDLE;

typedef enum
{
    MLOAD_ID_ACT_FRAME_ACTIVE = 1,
    MLOAD_ID_ACT_FRAME_BLANK = 2,
    MLOAD_ID_ACT_SKIP_WAIT_HW_NOT_BUSY = 64,
    MLOAD_ID_ACT_FORCE = 128,
} MLOAD_ID_ACT_ENUM;

void *IspMLoadInit(void);

int IspMLoadDeInit(void *handle);

int IspMLoadNextFrame(void *handle);

int IspMLoadFreeFrame(void *handle, int iToFreeFrameIndex);

int IspMLoadSetMemAllocator(MloadMemAllocator_t *ptMemAllocator);

const short unsigned int *IspMLoadTableGet(void *handle, int id);

int IspMLoadGetWdrSize(void);

int IspMLoadGetMaxShdId(void);

int IspMLoadGetSize(int nMloadId);

int IspMLoadConvertIDs(int nMloadShdEnumId);

void *IspMLoadConvertBuffAddr(int nMloadId, void *pMloadLayoutShd);

int IspMloadCombieSet(void *handle, void *pMloadShd, MloadCmdqIf_t *pCmdqIF, MLOAD_ID_ACT_ENUM eMloadIdActType);

#endif
