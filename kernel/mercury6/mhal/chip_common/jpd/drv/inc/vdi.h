#ifndef _CHIP_COMMON_JPD_DRV_INC_VDI_H_
#define _CHIP_COMMON_JPD_DRV_INC_VDI_H_

#include "../../../../include/common/mhal_common.h"
#include "../../hal/common/inc/MsCommon.h"
#include <linux/types.h>

typedef struct
{
    MS_S32 (*AllocMma)(void *, MS_U8 *, MS_U8 *, MS_U32, MS_PHY *);
    MS_S32 (*FreeMma)(void *, MS_PHY);
    void *(*Map)(MS_PHY, MS_U32, MS_U8);
    void (*Unmap)(void *);
    MS_S32 (*Flush)(void *, MS_U32);
} JPDMMACB;

typedef struct
{
    unsigned char *pu8MMAHeapName;
    JPDMMACB JpdMMACB;
} JPD_MMA_info_t;

struct Jpd_AddrBuffer_s
{
    unsigned int size;
    long unsigned int phys_addr;
    long unsigned int base;
    long unsigned int virt_addr;
};

typedef struct Jpd_AddrBuffer_s Jpd_AddrBuffer_t;

JPD_MMA_info_t *get_Allocate_info(long unsigned int coreIdx);

int Allocate_MMA_alloc(void *pmhalHandle, Jpd_AddrBuffer_t *pDevBuf, MS_U8 *pMmaHeapName, char *name, bool bNeedVmap);

void Allocate_MMA_free(void *pmhalHandle, Jpd_AddrBuffer_t *pDevBuf);

MS_U64 map_phys_addr_to_virt_base(void *pmhalHandle, MS_U64 phys_addr, MS_U32 size);

void ummap_virt_base(long unsigned int virt_addr);

#endif
