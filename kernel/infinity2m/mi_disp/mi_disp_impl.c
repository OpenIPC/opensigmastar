#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/string.h>
#include <linux/slab.h>
#include <linux/fs.h>
#include <linux/list.h>
#include <linux/jiffies.h>
#include <linux/interrupt.h>
#include <linux/semaphore.h>
#include <linux/math64.h>
#include <asm/uaccess.h>

#include "mdrv_miu.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_syscfg_datatype.h"
#include "mi_syscfg.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal.h"
#include "mi_sys_proc_fs_internal.h"
#include "mi_print.h"
#include "mi_sys_debug.h"
#include "mi_disp_datatype.h"
#include "mi_gfx.h"
#include "mhal_disp_datatype.h"
#include "mhal_disp.h"
#include "mi_vdec_internal.h"
#include "mi_disp_datatype_internal.h"
#include "mi_disp_impl.h"

extern struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
extern struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *proc_dir_entry);

#define MI_DISP_DEV_NUM           1
#define MI_DISP_LAYER_NUM         2
#define MI_DISP_INPUTPORT_NUM     16
#define MI_DISP_GAMMA_ENTRY_NUM   33
#define MI_DISP_SUBLAYER_CHN      16
#define MI_DISP_DEV_CHN_NUM       (MI_DISP_SUBLAYER_CHN + 1)
#define MI_DISP_DEV_PASS_NUM      1

#define DISP_SIDEBAND_TYPE_ROTATE 2
#define DISP_SIDEBAND_TYPE(msg)   ((msg) >> 61)
#define DISP_SIDEBAND_ACK(msg)    ({ MI_U64 u64Ack = ((msg) >> 60) & 1; u64Ack; })

#define DISP_HAL_INTF_HDMI        0x01
#define DISP_HAL_INTF_CVBS        0x02
#define DISP_HAL_INTF_VGA         0x04
#define DISP_HAL_INTF_YPBPR       0x08
#define DISP_HAL_INTF_LCD         0x10

/* MMU client ids of the scaler: DC0 reads layer 0, DC1 reads layer 1. */
#define DISP_MMU_ROT0_R           0x24
#define DISP_MMU_ROT0_W           0x25
#define DISP_MMU_ROT1_R           0x26
#define DISP_MMU_ROT1_W           0x27
#define DISP_MMU_LAYER1_0         0x28
#define DISP_MMU_LAYER1_1         0x29
#define DISP_MMU_LAYER0_0         0x2a
#define DISP_MMU_LAYER0_1         0x2b

#define DISP_MAX(a, b)            (((a) > (b)) ? (a) : (b))
#define DISP_MIN(a, b)            (((a) < (b)) ? (a) : (b))
#define DISP_ALIGN2_UP(x)         (((x) + 1) / 2 * 2)
#define DISP_ALIGN2_DOWN(x)       ((x) / 2 * 2)

#define DISP_CHECK_DEVID(line, devid)                    \
    do                                                   \
    {                                                    \
        if ((MI_U32)(devid) >= MI_DISP_DEV_NUM)          \
        {                                                \
            DBG_ERR(line, "Invild Display Dev!!!\n");    \
            return s32Ret;                               \
        }                                                \
    } while (0)

#define DISP_CHECK_LAYERID(line, layerid)                \
    do                                                   \
    {                                                    \
        if ((MI_U32)(layerid) >= MI_DISP_LAYER_NUM)      \
        {                                                \
            DBG_ERR(line, "Invild Display Layer!!!\n");  \
            return s32Ret;                               \
        }                                                \
    } while (0)

#define DISP_CHECK_PORTID(line, portid)                  \
    do                                                   \
    {                                                    \
        if ((MI_U32)(portid) >= MI_DISP_INPUTPORT_NUM)   \
        {                                                \
            DBG_ERR(line, "Invild Input Port!!!\n");     \
            return s32Ret;                               \
        }                                                \
    } while (0)

#define DISP_CHECK_POINTER(line, ptr)                    \
    do                                                   \
    {                                                    \
        if ((ptr) == NULL)                               \
        {                                                \
            DBG_ERR(line, "[%s]NULL pointer!!!\n", __func__);     \
            return s32Ret;                               \
        }                                                \
    } while (0)

#define DISP_GET_DEVRES(devid)     (((devid) >= MI_DISP_DEV_NUM) ? NULL : &_stModRes.astDevRes[devid])
#define DISP_GET_LAYERRES(layerid) (((layerid) >= MI_DISP_LAYER_NUM) ? NULL : &_stLayerRes[layerid])
#define DISP_GET_PORTRES(layerid, portid) \
    (((layerid) >= MI_DISP_LAYER_NUM || (portid) >= MI_DISP_INPUTPORT_NUM) ? NULL : &_stLayerRes[layerid].astPortRes[portid])

#define DISP_CHN_TO_LAYERPORT(line, chn, layerid, portid) \
    do                                                    \
    {                                                     \
        if ((chn) < MI_DISP_SUBLAYER_CHN)                 \
        {                                                 \
            layerid = 0;                                  \
            portid = (chn);                               \
        }                                                 \
        else if ((chn) == MI_DISP_SUBLAYER_CHN)           \
        {                                                 \
            layerid = 1;                                  \
            portid = 0;                                   \
        }                                                 \
        else                                              \
        {                                                 \
            DBG_ERR(line, "chnid:%d is ivalid\n", chn);   \
        }                                                 \
    } while (0)

#define DISP_LAYERPORT_TO_CHN(line, layerid, portid, chn) \
    do                                                    \
    {                                                     \
        if ((layerid) == 0)                               \
        {                                                 \
            chn = (portid);                               \
        }                                                 \
        else if ((layerid) == 1)                          \
        {                                                 \
            chn = MI_DISP_SUBLAYER_CHN;                   \
        }                                                 \
        else                                              \
        {                                                 \
            DBG_ERR(line, "layeid:%d portid:%d is ivalid\n", layerid, portid); \
        }                                                 \
    } while (0)

#define DISP_TIMING_NAME(e) \
    ((e) == E_MI_DISP_OUTPUT_PAL) ? "PAL" : \
    ((e) == E_MI_DISP_OUTPUT_NTSC) ? "NTSC" : \
    ((e) == E_MI_DISP_OUTPUT_960H_PAL) ? "960H_PAL" : \
    ((e) == E_MI_DISP_OUTPUT_960H_NTSC) ? "960H_NTSC" : \
    ((e) == E_MI_DISP_OUTPUT_480i60) ? "480i60" : \
    ((e) == E_MI_DISP_OUTPUT_576i50) ? "576i50" : \
    ((e) == E_MI_DISP_OUTPUT_480P60) ? "480P60" : \
    ((e) == E_MI_DISP_OUTPUT_576P50) ? "576P50" : \
    ((e) == E_MI_DISP_OUTPUT_720P50) ? "720P50" : \
    ((e) == E_MI_DISP_OUTPUT_720P60) ? "720P60" : \
    ((e) == E_MI_DISP_OUTPUT_1080P24) ? "1080P24" : \
    ((e) == E_MI_DISP_OUTPUT_1080P25) ? "1080P25" : \
    ((e) == E_MI_DISP_OUTPUT_1080P30) ? "1080P30" : \
    ((e) == E_MI_DISP_OUTPUT_1080I50) ? "1080I50" : \
    ((e) == E_MI_DISP_OUTPUT_1080I60) ? "1080I60" : \
    ((e) == E_MI_DISP_OUTPUT_1080P50) ? "1080P50" : \
    ((e) == E_MI_DISP_OUTPUT_1080P60) ? "1080P60" : \
    ((e) == E_MI_DISP_OUTPUT_640x480_60) ? "640x480P60" : \
    ((e) == E_MI_DISP_OUTPUT_800x600_60) ? "800x600P60" : \
    ((e) == E_MI_DISP_OUTPUT_1024x768_60) ? "1024x768P60" : \
    ((e) == E_MI_DISP_OUTPUT_1280x1024_60) ? "1280x1024P60" : \
    ((e) == E_MI_DISP_OUTPUT_1366x768_60) ? "1366x768P60" : \
    ((e) == E_MI_DISP_OUTPUT_1440x900_60) ? "1440x900P60" : \
    ((e) == E_MI_DISP_OUTPUT_1280x800_60) ? "1280x800P60" : \
    ((e) == E_MI_DISP_OUTPUT_1680x1050_60) ? "1680x1050P60" : \
    ((e) == E_MI_DISP_OUTPUT_1920x2160_30) ? "1920x2160P30" : \
    ((e) == E_MI_DISP_OUTPUT_1600x1200_60) ? "1600x1200P60" : \
    ((e) == E_MI_DISP_OUTPUT_1920x1200_60) ? "1920x1200P60" : \
    ((e) == E_MI_DISP_OUTPUT_2560x1440_30) ? "2560x1440P30" : \
    ((e) == E_MI_DISP_OUTPUT_2560x1600_60) ? "2560x1600P60" : \
    ((e) == E_MI_DISP_OUTPUT_3840x2160_30) ? "3840x2160P30" : \
    ((e) == E_MI_DISP_OUTPUT_3840x2160_60) ? "3840x2160P60" : \
    "UNKNOWN"

#define DISP_PIXEL_NAME(e) \
    ((e) == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV) ? "yuv422_yuyv" : \
    ((e) == E_MI_SYS_PIXEL_FRAME_ARGB8888) ? "argb888" : \
    ((e) == E_MI_SYS_PIXEL_FRAME_ABGR8888) ? "abgr888" : \
    ((e) == E_MI_SYS_PIXEL_FRAME_RGB565) ? "rgb565" : \
    ((e) == E_MI_SYS_PIXEL_FRAME_ARGB1555) ? "argb1555" : \
    ((e) == E_MI_SYS_PIXEL_FRAME_I2) ? "i2" : \
    ((e) == E_MI_SYS_PIXEL_FRAME_I4) ? "i4" : \
    ((e) == E_MI_SYS_PIXEL_FRAME_I8) ? "i8" : \
    ((e) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422) ? "semiplanar_422" : \
    ((e) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420) ? "semiplanar_420" : \
    ((e) == E_MI_SYS_PIXEL_FRAME_YUV_MST_420) ? "mst_420" : \
    ((e) == E_MI_SYS_PIXEL_FRAME_YC420_MSTTILE1_H264) ? "msttile1_h264" : \
    ((e) == E_MI_SYS_PIXEL_FRAME_YC420_MSTTILE2_H265) ? "msttile2_h265" : \
    ((e) == E_MI_SYS_PIXEL_FRAME_YC420_MSTTILE3_H265) ? "msttile3_h265" : \
    "UNKNOWN"

#define DISP_ROTATE_NAME(e) \
    ((e) == E_MI_DISP_ROTATE_NONE) ? "NONE" : \
    ((e) == E_MI_DISP_ROTATE_90) ? "rotate_90" : \
    ((e) == E_MI_DISP_ROTATE_180) ? "rotate_180" : \
    ((e) == E_MI_DISP_ROTATE_270) ? "rotate_270" : \
    "UNKNOWN"

#define DISP_CONV_PIXEL(e) \
    ((e) == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV) ? E_MHAL_PIXEL_FRAME_YUV422_YUYV : \
    ((e) == E_MI_SYS_PIXEL_FRAME_ARGB8888) ? E_MHAL_PIXEL_FRAME_ARGB8888 : \
    ((e) == E_MI_SYS_PIXEL_FRAME_ABGR8888) ? E_MHAL_PIXEL_FRAME_ABGR8888 : \
    ((e) == E_MI_SYS_PIXEL_FRAME_BGRA8888) ? E_MHAL_PIXEL_FRAME_BGRA8888 : \
    ((e) == E_MI_SYS_PIXEL_FRAME_RGB565) ? E_MHAL_PIXEL_FRAME_RGB565 : \
    ((e) == E_MI_SYS_PIXEL_FRAME_ARGB1555) ? E_MHAL_PIXEL_FRAME_ARGB1555 : \
    ((e) == E_MI_SYS_PIXEL_FRAME_ARGB4444) ? E_MHAL_PIXEL_FRAME_ARGB4444 : \
    ((e) == E_MI_SYS_PIXEL_FRAME_I2) ? E_MHAL_PIXEL_FRAME_I2 : \
    ((e) == E_MI_SYS_PIXEL_FRAME_I4) ? E_MHAL_PIXEL_FRAME_I4 : \
    ((e) == E_MI_SYS_PIXEL_FRAME_I8) ? E_MHAL_PIXEL_FRAME_I8 : \
    ((e) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422) ? E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_422 : \
    ((e) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420) ? E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420 : \
    ((e) == E_MI_SYS_PIXEL_FRAME_YUV_MST_420) ? E_MHAL_PIXEL_FRAME_YUV_MST_420 : \
    ((e) == E_MI_SYS_PIXEL_FRAME_YC420_MSTTILE1_H264) ? E_MHAL_PIXEL_FRAME_YC420_MSTTILE1_H264 : \
    ((e) == E_MI_SYS_PIXEL_FRAME_YC420_MSTTILE2_H265) ? E_MHAL_PIXEL_FRAME_YC420_MSTTILE2_H265 : \
    ((e) == E_MI_SYS_PIXEL_FRAME_YC420_MSTTILE3_H265) ? E_MHAL_PIXEL_FRAME_YC420_MSTTILE3_H265 : \
    E_MHAL_PIXEL_FRAME_YUV422_YUYV

#define DISP_SYNCMODE_NAME(e) \
    ((e) == E_MI_DISP_SYNC_MODE_INVALID) ? "Invalid" : \
    ((e) == E_MI_DISP_SYNC_MODE_CHECK_PTS) ? "CheckPts" : \
    ((e) == E_MI_DISP_SYNC_MODE_FREE_RUN) ? "FreeRun" : \
    "UNKNOWN"

#define DISP_CONV_ROTATE(e) \
    ((e) == E_MI_DISP_ROTATE_NONE) ? E_MHAL_DISP_ROTATE_NONE : \
    ((e) == E_MI_DISP_ROTATE_90) ? E_MHAL_DISP_ROTATE_90 : \
    ((e) == E_MI_DISP_ROTATE_180) ? E_MHAL_DISP_ROTATE_180 : \
    ((e) == E_MI_DISP_ROTATE_270) ? E_MHAL_DISP_ROTATE_270 : \
    E_MHAL_DISP_ROTATE_NUM

