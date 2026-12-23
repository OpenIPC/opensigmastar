#include <linux/io.h>
#include <linux/kernel.h>
#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "voltage_ctrl.h"
#include "../inc/mdrv_ipu_common.h"
#include "../pub/mdrv_ipu_datatype.h"
#include "../../hal/mercury6/inc/mhal_ipu.h"

#define IPU_RIU_PHYS_BASE     0x18000000
#define CHIPTOP_RIU_PHYS_BASE 0x1F000000
#define IPU_RIU_SIZE          0x800000

#define IPU_FIRMWARE_ADDR      0x20000000
#define IPU_FIRMWARE_CODE_SIZE 0x7D000
#define IPU_FIRMWARE_DATA_SIZE 0x70800
#define IPU_FIRMWARE_HEAP_SIZE 0x400000

#define IPU_CCIF_BASE          0x410000
#define IPU_CCIF_TXPKG         (IPU_CCIF_BASE + 0x18)
#define IPU_CCIF_TXWORD        (IPU_CCIF_BASE + 0x68)

#define IPU_CLK_HIGH_REG       0x206b84
#define IPU_CLK_MID_REG        0x206b81
#define IPU_CLK_LOW_REG        0x206b80

#define IPU_DEFAULT_FREQ_MHZ   900

#define IPU_HAL_VERSION        "T_0.4_210224"


int MDRV_IPU_GET_DLAPowerSts(void);
void MDRV_IPU_DLA_PowerOn(void);
void MDRV_IPU_DLA_PowerOff(void);
unsigned long MDRV_IPU_Get_CCIF_Ctrl(void);
unsigned long MDRV_IPU_Get_CCIF_TxPkg(void);
unsigned long MDRV_IPU_Get_CCIF_TxWord(void);
unsigned int MDRV_IPU_Get_FirmwareDataStart(void);
unsigned int MDRV_IPU_Get_FirmwareDataEnd(void);
unsigned int MDRV_IPU_Get_MappingOffset(void);
void MDRV_IPU_MappingIO(void);
void MDRV_IPU_UnmappingIO(void);
int MDRV_IPU_Init(MHAL_IPU_InitFirmware_t *pstFirmwareAttr);
int MDRV_IPU_Shutdown_RISCV_IPU(void);
void MDRV_IPU_Set_OPP_TB(MHAL_Freq_Vol_t *opp_tb, unsigned int len);
int MDRV_IPU_Get_Clk_Rate(void);
int MDRV_IPU_Scaling_Freq(unsigned int freq_mhz);
static inline int MDRV_IPU_Scaling_Freq_Safe(unsigned int freq_mhz, SCALING_IPU_FREQ_TYPE type);
int MDRV_IPU_ClkInit(void);
void MDRV_IPU_ClkDeinit(void);
int MDRV_IPU_clr_irq(void);
void MDRV_IPU_Get_Firmware_Info(MHAL_IPU_FirmwareSize_t *pstFirmwareSize);
void MDRV_IPU_Get_Full_Fw_Info(MHAL_IPU_InitFirmware_t *pstFwInfo, unsigned int *pu32RisvPCReg, unsigned int *pu32RisvLatestAddressReg);
void MDRV_IPU_Get_Hal_Ver(char *pStore, int len);

static unsigned int mapping_offset;
static MHAL_IPU_InitFirmware_t gstFwInfo;

unsigned long g_VirtRiuBaseIPU;
unsigned long g_VirtRiuBaseChipTop;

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

inline unsigned long MDRV_IPU_Get_CCIF_Base(void)
{
    return g_VirtRiuBaseIPU + IPU_CCIF_BASE;
}
EXPORT_SYMBOL(MDRV_IPU_Get_CCIF_Base);

unsigned long MDRV_IPU_Get_CCIF_Ctrl(void)
{
    return MDRV_IPU_Get_CCIF_Base();
}
EXPORT_SYMBOL(MDRV_IPU_Get_CCIF_Ctrl);

