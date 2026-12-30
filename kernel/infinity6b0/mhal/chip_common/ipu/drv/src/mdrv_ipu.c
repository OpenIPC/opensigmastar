#include <linux/delay.h>
#include <linux/io.h>
#include <linux/kernel.h>
#include "cam_os_wrapper.h"
#include "../inc/mdrv_ipu_common.h"
#include "../pub/mdrv_ipu_datatype.h"
#include "../../hal/common/inc/mhal_ipu.h"
#include "voltage_ctrl.h"

#define IPU_RIU_PHYS_BASE     0x18000000
#define CHIPTOP_RIU_PHYS_BASE 0x1F000000
#define IPU_RIU_SIZE          0x800000

#define IPU_FIRMWARE_ADDR      0x20000000
#define IPU_FIRMWARE_CODE_SIZE 0xAF000
#define IPU_FIRMWARE_DATA_SIZE 0xB4400
#define IPU_FIRMWARE_HEAP_SIZE 0x400000
#define IPU_FIRMWARE_DATA_ADDR 0xA0000000

#define IPU_CCIF_BASE          0x410000
#define IPU_CCIF_TXPKG         (IPU_CCIF_BASE + 0x18)
#define IPU_CCIF_TXWORD        (IPU_CCIF_BASE + 0x68)

#define IPU_CLK_HIGH_REG       0x206b84
#define IPU_CLK_MID_REG        0x206b81
#define IPU_CLK_LOW_REG        0x206b80

#define IPU_DEFAULT_FREQ_MHZ   800
#define IPU_HAL_VERSION        "P_1.0.1_210525"

int MDRV_IPU_GET_DLAPowerSts(void);
void MDRV_IPU_DLA_PowerOn(void);
void MDRV_IPU_DLA_PowerOff(void);
long unsigned int MDRV_IPU_Get_CCIF_Base(void);
long unsigned int MDRV_IPU_Get_CCIF_Ctrl(void);
long unsigned int MDRV_IPU_Get_CCIF_TxPkg(void);
long unsigned int MDRV_IPU_Get_CCIF_TxWord(void);
unsigned int MDRV_IPU_Get_FirmwareDataStart(void);
unsigned int MDRV_IPU_Get_FirmwareDataEnd(void);
unsigned int MDRV_IPU_Get_MappingOffset(void);
void MDRV_IPU_MappingIO(void);
int MDRV_IPU_Init(MHAL_IPU_InitFirmware_t *pstFirmwareAttr);
int MDRV_IPU_Shutdown_RISCV_IPU(void);
int MDRV_IPU_Show_Freq(char *buf);
int MDRV_IPU_Get_Clk_Rate(void);
int MDRV_IPU_Scaling_Freq(unsigned int freq_index);
int MDRV_IPU_ClkInit(void);
void MDRV_IPU_ClkDeinit(void);
int MDRV_IPU_clr_irq(void);
void MDRV_IPU_Get_Firmware_Info(MHAL_IPU_FirmwareSize_t *pstFirmwareSize);

static const MI_IPU_FREQ_t ipu_freq[8] = {
    {61, 112, 164, 900},
    {69, 30, 184, 800},
    {92, 40, 246, 600},
    {110, 151, 141, 500},
    {138, 61, 113, 400},
    {55, 75, 199, 1000},
    {50, 68, 227, 1100},
    {46, 20, 123, 1200},
};

static unsigned int ipu_clk_rate;

static unsigned int mapping_offset;

long unsigned int g_VirtRiuBaseIPU;
long unsigned int g_VirtRiuBaseChipTop;

int MDRV_IPU_GET_DLAPowerSts(void)
{
    return MHAL_IPU_GET_DLAPowerSts();
}
EXPORT_SYMBOL(MDRV_IPU_GET_DLAPowerSts);

