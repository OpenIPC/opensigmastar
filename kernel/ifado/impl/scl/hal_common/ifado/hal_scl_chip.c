#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_scl_datatype.h"
#include "../../../../interface/include/internal/kernel/mi_common_internal.h"
#include "../../../../interface/include/internal/kernel/mi_print.h"
#include "../../../../interface/include/sys/mi_sys_internal.h"
#include "../../../sys/hal_common/mhal_cmdq.h"
#include "../../mi_scl_impl_datatype.h"
#include "../../mi_scl_local.h"
#include "hal_scl_chip.h"
#include "hal_scl_dip.h"
#include "hal_scl_irq.h"
#include "hal_scl_platform.h"
#include "hal_scl_utility.h"

#define W2B(reg, val, msk, ctx, md) HAL_SCL_UTILITY_W2BMsk(reg, val, msk, ctx, md)

#define MD_INQ  E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF
#define MD_CMDQ E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF
#define MD_RIU  E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU

#define BY_PORT(port, p0, p1) (((port) == E_MHAL_SCL_OUTPUT_PORT0) ? (p0) : ((port) == E_MHAL_SCL_OUTPUT_PORT1) ? (p1) : 0)

#define HVSP_TBL_ENTRY_NUM  64
#define HVSP_TBL_ENTRY_SIZE 5
#define HVSP_TBL_LOADED     0x2
#define HVSP_RATIO_1X       0x100000
#define HVSP_RATIO_2X       0x200000

#define REG_HVSP0(ofs) (0x121000 + (ofs))
#define REG_HVSP1(ofs) (0x121100 + (ofs))

#define SCL_RESET_RETRY     22
#define SCL_CMDQ_IDLE_RETRY 50

MI_U8 g_s8Sram3[HVSP_TBL_ENTRY_NUM][HVSP_TBL_ENTRY_SIZE] = {
    {0x45, 0xB2, 0x50, 0x84, 0x0E},
    {0x45, 0xB2, 0x50, 0x84, 0x0E},
    {0x44, 0xB2, 0x60, 0x84, 0x0E},
    {0x44, 0xB2, 0x50, 0x04, 0x0F},
    {0x44, 0xB2, 0x50, 0x04, 0x0F},
    {0x43, 0xB0, 0x70, 0x04, 0x0F},
    {0x43, 0xB0, 0x70, 0x04, 0x0F},
    {0x43, 0xB0, 0x60, 0x84, 0x0F},
    {0x42, 0xB0, 0x70, 0x84, 0x0F},
    {0x42, 0xB0, 0x70, 0x84, 0x0F},
    {0x42, 0xB0, 0x70, 0x84, 0x0F},
    {0x41, 0xB0, 0x70, 0x04, 0x10},
    {0x41, 0xB0, 0x70, 0x04, 0x10},
    {0x41, 0xB0, 0x70, 0x04, 0x10},
    {0x40, 0xAE, 0x80, 0x84, 0x10},
    {0x40, 0xAE, 0x80, 0x84, 0x10},
    {0x3F, 0xAE, 0x90, 0x84, 0x10},
    {0x3F, 0xAE, 0x90, 0x84, 0x10},
    {0x3F, 0xAE, 0x80, 0x04, 0x11},
    {0x3E, 0xAE, 0x90, 0x04, 0x11},
    {0x3E, 0xAE, 0x90, 0x04, 0x11},
    {0x3E, 0xAE, 0x80, 0x84, 0x11},
    {0x3D, 0xAC, 0xA0, 0x84, 0x11},
    {0x3D, 0xAC, 0xA0, 0x84, 0x11},
    {0x3D, 0xAC, 0xA0, 0x84, 0x11},
    {0x3C, 0xAC, 0xA0, 0x04, 0x12},
    {0x3C, 0xAC, 0xA0, 0x04, 0x12},
    {0x3C, 0xAC, 0xA0, 0x04, 0x12},
    {0x3B, 0xAC, 0xA0, 0x84, 0x12},
    {0x3B, 0xAC, 0xA0, 0x84, 0x12},
    {0x3B, 0xAA, 0xB0, 0x84, 0x12},
    {0x3A, 0xAA, 0xC0, 0x84, 0x12},
    {0x3A, 0xAA, 0xB0, 0x04, 0x13},
    {0x3A, 0xAA, 0xB0, 0x04, 0x13},
    {0x39, 0xAA, 0xC0, 0x04, 0x13},
    {0x39, 0xAA, 0xB0, 0x84, 0x13},
    {0x39, 0xAA, 0xB0, 0x84, 0x13},
    {0x38, 0xA8, 0xD0, 0x84, 0x13},
    {0x38, 0xA8, 0xD0, 0x84, 0x13},
    {0x38, 0xA8, 0xC0, 0x04, 0x14},
    {0x37, 0xA8, 0xD0, 0x04, 0x14},
    {0x37, 0xA8, 0xD0, 0x04, 0x14},
    {0x37, 0xA8, 0xC0, 0x84, 0x14},
    {0x36, 0xA8, 0xD0, 0x84, 0x14},
    {0x36, 0xA8, 0xD0, 0x84, 0x14},
    {0x36, 0xA6, 0xD0, 0x04, 0x15},
    {0x35, 0xA6, 0xE0, 0x04, 0x15},
    {0x35, 0xA6, 0xE0, 0x04, 0x15},
    {0x35, 0xA6, 0xE0, 0x04, 0x15},
    {0x34, 0xA6, 0xE0, 0x84, 0x15},
    {0x34, 0xA6, 0xE0, 0x84, 0x15},
    {0x34, 0xA6, 0xE0, 0x84, 0x15},
    {0x33, 0xA4, 0xF0, 0x04, 0x16},
    {0x33, 0xA4, 0xF0, 0x04, 0x16},
    {0x33, 0xA4, 0xF0, 0x04, 0x16},
    {0x32, 0xA4, 0xF0, 0x84, 0x16},
    {0x32, 0xA4, 0xF0, 0x84, 0x16},
    {0x32, 0xA4, 0xF0, 0x84, 0x16},
    {0x31, 0xA2, 0x00, 0x05, 0x17},
    {0x31, 0xA2, 0x00, 0x05, 0x17},
    {0x31, 0xA2, 0x00, 0x05, 0x17},
    {0x30, 0xA2, 0x10, 0x05, 0x17},
    {0x30, 0xA2, 0x00, 0x85, 0x17},
    {0x30, 0xA2, 0x00, 0x85, 0x17},
};

static void _HAL_SCL_CHIP_GetHvspTblEn(MHalVpeDmaPort_e enPortId, MI_U32 u32Ratio, MI_BOOL bFixedTblEn, MI_U32 *pu32En)
{
    *pu32En = 0;
    if (bFixedTblEn)
    {
        if ((u32Ratio > HVSP_RATIO_1X && u32Ratio < HVSP_RATIO_2X) || (g_stSclModRes.au32FilterTblState[enPortId] & HVSP_TBL_LOADED))
        {
            *pu32En = 1;
        }
    }
}

static void _HAL_SCL_CHIP_GetGarbResetFlag(MHalVpeDmaPort_e enPortId, MI_U16 *pu16Flag)
{
    *pu16Flag |= BY_PORT(enPortId, 0x40, 0x8);
}

static void _HAL_SCL_CHIP_SetHvspFilterTbl(MI_U16 u16Port, MI_U32 u32Type, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Base = (MI_U32)u16Port << 8;
    MI_U8 *pu8Tbl = NULL;
    MI_U16 u16AddrOfs = (u32Type >= 7) ? 0x40 : 0;
    MI_U16 u16Idx;
    MI_U16 u16Val0;
    MI_U16 u16Val1;
    MI_U16 u16Val2;

    if (g_stSclModRes.au32FilterTblState[u16Port] & HVSP_TBL_LOADED)
    {
        pu8Tbl = (MI_U8 *)g_stSclModRes.apvFilterTbl[u32Type];
    }
    W2B(0x121082 + u32Base, 0x1, 0x1, NULL, enRegMd);
    for (u16Idx = 0; u16Idx < HVSP_TBL_ENTRY_NUM; u16Idx++)
    {
        W2B(0x121084 + u32Base, u16AddrOfs + u16Idx, 0xff, NULL, enRegMd);
        if (g_stSclModRes.au32FilterTblState[u16Port] & HVSP_TBL_LOADED)
        {
            u16Val0 = pu8Tbl[u16Idx * HVSP_TBL_ENTRY_SIZE] | (pu8Tbl[u16Idx * HVSP_TBL_ENTRY_SIZE + 1] << 8);
            u16Val1 = pu8Tbl[u16Idx * HVSP_TBL_ENTRY_SIZE + 2] | (pu8Tbl[u16Idx * HVSP_TBL_ENTRY_SIZE + 3] << 8);
            u16Val2 = pu8Tbl[u16Idx * HVSP_TBL_ENTRY_SIZE + 4];
        }
        else
        {
            u16Val0 = g_s8Sram3[u16Idx][0] | (g_s8Sram3[u16Idx][1] << 8);
            u16Val1 = g_s8Sram3[u16Idx][2] | (g_s8Sram3[u16Idx][3] << 8);
            u16Val2 = g_s8Sram3[u16Idx][4];
        }
        W2B(0x121086 + u32Base, u16Val0, 0xffff, NULL, enRegMd);
        W2B(0x121088 + u32Base, u16Val1, 0xffff, NULL, enRegMd);
        W2B(0x12108a + u32Base, u16Val2, 0xff, NULL, enRegMd);
        W2B(0x121082 + u32Base, 0x100, 0x100, NULL, enRegMd);
    }
    W2B(0x121082 + u32Base, 0, 0x1, NULL, enRegMd);
}

