#include "../../../drv/inc/mdrv_ipu_common.h"
#include "../../../drv/pub/mdrv_ipu_datatype.h"
#include "cam_os_wrapper.h"
#include "../inc/mhal_ipu.h"

extern unsigned long g_VirtRiuBaseIPU;
extern unsigned long g_VirtRiuBaseChipTop;

static inline void _MHAL_IPU_clear_ipu_irq(int irq);
int MHAL_IPU_clear_dla_irq(void);
int MHAL_IPU_GET_DLAPowerSts(void);
void MHAL_IPU_DLA_PowerOn(void);
void MHAL_IPU_DLA_PowerOff(void);
void MHAL_IPU_Init(MHAL_IPU_InitFirmware_t *pstFirmwareAttr);

static const MI_IPU_IRQ_t gIPU_irq[16] = {
    {0, 0, 0x410014, 0x410010},
    {1, 0x42005C, 0x420060, 0x420058},
    {2, 0x420068, 0x42006C, 0x420064},
    {2, 0x420074, 0x420078, 0x420070},
    {3, 0x420080, 0x420084, 0x42007C},
    {3, 0x42008C, 0x420090, 0x420088},
    {3, 0x420098, 0x42009C, 0x420094},
    {3, 0x4200A4, 0x4200A8, 0x4200A0},
    {4, 0x4200B0, 0x4200B4, 0x4200AC},
    {6, 112, 108, 116},
    {7, 124, 120, 128},
    {8, 220, 216, 224},
    {9, 232, 228, 236},
    {9, 0x4200BC, 0x4200C0, 0x4200B8},
    {10, 244, 240, 248},
    {10, 0x4000A4, 0x4000A0, 0x4000A8},
};

static inline void _MHAL_IPU_clear_ipu_irq(int irq)
{
    int loop;
    int bit;

    for (loop = 0; loop < sizeof(gIPU_irq) / sizeof(gIPU_irq[0]); loop++)
    {
        if (gIPU_irq[loop].irq == irq)
        {
            for (bit = 0; bit < 32; bit++)
            {
                if (IPU_REG32(g_VirtRiuBaseIPU, gIPU_irq[loop].sts) & (1 << bit))
                {
                    IPU_REG32(g_VirtRiuBaseIPU, gIPU_irq[loop].clr) |= (1 << bit);
                }
            }
        }
    }
}

int MHAL_IPU_clear_dla_irq(void)
{
    int bit;

    if (IPU_REG16(g_VirtRiuBaseChipTop, 0x2a62cc) != 0x1000)
    {
        IPU_REG16(g_VirtRiuBaseChipTop, 0x2a62cc) = 0x1000;
    }

    if (IPU_REG32(g_VirtRiuBaseIPU, 0x420040))
    {
        for (bit = 0; bit < 32; bit++)
        {
            if (IPU_REG32(g_VirtRiuBaseIPU, 0x420040) & (1 << bit))
            {
                CamOsPrintf("dla irq comes from IPU_INT_IRQ_%d\n", bit);
                _MHAL_IPU_clear_ipu_irq(bit);
            }
        }
    }

    if (IPU_REG32(g_VirtRiuBaseChipTop, 0x2a609c) & 0x100)
    {
        IPU_REG32(g_VirtRiuBaseChipTop, 0x2a609c) |= 0x1;
        CamOsPrintf("dla rdff irq occurred!\n");
    }

    if (IPU_REG32(g_VirtRiuBaseChipTop, 0x2a609c) & 0x200)
    {
        IPU_REG32(g_VirtRiuBaseChipTop, 0x2a609c) |= 0x2;
        CamOsPrintf("dla datq irq occurred!\n");
    }

    return 0;
}

int MHAL_IPU_GET_DLAPowerSts(void)
{
    return (IPU_REG16(g_VirtRiuBaseChipTop, 0x203db0) & 0x7) >> 2;
}

