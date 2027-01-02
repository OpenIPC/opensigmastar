#include <linux/string.h>
#include "../inc/hal_jpe_defs.h"
#include "cam_os_wrapper.h"
#include "../../../../../drv/common/inc/drv_venc_sys.h"
#include "../../../common/inc/mhve_def.h"
#include "../inc/hal_jpe_ios.h"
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

static u16 _HalJpeIrqMaskConvertEnumerate2Real(JpeTable_t *pJpeTable, JpeHalIrqEvent_e mask);
static JpeHalIrqEvent_e _HalJpeGetIrqCheck(u32 uBaseAddr, JpeTable_t *pJpeTable, JpeHalIrqEvent_e mask);
static void _HalJpeClearIrq(u32 uBaseAddr, JpeTable_t *pJpeTable, JpeHalIrqEvent_e nMask);
static int __HalJpeSetOutBuf(u32 uBaseAddr, JpeTable_t *pJpeTable, u32 addr, u32 id);
static int _HalJpeSetOutBuf(u32 uBaseAddr, JpeTable_t *pJpeTable, JpeOutBufCfg_t *pOutBufCfg);
static int _HalJpeQTableEntryRead(JpeTable_t *pJpeTable, u32 uBaseAddr, u16 index, u16 *value);
static int _HalJpeQTableEntryWrite(JpeTable_t *pJpeTable, u32 uBaseAddr, u16 index, u16 value);
static int _HalJpeSetInBuf(u32 uBaseAddr, JpeTable_t *pJpeTable, JpeInBufCfg_t *ptInBufCfg);
static int _HalJpeResetEngine(u32 uBaseAddr, JpeTable_t *pJpeTable, bool bInternalReset);
static int _Release(void *pJpeIosHandle);
static int _SetBank(void *pJpeIosHandle, JpeRegIndex_t *pReg);
static int _EncFire(void *pJpeIosHandle, void *pJob);
static int _IsrFunc(void *pJpeIosHandle, void *mask);
static int _AddOutBuff(void *pJpeIosHandle, u32 phyBuffAddr, u32 phyBuffSize);
static int _EncCancel(void *pJpeIosHandle);
static int _EncDone(void *pJpeIosHandle, u32 uCtxId, JpeBitstreamInfo_t *pJpeBitStrmInfo);
static codec_status_e _CheckStatus(void *pJpeIosHandle, u32 uCtxId, JpeIosInfo_t *pIosInfo);
JpeIosCB_t *JpeIosAcquire(char *tags);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE_IOS;

static u16 _HalJpeIrqMaskConvertEnumerate2Real(JpeTable_t *pJpeTable, JpeHalIrqEvent_e mask)
{
    u16 uVar1;

    uVar1 = (u16)mask;
    if (((mask & 0x10000000) != 0) && (-1 < (int)((u32)*(volatile u8 *)((int)&pJpeTable->uReg73 + 1) << 0x1c)))
    {
        uVar1 = uVar1 | 0x10;
    }
    if (((mask & 0x20000000) != 0) && ((int)((u32)*(volatile u8 *)((int)&pJpeTable->uReg73 + 1) << 0x1c) < 0))
    {
        uVar1 = uVar1 | 0x10;
    }
    if (((mask & 0x40000000) != 0) && (-1 < (int)((u32)*(volatile u8 *)((int)&pJpeTable->uReg73 + 1) << 0x1d)))
    {
        uVar1 = uVar1 | 0x40;
    }
    if (((int)mask < 0) && ((int)((u32)*(volatile u8 *)((int)&pJpeTable->uReg73 + 1) << 0x1d) < 0))
    {
        uVar1 = uVar1 | 0x40;
    }
    return uVar1;
}

static JpeHalIrqEvent_e _HalJpeGetIrqCheck(u32 uBaseAddr, JpeTable_t *pJpeTable, JpeHalIrqEvent_e mask)
{
    JpeHalIrqEvent_e JVar1;
    JpeHalIrqEvent_e JVar2;

    JVar2 = (JpeHalIrqEvent_e)*(volatile u16 *)(uBaseAddr + 0x78);
    JVar1 = JVar2 & 0xffffffaf;
    if (JVar2 & 0x10)
        JVar1 = ((int)((u32)*(volatile u8 *)((int)&pJpeTable->uReg73 + 1) << 0x1c) < 0) ? JVar1 | JPE_HAL_IRQ_VS : JVar1 | JPE_HAL_IRQ_TXIP_TIMEOUT;
    if (JVar2 & 0x40)
    {
        JVar1 = ((int)((u32)*(volatile u8 *)((int)&pJpeTable->uReg73 + 1) << 0x1d) < 0) ? JVar1 | JPE_HAL_IRQ_VIU_ROW_DONE : JVar1 | JPE_HAL_IRQ_NET_TRIGGER;
        return JVar1 & mask;
    }
    return JVar1 & mask;
}

static void _HalJpeClearIrq(u32 uBaseAddr, JpeTable_t *pJpeTable, JpeHalIrqEvent_e nMask)
{
    pJpeTable->uReg1d.nReg1d = JPE_REG_R(uBaseAddr, 0x1d);

    pJpeTable->uReg1d.tReg1d.reg_jpe_g_irq_clr = _HalJpeIrqMaskConvertEnumerate2Real(pJpeTable, nMask);
    JPE_REG_W(uBaseAddr, 0x1d, pJpeTable->uReg1d.tReg1d.reg_jpe_g_irq_clr);
    pJpeTable->uReg1d.nReg1d = JPE_REG_R(uBaseAddr, 0x1d);
}

static int __HalJpeSetOutBuf(u32 uBaseAddr, JpeTable_t *pJpeTable, u32 addr, u32 id)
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
        *(volatile u32 *)(puVar5 + uVar4) = (uBaseAddr + 0xf0 & 0xffffff) >> 1;
        *(volatile u32 *)((int)puVar5 + uVar4 * 8 + 4) = (addr & 0x3ffff) >> 2;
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
        *(volatile u32 *)(puVar5 + uVar4) = (uBaseAddr + 0xf4 & 0xffffff) >> 1;
        *(volatile u32 *)((int)puVar5 + uVar4 * 8 + 4) = (u32)uVar1;
    }
    else
        *(volatile u16 *)(uBaseAddr + 0xf4) = uVar1;
    *(volatile u8 *)&pJpeTable->uReg3e = *(volatile u8 *)&pJpeTable->uReg3e | 1;
    pJVar3 = pJpeTable->regs;
    uVar1 = (pJpeTable->uReg3e).nReg3e;
    if (pJVar3 != NULL && pJVar3->bCmdqEnable != false)
    {
        pJVar3->uCmdqMutiCount = pJVar3->uCmdqMutiCount + 1;
        pJVar3 = pJpeTable->regs;
        puVar5 = pJVar3->pCmdqBuf;
        uVar4 = pJVar3->uCmdqCount;
        pJVar3->uCmdqCount = uVar4 + 1;
        *(volatile u32 *)(puVar5 + uVar4) = (uBaseAddr + 0xf8 & 0xffffff) >> 1;
        *(volatile u32 *)((int)puVar5 + uVar4 * 8 + 4) = (u32)uVar1;
    }
    else
        *(volatile u16 *)(uBaseAddr + 0xf8) = uVar1;
    return 0;
}

static int _HalJpeSetOutBuf(u32 uBaseAddr, JpeTable_t *pJpeTable, JpeOutBufCfg_t *pOutBufCfg)
{
    u16 uVar1;
    u16 uVar2;
    uint64 *puVar3;
    JpeReg_t *pJVar4;
    uint32 uVar5;
    u32 uVar6;
    u32 uVar7;

    uVar7 = uBaseAddr + 0xec;
    pJVar4 = pJpeTable->regs;
    uVar6 = (pJpeTable->uReg3b).nReg3b & 0xfffff840 | 0x400;
    uVar2 = uVar6;
    (pJpeTable->uReg3b).nReg3b = uVar2;
    if (pJVar4 != NULL && pJVar4->bCmdqEnable != false)
    {
        pJVar4->uCmdqMutiCount = pJVar4->uCmdqMutiCount + 1;
        pJVar4 = pJpeTable->regs;
        puVar3 = pJVar4->pCmdqBuf;
        uVar5 = pJVar4->uCmdqCount;
        pJVar4->uCmdqCount = uVar5 + 1;
        *(volatile u32 *)(puVar3 + uVar5) = (uVar7 & 0xffffff) >> 1;
        *(volatile u32 *)((int)puVar3 + uVar5 * 8 + 4) = uVar6;
    }
    else
        *(volatile u16 *)(uBaseAddr + 0xec) = uVar2;
    *(volatile u8 *)((int)&pJpeTable->uReg3b + 1) = *(volatile u8 *)((int)&pJpeTable->uReg3b + 1) & 0xfb;
    __HalJpeSetOutBuf(uBaseAddr,pJpeTable,(pOutBufCfg->tCurOutBuf).uMiuAddr,0);
    __HalJpeSetOutBuf(uBaseAddr,pJpeTable, ((pOutBufCfg->tCurOutBuf).uMiuAddr + (pOutBufCfg->tCurOutBuf).uBufSize) - 1,1);
    *(volatile u8 *)&pJpeTable->uReg3b = *(volatile u8 *)&pJpeTable->uReg3b | 1;
    pJVar4 = pJpeTable->regs;
    uVar1 = (pJpeTable->uReg3b).nReg3b;
    if (pJVar4 != NULL && pJVar4->bCmdqEnable != false)
    {
        pJVar4->uCmdqMutiCount = pJVar4->uCmdqMutiCount + 1;
        pJVar4 = pJpeTable->regs;
        puVar3 = pJVar4->pCmdqBuf;
        uVar5 = pJVar4->uCmdqCount;
        pJVar4->uCmdqCount = uVar5 + 1;
        *(volatile u32 *)(puVar3 + uVar5) = (uVar7 & 0xffffff) >> 1;
        *(volatile u32 *)((int)puVar3 + uVar5 * 8 + 4) = (u32)uVar1;
    }
    else
        *(volatile u16 *)(uBaseAddr + 0xec) = uVar1;
    pJVar4 = pJpeTable->regs;
    uVar6 = (pJpeTable->uReg3b).nReg3b & 0xfffffbfe | 0x400;
    uVar2 = uVar6;
    (pJpeTable->uReg3b).nReg3b = uVar2;
    if (pJVar4 != NULL && pJVar4->bCmdqEnable != false)
    {
        pJVar4->uCmdqMutiCount = pJVar4->uCmdqMutiCount + 1;
        pJVar4 = pJpeTable->regs;
        puVar3 = pJVar4->pCmdqBuf;
        uVar5 = pJVar4->uCmdqCount;
        pJVar4->uCmdqCount = uVar5 + 1;
        *(volatile u32 *)(puVar3 + uVar5) = (uVar7 & 0xffffff) >> 1;
        *(volatile u32 *)((int)puVar3 + uVar5 * 8 + 4) = uVar6;
    }
    else
        *(volatile u16 *)(uBaseAddr + 0xec) = uVar2;
    *(volatile u8 *)((int)&pJpeTable->uReg3b + 1) = *(volatile u8 *)((int)&pJpeTable->uReg3b + 1) & 0xfb;
    return 0;
}

