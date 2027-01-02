#define HAL_DISP_C

#include <linux/string.h>
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_disp_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "disp/mi_disp_impl_datatype.h"
#include "../../hal_linux/drv_disp_os_header.h"
#include "hal_disp_chip.h"
#include "hal_disp_util.h"
#include "../hal_disp_st.h"
#include "../hal_disp_irq.h"
#include "hal_disp_color.h"
#include "hal_disp.h"
#include "hal_disp_picture.h"
#include "../disp_debug.h"
#include "../drv_disp_ctx.h"
#include "hal_disp_clk.h"
#include "../drv_disp_os.h"

void HAL_DISP_UTILITY_W2BYTEMSKDirectCmdq(void *pvCtxIn, MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask);
MI_U8 HAL_DISP_UTILITY_PollWait(void *pvCmdqInf, MI_U32 u32Reg, MI_U16 u16Val, MI_U16 u16Mask, MI_U32 u32PollTime, MI_U8 bPollEq);
MI_U8 HAL_DISP_UTILITY_AddDelayCmd(void *pvCtxIn, MI_U32 u32PollingTime);

#include "hal_disp_utility.c"
#include "hal_disp_clk.c"
#include "hal_disp_color.c"
#include "hal_disp_picture.c"

#define IS_RGB_FMT(eFmt)                                                                   \
    ((eFmt) == E_MI_SYS_PIXEL_FRAME_ARGB8888 || (eFmt) == E_MI_SYS_PIXEL_FRAME_ABGR8888 \
     || (eFmt) == E_MI_SYS_PIXEL_FRAME_BGRA8888)
#define IS_YUV420_SP_FMT(eFmt) \
    ((eFmt) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 || (eFmt) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21)
#define IS_YUV422_PACK_FMT(eFmt)                                                               \
    ((eFmt) == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || (eFmt) == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY \
     || (eFmt) == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU || (eFmt) == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
#define ALIGN_UP_DIV(x, align) (((x) + (align)-1) / (align))
#define IS_YUV_PLANAR_FMT(eFmt) \
    ((eFmt) == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR || (eFmt) == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)
#define IS_YUV_SP_FMT(eFmt) ((eFmt) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422 || IS_YUV420_SP_FMT(eFmt))

#define HAL_DISP_PLANE_MAX      3
#define HAL_DISP_POLL_TIME      2000000000
extern MI_DISP_IMPL_MhalDeviceConfig_t g_stInterCfg[1];

typedef enum
{
    E_HAL_DISP_COLOR_RGB565 = 0,
    E_HAL_DISP_COLOR_RGB888 = 1,
} HAL_DISP_ColorFmt_e;


HAL_DISP_ST_PnlLpllTbl_t g_lpllSettingTbl[7][7] = {
    {
        {.address = 0x103784, .value = 65},
        {.address = 0x103780, .value = 0x2201},
        {.address = 0x103782, .value = 1056},
        {.address = 0x103786},
        {.address = 0x103784, .value = 128},
    },
    {
        {.address = 0x103784, .value = 66},
        {.address = 0x103780, .value = 0x2201},
        {.address = 0x103782, .value = 1056},
        {.address = 0x103786, .value = 1},
        {.address = 0x103784, .value = 129},
    },
    {
        {.address = 0x103784, .value = 67},
        {.address = 0x103780, .value = 0x2201},
        {.address = 0x103782, .value = 1056},
        {.address = 0x103786, .value = 2},
        {.address = 0x103784, .value = 130},
    },
    {
        {.address = 0x103784, .value = 131},
        {.address = 0x103780, .value = 0x2201},
        {.address = 0x103782, .value = 1056},
        {.address = 0x103786, .value = 3},
        {.address = 0x103784, .value = 131},
    },
    {
        {.address = 0x103784, .value = 210},
        {.address = 0x103780, .value = 0x2301},
        {.address = 0x103782, .value = 1056},
        {.address = 0x103786, .value = 3},
        {.address = 0x103784, .value = 210},
    },
    {
        {.address = 0x103784, .value = 211},
        {.address = 0x103780, .value = 0x2301},
        {.address = 0x103782, .value = 1056},
        {.address = 0x103786, .value = 3},
        {.address = 0x103784, .value = 211},
    },
    {
        {.address = 0x103784, .value = 243},
        {.address = 0x103780, .value = 0x2301},
        {.address = 0x103782, .value = 1056},
        {.address = 0x103786, .value = 3},
        {.address = 0x103784, .value = 243},
    },
};

static MI_U32 _HAL_DISP_GetPlaneNum(MI_SYS_PixelFormat_e eFmt)
{
    if ((eFmt == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV) || (eFmt - E_MI_SYS_PIXEL_FRAME_YUV422_UYVY < 3))
        return 1;
    if (eFmt - E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422 < 3)
        return 2;
    if (eFmt - E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR < 2)
        return 3;
    return (u32)(eFmt - E_MI_SYS_PIXEL_FRAME_ARGB8888 < 4);
}

static void _HAL_DISP_SetTgenModeEn(void)
{
    (*(volatile u16 *)0xFD247800) = (*(volatile u16 *)0xFD247800) | 0x100;
}

static void _HAL_DISP_GetSrRdma128BitsDiv(MI_SYS_PixelFormat_e eFmt, MI_U8 u8PlaneId, MI_U32 *pu32DivW, MI_U32 *pu32DivH)
{
    if (IS_YUV422_PACK_FMT(eFmt) || eFmt == E_MI_SYS_PIXEL_FRAME_RGB565)
    {
        *pu32DivW = u8PlaneId == 0 ? 8 : 0;
        *pu32DivH = u8PlaneId == 0 ? 1 : 0;
    }
    else if (eFmt == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422)
    {
        *pu32DivW = u8PlaneId == 0 ? 16 : u8PlaneId == 1 ? 16 : 0;
        *pu32DivH = u8PlaneId == 0 ? 1 : u8PlaneId == 1 ? 1 : 0;
    }
    else if (eFmt == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR)
    {
        *pu32DivW = u8PlaneId == 0 ? 16 : 32;
        *pu32DivH = 1;
    }
    else if (IS_YUV420_SP_FMT(eFmt))
    {
        *pu32DivW = u8PlaneId == 0 ? 16 : u8PlaneId == 1 ? 16 : 0;
        *pu32DivH = u8PlaneId == 0 ? 1 : u8PlaneId == 1 ? 2 : 0;
    }
    else if (eFmt == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)
    {
        *pu32DivW = u8PlaneId ? 32 : 16;
        *pu32DivH = u8PlaneId == 0 ? 1 : 2;
    }
    else if (IS_RGB_FMT(eFmt))
    {
        *pu32DivW = u8PlaneId == 0 ? 4 : 0;
        *pu32DivH = u8PlaneId == 0 ? 1 : 0;
    }
    else
    {
        *pu32DivW = 0;
        *pu32DivH = 0;
    }
}

static void _HAL_DISP_GetCmdqCtxByDevId(DRV_DISP_CTX_Config_t *pstDispCtx, MI_U32 u32DevId, void **pCmdqCtx)
{
    MI_U32 u32UtilityId = -1;

    if (HAL_DISP_GetUtilityIdByDevId(u32DevId, (MI_S32 *)&u32UtilityId))
    {
        *pCmdqCtx = pstDispCtx->pstCtxContain->pstHalHwContain->pvCmdqCtx[u32UtilityId];
    }
    else
    {
        *pCmdqCtx = NULL;
    }
}

static MI_U8 _HAL_DISP_GetCmdqByDevCtx(DRV_DISP_CTX_Config_t *pstDevCtx, void **pCmdqCtx)
{
    _HAL_DISP_GetCmdqCtxByDevId(pstDevCtx,pstDevCtx->pstCtxContain->pstDevContain[pstDevCtx->u32ContainIdx]->u32DevId, pCmdqCtx);
    return *pCmdqCtx != NULL;
}

static MI_U8 _HAL_DISP_GetCmdqByVideoLayerCtx(DRV_DISP_CTX_Config_t *pstVidlayerCtx, void **pCmdqCtx)
{
    MI_U8 bRet = 1;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain;
    DRV_DISP_CTX_VideoLayerContain_t *pstVideoLayerContain;

    pstVideoLayerContain = pstVidlayerCtx->pstCtxContain->pstVidLayerContain[pstVidlayerCtx->u32ContainIdx];
    pstDevContain = pstVideoLayerContain->pstDevCtx;
    if (pstDevContain)
    {
        _HAL_DISP_GetCmdqCtxByDevId(pstVidlayerCtx, pstDevContain->u32DevId, pCmdqCtx);
        if (*pCmdqCtx == NULL)
        {
            bRet = 0;
        }
    }
    else
    {
        bRet = 0;
        *pCmdqCtx = NULL;
    }
    return bRet;
}

static void _HAL_DISP_LpllDumpSetting(MI_U16 u16Idx, MI_U8 bDsi)
{
    int iVar1;
    short sVar2;
    HAL_DISP_ST_PnlLpllTbl_t *pHVar3;

    if (u16Idx < 7)
    {
        iVar1 = (u32)u16Idx * 7;
        if (bDsi != 0)
            iVar1 = iVar1 + 1;
        sVar2 = 4;
        pHVar3 = g_lpllSettingTbl[0] + iVar1;
        do
        {
            if (pHVar3->address != 0xfffffff)
                HAL_DISP_UTILITY_W2BYTEDirect(pHVar3->address,pHVar3->value);
            sVar2 = sVar2 + -1;
            pHVar3 = pHVar3 + 1;
        } while (sVar2 != 0);
    }
}

static void _HAL_DISP_LpllSetLpllSet(MI_U32 u32LpllSet)
{
    HAL_DISP_UTILITY_W2BYTEDirect(0x103790,(MI_U16)u32LpllSet);
    HAL_DISP_UTILITY_W2BYTEDirect(0x103792,(u16)(u8)(u32LpllSet >> 0x10));
}

static void _HAL_DISP_LcdSetRgbR2YMode(void)
{
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123cae,1,1);
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123cae,0,1);
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123cae,2,2);
}

