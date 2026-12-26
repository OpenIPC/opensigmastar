#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_scl_datatype.h"
#include "../../../../interface/include/internal/kernel/mi_common_internal.h"
#include "../../../../interface/include/internal/kernel/mi_print.h"
#include "../../../../interface/include/sys/mi_sys_internal.h"
#include "../../mi_scl_impl_datatype.h"
#include "../../mi_scl_local.h"
#include "hal_scl_chip.h"
#include "hal_scl_dip.h"
#include "hal_scl_utility.h"

#define W2B(reg, val, msk, ctx, md) HAL_SCL_UTILITY_W2BMsk(reg, val, msk, ctx, md)

#define MD_RIU E_HAL_SCL_UTILITY_REG_MODE_DIRECT_RIU

#define DIP_TBL_ENTRY_NUM  128
#define DIP_TBL_ENTRY_SIZE 5
#define DIP_TBL_LOADED     0x2
#define DIP_RESET_RETRY    22
#define DIP_BILINEAR_LIMIT 0x17fda8

#define IS_YUV422_PACKED(e)                                                                         \
    ((e) == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || (e) == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY ||          \
     (e) == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || (e) == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
#define IS_YUV420_SP(e) \
    ((e) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 || (e) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21)
#define IS_RGB32(e) ((e) == E_MI_SYS_PIXEL_FRAME_ARGB8888 || (e) == E_MI_SYS_PIXEL_FRAME_ABGR8888)
#define IS_RGB(e)   ((e) == E_MI_SYS_PIXEL_FRAME_RGB565 || IS_RGB32(e))

MI_U8 g_as8DipSram2[DIP_TBL_ENTRY_NUM][DIP_TBL_ENTRY_SIZE] = {
    {0x3D, 0xDE, 0xD0, 0x83, 0x0B},
    {0x3D, 0xDE, 0xD0, 0x83, 0x0B},
    {0x3D, 0xDE, 0xE0, 0x03, 0x0B},
    {0x3D, 0xE0, 0xE0, 0x83, 0x0A},
    {0x3C, 0xE0, 0xF0, 0x83, 0x0A},
    {0x3C, 0xE0, 0xF0, 0x83, 0x0A},
    {0x3C, 0xE0, 0x00, 0x04, 0x0A},
    {0x3C, 0xE2, 0x00, 0x84, 0x09},
    {0x3C, 0xE2, 0x10, 0x04, 0x09},
    {0x3C, 0xE2, 0x10, 0x04, 0x09},
    {0x3B, 0xE2, 0x20, 0x04, 0x09},
    {0x3B, 0xE4, 0x20, 0x84, 0x08},
    {0x3B, 0xE4, 0x20, 0x84, 0x08},
    {0x3B, 0xE4, 0x30, 0x04, 0x08},
    {0x3B, 0xE4, 0x30, 0x04, 0x08},
    {0x3A, 0xE4, 0x40, 0x04, 0x08},
    {0x3A, 0xE4, 0x40, 0x04, 0x08},
    {0x3A, 0xE6, 0x40, 0x84, 0x07},
    {0x3A, 0xE6, 0x50, 0x04, 0x07},
    {0x3A, 0xE6, 0x50, 0x04, 0x07},
    {0x39, 0xE6, 0x60, 0x04, 0x07},
    {0x39, 0xE6, 0x60, 0x04, 0x07},
    {0x39, 0xE6, 0x70, 0x84, 0x06},
    {0x39, 0xE6, 0x70, 0x84, 0x06},
    {0x38, 0xE6, 0x80, 0x84, 0x06},
    {0x38, 0xE6, 0x80, 0x84, 0x06},
    {0x38, 0xE6, 0x80, 0x84, 0x06},
    {0x37, 0xE6, 0x90, 0x84, 0x06},
    {0x37, 0xE6, 0x90, 0x84, 0x06},
    {0x37, 0xE6, 0x90, 0x84, 0x06},
    {0x37, 0xE6, 0x90, 0x84, 0x06},
    {0x36, 0xE6, 0xA0, 0x84, 0x06},
    {0x36, 0xE6, 0xB0, 0x04, 0x06},
    {0x36, 0xE6, 0xB0, 0x04, 0x06},
    {0x35, 0xE6, 0xC0, 0x04, 0x06},
    {0x35, 0xE6, 0xC0, 0x04, 0x06},
    {0x35, 0xE6, 0xC0, 0x04, 0x06},
    {0x35, 0xE6, 0xC0, 0x04, 0x06},
    {0x34, 0xE6, 0xD0, 0x04, 0x06},
    {0x34, 0xE6, 0xD0, 0x04, 0x06},
    {0x34, 0xE6, 0xD0, 0x04, 0x06},
    {0x33, 0xE6, 0xE0, 0x04, 0x06},
    {0x33, 0xE6, 0xE0, 0x04, 0x06},
    {0x33, 0xE6, 0xE0, 0x04, 0x06},
    {0x33, 0xE6, 0xE0, 0x04, 0x06},
    {0x32, 0xE6, 0xE0, 0x84, 0x06},
    {0x32, 0xE4, 0xF0, 0x84, 0x06},
    {0x32, 0xE4, 0xF0, 0x84, 0x06},
    {0x31, 0xE4, 0x00, 0x85, 0x06},
    {0x31, 0xE4, 0x00, 0x85, 0x06},
    {0x31, 0xE4, 0x00, 0x85, 0x06},
    {0x30, 0xE4, 0x10, 0x85, 0x06},
    {0x30, 0xE4, 0x10, 0x85, 0x06},
    {0x30, 0xE4, 0x10, 0x85, 0x06},
    {0x30, 0xE4, 0x10, 0x85, 0x06},
    {0x2F, 0xE4, 0x20, 0x85, 0x06},
    {0x2F, 0xE4, 0x20, 0x85, 0x06},
    {0x2F, 0xE4, 0x20, 0x85, 0x06},
    {0x2E, 0xE2, 0x30, 0x05, 0x07},
    {0x2E, 0xE2, 0x30, 0x05, 0x07},
    {0x2E, 0xE2, 0x30, 0x05, 0x07},
    {0x2D, 0xE2, 0x40, 0x05, 0x07},
    {0x2D, 0xE2, 0x40, 0x05, 0x07},
    {0x2D, 0xE2, 0x40, 0x05, 0x07},
    {0x2D, 0xE2, 0x40, 0x05, 0x07},
    {0x2C, 0xE2, 0x40, 0x85, 0x07},
    {0x2C, 0xE0, 0x50, 0x85, 0x07},
    {0x2C, 0xE0, 0x50, 0x85, 0x07},
    {0x2B, 0xE0, 0x60, 0x85, 0x07},
    {0x2B, 0xE0, 0x60, 0x85, 0x07},
    {0x2B, 0xE0, 0x60, 0x85, 0x07},
    {0x2A, 0xE0, 0x60, 0x05, 0x08},
    {0x2A, 0xE0, 0x60, 0x05, 0x08},
    {0x2A, 0xDE, 0x70, 0x05, 0x08},
    {0x2A, 0xDE, 0x70, 0x05, 0x08},
    {0x29, 0xDE, 0x80, 0x05, 0x08},
    {0x29, 0xDE, 0x80, 0x05, 0x08},
    {0x29, 0xDE, 0x80, 0x05, 0x08},
    {0x28, 0xDE, 0x80, 0x85, 0x08},
    {0x28, 0xDE, 0x80, 0x85, 0x08},
    {0x28, 0xDC, 0x90, 0x85, 0x08},
    {0x28, 0xDC, 0x90, 0x85, 0x08},
    {0x27, 0xDC, 0x90, 0x05, 0x09},
    {0x26, 0xDC, 0xA0, 0x05, 0x09},
    {0x26, 0xDC, 0xA0, 0x05, 0x09},
    {0x26, 0xDC, 0xA0, 0x05, 0x09},
    {0x26, 0xDA, 0xB0, 0x05, 0x09},
    {0x26, 0xDA, 0xB0, 0x05, 0x09},
    {0x26, 0xDA, 0xB0, 0x05, 0x09},
    {0x25, 0xDA, 0xB0, 0x85, 0x09},
    {0x25, 0xDA, 0xB0, 0x85, 0x09},
    {0x25, 0xD8, 0xC0, 0x85, 0x09},
    {0x25, 0xD8, 0xC0, 0x85, 0x09},
    {0x24, 0xD8, 0xC0, 0x05, 0x0A},
    {0x24, 0xD8, 0xC0, 0x05, 0x0A},
    {0x23, 0xD8, 0xD0, 0x05, 0x0A},
    {0x23, 0xD8, 0xD0, 0x05, 0x0A},
    {0x23, 0xD8, 0xD0, 0x05, 0x0A},
    {0x23, 0xD6, 0xE0, 0x05, 0x0A},
    {0x23, 0xD6, 0xE0, 0x05, 0x0A},
    {0x22, 0xD6, 0xE0, 0x85, 0x0A},
    {0x22, 0xD6, 0xE0, 0x85, 0x0A},
    {0x22, 0xD4, 0xF0, 0x85, 0x0A},
    {0x21, 0xD4, 0xF0, 0x05, 0x0B},
    {0x21, 0xD4, 0xF0, 0x05, 0x0B},
    {0x21, 0xD4, 0xF0, 0x05, 0x0B},
    {0x21, 0xD4, 0xF0, 0x05, 0x0B},
    {0x20, 0xD2, 0x00, 0x86, 0x0B},
    {0x20, 0xD2, 0x00, 0x86, 0x0B},
    {0x20, 0xD2, 0x00, 0x86, 0x0B},
    {0x20, 0xD2, 0x00, 0x86, 0x0B},
    {0x1F, 0xD2, 0x10, 0x86, 0x0B},
    {0x1F, 0xD0, 0x10, 0x06, 0x0C},
    {0x1F, 0xD0, 0x10, 0x06, 0x0C},
    {0x1F, 0xD0, 0x10, 0x06, 0x0C},
    {0x1E, 0xD0, 0x20, 0x06, 0x0C},
    {0x1E, 0xD0, 0x20, 0x06, 0x0C},
    {0x1E, 0xCE, 0x20, 0x86, 0x0C},
    {0x1E, 0xCE, 0x20, 0x86, 0x0C},
    {0x1D, 0xCE, 0x30, 0x86, 0x0C},
    {0x1D, 0xCE, 0x30, 0x86, 0x0C},
    {0x1D, 0xCC, 0x30, 0x06, 0x0D},
    {0x1D, 0xCC, 0x30, 0x06, 0x0D},
    {0x1C, 0xCC, 0x40, 0x06, 0x0D},
    {0x1C, 0xCC, 0x40, 0x06, 0x0D},
    {0x1C, 0xCC, 0x40, 0x06, 0x0D},
    {0x1C, 0xCA, 0x40, 0x86, 0x0D},
    {0x1B, 0xCA, 0x50, 0x86, 0x0D},
};

MI_U32 g_u32DipReqThd;

static MI_U16 _HAL_SCL_DIP_GetPixelReg(MI_SYS_PixelFormat_e ePixel, MI_BOOL bOutput)
{
    MI_U16 u16Val = 0;

    if (!bOutput)
    {
        if (IS_YUV422_PACKED(ePixel))
        {
            u16Val = 0;
        }
        else if (IS_YUV420_SP(ePixel))
        {
            u16Val = 0xc0;
        }
        else if (IS_RGB32(ePixel))
        {
            u16Val = 0x80;
        }
        else if (ePixel == E_MI_SYS_PIXEL_FRAME_RGB565)
        {
            u16Val = 0x40;
        }
        else
        {
            DBG_ERR(191, "scl dip no support input pixel %d, default use 422 (reg 0)\n", ePixel);
        }
    }
    else
    {
        if (IS_YUV422_PACKED(ePixel))
        {
            u16Val = 0;
        }
        else if (IS_YUV420_SP(ePixel))
        {
            u16Val = 0x30;
        }
        else if (IS_RGB32(ePixel))
        {
            u16Val = 0x20;
        }
        else if (ePixel == E_MI_SYS_PIXEL_FRAME_RGB565)
        {
            u16Val = 0x10;
        }
        else
        {
            DBG_ERR(216, "scl dip no support output pixel %d, default use 422 (reg 0)\n", ePixel);
        }
    }
    return u16Val;
}

void HAL_SCL_DIP_SetDIPRTileReqNum(MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U16 u16Width = pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.stSize.u16Width;
    MI_SYS_PixelFormat_e ePixel = pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.eFormat;
    MI_U16 u16ReqNum;
    MI_U16 u16Tile;

    if (IS_YUV420_SP(ePixel))
    {
        u16Tile = u16Width >> 4;
        if (u16Width >= 768)
        {
            u16ReqNum = 47;
        }
        else if (u16Width >= 512)
        {
            u16ReqNum = 31;
        }
        else if (u16Width >= 256)
        {
            u16ReqNum = 15;
        }
        else if (u16Width >= 128)
        {
            u16ReqNum = 7;
        }
        else
        {
            u16ReqNum = u16Tile;
        }
        while (u16Tile % (u16ReqNum + 1) == 1)
        {
            u16ReqNum--;
        }
    }
    else
    {
        u16ReqNum = 31;
    }
    W2B(0x123bfe, u16ReqNum, 0x7f, pstCtx, enRegMd);
}

MI_BOOL HAL_SCL_DIP_CheckSetDIPTileReqNum(MI_SYS_PixelFormat_e ePixel)
{
    return ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixel == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 ||
           ePixel == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21 || ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY;
}

void HAL_SCL_DIP_SetDIPTileReqNum(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U16 u16Width = pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Width;

    W2B(0x123bfc, (u16Width <= 384) ? (u16Width >> 3) : 24, 0x7f, pstCtx, enRegMd);
    W2B(0x123bde, (u16Width <= 384) ? (u16Width >> 4) : (g_u32DipReqThd ? g_u32DipReqThd : 22), 0x3f, pstCtx, enRegMd);
}

void HAL_SCL_DIP_SetHvspFilterTbl(MI_U16 u16Port, MI_U32 u32Type, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U8 *pu8Tbl = NULL;
    MI_U16 u16Addr = (u32Type >= 7) ? 0x80 : 0;
    MI_U16 u16Msk = (u16Port == 1) ? 0x2 : 0x1;
    MI_U16 u16Val0;
    MI_U16 u16Val1;
    MI_U16 u16Val2;
    MI_U16 i;

    if (g_stSclModRes.au32FilterTblState[E_MHAL_SCL_OUTPUT_PORT2] & DIP_TBL_LOADED)
    {
        pu8Tbl = (MI_U8 *)g_stSclModRes.apvFilterTbl[u32Type];
    }
    W2B(0x123c82, u16Msk, u16Msk, NULL, enRegMd);
    for (i = 0; i < DIP_TBL_ENTRY_NUM; i++, u16Addr++)
    {
        W2B(0x123c84, u16Addr, 0xff, NULL, enRegMd);
        if (g_stSclModRes.au32FilterTblState[E_MHAL_SCL_OUTPUT_PORT2] & DIP_TBL_LOADED)
        {
            u16Val0 = pu8Tbl[i * DIP_TBL_ENTRY_SIZE] | (pu8Tbl[i * DIP_TBL_ENTRY_SIZE + 1] << 8);
            u16Val1 = pu8Tbl[i * DIP_TBL_ENTRY_SIZE + 2] | (pu8Tbl[i * DIP_TBL_ENTRY_SIZE + 3] << 8);
            u16Val2 = pu8Tbl[i * DIP_TBL_ENTRY_SIZE + 4];
        }
        else
        {
            u16Val0 = g_as8DipSram2[i][0] | (g_as8DipSram2[i][1] << 8);
            u16Val1 = g_as8DipSram2[i][2] | (g_as8DipSram2[i][3] << 8);
            u16Val2 = g_as8DipSram2[i][4];
        }
        W2B(0x123c86, u16Val0, 0xffff, NULL, enRegMd);
        W2B(0x123c88, u16Val1, 0xffff, NULL, enRegMd);
        W2B(0x123c8a, u16Val2, 0xff, NULL, enRegMd);
        W2B(0x123c82, 0x100, 0x100, NULL, enRegMd);
    }
    W2B(0x123c82, 0, 0x2, NULL, enRegMd);
    W2B(0x123c82, 0, 0x1, NULL, enRegMd);
}

void HAL_SCL_DIP_CmdqIrqClear(void *pvCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    W2B(0x123bd2, 0x1, 0xff, pvCtx, enRegMd);
}

void HAL_SCL_DIP_CmdqIrqMskEn(MI_BOOL bEn, void *pvCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    W2B(0x123bd0, bEn ? 0xfe : 0xff, 0xff, pvCtx, enRegMd);
}

MI_U8 HAL_SCL_DIP_GetIrqFlag(HAL_SCL_COMMON_InModeType_e enHalInMode)
{
    return HAL_SCL_UTILITY_RIU(0x123bb4);
}

MI_U16 HAL_SCL_DIP_GetIrqBit(HAL_SCL_COMMON_InModeType_e enHalInMode)
{
    return enHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA;
}

void HAL_SCL_DIP_SetIrqMask(MI_BOOL bEn, HAL_SCL_COMMON_InModeType_e enHalInMode)
{
    W2B(0x123bb0, bEn ? 0 : 0x1, 0x1, NULL, MD_RIU);
}

void HAL_SCL_DIP_SetIrqClear(void)
{
    W2B(0x123bb2, 0x1, 0xff, NULL, MD_RIU);
}

void HAL_SCL_DIP_IrqDeInit(void)
{
    HAL_SCL_DIP_CmdqIrqMskEn(FALSE, NULL, MD_RIU);
    HAL_SCL_DIP_SetIrqMask(FALSE, E_HAL_SCL_COMMON_INMODE_RDMA);
}

void HAL_SCL_DIP_Reset(MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U16 u16Flag = 0;
    MI_U16 u16Busy;
    MI_U16 u16Retry = DIP_RESET_RETRY;

    W2B(0x123afe, 0x1, 0x1, pstCtx, enRegMd);
    if (pstCtx && pstCtx->stHalTopRes.eHalInMode == E_HAL_SCL_COMMON_INMODE_RDMA)
    {
        u16Flag |= 0x100;
    }
    u16Flag |= 0x80;
    W2B(0x10121a, 0x4070, 0x4070, pstCtx, enRegMd);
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
            DBG_ERR(378, "Group reset timeout! GF [%x] GC [%x]\n", u16Flag, u16Busy);
            break;
        }
        CamOsMsSleep(1);
    }
    W2B(0x123afe, 0, 0x1, pstCtx, enRegMd);
}

