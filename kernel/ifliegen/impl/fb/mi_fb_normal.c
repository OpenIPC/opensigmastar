#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "drv_disp_if.h"
#include "drv_disp_irq.h"
#include "mhal_rgn_datatype.h"
#include "mhal_rgn_internal.h"
#include "mi_common_cjson.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_fb_datatype.h"
#include "mi_fb_impl_datatype.h"
#include "mi_fb_macros.h"
#include "mi_fb_normal.h"
#include "mi_sys_internal.h"

#define MI_FB_VISUAL_TRUECOLOR   2
#define MI_FB_VISUAL_PSEUDOCOLOR 3
#define MI_FB_VISUAL_DIRECTCOLOR 4

#define MI_FB_GOP_NUM_PER_GROUP 8
#define MI_FB_GOP_GROUP_ID(x)   ((x) >> 3)
#define MI_FB_GOP_ID_IN_GRP(x)  ((x) & (MI_FB_GOP_NUM_PER_GROUP - 1))

#define MI_FB_PSEUDO_PALETTE_NUM    16
#define MI_FB_WAIT_VSYNC_MS         100
#define MI_FB_WAIT_TIMING_MS        5000
#define MI_FB_SYNC_THREAD_PRIORITY  50
#define MI_FB_SYNC_THREAD_STACKSIZE 4096
#define MI_FB_SYNC_NAME             "MI_FB_SYNC_DISP"
#define MI_FB_RESERVED_AREA_FREED   0x80000000

#define MHAL_RGN_API() ((MHAL_RGN_InternalApis_t *)MHAL_RGN_GetInternalApis())

#define MI_FB_NORMAL_DEVICE(pstDevice) CAM_OS_CONTAINER_OF(pstDevice, MI_FB_NORMAL_PathDevice_t, stDevice)

#define MI_FB_GET_TARGET_TYPE(u8GopIdx)                                  \
    ({                                                                   \
        MHAL_RGN_TargetType_e eMhalTargetType;                           \
        switch (MI_FB_GOP_ID_IN_GRP(u8GopIdx))                           \
        {                                                                \
            case 0:                                                      \
                eMhalTargetType = E_MHAL_RGN_TARGET_TYPE_DISP_CUR_1;     \
                break;                                                   \
            case 1:                                                      \
                eMhalTargetType = E_MHAL_RGN_TARGET_TYPE_DISP_UI;        \
                break;                                                   \
            case 2:                                                      \
                eMhalTargetType = E_MHAL_RGN_TARGET_TYPE_DISP_CUR_0;     \
                break;                                                   \
            default:                                                     \
                eMhalTargetType = E_MHAL_RGN_TARGET_TYPE_MAX;            \
                break;                                                   \
        }                                                                \
        eMhalTargetType;                                                 \
    })

typedef struct MI_FB_NORMAL_StretchWinInfo_s
{
    MI_U16 u16Xpos;
    MI_U16 u16Ypos;
    MI_U16 u16SrcWidth;
    MI_U16 u16SrcHeight;
    MI_U16 u16DstWidth;
    MI_U16 u16DstHeight;
} MI_FB_NORMAL_StretchWinInfo_t;

typedef struct MI_FB_NORMAL_GwinInfo_s
{
    MI_U32           u32Xpos;
    MI_U32           u32Ypos;
    MI_U32           u32Width;
    MI_U32           u32Height;
    MI_U32           u32DestWidth;
    MI_U32           u32DestHeight;
    MI_U32           u32Pitch;
    MI_PHY           phyAddr;
    MI_FB_ColorFmt_e eClrFmt;
} MI_FB_NORMAL_GwinInfo_t;

typedef struct MI_FB_NORMAL_PathDevice_s
{
    MI_FB_IMPL_Device_t           stDevice;
    MI_U8                         u8GopIdx;
    MI_U8                         u8GwinId;
    MI_FB_NORMAL_StretchWinInfo_t stStretchWinInfo;
    MI_FB_NORMAL_GwinInfo_t       stGwinInfo;
    MI_BOOL                       bSuspend;
} MI_FB_NORMAL_PathDevice_t;

typedef struct MI_FB_NORMAL_HandleDispIsr_s
{
    struct CamOsListHead_t     HandleNode;
    MI_U8                      u8GopGroupId;
    MI_U8                      u8RefCnt;
    MI_U32                     u32IsrNum;
    MI_BOOL                    bDispIsrEn;
    MI_BOOL                    bSyncDispTiming;
    MI_FB_NORMAL_PathDevice_t *pstNormalPathDevice;
    CamOsTsem_t                stSyncTimingSem;
    CamOsAtomic_t              stIsrCnt;
    CamOsCondition_t           stWaitIsrTcond;
    CamOsThread                SyncDispTimingThread;
} MI_FB_NORMAL_HandleDispIsr_t;

typedef struct MI_FB_NORMAL_TimingSyncInfo_s
{
    MI_U32                 u32DevCnt;
    struct CamOsListHead_t HandleDispIsrLink;
    CamOsRwsem_t           stCtxRwSem;
} MI_FB_NORMAL_TimingSyncInfo_t;

MI_FB_NORMAL_TimingSyncInfo_t g_stTimingSyncInfo;
MHAL_RGN_ChipCapOps_t         g_stMhalChipOps;
MI_U32                        g_u32ReservedAreaBusyBitMap;

