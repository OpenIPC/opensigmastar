#include <linux/interrupt.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/string.h>
#include <linux/wait.h>

#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "cam_os_condition.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_debug.h"
#include "mi_syscfg_datatype.h"
#include "mi_syscfg.h"
#include "mi_gfx_datatype.h"
#include "mhal_ge.h"
#include "mi_print.h"
#include "mi_gfx_impl.h"

#define DBG_EXIT_ERR(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_ERR, line, "\033[1;31m<<<%s[%d] ", fmt, ##args)

#define MI_GFX_CHECK_INIT(line)                                             \
    do                                                                      \
    {                                                                       \
        if (!_stGfxMgr.bInitFlag)                                           \
        {                                                                   \
            DBG_WRN(line, "%s: Module is NOT initialized!\n", __FUNCTION__); \
            return MI_ERR_GFX_NOT_INIT;                                     \
        }                                                                   \
    } while (0)

#define MI_GFX_CHECK_POINTER(line, ptr)                                     \
    do                                                                      \
    {                                                                       \
        if (!(ptr))                                                         \
        {                                                                   \
            DBG_ERR(line, "MI_ERR_INVALID_PARAMETER!\n");                   \
            return MI_ERR_GFX_INVALID_PARAM;                                \
        }                                                                   \
    } while (0)

#define MI_GFX_VQ_SIZE              0x20000
#define MI_GFX_VQ_MIN_SIZE          4096
#define MI_GFX_WAIT_DONE_TIMEOUT_MS 200
#define MI_GFX_SURFACE_MAX_SIZE     0x1FFF
#define MI_GFX_PATCH_00_SCALE       5

#define MI_GFX_U32_TO_COLOR(stColor, u32Color)  \
    do                                          \
    {                                           \
        (stColor).a = ((u32Color) >> 24) & 0xFF; \
        (stColor).r = ((u32Color) >> 16) & 0xFF; \
        (stColor).g = ((u32Color) >> 8) & 0xFF; \
        (stColor).b = (u32Color) & 0xFF;        \
    } while (0)

DECLARE_WAIT_QUEUE_HEAD(gfx_isr_waitqueue);

static MS_BOOL supportGE_Int;
static MI_U32 u32GEirqId;

CamOsCondition_t g_ge_isr_wait_queue;

static irqreturn_t mi_GE_ISR(int nIRQ_ID, void *data)
{
    MApi_GE_ClearInterrupt();
    CamOsConditionWakeUpAll(&g_ge_isr_wait_queue);

    return IRQ_HANDLED;
}

struct MI_GFX_ResMgr_s
{
    MI_BOOL bInitFlag;
    MI_U8 u8ARGB1555AlphaThreshold;
    MI_U8 u8ARGB1555AlphaValue;
    MI_U16 u16ScalingCoefficient;
    MI_U8 u8InitCnt;
    MI_U64 u64Phyaddr;
};

typedef struct MI_GFX_ResMgr_s MI_GFX_ResMgr_t;

struct MI_GFX_ColorFormt_s
{
    GFX_Buffer_Format QuickFillColorFormt;
    GFX_Buffer_Format BitblitSrcColorFormt;
    GFX_Buffer_Format BitblitDstColorFormt;
};

typedef struct MI_GFX_ColorFormt_s MI_GFX_ColorFormt_t;

static MI_GFX_ResMgr_t _stGfxMgr = {
    .u16ScalingCoefficient = 500,
};

static MI_SYS_DRV_HANDLE gGfxDevHdl;
static MI_GFX_ColorFormt_t stGfxColorFormt;

static GFX_Buffer_Format _MI_GFX_MappingColorFmt(MI_GFX_ColorFmt_e eColorFmt)
{
    switch (eColorFmt)
    {
        case E_MI_GFX_FMT_I1:
            return GFX_FMT_I1;
        case E_MI_GFX_FMT_I2:
            return GFX_FMT_I2;
        case E_MI_GFX_FMT_I4:
            return GFX_FMT_I4;
        case E_MI_GFX_FMT_I8:
            return GFX_FMT_I8;
        case E_MI_GFX_FMT_FABAFGBG2266:
            return GFX_FMT_FABAFGBG2266;
        case E_MI_GFX_FMT_1ABFGBG12355:
            return GFX_FMT_1ABFGBG12355;
        case E_MI_GFX_FMT_RGB565:
            return GFX_FMT_RGB565;
        case E_MI_GFX_FMT_ARGB1555:
            return GFX_FMT_ARGB1555;
        case E_MI_GFX_FMT_ARGB4444:
            return GFX_FMT_ARGB4444;
        case E_MI_GFX_FMT_ARGB1555_DST:
            return GFX_FMT_ARGB1555_DST;
        case E_MI_GFX_FMT_YUV422:
            return GFX_FMT_YUV422;
        case E_MI_GFX_FMT_ARGB8888:
            return GFX_FMT_ARGB8888;
        case E_MI_GFX_FMT_RGBA5551:
            return GFX_FMT_RGBA5551;
        case E_MI_GFX_FMT_RGBA4444:
            return GFX_FMT_RGBA4444;
        case E_MI_GFX_FMT_ABGR8888:
            return GFX_FMT_ABGR8888;
        case E_MI_GFX_FMT_BGRA5551:
            return GFX_FMT_BGRA5551;
        case E_MI_GFX_FMT_ABGR1555:
            return GFX_FMT_ABGR1555;
        case E_MI_GFX_FMT_ABGR4444:
            return GFX_FMT_ABGR4444;
        case E_MI_GFX_FMT_BGRA4444:
            return GFX_FMT_BGRA4444;
        case E_MI_GFX_FMT_BGR565:
            return GFX_FMT_BGR565;
        case E_MI_GFX_FMT_RGBA8888:
            return GFX_FMT_RGBA8888;
        case E_MI_GFX_FMT_BGRA8888:
            return GFX_FMT_BGRA8888;
        default:
            return GFX_FMT_ARGB8888;
    }
}

static GFX_DFBBldOP _MI_GFX_GetDfbBlendMode(MI_GFX_DfbBldOp_e eDfbBlendMode)
{
    switch (eDfbBlendMode)
    {
        case E_MI_GFX_DFB_BLD_ZERO:
            return GFX_DFB_BLD_OP_ZERO;
        case E_MI_GFX_DFB_BLD_ONE:
            return GFX_DFB_BLD_OP_ONE;
        case E_MI_GFX_DFB_BLD_SRCCOLOR:
            return GFX_DFB_BLD_OP_SRCCOLOR;
        case E_MI_GFX_DFB_BLD_INVSRCCOLOR:
            return GFX_DFB_BLD_OP_INVSRCCOLOR;
        case E_MI_GFX_DFB_BLD_SRCALPHA:
            return GFX_DFB_BLD_OP_SRCALPHA;
        case E_MI_GFX_DFB_BLD_INVSRCALPHA:
            return GFX_DFB_BLD_OP_INVSRCALPHA;
        case E_MI_GFX_DFB_BLD_DESTALPHA:
            return GFX_DFB_BLD_OP_DESTALPHA;
        case E_MI_GFX_DFB_BLD_INVDESTALPHA:
            return GFX_DFB_BLD_OP_INVDESTALPHA;
        case E_MI_GFX_DFB_BLD_DESTCOLOR:
            return GFX_DFB_BLD_OP_DESTCOLOR;
        case E_MI_GFX_DFB_BLD_INVDESTCOLOR:
            return GFX_DFB_BLD_OP_INVDESTCOLOR;
        case E_MI_GFX_DFB_BLD_SRCALPHASAT:
            return GFX_DFB_BLD_OP_SRCALPHASAT;
        default:
            return GFX_DFB_BLD_OP_ZERO;
    }
}

