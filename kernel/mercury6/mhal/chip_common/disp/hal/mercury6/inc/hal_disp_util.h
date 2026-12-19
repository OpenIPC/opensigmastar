#ifndef _CHIP_COMMON_DISP_HAL_MERCURY6_INC_HAL_DISP_UTIL_H_
#define _CHIP_COMMON_DISP_HAL_MERCURY6_INC_HAL_DISP_UTIL_H_

#include "../../../drv/disp/inc/linux/drv_disp_os_header.h"

#define RIU_READ_BYTE(addr)  (READ_BYTE(0x1F000000 + (addr)))
#define RIU_READ_2BYTE(addr) (READ_WORD(0x1F000000 + (addr)))
#define RIU_READ_4BYTE(addr) (READ_LONG(0x1F000000 + (addr)))

#define RIU_WRITE_BYTE(addr, val)  WRITE_BYTE((0x1F000000 + (addr)), val)
#define RIU_WRITE_2BYTE(addr, val) WRITE_WORD(0x1F000000 + (addr), val)
#define RIU_WRITE_4BYTE(addr, val) WRITE_LONG(0x1F000000 + (addr), val)

#define RBYTE(u32Reg) RIU_READ_BYTE((u32Reg) << 1)

#define R2BYTE(u32Reg) RIU_READ_2BYTE((u32Reg) << 1)

#define R2BYTEMSK(u32Reg, u16mask) ((RIU_READ_2BYTE((u32Reg) << 1) & u16mask))

#define W2BYTE(u32Reg, u16Val) RIU_WRITE_2BYTE((u32Reg) << 1, u16Val)

#define W2BYTEMSK(u32Reg, u16Val, u16Mask) \
    RIU_WRITE_2BYTE((u32Reg) << 1, (RIU_READ_2BYTE((u32Reg) << 1) & ~(u16Mask)) | ((u16Val) & (u16Mask)))

#define R4BYTE(u32Reg) RIU_READ_4BYTE((u32Reg) << 1)

#define WBYTEMSK(u32Reg, u8Val, u8Mask)                  \
    RIU_WRITE_BYTE((((u32Reg) << 1) - ((u32Reg)&1)), \
                   (RIU_READ_BYTE((((u32Reg) << 1) - ((u32Reg)&1))) & ~(u8Mask)) | ((u8Val) & (u8Mask)))

#define DISP_OS_VIR_RIUBASE 0xFD000000

#define DISP_BIT0  0x00000001
#define DISP_BIT1  0x00000002
#define DISP_BIT2  0x00000004
#define DISP_BIT3  0x00000008
#define DISP_BIT4  0x00000010
#define DISP_BIT5  0x00000020
#define DISP_BIT6  0x00000040
#define DISP_BIT7  0x00000080
#define DISP_BIT8  0x00000100
#define DISP_BIT9  0x00000200
#define DISP_BIT10 0x00000400
#define DISP_BIT11 0x00000800
#define DISP_BIT12 0x00001000
#define DISP_BIT13 0x00002000
#define DISP_BIT14 0x00004000
#define DISP_BIT15 0x00008000
#define DISP_BIT16 0x00010000
#define DISP_BIT17 0x00020000
#define DISP_BIT18 0x00040000
#define DISP_BIT19 0x00080000
#define DISP_BIT20 0x00100000
#define DISP_BIT21 0x00200000
#define DISP_BIT22 0x00400000
#define DISP_BIT23 0x00800000
#define DISP_BIT24 0x01000000
#define DISP_BIT25 0x02000000
#define DISP_BIT26 0x04000000
#define DISP_BIT27 0x08000000
#define DISP_BIT28 0x10000000
#define DISP_BIT29 0x20000000
#define DISP_BIT30 0x40000000
#define DISP_BIT31 0x80000000

