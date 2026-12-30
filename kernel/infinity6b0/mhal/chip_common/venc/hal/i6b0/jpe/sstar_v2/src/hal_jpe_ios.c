#include <linux/string.h>
#include "../inc/hal_jpe_defs.h"
#include "cam_os_wrapper.h"
#include "../../../common/inc/mhve_def.h"
#include "../inc/hal_jpe_ios.h"
#include "../../../../../drv/common/inc/drv_venc_sys.h"
#include "../../../common/inc/hal_math.h"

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

static short unsigned int _HalJpeIrqMaskConvertEnumerate2Real(JpeTable_t *pJpeTable, JpeHalIrqEvent_e mask);
static JpeHalIrqEvent_e _HalJpeGetIrqCheck(unsigned int uBaseAddr, JpeTable_t *pJpeTable, JpeHalIrqEvent_e mask);
static void _HalJpeClearIrq(unsigned int uBaseAddr, JpeTable_t *pJpeTable, JpeHalIrqEvent_e nMask);
static int __HalJpeSetOutBuf(unsigned int uBaseAddr, JpeTable_t *pJpeTable, unsigned int addr, unsigned int id);
static int _HalJpeSetOutBuf(unsigned int uBaseAddr, JpeTable_t *pJpeTable, JpeOutBufCfg_t *pOutBufCfg);
static int _HalJpeQTableEntryRead(JpeTable_t *pJpeTable, unsigned int uBaseAddr, short unsigned int index, short unsigned int *value);
static int _HalJpeQTableEntryWrite(JpeTable_t *pJpeTable, unsigned int uBaseAddr, short unsigned int index, short unsigned int value);
static int _HalJpeSetInBuf(unsigned int uBaseAddr, JpeTable_t *pJpeTable, JpeInBufCfg_t *ptInBufCfg);
static int _HalJpeResetEngine(unsigned int uBaseAddr, JpeTable_t *pJpeTable, bool bInternalReset);
static int _Release(void *pJpeIosHandle);
static int _SetBank(void *pJpeIosHandle, JpeRegIndex_t *pReg);
static int _EncFire(void *pJpeIosHandle, void *pJob);
static int _IsrFunc(void *pJpeIosHandle, void *mask);
static inline int _AddOutBuff(void *pJpeIosHandle, unsigned int phyBuffAddr, unsigned int phyBuffSize);
static int _EncCancel(void *pJpeIosHandle);
static int _EncDone(void *pJpeIosHandle, unsigned int uCtxId, JpeBitstreamInfo_t *pJpeBitStrmInfo);
static codec_status_e _CheckStatus(void *pJpeIosHandle, unsigned int uCtxId, JpeIosInfo_t *pIosInfo);
JpeIosCB_t *JpeIosAcquire(char *tags);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE_IOS;

static short unsigned int _HalJpeIrqMaskConvertEnumerate2Real(JpeTable_t *pJpeTable, JpeHalIrqEvent_e mask)
{
    u16 uVar1;

    uVar1 = (u16)mask;
    if (((int)(mask << 3) < 0) && (-1 < (int)((u32)*(u8 *)((int)&pJpeTable->uReg73 + 1) << 0x1c)))
    {
        uVar1 = uVar1 | 0x10;
    }
    if (((int)(mask << 2) < 0) && ((int)((u32)*(u8 *)((int)&pJpeTable->uReg73 + 1) << 0x1c) < 0))
    {
        uVar1 = uVar1 | 0x10;
    }
    if (((int)(mask << 1) < 0) && (-1 < (int)((u32)*(u8 *)((int)&pJpeTable->uReg73 + 1) << 0x1d)))
    {
        uVar1 = uVar1 | 0x40;
    }
    if (((int)mask < 0) && ((int)((u32)*(u8 *)((int)&pJpeTable->uReg73 + 1) << 0x1d) < 0))
    {
        uVar1 = uVar1 | 0x40;
    }
    return uVar1;
}

static JpeHalIrqEvent_e _HalJpeGetIrqCheck(unsigned int uBaseAddr, JpeTable_t *pJpeTable, JpeHalIrqEvent_e mask)
{
    JpeHalIrqEvent_e JVar1;
    JpeHalIrqEvent_e JVar2;

    JVar2 = (JpeHalIrqEvent_e)*(volatile u16 *)(uBaseAddr + 0x78);
    JVar1 = JVar2 & 0xffffffaf;
    if ((int)(JVar2 << 0x1b) < 0)
    {
        if ((int)((u32)*(u8 *)((int)&pJpeTable->uReg73 + 1) << 0x1c) < 0)
        {
            JVar1 = JVar1 | JPE_HAL_IRQ_VS;
        }
        else
        {
            JVar1 = JVar1 | JPE_HAL_IRQ_TXIP_TIMEOUT;
        }
    }
    if ((int)(JVar2 << 0x19) < 0)
    {
        if ((int)((u32)*(u8 *)((int)&pJpeTable->uReg73 + 1) << 0x1d) < 0)
        {
            JVar1 = JVar1 | JPE_HAL_IRQ_VIU_ROW_DONE;
        }
        else
        {
            JVar1 = JVar1 | JPE_HAL_IRQ_NET_TRIGGER;
        }
    }
    return JVar1 & mask;
}

static void _HalJpeClearIrq(unsigned int uBaseAddr, JpeTable_t *pJpeTable, JpeHalIrqEvent_e nMask)
{
    pJpeTable->uReg1d.nReg1d = JPE_REG_R(uBaseAddr, 0x1d);

    pJpeTable->uReg1d.tReg1d.reg_jpe_g_irq_clr = _HalJpeIrqMaskConvertEnumerate2Real(pJpeTable, nMask);
    JPE_REG_W(uBaseAddr, 0x1d, pJpeTable->uReg1d.tReg1d.reg_jpe_g_irq_clr);
    pJpeTable->uReg1d.nReg1d = JPE_REG_R(uBaseAddr, 0x1d);
}

static int __HalJpeSetOutBuf(unsigned int uBaseAddr, JpeTable_t *pJpeTable, unsigned int addr, unsigned int id)
{
    u16 uVar1;
    u16 uVar2;
    JpeReg_t *pJVar3;
    uint32 uVar4;
    uint64 *puVar5;

    uVar2 = (u16)((addr << 0xe) >> 0x10);
    (pJpeTable->uReg3c).nReg3c = uVar2;
    pJVar3 = pJpeTable->regs;
    (pJpeTable->uReg3d).nReg3d = (u16)((addr << 1) >> 0x13) | (u16)(id << 0xe) | (pJpeTable->uReg3d).nReg3d & 0x2000;
    if (pJVar3 != NULL && pJVar3->bCmdqEnable != false)
    {
        pJVar3->uCmdqMutiCount = pJVar3->uCmdqMutiCount + 1;
        pJVar3 = pJpeTable->regs;
        puVar5 = pJVar3->pCmdqBuf;
        uVar4 = pJVar3->uCmdqCount;
        pJVar3->uCmdqCount = uVar4 + 1;
        *(u32 *)(puVar5 + uVar4) = (uBaseAddr + 0xf0 & 0xffffff) >> 1;
        *(u32 *)((int)puVar5 + uVar4 * 8 + 4) = (addr & 0x3ffff) >> 2;
    }
    else
        *(volatile u16 *)(uBaseAddr + 0xf0) = uVar2;
    pJVar3 = pJpeTable->regs;
    uVar1 = (pJpeTable->uReg3d).nReg3d;
    if (pJVar3 != NULL && pJVar3->bCmdqEnable != false)
    {
        pJVar3->uCmdqMutiCount = pJVar3->uCmdqMutiCount + 1;
        pJVar3 = pJpeTable->regs;
        puVar5 = pJVar3->pCmdqBuf;
        uVar4 = pJVar3->uCmdqCount;
        pJVar3->uCmdqCount = uVar4 + 1;
        *(u32 *)(puVar5 + uVar4) = (uBaseAddr + 0xf4 & 0xffffff) >> 1;
        *(u32 *)((int)puVar5 + uVar4 * 8 + 4) = (u32)uVar1;
    }
    else
        *(volatile u16 *)(uBaseAddr + 0xf4) = uVar1;
    *(u8 *)&pJpeTable->uReg3e = *(u8 *)&pJpeTable->uReg3e | 1;
    pJVar3 = pJpeTable->regs;
    uVar1 = (pJpeTable->uReg3e).nReg3e;
    if (pJVar3 != NULL && pJVar3->bCmdqEnable != false)
    {
        pJVar3->uCmdqMutiCount = pJVar3->uCmdqMutiCount + 1;
        pJVar3 = pJpeTable->regs;
        puVar5 = pJVar3->pCmdqBuf;
        uVar4 = pJVar3->uCmdqCount;
        pJVar3->uCmdqCount = uVar4 + 1;
        *(u32 *)(puVar5 + uVar4) = (uBaseAddr + 0xf8 & 0xffffff) >> 1;
        *(u32 *)((int)puVar5 + uVar4 * 8 + 4) = (u32)uVar1;
    }
    else
        *(volatile u16 *)(uBaseAddr + 0xf8) = uVar1;
    return 0;
}

