#ifndef _CHIP_COMMON_VPE_HAL_MERCURY6_SCL_INC_HAL_UTILITY_H_
#define _CHIP_COMMON_VPE_HAL_MERCURY6_SCL_INC_HAL_UTILITY_H_

#include "hal_scl_st.h"

typedef enum
{
    EN_REG_SC_TOP_BASE = 0,
    EN_REG_SC_TOP1_BASE = 1,
    EN_REG_SC_RDMA0_BASE = 2,
    EN_REG_SC_RDMA1_BASE = 3,
    EN_REG_SCL0_BASE = 4,
    EN_REG_SCL1_BASE = 5,
    EN_REG_SCL2_BASE = 6,
    EN_REG_SCL3_BASE = 7,
    EN_REG_SCL4_BASE = 8,
    EN_REG_SCL5_BASE = 9,
    EN_REG_SCL_HVSP0_BASE = 10,
    EN_REG_SCL_HVSP1_BASE = 11,
    EN_REG_SCL_HVSP2_BASE = 12,
    EN_REG_SCL_HVSP3_BASE = 13,
    EN_REG_SCL_HVSP4_BASE = 14,
    EN_REG_SCL_HVSP5_BASE = 15,
    EN_REG_SCL_WDMA0_BASE = 16,
    EN_REG_SCL_WDMA1_BASE = 17,
    EN_REG_SCL_WDMA2_BASE = 18,
    EN_REG_SCL_WDMA3_BASE = 19,
    EN_REG_SCL_WDMA4_BASE = 20,
    EN_REG_SCL_WDMA5_BASE = 21,
    EN_REG_SCL_ROT_BASE = 22,
    EN_REG_NUM_CONFIG = 23,
    EN_REG_CMDQ0_BASE = 24,
} EN_REG_CONFIG_TYPE;

typedef enum
{
    E_HAL_SCL_WRITE_REG_MODE_INQUIRE_BUF = 0,
    E_HAL_SCL_WRITE_REG_MODE_DIRECT_CMDQ_BUF = 1,
    E_HAL_SCL_WRITE_REG_MODE_DIRECT_RIU = 2,
    E_HAL_SCL_WRITE_REG_MODE_NUM = 3,
} HalSclWriteRegModeType_e;

typedef struct
{
    unsigned int u32Addr;
    short unsigned int u16Data;
    short unsigned int u16Mask;
} HalUtilityCmdReg_t;

typedef struct
{
    HalUtilityCmdReg_t stCmd;
    EN_REG_CONFIG_TYPE enType;
    unsigned int u32TypeMax;
    unsigned char bSet;
    void *pCtx;
} HalUtilityInquire_t;

unsigned char HalUtilityInit(int s32Mutex);

unsigned char HalUtilityDeInit(void);

void HalUtilityW2BYTEMSKByType(unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pvCtxIn, HalSclWriteRegModeType_e enType);

unsigned char HalUtilitySetDefaultSramTblBuffer(HalSclCtxCMDBufType_e entype, void *pvDefaultRegBuffer, unsigned int *pu32DefaultTblCnt);

unsigned char HalUtilitySetDefaultBuffer(void *pvDefaultInquireBuffer, unsigned int *pu32DefaultTblCnt);

void HalUtilityW4BYTEDirectCmdq(void *pvCtxIn, unsigned int u32Reg, unsigned int u32Val);

void HalUtilityFilpRegFire(void *pvCtxIn);

void HalUtilityDumpInquireBuf(void *pvCtxIn);

short unsigned int HalUtilityR2BYTEMaskDirect(unsigned int u32Reg, short unsigned int u16Mask);

short unsigned int HalUtilityR2BYTEDirect(unsigned int u32Reg);

unsigned int HalUtilityR4BYTEDirect(unsigned int u32Reg);

void HalUtilityW2BYTE(unsigned int u32Reg, short unsigned int u16Val, void *pvCtxIn);

void HalUtilityW2BYTEDirect(unsigned int u32Reg, short unsigned int u16Val, void *pCtx);

void HalUtilityW2BYTEMSK(unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pvCtxIn);

void HalUtilityW2BYTEMSKDirect(unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask);

void HalUtilityW2BYTETbl(unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pvCtxIn, HalSclCtxCMDBufType_e enType);

void HalUtilityW2BYTEMSKDirectCmdq(void *pvCtxIn, unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask);

void HalUtilityW2BYTEMSKDirectCmdqWrite(void *pvCtxIn);

void HalUtilityW2BYTEMSKTblWrite(void *pvCtxIn, void *pvTblBuffer, unsigned int u32Cnt);

void *HalUtilityPrepareSRAMTbl(HalVpeDmaPort_e enPortId, HalSclCtxCMDBufType_e enType, unsigned int *u32Cnt);

void HalUtilityW4BYTE(unsigned int u32Reg, unsigned int u32Val, void *pvCtxIn);

unsigned char HalUtilityPollWait(void *pvCmdqInf, unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, unsigned int u32PollTime);
unsigned char HalUtilityAddWaitCmd(void *pvCtxIn);

unsigned char HalUtilityAddDelayCmd(void *pvCtxIn, short unsigned int u16PollingTime);

#endif
