#ifndef _MDRV_IPU_H_
#define _MDRV_IPU_H_

struct MHAL_IPU_FirmwareSize_s
{
    unsigned int codeSize;
    unsigned int dataSize;
    unsigned int heapSize;
};

typedef struct MHAL_IPU_FirmwareSize_s MHAL_IPU_FirmwareSize_t;

struct MHAL_IPU_InitFirmware_s
{
    unsigned long long phyFirmware;
    unsigned long long firmware_heap_start;
    unsigned long long firmware_heap_end;
    unsigned long long firmware_code_addr;
    unsigned long long firmware_data_addr;
    unsigned int firmware_code_size;
    unsigned int firmware_data_size;
};

typedef struct MHAL_IPU_InitFirmware_s MHAL_IPU_InitFirmware_t;

struct MHAL_Freq_Vol_s
{
    unsigned int freq_mhz;
    unsigned int voltage_mv;
};

typedef struct MHAL_Freq_Vol_s MHAL_Freq_Vol_t;

int MDRV_IPU_GET_DLAPowerSts(void);

void MDRV_IPU_DLA_PowerOn(void);

void MDRV_IPU_DLA_PowerOff(void);

unsigned long MDRV_IPU_Get_CCIF_Base(void);

unsigned long MDRV_IPU_Get_CCIF_Ctrl(void);

unsigned long MDRV_IPU_Get_CCIF_TxPkg(void);

unsigned int MDRV_IPU_Get_FirmwareDataStart(void);

unsigned int MDRV_IPU_Get_FirmwareDataEnd(void);

unsigned int MDRV_IPU_Get_MappingOffset(void);

void MDRV_IPU_MappingIO(void);

int MDRV_IPU_Init(MHAL_IPU_InitFirmware_t *pstFirmwareAttr);

int MDRV_IPU_Shutdown_RISCV_IPU(void);

void MDRV_IPU_Set_OPP_TB(MHAL_Freq_Vol_t *opp_tb, unsigned int len);

int MDRV_IPU_Show_Freq(char *buf);

int MDRV_IPU_Get_Clk_Rate(void);

int MDRV_IPU_Scaling_Freq(unsigned int freq_mhz);

int MDRV_IPU_ClkInit(void);

void MDRV_IPU_ClkDeinit(void);

int MDRV_IPU_clr_irq(void);

void MDRV_IPU_Get_Firmware_Info(MHAL_IPU_FirmwareSize_t *pstFirmwareSize);

void MDRV_IPU_Get_Full_Fw_Info(MHAL_IPU_InitFirmware_t *pstFwInfo, unsigned int *pu32RisvPCReg, unsigned int *pu32RisvLatestAddressReg);

void MDRV_IPU_Get_Hal_Ver(char *pStore, int len);

#endif