void HAL_SCL_DIP_SetDIPInputSrc(MI_BOOL bRealtime, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    W2B(0x113348, 0x100, 0x100, pstCtx, enRegMd);
    W2B(0x123af8, bRealtime ? 0x8000 : 0, 0x8000, pstCtx, enRegMd);
    W2B(0x113348, 0, 0x100, pstCtx, enRegMd);
}

void HAL_SCL_DIP_HwInit(void)
{
    W2B(0x123af8, 0, 0x8000, NULL, MD_RIU);
    W2B(0x123a08, 0, 0xffff, NULL, MD_RIU);
    W2B(0x123a0a, 0, 0x7f, NULL, MD_RIU);
    W2B(0x123a0a, 0, 0x4000, NULL, MD_RIU);
    W2B(0x123a0a, 0, 0x8000, NULL, MD_RIU);
    W2B(0x123a10, 0, 0xffff, NULL, MD_RIU);
    W2B(0x123a12, 0, 0x7f, NULL, MD_RIU);
    W2B(0x123a12, 0, 0x1000, NULL, MD_RIU);
    W2B(0x123a12, 0, 0x2000, NULL, MD_RIU);
    W2B(0x123a12, 0, 0x4000, NULL, MD_RIU);
    W2B(0x123a12, 0, 0x8000, NULL, MD_RIU);
    W2B(0x123a16, 0, 0x1000, NULL, MD_RIU);
    W2B(0x123a20, 0x3f00, 0x3f00, NULL, MD_RIU);
    W2B(0x123a60, 0x20, 0x20, NULL, MD_RIU);
    W2B(0x123a62, 0, 0x1, NULL, MD_RIU);
    W2B(0x123ad0, 0, 0x40, NULL, MD_RIU);
    W2B(0x123ad0, 0, 0xc00, NULL, MD_RIU);
    W2B(0x123ad0, 0, 0xf000, NULL, MD_RIU);
    W2B(0x123ad8, 0, 0x1ff, NULL, MD_RIU);
    W2B(0x123ad8, 0, 0x600, NULL, MD_RIU);
    W2B(0x123ad8, 0, 0x800, NULL, MD_RIU);
    W2B(0x123ad8, 0x1000, 0x1000, NULL, MD_RIU);
    W2B(0x123ad8, 0, 0x6000, NULL, MD_RIU);
    W2B(0x123ad8, 0, 0x8000, NULL, MD_RIU);
    W2B(0x123ada, 0x168, 0xfff, NULL, MD_RIU);
    W2B(0x123afe, 0, 0xc000, NULL, MD_RIU);
    W2B(0x123b02, 0x30, 0x30, NULL, MD_RIU);
    W2B(0x123b02, 0x800, 0x1f00, NULL, MD_RIU);
    W2B(0x123b04, 0x400, 0x400, NULL, MD_RIU);
    W2B(0x123b04, 0x800, 0x800, NULL, MD_RIU);
    W2B(0x123b06, 0x4000, 0x4000, NULL, MD_RIU);
    W2B(0x123b20, 0, 0xffff, NULL, MD_RIU);
    W2B(0x123b22, 0x20, 0x7ff, NULL, MD_RIU);
    W2B(0x123b40, 0, 0xffff, NULL, MD_RIU);
    W2B(0x123b42, 0x20, 0x7ff, NULL, MD_RIU);
    W2B(0x123b3e, 0x2d0, 0x1fff, NULL, MD_RIU);
    W2B(0x123b5e, 0x240, 0xfff, NULL, MD_RIU);
    W2B(0x123b7e, 0x2d0, 0x1fff, NULL, MD_RIU);
    W2B(0x123bc4, 0xff, 0xffff, NULL, MD_RIU);
    W2B(0x123bde, 0xa, 0x3f, NULL, MD_RIU);
    W2B(0x123bde, 0x4000, 0x7f00, NULL, MD_RIU);
    W2B(0x123bea, 0x1f, 0x1f, NULL, MD_RIU);
    W2B(0x123bea, 0x20, 0x20, NULL, MD_RIU);
    W2B(0x123bfc, 0x10, 0x7f, NULL, MD_RIU);
    W2B(0x123b2e, 0x800, 0x800, NULL, MD_RIU);
    W2B(0x123b0e, 0x4000, 0x4000, NULL, MD_RIU);
    W2B(0x123b4e, 0x2d0, 0x1fff, NULL, MD_RIU);
    W2B(0x123b6e, 0x240, 0xfff, NULL, MD_RIU);
    W2B(0x123be8, 0x2d0, 0x1fff, NULL, MD_RIU);
    W2B(0x123bf0, 0, 0xffff, NULL, MD_RIU);
    W2B(0x123bf2, 0x10, 0x7ff, NULL, MD_RIU);
    W2B(0x123bf4, 0, 0xffff, NULL, MD_RIU);
    W2B(0x123bf6, 0x20, 0x7ff, NULL, MD_RIU);
    W2B(0x123bf8, 0x8, 0x8, NULL, MD_RIU);
    W2B(0x123bf8, 0, 0x80, NULL, MD_RIU);
    W2B(0x123bfa, 0xc0, 0xc0, NULL, MD_RIU);
    W2B(0x123bfa, 0xf00, 0x1f00, NULL, MD_RIU);
    W2B(0x123bfe, 0x2c, 0x7f, NULL, MD_RIU);
    W2B(0x123b04, 0, 0x400, NULL, MD_RIU);
    W2B(0x123bfa, 0x4000, 0x4000, NULL, MD_RIU);
    W2B(0x123b10, 0xff, 0xff, NULL, MD_RIU);
    W2B(0x123b70, 0xff, 0xff, NULL, MD_RIU);
    W2B(0x123bb0, 0xff, 0xff, NULL, MD_RIU);
    W2B(0x123b50, 0xff, 0xff, NULL, MD_RIU);
    W2B(0x123b90, 0xff, 0xff, NULL, MD_RIU);
    W2B(0x123bd0, 0xff, 0xff, NULL, MD_RIU);
    W2B(0x123b18, 0, 0x1000, NULL, MD_RIU);
    W2B(0x123ce0, 0, 0x2, NULL, MD_RIU);
    W2B(0x123ce0, 0x1, 0x1, NULL, MD_RIU);
    W2B(0x123ce0, 0, 0x1, NULL, MD_RIU);
    HAL_SCL_DIP_SetDIPInputSrc(TRUE, NULL, MD_RIU);
    W2B(0x123a66, 0x2, 0x2, NULL, MD_RIU);
    W2B(0x123a66, 0x4, 0x4, NULL, MD_RIU);
    W2B(0x123a66, 0x8, 0x8, NULL, MD_RIU);
}

