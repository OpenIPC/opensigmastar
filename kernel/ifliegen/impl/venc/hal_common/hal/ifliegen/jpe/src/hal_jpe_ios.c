#include "hal_jpe_ios.h"
#include "hal_vcodec_common.h"
#include "cam_os_wrapper.h"
#include "venc_macros.h"

#define JPE_IOS_CMDQ_WRITE(base, reg, value, cmdq, cnt)                             \
    do                                                                              \
    {                                                                               \
        if ((cmdq) != NULL)                                                                   \
        {                                                                           \
            (cmdq)[(*(cnt))++] = ((u64)(value) << 32) | ((((u32)(base) + ((reg) << 2)) & 0xffffff) >> 1); \
        }                                                                           \
        else                                                                        \
        {                                                                           \
            JPE_IOS_WRITE(base, reg, value);                                        \
        }                                                                           \
    } while (0)

void HAL_JPE_IOS_Release(void *pstJpeIos)
{
    if (pstJpeIos)
    {
        VEN_MEM_FREE(pstJpeIos, 27);
    }
    else
    {
        HAL_VCODEC_COMMON_VenLogE("release ios , ios is NULL \n");
    }
}

JpeIos_t *HAL_JPE_IOS_Acquire(void)
{
    JpeIos_t *pstJpeIos = NULL;

    VEN_MEM_ALLOC(pstJpeIos, sizeof(JpeIos_t), 34);
    return pstJpeIos;
}

void HAL_JPE_IOS_ClearIrq(JpeIos_t *pstJpeIos, E_JPE_HAL_IRQ eMask)
{
    u64             u64BaseAddr = pstJpeIos->u64BaseAddr;
    HAL_JPE_REG_RegTable_t *pstJpeTable = &pstJpeIos->stJpeTable;

    pstJpeTable->uReg21.tReg21.reg_jpe_g_irq_clr = eMask;
    JPE_IOS_WRITE(u64BaseAddr, 0x21, pstJpeTable->uReg21.nReg21);
    pstJpeTable->uReg21.nReg21 = JPE_IOS_READ(u64BaseAddr, 0x21);
}

