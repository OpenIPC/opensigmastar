#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "hal_jpe_defs.h"
#include "hal_jpe_ios.h"
#include "hal_jpe_ops.h"
#include "hal_jpe_st.h"
#include "mhve_def.h"

#define JPE_POLL_TIMES 10
#define JPE_REG_SIZE   0x100

#define JPE_REG_R(base, reg)                                \
    ({                                                      \
        u16 val = *(volatile u16 *)((base) + ((reg) << 2)); \
        val;                                                \
    })

#define JPE_REG_W(base, reg, value) (*(volatile u16 *)((base) + ((reg) << 2)) = (value))

/* Written now, or put into the command queue as address, value and mask */
#define JPE_REG_W_CMDQ_MASK(regs, base, reg, value, mask)                                 \
    do                                                                                    \
    {                                                                                     \
        ushort val = (value);                                                             \
        int offset = (reg) << 2;                                                          \
        if ((regs)->nCmdqEnable)                                                          \
            (regs)->nCmdqBuf[(regs)->nCmdqCount++] =                                      \
                ((uint64)(mask) << 48) | ((uint64)val << 32) | ((uint64)(base) + offset); \
        else                                                                              \
            *(volatile u16 *)((base) + offset) = val;                                     \
    } while (0)

#define JPE_REG_W_CMDQ(regs, base, reg, value) JPE_REG_W_CMDQ_MASK(regs, base, reg, value, 0)

/* The short form of a queue entry, counted apart */
#define JPE_REG_W_MULTI(regs, base, reg, value)                              \
    do                                                                       \
    {                                                                        \
        ushort val = (value);                                                \
        int offset = (reg) << 2;                                             \
        if ((regs)->nCmdqEnable)                                             \
        {                                                                    \
            (regs)->nCmdqMultiCmdCount++;                                    \
            (regs)->nCmdqBuf[(regs)->nCmdqCount++] =                         \
                ((uint64)val << 32) | ((((base) + offset) & 0xFFFFFF) >> 1); \
        }                                                                    \
        else                                                                 \
            *(volatile u16 *)((base) + offset) = val;                        \
    } while (0)

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE;

JpeOutBufCfg_t tCurrentOutBufCfg;

static u16 _HalJpeIrqMaskConvertEnumerate2Real(JpeReg_t *pJpeReg, JpeHalIrqEvent_e mask)
{
    u16 real_mask = mask & 0xFFFF;

    if ((mask & JPE_HAL_IRQ_TXIP_TIMEOUT) && !pJpeReg->uReg73.tReg73.nRegJpeGVsIrqEn)
        real_mask |= 0x10;
    if ((mask & JPE_HAL_IRQ_VS) && pJpeReg->uReg73.tReg73.nRegJpeGVsIrqEn)
        real_mask |= 0x10;
    if ((mask & JPE_HAL_IRQ_NET_TRIGGER) && !pJpeReg->uReg73.tReg73.nRegJpeGRowDownIrqEn)
        real_mask |= 0x40;
    if ((mask & JPE_HAL_IRQ_VIU_ROW_DONE) && pJpeReg->uReg73.tReg73.nRegJpeGRowDownIrqEn)
        real_mask |= 0x40;

    return real_mask;
}

static JpeHalIrqEvent_e _HalJpeIrqMaskConvertReal2Enumerate(JpeReg_t *pJpeReg, u16 mask)
{
    JpeHalIrqEvent_e enumerate = mask & 0xFFAF;

    if ((mask & 0x10) && !pJpeReg->uReg73.tReg73.nRegJpeGVsIrqEn)
        enumerate |= JPE_HAL_IRQ_TXIP_TIMEOUT;
    if ((mask & 0x10) && pJpeReg->uReg73.tReg73.nRegJpeGVsIrqEn)
        enumerate |= JPE_HAL_IRQ_VS;
    if ((mask & 0x40) && !pJpeReg->uReg73.tReg73.nRegJpeGRowDownIrqEn)
        enumerate |= JPE_HAL_IRQ_NET_TRIGGER;
    if ((mask & 0x40) && pJpeReg->uReg73.tReg73.nRegJpeGRowDownIrqEn)
        enumerate |= JPE_HAL_IRQ_VIU_ROW_DONE;

    return enumerate;
}

static JpeHalIrqEvent_e _HalJpeGetIrqCheck(u32 nBaseAddr, JpeReg_t *pJpeReg, JpeHalIrqEvent_e mask)
{
    u16 reg_value;

    reg_value = JPE_REG_R(nBaseAddr, 0x1E);

    return _HalJpeIrqMaskConvertReal2Enumerate(pJpeReg, reg_value) & mask;
}

static void _HalJpeSetIrqMask(u32 nBaseAddr, JpeReg_t *pJpeReg, JpeHalIrqEvent_e nMask)
{
    pJpeReg->uReg1c.tReg1c.nRegJpeGIrqMask = _HalJpeIrqMaskConvertEnumerate2Real(pJpeReg, nMask);
    JPE_REG_W_CMDQ(pJpeReg, nBaseAddr, 0x1C, pJpeReg->uReg1c.nReg1c);
}

static void _HalJpeClearIrq(u32 nBaseAddr, JpeReg_t *pJpeReg, JpeHalIrqEvent_e nMask)
{
    pJpeReg->uReg1d.nReg1d = JPE_REG_R(nBaseAddr, 0x1D);
    pJpeReg->uReg1d.tReg1d.nRegJpeGIrqClr = _HalJpeIrqMaskConvertEnumerate2Real(pJpeReg, nMask);
    JPE_REG_W(nBaseAddr, 0x1D, pJpeReg->uReg1d.tReg1d.nRegJpeGIrqClr);
    pJpeReg->uReg1d.nReg1d = JPE_REG_R(nBaseAddr, 0x1D);
}

static void _HalJpeResetFrameIndex(u32 nBaseAddr, JpeReg_t *pJpeReg)
{
    pJpeReg->uReg5f.nReg5f = JPE_REG_R(nBaseAddr, 0x5F);
    if (pJpeReg->uReg5f.tReg5f.nRegSJpeYuvldrImiEn)
    {
        pJpeReg->uReg00.nReg00 = JPE_REG_R(nBaseAddr, 0x00);
pJpeReg->uReg00.nReg00 = (pJpeReg->uReg00.nReg00 & ~0xF1) | 0xF0;        JPE_REG_W(nBaseAddr, 0x00, pJpeReg->uReg00.nReg00);
        pJpeReg->uReg00.nReg00 = JPE_REG_R(nBaseAddr, 0x00);
    }
}

static u16 _HalJpeGetIrq(u32 nBaseAddr)
{
    u16 u16Reg;

    u16Reg = JPE_REG_R(nBaseAddr, 0x1E);

    return u16Reg;
}

