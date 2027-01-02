#include <linux/mutex.h>
#include "cam_os_wrapper.h"
#include "cam_os_condition.h"
#include "cam_os_util_list.h"
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/string.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/jiffies.h>
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_sys_debug.h"
#include "mi_print.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_rgn_internal.h"
#include "mi_divp_datatype.h"
#include "mi_divp_datatype_internal.h"
#include "mhal_divp.h"
#include "mi_divp_impl.h"

MI_S32 mi_divp_Alloc(MI_U8 *pu8MMAHeapName, MI_U32 u32Size, MI_U64 *pu64Addr);
MI_S32 mi_divp_Free(MI_U64 u64Addr);

#define DBG_ENTER(line) MI_SYS_DBG_PRINT(MI_DBG_API, line, "\033[1;36m>>>%s[%d] ", "\n")
#define DBG_ENTER_ARG(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_API, line, "\033[1;36m>>>%s[%d] \n", fmt, ##args)
#define DBG_EXIT_OK(line) MI_SYS_DBG_PRINT(MI_DBG_API, line, "\033[1;36m<<<%s[%d] ", "\n")
#define DBG_EXIT_ARG(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_API, line, "\033[1;36m<<<%s[%d] \n", fmt, ##args)
#define DBG_EXIT_ERR(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_ERR, line, "\033[1;31m<<<%s[%d] ", fmt, ##args)

#define MI_DIVP_MAX_CHN_NUM 16
#define MI_DIVP_SCL_CHN MI_DIVP_MAX_CHN_NUM
#define MI_DIVP_MAX_SIZE 3840
#define MI_DIVP_MAX_STRETCH_WIDTH 5376
#define MI_DIVP_CAPS_SUPPORT 0x1
#define MI_DIVP_CAPS_REALTIME 0x2
#define MI_DIVP_PROC_CMD_FAILED 0x200
#define MI_DIVP_MULTI_STEP_BUF_SIZE 0x3f480

#define DIVP_MIN(type, a, b) ({ type _a = (a); type _b = (b); _a < _b ? _a : _b; })
#define DIVP_MAX(type, a, b) ({ type _a = (a); type _b = (b); _a > _b ? _a : _b; })

#define DIVP_TRACE(line, fmt, args...)                                                   \
    do                                                                                   \
    {                                                                                    \
        if (gbDivpDebugOn)                                                               \
            CamOsPrintf(KERN_DEBUG "[%s][%d]" fmt, __FUNCTION__, line, ##args);          \
    } while (0)

#define DIVP_IS_CHN_CREATED(line, chn)                                                   \
    ({                                                                                   \
        MI_BOOL bCreated;                                                                \
        MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;                               \
        MI_DIVP_ChnRes_t *pstChnRes = pstDevRes->pastChnRes[chn];                        \
        if (pstChnRes == NULL)                                                           \
        {                                                                                \
            DBG_INFO(line, "chn:%d is not created\n", chn);                              \
            bCreated = FALSE;                                                            \
        }                                                                                \
        else                                                                             \
        {                                                                                \
            bCreated = TRUE;                                                             \
        }                                                                                \
        bCreated;                                                                        \
    })

#define DIVP_CHECK_CHNID(line, chn)                                                      \
    do                                                                                   \
    {                                                                                    \
        if ((MI_U32)(chn) >= MI_DIVP_MAX_CHN_NUM)                                        \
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

typedef struct
{
    MHAL_DIVP_InputInfo_t stInputInfo;
    MHAL_DIVP_OutPutInfo_t stOutputInfo;
    MI_BOOL bNeedProcessLater;
} MI_DIVP_MultiStepProcessTask_t;

struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *proc_dir_entry);

static MI_DIVP_ModRes_t _stModRes;
static MI_BOOL gbDivpDebugOn;
static MI_PHY gphyMultiProcessBufAddr;
static MI_U32 gu32TotalRequireTmpSize;
static MI_DIVP_MultiStepProcessTask_t gstMultiStepProcessTask;
static DIVP_Scaling_Task_t *_gpstDivpScalingPendingTask;
MI_DIVP_ProcDebugInfo_t gstProcDebugInfo;

static MI_BOOL gbStretchTriggered;
static int max_task;
module_param(max_task, int, 0644);
MODULE_PARM_DESC(max_task, "max task");
static bool bDrop;
module_param(bDrop, bool, 0644);
MODULE_PARM_DESC(bDrop, "drop when no output buffer");
static bool EnMultiStepScaling;
module_param(EnMultiStepScaling, bool, 0644);
MODULE_PARM_DESC(EnMultiStepScaling, "enable/disable multi step scaling func");
static int thread_priority = 98;
module_param(thread_priority, int, 0644);
MODULE_PARM_DESC(thread_priority, "set divp work thread priority");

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

static MI_BOOL _MI_DIVP_IsHwInputWidthLimit(MI_U16 u16InputWidth)
{
    MI_U8 u8Index;
    const MI_U16 au16HwInputWidthLimit[34] = {
        1072, 1136, 1168, 1264, 1328, 1424, 1552, 1616, 1648, 1712, 1744, 1808,
        2032, 2096, 2192, 2224, 2384, 2416, 2512, 2608, 2672, 2768, 2864, 2896,
        3056, 3088, 3152, 3184, 3376, 3568, 3632, 3664, 3728, 3824,
    };

    for (u8Index = 0; u8Index < 34; u8Index++)
    {
        if (u16InputWidth == au16HwInputWidthLimit[u8Index])
            return TRUE;
    }

    return FALSE;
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
            DBG_ERR(174, " invalid di type = %u.\n", eMiDiType);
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
            DBG_ERR(209, " invalid rotate type = %u.\n", eSysRotateType);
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
            DBG_ERR(240, " invalid Tnr level = %u.\n", eMiTnrLevel);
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
    DIVP_PIXEL_CASE(from, to, dst, YUV_SEMIPLANAR_420_NV21);         \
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

static inline void _MI_DIVP_DumpFrameInfo(MI_U32 u32ChnId)
{
    MI_DIVP_ChnRes_t *pstChnRes = _stModRes.stDevRes.pastChnRes[u32ChnId];

    if (DIVP_IS_CHN_CREATED(501, u32ChnId))
    {
        DBG_WRN(505, "------------------chn[%d] DivpInputInfo------------------\n", u32ChnId);
        DBG_WRN(506, "buffaddr[0x%llx,0x%llx,0x%llx] buffstride[%d,%d,%d] InputW:%d InputH:%d crop_x:%d crop_y:%d crop_w:%d crop_h:%d\n",
                pstChnRes->stInputInfoPre.u64Phyaddr[0], pstChnRes->stInputInfoPre.u64Phyaddr[1], pstChnRes->stInputInfoPre.u64Phyaddr[2],
                pstChnRes->stInputInfoPre.u32Stride[0], pstChnRes->stInputInfoPre.u32Stride[1], pstChnRes->stInputInfoPre.u32Stride[2],
                pstChnRes->stInputInfoPre.u16Width, pstChnRes->stInputInfoPre.u16Height,
                pstChnRes->stChnAttrPre.stCropRect.u16X, pstChnRes->stChnAttrPre.stCropRect.u16Y,
                pstChnRes->stChnAttrPre.stCropRect.u16Width, pstChnRes->stChnAttrPre.stCropRect.u16Height);
        DBG_WRN(516, "------------------chn[%d] DivpOuputInfo------------------\n", u32ChnId);
        DBG_WRN(517, "buffaddr[0x%llx,0x%llx,0x%llx] buffstride[%d,%d,%d] OutputW:%d OutputH:%d\n",
                pstChnRes->stOutputInfoPre.u64Phyaddr[0], pstChnRes->stOutputInfoPre.u64Phyaddr[1], pstChnRes->stOutputInfoPre.u64Phyaddr[2],
                pstChnRes->stOutputInfoPre.u32Stride[0], pstChnRes->stOutputInfoPre.u32Stride[1], pstChnRes->stOutputInfoPre.u32Stride[2],
                pstChnRes->stOutputInfoPre.u16Width, pstChnRes->stOutputInfoPre.u16Height);
    }
    else
    {
        DBG_WRN(528, "chn[%d] is destroyed\n", u32ChnId);
    }
}

static MI_S32 _MI_DIVP_Crop(MI_DIVP_ChnRes_t *pstChnRes, MI_BOOL bCompressMode, MHAL_DIVP_InputInfo_t *pstHalDivpInputInfo, MI_BOOL bSWCrop)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U16 u16SwCropX_start, u16SwCropY_start, u16SwCropX_end, u16SwCropY_end, u16SwCropW, u16SwCropH;

    DIVP_CHECK_POINTER(534, pstHalDivpInputInfo);

    if (bSWCrop
        && (pstChnRes->stChnAttr.stCropRect.u16X >= 32
            || pstHalDivpInputInfo->u16InputWidth - pstChnRes->stChnAttr.stCropRect.u16X - pstChnRes->stChnAttr.stCropRect.u16Width >= 16
            || pstHalDivpInputInfo->u16InputHeight - pstChnRes->stChnAttr.stCropRect.u16Y - pstChnRes->stChnAttr.stCropRect.u16Height >= 2))
    {
        u16SwCropX_start = pstChnRes->stChnAttr.stCropRect.u16X / 32 * 32;
        u16SwCropY_start = pstChnRes->stChnAttr.stCropRect.u16Y;
        u16SwCropX_end = ALIGN(pstChnRes->stChnAttr.stCropRect.u16X + pstChnRes->stChnAttr.stCropRect.u16Width, 16);
        u16SwCropY_end = ALIGN(pstChnRes->stChnAttr.stCropRect.u16Y + pstChnRes->stChnAttr.stCropRect.u16Height, 2);
        u16SwCropW = DIVP_MIN(int, u16SwCropX_end - u16SwCropX_start, pstHalDivpInputInfo->u16InputWidth - u16SwCropX_start);
        u16SwCropH = DIVP_MIN(int, u16SwCropY_end - u16SwCropY_start, pstHalDivpInputInfo->u16InputHeight - u16SwCropY_start);

        DBG_INFO(554, "(u16SwCropX_start, u16SwCropY_start, u16SwCropW, u16SwCropH) = (%u, %u, %u, %u)\n",
                 u16SwCropX_start, u16SwCropY_start, u16SwCropW, u16SwCropH);

        if (bCompressMode)
        {
            pstHalDivpInputInfo->stMfdecInfo.u16StartX += u16SwCropX_start;
            pstHalDivpInputInfo->stMfdecInfo.u16StartY += u16SwCropY_start;
            pstHalDivpInputInfo->stMfdecInfo.u16Width = ALIGN(u16SwCropW, 32);
            pstHalDivpInputInfo->stMfdecInfo.u16Height = u16SwCropH;
        }
        else
        {
            switch (pstHalDivpInputInfo->ePxlFmt)
            {
                case E_MHAL_PIXEL_FRAME_YUV422_YUYV:
                    pstHalDivpInputInfo->u64BufAddr[0] += u16SwCropY_start * pstHalDivpInputInfo->u16Stride[0] + u16SwCropX_start * 2;
                    break;
                case E_MHAL_PIXEL_FRAME_ARGB8888:
                    pstHalDivpInputInfo->u64BufAddr[0] += u16SwCropY_start * pstHalDivpInputInfo->u16Stride[0] + u16SwCropX_start * 4;
                    break;
                case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420:
                case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
                    pstHalDivpInputInfo->u64BufAddr[0] += u16SwCropY_start * pstHalDivpInputInfo->u16Stride[0] + u16SwCropX_start;
                    pstHalDivpInputInfo->u64BufAddr[1] += u16SwCropY_start / 2 * pstHalDivpInputInfo->u16Stride[1] + u16SwCropX_start;
                    break;
                case E_MHAL_PIXEL_FRAME_YC420_MSTTILE1_H264:
                case E_MHAL_PIXEL_FRAME_YC420_MSTTILE2_H265:
                case E_MHAL_PIXEL_FRAME_YC420_MSTTILE3_H265:
                    if (pstHalDivpInputInfo->eTileMode == E_MHAL_DIVP_TILE_MODE_16x32)
                    {
                        pstHalDivpInputInfo->u64BufAddr[0] += u16SwCropY_start * pstHalDivpInputInfo->u16Stride[0] + u16SwCropX_start * 32;
                        pstHalDivpInputInfo->u64BufAddr[1] += u16SwCropY_start / 2 * pstHalDivpInputInfo->u16Stride[1] + u16SwCropX_start * 32;
                    }
                    else if (pstHalDivpInputInfo->eTileMode == E_MHAL_DIVP_TILE_MODE_32x16)
                    {
                        pstHalDivpInputInfo->u64BufAddr[0] += u16SwCropY_start * pstHalDivpInputInfo->u16Stride[0] + u16SwCropX_start * 16;
                        pstHalDivpInputInfo->u64BufAddr[1] += u16SwCropY_start / 2 * pstHalDivpInputInfo->u16Stride[1] + u16SwCropX_start * 16;
                    }
                    else if (pstHalDivpInputInfo->eTileMode == E_MHAL_DIVP_TILE_MODE_32x32)
                    {
                        pstHalDivpInputInfo->u64BufAddr[0] += u16SwCropY_start * pstHalDivpInputInfo->u16Stride[0] + u16SwCropX_start * 32;
                        pstHalDivpInputInfo->u64BufAddr[1] += u16SwCropY_start / 2 * pstHalDivpInputInfo->u16Stride[1] + u16SwCropX_start * 32;
                    }
                    break;
                default:
                    DBG_ERR(613, "unsupport SW crop. eTileMode = %u.\n", pstHalDivpInputInfo->eTileMode);
                    break;
            }
        }

        pstHalDivpInputInfo->u16InputWidth = u16SwCropW;
        pstHalDivpInputInfo->u16InputHeight = u16SwCropH;
        pstChnRes->stChnAttr.stCropRect.u16X -= u16SwCropX_start;
        pstChnRes->stChnAttr.stCropRect.u16Y -= u16SwCropY_start;
    }

    pstHalDivpInputInfo->stCropWin.u16X = pstChnRes->stChnAttr.stCropRect.u16X;
    pstHalDivpInputInfo->stCropWin.u16Y = pstChnRes->stChnAttr.stCropRect.u16Y;
    pstHalDivpInputInfo->stCropWin.u16Width = pstChnRes->stChnAttr.stCropRect.u16Width;
    pstHalDivpInputInfo->stCropWin.u16Height = pstChnRes->stChnAttr.stCropRect.u16Height;

    if (pstChnRes->stChnAttr.stCropRect.u16X != pstChnRes->stChnAttrPre.stCropRect.u16X
        || pstChnRes->stChnAttr.stCropRect.u16Y != pstChnRes->stChnAttrPre.stCropRect.u16Y
        || pstChnRes->stChnAttr.stCropRect.u16Width != pstChnRes->stChnAttrPre.stCropRect.u16Width
        || pstChnRes->stChnAttr.stCropRect.u16Height != pstChnRes->stChnAttrPre.stCropRect.u16Height)
        pstChnRes->bChnAttrChg = TRUE;

    DBG_INFO(636, "original crop window (%u, %u, %u, %u)\n", pstChnRes->stChnAttrOrg.stCropRect.u16X, pstChnRes->stChnAttrOrg.stCropRect.u16Y,
             pstChnRes->stChnAttrOrg.stCropRect.u16Width, pstChnRes->stChnAttrOrg.stCropRect.u16Height);
    DBG_INFO(639, "current crop window (%u, %u, %u, %u)\n", pstChnRes->stChnAttr.stCropRect.u16X, pstChnRes->stChnAttr.stCropRect.u16Y,
             pstChnRes->stChnAttr.stCropRect.u16Width, pstChnRes->stChnAttr.stCropRect.u16Height);

    return s32Ret;
}

static inline MI_S32 _MI_DIVP_GetInputInfoFromFrameData(MI_DIVP_ChnRes_t *pstChnRes, MI_SYS_FrameData_t *pstFrameData, MHAL_DIVP_InputInfo_t *pstHalDivpInputInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U16 u16ContentCrop_x = pstFrameData->stContentCropWindow.u16X;
    MI_U16 u16ContentCrop_y = pstFrameData->stContentCropWindow.u16Y;
    MI_U16 u16ContentCrop_w = pstFrameData->stContentCropWindow.u16Width;
    MI_U16 u16ContentCrop_h = pstFrameData->stContentCropWindow.u16Height;

    pstHalDivpInputInfo->u64BufAddr[0] = pstFrameData->phyAddr[0];
    pstHalDivpInputInfo->u64BufAddr[1] = pstFrameData->phyAddr[1];
    pstHalDivpInputInfo->u64BufAddr[2] = pstFrameData->phyAddr[2];
    pstHalDivpInputInfo->u16Stride[0] = pstFrameData->u32Stride[0];
    pstHalDivpInputInfo->u16Stride[1] = pstFrameData->u32Stride[1];
    pstHalDivpInputInfo->u16Stride[2] = pstFrameData->u32Stride[2];
    pstHalDivpInputInfo->u16InputWidth = pstFrameData->u16Width;
    pstHalDivpInputInfo->u16InputHeight = pstFrameData->u16Height;
    pstHalDivpInputInfo->ePxlFmt = _MI_DIVP_TransSysPixelFormatToDivpHal(pstFrameData->ePixelFormat);
    pstHalDivpInputInfo->eTileMode = _MI_DIVP_TransSysTileModeToDivpHal(pstFrameData->eTileMode);
    pstHalDivpInputInfo->eScanMode = _MI_DIVP_TransSysScanModeToDivpHal(pstFrameData->eFieldType, pstFrameData->eFrameScanMode);
    pstHalDivpInputInfo->stDiSettings.eFieldType = _MI_DIVP_TransSysFieldTypeToDivpHal(pstFrameData->eFieldType);

    pstHalDivpInputInfo->u32BufSize = pstHalDivpInputInfo->u16InputHeight * pstHalDivpInputInfo->u16Stride[0];
    if (pstHalDivpInputInfo->ePxlFmt == E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420
        || pstHalDivpInputInfo->ePxlFmt == E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21
        || pstHalDivpInputInfo->ePxlFmt == E_MHAL_PIXEL_FRAME_YUV_MST_420)
        pstHalDivpInputInfo->u32BufSize = pstHalDivpInputInfo->u16InputHeight * pstHalDivpInputInfo->u16Stride[0] * 3 / 2;
    else if (pstHalDivpInputInfo->ePxlFmt == E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_422)
        pstHalDivpInputInfo->u32BufSize = pstHalDivpInputInfo->u16InputHeight * pstHalDivpInputInfo->u16Stride[0] * 2;

    if (pstChnRes->stChnAttr.stCropRect.u16Width == 0 || pstChnRes->stChnAttr.stCropRect.u16Height == 0)
    {
        pstChnRes->stChnAttr.stCropRect.u16X = 0;
        pstChnRes->stChnAttr.stCropRect.u16Y = 0;
        pstChnRes->stChnAttr.stCropRect.u16Width = pstHalDivpInputInfo->u16InputWidth;
        pstChnRes->stChnAttr.stCropRect.u16Height = pstHalDivpInputInfo->u16InputHeight;
    }
    else if (pstChnRes->stChnAttr.stCropRect.u16X > pstHalDivpInputInfo->u16InputWidth
             || pstChnRes->stChnAttr.stCropRect.u16Y > pstHalDivpInputInfo->u16InputHeight
             || pstChnRes->stChnAttr.stCropRect.u16X + pstChnRes->stChnAttr.stCropRect.u16Width > pstHalDivpInputInfo->u16InputWidth
             || pstChnRes->stChnAttr.stCropRect.u16Y + pstChnRes->stChnAttr.stCropRect.u16Height > pstHalDivpInputInfo->u16InputHeight)
    {
        if (pstFrameData->ePhylayoutType == REALTIME_FRAME_DATA)
        {
            if (pstChnRes->stChnAttr.stCropRect.u16X > pstHalDivpInputInfo->u16InputWidth
                || pstChnRes->stChnAttr.stCropRect.u16Y > pstHalDivpInputInfo->u16InputHeight)
            {
                pstChnRes->stChnAttr.stCropRect.u16X = 0;
                pstChnRes->stChnAttr.stCropRect.u16Y = 0;
                pstChnRes->stChnAttr.stCropRect.u16Width = pstHalDivpInputInfo->u16InputWidth;
                pstChnRes->stChnAttr.stCropRect.u16Height = pstHalDivpInputInfo->u16InputHeight;
            }
            else
            {
                if (pstChnRes->stChnAttr.stCropRect.u16X + pstChnRes->stChnAttr.stCropRect.u16Width > pstHalDivpInputInfo->u16InputWidth)
                    pstChnRes->stChnAttr.stCropRect.u16Width = pstHalDivpInputInfo->u16InputWidth - pstChnRes->stChnAttr.stCropRect.u16X;
                if (pstChnRes->stChnAttr.stCropRect.u16Y + pstChnRes->stChnAttr.stCropRect.u16Height > pstHalDivpInputInfo->u16InputHeight)
                    pstChnRes->stChnAttr.stCropRect.u16Height = pstHalDivpInputInfo->u16InputHeight - pstChnRes->stChnAttr.stCropRect.u16Y;
            }
        }
        else
        {
            DBG_ERR(726, "Crop window's start is out of input frame. crop(x, y, w, h) = (%u, %u, %u, %u). input frame size (w, h) = (%u, %u).\n",
                    pstChnRes->stChnAttr.stCropRect.u16X, pstChnRes->stChnAttr.stCropRect.u16Y,
                    pstChnRes->stChnAttr.stCropRect.u16Width, pstChnRes->stChnAttr.stCropRect.u16Height,
                    pstHalDivpInputInfo->u16InputWidth, pstHalDivpInputInfo->u16InputHeight);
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

    return s32Ret;
}

static inline MI_BOOL _MI_DIVP_CheckIPModeChange(MI_DIVP_ChnRes_t *pstChnRes, MHAL_DIVP_InputInfo_t *pstHalDivpInputInfo)
{
    MI_BOOL bRet = TRUE;

    if (pstHalDivpInputInfo->eScanMode == E_MHAL_DIVP_SCAN_MODE_PROGRESSIVE)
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
            if (pstHalDivpInputInfo->stDiSettings.eFieldType == E_MHAL_DIVP_FIELD_TYPE_TOP)
                pstHalDivpInputInfo->stDiSettings.eFieldOrderType = E_MHAL_DIVP_FIELD_ORDER_TYPE_TOP;
            else if (pstHalDivpInputInfo->stDiSettings.eFieldType == E_MHAL_DIVP_FIELD_TYPE_BOTTOM)
                pstHalDivpInputInfo->stDiSettings.eFieldOrderType = E_MHAL_DIVP_FIELD_ORDER_TYPE_BOTTOM;
        }
    }
    DBG_INFO(799, "bIPchg = %d.\n", pstChnRes->bIPchg);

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
        DBG_ERR(817, "parameter error\n");
        return;
    }
    pstOutputPortBufInfo = pstOutputTask->pastOutputPortBufInfo[0];
    if (pstOutputPortBufInfo == NULL)
    {
        DBG_ERR(826, "pstOutputPortBufInfo is NULL\n");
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
        DBG_ERR(844, "Invalid divp sideband Msg{crop:x%u.y%u.w%u.h%u,fmt:%u} from chn%u, output buf{size:w%u.h%u, fmt:%u}\n",
                u32X, u32Y, u32Width, u32Height, ePixFmt, pstOutputTask->u32ChnId,
                pstOutputPortBufInfo->stFrameData.u16Width, pstOutputPortBufInfo->stFrameData.u16Height, pstOutputPortBufInfo->stFrameData.ePixelFormat);
        return;
    }
    DBG_INFO(852, "divp sideband Msg{crop:x%u.y%u.w%u.h%u,fmt:%u} from chn%u, output buf{size:w%u.h%u, fmt:%u}\n",
             u32X, u32Y, u32Width, u32Height, ePixFmt, pstOutputTask->u32ChnId,
             pstOutputPortBufInfo->stFrameData.u16Width, pstOutputPortBufInfo->stFrameData.u16Height, pstOutputPortBufInfo->stFrameData.ePixelFormat);

    MI_SYS_BUG_ON(859, (pstOutputPortBufInfo->eBufType != E_MI_SYS_BUFDATA_FRAME) || (pstOutputPortBufInfo->stFrameData.u16Width == 0) || (pstOutputPortBufInfo->stFrameData.u16Height == 0));

    u32XZoomInRatio = (u32X << 19) / pstOutputPortBufInfo->stFrameData.u16Width;
    u32YZoomInRatio = (u32Y << 19) / pstOutputPortBufInfo->stFrameData.u16Height;
    u32WidthZoomInRatio = (u32Width << 19) / pstOutputPortBufInfo->stFrameData.u16Width;
    u32HeightZoomInRatio = (u32Height << 19) / pstOutputPortBufInfo->stFrameData.u16Height;

    pstCropRect = &pstChnRes->stChnAttr.stCropRect;
    DBG_INFO(867, "crop src :x%u.y%u.w%u.h%u.\n", pstCropRect->u16X, pstCropRect->u16Y, pstCropRect->u16Width, pstCropRect->u16Height);
    pstCropRect->u16X = (pstCropRect->u16X + ((pstCropRect->u16Width * u32XZoomInRatio) >> 19)) & ~1;
    pstCropRect->u16Y = (pstCropRect->u16Y + ((pstCropRect->u16Height * u32YZoomInRatio) >> 19)) & ~1;
    pstCropRect->u16Width = ((pstCropRect->u16Width * u32WidthZoomInRatio) >> 19) & ~1;
    pstCropRect->u16Height = ((pstCropRect->u16Height * u32HeightZoomInRatio) >> 19) & ~1;
    DBG_INFO(881, "crop dst :x%u.y%u.w%u.h%u.\n", pstCropRect->u16X, pstCropRect->u16Y, pstCropRect->u16Width, pstCropRect->u16Height);

    pstOutputPortBufInfo->stFrameData.ePixelFormat = ePixFmt;
    pstOutputPortBufInfo->u64SidebandMsg |= 1ULL << 60;
}

