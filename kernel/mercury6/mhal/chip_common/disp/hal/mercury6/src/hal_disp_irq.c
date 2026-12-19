#define _HAL_DISP_IRQ_C_

#include "cam_os_wrapper.h"
#include "../../../drv/disp/inc/linux/drv_disp_os_header.h"
#include "../../pub/disp_debug.h"
#include "../inc/hal_disp_util.h"
#include "../../pub/hal_disp_irq.h"
#include "../../pub/hal_disp_st.h"
#include "../pub/hal_disp.h"
#include "../../../drv/disp/inc/drv_disp_ctx.h"
#include "../../../drv/disp/inc/drv_disp_os.h"

#define REG_CHIPTOP_BASE          0x101E00UL
#define REG_PADTOP_BASE           0x103C00UL
#define REG_DISP_DAC_BASE         0x145B00UL
#define REG_DISP_TOP_0_BASE       0x115000UL
#define REG_DISP_TOP_1_BASE       0x116000UL
#define REG_DISP_MOPG_BK00_BASE   0x117000UL
#define REG_DISP_MOPG_BK02_BASE   0x117200UL
#define REG_DISP_MOPG_BK10_BASE   0x117500UL

#define REG_CHIPTOP_71_L          (REG_CHIPTOP_BASE + 0xE2)
#define REG_PADTOP_77_L           (REG_PADTOP_BASE + 0xEE)
#define REG_DISP_DAC_01_L         (REG_DISP_DAC_BASE + 0x02)
#define REG_DISP_DAC_03_L         (REG_DISP_DAC_BASE + 0x06)
#define REG_DISP_DAC_04_L         (REG_DISP_DAC_BASE + 0x08)
#define REG_DISP_DAC_15_L         (REG_DISP_DAC_BASE + 0x2A)
#define REG_DISP_TOP_0_02_L       (REG_DISP_TOP_0_BASE + 0x04)
#define REG_DISP_TOP_0_03_L       (REG_DISP_TOP_0_BASE + 0x06)
#define REG_DISP_TOP_0_15_L       (REG_DISP_TOP_0_BASE + 0x2A)
#define REG_DISP_TOP_0_17_L       (REG_DISP_TOP_0_BASE + 0x2E)
#define REG_DISP_TOP_0_18_L       (REG_DISP_TOP_0_BASE + 0x30)
#define REG_DISP_TOP_0_19_L       (REG_DISP_TOP_0_BASE + 0x32)
#define REG_DISP_TOP_0_30_L       (REG_DISP_TOP_0_BASE + 0x60)
#define REG_DISP_TOP_0_31_L       (REG_DISP_TOP_0_BASE + 0x62)
#define REG_DISP_TOP_0_3B_L       (REG_DISP_TOP_0_BASE + 0x76)
#define REG_DISP_TOP_0_3D_L       (REG_DISP_TOP_0_BASE + 0x7A)
#define REG_DISP_TOP_0_3E_L       (REG_DISP_TOP_0_BASE + 0x7C)
#define REG_DISP_TOP_1_02_L       (REG_DISP_TOP_1_BASE + 0x04)
#define REG_DISP_TOP_1_03_L       (REG_DISP_TOP_1_BASE + 0x06)
#define REG_DISP_MOPG_BK00_02_L   (REG_DISP_MOPG_BK00_BASE + 0x04)
#define REG_DISP_MOPG_BK00_0C_L   (REG_DISP_MOPG_BK00_BASE + 0x18)
#define REG_DISP_MOPG_BK02_3F_L   (REG_DISP_MOPG_BK02_BASE + 0x7E)
#define REG_DISP_MOPG_BK10_02_L   (REG_DISP_MOPG_BK10_BASE + 0x04)
#define REG_DISP_MOPG_BK10_0C_L   (REG_DISP_MOPG_BK10_BASE + 0x18)

#define HAL_DISP_DEVICE_MAX 2

#define HAL_DISP_IRQ_ID_DEVICE_0   0
#define HAL_DISP_IRQ_ID_DEVICE_1   1
#define HAL_DISP_IRQ_ID_TIMEZONE_0 2
#define HAL_DISP_IRQ_ID_TIMEZONE_1 3
#define HAL_DISP_IRQ_ID_VGAHPD     4

#define DISP_TIMEZONE_ISR_SUPPORT 1

#define HAL_DISP_UTILITY_CMDQ_CNT_MAX (0xFFFF)
#define HAL_DISP_UTILITY_CNT_ADD(x, y) (x = (x + y) >= HAL_DISP_UTILITY_CMDQ_CNT_MAX ? 1 : (x + y))

#define HAL_DISP_IRQ_VSYNC_BIT (0x0001)
#define HAL_DISP_IRQ_VSYNC_MSK (0x0001)

#define HAL_DISP_IRQ_VDE_BIT (0x0000)
#define HAL_DISP_IRQ_VDE_MSK (0x0000)

#define HAL_DISP_IRQ_MASK_REG(id)  ((id == 0) ? REG_DISP_MOPG_BK00_0C_L : REG_DISP_MOPG_BK10_0C_L)
#define HAL_DISP_IRQ_FLAG_REG(id)  ((id == 0) ? REG_DISP_MOPG_BK00_02_L : REG_DISP_MOPG_BK10_02_L)
#define HAL_DISP_IRQ_CLEAR_REG(id) ((id == 0) ? REG_DISP_MOPG_BK00_0C_L : REG_DISP_MOPG_BK10_0C_L)

#define HAL_DISP_IRQ_DMA_ACTIVE_ON_BIT (0x0008)
#define HAL_DISP_IRQ_DMA_ACTIVE_ON_MSK (0x0008)

#define HAL_DISP_IRQ_DMA_ACTIVE_OFF_BIT (0x0004)
#define HAL_DISP_IRQ_DMA_ACTIVE_OFF_MSK (0x0004)

#define HAL_DISP_IRQ_DMA_MASK_REG(id)  ((id == 0) ? REG_DISP_TOP_0_03_L : REG_DISP_TOP_1_03_L)
#define HAL_DISP_IRQ_DMA_FLAG_REG(id)  ((id == 0) ? REG_DISP_TOP_0_02_L : REG_DISP_TOP_1_02_L)
#define HAL_DISP_IRQ_DMA_CLEAR_REG(id) ((id == 0) ? REG_DISP_TOP_0_02_L : REG_DISP_TOP_1_02_L)

