#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/fs.h>
#include <linux/uaccess.h>
#include <linux/err.h>

#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "cam_os_util_hash.h"
#include "mi_sys_internal.h"
#include "mi_common_internal.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_device.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_vpe_datatype.h"
#include "mhal_vpe_common.h"
#include "mhal_vpe.h"
#include "mhal_vpe_isp.h"
#include "mi_vpe_impl_internal.h"
#include "mi_vpe_impl.h"
#include "mi_vpe_ldc_internal.h"
#include "mi_syscfg_datatype.h"
#include "mi_syscfg.h"
#include "mi_sys_mma_miu_protect_impl.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_datatype_internal.h"
#include "mi_rgn_internal.h"
#include "mi_print.h"
#include "mi_sys_debug.h"

#define MI_VPE_MAX_CHN_NUM 2
#define MI_VPE_MAX_SCL_NUM 3
#define MI_VPE_MAX_PASS_PORT_NUM 4
#define MI_VPE_DROP_FENCE_NUM 8
#define MI_VPE_MAX_REWIND_TIME_US 1000000

#define MI_VPE_SCL_REAL_PASSID 0
#define MI_VPE_LDC_PASSID 1
#define MI_VPE_SCL_FRAME_PASSID 2
#define MI_VPE_SCL_YUVREAL_PASSID 3

#define MI_VPE_PASS_DBG_BUFFER 0x1
#define MI_VPE_PASS_DBG_FUNC_TIME 0x10
#define MI_VPE_PASS_DBG_SIDEBAND 0x20
#define MI_VPE_DEV_DBG_ISR 0x4
#define MI_VPE_DEV_DBG_ZOOM 0x40

#undef DBG_ENTER
#define DBG_ENTER(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_API, line, "\033[1;36m>>>%s[%d] \n", fmt, ##args)
#define DBG_EXIT(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_API, line, "\033[1;36m<<<%s[%d] \n", fmt, ##args)

#define MI_VPE_DBG_PRINTK(cond, line, fmt, args...)                              \
    do                                                                           \
    {                                                                            \
        if (cond)                                                                \
            CamOsPrintf(KERN_WARNING fmt, ##args);                               \
    } while (0)

#define MI_VPE_PRINTK_LEVEL(eLevel, fmt, args...) \
    do                                            \
    {                                             \
        if ((eLevel) == MI_DBG_ERR)               \
            CamOsPrintf(KERN_ERR fmt, ##args);    \
        else if ((eLevel) == MI_DBG_KMSG)         \
            CamOsPrintf(KERN_DEBUG fmt, ##args);  \
    } while (0)

#define MI_VPE_GET_TIME_US(u64Time)                                           \
    do                                                                        \
    {                                                                         \
        CamOsTimespec_t stTime1;                                              \
        CamOsGetMonotonicTime(&stTime1);                                      \
        (u64Time) = (MI_U64)stTime1.nSec * 1000000 + stTime1.nNanoSec / 1000; \
    } while (0)

#define MI_VPE_TIME_DIFF(a, b) (((a) > (b)) ? ((a) - (b)) : ((b) - (a)))

#define MI_VPE_EXEC_FUNC(line, func)                                                \
    do                                                                              \
    {                                                                               \
        if ((func) != TRUE)                                                         \
            DBG_ERR(line, "[%s %d]exec function failed\n", __FUNCTION__, line);     \
        else                                                                        \
            DBG_INFO(line, "(%s %d)exec function pass\n", __FUNCTION__, line);      \
    } while (0)

#define MI_SYS_GET_FILED_VALUE(value, startbit, bitcnt) (((value) >> (startbit)) & ((1ULL << (bitcnt)) - 1))
#define MI_SYS_SIDEBAND_MSG_TYPE_START_BIT 61
#define MI_SYS_SIDEBAND_MSG_TYPE_BIT_CNT 3
#define MI_SYS_SIDEBAND_MSG_ACK_START_BIT 60
#define MI_SYS_SIDEBAND_MSG_TYPE_PREFER_CROP_RECT 1
#define MI_SYS_SIDEBAND_MSG_TYPE_PREFER_ROTATE 2
#define MI_SYS_SIDEBAND_MSG_TYPE_PREFER_ALIGN 3
#define MI_SYS_GET_SIDEBAND_MSG_TYPE(u64SideBandMsg) \
    MI_SYS_GET_FILED_VALUE((u64SideBandMsg), MI_SYS_SIDEBAND_MSG_TYPE_START_BIT, MI_SYS_SIDEBAND_MSG_TYPE_BIT_CNT)
#define MI_SYS_SET_SIDEBAND_MSG_ACK(u64SideBandMsg) ((u64SideBandMsg) |= (1ULL << MI_SYS_SIDEBAND_MSG_ACK_START_BIT))
#define MI_SYS_GET_PREFER_ALIGN_420H(u64SideBandMsg) MI_SYS_GET_FILED_VALUE((u64SideBandMsg), 0, 8)
#define MI_SYS_GET_PREFER_ALIGN_420W(u64SideBandMsg) MI_SYS_GET_FILED_VALUE((u64SideBandMsg), 8, 8)
#define MI_SYS_GET_PREFER_ALIGN_422H(u64SideBandMsg) MI_SYS_GET_FILED_VALUE((u64SideBandMsg), 16, 8)
#define MI_SYS_GET_PREFER_ALIGN_422W(u64SideBandMsg) MI_SYS_GET_FILED_VALUE((u64SideBandMsg), 24, 8)

#define MI_VPE_ALIGN_UP(x, align) ((((x) + (align) - 1) / (align)) * (align))

#define MI_VPE_ALIGN(x, align) (((x) + (align) - 1) & ~((align) - 1))
#define MI_SYS_CLEAR_SIDEBAND_MSG_ACK(u64SideBandMsg) ((u64SideBandMsg) & ~(1ULL << MI_SYS_SIDEBAND_MSG_ACK_START_BIT))

#define MI_VPE_SCLREALPASS_ISPPORTID 3
#define MI_VPE_SCLREALPASS_IRPORTID 4
#define MI_VPE_PASS_DBG_LOOP 0x2
#define MI_VPE_PASS_DBG_PTS 0x4
#define MI_VPE_PASS_DBG_TASK 0x8
#define MI_VPE_DEV_DBG_FLOW 0x2

#define MI_VPE_ISP_DATA_SIZE (80 * 1024)

#define MI_VPE_CHECK_CHNID(line, VpeCh)                                       \
    do                                                                        \
    {                                                                         \
        if ((VpeCh) >= MI_VPE_MAX_CHN_NUM)                                    \
        {                                                                     \
            DBG_ERR(line, "VpeChn is invalid! VpeChn = %u.\n", VpeCh);        \
            return MI_ERR_VPE_INVALID_CHNID;                                  \
        }                                                                     \
    } while (0)

#define MI_VPE_RECORD_DOWN(line, pstChnRes)                                                               \
    do                                                                                                    \
    {                                                                                                     \
        (pstChnRes)->stChnMutexInfo[0].s8DownFunction = (pstChnRes)->stChnMutexInfo[1].s8DownFunction;    \
        (pstChnRes)->stChnMutexInfo[0].u32DownLine = (pstChnRes)->stChnMutexInfo[1].u32DownLine;          \
        (pstChnRes)->stChnMutexInfo[0].u64DownTime = (pstChnRes)->stChnMutexInfo[1].u64DownTime;          \
        (pstChnRes)->stChnMutexInfo[1].s8DownFunction = (const MI_U8 *)__FUNCTION__;                      \
        (pstChnRes)->stChnMutexInfo[1].u32DownLine = line;                                                \
        MI_VPE_GET_TIME_US((pstChnRes)->stChnMutexInfo[1].u64DownTime);                                   \
    } while (0)

#define MI_VPE_RECORD_UP(line, pstChnRes)                                                                 \
    do                                                                                                    \
    {                                                                                                     \
        (pstChnRes)->stChnMutexInfo[0].s8UpFunction = (pstChnRes)->stChnMutexInfo[1].s8UpFunction;        \
        (pstChnRes)->stChnMutexInfo[0].u32UpLine = (pstChnRes)->stChnMutexInfo[1].u32UpLine;              \
        (pstChnRes)->stChnMutexInfo[0].u64UpTime = (pstChnRes)->stChnMutexInfo[1].u64UpTime;              \
        (pstChnRes)->stChnMutexInfo[1].s8UpFunction = (const MI_U8 *)__FUNCTION__;                        \
        (pstChnRes)->stChnMutexInfo[1].u32UpLine = line;                                                  \
        MI_VPE_GET_TIME_US((pstChnRes)->stChnMutexInfo[1].u64UpTime);                                     \
    } while (0)

#define MI_VPE_CHN_DOWN_READ(line, pstChnRes)                    \
    do                                                           \
    {                                                            \
        MI_VPE_RECORD_DOWN(line, pstChnRes);                     \
        CamOsRwsemDownRead(&stChnnMutex[(pstChnRes)->VpeCh]);    \
    } while (0)

#define MI_VPE_CHN_UP_READ(line, pstChnRes)                      \
    do                                                           \
    {                                                            \
        MI_VPE_RECORD_UP(line, pstChnRes);                       \
        CamOsRwsemUpRead(&stChnnMutex[(pstChnRes)->VpeCh]);      \
    } while (0)

#define MI_VPE_CHN_DOWN_WRITE(line, pstChnRes)                   \
    do                                                           \
    {                                                            \
        MI_VPE_RECORD_DOWN(line, pstChnRes);                     \
        CamOsRwsemDownWrite(&stChnnMutex[(pstChnRes)->VpeCh]);   \
    } while (0)

#define MI_VPE_CHN_UP_WRITE(line, pstChnRes)                     \
    do                                                           \
    {                                                            \
        MI_VPE_RECORD_UP(line, pstChnRes);                       \
        CamOsRwsemUpWrite(&stChnnMutex[(pstChnRes)->VpeCh]);     \
    } while (0)

MS_S32 MHal_SNR_GetSwitchSensorId(MS_U8 u8SnrPad, MS_U32 *pu32SnrId);
MS_S32 MHal_SNR_SwitchSensor(MS_U8 u8SnrPad, MS_U8 u8SnrId);
MS_S32 MHal_VIF_InputMask(MS_U32 u32VifChn, MS_BOOL bMask);
MS_S32 MHal_VIF_GetInputMask(MS_U32 u32VifChn, MS_BOOL *bMask);
#define MI_VPE_MAX_PASS_NUM 3
#define MI_VPE_MAX_DEV_NUM 1
#define __MI_VPE_DEV_MAGIC__ 0x56504544
struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *proc_dir_entry);

static MI_VPE_ModRes_t _stModRes = {
    .stDevRes = {
        .bPassUseCmdq = {TRUE, FALSE, FALSE},
        .eSclLevelMode = E_MHAL_SCL_OUTPUT_MODE_SCALING_2LEVEL_MODE,
    },
};
static bool isp_support_realtime = TRUE;
module_param(isp_support_realtime, bool, 0644);
MODULE_PARM_DESC(isp_support_realtime, "1 (isp not support realtime, 1 (isp support realtime)");
static bool scl_support_realJPEIMI = TRUE;
module_param(scl_support_realJPEIMI, bool, 0644);
MODULE_PARM_DESC(scl_support_realJPEIMI, "1 (scl not support JPE IMI, 1 (scl support JPE IMI)");
static bool scl_support_HWRING = TRUE;
module_param(scl_support_HWRING, bool, 0644);
MODULE_PARM_DESC(scl_support_HWRING, "1 (scl not support VENC HWRING), 1 (scl support VENC HWRING)");

struct _MI_VPE_ISP_PARAM_BUF_HASH_ENTRY_s
{
    struct CamOsHListNode_t hentry;
    void *user_ptr;
    void *kern_ptr;
    MI_PHY phyaddr;
    MI_U32 u32size;
    pid_t tgid; /* user_ptr is an address of this program */
    MI_SYS_BufferAllocation_t *pst_buf_alloc;
    MI_SYS_USER_MAP_CTX usr_process_ctx;
};

typedef struct _MI_VPE_ISP_PARAM_BUF_HASH_ENTRY_s _MI_VPE_ISP_PARAM_BUF_HASH_ENTRY_t;

static struct CamOsHListHead_t g_mi_vpe_isp_param_buf_hash[16];
static CamOsTsem_t g_mi_vpe_isp_param_hash_semphore;
static CamOsRwsem_t stChnnMutex[MI_VPE_MAX_CHN_NUM];
static struct CamOsListHead_t gDumpTaskList = CAM_OS_LIST_HEAD_INIT(gDumpTaskList);
static MI_U32 thread_priority = 98;
module_param(thread_priority, int, 0644);
MODULE_PARM_DESC(thread_priority, "set vpe work thread priority");
static MI_U32 LDCCMDQSIZE = 0x60000;
module_param(LDCCMDQSIZE, int, 0644);
MODULE_PARM_DESC(LDCCMDQSIZE, "Vpe set Ldc pass cmdq buffer size");

MI_S32 MI_VPE_IMPL_DestroyChannel(MI_VPE_CHANNEL VpeCh);
MI_S32 MI_VPE_IMPL_StartChannel(MI_VPE_CHANNEL VpeCh);
MI_S32 MI_VPE_IMPL_StopChannel(MI_VPE_CHANNEL VpeCh);
MI_S32 MI_VPE_IMPL_DisablePort(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort);
MI_S32 MI_VPE_IMPL_SetPortMode(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_VPE_PortMode_t *pstVpeMode);
MI_S32 MI_VPE_IMPL_GetPortMode(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_VPE_PortMode_t *pstVpeMode);
MI_S32 MI_VPE_IMPL_SkipFrame(MI_VPE_CHANNEL VpeCh, MI_U32 u32FrameNum);

void TRANS_PIXEL_TOSTRING(MI_SYS_PixelFormat_e ePixel, char *sPixel)
{
    if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
        strcpy(sPixel, "YUV422YUYV");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY)
        strcpy(sPixel, "YUV422UYVY");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU)
        strcpy(sPixel, "YUV422YVYU");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
        strcpy(sPixel, "YUV422VYUY");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_ARGB8888)
        strcpy(sPixel, "ARGB8888");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_ABGR8888)
        strcpy(sPixel, "ABGR8888");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_BGRA8888)
        strcpy(sPixel, "BGRA8888");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_RGB565)
        strcpy(sPixel, "RGB565");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_ARGB1555)
        strcpy(sPixel, "ARGB1555");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_ARGB4444)
        strcpy(sPixel, "ARGB4444");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_I2)
        strcpy(sPixel, "I2");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_I4)
        strcpy(sPixel, "I4");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_I8)
        strcpy(sPixel, "I8");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422)
        strcpy(sPixel, "YUV422SP");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
        strcpy(sPixel, "YUV420SP");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21)
        strcpy(sPixel, "NV21");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_YUV_MST_420)
        strcpy(sPixel, "MST420");
    else if (ePixel == E_MI_SYS_PIXEL_FRAME_FORMAT_MAX)
        strcpy(sPixel, "MAX");
    else
        sprintf(sPixel, "%s_%s",
                (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_PIXEL_BAYERID_RG ? "RG" :
                (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_PIXEL_BAYERID_GR ? "GR" :
                (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_PIXEL_BAYERID_BG ? "BG" :
                (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_PIXEL_BAYERID_GB ? "GB" :
                (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_PIXEL_RGBIR_R0 ? "R0" :
                (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_PIXEL_RGBIR_G0 ? "G0" :
                (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_PIXEL_RGBIR_B0 ? "B0" :
                (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_PIXEL_RGBIR_G1 ? "G1" :
                (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_PIXEL_RGBIR_G2 ? "G2" :
                (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_PIXEL_RGBIR_I0 ? "I0" :
                (ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX == E_MI_SYS_PIXEL_RGBIR_G3 ? "G3" : "I1",
                (ePixel >= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_8BPP, 0) && ePixel < RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_10BPP, 0)) ? "8BPP" :
                (ePixel >= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_10BPP, 0) && ePixel < RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_12BPP, 0)) ? "10BPP" :
                (ePixel >= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_12BPP, 0) && ePixel < RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_14BPP, 0)) ? "12BPP" :
                (ePixel >= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_14BPP, 0) && ePixel < RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_16BPP, 0)) ? "14BPP" :
                (ePixel >= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_16BPP, 0) && ePixel < RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_MAX, 0)) ? "16BPP" :
                (ePixel >= RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_MAX, 0) && ePixel < RGB_BAYER_PIXEL(E_MI_SYS_DATA_PRECISION_MAX, E_MI_SYS_PIXEL_BAYERID_MAX)) ? "MAX" : "ERROR");
}

static MS_S32 _MI_VPE_IMPL_MiSysAlloc(MS_U8 *pu8Name, MS_U32 u32Size, MS_PHYADDR *phyAddr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    MI_SYS_BUG_ON(425, NULL == phyAddr);

    s32Ret = mi_sys_PrivateDevChnHeapAlloc(E_MI_MODULE_ID_VPE, 0, 0, pu8Name ? pu8Name : (MI_U8 *)"vpe-mhal", u32Size, phyAddr, FALSE);

    if (pstDevRes->bProtectBuff == TRUE && pu8Name != NULL
        && !strcmp((char *)pu8Name, (char *)pstDevRes->s8ProtectBuffName))
    {
        MS_PHYADDR phyprotect = *phyAddr;

        mi_sys_SetMiuProtect(0, 3, pstDevRes->s8IPClientId, (phyprotect + 0x1FFF) & ~0x1FFF,
                             (phyprotect + u32Size) & ~0x1FFF, TRUE);
        pstDevRes->u32ProtectBuffSize = u32Size;
        pstDevRes->phyProtectBuff = phyprotect;
    }

    return s32Ret;
}

static MS_S32 _MI_VPE_IMPL_MiSysFree(MS_PHYADDR phyAddr)
{
    MS_S32 s32Ret = MI_SUCCESS;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    if (pstDevRes->bProtectBuff == TRUE && phyAddr == pstDevRes->phyProtectBuff)
    {
        mi_sys_SetMiuProtect(0, 3, pstDevRes->s8IPClientId, (phyAddr + 0x1FFF) & ~0x1FFF,
                             (phyAddr + pstDevRes->u32ProtectBuffSize) & ~0x1FFF, FALSE);
    }

    s32Ret = mi_sys_PrivateDevChnHeapFree(E_MI_MODULE_ID_VPE, 0, 0, phyAddr);

    return s32Ret;
}

static MS_S32 _MI_VPE_IMPL_MiSysFlashCache(void *pVirtAddr, MS_U32 u32Size)
{
    MI_SYS_BUG_ON(471, NULL == pVirtAddr);

    return mi_sys_VFlushInvCache(pVirtAddr, u32Size);
}

static void *_MI_VPE_IMPL_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache)
{
    return mi_sys_Vmap(u64PhyAddr, u32Size, bCache);
}

static void _MI_VPE_IMPL_MiSysUnMap(void *pVirtAddr)
{
    MI_SYS_BUG_ON(483, NULL == pVirtAddr);

    mi_sys_UnVmap(pVirtAddr);
}

unsigned long _mi_vpe_time_diff(unsigned long start, unsigned long end)
{
    return end - start;
}

static MI_S32 _MI_VPE_TransPixelFormatToBayerId(MI_SYS_PixelFormat_e eSysPixelFormat, MI_SYS_BayerId_e *peBayerId,
                                                MI_SYS_DataPrecision_e *peBitMode)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (eSysPixelFormat < E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE)
    {
        DBG_ERR(508, "sys Pixel %d err\n", eSysPixelFormat);
        s32Ret = MI_ERR_VPE_NOT_SUPPORT;
    }
    else
    {
        *peBitMode = (eSysPixelFormat - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) / E_MI_SYS_PIXEL_BAYERID_MAX;
        *peBayerId = (eSysPixelFormat - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE) % E_MI_SYS_PIXEL_BAYERID_MAX;
    }

    return s32Ret;
}

static MI_S32 _MI_VPE_TransMIPixelFrmotToMhal(MI_SYS_BayerId_e eBayerId, MI_SYS_DataPrecision_e eBitMode, MHalPixelFormat_e *peMhalPixel,
                                              MHalDataPrecision_e *peMhalPre)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (eBayerId)
    {
        case E_MI_SYS_PIXEL_BAYERID_RG:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGB_BAYER_RG;
            break;
        case E_MI_SYS_PIXEL_BAYERID_GR:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGB_BAYER_GR;
            break;
        case E_MI_SYS_PIXEL_BAYERID_BG:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGB_BAYER_BG;
            break;
        case E_MI_SYS_PIXEL_BAYERID_GB:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGB_BAYER_GB;
            break;
        case E_MI_SYS_PIXEL_RGBIR_R0:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_R0;
            break;
        case E_MI_SYS_PIXEL_RGBIR_G0:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_G0;
            break;
        case E_MI_SYS_PIXEL_RGBIR_B0:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_B0;
            break;
        case E_MI_SYS_PIXEL_RGBIR_G1:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_G1;
            break;
        case E_MI_SYS_PIXEL_RGBIR_G2:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_G2;
            break;
        case E_MI_SYS_PIXEL_RGBIR_I0:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_I0;
            break;
        case E_MI_SYS_PIXEL_RGBIR_G3:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_G3;
            break;
        case E_MI_SYS_PIXEL_RGBIR_I1:
            *peMhalPixel = E_MHAL_PIXEL_FRAME_RGBIR_I1;
            break;
        default:
            DBG_ERR(560, "sys pixel format %d err\n", eBayerId);
            s32Ret = MI_ERR_VPE_NOT_SUPPORT;
            break;
    }

    switch (eBitMode)
    {
        case E_MI_SYS_DATA_PRECISION_8BPP:
            *peMhalPre = E_MHAL_DATA_PRECISION_8BPP;
            break;
        case E_MI_SYS_DATA_PRECISION_10BPP:
            *peMhalPre = E_MHAL_DATA_PRECISION_10BPP;
            break;
        case E_MI_SYS_DATA_PRECISION_12BPP:
            *peMhalPre = E_MHAL_DATA_PRECISION_12BPP;
            break;
        case E_MI_SYS_DATA_PRECISION_14BPP:
            *peMhalPre = E_MHAL_DATA_PRECISION_14BPP;
            break;
        case E_MI_SYS_DATA_PRECISION_16BPP:
            *peMhalPre = E_MHAL_DATA_PRECISION_16BPP;
            break;
        default:
            DBG_ERR(583, "sys eBitMode %d err\n", eBitMode);
            s32Ret = MI_ERR_VPE_NOT_SUPPORT;
            break;
    }

    return s32Ret;
}

static noinline MI_S32 _MI_VPE_TransPixelFormatToMhal(MI_SYS_PixelFormat_e eSysPixelFormat, MHalPixelFormat_e *peMhalPixel,
                                             MHalDataPrecision_e *peMhalPre)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_BayerId_e eBayerId = E_MI_SYS_PIXEL_BAYERID_MAX;
    MI_SYS_DataPrecision_e eBitMode = E_MI_SYS_DATA_PRECISION_MAX;

    if (eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV
        || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_UYVY || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YVYU
        || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_VYUY)
    {
        *peMhalPixel = (MHalPixelFormat_e)eSysPixelFormat;
        *peMhalPre = E_MHAL_DATA_PRECISION_16BPP;
    }
    else
    {
        s32Ret = _MI_VPE_TransPixelFormatToBayerId(eSysPixelFormat, &eBayerId, &eBitMode);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(610, "Trans pixelformat %d To BayerId Fail\n", eSysPixelFormat);
        }
        s32Ret = _MI_VPE_TransMIPixelFrmotToMhal(eBayerId, eBitMode, peMhalPixel, peMhalPre);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(616, "Trans bayerid %d, bitmode %d To mhal Fail\n", eBayerId, eBitMode);
        }
    }

    return s32Ret;
}

static MI_S32 _MI_VPE_ProtectOutBuffer(MI_SYS_BufInfo_t *pstOutputPortBufInfo, MI_VPE_PortDebugInfo_t *pstPortDbgInfo, MI_BOOL bProtect)
{
    if (pstPortDbgInfo->bProtectBuff && pstOutputPortBufInfo)
    {
        char *pu8ProtectId = pstPortDbgInfo->sIPClientId;
        MI_PHY phyStartAddr = mi_sys_Miu2Cpu_BusAddr(pstOutputPortBufInfo->stFrameData.phyAddr[0]);
        MI_U32 u32Size = pstOutputPortBufInfo->stFrameData.u32BufSize;

        mi_sys_SetMiuProtect(0, 3, pu8ProtectId, (phyStartAddr + 0x1FFF) & ~0x1FFF, (phyStartAddr + u32Size) & ~0x1FFF, bProtect);
    }

    if (bProtect == FALSE)
    {
        pstPortDbgInfo->bProtectBuff = pstPortDbgInfo->bProcSetProtect;
    }

    return MI_SUCCESS;
}

static noinline MI_BOOL _MI_VPE_CheckInputChanged(mi_vpe_InBuffInfo_t *pstRealSrcWin, mi_sys_ChnInputTaskInfo_t *pstInputTask)
{
    MI_BOOL bRet = FALSE;

    if (pstRealSrcWin->u16Width != pstInputTask->pastInputPortBufInfo[0]->stFrameData.stContentCropWindow.u16Width
        || pstRealSrcWin->u16Height != pstInputTask->pastInputPortBufInfo[0]->stFrameData.stContentCropWindow.u16Height
        || pstRealSrcWin->eCompressMode != pstInputTask->pastInputPortBufInfo[0]->stFrameData.eCompressMode
        || pstRealSrcWin->ePixelFormat != pstInputTask->pastInputPortBufInfo[0]->stFrameData.ePixelFormat)
    {
        DBG_KMSG(726, "chn %d, input change, (width,height,compress,pixel): org(%d,%d,%d,%d), cur(%d,%d,%d,%d) \n", pstInputTask->u32ChnId,
                 pstRealSrcWin->u16Width, pstRealSrcWin->u16Height, pstRealSrcWin->eCompressMode, pstRealSrcWin->ePixelFormat,
                 pstInputTask->pastInputPortBufInfo[0]->stFrameData.stContentCropWindow.u16Width,
                 pstInputTask->pastInputPortBufInfo[0]->stFrameData.stContentCropWindow.u16Height,
                 pstInputTask->pastInputPortBufInfo[0]->stFrameData.eCompressMode, pstInputTask->pastInputPortBufInfo[0]->stFrameData.ePixelFormat);
        pstRealSrcWin->u16Width = pstInputTask->pastInputPortBufInfo[0]->stFrameData.stContentCropWindow.u16Width;
        pstRealSrcWin->u16Height = pstInputTask->pastInputPortBufInfo[0]->stFrameData.stContentCropWindow.u16Height;
        pstRealSrcWin->eCompressMode = pstInputTask->pastInputPortBufInfo[0]->stFrameData.eCompressMode;
        pstRealSrcWin->ePixelFormat = pstInputTask->pastInputPortBufInfo[0]->stFrameData.ePixelFormat;
        bRet = TRUE;
    }
    pstRealSrcWin->u32Stride[0] = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u32Stride[0];

    return bRet;
}

static MI_BOOL _MI_VPE_CheckRotationChanged(MI_U32 chnId)
{
    MI_BOOL bRet = FALSE;
    MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[chnId];

    if (pstChnRes->eRealRotationType != pstChnRes->eMutexRotationType)
    {
        DBG_KMSG(747, "chn %d, rot change eRealRotationType: %d, eRotationType: %d.\n", chnId, pstChnRes->eRealRotationType,
                 pstChnRes->eMutexRotationType);
        pstChnRes->eRealRotationType = pstChnRes->eMutexRotationType;
        bRet = TRUE;
    }

    return bRet;
}

MI_S32 _MI_VPE_GetSclPortRes(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_VPE_SclPortRes_t **pstSclPortRes);

static void _MI_VPE_CalcStride(MI_SYS_DataPrecision_e eDataPre, MI_U16 u16Width, MI_U32 *pu32stride)
{
    switch (eDataPre)
    {
        case E_MI_SYS_DATA_PRECISION_8BPP:
        {
            MI_U8 denomt = 16;

            *pu32stride = min((u16Width + denomt - 1) / denomt, 0xfff) * 16;
        }
        break;
        case E_MI_SYS_DATA_PRECISION_10BPP:
        {
            MI_U8 denomt = 64;

            *pu32stride = min((u16Width + denomt - 1) / denomt * 5, 0xfff) * 16;
        }
        break;
        case E_MI_SYS_DATA_PRECISION_12BPP:
        {
            MI_U8 denomt = 32;

            *pu32stride = min((u16Width + denomt - 1) / denomt * 3, 0xfff) * 16;
        }
        break;
        case E_MI_SYS_DATA_PRECISION_14BPP:
        case E_MI_SYS_DATA_PRECISION_16BPP:
        {
            MI_U8 denomt = 8;

            *pu32stride = min((u16Width + denomt - 1) / denomt, 0xfff) * 16;
        }
        break;
        default:
            DBG_ERR(656, "DataPrec %d err param \n", eDataPre);
            *pu32stride = 0;
            break;
    }
}

static void _MI_VPE_CheckVifMask(MI_VPE_ChnRes_t *pstChnRes)
{
    MI_U16 u16CheckCount = 100;
    MI_BOOL bVifMask = FALSE;

    do
    {
        MHal_VIF_GetInputMask(pstChnRes->u32VifChn, &bVifMask);
        if (bVifMask == TRUE)
            break;
        u16CheckCount--;
        CamOsMsSleep(10);
    } while (u16CheckCount);
    if (bVifMask == FALSE)
    {
        DBG_ERR(701, "isp input change but vif is unmask, check 10ms *100 fail, u16CheckCount %d, force mask\n", u16CheckCount);
        MHal_VIF_InputMask(pstChnRes->u32VifChn, TRUE);
        CamOsMsSleep(30);
    }
    pstChnRes->bNeedVifUnMask = TRUE;
}

static MI_BOOL _MI_VPE_CheckIspMirrorFlipChanged(MI_U32 chnId)
{
    MI_BOOL bRet = FALSE;
    MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[chnId];

    if (pstChnRes->bRealIspMirror != pstChnRes->stMutexChnnPara.bMirror || pstChnRes->bRealIspFlip != pstChnRes->stMutexChnnPara.bFlip)
    {
        DBG_KMSG(762, "chn %d, isp mirror/flip change, realmirror/flip  %d/%d, mirror/flip %d/%d\n", chnId, pstChnRes->bRealIspMirror,
                 pstChnRes->bRealIspFlip, pstChnRes->stMutexChnnPara.bMirror, pstChnRes->stMutexChnnPara.bFlip);
        pstChnRes->bRealIspMirror = pstChnRes->stMutexChnnPara.bMirror;
        pstChnRes->bRealIspFlip = pstChnRes->stMutexChnnPara.bFlip;
        bRet = TRUE;
    }

    return bRet;
}

static noinline MHalVpeIspRotationType_e _MI_VPE_GetIspRotType(MI_BOOL bMirror, MI_BOOL bFlip, MI_SYS_Rotate_e eRot)
{
    MHalVpeIspRotationType_e eMhalIspRotType = E_MHAL_ISP_ROTATION_TYPE;

    if (eRot == E_MI_SYS_ROTATE_NONE)
    {
        if (bMirror == FALSE && bFlip == FALSE)
            eMhalIspRotType = E_MHAL_ISP_ROTATION_Off;
        else if (bMirror == TRUE && bFlip == TRUE)
            eMhalIspRotType = E_MHAL_ISP_ROTATION_180;
        else if (bMirror == TRUE && bFlip == FALSE)
            eMhalIspRotType = E_MHAL_ISP_MIRROR;
        else if (bMirror == FALSE && bFlip == TRUE)
            eMhalIspRotType = E_MHAL_ISP_FLIP;
    }
    else if (eRot == E_MI_SYS_ROTATE_180)
    {
        if (bMirror == TRUE && bFlip == TRUE)
            eMhalIspRotType = E_MHAL_ISP_ROTATION_Off;
        else if (bMirror == FALSE && bFlip == FALSE)
            eMhalIspRotType = E_MHAL_ISP_ROTATION_180;
        else if (bMirror == TRUE && bFlip == FALSE)
            eMhalIspRotType = E_MHAL_ISP_FLIP;
        else if (bMirror == FALSE && bFlip == TRUE)
            eMhalIspRotType = E_MHAL_ISP_MIRROR;
    }
    else if (eRot == E_MI_SYS_ROTATE_90)
    {
        if (bMirror == FALSE && bFlip == FALSE)
            eMhalIspRotType = E_MHAL_ISP_ROTATION_90;
        else if (bMirror == TRUE && bFlip == TRUE)
            eMhalIspRotType = E_MHAL_ISP_ROTATION_270;
        else if (bMirror == TRUE && bFlip == FALSE)
            eMhalIspRotType = E_MHAL_ISP_ROTATION_90_MIRROR;
        else if (bMirror == FALSE && bFlip == TRUE)
            eMhalIspRotType = E_MHAL_ISP_ROTATION_270_MIRROR;
    }
    else if (eRot == E_MI_SYS_ROTATE_270)
    {
        if (bMirror == TRUE && bFlip == TRUE)
            eMhalIspRotType = E_MHAL_ISP_ROTATION_90;
        else if (bMirror == FALSE && bFlip == FALSE)
            eMhalIspRotType = E_MHAL_ISP_ROTATION_270;
        else if (bMirror == TRUE && bFlip == FALSE)
            eMhalIspRotType = E_MHAL_ISP_ROTATION_270_MIRROR;
        else if (bMirror == FALSE && bFlip == TRUE)
            eMhalIspRotType = E_MHAL_ISP_ROTATION_90_MIRROR;
    }

    if (eMhalIspRotType == E_MHAL_ISP_ROTATION_TYPE)
    {
        DBG_ERR(824, "ROT %d, mirror %d, flip %d err param \n", eRot, bMirror, bFlip);
    }

    return eMhalIspRotType;
}

static MI_BOOL _MI_VPE_CheckChannelCropChanged(MI_U32 chnId, MI_U16 u16SrcWidth, MI_U16 u16SrcHeight)
{
    MI_BOOL bRet = FALSE;
    MI_SYS_WindowRect_t stRealCrop;
    MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[chnId];

    if (pstChnRes->stMutexCropWin.u16Width == 0 || pstChnRes->stMutexCropWin.u16Height == 0)
    {
        pstChnRes->stMutexCropWin.u16Width = u16SrcWidth;
        pstChnRes->stMutexCropWin.u16Height = u16SrcHeight;
    }
    stRealCrop = pstChnRes->stMutexCropWin;
    if (stRealCrop.u16X + stRealCrop.u16Width > u16SrcWidth)
    {
        DBG_ERR(845, "Channel Crop x %d, width %d > src width %d \n", pstChnRes->stMutexCropWin.u16X, pstChnRes->stMutexCropWin.u16Width, u16SrcWidth);
        stRealCrop.u16X = 0;
        stRealCrop.u16Width = u16SrcWidth;
        pstChnRes->stCropWin.u16X = 0;
        pstChnRes->stCropWin.u16Width = u16SrcWidth;
    }
    if (stRealCrop.u16Y + stRealCrop.u16Height > u16SrcHeight)
    {
        DBG_ERR(860, "Channel Crop y %d, height %d > src height %d \n", pstChnRes->stMutexCropWin.u16Y, pstChnRes->stMutexCropWin.u16Height, u16SrcHeight);
        stRealCrop.u16Y = 0;
        stRealCrop.u16Height = u16SrcHeight;
        pstChnRes->stCropWin.u16Y = 0;
        pstChnRes->stCropWin.u16Height = u16SrcHeight;
    }
    stRealCrop.u16X = MI_VPE_ALIGN(stRealCrop.u16X, 2);
    stRealCrop.u16Y = MI_VPE_ALIGN(stRealCrop.u16Y, 2);
    stRealCrop.u16Width = stRealCrop.u16Width & ~7;
    stRealCrop.u16Height = stRealCrop.u16Height & ~1;
    if (pstChnRes->stRealHWCrop.u16Width != stRealCrop.u16Width || pstChnRes->stRealHWCrop.u16Height != stRealCrop.u16Height
        || pstChnRes->stRealHWCrop.u16X != stRealCrop.u16X || pstChnRes->stRealHWCrop.u16Y != stRealCrop.u16Y)
    {
        DBG_KMSG(887, "channel %d crop change,src(%dx%d) org crop(%d, %d, %d, %d), cur Crop(%d, %d, %d, %d) \n", chnId, u16SrcWidth,
                 u16SrcHeight, pstChnRes->stRealHWCrop.u16X, pstChnRes->stRealHWCrop.u16Y, pstChnRes->stRealHWCrop.u16Width,
                 pstChnRes->stRealHWCrop.u16Height, stRealCrop.u16X, stRealCrop.u16Y, stRealCrop.u16Width, stRealCrop.u16Height);
        pstChnRes->stRealHWCrop = stRealCrop;
        bRet = TRUE;
    }

    return bRet;
}

static MHalVpeWDMAType_e MI_VPE_GetDmaType(MI_VPE_SclPortRes_t *pstPortRes)
{
    MHalVpeWDMAType_e eDmaType = E_MHAL_VPE_WDMA_TYPE_NORMAL;

    if (pstPortRes->ePhySignalType == REALTIME_FRAME_DATA)
    {
        eDmaType = E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_IMI;
    }
    else if (pstPortRes->ePhySignalType == RINGBUF_FRAME_DATA)
    {
        if (pstPortRes->ePortBackEndType == E_MI_VPE_PORT_VENC_ES)
            eDmaType = E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING;
        else if (pstPortRes->ePortBackEndType == E_MI_VPE_PORT_VENC_JPEG)
            eDmaType = E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI;
    }

    return eDmaType;
}

MI_S32 _MI_VPE_CheckPortCropInfo(MI_VPE_SclRes_t *pstSclRes, MI_U8 u8PortId, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                 MI_SYS_WindowRect_t *pstPortCropInfo)
{
    MI_SYS_WindowSize_t stSrcWin;

    memset(&stSrcWin, 0, sizeof(MI_SYS_WindowSize_t));
    stSrcWin.u16Width = pstSclRes->stSclInputCfg.u16Width;
    stSrcWin.u16Height = pstSclRes->stSclInputCfg.u16Height;
    if (u8PortId == 2 && pstOutputTask->pastOutputPortBufInfo[1]
        && (pstSclRes->eSclOutPutMode & E_MHAL_SCL_OUTPUT_MODE_SCALING_2LEVEL_MODE))
    {
        stSrcWin.u16Width = pstOutputTask->pastOutputPortBufInfo[1]->stFrameData.u16Width;
        stSrcWin.u16Height = pstOutputTask->pastOutputPortBufInfo[1]->stFrameData.u16Height;
    }

    if (pstPortCropInfo->u16X + pstPortCropInfo->u16Width > stSrcWin.u16Width)
    {
        DBG_ERR(946, "port %d set portcrop x %d, width %d > srcwin width %d use src rect\n", u8PortId, pstPortCropInfo->u16X,
                pstPortCropInfo->u16Width, stSrcWin.u16Width);
        pstPortCropInfo->u16X = 0;
        pstPortCropInfo->u16Width = stSrcWin.u16Width;
        pstSclRes->stSclPortRes[u8PortId].stPortCrop.u16X = 0;
        pstSclRes->stSclPortRes[u8PortId].stPortCrop.u16Width = stSrcWin.u16Width;
    }
    if (pstPortCropInfo->u16Y + pstPortCropInfo->u16Height > stSrcWin.u16Height)
    {
        DBG_ERR(956, "port %d set portcrop  y %d, height %d > srcwin height %d use src rect\n", u8PortId, pstPortCropInfo->u16Y,
                pstPortCropInfo->u16Height, stSrcWin.u16Height);
        pstPortCropInfo->u16Y = 0;
        pstPortCropInfo->u16Height = stSrcWin.u16Height;
        pstSclRes->stSclPortRes[u8PortId].stPortCrop.u16Y = 0;
        pstSclRes->stSclPortRes[u8PortId].stPortCrop.u16Height = stSrcWin.u16Height;
    }

    return MI_SUCCESS;
}

static MI_BOOL _MI_VPE_CheckPortMirrorFlipChange(MI_VPE_SclPortRes_t *pstSclPortRes)
{
    MI_BOOL bRet = FALSE;

    if (pstSclPortRes->stRealPortMode.bMirror != pstSclPortRes->stMutexPortMode.bMirror
        || pstSclPortRes->stRealPortMode.bFlip != pstSclPortRes->stMutexPortMode.bFlip)
    {
        DBG_KMSG(976, "port %d mirror/flip change, org(%d,%d), cur(%d,%d)\n", pstSclPortRes->u8PortId, pstSclPortRes->stRealPortMode.bMirror,
                 pstSclPortRes->stRealPortMode.bFlip, pstSclPortRes->stMutexPortMode.bMirror, pstSclPortRes->stMutexPortMode.bFlip);
        pstSclPortRes->stRealPortMode.bMirror = pstSclPortRes->stMutexPortMode.bMirror;
        pstSclPortRes->stRealPortMode.bFlip = pstSclPortRes->stMutexPortMode.bFlip;
        bRet = TRUE;
    }

    return bRet;
}

static MI_S32 _MI_VPE_SclAttrConfig(MI_VPE_SclRes_t *pstSclRes, MI_U8 u8PortId, MI_U8 u8MhalPortId, MI_SYS_FrameData_PhySignalType ePhylayoutType, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                    MI_VPE_ChnRes_t *pstChnRes)
{
    MI_VPE_SclPortRes_t *pstSclPortRes = NULL;
    MHalVpeDmaPort_e eMhalPort = (MHalVpeDmaPort_e)u8MhalPortId;
    MI_U32 u32Width, u32Height;
    MI_SYS_FrameData_t *pstFrameData;
    MHalVpeSclPreCropConfig_t stSclPreCrop;

    memset(&stSclPreCrop, 0, sizeof(MHalVpeSclPreCropConfig_t));
    pstFrameData = &pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFrameData;
    _MI_VPE_GetSclPortRes(pstOutputTask->u32ChnId, u8MhalPortId, &pstSclPortRes);
    u32Width = pstSclPortRes->stMutexShowPosition.u16Width;
    u32Height = ePhylayoutType == RINGBUF_FRAME_DATA ? pstFrameData->u16RingBufRealTotalHeight :
                pstSclPortRes->stMutexShowPosition.u16Height;
    if (pstSclPortRes->stRealPortMode.ePixelFormat != pstFrameData->ePixelFormat || pstSclPortRes->ePhySignalType != ePhylayoutType)
    {
        MHalVpeSclDmaConfig_t stDmaCfg;

        memset(&stDmaCfg, 0, sizeof(MHalVpeSclDmaConfig_t));
        pstSclPortRes->ePhySignalType = ePhylayoutType;
        stDmaCfg.enCompress = (MHalPixelCompressMode_e)pstFrameData->eCompressMode;
        stDmaCfg.enFormat = (MHalPixelFormat_e)pstFrameData->ePixelFormat;
        stDmaCfg.enPort = eMhalPort;
        stDmaCfg.enWdmaType = MI_VPE_GetDmaType(pstSclPortRes);
        DBG_KMSG(1037, "chn %d pass %d MHalVpeSclDmaPortConfig: enPort: %d, enCompress: %d, enFormat: %d, dmatype %d，MatchLine %d\n", pstOutputTask->u32ChnId, pstChnRes->stPortRes[eMhalPort].u8PassId, stDmaCfg.enPort, stDmaCfg.enCompress,
                 stDmaCfg.enFormat, stDmaCfg.enWdmaType, stDmaCfg.u16MatchLine);
        if (MHalVpeSclDmaPortConfig(pstSclRes->pSclCtx, &stDmaCfg) != TRUE)
        {
            DBG_ERR(1045, "Ch: %d port %d set SclDmaPortConfig fail.\n", pstChnRes->VpeCh, eMhalPort);
        }
        else
        {
            pstSclPortRes->stRealPortMode.ePixelFormat = pstFrameData->ePixelFormat;
        }
    }

    if (pstSclPortRes->stRealPortMode.u16Width != u32Width || pstSclPortRes->stRealPortMode.u16Height != u32Height)
    {
        MHalVpeSclOutputSizeConfig_t stOutputSize;

        memset(&stOutputSize, 0, sizeof(MHalVpeSclOutputSizeConfig_t));
        pstSclPortRes->stRealPortMode.u16Width = u32Width;
        pstSclPortRes->stRealPortMode.u16Height = u32Height;
        stOutputSize.enOutPort = eMhalPort;
        stOutputSize.u16Width = pstSclPortRes->stRealPortMode.u16Width;
        stOutputSize.u16Height = pstSclPortRes->stRealPortMode.u16Height;
        DBG_KMSG(1063, "chn %d pass %d MHalVpeSclPortSizeConfig: enOutPort: %d, u16Width: %u, u16Height: %d\n", pstOutputTask->u32ChnId,
                 pstChnRes->stPortRes[eMhalPort].u8PassId, stOutputSize.enOutPort, stOutputSize.u16Width, stOutputSize.u16Height);
        MI_VPE_EXEC_FUNC(1065, MHalVpeSclPortSizeConfig(pstSclRes->pSclCtx, &stOutputSize));
    }

    if (pstSclPortRes->stMutexPortCrop.u16X != pstSclPortRes->stRealPortCrop.u16X
        || pstSclPortRes->stMutexPortCrop.u16Y != pstSclPortRes->stRealPortCrop.u16Y
        || pstSclPortRes->stMutexPortCrop.u16Width != pstSclPortRes->stRealPortCrop.u16Width
        || pstSclPortRes->stMutexPortCrop.u16Height != pstSclPortRes->stRealPortCrop.u16Height)
    {
        _MI_VPE_CheckPortCropInfo(pstSclRes, u8MhalPortId, pstOutputTask, &pstSclPortRes->stMutexPortCrop);
        if (pstSclPortRes->stMutexPortCrop.u16Width && pstSclPortRes->stMutexPortCrop.u16Height)
        {
            stSclPreCrop.stCropInfo.bCropEn = TRUE;
        }
        else
        {
            stSclPreCrop.stCropInfo.bCropEn = FALSE;
        }
        pstSclPortRes->stRealPortCrop = pstSclPortRes->stMutexPortCrop;
        stSclPreCrop.enPort = eMhalPort;
        stSclPreCrop.stCropInfo.stCropWin.u16X = pstSclPortRes->stRealPortCrop.u16X;
        stSclPreCrop.stCropInfo.stCropWin.u16Y = pstSclPortRes->stRealPortCrop.u16Y;
        stSclPreCrop.stCropInfo.stCropWin.u16Width = pstSclPortRes->stRealPortCrop.u16Width;
        stSclPreCrop.stCropInfo.stCropWin.u16Height = pstSclPortRes->stRealPortCrop.u16Height;
        DBG_KMSG(1090, "chn %d, pass %d MHalVpeSclPreCropConfig port%d realcrop enable %d (%d,%d,%d,%d)\n", pstOutputTask->u32ChnId,
                 pstChnRes->stPortRes[eMhalPort].u8PassId, stSclPreCrop.enPort, stSclPreCrop.stCropInfo.bCropEn,
                 stSclPreCrop.stCropInfo.stCropWin.u16X, stSclPreCrop.stCropInfo.stCropWin.u16Y, stSclPreCrop.stCropInfo.stCropWin.u16Width,
                 stSclPreCrop.stCropInfo.stCropWin.u16Height);
        MI_VPE_EXEC_FUNC(1092, MHalVpeSclPreCropConfig(pstSclRes->pSclCtx, &stSclPreCrop));
    }

    if (_MI_VPE_CheckPortMirrorFlipChange(pstSclPortRes))
    {
        MHalVpeSclPortMirrorFlipConfig_t stMhalPortMirrorFlip;

        memset(&stMhalPortMirrorFlip, 0, sizeof(MHalVpeSclPortMirrorFlipConfig_t));
        stMhalPortMirrorFlip.enOutPort = eMhalPort;
        stMhalPortMirrorFlip.bMirror = pstSclPortRes->stRealPortMode.bMirror;
        stMhalPortMirrorFlip.bFlip = pstSclPortRes->stRealPortMode.bFlip;
        DBG_KMSG(1102, "chn %d, pass %d MHalVpeSclPortMirrorFlipConfig enOutPort:%d, bMirror:%d, bFlip:%d\n", pstOutputTask->u32ChnId,
                 pstChnRes->stPortRes[eMhalPort].u8PassId, stMhalPortMirrorFlip.enOutPort, stMhalPortMirrorFlip.bMirror,
                 stMhalPortMirrorFlip.bFlip);
        MI_VPE_EXEC_FUNC(1103, MHalVpeSclPortMirrorFlipConfig(pstSclRes->pSclCtx, &stMhalPortMirrorFlip));
    }

    if (stSclPreCrop.stCropInfo.bCropEn == TRUE)
    {
        pstSclRes->stSclPortRes[eMhalPort].stHVSPInSize.u16Width = stSclPreCrop.stCropInfo.stCropWin.u16Width;
        pstSclRes->stSclPortRes[eMhalPort].stHVSPInSize.u16Height = stSclPreCrop.stCropInfo.stCropWin.u16Height;
    }
    else
    {
        pstSclRes->stSclPortRes[eMhalPort].stHVSPInSize.u16Width = pstSclRes->stSclInputCfg.u16Width;
        pstSclRes->stSclPortRes[eMhalPort].stHVSPInSize.u16Height = pstSclRes->stSclInputCfg.u16Height;
        if (eMhalPort == E_MHAL_SCL_OUTPUT_PORT2 && pstOutputTask->pastOutputPortBufInfo[1]
            && (pstSclRes->eSclOutPutMode & E_MHAL_SCL_OUTPUT_MODE_SCALING_2LEVEL_MODE))
        {
            pstSclRes->stSclPortRes[eMhalPort].stHVSPInSize.u16Width = pstOutputTask->pastOutputPortBufInfo[1]->stFrameData.u16Width;
            pstSclRes->stSclPortRes[eMhalPort].stHVSPInSize.u16Height = pstOutputTask->pastOutputPortBufInfo[1]->stFrameData.u16Height;
        }
    }

    return MI_SUCCESS;
}

MI_BOOL _MI_VPE_IsYuv422(MI_SYS_PixelFormat_e ePixelFormat)
{
    MI_BOOL isYuv422 = FALSE;

    if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_MST_420)
        isYuv422 = FALSE;
    else
        isYuv422 = TRUE;

    return isYuv422;
}

MHalPixelCompressMode_e _MI_VPE_CoverCompressMode2Hal(MI_SYS_CompressMode_e mode)
{
    MHalPixelCompressMode_e eMhalMode = E_MHAL_COMPRESS_MODE_NONE;

    switch (mode)
    {
        case E_MI_SYS_COMPRESS_MODE_SEG:
            eMhalMode = E_MHAL_COMPRESS_MODE_SEG;
            break;
        case E_MI_SYS_COMPRESS_MODE_LINE:
            eMhalMode = E_MHAL_COMPRESS_MODE_LINE;
            break;
        case E_MI_SYS_COMPRESS_MODE_FRAME:
            eMhalMode = E_MHAL_COMPRESS_MODE_FRAME;
            break;
        case E_MI_SYS_COMPRESS_MODE_BUTT:
            eMhalMode = E_MHAL_COMPRESS_MODE_BUTT;
            break;
        default:
            eMhalMode = E_MHAL_COMPRESS_MODE_NONE;
            break;
    }

    return eMhalMode;
}

MI_S32 _MI_VPE_GetSclPortRes(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_VPE_SclPortRes_t **pstSclPortRes)
{
    MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];
    MI_U8 u8PassId = pstChnRes->stPortRes[VpePort].u8PassId;
    MI_U8 u8PassPortId = pstChnRes->stPortRes[VpePort].u8PassPortId;

    if (VpePort < MI_VPE_MAX_SCL_NUM)
    {
        if (u8PassId == MI_VPE_SCL_REAL_PASSID)
            *pstSclPortRes = &pstChnRes->stSclRealPassRes.stSclRes.stSclPortRes[u8PassPortId];
        else if (u8PassId == MI_VPE_SCL_FRAME_PASSID)
            *pstSclPortRes = &pstChnRes->stSclFramePassRes.stSclRes.stSclPortRes[u8PassPortId];
        else
            *pstSclPortRes = NULL;
    }
    else
    {
        *pstSclPortRes = NULL;
    }
    if (*pstSclPortRes == NULL)
        DBG_ERR(1000, "chn %d, port %d, pass %d, passport %d getsclport fail\n", VpeCh, VpePort, u8PassId, u8PassPortId);

    return MI_SUCCESS;
}

void _MI_VPE_SCL_SetProcessHandShakeCfg(MHalVideoBufferInfo_t *pVideoBufIno, MI_SYS_FrameData_t *pstFrameData, u16 u16FrameIdx)
{
    pVideoBufIno->u16FrameIdx = u16FrameIdx;
    pVideoBufIno->u16RingBufHeight = pstFrameData->u16Height;
    pVideoBufIno->u16RingBufStartLine = pstFrameData->u16RingBufStartLine;
    pVideoBufIno->u64PhyRingStartAddr[0] = pstFrameData->phyAddr[0];
    pVideoBufIno->u64PhyEndAddr[0] = pstFrameData->phyAddr[0] + pstFrameData->u32Stride[0] * pstFrameData->u16Height - 1;
    pVideoBufIno->u64PhyRingStartAddr[1] = _MI_VPE_IsYuv422(pstFrameData->ePixelFormat) ?
                                           pstFrameData->phyAddr[0] + pstFrameData->u32Stride[0] * pVideoBufIno->u16RingBufStartLine :
                                           pstFrameData->phyAddr[1];
    pVideoBufIno->u64PhyEndAddr[1] = _MI_VPE_IsYuv422(pstFrameData->ePixelFormat) ?
                                     pstFrameData->phyAddr[0] + pstFrameData->u32Stride[0] * pstFrameData->u16Height :
                                     pVideoBufIno->u64PhyRingStartAddr[1] + pstFrameData->u32Stride[0] * pstFrameData->u16Height / 2 - 1;
}

MI_S32 _MI_VPE_ParseOutPutPortSideBandMsg(MI_U32 u32VpeChnId, MI_U8 u8PassId)
{
    MI_U8 u8PassPortId = 0;
    MI_U8 u8PassPortNum = u8PassId == MI_VPE_SCL_REAL_PASSID ? MI_VPE_MAX_PASS_PORT_NUM : MI_VPE_MAX_SCL_NUM;
    MI_U64 u64SideBandMsg = 0;
    MI_U64 u64SideBandMsgType = 0;
    MI_VPE_SclPortRes_t *pstSclPortRes = NULL;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnRes = &pstDevRes->astChnRes[u32VpeChnId];
    MI_VPE_PassDebugInfo_t *pstPassDbgInfo = u8PassId == MI_VPE_SCL_REAL_PASSID ? &pstChnRes->stSclRealPassRes.stPassDebugInfo :
                                             u8PassId == MI_VPE_SCL_FRAME_PASSID ? &pstChnRes->stSclFramePassRes.stPassDebugInfo :
                                             &pstChnRes->stLdcPassRes.stPassDebugInfo;

    for (u8PassPortId = 0; u8PassPortId < u8PassPortNum; u8PassPortId++)
    {
        mi_sys_GetOutputPortSidebandMsg(pstDevRes->hMiDev, u32VpeChnId, u8PassId, u8PassPortId, &u64SideBandMsg);
        u64SideBandMsgType = MI_SYS_GET_FILED_VALUE((u64SideBandMsg), MI_SYS_SIDEBAND_MSG_TYPE_START_BIT, MI_SYS_SIDEBAND_MSG_TYPE_BIT_CNT);
        if (u8PassPortId != 3)
            _MI_VPE_GetSclPortRes(u32VpeChnId, u8PassPortId, &pstSclPortRes);
        MI_VPE_DBG_PRINTK(pstChnRes->stPortRes[u8PassPortId].bEnable == TRUE && (pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_SIDEBAND), 1522,
                          "pass%d PassPortId %d sidebandmsg %llx, type %llx \n", u8PassId, u8PassPortId, u64SideBandMsg, u64SideBandMsgType);

        if (u64SideBandMsgType == MI_SYS_SIDEBAND_MSG_TYPE_PREFER_ROTATE)
        {
            MI_U64 u64Rot = 0;

            MI_SYS_BUG_ON(1207, MI_SYS_GET_FILED_VALUE((u64SideBandMsg), MI_SYS_SIDEBAND_MSG_TYPE_START_BIT, MI_SYS_SIDEBAND_MSG_TYPE_BIT_CNT)!=MI_SYS_SIDEBAND_MSG_TYPE_PREFER_ROTATE);
            u64Rot = MI_SYS_GET_FILED_VALUE((u64SideBandMsg), 0, 10);
            MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_SIDEBAND, 1530, "rot %lld \n", u64Rot);
            if (u64Rot == E_MI_SYS_ROTATE_90 || u64Rot == E_MI_SYS_ROTATE_180)
            {
                pstSclPortRes->stMutexShowPosition.u16X = 0;
                pstSclPortRes->stMutexShowPosition.u16Y = MI_VPE_ALIGN(pstSclPortRes->stPortMode.u16Height, 64) - pstSclPortRes->stPortMode.u16Height;
            }
            MI_SYS_SET_SIDEBAND_MSG_ACK(u64SideBandMsg);
        }
        else if (u64SideBandMsgType == MI_SYS_SIDEBAND_MSG_TYPE_PREFER_ALIGN)
        {
            MI_U8 u8Yuv420Walign = 0, u8Yuv420Halign = 0, u8Yuv422Walign = 0, u8Yuv422Halign = 0;
            MI_U8 u8WidthAlignt = 1, u8HeightAlignt = 1;
            MI_SYS_FrameBufExtraConfig_t stFrameBufAlignCfg;

            memset(&stFrameBufAlignCfg, 0, sizeof(MI_SYS_FrameBufExtraConfig_t));
            MI_SYS_BUG_ON(1229, MI_SYS_GET_SIDEBAND_MSG_TYPE(u64SideBandMsg) != MI_SYS_SIDEBAND_MSG_TYPE_PREFER_ALIGN);

            u8Yuv422Walign = MI_SYS_GET_PREFER_ALIGN_422W(u64SideBandMsg);
            u8Yuv422Halign = MI_SYS_GET_PREFER_ALIGN_422H(u64SideBandMsg);
            u8Yuv420Walign = MI_SYS_GET_PREFER_ALIGN_420W(u64SideBandMsg);
            u8Yuv420Halign = MI_SYS_GET_PREFER_ALIGN_420H(u64SideBandMsg);
            u8Yuv422Walign = u8Yuv422Walign ? u8Yuv422Walign : 1;
            u8Yuv422Halign = u8Yuv422Halign ? u8Yuv422Halign : 1;
            u8Yuv420Walign = u8Yuv420Walign ? u8Yuv420Walign : 1;
            u8Yuv420Halign = u8Yuv420Halign ? u8Yuv420Halign : 1;
            MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_SIDEBAND, 1556,
                              "port pixel%d 420W/H align(%dx%d), 422W/H align(%dx%d)\n", pstSclPortRes->stPortMode.ePixelFormat, u8Yuv420Walign,
                              u8Yuv420Halign, u8Yuv422Walign, u8Yuv422Halign);

            if (pstSclPortRes->stPortMode.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
            {
                u8WidthAlignt = u8Yuv420Walign;
                u8HeightAlignt = u8Yuv420Halign;
            }
            else if (pstSclPortRes->stPortMode.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
            {
                u8WidthAlignt = u8Yuv422Walign;
                u8HeightAlignt = u8Yuv422Halign;
            }

            if (pstSclPortRes->stShowPosition.u16Width % u8WidthAlignt || pstSclPortRes->stShowPosition.u16Height % u8HeightAlignt)
            {
                pstSclPortRes->stShowPosition.u16Width = MI_VPE_ALIGN_UP(pstSclPortRes->stShowPosition.u16Width, u8WidthAlignt);
                pstSclPortRes->stShowPosition.u16Height = MI_VPE_ALIGN_UP(pstSclPortRes->stShowPosition.u16Height, u8HeightAlignt);
            }
            if (pstSclPortRes->stPortMode.u16Width < pstSclPortRes->stShowPosition.u16Width
                || pstSclPortRes->stPortMode.u16Height < pstSclPortRes->stShowPosition.u16Height)
            {
                pstSclPortRes->stPortMode.u16Width = pstSclPortRes->stShowPosition.u16Width;
                pstSclPortRes->stPortMode.u16Height = pstSclPortRes->stShowPosition.u16Height;
            }

            stFrameBufAlignCfg.u16BufHAlignment = u8WidthAlignt;
            stFrameBufAlignCfg.u16BufVAlignment = u8HeightAlignt;
            stFrameBufAlignCfg.u16BufChromaAlignment = 1;
            stFrameBufAlignCfg.bClearPadding = FALSE;
            mi_sys_SetOutputPortBufExtConf(pstDevRes->hMiDev, u32VpeChnId, u8PassId, u8PassPortId, &stFrameBufAlignCfg);
            MI_SYS_SET_SIDEBAND_MSG_ACK(u64SideBandMsg);
        }
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VPE_Scl_Process(mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_VPE_ChnRes_t *pstChnRes, MI_U8 u8PassId)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_SclRes_t *pstSclRes = NULL;
    MI_VPE_SclPortRes_t *pstSclPortRes = NULL;
    MI_VPE_PassDebugInfo_t *pstPassDbgInfo = NULL;
    MI_VPE_PortDebugInfo_t *pstPortDebugInfo = NULL;
    MHAL_CMDQ_CmdqInterface_t *pMhalCmdqInterface = NULL;
    MHalVpeSclOutputBufferConfig_t stSclOutBuffConfig;
    void *pSclCtx = NULL;
    MI_U32 u32FrameIndex = 0, i = 0;
    MI_BOOL bHavePortEn = FALSE;
    mi_rgn_ProcessCmdInfo_t stRgnCmd;

    memset(&stRgnCmd, 0, sizeof(mi_rgn_ProcessCmdInfo_t));
    memset(&stSclOutBuffConfig, 0, sizeof(MHalVpeSclOutputBufferConfig_t));
    pstSclRes = u8PassId == MI_VPE_SCL_REAL_PASSID ? &pstChnRes->stSclRealPassRes.stSclRes : &pstChnRes->stSclFramePassRes.stSclRes;
    pstPassDbgInfo = u8PassId == MI_VPE_SCL_REAL_PASSID ? &pstChnRes->stSclRealPassRes.stPassDebugInfo : &pstChnRes->stSclFramePassRes.stPassDebugInfo;
    pSclCtx = pstSclRes->pSclCtx;
    pMhalCmdqInterface = pstSclRes->pstCmdQInf;
    if (u8PassId == MI_VPE_SCL_FRAME_PASSID)
    {
        MI_SYS_FrameData_t *pstFrameData = &pstInputTask->pastInputPortBufInfo[0]->stFrameData;
        MI_U32 u32Stride = _MI_VPE_IsYuv422(pstFrameData->ePixelFormat) ? pstFrameData->u16Width * 2 : pstFrameData->u16Width;

        stSclOutBuffConfig.stCfg[4].stBufferInfo.u64PhyAddr[0] = pstFrameData->phyAddr[0];
        stSclOutBuffConfig.stCfg[4].stBufferInfo.u64PhyAddr[1] = pstFrameData->phyAddr[1];
        stSclOutBuffConfig.stCfg[4].stBufferInfo.u64PhyAddr[2] = pstFrameData->phyAddr[2];
        if (pstFrameData->ePhylayoutType == NORMAL_FRAME_DATA)
            u32Stride = pstFrameData->u32Stride[0];
        else
            u32Stride = MI_VPE_ALIGN(u32Stride, 16);
        stSclOutBuffConfig.stCfg[4].stBufferInfo.u32Stride[0] = u32Stride;
        stSclOutBuffConfig.stCfg[4].stBufferInfo.u32Stride[1] = u32Stride;
        stSclOutBuffConfig.stCfg[4].stBufferInfo.u32Stride[2] = u32Stride;
        stSclOutBuffConfig.stCfg[4].bEn = TRUE;
    }
    for (i = 0; i < MI_VPE_MAX_SCL_NUM; i++)
    {
        MI_U64 u64AddrShift = 0, u64CAddrShift = 0;

        pstPortDebugInfo = u8PassId == MI_VPE_SCL_REAL_PASSID ? &pstChnRes->stSclRealPassRes.stPortDebugInfo[i] : &pstChnRes->stSclFramePassRes.stPortDebugInfo[i];
        _MI_VPE_GetSclPortRes(pstInputTask->u32ChnId, i, &pstSclPortRes);
        if (pstOutputTask->pastOutputPortBufInfo[i])
        {
            MI_SYS_FrameData_t *pstFrameData = &pstOutputTask->pastOutputPortBufInfo[i]->stFrameData;

            u64AddrShift = pstSclPortRes->stMutexShowPosition.u16Y * pstFrameData->u32Stride[0] + pstSclPortRes->stMutexShowPosition.u16X;
            u64CAddrShift = pstSclPortRes->stMutexShowPosition.u16Y * pstFrameData->u32Stride[1] + pstSclPortRes->stMutexShowPosition.u16X;
            pstSclRes->bUseDMA = TRUE;
            _MI_VPE_SclAttrConfig(pstSclRes, i, i, pstOutputTask->pastOutputPortBufInfo[i]->stFrameData.ePhylayoutType, pstOutputTask, pstChnRes);

            pstFrameData = &pstOutputTask->pastOutputPortBufInfo[i]->stFrameData;
            stRgnCmd.stChnPort.eModId = E_MI_RGN_MODID_VPE;
            stRgnCmd.stChnPort.s32DevId = 0;
            stRgnCmd.stChnPort.s32ChnId = pstOutputTask->u32ChnId;
            stRgnCmd.stChnPort.s32OutputPortId = i;
            stRgnCmd.stChnPortAttr.bEnable = TRUE;
            stRgnCmd.stChnPortAttr.bPpBuf = TRUE;
            stRgnCmd.stChnPortAttr.u8ProcessQNum = 2;
            stRgnCmd.stChnPortAttr.eMirFlipMode = E_MI_RGN_MIRFLIP_NONE;
            stRgnCmd.stChnPortAttr.stPoint.u32X = 0;
            stRgnCmd.stChnPortAttr.stPoint.u32Y = 0;
            stRgnCmd.stChnPortAttr.stSize.u32Width = pstFrameData->u16Width;
            stRgnCmd.stChnPortAttr.stSize.u32Height = pstFrameData->ePhylayoutType == RINGBUF_FRAME_DATA ?
                                                      pstFrameData->u16RingBufRealTotalHeight : pstFrameData->u16Height;
            u32FrameIndex = pstOutputTask->pastOutputPortBufInfo[i]->u32SequenceNumber;
            if (pstDevRes->eCurrChipIdx < E_MI_SYS_CHIP_IDX_I6E)
                u32FrameIndex = (u32FrameIndex & 3) + 1;
            else
                u32FrameIndex = 1 << (u32FrameIndex % 3);

            if (pstFrameData->ePhylayoutType == REALTIME_FRAME_DATA)
            {
                const MI_SYSCFG_MmapInfo_t *pstMmapInfo = NULL;

                stSclOutBuffConfig.stCfg[i].stBufferInfo.u32Stride[0] = _MI_VPE_IsYuv422(pstFrameData->ePixelFormat) ? pstFrameData->u16Width * 2 : pstFrameData->u16Width;
                stSclOutBuffConfig.stCfg[i].stBufferInfo.u32Stride[1] = _MI_VPE_IsYuv422(pstFrameData->ePixelFormat) ? pstFrameData->u16Width * 2 : pstFrameData->u16Width;
                stSclOutBuffConfig.stCfg[i].stBufferInfo.u32Stride[2] = 0;
                stSclOutBuffConfig.stCfg[i].bEn = TRUE;
                stSclOutBuffConfig.stCfg[i].stBufferInfo.u16FrameIdx = u32FrameIndex;
                stSclOutBuffConfig.stCfg[i].stBufferInfo.u64PhyAddr[2] = 0;
                if (MI_VPE_GetDmaType(pstSclPortRes) == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_EMI)
                {
                    MI_SYSCFG_GetMmapInfo("E_MMAP_ID_EMI", &pstMmapInfo);
                    if (pstMmapInfo == NULL)
                    {
                        DBG_ERR(1380, "get emi mem error\n");
                        stSclOutBuffConfig.stCfg[i].bEn = FALSE;
                    }
                    else
                    {
                        stSclOutBuffConfig.stCfg[i].stBufferInfo.u64PhyAddr[0] = pstMmapInfo->u32Addr;
                    }
                    stSclOutBuffConfig.stCfg[i].stBufferInfo.u64PhyAddr[1] =
                        pstMmapInfo->u32Addr + MI_VPE_ALIGN(stSclOutBuffConfig.stCfg[i].stBufferInfo.u32Stride[0] * 32, 256);
                }
                else
                {
                    stSclOutBuffConfig.stCfg[i].stBufferInfo.u64PhyAddr[0] = 0;
                    stSclOutBuffConfig.stCfg[i].stBufferInfo.u64PhyAddr[1] = 0;
                }
            }
            else
            {
                stSclOutBuffConfig.stCfg[i].stBufferInfo.u32Stride[0] = pstFrameData->u32Stride[0];
                stSclOutBuffConfig.stCfg[i].stBufferInfo.u32Stride[1] = pstFrameData->u32Stride[1];
                stSclOutBuffConfig.stCfg[i].stBufferInfo.u32Stride[2] = pstFrameData->u32Stride[2];
                stSclOutBuffConfig.stCfg[i].stBufferInfo.u64PhyAddr[0] = pstFrameData->phyAddr[0] + u64AddrShift;
                stSclOutBuffConfig.stCfg[i].stBufferInfo.u64PhyAddr[1] = pstFrameData->phyAddr[1] + u64CAddrShift;
                stSclOutBuffConfig.stCfg[i].stBufferInfo.u64PhyAddr[2] = pstFrameData->phyAddr[2];
                stSclOutBuffConfig.stCfg[i].bEn = TRUE;
                if (MI_VPE_GetDmaType(pstSclPortRes) == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI)
                {
                    stSclOutBuffConfig.stCfg[i].stBufferInfo.u16RingBufStartLine = 0;
                    stSclOutBuffConfig.stCfg[i].stBufferInfo.u16RingBufHeight = pstFrameData->u16Height;
                }
                _MI_VPE_SCL_SetProcessHandShakeCfg(&stSclOutBuffConfig.stCfg[i].stBufferInfo, pstFrameData, u32FrameIndex);
            }
            pstPortDebugInfo->u32OutbufStride = stSclOutBuffConfig.stCfg[i].stBufferInfo.u32Stride[0];
            CamOsAtomicIncReturn(&pstPortDebugInfo->stAtomTask);
            if ((pstChnRes->stChnnAttr.eRunningMode & (E_MI_VPE_RUN_DVR_MODE | E_MI_VPE_RUN_CAM_BOTTOM_MODE | E_MI_VPE_RUN_REALTIME_BOTTOM_MODE))
                && pstChnRes->stPortRes[i].u8PassId == u8PassId)
            {
                if (mi_rgn_Process(&stRgnCmd, pMhalCmdqInterface) != MI_SUCCESS)
                    DBG_ERR(1420, "mi_rgn_VpeProcess failed.\n");
            }
            bHavePortEn = TRUE;
        }
        else
        {
            stSclOutBuffConfig.stCfg[i].bEn = FALSE;
        }
        _MI_VPE_ProtectOutBuffer(pstOutputTask->pastOutputPortBufInfo[i], pstPortDebugInfo, TRUE);
    }
    for (i = 0; i < pstChnRes->u32VirtualPortNum; i++)
    {
        MI_U32 u32VirPort = pstChnRes->u32VirPort[i];
        MI_S32 s32VirSrcPort = pstChnRes->s32VirSrcPort[i];

        if (s32VirSrcPort >= 0 && pstOutputTask->pastOutputPortBufInfo[u32VirPort])
        {
            _MI_VPE_GetSclPortRes(pstInputTask->u32ChnId, s32VirSrcPort, &pstSclPortRes);
            if (pstSclPortRes->stMutexPortMode.u16Width != pstSclPortRes->stRealPortMode.u16Width
                || pstSclPortRes->stMutexPortMode.u16Height != pstSclPortRes->stRealPortMode.u16Height)
                _MI_VPE_SclAttrConfig(pstSclRes, u32VirPort, s32VirSrcPort, NORMAL_FRAME_DATA, pstOutputTask, pstChnRes);
            pstPortDebugInfo = u8PassId == MI_VPE_SCL_REAL_PASSID ? pstChnRes->stSclRealPassRes.stPortDebugInfo : pstChnRes->stSclFramePassRes.stPortDebugInfo;
            CamOsAtomicIncReturn(&pstPortDebugInfo[u32VirPort].stAtomTask);
        }
    }

    if (bHavePortEn || pstChnRes->u32VirtualPortNum)
    {
        MI_S32 i = 0;
        MI_BOOL bRet = TRUE;
        MI_U64 u64SclProcessBegTime = 0, u64SclProcessEndTime = 0, u64SclProcessCostTime = 0;

        MI_VPE_GET_TIME_US(u64SclProcessBegTime);
        bRet = MHalVpeSclProcess(pSclCtx, pMhalCmdqInterface, &stSclOutBuffConfig);
        MI_VPE_GET_TIME_US(u64SclProcessEndTime);
        u64SclProcessCostTime = MI_VPE_TIME_DIFF(u64SclProcessEndTime, u64SclProcessBegTime);
        pstSclRes->u64SclProcessMaxTime = max(pstSclRes->u64SclProcessMaxTime, u64SclProcessCostTime);
        if (bRet != TRUE || (pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_BUFFER))
        {
            DBG_ERR(1465, "PASS %d ctx %p \n", u8PassId, pSclCtx);
            for (i = 0; i < 6; i++)
            {
                DBG_ERR(1470, "[%d] address(0x%llx,0x%llx,0x%llx), strid(%u, %u, %u) bEn %d\n", i,
                        stSclOutBuffConfig.stCfg[i].stBufferInfo.u64PhyAddr[0], stSclOutBuffConfig.stCfg[i].stBufferInfo.u64PhyAddr[1],
                        stSclOutBuffConfig.stCfg[i].stBufferInfo.u64PhyAddr[2], stSclOutBuffConfig.stCfg[i].stBufferInfo.u32Stride[0],
                        stSclOutBuffConfig.stCfg[i].stBufferInfo.u32Stride[1], stSclOutBuffConfig.stCfg[i].stBufferInfo.u32Stride[2],
                        stSclOutBuffConfig.stCfg[i].bEn);
                DBG_ERR(1474, "[%d] u16FrameIdx: %u, ringbuf(%u, %u, 0x%llx, 0x%llx,0x%llx,0x%llx)\n", i,
                        stSclOutBuffConfig.stCfg[i].stBufferInfo.u16FrameIdx, stSclOutBuffConfig.stCfg[i].stBufferInfo.u16RingBufHeight,
                        stSclOutBuffConfig.stCfg[i].stBufferInfo.u16RingBufStartLine, stSclOutBuffConfig.stCfg[i].stBufferInfo.u64PhyEndAddr[0],
                        stSclOutBuffConfig.stCfg[i].stBufferInfo.u64PhyEndAddr[1], stSclOutBuffConfig.stCfg[i].stBufferInfo.u64PhyRingStartAddr[0],
                        stSclOutBuffConfig.stCfg[i].stBufferInfo.u64PhyRingStartAddr[1]);
            }
        }
        MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_FUNC_TIME, 1480, "mhal scl Process cost time %llu, maxtime %llu \n",
                          u64SclProcessCostTime, pstSclRes->u64SclProcessMaxTime);
    }

    return MI_SUCCESS;
}

static noinline void _MI_VPE_DebugGetBufCnt(mi_sys_ChnOutputTaskInfo_t *pstChnTask, MI_U8 u8Passid)
{
    MI_U8 u8PortId = 0;
    MI_U64 u64PtsInterVal = 0;
    MI_U64 u64updatefpsinterval = 1000000;
    MI_VPE_ChnRes_t *pstChnInfo = &_stModRes.stDevRes.astChnRes[pstChnTask->u32ChnId];

    for (u8PortId = 0; u8PortId < MI_VPE_MAX_PASS_PORT_NUM; u8PortId++)
    {
        if (pstChnTask->pastOutputPortBufInfo[u8PortId] != NULL)
        {
            MI_VPE_PortDebugInfo_t *pstPortDebugInfo = u8Passid == MI_VPE_SCL_REAL_PASSID ? &pstChnInfo->stSclRealPassRes.stPortDebugInfo[u8PortId] :
                                                       u8Passid == MI_VPE_LDC_PASSID ? &pstChnInfo->stLdcPassRes.stPortDebugInfo :
                                                       u8Passid == MI_VPE_SCL_FRAME_PASSID ? &pstChnInfo->stSclFramePassRes.stPortDebugInfo[u8PortId] :
                                                       NULL;

            pstPortDebugInfo->u64FinishOutputBufferCnt++;
            if (pstPortDebugInfo->u64FinishOutputBufferCnt == 1)
            {
                mi_sys_RecodeTimeStamp(1500, "VPE_FirstFrameDone");
            }
            pstPortDebugInfo->u32FrameCntpers++;
            MI_VPE_GET_TIME_US(pstPortDebugInfo->u64DoneFramePts);
            if (_mi_vpe_time_diff(pstPortDebugInfo->u64PerFramePts, pstPortDebugInfo->u64DoneFramePts) > u64updatefpsinterval)
            {
                u64PtsInterVal = pstPortDebugInfo->u64DoneFramePts - pstPortDebugInfo->u64PerFramePts;
                pstPortDebugInfo->u64PerFramePts = pstPortDebugInfo->u64DoneFramePts;
                pstPortDebugInfo->u8PortFps = (pstPortDebugInfo->u32FrameCntpers * 1000000) / u64PtsInterVal;
                pstPortDebugInfo->u8FloatFps =
                    ((pstPortDebugInfo->u32FrameCntpers * 1000000 - pstPortDebugInfo->u8PortFps * u64PtsInterVal) * 100) / u64PtsInterVal;
                pstPortDebugInfo->u32FrameCntpers = 0;
                if ((pstPortDebugInfo->u8PortFps * 1000 + pstPortDebugInfo->u8FloatFps)
                    < (pstPortDebugInfo->u8FpsTh * 1000 + pstPortDebugInfo->u16FpsFloatTh))
                {
                    DBG_WRN(1517, "chn%d, pass %d, port %d, current fps %5d.%02d < threshold %5d.%02d\n", pstChnTask->u32ChnId, u8Passid, u8PortId,
                            pstPortDebugInfo->u8PortFps, pstPortDebugInfo->u8FloatFps, pstPortDebugInfo->u8FpsTh,
                            pstPortDebugInfo->u16FpsFloatTh);
                }
            }
            CamOsAtomicDecReturn(&pstPortDebugInfo->stAtomTask);
        }
    }
}

static void _mi_vpe_DebugWriteFile(MI_U8 *pu8Name, MI_U8 *pu8Buf, MI_U32 u32Len, MI_U32 u32Offset)
{
    struct file *fp = NULL;
    mm_segment_t fs;

    fp = filp_open((char *)pu8Name, O_RDWR | O_CREAT, 0777);
    if (IS_ERR(fp))
    {
        DBG_ERR(1535, "Open %s Faild  PTR_ERR_fp=%ld\n", pu8Name, PTR_ERR(fp));
        return;
    }

    fs = get_fs();
    set_fs(KERNEL_DS);
    fp->f_op->llseek(fp, u32Offset, SEEK_SET);

    if (vfs_write(fp, (char *)pu8Buf, u32Len, &fp->f_pos) != u32Len)
    {
        DBG_ERR(1545, "fwrite %s failed\n", pu8Name);
    }
    else
    {
        DBG_WRN(1549, "dump file(%s) v1 ok ..............[len:%d]\n", pu8Name, u32Len);
    }

    set_fs(fs);
    filp_close(fp, NULL);
}

static void _MI_VPE_WriteInTaskFile(mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U8 u8Passid)
{
    MI_U8 u8PortId = 0;
    MI_U64 u64Ts = 0;
    MI_U32 u32BuffSize = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u32BufSize;
    MI_U32 u32Stride = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u32Stride[0];
    MI_U16 u16Height = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u16Height;
    MI_SYS_PixelFormat_e ePixel = pstInputTask->pastInputPortBufInfo[0]->stFrameData.ePixelFormat;
    MI_VPE_DevRes_t *pstDevRest = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnnInfo = &pstDevRest->astChnRes[pstInputTask->u32ChnId];
    MI_S32 s32Ret = MI_SUCCESS;
    mi_vpe_DumpTaskList_t *pstDumpTaskList = CamOsMemAlloc(sizeof(mi_vpe_DumpTaskList_t));

    MI_VPE_GET_TIME_US(u64Ts);
    if (pstDumpTaskList == NULL)
    {
        DBG_ERR(1573, "alloc tasklist fail \n");
        return;
    }
    sprintf((char *)pstDumpTaskList->FileName, "%s/vpe_pass%d_inport%d_%dx%d_pixel%d_fence%d_%llu.yuv", pstChnnInfo->s8FilePath,
            u8Passid, u8PortId, u32Stride, u16Height, ePixel, pstInputTask->u16TaskFence, u64Ts);
    pstDumpTaskList->u32BufSize = u32BuffSize;
    s32Ret = _MI_VPE_IMPL_MiSysAlloc((MS_U8 *)"mi_vpe_dumptaskbuffer", u32BuffSize, &pstDumpTaskList->phyBuffAddr);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(1584, "alloc taskfile mempory fail \n");
        CamOsMemRelease(pstDumpTaskList);
        return;
    }
    mi_sys_MemcpyPa(pstDumpTaskList->phyBuffAddr, pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[0], u32BuffSize);
    CamOsTsemDown(&pstDevRest->stDumpTask_semlock);
    CAM_OS_LIST_ADD_TAIL(&pstDumpTaskList->stDumpTaskList, &gDumpTaskList);
    CamOsTsemUp(&pstDevRest->stDumpTask_semlock);
}

static void _MI_VPE_WriteOutTaskFile(mi_sys_ChnOutputTaskInfo_t *pstChnTask, MI_U8 u8Passid)
{
    MI_U8 u8PortId = 0;
    MI_BOOL bDump = FALSE;
    MI_U64 u64Ts = 0;
    MI_VPE_PassDebugInfo_t *pstPassDebugInfo = NULL;
    MI_VPE_DevRes_t *pstDevRest = &_stModRes.stDevRes;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VPE_ChnRes_t *pstChnnInfo = &pstDevRest->astChnRes[pstChnTask->u32ChnId];

    MI_VPE_GET_TIME_US(u64Ts);
    pstPassDebugInfo = u8Passid == MI_VPE_SCL_REAL_PASSID ? &pstChnnInfo->stSclRealPassRes.stPassDebugInfo :
                       u8Passid == MI_VPE_LDC_PASSID ? &pstChnnInfo->stLdcPassRes.stPassDebugInfo :
                       u8Passid == MI_VPE_SCL_FRAME_PASSID ? &pstChnnInfo->stSclFramePassRes.stPassDebugInfo : NULL;

    for (u8PortId = 0; u8PortId < MI_VPE_MAX_PASS_PORT_NUM; u8PortId++)
    {
        if (pstChnTask->pastOutputPortBufInfo[u8PortId] != NULL && pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.phyAddr[0] != 0
            && pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.ePhylayoutType != REALTIME_FRAME_DATA)
        {
            MI_U32 u32BuffSize = pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.u32BufSize;
            MI_U32 u32Stride = pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.u32Stride[0];
            MI_U16 u16Height = pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.u16Height, u16RealHeiht = 0;
            MI_SYS_PixelFormat_e ePixel = pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.ePixelFormat;
            MI_VPE_PortDebugInfo_t *pstPortDebugInfo = u8Passid == MI_VPE_SCL_REAL_PASSID ? &pstChnnInfo->stSclRealPassRes.stPortDebugInfo[u8PortId] :
                                                       u8Passid == MI_VPE_LDC_PASSID ? &pstChnnInfo->stLdcPassRes.stPortDebugInfo :
                                                       u8Passid == MI_VPE_SCL_FRAME_PASSID ? &pstChnnInfo->stSclFramePassRes.stPortDebugInfo[u8PortId] :
                                                       NULL;

            if (pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.ePhylayoutType == RINGBUF_FRAME_DATA)
                u16RealHeiht = pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.u16RingBufRealTotalHeight;
            else
                u16RealHeiht = u16Height;
            if ((pstChnnInfo->bOnlyDumpResChange == FALSE
                 || pstPortDebugInfo->u16LastWidth != pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.u16Width
                 || pstPortDebugInfo->u16LastHeight != u16RealHeiht)
                && (pstChnnInfo->bDumpPort == 0xff || pstChnnInfo->bDumpPort == u8PortId))
            {
                mi_vpe_DumpTaskList_t *pstDumpTaskList = CamOsMemAlloc(sizeof(mi_vpe_DumpTaskList_t));

                pstPortDebugInfo->u16LastWidth = pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.u16Width;
                pstPortDebugInfo->u16LastHeight = u16RealHeiht;
                if (pstDumpTaskList == NULL)
                {
                    DBG_ERR(1649, "alloc tasklist fail \n");
                    return;
                }

                sprintf((char *)pstDumpTaskList->FileName, "%s/vpe_pass%d_outport%d_%dx%d_pixel%d_fence%d_%llu.yuv", pstChnnInfo->s8FilePath,
                        u8Passid, u8PortId, u32Stride, u16Height, ePixel, pstChnTask->u16TaskFence, u64Ts);
                pstDumpTaskList->u32BufSize = u32BuffSize;
                s32Ret = _MI_VPE_IMPL_MiSysAlloc((MS_U8 *)"mi_vpe_dumptaskbuffer", u32BuffSize, &pstDumpTaskList->phyBuffAddr);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(1660, "alloc taskfile mempory fail \n");
                    CamOsMemRelease(pstDumpTaskList);
                    return;
                }
                mi_sys_MemcpyPa(pstDumpTaskList->phyBuffAddr, pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.phyAddr[0], u32BuffSize);

                CamOsTsemDown(&pstDevRest->stDumpTask_semlock);
                CAM_OS_LIST_ADD_TAIL(&pstDumpTaskList->stDumpTaskList, &gDumpTaskList);
                CamOsTsemUp(&pstDevRest->stDumpTask_semlock);
                bDump = TRUE;
            }
        }
    }

    if (bDump == TRUE)
    {
        pstPassDebugInfo->u16DumpTaskFileNum--;
    }

    if (pstPassDebugInfo->u16DumpTaskFileNum == 0)
    {
        pstChnnInfo->bOnlyDumpResChange = FALSE;
        pstChnnInfo->bDumpPort = 0xff;
    }
}

static MI_S32 _MI_VPE_RIUSetReg(MI_U16 u16Bank, MI_U16 u16Offset, MI_U16 u16Value)
{
    MI_U32 u32Addr = 0xFD000000 + (u16Bank << 9) + (u16Offset << 1);

    *(volatile MI_U16 *)u32Addr = u16Value;

    return MI_SUCCESS;
}

static noinline MI_S32 _MI_VPE_SetBufferToPanel(MI_PHY phyaddrY0, MI_PHY phyaddrC0, MI_U16 u16Width, MI_U16 u16Height)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    if (pstDevRes->u32PanelRegWriteOnce == 0)
    {
        _MI_VPE_RIUSetReg(0x121A, 0x02, 0x0001);
        _MI_VPE_RIUSetReg(0x121A, 0x04, 0x0003);
        _MI_VPE_RIUSetReg(0x121A, 0x06, 0x0021);
        _MI_VPE_RIUSetReg(0x121A, 0x08, 0x0200);
        _MI_VPE_RIUSetReg(0x121A, 0x0A, 0x0021);
        _MI_VPE_RIUSetReg(0x121A, 0x0C, u16Height + 0x20);
        _MI_VPE_RIUSetReg(0x121A, 0x0E, 0x0300);
        _MI_VPE_RIUSetReg(0x121A, 0x12, 0x0004);
        _MI_VPE_RIUSetReg(0x121A, 0x14, 0x0033);
        _MI_VPE_RIUSetReg(0x121A, 0x16, 0x005C);
        _MI_VPE_RIUSetReg(0x121A, 0x18, 0x037B);
        _MI_VPE_RIUSetReg(0x121A, 0x1A, 0x005C);
        _MI_VPE_RIUSetReg(0x121A, 0x1C, u16Width + 0x5B);
        _MI_VPE_RIUSetReg(0x121A, 0x1E, 0x039F);
        _MI_VPE_RIUSetReg(0x121A, 0x48, 0x0039);
        _MI_VPE_RIUSetReg(0x121A, 0x20, 0x0000);
        _MI_VPE_RIUSetReg(0x121A, 0x90, 0x0010);
        _MI_VPE_RIUSetReg(0x121A, 0x32, 0x1001);
        _MI_VPE_RIUSetReg(0x121A, 0x34, 0x8080);
        _MI_VPE_RIUSetReg(0x121A, 0x36, 0x0CC4);
        _MI_VPE_RIUSetReg(0x121A, 0x38, 0x0950);
        _MI_VPE_RIUSetReg(0x121A, 0x3A, 0x3FFC);
        _MI_VPE_RIUSetReg(0x121A, 0x3C, 0x397E);
        _MI_VPE_RIUSetReg(0x121A, 0x3E, 0x0950);
        _MI_VPE_RIUSetReg(0x121A, 0x40, 0x3CDE);
        _MI_VPE_RIUSetReg(0x121A, 0x42, 0x3FFE);
        _MI_VPE_RIUSetReg(0x121A, 0x44, 0x0950);
        _MI_VPE_RIUSetReg(0x121A, 0x46, 0x1024);
        _MI_VPE_RIUSetReg(0x1213, 0x04, 0x8703);
    }
    _MI_VPE_RIUSetReg(0x1213, 0x40, (phyaddrY0 >> 3) & 0xFFFF);
    _MI_VPE_RIUSetReg(0x1213, 0x42, (phyaddrY0 >> 19) & 0xFFFF);
    _MI_VPE_RIUSetReg(0x1213, 0x44, (phyaddrY0 >> 3) & 0xFFFF);
    _MI_VPE_RIUSetReg(0x1213, 0x46, (phyaddrY0 >> 19) & 0xFFFF);
    _MI_VPE_RIUSetReg(0x1213, 0x48, (phyaddrY0 >> 3) & 0xFFFF);
    _MI_VPE_RIUSetReg(0x1213, 0x4A, (phyaddrY0 >> 19) & 0xFFFF);
    _MI_VPE_RIUSetReg(0x1213, 0x4C, (phyaddrY0 >> 3) & 0xFFFF);
    _MI_VPE_RIUSetReg(0x1213, 0x4E, (phyaddrY0 >> 19) & 0xFFFF);
    _MI_VPE_RIUSetReg(0x1213, 0x50, (phyaddrC0 >> 3) & 0xFFFF);
    _MI_VPE_RIUSetReg(0x1213, 0x52, (phyaddrC0 >> 19) & 0xFFFF);
    _MI_VPE_RIUSetReg(0x1213, 0x54, (phyaddrC0 >> 3) & 0xFFFF);
    _MI_VPE_RIUSetReg(0x1213, 0x56, (phyaddrC0 >> 19) & 0xFFFF);
    _MI_VPE_RIUSetReg(0x1213, 0x58, (phyaddrC0 >> 3) & 0xFFFF);
    _MI_VPE_RIUSetReg(0x1213, 0x5A, (phyaddrC0 >> 19) & 0xFFFF);
    _MI_VPE_RIUSetReg(0x1213, 0x5C, (phyaddrC0 >> 3) & 0xFFFF);
    _MI_VPE_RIUSetReg(0x1213, 0x5E, (phyaddrC0 >> 19) & 0xFFFF);
    _MI_VPE_RIUSetReg(0x1213, 0x60, 0x0818);
    _MI_VPE_RIUSetReg(0x1213, 0x64, u16Width);
    _MI_VPE_RIUSetReg(0x1213, 0x66, u16Height);
    _MI_VPE_RIUSetReg(0x1213, 0x6C, 0x0046);
    if (pstDevRes->u32PanelRegWriteOnce == 0)
    {
        _MI_VPE_RIUSetReg(0x1213, 0x62, 0xFF18);
        _MI_VPE_RIUSetReg(0x1225, 0x3E, 0x0404);
    }
    pstDevRes->u32PanelRegWriteOnce = 1;

    return MI_SUCCESS;
}

MI_S32 _MI_VPE_GetSclQpHistogram(MI_VPE_ChnRes_t *pstChnRes, MI_U8 u8PortId, MI_VPE_SclRes_t *pstSclRes)
{
    MI_U32 u32Histogram = 0;
    MI_U32 QPHsize = 0, QPVsize = 0;
    MI_U32 u32DestSize = 0;
    MI_VPE_SclPortRes_t *pstSclPortRes = &pstSclRes->stSclPortRes[u8PortId];
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    if (pstDevRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6E || pstDevRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6E + 1)
    {
            MHalVpeSclGetQpHistogram(pstSclRes->pSclCtx, (MHalVpeDmaPort_e)u8PortId, &u32Histogram);
        QPHsize = pstSclPortRes->stHVSPInSize.u16Width * pstSclPortRes->stHVSPInSize.u16Height;
        QPVsize = pstSclPortRes->stHVSPInSize.u16Height > pstSclPortRes->stRealPortMode.u16Height ?
                  (pstSclPortRes->stRealPortMode.u16Height - 1) * pstSclPortRes->stRealPortMode.u16Width :
                  (pstSclPortRes->stHVSPInSize.u16Height - 1) * pstSclPortRes->stRealPortMode.u16Width;
        u32DestSize = QPHsize + QPVsize;
        if (u32DestSize == 0)
        {
            DBG_ERR(1817, "port %d, HVSP In (%dx%d), out (%dx%d), QPH %d, QPV %d, destsize ==0\n", u8PortId, pstSclPortRes->stHVSPInSize.u16Width,
                    pstSclPortRes->stHVSPInSize.u16Height, pstSclPortRes->stRealPortMode.u16Width, pstSclPortRes->stRealPortMode.u16Height, QPHsize,
                    QPVsize);
        }
        else
        {
            pstChnRes->u32LastQpHistogram[u8PortId] = pstChnRes->u32QpHistogram[u8PortId];
            pstChnRes->u32QpHistogram[u8PortId] = ((MI_U64)u32Histogram << 10) / u32DestSize;
        }
        DBG_INFO(1821, "port %d, HVSP In (%dx%d), out (%dx%d), QPH %d, QPV %d, destsize %d, Histogram %d, Gardient %d\n", u8PortId,
                 pstSclPortRes->stHVSPInSize.u16Width, pstSclPortRes->stHVSPInSize.u16Height, pstSclPortRes->stRealPortMode.u16Width,
                 pstSclPortRes->stRealPortMode.u16Height, QPHsize, QPVsize, u32DestSize, u32Histogram, pstChnRes->u32QpHistogram[u8PortId]);
    }

    return MI_SUCCESS;
}

MI_S32 _MI_VPE_CalcAfInfo(MI_VPE_ChnRes_t *pstChnRes, MHalMetadataBufferInfo_t *pstIspMetaInfo)
{
    int row, col;
    int window_cnt = 0;
    MI_U64 u64Temp = 0;
    MI_U64 u64TotalGardientH = 0;
    MI_U64 u64TotalGardientV = 0;
    MI_U32 u32WindowW = 0;
    MI_U32 u32WindowH = 0;
    MI_U32 u32WindowSize = 0;

    if (pstIspMetaInfo)
    {
        mi_vpe_AfStatsOneRow_t *pstAfStatOneRow = (mi_vpe_AfStatsOneRow_t *)pstIspMetaInfo->MetaVal;

        DBG_INFO(1851, "pstIspMetaInfo[0x%p] WinLayout[%u] MetadataType[%u] u16WinBlockNumX[%u] u16WinBlockNumY[%u]\n", pstIspMetaInfo,
                 pstIspMetaInfo->eWinLayout, pstIspMetaInfo->MetadataType, pstIspMetaInfo->u16WinBlockNumX, pstIspMetaInfo->u16WinBlockNumY);
        MI_SYS_BUG_ON(1853, pstIspMetaInfo->u16WinBlockNumY>1 && (pstIspMetaInfo->eWinLayout!=E_MHAL_AF_ROI_MODE_MATRIX));

        window_cnt = pstIspMetaInfo->u16WinBlockNumX * pstIspMetaInfo->u16WinBlockNumY;
        if (window_cnt > 0)
        {
            for (row = 0; row < pstIspMetaInfo->u16WinBlockNumY; row++)
            {
                pstAfStatOneRow++;
                DBG_INFO(1861, "row[%u] pstAfStatOneRow[0x%p]\n", row, pstAfStatOneRow);
                for (col = 0; col < pstIspMetaInfo->u16WinBlockNumX; col++)
                {
                    if (pstIspMetaInfo->eWinLayout == E_MHAL_AF_ROI_MODE_NORMAL)
                    {
                        MI_SYS_BUG_ON(1866, pstIspMetaInfo->u16WinBlockNumY != 1);
                        u32WindowW = pstIspMetaInfo->stWinPos[col].u32EndX - pstIspMetaInfo->stWinPos[col].u32StartX;
                        u32WindowH = pstIspMetaInfo->stWinPos[col].u32EndY - pstIspMetaInfo->stWinPos[col].u32StartY;
                    }
                    else
                    {
                        u32WindowW = pstIspMetaInfo->stWinPos[col].u32EndX - pstIspMetaInfo->stWinPos[col].u32StartX;
                        u32WindowH = pstIspMetaInfo->stWinPos[row].u32EndY - pstIspMetaInfo->stWinPos[row].u32StartY;
                    }
                    u32WindowSize = u32WindowW * u32WindowH;
                    DBG_INFO(1877, "row[%u] col[%u] w[%u] h[%u] size[%u]\n", row, col, u32WindowW, u32WindowH, u32WindowSize);
                    if (u32WindowSize == 0)
                    {
                        continue;
                    }

                    u64Temp = pstAfStatOneRow->Sobel_H[col][4];
                    u64TotalGardientH += (((MI_U64)pstAfStatOneRow->Sobel_H[col][1] << 8) + ((MI_U64)pstAfStatOneRow->Sobel_H[col][2] << 16) + (MI_U64)pstAfStatOneRow->Sobel_H[col][0]
                                           + ((MI_U64)pstAfStatOneRow->Sobel_H[col][3] << 24) + ((u64Temp & 7) << 32)) / u32WindowSize;
                    DBG_INFO(1887, "H:byte0[%x] byte1[%x] byte2[%x] byte3[%x] byte4[%x] byte4_0..2[%llu] TotalGardientH[%llu]\n",
                             pstAfStatOneRow->Sobel_H[col][0], pstAfStatOneRow->Sobel_H[col][1], pstAfStatOneRow->Sobel_H[col][2],
                             pstAfStatOneRow->Sobel_H[col][3], pstAfStatOneRow->Sobel_H[col][4],
                             u64Temp, u64TotalGardientH);

                    u64Temp = pstAfStatOneRow->Sobel_V[col][4];
                    u64TotalGardientV += (((MI_U64)pstAfStatOneRow->Sobel_V[col][1] << 8) + ((MI_U64)pstAfStatOneRow->Sobel_V[col][2] << 16) + (MI_U64)pstAfStatOneRow->Sobel_V[col][0]
                                           + ((MI_U64)pstAfStatOneRow->Sobel_V[col][3] << 24) + ((u64Temp & 7) << 32)) / u32WindowSize;
                    DBG_INFO(1893, "V:byte0[%x] byte1[%x] byte2[%x] byte3[%x] byte4[%x] byte4_0..2[%llu] TotalGardientV[%llu]\n",
                             pstAfStatOneRow->Sobel_V[col][0], pstAfStatOneRow->Sobel_V[col][1], pstAfStatOneRow->Sobel_V[col][2],
                             pstAfStatOneRow->Sobel_V[col][3], pstAfStatOneRow->Sobel_V[col][4],
                             u64Temp, u64TotalGardientV);
                }
            }
            pstChnRes->u32LastGardient = pstChnRes->u32Gardient;
            pstChnRes->u32Gardient = (u64TotalGardientH + u64TotalGardientV) / window_cnt;
        }
    }
    else
    {
        pstChnRes->u32Gardient = 0;
        pstChnRes->u32LastGardient = 0;
    }
    DBG_INFO(1908, "chn[%d] GardientH[%llu] GardientV[%llu],win_cnt[%d] Gardient [%d], LastGardient [%d]\n", pstChnRes->VpeCh, u64TotalGardientH,
             u64TotalGardientV, window_cnt, pstChnRes->u32Gardient, pstChnRes->u32LastGardient);

    return MI_SUCCESS;
}

static MI_U16 _MI_VPE_ReadFence(MHAL_CMDQ_CmdqInterface_t *cmdinf)
{
    MI_U16 u16Value = 0;

    cmdinf->MHAL_CMDQ_ReadDummyRegCmdq(cmdinf, &u16Value);

    return u16Value;
}

static noinline MI_BOOL _MI_VPE_CheckFenceDone(MI_U16 u16ReadFence, MI_U16 u16SwFence)
{
    MI_U32 u32Diff = u16ReadFence - u16SwFence;

    if (u16ReadFence < u16SwFence)
    {
        u32Diff += 0x10000;
    }

    return u32Diff < 0x8000 ? TRUE : FALSE;
}

MI_S32 _MI_VPE_PerformCallBackList(MI_VPE_DevRes_t *pstDevRes, MI_VPE_CallBackList_t *pstCallBackList)
{
    struct CamOsListHead_t *pos = NULL, *n = NULL;

    CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &pstCallBackList->stCBListHead)
    {
        MI_VPE_InternalCallBackParam_t *pstCallBackParam = CAM_OS_LIST_ENTRY(pos, MI_VPE_InternalCallBackParam_t, stCallBackList);

        if (pstCallBackParam)
        {
            CamOsSpinLock(&pstCallBackList->stCBSpinLock);
            MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_ISR, 2424, "pfnCallBackFunc %p, data %llu \n",
                              pstCallBackParam->stCallBackParam.pfnCallBackFunc, pstCallBackParam->stCallBackParam.u64Data);
            pstCallBackParam->stCallBackParam.pfnCallBackFunc(pstCallBackParam->stCallBackParam.u64Data);
            CamOsSpinUnlock(&pstCallBackList->stCBSpinLock);
        }
    }

    return MI_SUCCESS;
}

void _MI_VPE_MainSclIsr(MI_U32 irq, void *data)
{
    MI_VPE_DevRes_t *pstDevRes = (MI_VPE_DevRes_t *)data;
    MHalVpeIrqStatus_e eIrqStatus;
    MI_U8 u8NodeId = 0;

    memset(&eIrqStatus, 0, sizeof(eIrqStatus));
    eIrqStatus = MHalVpeSclCheckIrq(pstDevRes->stMainSclIsr.u32IrqEnMode);
    pstDevRes->eSCLRealIrqStatus = eIrqStatus;
    if (eIrqStatus == E_MHAL_SCL_IRQ_NONE)
    {
        return;
    }
    MHalVpeSclClearIrq(pstDevRes->stMainSclIsr.u32IrqEnMode);

    if (eIrqStatus & E_MHAL_SCL_IRQ_VSYNC)
    {
        pstDevRes->stMainSclIsr.u32VsyncCnt++;
        if (pstDevRes->stMainSclIsr.u32VsyncCnt == 1)
        {
            mi_sys_RecodeTimeStamp(1984, "E_MHAL_SCL_IRQ_VSYNC");
        }
    }

    if ((eIrqStatus & E_MHAL_SCL_IRQ_FRAMEDROP) || eIrqStatus == (E_MHAL_SCL_IRQ_VSYNC | E_MHAL_SCL_IRQ_FRAMEDONE))
    {
        if (pstDevRes->pstSclRealCmdQInf)
        {
            for (u8NodeId = 0; u8NodeId < MI_VPE_DROP_FENCE_NUM; u8NodeId++)
            {
                if (pstDevRes->stSclRealDropFence[u8NodeId].bStatus == FALSE)
                {
                    pstDevRes->stSclRealDropFence[u8NodeId].u16DropFence = _MI_VPE_ReadFence(pstDevRes->pstSclRealCmdQInf);
                    pstDevRes->stSclRealDropFence[u8NodeId].bStatus = TRUE;
                    break;
                }
            }
        }
        pstDevRes->stMainSclIsr.u32FrameDropCnt++;
    }

    if ((eIrqStatus & E_MHAL_SCL_IRQ_FRAMEDONE) || (eIrqStatus & E_MHAL_SCL_IRQ_FRAMEDROP))
    {
        pstDevRes->stMainSclIsr.u32FrameDoneCnt++;
        MI_VPE_GET_TIME_US(pstDevRes->stMainSclIsr.u64FrameDoneTime);
        MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_ISR, 2494, "RealSCL DONE cnt %d time %llu\n",
                          pstDevRes->stMainSclIsr.u32FrameDoneCnt, pstDevRes->stMainSclIsr.u64FrameDoneTime);
        mi_sys_GetCurPts(&pstDevRes->u64SclDonePts);
        mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, MI_VPE_SCL_REAL_PASSID);
    }
}

void _MI_VPE_SubSclIsr(MI_U32 irq, void *data)
{
    MI_VPE_DevRes_t *pstDevRes = (MI_VPE_DevRes_t *)data;
    MHalVpeIrqStatus_e eIrqStatus;

    memset(&eIrqStatus, 0, sizeof(eIrqStatus));
    eIrqStatus = MHalVpeSclCheckIrq(pstDevRes->stSubSclIsr.u32IrqEnMode);
    if (eIrqStatus == E_MHAL_SCL_IRQ_NONE)
    {
        return;
    }
    MHalVpeSclClearIrq(pstDevRes->stSubSclIsr.u32IrqEnMode);
    if (eIrqStatus & E_MHAL_SCL_IRQ_VSYNC)
    {
        pstDevRes->stSubSclIsr.u32VsyncCnt++;
    }
    if (eIrqStatus & E_MHAL_SCL_IRQ_FRAMEDONE)
    {
        pstDevRes->stSubSclIsr.u32FrameDoneCnt++;
        MI_VPE_GET_TIME_US(pstDevRes->stSubSclIsr.u64FrameDoneTime);
        MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_ISR, 2115, "frame SCL DONE cnt %d, time %llu \n",
                          pstDevRes->stSubSclIsr.u32FrameDoneCnt, pstDevRes->stSubSclIsr.u64FrameDoneTime);
        mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, MI_VPE_SCL_FRAME_PASSID);
    }
}

void _MI_VPE_IspIsr(MI_U32 irq, void *data)
{
    MI_VPE_DevRes_t *pstDevRes = (MI_VPE_DevRes_t *)data;
    MHalVpeIspIrqStatus_e eIrqStatus;
    MI_U8 u8NodeId = 0;

    memset(&eIrqStatus, 0, sizeof(eIrqStatus));
    eIrqStatus = MHalVpeIspCheckIrq(pstDevRes->stIspIsr.u32IrqEnMode);
    if (eIrqStatus == 0)
    {
        return;
    }
    MHalVpeIspClearIrq(pstDevRes->stIspIsr.u32IrqEnMode);

    if (eIrqStatus & 4)
    {
        pstDevRes->stIspIsr.u32VsyncCnt++;
        _MI_VPE_PerformCallBackList(pstDevRes, &pstDevRes->stCallBackList[0]);
    }

    if (eIrqStatus & 2)
    {
        if (pstDevRes->pstSclRealCmdQInf)
        {
            for (u8NodeId = 0; u8NodeId < MI_VPE_DROP_FENCE_NUM; u8NodeId++)
            {
                if (pstDevRes->stIspDropFence[u8NodeId].bStatus == FALSE)
                {
                    MI_U16 u16DropFence = _MI_VPE_ReadFence(pstDevRes->pstSclRealCmdQInf);

                    pstDevRes->stIspDropFence[u8NodeId].u16DropFence = u16DropFence;
                    pstDevRes->stIspDropFence[u8NodeId].bStatus = TRUE;
                    break;
                }
                u8NodeId++;
            }
            if (u8NodeId == MI_VPE_DROP_FENCE_NUM)
            {
                DBG_ERR(2081, "ISP drop list Full \n");
            }
        }
        pstDevRes->stIspIsr.u32FrameDropCnt++;
    }

    if (eIrqStatus & 3)
    {
        pstDevRes->stIspIsr.u32FrameDoneCnt++;
        pstDevRes->eIspIrqStatus = eIrqStatus;
        MI_VPE_GET_TIME_US(pstDevRes->stIspIsr.u64FrameDoneTime);
        _MI_VPE_PerformCallBackList(pstDevRes, &pstDevRes->stCallBackList[1]);
        MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_ISR, 2607, "isr dma done cnt %d,status %d, time %llu \n",
                          pstDevRes->stIspIsr.u32FrameDoneCnt, eIrqStatus, pstDevRes->stIspIsr.u64FrameDoneTime);
        mi_sys_GetCurPts(&pstDevRes->u64IspDonePts);
        CamOsTcondSignal(&pstDevRes->stIspWaitDone);
        mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, MI_VPE_SCL_REAL_PASSID);
    }
}

void _MI_VPE_LdcIsrCallBack(MI_BOOL bFrameDone)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_ISR, 2621, "ldc bframe done %d \n", bFrameDone);
    if (bFrameDone == TRUE)
    {
        MI_VPE_GET_TIME_US(pstDevRes->u64LdcFrameDoneTime);
        mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, MI_VPE_LDC_PASSID);
    }
}

static MI_S32 _MI_VPE_GetPortSrcRes(MI_VPE_ChnRes_t *pstChnRes, MI_U32 index, MI_SYS_BufFrameConfig_t *pstBufConfig)
{
    MI_VPE_SclPortRes_t *pstSclPortRes = NULL;
    MI_U32 s32SrcPort = pstChnRes->s32VirSrcPort[index];

    _MI_VPE_GetSclPortRes(pstChnRes->VpeCh, s32SrcPort, &pstSclPortRes);
    if (pstSclPortRes == NULL)
        return -1;
    pstBufConfig->u16Width = pstSclPortRes->stMutexPortMode.u16Width;
    pstBufConfig->u16Height = pstSclPortRes->stMutexPortMode.u16Height;
    pstBufConfig->eFormat = pstSclPortRes->stMutexPortMode.ePixelFormat;

    return MI_SUCCESS;
}

static mi_sys_TaskPrepareRes_e _MI_SclReal_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                                 mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    MI_U8 u8PortId = 0, i = 0;
    MI_S32 u32AtomTask = 0, s32Ret = MI_SUCCESS;
    MI_VPE_ChnRes_t *pstChnRes = NULL;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_SclPortRes_t *pstSclPortRes = NULL;
    MI_VPE_SclRealPassRes_t *pstSclRealPassRes = NULL;
    MI_U16 u16Width = 0;
    MI_U16 u16Height = 0;
    MI_BOOL bNeedBuff = FALSE;
    mi_sys_TaskPrepareRes_e ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_SUCCESS;
    MI_U64 u64TargetPts = 0;

    MI_SYS_BUG_ON(2180, !pstBufConfig);
    MI_SYS_BUG_ON(2181, !pstInputTask);
    MI_VPE_CHECK_CHNID(2182, pstInputTask->u32ChnId);
    pstDevRes->u32PointLine = 0x887;
    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_FLOW, 2184, "flow \n");
    pstChnRes = &pstDevRes->astChnRes[pstInputTask->u32ChnId];
    pstSclRealPassRes = &pstChnRes->stSclRealPassRes;
    MI_VPE_CHN_DOWN_READ(2190, pstChnRes);
    if (pstInputTask->u32MaxValidInputPortNum != 1 || pstInputTask->pastInputPortBufInfo[0] == NULL
        || pstInputTask->pastInputPortBufInfo[0]->eBufType != E_MI_SYS_BUFDATA_FRAME || pstChnRes->eStatus != E_MI_VPE_CHANNEL_STATUS_START)
    {
        MI_VPE_DBG_PRINTK(pstSclRealPassRes->stPassDebugInfo.u32Dbglev & MI_VPE_PASS_DBG_LOOP, 2195, "maxinputnum %d, inputbufinfo %p, status %d \n",
                          pstInputTask->u32MaxValidInputPortNum, pstInputTask->pastInputPortBufInfo[0], pstChnRes->eStatus);
        ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }
    pstSclRealPassRes->stPassDebugInfo.stPrePareFuncDbg.u64Cnt++;
    MI_VPE_GET_TIME_US(pstSclRealPassRes->stPassDebugInfo.stPrePareFuncDbg.u64EnterTime);
    if (pstSclRealPassRes->stPassDebugInfo.bClearBindQ == TRUE)
    {
        MI_VPE_DBG_PRINTK(pstSclRealPassRes->stPassDebugInfo.u32Dbglev & MI_VPE_PASS_DBG_LOOP, 2208, "bClearBindQ %d Drop input\n", pstSclRealPassRes->stPassDebugInfo.bClearBindQ);
        ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }
    u32AtomTask = CamOsAtomicRead(&pstSclRealPassRes->stPassDebugInfo.stAtomTask);
    if (u32AtomTask > pstDevRes->u8InitAtomValue[MI_VPE_SCL_REAL_PASSID] || u32AtomTask < 0)
    {
        MI_VPE_DBG_PRINTK(pstSclRealPassRes->stPassDebugInfo.u32Dbglev & MI_VPE_PASS_DBG_LOOP, 2218, "u32AtomTask = %d, and drop\n", u32AtomTask);
        ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_BUSY;
        goto EXIT;
    }
    _MI_VPE_ParseOutPutPortSideBandMsg(pstInputTask->u32ChnId, MI_VPE_SCL_REAL_PASSID);
    if (pstChnRes->stLdcPassRes.bLdcCreat == TRUE)
    {
        s32Ret = mi_ldc_GetInputRect(0, pstInputTask->u32ChnId, &pstChnRes->stCropWin);
        if (s32Ret != MI_SUCCESS)
            DBG_ERR(2231, "chn %d, GET ldc intput size fail \n", pstInputTask->u32ChnId);
    }
    if (pstChnRes->bSetParam)
    {
        pstChnRes->stMutexChnnPara = pstChnRes->stChnnPara;
    }
    else
    {
        pstChnRes->stMutexChnnPara.eHDRType = E_MI_VPE_HDR_TYPE_OFF;
        pstChnRes->stMutexChnnPara.e3DNRLevel = E_MI_VPE_3DNR_LEVEL2;
    }
    pstChnRes->stMutexCropWin = pstChnRes->stCropWin;
    pstChnRes->eMutexRotationType = pstChnRes->eRotationType;
    for (u8PortId = 0; u8PortId < MI_VPE_MAX_SCL_NUM; u8PortId++)
    {
        _MI_VPE_GetSclPortRes(pstInputTask->u32ChnId, u8PortId, &pstSclPortRes);
        if (pstChnRes->stPortRes[u8PortId].u8PassId != MI_VPE_SCL_REAL_PASSID)
            continue;
        memcpy(&pstSclPortRes->stMutexPortMode, &pstSclPortRes->stPortMode, sizeof(MI_VPE_PortMode_t));
        if (pstSclPortRes->bSetPortCrop == TRUE)
            memcpy(&pstSclPortRes->stMutexPortCrop, &pstSclPortRes->stPortCrop, sizeof(MI_SYS_WindowRect_t));
        memcpy(&pstSclPortRes->stMutexShowPosition, &pstSclPortRes->stShowPosition, sizeof(MI_SYS_WindowRect_t));
        if ((u8PortId != 2 || !(pstSclRealPassRes->stSclRes.eSclOutPutMode & E_MHAL_SCL_OUTPUT_MODE_SCALING_2LEVEL_MODE)) && pstSclPortRes->bSetPortCrop == FALSE)
        {
            MI_U16 u16Height = 0;
            MI_U16 u16Width = 0;

            if (pstChnRes->stMutexCropWin.u16Width && pstChnRes->stMutexCropWin.u16Height
                && (pstChnRes->stChnnAttr.eRunningMode == E_MI_VPE_RUN_CAM_MODE || pstChnRes->stChnnAttr.eRunningMode == E_MI_VPE_RUN_DVR_MODE))
            {
                u16Width = pstChnRes->stMutexCropWin.u16Width;
                u16Height = pstChnRes->stMutexCropWin.u16Height;
            }
            else
            {
                u16Width = pstInputTask->pastInputPortBufInfo[0]->stFrameData.stContentCropWindow.u16Width;
                u16Height = ((pstChnRes->stChnnAttr.eRunningMode & E_MI_VPE_RUN_CAM_MODE) && pstChnRes->stMutexChnnPara.eHDRType != E_MI_VPE_HDR_TYPE_OFF) ?
                            pstInputTask->pastInputPortBufInfo[0]->stFrameData.stContentCropWindow.u16Height / 2 :
                            pstInputTask->pastInputPortBufInfo[0]->stFrameData.stContentCropWindow.u16Height;
            }
            pstSclPortRes->stMutexPortCrop.u16X = 0;
            pstSclPortRes->stMutexPortCrop.u16Y = 0;
            if (pstChnRes->eMutexRotationType == E_MI_SYS_ROTATE_90 || pstChnRes->eMutexRotationType == E_MI_SYS_ROTATE_270)
            {
                pstSclPortRes->stMutexPortCrop.u16Width = u16Height;
                pstSclPortRes->stMutexPortCrop.u16Height = u16Width;
            }
            else
            {
                pstSclPortRes->stMutexPortCrop.u16Width = u16Width;
                pstSclPortRes->stMutexPortCrop.u16Height = u16Height;
            }
        }
    }

    if (pstChnRes->stChnnAttr.eRunningMode & E_MI_VPE_RUN_REALTIME_TOP_MODE)
        u64TargetPts = pstSclRealPassRes->stSclRes.bUsed == TRUE ? pstDevRes->u64SclDonePts : pstDevRes->u64IspDonePts;
    else
        u64TargetPts = pstInputTask->pastInputPortBufInfo[0]->u64Pts;
    for (u8PortId = 0; u8PortId < MI_VPE_MAX_SCL_NUM; u8PortId++)
    {
        _MI_VPE_GetSclPortRes(pstInputTask->u32ChnId, u8PortId, &pstSclPortRes);
        if (pstChnRes->stPortRes[u8PortId].u8PassId != MI_VPE_SCL_REAL_PASSID)
            continue;
        if (pstSclPortRes->bEnable == TRUE && pstChnRes->stPortRes[u8PortId].bEnable == TRUE)
        {
            if (pstSclPortRes->stMutexPortMode.u16Width == 0 || pstSclPortRes->stMutexPortMode.u16Height == 0)
            {
                DBG_ERR(2353, "pass0 port %d, have en, but width %d, height %d ==0\n", u8PortId, pstSclPortRes->stMutexPortMode.u16Width,
                        pstSclPortRes->stMutexPortMode.u16Height);
                continue;
            }
            pstBufConfig->astOutputPortPerfBufConfig[u8PortId].eBufType = E_MI_SYS_BUFDATA_FRAME;
            pstBufConfig->astOutputPortPerfBufConfig[u8PortId].u64TargetPts = u64TargetPts;
            pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.eFrameScanMode = pstInputTask->pastInputPortBufInfo[0]->stFrameData.eFrameScanMode;
            pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.eFormat = pstSclPortRes->stMutexPortMode.ePixelFormat;
            pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.u16Width = pstSclPortRes->stMutexPortMode.u16Width;
            pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.u16Height = pstSclPortRes->stMutexPortMode.u16Height;
            pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.stFrameBufExtraConf.bClearPadding = FALSE;
            pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.stFrameBufExtraConf.u16BufHAlignment = 16;
            pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.stFrameBufExtraConf.u16BufVAlignment = 2;
            pstBufConfig->bSupportInplaceProcess[u8PortId] = FALSE;
            pstBufConfig->bNeedAllocOutputBuf[u8PortId] = TRUE;
            bNeedBuff |= pstBufConfig->bNeedAllocOutputBuf[u8PortId];
            DBG_INFO(2376, "port %d, width %d, height %d, pixel %d \n", u8PortId, pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.u16Width,
                     pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.u16Height, pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.eFormat);
        }
    }
    for (i = 0; i < pstChnRes->u32VirtualPortNum; i++)
    {
        u8PortId = pstChnRes->u32VirPort[i];
        if (pstChnRes->stPortRes[u8PortId].bEnable == TRUE)
        {
            pstBufConfig->astOutputPortPerfBufConfig[u8PortId].eBufType = E_MI_SYS_BUFDATA_FRAME;
            pstBufConfig->astOutputPortPerfBufConfig[u8PortId].u64TargetPts = u64TargetPts;
            pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.eFrameScanMode = pstInputTask->pastInputPortBufInfo[0]->stFrameData.eFrameScanMode;
            pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.stFrameBufExtraConf.u16BufHAlignment = 16;
            pstBufConfig->bSupportInplaceProcess[u8PortId] = FALSE;
            s32Ret = _MI_VPE_GetPortSrcRes(pstChnRes, i, &pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg);
            pstBufConfig->bNeedAllocOutputBuf[u8PortId] = s32Ret == MI_SUCCESS ? TRUE : FALSE;
            bNeedBuff |= pstBufConfig->bNeedAllocOutputBuf[u8PortId];
            DBG_INFO(2397, "port %d, width %d, height %d, pixel %d \n", u8PortId, pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.u16Width,
                     pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.u16Height, pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.eFormat);
        }
    }

    u16Width = pstInputTask->pastInputPortBufInfo[0]->stFrameData.stContentCropWindow.u16Width;
    u16Height = ((pstChnRes->stChnnAttr.eRunningMode & E_MI_VPE_RUN_CAM_MODE) && pstChnRes->stMutexChnnPara.eHDRType != E_MI_VPE_HDR_TYPE_OFF) ?
                pstInputTask->pastInputPortBufInfo[0]->stFrameData.stContentCropWindow.u16Height / 2 :
                pstInputTask->pastInputPortBufInfo[0]->stFrameData.stContentCropWindow.u16Height;
    if (pstChnRes->eMutexRotationType == E_MI_SYS_ROTATE_90 || pstChnRes->eMutexRotationType == E_MI_SYS_ROTATE_270)
    {
        MI_U16 u16temp = u16Width;

        u16Width = u16Height;
        u16Height = u16temp;
    }
    if (pstSclRealPassRes->stIspPortRes.bEnable == TRUE)
    {
        if (_MI_VPE_CheckChannelCropChanged(pstInputTask->u32ChnId, u16Width, u16Height))
        {
            pstSclRealPassRes->stIspPortRes.stIspOutPortSize.u16Width = pstChnRes->stRealHWCrop.u16Width;
            pstSclRealPassRes->stIspPortRes.stIspOutPortSize.u16Height = pstChnRes->stRealHWCrop.u16Height;
        }
        pstBufConfig->astOutputPortPerfBufConfig[3].eBufType = E_MI_SYS_BUFDATA_FRAME;
        pstBufConfig->astOutputPortPerfBufConfig[3].u64TargetPts = u64TargetPts;
        pstBufConfig->astOutputPortPerfBufConfig[3].stFrameCfg.eFrameScanMode = pstInputTask->pastInputPortBufInfo[0]->stFrameData.eFrameScanMode;
        pstBufConfig->astOutputPortPerfBufConfig[3].stFrameCfg.eFormat = pstSclRealPassRes->stIspPortRes.ePixelFormat;
        pstBufConfig->astOutputPortPerfBufConfig[3].stFrameCfg.u16Width = pstSclRealPassRes->stIspPortRes.stIspOutPortSize.u16Width;
        pstBufConfig->astOutputPortPerfBufConfig[3].stFrameCfg.u16Height = pstSclRealPassRes->stIspPortRes.stIspOutPortSize.u16Height;
        pstBufConfig->astOutputPortPerfBufConfig[3].stFrameCfg.stFrameBufExtraConf.bClearPadding = FALSE;
        pstBufConfig->astOutputPortPerfBufConfig[3].stFrameCfg.stFrameBufExtraConf.u16BufHAlignment = 16;
        pstBufConfig->astOutputPortPerfBufConfig[3].stFrameCfg.stFrameBufExtraConf.u16BufVAlignment = 2;
        pstBufConfig->bSupportInplaceProcess[3] = FALSE;
        pstBufConfig->bNeedAllocOutputBuf[3] = TRUE;
        bNeedBuff |= pstBufConfig->bNeedAllocOutputBuf[3];
        DBG_INFO(2436, "port %d, width %d, height %d, pixel %d \n", MI_VPE_SCLREALPASS_ISPPORTID, pstBufConfig->astOutputPortPerfBufConfig[3].stFrameCfg.u16Width,
                 pstBufConfig->astOutputPortPerfBufConfig[3].stFrameCfg.u16Height, pstBufConfig->astOutputPortPerfBufConfig[3].stFrameCfg.eFormat);
    }
    if (pstSclRealPassRes->stIrPortRes.bEnable == TRUE)
    {
        pstSclRealPassRes->stIrPortRes.stIrPortSize.u16Width = u16Width / 2;
        pstSclRealPassRes->stIrPortRes.stIrPortSize.u16Height = u16Height / 2;
        pstSclRealPassRes->stIrPortRes.ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
        pstBufConfig->astOutputPortPerfBufConfig[4].eBufType = E_MI_SYS_BUFDATA_FRAME;
        pstBufConfig->astOutputPortPerfBufConfig[4].u64TargetPts = u64TargetPts;
        pstBufConfig->astOutputPortPerfBufConfig[4].stFrameCfg.eFrameScanMode = pstInputTask->pastInputPortBufInfo[0]->stFrameData.eFrameScanMode;
        pstBufConfig->astOutputPortPerfBufConfig[4].stFrameCfg.eFormat = pstSclRealPassRes->stIrPortRes.ePixelFormat;
        pstBufConfig->astOutputPortPerfBufConfig[4].stFrameCfg.u16Width = pstSclRealPassRes->stIrPortRes.stIrPortSize.u16Width;
        pstBufConfig->astOutputPortPerfBufConfig[4].stFrameCfg.u16Height = pstSclRealPassRes->stIrPortRes.stIrPortSize.u16Height;
        pstBufConfig->astOutputPortPerfBufConfig[4].stFrameCfg.stFrameBufExtraConf.bClearPadding = FALSE;
        pstBufConfig->astOutputPortPerfBufConfig[4].stFrameCfg.stFrameBufExtraConf.u16BufHAlignment = 16;
        pstBufConfig->astOutputPortPerfBufConfig[4].stFrameCfg.stFrameBufExtraConf.u16BufVAlignment = 2;
        pstBufConfig->bSupportInplaceProcess[4] = FALSE;
        pstBufConfig->bNeedAllocOutputBuf[4] = TRUE;
        bNeedBuff |= pstBufConfig->bNeedAllocOutputBuf[4];
        DBG_INFO(2460, "port %d, width %d, height %d, pixel %d \n", MI_VPE_SCLREALPASS_IRPORTID, pstBufConfig->astOutputPortPerfBufConfig[4].stFrameCfg.u16Width,
                 pstBufConfig->astOutputPortPerfBufConfig[4].stFrameCfg.u16Height, pstBufConfig->astOutputPortPerfBufConfig[4].stFrameCfg.eFormat);
    }
    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_FLOW, 2464, "flow \n");
    pstDevRes->u32PointLine = 0x9a1;
    if (bNeedBuff == FALSE)
    {
        MI_VPE_DBG_PRINTK(pstSclRealPassRes->stPassDebugInfo.u32Dbglev & MI_VPE_PASS_DBG_LOOP, 2469, "all port disable, drop input\n");
        ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }

EXIT:
    MI_VPE_GET_TIME_US(pstSclRealPassRes->stPassDebugInfo.stPrePareFuncDbg.u64DoneTime);
    MI_VPE_DBG_PRINTK(pstSclRealPassRes->stPassDebugInfo.u32Dbglev & MI_VPE_PASS_DBG_FUNC_TIME, 2479, "Prepare CostTime %llu, Isr->Prepare time %llu \n",
                      MI_VPE_TIME_DIFF(pstSclRealPassRes->stPassDebugInfo.stPrePareFuncDbg.u64DoneTime, pstSclRealPassRes->stPassDebugInfo.stPrePareFuncDbg.u64EnterTime),
                      pstSclRealPassRes->stSclRes.bUsed ?
                      MI_VPE_TIME_DIFF(pstSclRealPassRes->stPassDebugInfo.stPrePareFuncDbg.u64EnterTime, pstDevRes->stMainSclIsr.u64FrameDoneTime) :
                      MI_VPE_TIME_DIFF(pstSclRealPassRes->stPassDebugInfo.stPrePareFuncDbg.u64EnterTime, pstDevRes->stIspIsr.u64FrameDoneTime));
    if (ePrePareTaskStatus == E_MI_SYS_TASK_PREPARE_SUCCESS && pstInputTask->pastInputPortBufInfo[0]->stFrameData.ePhylayoutType == NORMAL_FRAME_DATA
        && pstSclRealPassRes->stPassDebugInfo.bClearInputBuffer == TRUE)
    {
        void *pBuffer = NULL;
        MI_U32 u32BuffSize = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u32BufSize;

        pBuffer = mi_sys_Vmap(pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[0], u32BuffSize, FALSE);
        memset(pBuffer, 0, u32BuffSize);
        mi_sys_UnVmap(pBuffer);
    }
    if (ePrePareTaskStatus == E_MI_SYS_TASK_PREPARE_DROP)
        pstSclRealPassRes->stPassDebugInfo.u64DropTaskCnt++;
    MI_VPE_CHN_UP_READ(2501, pstChnRes);

    return ePrePareTaskStatus;
}

static mi_sys_TaskPrepareRes_e _MI_SclReal_OnPrepareOutputTaskMetaInfo(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                                                       mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                                       mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_U32 u8PortId = 0;
    MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[pstInputTask->u32ChnId];
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_FLOW, 3133, "flow \n");
    MI_VPE_CHN_DOWN_READ(2513, pstChnRes);
    for (u8PortId = 0; u8PortId < MI_VPE_MAX_PASS_PORT_NUM; u8PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId])
        {
            if (pstDevRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6)
            {
                pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFrameData.stFrameIspInfo.eType = E_MI_SYS_FRAME_ISP_INFO_TYPE_GLOBAL_GRADIENT;
                pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFrameData.stFrameIspInfo.uIspInfo.u32GlobalGradient = pstChnRes->u32LastGardient;
            }
            else
            {
                pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFrameData.stFrameIspInfo.eType = E_MI_SYS_FRAME_ISP_INFO_TYPE_GLOBAL_GRADIENT;
                pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFrameData.stFrameIspInfo.uIspInfo.u32GlobalGradient =
                    pstChnRes->u32LastQpHistogram[u8PortId];
            }

            if (pstChnRes->u32CurVsyncNum < pstChnRes->u32EndVsyncNum && (pstChnRes->stChnnAttr.eRunningMode & E_MI_VPE_RUN_REALTIME_TOP_MODE))
            {
                DBG_INFO(2532, KERN_DEBUG "%s vpe port %u, drop\n", __func__, u8PortId);
                pstOutputTask->pastOutputPortBufInfo[u8PortId]->bDrop = TRUE;
            }
            else
            {
                pstOutputTask->pastOutputPortBufInfo[u8PortId]->bDrop = FALSE;
            }
        }
    }
    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_FLOW, 3163, "flow \n");
    MI_VPE_CHN_UP_READ(2543, pstChnRes);

    return E_MI_SYS_TASK_PREPARE_SUCCESS;
}

static mi_sys_TaskStatus_e _MI_SclReal_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                        mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnRes = NULL;
    MI_VPE_SclPortRes_t *pstSclPortRes = NULL;
    MI_VPE_SclRealPassRes_t *pstSclRealPassRes = NULL;
    MI_BOOL bRotChanged = FALSE;
    MI_BOOL bInputChanged = FALSE;
    MI_BOOL bIspMirrorFlipChanged = FALSE;
    MI_BOOL bHasOutBuf = FALSE;
    MI_BOOL bSclUsed = FALSE;
    MI_U8 u8PortId = 0, i = 0;
    MHalFrameInfo_t stFrameInfo;
    MI_BOOL bVifMask = FALSE;
    mi_vpe_TaskDebugInfo_t stTaskInfo;
    MI_BOOL bAllFrameRateCtl = TRUE;
    mi_sys_TaskStatus_e eTaskStatus = E_MI_SYS_TASK_RUNING;
    MI_U64 u64SclProcessCostTime = 0, u64IspProcessCostTime = 0;

    memset(&stTaskInfo, 0, sizeof(mi_vpe_TaskDebugInfo_t));
    memset(&stFrameInfo, 0, sizeof(MHalFrameInfo_t));
    pstDevRes->u32PointLine = 0xa09;
    MI_SYS_BUG_ON(2570, !pstInputTask);
    MI_VPE_CHECK_CHNID(2571, pstInputTask->u32ChnId);
    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_FLOW, 2572, "flow \n");
    pstChnRes = &pstDevRes->astChnRes[pstInputTask->u32ChnId];
    pstSclRealPassRes = &pstChnRes->stSclRealPassRes;
    MI_VPE_CHN_DOWN_READ(2578, pstChnRes);
    if (pstInputTask->u32MaxValidInputPortNum != 1 || pstInputTask->pastInputPortBufInfo[0] == NULL
        || pstInputTask->pastInputPortBufInfo[0]->eBufType != E_MI_SYS_BUFDATA_FRAME || pstChnRes->eStatus != E_MI_VPE_CHANNEL_STATUS_START)
    {
        MI_VPE_DBG_PRINTK(pstSclRealPassRes->stPassDebugInfo.u32Dbglev & MI_VPE_PASS_DBG_LOOP, 2583, "maxValidinputNum %d, inputbufferinfo %p, chn status %d\n",
                          pstInputTask->u32MaxValidInputPortNum, pstInputTask->pastInputPortBufInfo[0], pstChnRes->eStatus);
        eTaskStatus = (pstChnRes->stChnnAttr.eRunningMode & E_MI_VPE_RUN_REALTIME_TOP_MODE) ? E_MI_SYS_TASK_RETRY_LATER : E_MI_SYS_TASK_DROP;
        goto EXIT;
    }
    if (pstOutputTask == NULL)
    {
        MI_VPE_DBG_PRINTK(pstSclRealPassRes->stPassDebugInfo.u32Dbglev & MI_VPE_PASS_DBG_LOOP, 2594, "output task %p \n", pstOutputTask);
        eTaskStatus = (pstChnRes->stChnnAttr.eRunningMode & E_MI_VPE_RUN_REALTIME_TOP_MODE) ? E_MI_SYS_TASK_RETRY_LATER : E_MI_SYS_TASK_DROP;
        pstSclRealPassRes->stPassDebugInfo.u32EnqueOutTaskNullCnt++;
        goto EXIT;
    }
    for (u8PortId = 0; u8PortId < MI_VPE_MAX_SCL_NUM; u8PortId++)
    {
        _MI_VPE_GetSclPortRes(pstInputTask->u32ChnId, u8PortId, &pstSclPortRes);
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId])
        {
            bHasOutBuf = TRUE;
            bSclUsed = TRUE;
            pstSclRealPassRes->stPortDebugInfo[u8PortId].u64GetOutputBufferCnt++;
        }
        else if (pstSclPortRes->bEnable == TRUE)
        {
            pstSclRealPassRes->stPortDebugInfo[u8PortId].u64GetOutputBuffFailCnt++;
            bAllFrameRateCtl &= pstOutputTask->bOutputPortMaskedByFrmrateCtrl[u8PortId];
        }
    }
    for (i = 0; i < pstChnRes->u32VirtualPortNum; i++)
    {
        u8PortId = pstChnRes->u32VirPort[i];
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId])
        {
            bHasOutBuf = TRUE;
            bSclUsed = TRUE;
            pstSclRealPassRes->stPortDebugInfo[u8PortId].u64GetOutputBufferCnt++;
        }
        else if (pstSclPortRes->bEnable == TRUE)
        {
            pstSclRealPassRes->stPortDebugInfo[u8PortId].u64GetOutputBuffFailCnt++;
        }
    }
    if (pstSclRealPassRes->stIspPortRes.bEnable == TRUE)
    {
        if (pstOutputTask->pastOutputPortBufInfo[3])
        {
            bHasOutBuf = TRUE;
            pstSclRealPassRes->stPortDebugInfo[3].u64GetOutputBufferCnt++;
        }
        else
        {
            pstSclRealPassRes->stPortDebugInfo[3].u64GetOutputBuffFailCnt++;
            bAllFrameRateCtl &= pstOutputTask->bOutputPortMaskedByFrmrateCtrl[3];
        }
    }
    if (bHasOutBuf == FALSE)
    {
        pstSclRealPassRes->stPassDebugInfo.u64DropTaskCnt++;
        MI_VPE_DBG_PRINTK(pstSclRealPassRes->stPassDebugInfo.u32Dbglev & MI_VPE_PASS_DBG_LOOP, 2662, "all output not get output buffer, drop \n");
        eTaskStatus = bAllFrameRateCtl == TRUE ? E_MI_SYS_TASK_DROP : E_MI_SYS_TASK_RETRY_LATER;
        goto EXIT;
    }
    pstSclRealPassRes->stPassDebugInfo.stEnqueFuncDbg.u64Cnt++;
    MI_VPE_GET_TIME_US(pstSclRealPassRes->stPassDebugInfo.stEnqueFuncDbg.u64EnterTime);
    pstOutputTask->pOutputTaskDrvPrivData = CamOsMemCacheAlloc(&pstDevRes->stTaskInfoMemCach);
    pstInputTask->pInputTaskDrvPrivData = CamOsMemCacheAlloc(&pstDevRes->stTaskInfoMemCach);
    stTaskInfo.u32TaskIsrCnt = bSclUsed ? pstDevRes->stMainSclIsr.u32FrameDoneCnt : pstDevRes->stIspIsr.u32FrameDoneCnt;
    stTaskInfo.bSclUsed = bSclUsed;
    if (pstOutputTask->pOutputTaskDrvPrivData && pstInputTask->pInputTaskDrvPrivData)
    {
        memcpy(pstOutputTask->pOutputTaskDrvPrivData, &stTaskInfo, sizeof(mi_vpe_TaskDebugInfo_t));
        memcpy(pstInputTask->pInputTaskDrvPrivData, &stTaskInfo, sizeof(mi_vpe_TaskDebugInfo_t));
    }
    else
    {
        DBG_ERR(2692, "memcashe alloc fail \n");
    }

    pstSclRealPassRes->stPassDebugInfo.last_jiffies = jiffies;
    pstSclRealPassRes->stSclRes.pstCmdQInf = pstMHALCMDQ;
    pstDevRes->pstSclRealCmdQInf = pstMHALCMDQ;
    pstSclRealPassRes->stSclRes.bUseDMA = FALSE;
    bInputChanged = _MI_VPE_CheckInputChanged(&pstSclRealPassRes->stRealSrcWin, pstInputTask);
    if (pstChnRes->stChnnAttr.eRunningMode & E_MI_VPE_RUN_REALTIME_TOP_MODE)
        pstSclRealPassRes->stRealSrcWin.u32Stride[0] = 0;
    bRotChanged = _MI_VPE_CheckRotationChanged(pstInputTask->u32ChnId);
    bIspMirrorFlipChanged = _MI_VPE_CheckIspMirrorFlipChanged(pstInputTask->u32ChnId);
    if (bInputChanged || bRotChanged || bIspMirrorFlipChanged || pstChnRes->stMutexChnnPara.eHDRType != pstChnRes->stRealIspInputCfg.eHDRMode
        || pstChnRes->stMutexChnnPara.e3DNRLevel != pstChnRes->stRealIspInputCfg.u323DNRLevel)
    {
        MI_U16 u16ValidSrcHeight = 0;
        MHalVpeIspRotationConfig_t stRotCfg;

        memset(&stRotCfg, 0, sizeof(MHalVpeIspRotationConfig_t));
        if (pstChnRes->stChnnAttr.eRunningMode & E_MI_VPE_RUN_REALTIME_TOP_MODE)
            _MI_VPE_CheckVifMask(pstChnRes);
        if ((pstChnRes->stChnnAttr.eRunningMode & E_MI_VPE_RUN_CAM_MODE) && pstChnRes->stMutexChnnPara.eHDRType != E_MI_VPE_HDR_TYPE_OFF)
            u16ValidSrcHeight = pstSclRealPassRes->stRealSrcWin.u16Height / 2;
        else
            u16ValidSrcHeight = pstSclRealPassRes->stRealSrcWin.u16Height;
        stRotCfg.enRotType = _MI_VPE_GetIspRotType(pstChnRes->bRealIspMirror, pstChnRes->bRealIspFlip, pstChnRes->eRealRotationType);
        DBG_KMSG(2728, "chn %d MHalVpeIspRotationConfig rotate:%d\n", pstInputTask->u32ChnId, stRotCfg.enRotType);
        MHalVpeIspRotationConfig(pstChnRes->pIspCtx, &stRotCfg);
        if (_MI_VPE_TransPixelFormatToMhal(pstSclRealPassRes->stRealSrcWin.ePixelFormat, &pstChnRes->stRealIspInputCfg.ePixelFormat,
                                           &pstChnRes->stRealIspInputCfg.eDataPrecision) != MI_SUCCESS)
            DBG_ERR(2733, "Trans pixelformat %d To Mhal Fail\n", pstSclRealPassRes->stRealSrcWin.ePixelFormat);
        if (pstDevRes->bFBCMode == TRUE && pstDevRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6E && (pstChnRes->stChnnAttr.eRunningMode & E_MI_VPE_RUN_CAM_TOP_MODE)
            && (pstChnRes->stRealIspInputCfg.eDataPrecision == E_MHAL_DATA_PRECISION_10BPP || pstChnRes->stRealIspInputCfg.eDataPrecision == E_MHAL_DATA_PRECISION_12BPP))
            pstChnRes->stRealIspInputCfg.u32DmaFbcEnable = TRUE;
        pstChnRes->stRealIspInputCfg.u32Width = pstSclRealPassRes->stRealSrcWin.u16Width;
        pstChnRes->stRealIspInputCfg.u32Height = u16ValidSrcHeight;
        pstChnRes->stRealIspInputCfg.eCompressMode = (MHalPixelCompressMode_e)pstSclRealPassRes->stRealSrcWin.eCompressMode;
        pstChnRes->stRealIspInputCfg.eHDRMode = (MHalHDRType_e)pstChnRes->stMutexChnnPara.eHDRType;
        pstChnRes->stRealIspInputCfg.u323DNRLevel = pstChnRes->stMutexChnnPara.e3DNRLevel;
        DBG_KMSG(2754, "chn %d MHalVpeIspInputConfig  res:%u * %u, ePixFmt:%d, dataPre %d, eInput: %d, eHDRMode: %d, u323DNRLevel: %u, FBC %d\n",
                 pstInputTask->u32ChnId, pstChnRes->stRealIspInputCfg.u32Width, pstChnRes->stRealIspInputCfg.u32Height,
                 pstChnRes->stRealIspInputCfg.ePixelFormat, pstChnRes->stRealIspInputCfg.eDataPrecision, pstChnRes->stRealIspInputCfg.eInput,
                 pstChnRes->stRealIspInputCfg.eHDRMode, pstChnRes->stRealIspInputCfg.u323DNRLevel, pstChnRes->stRealIspInputCfg.u32DmaFbcEnable);
        MI_VPE_EXEC_FUNC(2756, MHalVpeIspInputConfig(pstChnRes->pIspCtx, &pstChnRes->stRealIspInputCfg));
        if (pstSclRealPassRes->stSclRes.bUsed == TRUE)
        {
            MI_BOOL bRot = pstChnRes->eRealRotationType == E_MI_SYS_ROTATE_90 || pstChnRes->eRealRotationType == E_MI_SYS_ROTATE_270;

            pstSclRealPassRes->stSclRes.stSclInputCfg.u16Width = bRot ? u16ValidSrcHeight : pstSclRealPassRes->stRealSrcWin.u16Width;
            pstSclRealPassRes->stSclRes.stSclInputCfg.u16Height = bRot ? pstSclRealPassRes->stRealSrcWin.u16Width : u16ValidSrcHeight;
            pstSclRealPassRes->stSclRes.stSclInputCfg.eCompressMode = (MHalPixelCompressMode_e)pstSclRealPassRes->stRealSrcWin.eCompressMode;
            pstSclRealPassRes->stSclRes.stSclInputCfg.ePixelFormat = (MHalPixelFormat_e)pstSclRealPassRes->stRealSrcWin.ePixelFormat;
            DBG_KMSG(2777, "chn %d MHalVpeSclInputConfig:  res: %u*%u, eCompressMode: %d, ePixelFormat: %d \n", pstInputTask->u32ChnId,
                     pstSclRealPassRes->stSclRes.stSclInputCfg.u16Width, pstSclRealPassRes->stSclRes.stSclInputCfg.u16Height,
                     pstSclRealPassRes->stSclRes.stSclInputCfg.eCompressMode, pstSclRealPassRes->stSclRes.stSclInputCfg.ePixelFormat);
            MI_VPE_EXEC_FUNC(2779, MHalVpeSclInputConfig(pstSclRealPassRes->stSclRes.pSclCtx, &pstSclRealPassRes->stSclRes.stSclInputCfg));
        }
    }

    for (i = 0; i < pstOutputTask->u32MaxValidOutputPortNum; i++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[i])
        {
            stFrameInfo.u64NextPTS = pstOutputTask->pastOutputPortBufInfo[i]->u64Pts;
            break;
        }
    }
    MI_VPE_DBG_PRINTK(pstSclRealPassRes->stPassDebugInfo.u32Dbglev & MI_VPE_PASS_DBG_PTS, 2801, "chn %d MHalVpeIspNextFramePTS %llu \n", pstInputTask->u32ChnId,
                      stFrameInfo.u64NextPTS);
    MHalVpeIspNextFramePTS(pstChnRes->pIspCtx, pstMHALCMDQ, &stFrameInfo);
    if (bSclUsed)
    {
        MI_U64 u64SclProcessBegTime = 0, u64SclProcessEndTime = 0;

        MI_VPE_GET_TIME_US(u64SclProcessBegTime);
        _MI_VPE_Scl_Process(pstInputTask, pstOutputTask, pstChnRes, MI_VPE_SCL_REAL_PASSID);
        MI_VPE_GET_TIME_US(u64SclProcessEndTime);
        u64SclProcessCostTime = MI_VPE_TIME_DIFF(u64SclProcessEndTime, u64SclProcessBegTime);
    }
    {
        MHalVpeIspProcessConfig_t stIspProcessCfg;

        memset(&stIspProcessCfg, 0, sizeof(MHalVpeIspProcessConfig_t));
        if (pstDevRes->bFBCMode == TRUE)
        {
            stIspProcessCfg.stVidInfo.u32Stride[0] = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u32Stride[0];
            stIspProcessCfg.stVidInfo.u32Stride[1] = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u32Stride[1];
            stIspProcessCfg.stVidInfo.u32Stride[2] = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u32Stride[2];
        }
        else
        {
            MI_U32 u32stride = 0;

            _MI_VPE_CalcStride((MI_SYS_DataPrecision_e)pstChnRes->stRealIspInputCfg.eDataPrecision, pstChnRes->stRealIspInputCfg.u32Width, &u32stride);
            stIspProcessCfg.stVidInfo.u32Stride[0] = u32stride;
            stIspProcessCfg.stVidInfo.u32Stride[1] = u32stride;
            stIspProcessCfg.stVidInfo.u32Stride[2] = u32stride;
        }
        stIspProcessCfg.stVidInfo.u64PhyAddr[0] = pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[0];
        stIspProcessCfg.stVidInfo.u64PhyAddr[1] = pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[1];
        stIspProcessCfg.stVidInfo.u64PhyAddr[2] = pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[2];
        stIspProcessCfg.stVidInfo.u64MetaInfo = MI_SYS_CLEAR_SIDEBAND_MSG_ACK(pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg);
        if (pstOutputTask->pastOutputPortBufInfo[3] && pstChnRes->u32VirtualPortNum == 0)
        {
            MI_VPE_PortDebugInfo_t *pstIspPortDebugInfo = &pstSclRealPassRes->stPortDebugInfo[3];

            stIspProcessCfg.stExtDmaCfg.bDmaPortEn = TRUE;
            stIspProcessCfg.stExtDmaCfg.enFormat = (MHalPixelFormat_e)pstSclRealPassRes->stIspPortRes.ePixelFormat;
            if (pstChnRes->stRealHWCrop.u16Width && pstChnRes->stRealHWCrop.u16Height)
            {
                stIspProcessCfg.stExtDmaCfg.stCropInfo.bCropEn = TRUE;
                stIspProcessCfg.stExtDmaCfg.stCropInfo.stCropWin.u16X = pstChnRes->stRealHWCrop.u16X;
                stIspProcessCfg.stExtDmaCfg.stCropInfo.stCropWin.u16Y = pstChnRes->stRealHWCrop.u16Y;
                stIspProcessCfg.stExtDmaCfg.stCropInfo.stCropWin.u16Width = pstChnRes->stRealHWCrop.u16Width;
                stIspProcessCfg.stExtDmaCfg.stCropInfo.stCropWin.u16Height = pstChnRes->stRealHWCrop.u16Height;
            }
            else
            {
                stIspProcessCfg.stExtDmaCfg.stCropInfo.bCropEn = FALSE;
            }
            stIspProcessCfg.stExtDmaCfg.u32Stride[0] = pstOutputTask->pastOutputPortBufInfo[3]->stFrameData.u32Stride[0];
            stIspProcessCfg.stExtDmaCfg.u32Stride[1] = pstOutputTask->pastOutputPortBufInfo[3]->stFrameData.u32Stride[1];
            stIspProcessCfg.stExtDmaCfg.u32Stride[2] = pstOutputTask->pastOutputPortBufInfo[3]->stFrameData.u32Stride[2];
            stIspProcessCfg.stExtDmaCfg.u64PhyAddr[0] = pstOutputTask->pastOutputPortBufInfo[3]->stFrameData.phyAddr[0];
            stIspProcessCfg.stExtDmaCfg.u64PhyAddr[1] = pstOutputTask->pastOutputPortBufInfo[3]->stFrameData.phyAddr[1];
            stIspProcessCfg.stExtDmaCfg.u64PhyAddr[2] = pstOutputTask->pastOutputPortBufInfo[3]->stFrameData.phyAddr[2];
            stIspProcessCfg.stExtDmaCfg.u64MetaInfo = MI_SYS_CLEAR_SIDEBAND_MSG_ACK(pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg);
            MI_VPE_DBG_PRINTK(pstSclRealPassRes->stPassDebugInfo.u32Dbglev & MI_VPE_PASS_DBG_BUFFER, 2880,
                              "chn %d isp output port: bcropen %d, crop(%d,%d,%d,%d), bporten %d, pixel %d, phy(0x%llx, 0x%llx), stride(%d,%d), metainfo 0x%llx \n",
                              pstOutputTask->u32ChnId, stIspProcessCfg.stExtDmaCfg.stCropInfo.bCropEn, stIspProcessCfg.stExtDmaCfg.stCropInfo.stCropWin.u16X,
                              stIspProcessCfg.stExtDmaCfg.stCropInfo.stCropWin.u16Y, stIspProcessCfg.stExtDmaCfg.stCropInfo.stCropWin.u16Width,
                              stIspProcessCfg.stExtDmaCfg.stCropInfo.stCropWin.u16Height, stIspProcessCfg.stExtDmaCfg.bDmaPortEn,
                              stIspProcessCfg.stExtDmaCfg.enFormat, stIspProcessCfg.stExtDmaCfg.u64PhyAddr[0], stIspProcessCfg.stExtDmaCfg.u64PhyAddr[1],
                              stIspProcessCfg.stExtDmaCfg.u32Stride[0], stIspProcessCfg.stExtDmaCfg.u32Stride[1], stIspProcessCfg.stExtDmaCfg.u64MetaInfo);
            pstIspPortDebugInfo->u32OutbufStride = stIspProcessCfg.stExtDmaCfg.u32Stride[0];
            CamOsAtomicIncReturn(&pstIspPortDebugInfo->stAtomTask);
            _MI_VPE_ProtectOutBuffer(pstOutputTask->pastOutputPortBufInfo[3], pstIspPortDebugInfo, TRUE);
        }
        else
        {
            stIspProcessCfg.stExtDmaCfg.bDmaPortEn = FALSE;
        }
        if (pstOutputTask->pastOutputPortBufInfo[4])
        {
            MI_VPE_PortDebugInfo_t *pstIRPortDebugInfo = &pstSclRealPassRes->stPortDebugInfo[4];

            if (pstChnRes->stPortRes[0].bEnable == FALSE && pstChnRes->stPortRes[1].bEnable == FALSE && pstChnRes->stPortRes[2].bEnable == FALSE
                && pstChnRes->stPortRes[3].bEnable == FALSE)
                DBG_ERR(2898, "can not only enable port 4 (IR port) \n");
            stIspProcessCfg.stIrDmaCfg.bDmaPortEn = TRUE;
            stIspProcessCfg.stIrDmaCfg.u32Stride[0] = pstOutputTask->pastOutputPortBufInfo[4]->stFrameData.u32Stride[0];
            stIspProcessCfg.stIrDmaCfg.u32Stride[1] = pstOutputTask->pastOutputPortBufInfo[4]->stFrameData.u32Stride[1];
            stIspProcessCfg.stIrDmaCfg.u32Stride[2] = pstOutputTask->pastOutputPortBufInfo[4]->stFrameData.u32Stride[2];
            stIspProcessCfg.stIrDmaCfg.u64PhyAddr[0] = pstOutputTask->pastOutputPortBufInfo[4]->stFrameData.phyAddr[0];
            stIspProcessCfg.stIrDmaCfg.u64PhyAddr[1] = pstOutputTask->pastOutputPortBufInfo[4]->stFrameData.phyAddr[1];
            stIspProcessCfg.stIrDmaCfg.u64PhyAddr[2] = pstOutputTask->pastOutputPortBufInfo[4]->stFrameData.phyAddr[2];
            pstIRPortDebugInfo->u32OutbufStride = stIspProcessCfg.stIrDmaCfg.u32Stride[0];
            CamOsAtomicIncReturn(&pstIRPortDebugInfo->stAtomTask);
            _MI_VPE_ProtectOutBuffer(pstOutputTask->pastOutputPortBufInfo[4], pstIRPortDebugInfo, TRUE);
        }
        else
        {
            stIspProcessCfg.stIrDmaCfg.bDmaPortEn = FALSE;
        }
        if (!(pstChnRes->stChnnAttr.eRunningMode & E_MI_VPE_RUN_REALTIME_TOP_MODE))
            MI_VPE_DBG_PRINTK(pstSclRealPassRes->stPassDebugInfo.u32Dbglev & MI_VPE_PASS_DBG_BUFFER, 2923,
                              "chn %d isp input buffer:  u64PhyAddr: %llu_%llu_%llu, u32Stride: %u_%u_%u, u64MetaInfo: %llu\n", pstInputTask->u32ChnId,
                              stIspProcessCfg.stVidInfo.u64PhyAddr[0], stIspProcessCfg.stVidInfo.u64PhyAddr[1], stIspProcessCfg.stVidInfo.u64PhyAddr[2],
                              stIspProcessCfg.stVidInfo.u32Stride[0], stIspProcessCfg.stVidInfo.u32Stride[1], stIspProcessCfg.stVidInfo.u32Stride[2],
                              stIspProcessCfg.stVidInfo.u64MetaInfo);
        {
            MI_U64 u64IspProcessBegTime = 0, u64IspProcessEndTime = 0;

            MI_VPE_GET_TIME_US(u64IspProcessBegTime);
            MI_VPE_EXEC_FUNC(2931, MHalVpeIspProcess(pstChnRes->pIspCtx, pstMHALCMDQ, &stIspProcessCfg));
            MI_VPE_GET_TIME_US(u64IspProcessEndTime);
            u64IspProcessCostTime = MI_VPE_TIME_DIFF(u64IspProcessEndTime, u64IspProcessBegTime);
            pstSclRealPassRes->u64IspProcessMaxTime = max(pstSclRealPassRes->u64IspProcessMaxTime, u64IspProcessCostTime);
        }
    }
    MHal_VIF_GetInputMask(pstChnRes->u32VifChn, &bVifMask);
    if (bVifMask == TRUE)
        pstChnRes->bNeedVifUnMask = TRUE;
    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_FLOW, 2948, "flow \n");
    pstDevRes->u32PointLine = 0xb85;
    eTaskStatus = E_MI_SYS_TASK_RUNING;

EXIT:
    MI_VPE_GET_TIME_US(pstSclRealPassRes->stPassDebugInfo.stEnqueFuncDbg.u64DoneTime);
    MI_VPE_DBG_PRINTK(pstSclRealPassRes->stPassDebugInfo.u32Dbglev & MI_VPE_PASS_DBG_FUNC_TIME, 2956,
                      "enque/sclprocess/ispprocess CostTime (%llu, %llu, %llu), Prepare->Enque time %llu \n",
                      MI_VPE_TIME_DIFF(pstSclRealPassRes->stPassDebugInfo.stEnqueFuncDbg.u64DoneTime, pstSclRealPassRes->stPassDebugInfo.stEnqueFuncDbg.u64EnterTime),
                      u64SclProcessCostTime, u64IspProcessCostTime,
                      MI_VPE_TIME_DIFF(pstSclRealPassRes->stPassDebugInfo.stEnqueFuncDbg.u64EnterTime, pstSclRealPassRes->stPassDebugInfo.stPrePareFuncDbg.u64DoneTime));
    if (eTaskStatus == E_MI_SYS_TASK_DROP)
        pstSclRealPassRes->stPassDebugInfo.u64DropTaskCnt++;
    MI_VPE_CHN_UP_READ(2966, pstChnRes);

    return eTaskStatus;
}

static MI_S32 _MI_SclReal_BarrierInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_U32 u32ChannelId, void *pUsrData)
{
    MI_VPE_ChnRes_t *pstChnRes = NULL;
    MHalVpeWaitDoneType_e eDoneType = E_MHAL_VPE_WAITDONE_DMAANDMDWIN;
    MI_VPE_SclRes_t *pstSclRes = NULL;
    MI_VPE_SclRealPassRes_t *pstSclRealPassRes = NULL;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    MI_VPE_CHECK_CHNID(2980, u32ChannelId);
    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_FLOW, 3834, "flow \n");
    pstDevRes->u32PointLine = 0xbaa;
    pstChnRes = &pstDevRes->astChnRes[u32ChannelId];
    pstSclRealPassRes = &pstChnRes->stSclRealPassRes;
    pstSclRealPassRes->stPassDebugInfo.stBarierFuncDbg.u64Cnt++;
    MI_VPE_GET_TIME_US(pstSclRealPassRes->stPassDebugInfo.stBarierFuncDbg.u64EnterTime);
    pstSclRes = &pstSclRealPassRes->stSclRes;
    CamOsAtomicIncReturn(&pstSclRealPassRes->stPassDebugInfo.stAtomTask);
    MI_VPE_CHN_DOWN_READ(2992, pstChnRes);
    if (pstChnRes->bNeedVifUnMask == TRUE)
    {
        if (pstMHALCMDQ)
            pstMHALCMDQ->MHAL_CMDQ_KickOffCmdq(pstMHALCMDQ);
        DBG_KMSG(2999, "MHal_VIF_InputMask:vifchn %d, unmask, hdr type %d\n", pstChnRes->u32VifChn, pstChnRes->stChnnPara.eHDRType);
        MHal_VIF_InputMask(pstChnRes->u32VifChn, FALSE);
        pstChnRes->bNeedVifUnMask = FALSE;
    }
    if (pstSclRes->bUseMDWIN == TRUE || pstSclRes->bUseDMA == TRUE)
    {
        eDoneType = (pstSclRes->bUseMDWIN == TRUE && pstSclRes->bUseDMA == TRUE) ? E_MHAL_VPE_WAITDONE_DMAANDMDWIN :
                    pstSclRes->bUseDMA == TRUE ? E_MHAL_VPE_WAITDONE_DMAONLY :
                    pstSclRes->bUseMDWIN == TRUE ? E_MHAL_VPE_WAITDONE_MDWINONLY : E_MHAL_VPE_WAITDONE_ERR;
        MI_VPE_EXEC_FUNC(3012, MHalVpeSclSetWaitDone(pstSclRes->pSclCtx, pstMHALCMDQ, eDoneType));
    }
    else if (pstMHALCMDQ == NULL)
    {
        if (CamOsTcondTimedWait(&pstDevRes->stIspWaitDone, 2000) != CAM_OS_OK)
        {
            DBG_ERR(3020, "wait Isp Done timeout\n");
        }
    }
    pstDevRes->u32PointLine = 0xbd2;
    MI_VPE_GET_TIME_US(pstSclRealPassRes->stPassDebugInfo.stBarierFuncDbg.u64DoneTime);
    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_FLOW, 3867, "flow \n");
    MI_VPE_DBG_PRINTK(pstSclRealPassRes->stPassDebugInfo.u32Dbglev & MI_VPE_PASS_DBG_FUNC_TIME, 3869,
                      "Barrier CostTime %llu, Enque->Barrier time %llu \n",
                      MI_VPE_TIME_DIFF(pstSclRealPassRes->stPassDebugInfo.stBarierFuncDbg.u64DoneTime,
                                       pstSclRealPassRes->stPassDebugInfo.stBarierFuncDbg.u64EnterTime),
                      MI_VPE_TIME_DIFF(pstSclRealPassRes->stPassDebugInfo.stBarierFuncDbg.u64EnterTime,
                                       pstSclRealPassRes->stPassDebugInfo.stEnqueFuncDbg.u64DoneTime));
    MI_VPE_CHN_UP_READ(3035, pstChnRes);

    return MI_SUCCESS;
}

static mi_sys_TaskStatus_e _MI_SclReal_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                            MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnRes = NULL;
    MI_VPE_PassDebugInfo_t *pstPassDebugInfo = NULL;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;
    mi_vpe_TaskDebugInfo_t *pstTaskInfo = NULL;

    MI_SYS_BUG_ON(3049, !pstInputTask);
    MI_SYS_BUG_ON(3050, !pstInputTask->pInputTaskDrvPrivData);
    MI_VPE_CHECK_CHNID(3051, pstInputTask->u32ChnId);
    pstDevRes->u32PointLine = 0xbec;
    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_FLOW, 3053, "flow \n");
    pstChnRes = &pstDevRes->astChnRes[pstInputTask->u32ChnId];
    pstTaskInfo = (mi_vpe_TaskDebugInfo_t *)pstInputTask->pInputTaskDrvPrivData;
    pstPassDebugInfo = &pstChnRes->stSclRealPassRes.stPassDebugInfo;
    pstPassDebugInfo->stCheckInCnt.u64Cnt++;
    MI_VPE_CHN_DOWN_READ(3059, pstChnRes);
    if (pstChnRes->bCreated == FALSE)
    {
        MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 3063, "chn %d, bcreat %d \n", pstInputTask->u32ChnId, pstChnRes->bCreated);
        eStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }
    if (pstMHALCMDQ)
    {
        MI_U16 u16ReadFence = _MI_VPE_ReadFence(pstMHALCMDQ);

        eStatus = _MI_VPE_CheckFenceDone(u16ReadFence, pstInputTask->u16TaskFence) == TRUE ? E_MI_SYS_TASK_DONE : E_MI_SYS_TASK_RUNING;
    }
    else
    {
        MI_U32 u32IsrNum = pstTaskInfo->u32TaskIsrCnt;
        MI_BOOL bSclPortUsed = pstTaskInfo->bSclUsed;

        if (jiffies - pstPassDebugInfo->last_jiffies > SSTAR_CONFIG_HZ)
            DBG_WRN(3084, "vpe SclReal NO ISR for more than 1 seconds!!!\n");
        if (bSclPortUsed == TRUE)
        {
            MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_TASK, 3090, "u32IsrNum %d, main scl isrcnt %d \n", u32IsrNum,
                              pstDevRes->stMainSclIsr.u32FrameDoneCnt);
            eStatus = pstDevRes->stMainSclIsr.u32FrameDoneCnt != u32IsrNum ? E_MI_SYS_TASK_DONE : E_MI_SYS_TASK_RUNING;
        }
        else
        {
            MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_TASK, 3102, "u32IsrNum %d, isp isrcnt %d \n", u32IsrNum,
                              pstDevRes->stIspIsr.u32FrameDoneCnt);
            eStatus = pstDevRes->stIspIsr.u32FrameDoneCnt != u32IsrNum ? E_MI_SYS_TASK_DONE : E_MI_SYS_TASK_RUNING;
        }
    }
    if (u32MillsecAfterTaskEnqueued > 2000
        || (pstPassDebugInfo->u64LastTaskDoneTime != 0 && jiffies - (MI_U32)pstPassDebugInfo->u64LastTaskDoneTime > 3 * SSTAR_CONFIG_HZ))
    {
        DBG_WRN(3117, "vpe SclReal mode NO frame done  more than 3 seconds!!!, drop task\n");
        eStatus = E_MI_SYS_TASK_DROP;
    }

EXIT:
    MI_VPE_CHN_UP_READ(3122, pstChnRes);

    return eStatus;
}

static mi_sys_TaskStatus_e _MI_SclReal_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnRes = NULL;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_DONE;

    MI_SYS_BUG_ON(3132, !pstInputTask);
    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_FLOW, 3133, "flow \n");
    pstChnRes = &pstDevRes->astChnRes[pstInputTask->u32ChnId];
    MI_VPE_CHN_DOWN_READ(3138, pstChnRes);
    if (pstChnRes->bCreated == FALSE)
    {
        MI_VPE_DBG_PRINTK(pstChnRes->stSclRealPassRes.stPassDebugInfo.u32Dbglev & MI_VPE_PASS_DBG_LOOP, 3143, "chn %d, bcreat %d \n", pstInputTask->u32ChnId, pstChnRes->bCreated);
        eStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }
    if ((pstChnRes->stChnnAttr.eRunningMode & (E_MI_VPE_RUN_CAM_TOP_MODE | E_MI_VPE_RUN_DVR_MODE)) && pstChnRes->stSclRealPassRes.stPassDebugInfo.u16DumpTaskFileNum > 0)
        _MI_VPE_WriteInTaskFile(pstInputTask, MI_VPE_SCL_REAL_PASSID);
    CamOsMemCacheFree(&pstDevRes->stTaskInfoMemCach, pstInputTask->pInputTaskDrvPrivData);
    pstDevRes->u32PointLine = 0xc54;

EXIT:
    MI_VPE_CHN_UP_READ(3160, pstChnRes);

    return eStatus;
}

static MI_BOOL _MI_SclReal_NeedDropTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnRes = &pstDevRes->astChnRes[pstOutputTask->u32ChnId];
    MI_BOOL bNeedDrop = FALSE;
    MI_U8 i = 0;

    if (pstMHALCMDQ)
    {
        MI_U16 u16TaskFence = pstOutputTask->u16TaskFence;

        for (i = 0; i < MI_VPE_DROP_FENCE_NUM; i++)
        {
            if (pstDevRes->stSclRealDropFence[i].bStatus == TRUE)
            {
                if (u16TaskFence == pstDevRes->stSclRealDropFence[i].u16DropFence || u16TaskFence == pstDevRes->stSclRealDropFence[i].u16DropFence + 1)
                {
                    bNeedDrop = TRUE;
                    pstDevRes->stSclRealDropFence[i].bStatus = FALSE;
                }
                else if (u16TaskFence > pstDevRes->stSclRealDropFence[i].u16DropFence)
                {
                    DBG_WRN(3188, "Scl DROP Fence %d missed, maybe picture is bad \n", pstDevRes->stSclRealDropFence[i].u16DropFence);
                    pstDevRes->stSclRealDropFence[i].bStatus = FALSE;
                    pstDevRes->stSclRealDropFence[i].u16DropFence = 0;
                }
            }
        }
    }
    else
    {
        bNeedDrop = ((pstDevRes->eSCLRealIrqStatus & E_MHAL_SCL_IRQ_FRAMEDROP)
                     || pstDevRes->eSCLRealIrqStatus == (E_MHAL_SCL_IRQ_VSYNC | E_MHAL_SCL_IRQ_FRAMEDONE)) ? TRUE : FALSE;
    }

    if (pstMHALCMDQ)
    {
        MI_U16 u16TaskFence = pstOutputTask->u16TaskFence;

        for (i = 0; i < MI_VPE_DROP_FENCE_NUM; i++)
        {
            if (pstDevRes->stIspDropFence[i].bStatus == TRUE)
            {
                if (u16TaskFence == pstDevRes->stIspDropFence[i].u16DropFence || u16TaskFence == pstDevRes->stIspDropFence[i].u16DropFence + 1)
                {
                    bNeedDrop = TRUE;
                    pstDevRes->stIspDropFence[i].bStatus = FALSE;
                }
                else if (u16TaskFence > pstDevRes->stIspDropFence[i].u16DropFence)
                {
                    DBG_WRN(3221, "ISP DROP Fence %d missed, maybe picture is bad \n", pstDevRes->stIspDropFence[i].u16DropFence);
                    pstDevRes->stIspDropFence[i].bStatus = FALSE;
                    pstDevRes->stIspDropFence[i].u16DropFence = 0;
                }
            }
        }
    }
    else
    {
        if (pstDevRes->eIspIrqStatus & E_MHAL_ISP_IRQ_FRAMEDROP)
        {
            bNeedDrop = TRUE;
        }
    }

    if (pstChnRes->u32CurVsyncNum < pstChnRes->u32EndVsyncNum)
    {
        pstChnRes->u32CurVsyncNum = pstDevRes->stIspIsr.u32VsyncCnt;
        bNeedDrop = TRUE;
    }

    return bNeedDrop;
}

static mi_sys_TaskStatus_e _MI_SclReal_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                             MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnRes = NULL;
    MI_VPE_PassDebugInfo_t *pstPassDebugInfo = NULL;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;
    mi_vpe_TaskDebugInfo_t *pstTaskInfo = NULL;

    MI_SYS_BUG_ON(3257, !pstOutputTask);
    MI_VPE_CHECK_CHNID(3258, pstOutputTask->u32ChnId);
    pstDevRes->u32PointLine = 0xcbb;
    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_FLOW, 3260, "flow \n");
    pstTaskInfo = (mi_vpe_TaskDebugInfo_t *)pstOutputTask->pOutputTaskDrvPrivData;
    pstChnRes = &pstDevRes->astChnRes[pstOutputTask->u32ChnId];
    pstPassDebugInfo = &pstChnRes->stSclRealPassRes.stPassDebugInfo;
    pstPassDebugInfo->stCheckOutCnt.u64Cnt++;
    MI_VPE_CHN_DOWN_READ(3266, pstChnRes);
    if (pstChnRes->bCreated == FALSE)
    {
        MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 3270, "chn %d, bcreated %d \n", pstOutputTask->u32ChnId, pstChnRes->bCreated);
        eStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }
    if (pstMHALCMDQ)
    {
        MI_U16 u16ReadFence = _MI_VPE_ReadFence(pstMHALCMDQ);

        if (_MI_VPE_CheckFenceDone(u16ReadFence, pstOutputTask->u16TaskFence) == TRUE)
        {
            if (_MI_SclReal_NeedDropTask(pstMHALCMDQ, pstOutputTask) == TRUE)
            {
                DBG_KMSG(3284, "isp irq status %d,scl irq status %d,Vsync(Cur/End)(%d, %d) drop framefence %d \n", pstDevRes->eIspIrqStatus,
                         pstDevRes->eSCLRealIrqStatus, pstChnRes->u32CurVsyncNum, pstChnRes->u32EndVsyncNum, pstOutputTask->u16TaskFence);
                eStatus = E_MI_SYS_TASK_DROP;
            }
            else
            {
                if (pstPassDebugInfo->u16DumpTaskFileNum > 0)
                    _MI_VPE_WriteOutTaskFile(pstOutputTask, MI_VPE_SCL_REAL_PASSID);
                eStatus = E_MI_SYS_TASK_DONE;
            }
        }
        else
        {
            eStatus = E_MI_SYS_TASK_RUNING;
        }
        MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_TASK, 3303, "readfence %d, taskfence %d, isp irqcnt %d, mainscl irqcnt %d \n",
                          u16ReadFence, pstOutputTask->u16TaskFence, pstDevRes->stIspIsr.u32FrameDoneCnt, pstDevRes->stMainSclIsr.u32FrameDoneCnt);
    }
    else
    {
        MI_BOOL bSclPortUsed = (pstOutputTask->pastOutputPortBufInfo[0] || pstOutputTask->pastOutputPortBufInfo[1] || pstOutputTask->pastOutputPortBufInfo[2]) ? TRUE : FALSE;
        MI_U32 u32IsrNum = pstTaskInfo->u32TaskIsrCnt;

        if (jiffies - pstPassDebugInfo->last_jiffies > SSTAR_CONFIG_HZ)
            DBG_WRN(3319, "vpe SclReal mode NO ISR for more than 1 seconds!!!\n");
        if (bSclPortUsed)
        {
            MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_TASK, 3325, "ISR num %d, main scl isrcnt %d \n", u32IsrNum,
                              pstDevRes->stMainSclIsr.u32FrameDoneCnt);
            eStatus = pstDevRes->stMainSclIsr.u32FrameDoneCnt != u32IsrNum ? E_MI_SYS_TASK_DONE : E_MI_SYS_TASK_RUNING;
        }
        else
        {
            MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_TASK, 3337, "ISR num %d, isp isrcnt %d \n", u32IsrNum,
                              pstDevRes->stIspIsr.u32FrameDoneCnt);
            eStatus = pstDevRes->stIspIsr.u32FrameDoneCnt != u32IsrNum ? E_MI_SYS_TASK_DONE : E_MI_SYS_TASK_RUNING;
        }
    }
    if (eStatus == E_MI_SYS_TASK_DONE)
        pstPassDebugInfo->u64LastTaskDoneTime = jiffies;
    if (eStatus == E_MI_SYS_TASK_RUNING)
    {
        if (pstPassDebugInfo->u64LastTaskDoneTime != 0 && jiffies - (MI_U32)pstPassDebugInfo->u64LastTaskDoneTime > 3 * SSTAR_CONFIG_HZ)
        {
            pstPassDebugInfo->u64LastTaskDoneTime = jiffies;
            DBG_WRN(3361, "vpe SclReal mode NO frame done  more than 3 seconds!!!, drop task\n");
        }
    }

EXIT:
    if (eStatus == E_MI_SYS_TASK_DROP)
        pstPassDebugInfo->u64DropTaskCnt++;
    MI_VPE_CHN_UP_READ(3372, pstChnRes);

    return eStatus;
}

static mi_sys_TaskStatus_e _MI_SclReal_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                         void *pUsrData)
{
    MI_VPE_ChnRes_t *pstChnRes = NULL;
    MI_VPE_SclRealPassRes_t *pstSclRealPassRes = NULL;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_U8 u8PortId = 0;
    MI_BOOL bHavePrintf = FALSE;
    MHalVpeIspCap_t stIspCapInfo;
    MI_U32 u32IspAfInfoSize = 0;
    MI_VPE_PassDebugInfo_t *pstPassDebugInfo = NULL;
    mi_sys_TaskStatus_e eTaskStatus = E_MI_SYS_TASK_DONE;

    memset(&stIspCapInfo, 0, sizeof(stIspCapInfo));
    MI_SYS_BUG_ON(3389, !pstOutputTask);
    MI_VPE_CHECK_CHNID(3390, pstOutputTask->u32ChnId);
    pstDevRes->u32PointLine = 0xd3f;
    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_FLOW, 3392, "flow \n");
    pstChnRes = &pstDevRes->astChnRes[pstOutputTask->u32ChnId];
    pstSclRealPassRes = &pstChnRes->stSclRealPassRes;
    pstPassDebugInfo = &pstSclRealPassRes->stPassDebugInfo;
    CamOsMemCacheFree(&pstDevRes->stTaskInfoMemCach, pstOutputTask->pOutputTaskDrvPrivData);
    MI_VPE_CHN_DOWN_READ(3399, pstChnRes);
    if (pstChnRes->bCreated == FALSE)
    {
        MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 3402, "chn %d, bcreated %d \n", pstOutputTask->u32ChnId,
                          pstChnRes->bCreated);
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }
    if (CamOsAtomicRead(&pstPassDebugInfo->stAtomTask) == 0)
    {
        DBG_ERR(3409, "%s atom==0, no enque, drop task\n", __func__);
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }
    if (pstChnRes->stChnnAttr.eRunningMode & (E_MI_VPE_RUN_REALTIME_BOTTOM_MODE | E_MI_VPE_RUN_CAM_BOTTOM_MODE | E_MI_VPE_RUN_DVR_MODE))
    {
        MI_RGN_ChnPort_t stRgnChnPort;

        for (u8PortId = 0; u8PortId < MI_VPE_MAX_SCL_NUM; u8PortId++)
        {
            if (pstChnRes->stPortRes[u8PortId].u8PassId == MI_VPE_SCL_REAL_PASSID && pstOutputTask->pastOutputPortBufInfo[u8PortId])
            {
                stRgnChnPort.eModId = E_MI_RGN_MODID_VPE;
                stRgnChnPort.s32ChnId = pstOutputTask->u32ChnId;
                stRgnChnPort.s32DevId = 0;
                stRgnChnPort.s32OutputPortId = u8PortId;
                if (mi_rgn_NotifyFrameDone(&stRgnChnPort) != MI_SUCCESS)
                    DBG_ERR(3431, " mi_rgn_NotifyFenceDone failed.\n");
            }
        }
    }
    pstPassDebugInfo->stDequeFuncDbg.u64Cnt++;
    MI_VPE_GET_TIME_US(pstPassDebugInfo->stDequeFuncDbg.u64EnterTime);
    MHalVpeIspGetCaps(pstChnRes->pIspCtx, &stIspCapInfo);
    u32IspAfInfoSize = stIspCapInfo.u32MetadataBufferSize + sizeof(MHalMetadataBufferInfo_t) - 1;
    if (pstChnRes->u32IspAFInfoSize != u32IspAfInfoSize)
    {
        if (pstChnRes->pstIspAfInfo)
            CamOsMemRelease(pstChnRes->pstIspAfInfo);
        pstChnRes->u32IspAFInfoSize = u32IspAfInfoSize;
        pstChnRes->pstIspAfInfo = CamOsMemAlloc(u32IspAfInfoSize);
        DBG_INFO(3453, "AF info size %d, meta size %d \n", stIspCapInfo.u32MetadataBufferSize, u32IspAfInfoSize);
    }
    _MI_VPE_DebugGetBufCnt(pstOutputTask, MI_VPE_SCL_REAL_PASSID);
    if (pstChnRes->stChnnAttr.eRunningMode & (E_MI_VPE_RUN_REALTIME_TOP_MODE | E_MI_VPE_RUN_CAM_TOP_MODE))
    {
        MI_BOOL bRet = MHalVpeIspAssignMetadataBuffer(pstChnRes->pIspCtx, pstChnRes->pstIspAfInfo);

        if (bRet == TRUE)
            _MI_VPE_CalcAfInfo(pstChnRes, pstChnRes->pstIspAfInfo);
    }
    else
    {
        pstChnRes->u32Gardient = 0;
        pstChnRes->u32LastGardient = 0;
    }
    CamOsAtomicDecReturn(&pstPassDebugInfo->stAtomTask);
    if (CamOsAtomicRead(&pstPassDebugInfo->stAtomTask) == 0)
        pstPassDebugInfo->u32Atom0Cnt++;
    for (u8PortId = 0; u8PortId < MI_VPE_MAX_PASS_PORT_NUM; u8PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId])
        {
            if (u8PortId < MI_VPE_MAX_SCL_NUM)
            {
                _MI_VPE_GetSclQpHistogram(pstChnRes, u8PortId, &pstSclRealPassRes->stSclRes);
                pstChnRes->u32LastQpHistogram[3] = pstChnRes->u32QpHistogram[3];
                pstChnRes->u32LastQpHistogram[4] = pstChnRes->u32QpHistogram[4];
                pstChnRes->u32QpHistogram[3] = 256 * 1024;
                pstChnRes->u32QpHistogram[4] = 256 * 1024;
            }
            if (pstDevRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6)
            {
                pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFrameData.stFrameIspInfo.eType = E_MI_SYS_FRAME_ISP_INFO_TYPE_GLOBAL_GRADIENT;
                pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFrameData.stFrameIspInfo.uIspInfo.u32GlobalGradient = pstChnRes->u32Gardient;
            }
            else
            {
                pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFrameData.stFrameIspInfo.eType = E_MI_SYS_FRAME_ISP_INFO_TYPE_GLOBAL_GRADIENT;
                pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFrameData.stFrameIspInfo.uIspInfo.u32GlobalGradient =
                    pstChnRes->u32QpHistogram[u8PortId];
            }
            DBG_INFO(3505, "portid %d, GlobalGradient %d \n", u8PortId,
                     pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFrameData.stFrameIspInfo.uIspInfo.u32GlobalGradient);
            if (pstChnRes->stChnnAttr.eRunningMode & E_MI_VPE_RUN_REALTIME_TOP_MODE)
            {
                if (pstSclRealPassRes->stSclRes.bUsed == TRUE)
                    pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64Pts = pstDevRes->u64SclDonePts;
                else
                    pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64Pts = pstDevRes->u64IspDonePts;
            }
            if (bHavePrintf == FALSE)
            {
                MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_PTS, 3519, "ChnID %d,sclreal pass PTS = %llu\n", pstChnRes->VpeCh,
                                  pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64Pts);
                bHavePrintf = TRUE;
            }
            MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_BUFFER, 3523,
                              "scl realpass free port %d, addr[0x%llx, 0x%llx, 0x%llx] \n", u8PortId,
                              pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFrameData.phyAddr[0],
                              pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFrameData.phyAddr[1],
                              pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFrameData.phyAddr[2]);
            _MI_VPE_ProtectOutBuffer(pstOutputTask->pastOutputPortBufInfo[u8PortId], &pstSclRealPassRes->stPortDebugInfo[u8PortId], FALSE);
            if (pstSclRealPassRes->stPortDebugInfo[u8PortId].bPreviewByPanel == TRUE)
            {
                MI_PHY phy0, phy1;
                MI_SYS_FrameData_t *pstFrameData = &pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFrameData;

                mi_sys_MemcpyPa(pstDevRes->phyPreviewBuff, pstFrameData->phyAddr[0], pstFrameData->u32BufSize);
                phy0 = pstDevRes->phyPreviewBuff;
                phy1 = pstDevRes->phyPreviewBuff + pstFrameData->u32Stride[0] * pstFrameData->u16Height;
                _MI_VPE_SetBufferToPanel(phy0, phy1, pstFrameData->u16Width, pstFrameData->u16Height);
            }
        }
    }

EXIT:
    MI_VPE_GET_TIME_US(pstPassDebugInfo->stDequeFuncDbg.u64DoneTime);
    MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_FUNC_TIME, 3546, "deque output CostTime %llu, Barrier->Deque time %llu \n",
                      MI_VPE_TIME_DIFF(pstPassDebugInfo->stDequeFuncDbg.u64DoneTime, pstPassDebugInfo->stDequeFuncDbg.u64EnterTime),
                      MI_VPE_TIME_DIFF(pstPassDebugInfo->stDequeFuncDbg.u64EnterTime, pstPassDebugInfo->stBarierFuncDbg.u64DoneTime));
    MI_VPE_CHN_UP_READ(3551, pstChnRes);

    return eTaskStatus;
}

static MI_S32 _MI_SclReal_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                                       mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps,
                                                       void *pUsrData)
{
    MI_SYS_BUG_ON(3559, pstPortBindCaps == NULL);

    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;

    if (isp_support_realtime && pstChnCurInputPort->u32DevId == 0 && pstChnCurInputPort->u32ChnId == 0 && pstChnCurInputPort->u32PortId == 0
        && pstChnPeerOutputPort->eModId == E_MI_MODULE_ID_VIF && pstChnPeerOutputPort->u32DevId == 0 && pstChnPeerOutputPort->u32ChnId == 0
        && pstChnPeerOutputPort->u32PortId == 0)
    {
        pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_REALTIME | E_MI_SYS_BIND_TYPE_FRAME_BASE;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SclReal_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                                        mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps,
                                                        void *pUsrData)
{
    MI_VPE_ChnRes_t *pstChnRes = NULL;

    MI_SYS_BUG_ON(3580, pstPortBindCaps == NULL);
    pstChnRes = &_stModRes.stDevRes.astChnRes[pstChnCurOutputPort->u32ChnId];

    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    if (scl_support_realJPEIMI && pstChnPeerInputPort->eModId == E_MI_MODULE_ID_VENC)
        pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_REALTIME | E_MI_SYS_BIND_TYPE_FRAME_BASE;
    if (scl_support_HWRING && pstChnPeerInputPort->eModId == E_MI_MODULE_ID_VENC)
        pstPortBindCaps->u32ExtSupportedBindMode |= E_MI_SYS_BIND_TYPE_HW_RING;

    if (pstChnRes->u32VirtualPortNum && pstChnCurOutputPort->u32PortId == pstChnRes->u32VirPort[0]
        && pstChnPeerInputPort->eModId == E_MI_MODULE_ID_DIVP && pstChnPeerInputPort->u32PortId == 0)
    {
        pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_REALTIME;
    }
    DBG_INFO(3613, "@@##%d %d %d %08x.\n", scl_support_realJPEIMI, pstChnPeerInputPort->eModId,
             pstChnPeerInputPort->eModId == E_MI_MODULE_ID_VENC, pstPortBindCaps->u32ExtSupportedBindMode);

    return MI_SUCCESS;
}

static MI_S32 _MI_SclReal_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                          mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    DBG_KMSG(3621, "chn %d, port %d input bind type %d \n", pstChnCurInputPort->u32ChnId, pstChnCurInputPort->u32PortId, pstBindSetting->u32BindMode);
    if (pstChnCurInputPort->u32ChnId < MI_VPE_MAX_CHN_NUM)
    {
        MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[pstChnCurInputPort->u32ChnId];

        if (pstChnRes->stChnnAttr.eRunningMode & (E_MI_VPE_RUN_REALTIME_TOP_MODE | E_MI_VPE_RUN_CAM_TOP_MODE))
        {
            if (pstChnPeerOutputPort->eModId != E_MI_MODULE_ID_VIF)
            {
                DBG_ERR(3630, "VPE chn %d, runmode %d, only bind from vif \n", pstChnCurInputPort->u32ChnId, pstChnRes->stChnnAttr.eRunningMode);
                return MI_ERR_VPE_ILLEGAL_PARAM;
            }
            pstChnRes->u32VifChn = pstChnPeerOutputPort->u32ChnId;
        }
    }
    else
    {
        DBG_ERR(3639, "VPE chn %d, not support \n", pstChnCurInputPort->u32ChnId);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SclReal_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                            mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    DBG_KMSG(3646, "chn %d, port %d unbind \n", pstChnCurInputPort->u32ChnId, pstChnCurInputPort->u32PortId);

    return MI_SUCCESS;
}

static MI_S32 _MI_SclReal_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                           mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_SclPortRes_t *pstSclPortRes = NULL;

    DBG_KMSG(3657, "chn %d, port %d  output bind type %d \n", pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PortId, pstBindSetting->u32BindMode);
    if (pstChnCurOutputPort->u32PortId >= MI_VPE_MAX_SCL_NUM)
        return MI_SUCCESS;
    _MI_VPE_GetSclPortRes(pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PortId, &pstSclPortRes);
    if (pstDevRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6 && pstChnCurOutputPort->u32PortId == 0)
    {
        pstSclPortRes->stPortMode.u16Width = pstSclPortRes->stPortMode.u16Width / 16 * 16;
        pstSclPortRes->stShowPosition.u16Width = pstSclPortRes->stPortMode.u16Width;
        pstSclPortRes->stPortCrop.u16Width = pstSclPortRes->stPortMode.u16Width;
        pstSclPortRes->stPortCrop.u16Height = pstSclPortRes->stPortMode.u16Height;
    }
    if (pstBindSetting->u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME && pstChnPeerInputPort->eModId != E_MI_MODULE_ID_VENC
        && pstChnPeerInputPort->eModId != E_MI_MODULE_ID_DIVP)
    {
        DBG_ERR(3679, "port %d, peer module %d, only  realtime connect to venc/divp \n", pstChnCurOutputPort->u32PortId, pstChnPeerInputPort->eModId);
    }
    if (pstBindSetting->u32BindMode == E_MI_SYS_BIND_TYPE_HW_RING && pstChnPeerInputPort->eModId == E_MI_MODULE_ID_VENC)
        pstSclPortRes->ePortBackEndType = pstChnPeerInputPort->u32DevId == 1 ? E_MI_VPE_PORT_VENC_JPEG : E_MI_VPE_PORT_VENC_ES;

    return MI_SUCCESS;
}

static MI_S32 _MI_SclReal_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                             mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    MI_VPE_SclPortRes_t *pstSclPortRes = NULL;
    MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[pstChnCurOutputPort->u32ChnId];

    DBG_KMSG(3707, "chn %d, port %d unbind \n", pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PortId);
    if (pstChnCurOutputPort->u32PortId >= MI_VPE_MAX_SCL_NUM)
        return MI_SUCCESS;
    pstChnRes->stSclRealPassRes.stPassDebugInfo.u64LastTaskDoneTime = 0;
    _MI_VPE_GetSclPortRes(pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PortId, &pstSclPortRes);
    pstSclPortRes->ePortBackEndType = 0;

    return MI_SUCCESS;
}

MI_U32 _MI_SclReal_OnGetPassInputPortNum(void)
{
    return 1;
}

MI_U32 _MI_SclReal_GetPassOutputPortNum(void)
{
    return 5;
}

MI_U32 _MI_SclReal_OnGetPassInnerBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32ChnId, MI_U32 u32PeerOutputPassId, void *pUsrData)
{
    return 0;
}

MI_U32 _MI_SclReal_OnGetPassInnerBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32ChnId, MI_U32 u32PeerInputPassId, void *pUsrData)
{
    return MI_VPE_SCLREALPASS_ISPPORTID;
}

static mi_sys_TaskPrepareRes_e _MI_VpeLdc_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                                mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    MI_VPE_ChnRes_t *pstvpeChnRest = NULL;
    MI_VPE_LdcPassRes_t *pstVpeLdcPassRest = NULL;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    mi_sys_TaskPrepareRes_e ePrePareStatus = E_MI_SYS_TASK_PREPARE_SUCCESS;

    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_FLOW, 4728, "flow \n");
    MI_SYS_BUG_ON(3752, !pstBufConfig);
    MI_SYS_BUG_ON(3753, !pstInputTask);
    MI_VPE_CHECK_CHNID(3754, pstInputTask->u32ChnId);
    pstvpeChnRest = &pstDevRes->astChnRes[pstInputTask->u32ChnId];
    pstVpeLdcPassRest = &pstvpeChnRest->stLdcPassRes;
    pstVpeLdcPassRest->stPassDebugInfo.stPrePareFuncDbg.u64Cnt++;
    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_FLOW, 4737, "flow \n");
    MI_VPE_GET_TIME_US(pstVpeLdcPassRest->stPassDebugInfo.stPrePareFuncDbg.u64EnterTime);

    if (pstVpeLdcPassRest->stPassDebugInfo.bClearBindQ == TRUE)
    {
        MI_VPE_DBG_PRINTK(pstVpeLdcPassRest->stPassDebugInfo.u32Dbglev & MI_VPE_PASS_DBG_LOOP, 4743, "bClearBindQ %d Drop input\n",
                          pstVpeLdcPassRest->stPassDebugInfo.bClearBindQ);
        ePrePareStatus = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }
    ePrePareStatus = mi_ldc_OnPreProcessInputTask(pstMHALCMDQ, pstInputTask, pstBufConfig, pUsrData);

EXIT:
    MI_VPE_GET_TIME_US(pstVpeLdcPassRest->stPassDebugInfo.stPrePareFuncDbg.u64DoneTime);
    MI_VPE_DBG_PRINTK(pstVpeLdcPassRest->stPassDebugInfo.u32Dbglev & MI_VPE_PASS_DBG_FUNC_TIME, 4755,
                      "PrePare CostTime %llu, isr->Prepare time %llu \n",
                      MI_VPE_TIME_DIFF(pstVpeLdcPassRest->stPassDebugInfo.stPrePareFuncDbg.u64DoneTime,
                                       pstVpeLdcPassRest->stPassDebugInfo.stPrePareFuncDbg.u64EnterTime),
                      MI_VPE_TIME_DIFF(pstVpeLdcPassRest->stPassDebugInfo.stPrePareFuncDbg.u64EnterTime, pstDevRes->u64LdcFrameDoneTime));

    return ePrePareStatus;
}

static mi_sys_TaskStatus_e _MI_VpeLdc_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                       mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_VPE_ChnRes_t *pstvpeChnRest = NULL;
    MI_VPE_LdcPassRes_t *pstVpeLdcPassRest = NULL;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    mi_sys_TaskStatus_e eTaskStatus = E_MI_SYS_TASK_RUNING;

    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_FLOW, 4768, "flow \n");
    MI_SYS_BUG_ON(3793, !pstInputTask);
    MI_VPE_CHECK_CHNID(3794, pstInputTask->u32ChnId);
    pstvpeChnRest = &pstDevRes->astChnRes[pstInputTask->u32ChnId];
    pstVpeLdcPassRest = &pstvpeChnRest->stLdcPassRes;
    if (pstOutputTask == NULL)
    {
        MI_VPE_DBG_PRINTK(pstVpeLdcPassRest->stPassDebugInfo.u32Dbglev & MI_VPE_PASS_DBG_LOOP, 3801, "output task %p \n", pstOutputTask);
        pstVpeLdcPassRest->stPassDebugInfo.u32EnqueOutTaskNullCnt++;
        return E_MI_SYS_TASK_DROP;
    }
    pstVpeLdcPassRest->pstCmdQInf = pstMHALCMDQ;
    pstVpeLdcPassRest->stPassDebugInfo.stEnqueFuncDbg.u64Cnt++;
    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_FLOW, 3808, "flow \n");
    MI_VPE_GET_TIME_US(pstVpeLdcPassRest->stPassDebugInfo.stEnqueFuncDbg.u64EnterTime);
    if (pstOutputTask->pastOutputPortBufInfo[0])
    {
        MI_VPE_DBG_PRINTK(pstVpeLdcPassRest->stPassDebugInfo.u32Dbglev & MI_VPE_PASS_DBG_BUFFER, 3813,
                          "Ldc outbuffer  addr[0x%llx, 0x%llx, 0x%llx] \n", pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.phyAddr[0],
                          pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.phyAddr[1],
                          pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.phyAddr[2]);
        CamOsAtomicIncReturn(&pstVpeLdcPassRest->stPassDebugInfo.stAtomTask);
        CamOsAtomicIncReturn(&pstVpeLdcPassRest->stPortDebugInfo.stAtomTask);
    }
    _MI_VPE_ProtectOutBuffer(pstOutputTask->pastOutputPortBufInfo[0], &pstVpeLdcPassRest->stPortDebugInfo, TRUE);
    if (pstVpeLdcPassRest->stPassDebugInfo.bClearInputBuffer)
    {
        void *pBuffer = mi_sys_Vmap(pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.phyAddr[0],
                                    pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.u32BufSize, FALSE);

        memset(pBuffer, 0, pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.u32BufSize);
        mi_sys_UnVmap(pBuffer);
    }
    eTaskStatus = mi_ldc_EnqueueInputTask(pstMHALCMDQ, pstInputTask, pstOutputTask, pUsrData);
    MI_VPE_GET_TIME_US(pstVpeLdcPassRest->stPassDebugInfo.stEnqueFuncDbg.u64DoneTime);
    MI_VPE_DBG_PRINTK(pstVpeLdcPassRest->stPassDebugInfo.u32Dbglev & MI_VPE_PASS_DBG_FUNC_TIME, 4812,
                      "Enque CostTime %llu, Prepare->Enque time %llu \n",
                      MI_VPE_TIME_DIFF(pstVpeLdcPassRest->stPassDebugInfo.stEnqueFuncDbg.u64DoneTime,
                                       pstVpeLdcPassRest->stPassDebugInfo.stEnqueFuncDbg.u64EnterTime),
                      MI_VPE_TIME_DIFF(pstVpeLdcPassRest->stPassDebugInfo.stEnqueFuncDbg.u64EnterTime,
                                       pstVpeLdcPassRest->stPassDebugInfo.stPrePareFuncDbg.u64DoneTime));

    return eTaskStatus;
}

static MI_S32 _MI_VpeLdc_BarrierInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_U32 u32ChannelId, void *pUsrData)
{
    MI_VPE_ChnRes_t *pstvpeChnRest = NULL;
    MI_VPE_LdcPassRes_t *pstVpeLdcPassRest = NULL;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_S32 s32Ret = MI_SUCCESS;

    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_FLOW, 4824, "flow \n");
    MI_VPE_CHECK_CHNID(3849, u32ChannelId);
    pstvpeChnRest = &pstDevRes->astChnRes[u32ChannelId];
    pstVpeLdcPassRest = &pstvpeChnRest->stLdcPassRes;
    pstVpeLdcPassRest->stPassDebugInfo.stBarierFuncDbg.u64Cnt++;
    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_FLOW, 3853, "flow \n");
    MI_VPE_DBG_PRINTK(pstVpeLdcPassRest->stPassDebugInfo.u32Dbglev & MI_VPE_PASS_DBG_BUFFER, 4831, "[%s]cmdq %p\n", __FUNCTION__, pstMHALCMDQ);
    MI_VPE_GET_TIME_US(pstVpeLdcPassRest->stPassDebugInfo.stBarierFuncDbg.u64EnterTime);
    s32Ret = mi_ldc_BarrierInputTask(pstMHALCMDQ, u32ChannelId, pUsrData);
    MI_VPE_GET_TIME_US(pstVpeLdcPassRest->stPassDebugInfo.stBarierFuncDbg.u64DoneTime);
    MI_VPE_DBG_PRINTK(pstVpeLdcPassRest->stPassDebugInfo.u32Dbglev & MI_VPE_PASS_DBG_FUNC_TIME, 4837,
                      "Barrier CostTime %llu, Enque->Barrier time %llu \n",
                      MI_VPE_TIME_DIFF(pstVpeLdcPassRest->stPassDebugInfo.stBarierFuncDbg.u64DoneTime,
                                       pstVpeLdcPassRest->stPassDebugInfo.stBarierFuncDbg.u64EnterTime),
                      MI_VPE_TIME_DIFF(pstVpeLdcPassRest->stPassDebugInfo.stBarierFuncDbg.u64EnterTime,
                                       pstVpeLdcPassRest->stPassDebugInfo.stEnqueFuncDbg.u64DoneTime));

    return s32Ret;
}

static mi_sys_TaskStatus_e _MI_VpeLdc_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                           MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_VPE_ChnRes_t *pstvpeChnRest = NULL;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_FLOW, 4848, "flow \n");
    MI_SYS_BUG_ON(3874, !pstInputTask);
    MI_VPE_CHECK_CHNID(3875, pstInputTask->u32ChnId);
    pstvpeChnRest = &pstDevRes->astChnRes[pstInputTask->u32ChnId];
    pstvpeChnRest->stLdcPassRes.stPassDebugInfo.stCheckInCnt.u64Cnt++;

    return mi_ldc_CheckInputTaskStatus(pstMHALCMDQ, pstInputTask, u32MillsecAfterTaskEnqueued, pUsrData);
}

static mi_sys_TaskStatus_e _MI_VpeLdc_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                       void *pUsrData)
{
    MI_VPE_ChnRes_t *pstvpeChnRest = NULL;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    MI_SYS_BUG_ON(3887, !pstInputTask);
    MI_VPE_CHECK_CHNID(3888, pstInputTask->u32ChnId);
    pstvpeChnRest = &pstDevRes->astChnRes[pstInputTask->u32ChnId];
    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_FLOW, 4866, "flow \n");
    if (pstvpeChnRest->stLdcPassRes.stPassDebugInfo.u16DumpTaskFileNum > 0)
    {
        _MI_VPE_WriteInTaskFile(pstInputTask, MI_VPE_LDC_PASSID);
    }

    return mi_ldc_DequeueInputTask(pstMHALCMDQ, pstInputTask, pUsrData);
}

static mi_sys_TaskStatus_e _MI_VpeLdc_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                            MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;
    MI_VPE_ChnRes_t *pstChnRes = NULL;

    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_FLOW, 4883, "flow \n");
    MI_SYS_BUG_ON(3909, !pstOutputTask);
    MI_VPE_CHECK_CHNID(3910, pstOutputTask->u32ChnId);
    pstChnRes = &pstDevRes->astChnRes[pstOutputTask->u32ChnId];
    pstChnRes->stLdcPassRes.stPassDebugInfo.stCheckOutCnt.u64Cnt++;
    eStatus = mi_ldc_CheckOutputTaskStatus(pstMHALCMDQ, pstOutputTask, u32MillsecAfterTaskEnqueued, pUsrData);
    if (eStatus == E_MI_SYS_TASK_DONE)
    {
        pstChnRes->stLdcPassRes.stPassDebugInfo.u64LastTaskDoneTime = jiffies;
    }
    if (pstChnRes->stLdcPassRes.stPassDebugInfo.u64LastTaskDoneTime != 0
        && _mi_vpe_time_diff(pstChnRes->stLdcPassRes.stPassDebugInfo.u64LastTaskDoneTime, jiffies) > 3 * SSTAR_CONFIG_HZ)
    {
        DBG_WRN(3925, "vpe ldc pass NO frame done  more than 3 seconds!!!, drop task\n");
        eStatus = E_MI_SYS_TASK_DROP;
    }

    return eStatus;
}

static mi_sys_TaskStatus_e _MI_VpeLdc_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                        void *pUsrData)
{
    MI_VPE_ChnRes_t *pstvpeChnRest = NULL;
    MI_VPE_LdcPassRes_t *pstVpeLdcPassRest = NULL;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    mi_sys_TaskStatus_e estatus = E_MI_SYS_TASK_DONE;

    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_FLOW, 4915, "flow \n");
    MI_SYS_BUG_ON(3941, !pstOutputTask);
    MI_VPE_CHECK_CHNID(3942, pstOutputTask->u32ChnId);
    pstvpeChnRest = &pstDevRes->astChnRes[pstOutputTask->u32ChnId];
    pstVpeLdcPassRest = &pstvpeChnRest->stLdcPassRes;
    pstVpeLdcPassRest->stPassDebugInfo.stDequeFuncDbg.u64Cnt++;
    MI_VPE_GET_TIME_US(pstVpeLdcPassRest->stPassDebugInfo.stDequeFuncDbg.u64EnterTime);
    CamOsAtomicDecReturn(&pstVpeLdcPassRest->stPassDebugInfo.stAtomTask);
    _MI_VPE_DebugGetBufCnt(pstOutputTask, MI_VPE_LDC_PASSID);
    if (pstVpeLdcPassRest->stPassDebugInfo.u16DumpTaskFileNum > 0)
    {
        _MI_VPE_WriteOutTaskFile(pstOutputTask, MI_VPE_LDC_PASSID);
    }
    if (pstOutputTask->pastOutputPortBufInfo[0])
    {
        MI_VPE_DBG_PRINTK(pstVpeLdcPassRest->stPassDebugInfo.u32Dbglev & MI_VPE_PASS_DBG_BUFFER, 4936,
                          "free Ldc outbuffer  addr[0x%llx, 0x%llx, 0x%llx] \n", pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.phyAddr[0],
                          pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.phyAddr[1],
                          pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.phyAddr[2]);
    }
    if (pstOutputTask->pastOutputPortBufInfo[0] && pstVpeLdcPassRest->stPortDebugInfo.bPreviewByPanel == TRUE)
    {
        MI_PHY phy0, phy1;
        MI_SYS_FrameData_t *pstFrameData = &pstOutputTask->pastOutputPortBufInfo[0]->stFrameData;

        mi_sys_MemcpyPa(pstDevRes->phyPreviewBuff, pstFrameData->phyAddr[0], pstFrameData->u32BufSize);
        phy0 = pstDevRes->phyPreviewBuff;
        phy1 = pstDevRes->phyPreviewBuff + pstFrameData->u32Stride[0] * pstFrameData->u16Height;
        _MI_VPE_SetBufferToPanel(phy0, phy1, pstFrameData->u16Width, pstFrameData->u16Height);
    }
    estatus = mi_ldc_DequeueOutputTask(pstMHALCMDQ, pstOutputTask, pUsrData);
    _MI_VPE_ProtectOutBuffer(pstOutputTask->pastOutputPortBufInfo[0], &pstVpeLdcPassRest->stPortDebugInfo, FALSE);
    MI_VPE_GET_TIME_US(pstVpeLdcPassRest->stPassDebugInfo.stDequeFuncDbg.u64DoneTime);
    MI_VPE_DBG_PRINTK(pstVpeLdcPassRest->stPassDebugInfo.u32Dbglev & MI_VPE_PASS_DBG_FUNC_TIME, 4958,
                      "Deque CostTime %llu, Barrier->Deque time %llu \n",
                      MI_VPE_TIME_DIFF(pstVpeLdcPassRest->stPassDebugInfo.stDequeFuncDbg.u64DoneTime,
                                       pstVpeLdcPassRest->stPassDebugInfo.stDequeFuncDbg.u64EnterTime),
                      MI_VPE_TIME_DIFF(pstVpeLdcPassRest->stPassDebugInfo.stDequeFuncDbg.u64EnterTime,
                                       pstVpeLdcPassRest->stPassDebugInfo.stBarierFuncDbg.u64DoneTime));

    return estatus;
}

MI_BOOL _MI_VpeLdc_NeedIndividualWorkThread(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 *pu32DummySyncRegAddr, void *pUsrData)
{
    return TRUE;
}

mi_sys_PassSkipMode_e _MI_VpeLdc_CheckPassSkipMode(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32ChannelId, void *pUsrData)
{
    MI_VPE_ChnRes_t *pstChnRes = NULL;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_FLOW, 4976, "flow \n");
    pstChnRes = &pstDevRes->astChnRes[u32ChannelId];
    if (pstChnRes->stLdcPassRes.bLdcCreat == FALSE && pstChnRes->stLdcPassRes.eLdcSkipMode == E_MI_SYS_PASS_SKIP_NONE)
    {
        DBG_ERR(4007, "chn %d, bldcCreat %d, skipmode %d \n", u32ChannelId, pstChnRes->stLdcPassRes.bLdcCreat, pstChnRes->stLdcPassRes.eLdcSkipMode);
    }

    return pstChnRes->stLdcPassRes.eLdcSkipMode;
}

MI_S32 _MI_VpeLdc_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                               mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_FLOW, 4991, "flow \n");
    MI_SYS_BUG_ON(4019, pstPortBindCaps == NULL);
    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;

    return MI_SUCCESS;
}

MI_S32 _MI_VpeLdc_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                                mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_FLOW, 5003, "flow \n");
    MI_SYS_BUG_ON(4031, pstPortBindCaps == NULL);
    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;

    return MI_SUCCESS;
}

MI_S32 _MI_VpeLdc_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                  mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    DBG_KMSG(4040, "chn %d, port %d input bind type %d \n", pstChnCurInputPort->u32ChnId, pstChnCurInputPort->u32PortId, pstBindSetting->u32BindMode);

    return MI_SUCCESS;
}

MI_S32 _MI_VpeLdc_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                    mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    DBG_KMSG(4047, "chn %d, port %d unbind \n", pstChnCurInputPort->u32ChnId, pstChnCurInputPort->u32PortId);

    return MI_SUCCESS;
}

MI_S32 _MI_VpeLdc_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                   mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    DBG_KMSG(4054, "chn %d, port %d  output bind type %d \n", pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PortId, pstBindSetting->u32BindMode);

    return MI_SUCCESS;
}

MI_S32 _MI_VpeLdc_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                     mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[pstChnCurOutputPort->u32ChnId];
    MI_VPE_PassDebugInfo_t *pstLdcPassDbgInfo = &pstChnRes->stLdcPassRes.stPassDebugInfo;

    DBG_KMSG(4063, "chn %d, port %d unbind \n", pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PortId);
    pstLdcPassDbgInfo->u64LastTaskDoneTime = 0;

    return MI_SUCCESS;
}

MI_U32 _MI_VpeLdc_OnGetPassInputPortNum(void)
{
    return 1;
}

MI_U32 _MI_VpeLdc_GetPassOutputPortNum(void)
{
    return 1;
}

MI_U32 _MI_VpeLdc_OnGetPassInnerBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32ChnId, MI_U32 u32PeerOutputPassId, void *pUsrData)
{
    return 0;
}

MI_U32 _MI_VpeLdc_OnGetPassInnerBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32ChnId, MI_U32 u32PeerInputPassId, void *pUsrData)
{
    return 0;
}

static mi_sys_TaskPrepareRes_e _MI_SclFrame_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                                  mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnRes = NULL;
    MI_VPE_SclFramePassRes_t *pstPassRes = NULL;
    MI_VPE_SclPortRes_t *pstSclPortRes = NULL;
    MI_VPE_PassDebugInfo_t *pstPassDbgInfo = NULL;
    mi_sys_TaskPrepareRes_e ePrePareStatus = E_MI_SYS_TASK_PREPARE_SUCCESS;
    MI_SYS_BufInfo_t *pstBuffInfo = NULL;
    MI_U32 u32PortId = 0;
    MI_U32 u32AtomTask = 0;
    MI_BOOL bNeedBuf = FALSE;

    MI_SYS_BUG_ON(4103, !pstBufConfig);
    MI_SYS_BUG_ON(4104, !pstInputTask);
    MI_VPE_CHECK_CHNID(4105, pstInputTask->u32ChnId);
    pstChnRes = &pstDevRes->astChnRes[pstInputTask->u32ChnId];
    pstPassRes = &pstChnRes->stSclFramePassRes;
    pstPassDbgInfo = &pstPassRes->stPassDebugInfo;
    pstPassDbgInfo->stPrePareFuncDbg.u64Cnt++;
    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_FLOW, 4110, "flow \n");
    MI_VPE_GET_TIME_US(pstPassDbgInfo->stPrePareFuncDbg.u64EnterTime);
    MI_VPE_CHN_DOWN_READ(4114, pstChnRes);

    if (pstInputTask->u32MaxValidInputPortNum != 1 || pstInputTask->pastInputPortBufInfo[0] == NULL
        || pstInputTask->pastInputPortBufInfo[0]->eBufType != E_MI_SYS_BUFDATA_FRAME
        || pstInputTask->pastInputPortBufInfo[0]->stFrameData.eFrameScanMode != E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE)
    {
        MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 4119, "max valid inputport num %d, input buffer info %p \n",
                          pstInputTask->u32MaxValidInputPortNum, pstInputTask->pastInputPortBufInfo[0]);
        ePrePareStatus = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }
    pstBuffInfo = pstInputTask->pastInputPortBufInfo[0];

    if (pstPassDbgInfo->bClearBindQ == TRUE)
    {
        MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 4126, "bClearBindQ %d Drop input\n", pstPassDbgInfo->bClearBindQ);
        ePrePareStatus = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }

    if (pstMHALCMDQ == NULL)
    {
        u32AtomTask = CamOsAtomicRead(&pstPassDbgInfo->stAtomTask);
        if (u32AtomTask > pstDevRes->u8InitAtomValue[1])
        {
            MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 4137, "scl frame u32AtomTask = %d, and drop\n", u32AtomTask);
            ePrePareStatus = E_MI_SYS_TASK_PREPARE_DROP;
            goto EXIT;
        }
    }

    _MI_VPE_ParseOutPutPortSideBandMsg(pstInputTask->u32ChnId, MI_VPE_SCL_FRAME_PASSID);
    for (u32PortId = 0; u32PortId < MI_VPE_MAX_SCL_NUM; u32PortId++)
    {
        _MI_VPE_GetSclPortRes(pstInputTask->u32ChnId, u32PortId, &pstSclPortRes);
        if (pstChnRes->stPortRes[u32PortId].u8PassId == MI_VPE_SCL_FRAME_PASSID)
        {
            memcpy(&pstSclPortRes->stMutexPortMode, &pstSclPortRes->stPortMode, sizeof(MI_VPE_PortMode_t));
            if (pstSclPortRes->bSetPortCrop == TRUE)
                memcpy(&pstSclPortRes->stMutexPortCrop, &pstSclPortRes->stPortCrop, sizeof(MI_SYS_WindowRect_t));
            memcpy(&pstSclPortRes->stMutexShowPosition, &pstSclPortRes->stShowPosition, sizeof(MI_SYS_WindowRect_t));

            if (u32PortId != 2 || !(pstPassRes->stSclRes.eSclOutPutMode & E_MHAL_SCL_OUTPUT_MODE_SCALING_2LEVEL_MODE))
            {
                _MI_VPE_GetSclPortRes(pstInputTask->u32ChnId, u32PortId, &pstSclPortRes);
                if (pstSclPortRes->bSetPortCrop == FALSE)
                {
                    pstSclPortRes->stMutexPortCrop.u16X = 0;
                    pstSclPortRes->stMutexPortCrop.u16Y = 0;
                    pstSclPortRes->stMutexPortCrop.u16Width = pstInputTask->pastInputPortBufInfo[0]->stFrameData.stContentCropWindow.u16Width;
                    pstSclPortRes->stMutexPortCrop.u16Height = pstInputTask->pastInputPortBufInfo[0]->stFrameData.stContentCropWindow.u16Height;
                }
            }
        }
    }
    for (u32PortId = 0; u32PortId < MI_VPE_MAX_SCL_NUM; u32PortId++)
    {
        _MI_VPE_GetSclPortRes(pstInputTask->u32ChnId, u32PortId, &pstSclPortRes);
        if (pstChnRes->stPortRes[u32PortId].u8PassId == MI_VPE_SCL_FRAME_PASSID && pstSclPortRes->bEnable == TRUE)
        {
            if (pstSclPortRes->stMutexPortMode.u16Width == 0 || pstSclPortRes->stMutexPortMode.u16Height == 0)
            {
                DBG_ERR(4183, "pass2 port %d, have en, but width %d, height %d==0 \n", u32PortId, pstSclPortRes->stMutexPortMode.u16Width,
                        pstSclPortRes->stMutexPortMode.u16Height);
                continue;
            }
            pstBufConfig->astOutputPortPerfBufConfig[u32PortId].eBufType = E_MI_SYS_BUFDATA_FRAME;
            pstBufConfig->astOutputPortPerfBufConfig[u32PortId].u64TargetPts = pstInputTask->pastInputPortBufInfo[0]->u64Pts;
            pstBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.eFrameScanMode = pstInputTask->pastInputPortBufInfo[0]->stFrameData.eFrameScanMode;
            pstBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.eFormat = pstSclPortRes->stMutexPortMode.ePixelFormat;
            pstBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.u16Width = pstSclPortRes->stMutexPortMode.u16Width;
            pstBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.u16Height = pstSclPortRes->stMutexPortMode.u16Height;
            pstBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.stFrameBufExtraConf.u16BufHAlignment = 16;
            pstBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.stFrameBufExtraConf.u16BufVAlignment = 2;
            pstBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.stFrameBufExtraConf.bClearPadding = FALSE;
            pstBufConfig->bSupportInplaceProcess[u32PortId] = FALSE;
            pstBufConfig->bNeedAllocOutputBuf[u32PortId] = TRUE;
            bNeedBuf |= pstBufConfig->bNeedAllocOutputBuf[u32PortId];
            DBG_INFO(4201, "pass%d port %d, width %d, height %d, pixel %d \n", MI_VPE_SCL_FRAME_PASSID, u32PortId,
                     pstBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.u16Width,
                     pstBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.u16Height,
                     pstBufConfig->astOutputPortPerfBufConfig[u32PortId].stFrameCfg.eFormat);
        }
    }
    if (bNeedBuf == FALSE)
    {
        ePrePareStatus = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }

EXIT:
    MI_VPE_GET_TIME_US(pstPassDbgInfo->stPrePareFuncDbg.u64DoneTime);
    MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_FUNC_TIME, 4214, "PrePare CostTime %llu, isr->Prepare time %llu \n",
                      MI_VPE_TIME_DIFF(pstPassDbgInfo->stPrePareFuncDbg.u64DoneTime, pstPassDbgInfo->stPrePareFuncDbg.u64EnterTime),
                      MI_VPE_TIME_DIFF(pstPassDbgInfo->stPrePareFuncDbg.u64EnterTime, pstDevRes->stSubSclIsr.u64FrameDoneTime));
    if (ePrePareStatus == E_MI_SYS_TASK_PREPARE_SUCCESS && pstInputTask->pastInputPortBufInfo[0]->stFrameData.ePhylayoutType == NORMAL_FRAME_DATA
        && pstPassDbgInfo->bClearInputBuffer == TRUE)
    {
        void *pBuffer = NULL;
        MI_U32 u32BuffSize = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u32BufSize;

        pBuffer = mi_sys_Vmap(pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[0], u32BuffSize, FALSE);
        memset(pBuffer, 0, u32BuffSize);
        mi_sys_UnVmap(pBuffer);
    }
    if (ePrePareStatus != E_MI_SYS_TASK_PREPARE_SUCCESS)
        pstPassDbgInfo->u64DropTaskCnt++;
    MI_VPE_CHN_UP_READ(4234, pstChnRes);

    return ePrePareStatus;
}

static mi_sys_TaskStatus_e _MI_SclFrame_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                         mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnRes = NULL;
    MI_VPE_SclFramePassRes_t *pstPassRes = NULL;
    MI_VPE_SclPortRes_t *pstSclPortRes = NULL;
    MI_VPE_PassDebugInfo_t *pstPassDbgInfo = NULL;
    mi_sys_TaskStatus_e eTaskStatus = E_MI_SYS_TASK_RUNING;
    MI_BOOL bInputChanged = FALSE;
    MI_BOOL bHasOutBuf = FALSE;
    MI_U32 u32PortId = 0;

    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_FLOW, 4251, "flow \n");
    pstDevRes->u32PointLine = 0x109c;
    MI_SYS_BUG_ON(4253, !pstInputTask);
    MI_VPE_CHECK_CHNID(4255, pstInputTask->u32ChnId);
    pstChnRes = &pstDevRes->astChnRes[pstInputTask->u32ChnId];
    pstPassRes = &pstChnRes->stSclFramePassRes;
    pstPassDbgInfo = &pstPassRes->stPassDebugInfo;
    pstPassDbgInfo->stEnqueFuncDbg.u64Cnt++;
    MI_VPE_GET_TIME_US(pstPassDbgInfo->stEnqueFuncDbg.u64EnterTime);
    MI_VPE_CHN_DOWN_READ(4262, pstChnRes);
    if (pstOutputTask == NULL)
    {
        MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 4265, "OUTPUT TASK  %p\n", pstOutputTask);
        pstPassDbgInfo->u32EnqueOutTaskNullCnt++;
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }
    if (pstInputTask->u32MaxValidInputPortNum != 1 || pstInputTask->pastInputPortBufInfo[0] == NULL
        || pstChnRes->eStatus != E_MI_VPE_CHANNEL_STATUS_START)
    {
        MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 4274, "maxValidinputNum %d, inputbufferinfo %p\n",
                          pstInputTask->u32MaxValidInputPortNum);
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }
    for (u32PortId = 0; u32PortId < MI_VPE_MAX_SCL_NUM; u32PortId++)
    {
        _MI_VPE_GetSclPortRes(pstInputTask->u32ChnId, u32PortId, &pstSclPortRes);
        if (pstOutputTask->pastOutputPortBufInfo[u32PortId])
        {
            bHasOutBuf = TRUE;
            pstPassRes->stRealSrcWin.u32Stride[0] = 0;
            pstPassRes->stPortDebugInfo[u32PortId].u64GetOutputBufferCnt++;
        }
        else if (pstSclPortRes->bEnable == TRUE)
        {
            pstPassRes->stPortDebugInfo[u32PortId].u64GetOutputBuffFailCnt++;
        }
    }
    if (bHasOutBuf == FALSE)
    {
        pstPassDbgInfo->u64DropTaskCnt++;
        MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 4300, "all output not get output buffer, drop \n");
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }
    pstPassDbgInfo->last_jiffies = jiffies;
    pstPassRes->stSclRes.pstCmdQInf = pstMHALCMDQ;
    pstPassRes->stSclRes.bUseDMA = FALSE;
    pstInputTask->pInputTaskDrvPrivData = pstOutputTask->pOutputTaskDrvPrivData = (void *)pstDevRes->stSubSclIsr.u32FrameDoneCnt;
    bInputChanged = _MI_VPE_CheckInputChanged(&pstPassRes->stRealSrcWin, pstInputTask);
    if (bInputChanged == TRUE)
    {
        pstPassRes->stSclRes.stSclInputCfg.u16Width = MI_VPE_ALIGN(pstPassRes->stRealSrcWin.u16Width, 16);
        pstPassRes->stSclRes.stSclInputCfg.u16Height = MI_VPE_ALIGN(pstPassRes->stRealSrcWin.u16Height, 2);
        pstPassRes->stSclRes.stSclInputCfg.eCompressMode = (MHalPixelCompressMode_e)pstPassRes->stRealSrcWin.eCompressMode;
        pstPassRes->stSclRes.stSclInputCfg.ePixelFormat = (MHalPixelFormat_e)pstPassRes->stRealSrcWin.ePixelFormat;
        DBG_KMSG(4323, "show  MHalVpeSclInputConfig:  res: %u*%u, eCompressMode: %d, ePixelFormat: %d\n", pstPassRes->stSclRes.stSclInputCfg.u16Width,
                 pstPassRes->stSclRes.stSclInputCfg.u16Height, pstPassRes->stSclRes.stSclInputCfg.eCompressMode, pstPassRes->stSclRes.stSclInputCfg.ePixelFormat);
        MI_VPE_EXEC_FUNC(4325, MHalVpeSclInputConfig(pstPassRes->stSclRes.pSclCtx, &pstPassRes->stSclRes.stSclInputCfg));
    }
    _MI_VPE_Scl_Process(pstInputTask, pstOutputTask, pstChnRes, MI_VPE_SCL_FRAME_PASSID);
    pstDevRes->u32PointLine = 0x10ea;
    eTaskStatus = E_MI_SYS_TASK_RUNING;

EXIT:
    MI_VPE_GET_TIME_US(pstPassDbgInfo->stEnqueFuncDbg.u64DoneTime);
    MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_FUNC_TIME, 4338, "Enque CostTime %llu, Prepare->enque time %llu \n",
                      MI_VPE_TIME_DIFF(pstPassDbgInfo->stEnqueFuncDbg.u64DoneTime, pstPassDbgInfo->stEnqueFuncDbg.u64EnterTime),
                      MI_VPE_TIME_DIFF(pstPassDbgInfo->stEnqueFuncDbg.u64EnterTime, pstPassDbgInfo->stPrePareFuncDbg.u64DoneTime));
    if (eTaskStatus == E_MI_SYS_TASK_DROP)
        pstPassDbgInfo->u64DropTaskCnt++;
    MI_VPE_CHN_UP_READ(4346, pstChnRes);

    return eTaskStatus;
}

static MI_S32 _MI_SclFrame_BarrierInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_U32 u32ChannelId, void *pUsrData)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnRes = NULL;
    MI_VPE_SclRes_t *pstSclRes = NULL;
    MI_VPE_PassDebugInfo_t *pstPassDbgInfo = NULL;
    MHalVpeWaitDoneType_e eDoneType = E_MHAL_VPE_WAITDONE_DMAANDMDWIN;

    MI_VPE_CHECK_CHNID(4359, u32ChannelId);
    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_FLOW, 4360, "flow \n");
    pstChnRes = &pstDevRes->astChnRes[u32ChannelId];
    pstSclRes = &pstChnRes->stSclFramePassRes.stSclRes;
    pstPassDbgInfo = &pstChnRes->stSclFramePassRes.stPassDebugInfo;
    MI_VPE_GET_TIME_US(pstPassDbgInfo->stBarierFuncDbg.u64EnterTime);
    pstDevRes->u32PointLine = 0x110f;
    pstPassDbgInfo->stBarierFuncDbg.u64Cnt++;
    MI_VPE_CHN_DOWN_READ(4370, pstChnRes);
    CamOsAtomicIncReturn(&pstPassDbgInfo->stAtomTask);
    if (pstSclRes->bUseMDWIN == TRUE || pstSclRes->bUseDMA == TRUE)
    {
        eDoneType = (pstSclRes->bUseMDWIN == TRUE && pstSclRes->bUseDMA == TRUE) ? E_MHAL_VPE_WAITDONE_DMAANDMDWIN :
                    pstSclRes->bUseDMA == TRUE ? E_MHAL_VPE_WAITDONE_DMAONLY :
                    pstSclRes->bUseMDWIN == TRUE ? E_MHAL_VPE_WAITDONE_MDWINONLY : E_MHAL_VPE_WAITDONE_ERR;
        MI_VPE_EXEC_FUNC(4381, MHalVpeSclSetWaitDone(pstSclRes->pSclCtx, pstMHALCMDQ, eDoneType));
    }
    else
    {
        DBG_ERR(4385, "no Scl port enable\n");
    }
    pstDevRes->u32PointLine = 0x1124;
    MI_VPE_GET_TIME_US(pstPassDbgInfo->stBarierFuncDbg.u64DoneTime);
    MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_FUNC_TIME, 4390, "Barrier CostTime %llu, Enque->Barrier time %llu \n",
                      MI_VPE_TIME_DIFF(pstPassDbgInfo->stBarierFuncDbg.u64DoneTime, pstPassDbgInfo->stBarierFuncDbg.u64EnterTime),
                      MI_VPE_TIME_DIFF(pstPassDbgInfo->stBarierFuncDbg.u64EnterTime, pstPassDbgInfo->stEnqueFuncDbg.u64DoneTime));
    MI_VPE_CHN_UP_READ(4395, pstChnRes);

    return MI_SUCCESS;
}

static mi_sys_TaskStatus_e _MI_SclFrame_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                             MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnRes = NULL;
    MI_VPE_PassDebugInfo_t *pstPassDbgInfo = NULL;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;

    MI_SYS_BUG_ON(4405, !pstInputTask);
    MI_VPE_CHECK_CHNID(4406, pstInputTask->u32ChnId);
    pstDevRes->u32PointLine = 0x1137;
    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_FLOW, 4408, "flow \n");
    pstChnRes = &pstDevRes->astChnRes[pstInputTask->u32ChnId];
    pstPassDbgInfo = &pstChnRes->stSclFramePassRes.stPassDebugInfo;
    pstPassDbgInfo->stCheckInCnt.u64Cnt++;
    MI_VPE_CHN_DOWN_READ(4413, pstChnRes);
    if (pstChnRes->bCreated == FALSE)
    {
        MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 4417, "chn %d, bcreat %d \n", pstInputTask->u32ChnId, pstChnRes->bCreated);
        eStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }
    if (pstMHALCMDQ)
    {
        MI_U16 u16ReadFence = _MI_VPE_ReadFence(pstMHALCMDQ);

        eStatus = _MI_VPE_CheckFenceDone(u16ReadFence, pstInputTask->u16TaskFence) == TRUE ? E_MI_SYS_TASK_DONE : E_MI_SYS_TASK_RUNING;
    }
    else
    {
        MI_U32 u32IsrNum = (MI_U32)pstInputTask->pInputTaskDrvPrivData;

        if (jiffies - pstPassDbgInfo->last_jiffies > SSTAR_CONFIG_HZ)
        {
            DBG_WRN(4440, "vpe SclFrame mode NO ISR for more than 1 seconds!!!, force drop input task\n");
            eStatus = E_MI_SYS_TASK_DROP;
        }
        else
        {
            eStatus = u32IsrNum != pstDevRes->stSubSclIsr.u32FrameDoneCnt ? E_MI_SYS_TASK_DONE : E_MI_SYS_TASK_RUNING;
        }
    }

EXIT:
    MI_VPE_CHN_UP_READ(4446, pstChnRes);

    return eStatus;
}

static mi_sys_TaskStatus_e _MI_SclFrame_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                         void *pUsrData)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnRes = NULL;
    MI_VPE_PassDebugInfo_t *pstPassDbgInfo = NULL;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_DONE;

    MI_SYS_BUG_ON(4456, !pstInputTask);
    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_FLOW, 4457, "flow \n");
    pstChnRes = &pstDevRes->astChnRes[pstInputTask->u32ChnId];
    pstPassDbgInfo = &pstChnRes->stSclFramePassRes.stPassDebugInfo;
    MI_VPE_CHN_DOWN_READ(4461, pstChnRes);
    if (pstChnRes->bCreated == FALSE)
    {
        MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 4464, "chn %d, bcreat %d \n", pstInputTask->u32ChnId, pstChnRes->bCreated);
        eStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }
    if (pstPassDbgInfo->u16DumpTaskFileNum > 0)
        _MI_VPE_WriteInTaskFile(pstInputTask, MI_VPE_SCL_FRAME_PASSID);
    pstDevRes->u32PointLine = 0x117a;

EXIT:
    MI_VPE_CHN_UP_READ(4478, pstChnRes);

    return eStatus;
}

static mi_sys_TaskStatus_e _MI_SclFrame_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                              MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnRes = NULL;
    MI_VPE_PassDebugInfo_t *pstPassDbgInfo = NULL;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;

    MI_SYS_BUG_ON(4489, !pstOutputTask);
    MI_VPE_CHECK_CHNID(4490, pstOutputTask->u32ChnId);
    pstDevRes->u32PointLine = 0x118b;
    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_FLOW, 4492, "flow \n");
    pstChnRes = &pstDevRes->astChnRes[pstOutputTask->u32ChnId];
    pstPassDbgInfo = &pstChnRes->stSclFramePassRes.stPassDebugInfo;
    pstPassDbgInfo->stCheckOutCnt.u64Cnt++;
    MI_VPE_CHN_DOWN_READ(4497, pstChnRes);
    if (pstChnRes->bCreated == FALSE)
    {
        MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 4501, "chn %d, bcreated %d \n", pstOutputTask->u32ChnId, pstChnRes->bCreated);
        eStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }
    if (pstMHALCMDQ)
    {
        MI_U16 u16ReadFence = _MI_VPE_ReadFence(pstMHALCMDQ);
        MI_U16 u16TaskFence = pstOutputTask->u16TaskFence;

        eStatus = _MI_VPE_CheckFenceDone(u16ReadFence, u16TaskFence) == TRUE ? E_MI_SYS_TASK_DONE : E_MI_SYS_TASK_RUNING;
        MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_TASK, 4518, "readfence %d, taskfence %d,  subscl irqcnt %d \n", u16ReadFence,
                          u16TaskFence, pstDevRes->stSubSclIsr.u32FrameDoneCnt);
    }
    else
    {
        MI_U32 u32IsrNum = (MI_U32)pstOutputTask->pOutputTaskDrvPrivData;

        if (jiffies - pstPassDbgInfo->last_jiffies > SSTAR_CONFIG_HZ)
        {
            DBG_WRN(4529, "vpe SclFrame mode NO ISR for more than 1 seconds!!!, force drop input task\n");
            eStatus = E_MI_SYS_TASK_DROP;
        }
        else
        {
            eStatus = u32IsrNum != pstDevRes->stSubSclIsr.u32FrameDoneCnt ? E_MI_SYS_TASK_DONE : E_MI_SYS_TASK_RUNING;
        }
        MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_TASK, 4536, "subscl irqcnt %d \n", pstDevRes->stSubSclIsr.u32FrameDoneCnt);
    }
    if (eStatus == E_MI_SYS_TASK_DONE)
        pstPassDbgInfo->u64LastTaskDoneTime = jiffies;

EXIT:
    if (pstPassDbgInfo->u64LastTaskDoneTime != 0 && jiffies - (MI_U32)pstPassDbgInfo->u64LastTaskDoneTime > 3 * SSTAR_CONFIG_HZ)
    {
        DBG_WRN(4546, "vpe SclFrame NO frame done  more than 3 seconds!!!, drop task\n");
        eStatus = E_MI_SYS_TASK_DROP;
    }
    if (eStatus == E_MI_SYS_TASK_DROP)
        pstPassDbgInfo->u64DropTaskCnt++;
    MI_VPE_CHN_UP_READ(4555, pstChnRes);

    return eStatus;
}

static mi_sys_TaskStatus_e _MI_SclFrame_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                          void *pUsrData)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnRes = NULL;
    MI_VPE_SclFramePassRes_t *pstPassRes = NULL;
    MI_VPE_PassDebugInfo_t *pstPassDbgInfo = NULL;
    mi_sys_TaskStatus_e eTaskStatus = E_MI_SYS_TASK_DONE;
    MI_BOOL bHavePrintf = FALSE;
    MI_U8 u8PortId = 0;

    MI_SYS_BUG_ON(4571, !pstOutputTask);
    MI_VPE_CHECK_CHNID(4572, pstOutputTask->u32ChnId);
    pstDevRes->u32PointLine = 0x11dd;
    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_FLOW, 4574, "flow \n");
    pstChnRes = &pstDevRes->astChnRes[pstOutputTask->u32ChnId];
    pstPassRes = &pstChnRes->stSclFramePassRes;
    pstPassDbgInfo = &pstPassRes->stPassDebugInfo;
    pstPassDbgInfo->stDequeFuncDbg.u64Cnt++;
    MI_VPE_GET_TIME_US(pstPassDbgInfo->stDequeFuncDbg.u64EnterTime);
    MI_VPE_CHN_DOWN_READ(4582, pstChnRes);
    if (pstChnRes->bCreated == FALSE)
    {
        MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 4585, "chn %d, bcreated %d \n", pstOutputTask->u32ChnId, pstChnRes->bCreated);
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }
    if (CamOsAtomicRead(&pstPassDbgInfo->stAtomTask) == 0)
    {
        DBG_ERR(4592, "%s atom==0, no enque, drop task\n", __func__);
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }
    if (pstChnRes->stChnnAttr.eRunningMode & (E_MI_VPE_RUN_REALTIME_BOTTOM_MODE | E_MI_VPE_RUN_CAM_BOTTOM_MODE | E_MI_VPE_RUN_DVR_MODE))
    {
        MI_RGN_ChnPort_t stRgnChnPort;

        for (u8PortId = 0; u8PortId < MI_VPE_MAX_SCL_NUM; u8PortId++)
        {
            if (pstChnRes->stPortRes[u8PortId].u8PassId == MI_VPE_SCL_FRAME_PASSID && pstOutputTask->pastOutputPortBufInfo[u8PortId])
            {
                stRgnChnPort.eModId = E_MI_RGN_MODID_VPE;
                stRgnChnPort.s32ChnId = pstOutputTask->u32ChnId;
                stRgnChnPort.s32DevId = 0;
                stRgnChnPort.s32OutputPortId = u8PortId;
                if (mi_rgn_NotifyFrameDone(&stRgnChnPort) != MI_SUCCESS)
                    DBG_ERR(4611, " mi_rgn_NotifyFenceDone failed.\n");
            }
        }
    }
    _MI_VPE_DebugGetBufCnt(pstOutputTask, MI_VPE_SCL_FRAME_PASSID);
    if (pstPassDbgInfo->u16DumpTaskFileNum > 0)
        _MI_VPE_WriteOutTaskFile(pstOutputTask, MI_VPE_SCL_FRAME_PASSID);
    CamOsAtomicDecReturn(&pstPassDbgInfo->stAtomTask);
    if (CamOsAtomicRead(&pstPassDbgInfo->stAtomTask) == 0)
        pstPassDbgInfo->u32Atom0Cnt++;
    for (u8PortId = 0; u8PortId < MI_VPE_MAX_SCL_NUM; u8PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId])
        {
            _MI_VPE_GetSclQpHistogram(pstChnRes, u8PortId, &pstPassRes->stSclRes);
            pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFrameData.stFrameIspInfo.eType = E_MI_SYS_FRAME_ISP_INFO_TYPE_GLOBAL_GRADIENT;
            pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFrameData.stFrameIspInfo.uIspInfo.u32GlobalGradient = pstChnRes->u32QpHistogram[u8PortId];
            DBG_INFO(4641, "portid %d, GlobalGradient %d \n", u8PortId,
                     pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFrameData.stFrameIspInfo.uIspInfo.u32GlobalGradient);
            if (bHavePrintf == FALSE)
            {
                MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_PTS, 4645, "ChnID %d, sclframe pass PTS = %llu\n", pstChnRes->VpeCh,
                                  pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64Pts);
                bHavePrintf = TRUE;
            }
            _MI_VPE_ProtectOutBuffer(pstOutputTask->pastOutputPortBufInfo[u8PortId], &pstPassRes->stPortDebugInfo[u8PortId], FALSE);
            if (pstPassRes->stPortDebugInfo[u8PortId].bPreviewByPanel == TRUE)
            {
                MI_PHY phy0, phy1;
                MI_SYS_FrameData_t *pstFrameData = &pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFrameData;

                mi_sys_MemcpyPa(pstDevRes->phyPreviewBuff, pstFrameData->phyAddr[0], pstFrameData->u32BufSize);
                phy0 = pstDevRes->phyPreviewBuff;
                phy1 = pstDevRes->phyPreviewBuff + pstFrameData->u32Stride[0] * pstFrameData->u16Height;
                _MI_VPE_SetBufferToPanel(phy0, phy1, pstFrameData->u16Width, pstFrameData->u16Height);
            }
        }
    }

EXIT:
    pstDevRes->u32PointLine = 0x123e;
    MI_VPE_GET_TIME_US(pstPassDbgInfo->stDequeFuncDbg.u64DoneTime);
    MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_FUNC_TIME, 4672, "Deque CostTime %llu, Barrier->Deque time %llu \n",
                      MI_VPE_TIME_DIFF(pstPassDbgInfo->stDequeFuncDbg.u64DoneTime, pstPassDbgInfo->stDequeFuncDbg.u64EnterTime),
                      MI_VPE_TIME_DIFF(pstPassDbgInfo->stDequeFuncDbg.u64EnterTime, pstPassDbgInfo->stBarierFuncDbg.u64DoneTime));
    MI_VPE_CHN_UP_READ(4677, pstChnRes);

    return eTaskStatus;
}

mi_sys_PassSkipMode_e _MI_SclFrame_CheckPassSkipMode(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32ChannelId, void *pUsrData)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    MI_VPE_CHECK_CHNID(4686, u32ChannelId);
    MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & MI_VPE_DEV_DBG_FLOW, 4687, "flow \n");
    if (pstDevRes->astChnRes[u32ChannelId].stSclFramePassRes.stSclRes.bUsed == TRUE)
        return E_MI_SYS_PASS_SKIP_NONE;

    return E_MI_SYS_PASS_SKIP_PERSISTENT;
}

MI_S32 _MI_SclFrame_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                               mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_SYS_BUG_ON(4701, pstPortBindCaps == NULL);
    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;

    return MI_SUCCESS;
}

MI_S32 _MI_SclFrame_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                                mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_SYS_BUG_ON(4710, pstPortBindCaps == NULL);
    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    if (scl_support_realJPEIMI && pstChnPeerInputPort->eModId == E_MI_MODULE_ID_VENC)
        pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_REALTIME | E_MI_SYS_BIND_TYPE_FRAME_BASE;
    if (scl_support_HWRING && pstChnPeerInputPort->eModId == E_MI_MODULE_ID_VENC)
        pstPortBindCaps->u32ExtSupportedBindMode |= E_MI_SYS_BIND_TYPE_HW_RING;

    return MI_SUCCESS;
}

MI_BOOL _MI_SclFrame_NeedIndividualWorkThread(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 *pu32DummySyncRegAddr, void *pUsrData)
{
    return TRUE;
}

MI_S32 _MI_SclFrame_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort,
                                    mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    DBG_KMSG(4742, "chn %d, port %d input bind type %d \n", pstChnCurInputPort->u32ChnId, pstChnCurInputPort->u32PortId, pstBindSetting->u32BindMode);

    return MI_SUCCESS;
}

MI_S32 _MI_SclFrame_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                      mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    DBG_KMSG(4749, "chn %d, port %d unbind \n", pstChnCurInputPort->u32ChnId, pstChnCurInputPort->u32PortId);

    return MI_SUCCESS;
}

MI_S32 _MI_SclFrame_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                     mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_VPE_SclPortRes_t *pstSclPortRes = NULL;

    DBG_KMSG(4759, "chn %d, port %d  output bind type %d \n", pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PortId, pstBindSetting->u32BindMode);
    _MI_VPE_GetSclPortRes(pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PortId, &pstSclPortRes);
    if (pstBindSetting->u32BindMode == E_MI_SYS_BIND_TYPE_HW_RING)
    {
        MI_SYS_FrameBufExtraConfig_t stOutputExtCfg;

        memset(&stOutputExtCfg, 0, sizeof(stOutputExtCfg));
        stOutputExtCfg.u16BufHAlignment = 16;
        stOutputExtCfg.u16BufVAlignment = 32;
        stOutputExtCfg.u16BufChromaAlignment = 1;
        stOutputExtCfg.bClearPadding = FALSE;
        mi_sys_SetOutputPortBufExtConf(_stModRes.stDevRes.hMiDev, pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PassId,
                                       pstChnCurOutputPort->u32PortId, &stOutputExtCfg);
    }
    if (pstBindSetting->u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME && pstChnPeerInputPort->eModId != E_MI_MODULE_ID_VENC
        && pstChnPeerInputPort->eModId != E_MI_MODULE_ID_DIVP)
    {
        DBG_ERR(4779, "port %d, peer module %d, only  realtime connect to venc/divp \n", pstChnCurOutputPort->u32PortId, pstChnPeerInputPort->eModId);
    }
    if (pstBindSetting->u32BindMode == E_MI_SYS_BIND_TYPE_HW_RING && pstChnPeerInputPort->eModId == E_MI_MODULE_ID_VENC)
        pstSclPortRes->ePortBackEndType = pstChnPeerInputPort->u32DevId == 1 ? E_MI_VPE_PORT_VENC_JPEG : E_MI_VPE_PORT_VENC_ES;

    return MI_SUCCESS;
}

MI_S32 _MI_SclFrame_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                       mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    MI_VPE_SclPortRes_t *pstSclPortRes = NULL;
    MI_VPE_PassDebugInfo_t *pstSclPassDbgInfo = NULL;
    MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[pstChnCurOutputPort->u32ChnId];

    DBG_KMSG(4807, "chn %d, port %d unbind \n", pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PortId);
    if (pstChnCurOutputPort->u32PassId == MI_VPE_SCL_FRAME_PASSID)
        pstSclPassDbgInfo = &pstChnRes->stSclFramePassRes.stPassDebugInfo;
    if (pstSclPassDbgInfo)
        pstSclPassDbgInfo->u64LastTaskDoneTime = 0;
    _MI_VPE_GetSclPortRes(pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PortId, &pstSclPortRes);
    pstSclPortRes->ePortBackEndType = 0;

    return MI_SUCCESS;
}

MI_U32 _MI_SclFrame_OnGetPassInputPortNum(void)
{
    return 1;
}

MI_U32 _MI_SclFrame_GetPassOutputPortNum(void)
{
    return MI_VPE_MAX_SCL_NUM;
}

MI_U32 _MI_SclFrame_OnGetPassInnerBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32ChnId, MI_U32 u32PeerOutputPassId, void *pUsrData)
{
    return 0;
}

MI_U32 _MI_SclFrame_OnGetPassInnerBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32ChnId, MI_U32 u32PeerInputPassId, void *pUsrData)
{
    return 0;
}

MI_S32 _MI_VPE_Module_onGetInterBindInputPortPassId(MI_SYS_DRV_HANDLE hDrvHandle, MI_SYS_ChnPort_t *pstChnPort, MI_U32 *u32PassId, MI_U32 *u8PortId,
                                                    void *pUsrData)
{
    if (u32PassId == NULL || u8PortId == NULL || pstChnPort == NULL)
    {
        DBG_ERR(4850, "pass %p, u32PassId %p pstChnPort %p\n", u32PassId, u8PortId, pstChnPort);
        return MI_ERR_VPE_ILLEGAL_PARAM;
    }
    *u32PassId = MI_VPE_SCL_REAL_PASSID;
    *u8PortId = 0;

    return MI_SUCCESS;
}

MI_S32 _MI_VPE_ModuleonGetInterBindOutputPortPassId(MI_SYS_DRV_HANDLE hDrvHandle, MI_SYS_ChnPort_t *pstChnPort, MI_U32 *u32PassId, MI_U32 *u8PortId,
                                                    void *pUsrData)
{
    MI_VPE_PortRes_t *pstPortRest = NULL;

    if (u32PassId == NULL || u8PortId == NULL || pstChnPort == NULL)
    {
        DBG_ERR(4865, "pass %p, u32PassId %p pstChnPort %p\n", u32PassId, u8PortId, pstChnPort);
        return MI_ERR_VPE_ILLEGAL_PARAM;
    }

    if (pstChnPort->eModId != E_MI_MODULE_ID_VPE || pstChnPort->u32ChnId >= MI_VPE_MAX_CHN_NUM
        || _stModRes.stDevRes.astChnRes[pstChnPort->u32ChnId].bCreated != TRUE || pstChnPort->u32PortId >= MI_VPE_MAX_PASS_PORT_NUM)
    {
        DBG_WRN(4871, "MODEID %d, not for vpe %d\n", pstChnPort->eModId, E_MI_MODULE_ID_VPE);
        DBG_WRN(4872, "chn %d, not create \n", pstChnPort->u32ChnId);
        *u32PassId = 0;
        *u8PortId = pstChnPort->u32PortId;
        return MI_ERR_VPE_ILLEGAL_PARAM;
    }
    pstPortRest = &_stModRes.stDevRes.astChnRes[pstChnPort->u32ChnId].stPortRes[pstChnPort->u32PortId];
    *u32PassId = pstPortRest->u8PassId;
    *u8PortId = pstPortRest->u8PassPortId;

    return MI_SUCCESS;
}

static mi_sys_DevPassOpsInfo_t _astAllPassInfo[MI_VPE_MAX_PASS_NUM] = {
    {
        .OnPreProcessInputTask = _MI_SclReal_OnPreProcessInputTask,
        .OnPrepareOutputTaskMetaInfo = _MI_SclReal_OnPrepareOutputTaskMetaInfo,
        .EnqueueInputTask = _MI_SclReal_EnqueueInputTask,
        .BarrierInputTask = _MI_SclReal_BarrierInputTask,
        .CheckInputTaskStatus = _MI_SclReal_CheckInputTaskStatus,
        .DequeueInputTask = _MI_SclReal_DequeueInputTask,
        .CheckOutputTaskStatus = _MI_SclReal_CheckOutputTaskStatus,
        .DequeueOutputTask = _MI_SclReal_DequeueOutputTask,
        .OnGetInputPortBindCapability = _MI_SclReal_OnGetInputPortBindCapability,
        .OnGetOutputPortBindCapability = _MI_SclReal_OnGetOutputPortBindCapability,
        .OnBindInputPort = _MI_SclReal_OnBindInputPort,
        .OnUnBindInputPort = _MI_SclReal_OnUnBindInputPort,
        .OnBindOutputPort = _MI_SclReal_OnBindOutputPort,
        .OnUnBindOutputPort = _MI_SclReal_OnUnBindOutputPort,
        .OnGetPassInputPortNum = _MI_SclReal_OnGetPassInputPortNum,
        .OnGetPassOutputPortNum = _MI_SclReal_GetPassOutputPortNum,
        .OnGetPassInnerBindInputPort = _MI_SclReal_OnGetPassInnerBindInputPort,
        .OnGetPassInnerBindOutputPort = _MI_SclReal_OnGetPassInnerBindOutputPort,
    },
    {
        .OnPreProcessInputTask = _MI_VpeLdc_OnPreProcessInputTask,
        .EnqueueInputTask = _MI_VpeLdc_EnqueueInputTask,
        .BarrierInputTask = _MI_VpeLdc_BarrierInputTask,
        .CheckInputTaskStatus = _MI_VpeLdc_CheckInputTaskStatus,
        .DequeueInputTask = _MI_VpeLdc_DequeueInputTask,
        .CheckOutputTaskStatus = _MI_VpeLdc_CheckOutputTaskStatus,
        .DequeueOutputTask = _MI_VpeLdc_DequeueOutputTask,
        .NeedIndividualWorkThread = _MI_VpeLdc_NeedIndividualWorkThread,
        .CheckPassSkipMode = _MI_VpeLdc_CheckPassSkipMode,
        .OnGetInputPortBindCapability = _MI_VpeLdc_OnGetInputPortBindCapability,
        .OnGetOutputPortBindCapability = _MI_VpeLdc_OnGetOutputPortBindCapability,
        .OnBindInputPort = _MI_VpeLdc_OnBindInputPort,
        .OnUnBindInputPort = _MI_VpeLdc_OnUnBindInputPort,
        .OnBindOutputPort = _MI_VpeLdc_OnBindOutputPort,
        .OnUnBindOutputPort = _MI_VpeLdc_OnUnBindOutputPort,
        .OnGetPassInputPortNum = _MI_VpeLdc_OnGetPassInputPortNum,
        .OnGetPassOutputPortNum = _MI_VpeLdc_GetPassOutputPortNum,
        .OnGetPassInnerBindInputPort = _MI_VpeLdc_OnGetPassInnerBindInputPort,
        .OnGetPassInnerBindOutputPort = _MI_VpeLdc_OnGetPassInnerBindOutputPort,
    },
    {
        .OnPreProcessInputTask = _MI_SclFrame_OnPreProcessInputTask,
        .EnqueueInputTask = _MI_SclFrame_EnqueueInputTask,
        .BarrierInputTask = _MI_SclFrame_BarrierInputTask,
        .CheckInputTaskStatus = _MI_SclFrame_CheckInputTaskStatus,
        .DequeueInputTask = _MI_SclFrame_DequeueInputTask,
        .CheckOutputTaskStatus = _MI_SclFrame_CheckOutputTaskStatus,
        .DequeueOutputTask = _MI_SclFrame_DequeueOutputTask,
        .NeedIndividualWorkThread = _MI_SclFrame_NeedIndividualWorkThread,
        .CheckPassSkipMode = _MI_SclFrame_CheckPassSkipMode,
        .OnGetInputPortBindCapability = _MI_SclFrame_OnGetInputPortBindCapability,
        .OnGetOutputPortBindCapability = _MI_SclFrame_OnGetOutputPortBindCapability,
        .OnBindInputPort = _MI_SclFrame_OnBindInputPort,
        .OnUnBindInputPort = _MI_SclFrame_OnUnBindInputPort,
        .OnBindOutputPort = _MI_SclFrame_OnBindOutputPort,
        .OnUnBindOutputPort = _MI_SclFrame_OnUnBindOutputPort,
        .OnGetPassInputPortNum = _MI_SclFrame_OnGetPassInputPortNum,
        .OnGetPassOutputPortNum = _MI_SclFrame_GetPassOutputPortNum,
        .OnGetPassInnerBindInputPort = _MI_SclFrame_OnGetPassInnerBindInputPort,
        .OnGetPassInnerBindOutputPort = _MI_SclFrame_OnGetPassInnerBindOutputPort,
    },
};

static MI_S32 _MI_VPE_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 i = 0;
    MI_VPE_DevRes_t *pstDev = &_stModRes.stDevRes;

    MI_SYS_BUG_ON(4967, handle.OnPrintOut == NULL);
    if (u32DevId >= MI_VPE_MAX_DEV_NUM)
    {
        return MI_ERR_VPE_NOT_SUPPORT;
    }

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump VPE DEV info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%9s%11s%7s%10s%6s%13s\n", "DevID", "InitCnt", "CreChnNum", "Point", "scllevel", "chip", "cmdq(0,1,2)");
    handle.OnPrintOut(handle, "%7d", u32DevId);
    handle.OnPrintOut(handle, "%9d", pstDev->u8InitCnt);
    handle.OnPrintOut(handle, "%11d", pstDev->u8CreateChnlNum);
    handle.OnPrintOut(handle, "%7d", pstDev->u32PointLine);
    handle.OnPrintOut(handle, "%10d", pstDev->eSclLevelMode == E_MHAL_SCL_OUTPUT_MODE_SCALING_2LEVEL_MODE ? 2 :
        pstDev->eSclLevelMode == E_MHAL_SCL_OUTPUT_MODE_SCALING_1LEVEL_NONE_MODE ? 1 : 0xff);
    handle.OnPrintOut(handle, "%6d", pstDev->eCurrChipIdx);
    handle.OnPrintOut(handle, "%p,%p,%p\n", pstDev->astChnRes[0].stSclRealPassRes.stSclRes.pstCmdQInf, pstDev->astChnRes[0].stLdcPassRes.pstCmdQInf,
        pstDev->astChnRes[0].stSclFramePassRes.stSclRes.pstCmdQInf);

    {
        MI_VPE_IsrAttr_t *pIsrAttr[MI_VPE_MAX_PASS_NUM];
        MI_S8 s8IsrName[MI_VPE_MAX_PASS_NUM][16] = {"MainScl", "SubScl", "Isp"};

        handle.OnPrintOut(handle, "\r\n %7s%9s%4s%7s%5s%10s%14s%9s\n", "DevID", "IrqName", "En", "Mode", "num", "VsyncCnt", "FrameDoneCnt", "DropCnt");
        pIsrAttr[0] = &pstDev->stMainSclIsr;
        pIsrAttr[1] = &pstDev->stSubSclIsr;
        pIsrAttr[2] = &pstDev->stIspIsr;
        for (i = 0; i < MI_VPE_MAX_PASS_NUM; i++)
        {
            handle.OnPrintOut(handle, "%7d", u32DevId);
            handle.OnPrintOut(handle, "%9s", s8IsrName[i]);
            handle.OnPrintOut(handle, "%4d", pIsrAttr[i]->bEnIrq);
            handle.OnPrintOut(handle, "%4s%3x", "0x", pIsrAttr[i]->u32IrqEnMode);
            handle.OnPrintOut(handle, "%5d", pIsrAttr[i]->u32IrqNum);
            handle.OnPrintOut(handle, "%10d", pIsrAttr[i]->u32VsyncCnt);
            handle.OnPrintOut(handle, "%14d", pIsrAttr[i]->u32FrameDoneCnt);
            handle.OnPrintOut(handle, "%9d\n", pIsrAttr[i]->u32FrameDropCnt);
        }
    }
    handle.OnPrintOut(handle, "-------------------------- End dump VPE dev %d info --------------------------------\n", u32DevId);

    return s32Ret;
}

static MI_S32 _MI_VPE_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_U32 u32ChnId = 0;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VPE_ChnRes_t *pstChnInfo = NULL;
    MI_S8 s8Pixel[MI_VPE_MAX_CHN_NUM * MI_VPE_MAX_PASS_NUM][20];
    MI_U8 u8PassId = 0;

    memset(s8Pixel, 0, sizeof(s8Pixel));
    MI_SYS_BUG_ON(5018, handle.OnPrintOut == NULL);

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump VPE CHN info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%8s%11s%8s%13s%10s%9s%21s%5s%10s%7s%12s%16s%15s%11s%9s\n", "ChnId", "status", "MaxWH", "bEnLdc", "ChnPortMode", "SensorId",
        "RunMode", "Crop", "Rot", "Gradient", "ActEn", "IspProMaxT", "MainSclProMaxT", "SubSclProMaxT", "3DNRLevel", "HdrMode");
    for (u32ChnId = 0; u32ChnId < MI_VPE_MAX_CHN_NUM; u32ChnId++)
    {
        pstChnInfo = &_stModRes.stDevRes.astChnRes[u32ChnId];
        if (pstChnInfo->bCreated == TRUE)
        {
            handle.OnPrintOut(handle, "%7d", u32ChnId);
            handle.OnPrintOut(handle, "%8s", pstChnInfo->eStatus == E_MI_VPE_CHANNEL_STATUS_INITED ? "Invalid" :
                pstChnInfo->eStatus == E_MI_VPE_CHANNEL_STATUS_START ? "Start" :
                pstChnInfo->eStatus == E_MI_VPE_CHANNEL_STATUS_STOP ? "Stop" :
                pstChnInfo->eStatus == E_MI_VPE_CHANNEL_STATUS_DESTROYED ? "Destroy" :
                pstChnInfo->eStatus == E_MI_VPE_CHANNEL_STATUS_NUM ? "NUM" : "ERROR");
            handle.OnPrintOut(handle, "%6dx%4d", pstChnInfo->stChnnAttr.u16MaxW, pstChnInfo->stChnnAttr.u16MaxH);
            handle.OnPrintOut(handle, "%8d", pstChnInfo->stLdcPassRes.bLdcCreat);
            handle.OnPrintOut(handle, "%13d", pstChnInfo->stChnnAttr.u32ChnPortMode);
            handle.OnPrintOut(handle, "%10d", pstChnInfo->stChnnAttr.eSensorBindId);
            handle.OnPrintOut(handle, "%9s", pstChnInfo->stChnnAttr.eRunningMode == E_MI_VPE_RUN_INVALID ? "Invalid" :
                pstChnInfo->stChnnAttr.eRunningMode == E_MI_VPE_RUN_DVR_MODE ? "DVR" :
                pstChnInfo->stChnnAttr.eRunningMode == E_MI_VPE_RUN_CAM_TOP_MODE ? "CAM_TOP" :
                pstChnInfo->stChnnAttr.eRunningMode == E_MI_VPE_RUN_CAM_BOTTOM_MODE ? "CAM_BOT" :
                pstChnInfo->stChnnAttr.eRunningMode == E_MI_VPE_RUN_CAM_MODE ? "CAM_FRA" :
                pstChnInfo->stChnnAttr.eRunningMode == E_MI_VPE_RUN_REALTIME_TOP_MODE ? "Real_TOP" :
                pstChnInfo->stChnnAttr.eRunningMode == E_MI_VPE_RUN_REALTIME_BOTTOM_MODE ? "Real_BOT" :
                pstChnInfo->stChnnAttr.eRunningMode == E_MI_VPE_RUN_REALTIME_MODE ? "RealTime" :
                pstChnInfo->stChnnAttr.eRunningMode == E_MI_VPE_RUNNING_MODE_MAX ? "MAX" : "ERROR");
            handle.OnPrintOut(handle, "(%4d,%4d,%4d,%4d)", pstChnInfo->stRealHWCrop.u16X, pstChnInfo->stRealHWCrop.u16Y, pstChnInfo->stRealHWCrop.u16Width,
                pstChnInfo->stRealHWCrop.u16Height);
            handle.OnPrintOut(handle, "%5d", pstChnInfo->eRealRotationType);
            handle.OnPrintOut(handle, "%10d", pstChnInfo->u32Gardient);
            handle.OnPrintOut(handle, "%7d", pstChnInfo->stSclRealPassRes.stIspPortRes.bActEn);
            handle.OnPrintOut(handle, "%12llu", pstChnInfo->stSclRealPassRes.u64IspProcessMaxTime);
            handle.OnPrintOut(handle, "%16llu", pstChnInfo->stSclRealPassRes.stSclRes.u64SclProcessMaxTime);
            handle.OnPrintOut(handle, "%15llu", pstChnInfo->stSclFramePassRes.stSclRes.u64SclProcessMaxTime);
            handle.OnPrintOut(handle, "%11d", pstChnInfo->stRealIspInputCfg.u323DNRLevel);
            handle.OnPrintOut(handle, "%9d\n", pstChnInfo->stRealIspInputCfg.eHDRMode);
        }
    }

    handle.OnPrintOut(handle, "\r\n %7s%8s%7s%11s%10s%10s%12s%11s%6s%10s\n", "ChnId", "passid", "bUsed", "InSize", "Inpixel", "InStride", "SclOutMode", "SclInSize", "Atom",
        "Atom0Cnt");
    for (u32ChnId = 0; u32ChnId < MI_VPE_MAX_CHN_NUM; u32ChnId++)
    {
        pstChnInfo = &_stModRes.stDevRes.astChnRes[u32ChnId];
        if (pstChnInfo->bCreated == TRUE)
        {
            for (u8PassId = 0; u8PassId < MI_VPE_MAX_PASS_NUM; u8PassId++)
            {
                if (u8PassId == MI_VPE_SCL_REAL_PASSID)
                {
                    handle.OnPrintOut(handle, "%7d", u32ChnId);
                    handle.OnPrintOut(handle, "%8d", u8PassId);
                    handle.OnPrintOut(handle, "%7d", pstChnInfo->stSclRealPassRes.stSclRes.bUsed);
                    handle.OnPrintOut(handle, "(%4dx%4d)", pstChnInfo->stRealIspInputCfg.u32Width, pstChnInfo->stRealIspInputCfg.u32Height);
                    TRANS_PIXEL_TOSTRING(pstChnInfo->stSclRealPassRes.stRealSrcWin.ePixelFormat, s8Pixel[u32ChnId * 3 + u8PassId]);
                    handle.OnPrintOut(handle, "%10s", s8Pixel[u32ChnId * 3 + u8PassId]);
                    handle.OnPrintOut(handle, "%10d", pstChnInfo->stSclRealPassRes.stRealSrcWin.u32Stride[0]);
                    handle.OnPrintOut(handle, "%12d", pstChnInfo->stSclRealPassRes.stSclRes.eSclOutPutMode);
                    handle.OnPrintOut(handle, "(%4dx%4d)", pstChnInfo->stSclRealPassRes.stSclRes.stSclInputCfg.u16Width,
                        pstChnInfo->stSclRealPassRes.stSclRes.stSclInputCfg.u16Height);
                    handle.OnPrintOut(handle, "%6d", CamOsAtomicRead(&pstChnInfo->stSclRealPassRes.stPassDebugInfo.stAtomTask));
                    handle.OnPrintOut(handle, "%10d\n", pstChnInfo->stSclRealPassRes.stPassDebugInfo.u32Atom0Cnt);
                }
                else if (u8PassId == MI_VPE_LDC_PASSID)
                {
                    handle.OnPrintOut(handle, "%7d", u32ChnId);
                    handle.OnPrintOut(handle, "%8d", u8PassId);
                    handle.OnPrintOut(handle, "%7d", pstChnInfo->stLdcPassRes.eLdcSkipMode == E_MI_SYS_PASS_SKIP_NONE);
                    handle.OnPrintOut(handle, "%60d\n", CamOsAtomicRead(&pstChnInfo->stLdcPassRes.stPassDebugInfo.stAtomTask));
                }
                else
                {
                    MI_VPE_SclFramePassRes_t *pstPassRes = &pstChnInfo->stSclFramePassRes;

                    handle.OnPrintOut(handle, "%7d", u32ChnId);
                    handle.OnPrintOut(handle, "%8d", u8PassId);
                    handle.OnPrintOut(handle, "%7d", pstPassRes->stSclRes.bUsed);
                    handle.OnPrintOut(handle, "(%4dx%4d)", pstPassRes->stRealSrcWin.u16Width, pstPassRes->stRealSrcWin.u16Height);
                    TRANS_PIXEL_TOSTRING(pstPassRes->stRealSrcWin.ePixelFormat, s8Pixel[u32ChnId * 3 + u8PassId]);
                    handle.OnPrintOut(handle, "%10s", s8Pixel[u32ChnId * 3 + u8PassId]);
                    handle.OnPrintOut(handle, "%10d", pstPassRes->stRealSrcWin.u32Stride[0]);
                    handle.OnPrintOut(handle, "%12d", pstPassRes->stSclRes.eSclOutPutMode);
                    handle.OnPrintOut(handle, "(%4dx%4d)", pstPassRes->stSclRes.stSclInputCfg.u16Width, pstPassRes->stSclRes.stSclInputCfg.u16Height);
                    handle.OnPrintOut(handle, "%6d", CamOsAtomicRead(&pstPassRes->stPassDebugInfo.stAtomTask));
                    handle.OnPrintOut(handle, "%10d\n", pstPassRes->stPassDebugInfo.u32Atom0Cnt);
                }
            }
        }
    }

    handle.OnPrintOut(handle, "\r\n %7s%8s%8s%8s%8s%9s%10s%8s%9s%11s\n", "ChnId", "passid", "PreCnt", "EnqCnt", "BarCnt", "checkin", "checkout", "DeqCnt", "DropCnt",
        "EnqOTNull");
    for (u32ChnId = 0; u32ChnId < MI_VPE_MAX_CHN_NUM; u32ChnId++)
    {
        pstChnInfo = &_stModRes.stDevRes.astChnRes[u32ChnId];
        if (pstChnInfo->bCreated == TRUE)
        {
            for (u8PassId = 0; u8PassId < MI_VPE_MAX_PASS_NUM; u8PassId++)
            {
                MI_VPE_PassDebugInfo_t *pstPassDbgInfo = u8PassId == MI_VPE_SCL_REAL_PASSID ? &pstChnInfo->stSclRealPassRes.stPassDebugInfo :
                                                         u8PassId == MI_VPE_LDC_PASSID ? &pstChnInfo->stLdcPassRes.stPassDebugInfo :
                                                         &pstChnInfo->stSclFramePassRes.stPassDebugInfo;

                handle.OnPrintOut(handle, "%7d", u32ChnId);
                handle.OnPrintOut(handle, "%8d", u8PassId);
                handle.OnPrintOut(handle, "%8llu", pstPassDbgInfo->stPrePareFuncDbg.u64Cnt);
                handle.OnPrintOut(handle, "%8llu", pstPassDbgInfo->stEnqueFuncDbg.u64Cnt);
                handle.OnPrintOut(handle, "%8llu", pstPassDbgInfo->stBarierFuncDbg.u64Cnt);
                handle.OnPrintOut(handle, "%9llu", pstPassDbgInfo->stCheckInCnt.u64Cnt);
                handle.OnPrintOut(handle, "%10llu", pstPassDbgInfo->stCheckOutCnt.u64Cnt);
                handle.OnPrintOut(handle, "%8llu", pstPassDbgInfo->stDequeFuncDbg.u64Cnt);
                handle.OnPrintOut(handle, "%9llu", pstPassDbgInfo->u64DropTaskCnt);
                handle.OnPrintOut(handle, "%11d\n", pstPassDbgInfo->u32EnqueOutTaskNullCnt);
            }
        }
    }
    handle.OnPrintOut(handle, "-------------------------- End dump VPE CHN info -------------------------------\n");

    return s32Ret;
}

static MI_S32 _MI_VPE_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    return MI_SUCCESS;
}

static MI_S32 _MI_VPE_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32ChnId = 0, u32OutPortId = 0;
    MI_VPE_PortRes_t *pstPortRes = NULL;
    MI_VPE_SclPortRes_t *pstSclPortInfo = NULL;
    MI_VPE_ISPPortRes_t *pstIspPortInfo = NULL;
    MI_VPE_PortDebugInfo_t *pstPortDebugInfo = NULL;
    MI_VPE_ChnRes_t *pstChnInfo = NULL;
    MI_BOOL bHaveLdcUse = FALSE;
    MI_S8 s8Pixel[MI_VPE_MAX_PASS_PORT_NUM][20];

    memset(s8Pixel, 0, sizeof(s8Pixel));
    MI_SYS_BUG_ON(5156, handle.OnPrintOut == NULL);

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump VPE OUTPUT PORT info -----------------------\n");
    handle.OnPrintOut(handle, "%7s%8s%8s%10s%8s%11s%12s%19s%9s%9s%11s%8s%8s%9s%11s%5s\n", "ChnId", "PortId", "passid", "bindtype", "Enable", "Pixel", "bMirr/flip",
        "PortCrop", "OutputW", "OutputH", "Histogram", "Stride", "GetCnt", "FailCnt", "FinishCnt", "fps");
    for (u32ChnId = 0; u32ChnId < MI_VPE_MAX_CHN_NUM; u32ChnId++)
    {
        pstChnInfo = &_stModRes.stDevRes.astChnRes[u32ChnId];
        for (u32OutPortId = 0; u32OutPortId < MI_VPE_MAX_PASS_PORT_NUM; u32OutPortId++)
        {
            pstPortRes = &pstChnInfo->stPortRes[u32OutPortId];
            if (pstChnInfo->bCreated == TRUE)
            {
                if (pstChnInfo->stLdcPassRes.bLdcCreat == TRUE)
                    bHaveLdcUse = TRUE;
                pstPortDebugInfo = pstPortRes->u8PassId == MI_VPE_SCL_REAL_PASSID ? &pstChnInfo->stSclRealPassRes.stPortDebugInfo[pstPortRes->u8PassPortId] :
                                   pstPortRes->u8PassId == MI_VPE_LDC_PASSID ? &pstChnInfo->stLdcPassRes.stPortDebugInfo :
                                   pstPortRes->u8PassId == MI_VPE_SCL_FRAME_PASSID ? &pstChnInfo->stSclFramePassRes.stPortDebugInfo[pstPortRes->u8PassPortId] :
                                   NULL;
                pstIspPortInfo = &pstChnInfo->stSclRealPassRes.stIspPortRes;
                handle.OnPrintOut(handle, "%7d", u32ChnId);
                handle.OnPrintOut(handle, "%8d", u32OutPortId);
                handle.OnPrintOut(handle, "%8d", pstPortRes->u8PassId);
                if (u32OutPortId == MI_VPE_SCLREALPASS_ISPPORTID)
                {
                    handle.OnPrintOut(handle, "%16d", pstIspPortInfo->bEnable);
                    TRANS_PIXEL_TOSTRING(pstIspPortInfo->ePixelFormat, s8Pixel[3]);
                    handle.OnPrintOut(handle, "%11s", s8Pixel[3]);
                    handle.OnPrintOut(handle, "%40d", pstIspPortInfo->stIspOutPortSize.u16Width);
                    handle.OnPrintOut(handle, "%9d", pstIspPortInfo->stIspOutPortSize.u16Height);
                    handle.OnPrintOut(handle, "%11d", pstChnInfo->u32QpHistogram[3]);
                }
                else
                {
                    _MI_VPE_GetSclPortRes(u32ChnId, u32OutPortId, &pstSclPortInfo);
                    handle.OnPrintOut(handle, "%8s", pstSclPortInfo->ePhySignalType == REALTIME_FRAME_DATA ? "Real" :
                        pstSclPortInfo->ePhySignalType == RINGBUF_FRAME_DATA ? "Ring" :
                        pstSclPortInfo->ePhySignalType == NORMAL_FRAME_DATA ? "Frame" : "ERROR");
                    handle.OnPrintOut(handle, "%8d", pstSclPortInfo->bEnable);
                    TRANS_PIXEL_TOSTRING(pstSclPortInfo->stRealPortMode.ePixelFormat, s8Pixel[u32OutPortId]);
                    handle.OnPrintOut(handle, "%11s", s8Pixel[u32OutPortId]);
                    handle.OnPrintOut(handle, "(%4d,%5d)", pstSclPortInfo->stRealPortMode.bMirror, pstSclPortInfo->stRealPortMode.bFlip);
                    handle.OnPrintOut(handle, "%4d,%4d,%4d,%4d", pstSclPortInfo->stRealPortCrop.u16X, pstSclPortInfo->stRealPortCrop.u16Y,
                        pstSclPortInfo->stRealPortCrop.u16Width, pstSclPortInfo->stRealPortCrop.u16Height);
                    handle.OnPrintOut(handle, "%9d", pstSclPortInfo->stRealPortMode.u16Width);
                    handle.OnPrintOut(handle, "%9d", pstSclPortInfo->stRealPortMode.u16Height);
                    handle.OnPrintOut(handle, "%11d", pstChnInfo->u32QpHistogram[u32OutPortId]);
                }
                handle.OnPrintOut(handle, "%8d", pstPortDebugInfo->u32OutbufStride);
                handle.OnPrintOut(handle, "%8llu", pstPortDebugInfo->u64GetOutputBufferCnt);
                handle.OnPrintOut(handle, "%9llu", pstPortDebugInfo->u64GetOutputBuffFailCnt);
                handle.OnPrintOut(handle, "%11llu", pstPortDebugInfo->u64FinishOutputBufferCnt);
                handle.OnPrintOut(handle, "%5d.%02d\n", pstPortDebugInfo->u8PortFps, pstPortDebugInfo->u8FloatFps);
            }
        }
    }
    handle.OnPrintOut(handle, "-------------------------- End dump VPE OUTPUT PORT info -------------------------\n");
    if (bHaveLdcUse == TRUE)
        mi_ldc_ShowProcfs(handle, u32DevId, pUsrData);

    return s32Ret;
}

static MI_S32 _MI_VPE_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_SYS_BUG_ON(5234, handle.OnPrintOut == NULL);

    handle.OnPrintOut(handle, "\r\n debugmutex       [/];\n");
    handle.OnPrintOut(handle, "\r\n setprecrop       [chnid, portid, X, Y, Width, Height];\n");
    handle.OnPrintOut(handle, "\r\n stopchnl         [chnid, ON/OFF];\n");
    handle.OnPrintOut(handle, "\r\n dumptaskfile     [chnid, Passid, Cnt, /path/, bOnlyDumpResChange, bdumpport];\n");
    handle.OnPrintOut(handle, "\r\n setatom          [passid AtomValue];\n");
    handle.OnPrintOut(handle, "\r\n setmirrorflip    [chnid, portid, bmirror, bflip];\n");
    handle.OnPrintOut(handle, "\r\n clearbuf         [chnid, passid portid bClearInput, bclearoutput];\n");
    handle.OnPrintOut(handle, "\r\n debuglv          [level](1:isp api,2:flow,4:check irq done) \n");
    handle.OnPrintOut(handle, "                      [chnid][passid][level] (1:check buffer,2:check loop,4:check frame pts,8:check fence done,16:check func time,32:check sidebandmsg)\n");
    handle.OnPrintOut(handle, "\r\n enableport       [chnid, portid, bEn];\n");
    handle.OnPrintOut(handle, "\r\n skipframe        [chnid, skipnum];\n");
    handle.OnPrintOut(handle, "\r\n protectport      [chnid passid portid clientid ben];\n");
    handle.OnPrintOut(handle, "                      clientid:isp:0x23, LDC:0x0e, scl(0,1,2):0x19, 0x1c, 0x1d\n");
    handle.OnPrintOut(handle, "\r\n setroation       [chnid, eRoation];\n");
    handle.OnPrintOut(handle, "\r\n checkcmdq        [ON/OFF];\n");
    handle.OnPrintOut(handle, "\r\n readfence        [chnid];\n");
    handle.OnPrintOut(handle, "\r\n dropfence        [/];\n");
    handle.OnPrintOut(handle, "\r\n previewpanel     [chnid passid portid ben];\n");
    handle.OnPrintOut(handle, "\r\n dumptablebin     [chnid viewid /path/];\n");
    handle.OnPrintOut(handle, "\r\n clearbindq       [chnid passid bclear];\n");
    handle.OnPrintOut(handle, "\r\n fpsth            [chnid passid portid fpsint fpsfloat];\n");
    handle.OnPrintOut(handle, "\r\n depth            [chnid passid portid userdepth totaldepth];\n");

    return MI_SUCCESS;
}

MI_S32 _MI_VPE_DebugMutexInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VPE_CHANNEL VpeChn = 0;
    MI_VPE_ChnRes_t *pstChnInfo = NULL;

    MI_SYS_BUG_ON(5270, handle.OnPrintOut == NULL);
    for (VpeChn = 0; VpeChn < MI_VPE_MAX_CHN_NUM; VpeChn++)
    {
        pstChnInfo = &_stModRes.stDevRes.astChnRes[VpeChn];
        if (pstChnInfo->bCreated == TRUE)
        {
            handle.OnPrintOut(handle, "chnid %d predown  function %s, line %d, time %llu\n", VpeChn, pstChnInfo->stChnMutexInfo[0].s8DownFunction,
                pstChnInfo->stChnMutexInfo[0].u32DownLine, pstChnInfo->stChnMutexInfo[0].u64DownTime);
            handle.OnPrintOut(handle, "chnid %d preup    function %s, line %d, time %llu\n", VpeChn, pstChnInfo->stChnMutexInfo[0].s8UpFunction,
                pstChnInfo->stChnMutexInfo[0].u32UpLine, pstChnInfo->stChnMutexInfo[0].u64UpTime);
            handle.OnPrintOut(handle, "chnid %d crudown  function %s, line %d, time %llu\n", VpeChn, pstChnInfo->stChnMutexInfo[1].s8DownFunction,
                pstChnInfo->stChnMutexInfo[1].u32DownLine, pstChnInfo->stChnMutexInfo[1].u64DownTime);
            handle.OnPrintOut(handle, "chnid %d cruup    function %s, line %d, time %llu\n", VpeChn, pstChnInfo->stChnMutexInfo[1].s8UpFunction,
                pstChnInfo->stChnMutexInfo[1].u32UpLine, pstChnInfo->stChnMutexInfo[1].u64UpTime);
        }
    }

    return s32Ret;
}

MI_S32 _MI_VPE_DebugSetPreCop(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_ERR_VPE_NOT_SUPPORT;
    MI_VPE_CHANNEL VpeChn = 0;
    MI_VPE_PORT VpePort = 0;
    MI_SYS_WindowRect_t VpePreCrop;
    MI_VPE_DevRes_t *pstDevInfo = (MI_VPE_DevRes_t *)pUsrData;
    MI_VPE_PortRes_t *pstPortInfo = NULL;
    MI_VPE_ChnRes_t *pstVpeChnRest = NULL;

    MI_SYS_BUG_ON(5302, pstDevInfo->u32MagicNumber != __MI_VPE_DEV_MAGIC__);
    MI_SYS_BUG_ON(5303, handle.OnPrintOut == NULL);
    if (argc >= 7)
    {
        VpeChn = (MI_U8)CamOsStrtoul((char *)argv[1], NULL, 10);
        VpePort = (MI_U8)CamOsStrtoul((char *)argv[2], NULL, 10);
        VpePreCrop.u16X = CamOsStrtoul((char *)argv[3], NULL, 10);
        VpePreCrop.u16Y = CamOsStrtoul((char *)argv[4], NULL, 10);
        VpePreCrop.u16Width = CamOsStrtoul((char *)argv[5], NULL, 10);
        VpePreCrop.u16Height = CamOsStrtoul((char *)argv[6], NULL, 10);
        if (VpeChn < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeChn].bCreated == TRUE && VpePort < MI_VPE_MAX_SCL_NUM)
        {
            pstVpeChnRest = &_stModRes.stDevRes.astChnRes[VpeChn];
            pstPortInfo = &pstVpeChnRest->stPortRes[VpePort];
            if (pstPortInfo->bEnable == TRUE)
            {
                MHalVpeSclPreCropConfig_t stSclPreCrop = {0};
                MI_VPE_SclRes_t *pstSclRest = pstPortInfo->u8PassId == MI_VPE_SCL_REAL_PASSID ? &pstVpeChnRest->stSclRealPassRes.stSclRes :
                                              &pstVpeChnRest->stSclFramePassRes.stSclRes;

                stSclPreCrop.enPort = VpePort;
                stSclPreCrop.stCropInfo.bCropEn = TRUE;
                stSclPreCrop.stCropInfo.stCropWin.u16X = VpePreCrop.u16X;
                stSclPreCrop.stCropInfo.stCropWin.u16Y = VpePreCrop.u16Y;
                stSclPreCrop.stCropInfo.stCropWin.u16Width = VpePreCrop.u16Width;
                stSclPreCrop.stCropInfo.stCropWin.u16Height = VpePreCrop.u16Height;
                MHalVpeSclPreCropConfig(pstSclRest->pSclCtx, &stSclPreCrop);
            }
            else
            {
                handle.OnPrintOut(handle, "ChanID %d port %d not enable\r\n", VpeChn, VpePort);
            }
            handle.OnPrintOut(handle, "ChanID %d port %d, precrop(%d,%d,%d,%d) \r\n", VpeChn, VpePort, VpePreCrop.u16X, VpePreCrop.u16Y, VpePreCrop.u16Width,
                VpePreCrop.u16Height);
            s32Ret = MI_SUCCESS;
        }
        else
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", VpeChn);
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "VPE set precrop, channel port pre-crop(x,y.width,heighys)\n");
    }

    return s32Ret;
}

MI_S32 _MI_VPE_DebugStopChnl(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_ERR_VPE_NOT_SUPPORT;
    MI_VPE_CHANNEL VpeChn = 0;
    MI_VPE_DevRes_t *pstDevInfo = (MI_VPE_DevRes_t *)pUsrData;

    MI_SYS_BUG_ON(5370, pstDevInfo->u32MagicNumber != __MI_VPE_DEV_MAGIC__);
    MI_SYS_BUG_ON(5371, handle.OnPrintOut == NULL);
    if (argc >= 3)
    {
        VpeChn = (MI_U8)CamOsStrtoul((char *)argv[1], NULL, 10);
        if (VpeChn < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeChn].bCreated == TRUE)
        {
            if (!strcmp((char *)argv[2], "ON"))
            {
                MI_VPE_IMPL_StopChannel(VpeChn);
            }
            else if (!strcmp((char *)argv[2], "OFF"))
            {
                MI_VPE_IMPL_StartChannel(VpeChn);
            }
            handle.OnPrintOut(handle, "Chn %d set stop %s \r\n", VpeChn, argv[2]);
            s32Ret = MI_SUCCESS;
        }
        else
        {
            handle.OnPrintOut(handle, "chn %d, not created \n", VpeChn);
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "VPE stop chn ON/OFF \n");
    }

    return s32Ret;
}

MI_S32 _MI_VPE_DumpTaskFile(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_ERR_VPE_NOT_SUPPORT;
    MI_VPE_CHANNEL VpeChn = 0;
    MI_U16 u16DumpTaskFileNum = 0;
    MI_VPE_ChnRes_t *pstChnInfo = NULL;
    MI_U8 u8PassId = 0;
    MI_VPE_PassDebugInfo_t *pstPassDebugInfo = NULL;
    MI_VPE_DevRes_t *pstDevInfo = (MI_VPE_DevRes_t *)pUsrData;

    MI_SYS_BUG_ON(5416, pstDevInfo->u32MagicNumber != __MI_VPE_DEV_MAGIC__);
    MI_SYS_BUG_ON(5417, handle.OnPrintOut == NULL);
    if (argc >= 5)
    {
        VpeChn = (MI_U8)CamOsStrtoul((char *)argv[1], NULL, 10);
        if (VpeChn < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeChn].bCreated == TRUE)
        {
            pstChnInfo = &_stModRes.stDevRes.astChnRes[VpeChn];
            u8PassId = CamOsStrtoul((char *)argv[2], NULL, 10);
            if (u8PassId >= MI_VPE_MAX_PASS_NUM)
            {
                handle.OnPrintOut(handle, "argv[2] passid  %d error[0~%d].\n", u8PassId, MI_VPE_MAX_PASS_NUM);
                return s32Ret;
            }
            pstPassDebugInfo = u8PassId == MI_VPE_SCL_REAL_PASSID ? &pstChnInfo->stSclRealPassRes.stPassDebugInfo :
                               u8PassId == MI_VPE_LDC_PASSID ? &pstChnInfo->stLdcPassRes.stPassDebugInfo :
                               &pstChnInfo->stSclFramePassRes.stPassDebugInfo;
            u16DumpTaskFileNum = CamOsStrtoul((char *)argv[3], NULL, 10);
            if (u16DumpTaskFileNum == 0 || u16DumpTaskFileNum == 0xffff)
            {
                handle.OnPrintOut(handle, "argv[2] is %d error[0~65535].\n", u16DumpTaskFileNum);
                return s32Ret;
            }
            pstPassDebugInfo->u16DumpTaskFileNum = u16DumpTaskFileNum;
            if (strlen((char *)argv[4]) > sizeof(pstChnInfo->s8FilePath))
            {
                handle.OnPrintOut(handle, "filepath %s lenth > %d.\n", argv[4], sizeof(pstChnInfo->s8FilePath));
            }
            else
            {
                strcpy((char *)pstChnInfo->s8FilePath, (char *)argv[4]);
            }
            if (argc > 5)
            {
                MI_U16 u16Value = CamOsStrtoul((char *)argv[5], NULL, 10);

                pstChnInfo->bOnlyDumpResChange = u16Value ? TRUE : FALSE;
                handle.OnPrintOut(handle, "bOnlyDumpResChange = %d\n", pstChnInfo->bOnlyDumpResChange);
            }
            if (argc > 6)
            {
                MI_S16 s16Value = CamOsStrtoul((char *)argv[6], NULL, 10);

                pstChnInfo->bDumpPort = s16Value;
                handle.OnPrintOut(handle, "bDumpPort = %d\n", pstChnInfo->bDumpPort);
            }
            handle.OnPrintOut(handle, "ChanID %d u16DumpTaskFileNum %d filepath %s \r\n", VpeChn, u16DumpTaskFileNum, pstChnInfo->s8FilePath);
            s32Ret = MI_SUCCESS;
        }
        else
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", VpeChn);
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "VPE DumpTaskFile chnid  num filepath.\n");
    }

    return s32Ret;
}

MI_S32 _MI_VPE_SetInitAtom(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_ERR_VPE_NOT_SUPPORT;
    MI_U8 u8InitAtomValue = 0;
    MI_U8 u8Passid = 0;
    MI_VPE_DevRes_t *pstDevRes = (MI_VPE_DevRes_t *)pUsrData;

    MI_SYS_BUG_ON(5504, pstDevRes->u32MagicNumber != __MI_VPE_DEV_MAGIC__);
    MI_SYS_BUG_ON(5505, handle.OnPrintOut == NULL);
    if (argc >= 3)
    {
        u8Passid = CamOsStrtoul((char *)argv[1], NULL, 10);
        if (u8Passid >= MI_VPE_MAX_PASS_NUM)
        {
            DBG_ERR(5517, "argv1 passid %d > maxpasscnt %d \n", u8Passid, MI_VPE_MAX_PASS_NUM);
            return s32Ret;
        }
        u8InitAtomValue = CamOsStrtoul((char *)argv[2], NULL, 10);
        pstDevRes->u8InitAtomValue[u8Passid] = u8InitAtomValue;
        s32Ret = MI_SUCCESS;
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
    }

    return s32Ret;
}

MI_S32 _MI_VPE_DebugSetPortMirrorFlip(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_ERR_VPE_NOT_SUPPORT;
    MI_VPE_CHANNEL VpeChn = 0;
    MI_VPE_PORT VpePort = 0;
    MI_BOOL bMirror = FALSE;
    MI_BOOL bFlip = FALSE;
    MI_VPE_DevRes_t *pstDevInfo = (MI_VPE_DevRes_t *)pUsrData;
    MI_VPE_ChnRes_t *pstChnInfo = NULL;
    MI_VPE_PortRes_t *pstPortInfo = NULL;

    MI_SYS_BUG_ON(5540, pstDevInfo->u32MagicNumber != __MI_VPE_DEV_MAGIC__);
    MI_SYS_BUG_ON(5541, handle.OnPrintOut == NULL);
    if (argc >= 5)
    {
        VpeChn = (MI_U8)CamOsStrtoul((char *)argv[1], NULL, 10);
        VpePort = (MI_U8)CamOsStrtoul((char *)argv[2], NULL, 10);
        bMirror = CamOsStrtoul((char *)argv[3], NULL, 10);
        bFlip = CamOsStrtoul((char *)argv[4], NULL, 10);
        if (VpeChn < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeChn].bCreated == TRUE && VpePort < MI_VPE_MAX_SCL_NUM)
        {
            pstChnInfo = &_stModRes.stDevRes.astChnRes[VpeChn];
            pstPortInfo = &pstChnInfo->stPortRes[VpePort];
            if (pstPortInfo->bEnable == TRUE)
            {
                MI_VPE_PortMode_t stPortMode;

                memset(&stPortMode, 0, sizeof(MI_VPE_PortMode_t));
                MI_VPE_IMPL_GetPortMode(VpeChn, VpePort, &stPortMode);
                stPortMode.bMirror = bMirror;
                stPortMode.bFlip = bFlip;
                MI_VPE_IMPL_SetPortMode(VpeChn, VpePort, &stPortMode);
            }
            else
            {
                handle.OnPrintOut(handle, "ChanID %d port %d not enable\r\n", VpeChn, VpePort);
            }
            handle.OnPrintOut(handle, "ChanID %d port %d, set Mirror %d, flip %d \r\n", VpeChn, VpePort, bMirror, bFlip);
            s32Ret = MI_SUCCESS;
        }
        else
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", VpeChn);
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "VPE set PortMirror flip, channel port bMirror bFlip\n");
    }

    return s32Ret;
}

MI_S32 _MI_VPE_DebugClearBuf(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_ERR_VPE_NOT_SUPPORT;
    MI_BOOL bClearInpuBuf = FALSE;
    MI_BOOL bClearOutpuBuf = FALSE;
    MI_VPE_CHANNEL VpeChn = 0;
    MI_U8 u8Passid = 0;
    MI_U8 u8PortId = 0;
    MI_VPE_DevRes_t *pstDevRes = (MI_VPE_DevRes_t *)pUsrData;
    MI_VPE_ChnRes_t *pstChnInfo = &_stModRes.stDevRes.astChnRes[VpeChn];

    MI_SYS_BUG_ON(5600, pstDevRes->u32MagicNumber != __MI_VPE_DEV_MAGIC__);
    MI_SYS_BUG_ON(5601, handle.OnPrintOut == NULL);
    if (argc >= 5)
    {
        if (VpeChn < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeChn].bCreated != TRUE)
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", VpeChn);
            return s32Ret;
        }
        VpeChn = (MI_U8)CamOsStrtoul((char *)argv[1], NULL, 10);
        u8Passid = CamOsStrtoul((char *)argv[2], NULL, 10);
        u8PortId = CamOsStrtoul((char *)argv[3], NULL, 10);
        bClearInpuBuf = CamOsStrtoul((char *)argv[4], NULL, 10);
        bClearOutpuBuf = CamOsStrtoul((char *)argv[5], NULL, 10);
        if (u8Passid == MI_VPE_SCL_REAL_PASSID && u8PortId < MI_VPE_MAX_PASS_PORT_NUM)
        {
            pstChnInfo->stSclRealPassRes.stPassDebugInfo.bClearInputBuffer = bClearInpuBuf;
        }
        else if (u8Passid == MI_VPE_LDC_PASSID)
        {
            pstChnInfo->stLdcPassRes.stPassDebugInfo.bClearInputBuffer = bClearInpuBuf;
            u8PortId = 0;
        }
        else if (u8Passid == MI_VPE_SCL_FRAME_PASSID && u8PortId < MI_VPE_MAX_SCL_NUM)
        {
            pstChnInfo->stSclFramePassRes.stPassDebugInfo.bClearInputBuffer = bClearInpuBuf;
        }
        else
        {
            handle.OnPrintOut(handle, "pass id %d > 2, port id %d err\r\n", u8Passid, u8PortId);
            return MI_SUCCESS;
        }
        mi_sys_SetOutputPortBufClearConf(pstDevRes->hMiDev, VpeChn, u8Passid, u8PortId, bClearOutpuBuf);
        s32Ret = MI_SUCCESS;
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
    }

    return s32Ret;
}

MI_S32 _MI_VPE_DebugLv(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_ERR_VPE_NOT_SUPPORT;
    MI_VPE_CHANNEL VpeChn = 0;
    MI_U8 u8Passid = 0;
    MI_VPE_DevRes_t *pstDevInfo = (MI_VPE_DevRes_t *)pUsrData;
    MI_VPE_ChnRes_t *pstChnInfo = NULL;
    MI_U32 logLv = 0;

    MI_SYS_BUG_ON(5659, pstDevInfo->u32MagicNumber != __MI_VPE_DEV_MAGIC__);
    MI_SYS_BUG_ON(5660, handle.OnPrintOut == NULL);
    if (argc >= 4)
    {
        VpeChn = CamOsStrtoul((char *)argv[1], NULL, 10);
        u8Passid = CamOsStrtoul((char *)argv[2], NULL, 10);
        logLv = CamOsStrtoul((char *)argv[3], NULL, 10);
        if (VpeChn >= MI_VPE_MAX_CHN_NUM || _stModRes.stDevRes.astChnRes[VpeChn].bCreated != TRUE)
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", VpeChn);
            return s32Ret;
        }
        pstChnInfo = &_stModRes.stDevRes.astChnRes[VpeChn];
        if (u8Passid == MI_VPE_SCL_REAL_PASSID)
        {
            pstChnInfo->stSclRealPassRes.stPassDebugInfo.u32Dbglev = logLv;
        }
        else if (u8Passid == MI_VPE_LDC_PASSID)
        {
            pstChnInfo->stLdcPassRes.stPassDebugInfo.u32Dbglev = logLv;
        }
        else if (u8Passid == MI_VPE_SCL_FRAME_PASSID)
        {
            pstChnInfo->stSclFramePassRes.stPassDebugInfo.u32Dbglev = logLv;
        }
        else
        {
            handle.OnPrintOut(handle, "pass id %d > 2\r\n", u8Passid);
        }
        handle.OnPrintOut(handle, "ChanID %d, pass %d set u32DbgLv %u \r\n", VpeChn, u8Passid, logLv);
        s32Ret = MI_SUCCESS;
    }
    else if (argc == 2)
    {
        pstDevInfo->u32Dbglev = CamOsStrtoul((char *)argv[1], NULL, 10);
        handle.OnPrintOut(handle, "Set Dev Dbg level %u \r\n", pstDevInfo->u32Dbglev);
        s32Ret = MI_SUCCESS;
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "VPE set loglevel: chn, loglevel \n");
    }

    return s32Ret;
}

MI_S32 _MI_VPE_DebugEnablePort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_ERR_VPE_NOT_SUPPORT;
    MI_VPE_CHANNEL VpeChn = 0;
    MI_VPE_PORT VpePort = 0;
    MI_U16 u16Enable = 0;
    MI_VPE_DevRes_t *pstDevInfo = (MI_VPE_DevRes_t *)pUsrData;

    MI_SYS_BUG_ON(5726, pstDevInfo->u32MagicNumber != __MI_VPE_DEV_MAGIC__);
    MI_SYS_BUG_ON(5727, handle.OnPrintOut == NULL);
    if (argc >= 4)
    {
        VpeChn = (MI_U8)CamOsStrtoul((char *)argv[1], NULL, 10);
        VpePort = (MI_U8)CamOsStrtoul((char *)argv[2], NULL, 10);
        u16Enable = CamOsStrtoul((char *)argv[3], NULL, 10);
        if (VpeChn < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeChn].bCreated == TRUE && VpePort < MI_VPE_MAX_PASS_PORT_NUM)
        {
            MI_VPE_PortRes_t *pstPortInfo = &_stModRes.stDevRes.astChnRes[VpeChn].stPortRes[VpePort];

            pstPortInfo->bEnable = u16Enable ? TRUE : FALSE;
            handle.OnPrintOut(handle, "ChanID %d port %d, enable %d \r\n", VpeChn, VpePort, pstPortInfo->bEnable);
            s32Ret = MI_SUCCESS;
        }
        else
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", VpeChn);
        }
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "VPE set portenable, channel port bEnable\n");
    }

    return s32Ret;
}

MI_S32 _MI_VPE_DebugSkipFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_ERR_VPE_NOT_SUPPORT;
    MI_VPE_CHANNEL VpeChn = 0;
    MI_U32 u32SkipFrameNum = 0;
    MI_VPE_DevRes_t *pstDevInfo = (MI_VPE_DevRes_t *)pUsrData;

    MI_SYS_BUG_ON(5768, pstDevInfo->u32MagicNumber != __MI_VPE_DEV_MAGIC__);
    MI_SYS_BUG_ON(5769, handle.OnPrintOut == NULL);
    if (argc >= 3)
    {
        VpeChn = (MI_U8)CamOsStrtoul((char *)argv[1], NULL, 10);
        u32SkipFrameNum = (MI_U8)CamOsStrtoul((char *)argv[2], NULL, 10);
        if (VpeChn < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeChn].bCreated != TRUE)
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", VpeChn);
            return s32Ret;
        }
        MI_VPE_IMPL_SkipFrame(VpeChn, u32SkipFrameNum);
        handle.OnPrintOut(handle, "ChanID %d skip Frame %d \r\n", VpeChn, u32SkipFrameNum);
        s32Ret = MI_SUCCESS;
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "VPE set portenable, channel port bEnable\n");
    }

    return s32Ret;
}

MI_S32 _MI_VPE_DebugSetProtectPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_ERR_VPE_NOT_SUPPORT;
    MI_VPE_DevRes_t *pstDevInfo = (MI_VPE_DevRes_t *)pUsrData;
    MI_VPE_ChnRes_t *pstChnInfo = NULL;
    MI_VPE_CHANNEL VpeChn = 0;
    MI_U8 u8PassId = 0;
    MI_U8 u8PortId = 0;
    MI_BOOL bProtect = FALSE;

    MI_SYS_BUG_ON(5805, pstDevInfo->u32MagicNumber != __MI_VPE_DEV_MAGIC__);
    MI_SYS_BUG_ON(5806, handle.OnPrintOut == NULL);
    if (argc >= 6)
    {
        VpeChn = (MI_U8)CamOsStrtoul((char *)argv[1], NULL, 10);
        if (VpeChn >= MI_VPE_MAX_CHN_NUM || _stModRes.stDevRes.astChnRes[VpeChn].bCreated != TRUE)
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", VpeChn);
            return s32Ret;
        }
        pstChnInfo = &_stModRes.stDevRes.astChnRes[VpeChn];
        u8PassId = CamOsStrtoul((char *)argv[2], NULL, 10);
        u8PortId = CamOsStrtoul((char *)argv[3], NULL, 10);
        bProtect = CamOsStrtoul((char *)argv[5], NULL, 10);
        if (u8PassId == MI_VPE_SCL_REAL_PASSID && u8PortId < MI_VPE_MAX_PASS_PORT_NUM)
        {
            strcpy(pstChnInfo->stSclRealPassRes.stPortDebugInfo[u8PortId].sIPClientId, (char *)argv[4]);
            pstChnInfo->stSclRealPassRes.stPortDebugInfo[u8PortId].bProcSetProtect = bProtect;
        }
        else if (u8PassId == MI_VPE_LDC_PASSID)
        {
            strcpy(pstChnInfo->stLdcPassRes.stPortDebugInfo.sIPClientId, (char *)argv[4]);
            pstChnInfo->stLdcPassRes.stPortDebugInfo.bProcSetProtect = bProtect;
        }
        else if (u8PassId == MI_VPE_SCL_FRAME_PASSID && u8PortId < MI_VPE_MAX_SCL_NUM)
        {
            strcpy(pstChnInfo->stSclFramePassRes.stPortDebugInfo[u8PortId].sIPClientId, (char *)argv[4]);
            pstChnInfo->stSclFramePassRes.stPortDebugInfo[u8PortId].bProcSetProtect = bProtect;
        }
        else
        {
            handle.OnPrintOut(handle, "pass id %d > 2, port id %d err\r\n", u8PassId, u8PortId);
        }
        handle.OnPrintOut(handle, "ProtectPort channel %d, pass %d, port %d, client %s, ben %d  \r\n", VpeChn, u8PassId, u8PortId, argv[4], bProtect);
        s32Ret = MI_SUCCESS;
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "VPE set ProtectPort, channel pass port clientid bEnable\n");
    }

    return s32Ret;
}

MI_S32 _MI_VPE_DebugSetPreviewByPanel(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U8 u8PortId = 0;
    MI_BOOL bEn = FALSE;
    MI_U8 VpeChn = 0;
    MI_U8 u8PassId = 0;

    VpeChn = CamOsStrtoul((char *)argv[1], NULL, 10);
    u8PassId = CamOsStrtoul((char *)argv[2], NULL, 10);
    u8PortId = CamOsStrtoul((char *)argv[3], NULL, 10);
    bEn = CamOsStrtoul((char *)argv[4], NULL, 10);
    handle.OnPrintOut(handle, "Only FPGA test USE.\n", VpeChn);

    return MI_SUCCESS;
}

MI_S32 _MI_VPE_ProcDumpLdcViewTableBin(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    return mi_Ldc_ProcDumpViewTableBin(handle, u32DevId, argc, argv, pUsrData);
}

MI_S32 _MI_VPE_ProcClearBindQ(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VPE_CHANNEL VpeChn = 0;
    MI_U8 u8Passid = 0;
    MI_VPE_ChnRes_t *pstChnInfo = NULL;
    MI_BOOL bClearBindQ = FALSE;

    MI_SYS_BUG_ON(5922, handle.OnPrintOut == NULL);
    if (argc >= 4)
    {
        VpeChn = CamOsStrtoul((char *)argv[1], NULL, 10);
        u8Passid = CamOsStrtoul((char *)argv[2], NULL, 10);
        bClearBindQ = CamOsStrtoul((char *)argv[3], NULL, 10);
        if (VpeChn < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeChn].bCreated == TRUE)
        {
            pstChnInfo = &_stModRes.stDevRes.astChnRes[VpeChn];
            if (u8Passid == MI_VPE_SCL_REAL_PASSID)
            {
                pstChnInfo->stSclRealPassRes.stPassDebugInfo.bClearBindQ = bClearBindQ;
            }
            else if (u8Passid == MI_VPE_LDC_PASSID)
            {
                pstChnInfo->stLdcPassRes.stPassDebugInfo.bClearBindQ = bClearBindQ;
            }
            else if (u8Passid == MI_VPE_SCL_FRAME_PASSID)
            {
                pstChnInfo->stSclFramePassRes.stPassDebugInfo.bClearBindQ = bClearBindQ;
            }
            else
            {
                handle.OnPrintOut(handle, "pass id %d > 2\r\n", u8Passid);
            }
        }
        else
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", VpeChn);
            return MI_ERR_VPE_NOT_SUPPORT;
        }
    }

    return MI_SUCCESS;
}

MI_S32 _MI_VPE_ProcSetFpsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VPE_CHANNEL VpeChn = 0;
    MI_U8 u8Passid = 0;
    MI_VPE_ChnRes_t *pstChnInfo = NULL;
    MI_VPE_PORT u8PortId = 0;
    MI_U8 u8FpsTh = 0;
    MI_U16 u16FpsFloatTh = 0;

    MI_SYS_BUG_ON(5970, handle.OnPrintOut == NULL);
    if (argc >= 6)
    {
        VpeChn = CamOsStrtoul((char *)argv[1], NULL, 10);
        u8Passid = CamOsStrtoul((char *)argv[2], NULL, 10);
        u8PortId = (MI_U8)CamOsStrtoul((char *)argv[3], NULL, 10);
        u8FpsTh = CamOsStrtoul((char *)argv[4], NULL, 10);
        u16FpsFloatTh = (MI_U8)CamOsStrtoul((char *)argv[5], NULL, 10);
        if (VpeChn < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeChn].bCreated == TRUE)
        {
            pstChnInfo = &_stModRes.stDevRes.astChnRes[VpeChn];
            if (u8Passid == MI_VPE_SCL_REAL_PASSID && u8PortId < 5)
            {
                pstChnInfo->stSclRealPassRes.stPortDebugInfo[u8PortId].u8FpsTh = u8FpsTh;
                pstChnInfo->stSclRealPassRes.stPortDebugInfo[u8PortId].u16FpsFloatTh = u16FpsFloatTh;
            }
            else if (u8Passid == MI_VPE_LDC_PASSID)
            {
                pstChnInfo->stLdcPassRes.stPortDebugInfo.u8FpsTh = u8FpsTh;
                pstChnInfo->stLdcPassRes.stPortDebugInfo.u16FpsFloatTh = u16FpsFloatTh;
            }
            else if (u8Passid == MI_VPE_SCL_FRAME_PASSID && u8PortId < MI_VPE_MAX_PASS_PORT_NUM)
            {
                pstChnInfo->stSclFramePassRes.stPortDebugInfo[u8PortId].u8FpsTh = u8FpsTh;
                pstChnInfo->stSclFramePassRes.stPortDebugInfo[u8PortId].u16FpsFloatTh = u16FpsFloatTh;
            }
            else
            {
                handle.OnPrintOut(handle, "pass id %d > 2\r\n", u8Passid);
            }
        }
        else
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", VpeChn);
            return MI_ERR_VPE_NOT_SUPPORT;
        }
    }

    return MI_SUCCESS;
}

MI_S32 _MI_VPE_ProcSetPortDepth(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VPE_CHANNEL VpeChn = 0;
    MI_U8 u8Passid = 0;
    MI_VPE_PORT u8PortId = 0;
    MI_U16 u16UserDepth = 0;
    MI_U16 u16TotalDetph = 0;
    MI_SYS_ChnPort_t stChnPort;

    memset(&stChnPort, 0, sizeof(MI_SYS_ChnPort_t));
    MI_SYS_BUG_ON(6024, handle.OnPrintOut == NULL);
    if (argc >= 6)
    {
        VpeChn = CamOsStrtoul((char *)argv[1], NULL, 10);
        u8Passid = CamOsStrtoul((char *)argv[2], NULL, 10);
        u8PortId = (MI_U8)CamOsStrtoul((char *)argv[3], NULL, 10);
        u16UserDepth = (MI_U8)CamOsStrtoul((char *)argv[4], NULL, 10);
        u16TotalDetph = (MI_U8)CamOsStrtoul((char *)argv[5], NULL, 10);
        if (VpeChn < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeChn].bCreated == TRUE && u8PortId < MI_VPE_MAX_PASS_PORT_NUM)
        {
            stChnPort.eModId = E_MI_MODULE_ID_VPE;
            stChnPort.u32DevId = 0;
            stChnPort.u32ChnId = VpeChn;
            stChnPort.u32PortId = u8PortId;
            mi_sys_SetChnOutputPortDepth(&stChnPort, u16UserDepth, u16TotalDetph);
            handle.OnPrintOut(handle, "channelID[%d] pass%d Port[%d] setdepth(%d, %d).\n", VpeChn, u8Passid, u8PortId, u16UserDepth, u16TotalDetph);
        }
        else
        {
            handle.OnPrintOut(handle, "channelID[%d] Port[%d] is not Supported or not Create.\n", VpeChn, u8PortId);
            return MI_ERR_VPE_NOT_SUPPORT;
        }
    }

    return MI_SUCCESS;
}

MI_S32 mi_Vpe_HalGetMode(MI_VPE_ChnRes_t *pstChnnInfo)
{
    MHalVpeTopInputMode_e eMhalRunMode = E_MHAL_VPE_INPUT_MODE_INVALID;

    switch (pstChnnInfo->stChnnAttr.eRunningMode)
    {
        case E_MI_VPE_RUN_DVR_MODE:
            eMhalRunMode = E_MHAL_VPE_INPUT_MODE_FRAMEBUF_DVR_MODE;
            break;
        case E_MI_VPE_RUN_CAM_MODE:
        case E_MI_VPE_RUN_REALTIME_BOTTOM_MODE:
            eMhalRunMode = E_MHAL_VPE_INPUT_MODE_FRAMEBUF_CAM_MODE;
            break;
        case E_MI_VPE_RUN_REALTIME_TOP_MODE:
        case E_MI_VPE_RUN_REALTIME_MODE:
            eMhalRunMode = E_MHAL_VPE_INPUT_MODE_REALTIME_CAM_MODE;
            break;
        default:
            DBG_ERR(6086, "running mode %d err\n", pstChnnInfo->stChnnAttr.eRunningMode);
            break;
    }
    pstChnnInfo->stRealIspInputCfg.eInput = eMhalRunMode;

    return MI_SUCCESS;
}

MI_S32 mi_vpe_earlyInitDevParam(char *cmd, char (*Param)[128])
{
    MI_U8 i = 0;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    if (!strcmp(cmd, "help"))
    {
        MI_COMMON_Print("\r\n encmdq        [enPass0cmdq] [enPass1cmdq] [enPass2cmdq]\n");
        MI_COMMON_Print("\r\n debuglv       [level](1:isp api,2:flow,4:check irq done)\n");
        MI_COMMON_Print("\r\n scllevel      [levell] (1:l level,2:2level)\n");
        MI_COMMON_Print("\r\n sclrdmapixel  [pixel] 0(yuv422 yuyv)/11(yuv420sp)/10(yuv422sp)\n");
        MI_COMMON_Print("\r\n protectbuff   [buffname, clientid, bProtect]\n");
        MI_COMMON_Print("\r\n halscldbg     [level](f7/ff, ff print irq)\n");
        MI_COMMON_Print("\r\n halispdbg     [level](0/1)\n");
        MI_COMMON_Print("\r\n FBC           [off/on](0/1)\n");
        MI_COMMON_Print("\r\n inputalign    [chnid passid widthAlign heightAlign]\n");
    }

    if (!strcmp(cmd, "encmdq"))
    {
        for (i = 0; i < MI_VPE_MAX_PASS_NUM; i++)
        {
            pstDevRes->bPassUseCmdq[i] = CamOsStrtoul(Param[i], NULL, 10);
            MI_COMMON_Print("pass%d, cmdq en %d \n", i, pstDevRes->bPassUseCmdq[i]);
        }
    }

    if (!strcmp(cmd, "debuglv"))
    {
        pstDevRes->u32Dbglev = CamOsStrtoul(Param[0], NULL, 10);
        MI_COMMON_Print("Set Device Debug level %d \n", pstDevRes->u32Dbglev);
    }

    if (!strcmp(cmd, "scllevel"))
    {
        if (CamOsStrtoul(Param[0], NULL, 10) == 1)
        {
            pstDevRes->eSclLevelMode = E_MHAL_SCL_OUTPUT_MODE_SCALING_1LEVEL_NONE_MODE;
        }
        else if (CamOsStrtoul(Param[0], NULL, 10) == 2)
        {
            pstDevRes->eSclLevelMode = E_MHAL_SCL_OUTPUT_MODE_SCALING_2LEVEL_MODE;
        }
        else
        {
            MI_COMMON_Print("param err, only support 1(1 level)/2(2 level) \n");
        }
        MI_COMMON_Print("Set Scl level %d \n", pstDevRes->eSclLevelMode);
    }

    if (!strcmp(cmd, "sclrdmapixel"))
    {
        pstDevRes->bDebugSclRdmaPixel = TRUE;
        if (CamOsStrtoul(Param[0], NULL, 10) == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
        {
            pstDevRes->eDebugSclRdmaPixel = E_MI_SYS_PIXEL_FRAME_YUV422_YUYV;
        }
        else if (CamOsStrtoul(Param[0], NULL, 10) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
        {
            pstDevRes->eDebugSclRdmaPixel = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
        }
        else if (CamOsStrtoul(Param[0], NULL, 10) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422)
        {
            pstDevRes->eDebugSclRdmaPixel = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422;
        }
        else
        {
            pstDevRes->bDebugSclRdmaPixel = FALSE;
            MI_COMMON_Print("param err, only support 0(yuv422 yuyv)/11(yuv420 nv12)/10(yuv422sp) \n");
        }
        MI_COMMON_Print("Set Scl rdmapixel %d \n", pstDevRes->bDebugSclRdmaPixel);
    }

    if (!strcmp(cmd, "protectbuff"))
    {
        if (strlen(Param[0]) <= sizeof(pstDevRes->s8ProtectBuffName) && strlen(Param[1]) <= sizeof(pstDevRes->s8IPClientId))
        {
            strcpy((char *)pstDevRes->s8ProtectBuffName, Param[0]);
            strcpy(pstDevRes->s8IPClientId, Param[1]);
        }
        else
        {
            MI_COMMON_Print("param[0] %s size %d, param[1] %s size %d err\n", Param[0], sizeof(pstDevRes->s8ProtectBuffName), Param[1],
                            sizeof(pstDevRes->s8IPClientId));
        }
        pstDevRes->bProtectBuff = CamOsStrtoul(Param[2], NULL, 10);
        MI_COMMON_Print("protect buffer name %s, client %d, en %d \n", pstDevRes->s8ProtectBuffName, pstDevRes->s8IPClientId,
                        pstDevRes->bProtectBuff);
    }

    if (!strcmp(cmd, "halscldbg"))
    {
        pstDevRes->u16HalSclDbgLevel = CamOsStrtoul(Param[0], NULL, 16);
        MI_COMMON_Print("Set Mhal Scl Debug level %d \n", pstDevRes->u16HalSclDbgLevel);
        MHalVpeSclDbgLevel(&pstDevRes->u16HalSclDbgLevel);
    }

    if (!strcmp(cmd, "halispdbg"))
    {
        pstDevRes->u16HalIspDbgLevel = CamOsStrtoul(Param[0], NULL, 16);
        MI_COMMON_Print("Set Mhal Isp Debug level %d \n", pstDevRes->u16HalIspDbgLevel);
        MHalVpeIspDbgLevel(&pstDevRes->u16HalIspDbgLevel);
    }

    if (!strcmp(cmd, "FBC"))
    {
        pstDevRes->bFBCMode = CamOsStrtoul(Param[0], NULL, 10);
        MI_COMMON_Print("Set FBC Mode %d \n", pstDevRes->bFBCMode);
    }

    if (!strcmp(cmd, "inputalign"))
    {
        MI_U16 u16ChnId = CamOsStrtoul(Param[0], NULL, 10);
        MI_U16 u16PassId = CamOsStrtoul(Param[1], NULL, 10);
        MI_VPE_ChnRes_t *pstVpeChnRes = &pstDevRes->astChnRes[u16ChnId];
        MI_U16 u16WidthAlign = CamOsStrtoul(Param[2], NULL, 10);
        MI_U16 u16HeightAlign = CamOsStrtoul(Param[3], NULL, 10);

        if (u16PassId == MI_VPE_SCL_REAL_PASSID)
        {
            pstVpeChnRes->stSclRealPassRes.stPassDebugInfo.stInputAlign.u16BufHAlignment = u16WidthAlign;
            pstVpeChnRes->stSclRealPassRes.stPassDebugInfo.stInputAlign.u16BufVAlignment = u16HeightAlign;
            pstVpeChnRes->stSclRealPassRes.stPassDebugInfo.bDebugInputAlign = TRUE;
        }
        else if (u16PassId == MI_VPE_LDC_PASSID)
        {
            pstVpeChnRes->stLdcPassRes.stPassDebugInfo.stInputAlign.u16BufHAlignment = u16WidthAlign;
            pstVpeChnRes->stLdcPassRes.stPassDebugInfo.stInputAlign.u16BufVAlignment = u16HeightAlign;
            pstVpeChnRes->stLdcPassRes.stPassDebugInfo.bDebugInputAlign = TRUE;
        }
        else if (u16PassId == MI_VPE_SCL_FRAME_PASSID)
        {
            pstVpeChnRes->stSclFramePassRes.stPassDebugInfo.stInputAlign.u16BufHAlignment = u16WidthAlign;
            pstVpeChnRes->stSclFramePassRes.stPassDebugInfo.stInputAlign.u16BufVAlignment = u16HeightAlign;
            pstVpeChnRes->stSclFramePassRes.stPassDebugInfo.bDebugInputAlign = TRUE;
        }
        MI_COMMON_Print("Set input align chn %d, pass %d, W align %d, H align %d \n", u16ChnId, u16PassId, u16WidthAlign, u16HeightAlign);
    }

    return MI_SUCCESS;
}

static int _MI_VEP_DumpTaskThread(void *param)
{
    struct CamOsListHead_t *pos, *n;
    MI_VPE_DevRes_t *pstDevRest = &_stModRes.stDevRes;

    while (CamOsThreadShouldStop() != CAM_OS_OK)
    {
        if (!CAM_OS_LIST_EMPTY(&gDumpTaskList))
        {
            CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &gDumpTaskList)
            {
                mi_vpe_DumpTaskList_t *pstDumpTaskList = NULL;
                MI_U8 *pBuffer = NULL;

                pstDumpTaskList = CAM_OS_CONTAINER_OF(pos, mi_vpe_DumpTaskList_t, stDumpTaskList);
                pBuffer = mi_sys_Vmap(pstDumpTaskList->phyBuffAddr, pstDumpTaskList->u32BufSize, FALSE);
                _mi_vpe_DebugWriteFile(pstDumpTaskList->FileName, pBuffer, pstDumpTaskList->u32BufSize, 0);
                mi_sys_UnVmap(pBuffer);
                CamOsTsemDown(&pstDevRest->stDumpTask_semlock);
                CAM_OS_LIST_DEL(&pstDumpTaskList->stDumpTaskList);
                CamOsTsemUp(&pstDevRest->stDumpTask_semlock);
                _MI_VPE_IMPL_MiSysFree(pstDumpTaskList->phyBuffAddr);
                CamOsMemRelease(pstDumpTaskList);
            }
        }
        CamOsMsSleep(100);
    }

    if (!CAM_OS_LIST_EMPTY(&gDumpTaskList))
    {
        CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &gDumpTaskList)
        {
            mi_vpe_DumpTaskList_t *pstDumpTaskList = CAM_OS_CONTAINER_OF(pos, mi_vpe_DumpTaskList_t, stDumpTaskList);

            CAM_OS_LIST_DEL(&pstDumpTaskList->stDumpTaskList);
            _MI_VPE_IMPL_MiSysFree(pstDumpTaskList->phyBuffAddr);
            CamOsMemRelease(pstDumpTaskList);
        }
    }

    return 0;
}

static MI_S32 _MI_VPE_CreateDevice(MI_U8 u8DevId)
{
    mi_sys_ModuleDevInfo_t stModInfo;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MHalAllocPhyMem_t stAlloc;
    MI_S32 s32Ret = MI_ERR_VPE_NULL_PTR;
    int i = 0;
    CamOsThreadAttrb_t stAttr;
    mi_sys_ModuleDevProcfsOps_t stModuleProcfsOps;

    DBG_ENTER(6303, "");
    if (pstDevRes->u8InitCnt++)
    {
        DBG_WRN(6308, "Already Initialized\n");
        return MI_SUCCESS;
    }
    pstDevRes->eCurrChipIdx = mi_sys_GetPlatFormIdx();
    pstDevRes->u8DevId = u8DevId;
    MI_COMMON_Print("chipidx %d \n", pstDevRes->eCurrChipIdx);
    if (pstDevRes->bDebugSclRdmaPixel == FALSE)
    {
        if (pstDevRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6E)
        {
            MI_U32 u32ChipRevision = CamOsChipRevision();

            MI_COMMON_Print("chipRevision %d \n", u32ChipRevision);
            pstDevRes->eSclRdmaPixel = u32ChipRevision == 2 ? E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 : E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422;
        }
    }
    else
    {
        pstDevRes->eSclRdmaPixel = pstDevRes->eDebugSclRdmaPixel;
    }

    memset(&stModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    stModInfo.eModuleId = E_MI_MODULE_ID_VPE;
    stModInfo.u32DevId = u8DevId;
    stModInfo.u32DevInputPortNum = 1;
    stModInfo.u32DevOutputPortNum = 4;
    stModInfo.u32DevChnNum = MI_VPE_MAX_CHN_NUM;
    stModInfo.u32DevPassNum = MI_VPE_MAX_PASS_NUM;
    stModInfo.u32ThreadPriority = thread_priority;
    stModInfo.astModuleDevOps.onGetInterBindInputPortPassId = _MI_VPE_Module_onGetInterBindInputPortPassId;
    stModInfo.astModuleDevOps.onGetInterBindOutputPortPassId = _MI_VPE_ModuleonGetInterBindOutputPortPassId;
    for (i = 0; i < MI_VPE_MAX_PASS_NUM; i++)
    {
        memcpy(&stModInfo.astDevPassOps[i], &_astAllPassInfo[i], sizeof(mi_sys_DevPassOpsInfo_t));
        stModInfo.astDevPassOps[i].force_accept_multi_inputtsk_count = 6;
        if (pstDevRes->bPassUseCmdq[i] == TRUE)
        {
            stModInfo.astDevPassOps[i].reject_cmdq = 0;
            if (i == MI_VPE_SCL_REAL_PASSID)
            {
                if (pstDevRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6E)
                    stModInfo.astDevPassOps[i].u32CmdqBufSize = 0x10000;
                else
                    stModInfo.astDevPassOps[i].u32CmdqBufSize = 0x8000;
            }
            else if (i == MI_VPE_LDC_PASSID)
                stModInfo.astDevPassOps[i].u32CmdqBufSize = LDCCMDQSIZE;
            else
                stModInfo.astDevPassOps[i].u32CmdqBufSize = 0xf000;
        }
        else
        {
            stModInfo.astDevPassOps[i].reject_cmdq = 1;
        }
    }
    stModInfo.astDevPassOps[MI_VPE_LDC_PASSID].u16InputTaskTimeoutMS = 33;

    memset(&stModuleProcfsOps, 0, sizeof(mi_sys_ModuleDevProcfsOps_t));
    stModuleProcfsOps.OnDumpDevAttr = _MI_VPE_OnDumpDevAttr;
    stModuleProcfsOps.OnDumpChannelAttr = _MI_VPE_OnDumpChannelAttr;
    stModuleProcfsOps.OnDumpInputPortAttr = _MI_VPE_OnDumpInputPortAttr;
    stModuleProcfsOps.OnDumpOutPortAttr = _MI_VPE_OnDumpOutPortAttr;
    stModuleProcfsOps.OnHelp = _MI_VPE_OnHelp;

    pstDevRes->hMiDev = mi_sys_RegisterDev(&stModInfo, pstDevRes, &stModuleProcfsOps, MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
    if (pstDevRes->hMiDev == NULL)
    {
        s32Ret = MI_ERR_VPE_NOTREADY;
        DBG_ERR(6406, "Fail to register dev[%d].", u8DevId);
    }
    pstDevRes->u32MagicNumber = __MI_VPE_DEV_MAGIC__;

    mi_sys_RegistCommand("debugmutex", 0, _MI_VPE_DebugMutexInfo, pstDevRes->hMiDev);
    mi_sys_RegistCommand("setprecrop", 6, _MI_VPE_DebugSetPreCop, pstDevRes->hMiDev);
    mi_sys_RegistCommand("stopchnl", 2, _MI_VPE_DebugStopChnl, pstDevRes->hMiDev);
    mi_sys_RegistCommand("dumptaskfile", 6, _MI_VPE_DumpTaskFile, pstDevRes->hMiDev);
    mi_sys_RegistCommand("setatom", 2, _MI_VPE_SetInitAtom, pstDevRes->hMiDev);
    mi_sys_RegistCommand("setmirrorflip", 4, _MI_VPE_DebugSetPortMirrorFlip, pstDevRes->hMiDev);
    mi_sys_RegistCommand("clearbuf", 5, _MI_VPE_DebugClearBuf, pstDevRes->hMiDev);
    mi_sys_RegistCommand("debuglv", 3, _MI_VPE_DebugLv, pstDevRes->hMiDev);
    mi_sys_RegistCommand("enableport", 3, _MI_VPE_DebugEnablePort, pstDevRes->hMiDev);
    mi_sys_RegistCommand("skipframe", 2, _MI_VPE_DebugSkipFrame, pstDevRes->hMiDev);
    mi_sys_RegistCommand("protectport", 5, _MI_VPE_DebugSetProtectPort, pstDevRes->hMiDev);
    mi_sys_RegistCommand("previewpanel", 4, _MI_VPE_DebugSetPreviewByPanel, pstDevRes->hMiDev);
    mi_sys_RegistCommand("dumptablebin", 3, _MI_VPE_ProcDumpLdcViewTableBin, pstDevRes->hMiDev);
    mi_sys_RegistCommand("clearbindq", 3, _MI_VPE_ProcClearBindQ, pstDevRes->hMiDev);
    mi_sys_RegistCommand("fpsth", 5, _MI_VPE_ProcSetFpsThreshold, pstDevRes->hMiDev);
    mi_sys_RegistCommand("depth", 5, _MI_VPE_ProcSetPortDepth, pstDevRes->hMiDev);

    memset(&stAlloc, 0, sizeof(MHalAllocPhyMem_t));
    stAlloc.alloc = _MI_VPE_IMPL_MiSysAlloc;
    stAlloc.free = _MI_VPE_IMPL_MiSysFree;
    stAlloc.map = _MI_VPE_IMPL_MiSysMap;
    stAlloc.unmap = _MI_VPE_IMPL_MiSysUnMap;
    stAlloc.flush_cache = _MI_VPE_IMPL_MiSysFlashCache;
    DBG_KMSG(6437, "show  MHalVpeInit:  \n");
    if (MHalVpeInit(&stAlloc, NULL) == FALSE)
        goto EXIT;
    if (MHalVpeIspInit() == FALSE)
        goto EXIT;

    for (i = 0; i < MI_VPE_MAX_CHN_NUM; i++)
    {
        CamOsTsemInit(&pstDevRes->stSetIspDataMutex[i], 1);
        CamOsTsemInit(&pstDevRes->stGetIspDataMutex[i], 1);
        CamOsRwsemInit(&stChnnMutex[i]);
    }
    CamOsTsemInit(&g_mi_vpe_isp_param_hash_semphore, 1);
    CamOsTcondInit(&pstDevRes->stIspWaitDone);
    CamOsMemCacheCreate(&pstDevRes->stTaskInfoMemCach, "mi_vpe_taskinfo", sizeof(mi_vpe_TaskDebugInfo_t), 1);
    CamOsTsemInit(&pstDevRes->stDumpTask_semlock, 1);
    for (i = 0; i < 2; i++)
    {
        CamOsSpinInit(&pstDevRes->stCallBackList[i].stCBSpinLock);
        CAM_OS_INIT_LIST_HEAD(&pstDevRes->stCallBackList[i].stCBListHead);
    }

    memset(&stAttr, 0, sizeof(CamOsThreadAttrb_t));
    stAttr.szName = "VEP_DumpTaskThread";
    stAttr.nPriority = 30;
    stAttr.nStackSize = 1024;
    if (CamOsThreadCreate(&pstDevRes->hDumptaskThread, &stAttr, (void *)_MI_VEP_DumpTaskThread, NULL) != CAM_OS_OK)
        DBG_ERR(6482, "Fail to create dumptask Thread.\n");

    pstDevRes->stMainSclIsr.u32IrqEnMode = 0xa0;
    pstDevRes->stMainSclIsr.u32IrqOffMode = 0;
    pstDevRes->stSubSclIsr.u32IrqEnMode = 0x120;
    pstDevRes->stSubSclIsr.u32IrqOffMode = 0x1000;
    if (pstDevRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6E)
        pstDevRes->stIspIsr.u32IrqEnMode = 1;
    else
        pstDevRes->stIspIsr.u32IrqEnMode = 2;
    pstDevRes->stIspIsr.u32IrqOffMode = pstDevRes->stIspIsr.u32IrqEnMode;
    {
        MI_U8 u8Ret = 0;

        u8Ret |= MHalVpeSclGetIrqNum(&pstDevRes->stMainSclIsr.u32IrqNum, pstDevRes->stMainSclIsr.u32IrqEnMode);
        u8Ret |= MHalVpeSclGetIrqNum(&pstDevRes->stSubSclIsr.u32IrqNum, pstDevRes->stSubSclIsr.u32IrqEnMode);
        u8Ret |= MHalVpeIspGetIrqNum(&pstDevRes->stIspIsr.u32IrqNum);
        DBG_KMSG(6502, "Main SclIrq Num %d, Sub SclIrq Num %d ispirqnum %d \n", pstDevRes->stMainSclIsr.u32IrqNum, pstDevRes->stSubSclIsr.u32IrqNum, pstDevRes->stIspIsr.u32IrqNum);
        if (u8Ret == 0)
        {
            DBG_WRN(6506, "Fail to get irq.\n");
            pstDevRes->bSupportIrq = FALSE;
        }
        else
        {
            pstDevRes->bSupportIrq = TRUE;
        }
    }
    if (pstDevRes->bSupportIrq == TRUE)
    {
        if (CamOsIrqRequest(pstDevRes->stMainSclIsr.u32IrqNum, _MI_VPE_MainSclIsr, "VPE-MainSclIRQ", pstDevRes) < 0)
            DBG_ERR(6518, "Fail to request_irq: %d.\n", pstDevRes->stMainSclIsr.u32IrqNum);
        if (CamOsIrqRequest(pstDevRes->stIspIsr.u32IrqNum, _MI_VPE_IspIsr, "VPE-IspIRQ", pstDevRes) < 0)
            DBG_ERR(6529, "Fail to request_irq: %d.\n", pstDevRes->stIspIsr.u32IrqNum);
    }
    DBG_EXIT(6533, "");

    return MI_SUCCESS;

EXIT:
    MI_VPE_EXEC_FUNC(6537, MHalVpeIspDeInit());
    MI_VPE_EXEC_FUNC(6538, MHalVpeDeInit());

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_Init(void)
{
    mi_sys_RecodeTimeStamp(6546, "MI_VPE_IMPL_Init");
    _MI_VPE_CreateDevice(0);

    return MI_SUCCESS;
}

static MI_S32 _MI_VPE_DestroyDevice(MI_U8 u8DevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    if (pstDevRes->phyPreviewBuff)
        _MI_VPE_IMPL_MiSysFree(pstDevRes->phyPreviewBuff);
    if (pstDevRes->bSupportIrq == TRUE)
    {
        CamOsIrqFree(pstDevRes->stMainSclIsr.u32IrqNum, pstDevRes);
        CamOsIrqFree(pstDevRes->stIspIsr.u32IrqNum, pstDevRes);
    }
    DBG_KMSG(6572, "MHalDeInit \n");
    MI_VPE_EXEC_FUNC(6573, MHalVpeIspDeInit());
    MI_VPE_EXEC_FUNC(6574, MHalVpeDeInit());
    CamOsThreadStop(pstDevRes->hDumptaskThread);
    CamOsMemCacheDestroy(&pstDevRes->stTaskInfoMemCach);
    CamOsTsemDeinit(&pstDevRes->stDumpTask_semlock);
    CamOsTcondDeinit(&pstDevRes->stIspWaitDone);
    DBG_KMSG(6582, "mi_sys_unregisterdev handle %p \n", pstDevRes->hMiDev);
    s32Ret = mi_sys_UnRegisterDev(pstDevRes->hMiDev);
    if (s32Ret != MI_SUCCESS)
        DBG_ERR(6586, "mi_sys_UnRegisterDev :d%d %X\n", u8DevId, s32Ret);
    memset(pstDevRes, 0, sizeof(MI_VPE_DevRes_t));
    pstDevRes->bPassUseCmdq[MI_VPE_SCL_REAL_PASSID] = TRUE;
    pstDevRes->bPassUseCmdq[MI_VPE_LDC_PASSID] = FALSE;
    pstDevRes->bPassUseCmdq[MI_VPE_SCL_FRAME_PASSID] = FALSE;
    pstDevRes->eSclLevelMode = E_MHAL_SCL_OUTPUT_MODE_SCALING_2LEVEL_MODE;

    return s32Ret;
}

MI_S32 _MI_VPE_RequestIrq(MI_U32 u32IrqNum, CamOsIrqHandler pfnIsr, char *szName, void *pUserData)
{
    return CamOsIrqRequest(u32IrqNum, pfnIsr, szName, pUserData);
}

MI_S32 _MI_VPE_FreeIrq(MI_U32 u32IrqNum, void *pUserData)
{
    CamOsIrqFree(u32IrqNum, pUserData);

    return MI_SUCCESS;
}

MI_S32 MI_VPE_IMPL_DeInit(void)
{
    MI_U8 u8VpeChnlId = 0, u8PortId = 0;
    MI_U8 i = 0;
    MI_VPE_DevRes_t *pstDevInfo = &_stModRes.stDevRes;

    DBG_ENTER(6612, "");
    if (pstDevInfo->u8InitCnt == 0)
    {
        DBG_ERR(6616, "-------------------MI_VPE already DeInit, return ok !-----------------------\n");
        return MI_SUCCESS;
    }
    if (--pstDevInfo->u8InitCnt)
    {
        DBG_WRN(6620, "have another bin connect MI_VPE not Deinit\n");
        return MI_SUCCESS;
    }
    DBG_INFO(6624, "MI_VPE_IMPL_DeInit !\n");
    for (u8VpeChnlId = 0; pstDevInfo->u8CreateChnlNum && u8VpeChnlId < MI_VPE_MAX_CHN_NUM; u8VpeChnlId++)
    {
        MI_VPE_ChnRes_t *pstChnnInfo = &pstDevInfo->astChnRes[u8VpeChnlId];

        if (pstChnnInfo->bCreated)
        {
            for (u8PortId = 0; u8PortId < MI_VPE_MAX_PASS_PORT_NUM; u8PortId++)
            {
                MI_VPE_PortRes_t *pstOutPortInfo = &pstChnnInfo->stPortRes[u8PortId];

                if (pstOutPortInfo->bEnable)
                    MI_VPE_IMPL_DisablePort(u8VpeChnlId, u8PortId);
            }
            if (pstChnnInfo->eStatus == E_MI_VPE_CHANNEL_STATUS_START)
                MI_VPE_IMPL_StopChannel(u8VpeChnlId);
            MI_VPE_IMPL_DestroyChannel(u8VpeChnlId);
        }
    }
    {
        MI_U32 i;

        CamOsTsemDown(&g_mi_vpe_isp_param_hash_semphore);
        for (i = 0; i < CAM_OS_ARRAY_SIZE(g_mi_vpe_isp_param_buf_hash); i++)
        {
            struct CamOsHListNode_t *pos, *n;
            _MI_VPE_ISP_PARAM_BUF_HASH_ENTRY_t *pFirstHashEntry =
                CAM_OS_HLIST_ENTRY_SAFE(g_mi_vpe_isp_param_buf_hash[i].pFirst, _MI_VPE_ISP_PARAM_BUF_HASH_ENTRY_t, hentry);

            if (pFirstHashEntry)
            {
                for (pos = &pFirstHashEntry->hentry; pos && ({ n = pos->pNext; 1; }); pos = n)
                {
                    _MI_VPE_ISP_PARAM_BUF_HASH_ENTRY_t *pHashEntry = CAM_OS_HLIST_ENTRY_SAFE(pos, _MI_VPE_ISP_PARAM_BUF_HASH_ENTRY_t, hentry);

                    if (pHashEntry)
                    {
                        mi_sys_UnVmap(pHashEntry->kern_ptr);
                        _MI_VPE_IMPL_MiSysFree(pHashEntry->phyaddr);
                        CAM_OS_HASH_DEL(&pHashEntry->hentry);
                        CamOsMemRelease(pHashEntry);
                    }
                }
            }
        }
        CamOsTsemUp(&g_mi_vpe_isp_param_hash_semphore);
    }
    for (i = 0; i < 2; i++)
    {
        struct CamOsListHead_t *pListHead = &pstDevInfo->stCallBackList[i].stCBListHead;
        CamOsSpinlock_t *pstCallBackSpinLock = &pstDevInfo->stCallBackList[i].stCBSpinLock;

        if (!CAM_OS_LIST_EMPTY(pListHead))
        {
            struct CamOsListHead_t *pos = NULL;
            struct CamOsListHead_t *n = NULL;

            CAM_OS_LIST_FOR_EACH_SAFE(pos, n, pListHead)
            {
                MI_VPE_InternalCallBackParam_t *pstCallBackParam = CAM_OS_LIST_ENTRY(pos, MI_VPE_InternalCallBackParam_t, stCallBackList);

                if (pstCallBackParam)
                {
                    CamOsSpinLock(pstCallBackSpinLock);
                    CAM_OS_LIST_DEL(pos);
                    CamOsSpinUnlock(pstCallBackSpinLock);
                    CamOsMemRelease(pstCallBackParam);
                }
            }
        }
    }
    for (i = 0; i < MI_VPE_MAX_CHN_NUM; i++)
    {
        CamOsTsemDeinit(&pstDevInfo->stSetIspDataMutex[i]);
        CamOsTsemDeinit(&pstDevInfo->stGetIspDataMutex[i]);
        CamOsRwsemDeinit(&stChnnMutex[i]);
    }
    CamOsTsemDeinit(&g_mi_vpe_isp_param_hash_semphore);
    _MI_VPE_DestroyDevice(0);
    DBG_EXIT(6725, "");

    return MI_SUCCESS;
}

MI_S32 MI_VPE_IMPL_CreateChannel(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelAttr_t *pstVpeChAttr)
{
    MI_S32 s32Ret = MI_ERR_VPE_NOT_SUPPORT;
    MI_VPE_DevRes_t *pstDevRes = NULL;
    MI_VPE_ChnRes_t *pstChnRes = NULL;
    MHalVpeIspCap_t stIspCapInfo;
    MI_U8 u8PortId = 0;
    MI_VPE_ChnPortMode_e eVpeChnPortMode[MI_VPE_MAX_SCL_NUM] = {E_MI_VPE_ZOOM_LDC_PORT0, E_MI_VPE_ZOOM_LDC_PORT1, E_MI_VPE_ZOOM_LDC_PORT2};
    MHalSclOutputMode_e eSclPortMode[MI_VPE_MAX_SCL_NUM] = {E_MHAL_SCL_OUTPUT_MODE_PORT0, E_MHAL_SCL_OUTPUT_MODE_PORT1, E_MHAL_SCL_OUTPUT_MODE_PORT2};
    MHalVpeIrqEnableMode_e eSclIrqPort[MI_VPE_MAX_SCL_NUM] = {E_MHAL_SCL_IRQ_MATCHLINE_PORT0, E_MHAL_SCL_IRQ_MATCHLINE_PORT1, E_MHAL_SCL_IRQ_MATCHLINE_PORT2};
    MI_VPE_SclRealPassRes_t *pstSclRealPassRes = NULL;
    MI_VPE_SclFramePassRes_t *pstSclFramePassRes = NULL;
    MI_U8 u8PassId = 0;

    memset(&stIspCapInfo, 0, sizeof(stIspCapInfo));
    MI_SYS_BUG_ON(6744, !pstVpeChAttr);
    MI_VPE_CHECK_CHNID(6745, VpeCh);
    if (pstVpeChAttr->bEnLdc || pstVpeChAttr->u32ChnPortMode)
    {
        DBG_WRN(6746, "not support ldc. return failed\n");
        return MI_ERR_VPE_NOT_SUPPORT;
    }
    DBG_ENTER(6750, "chnl%d, Max(%dx%d), RunMode %d, PqEn(%d, %d, %d, %d,%d), ROT %d, HdrType %d, pixel %d, sensorid %d, benldc %d, chnportmode %d\n",
              VpeCh, pstVpeChAttr->u16MaxW, pstVpeChAttr->u16MaxH, pstVpeChAttr->eRunningMode, pstVpeChAttr->bNrEn, pstVpeChAttr->bEdgeEn,
              pstVpeChAttr->bEsEn, pstVpeChAttr->bContrastEn, pstVpeChAttr->bUvInvert, pstVpeChAttr->bRotation, pstVpeChAttr->eHDRType,
              pstVpeChAttr->ePixFmt, pstVpeChAttr->eSensorBindId, pstVpeChAttr->bEnLdc, pstVpeChAttr->u32ChnPortMode);
    if (VpeCh < MI_VPE_MAX_CHN_NUM)
    {
        MHalPixelFormat_e eMhalPixFormat = E_MHAL_PIXEL_FRAME_FORMAT_MAX;
        MHalDataPrecision_e eMhalDataPrec = E_MHAL_DATA_PRECISION_MAX;
        MHalAllocPhyMem_t stAlloc;
        MHalVpeSclWinSize_t stMaxWin;

        memset(&stAlloc, 0, sizeof(stAlloc));
        memset(&stMaxWin, 0, sizeof(stMaxWin));
        pstDevRes = &_stModRes.stDevRes;
        pstChnRes = &pstDevRes->astChnRes[VpeCh];
        pstSclRealPassRes = &pstChnRes->stSclRealPassRes;
        pstSclFramePassRes = &pstChnRes->stSclFramePassRes;
        pstChnRes->VpeCh = VpeCh;

        MI_VPE_CHN_DOWN_WRITE(6768, pstChnRes);
        if (pstChnRes->bCreated == TRUE)
        {
            DBG_WRN(6773, "Channel id: %d already created.\n", VpeCh);
            s32Ret = MI_ERR_VPE_EXIST;
            goto EXIT;
        }
        if (pstDevRes->u8CreateChnlNum >= MI_VPE_MAX_CHN_NUM)
        {
            DBG_ERR(6779, "current version max vpe chn num %d.\n", MI_VPE_MAX_CHN_NUM);
            s32Ret = MI_ERR_VPE_NOT_SUPPORT;
            goto EXIT;
        }
        if (pstDevRes->bHaveCreatRealTimeChn == TRUE)
        {
            DBG_ERR(6786, "have create realtime channel, realtime only support 1 channel\n");
            s32Ret = MI_ERR_VPE_NOT_SUPPORT;
            goto EXIT;
        }
        stAlloc.alloc = _MI_VPE_IMPL_MiSysAlloc;
        stAlloc.free = _MI_VPE_IMPL_MiSysFree;
        stAlloc.map = _MI_VPE_IMPL_MiSysMap;
        stAlloc.unmap = _MI_VPE_IMPL_MiSysUnMap;
        stAlloc.flush_cache = _MI_VPE_IMPL_MiSysFlashCache;
        stMaxWin.u16Width = pstVpeChAttr->u16MaxW;
        stMaxWin.u16Height = pstVpeChAttr->u16MaxH;
        memcpy(&pstChnRes->stChnnAttr, pstVpeChAttr, sizeof(MI_VPE_ChannelAttr_t));
        if (pstVpeChAttr->eRunningMode == E_MI_VPE_RUN_REALTIME_MODE)
            pstDevRes->bHaveCreatRealTimeChn = TRUE;
        if (pstChnRes->stChnnAttr.eRunningMode & (E_MI_VPE_RUN_REALTIME_MODE | E_MI_VPE_RUN_CAM_MODE | E_MI_VPE_RUN_DVR_MODE))
        {
            MHalVpeSclCreate_t stRealSclCreat;
            MHalVpeSclCreate_t stFrameSclCreat;

            memset(&stRealSclCreat, 0, sizeof(stRealSclCreat));
            memset(&stFrameSclCreat, 0, sizeof(stFrameSclCreat));
            if (pstVpeChAttr->u32ChnPortMode > E_MI_VPE_ZOOM_LDC_MAX)
            {
                DBG_ERR(6816, "user set ChnPortMode %d > max.\n", pstVpeChAttr->u32ChnPortMode, E_MI_VPE_ZOOM_LDC_MAX);
                s32Ret = MI_ERR_VPE_NOT_SUPPORT;
                goto EXIT;
            }
            if (((pstVpeChAttr->u32ChnPortMode & E_MI_VPE_ZOOM_LDC_PORT1) >> 1) != ((pstVpeChAttr->u32ChnPortMode & E_MI_VPE_ZOOM_LDC_PORT2) >> 2))
            {
                DBG_ERR(6824, "user set ChnPortMode %d, port1/port2 must same source.\n", pstVpeChAttr->u32ChnPortMode);
                s32Ret = MI_ERR_VPE_NOT_SUPPORT;
                goto EXIT;
            }
            for (u8PortId = 0; u8PortId < MI_VPE_MAX_SCL_NUM; u8PortId++)
            {
                pstChnRes->stPortRes[u8PortId].u8PassPortId = u8PortId;
                pstChnRes->stPortRes[u8PortId].u8PassId = (pstVpeChAttr->u32ChnPortMode & eVpeChnPortMode[u8PortId]) ? MI_VPE_SCL_FRAME_PASSID : MI_VPE_SCL_REAL_PASSID;
                stFrameSclCreat.enOutmode |= (pstVpeChAttr->u32ChnPortMode & eVpeChnPortMode[u8PortId]) ? eSclPortMode[u8PortId] : 0;
                stRealSclCreat.enOutmode |= (pstVpeChAttr->u32ChnPortMode & eVpeChnPortMode[u8PortId]) ? 0 : eSclPortMode[u8PortId];
                pstDevRes->stMainSclIsr.u32IrqEnMode |= (pstVpeChAttr->u32ChnPortMode & eVpeChnPortMode[u8PortId]) ? 0 : eSclIrqPort[u8PortId];
                pstDevRes->stSubSclIsr.u32IrqEnMode |= (pstVpeChAttr->u32ChnPortMode & eVpeChnPortMode[u8PortId]) ? eSclIrqPort[u8PortId] : 0;
            }
            if (stRealSclCreat.enOutmode)
            {
                stRealSclCreat.enSclInstance = E_MHAL_VPE_SCL_MAIN;
                stRealSclCreat.stMaxWin = stMaxWin;
                stRealSclCreat.enTopIn = E_MHAL_VPE_INPUT_MODE_REALTIME_CAM_MODE;
                stRealSclCreat.enInputPortMode = E_MHAL_SCL_INPUT_MODE_REAL_TIME;
                stRealSclCreat.enOutmode |= (stFrameSclCreat.enOutmode & E_MHAL_SCL_OUTPUT_MODE_PORT1) ? 0 : pstDevRes->eSclLevelMode;
                pstSclRealPassRes->stSclRes.eSclOutPutMode = stRealSclCreat.enOutmode;
                pstSclRealPassRes->stSclRes.bUsed = TRUE;
                pstDevRes->stMainSclIsr.u32ChnNum++;
                pstChnRes->u32VirtualPortNum = 1;
                pstChnRes->u32VirPort[0] = 3;
                pstChnRes->s32VirSrcPort[0] = 2;
                DBG_KMSG(6860, "show MHalVpeCreateSclInstance: enSclInstance: %d, stMaxWin: %u * %u, enTopIn: %d, enInputPortMode: %d, enOutmode: 0x%x\n",
                         stRealSclCreat.enSclInstance, stRealSclCreat.stMaxWin.u16Width, stRealSclCreat.stMaxWin.u16Height, stRealSclCreat.enTopIn,
                         stRealSclCreat.enInputPortMode, stRealSclCreat.enOutmode);
                if (MHalVpeCreateSclInstance(&stAlloc, &stRealSclCreat, &pstSclRealPassRes->stSclRes.pSclCtx) == FALSE)
                {
                    DBG_ERR(6863, "Channel id: %d MHalVpeCreateSclInstance Fail.\n", VpeCh);
                    s32Ret = MI_ERR_VPE_EXIST;
                    goto EXIT;
                }
            }
            if (stFrameSclCreat.enOutmode)
            {
                MI_SYS_FrameBufExtraConfig_t stSclRdmaBufExtCfg;

                memset(&stSclRdmaBufExtCfg, 0, sizeof(stSclRdmaBufExtCfg));
                stFrameSclCreat.enSclInstance = E_MHAL_VPE_SCL_SUB;
                stFrameSclCreat.stMaxWin = stMaxWin;
                stFrameSclCreat.enTopIn = E_MHAL_VPE_INPUT_MODE_FRAMEBUF_CAM_MODE;
                stFrameSclCreat.enInputPortMode = E_MHAL_SCL_INPUT_MODE_RDMA;
                stFrameSclCreat.enOutmode |= (stFrameSclCreat.enOutmode & E_MHAL_SCL_OUTPUT_MODE_PORT1) ? pstDevRes->eSclLevelMode : 0;
                pstSclFramePassRes->stSclRes.eSclOutPutMode = stFrameSclCreat.enOutmode;
                pstSclFramePassRes->stSclRes.bUsed = TRUE;
                pstDevRes->stSubSclIsr.u32ChnNum++;
                stSclRdmaBufExtCfg.u16BufHAlignment = 16;
                stSclRdmaBufExtCfg.u16BufVAlignment = 2;
                stSclRdmaBufExtCfg.u16BufChromaAlignment = 1;
                stSclRdmaBufExtCfg.bClearPadding = FALSE;
                mi_sys_SetInputPortBufExtConf(pstDevRes->hMiDev, VpeCh, MI_VPE_SCL_FRAME_PASSID, 0, &stSclRdmaBufExtCfg);
                DBG_KMSG(6892, "show MHalVpeCreateSclInstance: enSclInstance: %d, stMaxWin: %u * %u, enTopIn: %d, enInputPortMode: %d, enOutmode: 0x%x\n",
                         stFrameSclCreat.enSclInstance, stFrameSclCreat.stMaxWin.u16Width, stFrameSclCreat.stMaxWin.u16Height, stFrameSclCreat.enTopIn,
                         stFrameSclCreat.enInputPortMode, stFrameSclCreat.enOutmode);
                if (MHalVpeCreateSclInstance(&stAlloc, &stFrameSclCreat, &pstSclFramePassRes->stSclRes.pSclCtx) == FALSE)
                {
                    DBG_ERR(6895, "Channel id: %d MHalVpeCreateSclInstance Fail.\n", VpeCh);
                    s32Ret = MI_ERR_VPE_EXIST;
                    goto EXIT;
                }
            }
            if (stFrameSclCreat.enOutmode || pstVpeChAttr->bEnLdc == TRUE)
            {
                pstSclRealPassRes->stIspPortRes.bEnable = TRUE;
                pstSclRealPassRes->stIspPortRes.u8PortId = MI_VPE_SCLREALPASS_ISPPORTID;
                pstSclRealPassRes->stIspPortRes.ePixelFormat = (pstVpeChAttr->bEnLdc == TRUE) ? E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 : pstDevRes->eSclRdmaPixel;
            }
        }
        if (pstChnRes->stChnnAttr.eRunningMode & (E_MI_VPE_RUN_REALTIME_TOP_MODE | E_MI_VPE_RUN_CAM_TOP_MODE | E_MI_VPE_RUN_DVR_MODE))
        {
            MhalVpeIspCreate_t stISPCreat;
            MhalVpeIspSensorEarlyInitParam_t stMhalVpeIspSensorEarlyInitParam;
            MI_SYS_FrameBufExtraConfig_t stIspInputAlign;

            memset(&stIspInputAlign, 0, sizeof(stIspInputAlign));
            memset(&stISPCreat, 0, sizeof(stISPCreat));
            memset(&stMhalVpeIspSensorEarlyInitParam, 0, sizeof(stMhalVpeIspSensorEarlyInitParam));
            u8PortId = 3;
            pstChnRes->stPortRes[u8PortId].u8PassId = pstVpeChAttr->bEnLdc ? MI_VPE_LDC_PASSID : MI_VPE_SCL_REAL_PASSID;
            pstChnRes->stPortRes[u8PortId].u8PassPortId = pstVpeChAttr->bEnLdc ? 0 : MI_VPE_SCLREALPASS_ISPPORTID;
            u8PortId = 4;
            pstChnRes->stPortRes[u8PortId].u8PassId = MI_VPE_SCL_REAL_PASSID;
            pstChnRes->stPortRes[u8PortId].u8PassPortId = MI_VPE_SCLREALPASS_IRPORTID;
            if (_MI_VPE_TransPixelFormatToMhal(pstVpeChAttr->ePixFmt, &eMhalPixFormat, &eMhalDataPrec) != MI_SUCCESS)
            {
                DBG_ERR(6933, "Trans pixelformat %d To Mhal Fail\n", pstVpeChAttr->ePixFmt);
                s32Ret = MI_ERR_VPE_NOT_SUPPORT;
                goto EXIT;
            }
            stISPCreat.eIspCh = pstChnRes->VpeCh;
            stISPCreat.bForceIspSclAckEnable = !pstSclRealPassRes->stSclRes.bUsed;
            pstSclRealPassRes->stIspPortRes.bActEn = stISPCreat.bForceIspSclAckEnable;
            if (pstVpeChAttr->eSensorBindId >= E_MI_VPE_SENSOR_MAX)
            {
                DBG_ERR(6948, "SensorBindid %d err\n", pstVpeChAttr->eSensorBindId);
                s32Ret = MI_ERR_VPE_NOT_SUPPORT;
                goto EXIT;
            }
            pstChnRes->stChnnAttr.eSensorBindId = pstVpeChAttr->eSensorBindId;
            stISPCreat.eSensorBind = pstVpeChAttr->eSensorBindId;
            DBG_KMSG(6953, "MHalVpeCreateIspInstance:ispChn %d, bindSensorId %d, IspSclActEn %d \n", stISPCreat.eIspCh, stISPCreat.eSensorBind,
                     stISPCreat.bForceIspSclAckEnable);
            if (MHalVpeCreateIspInstance(&stAlloc, &stISPCreat, &pstChnRes->pIspCtx) == FALSE)
            {
                DBG_ERR(6956, "Channel id: %d MHalVpeCreateIspInstance Fail.\n", VpeCh);
                s32Ret = MI_ERR_VPE_EXIST;
                goto EXIT;
            }
            if (pstVpeChAttr->tIspInitPara.u32Size)
            {
                DBG_KMSG(6964, "MHalVpeIspSnrEarlyInitParam: version: %d, size: %d, data: %p \n", pstVpeChAttr->tIspInitPara.u32Revision,
                         pstVpeChAttr->tIspInitPara.u32Size, pstVpeChAttr->tIspInitPara.u8Data);
                stMhalVpeIspSensorEarlyInitParam.u32Revision = pstVpeChAttr->tIspInitPara.u32Revision;
                stMhalVpeIspSensorEarlyInitParam.u32Size = pstVpeChAttr->tIspInitPara.u32Size;
                memcpy(stMhalVpeIspSensorEarlyInitParam.u8Data, pstVpeChAttr->tIspInitPara.u8Data, sizeof(stMhalVpeIspSensorEarlyInitParam.u8Data));
                if (MHalVpeIspSnrEarlyInitParam(pstChnRes->pIspCtx, &stMhalVpeIspSensorEarlyInitParam) == FALSE)
                    DBG_ERR(6971, "Channel id: %d MHalVpeIspSnrEarlyInitParam Fail.\n", VpeCh);
            }
            MHalVpeIspGetCaps(pstChnRes->pIspCtx, &stIspCapInfo);
            pstChnRes->u32IspAFInfoSize = stIspCapInfo.u32MetadataBufferSize + sizeof(MHalMetadataBufferInfo_t) - 1;
            pstChnRes->pstIspAfInfo = CamOsMemAlloc(pstChnRes->u32IspAFInfoSize);
            DBG_INFO(6988, "AF info size %d, meta size %d \n", pstChnRes->u32IspAFInfoSize, stIspCapInfo.u32MetadataBufferSize);
            if (pstSclRealPassRes->stPassDebugInfo.bDebugInputAlign == TRUE)
            {
                stIspInputAlign.u16BufHAlignment = pstSclRealPassRes->stPassDebugInfo.stInputAlign.u16BufHAlignment;
                stIspInputAlign.u16BufVAlignment = pstSclRealPassRes->stPassDebugInfo.stInputAlign.u16BufVAlignment;
            }
            else
            {
                stIspInputAlign.u16BufHAlignment = 16;
                stIspInputAlign.u16BufVAlignment = 2;
            }
            stIspInputAlign.bClearPadding = FALSE;
            stIspInputAlign.u16BufChromaAlignment = 1;
            mi_sys_SetInputPortBufExtConf(pstDevRes->hMiDev, VpeCh, MI_VPE_SCL_REAL_PASSID, 0, &stIspInputAlign);
            pstDevRes->stIspIsr.u32ChnNum++;
        }
        pstDevRes->u8CreateChnlNum++;
        mi_Vpe_HalGetMode(pstChnRes);
        if (pstDevRes->bSupportIrq == TRUE)
        {
            if (pstDevRes->stMainSclIsr.u32ChnNum == 1)
            {
                DBG_KMSG(7016, "main scl irq enable mode 0x%x \n", pstDevRes->stMainSclIsr.u32IrqEnMode);
                MI_VPE_EXEC_FUNC(7017, MHalVpeSclEnableIrq(pstDevRes->stMainSclIsr.u32IrqEnMode));
                pstDevRes->stMainSclIsr.bEnIrq = TRUE;
            }
            if (pstDevRes->stSubSclIsr.u32ChnNum == 1)
            {
                DBG_KMSG(7023, "sub scl irq enable mode 0x%x \n", pstDevRes->stSubSclIsr.u32IrqEnMode);
                MI_VPE_EXEC_FUNC(7024, MHalVpeSclEnableIrq(pstDevRes->stSubSclIsr.u32IrqEnMode));
                pstDevRes->stSubSclIsr.bEnIrq = TRUE;
            }
            if (pstDevRes->stIspIsr.u32ChnNum == 1)
            {
                DBG_KMSG(7030, "Isp enirq mode 0x%x \n", pstDevRes->stIspIsr.u32IrqEnMode);
                MI_VPE_EXEC_FUNC(7031, MHalVpeIspEnableIrq(pstDevRes->stIspIsr.u32IrqEnMode, TRUE));
                pstDevRes->stIspIsr.bEnIrq = TRUE;
            }
        }
        if (pstVpeChAttr->tIspInitPara.u32Size)
        {
            MHalVpeIspRotationConfig_t stRotCfg;

            memset(&stRotCfg, 0, sizeof(stRotCfg));
            stRotCfg.enRotType = _MI_VPE_GetIspRotType(pstChnRes->stChnnPara.bMirror, pstChnRes->stChnnPara.bFlip, pstChnRes->eRotationType);
            DBG_KMSG(7048, "chn %d MHalVpeIspRotationConfig rotate:%d\n", pstChnRes->VpeCh, stRotCfg.enRotType);
            MHalVpeIspRotationConfig(pstChnRes->pIspCtx, &stRotCfg);
            pstChnRes->bRealIspMirror = pstChnRes->stMutexChnnPara.bMirror = pstChnRes->stChnnPara.bMirror;
            pstChnRes->bRealIspFlip = pstChnRes->stMutexChnnPara.bFlip = pstChnRes->stChnnPara.bFlip;
            pstChnRes->eRealRotationType = pstChnRes->eMutexRotationType = pstChnRes->eRotationType;
            pstChnRes->stRealIspInputCfg.u32Width = pstSclRealPassRes->stRealSrcWin.u16Width = pstVpeChAttr->u16MaxW;
            pstChnRes->stRealIspInputCfg.u32Height = pstSclRealPassRes->stRealSrcWin.u16Height = pstVpeChAttr->u16MaxH;
            pstChnRes->stRealIspInputCfg.eCompressMode = pstSclRealPassRes->stRealSrcWin.eCompressMode;
            pstSclRealPassRes->stRealSrcWin.ePixelFormat = pstVpeChAttr->ePixFmt;
            if (pstChnRes->bSetParam == FALSE)
            {
                pstChnRes->stRealIspInputCfg.u323DNRLevel = pstChnRes->stChnnPara.e3DNRLevel = E_MI_VPE_3DNR_LEVEL2;
                pstChnRes->stRealIspInputCfg.eHDRMode = pstChnRes->stChnnPara.eHDRType = E_MI_VPE_HDR_TYPE_OFF;
            }
            else
            {
                pstChnRes->stRealIspInputCfg.u323DNRLevel = pstChnRes->stChnnPara.e3DNRLevel;
                pstChnRes->stRealIspInputCfg.eHDRMode = pstChnRes->stChnnPara.eHDRType;
            }
            pstChnRes->stRealIspInputCfg.ePixelFormat = eMhalPixFormat;
            pstChnRes->stRealIspInputCfg.eDataPrecision = eMhalDataPrec;
            if (pstDevRes->bFBCMode == TRUE && pstDevRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6E &&
                (pstChnRes->stChnnAttr.eRunningMode & E_MI_VPE_RUN_CAM_TOP_MODE) &&
                (eMhalDataPrec == E_MHAL_DATA_PRECISION_10BPP || eMhalDataPrec == E_MHAL_DATA_PRECISION_12BPP))
                pstChnRes->stRealIspInputCfg.u32DmaFbcEnable = TRUE;
            DBG_KMSG(7084, "chn %d MHalVpeIspInputConfig  res:%u * %u, ePixFmt:%d, dataPre %d, eInput: %d, eHDRMode: %d, u323DNRLevel: %u, bFbc %d\n",
                     pstChnRes->VpeCh, pstChnRes->stRealIspInputCfg.u32Width, pstChnRes->stRealIspInputCfg.u32Height,
                     pstChnRes->stRealIspInputCfg.ePixelFormat, pstChnRes->stRealIspInputCfg.eDataPrecision, pstChnRes->VpeCh,
                     pstChnRes->stRealIspInputCfg.eInput, pstChnRes->stRealIspInputCfg.eHDRMode, pstChnRes->stRealIspInputCfg.u323DNRLevel);
            MI_VPE_EXEC_FUNC(7086, MHalVpeIspInputConfig(pstChnRes->pIspCtx, &pstChnRes->stRealIspInputCfg));
            if (pstSclRealPassRes->stSclRes.bUsed == TRUE)
            {
                if (pstChnRes->eRealRotationType == E_MI_SYS_ROTATE_90 || pstChnRes->eRealRotationType == E_MI_SYS_ROTATE_270)
                {
                    pstSclRealPassRes->stSclRes.stSclInputCfg.u16Width = pstSclRealPassRes->stRealSrcWin.u16Height;
                    pstSclRealPassRes->stSclRes.stSclInputCfg.u16Height = pstSclRealPassRes->stRealSrcWin.u16Width;
                }
                else
                {
                    pstSclRealPassRes->stSclRes.stSclInputCfg.u16Width = pstSclRealPassRes->stRealSrcWin.u16Width;
                    pstSclRealPassRes->stSclRes.stSclInputCfg.u16Height = pstSclRealPassRes->stRealSrcWin.u16Height;
                }
                pstSclRealPassRes->stSclRes.stSclInputCfg.eCompressMode = pstSclRealPassRes->stRealSrcWin.eCompressMode;
                pstSclRealPassRes->stSclRes.stSclInputCfg.ePixelFormat = pstSclRealPassRes->stRealSrcWin.ePixelFormat;
                DBG_KMSG(7106, "chn %d MHalVpeSclInputConfig:  res: %u*%u, eCompressMode: %d, ePixelFormat: %d \n", pstChnRes->VpeCh,
                         pstSclRealPassRes->stSclRes.stSclInputCfg.u16Width, pstSclRealPassRes->stSclRes.stSclInputCfg.u16Height,
                         pstSclRealPassRes->stSclRes.stSclInputCfg.eCompressMode, pstSclRealPassRes->stSclRes.stSclInputCfg.ePixelFormat);
                MI_VPE_EXEC_FUNC(7108, MHalVpeSclInputConfig(pstSclRealPassRes->stSclRes.pSclCtx, &pstSclRealPassRes->stSclRes.stSclInputCfg));
            }
            MHal_VIF_InputMask(pstChnRes->u32VifChn, FALSE);
        }
        if (pstChnRes->stChnnAttr.bEnLdc == TRUE)
        {
            MI_SYS_FrameBufExtraConfig_t stLdcInBufExtCfg;

            memset(&stLdcInBufExtCfg, 0, sizeof(stLdcInBufExtCfg));
            mi_ldc_CreateOneChannel(0, pstChnRes->VpeCh);
            mi_ldc_RegisterIsrCallBk(_MI_VPE_LdcIsrCallBack);
            pstChnRes->stLdcPassRes.bLdcCreat = TRUE;
            pstChnRes->stLdcPassRes.eLdcSkipMode = E_MI_SYS_PASS_SKIP_NONE;
            pstChnRes->stChnnPara.bEnLdc = TRUE;
            stLdcInBufExtCfg.u16BufHAlignment = 32;
            stLdcInBufExtCfg.u16BufVAlignment = 32;
            stLdcInBufExtCfg.u16BufChromaAlignment = 1;
            stLdcInBufExtCfg.bClearPadding = FALSE;
            mi_sys_SetInputPortBufExtConf(pstDevRes->hMiDev, VpeCh, MI_VPE_LDC_PASSID, 0, &stLdcInBufExtCfg);
        }
        else
        {
            pstChnRes->stLdcPassRes.bLdcCreat = FALSE;
            pstChnRes->stLdcPassRes.eLdcSkipMode = E_MI_SYS_PASS_SKIP_PERSISTENT;
        }
        pstChnRes->bCreated = TRUE;
        pstChnRes->VpeCh = VpeCh;
        pstChnRes->bDumpPort = 0xff;
        for (u8PortId = 0; u8PortId < MI_VPE_MAX_SCL_NUM; u8PortId++)
        {
            CamOsAtomicSet(&pstSclRealPassRes->stPortDebugInfo[u8PortId].stAtomTask, 0);
            CamOsAtomicSet(&pstSclFramePassRes->stPortDebugInfo[u8PortId].stAtomTask, 0);
            pstSclRealPassRes->stSclRes.stSclPortRes[u8PortId].stRealPortMode.ePixelFormat = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
            pstSclFramePassRes->stSclRes.stSclPortRes[u8PortId].stRealPortMode.ePixelFormat = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
        }
        CamOsAtomicSet(&pstSclRealPassRes->stPassDebugInfo.stAtomTask, 0);
        CamOsAtomicSet(&pstSclFramePassRes->stPassDebugInfo.stAtomTask, 0);
        CamOsAtomicSet(&pstChnRes->stLdcPassRes.stPassDebugInfo.stAtomTask, 0);
        for (u8PassId = 0; u8PassId < MI_VPE_MAX_PASS_NUM; u8PassId++)
        {
            if (pstDevRes->bPassUseCmdq[u8PassId] == TRUE)
            {
                if (u8PassId == MI_VPE_SCL_REAL_PASSID && pstVpeChAttr->eRunningMode == E_MI_VPE_RUN_REALTIME_MODE)
                    pstDevRes->u8InitAtomValue[u8PassId] = 1;
                else
                    pstDevRes->u8InitAtomValue[u8PassId] = 4;
            }
            else
            {
                pstDevRes->u8InitAtomValue[u8PassId] = 0;
            }
        }
        s32Ret = MI_SUCCESS;
EXIT:
        MI_VPE_CHN_UP_WRITE(7177, pstChnRes);
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(7182, "Invalid channel id: %d.\n", VpeCh);
    }
    DBG_EXIT(7185, "");

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_DestroyChannel(MI_VPE_CHANNEL VpeCh)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8PortId = 0;
    MI_U8 u8AtomCnt = 0;

    DBG_ENTER(7194, "chnl%d", VpeCh);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeCh].bCreated == TRUE)
    {
        MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];
        MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
        MI_VPE_SclRealPassRes_t *pstSclRealPassRes = &pstChnRes->stSclRealPassRes;
        MI_VPE_SclFramePassRes_t *pstSclFramePassRes = &pstChnRes->stSclFramePassRes;

        MI_VPE_CHN_DOWN_WRITE(7203, pstChnRes);
        for (u8PortId = 0; u8PortId < MI_VPE_MAX_PASS_PORT_NUM; u8PortId++)
        {
            MI_VPE_PortRes_t *pstPortRes = &pstChnRes->stPortRes[u8PortId];

            if (pstPortRes->bEnable == TRUE)
                DBG_WRN(7210, "ChnId %d, PortId %d, not disable \n", VpeCh, u8PortId);
        }
        while (CamOsAtomicRead(&pstSclRealPassRes->stPassDebugInfo.stAtomTask) != 0 ||
               CamOsAtomicRead(&pstSclFramePassRes->stPassDebugInfo.stAtomTask) != 0 ||
               CamOsAtomicRead(&pstChnRes->stLdcPassRes.stPassDebugInfo.stAtomTask) != 0)
        {
            if (u8AtomCnt++ >= 50)
            {
                DBG_WRN(7224, "try 50, sclreal atom %d, ldc atom %d, sclframe %d not ==0\n", CamOsAtomicRead(&pstSclRealPassRes->stPassDebugInfo.stAtomTask),
                        CamOsAtomicRead(&pstChnRes->stLdcPassRes.stPassDebugInfo.stAtomTask),
                        CamOsAtomicRead(&pstSclFramePassRes->stPassDebugInfo.stAtomTask));
                break;
            }
            CamOsMsSleep(1);
        }
        if (pstChnRes->stChnnAttr.eRunningMode & (E_MI_VPE_RUN_REALTIME_MODE | E_MI_VPE_RUN_CAM_MODE | E_MI_VPE_RUN_DVR_MODE))
        {
            if (pstSclRealPassRes->stSclRes.pSclCtx)
            {
                DBG_KMSG(7235, "MHalVpeDestroySclInstance : real instance ctx %p \n", pstSclRealPassRes->stSclRes.pSclCtx);
                MI_VPE_EXEC_FUNC(7236, MHalVpeDestroySclInstance(pstSclRealPassRes->stSclRes.pSclCtx));
                pstDevRes->stMainSclIsr.u32ChnNum--;
            }
            if (pstSclFramePassRes->stSclRes.pSclCtx)
            {
                DBG_KMSG(7242, "MHalVpeDestroySclInstance : frame instance ctx %p \n", pstSclFramePassRes->stSclRes.pSclCtx);
                MI_VPE_EXEC_FUNC(7243, MHalVpeDestroySclInstance(pstSclFramePassRes->stSclRes.pSclCtx));
                pstDevRes->stSubSclIsr.u32ChnNum--;
            }
        }
        if (pstChnRes->stChnnAttr.eRunningMode & (E_MI_VPE_RUN_REALTIME_TOP_MODE | E_MI_VPE_RUN_CAM_TOP_MODE | E_MI_VPE_RUN_DVR_MODE))
        {
            if (pstChnRes->stChnnAttr.eRunningMode & E_MI_VPE_RUN_REALTIME_TOP_MODE)
            {
                DBG_KMSG(7252, "MHal_VIF_InputMask %u TRUE\n", pstChnRes->u32VifChn);
                MHal_VIF_InputMask(pstChnRes->u32VifChn, TRUE);
            }
            DBG_KMSG(7256, "MHalVpeDestroyIspInstance ctx %p \n", pstChnRes->pIspCtx);
            MI_VPE_EXEC_FUNC(7257, MHalVpeDestroyIspInstance(pstChnRes->pIspCtx));
            if (pstSclRealPassRes->stIspPortRes.bEnable == TRUE)
                pstDevRes->stIspIsr.u32ChnNum--;
            if (pstChnRes->pstIspAfInfo)
                CamOsMemRelease(pstChnRes->pstIspAfInfo);
        }
        pstDevRes->u8CreateChnlNum--;
        pstChnRes->bCreated = FALSE;
        pstChnRes->eStatus = E_MI_VPE_CHANNEL_STATUS_DESTROYED;
        if (pstDevRes->bSupportIrq == TRUE)
        {
            if (pstDevRes->stMainSclIsr.u32ChnNum == 0)
                MI_VPE_EXEC_FUNC(7278, MHalVpeSclEnableIrq(pstDevRes->stMainSclIsr.u32IrqOffMode));
            if (pstDevRes->stSubSclIsr.u32ChnNum == 0)
                MI_VPE_EXEC_FUNC(7283, MHalVpeSclEnableIrq(pstDevRes->stSubSclIsr.u32IrqOffMode));
            if (pstDevRes->stIspIsr.u32ChnNum == 0)
            {
                DBG_KMSG(7288, "Isp disenirq mode %d \n", pstDevRes->stIspIsr.u32IrqOffMode);
                MI_VPE_EXEC_FUNC(7289, MHalVpeIspEnableIrq(pstDevRes->stIspIsr.u32IrqOffMode, FALSE));
            }
        }
        if (pstChnRes->stLdcPassRes.bLdcCreat == TRUE)
        {
            mi_ldc_DestroyOneChannel(0, pstChnRes->VpeCh);
            pstChnRes->stLdcPassRes.bLdcCreat = FALSE;
        }
        if (pstDevRes->u8CreateChnlNum == 0)
            pstDevRes->bHaveCreatRealTimeChn = FALSE;
        if (pstChnRes->pvirGetIspData)
            CamOsMemRelease(pstChnRes->pvirGetIspData);
        if (pstChnRes->pvirSetIspData)
            CamOsMemRelease(pstChnRes->pvirSetIspData);
        MI_VPE_CHN_UP_WRITE(7314, pstChnRes);
        memset(pstChnRes, 0, sizeof(MI_VPE_ChnRes_t));
        s32Ret = MI_SUCCESS;
        DBG_EXIT(7318, "");
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(7323, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_GetChannelAttr(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelAttr_t *pstVpeChAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(7332, "chnl%d\n", VpeCh);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeCh].bCreated == TRUE)
    {
        MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];

        MI_VPE_CHN_DOWN_WRITE(7338, pstChnRes);
        memcpy(pstVpeChAttr, &pstChnRes->stChnnAttr, sizeof(MI_VPE_ChannelAttr_t));
        MI_VPE_CHN_UP_WRITE(7340, pstChnRes);
        s32Ret = MI_SUCCESS;
        DBG_EXIT(7344, "chnl%d, Max(%dx%d), RunMode %d, pixel %d\n", VpeCh, pstVpeChAttr->u16MaxW, pstVpeChAttr->u16MaxH, pstVpeChAttr->eRunningMode,
                 pstVpeChAttr->ePixFmt);
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(7349, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_SetChannelAttr(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelAttr_t *pstVpeChAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];

    DBG_ENTER(7361, "chnl%d, Max(%dx%d), RunMode %d, PqEn(%d, %d, %d, %d,%d)\n", VpeCh, pstVpeChAttr->u16MaxW, pstVpeChAttr->u16MaxH,
              pstVpeChAttr->eRunningMode, pstVpeChAttr->bNrEn, pstVpeChAttr->bEdgeEn, pstVpeChAttr->bEsEn, pstVpeChAttr->bContrastEn,
              pstVpeChAttr->bUvInvert);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeCh].bCreated == TRUE)
    {
        MI_VPE_CHN_DOWN_WRITE(7367, pstChnRes);
        if (pstChnRes->stChnnAttr.u16MaxW != pstVpeChAttr->u16MaxW || pstChnRes->stChnnAttr.u16MaxH != pstVpeChAttr->u16MaxH)
        {
            DBG_ERR(7371, "Channel id: %d illegal params. Try to change static params(MaxW/MaxH).\n", VpeCh);
            s32Ret = MI_ERR_VPE_ILLEGAL_PARAM;
        }
        else
        {
            pstChnRes->stChnnAttr.bContrastEn = pstVpeChAttr->bContrastEn;
            pstChnRes->stChnnAttr.bEdgeEn = pstVpeChAttr->bEdgeEn;
            pstChnRes->stChnnAttr.bEsEn = pstVpeChAttr->bEsEn;
            pstChnRes->stChnnAttr.bNrEn = pstVpeChAttr->bNrEn;
            pstChnRes->stChnnAttr.bUvInvert = pstVpeChAttr->bUvInvert;
            s32Ret = MI_SUCCESS;
            DBG_EXIT(7382, "");
        }
        MI_VPE_CHN_UP_WRITE(7384, pstChnRes);
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(7389, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_StartChannel(MI_VPE_CHANNEL VpeCh)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnRes = &pstDevRes->astChnRes[VpeCh];

    DBG_ENTER(7401, "chnl%d\n", VpeCh);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && pstChnRes->bCreated == TRUE)
    {
        MI_VPE_CHN_DOWN_WRITE(7407, pstChnRes);
        if (pstChnRes->eStatus == E_MI_VPE_CHANNEL_STATUS_START)
        {
            MI_VPE_CHN_UP_WRITE(7410, pstChnRes);
            return MI_ERR_VPE_BUSY;
        }
        pstChnRes->eStatus = E_MI_VPE_CHANNEL_STATUS_START;
        pstChnRes->u32CurVsyncNum = pstDevRes->stIspIsr.u32VsyncCnt;
        pstChnRes->u32EndVsyncNum = pstDevRes->stIspIsr.u32VsyncCnt + 10;
        MI_SYS_BUG_ON(7425, MI_SUCCESS != mi_sys_EnableInputPort(pstDevRes->hMiDev, VpeCh, -1, 0));
        MI_SYS_BUG_ON(7426, MI_SUCCESS != mi_sys_EnableChannel(pstDevRes->hMiDev, VpeCh));
        if (pstChnRes->stSclRealPassRes.stIspPortRes.bEnable == TRUE)
            MI_SYS_BUG_ON(7430, MI_SUCCESS != mi_sys_EnableOutputPort(pstDevRes->hMiDev, VpeCh, MI_VPE_SCL_REAL_PASSID, MI_VPE_SCLREALPASS_ISPPORTID));
        MI_VPE_CHN_UP_WRITE(7433, pstChnRes);
        s32Ret = MI_SUCCESS;
        DBG_EXIT(7436, "");
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(7441, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_StopChannel(MI_VPE_CHANNEL VpeCh)
{
    MI_S32 s32Ret = MI_SUCCESS, s32AtomCnt = 0;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    DBG_ENTER(7452, "chnl%d\n", VpeCh);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && pstDevRes->astChnRes[VpeCh].bCreated == TRUE)
    {
        MI_VPE_ChnRes_t *pstChnRes = &pstDevRes->astChnRes[VpeCh];
        MI_VPE_SclRealPassRes_t *pstSclRealPassRes = &pstChnRes->stSclRealPassRes;
        MI_VPE_SclFramePassRes_t *pstSclFramePassRes = &pstChnRes->stSclFramePassRes;

        MI_VPE_CHN_DOWN_WRITE(7460, pstChnRes);
        if (pstChnRes->eStatus != E_MI_VPE_CHANNEL_STATUS_START)
        {
            MI_VPE_CHN_UP_WRITE(7464, pstChnRes);
            return MI_ERR_VPE_BUSY;
        }
        pstChnRes->eStatus = E_MI_VPE_CHANNEL_STATUS_STOP;
        MI_VPE_CHN_UP_WRITE(7470, pstChnRes);
        while (CamOsAtomicRead(&pstSclRealPassRes->stPassDebugInfo.stAtomTask) != 0 ||
               CamOsAtomicRead(&pstSclFramePassRes->stPassDebugInfo.stAtomTask) != 0 ||
               CamOsAtomicRead(&pstChnRes->stLdcPassRes.stPassDebugInfo.stAtomTask) != 0)
        {
            if (s32AtomCnt++ >= 50)
            {
                DBG_WRN(7483, "try 50, sclreal atom %d, ldc atom %d, sclframe %d not ==0\n", CamOsAtomicRead(&pstSclRealPassRes->stPassDebugInfo.stAtomTask),
                        CamOsAtomicRead(&pstChnRes->stLdcPassRes.stPassDebugInfo.stAtomTask),
                        CamOsAtomicRead(&pstSclFramePassRes->stPassDebugInfo.stAtomTask));
                break;
            }
            CamOsMsSleep(20);
        }
        MI_SYS_BUG_ON(7491, MI_SUCCESS != mi_sys_DisableChannel(pstDevRes->hMiDev, VpeCh));
        MI_SYS_BUG_ON(7492, MI_SUCCESS != mi_sys_DisableInputPort(pstDevRes->hMiDev, VpeCh, -1, 0));
        if (pstSclRealPassRes->stIspPortRes.bEnable == TRUE)
            MI_SYS_BUG_ON(7495, MI_SUCCESS != mi_sys_DisableOutputPort(pstDevRes->hMiDev, VpeCh, MI_VPE_SCL_REAL_PASSID, MI_VPE_SCLREALPASS_ISPPORTID));
        pstSclRealPassRes->stPassDebugInfo.u64LastTaskDoneTime = 0;
        pstSclFramePassRes->stPassDebugInfo.u64LastTaskDoneTime = 0;
        pstChnRes->stLdcPassRes.stPassDebugInfo.u64LastTaskDoneTime = 0;
        s32Ret = MI_SUCCESS;
        DBG_EXIT(7502, "");
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_SetChannelParam(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelPara_t *pstVpeParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    DBG_ENTER(7513, "chnl%d e3DNRLevel = %d, eHDRType = %d, mirror %d, flip %d\n", VpeCh, pstVpeParam->e3DNRLevel, pstVpeParam->eHDRType,
              pstVpeParam->bMirror, pstVpeParam->bFlip);
    if (VpeCh < MI_VPE_MAX_CHN_NUM)
    {
        pstChnRes->VpeCh = VpeCh;
        MI_VPE_CHN_DOWN_WRITE(7520, pstChnRes);
        if (pstVpeParam->e3DNRLevel < E_MI_VPE_3DNR_LEVEL3)
        {
            pstChnRes->bSetParam = TRUE;
            pstChnRes->stChnnPara.e3DNRLevel = pstVpeParam->e3DNRLevel;
            if (pstChnRes->eRotationType != E_MI_SYS_ROTATE_NONE && pstChnRes->stChnnPara.e3DNRLevel == E_MI_VPE_3DNR_LEVEL_OFF)
            {
                DBG_ERR(7530, "Rotation %d must 3dnr level %d > 0, use default 3dnrlevel 1 \n", pstChnRes->eRotationType, pstChnRes->stChnnPara.e3DNRLevel);
                pstChnRes->stChnnPara.e3DNRLevel = E_MI_VPE_3DNR_LEVEL1;
            }
        }
        else
        {
            DBG_WRN(7536, "Channel id: %d illegal params, 3dnr level %d.\n", VpeCh, pstVpeParam->e3DNRLevel);
            pstChnRes->bSetParam = TRUE;
            pstChnRes->stChnnPara.e3DNRLevel = E_MI_VPE_3DNR_LEVEL3;
        }
        if (pstVpeParam->eHDRType < E_MI_VPE_HDR_TYPE_MAX)
        {
            pstChnRes->bSetParam = TRUE;
            pstChnRes->stChnnPara.eHDRType = pstVpeParam->eHDRType;
        }
        else
        {
            DBG_WRN(7549, "Channel id: %d illegal params, hdr  %d.\n", VpeCh, pstVpeParam->eHDRType);
        }
        pstChnRes->stChnnPara.bMirror = pstVpeParam->bMirror;
        pstChnRes->stChnnPara.bFlip = pstVpeParam->bFlip;
        pstChnRes->stChnnPara.bEnLdc = pstVpeParam->bEnLdc;
        if (pstVpeParam->bEnLdc == TRUE)
        {
            if (pstChnRes->stLdcPassRes.bLdcCreat == FALSE)
            {
                mi_ldc_CreateOneChannel(0, pstChnRes->VpeCh);
                mi_ldc_RegisterIsrCallBk(_MI_VPE_LdcIsrCallBack);
                pstChnRes->stSclRealPassRes.stIspPortRes.bEnable = TRUE;
                pstChnRes->stSclRealPassRes.stIspPortRes.u8PortId = MI_VPE_SCLREALPASS_ISPPORTID;
                pstChnRes->stSclRealPassRes.stIspPortRes.ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
                pstChnRes->stPortRes[3].u8PassId = MI_VPE_LDC_PASSID;
                pstChnRes->stPortRes[3].u8PassPortId = 0;
                if (pstDevRes->stIspIsr.bEnIrq == FALSE)
                {
                    DBG_KMSG(7573, "Isp enirq mode %d \n", pstDevRes->stIspIsr.u32IrqEnMode);
                    MI_VPE_EXEC_FUNC(7574, MHalVpeIspEnableIrq(pstDevRes->stIspIsr.u32IrqEnMode, TRUE));
                    pstDevRes->stIspIsr.bEnIrq = TRUE;
                }
                pstChnRes->stLdcPassRes.bLdcCreat = TRUE;
            }
            pstChnRes->stLdcPassRes.eLdcSkipMode = E_MI_SYS_PASS_SKIP_NONE;
        }
        else
        {
            pstChnRes->stLdcPassRes.eLdcSkipMode = E_MI_SYS_PASS_SKIP_PERSISTENT;
            pstChnRes->stSclRealPassRes.stIspPortRes.ePixelFormat = pstDevRes->eSclRdmaPixel;
            pstChnRes->stPortRes[3].u8PassId = MI_VPE_SCL_REAL_PASSID;
            pstChnRes->stPortRes[3].u8PassPortId = MI_VPE_SCLREALPASS_ISPPORTID;
        }
        s32Ret = MI_SUCCESS;
        DBG_EXIT(7594, "");
        MI_VPE_CHN_UP_WRITE(7595, pstChnRes);
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(7600, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_GetChannelParam(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelPara_t *pstVpeParam)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(7610, "chnl%d\n", VpeCh);
    if (VpeCh < MI_VPE_MAX_CHN_NUM)
    {
        MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];

        MI_VPE_CHN_DOWN_WRITE(7616, pstChnRes);
        *pstVpeParam = pstChnRes->stChnnPara;
        MI_VPE_CHN_UP_WRITE(7618, pstChnRes);
        s32Ret = MI_SUCCESS;
        DBG_EXIT(7621, "");
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(7626, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_SetChannelCrop(MI_VPE_CHANNEL VpeCh, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];

    DBG_ENTER(7636, "chnl%d, crop(%d, %d, %d, %d)\n", VpeCh, pstCropInfo->u16X, pstCropInfo->u16Y, pstCropInfo->u16Width, pstCropInfo->u16Height);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && pstChnRes->bCreated == TRUE)
    {
        MI_VPE_CHN_DOWN_WRITE(7642, pstChnRes);
        if (pstChnRes->stCropWin.u16X != pstCropInfo->u16X || pstChnRes->stCropWin.u16Y != pstCropInfo->u16Y ||
            pstChnRes->stCropWin.u16Width != pstCropInfo->u16Width || pstChnRes->stCropWin.u16Height != pstCropInfo->u16Height)
        {
            pstChnRes->stCropWin.u16X = MI_VPE_ALIGN(pstCropInfo->u16X, 2);
            pstChnRes->stCropWin.u16Y = MI_VPE_ALIGN(pstCropInfo->u16Y, 2);
            pstChnRes->stCropWin.u16Width = pstCropInfo->u16Width & ~7;
            pstChnRes->stCropWin.u16Height = pstCropInfo->u16Height & ~1;
            s32Ret = MI_SUCCESS;
        }
        else
        {
            s32Ret = MI_SUCCESS;
            DBG_EXIT(7660, "");
        }
        MI_VPE_CHN_UP_WRITE(7663, pstChnRes);
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(7668, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_GetChannelCrop(MI_VPE_CHANNEL VpeCh, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];

    DBG_ENTER(7678, "chnl%d\n", VpeCh);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && pstChnRes->bCreated == TRUE)
    {
        MI_VPE_CHN_DOWN_WRITE(7684, pstChnRes);
        memcpy(pstCropInfo, &pstChnRes->stCropWin, sizeof(MI_SYS_WindowRect_t));
        MI_VPE_CHN_UP_WRITE(7686, pstChnRes);
        s32Ret = MI_SUCCESS;
        DBG_EXIT(7689, "");
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(7694, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_GetChannelRegionLuma(MI_VPE_CHANNEL VpeCh, MI_VPE_RegionInfo_t *pstRegionInfo, MI_U32 *pu32LumaData, MI_S32 s32MilliSec)
{
    DBG_ENTER(7703, "");
    DBG_EXIT(7705, "");

    return MI_SUCCESS;
}

MI_S32 MI_VPE_IMPL_SetChannelRotation(MI_VPE_CHANNEL VpeCh, MI_SYS_Rotate_e eType)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(7713, "chnl%d, RotType %d\n", VpeCh, eType);
    if (VpeCh < MI_VPE_MAX_CHN_NUM)
    {
        MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];

        MI_VPE_CHN_DOWN_WRITE(7719, pstChnRes);
        if (eType < E_MI_SYS_ROTATE_NUM)
        {
            pstChnRes->eRotationType = eType;
        }
        else
        {
            DBG_ERR(7722, "rot %d, not valid \n", eType);
        }
        if (pstChnRes->bSetParam == TRUE && pstChnRes->stChnnPara.e3DNRLevel == E_MI_VPE_3DNR_LEVEL_OFF && eType != E_MI_SYS_ROTATE_NONE)
        {
            DBG_ERR(7733, "Rotation %d must 3dnr level %d > 0, please use MI_VPE_SetChannelParam Set \n", eType, pstChnRes->stChnnPara.e3DNRLevel);
            pstChnRes->eRotationType = E_MI_SYS_ROTATE_NONE;
        }
        MI_VPE_CHN_UP_WRITE(7737, pstChnRes);
        s32Ret = MI_SUCCESS;
        DBG_EXIT(7739, "");
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(7744, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_GetChannelRotation(MI_VPE_CHANNEL VpeCh, MI_SYS_Rotate_e *pType)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(7753, "chnl %d\n", VpeCh);
    if (VpeCh < MI_VPE_MAX_CHN_NUM)
    {
        MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];

        MI_VPE_CHN_DOWN_WRITE(7759, pstChnRes);
        *pType = pstChnRes->eRotationType;
        MI_VPE_CHN_UP_WRITE(7761, pstChnRes);
        s32Ret = MI_SUCCESS;
        DBG_EXIT(7764, "");
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(7769, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 _MI_VPE_EnablePassPort(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_BOOL bEn)
{
    MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];
    MI_U8 u8PassPortId = pstChnRes->stPortRes[VpePort].u8PassPortId;
    MI_BOOL bVirPort = FALSE;
    MI_U8 i = 0;

    if (pstChnRes->stPortRes[VpePort].u8PassId == MI_VPE_SCL_REAL_PASSID)
    {
        for (i = 0; i < pstChnRes->u32VirtualPortNum; i++)
        {
            if (VpePort == pstChnRes->u32VirPort[i])
                bVirPort = TRUE;
        }
        if (bVirPort != TRUE)
        {
            if (u8PassPortId == MI_VPE_SCLREALPASS_ISPPORTID)
                pstChnRes->stSclRealPassRes.stIspPortRes.bEnable = bEn;
            else if (u8PassPortId == MI_VPE_SCLREALPASS_IRPORTID)
                pstChnRes->stSclRealPassRes.stIrPortRes.bEnable = bEn;
            else
                pstChnRes->stSclRealPassRes.stSclRes.stSclPortRes[u8PassPortId].bEnable = bEn;
        }
    }
    else if (pstChnRes->stPortRes[VpePort].u8PassId == MI_VPE_SCL_FRAME_PASSID)
    {
        MI_SYS_BUG_ON(7805, u8PassPortId >= MI_VPE_MAX_SCL_NUM);
        pstChnRes->stSclFramePassRes.stSclRes.stSclPortRes[u8PassPortId].bEnable = bEn;
    }
    else if (pstChnRes->stPortRes[VpePort].u8PassId == MI_VPE_LDC_PASSID)
    {
        MI_SYS_BUG_ON(7810, u8PassPortId > 0);
        pstChnRes->stLdcPassRes.bPortEn = bEn;
    }

    return MI_SUCCESS;
}

static const MI_SYS_WindowSize_t stDefaultPortSize[MI_VPE_MAX_SCL_NUM] = {{1920, 1080}, {1920, 1080}, {704, 576}};

static inline void _MI_VPE_SetDefPortSize(MI_VPE_ChnRes_t *pstChnRes, MI_VPE_PORT VpePort)
{
    MI_VPE_SclPortRes_t *pstSclPortRes = NULL;

    _MI_VPE_GetSclPortRes(pstChnRes->VpeCh, VpePort, &pstSclPortRes);
    pstSclPortRes->stPortMode.u16Width = stDefaultPortSize[VpePort].u16Width;
    pstSclPortRes->stPortMode.u16Height = stDefaultPortSize[VpePort].u16Height;
    pstSclPortRes->stPortMode.bFlip = FALSE;
    pstSclPortRes->stPortMode.bMirror = FALSE;
    pstSclPortRes->stPortMode.ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
    pstSclPortRes->stPortMode.eCompressMode = E_MI_SYS_COMPRESS_MODE_NONE;
    pstSclPortRes->stShowPosition.u16X = 0;
    pstSclPortRes->stShowPosition.u16Y = 0;
    pstSclPortRes->stShowPosition.u16Width = pstSclPortRes->stPortMode.u16Width;
    pstSclPortRes->stShowPosition.u16Height = pstSclPortRes->stPortMode.u16Height;
}

MI_S32 MI_VPE_IMPL_EnablePort(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnRes = &pstDevRes->astChnRes[VpeCh];
    MI_SYS_FrameBufExtraConfig_t stPortExtAlignCfg;
    MI_BOOL bIsVirPort = FALSE;
    MI_U32 i = 0;
    MI_VPE_SclPortRes_t *pstSclPortRes = NULL;

    memset(&stPortExtAlignCfg, 0, sizeof(stPortExtAlignCfg));
    DBG_ENTER(7828, "chnl %d, port %d\n", VpeCh, VpePort);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && pstChnRes->bCreated == TRUE)
    {
        if (VpePort < MI_VPE_MAX_PASS_PORT_NUM)
        {
            MI_VPE_CHN_DOWN_WRITE(7835, pstChnRes);
            if (pstChnRes->stPortRes[VpePort].bEnable == FALSE)
            {
                MI_U8 u8PassPortId = pstChnRes->stPortRes[VpePort].u8PassPortId;

                if (pstChnRes->u32VirtualPortNum)
                {
                    for (i = 0; i < 1; i++)
                    {
                        if (pstChnRes->u32VirPort[i] == VpePort)
                        {
                            bIsVirPort = TRUE;
                            break;
                        }
                    }
                    if (bIsVirPort == TRUE && pstChnRes->s32VirSrcPort[i] >= 0)
                    {
                        _MI_VPE_GetSclPortRes(VpeCh, pstChnRes->s32VirSrcPort[i], &pstSclPortRes);
                        if (pstSclPortRes->stPortMode.u16Width == 0 || pstSclPortRes->stPortMode.u16Height == 0)
                        {
                            DBG_WRN(7867, "_MI_VPE_SetDefPortSize\n");
                            _MI_VPE_SetDefPortSize(pstChnRes, pstChnRes->s32VirSrcPort[i]);
                        }
                    }
                }
                MI_SYS_BUG_ON(7872, MI_SUCCESS != mi_sys_EnableOutputPort(pstDevRes->hMiDev, VpeCh, pstChnRes->stPortRes[VpePort].u8PassId, u8PassPortId));
                pstChnRes->stPortRes[VpePort].bEnable = TRUE;
                _MI_VPE_EnablePassPort(VpeCh, VpePort, TRUE);
                stPortExtAlignCfg.u16BufHAlignment = 16;
                stPortExtAlignCfg.u16BufVAlignment = 2;
                stPortExtAlignCfg.u16BufChromaAlignment = 1;
                stPortExtAlignCfg.bClearPadding = FALSE;
                mi_sys_SetOutputPortBufExtConf(pstDevRes->hMiDev, VpeCh, pstChnRes->stPortRes[VpePort].u8PassId, pstChnRes->stPortRes[VpePort].u8PassPortId, &stPortExtAlignCfg);
            }
            else
            {
                DBG_WRN(7885, "the port has been enabled\n");
            }
            MI_VPE_CHN_UP_WRITE(7887, pstChnRes);
            s32Ret = MI_SUCCESS;
            DBG_EXIT(7890, "");
        }
        else
        {
            s32Ret = MI_ERR_VPE_INVALID_PORTID;
            DBG_ERR(7895, "Invalid port id: %d.\n", VpePort);
        }
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(7901, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_DisablePort(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort)
{
    MI_S32 s32Ret = MI_SUCCESS, s32AtomCnt = 0;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnRes = &pstDevRes->astChnRes[VpeCh];

    DBG_ENTER(7913, "chnl %d, port %d\n", VpeCh, VpePort);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && pstChnRes->bCreated == TRUE)
    {
        if (VpePort < MI_VPE_MAX_PASS_PORT_NUM)
        {
            MI_VPE_PortRes_t *pstPortRes = &pstChnRes->stPortRes[VpePort];

            if (pstPortRes->bEnable == TRUE)
            {
                CamOsAtomic_t *pAtom = (pstPortRes->u8PassId == MI_VPE_SCL_REAL_PASSID) ? &pstChnRes->stSclRealPassRes.stPortDebugInfo[pstPortRes->u8PassPortId].stAtomTask :
                                       (pstPortRes->u8PassId == MI_VPE_LDC_PASSID) ? &pstChnRes->stLdcPassRes.stPortDebugInfo.stAtomTask :
                                       (pstPortRes->u8PassId == MI_VPE_SCL_FRAME_PASSID) ? &pstChnRes->stSclFramePassRes.stPortDebugInfo[pstPortRes->u8PassPortId].stAtomTask : NULL;

                MI_SYS_BUG_ON(7927, pAtom == NULL);
                MI_VPE_CHN_DOWN_WRITE(7929, pstChnRes);
                pstPortRes->bEnable = FALSE;
                _MI_VPE_EnablePassPort(VpeCh, VpePort, FALSE);
                MI_VPE_CHN_UP_WRITE(7932, pstChnRes);
                while (CamOsAtomicRead(pAtom) != 0)
                {
                    if (s32AtomCnt++ >= 50)
                    {
                        DBG_WRN(7942, "try 50, mhal not return buffer\n");
                        break;
                    }
                    CamOsMsSleep(2);
                }
                MI_SYS_BUG_ON(7950, MI_SUCCESS != mi_sys_DisableOutputPort(pstDevRes->hMiDev, VpeCh, pstChnRes->stPortRes[VpePort].u8PassId, pstChnRes->stPortRes[VpePort].u8PassPortId));
            }
            else
            {
                DBG_WRN(7954, "the port has not been enabled\n");
            }
            s32Ret = MI_SUCCESS;
            DBG_EXIT(7958, "");
        }
        else
        {
            s32Ret = MI_ERR_VPE_INVALID_PORTID;
            DBG_ERR(7963, "Invalid port id: %d.\n", VpePort);
        }
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(7969, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_SetPortMode(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_VPE_PortMode_t *pstVpeMode)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    DBG_ENTER(7980, "chnl %d, port %d, size(%dx%d), pixel %d, compress %d, bmirror %d, bflip %d\n", VpeCh, VpePort, pstVpeMode->u16Width, pstVpeMode->u16Height,
              pstVpeMode->ePixelFormat, pstVpeMode->eCompressMode, pstVpeMode->bMirror, pstVpeMode->bFlip);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && pstDevRes->astChnRes[VpeCh].bCreated == TRUE)
    {
        MI_VPE_ChnRes_t *pstChnRes = &pstDevRes->astChnRes[VpeCh];

        if (VpePort < MI_VPE_MAX_SCL_NUM)
        {
            MI_VPE_SclPortRes_t *pstSclPortRes = NULL;

            if (pstVpeMode->u16Width == 0 || pstVpeMode->u16Height == 0)
            {
                DBG_ERR(7992, "set chn %d, port %d, width %d, height %d not support \n", VpeCh, VpePort, pstVpeMode->u16Width, pstVpeMode->u16Height);
                return MI_ERR_VPE_INVALID_PORTID;
            }
            _MI_VPE_GetSclPortRes(VpeCh, VpePort, &pstSclPortRes);
            MI_SYS_BUG_ON(7998, VpePort != 3 && pstSclPortRes == NULL);
            MI_VPE_CHN_DOWN_WRITE(8000, pstChnRes);
            if (pstChnRes->stChnnAttr.eRunningMode & (E_MI_VPE_RUN_REALTIME_MODE | E_MI_VPE_RUN_CAM_MODE | E_MI_VPE_RUN_DVR_MODE))
            {
                pstSclPortRes->stPortMode = *pstVpeMode;
                pstSclPortRes->stPortMode.u16Width = MI_VPE_ALIGN(pstVpeMode->u16Width, 8);
                pstSclPortRes->stPortMode.u16Height = MI_VPE_ALIGN(pstVpeMode->u16Height, 2);
                pstSclPortRes->stShowPosition.u16X = 0;
                pstSclPortRes->stShowPosition.u16Y = 0;
                pstSclPortRes->stShowPosition.u16Width = pstSclPortRes->stPortMode.u16Width;
                pstSclPortRes->stShowPosition.u16Height = pstSclPortRes->stPortMode.u16Height;
                if (VpePort == 0 && pstDevRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6)
                {
                    pstSclPortRes->stPortCrop.u16Width = pstSclPortRes->stPortMode.u16Width;
                    pstSclPortRes->stPortCrop.u16Height = pstSclPortRes->stPortMode.u16Height;
                }
                s32Ret = MI_SUCCESS;
                DBG_EXIT(8019, "");
            }
            MI_VPE_CHN_UP_WRITE(8021, pstChnRes);
        }
        else if (VpePort == 3)
        {
            if (pstChnRes->stSclFramePassRes.stSclRes.eSclOutPutMode == 0 && pstChnRes->stChnnAttr.bEnLdc == FALSE &&
                (pstVpeMode->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || pstVpeMode->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 ||
                 pstVpeMode->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422))
                pstChnRes->stSclRealPassRes.stIspPortRes.ePixelFormat = pstVpeMode->ePixelFormat;
            else
                DBG_ERR(8037, "port %d, scl frame output mode %d, benldc %d, pixel format %d, sclframe only use yuv422\n", VpePort,
                        pstChnRes->stSclFramePassRes.stSclRes.eSclOutPutMode, pstChnRes->stChnnAttr.bEnLdc, pstVpeMode->ePixelFormat);
        }
        else if (VpePort == 4)
        {
            DBG_WRN(8042, "port %d, ir port, width/height is src/2, pixel yuv420 nv12, auto set by internel \n", VpePort);
        }
        else
        {
            s32Ret = MI_ERR_VPE_INVALID_PORTID;
            DBG_ERR(8047, "Invalid port id: %d.\n", VpePort);
        }
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(8053, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_GetPortMode(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_VPE_PortMode_t *pstVpeMode)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(8062, "chnl%d, port%d\n", VpeCh, VpePort);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeCh].bCreated == TRUE)
    {
        MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];

        if (VpePort < MI_VPE_MAX_PASS_PORT_NUM)
        {
            MI_VPE_SclPortRes_t *pstSclPortRes = NULL;

            if (VpePort != 3)
            {
                _MI_VPE_GetSclPortRes(VpeCh, VpePort, &pstSclPortRes);
                MI_SYS_BUG_ON(8074, VpePort != 3 && pstSclPortRes == NULL);
                MI_VPE_CHN_DOWN_WRITE(8076, pstChnRes);
                *pstVpeMode = pstSclPortRes->stPortMode;
                MI_VPE_CHN_UP_WRITE(8078, pstChnRes);
            }
            else
            {
                MI_U8 u8Passid = pstChnRes->stPortRes[VpePort].u8PassId;

                memset(pstVpeMode, 0, sizeof(MI_VPE_PortMode_t));
                if (u8Passid == MI_VPE_SCL_REAL_PASSID)
                {
                    pstVpeMode->u16Width = pstChnRes->stSclRealPassRes.stIspPortRes.stIspOutPortSize.u16Width;
                    pstVpeMode->u16Height = pstChnRes->stSclRealPassRes.stIspPortRes.stIspOutPortSize.u16Height;
                    pstVpeMode->ePixelFormat = pstChnRes->stSclRealPassRes.stIspPortRes.ePixelFormat;
                }
                else if (u8Passid == MI_VPE_LDC_PASSID)
                {
                    MI_LDC_OutputPortAttr_t stLdcPortAttr;

                    memset(&stLdcPortAttr, 0, sizeof(stLdcPortAttr));
                    mi_ldc_GetOutputPortAttr(0, VpeCh, &stLdcPortAttr);
                    pstVpeMode->u16Width = stLdcPortAttr.u16Width;
                    pstVpeMode->u16Height = stLdcPortAttr.u16Height;
                    pstVpeMode->ePixelFormat = stLdcPortAttr.ePixelFmt;
                }
            }
            s32Ret = MI_SUCCESS;
            DBG_EXIT(8105, "");
        }
        else
        {
            s32Ret = MI_ERR_VPE_INVALID_PORTID;
            DBG_ERR(8110, "Invalid port id: %d.\n", VpePort);
        }
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(8116, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_Alloc_IspDataBuf(MI_U32 u32Size, void **pUserVirAddr)
{
    void *p_user = NULL;
    void *p_kern = NULL;
    MI_PHY phyaddr = 0;
    _MI_VPE_ISP_PARAM_BUF_HASH_ENTRY_t *pHashEntry = CamOsMemAlloc(sizeof(_MI_VPE_ISP_PARAM_BUF_HASH_ENTRY_t));
    _MI_VPE_ISP_PARAM_BUF_HASH_ENTRY_t *pHashEntry2 = NULL;

    DBG_ENTER(8268, "size %d \n", u32Size);
    _MI_VPE_IMPL_MiSysAlloc("IspApiDataBuf", u32Size, &phyaddr);
    if (!phyaddr)
    {
        DBG_ERR(8273, "ALLOC fail, size %d \n", u32Size);
        goto ALLOC_ERR;
    }
    mi_sys_Mmap(phyaddr, u32Size, &p_user, FALSE);
    if (p_user == NULL)
    {
        DBG_ERR(8281, "map user fail \n");
        goto MMAP_ERR;
    }
    p_kern = mi_sys_Vmap(phyaddr, u32Size, FALSE);
    if (p_kern == NULL)
    {
        DBG_ERR(8290, "unvmap p_kern fail \n");
        goto VMAP_ERR;
    }
    if (pHashEntry == NULL)
    {
        DBG_ERR(8300, "HASH entry is null \n");
        goto HASH_ERR;
    }
    pHashEntry->user_ptr = p_user;
    pHashEntry->kern_ptr = p_kern;
    pHashEntry->phyaddr = phyaddr;
    pHashEntry->u32size = u32Size;
    pHashEntry->tgid = current->tgid;
    CamOsTsemDown(&g_mi_vpe_isp_param_hash_semphore);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_mi_vpe_isp_param_buf_hash, pHashEntry2, hentry, (u32)p_user)
    {
        /* left by an earlier program with this number, the address is free again */
        if (pHashEntry2->user_ptr == p_user && pHashEntry2->tgid == current->tgid)
        {
            mi_sys_UnVmap(pHashEntry2->kern_ptr);
            _MI_VPE_IMPL_MiSysFree(pHashEntry2->phyaddr);
            CAM_OS_HASH_DEL(&pHashEntry2->hentry);
            CamOsMemRelease(pHashEntry2);
            break;
        }
    }
    CAM_OS_HASH_ADD(g_mi_vpe_isp_param_buf_hash, &pHashEntry->hentry, (u32)pHashEntry->user_ptr);
    *pUserVirAddr = p_user;
    CamOsTsemUp(&g_mi_vpe_isp_param_hash_semphore);
    DBG_EXIT(8326, "user addr %p \n", *pUserVirAddr);

    return MI_SUCCESS;

HASH_ERR:
    mi_sys_UnVmap(p_kern);
VMAP_ERR:
    mi_sys_Munmap(p_user, u32Size);
MMAP_ERR:
    _MI_VPE_IMPL_MiSysFree(phyaddr);
ALLOC_ERR:
    CamOsMemRelease(pHashEntry);

    return MI_ERR_VPE_EXIST;
}

MI_S32 MI_VPE_IMPL_Free_IspDataBuf(void *pUserBuf)
{
    _MI_VPE_ISP_PARAM_BUF_HASH_ENTRY_t *pHashEntry = NULL;

    DBG_ENTER(8334, "user addr %p \n", pUserBuf);
    CamOsTsemDown(&g_mi_vpe_isp_param_hash_semphore);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_mi_vpe_isp_param_buf_hash, pHashEntry, hentry, (u32)pUserBuf)
    {
        if (pHashEntry->user_ptr == pUserBuf && pHashEntry->tgid == current->tgid)
        {
            mi_sys_UnVmap(pHashEntry->kern_ptr);
            mi_sys_Munmap(pHashEntry->user_ptr, pHashEntry->u32size);
            _MI_VPE_IMPL_MiSysFree(pHashEntry->phyaddr);
            pHashEntry->user_ptr = NULL;
            pHashEntry->kern_ptr = NULL;
            CAM_OS_HASH_DEL(&pHashEntry->hentry);
            CamOsMemRelease(pHashEntry);
            break;
        }
    }
    CamOsTsemUp(&g_mi_vpe_isp_param_hash_semphore);
    DBG_EXIT(8357, "");

    return MI_SUCCESS;
}

/* NULL: not a buffer of MI_VPE_Alloc_IspDataBuf, or smaller than u32Size */
static void *mi_vpe_Trans_IspUserBuf_ToKernel(void *p_user, MI_U32 u32Size)
{
    _MI_VPE_ISP_PARAM_BUF_HASH_ENTRY_t *pHashEntry = NULL;

    CamOsTsemDown(&g_mi_vpe_isp_param_hash_semphore);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_mi_vpe_isp_param_buf_hash, pHashEntry, hentry, (u32)p_user)
    {
        if (pHashEntry->user_ptr == p_user && pHashEntry->tgid == current->tgid && u32Size <= pHashEntry->u32size)
        {
            CamOsTsemUp(&g_mi_vpe_isp_param_hash_semphore);
            return pHashEntry->kern_ptr;
        }
    }
    CamOsTsemUp(&g_mi_vpe_isp_param_hash_semphore);

    return NULL;
}

MI_S32 MI_VPE_IMPL_GetIspApiData(MI_VPE_IspApiHeader_t *pstIspDataHeader, void *pVirData)
{
    MI_S32 s32Ret = MI_ERR_VPE_EXIST;
    void *pIspData_KernelViraddr = NULL;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    if (pstIspDataHeader)
    {
        MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & 0x1, 10663, "Get ispdata %p data viraddr %p, chn %d, len %d, ctrlid %d\n", pstIspDataHeader, pVirData,
                          pstIspDataHeader->u32Channel, pstIspDataHeader->u32DataLen, pstIspDataHeader->u32CtrlID);
        if (pstIspDataHeader->u32Channel < MI_VPE_MAX_CHN_NUM)
        {
            MI_VPE_ChnRes_t *pstChnRes = &pstDevRes->astChnRes[pstIspDataHeader->u32Channel];

            CamOsTsemDown(&pstDevRes->stGetIspDataMutex[pstIspDataHeader->u32Channel]);
            pIspData_KernelViraddr = mi_vpe_Trans_IspUserBuf_ToKernel(pVirData, pstIspDataHeader->u32DataLen);
            if (pIspData_KernelViraddr == NULL)
            {
                if (pstIspDataHeader->u32DataLen > MI_VPE_ISP_DATA_SIZE)
                {
                    DBG_ERR(8405, "len %u too long \n", pstIspDataHeader->u32DataLen);
                    CamOsTsemUp(&pstDevRes->stGetIspDataMutex[pstIspDataHeader->u32Channel]);
                    return MI_ERR_VPE_ILLEGAL_PARAM;
                }
                if (pstChnRes->pvirGetIspData == NULL)
                {
                    pstChnRes->pvirGetIspData = CamOsMemCalloc(1, MI_VPE_ISP_DATA_SIZE);
                    if (pstChnRes->pvirGetIspData == NULL)
                    {
                        DBG_ERR(8411, "CamOsMemAlloc %d fail \n", MI_VPE_ISP_DATA_SIZE);
                        CamOsTsemUp(&pstDevRes->stGetIspDataMutex[pstIspDataHeader->u32Channel]);
                        return MI_ERR_VPE_NOMEM;
                    }
                }
                /* the answer to an earlier request may be another program's */
                memset(pstChnRes->pvirGetIspData, 0, max_t(MI_U32, pstIspDataHeader->u32DataLen, sizeof(MI_U32)));
                if (pstIspDataHeader->u32CtrlID == 0x2803 || pstIspDataHeader->u32CtrlID == 0x2e0e || pstIspDataHeader->u32CtrlID == 0x2e13 ||
                    pstIspDataHeader->u32CtrlID == 0x2e14 || pstIspDataHeader->u32CtrlID == 0x2e18)
                {
                    if (copy_from_user(pstChnRes->pvirGetIspData, pVirData, pstIspDataHeader->u32DataLen))
                    {
                        CamOsTsemUp(&pstDevRes->stGetIspDataMutex[pstIspDataHeader->u32Channel]);
                        return MI_ERR_VPE_NULL_PTR;
                    }
                }
                pIspData_KernelViraddr = pstChnRes->pvirGetIspData;
            }
            s32Ret = MHalIspApiGet(pstIspDataHeader->u32Channel, pstIspDataHeader->u32CtrlID, pstIspDataHeader->u32DataLen, pIspData_KernelViraddr);
            mi_sys_VFlushInvCache(pIspData_KernelViraddr, pstIspDataHeader->u32DataLen);
            if (pIspData_KernelViraddr == pstChnRes->pvirGetIspData
                && copy_to_user(pVirData, pIspData_KernelViraddr, pstIspDataHeader->u32DataLen))
                s32Ret = MI_ERR_VPE_NULL_PTR;
            CamOsTsemUp(&pstDevRes->stGetIspDataMutex[pstIspDataHeader->u32Channel]);
        }
        else
        {
            s32Ret = MI_ERR_VPE_EXIST;
            DBG_ERR(8445, "pstIspData->stHeader.u32Channel %d, not valid (0~%d) \n", pstIspDataHeader->u32Channel, MI_VPE_MAX_CHN_NUM);
        }
    }
    else
    {
        s32Ret = MI_ERR_VPE_EXIST;
        DBG_ERR(8450, "pstIspData null \n");
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_SetIspApiData(MI_VPE_IspApiHeader_t *pstIspDataHeader, void *pVirData)
{
    MI_S32 s32Ret = MI_ERR_VPE_EXIST;
    void *pIspData_KernelViraddr = NULL;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    if (pstIspDataHeader)
    {
        MI_VPE_DBG_PRINTK(pstDevRes->u32Dbglev & 0x1, 10736, "Get ispdata %p data viraddr %p, chn %d, len %d, ctrlid %d\n", pstIspDataHeader, pVirData,
                          pstIspDataHeader->u32Channel, pstIspDataHeader->u32DataLen, pstIspDataHeader->u32CtrlID);
        if (pstIspDataHeader->u32Channel < MI_VPE_MAX_CHN_NUM)
        {
            MI_VPE_ChnRes_t *pstChnRes = &pstDevRes->astChnRes[pstIspDataHeader->u32Channel];

            CamOsTsemDown(&pstDevRes->stSetIspDataMutex[pstIspDataHeader->u32Channel]);
            pIspData_KernelViraddr = mi_vpe_Trans_IspUserBuf_ToKernel(pVirData, pstIspDataHeader->u32DataLen);
            if (pIspData_KernelViraddr == NULL)
            {
                if (pstIspDataHeader->u32DataLen > MI_VPE_ISP_DATA_SIZE)
                {
                    DBG_ERR(8478, "len %u too long \n", pstIspDataHeader->u32DataLen);
                    CamOsTsemUp(&pstDevRes->stSetIspDataMutex[pstIspDataHeader->u32Channel]);
                    return MI_ERR_VPE_ILLEGAL_PARAM;
                }
                if (pstChnRes->pvirSetIspData == NULL)
                {
                    pstChnRes->pvirSetIspData = CamOsMemCalloc(1, MI_VPE_ISP_DATA_SIZE);
                    if (pstChnRes->pvirSetIspData == NULL)
                    {
                        DBG_ERR(8484, "CamOsMemAlloc %d fail \n", MI_VPE_ISP_DATA_SIZE);
                        CamOsTsemUp(&pstDevRes->stSetIspDataMutex[pstIspDataHeader->u32Channel]);
                        return MI_ERR_VPE_NOMEM;
                    }
                }
                memset(pstChnRes->pvirSetIspData, 0, sizeof(MI_U32));
                if (copy_from_user(pstChnRes->pvirSetIspData, pVirData, pstIspDataHeader->u32DataLen))
                {
                    CamOsTsemUp(&pstDevRes->stSetIspDataMutex[pstIspDataHeader->u32Channel]);
                    return MI_ERR_VPE_NULL_PTR;
                }
                pIspData_KernelViraddr = pstChnRes->pvirSetIspData;
            }
            s32Ret = MHalIspApiSet(pstIspDataHeader->u32Channel, pstIspDataHeader->u32CtrlID, pstIspDataHeader->u32DataLen, pIspData_KernelViraddr);
            CamOsTsemUp(&pstDevRes->stSetIspDataMutex[pstIspDataHeader->u32Channel]);
        }
        else
        {
            s32Ret = MI_ERR_VPE_EXIST;
            DBG_ERR(8503, "pstIspData->stHeader.u32Channel %d, not valid (0~%d) \n", pstIspDataHeader->u32Channel, MI_VPE_MAX_CHN_NUM);
        }
    }
    else
    {
        s32Ret = MI_ERR_VPE_EXIST;
        DBG_ERR(8508, "pstIspData null \n");
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_SetPortCrop(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_SYS_WindowRect_t *pstOutCropInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(8518, "chnl%d, port%d, crop(%u,%u,%u,%u)\n", VpeCh, VpePort, pstOutCropInfo->u16X, pstOutCropInfo->u16Y, pstOutCropInfo->u16Width, pstOutCropInfo->u16Height);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeCh].bCreated == TRUE)
    {
        if (VpePort < MI_VPE_MAX_SCL_NUM)
        {
            MI_VPE_SclPortRes_t *pstSclPortRes = NULL;
            MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];

            _MI_VPE_GetSclPortRes(VpeCh, VpePort, &pstSclPortRes);
            MI_SYS_BUG_ON(8529, (VpePort != 3) && (pstSclPortRes == NULL));
            MI_VPE_CHN_DOWN_WRITE(8531, pstChnRes);
            pstSclPortRes->stPortCrop.u16X = MI_VPE_ALIGN(pstOutCropInfo->u16X, 2);
            pstSclPortRes->stPortCrop.u16Y = MI_VPE_ALIGN(pstOutCropInfo->u16Y, 2);
            pstSclPortRes->stPortCrop.u16Width = pstOutCropInfo->u16Width / 2 * 2;
            pstSclPortRes->stPortCrop.u16Height = pstOutCropInfo->u16Height / 2 * 2;
            if (pstSclPortRes->stPortCrop.u16Width && pstSclPortRes->stPortCrop.u16Height)
                pstSclPortRes->bSetPortCrop = TRUE;
            MI_VPE_CHN_UP_WRITE(8540, pstChnRes);
            s32Ret = MI_SUCCESS;
            DBG_EXIT(8542, "");
        }
        else
        {
            s32Ret = MI_ERR_VPE_INVALID_PORTID;
            DBG_WRN(8547, "port%d, not support\n", VpePort);
        }
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_WRN(8553, "chn%d, not support\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_GetPortCrop(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_SYS_WindowRect_t *pstOutCropInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(8562, "chnl%d, port%d\n", VpeCh, VpePort);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeCh].bCreated == TRUE)
    {
        if (VpePort < MI_VPE_MAX_SCL_NUM)
        {
            MI_VPE_SclPortRes_t *pstSclPortRes = NULL;
            MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];

            _MI_VPE_GetSclPortRes(VpeCh, VpePort, &pstSclPortRes);
            MI_SYS_BUG_ON(8573, VpePort != 3 && pstSclPortRes == NULL);
            MI_VPE_CHN_DOWN_WRITE(8575, pstChnRes);
            memcpy(pstOutCropInfo, &pstSclPortRes->stPortCrop, sizeof(MI_SYS_WindowRect_t));
            MI_VPE_CHN_UP_WRITE(8577, pstChnRes);
            s32Ret = MI_SUCCESS;
            DBG_EXIT(8581, "channel %d, port%d, gerportcrop(%d,%d,%d,%d)\n", VpeCh, VpePort, pstOutCropInfo->u16X, pstOutCropInfo->u16Y, pstOutCropInfo->u16Width, pstOutCropInfo->u16Height);
        }
        else
        {
            s32Ret = MI_ERR_VPE_INVALID_PORTID;
            DBG_ERR(8586, "Invalid port id: %d.\n", VpePort);
        }
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(8592, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_SetPortShowPosition(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_SYS_WindowRect_t *pstPortPositionInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(8603, "chnl%d, port%d, PositionInfo(%u,%u,%u,%u)\n", VpeCh, VpePort, pstPortPositionInfo->u16X, pstPortPositionInfo->u16Y, pstPortPositionInfo->u16Width, pstPortPositionInfo->u16Height);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeCh].bCreated == TRUE)
    {
        MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];

        if (VpePort < MI_VPE_MAX_SCL_NUM)
        {
            MI_VPE_SclPortRes_t *pstSclPortRes = NULL;

            _MI_VPE_GetSclPortRes(VpeCh, VpePort, &pstSclPortRes);
            MI_SYS_BUG_ON(8614, VpePort != 3 && pstSclPortRes == NULL);
            MI_VPE_CHN_DOWN_WRITE(8615, pstChnRes);
            pstSclPortRes->stShowPosition.u16X = MI_VPE_ALIGN(pstPortPositionInfo->u16X, 2);
            pstSclPortRes->stShowPosition.u16Y = MI_VPE_ALIGN(pstPortPositionInfo->u16Y, 2);
            pstSclPortRes->stShowPosition.u16Width = pstPortPositionInfo->u16Width & ~7;
            pstSclPortRes->stShowPosition.u16Height = pstPortPositionInfo->u16Height & ~7;
            s32Ret = mi_sys_SetOutputPortBufClearConf(_stModRes.stDevRes.hMiDev, VpeCh, pstChnRes->stPortRes[VpePort].u8PassId, VpePort, TRUE);
            MI_VPE_CHN_UP_WRITE(8623, pstChnRes);
            DBG_EXIT(8624, "");
        }
        else
        {
            s32Ret = MI_ERR_VPE_INVALID_PORTID;
            DBG_ERR(8629, "port%d, not support\n", VpePort);
        }
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(8635, "chn%d, not support\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_GetPortShowPosition(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_SYS_WindowRect_t *pstPortPositionInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(8645, "chnl%d, port%d\n", VpeCh, VpePort);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeCh].bCreated == TRUE)
    {
        MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];

        if (VpePort < MI_VPE_MAX_SCL_NUM)
        {
            MI_VPE_SclPortRes_t *pstSclPortRes = NULL;

            _MI_VPE_GetSclPortRes(VpeCh, VpePort, &pstSclPortRes);
            MI_SYS_BUG_ON(8656, VpePort != 3 && pstSclPortRes == NULL);
            MI_VPE_CHN_DOWN_WRITE(8658, pstChnRes);
            memcpy(pstPortPositionInfo, &pstSclPortRes->stShowPosition, sizeof(MI_SYS_WindowRect_t));
            MI_VPE_CHN_UP_WRITE(8660, pstChnRes);
            s32Ret = MI_SUCCESS;
            DBG_EXIT(8663, "channel %d, port%d, gerportcrop(%d,%d,%d,%d)\n", VpeCh, VpePort, pstPortPositionInfo->u16X, pstPortPositionInfo->u16Y, pstPortPositionInfo->u16Width, pstPortPositionInfo->u16Height);
        }
        else
        {
            s32Ret = MI_ERR_VPE_INVALID_PORTID;
            DBG_ERR(8669, "Invalid port id: %d.\n", VpePort);
        }
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(8675, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_SkipFrame(MI_VPE_CHANNEL VpeCh, MI_U32 u32FrameNum)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(8686, "chnl%d, SkipFrameNum %d \n", VpeCh, u32FrameNum);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeCh].bCreated == TRUE)
    {
        MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];

        MI_VPE_CHN_DOWN_WRITE(8692, pstChnRes);
        pstChnRes->u32CurVsyncNum = _stModRes.stDevRes.stIspIsr.u32VsyncCnt;
        pstChnRes->u32EndVsyncNum = _stModRes.stDevRes.stIspIsr.u32VsyncCnt + u32FrameNum;
        MI_VPE_CHN_UP_WRITE(8696, pstChnRes);
        s32Ret = MI_SUCCESS;
        DBG_EXIT(8699, "");
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(8704, "chn%d, not support\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_LDCBegViewConfig(MI_VPE_CHANNEL VpeCh)
{
    return mi_ldc_StopChannel(0, VpeCh);
}

MI_S32 MI_VPE_IMPL_LDCEndViewConfig(MI_VPE_CHANNEL VpeCh)
{
    return mi_ldc_StartChannel(0, VpeCh);
}

MI_S32 MI_VPE_IMPL_LDCSetViewConfig(MI_VPE_CHANNEL VpeCh, void *pConfigAddr, MI_U32 u32ConfigSize)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VPE_DevRes_t *pstDevInfo = &_stModRes.stDevRes;
    void *pldcCfgBinKernelAddr = mi_vpe_Trans_IspUserBuf_ToKernel(pConfigAddr, u32ConfigSize);

    if (pldcCfgBinKernelAddr == NULL)
    {
        DBG_ERR(8732, "%p is not a buffer for it\n", pConfigAddr);
        return MI_ERR_VPE_ILLEGAL_PARAM;
    }
    s32Ret |= mi_ldc_SetConfig(0, VpeCh, pldcCfgBinKernelAddr, u32ConfigSize);
    if (pstDevInfo->eSclRdmaPixel != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        MI_LDC_OutputPortAttr_t stLdcOutputAttr;

        memset(&stLdcOutputAttr, 0, sizeof(stLdcOutputAttr));
        s32Ret |= mi_ldc_GetOutputPortAttr(0, VpeCh, &stLdcOutputAttr);
        stLdcOutputAttr.ePixelFmt = pstDevInfo->eSclRdmaPixel;
        s32Ret |= mi_ldc_SetOutputPortAttr(0, VpeCh, &stLdcOutputAttr);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_CallBackTask_Register(MI_VPE_InternalCallBackParam_t *pCallBackParam)
{
    MI_VPE_InternalCallBackParam_t *pCallBackListNode = NULL;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_S32 s32Ret = MI_SUCCESS;
    struct CamOsListHead_t *pstCBListHead = NULL;
    CamOsSpinlock_t *pstCBSpinLock = NULL;

    if (pCallBackParam == NULL)
    {
        DBG_ERR(8758, "Callbackparam %p  err \n", pCallBackParam);
        return MI_ERR_VPE_NULL_PTR;
    }
    DBG_ENTER(8764, "CallbackMode %d, IsrType %d, CallbackFunc %p, Data %lld \n", pCallBackParam->stCallBackParam.eCallBackMode, pCallBackParam->stCallBackParam.eIrqType,
              pCallBackParam->stCallBackParam.pfnCallBackFunc, pCallBackParam->stCallBackParam.u64Data);
    pCallBackListNode = CamOsMemAlloc(sizeof(MI_VPE_InternalCallBackParam_t));
    memcpy(pCallBackListNode, pCallBackParam, sizeof(MI_VPE_InternalCallBackParam_t));
    switch (pCallBackListNode->stCallBackParam.eCallBackMode)
    {
        case E_MI_VPE_CALLBACK_ISR:
            switch (pCallBackListNode->stCallBackParam.eIrqType)
            {
                case E_MI_VPE_IRQ_ISPVSYNC:
                    pstCBListHead = &pstDevRes->stCallBackList[0].stCBListHead;
                    pstCBSpinLock = &pstDevRes->stCallBackList[0].stCBSpinLock;
                    break;
                case E_MI_VPE_IRQ_ISPFRAMEDONE:
                    pstCBListHead = &pstDevRes->stCallBackList[1].stCBListHead;
                    pstCBSpinLock = &pstDevRes->stCallBackList[1].stCBSpinLock;
                    break;
                default:
                    DBG_ERR(8783, "isrtype %d no support \n", pCallBackListNode->stCallBackParam.eIrqType);
                    return MI_ERR_VPE_ILLEGAL_PARAM;
            }
            CamOsSpinLock(pstCBSpinLock);
            CAM_OS_LIST_ADD_TAIL(&pCallBackListNode->stCallBackList, pstCBListHead);
            CamOsSpinUnlock(pstCBSpinLock);
            break;
        default:
            DBG_ERR(8794, "CallBackmode %d no support \n", pCallBackListNode->stCallBackParam.eCallBackMode);
            s32Ret = MI_ERR_VPE_ILLEGAL_PARAM;
            break;
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_CallBackTask_Unregister(MI_VPE_InternalCallBackParam_t *pCallBackParam)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_S32 s32Ret = MI_SUCCESS;
    struct CamOsListHead_t *pos = NULL;
    struct CamOsListHead_t *n = NULL;
    struct CamOsListHead_t *pListHead = NULL;
    CamOsSpinlock_t *pstCallBackSpinLock = NULL;

    if (pCallBackParam == NULL)
    {
        DBG_ERR(8815, "Callbackparam %p  err \n", pCallBackParam);
        return MI_ERR_VPE_NULL_PTR;
    }
    DBG_ENTER(8821, "CallbackMode %d, IsrType %d, CallbackFunc %p, Data %lld \n", pCallBackParam->stCallBackParam.eCallBackMode, pCallBackParam->stCallBackParam.eIrqType,
              pCallBackParam->stCallBackParam.pfnCallBackFunc, pCallBackParam->stCallBackParam.u64Data);
    switch (pCallBackParam->stCallBackParam.eCallBackMode)
    {
        case E_MI_VPE_CALLBACK_ISR:
            switch (pCallBackParam->stCallBackParam.eIrqType)
            {
                case E_MI_VPE_IRQ_ISPVSYNC:
                    pListHead = &pstDevRes->stCallBackList[0].stCBListHead;
                    pstCallBackSpinLock = &pstDevRes->stCallBackList[0].stCBSpinLock;
                    break;
                case E_MI_VPE_IRQ_ISPFRAMEDONE:
                    pListHead = &pstDevRes->stCallBackList[1].stCBListHead;
                    pstCallBackSpinLock = &pstDevRes->stCallBackList[1].stCBSpinLock;
                    break;
                default:
                    DBG_ERR(8837, "isrtype %d no support \n", pCallBackParam->stCallBackParam.eIrqType);
                    return MI_ERR_VPE_ILLEGAL_PARAM;
            }
            break;
        default:
            DBG_ERR(8844, "CallBackmode %d no support \n", pCallBackParam->stCallBackParam.eCallBackMode);
            return MI_ERR_VPE_ILLEGAL_PARAM;
    }
    CAM_OS_LIST_FOR_EACH_SAFE(pos, n, pListHead)
    {
        MI_VPE_InternalCallBackParam_t *pstCallBackParam = NULL;

        pstCallBackParam = CAM_OS_LIST_ENTRY(pos, MI_VPE_InternalCallBackParam_t, stCallBackList);
        if (pstCallBackParam == NULL)
            continue;
        DBG_ENTER(8858, "List CallBack func %p, Set func %p \n", pstCallBackParam->stCallBackParam.pfnCallBackFunc, pCallBackParam->stCallBackParam.pfnCallBackFunc);
        if (pstCallBackParam->stCallBackParam.pfnCallBackFunc == pCallBackParam->stCallBackParam.pfnCallBackFunc)
        {
            CamOsSpinLock(pstCallBackSpinLock);
            CAM_OS_LIST_DEL(pos);
            CamOsSpinUnlock(pstCallBackSpinLock);
            CamOsMemRelease(pstCallBackParam);
        }
    }

    return s32Ret;
}