void HAL_SCL_DIP_SetHWIdleStatus(MI_BOOL bIdle, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    W2B(0x123cb4, bIdle, 0xffff, pstCtx, enRegMd);
}

void HAL_SCL_DIP_InitReportSetting(void)
{
    W2B(0x123ac0, 0x4, 0x4, NULL, MD_RIU);
    W2B(0x123b04, 0x200, 0x300, NULL, MD_RIU);
}

void HAL_SCL_DIP_Init(void)
{
    HAL_SCL_DIP_HwInit();
    HAL_SCL_DIP_SetHWIdleStatus(TRUE, NULL, MD_RIU);
    HAL_SCL_DIP_InitReportSetting();
}

void HAL_SCL_DIP_SetDIPRCfg(MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_SYS_PixelFormat_e ePixel = pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.eFormat;

    W2B(0x123bfa, _HAL_SCL_DIP_GetPixelReg(ePixel, FALSE), 0xc0, pstCtx, enRegMd);
    if (IS_YUV420_SP(ePixel))
    {
        W2B(0x123b0e, 0x4000, 0x4000, pstCtx, enRegMd);
        W2B(0x123bf8, 0x8, 0x8, pstCtx, enRegMd);
    }
    else
    {
        W2B(0x123b0e, 0, 0x4000, pstCtx, enRegMd);
        W2B(0x123bf8, 0, 0x8, pstCtx, enRegMd);
    }
    HAL_SCL_DIP_SetDIPRTileReqNum(pstCtx, enRegMd);
    W2B(0x123bf8, (ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY || ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY) ? 0x1 : 0, 0x1, pstCtx, enRegMd);
    W2B(0x123bf8,
        (ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY || ePixel == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21)
            ? 0x4
            : 0,
        0x4, pstCtx, enRegMd);
    if (IS_RGB(ePixel))
    {
        W2B(0x123ad8, 0, 0x600, pstCtx, enRegMd);
        W2B(0x123a62, 0x1, 0x1, pstCtx, enRegMd);
    }
    else
    {
        W2B(0x123ad8, 0x600, 0x600, pstCtx, enRegMd);
        W2B(0x123a62, 0, 0x1, pstCtx, enRegMd);
    }
    if (ePixel == E_MI_SYS_PIXEL_FRAME_ABGR8888)
    {
        W2B(0x123bf8, 0x2, 0x2, pstCtx, enRegMd);
    }
    else
    {
        W2B(0x123bf8, 0, 0x2, pstCtx, enRegMd);
    }
}