static int _HalJpeQTableEntryRead(JpeTable_t *pJpeTable, u32 uBaseAddr, u16 index, u16 *value)
{
    u8 bVar1;
    u16 uVar2;
    int iVar3;
    JpeReg_t *pJVar4;
    uint32 uVar5;
    uint64 *puVar6;
    bool bVar7;

    bVar1 = *(volatile u8 *)&pJpeTable->uReg49;
    (pJpeTable->uReg49).tReg49.reg_jpe_s_tbc_adr = index;
    pJVar4 = pJpeTable->regs;
    *(volatile u8 *)&pJpeTable->uReg49 = bVar1 & 0xfe;
    *(volatile u8 *)((int)&pJpeTable->uReg48 + 1) = *(volatile u8 *)((int)&pJpeTable->uReg48 + 1) | 0x10;
    uVar2 = (pJpeTable->uReg49).nReg49;
    if (pJVar4 != NULL && pJVar4->bCmdqEnable != false)
    {
        puVar6 = pJVar4->pCmdqBuf;
        uVar5 = pJVar4->uCmdqCount;
        pJVar4->uCmdqCount = uVar5 + 1;
        *(volatile u32 *)(puVar6 + uVar5) = uBaseAddr + 0x124;
        *(volatile u32 *)((int)puVar6 + uVar5 * 8 + 4) = (u32)uVar2 | (u32)(0xfffffedb < uBaseAddr);
    }
    else
        *(volatile u16 *)(uBaseAddr + 0x124) = uVar2;
    pJVar4 = pJpeTable->regs;
    uVar2 = (pJpeTable->uReg48).nReg48;
    if (pJVar4 != NULL && pJVar4->bCmdqEnable != false)
    {
        puVar6 = pJVar4->pCmdqBuf;
        uVar5 = pJVar4->uCmdqCount;
        pJVar4->uCmdqCount = uVar5 + 1;
        *(volatile u32 *)(puVar6 + uVar5) = uBaseAddr + 0x120;
        *(volatile u32 *)((int)puVar6 + uVar5 * 8 + 4) = (u32)uVar2 | (u32)(0xfffffedf < uBaseAddr);
    }
    else
        *(volatile u16 *)(uBaseAddr + 0x120) = uVar2;
    iVar3 = 10;
    *(volatile u8 *)((int)&pJpeTable->uReg48 + 1) = *(volatile u8 *)((int)&pJpeTable->uReg48 + 1) & 0xef;
    do
    {
        bVar7 = iVar3 == 0;
        iVar3 = iVar3 + -1;
        if (bVar7)
            return -1;
        uVar2 = *(volatile u16 *)(uBaseAddr + 0x124);
        (pJpeTable->uReg49).nReg49 = uVar2;
    } while ((uVar2 & 0x4) == 0);
    *(volatile u8 *)&pJpeTable->uReg49 = *(volatile u8 *)&pJpeTable->uReg49 | 2;
    pJVar4 = pJpeTable->regs;
    uVar2 = (pJpeTable->uReg49).nReg49;
    if (pJVar4 != NULL && pJVar4->bCmdqEnable != false)
    {
        puVar6 = pJVar4->pCmdqBuf;
        uVar5 = pJVar4->uCmdqCount;
        pJVar4->uCmdqCount = uVar5 + 1;
        *(volatile u32 *)(puVar6 + uVar5) = uBaseAddr + 0x124;
        *(volatile u32 *)((int)puVar6 + uVar5 * 8 + 4) = (u32)(0xfffffedb < uBaseAddr) | (u32)uVar2;
    }
    else
        *(volatile u16 *)(uBaseAddr + 0x124) = uVar2;
    *(volatile u8 *)&pJpeTable->uReg49 = *(volatile u8 *)&pJpeTable->uReg49 & 0xfd;
    *value = *(volatile u16 *)(uBaseAddr + 300);
    return iVar3;
}

static int _HalJpeQTableEntryWrite(JpeTable_t *pJpeTable, u32 uBaseAddr, u16 index, u16 value)
{
    u16 uVar2;
    uint32 uVar3;
    int iVar4;
    JpeReg_t *pJVar5;
    uint64 *puVar6;
    u32 uVar7;
    bool bVar8;

    (pJpeTable->uReg4a).tReg4a.reg_jpe_s_tbc_wdata = value;
    (pJpeTable->uReg49).tReg49.reg_jpe_s_tbc_adr = index;
    uVar2 = (pJpeTable->uReg4a).nReg4a;
    *(volatile u8 *)&pJpeTable->uReg49 = (*(volatile u8 *)&pJpeTable->uReg49) | 1;
    *(volatile u8 *)((int)&pJpeTable->uReg48 + 1) = *(volatile u8 *)((int)&pJpeTable->uReg48 + 1) | 0x10;
    pJVar5 = pJpeTable->regs;
    if (pJVar5 != NULL && pJVar5->bCmdqEnable != false)
    {
        puVar6 = pJVar5->pCmdqBuf;
        uVar3 = pJVar5->uCmdqCount;
        pJVar5->uCmdqCount = uVar3 + 1;
        *(volatile u32 *)(puVar6 + uVar3) = uBaseAddr + 0x128;
        *(volatile u32 *)((int)puVar6 + uVar3 * 8 + 4) = (u32)uVar2 | (u32)(0xfffffed7 < uBaseAddr);
    }
    else
        *(volatile u16 *)(uBaseAddr + 0x128) = uVar2;
    pJVar5 = pJpeTable->regs;
    uVar2 = (pJpeTable->uReg49).nReg49;
    if (pJVar5 != NULL && pJVar5->bCmdqEnable != false)
    {
        puVar6 = pJVar5->pCmdqBuf;
        uVar3 = pJVar5->uCmdqCount;
        pJVar5->uCmdqCount = uVar3 + 1;
        *(volatile u32 *)(puVar6 + uVar3) = uBaseAddr + 0x124;
        *(volatile u32 *)((int)puVar6 + uVar3 * 8 + 4) = (u32)uVar2 | (u32)(0xfffffedb < uBaseAddr);
    }
    else
        *(volatile u16 *)(uBaseAddr + 0x124) = uVar2;
    pJVar5 = pJpeTable->regs;
    uVar2 = (pJpeTable->uReg48).nReg48;
    if (pJVar5 != NULL && pJVar5->bCmdqEnable != false)
    {
        puVar6 = pJVar5->pCmdqBuf;
        uVar3 = pJVar5->uCmdqCount;
        pJVar5->uCmdqCount = uVar3 + 1;
        *(volatile u32 *)(puVar6 + uVar3) = uBaseAddr + 0x120;
        *(volatile u32 *)((int)puVar6 + uVar3 * 8 + 4) = (u32)uVar2 | (u32)(0xfffffedf < uBaseAddr);
    }
    else
        *(volatile u16 *)(uBaseAddr + 0x120) = uVar2;
    *(volatile u8 *)((int)&pJpeTable->uReg48 + 1) = *(volatile u8 *)((int)&pJpeTable->uReg48 + 1) & 0xef;
    pJVar5 = pJpeTable->regs;
    if (pJVar5->bCmdqEnable != false)
    {
        *(volatile u8 *)&pJpeTable->uReg49 = *(volatile u8 *)&pJpeTable->uReg49 | 4;
        uVar2 = (pJpeTable->uReg49).nReg49;
        if (pJVar5 != NULL && pJVar5->bCmdqEnable != false)
        {
            puVar6 = pJVar5->pCmdqBuf;
            uVar3 = pJVar5->uCmdqCount;
            pJVar5->uCmdqCount = uVar3 + 1;
            *(volatile u32 *)(puVar6 + uVar3) = uBaseAddr + 0x124;
            *(volatile u32 *)((int)puVar6 + uVar3 * 8 + 4) = (u32)uVar2 | (u32)(0xfffffedb < uBaseAddr) | 0x30000;
        }
        else
            *(volatile u16 *)(uBaseAddr + 0x124) = uVar2;
        *(volatile u8 *)&pJpeTable->uReg49 = *(volatile u8 *)&pJpeTable->uReg49 & 0xf9 | 2;
        pJVar5 = pJpeTable->regs;
        uVar2 = (pJpeTable->uReg49).nReg49;
        if (pJVar5 != NULL && pJVar5->bCmdqEnable != false)
        {
            puVar6 = pJVar5->pCmdqBuf;
            uVar3 = pJVar5->uCmdqCount;
            uVar7 = uVar3 + 1;
            pJVar5->uCmdqCount = uVar7;
            if (0xfffffedb < uBaseAddr)
                uVar7 = 1;
            *(volatile u32 *)(puVar6 + uVar3) = uBaseAddr + 0x124;
            if (0xfffffedb >= uBaseAddr)
                uVar7 = 0;
            *(volatile u32 *)((int)puVar6 + uVar3 * 8 + 4) = uVar2 | uVar7;
        }
        else
            *(volatile u16 *)(uBaseAddr + 0x124) = uVar2;
        iVar4 = 10;
        *(volatile u8 *)&pJpeTable->uReg49 = *(volatile u8 *)&pJpeTable->uReg49 & 0xfd;
    }
    else
    {
        iVar4 = 10;
        do
        {
            bVar8 = iVar4 == 0;
            iVar4 = iVar4 + -1;
            if (bVar8)
                return -1;
            uVar2 = *(volatile u16 *)(uBaseAddr + 0x124);
            (pJpeTable->uReg49).nReg49 = uVar2;
        } while ((uVar2 & 0x4) == 0);
        *(volatile u8 *)&pJpeTable->uReg49 = *(volatile u8 *)&pJpeTable->uReg49 | 2;
        uVar2 = (pJpeTable->uReg49).nReg49;
        if (pJVar5 != NULL && pJVar5->bCmdqEnable != false)
        {
            puVar6 = pJVar5->pCmdqBuf;
            uVar3 = pJVar5->uCmdqCount;
            uVar7 = uVar3 + 1;
            pJVar5->uCmdqCount = uVar7;
            if (0xfffffedb < uBaseAddr)
                uVar7 = 1;
            *(volatile u32 *)(puVar6 + uVar3) = uBaseAddr + 0x124;
            if (0xfffffedb >= uBaseAddr)
                uVar7 = 0;
            *(volatile u32 *)((int)puVar6 + uVar3 * 8 + 4) = uVar2 | uVar7;
        }
        else
            *(volatile u16 *)(uBaseAddr + 0x124) = uVar2;
        *(volatile u8 *)&pJpeTable->uReg49 = *(volatile u8 *)&pJpeTable->uReg49 & 0xfd;
    }
    return iVar4;
}

