#ifndef _MHAL_CHIP_COMMON_MLOAD_DRV_INC_MLOAD_COMMON_H_
#define _MHAL_CHIP_COMMON_MLOAD_DRV_INC_MLOAD_COMMON_H_

#include "../../../common/hal_isp_cmdq_if.h"
#include "cam_os_wrapper.h"
#include "ms_platform.h"
#include <linux/types.h>

typedef IspCmdqIf_t MloadCmdqIf_t;

typedef struct
{
    s32 (*alloc)(u32, u8 *, u32, u64 *);
    s32 (*free)(u32, u64);
    void *(*map)(u64, u32, u8);
    void (*unmap)(void *);
    s32 (*flush_cache)(void *, u32);
} MloadMemAllocator_t;

int MloadSetMemAllocator(MloadMemAllocator_t *ptMemAllocator);

void MloadFlushNonCache(void *pVirAddr, u32 u32Size);

void MloadClearMemAllocator(void);

void MloadWarperInit(void);

void MloadWarperDeInit(void);

void *MloadMalloc(int size);

void MloadFree(void *pVirAddr);

void *MloadMallocNonCache(u32 nDevId, int size, int align, ss_miu_addr_t *u32pRetPhyAddr);

void MloadFreeNonCache(u32 nDevId, int size, void *pVirAddr, ss_miu_addr_t u32PhyAddr);

ss_miu_addr_t MloadHalUtilPHY2MIUAddr(ss_miu_addr_t phyaddr);

void MloadRegW(u32 nDevId, MloadCmdqIf_t *pCmqInterface_t, u32 uBank, u32 uOffset, u16 uVal, u16 Mask);

void MloadRegR(u32 nDevId, MloadCmdqIf_t *pCmqInterface_t, u32 uBank, u32 uOffset, u16 *uValue);

u32 MloadPollRegBit(u32 nDevId, MloadCmdqIf_t *pCmqInterface_t, u32 uBank, u32 uOffset, u16 uValue, u16 Mask, u32 bPollEq);

void MloadDelayNs(u32 nDevId, MloadCmdqIf_t *pCmqInterface_t, u32 uTimeNs);

#endif