void HAL_SCL_DIP_SetDIPSetSize(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U16 u16Width = pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Width;
    MI_U16 u16Height = pstCtx->astHalPipeRes[enPortId].stAttr.stSize.u16Height;

    if (enPortId == E_MHAL_SCL_INPUT_PORT)
    {
        W2B(0x123ada, u16Width >> 1, 0xfff, pstCtx, enRegMd);
        W2B(0x123b4e, u16Width, 0x1fff, pstCtx, enRegMd);
        W2B(0x123b6e, u16Height, 0xfff, pstCtx, enRegMd);
    }
    else if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
    {
        W2B(0x123b3e, (u16Width + 15) & 0xfff0, 0x1fff, pstCtx, enRegMd);
        W2B(0x123b5e, u16Height, 0xfff, pstCtx, enRegMd);
    }
}

void HAL_SCL_DIP_SetDIPBufCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U32 u32Addr;

    if (enPortId == E_MHAL_SCL_INPUT_PORT)
    {
        u32Addr = (MI_U32)(pstCtx->pstSclOutBuffConfig->stCfg[E_MHAL_SCL_INPUT_PORT].stBufferInfo.u64PhyAddr[0] >> 4);
        W2B(0x123bf0, u32Addr & 0xffff, 0xffff, pstCtx, enRegMd);
        W2B(0x123bf2, u32Addr >> 16, 0x7ff, pstCtx, enRegMd);
        if (IS_YUV420_SP(pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stAttr.eFormat))
        {
            u32Addr = (MI_U32)(pstCtx->pstSclOutBuffConfig->stCfg[E_MHAL_SCL_INPUT_PORT].stBufferInfo.u64PhyAddr[1] >> 4);
            W2B(0x123bf4, u32Addr & 0xffff, 0xffff, pstCtx, enRegMd);
            W2B(0x123bf6, u32Addr >> 16, 0x7ff, pstCtx, enRegMd);
        }
        W2B(0x123be8, pstCtx->astHalPipeRes[E_MHAL_SCL_INPUT_PORT].stLineOffset.u16Val[0], 0x1fff, pstCtx, enRegMd);
    }
    else if (enPortId == E_MHAL_SCL_OUTPUT_PORT2)
    {
        u32Addr = (MI_U32)(pstCtx->pstSclOutBuffConfig->stCfg[E_MHAL_SCL_OUTPUT_PORT2].stBufferInfo.u64PhyAddr[0] >> 4);
        W2B(0x123b20, u32Addr & 0xffff, 0xffff, pstCtx, enRegMd);
        W2B(0x123b22, u32Addr >> 16, 0x7ff, pstCtx, enRegMd);
        if (IS_YUV420_SP(pstCtx->astHalPipeRes[E_MHAL_SCL_OUTPUT_PORT2].stAttr.eFormat))
        {
            u32Addr = (MI_U32)(pstCtx->pstSclOutBuffConfig->stCfg[E_MHAL_SCL_OUTPUT_PORT2].stBufferInfo.u64PhyAddr[1] >> 4);
            W2B(0x123b40, u32Addr & 0xffff, 0xffff, pstCtx, enRegMd);
            W2B(0x123b42, u32Addr >> 16, 0x7ff, pstCtx, enRegMd);
        }
        W2B(0x123b7e, pstCtx->astHalPipeRes[E_MHAL_SCL_OUTPUT_PORT2].stLineOffset.u16Val[0], 0x1fff, pstCtx, enRegMd);
    }
}

