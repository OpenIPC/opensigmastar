#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_scl_datatype.h"
#include "internal/kernel/mi_common_internal.h"
#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal.h"
#include "../../mi_scl_impl_datatype.h"
#include "../../mi_scl_local.h"
#include "hal_scl_irq.h"
#include "hal_scl_utility.h"

#define REG_SCL_IRQ_MASK_RDMA       0x1211AE
#define REG_SCL_IRQ_MASK_VIF        0x121178
#define REG_SCL_IRQ_MASK_ISP        0x121166
#define REG_SCL_IRQ_CMDQ_CLR_RDMA   0x121052
#define REG_SCL_IRQ_CMDQ_CLR_VIF    0x121046
#define REG_SCL_IRQ_CMDQ_CLR_ISP    0x121042
#define REG_SCL_IRQ_CMDQ_FORCE_RDMA 0x121050
#define REG_SCL_IRQ_CMDQ_FORCE_VIF  0x121044
#define REG_SCL_IRQ_CMDQ_FORCE_ISP  0x121040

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

static void _HAL_SCL_IRQ_SetCrcFail(HAL_SCL_COMMON_InModeType_e enHalInMode)
{
    if (enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
    {
        HAL_SCL_UTILITY_W2BMsk(0x125122,0,0x40,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        HAL_SCL_UTILITY_W2BMsk(0x125162,0,0x40,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        HAL_SCL_UTILITY_W2BMsk(0x1251a2,0,0x40,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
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
    u32 uVar1;
    int v6;
    u32 uVar2;

    switch (enIrq)
    {
        case E_MI_SCL_IMPL_IRQ_VSYNC:
            if (enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)
            {
                uVar1 = 1;
            }
            else if (enHalInMode == E_HAL_SCL_COMMON_INMODE_VIF)
            {
                uVar1 = 2;
            }
            else
            {
                if (enHalInMode != E_HAL_SCL_COMMON_INMODE_RDMA)
                    goto LAB_60014486;
                uVar1 = 0x4000000;
            }
            break;
        case E_MI_SCL_IMPL_IRQ_DONE:
            if (enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)
            {
                uVar1 = 8;
            }
            else if (enHalInMode == E_HAL_SCL_COMMON_INMODE_VIF)
            {
                uVar1 = 0x10;
            }
            else
            {
                if (enHalInMode != E_HAL_SCL_COMMON_INMODE_RDMA)
                    goto LAB_60014486;
                uVar1 = 0x40;
            }
            break;
        case E_MI_SCL_IMPL_IRQ_CRC_FAIL:
            if (enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
            {
                uVar1 = 0x200;
            }
            else
            {
            LAB_60014486:
                uVar1 = 0;
            }
            break;
        case E_MI_SCL_IMPL_IRQ_DOUBLE_VSYNC:
            uVar1 = 0;
            if (enHalInMode != E_HAL_SCL_COMMON_INMODE_ISP)
                break;
            uVar2 = 0x1000;
            goto LAB_6001448e;
        default:
            v6 = 0;
            goto LAB_60014494;
    }
    uVar2 = 0;
LAB_6001448e:
    *(u32 *)pu64Bit = uVar1;
    *(u32 *)((int)pu64Bit + 4) = uVar2;
    v6 = 1;
LAB_60014494:
    if ((int)(gp_stSclModDbgParams->pstModuleDbgAttr->u32DbgMsgLv << 0x1c) < 0)
        SCL_DBG_PRINT("[%s]:[%d]IrqType [%d] Bit [0x%llx] Ret [%d]\n", __FUNCTION__, 0x7b, enIrq, *pu64Bit, v6);
    return (MI_BOOL)v6;
}

static void _HAL_SCL_IRQ_SetSRDIrqClear(void)
{
    HAL_SCL_UTILITY_W2BMsk(0x121292,7,7,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(0x125120,0x40,0x40,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(0x125160,0x40,0x40,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(0x1251a0,0x40,0x40,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
}

void HAL_SCL_IRQ_SetIrqClear(HAL_SCL_COMMON_InModeType_e enHalInMode, MI_U64 u64Bit)
{
    MI_U16 MVar1;

    HAL_SCL_UTILITY_W2BMsk(0x121160,(MI_U16)u64Bit,(MI_U16)u64Bit,NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    MVar1 = (MI_U16)(u64Bit >> 0x10);
    HAL_SCL_UTILITY_W2BMsk(0x121162,MVar1,MVar1,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU) ;
    MVar1 = (MI_U16)(u64Bit >> 0x20);
    HAL_SCL_UTILITY_W2BMsk(0x121164,MVar1,MVar1,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU) ;
    if (enHalInMode - E_HAL_SCL_COMMON_INMODE_RDMA < 2)
    {
        _HAL_SCL_IRQ_SetSRDIrqClear();
        return;
    }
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
    MI_U32 MVar1;
    MI_U16 u16Val;

    if (enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)
    {
        MVar1 = 0x121040;
    }
    else if (enHalInMode == E_HAL_SCL_COMMON_INMODE_VIF)
    {
        MVar1 = 0x121044;
    }
    else
    {
        MVar1 = 0x121040;
        if (enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
            MVar1 = 0x121050;
    }
    u16Val = 0xfffb;
    if (bEn == 0)
        u16Val = 0xff;
    HAL_SCL_UTILITY_W2BMsk(MVar1,u16Val,0xff,pvCtx,enRegMd);
    if (enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)
    {
        MVar1 = 0x121042;
    }
    else if (enHalInMode == E_HAL_SCL_COMMON_INMODE_VIF)
    {
        MVar1 = 0x121046;
    }
    else
    {
        MVar1 = 0x121042;
        if (enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
            MVar1 = 0x121052;
    }
    HAL_SCL_UTILITY_W2BMsk(MVar1,0x400,0xff00,pvCtx,enRegMd);
}

MI_U64 HAL_SCL_IRQ_GetFlag(HAL_SCL_COMMON_InModeType_e enHalInMode)
{
    u32 u32Reg;

    if (enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)
    {
        u32Reg = 0x121172;
    }
    else if (enHalInMode == E_HAL_SCL_COMMON_INMODE_VIF)
    {
        u32Reg = 0x121184;
    }
    else
    {
        u32Reg = 0x121172;
        if (enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
            u32Reg = 0x1211ba;
    }
    return *(volatile u16 *)(0xFD000000 + u32Reg * 2) | ((u32)*(volatile u16 *)(0xFD000004 + u32Reg * 2) << 16) | ((MI_U64)*(volatile u16 *)(0xFD000008 + u32Reg * 2) << 32);
}

void HAL_SCL_IRQ_Init(void)
{
    HAL_SCL_COMMON_InModeType_e enHalInMode;

    enHalInMode = E_HAL_SCL_COMMON_INMODE_ISP;
    do
    {
        if (enHalInMode != E_HAL_SCL_COMMON_INMODE_RDMA1)
        {
            HAL_SCL_IRQ_SetIrqMask(0,0xffffffffffff,enHalInMode);
            HAL_SCL_IRQ_SetIrqClear(enHalInMode,0xffffffffffff);
            HAL_SCL_IRQ_CmdqIntMskEn(0,enHalInMode,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            _HAL_SCL_IRQ_SetCrcFail(enHalInMode);
        }
        enHalInMode = enHalInMode + E_HAL_SCL_COMMON_INMODE_VIF;
    } while (enHalInMode != E_HAL_SCL_COMMON_INMODE_MAX);
}

void HAL_SCL_IRQ_Deinit(void)
{
    HAL_SCL_IRQ_Init();
}

MI_U16 HAL_SCL_IRQ_GetFenceId(MHalVpeSclIrq_t *pstIrq)
{
    MHalSclInputPortMode_e MVar1;
    MI_U16 *pMVar2;
    MI_BOOL bVar3;

    MVar1 = pstIrq->enInputMode;
    if (MVar1 == E_MHAL_SCL_INPUT_MODE_ISP)
    {
        bVar3 = pstIrq->enInputDevNum == E_MHAL_SCL_INPUT_DEVICE_0;
        pMVar2 = (MI_U16 *)&(*(volatile u8 *)0xFD243D60);
    }
    else if (MVar1 == E_MHAL_SCL_INPUT_MODE_VIF)
    {
        bVar3 = pstIrq->enInputDevNum == E_MHAL_SCL_INPUT_DEVICE_0;
        pMVar2 = (MI_U16 *)&(*(volatile u8 *)0xFD243F60);
    }
    else
    {
        if (MVar1 != E_MHAL_SCL_INPUT_MODE_RDMA)
        {
            pMVar2 = (MI_U16 *)&(*(volatile u8 *)0xFD000000);
            goto LAB_6001472a;
        }
        bVar3 = pstIrq->enInputDevNum == E_MHAL_SCL_INPUT_DEVICE_0;
        pMVar2 = (MI_U16 *)&(*(volatile u8 *)0xFD244160);
    }
    if (!bVar3)
        pMVar2 = (MI_U16 *)&(*(volatile u8 *)0xFD000000);
LAB_6001472a:
    return *pMVar2;
}