static void _HAL_DISP_LcdSetBtEncMode(void)
{
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123cbc,0,1);
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123cbc,0,1);
}

static void _HAL_DISP_LcdSetBtEncModeEn(MI_U16 u16Val)
{
    MI_U16 u16Val_00;

    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123cae,0,0x800);
    if (u16Val == 0)
    {
        u16Val_00 = 0;
    }
    else
        u16Val_00 = 0x800;
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123cae,u16Val_00,0x800);
}

static void _HAL_DISP_SetYuv444To422(MI_U16 u16Val)
{
    MI_U16 u16Val_00;

    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123cae,0,0x10);
    if (u16Val == 0)
    {
        u16Val_00 = 0;
    }
    else
        u16Val_00 = 0x10;
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123cae,u16Val_00,0x10);
}

static void _HAL_DISP_SetBtModeSel(void)
{
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123cae,0,0x300);
}

static void _HAL_DISP_SetTtlFmt(void)
{
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123c48,0xc000,0xc000);
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123c48,0x100,0x180);
}

static void _HAL_DISP_SetBtModeAuto(MI_U16 u16Val)
{
    MI_U16 u16Val_00;

    u16Val_00 = 0;
    if (u16Val != 0)
        u16Val_00 = 0x400;
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123cae,u16Val_00,0x400);
}

static void _HAL_DISP_SetTtlMux(void)
{
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123c94,0,2);
}

static void _HAL_DISP_SetTgenFwVtt(void)
{
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123c10,1,1);
}

static void _HAL_DISP_SetBtMux(void)
{
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123c94,0,1);
}

static void _HAL_DISP_SetCkgPipeTtl(void)
{
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x11334c,0,0xf);
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x11334c,0x10,0xf0);
}

static void _HAL_DISP_SetCkgPipeBt(void)
{
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x11334c,0,0xff);
}

static void _HAL_DISP_LcdSetRgbVsyncPol(MI_U16 u16Val)
{
    MI_U16 u16Val_00;

    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123c90,0,2);
    if (u16Val == 0)
    {
        u16Val_00 = 0;
    }
    else
        u16Val_00 = 2;
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123c90,u16Val_00,2);
}

static void _HAL_DISP_LcdSetRgbHsyncPol(MI_U16 u16Val)
{
    MI_U16 u16Val_00;

    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123c90,0,4);
    if (u16Val == 0)
    {
        u16Val_00 = 0;
    }
    else
        u16Val_00 = 4;
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123c90,u16Val_00,4);
}

