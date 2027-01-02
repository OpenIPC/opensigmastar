#include <linux/mutex.h>
#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/string.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/jiffies.h>
#include <linux/interrupt.h>
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_debug.h"
#include "mi_print.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_divp_datatype.h"
#include "mi_divp_datatype_internal.h"
#include "mhal_divp.h"
#include "mi_divp_impl.h"

#define MI_DIVP_DEV_NUM 1
#define MI_DIVP_SCL_CHN 17 // for mi_divp_EnqueueSclTask and MI_DIVP_StretchBuf
#define MI_DIVP_MAX_SIZE 1920
#define MI_DIVP_MAX_LINE_WIDTH 2688
#define MI_DIVP_MMU_CLIENT_ID0 0x20
#define MI_DIVP_MMU_CLIENT_ID1 0x21
#define MI_DIVP_CAPS_SUPPORT 0x1
#define MI_DIVP_CAPS_REALTIME 0x2
#define MI_DIVP_PROC_CMD_FAILED 0x200
#define MI_DIVP_MULTI_STEP_BUF_SIZE 0x3f480
#define MI_DIVP_STRETCH_TIMEOUT_MS 2000
#define MI_DIVP_PARK_MS 1000
#define MI_DIVP_MAX_INPUT_TASKS 34 // kept frames do not hold up the others

#define DIVP_MIN(type, a, b) ({ type _a = (a); type _b = (b); _a < _b ? _a : _b; })
#define DIVP_MAX(type, a, b) ({ type _a = (a); type _b = (b); _a > _b ? _a : _b; })

#define DIVP_IS_CHN_CREATED(line, chn)                                                   \
    ({                                                                                   \
        MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;                               \
        MI_DIVP_ChnRes_t *pstChnRes = pstDevRes->pastChnRes[chn];                        \
        MI_BOOL bCreated = FALSE;                                                        \
        if (pstChnRes == NULL)                                                           \
            DBG_INFO(line, "chn:%d is not created\n", chn);                              \
        else                                                                             \
            bCreated = TRUE;                                                             \
        bCreated;                                                                        \
    })

#define DIVP_CHECK_CHNID(line, chn)                                                      \
    do                                                                                   \
    {                                                                                    \
        if ((MI_U32)(chn) >= MI_DIVP_MAX_CHN_NUM)                               \
        {                                                                                \
            DBG_ERR(line, "DivpChn is invalid! DivpChn = %u.\n", chn);                   \
            return MI_DIVP_ERR_INVALID_CHNID;                                            \
        }                                                                                \
    } while (0)

#define DIVP_CHECK_POINTER(line, p)                                                      \
    do                                                                                   \
    {                                                                                    \
        if ((p) == NULL)                                                                 \
        {                                                                                \
            DBG_ERR(line, "Invalid parameter! NULL pointer.\n");                         \
            return MI_DIVP_ERR_NULL_PTR;                                                 \
        }                                                                                \
    } while (0)

#define DIVP_WAIT_EVENT(cond, ms)                                                        \
    do                                                                                   \
    {                                                                                    \
        MI_U32 u32BegTick = jiffies, u32CurTick;                                         \
        while (!(cond))                                                                  \
        {                                                                                \
            CamOsTcondTimedWait(&_stModRes.stDevRes.TaskWaitCond, ms);                   \
            u32CurTick = jiffies;                                                        \
            if (_mi_time_diff(u32BegTick, u32CurTick) > msecs_to_jiffies(ms))            \
                break;                                                                   \
        }                                                                                \
    } while (0)

#define DIVP_TRACE(fmt, args...)                                                         \
    do                                                                                   \
    {                                                                                    \
        if (_bDivpTrace)                                                                 \
            CamOsPrintf(KERN_DEBUG "[%s] " fmt, __FUNCTION__, ##args);                   \
    } while (0)

#define DIVP_ATTR_FMT "DivpChn = %d, bHorMirror = %d, bVerMirror = %d, eDiType = %d, eRotateType = %d, eTnrLevel = %d, \n  u32MaxWidth = %u, u32MaxHeight = %u, crop(x, y, w, h) = (%u, %u, %u, %u). \n"
#define DIVP_ATTR_ARGS(chn, p)                                                           \
    chn, (p)->bHorMirror, (p)->bVerMirror, (p)->eDiType, (p)->eRotateType, (p)->eTnrLevel, \
        (p)->u32MaxWidth, (p)->u32MaxHeight, (p)->stCropRect.u16X, (p)->stCropRect.u16Y, \
        (p)->stCropRect.u16Width, (p)->stCropRect.u16Height

typedef struct
{
    MHAL_DIVP_InputInfo_t stInputInfo;
    MHAL_DIVP_OutPutInfo_t stOutputInfo;
    MI_BOOL bNeedMultiStepScaling;
} MI_DIVP_MultiStepScalingTask_t;

/* MI_DIVP_RefreshChn: from its first call on, a channel keeps its last input
 * frame until the next one comes, to scale it again on request. mi_sys warns
 * about tasks older than two seconds, so the frame goes back to its queue once
 * a second and is taken again without work for the hardware (bPark). */
typedef struct
{
    MI_BOOL bUsed;
    MI_BOOL bStarted;
    MI_BOOL bRequest;
    MI_BOOL bPark;
    mi_sys_ChnInputTaskInfo_t *pstLastTask;
    MI_SYS_BufInfo_t *pstBuf;
} MI_DIVP_Refresh_t;

struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *proc_dir_entry);
int MDrv_MMU_Enable(unsigned char bEnable);
int MDrv_MMU_AddClientId(unsigned short u16ClientId);
int MDrv_MMU_RemoveClientId(unsigned short u16ClientId);

static MI_DIVP_ModRes_t _stModRes;
MI_DIVP_ProcDebugInfo_t gstProcDebugInfo;

static bool EnMultiStepScaling;
module_param(EnMultiStepScaling, bool, 0644);
MODULE_PARM_DESC(EnMultiStepScaling, "enable/disable multi step scaling func");
static unsigned int thread_priority;
module_param(thread_priority, int, 0644);
MODULE_PARM_DESC(thread_priority, "set divp work thread priority");
DIVP_Scaling_Task_t *_gpstDivpScalingPendingTask;
static MI_DIVP_Refresh_t _astRefresh[MI_DIVP_MAX_CHN_NUM];
static MI_BOOL _bDivpTrace;

/* Input widths the block does not take; the next multiple of 16 is used. */
static const MI_U16 _au16BadInputWidth[] = {
    1072, 1136, 1168, 1264, 1328, 1424, 1552, 1616, 1648, 1712, 1744, 1808,
    2032, 2096, 2192, 2224, 2384, 2416, 2512, 2608, 2672, 2768, 2864, 2896,
    3056, 3088, 3152, 3184, 3376, 3568, 3632, 3664, 3728, 3824,
};

/* the reports in /proc read a channel's state while another program can destroy the channel */
static DEFINE_MUTEX(_stChnResMutex);

static void _MI_DIVP_FreeChnRes(MI_DIVP_DevRes_t *pstDevRes, MI_U32 u32ChnId)
{
    MI_DIVP_ChnRes_t *pstChnRes;

    mutex_lock(&_stChnResMutex);
    pstChnRes = pstDevRes->pastChnRes[u32ChnId];
    pstDevRes->pastChnRes[u32ChnId] = NULL;
    mutex_unlock(&_stChnResMutex);
    CamOsMemCacheFree(&pstDevRes->ChnResCachep, pstChnRes);
}

static MI_U16 _MI_DIVP_GoodInputWidth(MI_U16 u16Width)
{
    MI_U32 i;

    u16Width = ALIGN(u16Width, 16);
    for (i = 0; i < ARRAY_SIZE(_au16BadInputWidth); i++)
    {
        if (_au16BadInputWidth[i] == u16Width)
            return u16Width + 16;
    }

    return u16Width;
}

static inline MI_BOOL _MI_DIVP_IsFenceLE(MI_U16 u16Fence1, MI_U16 u16Fence2)
{
    if (u16Fence2 < u16Fence1)
        return u16Fence2 + 0x10000U - u16Fence1 <= 0x7fff;

    return (MI_U32)(u16Fence2 - u16Fence1) <= 0x7fff;
}

static inline MHAL_DIVP_DiType_e _MI_DIVP_TransMiDiTypeToHal(MI_DIVP_DiType_e eMiDiType)
{
    MHAL_DIVP_DiType_e eHalDiType = E_MHAL_DIVP_DI_TYPE_OFF;

    switch (eMiDiType)
    {
        case E_MI_DIVP_DI_TYPE_OFF:
            eHalDiType = E_MHAL_DIVP_DI_TYPE_OFF;
            break;
        case E_MI_DIVP_DI_TYPE_2D:
            eHalDiType = E_MHAL_DIVP_DI_TYPE_2D;
            break;
        case E_MI_DIVP_DI_TYPE_3D:
            eHalDiType = E_MHAL_DIVP_DI_TYPE_3D;
            break;
        case E_MI_DIVP_DI_TYPE_NUM:
            eHalDiType = E_MHAL_DIVP_DI_TYPE_NUM;
            break;
        default:
            DBG_ERR(140, " invalid di type = %u.\n", eMiDiType);
            break;
    }

    return eHalDiType;
}

static inline MHAL_DIVP_Rotate_e _MI_DIVP_TransSysRotateToDivpHal(MI_SYS_Rotate_e eSysRotateType)
{
    MHAL_DIVP_Rotate_e eHalRotate = E_MHAL_DIVP_ROTATE_NONE;

    switch (eSysRotateType)
    {
        case E_MI_SYS_ROTATE_NONE:
            eHalRotate = E_MHAL_DIVP_ROTATE_NONE;
            break;
        case E_MI_SYS_ROTATE_90:
            eHalRotate = E_MHAL_DIVP_ROTATE_90;
            break;
        case E_MI_SYS_ROTATE_180:
            eHalRotate = E_MHAL_DIVP_ROTATE_180;
            break;
        case E_MI_SYS_ROTATE_270:
            eHalRotate = E_MHAL_DIVP_ROTATE_270;
            break;
        case E_MI_SYS_ROTATE_NUM:
            eHalRotate = E_MHAL_DIVP_ROTATE_NUM;
            break;
        default:
            DBG_ERR(175, " invalid rotate type = %u.\n", eSysRotateType);
            break;
    }

    return eHalRotate;
}

static inline MHAL_DIVP_TnrLevel_e _MI_DIVP_TransMiTnrLevelToHal(MI_DIVP_TnrLevel_e eMiTnrLevel)
{
    MHAL_DIVP_TnrLevel_e eHalTnrLvl = E_MHAL_DIVP_TNR_LEVEL_OFF;

    switch (eMiTnrLevel)
    {
        case E_MI_DIVP_TNR_LEVEL_OFF:
            eHalTnrLvl = E_MHAL_DIVP_TNR_LEVEL_OFF;
            break;
        case E_MI_DIVP_TNR_LEVEL_LOW:
            eHalTnrLvl = E_MHAL_DIVP_TNR_LEVEL_LOW;
            break;
        case E_MI_DIVP_TNR_LEVEL_MIDDLE:
            eHalTnrLvl = E_MHAL_DIVP_TNR_LEVEL_MIDDLE;
            break;
        case E_MI_DIVP_TNR_LEVEL_HIGH:
            eHalTnrLvl = E_MHAL_DIVP_TNR_LEVEL_NUM;
            break;
        default:
            DBG_ERR(206, " invalid Tnr level = %u.\n", eMiTnrLevel);
            break;
    }

    return eHalTnrLvl;
}

#define DIVP_PIXEL_CASE(from, to, dst, name) \
    case E_##from##_PIXEL_FRAME_##name:      \
        dst = E_##to##_PIXEL_FRAME_##name;   \
        break

#define DIVP_PIXEL_CASES(from, to, dst)                              \
    DIVP_PIXEL_CASE(from, to, dst, YUV422_YUYV);                     \
    DIVP_PIXEL_CASE(from, to, dst, ARGB8888);                        \
    DIVP_PIXEL_CASE(from, to, dst, ABGR8888);                        \
    DIVP_PIXEL_CASE(from, to, dst, BGRA8888);                        \
    DIVP_PIXEL_CASE(from, to, dst, RGB565);                          \
    DIVP_PIXEL_CASE(from, to, dst, ARGB1555);                        \
    DIVP_PIXEL_CASE(from, to, dst, I2);                              \
    DIVP_PIXEL_CASE(from, to, dst, I4);                              \
    DIVP_PIXEL_CASE(from, to, dst, I8);                              \
    DIVP_PIXEL_CASE(from, to, dst, YUV_SEMIPLANAR_422);              \
    DIVP_PIXEL_CASE(from, to, dst, YUV_SEMIPLANAR_420);              \
    DIVP_PIXEL_CASE(from, to, dst, YUV_MST_420);                     \
    DIVP_PIXEL_CASE(from, to, dst, YC420_MSTTILE1_H264);             \
    DIVP_PIXEL_CASE(from, to, dst, YC420_MSTTILE2_H265);             \
    DIVP_PIXEL_CASE(from, to, dst, YC420_MSTTILE3_H265)

static inline MI_SYS_PixelFormat_e _MI_DIVP_TransDivpHalPixelFormatToSys(MHalPixelFormat_e eHalPxlFmt)
{
    MI_SYS_PixelFormat_e eSysPxlFmt;

    switch (eHalPxlFmt)
    {
        DIVP_PIXEL_CASES(MHAL, MI_SYS, eSysPxlFmt);
        default:
            eSysPxlFmt = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
            break;
    }

    return eSysPxlFmt;
}

static inline MHalPixelFormat_e _MI_DIVP_TransSysPixelFormatToDivpHal(MI_SYS_PixelFormat_e ePixelFormat)
{
    MHalPixelFormat_e eHalPxlFmt;

    switch (ePixelFormat)
    {
        DIVP_PIXEL_CASES(MI_SYS, MHAL, eHalPxlFmt);
        default:
            eHalPxlFmt = E_MHAL_PIXEL_FRAME_FORMAT_MAX;
            break;
    }

    return eHalPxlFmt;
}

static inline MHAL_DIVP_TileMode_e _MI_DIVP_TransSysTileModeToDivpHal(MI_SYS_FrameTileMode_e eTileMode)
{
    MHAL_DIVP_TileMode_e eHalTileMode;

    switch (eTileMode)
    {
        case E_MI_SYS_FRAME_TILE_MODE_NONE:
            eHalTileMode = E_MHAL_DIVP_TILE_MODE_NONE;
            break;
        case E_MI_SYS_FRAME_TILE_MODE_16x16:
            eHalTileMode = E_MHAL_DIVP_TILE_MODE_16x16;
            break;
        case E_MI_SYS_FRAME_TILE_MODE_16x32:
            eHalTileMode = E_MHAL_DIVP_TILE_MODE_16x32;
            break;
        case E_MI_SYS_FRAME_TILE_MODE_32x16:
            eHalTileMode = E_MHAL_DIVP_TILE_MODE_32x16;
            break;
        case E_MI_SYS_FRAME_TILE_MODE_32x32:
            eHalTileMode = E_MHAL_DIVP_TILE_MODE_32x32;
            break;
        default:
            eHalTileMode = E_MHAL_DIVP_TILE_MODE_MAX;
            break;
    }

    return eHalTileMode;
}

static inline MHAL_DIVP_ScanMode_e _MI_DIVP_TransSysScanModeToDivpHal(MI_SYS_FieldType_e eFieldType, MI_SYS_FrameScanMode_e eScanMode)
{
    MHAL_DIVP_ScanMode_e eHalScanmode;

    switch (eScanMode)
    {
        case E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE:
            eHalScanmode = E_MHAL_DIVP_SCAN_MODE_PROGRESSIVE;
            break;
        case E_MI_SYS_FRAME_SCAN_MODE_INTERLACE:
            if (eFieldType == E_MI_SYS_FIELDTYPE_BOTH)
                eHalScanmode = E_MHAL_DIVP_SCAN_MODE_INTERLACE_FRAME;
            else
                eHalScanmode = E_MHAL_DIVP_SCAN_MODE_INTERLACE_FIELD;
            break;
        default:
            eHalScanmode = E_MHAL_DIVP_SCAN_MODE_MAX;
            break;
    }

    return eHalScanmode;
}

static inline MHAL_DIVP_FieldType_e _MI_DIVP_TransSysFieldTypeToDivpHal(MI_SYS_FieldType_e eFieldType)
{
    MHAL_DIVP_FieldType_e eHalFieldType;

    switch (eFieldType)
    {
        case E_MI_SYS_FIELDTYPE_NONE:
            eHalFieldType = E_MHAL_DIVP_FIELD_TYPE_NONE;
            break;
        case E_MI_SYS_FIELDTYPE_TOP:
            eHalFieldType = E_MHAL_DIVP_FIELD_TYPE_TOP;
            break;
        case E_MI_SYS_FIELDTYPE_BOTTOM:
            eHalFieldType = E_MHAL_DIVP_FIELD_TYPE_BOTTOM;
            break;
        case E_MI_SYS_FIELDTYPE_BOTH:
            eHalFieldType = E_MHAL_DIVP_FIELD_TYPE_BOTH;
            break;
        default:
            eHalFieldType = E_MHAL_DIVP_FIELD_TYPE_NUM;
            break;
    }

    return eHalFieldType;
}

static inline MI_S32 _MI_DIVP_DumpFrameInfo(MHAL_DIVP_InputInfo_t *iInfo, MHAL_DIVP_OutPutInfo_t *oInfo)
{
    if (oInfo != NULL)
        DBG_INFO(479, "DivpOutputInfo: u64BufAddr[0](0x%llx) u64BufAddr[1](0x%llx) \
                u64BufAddr[2](0x%llx) u16OutputWidth(%d) u16OutputHeight(%d) \
                u16Stride[0](%d) u16Stride[1](%d) u16Stride[2](%d)\n",
                 oInfo->u64BufAddr[0], oInfo->u64BufAddr[1], oInfo->u64BufAddr[2], oInfo->u16OutputWidth, oInfo->u16OutputHeight,
                 oInfo->u16Stride[0], oInfo->u16Stride[1], oInfo->u16Stride[2]);

    return MI_SUCCESS;
}