#define HAL_DISP_IRQ_INTERNAL_MASK_REG(id)  ((id == 0) ? REG_DISP_TOP_0_03_L : REG_DISP_TOP_1_03_L)
#define HAL_DISP_IRQ_INTERNAL_FLAG_REG(id)  ((id == 0) ? REG_DISP_TOP_0_02_L : REG_DISP_TOP_1_02_L)
#define HAL_DISP_IRQ_INTERNAL_CLEAR_REG(id) ((id == 0) ? REG_DISP_TOP_0_02_L : REG_DISP_TOP_1_02_L)

#define HAL_DISP_IRQ_INTERNAL_VSYNC_POSITIVE_BIT (0x0080)
#define HAL_DISP_IRQ_INTERNAL_VSYNC_POSITIVE_MSK (0x0080)

#define HAL_DISP_IRQ_INTERNAL_VSYNC_NEGATIVE_BIT (0x0040)
#define HAL_DISP_IRQ_INTERNAL_VSYNC_NEGATIVE_MSK (0x0040)

#define HAL_DISP_IRQ_INTERNAL_VDE_POSITIVE_BIT (0x0020)
#define HAL_DISP_IRQ_INTERNAL_VDE_POSITIVE_MSK (0x0020)

#define HAL_DISP_IRQ_INTERNAL_VDE_NEGATIVE_BIT (0x0010)
#define HAL_DISP_IRQ_INTERNAL_VDE_NEGATIVE_MSK (0x0010)

#define HAL_DISP_IRQ_VGA_HPD_MASK_REG  (REG_DISP_TOP_0_3B_L)
#define HAL_DISP_IRQ_VGA_HPD_FLAG_REG  (REG_DISP_TOP_0_3E_L)
#define HAL_DISP_IRQ_VGA_HPD_CLEAR_REG (REG_DISP_TOP_0_3D_L)

#define HAL_DISP_IRQ_VGA_HPD_ON_BIT (0x0004)
#define HAL_DISP_IRQ_VGA_HPD_ON_MSK (0x0004)

#define HAL_DISP_IRQ_VGA_HPD_OFF_BIT (0x0008)
#define HAL_DISP_IRQ_VGA_HPD_OFF_MSK (0x0008)

#define HAL_DISP_IRQ_FPLL_EN_REG          (REG_DISP_MOPG_BK02_3F_L)
#define HAL_DISP_IRQ_FPLL_EN_MSK(id)      ((id) == 0 ? 0x0001 : 0x0002)
#define HAL_DISP_IRQ_FPLL_AFF_REG         (REG_DISP_TOP_0_31_L)
#define HAL_DISP_IRQ_FPLL_AFF_MSK         (0x0003)
#define HAL_DISP_IRQ_FPLL_LOCK_REG        (REG_DISP_TOP_0_17_L)
#define HAL_DISP_IRQ_FPLL_LOCK_MSK        (0xC000)
#define HAL_DISP_IRQ_FPLL_PHASE_ERR_REG   (REG_DISP_TOP_0_18_L)
#define HAL_DISP_IRQ_FPLL_FREQ_ERR_REG    (REG_DISP_TOP_0_19_L)

#define HAL_DISP_IRQ_FPLL_AFF_ERR_BOUNDARY       5
#define HAL_DISP_IRQ_FPLL_UNLOCK_BOUNDARY        15
#define HAL_DISP_IRQ_FPLL_RST_BOUNDARY           30
#define HAL_DISP_IRQ_FPLL_STABLE_BOUNDARY        120

#define E_HAL_DISP_IRQ_TIMEZONE_TIMESTAMP_VSYNC_POSITIVE 0
#define E_HAL_DISP_IRQ_TIMEZONE_TIMESTAMP_VSYNC_NEGATIVE 1
#define E_HAL_DISP_IRQ_TIMEZONE_TIMESTAMP_VDE_POSITIVE   2
#define E_HAL_DISP_IRQ_TIMEZONE_TIMESTAMP_VDE_NEGATIVE   3

typedef struct
{
    u8 u8Aff_3_FrameCnt;
    u8 u8Aff_21_FrameCnt;
    u8 u8Unlock_4_FrameCnt;
    u8 u8Unlock_0_FrameCnt;
    u8 u8StableFrameCnt;
    u8 u8Aff_Err_FrameBoundary;
    u8 u8UnLock_FrameBoundary;
    unsigned char bDacEn;
    u8 u8DacRstCnt;
    u8 u8UnLockRstCnt;
    unsigned char bAffSyncRst;
    unsigned char bStable;
} HalDispIrqMonitorFPllConfig_t;

HalDispIrqTimeZoneStatus_t gstTimeZoneStatus[HAL_DISP_DEVICE_MAX] =
{
    {0, {0, 0, 0, 0}},
    {0, {0, 0, 0, 0}},
};

HalDispIrqMonitorFPllConfig_t gstMonitorPllConfig[HAL_DISP_DEVICE_MAX] =
{
    {0, 0, 0, 0, 0, HAL_DISP_IRQ_FPLL_AFF_ERR_BOUNDARY, HAL_DISP_IRQ_FPLL_UNLOCK_BOUNDARY, 1, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, HAL_DISP_IRQ_FPLL_AFF_ERR_BOUNDARY, HAL_DISP_IRQ_FPLL_UNLOCK_BOUNDARY, 1, 0, 0, 0, 0},
};

long unsigned int gu32VgaHpdIsrStatus = 0;

__inline void _HalDispIrqEnableIsr(HalDispIrqType_e enType, unsigned char *pbEn, long unsigned int u32Id)
{
    u16  u16Val, u16Msk;
    unsigned char bEnable = *pbEn;

    u16Val = 0;
    u16Msk = 0;

    DISP_DBG(DISP_DBG_LEVEL_IRQ, "%s %d, Type:%x, En:%d\n", __FUNCTION__, 150, enType, bEnable);
    if (enType & E_HAL_DISP_IRQ_TYPE_VSYNC)
    {
        u16Val |= bEnable ? 0 : HAL_DISP_IRQ_VSYNC_BIT;
        u16Msk |= HAL_DISP_IRQ_VSYNC_MSK;
    }

    if (enType & E_HAL_DISP_IRQ_TYPE_VDE)
    {
        u16Val |= bEnable ? 0 : HAL_DISP_IRQ_VDE_BIT;
        u16Msk |= HAL_DISP_IRQ_VDE_MSK;
    }

    W2BYTEMSK(HAL_DISP_IRQ_MASK_REG(u32Id), u16Val, u16Msk);
}