void MHAL_IPU_DLA_PowerOn(void)
{
    IPU_REG16(g_VirtRiuBaseChipTop, 0x203db0) = 0x2;
    IPU_REG16(g_VirtRiuBaseChipTop, 0x203c7c) = 0x1;
    IPU_REG16(g_VirtRiuBaseChipTop, 0x226240) = 0x0;
    IPU_REG16(g_VirtRiuBaseChipTop, 0x203c7c) = 0x0;
    IPU_REG16(g_VirtRiuBaseChipTop, 0x203db0) = 0x0;
    IPU_REG16(g_VirtRiuBaseChipTop, 0x203c7c) = 0x100;

    while (!(IPU_REG16(g_VirtRiuBaseChipTop, 0x203db0) & 0x4))
        ;
}

void MHAL_IPU_DLA_PowerOff(void)
{
    IPU_REG16(g_VirtRiuBaseChipTop, 0x203c7c) = 0x0;
    IPU_REG16(g_VirtRiuBaseChipTop, 0x203db0) = 0x2;
    IPU_REG16(g_VirtRiuBaseChipTop, 0x203c7c) = 0x1;
    IPU_REG16(g_VirtRiuBaseChipTop, 0x226240) = 0x10;
    IPU_REG16(g_VirtRiuBaseChipTop, 0x203db0) = 0x3;
}

void MHAL_IPU_Init(MHAL_IPU_InitFirmware_t *pstFirmwareAttr)
{
    u32 uVar1;
    u32 uVar2;
    u32 uVar3;
    int iVar4;
    int iVar5;

    iVar5 = (int)pstFirmwareAttr->firmware_code_addr;
    uVar3 = pstFirmwareAttr->firmware_code_size;
    uVar2 = (u32)pstFirmwareAttr->phyFirmware;
    iVar4 = uVar3 + (int)pstFirmwareAttr->firmware_data_addr;
    uVar1 = pstFirmwareAttr->firmware_data_size;
    *(volatile u16 *)(g_VirtRiuBaseChipTop + 0x2a62cc) = 0x1000;
    *(volatile u16 *)(g_VirtRiuBaseChipTop + 0x2079b4) = 0x10;
    *(volatile u16 *)(g_VirtRiuBaseChipTop + 0x206b88) = 1;
    *(volatile u16 *)(g_VirtRiuBaseChipTop + 0x206a44) = 0x80;
    CamOsUsSleep(1000);
    *(volatile u16 *)(g_VirtRiuBaseChipTop + 0x2070c4) = 0x800;
    *(volatile u16 *)(g_VirtRiuBaseChipTop + 0x207140) = 0;
    *(volatile u16 *)(g_VirtRiuBaseChipTop + 0x2a6280) = 0x80;
    *(volatile u16 *)(g_VirtRiuBaseChipTop + 0x2a6280) = 0;
    *(volatile u16 *)(g_VirtRiuBaseChipTop + 0x2a62dc) = 0x8004;
    *(volatile u16 *)(g_VirtRiuBaseChipTop + 0x2a62e0) = 1;
    *(volatile u32 *)(g_VirtRiuBaseIPU + 0x420008) = 0xff;
    *(volatile int *)(g_VirtRiuBaseIPU + 0x624104) = iVar5;
    *(volatile u32 *)(g_VirtRiuBaseIPU + 0x624108) = uVar3 + iVar5;
    *(volatile u32 *)(g_VirtRiuBaseIPU + 0x62410c) = uVar2;
    *(volatile u32 *)(g_VirtRiuBaseIPU + 0x624100) = 1;
    *(volatile int *)(g_VirtRiuBaseIPU + 0x624114) = iVar4;
    *(volatile u32 *)(g_VirtRiuBaseIPU + 0x624118) = iVar4 + uVar1;
    *(volatile u32 *)(g_VirtRiuBaseIPU + 0x62411c) = uVar2;
    *(volatile u32 *)(g_VirtRiuBaseIPU + 0x624110) = 1;
    *(volatile int *)(g_VirtRiuBaseIPU + 0x420044) = iVar5;
    *(volatile int *)(g_VirtRiuBaseIPU + 0x4200c4) = (int)pstFirmwareAttr->firmware_heap_start + (int)pstFirmwareAttr->firmware_data_addr;
    *(volatile int *)(g_VirtRiuBaseIPU + 0x4200c8) = (int)pstFirmwareAttr->firmware_heap_end + (int)pstFirmwareAttr->firmware_data_addr;
    *(volatile u32 *)(g_VirtRiuBaseIPU + 0x42004c) = 1;
}