static MI_S32 _MI_DIVP_InputWHAlignment(MHAL_DIVP_InputInfo_t *pstHalDivpInputInfo)
{
    MI_U16 u16InputWidth = pstHalDivpInputInfo->u16InputWidth;
    MI_U16 u16InputWidthAlignment = u16InputWidth;
    MI_U16 u16BytesPerPixel = 1;

    switch (pstHalDivpInputInfo->ePxlFmt)
    {
        case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420:
        case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
        case E_MHAL_PIXEL_FRAME_YUV_MST_420:
        case E_MHAL_PIXEL_FRAME_YC420_MSTTILE1_H264:
        case E_MHAL_PIXEL_FRAME_YC420_MSTTILE2_H265:
        case E_MHAL_PIXEL_FRAME_YC420_MSTTILE3_H265:
            u16BytesPerPixel = 1;
            break;
        case E_MHAL_PIXEL_FRAME_YUV422_YUYV:
            u16BytesPerPixel = 2;
            break;
        case E_MHAL_PIXEL_FRAME_ARGB8888:
        case E_MHAL_PIXEL_FRAME_ABGR8888:
            u16BytesPerPixel = 4;
            break;
        default:
            break;
    }

    if (u16InputWidth & 15)
        u16InputWidthAlignment = ALIGN(u16InputWidth, 16);
    if (_MI_DIVP_IsHwInputWidthLimit(u16InputWidthAlignment))
        u16InputWidthAlignment += 16;
    if (u16InputWidthAlignment < 64)
        u16InputWidthAlignment = 64;

    if (u16InputWidth != u16InputWidthAlignment)
    {
        if (u16InputWidthAlignment * u16BytesPerPixel <= pstHalDivpInputInfo->u16Stride[0])
        {
            DBG_INFO(939, "attention: input width %u align to %u.\n", pstHalDivpInputInfo->u16InputWidth, u16InputWidthAlignment);
            pstHalDivpInputInfo->u16InputWidth = u16InputWidthAlignment;
        }
        else
        {
            DBG_ERR(946, "aligned input bytes[%d] per line is greater than stride[%d]\n",
                    u16InputWidthAlignment * u16BytesPerPixel, pstHalDivpInputInfo->u16Stride[0]);
            return MI_DIVP_ERR_INVALID_PARAM;
        }
    }

    if (pstHalDivpInputInfo->u16InputHeight & 1)
    {
        DBG_WRN(954, "input height is not %d alignment,fix it\n", 2);
        pstHalDivpInputInfo->u16InputHeight &= ~1;
    }

    return MI_SUCCESS;
}

static MI_BOOL _MI_DIVP_SetChnAttr(MI_DIVP_ChnRes_t *pstChnRes, MHAL_DIVP_InputInfo_t *pstHalDivpInputInfo, MHAL_DIVP_OutPutInfo_t *pstHalDivpOutputInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdInf)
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
                DBG_ERR(988, " setAttr fail!attr type = E_MHAL_DIVP_ATTR_DI, attr value = %u\n", pstChnRes->stChnAttr.eDiType);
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
                DBG_ERR(1004, " setAttr fail!attr type = E_MHAL_DIVP_ATTR_TNR, attr value = %u\n", pstChnRes->stChnAttr.eTnrLevel);
                bNeedResetNextTime = TRUE;
            }
        }

        if (pstHalDivpInputInfo->u16InputWidth <= 1920 && pstHalDivpInputInfo->u16InputHeight <= 2160)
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
                    DBG_ERR(1023, " setAttr fail!attr type = E_MHAL_DIVP_ATTR_ROTATE, attr value = %u\n", pstChnRes->stChnAttr.eRotateType);
                    bNeedResetNextTime = TRUE;
                }
            }
        }

        if (pstChnRes->stChnAttr.bHorMirror != pstChnRes->stChnAttrPre.bHorMirror
            || pstChnRes->stChnAttr.bVerMirror != pstChnRes->stChnAttrPre.bVerMirror || pstDevRes->bResetAllAttr[DivpChn])
        {
            memset(&stMirror, 0, sizeof(stMirror));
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
                DBG_ERR(1044, " setAttr fail!attr type = E_MHAL_DIVP_ATTR_MIRROR, Mirror(H, V) = (%u, %u)\n",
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
                DBG_ERR(1064, " setAttr fail!attr type = E_MHAL_DIVP_ATTR_CROP, crop(x, y, W, H) = (%u, %u, %u, %u)\n",
                        pstChnRes->stChnAttr.stCropRect.u16X, pstChnRes->stChnAttr.stCropRect.u16Y,
                        pstChnRes->stChnAttr.stCropRect.u16Width, pstChnRes->stChnAttr.stCropRect.u16Height);
                bNeedResetNextTime = TRUE;
            }
        }
    }

    if (bNeedResetNextTime)
        pstChnRes->bChnAttrChg = TRUE;
    else
        pstChnRes->bChnAttrChg = FALSE;

    if (pstChnRes->stInputInfoPre.u16Width != pstHalDivpInputInfo->u16InputWidth
        || pstChnRes->stInputInfoPre.u16Height != pstHalDivpInputInfo->u16InputHeight
        || pstChnRes->stInputInfoPre.ePxlFmt != _MI_DIVP_TransDivpHalPixelFormatToSys(pstHalDivpInputInfo->ePxlFmt))
    {
        pstChnRes->stInputInfoPre.u16Width = pstHalDivpInputInfo->u16InputWidth;
        pstChnRes->stInputInfoPre.u16Height = pstHalDivpInputInfo->u16InputHeight;
        pstChnRes->stInputInfoPre.ePxlFmt = _MI_DIVP_TransDivpHalPixelFormatToSys(pstHalDivpInputInfo->ePxlFmt);
        pstChnRes->stInputInfoPre.u32Stride[0] = pstHalDivpInputInfo->u16Stride[0];
        pstChnRes->stInputInfoPre.u32Stride[1] = pstHalDivpInputInfo->u16Stride[1];
        pstChnRes->stInputInfoPre.u32Stride[2] = pstHalDivpInputInfo->u16Stride[2];
        pstChnRes->stInputInfoPre.u64Phyaddr[0] = pstHalDivpInputInfo->u64BufAddr[0];
        pstChnRes->stInputInfoPre.u64Phyaddr[1] = pstHalDivpInputInfo->u64BufAddr[1];
        pstChnRes->stInputInfoPre.u64Phyaddr[2] = pstHalDivpInputInfo->u64BufAddr[2];
        pstChnRes->bInputChange = TRUE;
        DBG_INFO(1094, "bInputChange = %u.\n", pstChnRes->bInputChange);
    }
    else
    {
        pstChnRes->bInputChange = FALSE;
    }

    if (pstChnRes->stOutputInfoPre.u16Width != pstHalDivpOutputInfo->u16OutputWidth
        || pstChnRes->stOutputInfoPre.u16Height != pstHalDivpOutputInfo->u16OutputHeight
        || pstChnRes->stOutputInfoPre.ePxlFmt != _MI_DIVP_TransDivpHalPixelFormatToSys(pstHalDivpOutputInfo->ePxlFmt))
    {
        pstChnRes->stOutputInfoPre.u16Width = pstHalDivpOutputInfo->u16OutputWidth;
        pstChnRes->stOutputInfoPre.u16Height = pstHalDivpOutputInfo->u16OutputHeight;
        pstChnRes->stOutputInfoPre.ePxlFmt = _MI_DIVP_TransDivpHalPixelFormatToSys(pstHalDivpOutputInfo->ePxlFmt);
        pstChnRes->stOutputInfoPre.u32Stride[0] = pstHalDivpOutputInfo->u16Stride[0];
        pstChnRes->stOutputInfoPre.u32Stride[1] = pstHalDivpOutputInfo->u16Stride[1];
        pstChnRes->stOutputInfoPre.u32Stride[2] = pstHalDivpOutputInfo->u16Stride[2];
        pstChnRes->stOutputInfoPre.u64Phyaddr[0] = pstHalDivpOutputInfo->u64BufAddr[0];
        pstChnRes->stOutputInfoPre.u64Phyaddr[1] = pstHalDivpOutputInfo->u64BufAddr[1];
        pstChnRes->stOutputInfoPre.u64Phyaddr[2] = pstHalDivpOutputInfo->u64BufAddr[2];
        pstChnRes->bOutputChange = TRUE;
        DBG_INFO(1115, "bOutputChange = %u.\n", pstChnRes->bOutputChange);
    }
    else
    {
        pstChnRes->bOutputChange = FALSE;
    }

    pstChnRes->stChnAttr = pstChnRes->stChnAttrOrg;

    pstAttr = &pstChnRes->stChnAttr;
    DBG_INFO(1125, "current attr: DivpChn = %d, bHorMirror = %d, bVerMirror = %d, eDiType = %d, eRotateType = %d, eTnrLevel = %d, \n  u32MaxWidth = %u, u32MaxHeight = %u, crop(x, y, w, h) = (%u, %u, %u, %u). \n",
             DivpChn, pstAttr->bHorMirror, pstAttr->bVerMirror, pstAttr->eDiType, pstAttr->eRotateType, pstAttr->eTnrLevel, pstAttr->u32MaxWidth, pstAttr->u32MaxHeight,
             pstAttr->stCropRect.u16X, pstAttr->stCropRect.u16Y, pstAttr->stCropRect.u16Width, pstAttr->stCropRect.u16Height);
    pstAttr = &pstChnRes->stChnAttrPre;
    DBG_INFO(1132, "pre attr: DivpChn = %d, bHorMirror = %d, bVerMirror = %d, eDiType = %d, eRotateType = %d, eTnrLevel = %d, \n  u32MaxWidth = %u, u32MaxHeight = %u, crop(x, y, w, h) = (%u, %u, %u, %u). \n",
             DivpChn, pstAttr->bHorMirror, pstAttr->bVerMirror, pstAttr->eDiType, pstAttr->eRotateType, pstAttr->eTnrLevel, pstAttr->u32MaxWidth, pstAttr->u32MaxHeight,
             pstAttr->stCropRect.u16X, pstAttr->stCropRect.u16Y, pstAttr->stCropRect.u16Width, pstAttr->stCropRect.u16Height);
    pstAttr = &pstChnRes->stChnAttrOrg;
    DBG_INFO(1139, "orignal attr: DivpChn = %d, bHorMirror = %d, bVerMirror = %d, eDiType = %d, eRotateType = %d, eTnrLevel = %d, \n  u32MaxWidth = %u, u32MaxHeight = %u, crop(x, y, w, h) = (%u, %u, %u, %u). \n",
             DivpChn, pstAttr->bHorMirror, pstAttr->bVerMirror, pstAttr->eDiType, pstAttr->eRotateType, pstAttr->eTnrLevel, pstAttr->u32MaxWidth, pstAttr->u32MaxHeight,
             pstAttr->stCropRect.u16X, pstAttr->stCropRect.u16Y, pstAttr->stCropRect.u16Width, pstAttr->stCropRect.u16Height);

    pstDevRes->bResetAllAttr[DivpChn] = FALSE;

    return bRet;
}