MI_BOOL HAL_SCL_DIP_CheckMirrorNeedUVSwap(MI_SYS_PixelFormat_e ePixel, MI_BOOL bMirror)
{
    if (IS_YUV422_PACKED(ePixel) || IS_YUV420_SP(ePixel))
    {
        return bMirror == TRUE;
    }
    return FALSE;
}

void HAL_SCL_DIP_SetDIPWCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_SYS_PixelFormat_e ePixel = pstCtx->astHalPipeRes[enPortId].stAttr.eFormat;
    MI_BOOL bMirSwap;
    MI_BOOL bUvSwap;

    W2B(0x123b02, _HAL_SCL_DIP_GetPixelReg(ePixel, TRUE), 0x30, pstCtx, enRegMd);
    W2B(0x123b06, IS_YUV420_SP(ePixel) ? 0x4000 : 0, 0x4000, pstCtx, enRegMd);
    HAL_SCL_DIP_SetDIPTileReqNum(enPortId, pstCtx, enRegMd);
    W2B(0x123b04, (ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY || ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY) ? 0x8000 : 0, 0x8000, pstCtx, enRegMd);
    bMirSwap = HAL_SCL_DIP_CheckMirrorNeedUVSwap(ePixel, pstCtx->astHalPipeRes[enPortId].stAttr.bMirror);
    bUvSwap = (ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY || ePixel == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21);
    W2B(0x123b04, (bMirSwap != bUvSwap) ? 0x4000 : 0, 0x4000, pstCtx, enRegMd);
    if (IS_RGB(ePixel))
    {
        W2B(0x123a16, 0, 0x1000, pstCtx, enRegMd);
        W2B(0x123a60, 0, 0x20, pstCtx, enRegMd);
        W2B(0x123bfc, 0x800, 0x800, pstCtx, enRegMd);
    }
    else
    {
        W2B(0x123a16, 0x1000, 0x1000, pstCtx, enRegMd);
        W2B(0x123a60, 0x20, 0x20, pstCtx, enRegMd);
        W2B(0x123bfc, 0, 0x800, pstCtx, enRegMd);
    }
    if (ePixel == E_MI_SYS_PIXEL_FRAME_ABGR8888)
    {
        W2B(0x123bfc, 0x2000, 0x2000, pstCtx, enRegMd);
    }
    else
    {
        W2B(0x123bfc, 0, 0x2000, pstCtx, enRegMd);
    }
}