static MI_S32 _MI_DIVP_SwCrop(MI_DIVP_ChnRes_t *pstChnRes, MI_BOOL bCompressMode, MHAL_DIVP_InputInfo_t *pstDivpInputInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U16 u16SwCropX_start, u16SwCropY_start, u16SwCropX_end, u16SwCropY_end, u16SwCropW, u16SwCropH;
    MI_U16 u16StartX = 64, u16StartY = 64, u16EndX = 32, u16EndY = 32;

    // Tiles, compressed and rotated pictures need the coarse steps.
    if (!bCompressMode && pstChnRes->stChnAttr.eRotateType == E_MI_SYS_ROTATE_NONE
        && (pstDivpInputInfo->ePxlFmt == E_MHAL_PIXEL_FRAME_YUV422_YUYV || pstDivpInputInfo->ePxlFmt == E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420))
    {
        u16StartX = 32;
        u16EndX = 16;
        u16StartY = u16EndY = pstDivpInputInfo->eScanMode == E_MHAL_DIVP_SCAN_MODE_PROGRESSIVE ? 2 : 4;
    }

    DBG_INFO(492, "bCompressMode = %u, bChnAttrChg = %u.\n", bCompressMode, pstChnRes->bChnAttrChg);
    DBG_INFO(495, "current crop window (%u, %u, %u, %u)\n", pstChnRes->stChnAttr.stCropRect.u16X, pstChnRes->stChnAttr.stCropRect.u16Y,
             pstChnRes->stChnAttr.stCropRect.u16Width, pstChnRes->stChnAttr.stCropRect.u16Height);
    DBG_INFO(498, "original crop window (%u, %u, %u, %u)\n", pstChnRes->stChnAttrOrg.stCropRect.u16X, pstChnRes->stChnAttrOrg.stCropRect.u16Y,
             pstChnRes->stChnAttrOrg.stCropRect.u16Width, pstChnRes->stChnAttrOrg.stCropRect.u16Height);

    if (pstChnRes->stChnAttr.stCropRect.u16X >= u16StartX || pstChnRes->stChnAttr.stCropRect.u16Y >= u16StartY
        || pstDivpInputInfo->u16InputWidth - (pstChnRes->stChnAttr.stCropRect.u16X + pstChnRes->stChnAttr.stCropRect.u16Width) >= u16EndX
        || pstDivpInputInfo->u16InputHeight - (pstChnRes->stChnAttr.stCropRect.u16Y + pstChnRes->stChnAttr.stCropRect.u16Height) >= u16EndY)
    {
        u16SwCropX_start = pstChnRes->stChnAttr.stCropRect.u16X / u16StartX * u16StartX;
        u16SwCropX_end = (pstChnRes->stChnAttr.stCropRect.u16X + pstChnRes->stChnAttr.stCropRect.u16Width + u16EndX - 1) / u16EndX * u16EndX;
        u16SwCropY_start = pstChnRes->stChnAttr.stCropRect.u16Y / u16StartY * u16StartY;
        u16SwCropY_end = (pstChnRes->stChnAttr.stCropRect.u16Y + pstChnRes->stChnAttr.stCropRect.u16Height + u16EndY - 1) / u16EndY * u16EndY;
        u16SwCropW = DIVP_MIN(int, u16SwCropX_end - u16SwCropX_start, pstDivpInputInfo->u16InputWidth - u16SwCropX_start);
        u16SwCropH = DIVP_MIN(int, u16SwCropY_end - u16SwCropY_start, pstDivpInputInfo->u16InputHeight - u16SwCropY_start);

        DBG_INFO(518, "(u16SwCropX_start, u16SwCropY_start, u16SwCropW, u16SwCropH) = (%u, %u, %u, %u)\n",
                 u16SwCropX_start, u16SwCropY_start, u16SwCropW, u16SwCropH);

        if (bCompressMode)
        {
            pstDivpInputInfo->stMfdecInfo.u16StartX += u16SwCropX_start;
            pstDivpInputInfo->stMfdecInfo.u16StartY += u16SwCropY_start;
            pstDivpInputInfo->stMfdecInfo.u16Width = (u16SwCropW + 31) / 32 * 32;
            pstDivpInputInfo->stMfdecInfo.u16Height = u16SwCropH;
        }
        else
        {
            if (pstDivpInputInfo->ePxlFmt == E_MHAL_PIXEL_FRAME_YUV422_YUYV)
            {
                pstDivpInputInfo->u64BufAddr[0] = (MI_S64)pstDivpInputInfo->u64BufAddr[0] + u16SwCropX_start * 2
                                                  + (MI_U64)u16SwCropY_start * pstDivpInputInfo->u16Stride[0];
            }
            else if (pstDivpInputInfo->ePxlFmt == E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420)
            {
                pstDivpInputInfo->u64BufAddr[0] = (MI_S64)pstDivpInputInfo->u64BufAddr[0] + u16SwCropX_start
                                                  + (MI_U64)u16SwCropY_start * pstDivpInputInfo->u16Stride[0];
                pstDivpInputInfo->u64BufAddr[1] = (MI_S64)pstDivpInputInfo->u64BufAddr[1] + u16SwCropX_start
                                                  + (MI_U64)(u16SwCropY_start / 2) * pstDivpInputInfo->u16Stride[1];
            }
            else if (pstDivpInputInfo->ePxlFmt == E_MHAL_PIXEL_FRAME_YC420_MSTTILE1_H264 || pstDivpInputInfo->ePxlFmt == E_MHAL_PIXEL_FRAME_YC420_MSTTILE2_H265
                     || pstDivpInputInfo->ePxlFmt == E_MHAL_PIXEL_FRAME_YC420_MSTTILE3_H265)
            {
                if (pstDivpInputInfo->eTileMode == E_MHAL_DIVP_TILE_MODE_16x32)
                {
                    pstDivpInputInfo->u64BufAddr[0] = (MI_S64)pstDivpInputInfo->u64BufAddr[0] + u16SwCropX_start * 32
                                                  + (MI_U64)u16SwCropY_start * pstDivpInputInfo->u16Stride[0];
                    pstDivpInputInfo->u64BufAddr[1] = (MI_S64)pstDivpInputInfo->u64BufAddr[1] + u16SwCropX_start * 32
                                                  + (MI_U64)(u16SwCropY_start / 2) * pstDivpInputInfo->u16Stride[1];
                }
                else if (pstDivpInputInfo->eTileMode == E_MHAL_DIVP_TILE_MODE_32x16)
                {
                    pstDivpInputInfo->u64BufAddr[0] = (MI_S64)pstDivpInputInfo->u64BufAddr[0] + u16SwCropX_start * 16
                                                  + (MI_U64)u16SwCropY_start * pstDivpInputInfo->u16Stride[0];
                    pstDivpInputInfo->u64BufAddr[1] = (MI_S64)pstDivpInputInfo->u64BufAddr[1] + u16SwCropX_start * 16
                                                  + (MI_U64)(u16SwCropY_start / 2) * pstDivpInputInfo->u16Stride[1];
                }
                else if (pstDivpInputInfo->eTileMode == E_MHAL_DIVP_TILE_MODE_32x32)
                {
                    pstDivpInputInfo->u64BufAddr[0] = (MI_S64)pstDivpInputInfo->u64BufAddr[0] + u16SwCropX_start * 32
                                                  + (MI_U64)u16SwCropY_start * pstDivpInputInfo->u16Stride[0];
                    pstDivpInputInfo->u64BufAddr[1] = (MI_S64)pstDivpInputInfo->u64BufAddr[1] + u16SwCropX_start * 32
                                                  + (MI_U64)(u16SwCropY_start / 2) * pstDivpInputInfo->u16Stride[1];
                }
                else
                {
                    DBG_ERR(581, "unsupport SW crop. eTileMode = %u.\n", pstDivpInputInfo->eTileMode);
                }
            }
        }

        pstDivpInputInfo->u16InputWidth = u16SwCropW;
        pstDivpInputInfo->u16InputHeight = u16SwCropH;
        pstChnRes->stChnAttr.stCropRect.u16X -= u16SwCropX_start;
        pstChnRes->stChnAttr.stCropRect.u16Y -= u16SwCropY_start;
    }

    pstDivpInputInfo->stCropWin.u16X = pstChnRes->stChnAttr.stCropRect.u16X;
    pstDivpInputInfo->stCropWin.u16Y = pstChnRes->stChnAttr.stCropRect.u16Y;
    pstDivpInputInfo->stCropWin.u16Width = pstChnRes->stChnAttr.stCropRect.u16Width;
    pstDivpInputInfo->stCropWin.u16Height = pstChnRes->stChnAttr.stCropRect.u16Height;

    if (pstChnRes->stChnAttr.stCropRect.u16X != pstChnRes->stChnAttrPre.stCropRect.u16X
        || pstChnRes->stChnAttr.stCropRect.u16Y != pstChnRes->stChnAttrPre.stCropRect.u16Y
        || pstChnRes->stChnAttr.stCropRect.u16Width != pstChnRes->stChnAttrPre.stCropRect.u16Width
        || pstChnRes->stChnAttr.stCropRect.u16Height != pstChnRes->stChnAttrPre.stCropRect.u16Height)
        pstChnRes->bChnAttrChg = TRUE;

    DBG_INFO(605, "s32Ret = 0x%x, bCompressMode = %u, bChnAttrChg = %u.\n", s32Ret, bCompressMode, pstChnRes->bChnAttrChg);
    DBG_INFO(607, "hw crop window (%u, %u, %u, %u).\n", pstChnRes->stChnAttr.stCropRect.u16X, pstChnRes->stChnAttr.stCropRect.u16Y,
             pstChnRes->stChnAttr.stCropRect.u16Width, pstChnRes->stChnAttr.stCropRect.u16Height);

    return s32Ret;
}

static inline MI_S32 _MI_DIVP_GetInputInfoFromFrameData(MI_DIVP_ChnRes_t *pstChnRes, MI_SYS_FrameData_t *pstFrameData, MHAL_DIVP_InputInfo_t *pstDivpInputInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U16 u16ContentCrop_x = pstFrameData->stContentCropWindow.u16X;
    MI_U16 u16ContentCrop_y = pstFrameData->stContentCropWindow.u16Y;
    MI_U16 u16ContentCrop_w = pstFrameData->stContentCropWindow.u16Width;
    MI_U16 u16ContentCrop_h = pstFrameData->stContentCropWindow.u16Height;

    pstDivpInputInfo->u64BufAddr[0] = pstFrameData->phyAddr[0];
    pstDivpInputInfo->u64BufAddr[1] = pstFrameData->phyAddr[1];
    pstDivpInputInfo->u64BufAddr[2] = pstFrameData->phyAddr[2];
    pstDivpInputInfo->u16Stride[0] = pstFrameData->u32Stride[0];
    pstDivpInputInfo->u16Stride[1] = pstFrameData->u32Stride[1];
    pstDivpInputInfo->u16Stride[2] = pstFrameData->u32Stride[2];
    pstDivpInputInfo->u16InputWidth = pstFrameData->u16Width;
    pstDivpInputInfo->u16InputHeight = pstFrameData->u16Height;
    pstDivpInputInfo->ePxlFmt = _MI_DIVP_TransSysPixelFormatToDivpHal(pstFrameData->ePixelFormat);
    pstDivpInputInfo->eTileMode = _MI_DIVP_TransSysTileModeToDivpHal(pstFrameData->eTileMode);
    pstDivpInputInfo->eScanMode = _MI_DIVP_TransSysScanModeToDivpHal(pstFrameData->eFieldType, pstFrameData->eFrameScanMode);
    pstDivpInputInfo->stDiSettings.eFieldType = _MI_DIVP_TransSysFieldTypeToDivpHal(pstFrameData->eFieldType);

    pstDivpInputInfo->u32BufSize = pstDivpInputInfo->u16InputHeight * pstDivpInputInfo->u16Stride[0];
    if (pstDivpInputInfo->ePxlFmt == E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420
        || pstDivpInputInfo->ePxlFmt == E_MHAL_PIXEL_FRAME_YUV_MST_420)
        pstDivpInputInfo->u32BufSize = pstDivpInputInfo->u16InputHeight * pstDivpInputInfo->u16Stride[0] * 3 / 2;
    else if (pstDivpInputInfo->ePxlFmt == E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_422)
        pstDivpInputInfo->u32BufSize = pstDivpInputInfo->u16InputHeight * pstDivpInputInfo->u16Stride[0] * 2;

    if (pstChnRes->stChnAttr.stCropRect.u16Width == 0 || pstChnRes->stChnAttr.stCropRect.u16Height == 0)
    {
        pstChnRes->stChnAttr.stCropRect.u16X = 0;
        pstChnRes->stChnAttr.stCropRect.u16Y = 0;
        pstChnRes->stChnAttr.stCropRect.u16Width = pstDivpInputInfo->u16InputWidth;
        pstChnRes->stChnAttr.stCropRect.u16Height = pstDivpInputInfo->u16InputHeight;
    }
    else if (pstChnRes->stChnAttr.stCropRect.u16X > pstDivpInputInfo->u16InputWidth
             || pstChnRes->stChnAttr.stCropRect.u16Y > pstDivpInputInfo->u16InputHeight
             || pstChnRes->stChnAttr.stCropRect.u16X + pstChnRes->stChnAttr.stCropRect.u16Width > pstDivpInputInfo->u16InputWidth
             || pstChnRes->stChnAttr.stCropRect.u16Y + pstChnRes->stChnAttr.stCropRect.u16Height > pstDivpInputInfo->u16InputHeight)
    {
        if (pstFrameData->ePhylayoutType == REALTIME_FRAME_DATA)
        {
            if (pstChnRes->stChnAttr.stCropRect.u16X > pstDivpInputInfo->u16InputWidth
                || pstChnRes->stChnAttr.stCropRect.u16Y > pstDivpInputInfo->u16InputHeight)
            {
                pstChnRes->stChnAttr.stCropRect.u16X = 0;
                pstChnRes->stChnAttr.stCropRect.u16Y = 0;
                pstChnRes->stChnAttr.stCropRect.u16Width = pstDivpInputInfo->u16InputWidth;
                pstChnRes->stChnAttr.stCropRect.u16Height = pstDivpInputInfo->u16InputHeight;
            }
            else
            {
                if (pstChnRes->stChnAttr.stCropRect.u16X + pstChnRes->stChnAttr.stCropRect.u16Width > pstDivpInputInfo->u16InputWidth)
                    pstChnRes->stChnAttr.stCropRect.u16Width = pstDivpInputInfo->u16InputWidth - pstChnRes->stChnAttr.stCropRect.u16X;
                if (pstChnRes->stChnAttr.stCropRect.u16Y + pstChnRes->stChnAttr.stCropRect.u16Height > pstDivpInputInfo->u16InputHeight)
                    pstChnRes->stChnAttr.stCropRect.u16Height = pstDivpInputInfo->u16InputHeight - pstChnRes->stChnAttr.stCropRect.u16Y;
            }
        }
        else
        {
            DBG_ERR(694, "Crop window's start is out of input frame. crop(x, y, w, h) = (%u, %u, %u, %u). input frame size (w, h) = (%u, %u).\n",
                    pstChnRes->stChnAttr.stCropRect.u16X, pstChnRes->stChnAttr.stCropRect.u16Y,
                    pstChnRes->stChnAttr.stCropRect.u16Width, pstChnRes->stChnAttr.stCropRect.u16Height,
                    pstDivpInputInfo->u16InputWidth, pstDivpInputInfo->u16InputHeight);
            return MI_DIVP_ERR_INVALID_PARAM;
        }
    }

    if (u16ContentCrop_w != 0 || u16ContentCrop_h != 0)
    {
        pstChnRes->stChnAttr.stCropRect.u16X = DIVP_MAX(MI_U16, pstChnRes->stChnAttr.stCropRect.u16X, u16ContentCrop_x);
        pstChnRes->stChnAttr.stCropRect.u16Y = DIVP_MAX(MI_U16, pstChnRes->stChnAttr.stCropRect.u16Y, u16ContentCrop_y);
        pstChnRes->stChnAttr.stCropRect.u16Width = DIVP_MIN(MI_U16, pstChnRes->stChnAttr.stCropRect.u16Width, u16ContentCrop_w) & ~1;
        pstChnRes->stChnAttr.stCropRect.u16Height = DIVP_MIN(MI_U16, pstChnRes->stChnAttr.stCropRect.u16Height, u16ContentCrop_h) & ~1;
    }

    DBG_INFO(708, "eFieldType = %d. ePxlFmt = %u, eScanMode = %u, eTileMode = %d.\n",
             pstDivpInputInfo->stDiSettings.eFieldType, pstDivpInputInfo->ePxlFmt, pstDivpInputInfo->eScanMode, pstDivpInputInfo->eTileMode);
    DBG_INFO(711, "u16InputWidth = %d. u16InputHeight = %u, u32BufSize = 0x%x, u64BufAddr[0] = 0x%llx, u64BufAddr[1] = 0x%llx.\n",
             pstDivpInputInfo->u16InputWidth, pstDivpInputInfo->u16InputHeight, pstDivpInputInfo->u32BufSize,
             pstDivpInputInfo->u64BufAddr[0], pstDivpInputInfo->u64BufAddr[1]);
    DBG_INFO(714, "u64BufAddr[2] = 0x%llx, u16Stride[0] = %u, u16Stride[1] = %u, u16Stride[2] = %u, eDiMode = %u\n",
             pstDivpInputInfo->u64BufAddr[2], pstDivpInputInfo->u16Stride[0], pstDivpInputInfo->u16Stride[1],
             pstDivpInputInfo->u16Stride[2], pstDivpInputInfo->stDiSettings.eDiMode);
    DBG_INFO(717, "source crop(x, y, w, h) = (%u, %u, %u, %u). \n",
             pstChnRes->stChnAttr.stCropRect.u16X, pstChnRes->stChnAttr.stCropRect.u16Y,
             pstChnRes->stChnAttr.stCropRect.u16Width, pstChnRes->stChnAttr.stCropRect.u16Height);
    DBG_INFO(720, "s32Ret = 0x%x, dest crop(x, y, w, h) = (%u, %u, %u, %u). \n", s32Ret,
             pstChnRes->stChnAttr.stCropRect.u16X, pstChnRes->stChnAttr.stCropRect.u16Y,
             pstChnRes->stChnAttr.stCropRect.u16Width, pstChnRes->stChnAttr.stCropRect.u16Height);

    return s32Ret;
}

static inline MI_BOOL _MI_DIVP_CheckIPModeChange(MI_DIVP_ChnRes_t *pstChnRes, MHAL_DIVP_InputInfo_t *pstDivpInputInfo)
{
    MI_BOOL bRet = TRUE;

    if (pstDivpInputInfo->eScanMode == E_MHAL_DIVP_SCAN_MODE_PROGRESSIVE)
    {
        if (pstChnRes->stChnAttrPre.eDiType == E_MI_DIVP_DI_TYPE_2D || pstChnRes->stChnAttrPre.eDiType == E_MI_DIVP_DI_TYPE_3D)
        {
            pstChnRes->stChnAttr.eDiType = E_MI_DIVP_DI_TYPE_OFF;
            pstChnRes->bIPchg = TRUE;
            pstChnRes->bChnAttrChg = TRUE;
        }
        else
        {
            pstChnRes->bIPchg = FALSE;
        }
    }
    else
    {
        if (pstChnRes->stChnAttrPre.eDiType == E_MI_DIVP_DI_TYPE_OFF || pstChnRes->bInputChange)
        {
            if (pstChnRes->stChnAttrOrg.eDiType == E_MI_DIVP_DI_TYPE_2D || pstChnRes->stChnAttrOrg.eDiType == E_MI_DIVP_DI_TYPE_3D)
                pstChnRes->stChnAttr.eDiType = pstChnRes->stChnAttrOrg.eDiType;
            else
                pstChnRes->stChnAttr.eDiType = E_MI_DIVP_DI_TYPE_3D;
            pstChnRes->bChnAttrChg = TRUE;
            pstChnRes->eaFieldType[0] = E_MI_SYS_FIELDTYPE_NONE;
            pstChnRes->eaFieldType[1] = E_MI_SYS_FIELDTYPE_NONE;
            if (pstDivpInputInfo->stDiSettings.eFieldType == E_MHAL_DIVP_FIELD_TYPE_TOP)
                pstDivpInputInfo->stDiSettings.eFieldOrderType = E_MHAL_DIVP_FIELD_ORDER_TYPE_TOP;
            else if (pstDivpInputInfo->stDiSettings.eFieldType == E_MHAL_DIVP_FIELD_TYPE_BOTTOM)
                pstDivpInputInfo->stDiSettings.eFieldOrderType = E_MHAL_DIVP_FIELD_ORDER_TYPE_BOTTOM;
        }
    }
    DBG_INFO(779, "bIPchg = %d.\n", pstChnRes->bIPchg);

    return bRet;
}