static inline MI_BOOL _MI_DIVP_GetDiSettings(MI_DIVP_ChnRes_t *pstChnRes, MHAL_DIVP_InputInfo_t *pstHalDivpInputInfo)
{
    MI_BOOL bRet = TRUE;
    MI_DIVP_CHN DivpChn = pstChnRes->u32ChnId;
    MI_DIVP_ChnAttr_t *pstAttr;

    if (pstChnRes->stChnAttr.eDiType == E_MI_DIVP_DI_TYPE_3D)
    {
        if (memcmp(&pstChnRes->stChnAttr, &pstChnRes->stChnAttrPre, sizeof(MI_DIVP_ChnAttr_t)) == 0)
        {
            if ((_MI_DIVP_TransSysFieldTypeToDivpHal(pstChnRes->eaFieldType[0]) == E_MHAL_DIVP_FIELD_TYPE_TOP
                 && _MI_DIVP_TransSysFieldTypeToDivpHal(pstChnRes->eaFieldType[1]) == E_MHAL_DIVP_FIELD_TYPE_BOTTOM
                 && pstHalDivpInputInfo->stDiSettings.eFieldType == E_MHAL_DIVP_FIELD_TYPE_TOP)
                || (_MI_DIVP_TransSysFieldTypeToDivpHal(pstChnRes->eaFieldType[0]) == E_MHAL_DIVP_FIELD_TYPE_BOTTOM
                    && _MI_DIVP_TransSysFieldTypeToDivpHal(pstChnRes->eaFieldType[1]) == E_MHAL_DIVP_FIELD_TYPE_TOP
                    && pstHalDivpInputInfo->stDiSettings.eFieldType == E_MHAL_DIVP_FIELD_TYPE_BOTTOM))
                pstHalDivpInputInfo->stDiSettings.eDiMode = E_MHAL_DIVP_DI_MODE_WAVE;
            else
                pstHalDivpInputInfo->stDiSettings.eDiMode = E_MHAL_DIVP_DI_MODE_BOB;
        }
        else
        {
            pstAttr = &pstChnRes->stChnAttr;
            DBG_INFO(1166, "current attr: DivpChn = %d, bHorMirror = %d, bVerMirror = %d, eDiType = %d, eRotateType = %d, eTnrLevel = %d, \n  u32MaxWidth = %u, u32MaxHeight = %u, crop(x, y, w, h) = (%u, %u, %u, %u). \n",
                     DivpChn, pstAttr->bHorMirror, pstAttr->bVerMirror, pstAttr->eDiType, pstAttr->eRotateType, pstAttr->eTnrLevel, pstAttr->u32MaxWidth, pstAttr->u32MaxHeight,
                     pstAttr->stCropRect.u16X, pstAttr->stCropRect.u16Y, pstAttr->stCropRect.u16Width, pstAttr->stCropRect.u16Height);
            pstAttr = &pstChnRes->stChnAttrPre;
            DBG_INFO(1175, "pre attr: DivpChn = %d, bHorMirror = %d, bVerMirror = %d, eDiType = %d, eRotateType = %d, eTnrLevel = %d, \n  u32MaxWidth = %u, u32MaxHeight = %u, crop(x, y, w, h) = (%u, %u, %u, %u). \n",
                     DivpChn, pstAttr->bHorMirror, pstAttr->bVerMirror, pstAttr->eDiType, pstAttr->eRotateType, pstAttr->eTnrLevel, pstAttr->u32MaxWidth, pstAttr->u32MaxHeight,
                     pstAttr->stCropRect.u16X, pstAttr->stCropRect.u16Y, pstAttr->stCropRect.u16Width, pstAttr->stCropRect.u16Height);
            pstHalDivpInputInfo->stDiSettings.eDiMode = E_MHAL_DIVP_DI_MODE_BOB;
            pstChnRes->eaFieldType[1] = E_MI_SYS_FIELDTYPE_NONE;
        }
    }
    else if (pstChnRes->stChnAttr.eDiType == E_MI_DIVP_DI_TYPE_2D)
    {
        pstHalDivpInputInfo->stDiSettings.eDiMode = E_MHAL_DIVP_DI_MODE_EODI;
    }
    else
    {
        pstHalDivpInputInfo->stDiSettings.eDiMode = E_MHAL_DIVP_DI_MODE_MAX;
    }

    pstChnRes->eaFieldType[0] = pstChnRes->eaFieldType[1];
    pstChnRes->eaFieldType[1] = (MI_SYS_FieldType_e)pstHalDivpInputInfo->stDiSettings.eFieldType;

    return bRet;
}

static inline void _MI_DIVP_SetInput2Pmode(void)
{
    MI_U8 u8ChannelId;
    MI_U64 u64TotalArea = 0;
    MI_U16 u16fps;
    MI_DIVP_ChnRes_t *pstChnRes;

    for (u8ChannelId = 0; u8ChannelId < MI_DIVP_MAX_CHN_NUM; u8ChannelId++)
    {
        if (!DIVP_IS_CHN_CREATED(1229, u8ChannelId))
            continue;
        pstChnRes = _stModRes.stDevRes.pastChnRes[u8ChannelId];
        if (pstChnRes->eChnStatus == E_MI_DIVP_CHN_STARTED)
            u64TotalArea += (MI_U64)pstChnRes->stInputInfoPre.u16Width * pstChnRes->stInputInfoPre.u16Height;
    }
    if (u64TotalArea == 0)
    {
        DBG_INFO(1238, "total area %llu\n", u64TotalArea);
        return;
    }
    u16fps = 0x1b000000 / u64TotalArea;

    for (u8ChannelId = 0; u8ChannelId < MI_DIVP_MAX_CHN_NUM; u8ChannelId++)
    {
        if (!DIVP_IS_CHN_CREATED(1245, u8ChannelId))
            continue;
        pstChnRes = _stModRes.stDevRes.pastChnRes[u8ChannelId];
        if (pstChnRes->eChnStatus == E_MI_DIVP_CHN_STARTED)
        {
            MI_U16 u16InWidth = pstChnRes->stInputInfoPre.u16Width;
            MI_U16 u16InHeight = pstChnRes->stInputInfoPre.u16Height;
            MI_U16 u16OutWidth = pstChnRes->stOutputInfoPre.u16Width;
            MI_U16 u16OutHeight = pstChnRes->stOutputInfoPre.u16Height;

            if (u16fps < 40)
            {
                if (u16OutWidth == 0 || u16OutHeight == 0)
                {
                    DBG_INFO(1256, "output widthxheight %d x %d\n", u16OutWidth, u16OutHeight);
                    continue;
                }
                if (u16InWidth > u16InHeight)
                {
                    MI_U16 u16SclStatu = u16InWidth * 2 / (u16OutWidth * 3);

                    if (u16SclStatu > 0)
                        pstChnRes->b2Pmode = TRUE;
                    else
                        pstChnRes->b2Pmode = FALSE;
                }
                else
                {
                    if (u16InWidth * u16InHeight / (u16OutWidth * u16OutHeight) >= 2)
                        pstChnRes->b2Pmode = TRUE;
                    else
                        pstChnRes->b2Pmode = FALSE;
                }
            }
            else
            {
                pstChnRes->b2Pmode = FALSE;
            }
        }
    }
}

static inline MI_S32 _MI_DIVP_GetInputInfo(MI_DIVP_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask, MHAL_DIVP_InputInfo_t *pstHalDivpInputInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_BOOL bCompressMode = FALSE;
    MI_SYS_BufInfo_t *pstInBuf;

    DIVP_CHECK_CHNID(1301, pstInputTask->u32ChnId);
    pstInBuf = pstInputTask->pastInputPortBufInfo[0];
    if (pstInBuf == NULL)
    {
        DBG_ERR(1306, "pstInBuf is NULL\n");
        return MI_DIVP_ERR_NULL_PTR;
    }

    pstHalDivpInputInfo->u64Pts = pstInBuf->u64Pts;
    if (pstInBuf->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        bCompressMode = pstInBuf->stFrameData.eCompressMode != E_MI_SYS_COMPRESS_MODE_NONE && pstInBuf->stFrameData.eCompressMode != E_MI_SYS_COMPRESS_MODE_BUTT;
        s32Ret = _MI_DIVP_GetInputInfoFromFrameData(pstChnRes, &pstInBuf->stFrameData, pstHalDivpInputInfo);
    }
    else
    {
        DBG_ERR(1323, "Invalid buffer data. buffer type is %d!\n", pstInBuf->eBufType);
        s32Ret = MI_DIVP_ERR_CHN_NOT_SUPPORT;
    }

    if (s32Ret == MI_SUCCESS)
    {
        _MI_DIVP_CheckIPModeChange(pstChnRes, pstHalDivpInputInfo);
        _MI_DIVP_GetDiSettings(pstChnRes, pstHalDivpInputInfo);
    }
    else
    {
        DBG_ERR(1335, "_MI_DIVP_GetInputInfo failed\n");
        return s32Ret;
    }

    _MI_DIVP_Crop(pstChnRes, bCompressMode, pstHalDivpInputInfo, pstInBuf->stFrameData.ePhylayoutType == NORMAL_FRAME_DATA);
    if (pstChnRes->stChnAttr.eRotateType == E_MI_SYS_ROTATE_NONE || pstChnRes->stChnAttr.eRotateType == E_MI_SYS_ROTATE_180)
    {
        s32Ret = _MI_DIVP_InputWHAlignment(pstHalDivpInputInfo);
    }
    else
    {
        pstHalDivpInputInfo->u16InputWidth = ALIGN(pstHalDivpInputInfo->u16InputWidth, 64);
        pstHalDivpInputInfo->u16InputHeight = ALIGN(pstHalDivpInputInfo->u16InputHeight, 64);
        pstHalDivpInputInfo->stCropWin.u16X = 0;
        pstHalDivpInputInfo->stCropWin.u16Y = 0;
        pstHalDivpInputInfo->stCropWin.u16Width = pstHalDivpInputInfo->u16InputWidth;
        pstHalDivpInputInfo->stCropWin.u16Height = pstHalDivpInputInfo->u16InputHeight;
    }

    DBG_INFO(1354, "eFieldType = %d. ePxlFmt = %u, eScanMode = %u, eTileMode = %d. eDiType = %u, eFieldOrderType = %u.\n",
             pstHalDivpInputInfo->stDiSettings.eFieldType, pstHalDivpInputInfo->ePxlFmt, pstHalDivpInputInfo->eScanMode,
             pstHalDivpInputInfo->eTileMode, pstChnRes->stChnAttr.eDiType, pstHalDivpInputInfo->stDiSettings.eFieldOrderType);
    DBG_INFO(1359, "u16InputWidth = %d. u16InputHeight = %u, u32BufSize = 0x%x, u64BufAddr[0] = 0x%llx, u64BufAddr[1] = 0x%llx, u64BufAddr[2] = 0x%llx.\n",
             pstHalDivpInputInfo->u16InputWidth, pstHalDivpInputInfo->u16InputHeight, pstHalDivpInputInfo->u32BufSize,
             pstHalDivpInputInfo->u64BufAddr[0], pstHalDivpInputInfo->u64BufAddr[1], pstHalDivpInputInfo->u64BufAddr[2]);
    DBG_INFO(1364, "u16Stride[0] = %u, u16Stride[1] = %u, u16Stride[2] = %u, eDiMode = %u, crop_x = %u, crop_y = %u, crop_w = %u, crop_h = %u\n",
             pstHalDivpInputInfo->u16Stride[0], pstHalDivpInputInfo->u16Stride[1], pstHalDivpInputInfo->u16Stride[2], pstHalDivpInputInfo->stDiSettings.eDiMode,
             pstHalDivpInputInfo->stCropWin.u16X, pstHalDivpInputInfo->stCropWin.u16Y, pstHalDivpInputInfo->stCropWin.u16Width, pstHalDivpInputInfo->stCropWin.u16Height);

    return s32Ret;
}

static inline MI_S32 _MI_DIVP_GetOutputInfo(MI_DIVP_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MHAL_DIVP_OutPutInfo_t *pstHalDivpOutputInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_BufInfo_t *pstOutBuf;

    DIVP_CHECK_CHNID(1379, pstOutputTask->u32ChnId);
    pstOutBuf = pstOutputTask->pastOutputPortBufInfo[0];
    if (pstOutBuf == NULL)
    {
        DBG_ERR(1384, "pstOutBuf is NULL\n");
        return MI_DIVP_ERR_NULL_PTR;
    }

    if (pstOutBuf->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        pstHalDivpOutputInfo->u64BufAddr[0] = pstOutBuf->stFrameData.phyAddr[0];
        pstHalDivpOutputInfo->u64BufAddr[1] = pstOutBuf->stFrameData.phyAddr[1];
        pstHalDivpOutputInfo->u64BufAddr[2] = pstOutBuf->stFrameData.phyAddr[2];
        if (pstChnRes->stChnAttr.eRotateType == E_MI_SYS_ROTATE_NONE)
        {
            pstHalDivpOutputInfo->u16OutputWidth = pstOutBuf->stFrameData.u16Width;
            pstHalDivpOutputInfo->u16OutputHeight = pstOutBuf->stFrameData.u16Height;
        }
        else
        {
            pstHalDivpOutputInfo->u16OutputWidth = ALIGN(pstOutBuf->stFrameData.u16Width, 16);
            pstHalDivpOutputInfo->u16OutputHeight = ALIGN(pstOutBuf->stFrameData.u16Height, 2);
        }
        pstHalDivpOutputInfo->u16Stride[0] = pstOutBuf->stFrameData.u32Stride[0];
        pstHalDivpOutputInfo->u16Stride[1] = pstOutBuf->stFrameData.u32Stride[1];
        pstHalDivpOutputInfo->u16Stride[2] = pstOutBuf->stFrameData.u32Stride[2];
        pstHalDivpOutputInfo->ePxlFmt = _MI_DIVP_TransSysPixelFormatToDivpHal(pstOutBuf->stFrameData.ePixelFormat);
        pstHalDivpOutputInfo->u32BufSize = pstHalDivpOutputInfo->u16Stride[0] * pstHalDivpOutputInfo->u16OutputHeight;
        if (pstHalDivpOutputInfo->ePxlFmt == E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420
            || pstHalDivpOutputInfo->ePxlFmt == E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21
            || pstHalDivpOutputInfo->ePxlFmt == E_MHAL_PIXEL_FRAME_YUV_MST_420)
            pstHalDivpOutputInfo->u32BufSize = pstHalDivpOutputInfo->u16Stride[0] * pstHalDivpOutputInfo->u16OutputHeight * 3 / 2;
        else if (pstHalDivpOutputInfo->ePxlFmt == E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_422)
            pstHalDivpOutputInfo->u32BufSize = pstHalDivpOutputInfo->u16Stride[0] * pstHalDivpOutputInfo->u16OutputHeight * 2;
    }
    else if (pstOutBuf->eBufType == E_MI_SYS_BUFDATA_RAW)
    {
        DBG_ERR(1426, " DIVP can't support  output customized or raw data. buftype = %u.\n", pstOutBuf->eBufType);
        s32Ret = MI_DIVP_ERR_CHN_NOT_SUPPORT;
    }

    _MI_DIVP_ProcessTaskSideBandMsg(pstChnRes, pstOutputTask);

    DBG_INFO(1433, "u64BufAddr[0] = 0x%llx, u64BufAddr[1] = 0x%llx, u64BufAddr[2] = 0x%llx, u16Stride[0] = %u, u16Stride[1] = %u, u16Stride[2] = %u,\n\n",
             pstHalDivpOutputInfo->u64BufAddr[0], pstHalDivpOutputInfo->u64BufAddr[1], pstHalDivpOutputInfo->u64BufAddr[2],
             pstHalDivpOutputInfo->u16Stride[0], pstHalDivpOutputInfo->u16Stride[1], pstHalDivpOutputInfo->u16Stride[2]);
    DBG_INFO(1438, "ePxlFmt = %u, u16OutputWidth = %u, u16OutputHeight = %u, u32BufSize = 0x%x, \n",
             pstHalDivpOutputInfo->ePxlFmt, pstHalDivpOutputInfo->u16OutputWidth, pstHalDivpOutputInfo->u16OutputHeight, pstHalDivpOutputInfo->u32BufSize);

    return s32Ret;
}

static inline MI_BOOL _MI_DIVP_CheckBufferDone(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_U32 taskPiv)
{
    return _stModRes.stDevRes.u32IsrNum > taskPiv;
}