#define DISP_PRINT_GREEN(fmt, args...) \
    do                                 \
    {                                  \
        printk("\033[32m");            \
        printk(fmt, ##args);           \
        printk("\033[0m");             \
    } while (0)

#define DISP_TRACE(line, fmt, args...)                                        \
    do                                                                        \
    {                                                                         \
        if (gbDispDebugOn)                                                    \
        {                                                                     \
            printk(KERN_DEBUG "[%s][%d]" fmt, __FUNCTION__, line, ##args);    \
        }                                                                     \
    } while (0)

#define DISP_TIME_US(t) ((MI_U64)(t).nSec * 1000000 + (t).nNanoSec / 1000)

static int thread_priority;
module_param(thread_priority, int, 0644);
MODULE_PARM_DESC(thread_priority, "set disp work thread priority");

static MI_BOOL gbDispDebugOn;

DEFINE_SEMAPHORE(MI_DISP_globalVarSem);
unsigned long chn_release[1];
static MI_DISP_ModRes_t _stModRes;
static MI_DISP_LayerRes_t _stLayerRes[MI_DISP_LAYER_NUM];
static MHAL_DISP_AllocPhyMem_t gstDispHalAlloc;

static MHAL_DISP_DeviceTiming_e _MI_DISP_ConvertMi2MhalTiming(MI_DISP_OutputTiming_e eIntfSync, MI_U32 *pu32VsyncInterval)
{
    MHAL_DISP_DeviceTiming_e eHalDeviceTiming;
    MI_U32 u32HZ = 60;

    switch (eIntfSync)
    {
        case E_MI_DISP_OUTPUT_PAL:
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_PAL;
            u32HZ = 25;
            break;
        case E_MI_DISP_OUTPUT_NTSC:
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_NTSC;
            u32HZ = 30;
            break;
        case E_MI_DISP_OUTPUT_960H_PAL:
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_960H_PAL;
            u32HZ = 25;
            break;
        case E_MI_DISP_OUTPUT_960H_NTSC:
            eHalDeviceTiming = (MHAL_DISP_DeviceTiming_e)E_MI_DISP_OUTPUT_MAX;
            u32HZ = 30;
            break;
        case E_MI_DISP_OUTPUT_480i60:
            eHalDeviceTiming = (MHAL_DISP_DeviceTiming_e)E_MI_DISP_OUTPUT_MAX;
            u32HZ = 60;
            break;
        case E_MI_DISP_OUTPUT_576i50:
            eHalDeviceTiming = (MHAL_DISP_DeviceTiming_e)E_MI_DISP_OUTPUT_MAX;
            u32HZ = 50;
            break;
        case E_MI_DISP_OUTPUT_480P60:
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_480P60;
            u32HZ = 60;
            break;
        case E_MI_DISP_OUTPUT_576P50:
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_576P50;
            u32HZ = 50;
            break;
        case E_MI_DISP_OUTPUT_720P50:
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_720P50;
            u32HZ = 50;
            break;
        case E_MI_DISP_OUTPUT_720P60:
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_720P60;
            u32HZ = 60;
            break;
        case E_MI_DISP_OUTPUT_1080P24:
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_1080P24;
            u32HZ = 24;
            break;
        case E_MI_DISP_OUTPUT_1080P25:
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_1080P25;
            u32HZ = 25;
            break;
        case E_MI_DISP_OUTPUT_1080P30:
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_1080P30;
            u32HZ = 30;
            break;
        case E_MI_DISP_OUTPUT_1080I50:
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_1080I50;
            u32HZ = 50;
            break;
        case E_MI_DISP_OUTPUT_1080P50:
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_1080P50;
            u32HZ = 50;
            break;
        case E_MI_DISP_OUTPUT_1080P60:
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_1080P60;
            u32HZ = 60;
            break;
        case E_MI_DISP_OUTPUT_640x480_60:
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_640x480_60;
            u32HZ = 60;
            break;
        case E_MI_DISP_OUTPUT_800x600_60:
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_800x600_60;
            u32HZ = 60;
            break;
        case E_MI_DISP_OUTPUT_1024x768_60:
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_1024x768_60;
            u32HZ = 60;
            break;
        case E_MI_DISP_OUTPUT_1280x1024_60:
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_1280x1024_60;
            u32HZ = 60;
            break;
        case E_MI_DISP_OUTPUT_1366x768_60:
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_1366x768_60;
            u32HZ = 60;
            break;
        case E_MI_DISP_OUTPUT_1440x900_60:
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_1440x900_60;
            u32HZ = 60;
            break;
        case E_MI_DISP_OUTPUT_1280x800_60:
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_1280x800_60;
            u32HZ = 60;
            break;
        case E_MI_DISP_OUTPUT_1680x1050_60:
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_1680x1050_60;
            u32HZ = 60;
            break;
        case E_MI_DISP_OUTPUT_1920x2160_30:
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_1920x2160_30;
            u32HZ = 30;
            break;
        case E_MI_DISP_OUTPUT_1600x1200_60:
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_1600x1200_60;
            u32HZ = 60;
            break;
        case E_MI_DISP_OUTPUT_1920x1200_60:
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_1920x1200_60;
            u32HZ = 60;
            break;
        case E_MI_DISP_OUTPUT_2560x1440_30:
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_2560x1440_30;
            u32HZ = 30;
            break;
        case E_MI_DISP_OUTPUT_2560x1600_60:
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_2560x1600_60;
            u32HZ = 60;
            break;
        case E_MI_DISP_OUTPUT_3840x2160_30:
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_3840x2160_30;
            u32HZ = 30;
            break;
        case E_MI_DISP_OUTPUT_3840x2160_60:
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_3840x2160_60;
            u32HZ = 60;
            break;
        case E_MI_DISP_OUTPUT_USER:
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_USER;
            u32HZ = 60;
            break;
        default:
            eHalDeviceTiming = E_MHAL_DISP_OUTPUT_MAX;
            u32HZ = 60;
            break;
    }
    *pu32VsyncInterval = 1000000 / u32HZ;
    DBG_INFO(243, "%s %d eDev Timing = %d, IP timing %uHZ \n", __FUNCTION__, 243, eHalDeviceTiming, u32HZ);
    return eHalDeviceTiming;
}

static void _MI_DISP_InitVar(void)
{
    MI_U8 i = 0;
    MI_DISP_DevRes_t *pstDevRes = NULL;

    for (i = 0; i < MI_DISP_DEV_NUM; i++)
    {
        pstDevRes = DISP_GET_DEVRES(i);
        pstDevRes->u32BgColor = 0x800080;
        pstDevRes->stHdmiParam.stCsc.eCscMatrix = E_MI_DISP_CSC_MATRIX_BT601_TO_RGB_PC;
        pstDevRes->stHdmiParam.stCsc.u32Luma = 50;
        pstDevRes->stHdmiParam.stCsc.u32Contrast = 50;
        pstDevRes->stHdmiParam.stCsc.u32Hue = 50;
        pstDevRes->stHdmiParam.stCsc.u32Saturation = 50;
        pstDevRes->stVgaParam.stCsc.eCscMatrix = E_MI_DISP_CSC_MATRIX_BT601_TO_RGB_PC;
        pstDevRes->stVgaParam.stCsc.u32Luma = 50;
        pstDevRes->stVgaParam.stCsc.u32Contrast = 50;
        pstDevRes->stVgaParam.stCsc.u32Hue = 50;
        pstDevRes->stVgaParam.stCsc.u32Saturation = 50;
        pstDevRes->stLcdParam.stCsc.eCscMatrix = E_MI_DISP_CSC_MATRIX_BT601_TO_RGB_PC;
        pstDevRes->stLcdParam.stCsc.u32Luma = 50;
        pstDevRes->stLcdParam.stCsc.u32Contrast = 50;
        pstDevRes->stLcdParam.stCsc.u32Hue = 50;
        pstDevRes->stLcdParam.stCsc.u32Saturation = 50;
    }
}

static MI_S32 _MI_DISP_CheckInvaildIntfType(MI_DISP_Interface_e eIntfType)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (eIntfType >= E_MI_DISP_INTF_MAX)
    {
        s32Ret = E_MI_ERR_FAILED;
    }
    return s32Ret;
}

static MI_BOOL _MI_DISP_GetFrameSize(MI_SYS_BufInfo_t *pstFrameBufInfo, MI_U16 *pu16Width, MI_U16 *pu16Height)
{
    if (pstFrameBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        *pu16Width = pstFrameBufInfo->stFrameData.u16Width;
        *pu16Height = pstFrameBufInfo->stFrameData.u16Height;
    }
    else
    {
        mi_vdec_DispFrame_t *pstVdecToDispFrmInfo = (mi_vdec_DispFrame_t *)pstFrameBufInfo->stMetaData.pVirAddr;

        if (!pstVdecToDispFrmInfo)
        {
            DBG_ERR(308, "Invaild meta data\n");
            return FALSE;
        }
        *pu16Width = pstVdecToDispFrmInfo->stFrmInfo.u16Width;
        *pu16Height = pstVdecToDispFrmInfo->stFrmInfo.u16Height;
    }
    return TRUE;
}

static MI_BOOL _MI_DISP_CheckCropInfo(MI_DISP_VidWinRect_t *pstCropWin, MI_DISP_InputPortAttr_t *pstInputPortAttr)
{
    MI_BOOL bValid = TRUE;

    if (pstCropWin->u16Width > pstInputPortAttr->u16SrcWidth)
    {
        pstCropWin->u16Width = pstInputPortAttr->u16SrcWidth;
    }
    if (pstCropWin->u16Height > pstInputPortAttr->u16SrcHeight)
    {
        pstCropWin->u16Height = pstInputPortAttr->u16SrcHeight;
    }
    if (pstCropWin->u16X > pstInputPortAttr->u16SrcWidth || pstCropWin->u16Y > pstInputPortAttr->u16SrcHeight
        || pstCropWin->u16X + pstCropWin->u16Width > pstInputPortAttr->u16SrcWidth
        || pstCropWin->u16Y + pstCropWin->u16Height > pstInputPortAttr->u16SrcHeight
        || pstCropWin->u16Width == 0 || pstCropWin->u16Height == 0)
    {
        bValid = FALSE;
    }
    return bValid;
}

static void _MI_DISP_ConvertToDriverPanelTypeInfoTrans(const MAPI_PanelType *const pApiPanelType, MHAL_DISP_PanelType_t *pDriverPanelType)
{
    pDriverPanelType->m_pPanelName = pApiPanelType->pPanelName;
    pDriverPanelType->m_bPanelDither = pApiPanelType->bPanelDither;
    pDriverPanelType->m_ePanelLinkType = (MHAL_DISP_ApiPnlLinkType_e)pApiPanelType->ePanelLinkType;
    pDriverPanelType->m_bPanelDualPort = pApiPanelType->bPanelDualPort;
    pDriverPanelType->m_bPanelSwapPort = pApiPanelType->bPanelSwapPort;
    pDriverPanelType->m_bPanelSwapOdd_ML = pApiPanelType->bPanelSwapOdd_ML;
    pDriverPanelType->m_bPanelSwapEven_ML = pApiPanelType->bPanelSwapEven_ML;
    pDriverPanelType->m_bPanelSwapOdd_RB = pApiPanelType->bPanelSwapOdd_RB;
    pDriverPanelType->m_bPanelSwapEven_RB = pApiPanelType->bPanelSwapEven_RB;
    pDriverPanelType->m_bPanelSwapLVDS_POL = pApiPanelType->bPanelSwapLVDS_POL;
    pDriverPanelType->m_bPanelSwapLVDS_CH = pApiPanelType->bPanelSwapLVDS_CH;
    pDriverPanelType->m_bPanelPDP10BIT = pApiPanelType->bPanelPDP10BIT;
    pDriverPanelType->m_bPanelLVDS_TI_MODE = pApiPanelType->bPanelLVDS_TI_MODE;
    pDriverPanelType->m_ucPanelDCLKDelay = pApiPanelType->ucPanelDCLKDelay;
    pDriverPanelType->m_bPanelInvDCLK = pApiPanelType->bPanelInvDCLK;
    pDriverPanelType->m_bPanelInvDE = pApiPanelType->bPanelInvDE;
    pDriverPanelType->m_bPanelInvHSync = pApiPanelType->bPanelInvHSync;
    pDriverPanelType->m_bPanelInvVSync = pApiPanelType->bPanelInvVSync;
    pDriverPanelType->m_ucPanelDCKLCurrent = pApiPanelType->ucPanelDCKLCurrent;
    pDriverPanelType->m_ucPanelDECurrent = pApiPanelType->ucPanelDECurrent;
    pDriverPanelType->m_ucPanelODDDataCurrent = pApiPanelType->ucPanelODDDataCurrent;
    pDriverPanelType->m_ucPanelEvenDataCurrent = pApiPanelType->ucPanelEvenDataCurrent;
    pDriverPanelType->m_wPanelOnTiming1 = pApiPanelType->wPanelOnTiming1;
    pDriverPanelType->m_wPanelOnTiming2 = pApiPanelType->wPanelOnTiming2;
    pDriverPanelType->m_wPanelOffTiming1 = pApiPanelType->wPanelOffTiming1;
    pDriverPanelType->m_wPanelOffTiming2 = pApiPanelType->wPanelOffTiming2;
    pDriverPanelType->m_ucPanelHSyncWidth = pApiPanelType->ucPanelHSyncWidth;
    pDriverPanelType->m_ucPanelHSyncBackPorch = pApiPanelType->ucPanelHSyncBackPorch;
    pDriverPanelType->m_ucPanelVSyncWidth = pApiPanelType->ucPanelVSyncWidth;
    pDriverPanelType->m_ucPanelVBackPorch = pApiPanelType->ucPanelVBackPorch;
    pDriverPanelType->m_wPanelHStart = pApiPanelType->wPanelHStart;
    pDriverPanelType->m_wPanelVStart = pApiPanelType->wPanelVStart;
    pDriverPanelType->m_wPanelWidth = pApiPanelType->wPanelWidth;
    pDriverPanelType->m_wPanelHeight = pApiPanelType->wPanelHeight;
    pDriverPanelType->m_wPanelMaxHTotal = pApiPanelType->wPanelMaxHTotal;
    pDriverPanelType->m_wPanelHTotal = pApiPanelType->wPanelHTotal;
    pDriverPanelType->m_wPanelMinHTotal = pApiPanelType->wPanelMinHTotal;
    pDriverPanelType->m_wPanelMaxVTotal = pApiPanelType->wPanelMaxVTotal;
    pDriverPanelType->m_wPanelVTotal = pApiPanelType->wPanelVTotal;
    pDriverPanelType->m_wPanelMinVTotal = pApiPanelType->wPanelMinVTotal;
    pDriverPanelType->m_dwPanelMaxDCLK = pApiPanelType->dwPanelMaxDCLK;
    pDriverPanelType->m_dwPanelDCLK = pApiPanelType->dwPanelDCLK;
    pDriverPanelType->m_dwPanelMinDCLK = pApiPanelType->dwPanelMinDCLK;
    pDriverPanelType->m_wSpreadSpectrumStep = pApiPanelType->wSpreadSpectrumStep;
    pDriverPanelType->m_wSpreadSpectrumSpan = pApiPanelType->wSpreadSpectrumSpan;
    pDriverPanelType->m_ucDimmingCtl = pApiPanelType->ucDimmingCtl;
    pDriverPanelType->m_ucMaxPWMVal = pApiPanelType->ucMaxPWMVal;
    pDriverPanelType->m_ucMinPWMVal = pApiPanelType->ucMinPWMVal;
    pDriverPanelType->m_bPanelDeinterMode = pApiPanelType->bPanelDeinterMode;
    pDriverPanelType->m_ucPanelAspectRatio = (MHAL_DISP_PnlAspectRatio_e)pApiPanelType->ucPanelAspectRatio;
    pDriverPanelType->m_u16LVDSTxSwapValue = pApiPanelType->u16LVDSTxSwapValue;
    pDriverPanelType->m_ucTiBitMode = (MHAL_DISP_ApiPnlTiBitMode_e)pApiPanelType->ucTiBitMode;
    pDriverPanelType->m_ucOutputFormatBitMode = (MHAL_DISP_ApiPnlOutPutFormatBitMode_e)pApiPanelType->ucOutputFormatBitMode;
    pDriverPanelType->m_bPanelSwapOdd_RG = pApiPanelType->bPanelSwapOdd_RG;
    pDriverPanelType->m_bPanelSwapEven_RG = pApiPanelType->bPanelSwapEven_RG;
    pDriverPanelType->m_bPanelSwapOdd_GB = pApiPanelType->bPanelSwapOdd_GB;
    pDriverPanelType->m_bPanelSwapEven_GB = pApiPanelType->bPanelSwapEven_GB;
    pDriverPanelType->m_bPanelDoubleClk = pApiPanelType->bPanelDoubleClk;
    pDriverPanelType->m_dwPanelMaxSET = pApiPanelType->dwPanelMaxSET;
    pDriverPanelType->m_dwPanelMinSET = pApiPanelType->dwPanelMinSET;
    pDriverPanelType->m_ucOutTimingMode = (MHAL_DISP_ApiPnlOutTimingMode_e)pApiPanelType->ucOutTimingMode;
    pDriverPanelType->m_bPanelNoiseDith = pApiPanelType->bPanelNoiseDith;
}

static PanelInfo_t *_MI_DISP_GetPanelInfo(MI_BOOL bHdmiTx, EN_DISPLAYTIMING_RES_TYPE eTiming, MI_BOOL bActive)
{
    PanelInfo_t *pstPanelInfo = NULL;

    pstPanelInfo = MI_SYSCFG_GetPanelInfo(eTiming, bHdmiTx);
    return pstPanelInfo;
}

static void _MI_DISP_GetPanelAttr(MHAL_DISP_DeviceTiming_e eOutputTiming, MHAL_DISP_PanelConfig_t *pstPanelCfg)
{
    EN_DISPLAYTIMING_RES_TYPE eRes = DISPLAYTIMING_MIN;
    MHAL_DISP_PanelConfig_t stPanelConfig;
    PanelInfo_t *pstPanelInfo = NULL;

    memset(&stPanelConfig, 0, sizeof(MHAL_DISP_PanelConfig_t));
    stPanelConfig.eTiming = eOutputTiming;
    switch (eOutputTiming)
    {
        case E_MHAL_DISP_OUTPUT_PAL:
            eRes = DISPLAYTIMING_DACOUT_576I;
            stPanelConfig.u32OutputDev = DISP_HAL_INTF_CVBS;
            break;
        case E_MHAL_DISP_OUTPUT_NTSC:
            eRes = DISPLAYTIMING_DACOUT_480I;
            stPanelConfig.u32OutputDev = DISP_HAL_INTF_CVBS;
            break;
        case E_MHAL_DISP_OUTPUT_1080P24:
            eRes = DISPLAYTIMING_DACOUT_1080P_24;
            stPanelConfig.u32OutputDev = DISP_HAL_INTF_HDMI;
            break;
        case E_MHAL_DISP_OUTPUT_1080P25:
            eRes = DISPLAYTIMING_DACOUT_1080P_25;
            stPanelConfig.u32OutputDev = DISP_HAL_INTF_HDMI;
            break;
        case E_MHAL_DISP_OUTPUT_1080P30:
            eRes = DISPLAYTIMING_DACOUT_1080P_30;
            stPanelConfig.u32OutputDev = DISP_HAL_INTF_HDMI;
            break;
        case E_MHAL_DISP_OUTPUT_720P50:
            eRes = DISPLAYTIMING_DACOUT_720P_50;
            stPanelConfig.u32OutputDev = DISP_HAL_INTF_HDMI;
            break;
        case E_MHAL_DISP_OUTPUT_720P60:
            eRes = DISPLAYTIMING_DACOUT_720P_60;
            stPanelConfig.u32OutputDev = DISP_HAL_INTF_HDMI;
            break;
        case E_MHAL_DISP_OUTPUT_1080I50:
            eRes = DISPLAYTIMING_DACOUT_1080I_50;
            stPanelConfig.u32OutputDev = DISP_HAL_INTF_HDMI;
            break;
        case E_MHAL_DISP_OUTPUT_1080I60:
            eRes = DISPLAYTIMING_DACOUT_1080I_60;
            stPanelConfig.u32OutputDev = DISP_HAL_INTF_HDMI;
            break;
        case E_MHAL_DISP_OUTPUT_1080P50:
            eRes = DISPLAYTIMING_DACOUT_1080P_50;
            stPanelConfig.u32OutputDev = DISP_HAL_INTF_HDMI;
            break;
        case E_MHAL_DISP_OUTPUT_1080P60:
            eRes = DISPLAYTIMING_DACOUT_1080P_60;
            stPanelConfig.u32OutputDev = DISP_HAL_INTF_HDMI;
            break;
        case E_MHAL_DISP_OUTPUT_576P50:
            eRes = DISPLAYTIMING_DACOUT_576P;
            stPanelConfig.u32OutputDev = DISP_HAL_INTF_HDMI;
            break;
        case E_MHAL_DISP_OUTPUT_480P60:
            eRes = DISPLAYTIMING_DACOUT_480P;
            stPanelConfig.u32OutputDev = DISP_HAL_INTF_HDMI;
            break;
        case E_MHAL_DISP_OUTPUT_640x480_60:
            eRes = DISPLAYTIMING_VGAOUT_640x480P_60;
            stPanelConfig.u32OutputDev = DISP_HAL_INTF_VGA;
            break;
        case E_MHAL_DISP_OUTPUT_800x600_60:
            eRes = DISPLAYTIMING_MAX_NUM;
            stPanelConfig.u32OutputDev = DISP_HAL_INTF_VGA;
            break;
        case E_MHAL_DISP_OUTPUT_1024x768_60:
            eRes = DISPLAYTIMING_VGAOUT_1024x768P_60;
            stPanelConfig.u32OutputDev = DISP_HAL_INTF_VGA;
            break;
        case E_MHAL_DISP_OUTPUT_1280x1024_60:
            eRes = DISPLAYTIMING_VGAOUT_1280x1024P_60;
            stPanelConfig.u32OutputDev = DISP_HAL_INTF_VGA;
            break;
        case E_MHAL_DISP_OUTPUT_1366x768_60:
            eRes = DISPLAYTIMING_VGAOUT_1366x768P_60;
            stPanelConfig.u32OutputDev = DISP_HAL_INTF_VGA;
            break;
        case E_MHAL_DISP_OUTPUT_1440x900_60:
            eRes = DISPLAYTIMING_VGAOUT_1440x900P_60;
            stPanelConfig.u32OutputDev = DISP_HAL_INTF_VGA;
            break;
        case E_MHAL_DISP_OUTPUT_1280x800_60:
            eRes = DISPLAYTIMING_VGAOUT_1280x800P_60;
            stPanelConfig.u32OutputDev = DISP_HAL_INTF_VGA;
            break;
        case E_MHAL_DISP_OUTPUT_1680x1050_60:
            eRes = DISPLAYTIMING_VGAOUT_1680x1050P_60;
            stPanelConfig.u32OutputDev = DISP_HAL_INTF_VGA;
            break;
        case E_MHAL_DISP_OUTPUT_1920x2160_30:
            eRes = DISPLAYTIMING_MAX_NUM;
            stPanelConfig.u32OutputDev = DISP_HAL_INTF_VGA;
            break;
        case E_MHAL_DISP_OUTPUT_1600x1200_60:
            eRes = DISPLAYTIMING_VGAOUT_1600x1200P_60;
            stPanelConfig.u32OutputDev = DISP_HAL_INTF_VGA;
            break;
        case E_MHAL_DISP_OUTPUT_1920x1200_60:
            eRes = DISPLAYTIMING_MAX_NUM;
            stPanelConfig.u32OutputDev = DISP_HAL_INTF_VGA;
            break;
        case E_MHAL_DISP_OUTPUT_2560x1440_30:
            eRes = DISPLAYTIMING_DACOUT_2K2KP_30;
            stPanelConfig.u32OutputDev = DISP_HAL_INTF_VGA;
            break;
        case E_MHAL_DISP_OUTPUT_2560x1600_60:
            eRes = DISPLAYTIMING_DACOUT_2K2KP_60;
            stPanelConfig.u32OutputDev = DISP_HAL_INTF_VGA;
            break;
        case E_MHAL_DISP_OUTPUT_3840x2160_30:
            eRes = DISPLAYTIMING_DACOUT_4K2KP_30;
            stPanelConfig.u32OutputDev = DISP_HAL_INTF_HDMI;
            break;
        case E_MHAL_DISP_OUTPUT_3840x2160_60:
            eRes = DISPLAYTIMING_DACOUT_4K2KP_60;
            stPanelConfig.u32OutputDev = DISP_HAL_INTF_HDMI;
            break;
        default:
            eRes = DISPLAYTIMING_MAX_NUM;
            break;
    }
    if (stPanelConfig.u32OutputDev == DISP_HAL_INTF_HDMI)
    {
        pstPanelInfo = _MI_DISP_GetPanelInfo(TRUE, eRes, TRUE);
    }
    else if (stPanelConfig.u32OutputDev == DISP_HAL_INTF_CVBS)
    {
        pstPanelInfo = _MI_DISP_GetPanelInfo(TRUE, eRes, TRUE);
    }
    else if (stPanelConfig.u32OutputDev == DISP_HAL_INTF_VGA)
    {
        pstPanelInfo = _MI_DISP_GetPanelInfo(TRUE, eRes, TRUE);
    }
    if (pstPanelInfo)
    {
        _MI_DISP_ConvertToDriverPanelTypeInfoTrans(&pstPanelInfo->PanelAttr, &stPanelConfig.stPanelAttr);
        stPanelConfig.bValid = TRUE;
    }
    memcpy(pstPanelCfg, &stPanelConfig, sizeof(MHAL_DISP_PanelConfig_t));
}

static MI_S32 _MI_DISP_ConfigInit(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MHAL_DISP_PanelConfig_t *pastPanelAttr = NULL;
    MHAL_DISP_PanelConfig_t *pastPanelAttr1 = NULL;
    PanelInfo_t stPanelInfo;
    MHAL_DISP_DeviceTiming_e eOutputTiming;
    const MI_SYSCFG_MmapInfo_t *pstMmapInfo = NULL;
    MHAL_DISP_MmapType_e eMmType;
    MHAL_DISP_MmapInfo_t stMhalMmapInfo;

    memset(&stMhalMmapInfo, 0, sizeof(MHAL_DISP_MmapInfo_t));
    memset(&stPanelInfo, 0, sizeof(PanelInfo_t));
    pastPanelAttr = kmalloc(sizeof(MHAL_DISP_PanelConfig_t) * E_MHAL_DISP_OUTPUT_MAX, GFP_KERNEL);
    memset(pastPanelAttr, 0, sizeof(MHAL_DISP_PanelConfig_t) * E_MHAL_DISP_OUTPUT_MAX);
    MI_SYS_BUG_ON(636, pastPanelAttr == NULL);
    for (eOutputTiming = 0; eOutputTiming < E_MHAL_DISP_OUTPUT_MAX; eOutputTiming++)
    {
        pastPanelAttr1 = &pastPanelAttr[eOutputTiming];
        _MI_DISP_GetPanelAttr(eOutputTiming, pastPanelAttr1);
        DBG_INFO(643, "[%s %d] eTiming = %d, bValid = %d \n", __FUNCTION__, 643, eOutputTiming, pastPanelAttr1->bValid == TRUE);
    }
    if (!MHAL_DISP_InitPanelConfig(pastPanelAttr, E_MHAL_DISP_OUTPUT_MAX))
    {
        DBG_ERR(648, "MHAL_DISP_InitPanelConfig Fail \n");
    }
    MI_SYSCFG_GetMmapInfo("E_MMAP_ID_XC_MAIN_FB", &pstMmapInfo);
    if (pstMmapInfo)
    {
        DBG_INFO(655, "Main buffer Addr =  0x%x \n", pstMmapInfo->u32Addr);
        DBG_INFO(656, "Main buffer size =  0x%x \n", pstMmapInfo->u32Size);
        DBG_INFO(657, "Main buffer u32Align =  0x%x \n", pstMmapInfo->u32Align);
        DBG_INFO(658, "Main buffer u8MiuNo =  0x%x \n", pstMmapInfo->u8MiuNo);
        eMmType = E_MHAL_DISP_MMAP_XC_MAIN;
        stMhalMmapInfo.u32Addr = pstMmapInfo->u32Addr;
        stMhalMmapInfo.u32Align = pstMmapInfo->u32Align;
        stMhalMmapInfo.u32MemoryType = pstMmapInfo->u32MemoryType;
        stMhalMmapInfo.u32Size = pstMmapInfo->u32Size;
        stMhalMmapInfo.u8CMAHid = pstMmapInfo->u8CMAHid;
        stMhalMmapInfo.u8Gid = pstMmapInfo->u8Gid;
        stMhalMmapInfo.u8Layer = pstMmapInfo->u8Layer;
        stMhalMmapInfo.u8MiuNo = pstMmapInfo->u8MiuNo;
        MHAL_DISP_InitMmapConfig(eMmType, &stMhalMmapInfo);
    }
    else
    {
        DBG_INFO(672, "Get XC Main buffer Fail \n");
    }
    pstMmapInfo = NULL;
    memset(&stMhalMmapInfo, 0, sizeof(MHAL_DISP_MmapInfo_t));
    MI_SYSCFG_GetMmapInfo("E_MMAP_ID_XC_MLOAD", &pstMmapInfo);
    if (pstMmapInfo)
    {
        DBG_INFO(681, "Main buffer Addr =  0x%x \n", pstMmapInfo->u32Addr);
        DBG_INFO(682, "Main buffer size =  0x%x \n", pstMmapInfo->u32Size);
        DBG_INFO(683, "Main buffer u32Align =  0x%x \n", pstMmapInfo->u32Align);
        DBG_INFO(684, "Main buffer u8MiuNo =  0x%x \n", pstMmapInfo->u8MiuNo);
        eMmType = E_MHAL_DISP_MMAP_XC_MENULOAD;
        stMhalMmapInfo.u32Addr = pstMmapInfo->u32Addr;
        stMhalMmapInfo.u32Align = pstMmapInfo->u32Align;
        stMhalMmapInfo.u32MemoryType = pstMmapInfo->u32MemoryType;
        stMhalMmapInfo.u32Size = pstMmapInfo->u32Size;
        stMhalMmapInfo.u8CMAHid = pstMmapInfo->u8CMAHid;
        stMhalMmapInfo.u8Gid = pstMmapInfo->u8Gid;
        stMhalMmapInfo.u8Layer = pstMmapInfo->u8Layer;
        stMhalMmapInfo.u8MiuNo = pstMmapInfo->u8MiuNo;
        MHAL_DISP_InitMmapConfig(eMmType, &stMhalMmapInfo);
    }
    else
    {
        DBG_INFO(698, "Get XC Menuload buffer Fail \n");
    }
    kfree(pastPanelAttr);
    return s32Ret;
}

static void _MI_DISP_WaitDoubleBufFired(MI_DISP_DEV DispDev)
{
    MI_U8 u8WaitVsyncCnt = 2;
    MI_U32 u32MonitorTime = 0;
    MI_DISP_DevRes_t *pstDevRes = NULL;
    MHAL_DISP_TimeZone_t stHalTimeZone;

    if (DispDev < 0 || DispDev >= MI_DISP_DEV_NUM)
    {
        DBG_ERR(717, "disp devid invalid\n");
        return;
    }
    pstDevRes = DISP_GET_DEVRES(DispDev);
    for (; u8WaitVsyncCnt > 0; u8WaitVsyncCnt--)
    {
        u32MonitorTime = jiffies;
        MHAL_DISP_DeviceGetTimeZone(pstDevRes->pstDevObj, &stHalTimeZone);
        while (stHalTimeZone.enType != E_MHAL_DISP_TIMEZONE_FRONTPORCH && jiffies - u32MonitorTime < SSTAR_CONFIG_HZ)
        {
            MHAL_DISP_DeviceGetTimeZone(pstDevRes->pstDevObj, &stHalTimeZone);
        }
        if (jiffies - u32MonitorTime >= SSTAR_CONFIG_HZ)
        {
            DBG_WRN(727, "wait disp timezone vfp timeout, current status:%d\n", stHalTimeZone.enType);
            continue;
        }
        u32MonitorTime = jiffies;
        MHAL_DISP_DeviceGetTimeZone(pstDevRes->pstDevObj, &stHalTimeZone);
        while (stHalTimeZone.enType != E_MHAL_DISP_TIMEZONE_BACKPORCH && jiffies - u32MonitorTime < SSTAR_CONFIG_HZ)
        {
            MHAL_DISP_DeviceGetTimeZone(pstDevRes->pstDevObj, &stHalTimeZone);
        }
        if (jiffies - u32MonitorTime >= SSTAR_CONFIG_HZ)
        {
            DBG_WRN(737, "wait disp timezone vbp timeout, current status:%d\n", stHalTimeZone.enType);
        }
    }
}

static MI_S32 _MI_DISP_EnableInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DEV DispDev = 0;
    MI_U32 u32ChnId = 0;
    MI_DISP_DevRes_t *pstDevRes = NULL;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DBG_INFO(750, "DispLayer = %d,  LayerInputPort = %d. \n", DispLayer, LayerInputPort);
    DISP_CHECK_LAYERID(751, DispLayer);
    DISP_CHECK_PORTID(752, LayerInputPort);
    pstLayerRes = DISP_GET_LAYERRES(DispLayer);
    DispDev = pstLayerRes->u8BindedDevID;
    pstDevRes = DISP_GET_DEVRES(DispDev);
    pstPortRes = DISP_GET_PORTRES(DispLayer, LayerInputPort);
    DISP_LAYERPORT_TO_CHN(758, DispLayer, LayerInputPort, u32ChnId);
    if (mi_sys_EnableChannel(pstDevRes->hDevSysHandle, u32ChnId) != MI_SUCCESS)
    {
        DBG_ERR(761, "mi_sys_EnableChannel Fail!!!\n");
        return s32Ret;
    }
    if (mi_sys_EnableInputPort(pstDevRes->hDevSysHandle, u32ChnId, 0, 0) != MI_SUCCESS)
    {
        DBG_ERR(766, "mi_sys_EnableInputPort Fail!!!\n");
        return s32Ret;
    }
    pstPortRes->bEnable = TRUE;
    s32Ret = MI_SUCCESS;
    return s32Ret;
}

static MI_S32 _MI_DISP_DisableInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DEV DispDev = 0;
    MI_U32 u32ChnId = 0;
    MI_DISP_DevRes_t *pstDevRes = NULL;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DBG_INFO(785, "DispLayer = %d,  LayerInputPort = %d. \n", DispLayer, LayerInputPort);
    DISP_CHECK_LAYERID(786, DispLayer);
    DISP_CHECK_PORTID(787, LayerInputPort);
    pstLayerRes = DISP_GET_LAYERRES(DispLayer);
    DispDev = pstLayerRes->u8BindedDevID;
    pstDevRes = DISP_GET_DEVRES(DispDev);
    pstPortRes = DISP_GET_PORTRES(DispLayer, LayerInputPort);
    DISP_LAYERPORT_TO_CHN(793, DispLayer, LayerInputPort, u32ChnId);
    mi_sys_DisableInputPort(pstDevRes->hDevSysHandle, u32ChnId, 0, 0);
    mi_sys_DisableChannel(pstDevRes->hDevSysHandle, u32ChnId);
    if (!MHAL_DISP_InputPortEnable(pstPortRes->apInputObjs, FALSE))
    {
        DBG_ERR(799, "MHAL_DISP_InputPortEnable Fail!!!\n");
        return s32Ret;
    }
    memset(&pstPortRes->stCropWin, 0, sizeof(MI_DISP_VidWinRect_t));
    pstPortRes->bCrop = FALSE;
    pstPortRes->bEnable = FALSE;
    pstPortRes->bClrAllBuff = TRUE;
    pstPortRes->u32DarkISRNum = pstDevRes->u32ISRNum;
    s32Ret = MI_SUCCESS;
    return s32Ret;
}

static MI_S32 _MI_DISP_ConvertTimingToSize(MI_DISP_OutputTiming_e eOutputTiming, MI_DISP_SyncInfo_t *pstSyncInfo, MI_U16 *pu16Width, MI_U16 *pu16Height)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U16 u16Width = 0;
    MI_U16 u16Height = 0;

    DBG_INFO(820, "\n %s :%d cys eOutputTiming = %u, * pu16Width = %u,  * pu16Height = %u\n", __FUNCTION__, 820, eOutputTiming, *pu16Width, *pu16Height);
    switch (eOutputTiming)
    {
        case E_MI_DISP_OUTPUT_PAL:
            u16Width = 720;
            u16Height = 576;
            break;
        case E_MI_DISP_OUTPUT_NTSC:
            u16Width = 720;
            u16Height = 480;
            break;
        case E_MI_DISP_OUTPUT_960H_PAL:
            u16Width = 960;
            u16Height = 576;
            break;
        case E_MI_DISP_OUTPUT_960H_NTSC:
            u16Width = 960;
            u16Height = 480;
            break;
        case E_MI_DISP_OUTPUT_480i60:
        case E_MI_DISP_OUTPUT_480P60:
            u16Width = 720;
            u16Height = 480;
            break;
        case E_MI_DISP_OUTPUT_576i50:
        case E_MI_DISP_OUTPUT_576P50:
            u16Width = 720;
            u16Height = 576;
            break;
        case E_MI_DISP_OUTPUT_720P50:
        case E_MI_DISP_OUTPUT_720P60:
            u16Width = 1280;
            u16Height = 720;
            break;
        case E_MI_DISP_OUTPUT_1080P24:
        case E_MI_DISP_OUTPUT_1080P25:
        case E_MI_DISP_OUTPUT_1080P30:
        case E_MI_DISP_OUTPUT_1080I50:
        case E_MI_DISP_OUTPUT_1080I60:
        case E_MI_DISP_OUTPUT_1080P50:
        case E_MI_DISP_OUTPUT_1080P60:
            u16Width = 1920;
            u16Height = 1080;
            break;
        case E_MI_DISP_OUTPUT_640x480_60:
            u16Width = 640;
            u16Height = 480;
            break;
        case E_MI_DISP_OUTPUT_800x600_60:
            u16Width = 800;
            u16Height = 600;
            break;
        case E_MI_DISP_OUTPUT_1024x768_60:
            u16Width = 1024;
            u16Height = 768;
            break;
        case E_MI_DISP_OUTPUT_1280x1024_60:
            u16Width = 1280;
            u16Height = 1024;
            break;
        case E_MI_DISP_OUTPUT_1366x768_60:
            u16Width = 1366;
            u16Height = 768;
            break;
        case E_MI_DISP_OUTPUT_1440x900_60:
            u16Width = 1440;
            u16Height = 900;
            break;
        case E_MI_DISP_OUTPUT_1280x800_60:
            u16Width = 1280;
            u16Height = 800;
            break;
        case E_MI_DISP_OUTPUT_1680x1050_60:
            u16Width = 1680;
            u16Height = 1050;
            break;
        case E_MI_DISP_OUTPUT_1920x2160_30:
            u16Width = 1920;
            u16Height = 2160;
            break;
        case E_MI_DISP_OUTPUT_1600x1200_60:
            u16Width = 1600;
            u16Height = 1200;
            break;
        case E_MI_DISP_OUTPUT_1920x1200_60:
            u16Width = 1920;
            u16Height = 1200;
            break;
        case E_MI_DISP_OUTPUT_2560x1440_30:
            u16Width = 2560;
            u16Height = 1440;
            break;
        case E_MI_DISP_OUTPUT_2560x1600_60:
            u16Width = 2560;
            u16Height = 1600;
            break;
        case E_MI_DISP_OUTPUT_3840x2160_30:
        case E_MI_DISP_OUTPUT_3840x2160_60:
            u16Width = 3840;
            u16Height = 2160;
            break;
        case E_MI_DISP_OUTPUT_USER:
            u16Width = pstSyncInfo->u16Hact;
            u16Height = pstSyncInfo->u16Vact;
            break;
        default:
            u16Width = 0;
            u16Height = 0;
            break;
    }
    *pu16Width = u16Width;
    *pu16Height = u16Height;
    DBG_INFO(933, "\n %s :%d cys eOutputTiming = %u, * pu16Width = %u,  * pu16Height = %u\n", __FUNCTION__, 933, eOutputTiming, *pu16Width, *pu16Height);
    return s32Ret;
}

static MS_S32 _MI_DISP_IMPL_MiSysAlloc(MS_U8 *pu8Name, MS_U32 u32Size, unsigned long long *phyAddr)
{
    MI_SYS_BUG_ON(1075, NULL == phyAddr);
    if (!pu8Name)
    {
        return mi_sys_MMA_Alloc(NULL, "disp-mhal", u32Size, phyAddr);
    }
    return mi_sys_MMA_Alloc(NULL, pu8Name, u32Size, phyAddr);
}

static MS_S32 _MI_DISP_IMPL_MiSysFree(unsigned long long phyAddr)
{
    return mi_sys_MMA_Free(phyAddr);
}

static mi_sys_TaskPrepareRes_e _MI_DISP_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    pstBufConfig->bNeedAllocOutputBuf[0] = FALSE;
    return E_MI_SYS_TASK_PREPARE_SUCCESS;
}

static MI_BOOL _MI_DISP_TransFrameInfoToHal(MI_SYS_BufInfo_t *pstSysBuffInfo, MHAL_DISP_VideoFrameData_t *pstHalFrameData)
{
    memset(pstHalFrameData, 0, sizeof(MHAL_DISP_VideoFrameData_t));
    if (pstSysBuffInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        pstHalFrameData->ePixelFormat = (MHalPixelFormat_e)pstSysBuffInfo->stFrameData.ePixelFormat;
        pstHalFrameData->eCompressMode = (MHAL_DISP_PixelCompressMode_e)pstSysBuffInfo->stFrameData.eCompressMode;
        pstHalFrameData->eTileMode = (MHAL_DISP_TileMode_e)pstSysBuffInfo->stFrameData.eTileMode;
        pstHalFrameData->aPhyAddr[0] = pstSysBuffInfo->stFrameData.phyAddr[0];
        pstHalFrameData->aPhyAddr[1] = pstSysBuffInfo->stFrameData.phyAddr[1];
        pstHalFrameData->aPhyAddr[2] = pstSysBuffInfo->stFrameData.phyAddr[2];
        pstHalFrameData->au32Stride[0] = pstSysBuffInfo->stFrameData.u32Stride[0];
        pstHalFrameData->au32Stride[1] = pstSysBuffInfo->stFrameData.u32Stride[1];
        pstHalFrameData->au32Stride[2] = pstSysBuffInfo->stFrameData.u32Stride[2];
    }
    else if (pstSysBuffInfo->eBufType == E_MI_SYS_BUFDATA_META)
    {
        mi_vdec_DispFrame_t *pstVdecToDispFrmInfo = (mi_vdec_DispFrame_t *)pstSysBuffInfo->stMetaData.pVirAddr;

        if (pstVdecToDispFrmInfo)
        {
            pstHalFrameData->ePixelFormat = (MHalPixelFormat_e)pstVdecToDispFrmInfo->ePixelFmt;
            pstHalFrameData->aPhyAddr[0] = pstVdecToDispFrmInfo->stFrmInfo.phyLumaAddr;
            pstHalFrameData->aPhyAddr[1] = pstVdecToDispFrmInfo->stFrmInfo.phyChromaAddr;
            pstHalFrameData->au32Stride[0] = pstVdecToDispFrmInfo->stFrmInfo.u16Stride;
            pstHalFrameData->au32Stride[1] = pstVdecToDispFrmInfo->stFrmInfo.u16Stride;
        }
        else
        {
            DBG_ERR(1175, "Invaild meta data\n");
            return FALSE;
        }
    }
    return TRUE;
}

