#include "cam_os_wrapper.h"
#include "../../../drv/inc/mdrv_ipu_common.h"
#include "../../../drv/pub/mdrv_ipu_datatype.h"
#include "../inc/mhal_ipu.h"

static inline void _MHAL_IPU_clear_ipu_irq(int irq);

static MI_IPU_IRQ_t gIPU_irq[16] =
{
    { 0, 0x00000000, 0x00410014, 0x00410010 },
    { 1, 0x0042005c, 0x00420060, 0x00420058 },
    { 2, 0x00420068, 0x0042006c, 0x00420064 },
    { 2, 0x00420074, 0x00420078, 0x00420070 },
    { 3, 0x00420080, 0x00420084, 0x0042007c },
    { 3, 0x0042008c, 0x00420090, 0x00420088 },
    { 3, 0x00420098, 0x0042009c, 0x00420094 },
    { 3, 0x004200a4, 0x004200a8, 0x004200a0 },
    { 4, 0x004200b0, 0x004200b4, 0x004200ac },
    { 6, 0x00000070, 0x0000006c, 0x00000074 },
    { 7, 0x0000007c, 0x00000078, 0x00000080 },
    { 8, 0x000000dc, 0x000000d8, 0x000000e0 },
    { 9, 0x000000e8, 0x000000e4, 0x000000ec },
    { 9, 0x004200bc, 0x004200c0, 0x004200b8 },
    { 10, 0x000000f4, 0x000000f0, 0x000000f8 },
    { 10, 0x0040001c, 0x00400018, 0x00400020 },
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

    if (IPU_REG16(g_VirtRiuBaseChipTop, 0x2a604c) != 0x1000)
    {
        IPU_REG16(g_VirtRiuBaseChipTop, 0x2a604c) = 0x1000;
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

    return 0;
}

int MHAL_IPU_GET_DLAPowerSts(void)
{
    unsigned short sts;

    sts = IPU_REG16(g_VirtRiuBaseChipTop, 0x203db0);

    return (sts == 0);
}

void MHAL_IPU_DLA_PowerOn(void)
{
    IPU_REG16(g_VirtRiuBaseChipTop, 0x203db0) = 0;
}

void MHAL_IPU_DLA_PowerOff(void)
{
    IPU_REG16(g_VirtRiuBaseChipTop, 0x203db0) = 1;
}

void MHAL_IPU_Init(MHAL_IPU_InitFirmware_t *pstFirmwareAttr)
{
    unsigned long long phyAddr;
    unsigned long long code_addr;
    unsigned long long code_end;
    unsigned long long data_addr;
    unsigned long long data_end;

    code_addr = pstFirmwareAttr->firmware_code_addr;
    code_end = code_addr + pstFirmwareAttr->firmware_code_size;
    data_addr = pstFirmwareAttr->firmware_data_addr + pstFirmwareAttr->firmware_code_size;
    data_end = data_addr + pstFirmwareAttr->firmware_data_size;

    phyAddr = pstFirmwareAttr->phyFirmware;

    IPU_REG16(g_VirtRiuBaseChipTop, 0x203c7c) = 0x100;

    CamOsMsSleep(1);

    IPU_REG8(g_VirtRiuBaseChipTop, 0x2a605c) &= 0xF0;

    IPU_REG16(g_VirtRiuBaseChipTop, 0x2a604c) = 0x1000;

    IPU_REG16(g_VirtRiuBaseChipTop, 0x206b88) = 1;
    IPU_REG16(g_VirtRiuBaseChipTop, 0x206a44) = 0x80;

    IPU_REG16(g_VirtRiuBaseChipTop, 0x207140) = 0;

    IPU_REG8(g_VirtRiuBaseChipTop, 0x2a6000) = 0;

    IPU_REG16(g_VirtRiuBaseChipTop, 0x2a6084) = 0xFFFF;
    IPU_REG8(g_VirtRiuBaseChipTop, 0x2a60a0) = 0x10;

    IPU_REG8(g_VirtRiuBaseIPU, 0x420008) = 0xFF;

    IPU_REG32(g_VirtRiuBaseIPU, 0x188) = 0xFFFFFFFF;
    IPU_REG32(g_VirtRiuBaseIPU, 0x18c) = 0x155400;

    IPU_REG32(g_VirtRiuBaseIPU, 0x46005c) = 0x55555;

    IPU_REG16(g_VirtRiuBaseIPU, 0x460060) = 2;

    IPU_REG32(g_VirtRiuBaseIPU, 0x614104) = code_addr;
    IPU_REG32(g_VirtRiuBaseIPU, 0x614108) = code_end - 1;
    IPU_REG32(g_VirtRiuBaseIPU, 0x61410c) = phyAddr;
    IPU_REG32(g_VirtRiuBaseIPU, 0x614100) = 1;

    IPU_REG32(g_VirtRiuBaseIPU, 0x614114) = data_addr;
    IPU_REG32(g_VirtRiuBaseIPU, 0x614118) = data_end - 1;
    IPU_REG32(g_VirtRiuBaseIPU, 0x61411c) = phyAddr;
    IPU_REG32(g_VirtRiuBaseIPU, 0x614110) = 1;

    IPU_REG32(g_VirtRiuBaseIPU, 0x420044) = code_addr;

    IPU_REG32(g_VirtRiuBaseIPU, 0x4200c4) = pstFirmwareAttr->firmware_heap_start + pstFirmwareAttr->firmware_data_addr;
    IPU_REG32(g_VirtRiuBaseIPU, 0x4200c8) = pstFirmwareAttr->firmware_heap_end + pstFirmwareAttr->firmware_data_addr;

    IPU_REG32(g_VirtRiuBaseIPU, 0x42004c) = 1;
}