static void _HAL_DISP_LcdSetRgbClkPol(MI_U32 u32Interface, MI_U16 u16Val)
{
    MI_U32 u32Reg;
    MI_U16 u16Mask;

    if (u32Interface == 0x10000)
    {
        HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123c90,0,1);
        u32Reg = 0x123c90;
        u16Mask = 1;
        if (u16Val != 0)
            u16Val = 1;
    }
    else
    {
        if (u32Interface != 0x40000)
            return;
        HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123cbc,0,4);
        u16Mask = 4;
        u32Reg = 0x123cbc;
        if (u16Val != 0)
            u16Val = 4;
    }
    HAL_DISP_UTILITY_W2BYTEMSKDirect(u32Reg,u16Val,u16Mask);
}

static void _HAL_DISP_LcdPnlSetRgbSwap(MI_U8 enChR, MI_U8 enChG, MI_U8 enChB)
{
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123c48,(u16)enChB | (u16)enChG << 2 | (u16)enChR << 4,0x3f);
}

static void _HAL_DISP_LcdPnlSetRgbMlSwap(MI_U8 u8Val)
{
    MI_U16 u16Val;

    if (u8Val == 0)
    {
        u16Val = 0;
    }
    else
        u16Val = 0x40;
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123c48,u16Val,0x40);
}

static void _HAL_DISP_LpllSetSscEn(MI_U8 u8Val)
{
    MI_U16 u16Val;

    if (u8Val == 0)
    {
        u16Val = 0;
    }
    else
        u16Val = 0x8000;
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x10379c,u16Val,0x8000);
}

static void _HAL_DISP_LpllSetSscSpan(MI_U16 u16Val)
{
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x10379e,u16Val,0x3fff);
}

static void _HAL_DISP_LpllSetSscStep(MI_U16 u16Val)
{
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x10379c,u16Val,0xfff);
}

static void _HAL_DISP_LcdSetTTLPadMux(MI_U16 u16Val)
{
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x103cf0,u16Val,3);
}

static void _HAL_DISP_LcdSetBTPadMux(MI_U32 u32Interface, MI_U16 u16Val)
{
    MI_U32 u32Reg;
    MI_U16 u16Val_00;
    MI_U16 u16Mask;

    if (u32Interface == 0x40000)
    {
        u32Reg = 0x103cc0;
        u16Mask = 0x30;
        u16Val_00 = (u16Val & 3) << 4;
    }
    else
    {
        if (u32Interface == 0x80000)
        {
            u16Val = u16Val << 4;
            u16Mask = 0x30;
        }
        else
        {
            if (u32Interface != 0x100000)
                return;
            u16Mask = 3;
        }
        u32Reg = 0x103ce4;
        u16Val_00 = u16Val & u16Mask;
    }
    HAL_DISP_UTILITY_W2BYTEMSKDirect(u32Reg,u16Val_00,u16Mask);
}

static void _HAL_DISP_LcdSetRGBPadMux(MI_DISP_IMPL_MhalPnlOutputFormatBitMode_e enOpFmtBitMode, MI_U16 u16Val)
{
    u16 uVar1;
    MI_U16 u16Mask;

    if (enOpFmtBitMode == E_MI_DISP_MHALPNL_OUTPUT_8BIT_MODE)
    {
        uVar1 = u16Val << 8;
        u16Mask = 0x300;
    }
    else
    {
        if (enOpFmtBitMode != E_MI_DISP_MHALPNL_OUTPUT_565BIT_MODE)
            return;
        uVar1 = u16Val << 0xc;
        u16Mask = 0x1000;
    }
    HAL_DISP_UTILITY_W2BYTEMSKDirect(0x103ce8,uVar1 & u16Mask,u16Mask);
}

static MI_U8 _HAL_DISP_GetCmdqByInputPortCtx(DRV_DISP_CTX_Config_t *pstInputPortCtx, void **pCmdqCtx)
{
    MI_U8 bRet = 1;
    DRV_DISP_CTX_DeviceContain_t *pstDevContain;
    DRV_DISP_CTX_VideoLayerContain_t *pstVidLayerContain;
    DRV_DISP_CTX_InputPortContain_t *pstInputPortContain;

    pstInputPortContain = pstInputPortCtx->pstCtxContain->pstInputPortContain[pstInputPortCtx->u32ContainIdx];
    pstVidLayerContain = pstInputPortContain->pstVidLayerContain;
    if (pstVidLayerContain)
    {
        pstDevContain = pstVidLayerContain->pstDevCtx;
        if (pstDevContain)
        {
            _HAL_DISP_GetCmdqCtxByDevId(pstInputPortCtx, pstDevContain->u32DevId, pCmdqCtx);
            if (*pCmdqCtx == NULL)
            {
                bRet = 0;
            }
        }
        else
        {
            bRet = 0;
            *pCmdqCtx = NULL;
        }
    }
    else
    {
        bRet = 0;
        *pCmdqCtx = NULL;
    }
    return bRet;
}

MI_U8 HAL_DISP_GetCmdqByCtx(void *pCtx, void **pCmdqCtx)
{
    DRV_DISP_CTX_Config_t *pstDispCtx = (DRV_DISP_CTX_Config_t *)pCtx;
    MI_U8 bRet = 1;

    if (pstDispCtx == NULL || pstDispCtx->pstCtxContain == NULL)
    {
        bRet = 0;
        *pCmdqCtx = NULL;
    }
    else
    {
        if (pstDispCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DEVICE)
        {
            bRet = _HAL_DISP_GetCmdqByDevCtx(pstDispCtx, pCmdqCtx);
        }
        else if (pstDispCtx->enCtxType == E_DRV_DISP_CTX_TYPE_VIDLAYER)
        {
            bRet = _HAL_DISP_GetCmdqByVideoLayerCtx(pstDispCtx, pCmdqCtx);
        }
        else if (pstDispCtx->enCtxType == E_DRV_DISP_CTX_TYPE_INPUTPORT)
        {
            bRet = _HAL_DISP_GetCmdqByInputPortCtx(pstDispCtx, pCmdqCtx);
        }
        else
        {
            bRet = 0;
            *pCmdqCtx = NULL;
        }
    }
    return bRet;
}