static MI_BOOL _MI_DISP_TransCropInfoToHal(MI_DISP_PortRes_t *pstPortRes, MI_SYS_BufInfo_t *pstSysBuffInfo, MHAL_DISP_VidWinRect_t *pstHalVidWinRect)
{
    MI_U16 u16ContentCrop_x = 0;
    MI_U16 u16ContentCrop_y = 0;
    MI_U16 u16ContentCrop_w = 0;
    MI_U16 u16ContentCrop_h = 0;
    MI_U16 u16FrameWidth = 0;
    MI_U16 u16FrameHeight = 0;

    memset(pstHalVidWinRect, 0, sizeof(MHAL_DISP_VidWinRect_t));
    if (pstSysBuffInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        u16ContentCrop_x = pstSysBuffInfo->stFrameData.stContentCropWindow.u16X;
        u16ContentCrop_y = pstSysBuffInfo->stFrameData.stContentCropWindow.u16Y;
        u16ContentCrop_w = pstSysBuffInfo->stFrameData.stContentCropWindow.u16Width;
        u16ContentCrop_h = pstSysBuffInfo->stFrameData.stContentCropWindow.u16Height;
        u16FrameWidth = pstSysBuffInfo->stFrameData.u16Width;
        u16FrameHeight = pstSysBuffInfo->stFrameData.u16Height;
    }
    else if (pstSysBuffInfo->eBufType == E_MI_SYS_BUFDATA_META)
    {
        mi_vdec_DispFrame_t *pstVdecToDispFrmInfo = (mi_vdec_DispFrame_t *)pstSysBuffInfo->stMetaData.pVirAddr;

        if (pstVdecToDispFrmInfo)
        {
            u16ContentCrop_x = 0;
            u16ContentCrop_y = 0;
            u16ContentCrop_w = pstVdecToDispFrmInfo->stDispInfo.u16CropRight - pstVdecToDispFrmInfo->stDispInfo.u16CropLeft;
            u16ContentCrop_h = pstVdecToDispFrmInfo->stDispInfo.u16CropBottom - pstVdecToDispFrmInfo->stDispInfo.u16CropTop;
            u16FrameWidth = pstVdecToDispFrmInfo->stFrmInfo.u16Width;
            u16FrameHeight = pstVdecToDispFrmInfo->stFrmInfo.u16Height;
        }
        else
        {
            DBG_ERR(1219, "Invaild meta data\n");
            return FALSE;
        }
    }
    if (u16ContentCrop_w == 0 || u16ContentCrop_h == 0
        || u16ContentCrop_x + u16ContentCrop_w > u16FrameWidth
        || u16ContentCrop_y + u16ContentCrop_h > u16FrameHeight)
    {
        u16ContentCrop_x = 0;
        u16ContentCrop_y = 0;
        u16ContentCrop_w = u16FrameWidth;
        u16ContentCrop_h = u16FrameHeight;
    }
    if (pstPortRes->bCrop || u16ContentCrop_w != u16FrameWidth || u16ContentCrop_h != u16FrameHeight)
    {
        MI_U16 u16Start_x = DISP_ALIGN2_UP(u16ContentCrop_x);
        MI_U16 u16Start_y = DISP_ALIGN2_UP(u16ContentCrop_y);
        MI_U16 u16End_x = DISP_ALIGN2_DOWN(u16Start_x + u16ContentCrop_w);
        MI_U16 u16End_y = DISP_ALIGN2_DOWN(u16Start_y + u16ContentCrop_h);

        pstHalVidWinRect->u16X = u16Start_x;
        pstHalVidWinRect->u16Y = u16Start_y;
        pstHalVidWinRect->u16Width = u16End_x - u16Start_x;
        pstHalVidWinRect->u16Height = u16End_y - u16Start_y;
        if (pstPortRes->bCrop)
        {
            pstHalVidWinRect->u16X = DISP_ALIGN2_UP(DISP_MAX(u16Start_x, pstPortRes->stCropWin.u16X));
            pstHalVidWinRect->u16Y = DISP_ALIGN2_UP(DISP_MAX(u16Start_y, pstPortRes->stCropWin.u16Y));
            pstHalVidWinRect->u16Width = (DISP_MIN(u16End_x, pstPortRes->stCropWin.u16X + pstPortRes->stCropWin.u16Width) - pstHalVidWinRect->u16X) / 2 * 2;
            pstHalVidWinRect->u16Height = (DISP_MIN(u16End_y, pstPortRes->stCropWin.u16Y + pstPortRes->stCropWin.u16Height) - pstHalVidWinRect->u16Y) / 2 * 2;
            /* The picture is smaller than the port was told and ends before the window. */
            if ((MI_S16)pstHalVidWinRect->u16Width <= 0 || (MI_S16)pstHalVidWinRect->u16Height <= 0)
            {
                pstHalVidWinRect->u16X = u16Start_x;
                pstHalVidWinRect->u16Y = u16Start_y;
                pstHalVidWinRect->u16Width = u16End_x - u16Start_x;
                pstHalVidWinRect->u16Height = u16End_y - u16Start_y;
            }
        }
    }
    else
    {
        pstHalVidWinRect->u16X = 0;
        pstHalVidWinRect->u16Y = 0;
        pstHalVidWinRect->u16Width = u16ContentCrop_w;
        pstHalVidWinRect->u16Height = u16ContentCrop_h;
    }
    return TRUE;
}

static void _MI_DISP_DebugFrame(MI_SYS_BufInfo_t *pstSysBuffInfo, MI_U8 LayerID, MI_U8 InPortID)
{
    MI_DISP_PortRes_t *pstPortRes = DISP_GET_PORTRES(LayerID, InPortID);

    if (pstSysBuffInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        pstPortRes->stDispCheckBuffInfo.u32RecvBufWidth = pstSysBuffInfo->stFrameData.u16Width;
        pstPortRes->stDispCheckBuffInfo.u32RecvBufHeight = pstSysBuffInfo->stFrameData.u16Height;
        pstPortRes->stDispCheckBuffInfo.u32ContentWidth = pstSysBuffInfo->stFrameData.stContentCropWindow.u16Width;
        pstPortRes->stDispCheckBuffInfo.u32ContentHeight = pstSysBuffInfo->stFrameData.stContentCropWindow.u16Height;
        pstPortRes->stDispCheckBuffInfo.u32RecvBufStride = pstSysBuffInfo->stFrameData.u32Stride[0];
        pstPortRes->stDispCheckBuffInfo.ePixFormat = pstSysBuffInfo->stFrameData.ePixelFormat;
    }
    else if (pstSysBuffInfo->eBufType == E_MI_SYS_BUFDATA_META)
    {
        mi_vdec_DispFrame_t *pstVdecToDispFrmInfo = (mi_vdec_DispFrame_t *)pstSysBuffInfo->stMetaData.pVirAddr;

        if (pstVdecToDispFrmInfo)
        {
            pstPortRes->stDispCheckBuffInfo.u32RecvBufWidth = pstVdecToDispFrmInfo->stFrmInfo.u16Width;
            pstPortRes->stDispCheckBuffInfo.u32RecvBufHeight = pstVdecToDispFrmInfo->stFrmInfo.u16Height;
            pstPortRes->stDispCheckBuffInfo.u32ContentWidth = pstVdecToDispFrmInfo->stDispInfo.u16CropRight - pstVdecToDispFrmInfo->stDispInfo.u16CropLeft;
            pstPortRes->stDispCheckBuffInfo.u32ContentHeight = pstVdecToDispFrmInfo->stDispInfo.u16CropBottom - pstVdecToDispFrmInfo->stDispInfo.u16CropTop;
            pstPortRes->stDispCheckBuffInfo.u32RecvBufStride = pstVdecToDispFrmInfo->stFrmInfo.u16Stride;
            pstPortRes->stDispCheckBuffInfo.ePixFormat = pstVdecToDispFrmInfo->ePixelFmt;
        }
    }
    pstPortRes->stDispCheckBuffInfo.u32InportRecvBufCnt++;
}

static void _MI_DISP_CheckFramePts(MI_SYS_BufInfo_t *pstBufInfo, MI_U8 LayerID, MI_U8 InPortID);
static void _MI_DISP_DumpFrame(MI_SYS_BufInfo_t *pstBufInfo, MI_U8 LayerID, MI_U8 InPortID);

static MI_BOOL _MI_DISP_RcAcceptBuf(MI_DISP_PortRes_t *pstPortRes);

static MI_BOOL _MI_DISP_IsRotated(MI_DISP_LayerRes_t *pstLayerRes)
{
    return pstLayerRes->stRotateConfig.eRotateMode == E_MI_DISP_ROTATE_90 || pstLayerRes->stRotateConfig.eRotateMode == E_MI_DISP_ROTATE_270;
}

static void _MI_DISP_RotateBufFree(MI_DISP_LayerRes_t *pstLayerRes)
{
    MI_DISP_RotateBuf_t *pstBuf = &pstLayerRes->stRotateBuf;

    if (pstBuf->u32HalfSize == 0)
    {
        return;
    }
    pstBuf->pfnClose();
    symbol_put(MI_GFX_Close);
    symbol_put(MI_GFX_BitBlit);
    symbol_put(MI_GFX_WaitAllDone);
    mi_sys_MMA_Free(pstBuf->phyAddr);
    memset(pstBuf, 0, sizeof(MI_DISP_RotateBuf_t));
}

static MI_S32 _MI_DISP_RotateBufAlloc(MI_DISP_LayerRes_t *pstLayerRes)
{
    MI_DISP_RotateBuf_t *pstBuf = &pstLayerRes->stRotateBuf;
    MI_DISP_InputPortAttr_t *pstAttr = &pstLayerRes->astPortRes[0].stInputPortAttr;
    MI_S32 (*pfnOpen)(void) = NULL;
    MI_U32 u32HalfSize = ALIGN(1920, 16) * 1080 * 3 / 2;

    if (pstBuf->u32HalfSize)
    {
        return MI_SUCCESS;
    }
    if (pstAttr->u16SrcWidth && pstAttr->u16SrcHeight)
    {
        u32HalfSize = ALIGN(pstAttr->u16SrcWidth, 16) * ALIGN(pstAttr->u16SrcHeight, 16) * 3 / 2;
    }
    pfnOpen = symbol_get(MI_GFX_Open);
    pstBuf->pfnClose = symbol_get(MI_GFX_Close);
    pstBuf->pfnBitBlit = symbol_get(MI_GFX_BitBlit);
    pstBuf->pfnWaitAllDone = symbol_get(MI_GFX_WaitAllDone);
    if (pfnOpen && pstBuf->pfnClose && pstBuf->pfnBitBlit && pstBuf->pfnWaitAllDone)
    {
        if (mi_sys_MMA_Alloc(NULL, "disp_rotate", u32HalfSize * 2, &pstBuf->phyAddr) != MI_SUCCESS)
        {
            DBG_ERR(3932, "alloc buff for disp rotate failed\n");
        }
        else if (pfnOpen() != MI_SUCCESS)
        {
            mi_sys_MMA_Free(pstBuf->phyAddr);
        }
        else
        {
            pstBuf->u32HalfSize = u32HalfSize;
        }
    }
    if (pfnOpen)
    {
        symbol_put(MI_GFX_Open);
    }
    if (pstBuf->u32HalfSize)
    {
        return MI_SUCCESS;
    }
    if (pstBuf->pfnClose)
    {
        symbol_put(MI_GFX_Close);
    }
    if (pstBuf->pfnBitBlit)
    {
        symbol_put(MI_GFX_BitBlit);
    }
    if (pstBuf->pfnWaitAllDone)
    {
        symbol_put(MI_GFX_WaitAllDone);
    }
    memset(pstBuf, 0, sizeof(MI_DISP_RotateBuf_t));
    return E_MI_ERR_FAILED;
}

/* The buffer goes when the last turned picture has left the screen. */
static void _MI_DISP_RotateBufPut(MI_DISP_LayerRes_t *pstLayerRes)
{
    MI_DISP_PortRes_t *pstPortRes = &pstLayerRes->astPortRes[0];

    if (pstLayerRes->stRotateBuf.pstTask && pstLayerRes->stRotateBuf.pstTask != pstPortRes->pstPendingTask
        && pstLayerRes->stRotateBuf.pstTask != pstPortRes->pstFiredTask && pstLayerRes->stRotateBuf.pstTask != pstPortRes->pstOnScreenTask)
    {
        pstLayerRes->stRotateBuf.pstTask = NULL;
        pstLayerRes->stRotateBuf.bTurned = FALSE;
    }
    if (pstLayerRes->stRotateConfig.eRotateMode != E_MI_DISP_ROTATE_180 && !pstLayerRes->stRotateBuf.pstTask && !pstPortRes->pstFiredTask)
    {
        _MI_DISP_RotateBufFree(pstLayerRes);
    }
}

static MI_BOOL _MI_DISP_TurnPlane(MI_DISP_RotateBuf_t *pstBuf, MI_PHY phySrc, MI_U32 u32SrcStride, MI_PHY phyDst, MI_U32 u32DstStride,
                                  MI_U32 u32Width, MI_U32 u32Height, MI_GFX_ColorFmt_e eFmt)
{
    MI_GFX_Surface_t stSrc;
    MI_GFX_Surface_t stDst;
    MI_GFX_Rect_t stRect;
    MI_GFX_Opt_t stOpt;
    MI_U16 u16Fence = 0;

    memset(&stSrc, 0, sizeof(stSrc));
    memset(&stRect, 0, sizeof(stRect));
    memset(&stOpt, 0, sizeof(stOpt));
    stSrc.phyAddr = phySrc;
    stSrc.eColorFmt = eFmt;
    stSrc.u32Width = u32Width;
    stSrc.u32Height = u32Height;
    stSrc.u32Stride = u32SrcStride;
    stDst = stSrc;
    stDst.phyAddr = phyDst;
    stDst.u32Stride = u32DstStride;
    stRect.u32Width = u32Width;
    stRect.u32Height = u32Height;
    stOpt.stClipRect = stRect;
    stOpt.u32GlobalSrcConstColor = 0xff000000;
    stOpt.u32GlobalDstConstColor = 0xff000000;
    stOpt.eSrcDfbBldOp = E_MI_GFX_DFB_BLD_ONE;
    stOpt.eDstDfbBldOp = E_MI_GFX_DFB_BLD_ZERO;
    stOpt.eRotate = E_MI_GFX_ROTATE_180;
    stOpt.eMirror = E_MI_GFX_MIRROR_NONE;
    return pstBuf->pfnBitBlit(&stSrc, &stRect, &stDst, &stRect, &stOpt, &u16Fence) == MI_SUCCESS
        && pstBuf->pfnWaitAllDone(FALSE, u16Fence) == MI_SUCCESS;
}

/* A picture that cannot be turned is shown as it is. */
static void _MI_DISP_Turn180(MI_DISP_RotateBuf_t *pstBuf, mi_sys_ChnInputTaskInfo_t *pstTask, MI_U16 u16Width, MI_U16 u16Height,
                             MHAL_DISP_VideoFrameData_t *pstFrame, MHAL_DISP_VidWinRect_t *pstCrop)
{
    MI_U32 u32Stride = ALIGN(u16Width, 16);
    MI_U32 u32LumaSize = u32Stride * u16Height;
    MI_PHY phyDst = 0;

    if (pstBuf->pstTask != pstTask)
    {
        if (pstFrame->eCompressMode || pstFrame->eTileMode || u32LumaSize * 3 / 2 > pstBuf->u32HalfSize)
        {
            DBG_ERR(1795, "picture %dx%d can not be turned\n", u16Width, u16Height);
            return;
        }
        pstBuf->pstTask = NULL;
        pstBuf->bTurned = FALSE;
        phyDst = pstBuf->phyAddr + (pstBuf->u8Half ? 0 : pstBuf->u32HalfSize);
        if (!_MI_DISP_TurnPlane(pstBuf, pstFrame->aPhyAddr[0], pstFrame->au32Stride[0], phyDst, u32Stride, u16Width, u16Height, E_MI_GFX_FMT_I8)
            || !_MI_DISP_TurnPlane(pstBuf, pstFrame->aPhyAddr[1], pstFrame->au32Stride[1], phyDst + u32LumaSize, u32Stride, u16Width / 2, u16Height / 2, E_MI_GFX_FMT_ARGB4444))
        {
            DBG_ERR(1805, "turning a picture failed\n");
            return;
        }
        pstBuf->pstTask = pstTask;
        pstBuf->bTurned = TRUE;
    }
    phyDst = pstBuf->phyAddr + (pstBuf->u8Half != pstBuf->bTurned ? pstBuf->u32HalfSize : 0);
    pstFrame->aPhyAddr[0] = phyDst;
    pstFrame->aPhyAddr[1] = phyDst + u32LumaSize;
    pstFrame->au32Stride[0] = u32Stride;
    pstFrame->au32Stride[1] = u32Stride;
    pstCrop->u16X = u16Width - pstCrop->u16X - pstCrop->u16Width;
    pstCrop->u16Y = u16Height - pstCrop->u16Y - pstCrop->u16Height;
}

#define DISP_PIPE_WIDTH_MAX 1920

static void _MI_DISP_GetOutputSize(MI_DISP_DevRes_t *pstDevRes, MI_U16 *pu16Width, MI_U16 *pu16Height)
{
    static const MI_DISP_Interface_e aeIntf[] = {
        E_MI_DISP_INTF_LCD, E_MI_DISP_INTF_HDMI, E_MI_DISP_INTF_VGA, E_MI_DISP_INTF_YPBPR, E_MI_DISP_INTF_CVBS,
    };
    MI_U32 i = 0;

    *pu16Width = 0;
    *pu16Height = 0;
    for (i = 0; i < ARRAY_SIZE(aeIntf); i++)
    {
        if (pstDevRes->u32Interface & (1 << aeIntf[i]))
        {
            _MI_DISP_ConvertTimingToSize(pstDevRes->eDeviceTiming[aeIntf[i]], &pstDevRes->stSyncInfo, pu16Width, pu16Height);
            return;
        }
    }
}

/* The source is as large as the picture, whatever the port was told; the window
 * must not reach over the edge of the screen. */
static void _MI_DISP_TransInputInfoToHal(MI_DISP_DevRes_t *pstDevRes, MI_DISP_LayerRes_t *pstLayerRes, MI_DISP_PortRes_t *pstPortRes,
                                         MI_U16 u16Width, MI_U16 u16Height, MHAL_DISP_InputPortAttr_t *pstHalAttr)
{
    MI_DISP_VidWinRect_t stWin = pstPortRes->stInputPortAttr.stDispWin;
    MI_U16 u16OutWidth = 0;
    MI_U16 u16OutHeight = 0;

    if (stWin.u16Width == 0 || stWin.u16Height == 0)
    {
        stWin.u16X = 0;
        stWin.u16Y = 0;
        stWin.u16Width = u16Width;
        stWin.u16Height = u16Height;
    }
    _MI_DISP_GetOutputSize(pstDevRes, &u16OutWidth, &u16OutHeight);
    if (stWin.u16X < u16OutWidth && stWin.u16Y < u16OutHeight)
    {
        MI_BOOL bWide = stWin.u16X + stWin.u16Width > u16OutWidth;
        MI_BOOL bHigh = stWin.u16Y + stWin.u16Height > u16OutHeight;

        /* A lying window on an upright screen becomes the whole screen. */
        if (_MI_DISP_IsRotated(pstLayerRes))
        {
            bWide = bHigh = bWide || bHigh;
        }
        if (bWide)
        {
            stWin.u16Width = u16OutWidth - stWin.u16X;
        }
        if (bHigh)
        {
            stWin.u16Height = u16OutHeight - stWin.u16Y;
        }
    }
    if (u16OutWidth > DISP_PIPE_WIDTH_MAX)
    {
        /* The display runs at half the width, the HDMI side doubles the pixels. */
        stWin.u16Width = (stWin.u16X + stWin.u16Width) / 2 - stWin.u16X / 2;
        stWin.u16X /= 2;
    }
    memset(pstHalAttr, 0, sizeof(MHAL_DISP_InputPortAttr_t));
    pstHalAttr->u16SrcWidth = u16Width;
    pstHalAttr->u16SrcHeight = u16Height;
    pstHalAttr->stDispWin.u16X = stWin.u16X;
    pstHalAttr->stDispWin.u16Y = stWin.u16Y;
    pstHalAttr->stDispWin.u16Width = stWin.u16Width;
    pstHalAttr->stDispWin.u16Height = stWin.u16Height;
}

static void _MI_DISP_ResetPts(MI_DISP_PortRes_t *pstPortRes, MI_U64 u64Time, MI_U64 u64Pts)
{
    pstPortRes->bFramePtsBefore = u64Time > u64Pts;
    pstPortRes->u64FiredDiff = pstPortRes->bFramePtsBefore ? u64Time - u64Pts : u64Pts - u64Time;
    DISP_TRACE(1074, "expect %llu, frame pts %llu, diff %llu, before %d\n", u64Time, u64Pts, pstPortRes->u64FiredDiff, pstPortRes->bFramePtsBefore);
}

/* Is the picture late for the next vsync? The distance between clock and time
 * stamps is taken from the first picture and again after every jump. */
static MI_BOOL _MI_DISP_IsFrameLate(MI_DISP_DevRes_t *pstDevRes, MI_DISP_LayerRes_t *pstLayerRes, MI_DISP_PortRes_t *pstPortRes, MI_U64 u64Pts)
{
    MI_U64 u64Next = pstDevRes->u64CurrentIntTimeStamp + pstDevRes->u32VsyncInterval;
    MI_S64 s64Tolerance = (MI_S64)pstLayerRes->u32Toleration * 1000;
    MI_S64 s64Ahead = 0;

    if (pstPortRes->u64LastFiredTimeStamp == 0)
    {
        return FALSE;
    }
    if (s64Tolerance == 0)
    {
        s64Tolerance = pstDevRes->u32VsyncInterval / 2;
    }
    s64Ahead = u64Pts - (pstPortRes->bFramePtsBefore ? u64Next - pstPortRes->u64FiredDiff : u64Next + pstPortRes->u64FiredDiff);
    DISP_TRACE(1109, "frame pts %llu is %lld us ahead, tolerance %lld\n", u64Pts, s64Ahead, s64Tolerance);
    if (s64Ahead > s64Tolerance || s64Ahead < -s64Tolerance)
    {
        _MI_DISP_ResetPts(pstPortRes, u64Next, u64Pts);
        pstPortRes->u64PtsResetCnt++;
        return s64Ahead < 0;
    }
    return s64Ahead * 4 < -(MI_S64)pstDevRes->u32VsyncInterval;
}

static void _MI_DISP_CountRetry(MI_DISP_PortRes_t *pstPortRes)
{
    pstPortRes->u32RetryTotal++;
    pstPortRes->u32RetryCnt++;
    if (jiffies - pstPortRes->u32RetryCntJiffies > SSTAR_CONFIG_HZ)
    {
        pstPortRes->u32RetryPerSec = pstPortRes->u32RetryCnt;
        pstPortRes->u32RetryCnt = 0;
        pstPortRes->u32RetryCntJiffies = jiffies;
    }
}

/* Called with MI_DISP_globalVarSem. When the moment is wrong or the display
 * refuses, nothing changes and the next check of a task tries again. */
static void _MI_DISP_FlipTask(MI_DISP_DevRes_t *pstDevRes, MI_DISP_LayerRes_t *pstLayerRes, MI_DISP_PortRes_t *pstPortRes, mi_sys_ChnInputTaskInfo_t *pstTask)
{
    MI_SYS_BufInfo_t *pstBufInfo = pstTask->pastInputPortBufInfo[0];
    MHAL_DISP_TimeZone_t stHalTimeZone;
    MHAL_DISP_VideoFrameData_t stHalFrameData;
    MHAL_DISP_InputPortAttr_t stHalInputPortAttr;
    MHAL_DISP_VidWinRect_t stHalVidWinRect;
    CamOsTimespec_t stNow;
    MI_U16 u16Width = 0;
    MI_U16 u16Height = 0;

    MHAL_DISP_DeviceGetTimeZone(pstDevRes->pstDevObj, &stHalTimeZone);
    if (stHalTimeZone.enType != E_MHAL_DISP_TIMEZONE_BACKPORCH
        && (stHalTimeZone.enType != E_MHAL_DISP_TIMEZONE_ACTIVE || _MI_DISP_IsRotated(pstLayerRes)))
    {
        _MI_DISP_CountRetry(pstPortRes);
        return;
    }
    if (!_MI_DISP_GetFrameSize(pstBufInfo, &u16Width, &u16Height) || !_MI_DISP_TransFrameInfoToHal(pstBufInfo, &stHalFrameData)
        || !_MI_DISP_TransCropInfoToHal(pstPortRes, pstBufInfo, &stHalVidWinRect))
    {
        return;
    }
    if (pstLayerRes->stRotateConfig.eRotateMode == E_MI_DISP_ROTATE_180 && pstPortRes == &pstLayerRes->astPortRes[0])
    {
        _MI_DISP_Turn180(&pstLayerRes->stRotateBuf, pstTask, u16Width, u16Height, &stHalFrameData, &stHalVidWinRect);
    }
    _MI_DISP_TransInputInfoToHal(pstDevRes, pstLayerRes, pstPortRes, u16Width, u16Height, &stHalInputPortAttr);
    MHAL_DISP_InputPortSetAttr(pstPortRes->apInputObjs, &stHalInputPortAttr);
    MHAL_DISP_InputPortSetCropAttr(pstPortRes->apInputObjs, &stHalVidWinRect);
    if (MHAL_DISP_InputPortFlip(pstPortRes->apInputObjs, &stHalFrameData) != TRUE)
    {
        _MI_DISP_CountRetry(pstPortRes);
        DISP_TRACE(1834, "flip task failed, retry later\n");
        return;
    }
    if (!pstPortRes->pstOnScreenTask && MHAL_DISP_InputPortEnable(pstPortRes->apInputObjs, TRUE) != TRUE)
    {
        DBG_ERR(1445, "MHAL_DISP_InputPortEnable Fail!!!\n");
    }
    if (pstPortRes == &pstLayerRes->astPortRes[0])
    {
        if (pstLayerRes->stRotateConfig.eRotateMode != E_MI_DISP_ROTATE_180)
        {
            pstLayerRes->stRotateBuf.pstTask = NULL;
        }
        else if (pstLayerRes->stRotateBuf.bTurned)
        {
            pstLayerRes->stRotateBuf.u8Half ^= 1;
        }
        pstLayerRes->stRotateBuf.bTurned = FALSE;
    }
    pstTask->pInputTaskDrvPrivData = (void *)pstDevRes->u32ISRNum;
    pstPortRes->pstFiredTask = pstTask;
    pstPortRes->pstPendingTask = NULL;
    pstPortRes->bAttrChanged = FALSE;
    CamOsGetTimeOfDay(&stNow);
    pstPortRes->u64LastFiredTimeStamp = DISP_TIME_US(stNow);
    if (pstPortRes->u64FiredDiff == 0)
    {
        _MI_DISP_ResetPts(pstPortRes, pstDevRes->u64CurrentIntTimeStamp, pstBufInfo->u64Pts);
    }
    DISP_TRACE(1822, "FiredTask[%p,priv:%d] FrameData aPhyAddr[%llx,%llx,%llx] au32Stride[%d,%d,%d]\n", pstTask, pstDevRes->u32ISRNum,
               stHalFrameData.aPhyAddr[0], stHalFrameData.aPhyAddr[1], stHalFrameData.aPhyAddr[2],
               stHalFrameData.au32Stride[0], stHalFrameData.au32Stride[1], stHalFrameData.au32Stride[2]);
}

static mi_sys_TaskStatus_e _MI_DISP_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_U8 u8LayerId = 0;
    MI_U32 u32PortId = 0;
    MI_U32 u32ChnId = pstInputTask->u32ChnId;
    MI_DISP_DevRes_t *pstDevRes = (MI_DISP_DevRes_t *)pUsrData;
    MI_DISP_PortRes_t *pstPortRes = NULL;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_SYS_BufInfo_t *pstFrameBufInfo = NULL;
    MI_U16 u16Width = 0;
    MI_U16 u16Height = 0;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_DROP;

    DISP_CHN_TO_LAYERPORT(1310, u32ChnId, u8LayerId, u32PortId);
    pstPortRes = DISP_GET_PORTRES(u8LayerId, u32PortId);
    pstLayerRes = DISP_GET_LAYERRES(u8LayerId);
    pstFrameBufInfo = pstInputTask->pastInputPortBufInfo[0];
    MI_SYS_BUG_ON(1315, u32ChnId >= MI_DISP_DEV_CHN_NUM);
    MI_SYS_BUG_ON(1316, !pstFrameBufInfo);
    if (pstPortRes->bStopGetInBuf == TRUE)
    {
        return E_MI_SYS_TASK_DROP;
    }
    if (pstFrameBufInfo->eBufType != E_MI_SYS_BUFDATA_FRAME && pstFrameBufInfo->eBufType != E_MI_SYS_BUFDATA_META)
    {
        DBG_ERR(1328, "Unsupport BuffType:%d\n", pstFrameBufInfo->eBufType);
        return E_MI_SYS_TASK_DROP;
    }
    if (pstFrameBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME && pstFrameBufInfo->stFrameData.ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        DBG_ERR(1333, "Unsupport PixelFormat:%d\n", pstFrameBufInfo->stFrameData.ePixelFormat);
        return E_MI_SYS_TASK_DROP;
    }
    if (!_MI_DISP_GetFrameSize(pstFrameBufInfo, &u16Width, &u16Height))
    {
        return E_MI_SYS_TASK_DROP;
    }
    down(&MI_DISP_globalVarSem);
    if (!pstDevRes->bInit || !pstPortRes->bEnable)
    {
        DBG_WRN(1339, "drop chn[%d] inputtask, portstatus:%d devstatus:%d\n", u32ChnId, pstPortRes->bEnable, pstDevRes->bInit);
        goto EXIT;
    }
    if (pstPortRes->bClrAllBuff)
    {
        if (pstPortRes->pstPendingTask || pstPortRes->pstFiredTask || pstPortRes->pstOnScreenTask)
        {
            eStatus = E_MI_SYS_TASK_RETRY_LATER;
            goto EXIT;
        }
        pstPortRes->bClrAllBuff = FALSE;
        CAM_OS_CLEAR_BIT(u32ChnId, chn_release);
    }
    if (pstPortRes->bClrPendingBuff && !pstPortRes->pstPendingTask)
    {
        pstPortRes->bClrPendingBuff = FALSE;
    }
    if (pstPortRes->pstPendingTask || pstPortRes->eCurrentStatus == E_MI_LAYER_INPUTPORT_STATUS_PAUSE || !_MI_DISP_RcAcceptBuf(pstPortRes))
    {
        eStatus = E_MI_SYS_TASK_RETRY_LATER;
        goto EXIT;
    }
    if (pstPortRes->eCurrentStatus == E_MI_LAYER_INPUTPORT_STATUS_HIDE)
    {
        MHAL_DISP_InputPortEnable(pstPortRes->apInputObjs, FALSE);
        pstPortRes->eCurrentStatus = E_MI_LAYER_INPUTPORT_STATUS_INVALID;
    }
    else if (pstPortRes->eCurrentStatus == E_MI_LAYER_INPUTPORT_STATUS_SHOW && pstPortRes->pstOnScreenTask)
    {
        MHAL_DISP_InputPortEnable(pstPortRes->apInputObjs, TRUE);
        pstPortRes->eCurrentStatus = E_MI_LAYER_INPUTPORT_STATUS_INVALID;
    }
    if (pstLayerRes->stRotateConfig.eRotateMode != E_MI_DISP_ROTATE_NONE && pstPortRes->pstBindChnPortInfo
        && !DISP_SIDEBAND_ACK(pstFrameBufInfo->u64SidebandMsg)
        && DISP_SIDEBAND_TYPE(pstFrameBufInfo->u64SidebandMsg) == DISP_SIDEBAND_TYPE_ROTATE)
    {
        DBG_ERR(1428, "rotate case but SidebandMsg no ack\n");
        goto EXIT;
    }
    if (pstPortRes->eSyncMode == E_MI_DISP_SYNC_MODE_CHECK_PTS && _MI_DISP_IsFrameLate(pstDevRes, pstLayerRes, pstPortRes, pstFrameBufInfo->u64Pts))
    {
        goto EXIT;
    }
    if (pstPortRes->eCurrentStatus == E_MI_LAYER_INPUTPORT_STATUS_STEP)
    {
        pstPortRes->eCurrentStatus = E_MI_LAYER_INPUTPORT_STATUS_PAUSE;
        pstPortRes->u32StepTaskCnt++;
    }
    pstPortRes->pstPendingTask = pstInputTask;
    eStatus = E_MI_SYS_TASK_RUNING;