/* With tIrqLock held: mask, reset as _EncFire does it, clear. _EncFire unmasks again. */
static void _HalJpeStop(JpeIos_t *pIos)
{
    u32 nBaseAddr = pIos->nBaseAddr;
    JpeReg_t *pJpeReg = &pIos->tJpeReg;
    int i;

    _HalJpeSetIrqMask(nBaseAddr, pJpeReg, JPE_HAL_IRQ_ALL);

    pJpeReg->uReg00.nReg00 = JPE_REG_R(nBaseAddr, 0x00);
    pJpeReg->uReg00.tReg00.nRegJpeGFrameStartSw = 0;
    pJpeReg->uReg00.tReg00.nRegJpeGSoftRstz = 0;
    for (i = 0; i < 5; i++)
        JPE_REG_W(nBaseAddr, 0x00, pJpeReg->uReg00.nReg00);
    pJpeReg->uReg00.tReg00.nRegJpeGSoftRstz = 1;
    JPE_REG_W(nBaseAddr, 0x00, pJpeReg->uReg00.nReg00);

    _HalJpeClearIrq(nBaseAddr, pJpeReg, JPE_HAL_IRQ_ALL);
    pIos->bRunning = 0;
}

static u32 _HalJpeGetOutputByteSize(JpeIos_t *pIos)
{
    u16 u16Reg1, u16Reg2, u16Reg3;
    u32 wptr, oBufSadr;
    u16 u16Reg;
    u32 nBaseAddr = pIos->nBaseAddr;
    JpeReg_t *pJpeReg = &pIos->tJpeReg;

    pJpeReg->uReg3b.nReg3b = JPE_REG_R(nBaseAddr, 0x3B);
    pJpeReg->uReg3b.tReg3b.nRegJpeObufAdrRchkEn = 1;

    switch (pIos->eJpeOutBufOdr)
    {
        case JPE_OUTPUTMOD_BUF_0:
            pJpeReg->uReg3b.tReg3b.nRegJpeObufAdrRchkSe1 = 0;
            JPE_REG_W(nBaseAddr, 0x3B, pJpeReg->uReg3b.nReg3b);
            u16Reg1 = JPE_REG_R(nBaseAddr, 0x44);
            u16Reg2 = JPE_REG_R(nBaseAddr, 0x45);
            oBufSadr = (u16Reg1 | (u16Reg2 << 16)) << 2;

            pJpeReg->uReg3b.tReg3b.nRegJpeObufAdrRchkEn = 0;
            JPE_REG_W(nBaseAddr, 0x3B, pJpeReg->uReg3b.nReg3b);
            u16Reg1 = JPE_REG_R(nBaseAddr, 0x44);
            u16Reg2 = JPE_REG_R(nBaseAddr, 0x45);
            wptr = (u16Reg1 | (u16Reg2 << 16)) << 2;
            u16Reg3 = JPE_REG_R(nBaseAddr, 0x42);
            break;

        case JPE_OUTPUTMOD_BUF_1:
            pJpeReg->uReg3b.tReg3b.nRegJpeObufAdrRchkSe1 = 2;
            JPE_REG_W(nBaseAddr, 0x3B, pJpeReg->uReg3b.nReg3b);
            u16Reg1 = JPE_REG_R(nBaseAddr, 0x44);
            u16Reg2 = JPE_REG_R(nBaseAddr, 0x45);
            oBufSadr = (u16Reg1 | (u16Reg2 << 16)) << 2;

            pJpeReg->uReg3b.tReg3b.nRegJpeObufAdrRchkEn = 0;
            JPE_REG_W(nBaseAddr, 0x3B, pJpeReg->uReg3b.nReg3b);
            u16Reg1 = JPE_REG_R(nBaseAddr, 0x44);
            u16Reg2 = JPE_REG_R(nBaseAddr, 0x45);
            wptr = (u16Reg1 | (u16Reg2 << 16)) << 2;
            u16Reg3 = JPE_REG_R(nBaseAddr, 0x42);
            break;

        case JPE_OUTPUTMOD_IMI_EMI_BUF_0:
            pJpeReg->uReg3b.tReg3b.nRegJpeObufAdrRchkSe1 = 0;
            JPE_REG_W(nBaseAddr, 0x3B, pJpeReg->uReg3b.nReg3b);
            u16Reg1 = JPE_REG_R(nBaseAddr, 0x44);
            u16Reg2 = JPE_REG_R(nBaseAddr, 0x45);
            oBufSadr = (u16Reg1 | (u16Reg2 << 16)) << 2;

            u16Reg1 = JPE_REG_R(nBaseAddr, 0x6B);
            u16Reg2 = JPE_REG_R(nBaseAddr, 0x6C);
            wptr = (u16Reg1 | ((u16Reg2 & 0x3FFF) << 16)) << 2;
            u16Reg3 = u16Reg2 >> 14;
            break;

        case JPE_OUTPUTMOD_IMI_EMI_BUF_1:
            pJpeReg->uReg3b.tReg3b.nRegJpeObufAdrRchkSe1 = 2;
            JPE_REG_W(nBaseAddr, 0x3B, pJpeReg->uReg3b.nReg3b);
            u16Reg1 = JPE_REG_R(nBaseAddr, 0x44);
            u16Reg2 = JPE_REG_R(nBaseAddr, 0x45);
            oBufSadr = (u16Reg1 | (u16Reg2 << 16)) << 2;

            u16Reg1 = JPE_REG_R(nBaseAddr, 0x6D);
            u16Reg2 = JPE_REG_R(nBaseAddr, 0x6E);
            wptr = (u16Reg1 | ((u16Reg2 & 0x3FFF) << 16)) << 2;
            u16Reg3 = u16Reg2 >> 14;
            break;

        default:
            VEN_ERR("In %s ObufSel is not support! \n", __func__);
            return 0;
    }

    u16Reg = (u16Reg3 & 0x3) + 1;

    return wptr - oBufSadr + u16Reg;
}

static void __HalJpeSetOutBuf(u32 nBaseAddr, JpeReg_t *pJpeReg, u32 addr, u32 id)
{
    addr >>= 2;

    pJpeReg->uReg3c.tReg3c.nRegJpeSBspobufAdrLow = addr;
    pJpeReg->uReg3d.tReg3d.nRegJpeSBspobufAdrHigh = addr >> 16;
    pJpeReg->uReg3d.tReg3d.nRegJpeSBspobufId = id;
    JPE_REG_W_MULTI(pJpeReg, nBaseAddr, 0x3C, pJpeReg->uReg3c.nReg3c);
    JPE_REG_W_MULTI(pJpeReg, nBaseAddr, 0x3D, pJpeReg->uReg3d.nReg3d);

    pJpeReg->uReg3e.tReg3e.nRegJpeSBspspobufWriteIdAdr = 1;
    JPE_REG_W_MULTI(pJpeReg, nBaseAddr, 0x3E, pJpeReg->uReg3e.nReg3e);
}

/* Length of the piece at nPartialOffset; the last one is cut at the end of the buffer */
static u32 _HalJpePartialSize(JpeOutBufCfg_t *pOutBufCfg)
{
    if (pOutBufCfg->nPartialOffset >= pOutBufCfg->nOutBufSize)
        return 0;

    return min(pOutBufCfg->nPartialNotifySize, pOutBufCfg->nOutBufSize - pOutBufCfg->nPartialOffset);
}

