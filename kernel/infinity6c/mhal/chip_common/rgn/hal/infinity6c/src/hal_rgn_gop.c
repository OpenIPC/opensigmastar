#include <linux/kernel.h>
#include "../../../../../include/common/mhal_common.h"
#include "../../../../../include/common/mhal_cmdq.h"
#include "../../../drv/pub/mhal_rgn_datatype.h"
#include "../../common/rgn_debug.h"
#include "../../common/hal_rgn_st.h"
#include "../../../drv/inc/drv_rgn_ctx.h"
#include "../inc/hal_rgn_gop.h"
#include "../inc/hal_rgn_util.h"

#define GOP_PALETTE_WR_EN 0x0100
#define GOP_CLK_REG       0x1038c8

typedef struct
{
    u16 u16HStart;
    u16 u16VStart;
    u16 u16HEnd;
    u16 u16VEnd;
} HalGopGwinSizeReg_t;

u16 HalGopGetPixel2Byte(u16 u16Width, MhalRgnGopPixelFormat_e enFmt)
{
    u16 u16Pixel2Byte = u16Width;

    switch (enFmt)
    {
        case E_MHAL_GOP_PIXEL_FORMAT_ARGB1555:
        case E_MHAL_GOP_PIXEL_FORMAT_ARGB4444:
        case E_MHAL_GOP_PIXEL_FORMAT_RGB565:
        case E_MHAL_GOP_PIXEL_FORMAT_UV8Y8:
            u16Pixel2Byte = u16Width << 1;
            break;
        case E_MHAL_GOP_PIXEL_FORMAT_ARGB8888:
            u16Pixel2Byte = u16Width << 2;
            break;
        case E_MHAL_GOP_PIXEL_FORMAT_I2:
            u16Pixel2Byte = u16Width >> 2;
            break;
        case E_MHAL_GOP_PIXEL_FORMAT_I4:
            u16Pixel2Byte = u16Width >> 1;
            break;
        case E_MHAL_GOP_PIXEL_FORMAT_I8:
        default:
            break;
    }
    return u16Pixel2Byte;
}

inline u16 HalGopGetBindMode(DrvRgnCtxGopContain_t *pstGopContainCfg);
inline u16 HalGopGetBindMode(DrvRgnCtxGopContain_t *pstGopContainCfg)
{
    u16 u16Val;

    if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_LDC || pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_CUR_0
        || pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_CUR_1)
    {
        u16Val = (pstGopContainCfg->enOutputFmt << 10) | 0x4000;
    }
    else if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_UI)
    {
        u16Val = (pstGopContainCfg->enOutputFmt << 10) | 0x000a;
    }
    else
    {
        u16Val = (pstGopContainCfg->enOutputFmt << 10) | 0x4002;
    }
    return u16Val;
}

inline u16 HalGopGetMiuAlign(DrvRgnCtxGopContain_t *pstGopContainCfg);
inline u16 HalGopGetMiuAlign(DrvRgnCtxGopContain_t *pstGopContainCfg)
{
    return 4;
}

inline void HalGopGetGwinSize(DrvRgnCtxGopContain_t *pstGopContainCfg, MhalRgnWindowConfig_t *ptWinCfg,
                              MhalRgnGopPixelFormat_e ePixelFormat, HalGopGwinSizeReg_t *pstGwinSize,
                              HalGopGwinSizeReg_t *pstGwinReg);
inline void HalGopGetGwinSize(DrvRgnCtxGopContain_t *pstGopContainCfg, MhalRgnWindowConfig_t *ptWinCfg,
                              MhalRgnGopPixelFormat_e ePixelFormat, HalGopGwinSizeReg_t *pstGwinSize,
                              HalGopGwinSizeReg_t *pstGwinReg)
{
    u16 u16MiuBus = HalGopGetMiuAlign(pstGopContainCfg);

    if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_UI)
    {
        pstGwinSize->u16HStart = HalGopGetPixel2Byte(ptWinCfg->u16X, ePixelFormat) >> u16MiuBus;
        pstGwinSize->u16VStart = ptWinCfg->u16Y;
        pstGwinSize->u16HEnd   = HalGopGetPixel2Byte(ptWinCfg->u16X + ptWinCfg->u16Width, ePixelFormat) >> u16MiuBus;
        pstGwinSize->u16VEnd   = ptWinCfg->u16Y + ptWinCfg->u16Height;
        pstGwinReg->u16HStart  = 0x08;
        pstGwinReg->u16VStart  = 0x0c;
        pstGwinReg->u16HEnd    = 0x0a;
        pstGwinReg->u16VEnd    = 0x10;
    }
    else
    {
        pstGwinSize->u16HStart = ptWinCfg->u16X;
        pstGwinSize->u16VStart = ptWinCfg->u16Y;
        pstGwinSize->u16HEnd   = ptWinCfg->u16X + ptWinCfg->u16Width - 1;
        pstGwinSize->u16VEnd   = ptWinCfg->u16Y + ptWinCfg->u16Height - 1;
        pstGwinReg->u16HStart  = 0x06;
        pstGwinReg->u16VStart  = 0x0a;
        pstGwinReg->u16HEnd    = 0x08;
        pstGwinReg->u16VEnd    = 0x0c;
    }
}