MI_U8 HAL_DISP_GetUtilityIdByDevId(MI_U32 u32DevId, MI_S32 *ps32UtilityId)
{
    *ps32UtilityId = -(u32)(u32DevId != 0);
    return u32DevId == 0;
}

MI_U32 HAL_DISP_GetDeviceId(void *pstCtx, MI_U8 u8bDevContain)
{
    if (u8bDevContain == 0)
    {
        if (pstCtx != NULL)
            return **(MI_U32 **)(*(int *)((int)pstCtx + 0x10) + *(int *)((int)pstCtx + 4) * 4 + 4);
    }
    else if (pstCtx != NULL)
        return *(MI_U32 *)pstCtx;
    return 1;
}

MI_U16 HAL_DISP_GetDeviceTimeGenStart(void *pstCtx, MI_U32 u32DevId)
{
    MI_U16 u16TimeGenStart = 0;
    MI_U32 u32UtilId;

    HAL_DISP_GetUtilityIdByDevId(u32DevId, (MI_S32 *)&u32UtilId);
    if (g_stDispIrqHist.stWorkingStatus.stDevStatus[u32DevId].u8Deviceused
        && g_stDispIrqHist.stWorkingStatus.stDevStatus[u32DevId].u8bStartTimegen)
    {
        u16TimeGenStart = HAL_DISP_UTILITY_R2BYTEMaskDirect(0x123C50, 0x4000);
    }
    return u16TimeGenStart;
}

void HAL_DISP_SetTimeGenStartFlag(MI_U16 u16Val, void *pCtx, MI_U32 u32DevId)
{
    MI_U16 u16Val_00;
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (u16Val == 0)
    {
        u16Val_00 = 0;
    }
    else
        u16Val_00 = 0x4000;
    g_stDispIrqHist.stWorkingStatus.stDevStatus[u32DevId].u8bStartTimegen = (MI_U8)u16Val;
    if (pCmdqCtx == NULL)
    {
        HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123c50,u16Val_00,0x4000);
    }
    else
        HAL_DISP_UTILITY_W2BYTEMSK(0x123c50,u16Val_00,0x4000,pCmdqCtx);
    return;
}

void HAL_DISP_SetSwReset(MI_U8 u8Val, void *pCtx, MI_U32 u32DevId)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx == NULL)
    {
        HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123c00,(u16)u8Val,0xff);
    }
    else
        HAL_DISP_UTILITY_W2BYTEMSK(0x123c00,(u16)u8Val,0xff,pCmdqCtx);
}

void HAL_DISP_SetInterCfgDispPat(MI_U8 u8DispPat, MI_U8 u8PatMd, void *pCtx)
{
    MI_U16 u16Val;
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (u8DispPat == 0)
    {
        u16Val = 0;
    }
    else
        u16Val = 0x10;
    HAL_DISP_UTILITY_W2BYTEMSK(0x123c4e,u16Val,0x10,pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x123c4e,(u16)u8PatMd,0xf,pCmdqCtx);
    return;
}

void HAL_DISP_SetTgenFwVtt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x123c10,u16Val,2,pCmdqCtx);
}

void HAL_DISP_SetTgenHtt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x123c1e,u16Val,0xfff,pCmdqCtx);
}

void HAL_DISP_SetTgenVtt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x123c0e,u16Val,0xfff,pCmdqCtx);
}

void HAL_DISP_SetTgenHsyncSt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x123c12,u16Val,0xfff,pCmdqCtx);
}

void HAL_DISP_SetTgenHsyncEnd(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x123c14,u16Val,0xfff,pCmdqCtx);
}

void HAL_DISP_SetTgenVsyncSt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x123c02,u16Val,0xfff,pCmdqCtx);
}

void HAL_DISP_SetTgenVsyncEnd(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x123c04,u16Val,0xfff,pCmdqCtx);
}

void HAL_DISP_SetTgenHfdeSt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x123c16,u16Val,0xfff,pCmdqCtx);
}

void HAL_DISP_SetTgenHfdeEnd(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x123c18,u16Val,0xfff,pCmdqCtx);
}

void HAL_DISP_SetTgenVfdeSt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x123c06,u16Val,0xfff,pCmdqCtx);
}

void HAL_DISP_SetTgenVfdeEnd(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x123c08,u16Val,0xfff,pCmdqCtx);
}

void HAL_DISP_SetTgenHdeSt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x123c1a,u16Val,0xfff,pCmdqCtx);
}

void HAL_DISP_SetTgenHdeEnd(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x123c1c,u16Val,0xfff,pCmdqCtx);
}

void HAL_DISP_SetTgenVdeSt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x123c0a,u16Val,0xfff,pCmdqCtx);
}

void HAL_DISP_SetTgenVdeEnd(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x123c0c,u16Val,0xfff,pCmdqCtx);
}

void HAL_DISP_SetFrameColor(MI_U8 u8R, MI_U8 u8G, MI_U8 u8B, void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x123c22,(u16)u8B,0xff,pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x123c22,(u16)u8G << 8,0xff00,pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x123c24,(u16)u8R,0xff,pCmdqCtx);
}

void HAL_DISP_SetFrameColorForce(MI_U8 u8Val, void *pCtx)
{
    MI_U16 u16Val;
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (u8Val == 0)
    {
        u16Val = 0;
    }
    else
        u16Val = 0x100;
    if (pCmdqCtx == NULL)
    {
        HAL_DISP_UTILITY_W2BYTEMSKDirect(0x123c20,u16Val,0x100);
    }
    else
        HAL_DISP_UTILITY_W2BYTEMSK(0x123c20,u16Val,0x100,pCmdqCtx);
    return;
}

void HAL_DISP_SetFixedCsc(void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x123c32,0x1000,0xff00,pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x123c34,0x8080,0xffff,pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x123c36,0xcc4,0x3fff,pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x123c38,0x950,0x3fff,pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x123c3a,0x3ffc,0x3fff,pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x123c3c,0x397e,0x3fff,pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x123c3e,0x950,0x3fff,pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x123c40,0x3cde,0x3fff,pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x123c42,0x3ffe,0x3fff,pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x123c44,0x950,0x3fff,pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x123c46,0x1024,0x3fff,pCmdqCtx);
}