static int _HalJpeSetInBuf(u32 uBaseAddr, JpeTable_t *pJpeTable, JpeInBufCfg_t *ptInBufCfg)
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
    (pJpeTable->uReg07).tReg07.reg_jpe_g_buf_y_adr0_high = *(volatile u8 *)((int)&(ptInBufCfg->tCurInBufY).uMiuAddr + 3);
    (pJpeTable->uReg08).nReg08 = 0;
    (pJpeTable->uReg09).tReg09.reg_jpe_g_buf_y_adr1_high = 0;
    (pJpeTable->uReg0a).nReg0a = (u16)((ptInBufCfg->tCurInBufC).uMiuAddr >> 8);
    bVar2 = *(volatile u8 *)((int)&(ptInBufCfg->tCurInBufC).uMiuAddr + 3);
    (pJpeTable->uReg0c).nReg0c = 0;
    (pJpeTable->uReg0d).tReg0d.reg_jpe_g_buf_c_adr1_high = 0;
    (pJpeTable->uReg0b).tReg0b.reg_jpe_g_buf_c_adr0_high = bVar2;
    pJVar4 = pJpeTable->regs;
    if (pJVar4 != NULL && pJVar4->bCmdqEnable != false)
    {
        pJVar4->uCmdqMutiCount = pJVar4->uCmdqMutiCount + 1;
        pJVar4 = pJpeTable->regs;
        puVar7 = pJVar4->pCmdqBuf;
        uVar5 = pJVar4->uCmdqCount;
        pJVar4->uCmdqCount = uVar5 + 1;
        *(volatile u32 *)(puVar7 + uVar5) = (uBaseAddr + 0x18 & 0xffffff) >> 1;
        *(volatile u32 *)((int)puVar7 + uVar5 * 8 + 4) = (uVar6 & 0xffffff) >> 8;
    }
    else
        *(volatile u16 *)(uBaseAddr + 0x18) = uVar3;
    pJVar4 = pJpeTable->regs;
    uVar1 = (pJpeTable->uReg07).nReg07;
    if (pJVar4 != NULL && pJVar4->bCmdqEnable != false)
    {
        pJVar4->uCmdqMutiCount = pJVar4->uCmdqMutiCount + 1;
        pJVar4 = pJpeTable->regs;
        puVar7 = pJVar4->pCmdqBuf;
        uVar5 = pJVar4->uCmdqCount;
        pJVar4->uCmdqCount = uVar5 + 1;
        *(volatile u32 *)(puVar7 + uVar5) = (uBaseAddr + 0x1c & 0xffffff) >> 1;
        *(volatile u32 *)((int)puVar7 + uVar5 * 8 + 4) = (u32)uVar1;
    }
    else
        *(volatile u16 *)(uBaseAddr + 0x1c) = uVar1;
    pJVar4 = pJpeTable->regs;
    uVar1 = (pJpeTable->uReg0a).nReg0a;
    if (pJVar4 != NULL && pJVar4->bCmdqEnable != false)
    {
        pJVar4->uCmdqMutiCount = pJVar4->uCmdqMutiCount + 1;
        pJVar4 = pJpeTable->regs;
        puVar7 = pJVar4->pCmdqBuf;
        uVar5 = pJVar4->uCmdqCount;
        pJVar4->uCmdqCount = uVar5 + 1;
        *(volatile u32 *)(puVar7 + uVar5) = (uBaseAddr + 0x28 & 0xffffff) >> 1;
        *(volatile u32 *)((int)puVar7 + uVar5 * 8 + 4) = (u32)uVar1;
    }
    else
        *(volatile u16 *)(uBaseAddr + 0x28) = uVar1;
    pJVar4 = pJpeTable->regs;
    uVar1 = (pJpeTable->uReg0b).nReg0b;
    if (pJVar4 != NULL && pJVar4->bCmdqEnable != false)
    {
        pJVar4->uCmdqMutiCount = pJVar4->uCmdqMutiCount + 1;
        pJVar4 = pJpeTable->regs;
        puVar7 = pJVar4->pCmdqBuf;
        uVar5 = pJVar4->uCmdqCount;
        pJVar4->uCmdqCount = uVar5 + 1;
        *(volatile u32 *)(puVar7 + uVar5) = (uBaseAddr + 0x2c & 0xffffff) >> 1;
        *(volatile u32 *)((int)puVar7 + uVar5 * 8 + 4) = (u32)uVar1;
    }
    else
        *(volatile u16 *)(uBaseAddr + 0x2c) = uVar1;
    return 0;
}

static int _HalJpeResetEngine(u32 uBaseAddr, JpeTable_t *pJpeTable, bool bInternalReset)
{
    u16 uVar1;
    JpeReg_t *pJVar3;
    u32 uVar4;
    uint32 uVar5;
    uint64 *puVar6;

    *(volatile u8 *)&pJpeTable->uReg00 = *(volatile u8 *)&pJpeTable->uReg00 | 1;
    pJVar3 = pJpeTable->regs;
    uVar1 = (pJpeTable->uReg00).nReg00;
    if (pJVar3 != NULL && pJVar3->bCmdqEnable != false)
    {
        puVar6 = pJVar3->pCmdqBuf;
        uVar5 = pJVar3->uCmdqCount;
        pJVar3->uCmdqCount = uVar5 + 1;
        *(volatile u32 *)(puVar6 + uVar5) = uBaseAddr;
        *(volatile u32 *)((int)puVar6 + uVar5 * 8 + 4) = (u32)uVar1;
    }
    else
        *(volatile u16 *)uBaseAddr = uVar1;
    *(volatile u8 *)&pJpeTable->uReg00 = *(volatile u8 *)&pJpeTable->uReg00 & 0xfe;
    if (bInternalReset)
    {
        pJVar3 = pJpeTable->regs;
        *(volatile u8 *)((int)&pJpeTable->uReg18 + 1) = *(volatile u8 *)((int)&pJpeTable->uReg18 + 1) & 0x7f;
        uVar1 = (pJpeTable->uReg18).nReg18;
        if ((pJVar3 == NULL) || (pJVar3->bCmdqEnable == false))
        {
            *(volatile u16 *)(uBaseAddr + 0x60) = uVar1;
        }
        else
        {
            puVar6 = pJVar3->pCmdqBuf;
            uVar5 = pJVar3->uCmdqCount;
            pJVar3->uCmdqCount = uVar5 + 1;
            *(volatile u32 *)(puVar6 + uVar5) = uBaseAddr + 0x60;
            *(volatile u32 *)((int)puVar6 + uVar5 * 8 + 4) = (u32)uVar1 | (u32)(0xffffff9f < uBaseAddr);
        }
    }
    pJVar3 = pJpeTable->regs;
    uVar4 = (pJpeTable->uReg00).nReg00 & 0x7ffd;
    (pJpeTable->uReg00).nReg00 = (uVar4);
    if (pJVar3 != NULL && pJVar3->bCmdqEnable != false)
    {
        puVar6 = pJVar3->pCmdqBuf;
        uVar5 = pJVar3->uCmdqCount;
        pJVar3->uCmdqCount = uVar5 + 1;
        *(volatile u32 *)(puVar6 + uVar5) = uBaseAddr;
        *(volatile u32 *)((int)puVar6 + uVar5 * 8 + 4) = uVar4;
    }
    else
        *(volatile u16 *)uBaseAddr = ((u16)uVar4);
    pJVar3 = pJpeTable->regs;
    uVar1 = (pJpeTable->uReg00).nReg00;
    if (pJVar3 != NULL && pJVar3->bCmdqEnable != false)
    {
        puVar6 = pJVar3->pCmdqBuf;
        uVar5 = pJVar3->uCmdqCount;
        pJVar3->uCmdqCount = uVar5 + 1;
        *(volatile u32 *)(puVar6 + uVar5) = uBaseAddr;
        *(volatile u32 *)((int)puVar6 + uVar5 * 8 + 4) = (u32)uVar1;
    }
    else
        *(volatile u16 *)uBaseAddr = uVar1;
    pJVar3 = pJpeTable->regs;
    uVar1 = (pJpeTable->uReg00).nReg00;
    if (pJVar3 != NULL && pJVar3->bCmdqEnable != false)
    {
        puVar6 = pJVar3->pCmdqBuf;
        uVar5 = pJVar3->uCmdqCount;
        pJVar3->uCmdqCount = uVar5 + 1;
        *(volatile u32 *)(puVar6 + uVar5) = uBaseAddr;
        *(volatile u32 *)((int)puVar6 + uVar5 * 8 + 4) = (u32)uVar1;
    }
    else
        *(volatile u16 *)uBaseAddr = uVar1;
    pJVar3 = pJpeTable->regs;
    uVar1 = (pJpeTable->uReg00).nReg00;
    if (pJVar3 != NULL && pJVar3->bCmdqEnable != false)
    {
        puVar6 = pJVar3->pCmdqBuf;
        uVar5 = pJVar3->uCmdqCount;
        pJVar3->uCmdqCount = uVar5 + 1;
        *(volatile u32 *)(puVar6 + uVar5) = uBaseAddr;
        *(volatile u32 *)((int)puVar6 + uVar5 * 8 + 4) = (u32)uVar1;
    }
    else
        *(volatile u16 *)uBaseAddr = uVar1;
    pJVar3 = pJpeTable->regs;
    uVar1 = (pJpeTable->uReg00).nReg00;
    if (pJVar3 != NULL && pJVar3->bCmdqEnable != false)
    {
        puVar6 = pJVar3->pCmdqBuf;
        uVar5 = pJVar3->uCmdqCount;
        pJVar3->uCmdqCount = uVar5 + 1;
        *(volatile u32 *)(puVar6 + uVar5) = uBaseAddr;
        *(volatile u32 *)((int)puVar6 + uVar5 * 8 + 4) = (u32)uVar1;
    }
    else
        *(volatile u16 *)uBaseAddr = uVar1;
    *(volatile u8 *)&pJpeTable->uReg00 = *(volatile u8 *)&pJpeTable->uReg00 | 2;
    pJVar3 = pJpeTable->regs;
    uVar1 = (pJpeTable->uReg00).nReg00;
    if (pJVar3 != NULL && pJVar3->bCmdqEnable != false)
    {
        puVar6 = pJVar3->pCmdqBuf;
        uVar5 = pJVar3->uCmdqCount;
        pJVar3->uCmdqCount = uVar5 + 1;
        *(volatile u32 *)(puVar6 + uVar5) = uBaseAddr;
        *(volatile u32 *)((int)puVar6 + uVar5 * 8 + 4) = (u32)uVar1;
    }
    else
        *(volatile u16 *)uBaseAddr = uVar1;
    if (bInternalReset)
    {
        *(volatile u8 *)((int)&pJpeTable->uReg18 + 1) = *(volatile u8 *)((int)&pJpeTable->uReg18 + 1) | 0x80;
        pJVar3 = pJpeTable->regs;
        uVar1 = (pJpeTable->uReg18).nReg18;
        if ((pJVar3 == NULL) || (pJVar3->bCmdqEnable == false))
        {
            *(volatile u16 *)(uBaseAddr + 0x60) = uVar1;
        }
        else
        {
            puVar6 = pJVar3->pCmdqBuf;
            uVar5 = pJVar3->uCmdqCount;
            uVar4 = uVar5 + 1;
            pJVar3->uCmdqCount = uVar4;
            if (0xffffff9f < uBaseAddr)
                uVar4 = 1;
            *(volatile u32 *)(puVar6 + uVar5) = uBaseAddr + 0x60;
            if (0xffffff9f >= uBaseAddr)
                uVar4 = 0;
            *(volatile u32 *)((int)puVar6 + uVar5 * 8 + 4) = uVar1 | uVar4;
        }
        return 0;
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
    u16 uVar2;
    u16 uVar3;
    int iVar4;
    volatile int *piVar5;
    int iVar6;
    volatile int *piVar7;
    u32 uVar8;
    volatile u16 *uBaseAddr;
    JpeTable_t *pJpeTable;
    int iVar9;
    int iVar10;
    u32 uVar11;
    int iVar12;
    u16 local_2a[3];

    pJpeTable = (JpeTable_t *)((int)pJob + 0x1c);
    iVar6 = *(volatile int *)pJob;
    uBaseAddr = *(u16 **)((int)pJpeIosHandle + 0x24);
    iVar12 = *(volatile int *)(iVar6 + 0x10);
    if (3 < ven_log_filters[5].log_level)
        CamOsPrintf("[ven-d][%s] CtxId %x, pEncQ %p, pDumpReg %p\n", ven_log_filters[5].tag_str, *(volatile u32 *)(iVar6 + 0xc), iVar6, **(u32 **)(iVar6 + 0x7c));
    CamOsSpinLockIrqSave((int)pJpeIosHandle + 0xa0);
    piVar7 = *(int **)pJob;
    piVar5 = *(int **)((int)pJpeIosHandle + 0xbc);
    *(int **)((int)pJpeIosHandle + 0xbc) = piVar7;
    *piVar7 = (int)pJpeIosHandle + 0xb8;
    piVar7[1] = (int)piVar5;
    *piVar5 = (int)piVar7;
    CamOsSpinUnlockIrqRestore((int)pJpeIosHandle + 0xa0);
    *(volatile u16 *)((int)pJob + 0x60) = *(volatile u16 *)((int)pJob + 0x60) & 0xf800 | 0x7ff;
    uVar2 = *(volatile u16 *)((int)pJob + 0x66) & 0xf800;
    *(volatile u16 *)((int)pJob + 0x66) = uVar2;
    *(volatile u16 *)((int)pJob + 0x54) = *(volatile u16 *)((int)pJob + 0x54) & 0xf800 | 0x7ff;
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    if (iVar6 != 0 && *(volatile s8 *)(iVar6 + 4) != 0)
    {
        iVar9 = *(volatile int *)(iVar6 + 8);
        iVar4 = *(volatile int *)(iVar6 + 0xc);
        *(volatile int *)(iVar6 + 0xc) = iVar4 + 1;
        *(u16 **)(iVar9 + iVar4 * 8) = uBaseAddr + 0x4c;
        *(volatile u32 *)(iVar9 + iVar4 * 8 + 4) = (u32)((u16 *)0xffffff67 < uBaseAddr) | (u32)uVar2;
    }
    else
        uBaseAddr[0x4c] = uVar2;
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0x54);
    if (iVar6 != 0 && *(volatile s8 *)(iVar6 + 4) != 0)
    {
        iVar9 = *(volatile int *)(iVar6 + 8);
        iVar4 = *(volatile int *)(iVar6 + 0xc);
        *(volatile int *)(iVar6 + 0xc) = iVar4 + 1;
        *(u16 **)(iVar9 + iVar4 * 8) = uBaseAddr + 0x3a;
        *(volatile u32 *)(iVar9 + iVar4 * 8 + 4) = (u32)((u16 *)0xffffff8b < uBaseAddr) | (u32)uVar2;
    }
    else
        uBaseAddr[0x3a] = uVar2;
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0x60);
    if (iVar6 != 0 && *(volatile s8 *)(iVar6 + 4) != 0)
    {
        iVar9 = *(volatile int *)(iVar6 + 8);
        iVar4 = *(volatile int *)(iVar6 + 0xc);
        *(volatile int *)(iVar6 + 0xc) = iVar4 + 1;
        *(u16 **)(iVar9 + iVar4 * 8) = uBaseAddr + 0x46;
        *(volatile u32 *)(iVar9 + iVar4 * 8 + 4) = (u32)((u16 *)0xffffff73 < uBaseAddr) | (u32)uVar2;
    }
    else
        uBaseAddr[0x46] = uVar2;
    _HalJpeResetEngine((u32)uBaseAddr,pJpeTable,iVar12 == 8);
    iVar6 = *(volatile int *)((int)pJob + 0x14);
    iVar12 = *(volatile int *)((int)pJob + 0x18);
    *(volatile u8 *)((int)pJob + 0x2a) = *(volatile u8 *)((int)pJob + 0x2a) & 0xbf;
    iVar4 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0x2a);
    if (iVar4 != 0 && *(volatile s8 *)(iVar4 + 4) != 0)
    {
        iVar10 = *(volatile int *)(iVar4 + 8);
        iVar9 = *(volatile int *)(iVar4 + 0xc);
        *(volatile int *)(iVar4 + 0xc) = iVar9 + 1;
        *(u16 **)(iVar10 + iVar9 * 8) = uBaseAddr + 6;
        *(volatile u32 *)(iVar10 + iVar9 * 8 + 4) = (u32)((u16 *)0xfffffff3 < uBaseAddr) | (u32)uVar2;
    }
    else
        uBaseAddr[6] = uVar2;
    for (uVar11 = 0; uVar11 < 0x40; uVar11++)
    {
        uVar8 = (uVar11 & 7) << 3 | (int)uVar11 >> 3;
        uVar3 = (u16)uVar11;
        if (*(volatile s8 *)(*(volatile int *)((int)pJob + 0x20) + 4) != 0)
        {
            _HalJpeQTableEntryWrite(pJpeTable,(u32)uBaseAddr,uVar3,*(volatile u16 *)(iVar6 + uVar8 * 2));
        }
        else
        {
            iVar4 = 0xb;
            do
            {
                iVar4 = iVar4 + -1;
                if (iVar4 == 0)
                    break;
                uVar1 = *(volatile u16 *)(iVar6 + uVar8 * 2);
                iVar9 = _HalJpeQTableEntryWrite(pJpeTable,(u32)uBaseAddr,uVar3,uVar1);
                if ((iVar9 < 1) || (iVar9 = _HalJpeQTableEntryRead(pJpeTable,(u32)uBaseAddr,uVar3,local_2a), iVar9 < 1))
                {
                    iVar6 = -1;
                    goto LAB_0007a2b2;
                }
            } while (local_2a[0] != uVar1);
        }
    }
    for (uVar11 = 0; uVar11 < 0x40; uVar11++)
    {
        uVar8 = (uVar11 & 7) << 3 | (int)uVar11 >> 3;
        if (*(volatile s8 *)(*(volatile int *)((int)pJob + 0x20) + 4) != 0)
        {
            _HalJpeQTableEntryWrite (pJpeTable,(u32)uBaseAddr,(short)uVar11 + 0x40,*(volatile u16 *)(iVar12 + uVar8 * 2));
        }
        else
        {
            uVar3 = (short)uVar11 + 0x40;
            iVar6 = 0xb;
            do
            {
                iVar6 = iVar6 + -1;
                if (iVar6 == 0)
                    break;
                uVar1 = *(volatile u16 *)(iVar12 + uVar8 * 2);
                iVar4 = _HalJpeQTableEntryWrite(pJpeTable,(u32)uBaseAddr,uVar3,uVar1);
                if ((iVar4 < 1) || (iVar4 = _HalJpeQTableEntryRead(pJpeTable,(u32)uBaseAddr,uVar3,local_2a), iVar4 < 1))
                {
                    iVar6 = -1;
                    goto LAB_0007a2b2;
                }
            } while (local_2a[0] != uVar1);
        }
    }
    *(volatile u8 *)((int)pJob + 0x6c) = *(volatile u8 *)((int)pJob + 0x6c) & 0x80;
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0x6c);
    if (iVar6 != 0 && *(volatile s8 *)(iVar6 + 4) != 0)
    {
        iVar12 = *(volatile int *)(iVar6 + 8);
        iVar4 = *(volatile int *)(iVar6 + 0xc);
        *(volatile int *)(iVar6 + 0xc) = iVar4 + 1;
        *(u16 **)(iVar12 + iVar4 * 8) = uBaseAddr + 0x58;
        *(volatile u32 *)(iVar12 + iVar4 * 8 + 4) = (u32)uVar2 | (u32)((u16 *)0xffffff4f < uBaseAddr);
    }
    else
        uBaseAddr[0x58] = uVar2;
    iVar6 = 0;
