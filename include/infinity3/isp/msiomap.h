#ifndef _MSIOMAP_H_
#define _MSIOMAP_H_

#include "mdrv_msys_io_st.h"

typedef struct
{
    MSYS_DMEM_INFO meminfo;
    unsigned int pPhyAddr;
    unsigned int pVirAddr;
} DMA_MEM_INFO;

typedef struct
{
    MSYS_DMEM_INFO meminfo;
    unsigned int pPhyAddr;
    unsigned int pVirAddr;
} CalibMemIfo;

typedef struct
{
    unsigned long l_addr;
    unsigned long h_addr;
} *PADDR64;

typedef enum
{
    RIUBASE_ISP_0 = 0,
    RIUBASE_ISP_1 = 1,
    RIUBASE_ISP_2 = 2,
    RIUBASE_ISP_3 = 3,
    RIUBASE_ISP_4 = 4,
    RIUBASE_ISP_5 = 5,
    RIUBASE_ISP_6 = 6,
    RIUBASE_ISP_7 = 7,
    RIUBASE_ISP_8 = 8,
    RIUBASE_ISP_9 = 9,
    RIUBASE_CHIPTOP = 10,
    RIUBASE_CLKGEN = 11,
    RIUBASE_PADTOP = 12,
    RIUBASE_CSI_MAC = 13,
    RIUBASE_DPHY_CSI_ANA = 14,
    RIUBASE_DPHY_CSI_DIG = 15,
    RIUBASE_DPHY_EFUSE = 16,
    MIOMAP_END = 17,
} mem_bank_index;

typedef struct
{
    mem_bank_index bank;
    unsigned int bank_offset;
} bank_offset_t;

void *MsIoMapGetRiuBase(mem_bank_index mem_bank);
int MsIoMapExit(void);
int MsIoMapInit(void);
unsigned int MsInitPhyVirBuffer(DMA_MEM_INFO *);
unsigned int MsFreePhyVirBuffer(DMA_MEM_INFO *);

#endif