void HAL_DISP_SetInputPortCrop(void *pCtx)
{
    void *pCmdqCtx = NULL;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = (DRV_DISP_CTX_Config_t *)pCtx;
    DRV_DISP_CTX_InputPortContain_t *pstInputPortContain =
        pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32ContainIdx];

    HAL_DISP_GetCmdqByCtx(pCtx, &pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x123CA0, 0x0001, 0x0001, pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x123CA2, pstInputPortContain->stFrameData.au32Stride[0], 0xFFFF, pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x123CA4, pstInputPortContain->stAttr.u16SrcHeight, 0xFFFF, pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x123CA6, pstInputPortContain->stCrop.u16X, 0xFFFF, pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x123CA8, pstInputPortContain->stCrop.u16Width, 0xFFFF, pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x123CAA, pstInputPortContain->stCrop.u16Y, 0xFFFF, pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x123CAC, pstInputPortContain->stCrop.u16Height, 0xFFFF, pCmdqCtx);
}

void HAL_DISP_SetDispMux(void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx != NULL)
    {
        HAL_DISP_UTILITY_W2BYTEMSK(0x121014,0x200,0xff00,pCmdqCtx);
        HAL_DISP_UTILITY_W2BYTEMSK(0x1210a0,0,0xff00,pCmdqCtx);
        HAL_DISP_UTILITY_W2BYTEMSK(0x1210f4,0x100,0xff00,pCmdqCtx);
    }
}

void HAL_DISP_SetRdmaPatTgHtt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x12137e,u16Val,0xfff,pCmdqCtx);
}

void HAL_DISP_SetRdmaPatTgVtt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x12136e,u16Val,0xfff,pCmdqCtx);
}

void HAL_DISP_SetRdmaPatTgHsyncSt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x121372,u16Val,0xfff,pCmdqCtx);
}

void HAL_DISP_SetRdmaPatTgHsyncEnd(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x121374,u16Val,0xfff,pCmdqCtx);
}

void HAL_DISP_SetRdmaPatTgVsyncSt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x121362,u16Val,0xfff,pCmdqCtx);
}

void HAL_DISP_SetRdmaPatTgVsyncEnd(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x121364,u16Val,0xfff,pCmdqCtx);
}

void HAL_DISP_SetRdmaPatTgHfdeSt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x121376,u16Val,0xfff,pCmdqCtx);
}

void HAL_DISP_SetRdmaPatTgHfdeEnd(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x121378,u16Val,0xfff,pCmdqCtx);
}

void HAL_DISP_SetRdmaPatTgVfdeSt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x121366,u16Val,0xfff,pCmdqCtx);
}

void HAL_DISP_SetRdmaPatTgVfdeEnd(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x121368,u16Val,0xfff,pCmdqCtx);
}

void HAL_DISP_SetRdmaPatTgHdeSt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x12137a,u16Val,0xfff,pCmdqCtx);
}

void HAL_DISP_SetRdmaPatTgHdeEnd(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x12137c,u16Val,0xfff,pCmdqCtx);
}

void HAL_DISP_SetRdmaPatTgVdeSt(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x12136a,u16Val,0xfff,pCmdqCtx);
}

void HAL_DISP_SetTgenModeEn(void)
{
    _HAL_DISP_SetTgenModeEn();
}

void HAL_DISP_SetRdmaPatTgVdeEnd(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x12136c,u16Val,0xfff,pCmdqCtx);
}

void HAL_DISP_SetSgRdmaCfg(MI_SYS_PixelFormat_e ePixelFormat, void *pCtx)
{
    MI_U16 MVar1;
    u32 uVar2;
    MI_U16 u16Val;
    MI_U16 u16Val_00;
    u16 uVar3;
    u16 uVar4;
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (ePixelFormat - E_MI_SYS_PIXEL_FRAME_YUV422_YVYU < 2)
    {
        uVar4 = 1;
    }
    else
    {
        uVar4 = (u16)(ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21);
        if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY)
        {
            uVar3 = 1;
            goto LAB_60011ddc;
        }
    }
    uVar3 = (u16)(ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY);
LAB_60011ddc:
    uVar2 = ePixelFormat - E_MI_SYS_PIXEL_FRAME_ARGB8888;
    if (uVar2 < 3)
    {
        HAL_DISP_UTILITY_W2BYTEMSK(0x123c32,0,1,pCmdqCtx);
        if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_BGRA8888)
        {
            MVar1 = 0xc00;
            u16Val_00 = 0x200;
            u16Val = 0x1000;
        }
        else
        {
            u16Val_00 = 0x100;
            if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_ARGB8888)
            {
                MVar1 = 0;
                u16Val = 0x2000;
            }
            else
            {
                MVar1 = 0x800;
                u16Val = 0;
            }
        }
    }
    else
    {
        MVar1 = 0;
        u16Val_00 = 0;
        HAL_DISP_UTILITY_W2BYTEMSK(0x123c32,1,1,pCmdqCtx);
        u16Val = 0;
    }
    HAL_DISP_UTILITY_W2BYTEMSK(0x121302,uVar4 << 10,0x400,pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x121304,0,0x800,pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x121304,uVar3 << 0xc,0x1000,pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x121306,u16Val_00,0x300,pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x121306,MVar1,0xc00,pCmdqCtx);
    HAL_DISP_UTILITY_W2BYTEMSK(0x121306,u16Val,0x3000,pCmdqCtx);
    if (uVar2 < 3)
    {
        MVar1 = 0x8000;
    }
    else
        MVar1 = 0;
    HAL_DISP_UTILITY_W2BYTEMSK(0x121306,MVar1,0x8000,pCmdqCtx);
    if (uVar2 < 3)
    {
        MVar1 = 0;
    }
    else
        MVar1 = 0x300;
    HAL_DISP_UTILITY_W2BYTEMSK(0x121304,MVar1,0x300,pCmdqCtx);
    if (ePixelFormat - E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 < 2)
    {
        MVar1 = 0x10;
    }
    else
        MVar1 = 0;
    HAL_DISP_UTILITY_W2BYTEMSK(0x121304,MVar1,0x10,pCmdqCtx);
    if (ePixelFormat - E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 < 2)
    {
        MVar1 = 4;
    }
    else
        MVar1 = 0;
    HAL_DISP_UTILITY_W2BYTEMSK(0x121304,MVar1,4,pCmdqCtx);
    if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
    {
        MVar1 = 0x80;
    }
    else if (ePixelFormat - E_MI_SYS_PIXEL_FRAME_YUV422_UYVY < 3)
    {
        MVar1 = 0x80;
    }
    else
        MVar1 = 0;
    HAL_DISP_UTILITY_W2BYTEMSK(0x121304,MVar1,0x80,pCmdqCtx);
    if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422)
    {
        MVar1 = 0x20;
    }
    else
        MVar1 = 0;
    HAL_DISP_UTILITY_W2BYTEMSK(0x121304,MVar1,0x20,pCmdqCtx);
    if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR)
    {
        MVar1 = 0x40;
    }
    else
        MVar1 = 0;
    HAL_DISP_UTILITY_W2BYTEMSK(0x121304,MVar1,0x40,pCmdqCtx);
    if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR)
    {
        MVar1 = 8;
    }
    else
        MVar1 = 0;
    HAL_DISP_UTILITY_W2BYTEMSK(0x121304,MVar1,8,pCmdqCtx);
    return;
}