LAB_0007a2b2:
    *(volatile u8 *)((int)pJob + 0x2a) = *(volatile u8 *)((int)pJob + 0x2a) | 0x40;
    iVar12 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0x2a);
    if (iVar12 != 0 && *(volatile s8 *)(iVar12 + 4) != 0)
    {
        iVar9 = *(volatile int *)(iVar12 + 8);
        iVar4 = *(volatile int *)(iVar12 + 0xc);
        *(volatile int *)(iVar12 + 0xc) = iVar4 + 1;
        *(u16 **)(iVar9 + iVar4 * 8) = uBaseAddr + 6;
        *(volatile u32 *)(iVar9 + iVar4 * 8 + 4) = (u32)((u16 *)0xfffffff3 < uBaseAddr) | (u32)uVar2;
    }
    else
        uBaseAddr[6] = uVar2;
    if (iVar6 != 0)
    {
        if (-1 < ven_log_filters[5].log_level)
            CamOsPrintf("[ven-e][%s] HalJpeSetQTable fail, y_table=%p, c_table=%p\n", ven_log_filters[5].tag_str, *(volatile u32 *)((int)pJob + 0x14), *(volatile u32 *)((int)pJob + 0x18));
        return -1;
    }
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0x9e);
    if ((iVar6 == 0) || (*(volatile s8 *)(iVar6 + 4) == 0))
    {
        uBaseAddr[0xa4] = uVar2;
    }
    else
    {
        *(volatile int *)(iVar6 + 0x10) = *(volatile int *)(iVar6 + 0x10) + 1;
        iVar6 = *(volatile int *)((int)pJob + 0x20);
        iVar4 = *(volatile int *)(iVar6 + 8);
        iVar12 = *(volatile int *)(iVar6 + 0xc);
        *(volatile int *)(iVar6 + 0xc) = iVar12 + 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8) = ((u32)(uBaseAddr + 0xa4) & 0xffffff) >> 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8 + 4) = (u32)uVar2;
    }
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0xa0);
    if ((iVar6 == 0) || (*(volatile s8 *)(iVar6 + 4) == 0))
    {
        uBaseAddr[0xa6] = uVar2;
    }
    else
    {
        *(volatile int *)(iVar6 + 0x10) = *(volatile int *)(iVar6 + 0x10) + 1;
        iVar6 = *(volatile int *)((int)pJob + 0x20);
        iVar4 = *(volatile int *)(iVar6 + 8);
        iVar12 = *(volatile int *)(iVar6 + 0xc);
        *(volatile int *)(iVar6 + 0xc) = iVar12 + 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8) = ((u32)(uBaseAddr + 0xa6) & 0xffffff) >> 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8 + 4) = (u32)uVar2;
    }
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0x84);
    if ((iVar6 == 0) || (*(volatile s8 *)(iVar6 + 4) == 0))
    {
        uBaseAddr[0x76] = uVar2;
    }
    else
    {
        *(volatile int *)(iVar6 + 0x10) = *(volatile int *)(iVar6 + 0x10) + 1;
        iVar6 = *(volatile int *)((int)pJob + 0x20);
        iVar4 = *(volatile int *)(iVar6 + 8);
        iVar12 = *(volatile int *)(iVar6 + 0xc);
        *(volatile int *)(iVar6 + 0xc) = iVar12 + 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8) = ((u32)(uBaseAddr + 0x76) & 0xffffff) >> 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8 + 4) = (u32)uVar2;
    }
    _HalJpeSetOutBuf((u32)uBaseAddr,pJpeTable,(JpeOutBufCfg_t *)(*(volatile int *)pJob + 100));
    uVar2 = uBaseAddr[0x3a];
    *(volatile u16 *)((int)pJob + 0x54) = uVar2;
    uVar3 = _HalJpeIrqMaskConvertEnumerate2Real(pJpeTable,JPE_HAL_IRQ_ALL);
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = uVar2 & 0xf800 | uVar3 & 0x7ff;
    *(volatile u16 *)((int)pJob + 0x54) = uVar2;
    if (iVar6 != 0 && *(volatile s8 *)(iVar6 + 4) != 0)
    {
        *(volatile int *)(iVar6 + 0x10) = *(volatile int *)(iVar6 + 0x10) + 1;
        iVar12 = *(volatile int *)((int)pJob + 0x20);
        iVar6 = *(volatile int *)(iVar12 + 8);
        iVar4 = *(volatile int *)(iVar12 + 0xc);
        *(volatile int *)(iVar12 + 0xc) = iVar4 + 1;
        *(volatile u32 *)(iVar6 + iVar4 * 8) = ((u32)(uBaseAddr + 0x3a) & 0xffffff) >> 1;
        *(volatile u32 *)(iVar6 + iVar4 * 8 + 4) = (u32)uVar2;
    }
    else
        uBaseAddr[0x3a] = uVar2;
    uVar2 = *(volatile u16 *)((int)pJob + 0x26);
    *(volatile u16 *)((int)pJob + 0x54) = uBaseAddr[0x3a];
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    if ((iVar6 == 0) || (*(volatile s8 *)(iVar6 + 4) == 0))
    {
        uBaseAddr[2] = uVar2;
    }
    else
    {
        *(volatile int *)(iVar6 + 0x10) = *(volatile int *)(iVar6 + 0x10) + 1;
        iVar6 = *(volatile int *)((int)pJob + 0x20);
        iVar4 = *(volatile int *)(iVar6 + 8);
        iVar12 = *(volatile int *)(iVar6 + 0xc);
        *(volatile int *)(iVar6 + 0xc) = iVar12 + 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8) = ((u32)(uBaseAddr + 2) & 0xffffff) >> 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8 + 4) = (u32)uVar2;
    }
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0x28);
    if ((iVar6 == 0) || (*(volatile s8 *)(iVar6 + 4) == 0))
    {
        uBaseAddr[4] = uVar2;
    }
    else
    {
        *(volatile int *)(iVar6 + 0x10) = *(volatile int *)(iVar6 + 0x10) + 1;
        iVar6 = *(volatile int *)((int)pJob + 0x20);
        iVar4 = *(volatile int *)(iVar6 + 8);
        iVar12 = *(volatile int *)(iVar6 + 0xc);
        *(volatile int *)(iVar6 + 0xc) = iVar12 + 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8) = ((u32)(uBaseAddr + 4) & 0xffffff) >> 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8 + 4) = (u32)uVar2;
    }
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0xb6);
    if ((iVar6 == 0) || (*(volatile s8 *)(iVar6 + 4) == 0))
    {
        uBaseAddr[0xbc] = uVar2;
    }
    else
    {
        *(volatile int *)(iVar6 + 0x10) = *(volatile int *)(iVar6 + 0x10) + 1;
        iVar6 = *(volatile int *)((int)pJob + 0x20);
        iVar4 = *(volatile int *)(iVar6 + 8);
        iVar12 = *(volatile int *)(iVar6 + 0xc);
        *(volatile int *)(iVar6 + 0xc) = iVar12 + 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8) = ((u32)(uBaseAddr + 0xbc) & 0xffffff) >> 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8 + 4) = (u32)uVar2;
    }
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0xbe);
    if ((iVar6 == 0) || (*(volatile s8 *)(iVar6 + 4) == 0))
    {
        uBaseAddr[0xc4] = uVar2;
    }
    else
    {
        *(volatile int *)(iVar6 + 0x10) = *(volatile int *)(iVar6 + 0x10) + 1;
        iVar6 = *(volatile int *)((int)pJob + 0x20);
        iVar4 = *(volatile int *)(iVar6 + 8);
        iVar12 = *(volatile int *)(iVar6 + 0xc);
        *(volatile int *)(iVar6 + 0xc) = iVar12 + 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8) = ((u32)(uBaseAddr + 0xc4) & 0xffffff) >> 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8 + 4) = (u32)uVar2;
    }
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0xc0);
    if ((iVar6 == 0) || (*(volatile s8 *)(iVar6 + 4) == 0))
    {
        uBaseAddr[0xc6] = uVar2;
    }
    else
    {
        *(volatile int *)(iVar6 + 0x10) = *(volatile int *)(iVar6 + 0x10) + 1;
        iVar6 = *(volatile int *)((int)pJob + 0x20);
        iVar4 = *(volatile int *)(iVar6 + 8);
        iVar12 = *(volatile int *)(iVar6 + 0xc);
        *(volatile int *)(iVar6 + 0xc) = iVar12 + 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8) = ((u32)(uBaseAddr + 0xc6) & 0xffffff) >> 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8 + 4) = (u32)uVar2;
    }
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0xf2);
    if ((iVar6 == 0) || (*(volatile s8 *)(iVar6 + 4) == 0))
    {
        uBaseAddr[0xf8] = uVar2;
    }
    else
    {
        *(volatile int *)(iVar6 + 0x10) = *(volatile int *)(iVar6 + 0x10) + 1;
        iVar6 = *(volatile int *)((int)pJob + 0x20);
        iVar4 = *(volatile int *)(iVar6 + 8);
        iVar12 = *(volatile int *)(iVar6 + 0xc);
        *(volatile int *)(iVar6 + 0xc) = iVar12 + 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8) = ((u32)(uBaseAddr + 0xf8) & 0xffffff) >> 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8 + 4) = (u32)uVar2;
    }
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0xf4);
    if ((iVar6 == 0) || (*(volatile s8 *)(iVar6 + 4) == 0))
    {
        uBaseAddr[0xfa] = uVar2;
    }
    else
    {
        *(volatile int *)(iVar6 + 0x10) = *(volatile int *)(iVar6 + 0x10) + 1;
        iVar6 = *(volatile int *)((int)pJob + 0x20);
        iVar4 = *(volatile int *)(iVar6 + 8);
        iVar12 = *(volatile int *)(iVar6 + 0xc);
        *(volatile int *)(iVar6 + 0xc) = iVar12 + 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8) = ((u32)(uBaseAddr + 0xfa) & 0xffffff) >> 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8 + 4) = (u32)uVar2;
    }
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0x24);
    if ((iVar6 == 0) || (*(volatile s8 *)(iVar6 + 4) == 0))
    {
        *uBaseAddr = uVar2;
    }
    else
    {
        *(volatile int *)(iVar6 + 0x10) = *(volatile int *)(iVar6 + 0x10) + 1;
        iVar12 = *(volatile int *)((int)pJob + 0x20);
        iVar6 = *(volatile int *)(iVar12 + 8);
        iVar4 = *(volatile int *)(iVar12 + 0xc);
        *(volatile int *)(iVar12 + 0xc) = iVar4 + 1;
        *(volatile u32 *)(iVar6 + iVar4 * 8) = ((u32)uBaseAddr & 0xffffff) >> 1;
        *(volatile u32 *)(iVar6 + iVar4 * 8 + 4) = (u32)uVar2;
    }
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0xb8);
    if ((iVar6 == 0) || (*(volatile s8 *)(iVar6 + 4) == 0))
    {
        uBaseAddr[0xbe] = uVar2;
    }
    else
    {
        *(volatile int *)(iVar6 + 0x10) = *(volatile int *)(iVar6 + 0x10) + 1;
        iVar6 = *(volatile int *)((int)pJob + 0x20);
        iVar4 = *(volatile int *)(iVar6 + 8);
        iVar12 = *(volatile int *)(iVar6 + 0xc);
        *(volatile int *)(iVar6 + 0xc) = iVar12 + 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8) = ((u32)(uBaseAddr + 0xbe) & 0xffffff) >> 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8 + 4) = (u32)uVar2;
    }
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0x4c);
    if ((iVar6 == 0) || (*(volatile s8 *)(iVar6 + 4) == 0))
    {
        uBaseAddr[0x30] = uVar2;
    }
    else
    {
        *(volatile int *)(iVar6 + 0x10) = *(volatile int *)(iVar6 + 0x10) + 1;
        iVar6 = *(volatile int *)((int)pJob + 0x20);
        iVar4 = *(volatile int *)(iVar6 + 8);
        iVar12 = *(volatile int *)(iVar6 + 0xc);
        *(volatile int *)(iVar6 + 0xc) = iVar12 + 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8) = ((u32)(uBaseAddr + 0x30) & 0xffffff) >> 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8 + 4) = (u32)uVar2;
    }
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0x2c);
    if ((iVar6 == 0) || (*(volatile s8 *)(iVar6 + 4) == 0))
    {
        uBaseAddr[0xc] = uVar2;
    }
    else
    {
        *(volatile int *)(iVar6 + 0x10) = *(volatile int *)(iVar6 + 0x10) + 1;
        iVar6 = *(volatile int *)((int)pJob + 0x20);
        iVar4 = *(volatile int *)(iVar6 + 8);
        iVar12 = *(volatile int *)(iVar6 + 0xc);
        *(volatile int *)(iVar6 + 0xc) = iVar12 + 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8) = ((u32)(uBaseAddr + 0xc) & 0xffffff) >> 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8 + 4) = (u32)uVar2;
    }
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0x2e);
    if ((iVar6 == 0) || (*(volatile s8 *)(iVar6 + 4) == 0))
    {
        uBaseAddr[0xe] = uVar2;
    }
    else
    {
        *(volatile int *)(iVar6 + 0x10) = *(volatile int *)(iVar6 + 0x10) + 1;
        iVar6 = *(volatile int *)((int)pJob + 0x20);
        iVar4 = *(volatile int *)(iVar6 + 8);
        iVar12 = *(volatile int *)(iVar6 + 0xc);
        *(volatile int *)(iVar6 + 0xc) = iVar12 + 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8) = ((u32)(uBaseAddr + 0xe) & 0xffffff) >> 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8 + 4) = (u32)uVar2;
    }
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0x34);
    if ((iVar6 == 0) || (*(volatile s8 *)(iVar6 + 4) == 0))
    {
        uBaseAddr[0x14] = uVar2;
    }
    else
    {
        *(volatile int *)(iVar6 + 0x10) = *(volatile int *)(iVar6 + 0x10) + 1;
        iVar6 = *(volatile int *)((int)pJob + 0x20);
        iVar4 = *(volatile int *)(iVar6 + 8);
        iVar12 = *(volatile int *)(iVar6 + 0xc);
        *(volatile int *)(iVar6 + 0xc) = iVar12 + 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8) = ((u32)(uBaseAddr + 0x14) & 0xffffff) >> 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8 + 4) = (u32)uVar2;
    }
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0x36);
    if ((iVar6 == 0) || (*(volatile s8 *)(iVar6 + 4) == 0))
    {
        uBaseAddr[0x16] = uVar2;
    }
    else
    {
        *(volatile int *)(iVar6 + 0x10) = *(volatile int *)(iVar6 + 0x10) + 1;
        iVar6 = *(volatile int *)((int)pJob + 0x20);
        iVar4 = *(volatile int *)(iVar6 + 8);
        iVar12 = *(volatile int *)(iVar6 + 0xc);
        *(volatile int *)(iVar6 + 0xc) = iVar12 + 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8) = ((u32)(uBaseAddr + 0x16) & 0xffffff) >> 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8 + 4) = (u32)uVar2;
    }
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0x7c);
    if ((iVar6 == 0) || (*(volatile s8 *)(iVar6 + 4) == 0))
    {
        uBaseAddr[0x6e] = uVar2;
    }
    else
    {
        *(volatile int *)(iVar6 + 0x10) = *(volatile int *)(iVar6 + 0x10) + 1;
        iVar6 = *(volatile int *)((int)pJob + 0x20);
        iVar4 = *(volatile int *)(iVar6 + 8);
        iVar12 = *(volatile int *)(iVar6 + 0xc);
        *(volatile int *)(iVar6 + 0xc) = iVar12 + 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8) = ((u32)(uBaseAddr + 0x6e) & 0xffffff) >> 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8 + 4) = (u32)uVar2;
    }
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0x7e);
    if ((iVar6 == 0) || (*(volatile s8 *)(iVar6 + 4) == 0))
    {
        uBaseAddr[0x70] = uVar2;
    }
    else
    {
        *(volatile int *)(iVar6 + 0x10) = *(volatile int *)(iVar6 + 0x10) + 1;
        iVar6 = *(volatile int *)((int)pJob + 0x20);
        iVar4 = *(volatile int *)(iVar6 + 8);
        iVar12 = *(volatile int *)(iVar6 + 0xc);
        *(volatile int *)(iVar6 + 0xc) = iVar12 + 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8) = ((u32)(uBaseAddr + 0x70) & 0xffffff) >> 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8 + 4) = (u32)uVar2;
    }
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0xbc);
    if ((iVar6 == 0) || (*(volatile s8 *)(iVar6 + 4) == 0))
    {
        uBaseAddr[0xc2] = uVar2;
    }
    else
    {
        *(volatile int *)(iVar6 + 0x10) = *(volatile int *)(iVar6 + 0x10) + 1;
        iVar6 = *(volatile int *)((int)pJob + 0x20);
        iVar4 = *(volatile int *)(iVar6 + 8);
        iVar12 = *(volatile int *)(iVar6 + 0xc);
        *(volatile int *)(iVar6 + 0xc) = iVar12 + 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8) = ((u32)(uBaseAddr + 0xc2) & 0xffffff) >> 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8 + 4) = (u32)uVar2;
    }
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0x42);
    if ((iVar6 == 0) || (*(volatile s8 *)(iVar6 + 4) == 0))
    {
        uBaseAddr[0x24] = uVar2;
    }
    else
    {
        *(volatile int *)(iVar6 + 0x10) = *(volatile int *)(iVar6 + 0x10) + 1;
        iVar6 = *(volatile int *)((int)pJob + 0x20);
        iVar4 = *(volatile int *)(iVar6 + 8);
        iVar12 = *(volatile int *)(iVar6 + 0xc);
        *(volatile int *)(iVar6 + 0xc) = iVar12 + 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8) = ((u32)(uBaseAddr + 0x24) & 0xffffff) >> 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8 + 4) = (u32)uVar2;
    }
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0x44);
    if ((iVar6 == 0) || (*(volatile s8 *)(iVar6 + 4) == 0))
    {
        uBaseAddr[0x26] = uVar2;
    }
    else
    {
        *(volatile int *)(iVar6 + 0x10) = *(volatile int *)(iVar6 + 0x10) + 1;
        iVar6 = *(volatile int *)((int)pJob + 0x20);
        iVar4 = *(volatile int *)(iVar6 + 8);
        iVar12 = *(volatile int *)(iVar6 + 0xc);
        *(volatile int *)(iVar6 + 0xc) = iVar12 + 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8) = ((u32)(uBaseAddr + 0x26) & 0xffffff) >> 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8 + 4) = (u32)uVar2;
    }
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0x46);
    if ((iVar6 == 0) || (*(volatile s8 *)(iVar6 + 4) == 0))
    {
        uBaseAddr[0x28] = uVar2;
    }
    else
    {
        *(volatile int *)(iVar6 + 0x10) = *(volatile int *)(iVar6 + 0x10) + 1;
        iVar6 = *(volatile int *)((int)pJob + 0x20);
        iVar4 = *(volatile int *)(iVar6 + 8);
        iVar12 = *(volatile int *)(iVar6 + 0xc);
        *(volatile int *)(iVar6 + 0xc) = iVar12 + 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8) = ((u32)(uBaseAddr + 0x28) & 0xffffff) >> 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8 + 4) = (u32)uVar2;
    }
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0x48);
    if ((iVar6 == 0) || (*(volatile s8 *)(iVar6 + 4) == 0))
    {
        uBaseAddr[0x2a] = uVar2;
    }
    else
    {
        *(volatile int *)(iVar6 + 0x10) = *(volatile int *)(iVar6 + 0x10) + 1;
        iVar6 = *(volatile int *)((int)pJob + 0x20);
        iVar4 = *(volatile int *)(iVar6 + 8);
        iVar12 = *(volatile int *)(iVar6 + 0xc);
        *(volatile int *)(iVar6 + 0xc) = iVar12 + 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8) = ((u32)(uBaseAddr + 0x2a) & 0xffffff) >> 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8 + 4) = (u32)uVar2;
    }
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0x4e);
    if ((iVar6 == 0) || (*(volatile s8 *)(iVar6 + 4) == 0))
    {
        uBaseAddr[0x32] = uVar2;
    }
    else
    {
        *(volatile int *)(iVar6 + 0x10) = *(volatile int *)(iVar6 + 0x10) + 1;
        iVar6 = *(volatile int *)((int)pJob + 0x20);
        iVar4 = *(volatile int *)(iVar6 + 8);
        iVar12 = *(volatile int *)(iVar6 + 0xc);
        *(volatile int *)(iVar6 + 0xc) = iVar12 + 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8) = ((u32)(uBaseAddr + 0x32) & 0xffffff) >> 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8 + 4) = (u32)uVar2;
    }
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0x50);
    if ((iVar6 == 0) || (*(volatile s8 *)(iVar6 + 4) == 0))
    {
        uBaseAddr[0x34] = uVar2;
    }
    else
    {
        *(volatile int *)(iVar6 + 0x10) = *(volatile int *)(iVar6 + 0x10) + 1;
        iVar6 = *(volatile int *)((int)pJob + 0x20);
        iVar4 = *(volatile int *)(iVar6 + 8);
        iVar12 = *(volatile int *)(iVar6 + 0xc);
        *(volatile int *)(iVar6 + 0xc) = iVar12 + 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8) = ((u32)(uBaseAddr + 0x34) & 0xffffff) >> 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8 + 4) = (u32)uVar2;
    }
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0x40);
    if ((iVar6 == 0) || (*(volatile s8 *)(iVar6 + 4) == 0))
    {
        uBaseAddr[0x22] = uVar2;
    }
    else
    {
        *(volatile int *)(iVar6 + 0x10) = *(volatile int *)(iVar6 + 0x10) + 1;
        iVar6 = *(volatile int *)((int)pJob + 0x20);
        iVar4 = *(volatile int *)(iVar6 + 8);
        iVar12 = *(volatile int *)(iVar6 + 0xc);
        *(volatile int *)(iVar6 + 0xc) = iVar12 + 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8) = ((u32)(uBaseAddr + 0x22) & 0xffffff) >> 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8 + 4) = (u32)uVar2;
    }
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0xb8);
    if ((iVar6 == 0) || (*(volatile s8 *)(iVar6 + 4) == 0))
    {
        uBaseAddr[0xbe] = uVar2;
    }
    else
    {
        *(volatile int *)(iVar6 + 0x10) = *(volatile int *)(iVar6 + 0x10) + 1;
        iVar6 = *(volatile int *)((int)pJob + 0x20);
        iVar4 = *(volatile int *)(iVar6 + 8);
        iVar12 = *(volatile int *)(iVar6 + 0xc);
        *(volatile int *)(iVar6 + 0xc) = iVar12 + 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8) = ((u32)(uBaseAddr + 0xbe) & 0xffffff) >> 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8 + 4) = (u32)uVar2;
    }
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0xce);
    if ((iVar6 == 0) || (*(volatile s8 *)(iVar6 + 4) == 0))
    {
        uBaseAddr[0xd4] = uVar2;
    }
    else
    {
        *(volatile int *)(iVar6 + 0x10) = *(volatile int *)(iVar6 + 0x10) + 1;
        iVar6 = *(volatile int *)((int)pJob + 0x20);
        iVar4 = *(volatile int *)(iVar6 + 8);
        iVar12 = *(volatile int *)(iVar6 + 0xc);
        *(volatile int *)(iVar6 + 0xc) = iVar12 + 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8) = ((u32)(uBaseAddr + 0xd4) & 0xffffff) >> 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8 + 4) = (u32)uVar2;
    }
    uVar3 = _HalJpeIrqMaskConvertEnumerate2Real (pJpeTable, JPE_HAL_IRQ_VIU_ROW_DONE|JPE_HAL_IRQ_NET_TRIGGER|JPE_HAL_IRQ_VS| JPE_HAL_IRQ_TXIP_TIMEOUT|JPE_HAL_IRQ_BSPOBUF_RST1|JPE_HAL_IRQ_BSPOBUF_RST0| JPE_HAL_IRQ_IMI_OVERFLOW|JPE_HAL_IRQ_LESS_ROW_DONE|JPE_HAL_IRQ_FS_FAIL| JPE_HAL_IRQ_BSPOBUF1_FULL|JPE_HAL_IRQ_IMGBUF_FULL|JPE_HAL_IRQ_BSPOBUF0_FULL);
    uVar2 = *(volatile u16 *)((int)pJob + 0x5e) & 0xf800 | uVar3 & 0x7ff;
    *(volatile u16 *)((int)pJob + 0x5e) = uVar2;
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    if ((iVar6 == 0) || (*(volatile s8 *)(iVar6 + 4) == 0))
    {
        uBaseAddr[0x44] = uVar2;
    }
    else
    {
        *(volatile int *)(iVar6 + 0x10) = *(volatile int *)(iVar6 + 0x10) + 1;
        iVar6 = *(volatile int *)((int)pJob + 0x20);
        iVar4 = *(volatile int *)(iVar6 + 8);
        iVar12 = *(volatile int *)(iVar6 + 0xc);
        *(volatile int *)(iVar6 + 0xc) = iVar12 + 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8) = ((u32)(uBaseAddr + 0x44) & 0xffffff) >> 1;
        *(volatile u32 *)(iVar4 + iVar12 * 8 + 4) = (u32)uVar2;
    }
    *(volatile u8 *)((int)pJob + 0x24) = *(volatile u8 *)((int)pJob + 0x24) | 1;
    iVar6 = *(volatile int *)((int)pJob + 0x20);
    uVar2 = *(volatile u16 *)((int)pJob + 0x24);
    if ((iVar6 == 0) || (*(volatile s8 *)(iVar6 + 4) == 0))
    {
        *uBaseAddr = uVar2;
    }
    else
    {
        *(volatile int *)(iVar6 + 0x10) = *(volatile int *)(iVar6 + 0x10) + 1;
        iVar12 = *(volatile int *)((int)pJob + 0x20);
        iVar6 = *(volatile int *)(iVar12 + 8);
        iVar4 = *(volatile int *)(iVar12 + 0xc);
        *(volatile int *)(iVar12 + 0xc) = iVar4 + 1;
        *(volatile u32 *)(iVar6 + iVar4 * 8) = ((u32)uBaseAddr & 0xffffff) >> 1;
        *(volatile u32 *)(iVar6 + iVar4 * 8 + 4) = (u32)uVar2;
    }
    *(volatile u8 *)((int)pJob + 0x24) = *(volatile u8 *)((int)pJob + 0x24) & 0xfe;
    return 0;
}