static void _HalJpeSetOutBuf(u32 nBaseAddr, JpeReg_t *pJpeReg, JpeOutBufCfg_t *pOutBufCfg)
{
    pJpeReg->uReg3b.tReg3b.nRegJpeSBspFdcOffset = pOutBufCfg->nJpeOutBitOffset;
    pJpeReg->uReg3b.tReg3b.nRegJpeSBspobufSetAdr = 0;
    pJpeReg->uReg3b.tReg3b.nRegJpeObufToggleObuf0Status = 0;
    pJpeReg->uReg3b.tReg3b.nRegJpeObufToggleObuf1Status = 0;
    pJpeReg->uReg3b.tReg3b.nRegJpeObufUpdateAdr = 1;
    JPE_REG_W_MULTI(pJpeReg, nBaseAddr, 0x3B, pJpeReg->uReg3b.nReg3b);
    pJpeReg->uReg3b.tReg3b.nRegJpeObufUpdateAdr = 0;

    if (pOutBufCfg->nOutBufPhyAddr && pOutBufCfg->nOutBufSize)
    {
        if (!pOutBufCfg->nPartialNotifySize)
        {
            __HalJpeSetOutBuf(nBaseAddr, pJpeReg, pOutBufCfg->nOutBufPhyAddr, 0);
            __HalJpeSetOutBuf(nBaseAddr, pJpeReg, pOutBufCfg->nOutBufPhyAddr + pOutBufCfg->nOutBufSize - 1, 1);
        }
        else
        {
            __HalJpeSetOutBuf(nBaseAddr, pJpeReg, pOutBufCfg->nOutBufPhyAddr + pOutBufCfg->nPartialOffset, 0);
            __HalJpeSetOutBuf(nBaseAddr, pJpeReg,
                              pOutBufCfg->nOutBufPhyAddr + pOutBufCfg->nPartialOffset + _HalJpePartialSize(pOutBufCfg) - 1, 1);
        }
    }

    pJpeReg->uReg3b.tReg3b.nRegJpeSBspobufSetAdr = 1;
    JPE_REG_W_MULTI(pJpeReg, nBaseAddr, 0x3B, pJpeReg->uReg3b.nReg3b);
    pJpeReg->uReg3b.tReg3b.nRegJpeSBspobufSetAdr = 0;
    pJpeReg->uReg3b.tReg3b.nRegJpeObufUpdateAdr = 1;
    JPE_REG_W_MULTI(pJpeReg, nBaseAddr, 0x3B, pJpeReg->uReg3b.nReg3b);
    pJpeReg->uReg3b.tReg3b.nRegJpeObufUpdateAdr = 0;
}

static int _HalJpeQTableEntryRead(JpeReg_t *pJpeReg, u32 nBaseAddr, u16 index, u16 *value)
{
    int retry = JPE_POLL_TIMES;

    pJpeReg->uReg49.tReg49.nRegJpeSTbcRw = 0;
    pJpeReg->uReg48.tReg48.nRegJpeSTbcEn = 1;
    pJpeReg->uReg49.tReg49.nRegJpeSTbcAdr = index;
    JPE_REG_W_CMDQ(pJpeReg, nBaseAddr, 0x49, pJpeReg->uReg49.nReg49);
    JPE_REG_W_CMDQ(pJpeReg, nBaseAddr, 0x48, pJpeReg->uReg48.nReg48);
    pJpeReg->uReg48.tReg48.nRegJpeSTbcEn = 0;

    while (retry-- > 0)
    {
        pJpeReg->uReg49.nReg49 = JPE_REG_R(nBaseAddr, 0x49);
        if (pJpeReg->uReg49.tReg49.nRegJpeSTbcDone)
        {
            pJpeReg->uReg49.tReg49.nRegJpeSTbcDoneClr = 1;
            JPE_REG_W_CMDQ(pJpeReg, nBaseAddr, 0x49, pJpeReg->uReg49.nReg49);
            pJpeReg->uReg49.tReg49.nRegJpeSTbcDoneClr = 0;
            *value = JPE_REG_R(nBaseAddr, 0x4B);
            break;
        }
    }

    return retry;
}

static int _HalJpeQTableEntryWrite(JpeReg_t *pJpeReg, u32 nBaseAddr, u16 index, u16 value)
{
    int retry = JPE_POLL_TIMES;
    u16 mask = 0x3;

    pJpeReg->uReg4a.tReg4a.nRegJpeSTbcWdata = value;
    pJpeReg->uReg49.tReg49.nRegJpeSTbcRw = 1;
    pJpeReg->uReg48.tReg48.nRegJpeSTbcEn = 1;
    pJpeReg->uReg49.tReg49.nRegJpeSTbcAdr = index;
    JPE_REG_W_CMDQ(pJpeReg, nBaseAddr, 0x4A, pJpeReg->uReg4a.nReg4a);
    JPE_REG_W_CMDQ(pJpeReg, nBaseAddr, 0x49, pJpeReg->uReg49.nReg49);
    JPE_REG_W_CMDQ(pJpeReg, nBaseAddr, 0x48, pJpeReg->uReg48.nReg48);
    pJpeReg->uReg48.tReg48.nRegJpeSTbcEn = 0;

    if (pJpeReg->nCmdqEnable)
    {
        pJpeReg->uReg49.tReg49.nRegJpeSTbcDone = 1;
        JPE_REG_W_CMDQ_MASK(pJpeReg, nBaseAddr, 0x49, pJpeReg->uReg49.nReg49, mask);
        pJpeReg->uReg49.tReg49.nRegJpeSTbcDone = 0;
        pJpeReg->uReg49.tReg49.nRegJpeSTbcDoneClr = 1;
        JPE_REG_W_CMDQ(pJpeReg, nBaseAddr, 0x49, pJpeReg->uReg49.nReg49);
        pJpeReg->uReg49.tReg49.nRegJpeSTbcDoneClr = 0;
    }
    else
    {
        while (retry-- > 0)
        {
            pJpeReg->uReg49.nReg49 = JPE_REG_R(nBaseAddr, 0x49);
            if (pJpeReg->uReg49.tReg49.nRegJpeSTbcDone)
            {
                pJpeReg->uReg49.tReg49.nRegJpeSTbcDoneClr = 1;
                JPE_REG_W(nBaseAddr, 0x49, pJpeReg->uReg49.nReg49);
                pJpeReg->uReg49.tReg49.nRegJpeSTbcDoneClr = 0;
                break;
            }
        }
    }

    return retry;
}

int _HalJpeSetQTable(u32 nBaseAddr, JpeReg_t *pJpeReg, const u16 *q_table_y, const u16 *q_table_c, u32 size)
{
    u16 value_w, value_r;
    int i, retry, ret = 0;

    pJpeReg->uReg03.tReg03.nRegJpeGTbcMode = 0;
    JPE_REG_W_CMDQ(pJpeReg, nBaseAddr, 0x03, pJpeReg->uReg03.nReg03);

    for (i = 0; i < size; i++)
    {
        if (pJpeReg->nCmdqEnable)
        {
            _HalJpeQTableEntryWrite(pJpeReg, nBaseAddr, i, q_table_y[((i & 0x7) << 3) | (i >> 3)]);
        }
        else
        {
            retry = JPE_POLL_TIMES;
            while (retry-- > 0)
            {
                value_w = q_table_y[((i & 0x7) << 3) | (i >> 3)];
                if (_HalJpeQTableEntryWrite(pJpeReg, nBaseAddr, i, value_w) <= 0)
                {
                    ret = -1;
                    goto RETURN;
                }
                if (_HalJpeQTableEntryRead(pJpeReg, nBaseAddr, i, &value_r) <= 0)
                {
                    ret = -1;
                    goto RETURN;
                }
                if (value_r == value_w)
                    break;
            }
        }
    }

    for (i = 0; i < size; i++)
    {
        if (pJpeReg->nCmdqEnable)
        {
            _HalJpeQTableEntryWrite(pJpeReg, nBaseAddr, i + 64, q_table_c[((i & 0x7) << 3) | (i >> 3)]);
        }
        else
        {
            retry = JPE_POLL_TIMES;
            while (retry-- > 0)
            {
                value_w = q_table_c[((i & 0x7) << 3) | (i >> 3)];
                if (_HalJpeQTableEntryWrite(pJpeReg, nBaseAddr, i + 64, value_w) <= 0)
                {
                    ret = -1;
                    goto RETURN;
                }
                if (_HalJpeQTableEntryRead(pJpeReg, nBaseAddr, i + 64, &value_r) <= 0)
                {
                    ret = -1;
                    goto RETURN;
                }
                if (value_r == value_w)
                    break;
            }
        }
    }

    pJpeReg->uReg2c.tReg2c.nRegJpeSQuanIdxLast = size;
    pJpeReg->uReg2c.tReg2c.nRegJpeSQuanIdxSwlast = (size < 63) ? 1 : 0;
    JPE_REG_W_CMDQ(pJpeReg, nBaseAddr, 0x2C, pJpeReg->uReg2c.nReg2c);

RETURN:
    pJpeReg->uReg03.tReg03.nRegJpeGTbcMode = 1;
    JPE_REG_W_CMDQ(pJpeReg, nBaseAddr, 0x03, pJpeReg->uReg03.nReg03);

    return ret;
}

