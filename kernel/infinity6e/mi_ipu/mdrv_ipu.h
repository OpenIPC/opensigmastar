#ifndef _MDRV_IPU_H_
#define _MDRV_IPU_H_

#include "mdrv_ipu_datatype.h"


int MDRV_IPU_GET_DLAPowerSts(void);

void MDRV_IPU_DLA_PowerOn(void);

void MDRV_IPU_DLA_PowerOff(void);

long unsigned int MDRV_IPU_Get_CCIF_Base(void);

long unsigned int MDRV_IPU_Get_CCIF_Ctrl(void);

long unsigned int MDRV_IPU_Get_CCIF_TxPkg(void);

unsigned int MDRV_IPU_Get_MappingOffset(void);

unsigned int MDRV_IPU_Get_FirmwareDataStart(void);

unsigned int MDRV_IPU_Get_FirmwareDataEnd(void);

void MDRV_IPU_MappingIO(void);

int MDRV_IPU_Init(MHAL_IPU_InitFirmware_t *pstFirmwareAttr);

int MDRV_IPU_Shutdown_RISCV_IPU(void);

int MDRV_IPU_Show_Freq(char *buf);

int MDRV_IPU_Get_Clk_Rate(void);

int MDRV_IPU_Scaling_Freq(unsigned int freq_mhz);

int MDRV_IPU_ClkInit(void);

void MDRV_IPU_ClkDeinit(void);

int MDRV_IPU_clr_irq(void);

void MDRV_IPU_Get_Firmware_Info(MHAL_IPU_FirmwareSize_t *pstFirmwareSize);

void MDRV_IPU_Set_OPP_TB(MHAL_Freq_Vol_t *opp_tb, unsigned int len);

void MDRV_IPU_Get_Hal_Ver(char *pStore, int len);

#endif