void HAL_SCL_DIP_SetDIPCropCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_BOOL bCropEn = pstCtx->astHalPipeRes[enPortId].stAttr.bCropEn;
    MI_U16 u16X;
    MI_U16 u16Y;
    MI_U16 u16Width;
    MI_U16 u16Height;

    if (HAL_SCL_CHIP_Check2LVScalingdownCfg(pstCtx) == TRUE)
    {
        u16X = 0;
        u16Y = 0;
        u16Width = pstCtx->astHalPipeRes[E_MHAL_SCL_OUTPUT_PORT2].st2LVCfg.u16FirstOutW;
        u16Height = pstCtx->astHalPipeRes[E_MHAL_SCL_OUTPUT_PORT2].st2LVCfg.u16FirstOutH;
    }
    else
    {
        u16X = pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16X;
        u16Y = pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16Y;
        u16Width = pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16Width;
        u16Height = pstCtx->astHalPipeRes[enPortId].stAttr.stPreCrop.u16Height;
    }
    if (bCropEn == TRUE)
    {
        W2B(0x123ac0, 0x1, 0x1, pstCtx, enRegMd);
        W2B(0x123ac0, 0x2, 0x2, pstCtx, enRegMd);
        W2B(0x123ac2, u16X + 1, 0x1fff, pstCtx, enRegMd);
        W2B(0x123ac4, u16X + u16Width, 0x1fff, pstCtx, enRegMd);
        W2B(0x123ac6, u16Y + 1, 0x1fff, pstCtx, enRegMd);
        W2B(0x123ac8, u16Y + u16Height, 0x1fff, pstCtx, enRegMd);
    }
    else
    {
        W2B(0x123ac0, 0, 0x1, pstCtx, enRegMd);
    }
}

