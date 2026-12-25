#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_scl_datatype.h"
#include "../../../../interface/include/internal/kernel/mi_common_internal.h"
#include "../../../../interface/include/internal/kernel/mi_print.h"
#include "../../../../interface/include/sys/mi_sys_internal.h"
#include "../../mi_scl_impl_datatype.h"
#include "../../mi_scl_local.h"
#include "hal_scl_irq.h"
#include "hal_scl_utility.h"

#define HAL_SCL_IRQ_BY_MODE(enMode, isp, vif, rdma, rdma1, def) \
    (((enMode) == E_HAL_SCL_COMMON_INMODE_ISP)     ? (isp)      \
     : ((enMode) == E_HAL_SCL_COMMON_INMODE_VIF)   ? (vif)      \
     : ((enMode) == E_HAL_SCL_COMMON_INMODE_RDMA)  ? (rdma)     \
     : ((enMode) == E_HAL_SCL_COMMON_INMODE_RDMA1) ? (rdma1)    \
                                                   : (def))

#define REG_SCL_IRQ_MASK       0x121810
#define REG_SCL_IRQ_CLR        0x121820
#define REG_SCL_IRQ_FLAG       0x121826
#define REG_SCL_IRQ_CMDQ_MASK  0x121838
#define REG_SCL_IRQ_CMDQ_FORCE 0x12183A
#define REG_SCL_IRQ_CMDQ_CLR   0x12183C
#define REG_SCL_IRQ_RDMA_MASK  0x121890
#define REG_SCL_IRQ_FENCE      0x1210B4

#define HAL_SCL_IRQ_CMDQ_FRM_DONE 0x0002
#define HAL_SCL_IRQ_ALL_BIT       0xFFFFFFFFFFFFULL

void HAL_SCL_IRQ_SetIrqMask(MI_BOOL bEn, MI_U64 u64Bit, HAL_SCL_COMMON_InModeType_e enHalInMode)
{
    MI_U32 u32Reg = (enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA) ? REG_SCL_IRQ_RDMA_MASK : REG_SCL_IRQ_MASK;
    MI_U16 u16Val;
    MI_U16 u16Msk;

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
        *pu64Bit = HAL_SCL_IRQ_BY_MODE(enHalInMode, 0x20, 0x2, 0x1000000, 0x2000000, 0);
        break;
    case E_MI_SCL_IMPL_IRQ_DONE:
        *pu64Bit = HAL_SCL_IRQ_BY_MODE(enHalInMode, 0x4, 0x8, 0x10, 0x20, 0);
        break;
    default:
        bRet = FALSE;
        break;
    }

    HAL_SCL_DBG(HAL_SCL_DBG_LV_IRQ, 99, "IrqType [%d] Bit [0x%llx] Ret [%d]\n", enIrq, *pu64Bit, bRet);

    return bRet;
}

void HAL_SCL_IRQ_SetIrqClear(HAL_SCL_COMMON_InModeType_e enHalInMode, MI_U64 u64Bit)
{
    MI_U32 u32Reg = REG_SCL_IRQ_CLR;
    MI_U16 u16Msk;

    u16Msk = (MI_U16)u64Bit;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Msk, u16Msk, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);

    u16Msk = (MI_U16)(u64Bit >> 16);
    HAL_SCL_UTILITY_W2BMsk(u32Reg + 2, u16Msk, u16Msk, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);

    u16Msk = (MI_U16)(u64Bit >> 32);
    HAL_SCL_UTILITY_W2BMsk(u32Reg + 4, u16Msk, u16Msk, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
}

void HAL_SCL_IRQ_ForceCmdqIrqEn(MI_BOOL bEn, void *pvCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    HAL_SCL_UTILITY_W2BMsk(REG_SCL_IRQ_CMDQ_FORCE, bEn ? 0xFFFF : 0, 0xFFFF, pvCtx, enRegMd);
    if (!bEn)
    {
        HAL_SCL_UTILITY_W2BMsk(REG_SCL_IRQ_CMDQ_CLR, 0xFFFF, 0xFFFF, pvCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(REG_SCL_IRQ_CMDQ_CLR, 0, 0xFFFF, pvCtx, enRegMd);
    }
}

void HAL_SCL_IRQ_CmdqIntMskEn(MI_BOOL bEn, HAL_SCL_COMMON_InModeType_e enHalInMode, void *pvCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    HAL_SCL_UTILITY_W2BMsk(REG_SCL_IRQ_CMDQ_MASK, bEn ? (MI_U16)~HAL_SCL_IRQ_CMDQ_FRM_DONE : 0xFFFF, 0xFFFF, pvCtx, enRegMd);
}

void HAL_SCL_IRQ_CmdqIrqClear(HAL_SCL_COMMON_InModeType_e enHalInMode, void *pvCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    HAL_SCL_UTILITY_W2BMsk(REG_SCL_IRQ_CMDQ_CLR, HAL_SCL_IRQ_CMDQ_FRM_DONE, 0xFFFF, pvCtx, enRegMd);
}

MI_U64 HAL_SCL_IRQ_GetFlag(HAL_SCL_COMMON_InModeType_e enHalInMode)
{
    MI_U64 u64Flag;

    u64Flag = HAL_SCL_UTILITY_RIU(REG_SCL_IRQ_FLAG);
    u64Flag |= (MI_U64)HAL_SCL_UTILITY_RIU(REG_SCL_IRQ_FLAG + 2) << 16;
    u64Flag |= (MI_U64)HAL_SCL_UTILITY_RIU(REG_SCL_IRQ_FLAG + 4) << 32;

    return u64Flag;
}

void HAL_SCL_IRQ_CmdqMaskAll(void)
{
    HAL_SCL_UTILITY_W2BMsk(REG_SCL_IRQ_CMDQ_MASK, 0xFFFF, 0xFFFF, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(REG_SCL_IRQ_CMDQ_CLR, 0xFFFF, 0xFFFF, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(REG_SCL_IRQ_CMDQ_CLR, 0, 0xFFFF, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
}

void HAL_SCL_IRQ_Init(void)
{
    HAL_SCL_COMMON_InModeType_e enHalInMode;

    for (enHalInMode = E_HAL_SCL_COMMON_INMODE_ISP; enHalInMode < E_HAL_SCL_COMMON_INMODE_MAX; enHalInMode++)
    {
        if (enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)
        {
            HAL_SCL_IRQ_SetIrqMask(FALSE, HAL_SCL_IRQ_ALL_BIT, enHalInMode);
            HAL_SCL_IRQ_SetIrqClear(enHalInMode, HAL_SCL_IRQ_ALL_BIT);
            HAL_SCL_IRQ_CmdqIntMskEn(FALSE, enHalInMode, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            HAL_SCL_IRQ_CmdqIrqClear(enHalInMode, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        }
    }
}

void HAL_SCL_IRQ_Deinit(void)
{
    HAL_SCL_IRQ_Init();
}

MI_U16 HAL_SCL_IRQ_GetFenceId(MHalVpeSclIrq_t *pstIrq)
{
    MI_U32 u32Reg;

    if (pstIrq->enInputMode == E_MHAL_SCL_INPUT_MODE_ISP)
        u32Reg = (pstIrq->enInputDevNum == E_MHAL_SCL_INPUT_DEVICE_0) ? REG_SCL_IRQ_FENCE : 0;
    else
        u32Reg = 0;

    return HAL_SCL_UTILITY_RIU(u32Reg);
}