typedef enum
{
    E_DISP_UTILITY_REG_DISP_DAC_BASE = 0,
    E_DISP_UTILITY_REG_DISP_TOP_0_BASE = 1,
    E_DISP_UTILITY_REG_DISP_TOP_OP2_0_BASE = 2,
    E_DISP_UTILITY_REG_DISP_TOP_MACE_BASE = 3,
    E_DISP_UTILITY_REG_DISP_TOP_GAMMA_0_BASE = 4,
    E_DISP_UTILITY_REG_DISP_TOP_1_BASE = 5,
    E_DISP_UTILITY_REG_DISP_TOP_OP2_1_BASE = 6,
    E_DISP_UTILITY_REG_DISP_TOP_GAMMA_1_BASE = 7,
    E_DISP_UTILITY_REG_DISP_MOPG_BK00_BASE = 8,
    E_DISP_UTILITY_REG_DISP_MOPG_BK01_BASE = 9,
    E_DISP_UTILITY_REG_DISP_MOPG_BK02_BASE = 10,
    E_DISP_UTILITY_REG_DISP_MOPS_BK0_BASE = 11,
    E_DISP_UTILITY_REG_DISP_MOP_ROT_BK0_BASE = 12,
    E_DISP_UTILITY_REG_DISP_MOPG_BK10_BASE = 13,
    E_DISP_UTILITY_REG_DISP_MOPG_BK11_BASE = 14,
    E_DISP_UTILITY_REG_DISP_MOPG_BK12_BASE = 15,
    E_DISP_UTILITY_REG_DISP_MOPS_BK1_BASE = 16,
    E_DISP_UTILITY_REG_DISP_MOP_ROT_BK1_BASE = 17,
    E_DISP_UTILITY_REG_DISP_DMA_BASE = 18,
    E_DISP_UTILITY_REG_CLKGEN_BASE = 19,
    E_DISP_UTILITY_REG_LCD_MISC_BASE = 20,
    E_DISP_UTILITY_REG_TVENC_BASE = 21,
    E_DISP_UTILITY_REG_DISP_LPLL_BASE = 22,
    E_DISP_UTILITY_REG_HDMITX_ATOP_BASE = 23,
    E_DISP_UTILITY_REG_DISP_HPQ_PEAKING_BASE = 24,
    E_DISP_UTILITY_REG_CONFIG_NUM = 25,
} HalDispUtilityRegConfigType_e;

typedef enum
{
    E_DISP_UTILITY_REG_ACCESS_CPU = 0,
    E_DISP_UTILITY_REG_ACCESS_CMDQ = 1,
} HalDispUtilityRegAccessMode_e;

typedef struct
{
    long unsigned int u32Addr;
    short unsigned int u16Data;
    short unsigned int u16Mask;
} HalDispUtilityCmdReg_t;

typedef struct
{
    long unsigned int u32CmdqBufIdx;
    long unsigned int u32Addr;
    short unsigned int u16Data;
    short unsigned int u16Mask;
    long unsigned int u32Time;
    unsigned char bPollEq;
} HalDispUtilityCmdqCmd_t;

typedef struct
{
    HalDispUtilityCmdReg_t stCmd;
    HalDispUtilityRegConfigType_e enType;
    long unsigned int u32TypeMax;
    unsigned char bSet;
    void *pCtx;
} HalDispUtilityInquire_t;

typedef struct
{
    long int s32CmdqId;
    void *pvRegBuffer;
    void *pvDirectCmdqBuffer;
    long unsigned int u32DirectCmdqCnt;
    void *pvCmdqCmdBuffer;
    long unsigned int u32CmdqCmdCnt;
    void *pvCmdqInf;
    short unsigned int u16RegFlipCnt;
    short unsigned int u16WaitDoneCnt;
    short unsigned int u16SyncCnt;
    unsigned char bEnSyncCnt;
    DrvDispOsMutexConfig_t stMutxCfg;
} HalDispUtilityCmdqContext_t;

unsigned char HalDispUtilityInit(long unsigned int u32CtxId);

unsigned char HalDispUtilityDeInit(long unsigned int u32CtxId);

unsigned char HalDispUtilityGetCmdqContext(void **pvCtx, long unsigned int u32CtxId);

void HalDispUtilitySetCmdqInf(void *pCmdqInf, long unsigned int u32CtxId);

short unsigned int HalDispUtilityR2BYTEDirect(long unsigned int u32Reg);

short unsigned int HalDispUtilityR2BYTEMaskDirect(long unsigned int u32Reg, short unsigned int u16Mask);

void HalDispUtilityW2BYTEMSK(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pvCtxIn);

void HalDispUtilityW2BYTEMSKDirectCmdq(void *pvCtxIn, long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask);

void HalDispUtilityW2BYTEMSKDirectCmdqWrite(void *pvCtxIn);

void HalDispUtilityAddW2BYTEMSK(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pvCtxIn);

unsigned char HalDispUtilityAddWaitCmd(void *pvCtxIn);

void HalDispUtilitySetRegAccessMode(long unsigned int u32Id, long unsigned int u32Mode);

long unsigned int HalDispUtilityGetRegAccessMode(long unsigned int u32Id);

void HalDispUtilityResetCmdqCnt(void *pvCtxIn);

unsigned char HalDispUtilityPollWait(void *pvCmdqInf, long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, long unsigned int u32PollTime, unsigned char bPollEq);

void HalDispUtilityWriteDelayCmd(short unsigned int u16PollingTime, void *pvCtxIn);

void HalDispUtilityWriteWaitDoneCmd(void *pvCtxIn);

void HalDispUtilityW2BYTEMSKDirect(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pvCtxIn);

void HalDispUtilityWBYTEMSK(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, void *pvCtxIn);

void HalDispUtilityW2BYTEMSKDirectAndNoshadow(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask);

void HalDispUtilityWritePollCmd(long unsigned int u32Reg, short unsigned int u16Val, short unsigned int u16Mask, long unsigned int u32PollTime, unsigned char bPollEq, void *pvCtxIn);

#endif