static void _HAL_SCL_CHIP_SetWdmaEn(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;

    switch (enPortId)
    {
    case E_MHAL_SCL_OUTPUT_PORT0:
        u32Reg = 0x121302;
        break;
    case E_MHAL_SCL_OUTPUT_PORT1:
        u32Reg = 0x121308;
        break;
    default:
        return;
    }
    W2B(u32Reg, bEn ? 0x8000 : 0, 0x8000, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetPortClkEn(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U16 u16Msk;

    switch (enPortId)
    {
    case E_MHAL_SCL_OUTPUT_PORT0:
        u16Msk = 0x1;
        break;
    case E_MHAL_SCL_OUTPUT_PORT1:
        u16Msk = 0x100;
        break;
    default:
        return;
    }
    W2B(0x121804, bEn ? 0 : u16Msk, u16Msk, pstCtx, enRegMd);
    if (enPortId == E_MHAL_SCL_OUTPUT_PORT1)
    {
        W2B(0x121804, bEn ? 0 : 0x2, 0x2, pstCtx, enRegMd);
    }
}

static void _HAL_SCL_CHIP_SetDipClkEn(MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    W2B(0x121804, bEn ? 0 : 0x2, 0x2, pstCtx, enRegMd);
    W2B(0x121804, bEn ? 0 : 0x200, 0x200, pstCtx, enRegMd);
    W2B(0x121804, bEn ? 0 : 0x800, 0x800, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetCheckFrmEndSignal(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U16 u16Msk;

    switch (enPortId)
    {
    case E_MHAL_SCL_OUTPUT_PORT0:
        u16Msk = 0x1;
        break;
    case E_MHAL_SCL_OUTPUT_PORT1:
        u16Msk = 0x8;
        break;
    case E_MHAL_SCL_OUTPUT_PORT2:
        u16Msk = 0x40;
        break;
    default:
        return;
    }
    W2B(0x121566, bEn ? u16Msk : 0, u16Msk, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetPatTgEn(const MHalVpeSclPatgenConfig_t *pPtgenCfg, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_BOOL bDynamic = (pPtgenCfg->eType == E_MHAL_SCL_PATGEN_TYPE_DYNAMIC || pPtgenCfg->eType == E_MHAL_SCL_PATGEN_TYPE_DYNAMIC_TIMEGEN);
    MI_BOOL bTimeGen = (pPtgenCfg->eType == E_MHAL_SCL_PATGEN_TYPE_STATIC_TIMEGEN || pPtgenCfg->eType == E_MHAL_SCL_PATGEN_TYPE_DYNAMIC_TIMEGEN ||
                        pPtgenCfg->eType == E_MHAL_SCL_PATGEN_TYPE_TOGGLE_TIMEGEN);

    W2B(0x121880, pPtgenCfg->bEnable ? 0x8003 : 0, 0x8003, pstCtx, enRegMd);
    W2B(0x121880, (bDynamic && pPtgenCfg->bEnable) ? 0x4 : 0, 0x4, pstCtx, enRegMd);
    W2B(0x1218e0, (bTimeGen && pPtgenCfg->bEnable) ? 0x3 : 0, 0x3, pstCtx, enRegMd);
    W2B(0x121888, pPtgenCfg->bEnable ? 0x1 : 0, 0x1, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetSwWGarbReset(MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    W2B(0x10121a, 0x4070, 0x4070, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetMultiRingHwStartClear(MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    W2B(0x121370, 0, 0x2, pstCtx, MD_CMDQ);
    W2B(0x121804, 0x80, 0x80, pstCtx, MD_CMDQ);
    W2B(0x121804, 0, 0x80, pstCtx, MD_CMDQ);
}

static void _HAL_SCL_CHIP_Calc2LVScalingdownCfg(MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_SCL_IMPL_PipeRes_t *pstPipe = &pstCtx->astHalPipeRes[E_MHAL_SCL_OUTPUT_PORT2];
    MI_SCL_IMPL_2LVScalingCfg_t *pstCfg = &pstPipe->st2LVCfg;

    pstCfg->u16SecondOutW = pstPipe->stAttr.stSize.u16Width;
    pstCfg->u16SecondOutH = pstPipe->stAttr.stSize.u16Height;
    pstCfg->u16FirstInW = pstPipe->stAttr.stPreCrop.u16Width;
    pstCfg->u16FirstInH = pstPipe->stAttr.stPreCrop.u16Height;
    if (pstCfg->u16SecondOutW < pstCfg->u16FirstInW && pstCfg->u16SecondOutW <= (pstCfg->u16FirstInW >> 3) * 2)
    {
        pstCfg->u16FirstOutW = (pstCfg->u16FirstInW >> 3) * 2;
    }
    else
    {
        pstCfg->u16FirstOutW = pstCfg->u16FirstInW;
    }
    if (pstCfg->u16SecondOutH < pstCfg->u16FirstInH && pstCfg->u16SecondOutH <= (pstCfg->u16FirstInH >> 3) * 2)
    {
        pstCfg->u16FirstOutH = (pstCfg->u16FirstInH >> 3) * 2;
    }
    else
    {
        pstCfg->u16FirstOutH = pstCfg->u16FirstInH;
    }
    pstCfg->bFirstHEn = (pstCfg->u16FirstInW != pstCfg->u16FirstOutW);
    pstCfg->bFirstVEn = (pstCfg->u16FirstInH != pstCfg->u16FirstOutH);
    pstCfg->u32FirstHRatio = CamOsMathDivU64((MI_U64)pstCfg->u16FirstInW << 20, pstCfg->u16FirstOutW, NULL);
    pstCfg->u32FirstVRatio = CamOsMathDivU64((MI_U64)pstCfg->u16FirstInH << 20, pstCfg->u16FirstOutH, NULL);
    pstCfg->u16SecondInW = pstCfg->u16FirstOutW;
    pstCfg->u16SecondInH = pstCfg->u16FirstOutH;
    pstCfg->bSecondHEn = (pstCfg->u16SecondInW != pstCfg->u16SecondOutW);
    pstCfg->bSecondVEn = (pstCfg->u16SecondInH != pstCfg->u16SecondOutH);
    pstCfg->u32SecondHRatio = CamOsMathDivU64((MI_U64)pstCfg->u16SecondInW << 20, pstCfg->u16SecondOutW, NULL);
    pstCfg->u32SecondVRatio = CamOsMathDivU64((MI_U64)pstCfg->u16SecondInH << 20, pstCfg->u16SecondOutH, NULL);
}

static MI_BOOL _HAL_SCL_CHIP_AddWaitCmd(MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MHAL_CMDQ_CmdqInterface_t *pstCmdQInf = g_stSclModRes.stDevRes[pstCtx->devId].pstCmdQInf;

    if (pstCmdQInf && pstCmdQInf->MHAL_CMDQ_CmdqAddWaitEventCmd)
    {
        if (pstCmdQInf->MHAL_CMDQ_CmdqAddWaitEventCmd(pstCmdQInf, (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)    ? E_MHAL_CMDQEVE_SC_LV_TRIG0
                                                                  : (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA) ? E_MHAL_CMDQEVE_DIP_TRIG
                                                                                                                                     : 0))
        {
            DBG_ERR(1432, "dev %u chn %u CmdqAddWaitEventCmd Fail!\n", pstCtx->devId, pstCtx->chnId);
            return FALSE;
        }
        return TRUE;
    }
    return HAL_SCL_UTILITY_PollWait(0x12183e, 0x2, 0x2, 1) ? TRUE : FALSE;
}

static void _HAL_SCL_CHIP_SetWdmaCscY2RMatrix(void)
{
    W2B(0x122fa2, 0x1000, 0xffff, NULL, MD_RIU);
    W2B(0x122fa4, 0x8080, 0xffff, NULL, MD_RIU);
    if (!gp_stSclModDbgParams->pstModuleDbgAttr->bLimitRangeEn)
    {
        W2B(0x122fa6, 0x0cc4, 0xffff, NULL, MD_RIU);
        W2B(0x122fa8, 0x0950, 0xffff, NULL, MD_RIU);
        W2B(0x122faa, 0x3ffc, 0xffff, NULL, MD_RIU);
        W2B(0x122fac, 0x397e, 0xffff, NULL, MD_RIU);
        W2B(0x122fae, 0x0950, 0xffff, NULL, MD_RIU);
        W2B(0x122fb0, 0x3cde, 0xffff, NULL, MD_RIU);
        W2B(0x122fb2, 0x3ffe, 0xffff, NULL, MD_RIU);
        W2B(0x122fb4, 0x0950, 0xffff, NULL, MD_RIU);
        W2B(0x122fb6, 0x1024, 0xffff, NULL, MD_RIU);
    }
    else
    {
        W2B(0x122fa6, 0x0707, 0xffff, NULL, MD_RIU);
        W2B(0x122fa8, 0, 0xffff, NULL, MD_RIU);
        W2B(0x122faa, 0, 0xffff, NULL, MD_RIU);
        W2B(0x122fac, 0, 0xffff, NULL, MD_RIU);
        W2B(0x122fae, 0x06de, 0xffff, NULL, MD_RIU);
        W2B(0x122fb0, 0, 0xffff, NULL, MD_RIU);
        W2B(0x122fb2, 0, 0xffff, NULL, MD_RIU);
        W2B(0x122fb4, 0, 0xffff, NULL, MD_RIU);
        W2B(0x122fb6, 0x0707, 0xffff, NULL, MD_RIU);
    }
}

static void _HAL_SCL_CHIP_SetRegFlip(MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModDbgAttr = gp_stSclModDbgParams->pstModuleDbgAttr;
    MHalVpeSclPatgenType_t eType = pstCtx->stHalTopRes.stPatCfg.eType;
    MI_SCL_DEV devId = pstCtx->devId;
    MI_BOOL bTrig = FALSE;

    HAL_SCL_UTILITY_RegFire(pstCtx, MD_INQ);
    if (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)
    {
        W2B(0x1210b0, 0, 0x1, pstCtx, MD_CMDQ);
        W2B((pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_ISP) ? 0x1210b4 : 0,
            g_stSclModRes.astIrqInfo[pstCtx->stHalTopRes.eHalInMode].stIrqSt.u16ProcCnt, 0xffff, pstCtx, MD_CMDQ);
        HAL_SCL_IRQ_CmdqIntMskEn(TRUE, pstCtx->stHalTopRes.eHalInMode, pstCtx, MD_CMDQ);
        HAL_SCL_IRQ_CmdqIrqClear(pstCtx->stHalTopRes.eHalInMode, pstCtx, MD_CMDQ);
        if (pstCtx->pstSclOutBuffConfig->stCfg[0].bEn && pstCtx->astHalPipeRes[0].stAttr.eWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_MULTI_RING &&
            pstModDbgAttr->stDevDbgAttr[devId].u32MultiringPatchID == 1)
        {
            W2B(0x121804, 0x80, 0x80, pstCtx, MD_CMDQ);
            W2B(0x121804, 0, 0x80, pstCtx, MD_CMDQ);
        }
        if (pstCtx->pstSclOutBuffConfig->stCfg[0].bEn)
        {
            W2B(0x11320e, 0, 0x1, pstCtx, MD_CMDQ);
        }
        if ((pstCtx->stHalTopRes.eOutMode & E_MHAL_SCL_OUTPUT_MODE_PORT0) && pstCtx->pstSclOutBuffConfig->stCfg[0].bEn)
        {
            W2B(0x121302, 0x40, 0x40, pstCtx, MD_CMDQ);
            bTrig = TRUE;
            if (gp_stSclModDbgParams->pstModuleDbgAttr->abMringFirst[0] == TRUE &&
                pstCtx->astHalPipeRes[0].stAttr.eWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_MULTI_RING)
            {
                gp_stSclModDbgParams->pstModuleDbgAttr->abMringFirst[0] = FALSE;
                W2B(0x121370, 0x4, 0x4, pstCtx, MD_CMDQ);
            }
        }
        if ((pstCtx->stHalTopRes.eOutMode & E_MHAL_SCL_OUTPUT_MODE_PORT1) && pstCtx->pstSclOutBuffConfig->stCfg[1].bEn)
        {
            W2B(0x121308, 0x40, 0x40, pstCtx, MD_CMDQ);
            bTrig = TRUE;
        }
    }
    if (pstCtx->stHalTopRes.bVdaChange == TRUE || pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
    {
        if (pstCtx->stHalTopRes.bInModeChange == TRUE)
        {
            HAL_SCL_DIP_SetDIPInputSrc(pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_ISP, pstCtx, MD_CMDQ);
            pstCtx->stHalTopRes.bInModeChange = FALSE;
        }
        if (pstCtx->pstSclOutBuffConfig->stCfg[2].bEn)
        {
            HAL_SCL_DIP_SetHWIdleStatus(FALSE, pstCtx, MD_CMDQ);
            if (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
            {
                HAL_SCL_DIP_CmdqIrqMskEn(TRUE, pstCtx, MD_CMDQ);
                HAL_SCL_DIP_CmdqIrqClear(pstCtx, MD_CMDQ);
                HAL_SCL_DIP_RDMATrigger(pstCtx, MD_CMDQ);
            }
            HAL_SCL_DIP_WDMATrigger(pstCtx, MD_CMDQ);
            bTrig = TRUE;
        }
    }
    if (bTrig == TRUE && pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)
    {
        if (pstCtx->stHalTopRes.stPatCfg.eType == E_MHAL_SCL_PATGEN_TYPE_TOGGLE_TIMEGEN)
        {
            W2B(0x121880, pstCtx->stHalTopRes.stPatCfg.stSize.u16Width ? 0x3 : 0x2, 0x3, pstCtx, MD_CMDQ);
            pstCtx->stHalTopRes.stPatCfg.stSize.u16Width = !pstCtx->stHalTopRes.stPatCfg.stSize.u16Width;
        }
        W2B(0x1218e0,
            (pstCtx->stHalTopRes.stPatCfg.bEnable &&
             (eType == E_MHAL_SCL_PATGEN_TYPE_STATIC_TIMEGEN || eType == E_MHAL_SCL_PATGEN_TYPE_DYNAMIC_TIMEGEN || eType == E_MHAL_SCL_PATGEN_TYPE_TOGGLE_TIMEGEN))
                ? 0
                : 0x4,
            0x4, pstCtx, MD_CMDQ);
    }
    HAL_SCL_UTILITY_RegFire(pstCtx, MD_CMDQ);
}

static void _HAL_SCL_CHIP_SetHandshakeForce(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U16 u16Msk = BY_PORT(enPortId, 0x1, 0x2);

    W2B(0x122f24, bEn ? u16Msk : 0, u16Msk, pstCtx, MD_INQ);
}

static void _HAL_SCL_CHIP_SetJpeHandshakeCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U16 u16Msk;
    MI_U16 u16Lines;
    MI_U16 u16Skip;
    MI_U16 u16Stride;
    MI_U8 u8Div;
    MI_U32 u32Val;

    if (pstCtx && pstCtx->astHalPipeRes[enPortId].stAttr.eWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI)
    {
        W2B(0x1218c8, 0x80, 0x80, pstCtx, MD_INQ);
        W2B(0x1218c8, enPortId == E_MHAL_SCL_OUTPUT_PORT1, 0x3, pstCtx, MD_INQ);
        W2B(0x1218c8, 0, 0x8, pstCtx, MD_INQ);
        W2B(0x1218cc, (pstCtx->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo.u16FrameIdx & 0xf) << BY_PORT(enPortId, 0, 4), BY_PORT(enPortId, 0xf, 0xf0),
            pstCtx, MD_INQ);
        u16Msk = BY_PORT(enPortId, 0x1, 0x2);
        W2B(0x121570, u16Msk, u16Msk, pstCtx, MD_INQ);
        u16Lines = pstCtx->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo.u16RingBufHeight;
        if (!u16Lines)
        {
            u16Lines = 16;
        }
        if (pstCtx->astHalPipeRes[enPortId].stAttr.eFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
        {
            u8Div = 8;
        }
        else if (pstCtx->astHalPipeRes[enPortId].stAttr.eFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
        {
            u8Div = 4;
        }
        else
        {
            return;
        }
        u16Skip = (pstCtx->astHalPipeRes[enPortId].stLineOffset.u16Val[0] - pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Width) / u8Div;
        u16Stride = pstCtx->astHalPipeRes[enPortId].stLineOffset.u16Val[0] / u8Div;
        u32Val = u16Stride * u16Lines - u16Skip - 1;
        W2B(BY_PORT(enPortId, 0x121580, 0x121588), u32Val & 0xffff, 0xffff, pstCtx, MD_INQ);
        W2B(BY_PORT(enPortId, 0x121582, 0x12158a), (u32Val >> 16) & 0x7ff, 0x7ff, pstCtx, MD_INQ);
        if (pstCtx->astHalPipeRes[enPortId].stAttr.eFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
        {
            u16Stride = pstCtx->astHalPipeRes[enPortId].stLineOffset.u16Val[1] / u8Div;
            u32Val = (u16Lines >> 1) * u16Stride - u16Skip - 1;
            W2B(BY_PORT(enPortId, 0x121584, 0x12158c), u32Val & 0xffff, 0xffff, pstCtx, MD_INQ);
            W2B(BY_PORT(enPortId, 0x121586, 0x12158e), (u32Val >> 16) & 0x7ff, 0x7ff, pstCtx, MD_INQ);
        }
        else if (pstCtx->astHalPipeRes[enPortId].stAttr.eFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
        {
            W2B(BY_PORT(enPortId, 0x121584, 0x12158c), u32Val & 0xffff, 0xffff, pstCtx, MD_INQ);
            W2B(BY_PORT(enPortId, 0x121586, 0x12158e), (u32Val >> 16) & 0x7ff, 0x7ff, pstCtx, MD_INQ);
        }
        else
        {
            DBG_ERR(1163, "pixel format %d scl jpe emi no support \n", pstCtx->astHalPipeRes[enPortId].stAttr.eFormat);
        }
    }
    else
    {
        W2B(0x121570, 0, BY_PORT(enPortId, 0x1, 0x2), pstCtx, MD_INQ);
    }
}

static void _HAL_SCL_CHIP_SetVencHandshakeCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U64 au64Size[4];
    MI_U64 au64EndAddr[4];
    MI_U16 u16Plane;

    if (enPortId != E_MHAL_SCL_OUTPUT_PORT0)
    {
        return;
    }
    if (pstCtx && pstCtx->astHalPipeRes[0].stAttr.eWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_MULTI_RING)
    {
        W2B(0x1218cc, (pstCtx->pstSclOutBuffConfig->stCfg[0].stBufferInfo.u16FrameIdx >> 8) & 0xf, 0xf, pstCtx, MD_INQ);
        W2B(0x12137a, pstCtx->pstSclOutBuffConfig->stCfg[0].stBufferInfo.u16FrameIdx & 0xff, 0xff, pstCtx, MD_INQ);
        W2B(0x12137a, (pstCtx->pstSclOutBuffConfig->stCfg[0].stBufferInfo.u16ChnIdx << 8) & 0xff00, 0xff00, pstCtx, MD_INQ);
        W2B(0x1218ca, 0x80, 0x80, pstCtx, MD_INQ);
        W2B(0x1218ca, 0x4, 0xc, pstCtx, MD_INQ);
        for (u16Plane = 0; u16Plane < pstCtx->astHalPipeRes[0].u16Plane; u16Plane++)
        {
            au64Size[u16Plane] = pstCtx->pstSclOutBuffConfig->stCfg[0].stBufferInfo.u64PhyEndAddr[u16Plane] -
                                 pstCtx->pstSclOutBuffConfig->stCfg[0].stBufferInfo.u64PhyAddr[u16Plane];
            au64EndAddr[u16Plane] = pstCtx->pstSclOutBuffConfig->stCfg[0].stBufferInfo.u64PhyEndAddr[u16Plane] - 1;
        }
        W2B(0x121370, 0x2, 0x2, pstCtx, MD_INQ);
        W2B(0x121388, 0, 0xffff, pstCtx, MD_INQ);
        W2B(0x12138a, 0, 0xff, pstCtx, MD_INQ);
        W2B(0x121398, 0, 0xffff, pstCtx, MD_INQ);
        W2B(0x12139a, 0, 0xff, pstCtx, MD_INQ);
        W2B(0x121384, (au64Size[0] >> 4) & 0xffff, 0xffff, pstCtx, MD_INQ);
        W2B(0x121386, (au64Size[0] >> 20) & 0xffff, 0xff, pstCtx, MD_INQ);
        W2B(0x121394, (au64Size[1] >> 4) & 0xffff, 0xffff, pstCtx, MD_INQ);
        W2B(0x121396, (au64Size[1] >> 20) & 0xffff, 0xff, pstCtx, MD_INQ);
        W2B(0x121380, (au64EndAddr[0] >> 4) & 0xffff, 0xffff, pstCtx, MD_INQ);
        W2B(0x121382, (au64EndAddr[0] >> 20) & 0xffff, 0x7ff, pstCtx, MD_INQ);
        W2B(0x121390, (au64EndAddr[1] >> 4) & 0xffff, 0xffff, pstCtx, MD_INQ);
        W2B(0x121392, (au64EndAddr[1] >> 20) & 0xffff, 0x7ff, pstCtx, MD_INQ);
    }
    else
    {
        W2B(0x121370, 0, 0x2, pstCtx, MD_INQ);
        W2B(0x1218ca, 0, 0xc, pstCtx, MD_INQ);
    }
}

static void _HAL_SCL_CHIP_SetHandshakeCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    if (enPortId == E_MHAL_SCL_INPUT_PORT)
    {
        return;
    }
    _HAL_SCL_CHIP_SetHandshakeForce(enPortId,
                                    pstCtx->astHalPipeRes[enPortId].stAttr.eWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_IMI ||
                                        pstCtx->astHalPipeRes[enPortId].stAttr.eWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI,
                                    pstCtx);
    _HAL_SCL_CHIP_SetVencHandshakeCfg(enPortId, pstCtx);
    _HAL_SCL_CHIP_SetJpeHandshakeCfg(enPortId, pstCtx);
}

#define SET_ADDR(reg, plane)                                                                                       \
    u32Addr = (MI_U32)(pstCtx->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo.u64PhyAddr[plane] >> 3); \
    W2B(reg, u32Addr & 0xffff, 0xffff, pstCtx, MD_INQ);                                                            \
    W2B((reg) + 2, (u32Addr >> 16) & 0xffff, 0xffff, pstCtx, MD_INQ)

static void _HAL_SCL_CHIP_SetBufCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U32 u32RegY = BY_PORT(enPortId, 0x121310, 0x1213a0);
    MI_U32 u32RegC = BY_PORT(enPortId, 0x121320, 0x1213b0);
    MI_U32 u32RegV = BY_PORT(enPortId, 0x122570, 0x122590);
    MI_U32 u32RegYOfs = BY_PORT(enPortId, 0x1215a8, 0x1215b0);
    MI_U32 u32RegCOfs = BY_PORT(enPortId, 0x1215b4, 0x1215bc);
    MI_U16 u16Msk = BY_PORT(enPortId, 0x1, 0x10);
    MI_U32 u32Addr;

    SET_ADDR(u32RegY, 0);
    SET_ADDR(u32RegC, 1);
    SET_ADDR(u32RegV, 2);
    SET_ADDR(u32RegY + 4, 0);
    SET_ADDR(u32RegY + 8, 0);
    SET_ADDR(u32RegY + 12, 0);
    SET_ADDR(u32RegC + 4, 1);
    SET_ADDR(u32RegC + 8, 1);
    SET_ADDR(u32RegC + 12, 1);
    SET_ADDR(u32RegV + 4, 2);
    SET_ADDR(u32RegV + 8, 2);
    SET_ADDR(u32RegV + 12, 2);
    W2B(0x1215a6, pstCtx->astHalPipeRes[enPortId].stLineOffset.bEn ? u16Msk : 0, u16Msk, pstCtx, MD_INQ);
    W2B(u32RegYOfs, pstCtx->astHalPipeRes[enPortId].stLineOffset.u16Val[0], 0xffff, pstCtx, MD_INQ);
    W2B(u32RegCOfs, pstCtx->astHalPipeRes[enPortId].stLineOffset.u16Val[1], 0xffff, pstCtx, MD_INQ);
}

static void _HAL_SCL_CHIP_SetProcessCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    _HAL_SCL_CHIP_SetBufCfg(enPortId, pstCtx);
    _HAL_SCL_CHIP_SetHandshakeCfg(enPortId, pstCtx);
}

static void _HAL_SCL_CHIP_SetSize(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U32 u32Reg = BY_PORT(enPortId, 0x121334, 0x1213c4);
    MI_U16 u16Width = pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Width;
    MI_U16 u16Height = pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Height;

    W2B(u32Reg, u16Width, 0xffff, pstCtx, MD_INQ);
    W2B(u32Reg + 2, u16Height, 0xffff, pstCtx, MD_INQ);
}

static void _HAL_SCL_CHIP_SetWdmaCscLimitRange(MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    W2B(0x122fa2, bEn ? 0x10 : 0, 0x10, pstCtx, MD_INQ);
    W2B(0x122fa2, bEn ? 0x20 : 0, 0x20, pstCtx, MD_INQ);
}

static void _HAL_SCL_CHIP_SetWdmaCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_SYS_PixelFormat_e eFormat = pstCtx->astHalPipeRes[enPortId].stAttr.eFormat;
    MHalVpeWDMAType_e eWdmaType = pstCtx->astHalPipeRes[enPortId].stAttr.eWdmaType;
    MI_BOOL bUvSwap = (eFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || eFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21);
    MI_U32 u32RegEn = BY_PORT(enPortId, 0x121302, 0x121308);
    MI_U32 u32RegFmt = BY_PORT(enPortId, 0x12133c, 0x1213cc);
    MI_U32 u32RegCtl = BY_PORT(enPortId, 0x121330, 0x1213c0);
    MI_U32 u32RegPlane = BY_PORT(enPortId, 0x122540, 0x122548);
    MI_U16 u16Handshake = (eWdmaType == E_MHAL_VPE_WDMA_TYPE_NORMAL || eWdmaType == E_MHAL_VPE_WDMA_TYPE_LOW_LATENCY) ? 0 : 0x20;
    MI_U16 u16Is420 = (eFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 || eFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR) ? 0x8 : 0;
    MI_U16 u16PlaneMd = (eFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420) ? 0
                        : (eFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)     ? 1
                        : (eFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422) ? 2
                        : (eFormat == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR)     ? 4
                                                                              : 0;
    MI_U32 u32RegAlpha = BY_PORT(enPortId, 0x122fc4, 0x122fc8);
    MI_U16 u16SelMsk = BY_PORT(enPortId, 0x3, 0x300);
    MI_U16 u16EnMsk = BY_PORT(enPortId, 0x1, 0x10);
    MI_BOOL bLimit = FALSE;
    MI_BOOL bY2r = TRUE;
    MI_U16 u16CscEn = 0;
    MI_U16 u16RgbEn = 0;
    MI_U16 u16Alpha = 0;
    MI_U16 u16RSel = 0;
    MI_U16 u16GSel = 0;
    MI_U16 u16BSel = 0;
    MI_U16 u16Packed;

    if (eFormat == E_MI_SYS_PIXEL_FRAME_ARGB8888 || eFormat == E_MI_SYS_PIXEL_FRAME_ABGR8888 || eFormat == E_MI_SYS_PIXEL_FRAME_BGRA8888)
    {
        u16Packed = 0x4000;
        u16CscEn = BY_PORT(enPortId, 0x1, 0x10);
        u16RgbEn = u16CscEn;
        if (eFormat == E_MI_SYS_PIXEL_FRAME_ARGB8888)
        {
            u16RSel = BY_PORT(enPortId, 0x1, 0x100);
            u16GSel = 0;
            u16BSel = BY_PORT(enPortId, 0x2, 0x200);
            u16Alpha = 0x3;
        }
        else if (eFormat == E_MI_SYS_PIXEL_FRAME_ABGR8888)
        {
            u16RSel = BY_PORT(enPortId, 0x1, 0x100);
            u16GSel = BY_PORT(enPortId, 0x2, 0x200);
            u16BSel = 0;
            u16Alpha = 0x3;
        }
        else
        {
            u16RSel = BY_PORT(enPortId, 0x2, 0x200);
            u16GSel = u16SelMsk;
            u16BSel = BY_PORT(enPortId, 0x1, 0x100);
            u16Alpha = 0;
        }
    }
    else
    {
        u16Packed = (eFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || eFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY ||
                     eFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || eFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
                        ? 0x4000
                        : 0;
        bLimit = gp_stSclModDbgParams->pstModuleDbgAttr->bLimitRangeEn;
        bY2r = bLimit;
        if (bLimit == TRUE)
        {
            u16CscEn = BY_PORT(enPortId, 0x1, 0x10);
        }
    }
    _HAL_SCL_CHIP_SetWdmaCscLimitRange(bLimit, pstCtx);
    W2B(0x122fa2, bY2r ? BY_PORT(enPortId, 0x1, 0x2) : 0, BY_PORT(enPortId, 0x1, 0x2), pstCtx, MD_INQ);
    W2B(u32RegCtl, 0, 0x18, pstCtx, MD_INQ);
    W2B(u32RegCtl, u16Handshake, 0x20, pstCtx, MD_INQ);
    W2B(u32RegFmt, u16Is420, 0x8, pstCtx, MD_INQ);
    W2B(u32RegFmt, 0x4, 0x4, pstCtx, MD_INQ);
    W2B(u32RegEn, u16Packed, 0x4000, pstCtx, MD_INQ);
    W2B(u32RegPlane, u16PlaneMd, 0x7, pstCtx, MD_INQ);
    W2B(0x122fbe, u16RSel, u16SelMsk, pstCtx, MD_INQ);
    W2B(0x122fc0, u16GSel, u16SelMsk, pstCtx, MD_INQ);
    W2B(0x122fc2, u16BSel, u16SelMsk, pstCtx, MD_INQ);
    W2B(u32RegAlpha, u16Alpha, 0xf, pstCtx, MD_INQ);
    W2B(0x122fb8, u16CscEn, u16EnMsk, pstCtx, MD_INQ);
    W2B(0x122fbc, u16RgbEn, u16EnMsk, pstCtx, MD_INQ);
    W2B(u32RegFmt, bUvSwap ? 0x3 : 0, 0x3, pstCtx, MD_INQ);
}

static void _HAL_SCL_CHIP_SetFlipCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U16 u16Msk;

    switch (enPortId)
    {
    case E_MHAL_SCL_OUTPUT_PORT0:
        u16Msk = 0x1;
        break;
    case E_MHAL_SCL_OUTPUT_PORT1:
        u16Msk = 0x10;
        break;
    default:
        return;
    }
    W2B(0x122f22, pstCtx->astHalPipeRes[enPortId].stAttr.bFlip ? u16Msk : 0, u16Msk, pstCtx, MD_INQ);
}

static void _HAL_SCL_CHIP_SetMirrorCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U16 u16Msk;

    switch (enPortId)
    {
    case E_MHAL_SCL_OUTPUT_PORT0:
        u16Msk = 0x1;
        break;
    case E_MHAL_SCL_OUTPUT_PORT1:
        u16Msk = 0x10;
        break;
    default:
        return;
    }
    W2B(0x122fba, pstCtx->astHalPipeRes[enPortId].stAttr.bMirror ? u16Msk : 0, u16Msk, pstCtx, MD_INQ);
}

static void _HAL_SCL_CHIP_SetScalingLevel(MI_BOOL bOneLevel, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    pstCtx->stHalTopRes.bPatChange = bOneLevel;
    W2B(0x121806, bOneLevel ? 0x8000 : 0, 0x8000, pstCtx, MD_INQ);
}

MI_BOOL HAL_SCL_CHIP_Check2LVScalingdownCfg(MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    return pstCtx->astHalPipeRes[E_MHAL_SCL_OUTPUT_PORT2].st2LVCfg.bEn == TRUE && pstCtx->stHalTopRes.bPatChange == FALSE &&
           pstCtx->stHalTopRes.bVdaChange == TRUE && !pstCtx->astHalPipeRes[E_MHAL_SCL_OUTPUT_PORT1].stAttr.bCropEn;
}

static void _HAL_SCL_CHIP_SetHvspCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U16 u16InW;
    MI_U16 u16InH;
    MI_U16 u16OutW;
    MI_U16 u16OutH;
    MI_BOOL bHEn;
    MI_BOOL bVEn;
    MI_U32 u32HRatio;
    MI_U32 u32VRatio;
    MI_U32 u32Val = 0;
    MI_U32 u32Init;
    MI_U32 u32RegMd;
    MI_U32 u32RegFlt;
    MI_U32 u32Reg;

    if (HAL_SCL_CHIP_Check2LVScalingdownCfg(pstCtx) == TRUE && enPortId == E_MHAL_SCL_OUTPUT_PORT1)
    {
        u16InW = pstCtx->astHalPipeRes[E_MHAL_SCL_OUTPUT_PORT2].st2LVCfg.u16FirstInW;
        u16InH = pstCtx->astHalPipeRes[E_MHAL_SCL_OUTPUT_PORT2].st2LVCfg.u16FirstInH;
        u16OutW = pstCtx->astHalPipeRes[E_MHAL_SCL_OUTPUT_PORT2].st2LVCfg.u16FirstOutW;
        u16OutH = pstCtx->astHalPipeRes[E_MHAL_SCL_OUTPUT_PORT2].st2LVCfg.u16FirstOutH;
        bHEn = pstCtx->astHalPipeRes[E_MHAL_SCL_OUTPUT_PORT2].st2LVCfg.bFirstHEn;
        bVEn = pstCtx->astHalPipeRes[E_MHAL_SCL_OUTPUT_PORT2].st2LVCfg.bFirstVEn;
        u32HRatio = pstCtx->astHalPipeRes[E_MHAL_SCL_OUTPUT_PORT2].st2LVCfg.u32FirstHRatio;
        u32VRatio = pstCtx->astHalPipeRes[E_MHAL_SCL_OUTPUT_PORT2].st2LVCfg.u32FirstVRatio;
    }
    else
    {
        if (pstCtx->astHalPipeRes[enPortId].stAttr.bCropEn)
        {
            u16InW = pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16Width;
            u16InH = pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16Height;
        }
        else
        {
            u16InW = pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.stSize.u16Width;
            u16InH = pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.stSize.u16Height;
        }
        u16OutW = pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Width;
        u16OutH = pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Height;
        bHEn = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspHEn;
        bVEn = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspVEn;
        u32HRatio = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u32HvspHRatio;
        u32VRatio = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u32HvspVRatio;
    }

    W2B(BY_PORT(enPortId, REG_HVSP0(0x10), REG_HVSP1(0x10)), bHEn ? 0x100 : 0, 0x100, pstCtx, MD_INQ);
    u32RegMd = BY_PORT(enPortId, REG_HVSP0(0x16), REG_HVSP1(0x16));
    W2B(u32RegMd, bHEn ? 0x1 : 0, 0x1, pstCtx, MD_INQ);
    W2B(u32RegMd, bHEn ? 0x40 : 0, 0x40, pstCtx, MD_INQ);
    W2B(u32RegMd, 0, 0x80, pstCtx, MD_INQ);
    W2B(u32RegMd, bHEn ? 0x2 : 0, 0xe, pstCtx, MD_INQ);
    W2B(u32RegMd, 0, 0x10, pstCtx, MD_INQ);
    W2B(u32RegMd, 0, 0x20, pstCtx, MD_INQ);
    u32RegFlt = BY_PORT(enPortId, REG_HVSP0(0x18), REG_HVSP1(0x18));
    W2B(u32RegFlt, 0, 0x1, pstCtx, MD_INQ);
    W2B(u32RegFlt, bHEn ? 0x100 : 0, 0x100, pstCtx, MD_INQ);
    W2B(u32RegFlt, bHEn ? 0x200 : 0, 0x200, pstCtx, MD_INQ);
    _HAL_SCL_CHIP_GetHvspTblEn(enPortId, u32HRatio, pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspHFixedTblEn, &u32Val);
    W2B(u32RegFlt, (u32HRatio > HVSP_RATIO_1X) ? 0x40 : 0, 0x40, pstCtx, MD_INQ);
    W2B(u32RegFlt, u32Val ? 0x80 : 0, 0x80, pstCtx, MD_INQ);
    u32Val = u32HRatio;
    u32Reg = BY_PORT(enPortId, REG_HVSP0(0x0e), REG_HVSP1(0x0e));
    W2B(u32Reg, u32Val & 0xffff, 0xffff, pstCtx, MD_INQ);
    W2B(u32Reg + 2, (u32Val >> 16) & 0xff, 0xff, pstCtx, MD_INQ);
    u32Init = (u32Val >> 1) - 0x80000;
    if (!(u32Init & 0xfff00000) && u32Val)
    {
        W2B(u32Reg - 0xc, u32Init & 0xffff, 0xffff, pstCtx, MD_INQ);
        W2B(u32Reg - 0xa, (u32Init >> 16) & 0xff, 0xff, pstCtx, MD_INQ);
    }
    else
    {
        W2B(u32Reg - 0xc, 0, 0xffff, pstCtx, MD_INQ);
        W2B(u32Reg - 0xa, 0, 0xff, pstCtx, MD_INQ);
    }

    W2B(BY_PORT(enPortId, REG_HVSP0(0x14), REG_HVSP1(0x14)), bVEn ? 0x100 : 0, 0x100, pstCtx, MD_INQ);
    W2B(u32RegMd, bVEn ? 0x100 : 0, 0x100, pstCtx, MD_INQ);
    W2B(u32RegMd, bVEn ? 0x4000 : 0, 0x4000, pstCtx, MD_INQ);
    W2B(u32RegMd, 0, 0x8000, pstCtx, MD_INQ);
    W2B(u32RegMd, bVEn ? 0x200 : 0, 0xe00, pstCtx, MD_INQ);
    W2B(u32RegMd, 0, 0x1000, pstCtx, MD_INQ);
    W2B(u32RegMd, 0, 0x2000, pstCtx, MD_INQ);
    W2B(u32RegFlt, 0, 0x2, pstCtx, MD_INQ);
    W2B(u32RegFlt, bVEn ? 0x400 : 0, 0x400, pstCtx, MD_INQ);
    W2B(u32RegFlt, bVEn ? 0x800 : 0, 0x800, pstCtx, MD_INQ);
    _HAL_SCL_CHIP_GetHvspTblEn(enPortId, u32VRatio, pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspVFixedTblEn, &u32Val);
    W2B(u32RegFlt, (u32VRatio > HVSP_RATIO_1X) ? 0x4000 : 0, 0x4000, pstCtx, MD_INQ);
    W2B(u32RegFlt, u32Val ? 0x8000 : 0, 0x8000, pstCtx, MD_INQ);
    u32Val = u32VRatio;
    u32Reg = BY_PORT(enPortId, REG_HVSP0(0x12), REG_HVSP1(0x12));
    W2B(u32Reg, u32VRatio & 0xffff, 0xffff, pstCtx, MD_INQ);
    W2B(u32Reg + 2, (u32Val >> 16) & 0xff, 0xff, pstCtx, MD_INQ);
    u32Init = (u32Val >> 1) - 0x80000;
    if (!(u32Init & 0xff000000) && u32Val)
    {
        W2B(u32Reg - 0xc, u32Init & 0xffff, 0xffff, pstCtx, MD_INQ);
        W2B(u32Reg - 0xa, (u32Init >> 16) & 0xff, 0xff, pstCtx, MD_INQ);
    }
    else
    {
        W2B(u32Reg - 0xc, 0, 0xffff, pstCtx, MD_INQ);
        W2B(u32Reg - 0xa, 0, 0xff, pstCtx, MD_INQ);
    }

    u32RegMd = BY_PORT(enPortId, REG_HVSP0(0x40), REG_HVSP1(0x40));
    W2B(u32RegMd, u16InW, 0x1fff, pstCtx, MD_INQ);
    W2B(u32RegMd + 2, u16InH, 0xfff, pstCtx, MD_INQ);
    u32Reg = BY_PORT(enPortId, REG_HVSP0(0x44), REG_HVSP1(0x44));
    W2B(u32Reg, u16OutW, 0x1fff, pstCtx, MD_INQ);
    W2B(u32Reg + 2, u16OutH, 0xfff, pstCtx, MD_INQ);
    W2B(u32RegMd, pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspBypassEn ? 0x8000 : 0, 0x8000, pstCtx, MD_INQ);
}

static void _HAL_SCL_CHIP_SetCropCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U32 u32Ofs;
    MI_U16 u16InW;
    MI_U16 u16InH;
    MI_BOOL bCropEn;
    MI_SYS_WindowRect_t stCrop;

    if (enPortId == E_MHAL_SCL_OUTPUT_PORT0)
    {
        u32Ofs = 0;
    }
    else if (enPortId == E_MHAL_SCL_OUTPUT_PORT1 && pstCtx->stHalTopRes.bPatChange == TRUE)
    {
        u32Ofs = 0x20;
    }
    else if (enPortId == E_MHAL_SCL_OUTPUT_PORT1 && pstCtx->stHalTopRes.bPatChange == FALSE)
    {
        u32Ofs = 0x10;
    }
    else
    {
        return;
    }
    u16InW = pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.stSize.u16Width;
    u16InH = pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.stSize.u16Height;
    if (HAL_SCL_CHIP_Check2LVScalingdownCfg(pstCtx) == TRUE && enPortId == E_MHAL_SCL_OUTPUT_PORT1)
    {
        bCropEn = pstCtx->astHalPipeRes[E_MHAL_SCL_OUTPUT_PORT2].stAttr.bCropEn;
        stCrop.u16X = pstCtx->astHalPipeRes[E_MHAL_SCL_OUTPUT_PORT2].stAttr.stPreCrop.u16X;
        stCrop.u16Y = pstCtx->astHalPipeRes[E_MHAL_SCL_OUTPUT_PORT2].stAttr.stPreCrop.u16Y;
        stCrop.u16Width = pstCtx->astHalPipeRes[E_MHAL_SCL_OUTPUT_PORT2].stAttr.stPreCrop.u16Width;
        stCrop.u16Height = pstCtx->astHalPipeRes[E_MHAL_SCL_OUTPUT_PORT2].stAttr.stPreCrop.u16Height;
    }
    else
    {
        bCropEn = pstCtx->astHalPipeRes[enPortId].stAttr.bCropEn;
        stCrop.u16X = pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16X;
        stCrop.u16Y = pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16Y;
        stCrop.u16Width = pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16Width;
        stCrop.u16Height = pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16Height;
    }
    W2B(0x121900 + u32Ofs, bCropEn ? 0x1 : 0, 0x1, pstCtx, MD_INQ);
    W2B(0x121902 + u32Ofs, u16InW, 0x1fff, pstCtx, MD_INQ);
    W2B(0x121904 + u32Ofs, u16InH, 0x1fff, pstCtx, MD_INQ);
    W2B(0x121906 + u32Ofs, stCrop.u16X, 0x1fff, pstCtx, MD_INQ);
    W2B(0x121908 + u32Ofs, stCrop.u16Width, 0x1fff, pstCtx, MD_INQ);
    W2B(0x12190a + u32Ofs, stCrop.u16Y, 0x1fff, pstCtx, MD_INQ);
    W2B(0x12190c + u32Ofs, stCrop.u16Height, 0x1fff, pstCtx, MD_INQ);
}

static void _HAL_SCL_CHIP_Set2LVScalingdownCfg(MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    _HAL_SCL_CHIP_SetCropCfg(E_MHAL_SCL_OUTPUT_PORT1, pstCtx);
    _HAL_SCL_CHIP_SetHvspCfg(E_MHAL_SCL_OUTPUT_PORT1, pstCtx);
}

void HAL_SCL_CHIP_UpdateHvspSramTbl(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    if (enPortId == E_MHAL_SCL_OUTPUT_PORT0 || enPortId == E_MHAL_SCL_OUTPUT_PORT1)
    {
        _HAL_SCL_CHIP_SetHvspFilterTbl(enPortId, enPortId, enRegMd);
        _HAL_SCL_CHIP_SetHvspFilterTbl(enPortId, enPortId + 7, enRegMd);
    }
    else if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
    {
        HAL_SCL_DIP_SetHvspFilterTbl(0, enPortId, enRegMd);
        HAL_SCL_DIP_SetHvspFilterTbl(0, enPortId + 7, enRegMd);
    }
    if (pstCtx)
    {
        HAL_SCL_UTILITY_RegFire(pstCtx, enRegMd);
    }
}

void HAL_SCL_CHIP_MirFlip(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    if (enPortId == E_MHAL_SCL_OUTPUT_PORT0 || enPortId == E_MHAL_SCL_OUTPUT_PORT1)
    {
        _HAL_SCL_CHIP_SetMirrorCfg(enPortId, pstChnRes);
        _HAL_SCL_CHIP_SetFlipCfg(enPortId, pstChnRes);
    }
    if (pstChnRes->stHalTopRes.bVdaChange == TRUE || pstChnRes->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
    {
        if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
        {
            HAL_SCL_DIP_SetMirrorCfg(enPortId, pstChnRes, MD_INQ);
            HAL_SCL_DIP_SetFlipCfg(enPortId, pstChnRes, MD_INQ);
        }
    }
}

void HAL_SCL_CHIP_Dma(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    if (enPortId == E_MHAL_SCL_OUTPUT_PORT0 || enPortId == E_MHAL_SCL_OUTPUT_PORT1)
    {
        _HAL_SCL_CHIP_SetWdmaEn(enPortId, TRUE, pstCtx, MD_INQ);
        _HAL_SCL_CHIP_SetWdmaCfg(enPortId, pstCtx);
    }
    if (pstCtx->stHalTopRes.bVdaChange == TRUE || pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
    {
        if (enPortId == E_MHAL_SCL_INPUT_PORT)
        {
            HAL_SCL_DIP_SetDIPRCfg(pstCtx, MD_INQ);
        }
        else if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
        {
            HAL_SCL_DIP_SetDIPWCfg(enPortId, pstCtx, MD_INQ);
        }
    }
}

void HAL_SCL_CHIP_Size(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    if ((enPortId == E_MHAL_SCL_OUTPUT_PORT0 || enPortId == E_MHAL_SCL_OUTPUT_PORT1 || enPortId == E_MHAL_SCL_INPUT_PORT) &&
        pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)
    {
        _HAL_SCL_CHIP_SetSize(enPortId, pstCtx);
        if (enPortId == E_MHAL_SCL_OUTPUT_PORT0 || enPortId == E_MHAL_SCL_OUTPUT_PORT1)
        {
            _HAL_SCL_CHIP_SetCropCfg(enPortId, pstCtx);
            _HAL_SCL_CHIP_SetHvspCfg(enPortId, pstCtx);
        }
    }
    if (pstCtx->stHalTopRes.bVdaChange == TRUE && enPortId == E_MHAL_SCL_OUTPUT_PORT2)
    {
        if (HAL_SCL_CHIP_Check2LVScalingdownCfg(pstCtx) == TRUE)
        {
            _HAL_SCL_CHIP_Calc2LVScalingdownCfg(pstCtx);
            _HAL_SCL_CHIP_Set2LVScalingdownCfg(pstCtx);
        }
    }
    if (pstCtx->stHalTopRes.bVdaChange == TRUE || pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
    {
        if (enPortId == E_MHAL_SCL_OUTPUT_PORT2 || enPortId == E_MHAL_SCL_INPUT_PORT)
        {
            HAL_SCL_DIP_SetDIPSetSize(enPortId, pstCtx, MD_INQ);
            if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
            {
                HAL_SCL_DIP_SetDIPCropCfg(enPortId, pstCtx, MD_INQ);
                HAL_SCL_DIP_SetDIPHvspCfg(enPortId, pstCtx, MD_INQ);
            }
        }
    }
}

void HAL_SCL_CHIP_Process(MI_SCL_IMPL_ChnRes_t *pstCtx, MI_BOOL bRegFlip)
{
    MHalVpeDmaPort_e enPortId;

    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_PORT_MAX; enPortId++)
    {
        if (pstCtx->stHalTopRes.eOutMode & (1 << enPortId))
        {
            if (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_ISP &&
                (enPortId == E_MHAL_SCL_OUTPUT_PORT0 || enPortId == E_MHAL_SCL_OUTPUT_PORT1))
            {
                _HAL_SCL_CHIP_SetProcessCfg(enPortId, pstCtx);
            }
            if (pstCtx->stHalTopRes.bVdaChange == TRUE || pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
            {
                if (enPortId == E_MHAL_SCL_OUTPUT_PORT2 || enPortId == E_MHAL_SCL_INPUT_PORT)
                {
                    HAL_SCL_DIP_SetDIPBufCfg(enPortId, pstCtx, MD_INQ);
                }
            }
        }
    }
    if (bRegFlip)
    {
        _HAL_SCL_CHIP_SetRegFlip(pstCtx);
    }
}

void HAL_SCL_CHIP_CreateChannel(MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModDbgAttr = gp_stSclModDbgParams->pstModuleDbgAttr;
    MI_SCL_DEV devId = pstCtx->devId;
    MHalVpeDmaPort_e enPortId;

    HAL_SCL_DBG(HAL_SCL_DBG_LV_CFG, 1689, "@%llu\n", HAL_SCL_UTILITY_GetTimeStamp());
    if (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)
    {
        _HAL_SCL_CHIP_SetScalingLevel(!pstModDbgAttr->stDevDbgAttr[devId].bEnable2LVScalingdown, pstCtx);
        for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT3; enPortId++)
        {
            if (pstCtx->stHalTopRes.eOutMode & (1 << enPortId))
            {
                if (enPortId != E_MHAL_SCL_OUTPUT_PORT2)
                {
                    _HAL_SCL_CHIP_SetPortClkEn(enPortId, TRUE, pstCtx, MD_INQ);
                }
                else
                {
                    _HAL_SCL_CHIP_SetDipClkEn(TRUE, pstCtx, MD_INQ);
                }
                _HAL_SCL_CHIP_SetCheckFrmEndSignal(enPortId, TRUE, pstCtx, MD_INQ);
            }
        }
    }
}

void HAL_SCL_CHIP_WaitCmdqIdle(MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U16 u16Retry = SCL_CMDQ_IDLE_RETRY;

    if (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)
    {
        while (1)
        {
            if ((HAL_SCL_UTILITY_RIU(0x1210b0) >> pstCtx->stHalTopRes.eHalInMode) & 0x1)
            {
                break;
            }
            u16Retry--;
            if (!u16Retry)
            {
                DBG_ERR(1736, "Wait cmdq idle timeout [%d]\n", SCL_CMDQ_IDLE_RETRY);
                break;
            }
            CamOsMsSleep(2);
        }
    }
}

void HAL_SCL_CHIP_HwClose(MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MHalVpeSclPatgenConfig_t stPatCfg;
    MHalVpeDmaPort_e enPortId;

    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId < E_MHAL_SCL_OUTPUT_PORT3; enPortId++)
    {
        if (pstCtx->stHalTopRes.eOutMode & (1 << enPortId))
        {
            if (enPortId != E_MHAL_SCL_OUTPUT_PORT2)
            {
                _HAL_SCL_CHIP_SetPortClkEn(enPortId, FALSE, pstCtx, MD_RIU);
                _HAL_SCL_CHIP_SetWdmaEn(enPortId, FALSE, pstCtx, MD_RIU);
                _HAL_SCL_CHIP_SetCheckFrmEndSignal(enPortId, FALSE, pstCtx, MD_RIU);
            }
            else
            {
                _HAL_SCL_CHIP_SetDipClkEn(FALSE, pstCtx, MD_RIU);
                if (pstCtx->stHalTopRes.bVdaChange == TRUE)
                {
                    W2B(0x121566, 0, 0x40, pstCtx, MD_RIU);
                }
            }
        }
    }
    if (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)
    {
        W2B(0x1218c8, 0, 0x80, pstCtx, MD_RIU);
        W2B(0x1218c8, 0, 0x3, pstCtx, MD_RIU);
        gp_stSclModDbgParams->pstModuleDbgAttr->abMringFirst[0] = TRUE;
        gp_stSclModDbgParams->pstModuleDbgAttr->u64MringStartAddr = 0;
        gp_stSclModDbgParams->pstModuleDbgAttr->u64MringEndAddr = 0;
        stPatCfg.bEnable = FALSE;
        stPatCfg.eType = E_MHAL_SCL_PATGEN_TYPE_STATIC;
        _HAL_SCL_CHIP_SetPatTgEn(&stPatCfg, pstCtx, MD_RIU);
        W2B(0x1218e0, stPatCfg.bEnable ? 0 : 0x4, 0x4, pstCtx, MD_RIU);
    }
}

void HAL_SCL_CHIP_SwReset(MI_BOOL bTotalReset, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U16 u16Flag = 0;
    MI_U16 u16Busy;
    MI_U16 u16Retry = SCL_RESET_RETRY;

    W2B(0x11320e, 0, 0x1, pstCtx, enRegMd);
    if (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)
    {
        W2B(0x121802, 0x1, 0x1, pstCtx, enRegMd);
        if (pstCtx->stHalTopRes.eOutMode & E_MHAL_SCL_OUTPUT_MODE_PORT0)
        {
            _HAL_SCL_CHIP_GetGarbResetFlag(E_MHAL_SCL_OUTPUT_PORT0, &u16Flag);
        }
        if (pstCtx->stHalTopRes.eOutMode & E_MHAL_SCL_OUTPUT_MODE_PORT1)
        {
            _HAL_SCL_CHIP_GetGarbResetFlag(E_MHAL_SCL_OUTPUT_PORT1, &u16Flag);
        }
        W2B(0x121370, 0x4, 0x4, pstCtx, enRegMd);
        _HAL_SCL_CHIP_SetSwWGarbReset(pstCtx, enRegMd);
        while (1)
        {
            u16Busy = HAL_SCL_UTILITY_RIU(0x10121c) & u16Flag;
            if (!u16Busy)
            {
                break;
            }
            u16Retry--;
            if (!u16Retry)
            {
                DBG_ERR(1870, "Group reset timeout! GF [%x] GC [%x]\n", u16Flag, u16Busy);
                break;
            }
            CamOsMsSleep(1);
        }
        W2B(0x121802, 0, 0x1, pstCtx, enRegMd);
    }
    if (pstCtx->stHalTopRes.bVdaChange == TRUE || pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
    {
        HAL_SCL_DIP_Reset(pstCtx, enRegMd);
    }
}

MI_BOOL HAL_SCL_CHIP_WaitDone(MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModDbgAttr = gp_stSclModDbgParams->pstModuleDbgAttr;
    MI_SCL_DEV devId = pstCtx->devId;
    MHAL_CMDQ_CmdqInterface_t *pstCmdQInf = g_stSclModRes.stDevRes[devId].pstCmdQInf;
    MI_BOOL bRet;

    bRet = _HAL_SCL_CHIP_AddWaitCmd(pstCtx);
    if (pstModDbgAttr->stDevDbgAttr[devId].u32MultiringPatchID == 3 && pstCtx->pstSclOutBuffConfig->stCfg[0].bEn &&
        pstCtx->astHalPipeRes[0].stAttr.eWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_MULTI_RING &&
        (pstCtx->stHalTopRes.eOutMode & E_MHAL_SCL_OUTPUT_MODE_PORT0) && pstCmdQInf)
    {
        if (pstCmdQInf->MHAL_CMDQ_CmdqPollRegBits_ByTime(pstCmdQInf, 0x121540, pstCtx->astHalPipeRes[0].stAttr.stSize.u16Height, 0xffff, TRUE, 60000000))
        {
            DBG_ERR(1930, "scl CmdqPollRegBits fail \n");
        }
    }
    if (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)
    {
        HAL_SCL_IRQ_CmdqIrqClear(pstCtx->stHalTopRes.eHalInMode, pstCtx, MD_CMDQ);
        W2B(0x1210b0, 1 << pstCtx->stHalTopRes.eHalInMode, 1 << pstCtx->stHalTopRes.eHalInMode, pstCtx, MD_CMDQ);
    }
    if (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
    {
        HAL_SCL_DIP_CmdqIrqClear(pstCtx, MD_CMDQ);
        HAL_SCL_DIP_SetHWIdleStatus(TRUE, pstCtx, MD_CMDQ);
    }
    if (pstCtx->pstSclOutBuffConfig->stCfg[0].bEn && pstCtx->astHalPipeRes[0].stAttr.eWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_MULTI_RING &&
        pstModDbgAttr->stDevDbgAttr[devId].u32MultiringPatchID)
    {
        if (pstModDbgAttr->stDevDbgAttr[devId].u32MultiringPatchID == 1)
        {
            _HAL_SCL_CHIP_SetMultiRingHwStartClear(pstCtx);
        }
        else if (pstModDbgAttr->stDevDbgAttr[devId].u32MultiringPatchID == 2)
        {
            if (!pstCtx->stHalTopRes.stPatCfg.bEnable)
            {
                W2B(0x1218e0, 0x1, 0x1, pstCtx, MD_CMDQ);
            }
        }
        else if (pstModDbgAttr->stDevDbgAttr[devId].u32MultiringPatchID == 3)
        {
            W2B(0x1218e0, 0x4, 0x4, pstCtx, MD_CMDQ);
            W2B(0x11320e, 0x1, 0x1, pstCtx, MD_CMDQ);
        }
    }
    if (pstCtx->stHalTopRes.stPatCfg.bEnable == TRUE && pstCtx->stHalTopRes.stPatCfg.eType == E_MHAL_SCL_PATGEN_TYPE_TOGGLE_TIMEGEN)
    {
        W2B(0x1218e0, 0x4, 0x4, pstCtx, MD_CMDQ);
    }
    HAL_SCL_UTILITY_RegFire(pstCtx, MD_CMDQ);
    return bRet;
}

void HAL_SCL_CHIP_SetFclkGate(MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
}

void HAL_SCL_CHIP_McgEnCltr(MI_BOOL bEn, MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
}

void HAL_SCL_CHIP_ModuResParamCfg(void)
{
    MI_U8 au8Func[E_MI_SCL_IMPL_FUNC_MAX] = {1, 1, 1, 1, 2, 1, 2, 1};

    CamOsMemcpy(gp_stSclModDbgParams->pstModuleDbgAttr->au8Func, au8Func, sizeof(au8Func));
    CamOsMemset(gp_stSclModDbgParams->pstModuleDbgAttr->abMringFirst, TRUE, sizeof(gp_stSclModDbgParams->pstModuleDbgAttr->abMringFirst));
    gp_stSclModDbgParams->pstModuleDbgAttr->u64MringStartAddr = 0;
    gp_stSclModDbgParams->pstModuleDbgAttr->u64MringEndAddr = 0;
    gp_stSclModDbgParams->pstModuleDbgAttr->u8HvspBypassEn = 0;
    gp_stSclModDbgParams->pstModuleDbgAttr->bReqLen = TRUE;
}

void HAL_SCL_CHIP_HwInit(void)
{
    MHalVpeDmaPort_e enPortId;

    W2B(0x121884, 0x1010, 0xffff, NULL, MD_RIU);
    W2B(0x121886, 0x0008, 0xffff, NULL, MD_RIU);
    W2B(0x121888, 0x0c20, 0xffff, NULL, MD_RIU);
    W2B(0x121900, 0x80, 0x80, NULL, MD_RIU);
    W2B(0x121804, 0x0f03, 0xffff, NULL, MD_RIU);
    W2B(0x1218e0, 0, 0x2, NULL, MD_RIU);
    W2B(0x1218c6, 0x1, 0x1, NULL, MD_RIU);
    W2B(0x1210a2, 0x8, 0x8, NULL, MD_RIU);
    W2B(0x1211a2, 0x8, 0x8, NULL, MD_RIU);
    W2B(0x121566, 0, 0x3ff, NULL, MD_RIU);
    W2B(0x121806, 0x303, 0x303, NULL, MD_RIU);
    W2B(0x12180c, 0x8, 0x8, NULL, MD_RIU);
    W2B(0x12184c, 0, 0x3, NULL, MD_RIU);
    W2B(0x12184c, 0, 0x300, NULL, MD_RIU);
    W2B(0x12185a, 0, 0x80, NULL, MD_RIU);
    _HAL_SCL_CHIP_SetWdmaCscY2RMatrix();
    for (enPortId = E_MHAL_SCL_OUTPUT_PORT0; enPortId <= E_MHAL_SCL_OUTPUT_PORT1; enPortId++)
    {
        W2B(BY_PORT(enPortId, 0x121332, 0x1213c2), 0x2000, 0xff00, NULL, MD_RIU);
        W2B(BY_PORT(enPortId, 0x121332, 0x1213c2), 0x1f, 0xff, NULL, MD_RIU);
        W2B(BY_PORT(enPortId, 0x121302, 0x121308), 0x800, 0x800, NULL, MD_RIU);
        W2B(BY_PORT(enPortId, 0x121302, 0x121308), 0x80, 0x80, NULL, MD_RIU);
        W2B(BY_PORT(enPortId, 0x121302, 0x121308), 0x1000, 0x1000, NULL, MD_RIU);
    }
    W2B(0x1210b0, 0x1, 0x1, NULL, MD_RIU);
}

void HAL_SCL_CHIP_HwDeinit(void)
{
}

void HAL_SCL_CHIP_SetPatGen(MI_SCL_IMPL_ChnRes_t *pstCtx, const MHalVpeSclPatgenConfig_t *pPtgenCfg)
{
    MHalVpeSclPatgenConfig_t *pstCfg = &pstCtx->stHalTopRes.stPatCfg;
    MI_U16 u16Width;
    MI_U16 u16Height;
    MI_U16 u16HTotal;
    MI_U16 u16VTotal;
    MI_U16 u16HStart;
    MI_U16 u16HEnd;
    MI_U32 u32VStart;
    MI_U32 u32VEnd;
    MI_S32 s32HFront;

    if (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
    {
        return;
    }
    if (pstCfg->bEnable)
    {
        u16Width = pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.stSize.u16Width;
        u16Height = pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.stSize.u16Height;
        u16HTotal = (MI_U32)u16Width * 13 / 10;
        u16VTotal = (MI_U32)u16Height * 13 / 10;
        s32HFront = (u16HTotal - u16Width - 44) / 2;
        u32VStart = (MI_U16)((u16VTotal - u16Height - 5) / 2) + 6;
        u32VEnd = u16Height - 1 + u32VStart;
        if ((MI_S32)u32VEnd < 0x465)
        {
            W2B(0x1218ee, 0xffff, 0xffff, pstCtx, MD_INQ);
        }
        u16HStart = s32HFront + 0x30;
        u16HEnd = u16Width - 1 + s32HFront + 0x30;
        W2B(0x1218ee, u16VTotal, 0xffff, pstCtx, MD_INQ);
        W2B(0x1218e2, 1, 0xffff, pstCtx, MD_INQ);
        W2B(0x1218e4, 5, 0xffff, pstCtx, MD_INQ);
        W2B(0x1218ea, u32VStart, 0xffff, pstCtx, MD_INQ);
        W2B(0x1218ec, u32VEnd, 0xffff, pstCtx, MD_INQ);
        W2B(0x1218e6, u32VStart, 0xffff, pstCtx, MD_INQ);
        W2B(0x1218e8, u32VEnd, 0xffff, pstCtx, MD_INQ);
        W2B(0x1218fe, u16HTotal, 0xffff, pstCtx, MD_INQ);
        W2B(0x1218f2, 4, 0xffff, pstCtx, MD_INQ);
        W2B(0x1218f4, 0x2f, 0xffff, pstCtx, MD_INQ);
        W2B(0x1218fa, u16HStart, 0xffff, pstCtx, MD_INQ);
        W2B(0x1218fc, u16HEnd, 0xffff, pstCtx, MD_INQ);
        W2B(0x1218f6, u16HStart, 0xffff, pstCtx, MD_INQ);
        W2B(0x1218f8, u16HEnd, 0xffff, pstCtx, MD_INQ);
        W2B(0x121884, ((u16Width < 0x800) ? (u16Width >> 3) & 0xff : (u16Width >> 4) & 0xff) | (((u16Height < 0x800) ? (u16Height >> 3) & 0xff : (u16Height >> 4) & 0xff) << 8),
            0xffff, pstCtx, MD_INQ);
    }
    _HAL_SCL_CHIP_SetPatTgEn(pstCfg, pstCtx, MD_INQ);
}

void HAL_SCL_CHIP_GetProcessCnt(HAL_SCL_COMMON_InModeType_e enHalInMode, MI_U16 *pu16ProcessCnt)
{
    *pu16ProcessCnt = HAL_SCL_UTILITY_RIU((enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP) ? 0x1210b4 : 0);
}

void HAL_SCL_CHIP_ClearScl2JpeLineCnt(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MHalSclEncDevice_e eEncDevNum = pstCtx->astHalPipeRes[enPortId].stAttr.eEncDevNum;

    if (enPortId > E_MHAL_SCL_OUTPUT_PORTROT || eEncDevNum != E_MHAL_SCL_ENC_DEVICE_0)
    {
        DBG_ERR(2263, "not support port %d, EncDevNum %d\n", enPortId, eEncDevNum);
        return;
    }
    _HAL_SCL_CHIP_SetWdmaEn(enPortId, FALSE, pstCtx, MD_CMDQ);
    W2B(0x121802, 0x100, 0x100, pstCtx, MD_CMDQ);
    W2B(0x121802, 0, 0x100, pstCtx, MD_CMDQ);
    HAL_SCL_UTILITY_RegFire(pstCtx, MD_CMDQ);
}

void HAL_SCL_CHIP_GetMultiRingHwInfo(MI_SCL_IMPL_MultiRingInfoRes_t *pstMultRingInfo)
{
    MI_U16 au16Val[12];
    MI_U32 i;

    for (i = 0; i < 12; i++)
    {
        au16Val[i] = HAL_SCL_UTILITY_RIU(0x122fcc + i * 2);
    }
    pstMultRingInfo->u32EntryIdx = au16Val[0] & 0x3;
    pstMultRingInfo->u32CAddr = (au16Val[0] >> 2) + (au16Val[1] << 14) + (au16Val[2] << 30);
    pstMultRingInfo->u32YAddr = (au16Val[2] >> 2) + (au16Val[3] << 14) + (au16Val[4] << 30);
    pstMultRingInfo->u32Status = (au16Val[4] >> 2) & 0x3;
    pstMultRingInfo->u32ChnIdx = (au16Val[4] >> 4) & 0xff;
    pstMultRingInfo->u32FrmIdx = (au16Val[4] >> 12) + ((au16Val[5] & 0xf) << 4);
    pstMultRingInfo->u32CSize = (au16Val[5] >> 4) + ((au16Val[6] & 0xfff) << 12);
    pstMultRingInfo->u32CStart = (au16Val[6] >> 12) + (au16Val[7] << 4) + ((au16Val[8] & 0x7f) << 20);
    pstMultRingInfo->u32YSize = (au16Val[8] >> 7) + ((au16Val[9] & 0x7fff) << 9);
    pstMultRingInfo->u32YStart = (au16Val[9] >> 15) + (au16Val[10] << 1) + ((au16Val[11] & 0x3ff) << 17);
    pstMultRingInfo->u16LineCnt = HAL_SCL_UTILITY_RIU(0x121540);
    pstMultRingInfo->bValid = TRUE;
}