static int _HalJpeSetOutBuf(unsigned int uBaseAddr, JpeTable_t *pJpeTable, JpeOutBufCfg_t *pOutBufCfg)
{
    u8 bVar1;
    u16 uVar2;
    uint64 *puVar3;
    JpeReg_t *pJVar4;
    uint32 uVar5;

    bVar1 = *(u8 *)&pJpeTable->uReg3b;
    *(u8 *)((int)&pJpeTable->uReg3b + 1) = *(u8 *)((int)&pJpeTable->uReg3b + 1) & 0xfc | 4;
    pJVar4 = pJpeTable->regs;
    *(u8 *)&pJpeTable->uReg3b = bVar1 & 0x40;
    uVar2 = (pJpeTable->uReg3b).nReg3b;
    if ((pJVar4 == NULL) || (pJVar4->bCmdqEnable == false))
    {
        *(volatile u16 *)(uBaseAddr + 0xec) = uVar2;
    }
    else
    {
        pJVar4->uCmdqMutiCount = pJVar4->uCmdqMutiCount + 1;
        pJVar4 = pJpeTable->regs;
        uVar5 = pJVar4->uCmdqCount;
        puVar3 = pJVar4->pCmdqBuf;
        pJVar4->uCmdqCount = uVar5 + 1;
        *(u32 *)(puVar3 + uVar5) = (uBaseAddr + 0xec & 0xffffff) >> 1;
        *(u32 *)((int)(puVar3 + uVar5) + 4) = (u32)uVar2;
    }
    *(u8 *)((int)&pJpeTable->uReg3b + 1) = *(u8 *)((int)&pJpeTable->uReg3b + 1) & 0xfb;
    __HalJpeSetOutBuf(uBaseAddr,pJpeTable,(pOutBufCfg->tCurOutBuf).uMiuAddr,0);
    __HalJpeSetOutBuf(uBaseAddr,pJpeTable, ((pOutBufCfg->tCurOutBuf).uMiuAddr + (pOutBufCfg->tCurOutBuf).uBufSize) - 1,1);
    *(u8 *)&pJpeTable->uReg3b = *(u8 *)&pJpeTable->uReg3b | 1;
    pJVar4 = pJpeTable->regs;
    uVar2 = (pJpeTable->uReg3b).nReg3b;
    if ((pJVar4 == NULL) || (pJVar4->bCmdqEnable == false))
    {
        *(volatile u16 *)(uBaseAddr + 0xec) = uVar2;
    }
    else
    {
        pJVar4->uCmdqMutiCount = pJVar4->uCmdqMutiCount + 1;
        pJVar4 = pJpeTable->regs;
        uVar5 = pJVar4->uCmdqCount;
        puVar3 = pJVar4->pCmdqBuf;
        pJVar4->uCmdqCount = uVar5 + 1;
        *(u32 *)(puVar3 + uVar5) = (uBaseAddr + 0xec & 0xffffff) >> 1;
        *(u32 *)((int)(puVar3 + uVar5) + 4) = (u32)uVar2;
    }
    *(u8 *)&pJpeTable->uReg3b = *(u8 *)&pJpeTable->uReg3b & 0xfe;
    *(u8 *)((int)&pJpeTable->uReg3b + 1) = *(u8 *)((int)&pJpeTable->uReg3b + 1) | 4;
    pJVar4 = pJpeTable->regs;
    uVar2 = (pJpeTable->uReg3b).nReg3b;
    if ((pJVar4 == NULL) || (pJVar4->bCmdqEnable == false))
    {
        *(volatile u16 *)(uBaseAddr + 0xec) = uVar2;
    }
    else
    {
        pJVar4->uCmdqMutiCount = pJVar4->uCmdqMutiCount + 1;
        pJVar4 = pJpeTable->regs;
        uVar5 = pJVar4->uCmdqCount;
        puVar3 = pJVar4->pCmdqBuf;
        pJVar4->uCmdqCount = uVar5 + 1;
        *(u32 *)(puVar3 + uVar5) = (uBaseAddr + 0xec & 0xffffff) >> 1;
        *(u32 *)((int)(puVar3 + uVar5) + 4) = (u32)uVar2;
    }
    *(u8 *)((int)&pJpeTable->uReg3b + 1) = *(u8 *)((int)&pJpeTable->uReg3b + 1) & 0xfb;
    return 0;
}

static int _HalJpeQTableEntryRead(JpeTable_t *pJpeTable, unsigned int uBaseAddr, short unsigned int index, short unsigned int *value)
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

static int _HalJpeQTableEntryWrite(JpeTable_t *pJpeTable, unsigned int uBaseAddr, short unsigned int index, short unsigned int value)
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

static int _HalJpeSetInBuf(unsigned int uBaseAddr, JpeTable_t *pJpeTable, JpeInBufCfg_t *ptInBufCfg)
{
    u16 uVar1;
    u8 bVar2;
    u16 uVar3;
    JpeReg_t *pJVar4;
    uint32 uVar5;
    u32 uVar6;
    uint64 *puVar7;

    uVar6 = (ptInBufCfg->tCurInBufY).uMiuAddr;
    uVar3 = (u16)(uVar6 >> 8);
    (pJpeTable->uReg06).nReg06 = uVar3;
    (pJpeTable->uReg07).tReg07.reg_jpe_g_buf_y_adr0_high = *(u8 *)((int)&(ptInBufCfg->tCurInBufY).uMiuAddr + 3);
    (pJpeTable->uReg08).nReg08 = 0;
    (pJpeTable->uReg09).tReg09.reg_jpe_g_buf_y_adr1_high = 0;
    (pJpeTable->uReg0a).nReg0a = (u16)((ptInBufCfg->tCurInBufC).uMiuAddr >> 8);
    bVar2 = *(u8 *)((int)&(ptInBufCfg->tCurInBufC).uMiuAddr + 3);
    (pJpeTable->uReg0c).nReg0c = 0;
    (pJpeTable->uReg0d).tReg0d.reg_jpe_g_buf_c_adr1_high = 0;
    (pJpeTable->uReg0b).tReg0b.reg_jpe_g_buf_c_adr0_high = bVar2;
    pJVar4 = pJpeTable->regs;
    if (pJVar4 != NULL && pJVar4->bCmdqEnable != false)
    {
        pJVar4->uCmdqMutiCount++;
        pJVar4 = pJpeTable->regs;
        puVar7 = pJVar4->pCmdqBuf;
        uVar5 = pJVar4->uCmdqCount;
        pJVar4->uCmdqCount = uVar5 + 1;
        *(u32 *)(puVar7 + uVar5) = (uBaseAddr + 0x18 & 0xffffff) >> 1;
        *(u32 *)((int)puVar7 + uVar5 * 8 + 4) = (uVar6 & 0xffffff) >> 8;
    }
    else
        *(volatile u16 *)(uBaseAddr + 0x18) = uVar3;
    pJVar4 = pJpeTable->regs;
    uVar1 = (pJpeTable->uReg07).nReg07;
    if (pJVar4 != NULL && pJVar4->bCmdqEnable != false)
    {
        pJVar4->uCmdqMutiCount++;
        pJVar4 = pJpeTable->regs;
        puVar7 = pJVar4->pCmdqBuf;
        uVar5 = pJVar4->uCmdqCount;
        pJVar4->uCmdqCount = uVar5 + 1;
        *(u32 *)(puVar7 + uVar5) = (uBaseAddr + 0x1c & 0xffffff) >> 1;
        *(u32 *)((int)puVar7 + uVar5 * 8 + 4) = (u32)uVar1;
    }
    else
        *(volatile u16 *)(uBaseAddr + 0x1c) = uVar1;
    pJVar4 = pJpeTable->regs;
    uVar1 = (pJpeTable->uReg0a).nReg0a;
    if (pJVar4 != NULL && pJVar4->bCmdqEnable != false)
    {
        pJVar4->uCmdqMutiCount++;
        pJVar4 = pJpeTable->regs;
        puVar7 = pJVar4->pCmdqBuf;
        uVar5 = pJVar4->uCmdqCount;
        pJVar4->uCmdqCount = uVar5 + 1;
        *(u32 *)(puVar7 + uVar5) = (uBaseAddr + 0x28 & 0xffffff) >> 1;
        *(u32 *)((int)puVar7 + uVar5 * 8 + 4) = (u32)uVar1;
    }
    else
        *(volatile u16 *)(uBaseAddr + 0x28) = uVar1;
    pJVar4 = pJpeTable->regs;
    uVar1 = (pJpeTable->uReg0b).nReg0b;
    if (pJVar4 != NULL && pJVar4->bCmdqEnable != false)
    {
        pJVar4->uCmdqMutiCount++;
        pJVar4 = pJpeTable->regs;
        puVar7 = pJVar4->pCmdqBuf;
        uVar5 = pJVar4->uCmdqCount;
        pJVar4->uCmdqCount = uVar5 + 1;
        *(u32 *)(puVar7 + uVar5) = (uBaseAddr + 0x2c & 0xffffff) >> 1;
        *(u32 *)((int)puVar7 + uVar5 * 8 + 4) = (u32)uVar1;
    }
    else
        *(volatile u16 *)(uBaseAddr + 0x2c) = uVar1;
    return 0;
}