static inline void _MI_DIVP_ProcessTaskSideBandMsg(MI_DIVP_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_U64 u64SideBandMsg;
    MI_SYS_PixelFormat_e ePixFmt;
    MI_SYS_BufInfo_t *pstOutputPortBufInfo;
    MI_U32 u32XZoomInRatio, u32YZoomInRatio, u32WidthZoomInRatio, u32HeightZoomInRatio;
    MI_U32 u32X, u32Y, u32Width, u32Height;
    MI_SYS_WindowRect_t *pstCropRect;
    MI_U64 u64Type;

    if (pstOutputTask->u32ChnId >= MI_DIVP_MAX_CHN_NUM)
    {
        DBG_ERR(797, "parameter error\n");
        return;
    }
    pstOutputPortBufInfo = pstOutputTask->pastOutputPortBufInfo[0];
    if (pstOutputPortBufInfo == NULL)
    {
        DBG_ERR(806, "pstOutputPortBufInfo is NULL\n");
        return;
    }

    u64SideBandMsg = pstOutputPortBufInfo->u64SidebandMsg;
    u64Type = u64SideBandMsg >> 61;
    if (u64Type != 1)
        return;

    u32X = u64SideBandMsg & 0x1fff;
    u32Y = (u64SideBandMsg >> 13) & 0xfff;
    u32Width = (u64SideBandMsg >> 25) & 0x1fff;
    u32Height = (u64SideBandMsg >> 38) & 0xfff;
    ePixFmt = (u64SideBandMsg >> 50) & 0xff;

    if (u32X + u32Width > pstOutputPortBufInfo->stFrameData.u16Width || u32Y + u32Height > pstOutputPortBufInfo->stFrameData.u16Height
        || u32Width == 0 || u32Height == 0
        || (ePixFmt == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV && pstOutputPortBufInfo->stFrameData.ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
        || (ePixFmt != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV && ePixFmt != E_MI_SYS_PIXEL_FRAME_YUV_MST_420))
    {
        DBG_ERR(826, "Invalid divp sideband Msg{crop:x%u.y%u.w%u.h%u,fmt:%u} from chn%u, output buf{size:w%u.h%u, fmt:%u}\n",
                u32X, u32Y, u32Width, u32Height, ePixFmt, pstOutputTask->u32ChnId,
                pstOutputPortBufInfo->stFrameData.u16Width, pstOutputPortBufInfo->stFrameData.u16Height, pstOutputPortBufInfo->stFrameData.ePixelFormat);
        return;
    }
    DBG_INFO(832, "divp sideband Msg{crop:x%u.y%u.w%u.h%u,fmt:%u} from chn%u, output buf{size:w%u.h%u, fmt:%u}\n",
             u32X, u32Y, u32Width, u32Height, ePixFmt, pstOutputTask->u32ChnId,
             pstOutputPortBufInfo->stFrameData.u16Width, pstOutputPortBufInfo->stFrameData.u16Height, pstOutputPortBufInfo->stFrameData.ePixelFormat);

    MI_SYS_BUG_ON(836, (pstOutputPortBufInfo->eBufType != E_MI_SYS_BUFDATA_FRAME) || (pstOutputPortBufInfo->stFrameData.u16Width == 0) || (pstOutputPortBufInfo->stFrameData.u16Height == 0));

    u32XZoomInRatio = (u32X << 19) / pstOutputPortBufInfo->stFrameData.u16Width;
    u32YZoomInRatio = (u32Y << 19) / pstOutputPortBufInfo->stFrameData.u16Height;
    u32WidthZoomInRatio = (u32Width << 19) / pstOutputPortBufInfo->stFrameData.u16Width;
    u32HeightZoomInRatio = (u32Height << 19) / pstOutputPortBufInfo->stFrameData.u16Height;

    pstCropRect = &pstChnRes->stChnAttr.stCropRect;
    DBG_INFO(844, "crop src :x%u.y%u.w%u.h%u.\n", pstCropRect->u16X, pstCropRect->u16Y, pstCropRect->u16Width, pstCropRect->u16Height);
    pstCropRect->u16X = (pstCropRect->u16X + ((pstCropRect->u16Width * u32XZoomInRatio) >> 19)) & ~1;
    pstCropRect->u16Y = (pstCropRect->u16Y + ((pstCropRect->u16Height * u32YZoomInRatio) >> 19)) & ~1;
    pstCropRect->u16Width = ((pstCropRect->u16Width * u32WidthZoomInRatio) >> 19) & ~1;
    pstCropRect->u16Height = ((pstCropRect->u16Height * u32HeightZoomInRatio) >> 19) & ~1;
    DBG_INFO(856, "crop dst :x%u.y%u.w%u.h%u.\n", pstCropRect->u16X, pstCropRect->u16Y, pstCropRect->u16Width, pstCropRect->u16Height);

    pstOutputPortBufInfo->stFrameData.ePixelFormat = ePixFmt;
    pstOutputPortBufInfo->u64SidebandMsg |= 1ULL << 60;
}

static inline MI_U32 _MI_DIVP_BytesPerPixel(MHalPixelFormat_e ePxlFmt)
{
    switch (ePxlFmt)
    {
        case E_MHAL_PIXEL_FRAME_ARGB8888:
        case E_MHAL_PIXEL_FRAME_ABGR8888:
        case E_MHAL_PIXEL_FRAME_BGRA8888:
            return 4;
        case E_MHAL_PIXEL_FRAME_YUV422_YUYV:
        case E_MHAL_PIXEL_FRAME_YUV422_UYVY:
        case E_MHAL_PIXEL_FRAME_YUV422_YVYU:
        case E_MHAL_PIXEL_FRAME_YUV422_VYUY:
        case E_MHAL_PIXEL_FRAME_RGB565:
        case E_MHAL_PIXEL_FRAME_ARGB1555:
        case E_MHAL_PIXEL_FRAME_ARGB4444:
            return 2;
        default:
            return 1;
    }
}

static void _MI_DIVP_InputWHAlignment(MHAL_DIVP_InputInfo_t *pstDivpInputInfo)
{
    MI_U16 u16InputWidth = _MI_DIVP_GoodInputWidth(pstDivpInputInfo->u16InputWidth);

    if (u16InputWidth != pstDivpInputInfo->u16InputWidth)
    {
        if (u16InputWidth * _MI_DIVP_BytesPerPixel(pstDivpInputInfo->ePxlFmt) <= pstDivpInputInfo->u16Stride[0])
        {
            DBG_INFO(935, "attention: input width %u align to %u.\n", pstDivpInputInfo->u16InputWidth, u16InputWidth);
            pstDivpInputInfo->u16InputWidth = u16InputWidth;
        }
        else
        {
            DBG_WRN(940, "input width %u: the aligned width %u does not fit in the stride %u\n",
                    pstDivpInputInfo->u16InputWidth, u16InputWidth, pstDivpInputInfo->u16Stride[0]);
        }
    }
    if (pstDivpInputInfo->u16InputHeight & 1)
    {
        DBG_WRN(947, "input height %u is odd, the last line is left out\n", pstDivpInputInfo->u16InputHeight);
        pstDivpInputInfo->u16InputHeight &= ~1;
    }
}

static inline MI_BOOL _MI_DIVP_SetChnAttr(MI_DIVP_ChnRes_t *pstChnRes, MI_U16 u16InputWidth, MI_U16 u16InputHeight, MHAL_CMDQ_CmdqInterface_t *pstCmdInf)
{
    MI_BOOL bRet = FALSE;
    MI_DIVP_CHN DivpChn = pstChnRes->u32ChnId;
    MI_BOOL bNeedResetNextTime = FALSE;
    MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MHAL_DIVP_DiType_e eHalDiType = E_MHAL_DIVP_DI_TYPE_NUM;
    MHAL_DIVP_TnrLevel_e eHalTnrLvl = E_MHAL_DIVP_TNR_LEVEL_NUM;
    MHAL_DIVP_Rotate_e eHalRotate = E_MHAL_DIVP_ROTATE_NUM;
    MHAL_DIVP_Mirror_t stMirror;
    MI_DIVP_ChnAttr_t *pstAttr;

    memset(&stMirror, 0, sizeof(stMirror));

    pstAttr = &pstChnRes->stChnAttr;
    DBG_INFO(928, "current attr: " DIVP_ATTR_FMT, DIVP_ATTR_ARGS(DivpChn, pstAttr));
    pstAttr = &pstChnRes->stChnAttrPre;
    DBG_INFO(933, "pre attr: " DIVP_ATTR_FMT, DIVP_ATTR_ARGS(DivpChn, pstAttr));
    pstAttr = &pstChnRes->stChnAttrOrg;
    DBG_INFO(938, "orignal attr: " DIVP_ATTR_FMT, DIVP_ATTR_ARGS(DivpChn, pstAttr));

    if (pstChnRes->bChnAttrChg || pstDevRes->bResetAllAttr[DivpChn])
    {
        if (pstChnRes->stChnAttr.eDiType != pstChnRes->stChnAttrPre.eDiType || pstDevRes->bResetAllAttr[DivpChn])
        {
            eHalDiType = _MI_DIVP_TransMiDiTypeToHal(pstChnRes->stChnAttr.eDiType);
            if (MHAL_DIVP_SetAttr(pstChnRes->pHalCtx, E_MHAL_DIVP_ATTR_DI, &eHalDiType, pstCmdInf) == MI_SUCCESS)
            {
                pstChnRes->stChnAttrPre.eDiType = pstChnRes->stChnAttr.eDiType;
                bRet = TRUE;
            }
            else
            {
                DBG_ERR(954, " setAttr fail!attr type = E_MHAL_DIVP_ATTR_DI, attr value = %u\n", pstChnRes->stChnAttr.eDiType);
                bNeedResetNextTime = TRUE;
            }
        }

        if (pstChnRes->stChnAttr.eTnrLevel != pstChnRes->stChnAttrPre.eTnrLevel || pstDevRes->bResetAllAttr[DivpChn])
        {
            eHalTnrLvl = _MI_DIVP_TransMiTnrLevelToHal(pstChnRes->stChnAttr.eTnrLevel);
            if (MHAL_DIVP_SetAttr(pstChnRes->pHalCtx, E_MHAL_DIVP_ATTR_TNR, &eHalTnrLvl, pstCmdInf) == MI_SUCCESS)
            {
                pstChnRes->stChnAttrPre.eTnrLevel = pstChnRes->stChnAttr.eTnrLevel;
                bRet = TRUE;
            }
            else
            {
                DBG_ERR(970, " setAttr fail!attr type = E_MHAL_DIVP_ATTR_TNR, attr value = %u\n", pstChnRes->stChnAttr.eTnrLevel);
                bNeedResetNextTime = TRUE;
            }
        }

        if (u16InputWidth <= 1920 && u16InputHeight <= 2160)
        {
            eHalRotate = _MI_DIVP_TransSysRotateToDivpHal(pstChnRes->stChnAttr.eRotateType);
            if (pstChnRes->stChnAttr.eRotateType != pstChnRes->stChnAttrPre.eRotateType || pstDevRes->bResetAllAttr[DivpChn])
            {
                if (MHAL_DIVP_SetAttr(pstChnRes->pHalCtx, E_MHAL_DIVP_ATTR_ROTATE, &eHalRotate, pstCmdInf) == MI_SUCCESS)
                {
                    pstChnRes->stChnAttrPre.eRotateType = pstChnRes->stChnAttr.eRotateType;
                    bRet = TRUE;
                }
                else
                {
                    DBG_ERR(988, " setAttr fail!attr type = E_MHAL_DIVP_ATTR_ROTATE, attr value = %u\n", pstChnRes->stChnAttr.eRotateType);
                    bNeedResetNextTime = TRUE;
                }
            }
        }

        if (pstChnRes->stChnAttr.bHorMirror != pstChnRes->stChnAttrPre.bHorMirror
            || pstChnRes->stChnAttr.bVerMirror != pstChnRes->stChnAttrPre.bVerMirror || pstDevRes->bResetAllAttr[DivpChn])
        {
            stMirror.bHMirror = pstChnRes->stChnAttr.bHorMirror;
            stMirror.bVMirror = pstChnRes->stChnAttr.bVerMirror;
            if (MHAL_DIVP_SetAttr(pstChnRes->pHalCtx, E_MHAL_DIVP_ATTR_MIRROR, &stMirror, pstCmdInf) == MI_SUCCESS)
            {
                pstChnRes->stChnAttrPre.bHorMirror = pstChnRes->stChnAttr.bHorMirror;
                pstChnRes->stChnAttrPre.bVerMirror = pstChnRes->stChnAttr.bVerMirror;
                bRet = TRUE;
            }
            else
            {
                DBG_ERR(1009, " setAttr fail!attr type = E_MHAL_DIVP_ATTR_MIRROR, Mirror(H, V) = (%u, %u)\n",
                        pstChnRes->stChnAttr.bHorMirror, pstChnRes->stChnAttr.bVerMirror);
                bNeedResetNextTime = TRUE;
            }
        }

        if (pstChnRes->stChnAttr.stCropRect.u16X != pstChnRes->stChnAttrPre.stCropRect.u16X
            || pstChnRes->stChnAttr.stCropRect.u16Y != pstChnRes->stChnAttrPre.stCropRect.u16Y
            || pstChnRes->stChnAttr.stCropRect.u16Width != pstChnRes->stChnAttrPre.stCropRect.u16Width
            || pstChnRes->stChnAttr.stCropRect.u16Height != pstChnRes->stChnAttrPre.stCropRect.u16Height
            || pstDevRes->bResetAllAttr[DivpChn])
        {
            if (MHAL_DIVP_SetAttr(pstChnRes->pHalCtx, E_MHAL_DIVP_ATTR_CROP, &pstChnRes->stChnAttr.stCropRect, pstCmdInf) == MI_SUCCESS)
            {
                pstChnRes->stChnAttrPre.stCropRect = pstChnRes->stChnAttr.stCropRect;
                bRet = TRUE;
            }
            else
            {
                DBG_ERR(1030, " setAttr fail!attr type = E_MHAL_DIVP_ATTR_CROP, crop(x, y, W, H) = (%u, %u, %u, %u)\n",
                        pstChnRes->stChnAttr.stCropRect.u16X, pstChnRes->stChnAttr.stCropRect.u16Y,
                        pstChnRes->stChnAttr.stCropRect.u16Width, pstChnRes->stChnAttr.stCropRect.u16Height);
                bNeedResetNextTime = TRUE;
            }
        }
    }

    pstChnRes->bChnAttrChg = bNeedResetNextTime;
    pstChnRes->stChnAttr = pstChnRes->stChnAttrOrg;
    pstDevRes->bResetAllAttr[DivpChn] = FALSE;

    return bRet;
}

static inline MI_BOOL _MI_DIVP_GetDiSettings(MI_DIVP_ChnRes_t *pstChnRes, MHAL_DIVP_InputInfo_t *pstDivpInputInfo)
{
    MI_BOOL bRet = TRUE;
    MI_DIVP_CHN DivpChn = pstChnRes->u32ChnId;
    MI_DIVP_ChnAttr_t *pstAttr;

    if ((MI_U32)DivpChn >= MI_DIVP_MAX_CHN_NUM)
    {
        DBG_ERR(1054, "DivpChn is invalid! DivpChn = %u.\n", DivpChn);
        return (MI_BOOL)MI_DIVP_ERR_INVALID_CHNID;
    }

    if (pstChnRes->stChnAttr.eDiType == E_MI_DIVP_DI_TYPE_3D)
    {
        if (memcmp(&pstChnRes->stChnAttr, &pstChnRes->stChnAttrPre, sizeof(MI_DIVP_ChnAttr_t)) == 0)
        {
            if ((_MI_DIVP_TransSysFieldTypeToDivpHal(pstChnRes->eaFieldType[0]) == E_MHAL_DIVP_FIELD_TYPE_TOP
                 && _MI_DIVP_TransSysFieldTypeToDivpHal(pstChnRes->eaFieldType[1]) == E_MHAL_DIVP_FIELD_TYPE_BOTTOM
                 && pstDivpInputInfo->stDiSettings.eFieldType == E_MHAL_DIVP_FIELD_TYPE_TOP)
                || (_MI_DIVP_TransSysFieldTypeToDivpHal(pstChnRes->eaFieldType[0]) == E_MHAL_DIVP_FIELD_TYPE_BOTTOM
                    && _MI_DIVP_TransSysFieldTypeToDivpHal(pstChnRes->eaFieldType[1]) == E_MHAL_DIVP_FIELD_TYPE_TOP
                    && pstDivpInputInfo->stDiSettings.eFieldType == E_MHAL_DIVP_FIELD_TYPE_BOTTOM))
                pstDivpInputInfo->stDiSettings.eDiMode = E_MHAL_DIVP_DI_MODE_WAVE;
            else
                pstDivpInputInfo->stDiSettings.eDiMode = E_MHAL_DIVP_DI_MODE_BOB;
        }
        else
        {
            pstAttr = &pstChnRes->stChnAttr;
            DBG_INFO(1068, "current attr: " DIVP_ATTR_FMT, DIVP_ATTR_ARGS(DivpChn, pstAttr));
            pstAttr = &pstChnRes->stChnAttrPre;
            DBG_INFO(1073, "pre attr: " DIVP_ATTR_FMT, DIVP_ATTR_ARGS(DivpChn, pstAttr));
            pstDivpInputInfo->stDiSettings.eDiMode = E_MHAL_DIVP_DI_MODE_BOB;
            pstChnRes->eaFieldType[1] = E_MI_SYS_FIELDTYPE_NONE;
        }
    }
    else if (pstChnRes->stChnAttr.eDiType == E_MI_DIVP_DI_TYPE_2D)
    {
        pstDivpInputInfo->stDiSettings.eDiMode = E_MHAL_DIVP_DI_MODE_EODI;
    }
    else
    {
        pstDivpInputInfo->stDiSettings.eDiMode = E_MHAL_DIVP_DI_MODE_MAX;
    }

    pstChnRes->eaFieldType[0] = pstChnRes->eaFieldType[1];
    pstChnRes->eaFieldType[1] = (MI_SYS_FieldType_e)pstDivpInputInfo->stDiSettings.eFieldType;

    return bRet;
}

static inline MI_S32 _MI_DIVP_GetInputInfo(MI_DIVP_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask, MHAL_DIVP_InputInfo_t *pstDivpInputInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_BOOL bCompressMode = FALSE;
    MI_SYS_BufInfo_t *pstInBuf = NULL;

    DIVP_CHECK_CHNID(1193, pstInputTask->u32ChnId);
    pstInBuf = pstInputTask->pastInputPortBufInfo[0];
    if (pstInBuf == NULL)
    {
        DBG_ERR(1198, "pstInBuf is NULL\n");
        return MI_DIVP_ERR_NULL_PTR;
    }

    pstDivpInputInfo->u64Pts = pstInBuf->u64Pts;
    if (pstInBuf->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        bCompressMode = pstInBuf->stFrameData.eCompressMode != E_MI_SYS_COMPRESS_MODE_NONE && pstInBuf->stFrameData.eCompressMode != E_MI_SYS_COMPRESS_MODE_BUTT;
        s32Ret = _MI_DIVP_GetInputInfoFromFrameData(pstChnRes, &pstInBuf->stFrameData, pstDivpInputInfo);
    }
    else if (pstInBuf->eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        DBG_ERR(1215, "Invalid buffer data. buffer type is E_MI_SYS_BUFDATA_RAW!\n");
        s32Ret = MI_DIVP_ERR_INVALID_PARAM;
    }

    if (pstChnRes->stInputInfoPre.u16Width != pstDivpInputInfo->u16InputWidth
        || pstChnRes->stInputInfoPre.u16Height != pstDivpInputInfo->u16InputHeight
        || pstChnRes->stInputInfoPre.ePxlFmt != _MI_DIVP_TransDivpHalPixelFormatToSys(pstDivpInputInfo->ePxlFmt))
    {
        pstChnRes->stInputInfoPre.u16Width = pstDivpInputInfo->u16InputWidth;
        pstChnRes->stInputInfoPre.u16Height = pstDivpInputInfo->u16InputHeight;
        pstChnRes->stInputInfoPre.ePxlFmt = _MI_DIVP_TransDivpHalPixelFormatToSys(pstDivpInputInfo->ePxlFmt);
        pstChnRes->stInputInfoPre.u32Stride = pstDivpInputInfo->u16Stride[0];
        pstChnRes->bInputChange = TRUE;
        DBG_INFO(1228, "bInputChange = %u.\n", pstChnRes->bInputChange);
    }
    else
    {
        pstChnRes->bInputChange = FALSE;
    }

    if (s32Ret == MI_SUCCESS)
    {
        _MI_DIVP_CheckIPModeChange(pstChnRes, pstDivpInputInfo);
        _MI_DIVP_GetDiSettings(pstChnRes, pstDivpInputInfo);
        _MI_DIVP_SwCrop(pstChnRes, bCompressMode, pstDivpInputInfo);
    }
    else
    {
        DBG_ERR(1243, "_MI_DIVP_GetInputInfo failed\n");
        return s32Ret;
    }
    _MI_DIVP_InputWHAlignment(pstDivpInputInfo);

    DBG_INFO(1251, "eFieldType = %d. ePxlFmt = %u, eScanMode = %u, eTileMode = %d. eDiType = %u, eFieldOrderType = %u.\n",
             pstDivpInputInfo->stDiSettings.eFieldType, pstDivpInputInfo->ePxlFmt, pstDivpInputInfo->eScanMode,
             pstDivpInputInfo->eTileMode, pstChnRes->stChnAttr.eDiType, pstDivpInputInfo->stDiSettings.eFieldOrderType);
    DBG_INFO(1254, "u16InputWidth = %d. u16InputHeight = %u, u32BufSize = 0x%x, u64BufAddr[0] = 0x%llx, u64BufAddr[1] = 0x%llx.\n",
             pstDivpInputInfo->u16InputWidth, pstDivpInputInfo->u16InputHeight, pstDivpInputInfo->u32BufSize,
             pstDivpInputInfo->u64BufAddr[0], pstDivpInputInfo->u64BufAddr[1]);
    DBG_INFO(1257, "u64BufAddr[2] = 0x%llx, u16Stride[0] = %u, u16Stride[1] = %u, u16Stride[2] = %u, eDiMode = %u\n",
             pstDivpInputInfo->u64BufAddr[2], pstDivpInputInfo->u16Stride[0], pstDivpInputInfo->u16Stride[1],
             pstDivpInputInfo->u16Stride[2], pstDivpInputInfo->stDiSettings.eDiMode);

    return s32Ret;
}

static inline MI_S32 _MI_DIVP_GetOutputInfo(MI_DIVP_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MHAL_DIVP_OutPutInfo_t *pstDivpOutputInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_BufInfo_t *pstOutBuf = NULL;

    DIVP_CHECK_CHNID(1268, pstOutputTask->u32ChnId);
    pstOutBuf = pstOutputTask->pastOutputPortBufInfo[0];
    if (pstOutBuf == NULL)
    {
        DBG_ERR(1273, "pstOutBuf is NULL\n");
        return MI_DIVP_ERR_NULL_PTR;
    }

    DBG_INFO(1277, "eBufType = %d.\n", pstOutBuf->eBufType);
    if (pstOutBuf->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        pstDivpOutputInfo->u64BufAddr[0] = pstOutBuf->stFrameData.phyAddr[0];
        pstDivpOutputInfo->u64BufAddr[1] = pstOutBuf->stFrameData.phyAddr[1];
        pstDivpOutputInfo->u64BufAddr[2] = pstOutBuf->stFrameData.phyAddr[2];
        pstDivpOutputInfo->u16OutputWidth = pstOutBuf->stFrameData.u16Width;
        pstDivpOutputInfo->u16OutputHeight = pstOutBuf->stFrameData.u16Height;
        pstDivpOutputInfo->u16Stride[0] = pstOutBuf->stFrameData.u32Stride[0];
        pstDivpOutputInfo->u16Stride[1] = pstOutBuf->stFrameData.u32Stride[1];
        pstDivpOutputInfo->u16Stride[2] = pstOutBuf->stFrameData.u32Stride[2];
        DBG_INFO(1292, "chn port_out_pxl_fmt = %u. buf_cfg_pxl_fmt = %u. buf_pxl_fmt = %u.\n",
                 pstChnRes->stOutputPortAttr.ePixelFormat, pstChnRes->stOutputPortAttr.ePixelFormat, pstOutBuf->stFrameData.ePixelFormat);
        pstDivpOutputInfo->ePxlFmt = _MI_DIVP_TransSysPixelFormatToDivpHal(pstOutBuf->stFrameData.ePixelFormat);
        pstDivpOutputInfo->u32BufSize = pstDivpOutputInfo->u16Stride[0] * pstDivpOutputInfo->u16OutputHeight;
        if (pstDivpOutputInfo->ePxlFmt == E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420
            || pstDivpOutputInfo->ePxlFmt == E_MHAL_PIXEL_FRAME_YUV_MST_420)
            pstDivpOutputInfo->u32BufSize = pstDivpOutputInfo->u16Stride[0] * pstDivpOutputInfo->u16OutputHeight * 3 / 2;
        else if (pstDivpOutputInfo->ePxlFmt == E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_422)
            pstDivpOutputInfo->u32BufSize = pstDivpOutputInfo->u16Stride[0] * pstDivpOutputInfo->u16OutputHeight * 2;

        if (pstChnRes->stOutputInfoPre.u16Width != pstDivpOutputInfo->u16OutputWidth
            || pstChnRes->stOutputInfoPre.u16Height != pstDivpOutputInfo->u16OutputHeight
            || pstChnRes->stOutputInfoPre.ePxlFmt != _MI_DIVP_TransDivpHalPixelFormatToSys(pstDivpOutputInfo->ePxlFmt))
        {
            pstChnRes->stOutputInfoPre.u16Width = pstDivpOutputInfo->u16OutputWidth;
            pstChnRes->stOutputInfoPre.u16Height = pstDivpOutputInfo->u16OutputHeight;
            pstChnRes->stOutputInfoPre.ePxlFmt = _MI_DIVP_TransDivpHalPixelFormatToSys(pstDivpOutputInfo->ePxlFmt);
            pstChnRes->stOutputInfoPre.u32Stride = pstDivpOutputInfo->u16Stride[0];
            pstChnRes->stOutputInfoPre.u64Phyaddr = pstDivpOutputInfo->u64BufAddr[0];
            pstChnRes->bOutputChange = TRUE;
            DBG_INFO(1319, "bOutputChange = %u.\n", pstChnRes->bOutputChange);
        }
        else
        {
            pstChnRes->bOutputChange = FALSE;
        }

        if (pstChnRes->stOutputInfoPre.u16Width != pstChnRes->stOutputPortAttr.u32Width
            || pstChnRes->stOutputInfoPre.u16Height != pstChnRes->stOutputPortAttr.u32Height)
            DBG_WRN(1325, "User Set Output W=%d, H=%d OutputBuffer Info W=%d, H=%d\n",
                    pstChnRes->stOutputPortAttr.u32Width, pstChnRes->stOutputPortAttr.u32Height,
                    pstChnRes->stOutputInfoPre.u16Width, pstChnRes->stOutputInfoPre.u16Height);
    }
    else if (pstOutBuf->eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        DBG_ERR(1337, " DIVP can't support  output customized or raw data. buftype = %u.\n", pstOutBuf->eBufType);
        s32Ret = MI_DIVP_ERR_CHN_NOT_SUPPORT;
    }

    _MI_DIVP_ProcessTaskSideBandMsg(pstChnRes, pstOutputTask);

    DBG_INFO(1345, "ePxlFmt = %u, u16OutputWidth = %u, u16OutputHeight = %u, u32BufSize = 0x%x, \n",
             pstDivpOutputInfo->ePxlFmt, pstDivpOutputInfo->u16OutputWidth, pstDivpOutputInfo->u16OutputHeight, pstDivpOutputInfo->u32BufSize);
    DBG_INFO(1347, "u64BufAddr[0] = 0x%llx, u64BufAddr[1] = 0x%llx, u64BufAddr[2] = 0x%llx, u16Stride[0] = %u, u16Stride[1] = %u, u16Stride[2] = %u,\n\n",
             pstDivpOutputInfo->u64BufAddr[0], pstDivpOutputInfo->u64BufAddr[1], pstDivpOutputInfo->u64BufAddr[2],
             pstDivpOutputInfo->u16Stride[0], pstDivpOutputInfo->u16Stride[1], pstDivpOutputInfo->u16Stride[2]);
    _MI_DIVP_DumpFrameInfo(NULL, pstDivpOutputInfo);
    DBG_INFO(1351, "s32Ret = 0x%x.\n", s32Ret);

    return s32Ret;
}

static inline MI_BOOL _MI_DIVP_CheckBufferDone(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_U32 taskPiv, MI_U16 u16Fence2)
{
    MI_BOOL bBufferDone = FALSE;

    if (taskPiv < _stModRes.stDevRes.u32IsrNum)
        bBufferDone = TRUE;

    return bBufferDone;
}

static MI_S32 _MI_DIVP_CheckAttrValue(MI_DIVP_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstAttr->eRotateType == E_MI_SYS_ROTATE_NUM || pstAttr->u32MaxHeight < pstAttr->stCropRect.u16Height
        || pstAttr->u32MaxWidth < pstAttr->stCropRect.u16Width || pstAttr->u32MaxHeight > MI_DIVP_MAX_SIZE || pstAttr->u32MaxWidth > MI_DIVP_MAX_SIZE)
    {
        DBG_ERR(1395, "chnattr is invalid, max(W,H) = (%u,%u) crop window (W,H) = (%u,%u) eRotateType = %u, support max(W,H) = (%u,%u)\n",
                pstAttr->u32MaxWidth, pstAttr->u32MaxHeight, pstAttr->stCropRect.u16Width, pstAttr->stCropRect.u16Height,
                pstAttr->eRotateType, MI_DIVP_MAX_SIZE, MI_DIVP_MAX_SIZE);
        s32Ret = MI_DIVP_ERR_INVALID_PARAM;
    }

    return s32Ret;
}