static MI_S32 _MI_DIVP_CheckAttrValue(MI_DIVP_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstAttr->eRotateType == E_MI_SYS_ROTATE_NUM || pstAttr->u32MaxHeight < pstAttr->stCropRect.u16Height
        || pstAttr->u32MaxWidth < pstAttr->stCropRect.u16Width || pstAttr->u32MaxHeight > MI_DIVP_MAX_SIZE || pstAttr->u32MaxWidth > MI_DIVP_MAX_SIZE)
    {
        DBG_ERR(1482, "chnattr is invalid, max(W,H) = (%u,%u) crop window (W,H) = (%u,%u) eRotateType = %u, support max(W,H) = (%u,%u)\n",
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
    MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_DIVP_ChnRes_t *pstChnRes;
    MI_SYS_BufInfo_t *pstInputPortBufInfo;

    MI_SYS_BUG_ON(1499, !pstBufConfig);
    MI_SYS_BUG_ON(1500, !pstInputTask);
    u32ChnId = pstInputTask->u32ChnId;
    DIVP_CHECK_CHNID(1501, pstInputTask->u32ChnId);

    CamOsTsemDown(&pstDevRes->ChnCtxSem[u32ChnId]);
    pstChnRes = pstDevRes->pastChnRes[u32ChnId];
    if (!DIVP_IS_CHN_CREATED(1508, u32ChnId))
        goto DROP;

    pstInputPortBufInfo = pstInputTask->pastInputPortBufInfo[0];
    MI_SYS_BUG_ON(1516, !pstInputPortBufInfo);
    if (pstInputPortBufInfo->bDrop)
    {
        DBG_KMSG(1520, "chn[%u]  pastInputPortBufInfo[0]->bDrop %d)\n", u32ChnId, pstInputTask->pastInputPortBufInfo[0]->bDrop);
        goto DROP;
    }

    CamOsTsemDown(&pstDevRes->DevCtxSem);
    if (((pstMHALCMDQ == NULL || pstDevRes->eBindType != E_MI_SYS_BIND_TYPE_REALTIME) && CamOsAtomicRead(&pstDevRes->DevWorkingTaskCnt) != 0)
        || _gpstDivpScalingPendingTask != NULL)
    {
        CamOsTsemUp(&pstDevRes->DevCtxSem);
        CamOsTsemUp(&pstDevRes->ChnCtxSem[u32ChnId]);
        return E_MI_SYS_TASK_PREPARE_BUSY;
    }
    CamOsAtomicIncReturn(&pstDevRes->DevWorkingTaskCnt);
    CamOsTsemUp(&pstDevRes->DevCtxSem);

    if (pstChnRes->eChnStatus != E_MI_DIVP_CHN_STARTED)
        goto DROP_TASK;
    if (pstChnRes->s32NeedDropCnt > 0)
    {
        pstChnRes->s32NeedDropCnt--;
        goto DROP_TASK;
    }

    pstBufConfig->bNeedAllocOutputBuf[u32PortId] = TRUE;
    pstBufConfig->bSupportInplaceProcess[u32PortId] = FALSE;
    pstBufConfig->astOutputPortPerfBufConfig[u32PortId].eBufType = E_MI_SYS_BUFDATA_FRAME;
    pstBufConfig->astOutputPortPerfBufConfig[u32PortId].u64TargetPts = pstInputPortBufInfo->u64Pts;
    pstBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.eFormat = pstChnRes->stOutputPortAttr.ePixelFormat;
    pstBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
    pstBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.u16Width = pstChnRes->stOutputPortAttr.u32Width;
    pstBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.u16Height = pstChnRes->stOutputPortAttr.u32Height;
    DBG_INFO(1563, "u32PortId[%u] eBufType[%u] eFormat[%u] eFrameScanMode[%u] u16Width[%u] u16Height[%u] u64TargetPts[0x%llx]\n", u32PortId,
             pstBufConfig->astOutputPortPerfBufConfig[u32PortId].eBufType, pstBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.eFormat,
             pstBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.eFrameScanMode, pstBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.u16Width,
             pstBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.u16Height, pstBufConfig->astOutputPortPerfBufConfig[u32PortId].u64TargetPts);

    pstChnRes->u64GetInputTaskCnt++;
    if (pstChnRes->bCheckFrameID == TRUE)
        MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI DIVP PROCFS]:ChnID %d, PTS = %lld\n\033[0m", u32ChnId, pstInputPortBufInfo->u64Pts);

    if (pstChnRes->bStopOneChnl == TRUE)
        goto DROP_TASK;
    if (gstProcDebugInfo.bProcessOneChnl == TRUE && gstProcDebugInfo.u32ProcessChnId != u32ChnId)
        goto DROP_TASK;

    CamOsTsemUp(&pstDevRes->ChnCtxSem[u32ChnId]);

    return E_MI_SYS_TASK_PREPARE_SUCCESS;

DROP_TASK:
    CamOsAtomicDecReturn(&pstDevRes->DevWorkingTaskCnt);
DROP:
    CamOsTsemUp(&pstDevRes->ChnCtxSem[u32ChnId]);

    return E_MI_SYS_TASK_PREPARE_DROP;
}

static void _MI_DIVP_DebugHalInOutParameters(MHAL_DIVP_InputInfo_t *pstHalDivpInputInfo, MHAL_DIVP_OutPutInfo_t *pstHalDivpOutputInfo)
{
    DIVP_TRACE(1624, "input info: bufaddress:%llx inputwidth:%d inputheight:%d crop_x:%d crop_y:%d crop_w:%d crop_h:%d\n",
               pstHalDivpInputInfo->u64BufAddr[0], pstHalDivpInputInfo->u16InputWidth, pstHalDivpInputInfo->u16InputHeight,
               pstHalDivpInputInfo->stCropWin.u16X, pstHalDivpInputInfo->stCropWin.u16Y,
               pstHalDivpInputInfo->stCropWin.u16Width, pstHalDivpInputInfo->stCropWin.u16Height);
    DIVP_TRACE(1632, "input info: stride:%d pxlfmt:%d bufsize:%d tilemode:%d scanmode:%d efieldtype:%d\n",
               pstHalDivpInputInfo->u16Stride[0], pstHalDivpInputInfo->ePxlFmt, pstHalDivpInputInfo->u32BufSize,
               pstHalDivpInputInfo->eTileMode, pstHalDivpInputInfo->eScanMode, pstHalDivpInputInfo->stDiSettings.eFieldType);
    DIVP_TRACE(1639, "mfdec message: bDbEnable:%d u8DbSelect:%d bUncompressMode:%d bBypassCodecMode:%d eDbMode:%d u16StartX:%d u16StartY:%d u16Width:%d u16Height:%d \n",
               pstHalDivpInputInfo->stMfdecInfo.bDbEnable, pstHalDivpInputInfo->stMfdecInfo.u8DbSelect, pstHalDivpInputInfo->stMfdecInfo.bUncompressMode,
               pstHalDivpInputInfo->stMfdecInfo.bBypassCodecMode, pstHalDivpInputInfo->stMfdecInfo.eDbMode, pstHalDivpInputInfo->stMfdecInfo.u16StartX,
               pstHalDivpInputInfo->stMfdecInfo.u16StartY, pstHalDivpInputInfo->stMfdecInfo.u16Width, pstHalDivpInputInfo->stMfdecInfo.u16Height);
    DIVP_TRACE(1649, "mfdec message: u64DbBaseAddr:%llx u16DbPitch:%d u8DbMiuSel:%d u64LbAddr:%llx u8LbSize:%d u8LbTableId:%d bHMirror:%d bVMirror:%d\n",
               pstHalDivpInputInfo->stMfdecInfo.u64DbBaseAddr, pstHalDivpInputInfo->stMfdecInfo.u16DbPitch, pstHalDivpInputInfo->stMfdecInfo.u8DbMiuSel,
               pstHalDivpInputInfo->stMfdecInfo.u64LbAddr, pstHalDivpInputInfo->stMfdecInfo.u8LbSize, pstHalDivpInputInfo->stMfdecInfo.u8LbTableId,
               pstHalDivpInputInfo->stMfdecInfo.stMirror.bHMirror, pstHalDivpInputInfo->stMfdecInfo.stMirror.bVMirror);
    DIVP_TRACE(1658, "output info: pxlfmt:%d outputwidth:%d outputheight:%d stride:%d bufsize:%d bufaddress:%llx\n",
               pstHalDivpOutputInfo->ePxlFmt, pstHalDivpOutputInfo->u16OutputWidth, pstHalDivpOutputInfo->u16OutputHeight,
               pstHalDivpOutputInfo->u16Stride[0], pstHalDivpOutputInfo->u32BufSize, pstHalDivpOutputInfo->u64BufAddr[0]);
}

static MI_S32 _MI_DIVP_MultiStepProcessDramData(MI_DIVP_ChnRes_t *pstChnRes, MHAL_DIVP_InputInfo_t *pstHalDivpInputInfo, MHAL_DIVP_OutPutInfo_t *pstHalDivpOutputInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo)
{
    MI_S32 s32Ret;
    MHAL_DIVP_InputInfo_t stDivpTmpInputInfo;
    MHAL_DIVP_OutPutInfo_t stDivpTmpOutputInfo;
    MI_BOOL bNeedMultiStepProcess = FALSE;
    MI_U16 u16SrcWidth = pstHalDivpInputInfo->u16InputWidth;
    MI_U16 u16SrcHeight = pstHalDivpInputInfo->u16InputHeight;
    MI_U16 u16DstWidth = pstHalDivpOutputInfo->u16OutputWidth;
    MI_U16 u16DstHeight = pstHalDivpOutputInfo->u16OutputHeight;
    MI_U16 u16TargetWidth = u16DstWidth;
    MI_U16 u16TargetHeight = u16DstHeight;
    MI_U16 u16TargetStride;
    MI_U32 u32TargetBuffSize;
    MI_PHY phyTargetScalingBufAddr;
    MI_U8 u8ProperVStretchRatio;

    if (u16DstWidth < u16SrcWidth / 6)
    {
        u16TargetWidth = u16SrcWidth / 6;
        bNeedMultiStepProcess = TRUE;
    }
    u8ProperVStretchRatio = MI_DIVP_MAX_STRETCH_WIDTH / u16SrcWidth * 2 > 3 ? 4 : MI_DIVP_MAX_STRETCH_WIDTH / u16SrcWidth * 2;
    if (u16DstHeight < u16SrcHeight / u8ProperVStretchRatio)
    {
        u16TargetHeight = u16SrcHeight / u8ProperVStretchRatio;
        bNeedMultiStepProcess = TRUE;
    }

    if (bNeedMultiStepProcess)
    {
        u16TargetWidth = ALIGN(u16TargetWidth, 16);
        if (_MI_DIVP_IsHwInputWidthLimit(u16TargetWidth))
            u16TargetWidth += 16;
        u16TargetHeight = ALIGN(u16TargetHeight, 2);
        if (gphyMultiProcessBufAddr != 0)
        {
            u16TargetStride = u16TargetWidth;
            u32TargetBuffSize = (u16TargetStride * u16TargetHeight * 3) >> 1;
            phyTargetScalingBufAddr = (gphyMultiProcessBufAddr + MI_DIVP_MULTI_STEP_BUF_SIZE - gu32TotalRequireTmpSize - u32TargetBuffSize) / 32 * 32;
            if (phyTargetScalingBufAddr >= gphyMultiProcessBufAddr)
            {
                gu32TotalRequireTmpSize += gphyMultiProcessBufAddr + MI_DIVP_MULTI_STEP_BUF_SIZE - phyTargetScalingBufAddr;
                stDivpTmpInputInfo = *pstHalDivpInputInfo;
                memset(&stDivpTmpOutputInfo, 0, sizeof(stDivpTmpOutputInfo));
                stDivpTmpOutputInfo.u16OutputWidth = u16TargetWidth;
                stDivpTmpOutputInfo.u16OutputHeight = u16TargetHeight;
                stDivpTmpOutputInfo.ePxlFmt = E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420;
                stDivpTmpOutputInfo.u64BufAddr[0] = phyTargetScalingBufAddr;
                stDivpTmpOutputInfo.u64BufAddr[1] = phyTargetScalingBufAddr + u16TargetStride * u16TargetHeight;
                stDivpTmpOutputInfo.u16Stride[0] = u16TargetStride;
                stDivpTmpOutputInfo.u16Stride[1] = u16TargetStride;
                stDivpTmpOutputInfo.u32BufSize = u32TargetBuffSize;
                if (pstCmdQInfo == NULL)
                    gstMultiStepProcessTask.bNeedProcessLater = TRUE;

                _MI_DIVP_DebugHalInOutParameters(&stDivpTmpInputInfo, &stDivpTmpOutputInfo);
                s32Ret = MHAL_DIVP_ProcessDramData(pstChnRes->pHalCtx, &stDivpTmpInputInfo, &stDivpTmpOutputInfo, pstCmdQInfo);
                if (s32Ret == MI_SUCCESS)
                {
                    if (pstCmdQInfo != NULL)
                    {
                        MHAL_DIVP_WaitCmdQFrameDone(pstCmdQInfo, E_MHAL_CMDQEVE_DIP_TRIG);
                        DBG_INFO(1757, "CMDQ event = E_MHAL_CMDQEVE_DIP_TRIG");
                    }
                }
                else
                {
                    DBG_ERR(1762, "mhal process DramData failed s32Ret:%d\n", s32Ret);
                    gstMultiStepProcessTask.bNeedProcessLater = FALSE;
                    return s32Ret;
                }

                memset(&stDivpTmpInputInfo, 0, sizeof(stDivpTmpInputInfo));
                stDivpTmpInputInfo.u64BufAddr[0] = stDivpTmpOutputInfo.u64BufAddr[0];
                stDivpTmpInputInfo.u64BufAddr[1] = stDivpTmpOutputInfo.u64BufAddr[1];
                stDivpTmpInputInfo.u32BufSize = stDivpTmpOutputInfo.u32BufSize;
                stDivpTmpInputInfo.u16InputWidth = stDivpTmpOutputInfo.u16OutputWidth;
                stDivpTmpInputInfo.u16InputHeight = stDivpTmpOutputInfo.u16OutputHeight;
                stDivpTmpInputInfo.u16Stride[0] = stDivpTmpOutputInfo.u16Stride[0];
                stDivpTmpInputInfo.u16Stride[1] = stDivpTmpOutputInfo.u16Stride[1];
                stDivpTmpInputInfo.ePxlFmt = stDivpTmpOutputInfo.ePxlFmt;
                stDivpTmpInputInfo.eTileMode = E_MHAL_DIVP_TILE_MODE_NONE;
                stDivpTmpInputInfo.eScanMode = E_MHAL_DIVP_SCAN_MODE_PROGRESSIVE;
                stDivpTmpInputInfo.stDiSettings.eFieldType = E_MHAL_DIVP_FIELD_TYPE_NONE;
                stDivpTmpInputInfo.stCropWin.u16X = 0;
                stDivpTmpInputInfo.stCropWin.u16Y = 0;
                stDivpTmpInputInfo.stCropWin.u16Width = stDivpTmpOutputInfo.u16OutputWidth;
                stDivpTmpInputInfo.stCropWin.u16Height = stDivpTmpOutputInfo.u16OutputHeight;

                if (gstMultiStepProcessTask.bNeedProcessLater)
                {
                    gstMultiStepProcessTask.stInputInfo = stDivpTmpInputInfo;
                    gstMultiStepProcessTask.stOutputInfo = *pstHalDivpOutputInfo;
                }
                else
                {
                    stDivpTmpOutputInfo = *pstHalDivpOutputInfo;
                    s32Ret = _MI_DIVP_MultiStepProcessDramData(pstChnRes, &stDivpTmpInputInfo, &stDivpTmpOutputInfo, pstCmdQInfo);
                    if (s32Ret != MI_SUCCESS)
                    {
                        DBG_ERR(1795, "multi step scaling failed\n");
                        return E_MI_ERR_FAILED;
                    }
                }
                return MI_SUCCESS;
            }
        }
    }

    gu32TotalRequireTmpSize = 0;
    gstMultiStepProcessTask.bNeedProcessLater = FALSE;
    stDivpTmpInputInfo = *pstHalDivpInputInfo;
    stDivpTmpOutputInfo = *pstHalDivpOutputInfo;
    if (pstHalDivpInputInfo->u16InputWidth & 15)
    {
        stDivpTmpInputInfo.u16InputWidth = pstHalDivpInputInfo->u16InputWidth & ~15;
        stDivpTmpInputInfo.stCropWin.u16Width = stDivpTmpInputInfo.u16InputWidth;
    }
    _MI_DIVP_DebugHalInOutParameters(&stDivpTmpInputInfo, &stDivpTmpOutputInfo);
    s32Ret = MHAL_DIVP_ProcessDramData(pstChnRes->pHalCtx, &stDivpTmpInputInfo, &stDivpTmpOutputInfo, pstCmdQInfo);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1817, "mhal process DramData failed s32Ret:%d\n", s32Ret);
        return s32Ret;
    }

    return MI_SUCCESS;
}

static void _MI_DIVP_DumpFrame(MI_SYS_FrameData_t *pstFrameData, MI_U8 u8ChnId);

static mi_sys_TaskStatus_e _MI_DIVP_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_S32 s32Ret;
    mi_sys_TaskStatus_e eStatus;
    MI_U32 u32ChnId;
    MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_DIVP_ChnRes_t *pstChnRes;
    MI_SYS_BufInfo_t *pstInBuf;
    MI_SYS_BufInfo_t *pstOutBuf;
    MHAL_DIVP_InputInfo_t stHalDivpInputInfo;
    MHAL_DIVP_OutPutInfo_t stHalDivpOutputInfo;
    mi_rgn_ProcessCmdInfo_t stRgnCmd;

    memset(&stRgnCmd, 0, sizeof(stRgnCmd));
    u32ChnId = pstInputTask->u32ChnId;

    DIVP_CHECK_CHNID(1840, pstInputTask->u32ChnId);
    MI_SYS_BUG_ON(1841, !pstInputTask);
    memset(&stHalDivpInputInfo, 0, sizeof(stHalDivpInputInfo));
    memset(&stHalDivpOutputInfo, 0, sizeof(stHalDivpOutputInfo));

    CamOsTsemDown(&pstDevRes->DevCtxSem);
    if (pstOutputTask == NULL)
    {
        DIVP_TRACE(1852, "chn[%d] inputtask:%p outputtask:%p, retry. eBindType %d\n", u32ChnId, pstInputTask, pstOutputTask, pstDevRes->eBindType);
        goto RETRY;
    }
    if (pstOutputTask->bOutputPortMaskedByFrmrateCtrl[0])
    {
        DIVP_TRACE(1869, "chn[%d] frame rate control, drop task\n", u32ChnId);
        goto DROP_DEV;
    }

    pstInBuf = pstInputTask->pastInputPortBufInfo[0];
    pstOutBuf = pstOutputTask->pastOutputPortBufInfo[0];
    if (pstInBuf == NULL || pstOutBuf == NULL)
    {
        DIVP_TRACE(1879, "chn[%d] inputbuff:%p outputbuff:%p, retry. eBindType %d\n", u32ChnId, pstInBuf, pstOutBuf, pstDevRes->eBindType);
        goto RETRY;
    }

    CamOsTsemUp(&pstDevRes->DevCtxSem);

    CamOsTsemDown(&pstDevRes->ChnCtxSem[u32ChnId]);
    pstChnRes = pstDevRes->pastChnRes[u32ChnId];
    if (!DIVP_IS_CHN_CREATED(1896, u32ChnId))
    {
        DBG_WRN(1899, "chn[%d] not create\n", u32ChnId);
        goto DROP;
    }
    if (pstChnRes->eChnStatus != E_MI_DIVP_CHN_STARTED)
    {
        DBG_WRN(1905, "chn[%d] not start\n", u32ChnId);
        goto DROP;
    }

    if (_MI_DIVP_GetInputInfo(pstChnRes, pstInputTask, &stHalDivpInputInfo) != MI_SUCCESS
        || _MI_DIVP_GetOutputInfo(pstChnRes, pstOutputTask, &stHalDivpOutputInfo) != MI_SUCCESS)
    {
        DBG_WRN(1917, "chn[%d] get config info err\n", u32ChnId);
        goto DROP;
    }

    _MI_DIVP_SetChnAttr(pstChnRes, &stHalDivpInputInfo, &stHalDivpOutputInfo, pstMHALCMDQ);
    if (gbStretchTriggered && pstMHALCMDQ != NULL)
    {
        gbStretchTriggered = FALSE;
        MHAL_DIVP_WaitCmdQFrameDone(pstMHALCMDQ, E_MHAL_CMDQEVE_DIP_TRIG);
        DBG_INFO(1929, "CMDQ event = E_MHAL_CMDQEVE_DIP_TRIG");
    }
    if (pstMHALCMDQ != NULL)
        pstMHALCMDQ->MHAL_CMDQ_ClearTriggerEvent(pstMHALCMDQ);

    stRgnCmd.stChnPort.eModId = E_MI_RGN_MODID_DIVP;
    stRgnCmd.stChnPort.s32DevId = 0;
    stRgnCmd.stChnPort.s32ChnId = u32ChnId;
    stRgnCmd.stChnPort.s32OutputPortId = 0;
    stRgnCmd.stChnPortAttr.bEnable = TRUE;
    stRgnCmd.stChnPortAttr.bPpBuf = pstInBuf->stFrameData.ePhylayoutType == REALTIME_FRAME_DATA;
    stRgnCmd.stChnPortAttr.u8ProcessQNum = stRgnCmd.stChnPortAttr.bPpBuf ? 2 : 1;
    stRgnCmd.stChnPortAttr.stPoint.u32X = 0;
    stRgnCmd.stChnPortAttr.stPoint.u32Y = 0;
    stRgnCmd.stChnPortAttr.stSize.u32Width = pstChnRes->stOutputInfoPre.u16Width;
    stRgnCmd.stChnPortAttr.stSize.u32Height = pstChnRes->stOutputInfoPre.u16Height;
    stRgnCmd.stChnPortAttr.eMirFlipMode = E_MI_RGN_MIRFLIP_NONE;
    if (mi_rgn_Process(&stRgnCmd, pstMHALCMDQ) != MI_SUCCESS)
        DBG_ERR(1960, "mi_rgn_Process failed.\n");

    _MI_DIVP_SetInput2Pmode();
    stHalDivpInputInfo.b2P_Enable = pstChnRes->b2Pmode;

    pstInputTask->pInputTaskDrvPrivData = (void *)pstDevRes->u32IsrNum;
    pstOutputTask->pOutputTaskDrvPrivData = (void *)pstDevRes->u32IsrNum;
    if (EnMultiStepScaling)
        s32Ret = _MI_DIVP_MultiStepProcessDramData(pstChnRes, &stHalDivpInputInfo, &stHalDivpOutputInfo, pstMHALCMDQ);
    else
        s32Ret = MHAL_DIVP_ProcessDramData(pstChnRes->pHalCtx, &stHalDivpInputInfo, &stHalDivpOutputInfo, pstMHALCMDQ);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1978, "chn:%d mhal process DramData failed\n", u32ChnId);
        goto DROP;
    }

    _MI_DIVP_DumpFrame(&pstInBuf->stFrameData, u32ChnId);
    pstChnRes->u64EnqueueTaskCnt++;
    MI_SYS_BUG_ON(1992, CamOsAtomicRead(&pstChnRes->ChnEnqueueTaskCnt)<0);
    CamOsAtomicIncReturn(&pstChnRes->ChnEnqueueTaskCnt);
    CamOsTsemUp(&pstDevRes->ChnCtxSem[u32ChnId]);

    return E_MI_SYS_TASK_RUNING;