static void _HalJpeSetInBuf(JpeHalHandle_t *handle, pJpeInBufCfg ptInBufCfg)
{
    u32 addr;
    u32 nBaseAddr = handle->nBaseAddr;
    JpeReg_t *pJpeReg = &handle->tJpeReg;

    addr = ptInBufCfg->nInBufYAddr >> 8;
    pJpeReg->uReg06.tReg06.nRegJpeGBufYAdr0Low = addr;
    pJpeReg->uReg07.tReg07.nRegJpeGBufYAdr0High = addr >> 16;

    addr = ptInBufCfg->nInBufCAddr >> 8;
    pJpeReg->uReg0a.tReg0a.nRegJpeGBufCAdr0Low = addr;
    pJpeReg->uReg0b.tReg0b.nRegJpeGBufCAdr0High = addr >> 16;

    JPE_REG_W_MULTI(pJpeReg, nBaseAddr, 0x06, pJpeReg->uReg06.nReg06);
    JPE_REG_W_MULTI(pJpeReg, nBaseAddr, 0x07, pJpeReg->uReg07.nReg07);
    JPE_REG_W_MULTI(pJpeReg, nBaseAddr, 0x0A, pJpeReg->uReg0a.nReg0a);
    JPE_REG_W_MULTI(pJpeReg, nBaseAddr, 0x0B, pJpeReg->uReg0b.nReg0b);
}

static void _Release(void *pIosIn)
{
    JpeIos_t *pIos = (JpeIos_t *)pIosIn;

    if (pIos)
        MEM_FREE(pIos);
}

static JPE_IOC_RET_STATUS_e _SetBank(void *pIosIn, JpeRegIndex_t *pReg)
{
    int err = JPE_IOC_RET_SUCCESS;
    JpeIos_t *pIos = (JpeIos_t *)pIosIn;

    if (!pIos || !pReg)
        return JPE_IOC_RET_FAIL;

    switch (pReg->i_id)
    {
        case 0:
            pIos->nBaseAddr = (u32)pReg->base;
            break;
        default:
            err = JPE_IOC_RET_FAIL;
            break;
    }

    return err;
}

