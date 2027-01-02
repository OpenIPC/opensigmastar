#include <linux/atomic.h>
#include <linux/interrupt.h>
#include <linux/kernel.h>
#include <linux/sched.h>
#include <linux/string.h>
#include <linux/wait.h>
#include <linux/workqueue.h>

#include "mi_common_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal.h"
#include "mi_print.h"
#include "mi_sys_debug.h"
#include "mhal_disp_datatype.h"
#include "mhal_disp.h"
#include "mhal_rgn_datatype.h"
#include "mhal_rgn.h"
#include "mdrv_graphic_type.h"
#include "mdrv_graphic_adapter.h"

#define GFLIP_ERR(fmt, args...)             \
    do                                      \
    {                                       \
        printk("\033[1;36m");               \
        printk(fmt, ##args);                \
        printk("\033[0m");                  \
    } while (0)

#define FB_GOP_MAX 2

/* Wider pictures leave the scaler two pixels at a time: the GOP sees half the width. */
#define FB_GOP_WIDTH_MAX 1920

typedef void (*GOPTimingSyncHandler)(struct work_struct *);

struct GopOPTimingsSyncWork_s
{
    struct work_struct work;
    GOPTimingSyncHandler handler;
    MS_U8 gop;
    MS_BOOL due;
    DRV_FB_StretchWinInfo_t *pstStrechWin;
    MS_U16 u16Blank;
};

typedef struct GopOPTimingsSyncWork_s GopOPTimingWork_t;

static MHAL_RGN_GopWindowConfig_t srcWincfg[FB_GOP_MAX];
static MHAL_RGN_GopWindowConfig_t dstWincfg[FB_GOP_MAX];
static MS_BOOL _gbHalConfigColor[FB_GOP_MAX][E_MHAL_RGN_PIXEL_FORMAT_MAX];
static MS_BOOL gSupportSetAlpha_argb1555[FB_GOP_MAX] = {TRUE, FALSE};
static MS_BOOL gSupportScaleUp[FB_GOP_MAX] = {FALSE, TRUE};
static GopOPTimingWork_t stGopOPTimingWork[FB_GOP_MAX];

DECLARE_WAIT_QUEUE_HEAD(wq_vsync);

static atomic_t vsync = ATOMIC_INIT(0);
static MS_U32 gu32DispVsyncIrq;
static MS_BOOL gbDispVsyncIsr;

static inline void _hal_config_color(MHAL_RGN_GopType_e eGopId, MHAL_RGN_GopGwinId_e u8win, MHAL_RGN_GopPixelFormat_e eFormat)
{
    if (eGopId >= FB_GOP_MAX || _gbHalConfigColor[eGopId][eFormat])
        return;
    switch (eFormat)
    {
        case E_MHAL_RGN_PIXEL_FORMAT_ARGB1555:
            MHAL_RGN_GopSetAlphaZeroOpaque(eGopId, FALSE, FALSE, eFormat);
            memset(_gbHalConfigColor[eGopId], 0, sizeof(_gbHalConfigColor[eGopId]));
            _gbHalConfigColor[eGopId][E_MHAL_RGN_PIXEL_FORMAT_ARGB1555] = TRUE;
            if (!gSupportSetAlpha_argb1555[eGopId])
            {
                sstar_FB_SetBlending(eGopId, u8win, FALSE, 0xFF);
                sstar_FB_SetBlending(eGopId, u8win, TRUE, 0xFF);
            }
            else
            {
                sstar_FB_SetAlpha0(eGopId, u8win, 0);
                sstar_FB_SetAlpha1(eGopId, u8win, 0xFF);
            }
            break;
        case E_MHAL_RGN_PIXEL_FORMAT_ARGB4444:
            MHAL_RGN_GopSetAlphaZeroOpaque(eGopId, FALSE, FALSE, eFormat);
            memset(_gbHalConfigColor[eGopId], 0, sizeof(_gbHalConfigColor[eGopId]));
            _gbHalConfigColor[eGopId][E_MHAL_RGN_PIXEL_FORMAT_ARGB4444] = TRUE;
            break;
        case E_MHAL_RGN_PIXEL_FORMAT_ARGB8888:
            MHAL_RGN_GopSetAlphaZeroOpaque(eGopId, FALSE, FALSE, eFormat);
            memset(_gbHalConfigColor[eGopId], 0, sizeof(_gbHalConfigColor[eGopId]));
            _gbHalConfigColor[eGopId][E_MHAL_RGN_PIXEL_FORMAT_ARGB8888] = TRUE;
            break;
        case E_MHAL_RGN_PIXEL_FORMAT_RGB565:
            MHAL_RGN_GopSetAlphaZeroOpaque(eGopId, FALSE, TRUE, eFormat);
            memset(_gbHalConfigColor[eGopId], 0, sizeof(_gbHalConfigColor[eGopId]));
            _gbHalConfigColor[eGopId][E_MHAL_RGN_PIXEL_FORMAT_RGB565] = TRUE;
            break;
        case E_MHAL_RGN_PIXEL_FORMAT_I2:
            MHAL_RGN_GopSetAlphaZeroOpaque(eGopId, FALSE, FALSE, eFormat);
            memset(_gbHalConfigColor[eGopId], 0, sizeof(_gbHalConfigColor[eGopId]));
            _gbHalConfigColor[eGopId][E_MHAL_RGN_PIXEL_FORMAT_I2] = TRUE;
            break;
        case E_MHAL_RGN_PIXEL_FORMAT_I4:
            MHAL_RGN_GopSetAlphaZeroOpaque(eGopId, FALSE, FALSE, eFormat);
            memset(_gbHalConfigColor[eGopId], 0, sizeof(_gbHalConfigColor[eGopId]));
            _gbHalConfigColor[eGopId][E_MHAL_RGN_PIXEL_FORMAT_I4] = TRUE;
            break;
        case E_MHAL_RGN_PIXEL_FORMAT_I8:
            MHAL_RGN_GopSetAlphaZeroOpaque(eGopId, FALSE, FALSE, eFormat);
            memset(_gbHalConfigColor[eGopId], 0, sizeof(_gbHalConfigColor[eGopId]));
            _gbHalConfigColor[eGopId][E_MHAL_RGN_PIXEL_FORMAT_I8] = TRUE;
            break;
        default:
            printk("Error format");
            break;
    }
}

/* GOP1 starts to read its line a delay before the picture, which the HAL takes
 * from the blanking. For 3840 and 2560 SigmaStar uses fixed line lengths.
 */
static void _fb_set_video_timing(MS_U8 u8GOP, const MHAL_DISP_DisplayInfo_t *pstInfo)
{
    MHAL_RGN_GopVideoTimingInfoConfig_t stTiming;

    memset(&stTiming, 0, sizeof(stTiming));
    stTiming.u16Htotal = pstInfo->u16Htotal;
    stTiming.u16Vtotal = pstInfo->u16Vtotal;
    stTiming.u16HdeStart = pstInfo->u16HdeStart;
    stTiming.u16VdeStart = pstInfo->u16VdeStart;
    stTiming.u16Width = pstInfo->u16Width;
    stTiming.u16Height = pstInfo->u16Height;
    stTiming.bInterlaceMode = pstInfo->bInterlaceMode;
    stTiming.bYuvOutput = pstInfo->bYuvOutput;
    if (stTiming.u16Width == 3840)
        stTiming.u16Htotal = 4121;
    else if (stTiming.u16Width == 2560)
        stTiming.u16Htotal = 2931;
    MHAL_RGN_GopSetVideoTimingInfo(u8GOP, &stTiming);
}

static void _fb_update_video_timing(MS_U8 u8GOP)
{
    void *pDevCtx = NULL;
    MHAL_DISP_DisplayInfo_t stDisplayInfo;

    MHAL_DISP_DeviceGetInstance(0, &pDevCtx);
    if (pDevCtx && MHAL_DISP_DeviceGetDisplayInfo(pDevCtx, &stDisplayInfo) == TRUE && stDisplayInfo.u16Width)
        _fb_set_video_timing(u8GOP, &stDisplayInfo);
}

/* The display's vsync line is shared with mi_disp, which reads and clears the
 * interrupt's status: this handler only counts.
 */
static irqreturn_t _sstar_FB_VsyncISR(int eIntNum, void *dispCtx)
{
    void *pDevCtx = NULL;
    MHAL_DISP_DisplayInfo_t stDisplayInfo;
    MS_U16 u16Width;
    MS_U16 u16Blank;
    int i;

    MHAL_DISP_DeviceGetInstance(0, &pDevCtx);
    if (pDevCtx)
    {
        atomic_inc(&vsync);
        wake_up(&wq_vsync);
        MHAL_DISP_DeviceGetDisplayInfo(pDevCtx, &stDisplayInfo);
        u16Width = stDisplayInfo.u16Width;
        u16Blank = stDisplayInfo.u16Htotal - u16Width;
        if (u16Width > FB_GOP_WIDTH_MAX)
            u16Width >>= 1;
        for (i = 0; i < FB_GOP_MAX; i++)
        {
            if (stGopOPTimingWork[i].due)
            {
                if (stGopOPTimingWork[i].pstStrechWin->u16DstHeight != stDisplayInfo.u16Height || stGopOPTimingWork[i].pstStrechWin->u16DstWidth != u16Width || stGopOPTimingWork[i].u16Blank != u16Blank)
                {
                    stGopOPTimingWork[i].u16Blank = u16Blank;
                    stGopOPTimingWork[i].pstStrechWin->u16DstHeight = stDisplayInfo.u16Height;
                    stGopOPTimingWork[i].pstStrechWin->u16DstWidth = u16Width;
                    schedule_work(&stGopOPTimingWork[i].work);
                }
            }
        }
    }
    return IRQ_HANDLED;
}

static inline MHAL_RGN_GopPixelFormat_e convertToGopColorType(DRV_FB_GOP_ColorFmt_e clrType)
{
    switch (clrType)
    {
        case E_DRV_FB_GOP_COLOR_ARGB1555:
            return E_MHAL_RGN_PIXEL_FORMAT_ARGB1555;
        case E_DRV_FB_GOP_COLOR_ARGB4444:
            return E_MHAL_RGN_PIXEL_FORMAT_ARGB4444;
        case E_DRV_FB_GOP_COLOR_I8:
            return E_MHAL_RGN_PIXEL_FORMAT_I8;
        case E_DRV_FB_GOP_COLOR_RGB565:
            return E_MHAL_RGN_PIXEL_FORMAT_RGB565;
        case E_DRV_FB_GOP_COLOR_ARGB8888:
            return E_MHAL_RGN_PIXEL_FORMAT_ARGB8888;
        default:
            return E_MHAL_RGN_PIXEL_FORMAT_MAX;
    }
}

static MS_S32 _MiSysAlloc(MS_U8 *pu8Name, MS_U32 u32Size, unsigned long long *phyAddr)
{
    MS_S32 s32Ret;

    MI_SYS_BUG_ON(234, NULL == phyAddr);
    if (!pu8Name)
        s32Ret = mi_sys_MMA_Alloc(NULL, (MS_U8 *)"disp-mhal", u32Size, phyAddr);
    else
        s32Ret = mi_sys_MMA_Alloc(NULL, pu8Name, u32Size, phyAddr);
    return s32Ret;
}

static MS_S32 _MiSysFree(unsigned long long phyAddr)
{
    return mi_sys_MMA_Free(phyAddr);
}

void sstar_FB_InitContext(void)
{
    void *pDevCtx = NULL;
    MHAL_DISP_AllocPhyMem_t stDispHalAlloc;

    MHAL_RGN_GopInit();
    memset(_gbHalConfigColor, 0, sizeof(_gbHalConfigColor));
    memset(srcWincfg, 0, sizeof(srcWincfg));
    memset(dstWincfg, 0, sizeof(dstWincfg));
    MHAL_DISP_DeviceGetInstance(0, &pDevCtx);
    if (!pDevCtx)
    {
        stDispHalAlloc.alloc = _MiSysAlloc;
        stDispHalAlloc.free = _MiSysFree;
        if (MHAL_DISP_DeviceCreateInstance(&stDispHalAlloc, 0, &pDevCtx) != TRUE)
        {
            GFLIP_ERR("[%s][%d] create disp instance fail\n", __FUNCTION__, 268);
            return;
        }
        if (MHAL_DISP_GetDevIrq(pDevCtx, &gu32DispVsyncIrq) != TRUE)
            GFLIP_ERR("[%s][%d] get disp Irq fail \n", __FUNCTION__, 274);
        MHAL_DISP_DeviceDestroyInstance(pDevCtx);
    }
    else
    {
        if (MHAL_DISP_GetDevIrq(pDevCtx, &gu32DispVsyncIrq) != TRUE)
            GFLIP_ERR("[%s][%d] get disp Irq fail \n", __FUNCTION__, 284);
    }
}

MS_BOOL sstar_FB_Init(MS_U32 u32GopIdx, MS_U16 timingWidth, MS_U16 timingHeight, MS_U16 hstart)
{
    _fb_update_video_timing(u32GopIdx);
    if (!gbDispVsyncIsr)
    {
        if (request_irq(gu32DispVsyncIrq, _sstar_FB_VsyncISR, IRQF_SHARED | IRQF_ONESHOT, "fbdev_dispVsync", &vsync))
        {
            GFLIP_ERR("[%s][%d] request_irq fail \n", __FUNCTION__, 329);
            return TRUE;
        }
    }
    gbDispVsyncIsr = TRUE;
    return TRUE;
}

MS_BOOL sstar_FB_DeInit(void)
{
    int i;

    if (gbDispVsyncIsr)
    {
        free_irq(gu32DispVsyncIrq, &vsync);
        gbDispVsyncIsr = FALSE;
        gu32DispVsyncIrq = 0;
    }
    for (i = 0; i < FB_GOP_MAX; i++)
    {
        if (stGopOPTimingWork[i].handler)
            cancel_work_sync(&stGopOPTimingWork[i].work);
    }
    return TRUE;
}

inline void sstar_FB_SetHMirror(MS_U8 u8GOP, MS_BOOL bEnable)
{
}

void sstar_FB_SetVMirror(MS_U8 u8GOP, MS_BOOL bEnable)
{
}

inline void sstar_FB_OutputColor_EX(MS_U8 u8GOP, DRV_FB_OutputColorSpace_e type)
{
}

void sstar_FB_MIUSel(MS_U8 u8GOP, DRV_FB_GOP_MiuSel_e MiuSel)
{
}

void sstar_FB_SetDst(MS_U8 u8GOP, DRV_FB_GOP_DstType_e eDsttype, MS_BOOL bOnlyCheck)
{
}

void sstar_FB_EnableTransClr_EX(MS_U8 u8GOP, DRV_FB_GOP_TransClrFmt_e eFmt, MS_BOOL bEnable)
{
    MHAL_RGN_GopSetColorkey(u8GOP, bEnable, 0, 0, 0);
}

void sstar_FB_SetBlending(MS_U8 u8GOP, MS_U8 u8win, MS_BOOL bEnable, MS_U8 u8coef)
{
    MHAL_RGN_GopGwinAlphaType_e aType;
    MS_U8 u8constAlpha = u8coef;

    if (bEnable)
        aType = E_MHAL_GOP_GWIN_ALPHA_PIXEL;
    else
    {
        aType = E_MHAL_GOP_GWIN_ALPHA_CONSTANT;
        if (_gbHalConfigColor[u8GOP][E_MHAL_RGN_PIXEL_FORMAT_ARGB1555] && !gSupportSetAlpha_argb1555[u8GOP])
            u8constAlpha = 0xFF - u8coef;
    }
    GFLIP_ERR("%s %d u8GOP=%d,u8win=%d aType=%d u8constAlpha=%d\n", __FUNCTION__, 404, u8GOP, u8win, aType, u8constAlpha);
    MHAL_RGN_GopSetAlphaType(u8GOP, u8win, aType, u8constAlpha);
}

void sstar_FB_SetGwinInfo(MS_U8 u8GOP, MS_U8 u8win, DRV_FB_GwinInfo_t WinInfo)
{
    MHAL_RGN_GopPixelFormat_e eFormat = convertToGopColorType(WinInfo.clrType);
    MS_U8 u8Align = MHAL_RGN_GetChipCapability(E_MHAL_RGN_CHIP_OSD_XPOS_ALIGNMENT, eFormat);
    MS_U32 u32X = (MS_U32)WinInfo.u16HStart / u8Align * u8Align;
    MS_U32 u32Y = WinInfo.u16VStart;
    MS_U32 u32Width = WinInfo.u16HEnd - WinInfo.u16HStart;
    MS_U32 u32Height = WinInfo.u16VEnd - WinInfo.u16VStart;

    if (u32X % u8Align)
    {
        GFLIP_ERR("Error! Xpos need %d pixel alignment!!!\n", u8Align);
        return;
    }
    _hal_config_color(u8GOP, u8win, eFormat);
    MHAL_RGN_GopGwinSetPixelFormat(u8GOP, u8win, eFormat);
    MHAL_RGN_GopGwinSetWindow(u8GOP, u8win, u32Width, u32Height, WinInfo.u16Pitch, u32X, u32Y);
    MHAL_RGN_GopGwinSetBuffer(u8GOP, u8win, WinInfo.u32Addr);
}

void sstar_FB_SetStretchWin(MS_U8 u8GOP, MS_U16 u16x, MS_U16 u16y, MS_U16 u16width, MS_U16 u16height)
{
    srcWincfg[u8GOP].u32Width = u16width;
    srcWincfg[u8GOP].u32Height = u16height;
    srcWincfg[u8GOP].u32X = u16x;
    srcWincfg[u8GOP].u32Y = u16y;
    _fb_update_video_timing(u8GOP);
}

void sstar_FB_SetHScale(MS_U8 u8GOP, MS_BOOL bEnable, MS_U16 u16src, MS_U16 u16dst)
{
    dstWincfg[u8GOP].u32X = srcWincfg[u8GOP].u32X;
    dstWincfg[u8GOP].u32Y = srcWincfg[u8GOP].u32Y;
    srcWincfg[u8GOP].u32Width = u16src;
    dstWincfg[u8GOP].u32Width = u16dst;
}

void sstar_FB_SetVScale(MS_U8 u8GOP, MS_BOOL bEnable, MS_U16 u16src, MS_U16 u16dst)
{
    dstWincfg[u8GOP].u32X = srcWincfg[u8GOP].u32X;
    dstWincfg[u8GOP].u32Y = srcWincfg[u8GOP].u32Y;
    srcWincfg[u8GOP].u32Height = u16src;
    dstWincfg[u8GOP].u32Height = u16dst;
    MHAL_RGN_GopSetBaseWindow(u8GOP, &srcWincfg[u8GOP], &dstWincfg[u8GOP]);
}

void sstar_FB_EnableGwin(MS_U8 u8GOP, MS_U8 u8win, MS_BOOL bEnable)
{
    if (bEnable)
        MHAL_RGN_GopGwinEnable(u8GOP, u8win);
    else
        MHAL_RGN_GopGwinDisable(u8GOP, u8win);
}

inline void sstar_FB_BeginTransaction(MS_U8 u8Gop)
{
}

void sstar_FB_EndTransaction(MS_U8 u8Gop)
{
    void *pDevCtx;
    MS_U32 _vsync;

    MHAL_DISP_DeviceGetInstance(0, &pDevCtx);
    if (!pDevCtx)
        return;
    _vsync = atomic_read(&vsync);
    wait_event_killable(wq_vsync, atomic_read(&vsync) > _vsync);
}

void sstar_FB_WaitForVsync(void)
{
    void *pDevCtx;
    MS_U32 _vsync;

    MHAL_DISP_DeviceGetInstance(0, &pDevCtx);
    if (pDevCtx)
    {
        _vsync = atomic_read(&vsync);
        wait_event_killable(wq_vsync, atomic_read(&vsync) > _vsync);
    }
}

void sstar_FB_GOP_SetForceWrite(MS_BOOL bEnable)
{
}

MS_U16 sstar_FB_GetBpp(DRV_FB_GOP_ColorFmt_e eColorFmt)
{
    MS_U16 u16bpp;

    switch (eColorFmt)
    {
        case E_DRV_FB_GOP_COLOR_RGB555_BLINK:
        case E_DRV_FB_GOP_COLOR_RGB565:
        case E_DRV_FB_GOP_COLOR_ARGB4444:
        case E_DRV_FB_GOP_COLOR_2266:
        case E_DRV_FB_GOP_COLOR_ARGB1555:
        case E_DRV_FB_GOP_COLOR_RGB555YUV422:
        case E_DRV_FB_GOP_COLOR_YUV422:
        case E_DRV_FB_GOP_COLOR_RGBA5551:
        case E_DRV_FB_GOP_COLOR_RGBA4444:
            u16bpp = 2;
            break;
        case E_DRV_FB_GOP_COLOR_ARGB8888:
        case E_DRV_FB_GOP_COLOR_ABGR8888:
            u16bpp = 4;
            break;
        case E_DRV_FB_GOP_COLOR_I8:
            u16bpp = 1;
            break;
        default:
            u16bpp = 0xFFFF;
            break;
    }
    return u16bpp;
}

void sstar_FB_SetTransClr_8888(MS_U8 u8Gop, MS_U32 clr, MS_U32 mask)
{
    MS_U8 u8R = (clr & 0xFF0000) >> 16;
    MS_U8 u8G = (clr & 0xFF00) >> 8;
    MS_U8 u8B = clr & 0xFF;

    MHAL_RGN_GopSetColorkey(u8Gop, TRUE, u8R, u8G, u8B);
}

void sstar_FB_SetPalette(MS_U8 u8Gop, MS_U8 u8Alpha, MS_U8 u8Red, MS_U8 u8Green, MS_U8 u8Blue, MS_U8 u8Idx)
{
    MHAL_RGN_GopSetPalette(u8Gop, u8Alpha, u8Red, u8Green, u8Blue, u8Idx);
}

/* ARGB1555: opaque are the pixels whose alpha bit is 0 */
void sstar_FB_SetAlphaOpaque(MS_U8 u8Gop, MS_BOOL bEnable)
{
    MHAL_RGN_GopSetAlphaZeroOpaque(u8Gop, bEnable, FALSE, E_MHAL_RGN_PIXEL_FORMAT_ARGB1555);
}

MS_BOOL sstar_FB_IsSupportMultiAlpha(MS_U8 u8Gop)
{
    return FALSE;
}

void sstar_FB_EnableMultiAlpha(MS_U8 u8Gop, MS_BOOL bEnable)
{
}

void sstar_FB_SetAlpha0(MS_U8 u8GopId, MS_U8 u8GwinId, MS_U8 u8Alpha0)
{
    if (gSupportSetAlpha_argb1555[u8GopId])
        MHAL_RGN_GopSetArgb1555AlphaVal(u8GopId, u8GwinId, E_MHAL_GOP_GWIN_ARGB1555_DEFINE_ALPHA0, u8Alpha0);
}

void sstar_FB_SetAlpha1(MS_U8 u8GopId, MS_U8 u8GwinId, MS_U8 u8Alpha1)
{
    if (gSupportSetAlpha_argb1555[u8GopId])
        MHAL_RGN_GopSetArgb1555AlphaVal(u8GopId, u8GwinId, E_MHAL_GOP_GWIN_ARGB1555_DEFINE_ALPHA1, u8Alpha1);
}

void sstar_FB_SetNewAlphaMode(MS_U8 u8Gop, MS_U8 u8win, MS_BOOL bEnable)
{
}

int sstar_FB_getCurOPTiming(int *ret_width, int *ret_height, int *ret_hstart)
{
    void *pDevCtx;
    MHAL_DISP_DisplayInfo_t stDisplayInfo;

    MHAL_DISP_DeviceGetInstance(0, &pDevCtx);
    if (pDevCtx)
    {
        MHAL_DISP_DeviceGetDisplayInfo(pDevCtx, &stDisplayInfo);
        if (ret_width)
            *ret_width = stDisplayInfo.u16Width;
        if (ret_height)
            *ret_height = stDisplayInfo.u16Height;
    }
    return 0;
}

void sstar_FB_setHstart(MS_U8 u8GOP, MS_U16 u16PanelHStr)
{
}

MS_BOOL sstar_FB_CreateFBInfo(MS_U8 gopId, MS_U8 gwinId, MS_U16 width, MS_U16 height, DRV_FB_GOP_ColorFmt_e fmt, MS_U16 pitch, MS_PHY phyAddr)
{
    DRV_FB_GwinInfo_t winInfo;

    winInfo.u32Addr = phyAddr;
    winInfo.clrType = fmt;
    winInfo.u16HStart = 0;
    winInfo.u16VStart = 0;
    winInfo.u16HEnd = width;
    winInfo.u16VEnd = height;
    winInfo.u16Pitch = pitch;
    sstar_FB_SetGwinInfo(gopId, gwinId, winInfo);
    return TRUE;
}

void sstar_FB_DestroyFBInfo(MS_U8 gwinId)
{
}

MS_BOOL sstar_FB_SetOSDBlendingFormula(MS_U8 u8Gop, MS_BOOL bPremul)
{
    return TRUE;
}

void sstar_FB_EnableAlphaInverse(MS_U8 u8Gop, MS_BOOL bEnable)
{
}

MS_U32 sstar_FB_GetGopWorldUnit(void)
{
    return 0;
}

void sstar_FB_InitLayerSetting(MS_U32 *u32GopIdx, MS_U32 *u32LayerIdx, MS_U8 u8GopCount)
{
}

MS_BOOL sstar_FB_SupportSetArgb1555Alpha(MS_U8 u8Gop)
{
    if (u8Gop < FB_GOP_MAX)
        return gSupportSetAlpha_argb1555[u8Gop];
    return FALSE;
}

MS_BOOL sstar_FB_SupportScaleUp(MS_U8 u8Gop)
{
    if (u8Gop < FB_GOP_MAX)
        return gSupportScaleUp[u8Gop];
    return FALSE;
}

MS_BOOL sstar_FB_GetAlignment(DRV_FB_Align_e eAlignType, DRV_FB_GOP_ColorFmt_e eColorFmt, MS_U8 *u8Value)
{
    MHAL_RGN_ChipCapType_e eCapType;
    MHAL_RGN_GopPixelFormat_e eFormat = convertToGopColorType(eColorFmt);

    switch (eAlignType)
    {
        case E_DR_FB_ALIGN_PITCH:
            eCapType = E_MHAL_RGN_CHIP_OSD_PITCH_ALIGNMENT;
            break;
        case E_DR_FB_ALIGN_WIDTH:
            eCapType = E_MHAL_RGN_CHIP_OSD_WIDTH_ALIGNMENT;
            break;
        case E_DR_FB_ALIGN_XPOS:
            eCapType = E_MHAL_RGN_CHIP_OSD_XPOS_ALIGNMENT;
            break;
        default:
            return FALSE;
    }
    *u8Value = MHAL_RGN_GetChipCapability(eCapType, eFormat);
    if (*u8Value == 0xFF)
    {
        *u8Value = 0;
        return FALSE;
    }
    return TRUE;
}

void GOPTimingSync_WorkHandler(struct work_struct *data)
{
    GopOPTimingWork_t *temp_work = container_of(data, GopOPTimingWork_t, work);
    MS_U8 u8GOP = temp_work->gop;

    dstWincfg[u8GOP].u32Width = temp_work->pstStrechWin->u16DstWidth;
    dstWincfg[u8GOP].u32Height = temp_work->pstStrechWin->u16DstHeight;
    MHAL_RGN_GopSetBaseWindow(u8GOP, &srcWincfg[u8GOP], &dstWincfg[u8GOP]);
    _fb_update_video_timing(u8GOP);
}

MS_BOOL sstar_FB_AutoSyncOPTimingON(MS_U8 u8GOP, DRV_FB_StretchWinInfo_t *pstStrechWin)
{
    stGopOPTimingWork[u8GOP].due = TRUE;
    stGopOPTimingWork[u8GOP].handler = GOPTimingSync_WorkHandler;
    stGopOPTimingWork[u8GOP].gop = u8GOP;
    stGopOPTimingWork[u8GOP].pstStrechWin = pstStrechWin;
    stGopOPTimingWork[u8GOP].u16Blank = 0;
    INIT_WORK(&stGopOPTimingWork[u8GOP].work, stGopOPTimingWork[u8GOP].handler);
    return TRUE;
}

MS_BOOL sstar_FB_AutoSyncOPTimingOFF(MS_U8 u8GOP)
{
    stGopOPTimingWork[u8GOP].due = FALSE;
    return TRUE;
}
