#include "cam_os_wrapper.h"
#include "../../../common/inc/mhve_def.h"
#include "../inc/hal_jpe_ios.h"
#include <linux/string.h>

#define VEN_ERR(fmt, args...) CamOsPrintf("[ven-e][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)

#define VEN_KERN(fmt, args...) CamOsPrintf("\0017[ven-k][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)

#define VEN_MEM_CALLOC(ptr, size)      \
    do                                 \
    {                                  \
        g_s32VenMemAllcReleaseCnt++;   \
        ptr = CamOsMemCalloc(1, size); \
        if (ptr)                       \
            memset(ptr, 0, size);      \
    } while (0)

#define VEN_MEM_FREE(ptr)            \
    do                               \
    {                                \
        CamOsMemRelease(ptr);        \
        g_s32VenMemAllcReleaseCnt--; \
    } while (0)

#define JPE_IOS_WRITE(base, reg, value) (*(volatile u16 *)((u32)(base) + ((reg) << 2)) = (value))

#define JPE_IOS_CMDQ_WRITE(base, reg, value, cmdq, cnt)                                                          \
    do                                                                                                           \
    {                                                                                                            \
        if (cmdq)                                                                                                \
            (cmdq)[(*(cnt))++] = ((u64)(value) << 32) | ((((u32)(base) + ((reg) << 2)) & 0xFFFFFF) >> 1);        \
        else                                                                                                     \
            JPE_IOS_WRITE(base, reg, value);                                                                     \
    } while (0)

#define SCL_FRAME_IDX_REG0 0xFD244ED8
#define SCL_FRAME_IDX_REG1 0xFD244EDC

extern int g_s32VenMemAllcReleaseCnt;

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE_IOS;

void HalJpeIosRelease(void *pstJpeIos)
{
    if (!pstJpeIos)
    {
        VEN_ERR("release ios , ios is NULL \n");
        return;
    }

    VEN_MEM_FREE(pstJpeIos);
}

JpeIos_t *HalJpeIosAcquire(void)
{
    JpeIos_t *pstJpeIos;

    VEN_MEM_CALLOC(pstJpeIos, sizeof(JpeIos_t));

    return pstJpeIos;
}

static void _HalJpeIosClearIrq(JpeIos_t *pstJpeIos, E_JPE_HAL_IRQ eMask)
{
    u64             u64BaseAddr = pstJpeIos->u64BaseAddr;
    ST_JpeRegTable *pstJpeTable = &pstJpeIos->stJpeTable;

    pstJpeTable->uReg21.tReg21.reg_jpe_g_irq_clr = eMask;
    JPE_IOS_WRITE(u64BaseAddr, 0x21, pstJpeTable->uReg21.nReg21);
    pstJpeTable->uReg21.nReg21 = JPE_IOS_READ(u64BaseAddr, 0x21);
}

