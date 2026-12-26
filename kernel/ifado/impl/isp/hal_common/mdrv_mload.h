#ifndef _IMPL_ISP_HAL_COMMON_MDRV_MLOAD_H_
#define _IMPL_ISP_HAL_COMMON_MDRV_MLOAD_H_

#include "cam_os_wrapper.h"
#include "mload_common.h"

#define MLOAD_MAX_HANDLE 32

typedef void *MLOAD_HANDLE;

MLOAD_HANDLE IspMLoadInit(u32 nDevId);

int IspMLoadDeInit(MLOAD_HANDLE handle);

void IspMLoadReleaseModule(void);

int IspMLoadNextFrame(MLOAD_HANDLE handle);

int IspMLoadFreeFrame(MLOAD_HANDLE handle, int iToFreeFrameIndex);

int IspMLoadSetMemAllocator(MloadMemAllocator_t *ptMemAllocator);

int IspMloadCombieSet(MLOAD_HANDLE handle, void *pMloadShd, MloadCmdqIf_t *pCmdqIF, u32 nMloadIdActType);

const u16 *IspMLoadTableGet(MLOAD_HANDLE handle, int id);
int IspMLoadGetWdrSize(void);
void *IspMLoadConvertBuffAddr(int nMloadId, void *pMloadLayoutShd);

extern MLOAD_HANDLE g_tBakMloadHandle[MLOAD_MAX_HANDLE];

#endif