static JPE_IOC_RET_STATUS_e _EncFire(void *pIosIn, void *pJpeHalHandleIn, JpeJob_t *pJob)
{
    JpeIos_t *pIos = (JpeIos_t *)pIosIn;
    JpeHalHandle_t *pJpeHalHandle = (JpeHalHandle_t *)pJpeHalHandleIn;
    JpeOutBufCfg_t *pJpeCurrOutBufCfg = &pIos->tJpeHalOutBufCfg;
    JpeInBufCfg_t *pJpeCurrInBufCfg = &pIos->tJpeHalInBufCfg;
    u32 nBaseAddr = pIos->nBaseAddr;
    JpeOutBufCfg_t *pJpeHalOutBufCfg = &pJpeHalHandle->tJpeHalOutBufCfg;
    u16 *pYQTable = pJpeHalHandle->tRCCfg.YQTable;
    u16 *pCQTable = pJpeHalHandle->tRCCfg.CQTable;
    JpeReg_t *pJpeReg = (JpeReg_t *)pJob;
    unsigned long nFlags;

    pJpeHalHandle->nBaseAddr = nBaseAddr;
    pJpeHalHandle->nSize = JPE_REG_SIZE;

    pIos->eJpeDevStatus = CODEC_STATE_BUSY;
    pIos->nEncodeSize = 0;
    pIos->nTotalEncodeSize = 0;
    pIos->nHeaderLen = pJpeHalOutBufCfg->nHeaderLen;

    pJpeReg->uReg1d.tReg1d.nRegJpeGIrqClr = 0x1FF;
    JPE_REG_W_CMDQ(pJpeReg, nBaseAddr, 0x1D, pJpeReg->uReg1d.nReg1d);
    pJpeReg->uReg1c.tReg1c.nRegJpeGIrqMask = _HalJpeIrqMaskConvertEnumerate2Real(pJpeReg, 0);
    JPE_REG_W_CMDQ(pJpeReg, nBaseAddr, 0x1C, pJpeReg->uReg1c.nReg1c);

    pJpeReg->uReg00.tReg00.nRegJpeGFrameStartSw = 1;
    JPE_REG_W_CMDQ(pJpeReg, nBaseAddr, 0x00, pJpeReg->uReg00.nReg00);
    pJpeReg->uReg00.tReg00.nRegJpeGFrameStartSw = 0;
    pJpeReg->uReg00.tReg00.nRegJpeGSoftRstz = 0;
    pJpeReg->uReg00.tReg00.nRegJpeGMode = 0;
    JPE_REG_W_CMDQ(pJpeReg, nBaseAddr, 0x00, pJpeReg->uReg00.nReg00);

    /* The reset needs a few cycles */
    JPE_REG_W_CMDQ(pJpeReg, nBaseAddr, 0x00, pJpeReg->uReg00.nReg00);
    JPE_REG_W_CMDQ(pJpeReg, nBaseAddr, 0x00, pJpeReg->uReg00.nReg00);
    JPE_REG_W_CMDQ(pJpeReg, nBaseAddr, 0x00, pJpeReg->uReg00.nReg00);
    JPE_REG_W_CMDQ(pJpeReg, nBaseAddr, 0x00, pJpeReg->uReg00.nReg00);
    pJpeReg->uReg00.tReg00.nRegJpeGSoftRstz = 1;
    JPE_REG_W_CMDQ(pJpeReg, nBaseAddr, 0x00, pJpeReg->uReg00.nReg00);

    pJpeReg->uReg00.nReg00 = JPE_REG_R(nBaseAddr, 0x00);
    pJpeReg->uReg01.nReg01 = JPE_REG_R(nBaseAddr, 0x01);
    pJpeReg->uReg02.nReg02 = JPE_REG_R(nBaseAddr, 0x02);
    pJpeReg->uReg03.nReg03 = JPE_REG_R(nBaseAddr, 0x03);
    pJpeReg->uReg06.nReg06 = JPE_REG_R(nBaseAddr, 0x06);
    pJpeReg->uReg07.nReg07 = JPE_REG_R(nBaseAddr, 0x07);
    pJpeReg->uReg08.nReg08 = JPE_REG_R(nBaseAddr, 0x08);
    pJpeReg->uReg09.nReg09 = JPE_REG_R(nBaseAddr, 0x09);
    pJpeReg->uReg0a.nReg0a = JPE_REG_R(nBaseAddr, 0x0A);
    pJpeReg->uReg0b.nReg0b = JPE_REG_R(nBaseAddr, 0x0B);
    pJpeReg->uReg0c.nReg0c = JPE_REG_R(nBaseAddr, 0x0C);
    pJpeReg->uReg0d.nReg0d = JPE_REG_R(nBaseAddr, 0x0D);
    pJpeReg->uReg0f.nReg0f = JPE_REG_R(nBaseAddr, 0x0F);
    pJpeReg->uReg10.nReg10 = JPE_REG_R(nBaseAddr, 0x10);
    pJpeReg->uReg16.nReg16 = JPE_REG_R(nBaseAddr, 0x16);
    pJpeReg->uReg18.nReg18 = JPE_REG_R(nBaseAddr, 0x18);
    pJpeReg->uReg1c.nReg1c = JPE_REG_R(nBaseAddr, 0x1C);
    pJpeReg->uReg1d.nReg1d = JPE_REG_R(nBaseAddr, 0x1D);
    pJpeReg->uReg1e.nReg1e = JPE_REG_R(nBaseAddr, 0x1E);
    pJpeReg->uReg1f.nReg1f = JPE_REG_R(nBaseAddr, 0x1F);
    pJpeReg->uReg20.nReg20 = JPE_REG_R(nBaseAddr, 0x20);
    pJpeReg->uReg21.nReg21 = JPE_REG_R(nBaseAddr, 0x21);
    pJpeReg->uReg2c.nReg2c = JPE_REG_R(nBaseAddr, 0x2C);
    pJpeReg->uReg2d.nReg2d = JPE_REG_R(nBaseAddr, 0x2D);
    pJpeReg->uReg2e.nReg2e = JPE_REG_R(nBaseAddr, 0x2E);
    pJpeReg->uReg32.nReg32 = JPE_REG_R(nBaseAddr, 0x32);
    pJpeReg->uReg33.nReg33 = JPE_REG_R(nBaseAddr, 0x33);
    pJpeReg->uReg34.nReg34 = JPE_REG_R(nBaseAddr, 0x34);
    pJpeReg->uReg35.nReg35 = JPE_REG_R(nBaseAddr, 0x35);
    pJpeReg->uReg36.nReg36 = JPE_REG_R(nBaseAddr, 0x36);
    pJpeReg->uReg37.nReg37 = JPE_REG_R(nBaseAddr, 0x37);
    pJpeReg->uReg38.nReg38 = JPE_REG_R(nBaseAddr, 0x38);
    pJpeReg->uReg3b.nReg3b = JPE_REG_R(nBaseAddr, 0x3B);
    pJpeReg->uReg3c.nReg3c = JPE_REG_R(nBaseAddr, 0x3C);
    pJpeReg->uReg3d.nReg3d = JPE_REG_R(nBaseAddr, 0x3D);
    pJpeReg->uReg3e.nReg3e = JPE_REG_R(nBaseAddr, 0x3E);
    pJpeReg->uReg42.nReg42 = JPE_REG_R(nBaseAddr, 0x42);
    pJpeReg->uReg44.nReg44 = JPE_REG_R(nBaseAddr, 0x44);
    pJpeReg->uReg45.nReg45 = JPE_REG_R(nBaseAddr, 0x45);
    pJpeReg->uReg48.nReg48 = JPE_REG_R(nBaseAddr, 0x48);
    pJpeReg->uReg49.nReg49 = JPE_REG_R(nBaseAddr, 0x49);
    pJpeReg->uReg4a.nReg4a = JPE_REG_R(nBaseAddr, 0x4A);
    pJpeReg->uReg4b.nReg4b = JPE_REG_R(nBaseAddr, 0x4B);
    pJpeReg->uReg54.nReg54 = JPE_REG_R(nBaseAddr, 0x54);
    pJpeReg->uReg55.nReg55 = JPE_REG_R(nBaseAddr, 0x55);
    pJpeReg->uReg56.nReg56 = JPE_REG_R(nBaseAddr, 0x56);
    pJpeReg->uReg57.nReg57 = JPE_REG_R(nBaseAddr, 0x57);
    pJpeReg->uReg58.nReg58 = JPE_REG_R(nBaseAddr, 0x58);
    pJpeReg->uReg59.nReg59 = JPE_REG_R(nBaseAddr, 0x59);
    pJpeReg->uReg5a.nReg5a = JPE_REG_R(nBaseAddr, 0x5A);
    pJpeReg->uReg5b.nReg5b = JPE_REG_R(nBaseAddr, 0x5B);
    pJpeReg->uReg5c.nReg5c = JPE_REG_R(nBaseAddr, 0x5C);
    pJpeReg->uReg5d.nReg5d = JPE_REG_R(nBaseAddr, 0x5D);
    pJpeReg->uReg5e.nReg5e = JPE_REG_R(nBaseAddr, 0x5E);
    pJpeReg->uReg5f.nReg5f = JPE_REG_R(nBaseAddr, 0x5F);
    pJpeReg->uReg60.nReg60 = JPE_REG_R(nBaseAddr, 0x60);
    pJpeReg->uReg61.nReg61 = JPE_REG_R(nBaseAddr, 0x61);
    pJpeReg->uReg64.nReg64 = JPE_REG_R(nBaseAddr, 0x64);
    pJpeReg->uReg65.nReg65 = JPE_REG_R(nBaseAddr, 0x65);
    pJpeReg->uReg6a.nReg6a = JPE_REG_R(nBaseAddr, 0x6A);
    pJpeReg->uReg6b.nReg6b = JPE_REG_R(nBaseAddr, 0x6B);
    pJpeReg->uReg6c.nReg6c = JPE_REG_R(nBaseAddr, 0x6C);
    pJpeReg->uReg6e.nReg6e = JPE_REG_R(nBaseAddr, 0x6E);
    pJpeReg->uReg6f.nReg6f = JPE_REG_R(nBaseAddr, 0x6F);
    pJpeReg->uReg70.nReg70 = JPE_REG_R(nBaseAddr, 0x70);
    pJpeReg->uReg71.nReg71 = JPE_REG_R(nBaseAddr, 0x71);
    pJpeReg->uReg72.nReg72 = JPE_REG_R(nBaseAddr, 0x72);
    pJpeReg->uReg73.nReg73 = JPE_REG_R(nBaseAddr, 0x73);
    pJpeReg->uReg74.nReg74 = JPE_REG_R(nBaseAddr, 0x74);
    pJpeReg->uReg75.nReg75 = JPE_REG_R(nBaseAddr, 0x75);
    pJpeReg->uReg76.nReg76 = JPE_REG_R(nBaseAddr, 0x76);
    pJpeReg->uReg77.nReg77 = JPE_REG_R(nBaseAddr, 0x77);
    pJpeReg->uReg78.nReg78 = JPE_REG_R(nBaseAddr, 0x78);
    pJpeReg->uReg79.nReg79 = JPE_REG_R(nBaseAddr, 0x79);
    pJpeReg->uReg7a.nReg7a = JPE_REG_R(nBaseAddr, 0x7A);
    pJpeReg->uReg7b.nReg7b = JPE_REG_R(nBaseAddr, 0x7B);
    pJpeReg->uReg7c.nReg7c = JPE_REG_R(nBaseAddr, 0x7C);
    pJpeReg->uReg7d.nReg7d = JPE_REG_R(nBaseAddr, 0x7D);

    if (_HalJpeSetQTable(nBaseAddr, pJpeReg, pYQTable, pCQTable, 64))
    {
        VEN_ERR("HalJpeSetQTable fail, y_table=%p, c_table=%p\n", pYQTable, pCQTable);
        VEN_ERR("pJpeHalHandle->nBaseAddr=0x%x, tJpeReg=%p\n", nBaseAddr, pJpeReg);
        return JPE_IOC_RET_BAD_QTABLE;
    }

    pJpeReg->uReg3b.tReg3b.nRegJpeObufHwEn = 0;
    JPE_REG_W_MULTI(pJpeReg, nBaseAddr, 0x3B, pJpeReg->uReg3b.nReg3b);

    _HalJpeSetOutBuf(nBaseAddr, pJpeReg, pJpeHalOutBufCfg);
    memcpy(&tCurrentOutBufCfg, pJpeHalOutBufCfg, sizeof(JpeOutBufCfg_t));
    memcpy(pJpeCurrOutBufCfg, pJpeHalOutBufCfg, sizeof(JpeOutBufCfg_t));
    pJpeCurrOutBufCfg->nOutBufPhyAddr -= pJpeCurrOutBufCfg->nHeaderLen;

    pJpeReg->uReg1d.nReg1d = JPE_REG_R(nBaseAddr, 0x1D);
    pJpeReg->uReg1d.tReg1d.nRegJpeGIrqClr = _HalJpeIrqMaskConvertEnumerate2Real(pJpeReg, JPE_HAL_IRQ_ALL);
    JPE_REG_W_MULTI(pJpeReg, nBaseAddr, 0x1D, pJpeReg->uReg1d.nReg1d);
    pJpeReg->uReg1d.nReg1d = JPE_REG_R(nBaseAddr, 0x1D);

    pJpeReg->uReg01.tReg01.nRegJpeGPicWidth = ((pJpeHalHandle->nWidth + 15) >> 4) << 4;
    pJpeReg->uReg02.tReg02.nRegJpeGPicHeight = (pJpeHalHandle->nRawFormat == JPE_RAW_NV12 || pJpeHalHandle->nRawFormat == JPE_RAW_NV21)
                                                   ? ((pJpeHalHandle->nHeight + 15) >> 4) << 4
                                                   : ((pJpeHalHandle->nHeight + 7) >> 3) << 3;
    pJpeReg->uReg5e.tReg5e.nRegGJpeYPitch = (pJpeHalHandle->nPitchWidth + 15) >> 4;
    pJpeReg->uReg5e.tReg5e.nRegGJpeCPitch = (pJpeHalHandle->nPitchWidth + 15) >> 4;
    pJpeReg->uReg62.tReg62.nRegJpeGYPitchMsb = ((pJpeHalHandle->nPitchWidth + 15) >> 4) >> 8;
    pJpeReg->uReg62.tReg62.nRegJpeGCPitchMsb = ((pJpeHalHandle->nPitchWidth + 15) >> 4) >> 8;
    JPE_REG_W_MULTI(pJpeReg, nBaseAddr, 0x01, pJpeReg->uReg01.nReg01);
    JPE_REG_W_MULTI(pJpeReg, nBaseAddr, 0x02, pJpeReg->uReg02.nReg02);
    JPE_REG_W_MULTI(pJpeReg, nBaseAddr, 0x5E, pJpeReg->uReg5e.nReg5e);
    JPE_REG_W_MULTI(pJpeReg, nBaseAddr, 0x62, pJpeReg->uReg62.nReg62);

    pJpeReg->uReg7c.tReg7c.nRegJpeMiuSel = pJpeHalHandle->miuidx;
    JPE_REG_W_MULTI(pJpeReg, nBaseAddr, 0x7C, pJpeReg->uReg7c.nReg7c);

    pJpeReg->uReg00.tReg00.nRegJpeGEncMode = 0;
    pJpeReg->uReg00.tReg00.nRegJpeGDctOnlyEn = 0;
    JPE_REG_W_MULTI(pJpeReg, nBaseAddr, 0x00, pJpeReg->uReg00.nReg00);

    switch (pJpeHalHandle->nRawFormat)
    {
        case JPE_RAW_YUYV:
            pJpeReg->uReg00.tReg00.nRegJpeGEncFormat = 1;
            pJpeReg->uReg5f.tReg5f.nRegSJpeYuvldrCWwap = 0;
            break;
        case JPE_RAW_YVYU:
            pJpeReg->uReg00.tReg00.nRegJpeGEncFormat = 1;
            pJpeReg->uReg5f.tReg5f.nRegSJpeYuvldrCWwap = 1;
            break;
        case JPE_RAW_NV12:
            pJpeReg->uReg00.tReg00.nRegJpeGEncFormat = 0;
            pJpeReg->uReg5f.tReg5f.nRegSJpeYuvldrCWwap = 0;
            break;
        case JPE_RAW_NV21:
            pJpeReg->uReg00.tReg00.nRegJpeGEncFormat = 0;
            pJpeReg->uReg5f.tReg5f.nRegSJpeYuvldrCWwap = 1;
            break;
        default:
            break;
    }

    if (pJpeHalHandle->nInBufMode == VENC_INPUT_IMI || pJpeHalHandle->nInBufMode == VENC_INPUT_EMI)
    {
        pJpeReg->uReg5f.tReg5f.nRegSJpeYuvldrImiEn = 1;
        switch (pJpeHalHandle->nRawFormat)
        {
            case JPE_RAW_YUYV:
            case JPE_RAW_YVYU:
                pJpeReg->uReg7d.nReg7d = 0;
                break;
            case JPE_RAW_NV12:
            case JPE_RAW_NV21:
                pJpeReg->uReg7d.nReg7d = 1;
                break;
            default:
                break;
        }
    }
    else
    {
        pJpeReg->uReg5f.tReg5f.nRegSJpeYuvldrImiEn = 0;
        pJpeReg->uReg7d.nReg7d = 0x8000;
    }
    JPE_REG_W_MULTI(pJpeReg, nBaseAddr, 0x7D, pJpeReg->uReg7d.nReg7d);
    JPE_REG_W_MULTI(pJpeReg, nBaseAddr, 0x00, pJpeReg->uReg00.nReg00);
    JPE_REG_W_MULTI(pJpeReg, nBaseAddr, 0x5F, pJpeReg->uReg5f.nReg5f);

    pJpeReg->uReg18.tReg18.nRegJpeGJpeBuffermode = 1;
    JPE_REG_W_MULTI(pJpeReg, nBaseAddr, 0x18, pJpeReg->uReg18.nReg18);

    _HalJpeSetInBuf(pJpeHalHandle, (pJpeInBufCfg)&pJpeHalHandle->tJpeHalInBufCfg);
    memcpy(pJpeCurrInBufCfg, &pJpeHalHandle->tJpeHalInBufCfg, sizeof(JpeInBufCfg_t));

    if (pJpeHalHandle->nRestartInterval)
    {
        pJpeReg->uReg37.tReg37.nRegJpeSRstEn = 1;
        pJpeReg->uReg37.tReg37.nRegJpeSRstMcuCntLow = pJpeHalHandle->nRestartInterval;
        JPE_REG_W_MULTI(pJpeReg, nBaseAddr, 0x37, pJpeReg->uReg37.nReg37);
        pJpeReg->uReg38.tReg38.nRegJpeSRstMcuCntHigh = pJpeHalHandle->nRestartInterval >> 15;
        pJpeReg->uReg38.tReg38.nRegJpeSRstIrqEn = 0;
        JPE_REG_W_MULTI(pJpeReg, nBaseAddr, 0x38, pJpeReg->uReg38.nReg38);
    }
    else
    {
        pJpeReg->uReg37.tReg37.nRegJpeSRstEn = 0;
        pJpeReg->uReg37.tReg37.nRegJpeSRstMcuCntLow = 0;
        JPE_REG_W_MULTI(pJpeReg, nBaseAddr, 0x37, pJpeReg->uReg37.nReg37);
        pJpeReg->uReg38.tReg38.nRegJpeSRstMcuCntHigh = 0;
        pJpeReg->uReg38.tReg38.nRegJpeSRstIrqEn = 0;
        JPE_REG_W_MULTI(pJpeReg, nBaseAddr, 0x38, pJpeReg->uReg38.nReg38);
    }

    pJpeReg->uReg61.tReg61.nRegJpeSYuvldrImiBound = 1;
    JPE_REG_W_MULTI(pJpeReg, nBaseAddr, 0x61, pJpeReg->uReg61.nReg61);

    if (pIos->eJpeIMIEMIEncMode == JPE_IMI_EMI_NORMAL_MODE)
    {
        pJpeReg->uReg65.tReg65.nRegAutoMod = 0;
        pJpeReg->uReg65.tReg65.nRegAutoFstMod = 0;
        pJpeReg->uReg65.tReg65.nRegAuto1stFstMod = 0;
        pJpeReg->uReg65.tReg65.nRegDbBufMod = 0;
        pJpeReg->uReg65.tReg65.nRegRingBufMod = 0;
        pJpeReg->uReg65.tReg65.nRegAutoRstCnt = 0x3F;
    }
    else if (pIos->eJpeIMIEMIEncMode == JPE_IMI_EMI_DOUBLE_BUF_MODE)
    {
        pJpeReg->uReg65.tReg65.nRegAutoMod = 1;
        pJpeReg->uReg65.tReg65.nRegAutoFstMod = 1;
        pJpeReg->uReg65.tReg65.nRegAuto1stFstMod = 0;
        pJpeReg->uReg65.tReg65.nRegDbBufMod = 1;
        pJpeReg->uReg65.tReg65.nRegRingBufMod = 0;
        pJpeReg->uReg65.tReg65.nRegAutoRstCnt = 0x3F;
    }
    else if (pIos->eJpeIMIEMIEncMode == JPE_IMI_EMI_ONEFRAME_MODE)
    {
        pJpeReg->uReg65.tReg65.nRegAutoMod = 1;
        pJpeReg->uReg65.tReg65.nRegAutoFstMod = 0;
        pJpeReg->uReg65.tReg65.nRegAuto1stFstMod = 1;
        pJpeReg->uReg65.tReg65.nRegDbBufMod = 0;
        pJpeReg->uReg65.tReg65.nRegRingBufMod = 0;
        pJpeReg->uReg65.tReg65.nRegAutoRstCnt = 0x3F;
    }
    pJpeReg->uReg65.tReg65.nRegImiEmiSw = (pJpeHalHandle->nInBufMode == VENC_INPUT_EMI) ? 1 : 0;
    JPE_REG_W_MULTI(pJpeReg, nBaseAddr, 0x65, pJpeReg->uReg65.nReg65);

    pJpeReg->uReg1c.tReg1c.nRegJpeGIrqMask = _HalJpeIrqMaskConvertEnumerate2Real(pJpeReg, 0);
    JPE_REG_W_MULTI(pJpeReg, nBaseAddr, 0x1C, pJpeReg->uReg1c.nReg1c);

    pJpeReg->uReg00.tReg00.nRegJpeGFrameIdx = pJpeHalHandle->tJpeHalInBufCfg.uFrameIdx;
    pJpeReg->uReg00.tReg00.nRegJpeGFrameStartSw = 1;

    /* an interrupt from before this start is not this picture's */
    spin_lock_irqsave(&pIos->tIrqLock, nFlags);
    if (_HalJpeGetIrq(nBaseAddr))
        _HalJpeClearIrq(nBaseAddr, &pIos->tJpeReg, JPE_HAL_IRQ_ALL);
    pIos->bRunning = 1;
    JPE_REG_W_MULTI(pJpeReg, nBaseAddr, 0x00, pJpeReg->uReg00.nReg00);
    spin_unlock_irqrestore(&pIos->tIrqLock, nFlags);
    pJpeReg->uReg00.tReg00.nRegJpeGFrameStartSw = 0;

    VEN_DBG("[out] %s\n", __func__);

    return JPE_IOC_RET_SUCCESS;
}