__inline void _HalDispIrqGetFlag(HalDispIrqType_e enType, long unsigned int *pu32Flag, long unsigned int u32Id)
{
    u16 u16Val, u16IrqMsk;

    *pu32Flag = 0;

    u16Val    = R2BYTE(HAL_DISP_IRQ_FLAG_REG(u32Id));
    u16IrqMsk = R2BYTE(HAL_DISP_IRQ_MASK_REG(u32Id));

    if (enType & E_HAL_DISP_IRQ_TYPE_VSYNC)
    {
        *pu32Flag |= (u16Val & HAL_DISP_IRQ_VSYNC_MSK) ? E_HAL_DISP_IRQ_TYPE_VSYNC : 0;
    }

    if (enType & E_HAL_DISP_IRQ_TYPE_VDE)
    {
        *pu32Flag |= (u16Val & HAL_DISP_IRQ_VDE_MSK) ? E_HAL_DISP_IRQ_TYPE_VDE : 0;
    }

    DISP_DBG(DISP_DBG_LEVEL_IRQ, "%s %d, enType:%x, Flag:%lx (%04x %04x)\n", __FUNCTION__, 187, enType, *pu32Flag,
             u16IrqMsk, u16Val);
}

__inline void _HalDispIrqClear(HalDispIrqType_e enType, long unsigned int u32Id)
{
    u16 u16Val, u16Msk;

    DISP_DBG(DISP_DBG_LEVEL_IRQ, "%s %d, enType:%x\n", __FUNCTION__, 195, enType);

    u16Val = 0;
    u16Msk = 0;
    if (enType & E_HAL_DISP_IRQ_TYPE_VSYNC)
    {
        u16Val |= HAL_DISP_IRQ_VSYNC_BIT;
        u16Msk |= HAL_DISP_IRQ_VSYNC_MSK;
    }

    if (enType & E_HAL_DISP_IRQ_TYPE_VDE)
    {
        u16Val |= HAL_DISP_IRQ_VDE_BIT;
        u16Msk |= HAL_DISP_IRQ_VDE_MSK;
    }

    W2BYTEMSK(HAL_DISP_IRQ_CLEAR_REG(u32Id), u16Val, u16Msk);
    W2BYTEMSK(HAL_DISP_IRQ_CLEAR_REG(u32Id), 0, u16Msk);
}

__inline void _HalDispIrqGetId(u8 *pu8Id, long unsigned int u32Id)
{
    *pu8Id = u32Id ? HAL_DISP_IRQ_ID_DEVICE_1 : HAL_DISP_IRQ_ID_DEVICE_0;
}

__inline void _HalDispIrqGetDmaIsrIdx(u8 *pu8Id, long unsigned int u32Id)
{
    *pu8Id = u32Id ? HAL_DISP_IRQ_ID_TIMEZONE_1 : HAL_DISP_IRQ_ID_TIMEZONE_0;
}

__inline void _HalDispIrqEnableDmaIsr(HalDispIrqType_e enType, unsigned char *pbEn, long unsigned int u32Id)
{
    u16  u16Val, u16Msk;
    unsigned char bEnable = *pbEn;

    u16Val = 0;
    u16Msk = 0;

    DISP_DBG(DISP_DBG_LEVEL_IRQ_DMA, "%s %d, Type:%x, En:%d\n", __FUNCTION__, 234, enType, bEnable);
    if (enType & E_HAL_DISP_IRQ_TYPE_DMA_ACTIVE_ON)
    {
        u16Val |= bEnable ? 0 : HAL_DISP_IRQ_DMA_ACTIVE_ON_BIT;
        u16Msk |= HAL_DISP_IRQ_DMA_ACTIVE_ON_MSK;
    }

    if (enType & E_HAL_DISP_IRQ_TYPE_DMA_ACTIVE_OFF)
    {
        u16Val |= bEnable ? 0 : HAL_DISP_IRQ_DMA_ACTIVE_OFF_BIT;
        u16Msk |= HAL_DISP_IRQ_DMA_ACTIVE_OFF_MSK;
    }

    W2BYTEMSK(HAL_DISP_IRQ_DMA_MASK_REG(u32Id), u16Val, u16Msk);
}

__inline void _HalDispIrqGetDmaFlag(HalDispIrqType_e enType, long unsigned int *pu32Flag, long unsigned int u32Id)
{
    u16 u16Val, u16IrqMsk;

    *pu32Flag = 0;

    u16Val    = R2BYTE(HAL_DISP_IRQ_DMA_FLAG_REG(u32Id));
    u16IrqMsk = R2BYTE(HAL_DISP_IRQ_DMA_MASK_REG(u32Id));

    DISP_DBG(DISP_DBG_LEVEL_IRQ_DMA, "%s %d, Id:%ld, enType:%x, Msk:%04x, Val:%04x \n", __FUNCTION__, 259, u32Id,
             enType, u16IrqMsk, u16Val);

    if (enType & E_HAL_DISP_IRQ_TYPE_DMA_ACTIVE_ON)
    {
        if (u16Val & HAL_DISP_IRQ_DMA_ACTIVE_ON_MSK)
        {
            *pu32Flag |= E_HAL_DISP_IRQ_TYPE_DMA_ACTIVE_ON;
        }
    }

    if (enType & E_HAL_DISP_IRQ_TYPE_DMA_ACTIVE_OFF)
    {
        if (u16Val & HAL_DISP_IRQ_DMA_ACTIVE_OFF_MSK)
        {
            *pu32Flag |= E_HAL_DISP_IRQ_TYPE_DMA_ACTIVE_OFF;
        }
    }
}

__inline void _HalDispIrqClearDma(HalDispIrqType_e enType, long unsigned int u32Id)
{
    u16 u16Val, u16Msk;

    DISP_DBG(DISP_DBG_LEVEL_IRQ_DMA, "%s %d, enType:%x\n", __FUNCTION__, 286, enType);

    u16Val = 0;
    u16Msk = 0;
    if (enType & E_HAL_DISP_IRQ_TYPE_DMA_ACTIVE_ON)
    {
        u16Val |= HAL_DISP_IRQ_DMA_ACTIVE_ON_BIT;
        u16Msk |= HAL_DISP_IRQ_DMA_ACTIVE_ON_MSK;
    }

    if (enType & E_HAL_DISP_IRQ_TYPE_DMA_ACTIVE_OFF)
    {
        u16Val |= HAL_DISP_IRQ_DMA_ACTIVE_OFF_BIT;
        u16Msk |= HAL_DISP_IRQ_DMA_ACTIVE_OFF_MSK;
    }

    W2BYTE(HAL_DISP_IRQ_DMA_CLEAR_REG(u32Id), u16Val);
}

__inline void _HalDispIrqSupportedTimeZoneIsr(unsigned char *pbSupported)
{
    *pbSupported = DISP_TIMEZONE_ISR_SUPPORT;
}

