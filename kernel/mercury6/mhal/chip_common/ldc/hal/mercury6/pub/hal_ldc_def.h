#ifndef _CHIP_COMMON_LDC_HAL_MERCURY6_PUB_HAL_LDC_DEF_H_
#define _CHIP_COMMON_LDC_HAL_MERCURY6_PUB_HAL_LDC_DEF_H_

#define LDC_RIU_BASE                0xFD000000
#define LDC_RIU_REG(bank, reg)      (LDC_RIU_BASE + ((bank) << 9) + ((reg) << 2))
#define LDC_BANK0                   0x12F0
#define LDC_BANK1                   0x12F1

#define LDC_REG_BASE_DEFAULT        LDC_RIU_REG(LDC_BANK0, 0x00)
#define LDC_CLKGEN_REG_BASE         LDC_RIU_REG(0x1038, 0x00)
#define LDC_MIU_REG_BASE            LDC_RIU_REG(0x1012, 0x00)

#define LDC_REG_BK0(base, reg)      ((base) + ((reg) << 2))
#define LDC_REG_BK1(base, reg)      ((base) + 0x200 + ((reg) << 2))

#define LDC_REG_BLK_TRIG_FENCE      LDC_RIU_REG(LDC_BANK0, 0x36)
#define LDC_REG_BLK_DONE_FENCE      LDC_RIU_REG(LDC_BANK0, 0x38)
#define LDC_REG_DUMMY               LDC_RIU_REG(LDC_BANK1, 0x2F)
#define LDC_REG_CUR_INST_ID         LDC_RIU_REG(LDC_BANK1, 0x53)
#define LDC_REG_FRM_TRIG_FENCE      LDC_RIU_REG(LDC_BANK1, 0x54)

#define LDC_REG_CLKGEN_LDC(base)    ((base) + (0x53 << 2))
#define LDC_REG_MIU_CLIENT_MASK(base) ((base) + (0x33 << 2))
#define LDC_MIU_CLIENT_LDC          (0x1 << 9)

#define LDC_IRQ_FRM_DONE            (0x1 << 8)
#define LDC_IRQ_ERR_MASK            0x1868

#define LDC_R2BYTE(addr)            (*(volatile uint16 *)(addr))
#define LDC_W2BYTE(addr, val)       (*(volatile uint16 *)(addr) = (val))

#define LDC_W2BYTE_CMD(pvCmdBuf, pu32CurCmdLen, u32MaxCmdLen, addr, val)            \
    do                                                                              \
    {                                                                               \
        if (pvCmdBuf)                                                               \
        {                                                                           \
            uint32 u32CmdIdx = *(pu32CurCmdLen);                                    \
            if (u32CmdIdx < (u32MaxCmdLen) - 1)                                     \
                *(pu32CurCmdLen) = u32CmdIdx + 1;                                   \
            ((uint32 *)(pvCmdBuf))[u32CmdIdx * 2] = ((uint32)(addr) & 0xFFFFFF) >> 1; \
            ((uint32 *)(pvCmdBuf))[u32CmdIdx * 2 + 1] = (val);                      \
        }                                                                           \
        else                                                                        \
        {                                                                           \
            LDC_W2BYTE(addr, val);                                                  \
        }                                                                           \
    } while (0)

#endif