static int _IsrFunc(void *pJpeIosHandle, void *mask)
{
    u16 uVar1;
    u16 uVar2;
    u16 uVar3;
    u16 uVar4;
    u16 uVar5;
    char *pcVar7;
    int iVar8;
    int iVar9;
    volatile int *piVar10;
    u32 uVar11;
    void *p0;
    int iVar12;
    volatile u32 *puVar13;
    u32 uBaseAddr;
    JpeTable_t *pJpeTable;
    volatile int *piVar14;
    volatile int *piVar15;
    volatile int *piVar16;
    int iVar17;
    JpeInBufCfg_t tInBufCfg;

    uBaseAddr = *(volatile u32 *)((int)pJpeIosHandle + 0x24);
    pJpeTable = (JpeTable_t *)((int)pJpeIosHandle + 200);
    CamOsSpinLockIrqSave((void *)((int)pJpeIosHandle + 0xa0));
    if (3 < ven_log_filters[5].log_level)
        CamOsPrintf("[ven-d][%s] Interrupt: 0x%x\n", ven_log_filters[5].tag_str, *(volatile u16 *)(uBaseAddr + 0x78));
    piVar14 = *(int **)((int)pJpeIosHandle + 0xb8);
    piVar16 = (int *)((int)pJpeIosHandle + 0xb8);
    if (piVar16 == piVar14)
        piVar14 = NULL;
    if (_HalJpeGetIrqCheck(uBaseAddr,pJpeTable,JPE_HAL_IRQ_ALL) != 0)
    {
        iVar17 = ((piVar14 == NULL) || (piVar14[0x21] != 0)) ? 0 : piVar14[0x22];
        iVar8 = *(volatile int *)((int)pJpeIosHandle + 0x24);
        uVar1 = *(volatile u16 *)(iVar8 + 0xec);
        *(volatile u16 *)((int)pJpeIosHandle + 0x130) = uVar1;
        *(volatile u8 *)((int)pJpeIosHandle + 0x131) = (u8)((u16)uVar1 >> 8) & 199 | 0x20;
        *(volatile u16 *)(iVar8 + 0xec) = *(volatile u16 *)((int)pJpeIosHandle + 0x130);
        uVar1 = *(volatile u16 *)(iVar8 + 0x110);
        uVar2 = *(volatile u16 *)(iVar8 + 0x114);
        *(volatile u8 *)((int)pJpeIosHandle + 0x131) = *(volatile u8 *)((int)pJpeIosHandle + 0x131) & 0xdf;
        *(volatile u16 *)(iVar8 + 0xec) = *(volatile u16 *)((int)pJpeIosHandle + 0x130);
        uVar3 = *(volatile u16 *)(iVar8 + 0x110);
        uVar4 = *(volatile u16 *)(iVar8 + 0x114);
        uVar5 = *(volatile u16 *)(iVar8 + 0x108);
        if (_HalJpeGetIrqCheck(uBaseAddr,pJpeTable,JPE_HAL_IRQ_IMI_OVERFLOW) != 0)
        {
            if (0 < ven_log_filters[5].log_level)
                CamOsPrintf("[ven-w][%s] IMI OFlow\n", ven_log_filters[5].tag_str);
            _HalJpeClearIrq(uBaseAddr,pJpeTable,JPE_HAL_IRQ_IMI_OVERFLOW);
            *(volatile u32 *)((int)pJpeIosHandle + 0x9c) = 5;
            for (piVar14 = *(int **)((int)pJpeIosHandle + 0xb8); piVar16 != piVar14; piVar14 = (int *)*piVar14)
                *(volatile u8 *)((int)piVar14 + 10) = 1;
        }
        else
        {
            iVar17 = iVar17 + (uVar5 & 3) + 1 + (((u32)(u16)(uVar4) << 16) | (u16)(uVar3)) * 4 + (((u32)(u16)(uVar2) << 16) | (u16)(uVar1)) * -4;
            if (_HalJpeGetIrqCheck(uBaseAddr,pJpeTable,JPE_HAL_IRQ_FRAME_DONE) != 0)
            {
                *(volatile u16 *)(uBaseAddr + 0x80) = 0;
                _HalJpeClearIrq(uBaseAddr,pJpeTable,JPE_HAL_IRQ_FRAME_DONE);
                if (piVar14 != NULL)
                {
                    if (*(volatile int *)(piVar14[0x1f] + 8) == 0)
                        piVar14[0x21] = piVar14[0x21] + iVar17;
                    piVar14 = *(int **)((int)pJpeIosHandle + 0xb8);
                    piVar15 = (int *)**(int **)((int)pJpeIosHandle + 0xb8);
                    while (piVar16 != piVar14)
                    {
                        p0 = *(void **)piVar14[0x1f];
                        if ((void *)piVar14[0x23] == NULL)
                        {
                            CamOsMemFlush(p0,((u32 *)piVar14[0x1f])[2]);
                        }
                        else
                            ((int (*)())piVar14[0x23])(p0,((u32 *)piVar14[0x1f])[2]);
                        if ((((p0 != NULL) && (*(volatile int *)(piVar14[0x1f] + 8) != 0)) && ((*(volatile u16 *)((int)p0 + 4) & 0x1ff) != 0)) || (*(volatile s8 *)((int)piVar14 + 10) != 0) )
                        {
                            *(volatile int *)((int)pJpeIosHandle + 0x98) = piVar14[0x22];
                            memcpy((void *)((int)pJpeIosHandle + 0x28),piVar14 + 4,0x54);
                            iVar8 = piVar14[0x1a];
                            iVar9 = piVar14[0x1b];
                            iVar12 = piVar14[0x1c];
                            *(volatile int *)((int)pJpeIosHandle + 0x7c) = piVar14[0x19];
                            *(volatile int *)((int)pJpeIosHandle + 0x80) = iVar8;
                            *(volatile int *)((int)pJpeIosHandle + 0x84) = iVar9;
                            *(volatile int *)((int)pJpeIosHandle + 0x88) = iVar12;
                            iVar8 = piVar14[0x1e];
                            *(volatile int *)((int)pJpeIosHandle + 0x8c) = piVar14[0x1d];
                            *(volatile int *)((int)pJpeIosHandle + 0x90) = iVar8;
                            *(volatile int *)((int)pJpeIosHandle + 0x94) = iVar17;
                            *(volatile u32 *)((int)pJpeIosHandle + 0x9c) = 2;
                            if ((*(volatile s8 *)((int)piVar14 + 9) == 0) && (piVar14[4] != 8))
                            {
                                memset(&tInBufCfg,0,0x54);
                                tInBufCfg.tCurInBufY.uMiuAddr = *(volatile uint32 *)(piVar14[0x20] + 4);
                                tInBufCfg.tCurInBufC.uMiuAddr = tInBufCfg.tCurInBufY.uMiuAddr;
                                _HalJpeResetEngine(uBaseAddr,pJpeTable,false);
                                _HalJpeSetInBuf(uBaseAddr,pJpeTable,&tInBufCfg);
                                _HalJpeResetEngine(uBaseAddr,pJpeTable,false);
                            }
                            iVar8 = *piVar14;
                            if (iVar8 != 0)
                            {
                                piVar10 = (int *)piVar14[1];
                                *(int **)(iVar8 + 4) = piVar10;
                                *piVar10 = iVar8;
                                *piVar14 = 0;
                                piVar14[1] = 0;
                                puVar13 = *(u32 **)((int)pJpeIosHandle + 0xc4);
                                *(int **)((int)pJpeIosHandle + 0xc4) = piVar14;
                                *piVar14 = pJpeIosHandle + 0xc0;
                                piVar14[1] = puVar13;
                                *puVar13 = piVar14;
                            }
                        }
                        piVar14 = piVar15;
                        piVar15 = (int *)*piVar15;
                    }
                    CamOsSpinUnlockIrqRestore((void *)((int)pJpeIosHandle + 0xa0));
                    return 0;
                }
                uVar11 = 2;
            }
            else
            {
                if (_HalJpeGetIrqCheck(uBaseAddr,pJpeTable,JPE_HAL_IRQ_BSPOBUF0_FULL) != 0)
                {
                    _HalJpeClearIrq(uBaseAddr,pJpeTable,JPE_HAL_IRQ_BSPOBUF0_FULL);
                    for (piVar14 = *(int **)((int)pJpeIosHandle + 0xb8); piVar16 != piVar14; piVar14 = (int *)*piVar14)
                    {
                        if ((*(volatile int *)piVar14[0x1f] != 0) && ((*(volatile u16 *)(*(volatile int *)piVar14[0x1f] + 4) & 0x1ff) == 0))
                        {
                            piVar14[0x21] = piVar14[0x21] + iVar17;
                            *(volatile int *)((int)pJpeIosHandle + 0x98) = piVar14[0x22];
                            memcpy((void *)((int)pJpeIosHandle + 0x28),piVar14 + 4,0x54);
                            iVar8 = piVar14[0x1a];
                            iVar9 = piVar14[0x1b];
                            iVar12 = piVar14[0x1c];
                            *(volatile int *)((int)pJpeIosHandle + 0x7c) = piVar14[0x19];
                            *(volatile int *)((int)pJpeIosHandle + 0x80) = iVar8;
                            *(volatile int *)((int)pJpeIosHandle + 0x84) = iVar9;
                            *(volatile int *)((int)pJpeIosHandle + 0x88) = iVar12;
                            iVar8 = piVar14[0x1e];
                            *(volatile int *)((int)pJpeIosHandle + 0x8c) = piVar14[0x1d];
                            *(volatile int *)((int)pJpeIosHandle + 0x90) = iVar8;
                            *(volatile u32 *)((int)pJpeIosHandle + 0x9c) = 4;
                            *(volatile int *)((int)pJpeIosHandle + 0x94) = iVar17;
                            pcVar7 = (ven_log_filters[5].log_level < 2) ? "\0017[ven-w][%s] Outputbuf0 full! \n" : "[ven-w][%s] Outputbuf0 full! \n";
                            goto LAB_00079c50;
                        }
                    }
                    CamOsSpinUnlockIrqRestore((void *)((int)pJpeIosHandle + 0xa0));
                    return 0;
                }
                if (_HalJpeGetIrqCheck(uBaseAddr,pJpeTable,JPE_HAL_IRQ_BSPOBUF1_FULL) == 0)
                {
                    if (_HalJpeGetIrqCheck(uBaseAddr,pJpeTable,JPE_HAL_IRQ_BSPOBUF_RST0) != 0)
                    {
                        _HalJpeClearIrq(uBaseAddr,pJpeTable,JPE_HAL_IRQ_BSPOBUF_RST0);
                        for (piVar14 = *(int **)((int)pJpeIosHandle + 0xb8); piVar16 != piVar14; piVar14 = (int *)*piVar14)
                        {
                            if ((*(volatile int *)piVar14[0x1f] != 0) && ((*(volatile u16 *)(*(volatile int *)piVar14[0x1f] + 4) & 0x1ff) == 0))
                            {
                                piVar14[0x21] = piVar14[0x21] + iVar17;
                                *(volatile int *)((int)pJpeIosHandle + 0x98) = piVar14[0x22];
                                memcpy((void *)((int)pJpeIosHandle + 0x28),piVar14 + 4,0x54);
                                iVar8 = piVar14[0x1a];
                                iVar9 = piVar14[0x1b];
                                iVar12 = piVar14[0x1c];
                                *(volatile int *)((int)pJpeIosHandle + 0x7c) = piVar14[0x19];
                                *(volatile int *)((int)pJpeIosHandle + 0x80) = iVar8;
                                *(volatile int *)((int)pJpeIosHandle + 0x84) = iVar9;
                                *(volatile int *)((int)pJpeIosHandle + 0x88) = iVar12;
                                uVar11 = 6;
                                iVar8 = piVar14[0x1e];
                                *(volatile int *)((int)pJpeIosHandle + 0x8c) = piVar14[0x1d];
                                *(volatile int *)((int)pJpeIosHandle + 0x90) = iVar8;
                                *(volatile int *)((int)pJpeIosHandle + 0x94) = iVar17;
                                goto LAB_00079d5a;
                            }
                        }
                    }
                    else
                    {
                        uVar1 = *(volatile u16 *)(uBaseAddr + 0x78);
                        _HalJpeClearIrq(uBaseAddr,pJpeTable,JPE_HAL_IRQ_ALL);
                        *(volatile u32 *)((int)pJpeIosHandle + 0x9c) = 8;
                        pcVar7 = (ven_log_filters[5].log_level >= 2) ? "[ven-w][%s] ErrIrq:0x%x Sz:%d Sts:%d\n" : "\0017[ven-w][%s] ErrIrq:0x%x Sz:%d Sts:%d\n";
                        CamOsPrintf(pcVar7,ven_log_filters[5].tag_str,uVar1,iVar17,8);
                    }
                    CamOsSpinUnlockIrqRestore((void *)((int)pJpeIosHandle + 0xa0));
                    return 0;
                }
                _HalJpeClearIrq(uBaseAddr,pJpeTable,JPE_HAL_IRQ_BSPOBUF1_FULL);
                pcVar7 = (ven_log_filters[5].log_level >= 2) ? "[ven-w][%s] Outputbuf1 full!\n" : "\0017[ven-w][%s] Outputbuf1 full!\n";
                CamOsPrintf(pcVar7,ven_log_filters[5].tag_str);
                uVar11 = 4;
            }
        LAB_00079d5a:
            *(volatile u32 *)((int)pJpeIosHandle + 0x9c) = uVar11;
        }
    }
    else
    {
        *(volatile u32 *)((int)pJpeIosHandle + 0x9c) = 2;
        if (-1 < ven_log_filters[5].log_level)
        {
            pcVar7 = "[ven-e][%s] isr out for cmdq\n";
        LAB_00079c50:
            CamOsPrintf(pcVar7,ven_log_filters[5].tag_str);
        }
    }
    CamOsSpinUnlockIrqRestore((void *)((int)pJpeIosHandle + 0xa0));
    return 0;
}

