#include <linux/interrupt.h>
#include <linux/jiffies.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/proc_fs.h>
#include <linux/string.h>
#include <linux/wait.h>

#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_common_internal.h"
#include "mi_device.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_debug.h"
#include "mi_syscfg_datatype.h"
#include "mi_syscfg.h"
#include "mi_gfx_datatype.h"
#include "apiGFX.h"
#include "mi_print.h"
#include "mdrv_miu.h"
#include "mi_gfx_impl.h"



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

#define MI_GFX_MMU_CLIENT_ID        0x1A
#define MI_GFX_VQ_SIZE              0x20000
#define MI_GFX_VQ_MIN_SIZE          4096
#define MI_GFX_WAIT_SLICE_MS        20
/* one operation on the largest surface (4095x4095): about 80 ms at 216 MHz and one pixel a clock */
#define MI_GFX_HANG_MS              500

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

CamOsTcond_t g_ge_isr_wait_queue;

static irqreturn_t mi_GE_ISR(int nIRQ_ID, void *data)
{
    MApi_GE_ClearInterrupt();
    CamOsTcondSignalAll(&g_ge_isr_wait_queue);

    return IRQ_HANDLED;
}

struct MI_GFX_ResMgr_s
{
    MI_BOOL bInitFlag;
    MI_U8 u8Thresholdvalue;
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

static MI_GFX_ResMgr_t _stGfxMgr = {.u16ScalingCoefficient = 500};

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

static MI_S32 _MI_GFX_Result(GFX_Result eRet)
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

static GFX_ColorKeyMode _MI_GFX_GetColorKeyMode(MI_GFX_ColorKeyOp_e eCKeyOp)
{
    switch (eCKeyOp)
    {
        case E_MI_GFX_RGB_OP_EQUAL:
            return CK_OP_EQUAL;
        case E_MI_GFX_RGB_OP_NOT_EQUAL:
            return CK_OP_NOT_EQUAL;
        case E_MI_GFX_ALPHA_OP_EQUAL:
            return AK_OP_EQUAL;
        case E_MI_GFX_ALPHA_OP_NOT_EQUAL:
            return AK_OP_NOT_EQUAL;
        case E_MI_GFX_ARGB_OP_EQUAL:
            return ACK_OP_EQUAL;
        case E_MI_GFX_ARGB_OP_NOT_EQUAL:
            return ACK_OP_NOT_EQUAL;
        default:
            DBG_INFO(__LINE__, "Unsupported op %d\n", eCKeyOp);
            return CK_OP_EQUAL;
    }
}

/* the keys of the last BitBlit stay on until they are taken off */
static void _MI_GFX_ColorKeysOff(void)
{
    GFX_RgbColor stColor = {0};

    MApi_GFX_SetSrcColorKey(FALSE, ACK_OP_EQUAL, GFX_FMT_ARGB8888, &stColor, &stColor);
    MApi_GFX_SetDstColorKey(FALSE, ACK_OP_EQUAL, GFX_FMT_ARGB8888, &stColor, &stColor);
}

static MI_S32 _MI_GFX_IMPL_GetCapability(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    handle.OnPrintOut(handle, "\n-----------------------------------------Gfx Dev Attr---------------------------------------\n");
    handle.OnPrintOut(handle, "%9s%16s%21s%22s%23s%21s%21s\n", "InitCnt", "Thresholdvalue", "QuickFillColorFormt", "BitblitSrcColorFormt", "BitblitDstColorFormt",
                       "ARGB1555AlphaValue", "ScalingCoefficient");
    handle.OnPrintOut(handle, "%9d", _stGfxMgr.u8InitCnt);
    handle.OnPrintOut(handle, "%16d", _stGfxMgr.u8Thresholdvalue);
    handle.OnPrintOut(handle, "%21d", stGfxColorFormt.QuickFillColorFormt);
    handle.OnPrintOut(handle, "%22d", stGfxColorFormt.BitblitSrcColorFormt);
    handle.OnPrintOut(handle, "%23d", stGfxColorFormt.BitblitDstColorFormt);
    handle.OnPrintOut(handle, "%21d", _stGfxMgr.u8ARGB1555AlphaValue);
    handle.OnPrintOut(handle, "%21d\n", _stGfxMgr.u16ScalingCoefficient);

    return MI_SUCCESS;
}

static MI_S32 _MI_GFX_IMPL_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevID, void *pUsrData)
{
    _MI_GFX_IMPL_GetCapability(handle, u32DevID, 0, NULL, pUsrData);

    return MI_SUCCESS;
}

