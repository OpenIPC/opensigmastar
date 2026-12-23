#ifndef _MHAL_CHIP_COMMON_MLOAD_DRV_PUB_MDRV_MLOAD_H_
#define _MHAL_CHIP_COMMON_MLOAD_DRV_PUB_MDRV_MLOAD_H_

#include "../inc/mload_common.h"
#include "cam_os_wrapper.h"

typedef void *MLOAD_HANDLE;

u16 IspMLoadGetLayoutSize(void);

MLOAD_HANDLE IspMLoadInit(u32 nDevId);

int IspMLoadDeInit(MLOAD_HANDLE handle);

int IspMLoadNextFrame(MLOAD_HANDLE handle);

int IspMLoadFreeFrame(MLOAD_HANDLE handle, int iToFreeFrameIndex);

int IspMLoadSetMemAllocator(MloadMemAllocator_t *ptMemAllocator);

const u16 *IspMLoadTableGet(MLOAD_HANDLE handle, int id);

int IspMLoadGetMaxShdId(void);

int IspMLoadGetSize(int nMloadId);

int IspMLoadConvertIDs(int nMloadShdEnumId);

void *IspMLoadConvertBuffAddr(int nMloadId, void *pMloadLayoutShd);

int IspMloadCombieSet(MLOAD_HANDLE handle, void *pMloadShd, MloadCmdqIf_t *pCmdqIF, u32 nMloadIdActType);

#endif