static mi_sys_TaskPrepareRes_e _MI_DIVP_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    MI_U32 u32PortId = 0;
    MI_U32 u32ChnId;
    MI_DIVP_ChnRes_t *pstChnRes;
    MI_SYS_BufInfo_t *pstInputPortBufInfo;

    MI_SYS_BUG_ON(1409, !pstBufConfig);
    MI_SYS_BUG_ON(1410, !pstInputTask);
    DIVP_CHECK_CHNID(1411, pstInputTask->u32ChnId);

    u32ChnId = pstInputTask->u32ChnId;
    CamOsTsemDown(&_stModRes.stDevRes.ChnCtxSem[u32ChnId]);
    if (!DIVP_IS_CHN_CREATED(1416, u32ChnId))
    {
        CamOsTsemUp(&_stModRes.stDevRes.ChnCtxSem[u32ChnId]);
        return E_MI_SYS_TASK_PREPARE_DROP;
    }
    pstChnRes = _stModRes.stDevRes.pastChnRes[u32ChnId];
    if (pstChnRes->eChnStatus != E_MI_DIVP_CHN_STARTED)
    {
        CamOsTsemUp(&_stModRes.stDevRes.ChnCtxSem[u32ChnId]);
        return E_MI_SYS_TASK_PREPARE_DROP;
    }

    pstInputPortBufInfo = pstInputTask->pastInputPortBufInfo[0];
    MI_SYS_BUG_ON(1432, !pstInputPortBufInfo);
    if (_astRefresh[u32ChnId].bPark)
    {
        if (_astRefresh[u32ChnId].pstBuf == pstInputPortBufInfo && !_astRefresh[u32ChnId].bRequest)
        {
            pstBufConfig->bNeedAllocOutputBuf[u32PortId] = FALSE;
            CamOsTsemUp(&_stModRes.stDevRes.ChnCtxSem[u32ChnId]);
            return E_MI_SYS_TASK_PREPARE_SUCCESS;
        }
        _astRefresh[u32ChnId].bPark = FALSE;
    }
    if (pstMHALCMDQ == NULL && (CamOsAtomicRead(&_stModRes.stDevRes.DevEnqueueTaskCnt) != 0 || _gpstDivpScalingPendingTask != NULL))
    {
        CamOsTsemUp(&_stModRes.stDevRes.ChnCtxSem[u32ChnId]);
        return E_MI_SYS_TASK_PREPARE_BUSY;
    }
    if (pstChnRes->s32NeedDropCnt > 0)
    {
        pstChnRes->s32NeedDropCnt--;
        CamOsTsemUp(&_stModRes.stDevRes.ChnCtxSem[u32ChnId]);
        return E_MI_SYS_TASK_PREPARE_DROP;
    }

    pstBufConfig->bNeedAllocOutputBuf[u32PortId] = TRUE;
    pstBufConfig->bSupportInplaceProcess[u32PortId] = FALSE;
    pstBufConfig->astOutputPortPerfBufConfig[u32PortId].eBufType = E_MI_SYS_BUFDATA_FRAME;
    pstBufConfig->astOutputPortPerfBufConfig[u32PortId].u64TargetPts = pstInputPortBufInfo->u64Pts;
    pstBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.eFormat = pstChnRes->stOutputPortAttr.ePixelFormat;
    pstBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
    pstBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.u16Width = pstChnRes->stOutputPortAttr.u32Width;
    pstBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.u16Height = pstChnRes->stOutputPortAttr.u32Height;
    DBG_INFO(1457, "u32PortId[%u] eBufType[%u] eFormat[%u] eFrameScanMode[%u] u16Width[%u] u16Height[%u] u64TargetPts[0x%llx]\n", u32PortId,
             pstBufConfig->astOutputPortPerfBufConfig[u32PortId].eBufType, pstBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.eFormat,
             pstBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.eFrameScanMode, pstBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.u16Width,
             pstBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.u16Height, pstBufConfig->astOutputPortPerfBufConfig[u32PortId].u64TargetPts);

    if (pstChnRes->stChnAttr.eRotateType != E_MI_SYS_ROTATE_NONE && pstInputPortBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        MI_U16 *pu16width = &pstInputPortBufInfo->stFrameData.u16Width;
        MI_U16 *pu16height = &pstInputPortBufInfo->stFrameData.u16Height;

        *pu16width = ALIGN(*pu16width, 32);
        *pu16height = ALIGN(*pu16height, 32);
    }

    pstChnRes->u64GetInputTaskCnt++;
    if (pstChnRes->bCheckFrameID == TRUE)
        MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI DIVP PROCFS]:ChnID %d, PTS = %lld\n\033[0m", u32ChnId, pstInputPortBufInfo->u64Pts);

    if (pstChnRes->bStopOneChnl == TRUE)
    {
        CamOsTsemUp(&_stModRes.stDevRes.ChnCtxSem[u32ChnId]);
        return E_MI_SYS_TASK_PREPARE_DROP;
    }
    if (gstProcDebugInfo.bProcessOneChnl == TRUE && gstProcDebugInfo.u32ProcessChnId != u32ChnId)
    {
        CamOsTsemUp(&_stModRes.stDevRes.ChnCtxSem[u32ChnId]);
        return E_MI_SYS_TASK_PREPARE_DROP;
    }

    CamOsTsemUp(&_stModRes.stDevRes.ChnCtxSem[u32ChnId]);

    return E_MI_SYS_TASK_PREPARE_SUCCESS;
}

static MI_PHY gphyMultiScalingBufAddr;
static MI_U32 gu32TotalRequireTmpSize;
static MI_DIVP_MultiStepScalingTask_t gstPendingMultiStepScalingTask;

static void _MI_DIVP_TraceInfo(const char *pName, MHAL_DIVP_InputInfo_t *pstIn, MHAL_DIVP_OutPutInfo_t *pstOut)
{
    DIVP_TRACE("%s: in 0x%llx 0x%llx %ux%u crop %u,%u %ux%u stride %u format %d size %u tile %d scan %d field %d\n", pName,
               pstIn->u64BufAddr[0], pstIn->u64BufAddr[1], pstIn->u16InputWidth, pstIn->u16InputHeight,
               pstIn->stCropWin.u16X, pstIn->stCropWin.u16Y, pstIn->stCropWin.u16Width, pstIn->stCropWin.u16Height,
               pstIn->u16Stride[0], pstIn->ePxlFmt, pstIn->u32BufSize, pstIn->eTileMode, pstIn->eScanMode, pstIn->stDiSettings.eFieldType);
    DIVP_TRACE("%s: mfdec %u start %u,%u size %ux%u pitch %u\n", pName, pstIn->stMfdecInfo.bDbEnable,
               pstIn->stMfdecInfo.u16StartX, pstIn->stMfdecInfo.u16StartY, pstIn->stMfdecInfo.u16Width, pstIn->stMfdecInfo.u16Height,
               pstIn->stMfdecInfo.u16DbPitch);
    DIVP_TRACE("%s: out 0x%llx 0x%llx %ux%u stride %u format %d size %u\n", pName, pstOut->u64BufAddr[0], pstOut->u64BufAddr[1],
               pstOut->u16OutputWidth, pstOut->u16OutputHeight, pstOut->u16Stride[0], pstOut->ePxlFmt, pstOut->u32BufSize);
}

static MI_S32 _MI_DIVP_MultiStepScalingFunc(MI_DIVP_ChnRes_t *pstChnRes, MHAL_DIVP_InputInfo_t *pstDivpInputInfo, MHAL_DIVP_OutPutInfo_t *pstDivpOutputInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo)
{
    MI_S32 s32Ret;
    MHAL_DIVP_InputInfo_t stDivpTmpInputInfo;
    MHAL_DIVP_OutPutInfo_t stDivpTmpOutputInfo;
    MI_BOOL bEnableMultiStepScaling = FALSE;
    MI_U16 u16SrcWidth = pstDivpInputInfo->u16InputWidth;
    MI_U16 u16SrcHeight = pstDivpInputInfo->u16InputHeight;
    MI_U16 u16DstWidth = pstDivpOutputInfo->u16OutputWidth;
    MI_U16 u16DstHeight = pstDivpOutputInfo->u16OutputHeight;
    MI_U16 u16TargetWidth = u16DstWidth;
    MI_U16 u16TargetHeight = u16DstHeight;
    MI_U16 u16TargetStride;
    MI_U32 u32TargetBuffSize;
    MI_PHY phyTargetScalingBufAddr;
    MI_U8 u8ProperVStretchRatio;

    if (u16DstWidth < u16SrcWidth / 6)
    {
        u16TargetWidth = u16SrcWidth / 6;
        bEnableMultiStepScaling = TRUE;
    }
    u8ProperVStretchRatio = MI_DIVP_MAX_LINE_WIDTH * 2 / u16SrcWidth * 2 > 3 ? 4 : MI_DIVP_MAX_LINE_WIDTH * 2 / u16SrcWidth * 2;
    if (u16SrcHeight / u8ProperVStretchRatio > u16DstHeight)
    {
        u16TargetHeight = u16SrcHeight / u8ProperVStretchRatio;
        bEnableMultiStepScaling = TRUE;
    }

    if (bEnableMultiStepScaling)
    {
        u16TargetWidth = _MI_DIVP_GoodInputWidth(u16TargetWidth);
        u16TargetHeight = ALIGN(u16TargetHeight, 2);
        u16TargetStride = u16TargetWidth;
        u32TargetBuffSize = (u16TargetStride * u16TargetHeight * 3) >> 1;
        if (gphyMultiScalingBufAddr != 0)
        {
            phyTargetScalingBufAddr = (gphyMultiScalingBufAddr + MI_DIVP_MULTI_STEP_BUF_SIZE - gu32TotalRequireTmpSize - u32TargetBuffSize) / 32 * 32;
            if (phyTargetScalingBufAddr >= gphyMultiScalingBufAddr)
            {
                gu32TotalRequireTmpSize += gphyMultiScalingBufAddr + MI_DIVP_MULTI_STEP_BUF_SIZE - phyTargetScalingBufAddr;
                stDivpTmpInputInfo = *pstDivpInputInfo;
                if (u16SrcWidth & 15)
                {
                    stDivpTmpInputInfo.u16InputWidth = u16SrcWidth & ~15;
                    stDivpTmpInputInfo.stCropWin.u16Width = stDivpTmpInputInfo.u16InputWidth;
                }
                memset(&stDivpTmpOutputInfo, 0, sizeof(stDivpTmpOutputInfo));
                stDivpTmpOutputInfo.ePxlFmt = E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420;
                stDivpTmpOutputInfo.u16OutputWidth = u16TargetWidth;
                stDivpTmpOutputInfo.u16OutputHeight = u16TargetHeight;
                stDivpTmpOutputInfo.u16Stride[0] = u16TargetStride;
                stDivpTmpOutputInfo.u16Stride[1] = u16TargetStride;
                stDivpTmpOutputInfo.u32BufSize = u32TargetBuffSize;
                stDivpTmpOutputInfo.u64BufAddr[0] = phyTargetScalingBufAddr;
                stDivpTmpOutputInfo.u64BufAddr[1] = phyTargetScalingBufAddr + u16TargetStride * u16TargetHeight;

                _MI_DIVP_TraceInfo("step", &stDivpTmpInputInfo, &stDivpTmpOutputInfo);
                s32Ret = MHAL_DIVP_ProcessDramData(pstChnRes->pHalCtx, &stDivpTmpInputInfo, &stDivpTmpOutputInfo, pstCmdQInfo);
                if (s32Ret == MI_SUCCESS)
                {
                    if (pstCmdQInfo != NULL)
                    {
                        MHAL_DIVP_WaitCmdQFrameDone(pstCmdQInfo, E_MHAL_CMDQEVE_DIP_TRIG);
                        pstCmdQInfo->MHAL_CMDQ_KickOffCmdq(pstCmdQInfo);
                        DBG_INFO(1618, "CMDQ event = E_MHAL_CMDQEVE_DIP_TRIG");
                    }
                }
                else
                {
                    DBG_ERR(1623, "mhal process DramData failed s32Ret:%d\n", s32Ret);
                    return s32Ret;
                }

                memset(&stDivpTmpInputInfo, 0, sizeof(stDivpTmpInputInfo));
                stDivpTmpInputInfo.u64BufAddr[0] = stDivpTmpOutputInfo.u64BufAddr[0];
                stDivpTmpInputInfo.u64BufAddr[1] = stDivpTmpOutputInfo.u64BufAddr[1];
                stDivpTmpInputInfo.u16InputWidth = stDivpTmpOutputInfo.u16OutputWidth;
                stDivpTmpInputInfo.u16InputHeight = stDivpTmpOutputInfo.u16OutputHeight;
                stDivpTmpInputInfo.stCropWin.u16X = 0;
                stDivpTmpInputInfo.stCropWin.u16Y = 0;
                stDivpTmpInputInfo.stCropWin.u16Width = stDivpTmpOutputInfo.u16OutputWidth;
                stDivpTmpInputInfo.stCropWin.u16Height = stDivpTmpOutputInfo.u16OutputHeight;
                stDivpTmpInputInfo.u16Stride[0] = stDivpTmpOutputInfo.u16Stride[0];
                stDivpTmpInputInfo.u16Stride[1] = stDivpTmpOutputInfo.u16Stride[1];
                stDivpTmpInputInfo.ePxlFmt = stDivpTmpOutputInfo.ePxlFmt;
                stDivpTmpInputInfo.u32BufSize = stDivpTmpOutputInfo.u32BufSize;
                stDivpTmpInputInfo.eTileMode = E_MHAL_DIVP_TILE_MODE_NONE;
                stDivpTmpInputInfo.eScanMode = E_MHAL_DIVP_SCAN_MODE_PROGRESSIVE;
                stDivpTmpInputInfo.stDiSettings.eFieldType = E_MHAL_DIVP_FIELD_TYPE_NONE;

                if (pstCmdQInfo == NULL)
                {
                    gstPendingMultiStepScalingTask.stInputInfo = stDivpTmpInputInfo;
                    gstPendingMultiStepScalingTask.stOutputInfo = *pstDivpOutputInfo;
                    gstPendingMultiStepScalingTask.bNeedMultiStepScaling = TRUE;
                }
                else
                {
                    stDivpTmpOutputInfo = *pstDivpOutputInfo;
                    s32Ret = _MI_DIVP_MultiStepScalingFunc(pstChnRes, &stDivpTmpInputInfo, &stDivpTmpOutputInfo, pstCmdQInfo);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_ERR(1655, "multi step scaling failed\n");
                        return E_MI_ERR_FAILED;
                    }
                }
                return MI_SUCCESS;
            }
        }
    }

    gu32TotalRequireTmpSize = 0;
    gstPendingMultiStepScalingTask.bNeedMultiStepScaling = FALSE;
    stDivpTmpInputInfo = *pstDivpInputInfo;
    stDivpTmpOutputInfo = *pstDivpOutputInfo;
    if (pstDivpInputInfo->u16InputWidth & 15)
    {
        stDivpTmpInputInfo.u16InputWidth = pstDivpInputInfo->u16InputWidth & ~15;
        stDivpTmpInputInfo.stCropWin.u16Width = stDivpTmpInputInfo.u16InputWidth;
    }
    _MI_DIVP_TraceInfo("last step", &stDivpTmpInputInfo, &stDivpTmpOutputInfo);
    s32Ret = MHAL_DIVP_ProcessDramData(pstChnRes->pHalCtx, &stDivpTmpInputInfo, &stDivpTmpOutputInfo, pstCmdQInfo);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1682, "mhal process DramData failed s32Ret:%d\n", s32Ret);
    }

    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_DIVP_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnId = 0;
    MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_DIVP_ChnRes_t *pstChnRes = NULL;
    MI_SYS_BufInfo_t *pstInBuf = NULL;
    MI_SYS_BufInfo_t *pstOutBuf = NULL;
    MHAL_DIVP_InputInfo_t stDivpInputInfo;
    MHAL_DIVP_OutPutInfo_t stDivpOutputInfo;
    MI_SYS_RawData_t stRawData;
    MI_SYS_FrameData_t stFrameData;

    DIVP_CHECK_CHNID(1707, pstInputTask->u32ChnId);
    MI_SYS_BUG_ON(1708, !pstInputTask);
    memset(&stDivpInputInfo, 0, sizeof(stDivpInputInfo));
    memset(&stDivpOutputInfo, 0, sizeof(stDivpOutputInfo));
    memset(&stRawData, 0, sizeof(stRawData));
    memset(&stFrameData, 0, sizeof(stFrameData));

    u32ChnId = pstInputTask->u32ChnId;
    DIVP_TRACE("chn %u input task %p output task %p\n", u32ChnId, pstInputTask, pstOutputTask);
    if (_astRefresh[u32ChnId].bPark && _astRefresh[u32ChnId].pstBuf == pstInputTask->pastInputPortBufInfo[0])
    {
        _astRefresh[u32ChnId].bPark = FALSE;
        _astRefresh[u32ChnId].pstLastTask = pstInputTask;
        pstInputTask->pInputTaskDrvPrivData = NULL;
        return E_MI_SYS_TASK_RUNING;
    }
    if (pstOutputTask == NULL)
        return E_MI_SYS_TASK_DROP;

    pstInBuf = pstInputTask->pastInputPortBufInfo[0];
    pstOutBuf = pstOutputTask->pastOutputPortBufInfo[0];
    if (pstInBuf == NULL || pstOutBuf == NULL || pstOutputTask->bOutputPortMaskedByFrmrateCtrl[0])
        return E_MI_SYS_TASK_DROP;

    CamOsTsemDown(&pstDevRes->DevCtxSem);
    if (((pstMHALCMDQ == NULL || pstDevRes->eBindType != E_MI_SYS_BIND_TYPE_REALTIME) && CamOsAtomicRead(&pstDevRes->DevEnqueueTaskCnt) != 0)
        || _gpstDivpScalingPendingTask != NULL)
    {
        CamOsTsemUp(&pstDevRes->DevCtxSem);
        return E_MI_SYS_TASK_RETRY_LATER;
    }

    CamOsTsemDown(&pstDevRes->ChnCtxSem[u32ChnId]);
    if (!DIVP_IS_CHN_CREATED(1737, u32ChnId))
        goto DROP;
    pstChnRes = pstDevRes->pastChnRes[u32ChnId];
    if (pstChnRes->eChnStatus != E_MI_DIVP_CHN_STARTED)
    {
        DBG_WRN(1745, "chn[%d] not start\n", u32ChnId);
        goto DROP;
    }

    s32Ret = _MI_DIVP_GetInputInfo(pstChnRes, pstInputTask, &stDivpInputInfo);
    if (s32Ret == MI_SUCCESS)
        s32Ret = _MI_DIVP_GetOutputInfo(pstChnRes, pstOutputTask, &stDivpOutputInfo);
    if (s32Ret != MI_SUCCESS)
        goto DROP;

    _MI_DIVP_SetChnAttr(pstChnRes, stDivpInputInfo.u16InputWidth, stDivpInputInfo.u16InputHeight, pstMHALCMDQ);
    if (pstMHALCMDQ != NULL)
        pstMHALCMDQ->MHAL_CMDQ_ClearTriggerEvent(pstMHALCMDQ);

    pstInputTask->pInputTaskDrvPrivData = (void *)pstDevRes->u32IsrNum;
    pstOutputTask->pOutputTaskDrvPrivData = (void *)pstDevRes->u32IsrNum;
    _MI_DIVP_TraceInfo("frame", &stDivpInputInfo, &stDivpOutputInfo);
    if (EnMultiStepScaling)
        s32Ret = _MI_DIVP_MultiStepScalingFunc(pstChnRes, &stDivpInputInfo, &stDivpOutputInfo, pstMHALCMDQ);
    else
        s32Ret = MHAL_DIVP_ProcessDramData(pstChnRes->pHalCtx, &stDivpInputInfo, &stDivpOutputInfo, pstMHALCMDQ);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1809, "chn:%d mhal process DramData failed\n", u32ChnId);
        goto DROP;
    }

    _astRefresh[u32ChnId].bRequest = FALSE;
    _astRefresh[u32ChnId].pstLastTask = pstInputTask;
    pstChnRes->u64EnqueueTaskCnt++;
    MI_SYS_BUG_ON(1819, CamOsAtomicRead(&pstChnRes->ChnEnqueueTaskCnt)<0);
    CamOsAtomicIncReturn(&pstChnRes->ChnEnqueueTaskCnt);
    CamOsTsemUp(&pstDevRes->ChnCtxSem[u32ChnId]);
    MI_SYS_BUG_ON(1823, CamOsAtomicRead(&pstDevRes->DevEnqueueTaskCnt)<0);
    CamOsAtomicIncReturn(&pstDevRes->DevEnqueueTaskCnt);
    CamOsTsemUp(&pstDevRes->DevCtxSem);

    return E_MI_SYS_TASK_RUNING;

