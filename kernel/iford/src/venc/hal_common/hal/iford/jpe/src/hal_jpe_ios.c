#include "../inc/hal_jpe_ios.h"
#include "../../../common/inc/hal_vcodec_common.h"
#include "cam_os_wrapper.h"

#define JPE_IOS_CMDQ_WRITE(base, reg, value, cmdq, cnt)                             \
    do                                                                              \
    {                                                                               \
        if (cmdq)                                                                   \
        {                                                                           \
            (cmdq)[(*(cnt))++] = ((u64)(value) << 32) | ((((u32)(base) + ((reg) << 2)) & 0xffffff) >> 1); \
        }                                                                           \
        else                                                                        \
        {                                                                           \
            JPE_IOS_WRITE(base, reg, value);                                        \
        }                                                                           \
    } while (0)

void HalJpeIosRelease(void *pstJpeIos)
{
    if (pstJpeIos)
    {
        VEN_MEM_FREE(pstJpeIos, 27);
    }
    else
    {
        VenLogE("release ios , ios is NULL \n");
    }
}

JpeIos_t *HalJpeIosAcquire(void)
{
    JpeIos_t *p0;

    p0 = CamOsMemCalloc(1,0xc0);
    if (p0 == NULL)
    {
        CamOsPrintf("[%s:%u] MemAlloc ERR\n","HalJpeIosAcquire",0x22);
    }
    else
    {
        g_s32VenMemAllcReleaseCnt = g_s32VenMemAllcReleaseCnt + 1;
        CamOsMemset(p0,0,0xc0);
    }
    return p0;
}

void _HalJpeIosClearIrq(JpeIos_t *pstJpeIos, E_JPE_HAL_IRQ eMask)
{
    u64             u64BaseAddr = pstJpeIos->u64BaseAddr;
    ST_JpeRegTable *pstJpeTable = &pstJpeIos->stJpeTable;

    pstJpeTable->uReg21.tReg21.reg_jpe_g_irq_clr = eMask;
    JPE_IOS_WRITE(u64BaseAddr, 0x21, pstJpeTable->uReg21.nReg21);
    pstJpeTable->uReg21.nReg21 = JPE_IOS_READ(u64BaseAddr, 0x21);
}