__inline void _HalDispIrqGetTimeZoneIsrIdx(u8 *pu8Id, long unsigned int u32Id)
{
    *pu8Id = u32Id ? HAL_DISP_IRQ_ID_TIMEZONE_1 : HAL_DISP_IRQ_ID_TIMEZONE_0;
}

__inline void _HalDispIrqEnableTimeZoneIsr(HalDispIrqType_e enType, unsigned char *pbEn, long unsigned int u32Id)
{
    u16  u16Val, u16Msk;
    unsigned char bEnable = *pbEn;
    u16Val       = 0;
    u16Msk       = 0;

    if (enType & E_HAL_DISP_IRQ_TYPE_TIMEZONE_VSYNC_POSITIVE)
    {
        u16Val |= bEnable ? 0 : HAL_DISP_IRQ_INTERNAL_VSYNC_POSITIVE_BIT;
        u16Msk |= HAL_DISP_IRQ_INTERNAL_VSYNC_POSITIVE_MSK;
    }

    if (enType & E_HAL_DISP_IRQ_TYPE_TIMEZONE_VSYNC_NEGATIVE)
    {
        u16Val |= bEnable ? 0 : HAL_DISP_IRQ_INTERNAL_VSYNC_NEGATIVE_BIT;
        u16Msk |= HAL_DISP_IRQ_INTERNAL_VSYNC_NEGATIVE_MSK;
    }

    if (enType & E_HAL_DISP_IRQ_TYPE_TIMEZONE_VDE_POSITIVE)
    {
        u16Val |= bEnable ? 0 : HAL_DISP_IRQ_INTERNAL_VDE_POSITIVE_BIT;
        u16Msk |= HAL_DISP_IRQ_INTERNAL_VDE_POSITIVE_MSK;
    }

    if (enType & E_HAL_DISP_IRQ_TYPE_TIMEZONE_VDE_NEGATIVE)
    {
        u16Val |= bEnable ? 0 : HAL_DISP_IRQ_INTERNAL_VDE_NEGATIVE_BIT;
        u16Msk |= HAL_DISP_IRQ_INTERNAL_VDE_NEGATIVE_MSK;
    }

    W2BYTEMSK(HAL_DISP_IRQ_INTERNAL_MASK_REG(u32Id), u16Val, u16Msk);
}