static MI_S32 GFX_Result2MI_Result(GFX_Result eRet)
{
    switch (eRet)
    {
        case GFX_NON_ALIGN_ADDRESS:
            return MI_ERR_GFX_NON_ALIGN_ADDRESS;
        case GFX_NON_ALIGN_PITCH:
            return MI_ERR_GFX_NON_ALIGN_PITCH;
        case GFX_INVALID_PARAMETERS:
            return MI_ERR_GFX_INVALID_PARAM;
        case GFX_DRV_NOT_SUPPORT:
            return MI_ERR_GFX_DRV_NOT_SUPPORT;
        case GFX_DRV_FAIL_FORMAT:
            return MI_ERR_GFX_DRV_FAIL_FORMAT;
        case GFX_DRV_FAIL_BLTADDR:
            return MI_ERR_GFX_DRV_FAIL_BLTADDR;
        case GFX_DRV_FAIL_OVERLAP:
            return MI_ERR_GFX_DRV_FAIL_OVERLAP;
        case GFX_DRV_FAIL_STRETCH:
            return MI_ERR_GFX_DRV_FAIL_STRETCH;
        case GFX_DRV_FAIL_ITALIC:
            return MI_ERR_GFX_DRV_FAIL_ITALIC;
        case GFX_DRV_FAIL_LOCKED:
            return MI_ERR_GFX_DRV_FAIL_LOCKED;
        default:
            return MI_ERR_GFX_INVALID_PARAM;
    }
}

static MI_S32 _MI_GFX_IMPL_GetCapability(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    handle.OnPrintOut(handle, "\n-----------------------------------------Gfx Dev Attr---------------------------------------\n");
    handle.OnPrintOut(handle, "%9s%24s%20s%25s%21s%22s%23s\n", "InitCnt", "ARGB1555AlphaThreshold", "ARGB1555AlphaValue", "ScalingCoefficient",
                      "QuickFillColorFormt", "BitblitSrcColorFormt", "BitblitDstColorFormt");
    handle.OnPrintOut(handle, "%9d", _stGfxMgr.u8InitCnt);
    handle.OnPrintOut(handle, "%24d", _stGfxMgr.u8ARGB1555AlphaThreshold);
    handle.OnPrintOut(handle, "%20d", _stGfxMgr.u8ARGB1555AlphaValue);
    handle.OnPrintOut(handle, "%20d/1000", _stGfxMgr.u16ScalingCoefficient);
    handle.OnPrintOut(handle, "%21d", stGfxColorFormt.QuickFillColorFormt);
    handle.OnPrintOut(handle, "%22d", stGfxColorFormt.BitblitSrcColorFormt);
    handle.OnPrintOut(handle, "%22d\n", stGfxColorFormt.BitblitDstColorFormt);

    return MI_SUCCESS;
}

static MI_S32 _MI_GFX_IMPL_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevID, void *pUsrData)
{
    _MI_GFX_IMPL_GetCapability(handle, u32DevID, 0, NULL, pUsrData);

    return MI_SUCCESS;
}

static MI_U32 MI_Moduledev_RegisterDev(void)
{
    extern struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
    extern struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *proc_dir_entry);
    mi_sys_ModuleDevInfo_t stModInfo;
    mi_sys_ModuleDevProcfsOps_t pstModuleProcfsOps;

    printk("\033[1;33m MI_Moduledev_RegisterDev \033[0m \n");

    memset(&stModInfo, 0, sizeof(stModInfo));
    stModInfo.eModuleId = E_MI_MODULE_ID_GFX;
    stModInfo.u32DevId = 0;
    stModInfo.u32DevInputPortNum = 0;
    stModInfo.u32DevOutputPortNum = 0;
    stModInfo.u32DevChnNum = 0;

    memset(&pstModuleProcfsOps, 0, sizeof(pstModuleProcfsOps));
    pstModuleProcfsOps.OnDumpDevAttr = _MI_GFX_IMPL_OnDumpDevAttr;

    gGfxDevHdl = mi_sys_RegisterDev(&stModInfo, NULL, &pstModuleProcfsOps, MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
    if (!gGfxDevHdl)
        DBG_EXIT_ERR(331, "mi_sys_RegisterDev error.\n");
    DBG_INFO(334, "gGfxDevHdl = %p.\n", gGfxDevHdl);
    mi_sys_RegistCommand((MI_U8 *)"getcap", 0, _MI_GFX_IMPL_GetCapability, gGfxDevHdl);

    return 0;
}

static MI_U32 MI_Moduledev_UnRegisterDev(void)
{
    if (!gGfxDevHdl)
        DBG_EXIT_ERR(344, "mi_sys_UnRegisterDev error.\n");
    mi_sys_UnRegisterDev(gGfxDevHdl);

    return 0;
}