u16 HalGopTransPixenFmtToRealVal(MhalRgnGopType_e enType, MhalRgnGopPixelFormat_e enFmt)
{
    u16 u16Val;

    if (enType == E_MHAL_RGN_GOP_TYPE_DISP_UI)
    {
        switch (enFmt)
        {
            case E_MHAL_GOP_PIXEL_FORMAT_ARGB1555:
                u16Val = 0x6;
                break;
            case E_MHAL_GOP_PIXEL_FORMAT_ARGB4444:
                u16Val = 0x2;
                break;
            case E_MHAL_GOP_PIXEL_FORMAT_I2:
                u16Val = 0xe;
                break;
            case E_MHAL_GOP_PIXEL_FORMAT_I4:
                u16Val = 0xd;
                break;
            case E_MHAL_GOP_PIXEL_FORMAT_I8:
                u16Val = 0x4;
                break;
            case E_MHAL_GOP_PIXEL_FORMAT_RGB565:
                u16Val = 0x1;
                break;
            case E_MHAL_GOP_PIXEL_FORMAT_ARGB8888:
                u16Val = 0x5;
                break;
            case E_MHAL_GOP_PIXEL_FORMAT_UV8Y8:
                u16Val = 0x9;
                break;
            default:
                u16Val = 0xff;
                break;
        }
    }
    else
    {
        switch (enFmt)
        {
            case E_MHAL_GOP_PIXEL_FORMAT_ARGB1555:
                u16Val = 0x3;
                break;
            case E_MHAL_GOP_PIXEL_FORMAT_ARGB4444:
                u16Val = 0x4;
                break;
            case E_MHAL_GOP_PIXEL_FORMAT_I2:
                u16Val = 0x2;
                break;
            case E_MHAL_GOP_PIXEL_FORMAT_I4:
                u16Val = 0x1;
                break;
            case E_MHAL_GOP_PIXEL_FORMAT_I8:
                u16Val = 0x0;
                break;
            case E_MHAL_GOP_PIXEL_FORMAT_RGB565:
                u16Val = 0x5;
                break;
            case E_MHAL_GOP_PIXEL_FORMAT_ARGB8888:
                u16Val = 0x6;
                break;
            default:
                u16Val = 0xff;
                break;
        }
    }
    return u16Val;
}

inline void HalGopGetStretchWidthHeight(DrvRgnCtxGopContain_t *pstGopContainCfg, u16 *pu16Width, u16 *pu16Height);
inline void HalGopGetStretchWidthHeight(DrvRgnCtxGopContain_t *pstGopContainCfg, u16 *pu16Width, u16 *pu16Height)
{
    if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_UI)
    {
        *pu16Width = *pu16Width >> 1;
    }
    else if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_VENC || pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_JPE)
    {
        *pu16Width  = ALIGN(*pu16Width, 16);
        *pu16Height = ALIGN(*pu16Height, 8);
    }
}

void HalGopCalStrWinRatio(u32 *ratio_floor, u32 *init, u16 src, u16 dst)
{
    if (src == dst)
    {
        *ratio_floor = 0x1000;
        *init        = 0;
    }
    else
    {
        *ratio_floor = (src * 0x1000) / dst;
        *init        = (src * 0x1000) - (*ratio_floor * dst);
    }
}

void HalGopWriteDoubleBuffer(DrvRgnCtxConfig_t *pstRgnCtxCfg)
{
    DrvRgnCtxGopContain_t *pstGopContainCfg = pstRgnCtxCfg->pstCtxContainCfg;
    void *                 pCmdqContainCfg  = &pstRgnCtxCfg->stCmdqContain;
    u16                    u16Val;

    if (pstGopContainCfg->enWrRegType == E_HAL_GOP_WREG_ALLBANK_DOUBLE)
    {
        u16Val = 0x100;
    }
    else if (pstGopContainCfg->enWrRegType == E_HAL_GOP_WREG_ONEBANK_DOUBLE)
    {
        u16Val = 0x400;
    }
    else
    {
        u16Val = 0x200;
    }
    HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + 0xfe, 0, 0x0f00, pCmdqContainCfg);
    HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + 0xfe, u16Val, 0x0f0f, pCmdqContainCfg);
    HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + 0xfe, 0, 0x0f00, pCmdqContainCfg);
}

u32 HalGopGetOsdRegBaseAddr(DrvRgnCtxGopContain_t *pstGopContainCfg)
{
    u32 u32Base = 0;

    if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_SCL)
    {
        if (pstGopContainCfg->s32GopId == 0)
        {
            if (pstGopContainCfg->s32DevId == 0)
            {
                u32Base = 0x121500;
            }
            else if (pstGopContainCfg->s32DevId == 1)
            {
                u32Base = 0x121600;
            }
            else if (pstGopContainCfg->s32DevId == 2)
            {
                u32Base = 0x121700;
            }
            else if (pstGopContainCfg->s32DevId == 3)
            {
                u32Base = 0x121800;
            }
        }
    }
    else if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_CUR_0)
    {
        u32Base = 0x123c00;
    }
    return u32Base;
}