__inline void _HalDispIrqGetTimeZoneFlag(HalDispIrqType_e enType, long unsigned int *pu32Flag,
                                         HalDispUtilityCmdqContext_t *pstCmdqCtx)
{
    u16 u16Val, u16MskVal;
    u64 u64CurTime;

    u64CurTime = DrvDispOsGetSystemTimeStamp();
    u16Val     = R2BYTE(HAL_DISP_IRQ_INTERNAL_FLAG_REG(pstCmdqCtx->s32CmdqId));
    u16MskVal  = R2BYTE(HAL_DISP_IRQ_INTERNAL_MASK_REG(pstCmdqCtx->s32CmdqId));

    *pu32Flag = 0;

    if (enType & E_HAL_DISP_IRQ_TYPE_TIMEZONE_VSYNC_POSITIVE)
    {
        if (u16Val & HAL_DISP_IRQ_INTERNAL_VSYNC_POSITIVE_BIT)
        {
            *pu32Flag |= E_HAL_DISP_IRQ_TYPE_TIMEZONE_VSYNC_POSITIVE;
            gstTimeZoneStatus[pstCmdqCtx->s32CmdqId].u64TimeStamp[E_HAL_DISP_IRQ_TIMEZONE_TIMESTAMP_VSYNC_POSITIVE] =
                u64CurTime;
        }
    }

    if (enType & E_HAL_DISP_IRQ_TYPE_TIMEZONE_VSYNC_NEGATIVE)
    {
        if (u16Val & HAL_DISP_IRQ_INTERNAL_VSYNC_NEGATIVE_BIT)
        {
            *pu32Flag |= E_HAL_DISP_IRQ_TYPE_TIMEZONE_VSYNC_NEGATIVE;
            gstTimeZoneStatus[pstCmdqCtx->s32CmdqId].u64TimeStamp[E_HAL_DISP_IRQ_TIMEZONE_TIMESTAMP_VSYNC_NEGATIVE] =
                u64CurTime;
        }
    }

    if (enType & E_HAL_DISP_IRQ_TYPE_TIMEZONE_VDE_POSITIVE)
    {
        if (u16Val & HAL_DISP_IRQ_INTERNAL_VDE_POSITIVE_BIT)
        {
            *pu32Flag |= E_HAL_DISP_IRQ_TYPE_TIMEZONE_VDE_POSITIVE;
            gstTimeZoneStatus[pstCmdqCtx->s32CmdqId].u64TimeStamp[E_HAL_DISP_IRQ_TIMEZONE_TIMESTAMP_VDE_POSITIVE] =
                u64CurTime;
        }
    }

    if (enType & E_HAL_DISP_IRQ_TYPE_TIMEZONE_VDE_NEGATIVE)
    {
        if (u16Val & HAL_DISP_IRQ_INTERNAL_VDE_NEGATIVE_BIT)
        {
            u16                            u16DummyRegVal = HAL_DISP_IRQ_FPLL_EN_MSK(pstCmdqCtx->s32CmdqId);
            HalDispIrqMonitorFPllConfig_t *pstMonitorCfg  = &gstMonitorPllConfig[pstCmdqCtx->s32CmdqId];
            u16                            u16AffStatsus, u16LockStatus, u16PhaseErr, u16FreqErr;

            *pu32Flag |= E_HAL_DISP_IRQ_TYPE_TIMEZONE_VDE_NEGATIVE;
            gstTimeZoneStatus[pstCmdqCtx->s32CmdqId].u64TimeStamp[E_HAL_DISP_IRQ_TIMEZONE_TIMESTAMP_VDE_NEGATIVE] =
                u64CurTime;
            if (pstCmdqCtx->bEnSyncCnt)
            {
                HAL_DISP_UTILITY_CNT_ADD(pstCmdqCtx->u16SyncCnt, 1);
            }

            if (R2BYTE(HAL_DISP_IRQ_FPLL_EN_REG) & u16DummyRegVal)
            {
                u16AffStatsus = R2BYTE(HAL_DISP_IRQ_FPLL_AFF_REG) & HAL_DISP_IRQ_FPLL_AFF_MSK;
                u16LockStatus = R2BYTE(HAL_DISP_IRQ_FPLL_LOCK_REG) & HAL_DISP_IRQ_FPLL_LOCK_MSK;
                u16PhaseErr   = R2BYTE(HAL_DISP_IRQ_FPLL_PHASE_ERR_REG);
                u16FreqErr    = R2BYTE(HAL_DISP_IRQ_FPLL_FREQ_ERR_REG);

                if (pstMonitorCfg->bAffSyncRst)
                {
                    W2BYTE(REG_DISP_DAC_01_L, 0x0000);
                    W2BYTE(REG_DISP_TOP_0_15_L, 0x0001);
                    pstMonitorCfg->bAffSyncRst = 0;
                    DISP_DBG(DISP_DBG_LEVEL_IRQ_TIMEZONE, PRINT_GREEN "--- Clear Rst ----\n" PRINT_NONE);
                }

                W2BYTE(HAL_DISP_IRQ_FPLL_LOCK_REG, 0x4000);
                W2BYTE(REG_DISP_TOP_0_30_L, u16AffStatsus << 2);
                W2BYTE(REG_DISP_TOP_0_30_L, 0x0000);

                if (u16AffStatsus && u16LockStatus == 0x8000)
                {
                    pstMonitorCfg->u8Unlock_4_FrameCnt = 0;
                    pstMonitorCfg->u8Unlock_0_FrameCnt = 0;
                    pstMonitorCfg->u8StableFrameCnt    = 0;

                    if (u16AffStatsus == 0x03)
                    {
                        pstMonitorCfg->u8Aff_3_FrameCnt++;
                    }
                    else
                    {
                        pstMonitorCfg->u8Aff_21_FrameCnt++;
                    }

                    if (pstMonitorCfg->bDacEn
                        && (pstMonitorCfg->u8Aff_3_FrameCnt > pstMonitorCfg->u8Aff_Err_FrameBoundary
                            || pstMonitorCfg->u8Aff_21_FrameCnt > pstMonitorCfg->u8Aff_Err_FrameBoundary))
                    {
                        pstMonitorCfg->bDacEn = 0;
                        W2BYTE(REG_DISP_DAC_15_L, 0x0000);
                        W2BYTE(REG_PADTOP_77_L, 0x0000);
                        pstMonitorCfg->u8Aff_Err_FrameBoundary = HAL_DISP_IRQ_FPLL_RST_BOUNDARY;
                        DISP_DBG(DISP_DBG_LEVEL_IRQ_TIMEZONE,
                                 PRINT_GREEN "Aff3Cnt:%d Aff21Cnt:%d, Aff:%04x, Lock:%04x,Err(%04x, %04x)\n" PRINT_NONE,
                                 pstMonitorCfg->u8Aff_3_FrameCnt, pstMonitorCfg->u8Aff_21_FrameCnt, u16AffStatsus,
                                 u16LockStatus, u16PhaseErr, u16FreqErr);
                        DISP_DBG(DISP_DBG_LEVEL_IRQ_TIMEZONE, PRINT_GREEN "--- Aff Mute ----\n" PRINT_NONE);
                    }

                    if (pstMonitorCfg->u8Aff_3_FrameCnt > pstMonitorCfg->u8Aff_Err_FrameBoundary
                        || pstMonitorCfg->u8Aff_21_FrameCnt > pstMonitorCfg->u8Aff_Err_FrameBoundary)
                    {
                        DISP_DBG(DISP_DBG_LEVEL_IRQ_TIMEZONE,
                                 PRINT_GREEN "Aff3Cnt:%d Aff21Cnt:%d, Aff:%04x, Lock:%04x,Err(%04x, %04x)\n" PRINT_NONE,
                                 pstMonitorCfg->u8Aff_3_FrameCnt, pstMonitorCfg->u8Aff_21_FrameCnt, u16AffStatsus,
                                 u16LockStatus, u16PhaseErr, u16FreqErr);
                        DISP_DBG(DISP_DBG_LEVEL_IRQ_TIMEZONE, PRINT_GREEN "--- Aff Rst %d ----\n" PRINT_NONE,
                                 pstMonitorCfg->u8DacRstCnt);

                        W2BYTE(REG_DISP_DAC_01_L, 0x0001);

                        pstMonitorCfg->bAffSyncRst = 1;
                        pstMonitorCfg->u8DacRstCnt++;
                        pstMonitorCfg->u8Aff_3_FrameCnt        = 0;
                        pstMonitorCfg->u8Aff_21_FrameCnt       = 0;
                        pstMonitorCfg->u8Aff_Err_FrameBoundary = HAL_DISP_IRQ_FPLL_RST_BOUNDARY;
                        pstMonitorCfg->u8UnLock_FrameBoundary  = HAL_DISP_IRQ_FPLL_RST_BOUNDARY;
                    }
                }
                else if ((u16LockStatus & 0x4000) || u16LockStatus == 0x0000)
                {
                    if (u16LockStatus == 0x0000)
                    {
                        pstMonitorCfg->u8Unlock_0_FrameCnt++;
                    }
                    else
                    {
                        pstMonitorCfg->u8Unlock_4_FrameCnt++;
                    }

                    if (pstMonitorCfg->bDacEn
                        && (pstMonitorCfg->u8Unlock_4_FrameCnt > pstMonitorCfg->u8UnLock_FrameBoundary
                            || pstMonitorCfg->u8Unlock_0_FrameCnt > pstMonitorCfg->u8UnLock_FrameBoundary))
                    {
                        pstMonitorCfg->bDacEn = 0;
                        pstMonitorCfg->u8UnLock_FrameBoundary = HAL_DISP_IRQ_FPLL_RST_BOUNDARY;
                        DISP_DBG(DISP_DBG_LEVEL_IRQ_TIMEZONE,
                                 PRINT_GREEN "UnLock0Cnt:%d, UnLock4Cnt:%d, Aff3Cnt:%d Aff21Cnt:%d, Aff:%04x, "
                                             "Lock:%04x,Err(%04x, %04x)\n" PRINT_NONE,
                                 pstMonitorCfg->u8Unlock_0_FrameCnt, pstMonitorCfg->u8Unlock_4_FrameCnt,
                                 pstMonitorCfg->u8Aff_3_FrameCnt, pstMonitorCfg->u8Aff_21_FrameCnt, u16AffStatsus,
                                 u16LockStatus, u16PhaseErr, u16FreqErr);
                        DISP_DBG(DISP_DBG_LEVEL_IRQ_TIMEZONE, PRINT_GREEN "--- UNLOCK Mute ----\n" PRINT_NONE);
                    }

                    if (pstMonitorCfg->u8Unlock_0_FrameCnt > pstMonitorCfg->u8UnLock_FrameBoundary)
                    {
                        DISP_DBG(DISP_DBG_LEVEL_IRQ_TIMEZONE,
                                 PRINT_GREEN "UnLock0Cnt:%d, UnLock4Cnt:%d, Aff3Cnt:%d Aff21Cnt:%d, Aff:%04x, "
                                             "Lock:%04x,Err(%04x, %04x)\n" PRINT_NONE,
                                 pstMonitorCfg->u8Unlock_0_FrameCnt, pstMonitorCfg->u8Unlock_4_FrameCnt,
                                 pstMonitorCfg->u8Aff_3_FrameCnt, pstMonitorCfg->u8Aff_21_FrameCnt, u16AffStatsus,
                                 u16LockStatus, u16PhaseErr, u16FreqErr);
                        DISP_DBG(DISP_DBG_LEVEL_IRQ_TIMEZONE, PRINT_GREEN "--- UnLock Rst %d ----\n" PRINT_NONE,
                                 pstMonitorCfg->u8UnLockRstCnt);

                        pstMonitorCfg->bAffSyncRst            = 1;
                        pstMonitorCfg->u8Unlock_4_FrameCnt    = 0;
                        pstMonitorCfg->u8Unlock_0_FrameCnt    = 0;
                        pstMonitorCfg->u8UnLock_FrameBoundary = HAL_DISP_IRQ_FPLL_RST_BOUNDARY;
                        pstMonitorCfg->u8UnLockRstCnt++;
                    }

                    pstMonitorCfg->u8StableFrameCnt        = 0;
                    pstMonitorCfg->u8Aff_3_FrameCnt        = 0;
                    pstMonitorCfg->u8Aff_21_FrameCnt       = 0;
                    pstMonitorCfg->u8Aff_Err_FrameBoundary = HAL_DISP_IRQ_FPLL_RST_BOUNDARY;
                }
                else
                {
                    pstMonitorCfg->u8StableFrameCnt++;
                    if (pstMonitorCfg->u8StableFrameCnt > HAL_DISP_IRQ_FPLL_STABLE_BOUNDARY)
                    {
                        if (pstMonitorCfg->u8Aff_3_FrameCnt || pstMonitorCfg->u8Aff_21_FrameCnt
                            || pstMonitorCfg->u8Unlock_0_FrameCnt || pstMonitorCfg->u8Unlock_4_FrameCnt)
                        {
                            DISP_DBG(DISP_DBG_LEVEL_IRQ_TIMEZONE,
                                     PRINT_GREEN "STABLE::Aff3Cnt:%d Aff21Cnt:%d, UnLock0Cnt:%d, Unlock4Cnt:%d, "
                                                 "Aff:%04x, Lock:%04x,Err(%04x, %04x)\n" PRINT_NONE,
                                     pstMonitorCfg->u8Aff_3_FrameCnt, pstMonitorCfg->u8Aff_21_FrameCnt,
                                     pstMonitorCfg->u8Unlock_0_FrameCnt, pstMonitorCfg->u8Unlock_4_FrameCnt,
                                     u16AffStatsus, u16LockStatus, u16PhaseErr, u16FreqErr);
                        }

                        pstMonitorCfg->u8Aff_3_FrameCnt        = 0;
                        pstMonitorCfg->u8Aff_21_FrameCnt       = 0;
                        pstMonitorCfg->u8Unlock_0_FrameCnt     = 0;
                        pstMonitorCfg->u8Unlock_4_FrameCnt     = 0;
                        pstMonitorCfg->u8StableFrameCnt        = 0;
                        pstMonitorCfg->u8Aff_Err_FrameBoundary = HAL_DISP_IRQ_FPLL_AFF_ERR_BOUNDARY;
                        pstMonitorCfg->u8UnLock_FrameBoundary  = HAL_DISP_IRQ_FPLL_UNLOCK_BOUNDARY;
                        pstMonitorCfg->bStable                 = 1;
                        if (!pstMonitorCfg->bDacEn)
                        {
                            if (pstMonitorCfg->u8DacRstCnt)
                            {
                                W2BYTE(REG_DISP_TOP_0_30_L, 0x0002);
                            }

                            W2BYTE(REG_DISP_DAC_15_L, 0x0007);
                            W2BYTE(REG_PADTOP_77_L, 0x0300);
                            pstMonitorCfg->bDacEn = 1;
                            DISP_DBG(DISP_DBG_LEVEL_IRQ_TIMEZONE, PRINT_GREEN "--- Stable UnMute ----\n" PRINT_NONE);
                        }
                    }
                }

                if (!pstMonitorCfg->bStable)
                {
                    u16 u16DacClk   = R2BYTE(REG_CHIPTOP_71_L);
                    long unsigned int u32DacClk   = u16DacClk * 12000 / 1000 * 8;
                    long unsigned int u32DcFpllRd = (R2BYTE(REG_DISP_DAC_04_L) << 16) | R2BYTE(REG_DISP_DAC_03_L);

                    DISP_DBG(DISP_DBG_LEVEL_IRQ_TIMEZONE,
                             PRINT_GREEN "Aff:%04x, Lock:%04x,Err(%04x, %04x), Dclk:%d, DacSyn:%08x\n" PRINT_NONE,
                             u16AffStatsus, u16LockStatus, u16PhaseErr, u16FreqErr, u32DacClk, u32DcFpllRd);
                }
            }
            else
            {
                if (pstMonitorCfg->u8Aff_3_FrameCnt || pstMonitorCfg->u8Unlock_0_FrameCnt
                    || pstMonitorCfg->u8Unlock_4_FrameCnt || pstMonitorCfg->u8StableFrameCnt)
                {
                    DISP_DBG(DISP_DBG_LEVEL_IRQ_TIMEZONE, PRINT_GREEN "~~ P-END (%d)~~\n" PRINT_NONE,
                             pstCmdqCtx->s32CmdqId);
                }

                if (!pstMonitorCfg->bDacEn)
                {
                    pstMonitorCfg->bDacEn = 1;
                }

                pstMonitorCfg->u8Aff_3_FrameCnt        = 0;
                pstMonitorCfg->u8Aff_21_FrameCnt       = 0;
                pstMonitorCfg->u8Unlock_0_FrameCnt     = 0;
                pstMonitorCfg->u8Unlock_4_FrameCnt     = 0;
                pstMonitorCfg->u8Aff_Err_FrameBoundary = HAL_DISP_IRQ_FPLL_AFF_ERR_BOUNDARY;
                pstMonitorCfg->u8UnLock_FrameBoundary  = HAL_DISP_IRQ_FPLL_UNLOCK_BOUNDARY;
                pstMonitorCfg->u8StableFrameCnt        = 0;
                pstMonitorCfg->u8DacRstCnt             = 0;
                pstMonitorCfg->u8UnLockRstCnt          = 0;
                pstMonitorCfg->bStable                 = 0;
            }
        }
    }

    gstTimeZoneStatus[pstCmdqCtx->s32CmdqId].u32IrqFlags = *pu32Flag;
}