static int _HalJpeResetEngine(unsigned int uBaseAddr, JpeTable_t *pJpeTable, bool bInternalReset)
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

static int _Release(void *pJpeIosHandle)
{
    if (pJpeIosHandle != NULL)
    {
        CamOsMemRelease(pJpeIosHandle);
        ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + -1;
    }
    return 0;
}

static int _SetBank(void *pJpeIosHandle, JpeRegIndex_t *pReg)
{
    if (((pJpeIosHandle != NULL) && (pReg != NULL)) && (pReg->i_id == 0))
    {
        *(void **)((int)pJpeIosHandle + 0x24) = pReg->base;
        return 0;
    }
    return -1;
}

static int _EncFire(void *pJpeIosHandle, void *pJob)
{
    u16 uVar1;
    int iVar2;
    u16 uVar3;
    int *piVar4;
    int iVar5;
    int iVar6;
    int *piVar7;
    volatile u16 *uBaseAddr;
    JpeTable_t *pJpeTable;
    u32 *puVar8;
    u32 uVar9;
    int iVar10;
    u32 uVar11;
    u32 *puVar12;
    u16 local_2a[3];

    iVar6 = *(int *)pJob;
    pJpeTable = (JpeTable_t *)((int)pJob + 0x1c);
    uBaseAddr = *(volatile u16 **)((int)pJpeIosHandle + 0x24);
    iVar10 = *(int *)(iVar6 + 0x10);
    if (3 < ven_log_filters[5].log_level)
    {
        CamOsPrintf("[ven-d][%s] CtxId %x, pEncQ %p, pDumpReg %p\n",ven_log_filters[5].tag_str, *(u32 *)(iVar6 + 0xc),iVar6,**(u32 **)(iVar6 + 0x7c));
    }
    CamOsSpinLockIrqSave((void *)((int)pJpeIosHandle + 0xa0));
    piVar4 = *(int **)((int)pJpeIosHandle + 0xbc);
    piVar7 = *(int **)pJob;
    *(int **)((int)pJpeIosHandle + 0xbc) = piVar7;
    piVar7[1] = (int)piVar4;
    *piVar7 = (int)pJpeIosHandle + 0xb8;
    *piVar4 = (int)piVar7;
    CamOsSpinUnlockIrqRestore((void *)((int)pJpeIosHandle + 0xa0));
    *(u16 *)((int)pJob + 0x52) = *(u16 *)((int)pJob + 0x52) & 0xfe00 | 0x1ff;
    uVar3 = *(u16 *)((int)pJob + 0x58) & 0xfe00;
    *(u16 *)((int)pJob + 0x58) = uVar3;
    *(u16 *)((int)pJob + 0x46) = *(u16 *)((int)pJob + 0x46) & 0xfe00 | 0x1ff;
    iVar6 = *(int *)((int)pJob + 0x20);
    if ((iVar6 == 0) || (*(char *)(iVar6 + 4) == 0))
    {
        uBaseAddr[0x4c] = uVar3;
    }
    else
    {
        iVar2 = *(int *)(iVar6 + 0xc);
        *(int *)(iVar6 + 0xc) = iVar2 + 1;
        puVar8 = (u32 *)(*(int *)(iVar6 + 8) + iVar2 * 8);
        *puVar8 = uBaseAddr + 0x4c;
        puVar8[1] = (u32)uVar3 | (u32)((u16 *)0xffffff67 < uBaseAddr);
    }
    iVar6 = *(int *)((int)pJob + 0x20);
    uVar3 = *(u16 *)((int)pJob + 0x46);
    if ((iVar6 == 0) || (*(char *)(iVar6 + 4) == 0))
    {
        uBaseAddr[0x3a] = uVar3;
    }
    else
    {
        iVar2 = *(int *)(iVar6 + 0xc);
        *(int *)(iVar6 + 0xc) = iVar2 + 1;
        puVar8 = (u32 *)(*(int *)(iVar6 + 8) + iVar2 * 8);
        *puVar8 = uBaseAddr + 0x3a;
        puVar8[1] = (u32)uVar3 | (u32)((u16 *)0xffffff8b < uBaseAddr);
    }
    iVar6 = *(int *)((int)pJob + 0x20);
    uVar3 = *(u16 *)((int)pJob + 0x52);
    if ((iVar6 == 0) || (*(char *)(iVar6 + 4) == 0))
    {
        uBaseAddr[0x46] = uVar3;
    }
    else
    {
        iVar2 = *(int *)(iVar6 + 0xc);
        *(int *)(iVar6 + 0xc) = iVar2 + 1;
        puVar8 = (u32 *)(*(int *)(iVar6 + 8) + iVar2 * 8);
        *puVar8 = uBaseAddr + 0x46;
        puVar8[1] = (u32)uVar3 | (u32)((u16 *)0xffffff73 < uBaseAddr);
    }
    _HalJpeResetEngine((u32)uBaseAddr,pJpeTable,iVar10 == 8);
    iVar6 = *(int *)((int)pJob + 0x14);
    iVar10 = *(int *)((int)pJob + 0x18);
    *(u8 *)((int)pJob + 0x2a) = *(u8 *)((int)pJob + 0x2a) & 0xbf;
    iVar2 = *(int *)((int)pJob + 0x20);
    uVar3 = *(u16 *)((int)pJob + 0x2a);
    if ((iVar2 == 0) || (*(char *)(iVar2 + 4) == 0))
    {
        uBaseAddr[6] = uVar3;
    }
    else
    {
        iVar5 = *(int *)(iVar2 + 0xc);
        *(int *)(iVar2 + 0xc) = iVar5 + 1;
        puVar8 = (u32 *)(*(int *)(iVar2 + 8) + iVar5 * 8);
        *puVar8 = uBaseAddr + 6;
        puVar8[1] = (u32)uVar3 | (u32)((u16 *)0xfffffff3 < uBaseAddr);
    }
    uVar11 = 0;
    do
    {
        uVar9 = (int)uVar11 >> 3 | (uVar11 & 7) << 3;
        uVar3 = (u16)uVar11;
        if (*(char *)(*(int *)((int)pJob + 0x20) + 4) == 0)
        {
            iVar2 = 0xb;
            do
            {
                iVar2 = iVar2 + -1;
                if (iVar2 == 0) break;
                uVar1 = *(u16 *)(iVar6 + uVar9 * 2);
                iVar5 = _HalJpeQTableEntryWrite(pJpeTable,(u32)uBaseAddr,uVar3,uVar1);
                if ((iVar5 < 1) || (iVar5 = _HalJpeQTableEntryRead(pJpeTable,(u32)uBaseAddr,uVar3,local_2a), iVar5 < 1)) goto LAB_00070da2;
            } while (local_2a[0] != uVar1);
        }
        else
        {
            _HalJpeQTableEntryWrite(pJpeTable,(u32)uBaseAddr,uVar3,*(u16 *)(iVar6 + uVar9 * 2));
        }
        uVar11 = uVar11 + 1;
    } while (uVar11 != 0x40);
    uVar11 = 0;
    do
    {
        if (*(char *)(*(int *)((int)pJob + 0x20) + 4) == 0)
        {
            uVar3 = (short)uVar11 + 0x40;
            iVar6 = 0xb;
            do
            {
                iVar6 = iVar6 + -1;
                if (iVar6 == 0) break;
                uVar1 = *(u16 *)(iVar10 + ((int)uVar11 >> 3 | (uVar11 & 7) << 3) * 2);
                iVar2 = _HalJpeQTableEntryWrite(pJpeTable,(u32)uBaseAddr,uVar3,uVar1);
                if ((iVar2 < 1) || (iVar2 = _HalJpeQTableEntryRead(pJpeTable,(u32)uBaseAddr,uVar3,local_2a), iVar2 < 1)) goto LAB_00070da2;
            } while (local_2a[0] != uVar1);
        }
        else
        {
            _HalJpeQTableEntryWrite (pJpeTable,(u32)uBaseAddr,(short)uVar11 + 0x40, *(u16 *)(iVar10 + ((int)uVar11 >> 3 | (uVar11 & 7) << 3) * 2));
        }
        uVar11 = uVar11 + 1;
    } while (uVar11 != 0x40);
    *(u8 *)((int)pJob + 0x5a) = *(u8 *)((int)pJob + 0x5a) & 0x80;
    iVar6 = *(int *)((int)pJob + 0x20);
    uVar3 = *(u16 *)((int)pJob + 0x5a);
    if ((iVar6 == 0) || (*(char *)(iVar6 + 4) == 0))
    {
        uBaseAddr[0x58] = uVar3;
    }
    else
    {
        iVar10 = *(int *)(iVar6 + 0xc);
        *(int *)(iVar6 + 0xc) = iVar10 + 1;
        puVar8 = (u32 *)(*(int *)(iVar6 + 8) + iVar10 * 8);
        *puVar8 = uBaseAddr + 0x58;
        puVar8[1] = (u32)((u16 *)0xffffff4f < uBaseAddr) | (u32)uVar3;
    }
    iVar6 = 0;
LAB_00070e36:
    *(u8 *)((int)pJob + 0x2a) = *(u8 *)((int)pJob + 0x2a) | 0x40;
    iVar10 = *(int *)((int)pJob + 0x20);
    uVar3 = *(u16 *)((int)pJob + 0x2a);
    if ((iVar10 == 0) || (*(char *)(iVar10 + 4) == 0))
    {
        uBaseAddr[6] = uVar3;
    }
    else
    {
        iVar2 = *(int *)(iVar10 + 0xc);
        *(int *)(iVar10 + 0xc) = iVar2 + 1;
        puVar8 = (u32 *)(*(int *)(iVar10 + 8) + iVar2 * 8);
        *puVar8 = uBaseAddr + 6;
        puVar8[1] = (u32)uVar3 | (u32)((u16 *)0xfffffff3 < uBaseAddr);
    }
    if (iVar6 == 0)
    {
        iVar6 = *(int *)((int)pJob + 0x20);
        uVar3 = *(u16 *)((int)pJob + 0x6a);
        if ((iVar6 == 0) || (*(char *)(iVar6 + 4) == 0))
        {
            uBaseAddr[0x76] = uVar3;
        }
        else
        {
            *(int *)(iVar6 + 0x10) = *(int *)(iVar6 + 0x10) + 1;
            iVar10 = *(int *)((int)pJob + 0x20);
            iVar6 = *(int *)(iVar10 + 0xc);
            *(int *)(iVar10 + 0xc) = iVar6 + 1;
            puVar12 = (u32 *)(*(int *)(iVar10 + 8) + iVar6 * 8);
            *puVar12 = ((u32)(uBaseAddr + 0x76) & 0xffffff) >> 1;
            puVar12[1] = (u32)uVar3;
        }
        _HalJpeSetOutBuf((u32)uBaseAddr,pJpeTable,(JpeOutBufCfg_t *)(*(int *)pJob + 100));
        uVar3 = uBaseAddr[0x3a];
        *(u16 *)((int)pJob + 0x46) = uVar3;
        uVar1 = _HalJpeIrqMaskConvertEnumerate2Real(pJpeTable,JPE_HAL_IRQ_ALL);
        iVar6 = *(int *)((int)pJob + 0x20);
        uVar3 = uVar3 & 0xfe00 | uVar1 & 0x1ff;
        *(u16 *)((int)pJob + 0x46) = uVar3;
        if ((iVar6 == 0) || (*(char *)(iVar6 + 4) == 0))
        {
            uBaseAddr[0x3a] = uVar3;
        }
        else
        {
            *(int *)(iVar6 + 0x10) = *(int *)(iVar6 + 0x10) + 1;
            iVar6 = *(int *)((int)pJob + 0x20);
            iVar10 = *(int *)(iVar6 + 0xc);
            *(int *)(iVar6 + 0xc) = iVar10 + 1;
            puVar12 = (u32 *)(*(int *)(iVar6 + 8) + iVar10 * 8);
            *puVar12 = ((u32)(uBaseAddr + 0x3a) & 0xffffff) >> 1;
            puVar12[1] = (u32)uVar3;
        }
        uVar3 = *(u16 *)((int)pJob + 0x26);
        *(u16 *)((int)pJob + 0x46) = uBaseAddr[0x3a];
        iVar6 = *(int *)((int)pJob + 0x20);
        if ((iVar6 == 0) || (*(char *)(iVar6 + 4) == 0))
        {
            uBaseAddr[2] = uVar3;
        }
        else
        {
            *(int *)(iVar6 + 0x10) = *(int *)(iVar6 + 0x10) + 1;
            iVar10 = *(int *)((int)pJob + 0x20);
            iVar6 = *(int *)(iVar10 + 0xc);
            *(int *)(iVar10 + 0xc) = iVar6 + 1;
            puVar12 = (u32 *)(*(int *)(iVar10 + 8) + iVar6 * 8);
            *puVar12 = ((u32)(uBaseAddr + 2) & 0xffffff) >> 1;
            puVar12[1] = (u32)uVar3;
        }
        iVar6 = *(int *)((int)pJob + 0x20);
        uVar3 = *(u16 *)((int)pJob + 0x28);
        if ((iVar6 == 0) || (*(char *)(iVar6 + 4) == 0))
        {
            uBaseAddr[4] = uVar3;
        }
        else
        {
            *(int *)(iVar6 + 0x10) = *(int *)(iVar6 + 0x10) + 1;
            iVar10 = *(int *)((int)pJob + 0x20);
            iVar6 = *(int *)(iVar10 + 0xc);
            *(int *)(iVar10 + 0xc) = iVar6 + 1;
            puVar12 = (u32 *)(*(int *)(iVar10 + 8) + iVar6 * 8);
            *puVar12 = ((u32)(uBaseAddr + 4) & 0xffffff) >> 1;
            puVar12[1] = (u32)uVar3;
        }
        iVar6 = *(int *)((int)pJob + 0x20);
        uVar3 = *(u16 *)((int)pJob + 0x94);
        if ((iVar6 == 0) || (*(char *)(iVar6 + 4) == 0))
        {
            uBaseAddr[0xbc] = uVar3;
        }
        else
        {
            *(int *)(iVar6 + 0x10) = *(int *)(iVar6 + 0x10) + 1;
            iVar10 = *(int *)((int)pJob + 0x20);
            iVar6 = *(int *)(iVar10 + 0xc);
            *(int *)(iVar10 + 0xc) = iVar6 + 1;
            puVar12 = (u32 *)(*(int *)(iVar10 + 8) + iVar6 * 8);
            *puVar12 = ((u32)(uBaseAddr + 0xbc) & 0xffffff) >> 1;
            puVar12[1] = (u32)uVar3;
        }
        iVar6 = *(int *)((int)pJob + 0x20);
        uVar3 = *(u16 *)((int)pJob + 0x9c);
        if ((iVar6 == 0) || (*(char *)(iVar6 + 4) == 0))
        {
            uBaseAddr[0xc4] = uVar3;
        }
        else
        {
            *(int *)(iVar6 + 0x10) = *(int *)(iVar6 + 0x10) + 1;
            iVar10 = *(int *)((int)pJob + 0x20);
            iVar6 = *(int *)(iVar10 + 0xc);
            *(int *)(iVar10 + 0xc) = iVar6 + 1;
            puVar12 = (u32 *)(*(int *)(iVar10 + 8) + iVar6 * 8);
            *puVar12 = ((u32)(uBaseAddr + 0xc4) & 0xffffff) >> 1;
            puVar12[1] = (u32)uVar3;
        }
        iVar6 = *(int *)((int)pJob + 0x20);
        uVar3 = *(u16 *)((int)pJob + 200);
        if ((iVar6 == 0) || (*(char *)(iVar6 + 4) == 0))
        {
            uBaseAddr[0xfa] = uVar3;
        }
        else
        {
            *(int *)(iVar6 + 0x10) = *(int *)(iVar6 + 0x10) + 1;
            iVar10 = *(int *)((int)pJob + 0x20);
            iVar6 = *(int *)(iVar10 + 0xc);
            *(int *)(iVar10 + 0xc) = iVar6 + 1;
            puVar12 = (u32 *)(*(int *)(iVar10 + 8) + iVar6 * 8);
            *puVar12 = ((u32)(uBaseAddr + 0xfa) & 0xffffff) >> 1;
            puVar12[1] = (u32)uVar3;
        }
        iVar6 = *(int *)((int)pJob + 0x20);
        uVar3 = *(u16 *)((int)pJob + 0x24);
        if ((iVar6 == 0) || (*(char *)(iVar6 + 4) == 0))
        {
            *uBaseAddr = uVar3;
        }
        else
        {
            *(int *)(iVar6 + 0x10) = *(int *)(iVar6 + 0x10) + 1;
            iVar10 = *(int *)((int)pJob + 0x20);
            iVar6 = *(int *)(iVar10 + 0xc);
            *(int *)(iVar10 + 0xc) = iVar6 + 1;
            puVar12 = (u32 *)(*(int *)(iVar10 + 8) + iVar6 * 8);
            *puVar12 = ((u32)uBaseAddr & 0xffffff) >> 1;
            puVar12[1] = (u32)uVar3;
        }
        iVar6 = *(int *)((int)pJob + 0x20);
        uVar3 = *(u16 *)((int)pJob + 0x96);
        if ((iVar6 == 0) || (*(char *)(iVar6 + 4) == 0))
        {
            uBaseAddr[0xbe] = uVar3;
        }
        else
        {
            *(int *)(iVar6 + 0x10) = *(int *)(iVar6 + 0x10) + 1;
            iVar10 = *(int *)((int)pJob + 0x20);
            iVar6 = *(int *)(iVar10 + 0xc);
            *(int *)(iVar10 + 0xc) = iVar6 + 1;
            puVar12 = (u32 *)(*(int *)(iVar10 + 8) + iVar6 * 8);
            *puVar12 = ((u32)(uBaseAddr + 0xbe) & 0xffffff) >> 1;
            puVar12[1] = (u32)uVar3;
        }
        iVar6 = *(int *)((int)pJob + 0x20);
        uVar3 = *(u16 *)((int)pJob + 0x42);
        if ((iVar6 == 0) || (*(char *)(iVar6 + 4) == 0))
        {
            uBaseAddr[0x30] = uVar3;
        }
        else
        {
            *(int *)(iVar6 + 0x10) = *(int *)(iVar6 + 0x10) + 1;
            iVar10 = *(int *)((int)pJob + 0x20);
            iVar6 = *(int *)(iVar10 + 0xc);
            *(int *)(iVar10 + 0xc) = iVar6 + 1;
            puVar12 = (u32 *)(*(int *)(iVar10 + 8) + iVar6 * 8);
            *puVar12 = ((u32)(uBaseAddr + 0x30) & 0xffffff) >> 1;
            puVar12[1] = (u32)uVar3;
        }
        iVar6 = *(int *)((int)pJob + 0x20);
        uVar3 = *(u16 *)((int)pJob + 0x2c);
        if ((iVar6 == 0) || (*(char *)(iVar6 + 4) == 0))
        {
            uBaseAddr[0xc] = uVar3;
        }
        else
        {
            *(int *)(iVar6 + 0x10) = *(int *)(iVar6 + 0x10) + 1;
            iVar10 = *(int *)((int)pJob + 0x20);
            iVar6 = *(int *)(iVar10 + 0xc);
            *(int *)(iVar10 + 0xc) = iVar6 + 1;
            puVar12 = (u32 *)(*(int *)(iVar10 + 8) + iVar6 * 8);
            *puVar12 = ((u32)(uBaseAddr + 0xc) & 0xffffff) >> 1;
            puVar12[1] = (u32)uVar3;
        }
        iVar6 = *(int *)((int)pJob + 0x20);
        uVar3 = *(u16 *)((int)pJob + 0x2e);
        if ((iVar6 == 0) || (*(char *)(iVar6 + 4) == 0))
        {
            uBaseAddr[0xe] = uVar3;
        }
        else
        {
            *(int *)(iVar6 + 0x10) = *(int *)(iVar6 + 0x10) + 1;
            iVar10 = *(int *)((int)pJob + 0x20);
            iVar6 = *(int *)(iVar10 + 0xc);
            *(int *)(iVar10 + 0xc) = iVar6 + 1;
            puVar12 = (u32 *)(*(int *)(iVar10 + 8) + iVar6 * 8);
            *puVar12 = ((u32)(uBaseAddr + 0xe) & 0xffffff) >> 1;
            puVar12[1] = (u32)uVar3;
        }
        iVar6 = *(int *)((int)pJob + 0x20);
        uVar3 = *(u16 *)((int)pJob + 0x34);
        if ((iVar6 == 0) || (*(char *)(iVar6 + 4) == 0))
        {
            uBaseAddr[0x14] = uVar3;
        }
        else
        {
            *(int *)(iVar6 + 0x10) = *(int *)(iVar6 + 0x10) + 1;
            iVar10 = *(int *)((int)pJob + 0x20);
            iVar6 = *(int *)(iVar10 + 0xc);
            *(int *)(iVar10 + 0xc) = iVar6 + 1;
            puVar12 = (u32 *)(*(int *)(iVar10 + 8) + iVar6 * 8);
            *puVar12 = ((u32)(uBaseAddr + 0x14) & 0xffffff) >> 1;
            puVar12[1] = (u32)uVar3;
        }
        iVar6 = *(int *)((int)pJob + 0x20);
        uVar3 = *(u16 *)((int)pJob + 0x36);
        if ((iVar6 == 0) || (*(char *)(iVar6 + 4) == 0))
        {
            uBaseAddr[0x16] = uVar3;
        }
        else
        {
            *(int *)(iVar6 + 0x10) = *(int *)(iVar6 + 0x10) + 1;
            iVar10 = *(int *)((int)pJob + 0x20);
            iVar6 = *(int *)(iVar10 + 0xc);
            *(int *)(iVar10 + 0xc) = iVar6 + 1;
            puVar12 = (u32 *)(*(int *)(iVar10 + 8) + iVar6 * 8);
            *puVar12 = ((u32)(uBaseAddr + 0x16) & 0xffffff) >> 1;
            puVar12[1] = (u32)uVar3;
        }
        iVar6 = *(int *)((int)pJob + 0x20);
        uVar3 = *(u16 *)((int)pJob + 0x66);
        if ((iVar6 == 0) || (*(char *)(iVar6 + 4) == 0))
        {
            uBaseAddr[0x6e] = uVar3;
        }
        else
        {
            *(int *)(iVar6 + 0x10) = *(int *)(iVar6 + 0x10) + 1;
            iVar10 = *(int *)((int)pJob + 0x20);
            iVar6 = *(int *)(iVar10 + 0xc);
            *(int *)(iVar10 + 0xc) = iVar6 + 1;
            puVar12 = (u32 *)(*(int *)(iVar10 + 8) + iVar6 * 8);
            *puVar12 = ((u32)(uBaseAddr + 0x6e) & 0xffffff) >> 1;
            puVar12[1] = (u32)uVar3;
        }
        iVar6 = *(int *)((int)pJob + 0x20);
        uVar3 = *(u16 *)((int)pJob + 0x68);
        if ((iVar6 == 0) || (*(char *)(iVar6 + 4) == 0))
        {
            uBaseAddr[0x70] = uVar3;
        }
        else
        {
            *(int *)(iVar6 + 0x10) = *(int *)(iVar6 + 0x10) + 1;
            iVar10 = *(int *)((int)pJob + 0x20);
            iVar6 = *(int *)(iVar10 + 0xc);
            *(int *)(iVar10 + 0xc) = iVar6 + 1;
            puVar12 = (u32 *)(*(int *)(iVar10 + 8) + iVar6 * 8);
            *puVar12 = ((u32)(uBaseAddr + 0x70) & 0xffffff) >> 1;
            puVar12[1] = (u32)uVar3;
        }
        iVar6 = *(int *)((int)pJob + 0x20);
        uVar3 = *(u16 *)((int)pJob + 0x9a);
        if ((iVar6 == 0) || (*(char *)(iVar6 + 4) == 0))
        {
            uBaseAddr[0xc2] = uVar3;
        }
        else
        {
            *(int *)(iVar6 + 0x10) = *(int *)(iVar6 + 0x10) + 1;
            iVar10 = *(int *)((int)pJob + 0x20);
            iVar6 = *(int *)(iVar10 + 0xc);
            *(int *)(iVar10 + 0xc) = iVar6 + 1;
            puVar12 = (u32 *)(*(int *)(iVar10 + 8) + iVar6 * 8);
            *puVar12 = ((u32)(uBaseAddr + 0xc2) & 0xffffff) >> 1;
            puVar12[1] = (u32)uVar3;
        }
        iVar6 = *(int *)((int)pJob + 0x20);
        uVar3 = *(u16 *)((int)pJob + 0x96);
        if ((iVar6 == 0) || (*(char *)(iVar6 + 4) == 0))
        {
            uBaseAddr[0xbe] = uVar3;
        }
        else
        {
            *(int *)(iVar6 + 0x10) = *(int *)(iVar6 + 0x10) + 1;
            iVar10 = *(int *)((int)pJob + 0x20);
            iVar6 = *(int *)(iVar10 + 0xc);
            *(int *)(iVar10 + 0xc) = iVar6 + 1;
            puVar12 = (u32 *)(*(int *)(iVar10 + 8) + iVar6 * 8);
            *puVar12 = ((u32)(uBaseAddr + 0xbe) & 0xffffff) >> 1;
            puVar12[1] = (u32)uVar3;
        }
        iVar6 = *(int *)((int)pJob + 0x20);
        uVar3 = *(u16 *)((int)pJob + 0xa2);
        if ((iVar6 == 0) || (*(char *)(iVar6 + 4) == 0))
        {
            uBaseAddr[0xd4] = uVar3;
        }
        else
        {
            *(int *)(iVar6 + 0x10) = *(int *)(iVar6 + 0x10) + 1;
            iVar10 = *(int *)((int)pJob + 0x20);
            iVar6 = *(int *)(iVar10 + 0xc);
            *(int *)(iVar10 + 0xc) = iVar6 + 1;
            puVar12 = (u32 *)(*(int *)(iVar10 + 8) + iVar6 * 8);
            *puVar12 = ((u32)(uBaseAddr + 0xd4) & 0xffffff) >> 1;
            puVar12[1] = (u32)uVar3;
        }
        uVar3 = _HalJpeIrqMaskConvertEnumerate2Real (pJpeTable, JPE_HAL_IRQ_VIU_ROW_DONE|JPE_HAL_IRQ_NET_TRIGGER|JPE_HAL_IRQ_VS| JPE_HAL_IRQ_TXIP_TIMEOUT|JPE_HAL_IRQ_IMI_OVERFLOW|JPE_HAL_IRQ_LESS_ROW_DONE| JPE_HAL_IRQ_FS_FAIL|JPE_HAL_IRQ_BSPOBUF1_FULL|JPE_HAL_IRQ_IMGBUF_FULL| JPE_HAL_IRQ_BSPOBUF0_FULL);
        iVar6 = *(int *)((int)pJob + 0x20);
        uVar3 = *(u16 *)((int)pJob + 0x50) & 0xfe00 | uVar3 & 0x1ff;
        *(u16 *)((int)pJob + 0x50) = uVar3;
        if ((iVar6 == 0) || (*(char *)(iVar6 + 4) == 0))
        {
            uBaseAddr[0x44] = uVar3;
        }
        else
        {
            *(int *)(iVar6 + 0x10) = *(int *)(iVar6 + 0x10) + 1;
            iVar10 = *(int *)((int)pJob + 0x20);
            iVar6 = *(int *)(iVar10 + 0xc);
            *(int *)(iVar10 + 0xc) = iVar6 + 1;
            puVar12 = (u32 *)(*(int *)(iVar10 + 8) + iVar6 * 8);
            *puVar12 = ((u32)(uBaseAddr + 0x44) & 0xffffff) >> 1;
            puVar12[1] = (u32)uVar3;
        }
        *(u8 *)((int)pJob + 0x24) = *(u8 *)((int)pJob + 0x24) | 1;
        iVar6 = *(int *)((int)pJob + 0x20);
        uVar3 = *(u16 *)((int)pJob + 0x24);
        if ((iVar6 == 0) || (*(char *)(iVar6 + 4) == 0))
        {
            *uBaseAddr = uVar3;
        }
        else
        {
            *(int *)(iVar6 + 0x10) = *(int *)(iVar6 + 0x10) + 1;
            iVar10 = *(int *)((int)pJob + 0x20);
            iVar6 = *(int *)(iVar10 + 0xc);
            *(int *)(iVar10 + 0xc) = iVar6 + 1;
            puVar12 = (u32 *)(*(int *)(iVar10 + 8) + iVar6 * 8);
            *puVar12 = ((u32)uBaseAddr & 0xffffff) >> 1;
            puVar12[1] = (u32)uVar3;
        }
        iVar6 = 0;
        *(u8 *)((int)pJob + 0x24) = *(u8 *)((int)pJob + 0x24) & 0xfe;
    }
    else
    {
        if (-1 < ven_log_filters[5].log_level)
        {
            CamOsPrintf("[ven-e][%s] HalJpeSetQTable fail, y_table=%p, c_table=%p\n", ven_log_filters[5].tag_str,*(u32 *)((int)pJob + 0x14), *(u32 *)((int)pJob + 0x18));
        }
        iVar6 = -1;
    }
    return iVar6;
LAB_00070da2:
    iVar6 = -1;
    goto LAB_00070e36;
}