void MDRV_IPU_DLA_PowerOn(void)
{
    MHAL_IPU_DLA_PowerOn();
}
EXPORT_SYMBOL(MDRV_IPU_DLA_PowerOn);

void MDRV_IPU_DLA_PowerOff(void)
{
    MHAL_IPU_DLA_PowerOff();
}
EXPORT_SYMBOL(MDRV_IPU_DLA_PowerOff);

long unsigned int MDRV_IPU_Get_CCIF_Base(void)
{
    return g_VirtRiuBaseIPU + IPU_CCIF_BASE;
}
EXPORT_SYMBOL(MDRV_IPU_Get_CCIF_Base);

long unsigned int MDRV_IPU_Get_CCIF_Ctrl(void)
{
    return MDRV_IPU_Get_CCIF_Base();
}
EXPORT_SYMBOL(MDRV_IPU_Get_CCIF_Ctrl);

long unsigned int MDRV_IPU_Get_CCIF_TxPkg(void)
{
    return g_VirtRiuBaseIPU + IPU_CCIF_TXPKG;
}
EXPORT_SYMBOL(MDRV_IPU_Get_CCIF_TxPkg);

long unsigned int MDRV_IPU_Get_CCIF_TxWord(void)
{
    return g_VirtRiuBaseIPU + IPU_CCIF_TXWORD;
}
EXPORT_SYMBOL(MDRV_IPU_Get_CCIF_TxWord);

unsigned int MDRV_IPU_Get_FirmwareDataStart(void)
{
    return IPU_FIRMWARE_DATA_ADDR + IPU_FIRMWARE_CODE_SIZE;
}
EXPORT_SYMBOL(MDRV_IPU_Get_FirmwareDataStart);

unsigned int MDRV_IPU_Get_FirmwareDataEnd(void)
{
    return IPU_FIRMWARE_DATA_ADDR + IPU_FIRMWARE_CODE_SIZE + IPU_FIRMWARE_DATA_SIZE;
}
EXPORT_SYMBOL(MDRV_IPU_Get_FirmwareDataEnd);

unsigned int MDRV_IPU_Get_MappingOffset(void)
{
    return mapping_offset;
}
EXPORT_SYMBOL(MDRV_IPU_Get_MappingOffset);

void MDRV_IPU_MappingIO(void)
{
    g_VirtRiuBaseIPU = (unsigned long)ioremap(IPU_RIU_PHYS_BASE, IPU_RIU_SIZE);
    g_VirtRiuBaseChipTop = (unsigned long)ioremap(CHIPTOP_RIU_PHYS_BASE, IPU_RIU_SIZE);
}
EXPORT_SYMBOL(MDRV_IPU_MappingIO);

int MDRV_IPU_Init(MHAL_IPU_InitFirmware_t *pstFirmwareAttr)
{
    mapping_offset = pstFirmwareAttr->phyFirmware;
    pstFirmwareAttr->firmware_code_addr = IPU_FIRMWARE_ADDR;
    pstFirmwareAttr->firmware_code_size = IPU_FIRMWARE_CODE_SIZE;
    pstFirmwareAttr->firmware_data_addr = IPU_FIRMWARE_DATA_ADDR;
    pstFirmwareAttr->firmware_data_size = IPU_FIRMWARE_DATA_SIZE;

    MHAL_IPU_Init(pstFirmwareAttr);

    return 0;
}
EXPORT_SYMBOL(MDRV_IPU_Init);

int MDRV_IPU_Shutdown_RISCV_IPU(void)
{
    IPU_REG32(g_VirtRiuBaseIPU, 0x621020) = 2;
    while (!(IPU_REG32(g_VirtRiuBaseIPU, 0x621020) & 0x1))
        ;

    IPU_REG32(g_VirtRiuBaseIPU, 0x621120) = 2;
    while (!(IPU_REG32(g_VirtRiuBaseIPU, 0x621120) & 0x1))
        ;

    IPU_REG32(g_VirtRiuBaseIPU, 0x420008) = 0;
    IPU_REG8(g_VirtRiuBaseChipTop, 0x2a6280) = 0xFF;
    IPU_REG8(g_VirtRiuBaseChipTop, 0x207140) = 1;

    return 0;
}
EXPORT_SYMBOL(MDRV_IPU_Shutdown_RISCV_IPU);