u32 HalGopGetRegBaseAddr(DrvRgnCtxGopContain_t *pstGopContainCfg)
{
    u32 u32Base = 0;

    switch (pstGopContainCfg->enType)
    {
        case E_MHAL_RGN_GOP_TYPE_SCL:
            if (pstGopContainCfg->s32GopId == 0 && pstGopContainCfg->s32DevId < 7)
            {
                u32Base = 0x128100;
            }
            break;
        case E_MHAL_RGN_GOP_TYPE_DISP_UI:
            if (pstGopContainCfg->s32GopId == 0)
            {
                if (pstGopContainCfg->s32DevId == 0)
                {
                    u32Base = 0x11a400;
                }
            }
            else if (pstGopContainCfg->s32GopId == 1)
            {
                if (pstGopContainCfg->s32DevId == 1)
                {
                    u32Base = 0x11b400;
                }
            }
            break;
        case E_MHAL_RGN_GOP_TYPE_DISP_CUR_0:
            if (pstGopContainCfg->s32GopId == 0)
            {
                if (pstGopContainCfg->s32DevId == 0)
                {
                    u32Base = 0x128100;
                }
            }
            break;
        case E_MHAL_RGN_GOP_TYPE_DISP_CUR_1:
            if (pstGopContainCfg->s32GopId == 0)
            {
                if (pstGopContainCfg->s32DevId == 0)
                {
                    u32Base = 0x11a600;
                }
            }
            else if (pstGopContainCfg->s32GopId == 1)
            {
                if (pstGopContainCfg->s32DevId == 1)
                {
                    u32Base = 0x11b600;
                }
            }
            break;
        case E_MHAL_RGN_GOP_TYPE_VENC:
            if (pstGopContainCfg->s32GopId == 0)
            {
                if (pstGopContainCfg->s32DevId == 0)
                {
                    u32Base = 0x168700;
                }
            }
            break;
        case E_MHAL_RGN_GOP_TYPE_JPE:
            if (pstGopContainCfg->s32GopId == 0)
            {
                if (pstGopContainCfg->s32DevId == 0)
                {
                    u32Base = 0x123500;
                }
            }
            else if (pstGopContainCfg->s32GopId == 1)
            {
                if (pstGopContainCfg->s32DevId == 1)
                {
                    u32Base = 0x123900;
                }
            }
            break;
        case E_MHAL_RGN_GOP_TYPE_LDC:
        default:
            break;
    }
    return u32Base;
}

u32 HalGopGetGwinRegBaseAddr(DrvRgnCtxGopContain_t *pstGopContainCfg, u8 u8GwinId)
{
    u32 u32GwinBase;
    u32 u32RegBaseShift;

    if (u8GwinId < 4)
    {
        u32GwinBase = 0x100;
    }
    else
    {
        u32GwinBase = 0x200;
    }
    if (u8GwinId == 1 || u8GwinId == 5)
    {
        u32RegBaseShift = 0x20;
    }
    else if (u8GwinId == 2 || u8GwinId == 6)
    {
        u32RegBaseShift = 0x40;
    }
    else if (u8GwinId == 3 || u8GwinId == 7)
    {
        u32RegBaseShift = 0x60;
    }
    else
    {
        u32RegBaseShift = 0;
    }
    return pstGopContainCfg->u32GopRegBase + u32GwinBase + u32RegBaseShift;
}

void HalGopOsdInit(DrvRgnCtxConfig_t *pstRgnCtxCfg)
{
}

void HalGopOsdEnable(DrvRgnCtxConfig_t *pstRgnCtxCfg, u8 bEn)
{
    DrvRgnCtxGopContain_t *pstGopContainCfg = pstRgnCtxCfg->pstCtxContainCfg;
    void *                 pCmdqContainCfg  = &pstRgnCtxCfg->stCmdqContain;
    u32                    u32RegGopToOsdbReg = 0x12101e;
    u32                    u32RegGopToOsdbMsk = 0x0e00;
    u32                    u32RegGopToOsdVal  = 0;

    if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_SCL)
    {
        if (pstGopContainCfg->s32DevId == 0)
        {
            u32RegGopToOsdVal = 0x0000;
        }
        else if (pstGopContainCfg->s32DevId == 1)
        {
            u32RegGopToOsdVal = 0x0200;
        }
        else if (pstGopContainCfg->s32DevId == 2)
        {
            u32RegGopToOsdVal = 0x0400;
        }
        else if (pstGopContainCfg->s32DevId == 3)
        {
            u32RegGopToOsdVal = 0x0600;
        }
        if (bEn)
        {
            HalRgnUtilWrite2ByteMsk(u32RegGopToOsdbReg, u32RegGopToOsdVal, u32RegGopToOsdbMsk, pCmdqContainCfg);
        }
        HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32OsdRegBase + 0xa0, bEn ? 0x0001 : 0x0000, 0x0001, pCmdqContainCfg);
    }
    else if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_CUR_0)
    {
        u32RegGopToOsdVal = 0x0e00;
        if (bEn)
        {
            HalRgnUtilWrite2ByteMsk(u32RegGopToOsdbReg, u32RegGopToOsdVal, u32RegGopToOsdbMsk, pCmdqContainCfg);
        }
        HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32OsdRegBase + 0xc0, bEn ? 0x0001 : 0x0000, 0x0001, pCmdqContainCfg);
    }
}

void HalGopSetSlowThdSel(DrvRgnCtxConfig_t *pstRgnCtxCfg)
{
    DrvRgnCtxGopContain_t *pstGopContainCfg = pstRgnCtxCfg->pstCtxContainCfg;
    void *                 pCmdqContainCfg  = &pstRgnCtxCfg->stCmdqContain;
    u32                    u32RegGopToSlowThdReg = pstGopContainCfg->u32GopRegBase + 0x20;
    u32                    u32RegGopToSlowThdMsk = 0xf000;
    u32                    u32RegGopToSlowThdVal = 0;

    if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_SCL)
    {
        if (pstGopContainCfg->s32DevId == 0)
        {
            u32RegGopToSlowThdVal = 0x0000;
        }
        else if (pstGopContainCfg->s32DevId == 1)
        {
            u32RegGopToSlowThdVal = 0x2000;
        }
        else if (pstGopContainCfg->s32DevId == 2)
        {
            u32RegGopToSlowThdVal = 0x4000;
        }
        else if (pstGopContainCfg->s32DevId == 3)
        {
            u32RegGopToSlowThdVal = 0x6000;
        }
        HalRgnUtilWrite2ByteMsk(u32RegGopToSlowThdReg, u32RegGopToSlowThdVal, u32RegGopToSlowThdMsk, pCmdqContainCfg);
    }
    else if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_CUR_0)
    {
        u32RegGopToSlowThdVal = 0xe000;
        HalRgnUtilWrite2ByteMsk(u32RegGopToSlowThdReg, u32RegGopToSlowThdVal, u32RegGopToSlowThdMsk, pCmdqContainCfg);
    }
}