DROP:
    CamOsTsemUp(&pstDevRes->ChnCtxSem[u32ChnId]);
    eStatus = E_MI_SYS_TASK_DROP;
    goto EXIT;
RETRY:
    if (pstDevRes->eBindType == E_MI_SYS_BIND_TYPE_REALTIME || bDrop)
    {
DROP_DEV:
        CamOsTsemUp(&pstDevRes->DevCtxSem);
        eStatus = E_MI_SYS_TASK_DROP;
    }
    else
    {
        CamOsTsemUp(&pstDevRes->DevCtxSem);
        eStatus = E_MI_SYS_TASK_RETRY_LATER;
    }
EXIT:
    CamOsAtomicDecReturn(&pstDevRes->DevWorkingTaskCnt);
    MI_SYS_BUG_ON(2002, CamOsAtomicRead(&pstDevRes->DevWorkingTaskCnt)<0);

    return eStatus;
}

static MI_S32 _MI_DIVP_BarrierInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_U32 u32ChannelId, void *pUsrData)
{
    CamOsTsemDown(&_stModRes.stDevRes.ChnCtxSem[u32ChannelId]);
    if (!DIVP_IS_CHN_CREATED(2012, u32ChannelId))
    {
        CamOsTsemUp(&_stModRes.stDevRes.ChnCtxSem[u32ChannelId]);
        return E_MI_ERR_FAILED;
    }
    if (pstMHALCMDQ != NULL)
    {
        MHAL_DIVP_WaitCmdQFrameDone(pstMHALCMDQ, E_MHAL_CMDQEVE_DIP_TRIG);
        DBG_INFO(2022, "CMDQ event = E_MHAL_CMDQEVE_DIP_TRIG");
    }
    CamOsTsemUp(&_stModRes.stDevRes.ChnCtxSem[u32ChannelId]);

    return MI_SUCCESS;
}

static mi_sys_TaskStatus_e _MI_DIVP_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_U32 u32ChnId = pstInputTask->u32ChnId;
    MI_DIVP_ChnRes_t *pstChnRes;

    CamOsTsemDown(&_stModRes.stDevRes.ChnCtxSem[u32ChnId]);
    pstChnRes = _stModRes.stDevRes.pastChnRes[u32ChnId];
    if (!DIVP_IS_CHN_CREATED(2037, u32ChnId))
    {
        CamOsTsemUp(&_stModRes.stDevRes.ChnCtxSem[u32ChnId]);
        return E_MI_SYS_TASK_DONE;
    }
    CamOsTsemUp(&_stModRes.stDevRes.ChnCtxSem[u32ChnId]);

    if (pstMHALCMDQ != NULL)
        return E_MI_SYS_TASK_DONE;

    if (_MI_DIVP_CheckBufferDone(pstMHALCMDQ, (MI_U32)pstInputTask->pInputTaskDrvPrivData))
    {
        if (pstInputTask != pstChnRes->pstLastEnqueueInTask)
            return E_MI_SYS_TASK_DROP;
        if (pstChnRes->bRefresh)
        {
            pstChnRes->bRefresh = FALSE;
            pstChnRes->pstLastEnqueueInTask = NULL;
            return E_MI_SYS_TASK_RETRY_LATER;
        }
    }
    else if (u32MillsecAfterTaskEnqueued > 5000)
    {
        DBG_WRN(2068, "force check %u\n", pstInputTask->u32ChnId);
    }

    return E_MI_SYS_TASK_RUNING;
}

static mi_sys_TaskStatus_e _MI_DIVP_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData)
{
    return E_MI_SYS_TASK_DONE;
}

static void _MI_DIVP_DebugFinishTaskCntPerSec(MI_DIVP_ChnRes_t *pstChnRes)
{
    pstChnRes->u64FinishTaskCntPerSec++;
    if (jiffies - pstChnRes->u32FrameCntJiffies > SSTAR_CONFIG_HZ)
    {
        pstChnRes->u8PortFps = pstChnRes->u64FinishTaskCntPerSec;
        pstChnRes->u64FinishTaskCntPerSec = 0;
        pstChnRes->u32FrameCntJiffies = jiffies;
    }
}

static inline MI_BOOL _MI_DIVP_CheckFenceDone(MI_U32 u16ReadFence, MI_U32 u16SwFence)
{
    if (u16ReadFence < u16SwFence)
        return u16ReadFence + 0x10000 - u16SwFence <= 0x7fff;

    return u16ReadFence - u16SwFence <= 0x7fff;
}

static mi_sys_TaskStatus_e _MI_DIVP_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_U32 u32ChnId = pstOutputTask->u32ChnId;
    MI_BOOL bTaskDone = FALSE;
    MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_DIVP_ChnRes_t *pstChnRes;

    MI_SYS_BUG_ON(2105, !pstOutputTask);
    DIVP_CHECK_CHNID(2106, pstOutputTask->u32ChnId);

    CamOsTsemDown(&pstDevRes->ChnCtxSem[u32ChnId]);
    pstChnRes = pstDevRes->pastChnRes[u32ChnId];
    if (DIVP_IS_CHN_CREATED(2111, u32ChnId))
    {
        if (pstMHALCMDQ != NULL)
        {
            MS_U16 u16HwDummyRegVal = 0;

            pstMHALCMDQ->MHAL_CMDQ_ReadDummyRegCmdq(pstMHALCMDQ, &u16HwDummyRegVal);
            bTaskDone = _MI_DIVP_CheckFenceDone(u16HwDummyRegVal, pstOutputTask->u16TaskFence);
        }
        else if (_MI_DIVP_CheckBufferDone(pstMHALCMDQ, (MI_U32)pstOutputTask->pOutputTaskDrvPrivData))
        {
            pstOutputTask->pOutputTaskDrvPrivData = (void *)pstDevRes->u32IsrNum;
            if (gstMultiStepProcessTask.bNeedProcessLater == TRUE)
            {
                if (_MI_DIVP_MultiStepProcessDramData(pstChnRes, &gstMultiStepProcessTask.stInputInfo, &gstMultiStepProcessTask.stOutputInfo, NULL) != MI_SUCCESS)
                    DBG_ERR(2130, "multi step scaling failed\n");
            }
            else
            {
                bTaskDone = TRUE;
            }
        }

        if (bTaskDone)
        {
            pstChnRes->u64FinishTaskCnt++;
            _MI_DIVP_DebugFinishTaskCntPerSec(pstChnRes);
            CamOsAtomicDecReturn(&pstChnRes->ChnEnqueueTaskCnt);
            MI_SYS_BUG_ON(2143, CamOsAtomicRead(&pstChnRes->ChnEnqueueTaskCnt)<0);
            if (CamOsAtomicRead(&pstChnRes->ChnEnqueueTaskCnt) == 0)
                CamOsConditionWakeUpAll(&pstDevRes->TaskWaitCond);
            CamOsAtomicDecReturn(&pstDevRes->DevWorkingTaskCnt);
            MI_SYS_BUG_ON(2148, CamOsAtomicRead(&pstDevRes->DevWorkingTaskCnt)<0);
            if (CamOsAtomicRead(&pstDevRes->DevWorkingTaskCnt) == 0)
                CamOsConditionWakeUpAll(&pstDevRes->TaskWaitCond);
            CamOsTsemUp(&pstDevRes->ChnCtxSem[u32ChnId]);
            return E_MI_SYS_TASK_DONE;
        }

        if (u32MillsecAfterTaskEnqueued >= 5000)
        {
            DBG_WRN(2157, "chn[%d] check output task timeout, after task enqueud %d ms, TaskDrvPrivData:%d current irq cnt:%d\n",
                    u32ChnId, u32MillsecAfterTaskEnqueued, (MI_U32)pstOutputTask->pOutputTaskDrvPrivData, pstDevRes->u32IsrNum);
            _MI_DIVP_DumpFrameInfo(u32ChnId);
        }
        CamOsTsemUp(&pstDevRes->ChnCtxSem[u32ChnId]);
        return E_MI_SYS_TASK_RUNING;
    }

    DBG_ERR(2167, "chn[%d] is destroyed\n", u32ChnId);
    CamOsTsemUp(&pstDevRes->ChnCtxSem[u32ChnId]);

    return E_MI_SYS_TASK_DROP;
}

static mi_sys_TaskStatus_e _MI_DIVP_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_U32 u32ChnId = pstOutputTask->u32ChnId;
    MI_RGN_ChnPort_t stRgnChnPort;

    CamOsTsemDown(&_stModRes.stDevRes.ChnCtxSem[u32ChnId]);
    if (!DIVP_IS_CHN_CREATED(2182, u32ChnId))
    {
        CamOsTsemUp(&_stModRes.stDevRes.ChnCtxSem[u32ChnId]);
        return E_MI_SYS_TASK_DROP;
    }

    stRgnChnPort.eModId = E_MI_RGN_MODID_DIVP;
    stRgnChnPort.s32DevId = 0;
    stRgnChnPort.s32ChnId = pstOutputTask->u32ChnId;
    stRgnChnPort.s32OutputPortId = 0;
    if (mi_rgn_NotifyFrameDone(&stRgnChnPort) != MI_SUCCESS)
        DBG_ERR(2197, " mi_rgn_NotifyFenceDone failed.\n");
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

    MI_SYS_BUG_ON(2216, pstPortBindCaps == NULL);

    pstPortBindCaps->u32ExtSupportedBindMode |= E_MI_SYS_BIND_TYPE_FRAME_BASE;
    if (pstDevRes->u32DivpCaps & MI_DIVP_CAPS_REALTIME)
        pstPortBindCaps->u32ExtSupportedBindMode |= E_MI_SYS_BIND_TYPE_REALTIME;
    DBG_INFO(2224, "mask %u\n", pstPortBindCaps->u32ExtSupportedBindMode);

    return MI_SUCCESS;
}

static MI_S32 _MI_DIVP_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_SYS_BUG_ON(2232, pstPortBindCaps == NULL);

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

    CamOsTsemDown(&pstDevRes->ChnCtxSem[u32ChnId]);
    pstChnRes = pstDevRes->pastChnRes[u32ChnId];
    if (!DIVP_IS_CHN_CREATED(2257, u32ChnId))
        goto FAIL;

    if (pstBindSetting->u32BindMode & E_MI_SYS_BIND_TYPE_REALTIME)
    {
        if (!(pstDevRes->u32DivpCaps & MI_DIVP_CAPS_REALTIME))
        {
            DBG_WRN(2276, "divp no support realtime mode\n");
            stMhalDivpInputSrc.enInputSrc = E_MHAL_DIVP_INPUT_SRC_DRAM;
            goto FAIL;
        }
        stMhalDivpInputSrc.enInputSrc = E_MHAL_DIVP_INPUT_SRC_SCL;
        CamOsTsemDown(&pstDevRes->DevCtxSem);
        pstDevRes->eBindType = E_MI_SYS_BIND_TYPE_REALTIME;
        CamOsTsemUp(&pstDevRes->DevCtxSem);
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
        DBG_ERR(2292, "unsupport bindtype:%d\n", pstBindSetting->u32BindMode);
        goto FAIL;
    }

    pstChnRes->s32NeedDropCnt = 0;
    if (MHAL_DIVP_SetAttr(pstChnRes->pHalCtx, E_MHAL_DIVP_ATTR_INPUTSRC, &stMhalDivpInputSrc, NULL) != MI_SUCCESS)
        DBG_ERR(2300, "setAttr fail! attr type = E_MHAL_DIVP_ATTR_INPUTSRC, attr value = %u\n", stMhalDivpInputSrc.enInputSrc);
    CamOsTsemUp(&pstDevRes->ChnCtxSem[u32ChnId]);

    return MI_SUCCESS;

FAIL:
    CamOsTsemUp(&pstDevRes->ChnCtxSem[u32ChnId]);

    return E_MI_ERR_FAILED;
}

