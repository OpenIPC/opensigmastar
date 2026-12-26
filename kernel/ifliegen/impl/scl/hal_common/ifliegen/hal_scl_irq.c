#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_scl_datatype.h"
#include "mi_common_internal.h"
#include "mi_print.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal.h"
#include "mi_scl_impl_datatype.h"
#include "hal_scl_irq.h"
#include "hal_scl_utility.h"
#include "scl_macros.h"

#define REG_SCL_IRQ_CMDQ_FORCE_ISP  0x121040
#define REG_SCL_IRQ_CMDQ_CLR_ISP    0x121042
#define REG_SCL_IRQ_CMDQ_FORCE_VIF  0x121044
#define REG_SCL_IRQ_CMDQ_CLR_VIF    0x121046
#define REG_SCL_IRQ_CMDQ_FORCE_RDMA 0x121050
#define REG_SCL_IRQ_CMDQ_CLR_RDMA   0x121052
#define REG_SCL_IRQ_CLR             0x121160
#define REG_SCL_IRQ_MASK_ISP        0x121166
#define REG_SCL_IRQ_FLAG_ISP        0x121172
#define REG_SCL_IRQ_MASK_VIF        0x121178
#define REG_SCL_IRQ_FLAG_VIF        0x121184
#define REG_SCL_IRQ_MASK_RDMA       0x1211AE
#define REG_SCL_IRQ_FLAG_RDMA       0x1211BA
#define REG_SCL_IRQ_RDMA_CRC_CLR    0x121292
#define REG_SCL_IRQ_FENCE_ISP       0x121EB0
#define REG_SCL_IRQ_FENCE_VIF       0x121FB0
#define REG_SCL_IRQ_FENCE_RDMA      0x1220B0
#define REG_SCL_IRQ_SRD0_CLR        0x125120
#define REG_SCL_IRQ_SRD0_MASK       0x125122
#define REG_SCL_IRQ_SRD1_CLR        0x125160
#define REG_SCL_IRQ_SRD1_MASK       0x125162
#define REG_SCL_IRQ_SRD2_CLR        0x1251A0
#define REG_SCL_IRQ_SRD2_MASK       0x1251A2

#define REG_SCL_IRQ_FENCE(enHalInMode)                                          \
    ((enHalInMode) == E_HAL_SCL_COMMON_INMODE_ISP    ? REG_SCL_IRQ_FENCE_ISP    \
     : (enHalInMode) == E_HAL_SCL_COMMON_INMODE_VIF  ? REG_SCL_IRQ_FENCE_VIF    \
     : (enHalInMode) == E_HAL_SCL_COMMON_INMODE_RDMA ? REG_SCL_IRQ_FENCE_RDMA   \
                                                     : 0)

#define HAL_SCL_IRQ_CMDQ_FRM_DONE 0x0004
#define HAL_SCL_IRQ_ALL_BIT       0xFFFFFFFFFFFFULL