void HalGopInit(DrvRgnCtxConfig_t *pstRgnCtxCfg)
{
    DrvRgnCtxGopContain_t *pstGopContainCfg = pstRgnCtxCfg->pstCtxContainCfg;
    void *                 pCmdqContainCfg  = &pstRgnCtxCfg->stCmdqContain;
    u16                    u16Mode;
    u16                    u16Width;
    u16                    u16Height;

    HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase, 0x0001, 0x0001, pCmdqContainCfg);
    HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase, 0x0000, 0x0001, pCmdqContainCfg);
    u16Mode = HalGopGetBindMode(pstGopContainCfg);
    HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase, u16Mode, 0x440a, pCmdqContainCfg);
    HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + 0x04, 0x0080, 0x00c0, pCmdqContainCfg);
    HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + 0x32, pstGopContainCfg->u32DmaThrd, 0x00ff,
                            pCmdqContainCfg);
    if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_CUR_0)
    {
        HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + 0x02, 0x0300, 0x0f00, pCmdqContainCfg);
        HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + 0x02, 0x4000, 0xf000, pCmdqContainCfg);
        HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + 0x38, 0x0f00, 0x0f00, pCmdqContainCfg);
    }
    if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_UI || pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_CUR_0
        || pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_CUR_1)
    {
        HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + 0x20, 0x0501, 0x0fff, pCmdqContainCfg);
    }
    else if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_VENC || pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_JPE)
    {
        HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + 0x20, 0x0000, 0x0080, pCmdqContainCfg);
        if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_JPE)
        {
            HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + 0x34, 0x0000, 0x0003, pCmdqContainCfg);
        }
    }
    else
    {
        HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + 0xe0, 0x0000, 0xc000, pCmdqContainCfg);
    }
    u16Width  = pstGopContainCfg->stStretchSrcWinCfg.u16Width;
    u16Height = pstGopContainCfg->stStretchSrcWinCfg.u16Height;
    HalGopGetStretchWidthHeight(pstGopContainCfg, &u16Width, &u16Height);
    HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + 0x60, u16Width, 0x0fff, pCmdqContainCfg);
    HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + 0x62, u16Height, 0x0fff, pCmdqContainCfg);
    HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + 0x64, pstGopContainCfg->stStretchSrcWinCfg.u16X, 0x0fff,
                            pCmdqContainCfg);
    HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + 0x68, pstGopContainCfg->stStretchSrcWinCfg.u16Y, 0x0fff,
                            pCmdqContainCfg);
    HalRgnUtilWrite2ByteMsk(0x113742, 0x0000, 0x0fff, pCmdqContainCfg);
    HalRgnUtilWrite2ByteMsk(0x11374c, 0x0000, 0x0fff, pCmdqContainCfg);
}

void HalGopInitGwin(DrvRgnCtxConfig_t *pstRgnCtxCfg, u8 u8GwinId)
{
    DrvRgnCtxGopContain_t *    pstGopContainCfg  = pstRgnCtxCfg->pstCtxContainCfg;
    DrvRgnCtxGopGwinContain_t *pstGwinContainCfg = &pstGopContainCfg->pstGwinContain[u8GwinId];
    void *                     pCmdqContainCfg   = &pstRgnCtxCfg->stCmdqContain;
    u16                        u16MiuBus;
    u32                        u32BaseAddr;
    HalGopGwinSizeReg_t        stGwinSize, stGwinReg;

    u16MiuBus   = HalGopGetMiuAlign(pstGopContainCfg);
    u32BaseAddr = (u32)pstGwinContainCfg->u64PhyAddr;
    u32BaseAddr = u32BaseAddr >> u16MiuBus;
    HalRgnUtilWrite2ByteMsk(pstGwinContainCfg->u32GwinBaseAddr + 0x02, u32BaseAddr & 0xffff, 0xffff, pCmdqContainCfg);
    HalRgnUtilWrite2ByteMsk(pstGwinContainCfg->u32GwinBaseAddr + 0x04, u32BaseAddr >> 16, 0x0fff, pCmdqContainCfg);
    HalRgnUtilWrite2ByteMsk(
        pstGwinContainCfg->u32GwinBaseAddr + 0x0e,
        HalGopGetPixel2Byte(pstGwinContainCfg->stWinCfg.u16Width, pstGwinContainCfg->enPixelFormat) >> u16MiuBus, 0x7fff,
        pCmdqContainCfg);
    if (pstGopContainCfg->enType != E_MHAL_RGN_GOP_TYPE_DISP_UI)
    {
        HalRgnUtilWrite2ByteMsk(pstGwinContainCfg->u32GwinBaseAddr + 0x10, pstGwinContainCfg->u16XOffset << 8, 0x3f00,
                                pCmdqContainCfg);
    }
    HalGopGetGwinSize(pstGopContainCfg, &pstGwinContainCfg->stWinCfg, pstGwinContainCfg->enPixelFormat, &stGwinSize,
                      &stGwinReg);
    HalRgnUtilWrite2ByteMsk(pstGwinContainCfg->u32GwinBaseAddr + stGwinReg.u16HStart, stGwinSize.u16HStart, 0x0fff,
                            pCmdqContainCfg);
    HalRgnUtilWrite2ByteMsk(pstGwinContainCfg->u32GwinBaseAddr + stGwinReg.u16HEnd, stGwinSize.u16HEnd, 0x0fff,
                            pCmdqContainCfg);
    HalRgnUtilWrite2ByteMsk(pstGwinContainCfg->u32GwinBaseAddr + stGwinReg.u16VStart, stGwinSize.u16VStart, 0x0fff,
                            pCmdqContainCfg);
    HalRgnUtilWrite2ByteMsk(pstGwinContainCfg->u32GwinBaseAddr + stGwinReg.u16VEnd, stGwinSize.u16VEnd, 0x0fff,
                            pCmdqContainCfg);
}