DROP:
    CamOsTsemUp(&pstDevRes->ChnCtxSem[u32ChnId]);
    CamOsTsemUp(&pstDevRes->DevCtxSem);

    return E_MI_SYS_TASK_DROP;
}

static MI_S32 _MI_DIVP_BarrierInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_U32 u32ChannelId, void *pUsrData)
{
    DIVP_CHECK_CHNID(1835, u32ChannelId);

    CamOsTsemDown(&_stModRes.stDevRes.ChnCtxSem[u32ChannelId]);
    if (!DIVP_IS_CHN_CREATED(1835, u32ChannelId))
    {
        CamOsTsemUp(&_stModRes.stDevRes.ChnCtxSem[u32ChannelId]);
        return E_MI_ERR_FAILED;
    }
    if (pstMHALCMDQ != NULL)
    {
        MHAL_DIVP_WaitCmdQFrameDone(pstMHALCMDQ, E_MHAL_CMDQEVE_DIP_TRIG);
        DBG_INFO(1845, "CMDQ event = E_MHAL_CMDQEVE_DIP_TRIG");
    }
    CamOsTsemUp(&_stModRes.stDevRes.ChnCtxSem[u32ChannelId]);

    return MI_SUCCESS;
}

static mi_sys_TaskStatus_e _MI_DIVP_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_BOOL bBufferDone = FALSE;

    MI_SYS_BUG_ON(1856, !pstInputTask);
    DIVP_CHECK_CHNID(1857, pstInputTask->u32ChnId);

    if (pstMHALCMDQ != NULL)
        return E_MI_SYS_TASK_DONE;

    bBufferDone = _MI_DIVP_CheckBufferDone(pstMHALCMDQ, (MI_U32)pstInputTask->pInputTaskDrvPrivData, 0);
    if (bBufferDone)
    {
        MI_DIVP_Refresh_t *pstRefresh = &_astRefresh[pstInputTask->u32ChnId];

        if (!pstRefresh->bUsed || !pstRefresh->bStarted || pstRefresh->pstLastTask != pstInputTask)
            return E_MI_SYS_TASK_DONE;
        if (!pstRefresh->bRequest)
        {
            if (u32MillsecAfterTaskEnqueued < MI_DIVP_PARK_MS)
                return E_MI_SYS_TASK_RUNING;
            pstRefresh->pstBuf = pstInputTask->pastInputPortBufInfo[0];
            pstRefresh->bPark = TRUE;
        }
        pstRefresh->bRequest = FALSE;
        pstRefresh->pstLastTask = NULL;
        return E_MI_SYS_TASK_RETRY_LATER;
    }
    if (u32MillsecAfterTaskEnqueued > 1000)
    {
        DBG_WRN(1873, "force check %u\n", pstInputTask->u32ChnId);
        return E_MI_SYS_TASK_DROP;
    }

    return E_MI_SYS_TASK_RUNING;
}

static mi_sys_TaskStatus_e _MI_DIVP_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData)
{
    return E_MI_SYS_TASK_DONE;
}

static mi_sys_TaskStatus_e _MI_DIVP_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_U32 u32ChnId = pstOutputTask->u32ChnId;
    MI_BOOL bTaskDone = FALSE;
    mi_sys_TaskStatus_e eDoneStatus = E_MI_SYS_TASK_DONE;
    MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_DIVP_ChnRes_t *pstChnRes = NULL;

    MI_SYS_BUG_ON(1892, !pstOutputTask);
    DIVP_CHECK_CHNID(1893, pstOutputTask->u32ChnId);

    CamOsTsemDown(&pstDevRes->ChnCtxSem[u32ChnId]);
    pstChnRes = pstDevRes->pastChnRes[u32ChnId];
    if (!DIVP_IS_CHN_CREATED(1898, u32ChnId) || u32MillsecAfterTaskEnqueued > 1000)
    {
        if (u32MillsecAfterTaskEnqueued > 1000)
            DBG_WRN(1905, "chn[%d] check output task timeout, after task enqueud %d ms, TaskDrvPrivData:%d current irq cnt:%d\n",
                    pstOutputTask->u32ChnId, u32MillsecAfterTaskEnqueued, (MI_U32)pstOutputTask->pOutputTaskDrvPrivData, pstDevRes->u32IsrNum);
        DBG_WRN(1909, "force reset DIP HW\n");
        MHAL_DIVP_DeInit(pstDevRes->u8DevId);
        MHAL_DIVP_Init(pstDevRes->u8DevId);
        if (pstChnRes != NULL)
        {
            CamOsAtomicDecReturn(&pstChnRes->ChnEnqueueTaskCnt);
            MI_SYS_BUG_ON(1916, CamOsAtomicRead(&pstChnRes->ChnEnqueueTaskCnt)<0);
            if (CamOsAtomicRead(&pstChnRes->ChnEnqueueTaskCnt) == 0)
                CamOsTcondSignalAll(&pstDevRes->TaskWaitCond);
        }
        CamOsAtomicDecReturn(&pstDevRes->DevEnqueueTaskCnt);
        MI_SYS_BUG_ON(1921, CamOsAtomicRead(&pstDevRes->DevEnqueueTaskCnt)<0);
        if (CamOsAtomicRead(&pstDevRes->DevEnqueueTaskCnt) == 0)
            CamOsTcondSignalAll(&pstDevRes->TaskWaitCond);
        CamOsTsemUp(&pstDevRes->ChnCtxSem[u32ChnId]);
        return E_MI_SYS_TASK_DONE;
    }

    if (pstMHALCMDQ != NULL)
    {
        bTaskDone = TRUE;
    }
    else if (_MI_DIVP_CheckBufferDone(pstMHALCMDQ, (MI_U32)pstOutputTask->pOutputTaskDrvPrivData, 0))
    {
        if (EnMultiStepScaling && gstPendingMultiStepScalingTask.bNeedMultiStepScaling == TRUE)
        {
            pstOutputTask->pOutputTaskDrvPrivData = (void *)((MI_U32)pstOutputTask->pOutputTaskDrvPrivData + 1);
            if (_MI_DIVP_MultiStepScalingFunc(pstChnRes, &gstPendingMultiStepScalingTask.stInputInfo, &gstPendingMultiStepScalingTask.stOutputInfo, pstMHALCMDQ) != MI_SUCCESS)
            {
                DBG_ERR(2031, "multi step scaling failed\n");
                gstPendingMultiStepScalingTask.bNeedMultiStepScaling = FALSE;
                bTaskDone = TRUE;
                eDoneStatus = E_MI_SYS_TASK_DROP;
            }
        }
        else
        {
            bTaskDone = TRUE;
        }
    }

    if (bTaskDone)
    {
        pstChnRes->u64FinishTaskCnt++;
        CamOsAtomicDecReturn(&pstChnRes->ChnEnqueueTaskCnt);
        MI_SYS_BUG_ON(1957, CamOsAtomicRead(&pstChnRes->ChnEnqueueTaskCnt)<0);
        if (CamOsAtomicRead(&pstChnRes->ChnEnqueueTaskCnt) == 0)
            CamOsTcondSignalAll(&pstDevRes->TaskWaitCond);
        CamOsAtomicDecReturn(&pstDevRes->DevEnqueueTaskCnt);
        MI_SYS_BUG_ON(1962, CamOsAtomicRead(&pstDevRes->DevEnqueueTaskCnt)<0);
        if (CamOsAtomicRead(&pstDevRes->DevEnqueueTaskCnt) == 0)
            CamOsTcondSignalAll(&pstDevRes->TaskWaitCond);
        CamOsTsemUp(&pstDevRes->ChnCtxSem[u32ChnId]);
        return eDoneStatus;
    }
    CamOsTsemUp(&pstDevRes->ChnCtxSem[u32ChnId]);

    return E_MI_SYS_TASK_RUNING;
}

static mi_sys_TaskStatus_e _MI_DIVP_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_U32 u32ChnId = pstOutputTask->u32ChnId;

    if (u32ChnId >= MI_DIVP_MAX_CHN_NUM)
        return E_MI_SYS_TASK_DROP;

    CamOsTsemDown(&_stModRes.stDevRes.ChnCtxSem[u32ChnId]);
    if (!DIVP_IS_CHN_CREATED(1983, u32ChnId))
    {
        CamOsTsemUp(&_stModRes.stDevRes.ChnCtxSem[u32ChnId]);
        return E_MI_SYS_TASK_DROP;
    }
    CamOsTsemUp(&_stModRes.stDevRes.ChnCtxSem[u32ChnId]);

    return E_MI_SYS_TASK_DONE;
}

static mi_sys_PassSkipMode_e _MI_DIVP_CheckPassSkipMode(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32ChannelId, void *pUsrData)
{
    return 0;
}

static MI_S32 _MI_DIVP_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    MI_SYS_BUG_ON(2017, pstPortBindCaps == NULL);

    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    if (pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_VPE && pstChnPeerOutputPort->u32PortId == 3)
    {
        if (pstDevRes->u32DivpCaps & MI_DIVP_CAPS_REALTIME)
        {
            pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_REALTIME;
        }
        else
        {
            DBG_WRN(2028, "divp no support realtime mode\n");
            pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
        }
    }
    DBG_WRN(2033, "mask %u\n", pstPortBindCaps->u32ExtSupportedBindMode);

    return MI_SUCCESS;
}

static MI_S32 _MI_DIVP_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_SYS_BUG_ON(2041, pstPortBindCaps == NULL);

    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;

    return MI_SUCCESS;
}

MI_BOOL _MI_DIVP_NeedIndividualWorkThread(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 *pu32DummySyncRegAddr, void *pUsrData)
{
    MI_DIVP_DevRes_t *pstDevRes = (MI_DIVP_DevRes_t *)pUsrData;

    return pstDevRes->eBindType != E_MI_SYS_BIND_TYPE_REALTIME;
}

static MI_S32 _MI_DIVP_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_U32 u32ChnId = pstChnCurInputPort->u32ChnId;
    MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_DIVP_ChnRes_t *pstChnRes;
    MHAL_DIVP_InputSrc_t stMhalDivpInputSrc;

    DIVP_CHECK_CHNID(2066, u32ChnId);
    CamOsTsemDown(&pstDevRes->ChnCtxSem[u32ChnId]);
    pstChnRes = pstDevRes->pastChnRes[u32ChnId];
    if (!DIVP_IS_CHN_CREATED(2066, u32ChnId))
    {
        CamOsTsemUp(&pstDevRes->ChnCtxSem[u32ChnId]);
        return E_MI_ERR_FAILED;
    }

    if (pstBindSetting->u32BindMode & E_MI_SYS_BIND_TYPE_REALTIME)
    {
        if (pstDevRes->u32DivpCaps & MI_DIVP_CAPS_REALTIME)
        {
            stMhalDivpInputSrc.enInputSrc = E_MHAL_DIVP_INPUT_SRC_SCL;
            CamOsTsemDown(&pstDevRes->DevCtxSem);
            pstDevRes->eBindType = E_MI_SYS_BIND_TYPE_REALTIME;
            CamOsTsemUp(&pstDevRes->DevCtxSem);
        }
        else
        {
            DBG_WRN(2085, "divp no support realtime mode\n");
            stMhalDivpInputSrc.enInputSrc = E_MHAL_DIVP_INPUT_SRC_DRAM;
            CamOsTsemUp(&pstDevRes->ChnCtxSem[u32ChnId]);
            return E_MI_ERR_FAILED;
        }
    }
    else if (pstBindSetting->u32BindMode & E_MI_SYS_BIND_TYPE_FRAME_BASE)
    {
        stMhalDivpInputSrc.enInputSrc = E_MHAL_DIVP_INPUT_SRC_DRAM;
        CamOsTsemDown(&pstDevRes->DevCtxSem);
        pstDevRes->eBindType = E_MI_SYS_BIND_TYPE_FRAME_BASE;
        CamOsTsemUp(&pstDevRes->DevCtxSem);
    }
    else
    {
        DBG_ERR(2101, "unsupport bindtype:%d\n", pstBindSetting->u32BindMode);
        CamOsTsemUp(&pstDevRes->ChnCtxSem[u32ChnId]);
        return E_MI_ERR_FAILED;
    }

    pstChnRes->s32NeedDropCnt = 0;
    if (MHAL_DIVP_SetAttr(pstChnRes->pHalCtx, E_MHAL_DIVP_ATTR_INPUTSRC, &stMhalDivpInputSrc, NULL) != MI_SUCCESS)
        DBG_ERR(2110, "setAttr fail! attr type = E_MHAL_DIVP_ATTR_INPUTSRC, attr value = %u\n", stMhalDivpInputSrc.enInputSrc);
    CamOsTsemUp(&pstDevRes->ChnCtxSem[u32ChnId]);

    return MI_SUCCESS;
}

static MI_S32 _MI_DIVP_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    // A kept frame would hold on to the buffers of its source.
    if (pstChnCurInputPort->u32ChnId < MI_DIVP_MAX_CHN_NUM)
    {
        _astRefresh[pstChnCurInputPort->u32ChnId].bPark = FALSE;
        _astRefresh[pstChnCurInputPort->u32ChnId].pstLastTask = NULL;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_DIVP_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_S32 _MI_DIVP_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_S32 _MI_DIVP_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    handle.OnPrintOut(handle, "\r\n-------------------------- Start dump DEV  --------------------------------\n");
    handle.OnPrintOut(handle, "%10s\n", "ISRNum");
    handle.OnPrintOut(handle, "%10d\n", pstDevRes->u32IsrNum);
    handle.OnPrintOut(handle, "-------------------------- End dump DEV  -----------------------------------\n");

    return MI_SUCCESS;
}