static int _IsrFunc(void *pJpeIosHandle, void *mask)
{
    u16 uVar1;
    u16 uVar2;
    u16 uVar3;
    u16 uVar4;
    u16 uVar5;
    JpeHalIrqEvent_e JVar6;
    char *pcVar7;
    int iVar8;
    int iVar9;
    int *piVar10;
    u32 uVar11;
    int iVar12;
    u32 *puVar13;
    int *piVar14;
    u32 uBaseAddr;
    JpeTable_t *pJpeTable;
    int iVar15;
    JpeInBufCfg_t tInBufCfg;

    uBaseAddr = *(u32 *)((int)pJpeIosHandle + 0x24);
    pJpeTable = (JpeTable_t *)((int)pJpeIosHandle + 200);
    CamOsSpinLockIrqSave((void *)((int)pJpeIosHandle + 0xa0));
    if (3 < ven_log_filters[5].log_level)
    {
        CamOsPrintf("[ven-d][%s] Interrupt: 0x%x\n",ven_log_filters[5].tag_str, (u32)*(volatile u16 *)(uBaseAddr + 0x78));
    }
    piVar14 = *(int **)((int)pJpeIosHandle + 0xb8);
    if (piVar14 == (int *)((int)pJpeIosHandle + 0xb8))
    {
        piVar14 = NULL;
    }
    JVar6 = _HalJpeGetIrqCheck(uBaseAddr,pJpeTable,JPE_HAL_IRQ_ALL);
    if (JVar6 == 0)
    {
        *(u32 *)((int)pJpeIosHandle + 0x9c) = 2;
        if (-1 < ven_log_filters[5].log_level)
        {
            CamOsPrintf("[ven-e][%s] isr out for cmdq\n",ven_log_filters[5].tag_str);
        }
    }
    else
    {
        if (piVar14 == NULL)
        {
            iVar15 = 0;
        }
        else if (piVar14[0x21] == 0)
        {
            iVar15 = piVar14[0x22];
        }
        else
        {
            iVar15 = 0;
        }
        iVar8 = *(int *)((int)pJpeIosHandle + 0x24);
        uVar1 = *(volatile u16 *)(iVar8 + 0xec);
        *(u16 *)((int)pJpeIosHandle + 0x116) = uVar1;
        *(u8 *)((int)pJpeIosHandle + 0x117) = (u8)((u16)uVar1 >> 8) & 0xe7 | 0x20;
        *(volatile u16 *)(iVar8 + 0xec) = *(u16 *)((int)pJpeIosHandle + 0x116);
        uVar1 = *(volatile u16 *)(iVar8 + 0x110);
        uVar2 = *(volatile u16 *)(iVar8 + 0x114);
        *(u8 *)((int)pJpeIosHandle + 0x117) = *(u8 *)((int)pJpeIosHandle + 0x117) & 0xdf;
        *(volatile u16 *)(iVar8 + 0xec) = *(u16 *)((int)pJpeIosHandle + 0x116);
        uVar3 = *(volatile u16 *)(iVar8 + 0x110);
        uVar4 = *(volatile u16 *)(iVar8 + 0x114);
        uVar5 = *(volatile u16 *)(iVar8 + 0x108);
        JVar6 = _HalJpeGetIrqCheck(uBaseAddr,pJpeTable,JPE_HAL_IRQ_IMI_OVERFLOW);
        if (JVar6 == 0)
        {
            JVar6 = _HalJpeGetIrqCheck(uBaseAddr,pJpeTable,JPE_HAL_IRQ_FRAME_DONE);
            iVar15 = (uVar5 & 3) + 1 + (((u32)(u16)(uVar4) << 16) | (u16)(uVar3)) * 4 + (((u32)(u16)(uVar2) << 16) | (u16)(uVar1)) * -4 + iVar15;
            if (JVar6 == 0)
            {
                JVar6 = _HalJpeGetIrqCheck(uBaseAddr,pJpeTable,JPE_HAL_IRQ_BSPOBUF0_FULL);
                if (JVar6 == 0)
                {
                    JVar6 = _HalJpeGetIrqCheck(uBaseAddr,pJpeTable,JPE_HAL_IRQ_BSPOBUF1_FULL);
                    if (JVar6 == 0)
                    {
                        uVar5 = *(volatile u16 *)(uBaseAddr + 0x78);
                        _HalJpeClearIrq(uBaseAddr,pJpeTable,JPE_HAL_IRQ_ALL);
                        iVar8 = ven_log_filters[5].log_level;
                        *(u32 *)((int)pJpeIosHandle + 0x9c) = 8;
                        if (iVar8 < 2)
                        {
                            pcVar7 = "\0017[ven-w][%s] ErrIrq:0x%x Sz:%d Sts:%d\n";
                        }
                        else
                        {
                            pcVar7 = "[ven-w][%s] ErrIrq:0x%x Sz:%d Sts:%d\n";
                        }
                        CamOsPrintf(pcVar7,ven_log_filters[5].tag_str,(u32)uVar5,iVar15,8);
                        goto LAB_00070aae;
                    }
                    _HalJpeClearIrq(uBaseAddr,pJpeTable,JPE_HAL_IRQ_BSPOBUF1_FULL);
                    if (ven_log_filters[5].log_level < 2)
                    {
                        pcVar7 = "\0017[ven-w][%s] Outputbuf1 full!\n";
                    }
                    else
                    {
                        pcVar7 = "[ven-w][%s] Outputbuf1 full!\n";
                    }
                    CamOsPrintf(pcVar7,ven_log_filters[5].tag_str);
                }
                else
                {
                    _HalJpeClearIrq(uBaseAddr,pJpeTable,JPE_HAL_IRQ_BSPOBUF0_FULL);
                    if (ven_log_filters[5].log_level < 2)
                    {
                        pcVar7 = "\0017[ven-w][%s] Outputbuf0 full! 0x%x\n";
                    }
                    else
                    {
                        pcVar7 = "[ven-w][%s] Outputbuf0 full! 0x%x\n";
                    }
                    CamOsPrintf(pcVar7,ven_log_filters[5].tag_str,(u32)piVar14);
                    piVar14[0x21] = piVar14[0x21] + iVar15;
                    *(int *)((int)pJpeIosHandle + 0x98) = piVar14[0x22];
                    memcpy((void *)((int)pJpeIosHandle + 0x28),piVar14 + 4,0x54);
                    iVar8 = piVar14[0x1a];
                    iVar9 = piVar14[0x1b];
                    iVar12 = piVar14[0x1c];
                    *(int *)((int)pJpeIosHandle + 0x7c) = piVar14[0x19];
                    *(int *)((int)pJpeIosHandle + 0x80) = iVar8;
                    *(int *)((int)pJpeIosHandle + 0x84) = iVar9;
                    *(int *)((int)pJpeIosHandle + 0x88) = iVar12;
                    iVar8 = piVar14[0x1e];
                    *(int *)((int)pJpeIosHandle + 0x8c) = piVar14[0x1d];
                    *(int *)((int)pJpeIosHandle + 0x90) = iVar8;
                    *(int *)((int)pJpeIosHandle + 0x94) = iVar15;
                }
                uVar11 = 4;
            }
            else
            {
                *(volatile u16 *)(uBaseAddr + 0x80) = 0;
                _HalJpeClearIrq(uBaseAddr,pJpeTable,JPE_HAL_IRQ_FRAME_DONE);
                if (piVar14 != NULL)
                {
                    piVar14[0x21] = piVar14[0x21] + iVar15;
                    *(int *)((int)pJpeIosHandle + 0x98) = piVar14[0x22];
                    memcpy((void *)((int)pJpeIosHandle + 0x28),piVar14 + 4,0x54);
                    iVar8 = piVar14[0x1a];
                    iVar9 = piVar14[0x1b];
                    iVar12 = piVar14[0x1c];
                    *(int *)((int)pJpeIosHandle + 0x7c) = piVar14[0x19];
                    *(int *)((int)pJpeIosHandle + 0x80) = iVar8;
                    *(int *)((int)pJpeIosHandle + 0x84) = iVar9;
                    *(int *)((int)pJpeIosHandle + 0x88) = iVar12;
                    iVar8 = piVar14[0x1e];
                    *(int *)((int)pJpeIosHandle + 0x8c) = piVar14[0x1d];
                    *(int *)((int)pJpeIosHandle + 0x90) = iVar8;
                    *(int *)((int)pJpeIosHandle + 0x94) = iVar15;
                    *(u32 *)((int)pJpeIosHandle + 0x9c) = 2;
                    if (*(char *)((int)piVar14 + 9) == 0)
                    {
                        __memzero(&tInBufCfg,0x54);
                        tInBufCfg.tCurInBufY.uMiuAddr = *(uint32 *)(piVar14[0x20] + 4);
                        tInBufCfg.tCurInBufC.uMiuAddr = *(uint32 *)(piVar14[0x20] + 4);
                        _HalJpeResetEngine(uBaseAddr,pJpeTable,false);
                        _HalJpeSetInBuf(uBaseAddr,pJpeTable,&tInBufCfg);
                        _HalJpeResetEngine(uBaseAddr,pJpeTable,false);
                    }
                    iVar15 = *piVar14;
                    if (iVar15 != 0)
                    {
                        piVar10 = (int *)piVar14[1];
                        *(int **)(iVar15 + 4) = piVar10;
                        *piVar10 = iVar15;
                        *piVar14 = 0;
                        piVar14[1] = 0;
                        puVar13 = *(u32 **)((int)pJpeIosHandle + 0xc4);
                        *(int **)((int)pJpeIosHandle + 0xc4) = piVar14;
                        *piVar14 = (int)pJpeIosHandle + 0xc0;
                        piVar14[1] = (int)puVar13;
                        *puVar13 = piVar14;
                    }
                    goto LAB_00070aae;
                }
                uVar11 = 2;
            }
            *(u32 *)((int)pJpeIosHandle + 0x9c) = uVar11;
        }
        else
        {
            if (0 < ven_log_filters[5].log_level)
            {
                CamOsPrintf("[ven-w][%s] IMI OFlow\n",ven_log_filters[5].tag_str);
            }
            _HalJpeClearIrq(uBaseAddr,pJpeTable,JPE_HAL_IRQ_IMI_OVERFLOW);
            *(u32 *)((int)pJpeIosHandle + 0x9c) = 5;
            for (piVar14 = *(int **)((int)pJpeIosHandle + 0xb8); piVar14 != (int *)((int)pJpeIosHandle + 0xb8); piVar14 = (int *)*piVar14)
            {
                *(u8 *)((int)piVar14 + 10) = 1;
            }
        }
    }
LAB_00070aae:
    CamOsSpinUnlockIrqRestore((void *)((int)pJpeIosHandle + 0xa0));
    return 0;
}