static void _HAL_SCL_IRQ_SetCrcFail(MI_BOOL bEn, HAL_SCL_COMMON_InModeType_e enHalInMode, void *pvCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    if (enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
    {
        HAL_SCL_UTILITY_W2BMsk(REG_SCL_IRQ_SRD0_MASK, bEn ? 0x40 : 0, 0x40, pvCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(REG_SCL_IRQ_SRD1_MASK, bEn ? 0x40 : 0, 0x40, pvCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(REG_SCL_IRQ_SRD2_MASK, bEn ? 0x40 : 0, 0x40, pvCtx, enRegMd);
    }
}

void HAL_SCL_IRQ_SetIrqMask(MI_BOOL bEn, MI_U64 u64Bit, HAL_SCL_COMMON_InModeType_e enHalInMode)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;

    u32Reg = enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP    ? REG_SCL_IRQ_MASK_ISP
             : enHalInMode == E_HAL_SCL_COMMON_INMODE_VIF  ? REG_SCL_IRQ_MASK_VIF
             : enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA ? REG_SCL_IRQ_MASK_RDMA
                                                           : REG_SCL_IRQ_MASK_ISP;
    u16Msk = (MI_U16)u64Bit;
    u16Val = bEn ? 0 : u16Msk;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);

    u16Msk = (MI_U16)(u64Bit >> 16);
    u16Val = bEn ? 0 : u16Msk;
    HAL_SCL_UTILITY_W2BMsk(u32Reg + 2, u16Val, u16Msk, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);

    u16Msk = (MI_U16)(u64Bit >> 32);
    u16Val = bEn ? 0 : u16Msk;
    HAL_SCL_UTILITY_W2BMsk(u32Reg + 4, u16Val, u16Msk, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
}

MI_BOOL HAL_SCL_IRQ_GetIrqBit(MI_SCL_IMPL_IrqType_e enIrq, HAL_SCL_COMMON_InModeType_e enHalInMode, MI_U64 *pu64Bit)
{
    MI_BOOL bRet = TRUE;

    switch (enIrq)
    {
        case E_MI_SCL_IMPL_IRQ_VSYNC:
            *pu64Bit = enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP    ? 0x1
                       : enHalInMode == E_HAL_SCL_COMMON_INMODE_VIF  ? 0x2
                       : enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA ? 0x4000000
                       : enHalInMode == E_HAL_SCL_COMMON_INMODE_ROT  ? 0x4
                       : enHalInMode == E_HAL_SCL_COMMON_INMODE_VDEC ? 0x40000
                                                                     : 0;
            break;
        case E_MI_SCL_IMPL_IRQ_DONE:
            *pu64Bit = enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP    ? 0x8
                       : enHalInMode == E_HAL_SCL_COMMON_INMODE_VIF  ? 0x10
                       : enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA ? 0x40
                       : enHalInMode == E_HAL_SCL_COMMON_INMODE_ROT  ? 0x1
                       : enHalInMode == E_HAL_SCL_COMMON_INMODE_VDEC ? 0x80000
                                                                     : 0;
            break;
        case E_MI_SCL_IMPL_IRQ_CRC_FAIL:
            *pu64Bit = enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA ? 0x200 : 0;
            break;
        case E_MI_SCL_IMPL_IRQ_DOUBLE_VSYNC:
            *pu64Bit = enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP    ? 0x100000000000
                       : enHalInMode == E_HAL_SCL_COMMON_INMODE_VIF  ? 0x80000000000
                       : enHalInMode == E_HAL_SCL_COMMON_INMODE_VDEC ? 0x400000000000
                                                                     : 0;
            break;
        case E_MI_SCL_IMPL_IRQ_MATCHLINE_0:
            *pu64Bit = 0x400000000;
            break;
        case E_MI_SCL_IMPL_IRQ_MATCHLINE_1:
            *pu64Bit = 0x800000000;
            break;
        case E_MI_SCL_IMPL_IRQ_MATCHLINE_2:
            *pu64Bit = 0x1000000000;
            break;
        default:
            bRet = FALSE;
            break;
    }
    DBG_INFO(135, "IrqType [%d] Bit [0x%llx] Ret [%d]\n", enIrq, *pu64Bit, bRet);

    return bRet;
}

static void _HAL_SCL_IRQ_SetSRDIrqClear(HAL_SCL_COMMON_InModeType_e enHalInMode)
{
    if (enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA || enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA1)
    {
        HAL_SCL_UTILITY_W2BMsk(REG_SCL_IRQ_RDMA_CRC_CLR, 0x7, 0x7, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        HAL_SCL_UTILITY_W2BMsk(REG_SCL_IRQ_SRD0_CLR, 0x40, 0x40, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        HAL_SCL_UTILITY_W2BMsk(REG_SCL_IRQ_SRD1_CLR, 0x40, 0x40, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        HAL_SCL_UTILITY_W2BMsk(REG_SCL_IRQ_SRD2_CLR, 0x40, 0x40, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    }
}

void HAL_SCL_IRQ_SetIrqClear(HAL_SCL_COMMON_InModeType_e enHalInMode, MI_U64 u64Bit)
{
    MI_U32 u32Reg = REG_SCL_IRQ_CLR;
    MI_U16 u16Val;
    MI_U16 u16Msk;

    u16Msk = (MI_U16)u64Bit;
    u16Val = u16Msk;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);

    u16Msk = (MI_U16)(u64Bit >> 16);
    u16Val = u16Msk;
    HAL_SCL_UTILITY_W2BMsk(u32Reg + 2, u16Val, u16Msk, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);

    u16Msk = (MI_U16)(u64Bit >> 32);
    u16Val = u16Msk;
    HAL_SCL_UTILITY_W2BMsk(u32Reg + 4, u16Val, u16Msk, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);

    _HAL_SCL_IRQ_SetSRDIrqClear(enHalInMode);
}

void HAL_SCL_IRQ_ForceCmdqIrqEn(MI_BOOL bEn, void *pvCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_SCL_IMPL_ChnRes_t *pstCtx = pvCtx;
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;

    u32Reg = pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_ISP    ? REG_SCL_IRQ_CMDQ_FORCE_ISP
             : pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_VIF  ? REG_SCL_IRQ_CMDQ_FORCE_VIF
             : pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA ? REG_SCL_IRQ_CMDQ_FORCE_RDMA
                                                                              : REG_SCL_IRQ_CMDQ_FORCE_ISP;
    u16Msk = 0xFF00;
    u16Val = bEn ? 0xFF00 : 0;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pvCtx, enRegMd);

    u32Reg = pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_ISP    ? REG_SCL_IRQ_CMDQ_CLR_ISP
             : pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_VIF  ? REG_SCL_IRQ_CMDQ_CLR_VIF
             : pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA ? REG_SCL_IRQ_CMDQ_CLR_RDMA
                                                                              : REG_SCL_IRQ_CMDQ_CLR_ISP;
    if (!bEn)
    {
        HAL_SCL_UTILITY_W2BMsk(u32Reg, 0xFFFF, u16Msk, pvCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(u32Reg, 0, u16Msk, pvCtx, enRegMd);
    }
}

void HAL_SCL_IRQ_CmdqIntMskEn(MI_BOOL bEn, HAL_SCL_COMMON_InModeType_e enHalInMode, void *pvCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;

    u32Reg = enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP    ? REG_SCL_IRQ_CMDQ_FORCE_ISP
             : enHalInMode == E_HAL_SCL_COMMON_INMODE_VIF  ? REG_SCL_IRQ_CMDQ_FORCE_VIF
             : enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA ? REG_SCL_IRQ_CMDQ_FORCE_RDMA
                                                           : REG_SCL_IRQ_CMDQ_FORCE_ISP;
    u16Msk = 0xFF;
    u16Val = bEn ? (MI_U16)~HAL_SCL_IRQ_CMDQ_FRM_DONE : 0xFF;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pvCtx, enRegMd);

    u32Reg = enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP    ? REG_SCL_IRQ_CMDQ_CLR_ISP
             : enHalInMode == E_HAL_SCL_COMMON_INMODE_VIF  ? REG_SCL_IRQ_CMDQ_CLR_VIF
             : enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA ? REG_SCL_IRQ_CMDQ_CLR_RDMA
                                                           : REG_SCL_IRQ_CMDQ_CLR_ISP;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, HAL_SCL_IRQ_CMDQ_FRM_DONE << 8, 0xFF00, pvCtx, enRegMd);
}

MI_U64 HAL_SCL_IRQ_GetFlag(HAL_SCL_COMMON_InModeType_e enHalInMode)
{
    MI_U64 u64RegFlag;
    MI_U64 u64ValFlag;

    u64RegFlag = enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP    ? REG_SCL_IRQ_FLAG_ISP
                 : enHalInMode == E_HAL_SCL_COMMON_INMODE_VIF  ? REG_SCL_IRQ_FLAG_VIF
                 : enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA ? REG_SCL_IRQ_FLAG_RDMA
                                                               : REG_SCL_IRQ_FLAG_ISP;
    u64ValFlag = HAL_SCL_UTILITY_RIU((MI_U32)u64RegFlag);
    u64ValFlag |= (MI_U64)HAL_SCL_UTILITY_RIU((MI_U32)u64RegFlag + 2) << 16;
    u64ValFlag |= (MI_U64)HAL_SCL_UTILITY_RIU((MI_U32)u64RegFlag + 4) << 32;

    return u64ValFlag;
}

void HAL_SCL_IRQ_Init(void)
{
    HAL_SCL_COMMON_InModeType_e enHalInMode;

    for (enHalInMode = E_HAL_SCL_COMMON_INMODE_ISP; enHalInMode < E_HAL_SCL_COMMON_INMODE_MAX; enHalInMode++)
    {
        if (enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP || enHalInMode == E_HAL_SCL_COMMON_INMODE_VIF || enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
        {
            HAL_SCL_IRQ_SetIrqMask(FALSE, HAL_SCL_IRQ_ALL_BIT, enHalInMode);
            HAL_SCL_IRQ_SetIrqClear(enHalInMode, HAL_SCL_IRQ_ALL_BIT);
            HAL_SCL_IRQ_CmdqIntMskEn(FALSE, enHalInMode, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            _HAL_SCL_IRQ_SetCrcFail(FALSE, enHalInMode, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        }
    }
}

void HAL_SCL_IRQ_Deinit(void)
{
    HAL_SCL_IRQ_Init();
}

MI_U16 HAL_SCL_IRQ_GetFenceId(MHalSclIrq_t *pstIrq)
{
    HAL_SCL_COMMON_InModeType_e enHalInMode = MI_SCL_GET_HAL_INMODE(pstIrq->enInputMode, pstIrq->enInputDevNum);

    return HAL_SCL_UTILITY_RIU(REG_SCL_IRQ_FENCE(enHalInMode));
}
