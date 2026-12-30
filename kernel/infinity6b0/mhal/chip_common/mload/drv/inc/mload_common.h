#ifndef _MHAL_CHIP_COMMON_MLOAD_DRV_INC_MLOAD_COMMON_H_
#define _MHAL_CHIP_COMMON_MLOAD_DRV_INC_MLOAD_COMMON_H_

#include "../../../common/hal_isp_cmdq_if.h"

typedef IspCmdqIf_t MloadCmdqIf_t;

typedef struct
{
    int (*alloc)(unsigned char *, unsigned int, long long unsigned int *);
    int (*free)(long long unsigned int);
    void *(*map)(long long unsigned int, unsigned int, unsigned char);
    void (*unmap)(void *);
    int (*flush_cache)(void *, unsigned int);
} MloadMemAllocator_t;

int MloadSetMemAllocator(MloadMemAllocator_t *ptMemAllocator);

void MloadFlushNonCache(void *pVir_addr, unsigned int u32Size);

void _MloadClearMemAllocator(void);

void MloadWarperInit(void);

void MloadWarperDeInit(void);

void *MloadMalloc(int size);

void MloadFree(void *pVir_addr);

void *MloadMallocNonCache(int size, int align, unsigned int *u32pRetPhyAddr);

void MloadFreeNonCache(int size, void *pVir_addr, unsigned int u32PhyAddr);

unsigned int MloadHalUtilPHY2MIUAddr(unsigned int phyaddr);

void MloadRegW(MloadCmdqIf_t *pCmqInterface_t, unsigned int uBank, unsigned int uOffset, short unsigned int uVal, short unsigned int Mask);

void MloadRegR(MloadCmdqIf_t *pCmqInterface_t, unsigned int uBank, unsigned int uOffset, short unsigned int *uValue);

unsigned int MloadPollRegBit(MloadCmdqIf_t *pCmqInterface_t, unsigned int uBank, unsigned int uOffset, short unsigned int uValue, short unsigned int Mask, unsigned int bPollEq);

void MloadDelayNs(MloadCmdqIf_t *pCmqInterface_t, unsigned int uTimeNs);

#endif