static inline int _AddOutBuff(void *pJpeIosHandle, unsigned int phyBuffAddr, unsigned int phyBuffSize)
{
    int *piVar2;
    u32 uBaseAddr;
    JpeOutBufCfg_t tOutBufCfg;

    if ((pJpeIosHandle == NULL) || (uBaseAddr = *(u32 *)((int)pJpeIosHandle + 0x24), uBaseAddr == 0))
    {
        if (-1 < ven_log_filters[5].log_level)
        {
            CamOsPrintf("[ven-e][%s] JpeIos 0x%x uBaseAddr 0x%x, error address", ven_log_filters[5].tag_str, pJpeIosHandle, *(u32 *)((int)pJpeIosHandle + 0x24));
            return -1;
        }
        return -1;
    }
    CamOsSpinLockIrqSave((void *)((int)pJpeIosHandle + 0xa0));
    piVar2 = *(int **)((int)pJpeIosHandle + 0xb8);
    if ((piVar2 != (int *)((int)pJpeIosHandle + 0xb8)) && (piVar2 != NULL))
    {
        piVar2[0x1d] = phyBuffAddr;
        piVar2[0x1e] = phyBuffSize;
    }
    CamOsSpinUnlockIrqRestore((void *)((int)pJpeIosHandle + 0xa0));
    tOutBufCfg.tCurOutBuf.uMiuAddr = phyBuffAddr;
    tOutBufCfg.tCurOutBuf.uBufSize = phyBuffSize;
    _HalJpeSetOutBuf(uBaseAddr,(JpeTable_t *)((int)pJpeIosHandle + 200),&tOutBufCfg);
    return 0;
}