void HalGopSetColorKey(DrvRgnCtxConfig_t *pstRgnCtxCfg, u8 bColorKeyEn, u8 u8ColorKeyR, u8 u8ColorKeyG, u8 u8ColorKeyB,
                       u8 bVYU)
{
    DrvRgnCtxGopContain_t *pstGopContainCfg = pstRgnCtxCfg->pstCtxContainCfg;
    void *                 pCmdqContainCfg  = &pstRgnCtxCfg->stCmdqContain;

    if (bVYU && pstGopContainCfg->enType != E_MHAL_RGN_GOP_TYPE_DISP_UI)
    {
        return;
    }
    if (bColorKeyEn)
    {
        HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase, bVYU ? 0x0020 : 0x0800, bVYU ? 0x0020 : 0x0800,
                                pCmdqContainCfg);
        HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + (bVYU ? 0x4c : 0x48), (u8ColorKeyG << 8) | u8ColorKeyB,
                                0xffff, pCmdqContainCfg);
        HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + (bVYU ? 0x4e : 0x4a), u8ColorKeyR, 0xffff,
                                pCmdqContainCfg);
    }
    else
    {
        HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase, 0x0000, bVYU ? 0x0020 : 0x0800, pCmdqContainCfg);
    }
}

void HalGopSetEnableGwin(DrvRgnCtxConfig_t *pstRgnCtxCfg, u8 u8GwinId, u8 bEn)
{
    DrvRgnCtxGopContain_t *    pstGopContainCfg  = pstRgnCtxCfg->pstCtxContainCfg;
    DrvRgnCtxGopGwinContain_t *pstGwinContainCfg = &pstGopContainCfg->pstGwinContain[u8GwinId];
    void *                     pCmdqContainCfg   = &pstRgnCtxCfg->stCmdqContain;

    HalRgnUtilWrite2ByteMsk(pstGwinContainCfg->u32GwinBaseAddr, bEn ? 0x0001 : 0x0000, 0x0001, pCmdqContainCfg);
}

void HalGopSetGwinSrcFmt(DrvRgnCtxConfig_t *pstRgnCtxCfg, u8 u8GwinId, MhalRgnGopPixelFormat_e enFmt)
{
    DrvRgnCtxGopContain_t *    pstGopContainCfg  = pstRgnCtxCfg->pstCtxContainCfg;
    DrvRgnCtxGopGwinContain_t *pstGwinContainCfg = &pstGopContainCfg->pstGwinContain[u8GwinId];
    void *                     pCmdqContainCfg   = &pstRgnCtxCfg->stCmdqContain;
    u16                        u16ValSrcFmt;

    u16ValSrcFmt = HalGopTransPixenFmtToRealVal(pstGopContainCfg->enType, enFmt);
    HalRgnUtilWrite2ByteMsk(pstGwinContainCfg->u32GwinBaseAddr, u16ValSrcFmt << 4, 0x00f0, pCmdqContainCfg);
}

void HalGopSetArgb1555Alpha(DrvRgnCtxConfig_t *pstRgnCtxCfg, u8 u8GwinId, MhalRgnGopGwinArgb1555AlpahType_e eAlphaType,
                            u8 u8AlphaVal)
{
    DrvRgnCtxGopContain_t *    pstGopContainCfg  = pstRgnCtxCfg->pstCtxContainCfg;
    DrvRgnCtxGopGwinContain_t *pstGwinContainCfg;
    void *                     pCmdqContainCfg   = &pstRgnCtxCfg->stCmdqContain;

    if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_UI)
    {
        return;
    }
    pstGwinContainCfg = &pstGopContainCfg->pstGwinContain[u8GwinId];
    if (eAlphaType == E_MHAL_GOP_GWIN_ARGB1555_ALPHA0)
    {
        HalRgnUtilWrite2ByteMsk(pstGwinContainCfg->u32GwinBaseAddr + 0x10, u8AlphaVal, 0x00ff, pCmdqContainCfg);
    }
    else if (eAlphaType == E_MHAL_GOP_GWIN_ARGB1555_ALPHA1)
    {
        HalRgnUtilWrite2ByteMsk(pstGwinContainCfg->u32GwinBaseAddr + 0x12, u8AlphaVal, 0x00ff, pCmdqContainCfg);
    }
}