static MI_S32 _MI_GFX_SetBitBlitOption(MI_GFX_Opt_t *pstBlitOpt, MI_GFX_ColorFmt_e eSrcFmt, MI_GFX_ColorFmt_e eDstFmt)
{
    MI_U16 u16DfbFlag = 0;
    MI_GFX_ColorKeyOp_e eSrcCKeyOP = E_MI_GFX_RGB_OP_EQUAL;
    MI_GFX_ColorKeyOp_e eDstCKeyOP = E_MI_GFX_RGB_OP_EQUAL;
    MI_BOOL bEnSrcColorKey = pstBlitOpt->stSrcColorKeyInfo.bEnColorKey;
    MI_BOOL bEnDstColorKey = pstBlitOpt->stDstColorKeyInfo.bEnColorKey;
    GFX_ColorKeyMode eColorKeyMode = CK_OP_EQUAL;
    GFX_Buffer_Format u8SrcFmt = GFX_FMT_ARGB8888;
    GFX_Buffer_Format u8DstFmt = GFX_FMT_ARGB8888;
    GFX_RgbColor stColorkeySrcStart = {0};
    GFX_RgbColor stColorkeySrcEnd = {0};
    GFX_RgbColor stColorkeyDstStart = {0};
    GFX_RgbColor stColorkeyDstEnd = {0};
    GFX_DFBBldOP eSrcDfbBldOp = _MI_GFX_GetDfbBlendMode(pstBlitOpt->eSrcDfbBldOp);
    GFX_DFBBldOP eDstDfbBldOp = _MI_GFX_GetDfbBlendMode(pstBlitOpt->eDstDfbBldOp);

    if (bEnSrcColorKey == TRUE)
    {
        eSrcCKeyOP = pstBlitOpt->stSrcColorKeyInfo.eCKeyOp;
        u8SrcFmt = _MI_GFX_MappingColorFmt(pstBlitOpt->stSrcColorKeyInfo.eCKeyFmt);
        MI_GFX_U32_TO_COLOR(stColorkeySrcStart, pstBlitOpt->stSrcColorKeyInfo.stCKeyVal.u32ColorStart);
        MI_GFX_U32_TO_COLOR(stColorkeySrcEnd, pstBlitOpt->stSrcColorKeyInfo.stCKeyVal.u32ColorEnd);
        switch (eSrcCKeyOP)
        {
            case E_MI_GFX_RGB_OP_EQUAL:
                eColorKeyMode = CK_OP_EQUAL;
                break;
            case E_MI_GFX_RGB_OP_NOT_EQUAL:
                eColorKeyMode = CK_OP_NOT_EQUAL;
                break;
            case E_MI_GFX_ALPHA_OP_EQUAL:
                eColorKeyMode = AK_OP_EQUAL;
                break;
            case E_MI_GFX_ALPHA_OP_NOT_EQUAL:
                eColorKeyMode = AK_OP_NOT_EQUAL;
                break;
            case E_MI_GFX_ARGB_OP_EQUAL:
                eColorKeyMode = ACK_OP_EQUAL;
                break;
            case E_MI_GFX_ARGB_OP_NOT_EQUAL:
                eColorKeyMode = ACK_OP_NOT_EQUAL;
                break;
            default:
                DBG_INFO(453, "Unsupported op %d\n", eSrcCKeyOP);
                break;
        }
        MApi_GFX_SetSrcColorKey(TRUE, eColorKeyMode, u8SrcFmt, &stColorkeySrcStart, &stColorkeySrcEnd);
    }
    else
    {
        MApi_GFX_SetSrcColorKey(FALSE, ACK_OP_EQUAL, GFX_FMT_ARGB8888, &stColorkeySrcStart, &stColorkeySrcEnd);
    }

    if (bEnDstColorKey == TRUE)
    {
        eDstCKeyOP = pstBlitOpt->stDstColorKeyInfo.eCKeyOp;
        u8DstFmt = _MI_GFX_MappingColorFmt(pstBlitOpt->stDstColorKeyInfo.eCKeyFmt);
        MI_GFX_U32_TO_COLOR(stColorkeyDstStart, pstBlitOpt->stDstColorKeyInfo.stCKeyVal.u32ColorStart);
        MI_GFX_U32_TO_COLOR(stColorkeyDstEnd, pstBlitOpt->stDstColorKeyInfo.stCKeyVal.u32ColorEnd);
        switch (eDstCKeyOP)
        {
            case E_MI_GFX_RGB_OP_EQUAL:
                eColorKeyMode = CK_OP_EQUAL;
                break;
            case E_MI_GFX_RGB_OP_NOT_EQUAL:
                eColorKeyMode = CK_OP_NOT_EQUAL;
                break;
            case E_MI_GFX_ALPHA_OP_EQUAL:
                eColorKeyMode = AK_OP_EQUAL;
                break;
            case E_MI_GFX_ALPHA_OP_NOT_EQUAL:
                eColorKeyMode = AK_OP_NOT_EQUAL;
                break;
            case E_MI_GFX_ARGB_OP_EQUAL:
                eColorKeyMode = ACK_OP_EQUAL;
                break;
            case E_MI_GFX_ARGB_OP_NOT_EQUAL:
                eColorKeyMode = ACK_OP_NOT_EQUAL;
                break;
            default:
                DBG_INFO(510, "Unsupported op %d\n", eSrcCKeyOP);
                break;
        }
        MApi_GFX_SetDstColorKey(TRUE, eColorKeyMode, u8DstFmt, &stColorkeyDstStart, &stColorkeyDstEnd);
    }
    else
    {
        MApi_GFX_SetDstColorKey(FALSE, ACK_OP_EQUAL, GFX_FMT_ARGB8888, &stColorkeyDstStart, &stColorkeyDstEnd);
    }

    if (pstBlitOpt->eSrcDfbBldOp != E_MI_GFX_DFB_BLD_MAX || pstBlitOpt->eDstDfbBldOp != E_MI_GFX_DFB_BLD_MAX)
    {
        GFX_RgbColor stConstColor;

        MApi_GFX_EnableAlphaBlending(TRUE);
        MApi_GFX_SetDFBBldOP(eSrcDfbBldOp, eDstDfbBldOp);
        MApi_GFX_EnableDFBBlending(TRUE);
        MI_GFX_U32_TO_COLOR(stConstColor, pstBlitOpt->u32GlobalSrcConstColor);
        MApi_GFX_SetDFBBldConstColor(stConstColor);

        if (pstBlitOpt->eDFBBlendFlag & E_MI_GFX_DFB_BLEND_COLORALPHA)
            u16DfbFlag |= E_MI_GFX_DFB_BLEND_COLORALPHA;
        if (pstBlitOpt->eDFBBlendFlag & E_MI_GFX_DFB_BLEND_ALPHACHANNEL)
            u16DfbFlag |= E_MI_GFX_DFB_BLEND_ALPHACHANNEL;
        if ((pstBlitOpt->eDFBBlendFlag & E_MI_GFX_DFB_BLEND_COLORIZE) && pstBlitOpt->u32GlobalSrcConstColor)
            u16DfbFlag |= E_MI_GFX_DFB_BLEND_COLORIZE;
        if (pstBlitOpt->eDFBBlendFlag & E_MI_GFX_DFB_BLEND_SRC_PREMULTIPLY)
            u16DfbFlag |= E_MI_GFX_DFB_BLEND_SRC_PREMULTIPLY;
        if ((pstBlitOpt->eDFBBlendFlag & E_MI_GFX_DFB_BLEND_SRC_PREMULTCOLOR) && pstBlitOpt->u32GlobalSrcConstColor)
            u16DfbFlag |= E_MI_GFX_DFB_BLEND_SRC_PREMULTCOLOR;
        if (pstBlitOpt->eDFBBlendFlag & E_MI_GFX_DFB_BLEND_DST_PREMULTIPLY)
            u16DfbFlag |= E_MI_GFX_DFB_BLEND_DST_PREMULTIPLY;
        if (pstBlitOpt->eDFBBlendFlag & E_MI_GFX_DFB_BLEND_XOR)
            u16DfbFlag |= E_MI_GFX_DFB_BLEND_XOR;
        if (pstBlitOpt->eDFBBlendFlag & E_MI_GFX_DFB_BLEND_DEMULTIPLY)
            u16DfbFlag |= E_MI_GFX_DFB_BLEND_DEMULTIPLY;
        MApi_GFX_SetDFBBldFlags(u16DfbFlag);
    }

    switch (pstBlitOpt->eRotate)
    {
        case E_MI_GFX_ROTATE_0:
        case E_MI_GFX_ROTATE_90:
        case E_MI_GFX_ROTATE_180:
        case E_MI_GFX_ROTATE_270:
            break;
        default:
            DBG_INFO(580, "Unsupported rotate angle enum[%d].\n", pstBlitOpt->eRotate);
            break;
    }
    MApi_GFX_SetRotate((GFX_RotateAngle)pstBlitOpt->eRotate);

    return MI_SUCCESS;
}

MI_S32 _MI_GFX_CheckSurface(MI_GFX_Surface_t *pstSurface)
{
    MI_GFX_CHECK_POINTER(590, pstSurface);
    if (pstSurface->u32Width > MI_GFX_SURFACE_MAX_SIZE || pstSurface->u32Height > MI_GFX_SURFACE_MAX_SIZE || pstSurface->u32Width == 0
        || pstSurface->u32Height == 0)
    {
        DBG_ERR(596, "The resolution of surface is illegal, width[%d] height[%d].\n", pstSurface->u32Width, pstSurface->u32Height);
        return MI_ERR_GFX_INVALID_PARAM;
    }

    return MI_SUCCESS;
}