static MI_S32 _MI_DIVP_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_U32 u32ChnId;
    MI_DIVP_ChnRes_t *pstChnRes;

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump CHN info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%8s%9s%12s%12s\n", "ChnId", "Status", "AttrChg", "FieldType0", "FieldType1");
    mutex_lock(&_stChnResMutex);
    for (u32ChnId = 0; u32ChnId < MI_DIVP_MAX_CHN_NUM; u32ChnId++)
    {
        pstChnRes = _stModRes.stDevRes.pastChnRes[u32ChnId];
        if (!DIVP_IS_CHN_CREATED(2156, u32ChnId) || pstChnRes->eChnStatus == E_MI_DIVP_CHN_INITED)
            continue;
        handle.OnPrintOut(handle, "%7d", u32ChnId);
        handle.OnPrintOut(handle, "%8d", pstChnRes->eChnStatus);
        handle.OnPrintOut(handle, "%9d", pstChnRes->bChnAttrChg);
        handle.OnPrintOut(handle, "%12d", pstChnRes->eaFieldType[0]);
        handle.OnPrintOut(handle, "%12d\n", pstChnRes->eaFieldType[1]);
    }
    mutex_unlock(&_stChnResMutex);

    handle.OnPrintOut(handle, "\r\n%19s%6s%6s%7s%7s%7s%7s%10s%10s%9s%13s%11s\n", "ChnID", "MaxW", "MaxH", "CropX", "CropY", "CropW", "CropH",
                      "bHMirror", "bVMirror", "eDiType", "eRotateType", "eTnrLevel");
    mutex_lock(&_stChnResMutex);
    for (u32ChnId = 0; u32ChnId < MI_DIVP_MAX_CHN_NUM; u32ChnId++)
    {
        pstChnRes = _stModRes.stDevRes.pastChnRes[u32ChnId];
        if (!DIVP_IS_CHN_CREATED(2170, u32ChnId) || pstChnRes->eChnStatus == E_MI_DIVP_CHN_INITED)
            continue;
        handle.OnPrintOut(handle, "%12s", "ChnAttr");
        handle.OnPrintOut(handle, "%7d", u32ChnId);
        handle.OnPrintOut(handle, "%6d", pstChnRes->stChnAttr.u32MaxWidth);
        handle.OnPrintOut(handle, "%6d", pstChnRes->stChnAttr.u32MaxHeight);
        handle.OnPrintOut(handle, "%7d", pstChnRes->stChnAttr.stCropRect.u16X);
        handle.OnPrintOut(handle, "%7d", pstChnRes->stChnAttr.stCropRect.u16Y);
        handle.OnPrintOut(handle, "%7d", pstChnRes->stChnAttr.stCropRect.u16Width);
        handle.OnPrintOut(handle, "%7d", pstChnRes->stChnAttr.stCropRect.u16Height);
        handle.OnPrintOut(handle, "%10d", pstChnRes->stChnAttr.bHorMirror);
        handle.OnPrintOut(handle, "%10d", pstChnRes->stChnAttr.bVerMirror);
        handle.OnPrintOut(handle, "%9d", pstChnRes->stChnAttr.eDiType);
        handle.OnPrintOut(handle, "%13d", pstChnRes->stChnAttr.eRotateType);
        handle.OnPrintOut(handle, "%11d\n", pstChnRes->stChnAttr.eTnrLevel);
        handle.OnPrintOut(handle, "%12s", "ChnAttrPre");
        handle.OnPrintOut(handle, "%7d", u32ChnId);
        handle.OnPrintOut(handle, "%6d", pstChnRes->stChnAttrPre.u32MaxWidth);
        handle.OnPrintOut(handle, "%6d", pstChnRes->stChnAttrPre.u32MaxHeight);
        handle.OnPrintOut(handle, "%7d", pstChnRes->stChnAttrPre.stCropRect.u16X);
        handle.OnPrintOut(handle, "%7d", pstChnRes->stChnAttrPre.stCropRect.u16Y);
        handle.OnPrintOut(handle, "%7d", pstChnRes->stChnAttrPre.stCropRect.u16Width);
        handle.OnPrintOut(handle, "%7d", pstChnRes->stChnAttrPre.stCropRect.u16Height);
        handle.OnPrintOut(handle, "%10d", pstChnRes->stChnAttrPre.bHorMirror);
        handle.OnPrintOut(handle, "%10d", pstChnRes->stChnAttrPre.bVerMirror);
        handle.OnPrintOut(handle, "%9d", pstChnRes->stChnAttrPre.eDiType);
        handle.OnPrintOut(handle, "%13d", pstChnRes->stChnAttrPre.eRotateType);
        handle.OnPrintOut(handle, "%11d\n", pstChnRes->stChnAttrPre.eTnrLevel);
        handle.OnPrintOut(handle, "%12s", "ChnAttrOrg");
        handle.OnPrintOut(handle, "%7d", u32ChnId);
        handle.OnPrintOut(handle, "%6d", pstChnRes->stChnAttrOrg.u32MaxWidth);
        handle.OnPrintOut(handle, "%6d", pstChnRes->stChnAttrOrg.u32MaxHeight);
        handle.OnPrintOut(handle, "%7d", pstChnRes->stChnAttrOrg.stCropRect.u16X);
        handle.OnPrintOut(handle, "%7d", pstChnRes->stChnAttrOrg.stCropRect.u16Y);
        handle.OnPrintOut(handle, "%7d", pstChnRes->stChnAttrOrg.stCropRect.u16Width);
        handle.OnPrintOut(handle, "%7d", pstChnRes->stChnAttrOrg.stCropRect.u16Height);
        handle.OnPrintOut(handle, "%10d", pstChnRes->stChnAttrOrg.bHorMirror);
        handle.OnPrintOut(handle, "%10d", pstChnRes->stChnAttrOrg.bVerMirror);
        handle.OnPrintOut(handle, "%9d", pstChnRes->stChnAttrOrg.eDiType);
        handle.OnPrintOut(handle, "%13d", pstChnRes->stChnAttrOrg.eRotateType);
        handle.OnPrintOut(handle, "%11d\r\n", pstChnRes->stChnAttrOrg.eTnrLevel);
    }
    mutex_unlock(&_stChnResMutex);
    handle.OnPrintOut(handle, "-------------------------- end dump CHN info --------------------------------\n");

    return MI_SUCCESS;
}

static MI_S32 _MI_DIVP_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_U32 u32ChnId;
    MI_DIVP_ChnRes_t *pstChnRes;

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump INPUT PORT info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%12s%12s%10s%10s%10s%10s%10s%15s%15s\n", "ChnId", "InputChg", "bIPChg", "Width", "Height",
                      "Pixel", "Stride", "2Pmode", "EnqueueTask", "GetInTaskCnt");
    mutex_lock(&_stChnResMutex);
    for (u32ChnId = 0; u32ChnId < MI_DIVP_MAX_CHN_NUM; u32ChnId++)
    {
        pstChnRes = _stModRes.stDevRes.pastChnRes[u32ChnId];
        if (!DIVP_IS_CHN_CREATED(2233, u32ChnId))
            continue;
        if (pstChnRes->eChnStatus == E_MI_DIVP_CHN_INITED)
            continue;
        handle.OnPrintOut(handle, "%7d", u32ChnId);
        handle.OnPrintOut(handle, "%12d", pstChnRes->bInputChange);
        handle.OnPrintOut(handle, "%12d", pstChnRes->bIPchg);
        handle.OnPrintOut(handle, "%10d", pstChnRes->stInputInfoPre.u16Width);
        handle.OnPrintOut(handle, "%10d", pstChnRes->stInputInfoPre.u16Height);
        handle.OnPrintOut(handle, "%10d", pstChnRes->stInputInfoPre.ePxlFmt);
        handle.OnPrintOut(handle, "%10d", pstChnRes->stInputInfoPre.u32Stride);
        handle.OnPrintOut(handle, "%10d", pstChnRes->b2Pmode);
        handle.OnPrintOut(handle, "%15llu", pstChnRes->u64EnqueueTaskCnt);
        handle.OnPrintOut(handle, "%15llu\n", pstChnRes->u64GetInputTaskCnt);
    }
    mutex_unlock(&_stChnResMutex);
    handle.OnPrintOut(handle, "-------------------------- end dump INPUT PORT info --------------------------------\n");

    return MI_SUCCESS;
}

static MI_S32 _MI_DIVP_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_U32 u32ChnId;
    MI_DIVP_ChnRes_t *pstChnRes;

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump OUTPUT PORT info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%12s%12s%12s%12s%12s%12s%12s%15s\n", "ChnId", "OutputChg", "CompMode", "PreWidth", "PreHeight",
                      "PrePixel", "Stride", "phyaddr", "FinishTaskCnt");
    mutex_lock(&_stChnResMutex);
    for (u32ChnId = 0; u32ChnId < MI_DIVP_MAX_CHN_NUM; u32ChnId++)
    {
        pstChnRes = _stModRes.stDevRes.pastChnRes[u32ChnId];
        if (!DIVP_IS_CHN_CREATED(2264, u32ChnId))
            continue;
        if (pstChnRes->eChnStatus == E_MI_DIVP_CHN_INITED)
            continue;
        handle.OnPrintOut(handle, "%7d", u32ChnId);
        handle.OnPrintOut(handle, "%12d", pstChnRes->bOutputChange);
        handle.OnPrintOut(handle, "%12d", pstChnRes->stOutputPortAttr.eCompMode);
        handle.OnPrintOut(handle, "%12d", pstChnRes->stOutputInfoPre.u16Width);
        handle.OnPrintOut(handle, "%12d", pstChnRes->stOutputInfoPre.u16Height);
        handle.OnPrintOut(handle, "%12d", pstChnRes->stOutputInfoPre.ePxlFmt);
        handle.OnPrintOut(handle, "%12d", pstChnRes->stOutputInfoPre.u32Stride);
        handle.OnPrintOut(handle, "%12llx", pstChnRes->stOutputInfoPre.u64Phyaddr);
        handle.OnPrintOut(handle, "%15llu\n", pstChnRes->u64FinishTaskCnt);
    }
    mutex_unlock(&_stChnResMutex);
    handle.OnPrintOut(handle, "-------------------------- end dump OUTPUT PORT info --------------------------------\n");

    return MI_SUCCESS;
}

static MI_DIVP_CHN _MI_DIVP_ProcChnId(MI_SYS_DEBUG_HANDLE_t handle, const MI_U8 *pu8Arg)
{
    MI_DIVP_CHN DivpChn = CamOsStrtoul((const char *)pu8Arg, NULL, 10);

    if ((MI_U32)DivpChn >= MI_DIVP_MAX_CHN_NUM)
        handle.OnPrintOut(handle, "channelID[%u] is error, only 0~%d.\n", DivpChn, MI_DIVP_MAX_CHN_NUM - 1);

    return DivpChn;
}

static MI_S32 _MI_DIVP_CheckFrameID(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_DIVP_CHN DivpChn;
    MI_DIVP_ChnRes_t *pstChnRes;

    MI_SYS_BUG_ON(2289, handle.OnPrintOut == NULL);
    if (argc > 2)
    {
        DivpChn = _MI_DIVP_ProcChnId(handle, argv[1]);
        if ((MI_U32)DivpChn >= MI_DIVP_MAX_CHN_NUM)
            return MI_DIVP_PROC_CMD_FAILED;
        pstChnRes = _stModRes.stDevRes.pastChnRes[DivpChn];
        if (!DIVP_IS_CHN_CREATED(2294, DivpChn) || pstChnRes->eChnStatus != E_MI_DIVP_CHN_STARTED)
        {
            handle.OnPrintOut(handle, "channelID[%d] is not started status.\n", DivpChn);
            return MI_DIVP_PROC_CMD_FAILED;
        }
        if (!strcmp(argv[2], "ON") && pstChnRes->bCheckFrameID == FALSE)
        {
            pstChnRes->bCheckFrameID = TRUE;
        }
        else if (!strcmp(argv[2], "OFF") && pstChnRes->bCheckFrameID == TRUE)
        {
            pstChnRes->bCheckFrameID = FALSE;
        }
        else
        {
            handle.OnPrintOut(handle, "argv[2] is error[ON, OFF].\n");
            return MI_DIVP_PROC_CMD_FAILED;
        }
        handle.OnPrintOut(handle, "ChanID %d bCheckFrameID %d \r\n", DivpChn, pstChnRes->bCheckFrameID);

        return MI_SUCCESS;
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "DIVP CHECK FRAMEID CHANNEL ID; [ON, OFF];.\n");
    }

    return MI_DIVP_PROC_CMD_FAILED;
}

static MI_S32 _MI_DIVP_DebugTraceOnOff(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    const char *pArg;

    if (argc < 2)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return MI_DIVP_PROC_CMD_FAILED;
    }
    pArg = (const char *)argv[1];
    if (!strcasecmp(pArg, "on") || !strcmp(pArg, "1"))
    {
        _bDivpTrace = TRUE;
    }
    else if (!strcasecmp(pArg, "off") || !strcmp(pArg, "0"))
    {
        _bDivpTrace = FALSE;
    }
    else
    {
        handle.OnPrintOut(handle, "Invaild command param\n");
        return MI_DIVP_PROC_CMD_FAILED;
    }
    handle.OnPrintOut(handle, "divp debug:%s\n", _bDivpTrace ? "on" : "off");

    return MI_SUCCESS;
}

static MI_S32 _MI_DIVP_StopOneChnl(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_DIVP_CHN DivpChn;
    MI_DIVP_ChnRes_t *pstChnRes;

    MI_SYS_BUG_ON(2336, handle.OnPrintOut == NULL);
    if (argc > 2)
    {
        DivpChn = _MI_DIVP_ProcChnId(handle, argv[1]);
        if ((MI_U32)DivpChn >= MI_DIVP_MAX_CHN_NUM)
            return MI_DIVP_PROC_CMD_FAILED;
        pstChnRes = _stModRes.stDevRes.pastChnRes[DivpChn];
        if (!DIVP_IS_CHN_CREATED(2341, DivpChn) || pstChnRes->eChnStatus != E_MI_DIVP_CHN_STARTED)
        {
            handle.OnPrintOut(handle, "channelID[%d] is error not Enable.\n", DivpChn);
            return MI_DIVP_PROC_CMD_FAILED;
        }
        if (!strcmp(argv[2], "ON"))
        {
            pstChnRes->bStopOneChnl = TRUE;
        }
        else if (!strcmp(argv[2], "OFF"))
        {
            pstChnRes->bStopOneChnl = FALSE;
        }
        else
        {
            handle.OnPrintOut(handle, "argv[2] is error[ON, OFF].\n", DivpChn);
            return MI_DIVP_PROC_CMD_FAILED;
        }
        handle.OnPrintOut(handle, "ChanID %d bStop %d \r\n", DivpChn, pstChnRes->bStopOneChnl);

        return MI_SUCCESS;
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "DIVP STOP ONE CHANNEL CHANNEL ID; [ON, OFF];\n");
    }

    return MI_DIVP_PROC_CMD_FAILED;
}

static MI_S32 _MI_DIVP_ProcessOneChnl(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_DIVP_CHN DivpChn;
    MI_DIVP_ChnRes_t *pstChnRes;

    MI_SYS_BUG_ON(2381, handle.OnPrintOut == NULL);
    if (argc > 2)
    {
        DivpChn = _MI_DIVP_ProcChnId(handle, argv[1]);
        if ((MI_U32)DivpChn >= MI_DIVP_MAX_CHN_NUM)
            return MI_DIVP_PROC_CMD_FAILED;
        pstChnRes = _stModRes.stDevRes.pastChnRes[DivpChn];
        if (DIVP_IS_CHN_CREATED(2386, DivpChn) && pstChnRes->eChnStatus != E_MI_DIVP_CHN_STARTED)
        {
            handle.OnPrintOut(handle, "channelID[%d] is error not Enable.\n", DivpChn);
            return MI_DIVP_PROC_CMD_FAILED;
        }
        gstProcDebugInfo.u32ProcessChnId = DivpChn;
        if (!strcmp(argv[2], "ON"))
        {
            gstProcDebugInfo.bProcessOneChnl = TRUE;
        }
        else if (!strcmp(argv[2], "OFF"))
        {
            gstProcDebugInfo.bProcessOneChnl = FALSE;
        }
        else
        {
            handle.OnPrintOut(handle, "argv[2] is error[ON, OFF].\n", DivpChn);
            return MI_DIVP_PROC_CMD_FAILED;
        }
        handle.OnPrintOut(handle, "ChanID %d bEnable %d \r\n", DivpChn, gstProcDebugInfo.bProcessOneChnl);

        return MI_SUCCESS;
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "DIVP DISPOS ONE CHANNEL CHANNEL ID; [ON, OFF];\n");
    }

    return MI_DIVP_PROC_CMD_FAILED;
}

static MI_S32 _MI_DIVP_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_S32 _MI_DIVP_SclTaskFinishNotifer(DIVP_Scaling_Task_t *pstSclTask, MI_BOOL bSuccess)
{
    MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    pstSclTask->bFinished = bSuccess;
    CamOsTcondSignalAll(&pstDevRes->TaskWaitCond);

    return MI_SUCCESS;
}

mi_sys_TaskStatus_e mi_divp_EnqueueSclTask(DIVP_Scaling_Task_t *pstSclTask)
{
    MI_S32 s32Ret;
    MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_DIVP_ChnRes_t *pstChnRes;
    MI_SYS_FrameData_t *pstSrcFrameData = &pstSclTask->srcFrameData;
    MI_SYS_FrameData_t *pstDstFrameData = &pstSclTask->dstFrameData;
    MHAL_DIVP_InputInfo_t stDivpInputInfo;
    MHAL_DIVP_OutPutInfo_t stDivpOutputInfo;

    memset(&stDivpInputInfo, 0, sizeof(stDivpInputInfo));
    memset(&stDivpOutputInfo, 0, sizeof(stDivpOutputInfo));

    if (!pstDevRes->bInit)
        return E_MI_SYS_TASK_DROP;

    CamOsTsemDown(&pstDevRes->DevCtxSem);
    if (pstDevRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        CamOsTsemUp(&pstDevRes->DevCtxSem);
        return E_MI_SYS_TASK_DROP;
    }

    if (CamOsAtomicRead(&pstDevRes->DevEnqueueTaskCnt) != 0 || _gpstDivpScalingPendingTask != NULL)
    {
        CamOsTsemUp(&pstDevRes->DevCtxSem);
        return E_MI_SYS_TASK_RETRY_LATER;
    }

    CamOsTsemDown(&pstDevRes->ChnCtxSem[MI_DIVP_SCL_CHN]);
    pstChnRes = pstDevRes->pastChnRes[MI_DIVP_SCL_CHN];
    if (DIVP_IS_CHN_CREATED(2467, MI_DIVP_SCL_CHN) && pstChnRes->pHalCtx != NULL)
    {
        if (pstSclTask->stSrcCrop.u16Width == 0 || pstSclTask->stSrcCrop.u16Height == 0
            || pstSclTask->stSrcCrop.u16X + pstSclTask->stSrcCrop.u16Width > pstSrcFrameData->u16Width
            || pstSclTask->stSrcCrop.u16Y + pstSclTask->stSrcCrop.u16Height > pstSrcFrameData->u16Height)
        {
            pstChnRes->stChnAttr.stCropRect.u16X = 0;
            pstChnRes->stChnAttr.stCropRect.u16Y = 0;
            pstChnRes->stChnAttr.stCropRect.u16Width = pstSrcFrameData->u16Width;
            pstChnRes->stChnAttr.stCropRect.u16Height = pstSrcFrameData->u16Height;
        }
        else
        {
            memcpy(&pstChnRes->stChnAttr.stCropRect, &pstSclTask->stSrcCrop, sizeof(MI_SYS_WindowRect_t));
        }

        MHAL_DIVP_SetAttr(pstChnRes->pHalCtx, E_MHAL_DIVP_ATTR_CROP, &pstChnRes->stChnAttr.stCropRect, NULL);

        stDivpInputInfo.u64BufAddr[0] = pstSrcFrameData->phyAddr[0];
        stDivpInputInfo.u64BufAddr[1] = pstSrcFrameData->phyAddr[1];
        stDivpInputInfo.u64BufAddr[2] = pstSrcFrameData->phyAddr[2];
        stDivpInputInfo.u32BufSize = (pstSrcFrameData->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
            ? pstSrcFrameData->u32Stride[0] * pstSrcFrameData->u16Height * 3 / 2 : pstSrcFrameData->u32Stride[0] * pstSrcFrameData->u16Height;
        stDivpInputInfo.u16InputWidth = pstSrcFrameData->u16Width;
        stDivpInputInfo.u16InputHeight = pstSrcFrameData->u16Height;
        stDivpInputInfo.u16Stride[0] = pstSrcFrameData->u32Stride[0];
        stDivpInputInfo.u16Stride[1] = pstSrcFrameData->u32Stride[1];
        stDivpInputInfo.u16Stride[2] = pstSrcFrameData->u32Stride[2];
        stDivpInputInfo.ePxlFmt = _MI_DIVP_TransSysPixelFormatToDivpHal(pstSrcFrameData->ePixelFormat);
        stDivpInputInfo.eTileMode = E_MHAL_DIVP_TILE_MODE_NONE;
        stDivpInputInfo.eScanMode = E_MHAL_DIVP_SCAN_MODE_PROGRESSIVE;
        stDivpInputInfo.stMfdecInfo.bDbEnable = FALSE;
        stDivpInputInfo.b2P_Enable = FALSE;
        _MI_DIVP_SwCrop(pstChnRes, FALSE, &stDivpInputInfo);
        _MI_DIVP_InputWHAlignment(&stDivpInputInfo);

        stDivpOutputInfo.u64BufAddr[0] = pstDstFrameData->phyAddr[0];
        stDivpOutputInfo.u64BufAddr[1] = pstDstFrameData->phyAddr[1];
        stDivpOutputInfo.u64BufAddr[2] = pstDstFrameData->phyAddr[2];
        stDivpOutputInfo.u32BufSize = (pstDstFrameData->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
            ? pstDstFrameData->u32Stride[0] * pstDstFrameData->u16Height * 3 / 2 : pstDstFrameData->u32Stride[0] * pstDstFrameData->u16Height;
        stDivpOutputInfo.u16OutputWidth = pstDstFrameData->u16Width;
        stDivpOutputInfo.u16OutputHeight = pstDstFrameData->u16Height;
        stDivpOutputInfo.u16Stride[0] = pstDstFrameData->u32Stride[0];
        stDivpOutputInfo.u16Stride[1] = pstDstFrameData->u32Stride[1];
        stDivpOutputInfo.u16Stride[2] = pstDstFrameData->u32Stride[2];
        stDivpOutputInfo.ePxlFmt = _MI_DIVP_TransSysPixelFormatToDivpHal(pstDstFrameData->ePixelFormat);

        gstPendingMultiStepScalingTask.bNeedMultiStepScaling = FALSE;
        _gpstDivpScalingPendingTask = pstSclTask;
        // Only MI_DIVP_StretchBuf can start the further steps.
        if (EnMultiStepScaling && pstSclTask->finish_notifier_call == _MI_DIVP_SclTaskFinishNotifer)
            s32Ret = _MI_DIVP_MultiStepScalingFunc(pstChnRes, &stDivpInputInfo, &stDivpOutputInfo, NULL);
        else
            s32Ret = MHAL_DIVP_ProcessDramData(pstChnRes->pHalCtx, &stDivpInputInfo, &stDivpOutputInfo, NULL);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(2526, "ProcessDramData failed\n");
            _gpstDivpScalingPendingTask = NULL;
        }
        else
        {
            CamOsTsemUp(&pstDevRes->ChnCtxSem[MI_DIVP_SCL_CHN]);
            CamOsTsemUp(&pstDevRes->DevCtxSem);
            return E_MI_SYS_TASK_RUNING;
        }
    }
    CamOsTsemUp(&pstDevRes->ChnCtxSem[MI_DIVP_SCL_CHN]);
    CamOsTsemUp(&pstDevRes->DevCtxSem);

    return E_MI_SYS_TASK_DROP;
}
EXPORT_SYMBOL(mi_divp_EnqueueSclTask);

MI_S32 mi_divp_Alloc(MI_U8 *pu8MMAHeapName, MI_U32 u32Size, MI_U64 *pu64Addr)
{
    return mi_sys_PrivateDevChnHeapAlloc(E_MI_MODULE_ID_DIVP, 0, 0, "divp-mhal", u32Size, pu64Addr, FALSE);
}

MI_S32 mi_divp_Free(MI_U64 u64Addr)
{
    return mi_sys_PrivateDevChnHeapFree(E_MI_MODULE_ID_DIVP, 0, 0, u64Addr);
}

static irqreturn_t mi_divp_Isr(int nIRQ_ID, void *data)
{
    MI_DIVP_DevRes_t *pstDevRes = (MI_DIVP_DevRes_t *)data;

    if (pstDevRes == NULL)
    {
        DBG_ERR(2559, "NULL == pstDevRes \n");
        return IRQ_WAKE_THREAD;
    }

    MHAL_DIVP_CleanFrameDoneIsr();
    if (_gpstDivpScalingPendingTask != NULL)
    {
        // Read first: after the call the next step may have been started.
        MI_BOOL bMoreSteps = gstPendingMultiStepScalingTask.bNeedMultiStepScaling;

        if (_gpstDivpScalingPendingTask->finish_notifier_call != NULL)
            _gpstDivpScalingPendingTask->finish_notifier_call(_gpstDivpScalingPendingTask, TRUE);
        if (!bMoreSteps)
            _gpstDivpScalingPendingTask = NULL;
    }
    pstDevRes->u32IsrNum++;
    mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, pstDevRes->stDevPassRes.u8PassId);

    return IRQ_HANDLED;
}