__inline void _HalDispIrqClearTimeZone(HalDispIrqType_e enType, long unsigned int u32Id)
{
    u16 u16Val, u16Msk;

    u16Val = 0;
    u16Msk = 0;

    if (enType & E_HAL_DISP_IRQ_TYPE_TIMEZONE_VSYNC_POSITIVE)
    {
        u16Val |= HAL_DISP_IRQ_INTERNAL_VSYNC_POSITIVE_BIT;
        u16Msk |= HAL_DISP_IRQ_INTERNAL_VSYNC_POSITIVE_MSK;
    }

    if (enType & E_HAL_DISP_IRQ_TYPE_TIMEZONE_VSYNC_NEGATIVE)
    {
        u16Val |= HAL_DISP_IRQ_INTERNAL_VSYNC_NEGATIVE_BIT;
        u16Msk |= HAL_DISP_IRQ_INTERNAL_VSYNC_NEGATIVE_MSK;
    }

    if (enType & E_HAL_DISP_IRQ_TYPE_TIMEZONE_VDE_POSITIVE)
    {
        u16Val |= HAL_DISP_IRQ_INTERNAL_VDE_POSITIVE_BIT;
        u16Msk |= HAL_DISP_IRQ_INTERNAL_VDE_POSITIVE_MSK;
    }

    if (enType & E_HAL_DISP_IRQ_TYPE_TIMEZONE_VDE_NEGATIVE)
    {
        u16Val |= HAL_DISP_IRQ_INTERNAL_VDE_NEGATIVE_BIT;
        u16Msk |= HAL_DISP_IRQ_INTERNAL_VDE_NEGATIVE_MSK;
    }

    W2BYTE(HAL_DISP_IRQ_INTERNAL_CLEAR_REG(u32Id), u16Val);
}