static JPE_IOC_RET_STATUS_e _IsrFunc(void *pIosIn, int msk)
{
    JpeIos_t *pIos = (JpeIos_t *)pIosIn;
    u32 nBaseAddr = pIos->nBaseAddr;
    u32 nEncodeSize = 0;
    JpeReg_t *pJpeReg = &pIos->tJpeReg;
    unsigned long nFlags;

    spin_lock_irqsave(&pIos->tIrqLock, nFlags);
    if (!pIos->bRunning || !_HalJpeGetIrq(nBaseAddr))
    {
        /* _EncFire may have cleared it just now: leave the new picture's alone */
        if (!pIos->bRunning)
            _HalJpeClearIrq(nBaseAddr, pJpeReg, JPE_HAL_IRQ_ALL);
        spin_unlock_irqrestore(&pIos->tIrqLock, nFlags);
        return JPE_IOC_RET_FAIL;
    }

    VEN_DBG("Interrupt: 0x%x\n", _HalJpeGetIrq(nBaseAddr));

    if (pIos->nTotalEncodeSize == 0)
        nEncodeSize = pIos->nHeaderLen;

    nEncodeSize += _HalJpeGetOutputByteSize(pIos);
    pIos->nEncodeSize = nEncodeSize;

    if (_HalJpeGetIrqCheck(nBaseAddr, pJpeReg, JPE_HAL_IRQ_BSPOBUF0_FULL))
    {
        _HalJpeClearIrq(nBaseAddr, pJpeReg, JPE_HAL_IRQ_BSPOBUF0_FULL);
        if (tCurrentOutBufCfg.nPartialNotifySize)
        {
            if (tCurrentOutBufCfg.nPartialOffset == 0)
                pIos->nTotalEncodeSize = nEncodeSize;
            else
                pIos->nTotalEncodeSize += nEncodeSize;

            if (tCurrentOutBufCfg.notifyFunc)
                tCurrentOutBufCfg.notifyFunc(tCurrentOutBufCfg.nOutBufPhyAddr - tCurrentOutBufCfg.nHeaderLen,
                                             tCurrentOutBufCfg.nPartialOffset, _HalJpePartialSize(&tCurrentOutBufCfg), 0);

            tCurrentOutBufCfg.nPartialOffset += tCurrentOutBufCfg.nPartialNotifySize;
            if (_HalJpePartialSize(&tCurrentOutBufCfg))
            {
                pIos->eJpeDevStatus = CODEC_STATE_BUSY;
                _HalJpeSetOutBuf(nBaseAddr, pJpeReg, &tCurrentOutBufCfg);
            }
            else
            {
                VEN_WRN("0 full %x  %x  %x  %p\n", pIos->nEncodeSize, pIos->nTotalEncodeSize, tCurrentOutBufCfg.nOutBufSize,
                        (void *)tCurrentOutBufCfg.nOutBufPhyAddr);
                pIos->eJpeDevStatus = CODEC_STATE_OUTBUF_FULL;
            }
        }
        else
        {
            pIos->nTotalEncodeSize += nEncodeSize;
            VEN_WRN("0 full %x  %x  %x  %p\n", pIos->nEncodeSize, pIos->nTotalEncodeSize, tCurrentOutBufCfg.nOutBufSize,
                    (void *)tCurrentOutBufCfg.nOutBufPhyAddr);
            pIos->eJpeDevStatus = CODEC_STATE_OUTBUF_FULL;
        }
    }
    else if (_HalJpeGetIrqCheck(nBaseAddr, pJpeReg, JPE_HAL_IRQ_BSPOBUF1_FULL))
    {
        _HalJpeClearIrq(nBaseAddr, pJpeReg, JPE_HAL_IRQ_BSPOBUF1_FULL);
        VEN_ERR("1 full!\n");
        pIos->eJpeDevStatus = CODEC_STATE_OUTBUF_FULL;
    }
    else if (_HalJpeGetIrqCheck(nBaseAddr, pJpeReg, JPE_HAL_IRQ_IMI_OVERFLOW))
    {
        VEN_ERR("IMI OFlow\n");
        _HalJpeClearIrq(nBaseAddr, pJpeReg, JPE_HAL_IRQ_IMI_OVERFLOW);
        pIos->eJpeDevStatus = CODEC_STATE_RING_FULL;
    }
    else if (_HalJpeGetIrqCheck(nBaseAddr, pJpeReg, JPE_HAL_IRQ_FRAME_DONE))
    {
        if (tCurrentOutBufCfg.nPartialNotifySize)
        {
            if (tCurrentOutBufCfg.nPartialOffset == 0)
                pIos->nTotalEncodeSize = nEncodeSize;
            else
                pIos->nTotalEncodeSize += nEncodeSize;

            if (tCurrentOutBufCfg.notifyFunc)
                tCurrentOutBufCfg.notifyFunc(tCurrentOutBufCfg.nOutBufPhyAddr - tCurrentOutBufCfg.nHeaderLen,
                                             tCurrentOutBufCfg.nPartialOffset, nEncodeSize, 1);
        }
        else
            pIos->nTotalEncodeSize += nEncodeSize;

        pIos->eJpeDevStatus = CODEC_STATE_DONE;
        _HalJpeClearIrq(nBaseAddr, pJpeReg, JPE_HAL_IRQ_FRAME_DONE);
        _HalJpeResetFrameIndex(nBaseAddr, pJpeReg);
        pIos->bRunning = 0;
    }
    else
    {
        u16 nIrq = _HalJpeGetIrq(nBaseAddr);

        _HalJpeClearIrq(nBaseAddr, pJpeReg, JPE_HAL_IRQ_ALL);
        pIos->eJpeDevStatus = CODEC_STATE_OTHERS;
        VEN_ERR("ErrIrq:0x%x Sz:%d Sts:%d\n", nIrq, pIos->nTotalEncodeSize, pIos->eJpeDevStatus);
    }

    VEN_DBG("Interrupt: %X  size:%d ejpeDevStatus:%d\n", _HalJpeGetIrq(nBaseAddr), pIos->nTotalEncodeSize, pIos->eJpeDevStatus);
    spin_unlock_irqrestore(&pIos->tIrqLock, nFlags);

    return JPE_IOC_RET_SUCCESS;
}