static int _EncCancel(void *pJpeIosHandle)
{
    u16 uVar1;
    int iVar2;
    u32 *puVar3;
    int *piVar4;
    int iVar5;
    volatile u16 *uBaseAddr;
    int *piVar6;
    JpeTable_t *pJpeTable;
    JpeInBufCfg_t tInBufCfg;

    uBaseAddr = *(volatile u16 **)((int)pJpeIosHandle + 0x24);
    pJpeTable = (JpeTable_t *)((int)pJpeIosHandle + 200);
    CamOsSpinLockIrqSave((void *)((int)pJpeIosHandle + 0xa0));
    piVar6 = *(int **)((int)pJpeIosHandle + 0xb8);
    if ((piVar6 == (int *)((int)pJpeIosHandle + 0xb8)) || (piVar6 == NULL))
    {
        if (3 < ven_log_filters[5].log_level)
        {
            CamOsPrintf("[ven-d][%s] %s, encodingQueue empty",ven_log_filters[5].tag_str,__func__);
        }
LAB_000707ca:
        iVar5 = -1;
    }
    else
    {
        if (*(char *)((int)piVar6 + 9) == 0)
        {
            uVar1 = uBaseAddr[0xbe];
            *(u16 *)((int)pJpeIosHandle + 0x142) = uVar1;
            if ((int)((u32)uVar1 << 0x11) < 0)
            {
                uVar1 = *uBaseAddr & 0xffce | 0x30;
                *(u16 *)((int)pJpeIosHandle + 0xd0) = uVar1;
                *uBaseAddr = uVar1;
                *(u16 *)((int)pJpeIosHandle + 0xd0) = *uBaseAddr;
            }
            __memzero(&tInBufCfg,0x54);
            _HalJpeResetEngine((u32)uBaseAddr,pJpeTable,false);
            _HalJpeSetInBuf((u32)uBaseAddr,pJpeTable,&tInBufCfg);
            _HalJpeResetEngine((u32)uBaseAddr,pJpeTable,false);
            iVar5 = *piVar6;
            if (iVar5 == 0)
            {
                iVar5 = 0;
                goto LAB_000707d2;
            }
            piVar4 = (int *)piVar6[1];
            *(int **)(iVar5 + 4) = piVar4;
            *piVar4 = iVar5;
            *piVar6 = 0;
            piVar6[1] = 0;
            puVar3 = *(u32 **)((int)pJpeIosHandle + 0xc4);
            *(int **)((int)pJpeIosHandle + 0xc4) = piVar6;
            *piVar6 = (int)pJpeIosHandle + 0xc0;
            piVar6[1] = (int)puVar3;
            *puVar3 = piVar6;
        }
        else
        {
            if ((((int *)piVar6[0x1f] != NULL) && (iVar5 = *(int *)piVar6[0x1f], iVar5 != 0)) && ((*(u16 *)(iVar5 + 4) & 0x1ff) != 0))
            {
                if (*(char *)((int)piVar6 + 10) == 0)
                {
                    *(u8 *)((int)piVar6 + 10) = 1;
                    uVar1 = _HalJpeIrqMaskConvertEnumerate2Real(pJpeTable,JPE_HAL_IRQ_FRAME_DONE);
                    iVar5 = *(int *)((int)pJpeIosHandle + 0xcc);
                    uVar1 = *(u16 *)((int)pJpeIosHandle + 0xf8) & 0xfe00 | uVar1 & 0x1ff;
                    *(u16 *)((int)pJpeIosHandle + 0xf8) = uVar1;
                    if ((iVar5 == 0) || (*(char *)(iVar5 + 4) == 0))
                    {
                        uBaseAddr[0x40] = uVar1;
                    }
                    else
                    {
                        iVar2 = *(int *)(iVar5 + 0xc);
                        *(int *)(iVar5 + 0xc) = iVar2 + 1;
                        puVar3 = (u32 *)(*(int *)(iVar5 + 8) + iVar2 * 8);
                        *puVar3 = uBaseAddr + 0x40;
                        puVar3[1] = (u32)uVar1 | (u32)((u16 *)0xffffff7f < uBaseAddr);
                    }
                    uVar1 = _HalJpeIrqMaskConvertEnumerate2Real(pJpeTable,JPE_HAL_IRQ_FRAME_DONE);
                    iVar5 = *(int *)((int)pJpeIosHandle + 0xcc);
                    uVar1 = *(u16 *)((int)pJpeIosHandle + 0x104) & 0xfe00 | uVar1 & 0x1ff;
                    *(u16 *)((int)pJpeIosHandle + 0x104) = uVar1;
                    if ((iVar5 == 0) || (*(char *)(iVar5 + 4) == 0))
                    {
                        uBaseAddr[0x4c] = uVar1;
                    }
                    else
                    {
                        iVar2 = *(int *)(iVar5 + 0xc);
                        *(int *)(iVar5 + 0xc) = iVar2 + 1;
                        puVar3 = (u32 *)(*(int *)(iVar5 + 8) + iVar2 * 8);
                        *puVar3 = uBaseAddr + 0x4c;
                        puVar3[1] = (u32)uVar1 | (u32)((u16 *)0xffffff67 < uBaseAddr);
                    }
                }
                if (0 < ven_log_filters[5].log_level)
                {
                    CamOsPrintf("[ven-w][%s] EncCancel reg_jpe_g_cmq_irq_force ignore", ven_log_filters[5].tag_str);
                }
                goto LAB_000707ca;
            }
            *(u8 *)((int)piVar6 + 10) = 1;
            uVar1 = _HalJpeIrqMaskConvertEnumerate2Real(pJpeTable,JPE_HAL_IRQ_FRAME_DONE);
            uVar1 = *(u16 *)((int)pJpeIosHandle + 0x104) & 0xfe00 | uVar1 & 0x1ff;
            *(u16 *)((int)pJpeIosHandle + 0x104) = uVar1;
            iVar5 = *(int *)((int)pJpeIosHandle + 0xcc);
            if ((iVar5 == 0) || (*(char *)(iVar5 + 4) == 0))
            {
                uBaseAddr[0x4c] = uVar1;
            }
            else
            {
                iVar2 = *(int *)(iVar5 + 0xc);
                *(int *)(iVar5 + 0xc) = iVar2 + 1;
                puVar3 = (u32 *)(*(int *)(iVar5 + 8) + iVar2 * 8);
                *puVar3 = uBaseAddr + 0x4c;
                puVar3[1] = (u32)((u16 *)0xffffff67 < uBaseAddr) | (u32)uVar1;
            }
        }
        iVar5 = 0;
    }
LAB_000707d2:
    CamOsSpinUnlockIrqRestore((void *)((int)pJpeIosHandle + 0xa0));
    return iVar5;
}