void HAL_SCL_DIP_HvspSetModeYHo(MI_U32 u32Mode, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    W2B(0x123c16, (u32Mode == 2 || u32Mode == 3) ? 0x40 : 0, 0x40, pstCtx, enRegMd);
    W2B(0x123c16, (u32Mode == 3) ? 0x80 : 0, 0x80, pstCtx, enRegMd);
}

void HAL_SCL_DIP_HvspSetModeYVe(MI_U32 u32Mode, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    W2B(0x123c16, (u32Mode == 2 || u32Mode == 3) ? 0x4000 : 0, 0x4000, pstCtx, enRegMd);
    W2B(0x123c16, (u32Mode == 3) ? 0x8000 : 0, 0x8000, pstCtx, enRegMd);
}

void HAL_SCL_DIP_HvspSetVerticalScalingConfig(MI_BOOL bEn, MI_U32 u32Ratio, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    HAL_SCL_DIP_HvspSetModeYVe((u32Ratio <= DIP_BILINEAR_LIMIT) ? (bEn ? 1 : 0) : (bEn ? 2 : 0), pstCtx, enRegMd);
}

void HAL_SCL_DIP_HvspSetHorizotnalScalingConfig(MI_BOOL bEn, MI_U32 u32Ratio, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    HAL_SCL_DIP_HvspSetModeYHo((u32Ratio <= DIP_BILINEAR_LIMIT) ? (bEn ? 1 : 0) : (bEn ? 2 : 0), pstCtx, enRegMd);
}