void HalGopSetAlphaBlending(DrvRgnCtxConfig_t *pstRgnCtxCfg, u8 u8GwinId, MhalRgnGopGwinAlphaType_e eAlphType,
                            u8 u8ConAlphVal)
{
    DrvRgnCtxGopContain_t *    pstGopContainCfg  = pstRgnCtxCfg->pstCtxContainCfg;
    DrvRgnCtxGopGwinContain_t *pstGwinContainCfg = &pstGopContainCfg->pstGwinContain[u8GwinId];
    void *                     pCmdqContainCfg   = &pstRgnCtxCfg->stCmdqContain;
    MS_U16                     u16ATypeCon, u16ATypePix, u16ATypeMsk, u16AValReg;

    if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_UI)
    {
        u16ATypeCon = 0x0000;
        u16ATypePix = 0x4000;
        u16ATypeMsk = 0x4000;
        u16AValReg  = 0x14;
    }
    else
    {
        u16ATypeCon = 0x0000;
        u16ATypePix = 0x0002;
        u16ATypeMsk = 0x0002;
        u16AValReg  = 0x10;
    }
    HalRgnUtilWrite2ByteMsk(pstGwinContainCfg->u32GwinBaseAddr,
                            eAlphType == E_MHAL_GOP_GWIN_ALPHA_CONSTANT ? u16ATypeCon : u16ATypePix, u16ATypeMsk,
                            pCmdqContainCfg);
    HalRgnUtilWrite2ByteMsk(pstGwinContainCfg->u32GwinBaseAddr + u16AValReg, u8ConAlphVal, 0x00ff, pCmdqContainCfg);
}

void HalGopSetStretchWindowSize(DrvRgnCtxConfig_t *pstRgnCtxCfg, MhalRgnWindowConfig_t *pstSrcWinCfg,
                                MhalRgnWindowConfig_t *pstDstWinCfg)
{
    DrvRgnCtxGopContain_t *pstGopContainCfg = pstRgnCtxCfg->pstCtxContainCfg;
    void *                 pCmdqContainCfg  = &pstRgnCtxCfg->stCmdqContain;
    u32                    u32RatioFloor    = 0;
    u32                    u32Init          = 0;
    u16                    u16Width         = pstSrcWinCfg->u16Width;
    u16                    u16Height        = pstSrcWinCfg->u16Height;

    HalGopGetStretchWidthHeight(pstGopContainCfg, &u16Width, &u16Height);
    HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + 0x60, u16Width, 0xffff, pCmdqContainCfg);
    HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + 0x62, u16Height, 0xffff, pCmdqContainCfg);
    HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + 0x64, pstSrcWinCfg->u16X, 0xffff, pCmdqContainCfg);
    HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + 0x68, pstSrcWinCfg->u16Y, 0xffff, pCmdqContainCfg);
    if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_UI)
    {
        if (pstSrcWinCfg->u16Width <= pstDstWinCfg->u16Width && pstSrcWinCfg->u16Height <= pstDstWinCfg->u16Height)
        {
            HalGopCalStrWinRatio(&u32RatioFloor, &u32Init, pstSrcWinCfg->u16Width, pstDstWinCfg->u16Width);
            HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + 0x6a, u32RatioFloor & 0x1fff, 0xffff,
                                    pCmdqContainCfg);
            HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + 0x70, u32Init & 0x1fff, 0xffff, pCmdqContainCfg);
            HalGopCalStrWinRatio(&u32RatioFloor, &u32Init, pstSrcWinCfg->u16Height, pstDstWinCfg->u16Height);
            HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + 0x6c, u32RatioFloor & 0x1fff, 0xffff,
                                    pCmdqContainCfg);
            HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + 0x72, u32Init & 0x1fff, 0xffff, pCmdqContainCfg);
            HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + 0x74, 0x0000, 0xffff, pCmdqContainCfg);
        }
    }
}

void HalGopSetGwinSize(DrvRgnCtxConfig_t *pstRgnCtxCfg, u8 u8GwinId, MhalRgnWindowConfig_t *pstGwinCfg,
                       MhalRgnGopPixelFormat_e enPixelFmt)
{
    DrvRgnCtxGopContain_t *    pstGopContainCfg  = pstRgnCtxCfg->pstCtxContainCfg;
    DrvRgnCtxGopGwinContain_t *pstGwinContainCfg = &pstGopContainCfg->pstGwinContain[u8GwinId];
    void *                     pCmdqContainCfg   = &pstRgnCtxCfg->stCmdqContain;
    HalGopGwinSizeReg_t        stGwinSize, stGwinReg;

    HalGopGetGwinSize(pstGopContainCfg, pstGwinCfg, enPixelFmt, &stGwinSize, &stGwinReg);
    HalRgnUtilWrite2ByteMsk(pstGwinContainCfg->u32GwinBaseAddr + stGwinReg.u16HStart, stGwinSize.u16HStart, 0x1fff,
                            pCmdqContainCfg);
    HalRgnUtilWrite2ByteMsk(pstGwinContainCfg->u32GwinBaseAddr + stGwinReg.u16HEnd, stGwinSize.u16HEnd, 0x1fff,
                            pCmdqContainCfg);
    HalRgnUtilWrite2ByteMsk(pstGwinContainCfg->u32GwinBaseAddr + stGwinReg.u16VStart, stGwinSize.u16VStart, 0x1fff,
                            pCmdqContainCfg);
    HalRgnUtilWrite2ByteMsk(pstGwinContainCfg->u32GwinBaseAddr + stGwinReg.u16VEnd, stGwinSize.u16VEnd, 0x1fff,
                            pCmdqContainCfg);
}