MI_S32 _MI_GFX_CheckRect(MI_GFX_Surface_t *pstSurface, MI_GFX_Rect_t *pstRect)
{
    MI_S32 s32Ret;

    MI_GFX_CHECK_POINTER(606, pstSurface);
    MI_GFX_CHECK_POINTER(607, pstRect);
    s32Ret = _MI_GFX_CheckSurface(pstSurface);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    if (pstRect->u32Width == 0 || pstRect->u32Height == 0)
    {
        DBG_ERR(618, "The resolution of rectangle is illegal, w[%d] h[%d].\n", pstRect->u32Width, pstRect->u32Height);
        return MI_ERR_GFX_INVALID_PARAM;
    }

    if (pstRect->s32Xpos < 0 || pstRect->s32Xpos >= pstSurface->u32Width || pstRect->s32Xpos + pstRect->u32Width > pstSurface->u32Width
        || pstRect->s32Ypos < 0 || pstRect->s32Ypos >= pstSurface->u32Height
        || pstRect->s32Ypos + pstRect->u32Height > pstSurface->u32Height)
    {
        DBG_ERR(632,
                "The rectangle is beyond the surface.\n"
                "        rect: x[%d] y[%d] w[%d] h[%d]\n"
                "        surface: w[%d] h[%d].\n",
                pstRect->s32Xpos, pstRect->s32Ypos, pstRect->u32Width, pstRect->u32Height, pstSurface->u32Width, pstSurface->u32Height);
        return MI_ERR_GFX_INVALID_PARAM;
    }

    return MI_SUCCESS;
}

MI_S32 _MI_GFX_CheckClipRect(MI_GFX_Surface_t *pstDstSurface, MI_GFX_Rect_t *pstDstRect, MI_GFX_Rect_t *pstClipRect)
{
    MI_S32 s32Ret;
    MI_GFX_Rect_t stEffectiveArea;
    MI_S32 s32xLeftMax, s32xRightMin, s32yTopMax, s32yBottomMin;

    MI_GFX_CHECK_POINTER(655, pstDstSurface);
    MI_GFX_CHECK_POINTER(656, pstDstRect);
    MI_GFX_CHECK_POINTER(657, pstClipRect);

    if (pstDstRect->u32Width == 0 || pstDstRect->u32Height == 0)
    {
        DBG_ERR(662, "The resolution of dst rectangle is illegal, w[%d] h[%d].\n", pstDstRect->u32Width, pstDstRect->u32Height);
        return MI_ERR_GFX_INVALID_PARAM;
    }

    if (pstClipRect->u32Width == 0 || pstClipRect->u32Height == 0)
    {
        DBG_ERR(670, "The resolution of clip rectangle is illegal, w[%d] h[%d].\n", pstClipRect->u32Width, pstClipRect->u32Height);
        return MI_ERR_GFX_INVALID_PARAM;
    }

    s32xLeftMax = pstDstRect->s32Xpos > pstClipRect->s32Xpos ? pstDstRect->s32Xpos : pstClipRect->s32Xpos;
    s32xRightMin = pstDstRect->s32Xpos + pstDstRect->u32Width - 1 > pstClipRect->s32Xpos + pstClipRect->u32Width - 1
                       ? pstClipRect->s32Xpos + pstClipRect->u32Width - 1
                       : pstDstRect->s32Xpos + pstDstRect->u32Width - 1;
    s32yTopMax = pstDstRect->s32Ypos > pstClipRect->s32Ypos ? pstDstRect->s32Ypos : pstClipRect->s32Ypos;
    s32yBottomMin = pstDstRect->s32Ypos + pstDstRect->u32Height - 1 > pstClipRect->s32Ypos + pstClipRect->u32Height - 1
                        ? pstClipRect->s32Ypos + pstClipRect->u32Height - 1
                        : pstDstRect->s32Ypos + pstDstRect->u32Height - 1;

    if (s32yTopMax > s32yBottomMin || s32xLeftMax > s32xRightMin)
    {
        DBG_ERR(742,
                "The clip rectangle is beyond the dst rectangle.\n"
                "        clip rect: x[%d] y[%d] w[%d] h[%d].\n"
                "        dst  rect: x[%d] y[%d] w[%d] h[%d].\n",
                pstClipRect->s32Xpos, pstClipRect->s32Ypos, pstClipRect->u32Width, pstClipRect->u32Height, pstDstRect->s32Xpos,
                pstDstRect->s32Ypos, pstDstRect->u32Width, pstDstRect->u32Height);
        return MI_ERR_GFX_INVALID_PARAM;
    }

    stEffectiveArea.s32Xpos = s32xLeftMax;
    stEffectiveArea.s32Ypos = s32yTopMax;
    stEffectiveArea.u32Width = s32xRightMin - s32xLeftMax + 1;
    stEffectiveArea.u32Height = s32yBottomMin - s32yTopMax + 1;
    s32Ret = _MI_GFX_CheckRect(pstDstSurface, &stEffectiveArea);

    return s32Ret;
}

MI_S32 _MI_GFX_CheckLine(MI_GFX_Surface_t *pstSurface, MI_GFX_Line_t *pstLine)
{
    MI_S32 s32Ret;

    MI_GFX_CHECK_POINTER(767, pstSurface);
    MI_GFX_CHECK_POINTER(768, pstLine);
    s32Ret = _MI_GFX_CheckSurface(pstSurface);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    if (pstLine->stPointFrom.s16x == pstLine->stPointTo.s16x && pstLine->stPointFrom.s16y == pstLine->stPointTo.s16y)
        DBG_ERR(779, "The line parameter is illegal, x0[%d] y0[%d] x1[%d] y1[%d].\n", pstLine->stPointFrom.s16x, pstLine->stPointFrom.s16y,
                pstLine->stPointTo.s16x, pstLine->stPointTo.s16y);

    if (pstLine->stPointFrom.s16x < 0 || pstLine->stPointFrom.s16y < 0 || pstLine->stPointFrom.s16x >= pstSurface->u32Width
        || pstLine->stPointFrom.s16y >= pstSurface->u32Height || pstLine->stPointTo.s16x < 0 || pstLine->stPointTo.s16y < 0
        || pstLine->stPointTo.s16x > pstSurface->u32Width || pstLine->stPointTo.s16y > pstSurface->u32Height)
    {
        DBG_ERR(793,
                "The line is beyond the surface.\n"
                "        line: x0[%d] y0[%d] x1[%d] y1[%d]\n"
                "        surface: w[%d] h[%d].\n",
                pstLine->stPointFrom.s16x, pstLine->stPointFrom.s16y, pstLine->stPointTo.s16x, pstLine->stPointTo.s16y, pstSurface->u32Width,
                pstSurface->u32Height);
        return MI_ERR_GFX_INVALID_PARAM;
    }

    return MI_SUCCESS;
}