static CamOsMutex_t freq_scaling_mutex;

int MDRV_IPU_Show_Freq(char *buf)
{
    int iVar1;
    int iVar2;
    int iVar3;

    iVar1 = sprintf(buf,"current ipu clock frequency: %huMHz\navailable frequency:\n", (u32)ipu_freq[ipu_clk_rate].freq);
    iVar2 = 0;
    do
    {
        iVar3 = iVar2 + 1;
        iVar2 = sprintf(buf + iVar1,"%d - %huMHz\n",iVar2,(u32)ipu_freq[iVar2].freq);
        iVar1 = iVar1 + iVar2;
        iVar2 = iVar3;
    } while (iVar3 != 8);
    return iVar1;
}
EXPORT_SYMBOL(MDRV_IPU_Show_Freq);

int MDRV_IPU_Get_Clk_Rate(void)
{
    u32 uVar1;

    uVar1 = 0;
    while( true )
    {
        if (uVar1 == 8)
        {
            return -1;
        }
        if ((ipu_freq[uVar1].high == *(volatile u8 *)(g_VirtRiuBaseChipTop + 0x206b84)) && (ipu_freq[uVar1].mid == *(volatile u8 *)(g_VirtRiuBaseChipTop + 0x206b81))) break;
        uVar1 = uVar1 + 1;
    }
    ipu_clk_rate = uVar1;
    return uVar1;
}
EXPORT_SYMBOL(MDRV_IPU_Get_Clk_Rate);

int MDRV_IPU_Scaling_Freq(unsigned int freq_index)
{
    if (freq_index < 8)
    {
        CamOsMutexLock(&freq_scaling_mutex);
        if (freq_index != ipu_clk_rate)
        {
            ipu_clk_rate = freq_index;
            *(volatile u8 *)(g_VirtRiuBaseChipTop + 0x206b84) = ipu_freq[freq_index].high;
            *(volatile u8 *)(g_VirtRiuBaseChipTop + 0x206b81) = ipu_freq[freq_index].mid;
            *(volatile u8 *)(g_VirtRiuBaseChipTop + 0x206b80) = ipu_freq[freq_index].low;
        }
        CamOsMutexUnlock(&freq_scaling_mutex);
        return 0;
    }
    return -1;
}
EXPORT_SYMBOL(MDRV_IPU_Scaling_Freq);

int MDRV_IPU_ClkInit(void)
{
    int iVar1;

    CamOsMutexInit(&freq_scaling_mutex);
    iVar1 = MDRV_IPU_Get_Clk_Rate();
    return iVar1;
}
EXPORT_SYMBOL(MDRV_IPU_ClkInit);

void MDRV_IPU_ClkDeinit(void)
{
    CamOsMutexDestroy(&freq_scaling_mutex);
}
EXPORT_SYMBOL(MDRV_IPU_ClkDeinit);

int MDRV_IPU_clr_irq(void)
{
    return MHAL_IPU_clear_dla_irq();
}
EXPORT_SYMBOL(MDRV_IPU_clr_irq);

void MDRV_IPU_Get_Firmware_Info(MHAL_IPU_FirmwareSize_t *pstFirmwareSize)
{
    pstFirmwareSize->codeSize = IPU_FIRMWARE_CODE_SIZE;
    pstFirmwareSize->dataSize = IPU_FIRMWARE_DATA_SIZE;
    pstFirmwareSize->heapSize = IPU_FIRMWARE_HEAP_SIZE;
}
EXPORT_SYMBOL(MDRV_IPU_Get_Firmware_Info);