void HAL_DISP_SetSgRdmaSize(MI_SYS_PixelFormat_e ePixelFormat, void *pCtx)
{
    u16 uVar1;
    u16 uVar2;
    MI_U32 b;
    MI_U32 b_00;
    MI_U32 MVar3;
    u32 uVar4;
    MI_U16 u16Val;
    u32 uVar5;
    int iVar6;
    MI_U32 u32Reg;
    u32 uVar7;
    u32 uVar8;
    void *pCmdqCtx;
    MI_U32 u32DivW;
    MI_U32 u32DivH;

    uVar5 = 0;
    pCmdqCtx = NULL;
    iVar6 = *(int *)(*(int *)((int)pCtx + 0x10) + *(int *)((int)pCtx + 4) * 4 + 0xc);
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    MVar3 = _HAL_DISP_GetPlaneNum(ePixelFormat);
    uVar1 = *(u16 *)(iVar6 + 0x88);
    uVar2 = *(u16 *)(iVar6 + 0x8a);
    u32Reg = 0x125c04;
    do
    {
        if (uVar5 < MVar3)
        {
            _HAL_DISP_GetSrRdma128BitsDiv(ePixelFormat,(MI_U8)uVar5,&u32DivW,&u32DivH);
            b_00 = u32DivH;
            b = u32DivW;
            if ((u32DivW == 0) || (u32DivH == 0))
                break;
            if ((ePixelFormat & ~E_MI_SYS_PIXEL_FRAME_RGB565) == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
            {
            LAB_60012072:
                uVar8 = 8;
            }
            else if (ePixelFormat - E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422 < 3)
            {
                uVar8 = 0x10;
            }
            else
            {
                if (ePixelFormat - E_MI_SYS_PIXEL_FRAME_YUV422_UYVY < 3)
                    goto LAB_60012072;
                if (ePixelFormat - E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR < 2)
                {
                    uVar8 = 0x20;
                }
                else
                    uVar8 = 4;
            }
            uVar4 = ((u32)((uVar1 - 1) + uVar8) / (u32)(uVar8));
            uVar8 = ((u32)(uVar8 * uVar4) / (u32)(b));
            uVar4 = ((u32)((b_00 - 1) + (u32)uVar2) / (u32)(b_00));
            uVar7 = uVar8 * b;
            if ((ePixelFormat - E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR < 2) && (((uVar5 - 1) & 0xffff) < 2))
                uVar7 = uVar7 >> 1;
            HAL_DISP_UTILITY_W2BYTEMSK(u32Reg,(MI_U16)uVar8,0x1fff,pCmdqCtx);
            HAL_DISP_UTILITY_W2BYTEMSK(u32Reg + 2,(MI_U16)uVar4,0xffff,pCmdqCtx);
            u16Val = (MI_U16)uVar7;
        }
        else
        {
            HAL_DISP_UTILITY_W2BYTEMSK(u32Reg,0,0x1fff,pCmdqCtx);
            HAL_DISP_UTILITY_W2BYTEMSK(u32Reg + 2,0,0xffff,pCmdqCtx);
            u16Val = 0;
        }
        uVar5 = uVar5 + 1;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg + 6,u16Val,0x7fff,pCmdqCtx);
        u32Reg = u32Reg + 0x40;
    } while (uVar5 != 3);
    return;
}

void HAL_DISP_SetSgRdmaBufConfig(void *pCtx)
{
    MI_U32 MVar1;
    u32 uVar2;
    MI_U16 u16Val;
    u32 uVar3;
    MI_U32 u32Reg;
    MI_PHY *pMVar4;
    DRV_DISP_CTX_InputPortContain_t *pDVar5;
    void *pCmdqCtx;
    MI_U32 u32DivW;
    MI_U32 u32DivH;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = pCtx;

    uVar3 = 0;
    pCmdqCtx = NULL;
    u32Reg = 0x125c0c;
    pDVar5 = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32ContainIdx];
    HAL_DISP_GetCmdqByCtx(pstDispCtxCfg,&pCmdqCtx);
    pMVar4 = pDVar5->stFrameData.aPhyAddr;
    MVar1 = _HAL_DISP_GetPlaneNum(pDVar5->stFrameData.ePixelFormat);
    do
    {
        if (uVar3 < MVar1)
        {
            HAL_DISP_UTILITY_W2BYTE(u32Reg,(MI_U16)((u32)((int)*pMVar4 << 0xc) >> 0x10),pCmdqCtx);
            HAL_DISP_UTILITY_W2BYTE(u32Reg + 2, (u16)((u32)(int)*pMVar4 >> 0x14) | (u16)(*(int *)((int)pMVar4 + 4) << 0xc), pCmdqCtx);
            _HAL_DISP_GetSrRdma128BitsDiv(pDVar5->stFrameData.ePixelFormat,(MI_U8)uVar3,&u32DivW,&u32DivH);
            if ((u32DivW == 0) || (u32DivH == 0))
                break;
            uVar2 = ((u32)(pDVar5->stFrameData.au32Stride[uVar3]) / (u32)(u32DivW));
            u16Val = (MI_U16)uVar2;
        }
        else
        {
            HAL_DISP_UTILITY_W2BYTE(u32Reg,0,pCmdqCtx);
            HAL_DISP_UTILITY_W2BYTE(u32Reg + 2,0,pCmdqCtx);
            u16Val = 0;
        }
        uVar3 = uVar3 + 1;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg - 4,u16Val,0x7fff,pCmdqCtx);
        u32Reg = u32Reg + 0x40;
        pMVar4 = pMVar4 + 1;
    } while (uVar3 != 3);
}