MI_S32 MI_GFX_IMPL_Open(void)
{
    GFX_Config stGFXcfg;
    CamOsRet_e s32IrqRet;
    MI_S32 s32Ret;
    const MI_SYSCFG_MmapInfo_t *pstMmapInfo = NULL;

    _stGfxMgr.u8InitCnt++;
    if (_stGfxMgr.bInitFlag)
        return MI_SUCCESS;

    CamOsConditionInit(&g_ge_isr_wait_queue);
    _stGfxMgr.u64Phyaddr = 0;
    memset(&stGFXcfg, 0, sizeof(stGFXcfg));

    MI_SYSCFG_GetMmapInfo("E_MMAP_ID_GE_VQ", &pstMmapInfo);
    if (pstMmapInfo)
    {
        DBG_INFO(845, "Main buffer Addr =  0x%x \n", pstMmapInfo->u32Addr);
        DBG_INFO(846, "Main buffer size =  0x%x \n", pstMmapInfo->u32Size);
        DBG_INFO(847, "Main buffer u32Align =  0x%x \n", pstMmapInfo->u32Align);
        DBG_INFO(848, "Main buffer u8MiuNo =  0x%x \n", pstMmapInfo->u8MiuNo);
        stGFXcfg.u32VCmdQAddr = pstMmapInfo->u32Addr;
        stGFXcfg.u32VCmdQSize = pstMmapInfo->u32Size;
        stGFXcfg.u8Miu = pstMmapInfo->u8MiuNo;
    }
    else
    {
        s32Ret = mi_sys_MMA_Alloc(NULL, (MI_U8 *)"gfx_vq", MI_GFX_VQ_SIZE, &_stGfxMgr.u64Phyaddr);
        if (s32Ret == MI_SUCCESS)
        {
            stGFXcfg.u32VCmdQAddr = _stGfxMgr.u64Phyaddr;
            stGFXcfg.u32VCmdQSize = MI_GFX_VQ_SIZE;
            stGFXcfg.u8Miu = 0;
            DBG_INFO(863, "Get GE VQ buffer from mma Ok.\n");
        }
        else
        {
            printk("Get GE VQ buffer from mma fail.\n");
        }
    }

    stGFXcfg.bIsCompt = TRUE;
    stGFXcfg.bIsHK = TRUE;
    MApi_GFX_Init(&stGFXcfg);

    if (stGFXcfg.u32VCmdQSize >= MI_GFX_VQ_MIN_SIZE)
    {
        GFX_VcmqBufSize vqSize;
        GFX_Result ret;

        if (stGFXcfg.u32VCmdQSize >= 512 * 1024)
            vqSize = GFX_VCMD_512K;
        else if (stGFXcfg.u32VCmdQSize >= 256 * 1024)
            vqSize = GFX_VCMD_256K;
        else if (stGFXcfg.u32VCmdQSize >= 128 * 1024)
            vqSize = GFX_VCMD_128K;
        else if (stGFXcfg.u32VCmdQSize >= 64 * 1024)
            vqSize = GFX_VCMD_64K;
        else if (stGFXcfg.u32VCmdQSize >= 32 * 1024)
            vqSize = GFX_VCMD_32K;
        else if (stGFXcfg.u32VCmdQSize >= 16 * 1024)
            vqSize = GFX_VCMD_16K;
        else if (stGFXcfg.u32VCmdQSize >= 8 * 1024)
            vqSize = GFX_VCMD_8K;
        else
            vqSize = GFX_VCMD_4K;

        ret = MApi_GFX_SetVCmdBuffer(stGFXcfg.u32VCmdQAddr, vqSize);
        if (ret == GFX_SUCCESS)
            MApi_GFX_EnableVCmdQueue(TRUE);
        else
            MApi_GFX_EnableVCmdQueue(FALSE);
    }
    else
    {
        MApi_GFX_EnableVCmdQueue(FALSE);
    }

    MApi_GFX_EnableAlphaBlending(FALSE);
    MApi_GFX_SetDFBBldOP((GFX_DFBBldOP)COEF_CONST_SRC, (GFX_DFBBldOP)COEF_1_ASRC);
    MApi_GFX_EnableDFBBlending(TRUE);

    _stGfxMgr.bInitFlag = TRUE;
    _stGfxMgr.u8ARGB1555AlphaThreshold = 1;
    MI_Moduledev_RegisterDev();

    supportGE_Int = MApi_GE_SupportInterrupt();
    if (supportGE_Int)
    {
        MAPI_GE_GetIrqNum(&u32GEirqId);
        if (u32GEirqId)
        {
            MApi_GE_EnableInterrupt();
            DBG_INFO(928, "GFX init interrupt mode\n");
            s32IrqRet = CamOsIrqRequest(u32GEirqId, (CamOsIrqHandler)mi_GE_ISR, "mi_GE_ISR", &_stGfxMgr);
            if (s32IrqRet == CAM_OS_FAIL)
                DBG_ERR(933, "request_irq failed. u32IrqId = %u, s32IrqRet = %d.\n\n ", u32GEirqId, s32IrqRet);
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_GFX_IMPL_Close(void)
{
    _stGfxMgr.u8InitCnt--;
    MI_GFX_CHECK_INIT(948);

    if (_stGfxMgr.u8InitCnt == 0)
    {
        if (supportGE_Int && u32GEirqId)
        {
            MApi_GE_DisableInterrupt();
            CamOsIrqFree(u32GEirqId, &_stGfxMgr);
        }
        MApi_GFX_EnableVCmdQueue(FALSE);
        MApi_GE_Exit();
        if (_stGfxMgr.u64Phyaddr)
            mi_sys_MMA_Free(_stGfxMgr.u64Phyaddr);
        MI_Moduledev_UnRegisterDev();
        _stGfxMgr.bInitFlag = FALSE;
    }

    return MI_SUCCESS;
}

MI_S32 MI_GFX_IMPL_PendingDone(MI_U16 u16TargetFence)
{
    MI_GFX_CHECK_INIT(982);

    return MI_SUCCESS;
}

MI_S32 MI_GFX_IMPL_WaitAllDone(MI_BOOL bWaitAllDone, MI_U16 u16TargetFence)
{
    MI_U16 u16TagId;

    MI_GFX_CHECK_INIT(995);

    if (bWaitAllDone == TRUE)
        u16TagId = MApi_GFX_SetNextTAGID();
    else
        u16TagId = u16TargetFence;

    if (supportGE_Int)
        CamOsConditionTimedWait(&g_ge_isr_wait_queue, MApi_GE_TagIsFinish(u16TagId), MI_GFX_WAIT_DONE_TIMEOUT_MS);
    else
        MApi_GFX_WaitForTAGID(u16TagId);

    return MI_SUCCESS;
}

MI_S32 MI_GFX_IMPL_QuickFill(MI_GFX_Surface_t *pstDst, MI_GFX_Rect_t *pstDstRect, MI_U32 u32ColorVal, MI_U16 *pu16Fence)
{
    GFX_RgbColor stColor = {0};
    GFX_RectFillInfo stFillBlk;
    GFX_Point stPiont0, stPiont1;
    GFX_BufferInfo stDstBuff;
    GFX_Result eRet;
    MI_S32 s32Ret;

    MI_GFX_CHECK_INIT(1032);
    MI_GFX_CHECK_POINTER(1036, pstDst);
    MI_GFX_CHECK_POINTER(1037, pstDstRect);
    MI_GFX_CHECK_POINTER(1038, pu16Fence);

    s32Ret = _MI_GFX_CheckRect(pstDst, pstDstRect);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    MApi_GFX_EnableAlphaBlending(TRUE);
    MApi_GFX_SetDFBBldOP(GFX_DFB_BLD_OP_ONE, GFX_DFB_BLD_OP_ZERO);
    MApi_GFX_SetDFBBldFlags(0);
    MApi_GFX_EnableDFBBlending(TRUE);
    MApi_GFX_SetSrcColorKey(FALSE, ACK_OP_EQUAL, GFX_FMT_ARGB8888, &stColor, &stColor);
    MApi_GFX_SetDstColorKey(FALSE, ACK_OP_EQUAL, GFX_FMT_ARGB8888, &stColor, &stColor);
    MApi_GFX_BeginDraw();

    MI_GFX_U32_TO_COLOR(stColor, u32ColorVal);
    stPiont0.x = 0;
    stPiont0.y = 0;
    stPiont1.x = pstDst->u32Width;
    stPiont1.y = pstDst->u32Height;
    MApi_GFX_SetClip(&stPiont0, &stPiont1);

    stDstBuff.u32ColorFmt = _MI_GFX_MappingColorFmt(pstDst->eColorFmt);
    stDstBuff.u32Addr = pstDst->phyAddr;
    stDstBuff.u32Width = pstDst->u32Width;
    stDstBuff.u32Height = pstDst->u32Height;
    stDstBuff.u32Pitch = pstDst->u32Stride;
    if (pstDst->eColorFmt == E_MI_GFX_FMT_ARGB1555)
        stDstBuff.u32ColorFmt = GFX_FMT_ARGB1555_DST;
    MApi_GFX_SetDstBufferInfo(&stDstBuff, 0);
    stGfxColorFormt.QuickFillColorFormt = stDstBuff.u32ColorFmt;

    stFillBlk.fmt = stDstBuff.u32ColorFmt;
    stFillBlk.dstBlock.x = pstDstRect->s32Xpos;
    stFillBlk.dstBlock.y = pstDstRect->s32Ypos;
    stFillBlk.dstBlock.width = pstDstRect->u32Width;
    stFillBlk.dstBlock.height = pstDstRect->u32Height;
    stFillBlk.colorRange.color_s = stColor;
    stFillBlk.colorRange.color_e = stColor;
    stFillBlk.flag = 0;
    eRet = MApi_GFX_RectFill(&stFillBlk);
    if (eRet != GFX_SUCCESS)
    {
        DBG_ERR(1096, "Fail eRet :%d \n", eRet);
        MApi_GFX_EndDraw();
        return GFX_Result2MI_Result(eRet);
    }

    *pu16Fence = MApi_GFX_SetNextTAGID();
    MApi_GFX_EndDraw();

    return s32Ret;
}

MI_S32 MI_GFX_IMPL_GetARGB8888To1555AlphaThreshold(MI_U8 *pu8ThresholdValue)
{
    MI_GFX_CHECK_INIT(1177);
    MI_GFX_CHECK_POINTER(1181, pu8ThresholdValue);

    *pu8ThresholdValue = _stGfxMgr.u8ARGB1555AlphaThreshold;

    return MI_SUCCESS;
}

MI_S32 MI_GFX_IMPL_SetARGB8888To1555AlphaThreshold(MI_U8 u8ThresholdValue)
{
    MI_GFX_CHECK_INIT(1191);

    if (MApi_GFX_SetAlphaThr_ARGB1555(u8ThresholdValue) != GFX_SUCCESS)
    {
        DBG_WRN(1197, "%s: Failed to set alpha threshold!\n", __FUNCTION__);
        return MI_ERR_GFX_INVALID_PARAM;
    }
    _stGfxMgr.u8ARGB1555AlphaThreshold = u8ThresholdValue;

    return MI_SUCCESS;
}

MI_U16 _MI_GFX_IMPL_GetFmtBpp(MI_GFX_ColorFmt_e eColorFmt)
{
    switch (eColorFmt)
    {
        case E_MI_GFX_FMT_I1:
        case E_MI_GFX_FMT_I2:
        case E_MI_GFX_FMT_I4:
        case E_MI_GFX_FMT_I8:
            return 1;
        case E_MI_GFX_FMT_FABAFGBG2266:
        case E_MI_GFX_FMT_1ABFGBG12355:
        case E_MI_GFX_FMT_RGB565:
        case E_MI_GFX_FMT_ARGB1555:
        case E_MI_GFX_FMT_ARGB4444:
        case E_MI_GFX_FMT_ARGB1555_DST:
        case E_MI_GFX_FMT_YUV422:
        case E_MI_GFX_FMT_RGBA5551:
        case E_MI_GFX_FMT_RGBA4444:
        case E_MI_GFX_FMT_BGRA5551:
        case E_MI_GFX_FMT_ABGR1555:
        case E_MI_GFX_FMT_ABGR4444:
        case E_MI_GFX_FMT_BGRA4444:
        case E_MI_GFX_FMT_BGR565:
            return 2;
        case E_MI_GFX_FMT_ARGB8888:
        case E_MI_GFX_FMT_ABGR8888:
        case E_MI_GFX_FMT_RGBA8888:
        case E_MI_GFX_FMT_BGRA8888:
            return 4;
        default:
            return -1;
    }
}

MI_S32 _MI_GFX_IMPL_BitBlit(MI_GFX_Surface_t *pstSrc, MI_GFX_Rect_t *pstSrcRect, MI_GFX_Surface_t *pstDst, MI_GFX_Rect_t *pstDstRect,
                            MI_GFX_Opt_t *pstOpt, MI_U16 *pu16Fence)
{
    GFX_DrawRect stBitBltInfo;
    GFX_BufferInfo stGfxSrcBuf, stGfxDstBuf;
    GFX_Point stPiont0, stPiont1;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32DrawFlag = GFXDRAW_FLAG_DEFAULT;
    GFX_Result eRet;

    MI_GFX_CHECK_INIT(1264);
    MI_GFX_CHECK_POINTER(1268, pstSrc);
    MI_GFX_CHECK_POINTER(1269, pstSrcRect);
    MI_GFX_CHECK_POINTER(1270, pstDst);
    MI_GFX_CHECK_POINTER(1271, pstDstRect);
    MI_GFX_CHECK_POINTER(1272, pstOpt);
    MI_GFX_CHECK_POINTER(1273, pu16Fence);

    MApi_GFX_BeginDraw();
    _MI_GFX_SetBitBlitOption(pstOpt, pstSrc->eColorFmt, pstDst->eColorFmt);
    DBG_INFO(1282, "_MI_GFX_SetBitBlitOption success\n");

    switch (pstOpt->eMirror)
    {
        case E_MI_GFX_MIRROR_HORIZONTAL:
            pstSrcRect->s32Xpos += pstSrcRect->u32Width - 1;
            MApi_GFX_SetMirror(TRUE, FALSE);
            break;
        case E_MI_GFX_MIRROR_VERTICAL:
            pstSrcRect->s32Ypos += pstSrcRect->u32Height - 1;
            MApi_GFX_SetMirror(FALSE, TRUE);
            break;
        case E_MI_GFX_MIRROR_BOTH:
            pstSrcRect->s32Xpos += pstSrcRect->u32Width - 1;
            pstSrcRect->s32Ypos += pstSrcRect->u32Height - 1;
            MApi_GFX_SetMirror(TRUE, TRUE);
            break;
        default:
            MApi_GFX_SetMirror(FALSE, FALSE);
            break;
    }

    stGfxSrcBuf.u32ColorFmt = _MI_GFX_MappingColorFmt(pstSrc->eColorFmt);
    stGfxSrcBuf.u32Addr = pstSrc->phyAddr;
    stGfxSrcBuf.u32Width = pstSrc->u32Width;
    stGfxSrcBuf.u32Height = pstSrc->u32Height;
    stGfxSrcBuf.u32Pitch = pstSrc->u32Stride;
    stGfxColorFormt.BitblitSrcColorFormt = stGfxSrcBuf.u32ColorFmt;
    MApi_GFX_SetSrcBufferInfo(&stGfxSrcBuf, 0);

    stGfxDstBuf.u32ColorFmt = _MI_GFX_MappingColorFmt(pstDst->eColorFmt);
    stGfxColorFormt.BitblitDstColorFormt = stGfxDstBuf.u32ColorFmt;
    if (pstDst->eColorFmt == E_MI_GFX_FMT_ARGB1555)
        stGfxDstBuf.u32ColorFmt = GFX_FMT_ARGB1555_DST;
    stGfxDstBuf.u32Addr = pstDst->phyAddr;
    stGfxDstBuf.u32Width = pstDst->u32Width;
    stGfxDstBuf.u32Height = pstDst->u32Height;
    stGfxDstBuf.u32Pitch = pstDst->u32Stride;
    MApi_GFX_SetDstBufferInfo(&stGfxDstBuf, 0);

    if (pstOpt->stClipRect.s32Xpos == 0 && pstOpt->stClipRect.s32Ypos == 0 && pstOpt->stClipRect.u32Width == 0
        && pstOpt->stClipRect.u32Height == 0)
    {
        stPiont0.x = 0;
        stPiont0.y = 0;
        stPiont1.x = (pstDst->u32Width > pstSrc->u32Width ? pstDst->u32Width : pstSrc->u32Width) - 1;
        stPiont1.y = (pstDst->u32Height > pstSrc->u32Height ? pstDst->u32Height : pstSrc->u32Height) - 1;
    }
    else
    {
        stPiont0.x = pstOpt->stClipRect.s32Xpos;
        stPiont0.y = pstOpt->stClipRect.s32Ypos;
        stPiont1.x = pstOpt->stClipRect.s32Xpos + pstOpt->stClipRect.u32Width - 1;
        stPiont1.y = pstOpt->stClipRect.s32Ypos + pstOpt->stClipRect.u32Height - 1;
    }
    MApi_GFX_SetClip(&stPiont0, &stPiont1);

    if (pstSrcRect->u32Width != pstDstRect->u32Width || pstSrcRect->u32Height != pstDstRect->u32Height)
        u32DrawFlag |= GFXDRAW_FLAG_SCALE;

    stBitBltInfo.srcblk.x = pstSrcRect->s32Xpos;
    stBitBltInfo.srcblk.y = pstSrcRect->s32Ypos;
    stBitBltInfo.srcblk.width = pstSrcRect->u32Width;
    stBitBltInfo.srcblk.height = pstSrcRect->u32Height;
    stBitBltInfo.dstblk.x = pstDstRect->s32Xpos;
    stBitBltInfo.dstblk.y = pstDstRect->s32Ypos;
    stBitBltInfo.dstblk.width = pstDstRect->u32Width;
    stBitBltInfo.dstblk.height = pstDstRect->u32Height;
    eRet = MApi_GFX_BitBlt(&stBitBltInfo, u32DrawFlag);
    if (eRet != GFX_SUCCESS)
    {
        DBG_ERR(1397, "Fail eRet :%d \n", eRet);
        MApi_GFX_EndDraw();
        return GFX_Result2MI_Result(eRet);
    }

    *pu16Fence = MApi_GFX_SetNextTAGID();
    MApi_GFX_EndDraw();

    return s32Ret;
}

MI_S32 _MI_GFX_IMPL_BitBlit_Stretch_Patch_00_A(MI_GFX_Surface_t *pstSrc, MI_GFX_Rect_t *pstSrcRect, MI_GFX_Surface_t *pstDst,
                                               MI_GFX_Rect_t *pstDstRect, MI_GFX_Opt_t *pstOpt, MI_U16 *pu16Fence,
                                               MI_PHY *pPHY_Addr_Patch_00)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstSrcRect->u32Width > pstDstRect->u32Width && pstSrcRect->u32Width > pstDstRect->u32Width * (MI_GFX_PATCH_00_SCALE - 1)
        && pstSrcRect->u32Width <= pstDstRect->u32Width * MI_GFX_PATCH_00_SCALE)
    {
        MI_GFX_Surface_t stSrc = *pstSrc;
        MI_GFX_Rect_t stSrcRect = *pstSrcRect;
        MI_GFX_Surface_t stDst = *pstSrc;
        MI_GFX_Rect_t stDstRect = *pstSrcRect;
        MI_GFX_Opt_t stOpt;
        MI_U16 u16Fence = 0;
        MI_U16 u16Bpp = _MI_GFX_IMPL_GetFmtBpp(pstSrc->eColorFmt);

        stDstRect.s32Xpos = 0;
        stDstRect.s32Ypos = 0;
        stDstRect.u32Width = (pstSrcRect->u32Width - MI_GFX_PATCH_00_SCALE) / MI_GFX_PATCH_00_SCALE;
        if (stDstRect.u32Width == 0)
            return MI_SUCCESS;

        stDst.u32Width = stDstRect.u32Width;
        stDst.u32Height = stDstRect.u32Height;
        stDst.u32Stride = u16Bpp * stDstRect.u32Width;
        if (mi_sys_MMA_Alloc(NULL, (MI_U8 *)"MI_GFX_BitBlit_Patch_00", stDst.u32Stride * stDst.u32Height, &stDst.phyAddr))
        {
            DBG_ERR(1447, "alloc MI_GFX_BitBlit_Patch_00 mem fail\n");
            return -1;
        }

        memset(&stOpt, 0, sizeof(stOpt));
        stOpt.stClipRect = stDstRect;
        stOpt.eSrcDfbBldOp = E_MI_GFX_DFB_BLD_ONE;
        stOpt.u32GlobalSrcConstColor = 0xFF000000;
        stOpt.u32GlobalDstConstColor = 0xFF000000;
        s32Ret = _MI_GFX_IMPL_BitBlit(&stSrc, &stSrcRect, &stDst, &stDstRect, &stOpt, &u16Fence);
        MI_GFX_IMPL_WaitAllDone(FALSE, u16Fence);

        *pstSrc = stDst;
        *pstSrcRect = stDstRect;
        *pPHY_Addr_Patch_00 = stDst.phyAddr;
    }

    return s32Ret;
}

MI_S32 _MI_GFX_IMPL_BitBlit_Stretch_Patch_00_B(MI_PHY *pPHY_Addr_Patch_00, MI_U16 u16Fence, MI_BOOL bWaitDone)
{
    if (*pPHY_Addr_Patch_00)
    {
        if (bWaitDone)
            MI_GFX_IMPL_WaitAllDone(FALSE, u16Fence);
        return mi_sys_MMA_Free(*pPHY_Addr_Patch_00);
    }

    return MI_SUCCESS;
}

MI_S32 MI_GFX_IMPL_BitBlit(MI_GFX_Surface_t *pstSrc, MI_GFX_Rect_t *pstSrcRect, MI_GFX_Surface_t *pstDst, MI_GFX_Rect_t *pstDstRect,
                           MI_GFX_Opt_t *pstOpt, MI_U16 *pu16Fence)
{
    MI_S32 s32Ret;
    MI_PHY PHY_Addr_Patch_00 = 0;

    s32Ret = _MI_GFX_CheckRect(pstSrc, pstSrcRect);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    if (pstOpt->stClipRect.s32Xpos == 0 && pstOpt->stClipRect.s32Ypos == 0 && pstOpt->stClipRect.u32Width == 0
        && pstOpt->stClipRect.u32Height == 0)
        s32Ret = _MI_GFX_CheckRect(pstDst, pstDstRect);
    else
        s32Ret = _MI_GFX_CheckClipRect(pstDst, pstDstRect, &pstOpt->stClipRect);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    s32Ret = _MI_GFX_IMPL_BitBlit_Stretch_Patch_00_A(pstSrc, pstSrcRect, pstDst, pstDstRect, pstOpt, pu16Fence, &PHY_Addr_Patch_00);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1514, "apply patch fail\n");
        _MI_GFX_IMPL_BitBlit_Stretch_Patch_00_B(&PHY_Addr_Patch_00, 0, FALSE);
        return s32Ret;
    }

    s32Ret = _MI_GFX_IMPL_BitBlit(pstSrc, pstSrcRect, pstDst, pstDstRect, pstOpt, pu16Fence);
    _MI_GFX_IMPL_BitBlit_Stretch_Patch_00_B(&PHY_Addr_Patch_00, *pu16Fence, TRUE);

    return s32Ret;
}