MI_BOOL mi_divp_IsInit(void)
{
    return _stModRes.stDevRes.bInit;
}

/* What mi_divp_Init() took before it registered the device. */
static MI_S32 _MI_DIVP_ReleaseDev(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_U32 u32Index = 0;
    MS_U32 u32DivpCaps = 0;
    MI_BOOL bMmuMma = FALSE;

    for (u32Index = 0; u32Index < MI_DIVP_DEV_NUM; u32Index++)
    {
        if (MHAL_DIVP_GetChipCapbility(u32Index, &u32DivpCaps) == MI_SUCCESS && (u32DivpCaps & MI_DIVP_CAPS_SUPPORT))
        {
            if (MHAL_DIVP_DeInit(u32Index) != MI_SUCCESS)
            {
                DBG_ERR(2834, "deinit channel %u fail! \n", u32Index);
                s32Ret = MI_DIVP_ERR_FAILED;
            }
        }
        else
        {
            DBG_WRN(2839, "u32DivpCaps = 0x%x, u32Index = %u. \n", u32DivpCaps, u32Index);
        }
    }
    pstDevRes->bInit = FALSE;
    pstDevRes->u32DevNum = 0;
    pstDevRes->u32ChnNum = 0;
    CamOsMemCacheDestroy(&pstDevRes->ChnResCachep);

    mi_sys_IsMmuMma(&bMmuMma);
    if (bMmuMma)
    {
        MDrv_MMU_RemoveClientId(MI_DIVP_MMU_CLIENT_ID0);
        MDrv_MMU_RemoveClientId(MI_DIVP_MMU_CLIENT_ID1);
    }
    if (gphyMultiScalingBufAddr != 0)
    {
        mi_sys_MMA_Free(gphyMultiScalingBufAddr);
        gphyMultiScalingBufAddr = 0;
    }

    return s32Ret;
}

MI_S32 mi_divp_Init(void)
{
    mi_sys_ModuleDevInfo_t stModInfo;
    MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_DIVP_DevPassRes_t *pstDevPassRes = &pstDevRes->stDevPassRes;
    MI_U32 u32Index = 0;
    MI_U32 u32IrqId = 0;
    MI_S32 s32IrqRet = 0;
    MI_BOOL bMmuMma = FALSE;
    mi_sys_ModuleDevProcfsOps_t stModuleProcfsOps;

    if (pstDevRes->bInit)
    {
        DBG_WRN(2618, "Already Initialized\n");
        return MI_SUCCESS;
    }

    memset(pstDevRes, 0, sizeof(*pstDevRes));
    pstDevRes->bInit = TRUE;
    pstDevRes->u32MaxChnNum = MI_DIVP_MAX_CHN_NUM;
    pstDevRes->u8DevId = 0;
    CamOsTsemInit(&pstDevRes->DevCtxSem, 1);
    /* here and not for each new channel: somebody may hold or wait for it then */
    for (u32Index = 0; u32Index < MI_DIVP_MAX_CHN_NUM; u32Index++)
    {
        CamOsTsemInit(&pstDevRes->ChnCtxSem[u32Index], 1);
    }
    CamOsTcondInit(&pstDevRes->TaskWaitCond);
    CamOsAtomicSet(&pstDevRes->DevEnqueueTaskCnt, 0);
    if (CamOsMemCacheCreate(&pstDevRes->ChnResCachep, "divp_chnres_cache", sizeof(MI_DIVP_ChnRes_t), FALSE) != CAM_OS_OK)
    {
        DBG_ERR(2633, "create mem cache for divp chnres failed\n");
        CamOsTsemDeinit(&pstDevRes->DevCtxSem);
        CamOsTcondDeinit(&pstDevRes->TaskWaitCond);
        pstDevRes->bInit = FALSE;
        return MI_DIVP_ERR_NO_RESOUCE;
    }

    if (EnMultiStepScaling && gphyMultiScalingBufAddr == 0)
    {
        if (mi_sys_MMA_Alloc(NULL, "divp_multistep_scaling_buff", MI_DIVP_MULTI_STEP_BUF_SIZE, &gphyMultiScalingBufAddr) != MI_SUCCESS)
            DBG_ERR(2641, "mi_sys_MMA_Alloc fail!!!\n");
    }

    mi_sys_IsMmuMma(&bMmuMma);
    if (bMmuMma)
    {
        MDrv_MMU_AddClientId(MI_DIVP_MMU_CLIENT_ID0);
        MDrv_MMU_AddClientId(MI_DIVP_MMU_CLIENT_ID1);
        MDrv_MMU_Enable(TRUE);
    }

    for (u32Index = 0; u32Index < MI_DIVP_DEV_NUM; u32Index++)
    {
        if (MHAL_DIVP_GetChipCapbility(u32Index, &pstDevRes->u32DivpCaps) == MI_SUCCESS && (pstDevRes->u32DivpCaps & MI_DIVP_CAPS_SUPPORT))
        {
            if (MHAL_DIVP_Init(u32Index) != MI_SUCCESS)
                DBG_ERR(2665, "deinit channel %u fail! \n", u32Index);
            else
                pstDevRes->u32DevNum++;
        }
        else
        {
            DBG_WRN(2674, "u32DivpCaps = 0x%x, Device Index = %u. \n", pstDevRes->u32DivpCaps, u32Index);
        }
    }

    pstDevPassRes->pstDevRes = pstDevRes;
    pstDevPassRes->u8PassId = 0;
    pstDevPassRes->stDevPassOpsInfo.OnPreProcessInputTask = _MI_DIVP_OnPreProcessInputTask;
    pstDevPassRes->stDevPassOpsInfo.EnqueueInputTask = _MI_DIVP_EnqueueInputTask;
    pstDevPassRes->stDevPassOpsInfo.BarrierInputTask = _MI_DIVP_BarrierInputTask;
    pstDevPassRes->stDevPassOpsInfo.CheckInputTaskStatus = _MI_DIVP_CheckInputTaskStatus;
    pstDevPassRes->stDevPassOpsInfo.DequeueInputTask = _MI_DIVP_DequeueInputTask;
    pstDevPassRes->stDevPassOpsInfo.CheckOutputTaskStatus = _MI_DIVP_CheckOutputTaskStatus;
    pstDevPassRes->stDevPassOpsInfo.DequeueOutputTask = _MI_DIVP_DequeueOutputTask;
    pstDevPassRes->stDevPassOpsInfo.CheckPassSkipMode = _MI_DIVP_CheckPassSkipMode;
    pstDevPassRes->stDevPassOpsInfo.OnGetInputPortBindCapability = _MI_DIVP_OnGetInputPortBindCapability;
    pstDevPassRes->stDevPassOpsInfo.OnGetOutputPortBindCapability = _MI_DIVP_OnGetOutputPortBindCapability;
    pstDevPassRes->stDevPassOpsInfo.OnBindInputPort = _MI_DIVP_OnBindInputPort;
    pstDevPassRes->stDevPassOpsInfo.OnUnBindInputPort = _MI_DIVP_OnUnBindInputPort;
    pstDevPassRes->stDevPassOpsInfo.OnBindOutputPort = _MI_DIVP_OnBindOutputPort;
    pstDevPassRes->stDevPassOpsInfo.OnUnBindOutputPort = _MI_DIVP_OnUnBindOutputPort;
    pstDevPassRes->stDevPassOpsInfo.NeedIndividualWorkThread = _MI_DIVP_NeedIndividualWorkThread;
    pstDevPassRes->stDevPassOpsInfo.OnOutputPortBufRelease = NULL;
    pstDevPassRes->stDevPassOpsInfo.u16OutputTaskTimeoutMS = 1000;
    if (pstDevRes->u32DivpCaps & MI_DIVP_CAPS_REALTIME)
    {
        pstDevPassRes->stDevPassOpsInfo.reject_cmdq = FALSE;
        pstDevPassRes->stDevPassOpsInfo.u32CmdqBufSize = 0x4000;
    }
    else
    {
        pstDevPassRes->stDevPassOpsInfo.reject_cmdq = TRUE;
        pstDevPassRes->stDevPassOpsInfo.force_accept_multi_inputtsk_count = MI_DIVP_MAX_INPUT_TASKS;
    }

    memset(&stModInfo, 0, sizeof(stModInfo));
    stModInfo.eModuleId = E_MI_MODULE_ID_DIVP;
    stModInfo.u32DevId = 0;
    stModInfo.u32DevInputPortNum = 1;
    stModInfo.u32DevOutputPortNum = 1;
    stModInfo.u32DevChnNum = MI_DIVP_MAX_CHN_NUM;
    stModInfo.u32DevPassNum = 1;
    stModInfo.u32ThreadPriority = thread_priority;
    if (bMmuMma)
        stModInfo.bEnableMmu = TRUE;
    stModInfo.astDevPassOps[0] = pstDevPassRes->stDevPassOpsInfo;

    memset(&stModuleProcfsOps, 0, sizeof(stModuleProcfsOps));
    stModuleProcfsOps.OnDumpDevAttr = _MI_DIVP_OnDumpDevAttr;
    stModuleProcfsOps.OnDumpChannelAttr = _MI_DIVP_OnDumpChannelAttr;
    stModuleProcfsOps.OnDumpInputPortAttr = _MI_DIVP_OnDumpInputPortAttr;
    stModuleProcfsOps.OnDumpOutPortAttr = _MI_DIVP_OnDumpOutPortAttr;
    stModuleProcfsOps.OnHelp = _MI_DIVP_OnHelp;

    pstDevRes->hMiDev = mi_sys_RegisterDev(&stModInfo, pstDevRes, &stModuleProcfsOps, MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
    if (pstDevRes->hMiDev == NULL)
    {
        DBG_ERR(2738, "Fail to register dev");
        CamOsTsemDeinit(&pstDevRes->DevCtxSem);
        CamOsTcondDeinit(&pstDevRes->TaskWaitCond);
        _MI_DIVP_ReleaseDev();
        return MI_DIVP_ERR_NO_RESOUCE;
    }
    mi_sys_RegistCommand("checkframeid", 2, _MI_DIVP_CheckFrameID, pstDevRes->hMiDev);
    mi_sys_RegistCommand("processonechannel", 2, _MI_DIVP_ProcessOneChnl, pstDevRes->hMiDev);
    mi_sys_RegistCommand("stoponechannel", 2, _MI_DIVP_StopOneChnl, pstDevRes->hMiDev);
    mi_sys_RegistCommand("debug", 1, _MI_DIVP_DebugTraceOnOff, pstDevRes->hMiDev);

    MHAL_DIVP_GetIrqNum(&u32IrqId);
    DBG_INFO(2747, "u32IrqId = %d.\n", u32IrqId);
    s32IrqRet = request_threaded_irq(u32IrqId, mi_divp_Isr, NULL, IRQF_ONESHOT, "mi_divp_isr", pstDevRes);
    if (s32IrqRet != 0)
        DBG_ERR(2761, "request_irq failed. u32IrqId = %u, s32IrqRet = %d.\n\n ", u32IrqId, s32IrqRet);
    MHAL_DIVP_EnableFrameDoneIsr(TRUE);

    if (!DIVP_IS_CHN_CREATED(2765, MI_DIVP_SCL_CHN))
    {
        MI_DIVP_ChnAttr_t stChnAttr;

        memset(&stChnAttr, 0, sizeof(stChnAttr));
        stChnAttr.u32MaxWidth = MI_DIVP_MAX_SIZE;
        stChnAttr.u32MaxHeight = MI_DIVP_MAX_SIZE;
        MI_IMPL_DIVP_CreateChn(MI_DIVP_SCL_CHN, &stChnAttr);
    }
    DBG_EXIT_OK(2773);

    return MI_SUCCESS;
}

MI_S32 mi_divp_DeInit(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_U32 u32Index = 0;
    MI_U32 u32IrqId = 0;

    if (!pstDevRes->bInit)
    {
        DBG_WRN(2791, "Already deinit\n");
        return MI_SUCCESS;
    }

    if (DIVP_IS_CHN_CREATED(2795, MI_DIVP_SCL_CHN))
    {
        MI_IMPL_DIVP_DestroyChn(MI_DIVP_SCL_CHN);
        _gpstDivpScalingPendingTask = NULL;
    }
    for (u32Index = 0; u32Index < MI_DIVP_MAX_CHN_NUM; u32Index++)
    {
        MI_IMPL_DIVP_StopChn(u32Index);
        MI_IMPL_DIVP_DestroyChn(u32Index);
        CamOsTsemDeinit(&pstDevRes->ChnCtxSem[u32Index]);
        DBG_INFO(2806, "Force destroying channel %u.\n", u32Index);
    }
    CamOsTsemDeinit(&pstDevRes->DevCtxSem);
    CamOsTcondDeinit(&pstDevRes->TaskWaitCond);
    MHAL_DIVP_EnableFrameDoneIsr(FALSE);
    MHAL_DIVP_GetIrqNum(&u32IrqId);
    free_irq(u32IrqId, pstDevRes);
    s32Ret = mi_sys_UnRegisterDev(pstDevRes->hMiDev);
    if (s32Ret != MI_SUCCESS)
        DBG_ERR(2823, "mi_sys_UnRegisterDev failed ret:[%x]\n", s32Ret);

    if (_MI_DIVP_ReleaseDev() != MI_SUCCESS)
        s32Ret = MI_DIVP_ERR_FAILED;

    return s32Ret;
}

MI_S32 MI_IMPL_DIVP_CreateChn(MI_DIVP_CHN DivpChn, MI_DIVP_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_DIVP_DeviceId_e eDevId = E_MHAL_DIVP_Device0;
    MI_SYS_FrameBufExtraConfig_t stInputAlignment;
    MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_DIVP_ChnRes_t *pstChnRes;

    DIVP_CHECK_CHNID(2875, DivpChn);
    DIVP_CHECK_POINTER(2875, pstAttr);
    DBG_ENTER_ARG(2882, "DivpChn = %d, bHorMirror = %d, bVerMirror = %d, eDiType = %d,            eRotateType = %d, eTnrLevel = %d, u32MaxWidth = %u, u32MaxHeight = %u,            crop(x, y, w, h) = (%u, %u, %u, %u). \n",
                  DivpChn, pstAttr->bHorMirror, pstAttr->bVerMirror, pstAttr->eDiType, pstAttr->eRotateType, pstAttr->eTnrLevel,
                  pstAttr->u32MaxWidth, pstAttr->u32MaxHeight, pstAttr->stCropRect.u16X, pstAttr->stCropRect.u16Y,
                  pstAttr->stCropRect.u16Width, pstAttr->stCropRect.u16Height);

    if (pstDevRes->pastChnRes[DivpChn] != NULL)
    {
        DBG_WRN(2888, "chn[%d] has been created\n", DivpChn);
        return MI_DIVP_ERR_HAS_CREATED;
    }
    if (pstDevRes->u32ChnNum > MI_DIVP_MAX_CHN_NUM)
    {
        DBG_ERR(2894, "max chn num has been created\n");
        return MI_DIVP_ERR_NO_RESOUCE;
    }
    pstChnRes = CamOsMemCacheAlloc(&pstDevRes->ChnResCachep);
    if (pstChnRes == NULL)
    {
        DBG_ERR(2902, "alloc chnres failed\n");
        return MI_DIVP_ERR_NO_RESOUCE;
    }
    memset(pstChnRes, 0, sizeof(*pstChnRes));
    mutex_lock(&_stChnResMutex); /* the reports in /proc see it from here on */
    pstDevRes->pastChnRes[DivpChn] = pstChnRes;
    mutex_unlock(&_stChnResMutex);

    s32Ret = _MI_DIVP_CheckAttrValue(pstAttr);
    if (s32Ret == MI_SUCCESS)
    {
        if (MHAL_DIVP_CreateInstance(eDevId, pstAttr->u32MaxWidth, pstAttr->u32MaxHeight, mi_divp_Alloc, mi_divp_Free, DivpChn, &pstChnRes->pHalCtx) == MI_SUCCESS)
        {
            CamOsTsemDown(&pstDevRes->ChnCtxSem[DivpChn]);
            pstChnRes->u32ChnId = DivpChn;
            pstChnRes->eChnStatus = E_MI_DIVP_CHN_CREATED;
            pstChnRes->stChnAttrPre.u32MaxWidth = pstAttr->u32MaxWidth;
            pstChnRes->stChnAttrPre.u32MaxHeight = pstAttr->u32MaxHeight;
            pstChnRes->stChnAttrPre.bHorMirror = FALSE;
            pstChnRes->stChnAttrPre.bVerMirror = FALSE;
            pstChnRes->stChnAttrPre.eDiType = E_MI_DIVP_DI_TYPE_NUM;
            pstChnRes->stChnAttrPre.eRotateType = E_MI_SYS_ROTATE_NONE;
            pstChnRes->stChnAttrPre.eTnrLevel = E_MI_DIVP_TNR_LEVEL_NUM;
            pstChnRes->bChnAttrChg = TRUE;
            pstDevRes->u32ChnNum++;
            memcpy(&pstChnRes->stChnAttr, pstAttr, sizeof(MI_DIVP_ChnAttr_t));
            memcpy(&pstChnRes->stChnAttrOrg, pstAttr, sizeof(MI_DIVP_ChnAttr_t));
            CamOsAtomicSet(&pstChnRes->ChnEnqueueTaskCnt, 0);
            memset(&_astRefresh[DivpChn], 0, sizeof(_astRefresh[DivpChn]));

            memset(&stInputAlignment, 0, sizeof(stInputAlignment));
            if (pstAttr->eRotateType != E_MI_SYS_ROTATE_NONE)
            {
                stInputAlignment.u16BufHAlignment = 32;
                stInputAlignment.u16BufVAlignment = 32;
                stInputAlignment.bClearPadding = FALSE;
                if (mi_sys_SetInputPortBufExtConf(pstDevRes->hMiDev, DivpChn, 0, 0, &stInputAlignment) != MI_SUCCESS)
                    DBG_ERR(2943, "Chnid %d Set Input port ext conf\n", DivpChn);
            }
            else
            {
                stInputAlignment.u16BufHAlignment = 32; // room for _MI_DIVP_GoodInputWidth
                stInputAlignment.u16BufVAlignment = 2;
                stInputAlignment.bClearPadding = FALSE;
                if (mi_sys_SetInputPortBufExtConf(pstDevRes->hMiDev, DivpChn, 0, 0, &stInputAlignment) != MI_SUCCESS)
                    DBG_ERR(2953, "Chnid %d Set Input port ext conf\n", DivpChn);
            }
            CamOsTsemUp(&pstDevRes->ChnCtxSem[DivpChn]);
            goto EXIT;
        }
        else
        {
            DBG_ERR(2960, "Fail to create chn[%d] instance in HAL layer.\n", DivpChn);
            s32Ret = MI_DIVP_ERR_FAILED;
        }
    }
    else
    {
        DBG_ERR(2968, "Fail to create chn[%d], invalid input parameter.\n", DivpChn);
        s32Ret = MI_DIVP_ERR_FAILED;
    }
    _MI_DIVP_FreeChnRes(pstDevRes, DivpChn);
EXIT:
    DBG_EXIT_OK(2974);

    return s32Ret;
}

MI_S32 MI_IMPL_DIVP_DestroyChn(MI_DIVP_CHN DivpChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_DIVP_ChnRes_t *pstChnRes;

    DIVP_CHECK_CHNID(2984, DivpChn);
    DBG_ENTER_ARG(2985, "DivpChn = %d.\n", DivpChn);

    pstChnRes = pstDevRes->pastChnRes[DivpChn];
    if (!DIVP_IS_CHN_CREATED(2988, DivpChn))
        return MI_SUCCESS;
    if (pstChnRes->eChnStatus == E_MI_DIVP_CHN_STARTED)
    {
        DBG_EXIT_ERR(2997, "destroy channel fail. channel is not stoped. u32ChnId = %d.\n", DivpChn);
        s32Ret = MI_DIVP_ERR_CHN_NOT_STOPED;
        goto EXIT;
    }

    DIVP_WAIT_EVENT(CamOsAtomicRead(&pstChnRes->ChnEnqueueTaskCnt) == 0, 3000);
    if (CamOsAtomicRead(&pstChnRes->ChnEnqueueTaskCnt) != 0)
        DBG_WRN(3006, "chn:%d EnqueueTaskCnt:%d\n", DivpChn, CamOsAtomicRead(&pstChnRes->ChnEnqueueTaskCnt));

    CamOsTsemDown(&pstDevRes->ChnCtxSem[DivpChn]);
    if (MHAL_DIVP_DestroyInstance(pstChnRes->pHalCtx) == MI_SUCCESS)
    {
        _MI_DIVP_FreeChnRes(pstDevRes, DivpChn);
        pstDevRes->u32ChnNum--;
    }
    else
    {
        DBG_ERR(3018, "Fail to destroy chn[%d]. s32Ret = %d \n", DivpChn, s32Ret);
        s32Ret = MI_DIVP_ERR_FAILED;
    }
    CamOsTsemUp(&pstDevRes->ChnCtxSem[DivpChn]);

EXIT:
    DBG_EXIT_OK(3025);

    return s32Ret;
}

MI_S32 MI_IMPL_DIVP_SetChnAttr(MI_DIVP_CHN DivpChn, MI_DIVP_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DIVP_ChnRes_t *pstChnRes;

    DIVP_CHECK_CHNID(3034, DivpChn);
    DIVP_CHECK_POINTER(3035, pstAttr);

    CamOsTsemDown(&_stModRes.stDevRes.ChnCtxSem[DivpChn]);
    pstChnRes = _stModRes.stDevRes.pastChnRes[DivpChn];
    if (!DIVP_IS_CHN_CREATED(3038, DivpChn))
    {
        CamOsTsemUp(&_stModRes.stDevRes.ChnCtxSem[DivpChn]);
        return E_MI_ERR_FAILED;
    }

    DBG_ENTER_ARG(3051, "DivpChn = %d, bHorMirror = %d, bVerMirror = %d,               eDiType = %d, eRotateType = %d, eTnrLevel = %d,               u32MaxWidth = %u, u32MaxHeight = %u, crop(x, y, w, h) = (%u, %u, %u, %u). \n",
                  DivpChn, pstAttr->bHorMirror, pstAttr->bVerMirror, pstAttr->eDiType, pstAttr->eRotateType, pstAttr->eTnrLevel,
                  pstAttr->u32MaxWidth, pstAttr->u32MaxHeight, pstAttr->stCropRect.u16X, pstAttr->stCropRect.u16Y,
                  pstAttr->stCropRect.u16Width, pstAttr->stCropRect.u16Height);
    if (_MI_DIVP_CheckAttrValue(pstAttr) == MI_SUCCESS)
    {
        if (memcmp(&pstChnRes->stChnAttr, pstAttr, sizeof(MI_DIVP_ChnAttr_t)) != 0)
        {
            pstChnRes->bChnAttrChg = TRUE;
            memcpy(&pstChnRes->stChnAttr, pstAttr, sizeof(MI_DIVP_ChnAttr_t));
            memcpy(&pstChnRes->stChnAttrOrg, pstAttr, sizeof(MI_DIVP_ChnAttr_t));
        }
    }
    else
    {
        DBG_ERR(3064, "invalid channel attribute!!\n");
        s32Ret = MI_DIVP_ERR_INVALID_PARAM;
    }
    CamOsTsemUp(&_stModRes.stDevRes.ChnCtxSem[DivpChn]);
    DBG_INFO(3069, "s32Ret = 0x%x.\n", s32Ret);

    return s32Ret;
}

MI_S32 MI_IMPL_DIVP_GetChnAttr(MI_DIVP_CHN DivpChn, MI_DIVP_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DIVP_ChnRes_t *pstChnRes;

    DIVP_CHECK_CHNID(3078, DivpChn);
    DIVP_CHECK_POINTER(3079, pstAttr);
    DBG_ENTER_ARG(3080, "Chn%d\n", DivpChn);

    CamOsTsemDown(&_stModRes.stDevRes.ChnCtxSem[DivpChn]);
    pstChnRes = _stModRes.stDevRes.pastChnRes[DivpChn];
    if (!DIVP_IS_CHN_CREATED(3083, DivpChn))
    {
        CamOsTsemUp(&_stModRes.stDevRes.ChnCtxSem[DivpChn]);
        return E_MI_ERR_FAILED;
    }
    memcpy(pstAttr, &pstChnRes->stChnAttr, sizeof(MI_DIVP_ChnAttr_t));
    CamOsTsemUp(&_stModRes.stDevRes.ChnCtxSem[DivpChn]);
    DBG_EXIT_ARG(3098, "DivpChn = %d, bHorMirror = %d, bVerMirror = %d,                 eDiType = %d, eRotateType = %d, eTnrLevel = %d,                 u32MaxWidth = %u, u32MaxHeight = %u, crop(x, y, w, h) = (%u, %u, %u, %u). s32Ret = 0x%x.\n",
                 DivpChn, pstAttr->bHorMirror, pstAttr->bVerMirror, pstAttr->eDiType, pstAttr->eRotateType, pstAttr->eTnrLevel,
                 pstAttr->u32MaxWidth, pstAttr->u32MaxHeight, pstAttr->stCropRect.u16X, pstAttr->stCropRect.u16Y,
                 pstAttr->stCropRect.u16Width, pstAttr->stCropRect.u16Height, s32Ret);

    return s32Ret;
}

MI_S32 MI_IMPL_DIVP_StartChn(MI_DIVP_CHN DivpChn)
{
    MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_DIVP_ChnRes_t *pstChnRes;

    DIVP_CHECK_CHNID(3108, DivpChn);
    DBG_ENTER_ARG(3109, "DivpChn = %d.\n", DivpChn);

    CamOsTsemDown(&pstDevRes->ChnCtxSem[DivpChn]);
    pstChnRes = pstDevRes->pastChnRes[DivpChn];
    if (!DIVP_IS_CHN_CREATED(3114, DivpChn))
    {
        CamOsTsemUp(&pstDevRes->ChnCtxSem[DivpChn]);
        return E_MI_ERR_FAILED;
    }
    if (!pstChnRes->bStart)
    {
        pstChnRes->eChnStatus = E_MI_DIVP_CHN_STARTED;
        _astRefresh[DivpChn].bStarted = TRUE;
        mi_sys_EnableOutputPort(pstDevRes->hMiDev, DivpChn, 0, 0);
        mi_sys_EnableInputPort(pstDevRes->hMiDev, DivpChn, 0, 0);
        mi_sys_EnableChannel(pstDevRes->hMiDev, DivpChn);
        pstChnRes->bStart = TRUE;
    }
    CamOsTsemUp(&pstDevRes->ChnCtxSem[DivpChn]);
    DBG_EXIT_OK(3131);

    return MI_SUCCESS;
}

MI_S32 MI_IMPL_DIVP_StopChn(MI_DIVP_CHN DivpChn)
{
    MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_DIVP_ChnRes_t *pstChnRes;

    DBG_ENTER(3140);
    DIVP_CHECK_CHNID(3140, DivpChn);

    CamOsTsemDown(&pstDevRes->ChnCtxSem[DivpChn]);
    pstChnRes = pstDevRes->pastChnRes[DivpChn];
    if (!DIVP_IS_CHN_CREATED(3144, DivpChn))
    {
        CamOsTsemUp(&pstDevRes->ChnCtxSem[DivpChn]);
        return MI_SUCCESS;
    }

    if (pstChnRes->bStart == TRUE)
    {
        if (pstChnRes->eChnStatus < E_MI_DIVP_CHN_STOPED)
            pstChnRes->eChnStatus = E_MI_DIVP_CHN_STOPED;
        else
            DBG_INFO(3160, "channel has been stoped. eChnStatus = %u.\n", pstChnRes->eChnStatus);
        _astRefresh[DivpChn].bStarted = FALSE;
        _astRefresh[DivpChn].bRequest = FALSE;
        _astRefresh[DivpChn].bPark = FALSE;
        mi_sys_DisableChannel(pstDevRes->hMiDev, DivpChn);
        mi_sys_DisableOutputPort(pstDevRes->hMiDev, DivpChn, 0, 0);
        mi_sys_DisableInputPort(pstDevRes->hMiDev, DivpChn, 0, 0);
        pstChnRes->bStart = FALSE;
    }
    CamOsTsemUp(&pstDevRes->ChnCtxSem[DivpChn]);
    DBG_EXIT_OK(3169);

    return MI_SUCCESS;
}

MI_S32 MI_IMPL_DIVP_RefreshChn(MI_DIVP_CHN DivpChn)
{
    MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_DIVP_Refresh_t *pstRefresh;

    DBG_ENTER(3175);
    DIVP_CHECK_CHNID(3175, DivpChn);
    DBG_ENTER_ARG(3176, "DivpChn = %u. \n", DivpChn);

    pstRefresh = &_astRefresh[DivpChn];
    CamOsTsemDown(&pstDevRes->ChnCtxSem[DivpChn]);
    if (!DIVP_IS_CHN_CREATED(3242, DivpChn))
    {
        CamOsTsemUp(&pstDevRes->ChnCtxSem[DivpChn]);
        return E_MI_ERR_FAILED;
    }
    if (pstRefresh->bUsed && pstRefresh->bStarted && (pstRefresh->pstLastTask != NULL || pstRefresh->bPark))
    {
        pstRefresh->bRequest = TRUE;
        mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, pstDevRes->stDevPassRes.u8PassId);
    }
    pstRefresh->bUsed = TRUE;
    CamOsTsemUp(&pstDevRes->ChnCtxSem[DivpChn]);
    DBG_EXIT_OK(3178);

    return MI_SUCCESS;
}