static MI_S32 _MI_DIVP_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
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
    for (u32ChnId = 0; u32ChnId <= MI_DIVP_MAX_CHN_NUM; u32ChnId++)
    {
        pstChnRes = _stModRes.stDevRes.pastChnRes[u32ChnId];
        if (DIVP_IS_CHN_CREATED(2347, u32ChnId) && pstChnRes->eChnStatus != E_MI_DIVP_CHN_INITED)
        {
            handle.OnPrintOut(handle, "%7d", u32ChnId);
            handle.OnPrintOut(handle, "%8d", pstChnRes->eChnStatus);
            handle.OnPrintOut(handle, "%9d", pstChnRes->bChnAttrChg);
            handle.OnPrintOut(handle, "%12d", pstChnRes->eaFieldType[0]);
            handle.OnPrintOut(handle, "%12d\n", pstChnRes->eaFieldType[1]);
        }
    }
    mutex_unlock(&_stChnResMutex);

    handle.OnPrintOut(handle, "\r\n%19s%7s%7s%7s%7s%10s%10s%9s%13s%11s\n", "ChnID", "CropX", "CropY", "CropW", "CropH",
                      "bHMirror", "bVMirror", "eDiType", "eRotateType", "eTnrLevel");
    mutex_lock(&_stChnResMutex);
    for (u32ChnId = 0; u32ChnId <= MI_DIVP_MAX_CHN_NUM; u32ChnId++)
    {
        pstChnRes = _stModRes.stDevRes.pastChnRes[u32ChnId];
        if (DIVP_IS_CHN_CREATED(2361, u32ChnId) && pstChnRes->eChnStatus != E_MI_DIVP_CHN_INITED)
        {
            handle.OnPrintOut(handle, "%12s", "ChnAttrPre");
            handle.OnPrintOut(handle, "%7d", u32ChnId);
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
    handle.OnPrintOut(handle, "%7s%12s%12s%12s%12s%10s%10s%10s%15s%15s\n", "ChnId", "InputChg", "bIPChg", "PreWidth", "PreHeight",
                      "Pixel", "Stride", "2Pmode", "EnqueueTask", "GetInTaskCnt");
    mutex_lock(&_stChnResMutex);
    for (u32ChnId = 0; u32ChnId <= MI_DIVP_MAX_CHN_NUM; u32ChnId++)
    {
        pstChnRes = _stModRes.stDevRes.pastChnRes[u32ChnId];
        if (!DIVP_IS_CHN_CREATED(2405, u32ChnId))
            continue;
        if (pstChnRes->eChnStatus == E_MI_DIVP_CHN_INITED)
            continue;
        handle.OnPrintOut(handle, "%7d", u32ChnId);
        handle.OnPrintOut(handle, "%12d", pstChnRes->bInputChange);
        handle.OnPrintOut(handle, "%12d", pstChnRes->bIPchg);
        handle.OnPrintOut(handle, "%12d", pstChnRes->stInputInfoPre.u16Width);
        handle.OnPrintOut(handle, "%12d", pstChnRes->stInputInfoPre.u16Height);
        handle.OnPrintOut(handle, "%10d", pstChnRes->stInputInfoPre.ePxlFmt);
        handle.OnPrintOut(handle, "%10d", pstChnRes->stInputInfoPre.u32Stride[0]);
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
    handle.OnPrintOut(handle, "%7s%12s%12s%12s%12s%12s%12s%12s%15s%10s\n", "ChnId", "OutputChg", "CompMode", "PreWidth", "PreHeight",
                      "Pixel", "Stride", "phyaddr", "FinishTaskCnt", "fps");
    mutex_lock(&_stChnResMutex);
    for (u32ChnId = 0; u32ChnId <= MI_DIVP_MAX_CHN_NUM; u32ChnId++)
    {
        pstChnRes = _stModRes.stDevRes.pastChnRes[u32ChnId];
        if (!DIVP_IS_CHN_CREATED(2435, u32ChnId))
            continue;
        if (pstChnRes->eChnStatus == E_MI_DIVP_CHN_INITED)
            continue;
        handle.OnPrintOut(handle, "%7d", u32ChnId);
        handle.OnPrintOut(handle, "%12d", pstChnRes->bOutputChange);
        handle.OnPrintOut(handle, "%12d", pstChnRes->stOutputPortAttr.eCompMode);
        handle.OnPrintOut(handle, "%12d", pstChnRes->stOutputInfoPre.u16Width);
        handle.OnPrintOut(handle, "%12d", pstChnRes->stOutputInfoPre.u16Height);
        handle.OnPrintOut(handle, "%12d", pstChnRes->stOutputInfoPre.ePxlFmt);
        handle.OnPrintOut(handle, "%12d", pstChnRes->stOutputInfoPre.u32Stride[0]);
        handle.OnPrintOut(handle, "%12llx", pstChnRes->stOutputInfoPre.u64Phyaddr[0]);
        handle.OnPrintOut(handle, "%15llu", pstChnRes->u64FinishTaskCnt);
        handle.OnPrintOut(handle, "%10d\n", pstChnRes->u8PortFps);
    }
    mutex_unlock(&_stChnResMutex);
    handle.OnPrintOut(handle, "-------------------------- end dump OUTPUT PORT info --------------------------------\n");

    return MI_SUCCESS;
}

static void _MI_DIVP_DumpFrame(MI_SYS_FrameData_t *pstFrameData, MI_U8 u8ChnId)
{
    char *pbuf;
    MI_S8 s8FilePath[128];
    MI_U8 *pu8DumpRootPath;
    MI_U32 u32BufSize;
    struct file *hFileHandle;
    MI_DIVP_ChnRes_t *pstChnRes = _stModRes.stDevRes.pastChnRes[u8ChnId];
    mm_segment_t fs;

    if (!DIVP_IS_CHN_CREATED(2465, u8ChnId))
        return;
    if (!pstChnRes->bDumpFrame)
        return;
    pstChnRes->bDumpFrame = FALSE;

    pu8DumpRootPath = pstChnRes->pu8DumpFramePath;
    sprintf(s8FilePath, "%s/dump_divp_chn%d_frame_w_%d_h_%d.yuv", pu8DumpRootPath, u8ChnId, pstFrameData->u16Width, pstFrameData->u16Height);
    hFileHandle = filp_open(s8FilePath, O_CREAT | O_WRONLY | O_TRUNC, 0644);
    if (IS_ERR(hFileHandle))
    {
        DBG_ERR(2478, "Open File Faild   PTR_ERR_fp=%d\n", (int)PTR_ERR(hFileHandle));
        return;
    }
    hFileHandle->f_op->llseek(hFileHandle, 0, SEEK_SET);
    if (hFileHandle == NULL)
    {
        DIVP_TRACE(2484, "divp dumpframe open file failed\n");
        return;
    }

    DIVP_TRACE(2489, "dumpframe(width:%d height:%d stride:%d size:%d) to %s\n", pstFrameData->u16Width, pstFrameData->u16Height,
               pstFrameData->u32Stride[0], pstFrameData->u32BufSize, s8FilePath);
    if (pstFrameData->ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV && pstFrameData->ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420
        && pstFrameData->ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21)
    {
        DIVP_TRACE(2499, "ePixelFormat %d not support!\n", pstFrameData->ePixelFormat);
        return;
    }

    if (pstFrameData->pVirAddr[0] == NULL)
        pstFrameData->pVirAddr[0] = mi_sys_Vmap(pstFrameData->phyAddr[0], pstFrameData->u32BufSize, FALSE);
    if (pstFrameData->pVirAddr[0] == NULL)
    {
        DIVP_TRACE(2529, "vmap paddr:%llx failed\n", pstFrameData->phyAddr[0]);
        return;
    }

    pbuf = pstFrameData->pVirAddr[0];
    u32BufSize = pstFrameData->u32BufSize;
    fs = get_fs();
    set_fs(KERNEL_DS);
    if (vfs_write(hFileHandle, pbuf, u32BufSize, &hFileHandle->f_pos) != u32BufSize)
    {
        DIVP_TRACE(2516, "write file failed\n");
        set_fs(fs);
        return;
    }
    set_fs(fs);
    filp_close(hFileHandle, NULL);
    mi_sys_UnVmap(pstFrameData->pVirAddr[0]);
    pstFrameData->pVirAddr[0] = NULL;
    DIVP_TRACE(2525, "dump frame buff(width:%d height:%d stride:%d) success\n", pstFrameData->u16Width, pstFrameData->u16Height, pstFrameData->u32Stride[0]);
}

static MI_S32 _MI_DIVP_CheckFrameID(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DIVP_CHN DivpChn;
    MI_DIVP_ChnRes_t *pstChnRes;

    MI_SYS_BUG_ON(2541, handle.OnPrintOut == NULL);
    if (argc >= 3)
    {
        DivpChn = (MI_U8)CamOsStrtoul(argv[1], NULL, 10);
        pstChnRes = _stModRes.stDevRes.pastChnRes[DivpChn];
        if (!DIVP_IS_CHN_CREATED(2546, DivpChn) || pstChnRes->eChnStatus != E_MI_DIVP_CHN_STARTED)
        {
            handle.OnPrintOut(handle, "channelID[%d] is not started status.\n", DivpChn);
            s32Ret = MI_DIVP_PROC_CMD_FAILED;
        }
        else
        {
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
                handle.OnPrintOut(handle, "argv[2] is error[ON, OFF].\n", DivpChn);
                return MI_DIVP_PROC_CMD_FAILED;
            }
            handle.OnPrintOut(handle, "ChanID %d bCheckFrameID %d \r\n", DivpChn, pstChnRes->bCheckFrameID);
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "DIVP CHECK FRAMEID CHANNEL ID; [ON, OFF];.\n");
        s32Ret = MI_DIVP_PROC_CMD_FAILED;
    }

    return s32Ret;
}

static MI_S32 _MI_DIVP_StopOneChnl(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DIVP_CHN DivpChn;
    MI_DIVP_ChnRes_t *pstChnRes;

    MI_SYS_BUG_ON(2588, handle.OnPrintOut == NULL);
    if (argc >= 3)
    {
        DivpChn = (MI_U8)CamOsStrtoul(argv[1], NULL, 10);
        pstChnRes = _stModRes.stDevRes.pastChnRes[DivpChn];
        if (DIVP_IS_CHN_CREATED(2593, DivpChn) && pstChnRes->eChnStatus != E_MI_DIVP_CHN_STARTED)
        {
            handle.OnPrintOut(handle, "channelID[%d] is error not Enable.\n", DivpChn);
            s32Ret = MI_DIVP_PROC_CMD_FAILED;
        }
        else
        {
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
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "DIVP STOP ONE CHANNEL CHANNEL ID; [ON, OFF];\n");
        s32Ret = MI_DIVP_PROC_CMD_FAILED;
    }

    return s32Ret;
}

static MI_S32 _MI_DIVP_ProcessOneChnl(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DIVP_CHN DivpChn;
    MI_DIVP_ChnRes_t *pstChnRes;

    MI_SYS_BUG_ON(2633, handle.OnPrintOut == NULL);
    if (argc >= 3)
    {
        DivpChn = (MI_U8)CamOsStrtoul(argv[1], NULL, 10);
        pstChnRes = _stModRes.stDevRes.pastChnRes[DivpChn];
        if (DIVP_IS_CHN_CREATED(2638, DivpChn) && pstChnRes->eChnStatus != E_MI_DIVP_CHN_STARTED)
        {
            handle.OnPrintOut(handle, "channelID[%d] is error not Enable.\n", DivpChn);
            s32Ret = MI_DIVP_PROC_CMD_FAILED;
        }
        else
        {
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
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "DIVP DISPOS ONE CHANNEL CHANNEL ID; [ON, OFF];\n");
        s32Ret = MI_DIVP_PROC_CMD_FAILED;
    }

    return s32Ret;
}

static MI_S32 _MI_DIVP_DebugTraceOnOff(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    const char *args;

    MI_SYS_BUG_ON(2681, handle.OnPrintOut == NULL);
    if (argc >= 2)
    {
        args = argv[1];
        if (!strcmp(args, "on") || !strcmp(args, "ON") || !strcmp(args, "1"))
        {
            gbDivpDebugOn = TRUE;
        }
        else if (!strcmp(args, "off") || !strcmp(args, "OFF") || !strcmp(args, "0"))
        {
            gbDivpDebugOn = FALSE;
        }
        else
        {
            handle.OnPrintOut(handle, "Invaild command param\n");
            gbDivpDebugOn = FALSE;
        }
        handle.OnPrintOut(handle, "divp debug:%s\n", gbDivpDebugOn == TRUE ? "on" : "off");
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        s32Ret = E_MI_ERR_FAILED;
    }

    return s32Ret;
}

static MI_S32 _MI_DIVP_DebugDumpFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8ChnId;
    MI_DIVP_ChnRes_t *pstChnRes;

    MI_SYS_BUG_ON(2721, handle.OnPrintOut == NULL);
    if (argc >= 3)
    {
        u8ChnId = CamOsStrtoul(argv[1], NULL, 10);
        pstChnRes = _stModRes.stDevRes.pastChnRes[u8ChnId];
        if (DIVP_IS_CHN_CREATED(2725, u8ChnId))
        {
            strcpy(pstChnRes->pu8DumpFramePath, argv[2]);
            pstChnRes->bDumpFrame = TRUE;
        }
        handle.OnPrintOut(handle, "chn[%d] dumpframe to %s\n", u8ChnId, pstChnRes->pu8DumpFramePath);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        s32Ret = E_MI_ERR_FAILED;
    }

    return s32Ret;
}

static MI_S32 _MI_DIVP_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_S32 _MI_DIVP_SclTaskFinishNotifer(DIVP_Scaling_Task_t *pstSclTask, MI_BOOL bSuccess)
{
    MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    pstSclTask->bFinished = bSuccess;
    CamOsConditionWakeUpAll(&pstDevRes->TaskWaitCond);

    return MI_SUCCESS;
}

static MI_S32 _MI_DIVP_CreateSclChn(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8ChnId = MI_DIVP_SCL_CHN;
    MHAL_DIVP_DeviceId_e eDevId = E_MHAL_DIVP_Device0;
    MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_DIVP_ChnRes_t *pstChnRes = pstDevRes->pastChnRes[u8ChnId];

    if (pstChnRes != NULL)
    {
        DBG_WRN(2770, "chn[%d] has been created\n", u8ChnId);
        return MI_DIVP_ERR_HAS_CREATED;
    }
    pstChnRes = CamOsMemCacheAlloc(&pstDevRes->ChnResCachep);
    pstDevRes->pastChnRes[u8ChnId] = pstChnRes;
    if (pstChnRes == NULL)
    {
        DBG_ERR(2778, "alloc chnres failed\n");
        return MI_DIVP_ERR_NO_RESOUCE;
    }
    memset(pstChnRes, 0, sizeof(*pstChnRes));

    if (MHAL_DIVP_CreateInstance(eDevId, MI_DIVP_MAX_SIZE, MI_DIVP_MAX_SIZE, mi_divp_Alloc, mi_divp_Free, u8ChnId, &pstChnRes->pHalCtx) == MI_SUCCESS)
    {
        CamOsTsemInit(&pstDevRes->ChnCtxSem[u8ChnId], 1);
        pstChnRes->eChnStatus = E_MI_DIVP_CHN_CREATED;
    }
    else
    {
        DBG_ERR(2795, "Fail to create chn[%d] instance in HAL layer.\n", u8ChnId);
        s32Ret = MI_DIVP_ERR_FAILED;
        _MI_DIVP_FreeChnRes(pstDevRes, u8ChnId);
    }

    return s32Ret;
}

static MI_S32 _MI_DIVP_DestroySclChn(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8ChnId = MI_DIVP_SCL_CHN;
    MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_DIVP_ChnRes_t *pstChnRes = pstDevRes->pastChnRes[u8ChnId];

    if (!DIVP_IS_CHN_CREATED(2812, u8ChnId))
    {
        DIVP_TRACE(2815, "chn:%d is not created\n", u8ChnId);
        return MI_SUCCESS;
    }

    CamOsTsemDown(&pstDevRes->ChnCtxSem[u8ChnId]);
    if (MHAL_DIVP_DestroyInstance(pstChnRes->pHalCtx) == MI_SUCCESS)
    {
        _MI_DIVP_FreeChnRes(pstDevRes, u8ChnId);
    }
    else
    {
        DBG_ERR(2827, "Fail to destroy chn[%d]. s32Ret = %d \n", u8ChnId, s32Ret);
        s32Ret = MI_DIVP_ERR_FAILED;
    }
    CamOsTsemUp(&pstDevRes->ChnCtxSem[u8ChnId]);
    CamOsTsemDeinit(&pstDevRes->ChnCtxSem[u8ChnId]);
    _gpstDivpScalingPendingTask = NULL;

    return s32Ret;
}

mi_sys_TaskStatus_e mi_divp_EnqueueSclTask(DIVP_Scaling_Task_t *pstSclTask)
{
    MI_S32 s32Ret;
    MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_DIVP_ChnRes_t *pstChnRes;
    MI_SYS_FrameData_t *pstSrcFrameData = &pstSclTask->srcFrameData;
    MI_SYS_FrameData_t *pstDstFrameData = &pstSclTask->dstFrameData;
    MHAL_DIVP_InputInfo_t stHalDivpInputInfo;
    MHAL_DIVP_OutPutInfo_t stHalDivpOutputInfo;

    memset(&stHalDivpInputInfo, 0, sizeof(stHalDivpInputInfo));
    memset(&stHalDivpOutputInfo, 0, sizeof(stHalDivpOutputInfo));

    CamOsTsemDown(&pstDevRes->DevCtxSem);
    if (pstDevRes->eBindType != E_MI_SYS_BIND_TYPE_REALTIME)
    {
        if (CamOsAtomicRead(&pstDevRes->DevWorkingTaskCnt) != 0 || _gpstDivpScalingPendingTask != NULL)
        {
            CamOsTsemUp(&pstDevRes->DevCtxSem);
            return E_MI_SYS_TASK_RETRY_LATER;
        }

        CamOsTsemDown(&pstDevRes->ChnCtxSem[MI_DIVP_SCL_CHN]);
        pstChnRes = pstDevRes->pastChnRes[MI_DIVP_SCL_CHN];
        if (DIVP_IS_CHN_CREATED(2867, MI_DIVP_SCL_CHN) && pstChnRes->pHalCtx != NULL)
        {
            mi_rgn_ProcessCmdInfo_t stRgnCmd;

            memset(&stRgnCmd, 0, sizeof(stRgnCmd));
            stRgnCmd.stChnPort.eModId = E_MI_RGN_MODID_DIVP;
            stRgnCmd.stChnPort.s32DevId = 0;
            stRgnCmd.stChnPort.s32ChnId = MI_DIVP_SCL_CHN;
            stRgnCmd.stChnPort.s32OutputPortId = 0;
            stRgnCmd.stChnPortAttr.bEnable = TRUE;
            if (mi_rgn_Process(&stRgnCmd, NULL) != MI_SUCCESS)
                DBG_ERR(2885, "mi_rgn_Process failed.\n");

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
                pstChnRes->stChnAttr.stCropRect = pstSclTask->stSrcCrop;
            }

            stHalDivpInputInfo.u64BufAddr[0] = pstSrcFrameData->phyAddr[0];
            stHalDivpInputInfo.u64BufAddr[1] = pstSrcFrameData->phyAddr[1];
            stHalDivpInputInfo.u64BufAddr[2] = pstSrcFrameData->phyAddr[2];
            stHalDivpInputInfo.u32BufSize = pstSrcFrameData->u32BufSize;
            stHalDivpInputInfo.u16InputWidth = pstSrcFrameData->u16Width;
            stHalDivpInputInfo.u16InputHeight = pstSrcFrameData->u16Height;
            stHalDivpInputInfo.u16Stride[0] = pstSrcFrameData->u32Stride[0];
            stHalDivpInputInfo.u16Stride[1] = pstSrcFrameData->u32Stride[1];
            stHalDivpInputInfo.u16Stride[2] = pstSrcFrameData->u32Stride[2];
            stHalDivpInputInfo.ePxlFmt = _MI_DIVP_TransSysPixelFormatToDivpHal(pstSrcFrameData->ePixelFormat);
            stHalDivpInputInfo.eTileMode = E_MHAL_DIVP_TILE_MODE_NONE;
            stHalDivpInputInfo.eScanMode = E_MHAL_DIVP_SCAN_MODE_PROGRESSIVE;
            stHalDivpInputInfo.stMfdecInfo.bDbEnable = FALSE;
            stHalDivpInputInfo.b2P_Enable = FALSE;
            _MI_DIVP_Crop(pstChnRes, FALSE, &stHalDivpInputInfo, TRUE);
            _MI_DIVP_InputWHAlignment(&stHalDivpInputInfo);

            stHalDivpOutputInfo.u64BufAddr[0] = pstDstFrameData->phyAddr[0];
            stHalDivpOutputInfo.u64BufAddr[1] = pstDstFrameData->phyAddr[1];
            stHalDivpOutputInfo.u64BufAddr[2] = pstDstFrameData->phyAddr[2];
            stHalDivpOutputInfo.u32BufSize = pstDstFrameData->u32BufSize;
            stHalDivpOutputInfo.u16OutputWidth = pstDstFrameData->u16Width;
            stHalDivpOutputInfo.u16OutputHeight = pstDstFrameData->u16Height;
            stHalDivpOutputInfo.u16Stride[0] = pstDstFrameData->u32Stride[0];
            stHalDivpOutputInfo.u16Stride[1] = pstDstFrameData->u32Stride[1];
            stHalDivpOutputInfo.u16Stride[2] = pstDstFrameData->u32Stride[2];
            stHalDivpOutputInfo.ePxlFmt = _MI_DIVP_TransSysPixelFormatToDivpHal(pstDstFrameData->ePixelFormat);
            _MI_DIVP_SetChnAttr(pstChnRes, &stHalDivpInputInfo, &stHalDivpOutputInfo, NULL);

            _gpstDivpScalingPendingTask = pstSclTask;
            if (EnMultiStepScaling)
                s32Ret = _MI_DIVP_MultiStepProcessDramData(pstChnRes, &stHalDivpInputInfo, &stHalDivpOutputInfo, NULL);
            else
                s32Ret = MHAL_DIVP_ProcessDramData(pstChnRes->pHalCtx, &stHalDivpInputInfo, &stHalDivpOutputInfo, NULL);
            if (s32Ret == MI_SUCCESS)
            {
                pstChnRes->u64EnqueueTaskCnt++;
                _MI_DIVP_DumpFrame(pstSrcFrameData, MI_DIVP_SCL_CHN);
                CamOsTsemUp(&pstDevRes->ChnCtxSem[MI_DIVP_SCL_CHN]);
                CamOsTsemUp(&pstDevRes->DevCtxSem);
                return E_MI_SYS_TASK_RUNING;
            }
            DBG_ERR(2946, "ProcessDramData failed\n");
            _gpstDivpScalingPendingTask = NULL;
        }
        CamOsTsemUp(&pstDevRes->ChnCtxSem[MI_DIVP_SCL_CHN]);
    }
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