MI_S32 MI_GFX_IMPL_SetPalette(MI_GFX_ColorFmt_e eColorFmt, MI_GFX_PaletteEntry_t *punPalArray, MI_U16 u16PalStart, MI_U16 u16PalEnd)
{
    GFX_Result eRet;

    MI_GFX_CHECK_INIT(1530);

    if (eColorFmt != E_MI_GFX_FMT_I8)
        return MI_ERR_GFX_DRV_NOT_SUPPORT;

    MApi_GFX_BeginDraw();
    eRet = MApi_GFX_SetPaletteOpt((GFX_PaletteEntry *)&punPalArray[u16PalStart], u16PalStart, u16PalEnd);
    if (eRet != GFX_SUCCESS)
    {
        DBG_ERR(1541, "Fail eRet :%d \n", eRet);
        MApi_GFX_EndDraw();
        return GFX_Result2MI_Result(eRet);
    }
    MApi_GFX_EndDraw();

    return MI_SUCCESS;
}

MI_S32 MI_GFX_IMPL_DrawLine(MI_GFX_Surface_t *pstDst, MI_GFX_Line_t *pstLine, MI_U16 *pu16Fence)
{
    GFX_RgbColor stColor = {0};
    GFX_DrawLineInfo stLineInfo;
    GFX_Point stPiont0, stPiont1;
    GFX_BufferInfo stDstBuff;
    GFX_Result eRet;
    MI_S32 s32Ret;

    MI_GFX_CHECK_INIT(1557);
    MI_GFX_CHECK_POINTER(1561, pstDst);
    MI_GFX_CHECK_POINTER(1562, pu16Fence);

    s32Ret = _MI_GFX_CheckLine(pstDst, pstLine);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    MApi_GFX_EnableAlphaBlending(TRUE);
    MApi_GFX_SetDFBBldOP(GFX_DFB_BLD_OP_ONE, GFX_DFB_BLD_OP_ZERO);
    MApi_GFX_SetDFBBldFlags(0);
    MApi_GFX_EnableDFBBlending(TRUE);
    MApi_GFX_SetSrcColorKey(FALSE, ACK_OP_EQUAL, GFX_FMT_ARGB8888, &stColor, &stColor);
    MApi_GFX_SetDstColorKey(FALSE, ACK_OP_EQUAL, GFX_FMT_ARGB8888, &stColor, &stColor);
    MApi_GFX_BeginDraw();

    MI_GFX_U32_TO_COLOR(stColor, pstLine->u32ColorFrom);
    stLineInfo.colorRange.color_s = stColor;
    MI_GFX_U32_TO_COLOR(stColor, pstLine->u32ColorTo);
    stLineInfo.colorRange.color_e = stColor;
    stPiont0.x = 0;
    stPiont0.y = 0;
    stPiont1.x = pstDst->u32Width;
    stPiont1.y = pstDst->u32Height;
    MApi_GFX_SetClip(&stPiont0, &stPiont1);

    stDstBuff.u32ColorFmt = _MI_GFX_MappingColorFmt(pstDst->eColorFmt);
    stDstBuff.u32Addr = pstDst->phyAddr;
    stDstBuff.u32Width = pstDst->u32Width;
    stDstBuff.u32Height = pstDst->u32Height;
    stDstBuff.u32Pitch = pstDst->u32Stride;
    if (pstDst->eColorFmt == E_MI_GFX_FMT_ARGB1555)
        stDstBuff.u32ColorFmt = GFX_FMT_ARGB1555_DST;
    MApi_GFX_SetDstBufferInfo(&stDstBuff, 0);
    stGfxColorFormt.QuickFillColorFormt = stDstBuff.u32ColorFmt;

    stLineInfo.fmt = stDstBuff.u32ColorFmt;
    stLineInfo.x1 = pstLine->stPointFrom.s16x;
    stLineInfo.y1 = pstLine->stPointFrom.s16y;
    stLineInfo.x2 = pstLine->stPointTo.s16x;
    stLineInfo.y2 = pstLine->stPointTo.s16y;
    stLineInfo.width = pstLine->u16Width;
    stLineInfo.flag = pstLine->bColorGradient ? 1 : 0;
    eRet = MApi_GFX_DrawLine(&stLineInfo);
    if (eRet != GFX_SUCCESS)
    {
        DBG_ERR(1621, "Fail eRet :%d \n", eRet);
        MApi_GFX_EndDraw();
        return GFX_Result2MI_Result(eRet);
    }

    *pu16Fence = MApi_GFX_SetNextTAGID();
    MApi_GFX_EndDraw();

    return s32Ret;
}