EXIT:
    up(&MI_DISP_globalVarSem);
    if (eStatus == E_MI_SYS_TASK_RUNING)
    {
        _MI_DISP_CheckFramePts(pstFrameBufInfo, u8LayerId, u32PortId);
        _MI_DISP_DebugFrame(pstFrameBufInfo, u8LayerId, u32PortId);
        _MI_DISP_DumpFrame(pstFrameBufInfo, u8LayerId, u32PortId);
    }
    return eStatus;
}

static MI_S32 _MI_DISP_BarrierInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_U32 u32ChannelId, void *pUsrData)
{
    return MI_SUCCESS;
}

static void _MI_DISP_DebugFinishTaskCntPerSec(MI_DISP_PortRes_t *pstPortRes)
{
    pstPortRes->u32FinishTaskCnt++;
    if (jiffies - pstPortRes->u32FrameCntJiffies > SSTAR_CONFIG_HZ)
    {
        pstPortRes->u8PortFps = pstPortRes->u32FinishTaskCnt;
        pstPortRes->u32FinishTaskCnt = 0;
        pstPortRes->u32FrameCntJiffies = jiffies;
    }
}

static void _MI_DISP_ForgetTask(MI_DISP_PortRes_t *pstPortRes, mi_sys_ChnInputTaskInfo_t *pstTask)
{
    if (pstTask == pstPortRes->pstPendingTask)
    {
        pstPortRes->pstPendingTask = NULL;
    }
    if (pstTask == pstPortRes->pstFiredTask)
    {
        pstPortRes->pstFiredTask = NULL;
    }
    if (pstTask == pstPortRes->pstOnScreenTask)
    {
        pstPortRes->pstOnScreenTask = NULL;
    }
    pstPortRes->u32DropTaskCnt++;
    pstPortRes->LastDropTask = pstTask;
}

/* The display reads the picture until it has taken over that the port is off.
 * The third interrupt since then is at least two whole frames later, so ports
 * switched off together share the wait. At 24 Hz it takes up to 125 ms. */
static void _MI_DISP_WaitPortDark(MI_DISP_DevRes_t *pstDevRes, MI_DISP_PortRes_t *pstPortRes)
{
    unsigned long ulEnd = jiffies + msecs_to_jiffies(200);

    while ((MI_S32)(READ_ONCE(pstDevRes->u32ISRNum) - pstPortRes->u32DarkISRNum) < 3)
    {
        if (time_after(jiffies, ulEnd))
        {
            DBG_WRN(727, "no display interrupt\n");
            break;
        }
        usleep_range(1000, 2000);
    }
}

static mi_sys_TaskStatus_e _MI_DISP_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_U8 u8LayerId = 0;
    MI_U32 u32PortId = 0;
    MI_U32 u32ChnId = pstInputTask->u32ChnId;
    MI_DISP_DevRes_t *pstDevRes = (MI_DISP_DevRes_t *)pUsrData;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DISP_CHN_TO_LAYERPORT(1485, u32ChnId, u8LayerId, u32PortId);
    pstLayerRes = DISP_GET_LAYERRES(u8LayerId);
    pstPortRes = DISP_GET_PORTRES(u8LayerId, u32PortId);
    down(&MI_DISP_globalVarSem);
    if (!pstDevRes->bInit || !pstPortRes->bEnable || pstPortRes->bClrAllBuff)
    {
        up(&MI_DISP_globalVarSem);
        DBG_INFO(1496, "drop chn[%d] inputtask:%p, portstatus:%d devstatus:%d\n", u32ChnId, pstInputTask, pstPortRes->bEnable, pstDevRes->bInit);
        if (!CAM_OS_TEST_BIT(u32ChnId, chn_release) && pstLayerRes->bLayerEnabled)
        {
            _MI_DISP_WaitPortDark(pstDevRes, pstPortRes);
            CAM_OS_SET_BIT(u32ChnId, chn_release);
        }
        _MI_DISP_ForgetTask(pstPortRes, pstInputTask);
        down(&MI_DISP_globalVarSem);
        _MI_DISP_RotateBufPut(pstLayerRes);
        up(&MI_DISP_globalVarSem);
        return E_MI_SYS_TASK_DROP;
    }
    if (pstPortRes->bClrPendingBuff && pstInputTask == pstPortRes->pstPendingTask)
    {
        pstPortRes->bClrPendingBuff = FALSE;
        _MI_DISP_ForgetTask(pstPortRes, pstInputTask);
        _MI_DISP_RotateBufPut(pstLayerRes);
        up(&MI_DISP_globalVarSem);
        return E_MI_SYS_TASK_DROP;
    }
    if (pstPortRes->pstFiredTask && (MI_S32)(pstDevRes->u32ISRNum - (MI_U32)pstPortRes->pstFiredTask->pInputTaskDrvPrivData) > 0)
    {
        pstPortRes->pstOnScreenTask = pstPortRes->pstFiredTask;
        pstPortRes->pstFiredTask = NULL;
    }
    if (!pstPortRes->pstFiredTask)
    {
        /* The picture on the screen goes in again when its window has changed. */
        if (pstPortRes->pstPendingTask)
        {
            _MI_DISP_FlipTask(pstDevRes, pstLayerRes, pstPortRes, pstPortRes->pstPendingTask);
        }
        else if (pstPortRes->pstOnScreenTask && pstPortRes->bAttrChanged)
        {
            _MI_DISP_FlipTask(pstDevRes, pstLayerRes, pstPortRes, pstPortRes->pstOnScreenTask);
        }
    }
    _MI_DISP_RotateBufPut(pstLayerRes);
    up(&MI_DISP_globalVarSem);
    if (pstInputTask != pstPortRes->pstOnScreenTask && pstInputTask != pstPortRes->pstFiredTask && pstInputTask != pstPortRes->pstPendingTask)
    {
        _MI_DISP_DebugFinishTaskCntPerSec(pstPortRes);
        DISP_TRACE(1846, "[chn:%d] release inputtask:%p\n", u32ChnId, pstInputTask);
        return E_MI_SYS_TASK_DONE;
    }
    return E_MI_SYS_TASK_RUNING;
}

static mi_sys_TaskStatus_e _MI_DISP_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData)
{
    return E_MI_SYS_TASK_DONE;
}

static mi_sys_TaskStatus_e _MI_DISP_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstInputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    return E_MI_SYS_TASK_DONE;
}

static mi_sys_TaskStatus_e _MI_DISP_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstInputTask, void *pUsrData)
{
    return E_MI_SYS_TASK_DONE;
}

static MI_S32 _MI_DISP_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_SYS_BUG_ON(1554, pstPortBindCaps == NULL);
    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_SYS_BUG_ON(1562, pstPortBindCaps == NULL);
    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_U32 u32ChnId = pstChnCurInputPort->u32ChnId;
    MI_U8 u8LayerId = 0;
    MI_U32 u32PortId = 0;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DISP_CHN_TO_LAYERPORT(1576, u32ChnId, u8LayerId, u32PortId);
    pstPortRes = DISP_GET_PORTRES(u8LayerId, u32PortId);
    pstPortRes->pstBindChnPortInfo = pstChnPeerOutputPort;
    return MI_SUCCESS;
}

/* A bind with the source rate -1/-1 and a real one for the display means: take
 * pictures at that rate by the clock, whatever the source delivers. */
static MI_S32 _MI_DISP_OnCusFrcChanged(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnPort, mi_sys_FrameRate_t *pstSrc, mi_sys_FrameRate_t *pstDst)
{
    MI_U32 u32ChnId = pstChnPort->u32ChnId;
    MI_U8 u8LayerId = 0;
    MI_U32 u32PortId = 0;
    MI_U32 u32Period = 0;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DISP_CHN_TO_LAYERPORT(1617, u32ChnId, u8LayerId, u32PortId);
    pstPortRes = DISP_GET_PORTRES(u8LayerId, u32PortId);
    if ((MI_U16)pstSrc->u32Num == 0xffff && (MI_U16)pstSrc->u32Den == 0xffff && (MI_U16)pstDst->u32Num != 0xffff
        && pstDst->u32Num != 0 && pstDst->u32Den != 0)
    {
        u32Period = div_u64((MI_U64)pstDst->u32Den * 1000000, pstDst->u32Num);
    }
    pstPortRes->u32FrcPeriodUs = u32Period;
    pstPortRes->u64FrcNextUs = 0;
    DBG_INFO(1630, "ChnId:%d, SrcFrmrate:%d/%d, DstFrmrate:%d/%d\n", u32ChnId, pstSrc->u32Num, pstSrc->u32Den, pstDst->u32Num, pstDst->u32Den);
    return MI_SUCCESS;
}

static MI_BOOL _MI_DISP_RcAcceptBuf(MI_DISP_PortRes_t *pstPortRes)
{
    CamOsTimespec_t stNow;
    MI_U64 u64Now = 0;

    if (pstPortRes->u32FrcPeriodUs == 0)
    {
        return TRUE;
    }
    CamOsGetMonotonicTime(&stNow);
    u64Now = DISP_TIME_US(stNow);
    if (u64Now < pstPortRes->u64FrcNextUs)
    {
        return FALSE;
    }
    /* Keep the beat, but do not make up for a gap. */
    if (u64Now - pstPortRes->u64FrcNextUs >= pstPortRes->u32FrcPeriodUs)
    {
        pstPortRes->u64FrcNextUs = u64Now;
    }
    pstPortRes->u64FrcNextUs += pstPortRes->u32FrcPeriodUs;
    return TRUE;
}