static MI_S32 _MI_FB_NORMAL_UpdateHwCap(MI_U8 u8GopIdx, MI_FB_IMPL_HwCap_t *pstHwCap)
{
    MHAL_RGN_TargetType_e eMhalTargetType = MI_FB_GET_TARGET_TYPE(u8GopIdx);

    pstHwCap->u16XPosAlign = 1;
    if (g_stMhalChipOps.fpGetGopXPosAlign)
    {
        pstHwCap->u16XPosAlign = g_stMhalChipOps.fpGetGopXPosAlign();
    }
    pstHwCap->u16YPosAlign = 1;
    if (g_stMhalChipOps.fpGetGopYPosAlign)
    {
        pstHwCap->u16YPosAlign = g_stMhalChipOps.fpGetGopYPosAlign();
    }
    pstHwCap->u16WidthAlign = 1;
    if (g_stMhalChipOps.fpGetGopHAlign)
    {
        pstHwCap->u16WidthAlign = g_stMhalChipOps.fpGetGopHAlign(eMhalTargetType);
    }
    pstHwCap->u16HeightAlign = 1;
    if (g_stMhalChipOps.fpGetGopVAlign)
    {
        pstHwCap->u16HeightAlign = g_stMhalChipOps.fpGetGopVAlign(eMhalTargetType);
    }
    pstHwCap->u16PitchAlign = 1;
    if (g_stMhalChipOps.fpGetGopPitchAlign)
    {
        pstHwCap->u16PitchAlign = g_stMhalChipOps.fpGetGopPitchAlign();
    }
    pstHwCap->eScaleUpType = E_MHAL_RGN_SCALEUP_TYPE_MAX;
    if (g_stMhalChipOps.fpGetGopScaleUpType)
    {
        pstHwCap->eScaleUpType = g_stMhalChipOps.fpGetGopScaleUpType(eMhalTargetType);
    }
    pstHwCap->bSupportCompression = FALSE;
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_NORMAL_ConfigDevice(MI_FB_IMPL_Device_t *pstDevice, cJSON *pJson)
{
    MI_U32                     u32SmemLen          = 0;
    MI_FB_NORMAL_PathDevice_t *pstNormalPathDevice = NULL;

    pstNormalPathDevice            = MI_FB_NORMAL_DEVICE(pstDevice);
    pstNormalPathDevice->u8GopIdx  = MI_FB_GET_JSON_INT(pJson, "fb_hwlayer_id", 0);
    pstNormalPathDevice->u8GwinId  = MI_FB_GET_JSON_INT(pJson, "fb_hwwin_id", 0);
    pstDevice->eFbDestDisplayPlane = MI_FB_GET_JSON_INT(pJson, "fb_hwlayer_dst", E_MI_FB_DST_OP0);
    pstDevice->ePixelFmt           = MI_FB_GET_JSON_INT(pJson, "fb_hwwin_format", E_MI_FB_COLOR_FMT_ARGB1555);
    pstDevice->eOutputColorSpace   = MI_FB_GET_JSON_INT(pJson, "fb_hwlayer_outputcolor", E_MI_FB_OUTPUT_RGB);
    pstDevice->stRect.u16Width     = MI_FB_GET_JSON_INT(pJson, "fb_width", 800);
    pstDevice->stRect.u16Height    = MI_FB_GET_JSON_INT(pJson, "fb_height", 600);
    pstDevice->u32ScreenWidth      = MI_FB_GET_JSON_INT(pJson, "fb_timing_width", 800);
    pstDevice->u32ScreenHeight     = MI_FB_GET_JSON_INT(pJson, "fb_timing_height", 600);
    u32SmemLen                     = MI_FB_GET_JSON_INT(pJson, "fb_buffer_len", 937) * 1024;
    if (u32SmemLen == 0)
    {
        DBG_ERR(173, "Key \"fb_buffer_len\" must large than zero.");
        return MI_ERR_SYS_ILLEGAL_PARAM;
    }
    pstDevice->stFixScreenInfo.u32SmemLen = u32SmemLen;
    pstDevice->u32MemLen                  = u32SmemLen;
    g_u32ReservedAreaBusyBitMap |= 1 << pstNormalPathDevice->u8GopIdx;
    pstDevice->u16BitsPerPixel = MI_FB_GET_BPP(pstDevice->ePixelFmt);
    if (pstDevice->u16BitsPerPixel == MI_FB_INVALID_BPP)
    {
        DBG_ERR(188, "Invalid colorfmt");
        return MI_ERR_FB_ILLEGAL_PARAM;
    }
    return _MI_FB_NORMAL_UpdateHwCap(pstNormalPathDevice->u8GopIdx, &pstDevice->stHwCap);
}

static void **gp_gaFbGopInsMap;

static MI_U8 _MI_FB_NORMAL_GetGroupNSizeByIdx(MI_U8 u8GopIdx)
{
    MS_U8 u8GroupNum  = 0;
    MS_U8 u8GroupSize = MI_FB_GOP_NUM_PER_GROUP;

    MI_FB_CHECK_POINTER(229, g_stMhalChipOps.fpGetGopGroupNum, 0);
    u8GroupNum = g_stMhalChipOps.fpGetGopGroupNum(MI_FB_GET_TARGET_TYPE(u8GopIdx));
    return u8GroupNum * u8GroupSize;
}

static void *_MI_FB_NORMAL_GetGopInstance(MI_U8 u8GopIdx)
{
    if (u8GopIdx >= _MI_FB_NORMAL_GetGroupNSizeByIdx(u8GopIdx))
    {
        DBG_ERR(241, "invalid gop idx:%d\n", u8GopIdx);
        return NULL;
    }
    if (!gp_gaFbGopInsMap)
    {
        DBG_ERR(246, "gp_gaFbGopInsMap NULL\n");
        return NULL;
    }
    if (!gp_gaFbGopInsMap[u8GopIdx])
    {
        MHAL_RGN_DevAttr_t    stMhalDevAttr;
        MHAL_RGN_CmdqConfig_t stMhalCmdqCfg;

        stMhalDevAttr.eDevType    = E_MHAL_RGN_DEV_TYPE_GOP;
        stMhalDevAttr.eTargetType = MI_FB_GET_TARGET_TYPE(u8GopIdx);
        stMhalDevAttr.u32Id       = MI_FB_GOP_GROUP_ID(u8GopIdx);
        if (MHAL_RGN_API()->fpCreate(&stMhalDevAttr, &gp_gaFbGopInsMap[u8GopIdx]) != 0)
        {
            DBG_ERR(259, "mhal create gop idx(%d) instance failed", u8GopIdx);
            return NULL;
        }
        CamOsMemset(&stMhalCmdqCfg, 0, sizeof(MHAL_RGN_CmdqConfig_t));
        stMhalCmdqCfg.pstCmdqInf = NULL;
        MHAL_RGN_API()->fpSetCmdq(gp_gaFbGopInsMap[u8GopIdx], &stMhalCmdqCfg);
        MHAL_RGN_API()->fpActive(gp_gaFbGopInsMap[u8GopIdx]);
    }
    return gp_gaFbGopInsMap[u8GopIdx];
}

static MHAL_RGN_GopPixelFormat_e _MI_FB_NORMAL_ConvertToHalPixFmt(MI_FB_ColorFmt_e eColorFmt)
{
    switch (eColorFmt)
    {
        case E_MI_FB_COLOR_FMT_ARGB1555:
            return E_MHAL_GOP_PIXEL_FORMAT_ARGB1555;
        case E_MI_FB_COLOR_FMT_ARGB4444:
            return E_MHAL_GOP_PIXEL_FORMAT_ARGB4444;
        case E_MI_FB_COLOR_FMT_I2:
            return E_MHAL_GOP_PIXEL_FORMAT_I2;
        case E_MI_FB_COLOR_FMT_I4:
            return E_MHAL_GOP_PIXEL_FORMAT_I4;
        case E_MI_FB_COLOR_FMT_I8:
            return E_MHAL_GOP_PIXEL_FORMAT_I8;
        case E_MI_FB_COLOR_FMT_RGB565:
            return E_MHAL_GOP_PIXEL_FORMAT_RGB565;
        case E_MI_FB_COLOR_FMT_ARGB8888:
            return E_MHAL_GOP_PIXEL_FORMAT_ARGB8888;
        default:
            return E_MHAL_GOP_PIXEL_FORMAT_MAX;
    }
}

static void _MI_FB_NORMAL_ClearGopInstance(MI_U8 u8GopIdx)
{
    if (u8GopIdx >= _MI_FB_NORMAL_GetGroupNSizeByIdx(u8GopIdx))
    {
        DBG_ERR(342, "invalid gop idx:%d\n", u8GopIdx);
        return;
    }
    if (gp_gaFbGopInsMap && gp_gaFbGopInsMap[u8GopIdx])
    {
        MHAL_RGN_CmdqConfig_t stMhalCmdqCfg;

        CamOsMemset(&stMhalCmdqCfg, 0, sizeof(MHAL_RGN_CmdqConfig_t));
        stMhalCmdqCfg.pstCmdqInf = NULL;
        MHAL_RGN_API()->fpSetCmdq(gp_gaFbGopInsMap[u8GopIdx], &stMhalCmdqCfg);
        MHAL_RGN_API()->fpProcess(gp_gaFbGopInsMap[u8GopIdx]);
        MHAL_RGN_API()->fpDeactive(gp_gaFbGopInsMap[u8GopIdx]);
        MHAL_RGN_API()->fpDestory(gp_gaFbGopInsMap[u8GopIdx]);
        gp_gaFbGopInsMap[u8GopIdx] = NULL;
    }
}

static void _MI_FB_NORMAL_CalGwinSize(const MI_U32 u32StretchWidth, const MI_U32 u32StretchHeight, const MI_PHY phyAddr, const MI_U32 u32Xpos, const MI_U32 u32Ypos, const MI_FB_IMPL_Buf_t *pstBuf,
                                      MI_FB_NORMAL_GwinInfo_t *pstGwinInfo, const MI_U16 u16Bpp)
{
    MI_BOOL bRightEdge = FALSE, bBottomEdge = FALSE;
    MI_BOOL bNeedCalCrop = FALSE;

    bRightEdge             = u32Xpos + pstBuf->u32Width > u32StretchWidth;
    bBottomEdge            = u32Ypos + pstBuf->u32Height > u32StretchHeight;
    bNeedCalCrop           = bRightEdge || bBottomEdge;
    pstGwinInfo->u32Xpos   = u32Xpos;
    pstGwinInfo->u32Ypos   = u32Ypos;
    pstGwinInfo->u32Width  = pstBuf->u32Width;
    pstGwinInfo->u32Height = pstBuf->u32Height;
    pstGwinInfo->phyAddr   = phyAddr;
    pstGwinInfo->eClrFmt   = pstBuf->eColorFmt;
    pstGwinInfo->u32Pitch  = pstBuf->u32Stride;
    if (!bNeedCalCrop)
    {
        goto CONFIG_GWIN_DST;
    }
    if (bRightEdge)
    {
        pstGwinInfo->u32Width = u32StretchWidth - u32Xpos;
    }
    if (bBottomEdge)
    {
        pstGwinInfo->u32Height = u32StretchHeight - u32Ypos;
    }
CONFIG_GWIN_DST:
    pstGwinInfo->u32DestWidth  = pstGwinInfo->u32Width;
    pstGwinInfo->u32DestHeight = pstGwinInfo->u32Height;
}

static MI_S32 _MI_FB_NORMAL_HalSetDest(MI_U8 u8GopIdx, MI_FB_DstDisplayplane_e eFbDestDisplayPlane)
{
    MHAL_RGN_GopDestConfig_t stMhalGopDestCfg;
    void *                   pFbGopInstance = _MI_FB_NORMAL_GetGopInstance(u8GopIdx);

    if (!pFbGopInstance)
    {
        return MI_ERR_FB_NOT_SUPPORT;
    }
    CamOsMemset(&stMhalGopDestCfg, 0, sizeof(MHAL_RGN_GopDestConfig_t));
    stMhalGopDestCfg.eDestType = eFbDestDisplayPlane == E_MI_FB_DST_OP0 ? E_MHAL_GOP_DST_FRONT : eFbDestDisplayPlane == E_MI_FB_DST_OP1 ? E_MHAL_GOP_DST_BACK : E_MHAL_GOP_DST_MAX;
    if (stMhalGopDestCfg.eDestType == E_MHAL_GOP_DST_MAX)
    {
        DBG_ERR(453, "[gopidx:%d] set gop destination failed, please check config_fb.json\n", u8GopIdx);
        return MI_ERR_FB_ILLEGAL_PARAM;
    }
    MHAL_RGN_API()->fpGopSetDest(pFbGopInstance, &stMhalGopDestCfg);
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_NORMAL_HalSetOutputColorSpace(MI_U8 u8GopIdx, MI_FB_OutputColorSpace_e eOutputClrSpace)
{
    MHAL_RGN_GopOutputFmtConfig_t stMhalOutputFmtCfg;
    void *                        pFbGopInstance = _MI_FB_NORMAL_GetGopInstance(u8GopIdx);

    if (!pFbGopInstance)
    {
        return MI_ERR_FB_NOT_SUPPORT;
    }
    CamOsMemset(&stMhalOutputFmtCfg, 0, sizeof(MHAL_RGN_GopOutputFmtConfig_t));
    stMhalOutputFmtCfg.eFmt = eOutputClrSpace == E_MI_FB_OUTPUT_RGB ? E_MHAL_GOP_OUT_FMT_RGB : E_MHAL_GOP_OUT_FMT_YUV;
    MHAL_RGN_API()->fpGopSetOutputFormat(pFbGopInstance, &stMhalOutputFmtCfg);
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_NORMAL_HalSetColorKey(MI_U8 u8GopIdx, const MI_FB_ColorKey_t *pstClrKey)
{
    MHAL_RGN_GopColorKeyConfig_t stMhalColorKeyCfg;
    void *                       pFbGopInstance = _MI_FB_NORMAL_GetGopInstance(u8GopIdx);

    if (!pFbGopInstance)
    {
        return MI_ERR_FB_NOT_SUPPORT;
    }
    CamOsMemset(&stMhalColorKeyCfg, 0, sizeof(MHAL_RGN_GopColorKeyConfig_t));
    if (!pstClrKey->bKeyEnable)
    {
        stMhalColorKeyCfg.bEn = FALSE;
    }
    else
    {
        stMhalColorKeyCfg.bEn = TRUE;
        stMhalColorKeyCfg.u8R = pstClrKey->u8Red;
        stMhalColorKeyCfg.u8G = pstClrKey->u8Green;
        stMhalColorKeyCfg.u8B = pstClrKey->u8Blue;
    }
    MHAL_RGN_API()->fpGopSetColorKey(pFbGopInstance, &stMhalColorKeyCfg);
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_NORMAL_HalSetPalette(MI_U8 u8GopIdx, MI_FB_IMPL_Device_t *pstDevice, MI_U32 u32Index, MI_U16 u16Transp, MI_U16 u16Red, MI_U16 u16Green, MI_U16 u16Blue)
{
    MHAL_RGN_GopPaletteConfig_t stMhalPaletteCfg;
    MI_FB_VarScreenInfo_t *     pstVarScreenInfo = &pstDevice->stVarScreenInfo;
    void *                      pFbGopInstance   = _MI_FB_NORMAL_GetGopInstance(u8GopIdx);

    if (!pFbGopInstance)
    {
        return MI_ERR_FB_NOT_SUPPORT;
    }
    switch (pstDevice->stFixScreenInfo.u32Visual)
    {
        case MI_FB_VISUAL_TRUECOLOR:
        case MI_FB_VISUAL_DIRECTCOLOR:
            if (u32Index < MI_FB_PSEUDO_PALETTE_NUM)
            {
                u16Transp = u16Transp << pstVarScreenInfo->stBitFieldTransp.u32Offset;
                u16Red    = u16Red << pstVarScreenInfo->stBitFieldRed.u32Offset;
                u16Green  = u16Green << pstVarScreenInfo->stBitFieldGreen.u32Offset;
                u16Blue   = u16Blue << pstVarScreenInfo->stBitFieldBlue.u32Offset;
                CamOsMemset(&stMhalPaletteCfg, 0, sizeof(MHAL_RGN_GopPaletteConfig_t));
                stMhalPaletteCfg.u8Idx       = u32Index;
                stMhalPaletteCfg.stEntry.u8A = u16Transp;
                stMhalPaletteCfg.stEntry.u8R = u16Red;
                stMhalPaletteCfg.stEntry.u8G = u16Green;
                stMhalPaletteCfg.stEntry.u8B = u16Blue;
                MHAL_RGN_API()->fpGopSetPalette(pFbGopInstance, &stMhalPaletteCfg);
                MHAL_RGN_API()->fpProcess(pFbGopInstance);
                pstDevice->u32PseudoPalette[u32Index] = u16Red | u16Green | u16Blue | u16Transp;
            }
            break;
        case MI_FB_VISUAL_PSEUDOCOLOR:
            CamOsMemset(&stMhalPaletteCfg, 0, sizeof(MHAL_RGN_GopPaletteConfig_t));
            stMhalPaletteCfg.u8Idx       = u32Index;
            stMhalPaletteCfg.stEntry.u8A = u16Transp;
            stMhalPaletteCfg.stEntry.u8R = u16Red;
            stMhalPaletteCfg.stEntry.u8G = u16Green;
            stMhalPaletteCfg.stEntry.u8B = u16Blue;
            MHAL_RGN_API()->fpGopSetPalette(pFbGopInstance, &stMhalPaletteCfg);
            MHAL_RGN_API()->fpProcess(pFbGopInstance);
            break;
        default:
            break;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_NORMAL_HalSetAlphaForCur(MI_U8 u8GopIdx, MI_U8 u8GwinId, MI_FB_ColorFmt_e eClrFmt, const MI_FB_GlobalAlpha_t *pstAlpha)
{
    MHAL_RGN_GopGwinAlphaConfig_t         stMhalGwinAlphaCfg;
    MHAL_RGN_GopAlphaZeroOpaqueConfig_t   stMhalAlphaZeroOpaqueCfg;
    MHAL_RGN_GopBlendConfig_t             stMhalBlendCfg;
    MHAL_RGN_GopGwinArgb1555AlphaConfig_t stMhalArgb1555Cfg;
    void *                                pFbGopInstance = _MI_FB_NORMAL_GetGopInstance(u8GopIdx);

    if (!pFbGopInstance)
    {
        return MI_ERR_FB_NOT_SUPPORT;
    }
    CamOsMemset(&stMhalAlphaZeroOpaqueCfg, 0, sizeof(MHAL_RGN_GopAlphaZeroOpaqueConfig_t));
    CamOsMemset(&stMhalGwinAlphaCfg, 0, sizeof(MHAL_RGN_GopGwinAlphaConfig_t));
    CamOsMemset(&stMhalBlendCfg, 0, sizeof(MHAL_RGN_GopBlendConfig_t));
    CamOsMemset(&stMhalArgb1555Cfg, 0, sizeof(MHAL_RGN_GopGwinArgb1555AlphaConfig_t));
    stMhalAlphaZeroOpaqueCfg.bEn          = (pstAlpha->u8AlphaMode & E_MI_FB_ALPHA_INVERT) ? TRUE : FALSE;
    stMhalAlphaZeroOpaqueCfg.bConstAlpha  = (pstAlpha->u8AlphaMode & E_MI_FB_ALPHA_CHANNEL) ? FALSE : TRUE;
    stMhalAlphaZeroOpaqueCfg.ePixelFormat = _MI_FB_NORMAL_ConvertToHalPixFmt(eClrFmt);
    MHAL_RGN_API()->fpGopSetAlphaZeroOpaque(pFbGopInstance, &stMhalAlphaZeroOpaqueCfg);
    stMhalGwinAlphaCfg.u32GwinId = u8GwinId;
    if (pstAlpha->u8AlphaMode & E_MI_FB_ALPHA_CHANNEL)
    {
        stMhalGwinAlphaCfg.eAlphaType      = E_MHAL_GOP_GWIN_ALPHA_PIXEL;
        stMhalGwinAlphaCfg.u8ConstAlphaVal = 0xFF;
    }
    else
    {
        stMhalGwinAlphaCfg.eAlphaType      = E_MHAL_GOP_GWIN_ALPHA_CONSTANT;
        stMhalGwinAlphaCfg.u8ConstAlphaVal = pstAlpha->u8GlobalAlpha;
    }
    MHAL_RGN_API()->fpGopGwinSetAlphaType(pFbGopInstance, &stMhalGwinAlphaCfg);
    if (pstAlpha->u8AlphaMode & E_MI_FB_ALPHA_CHANNEL)
    {
        stMhalArgb1555Cfg.eAlphaType = E_MHAL_GOP_GWIN_ARGB1555_ALPHA0;
        stMhalArgb1555Cfg.u8AlphaVal = pstAlpha->u8Alpha0;
        MHAL_RGN_API()->fpGopSetArgb1555AlphaVal(pFbGopInstance, &stMhalArgb1555Cfg);
        stMhalArgb1555Cfg.eAlphaType = E_MHAL_GOP_GWIN_ARGB1555_ALPHA1;
        stMhalArgb1555Cfg.u8AlphaVal = pstAlpha->u8Alpha1;
        MHAL_RGN_API()->fpGopSetArgb1555AlphaVal(pFbGopInstance, &stMhalArgb1555Cfg);
    }
    if (pstAlpha->u8AlphaMode & E_MI_FB_ALPHA_PREMULTIPLIED)
    {
        stMhalBlendCfg.eBlendType = E_MHAL_GOP_BLEND_SRC_DEST_ALPHA;
        if (pstAlpha->u8AlphaMode & E_MI_FB_ALPHA_PLANE_ALPHA)
        {
            stMhalBlendCfg.eBlendType    = E_MHAL_GOP_BLEND_SRC_PLANE_DEST_ALPHA_PLANE;
            stMhalBlendCfg.u16PlaneAlpha = pstAlpha->u16PlaneAlpha;
        }
    }
    else
    {
        stMhalBlendCfg.eBlendType = E_MHAL_GOP_BLEND_SRC_ALPHA_DEST_ALPHA;
        if (pstAlpha->u8AlphaMode & E_MI_FB_ALPHA_PLANE_ALPHA)
        {
            stMhalBlendCfg.eBlendType    = E_MHAL_GOP_BLEND_SRC_ALPHA_PALNE_DEST_PLANE;
            stMhalBlendCfg.u16PlaneAlpha = pstAlpha->u16PlaneAlpha;
        }
    }
    MHAL_RGN_API()->fpGopSetBlend(pFbGopInstance, &stMhalBlendCfg);
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_NORMAL_HalSetStretchWin(MI_U8 u8GopIdx, MI_FB_NORMAL_StretchWinInfo_t *pstStretchWinInfo)
{
    MHAL_RGN_GopStretchWinConfig_t stMhalStretchWinCfg;
    void *                         pFbGopInstance = _MI_FB_NORMAL_GetGopInstance(u8GopIdx);

    if (!pFbGopInstance)
    {
        return MI_ERR_FB_NOT_SUPPORT;
    }
    CamOsMemset(&stMhalStretchWinCfg, 0, sizeof(MHAL_RGN_GopStretchWinConfig_t));
    stMhalStretchWinCfg.stSrcWinCfg.u32X       = pstStretchWinInfo->u16Xpos;
    stMhalStretchWinCfg.stSrcWinCfg.u32Y       = pstStretchWinInfo->u16Ypos;
    stMhalStretchWinCfg.stSrcWinCfg.u32Width   = pstStretchWinInfo->u16SrcWidth;
    stMhalStretchWinCfg.stSrcWinCfg.u32Height  = pstStretchWinInfo->u16SrcHeight;
    stMhalStretchWinCfg.stDestWinCfg.u32X      = pstStretchWinInfo->u16Xpos;
    stMhalStretchWinCfg.stDestWinCfg.u32Y      = pstStretchWinInfo->u16Ypos;
    stMhalStretchWinCfg.stDestWinCfg.u32Width  = pstStretchWinInfo->u16DstWidth;
    stMhalStretchWinCfg.stDestWinCfg.u32Height = pstStretchWinInfo->u16DstHeight;
    MHAL_RGN_API()->fpGopSetBaseWindow(pFbGopInstance, &stMhalStretchWinCfg);
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_NORMAL_HalSetGwin(MI_U8 u8GopIdx, MI_U8 u8GwinId, MI_FB_NORMAL_GwinInfo_t *pstGwinInfo)
{
    MHAL_RGN_GopGwinPixelFmtConfig_t stMhalGwinPixelFmtCfg;
    MHAL_RGN_GopGwinWinConfig_t      stMhalGwinWinCfg;
    MHAL_RGN_GopGwinBufferConfig_t   stMhalBufferCfg;
    void *                           pFbGopInstance = _MI_FB_NORMAL_GetGopInstance(u8GopIdx);

    if (!pFbGopInstance)
    {
        return MI_ERR_FB_NOT_SUPPORT;
    }
    CamOsMemset(&stMhalGwinPixelFmtCfg, 0, sizeof(MHAL_RGN_GopGwinPixelFmtConfig_t));
    CamOsMemset(&stMhalGwinWinCfg, 0, sizeof(MHAL_RGN_GopGwinWinConfig_t));
    CamOsMemset(&stMhalBufferCfg, 0, sizeof(MHAL_RGN_GopGwinBufferConfig_t));
    stMhalGwinPixelFmtCfg.u32GwinId         = u8GwinId;
    stMhalGwinPixelFmtCfg.ePixelFormat      = _MI_FB_NORMAL_ConvertToHalPixFmt(pstGwinInfo->eClrFmt);
    stMhalGwinWinCfg.u32GwinId              = u8GwinId;
    stMhalGwinWinCfg.u32Stride              = pstGwinInfo->u32Pitch;
    stMhalGwinWinCfg.stWinCfg.u32X          = pstGwinInfo->u32Xpos;
    stMhalGwinWinCfg.stWinCfg.u32Y          = pstGwinInfo->u32Ypos;
    stMhalGwinWinCfg.stWinCfg.u32Width      = pstGwinInfo->u32Width;
    stMhalGwinWinCfg.stWinCfg.u32Height     = pstGwinInfo->u32Height;
    stMhalGwinWinCfg.stDestWinCfg.u32X      = pstGwinInfo->u32Xpos;
    stMhalGwinWinCfg.stDestWinCfg.u32Y      = pstGwinInfo->u32Ypos;
    stMhalGwinWinCfg.stDestWinCfg.u32Width  = pstGwinInfo->u32DestWidth;
    stMhalGwinWinCfg.stDestWinCfg.u32Height = pstGwinInfo->u32DestHeight;
    stMhalBufferCfg.u32GwinId               = u8GwinId;
    stMhalBufferCfg.u16Xoffset              = 0;
    stMhalBufferCfg.phyAddr                 = pstGwinInfo->phyAddr;
    MHAL_RGN_API()->fpGopGwinSetPixelFormat(pFbGopInstance, &stMhalGwinPixelFmtCfg);
    MHAL_RGN_API()->fpGopGwinSetWindow(pFbGopInstance, &stMhalGwinWinCfg);
    MHAL_RGN_API()->fpGopGwinSetBuffer(pFbGopInstance, &stMhalBufferCfg);
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_NORMAL_HalSetGwinOnOff(MI_U8 u8GopIdx, MI_U8 u8GwinId, MI_BOOL bEnable)
{
    MHAL_RGN_GopGwinOnOffConfig_t stMhalGwinOnOffCfg;
    void *                        pFbGopInstance = _MI_FB_NORMAL_GetGopInstance(u8GopIdx);

    if (!pFbGopInstance)
    {
        return MI_ERR_FB_NOT_SUPPORT;
    }
    CamOsMemset(&stMhalGwinOnOffCfg, 0, sizeof(MHAL_RGN_GopGwinOnOffConfig_t));
    stMhalGwinOnOffCfg.u32GwinId = u8GwinId;
    stMhalGwinOnOffCfg.bEn       = bEnable;
    MHAL_RGN_API()->fpGopGwinSetOnOff(pFbGopInstance, &stMhalGwinOnOffCfg);
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_NORMAL_GetDispTimingInfo(MI_U8 u8GopIdx, MHAL_DISP_DisplayInfo_t *pstDisplayInfo)
{
    void *                  pDispCtx = NULL;
    MHAL_DISP_DisplayInfo_t stDisplayInfo;

    CamOsMemset(&stDisplayInfo, 0, sizeof(MHAL_DISP_DisplayInfo_t));
    DRV_DISP_IF_DeviceGetInstance(MI_FB_GOP_GROUP_ID(u8GopIdx), &pDispCtx);
    if (!pDispCtx || DRV_DISP_IF_DeviceGetDisplayInfo(pDispCtx, &stDisplayInfo) != TRUE)
    {
        return MI_ERR_FB_UNEXIST;
    }
    CamOsMemcpy(pstDisplayInfo, &stDisplayInfo, sizeof(MHAL_DISP_DisplayInfo_t));
    return MI_SUCCESS;
}

static void _MI_FB_NORMAL_SharedDispIsrHandler(u32 eIntNum, void *data)
{
    MI_FB_NORMAL_HandleDispIsr_t *pstHandleDispIsr = (MI_FB_NORMAL_HandleDispIsr_t *)data;

    CamOsAtomicIncReturn(&pstHandleDispIsr->stIsrCnt);
    CamOsConditionWakeUpAll(&pstHandleDispIsr->stWaitIsrTcond);
}

static MI_S32 _MI_FB_NORMAL_GetScreenWinSize(MI_U8 u8GopIdx, MI_U32 *pu32ScreenWidth, MI_U32 *pu32ScreenHeight)
{
    MHAL_DISP_DisplayInfo_t stDisplayInfo;

    CamOsMemset(&stDisplayInfo, 0, sizeof(MHAL_DISP_DisplayInfo_t));
    if (_MI_FB_NORMAL_GetDispTimingInfo(u8GopIdx, &stDisplayInfo) != MI_SUCCESS)
    {
        DBG_ERR(894, "[gopidx:%d] get display timing failed\n", u8GopIdx);
        return MI_ERR_FB_BUSY;
    }
    *pu32ScreenWidth  = stDisplayInfo.u16Width;
    *pu32ScreenHeight = stDisplayInfo.u16Height;
    DBG_INFO(899, "Get disp screen size [%d, %d]\n", *pu32ScreenWidth, *pu32ScreenHeight);
    return MI_SUCCESS;
}

static void *_MI_FB_NORMAL_SyncDispTimingThread(void *data)
{
    MI_FB_NORMAL_HandleDispIsr_t * pstHandleDispIsr = (MI_FB_NORMAL_HandleDispIsr_t *)data;
    MI_U8                          u8GopIdx         = 0;
    MI_U32                         u32CurIsrCnt     = 0;
    MHAL_DISP_DisplayInfo_t        stDisplayInfo;
    MI_FB_NORMAL_StretchWinInfo_t *pstStretchWinInfo = NULL;

    while (CamOsThreadShouldStop() != CAM_OS_OK)
    {
        u32CurIsrCnt = CamOsAtomicRead(&pstHandleDispIsr->stIsrCnt);
        CamOsConditionTimedWait(&pstHandleDispIsr->stWaitIsrTcond, u32CurIsrCnt != CamOsAtomicRead(&pstHandleDispIsr->stIsrCnt), MI_FB_WAIT_TIMING_MS);
        u8GopIdx          = pstHandleDispIsr->pstNormalPathDevice->u8GopIdx;
        pstStretchWinInfo = &pstHandleDispIsr->pstNormalPathDevice->stStretchWinInfo;
        CamOsMemset(&stDisplayInfo, 0, sizeof(MHAL_DISP_DisplayInfo_t));
        if (_MI_FB_NORMAL_GetDispTimingInfo(u8GopIdx, &stDisplayInfo) != MI_SUCCESS)
        {
            continue;
        }
        pstHandleDispIsr->pstNormalPathDevice->stDevice.u32ScreenWidth  = stDisplayInfo.u16Width;
        pstHandleDispIsr->pstNormalPathDevice->stDevice.u32ScreenHeight = stDisplayInfo.u16Height;
        CamOsTsemDown(&pstHandleDispIsr->stSyncTimingSem);
        if (pstHandleDispIsr->bSyncDispTiming)
        {
            if (pstStretchWinInfo->u16DstWidth != stDisplayInfo.u16Width || pstStretchWinInfo->u16DstHeight != stDisplayInfo.u16Height)
            {
                pstStretchWinInfo->u16DstWidth  = stDisplayInfo.u16Width;
                pstStretchWinInfo->u16DstHeight = stDisplayInfo.u16Height;
                _MI_FB_NORMAL_HalSetStretchWin(u8GopIdx, pstStretchWinInfo);
            }
        }
        CamOsTsemUp(&pstHandleDispIsr->stSyncTimingSem);
    }
    return NULL;
}

static void _MI_FB_NORMAL_GetDispIsrHandler(MI_U8 u8GopIdx, MI_FB_NORMAL_HandleDispIsr_t **ppstGopHandleDispIsr)
{
    MI_FB_NORMAL_HandleDispIsr_t *pstPosGopHandleDispIsr = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstPosGopHandleDispIsr, &g_stTimingSyncInfo.HandleDispIsrLink, HandleNode)
    {
        if (pstPosGopHandleDispIsr->u8GopGroupId == MI_FB_GOP_GROUP_ID(u8GopIdx))
        {
            *ppstGopHandleDispIsr = pstPosGopHandleDispIsr;
            return;
        }
    }
    *ppstGopHandleDispIsr = NULL;
}

static MI_S32 _MI_FB_NORMAL_CreateDispIsrHandler(MI_FB_NORMAL_PathDevice_t *pstNormalPathDevice)
{
    MI_U8                         u8GopIdx         = pstNormalPathDevice->u8GopIdx;
    MI_U32                        u32DispDevCnt    = 0;
    MI_FB_NORMAL_HandleDispIsr_t *pstHandleDispIsr = NULL;

    pstHandleDispIsr = CamOsMemAlloc(sizeof(MI_FB_NORMAL_HandleDispIsr_t));
    if (!pstHandleDispIsr)
    {
        return MI_ERR_FB_NOMEM;
    }
    CamOsMemset(pstHandleDispIsr, 0, sizeof(MI_FB_NORMAL_HandleDispIsr_t));
    pstHandleDispIsr->u8GopGroupId = MI_FB_GOP_GROUP_ID(u8GopIdx);
    CAM_OS_INIT_LIST_HEAD(&pstHandleDispIsr->HandleNode);
    CamOsTsemInit(&pstHandleDispIsr->stSyncTimingSem, 1);
    CamOsAtomicSet(&pstHandleDispIsr->stIsrCnt, 0);
    CamOsConditionInit(&pstHandleDispIsr->stWaitIsrTcond);
    pstHandleDispIsr->pstNormalPathDevice = pstNormalPathDevice;
    CAM_OS_LIST_ADD_TAIL(&pstHandleDispIsr->HandleNode, &g_stTimingSyncInfo.HandleDispIsrLink);
    pstHandleDispIsr->u8RefCnt++;
    if (DRV_DISP_IF_DeviceGetHwCount(&u32DispDevCnt) == TRUE && pstHandleDispIsr->u8GopGroupId < u32DispDevCnt
        && DRV_DISP_IRQ_GetIsrNumByDevId(pstHandleDispIsr->u8GopGroupId, &pstHandleDispIsr->u32IsrNum) == TRUE)
    {
        if (CamOsIrqRequest(pstHandleDispIsr->u32IsrNum, _MI_FB_NORMAL_SharedDispIsrHandler, MI_FB_SYNC_NAME, pstHandleDispIsr) == CAM_OS_OK)
        {
            CamOsThreadAttrb_t stThreadAttr = {0};

            pstHandleDispIsr->bDispIsrEn      = TRUE;
            pstHandleDispIsr->bSyncDispTiming = TRUE;
            CamOsMemset(&stThreadAttr, 0, sizeof(CamOsThreadAttrb_t));
            stThreadAttr.nPriority  = MI_FB_SYNC_THREAD_PRIORITY;
            stThreadAttr.nStackSize = MI_FB_SYNC_THREAD_STACKSIZE;
            stThreadAttr.szName     = MI_FB_SYNC_NAME;
            CamOsThreadCreate(&pstHandleDispIsr->SyncDispTimingThread, &stThreadAttr, _MI_FB_NORMAL_SyncDispTimingThread, pstHandleDispIsr);
        }
    }
    return MI_SUCCESS;
}

static void _MI_FB_NORMAL_ReleaseDispIsrHandler(MI_U8 u8GopIdx)
{
    MI_FB_NORMAL_HandleDispIsr_t *pstHandleDispIsr = NULL;

    CamOsRwsemDownWrite(&g_stTimingSyncInfo.stCtxRwSem);
    _MI_FB_NORMAL_GetDispIsrHandler(u8GopIdx, &pstHandleDispIsr);
    if (pstHandleDispIsr)
    {
        pstHandleDispIsr->u8RefCnt--;
        if (pstHandleDispIsr->u8RefCnt == 0)
        {
            if (pstHandleDispIsr->bDispIsrEn)
            {
                CamOsThreadStop(pstHandleDispIsr->SyncDispTimingThread);
                CamOsIrqFree(pstHandleDispIsr->u32IsrNum, pstHandleDispIsr);
            }
            CAM_OS_LIST_DEL(&pstHandleDispIsr->HandleNode);
            CamOsConditionDeinit(&pstHandleDispIsr->stWaitIsrTcond);
            CamOsTsemDeinit(&pstHandleDispIsr->stSyncTimingSem);
            CamOsMemRelease(pstHandleDispIsr);
        }
    }
    CamOsRwsemUpWrite(&g_stTimingSyncInfo.stCtxRwSem);
}

static MI_S32 _MI_FB_NORMAL_SyncDispTimingConfig(MI_FB_NORMAL_PathDevice_t *pstNormalPathDevice)
{
    MI_S32                        s32Ret = MI_SUCCESS;
    MHAL_DISP_DisplayInfo_t       stDisplayInfo;
    MI_FB_NORMAL_HandleDispIsr_t *pstHandleDispIsr = NULL;

    CamOsMemset(&stDisplayInfo, 0, sizeof(MHAL_DISP_DisplayInfo_t));
    if (_MI_FB_NORMAL_GetDispTimingInfo(pstNormalPathDevice->u8GopIdx, &stDisplayInfo) == MI_SUCCESS)
    {
        pstNormalPathDevice->stDevice.u32ScreenWidth       = stDisplayInfo.u16Width;
        pstNormalPathDevice->stDevice.u32ScreenHeight      = stDisplayInfo.u16Height;
        pstNormalPathDevice->stStretchWinInfo.u16SrcWidth  = stDisplayInfo.u16Width;
        pstNormalPathDevice->stStretchWinInfo.u16SrcHeight = stDisplayInfo.u16Height;
        pstNormalPathDevice->stStretchWinInfo.u16DstWidth  = stDisplayInfo.u16Width;
        pstNormalPathDevice->stStretchWinInfo.u16DstHeight = stDisplayInfo.u16Height;
    }
    CamOsRwsemDownWrite(&g_stTimingSyncInfo.stCtxRwSem);
    _MI_FB_NORMAL_GetDispIsrHandler(pstNormalPathDevice->u8GopIdx, &pstHandleDispIsr);
    if (!pstHandleDispIsr)
    {
        s32Ret = _MI_FB_NORMAL_CreateDispIsrHandler(pstNormalPathDevice);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1049, "gopidx:%d alloc disp isr handle node failed\n", pstNormalPathDevice->u8GopIdx);
            CamOsRwsemUpWrite(&g_stTimingSyncInfo.stCtxRwSem);
            return s32Ret;
        }
    }
    else
    {
        pstHandleDispIsr->u8RefCnt++;
    }
    CamOsRwsemUpWrite(&g_stTimingSyncInfo.stCtxRwSem);
    return s32Ret;
}

static MI_S32 _MI_FB_NORMAL_UiSetAlpha(MI_FB_IMPL_Device_t *pstDevice, const MI_FB_GlobalAlpha_t *pstAlpha)
{
    MI_FB_NORMAL_PathDevice_t *pstNormalPathDevice = MI_FB_NORMAL_DEVICE(pstDevice);

    MI_FB_CHECK_POINTER(1067, g_stMhalChipOps.fpIsSupportAlpha01, MI_ERR_FB_NULL_PTR);
    if (g_stMhalChipOps.fpIsSupportAlpha01(MI_FB_GET_TARGET_TYPE(pstNormalPathDevice->u8GopIdx)))
    {
        return _MI_FB_NORMAL_HalSetAlphaForCur(pstNormalPathDevice->u8GopIdx, pstNormalPathDevice->u8GwinId, pstDevice->ePixelFmt, pstAlpha);
    }
    DBG_ERR(1082, "Not support UI type gop\n");
    return MI_ERR_FB_NOT_SUPPORT;
}

static MI_S32 _MI_FB_NORMAL_UiCheckWindow(const MI_FB_NORMAL_GwinInfo_t *pstGwinInfo, const MI_FB_IMPL_HwCap_t *pstHwCap)
{
    if (pstGwinInfo->u32Width % pstHwCap->u16WidthAlign)
    {
        DBG_ERR(1092, "width:%d can't align\n", pstGwinInfo->u32Width);
        return MI_ERR_FB_ILLEGAL_PARAM;
    }
    if (pstGwinInfo->u32Height % pstHwCap->u16HeightAlign)
    {
        DBG_ERR(1097, "height:%d can't align\n", pstGwinInfo->u32Height);
        return MI_ERR_FB_ILLEGAL_PARAM;
    }
    if (pstGwinInfo->u32Pitch % pstHwCap->u16PitchAlign)
    {
        DBG_ERR(1102, "pitch:%d can't align\n", pstGwinInfo->u32Pitch);
        return MI_ERR_FB_ILLEGAL_PARAM;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_NORMAL_UiNoScaleUp(MI_FB_Rectangle_t *pstWinRect, MI_FB_NORMAL_PathDevice_t *pstNormalPathDevice, const MI_FB_IMPL_Buf_t *pstBuf, const MI_U32 u32ScreenWidth,
                                        const MI_U32 u32ScreenHeight)
{
    MI_FB_NORMAL_StretchWinInfo_t stStretchWinInfo;
    MI_FB_NORMAL_GwinInfo_t       stGwinInfo;
    MI_FB_IMPL_Buf_t              stBuf;
    MI_PHY                        phyAddr = 0;
    MI_S32                        s32Ret  = MI_SUCCESS;

    if (pstWinRect->u16Width > pstBuf->u32Width || pstWinRect->u16Height > pstBuf->u32Height)
    {
        DBG_ERR(1121, "This GOP not support scale up\n");
        return MI_ERR_FB_NOT_SUPPORT;
    }
    if (pstWinRect->u16Xpos >= u32ScreenWidth || pstWinRect->u16Ypos >= u32ScreenHeight)
    {
        DBG_ERR(__LINE__, "position(%d,%d) is outside the screen(%d,%d)\n", pstWinRect->u16Xpos, pstWinRect->u16Ypos, u32ScreenWidth, u32ScreenHeight);
        return MI_ERR_FB_ILLEGAL_PARAM;
    }
    CamOsMemset(&stGwinInfo, 0, sizeof(MI_FB_NORMAL_GwinInfo_t));
    CamOsMemset(&stStretchWinInfo, 0, sizeof(MI_FB_NORMAL_StretchWinInfo_t));
    CamOsMemcpy(&stBuf, pstBuf, sizeof(MI_FB_IMPL_Buf_t));
    stBuf.u32HotSpotX = 0;
    stBuf.u32HotSpotY = 0;
    phyAddr           = pstNormalPathDevice->stDevice.phyAddr + pstBuf->u32HotSpotY * pstBuf->u32Stride + ((pstBuf->u32HotSpotX * pstNormalPathDevice->stDevice.u16BitsPerPixel) >> 3);
    _MI_FB_NORMAL_CalGwinSize(u32ScreenWidth, u32ScreenHeight, phyAddr, pstWinRect->u16Xpos, pstWinRect->u16Ypos, &stBuf, &stGwinInfo, pstNormalPathDevice->stDevice.u16BitsPerPixel);
    s32Ret = _MI_FB_NORMAL_UiCheckWindow(&stGwinInfo, &pstNormalPathDevice->stDevice.stHwCap);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    stStretchWinInfo.u16SrcWidth = stStretchWinInfo.u16DstWidth = u32ScreenWidth;
    stStretchWinInfo.u16SrcHeight = stStretchWinInfo.u16DstHeight = u32ScreenHeight;
    _MI_FB_NORMAL_HalSetStretchWin(pstNormalPathDevice->u8GopIdx, &stStretchWinInfo);
    _MI_FB_NORMAL_HalSetGwin(pstNormalPathDevice->u8GopIdx, pstNormalPathDevice->u8GwinId, &stGwinInfo);
    CamOsMemcpy(&pstNormalPathDevice->stStretchWinInfo, &stStretchWinInfo, sizeof(MI_FB_NORMAL_StretchWinInfo_t));
    CamOsMemcpy(&pstNormalPathDevice->stGwinInfo, &stGwinInfo, sizeof(MI_FB_NORMAL_GwinInfo_t));
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_NORMAL_UiSetWindow(MI_FB_IMPL_Device_t *pstDevice, MI_FB_Rectangle_t *pstWinRect, const MI_FB_IMPL_Buf_t *pstBuf)
{
    MI_S32                     s32Ret              = MI_SUCCESS;
    MI_FB_NORMAL_PathDevice_t *pstNormalPathDevice = NULL;
    MI_U32                     u32ScreenWidth = 0, u32ScreenHeight = 0;

    pstNormalPathDevice = MI_FB_NORMAL_DEVICE(pstDevice);
    s32Ret              = _MI_FB_NORMAL_GetScreenWinSize(pstNormalPathDevice->u8GopIdx, &u32ScreenWidth, &u32ScreenHeight);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_INFO(1294, "[gopidx:%d] get screen win size failed\n", pstNormalPathDevice->u8GopIdx);
        u32ScreenWidth  = pstDevice->u32ScreenWidth;
        u32ScreenHeight = pstDevice->u32ScreenHeight;
    }
    if (u32ScreenWidth == 0 || u32ScreenHeight == 0)
    {
        DBG_ERR(1300, "[gopidx:%d] screen win size is [%d, %d]\n", pstNormalPathDevice->u8GopIdx, u32ScreenWidth, u32ScreenHeight);
        return MI_ERR_FB_BUSY;
    }
    pstDevice->u32ScreenWidth  = u32ScreenWidth;
    pstDevice->u32ScreenHeight = u32ScreenHeight;
    if (pstWinRect->u16Width > u32ScreenWidth || pstWinRect->u16Height > u32ScreenHeight)
    {
        DBG_ERR(1309, "[gopidx:%d] WinRect size(%d:%d) can't larger than screen size(%d:%d), Reset to screen size !!!\n", pstNormalPathDevice->u8GopIdx, pstWinRect->u16Width, pstWinRect->u16Height,
                u32ScreenWidth, u32ScreenHeight);
        return MI_ERR_FB_ILLEGAL_PARAM;
    }
    return _MI_FB_NORMAL_UiNoScaleUp(pstWinRect, pstNormalPathDevice, pstBuf, u32ScreenWidth, u32ScreenHeight);
}

static MI_S32 _MI_FB_NORMAL_UiSetColorKey(MI_FB_IMPL_Device_t *pstDevice, const MI_FB_ColorKey_t *pstClrKey)
{
    MI_FB_NORMAL_PathDevice_t *pstNormalPathDevice = MI_FB_NORMAL_DEVICE(pstDevice);

    return _MI_FB_NORMAL_HalSetColorKey(pstNormalPathDevice->u8GopIdx, pstClrKey);
}

static MI_S32 _MI_FB_NORMAL_UiSetCmap(MI_FB_IMPL_Device_t *pstDevice, const MI_FB_Cmap_t *pstCmap)
{
    MI_U16                     u16Transp = 0;
    MI_S32                     s32Ret    = MI_SUCCESS;
    MI_U32                     u32Start = pstCmap->u32Start, u32Index;
    MI_U16 *                   pu16Transp = pstCmap->pu16Transp, *pu16Red = pstCmap->pu16Red;
    MI_U16 *                   pu16Green = pstCmap->pu16Green, *pu16Blue = pstCmap->pu16Blue;
    MI_FB_NORMAL_PathDevice_t *pstNormalPathDevice = MI_FB_NORMAL_DEVICE(pstDevice);

    for (u32Index = u32Start; u32Index < u32Start + pstCmap->u32Len; u32Index++)
    {
        MI_U16 u16Red   = *pu16Red++;
        MI_U16 u16Green = *pu16Green++;
        MI_U16 u16Blue  = *pu16Blue++;

        if (pu16Transp)
        {
            u16Transp = *pu16Transp++;
        }
        s32Ret = _MI_FB_NORMAL_HalSetPalette(pstNormalPathDevice->u8GopIdx, pstDevice, u32Index, u16Transp, u16Red, u16Green, u16Blue);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1378, "[gopidx:%d] set cmap failed\n", pstNormalPathDevice->u8GopIdx);
            return s32Ret;
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_NORMAL_UiSetShow(MI_FB_IMPL_Device_t *pstDevice, MI_BOOL bShow)
{
    MI_FB_NORMAL_PathDevice_t *pstNormalPathDevice = MI_FB_NORMAL_DEVICE(pstDevice);

    return _MI_FB_NORMAL_HalSetGwinOnOff(pstNormalPathDevice->u8GopIdx, pstNormalPathDevice->u8GwinId, bShow);
}

static MI_S32 _MI_FB_NORMAL_UiGetScreenSize(MI_FB_IMPL_Device_t *pstDevice, MI_U32 *pu32ScreenWidth, MI_U32 *pu32ScreenHeight)
{
    MI_FB_NORMAL_PathDevice_t *pstNormalPathDevice = MI_FB_NORMAL_DEVICE(pstDevice);

    return _MI_FB_NORMAL_GetScreenWinSize(pstNormalPathDevice->u8GopIdx, pu32ScreenWidth, pu32ScreenHeight);
}

static MI_S32 _MI_FB_NORMAL_UiDumpInfo(MI_FB_IMPL_Device_t *pstDevice, mi_sys_DebugHandle_t handle)
{
    MI_FB_NORMAL_PathDevice_t *    pstNormalPathDevice = MI_FB_NORMAL_DEVICE(pstDevice);
    MI_FB_NORMAL_StretchWinInfo_t *pstStretchWinInfo   = &pstNormalPathDevice->stStretchWinInfo;
    MI_FB_NORMAL_GwinInfo_t *      pstGwinInfo         = &pstNormalPathDevice->stGwinInfo;

    handle.OnPrintOut(handle, "Gop ID=%d\n", pstNormalPathDevice->u8GopIdx);
    handle.OnPrintOut(handle, "Gwin ID=%d\n", pstNormalPathDevice->u8GwinId);
    handle.OnPrintOut(handle, "StretchWindow Info ==>    Pos=[%d, %d]    Src=[%d, %d]    Dst=[%d, %d]\n", pstStretchWinInfo->u16Xpos, pstStretchWinInfo->u16Ypos, pstStretchWinInfo->u16SrcWidth,
                      pstStretchWinInfo->u16SrcHeight, pstStretchWinInfo->u16DstWidth, pstStretchWinInfo->u16DstHeight);
    handle.OnPrintOut(handle, "Gwin Info ==>    Pos=[%d, %d]    src=[%d, %d] dst=[%d, %d]    colorFmt=%d    pitch=%d    phyAddr:0x%llx\n", pstGwinInfo->u32Xpos, pstGwinInfo->u32Ypos,
                      pstGwinInfo->u32Width, pstGwinInfo->u32Height, pstGwinInfo->u32DestWidth, pstGwinInfo->u32DestHeight, pstGwinInfo->eClrFmt, pstGwinInfo->u32Pitch, pstGwinInfo->phyAddr);
    handle.OnPrintOut(handle, "Current timing=[%d, %d]\n", pstDevice->u32ScreenWidth, pstDevice->u32ScreenHeight);
    return MI_SUCCESS;
}

static void _MI_FB_NORMAL_WaitVsync(MI_U8 u8GopIdx)
{
    MI_FB_NORMAL_HandleDispIsr_t *pstHandleDispIsr = NULL;
    MI_U32                        u32CurIsrCnt     = 0;

    CamOsRwsemDownRead(&g_stTimingSyncInfo.stCtxRwSem);
    _MI_FB_NORMAL_GetDispIsrHandler(u8GopIdx, &pstHandleDispIsr);
    if (pstHandleDispIsr)
    {
        u32CurIsrCnt = CamOsAtomicRead(&pstHandleDispIsr->stIsrCnt);
        CamOsConditionTimedWait(&pstHandleDispIsr->stWaitIsrTcond, u32CurIsrCnt != CamOsAtomicRead(&pstHandleDispIsr->stIsrCnt), MI_FB_WAIT_VSYNC_MS);
    }
    CamOsRwsemUpRead(&g_stTimingSyncInfo.stCtxRwSem);
}

static void _MI_FB_NORMAL_UiEndTransaction(MI_FB_IMPL_Device_t *pstDevice)
{
    MI_FB_NORMAL_PathDevice_t *pstNormalPathDevice = MI_FB_NORMAL_DEVICE(pstDevice);
    void *                     pDevCtx             = NULL;
    void *                     pFbGopInstance      = NULL;

    if (!pstDevice->bInitialized)
    {
        DBG_WRN(1458, "please call FBIOPAN_DISPLAY to init framebuffer.");
        return;
    }
    if (pstNormalPathDevice->bSuspend)
    {
        DBG_INFO(1464, "[gopidx:%d] enter suspend status\n", pstNormalPathDevice->u8GopIdx);
        return;
    }
    DRV_DISP_IF_DeviceGetInstance(MI_FB_GOP_GROUP_ID(pstNormalPathDevice->u8GopIdx), &pDevCtx);
    if (!pDevCtx)
    {
        DBG_INFO(1471, "[gopidx:%d] get mhal disp instance failed\n", pstNormalPathDevice->u8GopIdx);
        return;
    }
    pFbGopInstance = _MI_FB_NORMAL_GetGopInstance(pstNormalPathDevice->u8GopIdx);
    if (!pFbGopInstance)
    {
        return;
    }
    MHAL_RGN_API()->fpProcess(pFbGopInstance);
    _MI_FB_NORMAL_WaitVsync(pstNormalPathDevice->u8GopIdx);
}

static void _MI_FB_NORMAL_UiTryReserveMem(MI_FB_IMPL_Device_t *pstDevice, MI_U8 *pu8ReserveMemName)
{
    MI_FB_NORMAL_PathDevice_t *pstNormalPathDevice = MI_FB_NORMAL_DEVICE(pstDevice);

    g_u32ReservedAreaBusyBitMap &= ~(1 << pstNormalPathDevice->u8GopIdx);
    if (g_u32ReservedAreaBusyBitMap == 0)
    {
        g_miSysInternalApis.mi_sys_FreeMmapReservedArea(pu8ReserveMemName);
        g_u32ReservedAreaBusyBitMap |= MI_FB_RESERVED_AREA_FREED;
    }
}

static MI_S32 _MI_FB_NORMAL_SetTimingSyncOnOff(MI_FB_IMPL_Device_t *pstDevice, MI_BOOL bOn)
{
    MI_FB_NORMAL_PathDevice_t *   pstNormalPathDevice = MI_FB_NORMAL_DEVICE(pstDevice);
    MI_FB_NORMAL_HandleDispIsr_t *pstHandleDispIsr    = NULL;

    CamOsRwsemDownRead(&g_stTimingSyncInfo.stCtxRwSem);
    _MI_FB_NORMAL_GetDispIsrHandler(pstNormalPathDevice->u8GopIdx, &pstHandleDispIsr);
    if (pstHandleDispIsr)
    {
        CamOsTsemDown(&pstHandleDispIsr->stSyncTimingSem);
        pstHandleDispIsr->bSyncDispTiming = bOn;
        CamOsTsemUp(&pstHandleDispIsr->stSyncTimingSem);
    }
    CamOsRwsemUpRead(&g_stTimingSyncInfo.stCtxRwSem);
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_NORMAL_Resume(MI_FB_IMPL_Device_t *pstDevice)
{
    MI_FB_NORMAL_PathDevice_t *pstNormalPathDevice = MI_FB_NORMAL_DEVICE(pstDevice);
    void *                     pFbGopInstance      = _MI_FB_NORMAL_GetGopInstance(pstNormalPathDevice->u8GopIdx);

    if (!pFbGopInstance)
    {
        return MI_ERR_FB_UNEXIST;
    }
    _MI_FB_NORMAL_UiSetShow(pstDevice, TRUE);
    MHAL_RGN_API()->fpResume(pFbGopInstance);
    _MI_FB_NORMAL_UiSetShow(pstDevice, pstDevice->bShown);
    MHAL_RGN_API()->fpProcess(pFbGopInstance);
    _MI_FB_NORMAL_WaitVsync(pstNormalPathDevice->u8GopIdx);
    pstNormalPathDevice->bSuspend = FALSE;
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_NORMAL_Suspend(MI_FB_IMPL_Device_t *pstDevice)
{
    MI_FB_NORMAL_PathDevice_t *pstNormalPathDevice = MI_FB_NORMAL_DEVICE(pstDevice);
    void *                     pFbGopInstance      = _MI_FB_NORMAL_GetGopInstance(pstNormalPathDevice->u8GopIdx);

    if (!pFbGopInstance)
    {
        return MI_ERR_FB_UNEXIST;
    }
    pstNormalPathDevice->bSuspend = TRUE;
    _MI_FB_NORMAL_UiSetShow(pstDevice, FALSE);
    MHAL_RGN_API()->fpProcess(pFbGopInstance);
    _MI_FB_NORMAL_WaitVsync(pstNormalPathDevice->u8GopIdx);
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_NORMAL_UiInit(MI_FB_IMPL_Device_t *pstDevice)
{
    MI_S32                     s32Ret              = MI_SUCCESS;
    MI_FB_NORMAL_PathDevice_t *pstNormalPathDevice = NULL;
    MI_FB_VarScreenInfo_t *    pstVarScreenInfo    = &pstDevice->stVarScreenInfo;
    MI_FB_IMPL_Buf_t           stBuf;

    pstNormalPathDevice = MI_FB_NORMAL_DEVICE(pstDevice);
    s32Ret              = _MI_FB_NORMAL_SyncDispTimingConfig(pstNormalPathDevice);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1585, "sync disp timing config failed\n");
        return s32Ret;
    }
    if (pstDevice->stRect.u16Width > pstDevice->u32ScreenWidth || pstDevice->stRect.u16Height > pstDevice->u32ScreenHeight)
    {
        MI_U16 u16Bpp = 0;

        DBG_WRN(1592, "[gopidx:%d] WinRect size(%d:%d) larger than screen size(%d:%d), reset WinRect size to screen size\n", pstNormalPathDevice->u8GopIdx, pstDevice->stRect.u16Width,
                pstDevice->stRect.u16Height, pstDevice->u32ScreenWidth, pstDevice->u32ScreenHeight);
        u16Bpp                                   = MI_FB_GET_BPP(pstDevice->ePixelFmt);
        pstDevice->stRect.u16Xpos                = 0;
        pstDevice->stRect.u16Ypos                = 0;
        pstDevice->stRect.u16Width               = pstDevice->u32ScreenWidth;
        pstDevice->stRect.u16Height              = pstDevice->u32ScreenHeight;
        pstVarScreenInfo->u32Xres                = pstDevice->u32ScreenWidth;
        pstVarScreenInfo->u32Yres                = pstDevice->u32ScreenHeight;
        pstVarScreenInfo->u32Xres_virtual        = MI_FB_ALIGN_UP(pstVarScreenInfo->u32Xres, pstDevice->stFixScreenInfo.u16XpanStep);
        pstDevice->stFixScreenInfo.u32LineLength = MI_FB_ALIGN_UP((pstVarScreenInfo->u32Xres_virtual * u16Bpp) >> 3, pstDevice->stHwCap.u16PitchAlign);
        pstVarScreenInfo->u32Yres_virtual        = pstDevice->stFixScreenInfo.u32SmemLen / pstDevice->stFixScreenInfo.u32LineLength;
    }
    s32Ret = _MI_FB_NORMAL_HalSetDest(pstNormalPathDevice->u8GopIdx, pstDevice->eFbDestDisplayPlane);
    s32Ret |= _MI_FB_NORMAL_HalSetOutputColorSpace(pstNormalPathDevice->u8GopIdx, pstDevice->eOutputColorSpace);
    s32Ret |= _MI_FB_NORMAL_HalSetColorKey(pstNormalPathDevice->u8GopIdx, &pstDevice->stClrKey);
    s32Ret |= _MI_FB_NORMAL_UiSetAlpha(pstDevice, &pstDevice->stAlpha);
    CamOsMemset(&stBuf, 0, sizeof(MI_FB_IMPL_Buf_t));
    stBuf.eColorFmt   = pstDevice->ePixelFmt;
    stBuf.u32HotSpotX = 0;
    stBuf.u32HotSpotY = 0;
    stBuf.u32Width    = pstVarScreenInfo->u32Xres;
    stBuf.u32Height   = pstVarScreenInfo->u32Yres;
    stBuf.u32Stride   = pstDevice->stFixScreenInfo.u32LineLength;
    s32Ret |= _MI_FB_NORMAL_UiSetWindow(pstDevice, &pstDevice->stRect, &stBuf);
    pstDevice->bShown = TRUE;
    s32Ret |= _MI_FB_NORMAL_UiSetShow(pstDevice, TRUE);
    if (s32Ret != MI_SUCCESS)
    {
        _MI_FB_NORMAL_ReleaseDispIsrHandler(pstNormalPathDevice->u8GopIdx);
        _MI_FB_NORMAL_ClearGopInstance(pstNormalPathDevice->u8GopIdx);
    }
    return s32Ret;
}

static MI_S32 _MI_FB_NORMAL_UiDeinit(MI_FB_IMPL_Device_t *pstDevice)
{
    MI_S32                     s32Ret              = MI_SUCCESS;
    MI_FB_NORMAL_PathDevice_t *pstNormalPathDevice = MI_FB_NORMAL_DEVICE(pstDevice);

    s32Ret = _MI_FB_NORMAL_UiSetShow(pstDevice, FALSE);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    _MI_FB_NORMAL_UiEndTransaction(pstDevice);
    if (pstDevice->bInitialized)
    {
        _MI_FB_NORMAL_ReleaseDispIsrHandler(pstNormalPathDevice->u8GopIdx);
    }
    _MI_FB_NORMAL_ClearGopInstance(pstNormalPathDevice->u8GopIdx);
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_NORMAL_GetDeviceOps(MI_FB_IMPL_DeviceOps_t *pstDeviceOps)
{
    pstDeviceOps->fpConfig             = _MI_FB_NORMAL_ConfigDevice;
    pstDeviceOps->fpInit               = _MI_FB_NORMAL_UiInit;
    pstDeviceOps->fpDeinit             = _MI_FB_NORMAL_UiDeinit;
    pstDeviceOps->fpEndTransaction     = _MI_FB_NORMAL_UiEndTransaction;
    pstDeviceOps->fpTryReserveMem      = _MI_FB_NORMAL_UiTryReserveMem;
    pstDeviceOps->fpSetWindow          = _MI_FB_NORMAL_UiSetWindow;
    pstDeviceOps->fpSetCmap            = _MI_FB_NORMAL_UiSetCmap;
    pstDeviceOps->fpSetShow            = _MI_FB_NORMAL_UiSetShow;
    pstDeviceOps->fpSetAlpha           = _MI_FB_NORMAL_UiSetAlpha;
    pstDeviceOps->fpSetColorKey        = _MI_FB_NORMAL_UiSetColorKey;
    pstDeviceOps->fpGetScreenSize      = _MI_FB_NORMAL_UiGetScreenSize;
    pstDeviceOps->fpDumpPathInfo       = _MI_FB_NORMAL_UiDumpInfo;
    pstDeviceOps->fpSetTimingSyncOnOff = _MI_FB_NORMAL_SetTimingSyncOnOff;
    pstDeviceOps->fpResume             = _MI_FB_NORMAL_Resume;
    pstDeviceOps->fpSuspend            = _MI_FB_NORMAL_Suspend;
    return MI_SUCCESS;
}

MI_FB_IMPL_Device_t *MI_FB_NORMAL_CreateDevice(MI_BOOL bSupportCursor)
{
    MI_FB_NORMAL_PathDevice_t *pstNormalPathDevice = NULL;
    MI_U8                      u8GroupNSize        = MI_FB_GOP_NUM_PER_GROUP;

    pstNormalPathDevice = CamOsMemAlloc(sizeof(MI_FB_NORMAL_PathDevice_t));
    if (!pstNormalPathDevice)
    {
        return NULL;
    }
    if (g_stTimingSyncInfo.u32DevCnt == 0)
    {
        MHAL_RGN_API()->fpGetChipCapOps(&g_stMhalChipOps);
        CamOsRwsemInit(&g_stTimingSyncInfo.stCtxRwSem);
        CAM_OS_INIT_LIST_HEAD(&g_stTimingSyncInfo.HandleDispIsrLink);
    }
    g_stTimingSyncInfo.u32DevCnt++;
    CamOsMemset(pstNormalPathDevice, 0, sizeof(MI_FB_NORMAL_PathDevice_t));
    _MI_FB_NORMAL_GetDeviceOps(&pstNormalPathDevice->stDevice.stDeviceOps);
    if (!gp_gaFbGopInsMap)
    {
        gp_gaFbGopInsMap = CamOsMemAlloc(u8GroupNSize * sizeof(void *));
    }
    return &pstNormalPathDevice->stDevice;
}

MI_S32 MI_FB_NORMAL_DestroyDevice(MI_FB_IMPL_Device_t *pstDevice)
{
    MI_FB_NORMAL_PathDevice_t *pstNormalPathDevice = MI_FB_NORMAL_DEVICE(pstDevice);

    g_stTimingSyncInfo.u32DevCnt--;
    if (g_stTimingSyncInfo.u32DevCnt == 0)
    {
        CamOsRwsemDeinit(&g_stTimingSyncInfo.stCtxRwSem);
        CamOsMemRelease(gp_gaFbGopInsMap);
        gp_gaFbGopInsMap = NULL;
    }
    CamOsMemRelease(pstNormalPathDevice);
    return MI_SUCCESS;
}