static MI_U32 MI_Moduledev_RegisterDev(void)
{
    mi_sys_ModuleDevInfo_t stModInfo;
    mi_sys_ModuleDevProcfsOps_t pstModuleProcfsOps;

    printk("\033[1;33m MI_Moduledev_RegisterDev \033[0m \n");

    memset(&stModInfo, 0, sizeof(stModInfo));
    stModInfo.eModuleId = E_MI_MODULE_ID_GFX;
    stModInfo.u32DevId = 0;
    stModInfo.u32DevChnNum = 0;
    stModInfo.u32DevInputPortNum = 0;
    stModInfo.u32DevOutputPortNum = 0;
    stModInfo.u32DevPassNum = 0;

    memset(&pstModuleProcfsOps, 0, sizeof(pstModuleProcfsOps));
    pstModuleProcfsOps.OnDumpInputPortAttr = NULL;
    pstModuleProcfsOps.OnDumpOutPortAttr = NULL;
    pstModuleProcfsOps.OnDumpDevAttr = _MI_GFX_IMPL_OnDumpDevAttr;
    pstModuleProcfsOps.OnDumpChannelAttr = NULL;
    pstModuleProcfsOps.OnHelp = NULL;

    gGfxDevHdl = mi_sys_RegisterDev(&stModInfo, NULL, &pstModuleProcfsOps, MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
    if (!gGfxDevHdl)
    {
        DBG_EXIT_ERR(251, "mi_sys_RegisterDev error.\n");
        return E_MI_ERR_FAILED;
    }
    DBG_INFO(253, "gGfxDevHdl = %p.\n", gGfxDevHdl);
    mi_sys_RegistCommand((MI_U8 *)"getcap", 0, _MI_GFX_IMPL_GetCapability, gGfxDevHdl);

    return 0;
}

static MI_S32 _MI_GFX_SetBitBlitOption(MI_GFX_Opt_t *pstBlitOpt, MI_GFX_ColorFmt_e eSrcFmt, MI_GFX_ColorFmt_e eDstFmt)
{
    MI_U16 u16DfbFlag;
    GFX_Buffer_Format u8SrcFmt = GFX_FMT_ARGB8888;
    GFX_Buffer_Format u8DstFmt = GFX_FMT_ARGB8888;
    GFX_RgbColor stColorkeySrcStart = {0};
    GFX_RgbColor stColorkeySrcEnd = {0};
    GFX_RgbColor stColorkeyDstStart = {0};
    GFX_RgbColor stColorkeyDstEnd = {0};
    GFX_DFBBldOP eSrcDfbBldOp = _MI_GFX_GetDfbBlendMode(pstBlitOpt->eSrcDfbBldOp);
    GFX_DFBBldOP eDstDfbBldOp = _MI_GFX_GetDfbBlendMode(pstBlitOpt->eDstDfbBldOp);

    _MI_GFX_ColorKeysOff();
    if (pstBlitOpt->stSrcColorKeyInfo.bEnColorKey == TRUE)
    {
        u8SrcFmt = _MI_GFX_MappingColorFmt(pstBlitOpt->stSrcColorKeyInfo.eCKeyFmt);
        MI_GFX_U32_TO_COLOR(stColorkeySrcStart, pstBlitOpt->stSrcColorKeyInfo.stCKeyVal.u32ColorStart);
        MI_GFX_U32_TO_COLOR(stColorkeySrcEnd, pstBlitOpt->stSrcColorKeyInfo.stCKeyVal.u32ColorEnd);
        MApi_GFX_SetSrcColorKey(TRUE, _MI_GFX_GetColorKeyMode(pstBlitOpt->stSrcColorKeyInfo.eCKeyOp), u8SrcFmt,
                               &stColorkeySrcStart, &stColorkeySrcEnd);
    }

    if (pstBlitOpt->stDstColorKeyInfo.bEnColorKey == TRUE)
    {
        u8DstFmt = _MI_GFX_MappingColorFmt(pstBlitOpt->stDstColorKeyInfo.eCKeyFmt);
        MI_GFX_U32_TO_COLOR(stColorkeyDstStart, pstBlitOpt->stDstColorKeyInfo.stCKeyVal.u32ColorStart);
        MI_GFX_U32_TO_COLOR(stColorkeyDstEnd, pstBlitOpt->stDstColorKeyInfo.stCKeyVal.u32ColorEnd);
        MApi_GFX_SetDstColorKey(TRUE, _MI_GFX_GetColorKeyMode(pstBlitOpt->stDstColorKeyInfo.eCKeyOp), u8DstFmt,
                               &stColorkeyDstStart, &stColorkeyDstEnd);
    }

    if (pstBlitOpt->eSrcDfbBldOp != E_MI_GFX_DFB_BLD_MAX || pstBlitOpt->eDstDfbBldOp != E_MI_GFX_DFB_BLD_MAX)
    {
        GFX_RgbColor stConstColor;

        MApi_GFX_EnableAlphaBlending(TRUE);
        MApi_GFX_SetDFBBldOP(eSrcDfbBldOp, eDstDfbBldOp);
        MApi_GFX_EnableDFBBlending(TRUE);
        MI_GFX_U32_TO_COLOR(stConstColor, pstBlitOpt->u32GlobalSrcConstColor);
        MApi_GFX_SetDFBBldConstColor(stConstColor);

        u16DfbFlag = pstBlitOpt->eDFBBlendFlag & (E_MI_GFX_DFB_BLEND_COLORALPHA | E_MI_GFX_DFB_BLEND_ALPHACHANNEL);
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

    MApi_GFX_SetRotate((GFX_RotateAngle)pstBlitOpt->eRotate);

    return MI_SUCCESS;
}

MI_S32 MI_GFX_IMPL_Open(void)
{
    GFX_Config stGFXcfg;
    MI_S32 s32IrqRet;
    MI_S32 s32Ret;
    MI_BOOL bMmuMma = FALSE;
    const MI_SYSCFG_MmapInfo_t *pstMmapInfo = NULL;

    _stGfxMgr.u8InitCnt++;
    if (_stGfxMgr.bInitFlag)
        return MI_SUCCESS;

    CamOsTcondInit(&g_ge_isr_wait_queue);
    _stGfxMgr.u64Phyaddr = 0;
    memset(&stGFXcfg, 0, sizeof(stGFXcfg));

    mi_sys_IsMmuMma(&bMmuMma);
    if (bMmuMma)
    {
        MDrv_MMU_AddClientId(MI_GFX_MMU_CLIENT_ID);
        MDrv_MMU_Enable(TRUE);
    }

    MI_SYSCFG_GetMmapInfo("E_MMAP_ID_GE_VQ", &pstMmapInfo);
    if (pstMmapInfo)
    {
        DBG_INFO(484, "Main buffer Addr =  0x%x \n", pstMmapInfo->u32Addr);
        DBG_INFO(485, "Main buffer size =  0x%x \n", pstMmapInfo->u32Size);
        DBG_INFO(486, "Main buffer u32Align =  0x%x \n", pstMmapInfo->u32Align);
        DBG_INFO(487, "Main buffer u8MiuNo =  0x%x \n", pstMmapInfo->u8MiuNo);
        stGFXcfg.u32VCmdQAddr = pstMmapInfo->u32Addr;
        stGFXcfg.u32VCmdQSize = pstMmapInfo->u32Size;
        stGFXcfg.u8Miu = pstMmapInfo->u8MiuNo;
    }
    else
    {
        printk("Get GE VQ buffer from mmap.ini Fail, try to alloc from mma\n");
        s32Ret = mi_sys_MMA_Alloc(NULL, (MI_U8 *)"gfx_vq", MI_GFX_VQ_SIZE, &_stGfxMgr.u64Phyaddr);
        if (s32Ret == MI_SUCCESS)
        {
            stGFXcfg.u32VCmdQAddr = _stGfxMgr.u64Phyaddr;
            stGFXcfg.u32VCmdQSize = MI_GFX_VQ_SIZE;
            stGFXcfg.u8Miu = 0;
            DBG_INFO(501, "Get GE VQ buffer from mma Ok.\n");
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
    _stGfxMgr.u8Thresholdvalue = 1;
    MI_Moduledev_RegisterDev();

    supportGE_Int = MApi_GE_SupportInterrupt();
    if (supportGE_Int)
    {
        MAPI_GE_GetIrqNum(&u32GEirqId);
        if (u32GEirqId)
        {
            MApi_GE_EnableInterrupt();
            DBG_INFO(563, "GFX init interrupt mode\n");
            s32IrqRet = request_irq(u32GEirqId, mi_GE_ISR, IRQF_ONESHOT, "mi_GE_ISR", NULL);
            if (s32IrqRet)
                DBG_ERR(567, "request_irq failed. u32IrqId = %u, s32IrqRet = %d.\n\n ", u32GEirqId, s32IrqRet);
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_GFX_IMPL_Close(void)
{
    MI_BOOL bMmuMma = FALSE;

    MI_GFX_CHECK_INIT(581);
    _stGfxMgr.u8InitCnt--;

    if (_stGfxMgr.u8InitCnt == 0)
    {
        if (supportGE_Int && u32GEirqId)
        {
            MApi_GE_DisableInterrupt();
            free_irq(u32GEirqId, NULL);
        }
        /* waits until the engine is idle */
        MApi_GFX_EnableVCmdQueue(FALSE);
        if (_stGfxMgr.u64Phyaddr)
            mi_sys_MMA_Free(_stGfxMgr.u64Phyaddr);
        _stGfxMgr.u64Phyaddr = 0;
        if (gGfxDevHdl)
            mi_sys_UnRegisterDev(gGfxDevHdl);
        gGfxDevHdl = NULL;
        mi_sys_IsMmuMma(&bMmuMma);
        if (bMmuMma)
            MDrv_MMU_RemoveClientId(MI_GFX_MMU_CLIENT_ID);
        _stGfxMgr.bInitFlag = FALSE;
    }

    return MI_SUCCESS;
}

/* the module goes: whoever has it still open */
void MI_GFX_IMPL_DeInit(void)
{
    if (!_stGfxMgr.bInitFlag)
        return;

    _stGfxMgr.u8InitCnt = 1;
    MI_GFX_IMPL_Close();
}

MI_S32 MI_GFX_IMPL_PendingDone(MI_U16 u16TargetFence)
{
    MI_GFX_CHECK_INIT(613);

    return MI_SUCCESS;
}

/* FALSE: no operation has ended for MI_GFX_HANG_MS. Sleeps. */
static MI_BOOL _MI_GFX_WaitTag(MI_U16 u16TagId)
{
    unsigned long start = jiffies;
    MI_U16 u16Last = 0;
    MI_U16 u16Now = 0;

    MApi_GFX_GetTAGID(&u16Last);
    while (!MApi_GE_TagIsFinish(u16TagId))
    {
        if (_mi_time_diff(start, jiffies) > msecs_to_jiffies(MI_GFX_HANG_MS))
            return FALSE;

        /* the interrupt can come just before the wait begins: look again after a slice */
        CamOsTcondTimedWait(&g_ge_isr_wait_queue, MI_GFX_WAIT_SLICE_MS);
        MApi_GFX_GetTAGID(&u16Now);
        if (u16Now != u16Last)
        {
            u16Last = u16Now;
            start = jiffies;
        }
    }

    return TRUE;
}

MI_S32 MI_GFX_IMPL_WaitAllDone(MI_BOOL bWaitAllDone, MI_U16 u16TargetFence, struct mutex *pstMutex)
{
    MI_U16 u16TagId;

    MI_GFX_CHECK_INIT(633);

    if (bWaitAllDone == TRUE)
        u16TagId = MApi_GFX_SetNextTAGID();
    else
        u16TagId = u16TargetFence;

    if (!supportGE_Int)
    {
        MApi_GFX_WaitForTAGID(u16TagId);
        return MI_SUCCESS;
    }

    if (!_MI_GFX_WaitTag(u16TagId))
        return MI_ERR_GFX_DEV_BUSY;

    return MI_SUCCESS;
}

MI_S32 MI_GFX_IMPL_QuickFill(MI_GFX_Surface_t *pstDst, MI_GFX_Rect_t *pstDstRect, MI_U32 u32ColorVal, MI_U16 *pu16Fence)
{
    GFX_RgbColor stColor = {0};
    GFX_RectFillInfo stFillBlk;
    GFX_Point stPiont0, stPiont1;
    GFX_BufferInfo stDstBuff;
    GFX_Result eRet;

    MI_GFX_CHECK_INIT(684);
    MI_GFX_CHECK_POINTER(688, pstDst);
    MI_GFX_CHECK_POINTER(689, pstDstRect);
    MI_GFX_CHECK_POINTER(690, pu16Fence);

    MApi_GFX_EnableAlphaBlending(TRUE);
    MApi_GFX_SetDFBBldOP(GFX_DFB_BLD_OP_ONE, GFX_DFB_BLD_OP_ZERO);
    MApi_GFX_SetDFBBldFlags(0);
    MApi_GFX_EnableDFBBlending(TRUE);
    _MI_GFX_ColorKeysOff();
    MApi_GFX_BeginDraw();
    memset(&stColor, 0, sizeof(stColor));

    MI_GFX_U32_TO_COLOR(stColor, u32ColorVal);
    stPiont0.x = 0;
    stPiont0.y = 0;
    stPiont1.x = pstDst->u32Width ? pstDst->u32Width - 1 : 0;
    stPiont1.y = pstDst->u32Height ? pstDst->u32Height - 1 : 0;
    MApi_GFX_SetClip(&stPiont0, &stPiont1);

    stDstBuff.u32Addr = pstDst->phyAddr;
    stDstBuff.u32Width = pstDst->u32Width;
    stDstBuff.u32Height = pstDst->u32Height;
    stDstBuff.u32Pitch = pstDst->u32Stride;
    stDstBuff.u32ColorFmt = _MI_GFX_MappingColorFmt(pstDst->eColorFmt);
    if (pstDst->eColorFmt == E_MI_GFX_FMT_ARGB1555)
        stDstBuff.u32ColorFmt = GFX_FMT_ARGB1555_DST;
    MApi_GFX_SetDstBufferInfo(&stDstBuff, 0);
    stGfxColorFormt.QuickFillColorFormt = stDstBuff.u32ColorFmt;

    stFillBlk.dstBlock.x = pstDstRect->s32Xpos;
    stFillBlk.dstBlock.y = pstDstRect->s32Ypos;
    stFillBlk.dstBlock.width = pstDstRect->u32Width;
    stFillBlk.dstBlock.height = pstDstRect->u32Height;
    stFillBlk.colorRange.color_s = stColor;
    stFillBlk.colorRange.color_e = stColor;
    stFillBlk.fmt = stDstBuff.u32ColorFmt;
    stFillBlk.flag = 0;
    eRet = MApi_GFX_RectFill(&stFillBlk);
    if (eRet != GFX_SUCCESS)
    {
        DBG_ERR(736, "MApi_GFX_BitBlt Fail rRet :%d \n", eRet);
        MApi_GFX_EndDraw();
        return _MI_GFX_Result(eRet);
    }

    *pu16Fence = MApi_GFX_SetNextTAGID();
    MApi_GFX_EndDraw();

    return MI_SUCCESS;
}

MI_S32 MI_GFX_IMPL_GetAlphaThresholdValue(MI_U8 *pu8ThresholdValue)
{
    MI_GFX_CHECK_INIT(774);
    MI_GFX_CHECK_POINTER(778, pu8ThresholdValue);

    *pu8ThresholdValue = _stGfxMgr.u8Thresholdvalue;

    return MI_SUCCESS;
}

MI_S32 MI_GFX_IMPL_SetAlphaThresholdValue(MI_U8 u8ThresholdValue)
{
    MI_GFX_CHECK_INIT(788);

    if (MApi_GFX_SetAlphaThr_ARGB1555(u8ThresholdValue) != GFX_SUCCESS)
    {
        DBG_WRN(__LINE__, "%s: Failed to set alpha threshold!\n", __FUNCTION__);
        return MI_ERR_GFX_INVALID_PARAM;
    }
    _stGfxMgr.u8Thresholdvalue = u8ThresholdValue;

    return MI_SUCCESS;
}

static MI_S32 _MI_GFX_IMPL_BitBlit(MI_GFX_Surface_t *pstSrc, MI_GFX_Rect_t *pstSrcRect, MI_GFX_Surface_t *pstDst, MI_GFX_Rect_t *pstDstRect,
                                   MI_GFX_Opt_t *pstOpt, MI_BOOL bNearest, MI_U16 *pu16Fence)
{
    GFX_DrawRect stBitBltInfo;
    GFX_BufferInfo stGfxSrcBuf, stGfxDstBuf;
    GFX_Point stPiont0, stPiont1;
    MI_U32 u32DrawFlag;
    GFX_Result eRet;

    MI_GFX_CHECK_INIT(820);
    MI_GFX_CHECK_POINTER(824, pstSrc);
    MI_GFX_CHECK_POINTER(825, pstSrcRect);
    MI_GFX_CHECK_POINTER(826, pstDst);
    MI_GFX_CHECK_POINTER(827, pstDstRect);
    MI_GFX_CHECK_POINTER(828, pstOpt);
    MI_GFX_CHECK_POINTER(829, pu16Fence);

    MApi_GFX_BeginDraw();
    _MI_GFX_SetBitBlitOption(pstOpt, pstSrc->eColorFmt, pstDst->eColorFmt);
    DBG_INFO(838, "_MI_GFX_SetBitBlitOption success\n");

    switch (pstOpt->eMirror)
    {
        case E_MI_GFX_MIRROR_VERTICAL:
            pstSrcRect->s32Ypos += pstSrcRect->u32Height - 1;
            MApi_GFX_SetMirror(FALSE, TRUE);
            break;
        case E_MI_GFX_MIRROR_HORIZONTAL:
            pstSrcRect->s32Xpos += pstSrcRect->u32Width - 1;
            MApi_GFX_SetMirror(TRUE, FALSE);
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
    stGfxSrcBuf.u32Pitch = pstSrc->u32Stride;
    stGfxSrcBuf.u32Width = pstSrc->u32Width;
    stGfxSrcBuf.u32Height = pstSrc->u32Height;
    MApi_GFX_SetSrcBufferInfo(&stGfxSrcBuf, 0);
    stGfxColorFormt.BitblitSrcColorFormt = stGfxSrcBuf.u32ColorFmt;

    stGfxDstBuf.u32ColorFmt = _MI_GFX_MappingColorFmt(pstDst->eColorFmt);
    stGfxDstBuf.u32Addr = pstDst->phyAddr;
    stGfxDstBuf.u32Pitch = pstDst->u32Stride;
    stGfxDstBuf.u32Width = pstDst->u32Width;
    stGfxDstBuf.u32Height = pstDst->u32Height;
    stGfxColorFormt.BitblitDstColorFormt = stGfxDstBuf.u32ColorFmt;
    if (pstDst->eColorFmt == E_MI_GFX_FMT_ARGB1555)
        stGfxDstBuf.u32ColorFmt = GFX_FMT_ARGB1555_DST;
    MApi_GFX_SetDstBufferInfo(&stGfxDstBuf, 0);

    if (pstOpt->stClipRect.s32Xpos || pstOpt->stClipRect.s32Ypos || pstOpt->stClipRect.u32Width || pstOpt->stClipRect.u32Height)
    {
        stPiont0.x = pstOpt->stClipRect.s32Xpos;
        stPiont0.y = pstOpt->stClipRect.s32Ypos;
        stPiont1.x = pstOpt->stClipRect.s32Xpos + pstOpt->stClipRect.u32Width - 1;
        stPiont1.y = pstOpt->stClipRect.s32Ypos + pstOpt->stClipRect.u32Height - 1;
    }
    else
    {
        stPiont0.x = 0;
        stPiont0.y = 0;
        if (pstSrc->u32Width >= pstDst->u32Width)
            stPiont1.x = pstSrc->u32Width - 1;
        else
            stPiont1.x = pstDst->u32Width - 1;
        if (pstSrc->u32Height >= pstDst->u32Height)
            stPiont1.y = pstSrc->u32Height - 1;
        else
            stPiont1.y = pstDst->u32Height - 1;
    }
    /* a turned picture lies elsewhere than its rectangle says: left to the caller */
    if (pstOpt->eRotate == E_MI_GFX_ROTATE_0)
    {
        if (pstDst->u32Width && stPiont1.x >= pstDst->u32Width)
            stPiont1.x = pstDst->u32Width - 1;
        if (pstDst->u32Height && stPiont1.y >= pstDst->u32Height)
            stPiont1.y = pstDst->u32Height - 1;
    }
    MApi_GFX_SetClip(&stPiont0, &stPiont1);

    stBitBltInfo.srcblk.height = pstSrcRect->u32Height;
    stBitBltInfo.srcblk.width = pstSrcRect->u32Width;
    stBitBltInfo.srcblk.x = pstSrcRect->s32Xpos;
    stBitBltInfo.srcblk.y = pstSrcRect->s32Ypos;
    stBitBltInfo.dstblk.height = pstDstRect->u32Height;
    stBitBltInfo.dstblk.width = pstDstRect->u32Width;
    stBitBltInfo.dstblk.x = pstDstRect->s32Xpos;
    stBitBltInfo.dstblk.y = pstDstRect->s32Ypos;
    if (pstSrcRect->u32Width == pstDstRect->u32Width && pstSrcRect->u32Height == pstDstRect->u32Height)
        u32DrawFlag = GFXDRAW_FLAG_DEFAULT;
    else
        u32DrawFlag = GFXDRAW_FLAG_SCALE;

    eRet = MApi_GFX_SetNearestMode(bNearest);
    if (eRet == GFX_SUCCESS)
        eRet = MApi_GFX_BitBlt(&stBitBltInfo, u32DrawFlag);
    if (eRet != GFX_SUCCESS)
    {
        DBG_ERR(948, "MApi_GFX_BitBlt Fail rRet :%d \n", eRet);
        MApi_GFX_EndDraw();
        return _MI_GFX_Result(eRet);
    }

    *pu16Fence = MApi_GFX_SetNextTAGID();
    MApi_GFX_EndDraw();

    return MI_SUCCESS;
}

/* bytes per pixel, 0: the engine cannot scale into this format */
static MI_U32 _MI_GFX_GetScaleBpp(MI_GFX_ColorFmt_e eColorFmt)
{
    switch (eColorFmt)
    {
        case E_MI_GFX_FMT_RGB565:
        case E_MI_GFX_FMT_ARGB1555:
        case E_MI_GFX_FMT_ARGB4444:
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
            return 0;
    }
}

/*
 * The engine does not scale a width down well by more than 4 and up to 5 times:
 * SigmaStar's driver of 2022 first scales it by a little more than 5 into a buffer of
 * its own. *pphyTmp: that buffer, the source is then in it. Without the buffer, or for
 * a format that cannot be scaled into, the picture is drawn in one step.
 */
static MI_S32 _MI_GFX_ScaleInTwoSteps(MI_GFX_Surface_t *pstSrc, MI_GFX_Rect_t *pstSrcRect, MI_GFX_Rect_t *pstDstRect, MI_BOOL bNearest, MI_PHY *pphyTmp)
{
    MI_U32 u32Bpp = _MI_GFX_GetScaleBpp(pstSrc->eColorFmt);
    MI_GFX_Surface_t stTmp;
    MI_GFX_Rect_t stTmpRect = {0};
    MI_GFX_Rect_t stRect = *pstSrcRect;
    MI_GFX_Opt_t stOpt;
    MI_U16 u16Fence = 0;
    MI_S32 s32Ret;

    if (!u32Bpp || pstSrcRect->u32Width > 0xFFFF || pstSrcRect->u32Height > 0xFFFF || !pstSrcRect->u32Height
        || pstSrcRect->u32Width <= (MI_U64)pstDstRect->u32Width * 4 || pstSrcRect->u32Width > (MI_U64)pstDstRect->u32Width * 5)
        return MI_SUCCESS;

    stTmpRect.u32Width = (pstSrcRect->u32Width - 5) / 5;
    if (pstSrc->eColorFmt == E_MI_GFX_FMT_YUV422)
        stTmpRect.u32Width &= ~1;
    stTmpRect.u32Height = pstSrcRect->u32Height;
    if (!stTmpRect.u32Width)
        return MI_SUCCESS;

    stTmp.eColorFmt = pstSrc->eColorFmt;
    stTmp.u32Width = stTmpRect.u32Width;
    stTmp.u32Height = stTmpRect.u32Height;
    stTmp.u32Stride = stTmpRect.u32Width * u32Bpp;
    if (mi_sys_MMA_Alloc(NULL, (MI_U8 *)"gfx_scale", stTmp.u32Stride * stTmp.u32Height, &stTmp.phyAddr) != MI_SUCCESS)
    {
        DBG_WRN(__LINE__, "no memory to scale in two steps\n");
        return MI_SUCCESS;
    }

    memset(&stOpt, 0, sizeof(stOpt));
    stOpt.stClipRect = stTmpRect;
    stOpt.eSrcDfbBldOp = E_MI_GFX_DFB_BLD_ONE;
    stOpt.u32GlobalSrcConstColor = 0xFF000000;
    stOpt.u32GlobalDstConstColor = 0xFF000000;
    s32Ret = _MI_GFX_IMPL_BitBlit(pstSrc, &stRect, &stTmp, &stTmpRect, &stOpt, bNearest, &u16Fence);
    if (s32Ret != MI_SUCCESS)
    {
        mi_sys_MMA_Free(stTmp.phyAddr);
        return MI_SUCCESS;
    }

    s32Ret = MI_GFX_IMPL_WaitAllDone(FALSE, u16Fence, NULL);
    if (s32Ret != MI_SUCCESS)
        return s32Ret; /* the engine may still write there: the buffer is not given back */

    *pstSrc = stTmp;
    *pstSrcRect = stTmpRect;
    *pphyTmp = stTmp.phyAddr;

    return MI_SUCCESS;
}

MI_S32 MI_GFX_IMPL_BitBlit(MI_GFX_Surface_t *pstSrc, MI_GFX_Rect_t *pstSrcRect, MI_GFX_Surface_t *pstDst, MI_GFX_Rect_t *pstDstRect,
                           MI_GFX_Opt_t *pstOpt, MI_BOOL bNearest, MI_U16 *pu16Fence)
{
    MI_PHY phyTmp = 0;
    MI_S32 s32Ret;

    MI_GFX_CHECK_INIT(__LINE__);
    MI_GFX_CHECK_POINTER(__LINE__, pstSrc);
    MI_GFX_CHECK_POINTER(__LINE__, pstSrcRect);
    MI_GFX_CHECK_POINTER(__LINE__, pstDstRect);

    s32Ret = _MI_GFX_ScaleInTwoSteps(pstSrc, pstSrcRect, pstDstRect, bNearest, &phyTmp);
    if (s32Ret != MI_SUCCESS)
        return s32Ret;

    s32Ret = _MI_GFX_IMPL_BitBlit(pstSrc, pstSrcRect, pstDst, pstDstRect, pstOpt, bNearest, pu16Fence);
    if (phyTmp)
    {
        if (s32Ret == MI_SUCCESS)
            s32Ret = MI_GFX_IMPL_WaitAllDone(FALSE, *pu16Fence, NULL);
        if (s32Ret != MI_ERR_GFX_DEV_BUSY)
            mi_sys_MMA_Free(phyTmp);
    }

    return s32Ret;
}

MI_S32 MI_GFX_IMPL_SetPalette(MI_GFX_ColorFmt_e eColorFmt, MI_GFX_PaletteEntry_t *punPalArray, MI_U16 u16PalStart, MI_U16 u16PalEnd)
{
    GFX_Result eRet;

    MI_GFX_CHECK_INIT(__LINE__);

    if (eColorFmt != E_MI_GFX_FMT_I8)
        return MI_ERR_GFX_DRV_NOT_SUPPORT;
    if (u16PalStart > u16PalEnd || u16PalEnd > 255)
        return MI_ERR_GFX_INVALID_PARAM;

    MApi_GFX_BeginDraw();
    eRet = MApi_GFX_SetPaletteOpt((GFX_PaletteEntry *)&punPalArray[u16PalStart], u16PalStart, u16PalEnd);
    MApi_GFX_EndDraw();
    if (eRet != GFX_SUCCESS)
    {
        DBG_ERR(__LINE__, "Fail eRet :%d \n", eRet);
        return _MI_GFX_Result(eRet);
    }

    return MI_SUCCESS;
}

MI_S32 MI_GFX_IMPL_DrawLine(MI_GFX_Surface_t *pstDst, MI_GFX_Line_t *pstLine, MI_U16 *pu16Fence)
{
    GFX_DrawLineInfo stLineInfo;
    GFX_Point stPiont0, stPiont1;
    GFX_BufferInfo stDstBuff;
    GFX_Result eRet;

    MI_GFX_CHECK_INIT(__LINE__);
    MI_GFX_CHECK_POINTER(__LINE__, pstDst);
    MI_GFX_CHECK_POINTER(__LINE__, pstLine);
    MI_GFX_CHECK_POINTER(__LINE__, pu16Fence);

    MApi_GFX_EnableAlphaBlending(TRUE);
    MApi_GFX_SetDFBBldOP(GFX_DFB_BLD_OP_ONE, GFX_DFB_BLD_OP_ZERO);
    MApi_GFX_SetDFBBldFlags(0);
    MApi_GFX_EnableDFBBlending(TRUE);
    _MI_GFX_ColorKeysOff();
    MApi_GFX_BeginDraw();

    MI_GFX_U32_TO_COLOR(stLineInfo.colorRange.color_s, pstLine->u32ColorFrom);
    MI_GFX_U32_TO_COLOR(stLineInfo.colorRange.color_e, pstLine->u32ColorTo);
    stPiont0.x = 0;
    stPiont0.y = 0;
    stPiont1.x = pstDst->u32Width ? pstDst->u32Width - 1 : 0;
    stPiont1.y = pstDst->u32Height ? pstDst->u32Height - 1 : 0;
    MApi_GFX_SetClip(&stPiont0, &stPiont1);

    stDstBuff.u32Addr = pstDst->phyAddr;
    stDstBuff.u32Width = pstDst->u32Width;
    stDstBuff.u32Height = pstDst->u32Height;
    stDstBuff.u32Pitch = pstDst->u32Stride;
    stDstBuff.u32ColorFmt = _MI_GFX_MappingColorFmt(pstDst->eColorFmt);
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
        DBG_ERR(__LINE__, "Fail eRet :%d \n", eRet);
        MApi_GFX_EndDraw();
        return _MI_GFX_Result(eRet);
    }

    *pu16Fence = MApi_GFX_SetNextTAGID();
    MApi_GFX_EndDraw();

    return MI_SUCCESS;
}

MI_S32 MI_GFX_IMPL_GetARGB1555AlphaValue(MI_U8 *pu8Value)
{
    MI_GFX_CHECK_INIT(__LINE__);
    MI_GFX_CHECK_POINTER(__LINE__, pu8Value);

    *pu8Value = _stGfxMgr.u8ARGB1555AlphaValue;

    return MI_SUCCESS;
}

MI_S32 MI_GFX_IMPL_SetARGB1555AlphaValue(MI_U8 u8Value)
{
    MI_GFX_CHECK_INIT(__LINE__);

    if (MApi_GFX_SetAlpha_ARGB1555(u8Value) != GFX_SUCCESS)
    {
        DBG_WRN(__LINE__, "%s: Failed to set ARGB1555 alpha value!\n", __FUNCTION__);
        return MI_ERR_GFX_INVALID_PARAM;
    }
    _stGfxMgr.u8ARGB1555AlphaValue = u8Value;

    return MI_SUCCESS;
}

MI_S32 MI_GFX_IMPL_GetScalingCoefficient(MI_U16 *pu16Coeff)
{
    MI_GFX_CHECK_INIT(__LINE__);
    MI_GFX_CHECK_POINTER(__LINE__, pu16Coeff);

    *pu16Coeff = _stGfxMgr.u16ScalingCoefficient;

    return MI_SUCCESS;
}

MI_S32 MI_GFX_IMPL_SetScalingCoefficient(MI_U16 u16Coeff)
{
    MI_GFX_CHECK_INIT(__LINE__);

    if (!u16Coeff || u16Coeff > 999 || MApi_GFX_SetScallingCoeff(u16Coeff) != GFX_SUCCESS)
    {
        DBG_WRN(__LINE__, "%s: Failed to set scaling coefficient!\n", __FUNCTION__);
        return MI_ERR_GFX_INVALID_PARAM;
    }
    _stGfxMgr.u16ScalingCoefficient = u16Coeff;

    return MI_SUCCESS;
}