static void _HalJpeIosResetHwInternal(JpeIos_t *pstJpeIos, u64 *pu64CmdqBuf, u32 *pu32Cnt)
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
    u16 uVar1;

    __typeof__(((ST_JpeRegTable *)0)->uReg00) *paVar2;
    u32 uVar3;
    paVar2 = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) **)&pstJpeIos->u64BaseAddr;
    pstJpeRegParams->stJpeTable.uReg2b.tReg2b.reg_jpe_g_cmq_irq_force = 0;
    *(u8 *)&pstJpeRegParams->stJpeTable.uReg29 = (*(u8 *)&pstJpeRegParams->stJpeTable.uReg29 & 0xc0) | 0x1f;
    *(u8 *)&pstJpeRegParams->stJpeTable.uReg21 = (*(u8 *)&pstJpeRegParams->stJpeTable.uReg21 & 0xc0) | 0x1f;
    if (pCmdqBuf == NULL)
    {
        paVar2[0x56] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg2b;
        paVar2[0x42] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg21;
        paVar2[0x52] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg29;
    }
    else
    {
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg2b.nReg2b;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0x56) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg21.nReg21;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0x42) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg29.nReg29;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0x52) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
    }
    _HalJpeIosResetHwInternal(pstJpeIos,pCmdqBuf,pu32Cnt);
    if (pCmdqBuf == NULL)
    {
        paVar2[2] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg01;
        paVar2[4] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg02;
        paVar2[6] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg03;
        paVar2[0x10] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg08;
        paVar2[0x12] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg09;
        paVar2[0x14] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg0a;
        paVar2[0x16] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg0b;
        paVar2[0x18] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg0c;
        paVar2[0x1a] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg0d;
        paVar2[0x1c] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg0e;
        paVar2[0x1e] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg0f;
        paVar2[0x22] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg11;
        paVar2[0x24] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg12;
        paVar2[0x26] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg13;
        paVar2[0x28] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg14;
        paVar2[0x2a] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg15;
        paVar2[0x2c] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg16;
        paVar2[0x2e] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg17;
        paVar2[0x34] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg1a;
        paVar2[0x36] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg1b;
        paVar2[0x38] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg1c;
        paVar2[0x3a] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg1d;
        paVar2[0x3c] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg1e;
        paVar2[0xb4] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg5a;
        paVar2[0xb6] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg5b;
        paVar2[0xb8] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg5c;
        paVar2[0xba] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg5d;
        paVar2[0xbc] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg5e;
        paVar2[0x40] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg20;
        paVar2[0x50] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg28;
        paVar2[0x80] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg40;
        paVar2[0x82] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg41;
        paVar2[0x84] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg42;
        paVar2[0x8a] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg45;
        paVar2[0x90] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg48;
        paVar2[0x92] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg49;
        paVar2[0x94] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg4a;
        paVar2[0xa0] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg50;
        paVar2[0xa2] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg51;
        paVar2[0xa4] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg52;
        paVar2[0xa6] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg53;
        paVar2[0xa8] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg54;
        paVar2[0xaa] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg55;
        paVar2[0xac] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg56;
        paVar2[0xae] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg57;
        paVar2[0xb0] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg58;
        paVar2[0xb2] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg59;
        paVar2[0xc0] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg60;
        paVar2[0xc2] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg61;
        paVar2[0xc4] = *(__typeof__(((ST_JpeRegTable *)0)->uReg00) *)&pstJpeRegParams->stJpeTable.uReg62;
        *paVar2 = pstJpeRegParams->stJpeTable.uReg00;
    }
    else
    {
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg01.nReg01;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 2) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg02.nReg02;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 4) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg03.nReg03;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 6) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg08.nReg08;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0x10) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg09.nReg09;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0x12) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg0a.nReg0a;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0x14) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar1 = pstJpeRegParams->stJpeTable.uReg0b.nReg0b;
        uVar3 = *pu32Cnt;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0x16) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg0c.nReg0c;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0x18) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg0d.nReg0d;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0x1a) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg0e.nReg0e;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0x1c) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg0f.nReg0f;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0x1e) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg11.nReg11;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0x22) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg12.nReg12;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0x24) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg13.nReg13;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0x26) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg14.nReg14;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0x28) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg15.nReg15;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0x2a) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg16.nReg16;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0x2c) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg17.nReg17;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0x2e) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg1a.nReg1a;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0x34) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg1b.nReg1b;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0x36) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg1c.nReg1c;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0x38) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg1d.nReg1d;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0x3a) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg1e.nReg1e;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0x3c) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg5a.nReg5a;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0xb4) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg5b.nReg5b;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0xb6) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg5c.nReg5c;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0xb8) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg5d.nReg5d;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0xba) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg5e.nReg5e;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0xbc) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg20.nReg20;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0x40) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg28.nReg28;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0x50) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg40.nReg40;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0x80) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg41.nReg41;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0x82) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg42.nReg42;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0x84) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg45.nReg45;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0x8a) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg48.nReg48;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0x90) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg49.nReg49;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0x92) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg4a.nReg4a;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0x94) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg50.nReg50;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0xa0) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg51.nReg51;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0xa2) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg52.nReg52;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0xa4) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg53.nReg53;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0xa6) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg54.nReg54;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0xa8) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg55.nReg55;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0xaa) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg56.nReg56;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0xac) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg57.nReg57;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0xae) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg58.nReg58;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0xb0) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg59.nReg59;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0xb2) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg60.nReg60;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0xc0) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg61.nReg61;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0xc2) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg62.nReg62;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)(paVar2 + 0xc4) & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
        uVar3 = *pu32Cnt;
        uVar1 = pstJpeRegParams->stJpeTable.uReg00.nReg00;
        *pu32Cnt = uVar3 + 1;
        *(u32 *)(pCmdqBuf + uVar3) = ((u32)paVar2 & 0xffffff) >> 1;
        *(u32 *)((int)pCmdqBuf + uVar3 * 8 + 4) = (u32)uVar1;
    }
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

u32 HalJpeIosDebugReadReg(u64 u64BaseAddr, u32 u32Offset)
{
    return JPE_IOS_READ(u64BaseAddr, u32Offset);
}