unsigned long MDRV_IPU_Get_CCIF_TxPkg(void)
{
    return g_VirtRiuBaseIPU + IPU_CCIF_TXPKG;
}
EXPORT_SYMBOL(MDRV_IPU_Get_CCIF_TxPkg);

unsigned long MDRV_IPU_Get_CCIF_TxWord(void)
{
    return g_VirtRiuBaseIPU + IPU_CCIF_TXWORD;
}
EXPORT_SYMBOL(MDRV_IPU_Get_CCIF_TxWord);

unsigned int MDRV_IPU_Get_FirmwareDataStart(void)
{
    return IPU_FIRMWARE_ADDR + IPU_FIRMWARE_CODE_SIZE;
}
EXPORT_SYMBOL(MDRV_IPU_Get_FirmwareDataStart);

unsigned int MDRV_IPU_Get_FirmwareDataEnd(void)
{
    return IPU_FIRMWARE_ADDR + IPU_FIRMWARE_CODE_SIZE + IPU_FIRMWARE_DATA_SIZE;
}
EXPORT_SYMBOL(MDRV_IPU_Get_FirmwareDataEnd);

unsigned int MDRV_IPU_Get_MappingOffset(void)
{
    return mapping_offset;
}
EXPORT_SYMBOL(MDRV_IPU_Get_MappingOffset);

void MDRV_IPU_MappingIO(void)
{
    if (g_VirtRiuBaseIPU)
        return;
    g_VirtRiuBaseIPU = (unsigned long)ioremap(IPU_RIU_PHYS_BASE, IPU_RIU_SIZE);
    g_VirtRiuBaseChipTop = (unsigned long)ioremap(CHIPTOP_RIU_PHYS_BASE, IPU_RIU_SIZE);
}
EXPORT_SYMBOL(MDRV_IPU_MappingIO);

void MDRV_IPU_UnmappingIO(void)
{
    if (!g_VirtRiuBaseIPU)
        return;
    iounmap((void *)g_VirtRiuBaseIPU);
    iounmap((void *)g_VirtRiuBaseChipTop);
    g_VirtRiuBaseIPU = 0;
    g_VirtRiuBaseChipTop = 0;
}

int MDRV_IPU_Init(MHAL_IPU_InitFirmware_t *pstFirmwareAttr)
{
    mapping_offset = pstFirmwareAttr->phyFirmware;
    pstFirmwareAttr->firmware_code_addr = IPU_FIRMWARE_ADDR;
    pstFirmwareAttr->firmware_code_size = IPU_FIRMWARE_CODE_SIZE;
    pstFirmwareAttr->firmware_data_addr = IPU_FIRMWARE_ADDR;
    pstFirmwareAttr->firmware_data_size = IPU_FIRMWARE_DATA_SIZE;
    memcpy(&gstFwInfo, pstFirmwareAttr, sizeof(MHAL_IPU_InitFirmware_t));

    MHAL_IPU_Init(pstFirmwareAttr);

    return 0;
}
EXPORT_SYMBOL(MDRV_IPU_Init);

int MDRV_IPU_Shutdown_RISCV_IPU(void)
{
    IPU_REG32(g_VirtRiuBaseIPU, 0x611020) = 2;
    while (!(IPU_REG32(g_VirtRiuBaseIPU, 0x611020) & 0x1))
        ;

    IPU_REG32(g_VirtRiuBaseIPU, 0x611120) = 2;
    while (!(IPU_REG32(g_VirtRiuBaseIPU, 0x611120) & 0x1))
        ;

    IPU_REG32(g_VirtRiuBaseIPU, 0x420008) = 0;
    IPU_REG8(g_VirtRiuBaseChipTop, 0x2a6000) = 0xFF;
    IPU_REG8(g_VirtRiuBaseChipTop, 0x207140) = 1;

    return 0;
}
EXPORT_SYMBOL(MDRV_IPU_Shutdown_RISCV_IPU);

