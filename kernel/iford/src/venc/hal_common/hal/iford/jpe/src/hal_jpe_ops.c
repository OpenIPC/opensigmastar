#include "../inc/hal_jpe_ops.h"
#include "../../../common/inc/hal_vcodec_common.h"
#include "../inc/hal_jpe_defs.h"
#include "cam_os_wrapper.h"

void _HalJpeOpsDumpReg(ST_JpeDumpRegister *pstDumpReg);

#define JPE_ALIGN_UP(x, n) (((x) + (n) - 1) & ~((n) - 1))
#define JPE_IS_NV_FMT(fmt) ((fmt) == JPE_RAW_NV12 || (fmt) == JPE_RAW_NV21)

s32 HalJpeOpsParseToRegTable(ST_JpeEncTask *pstEncTask, ST_JpeEncParams *pstParams, ST_JpeRegParams *pstJpeRegParams)
{
    u8 uVar1;
    u8 bVar2;
    short sVar3;
    u32 uVar4;
    input_mode_e iVar5;
    u32 uVar6;
    int iVar7;
    u32 uVar8;
    u16 uVar9;
    u16 uVar10;
    int iVar11;
    int iVar12;
    uint32 uVar13;
    u16 uVar14;
    E_JPE_RAW_FORMAT EVar15;
    u32 uVar16;
    u32 uVar17;
    u32 uVar18;
    int iVar19;
    unsigned char bVar20;

    uVar17 = (u32)pstEncTask->stOutputBuffer.uMiuAddr;
    iVar11 = *(int *)((int)&pstEncTask->stOutputBuffer.uMiuAddr + 4);
    EVar15 = pstParams->stJpeResolutionParams.eRawFormat;
    uVar6 = (u32)pstEncTask->stInputInfo.stInBufC.uMiuAddr;
    iVar19 = *(int *)((int)&pstEncTask->stInputInfo.stInBufC.uMiuAddr + 4);
    uVar16 = EVar15 - JPE_RAW_NV12;
    iVar7 = (int)pstEncTask->stInputInfo.stInBufY.uMiuAddr;
    iVar12 = *(int *)((int)&pstEncTask->stInputInfo.stInBufY.uMiuAddr + 4);
    uVar9 = pstJpeRegParams->stJpeTable.uReg0c.nReg0c;
    if (uVar16 < 2)
    {
        uVar18 = 0x10;
    }
    else
        uVar18 = 8;
    pstJpeRegParams->stJpeTable.uReg0f.nReg0f = (pstJpeRegParams->stJpeTable.uReg0f.nReg0f & 0xf898) | (u16)(pstJpeRegParams->u8RgnAttached == 1) * 4 | 0x743;
    pstJpeRegParams->stJpeTable.uReg20.tReg20.reg_jpe_g_irq_mask = 0;
    pstJpeRegParams->stJpeTable.uReg28.tReg28.reg_jpe_g_cmq_irq_mask = 0x3e;
    pstJpeRegParams->stJpeTable.uReg01.nReg01 = ((short)pstParams->stJpeResolutionParams.u32CropW + 0xfU) & 0xfff0;
    pstJpeRegParams->stJpeTable.uReg02.nReg02 = (u16)pstParams->stJpeResolutionParams.u32CropH;
    pstJpeRegParams->stJpeTable.uReg0c.nReg0c = (uVar9 & 0xf000) | ((u16)(pstEncTask->stInputInfo.u32Pitch >> 4) & 0xfff);
    uVar1 = pstJpeRegParams->u8JpeTimeOutIrqEnable;
    pstJpeRegParams->stJpeTable.uReg0d.nReg0d = (pstJpeRegParams->stJpeTable.uReg0d.nReg0d & 0xf000) | ((u16)(pstEncTask->stInputInfo.u32Pitch >> 4) & 0xfff);
    bVar2 = *(u8 *)&pstJpeRegParams->stJpeTable.uReg58;
    if (uVar1 == 1)
    {
        *(u8 *)&pstJpeRegParams->stJpeTable.uReg58 = bVar2 | 1;
        pstJpeRegParams->stJpeTable.uReg59.tReg59.reg_pjeg_timeout_cnt_st = (u8)pstJpeRegParams->u32JpeClkCycle[0];
        pstJpeRegParams->stJpeTable.uReg59.tReg59.reg_pjeg_timeout_cnt_af = (u8)pstJpeRegParams->u32JpeClkCycle[1];
    }
    else
        *(u8 *)&pstJpeRegParams->stJpeTable.uReg58 = bVar2 & 0xfe;
    *(u8 *)&pstJpeRegParams->stJpeTable.uReg55 = *(u8 *)&pstJpeRegParams->stJpeTable.uReg55 & 0xfe;
    if (pstEncTask->u8LoadQns == 0)
    {
        uVar9 = 0x80;
    }
    else
        uVar9 = 0x82;
    pstJpeRegParams->stJpeTable.uReg55.nReg55 = uVar9 | (pstJpeRegParams->stJpeTable.uReg55.nReg55 & 0xd);
    uVar4 = (u32)pstJpeRegParams->u64QnsTableMiuAddr;
    uVar1 = pstJpeRegParams->u8JpeHandShakeEnable;
    pstJpeRegParams->stJpeTable.uReg57.nReg57 = (u16)(uVar4 >> 0x14) | (u16)(*(int *)((int)&pstJpeRegParams->u64QnsTableMiuAddr + 4) << 0xc);
    pstJpeRegParams->stJpeTable.uReg56.nReg56 = (u16)(uVar4 >> 4);
    *(u8 *)&pstJpeRegParams->stJpeTable.uReg03 = (uVar1 != 1) | 8U | (*(u8 *)&pstJpeRegParams->stJpeTable.uReg03 & 0xf6);
    *(u8 *)&pstJpeRegParams->stJpeTable.uReg03 = (*(u8 *)&pstJpeRegParams->stJpeTable.uReg03 & 0xef) | (pstEncTask->stInputInfo.u8DeCompressEnable == 0) << 4;
    uVar13 = pstParams->stJpeRstMarkerParams.u32RestartInterval;
    pstJpeRegParams->stJpeTable.uReg1a.nReg1a = (u16)uVar13;
    bVar20 = 0;
    if (uVar13 != 0)
        bVar20 = pstParams->stJpeRstMarkerParams.u8RstIrqEnable != 0;
    *(u8 *)&pstJpeRegParams->stJpeTable.uReg1b = (*(u8 *)&pstJpeRegParams->stJpeTable.uReg1b & 0xfe) | bVar20;
    uVar10 = (u16)((u32)(iVar7 << 0xc) >> 0x10);
    pstJpeRegParams->stJpeTable.uReg08.nReg08 = uVar10;
    uVar9 = (u16)((u32)iVar7 >> 0x14) | (u16)(iVar12 << 0xc);
    pstJpeRegParams->stJpeTable.uReg09.nReg09 = uVar9;
    uVar14 = (u16)(uVar6 >> 0x10);
    if (uVar16 < 2)
    {
        pstJpeRegParams->stJpeTable.uReg0a.nReg0a = (u16)(uVar6 >> 4);
        pstJpeRegParams->stJpeTable.uReg0b.nReg0b = uVar14 >> 4 | (u16)(iVar19 << 0xc);
    }
    iVar5 = pstEncTask->stInputInfo.eInBufMode;
    if (iVar5 == VENC_INPUT_NORMAL)
    {
        bVar2 = *(u8 *)&pstJpeRegParams->stJpeTable.uReg11 & 0xfc;
    }
    else if (iVar5 == VENC_INPUT_RING)
    {
        bVar2 = (*(u8 *)&pstJpeRegParams->stJpeTable.uReg11 & 0xfc) | 2;
    }
    else
    {
        if (iVar5 != VENC_INPUT_IMI)
            goto LAB_600328d4;
        bVar2 = (*(u8 *)&pstJpeRegParams->stJpeTable.uReg11 & 0xfc) | 3;
    }
    *(u8 *)&pstJpeRegParams->stJpeTable.uReg11 = bVar2;
LAB_600328d4:
    iVar5 = pstEncTask->stInputInfo.eInBufMode;
    if ((iVar5 == VENC_INPUT_IMI) || (iVar5 == VENC_INPUT_RING))
    {
        pstJpeRegParams->stJpeTable.uReg12.nReg12 = uVar10;
        pstJpeRegParams->stJpeTable.uReg13.nReg13 = uVar9;
        if (uVar16 < 2)
        {
            pstJpeRegParams->stJpeTable.uReg14.nReg14 = (u16)(uVar6 >> 4);
            pstJpeRegParams->stJpeTable.uReg15.nReg15 = uVar14 >> 4 | (u16)(iVar19 << 0xc);
        }
        iVar5 = pstEncTask->stInputInfo.eInBufMode;
        if (iVar5 == VENC_INPUT_IMI)
        {
            uVar6 = ((u32)(0x10) / (u32)(uVar18));
            uVar9 = (short)uVar6 - 1;
            sVar3 = 0;
        }
        else if (iVar5 == VENC_INPUT_RING)
        {
            uVar6 = ((u32)((u32)pstEncTask->stInputInfo.u16RingBufHeight) / (u32)(uVar18));
            uVar9 = (short)uVar6 - 1;
            uVar6 = ((u32)((u32)pstEncTask->stInputInfo.u16RingBufStartline) / (u32)(uVar18));
            sVar3 = (short)uVar6;
        }
        else
        {
            uVar9 = 0;
            sVar3 = 0;
        }
        pstJpeRegParams->stJpeTable.uReg16.nReg16 = (pstJpeRegParams->stJpeTable.uReg16.nReg16 & 0xe000) | ((uVar9 - sVar3) & 0x1fff);
        pstJpeRegParams->stJpeTable.uReg17.nReg17 = (pstJpeRegParams->stJpeTable.uReg17.nReg17 & 0xe000) | (uVar9 & 0x1fff);
        *(u8 *)&pstJpeRegParams->stJpeTable.uReg00 = (*(u8 *)&pstJpeRegParams->stJpeTable.uReg00 & 0xf) | (u8)((pstEncTask->stInputInfo.u32FrameIdx & 0xf) << 4);
    }
    *(u8 *)&pstJpeRegParams->stJpeTable.uReg50 = (*(u8 *)&pstJpeRegParams->stJpeTable.uReg50 & 0xfc) | 1;
    pstJpeRegParams->stJpeTable.uReg51.nReg51 = (u16)(uVar17 >> 4);
    pstJpeRegParams->stJpeTable.uReg52.nReg52 = (u16)(uVar17 >> 0x14) | (u16)(iVar11 << 0xc);
    uVar18 = uVar17 - 1;
    pstJpeRegParams->stJpeTable.uReg53.nReg53 = (u16)((uVar18 + pstEncTask->stOutputBuffer.uBufSize) >> 4);
    uVar6 = pstEncTask->stOutputBuffer.uBufSize;
    pstJpeRegParams->stJpeTable.uReg54.nReg54 = (u16)((uVar18 + uVar6) >> 0x14) | ((short)iVar11 + -1 + (u16)(uVar17 != 0) + (u16)((u32)(uVar18) + (u32)(uVar6) < (u32)(uVar18))) * 0x1000;
    *(u8 *)&pstJpeRegParams->stJpeTable.uReg60 = *(u8 *)&pstJpeRegParams->stJpeTable.uReg60 | 1;
    pstJpeRegParams->stJpeTable.uReg61.nReg61 = (u16)((u32)pstEncTask->stDumpRegBuf.uMiuAddr >> 4);
    pstJpeRegParams->stJpeTable.uReg62.nReg62 = (u16)((u32)(int)pstEncTask->stDumpRegBuf.uMiuAddr >> 0x14) | (u16)(*(int *)((int)&pstEncTask->stDumpRegBuf.uMiuAddr + 4) << 0xc);
    *(u8 *)&pstJpeRegParams->stJpeTable.uReg40 = *(u8 *)&pstJpeRegParams->stJpeTable.uReg40 | 1;
    pstJpeRegParams->stJpeTable.uReg41.nReg41 = (u16)((u32)pstEncTask->stQTableBuf.uMiuAddr >> 4) ;
    pstJpeRegParams->stJpeTable.uReg42.nReg42 = (u16)((u32)(int)pstEncTask->stQTableBuf.uMiuAddr >> 0x14) | (u16)(*(int *)((int)&pstEncTask->stQTableBuf.uMiuAddr + 4) << 0xc);
    *(u8 *)&pstJpeRegParams->stJpeTable.uReg0e = (*(u8 *)&pstJpeRegParams->stJpeTable.uReg0e & 0xf0) | (-(s8)pstParams->stJpeResolutionParams.u32CropW & 0xfU);
    uVar6 = pstParams->stJpeResolutionParams.u32CropH;
    if (uVar16 < 2)
    {
        uVar6 = -uVar6;
    }
    else
    {
        uVar6 = uVar6 & 0xff;
        uVar6 = ((uVar6 + 7) & 0xfffffff8) - uVar6;
    }
    pstJpeRegParams->stJpeTable.uReg0e.nReg0e = (pstJpeRegParams->stJpeTable.uReg0e.nReg0e & 0xfe0f) | (u16)((uVar6 & 0xf) << 4);
    pstJpeRegParams->stJpeTable.uReg48.tReg48.reg_sw_ctx_id = (u8)pstEncTask->s32CtxId;
    *(u8 *)((int)&pstJpeRegParams->stJpeTable.uReg48 + 1) = (*(u8 *)((int)&pstJpeRegParams->stJpeTable.uReg48 + 1) & 0xfc) | ((u8)pstEncTask->u32TaskIdx & 3);
    pstJpeRegParams->stJpeTable.uReg4a.tReg4a.reg_sw_frame_num = (u8)(int)pstEncTask->u64FrmNum;
    bVar2 = *(u8 *)&pstJpeRegParams->stJpeTable.uReg1c;
    if (pstEncTask->u8OneEsRingEnable == 0)
    {
        *(u8 *)&pstJpeRegParams->stJpeTable.uReg1c = bVar2 & 0xfe;
        bVar2 = *(u8 *)((int)&pstJpeRegParams->stJpeTable.uReg49 + 1);
        *(u8 *)&pstJpeRegParams->stJpeTable.uReg5a = *(u8 *)&pstJpeRegParams->stJpeTable.uReg5a & 0xfe;
        *(u8 *)((int)&pstJpeRegParams->stJpeTable.uReg49 + 1) = bVar2 & 0x7f;
        uVar10 = (pstJpeRegParams->stJpeTable.uReg49.nReg49 & 0x8000) | ((u16)pstEncTask->u32HeaderLen & 0x7fff);
    }
    else
    {
        *(u8 *)&pstJpeRegParams->stJpeTable.uReg5a = (*(u8 *)&pstJpeRegParams->stJpeTable.uReg5a & 0xc) | 0x21;
        uVar6 = (u32)pstJpeRegParams->u64OneEsRingEntryMiuAddr;
        pstJpeRegParams->stJpeTable.uReg5c.nReg5c = (u16)(uVar6 >> 0x14) | (u16)(*(int *)((int)&pstJpeRegParams->u64OneEsRingEntryMiuAddr + 4) << 0xc);
        uVar8 = pstJpeRegParams->u32MagicNum;
        pstJpeRegParams->stJpeTable.uReg5b.nReg5b = (u16)(uVar6 >> 4);
        pstJpeRegParams->stJpeTable.uReg5d.nReg5d = (u16)uVar8;
        pstJpeRegParams->stJpeTable.uReg5e.nReg5e = (u16)(uVar8 >> 0x10);
        if (pstEncTask->u32HeaderLen < 0x10)
        {
            *(u8 *)&pstJpeRegParams->stJpeTable.uReg1c = bVar2 & 0xfe;
        }
        else
        {
            *(u8 *)&pstJpeRegParams->stJpeTable.uReg1c = bVar2 | 1;
            *(u8 *)((int)&pstJpeRegParams->stJpeTable.uReg1c + 1) = (*(u8 *)((int)&pstJpeRegParams->stJpeTable.uReg1c + 1) & 0x80) | (((s8)(pstEncTask->u32HeaderLen >> 4) - 1U) & 0x7f);
            pstJpeRegParams->stJpeTable.uReg1d.nReg1d = (u16)((u32)pstEncTask->stJpeHeaderBuffer.uMiuAddr >> 4);
            pstJpeRegParams->stJpeTable.uReg1e.nReg1e = (u16)((u32)(int)pstEncTask->stJpeHeaderBuffer.uMiuAddr >> 0x14) | (u16)(*(int *)((int)&pstEncTask->stJpeHeaderBuffer.uMiuAddr + 4) << 0xc);
        }
        uVar10 = 0;
    }
    pstJpeRegParams->stJpeTable.uReg49.nReg49 = uVar10;
    uVar9 = pstJpeRegParams->stJpeTable.uReg00.nReg00;
    *(u8 *)&pstJpeRegParams->stJpeTable.uReg45 = (*(u8 *)&pstJpeRegParams->stJpeTable.uReg45 & 0xfe) | (pstJpeRegParams->u8JpeHwCycleEnable == 1);
    pstJpeRegParams->stJpeTable.uReg00.nReg00 = (uVar9 & 0xfdfc) | 3;
    if (uVar16 < 2)
    {
        if (EVar15 == JPE_RAW_NV12)
        {
            uVar14 = 0x100;
        }
        else
            uVar14 = 0x108;
    }
    else if (EVar15 == JPE_RAW_YUYV)
    {
        uVar14 = 4;
    }
    else
        uVar14 = 0xc;
    pstJpeRegParams->stJpeTable.uReg00.nReg00 = (uVar9 & 0xfcf0) | 3 | uVar14;
    return 0;
}