__inline void _HalDispIrqGetTimeZoneStatus(HalDispIrqType_e enType, HalDispIrqTimeZoneStatus_t *pstStatus, long unsigned int u32Id)
{
    memcpy(pstStatus, &gstTimeZoneStatus[u32Id], sizeof(HalDispIrqTimeZoneStatus_t));
}

__inline void _HalDispIrqSupportedVgaHpdIsr(unsigned char *pbSupported)
{
    *pbSupported = DISP_VGA_HPD_ISR_SUPPORT;
}

__inline void _HalDispIrqGetVgaHpdIsrIdx(u8 *pu8Id)
{
    *pu8Id = HAL_DISP_IRQ_ID_VGAHPD;
}

__inline void _HalDispIrqEnableVgaHpdIsr(HalDispIrqType_e enType, unsigned char *pbEn)
{
    u16  u16Val, u16Msk;
    unsigned char bEnable = *pbEn;
    u16Val       = 0;
    u16Msk       = 0;

    if (enType & E_HAL_DISP_IRQ_TYPE_VGA_HPD_ON)
    {
        u16Val |= bEnable ? 0 : HAL_DISP_IRQ_VGA_HPD_ON_BIT;
        u16Msk |= HAL_DISP_IRQ_VGA_HPD_ON_MSK;
    }

    if (enType & E_HAL_DISP_IRQ_TYPE_VGA_HPD_OFF)
    {
        u16Val |= bEnable ? 0 : HAL_DISP_IRQ_VGA_HPD_OFF_BIT;
        u16Msk |= HAL_DISP_IRQ_VGA_HPD_OFF_MSK;
    }

    W2BYTEMSK(HAL_DISP_IRQ_VGA_HPD_MASK_REG, u16Val, u16Msk);
}

__inline void _HalDispIrqGetVgaHpdFlag(HalDispIrqType_e enType, long unsigned int *pu32Flag)
{
    u16 u16Val;

    *pu32Flag = 0;

    u16Val = R2BYTE(HAL_DISP_IRQ_VGA_HPD_FLAG_REG);

    if (enType & E_HAL_DISP_IRQ_TYPE_VGA_HPD_ON)
    {
        *pu32Flag |= (u16Val & HAL_DISP_IRQ_VGA_HPD_ON_MSK) ? E_HAL_DISP_IRQ_TYPE_VGA_HPD_ON : 0;
    }

    if (enType & E_HAL_DISP_IRQ_TYPE_VGA_HPD_OFF)
    {
        *pu32Flag |= (u16Val & HAL_DISP_IRQ_VGA_HPD_OFF_BIT) ? E_HAL_DISP_IRQ_TYPE_VGA_HPD_OFF : 0;
    }

    gu32VgaHpdIsrStatus = *pu32Flag;
}

__inline void _HalDispIrqClearVgaHpd(HalDispIrqType_e enType)
{
    u16 u16Val, u16Msk;

    DISP_DBG(DISP_DBG_LEVEL_IRQ_VGA_HPD, "%s %d, enType:%x\n", __FUNCTION__, 734, enType);

    u16Val = 0;
    u16Msk = 0;

    if (enType & E_HAL_DISP_IRQ_TYPE_VGA_HPD_ON)
    {
        u16Val |= HAL_DISP_IRQ_VGA_HPD_ON_BIT;
        u16Msk |= HAL_DISP_IRQ_VGA_HPD_ON_MSK;
    }

    if (enType & E_HAL_DISP_IRQ_TYPE_VGA_HPD_OFF)
    {
        u16Val |= HAL_DISP_IRQ_VGA_HPD_OFF_BIT;
        u16Msk |= HAL_DISP_IRQ_VGA_HPD_OFF_MSK;
    }

    W2BYTEMSK(HAL_DISP_IRQ_VGA_HPD_CLEAR_REG, u16Val, u16Msk);
}

__inline void _HalDispIrqGetVgaHpdIsrStatus(long unsigned int *pu32Status)
{
    *pu32Status = gu32VgaHpdIsrStatus;
}

