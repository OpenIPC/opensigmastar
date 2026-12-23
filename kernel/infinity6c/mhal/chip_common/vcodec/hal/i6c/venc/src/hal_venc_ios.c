#include "cam_os_wrapper.h"
#include "../inc/hal_venc_ios.h"

#define VENC_REG_OFFSET(idx) ((idx) << 2)

#define VENC_WRITE_REG_DIRECT(table, reg_idx, reg) \
    (*(volatile unsigned short *)((unsigned char *)(table).base + VENC_REG_OFFSET(reg_idx)) = (table).reg)

#define VENC_WRITE_REG_VALUE(table, reg_idx, val)                                                      \
    do                                                                                                 \
    {                                                                                                  \
        void *base = (table).base;                                                                     \
        int offset = VENC_REG_OFFSET(reg_idx);                                                         \
        ushort value = (val);                                                                          \
        VencReg_t *regs = (table).regs;                                                                \
        if (regs->cmdqEnable)                                                                          \
        {                                                                                              \
            uint32 *pu32Cmd = (uint32 *)&regs->cmdqBuf[regs->cmdqCount++];                             \
            uint32 u32Value = value;                                                                   \
            if (regs->u8UseMemCmdq)                                                                    \
                u32Value |= 0xFFFF0000;                                                                \
            pu32Cmd[0] = (((unsigned int)base + offset) & 0xFFFFFF) >> 1;                              \
            pu32Cmd[1] = u32Value;                                                                     \
        }                                                                                              \
        else                                                                                           \
        {                                                                                              \
            *(volatile unsigned short *)((unsigned char *)base + offset) = value;                      \
        }                                                                                              \
    } while (0)

#define VENC_WRITE_REG(table, reg_idx, reg) VENC_WRITE_REG_VALUE(table, reg_idx, (table).reg)

#define SCDN_TABLE_ENTRY_NUM  64
#define SCDN_TABLE_ENTRY_SIZE 5
#define SCDN_TABLE_SEL_SHIFT  9

static inline void _HalVencIosRiuWriteReg(VencReg_t *pstVencReg)
{
    if (pstVencReg->stVencSadTable.tReg50.reg_ring_entry_mode)
    {
        if (pstVencReg->stVencSadTable.tReg10.reg_fbcd_dec_enable)
        {
            VENC_WRITE_REG_DIRECT(pstVencReg->stVencSadTable, 0x14, reg14);
            VENC_WRITE_REG_DIRECT(pstVencReg->stVencSadTable, 0x15, reg15);
            VENC_WRITE_REG_DIRECT(pstVencReg->stVencSadTable, 0x16, reg16);
            VENC_WRITE_REG_DIRECT(pstVencReg->stVencSadTable, 0x17, reg17);
            VENC_WRITE_REG_DIRECT(pstVencReg->stVencSadTable, 0x1a, reg1a);
            VENC_WRITE_REG_DIRECT(pstVencReg->stVencSadTable, 0x1b, reg1b);
            VENC_WRITE_REG_DIRECT(pstVencReg->stVencSadTable, 0x1c, reg1c);
            VENC_WRITE_REG_DIRECT(pstVencReg->stVencSadTable, 0x1d, reg1d);
        }
        VENC_WRITE_REG_DIRECT(pstVencReg->stVencSadTable, 0x22, reg22);
        VENC_WRITE_REG_DIRECT(pstVencReg->stVencSadTable, 0x23, reg23);
        VENC_WRITE_REG_DIRECT(pstVencReg->stVencSadTable, 0x24, reg24);
        VENC_WRITE_REG_DIRECT(pstVencReg->stVencSadTable, 0x25, reg25);
        VENC_WRITE_REG_DIRECT(pstVencReg->stVencSadTable, 0x2a, reg2a);
        VENC_WRITE_REG_DIRECT(pstVencReg->stVencSadTable, 0x2b, reg2b);
        VENC_WRITE_REG_DIRECT(pstVencReg->stVencSadTable, 0x2c, reg2c);
        VENC_WRITE_REG_DIRECT(pstVencReg->stVencSadTable, 0x2d, reg2d);
    }
}