static int _EncDone(void *pJpeIosHandle, unsigned int uCtxId, JpeBitstreamInfo_t *pJpeBitStrmInfo)
{
    bool bVar1;
    int *piVar2;
    int iVar3;
    int *piVar4;
    int iVar5;

    CamOsSpinLockIrqSave((void *)((int)pJpeIosHandle + 0xa0));
    piVar4 = *(int **)((int)pJpeIosHandle + 0xc0);
    do
    {
        if (piVar4 == (int *)((int)pJpeIosHandle + 0xc0))
        {
            bVar1 = false;
            iVar5 = 0;
LAB_000705da:
            CamOsSpinUnlockIrqRestore((void *)((int)pJpeIosHandle + 0xa0));
            if (!bVar1)
            {
                if (-1 < ven_log_filters[5].log_level)
                {
                    CamOsPrintf("[ven-e][%s] not found any done task for inst(%d)\n", ven_log_filters[5].tag_str,uCtxId);
                }
                iVar5 = 8;
            }
            return iVar5;
        }
        if ((1 << (uCtxId & 0xff) & piVar4[3]) != 0)
        {
            pJpeBitStrmInfo->uHeaderLen = piVar4[0x22];
            pJpeBitStrmInfo->uOutputSize = piVar4[0x21];
            *(u8 *)(piVar4 + 2) = 0;
            iVar5 = 0;
            if (*(char *)((int)piVar4 + 10) != 0)
            {
                if (-1 < ven_log_filters[5].log_level)
                {
                    CamOsPrintf("[ven-e][%s] this Done EncQ need drop\n",ven_log_filters[5].tag_str);
                }
                iVar5 = 7;
            }
            iVar3 = *piVar4;
            if (iVar3 != 0)
            {
                piVar2 = (int *)piVar4[1];
                *(int **)(iVar3 + 4) = piVar2;
                *piVar2 = iVar3;
                *piVar4 = 0;
                piVar4[1] = 0;
            }
            bVar1 = true;
            goto LAB_000705da;
        }
        piVar4 = (int *)*piVar4;
    } while( true );
}