void HalGopSetGwinMemPitch(DrvRgnCtxConfig_t *pstRgnCtxCfg, u8 u8GwinId, u32 u32MemPitch)
{
    DrvRgnCtxGopContain_t *    pstGopContainCfg  = pstRgnCtxCfg->pstCtxContainCfg;
    DrvRgnCtxGopGwinContain_t *pstGwinContainCfg = &pstGopContainCfg->pstGwinContain[u8GwinId];
    void *                     pCmdqContainCfg   = &pstRgnCtxCfg->stCmdqContain;
    u16                        u16MiuBus, u16Reg;

    u16MiuBus = HalGopGetMiuAlign(pstGopContainCfg);
    u16Reg    = pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_UI ? 0x12 : 0x0e;
    HalRgnUtilWrite2ByteMsk(pstGwinContainCfg->u32GwinBaseAddr + u16Reg, u32MemPitch >> u16MiuBus, 0x07ff,
                            pCmdqContainCfg);
}

void HalGopUpdateBase(DrvRgnCtxConfig_t *pstRgnCtxCfg, u8 u8GwinId, u64 u64BaseAddr)
{
    DrvRgnCtxGopContain_t *    pstGopContainCfg  = pstRgnCtxCfg->pstCtxContainCfg;
    DrvRgnCtxGopGwinContain_t *pstGwinContainCfg = &pstGopContainCfg->pstGwinContain[u8GwinId];
    void *                     pCmdqContainCfg   = &pstRgnCtxCfg->stCmdqContain;
    u16                        u16MiuBus;
    u32                        u32TempVal;

    u16MiuBus  = HalGopGetMiuAlign(pstGopContainCfg);
    u32TempVal = u64BaseAddr >> u16MiuBus;
    HalRgnUtilWrite2ByteMsk(pstGwinContainCfg->u32GwinBaseAddr + 0x02, u32TempVal & 0xffff, 0xffff, pCmdqContainCfg);
    HalRgnUtilWrite2ByteMsk(pstGwinContainCfg->u32GwinBaseAddr + 0x04, u32TempVal >> 16, 0xffff, pCmdqContainCfg);
}

void HalGopUpdateBaseXoffset(DrvRgnCtxConfig_t *pstRgnCtxCfg, u8 u8GwinId, u16 u16Xoffset)
{
    DrvRgnCtxGopContain_t *    pstGopContainCfg  = pstRgnCtxCfg->pstCtxContainCfg;
    DrvRgnCtxGopGwinContain_t *pstGwinContainCfg = &pstGopContainCfg->pstGwinContain[u8GwinId];
    void *                     pCmdqContainCfg   = &pstRgnCtxCfg->stCmdqContain;

    if (pstGopContainCfg->enType != E_MHAL_RGN_GOP_TYPE_DISP_UI)
    {
        HalRgnUtilWrite2ByteMsk(pstGwinContainCfg->u32GwinBaseAddr + 0x10, u16Xoffset << 8, 0x3f00, pCmdqContainCfg);
    }
}

void HalGopGetClkIdx(DrvRgnCtxConfig_t *pstRgnCtxCfg, u32 *pu32ClkIdx)
{
    DrvRgnCtxGopContain_t *pstGopContainCfg = pstRgnCtxCfg->pstCtxContainCfg;

    if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_UI || pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_CUR_0
        || pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_CUR_1)
    {
        *pu32ClkIdx = 3;
    }
    else if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_SCL)
    {
        *pu32ClkIdx = 1;
    }
    else
    {
        *pu32ClkIdx = 0;
    }
}

u8 HalGopSetClkEnable(DrvRgnCtxConfig_t *pstRgnCtxCfg)
{
    DrvRgnCtxGopContain_t *pstGopContainCfg = pstRgnCtxCfg->pstCtxContainCfg;
    u16                    u16Clk;
    u32                    u32ClkReg = 0;
    u8                     bSetReg   = 0;
    u8                     bRet      = 0;

    if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_SCL)
    {
        u32ClkReg = GOP_CLK_REG;
        bSetReg   = 1;
    }
    if (bSetReg)
    {
        u16Clk = HalRgnUtilRead2Byte(u32ClkReg);
        if (u16Clk & 0x0001)
        {
            HalRgnUtilWrite2ByteMsk(u32ClkReg, 0x0000, 0x0001, NULL);
            bRet = 1;
        }
    }
    return bRet;
}

u8 HalGopSetClkDisable(DrvRgnCtxConfig_t *pstRgnCtxCfg, u8 bEn)
{
    DrvRgnCtxGopContain_t *pstGopContainCfg = pstRgnCtxCfg->pstCtxContainCfg;
    u32                    u32ClkReg        = 0;
    u16                    u16Clk;
    u8                     bSetReg = 0;

    if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_SCL)
    {
        u32ClkReg = GOP_CLK_REG;
        bSetReg   = 1;
    }
    if (bSetReg && bEn == 1)
    {
        u16Clk = HalRgnUtilRead2Byte(u32ClkReg);
    }
    return bEn;
}

