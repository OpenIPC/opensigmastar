#ifndef _CHIP_COMMON_VPE_HAL_INFINITY6E_SCL_INC_HAL_UTILITY_H_
#define _CHIP_COMMON_VPE_HAL_INFINITY6E_SCL_INC_HAL_UTILITY_H_


typedef enum
{
    E_HAL_SCL_UTI_ID_SC_DEFAULT = 0,
    E_HAL_SCL_UTI_ID_SC_ALL = 1,
    E_HAL_SCL_UTI_ID_NUM = 2,
} HalUtilityIdType_e;

typedef enum
{
    EN_REG_SCL_HVSP0_BASE = 0,
    EN_REG_SCL_HVSP1_BASE = 1,
    EN_REG_SCL_HVSP2_BASE = 2,
    EN_REG_SCL_DMA0_BASE = 3,
    EN_REG_SCL_DMA1_BASE = 4,
    EN_REG_SCL_DMA2_BASE = 5,
    EN_REG_SCL_DMA4_BASE = 6,
    EN_REG_SCL0_BASE = 7,
    EN_REG_SCL1_BASE = 8,
    EN_REG_SCL2_BASE = 9,
    EN_REG_SCL3_BASE = 10,
    EN_REG_NUM_CONFIG = 11,
    EN_REG_CMDQ0_BASE = 12,
} EN_REG_CONFIG_TYPE;

typedef struct
{
    long unsigned int u32Addr;
    short unsigned int u16Data;
    short unsigned int u16Mask;
} HalUtilityCmdReg_t;

typedef struct
{
    HalUtilityCmdReg_t stCmd;
    EN_REG_CONFIG_TYPE enType;
    long unsigned int u32TypeMax;
    unsigned char bSet;
    void *pCtx;
} HalUtilityInquire_t;

unsigned char HalUtilityInit(long int s32Mutex);

unsigned char HalUtilityDeInit(void);

unsigned char HalUtilitySetDefaultWdrTblBuffer(void *pvDefaultRegBuffer, long unsigned int *pu32DefaultTblCnt);

unsigned char HalUtilitySetDefaultBuffer(void *pvDefaultRegBuffer, void *pvDefaultInquireBuffer, long unsigned int *pu32DefaultTblCnt);

void HalUtilityFilpRegFire(void *pvCtxIn);

void HalUtilityDumpInquireBuf(void *pvCtxIn);

void HalUtilityDumpRegBufAll(long unsigned int u32RegAddr, void *pCtx);

void HalUtilityCreateInst(HalUtilityIdType_e enId, void *pvRegBuffer);

short unsigned int HalUtilityR2BYTEDirect(long unsigned int u32Reg);

long unsigned int HalUtilityR4BYTEDirect(long unsigned int u32Reg);

void HalUtilityW2BYTE(long unsigned int u32Reg, short unsigned int u16Val, void *pvCtxIn);

void HalUtilityW2BYTEDirect(long unsigned int u32Reg, short unsigned int u16Val, void *pCtx);

void HalUtilityW2BYTEMSK(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pvCtxIn);

void HalUtilityW2BYTEMSKDirectAndNoshadow(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask);

void HalUtilityW2BYTEMSKDirectCmdq(void *pvCtxIn, long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask);

void HalUtilityW2BYTEMSKDirectCmdqWrite(void *pvCtxIn);

void HalUtilityW4BYTE(long unsigned int u32Reg, long unsigned int u32Val, void *pvCtxIn);

unsigned char HalUtilityAddWaitCmd(void *pvCtxIn);

unsigned char HalUtilityAddPollCmd(void *pvCtxIn, unsigned long u32Reg, unsigned short u16Msk);

unsigned char HalUtilityAddDelayCmd(void *pvCtxIn, short unsigned int u16PollingTime);

#endif