static JPE_IOC_RET_STATUS_e _IrqMask(void *pIosIn, int nMask)
{
    JpeIos_t *pIos = (JpeIos_t *)pIosIn;
    u32 nBaseAddr = pIos->nBaseAddr;
    JpeReg_t *pJpeReg = &pIos->tJpeReg;

    _HalJpeClearIrq(nBaseAddr, pJpeReg, nMask);
    _HalJpeSetIrqMask(nBaseAddr, pJpeReg, nMask);

    return JPE_IOC_RET_SUCCESS;
}

static JPE_IOC_RET_STATUS_e _AddOutBuff(void *pIosIn, u32 phyBuffAddr, u32 phyBuffSize)
{
    JpeIos_t *pIos = (JpeIos_t *)pIosIn;
    u32 nBaseAddr = pIos->nBaseAddr;
    JpeReg_t *pJpeReg = &pIos->tJpeReg;
    JpeOutBufCfg_t *pJpeHalOutBufCfg = &pIos->tJpeHalOutBufCfg;

    pJpeHalOutBufCfg->nOutBufPhyAddr = phyBuffAddr;
    pJpeHalOutBufCfg->nOutBufSize = phyBuffSize;
    _HalJpeSetOutBuf(nBaseAddr, pJpeReg, pJpeHalOutBufCfg);
    memcpy(&tCurrentOutBufCfg, pJpeHalOutBufCfg, sizeof(JpeOutBufCfg_t));

    return JPE_IOC_RET_SUCCESS;
}