static MI_IPU_FREQ_t ipu_freq_table[10] =
{
    { 0x2e, 0x14, 0x7b, 1200 },
    { 0x32, 0x44, 0xe3, 1100 },
    { 0x37, 0x4b, 0xc7, 1000 },
    { 0x3d, 0x70, 0xa4, 900 },
    { 0x45, 0x1e, 0xb8, 800 },
    { 0x4e, 0xfe, 0x8a, 700 },
    { 0x5c, 0x28, 0xf6, 600 },
    { 0x6e, 0x97, 0x8d, 500 },
    { 0x8a, 0x3d, 0x71, 400 },
    { 0xb8, 0x51, 0xeb, 300 },
};

static unsigned int ipu_cur_freq;
static CamOsMutex_t freq_scaling_mutex;
static MHAL_Freq_Vol_t *ipu_opp_tb;
static unsigned int ipu_opp_tb_len;

void MDRV_IPU_Set_OPP_TB(MHAL_Freq_Vol_t *opp_tb, unsigned int len)
{
    ipu_opp_tb = opp_tb;
    ipu_opp_tb_len = len;
}
EXPORT_SYMBOL(MDRV_IPU_Set_OPP_TB);

inline int MDRV_IPU_Show_Freq(char *buf)
{
    int n;
    int m;

    if (!ipu_opp_tb)
    {
        return sprintf(buf, "current ipu clock frequency: %uMHz\n", ipu_cur_freq);
    }

    n = sprintf(buf, "current ipu clock frequency: %uMHz\navailable frequency:\n", ipu_cur_freq);
    for (m = 0; m < ipu_opp_tb_len; m++)
    {
        n += sprintf(buf + n, "%uMHz\n", ipu_opp_tb[m].freq_mhz);
    }

    return n;
}
EXPORT_SYMBOL(MDRV_IPU_Show_Freq);

int MDRV_IPU_Get_Clk_Rate(void)
{
    int rate;
    unsigned char high;
    unsigned char mid;

    high = IPU_REG8(g_VirtRiuBaseChipTop, IPU_CLK_HIGH_REG);
    mid = IPU_REG8(g_VirtRiuBaseChipTop, IPU_CLK_MID_REG);
    for (rate = 0; rate < ARRAY_SIZE(ipu_freq_table); rate++)
    {
        if (ipu_freq_table[rate].high == high && ipu_freq_table[rate].mid == mid)
        {
            ipu_cur_freq = ipu_freq_table[rate].freq_mhz;
            return ipu_cur_freq;
        }
    }

    return -1;
}
EXPORT_SYMBOL(MDRV_IPU_Get_Clk_Rate);

int MDRV_IPU_Scaling_Freq(unsigned int freq_mhz)
{
    int index;
    int cur_voltage = 0;
    unsigned int req_voltage;

    if (!ipu_opp_tb)
    {
        CamOsPrintf("do not support scaling ipu frequency\n");
        return -1;
    }

    for (index = 0; index < ipu_opp_tb_len; index++)
    {
        if (ipu_opp_tb[index].freq_mhz == freq_mhz)
        {
            req_voltage = ipu_opp_tb[index].voltage_mv;
            break;
        }
    }

    if (index == ipu_opp_tb_len)
    {
        CamOsPrintf("do not support scaling to %uMHz\n", freq_mhz);
        return -1;
    }

    for (index = 0; index < ARRAY_SIZE(ipu_freq_table); index++)
    {
        if (ipu_freq_table[index].freq_mhz == freq_mhz)
        {
            break;
        }
    }

    if (index == ARRAY_SIZE(ipu_freq_table))
    {
        CamOsPrintf("do not support scaling to %uMHz, miss table\n", freq_mhz);
        return -1;
    }

    CamOsMutexLock(&freq_scaling_mutex);

    if (ipu_cur_freq == freq_mhz)
    {
        goto __end;
    }

    ipu_cur_freq = freq_mhz;

    if (get_core_voltage("cpu_power", &cur_voltage))
    {
        cur_voltage = 0;
    }

    IPU_REG8(g_VirtRiuBaseChipTop, IPU_CLK_HIGH_REG) = ipu_freq_table[index].high;
    IPU_REG8(g_VirtRiuBaseChipTop, IPU_CLK_MID_REG) = ipu_freq_table[index].mid;
    IPU_REG8(g_VirtRiuBaseChipTop, IPU_CLK_LOW_REG) = ipu_freq_table[index].low;

__end:
    CamOsMutexUnlock(&freq_scaling_mutex);

    return 0;
}
EXPORT_SYMBOL(MDRV_IPU_Scaling_Freq);