MI_S32 MI_IMPL_DIVP_SetOutputPortAttr(MI_DIVP_CHN DivpChn, MI_DIVP_OutputPortAttr_t *pstOutputPortAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_DIVP_ChnRes_t *pstChnRes;
    MI_SYS_FrameBufExtraConfig_t stOutputBuffAlignment;

    DIVP_CHECK_CHNID(3189, DivpChn);
    DIVP_CHECK_POINTER(3190, pstOutputPortAttr);
    DBG_ENTER_ARG(3193, "DivpChn = %d. port Width = %u, Height = %u, pixelformat = %u, eCompressMode = %d.\n", DivpChn,
                  pstOutputPortAttr->u32Width, pstOutputPortAttr->u32Height, pstOutputPortAttr->ePixelFormat, pstOutputPortAttr->eCompMode);

    CamOsTsemDown(&pstDevRes->ChnCtxSem[DivpChn]);
    pstChnRes = pstDevRes->pastChnRes[DivpChn];
    if (DIVP_IS_CHN_CREATED(3197, DivpChn))
{
    if (pstOutputPortAttr->u32Width > MI_DIVP_MAX_SIZE || pstOutputPortAttr->u32Width < 64
        || pstOutputPortAttr->u32Height > MI_DIVP_MAX_SIZE || pstOutputPortAttr->u32Height < 4
        || (pstOutputPortAttr->ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV
            && pstOutputPortAttr->ePixelFormat != E_MI_SYS_PIXEL_FRAME_ARGB8888
            && pstOutputPortAttr->ePixelFormat != E_MI_SYS_PIXEL_FRAME_ABGR8888
            && pstOutputPortAttr->ePixelFormat != E_MI_SYS_PIXEL_FRAME_RGB565
            && pstOutputPortAttr->ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420
            && pstOutputPortAttr->ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_MST_420)
        || pstOutputPortAttr->eCompMode != E_MI_SYS_COMPRESS_MODE_NONE)
    {
        DBG_ERR(3216, "invalid output port attribute!!\n");
        s32Ret = MI_DIVP_ERR_INVALID_PARAM;
    }
    else
    {
        memcpy(&pstChnRes->stOutputPortAttr, pstOutputPortAttr, sizeof(MI_DIVP_OutputPortAttr_t));
        if (pstChnRes->stChnAttr.eRotateType != E_MI_SYS_ROTATE_NONE)
        {
            pstChnRes->stOutputPortAttr.u32Width = ALIGN(pstOutputPortAttr->u32Width, 32);
            pstChnRes->stOutputPortAttr.u32Height = ALIGN(pstOutputPortAttr->u32Height, 32);
        }
        memset(&stOutputBuffAlignment, 0, sizeof(stOutputBuffAlignment));
        stOutputBuffAlignment.u16BufHAlignment = 16;
        stOutputBuffAlignment.u16BufVAlignment = 2;
        stOutputBuffAlignment.u16BufChromaAlignment = 2;
        stOutputBuffAlignment.bClearPadding = FALSE;
        if (mi_sys_SetOutputPortBufExtConf(pstDevRes->hMiDev, DivpChn, 0, 0, &stOutputBuffAlignment) != MI_SUCCESS)
            DBG_ERR(3235, "chnid:%d set output buff align failed\n", DivpChn);
    }
    CamOsTsemUp(&pstDevRes->ChnCtxSem[DivpChn]);
    DBG_EXIT_ARG(3243, "DivpChn = %d. port Width = %u, Height = %u, pixelformat = %u, eCompressMode = %d.\n", DivpChn,
                 pstChnRes->stOutputPortAttr.u32Width, pstChnRes->stOutputPortAttr.u32Height,
                 pstChnRes->stOutputPortAttr.ePixelFormat, pstChnRes->stOutputPortAttr.eCompMode);

    return s32Ret;
}
        CamOsTsemUp(&pstDevRes->ChnCtxSem[DivpChn]);
        return E_MI_ERR_FAILED;

}

MI_S32 MI_IMPL_DIVP_GetOutputPortAttr(MI_DIVP_CHN DivpChn, MI_DIVP_OutputPortAttr_t *pstOutputPortAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DIVP_ChnRes_t *pstChnRes;

    DIVP_CHECK_CHNID(3253, DivpChn);
    DIVP_CHECK_POINTER(3254, pstOutputPortAttr);
    DBG_ENTER_ARG(3255, "chn%d\n", DivpChn);

    CamOsTsemDown(&_stModRes.stDevRes.ChnCtxSem[DivpChn]);
    pstChnRes = _stModRes.stDevRes.pastChnRes[DivpChn];
    if (!DIVP_IS_CHN_CREATED(3258, DivpChn))
    {
        CamOsTsemUp(&_stModRes.stDevRes.ChnCtxSem[DivpChn]);
        return E_MI_ERR_FAILED;
    }
    memcpy(pstOutputPortAttr, &pstChnRes->stOutputPortAttr, sizeof(MI_DIVP_OutputPortAttr_t));
    CamOsTsemUp(&_stModRes.stDevRes.ChnCtxSem[DivpChn]);
    DBG_EXIT_ARG(3270, "DivpChn = %d. port Width = %u, Height = %u, pixelformat = %u, eCompressMode = %d, s32Ret = 0x%x\n", DivpChn,
                 pstOutputPortAttr->u32Width, pstOutputPortAttr->u32Height, pstOutputPortAttr->ePixelFormat, pstOutputPortAttr->eCompMode, s32Ret);

    return s32Ret;
}

MI_S32 MI_IMPL_DIVP_StretchBuf(MI_DIVP_DirectBuf_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcCrop, MI_DIVP_DirectBuf_t *pstDstBuf)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    DIVP_Scaling_Task_t *pstSclTask = NULL;

    if (pstSrcBuf == NULL || pstDstBuf == NULL)
    {
        DBG_ERR(3285, "parameter is invalid\n");
        return E_MI_ERR_FAILED;
    }
    pstSclTask = CamOsMemAlloc(sizeof(DIVP_Scaling_Task_t));
    if (pstSclTask == NULL)
    {
        DBG_ERR(3292, "alloc SclTask failed\n");
        return E_MI_ERR_FAILED;
    }
    memset(pstSclTask, 0, sizeof(DIVP_Scaling_Task_t));

    pstSclTask->srcFrameData.ePixelFormat = pstSrcBuf->ePixelFormat;
    pstSclTask->srcFrameData.phyAddr[0] = pstSrcBuf->phyAddr[0];
    pstSclTask->srcFrameData.phyAddr[1] = pstSrcBuf->phyAddr[1];
    pstSclTask->srcFrameData.u16Width = pstSrcBuf->u32Width;
    pstSclTask->srcFrameData.u16Height = pstSrcBuf->u32Height;
    pstSclTask->srcFrameData.u32Stride[0] = pstSrcBuf->u32Stride[0];
    pstSclTask->srcFrameData.u32Stride[1] = pstSrcBuf->u32Stride[1];

    pstSclTask->dstFrameData.ePixelFormat = pstDstBuf->ePixelFormat;
    pstSclTask->dstFrameData.phyAddr[0] = pstDstBuf->phyAddr[0];
    pstSclTask->dstFrameData.phyAddr[1] = pstDstBuf->phyAddr[1];
    pstSclTask->dstFrameData.u16Width = pstDstBuf->u32Width;
    pstSclTask->dstFrameData.u16Height = pstDstBuf->u32Height;
    pstSclTask->dstFrameData.u32Stride[0] = pstDstBuf->u32Stride[0];
    pstSclTask->dstFrameData.u32Stride[1] = pstDstBuf->u32Stride[1];

    if (pstSrcCrop != NULL)
    {
        memcpy(&pstSclTask->stSrcCrop, pstSrcCrop, sizeof(MI_SYS_WindowRect_t));
    }
    else
    {
        pstSclTask->stSrcCrop.u16X = 0;
        pstSclTask->stSrcCrop.u16Y = 0;
        pstSclTask->stSrcCrop.u16Width = pstSrcBuf->u32Width;
        pstSclTask->stSrcCrop.u16Height = pstSrcBuf->u32Height;
    }
    pstSclTask->finish_notifier_call = _MI_DIVP_SclTaskFinishNotifer;

    while (1)
    {
        s32Ret = mi_divp_EnqueueSclTask(pstSclTask);
        if (s32Ret != E_MI_SYS_TASK_RETRY_LATER)
            break;
        DIVP_WAIT_EVENT(CamOsAtomicRead(&pstDevRes->DevEnqueueTaskCnt) == 0, 100);
    }
    if (s32Ret != E_MI_SYS_TASK_RUNING)
    {
        DBG_ERR(3336, "Enqueue SclTask Failed\n");
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }

    while (1)
    {
        DIVP_WAIT_EVENT(pstSclTask->bFinished == TRUE, MI_DIVP_STRETCH_TIMEOUT_MS);
        if (pstSclTask->bFinished != TRUE)
        {
            DBG_ERR(3345, "Process SclTask Timeout\n");
            s32Ret = E_MI_ERR_FAILED;
            goto EXIT;
        }
        if (!EnMultiStepScaling || !gstPendingMultiStepScalingTask.bNeedMultiStepScaling)
            break;
        pstSclTask->bFinished = FALSE;
        s32Ret = _MI_DIVP_MultiStepScalingFunc(pstDevRes->pastChnRes[MI_DIVP_SCL_CHN], &gstPendingMultiStepScalingTask.stInputInfo,
                                               &gstPendingMultiStepScalingTask.stOutputInfo, NULL);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3441, "multi step scaling failed\n");
            s32Ret = E_MI_ERR_FAILED;
            goto EXIT;
        }
    }

EXIT:
    if (_gpstDivpScalingPendingTask == pstSclTask)
    {
        gstPendingMultiStepScalingTask.bNeedMultiStepScaling = FALSE;
        _gpstDivpScalingPendingTask = NULL;
    }
    CamOsMemRelease(pstSclTask);

    return s32Ret;
}