static JPE_IOC_RET_STATUS_e _EncCancel(void *pIosIn)
{
    JpeIos_t *pIos = (JpeIos_t *)pIosIn;
    JpeReg_t *pJpeReg = &pIos->tJpeReg;
    u32 nBaseAddr = pIos->nBaseAddr;
    unsigned long nFlags;

    spin_lock_irqsave(&pIos->tIrqLock, nFlags);
    if (pIos->bRunning)
    {
        _HalJpeResetFrameIndex(nBaseAddr, pJpeReg);
        _HalJpeStop(pIos);
    }
    spin_unlock_irqrestore(&pIos->tIrqLock, nFlags);

    return JPE_IOC_RET_SUCCESS;
}

JpeIosCB_t *JpeIosAcquire(char *tags)
{
    JpeIos_t *pIos = NULL;

    if (tags)
    {
        pIos = MEM_CALLC(1, sizeof(JpeIos_t));
        if (pIos)
        {
            JpeIosCB_t *mios = &pIos->mios;

            mios->release = _Release;
            mios->setBank = _SetBank;
            mios->encFire = _EncFire;
            mios->isrFunc = _IsrFunc;
            mios->irqMask = _IrqMask;
            mios->addOutBuff = _AddOutBuff;
            mios->encCancel = _EncCancel;

            memset(&pIos->tJpeReg, 0, sizeof(JpeReg_t));
            spin_lock_init(&pIos->tIrqLock);
            pIos->eJpeIMIEMIEncMode = JPE_IMI_EMI_NORMAL_MODE;
            pIos->eJpeOutBufOdr = JPE_OUTPUTMOD_BUF_0;
        }
    }

    return (JpeIosCB_t *)pIos;
}