void HalJpeIosDebugDump(u64 u64BaseAddr)
{
    u32 uVar1;
    u32 uVar2;

    uVar1 = HalJpeIosDebugReadReg(u64BaseAddr,0);
    uVar2 = HalJpeIosDebugReadReg(u64BaseAddr,0x75);
    VenLogKmsg("jpe frmidx = %x, scl2jpe index 0x%x(scl send to jpe)\n",(uVar1 & 0xff) >> 4, (uVar2 & 0xffff) >> 0xc);
    VenLogKmsg(">>mcu (unit 16x8):\n");
    uVar1 = HalJpeIosDebugReadReg(u64BaseAddr,0x70);
    uVar2 = HalJpeIosDebugReadReg(u64BaseAddr,0x71);
    VenLogKmsg("real time  : hmcu 0x%x vmcu 0x%x (record mcu real time)\n",uVar1 & 0x7ff,uVar2 & 0x7ff );
    uVar1 = HalJpeIosDebugReadReg(u64BaseAddr,0x72);
    uVar2 = HalJpeIosDebugReadReg(u64BaseAddr,0x73);
    VenLogKmsg("frame done : hmcu 0x%x vmcu 0x%x (record mcu when frame done)\n",uVar1,uVar2);
    VenLogKmsg(">>row cnt(ring/imi line cnt):\n");
    uVar1 = HalJpeIosDebugReadReg(u64BaseAddr,0x76);
    uVar2 = HalJpeIosDebugReadReg(u64BaseAddr,0x77);
    VenLogKmsg("real time       : row cnt jpe2scl 0x%x, scl2jpe 0x%x (record row cnt real time)\n", uVar1,uVar2);
    uVar1 = HalJpeIosDebugReadReg(u64BaseAddr,0x78);
    uVar2 = HalJpeIosDebugReadReg(u64BaseAddr,0x79);
    VenLogKmsg("interrupt latch : row cnt jpe2scl 0x%x, scl2jpe 0x%x (record row cnt when interrupt)\n" ,uVar1,uVar2);
    uVar1 = HalJpeIosDebugReadReg(u64BaseAddr,0x7a);
    uVar2 = HalJpeIosDebugReadReg(u64BaseAddr,0x7b);
    VenLogKmsg("trigger latch   : row cnt jpe2scl 0x%x, scl2jpe 0x%x (record row cnt when trigger jpe)\n" ,uVar1,uVar2);
}

static void HalJpeGetOutputSize(u64 u64BaseAddr, u32 *pu32EncSize, u32 u32HeaderLen)
{
    *pu32EncSize = (u32)*(u16 *)((int)u64BaseAddr + 0x19c) + (u32)*(u16 *)((int)u64BaseAddr + 0x1a0) * 0x10000 + u32HeaderLen;
}