void HalGopSetPaletteTbl(DrvRgnCtxConfig_t *pstRgnCtxCfg, MhalRgnGopPaletteTblConfig_t *pstPaletteTblCfg)
{
    DrvRgnCtxGopContain_t *   pstGopContainCfg = pstRgnCtxCfg->pstCtxContainCfg;
    MhalRgnGopPaletteEntry_t *ptPaletteEntry;
    void *                    pCmdqContainCfg = &pstRgnCtxCfg->stCmdqContain;
    u32                       i;

    if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_UI || pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_CUR_0
        || pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_CUR_1)
    {
        HalRgnUtilWrite2ByteMskDirect(pstGopContainCfg->u32GopRegBase + 0xfe, 0x0200, 0x0200);
        for (i = 0; i < pstPaletteTblCfg->u32EntryNum; i++)
        {
            ptPaletteEntry = pstPaletteTblCfg->ptEntry;
            HalRgnUtilWrite2ByteMskDirect(pstGopContainCfg->u32GopRegBase + 0x06,
                                          (ptPaletteEntry[i].u8G << 8) | ptPaletteEntry[i].u8B, 0xffff);
            HalRgnUtilWrite2ByteMskDirect(pstGopContainCfg->u32GopRegBase + 0x08,
                                          (ptPaletteEntry[i].u8A << 8) | ptPaletteEntry[i].u8R, 0xffff);
            HalRgnUtilWrite2ByteMskDirect(pstGopContainCfg->u32GopRegBase + 0x0a, i | GOP_PALETTE_WR_EN, 0x31ff);
            HalRgnUtilWrite2ByteMskDirect(pstGopContainCfg->u32GopRegBase + 0x0a, 0x0000, GOP_PALETTE_WR_EN);
        }
        HalRgnUtilWrite2ByteMskDirect(pstGopContainCfg->u32GopRegBase + 0xfe, 0x0000, 0x0200);
    }
    else
    {
        HalRgnUtilWrite2ByteMskDirect(pstGopContainCfg->u32GopRegBase + 0xfe, 0x0200, 0x0200);
        for (i = 0; i < pstPaletteTblCfg->u32EntryNum; i++)
        {
            ptPaletteEntry = pstPaletteTblCfg->ptEntry;
            HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + 0x06,
                                    (ptPaletteEntry[i].u8G << 8) | ptPaletteEntry[i].u8B, 0xffff, pCmdqContainCfg);
            HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + 0x08,
                                    (ptPaletteEntry[i].u8A << 8) | ptPaletteEntry[i].u8R, 0xffff, pCmdqContainCfg);
            HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + 0x0a, i | GOP_PALETTE_WR_EN, 0x31ff,
                                    pCmdqContainCfg);
            HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + 0x0a, 0x0000, GOP_PALETTE_WR_EN, pCmdqContainCfg);
        }
        HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + 0xfe, 0x0000, 0x0200, pCmdqContainCfg);
    }
}

void HalGopSetEncVsTrig(DrvRgnCtxConfig_t *pstRgnCtxCfg)
{
    DrvRgnCtxGopContain_t *pstGopContainCfg = pstRgnCtxCfg->pstCtxContainCfg;
    void *                 pCmdqContainCfg  = &pstRgnCtxCfg->stCmdqContain;

    if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_VENC || pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_JPE)
    {
        HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + 0x90, 0x0001, 0x0001, pCmdqContainCfg);
    }
}

void HalGopSetEncMode(DrvRgnCtxConfig_t *pstRgnCtxCfg, MhalRgnGopEncMode_e enEncMode)
{
    DrvRgnCtxGopContain_t *pstGopContainCfg = pstRgnCtxCfg->pstCtxContainCfg;
    void *                 pCmdqContainCfg  = &pstRgnCtxCfg->stCmdqContain;
    u16                    u16Val           = 0;

    if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_VENC || pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_JPE)
    {
        if (enEncMode == E_MHAL_GOP_ENC_MD_VENC_H265_MODE0)
        {
            u16Val = 0x0000;
        }
        else if (enEncMode == E_MHAL_GOP_ENC_MD_VENC_H265_MODE1)
        {
            u16Val = 0x0004;
        }
        else if (enEncMode == E_MHAL_GOP_ENC_MD_VENC_H264 || enEncMode == E_MHAL_GOP_ENC_MD_JPE_420)
        {
            u16Val = 0x0008;
        }
        else if (enEncMode == E_MHAL_GOP_ENC_MD_JPE_422)
        {
            u16Val = 0x000c;
        }
        HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + 0x90, u16Val, 0x000c, pCmdqContainCfg);
    }
}

void HalGopSetSwReset(DrvRgnCtxConfig_t *pstRgnCtxCfg, u8 bEn)
{
    DrvRgnCtxGopContain_t *pstGopContainCfg = pstRgnCtxCfg->pstCtxContainCfg;
    void *                 pCmdqContainCfg  = &pstRgnCtxCfg->stCmdqContain;

    HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase, bEn ? 0x0001 : 0x0000, 0x0001, pCmdqContainCfg);
}

void HalGopSetForceNonGate(DrvRgnCtxConfig_t *pstRgnCtxCfg)
{
    DrvRgnCtxGopContain_t *pstGopContainCfg = pstRgnCtxCfg->pstCtxContainCfg;

    if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_SCL)
    {
        HalRgnUtilWrite2ByteMskDirect(pstGopContainCfg->u32GopRegBase + 0x46, 0x0000, 0x0100);
    }
    else if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_CUR_0)
    {
        HalRgnUtilWrite2ByteMskDirect(pstGopContainCfg->u32GopRegBase + 0x46, 0x0100, 0x0100);
    }
}

void HalGopSetResetForceNonGate(DrvRgnCtxConfig_t *pstRgnCtxCfg)
{
    DrvRgnCtxGopContain_t *pstGopContainCfg = pstRgnCtxCfg->pstCtxContainCfg;
    void *                 pCmdqContainCfg  = &pstRgnCtxCfg->stCmdqContain;

    if (pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_SCL || pstGopContainCfg->enType == E_MHAL_RGN_GOP_TYPE_DISP_CUR_0)
    {
        HalRgnUtilWrite2ByteMsk(pstGopContainCfg->u32GopRegBase + 0x46, 0x0000, 0x0100, pCmdqContainCfg);
    }
}