static MI_S32 _MI_DISP_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    MI_U32 u32ChnId = pstChnCurInputPort->u32ChnId;
    MI_U8 u8LayerId = 0;
    MI_U32 u32PortId = 0;

    DISP_CHN_TO_LAYERPORT(1589, u32ChnId, u8LayerId, u32PortId);
    DISP_GET_PORTRES(u8LayerId, u32PortId)->pstBindChnPortInfo = NULL;
    DISP_GET_PORTRES(u8LayerId, u32PortId)->u32FrcPeriodUs = 0;
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_DISP_DevRes_t *pstDevRes = NULL;

    pstDevRes = DISP_GET_DEVRES(u32DevId);
    handle.OnPrintOut(handle, "============================== Private DISP%d Info ============================\n", u32DevId);
    handle.OnPrintOut(handle, "%10s%15s%15s%15s\n", "DevStatus", "IrqNum", "IrqCnt", "BgColor");
    handle.OnPrintOut(handle, "%10d", pstDevRes->bDISPEnabled);
    handle.OnPrintOut(handle, "%15d", pstDevRes->u32DevIrq);
    handle.OnPrintOut(handle, "%15d", pstDevRes->u32ISRNum);
    handle.OnPrintOut(handle, "%15x\n", pstDevRes->u32BgColor);
    if (pstDevRes->u32Interface & (1 << E_MI_DISP_INTF_HDMI))
    {
        handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s%15s%15s%15s\n", "Interface", "DevTiming", "CscMatrix", "Luma", "Contrast", "Hue", "Saturation", "Sharpness");
        handle.OnPrintOut(handle, "%10s", "HDMI");
        handle.OnPrintOut(handle, "%15s", DISP_TIMING_NAME(pstDevRes->eDeviceTiming[E_MI_DISP_INTF_HDMI]));
        handle.OnPrintOut(handle, "%15d", pstDevRes->stHdmiParam.stCsc.eCscMatrix);
        handle.OnPrintOut(handle, "%15d", pstDevRes->stHdmiParam.stCsc.u32Luma);
        handle.OnPrintOut(handle, "%15d", pstDevRes->stHdmiParam.stCsc.u32Contrast);
        handle.OnPrintOut(handle, "%15d", pstDevRes->stHdmiParam.stCsc.u32Hue);
        handle.OnPrintOut(handle, "%15d", pstDevRes->stHdmiParam.stCsc.u32Saturation);
        handle.OnPrintOut(handle, "%15d\n", pstDevRes->stHdmiParam.u32Sharpness);
    }
    if (pstDevRes->u32Interface & (1 << E_MI_DISP_INTF_LCD))
    {
        handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s%15s%15s%15s\n", "Interface", "DevTiming", "CscMatrix", "Luma", "Contrast", "Hue", "Saturation", "Sharpness");
        handle.OnPrintOut(handle, "%10s", "LCD");
        handle.OnPrintOut(handle, "%15s", DISP_TIMING_NAME(pstDevRes->eDeviceTiming[E_MI_DISP_INTF_LCD]));
        handle.OnPrintOut(handle, "%15d", pstDevRes->stLcdParam.stCsc.eCscMatrix);
        handle.OnPrintOut(handle, "%15d", pstDevRes->stLcdParam.stCsc.u32Luma);
        handle.OnPrintOut(handle, "%15d", pstDevRes->stLcdParam.stCsc.u32Contrast);
        handle.OnPrintOut(handle, "%15d", pstDevRes->stLcdParam.stCsc.u32Hue);
        handle.OnPrintOut(handle, "%15d", pstDevRes->stLcdParam.stCsc.u32Saturation);
        handle.OnPrintOut(handle, "%15d\n", pstDevRes->stLcdParam.u32Sharpness);
    }
    if (pstDevRes->u32Interface & (1 << E_MI_DISP_INTF_VGA))
    {
        handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s%15s%15s%15s%15s\n", "Interface", "DevTiming", "CscMatrix", "Luma", "Contrast", "Hue", "Saturation", "Sharpness", "Gain");
        handle.OnPrintOut(handle, "%10s", "VGA");
        handle.OnPrintOut(handle, "%15s", DISP_TIMING_NAME(pstDevRes->eDeviceTiming[E_MI_DISP_INTF_VGA]));
        handle.OnPrintOut(handle, "%15d", pstDevRes->stVgaParam.stCsc.eCscMatrix);
        handle.OnPrintOut(handle, "%15d", pstDevRes->stVgaParam.stCsc.u32Luma);
        handle.OnPrintOut(handle, "%15d", pstDevRes->stVgaParam.stCsc.u32Contrast);
        handle.OnPrintOut(handle, "%15d", pstDevRes->stVgaParam.stCsc.u32Hue);
        handle.OnPrintOut(handle, "%15d", pstDevRes->stVgaParam.stCsc.u32Saturation);
        handle.OnPrintOut(handle, "%15d", pstDevRes->stVgaParam.u32Sharpness);
        handle.OnPrintOut(handle, "%15d\n", pstDevRes->stVgaParam.u32Gain);
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_U8 u8LayerId = 0;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_DevRes_t *pstDevRes = NULL;

    pstDevRes = DISP_GET_DEVRES(u32DevId);
    down(&MI_DISP_globalVarSem); /* a layer can be unbound now */
    if (!list_empty(&pstDevRes->stBindedLayer))
    {
        struct list_head *pstPos = NULL;
        struct list_head *n = NULL;

        handle.OnPrintOut(handle, "--------------------------------- Layer Info ---------------------------------\n");
        handle.OnPrintOut(handle, "%10s%15s%15s%15s\n", "LayerId", "BindedDevID", "LayerWidth", "LayerHeight");
        list_for_each_safe(pstPos, n, &pstDevRes->stBindedLayer)
        {
            pstLayerRes = list_entry(pstPos, MI_DISP_LayerRes_t, stLayerNode);
            if (pstLayerRes->bLayerEnabled)
            {
                u8LayerId = pstLayerRes->u8LayerID;
                handle.OnPrintOut(handle, "%10d", u8LayerId);
                handle.OnPrintOut(handle, "%15d", pstLayerRes->u8BindedDevID);
                handle.OnPrintOut(handle, "%15d", pstLayerRes->stVideoLayerAttr.stVidLayerSize.u16Width);
                handle.OnPrintOut(handle, "%15d\n", pstLayerRes->stVideoLayerAttr.stVidLayerSize.u16Height);
            }
        }
        handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s\n", "LayerId", "LayDispWidth", "LayDispHeight", "Toleration", "rotatemode");
        list_for_each_safe(pstPos, n, &pstDevRes->stBindedLayer)
        {
            pstLayerRes = list_entry(pstPos, MI_DISP_LayerRes_t, stLayerNode);
            if (pstLayerRes->bLayerEnabled)
            {
                u8LayerId = pstLayerRes->u8LayerID;
                handle.OnPrintOut(handle, "%10d", u8LayerId);
                handle.OnPrintOut(handle, "%15d", pstLayerRes->stVideoLayerAttr.stVidLayerDispWin.u16Width);
                handle.OnPrintOut(handle, "%15d", pstLayerRes->stVideoLayerAttr.stVidLayerDispWin.u16Height);
                handle.OnPrintOut(handle, "%15d", pstLayerRes->u32Toleration);
                handle.OnPrintOut(handle, "%15s\n", DISP_ROTATE_NAME(pstLayerRes->stRotateConfig.eRotateMode));
            }
        }
    }
    up(&MI_DISP_globalVarSem);
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_U8 u8LayerId = 0;
    MI_U8 u8PortId = 0;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    for (u8LayerId = 0; u8LayerId < MI_DISP_LAYER_NUM; u8LayerId++)
    {
        pstLayerRes = DISP_GET_LAYERRES(u8LayerId);
        if (!pstLayerRes->bLayerEnabled)
        {
            continue;
        }
        handle.OnPrintOut(handle, "--------------------------------- Layer%d InputPort Info ---------------------------------\n", u8LayerId);
        handle.OnPrintOut(handle, "%10s%10s%10s%10s%10s%10s%10s%10s%10s%10s%10s%10s%10s\n", "PortId", "enable", "Status", "src_w", "src_h", "crop_x", "crop_y", "crop_w", "crop_h", "show_x", "show_y", "show_w", "show_h");
        for (u8PortId = 0; u8PortId < MI_DISP_INPUTPORT_NUM; u8PortId++)
        {
            pstPortRes = DISP_GET_PORTRES(u8LayerId, u8PortId);
            if (pstPortRes->apInputObjs)
            {
                handle.OnPrintOut(handle, "%10d", u8PortId);
                handle.OnPrintOut(handle, "%10d", pstPortRes->bEnable);
                handle.OnPrintOut(handle, "%10d", pstPortRes->eStatus);
                handle.OnPrintOut(handle, "%10d", pstPortRes->stInputPortAttr.u16SrcWidth);
                handle.OnPrintOut(handle, "%10d", pstPortRes->stInputPortAttr.u16SrcHeight);
                handle.OnPrintOut(handle, "%10d", pstPortRes->stCropWin.u16X);
                handle.OnPrintOut(handle, "%10d", pstPortRes->stCropWin.u16Y);
                handle.OnPrintOut(handle, "%10d", pstPortRes->stCropWin.u16Width);
                handle.OnPrintOut(handle, "%10d", pstPortRes->stCropWin.u16Height);
                handle.OnPrintOut(handle, "%10d", pstPortRes->stInputPortAttr.stDispWin.u16X);
                handle.OnPrintOut(handle, "%10d", pstPortRes->stInputPortAttr.stDispWin.u16Y);
                handle.OnPrintOut(handle, "%10d", pstPortRes->stInputPortAttr.stDispWin.u16Width);
                handle.OnPrintOut(handle, "%10d\n", pstPortRes->stInputPortAttr.stDispWin.u16Height);
            }
        }
        handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s%15s%15s%15s%15s\n", "PortId", "RecvBufCnt", "RecvBuf_W", "RecvBuf_H", "Content_W", "Content_H", "RecvBufStride", "PixFmt", "syncmode");
        for (u8PortId = 0; u8PortId < MI_DISP_INPUTPORT_NUM; u8PortId++)
        {
            pstPortRes = DISP_GET_PORTRES(u8LayerId, u8PortId);
            if (pstPortRes->apInputObjs)
            {
                handle.OnPrintOut(handle, "%10d", u8PortId);
                handle.OnPrintOut(handle, "%15d", pstPortRes->stDispCheckBuffInfo.u32InportRecvBufCnt);
                handle.OnPrintOut(handle, "%15d", pstPortRes->stDispCheckBuffInfo.u32RecvBufWidth);
                handle.OnPrintOut(handle, "%15d", pstPortRes->stDispCheckBuffInfo.u32RecvBufHeight);
                handle.OnPrintOut(handle, "%15d", pstPortRes->stDispCheckBuffInfo.u32ContentWidth);
                handle.OnPrintOut(handle, "%15d", pstPortRes->stDispCheckBuffInfo.u32ContentHeight);
                handle.OnPrintOut(handle, "%15d", pstPortRes->stDispCheckBuffInfo.u32RecvBufStride);
                handle.OnPrintOut(handle, "%15s", DISP_PIXEL_NAME(pstPortRes->stDispCheckBuffInfo.ePixFormat));
                handle.OnPrintOut(handle, "%15s\n", DISP_SYNCMODE_NAME(pstPortRes->eSyncMode));
            }
        }
        handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s%15s%15s%15s%15s%15s%15s\n", "PortId", "OnScreenTask", "FiredTask", "PendingTak", "LastDropTask", "DropTaskCnt", "StepTaskCnt", "bClearAllTask", "fps", "retry_tz", "retry_tz_all");
        for (u8PortId = 0; u8PortId < MI_DISP_INPUTPORT_NUM; u8PortId++)
        {
            pstPortRes = DISP_GET_PORTRES(u8LayerId, u8PortId);
            if (pstPortRes->apInputObjs)
            {
                handle.OnPrintOut(handle, "%10d", u8PortId);
                handle.OnPrintOut(handle, "%15p", pstPortRes->pstOnScreenTask);
                handle.OnPrintOut(handle, "%15p", pstPortRes->pstFiredTask);
                handle.OnPrintOut(handle, "%15p", pstPortRes->pstPendingTask);
                handle.OnPrintOut(handle, "%15p", pstPortRes->LastDropTask);
                handle.OnPrintOut(handle, "%15d", pstPortRes->u32DropTaskCnt);
                handle.OnPrintOut(handle, "%15d", pstPortRes->u32StepTaskCnt);
                handle.OnPrintOut(handle, "%15d", pstPortRes->bClrAllBuff);
                handle.OnPrintOut(handle, "%15d", pstPortRes->u8PortFps);
                handle.OnPrintOut(handle, "%15d", pstPortRes->u32RetryPerSec);
                handle.OnPrintOut(handle, "%15d\n", pstPortRes->u32RetryTotal);
            }
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_DebugGetScreenFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DEV DispDev = 0;
    MI_U32 u32LayerId = 0;
    char *FilePath = NULL;
    MI_DISP_VideoFrame_t stScreenVideoFrame;
    MI_U32 u32Size = 0;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;

    if (argc < 4)
    {
        DBG_ERR(1789, "1.DeviceID 2.LAYERID 3.SCREEN FILE PATH\n");
        return s32Ret;
    }
    DispDev = simple_strtoul(argv[1], NULL, 10);
    u32LayerId = simple_strtoul(argv[2], NULL, 10);
    FilePath = argv[3];
    DISP_CHECK_DEVID(1794, DispDev);
    DISP_CHECK_LAYERID(1795, u32LayerId);
    pstLayerRes = DISP_GET_LAYERRES(u32LayerId);
    handle.OnPrintOut(handle, "DeviceID(%d), LayerID(%d), FilePath(%s)\r\n", DispDev, u32LayerId, FilePath);
    u32Size = pstLayerRes->stVideoLayerAttr.stVidLayerSize.u16Width * pstLayerRes->stVideoLayerAttr.stVidLayerSize.u16Height * 2;
    if (!u32Size)
    {
        DBG_ERR(1800, "Layer %d has no size\n", u32LayerId);
        return s32Ret;
    }
    stScreenVideoFrame.u32Width = pstLayerRes->stVideoLayerAttr.stVidLayerSize.u16Width;
    stScreenVideoFrame.u32Height = pstLayerRes->stVideoLayerAttr.stVidLayerSize.u16Height;
    stScreenVideoFrame.u32Size = u32Size;
    stScreenVideoFrame.ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV422_YUYV;
    stScreenVideoFrame.u32Stride = pstLayerRes->stVideoLayerAttr.stVidLayerSize.u16Width * 2;
    if (mi_sys_MMA_Alloc(NULL, "disp-screenLayer", u32Size, &stScreenVideoFrame.aphyAddr) != MI_SUCCESS)
    {
        DBG_ERR(1809, "[BUF_ERROR]Error!! DISP SCREEN LAYER BUFFER NULL!\n");
        return s32Ret;
    }
    stScreenVideoFrame.pavirAddr = mi_sys_Vmap(stScreenVideoFrame.aphyAddr, u32Size, FALSE);
    if (!stScreenVideoFrame.pavirAddr)
    {
        DBG_ERR(1816, "[BUF_ERROR]Error!! map DISP SCREEN LAYER BUFFER!\n");
        mi_sys_MMA_Free(stScreenVideoFrame.aphyAddr);
        return s32Ret;
    }
    {
        struct file *pFile = NULL;
        mm_segment_t tFs;
        loff_t pos = 0;
        ssize_t writeBytes;

        pFile = filp_open(FilePath, O_CREAT | O_RDWR, 0644);
        if (IS_ERR(pFile))
        {
            DBG_ERR(1833, "Create file:%s error.\n", FilePath);
            goto EXIT;
        }
        tFs = get_fs();
        set_fs(KERNEL_DS);
        writeBytes = vfs_write(pFile, stScreenVideoFrame.pavirAddr, stScreenVideoFrame.u32Size, &pos);
        filp_close(pFile, NULL);
        set_fs(tFs);
        if (writeBytes != u32Size)
        {
            DBG_ERR(1843, "Write file:%s error.\n", FilePath);
            goto EXIT;
        }
    }
    s32Ret = MI_SUCCESS;

EXIT:
    mi_sys_UnVmap(stScreenVideoFrame.pavirAddr);
    mi_sys_MMA_Free(stScreenVideoFrame.aphyAddr);
    return s32Ret;
}

static MI_S32 _MI_DISP_DebugSetCsc(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DEV DispDev = 0;
    MI_DISP_DevRes_t *pstDevRes = NULL;
    MI_DISP_HdmiParam_t stHdmiParam;
    MI_DISP_LcdParam_t stLcdParam;
    MI_DISP_VgaParam_t stVgaParam;

    MI_SYS_BUG_ON(1859, handle.OnPrintOut == NULL);
    if (argc < 9)
    {
        DBG_ERR(1863, "1.DeviceID 2.CscMatrix 3.Contrast 4.Hue 5.Luma 6.Saturation 7.Sharpness 8.Gain\n");
        return s32Ret;
    }
    DispDev = simple_strtoul(argv[1], NULL, 10);
    DISP_CHECK_DEVID(1868, DispDev);
    pstDevRes = DISP_GET_DEVRES(DispDev);
    if (pstDevRes->u32Interface & (1 << E_MI_DISP_INTF_HDMI))
    {
        if (MI_DISP_IMPL_GetHdmiParam(DispDev, &stHdmiParam) != MI_SUCCESS)
        {
            DBG_ERR(1876, "MI_DISP_IMPL_GetHdmiParam Fail !!!\n");
            return s32Ret;
        }
        stHdmiParam.stCsc.eCscMatrix = simple_strtoul(argv[2], NULL, 10);
        stHdmiParam.stCsc.u32Contrast = simple_strtoul(argv[3], NULL, 10);
        stHdmiParam.stCsc.u32Hue = simple_strtoul(argv[4], NULL, 10);
        stHdmiParam.stCsc.u32Luma = simple_strtoul(argv[5], NULL, 10);
        stHdmiParam.stCsc.u32Saturation = simple_strtoul(argv[6], NULL, 10);
        stHdmiParam.u32Sharpness = simple_strtoul(argv[7], NULL, 10);
        if (MI_DISP_IMPL_SetHdmiParam(DispDev, &stHdmiParam) != MI_SUCCESS)
        {
            DBG_ERR(1889, "MI_DISP_IMPL_SetHdmiParam Fail !!!\n");
            return s32Ret;
        }
        handle.OnPrintOut(handle, "set csc eCscMatrix:%d u32Contrast:%d u32Hue:%d u32Luma:%d u32Saturation:%d u32Sharpness:%d\n",
                          stHdmiParam.stCsc.eCscMatrix, stHdmiParam.stCsc.u32Contrast, stHdmiParam.stCsc.u32Hue,
                          stHdmiParam.stCsc.u32Luma, stHdmiParam.stCsc.u32Saturation, stHdmiParam.u32Sharpness);
    }
    if (pstDevRes->u32Interface & (1 << E_MI_DISP_INTF_LCD))
    {
        if (MI_DISP_IMPL_GetLcdParam(DispDev, &stLcdParam) != MI_SUCCESS)
        {
            DBG_ERR(1905, "MI_DISP_IMPL_GetLcdParam Fail !!!\n");
            return s32Ret;
        }
        stLcdParam.stCsc.eCscMatrix = simple_strtoul(argv[2], NULL, 10);
        stLcdParam.stCsc.u32Contrast = simple_strtoul(argv[3], NULL, 10);
        stLcdParam.stCsc.u32Hue = simple_strtoul(argv[4], NULL, 10);
        stLcdParam.stCsc.u32Luma = simple_strtoul(argv[5], NULL, 10);
        stLcdParam.stCsc.u32Saturation = simple_strtoul(argv[6], NULL, 10);
        stLcdParam.u32Sharpness = simple_strtoul(argv[7], NULL, 10);
        if (MI_DISP_IMPL_SetLcdParam(DispDev, &stLcdParam) != MI_SUCCESS)
        {
            DBG_ERR(1918, "MI_DISP_IMPL_SetLcdParam Fail !!!\n");
            return s32Ret;
        }
        handle.OnPrintOut(handle, "set csc eCscMatrix:%d u32Contrast:%d u32Hue:%d u32Luma:%d u32Saturation:%d u32Sharpness:%d\n",
                          stLcdParam.stCsc.eCscMatrix, stLcdParam.stCsc.u32Contrast, stLcdParam.stCsc.u32Hue,
                          stLcdParam.stCsc.u32Luma, stLcdParam.stCsc.u32Saturation, stLcdParam.u32Sharpness);
    }
    if (pstDevRes->u32Interface & (1 << E_MI_DISP_INTF_VGA))
    {
        if (MI_DISP_IMPL_GetVgaParam(DispDev, &stVgaParam) != MI_SUCCESS)
        {
            DBG_ERR(1934, "MI_DISP_IMPL_GetVgaParam Fail !!!\n");
            return s32Ret;
        }
        stVgaParam.stCsc.eCscMatrix = simple_strtoul(argv[2], NULL, 10);
        stVgaParam.stCsc.u32Contrast = simple_strtoul(argv[3], NULL, 10);
        stVgaParam.stCsc.u32Hue = simple_strtoul(argv[4], NULL, 10);
        stVgaParam.stCsc.u32Luma = simple_strtoul(argv[5], NULL, 10);
        stVgaParam.stCsc.u32Saturation = simple_strtoul(argv[6], NULL, 10);
        stVgaParam.u32Sharpness = simple_strtoul(argv[7], NULL, 10);
        stVgaParam.u32Gain = simple_strtoul(argv[8], NULL, 10);
        if (MI_DISP_IMPL_SetVgaParam(DispDev, &stVgaParam) != MI_SUCCESS)
        {
            DBG_ERR(1948, "MI_DISP_IMPL_SetVgaParam Fail !!!\n");
            return s32Ret;
        }
        handle.OnPrintOut(handle, "set csc eCscMatrix:%d u32Contrast:%d u32Hue:%d u32Luma:%d u32Saturation:%d u32Sharpness:%d u32Gain:%d\n",
                          stVgaParam.stCsc.eCscMatrix, stVgaParam.stCsc.u32Contrast, stVgaParam.stCsc.u32Hue,
                          stVgaParam.stCsc.u32Luma, stVgaParam.stCsc.u32Saturation, stVgaParam.u32Sharpness, stVgaParam.u32Gain);
    }
    s32Ret = MI_SUCCESS;
    return s32Ret;
}

static MI_S32 _MI_DISP_DebugSetColorTempInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DEV DispDev = 0;
    MI_DISP_ColorTemperature_t stColortTempInfo;

    memset(&stColortTempInfo, 0, sizeof(MI_DISP_ColorTemperature_t));
    MI_SYS_BUG_ON(1973, handle.OnPrintOut == NULL);
    if (argc >= 8)
    {
        DispDev = simple_strtoul(argv[1], NULL, 10);
        DISP_CHECK_DEVID(1978, DispDev);
        stColortTempInfo.u16BlueOffset = simple_strtoul(argv[2], NULL, 10);
        stColortTempInfo.u16GreenOffset = simple_strtoul(argv[3], NULL, 10);
        stColortTempInfo.u16RedOffset = simple_strtoul(argv[4], NULL, 10);
        stColortTempInfo.u16BlueColor = simple_strtoul(argv[5], NULL, 10);
        stColortTempInfo.u16GreenColor = simple_strtoul(argv[6], NULL, 10);
        stColortTempInfo.u16RedColor = simple_strtoul(argv[7], NULL, 10);
        handle.OnPrintOut(handle, "Dev %d, BGR offset(%d,%d,%d), BGR Color(%d,%d,%d)!!!\n", DispDev,
                          stColortTempInfo.u16BlueOffset, stColortTempInfo.u16GreenOffset, stColortTempInfo.u16RedOffset,
                          stColortTempInfo.u16BlueColor, stColortTempInfo.u16GreenColor, stColortTempInfo.u16RedColor);
        s32Ret = MI_DISP_IMPL_DeviceSetColorTempeture(DispDev, &stColortTempInfo);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "please set dev[0], BGR-offset[1,2,3], BGR-Color[4,5,6]\n");
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_DebugSetBgColor(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DEV DispDev = 0;
    MI_U32 u32BgColor = 0;
    MI_DISP_DevRes_t *pstDevRes = NULL;

    if (argc < 3)
    {
        DBG_ERR(2010, "1.DeviceID 2.Bgcolor\n");
        return s32Ret;
    }
    DispDev = simple_strtoul(argv[1], NULL, 10);
    u32BgColor = simple_strtoul(argv[2], NULL, 10);
    DISP_CHECK_DEVID(2016, DispDev);
    pstDevRes = DISP_GET_DEVRES(DispDev);
    if (MHAL_DISP_DeviceSetBackGroundColor(pstDevRes->pstDevObj, u32BgColor) != TRUE)
    {
        DBG_ERR(2020, "Hal Set backcolor fail!!!\n");
        return s32Ret;
    }
    pstDevRes->u32BgColor = u32BgColor;
    s32Ret = MI_SUCCESS;
    return s32Ret;
}

static MI_S32 _MI_DISP_DebugStopGetInBuff(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_U32 u32LayerId = 0;
    MI_U32 u32PortId = 0;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    MI_SYS_BUG_ON(2037, handle.OnPrintOut == NULL);
    if (argc >= 4)
    {
        u32LayerId = simple_strtoul(argv[1], NULL, 10);
        u32PortId = simple_strtoul(argv[2], NULL, 10);
        DISP_CHECK_LAYERID(2042, u32LayerId);
        DISP_CHECK_PORTID(2043, u32PortId);
        pstPortRes = DISP_GET_PORTRES(u32LayerId, u32PortId);
        if (!strcmp(argv[3], "ON") && pstPortRes->bStopGetInBuf == FALSE)
        {
            handle.OnPrintOut(handle, "layerid:%d portid:%d bStopGetInBuf:%d\n", u32LayerId, u32PortId, pstPortRes->bStopGetInBuf);
            pstPortRes->bStopGetInBuf = TRUE;
        }
        if (!strcmp(argv[3], "OFF") && pstPortRes->bStopGetInBuf == TRUE)
        {
            handle.OnPrintOut(handle, "layerid:%d portid:%d bStopGetInBuf:%d\n", u32LayerId, u32PortId, pstPortRes->bStopGetInBuf);
            pstPortRes->bStopGetInBuf = FALSE;
        }
        s32Ret = MI_SUCCESS;
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
    }
    return s32Ret;
}

static void _MI_DISP_CheckFramePts(MI_SYS_BufInfo_t *pstBufInfo, MI_U8 LayerID, MI_U8 InPortID)
{
    MI_DISP_PortRes_t *pstPortRes = DISP_GET_PORTRES(LayerID, InPortID);
    stDispCheckFramePts_t *pstCheckFramePts = &pstPortRes->stDispCheckFramePts;

    if (pstCheckFramePts->bCheckFramePts == TRUE)
    {
        pstCheckFramePts->u32CheckFramePtsBufCnt++;
        pstCheckFramePts->u64Pts = pstBufInfo->u64Pts;
        MI_SYS_LOG_IMPL_PrintLog("\033[1;31m[MI DISP PROCFS]:LayerID %d, PortID %d, receive buffer ID = %u, PTS = %lld\n\033[0m", LayerID, InPortID, pstCheckFramePts->u32CheckFramePtsBufCnt, pstCheckFramePts->u64Pts);
    }
}

static MI_S32 _MI_DISP_DebugCheckFramePts(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_U32 u32LayerId = 0;
    MI_U32 u32PortId = 0;
    stDispCheckFramePts_t *pstCheckFramePts = NULL;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    MI_SYS_BUG_ON(2090, handle.OnPrintOut == NULL);
    if (argc >= 4)
    {
        u32LayerId = simple_strtoul(argv[1], NULL, 10);
        u32PortId = simple_strtoul(argv[2], NULL, 10);
        DISP_CHECK_LAYERID(2096, u32LayerId);
        DISP_CHECK_PORTID(2097, u32PortId);
        pstPortRes = DISP_GET_PORTRES(u32LayerId, u32PortId);
        if (pstPortRes->bEnable != TRUE)
        {
            return E_MI_ERR_FAILED;
        }
        pstCheckFramePts = &pstPortRes->stDispCheckFramePts;
        if (!strcmp(argv[3], "ON") && pstCheckFramePts->bCheckFramePts == FALSE)
        {
            pstCheckFramePts->u32CheckFramePtsBufCnt = 0;
            pstCheckFramePts->bCheckFramePts = TRUE;
            handle.OnPrintOut(handle, "LayerID %d PortID %d bCheckFramePts %d \r\n", u32LayerId, u32PortId, pstCheckFramePts->bCheckFramePts);
        }
        else if (!strcmp(argv[3], "OFF") && pstCheckFramePts->bCheckFramePts == TRUE)
        {
            pstCheckFramePts->bCheckFramePts = FALSE;
            handle.OnPrintOut(handle, "LayerID %d PortID %d bCheckFramePts %d \r\n", u32LayerId, u32PortId, pstCheckFramePts->bCheckFramePts);
        }
        s32Ret = MI_SUCCESS;
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
    }
    return s32Ret;
}

static void _MI_DISP_DumpFrame(MI_SYS_BufInfo_t *pstBufInfo, MI_U8 LayerID, MI_U8 InPortID)
{
    MI_S8 s8FilePath[128];
    MI_U8 *pu8DumpRootPath = NULL;
    char *dst_buf = NULL;
    MI_U32 u32BufSize = 0;
    FILE_HANDLE hFileHandle = NULL;
    MI_DISP_PortRes_t *pstPortRes = NULL;
    mm_segment_t fs = get_fs();

    pstPortRes = DISP_GET_PORTRES(LayerID, InPortID);
    if (!pstPortRes->bDumpFrame || pstBufInfo->eBufType != E_MI_SYS_BUFDATA_FRAME)
    {
        return;
    }
    pu8DumpRootPath = pstPortRes->pu8DumpFramePath;
    pstPortRes->bDumpFrame = FALSE;
    sprintf(s8FilePath, "%s/dump_disp_layer%d_inport%d_frame.yuv", pu8DumpRootPath, LayerID, InPortID);
    hFileHandle = open_yuv_file(s8FilePath, 1);
    if (!hFileHandle)
    {
        DISP_PRINT_GREEN("disp dumpframe open file failed\n");
        return;
    }
    DISP_PRINT_GREEN("dumpframe(width:%d height:%d stride:%d) to %s\n", pstBufInfo->stFrameData.u16Width, pstBufInfo->stFrameData.u16Height, pstBufInfo->stFrameData.u32Stride[0], s8FilePath);
    if (pstBufInfo->stFrameData.ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV && pstBufInfo->stFrameData.ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        DISP_PRINT_GREEN("%s:%d ePixelFormat %d not support!\n", __FUNCTION__, 2160, pstBufInfo->stFrameData.ePixelFormat);
        goto EXIT;
    }
    u32BufSize = pstBufInfo->stFrameData.u32BufSize;
    dst_buf = mi_sys_Vmap(pstBufInfo->stFrameData.phyAddr[0], u32BufSize, FALSE);
    if (dst_buf)
    {
        set_fs(KERNEL_DS);
        if (u32BufSize != vfs_write(hFileHandle, dst_buf, u32BufSize, &hFileHandle->f_pos))
        {
            DISP_PRINT_GREEN("write file failed\n");
        }
        else
        {
            DISP_PRINT_GREEN("dump frame buff(width:%d height:%d stride:%d) success\n", pstBufInfo->stFrameData.u16Width, pstBufInfo->stFrameData.u16Height, pstBufInfo->stFrameData.u32Stride[0]);
        }
        set_fs(fs);
        mi_sys_UnVmap(dst_buf);
    }

EXIT:
    close_yuv_file(hFileHandle);
}

static MI_S32 _MI_DISP_DebugDumpFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_U32 u32LayerId = 0;
    MI_U32 u32PortId = 0;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    MI_SYS_BUG_ON(2191, handle.OnPrintOut == NULL);
    if (argc >= 4)
    {
        u32LayerId = simple_strtoul(argv[1], NULL, 10);
        u32PortId = simple_strtoul(argv[2], NULL, 10);
        DISP_CHECK_LAYERID(2199, u32LayerId);
        DISP_CHECK_PORTID(2200, u32PortId);
        pstPortRes = DISP_GET_PORTRES(u32LayerId, u32PortId);
        if (strlen(argv[3]) >= sizeof(pstPortRes->pu8DumpFramePath))
        {
            handle.OnPrintOut(handle, "The path is too long, at most %d characters.\n", sizeof(pstPortRes->pu8DumpFramePath) - 1);
            return s32Ret;
        }
        strcpy(pstPortRes->pu8DumpFramePath, argv[3]);
        pstPortRes->bDumpFrame = TRUE;
        handle.OnPrintOut(handle, "dumpframe layerid:%d portid:%d\n", u32LayerId, u32PortId);
        s32Ret = MI_SUCCESS;
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_DebugSetRotateMode(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_U32 u32LayerId = 0;
    MI_DISP_RotateConfig_t stRotateConfig;

    MI_SYS_BUG_ON(2221, handle.OnPrintOut == NULL);
    if (argc >= 3)
    {
        u32LayerId = simple_strtoul(argv[1], NULL, 10);
        DISP_CHECK_LAYERID(2225, u32LayerId);
        switch (simple_strtoul(argv[2], NULL, 10))
        {
            case 0:
                stRotateConfig.eRotateMode = E_MI_DISP_ROTATE_NONE;
                break;
            case 1:
                stRotateConfig.eRotateMode = E_MI_DISP_ROTATE_90;
                break;
            case 2:
                stRotateConfig.eRotateMode = E_MI_DISP_ROTATE_270;
                break;
            case 3:
                stRotateConfig.eRotateMode = E_MI_DISP_ROTATE_180;
                break;
            default:
                stRotateConfig.eRotateMode = E_MI_DISP_ROTATE_NONE;
                break;
        }
        if (MI_DISP_IMPL_SetVideoLayerRotateMode(u32LayerId, &stRotateConfig) != MI_SUCCESS)
        {
            handle.OnPrintOut(handle, "layer:%d setrotatemode failed\n", u32LayerId);
        }
        else
        {
            handle.OnPrintOut(handle, "layer:%d setrotatemode:%d\n", u32LayerId, stRotateConfig.eRotateMode);
            s32Ret = MI_SUCCESS;
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_DebugSetInputPortCrop(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_U32 u32LayerId = 0;
    MI_U32 u32PortId = 0;
    MI_DISP_VidWinRect_t stCropWin;

    MI_SYS_BUG_ON(2266, handle.OnPrintOut == NULL);
    if (argc >= 7)
    {
        u32LayerId = simple_strtoul(argv[1], NULL, 10);
        u32PortId = simple_strtoul(argv[2], NULL, 10);
        DISP_CHECK_LAYERID(2271, u32LayerId);
        DISP_CHECK_PORTID(2272, u32PortId);
        stCropWin.u16X = simple_strtoul(argv[3], NULL, 10);
        stCropWin.u16Y = simple_strtoul(argv[4], NULL, 10);
        stCropWin.u16Width = simple_strtoul(argv[5], NULL, 10);
        stCropWin.u16Height = simple_strtoul(argv[6], NULL, 10);
        if (MI_DISP_IMPL_SetZoomInWindow(u32LayerId, u32PortId, &stCropWin) != MI_SUCCESS)
        {
            handle.OnPrintOut(handle, "layer:%d port:%d setcropwin failed\n", u32LayerId, u32PortId);
        }
        else
        {
            handle.OnPrintOut(handle, "layer:%d port:%d setcropwin:(%d,%d,%d,%d)\n", u32LayerId, u32PortId, stCropWin.u16X, stCropWin.u16Y, stCropWin.u16Width, stCropWin.u16Height);
            s32Ret = MI_SUCCESS;
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_DebugHideInputPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_U32 u32LayerId = 0;
    MI_U32 u32PortId = 0;

    MI_SYS_BUG_ON(2302, handle.OnPrintOut == NULL);
    if (argc >= 3)
    {
        u32LayerId = simple_strtoul(argv[1], NULL, 10);
        u32PortId = simple_strtoul(argv[2], NULL, 10);
        DISP_CHECK_LAYERID(2307, u32LayerId);
        DISP_CHECK_PORTID(2308, u32PortId);
        s32Ret = MI_DISP_IMPL_HideInputPort(u32LayerId, u32PortId);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_DebugShowInputPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_U32 u32LayerId = 0;
    MI_U32 u32PortId = 0;

    MI_SYS_BUG_ON(2328, handle.OnPrintOut == NULL);
    if (argc >= 3)
    {
        u32LayerId = simple_strtoul(argv[1], NULL, 10);
        u32PortId = simple_strtoul(argv[2], NULL, 10);
        DISP_CHECK_LAYERID(2333, u32LayerId);
        DISP_CHECK_PORTID(2334, u32PortId);
        s32Ret = MI_DISP_IMPL_ShowInputPort(u32LayerId, u32PortId);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
    }
    return s32Ret;
}
static MI_S32 _MI_DISP_DebugPauseInputPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_U32 u32LayerId = 0;
    MI_U32 u32PortId = 0;

    MI_SYS_BUG_ON(2354, handle.OnPrintOut == NULL);
    if (argc >= 3)
    {
        u32LayerId = simple_strtoul(argv[1], NULL, 10);
        u32PortId = simple_strtoul(argv[2], NULL, 10);
        DISP_CHECK_LAYERID(2359, u32LayerId);
        DISP_CHECK_PORTID(2360, u32PortId);
        s32Ret = MI_DISP_IMPL_PauseInputPort(u32LayerId, u32PortId);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_DebugResumeInputPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_U32 u32LayerId = 0;
    MI_U32 u32PortId = 0;

    MI_SYS_BUG_ON(2380, handle.OnPrintOut == NULL);
    if (argc >= 3)
    {
        u32LayerId = simple_strtoul(argv[1], NULL, 10);
        u32PortId = simple_strtoul(argv[2], NULL, 10);
        DISP_CHECK_LAYERID(2385, u32LayerId);
        DISP_CHECK_PORTID(2386, u32PortId);
        s32Ret = MI_DISP_IMPL_ResumeInputPort(u32LayerId, u32PortId);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_DebugStepInputPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_U32 u32LayerId = 0;
    MI_U32 u32PortId = 0;

    MI_SYS_BUG_ON(2406, handle.OnPrintOut == NULL);
    if (argc >= 3)
    {
        u32LayerId = simple_strtoul(argv[1], NULL, 10);
        u32PortId = simple_strtoul(argv[2], NULL, 10);
        DISP_CHECK_LAYERID(2411, u32LayerId);
        DISP_CHECK_PORTID(2412, u32PortId);
        s32Ret = MI_DISP_IMPL_StepInputPort(u32LayerId, u32PortId);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_DebugClearInputPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_U32 u32LayerId = 0;
    MI_U32 u32PortId = 0;

    MI_SYS_BUG_ON(2433, handle.OnPrintOut == NULL);
    if (argc >= 3)
    {
        u32LayerId = simple_strtoul(argv[1], NULL, 10);
        u32PortId = simple_strtoul(argv[2], NULL, 10);
        DISP_CHECK_LAYERID(2438, u32LayerId);
        DISP_CHECK_PORTID(2439, u32PortId);
        handle.OnPrintOut(handle, "clear buff layerid:%d portid:%d\n", u32LayerId, u32PortId);
        s32Ret = MI_DISP_IMPL_ClearInputPortBuffer(u32LayerId, u32PortId, TRUE, TRUE);
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_DebugSetInputPortSyncMode(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_U32 u32LayerId = 0;
    MI_U32 u32PortId = 0;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    MI_SYS_BUG_ON(2450, handle.OnPrintOut == NULL);
    if (argc < 4)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return s32Ret;
    }
    u32LayerId = simple_strtoul(argv[1], NULL, 10);
    u32PortId = simple_strtoul(argv[2], NULL, 10);
    DISP_CHECK_LAYERID(2739, u32LayerId);
    DISP_CHECK_PORTID(2740, u32PortId);
    pstPortRes = DISP_GET_PORTRES(u32LayerId, u32PortId);
    pstPortRes->eSyncMode = !strcmp(argv[3], "1") ? E_MI_DISP_SYNC_MODE_CHECK_PTS : E_MI_DISP_SYNC_MODE_FREE_RUN;
    handle.OnPrintOut(handle, "layer[%d] port[%d] sync mode[%s]\n", u32LayerId, u32PortId, DISP_SYNCMODE_NAME(pstPortRes->eSyncMode));
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_DebugTraceOnOff(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_SYS_BUG_ON(2465, handle.OnPrintOut == NULL);
    if (argc < 2)
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        return E_MI_ERR_FAILED;
    }
    gbDispDebugOn = !strcasecmp(argv[1], "on") || !strcmp(argv[1], "1");
    handle.OnPrintOut(handle, "disp debug:%s\n", gbDispDebugOn ? "on" : "off");
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    handle.OnPrintOut(handle, "CatModuleInfo: cat /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    handle.OnPrintOut(handle, "GetCapFrame: echo getcapframe [devid] [layerid] [path] > /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    handle.OnPrintOut(handle, "CheckFramePts: echo checkframepts [layeid] [portid] [ON/OFF] > /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    handle.OnPrintOut(handle, "Dumpframe: echo dumpframe [layerid] [portid] [path] > /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    handle.OnPrintOut(handle, "StopGetBuff: echo stopgetbuff [layerid] [portid] [ON/OFF] > /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    handle.OnPrintOut(handle, "SetBgcolor: echo bgcolor [devid] [value] > /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    handle.OnPrintOut(handle, "SetCsc: echo csc [devid] [CscMatrix] [Contrast] [Hue] [Luma] [Saturation] [Sharpness] [Gain] > /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    handle.OnPrintOut(handle, "setcolortemp: echo colortemp [devid] [BlueOffset] [GreenOffset] [RedOffset] [BlueColor] [GreenColor] [RedColor] > /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    handle.OnPrintOut(handle, "setrotatemode: echo rotate [layerid] [0/1/2/3: none/90/270/180] > /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    handle.OnPrintOut(handle, "setcrop: echo crop [layerid] [portid] [x] [y] [width] [height] > /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    handle.OnPrintOut(handle, "hideport: echo hide [layerid] [portid] > /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    handle.OnPrintOut(handle, "showport: echo show [layerid] [portid] > /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    handle.OnPrintOut(handle, "pauseport: echo pause [layerid] [portid] > /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    handle.OnPrintOut(handle, "resumeport: echo resume [layerid] [portid] > /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    handle.OnPrintOut(handle, "stepport: echo step [layerid] [portid] > /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    handle.OnPrintOut(handle, "clearport: echo clear [layerid] [portid] > /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    handle.OnPrintOut(handle, "syncmode: echo syncmode [layerid] [portid] [0:free run/1:check pts] > /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    handle.OnPrintOut(handle, "debug: echo debug [on/off] > /proc/mi_modules/mi_disp/mi_disp%d\n", u32DevId);
    return MI_SUCCESS;
}

static irqreturn_t _MI_DISP_DevISR(int eIntNum, void *pstDevParam)
{
    MI_DISP_DevRes_t *pstDevRes = (MI_DISP_DevRes_t *)pstDevParam;
    MHAL_DISP_IRQFlag_t stDevIrqFlag;

    if (!pstDevRes)
    {
        DBG_ERR(2486, "NULL Pointer: dev_id!!!\n");
        return IRQ_HANDLED;
    }
    MHAL_DISP_GetDevIrqFlag(pstDevRes->pstDevObj, &stDevIrqFlag);
    if (!MHAL_DISP_ClearDevInterrupt(pstDevRes->pstDevObj, &stDevIrqFlag))
    {
        DBG_ERR(2495, "[%s %d] Clear Dev Int Fail!!!!\n", __FUNCTION__, 2495);
        return IRQ_HANDLED;
    }
    if (stDevIrqFlag.u32IrqMask & stDevIrqFlag.u32IrqFlag)
    {
        CamOsTimespec_t stNow;

        pstDevRes->u32ISRNum++;
        CamOsGetTimeOfDay(&stNow);
        pstDevRes->u64LastIntTimeStamp = pstDevRes->u64CurrentIntTimeStamp;
        pstDevRes->u64CurrentIntTimeStamp = DISP_TIME_US(stNow);
        if (pstDevRes->hDevSysHandle)
        {
            mi_sys_NotifyWakeupISREvent(pstDevRes->hDevSysHandle, pstDevRes->stDevPassRes.u8PassId);
        }
    }
    else
    {
        DISP_TRACE(2504, "irq flag:%x mask:%x\n", stDevIrqFlag.u32IrqFlag, stDevIrqFlag.u32IrqMask);
    }
    return IRQ_HANDLED;
}

static MI_S32 _MI_DISP_CreateDevice(MI_U8 u8DevId)
{
    MI_S32 s32IrqRet = 0;
    MI_U32 u32LayerID = 0;
    mi_sys_ModuleDevInfo_t stModInfo;
    MI_DISP_DevRes_t *pstDevRes = NULL;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_DevPassRes_t *pstDevPassRes = NULL;
    MI_S32 s32Ret = MI_SUCCESS;
    mi_sys_ModuleDevProcfsOps_t stModuleProcfsOps;

    DBG_ENTER_ARG(2524, "create disp dev:%d\n", u8DevId);
    gstDispHalAlloc.free = _MI_DISP_IMPL_MiSysFree;
    gstDispHalAlloc.alloc = _MI_DISP_IMPL_MiSysAlloc;
    pstDevRes = DISP_GET_DEVRES(u8DevId);
    if (pstDevRes->bInit)
    {
        DBG_WRN(2532, "Already Initialized\n");
        return s32Ret;
    }
    memset(pstDevRes, 0, sizeof(MI_DISP_DevRes_t));
    _MI_DISP_InitVar();
    pstDevRes->bInit = TRUE;
    pstDevRes->u8DevId = u8DevId;
    INIT_LIST_HEAD(&pstDevRes->stBindedLayer);
    pstDevPassRes = &pstDevRes->stDevPassRes;
    pstDevPassRes->pstDevRes = pstDevRes;
    pstDevPassRes->u8PassId = 0;
    pstDevPassRes->stDevPassOpsInfo.reject_cmdq = TRUE;
    pstDevPassRes->stDevPassOpsInfo.force_accept_multi_inputtsk_count = MI_DISP_DEV_CHN_NUM * 3;
    pstDevPassRes->stDevPassOpsInfo.OnPreProcessInputTask = _MI_DISP_OnPreProcessInputTask;
    pstDevPassRes->stDevPassOpsInfo.EnqueueInputTask = _MI_DISP_EnqueueInputTask;
    pstDevPassRes->stDevPassOpsInfo.BarrierInputTask = _MI_DISP_BarrierInputTask;
    pstDevPassRes->stDevPassOpsInfo.CheckInputTaskStatus = _MI_DISP_CheckInputTaskStatus;
    pstDevPassRes->stDevPassOpsInfo.DequeueInputTask = _MI_DISP_DequeueInputTask;
    pstDevPassRes->stDevPassOpsInfo.CheckOutputTaskStatus = _MI_DISP_CheckOutputTaskStatus;
    pstDevPassRes->stDevPassOpsInfo.DequeueOutputTask = _MI_DISP_DequeueOutputTask;
    pstDevPassRes->stDevPassOpsInfo.OnGetInputPortBindCapability = _MI_DISP_OnGetInputPortBindCapability;
    pstDevPassRes->stDevPassOpsInfo.OnGetOutputPortBindCapability = _MI_DISP_OnGetOutputPortBindCapability;
    pstDevPassRes->stDevPassOpsInfo.OnBindInputPort = _MI_DISP_OnBindInputPort;
    pstDevPassRes->stDevPassOpsInfo.OnUnBindInputPort = _MI_DISP_OnUnBindInputPort;
    pstDevPassRes->stDevPassOpsInfo.OnBindOutputPort = _MI_DISP_OnBindOutputPort;
    pstDevPassRes->stDevPassOpsInfo.OnUnBindOutputPort = _MI_DISP_OnUnBindOutputPort;
    memset(&stModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    stModInfo.eModuleId = E_MI_MODULE_ID_DISP;
    stModInfo.u32DevId = u8DevId;
    stModInfo.u32DevInputPortNum = 1;
    stModInfo.u32DevOutputPortNum = 0;
    stModInfo.u32DevChnNum = MI_DISP_DEV_CHN_NUM;
    stModInfo.u32DevPassNum = MI_DISP_DEV_PASS_NUM;
    stModInfo.u32ThreadPriority = thread_priority;
    memcpy(&stModInfo.astDevPassOps[0], &pstDevPassRes->stDevPassOpsInfo, sizeof(mi_sys_DevPassOpsInfo_t));
    memset(&stModuleProcfsOps, 0, sizeof(mi_sys_ModuleDevProcfsOps_t));
    stModuleProcfsOps.OnDumpDevAttr = _MI_DISP_OnDumpDevAttr;
    stModuleProcfsOps.OnDumpChannelAttr = _MI_DISP_OnDumpChannelAttr;
    stModuleProcfsOps.OnDumpInputPortAttr = _MI_DISP_OnDumpInputPortAttr;
    stModuleProcfsOps.OnDumpOutPortAttr = _MI_DISP_OnDumpOutPortAttr;
    stModuleProcfsOps.OnHelp = _MI_DISP_OnHelp;
    pstDevRes->hDevSysHandle = mi_sys_RegisterDev(&stModInfo, pstDevRes, &stModuleProcfsOps, MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
    if (!pstDevRes->hDevSysHandle)
    {
        DBG_ERR(2591, "Fail to register dev[%d].", u8DevId);
        return E_MI_ERR_INVALID_DEVID;
    }
    {
        MI_S32 (*pfnSetFrcCallback)(MI_SYS_DRV_HANDLE, MI_S32, mi_sys_OnCusFrcChanged) = symbol_get(mi_sys_SetCusFrcChangedCallback);

        if (pfnSetFrcCallback)
        {
            pfnSetFrcCallback(pstDevRes->hDevSysHandle, 0, _MI_DISP_OnCusFrcChanged);
            symbol_put(mi_sys_SetCusFrcChangedCallback);
        }
    }
    mi_sys_RegistCommand("getcapframe", 3, _MI_DISP_DebugGetScreenFrame, pstDevRes->hDevSysHandle);
    mi_sys_RegistCommand("checkframepts", 3, _MI_DISP_DebugCheckFramePts, pstDevRes->hDevSysHandle);
    mi_sys_RegistCommand("dumpframe", 3, _MI_DISP_DebugDumpFrame, pstDevRes->hDevSysHandle);
    mi_sys_RegistCommand("stopgetbuff", 3, _MI_DISP_DebugStopGetInBuff, pstDevRes->hDevSysHandle);
    mi_sys_RegistCommand("bgcolor", 2, _MI_DISP_DebugSetBgColor, pstDevRes->hDevSysHandle);
    mi_sys_RegistCommand("csc", 8, _MI_DISP_DebugSetCsc, pstDevRes->hDevSysHandle);
    mi_sys_RegistCommand("colortemp", 7, _MI_DISP_DebugSetColorTempInfo, pstDevRes->hDevSysHandle);
    mi_sys_RegistCommand("rotate", 2, _MI_DISP_DebugSetRotateMode, pstDevRes->hDevSysHandle);
    mi_sys_RegistCommand("crop", 6, _MI_DISP_DebugSetInputPortCrop, pstDevRes->hDevSysHandle);
    mi_sys_RegistCommand("hide", 2, _MI_DISP_DebugHideInputPort, pstDevRes->hDevSysHandle);
    mi_sys_RegistCommand("show", 2, _MI_DISP_DebugShowInputPort, pstDevRes->hDevSysHandle);
    mi_sys_RegistCommand("pause", 2, _MI_DISP_DebugPauseInputPort, pstDevRes->hDevSysHandle);
    mi_sys_RegistCommand("resume", 2, _MI_DISP_DebugResumeInputPort, pstDevRes->hDevSysHandle);
    mi_sys_RegistCommand("step", 2, _MI_DISP_DebugStepInputPort, pstDevRes->hDevSysHandle);
    mi_sys_RegistCommand("clear", 2, _MI_DISP_DebugClearInputPort, pstDevRes->hDevSysHandle);
    mi_sys_RegistCommand("syncmode", 3, _MI_DISP_DebugSetInputPortSyncMode, pstDevRes->hDevSysHandle);
    mi_sys_RegistCommand("debug", 1, _MI_DISP_DebugTraceOnOff, pstDevRes->hDevSysHandle);
    pstDevRes->u32MaxChnNum = stModInfo.u32DevChnNum;
    _MI_DISP_ConfigInit();
    if (MHAL_DISP_DeviceCreateInstance(&gstDispHalAlloc, u8DevId, &pstDevRes->pstDevObj) != TRUE)
    {
        DBG_ERR(2621, "Dev%d Create Instance fail!!!\n", u8DevId);
        return E_MI_ERR_INVALID_DEVID;
    }
    if (MHAL_DISP_GetDevIrq(pstDevRes->pstDevObj, &pstDevRes->u32DevIrq) == TRUE)
    {
        s32IrqRet = request_irq(pstDevRes->u32DevIrq, _MI_DISP_DevISR, IRQF_SHARED | IRQF_ONESHOT, "mi_disp_isr", pstDevRes);
        if (s32IrqRet != 0)
        {
            DBG_ERR(2630, "request_irq failed. u32DevIrq = %u, s32IrqRet = %d.\n\n ", pstDevRes->u32DevIrq, s32IrqRet);
        }
        else
        {
            if (MHAL_DISP_EnableDevIrq(pstDevRes->pstDevObj, pstDevRes->u32DevIrq, TRUE) == TRUE)
            {
                pstDevRes->bIrqEnabled = TRUE;
            }
            else
            {
                DBG_ERR(2640, "MHAL_DISP_EnableDevIrq Fail! u32DevIrq = %u.\n", pstDevRes->u32DevIrq);
                free_irq(pstDevRes->u32DevIrq, pstDevRes);
            }
        }
        DBG_INFO(2644, "[%s %d] Irq = %d \n", __FUNCTION__, 2644, pstDevRes->u32DevIrq);
    }
    else
    {
        DBG_ERR(2648, "DISP GET IQR FAIL\n");
    }
    for (u32LayerID = 0; u32LayerID < MI_DISP_LAYER_NUM; u32LayerID++)
    {
        pstLayerRes = DISP_GET_LAYERRES(u32LayerID);
        memset(pstLayerRes, 0, sizeof(MI_DISP_LayerRes_t));
        if (!pstLayerRes->bCreate)
        {
            if (MHAL_DISP_VideoLayerCreateInstance(&gstDispHalAlloc, u32LayerID, &pstLayerRes->apLayerObjs) != TRUE)
            {
                DBG_ERR(2660, "Layer%d Create Instance fail!!!\n", u32LayerID);
            }
            else
            {
                pstLayerRes->u8LayerID = u32LayerID;
                pstLayerRes->bCreate = TRUE;
            }
        }
        else
        {
            DBG_INFO(2668, "Layer%d alreday Created\n", u32LayerID);
        }
    }
    return s32Ret;
}

static MI_S32 _MI_DISP_DestroyDevice(MI_U8 u8DevId)
{
    MI_DISP_DevRes_t *pstDevRes = NULL;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_PortRes_t *pstPortRes = NULL;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32LayerID = 0;
    MI_U8 u8PortCount = 0;

    pstDevRes = DISP_GET_DEVRES(u8DevId);
    DBG_INFO(2688, "destroy disp device:%d\n", u8DevId);
    if (pstDevRes->hDevSysHandle && pstDevRes->bInit)
    {
        pstDevRes->bInit = FALSE;
        MHAL_DISP_DeviceEnable(pstDevRes->pstDevObj, FALSE);
        /* The handler uses the device that mi_sys_UnRegisterDev() frees. */
        if (pstDevRes->bIrqEnabled == TRUE)
        {
            if (MHAL_DISP_EnableDevIrq(pstDevRes->pstDevObj, pstDevRes->u32DevIrq, FALSE) != TRUE)
            {
                DBG_ERR(2709, "MHAL_DISP_DisableDevIrq Fail!u32DevIrq = %u.\n", pstDevRes->u32DevIrq);
            }
            free_irq(pstDevRes->u32DevIrq, pstDevRes);
            pstDevRes->bIrqEnabled = FALSE;
        }
        s32Ret = mi_sys_UnRegisterDev(pstDevRes->hDevSysHandle);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(2695, "mi_sys_UnRegisterDev:%d %x\n", u8DevId, s32Ret);
            s32Ret = MI_ERR_DISP_INVALID_DEVID;
        }
        else
        {
            pstDevRes->hDevSysHandle = NULL;
            DBG_INFO(2700, "mi_sys_UnRegisterDev:%d success\n", u8DevId);
        }
        if (pstDevRes->pstDevObj)
        {
            if (MHAL_DISP_DeviceDestroyInstance(pstDevRes->pstDevObj) != TRUE)
            {
                DBG_ERR(2718, "MHAL_DISP_DeviceDestroyInstance:%d failed\n", u8DevId);
                s32Ret = E_MI_ERR_INVALID_DEVID;
            }
            else
            {
                pstDevRes->pstDevObj = NULL;
            }
        }
        for (u32LayerID = 0; u32LayerID < MI_DISP_LAYER_NUM; u32LayerID++)
        {
            pstLayerRes = DISP_GET_LAYERRES(u32LayerID);
            if (pstLayerRes->stRotateConfig.eRotateMode != E_MI_DISP_ROTATE_NONE)
            {
                MHAL_DISP_RotateConfig_t stMhalRotateConfig;

                pstPortRes = DISP_GET_PORTRES(u32LayerID, 0);
                stMhalRotateConfig.enRotate = DISP_CONV_ROTATE(E_MI_DISP_ROTATE_NONE);
                if (pstPortRes->apInputObjs)
                {
                    if (MHAL_DISP_InputPortRotate(pstPortRes->apInputObjs, &stMhalRotateConfig) == TRUE)
                    {
                        pstLayerRes->stRotateConfig.eRotateMode = E_MI_DISP_ROTATE_NONE;
                    }
                }
            }
            for (u8PortCount = 0; u8PortCount < MI_DISP_INPUTPORT_NUM; u8PortCount++)
            {
                pstPortRes = DISP_GET_PORTRES(u32LayerID, u8PortCount);
                if (pstPortRes->apInputObjs)
                {
                    MHAL_DISP_InputPortDestroyInstance(pstPortRes->apInputObjs);
                }
                memset(pstPortRes, 0, sizeof(MI_DISP_PortRes_t));
            }
            if (pstLayerRes->apLayerObjs)
            {
                if (MHAL_DISP_VideoLayerDestoryInstance(pstLayerRes->apLayerObjs) != TRUE)
                {
                    DBG_ERR(2748, "MHAL_DISP_DeviceDestroyInstance:%d failed\n", u32LayerID);
                    s32Ret = E_MI_ERR_INVALID_DEVID;
                }
                else
                {
                    pstLayerRes->apLayerObjs = NULL;
                }
            }
            _MI_DISP_RotateBufFree(pstLayerRes);
            memset(pstLayerRes, 0, sizeof(MI_DISP_LayerRes_t));
        }
        memset(pstDevRes, 0, sizeof(MI_DISP_DevRes_t));
    }
    else
    {
        DBG_INFO(2759, "disp:%d is not registered or inited\n", u8DevId);
    }
    {
        MI_BOOL bMmuMma = FALSE;

        mi_sys_IsMmuMma(&bMmuMma);
        if (bMmuMma)
        {
            MDrv_MMU_RemoveClientId(DISP_MMU_ROT0_R);
            MDrv_MMU_RemoveClientId(DISP_MMU_ROT0_W);
            MDrv_MMU_RemoveClientId(DISP_MMU_ROT1_R);
            MDrv_MMU_RemoveClientId(DISP_MMU_ROT1_W);
            MDrv_MMU_RemoveClientId(DISP_MMU_LAYER1_0);
            MDrv_MMU_RemoveClientId(DISP_MMU_LAYER1_1);
            MDrv_MMU_RemoveClientId(DISP_MMU_LAYER0_0);
            MDrv_MMU_RemoveClientId(DISP_MMU_LAYER0_0);
        }
    }
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_Init(void)
{
    MI_U8 i = 0;
    MI_S32 s32Ret = MI_SUCCESS;

    if (_stModRes.bInit)
    {
        DBG_INFO(2788, "Already Initialized.\n");
        return s32Ret;
    }
    for (i = 0; i < MI_DISP_DEV_NUM; i++)
    {
        s32Ret = _MI_DISP_CreateDevice(i);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(2796, "create device failed !!!\n");
            return s32Ret;
        }
    }
    _stModRes.bInit = TRUE;
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_DeInit(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 i = 0;

    DBG_ENTER(2811);
    for (i = 0; i < MI_DISP_DEV_NUM; i++)
    {
        s32Ret = _MI_DISP_DestroyDevice(i);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(2818, "Unable to destroy DEV%d.\n", i);
        }
    }
    _stModRes.bInit = FALSE;
    if (s32Ret == MI_SUCCESS)
    {
        DBG_EXIT_OK(2824);
    }
    else
    {
        DBG_EXIT_ERR(2826, "err:0x%X\n", s32Ret);
    }
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_Enable(MI_DISP_DEV DispDev)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DevRes_t *pstDevRes = NULL;

    DBG_ENTER_ARG(2837, "Enable Display Dev %d !\n", DispDev);
    DISP_CHECK_DEVID(2838, DispDev);
    down(&MI_DISP_globalVarSem);
    pstDevRes = DISP_GET_DEVRES(DispDev);
    if (MHAL_DISP_DeviceEnable(pstDevRes->pstDevObj, TRUE) != TRUE)
    {
        DBG_ERR(2843, "Hal Enable Display Dev Fail!!!\n");
        goto EXIT;
    }
    pstDevRes->bDISPEnabled = TRUE;
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(2849);

EXIT:
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_Disable(MI_DISP_DEV DispDev)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DevRes_t *pstDevRes = NULL;

    DBG_ENTER_ARG(2862, "Disable Display Dev %d !\n", DispDev);
    DISP_CHECK_DEVID(2863, DispDev);
    down(&MI_DISP_globalVarSem);
    pstDevRes = DISP_GET_DEVRES(DispDev);
    if (MHAL_DISP_DeviceEnable(pstDevRes->pstDevObj, FALSE) != TRUE)
    {
        DBG_ERR(2868, "Hal Disable Display Dev Fail!!!\n");
        goto EXIT;
    }
    pstDevRes->bDISPEnabled = FALSE;
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(2873);

EXIT:
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetPubAttr(MI_DISP_DEV DispDev, const MI_DISP_PubAttr_t *pstPubAttr)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MHAL_DISP_DeviceTimingInfo_t stHalDevTimingInfo;
    MHAL_DISP_SyncInfo_t stHalDispSyncInfo;
    MHAL_DISP_TimeZoneConfig_t stHalTimeZoneCfg;
    MI_U32 u32HalDevice = 0;
    MI_U32 u32OutInterface = 0;
    MI_U32 u32VsyncInterval = 0;
    MI_DISP_DevRes_t *pstDevRes = NULL;

    DBG_ENTER_ARG(2895, "disp set pubattr dev[%d]\n", DispDev);
    DBG_INFO(2899, "u32BgColor:%d Interface:%d OutputTiming:%d\n", pstPubAttr->u32BgColor, pstPubAttr->eIntfType, pstPubAttr->eIntfSync);
    DBG_INFO(2902, "SyncInfo bSynm:%d bIop:%d u8Intfb:%d u16Vact:%d \n", pstPubAttr->stSyncInfo.bSynm, pstPubAttr->stSyncInfo.bIop, pstPubAttr->stSyncInfo.u8Intfb, pstPubAttr->stSyncInfo.u16Vact);
    DBG_INFO(2905, "SyncInfo u16Vbb:%d u16Vfb:%d u16Hact:%d u16Hbb:%d \n", pstPubAttr->stSyncInfo.u16Vbb, pstPubAttr->stSyncInfo.u16Vfb, pstPubAttr->stSyncInfo.u16Hact, pstPubAttr->stSyncInfo.u16Hbb);
    DBG_INFO(2908, "SyncInfo u16Hfb:%d u16Hmid:%d u16Bvact:%d u16Bvbb:%d \n", pstPubAttr->stSyncInfo.u16Hfb, pstPubAttr->stSyncInfo.u16Hmid, pstPubAttr->stSyncInfo.u16Bvact, pstPubAttr->stSyncInfo.u16Bvbb);
    DBG_INFO(2911, "SyncInfo u16Bvfb:%d u16Hpw:%d u16Vpw:%d bIdv:%d \n", pstPubAttr->stSyncInfo.u16Bvfb, pstPubAttr->stSyncInfo.u16Hpw, pstPubAttr->stSyncInfo.u16Vpw, pstPubAttr->stSyncInfo.bIdv);
    DBG_INFO(2914, "SyncInfo bIhs:%d bIvs:%d u32FrameRate:%d \n", pstPubAttr->stSyncInfo.bIhs, pstPubAttr->stSyncInfo.bIvs, pstPubAttr->stSyncInfo.u32FrameRate);
    DISP_CHECK_DEVID(2916, DispDev);
    DISP_CHECK_POINTER(2917, pstPubAttr);
    down(&MI_DISP_globalVarSem);
    pstDevRes = DISP_GET_DEVRES(DispDev);
    if (MHAL_DISP_DeviceSetBackGroundColor(pstDevRes->pstDevObj, pstPubAttr->u32BgColor) != TRUE)
    {
        DBG_ERR(2923, "Hal Set backcolor fail!!!\n");
        goto EXIT;
    }
    pstDevRes->u32BgColor = pstPubAttr->u32BgColor;
    switch (pstPubAttr->eIntfType)
    {
        case E_MI_DISP_INTF_HDMI:
            u32HalDevice = DISP_HAL_INTF_HDMI;
            break;
        case E_MI_DISP_INTF_CVBS:
            u32HalDevice = DISP_HAL_INTF_CVBS;
            break;
        case E_MI_DISP_INTF_VGA:
            u32HalDevice = DISP_HAL_INTF_VGA;
            break;
        case E_MI_DISP_INTF_YPBPR:
            u32HalDevice = DISP_HAL_INTF_YPBPR;
            break;
        case E_MI_DISP_INTF_LCD:
            u32HalDevice = DISP_HAL_INTF_LCD;
            break;
        default:
            u32HalDevice = DISP_HAL_INTF_HDMI;
            break;
    }
    if ((pstDevRes->u32Interface & (1 << E_MI_DISP_INTF_HDMI)) && pstPubAttr->eIntfType == E_MI_DISP_INTF_VGA)
    {
        u32OutInterface = DISP_HAL_INTF_HDMI | DISP_HAL_INTF_VGA;
    }
    else if ((pstDevRes->u32Interface & (1 << E_MI_DISP_INTF_VGA)) && pstPubAttr->eIntfType == E_MI_DISP_INTF_HDMI)
    {
        u32OutInterface = DISP_HAL_INTF_HDMI | DISP_HAL_INTF_VGA;
    }
    else
    {
        u32OutInterface = u32HalDevice;
    }
    if (MHAL_DISP_DeviceAddOutInterface(pstDevRes->pstDevObj, u32OutInterface) != TRUE)
    {
        DBG_ERR(2963, "Hal Add Output device fail!!!\n");
        goto EXIT;
    }
    memset(&stHalDevTimingInfo, 0, sizeof(MHAL_DISP_DeviceTimingInfo_t));
    stHalDevTimingInfo.eTimeType = _MI_DISP_ConvertMi2MhalTiming(pstPubAttr->eIntfSync, &u32VsyncInterval);
    memset(&stHalDispSyncInfo, 0, sizeof(MHAL_DISP_SyncInfo_t));
    stHalDevTimingInfo.pstSyncInfo = &stHalDispSyncInfo;
    stHalDispSyncInfo.bSynm = pstPubAttr->stSyncInfo.bSynm;
    stHalDispSyncInfo.bIop = pstPubAttr->stSyncInfo.bIop;
    stHalDispSyncInfo.u8Intfb = pstPubAttr->stSyncInfo.u8Intfb;
    stHalDispSyncInfo.u16Vact = pstPubAttr->stSyncInfo.u16Vact;
    stHalDispSyncInfo.u16Vbb = pstPubAttr->stSyncInfo.u16Vbb;
    stHalDispSyncInfo.u16Vfb = pstPubAttr->stSyncInfo.u16Vfb;
    stHalDispSyncInfo.u16Hact = pstPubAttr->stSyncInfo.u16Hact;
    stHalDispSyncInfo.u16Hbb = pstPubAttr->stSyncInfo.u16Hbb;
    stHalDispSyncInfo.u16Hfb = pstPubAttr->stSyncInfo.u16Hfb;
    stHalDispSyncInfo.u16Hmid = pstPubAttr->stSyncInfo.u16Hmid;
    stHalDispSyncInfo.u16Bvact = pstPubAttr->stSyncInfo.u16Bvact;
    stHalDispSyncInfo.u16Bvbb = pstPubAttr->stSyncInfo.u16Bvbb;
    stHalDispSyncInfo.u16Bvfb = pstPubAttr->stSyncInfo.u16Bvfb;
    stHalDispSyncInfo.u16Hpw = pstPubAttr->stSyncInfo.u16Hpw;
    stHalDispSyncInfo.u16Vpw = pstPubAttr->stSyncInfo.u16Vpw;
    stHalDispSyncInfo.bIdv = pstPubAttr->stSyncInfo.bIdv;
    stHalDispSyncInfo.bIhs = pstPubAttr->stSyncInfo.bIhs;
    stHalDispSyncInfo.bIvs = pstPubAttr->stSyncInfo.bIvs;
    stHalDispSyncInfo.u32FrameRate = pstPubAttr->stSyncInfo.u32FrameRate;
    if (MHAL_DISP_DeviceSetOutputTiming(pstDevRes->pstDevObj, u32HalDevice, &stHalDevTimingInfo) != TRUE)
    {
        DBG_ERR(2974, "Hal Set Output Timing fail!!!\n");
        goto EXIT;
    }
    memset(&stHalTimeZoneCfg, 0, sizeof(MHAL_DISP_TimeZoneConfig_t));
    if (stHalDevTimingInfo.eTimeType == E_MHAL_DISP_OUTPUT_1280x1024_60 || stHalDevTimingInfo.eTimeType == E_MHAL_DISP_OUTPUT_1600x1200_60)
    {
        stHalTimeZoneCfg.u16InvalidArea[3] = 10;
    }
    else
    {
        stHalTimeZoneCfg.u16InvalidArea[3] = 0;
    }
    MHAL_DISP_DeviceSetTimeZoneConfig(pstDevRes->pstDevObj, &stHalTimeZoneCfg);
    DBG_INFO(2991, "stDevTimingInfo.eTimeType: %d.\n", stHalDevTimingInfo.eTimeType);
    DBG_INFO(2992, "u32Interface: %d.\n", pstDevRes->u32Interface);
    pstDevRes->u32Interface |= 1 << pstPubAttr->eIntfType;
    pstDevRes->eDeviceTiming[pstPubAttr->eIntfType] = pstPubAttr->eIntfSync;
    DBG_INFO(2996, "eDeviceTiming: %d.\n", pstDevRes->eDeviceTiming[pstPubAttr->eIntfType]);
    if ((pstDevRes->u32Interface & (pstDevRes->u32Interface - 1)) == 0 || pstPubAttr->eIntfType == E_MI_DISP_INTF_HDMI
        || pstPubAttr->eIntfType == E_MI_DISP_INTF_VGA)
    {
        pstDevRes->u32VsyncInterval = u32VsyncInterval;
    }
    /* A second output with a standard timing brings no sizes: keep the panel's. */
    if (pstPubAttr->eIntfSync == E_MI_DISP_OUTPUT_USER || (pstPubAttr->stSyncInfo.u16Hact && pstPubAttr->stSyncInfo.u16Vact))
    {
        memcpy(&pstDevRes->stSyncInfo, &pstPubAttr->stSyncInfo, sizeof(MI_DISP_SyncInfo_t));
    }
    pstDevRes->u32AccumInterruptCnt = 0;
    pstDevRes->u32AccumInterruptTimeStamp = 0;
    DBG_INFO(3009, "eDeviceTiming: %d.\n", pstDevRes->eDeviceTiming[pstPubAttr->eIntfType]);
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(3012);

EXIT:
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_GetPubAttr(MI_DISP_DEV DispDev, MI_DISP_PubAttr_t *pstPubAttr)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DevRes_t *pstDevRes = NULL;

    DBG_ENTER_ARG(3025, "Get disp dev %d Public Attrs !\n", DispDev);
    DISP_CHECK_DEVID(3026, DispDev);
    DISP_CHECK_POINTER(3027, pstPubAttr);
    down(&MI_DISP_globalVarSem);
    pstDevRes = DISP_GET_DEVRES(DispDev);
    if (pstDevRes->bDISPEnabled == TRUE)
    {
        int index = pstPubAttr->eIntfType;

        pstPubAttr->u32BgColor = pstDevRes->u32BgColor;
        if (_MI_DISP_CheckInvaildIntfType(index) == MI_SUCCESS)
        {
            pstPubAttr->eIntfSync = pstDevRes->eDeviceTiming[index];
        }
        memcpy(&pstPubAttr->stSyncInfo, &pstDevRes->stSyncInfo, sizeof(MI_DISP_SyncInfo_t));
    }
    else
    {
        DBG_WRN(3043, "disp %d is disalbe !!!\n", DispDev);
        goto EXIT;
    }
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(3048);

EXIT:
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_DeviceAttach(MI_DISP_DEV DispSrcDev, MI_DISP_DEV DispDstDev)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DevRes_t *pstSrcDevRes = NULL;
    MI_DISP_DevRes_t *pstDstDevRes = NULL;

    DBG_ENTER_ARG(3063, "Attach Dev %d to Dest Dev %d !\n", DispSrcDev, DispDstDev);
    DISP_CHECK_DEVID(3064, DispSrcDev);
    DISP_CHECK_DEVID(3065, DispDstDev);
    down(&MI_DISP_globalVarSem);
    pstSrcDevRes = DISP_GET_DEVRES(DispSrcDev);
    pstDstDevRes = DISP_GET_DEVRES(DispDstDev);
    if (!pstSrcDevRes->bDISPEnabled || !pstDstDevRes->bDISPEnabled)
    {
        DBG_ERR(3073, "Dest or Src Dev not Enabled!!!\n!!!");
        goto EXIT;
    }
    if (!list_empty(&pstDstDevRes->stBindedLayer))
    {
        DBG_ERR(3078, "Layer binded DstDev already!!!\n!!!");
        goto EXIT;
    }
    if (!MHAL_DISP_DeviceAttach(pstSrcDevRes->pstDevObj, pstDstDevRes->pstDevObj))
    {
        DBG_ERR(3084, "Hal Attach fail!!!\n");
        goto EXIT;
    }
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(3088);

EXIT:
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_DeviceDetach(MI_DISP_DEV DispSrcDev, MI_DISP_DEV DispDstDev)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DevRes_t *pstSrcDevRes = NULL;
    MI_DISP_DevRes_t *pstDstDevRes = NULL;

    DBG_ENTER_ARG(3102, "Detach Dev %d to Dest Dev %d !\n", DispSrcDev, DispDstDev);
    DISP_CHECK_DEVID(3103, DispSrcDev);
    DISP_CHECK_DEVID(3104, DispDstDev);
    down(&MI_DISP_globalVarSem);
    pstSrcDevRes = DISP_GET_DEVRES(DispSrcDev);
    pstDstDevRes = DISP_GET_DEVRES(DispDstDev);
    if (!pstSrcDevRes->bDISPEnabled || !pstDstDevRes->bDISPEnabled)
    {
        DBG_ERR(3111, "Dest or Src Dev not Enabled!!!\n!!!");
        goto EXIT;
    }
    if (!MHAL_DISP_DeviceDetach(pstSrcDevRes->pstDevObj, pstDstDevRes->pstDevObj))
    {
        DBG_ERR(3117, "Hal Attach fail!!!\n");
        goto EXIT;
    }
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(3121);

EXIT:
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_EnableVideoLayer(MI_DISP_LAYER DispLayer)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_U8 u8PortCount = 0;
    MI_DISP_DEV DispDev = 0;
    MI_DISP_LayerRes_t *pstLayerRes = DISP_GET_LAYERRES(DispLayer);
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DBG_ENTER_ARG(3138, "VideoLayer = %d !\n", DispLayer);
    DISP_CHECK_LAYERID(3139, DispLayer);
    if (pstLayerRes->bLayerEnabled == TRUE)
    {
        DBG_WRN(3144, "VideoLayer:%d is enabled\n", DispLayer);
        return MI_SUCCESS;
    }
    down(&MI_DISP_globalVarSem);
    DispDev = pstLayerRes->u8BindedDevID;
    if (DispDev >= MI_DISP_DEV_NUM)
    {
        DBG_ERR(3149, "Invild Display Dev!!!\n");
        goto EXIT;
    }
    if (DispLayer == 0)
    {
        for (u8PortCount = 0; u8PortCount < MI_DISP_INPUTPORT_NUM; u8PortCount++)
        {
            pstPortRes = DISP_GET_PORTRES(0, u8PortCount);
            if (!pstPortRes->apInputObjs)
            {
                if (!MHAL_DISP_InputPortCreateInstance(&gstDispHalAlloc, pstLayerRes->apLayerObjs, u8PortCount, &pstPortRes->apInputObjs))
                {
                    DBG_WRN(3158, "InputPort:%d Create Instance fail!!!\n", u8PortCount);
                    goto EXIT;
                }
            }
            DBG_INFO(3161, "InputPort:%d Instance:%p create sucess\n", u8PortCount, pstPortRes->apInputObjs);
            pstPortRes->pstLayerRes = pstLayerRes;
        }
    }
    else if (DispLayer == 1)
    {
        pstPortRes = DISP_GET_PORTRES(1, 0);
        if (!pstPortRes->apInputObjs)
        {
            if (!MHAL_DISP_InputPortCreateInstance(&gstDispHalAlloc, pstLayerRes->apLayerObjs, 0, &pstPortRes->apInputObjs))
            {
                DBG_WRN(3169, "InputPort Create Instance fail!!!\n");
                goto EXIT;
            }
        }
        DBG_INFO(3172, "InputPort Instance:%p create sucess\n", pstPortRes->apInputObjs);
        pstPortRes->pstLayerRes = pstLayerRes;
    }
    {
        MI_BOOL bMmuMma = FALSE;

        mi_sys_IsMmuMma(&bMmuMma);
        if (bMmuMma)
        {
            if (DispLayer == 1)
            {
                MDrv_MMU_AddClientId(DISP_MMU_LAYER1_0);
                MDrv_MMU_AddClientId(DISP_MMU_LAYER1_1);
            }
            else
            {
                MDrv_MMU_AddClientId(DISP_MMU_LAYER0_0);
                MDrv_MMU_AddClientId(DISP_MMU_LAYER0_1);
            }
            MDrv_MMU_Enable(1);
        }
    }
    if (!MHAL_DISP_VideoLayerEnable(pstLayerRes->apLayerObjs, TRUE))
    {
        DBG_ERR(3195, "Enable Video Layer Fail!!!\n");
        goto EXIT;
    }
    pstLayerRes->u8LayerID = DispLayer;
    pstLayerRes->bLayerEnabled = TRUE;
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(3203);

EXIT:
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_DisableVideoLayer(MI_DISP_LAYER DispLayer)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DEV DispDev = 0;
    MI_U8 u8PortCount = 0;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DISP_CHECK_LAYERID(3220, DispLayer);
    pstLayerRes = DISP_GET_LAYERRES(DispLayer);
    DispDev = pstLayerRes->u8BindedDevID;
    DISP_CHECK_DEVID(3223, DispDev);
    DBG_ENTER_ARG(3226, "VideoLayer = %d !\n", DispLayer);
    down(&MI_DISP_globalVarSem);
    {
        MI_BOOL bMmuMma = FALSE;

        mi_sys_IsMmuMma(&bMmuMma);
        if (bMmuMma)
        {
            if (_MI_DISP_IsRotated(pstLayerRes))
            {
                if (DispLayer == 1)
                {
                    _MI_DISP_WaitDoubleBufFired(DispDev);
                    MDrv_MMU_RemoveClientId(DISP_MMU_ROT1_R);
                    MDrv_MMU_RemoveClientId(DISP_MMU_ROT1_W);
                }
                else
                {
                    _MI_DISP_WaitDoubleBufFired(DispDev);
                    MDrv_MMU_RemoveClientId(DISP_MMU_ROT0_R);
                    MDrv_MMU_RemoveClientId(DISP_MMU_ROT0_W);
                }
            }
            else
            {
                if (DispLayer == 1)
                {
                    _MI_DISP_WaitDoubleBufFired(DispDev);
                    MDrv_MMU_RemoveClientId(DISP_MMU_LAYER1_0);
                    MDrv_MMU_RemoveClientId(DISP_MMU_LAYER1_1);
                }
                else
                {
                    _MI_DISP_WaitDoubleBufFired(DispDev);
                    MDrv_MMU_RemoveClientId(DISP_MMU_LAYER0_0);
                    MDrv_MMU_RemoveClientId(DISP_MMU_LAYER0_1);
                }
            }
            MDrv_MMU_Enable(1);
        }
    }
    if (pstLayerRes->stRotateConfig.eRotateMode != E_MI_DISP_ROTATE_NONE)
    {
        MHAL_DISP_RotateConfig_t stMhalRotateConfig;

        pstPortRes = DISP_GET_PORTRES(DispLayer, 0);
        stMhalRotateConfig.enRotate = DISP_CONV_ROTATE(E_MI_DISP_ROTATE_NONE);
        if (pstPortRes->apInputObjs)
        {
            if (MHAL_DISP_InputPortRotate(pstPortRes->apInputObjs, &stMhalRotateConfig) == TRUE)
            {
                pstLayerRes->stRotateConfig.eRotateMode = E_MI_DISP_ROTATE_NONE;
            }
        }
    }
    for (u8PortCount = 0; u8PortCount < MI_DISP_INPUTPORT_NUM; u8PortCount++)
    {
        pstPortRes = DISP_GET_PORTRES(DispLayer, u8PortCount);
        DBG_INFO(3278, "InputPort:%d Instance:%p\n", u8PortCount, pstPortRes->apInputObjs);
        if (pstPortRes->apInputObjs && pstPortRes->bEnable == FALSE)
        {
            if (!MHAL_DISP_InputPortDestroyInstance(pstPortRes->apInputObjs))
            {
                DBG_ERR(3282, "InputPort Destory Instance fail!!!\n");
                goto EXIT;
            }
            pstPortRes->apInputObjs = NULL;
            DBG_INFO(3286, "inputport:%d instance destroy sucess\n", u8PortCount);
        }
        else if (pstPortRes->bEnable == TRUE)
        {
            DBG_WRN(3289, "Disable layer but inputport %d not disable", u8PortCount);
            goto EXIT;
        }
    }
    _MI_DISP_WaitDoubleBufFired(DispDev);
    if (!MHAL_DISP_VideoLayerEnable(pstLayerRes->apLayerObjs, FALSE))
    {
        DBG_ERR(3295, "Disable Video Layer Fail!!!\n");
        goto EXIT;
    }
    pstLayerRes->bLayerEnabled = FALSE;
    _MI_DISP_RotateBufFree(pstLayerRes);
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(3302);

EXIT:
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetVideoLayerRotateMode(MI_DISP_LAYER DispLayer, MI_DISP_RotateConfig_t *pstRotateConfig)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_U8 u8DevId = 0;
    MI_U8 u8PortCount = 0;
    MI_U32 u32ChnId = 0;
    MI_DISP_DevRes_t *pstDevRes = NULL;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_PortRes_t *pstPortRes = NULL;
    MHAL_DISP_RotateConfig_t stMhalRotateConfig;

    DISP_CHECK_LAYERID(3321, DispLayer);
    pstLayerRes = DISP_GET_LAYERRES(DispLayer);
    u8DevId = pstLayerRes->u8BindedDevID;
    pstDevRes = DISP_GET_DEVRES(u8DevId);
    down(&MI_DISP_globalVarSem);
    if (pstLayerRes->stRotateConfig.eRotateMode == E_MI_DISP_ROTATE_180)
    {
        pstLayerRes->stRotateConfig.eRotateMode = E_MI_DISP_ROTATE_NONE;
        pstLayerRes->astPortRes[0].bAttrChanged = TRUE;
    }
    if (pstRotateConfig->eRotateMode == E_MI_DISP_ROTATE_NONE || pstRotateConfig->eRotateMode == E_MI_DISP_ROTATE_180)
    {
        if (pstLayerRes->stRotateConfig.eRotateMode != E_MI_DISP_ROTATE_NONE)
        {
            pstPortRes = DISP_GET_PORTRES(DispLayer, 0);
            stMhalRotateConfig.enRotate = DISP_CONV_ROTATE(E_MI_DISP_ROTATE_NONE);
            if (pstPortRes->apInputObjs)
            {
                MHAL_DISP_InputPortRotate(pstPortRes->apInputObjs, &stMhalRotateConfig);
            }
            pstLayerRes->stRotateConfig.eRotateMode = E_MI_DISP_ROTATE_NONE;
            pstPortRes->bAttrChanged = TRUE;
            DISP_LAYERPORT_TO_CHN(3336, DispLayer, 0, u32ChnId);
            mi_sys_SetInputPortSidebandMsg(pstDevRes->hDevSysHandle, u32ChnId, 0, 0, 0);
            {
                MI_BOOL bMmuMma = FALSE;

                mi_sys_IsMmuMma(&bMmuMma);
                if (bMmuMma)
                {
                    if (DispLayer == 1)
                    {
                        _MI_DISP_WaitDoubleBufFired(u8DevId);
                        MDrv_MMU_RemoveClientId(DISP_MMU_ROT1_R);
                        MDrv_MMU_RemoveClientId(DISP_MMU_ROT1_W);
                    }
                    else
                    {
                        _MI_DISP_WaitDoubleBufFired(u8DevId);
                        MDrv_MMU_RemoveClientId(DISP_MMU_ROT0_R);
                        MDrv_MMU_RemoveClientId(DISP_MMU_ROT0_W);
                    }
                }
            }
        }
        if (DispLayer == 0)
        {
            for (u8PortCount = 0; u8PortCount < MI_DISP_INPUTPORT_NUM; u8PortCount++)
            {
                pstPortRes = DISP_GET_PORTRES(0, u8PortCount);
                if (!pstPortRes->apInputObjs)
                {
                    if (!MHAL_DISP_InputPortCreateInstance(&gstDispHalAlloc, pstLayerRes->apLayerObjs, u8PortCount, &pstPortRes->apInputObjs))
                    {
                        DBG_WRN(3363, "InputPort Create Instance fail!!!\n");
                        goto EXIT;
                    }
                }
                pstPortRes->pstLayerRes = pstLayerRes;
            }
        }
        else if (DispLayer == 1)
        {
            pstPortRes = DISP_GET_PORTRES(1, 0);
            if (!pstPortRes->apInputObjs)
            {
                if (!MHAL_DISP_InputPortCreateInstance(&gstDispHalAlloc, pstLayerRes->apLayerObjs, 0, &pstPortRes->apInputObjs))
                {
                    DBG_WRN(3374, "InputPort Create Instance fail!!!\n");
                    goto EXIT;
                }
            }
            pstPortRes->pstLayerRes = pstLayerRes;
        }
        if (pstRotateConfig->eRotateMode == E_MI_DISP_ROTATE_180)
        {
            if (_MI_DISP_RotateBufAlloc(pstLayerRes) != MI_SUCCESS)
            {
                goto EXIT;
            }
            pstLayerRes->stRotateConfig.eRotateMode = E_MI_DISP_ROTATE_180;
            pstLayerRes->astPortRes[0].bAttrChanged = TRUE;
        }
        else
        {
            _MI_DISP_RotateBufPut(pstLayerRes);
        }
    }
    else
    {
        pstPortRes = DISP_GET_PORTRES(DispLayer, 0);
        if (!pstPortRes->apInputObjs)
        {
            if (!MHAL_DISP_InputPortCreateInstance(&gstDispHalAlloc, pstLayerRes->apLayerObjs, 0, &pstPortRes->apInputObjs))
            {
                DBG_WRN(3385, "InputPort Create Instance fail!!!\n");
                goto EXIT;
            }
        }
        pstPortRes->pstLayerRes = pstLayerRes;
        stMhalRotateConfig.enRotate = DISP_CONV_ROTATE(pstRotateConfig->eRotateMode);
        if (!MHAL_DISP_InputPortRotate(pstPortRes->apInputObjs, &stMhalRotateConfig))
        {
            DBG_ERR(3394, "MHAL_DISP_InputPortSetRotateMode failed !!!\n");
            goto EXIT;
        }
        DISP_LAYERPORT_TO_CHN(3397, DispLayer, 0, u32ChnId);
        mi_sys_SetInputPortSidebandMsg(pstDevRes->hDevSysHandle, u32ChnId, 0, 0, (MI_U64)DISP_SIDEBAND_TYPE_ROTATE << 61);
        pstLayerRes->stRotateConfig.eRotateMode = pstRotateConfig->eRotateMode;
        {
            MI_BOOL bMmuMma = FALSE;

            mi_sys_IsMmuMma(&bMmuMma);
            if (bMmuMma)
            {
                if (DispLayer == 1)
                {
                    MDrv_MMU_AddClientId(DISP_MMU_ROT1_R);
                    MDrv_MMU_AddClientId(DISP_MMU_ROT1_W);
                }
                else
                {
                    MDrv_MMU_AddClientId(DISP_MMU_ROT0_R);
                    MDrv_MMU_AddClientId(DISP_MMU_ROT0_W);
                }
                MDrv_MMU_Enable(1);
            }
        }
    }
    s32Ret = MI_SUCCESS;

EXIT:
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetVideoLayerAttr(MI_DISP_LAYER DispLayer, const MI_DISP_VideoLayerAttr_t *pstLayerAttr)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MHAL_DISP_VideoLayerAttr_t stHalLayerAttr;

    DBG_ENTER_ARG(3436, "layer%d, layersize (%dx%d), layerdispwin(%dx%d), pixel %d!\n", DispLayer,
                  pstLayerAttr->stVidLayerSize.u16Width, pstLayerAttr->stVidLayerSize.u16Height,
                  pstLayerAttr->stVidLayerDispWin.u16Width, pstLayerAttr->stVidLayerDispWin.u16Height, pstLayerAttr->ePixFormat);
    DISP_CHECK_LAYERID(3438, DispLayer);
    DISP_CHECK_POINTER(3439, pstLayerAttr);
    down(&MI_DISP_globalVarSem);
    pstLayerRes = DISP_GET_LAYERRES(DispLayer);
    memset(&stHalLayerAttr, 0, sizeof(MHAL_DISP_VideoLayerAttr_t));
    stHalLayerAttr.ePixFormat = DISP_CONV_PIXEL(pstLayerAttr->ePixFormat);
    stHalLayerAttr.stVidLayerSize.u32Width = pstLayerAttr->stVidLayerSize.u16Width;
    stHalLayerAttr.stVidLayerSize.u32Height = pstLayerAttr->stVidLayerSize.u16Height;
    stHalLayerAttr.stVidLayerDispWin.u16X = pstLayerAttr->stVidLayerDispWin.u16X;
    stHalLayerAttr.stVidLayerDispWin.u16Y = pstLayerAttr->stVidLayerDispWin.u16Y;
    stHalLayerAttr.stVidLayerDispWin.u16Width = pstLayerAttr->stVidLayerDispWin.u16Width;
    stHalLayerAttr.stVidLayerDispWin.u16Height = pstLayerAttr->stVidLayerDispWin.u16Height;
    if (!MHAL_DISP_VideoLayerSetAttr(pstLayerRes->apLayerObjs, &stHalLayerAttr))
    {
        DBG_ERR(3456, "MHAL_DISP_VideoLayerSetAttr Fail!!!\n");
        goto EXIT;
    }
    memcpy(&pstLayerRes->stVideoLayerAttr, pstLayerAttr, sizeof(MI_DISP_VideoLayerAttr_t));
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(3462);

EXIT:
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_GetVideoLayerAttr(MI_DISP_LAYER DispLayer, MI_DISP_VideoLayerAttr_t *pstLayerAttr)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;

    DBG_ENTER_ARG(3475, "get layer%d attr\n", DispLayer);
    DISP_CHECK_LAYERID(3476, DispLayer);
    DISP_CHECK_POINTER(3477, pstLayerAttr);
    down(&MI_DISP_globalVarSem);
    pstLayerRes = DISP_GET_LAYERRES(DispLayer);
    memcpy(pstLayerAttr, &pstLayerRes->stVideoLayerAttr, sizeof(MI_DISP_VideoLayerAttr_t));
    up(&MI_DISP_globalVarSem);
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(3486);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetVideoLayerAttrBegin(MI_DISP_LAYER DispLayer)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_U32 u32PortId = 0;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DBG_ENTER_ARG(3498, " DispLayer = %d.\n", DispLayer);
    DISP_CHECK_LAYERID(3499, DispLayer);
    down(&MI_DISP_globalVarSem);
    pstLayerRes = DISP_GET_LAYERRES(DispLayer);
    if (!MHAL_DISP_InputPortAttrBegin(pstLayerRes->apLayerObjs))
    {
        DBG_ERR(3505, "MHAL_DISP_InputPortAttrBegin Fail!!!\n");
        goto EXIT;
    }
    for (u32PortId = 0; u32PortId < MI_DISP_INPUTPORT_NUM; u32PortId++)
    {
        pstPortRes = DISP_GET_PORTRES(DispLayer, u32PortId);
        if (pstPortRes->bEnable)
        {
            if (_MI_DISP_DisableInputPort(DispLayer, u32PortId) == MI_SUCCESS)
            {
                pstPortRes->bDisabledInside = TRUE;
            }
            else
            {
                DBG_ERR(3520, "_MI_DISP_DisableInputPort Fail!!!\n");
            }
        }
    }
    s32Ret = MI_SUCCESS;

EXIT:
    up(&MI_DISP_globalVarSem);
    DBG_EXIT_OK(3529);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetVideoLayerAttrEnd(MI_DISP_LAYER DispLayer)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_U32 u32PortId = 0;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DBG_ENTER_ARG(3541, " DispLayer = %d.\n", DispLayer);
    DISP_CHECK_LAYERID(3542, DispLayer);
    down(&MI_DISP_globalVarSem);
    pstLayerRes = DISP_GET_LAYERRES(DispLayer);
    if (!MHAL_DISP_InputPortAttrEnd(pstLayerRes->apLayerObjs))
    {
        DBG_ERR(3548, "MHAL_DISP_InputPortAttrEnd Fail!!!\n");
        goto EXIT;
    }
    for (u32PortId = 0; u32PortId < MI_DISP_INPUTPORT_NUM; u32PortId++)
    {
        pstPortRes = DISP_GET_PORTRES(DispLayer, u32PortId);
        if (pstPortRes->bDisabledInside)
        {
            if (_MI_DISP_EnableInputPort(DispLayer, u32PortId) == MI_SUCCESS)
            {
                pstPortRes->bDisabledInside = FALSE;
            }
            else
            {
                DBG_ERR(3563, "_MI_DISP_EnableInputPort Fail!!!\n");
            }
        }
    }
    s32Ret = MI_SUCCESS;

EXIT:
    up(&MI_DISP_globalVarSem);
    DBG_EXIT_OK(3572);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_BindVideoLayer(MI_DISP_LAYER DispLayer, MI_DISP_DEV DispDev)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DevRes_t *pstDevRes = NULL;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_LayerRes_t *pstTmpLayer = NULL;

    DBG_ENTER_ARG(3584, "DispLayer = %u, DispDev= %u!\n", DispLayer, DispDev);
    DISP_CHECK_DEVID(3585, DispDev);
    DISP_CHECK_LAYERID(3586, DispLayer);
    down(&MI_DISP_globalVarSem);
    pstDevRes = DISP_GET_DEVRES(DispDev);
    pstLayerRes = DISP_GET_LAYERRES(DispLayer);
    if (!MHAL_DISP_VideoLayerBind(pstLayerRes->apLayerObjs, pstDevRes->pstDevObj))
    {
        DBG_ERR(3594, "Bind Video Layer %d Fail!!!\n", DispLayer);
        goto EXIT;
    }
    if (!list_empty(&pstDevRes->stBindedLayer))
    {
        list_for_each_entry(pstTmpLayer, &pstDevRes->stBindedLayer, stLayerNode)
        {
            if (pstTmpLayer->u8LayerID == DispLayer)
            {
                DBG_WRN(3603, "VideoLayer:%d is binded\n", DispLayer);
                goto EXIT;
            }
        }
    }
    pstLayerRes->u8BindedDevID = DispDev;
    list_add_tail(&pstLayerRes->stLayerNode, &pstDevRes->stBindedLayer);
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(3612);

EXIT:
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_UnBindVideoLayer(MI_DISP_LAYER DispLayer, MI_DISP_DEV DispDev)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    struct list_head *pstPos = NULL;
    struct list_head *pTemp = NULL;
    MI_DISP_DevRes_t *pstDevRes = NULL;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_LayerRes_t *pstTmpLayer = NULL;

    DBG_ENTER_ARG(3628, "layer %d, dev %d!\n", DispLayer, DispDev);
    DISP_CHECK_DEVID(3629, DispDev);
    DISP_CHECK_LAYERID(3630, DispLayer);
    down(&MI_DISP_globalVarSem);
    pstDevRes = DISP_GET_DEVRES(DispDev);
    pstLayerRes = DISP_GET_LAYERRES(DispLayer);
    if (!MHAL_DISP_VideoLayerUnBind(pstLayerRes->apLayerObjs, pstDevRes->pstDevObj))
    {
        DBG_ERR(3638, "Unbind Video Layer %d Fail!!!\n", DispLayer);
        goto EXIT;
    }
    if (!list_empty(&pstDevRes->stBindedLayer))
    {
        list_for_each_safe(pstPos, pTemp, &pstDevRes->stBindedLayer)
        {
            pstTmpLayer = list_entry(pstPos, MI_DISP_LayerRes_t, stLayerNode);
            if (pstTmpLayer->u8LayerID == DispLayer)
            {
                list_del(pstPos);
            }
        }
    }
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(3654);

EXIT:
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetPlayToleration(MI_DISP_LAYER DispLayer, MI_U32 u32Toleration)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;

    DBG_ENTER_ARG(3667, "layer%d, toleration %d\n", DispLayer, u32Toleration);
    DISP_CHECK_LAYERID(3668, DispLayer);
    down(&MI_DISP_globalVarSem);
    pstLayerRes = DISP_GET_LAYERRES(DispLayer);
    pstLayerRes->u32Toleration = u32Toleration;
    up(&MI_DISP_globalVarSem);
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(3677);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_GetPlayToleration(MI_DISP_LAYER DispLayer, MI_U32 *pu32Toleration)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;

    DBG_ENTER_ARG(3687, "layer%d\n", DispLayer);
    DISP_CHECK_LAYERID(3688, DispLayer);
    DISP_CHECK_POINTER(3689, pu32Toleration);
    down(&MI_DISP_globalVarSem);
    pstLayerRes = DISP_GET_LAYERRES(DispLayer);
    *pu32Toleration = pstLayerRes->u32Toleration;
    up(&MI_DISP_globalVarSem);
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(3698);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_GetOutputTiming(MI_DISP_LAYER DispLayer, MI_DISP_OutputTiming_e *pOutputTiming, MI_DISP_SyncInfo_t *pstSyncInfo)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DEV DispDev = 0;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_DevRes_t *pstDevRes = NULL;

    pstLayerRes = DISP_GET_LAYERRES(DispLayer);
    DISP_CHECK_LAYERID(3710, DispLayer);
    DISP_CHECK_POINTER(3711, pOutputTiming);
    down(&MI_DISP_globalVarSem);
    DispDev = pstLayerRes->u8BindedDevID;
    pstDevRes = DISP_GET_DEVRES(DispDev);
    if (pstDevRes->bDISPEnabled == TRUE)
    {
        *pOutputTiming = pstDevRes->eDeviceTiming[E_MI_DISP_INTF_HDMI];
        *pstSyncInfo = pstDevRes->stSyncInfo;
    }
    else
    {
        DBG_WRN(3723, "disp %d is disable !!!\n", DispDev);
        goto EXIT;
    }
    s32Ret = MI_SUCCESS;

EXIT:
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_GetScreenFrame(MI_DISP_LAYER DispLayer, MI_DISP_VideoFrame_t *pstVFrame)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;

    return s32Ret;
}

MI_S32 MI_DISP_IMPL_ReleaseScreenFrame(MI_DISP_LAYER DispLayer, MI_DISP_VideoFrame_t *pstVFrame)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;

    DBG_ENTER_ARG(3796, "layer %d!\n", DispLayer);
    DISP_CHECK_LAYERID(3797, DispLayer);
    DISP_CHECK_POINTER(3798, pstVFrame);
    DBG_EXIT_OK(3799);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetInputPortAttr(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, const MI_DISP_InputPortAttr_t *pstInputPortAttr)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DBG_ENTER_ARG(3813, "layer%d, port%d, port(%d,%d,%d,%d)!\n", DispLayer, LayerInputPort, pstInputPortAttr->stDispWin.u16X, pstInputPortAttr->stDispWin.u16Y,
                  pstInputPortAttr->stDispWin.u16Width, pstInputPortAttr->stDispWin.u16Height);
    DBG_INFO(3814, "u16SrcWidth:%d u16SrcHeight:%d u16X:%d u16Y:%d u16Width:%d u16Height:%d\n", pstInputPortAttr->u16SrcWidth, pstInputPortAttr->u16SrcHeight,
             pstInputPortAttr->stDispWin.u16X, pstInputPortAttr->stDispWin.u16Y, pstInputPortAttr->stDispWin.u16Width, pstInputPortAttr->stDispWin.u16Height);
    DISP_CHECK_LAYERID(3815, DispLayer);
    DISP_CHECK_PORTID(3816, LayerInputPort);
    DISP_CHECK_POINTER(3817, pstInputPortAttr);
    down(&MI_DISP_globalVarSem);
    pstLayerRes = DISP_GET_LAYERRES(DispLayer);
    pstPortRes = DISP_GET_PORTRES(DispLayer, LayerInputPort);
    if (!pstPortRes->apInputObjs)
    {
        if (!MHAL_DISP_InputPortCreateInstance(&gstDispHalAlloc, pstLayerRes->apLayerObjs, LayerInputPort, &pstPortRes->apInputObjs))
        {
            DBG_WRN(3832, "InputPort Create Instance fail!!!\n");
            goto EXIT;
        }
    }
    memcpy(&pstPortRes->stInputPortAttr, pstInputPortAttr, sizeof(MI_DISP_InputPortAttr_t));
    pstPortRes->bAttrChanged = TRUE;
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(3846);

EXIT:
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_GetInputPortAttr(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_DISP_InputPortAttr_t *pstInputPortAttr)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DBG_ENTER_ARG(3859, "layer%d, port %d!\n", DispLayer, LayerInputPort);
    DISP_CHECK_LAYERID(3860, DispLayer);
    DISP_CHECK_PORTID(3861, LayerInputPort);
    DISP_CHECK_POINTER(3862, pstInputPortAttr);
    down(&MI_DISP_globalVarSem);
    pstPortRes = DISP_GET_PORTRES(DispLayer, LayerInputPort);
    memcpy(pstInputPortAttr, &pstPortRes->stInputPortAttr, sizeof(MI_DISP_InputPortAttr_t));
    up(&MI_DISP_globalVarSem);
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(3870);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_EnableInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DBG_ENTER_ARG(3882, "layer%d, port%d !\n", DispLayer, LayerInputPort);
    DISP_CHECK_LAYERID(3883, DispLayer);
    DISP_CHECK_PORTID(3884, LayerInputPort);
    down(&MI_DISP_globalVarSem);
    pstPortRes = DISP_GET_PORTRES(DispLayer, LayerInputPort);
    if (!pstPortRes->bEnable)
    {
        s32Ret = _MI_DISP_EnableInputPort(DispLayer, LayerInputPort);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3897, "disp enable input port %d failed !!!\n", LayerInputPort);
            goto EXIT;
        }
        if (pstPortRes->bDisabledInside)
        {
            pstPortRes->bDisabledInside = FALSE;
        }
        DBG_EXIT_OK(3904);
    }
    s32Ret = MI_SUCCESS;

EXIT:
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_DisableInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DBG_ENTER_ARG(3917, "layer%d, port%d\n", DispLayer, LayerInputPort);
    DISP_CHECK_LAYERID(3918, DispLayer);
    DISP_CHECK_PORTID(3919, LayerInputPort);
    down(&MI_DISP_globalVarSem);
    pstPortRes = DISP_GET_PORTRES(DispLayer, LayerInputPort);
    if (pstPortRes->bEnable)
    {
        s32Ret = _MI_DISP_DisableInputPort(DispLayer, LayerInputPort);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(3930, "disp disable input port %d failed !!!\n", LayerInputPort);
            goto EXIT;
        }
        /* The next user of the port does not inherit a pause or old numbers. */
        pstPortRes->eStatus = E_MI_LAYER_INPUTPORT_STATUS_INVALID;
        pstPortRes->eCurrentStatus = E_MI_LAYER_INPUTPORT_STATUS_INVALID;
        pstPortRes->eSyncMode = E_MI_DISP_SYNC_MODE_INVALID;
        pstPortRes->u64LastFiredTimeStamp = 0;
        pstPortRes->u64FiredDiff = 0;
        pstPortRes->u8PortFps = 0;
        pstPortRes->u32StepTaskCnt = 0;
        pstPortRes->u32DropTaskCnt = 0;
        pstPortRes->u32FinishTaskCnt = 0;
        memset(&pstPortRes->stDispCheckFramePts, 0, sizeof(pstPortRes->stDispCheckFramePts));
        memset(&pstPortRes->stDispCheckFrameRate, 0, sizeof(pstPortRes->stDispCheckFrameRate));
        memset(&pstPortRes->stDispCheckBuffInfo, 0, sizeof(pstPortRes->stDispCheckBuffInfo));
        if (pstPortRes->bDisabledInside)
        {
            pstPortRes->bDisabledInside = FALSE;
        }
        DBG_EXIT_OK(3938);
    }
    s32Ret = MI_SUCCESS;

EXIT:
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetInputPortDispPos(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, const MI_DISP_Position_t *pstDispPos)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DEV DispDev = 0;
    MI_U16 u16DisplayWidth = 0;
    MI_U16 u16DisplayHeight = 0;
    MI_DISP_DevRes_t *pstDevRes = NULL;
    MI_DISP_LayerRes_t *pstLayerRes = NULL;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DBG_ENTER_ARG(3957, "layer%d, port%d, port(x:%d,y:%d)!\n", DispLayer, LayerInputPort, pstDispPos->u16X, pstDispPos->u16Y);
    DISP_CHECK_LAYERID(3958, DispLayer);
    DISP_CHECK_PORTID(3959, LayerInputPort);
    DISP_CHECK_POINTER(3960, pstDispPos);
    down(&MI_DISP_globalVarSem);
    pstLayerRes = DISP_GET_LAYERRES(DispLayer);
    DispDev = pstLayerRes->u8BindedDevID;
    pstDevRes = DISP_GET_DEVRES(DispDev);
    pstPortRes = DISP_GET_PORTRES(DispLayer, LayerInputPort);
    if (pstDevRes->u32Interface & (1 << E_MI_DISP_INTF_LCD))
    {
        _MI_DISP_ConvertTimingToSize(E_MI_DISP_OUTPUT_USER, &pstDevRes->stSyncInfo, &u16DisplayWidth, &u16DisplayHeight);
    }
    else if (pstDevRes->u32Interface & (1 << E_MI_DISP_INTF_HDMI))
    {
        _MI_DISP_ConvertTimingToSize(pstDevRes->eDeviceTiming[E_MI_DISP_INTF_HDMI], &pstDevRes->stSyncInfo, &u16DisplayWidth, &u16DisplayHeight);
    }
    else if (pstDevRes->u32Interface & (1 << E_MI_DISP_INTF_VGA))
    {
        _MI_DISP_ConvertTimingToSize(pstDevRes->eDeviceTiming[E_MI_DISP_INTF_VGA], &pstDevRes->stSyncInfo, &u16DisplayWidth, &u16DisplayHeight);
    }
    else
    {
        DBG_ERR(3990, "interface no support\n");
        goto EXIT;
    }
    if (pstDispPos->u16X + pstPortRes->stInputPortAttr.stDispWin.u16Width < u16DisplayWidth
        && pstDispPos->u16Y + pstPortRes->stInputPortAttr.stDispWin.u16Height < u16DisplayHeight)
    {
        if (!pstPortRes->apInputObjs)
        {
            DBG_ERR(4001, "Input port has no instance!!!\n");
            goto EXIT;
        }
        pstPortRes->stInputPortAttr.stDispWin.u16X = pstDispPos->u16X;
        pstPortRes->stInputPortAttr.stDispWin.u16Y = pstDispPos->u16Y;
        pstPortRes->bAttrChanged = TRUE;
    }
    else
    {
        DBG_ERR(4012, "input port position param is invalid x:%d y:%d disp_w:%d disp_h:%d timing:%dx%d\n", pstDispPos->u16X, pstDispPos->u16Y,
                pstPortRes->stInputPortAttr.stDispWin.u16Width, pstPortRes->stInputPortAttr.stDispWin.u16Height, u16DisplayWidth, u16DisplayHeight);
        goto EXIT;
    }
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(4017);

EXIT:
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_GetInputPortDispPos(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_DISP_Position_t *pstDispPos)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DBG_ENTER_ARG(4030, "layer%d, port%d!\n", DispLayer, LayerInputPort);
    DISP_CHECK_LAYERID(4031, DispLayer);
    DISP_CHECK_PORTID(4032, LayerInputPort);
    DISP_CHECK_POINTER(4033, pstDispPos);
    down(&MI_DISP_globalVarSem);
    pstPortRes = DISP_GET_PORTRES(DispLayer, LayerInputPort);
    pstDispPos->u16X = pstPortRes->stInputPortAttr.stDispWin.u16X;
    pstDispPos->u16Y = pstPortRes->stInputPortAttr.stDispWin.u16Y;
    up(&MI_DISP_globalVarSem);
    s32Ret = MI_SUCCESS;
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_PauseInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DBG_ENTER_ARG(4051, "layer%d, port %d!\n", DispLayer, LayerInputPort);
    DISP_CHECK_LAYERID(4052, DispLayer);
    DISP_CHECK_PORTID(4053, LayerInputPort);
    down(&MI_DISP_globalVarSem);
    pstPortRes = DISP_GET_PORTRES(DispLayer, LayerInputPort);
    if (pstPortRes->bEnable != TRUE)
    {
        DBG_ERR(4059, "Input port Not enable!!!\n");
        goto EXIT;
    }
    pstPortRes->eStatus = E_MI_LAYER_INPUTPORT_STATUS_PAUSE;
    pstPortRes->eCurrentStatus = E_MI_LAYER_INPUTPORT_STATUS_PAUSE;
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(4066);

EXIT:
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_ResumeInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DBG_ENTER_ARG(4079, "Layer%d, port%d!\n", LayerInputPort, LayerInputPort);
    DISP_CHECK_LAYERID(4080, DispLayer);
    DISP_CHECK_PORTID(4081, LayerInputPort);
    down(&MI_DISP_globalVarSem);
    pstPortRes = DISP_GET_PORTRES(DispLayer, LayerInputPort);
    if (pstPortRes->bEnable != TRUE)
    {
        DBG_ERR(4087, "Input port Not enable!!!\n");
        goto EXIT;
    }
    pstPortRes->eStatus = E_MI_LAYER_INPUTPORT_STATUS_RESUME;
    pstPortRes->eCurrentStatus = E_MI_LAYER_INPUTPORT_STATUS_RESUME;
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(4094);

EXIT:
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_StepInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DBG_ENTER_ARG(4107, "layer%d, port%d!\n", DispLayer, LayerInputPort);
    DISP_CHECK_LAYERID(4108, DispLayer);
    DISP_CHECK_PORTID(4109, LayerInputPort);
    down(&MI_DISP_globalVarSem);
    pstPortRes = DISP_GET_PORTRES(DispLayer, LayerInputPort);
    if (pstPortRes->bEnable != TRUE)
    {
        DBG_ERR(4115, "Input port Not enable!!!\n");
        goto EXIT;
    }
    pstPortRes->eStatus = E_MI_LAYER_INPUTPORT_STATUS_STEP;
    pstPortRes->eCurrentStatus = E_MI_LAYER_INPUTPORT_STATUS_STEP;
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(4122);

EXIT:
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_ShowInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DBG_ENTER_ARG(4136, "layer%d port %d!\n", DispLayer, LayerInputPort);
    DISP_CHECK_LAYERID(4137, DispLayer);
    DISP_CHECK_PORTID(4138, LayerInputPort);
    down(&MI_DISP_globalVarSem);
    pstPortRes = DISP_GET_PORTRES(DispLayer, LayerInputPort);
    if (pstPortRes->bEnable != TRUE)
    {
        DBG_ERR(4146, "Input port Not enable!!!\n");
        goto EXIT;
    }
    pstPortRes->eStatus = E_MI_LAYER_INPUTPORT_STATUS_SHOW;
    pstPortRes->eCurrentStatus = E_MI_LAYER_INPUTPORT_STATUS_SHOW;
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(4153);

EXIT:
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_HideInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DBG_ENTER_ARG(4166, "layer%d, port%d!\n", DispLayer, LayerInputPort);
    DISP_CHECK_LAYERID(4167, DispLayer);
    DISP_CHECK_PORTID(4168, LayerInputPort);
    down(&MI_DISP_globalVarSem);
    pstPortRes = DISP_GET_PORTRES(DispLayer, LayerInputPort);
    if (pstPortRes->bEnable != TRUE)
    {
        DBG_ERR(4175, "Input port Not enable!!!\n");
        goto EXIT;
    }
    pstPortRes->eStatus = E_MI_LAYER_INPUTPORT_STATUS_HIDE;
    pstPortRes->eCurrentStatus = E_MI_LAYER_INPUTPORT_STATUS_HIDE;
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(4182);

EXIT:
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

/* bClrAll: the port goes dark and every picture is given back; with bWait also
 * those still in the queue, before the call returns. Otherwise only pictures
 * that have not been on the screen are dropped. */
MI_S32 MI_DISP_IMPL_ClearInputPortBuffer(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_BOOL bClrAll, MI_BOOL bWait)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_U32 u32ChnId = 0;
    MI_SYS_DRV_HANDLE hDevSysHandle = NULL;
    MI_DISP_PortRes_t *pstPortRes = NULL;
    MI_S32 (*pfnDisable)(MI_SYS_DRV_HANDLE, MI_U32, MI_S32, MI_U32, MI_S32) = NULL;

    DBG_ENTER_ARG(4196, "layer %d, port %d, bClrAll:%d\n", DispLayer, LayerInputPort, bClrAll);
    DISP_CHECK_LAYERID(4197, DispLayer);
    DISP_CHECK_PORTID(4198, LayerInputPort);
    DISP_LAYERPORT_TO_CHN(4199, DispLayer, LayerInputPort, u32ChnId);
    down(&MI_DISP_globalVarSem);
    pstPortRes = DISP_GET_PORTRES(DispLayer, LayerInputPort);
    if (pstPortRes->bEnable != TRUE)
    {
        DBG_ERR(4206, "Input port Not enable!!!\n");
        goto EXIT;
    }
    s32Ret = MI_SUCCESS;
    if (!bClrAll)
    {
        pstPortRes->bClrPendingBuff = TRUE;
        goto EXIT;
    }
    MHAL_DISP_InputPortEnable(pstPortRes->apInputObjs, FALSE);
    pstPortRes->bClrAllBuff = TRUE;
    pstPortRes->u32DarkISRNum = DISP_GET_DEVRES(DISP_GET_LAYERRES(DispLayer)->u8BindedDevID)->u32ISRNum;
    if (bWait)
    {
        pfnDisable = symbol_get(mi_sys_BlockingDisableInputPort);
    }
    if (pfnDisable)
    {
        hDevSysHandle = DISP_GET_DEVRES(DISP_GET_LAYERRES(DispLayer)->u8BindedDevID)->hDevSysHandle;
        /* The worker needs the semaphore to give the pictures back. */
        up(&MI_DISP_globalVarSem);
        pfnDisable(hDevSysHandle, u32ChnId, 0, 0, 500);
        symbol_put(mi_sys_BlockingDisableInputPort);
        down(&MI_DISP_globalVarSem);
        if (pstPortRes->bEnable && mi_sys_EnableInputPort(hDevSysHandle, u32ChnId, 0, 0) != MI_SUCCESS)
        {
            DBG_ERR(4217, "mi_sys_EnableInputPort Fail!!!\n");
        }
    }
    DBG_EXIT_OK(4213);

EXIT:
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

/* Time stamp of the picture on the screen. */
MI_S32 MI_DISP_IMPL_GetInputPortPts(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_U64 *pu64Pts)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DISP_CHECK_LAYERID(4396, DispLayer);
    DISP_CHECK_PORTID(4397, LayerInputPort);
    DISP_CHECK_POINTER(4398, pu64Pts);
    down(&MI_DISP_globalVarSem);
    pstPortRes = DISP_GET_PORTRES(DispLayer, LayerInputPort);
    if (pstPortRes->bEnable && pstPortRes->pstOnScreenTask)
    {
        *pu64Pts = pstPortRes->pstOnScreenTask->pastInputPortBufInfo[0]->u64Pts;
        s32Ret = MI_SUCCESS;
    }
    else
    {
        DBG_WRN(4405, "no content display\n");
    }
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_DeviceSetPqConfig(MI_DISP_DEV DispDev, MI_U32 u32PqId)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MHAL_DISP_PqConfig_t stPqConfig;
    MS_BOOL (*pfnSetPqConfig)(void *, MHAL_DISP_PqConfig_t *) = NULL;

    DISP_CHECK_DEVID(5130, DispDev);
    pfnSetPqConfig = symbol_get(MHAL_DISP_DeviceSetPqConfig);
    if (!pfnSetPqConfig)
    {
        return E_MI_ERR_NOT_SUPPORT;
    }
    memset(&stPqConfig, 0, sizeof(stPqConfig));
    stPqConfig.u32PqFlags = MHAL_DISP_PQ_FLAG_ID;
    stPqConfig.u32DataSize = sizeof(u32PqId);
    stPqConfig.pData = &u32PqId;
    down(&MI_DISP_globalVarSem);
    if (pfnSetPqConfig(DISP_GET_DEVRES(DispDev)->pstDevObj, &stPqConfig) == TRUE)
    {
        s32Ret = MI_SUCCESS;
    }
    else
    {
        DBG_ERR(5146, "set pq config failed\n");
    }
    up(&MI_DISP_globalVarSem);
    symbol_put(MHAL_DISP_DeviceSetPqConfig);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetInputPortSyncMode(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_DISP_SyncMode_e eMode)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DBG_ENTER_ARG(4227, "layer%d, port%d mode %d!\n", DispLayer, LayerInputPort, eMode);
    DISP_CHECK_LAYERID(4228, DispLayer);
    DISP_CHECK_PORTID(4229, LayerInputPort);
    down(&MI_DISP_globalVarSem);
    pstPortRes = DISP_GET_PORTRES(DispLayer, LayerInputPort);
    if (eMode != E_MI_DISP_SYNC_MODE_CHECK_PTS && eMode != E_MI_DISP_SYNC_MODE_FREE_RUN)
    {
        DBG_ERR(4235, "Invaild sync mode!!!\n");
        goto EXIT;
    }
    if (pstPortRes->bEnable != TRUE)
    {
        DBG_ERR(4240, "Input port Not enable!!!\n");
        goto EXIT;
    }
    pstPortRes->eSyncMode = eMode;
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(4245);

EXIT:
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_QueryInputPortStat(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_DISP_QueryChannelStatus_t *pstStatus)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DBG_ENTER_ARG(4258, "layer%d, port%d!\n", DispLayer, LayerInputPort);
    DISP_CHECK_LAYERID(4259, DispLayer);
    DISP_CHECK_PORTID(4260, LayerInputPort);
    DISP_CHECK_POINTER(4261, pstStatus);
    down(&MI_DISP_globalVarSem);
    pstPortRes = DISP_GET_PORTRES(DispLayer, LayerInputPort);
    pstStatus->bEnable = pstPortRes->bEnable;
    pstStatus->eStatus = pstPortRes->eStatus;
    up(&MI_DISP_globalVarSem);
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(4270);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetZoomInWindow(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_DISP_VidWinRect_t *pstCropWin)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_DISP_PortRes_t *pstPortRes = NULL;

    DBG_ENTER(4281);
    DISP_CHECK_LAYERID(4283, DispLayer);
    DISP_CHECK_PORTID(4284, LayerInputPort);
    DISP_CHECK_POINTER(4285, pstCropWin);
    pstPortRes = DISP_GET_PORTRES(DispLayer, LayerInputPort);
    down(&MI_DISP_globalVarSem);
    pstPortRes->bAttrChanged = TRUE;
    DBG_INFO(4291, "Layer = %d, port = %d, CropWin[%d, %d, %d, %d]\n", DispLayer, LayerInputPort, pstCropWin->u16X, pstCropWin->u16Y, pstCropWin->u16Width, pstCropWin->u16Height);
    if (!_MI_DISP_CheckCropInfo(pstCropWin, &pstPortRes->stInputPortAttr))
    {
        DBG_INFO(4294, "DispLayer:%d LayerInputPort:%d crop param is illegal\n", DispLayer, LayerInputPort);
        DBG_INFO(4295, "crop_x:%d crop_y:%d crop_width:%d crop_height:%d\n", pstCropWin->u16X, pstCropWin->u16Y, pstCropWin->u16Width, pstCropWin->u16Height);
        memset(&pstPortRes->stCropWin, 0, sizeof(MI_DISP_VidWinRect_t));
        pstPortRes->bCrop = FALSE;
        goto EXIT;
    }
    memcpy(&pstPortRes->stCropWin, pstCropWin, sizeof(MI_DISP_VidWinRect_t));
    pstPortRes->bCrop = TRUE;
    DBG_EXIT_OK(4306);

EXIT:
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_GetVgaParam(MI_DISP_DEV DispDev, MI_DISP_VgaParam_t *pstVgaParam)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DevRes_t *pstDevRes = NULL;

    DBG_ENTER_ARG(4319, "DEV%d !!!\n", DispDev);
    DISP_CHECK_DEVID(4320, DispDev);
    DISP_CHECK_POINTER(4321, pstVgaParam);
    down(&MI_DISP_globalVarSem);
    pstDevRes = DISP_GET_DEVRES(DispDev);
    if (!(pstDevRes->u32Interface & (1 << E_MI_DISP_INTF_VGA)))
    {
        DBG_ERR(4326, "Not Support Vga output device In device %d\n!!!", DispDev);
        goto EXIT;
    }
    memcpy(pstVgaParam, &pstDevRes->stVgaParam, sizeof(MI_DISP_VgaParam_t));
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(4332);

EXIT:
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetVgaParam(MI_DISP_DEV DispDev, MI_DISP_VgaParam_t *pstVgaParam)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MHAL_DISP_VgaParam_t stHalVgaParams;
    MI_DISP_DevRes_t *pstDevRes = NULL;

    DBG_ENTER_ARG(4346, "Dev%d CscMatrix %d, Contrast %d, Hue %d, Luma %d, Saturation %d\n", DispDev, pstVgaParam->stCsc.eCscMatrix, pstVgaParam->stCsc.u32Contrast,
                  pstVgaParam->stCsc.u32Hue, pstVgaParam->stCsc.u32Luma, pstVgaParam->stCsc.u32Saturation);
    DBG_ENTER_ARG(4347, "Dev%d Gain %d, Sharpness %d\n", DispDev, pstVgaParam->u32Gain, pstVgaParam->u32Sharpness);
    DISP_CHECK_DEVID(4348, DispDev);
    DISP_CHECK_POINTER(4349, pstVgaParam);
    down(&MI_DISP_globalVarSem);
    pstDevRes = DISP_GET_DEVRES(DispDev);
    if (!(pstDevRes->u32Interface & (1 << E_MI_DISP_INTF_VGA)))
    {
        DBG_ERR(4354, "Not Support Vga output device In device %d\n!!!", DispDev);
        goto EXIT;
    }
    if (pstVgaParam->stCsc.u32Contrast > 100 || pstVgaParam->stCsc.u32Hue > 100 || pstVgaParam->stCsc.u32Saturation > 100
        || pstVgaParam->stCsc.u32Luma > 100 || pstVgaParam->u32Gain > 256 || pstVgaParam->u32Sharpness > 256)
    {
        DBG_WRN(4364, "vga param is out of scope\n");
        goto EXIT;
    }
    memset(&stHalVgaParams, 0, sizeof(MHAL_DISP_VgaParam_t));
    stHalVgaParams.stCsc.eCscMatrix = (MHAL_DISP_CscMattrix_e)pstVgaParam->stCsc.eCscMatrix;
    stHalVgaParams.stCsc.u32Contrast = pstVgaParam->stCsc.u32Contrast;
    stHalVgaParams.stCsc.u32Hue = pstVgaParam->stCsc.u32Hue;
    stHalVgaParams.stCsc.u32Luma = pstVgaParam->stCsc.u32Luma;
    stHalVgaParams.stCsc.u32Saturation = pstVgaParam->stCsc.u32Saturation;
    stHalVgaParams.u32Gain = pstVgaParam->u32Gain;
    stHalVgaParams.u32Sharpness = pstVgaParam->u32Sharpness;
    if (!MHAL_DISP_DeviceSetVgaParam(pstDevRes->pstDevObj, &stHalVgaParams))
    {
        DBG_ERR(4378, "MHAL_DISP_DeviceSetVgaParam Fail!!!\n");
        goto EXIT;
    }
    memcpy(&pstDevRes->stVgaParam, pstVgaParam, sizeof(MI_DISP_VgaParam_t));
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(4385);

EXIT:
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_GetHdmiParam(MI_DISP_DEV DispDev, MI_DISP_HdmiParam_t *pstHdmiParam)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DevRes_t *pstDevRes = NULL;

    DBG_ENTER_ARG(4398, "Dev %d !!!\n", DispDev);
    DISP_CHECK_DEVID(4399, DispDev);
    DISP_CHECK_POINTER(4400, pstHdmiParam);
    down(&MI_DISP_globalVarSem);
    pstDevRes = DISP_GET_DEVRES(DispDev);
    if (!(pstDevRes->u32Interface & (1 << E_MI_DISP_INTF_HDMI)))
    {
        DBG_ERR(4405, "Not Support HDMI output device In device %d\n!!!", DispDev);
        goto EXIT;
    }
    memcpy(pstHdmiParam, &pstDevRes->stHdmiParam, sizeof(MI_DISP_HdmiParam_t));
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(4412);

EXIT:
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetHdmiParam(MI_DISP_DEV DispDev, MI_DISP_HdmiParam_t *pstHdmiParam)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DevRes_t *pstDevRes = NULL;
    MHAL_DISP_HdmiParam_t stHalHdmiParams;

    DBG_ENTER_ARG(4427, "Dev%d CscMatrix %d, Contrast %d, Hue %d, Luma %d, Saturation %d\n", DispDev,
                    pstHdmiParam->stCsc.eCscMatrix, pstHdmiParam->stCsc.u32Contrast, pstHdmiParam->stCsc.u32Hue,
                    pstHdmiParam->stCsc.u32Luma, pstHdmiParam->stCsc.u32Saturation);
    DISP_CHECK_DEVID(4428, DispDev);
    DISP_CHECK_POINTER(4429, pstHdmiParam);
    down(&MI_DISP_globalVarSem);
    pstDevRes = DISP_GET_DEVRES(DispDev);
    if (!(pstDevRes->u32Interface & (1 << E_MI_DISP_INTF_HDMI)))
    {
        DBG_ERR(4434, "Not Support HDMI output device In device %d\n!!!", DispDev);
        goto EXIT;
    }
    if (pstHdmiParam->stCsc.u32Contrast > 100 || pstHdmiParam->stCsc.u32Hue > 100
        || pstHdmiParam->stCsc.u32Saturation > 100 || pstHdmiParam->stCsc.u32Luma > 100)
    {
        DBG_WRN(4442, "hdmi param is out of scope\n");
        goto EXIT;
    }
    memset(&stHalHdmiParams, 0, sizeof(MHAL_DISP_HdmiParam_t));
    stHalHdmiParams.stCsc.eCscMatrix = (MHAL_DISP_CscMattrix_e)pstHdmiParam->stCsc.eCscMatrix;
    stHalHdmiParams.stCsc.u32Contrast = pstHdmiParam->stCsc.u32Contrast;
    stHalHdmiParams.stCsc.u32Hue = pstHdmiParam->stCsc.u32Hue;
    stHalHdmiParams.stCsc.u32Luma = pstHdmiParam->stCsc.u32Luma;
    stHalHdmiParams.stCsc.u32Saturation = pstHdmiParam->stCsc.u32Saturation;
    stHalHdmiParams.u32Sharpness = pstHdmiParam->u32Sharpness;
    if (!MHAL_DISP_DeviceSetHdmiParam(pstDevRes->pstDevObj, &stHalHdmiParams))
    {
        DBG_ERR(4455, "MHAL_DISP_DeviceSetHdmiParam!!!\n");
        goto EXIT;
    }
    memcpy(&pstDevRes->stHdmiParam, pstHdmiParam, sizeof(MI_DISP_HdmiParam_t));
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(4462);

EXIT:
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_GetCvbsParam(MI_DISP_DEV DispDev, MI_DISP_CvbsParam_t *pstCvbsParam)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DevRes_t *pstDevRes = NULL;

    DBG_ENTER_ARG(4475, "Dev %d !!!\n", DispDev);
    DISP_CHECK_DEVID(4476, DispDev);
    DISP_CHECK_POINTER(4477, pstCvbsParam);
    down(&MI_DISP_globalVarSem);
    pstDevRes = DISP_GET_DEVRES(DispDev);
    memcpy(pstCvbsParam, &pstDevRes->stCvbsParam, sizeof(MI_DISP_CvbsParam_t));
    up(&MI_DISP_globalVarSem);
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(4485);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetCvbsParam(MI_DISP_DEV DispDev, MI_DISP_CvbsParam_t *pstCvbsParam)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MHAL_DISP_CvbsParam_t stHalCvbsParams;
    MI_DISP_DevRes_t *pstDevRes = NULL;

    DBG_ENTER_ARG(4497, "Dev %d !!!\n", DispDev);
    DISP_CHECK_DEVID(4498, DispDev);
    DISP_CHECK_POINTER(4499, pstCvbsParam);
    pstDevRes = DISP_GET_DEVRES(DispDev);
    down(&MI_DISP_globalVarSem);
    memset(&stHalCvbsParams, 0, sizeof(MHAL_DISP_CvbsParam_t));
    stHalCvbsParams.bEnable = pstCvbsParam->bEnable;
    if (!MHAL_DISP_DeviceSetCvbsParam(pstDevRes->pstDevObj, &stHalCvbsParams))
    {
        DBG_ERR(4506, "MHAL_DISP_DeviceSetCvbsParam Fail!!!\n");
        goto EXIT;
    }
    memcpy(&pstDevRes->stCvbsParam, pstCvbsParam, sizeof(MI_DISP_CvbsParam_t));
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(4513);

EXIT:
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_GetLcdParam(MI_DISP_DEV DispDev, MI_DISP_LcdParam_t *pstLcdParam)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DevRes_t *pstDevRes = NULL;

    DBG_ENTER_ARG(4526, "Dev %d !!!\n", DispDev);
    DISP_CHECK_DEVID(4527, DispDev);
    DISP_CHECK_POINTER(4528, pstLcdParam);
    down(&MI_DISP_globalVarSem);
    pstDevRes = DISP_GET_DEVRES(DispDev);
    if (!(pstDevRes->u32Interface & (1 << E_MI_DISP_INTF_LCD)))
    {
        DBG_ERR(4533, "Not Support HDMI output device In device %d\n!!!", DispDev);
        goto EXIT;
    }
    memcpy(pstLcdParam, &pstDevRes->stLcdParam, sizeof(MI_DISP_LcdParam_t));
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(4540);

EXIT:
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_SetLcdParam(MI_DISP_DEV DispDev, MI_DISP_LcdParam_t *pstLcdParam)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DevRes_t *pstDevRes = NULL;
    MHAL_DISP_LcdParam_t stHalLcdParams;

    DBG_ENTER_ARG(4555, "Dev%d CscMatrix %d, Contrast %d, Hue %d, Luma %d, Saturation %d\n", DispDev,
                    pstLcdParam->stCsc.eCscMatrix, pstLcdParam->stCsc.u32Contrast, pstLcdParam->stCsc.u32Hue,
                    pstLcdParam->stCsc.u32Luma, pstLcdParam->stCsc.u32Saturation);
    DISP_CHECK_DEVID(4556, DispDev);
    DISP_CHECK_POINTER(4557, pstLcdParam);
    down(&MI_DISP_globalVarSem);
    pstDevRes = DISP_GET_DEVRES(DispDev);
    if (!(pstDevRes->u32Interface & (1 << E_MI_DISP_INTF_LCD)))
    {
        DBG_ERR(4563, "Not Support HDMI output device In device %d\n!!!", DispDev);
        goto EXIT;
    }
    if (pstLcdParam->stCsc.u32Contrast > 100 || pstLcdParam->stCsc.u32Hue > 100 || pstLcdParam->stCsc.u32Saturation > 100
        || pstLcdParam->stCsc.u32Luma > 100 || pstLcdParam->u32Sharpness > 256)
    {
        DBG_WRN(4572, "lcd param is out of scope\n");
        goto EXIT;
    }
    memset(&stHalLcdParams, 0, sizeof(MHAL_DISP_LcdParam_t));
    stHalLcdParams.stCsc.eCscMatrix = (MHAL_DISP_CscMattrix_e)pstLcdParam->stCsc.eCscMatrix;
    stHalLcdParams.stCsc.u32Contrast = pstLcdParam->stCsc.u32Contrast;
    stHalLcdParams.stCsc.u32Hue = pstLcdParam->stCsc.u32Hue;
    stHalLcdParams.stCsc.u32Luma = pstLcdParam->stCsc.u32Luma;
    stHalLcdParams.stCsc.u32Saturation = pstLcdParam->stCsc.u32Saturation;
    stHalLcdParams.u32Sharpness = pstLcdParam->u32Sharpness;
    if (!MHAL_DISP_DeviceSetLcdParam(pstDevRes->pstDevObj, &stHalLcdParams))
    {
        DBG_ERR(4585, "MHAL_DISP_DeviceSetHdmiParam!!!\n");
        goto EXIT;
    }
    memcpy(&pstDevRes->stLcdParam, pstLcdParam, sizeof(MI_DISP_LcdParam_t));
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(4592);

EXIT:
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_DeviceGetColorTempeture(MI_DISP_DEV DispDev, MI_DISP_ColorTemperature_t *pstColorTempInfo)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DevRes_t *pstDevRes = NULL;

    DBG_ENTER_ARG(4605, "Dev %d !!!\n", DispDev);
    DISP_CHECK_DEVID(4607, DispDev);
    DISP_CHECK_POINTER(4608, pstColorTempInfo);
    down(&MI_DISP_globalVarSem);
    pstDevRes = DISP_GET_DEVRES(DispDev);
    memcpy(pstColorTempInfo, &pstDevRes->stColorTempInfo, sizeof(MI_DISP_ColorTemperature_t));
    up(&MI_DISP_globalVarSem);
    s32Ret = MI_SUCCESS;
    DBG_EXIT_ARG(4618, "Dev %d, BGR offset(%d,%d,%d), BGR Color(%d,%d,%d)!!!\n", DispDev,
                       pstColorTempInfo->u16BlueOffset, pstColorTempInfo->u16GreenOffset, pstColorTempInfo->u16RedOffset,
                       pstColorTempInfo->u16BlueColor, pstColorTempInfo->u16GreenColor, pstColorTempInfo->u16RedColor);
    return s32Ret;
}

MI_S32 MI_DISP_IMPL_DeviceSetColorTempeture(MI_DISP_DEV DispDev, MI_DISP_ColorTemperature_t *pstColorTempInfo)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DevRes_t *pstDevRes = NULL;
    MHAL_DISP_ColorTempeture_t stHalColorTempInfo;

    DISP_CHECK_DEVID(4629, DispDev);
    DISP_CHECK_POINTER(4630, pstColorTempInfo);
    DBG_ENTER_ARG(4632, "Dev %d, BGR offset(%d,%d,%d), BGR Color(%d,%d,%d)!!!\n", DispDev,
                    pstColorTempInfo->u16BlueOffset, pstColorTempInfo->u16GreenOffset, pstColorTempInfo->u16RedOffset,
                    pstColorTempInfo->u16BlueColor, pstColorTempInfo->u16GreenColor, pstColorTempInfo->u16RedColor);
    pstDevRes = DISP_GET_DEVRES(DispDev);
    down(&MI_DISP_globalVarSem);
    memset(&stHalColorTempInfo, 0, sizeof(MHAL_DISP_ColorTempeture_t));
    stHalColorTempInfo.u16BlueColor = pstColorTempInfo->u16BlueColor;
    stHalColorTempInfo.u16GreenColor = pstColorTempInfo->u16GreenColor;
    stHalColorTempInfo.u16RedColor = pstColorTempInfo->u16RedColor;
    stHalColorTempInfo.u16BlueOffset = pstColorTempInfo->u16BlueOffset;
    stHalColorTempInfo.u16GreenOffset = pstColorTempInfo->u16GreenOffset;
    stHalColorTempInfo.u16RedOffset = pstColorTempInfo->u16RedOffset;
    if (!MHAL_DISP_DeviceSetColorTempeture(pstDevRes->pstDevObj, &stHalColorTempInfo))
    {
        DBG_ERR(4647, "MHAL_DISP_DeviceSetColorTempeture Fail!!!\n");
        goto EXIT;
    }
    memcpy(&pstDevRes->stColorTempInfo, pstColorTempInfo, sizeof(MI_DISP_ColorTemperature_t));
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(4655);

EXIT:
    up(&MI_DISP_globalVarSem);
    return s32Ret;
}

/* The display HAL reads a full table, also when gamma is switched off. */
static MI_U8 *_MI_DISP_CopyGammaTable(const MI_U8 *pu8User, MI_U16 u16EntryNum)
{
    MI_U8 *pu8Table = kzalloc(DISP_MAX(u16EntryNum, MI_DISP_GAMMA_ENTRY_NUM), GFP_KERNEL);

    if (pu8Table && copy_from_user(pu8Table, (const void __user *)pu8User, u16EntryNum))
    {
        kfree(pu8Table);
        pu8Table = NULL;
    }
    return pu8Table;
}

MI_S32 MI_DISP_IMPL_DeviceSetGammaParam(MI_DISP_DEV DispDev, MI_DISP_GammaParam_t *pstGammaParam)
{
    MI_S32 s32Ret = E_MI_ERR_FAILED;
    MI_DISP_DevRes_t *pstDevRes = NULL;
    MI_U8 *pu8ColorR = NULL;
    MI_U8 *pu8ColorG = NULL;
    MI_U8 *pu8ColorB = NULL;
    MHAL_DISP_GammaParam_t stHalGammaInfo;

    DBG_ENTER(4672);
    DISP_CHECK_DEVID(4673, DispDev);
    DISP_CHECK_POINTER(4674, pstGammaParam);
    pstDevRes = DISP_GET_DEVRES(DispDev);
    down(&MI_DISP_globalVarSem);
    memset(&stHalGammaInfo, 0, sizeof(MHAL_DISP_GammaParam_t));
    pu8ColorR = _MI_DISP_CopyGammaTable(pstGammaParam->pu8ColorR, pstGammaParam->u16EntryNum);
    pu8ColorG = _MI_DISP_CopyGammaTable(pstGammaParam->pu8ColorG, pstGammaParam->u16EntryNum);
    pu8ColorB = _MI_DISP_CopyGammaTable(pstGammaParam->pu8ColorB, pstGammaParam->u16EntryNum);
    if (pu8ColorR && pu8ColorG && pu8ColorB)
    {
        stHalGammaInfo.pu8ColorR = pu8ColorR;
        stHalGammaInfo.pu8ColorG = pu8ColorG;
        stHalGammaInfo.pu8ColorB = pu8ColorB;
        stHalGammaInfo.u16EntryNum = pstGammaParam->bEn ? pstGammaParam->u16EntryNum : DISP_MAX(pstGammaParam->u16EntryNum, MI_DISP_GAMMA_ENTRY_NUM);
        stHalGammaInfo.bEn = pstGammaParam->bEn;
    }
    else
    {
        DBG_ERR(4695, "copy colorR/G/B from user failed\n");
        goto EXIT;
    }
    if (MHAL_DISP_DeviceSetGammaParam(pstDevRes->pstDevObj, &stHalGammaInfo) != TRUE)
    {
        DBG_ERR(4701, "MHAL_DISP_DeviceSetGammaParam failed\n");
        goto EXIT;
    }
    memcpy(&pstDevRes->stGammaParam, pstGammaParam, sizeof(MI_DISP_GammaParam_t));
    s32Ret = MI_SUCCESS;
    DBG_EXIT_OK(4708);

EXIT:
    up(&MI_DISP_globalVarSem);
    if (pu8ColorR)
    {
        kfree(pu8ColorR);
    }
    if (pu8ColorG)
    {
        kfree(pu8ColorG);
    }
    if (pu8ColorB)
    {
        kfree(pu8ColorB);
    }
    return s32Ret;
}