s32 HalJpeIosIsr(JpeIos_t *pstJpeIos, u32 *pu32CtxId, codec_status_e *pIsrStatus, u64 *pu64InAddr, u64 *pu64OutputAddr, u32 *pu32EncSize)
{
    u64 *puVar1;
    u16 uVar2;
    u64 u64BaseAddr;
    u64 u64BaseAddr_00;
    char *pcVar3;
    u32 uVar4;
    u32 uVar5;
    u32 uVar6;
    u32 uVar7;
    codec_status_e cVar8;
    u32 uVar9;
    int iVar10;

    puVar1 = &pstJpeIos->u64BaseAddr;
    iVar10 = (int)*puVar1;
    u64BaseAddr_00 = *puVar1;
    u64BaseAddr = *puVar1;
    uVar7 = (u32)*(u16 *)(iVar10 + 0x88);
    if ((*(u16 *)(iVar10 + 0x88) & 0x3f) == 0)
    {
        if (pIsrStatus != NULL)
            *pIsrStatus = CODEC_STATE_DONE;
        pcVar3 = "isr out for cmdq\n";
    LAB_6003383a:
        VenLogE(pcVar3);
        return 0;
    }
    if ((int)(uVar7 << 0x1f) < 0)
    {
        *(u16 *)(iVar10 + 0x8c) = 0;
        _HalJpeIosClearIrq(pstJpeIos,JPE_HAL_IRQ_FRAME_DONE);
        if (pIsrStatus == NULL)
            return 0;
        *pIsrStatus = CODEC_STATE_DONE;
        return 0;
    }
    if ((int)(uVar7 << 0x1e) < 0)
    {
        _HalJpeIosClearIrq(pstJpeIos,JPE_HAL_IRQ_BSPOBUF_FULL);
        if (pIsrStatus == NULL)
            goto LAB_6003386c;
        cVar8 = CODEC_STATE_BSBUF_EMPTY;
    }
    else
    {
        if (-1 < (int)(uVar7 << 0x1d))
        {
            if ((int)(uVar7 << 0x1c) < 0)
            {
                _HalJpeIosClearIrq(pstJpeIos,JPE_HAL_IRQ_TXIP_TIMEOUT);
                if (pIsrStatus != NULL)
                    *pIsrStatus = CODEC_STATE_HW_TIMEOUT;
                if (pu32CtxId != NULL)
                {
                    uVar4 = HalJpeIosGetCurrCtxId(pstJpeIos);
                    *pu32CtxId = uVar4;
                }
                pcVar3 = "JPE Isr Timeout\n";
            }
            else
            {
                if (-1 < (int)(uVar7 << 0x1b))
                {
                    if (-1 < (int)(uVar7 << 0x1a))
                        return 0;
                    _HalJpeIosClearIrq(pstJpeIos,JPE_HAL_IRQ_ENTRY_ERROR);
                    if (pIsrStatus != NULL)
                        *pIsrStatus = CODEC_STATE_OTHERS;
                    if (pu32CtxId != NULL)
                    {
                        uVar4 = HalJpeIosGetCurrCtxId(pstJpeIos);
                        *pu32CtxId = uVar4;
                    }
                    pcVar3 = "Isr Entry Table Error!!!\n";
                    goto LAB_6003383a;
                }
                _HalJpeIosClearIrq(pstJpeIos,JPE_HAL_IRQ_IMI_OVERFLOW);
                if (pIsrStatus != NULL)
                    *pIsrStatus = CODEC_STATE_RING_FULL;
                if (pu32CtxId != NULL)
                {
                    uVar4 = HalJpeIosGetCurrCtxId(pstJpeIos);
                    *pu32CtxId = uVar4;
                }
                pcVar3 = "JPE Isr Oflow\n";
            }
            VenLogKmsg(pcVar3);
            HalJpeIosDebugDump(u64BaseAddr_00);
            return 0;
        }
        _HalJpeIosClearIrq(pstJpeIos,JPE_HAL_IRQ_BSPOBUF_RST);
        if (pIsrStatus == NULL)
            goto LAB_6003386c;
        cVar8 = CODEC_STATE_SLICE_DONE;
    }
    *pIsrStatus = cVar8;
LAB_6003386c:
    if (pu32CtxId != NULL)
    {
        uVar4 = HalJpeIosGetCurrCtxId(pstJpeIos);
        *pu32CtxId = uVar4;
    }
    if (pu64InAddr != NULL)
    {
        uVar2 = *(u16 *)(iVar10 + 0x20);
        uVar7 = (u32)*(u16 *)(iVar10 + 0x24) * 0x10000;
        uVar9 = uVar7 + uVar2;
        *(u32 *)pu64InAddr = uVar9 * 0x10;
        *(u32 *)((int)pu64InAddr + 4) = (u32)((u32)(uVar7) + (u32)((u32)uVar2) < (u32)(uVar7)) * 0x10 | uVar9 >> 0x1c;
    }
    uVar2 = *(u16 *)(iVar10 + 0x124);
    uVar7 = (u32)uVar2;
    if ((int)((u32)uVar2 << 0x10) < 0)
    {
        uVar7 = 0;
    }
    else
        *(u16 *)(iVar10 + 0x124) = uVar2 | 0x8000;
    if (pu64OutputAddr != NULL)
    {
        uVar2 = *(u16 *)(iVar10 + 0x18c);
        uVar5 = (u32)*(u16 *)(iVar10 + 400) * 0x10000;
        uVar9 = uVar5 + uVar2;
        uVar6 = uVar9 * 0x10;
        *(u32 *)pu64OutputAddr = uVar6 - uVar7;
        *(u32 *)((int)pu64OutputAddr + 4) = ((u32)((u32)(uVar5) + (u32)((u32)uVar2) < (u32)(uVar5)) * 0x10 | uVar9 >> 0x1c) - (u32)(uVar6 < uVar7);
    }
    if (pu32EncSize != NULL)
        HalJpeGetOutputSize(u64BaseAddr,pu32EncSize,uVar7);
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
    u16 *puVar1;
    u16 uVar2;

    puVar1 = *(u16 **)&pstJpeIos->u64BaseAddr;
    if (puVar1[0x22] != 0)
    {
        uVar2 = (*puVar1 & 0xff0e) | 0xf0;
        pstJpeIos->stJpeTable.uReg00.nReg00 = uVar2;
        *puVar1 = uVar2;
    }
}

void HalJpeIosForceCmdqIrq(JpeIos_t *pstJpeIos, u32 u32IrqType)
{
    ST_JpeRegTable *pstJpeTable = &pstJpeIos->stJpeTable;

    pstJpeTable->uReg2b.tReg2b.reg_jpe_g_cmq_irq_force = u32IrqType;
    JPE_IOS_WRITE(pstJpeIos->u64BaseAddr, 0x2b, pstJpeTable->uReg2b.nReg2b);
}