void HAL_SCL_DIP_SetDIPHvspCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    MI_U16 u16InW;
    MI_U16 u16InH;
    MI_U16 u16OutW;
    MI_U16 u16OutH;
    MI_BOOL bHEn;
    MI_BOOL bVEn;
    MI_U32 u32HRatio;
    MI_U32 u32VRatio;

    if (HAL_SCL_CHIP_Check2LVScalingdownCfg(pstCtx) == TRUE)
    {
        u16InW = pstCtx->astHalPipeRes[enPortId].st2LVCfg.u16SecondInW;
        u16InH = pstCtx->astHalPipeRes[enPortId].st2LVCfg.u16SecondInH;
        u16OutW = pstCtx->astHalPipeRes[enPortId].st2LVCfg.u16SecondOutW;
        u16OutH = pstCtx->astHalPipeRes[enPortId].st2LVCfg.u16SecondOutH;
        bHEn = pstCtx->astHalPipeRes[enPortId].st2LVCfg.bSecondHEn;
        bVEn = pstCtx->astHalPipeRes[enPortId].st2LVCfg.bSecondVEn;
        u32HRatio = pstCtx->astHalPipeRes[enPortId].st2LVCfg.u32SecondHRatio;
        u32VRatio = pstCtx->astHalPipeRes[enPortId].st2LVCfg.u32SecondVRatio;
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

    W2B(0x123a64, 0, 0x1000, pstCtx, enRegMd);
    W2B(0x123c22, 0, 0x3, pstCtx, enRegMd);
    W2B(0x123ce0, 0x2, 0x2, pstCtx, enRegMd);
    W2B(0x123c44, u16InW, 0x1fff, pstCtx, enRegMd);
    W2B(0x123c48, u16OutW, 0x1fff, pstCtx, enRegMd);
    W2B(0x123c46, u16InH, 0xfff, pstCtx, enRegMd);
    W2B(0x123c4a, u16OutH, 0xfff, pstCtx, enRegMd);
    if (!bHEn)
    {
        W2B(0x123c10, 0, 0x100, pstCtx, enRegMd);
        W2B(0x123c0e, 0, 0xffff, pstCtx, enRegMd);
        W2B(0x123c10, 0, 0xff, pstCtx, enRegMd);
        W2B(0x123c16, 0, 0x1, pstCtx, enRegMd);
        W2B(0x123c16, 0, 0xe, pstCtx, enRegMd);
    }
    else
    {
        W2B(0x123c10, 0x100, 0x100, pstCtx, enRegMd);
        W2B(0x123ce0, 0, 0x2, pstCtx, enRegMd);
        W2B(0x123a64, 0x1000, 0x1000, pstCtx, enRegMd);
        W2B(0x123c22, 0x3, 0x3, pstCtx, enRegMd);
        W2B(0x123c0e, u32HRatio & 0xffff, 0xffff, pstCtx, enRegMd);
        W2B(0x123c10, (u32HRatio >> 16) & 0xff, 0xff, pstCtx, enRegMd);
        W2B(0x123c16, 0x1, 0x1, pstCtx, enRegMd);
        W2B(0x123c16, 0x2, 0xe, pstCtx, enRegMd);
    }
    HAL_SCL_DIP_HvspSetHorizotnalScalingConfig(bHEn, u32HRatio, pstCtx, enRegMd);
    if (!bVEn)
    {
        W2B(0x123c14, 0, 0x100, pstCtx, enRegMd);
        W2B(0x123c12, 0, 0xffff, pstCtx, enRegMd);
        W2B(0x123c14, 0, 0xff, pstCtx, enRegMd);
        W2B(0x123c16, 0, 0x100, pstCtx, enRegMd);
        W2B(0x123c16, 0, 0x600, pstCtx, enRegMd);
    }
    else
    {
        W2B(0x123c14, 0x100, 0x100, pstCtx, enRegMd);
        W2B(0x123ce0, 0, 0x2, pstCtx, enRegMd);
        W2B(0x123c12, u32VRatio & 0xffff, 0xffff, pstCtx, enRegMd);
        W2B(0x123c14, (u32VRatio >> 16) & 0xff, 0xff, pstCtx, enRegMd);
        W2B(0x123a64, 0x1000, 0x1000, pstCtx, enRegMd);
        W2B(0x123c22, 0x3, 0x3, pstCtx, enRegMd);
        W2B(0x123c16, 0x100, 0x100, pstCtx, enRegMd);
        W2B(0x123c16, 0x200, 0x600, pstCtx, enRegMd);
    }
    if (u16OutW > 1280)
    {
        W2B(0x123c16, 0x800, 0x800, pstCtx, enRegMd);
        u32VRatio = 0;
    }
    else
    {
        W2B(0x123c16, 0, 0x800, pstCtx, enRegMd);
    }
    HAL_SCL_DIP_HvspSetVerticalScalingConfig(bVEn, u32VRatio, pstCtx, enRegMd);
}

void HAL_SCL_DIP_SetMirrorCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    W2B(0x123b16, pstCtx->astHalPipeRes[enPortId].stAttr.bMirror ? 0x200 : 0, 0x200, pstCtx, enRegMd);
}

void HAL_SCL_DIP_SetFlipCfg(MHalVpeDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    W2B(0x123b16, pstCtx->astHalPipeRes[enPortId].stAttr.bFlip ? 0x400 : 0, 0x400, pstCtx, enRegMd);
}

void HAL_SCL_DIP_WDMATrigger(MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    W2B(0x123a66, 0x1, 0x1, pstCtx, enRegMd);
}

void HAL_SCL_DIP_RDMATrigger(MI_SCL_IMPL_ChnRes_t *pstCtx, HAL_SCL_UTILITY_RegModeType_e enRegMd)
{
    W2B(0x123bf8, 0x8000, 0x8000, pstCtx, enRegMd);
}
