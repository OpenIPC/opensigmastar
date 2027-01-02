#include "drv_miu.h"
#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_scl_datatype.h"
#include "internal/kernel/mi_common_internal.h"
#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal.h"
#include "mhal_cmdq.h"
#include "../../mi_scl_impl_datatype.h"
#include "../../mi_scl_local.h"
#include "hal_scl_chip.h"
#include "hal_scl_dip.h"
#include "hal_scl_irq.h"
#include "hal_scl_platform.h"
#include "hal_scl_utility.h"

#define CHIP_WDMA_REG(enPortId, u16Plane, u32Ofst)                      \
    ((((enPortId) == E_MHAL_SCL_OUTPUT_PORT0)   ? (0x125300 + (u32Ofst)) \
      : ((enPortId) == E_MHAL_SCL_OUTPUT_PORT1) ? (0x125400 + (u32Ofst)) \
      : ((enPortId) == E_MHAL_SCL_OUTPUT_PORT2) ? (0x125500 + (u32Ofst)) \
      : ((enPortId) == E_MHAL_SCL_OUTPUT_PORT3) ? (0x125600 + (u32Ofst)) \
      : ((enPortId) == E_MHAL_SCL_OUTPUT_PORT4) ? (0x125800 + (u32Ofst)) \
      : ((enPortId) == E_MHAL_SCL_OUTPUT_PORT5) ? (0x125900 + (u32Ofst)) \
      : ((enPortId) == E_MHAL_SCL_OUTPUT_PORT6) ? (0x125A00 + (u32Ofst)) \
      : ((enPortId) == E_MHAL_SCL_OUTPUT_PORT7) ? (0x125B00 + (u32Ofst)) \
                                                : (0x125300 + (u32Ofst))) \
     + (u16Plane)*0x40)
#define CHIP_RDMA_REG(u16Plane, u32Ofst) (0x125100 + (u32Ofst) + (u16Plane)*0x40)
#define CHIP_DMA_REG(enPortId, u16Plane, u32Ofst)                            \
    (((enPortId) == E_MHAL_SCL_INPUT_PORT) ? CHIP_RDMA_REG(u16Plane, u32Ofst) \
                                           : CHIP_WDMA_REG(enPortId, u16Plane, u32Ofst))
#define CHIP_PAT_REG(u32Reg) _HAL_SCL_CHIP_GetPatRegSettingMap(u32Reg, pstCtx->stHalTopRes.eHalInMode)
#define CHIP_FENCE_REG(eInMode)                              \
    (((eInMode) == E_HAL_SCL_COMMON_INMODE_ISP)    ? 0x121EB0 \
     : ((eInMode) == E_HAL_SCL_COMMON_INMODE_VIF)  ? 0x121FB0 \
     : ((eInMode) == E_HAL_SCL_COMMON_INMODE_RDMA) ? 0x1220B0 \
                                                   : 0)

static void _HAL_SCL_CHIP_SetAllWdmaCscY2RModeEn(MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx);
static void _HAL_SCL_CHIP_SetIfcSize(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx);
static void _HAL_SCL_CHIP_SetLdcHandShakeConfig(MI_SCL_IMPL_ChnRes_t *pstCtx);
static void _HAL_SCL_CHIP_SetRingBufMode(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);
static void _HAL_SCL_CHIP_SetRingHoldExtMode(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx);
static void _HAL_SCL_CHIP_SetRingEn(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd);
static void _HAL_SCL_CHIP_SetReqNumCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx);

static void _HAL_SCL_CHIP_SetCropCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx);
static void _HAL_SCL_CHIP_SetHvspCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx);

typedef enum
{
    E_HAL_SCL_CHIP_HVSP_COLOR_Y = 0,
    E_HAL_SCL_CHIP_HVSP_COLOR_C = 1,
    E_HAL_SCL_CHIP_HVSP_COLOR_MAX = 2,
} HAL_SCL_CHIP_HvspColorType_e;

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

static void _HAL_SCL_CHIP_Get128BitsDiv(MI_SYS_PixelFormat_e enFmt, MI_U8 u8PlaneId, MI_U16 *pu16DivW, MI_U16 *pu16DivH)
{
    switch (enFmt)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
        case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
        case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
        case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
            *pu16DivW = u8PlaneId == 0 ? 8 : 0;
            *pu16DivH = u8PlaneId == 0 ? 1 : 0;
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
            *pu16DivW = u8PlaneId <= 3 ? 16 : 0;
            *pu16DivH = u8PlaneId <= 3 ? 1 : 0;
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
            *pu16DivW = u8PlaneId == 0 ? 16 : u8PlaneId <= 2 ? 32 : 0;
            *pu16DivH = u8PlaneId <= 2 ? 1 : 0;
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
        case E_MI_SYS_PIXEL_FRAME_YUV_TILE_420:
        case E_MI_SYS_PIXEL_FRAME_GRAY8:
            *pu16DivW = u8PlaneId <= 3 ? 16 : 0;
            *pu16DivH = u8PlaneId > 3 ? 0 : u8PlaneId & 1 ? 2 : 1;
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
            *pu16DivW = u8PlaneId == 0 ? 16 : u8PlaneId <= 2 ? 32 : 0;
            *pu16DivH = u8PlaneId == 0 ? 1 : u8PlaneId <= 2 ? 2 : 0;
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
        case E_MI_SYS_PIXEL_FRAME_ABGR8888:
        case E_MI_SYS_PIXEL_FRAME_BGRA8888:
            *pu16DivW = u8PlaneId == 0 ? 4 : 0;
            *pu16DivH = u8PlaneId == 0 ? 1 : 0;
            break;
        default:
            *pu16DivW = 0;
            *pu16DivH = 0;
            break;
    }
}

static void _HAL_SCL_CHIP_SetVencLock(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    HAL_SCL_UTILITY_W2BMsk(enPortId * 0x100 + 0x121508,(u16)bEn,3,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU) ;
}

static MI_BOOL _HAL_SCL_CHIP_GetVencLock(MHalVpeDmaPort_e enPortId, MI_U8 *pu8LockFlag)
{
    u32 uVar1;

    uVar1 = (u32)(*(volatile u16 *)0xFD242240);
    *pu8LockFlag = (u8)((uVar1 << 0x14) >> 0x1c);
    return (uVar1 & 0xfff) >> 8 != enPortId;
}

