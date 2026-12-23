#include <linux/kernel.h>
#include <linux/string.h>
#include "../../../../../include/common/mhal_common.h"
#include "mi_common_datatype.h"
#include "../../../drv/pub/mhal_vpe_common.h"
#include "../../../drv/pub/mhal_vpe.h"
#include "../../../drv/inc/hal_scl_common.h"
#include "../../../drv/inc/hal_scl_ctx.h"
#include "../../../drv/inc/hal_scl_debug.h"
#include "../inc/hal_scl_utility.h"
#include "../inc/hal_scl_irq.h"
#include "cam_os_wrapper.h"

#define HAL_SCL_IRQ_BY_MODE(enMode, isp, vif, rdma, rdma1, def) \
    (((enMode) == E_HAL_SCL_COMMON_INMODE_ISP)     ? (isp)      \
     : ((enMode) == E_HAL_SCL_COMMON_INMODE_VIF)   ? (vif)      \
     : ((enMode) == E_HAL_SCL_COMMON_INMODE_RDMA)  ? (rdma)     \
     : ((enMode) == E_HAL_SCL_COMMON_INMODE_RDMA1) ? (rdma1)    \
                                                   : (def))

#define HAL_SCL_IRQ_MASK_REG(enMode)  HAL_SCL_IRQ_BY_MODE(enMode, 0x121186, 0x121198, 0x1211AE, 0x1211C0, 0x121186)
#define HAL_SCL_IRQ_FLAG_REG(enMode)  HAL_SCL_IRQ_BY_MODE(enMode, 0x121192, 0x1211A4, 0x1211BA, 0x1211CC, 0x121192)
#define HAL_SCL_IRQ_CMDQ_MASK(enMode) HAL_SCL_IRQ_BY_MODE(enMode, 0x121040, 0x121044, 0x121050, 0x121054, 0x121040)
#define HAL_SCL_IRQ_CMDQ_CLR(enMode)  HAL_SCL_IRQ_BY_MODE(enMode, 0x121042, 0x121046, 0x121052, 0x121056, 0x121042)
#define HAL_SCL_IRQ_CLR_REG           0x121180
#define HAL_SCL_IRQ_ALL_BIT           0xFFFFFFFFFFFFULL

#define HAL_SCL_IRQ_FPS100X(u64Time) (((u64Time) / 10) ? (100000000ULL / ((u64Time) / 10)) : 24412)

MI_U16 HAL_SCL_IRQ_GetFenceId(MHalVpeSclIrq_t *pstIrq);

MI_U32 g_au32SclIrqId[E_HAL_SCL_COMMON_INMODE_MAX] = {0};
MHalVpeIrqEnableMode_e g_aenIrqMode[E_HAL_SCL_COMMON_INMODE_MAX] = {0};
MI_BOOL g_abIrqEn[E_HAL_SCL_COMMON_INMODE_MAX] = {0};
HAL_SCL_IRQ_Stastic_t g_astIrqSt[E_HAL_SCL_COMMON_INMODE_MAX] = {{0}};
MI_U64 g_au64CheckBit[E_HAL_SCL_COMMON_INMODE_MAX] = {0};

static inline MI_BOOL _HAL_SCL_IRQ_GetIrqBit(HAL_SCL_IRQ_Type_e enIrq, HAL_SCL_COMMON_InModeType_e enHalInMode, MI_U64 *pu64Bit)
{
    MI_BOOL bRet = true;

    switch (enIrq)
    {
        case E_HAL_SCL_IRQ_VSYNC:
            *pu64Bit = HAL_SCL_IRQ_BY_MODE(enHalInMode, 0x1, 0x2, 0x1000000, 0x2000000, 0);
            break;
        case E_HAL_SCL_IRQ_DONE:
            *pu64Bit = HAL_SCL_IRQ_BY_MODE(enHalInMode, 0x4, 0x8, 0x10, 0x20, 0);
            break;
        case E_HAL_SCL_IRQ_CRC_FAIL:
            *pu64Bit = HAL_SCL_IRQ_BY_MODE(enHalInMode, 0, 0, 0x100, 0x80, 0);
            break;
        default:
            HAL_SCL_ERR("[%s @ %d] Irq Type [%d] not support!\n", __FUNCTION__, 80, enIrq);
            *pu64Bit = 0;
            bRet = false;
            break;
    }

    return bRet;
}