static inline int MDRV_IPU_Scaling_Freq_Safe(unsigned int freq_mhz, SCALING_IPU_FREQ_TYPE type)
{
    int index;
    int cur_voltage = 0;
    unsigned int req_voltage;
    unsigned int min_freq_mhz = 0xFFFFFFFF;
    unsigned int max_freq_mhz = 0;

    if (!ipu_opp_tb)
    {
        CamOsPrintf("do not support scaling ipu frequency\n");
        return -1;
    }

    for (index = 0; index < ipu_opp_tb_len; index++)
    {
        if (type == SCALE_2_MAX_FREQ)
        {
            if (max_freq_mhz < ipu_opp_tb[index].freq_mhz)
                max_freq_mhz = ipu_opp_tb[index].freq_mhz;
        }
        else
        {
            if (min_freq_mhz > ipu_opp_tb[index].freq_mhz)
                min_freq_mhz = ipu_opp_tb[index].freq_mhz;
        }

        if (ipu_opp_tb[index].freq_mhz == freq_mhz)
        {
            req_voltage = ipu_opp_tb[index].voltage_mv;
            break;
        }
    }

    if (index == ipu_opp_tb_len)
    {
        freq_mhz = (type == SCALE_2_MAX_FREQ) ? max_freq_mhz : min_freq_mhz;
    }

    for (index = 0; index < ARRAY_SIZE(ipu_freq_table); index++)
    {
        if (ipu_freq_table[index].freq_mhz == freq_mhz)
        {
            break;
        }
    }

    if (index == ARRAY_SIZE(ipu_freq_table))
    {
        CamOsPrintf("do not support scaling to %uMHz, miss table\n", freq_mhz);
        return -1;
    }

    CamOsMutexLock(&freq_scaling_mutex);

    if (freq_mhz == ipu_cur_freq)
    {
        goto __end;
    }

    ipu_cur_freq = freq_mhz;

    if (get_core_voltage("cpu_power", &cur_voltage))
    {
        cur_voltage = 0;
    }

    IPU_REG8(g_VirtRiuBaseChipTop, IPU_CLK_HIGH_REG) = ipu_freq_table[index].high;
    IPU_REG8(g_VirtRiuBaseChipTop, IPU_CLK_MID_REG) = ipu_freq_table[index].mid;
    IPU_REG8(g_VirtRiuBaseChipTop, IPU_CLK_LOW_REG) = ipu_freq_table[index].low;

__end:
    CamOsMutexUnlock(&freq_scaling_mutex);

    return 0;
}

int MDRV_IPU_ClkInit(void)
{
    CamOsMutexInit(&freq_scaling_mutex);
    return MDRV_IPU_Scaling_Freq_Safe(IPU_DEFAULT_FREQ_MHZ, SCALE_2_MAX_FREQ);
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

void MDRV_IPU_Get_Full_Fw_Info(MHAL_IPU_InitFirmware_t *pstFwInfo, unsigned int *pu32RisvPCReg, unsigned int *pu32RisvLatestAddressReg)
{
    memcpy(pstFwInfo, &gstFwInfo, sizeof(MHAL_IPU_InitFirmware_t));
    *pu32RisvPCReg = g_VirtRiuBaseIPU + 0x420054;
    *pu32RisvLatestAddressReg = g_VirtRiuBaseIPU + 0x420050;
}
EXPORT_SYMBOL(MDRV_IPU_Get_Full_Fw_Info);

void MDRV_IPU_Get_Hal_Ver(char *pStore, int len)
{
    strncpy(pStore, IPU_HAL_VERSION, len - 1);
}
EXPORT_SYMBOL(MDRV_IPU_Get_Hal_Ver);