static void mi_divp_Isr(unsigned int eIntNum, void *data)
{
    MI_DIVP_DevRes_t *pstDevRes = (MI_DIVP_DevRes_t *)data;

    if (pstDevRes == NULL)
        return;

    MHAL_DIVP_CleanFrameDoneIsr();
    if (_gpstDivpScalingPendingTask != NULL)
    {
        if (_gpstDivpScalingPendingTask->finish_notifier_call != NULL)
        {
            _gpstDivpScalingPendingTask->finish_notifier_call(_gpstDivpScalingPendingTask, TRUE);
            if (pstDevRes->pastChnRes[MI_DIVP_SCL_CHN] != NULL)
            {
                pstDevRes->pastChnRes[MI_DIVP_SCL_CHN]->u64FinishTaskCnt++;
                _MI_DIVP_DebugFinishTaskCntPerSec(pstDevRes->pastChnRes[MI_DIVP_SCL_CHN]);
            }
        }
        if (gstMultiStepProcessTask.bNeedProcessLater != TRUE)
            _gpstDivpScalingPendingTask = NULL;
    }
    pstDevRes->u32IsrNum++;
    mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, pstDevRes->stDevPassRes.u8PassId);
}

MI_S32 mi_divp_Init(void)
{
    mi_sys_ModuleDevInfo_t stModInfo;
    MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_DIVP_DevPassRes_t *pstDevPassRes = &pstDevRes->stDevPassRes;
    MI_U32 u32Index = 0;
    MI_U32 u32IrqId = 0;
    MI_S32 s32IrqRet;
    mi_sys_ModuleDevProcfsOps_t stModuleProcfsOps;

    if (_stModRes.u8InitCnt > 0)
    {
        DBG_INFO(3026, "Already Initialized.\n");
        _stModRes.u8InitCnt++;
        return MI_SUCCESS;
    }

    memset(pstDevRes, 0, sizeof(*pstDevRes));
    pstDevRes->u8DevId = 0;
    CamOsTsemInit(&pstDevRes->DevCtxSem, 1);
    CamOsAtomicSet(&pstDevRes->DevWorkingTaskCnt, 0);
    CamOsConditionInit(&pstDevRes->TaskWaitCond);
    if (CamOsMemCacheCreate(&pstDevRes->ChnResCachep, "divp_chnres_cache", sizeof(MI_DIVP_ChnRes_t), FALSE) != CAM_OS_OK)
    {
        DBG_ERR(3042, "create mem cache for divp chnres failed\n");
        return MI_DIVP_ERR_NO_RESOUCE;
    }

    if (MHAL_DIVP_GetChipCapbility(u32Index, &pstDevRes->u32DivpCaps) == MI_SUCCESS && (pstDevRes->u32DivpCaps & MI_DIVP_CAPS_SUPPORT))
    {
        if (MHAL_DIVP_Init(u32Index) == MI_SUCCESS)
            pstDevRes->u32DevNum++;
        else
            DBG_ERR(3063, "deinit channel %u fail! \n", u32Index);
    }
    else
    {
        DBG_WRN(3072, "u32DivpCaps = 0x%x, Device Index = %u. \n", pstDevRes->u32DivpCaps, u32Index);
    }

    pstDevPassRes->u8PassId = 0;
    pstDevPassRes->pstDevRes = pstDevRes;
    pstDevPassRes->stDevPassOpsInfo.force_accept_multi_inputtsk_count = max_task;
    DBG_INFO(3084, "max task %u\n", pstDevPassRes->stDevPassOpsInfo.force_accept_multi_inputtsk_count);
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
    pstDevPassRes->stDevPassOpsInfo.u16OutputTaskTimeoutMS = 5000;
    pstDevPassRes->stDevPassOpsInfo.reject_cmdq = TRUE;

    memset(&stModInfo, 0, sizeof(stModInfo));
    stModInfo.eModuleId = E_MI_MODULE_ID_DIVP;
    stModInfo.u32DevId = 0;
    stModInfo.u32DevInputPortNum = 1;
    stModInfo.u32DevOutputPortNum = 1;
    stModInfo.u32DevPassNum = 1;
    stModInfo.u32DevChnNum = MI_DIVP_MAX_CHN_NUM;
    stModInfo.u32ThreadPriority = thread_priority;
    stModInfo.astDevPassOps[0] = pstDevPassRes->stDevPassOpsInfo;

    memset(&stModuleProcfsOps, 0, sizeof(stModuleProcfsOps));
    stModuleProcfsOps.OnDumpDevAttr = _MI_DIVP_OnDumpDevAttr;
    stModuleProcfsOps.OnDumpChannelAttr = _MI_DIVP_OnDumpChannelAttr;
    stModuleProcfsOps.OnDumpInputPortAttr = _MI_DIVP_OnDumpInputPortAttr;
    stModuleProcfsOps.OnDumpOutPortAttr = _MI_DIVP_OnDumpOutPortAttr;
    stModuleProcfsOps.OnHelp = _MI_DIVP_OnHelp;

    pstDevRes->hMiDev = mi_sys_RegisterDev(&stModInfo, pstDevRes, &stModuleProcfsOps, MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
    if (pstDevRes->hMiDev == NULL)
        DBG_ERR(3146, "Fail to register dev");
    mi_sys_RegistCommand("checkframeid", 2, _MI_DIVP_CheckFrameID, pstDevRes->hMiDev);
    mi_sys_RegistCommand("processonechannel", 2, _MI_DIVP_ProcessOneChnl, pstDevRes->hMiDev);
    mi_sys_RegistCommand("stoponechannel", 2, _MI_DIVP_StopOneChnl, pstDevRes->hMiDev);
    mi_sys_RegistCommand("dumpframe", 2, _MI_DIVP_DebugDumpFrame, pstDevRes->hMiDev);
    mi_sys_RegistCommand("debug", 1, _MI_DIVP_DebugTraceOnOff, pstDevRes->hMiDev);

    MHAL_DIVP_GetIrqNum(&u32IrqId);
    DBG_INFO(3157, "u32IrqId = %d.\n", u32IrqId);
    s32IrqRet = CamOsIrqRequest(u32IrqId, mi_divp_Isr, "mi_divp_isr", pstDevRes);
    if (s32IrqRet != CAM_OS_OK)
        DBG_ERR(3162, "request_irq failed. u32IrqId = %u, s32IrqRet = %d.\n\n ", u32IrqId, s32IrqRet);
    MHAL_DIVP_EnableFrameDoneIsr(TRUE);

    if (EnMultiStepScaling && gphyMultiProcessBufAddr == 0)
    {
        if (mi_sys_PrivateDevChnHeapAlloc(E_MI_MODULE_ID_DIVP, 0, 0, "divp_multistep_scaling_buff", MI_DIVP_MULTI_STEP_BUF_SIZE, &gphyMultiProcessBufAddr, FALSE) != MI_SUCCESS)
            DBG_ERR(3170, "mi_sys_MMA_Alloc fail!!!\n");
        else
            DIVP_TRACE(3173, "divp multi step scaling buff addr:%llx\n", gphyMultiProcessBufAddr);
    }

    gbStretchTriggered = FALSE;
    _MI_DIVP_CreateSclChn();
    _stModRes.u8InitCnt++;
    DBG_EXIT_OK(3183);

    return MI_SUCCESS;
}

MI_S32 mi_divp_DeInit(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_U32 u32Index = 0;
    MI_U32 u32IrqId = 0;
    MS_U32 u32DivpCaps = 0;

    if (_stModRes.u8InitCnt > 1)
    {
        _stModRes.u8InitCnt--;
        return MI_SUCCESS;
    }

    _MI_DIVP_DestroySclChn();
    for (u32Index = 0; u32Index < MI_DIVP_MAX_CHN_NUM; u32Index++)
    {
        MI_IMPL_DIVP_StopChn(u32Index);
        MI_IMPL_DIVP_DestroyChn(u32Index);
        DBG_INFO(3215, "Force destroying channel %u.\n", u32Index);
    }
    CamOsTsemDeinit(&pstDevRes->DevCtxSem);
    CamOsConditionDeinit(&pstDevRes->TaskWaitCond);
    MHAL_DIVP_EnableFrameDoneIsr(FALSE);
    MHAL_DIVP_GetIrqNum(&u32IrqId);
    CamOsIrqFree(u32IrqId, pstDevRes);
    if (gphyMultiProcessBufAddr != 0)
    {
        mi_sys_PrivateDevChnHeapFree(E_MI_MODULE_ID_DIVP, 0, 0, gphyMultiProcessBufAddr);
        gphyMultiProcessBufAddr = 0;
    }
    s32Ret = mi_sys_UnRegisterDev(pstDevRes->hMiDev);
    if (s32Ret != MI_SUCCESS)
        DBG_ERR(3234, "mi_sys_UnRegisterDev failed ret:[%x]\n", s32Ret);

    u32Index = 0;
    if (MHAL_DIVP_GetChipCapbility(u32Index, &u32DivpCaps) == MI_SUCCESS && (u32DivpCaps & MI_DIVP_CAPS_SUPPORT))
    {
        if (MHAL_DIVP_DeInit(u32Index) != MI_SUCCESS)
        {
            DBG_ERR(3245, "deinit channel %u fail! \n", u32Index);
            s32Ret = MI_DIVP_ERR_FAILED;
        }
    }
    else
    {
        DBG_WRN(3250, "u32DivpCaps = 0x%x, u32Index = %u. \n", u32DivpCaps, u32Index);
    }
    pstDevRes->u32DevNum = 0;
    pstDevRes->u32ChnNum = 0;
    CamOsMemCacheDestroy(&pstDevRes->ChnResCachep);
    _stModRes.u8InitCnt--;

    return s32Ret;
}

MI_S32 MI_IMPL_DIVP_CreateChn(MI_DIVP_CHN DivpChn, MI_DIVP_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_DIVP_DeviceId_e eDevId = E_MHAL_DIVP_Device0;
    MI_SYS_FrameBufExtraConfig_t stInputAlignment;
    MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_DIVP_ChnRes_t *pstChnRes;

    DBG_ENTER_ARG(3281, "DivpChn = %d, bHorMirror = %d, bVerMirror = %d, eDiType = %d,            eRotateType = %d, eTnrLevel = %d, u32MaxWidth = %u, u32MaxHeight = %u,            crop(x, y, w, h) = (%u, %u, %u, %u). \n",
                  DivpChn, pstAttr->bHorMirror, pstAttr->bVerMirror, pstAttr->eDiType, pstAttr->eRotateType, pstAttr->eTnrLevel,
                  pstAttr->u32MaxWidth, pstAttr->u32MaxHeight, pstAttr->stCropRect.u16X, pstAttr->stCropRect.u16Y,
                  pstAttr->stCropRect.u16Width, pstAttr->stCropRect.u16Height);

    if (DivpChn == MI_DIVP_SCL_CHN)
    {
        if (DIVP_IS_CHN_CREATED(3291, DivpChn))
        {
            DBG_WRN(3295, "chn[%d] has been created\n", DivpChn);
            return MI_DIVP_ERR_HAS_CREATED;
        }
        s32Ret = _MI_DIVP_CreateSclChn();
        goto EXIT;
    }

    DIVP_CHECK_CHNID(3305, DivpChn);
    DIVP_CHECK_POINTER(3306, pstAttr);
    if (pstDevRes->u32ChnNum >= MI_DIVP_MAX_CHN_NUM)
    {
        DBG_ERR(3313, "max chn num[%d] has been created\n", pstDevRes->u32ChnNum);
        return MI_DIVP_ERR_NO_RESOUCE;
    }
    if (pstDevRes->pastChnRes[DivpChn] != NULL)
    {
        DBG_WRN(3320, "chn[%d] has been created\n", DivpChn);
        return MI_DIVP_ERR_HAS_CREATED;
    }
    pstChnRes = CamOsMemCacheAlloc(&pstDevRes->ChnResCachep);
    pstDevRes->pastChnRes[DivpChn] = pstChnRes;
    if (pstChnRes == NULL)
    {
        DBG_ERR(3328, "alloc chnres failed\n");
        return MI_DIVP_ERR_NO_RESOUCE;
    }
    memset(pstChnRes, 0, sizeof(*pstChnRes));

    if (_MI_DIVP_CheckAttrValue(pstAttr) != MI_SUCCESS)
    {
        DBG_ERR(3396, "Fail to create chn[%d], invalid input parameter.\n", DivpChn);
        s32Ret = MI_DIVP_ERR_FAILED;
        goto FREE;
    }
    if (MHAL_DIVP_CreateInstance(eDevId, pstAttr->u32MaxWidth, pstAttr->u32MaxHeight, mi_divp_Alloc, mi_divp_Free, DivpChn, &pstChnRes->pHalCtx) != MI_SUCCESS)
    {
        DBG_ERR(3388, "Fail to create chn[%d] instance in HAL layer.\n", DivpChn);
        s32Ret = MI_DIVP_ERR_FAILED;
        goto FREE;
    }

    CamOsTsemInit(&pstDevRes->ChnCtxSem[DivpChn], 1);
    CamOsTsemDown(&pstDevRes->ChnCtxSem[DivpChn]);
    pstDevRes->u32ChnNum++;
    pstChnRes->u32ChnId = DivpChn;
    pstChnRes->eChnStatus = E_MI_DIVP_CHN_CREATED;
    pstChnRes->bChnAttrChg = TRUE;
    pstChnRes->stChnAttrPre.u32MaxWidth = pstAttr->u32MaxWidth;
    pstChnRes->stChnAttrPre.u32MaxHeight = pstAttr->u32MaxHeight;
    pstChnRes->stChnAttrPre.bHorMirror = FALSE;
    pstChnRes->stChnAttrPre.bVerMirror = FALSE;
    pstChnRes->stChnAttrPre.eDiType = E_MI_DIVP_DI_TYPE_NUM;
    pstChnRes->stChnAttrPre.eRotateType = E_MI_SYS_ROTATE_NONE;
    pstChnRes->stChnAttrPre.eTnrLevel = E_MI_DIVP_TNR_LEVEL_NUM;
    memcpy(&pstChnRes->stChnAttr, pstAttr, sizeof(MI_DIVP_ChnAttr_t));
    memcpy(&pstChnRes->stChnAttrOrg, pstAttr, sizeof(MI_DIVP_ChnAttr_t));
    CamOsAtomicSet(&pstChnRes->ChnEnqueueTaskCnt, 0);

    memset(&stInputAlignment, 0, sizeof(stInputAlignment));
    if (pstAttr->eRotateType != E_MI_SYS_ROTATE_NONE)
    {
        stInputAlignment.u16BufHAlignment = 64;
        stInputAlignment.u16BufVAlignment = 64;
        stInputAlignment.bClearPadding = FALSE;
        if (mi_sys_SetInputPortBufExtConf(pstDevRes->hMiDev, DivpChn, 0, 0, &stInputAlignment) != MI_SUCCESS)
            DBG_ERR(3369, "Chnid %d Set Input port ext conf\n", DivpChn);
        mi_sys_SetInputPortSidebandMsg(pstDevRes->hMiDev, DivpChn, 0, 0, (2ULL << 61) | (pstAttr->eRotateType & 0x3ff));
    }
    else
    {
        stInputAlignment.u16BufHAlignment = 32;
        stInputAlignment.u16BufVAlignment = 2;
        stInputAlignment.bClearPadding = FALSE;
        if (mi_sys_SetInputPortBufExtConf(pstDevRes->hMiDev, DivpChn, 0, 0, &stInputAlignment) != MI_SUCCESS)
            DBG_ERR(3380, "Chnid %d Set Input port ext conf\n", DivpChn);
        mi_sys_SetInputPortSidebandMsg(pstDevRes->hMiDev, DivpChn, 0, 0, 0);
    }
    CamOsTsemUp(&pstDevRes->ChnCtxSem[DivpChn]);
    goto EXIT;

FREE:
    _MI_DIVP_FreeChnRes(pstDevRes, DivpChn);
EXIT:
    DBG_EXIT_OK(3403);

    return s32Ret;
}

MI_S32 MI_IMPL_DIVP_DestroyChn(MI_DIVP_CHN DivpChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_DIVP_ChnRes_t *pstChnRes;

    DBG_ENTER_ARG(3414, "DivpChn = %d.\n", DivpChn);

    if (DivpChn == MI_DIVP_SCL_CHN)
    {
        if (!DIVP_IS_CHN_CREATED(3418, DivpChn))
        {
            DIVP_TRACE(3421, "chn:%d is not created\n", DivpChn);
            return MI_SUCCESS;
        }
        s32Ret = _MI_DIVP_DestroySclChn();
        goto EXIT;
    }

    DIVP_CHECK_CHNID(3431, DivpChn);
    pstChnRes = pstDevRes->pastChnRes[DivpChn];
    if (!DIVP_IS_CHN_CREATED(3434, DivpChn))
    {
        DIVP_TRACE(3437, "chn:%d is not created\n", DivpChn);
        return MI_SUCCESS;
    }
    if (pstChnRes->eChnStatus == E_MI_DIVP_CHN_STARTED)
    {
        DBG_EXIT_ERR(3443, "destroy channel fail. channel is not stoped. u32ChnId = %d.\n", DivpChn);
        s32Ret = MI_DIVP_ERR_CHN_NOT_STOPED;
        goto EXIT;
    }

    CamOsConditionTimedWait(&pstDevRes->TaskWaitCond, CamOsAtomicRead(&pstChnRes->ChnEnqueueTaskCnt) == 0, 25000);
    if (CamOsAtomicRead(&pstChnRes->ChnEnqueueTaskCnt) != 0)
        DBG_WRN(3452, "chn:%d EnqueueTaskCnt:%d\n", DivpChn, CamOsAtomicRead(&pstChnRes->ChnEnqueueTaskCnt));

    CamOsTsemDown(&pstDevRes->ChnCtxSem[DivpChn]);
    if (MHAL_DIVP_DestroyInstance(pstChnRes->pHalCtx) == MI_SUCCESS)
    {
        /* tasks that did not end must not keep the device busy for the other channels */
        if (CamOsAtomicSubReturn(&pstDevRes->DevWorkingTaskCnt, CamOsAtomicRead(&pstChnRes->ChnEnqueueTaskCnt)) == 0)
            CamOsConditionWakeUpAll(&pstDevRes->TaskWaitCond);
        _MI_DIVP_FreeChnRes(pstDevRes, DivpChn);
        pstDevRes->u32ChnNum--;
    }
    else
    {
        DBG_ERR(3464, "Fail to destroy chn[%d]. s32Ret = %d \n", DivpChn, s32Ret);
        s32Ret = MI_DIVP_ERR_FAILED;
    }
    CamOsTsemUp(&pstDevRes->ChnCtxSem[DivpChn]);
    CamOsTsemDeinit(&pstDevRes->ChnCtxSem[DivpChn]);

EXIT:
    DBG_EXIT_OK(3473);

    return s32Ret;
}

MI_S32 MI_IMPL_DIVP_SetChnAttr(MI_DIVP_CHN DivpChn, MI_DIVP_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DIVP_ChnRes_t *pstChnRes;

    DIVP_CHECK_CHNID(3482, DivpChn);
    DIVP_CHECK_POINTER(3483, pstAttr);

    CamOsTsemDown(&_stModRes.stDevRes.ChnCtxSem[DivpChn]);
    pstChnRes = _stModRes.stDevRes.pastChnRes[DivpChn];
    if (!DIVP_IS_CHN_CREATED(3486, DivpChn))
    {
        CamOsTsemUp(&_stModRes.stDevRes.ChnCtxSem[DivpChn]);
        return E_MI_ERR_FAILED;
    }

    DBG_ENTER_ARG(3493, "DivpChn = %d, bHorMirror = %d, bVerMirror = %d,               eDiType = %d, eRotateType = %d, eTnrLevel = %d,               u32MaxWidth = %u, u32MaxHeight = %u, crop(x, y, w, h) = (%u, %u, %u, %u). \n",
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
        DBG_ERR(3512, "invalid channel attribute!!\n");
        s32Ret = MI_DIVP_ERR_INVALID_PARAM;
    }
    CamOsTsemUp(&_stModRes.stDevRes.ChnCtxSem[DivpChn]);
    DBG_INFO(3517, "s32Ret = 0x%x.\n", s32Ret);

    return s32Ret;
}

MI_S32 MI_IMPL_DIVP_GetChnAttr(MI_DIVP_CHN DivpChn, MI_DIVP_ChnAttr_t *pstAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DIVP_ChnRes_t *pstChnRes;

    DIVP_CHECK_CHNID(3526, DivpChn);
    DIVP_CHECK_POINTER(3527, pstAttr);
    DBG_ENTER_ARG(3528, "Chn%d\n", DivpChn);

    CamOsTsemDown(&_stModRes.stDevRes.ChnCtxSem[DivpChn]);
    if (!DIVP_IS_CHN_CREATED(3531, DivpChn))
    {
        CamOsTsemUp(&_stModRes.stDevRes.ChnCtxSem[DivpChn]);
        return E_MI_ERR_FAILED;
    }
    pstChnRes = _stModRes.stDevRes.pastChnRes[DivpChn];
    memcpy(pstAttr, &pstChnRes->stChnAttr, sizeof(MI_DIVP_ChnAttr_t));
    CamOsTsemUp(&_stModRes.stDevRes.ChnCtxSem[DivpChn]);
    DBG_EXIT_ARG(3540, "DivpChn = %d, bHorMirror = %d, bVerMirror = %d,                 eDiType = %d, eRotateType = %d, eTnrLevel = %d,                 u32MaxWidth = %u, u32MaxHeight = %u, crop(x, y, w, h) = (%u, %u, %u, %u). s32Ret = 0x%x.\n",
                 DivpChn, pstAttr->bHorMirror, pstAttr->bVerMirror, pstAttr->eDiType, pstAttr->eRotateType, pstAttr->eTnrLevel,
                 pstAttr->u32MaxWidth, pstAttr->u32MaxHeight, pstAttr->stCropRect.u16X, pstAttr->stCropRect.u16Y,
                 pstAttr->stCropRect.u16Width, pstAttr->stCropRect.u16Height, s32Ret);

    return s32Ret;
}

MI_S32 MI_IMPL_DIVP_StartChn(MI_DIVP_CHN DivpChn)
{
    MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_DIVP_ChnRes_t *pstChnRes;

    DIVP_CHECK_CHNID(3556, DivpChn);
    DBG_ENTER_ARG(3557, "DivpChn = %d.\n", DivpChn);

    CamOsTsemDown(&pstDevRes->ChnCtxSem[DivpChn]);
    pstChnRes = pstDevRes->pastChnRes[DivpChn];
    if (!DIVP_IS_CHN_CREATED(3562, DivpChn))
    {
        CamOsTsemUp(&pstDevRes->ChnCtxSem[DivpChn]);
        return E_MI_ERR_FAILED;
    }
    if (!pstChnRes->bStart)
    {
        pstChnRes->eChnStatus = E_MI_DIVP_CHN_STARTED;
        mi_sys_EnableOutputPort(pstDevRes->hMiDev, DivpChn, 0, 0);
        mi_sys_EnableInputPort(pstDevRes->hMiDev, DivpChn, 0, 0);
        mi_sys_EnableChannel(pstDevRes->hMiDev, DivpChn);
        pstChnRes->bStart = TRUE;
    }
    CamOsTsemUp(&pstDevRes->ChnCtxSem[DivpChn]);
    DBG_EXIT_OK(3579);

    return MI_SUCCESS;
}

MI_S32 MI_IMPL_DIVP_StopChn(MI_DIVP_CHN DivpChn)
{
    MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_DIVP_ChnRes_t *pstChnRes;

    DBG_ENTER(3588);
    pstChnRes = pstDevRes->pastChnRes[DivpChn];
    if (!DIVP_IS_CHN_CREATED(3591, DivpChn))
    {
        DIVP_TRACE(3594, "chn:%d is not created\n", DivpChn);
        return MI_SUCCESS;
    }

    CamOsTsemDown(&pstDevRes->ChnCtxSem[DivpChn]);
    if (pstChnRes->bStart == TRUE)
    {
        if (pstChnRes->eChnStatus < E_MI_DIVP_CHN_STOPED)
            pstChnRes->eChnStatus = E_MI_DIVP_CHN_STOPED;
        else
            DBG_INFO(3608, "channel has been stoped. eChnStatus = %u.\n", pstChnRes->eChnStatus);
        mi_sys_DisableChannel(pstDevRes->hMiDev, DivpChn);
        mi_sys_DisableOutputPort(pstDevRes->hMiDev, DivpChn, 0, 0);
        mi_sys_DisableInputPort(pstDevRes->hMiDev, DivpChn, 0, 0);
        pstChnRes->bStart = FALSE;
    }
    CamOsTsemUp(&pstDevRes->ChnCtxSem[DivpChn]);
    DBG_EXIT_OK(3617);

    return MI_SUCCESS;
}

MI_S32 MI_IMPL_DIVP_RefreshChn(MI_DIVP_CHN DivpChn)
{
    MI_DIVP_ChnRes_t *pstChnRes;

    DBG_ENTER_ARG(3625, "DivpChn = %u. \n", DivpChn);
    CamOsTsemDown(&_stModRes.stDevRes.ChnCtxSem[DivpChn]);
    pstChnRes = _stModRes.stDevRes.pastChnRes[DivpChn];
    if (!DIVP_IS_CHN_CREATED(3628, DivpChn))
    {
        DBG_ERR(3631, "chn:%d is not created\n", DivpChn);
        CamOsTsemUp(&_stModRes.stDevRes.ChnCtxSem[DivpChn]);
        return E_MI_ERR_FAILED;
    }
    pstChnRes->bRefresh = TRUE;
    CamOsTsemUp(&_stModRes.stDevRes.ChnCtxSem[DivpChn]);
    DBG_EXIT_OK(3638);

    return MI_SUCCESS;
}

MI_S32 MI_IMPL_DIVP_SetOutputPortAttr(MI_DIVP_CHN DivpChn, MI_DIVP_OutputPortAttr_t *pstOutputPortAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_DIVP_ChnRes_t *pstChnRes;
    MI_SYS_FrameBufExtraConfig_t stOutputBuffAlignment;

    DIVP_CHECK_CHNID(3649, DivpChn);
    DIVP_CHECK_POINTER(3650, pstOutputPortAttr);
    DBG_ENTER_ARG(3651, "DivpChn = %d. port Width = %u, Height = %u, pixelformat = %u, eCompressMode = %d.\n", DivpChn,
                  pstOutputPortAttr->u32Width, pstOutputPortAttr->u32Height, pstOutputPortAttr->ePixelFormat, pstOutputPortAttr->eCompMode);

    CamOsTsemDown(&pstDevRes->ChnCtxSem[DivpChn]);
    pstChnRes = pstDevRes->pastChnRes[DivpChn];
    if (!DIVP_IS_CHN_CREATED(3657, DivpChn))
    {
        CamOsTsemUp(&pstDevRes->ChnCtxSem[DivpChn]);
        return E_MI_ERR_FAILED;
    }

    if (pstOutputPortAttr->u32Width > MI_DIVP_MAX_SIZE || pstOutputPortAttr->u32Width < 32
        || pstOutputPortAttr->u32Height > MI_DIVP_MAX_SIZE || pstOutputPortAttr->u32Height < 4
        || (pstOutputPortAttr->u32Width & 1) || (pstOutputPortAttr->u32Height & 1)
        || pstOutputPortAttr->eCompMode != E_MI_SYS_COMPRESS_MODE_NONE
        || (pstOutputPortAttr->ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV
            && pstOutputPortAttr->ePixelFormat != E_MI_SYS_PIXEL_FRAME_ARGB8888
            && pstOutputPortAttr->ePixelFormat != E_MI_SYS_PIXEL_FRAME_ABGR8888
            && pstOutputPortAttr->ePixelFormat != E_MI_SYS_PIXEL_FRAME_RGB565
            && pstOutputPortAttr->ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420
            && pstOutputPortAttr->ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21
            && pstOutputPortAttr->ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_MST_420))
    {
        DBG_ERR(3679, "output port attribute is invalid(width:%d height:%d pixformat:%d eCompMode:%d)\n",
                pstOutputPortAttr->u32Width, pstOutputPortAttr->u32Height, pstOutputPortAttr->ePixelFormat, pstOutputPortAttr->eCompMode);
        s32Ret = MI_DIVP_ERR_INVALID_PARAM;
    }
    else
    {
        memset(&stOutputBuffAlignment, 0, sizeof(stOutputBuffAlignment));
        stOutputBuffAlignment.u16BufHAlignment = 16;
        stOutputBuffAlignment.u16BufVAlignment = 2;
        stOutputBuffAlignment.u16BufChromaAlignment = 1;
        stOutputBuffAlignment.bClearPadding = FALSE;
        if (mi_sys_SetOutputPortBufExtConf(pstDevRes->hMiDev, DivpChn, 0, 0, &stOutputBuffAlignment) != MI_SUCCESS)
            DBG_ERR(3703, "chnid:%d set output buff align failed\n", DivpChn);
        memcpy(&pstChnRes->stOutputPortAttr, pstOutputPortAttr, sizeof(MI_DIVP_OutputPortAttr_t));
    }
    CamOsTsemUp(&pstDevRes->ChnCtxSem[DivpChn]);
    DBG_EXIT_ARG(3711, "DivpChn = %d. port Width = %u, Height = %u, pixelformat = %u, eCompressMode = %d.\n", DivpChn,
                 pstChnRes->stOutputPortAttr.u32Width, pstChnRes->stOutputPortAttr.u32Height,
                 pstChnRes->stOutputPortAttr.ePixelFormat, pstChnRes->stOutputPortAttr.eCompMode);

    return s32Ret;
}

MI_S32 MI_IMPL_DIVP_GetOutputPortAttr(MI_DIVP_CHN DivpChn, MI_DIVP_OutputPortAttr_t *pstOutputPortAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DIVP_ChnRes_t *pstChnRes;

    DIVP_CHECK_CHNID(3723, DivpChn);
    DIVP_CHECK_POINTER(3724, pstOutputPortAttr);
    DBG_ENTER_ARG(3725, "chn%d\n", DivpChn);

    CamOsTsemDown(&_stModRes.stDevRes.ChnCtxSem[DivpChn]);
    pstChnRes = _stModRes.stDevRes.pastChnRes[DivpChn];
    if (!DIVP_IS_CHN_CREATED(3728, DivpChn))
    {
        CamOsTsemUp(&_stModRes.stDevRes.ChnCtxSem[DivpChn]);
        return E_MI_ERR_FAILED;
    }
    memcpy(pstOutputPortAttr, &pstChnRes->stOutputPortAttr, sizeof(MI_DIVP_OutputPortAttr_t));
    CamOsTsemUp(&_stModRes.stDevRes.ChnCtxSem[DivpChn]);
    DBG_EXIT_ARG(3738, "DivpChn = %d. port Width = %u, Height = %u, pixelformat = %u, eCompressMode = %d, s32Ret = 0x%x\n", DivpChn,
                 pstOutputPortAttr->u32Width, pstOutputPortAttr->u32Height, pstOutputPortAttr->ePixelFormat, pstOutputPortAttr->eCompMode, s32Ret);

    return s32Ret;
}

static inline MI_U32 _MI_DIVP_GetBufSize(MI_DIVP_DirectBuf_t *pstBuf, MI_SYS_FrameData_t *pstFrameData)
{
    if (pstBuf->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
        return pstFrameData->u32Stride[0] * pstFrameData->u16Height * 3 / 2;

    return pstFrameData->u32Stride[0] * pstFrameData->u16Height;
}

MI_S32 MI_IMPL_DIVP_StretchBuf(MI_DIVP_DirectBuf_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcCrop, MI_DIVP_DirectBuf_t *pstDstBuf)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DIVP_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_DIVP_ChnRes_t *pstChnRes;
    DIVP_Scaling_Task_t *pstSclTask = NULL;
    mi_sys_TaskStatus_e eStatus;

    CamOsTsemDown(&pstDevRes->ChnCtxSem[MI_DIVP_SCL_CHN]);
    pstChnRes = pstDevRes->pastChnRes[MI_DIVP_SCL_CHN];
    if (!DIVP_IS_CHN_CREATED(3754, MI_DIVP_SCL_CHN) || pstChnRes->pHalCtx == NULL)
    {
        DBG_ERR(3758, "no resource for stretch\n");
        CamOsTsemUp(&pstDevRes->ChnCtxSem[MI_DIVP_SCL_CHN]);
        goto EXIT;
    }
    CamOsTsemUp(&pstDevRes->ChnCtxSem[MI_DIVP_SCL_CHN]);

    if (pstSrcBuf == NULL || pstDstBuf == NULL)
    {
        DBG_ERR(3766, "parameter is invalid\n");
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }
    pstSclTask = CamOsMemAlloc(sizeof(DIVP_Scaling_Task_t));
    if (pstSclTask == NULL)
    {
        DBG_ERR(3774, "alloc SclTask failed\n");
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }
    memset(pstSclTask, 0, sizeof(DIVP_Scaling_Task_t));

    pstSclTask->srcFrameData.ePixelFormat = pstSrcBuf->ePixelFormat;
    pstSclTask->srcFrameData.phyAddr[0] = pstSrcBuf->phyAddr[0];
    pstSclTask->srcFrameData.phyAddr[1] = pstSrcBuf->phyAddr[1];
    pstSclTask->srcFrameData.u16Width = pstSrcBuf->u32Width;
    pstSclTask->srcFrameData.u16Height = pstSrcBuf->u32Height;
    pstSclTask->srcFrameData.u32Stride[0] = pstSrcBuf->u32Stride[0];
    pstSclTask->srcFrameData.u32Stride[1] = pstSrcBuf->u32Stride[1];
    pstSclTask->srcFrameData.u32BufSize = _MI_DIVP_GetBufSize(pstSrcBuf, &pstSclTask->srcFrameData);

    pstSclTask->dstFrameData.ePixelFormat = pstDstBuf->ePixelFormat;
    pstSclTask->dstFrameData.phyAddr[0] = pstDstBuf->phyAddr[0];
    pstSclTask->dstFrameData.phyAddr[1] = pstDstBuf->phyAddr[1];
    pstSclTask->dstFrameData.u16Width = pstDstBuf->u32Width;
    pstSclTask->dstFrameData.u16Height = pstDstBuf->u32Height;
    pstSclTask->dstFrameData.u32Stride[0] = pstDstBuf->u32Stride[0];
    pstSclTask->dstFrameData.u32Stride[1] = pstDstBuf->u32Stride[1];
    pstSclTask->dstFrameData.u32BufSize = _MI_DIVP_GetBufSize(pstDstBuf, &pstSclTask->dstFrameData);

    if (pstSrcCrop != NULL)
    {
        pstSclTask->stSrcCrop = *pstSrcCrop;
    }
    else
    {
        pstSclTask->stSrcCrop.u16X = 0;
        pstSclTask->stSrcCrop.u16Y = 0;
        pstSclTask->stSrcCrop.u16Width = pstSrcBuf->u32Width;
        pstSclTask->stSrcCrop.u16Height = pstSrcBuf->u32Height;
    }
    pstSclTask->finish_notifier_call = _MI_DIVP_SclTaskFinishNotifer;

    while ((eStatus = mi_divp_EnqueueSclTask(pstSclTask)) == E_MI_SYS_TASK_RETRY_LATER)
    {
        CamOsConditionTimedWait(&pstDevRes->TaskWaitCond, CamOsAtomicRead(&pstDevRes->DevWorkingTaskCnt) == 0, 10);
    }
    if (eStatus != E_MI_SYS_TASK_RUNING)
    {
        DBG_ERR(3834, "Enqueue SclTask Failed\n");
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }

    pstChnRes->eChnStatus = E_MI_DIVP_CHN_STARTED;
    do
    {
        CamOsConditionTimedWait(&pstDevRes->TaskWaitCond, pstSclTask->bFinished == TRUE, 5000);
        if (pstSclTask->bFinished != TRUE)
        {
            DBG_ERR(3845, "Process SclTask Timeout\n");
            s32Ret = E_MI_ERR_FAILED;
            goto EXIT;
        }
        gbStretchTriggered = TRUE;
        pstSclTask->bFinished = FALSE;
        if (gstMultiStepProcessTask.bNeedProcessLater != TRUE)
            break;
        if (_MI_DIVP_MultiStepProcessDramData(pstChnRes, &gstMultiStepProcessTask.stInputInfo, &gstMultiStepProcessTask.stOutputInfo, NULL) != MI_SUCCESS)
        {
            DBG_ERR(3861, "multi step scaling failed\n");
            s32Ret = E_MI_ERR_FAILED;
            goto EXIT;
        }
    } while (1);

EXIT:
    pstChnRes->eChnStatus = E_MI_DIVP_CHN_STOPED;
    if (pstSclTask != NULL)
        CamOsMemRelease(pstSclTask);

    return s32Ret;
}