unsigned char HalDispIrqIoCtl(HalDispIrqIoctlConfig_t *pCfg)
{
    unsigned char                         bRet          = 1;
    DrvDispCtxConfig_t *         pstDispCtx    = NULL;
    DrvDispCtxDeviceContain_t *  pstDevContain = NULL;
    DrvDispCtxDmaContain_t *     pstDmaContain = NULL;
    HalDispUtilityCmdqContext_t *pstCmdqCtx    = NULL;

    pstDispCtx = (DrvDispCtxConfig_t *)pCfg->pDispCtx;

    if (pstDispCtx == NULL)
    {
        DISP_ERR("%s %d, Null DispCtx\n", __FUNCTION__, 776);
        return 0;
    }

    if (pstDispCtx->enCtxType == E_DISP_CTX_TYPE_DEVICE)
    {
        pstDevContain = pstDispCtx->pstCtxContain->pstDevContain[pstDispCtx->u32Idx];

        DISP_DBG(DISP_DBG_LEVEL_IRQ, "%s %d, CtxId:%ld, DevId:%ld, Ioctl:%s, IrqType:%s\n", __FUNCTION__, 784,
                 pstDispCtx->u32Idx, pstDevContain->u32DevId, PARSING_HAL_IRQ_IOCTL(pCfg->enIoctlType),
                 PARSING_HAL_IRQ_TYPE(pCfg->enIrqType));
    }
    else
    {
        pstDmaContain = pstDispCtx->pstCtxContain->pstDmaContain[pstDispCtx->u32Idx];

        if (pstDmaContain->pSrcDevContain == NULL)
        {
            DISP_ERR("%s %d, Dma No Bind Src Device\n", __FUNCTION__, 796);
            return 0;
        }
        else
        {
            pstDevContain = (DrvDispCtxDeviceContain_t *)pstDmaContain->pSrcDevContain;
            DISP_DBG(DISP_DBG_LEVEL_IRQ_DMA, "%s %d, CtxId:%ld, DmaId:%ld, Ioctl:%s, IrqType:%s\n", __FUNCTION__,
                     802, pstDispCtx->u32Idx, pstDmaContain->u32DmaId, PARSING_HAL_IRQ_IOCTL(pCfg->enIoctlType),
                     PARSING_HAL_IRQ_TYPE(pCfg->enIrqType));
        }
    }

    switch (pCfg->enIoctlType)
    {
        case E_HAL_DISP_IRQ_IOCTL_ENABLE:
            _HalDispIrqEnableIsr(pCfg->enIrqType, (unsigned char *)pCfg->pParam, pstDevContain->u32DevId);
            break;

        case E_HAL_DISP_IRQ_IOCTL_GET_FLAG:
            _HalDispIrqGetFlag(pCfg->enIrqType, (long unsigned int *)pCfg->pParam, pstDevContain->u32DevId);
            break;

        case E_HAL_DISP_IRQ_IOCTL_CLEAR:
            _HalDispIrqClear(pCfg->enIrqType, pstDevContain->u32DevId);
            break;

        case E_HAL_DISP_IRQ_IOCTL_GET_ID:
            _HalDispIrqGetId((u8 *)pCfg->pParam, pstDevContain->u32DevId);
            break;

        case E_HAL_DISP_IRQ_IOCTL_DMA_ENABLE:
            _HalDispIrqEnableDmaIsr(pCfg->enIrqType, (unsigned char *)pCfg->pParam, pstDevContain->u32DevId);
            break;

        case E_HAL_DISP_IRQ_IOCTL_DMA_GET_FLAG:
            _HalDispIrqGetDmaFlag(pCfg->enIrqType, (long unsigned int *)pCfg->pParam, pstDevContain->u32DevId);
            break;

        case E_HAL_DISP_IRQ_IOCTL_DMA_CLEAR:
            _HalDispIrqClearDma(pCfg->enIrqType, pstDevContain->u32DevId);
            break;

        case E_HAL_DISP_IRQ_IOCTL_DMA_GET_ID:
            _HalDispIrqGetDmaIsrIdx((u8 *)pCfg->pParam, pstDevContain->u32DevId);
            break;

        case E_HAL_DISP_IRQ_IOCTL_TIMEZONE_SUPPORTED:
            _HalDispIrqSupportedTimeZoneIsr((unsigned char *)pCfg->pParam);
            break;

        case E_HAL_DISP_IRQ_IOCTL_TIMEZONE_GET_ID:
            _HalDispIrqGetTimeZoneIsrIdx((u8 *)pCfg->pParam, pstDevContain->u32DevId);
            break;

        case E_HAL_DISP_IRQ_IOCTL_TIMEZONE_ENABLE:
            _HalDispIrqEnableTimeZoneIsr(pCfg->enIrqType, (unsigned char *)pCfg->pParam, pstDevContain->u32DevId);
            break;

        case E_HAL_DISP_IRQ_IOCTL_TIMEZONE_GET_FLAG:
            pstCmdqCtx = (HalDispUtilityCmdqContext_t *)pstDispCtx->pstCtxContain->pstHalHwContain
                             ->pvCmdqCtx[pstDevContain->u32DevId ? 1 : 0];
            _HalDispIrqGetTimeZoneFlag(pCfg->enIrqType, (long unsigned int *)pCfg->pParam, pstCmdqCtx);
            break;

        case E_HAL_DISP_IRQ_IOCTL_TIMEZONE_GET_STATUS:
            _HalDispIrqGetTimeZoneStatus(pCfg->enIrqType, (HalDispIrqTimeZoneStatus_t *)pCfg->pParam,
                                         pstDevContain->u32DevId);
            break;

        case E_HAL_DISP_IRQ_IOCTL_TIMEZONE_CLEAR:
            _HalDispIrqClearTimeZone(pCfg->enIrqType, pstDevContain->u32DevId);
            break;

        case E_HAL_DISP_IRQ_IOCTL_VGA_HPD_SUPPORTED:
            _HalDispIrqSupportedVgaHpdIsr((unsigned char *)pCfg->pParam);
            break;

        case E_HAL_DISP_IRQ_IOCTL_VGA_HPD_GET_ID:
            _HalDispIrqGetVgaHpdIsrIdx((u8 *)pCfg->pParam);
            break;

        case E_HAL_DISP_IRQ_IOCTL_VGA_HPD_ENABLE:
            _HalDispIrqEnableVgaHpdIsr(pCfg->enIrqType, (unsigned char *)pCfg->pParam);
            break;

        case E_HAL_DISP_IRQ_IOCTL_VGA_HPD_GET_FLAG:
            _HalDispIrqGetVgaHpdFlag(pCfg->enIrqType, (long unsigned int *)pCfg->pParam);
            break;

        case E_HAL_DISP_IRQ_IOCTL_VGA_HPD_CLEAR:
            _HalDispIrqClearVgaHpd(pCfg->enIrqType);
            break;

        case E_HAL_DISP_IRQ_IOCTL_VGA_HPD_GET_STATUS:
            _HalDispIrqGetVgaHpdIsrStatus((long unsigned int *)pCfg->pParam);
            break;

        default:
            bRet = 0;
            DISP_ERR("%s %d, UnKnown Irq Iocl:%d\n", __FUNCTION__, 895, pCfg->enIoctlType);
            break;
    }
    return bRet;
}

void HalDispIrqSetDacEn(u8 u8Val)
{
    W2BYTEMSK(REG_DISP_DAC_15_L, u8Val ? 0x0007 : 0x0000, 0x0007);
}