void HAL_DISP_SetSgRdmaEn(void *pCtx, void *pCfg)
{
    MI_U16 MVar1;
    MI_U32 MVar2;
    MI_U32 u32Reg;
    MI_U16 u16Mask;
    u32 uVar3;
    DRV_DISP_CTX_InputPortContain_t *pDVar4;
    MI_U32 u32Reg_00;
    void *pCmdqCtx;
    MI_U32 u32FifoSize[3];
    MI_U32 u32FifoStart[3];
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = pCtx;

    pCmdqCtx = NULL;
    pDVar4 = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32ContainIdx];
    HAL_DISP_GetCmdqByCtx(pstDispCtxCfg,&pCmdqCtx);
    MVar2 = _HAL_DISP_GetPlaneNum(pDVar4->stFrameData.ePixelFormat);
    if (MVar2 == 1)
    {
        u32FifoSize[0] = 2;
    }
    else
    {
        u32FifoSize[0] = 1;
        if (MVar2 == 2)
        {
            u32FifoSize[1] = 1;
            u32FifoStart[1] = 1;
        }
        else
        {
            u32FifoSize[1] = 0;
            u32FifoSize[2] = 0;
            u32FifoStart[1] = 2;
            u32FifoStart[2] = 3;
        }
    }
    u32FifoStart[0] = 0;
    uVar3 = 0;
    do
    {
        u32Reg = uVar3 * 0x40 + 0x125c00;
        if (uVar3 < MVar2)
        {
            MVar1 = (MI_U16)*(u8 *)pCfg;
            u32Reg_00 = uVar3 * 0x40 + 0x125c02;
            if (*(u8 *)pCfg != 0)
                MVar1 = 1;
            HAL_DISP_UTILITY_W2BYTEMSK(u32Reg,MVar1,1,pCmdqCtx);
            HAL_DISP_UTILITY_W2BYTEMSK(u32Reg_00,(MI_U16)(u32FifoSize[uVar3] << 8),0x700,pCmdqCtx);
            u16Mask = 0x3000;
            MVar1 = (MI_U16)((u32FifoStart[uVar3] & 0xf) << 0xc);
            u32Reg = u32Reg_00;
        }
        else
        {
            u16Mask = 1;
            MVar1 = 0;
        }
        uVar3 = uVar3 + 1;
        HAL_DISP_UTILITY_W2BYTEMSK(u32Reg,MVar1,u16Mask,pCmdqCtx);
    } while (uVar3 != 3);
    if (*(s8 *)pCfg == 0)
    {
        MVar1 = 0;
    }
    else
        MVar1 = 0x8000;
    HAL_DISP_UTILITY_W2BYTEMSK(0x121302,MVar1,0x8000,pCmdqCtx);
    MVar1 = HAL_DISP_UTILITY_R2BYTEMaskDirect(0x1210f4,2);
    if (*(s8 *)pCfg == 0)
    {
        if (MVar1 == 0)
            return;
        MVar1 = 4;
    }
    else
    {
        if (MVar1 != 0)
            return;
        HAL_DISP_UTILITY_W2BYTEMSK(0x1210f4,4,4,pCmdqCtx);
        MVar1 = 2;
    }
    HAL_DISP_UTILITY_W2BYTEMSK(0x1210f4,MVar1,MVar1,pCmdqCtx);
}

void HAL_DISP_SetSgRdmaFifoPush(void *pCtx)
{
    MI_U32 MVar1;
    MI_U32 MVar2;
    DRV_DISP_CTX_InputPortContain_t *pDVar3;
    void *pCmdqCtx;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = pCtx;

    pCmdqCtx = NULL;
    pDVar3 = pstDispCtxCfg->pstCtxContain->pstInputPortContain[pstDispCtxCfg->u32ContainIdx];
    HAL_DISP_GetCmdqByCtx(pstDispCtxCfg,&pCmdqCtx);
    MVar1 = _HAL_DISP_GetPlaneNum(pDVar3->stFrameData.ePixelFormat);
    for (MVar2 = 0; MVar2 != MVar1; MVar2 = MVar2 + 1)
        HAL_DISP_UTILITY_W2BYTEMSK(MVar2 * 0x40 + 0x125c00,0x10,0x10,pCmdqCtx);
}

void HAL_DISP_SetCmdqIntMask(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x123cc6,u16Val,0xff,pCmdqCtx);
}

void HAL_DISP_SetCmdqIntClear(MI_U16 u16Val, void *pCtx)
{
    void *pCmdqCtx;

    pCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,&pCmdqCtx);
    if (pCmdqCtx != NULL)
        HAL_DISP_UTILITY_W2BYTEMSK(0x123cca,u16Val,0xff,pCmdqCtx);
}

void HAL_DISP_LpllSetTbl(MI_U16 u16LpllIdx, MI_U32 u32LpllSet, MI_U8 bDsi)
{
    _HAL_DISP_LpllDumpSetting(u16LpllIdx,bDsi);
    _HAL_DISP_LpllSetLpllSet(u32LpllSet);
}

void HAL_DISP_LcdSetUnifiedPrototypeConfig(void *pCtx)
{
    int iVar1;

    iVar1 = *(int *)(*(int *)(*(int *)((int)pCtx + 0x10) + *(int *)((int)pCtx + 4) * 4 + 4) + 0xc);
    if (iVar1 == 0x10000)
    {
        _HAL_DISP_SetTtlFmt();
        _HAL_DISP_LcdSetBtEncMode();
        _HAL_DISP_LcdSetBtEncModeEn(0);
        _HAL_DISP_SetYuv444To422(0);
        _HAL_DISP_SetBtModeSel();
        _HAL_DISP_SetBtModeAuto(0);
        _HAL_DISP_SetTtlMux();
        _HAL_DISP_SetTgenFwVtt();
        _HAL_DISP_SetCkgPipeTtl();
        return;
    }
    if (iVar1 == 0x40000)
    {
        _HAL_DISP_LcdSetBtEncMode();
        _HAL_DISP_LcdSetRgbR2YMode();
        _HAL_DISP_LcdSetBtEncModeEn(1);
        _HAL_DISP_SetYuv444To422(1);
        _HAL_DISP_SetTgenFwVtt();
        _HAL_DISP_SetBtModeAuto(1);
        _HAL_DISP_SetBtMux();
        _HAL_DISP_SetBtModeSel();
        _HAL_DISP_SetCkgPipeBt();
        return;
    }
}