static inline void _HAL_SCL_IRQ_SetIrqMask(MI_BOOL bEn, MI_U64 u64Bit, HAL_SCL_COMMON_InModeType_e enHalInMode)
{
    MI_U32 u32Reg = HAL_SCL_IRQ_MASK_REG(enHalInMode);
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

static inline void _HAL_SCL_IRQ_SetIrqClear(MI_U64 u64Bit, HAL_SCL_COMMON_InModeType_e enHalInMode)
{
    MI_U32 u32Reg = HAL_SCL_IRQ_CLR_REG;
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
}

static void _HAL_SCL_IRQ_SetIrqEn(MI_BOOL bEn, MI_U64 u64Bit, HAL_SCL_COMMON_InModeType_e enHalInMode)
{
    _HAL_SCL_IRQ_SetIrqMask(bEn, u64Bit, enHalInMode);
    _HAL_SCL_IRQ_SetIrqClear(u64Bit, enHalInMode);
}

static inline void _HAL_SCL_IRQ_SetCrcFail(MI_BOOL bEn, HAL_SCL_COMMON_InModeType_e enHalInMode,
                                           HAL_SCL_CTX_Config_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;
    MI_U16 u16Plane;

    if (enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA || enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA1)
    {
        u16Msk = 0x40;
        u16Val = bEn ? 0x40 : 0;
        for (u16Plane = 0; u16Plane < 3; u16Plane++)
        {
            u32Reg = ((enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA) ? 0x125122 : 0x125C22) + u16Plane * 0x40;
            HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
        }
    }
}

void HAL_SCL_IRQ_CalcProcDiffProcTime(HAL_SCL_IRQ_Stastic_t *pIrqSt, MI_U64 u64CurTime)
{
    pIrqSt->u64CurProcDiffProcTime = u64CurTime - pIrqSt->u64ProcTime;
    pIrqSt->u64AccProcDiffProcTime += pIrqSt->u64CurProcDiffProcTime;
    if (pIrqSt->u16ProcCnt % 10 == 0)
    {
        pIrqSt->u16SwFps100x = HAL_SCL_IRQ_FPS100X(pIrqSt->u64AccProcDiffProcTime);
        pIrqSt->u64AccProcDiffProcTime = 0;
    }
}

static inline void _HAL_SCL_IRQ_CalcVsyncDiffDoneTime(HAL_SCL_IRQ_Stastic_t *pIrqSt, MI_U64 u64CurTime)
{
    pIrqSt->u64CurVsyncDiffDoneTime = u64CurTime - pIrqSt->u64VsyncTime;
    pIrqSt->u64AccVsyncDiffDoneTime += pIrqSt->u64CurVsyncDiffDoneTime;
    if (pIrqSt->u16IrqCnt[E_HAL_SCL_IRQ_DONE] % 10 == 0)
    {
        pIrqSt->u16HwFps100x = HAL_SCL_IRQ_FPS100X(pIrqSt->u64AccVsyncDiffDoneTime);
        pIrqSt->u64AccVsyncDiffDoneTime = 0;
    }
}

void HAL_SCL_IRQ_ForceCmdqIrqEn(MI_BOOL bEn, void *pvCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    HAL_SCL_CTX_Config_t *pstCtx = (HAL_SCL_CTX_Config_t *)pvCtx;
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;

    u32Reg = HAL_SCL_IRQ_CMDQ_MASK(pstCtx->enHalInMode);
    u16Val = bEn ? 0xFF00 : 0;
    u16Msk = 0xFF00;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = HAL_SCL_IRQ_CMDQ_CLR(pstCtx->enHalInMode);
    if (!bEn)
    {
        u16Val = 0xFFFF;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
        u16Val = 0;
        HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
    }
}

void HAL_SCL_IRQ_CmdqIntMskEn(MI_BOOL bEn, HAL_SCL_COMMON_InModeType_e enHalInMode, void *pvCtx,
                              HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    HAL_SCL_CTX_Config_t *pstCtx = (HAL_SCL_CTX_Config_t *)pvCtx;
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Msk;

    u32Reg = HAL_SCL_IRQ_CMDQ_MASK(enHalInMode);
    u16Val = bEn ? 0xFFFB : 0xFF;
    u16Msk = 0xFF;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);

    u32Reg = HAL_SCL_IRQ_CMDQ_CLR(enHalInMode);
    u16Val = 0x400;
    u16Msk = 0xFF00;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

MI_U32 HAL_SCL_IRQ_GetIrqId(MHalVpeSclIrq_t *pstIrq)
{
    HAL_SCL_COMMON_InModeType_e enHalInMode = HAL_SCL_COMMON_GET_INMODE(pstIrq->enInputMode, pstIrq->enInputDevNum);

    return g_au32SclIrqId[enHalInMode];
}

void HAL_SCL_IRQ_SetIrqId(HAL_SCL_COMMON_InModeType_e enHalInMode, MI_U32 u32IrqId)
{
    g_au32SclIrqId[enHalInMode] = u32IrqId;
}

MI_BOOL HAL_SCL_IRQ_EnableIrq(MHalVpeSclIrq_t *pstIrq)
{
    HAL_SCL_COMMON_InModeType_e enHalInMode = HAL_SCL_COMMON_GET_INMODE(pstIrq->enInputMode, pstIrq->enInputDevNum);
    HAL_SCL_IRQ_Type_e enIrq;
    MI_U64 u64Bit = 0;

    if (pstIrq->u8En)
    {
        if (!g_abIrqEn[enHalInMode])
        {
            g_aenIrqMode[enHalInMode] = pstIrq->enIrqMode;
            g_abIrqEn[enHalInMode] = true;
            for (enIrq = E_HAL_SCL_IRQ_VSYNC; enIrq < E_HAL_SCL_IRQ_MAX; enIrq++)
            {
                if (!_HAL_SCL_IRQ_GetIrqBit(enIrq, enHalInMode, &u64Bit))
                {
                    return false;
                }
                if ((g_aenIrqMode[enHalInMode] & E_MHAL_SCL_IRQ_MULTIINT_MODE) || enIrq == E_HAL_SCL_IRQ_DONE
                    || enIrq == E_HAL_SCL_IRQ_CRC_FAIL)
                {
                    g_au64CheckBit[enHalInMode] |= u64Bit;
                    _HAL_SCL_IRQ_SetIrqEn(true, u64Bit, enHalInMode);
                }
                else
                {
                    g_au64CheckBit[enHalInMode] &= ~u64Bit;
                    _HAL_SCL_IRQ_SetIrqEn(false, u64Bit, enHalInMode);
                }
            }
        }
    }
    else
    {
        g_abIrqEn[enHalInMode] = false;
        g_aenIrqMode[enHalInMode] = 0;
        for (enIrq = E_HAL_SCL_IRQ_VSYNC; enIrq < E_HAL_SCL_IRQ_MAX; enIrq++)
        {
            if (!_HAL_SCL_IRQ_GetIrqBit(enIrq, enHalInMode, &u64Bit))
            {
                return false;
            }
            _HAL_SCL_IRQ_SetIrqEn(false, u64Bit, enHalInMode);
        }
    }

    return true;
}

MHalVpeIrqStatus_e HAL_SCL_IRQ_IsrHandler(MHalVpeSclIrq_t *pstIrq)
{
    HAL_SCL_COMMON_InModeType_e enHalInMode = HAL_SCL_COMMON_GET_INMODE(pstIrq->enInputMode, pstIrq->enInputDevNum);
    MI_U64 u64Time;
    HAL_SCL_IRQ_Type_e enIrqType;
    MI_U64 u64Bit = 0;
    MI_U64 u64ClrBit = 0;
    MI_U64 u64RegFlag;
    MI_U64 u64ValFlag;
    MHalVpeIrqStatus_e enIrqStat = E_MHAL_SCL_IRQ_NONE;

    u64Time = HAL_SCL_UTILITY_GetTimeStamp();
    u64RegFlag = HAL_SCL_COMMON_RIU(HAL_SCL_IRQ_FLAG_REG(enHalInMode));
    u64RegFlag |= (MI_U64)HAL_SCL_COMMON_RIU(HAL_SCL_IRQ_FLAG_REG(enHalInMode) + 2) << 16;
    u64RegFlag |= (MI_U64)HAL_SCL_COMMON_RIU(HAL_SCL_IRQ_FLAG_REG(enHalInMode) + 4) << 32;

    for (enIrqType = E_HAL_SCL_IRQ_VSYNC; enIrqType < E_HAL_SCL_IRQ_MAX; enIrqType++)
    {
        if (!_HAL_SCL_IRQ_GetIrqBit(enIrqType, enHalInMode, &u64Bit))
        {
            return E_MHAL_SCL_IRQ_NONE;
        }
        u64ValFlag = u64RegFlag & g_au64CheckBit[enHalInMode];
        if (u64ValFlag & u64Bit)
        {
            u64ClrBit |= u64ValFlag;
            enIrqStat |= (enIrqType == E_HAL_SCL_IRQ_VSYNC)  ? E_MHAL_SCL_IRQ_VSYNC
                         : (enIrqType == E_HAL_SCL_IRQ_DONE) ? E_MHAL_SCL_IRQ_FRAMEDONE
                                                             : E_MHAL_SCL_IRQ_CRC_FAIL;
            g_astIrqSt[enHalInMode].u16IrqCnt[enIrqType]++;
            if (enIrqType == E_HAL_SCL_IRQ_VSYNC)
            {
                g_astIrqSt[enHalInMode].u64VsyncTime = u64Time;
            }
            else if (enIrqType == E_HAL_SCL_IRQ_DONE)
            {
                _HAL_SCL_IRQ_CalcVsyncDiffDoneTime(&g_astIrqSt[enHalInMode], u64Time);
            }
        }
    }

    _HAL_SCL_IRQ_SetIrqClear(u64ClrBit, enHalInMode);
    HAL_SCL_COMMON_RIU(HAL_SCL_IRQ_FLAG_REG(enHalInMode));
    HAL_SCL_COMMON_RIU(HAL_SCL_IRQ_FLAG_REG(enHalInMode) + 2);
    HAL_SCL_COMMON_RIU(HAL_SCL_IRQ_FLAG_REG(enHalInMode) + 4);

    return enIrqStat;
}

void HAL_SCL_IRQ_Init(void)
{
    HAL_SCL_COMMON_InModeType_e enHalInMode;

    for (enHalInMode = E_HAL_SCL_COMMON_INMODE_ISP; enHalInMode < E_HAL_SCL_COMMON_INMODE_MAX; enHalInMode++)
    {
        _HAL_SCL_IRQ_SetIrqEn(false, HAL_SCL_IRQ_ALL_BIT, enHalInMode);
        HAL_SCL_IRQ_CmdqIntMskEn(false, enHalInMode, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        _HAL_SCL_IRQ_SetCrcFail(false, enHalInMode, NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    }
    memset(g_aenIrqMode, 0, sizeof(g_aenIrqMode));
    memset(g_abIrqEn, 0, sizeof(g_abIrqEn));
    memset(g_astIrqSt, 0, sizeof(g_astIrqSt));
    memset(g_au64CheckBit, 0, sizeof(g_au64CheckBit));
}

void HAL_SCL_IRQ_Deinit(void)
{
    HAL_SCL_IRQ_Init();
}

MI_U16 HAL_SCL_IRQ_GetFenceId(MHalVpeSclIrq_t *pstIrq)
{
    HAL_SCL_COMMON_InModeType_e enHalInMode = HAL_SCL_COMMON_GET_INMODE(pstIrq->enInputMode, pstIrq->enInputDevNum);

    return HAL_SCL_COMMON_RIU(HAL_SCL_COMMON_FENCE_REG(enHalInMode));
}