static void _HAL_SCL_CHIP_SetJpeLock(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U16 u16Val;

    u16Val = 0;
    if (bEn != 0)
        u16Val = (MI_U16)(1 << (pstCtx->astHalPipeRes[enPortId].stAttr.eEncDevNum & 0xff));
    HAL_SCL_UTILITY_W2BMsk(enPortId * 0x100 + 0x121506,u16Val,3,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
}

static MI_BOOL _HAL_SCL_CHIP_GetJpeLock(MHalVpeDmaPort_e enPortId, MI_U8 *pu8LockFlag, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U32             u32Reg = 0;
    MI_U16             u16Sft = 0;
    MI_U16             u16Msk = 0;
    MHalSclEncDevice_e enDev  = pstCtx->astHalPipeRes[enPortId].stAttr.eEncDevNum;
    MI_BOOL            bIsLocked;

    if (enDev == E_MHAL_SCL_ENC_DEVICE_0)
    {
        u32Reg = 0x121120;
        u16Sft = 0;
        u16Msk = 0xF;
    }
    *pu8LockFlag = (HAL_SCL_UTILITY_RIU(u32Reg) & u16Msk) >> u16Sft;
    bIsLocked    = (*pu8LockFlag != enPortId);
    return bIsLocked;
}

static void _HAL_SCL_CHIP_SetLdcLock(MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    if (pstCtx->astHalPipeRes[10].stAttr.eEncDevNum == E_MHAL_SCL_ENC_DEVICE_0)
    {
        if (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
            HAL_SCL_UTILITY_W2BMsk(0x12112c,(u16)bEn,1,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    }
    else
        DBG_ERR(613, "Error DevNum [%d]\n", pstCtx->astHalPipeRes[10].stAttr.eEncDevNum);
}

static MI_BOOL _HAL_SCL_CHIP_GetLdcLock(MI_U8 *pu8LockFlag, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    u32 uVar1;

    if (pstCtx->astHalPipeRes[10].stAttr.eEncDevNum == E_MHAL_SCL_ENC_DEVICE_0)
    {
        uVar1 = (u32)(*(volatile u16 *)0xFD242258);
        *pu8LockFlag = (u8)((uVar1 << 0x1a) >> 0x1e);
        if (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
            return (uVar1 & 0x3f) >> 4 != 0;
    }
    return 1;
}

static void _HAL_SCL_CHIP_GetHandshakeCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U8 u8LockFlag = 0;

    if (enPortId == E_MHAL_SCL_INPUT_PORT)
    {
        if (pstCtx->astHalPipeRes[10].stAttr.eWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_HW_AUTOSYNC)
        {
            _HAL_SCL_CHIP_SetLdcLock(1,pstCtx);
            _HAL_SCL_CHIP_GetLdcLock(&u8LockFlag,pstCtx);
        }
        else
            _HAL_SCL_CHIP_SetLdcLock(0,pstCtx);
    }
    else
    {
        if (pstCtx->astHalPipeRes[enPortId].stAttr.eWdmaType - E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_DUAL < 2)
        {
            _HAL_SCL_CHIP_SetVencLock(enPortId,1,pstCtx);
            _HAL_SCL_CHIP_GetVencLock(enPortId,&u8LockFlag);
        }
        else
            _HAL_SCL_CHIP_SetVencLock(enPortId,0,pstCtx);
        if (pstCtx->astHalPipeRes[enPortId].stAttr.eWdmaType - E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_IMI < 3)
        {
            _HAL_SCL_CHIP_SetJpeLock(enPortId,1,pstCtx);
            _HAL_SCL_CHIP_GetJpeLock(enPortId,&u8LockFlag,pstCtx);
        }
        else
            _HAL_SCL_CHIP_SetJpeLock(enPortId,0,pstCtx);
    }
}

static void _HAL_SCL_CHIP_GetProcessCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    _HAL_SCL_CHIP_GetHandshakeCfg(enPortId,pstCtx);
}

static void _HAL_SCL_CHIP_SetBindMux(MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U16 u16Val;
    HAL_SCL_COMMON_InModeType_e HVar1;
    MI_U16 u16Mask;
    u32 uVar2;

    uVar2 = 0;
    do
    {
        if ((1 << (uVar2 & 0xff) & pstCtx->stHalTopRes.eOutMode) != E_MHAL_SCL_OUTPUT_MODE_INVALID)
        {
            HVar1 = pstCtx->stHalTopRes.eHalInMode;
            if (uVar2 == 0)
            {
                if (HVar1 == E_HAL_SCL_COMMON_INMODE_ISP)
                {
                    u16Val = 0;
                }
                else
                {
                    u16Val = 1;
                    if (HVar1 != E_HAL_SCL_COMMON_INMODE_VIF)
                    {
                        if (HVar1 == E_HAL_SCL_COMMON_INMODE_RDMA)
                        {
                            u16Val = 4;
                        }
                        else
                            u16Val = 0;
                    }
                }
                u16Mask = 0xf;
            }
            else if (uVar2 == 1)
            {
                u16Val = 0;
                if (HVar1 != E_HAL_SCL_COMMON_INMODE_ISP)
                {
                    if (HVar1 == E_HAL_SCL_COMMON_INMODE_VIF)
                    {
                        u16Val = 0x10;
                    }
                    else if (HVar1 == E_HAL_SCL_COMMON_INMODE_RDMA)
                    {
                        u16Val = 0x40;
                    }
                    else
                        u16Val = 0;
                }
                u16Mask = 0xf0;
            }
            else
            {
                u16Val = 0;
                if (HVar1 != E_HAL_SCL_COMMON_INMODE_ISP)
                {
                    if (HVar1 == E_HAL_SCL_COMMON_INMODE_VIF)
                    {
                        u16Val = 0x100;
                    }
                    else if (HVar1 == E_HAL_SCL_COMMON_INMODE_RDMA)
                    {
                        u16Val = 0x400;
                    }
                    else
                        u16Val = 0;
                }
                u16Mask = 0xf00;
            }
            HAL_SCL_UTILITY_W2BMsk(0x12101a,u16Val,u16Mask,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        }
        uVar2 = uVar2 + 1;
    } while (uVar2 != 3);
}

static void _HAL_SCL_CHIP_SetHvspFilterTbl(MI_U16 u16Port, HAL_SCL_CHIP_HvspSramDumpType_e enType, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    u8 bVar1;
    u16 u16Val;
    u16 u16Val_00;
    int iVar2;
    int iVar3;
    MI_U32 u32Reg;
    int iVar4;
    int iVar5;
    MI_U16 local_34;

    u32Reg = (u32)u16Port * 0x100 + 0x121e82;
    if (enType < E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_H)
    {
        iVar2 = 0;
    }
    else
        iVar2 = 0x40;
    iVar5 = (u32)u16Port * 0x100;
    HAL_SCL_UTILITY_W2BMsk(u32Reg,1,1,pstCtx,enRegMd);
    iVar3 = 0;
    iVar4 = 0;
    do
    {
        local_34 = (MI_U16)(iVar2 + iVar4);
        HAL_SCL_UTILITY_W2BMsk(iVar5 + 0x121e84,local_34,0xff,pstCtx,enRegMd);
        u16Val = (((u32)(u8)(*(u8 *)((int)g_stSclModRes.apvFilterTbl[enType] + iVar3 + 1)) << 8) | (u8)(*(u8 *)((int)g_stSclModRes.apvFilterTbl[enType] + iVar3)));
        HAL_SCL_UTILITY_W2BMsk(iVar5 + 0x121e86,u16Val,0xffff,pstCtx,enRegMd);
        u16Val_00 = *(u16 *)((int)g_stSclModRes.apvFilterTbl[enType] + iVar3 + 2);
        HAL_SCL_UTILITY_W2BMsk(iVar5 + 0x121e88,u16Val_00,0xffff,pstCtx,enRegMd);
        bVar1 = *(u8 *)((int)g_stSclModRes.apvFilterTbl[enType] + iVar3 + 4);
        HAL_SCL_UTILITY_W2BMsk(iVar5 + 0x121e8a,(u16)bVar1,0xff,pstCtx,enRegMd);
        HAL_SCL_UTILITY_W2BMsk(u32Reg,0x300,0x300,pstCtx,enRegMd);
        if ((int)(gp_stSclModDbgParams->pstModuleDbgAttr->u32DbgMsgLv << 0x1e) < 0)
            SCL_DBG_PRINT("[%s]:[%d]addr %x v12:0x%x v34:0x%x v5:0x%x\n", __FUNCTION__, 0xc26, iVar2 + iVar4, (u32)u16Val, (u32)u16Val_00, (u32)bVar1);
        iVar4 = iVar4 + 1;
        iVar3 = iVar3 + 5;
    } while (iVar4 != 0x40);
    HAL_SCL_UTILITY_W2BMsk(u32Reg,0,1,pstCtx,enRegMd);
    HAL_SCL_UTILITY_RegFire(pstCtx,enRegMd);
}

static void _HAL_SCL_CHIP_SetWdmaEn(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 MVar1;
    int iVar2;
    MI_U16 u16Val;
    u32 uVar3;
    MI_U32 u32FifoSize[4];
    MI_U32 u32FifoStart[4];

    uVar3 = (u32)pstCtx->astHalPipeRes[enPortId].u16Plane;
    if (uVar3 == 1)
    {
        u32FifoSize[0] = 2;
        u32FifoStart[0] = 0;
    }
    else if (uVar3 == 2)
    {
        u32FifoSize[0] = 1;
        u32FifoSize[1] = 1;
        u32FifoStart[0] = 0;
        u32FifoStart[1] = 1;
    }
    else if (uVar3 == 3)
    {
        u32FifoSize[0] = 1;
        u32FifoSize[1] = 0;
        u32FifoSize[2] = 0;
        u32FifoStart[0] = 0;
        u32FifoStart[1] = 2;
        u32FifoStart[2] = uVar3;
    }
    else
    {
        u32FifoStart[0] = 0;
        u32FifoStart[1] = 1;
        u32FifoSize[0] = 0;
        u32FifoSize[1] = 0;
        u32FifoSize[2] = 0;
        u32FifoSize[3] = 0;
        u32FifoStart[2] = 2;
        u32FifoStart[3] = 3;
    }
    u32FifoStart[0] = 0;
    uVar3 = 0;
    do
    {
        if ((uVar3 & 0xffff) < (u32)pstCtx->astHalPipeRes[enPortId].u16Plane)
        {
            iVar2 = 0x125302;
            if (enPortId != E_MHAL_SCL_OUTPUT_PORT0)
            {
                if (enPortId == E_MHAL_SCL_OUTPUT_PORT1)
                {
                    iVar2 = 0x125402;
                }
                else if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
                {
                    iVar2 = 0x125502;
                }
                else
                {
                    iVar2 = 0x125602;
                    if (enPortId != E_MHAL_SCL_OUTPUT_PORT3)
                        iVar2 = 0x125302;
                }
            }
            MVar1 = iVar2 + uVar3 * 0x40;
            HAL_SCL_UTILITY_W2BMsk(MVar1,(MI_U16)(u32FifoSize[uVar3] << 8),0x700,pstCtx,enRegMd);
            HAL_SCL_UTILITY_W2BMsk(MVar1,(MI_U16)(u32FifoStart[uVar3] << 0xc),0x3000,pstCtx,enRegMd);
        }
        if (enPortId == E_MHAL_SCL_OUTPUT_PORT0)
        {
            iVar2 = 0x125300;
        }
        else if (enPortId == E_MHAL_SCL_OUTPUT_PORT1)
        {
            iVar2 = 0x125400;
        }
        else if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
        {
            iVar2 = 0x125500;
        }
        else
        {
            iVar2 = 0x125600;
            if (enPortId != E_MHAL_SCL_OUTPUT_PORT3)
                iVar2 = 0x125300;
        }
        MVar1 = uVar3 * 0x40 + iVar2;
        HAL_SCL_UTILITY_W2BMsk(MVar1,bEn ^ 1,4,pstCtx,enRegMd);
        uVar3 = uVar3 + 1;
        HAL_SCL_UTILITY_W2BMsk(MVar1,0,1,pstCtx,enRegMd);
    } while (uVar3 != 4);
    if (bEn == 0)
    {
        u16Val = 0;
    }
    else
        u16Val = 0x8000;
    HAL_SCL_UTILITY_W2BMsk(enPortId * 0x100 + 0x122702,u16Val,0x8000,pstCtx,enRegMd);
}

static void _HAL_SCL_CHIP_SetPortClkEn(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    if (enPortId < E_MHAL_SCL_INPUT_PORT)
        HAL_SCL_UTILITY_W2BMsk(enPortId * 0x100 + 0x121504,(u16)(bEn == 0),1,pstCtx,enRegMd);
}

static void _HAL_SCL_CHIP_DmaSetOneTrigModeEn(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    if (enPortId < E_MHAL_SCL_INPUT_PORT)
        HAL_SCL_UTILITY_W2BMsk(enPortId * 0x100 + 0x1215b0,8,8,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
}

static void _HAL_SCL_CHIP_DmaSetOneTrigModeRefVsync(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    if (enPortId < E_MHAL_SCL_INPUT_PORT)
        HAL_SCL_UTILITY_W2BMsk(enPortId * 0x100 + 0x1215b0,2,2,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
}

static void _HAL_SCL_CHIP_SetCheckFrmEndSignal(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Mask;
    HAL_SCL_COMMON_InModeType_e HVar1;

    HVar1 = pstCtx->stHalTopRes.eHalInMode;
    if (HVar1 == E_HAL_SCL_COMMON_INMODE_ISP)
    {
        u32Reg = 0x121004;
    }
    else if (HVar1 == E_HAL_SCL_COMMON_INMODE_VIF)
    {
        u32Reg = 0x121006;
    }
    else
    {
        if (HVar1 != E_HAL_SCL_COMMON_INMODE_RDMA)
            return;
        u32Reg = 0x12100c;
    }
    if (enPortId != E_MHAL_SCL_OUTPUT_PORT0)
    {
        if ((enPortId != E_MHAL_SCL_OUTPUT_PORT1))
        {
            if ((enPortId != E_MHAL_SCL_OUTPUT_PORT2))
            {
                if ((enPortId != E_MHAL_SCL_OUTPUT_PORT3))
                {
                    if (enPortId == E_MHAL_SCL_INPUT_PORT)
                    {
                        enPortId = E_MHAL_SCL_OUTPUT_PORTROT;
                    }
                    else
                        enPortId = E_MHAL_SCL_OUTPUT_PORT0;
                }
            }
        }
    }
    u16Mask = (MI_U16)(1 << (enPortId & 0xff));
    u16Val = u16Mask;
    if (bEn == 0)
        u16Val = 0;
    HAL_SCL_UTILITY_W2BMsk(u32Reg,u16Val,u16Mask,pstCtx,enRegMd);
}

static void _HAL_SCL_CHIP_SetMultiRingHwStartClear(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    HAL_SCL_UTILITY_W2BMsk(enPortId * 0x100 + 0x1227d6,8,8,pstCtx,enRegMd);
}

static MI_BOOL _HAL_SCL_CHIP_AddWaitCmd(MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_BOOL MVar1;
    MHAL_CMDQ_CmdqInterface_t *pMVar2;
    MI_U32 u32Reg;
    MHAL_CMDQ_EventId_e MVar5;
    HAL_SCL_COMMON_InModeType_e HVar6;

    pMVar2 = g_stSclModRes.stDevRes[pstCtx->devId].pstCmdQInf;
    HVar6 = pstCtx->stHalTopRes.eHalInMode;
    if (pMVar2 != NULL && pMVar2->MHAL_CMDQ_CmdqAddWaitEventCmd != NULL)
    {
        if (HVar6 == E_HAL_SCL_COMMON_INMODE_ISP)
        {
            MVar5 = E_MHAL_CMDQEVE_SC_LV_TRIG0;
        }
        else if (HVar6 == E_HAL_SCL_COMMON_INMODE_VIF)
        {
            MVar5 = E_MHAL_CMDQEVE_SC_LV_TRIG1;
        }
        else if (HVar6 == E_HAL_SCL_COMMON_INMODE_RDMA)
        {
            MVar5 = E_MHAL_CMDQEVE_SC_LV_TRIG3;
        }
        else
            MVar5 = 0;
        if (((*pMVar2->MHAL_CMDQ_CmdqAddWaitEventCmd)(pMVar2,MVar5)) == 0)
            return 1;
        DBG_ERR(3444, "dev %u chn %u CmdqAddWaitEventCmd Fail!\n", pstCtx->devId, pstCtx->chnId);
        return 0;
    }
    if (HVar6 == E_HAL_SCL_COMMON_INMODE_ISP)
    {
        u32Reg = 0x121042;
    }
    else if (HVar6 == E_HAL_SCL_COMMON_INMODE_VIF)
    {
        u32Reg = 0x121046;
    }
    else
    {
        u32Reg = 0x121042;
        if (HVar6 == E_HAL_SCL_COMMON_INMODE_RDMA)
            u32Reg = 0x121052;
    }
    MVar1 = HAL_SCL_UTILITY_PollWait(u32Reg,4,4,1);
    return MVar1 != 0;
}

static void _HAL_SCL_CHIP_SetWdmaCscY2RMatrix(void)
{
    MI_U32 u32Reg;
    MI_U32 u32Reg_00;

    u32Reg_00 = 0x1227a2;
    do
    {
        HAL_SCL_UTILITY_W2BMsk(u32Reg_00,0x1000,0xff00,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        HAL_SCL_UTILITY_W2BMsk(u32Reg_00 + 2,0x8000,0xff00,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        HAL_SCL_UTILITY_W2BMsk(u32Reg_00 + 2,0x80,0xff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        u32Reg = u32Reg_00 + 0x14;
        if (gp_stSclModDbgParams->pstModuleDbgAttr->bLimitRangeEn == 0)
        {
            HAL_SCL_UTILITY_W2BMsk(u32Reg_00 + 4,0xcc4,0x3fff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            HAL_SCL_UTILITY_W2BMsk(u32Reg_00 + 6,0x950,0x3fff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            HAL_SCL_UTILITY_W2BMsk(u32Reg_00 + 8,0x3ffc,0x3fff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            HAL_SCL_UTILITY_W2BMsk(u32Reg_00 + 10,0x397e,0x3fff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            HAL_SCL_UTILITY_W2BMsk(u32Reg_00 + 0xc,0x950,0x3fff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            HAL_SCL_UTILITY_W2BMsk(u32Reg_00 + 0xe,0x3cde,0x3fff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            HAL_SCL_UTILITY_W2BMsk(u32Reg_00 + 0x10,0x3ffe,0x3fff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            HAL_SCL_UTILITY_W2BMsk(u32Reg_00 + 0x12,0x950,0x3fff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            u32Reg_00 = u32Reg_00 + 0x100;
            HAL_SCL_UTILITY_W2BMsk(u32Reg,0x1024,0x3fff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        }
        else
        {
            HAL_SCL_UTILITY_W2BMsk(u32Reg_00 + 4,0x707,0x3fff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            HAL_SCL_UTILITY_W2BMsk(u32Reg_00 + 6,0,0x3fff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            HAL_SCL_UTILITY_W2BMsk(u32Reg_00 + 8,0,0x3fff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            HAL_SCL_UTILITY_W2BMsk(u32Reg_00 + 10,0,0x3fff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            HAL_SCL_UTILITY_W2BMsk(u32Reg_00 + 0xc,0x6de,0x3fff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            HAL_SCL_UTILITY_W2BMsk(u32Reg_00 + 0xe,0,0x3fff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            HAL_SCL_UTILITY_W2BMsk(u32Reg_00 + 0x10,0,0x3fff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            HAL_SCL_UTILITY_W2BMsk(u32Reg_00 + 0x12,0,0x3fff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            u32Reg_00 = u32Reg_00 + 0x100;
            HAL_SCL_UTILITY_W2BMsk(u32Reg,0x707,0x3fff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        }
    } while (u32Reg_00 != 0x122aa2);
}

static void _HAL_SCL_CHIP_SetHandshakeForce(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U16 u16Val;
    MI_U16 u16Mask;

    if (enPortId < E_MHAL_SCL_INPUT_PORT)
    {
        u16Mask = (MI_U16)(1 << (enPortId & 0xff));
        u16Val = u16Mask;
        if (bEn != 0)
            u16Val = 0;
        HAL_SCL_UTILITY_W2BMsk(0x121020,u16Val,u16Mask,pstCtx,enRegMd);
    }
}

static void _HAL_SCL_CHIP_SetJpeHandshakeCfg(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    u32 uVar1;
    MI_U16 u16Val;
    int iVar2;
    u16 uVar3;
    MI_U32 u32Reg;
    MI_U32 u32Reg_00;
    u32 uVar4;
    u32 a;
    MI_U16 u16DivW;
    MI_U16 u16DivH;

    uVar3 = 0;
    u32Reg = enPortId * 0x100 + 0x121506;
    u16DivW = 0;
    u16DivH = 0;
    if (((pstCtx == NULL) || (2 < pstCtx->astHalPipeRes[enPortId].stAttr.eWdmaType - E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_IMI)) || (bEn == 0))
    {
        HAL_SCL_UTILITY_W2BMsk(u32Reg,0,0xc,pstCtx,enRegMd);
        HAL_SCL_UTILITY_W2BMsk(u32Reg,0,0x10,pstCtx,enRegMd);
        HAL_SCL_UTILITY_W2BMsk(u32Reg,0,0x40,pstCtx,enRegMd);
    }
    else
    {
        HAL_SCL_UTILITY_W2BMsk(u32Reg,(MI_U16)(4 << (pstCtx->astHalPipeRes[enPortId].stAttr.eEncDevNum & 0xff)),0xc, pstCtx,enRegMd);
        HAL_SCL_UTILITY_W2BMsk(u32Reg,0x10,0x10,pstCtx,enRegMd);
        u32Reg_00 = enPortId * 0x100 + 0x12276e;
        if (pstCtx->astHalPipeRes[enPortId].stAttr.eWdmaType == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_IMI)
        {
            u16Val = 0x40;
        }
        else
            u16Val = 0;
        HAL_SCL_UTILITY_W2BMsk(u32Reg,u16Val,0x40,pstCtx,enRegMd);
        HAL_SCL_UTILITY_W2BMsk(u32Reg_00,0x100,0x100,pstCtx,enRegMd);
        HAL_SCL_UTILITY_W2BMsk(u32Reg_00, pstCtx->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo.u16FrameIdx << 0xc,0xf000, pstCtx,enRegMd);
        a = (u32)pstCtx->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo.u16RingBufHeight;
        if (a == 0)
            a = 0x10;
        while (uVar3 < pstCtx->astHalPipeRes[enPortId].u16Plane)
        {
            iVar2 = 0x125326;
            if (enPortId != E_MHAL_SCL_OUTPUT_PORT0)
            {
                if (enPortId == E_MHAL_SCL_OUTPUT_PORT1)
                {
                    iVar2 = 0x125426;
                }
                else if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
                {
                    iVar2 = 0x125526;
                }
                else
                {
                    iVar2 = 0x125626;
                    if (enPortId != E_MHAL_SCL_OUTPUT_PORT3)
                        iVar2 = 0x125326;
                }
            }
            uVar4 = (u32)uVar3;
            _HAL_SCL_CHIP_Get128BitsDiv(pstCtx->astHalPipeRes[enPortId].stAttr.eFormat,(MI_U8)uVar3,&u16DivW,&u16DivH);
            if (u16DivW == 0)
            {
            LAB_60010ba8:
                DBG_ERR(2437, "u16DivW or u16DivH is 0\n");
                break;
            }
            uVar3 = uVar3 + 1;
            if (u16DivH == 0)
                goto LAB_60010ba8;
            uVar1 = ((u32)(a) / (u32)((u32)u16DivH));
            HAL_SCL_UTILITY_W2BMsk(iVar2 + uVar4 * 0x40,(short)uVar1 - 1,0xffff,pstCtx,enRegMd);
        }
    }
}

static void _HAL_SCL_CHIP_SetVencHandshakeCfg(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U64 MVar1;
    u32 uVar2;
    MI_U16 MVar3;
    MHalVpeSclOutputBufferConfig_t *pMVar4;
    MI_U64 *pMVar5;
    u32 uVar6;
    u32 uVar7;
    u32 uVar8;
    int iVar9;
    MI_U32 MVar10;
    int iVar11;
    MI_U32 u32Reg;
    int iVar12;
    u16 uVar13;
    MHalVpeSclOutputPortBufferConfig_t *pMVar14;
    MHalVpeWDMAType_e MVar15;
    u32 uVar16;
    MI_U64 *pMVar17;
    MI_U64 *pMVar18;
    MI_U16 u16DivW;
    MI_U16 u16DivH;
    MI_U64 u64MRingBufSize[4];
    MI_U64 u64MRingBufEnd[4];

    u16DivW = 0;
    u16DivH = 0;
    if (pstCtx == NULL)
    {
        MVar15 = E_MHAL_VPE_WDMA_TYPE_NORMAL;
    }
    else
        MVar15 = pstCtx->astHalPipeRes[enPortId].stAttr.eWdmaType;
    iVar12 = enPortId * 0x100;
    MVar10 = enPortId * 0x100 + 0x121508;
    if ((MVar15 - E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_DUAL < 2) || (MVar15 == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_MULTI_RING))
    {
        if (bEn == 0)
        {
            MVar3 = 0;
        }
        else
            MVar3 = (MI_U16)(4 << (pstCtx->astHalPipeRes[enPortId].stAttr.eEncDevNum & 0xff));
    }
    else
        MVar3 = 0;
    HAL_SCL_UTILITY_W2BMsk(MVar10,MVar3,0xc,pstCtx,enRegMd);
    if ((MVar15 - E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_DUAL < 2) && (bEn != 0))
    {
        MVar15 = pstCtx->astHalPipeRes[enPortId].stAttr.eWdmaType;
        if (MVar15 == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_DUAL)
        {
            MVar3 = 0x10;
        }
        else if (MVar15 == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING)
        {
            MVar3 = 0x20;
        }
        else
            MVar3 = 0;
        HAL_SCL_UTILITY_W2BMsk(MVar10,MVar3,0x30,pstCtx,enRegMd);
        HAL_SCL_UTILITY_W2BMsk(iVar12 + 0x12276eU,0x100,0x100,pstCtx,enRegMd);
        uVar13 = 0;
        HAL_SCL_UTILITY_W2BMsk(iVar12 + 0x12276eU, pstCtx->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo.u16FrameIdx << 0xc,0xf000, pstCtx,enRegMd);
        while (uVar13 < pstCtx->astHalPipeRes[enPortId].u16Plane)
        {
            iVar11 = 0x125326;
            if (enPortId != E_MHAL_SCL_OUTPUT_PORT0)
            {
                if (enPortId == E_MHAL_SCL_OUTPUT_PORT1)
                {
                    iVar11 = 0x125426;
                }
                else if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
                {
                    iVar11 = 0x125526;
                }
                else
                {
                    iVar11 = 0x125626;
                    if (enPortId != E_MHAL_SCL_OUTPUT_PORT3)
                        iVar11 = 0x125326;
                }
            }
            uVar6 = (u32)uVar13;
            _HAL_SCL_CHIP_Get128BitsDiv(pstCtx->astHalPipeRes[enPortId].stAttr.eFormat,(MI_U8)uVar13,&u16DivW,&u16DivH);
            if (u16DivW == 0)
            {
            LAB_600105ba:
                DBG_ERR(2227, "[%s @ %d] u16DivW or u16DivH is 0\n", (char *)(u32)u16DivW, (u32)u16DivH);
                return;
            }
            uVar13 = uVar13 + 1;
            if (u16DivH == 0)
                goto LAB_600105ba;
            uVar2 = ((u32)((u32)pstCtx->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo. u16RingBufHeight) / (u32)((u32)u16DivH));
            HAL_SCL_UTILITY_W2BMsk(iVar11 + uVar6 * 0x40,(short)uVar2 - 1,0xffff,pstCtx,enRegMd);
        }
    }
    else
    {
        HAL_SCL_UTILITY_W2BMsk(MVar10,0,0x30,pstCtx,enRegMd);
        if ((MVar15 == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_MULTI_RING) && (bEn != 0))
        {
            HAL_SCL_UTILITY_W2BMsk(iVar12 + 0x12276eU,0x100,0x100,pstCtx,enRegMd);
            HAL_SCL_UTILITY_W2BMsk(iVar12 + 0x12276eU, (pstCtx->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo.u16FrameIdx & 0xf00) << 4,0xf000,pstCtx,enRegMd);
            HAL_SCL_UTILITY_W2BMsk(iVar12 + 0x1227d8U, (u16)(u8)pstCtx->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo.u16FrameIdx ,0xff,pstCtx,enRegMd);
            HAL_SCL_UTILITY_W2BMsk(iVar12 + 0x1227d8U, pstCtx->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo.u16ChnIdx << 8,0xff00, pstCtx,enRegMd);
            HAL_SCL_UTILITY_W2BMsk(iVar12 + 0x122704,0x8000,0x8000,pstCtx,enRegMd);
            HAL_SCL_UTILITY_W2BMsk(MVar10,0x40,0x40,pstCtx,enRegMd);
            HAL_SCL_UTILITY_W2BMsk(MVar10,0x10,0x30,pstCtx,enRegMd);
            if (pstCtx->astHalPipeRes[enPortId].stAttr.eCompress == E_MI_SYS_COMPRESS_MODE_IFC)
            {
                pMVar14 = pstCtx->pstSclOutBuffConfig->stCfg + enPortId;
                uVar2 = (u32)pMVar14->stBufferInfo.u64PhyEndAddr[0];
                iVar12 = *(int *)((int)pMVar14->stBufferInfo.u64PhyEndAddr + 4);
                uVar6 = (u32)pMVar14->stBufferInfo.u64PhyAddr[0];
                *(u32 *)&u64MRingBufSize[0] = uVar2 - uVar6;
                *(u32 *)((char *)&u64MRingBufSize[0] + 4) = (iVar12 - *(int *)((int)pMVar14->stBufferInfo.u64PhyAddr + 4)) - (u32)(uVar2 < uVar6);
                *(u32 *)&u64MRingBufEnd[0] = uVar2 - 1;
                *(u32 *)((char *)&u64MRingBufEnd[0] + 4) = iVar12 + -1 + (u32)(uVar2 != 0);
                uVar6 = (u32)pMVar14->stBufferInfo.u64PhyAddr[1];
                uVar2 = (u32)pMVar14->stBufferInfo.u64PhyEndAddr[1];
                iVar12 = *(int *)((int)pMVar14->stBufferInfo.u64PhyEndAddr + 0xc);
                *(u32 *)&u64MRingBufSize[1] = uVar2 - uVar6;
                *(u32 *)((char *)&u64MRingBufSize[1] + 4) = (iVar12 - *(int *)((int)pMVar14->stBufferInfo.u64PhyAddr + 0xc)) - (u32)(uVar2 < uVar6);
                *(u32 *)&u64MRingBufEnd[1] = uVar2 - 1;
                *(u32 *)((char *)&u64MRingBufEnd[1] + 4) = iVar12 + -1 + (u32)(uVar2 != 0);
                *(u32 *)&u64MRingBufSize[2] = (u32)pMVar14->stBufferInfo.u64HeaderSize[0];
                *(u32 *)((char *)&u64MRingBufSize[2] + 4) = *(int *)((int)pMVar14->stBufferInfo.u64HeaderSize + 4);
                uVar6 = (u32)pMVar14->stBufferInfo.u64HeaderBaseAddr[0];
                iVar12 = (u32)u64MRingBufSize[2] + uVar6;
                *(u32 *)&u64MRingBufEnd[2] = iVar12 + -1;
                *(u32 *)((char *)&u64MRingBufEnd[2] + 4) = *(int *)((int)pMVar14->stBufferInfo.u64HeaderBaseAddr + 4) + *(u32 *)((char *)&u64MRingBufSize[2] + 4) + (u32)((u32)((u32)u64MRingBufSize[2]) + (u32)(uVar6) < (u32)((u32)u64MRingBufSize[2])) + -1 + (u32)(iVar12 != 0);
                *(u32 *)&u64MRingBufSize[3] = (u32)pMVar14->stBufferInfo.u64HeaderSize[1];
                *(u32 *)((char *)&u64MRingBufSize[3] + 4) = *(int *)((int)pMVar14->stBufferInfo.u64HeaderSize + 0xc);
                uVar6 = (u32)pMVar14->stBufferInfo.u64HeaderBaseAddr[1];
                iVar12 = (u32)u64MRingBufSize[3] + uVar6;
                *(u32 *)&u64MRingBufEnd[3] = iVar12 + -1;
                *(u32 *)((char *)&u64MRingBufEnd[3] + 4) = *(int *)((int)pMVar14->stBufferInfo.u64HeaderBaseAddr + 0xc) + *(u32 *)((char *)&u64MRingBufSize[3] + 4) + (u32)((u32)((u32)u64MRingBufSize[3]) + (u32)(uVar6) < (u32)((u32)u64MRingBufSize[3])) + -1 + (u32)(iVar12 != 0);
            }
            else
            {
                uVar13 = pstCtx->astHalPipeRes[enPortId].u16Plane;
                pMVar17 = u64MRingBufEnd;
                pMVar18 = u64MRingBufSize;
                for (uVar6 = 0; (uVar6 & 0xffff) < (u32)uVar13; uVar6 = uVar6 + 1)
                {
                    pMVar4 = pstCtx->pstSclOutBuffConfig;
                    uVar2 = (u32)pMVar4->stCfg[enPortId].stBufferInfo.u64PhyEndAddr[uVar6];
                    iVar11 = *(int *)((int)pMVar4->stCfg[enPortId].stBufferInfo.u64PhyEndAddr + uVar6 * 8 + 4) ;
                    uVar7 = pMVar4->stCfg[enPortId].stBufferInfo.u32StartMirrorAddrShift[uVar6];
                    pMVar5 = pMVar4->stCfg[enPortId].stBufferInfo.u64PhyAddr + uVar6;
                    uVar16 = (u32)*pMVar5;
                    iVar12 = *(int *)((int)pMVar5 + 4);
                    uVar8 = uVar7 - uVar16;
                    *(u32 *)pMVar18 = uVar8 + uVar2;
                    *(u32 *)((int)pMVar18 + 4) = (-iVar12 - (u32)(uVar7 < uVar16)) + iVar11 + (u32)((u32)(uVar8) + (u32)(uVar2) < (u32)(uVar8));
                    *(u32 *)pMVar17 = uVar2 - 1;
                    *(u32 *)((int)pMVar17 + 4) = iVar11 + -1 + (u32)(uVar2 != 0);
                    pMVar17 = pMVar17 + 1;
                    pMVar18 = pMVar18 + 1;
                }
            }
            for (uVar13 = 0; uVar13 < pstCtx->astHalPipeRes[enPortId].u16Plane; uVar13 = uVar13 + 1)
            {
                uVar6 = (u32)uVar13;
                MVar10 = pstCtx->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo.u32StartMirrorAddrShift [uVar13];
                if (MVar10 != 0)
                    MVar10 = MVar10 - 1;
                if (enPortId == E_MHAL_SCL_OUTPUT_PORT0)
                {
                    iVar12 = 0x125332;
                }
                else if (enPortId == E_MHAL_SCL_OUTPUT_PORT1)
                {
                    iVar12 = 0x125432;
                }
                else if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
                {
                    iVar12 = 0x125532;
                }
                else
                {
                    iVar12 = 0x125632;
                    if (enPortId != E_MHAL_SCL_OUTPUT_PORT3)
                        iVar12 = 0x125332;
                }
                u32Reg = iVar12 + uVar6 * 0x40;
                iVar12 = uVar6 * 0x40;
                HAL_SCL_UTILITY_W2BMsk(u32Reg,0x8000,0x8000,pstCtx,enRegMd);
                if (enPortId == E_MHAL_SCL_OUTPUT_PORT0)
                {
                    iVar11 = 0x125334;
                }
                else if (enPortId == E_MHAL_SCL_OUTPUT_PORT1)
                {
                    iVar11 = 0x125434;
                }
                else if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
                {
                    iVar11 = 0x125534;
                }
                else
                {
                    iVar11 = 0x125634;
                    if (enPortId != E_MHAL_SCL_OUTPUT_PORT3)
                        iVar11 = 0x125334;
                }
                HAL_SCL_UTILITY_W2BMsk(iVar11 + iVar12,(MI_U16)((MVar10 << 0xc) >> 0x10),0xffff,pstCtx,enRegMd);
                if (enPortId == E_MHAL_SCL_OUTPUT_PORT0)
                {
                    iVar11 = 0x125336;
                }
                else if (enPortId == E_MHAL_SCL_OUTPUT_PORT1)
                {
                    iVar11 = 0x125436;
                }
                else if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
                {
                    iVar11 = 0x125536;
                }
                else
                {
                    iVar11 = 0x125636;
                    if (enPortId != E_MHAL_SCL_OUTPUT_PORT3)
                        iVar11 = 0x125336;
                }
                HAL_SCL_UTILITY_W2BMsk(iVar11 + iVar12,(u16)(MVar10 >> 0x14),0xff,pstCtx,enRegMd);
                if (enPortId == E_MHAL_SCL_OUTPUT_PORT0)
                {
                    iVar11 = 0x125330;
                }
                else if (enPortId == E_MHAL_SCL_OUTPUT_PORT1)
                {
                    iVar11 = 0x125430;
                }
                else if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
                {
                    iVar11 = 0x125530;
                }
                else
                {
                    iVar11 = 0x125630;
                    if (enPortId != E_MHAL_SCL_OUTPUT_PORT3)
                        iVar11 = 0x125330;
                }
                MVar1 = u64MRingBufSize[uVar6];
                iVar9 = *(int *)((int)u64MRingBufSize + uVar6 * 8 + 4);
                HAL_SCL_UTILITY_W2BMsk(iVar11 + iVar12,(MI_U16)((u32)((int)MVar1 << 0xc) >> 0x10),0xffff,pstCtx,enRegMd );
                HAL_SCL_UTILITY_W2BMsk(u32Reg,(u16)((u32)(int)MVar1 >> 0x14) | (u16)(iVar9 << 0xc),0xff,pstCtx, enRegMd);
                if (enPortId == E_MHAL_SCL_OUTPUT_PORT0)
                {
                    iVar11 = 0x125338;
                }
                else if (enPortId == E_MHAL_SCL_OUTPUT_PORT1)
                {
                    iVar11 = 0x125438;
                }
                else if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
                {
                    iVar11 = 0x125538;
                }
                else
                {
                    iVar11 = 0x125638;
                    if (enPortId != E_MHAL_SCL_OUTPUT_PORT3)
                        iVar11 = 0x125338;
                }
                MVar1 = u64MRingBufEnd[uVar6];
                iVar9 = *(int *)((int)u64MRingBufEnd + uVar6 * 8 + 4);
                HAL_SCL_UTILITY_W2BMsk(iVar11 + iVar12,(MI_U16)((u32)((int)MVar1 << 0xc) >> 0x10),0xffff,pstCtx,enRegMd );
                if (enPortId == E_MHAL_SCL_OUTPUT_PORT0)
                {
                    iVar11 = 0x12533a;
                }
                else if (enPortId == E_MHAL_SCL_OUTPUT_PORT1)
                {
                    iVar11 = 0x12543a;
                }
                else if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
                {
                    iVar11 = 0x12553a;
                }
                else
                {
                    iVar11 = 0x12533a;
                    if (enPortId == E_MHAL_SCL_OUTPUT_PORT3)
                        iVar11 = 0x12563a;
                }
                HAL_SCL_UTILITY_W2BMsk(iVar11 + iVar12,(u16)((u32)(int)MVar1 >> 0x14) | (u16)(iVar9 << 0xc), 0xffff,pstCtx,enRegMd);
            }
            return;
        }
    }
    iVar11 = 0;
    HAL_SCL_UTILITY_W2BMsk(iVar12 + 0x122704,0,0x8000,pstCtx,enRegMd);
    do
    {
        if (enPortId == E_MHAL_SCL_OUTPUT_PORT0)
        {
            iVar12 = 0x125300;
        }
        else if (enPortId == E_MHAL_SCL_OUTPUT_PORT1)
        {
            iVar12 = 0x125400;
        }
        else if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
        {
            iVar12 = 0x125500;
        }
        else
        {
            iVar12 = 0x125600;
            if (enPortId != E_MHAL_SCL_OUTPUT_PORT3)
                iVar12 = 0x125300;
        }
        HAL_SCL_UTILITY_W2BMsk(iVar12 + iVar11,0,0x8000,pstCtx,enRegMd);
        if (enPortId == E_MHAL_SCL_OUTPUT_PORT0)
        {
            iVar12 = 0x125332;
        }
        else if (enPortId == E_MHAL_SCL_OUTPUT_PORT1)
        {
            iVar12 = 0x125432;
        }
        else
        {
            iVar12 = 0x125532;
            if ((enPortId != E_MHAL_SCL_OUTPUT_PORT2) && (iVar12 = 0x125632, enPortId != E_MHAL_SCL_OUTPUT_PORT3))
                iVar12 = 0x125332;
        }
        MVar10 = iVar12 + iVar11;
        iVar11 = iVar11 + 0x40;
        HAL_SCL_UTILITY_W2BMsk(MVar10,0,0x8000,pstCtx,enRegMd);
    } while (iVar11 != 0x100);
}

static void _HAL_SCL_CHIP_SetHandshakeCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_BOOL MVar1;
    MHalVpeWDMAType_e MVar2;

    if (enPortId != E_MHAL_SCL_INPUT_PORT)
    {
        _HAL_SCL_CHIP_SetRingBufMode(enPortId,pstCtx->astHalPipeRes[enPortId].stAttr.eWdmaType - E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_DUAL < 5,pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        MVar2 = pstCtx->astHalPipeRes[enPortId].stAttr.eWdmaType;
        if ((MVar2 - E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_DUAL < 5) || (MVar2 == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_MULTI_RING))
        {
            MVar1 = 1;
        }
        else
            MVar1 = 0;
        _HAL_SCL_CHIP_SetRingHoldExtMode(enPortId,MVar1,pstCtx);
        MVar2 = pstCtx->astHalPipeRes[enPortId].stAttr.eWdmaType;
        if ((MVar2 == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_IMI) || (MVar2 == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI))
        {
            MVar1 = 1;
        }
        else
            MVar1 = 0;
        _HAL_SCL_CHIP_SetRingEn(enPortId,MVar1,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        _HAL_SCL_CHIP_SetVencHandshakeCfg(enPortId,1,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF) ;
        _HAL_SCL_CHIP_SetJpeHandshakeCfg(enPortId,1,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        return;
    }
    _HAL_SCL_CHIP_SetLdcHandShakeConfig(pstCtx);
}

#define SET_ADDR(reg, plane)                                                                                       \
    u32Addr = (MI_U32)(pstCtx->pstSclOutBuffConfig->stCfg[enPortId].stBufferInfo.u64PhyAddr[plane] >> 3); \
    W2B(reg, u32Addr & 0xffff, 0xffff, pstCtx, MD_INQ);                                                            \
    W2B((reg) + 2, (u32Addr >> 16) & 0xffff, 0xffff, pstCtx, MD_INQ)

static void _HAL_SCL_CHIP_SetBufCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U16 u16Val;
    MHalVpeSclOutputBufferConfig_t *pMVar1;
    int iVar2;
    int iVar3;
    int iVar4;
    u32 uVar5;
    MI_U32 u32Reg;
    u16 uVar6;
    MI_U16 u16Val_00;
    u32 uVar7;
    u32 b;
    MI_U32 local_44;
    MI_U32 local_3c;
    MI_U32 local_38;
    MI_U16 u16DivW;
    MI_U16 u16DivH;

    u16DivW = 0;
    u16DivH = 0;
    for (uVar6 = 0; uVar6 < pstCtx->astHalPipeRes[enPortId].u16Plane; uVar6 = uVar6 + 1)
    {
        uVar7 = (u32)uVar6;
        iVar3 = uVar7 * 0x40;
        if (enPortId == E_MHAL_SCL_INPUT_PORT)
        {
            local_3c = iVar3 + 0x12510c;
            u32Reg = iVar3 + 0x12510e;
            local_38 = iVar3 + 0x125110;
            local_44 = iVar3 + 0x125112;
            iVar2 = 0x125108;
        }
        else
        {
            if (enPortId == E_MHAL_SCL_OUTPUT_PORT0)
            {
                iVar2 = 0x12530c;
            }
            else if (enPortId == E_MHAL_SCL_OUTPUT_PORT1)
            {
                iVar2 = 0x12540c;
            }
            else if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
            {
                iVar2 = 0x12550c;
            }
            else
            {
                iVar2 = 0x12560c;
                if (enPortId != E_MHAL_SCL_OUTPUT_PORT3)
                    iVar2 = 0x12530c;
            }
            local_3c = iVar2 + iVar3;
            if (enPortId == E_MHAL_SCL_OUTPUT_PORT0)
            {
                iVar2 = 0x12530e;
            }
            else if (enPortId == E_MHAL_SCL_OUTPUT_PORT1)
            {
                iVar2 = 0x12540e;
            }
            else if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
            {
                iVar2 = 0x12550e;
            }
            else
            {
                iVar2 = 0x12560e;
                if (enPortId != E_MHAL_SCL_OUTPUT_PORT3)
                    iVar2 = 0x12530e;
            }
            u32Reg = iVar2 + iVar3;
            if (enPortId == E_MHAL_SCL_OUTPUT_PORT0)
            {
                iVar2 = 0x125310;
            }
            else if (enPortId == E_MHAL_SCL_OUTPUT_PORT1)
            {
                iVar2 = 0x125410;
            }
            else if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
            {
                iVar2 = 0x125510;
            }
            else
            {
                iVar2 = 0x125610;
                if (enPortId != E_MHAL_SCL_OUTPUT_PORT3)
                    iVar2 = 0x125310;
            }
            local_38 = iVar2 + iVar3;
            if (enPortId == E_MHAL_SCL_OUTPUT_PORT0)
            {
                iVar2 = 0x125312;
            }
            else if (enPortId == E_MHAL_SCL_OUTPUT_PORT1)
            {
                iVar2 = 0x125412;
            }
            else if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
            {
                iVar2 = 0x125512;
            }
            else
            {
                iVar2 = 0x125612;
                if (enPortId != E_MHAL_SCL_OUTPUT_PORT3)
                    iVar2 = 0x125312;
            }
            local_44 = iVar2 + iVar3;
            if (enPortId == E_MHAL_SCL_OUTPUT_PORT0)
            {
                iVar2 = 0x125308;
            }
            else if (enPortId == E_MHAL_SCL_OUTPUT_PORT1)
            {
                iVar2 = 0x125408;
            }
            else if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
            {
                iVar2 = 0x125508;
            }
            else
            {
                iVar2 = 0x125608;
                if (enPortId != E_MHAL_SCL_OUTPUT_PORT3)
                    iVar2 = 0x125308;
            }
        }
        pMVar1 = pstCtx->pstSclOutBuffConfig;
        if (pstCtx->astHalPipeRes[enPortId].stAttr.eCompress == E_MI_SYS_COMPRESS_MODE_IFC)
        {
            if (uVar6 == 0)
            {
                uVar7 = (u32)pMVar1->stCfg[enPortId].stBufferInfo.u64PhyAddr[0];
                iVar4 = *(int *)((int)pMVar1->stCfg[enPortId].stBufferInfo.u64PhyAddr + 4);
            }
            else if (uVar6 == 1)
            {
                uVar7 = (u32)pMVar1->stCfg[enPortId].stBufferInfo.u64PhyAddr[1];
                iVar4 = *(int *)((int)pMVar1->stCfg[enPortId].stBufferInfo.u64PhyAddr + 0xc);
            }
            else if (uVar6 == 2)
            {
                uVar7 = (u32)pMVar1->stCfg[enPortId].stBufferInfo.u64HeaderBaseAddr[0];
                iVar4 = *(int *)((int)pMVar1->stCfg[enPortId].stBufferInfo.u64HeaderBaseAddr + 4);
            }
            else
            {
                uVar7 = (u32)pMVar1->stCfg[enPortId].stBufferInfo.u64HeaderBaseAddr[1];
                iVar4 = *(int *)((int)pMVar1->stCfg[enPortId].stBufferInfo.u64HeaderBaseAddr + 0xc);
            }
            u16Val_00 = 0;
            uVar5 = uVar7 >> 4 | iVar4 << 0x1c;
        }
        else
        {
            uVar5 = (u32)pMVar1->stCfg[enPortId].stBufferInfo.u64PhyAddr[uVar7] >> 4 | *(int *)((int)pMVar1->stCfg[enPortId].stBufferInfo.u64PhyAddr + uVar7 * 8 + 4) << 0x1c ;
            _HAL_SCL_CHIP_Get128BitsDiv(pstCtx->astHalPipeRes[enPortId].stAttr.eFormat,(MI_U8)uVar6,&u16DivW,&u16DivH);
            b = (u32)u16DivW;
            if ((b == 0) || (u16DivH == 0))
                break;
            uVar7 = ((u32)((u32)pstCtx->astHalPipeRes[enPortId].stLineOffset.u16Val[uVar7]) / (u32)(b));
            u16Val_00 = (MI_U16)uVar7;
            if ((enPortId == E_MHAL_SCL_INPUT_PORT) && ((pstCtx->astHalPipeRes[10].stAttr.eFormat == E_MI_SYS_PIXEL_FRAME_GRAY8 && (uVar6 == 1))))
            {
                uVar5 = (u32)pstCtx->pstSclOutBuffConfig->stCfg[10].stBufferInfo.u64PhyAddr[0] >> 4 | *(int *)((int)pstCtx->pstSclOutBuffConfig->stCfg[10].stBufferInfo.u64PhyAddr + 4) << 0x1c;
                uVar7 = ((u32)((u32)pstCtx->astHalPipeRes[10].stLineOffset.u16Val[0]) / (u32)(b));
                u16Val_00 = (MI_U16)uVar7;
            }
        }
        HAL_SCL_UTILITY_W2BMsk(local_3c,(MI_U16)uVar5,0xffff,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        u16Val = (MI_U16)(uVar5 >> 0x10);
        HAL_SCL_UTILITY_W2BMsk(u32Reg,u16Val,0xffff,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        HAL_SCL_UTILITY_W2BMsk(local_38,(MI_U16)uVar5,0xffff,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        HAL_SCL_UTILITY_W2BMsk(local_44,u16Val,0xffff,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        HAL_SCL_UTILITY_W2BMsk(iVar2 + iVar3,u16Val_00,0x7fff,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    }
}

static void _HAL_SCL_CHIP_SetProcessCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    _HAL_SCL_CHIP_SetBufCfg(enPortId,pstCtx);
    _HAL_SCL_CHIP_SetHandshakeCfg(enPortId,pstCtx);
    _HAL_SCL_CHIP_SetReqNumCfg(enPortId,pstCtx);
}

static void _HAL_SCL_CHIP_SetSize(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    u16 uVar1;
    u16 u16Val;
    int iVar2;
    MI_U16 MVar3;
    u32 uVar4;
    int iVar5;
    MI_U32 MVar6;
    u32 uVar7;
    int iVar8;
    u32 b;
    MI_U32 u32Reg;
    u32 b_00;
    MI_SYS_CompressMode_e MVar9;
    u16 u16Val_00;
    MI_SYS_PixelFormat_e MVar10;
    u32 local_44;
    MI_U16 u16DivW;
    MI_U16 u16DivH;

    uVar1 = pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Width;
    uVar4 = (u32)pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Height;
    u16Val = pstCtx->astHalPipeRes[enPortId].stAttr.u16HStart;
    u16DivW = 0;
    u16DivH = 0;
    if (enPortId != E_MHAL_SCL_INPUT_PORT)
    {
        if (enPortId == E_MHAL_SCL_OUTPUT_PORT0)
        {
            MVar6 = 0x12532e;
        }
        else if (enPortId == E_MHAL_SCL_OUTPUT_PORT1)
        {
            MVar6 = 0x12542e;
        }
        else if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
        {
            MVar6 = 0x12552e;
        }
        else
        {
            MVar6 = 0x12562e;
            if (enPortId != E_MHAL_SCL_OUTPUT_PORT3)
                MVar6 = 0x12532e;
        }
        if (pstCtx->astHalPipeRes[enPortId].stAttr.bByteWriteEn == 0)
        {
            MVar3 = 0;
        }
        else
            MVar3 = 0x80;
        HAL_SCL_UTILITY_W2BMsk(MVar6,MVar3,0x80,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        HAL_SCL_UTILITY_W2BMsk(MVar6,u16Val,0x1f,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    }
    local_44 = 0;
    do
    {
        if ((u32)pstCtx->astHalPipeRes[enPortId].u16Plane <= (local_44 & 0xffff))
        {
            if (pstCtx->astHalPipeRes[enPortId].stAttr.eCompress == E_MI_SYS_COMPRESS_MODE_IFC)
                _HAL_SCL_CHIP_SetIfcSize(enPortId,pstCtx);
        LAB_60012a42:
            return;
        }
        _HAL_SCL_CHIP_Get128BitsDiv(pstCtx->astHalPipeRes[enPortId].stAttr.eFormat,(MI_U8)local_44,&u16DivW,&u16DivH);
        b_00 = (u32)u16DivW;
        if ((b_00 == 0) || (b = (u32)u16DivH, b == 0))
        {
            DBG_ERR(1684, "u16DivW or u16DivH is 0\n");
            goto LAB_60012a42;
        }
        MVar9 = pstCtx->astHalPipeRes[enPortId].stAttr.eCompress;
        MVar10 = pstCtx->astHalPipeRes[enPortId].stAttr.eFormat;
        uVar7 = MVar10 - E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR;
        if (MVar9 == E_MI_SYS_COMPRESS_MODE_TO_6BIT)
        {
            iVar2 = ((int)(b_00 * 4 + -1 + (u32)uVar1) / (int)(b_00 * 4));
            MVar3 = (short)iVar2 * 3;
        LAB_60012a7c:
            iVar2 = (b - 1) + uVar4;
        }
        else
        {
            if (MVar10 == E_MI_SYS_PIXEL_FRAME_YUV_TILE_420)
            {
                iVar2 = 0xf;
            }
            else if (uVar7 < 2)
            {
                iVar2 = 0x1f;
            }
            else if ((MVar10 == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV) || (MVar10 - E_MI_SYS_PIXEL_FRAME_YUV422_UYVY < 3))
            {
                iVar2 = 7;
            }
            else if (MVar10 - E_MI_SYS_PIXEL_FRAME_ARGB8888 < 3)
            {
                iVar2 = 3;
            }
            else
                iVar2 = 0xf;
            if (MVar10 == E_MI_SYS_PIXEL_FRAME_YUV_TILE_420)
            {
                iVar5 = 0x10;
            }
            else if (uVar7 < 2)
            {
                iVar5 = 0x20;
            }
            else if ((MVar10 == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV) || (MVar10 - E_MI_SYS_PIXEL_FRAME_YUV422_UYVY < 3))
            {
                iVar5 = 8;
            }
            else if (MVar10 - E_MI_SYS_PIXEL_FRAME_ARGB8888 < 3)
            {
                iVar5 = 4;
            }
            else
                iVar5 = 0x10;
            iVar2 = ((int)(iVar2 + (u32)u16Val + (u32)uVar1) / (int)(iVar5));
            if (MVar10 == E_MI_SYS_PIXEL_FRAME_YUV_TILE_420)
            {
                iVar5 = 0x10;
            }
            else if (uVar7 < 2)
            {
                iVar5 = 0x20;
            }
            else if ((MVar10 == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV) || (MVar10 - E_MI_SYS_PIXEL_FRAME_YUV422_UYVY < 3))
            {
                iVar5 = 8;
            }
            else if (MVar10 - E_MI_SYS_PIXEL_FRAME_ARGB8888 < 3)
            {
                iVar5 = 4;
            }
            else
                iVar5 = 0x10;
            iVar2 = ((int)(iVar5 * iVar2) / (int)(b_00));
            MVar3 = (MI_U16)iVar2;
            if (MVar9 != E_MI_SYS_COMPRESS_MODE_IFC)
                goto LAB_60012a7c;
            if (MVar10 == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
            {
                iVar2 = 8;
                iVar5 = 7;
            }
            else
            {
                iVar2 = 4;
                iVar5 = 3;
            }
            iVar5 = ((int)(iVar5 + uVar4) / (int)(iVar2));
            iVar2 = iVar2 * iVar5 + (b - 1);
        }
        iVar2 = ((int)(iVar2) / (int)(b));
        u16Val_00 = uVar1;
        if ((uVar7 < 2) && ((local_44 & 0xffff) - 1 < 2))
            u16Val_00 = uVar1 >> 1;
        iVar5 = (local_44 & 0xffff) * 0x40;
        if (enPortId == E_MHAL_SCL_INPUT_PORT)
        {
            iVar8 = 0x12510a;
            MVar6 = iVar5 + 0x125104;
            u32Reg = iVar5 + 0x125106;
        }
        else
        {
            if (enPortId == E_MHAL_SCL_OUTPUT_PORT0)
            {
                iVar8 = 0x125304;
            }
            else if (enPortId == E_MHAL_SCL_OUTPUT_PORT1)
            {
                iVar8 = 0x125404;
            }
            else if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
            {
                iVar8 = 0x125504;
            }
            else
            {
                iVar8 = 0x125604;
                if (enPortId != E_MHAL_SCL_OUTPUT_PORT3)
                    iVar8 = 0x125304;
            }
            MVar6 = iVar8 + iVar5;
            if (enPortId == E_MHAL_SCL_OUTPUT_PORT0)
            {
                iVar8 = 0x125306;
            }
            else if (enPortId == E_MHAL_SCL_OUTPUT_PORT1)
            {
                iVar8 = 0x125406;
            }
            else if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
            {
                iVar8 = 0x125506;
            }
            else
            {
                iVar8 = 0x125606;
                if (enPortId != E_MHAL_SCL_OUTPUT_PORT3)
                    iVar8 = 0x125306;
            }
            u32Reg = iVar8 + iVar5;
            if (enPortId == E_MHAL_SCL_OUTPUT_PORT0)
            {
                iVar8 = 0x12530a;
            }
            else if (enPortId == E_MHAL_SCL_OUTPUT_PORT1)
            {
                iVar8 = 0x12540a;
            }
            else if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
            {
                iVar8 = 0x12550a;
            }
            else
            {
                iVar8 = 0x12560a;
                if (enPortId != E_MHAL_SCL_OUTPUT_PORT3)
                    iVar8 = 0x12530a;
            }
        }
        HAL_SCL_UTILITY_W2BMsk(MVar6,MVar3,0x1fff,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        HAL_SCL_UTILITY_W2BMsk(u32Reg,(MI_U16)iVar2,0xffff,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        HAL_SCL_UTILITY_W2BMsk(iVar8 + iVar5,u16Val_00,0xffff,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        local_44 = local_44 + 1;
    } while ( 1 );
}

static void _HAL_SCL_CHIP_SetWdmaCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    u16 uVar1;
    MI_BOOL bEn;
    u16 uVar2;
    u32 uVar3;
    MI_SYS_PixelFormat_e MVar4;
    short sVar5;
    int iVar6;
    MI_U16 u16Val;
    MI_U16 u16Val_00;
    MI_U32 u32Reg;
    MI_BOOL MVar7;
    MI_BOOL MVar8;
    MI_U32 u32Reg_00;
    MI_U16 MVar9;
    MI_U16 local_4c;
    MI_U16 local_48;
    MI_U16 local_40;
    MI_U16 local_3c;
    MI_U16 local_38;
    MI_U16 local_34;
    u16 local_30;

    MVar4 = pstCtx->astHalPipeRes[enPortId].stAttr.eFormat;
    uVar3 = MVar4 - E_MI_SYS_PIXEL_FRAME_YUV422_YVYU;
    if (uVar3 < 2)
    {
        local_30 = 1;
    LAB_60012e44:
        uVar1 = (u16)(MVar4 == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY);
        if (MVar4 - E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 < 2)
        {
            MVar9 = 8;
        }
        else
        {
            if (MVar4 == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)
            {
                MVar9 = 0x10;
                local_48 = 8;
                goto LAB_60012e7e;
            }
            if ((MVar4 == E_MI_SYS_PIXEL_FRAME_YUV_TILE_420) || (MVar4 == E_MI_SYS_PIXEL_FRAME_GRAY8))
            {
                local_48 = 8;
                goto LAB_60012e7a;
            }
            local_48 = 0;
            MVar9 = 0;
            if (MVar4 == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422)
            {
                MVar9 = 0x20;
                goto LAB_60012e7e;
            }
        }
        local_48 = MVar9;
        if (MVar4 == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR)
        {
            MVar9 = 0x40;
            goto LAB_60012e7e;
        }
    }
    else
    {
        local_30 = (u16)(MVar4 == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21);
        if (MVar4 != E_MI_SYS_PIXEL_FRAME_YUV422_UYVY)
            goto LAB_60012e44;
        uVar1 = 1;
        local_48 = 0;
    }
LAB_60012e7a:
    MVar9 = 0;
LAB_60012e7e:
    if (MVar4 - E_MI_SYS_PIXEL_FRAME_ARGB8888 < 3)
    {
        sVar5 = 0;
        MVar7 = 1;
        bEn = 0;
        u16Val = 0x4000;
        local_34 = 0;
        local_4c = 0x8000;
        if (MVar4 == E_MI_SYS_PIXEL_FRAME_BGRA8888)
        {
            local_40 = 0x200;
            local_3c = 0xc00;
            local_38 = 0x1000;
        }
        else if (MVar4 == E_MI_SYS_PIXEL_FRAME_ABGR8888)
        {
            local_38 = 0;
            local_40 = 0x100;
            local_3c = 0x800;
        }
        else
        {
            local_40 = 0x100;
            local_38 = 0x2000;
            local_3c = 0;
        }
        u16Val_00 = 0;
        MVar8 = 1;
    }
    else
    {
        bEn = gp_stSclModDbgParams->pstModuleDbgAttr->bLimitRangeEn;
        if (bEn == 0)
        {
            if ((MVar4 == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV) || (MVar4 == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY) )
            {
                u16Val_00 = 0x80;
            }
            else if (uVar3 < 2)
            {
                u16Val_00 = 0x80;
            }
            else
                u16Val_00 = 0;
            u16Val = 0;
            sVar5 = 0;
        }
        else
        {
            if ((MVar4 == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV) || (MVar4 == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY) )
            {
                u16Val_00 = 0x80;
            }
            else if (uVar3 < 2)
            {
                u16Val_00 = 0x80;
            }
            else
                u16Val_00 = 0;
            u16Val = 0x4000;
            sVar5 = 0x10;
        }
        MVar7 = pstCtx->stChnDbgInfo.bAvgMode;
        local_34 = 0x80;
        local_4c = 0;
        local_40 = 0;
        local_3c = 0;
        local_38 = 0;
        MVar8 = bEn;
    }
    iVar6 = enPortId * 0x100;
    _HAL_SCL_CHIP_SetAllWdmaCscY2RModeEn(bEn,pstCtx);
    HAL_SCL_UTILITY_W2BMsk(iVar6 + 0x1227a0,(u16)(MVar8 != 0),1,pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    u32Reg_00 = iVar6 + 0x122704;
    if (MVar7 == 0)
        local_48 = 0;
    HAL_SCL_UTILITY_W2BMsk(u32Reg_00,local_48,8,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    if (MVar7 == 0)
    {
        uVar2 = 0;
    }
    else
        uVar2 = 4;
    HAL_SCL_UTILITY_W2BMsk(u32Reg_00,uVar2 | local_30 | uVar1 << 1,7,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF );
    HAL_SCL_UTILITY_W2BMsk(u32Reg_00,u16Val_00,0x80,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(u32Reg_00,MVar9,0x20,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(u32Reg_00,MVar9,0x40,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(u32Reg_00,MVar9,0x10,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    u32Reg = iVar6 + 0x122706;
    HAL_SCL_UTILITY_W2BMsk(u32Reg,local_40,0x300,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(u32Reg,local_3c,0xc00,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(u32Reg,local_38,0x3000,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(u32Reg,0,0xff,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(u32Reg_00,u16Val,0x4000,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(u32Reg,local_4c,0x8000,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(iVar6 + 0x12279cU,local_34,0xff,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(iVar6 + 0x12279cU,sVar5 << 8,0xff00,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(iVar6 + 0x12279e,local_34,0xff,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
}

static void _HAL_SCL_CHIP_SetFlipCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_BOOL MVar1;
    MI_U32 u32Reg;
    MI_U16 MVar3;
    int iVar4;
    int iVar2;

    iVar4 = 0;
    MVar1 = pstCtx->astHalPipeRes[enPortId].stAttr.bFlip;
    if (MVar1 == 0)
    {
        MVar3 = 0;
    }
    else
        MVar3 = 0x1000;
    HAL_SCL_UTILITY_W2BMsk(enPortId * 0x100 + 0x122704,MVar3,0x1000,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF) ;
    if (MVar1 == 0)
    {
        MVar3 = 0;
    }
    else
        MVar3 = 0x8000;
    do
    {
        if (enPortId == E_MHAL_SCL_OUTPUT_PORT0)
        {
            iVar2 = 0x125302;
        }
        else if (enPortId == E_MHAL_SCL_OUTPUT_PORT1)
        {
            iVar2 = 0x125402;
        }
        else
        {
            iVar2 = 0x125502;
            if ((enPortId != E_MHAL_SCL_OUTPUT_PORT2) && (iVar2 = 0x125602, enPortId != E_MHAL_SCL_OUTPUT_PORT3))
                iVar2 = 0x125302;
        }
        u32Reg = iVar2 + iVar4;
        iVar4 = iVar4 + 0x40;
        HAL_SCL_UTILITY_W2BMsk(u32Reg,MVar3,0x8000,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    } while (iVar4 != 0xc0);
}

static void _HAL_SCL_CHIP_SetMirrorCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    MI_BOOL MVar1;
    MI_U32 u32Reg;
    MI_U16 MVar3;
    int iVar4;
    int iVar2;

    iVar4 = 0;
    MVar1 = pstChnRes->astHalPipeRes[enPortId].stAttr.bMirror;
    if (MVar1 == 0)
    {
        MVar3 = 0;
    }
    else
        MVar3 = 0x2000;
    HAL_SCL_UTILITY_W2BMsk(enPortId * 0x100 + 0x122704,MVar3,0x2000,pstChnRes, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    if (MVar1 == 0)
    {
        MVar3 = 0;
    }
    else
        MVar3 = 0x4000;
    do
    {
        if (enPortId == E_MHAL_SCL_OUTPUT_PORT0)
        {
            iVar2 = 0x125302;
        }
        else if (enPortId == E_MHAL_SCL_OUTPUT_PORT1)
        {
            iVar2 = 0x125402;
        }
        else
        {
            iVar2 = 0x125502;
            if ((enPortId != E_MHAL_SCL_OUTPUT_PORT2) && (iVar2 = 0x125602, enPortId != E_MHAL_SCL_OUTPUT_PORT3))
                iVar2 = 0x125302;
        }
        u32Reg = iVar2 + iVar4;
        iVar4 = iVar4 + 0x40;
        HAL_SCL_UTILITY_W2BMsk(u32Reg,MVar3,0x4000,pstChnRes,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    } while (iVar4 != 0xc0);
}

static void _HAL_SCL_CHIP_SetRdmaEn(MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U16 u16Val;
    u32 uVar1;
    MI_U16 MVar2;
    MI_U32 u32Reg;
    MI_U32 u32Reg_00;
    MI_U32 u32FifoSize[3];
    MI_U32 u32FifoStart[3];

    MVar2 = pstCtx->astHalPipeRes[10].u16Plane;
    if (MVar2 == 1)
    {
        u32FifoSize[0] = 2;
    }
    else
    {
        u32FifoSize[0] = 1;
        if (MVar2 != 2)
        {
            u32FifoSize[2] = 0;
            u32FifoStart[1] = 2;
            u32FifoStart[2] = 3;
        }
        else
            u32FifoStart[1] = 1;
        u32FifoSize[1] = (MI_U32)(MVar2 == 2);
    }
    u32FifoStart[0] = 0;
    uVar1 = 0;
    do
    {
        u32Reg = uVar1 * 0x40 + 0x125100;
        MVar2 = (MI_U16)((1 << (uVar1 & 0xff)) << 8);
        if ((uVar1 & 0xffff) < (u32)pstCtx->astHalPipeRes[10].u16Plane)
        {
            HAL_SCL_UTILITY_W2BMsk(u32Reg,(u16)bEn,1,pstCtx,enRegMd);
            u32Reg_00 = uVar1 * 0x40 + 0x125102;
            HAL_SCL_UTILITY_W2BMsk(u32Reg_00,(MI_U16)(u32FifoSize[uVar1] << 8),0x700,pstCtx,enRegMd);
            HAL_SCL_UTILITY_W2BMsk(u32Reg_00,(MI_U16)(u32FifoStart[uVar1] << 0xc),0x3000,pstCtx,enRegMd);
            u16Val = 0;
        }
        else
        {
            HAL_SCL_UTILITY_W2BMsk(u32Reg,0,1,pstCtx,enRegMd);
            u16Val = MVar2;
        }
        uVar1 = uVar1 + 1;
        HAL_SCL_UTILITY_W2BMsk(0x121292,u16Val,MVar2,pstCtx,enRegMd);
        HAL_SCL_UTILITY_W2BMsk(u32Reg,bEn ^ 1,4,pstCtx,enRegMd);
    } while (uVar1 != 3);
}

static void _HAL_SCL_CHIP_SetRdmaLiveClkEn(MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U16 u16Val;

    if (bEn == 0)
    {
        u16Val = 0;
    }
    else
        u16Val = 0x8000;
    HAL_SCL_UTILITY_W2BMsk(0x121202,u16Val,0x8000,pstCtx,enRegMd);
}

static void _HAL_SCL_CHIP_SetRdmaCscY2REn(MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U16 u16Val;

    HAL_SCL_UTILITY_W2BMsk(0x1212a0,(u16)bEn,1,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(0x1212a4,(u16)bEn,1,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(0x1212a6,(u16)bEn,1,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    if (bEn == 0)
    {
        u16Val = 0;
    }
    else
        u16Val = 0x10;
    HAL_SCL_UTILITY_W2BMsk(0x1212a6,u16Val,0x10,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
}

static void _HAL_SCL_CHIP_SetAllWdmaCscY2RModeEn(MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U16 u16Val;

    if (bEn == 0)
    {
        u16Val = 0;
    }
    else
        u16Val = 2;
    HAL_SCL_UTILITY_W2BMsk(0x1227a0,u16Val,2,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(0x1228a0,u16Val,2,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(0x1229a0,u16Val,2,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
}

static void _HAL_SCL_CHIP_SetRdmaCfg(MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    u16 uVar1;
    u16 uVar2;
    MI_U16 MVar3;
    MI_SYS_PixelFormat_e MVar4;
    u32 uVar5;
    MI_BOOL MVar6;
    u32 uVar7;
    MI_U16 u16Val;
    MI_U16 u16Val_00;

    MVar4 = pstCtx->astHalPipeRes[10].stAttr.eFormat;
    if (MVar4 - E_MI_SYS_PIXEL_FRAME_YUV422_YVYU < 2)
    {
        uVar1 = 1;
    LAB_60013130:
        uVar2 = (u16)(MVar4 == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY);
        if ((2 < MVar4 - E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420) && (MVar4 != E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR))
            goto LAB_6001314a;
        uVar7 = 1;
    }
    else
    {
        uVar1 = (u16)(MVar4 == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21);
        if (MVar4 != E_MI_SYS_PIXEL_FRAME_YUV422_UYVY)
            goto LAB_60013130;
        uVar2 = 1;
    LAB_6001314a:
        uVar7 = (u32)(MVar4 == E_MI_SYS_PIXEL_FRAME_GRAY8);
    }
    uVar5 = MVar4 - E_MI_SYS_PIXEL_FRAME_ARGB8888;
    if (uVar5 < 3)
    {
        MVar6 = 1;
        _HAL_SCL_CHIP_SetRdmaCscY2REn(1,pstCtx);
        MVar4 = pstCtx->astHalPipeRes[10].stAttr.eFormat;
        if (MVar4 == E_MI_SYS_PIXEL_FRAME_BGRA8888)
        {
            MVar3 = 0xc00;
            u16Val_00 = 0x200;
            u16Val = 0x1000;
            goto LAB_60013198;
        }
        if (MVar4 != E_MI_SYS_PIXEL_FRAME_ABGR8888)
        {
            if (MVar4 == E_MI_SYS_PIXEL_FRAME_ARGB8888)
            {
                MVar3 = 0;
                u16Val_00 = 0x100;
                u16Val = 0x2000;
            }
            else
            {
                MVar3 = 0x400;
                u16Val_00 = 0x200;
                u16Val = 0x3000;
            }
            goto LAB_60013198;
        }
        MVar3 = 0x800;
        u16Val_00 = 0x100;
    }
    else
    {
        MVar3 = 0;
        _HAL_SCL_CHIP_SetRdmaCscY2REn(0,pstCtx);
        MVar6 = pstCtx->stChnDbgInfo.bAvgMode;
        u16Val_00 = 0;
    }
    u16Val = 0;
LAB_60013198:
    HAL_SCL_UTILITY_W2BMsk(0x121204,uVar1 << 1,2,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(0x121204,0,0x800,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(0x121204,uVar2 << 0xc,0x1000,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF) ;
    HAL_SCL_UTILITY_W2BMsk(0x121220,0,0x300,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(0x121206,u16Val_00,0x300,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(0x121206,MVar3,0xc00,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(0x121206,u16Val,0x3000,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    if (uVar5 < 3)
    {
        MVar3 = 0x8000;
    }
    else
        MVar3 = 0;
    HAL_SCL_UTILITY_W2BMsk(0x121206,MVar3,0x8000,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    if (MVar6 == 0)
    {
        MVar3 = 0x100;
    }
    else if (uVar5 < 3)
    {
        MVar3 = 0;
    }
    else
        MVar3 = 0x300;
    HAL_SCL_UTILITY_W2BMsk(0x121204,MVar3,0x300,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    MVar3 = 0;
    if (MVar6 != 0)
        MVar3 = (MI_U16)(uVar7 << 4);
    HAL_SCL_UTILITY_W2BMsk(0x121204,MVar3,0x10,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(0x121204,(MI_U16)(uVar7 << 2),4,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    MVar4 = pstCtx->astHalPipeRes[10].stAttr.eFormat;
    if (MVar4 == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
    {
        MVar3 = 0x80;
    }
    else if (MVar4 - E_MI_SYS_PIXEL_FRAME_YUV422_UYVY < 3)
    {
        MVar3 = 0x80;
    }
    else
        MVar3 = 0;
    HAL_SCL_UTILITY_W2BMsk(0x121204,MVar3,0x80,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    if (pstCtx->astHalPipeRes[10].stAttr.eFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422)
    {
        MVar3 = 0x20;
    }
    else
        MVar3 = 0;
    HAL_SCL_UTILITY_W2BMsk(0x121204,MVar3,0x20,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    if (pstCtx->astHalPipeRes[10].stAttr.eFormat == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR)
    {
        MVar3 = 0x40;
    }
    else
        MVar3 = 0;
    HAL_SCL_UTILITY_W2BMsk(0x121204,MVar3,0x40,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    if (pstCtx->astHalPipeRes[10].stAttr.eFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)
    {
        MVar3 = 8;
    }
    else
        MVar3 = 0;
    HAL_SCL_UTILITY_W2BMsk(0x121204,MVar3,8,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
}

static void _HAL_SCL_CHIP_SetDecompressEn(MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U16 u16Val;

    if (bEn == 0)
    {
        u16Val = 0;
    }
    else
        u16Val = 0x8000;
    HAL_SCL_UTILITY_W2BMsk(0x1212c0,u16Val,0x8000,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
}

static void _HAL_SCL_CHIP_SetCompressEn(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U16 u16Val;

    if (bEn == 0)
    {
        u16Val = 0;
    }
    else
        u16Val = 0x8000;
    HAL_SCL_UTILITY_W2BMsk(enPortId * 0x100 + 0x1227c0,u16Val,0x8000,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF );
}

static void _HAL_SCL_CHIP_SetOutputMatchline(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U16 u16Val;
    MI_U16 u16Val_00;
    MI_BOOL bVar1;

    bVar1 = pstCtx->astHalPipeRes[enPortId].stAttr.eWdmaType != E_MHAL_VPE_WDMA_TYPE_LOW_LATENCY;
    if (bVar1)
    {
        u16Val_00 = 0;
    }
    else
        u16Val_00 = pstCtx->astHalPipeRes[enPortId].stAttr.u16MatchLine;
    u16Val = 0;
    if (!bVar1)
        u16Val = (MI_U16)(1 << (enPortId & 0xff));
    HAL_SCL_UTILITY_W2BMsk((enPortId + 0x90870) * 2,u16Val,0x1ff,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(enPortId * 0x100 + 0x122784,u16Val_00,0xffff,pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
}

static void _HAL_SCL_CHIP_SetIfcEn(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    HAL_SCL_UTILITY_W2BMsk(enPortId * 0x100 + 0x1227d6,(u16)bEn,1,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF );
    if (bEn != 0)
    {
        HAL_SCL_UTILITY_W2BMsk(0x125d06,0x11,0xffff,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        HAL_SCL_UTILITY_W2BMsk(0x121028,(MI_U16)(enPortId * 0x100),0x700,pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    }
}

static void _HAL_SCL_CHIP_SetClkCtrlEn(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U16 u16Val;

    if (bEn == 0)
    {
        u16Val = 0;
    }
    else
        u16Val = 2;
    HAL_SCL_UTILITY_W2BMsk(enPortId * 0x100 + 0x121504,u16Val,2,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
}

static void _HAL_SCL_CHIP_SetIfcSize(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    int iVar1;
    u16 u16Val;
    int b;
    u32 uVar2;

    HAL_SCL_UTILITY_W2BMsk(0x1227d4,pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Height,0xffff,pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    uVar2 = (pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Width + 0x7f) & 0xff80;
    if (pstCtx->astHalPipeRes[enPortId].stAttr.eFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        b = 8;
        iVar1 = 7;
    }
    else
    {
        b = 4;
        iVar1 = 3;
    }
    iVar1 = ((int)((u32)pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Height + iVar1) / (int)(b));
    u16Val = (short)iVar1 * (short)b;
    HAL_SCL_UTILITY_W2BMsk(0x125d10,(MI_U16)uVar2,0x1fff,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(0x125d12,u16Val,0x1fff,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(0x125d30,(MI_U16)(uVar2 >> 1),0x1fff,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    if (pstCtx->astHalPipeRes[enPortId].stAttr.eFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
        u16Val = u16Val >> 1;
    HAL_SCL_UTILITY_W2BMsk(0x125d32,u16Val,0x1fff,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
}

static void _HAL_SCL_CHIP_SetCrc(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    int iVar1;
    int iVar2;
    MHalVpeSclCrcMode_e MVar3;
    u16 uVar4;

    MVar3 = pstCtx->astHalPipeRes[enPortId].stAttr.eCrc;
    if (MVar3 == E_MHAL_VPE_SCL_CRC_NONE)
    {
        iVar2 = 0;
    }
    else
    {
        if ((MVar3 == E_MHAL_VPE_SCL_CRC_FRM_LAST) || (MVar3 == E_MHAL_VPE_SCL_CRC_AFTER_FRM))
        {
            if (enPortId == E_MHAL_SCL_INPUT_PORT)
            {
                iVar2 = 0x11;
                goto LAB_600127e0;
            }
            iVar2 = 0;
            goto LAB_6001275c;
        }
        iVar2 = 0x10;
        MVar3 = E_MHAL_VPE_SCL_CRC_READ_ONLY;
    }
    if (enPortId == E_MHAL_SCL_INPUT_PORT)
    {
    LAB_600127e0:
        for (uVar4 = 0; uVar4 < pstCtx->astHalPipeRes[10].u16Plane; uVar4 = uVar4 + 1)
        {
            HAL_SCL_UTILITY_W2BMsk((u32)uVar4 * 0x40 + 0x125118,(MI_U16)(iVar2 << 8),0x3f00,pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
            HAL_SCL_UTILITY_W2BMsk((u32)uVar4 * 0x40 + 0x125128,(MI_U16)MVar3,3,pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        }
        return;
    }
LAB_6001275c:
    for (uVar4 = 0; uVar4 < pstCtx->astHalPipeRes[enPortId].u16Plane; uVar4 = uVar4 + 1)
    {
        iVar1 = 0x125318;
        if (enPortId != E_MHAL_SCL_OUTPUT_PORT0)
        {
            if (enPortId == E_MHAL_SCL_OUTPUT_PORT1)
            {
                iVar1 = 0x125418;
            }
            else if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
            {
                iVar1 = 0x125518;
            }
            else
            {
                iVar1 = 0x125618;
                if (enPortId != E_MHAL_SCL_OUTPUT_PORT3)
                    iVar1 = 0x125318;
            }
        }
        HAL_SCL_UTILITY_W2BMsk(iVar1 + (u32)uVar4 * 0x40,(MI_U16)(iVar2 << 8),0x3f00,pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        if (enPortId == E_MHAL_SCL_OUTPUT_PORT0)
        {
            iVar1 = 0x125328;
        }
        else if (enPortId == E_MHAL_SCL_OUTPUT_PORT1)
        {
            iVar1 = 0x125428;
        }
        else if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
        {
            iVar1 = 0x125528;
        }
        else
        {
            iVar1 = 0x125328;
            if (enPortId == E_MHAL_SCL_OUTPUT_PORT3)
                iVar1 = 0x125628;
        }
        HAL_SCL_UTILITY_W2BMsk(iVar1 + (u32)uVar4 * 0x40,(MI_U16)MVar3,3,pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    }
}

static void _HAL_SCL_CHIP_SetHvspMode(MHalVpeDmaPort_e enPortId, HAL_SCL_CHIP_HvspColorType_e enColor, HAL_SCL_CHIP_HvspSramDumpType_e enType, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U16 MVar1;
    MI_U16 u16Mask;
    MI_BOOL MVar2;
    MI_U16 MVar3;
    MI_U16 u16Mask_00;
    MI_U16 u16Mask_01;
    MI_U32 u32Reg;

    u32Reg = enPortId * 0x100 + 0x121e16;
    if (enColor == E_HAL_SCL_CHIP_HVSP_COLOR_Y)
    {
        if (enType == E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_H)
        {
            u16Mask_01 = 0x80;
            u16Mask_00 = 0x40;
            u16Mask = 1;
            MVar2 = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspHBicubicEn;
            MVar1 = 0;
            if (pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspHEn != 0)
                MVar1 = 1;
        }
        else
        {
            if (enType != E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_V)
                goto LAB_600124a2;
            u16Mask_01 = 0x8000;
            u16Mask_00 = 0x4000;
            u16Mask = 0x100;
            MVar2 = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspVBicubicEn;
            if (pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspVEn == 0)
            {
                MVar1 = 0;
            }
            else
                MVar1 = 0x100;
        }
        MVar3 = 0;
        if (MVar2 != 0)
            MVar3 = u16Mask_00;
    }
    else
    {
        if (enType == E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_H)
        {
            u16Mask_01 = 0x20;
            u16Mask_00 = 0x10;
            u16Mask = 0xe;
            MVar1 = 0xe;
            MVar3 = 0x10;
            if (pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspHEn != 0)
            {
                MVar3 = 0;
                MVar1 = 2;
                goto LAB_6001242e;
            }
        }
        else
        {
        LAB_600124a2:
            u16Mask_01 = 0x2000;
            u16Mask_00 = 0x1000;
            u16Mask = 0x600;
            MVar1 = 0x600;
            MVar3 = 0x1000;
            if (pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspVEn != 0)
            {
                MVar1 = 0x200;
                MVar3 = 0;
                goto LAB_6001242e;
            }
        }
        u16Mask_00 = MVar3;
        u16Mask = MVar1;
        MVar1 = 0;
        MVar3 = MVar1;
    }
LAB_6001242e:
    HAL_SCL_UTILITY_W2BMsk(u32Reg,MVar1,u16Mask,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(u32Reg,MVar3,u16Mask_00,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(u32Reg,0,u16Mask_01,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
}

static void _HAL_SCL_CHIP_SetHvspFactor(MHalVpeDmaPort_e enPortId, HAL_SCL_CHIP_HvspSramDumpType_e enType, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U32 u32Reg;
    int iVar1;
    int iVar2;
    MI_U32 u32Reg_00;
    MI_U32 u32Reg_01;
    int iVar3;
    u32 uVar4;

    iVar1 = enPortId * 0x100;
    if (enType == E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_H)
    {
        uVar4 = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u32HvspHRatio;
        u32Reg_01 = iVar1 + 0x121e10;
        iVar2 = 0x121e04;
        u32Reg = iVar1 + 0x121e0e;
        u32Reg_00 = iVar1 + 0x121e02;
    }
    else
    {
        uVar4 = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u32HvspVRatio;
        iVar2 = 0x121e08;
        u32Reg = iVar1 + 0x121e12;
        u32Reg_01 = iVar1 + 0x121e14;
        u32Reg_00 = iVar1 + 0x121e06;
    }
    if (uVar4 <= 0x100000)
        iVar3 = 0;
    else
        iVar3 = (uVar4 >> 1) - 0x80000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg,(MI_U16)uVar4,0xffff,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(u32Reg_01,(MI_U16)(uVar4 >> 0x10),0xff,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(u32Reg_00,(MI_U16)iVar3,0xffff,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(iVar2 + iVar1,(MI_U16)((u32)iVar3 >> 0x10),0xff,pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
}

static void _HAL_SCL_CHIP_SetCropCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    u8 bVar1;
    MI_U16 u16Val;
    int iVar2;

    iVar2 = enPortId * 0x100;
    bVar1 = pstCtx->astHalPipeRes[enPortId].stAttr.bCropEn;
    u16Val = (bVar1 != 0) ? 1 : 0;
    HAL_SCL_UTILITY_W2BMsk(iVar2 + 0x121520,u16Val,1,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(iVar2 + 0x121522,pstCtx->astHalPipeRes[10].stAttr.stSize.u16Width,0xffff,pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(iVar2 + 0x121524,pstCtx->astHalPipeRes[10].stAttr.stSize.u16Height,0xffff,pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(iVar2 + 0x121526,pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16X,0xffff,pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(iVar2 + 0x121528,pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16Width,0xffff, pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(iVar2 + 0x12152a,pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16Y,0xffff,pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(iVar2 + 0x12152c,pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16Height,0xffff, pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
}

static void _HAL_SCL_CHIP_SetDdaCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_BOOL MVar1;
    u16 u16Val;
    u16 u16Val_00;
    u16 u16Val_01;
    u16 u16Val_02;
    MI_U16 MVar2;
    u32 uVar3;
    int iVar4;
    u64 uVar5;

    iVar4 = enPortId * 0x100;
    u16Val = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaInW;
    u16Val_00 = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaInH;
    u16Val_01 = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaOutW;
    u16Val_02 = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaOutH;
    MVar1 = pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bDdaLineBufMd;
    if ((u32)u16Val == (u32)u16Val_01)
    {
        MVar2 = 0;
    }
    else
        MVar2 = 0x8000;
    HAL_SCL_UTILITY_W2BMsk(iVar4 + 0x121ec0U,MVar2,0x8000,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    uVar3 = (u32)u16Val;
    uVar5 = ((u64)((u64)(u32)u16Val_01 * 0x1000 + (((u64)(u32)((uVar3 != 0) - 1) << 32) | (u32)(uVar3 - 1))) / (u64)((u64)uVar3));
    HAL_SCL_UTILITY_W2BMsk(iVar4 + 0x121ec0U,(MI_U16)uVar5,0x1fff,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    if ((u32)u16Val_00 == (u32)u16Val_02)
    {
        MVar2 = 0;
    }
    else
        MVar2 = 0x8000;
    HAL_SCL_UTILITY_W2BMsk(iVar4 + 0x121ec2,MVar2,0x8000,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    uVar3 = (u32)u16Val_00;
    uVar5 = ((u64)((u64)(u32)u16Val_02 * 0x1000 + (((u64)(u32)((uVar3 != 0) - 1) << 32) | (u32)(uVar3 - 1))) / (u64)((u64)uVar3));
    HAL_SCL_UTILITY_W2BMsk(iVar4 + 0x121ec2,(MI_U16)uVar5,0x1fff,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(iVar4 + 0x121ec4,u16Val,0xffff,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(iVar4 + 0x121ec6,u16Val_00,0xffff,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(iVar4 + 0x121ec8,u16Val_01,0xffff,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(iVar4 + 0x121eca,u16Val_02,0xffff,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    if (MVar1 == 0)
    {
        MVar2 = 0;
    }
    else
        MVar2 = 0x2000;
    HAL_SCL_UTILITY_W2BMsk(iVar4 + 0x121ec2,MVar2,0x2000,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
}

static void _HAL_SCL_CHIP_SetHvspCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U16 MVar1;
    MI_U16 MVar2;
    int iVar3;
    MI_U32 u32Reg;
    MI_U32 u32Reg_00;

    MVar2 = 0;
    u32Reg = enPortId * 0x100 + 0x121e10;
    iVar3 = enPortId * 0x100;
    if (pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspHEn == 0)
    {
        MVar1 = 0;
    }
    else
        MVar1 = 0x100;
    HAL_SCL_UTILITY_W2BMsk(u32Reg,MVar1,0x100,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    if (pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspVEn == 0)
    {
        MVar1 = 0;
    }
    else
        MVar1 = 0x100;
    HAL_SCL_UTILITY_W2BMsk(iVar3 + 0x121e14,MVar1,0x100,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF) ;
    _HAL_SCL_CHIP_SetHvspMode(enPortId,E_HAL_SCL_CHIP_HVSP_COLOR_Y,E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_H,pstCtx);
    _HAL_SCL_CHIP_SetHvspMode(enPortId,E_HAL_SCL_CHIP_HVSP_COLOR_C,E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_H,pstCtx);
    _HAL_SCL_CHIP_SetHvspMode(enPortId,E_HAL_SCL_CHIP_HVSP_COLOR_Y,E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_V,pstCtx);
    _HAL_SCL_CHIP_SetHvspMode(enPortId,E_HAL_SCL_CHIP_HVSP_COLOR_C,E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_V,pstCtx);
    if (pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspHEn == 0)
    {
        MVar1 = 0;
    }
    else
        MVar1 = 0x200;
    HAL_SCL_UTILITY_W2BMsk(iVar3 + 0x121e18,MVar1,0x200,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF) ;
    if (pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspHEn == 0)
    {
        MVar1 = 0;
    }
    else
        MVar1 = 0x100;
    HAL_SCL_UTILITY_W2BMsk(iVar3 + 0x121e18,MVar1,0x100,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF) ;
    if (pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspVEn == 0)
    {
        MVar1 = 0;
    }
    else
        MVar1 = 0x800;
    HAL_SCL_UTILITY_W2BMsk(iVar3 + 0x121e18,MVar1,0x800,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF) ;
    if (pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspVEn == 0)
    {
        MVar1 = 0;
    }
    else
        MVar1 = 0x400;
    HAL_SCL_UTILITY_W2BMsk(iVar3 + 0x121e18,MVar1,0x400,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF) ;
    u32Reg_00 = iVar3 + 0x121e1e;
    if (pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspHFixedTblEn == 0)
    {
        MVar1 = 0;
    }
    else
        MVar1 = 0x80;
    HAL_SCL_UTILITY_W2BMsk(u32Reg_00,MVar1,0x80,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    if (pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspHFixedTblEn != 0)
        MVar2 = (u16)pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u8HvspHFixedTblId << 4;
    HAL_SCL_UTILITY_W2BMsk(u32Reg_00,MVar2,0x70,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(u32Reg_00,MVar2,0x70,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    MVar2 = 0;
    if (pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspVFixedTblEn == 0)
    {
        MVar1 = 0;
    }
    else
        MVar1 = 0x8000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg_00,MVar1,0x8000,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    if (pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspVFixedTblEn != 0)
        MVar2 = (u16)pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u8HvspVFixedTblId << 0xc;
    HAL_SCL_UTILITY_W2BMsk(u32Reg_00,MVar2,0x7000,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    _HAL_SCL_CHIP_SetHvspFactor(enPortId,E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_H,pstCtx);
    _HAL_SCL_CHIP_SetHvspFactor(enPortId,E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_V,pstCtx);
    if (pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bHvspBypassEn == 0)
    {
        MVar2 = 0;
    }
    else
        MVar2 = 0x8000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg,MVar2,0x8000,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    if (pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bVspBypassEn == 0)
    {
        MVar2 = 0;
    }
    else
        MVar2 = 0x1000;
    HAL_SCL_UTILITY_W2BMsk(u32Reg,MVar2,0x1000,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    if (pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.bLineBufMd == 0)
    {
        MVar2 = 0;
    }
    else
        MVar2 = 0x800;
    HAL_SCL_UTILITY_W2BMsk(iVar3 + 0x121e16,MVar2,0x800,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF) ;
    HAL_SCL_UTILITY_W2BMsk(iVar3 + 0x121e40,pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaOutW,0xffff,pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(iVar3 + 0x121e42,pstCtx->astHalPipeRes[enPortId].stDdaHvspCfg.u16DdaOutH,0xffff,pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(iVar3 + 0x121e44,pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Width,0xffff,pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    HAL_SCL_UTILITY_W2BMsk(iVar3 + 0x121e46,pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Height,0xffff,pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
}

static void _HAL_SCL_CHIP_DeinitLdcHandShake(MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MHalVpeWDMAType_e MVar1;

    if (pstCtx == NULL)
    {
        MVar1 = E_MHAL_VPE_WDMA_TYPE_NORMAL;
    }
    else
        MVar1 = pstCtx->astHalPipeRes[10].stAttr.eWdmaType;
    if ((pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA) && (MVar1 == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_HW_AUTOSYNC))
    {
        HAL_SCL_UTILITY_W2BMsk(0x12112c,0,2,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        HAL_SCL_UTILITY_W2BMsk(0x12112c,0,0x80,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        HAL_SCL_UTILITY_W2BMsk(0x12112e,0,0xff00,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        HAL_SCL_UTILITY_W2BMsk(0x121132,0,0xffff,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    }
}

static void _HAL_SCL_CHIP_SetLdc2SclSwControl(MI_U8 u8FrameIdx, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    HAL_SCL_UTILITY_W2BMsk(0x121134,(u16)u8FrameIdx,0xff,pstCtx,enRegMd);
    HAL_SCL_UTILITY_W2BMsk(0x12112c,0x100,0x100,pstCtx,enRegMd);
}

static void _HAL_SCL_CHIP_SetLdcHandShakeConfig(MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U16 MVar1;
    MHalVpeWDMAType_e MVar2;

    if (pstCtx == NULL)
    {
        MVar2 = E_MHAL_VPE_WDMA_TYPE_NORMAL;
    }
    else
        MVar2 = pstCtx->astHalPipeRes[10].stAttr.eWdmaType;
    if (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
    {
        if (MVar2 == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_HW_AUTOSYNC)
        {
            MVar1 = pstCtx->pstSclOutBuffConfig->stCfg[10].stBufferInfo.u16FrameIdx;
            if (pstCtx->astHalPipeRes[10].stAttr.bLdcFirstInit != 0)
            {
                if ((s8)(*(volatile u16 *)0xFD24225C) == 0 && (*(volatile u16 *)0xFD242260) == 0)
                    _HAL_SCL_CHIP_SetLdc2SclSwControl((MI_U8)MVar1,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
                pstCtx->astHalPipeRes[10].stAttr.bLdcFirstInit = 0;
            }
            HAL_SCL_UTILITY_W2BMsk(0x12112c,(MI_U16)(2 << (pstCtx->astHalPipeRes[10].stAttr.eEncDevNum & 0xff)),2, pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
            HAL_SCL_UTILITY_W2BMsk(0x12112c,0x80,0x80,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
            HAL_SCL_UTILITY_W2BMsk(0x12112e,MVar1 << 8,0xff00,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
            MVar1 = 0x10;
        }
        else
        {
            MVar1 = 0;
            HAL_SCL_UTILITY_W2BMsk(0x12112c,0,2,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
            HAL_SCL_UTILITY_W2BMsk(0x12112c,0,0x80,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
            HAL_SCL_UTILITY_W2BMsk(0x12112e,0,0xff00,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        }
        HAL_SCL_UTILITY_W2BMsk(0x121132,MVar1,0xffff,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    }
}

static void _HAL_SCL_CHIP_SetRingBufMode(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx,
                                         HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32RegBuf;
    MI_U16 u16ValBuf;
    MI_U16 u16MskBuf;
    MI_U16 u16Plane;

    for (u16Plane = 0; u16Plane < pstCtx->astHalPipeRes[enPortId].u16Plane; u16Plane++)
    {
        u32RegBuf = CHIP_DMA_REG(enPortId, u16Plane, 0x28);
        u16ValBuf = bEn ? 0x10 : 0;
        u16MskBuf = 0x30;
        HAL_SCL_UTILITY_W2BMsk(u32RegBuf, u16ValBuf, u16MskBuf, pstCtx, enRegMd);
    }
}

static void _HAL_SCL_CHIP_SetRingHoldExtMode(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    int iVar1;
    u16 uVar2;
    MI_U16 u16Val;

    if (enPortId < E_MHAL_SCL_INPUT_PORT)
    {
        if (bEn != 0)
        {
            u16Val = 0x40;
        }
        else
            u16Val = 0;
        for (uVar2 = 0; uVar2 < pstCtx->astHalPipeRes[enPortId].u16Plane; uVar2 = uVar2 + 1)
        {
            if (enPortId == E_MHAL_SCL_OUTPUT_PORT0)
            {
                iVar1 = 0x125328;
            }
            else
            {
                iVar1 = 0x125428;
                if (enPortId != E_MHAL_SCL_OUTPUT_PORT1)
                {
                    if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
                    {
                        iVar1 = 0x125528;
                    }
                    else
                    {
                        iVar1 = 0x125628;
                        if (enPortId != E_MHAL_SCL_OUTPUT_PORT3)
                            iVar1 = 0x125328;
                    }
                }
            }
            HAL_SCL_UTILITY_W2BMsk(iVar1 + (u32)uVar2 * 0x40,u16Val,0xc0,pstCtx, E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        }
    }
}

static void _HAL_SCL_CHIP_SetRingEn(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U16 u16Val;

    if (bEn == 0)
    {
        u16Val = 0;
    }
    else
        u16Val = 0x100;
    HAL_SCL_UTILITY_W2BMsk(enPortId * 0x100 + 0x122704,u16Val,0x100,pstCtx,enRegMd);
}

static MI_U32 _HAL_SCL_CHIP_GetPatRegSettingMap(MI_U32 u32SclPatRegSetDfn, HAL_SCL_COMMON_InModeType_e eInMode)
{
    int iVar1;

    if (eInMode != E_HAL_SCL_COMMON_INMODE_VIF)
    {
        if (u32SclPatRegSetDfn < 0x121060)
        {
            if ((u32SclPatRegSetDfn != 0x121034) && (u32SclPatRegSetDfn != 0x121038))
                u32SclPatRegSetDfn = 0x121030;
        }
        else
        {
            switch (u32SclPatRegSetDfn)
            {
                case 0x121060:
                case 0x121062:
                case 0x121064:
                case 0x121066:
                case 0x121068:
                case 0x12106a:
                case 0x12106c:
                case 0x12106e:
                case 0x121072:
                case 0x121074:
                case 0x121076:
                case 0x121078:
                case 0x12107a:
                case 0x12107c:
                case 0x12107e:
                    break;
                default:
                    u32SclPatRegSetDfn = 0x121030;
            }
        }
        if (eInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
        {
            iVar1 = 0x200;
        }
        else
            iVar1 = 0;
        goto LAB_6000fae6;
    }
    if (u32SclPatRegSetDfn < 0x121060)
    {
        if (u32SclPatRegSetDfn == 0x121034)
        {
            u32SclPatRegSetDfn = 0x125e14;
        }
        else if (u32SclPatRegSetDfn == 0x121038)
        {
            u32SclPatRegSetDfn = 0x125e18;
        }
        else
        {
            if (u32SclPatRegSetDfn != 0x121030)
                goto LAB_6000fbc4;
            u32SclPatRegSetDfn = 0x125e10;
        }
    }
    else
    {
        switch (u32SclPatRegSetDfn)
        {
            case 0x121060:
                u32SclPatRegSetDfn = 0x125e20;
                break;
            default:
            LAB_6000fbc4:
                u32SclPatRegSetDfn = 0x121030;
                break;
            case 0x121062:
                u32SclPatRegSetDfn = 0x125e22;
                break;
            case 0x121064:
                u32SclPatRegSetDfn = 0x125e24;
                break;
            case 0x121066:
                u32SclPatRegSetDfn = 0x125e26;
                break;
            case 0x121068:
                u32SclPatRegSetDfn = 0x125e28;
                break;
            case 0x12106a:
                u32SclPatRegSetDfn = 0x125e2a;
                break;
            case 0x12106c:
                u32SclPatRegSetDfn = 0x125e2c;
                break;
            case 0x12106e:
                u32SclPatRegSetDfn = 0x125e2e;
                break;
            case 0x121072:
                u32SclPatRegSetDfn = 0x125e32;
                break;
            case 0x121074:
                u32SclPatRegSetDfn = 0x125e34;
                break;
            case 0x121076:
                u32SclPatRegSetDfn = 0x125e36;
                break;
            case 0x121078:
                u32SclPatRegSetDfn = 0x125e38;
                break;
            case 0x12107a:
                u32SclPatRegSetDfn = 0x125e3a;
                break;
            case 0x12107c:
                u32SclPatRegSetDfn = 0x125e3c;
                break;
            case 0x12107e:
                u32SclPatRegSetDfn = 0x125e3e;
        }
    }
    iVar1 = 0;
LAB_6000fae6:
    return u32SclPatRegSetDfn + iVar1;
}

static void _HAL_SCL_CHIP_SetPatTgEn(MI_SCL_IMPL_ChnRes_t *pstCtx, const MHalVpeSclPatgenConfig_t *pPtgenCfg, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 MVar1;
    u16 u16Val;
    MHalVpeSclPatgenType_t MVar2;
    MI_U16 MVar3;
    MI_BOOL bVar4;

    MVar2 = pPtgenCfg->eType;
    bVar4 = (MVar2 & ~E_MHAL_SCL_PATGEN_TYPE_STATIC_TIMEGEN) == E_MHAL_SCL_PATGEN_TYPE_DYNAMIC;
    u16Val = (u16)bVar4;
    if (pPtgenCfg->bEnable == 0)
    {
        MVar3 = 4;
    }
    else
        MVar3 = 0;
    MVar1 = _HAL_SCL_CHIP_GetPatRegSettingMap(0x121060,pstCtx->stHalTopRes.eHalInMode);
    HAL_SCL_UTILITY_W2BMsk(MVar1,MVar3,4,pstCtx,enRegMd);
    MVar1 = _HAL_SCL_CHIP_GetPatRegSettingMap(0x121030,pstCtx->stHalTopRes.eHalInMode);
    MVar3 = (MI_U16)pPtgenCfg->bEnable;
    if (pPtgenCfg->bEnable != 0)
        MVar3 = 1;
    HAL_SCL_UTILITY_W2BMsk(MVar1,MVar3,1,pstCtx,enRegMd);
    if (pPtgenCfg->bEnable == 0)
    {
        MVar3 = 0;
    }
    else
        MVar3 = 2;
    MVar1 = _HAL_SCL_CHIP_GetPatRegSettingMap(0x121030,pstCtx->stHalTopRes.eHalInMode);
    HAL_SCL_UTILITY_W2BMsk(MVar1,MVar3,2,pstCtx,enRegMd);
    if (pPtgenCfg->bEnable == 0)
    {
        MVar3 = 0;
    }
    else
        MVar3 = 0x8000;
    MVar1 = _HAL_SCL_CHIP_GetPatRegSettingMap(0x121030,pstCtx->stHalTopRes.eHalInMode);
    HAL_SCL_UTILITY_W2BMsk(MVar1,MVar3,0x8000,pstCtx,enRegMd);
    if (pPtgenCfg->bEnable == 0)
    {
        MVar3 = 0;
    }
    else
        MVar3 = 0x10;
    MVar1 = _HAL_SCL_CHIP_GetPatRegSettingMap(0x121030,pstCtx->stHalTopRes.eHalInMode);
    HAL_SCL_UTILITY_W2BMsk(MVar1,MVar3,0x10,pstCtx,enRegMd);
    if (bVar4)
    {
        if (pPtgenCfg->bEnable == 0)
        {
            u16Val = 0;
        }
        else
            u16Val = 4;
    }
    MVar1 = _HAL_SCL_CHIP_GetPatRegSettingMap(0x121030,pstCtx->stHalTopRes.eHalInMode);
    HAL_SCL_UTILITY_W2BMsk(MVar1,u16Val,4,pstCtx,enRegMd);
    if (MVar2 - E_MHAL_SCL_PATGEN_TYPE_STATIC_TIMEGEN < 2)
    {
        MVar3 = (MI_U16)pPtgenCfg->bEnable;
        if (pPtgenCfg->bEnable != 0)
            MVar3 = 1;
    }
    else
        MVar3 = 0;
    MVar1 = _HAL_SCL_CHIP_GetPatRegSettingMap(0x121060,pstCtx->stHalTopRes.eHalInMode);
    HAL_SCL_UTILITY_W2BMsk(MVar1,MVar3,1,pstCtx,enRegMd);
    MVar1 = _HAL_SCL_CHIP_GetPatRegSettingMap(0x121038,pstCtx->stHalTopRes.eHalInMode);
    MVar3 = (MI_U16)pPtgenCfg->bEnable;
    if (pPtgenCfg->bEnable != 0)
        MVar3 = 1;
    HAL_SCL_UTILITY_W2BMsk(MVar1,MVar3,1,pstCtx,enRegMd);
}

static void _HAL_SCL_CHIP_SetReqNumCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    int iVar1;
    MI_U16 u16Val;
    MI_U32 u32Reg;
    int iVar2;
    short sVar3;
    u16 uVar4;

    if (gp_stSclModDbgParams->pstModuleDbgAttr->bReqLen != 0)
    {
        if (pstCtx->astHalPipeRes[enPortId].stAttr.bMirror == 0)
        {
            sVar3 = 0;
            if (pstCtx->astHalPipeRes[enPortId].stAttr.eWdmaType != E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_IMI)
            {
                if (pstCtx->astHalPipeRes[enPortId].stAttr.eCompress == E_MI_SYS_COMPRESS_MODE_IFC)
                {
                    sVar3 = 4;
                }
                else
                    sVar3 = 5;
            }
        }
        else
            sVar3 = 0;
        uVar4 = 0;
        if (pstCtx->astHalPipeRes[enPortId].stAttr.eFormat - E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR < 2)
        {
            u16Val = 0x20;
        }
        else
            u16Val = 0x37;
        for (; uVar4 < pstCtx->astHalPipeRes[enPortId].u16Plane; uVar4 = uVar4 + 1)
        {
            iVar1 = (u32)uVar4 * 0x40;
            if (enPortId == E_MHAL_SCL_INPUT_PORT)
            {
                iVar2 = 0x12512c;
                u32Reg = iVar1 + 0x125114;
            }
            else
            {
                if (enPortId == E_MHAL_SCL_OUTPUT_PORT0)
                {
                    iVar2 = 0x125314;
                }
                else if (enPortId == E_MHAL_SCL_OUTPUT_PORT1)
                {
                    iVar2 = 0x125414;
                }
                else if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
                {
                    iVar2 = 0x125514;
                }
                else
                {
                    iVar2 = 0x125614;
                    if (enPortId != E_MHAL_SCL_OUTPUT_PORT3)
                        iVar2 = 0x125314;
                }
                u32Reg = iVar2 + iVar1;
                if (enPortId == E_MHAL_SCL_OUTPUT_PORT0)
                {
                    iVar2 = 0x12532c;
                }
                else if (enPortId == E_MHAL_SCL_OUTPUT_PORT1)
                {
                    iVar2 = 0x12542c;
                }
                else if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
                {
                    iVar2 = 0x12552c;
                }
                else
                {
                    iVar2 = 0x12562c;
                    if (enPortId != E_MHAL_SCL_OUTPUT_PORT3)
                        iVar2 = 0x12532c;
                }
            }
            HAL_SCL_UTILITY_W2BMsk(u32Reg,sVar3 << 0xc,0x7000,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
            if (pstCtx->stHalTopRes.eHalInMode - E_HAL_SCL_COMMON_INMODE_RDMA < 2)
                HAL_SCL_UTILITY_W2BMsk(u32Reg + 2,sVar3 << 0xc,0x7000,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
            HAL_SCL_UTILITY_W2BMsk(u32Reg,u16Val,0x1ff,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
            HAL_SCL_UTILITY_W2BMsk(iVar2 + iVar1,u16Val,0x1ff,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        }
    }
}

static void _HAL_SCL_CHIP_SetSgwdmaTrig(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    u8 bVar1;
    int iVar2;
    MI_U16 MVar3;
    u16 uVar4;
    MI_U32 u32Reg;
    u16 uVar5;

    uVar5 = 0;
    while (uVar5 < pstCtx->astHalPipeRes[enPortId].u16Plane)
    {
        if (pstCtx->astHalPipeRes[enPortId].stAttr.eFormat == E_MI_SYS_PIXEL_FRAME_GRAY8)
        {
            uVar4 = (u16)(uVar5 == 1);
        }
        else
            uVar4 = 0;
        if (enPortId == E_MHAL_SCL_OUTPUT_PORT0)
        {
            iVar2 = 0x125308;
        }
        else
        {
            iVar2 = 0x125408;
            if (enPortId != E_MHAL_SCL_OUTPUT_PORT1)
            {
                if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
                {
                    iVar2 = 0x125508;
                }
                else
                {
                    iVar2 = 0x125608;
                    if (enPortId != E_MHAL_SCL_OUTPUT_PORT3)
                        iVar2 = 0x125308;
                }
            }
        }
        bVar1 = pstCtx->pstSclOutBuffConfig->stCfg[enPortId].bEn;
        MVar3 = (MI_U16)bVar1;
        if (bVar1 != 0)
            MVar3 = uVar4 << 0xf;
        HAL_SCL_UTILITY_W2BMsk(iVar2 + (u32)uVar5 * 0x40,MVar3,0x8000,pstCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
        if (enPortId == E_MHAL_SCL_OUTPUT_PORT0)
        {
            iVar2 = 0x125300;
        }
        else if (enPortId == E_MHAL_SCL_OUTPUT_PORT1)
        {
            iVar2 = 0x125400;
        }
        else if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
        {
            iVar2 = 0x125500;
        }
        else
        {
            iVar2 = 0x125600;
            if (enPortId != E_MHAL_SCL_OUTPUT_PORT3)
                iVar2 = 0x125300;
        }
        u32Reg = (u32)uVar5 * 0x40 + iVar2;
        uVar5 = uVar5 + 1;
        bVar1 = pstCtx->pstSclOutBuffConfig->stCfg[enPortId].bEn;
        MVar3 = (MI_U16)bVar1;
        if (bVar1 != 0)
            MVar3 = 1;
        HAL_SCL_UTILITY_W2BMsk(u32Reg,MVar3,1,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
        if (pstCtx->pstSclOutBuffConfig->stCfg[enPortId].bEn == 0)
        {
            MVar3 = 0;
        }
        else
            MVar3 = 0x10;
        HAL_SCL_UTILITY_W2BMsk(u32Reg,MVar3,0x10,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
    }
    if (pstCtx->pstSclOutBuffConfig->stCfg[enPortId].bEn == 0)
    {
        MVar3 = 0;
    }
    else
        MVar3 = 4;
    HAL_SCL_UTILITY_W2BMsk(enPortId * 0x100 + 0x1227d6,MVar3,4,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
}

static void _HAL_SCL_CHIP_SetRdmaTrig(MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U16 u16Val;
    u16 uVar1;
    MI_U32 u32Reg;

    u16Val = 0;
    u32Reg = 0;
    for (uVar1 = 0; uVar1 < pstCtx->astHalPipeRes[10].u16Plane; uVar1 = uVar1 + 1)
    {
        u32Reg = (uVar1 + 0x4944) * 0x40;
        HAL_SCL_UTILITY_W2BMsk(u32Reg,0x10,0x10,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
        u16Val = 0x10;
    }
    if (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
    {
        u16Val = 1;
        u32Reg = 0x1210a0;
    }
    HAL_SCL_UTILITY_W2BMsk(u32Reg,u16Val,u16Val,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
}

static void _HAL_SCL_CHIP_SetRealtimeHkEn(MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg = 0;
    MI_U16 u16Val;
    MI_U16 u16Msk = 0;

    if (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)
    {
        u32Reg = 0x121004;
        u16Msk = 0x8000;
    }
    else if (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_VIF)
    {
        u32Reg = 0x121006;
        u16Msk = 0x8000;
    }
    u16Val = bEn ? u16Msk : 0;
    HAL_SCL_UTILITY_W2BMsk(u32Reg, u16Val, u16Msk, pstCtx, enRegMd);
}

static void _HAL_SCL_CHIP_SetHvspTabClkForce(MI_BOOL bEn, MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    int iVar1;
    MHalVpeDmaPort_e MVar2;
    MI_U16 u16Val;

    if (enPortId == E_MHAL_SCL_PORT_MAX)
    {
        enPortId = E_MHAL_SCL_OUTPUT_PORT2;
    }
    else if (E_MHAL_SCL_OUTPUT_PORT2 < enPortId)
        enPortId = E_MHAL_SCL_OUTPUT_PORT0;
    MVar2 = E_MHAL_SCL_OUTPUT_PORT0;
    if (bEn == 0)
    {
        u16Val = 2;
    }
    else
        u16Val = 0;
    do
    {
        iVar1 = MVar2 * 0x100;
        MVar2 = MVar2 + E_MHAL_SCL_OUTPUT_PORT1;
        HAL_SCL_UTILITY_W2BMsk(iVar1 + 0x121e00,u16Val,2,pstCtx,enRegMd);
    } while (MVar2 <= enPortId);
}

static void _HAL_SCL_CHIP_SetHvspEngGate(MI_BOOL bEn, MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Reg;
    MHalVpeDmaPort_e enPortId_00;
    MHalVpeDmaPort_e MVar1;
    MI_U16 u16Val;

    if (enPortId == E_MHAL_SCL_PORT_MAX)
    {
        enPortId = E_MHAL_SCL_OUTPUT_PORT2;
    }
    else if (E_MHAL_SCL_OUTPUT_PORT2 < enPortId)
        enPortId = E_MHAL_SCL_OUTPUT_PORT0;
    if (bEn == 0)
    {
        u16Val = 4;
        enPortId_00 = E_MHAL_SCL_OUTPUT_PORT0;
    }
    else
    {
        u16Val = 0;
        enPortId_00 = E_MHAL_SCL_OUTPUT_PORT0;
    }
    do
    {
        u32Reg = enPortId_00 * 0x100 + 0x121e00;
        HAL_SCL_UTILITY_W2BMsk(u32Reg,(u16)(bEn == 0),1,pstCtx,enRegMd);
        HAL_SCL_UTILITY_W2BMsk(u32Reg,u16Val,4,pstCtx,enRegMd);
        MVar1 = enPortId_00 + E_MHAL_SCL_OUTPUT_PORT1;
        _HAL_SCL_CHIP_SetHvspTabClkForce(bEn,enPortId_00,pstCtx,enRegMd);
        enPortId_00 = MVar1;
    } while (MVar1 <= enPortId);
}

static void _HAL_SCL_CHIP_UpdateHvspSramTbl(MI_SCL_IMPL_ChnRes_t *pstCtx, MHalVpeDmaPort_e enPortId, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    _HAL_SCL_CHIP_SetHvspTabClkForce(0,enPortId,pstCtx,enRegMd);
    _HAL_SCL_CHIP_SetHvspFilterTbl((MI_U16)enPortId,enPortId,pstCtx,enRegMd);
    _HAL_SCL_CHIP_SetHvspFilterTbl((MI_U16)enPortId,enPortId + E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_H,pstCtx,enRegMd);
    _HAL_SCL_CHIP_SetHvspTabClkForce(1,enPortId,pstCtx,enRegMd);
    HAL_SCL_UTILITY_RegFire(pstCtx,enRegMd);
}

static void _HAL_SCL_CHIP_SetRegFlip(MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U16 *pMVar1;
    MI_U16 *pMVar2;
    MI_BOOL bVar3;
    MI_BOOL bEn;
    MI_U32 *pMVar4;
    MI_U32 u32Reg;
    HAL_SCL_COMMON_InModeType_e HVar5;
    MHalVpeWDMAType_e MVar6;
    MI_U16 u16Mask;
    MI_SCL_IMPL_ModuleDbglAttr_t *pMVar7;
    HAL_SCL_UTILITY_CmdReg_t *pHVar8;
    MHalVpeDmaPort_e MVar9;
    u8 *puVar10;
    MHalSclOutputMode_e MVar11;
    MHalSclOutputMode_e MVar12;
    MI_SCL_IMPL_ModuleRes_t *pMVar13;

    bEn = 0;
    MVar9 = E_MHAL_SCL_OUTPUT_PORT0;
    pHVar8 = gp_stSclModDbgParams->pstModuleDbgAttr->stDevDbgAttr[pstCtx->devId].astDebugCmd;
    do
    {
        if ((1 << (MVar9 & 0xff) & pstCtx->stHalTopRes.eOutMode) != E_MHAL_SCL_OUTPUT_MODE_INVALID)
        {
            _HAL_SCL_CHIP_SetPortClkEn(MVar9,pstCtx->pstSclOutBuffConfig->stCfg[MVar9].bEn,pstCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
            if ((pstCtx->stHalTopRes.eHalInMode - E_HAL_SCL_COMMON_INMODE_RDMA < 2) && (pstCtx->pstSclOutBuffConfig->stCfg[MVar9].bEn != 0))
                bEn = 1;
        }
        MVar9 = MVar9 + E_MHAL_SCL_OUTPUT_PORT1;
    } while (MVar9 != E_MHAL_SCL_OUTPUT_PORT3);
    if (pstCtx->stHalTopRes.eHalInMode - E_HAL_SCL_COMMON_INMODE_RDMA < 2)
        _HAL_SCL_CHIP_SetRdmaLiveClkEn(bEn,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
    HVar5 = pstCtx->stHalTopRes.eHalInMode;
    if (HVar5 == E_HAL_SCL_COMMON_INMODE_ISP)
    {
        u16Mask = 2;
    }
    else
    {
        if (HVar5 != E_HAL_SCL_COMMON_INMODE_VIF)
            goto LAB_600118a4;
        u16Mask = 4;
    }
    HAL_SCL_UTILITY_W2BMsk(0x121002,0,u16Mask,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
LAB_600118a4:
    HAL_SCL_UTILITY_RegFire(pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
    pMVar13 = &g_stSclModRes;
    HAL_SCL_UTILITY_RegFire(pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
    MVar9 = E_MHAL_SCL_OUTPUT_PORT0;
    do
    {
        if (((1 << (MVar9 & 0xff) & pstCtx->stHalTopRes.eOutMode) != E_MHAL_SCL_OUTPUT_MODE_INVALID) && ((int)(pMVar13->au32FilterTblState[0] << 0x1d) < 0))
        {
            _HAL_SCL_CHIP_UpdateHvspSramTbl(pstCtx,MVar9,MVar9 + E_HAL_SCL_UTILITY_REG_MODE_SRAM_TBL_BUF_0);
            pMVar13->au32FilterTblState[0] = pMVar13->au32FilterTblState[0] & 0xfffffffb;
        }
        MVar9 = MVar9 + E_MHAL_SCL_OUTPUT_PORT1;
        pMVar13 = (MI_SCL_IMPL_ModuleRes_t *)&pMVar13->stDevRes[0].u32CreateChnNum;
    } while (MVar9 != E_MHAL_SCL_OUTPUT_PORT3);
    puVar10 = (u8 *)(pHVar8 + 0x10);
    do
    {
        pMVar4 = &pHVar8->u32Addr;
        if (*pMVar4 == 0)
            break;
        pMVar1 = &pHVar8->u16Mask;
        pMVar2 = &pHVar8->u16Data;
        pHVar8 = pHVar8 + 1;
        HAL_SCL_UTILITY_W2BMsk(*pMVar4,*pMVar2,*pMVar1,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
    } while ((HAL_SCL_UTILITY_CmdReg_t *)puVar10 != pHVar8);
    HAL_SCL_UTILITY_W2BMsk(0x121eb2,0,(MI_U16)(1 << (pstCtx->stHalTopRes.eHalInMode & 0xff)),pstCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
    HVar5 = pstCtx->stHalTopRes.eHalInMode;
    if (HVar5 == E_HAL_SCL_COMMON_INMODE_ISP)
    {
        u32Reg = 0x121eb0;
    }
    else if (HVar5 == E_HAL_SCL_COMMON_INMODE_VIF)
    {
        u32Reg = 0x121fb0;
    }
    else
    {
        u32Reg = 0x1220b0;
        if (HVar5 != E_HAL_SCL_COMMON_INMODE_RDMA)
            u32Reg = 0;
    }
    bVar3 = 0;
    MVar11 = E_MHAL_SCL_OUTPUT_MODE_INVALID;
    MVar9 = E_MHAL_SCL_OUTPUT_PORT0;
    HAL_SCL_UTILITY_W2BMsk(u32Reg,g_stSclModRes.astIrqInfo[HVar5].stIrqSt.u16ProcCnt,0xffff,pstCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
    HAL_SCL_IRQ_CmdqIntMskEn(1,pstCtx->stHalTopRes.eHalInMode,pstCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
    do
    {
        MVar12 = 1 << (MVar9 & 0xff);
        if ((MVar12 & pstCtx->stHalTopRes.eOutMode) != E_MHAL_SCL_OUTPUT_MODE_INVALID)
        {
            pMVar7 = gp_stSclModDbgParams->pstModuleDbgAttr;
            MVar6 = pstCtx->astHalPipeRes[MVar9].stAttr.eWdmaType;
            if (pMVar7->abMringFirst[MVar9] == 0)
            {
                if (MVar6 != E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_MULTI_RING)
                    pMVar7->abMringFirst[MVar9] = 1;
            }
            else if (MVar6 == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_MULTI_RING)
            {
                pMVar7->abMringFirst[MVar9] = 0;
                _HAL_SCL_CHIP_SetMultiRingHwStartClear(MVar9,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
            }
            _HAL_SCL_CHIP_SetSgwdmaTrig(MVar9,pstCtx);
            if ((pstCtx->pstSclOutBuffConfig->stCfg[MVar9].bEn != 0) && (MVar11 = MVar11 | MVar12, pstCtx->stHalTopRes.eHalInMode < E_HAL_SCL_COMMON_INMODE_RDMA) )
                bVar3 = 1;
        }
        MVar9 = MVar9 + E_MHAL_SCL_OUTPUT_PORT1;
    } while (MVar9 != E_MHAL_SCL_OUTPUT_PORT3);
    if (bVar3)
        _HAL_SCL_CHIP_SetRealtimeHkEn(1,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
    HAL_SCL_UTILITY_W2BMsk(0x121026,(MI_U16)MVar11,(MI_U16)MVar11,pstCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
    _HAL_SCL_CHIP_SetPatTgEn(pstCtx,&pstCtx->stHalTopRes.stPatCfg,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
    if ((pstCtx->stHalTopRes.eHalInMode - E_HAL_SCL_COMMON_INMODE_RDMA < 2) && (bEn))
        _HAL_SCL_CHIP_SetRdmaTrig(pstCtx);
    HAL_SCL_UTILITY_RegFire(pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
}

static void _HAL_SCL_CHIP_SetSwIfcReset(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U16 u16Mask;
    MI_U16 u16Val;

    u16Mask = (MI_U16)(0x11 << (enPortId & 0xff));
    u16Val = u16Mask;
    if (bEn == 0)
        u16Val = 0;
    HAL_SCL_UTILITY_W2BMsk(0x125d0a,u16Val,u16Mask,pstCtx,enRegMd);
}

static void _HAL_SCL_CHIP_SetRegenVSyncMode(HAL_SCL_COMMON_InModeType_e enHalInMode)
{
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U16 u16Mask;

    if (enHalInMode == E_HAL_SCL_COMMON_INMODE_ISP)
    {
        u16Mask = 6;
    }
    else
    {
        if (enHalInMode != E_HAL_SCL_COMMON_INMODE_VIF)
        {
            if (enHalInMode != E_HAL_SCL_COMMON_INMODE_RDMA)
                return;
            u32Reg = 0x1210a0;
            u16Mask = 6;
            u16Val = 4;
            goto LAB_600115d2;
        }
        u16Mask = 0x600;
    }
    u32Reg = 0x121080;
    u16Val = 0;
LAB_600115d2:
    HAL_SCL_UTILITY_W2BMsk(u32Reg,u16Val,u16Mask,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU );
}

static void _HAL_SCL_CHIP_SetRegenVSyncStartPoint(void)
{
    HAL_SCL_UTILITY_W2BMsk(0x1210a4,0x700,0xffff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
}

static void _HAL_SCL_CHIP_SetRdmaCscY2RMatrix(void)
{
    HAL_SCL_UTILITY_W2BMsk(0x1212aa,0x1c2,0x1fff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(0x1212ac,0x1e87,0x1fff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(0x1212ae,0x1fb7,0x1fff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(0x1212b0,0x107,0x1fff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(0x1212b2,0x204,0x1fff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(0x1212b4,100,0x1fff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(0x1212b6,0x1f68,0x1fff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(0x1212b8,0x1ed6,0x1fff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(0x1212ba,0x1c2,0x1fff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
}

static void _HAL_SCL_CHIP_DmaInit(void)
{
    MHalVpeDmaPort_e MVar1;
    u32 uVar2;
    MHalVpeDmaPort_e enPortId;

    uVar2 = 0;
    enPortId = E_MHAL_SCL_OUTPUT_PORT0;
    do
    {
        _HAL_SCL_CHIP_SetHandshakeForce(enPortId,0,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        MVar1 = enPortId & 0xff;
        enPortId = enPortId + E_MHAL_SCL_OUTPUT_PORT1;
        uVar2 = uVar2 | ((1 << MVar1) & 0xffffU);
    } while (enPortId != E_MHAL_SCL_OUTPUT_PORT3);
    HAL_SCL_UTILITY_W2BMsk(0x121022,(MI_U16)uVar2,(MI_U16)uVar2,NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(0x121016,0x400,0x400,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU) ;
    _HAL_SCL_CHIP_SetRegenVSyncMode(E_HAL_SCL_COMMON_INMODE_ISP);
    _HAL_SCL_CHIP_SetRegenVSyncMode(E_HAL_SCL_COMMON_INMODE_VIF);
    _HAL_SCL_CHIP_SetRegenVSyncMode(E_HAL_SCL_COMMON_INMODE_RDMA);
    _HAL_SCL_CHIP_SetRegenVSyncStartPoint();
    _HAL_SCL_CHIP_SetWdmaCscY2RMatrix();
    _HAL_SCL_CHIP_SetRdmaCscY2RMatrix();
}

void HAL_SCL_CHIP_MirFlip(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstChnRes)
{
    if (enPortId < E_MHAL_SCL_OUTPUT_PORT3)
    {
        _HAL_SCL_CHIP_SetMirrorCfg(enPortId,pstChnRes);
        _HAL_SCL_CHIP_SetFlipCfg(enPortId,pstChnRes);
        return;
    }
}

void HAL_SCL_CHIP_Dma(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    u32 uVar1;
    MI_BOOL bEn;

    if (enPortId < E_MHAL_SCL_OUTPUT_PORT3)
    {
        _HAL_SCL_CHIP_SetWdmaEn(enPortId,1,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        _HAL_SCL_CHIP_SetWdmaCfg(enPortId,pstCtx);
        _HAL_SCL_CHIP_SetOutputMatchline(enPortId,pstCtx);
        _HAL_SCL_CHIP_SetCompressEn(enPortId,pstCtx->astHalPipeRes[enPortId].stAttr.eCompress == E_MI_SYS_COMPRESS_MODE_TO_6BIT,pstCtx);
        _HAL_SCL_CHIP_SetIfcEn(enPortId,pstCtx->astHalPipeRes[enPortId].stAttr.eCompress == E_MI_SYS_COMPRESS_MODE_IFC,pstCtx);
        uVar1 = CamOsChipRevision();
        if (uVar1 == 1)
        {
            if ((pstCtx->astHalPipeRes[enPortId].stAttr.eCompress != E_MI_SYS_COMPRESS_MODE_IFC) || (bEn = 0, pstCtx->stHalTopRes.eHalInMode != E_HAL_SCL_COMMON_INMODE_ISP))
                bEn = 1;
            _HAL_SCL_CHIP_SetClkCtrlEn(enPortId,bEn,pstCtx);
        }
        if (pstCtx->astHalPipeRes[enPortId].bJpeUnlock == 1)
        {
            _HAL_SCL_CHIP_SetJpeLock(enPortId,0,pstCtx);
        }
        else if (pstCtx->astHalPipeRes[enPortId].bVencUnlock == 1)
            _HAL_SCL_CHIP_SetVencLock(enPortId,0,pstCtx);
    }
    else
    {
        if (enPortId != E_MHAL_SCL_INPUT_PORT)
            return;
        _HAL_SCL_CHIP_SetRdmaEn(1,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        _HAL_SCL_CHIP_SetRdmaCfg(pstCtx);
        _HAL_SCL_CHIP_SetDecompressEn(pstCtx->astHalPipeRes[10].stAttr.eCompress == E_MI_SYS_COMPRESS_MODE_TO_6BIT,pstCtx);
    }
    _HAL_SCL_CHIP_SetCrc(enPortId,pstCtx);
}

void HAL_SCL_CHIP_Size(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    if (((enPortId < E_MHAL_SCL_OUTPUT_PORT3) || (enPortId == E_MHAL_SCL_INPUT_PORT)) && (_HAL_SCL_CHIP_SetSize(enPortId,pstCtx), enPortId < E_MHAL_SCL_OUTPUT_PORT3))
    {
        _HAL_SCL_CHIP_SetCropCfg(enPortId,pstCtx);
        _HAL_SCL_CHIP_SetDdaCfg(enPortId,pstCtx);
        _HAL_SCL_CHIP_SetHvspCfg(enPortId,pstCtx);
        return;
    }
}

void HAL_SCL_CHIP_Process(MI_SCL_IMPL_ChnRes_t *pstCtx, MI_BOOL bRegFlip)
{
    MHalVpeDmaPort_e enPortId;

    enPortId = E_MHAL_SCL_OUTPUT_PORT0;
    do
    {
        if ((1 << (enPortId & 0xff) & pstCtx->stHalTopRes.eOutMode) != E_MHAL_SCL_OUTPUT_MODE_INVALID)
        {
            _HAL_SCL_CHIP_GetProcessCfg(enPortId,pstCtx);
            _HAL_SCL_CHIP_SetProcessCfg(enPortId,pstCtx);
        }
        enPortId = enPortId + E_MHAL_SCL_OUTPUT_PORT1;
    } while (enPortId != E_MHAL_SCL_PORT_MAX);
    if (bRegFlip != 0)
    {
        _HAL_SCL_CHIP_SetRegFlip(pstCtx);
        return;
    }
}

void HAL_SCL_CHIP_CreateChannel(MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MHalVpeDmaPort_e enPortId;
    MI_U64 v4;

    if ((int)(gp_stSclModDbgParams->pstModuleDbgAttr->u32DbgMsgLv << 0x1e) < 0)
    {
        v4 = HAL_SCL_UTILITY_GetTimeStamp();
        SCL_DBG_PRINT("[%s]:[%d]@%llu\n", __FUNCTION__, 0xec0, v4);
    }
    enPortId = E_MHAL_SCL_OUTPUT_PORT0;
    _HAL_SCL_CHIP_SetBindMux(pstCtx);
    do
    {
        if ((1 << (enPortId & 0xff) & pstCtx->stHalTopRes.eOutMode) != E_MHAL_SCL_OUTPUT_MODE_INVALID)
        {
            _HAL_SCL_CHIP_DmaSetOneTrigModeEn(enPortId,pstCtx);
            _HAL_SCL_CHIP_DmaSetOneTrigModeRefVsync(enPortId,pstCtx);
            _HAL_SCL_CHIP_SetHandshakeForce(enPortId,1,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF) ;
            _HAL_SCL_CHIP_SetCheckFrmEndSignal(enPortId,1,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        }
        enPortId = enPortId + E_MHAL_SCL_OUTPUT_PORT1;
    } while (enPortId != E_MHAL_SCL_OUTPUT_PORT3);
    if (pstCtx->stHalTopRes.eHalInMode - E_HAL_SCL_COMMON_INMODE_RDMA < 2)
    {
        _HAL_SCL_CHIP_SetCheckFrmEndSignal(E_MHAL_SCL_INPUT_PORT,1,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF);
        return;
    }
}

void HAL_SCL_CHIP_WaitCmdqIdle(MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_U16 u16Cnt = 50;

    while (!((HAL_SCL_UTILITY_RIU(0x121EB2) >> pstCtx->stHalTopRes.eHalInMode) & 0x1))
    {
        u16Cnt--;
        if (u16Cnt == 0)
        {
            DBG_ERR(3817, "Wait cmdq idle timeout [%d]\n", 50);
            break;
        }
        CamOsMsSleep(2);
    }
}

void HAL_SCL_CHIP_HwClose(MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    HAL_SCL_COMMON_InModeType_e HVar1;
    MHalVpeDmaPort_e enPortId;
    MHalVpeSclPatgenConfig_t stPtgenCfg;

    enPortId = E_MHAL_SCL_OUTPUT_PORT0;
    do
    {
        if ((1 << (enPortId & 0xff) & pstCtx->stHalTopRes.eOutMode) != E_MHAL_SCL_OUTPUT_MODE_INVALID)
        {
            _HAL_SCL_CHIP_SetHandshakeForce(enPortId,0,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            _HAL_SCL_CHIP_SetWdmaEn(enPortId,0,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            HAL_SCL_UTILITY_W2BMsk(enPortId * 0x100 + 0x121ec4,0,0xffff,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            HAL_SCL_UTILITY_W2BMsk(enPortId * 0x100 + 0x121ec8,0,0xffff,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            HAL_SCL_UTILITY_W2BMsk(enPortId * 0x100 + 0x121ec0,0,0x8000,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            _HAL_SCL_CHIP_SetVencLock(enPortId,0,pstCtx);
            _HAL_SCL_CHIP_SetJpeLock(enPortId,0,pstCtx);
            _HAL_SCL_CHIP_SetCheckFrmEndSignal(enPortId,0,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU) ;
            _HAL_SCL_CHIP_SetRingBufMode(enPortId,0,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            _HAL_SCL_CHIP_SetRingEn(enPortId,0,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            _HAL_SCL_CHIP_SetMultiRingHwStartClear(enPortId,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
            _HAL_SCL_CHIP_SetPortClkEn(enPortId,0,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        }
        enPortId = enPortId + E_MHAL_SCL_OUTPUT_PORT1;
    } while (enPortId != E_MHAL_SCL_OUTPUT_PORT3);
    HVar1 = pstCtx->stHalTopRes.eHalInMode;
    if (HVar1 - E_HAL_SCL_COMMON_INMODE_RDMA < 2)
    {
        _HAL_SCL_CHIP_SetLdcLock(0,pstCtx);
        _HAL_SCL_CHIP_DeinitLdcHandShake(pstCtx);
        _HAL_SCL_CHIP_SetCheckFrmEndSignal(E_MHAL_SCL_INPUT_PORT,0,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        _HAL_SCL_CHIP_SetRdmaEn(0,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        _HAL_SCL_CHIP_SetRdmaLiveClkEn(0,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        _HAL_SCL_CHIP_SetRingBufMode(E_MHAL_SCL_INPUT_PORT,0,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    }
    else if (HVar1 < E_HAL_SCL_COMMON_INMODE_RDMA)
        _HAL_SCL_CHIP_SetRealtimeHkEn(0,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    stPtgenCfg.bEnable = 0;
    stPtgenCfg.eType = E_MHAL_SCL_PATGEN_TYPE_STATIC;
    _HAL_SCL_CHIP_SetPatTgEn(pstCtx,&stPtgenCfg,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
}

static MI_U64 _HAL_SCL_CHIP_SgdmaAxiIdle(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    u16 uVar1;
    u16 uVar2;
    u32 uVar3;
    u32 uVar4;
    MI_U32 u32Reg;

    if ((enPortId == E_MHAL_SCL_INPUT_PORT) && (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA))
    {
        HAL_SCL_UTILITY_W2BMsk(0x125032,0x6000,0xff00,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        uVar2 = (*(volatile u16 *)0xFD24A064);
        uVar1 = (*(volatile u16 *)0xFD24A060);
    }
    else
    {
        if ((1 << (enPortId & 0xff) & pstCtx->stHalTopRes.eOutMode) == E_MHAL_SCL_OUTPUT_MODE_INVALID)
        {
            uVar3 = 0;
            uVar4 = uVar3;
            goto LAB_60010ff8;
        }
        u32Reg = enPortId * 0x40 + 0x125232;
        HAL_SCL_UTILITY_W2BMsk(u32Reg,0x6000,0xff00,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        uVar1 = *(volatile u16 *)(0xFD24A460 + enPortId * 0x80);
        uVar2 = *(volatile u16 *)(0xFD000000 + u32Reg * 2);
    }
    uVar3 = (u32)(uVar2 & 0xff);
    uVar4 = (u32)uVar1;
LAB_60010ff8:
    return (((u64)(u32)(uVar3) << 32) | (u32)(uVar4));
}

static void _HAL_SCL_CHIP_SwrstReset(MHalVpeDmaPort_e enPortId, MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 MVar1;
    int iVar3;
    MI_U16 MVar4;
    MI_U16 u16Val;
    short sVar5;
    int iVar6;
    MI_U16 u16Val_00;
    MI_U16 u16Val_01;
    MI_U64 v4;

    if (enPortId == E_MHAL_SCL_INPUT_PORT)
    {
        HAL_SCL_UTILITY_W2BMsk(0x125004,(u16)bEn,1,pstCtx,enRegMd);
        MVar1 = 0x125004;
        if (bEn == 0)
        {
            MVar4 = 0;
        }
        else
            MVar4 = 2;
    }
    else
    {
        MVar1 = enPortId * 0x40 + 0x125204;
        HAL_SCL_UTILITY_W2BMsk(MVar1,(u16)bEn,1,pstCtx,enRegMd);
        if (bEn == 0)
        {
            MVar4 = 0;
        }
        else
            MVar4 = 2;
    }
    HAL_SCL_UTILITY_W2BMsk(MVar1,MVar4,2,pstCtx,enRegMd);
    iVar6 = 0;
    if (bEn == 0)
    {
        u16Val_00 = 0;
        u16Val_01 = 0;
        MVar4 = 0;
        u16Val = 0;
    }
    else
    {
        u16Val_00 = 0x2000;
        u16Val_01 = 0x4000;
        MVar4 = 0x8000;
        u16Val = 0x1000;
    }
    do
    {
        if (enPortId == E_MHAL_SCL_INPUT_PORT)
        {
            MVar1 = iVar6 + 0x125100;
        }
        else
        {
            if (enPortId == E_MHAL_SCL_OUTPUT_PORT0)
            {
                iVar3 = 0x125300;
            }
            else if (enPortId == E_MHAL_SCL_OUTPUT_PORT1)
            {
                iVar3 = 0x125400;
            }
            else if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
            {
                iVar3 = 0x125500;
            }
            else
            {
                iVar3 = 0x125600;
                if (enPortId != E_MHAL_SCL_OUTPUT_PORT3)
                    iVar3 = 0x125300;
            }
            MVar1 = iVar6 + iVar3;
        }
        iVar6 = iVar6 + 0x40;
        HAL_SCL_UTILITY_W2BMsk(MVar1,u16Val,0x1000,pstCtx,enRegMd);
        HAL_SCL_UTILITY_W2BMsk(MVar1,u16Val_00,0x2000,pstCtx,enRegMd);
        HAL_SCL_UTILITY_W2BMsk(MVar1,u16Val_01,0x4000,pstCtx,enRegMd);
        HAL_SCL_UTILITY_W2BMsk(MVar1,MVar4,0x8000,pstCtx,enRegMd);
    } while (iVar6 != 0x100);
    if (enRegMd == E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU)
    {
        sVar5 = 0x16;
        do
        {
            v4 = _HAL_SCL_CHIP_SgdmaAxiIdle(enPortId,pstCtx);
            sVar5 = sVar5 + -1;
            if (sVar5 == 0)
            {
                DBG_ERR(4002, "AXI reset timeout[%d]! port%d_axit[%llx]\n", 0x15, enPortId, v4);
                return;
            }
            CamOsMsSleep(1);
        } while (v4 != 0);
    }
    else
        DBG_WRN(4012, "enRegMd[%d] not support,maybe fail\n", enRegMd);
}

static void _HAL_SCL_CHIP_IPReset(MI_BOOL bReset, MI_BOOL bTotalReset, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U16 u16Val;
    HAL_SCL_COMMON_InModeType_e HVar1;
    HAL_SCL_COMMON_InModeType_e HVar2;
    MHalVpeDmaPort_e enPortId;
    MI_U16 u16Val_00;

    if (bTotalReset == 0)
    {
        HVar2 = pstCtx->stHalTopRes.eHalInMode;
        if (HVar2 == E_HAL_SCL_COMMON_INMODE_ISP)
        {
            u16Val_00 = 2;
        }
        else if (HVar2 == E_HAL_SCL_COMMON_INMODE_RDMA)
        {
            u16Val_00 = 0x20;
        }
        else
            u16Val_00 = 0;
    }
    else
        u16Val_00 = 1;
    if (bReset != 0)
        HAL_SCL_UTILITY_W2BMsk(0x121002,u16Val_00,u16Val_00,pstCtx,enRegMd);
    enPortId = E_MHAL_SCL_OUTPUT_PORT0;
    do
    {
        if (((1 << (enPortId & 0xff) & pstCtx->stHalTopRes.eOutMode) != E_MHAL_SCL_OUTPUT_MODE_INVALID ) || (bTotalReset != 0))
        {
            if (bReset != 0)
            {
                _HAL_SCL_CHIP_SetWdmaEn(enPortId,0,pstCtx,enRegMd);
                _HAL_SCL_CHIP_SetMultiRingHwStartClear(enPortId,pstCtx,enRegMd);
            }
            _HAL_SCL_CHIP_SwrstReset(enPortId,bReset,pstCtx,enRegMd);
            _HAL_SCL_CHIP_SetSwIfcReset(enPortId,bReset,pstCtx,enRegMd);
        }
        enPortId = enPortId + E_MHAL_SCL_OUTPUT_PORT1;
    } while (enPortId != E_MHAL_SCL_OUTPUT_PORT3);
    if ((pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA) || (bTotalReset != 0))
    {
        if (bReset != 0)
            _HAL_SCL_CHIP_SetRdmaEn(0,pstCtx,enRegMd);
        _HAL_SCL_CHIP_SwrstReset(E_MHAL_SCL_INPUT_PORT,bReset,pstCtx,enRegMd);
    }
    if (bReset == 0)
    {
        HVar2 = E_HAL_SCL_COMMON_INMODE_ISP;
        do
        {
            if ((HVar2 != E_HAL_SCL_COMMON_INMODE_RDMA1) && ((HVar1 = pstCtx->stHalTopRes.eHalInMode, bTotalReset != 0 || (HVar1 == HVar2))))
            {
                u16Val = (MI_U16)(1 << (HVar1 & 0xff));
                HAL_SCL_UTILITY_W2BMsk(0x121eb2,u16Val,u16Val,pstCtx,enRegMd);
            }
            HVar2 = HVar2 + E_HAL_SCL_COMMON_INMODE_VIF;
        } while (HVar2 != E_HAL_SCL_COMMON_INMODE_MAX);
        HAL_SCL_UTILITY_W2BMsk(0x121002,0,u16Val_00,pstCtx,enRegMd);
    }
}

static MI_U8 _HAL_SCL_CHIP_RWGarbReset(MI_BOOL bTotalReset, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    u8 bVar1;
    u32 p0;
    int iVar2;
    u32 uVar3;
    u8 bVar4;

    iVar2 = 0;
    bVar4 = 0;
    while (iVar2 = iVar2 + 1, iVar2 != 4)
    {
        if ((iVar2 == 2) && ((bTotalReset != 0 || (pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA))) )
        {
            bVar1 = sstar_miu_module_reset_byid(0x17,0);
            bVar4 = bVar4 | bVar1;
        }
    }
    uVar3 = 0;
    do
    {
        if (((1 << (uVar3 & 0xff) & pstCtx->stHalTopRes.eOutMode) != E_MHAL_SCL_OUTPUT_MODE_INVALID) || (bTotalReset != 0))
        {
            if (uVar3 == 0)
            {
                p0 = 0x16;
            }
            else if (uVar3 == 1)
            {
                p0 = 0x1a;
            }
            else
                p0 = 0x17;
            bVar1 = sstar_miu_module_reset_byid(p0,1);
            bVar4 = bVar4 | bVar1;
        }
        uVar3 = uVar3 + 1;
    } while (uVar3 != 3);
    return bVar4;
}

void HAL_SCL_CHIP_SwReset(MI_BOOL bTotalReset, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U8 MVar1;

    _HAL_SCL_CHIP_IPReset(1,bTotalReset,pstCtx,enRegMd);
    MVar1 = _HAL_SCL_CHIP_RWGarbReset(bTotalReset,pstCtx);
    if (MVar1 != 0)
        DBG_ERR(4119, "Garb reset timeout! Total [%d]\n ", (u32)bTotalReset);
    _HAL_SCL_CHIP_IPReset(0,bTotalReset,pstCtx,enRegMd);
}

MI_BOOL HAL_SCL_CHIP_WaitDone(MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MI_BOOL MVar1;
    MI_U16 u16Val;

    MVar1 = _HAL_SCL_CHIP_AddWaitCmd(pstCtx);
    HAL_SCL_IRQ_CmdqIntMskEn(1,pstCtx->stHalTopRes.eHalInMode,pstCtx, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
    u16Val = (MI_U16)(1 << (pstCtx->stHalTopRes.eHalInMode & 0xff));
    HAL_SCL_UTILITY_W2BMsk(0x121eb2,u16Val,u16Val,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
    HAL_SCL_UTILITY_RegFire(pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
    return MVar1;
}

void HAL_SCL_CHIP_GetQpHistogram(MHalVpeDmaPort_e enPortId, MI_U32 *pu32QpHistogram)
{
    *pu32QpHistogram = *(volatile u16 *)(0xFD243D48 + enPortId * 0x200) | ((u32)*(volatile u16 *)(0xFD243D4C + enPortId * 0x200) << 16);
}

void HAL_SCL_CHIP_SetFclkGate(MI_BOOL bEn, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U16 u16Val;

    if (bEn == 0)
    {
        u16Val = 0x200;
    }
    else
        u16Val = 0;
    HAL_SCL_UTILITY_W2BMsk(0x121014,u16Val,0x200,pstCtx,enRegMd);
}

void HAL_SCL_CHIP_McgEnCltr(MI_BOOL bEn, MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx,
                            HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MHalVpeDmaPort_e enLoopPortId;

    HAL_SCL_CHIP_SetFclkGate(bEn, pstCtx, enRegMd);
    HAL_SCL_UTILITY_W2BMsk(0x1210A0, bEn ? 0x10 : 0, 0x10, pstCtx, enRegMd);
    enPortId = (enPortId == E_MHAL_SCL_PORT_MAX)          ? E_MHAL_SCL_OUTPUT_PORT2
               : (enPortId >= E_MHAL_SCL_OUTPUT_PORT3) ? E_MHAL_SCL_OUTPUT_PORT0
                                                       : enPortId;
    for (enLoopPortId = E_MHAL_SCL_OUTPUT_PORT0; enLoopPortId <= enPortId; enLoopPortId++)
    {
        HAL_SCL_UTILITY_W2BMsk(0x121ED4 + enLoopPortId * 0x100, bEn ? 0 : 0x1, 0x1, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x121ED4 + enLoopPortId * 0x100, bEn ? 0 : 0x2, 0x2, pstCtx, enRegMd);
        _HAL_SCL_CHIP_SetHvspEngGate(bEn, enLoopPortId, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x122700 + enLoopPortId * 0x100, bEn ? 0 : 0x1, 0x1, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(0x122700 + enLoopPortId * 0x100, bEn ? 0 : 0x2, 0x2, pstCtx, enRegMd);
        _HAL_SCL_CHIP_SetPortClkEn(enLoopPortId, !bEn, pstCtx, enRegMd);
    }
}

static void _HAL_SCL_CHIP_ClearScl2VencEntryTable(void)
{
    u16 uVar1;
    u16 uVar2;

    uVar1 = (*(volatile u16 *)0xFD20705C);
    HAL_SCL_UTILITY_W2BMsk(0x10382e,0x18,0x1f,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    uVar2 = (*(volatile u16 *)0xFD207080);
    HAL_SCL_UTILITY_W2BMsk(0x103840,4,7,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(0x121002,0x400,0x400,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(0x121002,0,0x400,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(0x10382e,uVar1 & 0x1f,0x1f,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(0x103840,uVar2 & 7,7,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
}

void HAL_SCL_CHIP_ModuResParamCfg(void)
{
    MI_SCL_IMPL_ModDbgParams_t *pMVar1;
    MI_U8 au8Func[8];

    memcpy(au8Func,"\x01\x01\x01\x01\x02\x01\x02\x01",8);
    CamOsMemcpy(gp_stSclModDbgParams->pstModuleDbgAttr->au8Func,au8Func,8);
    CamOsMemset(gp_stSclModDbgParams->pstModuleDbgAttr->abMringFirst,1,0xb);
    pMVar1 = gp_stSclModDbgParams;
    gp_stSclModDbgParams->pstModuleDbgAttr->u8HvspBypassEn = 0;
    pMVar1->pstModuleDbgAttr->bReqLen = 1;
}

void HAL_SCL_CHIP_HwInit(void)
{
    u32 uVar1;
    int iVar2;
    MI_U32 u32Reg;
    MI_U16 u16Val;
    MI_U32 u32Reg_00;
    u32 uVar3;
    int iVar4;
    int iVar5;

    iVar4 = 0;
    HAL_SCL_UTILITY_W2BMsk(0x121002,1,0xffff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(0x121002,0,0xffff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(0x12101e,0x100,0x100,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU) ;
    HAL_SCL_UTILITY_W2BMsk(0x121034,0x1000,0xff00,NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(0x121034,0x10,0xff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(0x121036,8,0xff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(0x121038,0,1,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(0x121038,0,0xe,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(0x121038,0xc00,0xff00,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU );
    HAL_SCL_UTILITY_W2BMsk(0x125e14,0x1000,0xff00,NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(0x125e14,0x10,0xff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(0x125e16,8,0xff,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(0x125e18,0,1,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(0x125e18,0,0xe,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(0x125e18,0xc00,0xff00,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU );
    u32Reg_00 = 0x121520;
    do
    {
        HAL_SCL_UTILITY_W2BMsk(u32Reg_00,0x80,0x80,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU );
        HAL_SCL_UTILITY_W2BMsk(u32Reg_00 + 0x982,8,8,NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        HAL_SCL_UTILITY_W2BMsk(u32Reg_00 + 0x12b6,1,1,NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        HAL_SCL_UTILITY_W2BMsk(u32Reg_00 + 0x12b6,0,1,NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        iVar5 = 0;
        do
        {
            iVar2 = 0x125332;
            if (iVar4 != 0)
            {
                if (iVar4 == 1)
                {
                    iVar2 = 0x125432;
                }
                else
                    iVar2 = 0x125532;
            }
            u32Reg = iVar2 + iVar5;
            iVar5 = iVar5 + 0x40;
            HAL_SCL_UTILITY_W2BMsk(u32Reg,0,0x2000,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        } while (iVar5 != 0x100);
        iVar4 = iVar4 + 1;
        HAL_SCL_UTILITY_W2BMsk(u32Reg_00 + 0x8e0,0,0x10,NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        u32Reg_00 = u32Reg_00 + 0x100;
    } while (iVar4 != 3);
    _HAL_SCL_CHIP_DmaInit();
    HAL_SCL_UTILITY_W2BMsk(0x125d16,0x3c,0x7f,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(0x125d16,0,0x7f00,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(0x125d36,0x1e,0x7f,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(0x125d36,0,0x7f00,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    HAL_SCL_UTILITY_W2BMsk(0x121002,6,6,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    uVar3 = 0;
    do
    {
        uVar1 = uVar3 & 0xff;
        uVar3 = uVar3 + 1;
        u16Val = (MI_U16)(1 << uVar1);
        HAL_SCL_UTILITY_W2BMsk(0x121eb2,u16Val,u16Val,NULL, E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    } while (uVar3 != 4);
    _HAL_SCL_CHIP_SetLdc2SclSwControl(0,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    _HAL_SCL_CHIP_ClearScl2VencEntryTable();
}

void HAL_SCL_CHIP_HwDeinit(void)
{
    MHalVpeDmaPort_e enPortId;
    MHalVpeDmaPort_e MVar1;

    HAL_SCL_UTILITY_W2BMsk(0x121002,6,6,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
    enPortId = E_MHAL_SCL_OUTPUT_PORT0;
    do
    {
        _HAL_SCL_CHIP_SetJpeHandshakeCfg(enPortId,0,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        MVar1 = enPortId + E_MHAL_SCL_OUTPUT_PORT1;
        _HAL_SCL_CHIP_SetVencHandshakeCfg(enPortId,0,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
        enPortId = MVar1;
    } while (MVar1 != E_MHAL_SCL_OUTPUT_PORT3);
    HAL_SCL_UTILITY_W2BMsk(0x121060,0,1,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
}

void HAL_SCL_CHIP_SetPatGen(MI_SCL_IMPL_ChnRes_t *pstCtx, const MHalVpeSclPatgenConfig_t *pPtgenCfg)
{
    MI_U16                        u16HFrontPorch;
    MI_U16                        u16VFrontPorch;
    MI_U16                        u16VSyncSt    = 1;
    MI_U16                        u16HSyncSt    = 4;
    MI_U16                        u16VSyncWidth = 5;
    MI_U16                        u16HSyncWidth = 44;
    MI_U16                        u16HActive;
    MI_U16                        u16VActive;
    MI_U16                        u16VBackPorch;
    MI_U16                        u16HBackPorch;
    MI_U16                        u16Htt;
    MI_U16                        u16Vtt;
    MI_U16                        u16PatWidth;
    MI_U16                        u16PatHeight;
    HAL_SCL_UTILITY_RegModeType_e enRegMd = E_HAL_SCL_UTILITY_REG_MODE_INQUIRE_BUF;

    if (pPtgenCfg->bEnable)
    {
        u16HActive     = pPtgenCfg->stSize.u16Width;
        u16VActive     = pPtgenCfg->stSize.u16Height;
        u16HBackPorch  = u16HActive * 8 / 20;
        u16HFrontPorch = u16HActive * 8 / 20;
        u16VBackPorch  = u16VActive * 3 / 20;
        u16VFrontPorch = u16VActive * 3 / 20;
        u16Vtt         = u16VSyncWidth + u16VBackPorch + u16VActive + u16VFrontPorch;
        u16Htt         = u16HSyncWidth + u16HBackPorch + u16HActive + u16HFrontPorch;
        u16PatWidth    = (u16HActive < 2048)   ? (u16HActive >> 3)
                         : (u16HActive < 4096) ? (u16HActive >> 4)
                         : (u16HActive < 8192) ? (u16HActive >> 5)
                                               : (u16HActive >> 6);
        u16PatHeight   = (u16VActive < 2048)   ? (u16VActive >> 3)
                         : (u16VActive < 4096) ? (u16VActive >> 4)
                         : (u16VActive < 8192) ? (u16VActive >> 5)
                                               : (u16VActive >> 6);

        HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x12106E), u16Vtt, 0xFFFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x121062), u16VSyncSt, 0xFFFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x121064), u16VSyncSt + u16VSyncWidth - 1, 0xFFFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x12106A), u16VSyncSt + u16VSyncWidth + u16VBackPorch, 0xFFFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x12106C), u16VSyncSt + u16VSyncWidth + u16VBackPorch + u16VActive - 1, 0xFFFF,
                               pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x121066), u16VSyncSt + u16VSyncWidth + u16VBackPorch, 0xFFFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x121068), u16VSyncSt + u16VSyncWidth + u16VBackPorch + u16VActive - 1, 0xFFFF,
                               pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x12107E), u16Htt, 0xFFFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x121072), u16HSyncSt, 0xFFFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x121074), u16HSyncSt + u16HSyncWidth - 1, 0xFFFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x12107A), u16HSyncSt + u16HSyncWidth + u16HBackPorch, 0xFFFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x12107C), u16HSyncSt + u16HSyncWidth + u16HBackPorch + u16HActive - 1, 0xFFFF,
                               pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x121076), u16HSyncSt + u16HSyncWidth + u16HBackPorch, 0xFFFF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x121078), u16HSyncSt + u16HSyncWidth + u16HBackPorch + u16HActive - 1, 0xFFFF,
                               pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x121034), u16PatWidth, 0x00FF, pstCtx, enRegMd);
        HAL_SCL_UTILITY_W2BMsk(CHIP_PAT_REG(0x121034), u16PatHeight << 8, 0xFF00, pstCtx, enRegMd);
    }
}

void HAL_SCL_CHIP_GetProcessCnt(HAL_SCL_COMMON_InModeType_e enHalInMode, MI_U16 *pu16ProcessCnt)
{
    *pu16ProcessCnt = HAL_SCL_UTILITY_RIU(CHIP_FENCE_REG(enHalInMode));
}

void HAL_SCL_CHIP_ClearScl2JpeLineCnt(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx)
{
    MHalSclEncDevice_e v3;

    v3 = pstCtx->astHalPipeRes[enPortId].stAttr.eEncDevNum;
    if ((enPortId < E_MHAL_SCL_INPUT_PORT) && (v3 == E_MHAL_SCL_ENC_DEVICE_0))
    {
        _HAL_SCL_CHIP_SetWdmaEn(enPortId,0,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
        _HAL_SCL_CHIP_SetPortClkEn(enPortId,1,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
        HAL_SCL_UTILITY_W2BMsk(0x121002,0x800,0x800,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
        HAL_SCL_UTILITY_W2BMsk(0x121002,0,0x800,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
        _HAL_SCL_CHIP_SetPortClkEn(enPortId,0,pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
        HAL_SCL_UTILITY_RegFire(pstCtx,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_CMDQ_BUF);
        return;
    }
    DBG_ERR(4521, "not support port %d,EncDevNum %d\n", enPortId, v3);
}

void HAL_SCL_CHIP_GetMultiRingHwInfo(MI_SCL_IMPL_MultiRingInfoRes_t *pstMultRingInfo)
{
    pstMultRingInfo->u16FrameIdx = (*(volatile u16 *)0xFD244EDC) >> 0xc;
    pstMultRingInfo->u16LineCnt = (*(volatile u16 *)0xFD244F7C);
    pstMultRingInfo->u16MultiRingFrameIdx = (*(volatile u16 *)0xFD244FB0) & 0xff;
    pstMultRingInfo->u16MultiRingChnIdx = (*(volatile u16 *)0xFD244FB0) >> 8;
}

void HAL_SCL_CHIP_DvFifoClear(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstChnRes, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    HAL_SCL_UTILITY_W2BMsk(enPortId * 0x100 + 0x1215f4,2,2,pstChnRes,enRegMd);
}

MI_BOOL HAL_SCL_CHIP_DvFifoEmpty(MHalVpeDmaPort_e enPortId)
{
    return (u8)(((u32)*(u16 *)(enPortId * 0x200 + -0x2dbd418) << 0x1d) >> 0x1f) ^ 1;
}

void HAL_SCL_CHIP_DvFifoPop(MHalVpeDmaPort_e enPortId)
{
    HAL_SCL_UTILITY_W2BMsk(enPortId * 0x100 + 0x1215f4,1,1,NULL,E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU);
}

MI_U16 HAL_SCL_CHIP_DvFifoRead(MHalVpeDmaPort_e enPortId)
{
    return *(u16 *)(enPortId * 0x200 + -0x2dbd41c) >> 8;
}

void HAL_SCL_CHIP_DvFifoWrite(MI_U16 u16FrameIndex, MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstChnRes, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    HAL_SCL_UTILITY_W2BMsk(enPortId * 0x100 + 0x1215f2,u16FrameIndex,0xff,pstChnRes,enRegMd);
}