void HAL_DISP_LcdSetUnifiedPolarityConfig(void *pCtx)
{
    int iVar1;

    iVar1 = *(int *)(*(int *)((int)pCtx + 0x10) + *(int *)((int)pCtx + 4) * 4 + 4);
    _HAL_DISP_LcdSetRgbVsyncPol((u16)*(u8 *)(iVar1 + 0x2b3));
    _HAL_DISP_LcdSetRgbHsyncPol((u16)*(u8 *)(iVar1 + 0x2b2));
    _HAL_DISP_LcdSetRgbClkPol(*(MI_U32 *)(iVar1 + 0xc),(u16)*(u8 *)(iVar1 + 0x2b0));
}

void HAL_DISP_LcdSetUnifiedSwapChnConfig(void *pCtx)
{
    int iVar1;

    iVar1 = *(int *)(*(int *)((int)pCtx + 0x10) + *(int *)((int)pCtx + 4) * 4 + 4);
    _HAL_DISP_LcdPnlSetRgbSwap(*(MI_U8 *)(iVar1 + 0x2b4),*(MI_U8 *)(iVar1 + 0x2b5),*(MI_U8 *)(iVar1 + 0x2b6));
    _HAL_DISP_LcdPnlSetRgbMlSwap(*(MI_U8 *)(iVar1 + 0x2b7));
}

void HAL_DISP_LpllSetSscEn(MI_U8 u8Val)
{
    _HAL_DISP_LpllSetSscEn(u8Val);
}

void HAL_DISP_LpllSetSscConfigEx(MI_DISP_IMPL_MhalPnlUnifiedTgnSpreadSpectrumConfig_t *pstSscCfg)
{
    _HAL_DISP_LpllSetSscEn(1);
    _HAL_DISP_LpllSetSscStep(pstSscCfg->u16SpreadSpectrumStep);
    _HAL_DISP_LpllSetSscSpan(pstSscCfg->u16SpreadSpectrumSpan);
}

void HAL_DISP_LcdSetUnifiedRgbDeltaMode(void *pCtx)
{
}

void HAL_DISP_LcdSetPadMux(void *pCtx)
{
    MI_U32 u32Interface;
    DRV_DISP_CTX_DeviceContain_t *pDVar1;
    DRV_DISP_CTX_Config_t *pstDispCtxCfg = pCtx;

    pDVar1 = pstDispCtxCfg->pstCtxContain->pstDevContain[pstDispCtxCfg->u32ContainIdx];
    u32Interface = pDVar1->u32Interface;
    if (u32Interface != 0x80000)
    {
        if (u32Interface < 0x80001)
        {
            if (u32Interface == 0x10000)
            {
                _HAL_DISP_LcdSetTTLPadMux(pDVar1->stPnlUdParamCfg.u16PadMux);
                return;
            }
            if (u32Interface != 0x40000)
                return;
        }
        else if (u32Interface != 0x100000)
        {
            if (u32Interface != 0x400000)
                return;
            _HAL_DISP_LcdSetRGBPadMux(pDVar1->stPnlUdParamCfg.eOutputFormatBitMode,pDVar1->stPnlUdParamCfg.u16PadMux) ;
            return;
        }
    }
    _HAL_DISP_LcdSetBTPadMux(u32Interface,pDVar1->stPnlUdParamCfg.u16PadMux);
}

MI_U32 HAL_DISP_WaitDeviceVdeStm(void *pstCtx, MI_U32 u32DevId, MI_U8 u8bDone)
{
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx = NULL;
    MI_DISP_IMPL_MhalRegAccessType_e enRegType;
    MI_U16 u16TimeGenStart;
    MI_U16 u16ReverseMsk = u8bDone ? 0x0040 : 0x0080;
    MI_U16 u16WaitMsk = u8bDone ? 0x0080 : 0x0040;

    HAL_DISP_GetCmdqByCtx(pstCtx, (void **)&pstCmdqCtx);
    u16TimeGenStart = HAL_DISP_GetDeviceTimeGenStart(pstCtx, u32DevId);
    enRegType = pstCmdqCtx ? E_MI_DISP_REG_ACCESS_CMDQ : E_MI_DISP_REG_ACCESS_CPU;
    if (u16TimeGenStart)
    {
        HAL_DISP_UTILITY_WritePollCmdByType(0x123CCE, u16ReverseMsk, u16ReverseMsk, HAL_DISP_POLL_TIME, 1, pstCmdqCtx,
                                            enRegType);
        HAL_DISP_UTILITY_WritePollCmdByType(0x123CCE, u16WaitMsk, u16WaitMsk, HAL_DISP_POLL_TIME, 1, pstCmdqCtx,
                                            enRegType);
    }
    return 0;
}

MI_U8 HAL_DISP_CheckCmdqIdle(void *pCtx)
{
    MI_U16 MVar1;
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx;

    pstCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,(void **)&pstCmdqCtx);
    MVar1 = HAL_DISP_UTILITY_R2BYTEMaskDirect(0x123c50,0x8000);
    return MVar1 == 0;
}

void HAL_DISP_ClearCmdq(void *pCtx, MI_DISP_IMPL_MhalRegAccessType_e enRegType)
{
    HAL_DISP_UTILITY_CmdqContext_t *pstCmdqCtx;

    pstCmdqCtx = NULL;
    HAL_DISP_GetCmdqByCtx(pCtx,(void **)&pstCmdqCtx);
    if (pstCmdqCtx != NULL)
    {
        HAL_DISP_UTILITY_W2BYTEMSKByType(0x123cc8,0xffff,0xffff,pstCmdqCtx,enRegType);
        HAL_DISP_UTILITY_WritePollCmdByType(0x123c50,0,0x8000,100000,1,pstCmdqCtx,enRegType);
        HAL_DISP_UTILITY_W2BYTEMSKByType(0x123cc8,0,0xffff,pstCmdqCtx,enRegType);
    }
}