static inline void _HalJpeIosResetHwInternal(JpeIos_t *pstJpeIos, u64 *pu64CmdqBuf, u32 *pu32Cnt)
{
    ST_JpeRegTable *pstJpeTable = &pstJpeIos->stJpeTable;

    pstJpeTable->uReg00.tReg00.reg_jpe_g_soft_rstz = 0;
    JPE_IOS_CMDQ_WRITE(pstJpeIos->u64BaseAddr, 0x00, pstJpeTable->uReg00.nReg00, pu64CmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(pstJpeIos->u64BaseAddr, 0x00, pstJpeTable->uReg00.nReg00, pu64CmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(pstJpeIos->u64BaseAddr, 0x00, pstJpeTable->uReg00.nReg00, pu64CmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(pstJpeIos->u64BaseAddr, 0x00, pstJpeTable->uReg00.nReg00, pu64CmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(pstJpeIos->u64BaseAddr, 0x00, pstJpeTable->uReg00.nReg00, pu64CmdqBuf, pu32Cnt);
    pstJpeTable->uReg00.tReg00.reg_jpe_g_soft_rstz = 1;
    JPE_IOS_CMDQ_WRITE(pstJpeIos->u64BaseAddr, 0x00, pstJpeTable->uReg00.nReg00, pu64CmdqBuf, pu32Cnt);
}

s32 HalJpeIosEncFire(JpeIos_t *pstJpeIos, ST_JpeRegParams *pstJpeRegParams, u64 *pCmdqBuf, u32 *pu32Cnt)
{
    ST_JpeRegTable *pstJpeTable = &pstJpeRegParams->stJpeTable;
    u64             u64BaseAddr = pstJpeIos->u64BaseAddr;

    pstJpeTable->uReg2b.tReg2b.reg_jpe_g_cmq_irq_force = 0;
    pstJpeTable->uReg29.tReg29.reg_jpe_g_cmq_irq_clr   = 0x1F;
    pstJpeTable->uReg21.tReg21.reg_jpe_g_irq_clr       = 0x1F;
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x2b, pstJpeTable->uReg2b.nReg2b, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x21, pstJpeTable->uReg21.nReg21, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x29, pstJpeTable->uReg29.nReg29, pCmdqBuf, pu32Cnt);

    if (!pstJpeTable->uReg11.tReg11.reg_jpe_s_yuvldr_imi_en && !pstJpeTable->uReg11.tReg11.reg_jpe_s_yuvldr_ring_en)
        _HalJpeIosResetHwInternal(pstJpeIos, pCmdqBuf, pu32Cnt);

    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x01, pstJpeTable->uReg01.nReg01, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x02, pstJpeTable->uReg02.nReg02, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x03, pstJpeTable->uReg03.nReg03, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x08, pstJpeTable->uReg08.nReg08, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x09, pstJpeTable->uReg09.nReg09, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x0a, pstJpeTable->uReg0a.nReg0a, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x0b, pstJpeTable->uReg0b.nReg0b, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x0c, pstJpeTable->uReg0c.nReg0c, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x0d, pstJpeTable->uReg0d.nReg0d, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x0e, pstJpeTable->uReg0e.nReg0e, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x0f, pstJpeTable->uReg0f.nReg0f, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x11, pstJpeTable->uReg11.nReg11, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x12, pstJpeTable->uReg12.nReg12, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x13, pstJpeTable->uReg13.nReg13, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x14, pstJpeTable->uReg14.nReg14, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x15, pstJpeTable->uReg15.nReg15, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x16, pstJpeTable->uReg16.nReg16, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x17, pstJpeTable->uReg17.nReg17, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x1a, pstJpeTable->uReg1a.nReg1a, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x1b, pstJpeTable->uReg1b.nReg1b, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x1c, pstJpeTable->uReg1c.nReg1c, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x1d, pstJpeTable->uReg1d.nReg1d, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x1e, pstJpeTable->uReg1e.nReg1e, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x5a, pstJpeTable->uReg5a.nReg5a, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x5b, pstJpeTable->uReg5b.nReg5b, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x5c, pstJpeTable->uReg5c.nReg5c, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x5d, pstJpeTable->uReg5d.nReg5d, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x5e, pstJpeTable->uReg5e.nReg5e, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x20, pstJpeTable->uReg20.nReg20, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x28, pstJpeTable->uReg28.nReg28, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x40, pstJpeTable->uReg40.nReg40, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x41, pstJpeTable->uReg41.nReg41, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x42, pstJpeTable->uReg42.nReg42, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x45, pstJpeTable->uReg45.nReg45, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x48, pstJpeTable->uReg48.nReg48, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x49, pstJpeTable->uReg49.nReg49, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x50, pstJpeTable->uReg50.nReg50, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x51, pstJpeTable->uReg51.nReg51, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x52, pstJpeTable->uReg52.nReg52, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x53, pstJpeTable->uReg53.nReg53, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x54, pstJpeTable->uReg54.nReg54, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x58, pstJpeTable->uReg58.nReg58, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x59, pstJpeTable->uReg59.nReg59, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x60, pstJpeTable->uReg60.nReg60, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x61, pstJpeTable->uReg61.nReg61, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x62, pstJpeTable->uReg62.nReg62, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x00, pstJpeTable->uReg00.nReg00, pCmdqBuf, pu32Cnt);

    return 0;
}

void HalJpeIosAddOutBuf(JpeIos_t *pstJpeIos, u64 u64PhyAddr, u32 u32PhyBuffSize)
{
    ST_JpeRegTable *pstJpeTable = &pstJpeIos->stJpeTable;

    pstJpeTable->uReg51.nReg51 = u64PhyAddr >> 4;
    pstJpeTable->uReg52.nReg52 = u64PhyAddr >> 20;
    pstJpeTable->uReg53.nReg53 = (u64PhyAddr + u32PhyBuffSize - 1) >> 4;
    pstJpeTable->uReg54.nReg54 = (u64PhyAddr + u32PhyBuffSize - 1) >> 20;
    JPE_IOS_WRITE(pstJpeIos->u64BaseAddr, 0x51, pstJpeTable->uReg51.nReg51);
    JPE_IOS_WRITE(pstJpeIos->u64BaseAddr, 0x52, pstJpeTable->uReg52.nReg52);
    JPE_IOS_WRITE(pstJpeIos->u64BaseAddr, 0x53, pstJpeTable->uReg53.nReg53);
    JPE_IOS_WRITE(pstJpeIos->u64BaseAddr, 0x54, pstJpeTable->uReg54.nReg54);
}

void HalJpeIosAddBufTriggerHw(JpeIos_t *pstJpeIos)
{
    ST_JpeRegTable *pstJpeTable = &pstJpeIos->stJpeTable;

    pstJpeTable->uReg50.tReg50.reg_obuf_full_stop_en = 1;
    pstJpeTable->uReg50.tReg50.reg_jpeg_obuf_adr_set = 1;
    JPE_IOS_WRITE(pstJpeIos->u64BaseAddr, 0x50, pstJpeTable->uReg50.nReg50);
}

inline u16 HalJpeIosDebugReadReg(u64 u64BaseAddr, u32 u32Offset)
{
    return JPE_IOS_READ(u64BaseAddr, u32Offset);
}

void HalJpeIosDebugDump(u64 u64BaseAddr)
{
    u64 u64RegVal;

    u64RegVal = HalJpeIosDebugReadReg(u64BaseAddr, 0x70);
    u64RegVal |= (u32)HalJpeIosDebugReadReg(u64BaseAddr, 0x71) << 16;
    u64RegVal |= (u64)HalJpeIosDebugReadReg(u64BaseAddr, 0x72) << 32;

    VEN_KERN("jpe frmidx = %x, scl frm idx  0x%x - 0x%x\n", (HalJpeIosDebugReadReg(u64BaseAddr, 0x00) >> 4) & 0xF,
             *(volatile u16 *)SCL_FRAME_IDX_REG0, *(volatile u16 *)SCL_FRAME_IDX_REG1);
    VEN_KERN(">>mcu (unit 16x8):\n");
    VEN_KERN("real time  : hmcu 0x%x vmcu 0x%x (record mcu real time)\n", (u64RegVal >> 4) & 0x7FF, (u64RegVal >> 15) & 0x7FF);
    VEN_KERN("frame done : hmcu 0x%x vmcu 0x%x (record mcu when frame done)\n", (u64RegVal >> 26) & 0x7FF,
             (u64RegVal >> 37) & 0x7FF);
    VEN_KERN(">>row cnt(ring/imi line cnt):\n");
    VEN_KERN("real time       : row cnt jpe2scl 0x%x, scl2jpe 0x%x (record row cnt real time)\n", HalJpeIosDebugReadReg(u64BaseAddr, 0x76),
             HalJpeIosDebugReadReg(u64BaseAddr, 0x77));
    VEN_KERN("interrupt latch : row cnt jpe2scl 0x%x, scl2jpe 0x%x (record row cnt when interrupt)\n",
             HalJpeIosDebugReadReg(u64BaseAddr, 0x78) & 0x3FFF, HalJpeIosDebugReadReg(u64BaseAddr, 0x79) & 0x3FFF);
    VEN_KERN("trigger latch   : row cnt jpe2scl 0x%x, scl2jpe 0x%x (record row cnt when trigger jpe)\n",
             HalJpeIosDebugReadReg(u64BaseAddr, 0x7A) & 0x3FFF, HalJpeIosDebugReadReg(u64BaseAddr, 0x7B) & 0x3FFF);
}

s32 HalJpeIosIsr(JpeIos_t *pstJpeIos, u32 *pu32CtxId, codec_status_e *pIsrStatus, u64 *pu64InAddr, u64 *pu64OutputAddr, u32 *pu32EncSize)
{
    u64 u64BaseAddr = pstJpeIos->u64BaseAddr;
    u16 u16IsrState;
    u32 u32HeaderLen = 0;

    u16IsrState = JPE_IOS_READ(u64BaseAddr, 0x22);
    if (!(u16IsrState & JPE_HAL_IRQ_ALL))
    {
        if (pIsrStatus)
            *pIsrStatus = CODEC_STATE_DONE;
        VEN_ERR("isr out for cmdq\n");
        return 0;
    }

    if (u16IsrState & JPE_HAL_IRQ_FRAME_DONE)
    {
        JPE_IOS_WRITE(u64BaseAddr, 0x23, 0);
        _HalJpeIosClearIrq(pstJpeIos, JPE_HAL_IRQ_FRAME_DONE);
        if (pIsrStatus)
            *pIsrStatus = CODEC_STATE_DONE;
        return 0;
    }
    else if (u16IsrState & JPE_HAL_IRQ_BSPOBUF_FULL)
    {
        _HalJpeIosClearIrq(pstJpeIos, JPE_HAL_IRQ_BSPOBUF_FULL);
        if (pIsrStatus)
            *pIsrStatus = CODEC_STATE_BSBUF_EMPTY;
        if (pu32CtxId)
            *pu32CtxId = HalJpeIosGetCurrCtxId(pstJpeIos);
        if (pu64InAddr)
            *pu64InAddr = (((u64)((u32)JPE_IOS_READ(u64BaseAddr, 0x09) << 16)) + JPE_IOS_READ(u64BaseAddr, 0x08)) << 4;
    }
    else if (u16IsrState & JPE_HAL_IRQ_BSPOBUF_RST)
    {
        _HalJpeIosClearIrq(pstJpeIos, JPE_HAL_IRQ_BSPOBUF_RST);
        if (pIsrStatus)
            *pIsrStatus = CODEC_STATE_SLICE_DONE;
        if (pu32CtxId)
            *pu32CtxId = HalJpeIosGetCurrCtxId(pstJpeIos);
        if (pu64InAddr)
            *pu64InAddr = (((u64)((u32)JPE_IOS_READ(u64BaseAddr, 0x09) << 16)) + JPE_IOS_READ(u64BaseAddr, 0x08)) << 4;
    }
    else if (u16IsrState & JPE_HAL_IRQ_TXIP_TIMEOUT)
    {
        _HalJpeIosClearIrq(pstJpeIos, JPE_HAL_IRQ_TXIP_TIMEOUT);
        if (pIsrStatus)
            *pIsrStatus = CODEC_STATE_HW_TIMEOUT;
        if (pu32CtxId)
            *pu32CtxId = HalJpeIosGetCurrCtxId(pstJpeIos);
        VEN_KERN("JPE Isr Timeout\n");
        HalJpeIosDebugDump(pstJpeIos->u64BaseAddr);
        return 0;
    }
    else if (u16IsrState & JPE_HAL_IRQ_IMI_OVERFLOW)
    {
        _HalJpeIosClearIrq(pstJpeIos, JPE_HAL_IRQ_IMI_OVERFLOW);
        if (pIsrStatus)
            *pIsrStatus = CODEC_STATE_RING_FULL;
        if (pu32CtxId)
            *pu32CtxId = HalJpeIosGetCurrCtxId(pstJpeIos);
        VEN_KERN("JPE Isr Oflow\n");
        HalJpeIosDebugDump(pstJpeIos->u64BaseAddr);
        return 0;
    }
    else if (u16IsrState & JPE_HAL_IRQ_ENTRY_ERROR)
    {
        _HalJpeIosClearIrq(pstJpeIos, JPE_HAL_IRQ_ENTRY_ERROR);
        if (pIsrStatus)
            *pIsrStatus = CODEC_STATE_OTHERS;
        if (pu32CtxId)
            *pu32CtxId = HalJpeIosGetCurrCtxId(pstJpeIos);
        VEN_ERR("Isr Entry Table Error!!!\n");
        return 0;
    }
    else
    {
        return 0;
    }

    u32HeaderLen = JPE_IOS_READ(u64BaseAddr, 0x49);
    if (u32HeaderLen & 0x8000)
        u32HeaderLen = 0;
    else
        JPE_IOS_WRITE(u64BaseAddr, 0x49, u32HeaderLen | 0x8000);

    if (pu64OutputAddr)
        *pu64OutputAddr =
            ((((u64)((u32)JPE_IOS_READ(u64BaseAddr, 0x64) << 16)) + JPE_IOS_READ(u64BaseAddr, 0x63)) << 4) - u32HeaderLen;
    if (pu32EncSize)
        *pu32EncSize = ((u32)JPE_IOS_READ(u64BaseAddr, 0x68) << 16) + JPE_IOS_READ(u64BaseAddr, 0x67) + u32HeaderLen;

    return 0;
}

s32 HalJpeIosResetHw(JpeIos_t *pstJpeIos)
{
    _HalJpeIosResetHwInternal(pstJpeIos, NULL, NULL);

    return 0;
}

s32 HalJpeIosMaskIrq(JpeIos_t *pstJpeIos)
{
    ST_JpeRegTable *pstJpeTable = &pstJpeIos->stJpeTable;
    u64 *           pu64CmdqBuf = NULL;
    u32 *           pu32Cnt     = NULL;

    pstJpeTable->uReg28.tReg28.reg_jpe_g_cmq_irq_mask = JPE_HAL_IRQ_ALL;
    pstJpeTable->uReg20.tReg20.reg_jpe_g_irq_mask     = JPE_HAL_IRQ_ALL;
    JPE_IOS_CMDQ_WRITE(pstJpeIos->u64BaseAddr, 0x28, pstJpeTable->uReg28.nReg28, pu64CmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(pstJpeIos->u64BaseAddr, 0x20, pstJpeTable->uReg20.nReg20, pu64CmdqBuf, pu32Cnt);

    return 0;
}

void HalJpeIosResetFrameIdx(JpeIos_t *pstJpeIos)
{
    ST_JpeRegTable *pstJpeTable = &pstJpeIos->stJpeTable;
    u16             u16RingReg  = JPE_IOS_READ(pstJpeIos->u64BaseAddr, 0x11);

    if (u16RingReg)
    {
        pstJpeTable->uReg00.nReg00                     = JPE_IOS_READ(pstJpeIos->u64BaseAddr, 0x00);
        pstJpeTable->uReg00.tReg00.reg_opr_jpeg_enc_en = 0;
        pstJpeTable->uReg00.tReg00.reg_jpe_g_frame_idx = 0xF;
        JPE_IOS_WRITE(pstJpeIos->u64BaseAddr, 0x00, pstJpeTable->uReg00.nReg00);
    }
}

void HalJpeIosForceCmdqIrq(JpeIos_t *pstJpeIos, u32 u32IrqType)
{
    ST_JpeRegTable *pstJpeTable = &pstJpeIos->stJpeTable;

    pstJpeTable->uReg2b.tReg2b.reg_jpe_g_cmq_irq_force = u32IrqType;
    JPE_IOS_WRITE(pstJpeIos->u64BaseAddr, 0x2b, pstJpeTable->uReg2b.nReg2b);
}