static void _HAL_JPE_IOS_ResetHwInternal(JpeIos_t *pstJpeIos, u64 *pu64CmdqBuf, u32 *pu32Cnt)
{
    HAL_JPE_REG_RegTable_t *pstJpeTable = &pstJpeIos->stJpeTable;

    pstJpeTable->uReg00.nReg00                     = JPE_IOS_READ(pstJpeIos->u64BaseAddr, 0x00);
    pstJpeTable->uReg00.tReg00.reg_jpe_g_soft_rstz = 0;
    JPE_IOS_CMDQ_WRITE(pstJpeIos->u64BaseAddr, 0x00, pstJpeTable->uReg00.nReg00, pu64CmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(pstJpeIos->u64BaseAddr, 0x00, pstJpeTable->uReg00.nReg00, pu64CmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(pstJpeIos->u64BaseAddr, 0x00, pstJpeTable->uReg00.nReg00, pu64CmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(pstJpeIos->u64BaseAddr, 0x00, pstJpeTable->uReg00.nReg00, pu64CmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(pstJpeIos->u64BaseAddr, 0x00, pstJpeTable->uReg00.nReg00, pu64CmdqBuf, pu32Cnt);
    pstJpeTable->uReg00.tReg00.reg_jpe_g_soft_rstz = 1;
    JPE_IOS_CMDQ_WRITE(pstJpeIos->u64BaseAddr, 0x00, pstJpeTable->uReg00.nReg00, pu64CmdqBuf, pu32Cnt);
}

s32 HAL_JPE_IOS_EncFire(JpeIos_t *pstJpeIos, HAL_JPE_DEFS_RegParams_t *pstJpeRegParams, u64 *pCmdqBuf, u32 *pu32Cnt)
{
    HAL_JPE_REG_RegTable_t *pstJpeTable = &pstJpeRegParams->stJpeTable;
    u64             u64BaseAddr = pstJpeIos->u64BaseAddr;

    pstJpeTable->uReg2b.tReg2b.reg_jpe_g_cmq_irq_force = 0;
    pstJpeTable->uReg29.tReg29.reg_jpe_g_cmq_irq_clr   = 0x1f;
    pstJpeTable->uReg21.tReg21.reg_jpe_g_irq_clr       = 0x1f;
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x2b, pstJpeTable->uReg2b.nReg2b, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x21, pstJpeTable->uReg21.nReg21, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x29, pstJpeTable->uReg29.nReg29, pCmdqBuf, pu32Cnt);
    _HAL_JPE_IOS_ResetHwInternal(pstJpeIos, pCmdqBuf, pu32Cnt);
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
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x26, pstJpeTable->uReg26.nReg26, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x27, pstJpeTable->uReg27.nReg27, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x20, pstJpeTable->uReg20.nReg20, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x28, pstJpeTable->uReg28.nReg28, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x35, pstJpeTable->uReg35.nReg35, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x36, pstJpeTable->uReg36.nReg36, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x37, pstJpeTable->uReg37.nReg37, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x38, pstJpeTable->uReg38.nReg38, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x39, pstJpeTable->uReg39.nReg39, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x3a, pstJpeTable->uReg3a.nReg3a, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x3b, pstJpeTable->uReg3b.nReg3b, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x3c, pstJpeTable->uReg3c.nReg3c, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x3d, pstJpeTable->uReg3d.nReg3d, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x40, pstJpeTable->uReg40.nReg40, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x41, pstJpeTable->uReg41.nReg41, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x42, pstJpeTable->uReg42.nReg42, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x45, pstJpeTable->uReg45.nReg45, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x48, pstJpeTable->uReg48.nReg48, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x49, pstJpeTable->uReg49.nReg49, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x4a, pstJpeTable->uReg4a.nReg4a, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x50, pstJpeTable->uReg50.nReg50, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x51, pstJpeTable->uReg51.nReg51, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x52, pstJpeTable->uReg52.nReg52, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x53, pstJpeTable->uReg53.nReg53, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x54, pstJpeTable->uReg54.nReg54, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x55, pstJpeTable->uReg55.nReg55, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x56, pstJpeTable->uReg56.nReg56, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x57, pstJpeTable->uReg57.nReg57, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x58, pstJpeTable->uReg58.nReg58, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x59, pstJpeTable->uReg59.nReg59, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x60, pstJpeTable->uReg60.nReg60, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x61, pstJpeTable->uReg61.nReg61, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x62, pstJpeTable->uReg62.nReg62, pCmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(u64BaseAddr, 0x00, pstJpeTable->uReg00.nReg00, pCmdqBuf, pu32Cnt);
    return 0;
}

void HAL_JPE_IOS_AddOutBuf(JpeIos_t *pstJpeIos, u64 u64PhyAddr, u32 u32PhyBuffSize)
{
    HAL_JPE_REG_RegTable_t *pstJpeTable = &pstJpeIos->stJpeTable;

    pstJpeTable->uReg51.nReg51 = u64PhyAddr >> 4;
    pstJpeTable->uReg52.nReg52 = u64PhyAddr >> 20;
    pstJpeTable->uReg53.nReg53 = (u64PhyAddr + u32PhyBuffSize - 1) >> 4;
    pstJpeTable->uReg54.nReg54 = (u64PhyAddr + u32PhyBuffSize - 1) >> 20;
    JPE_IOS_WRITE(pstJpeIos->u64BaseAddr, 0x51, pstJpeTable->uReg51.nReg51);
    JPE_IOS_WRITE(pstJpeIos->u64BaseAddr, 0x52, pstJpeTable->uReg52.nReg52);
    JPE_IOS_WRITE(pstJpeIos->u64BaseAddr, 0x53, pstJpeTable->uReg53.nReg53);
    JPE_IOS_WRITE(pstJpeIos->u64BaseAddr, 0x54, pstJpeTable->uReg54.nReg54);
}

void HAL_JPE_IOS_AddBufTriggerHw(JpeIos_t *pstJpeIos)
{
    HAL_JPE_REG_RegTable_t *pstJpeTable = &pstJpeIos->stJpeTable;

    pstJpeTable->uReg50.tReg50.reg_obuf_full_stop_en = 1;
    pstJpeTable->uReg50.tReg50.reg_jpeg_obuf_adr_set = 1;
    JPE_IOS_WRITE(pstJpeIos->u64BaseAddr, 0x50, pstJpeTable->uReg50.nReg50);
}

u32 HAL_JPE_IOS_DebugReadReg(u64 u64BaseAddr, u32 u32Offset)
{
    return JPE_IOS_READ(u64BaseAddr, u32Offset);
}

void HAL_JPE_IOS_DebugDump(u64 u64BaseAddr)
{
    HAL_VCODEC_COMMON_VenLogKmsg("jpe frmidx = %x, scl2jpe index 0x%x(scl send to jpe)\n", (HAL_JPE_IOS_DebugReadReg(u64BaseAddr, 0x00) >> 4) & 0xf, (HAL_JPE_IOS_DebugReadReg(u64BaseAddr, 0x75) >> 12) & 0xf);
    HAL_VCODEC_COMMON_VenLogKmsg(">>mcu (unit 16x8):\n");
    HAL_VCODEC_COMMON_VenLogKmsg("real time  : hmcu 0x%x vmcu 0x%x (record mcu real time)\n", HAL_JPE_IOS_DebugReadReg(u64BaseAddr, 0x70) & 0x7ff, HAL_JPE_IOS_DebugReadReg(u64BaseAddr, 0x71) & 0x7ff);
    HAL_VCODEC_COMMON_VenLogKmsg("frame done : hmcu 0x%x vmcu 0x%x (record mcu when frame done)\n", HAL_JPE_IOS_DebugReadReg(u64BaseAddr, 0x72), HAL_JPE_IOS_DebugReadReg(u64BaseAddr, 0x73));
    HAL_VCODEC_COMMON_VenLogKmsg(">>row cnt(ring/imi line cnt):\n");
    HAL_VCODEC_COMMON_VenLogKmsg("real time       : row cnt jpe2scl 0x%x, scl2jpe 0x%x (record row cnt real time,%lld)\n", HAL_JPE_IOS_DebugReadReg(u64BaseAddr, 0x76), HAL_JPE_IOS_DebugReadReg(u64BaseAddr, 0x77), CamOsGetTimeInMs());
    HAL_VCODEC_COMMON_VenLogKmsg("interrupt latch : row cnt jpe2scl 0x%x, scl2jpe 0x%x (record row cnt when interrupt)\n", HAL_JPE_IOS_DebugReadReg(u64BaseAddr, 0x78), HAL_JPE_IOS_DebugReadReg(u64BaseAddr, 0x79));
    HAL_VCODEC_COMMON_VenLogKmsg("trigger latch   : row cnt jpe2scl 0x%x, scl2jpe 0x%x (record row cnt when trigger jpe)\n", HAL_JPE_IOS_DebugReadReg(u64BaseAddr, 0x7a), HAL_JPE_IOS_DebugReadReg(u64BaseAddr, 0x7b));
}

static void _HAL_JPE_IOS_GetOutputSize(u64 u64BaseAddr, u32 *pu32EncSize, u32 u32HeaderLen, u8 u8IsBspRing)
{
    *pu32EncSize = ((u32)JPE_IOS_READ(u64BaseAddr, 0x68) << 16) + JPE_IOS_READ(u64BaseAddr, 0x67) + u32HeaderLen;
}

s32 HAL_JPE_IOS_Isr(JpeIos_t *pstJpeIos, u32 *pu32CtxId, codec_status_e *pIsrStatus, u64 *pu64InAddr, u64 *pu64OutputAddr, u32 *pu32EncSize)
{
    u16 u16IsrState;
    u64 u64BaseAddr  = pstJpeIos->u64BaseAddr;
    u32 u32HeaderLen = 0;

    u16IsrState = JPE_IOS_READ(u64BaseAddr, 0x22);
    if (!(u16IsrState & E_JPE_HAL_IRQ_ALL))
    {
        if (pIsrStatus)
        {
            *pIsrStatus = E_CODEC_STATE_DONE;
        }
        HAL_VCODEC_COMMON_VenLogE("isr out for cmdq\n");
        return 0;
    }
    if (u16IsrState & E_JPE_HAL_IRQ_FRAME_DONE)
    {
        JPE_IOS_WRITE(u64BaseAddr, 0x23, 0);
        HAL_JPE_IOS_ClearIrq(pstJpeIos, E_JPE_HAL_IRQ_FRAME_DONE);
        if (pIsrStatus)
        {
            *pIsrStatus = E_CODEC_STATE_DONE;
        }
        return 0;
    }
    else if (u16IsrState & E_JPE_HAL_IRQ_BSPOBUF_FULL)
    {
        HAL_JPE_IOS_ClearIrq(pstJpeIos, E_JPE_HAL_IRQ_BSPOBUF_FULL);
        if (pIsrStatus)
        {
            *pIsrStatus = E_CODEC_STATE_BSBUF_EMPTY;
        }
        if (pu32CtxId)
        {
            *pu32CtxId = _HAL_JPE_IOS_GetCurrCtxId(pstJpeIos);
        }
        if (pu64InAddr)
        {
            *pu64InAddr = (((u64)JPE_IOS_READ(u64BaseAddr, 0x09) << 16) + JPE_IOS_READ(u64BaseAddr, 0x08)) << 4;
        }
    }
    else if (u16IsrState & E_JPE_HAL_IRQ_BSPOBUF_RST)
    {
        HAL_JPE_IOS_ClearIrq(pstJpeIos, E_JPE_HAL_IRQ_BSPOBUF_RST);
        if (pIsrStatus)
        {
            *pIsrStatus = E_CODEC_STATE_SLICE_DONE;
        }
        if (pu32CtxId)
        {
            *pu32CtxId = _HAL_JPE_IOS_GetCurrCtxId(pstJpeIos);
        }
        if (pu64InAddr)
        {
            *pu64InAddr = (((u64)JPE_IOS_READ(u64BaseAddr, 0x09) << 16) + JPE_IOS_READ(u64BaseAddr, 0x08)) << 4;
        }
    }
    else if (u16IsrState & E_JPE_HAL_IRQ_TXIP_TIMEOUT)
    {
        HAL_JPE_IOS_ClearIrq(pstJpeIos, E_JPE_HAL_IRQ_TXIP_TIMEOUT);
        if (pIsrStatus)
        {
            *pIsrStatus = E_CODEC_STATE_HW_TIMEOUT;
        }
        if (pu32CtxId)
        {
            *pu32CtxId = _HAL_JPE_IOS_GetCurrCtxId(pstJpeIos);
        }
        HAL_VCODEC_COMMON_VenLogKmsg("JPE Isr Timeout\n");
        HAL_JPE_IOS_DebugDump(u64BaseAddr);
        HAL_JPE_IOS_ResetHw(pstJpeIos);
        return 0;
    }
    else if (u16IsrState & E_JPE_HAL_IRQ_IMI_OVERFLOW)
    {
        HAL_JPE_IOS_ClearIrq(pstJpeIos, E_JPE_HAL_IRQ_IMI_OVERFLOW);
        if (pIsrStatus)
        {
            *pIsrStatus = E_CODEC_STATE_RING_FULL;
        }
        if (pu32CtxId)
        {
            *pu32CtxId = _HAL_JPE_IOS_GetCurrCtxId(pstJpeIos);
        }
        HAL_VCODEC_COMMON_VenLogKmsg("JPE Isr Oflow\n");
        HAL_JPE_IOS_DebugDump(u64BaseAddr);
        HAL_JPE_IOS_ResetHw(pstJpeIos);
        return 0;
    }
    else if (u16IsrState & E_JPE_HAL_IRQ_ENTRY_ERROR)
    {
        HAL_JPE_IOS_ClearIrq(pstJpeIos, E_JPE_HAL_IRQ_ENTRY_ERROR);
        if (pIsrStatus)
        {
            *pIsrStatus = E_CODEC_STATE_OTHERS;
        }
        if (pu32CtxId)
        {
            *pu32CtxId = _HAL_JPE_IOS_GetCurrCtxId(pstJpeIos);
        }
        HAL_JPE_IOS_ResetHw(pstJpeIos);
        HAL_JPE_IOS_ResetFrameIdx(pstJpeIos);
        HAL_VCODEC_COMMON_VenLogE("Isr Entry Table Error!!!\n");
        return 0;
    }
    else if (u16IsrState & E_JPE_HAL_IRQ_BSP_OVERFLOW)
    {
        HAL_JPE_IOS_ClearIrq(pstJpeIos, E_JPE_HAL_IRQ_BSP_OVERFLOW);
        if (pIsrStatus)
        {
            *pIsrStatus = E_CODEC_STATE_BSBUF_OVERFLOW;
        }
        if (pu32CtxId)
        {
            *pu32CtxId = _HAL_JPE_IOS_GetCurrCtxId(pstJpeIos);
        }
        if (pu64InAddr)
        {
            *pu64InAddr = (((u64)JPE_IOS_READ(u64BaseAddr, 0x09) << 16) + JPE_IOS_READ(u64BaseAddr, 0x08)) << 4;
        }
        u32HeaderLen = JPE_IOS_READ(u64BaseAddr, 0x49);
        if (u32HeaderLen & 0x8000)
        {
            u32HeaderLen = 0;
        }
        else
        {
            JPE_IOS_WRITE(u64BaseAddr, 0x49, u32HeaderLen | 0x8000);
        }
        if (pu64OutputAddr)
        {
            *pu64OutputAddr = ((((u64)JPE_IOS_READ(u64BaseAddr, 0x64) << 16) + JPE_IOS_READ(u64BaseAddr, 0x63)) << 4) - u32HeaderLen;
        }
        if (pu32EncSize)
        {
            _HAL_JPE_IOS_GetOutputSize(u64BaseAddr, pu32EncSize, u32HeaderLen, JPE_IOS_READ(pstJpeIos->u64BaseAddr, 0x5a) & 1);
        }
        HAL_JPE_IOS_ResetHw(pstJpeIos);
        HAL_JPE_IOS_ResetFrameIdx(pstJpeIos);
        return 0;
    }
    else
    {
        return 0;
    }

    u32HeaderLen = JPE_IOS_READ(u64BaseAddr, 0x49);
    if (u32HeaderLen & 0x8000)
    {
        u32HeaderLen = 0;
    }
    else
    {
        JPE_IOS_WRITE(u64BaseAddr, 0x49, u32HeaderLen | 0x8000);
    }
    if (pu64OutputAddr)
    {
        *pu64OutputAddr = ((((u64)JPE_IOS_READ(u64BaseAddr, 0x64) << 16) + JPE_IOS_READ(u64BaseAddr, 0x63)) << 4) - u32HeaderLen;
    }
    if (pu32EncSize)
    {
        _HAL_JPE_IOS_GetOutputSize(u64BaseAddr, pu32EncSize, u32HeaderLen, JPE_IOS_READ(pstJpeIos->u64BaseAddr, 0x5a) & 1);
    }
    return 0;
}

s32 HAL_JPE_IOS_ResetHw(JpeIos_t *pstJpeIos)
{
    _HAL_JPE_IOS_ResetHwInternal(pstJpeIos, NULL, NULL);
    return 0;
}

s32 HAL_JPE_IOS_MaskIrq(JpeIos_t *pstJpeIos)
{
    HAL_JPE_REG_RegTable_t *pstJpeTable = &pstJpeIos->stJpeTable;
    u64 *           pu64CmdqBuf = NULL;
    u32 *           pu32Cnt     = NULL;

    pstJpeTable->uReg28.tReg28.reg_jpe_g_cmq_irq_mask = E_JPE_HAL_IRQ_ALL;
    pstJpeTable->uReg20.tReg20.reg_jpe_g_irq_mask     = E_JPE_HAL_IRQ_ALL;
    JPE_IOS_CMDQ_WRITE(pstJpeIos->u64BaseAddr, 0x28, pstJpeTable->uReg28.nReg28, pu64CmdqBuf, pu32Cnt);
    JPE_IOS_CMDQ_WRITE(pstJpeIos->u64BaseAddr, 0x20, pstJpeTable->uReg20.nReg20, pu64CmdqBuf, pu32Cnt);
    return 0;
}

void HAL_JPE_IOS_ResetFrameIdx(JpeIos_t *pstJpeIos)
{
    HAL_JPE_REG_RegTable_t *pstJpeTable = &pstJpeIos->stJpeTable;
    u16             u16RingReg  = JPE_IOS_READ(pstJpeIos->u64BaseAddr, 0x11);

    if (u16RingReg)
    {
        pstJpeTable->uReg00.nReg00 = (JPE_IOS_READ(pstJpeIos->u64BaseAddr, 0x00) & ~0xf1) | 0xf0;
        JPE_IOS_WRITE(pstJpeIos->u64BaseAddr, 0x00, pstJpeTable->uReg00.nReg00);
    }
}

void HAL_JPE_IOS_ForceCmdqIrq(JpeIos_t *pstJpeIos, u32 u32IrqType)
{
    HAL_JPE_REG_RegTable_t *pstJpeTable = &pstJpeIos->stJpeTable;

    pstJpeTable->uReg2b.tReg2b.reg_jpe_g_cmq_irq_force = u32IrqType;
    JPE_IOS_WRITE(pstJpeIos->u64BaseAddr, 0x2b, pstJpeTable->uReg2b.nReg2b);
}