void _HalJpeOpsDumpReg(ST_JpeDumpRegister *pstDumpReg) {}

u64 HalJpeOpsGetDumpRegValue(ST_JpeDumpRegister *pstDumpReg, E_DUMP_REG_COMMAND cmd)
{
    u64 u64Value = 0;

    if (pstDumpReg == NULL)
    {
        VenLogE("dump reg addr or ret value is NULL");
        return 0;
    }
    switch (cmd)
    {
        case E_DUMP_REG_COMMAND_IRQ_TYPE:
            u64Value = pstDumpReg->u32DumpReg1.stReg.u32JpeRegIrqType;
            break;
        case E_DUMP_REG_COMMAND_TOTALSIZE:
            u64Value = pstDumpReg->u32DumpReg2.stReg.u32FrameTotalSize;
            break;
        case E_DUMP_REG_COMMAND_OUTPUT_START_ADDR:
            u64Value = pstDumpReg->u32DumpReg1.stReg.u32OutBufStartAddr;
            break;
        case E_DUMP_REG_COMMAND_OUTPUT_END_ADDR:
            u64Value = pstDumpReg->u32DumpReg1.stReg.u32OutBufEndAddr;
            break;
        default:
            VenLogE("Jpe ops GetDumpRegValue error type:%d!!!\n", cmd);
            break;
    }
    return u64Value;
}
