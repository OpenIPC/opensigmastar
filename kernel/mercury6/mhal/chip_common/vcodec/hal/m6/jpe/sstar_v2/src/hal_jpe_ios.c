#include "../inc/hal_jpe_defs.h"
#include "cam_os_wrapper.h"
#include "../../../../../drv/common/inc/drv_venc_sys.h"
#include "../../../common/inc/mhve_def.h"
#include "../inc/hal_jpe_ios.h"
#include "../../../../common/inc/hal_math.h"
#include <linux/string.h>

#define VEN_ERR(fmt, args...)                                                              \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level >= 0)                                   \
            CamOsPrintf("[ven-e][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define VEN_WRN(fmt, args...)                                                              \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level > 0)                                    \
            CamOsPrintf("[ven-w][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define VEN_KMSG(fmt, args...)                                                                  \
    do                                                                                          \
    {                                                                                           \
        if (ven_log_filters[ven_log_tag].log_level > 1)                                         \
            CamOsPrintf("[ven-w][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args);      \
        else if (ven_log_filters[ven_log_tag].log_level == 1)                                   \
            CamOsPrintf("\0017[ven-k][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define VEN_INFO(fmt, args...)                                                             \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level > 2)                                    \
            CamOsPrintf("[ven-i][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define VEN_DBG(fmt, args...)                                                              \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level > 3)                                    \
            CamOsPrintf("[ven-d][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define MEM_CALLOC(n, s)            \
    ({                              \
        ven_mem_allc_release_cnt++; \
        CamOsMemCalloc(n, s);       \
    })

#define MEM_FREE(p)                 \
    do                              \
    {                               \
        CamOsMemRelease(p);         \
        ven_mem_allc_release_cnt--; \
    } while (0)

#define TIME_OUT_CNT 10

#define JPE_REG_R(base, reg)                                  \
    ({                                                        \
        u16 val = *(volatile u16 *)((base) + ((reg) << 2));   \
        val;                                                  \
    })

#define JPE_REG_W(base, reg, value) (*(volatile u16 *)((base) + ((reg) << 2)) = (value))

#define JPE_REG_W_CMDQ_MASK(base, reg, value, wmask)                                         \
    do                                                                                       \
    {                                                                                        \
        ushort val = (value);                                                                \
        int offset = (reg) << 2;                                                             \
        if (pJpeTable->regs == NULL || !pJpeTable->regs->bCmdqEnable)                        \
            *(volatile u16 *)((base) + offset) = val;                                        \
        else                                                                                 \
            pJpeTable->regs->pCmdqBuf[pJpeTable->regs->uCmdqCount++] =                       \
                ((uint64)(wmask) << 48) | ((uint64)val << 32) | ((uint64)(base) + offset);   \
    } while (0)

#define JPE_REG_W_CMDQ(base, reg, value) JPE_REG_W_CMDQ_MASK(base, reg, value, 0)

#define JPE_REG_W_MULTI(base, reg, value)                                                    \
    do                                                                                       \
    {                                                                                        \
        ushort val = (value);                                                                \
        int offset = (reg) << 2;                                                             \
        if (pJpeTable->regs == NULL || !pJpeTable->regs->bCmdqEnable)                        \
            *(volatile u16 *)((base) + offset) = val;                                        \
        else                                                                                 \
        {                                                                                    \
            pJpeTable->regs->uCmdqMutiCount++;                                               \
            pJpeTable->regs->pCmdqBuf[pJpeTable->regs->uCmdqCount++] =                       \
                ((uint64)val << 32) | ((((base) + offset) & 0xFFFFFF) >> 1);                 \
        }                                                                                    \
    } while (0)

#define JPE_QUEUE_LIST_ENTRY(ptr, type, member) container_of(ptr, type, member)

#define JPE_QUEUE_LIST_FOR_EACH_ENTRY(pos, head, member)                       \
    for (pos = JPE_QUEUE_LIST_ENTRY((head)->pNext, typeof(*pos), member);      \
         &pos->member != (head);                                               \
         pos = JPE_QUEUE_LIST_ENTRY(pos->member.pNext, typeof(*pos), member))

#define JPE_QUEUE_LIST_FOR_EACH_ENTRY_SAFE(pos, n, head, member)               \
    for (pos = JPE_QUEUE_LIST_ENTRY((head)->pNext, typeof(*pos), member),      \
        n = JPE_QUEUE_LIST_ENTRY(pos->member.pNext, typeof(*pos), member);     \
         &pos->member != (head);                                               \
         pos = n, n = JPE_QUEUE_LIST_ENTRY(n->member.pNext, typeof(*n), member))

static u16 _HalJpeIrqMaskConvertEnumerate2Real(JpeTable_t *pJpeTable, JpeHalIrqEvent_e mask);
static inline JpeHalIrqEvent_e _HalJpeIrqMaskConvertReal2Enumerate(JpeTable_t *pJpeTable, u16 mask);
static JpeHalIrqEvent_e _HalJpeGetIrqCheck(u32 uBaseAddr, JpeTable_t *pJpeTable, JpeHalIrqEvent_e mask);
static void _HalJpeClearIrq(u32 uBaseAddr, JpeTable_t *pJpeTable, JpeHalIrqEvent_e nMask);
static inline int _HalJpeResetFrameIndex(u32 uBaseAddr, JpeTable_t *pJpeTable);
static inline u16 _HalJpeGetIrq(u32 uBaseAddr);
static inline u32 _HalJpeGetOutputByteSize(JpeIos_t *pJpeIos);
static int __HalJpeSetOutBuf(u32 uBaseAddr, JpeTable_t *pJpeTable, u32 addr, u32 id);
static int _HalJpeSetOutBuf(u32 uBaseAddr, JpeTable_t *pJpeTable, JpeOutBufCfg_t *pOutBufCfg);
static int _HalJpeQTableEntryRead(JpeTable_t *pJpeTable, u32 uBaseAddr, u16 index, u8 *value);
static int _HalJpeQTableEntryWrite(JpeTable_t *pJpeTable, u32 uBaseAddr, u16 index, u8 value);
static inline int _HalJpeSetQTable(u32 uBaseAddr, JpeTable_t *pJpeTable, const u8 *q_table_y, const u8 *q_table_c, u32 size);
static inline int _HalJpeResetEngine(u32 uBaseAddr, JpeTable_t *pJpeTable, uint8 bInternalReset);
static inline int _Release(void *pJpeIosHandle);
static int _SetBank(void *pJpeIosHandle, JpeRegIndex_t *pReg);
static int _EncFire(void *pJpeIosHandle, void *pJob);
static int _IsrFunc(void *pJpeIosHandle, void *mask);
static int _AddOutBuff(void *pJpeIosHandle, u32 phyBuffAddr, u32 phyBuffSize);
static int _EncCancel(void *pJpeIosHandle);
static int _EncQ2DoneQ(void *pJpeIosHandle);
static int _EncDone(void *pJpeIosHandle, u32 uCtxId, JpeBitstreamInfo_t *pJpeBitStrmInfo);
static codec_status_e _CheckStatus(void *pJpeIosHandle, u32 uCtxId, JpeIosInfo_t *pIosInfo);
JpeIosCB_t *JpeIosAcquire(char *tags);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE_IOS;

static u16 _HalJpeIrqMaskConvertEnumerate2Real(JpeTable_t *pJpeTable, JpeHalIrqEvent_e mask)
{
    u16 real_mask = (u16)(mask & 0xFFFF);

    if (mask & JPE_HAL_IRQ_TXIP_TIMEOUT && !pJpeTable->uReg73.tReg73.reg_jpe_g_vs_irq_en)
    {
        real_mask |= 0x0010;
    }

    if (mask & JPE_HAL_IRQ_VS && pJpeTable->uReg73.tReg73.reg_jpe_g_vs_irq_en)
    {
        real_mask |= 0x0010;
    }

    if (mask & JPE_HAL_IRQ_NET_TRIGGER && !pJpeTable->uReg73.tReg73.reg_jpe_g_row_down_irq_en)
    {
        real_mask |= 0x0040;
    }

    if (mask & JPE_HAL_IRQ_VIU_ROW_DONE && pJpeTable->uReg73.tReg73.reg_jpe_g_row_down_irq_en)
    {
        real_mask |= 0x0040;
    }

    return real_mask;
}

static inline JpeHalIrqEvent_e _HalJpeIrqMaskConvertReal2Enumerate(JpeTable_t *pJpeTable, u16 mask)
{
    JpeHalIrqEvent_e enumerate = (u16)(mask & 0xFFAF);

    if (mask & 0x0010 && !pJpeTable->uReg73.tReg73.reg_jpe_g_vs_irq_en)
    {
        enumerate |= JPE_HAL_IRQ_TXIP_TIMEOUT;
    }

    if (mask & 0x0010 && pJpeTable->uReg73.tReg73.reg_jpe_g_vs_irq_en)
    {
        enumerate |= JPE_HAL_IRQ_VS;
    }

    if (mask & 0x0040 && !pJpeTable->uReg73.tReg73.reg_jpe_g_row_down_irq_en)
    {
        enumerate |= JPE_HAL_IRQ_NET_TRIGGER;
    }

    if (mask & 0x0040 && pJpeTable->uReg73.tReg73.reg_jpe_g_row_down_irq_en)
    {
        enumerate |= JPE_HAL_IRQ_VIU_ROW_DONE;
    }

    return enumerate;
}

static JpeHalIrqEvent_e _HalJpeGetIrqCheck(u32 uBaseAddr, JpeTable_t *pJpeTable, JpeHalIrqEvent_e mask)
{
    u16 reg_value;

    reg_value = JPE_REG_R(uBaseAddr, 0x1e);
    return _HalJpeIrqMaskConvertReal2Enumerate(pJpeTable, reg_value) & mask;
}

static void _HalJpeClearIrq(u32 uBaseAddr, JpeTable_t *pJpeTable, JpeHalIrqEvent_e nMask)
{
    pJpeTable->uReg1d.nReg1d = JPE_REG_R(uBaseAddr, 0x1d);

    pJpeTable->uReg1d.tReg1d.reg_jpe_g_irq_clr = _HalJpeIrqMaskConvertEnumerate2Real(pJpeTable, nMask);
    JPE_REG_W(uBaseAddr, 0x1d, pJpeTable->uReg1d.tReg1d.reg_jpe_g_irq_clr);
    pJpeTable->uReg1d.nReg1d = JPE_REG_R(uBaseAddr, 0x1d);
}

static inline int _HalJpeResetFrameIndex(u32 uBaseAddr, JpeTable_t *pJpeTable)
{
    pJpeTable->uReg5f.nReg5f = JPE_REG_R(uBaseAddr, 0x5f);

    if (pJpeTable->uReg5f.tReg5f.reg_jpe_s_yuvldr_imi_en)
    {
        pJpeTable->uReg00.nReg00 = JPE_REG_R(uBaseAddr, 0x00);

        pJpeTable->uReg00.tReg00.reg_jpe_g_frame_start_sw = 0;
        pJpeTable->uReg00.tReg00.reg_jpe_g_frame_idx = 0xF;

        JPE_REG_W(uBaseAddr, 0x00, pJpeTable->uReg00.nReg00);
        pJpeTable->uReg00.nReg00 = JPE_REG_R(uBaseAddr, 0x00);
    }

    return 0;
}

static inline u16 _HalJpeGetIrq(u32 uBaseAddr)
{
    return JPE_REG_R(uBaseAddr, 0x1e);
}

static inline u32 _HalJpeGetOutputByteSize(JpeIos_t *pJpeIos)
{
    u16 u16Reg1, u16Reg2, u16Reg3;
    u32 wptr, oBufSadr;
    u16 u16Reg;
    u32 uBaseAddr = pJpeIos->uBaseAddr;
    JpeTable_t *pJpeTable = &pJpeIos->tJpeTable;

    u16Reg = JPE_REG_R(uBaseAddr, 0x3b);
    pJpeTable->uReg3b.nReg3b = u16Reg;
    pJpeTable->uReg3b.tReg3b.reg_jpe_s_obuf_adr_rchk_en = 1;
    pJpeTable->uReg3b.tReg3b.reg_jpe_s_obuf_adr_rchk_sel = 0;

    JPE_REG_W(uBaseAddr, 0x3b, pJpeTable->uReg3b.nReg3b);
    u16Reg1 = JPE_REG_R(uBaseAddr, 0x44);
    u16Reg2 = JPE_REG_R(uBaseAddr, 0x45);
    oBufSadr = ((u16Reg2 << 16) | u16Reg1) << 2;

    pJpeTable->uReg3b.tReg3b.reg_jpe_s_obuf_adr_rchk_en = 0;
    JPE_REG_W(uBaseAddr, 0x3b, pJpeTable->uReg3b.nReg3b);
    u16Reg1 = JPE_REG_R(uBaseAddr, 0x44);
    u16Reg2 = JPE_REG_R(uBaseAddr, 0x45);
    wptr = ((u16Reg2 << 16) | u16Reg1) << 2;

    u16Reg3 = JPE_REG_R(uBaseAddr, 0x42);

    u16Reg3 &= 3;
    u16Reg3 += 1;

    return wptr - oBufSadr + u16Reg3;
}

static int __HalJpeSetOutBuf(u32 uBaseAddr, JpeTable_t *pJpeTable, u32 addr, u32 id)
{
    pJpeTable->uReg3c.tReg3c.reg_jpe_s_obuf_adr_low = (addr >> 2) & 0xFFFF;
    pJpeTable->uReg3d.tReg3d.reg_jpe_s_obuf_adr_high = addr >> (2 + 16);
    pJpeTable->uReg3d.tReg3d.reg_jpe_s_obuf_id = id;

    JPE_REG_W_MULTI(uBaseAddr, 0x3c, pJpeTable->uReg3c.nReg3c);
    JPE_REG_W_MULTI(uBaseAddr, 0x3d, pJpeTable->uReg3d.nReg3d);

    pJpeTable->uReg3e.tReg3e.reg_jpe_s_obuf_write_id_adr = 1;

    JPE_REG_W_MULTI(uBaseAddr, 0x3e, pJpeTable->uReg3e.nReg3e);

    return 0;
}

static int _HalJpeSetOutBuf(u32 uBaseAddr, JpeTable_t *pJpeTable, JpeOutBufCfg_t *pOutBufCfg)
{
    pJpeTable->uReg3b.tReg3b.reg_jpe_s_bsp_fdc_offset = 0;
    pJpeTable->uReg3b.tReg3b.reg_jpe_s_obuf_hw_en = 0;
    pJpeTable->uReg3b.tReg3b.reg_jpe_s_obuf_set_adr = 0;
    pJpeTable->uReg3b.tReg3b.reg_jpe_s_obuf_toggle_obuf0_status = 0;
    pJpeTable->uReg3b.tReg3b.reg_jpe_s_obuf_toggle_obuf1_status = 0;

    pJpeTable->uReg3b.tReg3b.reg_jpe_s_obuf_update_adr = 1;
    JPE_REG_W_MULTI(uBaseAddr, 0x3b, pJpeTable->uReg3b.nReg3b);
    pJpeTable->uReg3b.tReg3b.reg_jpe_s_obuf_update_adr = 0;

    __HalJpeSetOutBuf(uBaseAddr, pJpeTable, pOutBufCfg->tCurOutBuf.uMiuAddr, 0);
    __HalJpeSetOutBuf(uBaseAddr, pJpeTable, pOutBufCfg->tCurOutBuf.uMiuAddr + pOutBufCfg->tCurOutBuf.uBufSize - 1, 1);

    pJpeTable->uReg3b.tReg3b.reg_jpe_s_obuf_set_adr = 1;
    JPE_REG_W_MULTI(uBaseAddr, 0x3b, pJpeTable->uReg3b.nReg3b);
    pJpeTable->uReg3b.tReg3b.reg_jpe_s_obuf_set_adr = 0;

    pJpeTable->uReg3b.tReg3b.reg_jpe_s_obuf_update_adr = 1;
    JPE_REG_W_MULTI(uBaseAddr, 0x3b, pJpeTable->uReg3b.nReg3b);
    pJpeTable->uReg3b.tReg3b.reg_jpe_s_obuf_update_adr = 0;

    return 0;
}

static int _HalJpeQTableEntryRead(JpeTable_t *pJpeTable, u32 uBaseAddr, u16 index, u8 *value)
{
    int retry = TIME_OUT_CNT;

    pJpeTable->uReg49.tReg49.reg_jpe_s_tbc_rw = 0;
    pJpeTable->uReg48.tReg48.reg_jpe_s_tbc_en = 1;
    pJpeTable->uReg49.tReg49.reg_jpe_s_tbc_adr = index;

    JPE_REG_W_CMDQ(uBaseAddr, 0x49, pJpeTable->uReg49.nReg49);
    JPE_REG_W_CMDQ(uBaseAddr, 0x48, pJpeTable->uReg48.nReg48);
    pJpeTable->uReg48.tReg48.reg_jpe_s_tbc_en = 0;

    while (retry-- > 0)
    {
        pJpeTable->uReg49.nReg49 = JPE_REG_R(uBaseAddr, 0x49);
        if (pJpeTable->uReg49.tReg49.reg_jpe_s_tbc_done)
        {
            pJpeTable->uReg49.tReg49.reg_jpe_s_tbc_done_clr = 1;
            JPE_REG_W_CMDQ(uBaseAddr, 0x49, pJpeTable->uReg49.nReg49);
            pJpeTable->uReg49.tReg49.reg_jpe_s_tbc_done_clr = 0;

            *value = JPE_REG_R(uBaseAddr, 0x4b);
            break;
        }
    }

    return retry;
}

static int _HalJpeQTableEntryWrite(JpeTable_t *pJpeTable, u32 uBaseAddr, u16 index, u8 value)
{
    int retry = TIME_OUT_CNT;
    u16 mask = 0x3;

    pJpeTable->uReg4a.tReg4a.reg_jpe_s_tbc_wdata = value;
    pJpeTable->uReg49.tReg49.reg_jpe_s_tbc_rw = 1;
    pJpeTable->uReg48.tReg48.reg_jpe_s_tbc_en = 1;
    pJpeTable->uReg49.tReg49.reg_jpe_s_tbc_adr = index;

    JPE_REG_W_CMDQ(uBaseAddr, 0x4a, pJpeTable->uReg4a.nReg4a);
    JPE_REG_W_CMDQ(uBaseAddr, 0x49, pJpeTable->uReg49.nReg49);
    JPE_REG_W_CMDQ(uBaseAddr, 0x48, pJpeTable->uReg48.nReg48);
    pJpeTable->uReg48.tReg48.reg_jpe_s_tbc_en = 0;

    if (pJpeTable->regs->bCmdqEnable)
    {
        pJpeTable->uReg49.tReg49.reg_jpe_s_tbc_done = 1;
        JPE_REG_W_CMDQ_MASK(uBaseAddr, 0x49, pJpeTable->uReg49.nReg49, mask);

        pJpeTable->uReg49.tReg49.reg_jpe_s_tbc_done = 0;
        pJpeTable->uReg49.tReg49.reg_jpe_s_tbc_done_clr = 1;
        JPE_REG_W_CMDQ(uBaseAddr, 0x49, pJpeTable->uReg49.nReg49);
        pJpeTable->uReg49.tReg49.reg_jpe_s_tbc_done_clr = 0;
    }
    else
    {
        while (retry-- > 0)
        {
            pJpeTable->uReg49.nReg49 = JPE_REG_R(uBaseAddr, 0x49);
            if (pJpeTable->uReg49.tReg49.reg_jpe_s_tbc_done)
            {
                pJpeTable->uReg49.tReg49.reg_jpe_s_tbc_done_clr = 1;
                JPE_REG_W_CMDQ(uBaseAddr, 0x49, pJpeTable->uReg49.nReg49);
                pJpeTable->uReg49.tReg49.reg_jpe_s_tbc_done_clr = 0;
                break;
            }
        }
    }

    return retry;
}

static inline int _HalJpeSetQTable(u32 uBaseAddr, JpeTable_t *pJpeTable, const u8 *q_table_y, const u8 *q_table_c, u32 size)
{
    u8 value_w, value_r;
    int i, retry, ret = 0;

    pJpeTable->uReg03.tReg03.reg_jpe_g_tbc_mode = 0;
    JPE_REG_W_CMDQ(uBaseAddr, 0x03, pJpeTable->uReg03.nReg03);

    for (i = 0; i < size; i++)
    {
        if (!pJpeTable->regs->bCmdqEnable)
        {
            retry = TIME_OUT_CNT;
            while (retry-- > 0)
            {
                value_w = q_table_y[((i & 0x7) << 3) | (i >> 3)];

                if (_HalJpeQTableEntryWrite(pJpeTable, uBaseAddr, i, value_w) <= 0)
                {
                    ret = -1;
                    goto RETURN;
                }

                if (_HalJpeQTableEntryRead(pJpeTable, uBaseAddr, i, &value_r) <= 0)
                {
                    ret = -1;
                    goto RETURN;
                }

                if (value_r == value_w)
                    break;
            }
        }
        else
        {
            value_w = q_table_y[((i & 0x7) << 3) | (i >> 3)];
            _HalJpeQTableEntryWrite(pJpeTable, uBaseAddr, i, value_w);
        }
    }

    for (i = 0; i < size; i++)
    {
        if (!pJpeTable->regs->bCmdqEnable)
        {
            retry = TIME_OUT_CNT;
            while (retry-- > 0)
            {
                value_w = q_table_c[((i & 0x7) << 3) | (i >> 3)];

                if (_HalJpeQTableEntryWrite(pJpeTable, uBaseAddr, i + 64, value_w) <= 0)
                {
                    ret = -1;
                    goto RETURN;
                }

                if (_HalJpeQTableEntryRead(pJpeTable, uBaseAddr, i + 64, &value_r) <= 0)
                {
                    ret = -1;
                    goto RETURN;
                }

                if (value_r == value_w)
                    break;
            }
        }
        else
        {
            value_w = q_table_c[((i & 0x7) << 3) | (i >> 3)];
            _HalJpeQTableEntryWrite(pJpeTable, uBaseAddr, i + 64, value_w);
        }
    }

    pJpeTable->uReg2c.tReg2c.reg_jpe_s_quan_idx_last = size;
    pJpeTable->uReg2c.tReg2c.reg_jpe_s_quan_idx_swlast = (size < 63) ? 1 : 0;
    JPE_REG_W_CMDQ(uBaseAddr, 0x2c, pJpeTable->uReg2c.nReg2c);

RETURN:
    pJpeTable->uReg03.tReg03.reg_jpe_g_tbc_mode = 1;
    JPE_REG_W_CMDQ(uBaseAddr, 0x03, pJpeTable->uReg03.nReg03);

    return ret;
}

static inline int _HalJpeResetEngine(u32 uBaseAddr, JpeTable_t *pJpeTable, uint8 bInternalReset)
{
    pJpeTable->uReg00.tReg00.reg_jpe_g_frame_start_sw = 1;
    JPE_REG_W_CMDQ(uBaseAddr, 0x00, pJpeTable->uReg00.nReg00);
    pJpeTable->uReg00.tReg00.reg_jpe_g_frame_start_sw = 0;

    if (bInternalReset)
    {
        pJpeTable->uReg18.tReg18.reg_jpe_g_viu_soft_rstz = 0;
        JPE_REG_W_CMDQ(uBaseAddr, 0x18, pJpeTable->uReg18.nReg18);
    }

    pJpeTable->uReg00.tReg00.reg_jpe_g_mode = 0;
    pJpeTable->uReg00.tReg00.reg_jpe_g_soft_rstz = 0;
    JPE_REG_W_CMDQ(uBaseAddr, 0x00, pJpeTable->uReg00.nReg00);
    JPE_REG_W_CMDQ(uBaseAddr, 0x00, pJpeTable->uReg00.nReg00);
    JPE_REG_W_CMDQ(uBaseAddr, 0x00, pJpeTable->uReg00.nReg00);
    JPE_REG_W_CMDQ(uBaseAddr, 0x00, pJpeTable->uReg00.nReg00);
    JPE_REG_W_CMDQ(uBaseAddr, 0x00, pJpeTable->uReg00.nReg00);
    pJpeTable->uReg00.tReg00.reg_jpe_g_soft_rstz = 1;
    JPE_REG_W_CMDQ(uBaseAddr, 0x00, pJpeTable->uReg00.nReg00);

    if (bInternalReset)
    {
        pJpeTable->uReg18.tReg18.reg_jpe_g_viu_soft_rstz = 1;
        JPE_REG_W_CMDQ(uBaseAddr, 0x18, pJpeTable->uReg18.nReg18);
    }

    return 0;
}

static inline int _Release(void *pJpeIosHandle)
{
    JpeIosCB_t *pJpeIosCB = (JpeIosCB_t *)pJpeIosHandle;
    JpeIos_t *pJpeIos = (JpeIos_t *)pJpeIosCB;
    JpeTable_t *pJpeTable = &pJpeIos->tJpeTable;

    if (pJpeIos)
    {
        pJpeTable->uReg7f.tReg7f.reg_jpe_sf_enc_num = 0;
        pJpeTable->uReg7f.tReg7f.reg_jpe_sf_coding_flag = 0;
        JPE_REG_W(pJpeIos->uBaseAddr, 0x7f, pJpeTable->uReg7f.nReg7f);

        MEM_FREE(pJpeIos);
    }

    return 0;
}

static int _SetBank(void *pJpeIosHandle, JpeRegIndex_t *pReg)
{
    JpeIosCB_t *pJpeIosCB = (JpeIosCB_t *)pJpeIosHandle;
    int err = 0;
    JpeIos_t *pJpeIos = (JpeIos_t *)pJpeIosCB;
    JpeTable_t *pJpeTable = &pJpeIos->tJpeTable;

    if ((!pJpeIos) || (!pReg))
        return -1;

    switch (pReg->i_id)
    {
        case 0:
            pJpeIos->uBaseAddr = (u32)pReg->base;
            break;
        default:
            err = -1;
            break;
    }

    pJpeTable->uReg7f.tReg7f.reg_jpe_sf_enc_num = 0;
    pJpeTable->uReg7f.tReg7f.reg_jpe_sf_coding_flag = 0;

    JPE_REG_W(pJpeIos->uBaseAddr, 0x7f, pJpeTable->uReg7f.nReg7f);

    return err;
}

static int _EncFire(void *pJpeIosHandle, void *pJob)
{
    JpeIosCB_t *pJpeIosCB = (JpeIosCB_t *)pJpeIosHandle;
    JpeIos_t *pJpeIos = (JpeIos_t *)pJpeIosCB;
    JpeReg_t *pJpeReg = (JpeReg_t *)pJob;
    JpeTable_t *pJpeTable = &pJpeReg->tJpeTable;
    u32 uBaseAddr = pJpeIos->uBaseAddr;
    input_mode_e eInBufMode = pJpeReg->pEncQ->tInBufCfg.eInBufMode;

    pJpeIos->bCmdqEnable = pJpeReg->pEncQ->bCmdqEnable;
    pJpeIos->bDumpRegEnable = (pJpeReg->pEncQ->pDumpReg != NULL);

    VEN_DBG("CtxId %x, pEncQ %p, pDumpReg %p\n", pJpeReg->pEncQ->uCtxId, pJpeReg->pEncQ,
            pJpeReg->pEncQ->pDumpReg->tBuffer.pVirAddr);

    CamOsSpinLockIrqSave(&pJpeIos->tQueueSpinLock);
    JPE_QUEUE_LIST_ADD_TAIL(&pJpeReg->pEncQ->node, &pJpeIos->tEncodingQueue);
    CamOsSpinUnlockIrqRestore(&pJpeIos->tQueueSpinLock);

    pJpeTable->uReg26.tReg26.reg_jpe_g_cmq_irq_force = 0;

    pJpeTable->uReg1d.tReg1d.reg_jpe_g_irq_clr = 0x7FF;
    pJpeTable->uReg23.tReg23.reg_jpe_g_cmq_irq_clr = 0x7FF;

    JPE_REG_W_CMDQ(uBaseAddr, 0x26, pJpeTable->uReg26.nReg26);
    JPE_REG_W_CMDQ(uBaseAddr, 0x1d, pJpeTable->uReg1d.nReg1d);
    JPE_REG_W_CMDQ(uBaseAddr, 0x23, pJpeTable->uReg23.nReg23);

    _HalJpeResetEngine(uBaseAddr, pJpeTable, eInBufMode == VENC_INPUT_IMI);

    if (_HalJpeSetQTable(uBaseAddr, pJpeTable, pJpeReg->pYQTable, pJpeReg->pCQTable, 64) != 0)
    {
        VEN_ERR("HalJpeSetQTable fail, y_table=%p, c_table=%p\n", pJpeReg->pYQTable, pJpeReg->pCQTable);
        return -1;
    }

    JPE_REG_W_MULTI(uBaseAddr, 0x52, pJpeTable->uReg52.nReg52);
    JPE_REG_W_MULTI(uBaseAddr, 0x53, pJpeTable->uReg53.nReg53);

    JPE_REG_W_MULTI(uBaseAddr, 0x3b, pJpeTable->uReg3b.nReg3b);

    _HalJpeSetOutBuf(uBaseAddr, pJpeTable, &pJpeReg->pEncQ->tOutBufCfg);

    pJpeTable->uReg1d.nReg1d = JPE_REG_R(uBaseAddr, 0x1d);
    pJpeTable->uReg1d.tReg1d.reg_jpe_g_irq_clr = _HalJpeIrqMaskConvertEnumerate2Real(pJpeTable, JPE_HAL_IRQ_ALL);
    JPE_REG_W_MULTI(uBaseAddr, 0x1d, pJpeTable->uReg1d.nReg1d);
    pJpeTable->uReg1d.nReg1d = JPE_REG_R(uBaseAddr, 0x1d);

    JPE_REG_W_MULTI(uBaseAddr, 0x01, pJpeTable->uReg01.nReg01);
    JPE_REG_W_MULTI(uBaseAddr, 0x02, pJpeTable->uReg02.nReg02);
    JPE_REG_W_MULTI(uBaseAddr, 0x5e, pJpeTable->uReg5e.nReg5e);
    JPE_REG_W_MULTI(uBaseAddr, 0x62, pJpeTable->uReg62.nReg62);

    JPE_REG_W_MULTI(uBaseAddr, 0x63, pJpeTable->uReg63.nReg63);

    JPE_REG_W_MULTI(uBaseAddr, 0x7c, pJpeTable->uReg7c.nReg7c);

    JPE_REG_W_MULTI(uBaseAddr, 0x7d, pJpeTable->uReg7d.nReg7d);
    JPE_REG_W_MULTI(uBaseAddr, 0x00, pJpeTable->uReg00.nReg00);
    JPE_REG_W_MULTI(uBaseAddr, 0x5f, pJpeTable->uReg5f.nReg5f);
    JPE_REG_W_MULTI(uBaseAddr, 0x18, pJpeTable->uReg18.nReg18);

    JPE_REG_W_MULTI(uBaseAddr, 0x06, pJpeTable->uReg06.nReg06);
    JPE_REG_W_MULTI(uBaseAddr, 0x07, pJpeTable->uReg07.nReg07);
    JPE_REG_W_MULTI(uBaseAddr, 0x0a, pJpeTable->uReg0a.nReg0a);
    JPE_REG_W_MULTI(uBaseAddr, 0x0b, pJpeTable->uReg0b.nReg0b);

    JPE_REG_W_MULTI(uBaseAddr, 0x37, pJpeTable->uReg37.nReg37);
    JPE_REG_W_MULTI(uBaseAddr, 0x38, pJpeTable->uReg38.nReg38);
    JPE_REG_W_MULTI(uBaseAddr, 0x61, pJpeTable->uReg61.nReg61);

    JPE_REG_W_MULTI(uBaseAddr, 0x12, pJpeTable->uReg12.nReg12);
    JPE_REG_W_MULTI(uBaseAddr, 0x13, pJpeTable->uReg13.nReg13);
    JPE_REG_W_MULTI(uBaseAddr, 0x14, pJpeTable->uReg14.nReg14);
    JPE_REG_W_MULTI(uBaseAddr, 0x15, pJpeTable->uReg15.nReg15);
    JPE_REG_W_MULTI(uBaseAddr, 0x19, pJpeTable->uReg19.nReg19);
    JPE_REG_W_MULTI(uBaseAddr, 0x1a, pJpeTable->uReg1a.nReg1a);
    JPE_REG_W_MULTI(uBaseAddr, 0x11, pJpeTable->uReg11.nReg11);

    JPE_REG_W_MULTI(uBaseAddr, 0x5f, pJpeTable->uReg5f.nReg5f);

    JPE_REG_W_MULTI(uBaseAddr, 0x6a, pJpeTable->uReg6a.nReg6a);

    pJpeTable->uReg7f.tReg7f.reg_jpe_sf_enc_num = pJpeIos->uEncodeNum;
    pJpeTable->uReg7f.tReg7f.reg_jpe_sf_coding_flag = 1;
    pJpeReg->pEncQ->uCurEncodeNum = pJpeIos->uEncodeNum++;
    if (pJpeIos->uEncodeNum == 0)
        pJpeIos->uEncodeNum = 1;
    JPE_REG_W_MULTI(uBaseAddr, 0x7f, pJpeTable->uReg7f.nReg7f);

    pJpeTable->uReg22.tReg22.reg_jpe_g_cmq_irq_mask =
        _HalJpeIrqMaskConvertEnumerate2Real(pJpeTable, JPE_HAL_IRQ_ALL & ~JPE_HAL_IRQ_FRAME_DONE);
    JPE_REG_W_MULTI(uBaseAddr, 0x22, pJpeTable->uReg22.nReg22);

    pJpeTable->uReg00.tReg00.reg_jpe_g_frame_start_sw = 1;
    JPE_REG_W_MULTI(uBaseAddr, 0x00, pJpeTable->uReg00.nReg00);
    pJpeTable->uReg00.tReg00.reg_jpe_g_frame_start_sw = 0;

    return 0;
}

static int _IsrFunc(void *pJpeIosHandle, void *mask)
{
    JpeIosCB_t *pJpeIosCB = (JpeIosCB_t *)pJpeIosHandle;
    JpeIos_t *pJpeIos = (JpeIos_t *)pJpeIosCB;
    u32 uBaseAddr = pJpeIos->uBaseAddr;
    JpeEncQ_t *pEncQ = NULL, *pTempEncQ;
    u32 nEncodeSize;
    JpeTable_t *pJpeTable = &pJpeIos->tJpeTable;
    JpeIrqInfo_t *pIrqInfo = &pJpeIos->tIrqInfo;
    u16 uDevEncNum;
    u8 bDevEncoding;

    if (!_HalJpeGetIrqCheck(uBaseAddr, pJpeTable, JPE_HAL_IRQ_ALL))
    {
        pIrqInfo->eJpeDevStatus = CODEC_STATE_DONE;
        VEN_ERR("isr out for cmdq\n");
        return 0;
    }

    uDevEncNum = JPE_REG_R(pJpeIos->uBaseAddr, 0x7f);
    bDevEncoding = uDevEncNum >> 8;
    uDevEncNum = uDevEncNum & 0xFF;

    CamOsSpinLockIrqSave(&pJpeIos->tQueueSpinLock);

    if (JPE_QUEUE_LIST_EMPTY(&pJpeIos->tEncodingQueue))
    {
        JPE_REG_W(uBaseAddr, 0x20, 0);
        _HalJpeClearIrq(uBaseAddr, pJpeTable, JPE_HAL_IRQ_ALL);
        pIrqInfo->eJpeDevStatus = CODEC_STATE_DONE;
        VEN_INFO("isr out for empty Q\n");
        goto ISR_RETURN;
    }

    nEncodeSize = _HalJpeGetOutputByteSize(pJpeIos);

    VEN_INFO("Interrupt: 0x%x 0x%x\n", _HalJpeGetIrq(uBaseAddr), uDevEncNum);

    if (_HalJpeGetIrqCheck(uBaseAddr, pJpeTable, JPE_HAL_IRQ_IMI_OVERFLOW))
    {
        VEN_WRN("IMI OFlow\n");
        _HalJpeClearIrq(uBaseAddr, pJpeTable, JPE_HAL_IRQ_IMI_OVERFLOW);
        pIrqInfo->eJpeDevStatus = CODEC_STATE_RING_FULL;

        JPE_QUEUE_LIST_FOR_EACH_ENTRY(pTempEncQ, &pJpeIos->tEncodingQueue, node)
        {
            if (pTempEncQ->uCurEncodeNum == uDevEncNum
                || pTempEncQ->uCurEncodeNum == ((uDevEncNum == 1) ? 0xFF : (uDevEncNum - 1)))
            {
                VEN_ERR("drop isr ctx%u, num %u\n", pTempEncQ->uCtxId, pTempEncQ->uCurEncodeNum);
                pTempEncQ->bDroped = 1;
            }
        }

        JPE_QUEUE_LIST_FOR_EACH_ENTRY(pTempEncQ, &pJpeIos->tEncDoneQueue, node)
        {
            if (pTempEncQ->uCurEncodeNum == uDevEncNum
                || pTempEncQ->uCurEncodeNum == ((uDevEncNum == 1) ? 0xFF : (uDevEncNum - 1)))
            {
                VEN_ERR("drop isr ctx%u, num %u\n", pTempEncQ->uCtxId, pTempEncQ->uCurEncodeNum);
                pTempEncQ->bDroped = 1;
            }
        }
    }
    else if (_HalJpeGetIrqCheck(uBaseAddr, pJpeTable, JPE_HAL_IRQ_FRAME_DONE))
    {
        JPE_REG_W(uBaseAddr, 0x20, 0);
        _HalJpeClearIrq(uBaseAddr, pJpeTable, JPE_HAL_IRQ_FRAME_DONE);

        if (pJpeIos->bCmdqEnable)
        {
            uDevEncNum = JPE_REG_R(pJpeIos->uBaseAddr, 0x7f);
            bDevEncoding = uDevEncNum >> 8;
            uDevEncNum = uDevEncNum & 0xFF;
            if (bDevEncoding)
                uDevEncNum--;
        }
        else
        {
            pJpeTable->uReg7f.tReg7f.reg_jpe_sf_enc_num = uDevEncNum;
            pJpeTable->uReg7f.tReg7f.reg_jpe_sf_coding_flag = 0;
            JPE_REG_W(pJpeIos->uBaseAddr, 0x7f, pJpeTable->uReg7f.nReg7f);
        }

        JPE_QUEUE_LIST_FOR_EACH_ENTRY(pTempEncQ, &pJpeIos->tEncodingQueue, node)
        {
            VEN_INFO("done isr encQnum %u, reg num %u, encoding %u\n", pTempEncQ->uCurEncodeNum, uDevEncNum, bDevEncoding);
            if (pTempEncQ->uCurEncodeNum == uDevEncNum)
            {
                pEncQ = pTempEncQ;
                break;
            }
        }

        JPE_QUEUE_LIST_FOR_EACH_ENTRY(pTempEncQ, &pJpeIos->tEncDoneQueue, node)
        {
            VEN_INFO("done isr encQnum %u, reg num %u, encoding %u\n", pTempEncQ->uCurEncodeNum, uDevEncNum, bDevEncoding);
            if (pTempEncQ->uCurEncodeNum == uDevEncNum)
            {
                pEncQ = pTempEncQ;
                break;
            }
        }

        if (pEncQ == NULL)
        {
            pIrqInfo->eJpeDevStatus = CODEC_STATE_DONE;
            pIrqInfo->u32CtxId = 0xFFFFFFFF;
            pIrqInfo->uOutputSize = 0;
            pIrqInfo->uHeaderLen = 0;
            VEN_INFO("isr done out for num(%u) miss match\n", uDevEncNum);
            goto ISR_RETURN;
        }

        if (pEncQ->uTotalEncodeSize == 0)
            nEncodeSize += pEncQ->uHeaderLen;

        if (!pJpeIos->bDumpRegEnable)
            pEncQ->uTotalEncodeSize += nEncodeSize;

        pIrqInfo->u32CtxId = pEncQ->uCtxId;
        pIrqInfo->uHeaderLen = pEncQ->uHeaderLen;
        memcpy(&pIrqInfo->tInBufCfg, &pEncQ->tInBufCfg, sizeof(JpeInBufCfg_t));
        pIrqInfo->tOutBufCfg = pEncQ->tOutBufCfg;
        pIrqInfo->uOutputSize = nEncodeSize;
        pIrqInfo->eJpeDevStatus = CODEC_STATE_DONE;
    }
    else if (_HalJpeGetIrqCheck(uBaseAddr, pJpeTable, JPE_HAL_IRQ_BSPOBUF0_FULL))
    {
        _HalJpeClearIrq(uBaseAddr, pJpeTable, JPE_HAL_IRQ_BSPOBUF0_FULL);

        JPE_QUEUE_LIST_FOR_EACH_ENTRY(pTempEncQ, &pJpeIos->tEncodingQueue, node)
        {
            VEN_INFO("full isr encQnum %u, reg num %u, encoding %u\n", pTempEncQ->uCurEncodeNum, uDevEncNum, bDevEncoding);
            if (pTempEncQ->uCurEncodeNum == uDevEncNum)
            {
                pEncQ = pTempEncQ;
                break;
            }
        }

        if (pEncQ == NULL)
        {
            pIrqInfo->eJpeDevStatus = CODEC_STATE_OTHERS;
            VEN_WRN("isr full0 out for num(%u) miss match\n", uDevEncNum);
            goto ISR_RETURN;
        }

        if (pEncQ->uTotalEncodeSize == 0)
            nEncodeSize += pEncQ->uHeaderLen;
        pEncQ->uTotalEncodeSize += nEncodeSize;
        pIrqInfo->uHeaderLen = pEncQ->uHeaderLen;
        memcpy(&pIrqInfo->tInBufCfg, &pEncQ->tInBufCfg, sizeof(JpeInBufCfg_t));
        pIrqInfo->tOutBufCfg = pEncQ->tOutBufCfg;
        pIrqInfo->uOutputSize = nEncodeSize;
        pIrqInfo->u32CtxId = pEncQ->uCtxId;
        pIrqInfo->eJpeDevStatus = CODEC_STATE_OUTBUF_FULL;
        VEN_KMSG("Outputbuf0 full! \n");
    }
    else if (_HalJpeGetIrqCheck(uBaseAddr, pJpeTable, JPE_HAL_IRQ_BSPOBUF1_FULL))
    {
        _HalJpeClearIrq(uBaseAddr, pJpeTable, JPE_HAL_IRQ_BSPOBUF1_FULL);
        VEN_KMSG("Outputbuf1 full!\n");
        pIrqInfo->eJpeDevStatus = CODEC_STATE_OUTBUF_FULL;
    }
    else if (_HalJpeGetIrqCheck(uBaseAddr, pJpeTable, JPE_HAL_IRQ_BSPOBUF_RST0))
    {
        _HalJpeClearIrq(uBaseAddr, pJpeTable, JPE_HAL_IRQ_BSPOBUF_RST0);

        JPE_QUEUE_LIST_FOR_EACH_ENTRY(pTempEncQ, &pJpeIos->tEncodingQueue, node)
        {
            VEN_INFO("rst isr encQnum %u, reg num %u, encoding %u\n", pTempEncQ->uCurEncodeNum, uDevEncNum, bDevEncoding);
            if (pTempEncQ->uCurEncodeNum == uDevEncNum)
            {
                pEncQ = pTempEncQ;
                break;
            }
        }

        if (pEncQ == NULL)
        {
            pIrqInfo->eJpeDevStatus = CODEC_STATE_OTHERS;
            VEN_WRN("isr rst0 out for num(%u) miss match\n", uDevEncNum);
            goto ISR_RETURN;
        }

        if (pEncQ->uTotalEncodeSize == 0)
            nEncodeSize += pEncQ->uHeaderLen;
        pEncQ->uTotalEncodeSize += nEncodeSize;
        pIrqInfo->uHeaderLen = pEncQ->uHeaderLen;
        memcpy(&pIrqInfo->tInBufCfg, &pEncQ->tInBufCfg, sizeof(JpeInBufCfg_t));
        pIrqInfo->u32CtxId = pEncQ->uCtxId;
        pIrqInfo->tOutBufCfg = pEncQ->tOutBufCfg;
        pIrqInfo->uOutputSize = nEncodeSize;
        pIrqInfo->eJpeDevStatus = CODEC_STATE_SLICE_DONE;
    }
    else
    {
        u16 nIrq;
        nIrq = _HalJpeGetIrq(uBaseAddr);
        _HalJpeClearIrq(uBaseAddr, pJpeTable, JPE_HAL_IRQ_ALL);
        pIrqInfo->eJpeDevStatus = CODEC_STATE_OTHERS;
        VEN_KMSG("ErrIrq:0x%x Sz:%d Sts:%d\n", nIrq, nEncodeSize, pIrqInfo->eJpeDevStatus);
    }

ISR_RETURN:
    CamOsSpinUnlockIrqRestore(&pJpeIos->tQueueSpinLock);

    return 0;
}

static int _AddOutBuff(void *pJpeIosHandle, u32 phyBuffAddr, u32 phyBuffSize)
{
    JpeIosCB_t *pJpeIosCB = (JpeIosCB_t *)pJpeIosHandle;
    JpeIos_t *pJpeIos = (JpeIos_t *)pJpeIosCB;
    JpeOutBufCfg_t tOutBufCfg;
    JpeEncQ_t *pEncQ = NULL, *pFoundEncQ = NULL;
    JpeTable_t *pJpeTable;
    u32 uBaseAddr;
    u16 uDevEncNum;
    u8 bDevEncoding;

    if (!pJpeIos || !pJpeIos->uBaseAddr)
    {
        VEN_ERR("JpeIos 0x%x uBaseAddr 0x%x, error address", (u32)pJpeIos, pJpeIos ? pJpeIos->uBaseAddr : 0);
        return -1;
    }

    uBaseAddr = pJpeIos->uBaseAddr;
    pJpeTable = &pJpeIos->tJpeTable;

    uDevEncNum = JPE_REG_R(uBaseAddr, 0x7f);
    bDevEncoding = uDevEncNum >> 8;
    uDevEncNum = uDevEncNum & 0xFF;

    if (!bDevEncoding)
    {
        VEN_ERR("Add buf when hw idle!\n");
        return -1;
    }

    CamOsSpinLockIrqSave(&pJpeIos->tQueueSpinLock);

    JPE_QUEUE_LIST_FOR_EACH_ENTRY(pEncQ, &pJpeIos->tEncodingQueue, node)
    {
        if (pEncQ->uCurEncodeNum == uDevEncNum)
        {
            pFoundEncQ = pEncQ;
            break;
        }
    }

    if (pFoundEncQ)
    {
        pFoundEncQ->tOutBufCfg.tCurOutBuf.uMiuAddr = phyBuffAddr;
        pFoundEncQ->tOutBufCfg.tCurOutBuf.uBufSize = phyBuffSize;
    }

    CamOsSpinUnlockIrqRestore(&pJpeIos->tQueueSpinLock);

    tOutBufCfg.tCurOutBuf.uMiuAddr = phyBuffAddr;
    tOutBufCfg.tCurOutBuf.uBufSize = phyBuffSize;

    _HalJpeSetOutBuf(uBaseAddr, pJpeTable, &tOutBufCfg);

    return 0;
}

static int _EncCancel(void *pJpeIosHandle)
{
    JpeIosCB_t *pJpeIosCB = (JpeIosCB_t *)pJpeIosHandle;
    JpeIos_t *pJpeIos = (JpeIos_t *)pJpeIosCB;
    JpeTable_t *pJpeTable = &pJpeIos->tJpeTable;
    u32 uBaseAddr = pJpeIos->uBaseAddr;
    JpeEncQ_t *pEncQ = NULL;
    int ret = -1;
    u16 uDevEncNum;
    u8 bDevEncoding;

    uDevEncNum = JPE_REG_R(uBaseAddr, 0x7f);
    bDevEncoding = uDevEncNum >> 8;

    if (!bDevEncoding)
    {
        VEN_WRN("cancel with hw idle\n");
        return 0;
    }

    CamOsSpinLockIrqSave(&pJpeIos->tQueueSpinLock);

    if (!JPE_QUEUE_LIST_EMPTY(&pJpeIos->tEncodingQueue)
        && (pEncQ = JPE_QUEUE_LIST_ENTRY(pJpeIos->tEncodingQueue.pNext, JpeEncQ_t, node)) != NULL)
    {
        if (pJpeIos->bCmdqEnable)
        {
            JpeDumpReg_t *pstDumpReg = pEncQ->pDumpReg ? (JpeDumpReg_t *)pEncQ->pDumpReg->tBuffer.pVirAddr : NULL;
            if (!pstDumpReg || !pEncQ->pDumpReg->tBuffer.uBufSize)
                pEncQ->bDroped = 1;

            pJpeTable->uReg26.tReg26.reg_jpe_g_cmq_irq_force =
                _HalJpeIrqMaskConvertEnumerate2Real(pJpeTable, JPE_HAL_IRQ_FRAME_DONE);
            JPE_REG_W_CMDQ(uBaseAddr, 0x26, pJpeTable->uReg26.nReg26);
        }
        else
        {
            _HalJpeResetFrameIndex(uBaseAddr, pJpeTable);
            pEncQ->bDroped = 1;
            pJpeTable->uReg7f.tReg7f.reg_jpe_sf_enc_num = uDevEncNum;
            pJpeTable->uReg7f.tReg7f.reg_jpe_sf_coding_flag = 0;
            JPE_REG_W(pJpeIos->uBaseAddr, 0x7f, pJpeTable->uReg7f.nReg7f);
        }

        ret = 0;
    }
    else
    {
        VEN_DBG("%s, encodingQueue empty", __func__);
    }

    CamOsSpinUnlockIrqRestore(&pJpeIos->tQueueSpinLock);

    return ret;
}

static int _EncQ2DoneQ(void *pJpeIosHandle)
{
    JpeIosCB_t *pJpeIosCB = (JpeIosCB_t *)pJpeIosHandle;
    JpeIos_t *pJpeIos = (JpeIos_t *)pJpeIosCB;
    JpeEncQ_t *pEncQ, *pTempEncQ;
    u16 uDevEncNum;
    u8 bDevEncoding, bEncNumOverFlow;

    uDevEncNum = JPE_REG_R(pJpeIos->uBaseAddr, 0x7f);
    bDevEncoding = uDevEncNum >> 8;
    uDevEncNum = uDevEncNum & 0xFF;
    if (bDevEncoding)
        uDevEncNum--;

    CamOsSpinLockIrqSave(&pJpeIos->tQueueSpinLock);
    JPE_QUEUE_LIST_FOR_EACH_ENTRY_SAFE(pEncQ, pTempEncQ, &pJpeIos->tEncodingQueue, node)
    {
        bEncNumOverFlow = (iAbs(pEncQ->uCurEncodeNum - uDevEncNum) > 32);

        if ((!bEncNumOverFlow && pEncQ->uCurEncodeNum <= uDevEncNum)
            || (bEncNumOverFlow && pEncQ->uCurEncodeNum > uDevEncNum))
        {
            VEN_INFO("mv uCurEncodeNum %x(%x %x) to done\n", pEncQ->uCurEncodeNum, uDevEncNum, bDevEncoding);
            if (pEncQ->node.pNext)
            {
                JPE_QUEUE_LIST_DEL(&pEncQ->node);
                JPE_QUEUE_LIST_ADD_TAIL(&pEncQ->node, &pJpeIos->tEncDoneQueue);
            }
        }
    }
    CamOsSpinUnlockIrqRestore(&pJpeIos->tQueueSpinLock);

    return 0;
}

static int _EncDone(void *pJpeIosHandle, u32 uCtxId, JpeBitstreamInfo_t *pJpeBitStrmInfo)
{
    JpeIosCB_t *pJpeIosCB = (JpeIosCB_t *)pJpeIosHandle;
    JpeIos_t *pJpeIos = (JpeIos_t *)pJpeIosCB;
    JpeEncQ_t *pEncQ;
    int ret = 0;
    uint8 found = 0;

    _EncQ2DoneQ(pJpeIosHandle);

    CamOsSpinLockIrqSave(&pJpeIos->tQueueSpinLock);
    JPE_QUEUE_LIST_FOR_EACH_ENTRY(pEncQ, &pJpeIos->tEncDoneQueue, node)
    {
        if (pEncQ->uCtxId == uCtxId)
        {
            pJpeBitStrmInfo->uHeaderLen = pEncQ->uHeaderLen;
            pJpeBitStrmInfo->uOutputSize = pEncQ->uTotalEncodeSize;

            {
                JpeDumpReg_t *pstDumpReg = (JpeDumpReg_t *)pEncQ->pDumpReg->tBuffer.pVirAddr;
                if (pstDumpReg && pEncQ->pDumpReg->tBuffer.uBufSize)
                {
                    if (pEncQ->pJpeFlushFunc)
                        pEncQ->pJpeFlushFunc(pstDumpReg, pEncQ->pDumpReg->tBuffer.uBufSize);
                    else
                        CamOsMemFlush(pstDumpReg, pEncQ->pDumpReg->tBuffer.uBufSize);

                    VEN_INFO("_EncDone pEncQ=%p, pstDumpReg=%p, pstDumpReg=0x%x, %x, %x, %x.\n", pEncQ, pstDumpReg,
                             pstDumpReg->u32JpeBufYAddr, pstDumpReg->u32DumpReg.u32Reg, pstDumpReg->u32DmaStartAddr,
                             pstDumpReg->u32BspOutBufWptr);

                    if (pstDumpReg->u32BspOutBufWptr && pstDumpReg->u32DmaStartAddr)
                    {
                        pJpeBitStrmInfo->uOutputSize =
                            (pEncQ->uTotalEncodeSize ? pEncQ->uTotalEncodeSize : pEncQ->uHeaderLen)
                            + (pstDumpReg->u32BspOutBufWptr << 2) - (pstDumpReg->u32DmaStartAddr << 2)
                            + pstDumpReg->u32DumpReg.stReg.u32BspByteIdx + 1;
                    }
                    else
                    {
                        pEncQ->bDroped = 1;
                        VEN_ERR("%s, num%x, dump reg outbuf ptr empty (%x, %x)\n", __func__, pEncQ->uCurEncodeNum,
                                pstDumpReg->u32BspOutBufWptr, pstDumpReg->u32DmaStartAddr);
                    }
                }
            }

            pEncQ->pDumpReg->bUsed = 0;

            pEncQ->bUsed = 0;
            if (pEncQ->bDroped)
            {
                ret = CODEC_STATE_DROP_FRAME;
                VEN_ERR("this Done EncQ need drop\n");
            }

            if (pEncQ->node.pNext)
                JPE_QUEUE_LIST_DEL(&pEncQ->node);

            found = 1;
            break;
        }
    }
    CamOsSpinUnlockIrqRestore(&pJpeIos->tQueueSpinLock);

    if (!found)
    {
        VEN_ERR("not found any done task for inst(%d)\n", uCtxId);
        ret = CODEC_STATE_OTHERS;
    }

    return ret;
}

static codec_status_e _CheckStatus(void *pJpeIosHandle, u32 uCtxId, JpeIosInfo_t *pIosInfo)
{
    JpeIosCB_t *pJpeIosCB = (JpeIosCB_t *)pJpeIosHandle;
    JpeIos_t *pJpeIos = (JpeIos_t *)pJpeIosCB;
    codec_status_e eStatus = CODEC_STATE_IDLE;
    JpeEncQ_t *pEncQ;

    pIosInfo->bDevEncoding = 0;
    pIosInfo->bCtxEncoding = 0;

    pIosInfo->uMbPosX = JPE_REG_R(pJpeIos->uBaseAddr, 0x35) & 0x1FF;
    pIosInfo->uMbPosY = JPE_REG_R(pJpeIos->uBaseAddr, 0x36) & 0x1FF;

    _EncQ2DoneQ(pJpeIosHandle);

    CamOsSpinLockIrqSave(&pJpeIos->tQueueSpinLock);
    JPE_QUEUE_LIST_FOR_EACH_ENTRY(pEncQ, &pJpeIos->tEncodingQueue, node)
    {
        pIosInfo->bDevEncoding = 1;
        if (pEncQ->uCtxId == uCtxId)
        {
            pIosInfo->bCtxEncoding = 1;
            eStatus = CODEC_STATE_BUSY;
            break;
        }
    }

    JPE_QUEUE_LIST_FOR_EACH_ENTRY(pEncQ, &pJpeIos->tEncDoneQueue, node)
    {
        if (pEncQ->uCtxId == uCtxId)
        {
            if (pEncQ->bDroped)
            {
                VEN_DBG("the Done pEncQ need drop\n");
                eStatus = CODEC_STATE_DROP_FRAME;
            }
            else
            {
                eStatus = CODEC_STATE_DONE;
            }
            break;
        }
    }
    CamOsSpinUnlockIrqRestore(&pJpeIos->tQueueSpinLock);

    return eStatus;
}

JpeIosCB_t *JpeIosAcquire(char *tags)
{
    JpeIos_t *pJpeIos = NULL;
    JpeIosCB_t *pJpeIosCB = NULL;

    if (tags)
    {
        pJpeIos = (JpeIos_t *)MEM_CALLOC(1, sizeof(JpeIos_t));

        if (pJpeIos)
        {
            memset(pJpeIos, 0, sizeof(JpeIos_t));

            pJpeIosCB = &pJpeIos->pJpeIosCB;
            pJpeIosCB->release = _Release;
            pJpeIosCB->setBank = _SetBank;
            pJpeIosCB->encFire = _EncFire;
            pJpeIosCB->isrFunc = _IsrFunc;
            pJpeIosCB->addOutBuff = _AddOutBuff;
            pJpeIosCB->encCancel = _EncCancel;
            pJpeIosCB->encDone = _EncDone;
            pJpeIosCB->checkStatus = _CheckStatus;

            pJpeIos->uEncodeNum = 1;

            JPE_QUEUE_INIT_LIST_HEAD(&pJpeIos->tEncodingQueue);
            JPE_QUEUE_INIT_LIST_HEAD(&pJpeIos->tEncDoneQueue);
            CamOsSpinInit(&pJpeIos->tQueueSpinLock);
        }
        else
        {
            VEN_ERR("%s, allc pJpeIos fial\n");
        }
    }

    return pJpeIosCB;
}