MI_S32 MI_GFX_IMPL_GetARGB1555To8888AlphaValue(MI_U8 *pu8AlphaValue)
{
    MI_GFX_CHECK_INIT(1632);
    MI_GFX_CHECK_POINTER(1636, pu8AlphaValue);

    *pu8AlphaValue = _stGfxMgr.u8ARGB1555AlphaValue;

    return MI_SUCCESS;
}

MI_S32 MI_GFX_IMPL_SetARGB1555To8888AlphaValue(MI_U8 u8AlphaValue)
{
    MI_GFX_CHECK_INIT(1646);

    if (MApi_GFX_SetAlpha_ARGB1555(u8AlphaValue) != GFX_SUCCESS)
    {
        DBG_WRN(1652, "%s: Failed to set ARGB1555 alpha value!\n", __FUNCTION__);
        return MI_ERR_GFX_INVALID_PARAM;
    }
    _stGfxMgr.u8ARGB1555AlphaValue = u8AlphaValue;

    return MI_SUCCESS;
}

MI_S32 MI_GFX_IMPL_GetScalingCoefficient(MI_U16 *pu16ScalingCoefficient)
{
    MI_GFX_CHECK_INIT(1665);
    MI_GFX_CHECK_POINTER(1669, pu16ScalingCoefficient);

    *pu16ScalingCoefficient = _stGfxMgr.u16ScalingCoefficient;

    return MI_SUCCESS;
}

MI_S32 MI_GFX_IMPL_SetScalingCoefficient(MI_U16 u16ScalingCoefficient)
{
    MI_GFX_CHECK_INIT(1679);

    if (MApi_GFX_SetScallingCoeff(u16ScalingCoefficient) != GFX_SUCCESS)
    {
        DBG_WRN(1685, "%s: Failed to set scaling coefficient!\n", __FUNCTION__);
        return MI_ERR_GFX_INVALID_PARAM;
    }
    _stGfxMgr.u16ScalingCoefficient = u16ScalingCoefficient;

    return MI_SUCCESS;
}