static int _AddOutBuff(void *pJpeIosHandle, u32 phyBuffAddr, u32 phyBuffSize)
{
    volatile int *piVar2;
    u32 uBaseAddr;
    JpeOutBufCfg_t tOutBufCfg;

    if ((pJpeIosHandle == NULL) || (uBaseAddr = *(volatile u32 *)((int)pJpeIosHandle + 0x24), uBaseAddr == 0))
    {
        if (-1 < ven_log_filters[5].log_level)
        {
            CamOsPrintf("[ven-e][%s] JpeIos 0x%x uBaseAddr 0x%x, error address", ven_log_filters[5].tag_str, pJpeIosHandle, *(volatile u32 *)((int)pJpeIosHandle + 0x24));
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
    int iVar3;
    volatile int *piVar4;
    volatile u32 *puVar5;
    u16 uVar6;
    int iVar7;
    volatile u16 *uBaseAddr;
    u32 uVar8;
    volatile int *piVar9;
    JpeTable_t *pJpeTable;
    JpeInBufCfg_t tInBufCfg;

    uBaseAddr = *(u16 **)((int)pJpeIosHandle + 0x24);
    CamOsSpinLockIrqSave(pJpeIosHandle + 0xa0);
    piVar9 = *(int **)((int)pJpeIosHandle + 0xb8);
    if (piVar9 != (int *)((int)pJpeIosHandle + 0xb8) && piVar9 != NULL)
    {
        pJpeTable = (JpeTable_t *)((int)pJpeIosHandle + 200);
        if (*(volatile s8 *)((int)piVar9 + 9) != 0)
        {
            if ((((int *)piVar9[0x1f] != NULL) && (iVar7 = *(volatile int *)piVar9[0x1f], iVar7 != 0)) && ((*(volatile u16 *)(iVar7 + 4) & 0x1ff) != 0))
            {
                if (*(volatile s8 *)((int)piVar9 + 10) == 0)
                {
                    *(volatile u8 *)((int)piVar9 + 10) = 1;
                    uVar1 = _HalJpeIrqMaskConvertEnumerate2Real(pJpeTable,JPE_HAL_IRQ_FRAME_DONE);
                    iVar7 = *(volatile int *)((int)pJpeIosHandle + 0xcc);
                    uVar6 = *(volatile u16 *)((int)pJpeIosHandle + 0x106) & 0xf800 | uVar1 & 0x7ff;
                    *(volatile u16 *)((int)pJpeIosHandle + 0x106) = uVar6;
                    if (iVar7 != 0 && *(volatile s8 *)(iVar7 + 4) != 0)
                    {
                        iVar2 = *(volatile int *)(iVar7 + 8);
                        iVar3 = *(volatile int *)(iVar7 + 0xc);
                        *(volatile int *)(iVar7 + 0xc) = iVar3 + 1;
                        *(u16 **)(iVar2 + iVar3 * 8) = uBaseAddr + 0x40;
                        *(volatile u32 *)(iVar2 + iVar3 * 8 + 4) = (u32)uVar6 | (u32)((u16 *)0xffffff7f < uBaseAddr);
                    }
                    else
                        uBaseAddr[0x40] = uVar6;
                    uVar1 = _HalJpeIrqMaskConvertEnumerate2Real(pJpeTable,JPE_HAL_IRQ_FRAME_DONE);
                    iVar7 = *(volatile int *)((int)pJpeIosHandle + 0xcc);
                    uVar6 = *(volatile u16 *)((int)pJpeIosHandle + 0x112) & 0xf800 | uVar1 & 0x7ff;
                    *(volatile u16 *)((int)pJpeIosHandle + 0x112) = uVar6;
                    if (iVar7 != 0 && *(volatile s8 *)(iVar7 + 4) != 0)
                    {
                        iVar2 = *(volatile int *)(iVar7 + 8);
                        iVar3 = *(volatile int *)(iVar7 + 0xc);
                        uVar8 = iVar3 + 1;
                        *(volatile u32 *)(iVar7 + 0xc) = uVar8;
                        if ((u16 *)0xffffff67 < uBaseAddr)
                            uVar8 = 1;
                        *(u16 **)(iVar2 + iVar3 * 8) = uBaseAddr + 0x4c;
                        if ((u16 *)0xffffff67 >= uBaseAddr)
                            uVar8 = 0;
                        *(volatile u32 *)(iVar2 + iVar3 * 8 + 4) = uVar6 | uVar8;
                    }
                    else
                        uBaseAddr[0x4c] = uVar6;
                }
                if (0 >= ven_log_filters[5].log_level)
                    goto LAB_00079a0a;
                CamOsPrintf("[ven-w][%s] EncCancel reg_jpe_g_cmq_irq_force ignore", ven_log_filters[5].tag_str);
                goto LAB_00079a0a;
            }
            *(volatile u8 *)((int)piVar9 + 10) = 1;
            uVar1 = _HalJpeIrqMaskConvertEnumerate2Real(pJpeTable,JPE_HAL_IRQ_FRAME_DONE);
            iVar7 = *(volatile int *)((int)pJpeIosHandle + 0xcc);
            uVar6 = *(volatile u16 *)((int)pJpeIosHandle + 0x112) & 0xf800 | uVar1 & 0x7ff;
            *(volatile u16 *)((int)pJpeIosHandle + 0x112) = uVar6;
            if (iVar7 != 0 && *(volatile s8 *)(iVar7 + 4) != 0)
            {
                iVar2 = *(volatile int *)(iVar7 + 8);
                iVar3 = *(volatile int *)(iVar7 + 0xc);
                uVar8 = iVar3 + 1;
                *(volatile u32 *)(iVar7 + 0xc) = uVar8;
                if ((u16 *)0xffffff67 < uBaseAddr)
                    uVar8 = 1;
                *(u16 **)(iVar2 + iVar3 * 8) = uBaseAddr + 0x4c;
                if ((u16 *)0xffffff67 >= uBaseAddr)
                    uVar8 = 0;
                *(volatile u32 *)(iVar2 + iVar3 * 8 + 4) = uVar6 | uVar8;
            }
            else
                uBaseAddr[0x4c] = uVar6;
        }
        else
        {
            uVar6 = uBaseAddr[0xbe];
            *(volatile u16 *)((int)pJpeIosHandle + 0x164) = uVar6;
            if (uVar6 & 0x4000)
            {
                uVar6 = *uBaseAddr & 0xff0e | 0xf0;
                *(volatile u16 *)((int)pJpeIosHandle + 0xd0) = uVar6;
                *uBaseAddr = uVar6;
                *(volatile u16 *)((int)pJpeIosHandle + 0xd0) = *uBaseAddr;
            }
            if (piVar9[4] != 8)
            {
                memset(&tInBufCfg,0,0x54);
                _HalJpeResetEngine(uBaseAddr,pJpeTable,false);
                _HalJpeSetInBuf(uBaseAddr,pJpeTable,&tInBufCfg);
                _HalJpeResetEngine(uBaseAddr,pJpeTable,false);
            }
            iVar2 = *piVar9;
            iVar7 = 0;
            if (iVar2 == 0)
            {
                CamOsSpinUnlockIrqRestore(pJpeIosHandle + 0xa0);
                return iVar7;
            }
            piVar4 = (int *)piVar9[1];
            *(int **)(iVar2 + 4) = piVar4;
            *piVar4 = iVar2;
            *piVar9 = 0;
            piVar9[1] = 0;
            puVar5 = *(u32 **)((int)pJpeIosHandle + 0xc4);
            *(int **)((int)pJpeIosHandle + 0xc4) = piVar9;
            *piVar9 = pJpeIosHandle + 0xc0;
            piVar9[1] = puVar5;
            *puVar5 = piVar9;
        }
        iVar7 = 0;
    }
    else
    {
        if (3 < ven_log_filters[5].log_level)
            CamOsPrintf("[ven-d][%s] %s, encodingQueue empty", ven_log_filters[5].tag_str, __FUNCTION__);
    LAB_00079a0a:
        iVar7 = -1;
    }
    CamOsSpinUnlockIrqRestore(pJpeIosHandle + 0xa0);
    return iVar7;
}

static int _EncDone(void *pJpeIosHandle, u32 uCtxId, JpeBitstreamInfo_t *pJpeBitStrmInfo)
{
    bool bVar1;
    u32 p1;
    int iVar2;
    volatile int *piVar3;
    volatile int *piVar4;
    int iVar5;
    volatile u32 *p0;

    CamOsSpinLockIrqSave((void *)((int)pJpeIosHandle + 0xa0));
    piVar4 = *(int **)((int)pJpeIosHandle + 0xc0);
    do
    {
        if (piVar4 == (int *)((int)pJpeIosHandle + 0xc0))
        {
            bVar1 = false;
            iVar5 = 0;
            CamOsSpinUnlockIrqRestore((void *)((int)pJpeIosHandle + 0xa0));
            if (bVar1)
                return iVar5;
            if (-1 >= ven_log_filters[5].log_level)
                return 8;
            CamOsPrintf("[ven-e][%s] not found any done task for inst(%d)\n", ven_log_filters[5].tag_str, uCtxId);
            return 8;
        }
        if ((1 << (uCtxId & 0xff) & piVar4[3]) != 0)
        {
            pJpeBitStrmInfo->uHeaderLen = piVar4[0x22];
            pJpeBitStrmInfo->uOutputSize = piVar4[0x21];
            p0 = *(u32 **)piVar4[0x1f];
            if ((p0 != NULL) && (p1 = ((u32 *)piVar4[0x1f])[2], p1 != 0))
            {
                if ((void *)piVar4[0x23] != NULL)
                {
                    ((int (*)())piVar4[0x23])(p0,p1);
                }
                else
                    CamOsMemFlush(p0,p1);
                if (3 < ven_log_filters[5].log_level)
                    CamOsPrintf("[ven-d][%s] _EncDone pEncQ=%p, pstDumpReg=%p, pstDumpReg=0x%x, %x, %x, %x.\n", ven_log_filters[5].tag_str, piVar4, p0, *p0, p0[1], p0[2], p0[3]);
                iVar5 = p0[3];
                if (iVar5 != 0 && p0[2] != 0)
                {
                    iVar2 = piVar4[0x21];
                    if (iVar2 == 0)
                        iVar2 = piVar4[0x22];
                    pJpeBitStrmInfo->uOutputSize = (*(volatile u8 *)((int)p0 + 7) & 3) + iVar5 * 4 + 1 + p0[2] * -4 + iVar2;
                }
                else if (-1 < ven_log_filters[5].log_level)
                    CamOsPrintf("[ven-e][%s] %s, dump reg outbuf ptr empty (%x, %x)\n", ven_log_filters[5].tag_str, __FUNCTION__, iVar5, p0[2]);
            }
            *(volatile u8 *)(piVar4[0x1f] + 0xc) = 0;
            *(volatile u8 *)(piVar4 + 2) = 0;
            iVar5 = 0;
            if (*(volatile s8 *)((int)piVar4 + 10) != 0)
            {
                if (-1 < ven_log_filters[5].log_level)
                    CamOsPrintf("[ven-e][%s] this Done EncQ need drop\n", ven_log_filters[5].tag_str);
                iVar5 = 7;
            }
            iVar2 = *piVar4;
            if (iVar2 != 0)
            {
                piVar3 = (int *)piVar4[1];
                *(int **)(iVar2 + 4) = piVar3;
                *piVar3 = iVar2;
                *piVar4 = 0;
                piVar4[1] = 0;
            }
            bVar1 = true;
            CamOsSpinUnlockIrqRestore((void *)((int)pJpeIosHandle + 0xa0));
            if (!bVar1)
            {
                if (-1 < ven_log_filters[5].log_level)
                {
                    CamOsPrintf("[ven-e][%s] not found any done task for inst(%d)\n", ven_log_filters[5].tag_str, uCtxId);
                    return 8;
                }
                return 8;
            }
            return iVar5;
        }
        piVar4 = (int *)*piVar4;
    } while ( true );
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
    JpeIosCB_t *__s;

    if (tags != NULL)
    {
        ven_mem_allc_release_cnt = ven_mem_allc_release_cnt + 1;
        __s = (JpeIosCB_t *)CamOsMemCalloc(1,0x1a8);
        if (__s != NULL)
        {
            memset(__s,0,0x1a8);
            __s->release = _Release;
            __s->setBank = _SetBank;
            __s->encFire = _EncFire;
            __s->isrFunc = _IsrFunc;
            __s->addOutBuff = _AddOutBuff;
            __s->encCancel = _EncCancel;
            __s->encDone = _EncDone;
            __s->checkStatus = _CheckStatus;
            __s[5].setBank = (void *)&__s[5].setBank;
            __s[5].encFire = (void *)&__s[5].setBank;
            __s[5].isrFunc = (void *)&__s[5].isrFunc;
            __s[5].irqMask = (void *)&__s[5].isrFunc;
            CamOsSpinInit((CamOsSpinlock_t *)&__s[4].irqMask);
            return __s;
        }
        if (-1 < ven_log_filters[5].log_level)
        {
            CamOsPrintf("[ven-e][%s] %s, allc pJpeIos fial\n",ven_log_filters[5].tag_str, __FUNCTION__);
            return NULL;
        }
    }
    return NULL;
}