void HalVencIosScdnUpdateSramTable(VencReg_t *pstVencReg, uint8 u8TableIdx)
{
    uint16 u16Addr, u16Value;
    uint16 u16CoefValue;
    uint8 *pu8SelectTableOffset;

    pu8SelectTableOffset = pstVencReg->stVencScdnTable.pu8ScdnFilterTable[u8TableIdx];
    u16Addr = (u8TableIdx != 0) << SCDN_TABLE_SEL_SHIFT;
    VENC_WRITE_REG_VALUE(pstVencReg->stVencScdnTable, 0x20, u16Addr);

    for (u16Value = 0; u16Value < SCDN_TABLE_ENTRY_NUM; u16Value++)
    {
        u16Addr = (u16Addr & ~0x3F) | u16Value;
        VENC_WRITE_REG_VALUE(pstVencReg->stVencScdnTable, 0x20, u16Addr);

        u16CoefValue = (pu8SelectTableOffset[1] << 8) + pu8SelectTableOffset[0];
        VENC_WRITE_REG_VALUE(pstVencReg->stVencScdnTable, 0x21, u16CoefValue);

        u16CoefValue = (pu8SelectTableOffset[3] << 8) + pu8SelectTableOffset[2];
        VENC_WRITE_REG_VALUE(pstVencReg->stVencScdnTable, 0x22, u16CoefValue);

        VENC_WRITE_REG_VALUE(pstVencReg->stVencScdnTable, 0x23, pu8SelectTableOffset[4]);

        VENC_WRITE_REG_VALUE(pstVencReg->stVencScdnTable, 0x24, 1);
        pu8SelectTableOffset += SCDN_TABLE_ENTRY_SIZE;
    }
}

int HalVencIosEncRegFire(VencReg_t *pstVencReg)
{
    _HalVencIosRiuWriteReg(pstVencReg);

    VENC_WRITE_REG(pstVencReg->stVencSadTable, 0x03, reg03);
    VENC_WRITE_REG(pstVencReg->stVencSadTable, 0x04, reg04);
    VENC_WRITE_REG(pstVencReg->stVencSadTable, 0x06, reg06);
    VENC_WRITE_REG(pstVencReg->stVencSadTable, 0x07, reg07);
    VENC_WRITE_REG(pstVencReg->stVencSadTable, 0x08, reg08);
    VENC_WRITE_REG(pstVencReg->stVencSadTable, 0x09, reg09);
    VENC_WRITE_REG(pstVencReg->stVencSadTable, 0x00, reg00);

    if (pstVencReg->stVencSadTable.tReg10.reg_fbcd_dec_enable && pstVencReg->stVencSadTable.tReg10.reg_max_offset_chk_en)
    {
        VENC_WRITE_REG(pstVencReg->stVencSadTable, 0x30, reg30);
        VENC_WRITE_REG(pstVencReg->stVencSadTable, 0x31, reg31);
        VENC_WRITE_REG(pstVencReg->stVencSadTable, 0x32, reg32);
        VENC_WRITE_REG(pstVencReg->stVencSadTable, 0x33, reg33);
    }

    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x00, reg00);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x01, reg01);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x02, reg02);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x03, reg03);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x04, reg04);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x10, reg10);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x11, reg11);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x12, reg12);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x13, reg13);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x14, reg14);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x15, reg15);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x16, reg16);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x18, reg18);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x19, reg19);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x1a, reg1a);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x1b, reg1b);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x1c, reg1c);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x1d, reg1d);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x1e, reg1e);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x26, reg26);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x27, reg27);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x28, reg28);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x29, reg29);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x2a, reg2a);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x2b, reg2b);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x2c, reg2c);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x2d, reg2d);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x2f, reg2f);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x30, reg30);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x31, reg31);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x32, reg32);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x33, reg33);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x34, reg34);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x35, reg35);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x36, reg36);
    VENC_WRITE_REG(pstVencReg->stVencScdnTable, 0x37, reg37);

    return 0;
}