static codec_status_e _CheckStatus(void *pJpeIosHandle, u32 uCtxId, JpeIosInfo_t *pIosInfo)
{
    u32 uVar1;
    volatile u32 *puVar2;
    codec_status_e cVar3;

    pIosInfo->bDevEncoding = false;
    pIosInfo->bCtxEncoding = false;
    pIosInfo->uMbPosX = *(volatile u16 *)(*(volatile int *)((int)pJpeIosHandle + 0x24) + 0xd4) & 0x1ff;
    pIosInfo->uMbPosY = *(volatile u16 *)(*(volatile int *)((int)pJpeIosHandle + 0x24) + 0xd8) & 0x1ff;
    CamOsSpinLockIrqSave(pJpeIosHandle + 0xa0);
    uVar1 = 1 << (uCtxId & 0xff);
    for (puVar2 = *(u32 **)((int)pJpeIosHandle + 0xb8); puVar2 != (u32 *)((int)pJpeIosHandle + 0xb8); puVar2 = (u32 *)*puVar2)
    {
        pIosInfo->bDevEncoding = true;
        if ((uVar1 & puVar2[3]) != 0)
        {
            pIosInfo->bCtxEncoding = true;
            cVar3 = CODEC_STATE_BUSY;
            goto LAB_00079894;
        }
    }
    cVar3 = CODEC_STATE_IDLE;
LAB_00079894:
    puVar2 = *(u32 **)((int)pJpeIosHandle + 0xc0);
    do
    {
        if (puVar2 == (u32 *)((int)pJpeIosHandle + 0xc0))
        {
            CamOsSpinUnlockIrqRestore(pJpeIosHandle + 0xa0);
            return cVar3;
        }
        if ((uVar1 & puVar2[3]) != 0)
        {
            if (*(volatile s8 *)((int)puVar2 + 10) != 0)
            {
                if (3 < ven_log_filters[5].log_level)
                    CamOsPrintf("[ven-d][%s] the Done pEncQ need drop\n", ven_log_filters[5].tag_str);
                cVar3 = CODEC_STATE_DROP_FRAME;
            }
            else
                cVar3 = CODEC_STATE_DONE;
            CamOsSpinUnlockIrqRestore(pJpeIosHandle + 0xa0);
            return cVar3;
        }
        puVar2 = (u32 *)*puVar2;
    } while ( true );
}

JpeIosCB_t *JpeIosAcquire(char *tags)
{
    JpeIosCB_t *p0;

    if (tags != NULL)
    {
        ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + 1;
        p0 = CamOsMemCalloc(1,0x17c);
        if (p0 != NULL)
        {
            __memzero(p0,0x17c);
            p0->release = _Release;
            p0->setBank = _SetBank;
            p0->encFire = _EncFire;
            p0->isrFunc = _IsrFunc;
            p0->addOutBuff = _AddOutBuff;
            p0->encCancel = _EncCancel;
            p0->encDone = _EncDone;
            p0->checkStatus = _CheckStatus;
            p0[5].setBank = (void *)&p0[5].setBank;
            p0[5].encFire = (void *)&p0[5].setBank;
            p0[5].isrFunc = (void *)&p0[5].isrFunc;
            p0[5].irqMask = (void *)&p0[5].isrFunc;
            CamOsSpinInit(&p0[4].irqMask);
            return p0;
        }
        if (-1 < ven_log_filters[5].log_level)
        {
            CamOsPrintf("[ven-e][%s] %s, allc pJpeIos fial\n",ven_log_filters[5].tag_str, (char *)ven_log_filters[5].log_level);
        }
    }
    return NULL;
}
