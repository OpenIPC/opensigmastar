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

#define MI_VPE_MAX_CHN_NUM 3
#define MI_VPE_MAX_SCL_NUM 3
#define MI_VPE_MAX_PASS_PORT_NUM 5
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

#define DBG_ENTER(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_API, line, "\033[1;36m>>>%s[%d] \n", fmt, ##args)
#define DBG_EXIT(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_API, line, "\033[1;36m<<<%s[%d] \n", fmt, ##args)

#define MI_VPE_DBG_PRINTK(cond, line, fmt, args...)                              \
    do                                                                           \
    {                                                                            \
        if (cond)                                                                \
            CamOsPrintf(KERN_DEBUG "[%s]:[%d]" fmt, __FUNCTION__, line, ##args); \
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

#define MI_VPE_CHECK_CHNID(line, VpeCh)                                       \
    do                                                                        \
    {                                                                         \
        if ((VpeCh) > MI_VPE_MAX_CHN_NUM)                                     \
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

MS_S32 MHal_SNR_GetSwitchSensorId(MHal_SNR_PAD_ID_e eSnrPad, MS_U32 *pu32SnrId);
MS_S32 MHal_SNR_SwitchSensor(MHal_SNR_PAD_ID_e eSnrPad, MS_U32 u32SnrId);
MS_S32 MHal_VIF_InputMask(int u32VifChn, MS_BOOL bMask);
#define MI_VPE_MAX_PASS_NUM 4
#define MI_VPE_MAX_DEV_NUM 1
#define __MI_VPE_DEV_MAGIC__ 0x56504544
struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *proc_dir_entry);

static MI_VPE_ModRes_t _stModRes;
static MI_U32 gu32DefaultDropNum = 10;
module_param(gu32DefaultDropNum, int, 0644);
MODULE_PARM_DESC(gu32DefaultDropNum, "Vpe Default drop frame num");
struct _MI_VPE_ISP_PARAM_BUF_HASH_ENTRY_s
{
    struct CamOsHListNode_t hentry;
    void *user_ptr;
    void *kern_ptr;
    MI_PHY phyaddr;
    MI_U32 u32size;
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
MI_S32 MI_VPE_IMPL_StartPortZoom(MI_VPE_CHANNEL VpeCh, MI_VPE_OutputPortId_e VpePortMask, MI_VPE_ZoomAttr_t *pstZoomAttr);
MI_S32 MI_VPE_IMPL_StopPortZoom(MI_VPE_CHANNEL VpeCh, MI_VPE_OutputPortId_e VpePortMask);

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

    MI_SYS_BUG_ON(411, NULL == phyAddr);

    s32Ret = mi_sys_PrivateDevChnHeapAlloc(E_MI_MODULE_ID_VPE, 0, 0, pu8Name ? pu8Name : (MI_U8 *)"vpe-mhal", u32Size, phyAddr, FALSE);

    if (pstDevRes->stDevDbgAttr.bProtectBuff == TRUE && pu8Name != NULL
        && !strcmp((char *)pu8Name, (char *)pstDevRes->stDevDbgAttr.s8ProtectBuffName))
    {
        MS_PHYADDR phyprotect = *phyAddr;

        mi_sys_SetMiuProtect(0, 3, pstDevRes->stDevDbgAttr.s8IPClientId, (phyprotect + 0x1FFF) & ~0x1FFF,
                             (phyprotect + u32Size) & ~0x1FFF, TRUE);
        pstDevRes->stDevDbgAttr.u32ProtectBuffSize = u32Size;
        pstDevRes->stDevDbgAttr.phyProtectBuff = phyprotect;
    }

    return s32Ret;
}

static MS_S32 _MI_VPE_IMPL_MiSysFree(MS_PHYADDR phyAddr)
{
    MS_S32 s32Ret = MI_SUCCESS;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    if (pstDevRes->stDevDbgAttr.bProtectBuff == TRUE && phyAddr == pstDevRes->stDevDbgAttr.phyProtectBuff)
    {
        mi_sys_SetMiuProtect(0, 3, pstDevRes->stDevDbgAttr.s8IPClientId, (phyAddr + 0x1FFF) & ~0x1FFF,
                             (phyAddr + pstDevRes->stDevDbgAttr.u32ProtectBuffSize) & ~0x1FFF, FALSE);
    }

    s32Ret = mi_sys_PrivateDevChnHeapFree(E_MI_MODULE_ID_VPE, 0, 0, phyAddr);

    return s32Ret;
}

static MS_S32 _MI_VPE_IMPL_MiSysFlashCache(void *pVirtAddr, MS_U32 u32Size)
{
    MI_SYS_BUG_ON(457, NULL == pVirtAddr);

    return mi_sys_VFlushInvCache(pVirtAddr, u32Size);
}

static void *_MI_VPE_IMPL_MiSysMap(MS_PHYADDR u64PhyAddr, MS_U32 u32Size, MS_BOOL bCache)
{
    return mi_sys_Vmap(u64PhyAddr, u32Size, bCache);
}

static void _MI_VPE_IMPL_MiSysUnMap(void *pVirtAddr)
{
    MI_SYS_BUG_ON(469, NULL == pVirtAddr);

    mi_sys_UnVmap(pVirtAddr);
}

static MI_S32 _MI_VPE_AdjustFuncRewindStatus(MI_U64 *pu64LastRewindTime, MI_BOOL *pbOverTime)
{
    MI_U64 u64CurrentTime, u64DiffTime;

    if (*pu64LastRewindTime == 0)
    {
        MI_VPE_GET_TIME_US(*pu64LastRewindTime);
    }
    MI_VPE_GET_TIME_US(u64CurrentTime);
    u64DiffTime = MI_VPE_TIME_DIFF(u64CurrentTime, *pu64LastRewindTime);
    if (u64DiffTime > MI_VPE_MAX_REWIND_TIME_US)
    {
        *pbOverTime = TRUE;
        *pu64LastRewindTime = 0;
        DBG_WRN(492, "rewind over time %d us\n", MI_VPE_MAX_REWIND_TIME_US);
    }
    else
    {
        *pbOverTime = FALSE;
    }

    return MI_SUCCESS;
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
        DBG_ERR(519, "sys Pixel %d err\n", eSysPixelFormat);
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
            DBG_ERR(571, "sys pixel format %d err\n", eBayerId);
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
            DBG_ERR(594, "sys eBitMode %d err\n", eBitMode);
            s32Ret = MI_ERR_VPE_NOT_SUPPORT;
            break;
    }

    return s32Ret;
}

static MI_S32 _MI_VPE_TransPixelFormatToMhal(MI_SYS_PixelFormat_e eSysPixelFormat, MHalPixelFormat_e *peMhalPixel,
                                             MHalDataPrecision_e *peMhalPre)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_SYS_BayerId_e eBayerId = E_MI_SYS_PIXEL_BAYERID_MAX;
    MI_SYS_DataPrecision_e eBitMode = E_MI_SYS_DATA_PRECISION_MAX;

    if (eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || eSysPixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420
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
            DBG_ERR(621, "Trans pixelformat %d To BayerId Fail\n", eSysPixelFormat);
        }
        s32Ret = _MI_VPE_TransMIPixelFrmotToMhal(eBayerId, eBitMode, peMhalPixel, peMhalPre);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(627, "Trans bayerid %d, bitmode %d To mhal Fail\n", eBayerId, eBitMode);
        }
    }

    return s32Ret;
}

static MI_S32 _MI_VPE_TransSensorBindIdToMhal(MI_VPE_SensorChannel_e eSensorBindId, MHalVpeSensorID_e *peSensorBind)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (eSensorBindId)
    {
        case E_MI_VPE_SENSOR_INVALID:
            *peSensorBind = E_MHAL_VPE_SENSOR_INVALID;
            break;
        case E_MI_VPE_SENSOR0:
            *peSensorBind = E_MHAL_VPE_SENSOR0;
            break;
        case E_MI_VPE_SENSOR1:
            *peSensorBind = E_MHAL_VPE_SENSOR1;
            break;
        case E_MI_VPE_SENSOR2:
            *peSensorBind = E_MHAL_VPE_SENSOR2;
            break;
        case E_MI_VPE_SENSOR3:
            *peSensorBind = E_MHAL_VPE_SENSOR3;
            break;
        default:
            DBG_ERR(657, "invalid eSensorBindId %d \n", eSensorBindId);
            s32Ret = MI_ERR_VPE_ILLEGAL_PARAM;
            break;
    }

    return s32Ret;
}

static MI_S32 _MI_VPE_TransHdrTypeToMhal(MI_VPE_HDRType_e eHDRType, MHalHDRType_e *peHDRMode)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (eHDRType)
    {
        case E_MI_VPE_HDR_TYPE_OFF:
        case E_MI_VPE_HDR_TYPE_SLF_LONG:
        case E_MI_VPE_HDR_TYPE_SLF_SHORT:
            *peHDRMode = E_MHAL_HDR_TYPE_OFF;
            break;
        case E_MI_VPE_HDR_TYPE_VC:
            *peHDRMode = E_MHAL_HDR_TYPE_VC;
            break;
        case E_MI_VPE_HDR_TYPE_DOL:
            *peHDRMode = E_MHAL_HDR_TYPE_DOL;
            break;
        case E_MI_VPE_HDR_TYPE_EMBEDDED:
            *peHDRMode = E_MHAL_HDR_TYPE_EMBEDDED;
            break;
        case E_MI_VPE_HDR_TYPE_LI:
            *peHDRMode = E_MHAL_HDR_TYPE_LI;
            break;
        default:
            DBG_ERR(689, "invalid eHDRType %d \n", eHDRType);
            s32Ret = MI_ERR_VPE_ILLEGAL_PARAM;
            break;
    }

    return s32Ret;
}

static MI_S32 _MI_VPE_TransPortMaskToPortId(MI_VPE_OutputPortId_e ePortId, MI_VPE_PORT *pVpePortId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    switch (ePortId)
    {
        case E_MI_VPE_OUTPUT_PORT0:
            *pVpePortId = 0;
            break;
        case E_MI_VPE_OUTPUT_PORT1:
            *pVpePortId = 1;
            break;
        case E_MI_VPE_OUTPUT_PORT2:
            *pVpePortId = 2;
            break;
        default:
            DBG_ERR(713, "portmask 0x%x not support \n", ePortId);
            s32Ret = MI_ERR_VPE_ILLEGAL_PARAM;
            break;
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

static MI_BOOL _MI_VPE_CheckInputChanged(MI_U32 u32ChnId, mi_vpe_InBuffInfo_t *pstRealSrcWin, MI_SYS_BufInfo_t *pstBuffInfo)
{
    MI_BOOL bRet = FALSE;
    MI_U16 u16InputWidth = 0, u16InputHeight = 0;
    MI_U32 u32Stride = 0;
    MI_SYS_CompressMode_e eInputComPressMode = E_MI_SYS_COMPRESS_MODE_NONE;
    MI_SYS_PixelFormat_e eInputPixel = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;

    if (pstBuffInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        u16InputWidth = pstBuffInfo->stFrameData.stContentCropWindow.u16Width;
        u16InputHeight = pstBuffInfo->stFrameData.stContentCropWindow.u16Height;
        eInputComPressMode = pstBuffInfo->stFrameData.eCompressMode;
        eInputPixel = pstBuffInfo->stFrameData.ePixelFormat;
        u32Stride = pstBuffInfo->stFrameData.u32Stride[0];
    }
    else if (pstBuffInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        u16InputWidth = pstBuffInfo->stFrameDataMultiPlane.stSubPlanes[0].u16Width;
        u16InputHeight = pstBuffInfo->stFrameDataMultiPlane.stSubPlanes[0].u16Height;
        eInputComPressMode = pstBuffInfo->stFrameDataMultiPlane.stSubPlanes[0].eCompressMode;
        eInputPixel = pstBuffInfo->stFrameDataMultiPlane.stSubPlanes[0].ePixelFormat;
        u32Stride = pstBuffInfo->stFrameDataMultiPlane.stSubPlanes[0].u16Stride[0];
    }
    else
    {
        DBG_ERR(838, "chn %d, input buffer type %d err \n", u32ChnId, pstBuffInfo->eBufType);
    }

    if (pstRealSrcWin->u16Width != u16InputWidth || pstRealSrcWin->u16Height != u16InputHeight
        || pstRealSrcWin->eCompressMode != eInputComPressMode || pstRealSrcWin->ePixelFormat != eInputPixel)
    {
        DBG_KMSG(850, "chn %d, input change, (width,height,compress,pixel): org(%d,%d,%d,%d), cur(%d,%d,%d,%d) \n", u32ChnId,
                 pstRealSrcWin->u16Width, pstRealSrcWin->u16Height, pstRealSrcWin->eCompressMode, pstRealSrcWin->ePixelFormat, u16InputWidth,
                 u16InputHeight, eInputComPressMode, eInputPixel);
        pstRealSrcWin->u16Width = u16InputWidth;
        pstRealSrcWin->u16Height = u16InputHeight;
        pstRealSrcWin->eCompressMode = eInputComPressMode;
        pstRealSrcWin->ePixelFormat = eInputPixel;
        bRet = TRUE;
    }
    pstRealSrcWin->u32Stride[0] = u32Stride;

    return bRet;
}

static MI_BOOL _MI_VPE_CheckRotationChanged(MI_U32 chnId)
{
    MI_BOOL bRet = FALSE;
    MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[chnId];

    if (pstChnRes->eRealRotationType != pstChnRes->eMutexRotationType)
    {
        DBG_KMSG(872, "chn %d, rot change eRealRotationType: %d, eRotationType: %d.\n", chnId, pstChnRes->eRealRotationType,
                 pstChnRes->eMutexRotationType);
        pstChnRes->eRealRotationType = pstChnRes->eMutexRotationType;
        bRet = TRUE;
    }

    return bRet;
}

static MI_BOOL _MI_VPE_CheckIspMirrorFlipChanged(MI_U32 chnId)
{
    MI_BOOL bRet = FALSE;
    MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[chnId];

    if (pstChnRes->bRealIspMirror != pstChnRes->stMutexChnnPara.bMirror || pstChnRes->bRealIspFlip != pstChnRes->stMutexChnnPara.bFlip)
    {
        DBG_KMSG(886, "chn %d, isp mirror/flip change, realmirror/flip  %d/%d, mirror/flip %d/%d\n", chnId, pstChnRes->bRealIspMirror,
                 pstChnRes->bRealIspFlip, pstChnRes->stMutexChnnPara.bMirror, pstChnRes->stMutexChnnPara.bFlip);
        pstChnRes->bRealIspMirror = pstChnRes->stMutexChnnPara.bMirror;
        pstChnRes->bRealIspFlip = pstChnRes->stMutexChnnPara.bFlip;
        bRet = TRUE;
    }

    return bRet;
}

static MHalVpeIspRotationType_e _MI_VPE_GetIspRotType(MI_BOOL bMirror, MI_BOOL bFlip, MI_SYS_Rotate_e eRot)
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
        DBG_ERR(949, "ROT %d, mirror %d, flip %d err param \n", eRot, bMirror, bFlip);
    }

    return eMhalIspRotType;
}

static MI_BOOL _MI_VPE_CheckChannelCropChanged(MI_U32 chnId, MI_U16 u16SrcWidth, MI_U16 u16SrcHeight)
{
    MI_BOOL bRet = FALSE;
    MI_SYS_WindowRect_t stRealCrop;
    MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[chnId];

    if (pstChnRes->stMutexCropWin.u16Width && pstChnRes->stMutexCropWin.u16Height)
    {
        stRealCrop = pstChnRes->stMutexCropWin;
        if (stRealCrop.u16X + stRealCrop.u16Width > u16SrcWidth)
        {
            DBG_ERR(969, "Channel Crop x %d, width %d > src width %d \n", stRealCrop.u16X, pstChnRes->stMutexCropWin.u16Width, u16SrcWidth);
            stRealCrop.u16X = 0;
            stRealCrop.u16Width = u16SrcWidth;
            pstChnRes->stCropWin.u16X = 0;
            pstChnRes->stCropWin.u16Width = u16SrcWidth;
        }
        if (stRealCrop.u16Y + stRealCrop.u16Height > u16SrcHeight)
        {
            DBG_ERR(984, "Channel Crop y %d, height %d > src height %d \n", stRealCrop.u16Y, pstChnRes->stMutexCropWin.u16Height, u16SrcHeight);
            stRealCrop.u16Y = 0;
            stRealCrop.u16Height = u16SrcHeight;
            pstChnRes->stCropWin.u16Y = 0;
            pstChnRes->stCropWin.u16Height = u16SrcHeight;
        }
        stRealCrop.u16X = MI_VPE_ALIGN(stRealCrop.u16X, 2);
        stRealCrop.u16Y = MI_VPE_ALIGN(stRealCrop.u16Y, 2);
        stRealCrop.u16Width = stRealCrop.u16Width & ~1;
        stRealCrop.u16Height = stRealCrop.u16Height & ~1;
        if (pstChnRes->stRealHWCrop.u16Width != stRealCrop.u16Width || pstChnRes->stRealHWCrop.u16Height != stRealCrop.u16Height
            || pstChnRes->stRealHWCrop.u16X != stRealCrop.u16X || pstChnRes->stRealHWCrop.u16Y != stRealCrop.u16Y)
        {
            DBG_KMSG(1008, "channel %d crop change,src(%dx%d) org crop(%d, %d, %d, %d), cur Crop(%d, %d, %d, %d) \n", chnId, u16SrcWidth,
                     u16SrcHeight, pstChnRes->stRealHWCrop.u16X, pstChnRes->stRealHWCrop.u16Y, pstChnRes->stRealHWCrop.u16Width,
                     pstChnRes->stRealHWCrop.u16Height, stRealCrop.u16X, stRealCrop.u16Y, stRealCrop.u16Width, stRealCrop.u16Height);
            pstChnRes->stRealHWCrop = stRealCrop;
            bRet = TRUE;
        }
    }

    return bRet;
}

static MHalVpeWDMAType_e MI_VPE_GetDmaType(MI_VPE_SclPortRes_t *pstPortRes)
{
    MHalVpeWDMAType_e eDmaType = E_MHAL_VPE_WDMA_TYPE_NORMAL;

    switch (pstPortRes->stBindSetting.u32BindMode)
    {
        case E_MI_SYS_BIND_TYPE_FRAME_BASE:
            eDmaType = E_MHAL_VPE_WDMA_TYPE_NORMAL;
            break;
        case E_MI_SYS_BIND_TYPE_REALTIME:
            eDmaType = E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_IMI;
            break;
        case E_MI_SYS_BIND_TYPE_HW_AUTOSYNC:
        case E_MI_SYS_BIND_TYPE_HW_RING:
            if (pstPortRes->ePortBackEndType == E_MI_VPE_PORT_VENC_ES)
                eDmaType = E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING;
            else if (pstPortRes->ePortBackEndType == E_MI_VPE_PORT_VENC_JPEG)
                eDmaType = E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_RING_EMI;
            break;
        default:
            DBG_ERR(1050, "port%d, bindmode %d, err \n", pstPortRes->u8PortId, pstPortRes->stBindSetting.u32BindMode);
            break;
    }

    if (pstPortRes->u16RealMatchLine)
    {
        if (pstPortRes->stBindSetting.u32BindMode != E_MI_SYS_BIND_TYPE_FRAME_BASE)
        {
            DBG_ERR(1058, "Err setting !! low latency mode only support normal frame mode.force Low latency mode. Match line %d,bindType is %d\n",
                    pstPortRes->u16RealMatchLine, pstPortRes->stBindSetting.u32BindMode);
        }
        eDmaType = E_MHAL_VPE_WDMA_TYPE_LOW_LATENCY;
    }

    return eDmaType;
}

MI_S32 _MI_VPE_CheckPortCropInfo(MI_VPE_SclRes_t *pstSclRes, MI_U8 u8PortId, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                 MI_SYS_WindowRect_t *pstPortCropInfo)
{
    MI_SYS_WindowSize_t stSrcWin;

    stSrcWin.u16Width = pstSclRes->stSclInputCfg.u16Width;
    stSrcWin.u16Height = pstSclRes->stSclInputCfg.u16Height;
    if (u8PortId == 2 && pstOutputTask->pastOutputPortBufInfo[1]
        && (pstSclRes->u32SclOutPutMode & E_MHAL_SCL_OUTPUT_MODE_SCALING_2LEVEL_MODE))
    {
        stSrcWin.u16Width = pstOutputTask->pastOutputPortBufInfo[1]->stFrameData.u16Width;
        stSrcWin.u16Height = pstOutputTask->pastOutputPortBufInfo[1]->stFrameData.u16Height;
    }

    if (pstPortCropInfo->u16X + pstPortCropInfo->u16Width > stSrcWin.u16Width)
    {
        DBG_ERR(1086, "port %d set portcrop x %d, width %d > srcwin width %d use src rect\n", u8PortId, pstPortCropInfo->u16X,
                pstPortCropInfo->u16Width, stSrcWin.u16Width);
        pstPortCropInfo->u16X = 0;
        pstPortCropInfo->u16Width = stSrcWin.u16Width;
        pstSclRes->stSclPortRes[u8PortId].stPortCrop.u16X = 0;
        pstSclRes->stSclPortRes[u8PortId].stPortCrop.u16Width = stSrcWin.u16Width;
    }
    if (pstPortCropInfo->u16Y + pstPortCropInfo->u16Height > stSrcWin.u16Height)
    {
        DBG_ERR(1096, "port %d set portcrop  y %d, height %d > srcwin height %d use src rect\n", u8PortId, pstPortCropInfo->u16Y,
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
        DBG_KMSG(1114, "port %d mirror/flip change, org(%d,%d), cur(%d,%d)\n", pstSclPortRes->u8PortId, pstSclPortRes->stRealPortMode.bMirror,
                 pstSclPortRes->stRealPortMode.bFlip, pstSclPortRes->stMutexPortMode.bMirror, pstSclPortRes->stMutexPortMode.bFlip);
        pstSclPortRes->stRealPortMode.bMirror = pstSclPortRes->stMutexPortMode.bMirror;
        pstSclPortRes->stRealPortMode.bFlip = pstSclPortRes->stMutexPortMode.bFlip;
        bRet = TRUE;
    }

    return bRet;
}

MI_S32 _MI_VPE_GetSclResForMhalPort(MI_VPE_CHANNEL VpeCh, MI_U8 u8SclId, MI_VPE_SclPortRes_t **pstSclPortRes)
{
    MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];
    MI_U8 u8PassId = 0;

    if (u8SclId < MI_VPE_MAX_SCL_NUM)
    {
        u8PassId = pstChnRes->stMhalSclPortInfo[u8SclId].u8PassId;
        *pstSclPortRes = u8PassId == MI_VPE_SCL_REAL_PASSID ? &pstChnRes->stSclRealPassRes.stSclRes.stSclPortRes[u8SclId] :
                         u8PassId == MI_VPE_SCL_FRAME_PASSID ? &pstChnRes->stSclFramePassRes.stSclRes.stSclPortRes[u8SclId] :
                         u8PassId == MI_VPE_SCL_YUVREAL_PASSID ? &pstChnRes->stSclYuvRealRes.stSclRes.stSclPortRes[u8SclId] : NULL;
    }
    else
    {
        *pstSclPortRes = NULL;
        DBG_ERR(1141, "chn %d, scl %d, pass %d getsclport fail\n", VpeCh, u8SclId, u8PassId);
    }

    return MI_SUCCESS;
}

MI_S32 _MI_VPE_GetSclResForMiPort(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_VPE_SclPortRes_t **pstSclPortRes)
{
    MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];
    MI_U8 u8SclId = pstChnRes->stPortRes[VpePort].u8MhalSclId;

    _MI_VPE_GetSclResForMhalPort(VpeCh, u8SclId, pstSclPortRes);
    if (*pstSclPortRes == NULL)
    {
        DBG_ERR(1155, "chn %d, port %d, sclid %d getsclportres fail\n", VpeCh, VpePort, u8SclId);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VPE_SetAECrop(MI_VPE_CHANNEL VpeChn, MI_SYS_WindowRect_t stCropWin)
{
    MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeChn];
    void *pstData = NULL;
    MI_U32 u32DataLen = 0;
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 u32IspChn = VpeChn;
    MI_SYS_WindowRect_t stImgCropRange;

    stImgCropRange.u16X = stCropWin.u16X * 1023 / (MI_S32)pstChnRes->stRealIspInputCfg.u32Width;
    stImgCropRange.u16Y = stCropWin.u16Y * 1023 / (MI_S32)pstChnRes->stRealIspInputCfg.u32Height;
    stImgCropRange.u16Width = stCropWin.u16Width * 1023 / (MI_S32)pstChnRes->stRealIspInputCfg.u32Width;
    stImgCropRange.u16Height = stCropWin.u16Height * 1023 / (MI_S32)pstChnRes->stRealIspInputCfg.u32Height;
    u32DataLen = sizeof(MI_SYS_WindowRect_t);
    pstData = CamOsMemAlloc(u32DataLen);
    memcpy(pstData, &stImgCropRange, sizeof(MI_SYS_WindowRect_t));
    s32Ret = MHalIspApiSet(u32IspChn, 0x2e22, u32DataLen, pstData);
    s32Ret = MHalIspApiSet(u32IspChn, 0x2e23, u32DataLen, pstData);
    CamOsMemRelease(pstData);

    return s32Ret;
}

static MI_S32 _MI_VPE_GetPortNextZoomIndex(MI_VPE_SclPortRes_t *pstSclPortRes, MI_U32 u32CurIndex, MI_U32 *pu32NextIndex)
{
    MI_VPE_ZoomAttr_t *pstZoomAttr = &pstSclPortRes->stZoomAttr;

    if (pstSclPortRes->eZoomMode == E_MI_VPE_PORT_ZOOM_INCREASE_MODE)
        *pu32NextIndex = (pstSclPortRes->u32CurZoomIndex < pstZoomAttr->u32ToEntryIndex && u32CurIndex < pstZoomAttr->u32ToEntryIndex) ?
                         u32CurIndex + 1 : u32CurIndex;
    else if (pstSclPortRes->eZoomMode == E_MI_VPE_PORT_ZOOM_DECLINE_MODE)
        *pu32NextIndex = (pstSclPortRes->u32CurZoomIndex > pstZoomAttr->u32ToEntryIndex && u32CurIndex > pstZoomAttr->u32ToEntryIndex) ?
                         u32CurIndex - 1 : u32CurIndex;
    else if (pstSclPortRes->eZoomMode == E_MI_VPE_PORT_ZOOM_DIRECT_MODE)
        *pu32NextIndex = pstZoomAttr->u32FromEntryIndex;

    return MI_SUCCESS;
}

static MI_S32 _MI_VPE_SetPortSmoothZoom(MI_VPE_CHANNEL VpeChn, MI_VPE_SclPortRes_t *pstSclPortRes,
                                        mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeChn];
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_U32 u32Index = 0;
    MI_U32 u32NextIndex = 0;
    MI_U8 u8SensorId = 0;

    if (pstSclPortRes->pVirZoomTable && pstSclPortRes->u32EntryNum && pstSclPortRes->eZoomStatus == E_MI_VPE_ZOOM_STATUS_START)
    {
        u8SensorId = (pstChnRes->stChnnAttr.u32SensorBindMask & E_MI_VPE_SENSOR0) ? 0 :
                     (pstChnRes->stChnnAttr.u32SensorBindMask & E_MI_VPE_SENSOR1) ? 1 :
                     (pstChnRes->stChnnAttr.u32SensorBindMask & E_MI_VPE_SENSOR2) ? 2 : 3;
        if (pstSclPortRes->bStartFirst == TRUE)
        {
            MI_U32 u32FromIndex = pstSclPortRes->stZoomAttr.u32FromEntryIndex;
            MI_U32 u32CurSensorId = 0;

            u32Index = pstSclPortRes->u32CurZoomIndex;
            u32NextIndex = u32FromIndex;
            MHal_SNR_GetSwitchSensorId(u8SensorId, &u32CurSensorId);
            if (pstSclPortRes->pVirZoomTable[u32FromIndex].u8ZoomSensorId != u32CurSensorId)
            {
                pstSclPortRes->eZoomStatus = E_MI_VPE_ZOOM_STATUS_NEEDCHANGE_SNR;
            }
            pstSclPortRes->bStartFirst = FALSE;
        }
        else
        {
            u32NextIndex = pstSclPortRes->u32NextZoomIndex;
        }

        if (pstSclPortRes->eZoomStatus != E_MI_VPE_ZOOM_STATUS_NEEDCHANGE_SNR)
        {
            u32Index = u32NextIndex;
            _MI_VPE_GetPortNextZoomIndex(pstSclPortRes, u32Index, &u32NextIndex);
            if (u32Index < pstSclPortRes->u32EntryNum)
            {
                pstSclPortRes->stPortCrop = pstSclPortRes->pVirZoomTable[u32Index].stCropWin;
                pstSclPortRes->stMutexPortCrop = pstSclPortRes->pVirZoomTable[u32Index].stCropWin;
                _MI_VPE_SetAECrop(VpeChn, pstSclPortRes->stMutexPortCrop);
                pstSclPortRes->bEnable = TRUE;
                MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_ZOOM, 1257,
                                  "curindex %d, crop(%d, %d, %d, %d), sensorid %d\n", u32Index,
                                  pstSclPortRes->pVirZoomTable[u32Index].stCropWin.u16X, pstSclPortRes->pVirZoomTable[u32Index].stCropWin.u16Y,
                                  pstSclPortRes->pVirZoomTable[u32Index].stCropWin.u16Width,
                                  pstSclPortRes->pVirZoomTable[u32Index].stCropWin.u16Height,
                                  pstSclPortRes->pVirZoomTable[u32Index].u8ZoomSensorId);
                MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_ZOOM, 1261,
                                  "u32NextIndex %d, crop(%d, %d, %d, %d), sensorid %d\n", u32NextIndex,
                                  pstSclPortRes->pVirZoomTable[u32NextIndex].stCropWin.u16X,
                                  pstSclPortRes->pVirZoomTable[u32NextIndex].stCropWin.u16Y,
                                  pstSclPortRes->pVirZoomTable[u32NextIndex].stCropWin.u16Width,
                                  pstSclPortRes->pVirZoomTable[u32NextIndex].stCropWin.u16Height,
                                  pstSclPortRes->pVirZoomTable[u32NextIndex].u8ZoomSensorId);
                if (pstSclPortRes->pVirZoomTable[u32Index].u8ZoomSensorId != pstSclPortRes->pVirZoomTable[u32NextIndex].u8ZoomSensorId)
                {
                    pstSclPortRes->eZoomStatus = E_MI_VPE_ZOOM_STATUS_NEEDCHANGE_SNR;
                }
                MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_ZOOM, 1271, "ZOOM status %d \n", pstSclPortRes->eZoomStatus);
            }
            else
            {
                DBG_ERR(1275, "zoom index %d over range entry num %d \n", u32Index, pstSclPortRes->u32EntryNum);
            }
        }

        if (pstSclPortRes->eZoomStatus == E_MI_VPE_ZOOM_STATUS_NEEDCHANGE_SNR)
        {
            pstSclPortRes->u16ZoomChangeSnrTaskFence = pstOutputTask->u16TaskFence;
            pstChnRes->eStatus = E_MI_VPE_CHANNEL_STATUS_STOP;
        }
        pstSclPortRes->u32CurZoomIndex = u32Index;
        pstSclPortRes->u32NextZoomIndex = u32NextIndex;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VPE_SclAttrConfig(MI_VPE_SclRes_t *pstSclRes, MI_U8 u8PortId, MI_U8 u8MhalPortId, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                    MI_VPE_ChnRes_t *pstChnRes)
{
    MI_VPE_SclPortRes_t *pstSclPortRes = NULL;
    MHalVpeDmaPort_e eMhalPort = (MHalVpeDmaPort_e)u8MhalPortId;
    MI_U32 u32Width, u32Height;
    MI_SYS_FrameData_t *pstFrameData;
    MHalVpeSclPreCropConfig_t stSclPreCrop;
    MHalVpeWDMAType_e eWdmaType;

    memset(&stSclPreCrop, 0, sizeof(MHalVpeSclPreCropConfig_t));
    if (u8PortId >= MI_VPE_MAX_PASS_PORT_NUM || eMhalPort > E_MHAL_SCL_OUTPUT_PORT2)
    {
        DBG_ERR(1303, "Unsupported portID:%d, SrcportID\n", u8PortId, eMhalPort);
        return MI_SUCCESS;
    }

    pstFrameData = &pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFrameData;
    _MI_VPE_GetSclResForMhalPort(pstOutputTask->u32ChnId, u8MhalPortId, &pstSclPortRes);
    u32Width = pstSclPortRes->stMutexShowPosition.u16Width;
    u32Height = pstSclPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_HW_RING ? pstFrameData->u16RingBufRealTotalHeight :
                pstSclPortRes->stMutexShowPosition.u16Height;
    eWdmaType = MI_VPE_GetDmaType(pstSclPortRes);
    if (pstSclPortRes->stRealPortMode.ePixelFormat != pstFrameData->ePixelFormat || pstSclPortRes->eWdmaType != eWdmaType
        || pstSclPortRes->u16RealMatchLine != pstOutputTask->au32LowLatenyParam[u8PortId])
    {
        MHalVpeSclDmaConfig_t stDmaCfg;

        memset(&stDmaCfg, 0, sizeof(MHalVpeSclDmaConfig_t));
        pstSclPortRes->eWdmaType = eWdmaType;
        pstSclPortRes->u16RealMatchLine = pstOutputTask->au32LowLatenyParam[u8PortId];
        stDmaCfg.u16MatchLine = pstSclPortRes->u16RealMatchLine;
        if (stDmaCfg.u16MatchLine > u32Height)
        {
            DBG_ERR(1339, "MatchLine is %d >  height %d\n", pstSclPortRes->u16RealMatchLine, u32Height);
            return MI_SUCCESS;
        }
        stDmaCfg.enCompress = (MHalPixelCompressMode_e)pstFrameData->eCompressMode;
        stDmaCfg.enFormat = (MHalPixelFormat_e)pstFrameData->ePixelFormat;
        stDmaCfg.enPort = eMhalPort;
        stDmaCfg.enWdmaType = eWdmaType;
        DBG_KMSG(1348, "chn %d pass %d MHalVpeSclDmaPortConfig: enPort: %d, enCompress: %d, enFormat: %d, dmatype %d，MatchLine %d\n", pstOutputTask->u32ChnId, pstChnRes->stMhalSclPortInfo[eMhalPort].u8PassId, stDmaCfg.enPort, stDmaCfg.enCompress,
                 stDmaCfg.enFormat, stDmaCfg.enWdmaType, stDmaCfg.u16MatchLine);
        if (MHalVpeSclDmaPortConfig(pstSclRes->pSclCtx, &stDmaCfg) != TRUE)
        {
            DBG_ERR(1358, "Ch: %d sclport %d set SclDmaPortConfig fail.\n", pstChnRes->VpeCh, eMhalPort);
        }
        else
        {
            pstSclPortRes->stRealPortMode.ePixelFormat = pstFrameData->ePixelFormat;
        }
    }

    if (pstSclPortRes->stRealPortMode.u16Width != u32Width || pstSclPortRes->stRealPortMode.u16Height != u32Height)
    {
        MHalVpeSclOutputSizeConfig_t stOutputSize;

        pstSclPortRes->stRealPortMode.u16Width = u32Width;
        pstSclPortRes->stRealPortMode.u16Height = u32Height;
        stOutputSize.enOutPort = eMhalPort;
        stOutputSize.u16Width = u32Width;
        stOutputSize.u16Height = u32Height;
        DBG_KMSG(1375, "chn %d pass %d MHalVpeSclPortSizeConfig: enOutPort: %d, u16Width: %u, u16Height: %d\n", pstOutputTask->u32ChnId,
                 pstChnRes->stMhalSclPortInfo[eMhalPort].u8PassId, stOutputSize.enOutPort, stOutputSize.u16Width, stOutputSize.u16Height);
        MI_VPE_EXEC_FUNC(1378, MHalVpeSclPortSizeConfig(pstSclRes->pSclCtx, &stOutputSize));
    }

    if (pstSclPortRes->stMutexPortCrop.u16X != pstSclPortRes->stRealPortCrop.u16X
        || pstSclPortRes->stMutexPortCrop.u16Y != pstSclPortRes->stRealPortCrop.u16Y
        || pstSclPortRes->stMutexPortCrop.u16Width != pstSclPortRes->stRealPortCrop.u16Width
        || pstSclPortRes->stMutexPortCrop.u16Height != pstSclPortRes->stRealPortCrop.u16Height
        || pstSclPortRes->bPortCropEnable == FALSE)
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
        pstSclPortRes->bPortCropEnable = stSclPreCrop.stCropInfo.bCropEn;
        pstSclPortRes->stRealPortCrop = pstSclPortRes->stMutexPortCrop;
        stSclPreCrop.enPort = eMhalPort;
        stSclPreCrop.stCropInfo.stCropWin.u16X = pstSclPortRes->stRealPortCrop.u16X;
        stSclPreCrop.stCropInfo.stCropWin.u16Y = pstSclPortRes->stRealPortCrop.u16Y;
        stSclPreCrop.stCropInfo.stCropWin.u16Width = pstSclPortRes->stRealPortCrop.u16Width;
        stSclPreCrop.stCropInfo.stCropWin.u16Height = pstSclPortRes->stRealPortCrop.u16Height;
        DBG_KMSG(1404, "chn %d, pass %d MHalVpeSclPreCropConfig port%d realcrop enable %d (%d,%d,%d,%d)\n", pstOutputTask->u32ChnId,
                 pstChnRes->stMhalSclPortInfo[eMhalPort].u8PassId, stSclPreCrop.enPort, stSclPreCrop.stCropInfo.bCropEn,
                 stSclPreCrop.stCropInfo.stCropWin.u16X, stSclPreCrop.stCropInfo.stCropWin.u16Y, stSclPreCrop.stCropInfo.stCropWin.u16Width,
                 stSclPreCrop.stCropInfo.stCropWin.u16Height);
        MI_VPE_EXEC_FUNC(1408, MHalVpeSclPreCropConfig(pstSclRes->pSclCtx, &stSclPreCrop));
    }

    if (_MI_VPE_CheckPortMirrorFlipChange(pstSclPortRes))
    {
        MHalVpeSclPortMirrorFlipConfig_t stMhalPortMirrorFlip;

        stMhalPortMirrorFlip.enOutPort = eMhalPort;
        stMhalPortMirrorFlip.bMirror = pstSclPortRes->stRealPortMode.bMirror;
        stMhalPortMirrorFlip.bFlip = pstSclPortRes->stRealPortMode.bFlip;
        DBG_KMSG(1418, "chn %d, pass %d MHalVpeSclPortMirrorFlipConfig enOutPort:%d, bMirror:%d, bFlip:%d\n", pstOutputTask->u32ChnId,
                 pstChnRes->stMhalSclPortInfo[eMhalPort].u8PassId, stMhalPortMirrorFlip.enOutPort, stMhalPortMirrorFlip.bMirror,
                 stMhalPortMirrorFlip.bFlip);
        MI_VPE_EXEC_FUNC(1422, MHalVpeSclPortMirrorFlipConfig(pstSclRes->pSclCtx, &stMhalPortMirrorFlip));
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
            && (pstSclRes->u32SclOutPutMode & E_MHAL_SCL_OUTPUT_MODE_SCALING_2LEVEL_MODE))
        {
            _MI_VPE_GetSclResForMhalPort(pstOutputTask->u32ChnId, 1, &pstSclPortRes);
            pstSclRes->stSclPortRes[eMhalPort].stHVSPInSize.u16Width = pstSclPortRes->stRealPortMode.u16Width;
            pstSclRes->stSclPortRes[eMhalPort].stHVSPInSize.u16Height = pstSclPortRes->stRealPortMode.u16Height;
        }
    }

    return MI_SUCCESS;
}

MI_BOOL _MI_VPE_IsYuv422(MI_SYS_PixelFormat_e ePixelFormat)
{
    MI_BOOL isYuv422 = FALSE;

    if (ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_MST_420
        || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21 || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422)
    {
        isYuv422 = FALSE;
    }
    else
    {
        isYuv422 = TRUE;
    }

    return isYuv422;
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
    MI_U8 u8SclId = 0;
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
        u8SclId = u8PassId == MI_VPE_SCL_REAL_PASSID ? pstChnRes->stPortRes[u8PassPortId].u8MhalSclId : u8PassPortId;
        mi_sys_GetOutputPortSidebandMsg(pstDevRes->hMiDev, u32VpeChnId, u8PassId, u8PassPortId, &u64SideBandMsg);
        u64SideBandMsgType = MI_SYS_GET_FILED_VALUE((u64SideBandMsg), MI_SYS_SIDEBAND_MSG_TYPE_START_BIT, MI_SYS_SIDEBAND_MSG_TYPE_BIT_CNT);
        if (u8SclId < MI_VPE_MAX_SCL_NUM)
        {
            _MI_VPE_GetSclResForMhalPort(u32VpeChnId, u8SclId, &pstSclPortRes);
        }
        MI_VPE_DBG_PRINTK(pstChnRes->stPortRes[u8PassPortId].bEnable == TRUE && (pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_SIDEBAND), 1522,
                          "pass%d PassPortId %d sidebandmsg %llx, type %llx \n", u8PassId, u8PassPortId, u64SideBandMsg, u64SideBandMsgType);

        if (u64SideBandMsgType == MI_SYS_SIDEBAND_MSG_TYPE_PREFER_ROTATE)
        {
            MI_U64 u64Rot = 0;

            MI_SYS_BUG_ON(1528, MI_SYS_GET_FILED_VALUE((u64SideBandMsg), MI_SYS_SIDEBAND_MSG_TYPE_START_BIT, MI_SYS_SIDEBAND_MSG_TYPE_BIT_CNT)!=MI_SYS_SIDEBAND_MSG_TYPE_PREFER_ROTATE);
            u64Rot = MI_SYS_GET_FILED_VALUE((u64SideBandMsg), 0, 10);
            MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_SIDEBAND, 1530, "rot %lld \n", u64Rot);
            if (pstChnRes->bSetShowPosition != TRUE)
            {
                if (u64Rot == E_MI_SYS_ROTATE_90 || u64Rot == E_MI_SYS_ROTATE_180)
                {
                    pstSclPortRes->stMutexShowPosition.u16X = 0;
                    pstSclPortRes->stMutexShowPosition.u16Y = MI_VPE_ALIGN(pstSclPortRes->stPortMode.u16Height, 64) - pstSclPortRes->stPortMode.u16Height;
                }
                MI_SYS_SET_SIDEBAND_MSG_ACK(u64SideBandMsg);
            }
        }
        else if (u64SideBandMsgType == MI_SYS_SIDEBAND_MSG_TYPE_PREFER_ALIGN)
        {
            MI_U8 u8Yuv420Walign = 0, u8Yuv420Halign = 0, u8Yuv422Walign = 0, u8Yuv422Halign = 0;
            MI_U8 u8WidthAlignt = 1, u8HeightAlignt = 1;
            MI_SYS_FrameBufExtraConfig_t stFrameBufAlignCfg;

            memset(&stFrameBufAlignCfg, 0, sizeof(MI_SYS_FrameBufExtraConfig_t));
            MI_SYS_BUG_ON(1550, MI_SYS_GET_SIDEBAND_MSG_TYPE(u64SideBandMsg) != MI_SYS_SIDEBAND_MSG_TYPE_PREFER_ALIGN);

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

static MI_S32 _MI_VPE_Scl_Process(MI_U32 u32ChnId, MI_SYS_BufInfo_t *pstInputBuffInfo, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U8 u8PassId)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_SclRes_t *pstSclRes = NULL;
    MI_VPE_SclPortRes_t *pstSclPortRes = NULL;
    MI_VPE_PassDebugInfo_t *pstPassDbgInfo = NULL;
    MI_VPE_PortDebugInfo_t *pstPortDebugInfo = NULL;
    MHAL_CMDQ_CmdqInterface_t *pMhalCmdqInterface = NULL;
    MHalVpeSclOutputBufferConfig_t stSclOutBuffConfig;
    void *pSclCtx = NULL;
    MI_U8 u8SclId = 0;
    MI_U32 u32FrameIndex = 0, i = 0;
    MI_BOOL bHavePortEn = FALSE;
    MI_VPE_ChnRes_t *pstChnRes = &pstDevRes->astChnRes[u32ChnId];
    mi_rgn_ProcessCmdInfo_t stRgnCmd;

    memset(&stRgnCmd, 0, sizeof(mi_rgn_ProcessCmdInfo_t));
    memset(&stSclOutBuffConfig, 0, sizeof(MHalVpeSclOutputBufferConfig_t));

    if (u8PassId == MI_VPE_SCL_REAL_PASSID)
    {
        pstSclRes = &pstChnRes->stSclRealPassRes.stSclRes;
        pstPassDbgInfo = &pstChnRes->stSclRealPassRes.stPassDebugInfo;
        pstPortDebugInfo = pstChnRes->stSclRealPassRes.stPortDebugInfo;
    }
    else if (u8PassId == MI_VPE_SCL_FRAME_PASSID)
    {
        pstSclRes = &pstChnRes->stSclFramePassRes.stSclRes;
        pstPassDbgInfo = &pstChnRes->stSclFramePassRes.stPassDebugInfo;
        pstPortDebugInfo = pstChnRes->stSclFramePassRes.stPortDebugInfo;
    }
    else if (u8PassId == MI_VPE_SCL_YUVREAL_PASSID)
    {
        pstSclRes = &pstChnRes->stSclYuvRealRes.stSclRes;
        pstPassDbgInfo = &pstChnRes->stSclYuvRealRes.stPassDebugInfo;
        pstPortDebugInfo = pstChnRes->stSclYuvRealRes.stPortDebugInfo;
    }
    else
    {
        DBG_ERR(1649, "passid %d no support, droptask \n", u8PassId);
        return 2;
    }
    pSclCtx = pstSclRes->pSclCtx;
    pMhalCmdqInterface = pstSclRes->pstCmdQInf;

    if (u8PassId == MI_VPE_SCL_FRAME_PASSID)
    {
        MI_SYS_FrameData_t *pstFrameData = &pstInputBuffInfo->stFrameData;
        MI_U32 u32Stride = _MI_VPE_IsYuv422(pstFrameData->ePixelFormat) ? pstFrameData->u16Width * 2 : pstFrameData->u16Width;

        stSclOutBuffConfig.stCfg[4].stBufferInfo.u64PhyAddr[0] = pstFrameData->phyAddr[0];
        stSclOutBuffConfig.stCfg[4].stBufferInfo.u64PhyAddr[1] = pstFrameData->phyAddr[1];
        stSclOutBuffConfig.stCfg[4].stBufferInfo.u64PhyAddr[2] = pstFrameData->phyAddr[2];
        if (pstChnRes->stSclFramePassRes.stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE)
        {
            u32Stride = pstFrameData->u32Stride[0];
        }
        else
        {
            u32Stride = MI_VPE_ALIGN(u32Stride, 16);
        }
        stSclOutBuffConfig.stCfg[4].stBufferInfo.u32Stride[0] = u32Stride;
        stSclOutBuffConfig.stCfg[4].stBufferInfo.u32Stride[1] = u32Stride;
        stSclOutBuffConfig.stCfg[4].stBufferInfo.u32Stride[2] = u32Stride;
        if (pstChnRes->stSclFramePassRes.stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            stSclOutBuffConfig.stCfg[4].stBufferInfo.u16RingBufHeight = pstFrameData->u32BufSize / u32Stride;
        }
        stSclOutBuffConfig.stCfg[4].bEn = TRUE;
    }

    for (i = 0; i < MI_VPE_MAX_SCL_NUM; i++)
    {
        MI_U64 u64AddrShift = 0, u64CAddrShift = 0;
        MI_U8 u8PassPortId = 0;
        MI_U8 u8ModulePortId = 0;

        if (pstChnRes->stMhalSclPortInfo[i].u8PassId != u8PassId)
        {
            continue;
        }
        u8PassPortId = pstChnRes->stMhalSclPortInfo[i].u8PassPortId;
        u8ModulePortId = pstChnRes->stMhalSclPortInfo[i].u8ModulePortId;
        _MI_VPE_GetSclResForMhalPort(u32ChnId, i, &pstSclPortRes);
        if (pstOutputTask->pastOutputPortBufInfo[u8PassPortId])
        {
            MI_SYS_FrameData_t *pstFrameData = &pstOutputTask->pastOutputPortBufInfo[u8PassPortId]->stFrameData;

            u64AddrShift = pstSclPortRes->stMutexShowPosition.u16Y * pstFrameData->u32Stride[0] + pstSclPortRes->stMutexShowPosition.u16X;
            u64CAddrShift = pstSclPortRes->stMutexShowPosition.u16Y * pstFrameData->u32Stride[1] + pstSclPortRes->stMutexShowPosition.u16X;
            pstSclRes->bUseDMA = TRUE;
            _MI_VPE_SetPortSmoothZoom(u32ChnId, pstSclPortRes, pstOutputTask);
            _MI_VPE_SclAttrConfig(pstSclRes, u8PassPortId, i, pstOutputTask, pstChnRes);
            stRgnCmd.stChnPort.eModId = E_MI_RGN_MODID_VPE;
            stRgnCmd.stChnPort.s32DevId = 0;
            stRgnCmd.stChnPort.s32ChnId = pstOutputTask->u32ChnId;
            stRgnCmd.stChnPort.s32OutputPortId = u8ModulePortId;
            stRgnCmd.stChnPortAttr.bEnable = TRUE;
            stRgnCmd.stChnPortAttr.bPpBuf = TRUE;
            stRgnCmd.stChnPortAttr.u8ProcessQNum = 2;
            stRgnCmd.stChnPortAttr.eMirFlipMode = E_MI_RGN_MIRFLIP_NONE;
            stRgnCmd.stChnPortAttr.stPoint.u32X = 0;
            stRgnCmd.stChnPortAttr.stPoint.u32Y = 0;
            stRgnCmd.stChnPortAttr.stSize.u32Width = pstFrameData->u16Width;
            stRgnCmd.stChnPortAttr.stSize.u32Height = pstSclPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_HW_RING ?
                                                      pstFrameData->u16RingBufRealTotalHeight : pstFrameData->u16Height;
            u32FrameIndex = pstOutputTask->pastOutputPortBufInfo[u8PassPortId]->u32SequenceNumber;
            if (pstDevRes->eCurrChipIdx < E_MI_SYS_CHIP_IDX_I6E)
            {
                u32FrameIndex = (u32FrameIndex & 3) + 1;
            }
            else
            {
                u32FrameIndex = 1 << (u32FrameIndex % 3);
            }

            if (pstSclPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
            {
                const MI_SYSCFG_MmapInfo_t *pstMmapInfo = NULL;

                stSclOutBuffConfig.stCfg[i].stBufferInfo.u32Stride[0] = _MI_VPE_IsYuv422(pstFrameData->ePixelFormat) ? pstFrameData->u16Width * 2 :
                                                                        pstFrameData->u16Width;
                stSclOutBuffConfig.stCfg[i].stBufferInfo.u32Stride[1] = _MI_VPE_IsYuv422(pstFrameData->ePixelFormat) ? 0 : pstFrameData->u16Width;
                stSclOutBuffConfig.stCfg[i].stBufferInfo.u32Stride[2] = 0;
                stSclOutBuffConfig.stCfg[i].bEn = TRUE;
                stSclOutBuffConfig.stCfg[i].stBufferInfo.u16FrameIdx = u32FrameIndex;
                stSclOutBuffConfig.stCfg[i].stBufferInfo.u64PhyAddr[2] = 0;
                if (MI_VPE_GetDmaType(pstSclPortRes) == E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_EMI)
                {
                    MI_SYSCFG_GetMmapInfo("E_MMAP_ID_EMI", &pstMmapInfo);
                    if (pstMmapInfo == NULL)
                    {
                        DBG_ERR(1747, "get emi mem error\n");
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
                if (pstSclPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
                {
                    if (pstDevRes->u32RingSclId == i)
                    {
                        pstDevRes->u32SquenceNumber = pstOutputTask->pastOutputPortBufInfo[u8PassPortId]->u32SequenceNumber;
                    }
                    else if (pstDevRes->u32RingSclId > 3)
                    {
                        pstDevRes->u32SquenceNumber = pstOutputTask->pastOutputPortBufInfo[u8PassPortId]->u32SequenceNumber;
                        pstDevRes->u32RingSclId = i;
                    }
                    else
                    {
                        DBG_ERR(1786, "scl ring only support same scl, have set scl %d, new set scl %d \n", pstDevRes->u32RingSclId, i);
                    }
                }
            }
            pstPortDebugInfo[u8PassPortId].u32OutbufStride = stSclOutBuffConfig.stCfg[i].stBufferInfo.u32Stride[0];
            CamOsAtomicIncReturn(&pstPortDebugInfo[u8PassPortId].stAtomTask);
            if ((pstChnRes->stChnnAttr.eRunningMode
                 & (E_MI_VPE_RUN_DVR_MODE | E_MI_VPE_RUN_CAM_BOTTOM_MODE | E_MI_VPE_RUN_REALTIME_BOTTOM_MODE))
                && pstChnRes->stPortRes[u8ModulePortId].u8PassId == u8PassId)
            {
                if (mi_rgn_Process(&stRgnCmd, pMhalCmdqInterface) != MI_SUCCESS)
                {
                    DBG_ERR(1802, "mi_rgn_VpeProcess failed.\n");
                }
            }
            bHavePortEn = TRUE;
        }
        else
        {
            if (pstSclPortRes->bPortCropEnable == TRUE)
            {
                MHalVpeSclPreCropConfig_t stSclPreCrop;

                memset(&stSclPreCrop, 0, sizeof(stSclPreCrop));
                stSclPreCrop.enPort = (MHalVpeDmaPort_e)i;
                stSclPreCrop.stCropInfo.bCropEn = FALSE;
                memcpy(&stSclPreCrop.stCropInfo.stCropWin, &pstSclPortRes->stMutexPortCrop, sizeof(stSclPreCrop.stCropInfo.stCropWin));
                DBG_KMSG(1816, "chn %d, pass %d MHalVpeSclPreCropConfig port%d realcrop enable %d (%d,%d,%d,%d)\n", pstOutputTask->u32ChnId,
                         pstChnRes->stMhalSclPortInfo[i].u8PassId, stSclPreCrop.enPort, stSclPreCrop.stCropInfo.bCropEn,
                         stSclPreCrop.stCropInfo.stCropWin.u16X, stSclPreCrop.stCropInfo.stCropWin.u16Y,
                         stSclPreCrop.stCropInfo.stCropWin.u16Width, stSclPreCrop.stCropInfo.stCropWin.u16Height);
                MI_VPE_EXEC_FUNC(1819, MHalVpeSclPreCropConfig(pstSclRes->pSclCtx, &stSclPreCrop));
                pstSclPortRes->bPortCropEnable = FALSE;
            }
            stSclOutBuffConfig.stCfg[i].bEn = FALSE;
        }
        _MI_VPE_ProtectOutBuffer(pstOutputTask->pastOutputPortBufInfo[i], &pstPortDebugInfo[u8PassPortId], TRUE);
    }

    for (i = 0; i < pstChnRes->u32VirtualPortNum; i++)
    {
        MI_U8 u8VirPort = pstChnRes->u32VirPort[i];
        MI_U8 u8VirSrcPort = pstChnRes->s32VirSrcPort[i];

        if (u8VirSrcPort < MI_VPE_MAX_PASS_PORT_NUM && pstOutputTask->pastOutputPortBufInfo[u8VirPort])
        {
            _MI_VPE_GetSclResForMhalPort(u32ChnId, u8VirSrcPort, &pstSclPortRes);
            if (pstSclPortRes->stMutexPortMode.u16Width != pstSclPortRes->stRealPortMode.u16Width
                || pstSclPortRes->stMutexPortMode.u16Height != pstSclPortRes->stRealPortMode.u16Height)
            {
                _MI_VPE_SclAttrConfig(pstSclRes, u8VirPort, u8VirSrcPort, pstOutputTask, pstChnRes);
            }
        }
        CamOsAtomicIncReturn(&pstPortDebugInfo[u8VirPort].stAtomTask);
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
            MI_DBG_LEVEL_e eDbgLevel = bRet != TRUE ? MI_DBG_ERR : MI_DBG_KMSG;

            MI_VPE_PRINTK_LEVEL(eDbgLevel, "PASS %d ctx %p \n", u8PassId, pSclCtx);
            for (i = 0; i < E_MHAL_DMA_PORT_MAX; i++)
            {
                MI_VPE_PRINTK_LEVEL(eDbgLevel, "scl[%d] address(0x%llx,0x%llx,0x%llx), strid(%u, %u, %u) bEn %d\n", i,
                                    stSclOutBuffConfig.stCfg[i].stBufferInfo.u64PhyAddr[0], stSclOutBuffConfig.stCfg[i].stBufferInfo.u64PhyAddr[1],
                                    stSclOutBuffConfig.stCfg[i].stBufferInfo.u64PhyAddr[2], stSclOutBuffConfig.stCfg[i].stBufferInfo.u32Stride[0],
                                    stSclOutBuffConfig.stCfg[i].stBufferInfo.u32Stride[1], stSclOutBuffConfig.stCfg[i].stBufferInfo.u32Stride[2],
                                    stSclOutBuffConfig.stCfg[i].bEn);
                MI_VPE_PRINTK_LEVEL(eDbgLevel, "scl[%d] u16FrameIdx: %u, ringbuf(%u, %u, 0x%llx, 0x%llx,0x%llx,0x%llx)\n", i,
                                    stSclOutBuffConfig.stCfg[i].stBufferInfo.u16FrameIdx, stSclOutBuffConfig.stCfg[i].stBufferInfo.u16RingBufHeight,
                                    stSclOutBuffConfig.stCfg[i].stBufferInfo.u16RingBufStartLine, stSclOutBuffConfig.stCfg[i].stBufferInfo.u64PhyEndAddr[0],
                                    stSclOutBuffConfig.stCfg[i].stBufferInfo.u64PhyEndAddr[1], stSclOutBuffConfig.stCfg[i].stBufferInfo.u64PhyRingStartAddr[0],
                                    stSclOutBuffConfig.stCfg[i].stBufferInfo.u64PhyRingStartAddr[1]);
            }
        }
        MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_FUNC_TIME, 1882, "mhal scl Process cost time %llu, maxtime %llu \n",
                          u64SclProcessCostTime, pstSclRes->u64SclProcessMaxTime);
    }

    return MI_SUCCESS;
}

static void _MI_VPE_DebugGetBufCnt(mi_sys_ChnOutputTaskInfo_t *pstChnTask, MI_U8 u8Passid)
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
                                                       &pstChnInfo->stSclYuvRealRes.stPortDebugInfo[u8PortId];

            pstPortDebugInfo->u64FinishOutputBufferCnt++;
            if (pstPortDebugInfo->u64FinishOutputBufferCnt == 1)
            {
                mi_sys_RecodeTimeStamp(1905, "VPE_FirstFrameDone");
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
                    DBG_WRN(1920, "chn%d, pass %d, port %d, current fps %5d.%02d < threshold %5d.%02d\n", pstChnTask->u32ChnId, u8Passid, u8PortId,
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
        DBG_ERR(1940, "Open %s Faild  PTR_ERR_fp=%ld\n", pu8Name, PTR_ERR(fp));
        return;
    }

    fs = get_fs();
    set_fs(KERNEL_DS);
    fp->f_op->llseek(fp, u32Offset, SEEK_SET);

    if (vfs_write(fp, (char *)pu8Buf, u32Len, &fp->f_pos) != u32Len)
    {
        DBG_ERR(1950, "fwrite %s failed\n", pu8Name);
    }
    else
    {
        DBG_WRN(1954, "dump file(%s) v1 ok ..............[len:%d]\n", pu8Name, u32Len);
    }

    set_fs(fs);
    filp_close(fp, NULL);
}

static void _MI_VPE_WriteInTaskFile(mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U8 u8Passid)
{
    MI_U8 u8PortId = 0;
    MI_U64 u64Ts = 0;
    MI_U32 u32BuffSize = 0;
    MI_U32 u32Stride = 0;
    MI_U16 u16Height = 0;
    MI_SYS_PixelFormat_e ePixel = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
    MI_VPE_DevRes_t *pstDevRest = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnnInfo = &pstDevRest->astChnRes[pstInputTask->u32ChnId];
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VPE_PassDebugInfo_t *pstPassDebugInfo = NULL;
    MI_U8 u8BufferNum = 0, i = 0;
    MI_SYS_BufInfo_t *pstInputBufInfo = NULL;
    MI_PHY phyBuffer[4];

    MI_VPE_GET_TIME_US(u64Ts);
    pstPassDebugInfo = u8Passid == MI_VPE_SCL_REAL_PASSID ? &pstChnnInfo->stSclRealPassRes.stPassDebugInfo :
                       u8Passid == MI_VPE_LDC_PASSID ? &pstChnnInfo->stLdcPassRes.stPassDebugInfo :
                       u8Passid == MI_VPE_SCL_FRAME_PASSID ? &pstChnnInfo->stSclFramePassRes.stPassDebugInfo : NULL;

    pstInputBufInfo = pstInputTask->pastInputPortBufInfo[0] ? pstInputTask->pastInputPortBufInfo[0] : pstInputTask->pastInputPortBufInfo[1];
    if (pstInputBufInfo == NULL)
    {
        DBG_KMSG(1986, "chn%d, pass%d, input0 buffeinfo %p, input1 bufferinfo %p \n", pstInputTask->u32ChnId, u8Passid,
                 pstInputTask->pastInputPortBufInfo[0], pstInputTask->pastInputPortBufInfo[1]);
        goto EXIT;
    }

    if (pstInputBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        MI_SYS_FrameData_t *pstFrameData = &pstInputBufInfo->stFrameData;

        u32BuffSize = pstFrameData->u32BufSize;
        u32Stride = pstFrameData->u32Stride[0];
        u16Height = pstFrameData->u16Height;
        ePixel = pstFrameData->ePixelFormat;
        phyBuffer[0] = pstFrameData->phyAddr[0];
        u8BufferNum = 1;
    }
    else if (pstInputBufInfo->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        MI_SYS_FrameDataSubPlane_t *pstSubPlaneFrameData = &pstInputBufInfo->stFrameDataMultiPlane.stSubPlanes[0];

        u32BuffSize = pstSubPlaneFrameData->u32BufSize;
        u32Stride = pstSubPlaneFrameData->u16Stride[0];
        u16Height = pstSubPlaneFrameData->u16Height;
        ePixel = pstSubPlaneFrameData->ePixelFormat;
        u8BufferNum = pstInputBufInfo->stFrameDataMultiPlane.u8SubPlaneNum;
        for (i = 0; i < u8BufferNum; i++)
        {
            phyBuffer[i] = pstInputBufInfo->stFrameDataMultiPlane.stSubPlanes[i].phyAddr[0];
        }
    }
    else
    {
        DBG_ERR(2019, "buffer type %d not support \n", pstInputBufInfo->eBufType);
        goto EXIT;
    }

    for (i = 0; i < u8BufferNum; i++)
    {
        mi_vpe_DumpTaskList_t *pstDumpTaskList = CamOsMemAlloc(sizeof(mi_vpe_DumpTaskList_t));

        if (pstDumpTaskList == NULL)
        {
            DBG_ERR(2028, "alloc tasklist fail \n");
            break;
        }

        sprintf((char *)pstDumpTaskList->FileName, "%s/vpe_pass%d_inport%dPlane%d_%dx%d_pixel%d_fence%d_%llu.yuv", pstChnnInfo->s8FilePath,
                u8Passid, u8PortId, i, u32Stride, u16Height, ePixel, pstInputTask->u16TaskFence, u64Ts);
        pstDumpTaskList->u32BufSize = u32BuffSize;
        s32Ret = _MI_VPE_IMPL_MiSysAlloc((MS_U8 *)"mi_vpe_dumptaskbuffer", u32BuffSize, &pstDumpTaskList->phyBuffAddr);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(2040, "alloc taskfile mempory fail \n");
            CamOsMemRelease(pstDumpTaskList);
            break;
        }
        mi_sys_MemcpyPa(pstDumpTaskList->phyBuffAddr, phyBuffer[i], u32BuffSize);

        CamOsTsemDown(&pstDevRest->stDumpTask_semlock);
        CAM_OS_LIST_ADD_TAIL(&pstDumpTaskList->stDumpTaskList, &gDumpTaskList);
        CamOsTsemUp(&pstDevRest->stDumpTask_semlock);
    }

EXIT:
    pstPassDebugInfo->u16DumpTaskFileNum--;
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
            && pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.ePhylayoutType == NORMAL_FRAME_DATA)
        {
            MI_U32 u32BuffSize = pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.u32BufSize;
            MI_U32 u32Stride = pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.u32Stride[0];
            MI_U16 u16Height = pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.u16Height, u16RealHeiht = 0;
            MI_SYS_PixelFormat_e ePixel = pstChnTask->pastOutputPortBufInfo[u8PortId]->stFrameData.ePixelFormat;
            MI_VPE_PortDebugInfo_t *pstPortDebugInfo = u8Passid == MI_VPE_SCL_REAL_PASSID ? &pstChnnInfo->stSclRealPassRes.stPortDebugInfo[u8PortId] :
                                                       u8Passid == MI_VPE_LDC_PASSID ? &pstChnnInfo->stLdcPassRes.stPortDebugInfo :
                                                       u8Passid == MI_VPE_SCL_FRAME_PASSID ? &pstChnnInfo->stSclFramePassRes.stPortDebugInfo[u8PortId] :
                                                       NULL;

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
                    DBG_ERR(2107, "alloc tasklist fail \n");
                    return;
                }

                sprintf((char *)pstDumpTaskList->FileName, "%s/vpe_pass%d_outport%d_%dx%d_pixel%d_fence%d_%llu.yuv", pstChnnInfo->s8FilePath,
                        u8Passid, u8PortId, u32Stride, u16RealHeiht, ePixel, pstChnTask->u16TaskFence, u64Ts);
                pstDumpTaskList->u32BufSize = u32BuffSize;
                s32Ret = _MI_VPE_IMPL_MiSysAlloc((MS_U8 *)"mi_vpe_dumptaskbuffer", u32BuffSize, &pstDumpTaskList->phyBuffAddr);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(2118, "alloc taskfile mempory fail \n");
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
    MI_U32 u32Addr = 0xFD000000 + (u16Bank << 9) + (u16Offset << 2);

    *(volatile MI_U16 *)u32Addr = u16Value;

    return MI_SUCCESS;
}

static MI_S32 _MI_VPE_SetBufferToPanel(MI_PHY phyaddrY0, MI_PHY phyaddrC0, MI_U16 u16Width, MI_U16 u16Height)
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

MI_S32 _MI_VPE_GetSclQpHistogram(MI_VPE_ChnRes_t *pstChnRes, MI_U8 u8SclId, MI_VPE_SclRes_t *pstSclRes)
{
    MI_U32 u32Histogram = 0;
    MI_U32 QPHsize = 0, QPVsize = 0;
    MI_U32 u32DestSize = 0;
    MI_VPE_SclPortRes_t *pstSclPortRes = &pstSclRes->stSclPortRes[u8SclId];
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_U8 u8PortId = 0;

    if (pstDevRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6E || pstDevRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6E + 1)
    {
        u8PortId = pstChnRes->stMhalSclPortInfo[u8SclId].u8ModulePortId;
        MHalVpeSclGetQpHistogram(pstSclRes->pSclCtx, (MHalVpeDmaPort_e)u8SclId, (unsigned long *)&u32Histogram);
        QPHsize = pstSclPortRes->stHVSPInSize.u16Width * pstSclPortRes->stHVSPInSize.u16Height;
        QPVsize = pstSclPortRes->stHVSPInSize.u16Height > pstSclPortRes->stRealPortMode.u16Height ?
                  (pstSclPortRes->stRealPortMode.u16Height - 1) * pstSclPortRes->stRealPortMode.u16Width :
                  (pstSclPortRes->stHVSPInSize.u16Height - 1) * pstSclPortRes->stRealPortMode.u16Width;
        u32DestSize = QPHsize + QPVsize;
        if (u32DestSize == 0)
        {
            DBG_ERR(2285, "SclId %d, HVSP In (%dx%d), out (%dx%d), QPH %d, QPV %d, destsize ==0\n", u8SclId, pstSclPortRes->stHVSPInSize.u16Width,
                    pstSclPortRes->stHVSPInSize.u16Height, pstSclPortRes->stRealPortMode.u16Width, pstSclPortRes->stRealPortMode.u16Height, QPHsize,
                    QPVsize);
        }
        else
        {
            pstChnRes->u32LastQpHistogram[u8PortId] = pstChnRes->u32QpHistogram[u8PortId];
            pstChnRes->u32QpHistogram[u8PortId] = ((MI_U64)u32Histogram << 10) / u32DestSize;
        }
        DBG_INFO(2289, "SclId %d, HVSP In (%dx%d), out (%dx%d), QPH %d, QPV %d, destsize %d, Histogram %d, Gardient %d\n", u8SclId,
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

        DBG_INFO(2319, "pstIspMetaInfo[0x%p] WinLayout[%u] MetadataType[%u] u16WinBlockNumX[%u] u16WinBlockNumY[%u]\n", pstIspMetaInfo,
                 pstIspMetaInfo->eWinLayout, pstIspMetaInfo->MetadataType, pstIspMetaInfo->u16WinBlockNumX, pstIspMetaInfo->u16WinBlockNumY);
        MI_SYS_BUG_ON(2322, pstIspMetaInfo->u16WinBlockNumY>1 && (pstIspMetaInfo->eWinLayout!=E_MHAL_AF_ROI_MODE_MATRIX));

        window_cnt = pstIspMetaInfo->u16WinBlockNumX * pstIspMetaInfo->u16WinBlockNumY;
        if (window_cnt > 0)
        {
            for (row = 0; row < pstIspMetaInfo->u16WinBlockNumY; row++)
            {
                pstAfStatOneRow++;
                DBG_INFO(2330, "row[%u] pstAfStatOneRow[0x%p]\n", row, pstAfStatOneRow);
                for (col = 0; col < pstIspMetaInfo->u16WinBlockNumX; col++)
                {
                    if (pstIspMetaInfo->eWinLayout == E_MHAL_AF_ROI_MODE_NORMAL)
                    {
                        MI_SYS_BUG_ON(2335, pstIspMetaInfo->u16WinBlockNumY != 1);
                        u32WindowW = pstIspMetaInfo->stWinPos[col].u32EndX - pstIspMetaInfo->stWinPos[col].u32StartX;
                        u32WindowH = pstIspMetaInfo->stWinPos[col].u32EndY - pstIspMetaInfo->stWinPos[col].u32StartY;
                    }
                    else
                    {
                        u32WindowW = pstIspMetaInfo->stWinPos[col].u32EndX - pstIspMetaInfo->stWinPos[col].u32StartX;
                        u32WindowH = pstIspMetaInfo->stWinPos[row].u32EndY - pstIspMetaInfo->stWinPos[row].u32StartY;
                    }
                    u32WindowSize = u32WindowW * u32WindowH;
                    DBG_INFO(2346, "row[%u] col[%u] w[%u] h[%u] size[%u]\n", row, col, u32WindowW, u32WindowH, u32WindowSize);
                    if (u32WindowSize == 0)
                    {
                        continue;
                    }

                    u64Temp = pstAfStatOneRow->Sobel_H[col][4];
                    u64TotalGardientH += (((MI_U64)pstAfStatOneRow->Sobel_H[col][1] << 8) + ((MI_U64)pstAfStatOneRow->Sobel_H[col][2] << 16) + (MI_U64)pstAfStatOneRow->Sobel_H[col][0]
                                           + ((MI_U64)pstAfStatOneRow->Sobel_H[col][3] << 24) + ((u64Temp & 7) << 32)) / u32WindowSize;
                    DBG_INFO(2355, "H:byte0[%x] byte1[%x] byte2[%x] byte3[%x] byte4[%x] byte4_0..2[%llu] TotalGardientH[%llu]\n",
                             pstAfStatOneRow->Sobel_H[col][0], pstAfStatOneRow->Sobel_H[col][1], pstAfStatOneRow->Sobel_H[col][2],
                             pstAfStatOneRow->Sobel_H[col][3], pstAfStatOneRow->Sobel_H[col][4],
                             u64Temp, u64TotalGardientH);

                    u64Temp = pstAfStatOneRow->Sobel_V[col][4];
                    u64TotalGardientV += (((MI_U64)pstAfStatOneRow->Sobel_V[col][1] << 8) + ((MI_U64)pstAfStatOneRow->Sobel_V[col][2] << 16) + (MI_U64)pstAfStatOneRow->Sobel_V[col][0]
                                           + ((MI_U64)pstAfStatOneRow->Sobel_V[col][3] << 24) + ((u64Temp & 7) << 32)) / u32WindowSize;
                    DBG_INFO(2361, "V:byte0[%x] byte1[%x] byte2[%x] byte3[%x] byte4[%x] byte4_0..2[%llu] TotalGardientV[%llu]\n",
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
    DBG_INFO(2376, "chn[%d] GardientH[%llu] GardientV[%llu],win_cnt[%d] Gardient [%d], LastGardient [%d]\n", pstChnRes->VpeCh, u64TotalGardientH,
             u64TotalGardientV, window_cnt, pstChnRes->u32Gardient, pstChnRes->u32LastGardient);

    return MI_SUCCESS;
}

static MI_U16 _MI_VPE_ReadFence(MHAL_CMDQ_CmdqInterface_t *cmdinf)
{
    MI_U16 u16Value = 0;

    cmdinf->MHAL_CMDQ_ReadDummyRegCmdq(cmdinf, &u16Value);

    return u16Value;
}

static MI_BOOL _MI_VPE_CheckFenceDone(MI_U16 u16ReadFence, MI_U16 u16SwFence)
{
    MI_U32 u32Diff = u16ReadFence - u16SwFence;

    if (u16ReadFence < u16SwFence)
    {
        u32Diff += 0x10000;
    }

    return u32Diff < 0x8000 ? TRUE : FALSE;
}

MI_S32 _MI_VPE_RequestIrq(MI_U32 u32IrqNum, CamOsIrqHandler pfnIsr, char *szName, void *pUserData)
{
    int ret = 0;

    ret = CamOsIrqRequest(u32IrqNum, pfnIsr, szName, pUserData);

    return ret;
}

MI_S32 _MI_VPE_FreeIrq(MI_U32 u32IrqNum, void *pUserData)
{
    CamOsIrqFree(u32IrqNum, pUserData);

    return MI_SUCCESS;
}

MI_S32 _MI_VPE_PerformCallBackList(MI_VPE_DevRes_t *pstDevRes, MI_VPE_CallBackList_t *pstCallBackList)
{
    if (!CAM_OS_LIST_EMPTY(&pstCallBackList->stCBListHead))
    {
        struct CamOsListHead_t *pos = NULL, *n = NULL;

        CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &pstCallBackList->stCBListHead)
        {
            MI_VPE_InternalCallBackParam_t *pstCallBackParam = CAM_OS_LIST_ENTRY(pos, MI_VPE_InternalCallBackParam_t, stCallBackList);

            if (pstCallBackParam)
            {
                CamOsSpinLock(&pstCallBackList->stCBSpinLock);
                MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_ISR, 2424, "pfnCallBackFunc %p, data %llu \n",
                                  pstCallBackParam->stCallBackParam.pfnCallBackFunc, pstCallBackParam->stCallBackParam.u64Data);
                pstCallBackParam->stCallBackParam.pfnCallBackFunc(pstCallBackParam->stCallBackParam.u64Data);
                CamOsSpinUnlock(&pstCallBackList->stCBSpinLock);
            }
        }
    }

    return MI_SUCCESS;
}

void _MI_VPE_MainSclIsr(MI_U32 irq, void *data)
{
    MI_VPE_DevRes_t *pstDevRes = (MI_VPE_DevRes_t *)data;
    MHalVpeIrqStatus_e eIrqStatus;
    MI_U8 u8NodeId = 0, i = 0;

    eIrqStatus = MHalVpeSclCheckIrq(&pstDevRes->stSclRealIrqMode);
    pstDevRes->eSCLRealIrqStatus = eIrqStatus;
    if (eIrqStatus == E_MHAL_SCL_IRQ_NONE)
    {
        return;
    }
    MHalVpeSclClearIrq(pstDevRes->stSclRealIrqMode.enIrqMode);

    if (eIrqStatus & E_MHAL_SCL_IRQ_VSYNC)
    {
        pstDevRes->stSclRealIsr.u32VsyncCnt++;
        if (pstDevRes->stSclRealIsr.u32VsyncCnt == 1)
        {
            mi_sys_RecodeTimeStamp(2460, "E_MHAL_SCL_IRQ_VSYNC");
        }
    }

    for (i = 0; i < MI_VPE_MAX_SCL_NUM; i++)
    {
        if (eIrqStatus & (E_MHAL_SCL_IRQ_MATCHLINE_0 << i))
        {
            pstDevRes->stSclRealIsr.u32LowLatencyIsrCnt[i]++;
            mi_sys_GetCurPts(&pstDevRes->u64SclLowLatencyDoneTime);
            mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, MI_VPE_SCL_REAL_PASSID);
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
        pstDevRes->stSclRealIsr.u32FrameDropCnt++;
    }

    if ((eIrqStatus & E_MHAL_SCL_IRQ_FRAMEDONE) || (eIrqStatus & E_MHAL_SCL_IRQ_FRAMEDROP))
    {
        pstDevRes->stSclRealIsr.u32FrameDoneCnt++;
        MI_VPE_GET_TIME_US(pstDevRes->stSclRealIsr.u64FrameDoneTime);
        MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_ISR, 2494, "RealSCL DONE cnt %d status %d time %llu\n",
                          pstDevRes->stSclRealIsr.u32FrameDoneCnt, eIrqStatus, pstDevRes->stSclRealIsr.u64FrameDoneTime);
        mi_sys_GetCurPts(&pstDevRes->u64SclDonePts);
        mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, MI_VPE_SCL_REAL_PASSID);
    }
}

void _MI_VPE_SclRdmaIsr(MI_U32 irq, void *data)
{
    MI_VPE_DevRes_t *pstDevRes = (MI_VPE_DevRes_t *)data;
    MHalVpeIrqStatus_e eIrqStatus;

    eIrqStatus = MHalVpeSclCheckIrq(&pstDevRes->stSclRdmaIrqMode);
    if (eIrqStatus == E_MHAL_SCL_IRQ_NONE)
    {
        return;
    }
    MHalVpeSclClearIrq(pstDevRes->stSclRdmaIrqMode.enIrqMode);

    if (eIrqStatus & E_MHAL_SCL_IRQ_VSYNC)
    {
        pstDevRes->stSclRdmaIsr.u32VsyncCnt++;
    }

    if (eIrqStatus & E_MHAL_SCL_IRQ_FRAMEDONE)
    {
        pstDevRes->stSclRdmaIsr.u32FrameDoneCnt++;
        MI_VPE_GET_TIME_US(pstDevRes->stSclRdmaIsr.u64FrameDoneTime);
        MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_ISR, 2524, "frame SCL DONE cnt %d, status %d, time %llu \n",
                          pstDevRes->stSclRdmaIsr.u32FrameDoneCnt, eIrqStatus, pstDevRes->stSclRdmaIsr.u64FrameDoneTime);
        mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, MI_VPE_SCL_FRAME_PASSID);
    }
}

void _MI_VPE_SclYuvRealIsr(MI_U32 irq, void *data)
{
    MI_VPE_DevRes_t *pstDevRes = (MI_VPE_DevRes_t *)data;
    MHalVpeIrqStatus_e eIrqStatus;

    eIrqStatus = MHalVpeSclCheckIrq(&pstDevRes->stSclYuvRealIrqMode);
    if (eIrqStatus == E_MHAL_SCL_IRQ_NONE)
    {
        return;
    }
    MHalVpeSclClearIrq(pstDevRes->stSclYuvRealIrqMode.enIrqMode);

    if (eIrqStatus & E_MHAL_SCL_IRQ_VSYNC)
    {
        pstDevRes->stSclYuvRealIsr.u32VsyncCnt++;
    }

    if (eIrqStatus & E_MHAL_SCL_IRQ_FRAMEDONE)
    {
        pstDevRes->stSclYuvRealIsr.u32FrameDoneCnt++;
        MI_VPE_GET_TIME_US(pstDevRes->stSclYuvRealIsr.u64FrameDoneTime);
        MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_ISR, 2551, "frame SCL DONE cnt %d, time %llu \n",
                          pstDevRes->stSclYuvRealIsr.u32FrameDoneCnt, pstDevRes->stSclYuvRealIsr.u64FrameDoneTime);
        mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, MI_VPE_SCL_YUVREAL_PASSID);
    }
}

void _MI_VPE_IspIsr(MI_U32 irq, void *data)
{
    MI_VPE_DevRes_t *pstDevRes = (MI_VPE_DevRes_t *)data;
    MHalVpeIspIrqStatus_e eIrqStatus;
    MI_U8 u8NodeId = 0;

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
                DBG_ERR(2592, "ISP drop list Full \n");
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
        MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_ISR, 2607, "isr dma done cnt %d,status %d, time %llu \n",
                          pstDevRes->stIspIsr.u32FrameDoneCnt, eIrqStatus, pstDevRes->stIspIsr.u64FrameDoneTime);
        mi_sys_GetCurPts(&pstDevRes->u64IspDonePts);
        CamOsTcondSignal(&pstDevRes->stIspWaitDone);
        mi_sys_NotifyWakeupISREvent(pstDevRes->hMiDev, MI_VPE_SCL_REAL_PASSID);
    }
}

void _MI_VPE_LdcIsrCallBack(MI_BOOL bFrameDone)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_ISR, 2621, "ldc bframe done %d \n", bFrameDone);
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

    if (s32SrcPort < MI_VPE_MAX_PASS_PORT_NUM)
    {
        _MI_VPE_GetSclResForMhalPort(pstChnRes->VpeCh, s32SrcPort, &pstSclPortRes);
        if (pstSclPortRes == NULL)
        {
            return -1;
        }
        pstBufConfig->u16Width = pstSclPortRes->stMutexPortMode.u16Width;
        pstBufConfig->u16Height = pstSclPortRes->stMutexPortMode.u16Height;
        pstBufConfig->eFormat = pstSclPortRes->stMutexPortMode.ePixelFormat;
    }
    else
    {
        pstBufConfig->u16Width = pstChnRes->stChnnAttr.u16MaxW;
        pstBufConfig->u16Height = pstChnRes->stChnnAttr.u16MaxH;
        pstBufConfig->eFormat = E_MI_SYS_PIXEL_FRAME_YUV422_YUYV;
    }

    return MI_SUCCESS;
}

static mi_sys_TaskPrepareRes_e _MI_SclReal_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                                 mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    MI_U8 i = 0;
    MI_U8 u8SclId = 0;
    MI_S32 u32AtomTask = 0, s32Ret = MI_SUCCESS;
    MI_U16 u16Width = 0;
    MI_U16 u16Height = 0;
    MI_BOOL bNeedBuff = FALSE;
    mi_sys_TaskPrepareRes_e ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_SUCCESS;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnRes = NULL;
    MI_VPE_SclRealPassRes_t *pstSclRealPassRes = NULL;
    MI_VPE_SclRes_t *pstSclRes = NULL;
    MI_VPE_SclPortRes_t *pstSclPortRes = NULL;
    MI_VPE_PassDebugInfo_t *pstPassDebugInfo = NULL;
    mi_vpe_common_InputtaskInfo_t *pstInputTaskFrameData = NULL;
    MI_SYS_FrameBufExtraConfig_t stFrameBufExtraCfg;

    memset(&stFrameBufExtraCfg, 0, sizeof(MI_SYS_FrameBufExtraConfig_t));
    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_FLOW, 2700, "flow \n");
    MI_SYS_BUG_ON(2702, !pstBufConfig);
    MI_SYS_BUG_ON(2703, !pstInputTask);
    MI_VPE_CHECK_CHNID(2704, pstInputTask->u32ChnId);
    pstDevRes->u32PointLine = 2705;
    pstChnRes = &pstDevRes->astChnRes[pstInputTask->u32ChnId];
    pstSclRealPassRes = &pstChnRes->stSclRealPassRes;
    pstSclRes = &pstSclRealPassRes->stSclRes;
    pstPassDebugInfo = &pstSclRealPassRes->stPassDebugInfo;
    pstInputTaskFrameData = &pstSclRealPassRes->stInputTaskInfo;

    MI_VPE_CHN_DOWN_READ(2714, pstChnRes);
    if (pstInputTask->u32MaxValidInputPortNum != 1 || pstInputTask->pastInputPortBufInfo[0] == NULL
        || pstChnRes->eStatus != E_MI_VPE_CHANNEL_STATUS_START)
    {
        MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 2718, "maxinputnum %d, inputbufinfo %p, status %d \n",
                          pstInputTask->u32MaxValidInputPortNum, pstInputTask->pastInputPortBufInfo[0], pstChnRes->eStatus);
        ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }

    if (pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        MI_SYS_FrameData_t *pstFrameData = &pstInputTask->pastInputPortBufInfo[0]->stFrameData;

        if (pstChnRes->stChnnAttr.u32ChannelNum != 1)
        {
            MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 2731, "input Buff Type %d, Channel Num %d \n",
                              pstInputTask->pastInputPortBufInfo[0]->eBufType, pstChnRes->stChnnAttr.u32ChannelNum);
            ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
            goto EXIT;
        }
        pstInputTaskFrameData->u16Width = pstFrameData->u16Width;
        pstInputTaskFrameData->u16Height = pstFrameData->u16Height;
        pstInputTaskFrameData->ePixelFormat = pstFrameData->ePixelFormat;
        pstInputTaskFrameData->stContentCropWindow = pstFrameData->stContentCropWindow;
        pstInputTaskFrameData->ePhylayoutType = pstFrameData->ePhylayoutType;
        pstInputTaskFrameData->eCompressMode = pstFrameData->eCompressMode;
        pstInputTaskFrameData->eFieldType = pstFrameData->eFieldType;
        pstInputTaskFrameData->eFrameScanMode = pstFrameData->eFrameScanMode;
    }
    else if (pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
    {
        MI_SYS_FrameDataSubPlane_t *pstSubPlaneFrameData = &pstInputTask->pastInputPortBufInfo[0]->stFrameDataMultiPlane.stSubPlanes[0];

        if (pstChnRes->stChnnAttr.u32ChannelNum != pstInputTask->pastInputPortBufInfo[0]->stFrameDataMultiPlane.u8SubPlaneNum)
        {
            MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 2753,
                              "input Buff Type %d, Channel Num %d, Buffer plane Num %d \n", pstInputTask->pastInputPortBufInfo[0]->eBufType,
                              pstChnRes->stChnnAttr.u32ChannelNum, pstInputTask->pastInputPortBufInfo[0]->stFrameDataMultiPlane.u8SubPlaneNum);
            ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_BUSY;
            goto EXIT;
        }
        pstInputTaskFrameData->u16Width = pstSubPlaneFrameData->u16Width;
        pstInputTaskFrameData->u16Height = pstSubPlaneFrameData->u16Height;
        pstInputTaskFrameData->ePixelFormat = pstSubPlaneFrameData->ePixelFormat;
        pstInputTaskFrameData->stContentCropWindow.u16X = 0;
        pstInputTaskFrameData->stContentCropWindow.u16Y = 0;
        pstInputTaskFrameData->stContentCropWindow.u16Width = pstSubPlaneFrameData->u16Width;
        pstInputTaskFrameData->stContentCropWindow.u16Height = pstSubPlaneFrameData->u16Height;
        pstInputTaskFrameData->ePhylayoutType = NORMAL_FRAME_DATA;
        pstInputTaskFrameData->eCompressMode = pstSubPlaneFrameData->eCompressMode;
        pstInputTaskFrameData->eFieldType = E_MI_SYS_FIELDTYPE_NONE;
        pstInputTaskFrameData->eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
    }
    else
    {
        DBG_ERR(2775, "buffer type %d not support \n", pstInputTask->pastInputPortBufInfo[0]->eBufType);
        ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }

    pstPassDebugInfo->stPrePareFuncDbg.u64Cnt++;
    MI_VPE_GET_TIME_US(pstPassDebugInfo->stPrePareFuncDbg.u64EnterTime);
    if (pstPassDebugInfo->bClearBindQ == TRUE)
    {
        MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 2785, "bClearBindQ %d Drop input\n", pstPassDebugInfo->bClearBindQ);
        ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }

    u32AtomTask = CamOsAtomicRead(&pstPassDebugInfo->stAtomTask);
    if (u32AtomTask > pstDevRes->u8InitAtomValue[MI_VPE_SCL_REAL_PASSID])
    {
        MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 2796, "u32AtomTask = %d, and rewind\n", u32AtomTask);
        ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_BUSY;
        goto EXIT;
    }

    _MI_VPE_ParseOutPutPortSideBandMsg(pstInputTask->u32ChnId, MI_VPE_SCL_REAL_PASSID);
    if (pstChnRes->stLdcPassRes.bLdcCreat == TRUE && pstChnRes->stLdcPassRes.eLdcSkipMode == E_MI_SYS_PASS_SKIP_NONE)
    {
        s32Ret = mi_ldc_GetInputRect(0, pstInputTask->u32ChnId, &pstChnRes->stCropWin);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(2810, "chn %d, GET ldc intput size fail \n", pstInputTask->u32ChnId);
        }
        if (pstChnRes->stCropWin.u16Width > pstInputTaskFrameData->u16Width || pstChnRes->stCropWin.u16Height > pstInputTaskFrameData->u16Height)
        {
            if (pstChnRes->stCropWin.u16Width == MI_VPE_ALIGN_UP(pstInputTaskFrameData->u16Width, 32))
            {
                pstChnRes->stCropWin.u16Width = pstInputTaskFrameData->u16Width;
            }
            if (pstChnRes->stCropWin.u16Height == MI_VPE_ALIGN_UP(pstInputTaskFrameData->u16Height, 2))
            {
                pstChnRes->stCropWin.u16Height = pstInputTaskFrameData->u16Height;
            }
        }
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

    for (u8SclId = 0; u8SclId < MI_VPE_MAX_SCL_NUM; u8SclId++)
    {
        _MI_VPE_GetSclResForMhalPort(pstInputTask->u32ChnId, u8SclId, &pstSclPortRes);
        if (pstChnRes->stMhalSclPortInfo[u8SclId].u8PassId != MI_VPE_SCL_REAL_PASSID)
        {
            continue;
        }
        memcpy(&pstSclPortRes->stMutexPortMode, &pstSclPortRes->stPortMode, sizeof(MI_VPE_PortMode_t));
        if (pstSclPortRes->bSetPortCrop == TRUE)
        {
            memcpy(&pstSclPortRes->stMutexPortCrop, &pstSclPortRes->stPortCrop, sizeof(MI_SYS_WindowRect_t));
        }
        memcpy(&pstSclPortRes->stMutexShowPosition, &pstSclPortRes->stShowPosition, sizeof(MI_SYS_WindowRect_t));
        if ((u8SclId != 2 || !(pstSclRes->u32SclOutPutMode & E_MHAL_SCL_OUTPUT_MODE_SCALING_2LEVEL_MODE)) && pstSclPortRes->bSetPortCrop == FALSE)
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
                u16Width = pstInputTaskFrameData->stContentCropWindow.u16Width;
                u16Height = ((pstChnRes->stChnnAttr.eRunningMode & E_MI_VPE_RUN_CAM_MODE)
                             && pstChnRes->stMutexChnnPara.eHDRType != E_MI_VPE_HDR_TYPE_OFF) ?
                            pstInputTaskFrameData->stContentCropWindow.u16Height / 2 : pstInputTaskFrameData->stContentCropWindow.u16Height;
            }
            pstSclRes->stSclPortRes[u8SclId].stMutexPortCrop.u16X = 0;
            pstSclRes->stSclPortRes[u8SclId].stMutexPortCrop.u16Y = 0;
            if (pstChnRes->eMutexRotationType == E_MI_SYS_ROTATE_90 || pstChnRes->eMutexRotationType == E_MI_SYS_ROTATE_270)
            {
                pstSclRes->stSclPortRes[u8SclId].stMutexPortCrop.u16Width = u16Height;
                pstSclRes->stSclPortRes[u8SclId].stMutexPortCrop.u16Height = u16Width;
            }
            else
            {
                pstSclRes->stSclPortRes[u8SclId].stMutexPortCrop.u16Width = u16Width;
                pstSclRes->stSclPortRes[u8SclId].stMutexPortCrop.u16Height = u16Height;
            }
        }
    }

    u16Width = pstInputTaskFrameData->stContentCropWindow.u16Width;
    u16Height = ((pstChnRes->stChnnAttr.eRunningMode & E_MI_VPE_RUN_CAM_MODE) && pstChnRes->stMutexChnnPara.eHDRType != E_MI_VPE_HDR_TYPE_OFF) ?
                pstInputTaskFrameData->stContentCropWindow.u16Height / 2 : pstInputTaskFrameData->stContentCropWindow.u16Height;
    if (pstChnRes->eMutexRotationType == E_MI_SYS_ROTATE_90 || pstChnRes->eMutexRotationType == E_MI_SYS_ROTATE_270)
    {
        MI_U16 u16temp = u16Width;

        u16Width = u16Height;
        u16Height = u16temp;
    }

    for (u8SclId = 0; u8SclId < MI_VPE_MAX_SCL_NUM; u8SclId++)
    {
        MI_U8 u8PassPortId = pstChnRes->stMhalSclPortInfo[u8SclId].u8PassPortId;
        MI_U8 u8ModulePortId = pstChnRes->stMhalSclPortInfo[u8SclId].u8ModulePortId;

        if (pstChnRes->stMhalSclPortInfo[u8SclId].u8PassId != MI_VPE_SCL_REAL_PASSID)
        {
            continue;
        }
        _MI_VPE_GetSclResForMhalPort(pstInputTask->u32ChnId, u8SclId, &pstSclPortRes);
        if (pstSclPortRes->bEnable == TRUE && pstChnRes->stPortRes[u8ModulePortId].bEnable == TRUE)
        {
            if (pstSclPortRes->stMutexPortMode.u16Width == 0 || pstSclPortRes->stMutexPortMode.u16Height == 0)
            {
                DBG_ERR(2930, "pass0 scl %d, have en, but width %d, height %d ==0\n", u8SclId, pstSclPortRes->stMutexPortMode.u16Width,
                        pstSclPortRes->stMutexPortMode.u16Height);
                continue;
            }
            pstBufConfig->astOutputPortPerfBufConfig[u8PassPortId].eBufType = E_MI_SYS_BUFDATA_FRAME;
            pstBufConfig->astOutputPortPerfBufConfig[u8PassPortId].u64TargetPts = pstInputTask->pastInputPortBufInfo[0]->u64Pts;
            pstBufConfig->astOutputPortPerfBufConfig[u8PassPortId].stFrameCfg.eFrameScanMode = pstInputTaskFrameData->eFrameScanMode;
            pstBufConfig->astOutputPortPerfBufConfig[u8PassPortId].stFrameCfg.eFormat = pstSclPortRes->stMutexPortMode.ePixelFormat;
            pstBufConfig->astOutputPortPerfBufConfig[u8PassPortId].stFrameCfg.u16Width = pstSclPortRes->stMutexPortMode.u16Width;
            pstBufConfig->astOutputPortPerfBufConfig[u8PassPortId].stFrameCfg.u16Height = pstSclPortRes->stMutexPortMode.u16Height;
            pstBufConfig->astOutputPortPerfBufConfig[u8PassPortId].stFrameCfg.stFrameBufExtraConf.bClearPadding = FALSE;
            pstBufConfig->astOutputPortPerfBufConfig[u8PassPortId].stFrameCfg.stFrameBufExtraConf.u16BufHAlignment = 16;
            pstBufConfig->astOutputPortPerfBufConfig[u8PassPortId].stFrameCfg.stFrameBufExtraConf.u16BufVAlignment = 2;
            pstBufConfig->astOutputPortPerfBufConfig[u8PassPortId].u8CusFlag = pstInputTask->pastInputPortBufInfo[0]->u8CusFlag;
            pstBufConfig->bSupportInplaceProcess[u8PassPortId] = FALSE;
            pstBufConfig->bNeedAllocOutputBuf[u8PassPortId] = TRUE;
            bNeedBuff |= pstBufConfig->bNeedAllocOutputBuf[u8PassPortId];
            DBG_INFO(2953, "port %d, width %d, height %d, pixel %d \n", u8PassPortId,
                     pstBufConfig->astOutputPortPerfBufConfig[u8PassPortId].stFrameCfg.u16Width,
                     pstBufConfig->astOutputPortPerfBufConfig[u8PassPortId].stFrameCfg.u16Height,
                     pstBufConfig->astOutputPortPerfBufConfig[u8PassPortId].stFrameCfg.eFormat);
        }
    }

    for (i = 0; i < pstChnRes->u32VirtualPortNum; i++)
    {
        MI_U8 u8PortId = pstChnRes->u32VirPort[i];

        if (pstChnRes->stPortRes[u8PortId].bEnable == TRUE)
        {
            s32Ret = MI_SUCCESS;
            pstBufConfig->astOutputPortPerfBufConfig[u8PortId].eBufType = E_MI_SYS_BUFDATA_FRAME;
            pstBufConfig->astOutputPortPerfBufConfig[u8PortId].u64TargetPts = pstInputTask->pastInputPortBufInfo[0]->u64Pts;
            pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.eFrameScanMode = pstInputTaskFrameData->eFrameScanMode;
            pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.stFrameBufExtraConf.u16BufHAlignment = 16;
            pstBufConfig->bSupportInplaceProcess[u8PortId] = FALSE;
            if (pstDevRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6B0)
            {
                s32Ret = _MI_VPE_GetPortSrcRes(pstChnRes, i, &pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg);
            }
            else
            {
                pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.u16Width = u16Width;
                pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.u16Height = u16Height;
                pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.eFormat = E_MI_SYS_PIXEL_FRAME_YUV422_YUYV;
            }
            pstBufConfig->bNeedAllocOutputBuf[u8PortId] = s32Ret == MI_SUCCESS ? TRUE : FALSE;
            bNeedBuff |= pstBufConfig->bNeedAllocOutputBuf[u8PortId];
            pstSclRealPassRes->stVirPortRes.stPortSize.u16Width = pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.u16Width;
            pstSclRealPassRes->stVirPortRes.stPortSize.u16Height = pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.u16Height;
            pstSclRealPassRes->stVirPortRes.ePixelFormat = pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.eFormat;
            DBG_INFO(2986, "port %d, width %d, height %d, pixel %d \n", u8PortId,
                     pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.u16Width,
                     pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.u16Height,
                     pstBufConfig->astOutputPortPerfBufConfig[u8PortId].stFrameCfg.eFormat);
        }
    }

    mi_sys_GetOutputPortBufExtConf(pstDevRes->hMiDev, pstInputTask->u32ChnId, MI_VPE_SCL_REAL_PASSID, MI_VPE_SCLREALPASS_ISPPORTID,
                                   &stFrameBufExtraCfg);
    if (pstChnRes->stSclFramePassRes.stSclRes.u32SclOutPutMode && pstChnRes->stSclFramePassRes.bEnInput[0] == TRUE)
    {
        pstSclRealPassRes->stIspPortRes.bEnable = TRUE;
    }

    if (pstSclRealPassRes->stIspPortRes.bEnable == TRUE)
    {
        MI_U16 u16IspHeight = 0;

        if (pstChnRes->stMutexCropWin.u16Width && pstChnRes->stMutexCropWin.u16Height)
        {
            pstSclRealPassRes->stIspPortRes.stPortSize.u16Width = pstChnRes->stMutexCropWin.u16Width;
            pstSclRealPassRes->stIspPortRes.stPortSize.u16Height = pstChnRes->stMutexCropWin.u16Height;
        }
        else
        {
            pstSclRealPassRes->stIspPortRes.stPortSize.u16Width = u16Width;
            pstSclRealPassRes->stIspPortRes.stPortSize.u16Height = u16Height;
        }
        u16IspHeight = pstSclRealPassRes->stIspPortRes.stPortSize.u16Height;
        if (pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE)
        {
            u16IspHeight = MI_VPE_ALIGN_UP(u16IspHeight, stFrameBufExtraCfg.u16BufVAlignment) * pstChnRes->stChnnAttr.u32ChannelNum;
        }
        pstBufConfig->astOutputPortPerfBufConfig[3].eBufType = E_MI_SYS_BUFDATA_FRAME;
        pstBufConfig->astOutputPortPerfBufConfig[3].u64TargetPts = pstInputTask->pastInputPortBufInfo[0]->u64Pts;
        pstBufConfig->astOutputPortPerfBufConfig[3].stFrameCfg.eFrameScanMode = pstInputTaskFrameData->eFrameScanMode;
        pstBufConfig->astOutputPortPerfBufConfig[3].stFrameCfg.eFormat = pstSclRealPassRes->stIspPortRes.ePixelFormat;
        pstBufConfig->astOutputPortPerfBufConfig[3].stFrameCfg.u16Width = pstSclRealPassRes->stIspPortRes.stPortSize.u16Width;
        pstBufConfig->astOutputPortPerfBufConfig[3].stFrameCfg.u16Height = u16IspHeight;
        pstBufConfig->astOutputPortPerfBufConfig[3].stFrameCfg.stFrameBufExtraConf.bClearPadding = FALSE;
        pstBufConfig->astOutputPortPerfBufConfig[3].stFrameCfg.stFrameBufExtraConf.u16BufHAlignment = 16;
        pstBufConfig->astOutputPortPerfBufConfig[3].stFrameCfg.stFrameBufExtraConf.u16BufVAlignment = 2;
        pstBufConfig->astOutputPortPerfBufConfig[3].u8CusFlag = pstInputTask->pastInputPortBufInfo[0]->u8CusFlag;
        pstBufConfig->bSupportInplaceProcess[3] = FALSE;
        pstBufConfig->bNeedAllocOutputBuf[3] = TRUE;
        bNeedBuff |= pstBufConfig->bNeedAllocOutputBuf[3];
        DBG_INFO(3043, "port %d, width %d, height %d, pixel %d \n", MI_VPE_SCLREALPASS_ISPPORTID,
                 pstBufConfig->astOutputPortPerfBufConfig[3].stFrameCfg.u16Width, pstBufConfig->astOutputPortPerfBufConfig[3].stFrameCfg.u16Height,
                 pstBufConfig->astOutputPortPerfBufConfig[3].stFrameCfg.eFormat);
    }

    if (pstSclRealPassRes->stIrPortRes.bEnable == TRUE)
    {
        pstSclRealPassRes->stIrPortRes.stPortSize.u16Width = u16Width / 2;
        pstSclRealPassRes->stIrPortRes.stPortSize.u16Height = u16Height / 2;
        pstSclRealPassRes->stIrPortRes.ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
        pstBufConfig->astOutputPortPerfBufConfig[4].eBufType = E_MI_SYS_BUFDATA_FRAME;
        pstBufConfig->astOutputPortPerfBufConfig[4].u64TargetPts = pstInputTask->pastInputPortBufInfo[0]->u64Pts;
        pstBufConfig->astOutputPortPerfBufConfig[4].stFrameCfg.eFrameScanMode = pstInputTaskFrameData->eFrameScanMode;
        pstBufConfig->astOutputPortPerfBufConfig[4].stFrameCfg.eFormat = pstSclRealPassRes->stIrPortRes.ePixelFormat;
        pstBufConfig->astOutputPortPerfBufConfig[4].stFrameCfg.u16Width = pstSclRealPassRes->stIrPortRes.stPortSize.u16Width;
        pstBufConfig->astOutputPortPerfBufConfig[4].stFrameCfg.u16Height = pstSclRealPassRes->stIrPortRes.stPortSize.u16Height;
        pstBufConfig->astOutputPortPerfBufConfig[4].stFrameCfg.stFrameBufExtraConf.bClearPadding = FALSE;
        pstBufConfig->astOutputPortPerfBufConfig[4].stFrameCfg.stFrameBufExtraConf.u16BufHAlignment = 16;
        pstBufConfig->astOutputPortPerfBufConfig[4].stFrameCfg.stFrameBufExtraConf.u16BufVAlignment = 2;
        pstBufConfig->astOutputPortPerfBufConfig[4].u8CusFlag = pstInputTask->pastInputPortBufInfo[0]->u8CusFlag;
        pstBufConfig->bSupportInplaceProcess[4] = FALSE;
        pstBufConfig->bNeedAllocOutputBuf[4] = TRUE;
        bNeedBuff |= pstBufConfig->bNeedAllocOutputBuf[4];
        DBG_INFO(3069, "port %d, width %d, height %d, pixel %d \n", MI_VPE_SCLREALPASS_IRPORTID,
                 pstBufConfig->astOutputPortPerfBufConfig[4].stFrameCfg.u16Width, pstBufConfig->astOutputPortPerfBufConfig[4].stFrameCfg.u16Height,
                 pstBufConfig->astOutputPortPerfBufConfig[4].stFrameCfg.eFormat);
    }

    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_FLOW, 3073, "flow \n");
    pstDevRes->u32PointLine = 3075;
    if (bNeedBuff == FALSE)
    {
        MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 3079, "all port disable, drop input\n");
        ePrePareTaskStatus = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }

EXIT:
    MI_VPE_GET_TIME_US(pstPassDebugInfo->stPrePareFuncDbg.u64DoneTime);
    MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_FUNC_TIME, 3090, "Prepare CostTime %llu, Isr->Prepare time %llu \n",
                      MI_VPE_TIME_DIFF(pstPassDebugInfo->stPrePareFuncDbg.u64DoneTime, pstPassDebugInfo->stPrePareFuncDbg.u64EnterTime),
                      pstSclRes->bUsed ?
                      MI_VPE_TIME_DIFF(pstPassDebugInfo->stPrePareFuncDbg.u64EnterTime, pstDevRes->stSclRealIsr.u64FrameDoneTime) :
                      MI_VPE_TIME_DIFF(pstPassDebugInfo->stPrePareFuncDbg.u64EnterTime, pstDevRes->stIspIsr.u64FrameDoneTime));

    if (ePrePareTaskStatus == E_MI_SYS_TASK_PREPARE_SUCCESS && pstInputTaskFrameData->ePhylayoutType == NORMAL_FRAME_DATA
        && pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FRAME && pstPassDebugInfo->bClearInputBuffer == TRUE)
    {
        void *pBuffer = NULL;
        MI_U32 u32BuffSize = pstInputTask->pastInputPortBufInfo[0]->stFrameData.u32BufSize;

        pBuffer = mi_sys_Vmap(pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[0], u32BuffSize, FALSE);
        memset(pBuffer, 0, u32BuffSize);
        mi_sys_UnVmap(pBuffer);
    }

    if (ePrePareTaskStatus == E_MI_SYS_TASK_PREPARE_BUSY)
    {
        MI_BOOL bOverTime = FALSE;

        _MI_VPE_AdjustFuncRewindStatus(&pstPassDebugInfo->stPrePareFuncDbg.u64LastRewindTime, &bOverTime);
        ePrePareTaskStatus = bOverTime == TRUE ? E_MI_SYS_TASK_PREPARE_DROP : ePrePareTaskStatus;
    }
    else
    {
        pstPassDebugInfo->stPrePareFuncDbg.u64LastRewindTime = 0;
    }

    if (ePrePareTaskStatus == E_MI_SYS_TASK_PREPARE_DROP)
    {
        pstPassDebugInfo->u64DropTaskCnt++;
        MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 3120, "drop task cnt %llu \n", pstPassDebugInfo->u64DropTaskCnt);
    }

    MI_VPE_CHN_UP_READ(3123, pstChnRes);

    return ePrePareTaskStatus;
}

static mi_sys_TaskPrepareRes_e _MI_SclReal_OnPrepareOutputTaskMetaInfo(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                                                       mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                                       mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_U32 u8PortId = 0;
    MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[pstInputTask->u32ChnId];
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_FLOW, 3133, "flow \n");
    MI_VPE_CHN_DOWN_READ(3135, pstChnRes);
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

            if (pstChnRes->u64ChnFrameCnt < pstChnRes->u32DropEndCnt && (pstChnRes->stChnnAttr.eRunningMode & E_MI_VPE_RUN_REALTIME_TOP_MODE))
            {
                DBG_INFO(3154, KERN_DEBUG "%s vpe port %u, drop\n", __func__, u8PortId);
                pstOutputTask->pastOutputPortBufInfo[u8PortId]->bDrop = TRUE;
            }
            else
            {
                pstOutputTask->pastOutputPortBufInfo[u8PortId]->bDrop = FALSE;
            }
        }
    }
    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_FLOW, 3163, "flow \n");
    MI_VPE_CHN_UP_READ(3165, pstChnRes);

    return E_MI_SYS_TASK_PREPARE_SUCCESS;
}

MI_S32 _MI_VPE_GetIspInRdmaCropYCShift(MI_VPE_ChnRes_t *pstChnRes, MI_U32 u32Stride, MI_U32 *pu32YShift, MI_U32 *pu32CShift, MI_U16 *pu16StartX)
{
    MI_U8 u8StartXoffsetAlign = pstChnRes->stRealIspInputCfg.u32DmaFbcEnable == TRUE ? 8 : 2;
    MI_U16 u16StartX = pstChnRes->stRealHWCrop.u16X;
    MI_U32 u32YShift = 0, u32CShift = 0;

    u32YShift = pstChnRes->stRealHWCrop.u16Y * u32Stride;
    u32CShift = u32YShift / 2;
    if (u16StartX >= 64)
    {
        MI_U16 u16Tmp = u16StartX / 64;

        u32YShift += u16Tmp * 64;
        u32CShift += u16Tmp * 64;
        u16StartX -= u16Tmp * 64;
    }
    u16StartX = u16StartX / u8StartXoffsetAlign * u8StartXoffsetAlign;
    *pu32YShift = u32YShift;
    *pu32CShift = u32CShift;
    *pu16StartX = u16StartX;

    return MI_SUCCESS;
}

void MI_VPE_SetEnqueueMsg(MI_VPE_CHANNEL VpeCh, MI_BOOL bEnqueued)
{
    MI_U64 u64Msg = bEnqueued ? 1 : 0;

    u64Msg |= 4ULL << 61;
    mi_sys_SetInputPortSidebandMsg(_stModRes.stDevRes.hMiDev, VpeCh, 0, 0, u64Msg);
}

static mi_sys_TaskStatus_e _MI_SclReal_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                        mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_BOOL bRotChanged = FALSE;
    MI_BOOL bInputChanged = FALSE;
    MI_BOOL bIspMirrorFlipChanged = FALSE;
    MI_BOOL bChnCropChange = FALSE;
    MI_BOOL bHasOutBuf = FALSE;
    MI_BOOL bSclUsed = FALSE;
    MI_U8 i = 0;
    MI_U8 u8SclId = 0;
    mi_vpe_TaskDebugInfo_t stTaskInfo;
    MI_BOOL bAllFrameRateCtl = TRUE;
    mi_sys_TaskStatus_e eTaskStatus = E_MI_SYS_TASK_RUNING;
    MI_U64 u64SclProcessCostTime = 0, u64IspProcessCostTime = 0;
    MI_U8 u8IspChnId = 0;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnRes = NULL;
    MI_VPE_SclRealPassRes_t *pstSclRealPassRes = NULL;
    MI_VPE_SclRes_t *pstSclRes = NULL;
    MI_VPE_SclPortRes_t *pstSclPortRes = NULL;
    MI_VPE_PassDebugInfo_t *pstPassDebugInfo = NULL;
    MHalHDRType_e eMhalHDRMode = E_MHAL_HDR_TYPE_OFF;
    MI_BOOL bHDRLinearCapModeEn = FALSE;
    MI_U32 u32HDRLinearFrameID = 0xff;
    MI_SYS_WindowSize_t stIspRotAfterSize;
    MI_U16 u16ValidSrcHeight = 0;

    memset(&stTaskInfo, 0, sizeof(mi_vpe_TaskDebugInfo_t));
    memset(&stIspRotAfterSize, 0, sizeof(MI_SYS_WindowSize_t));
    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_FLOW, 3250, "flow \n");
    pstDevRes->u32PointLine = 3252;
    MI_SYS_BUG_ON(3253, !pstInputTask);
    MI_VPE_CHECK_CHNID(3254, pstInputTask->u32ChnId);
    pstChnRes = &pstDevRes->astChnRes[pstInputTask->u32ChnId];
    pstSclRealPassRes = &pstChnRes->stSclRealPassRes;
    pstSclRes = &pstSclRealPassRes->stSclRes;
    pstPassDebugInfo = &pstSclRealPassRes->stPassDebugInfo;
    pstPassDebugInfo->stEnqueFuncDbg.u64Cnt++;

    MI_VPE_CHN_DOWN_READ(3263, pstChnRes);
    if (pstInputTask->u32MaxValidInputPortNum != 1 || pstInputTask->pastInputPortBufInfo[0] == NULL
        || pstChnRes->eStatus != E_MI_VPE_CHANNEL_STATUS_START)
    {
        MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 3267, "maxValidinputNum %d, inputbufferinfo %p, chn status %d\n",
                          pstInputTask->u32MaxValidInputPortNum, pstInputTask->pastInputPortBufInfo[0], pstChnRes->eStatus);
        eTaskStatus = (pstChnRes->stChnnAttr.eRunningMode & E_MI_VPE_RUN_REALTIME_TOP_MODE) ? E_MI_SYS_TASK_RETRY_LATER : E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    MI_VPE_GET_TIME_US(pstPassDebugInfo->stEnqueFuncDbg.u64EnterTime);
    if (pstMHALCMDQ == NULL)
    {
        pstOutputTask->pOutputTaskDrvPrivData = CamOsMemCacheAlloc(&pstDevRes->stTaskInfoMemCach);
        pstInputTask->pInputTaskDrvPrivData = CamOsMemCacheAlloc(&pstDevRes->stTaskInfoMemCach);
        stTaskInfo.u32TaskIsrCnt = pstDevRes->stIspIsr.u32FrameDoneCnt;
        stTaskInfo.bSclUsed = FALSE;
        if (pstOutputTask->pOutputTaskDrvPrivData && pstInputTask->pInputTaskDrvPrivData)
        {
            memcpy(pstOutputTask->pOutputTaskDrvPrivData, &stTaskInfo, sizeof(mi_vpe_TaskDebugInfo_t));
            memcpy(pstInputTask->pInputTaskDrvPrivData, &stTaskInfo, sizeof(mi_vpe_TaskDebugInfo_t));
        }
        else
        {
            DBG_ERR(3291, "memcashe alloc fail \n");
        }
    }

    pstPassDebugInfo->last_jiffies = jiffies;
    pstSclRes->bUseDMA = FALSE;
    pstSclRes->pstCmdQInf = pstMHALCMDQ;
    pstDevRes->pstSclRealCmdQInf = pstMHALCMDQ;
    bInputChanged = _MI_VPE_CheckInputChanged(pstInputTask->u32ChnId, &pstSclRealPassRes->stRealSrcWin, pstInputTask->pastInputPortBufInfo[0]);
    bRotChanged = _MI_VPE_CheckRotationChanged(pstInputTask->u32ChnId);
    bIspMirrorFlipChanged = _MI_VPE_CheckIspMirrorFlipChanged(pstInputTask->u32ChnId);

    if ((pstChnRes->stChnnAttr.eRunningMode & E_MI_VPE_RUN_CAM_MODE) && pstChnRes->stMutexChnnPara.eHDRType != E_MI_VPE_HDR_TYPE_OFF)
    {
        u16ValidSrcHeight = pstSclRealPassRes->stRealSrcWin.u16Height / 2;
    }
    else
    {
        u16ValidSrcHeight = pstSclRealPassRes->stRealSrcWin.u16Height;
    }
    if (pstChnRes->stChnnAttr.eRunningMode & E_MI_VPE_RUN_REALTIME_TOP_MODE)
    {
        pstSclRealPassRes->stRealSrcWin.u32Stride[0] = 0;
    }
    if (pstChnRes->eRealRotationType == E_MI_SYS_ROTATE_90 || pstChnRes->eRealRotationType == E_MI_SYS_ROTATE_270)
    {
        stIspRotAfterSize.u16Width = u16ValidSrcHeight;
        stIspRotAfterSize.u16Height = pstSclRealPassRes->stRealSrcWin.u16Width;
    }
    else
    {
        stIspRotAfterSize.u16Width = pstSclRealPassRes->stRealSrcWin.u16Width;
        stIspRotAfterSize.u16Height = u16ValidSrcHeight;
    }
    bChnCropChange = _MI_VPE_CheckChannelCropChanged(pstInputTask->u32ChnId, stIspRotAfterSize.u16Width, stIspRotAfterSize.u16Height);

    if (_MI_VPE_TransHdrTypeToMhal(pstChnRes->stMutexChnnPara.eHDRType, &eMhalHDRMode) != MI_SUCCESS)
    {
        DBG_ERR(3332, "Trans HdrType %d To Mhal Fail\n", pstChnRes->stMutexChnnPara.eHDRType);
    }
    if (pstChnRes->stMutexChnnPara.eHDRType == E_MI_VPE_HDR_TYPE_SLF_LONG || pstChnRes->stMutexChnnPara.eHDRType == E_MI_VPE_HDR_TYPE_SLF_SHORT)
    {
        bHDRLinearCapModeEn = TRUE;
        u32HDRLinearFrameID = pstChnRes->stMutexChnnPara.eHDRType == E_MI_VPE_HDR_TYPE_SLF_LONG ? 0 : 1;
    }

    if (bIspMirrorFlipChanged || bInputChanged || bRotChanged || pstChnRes->stRealIspInputCfg.eHDRMode != eMhalHDRMode
        || pstChnRes->stRealIspInputCfg.bHDRLinearCapModeEn != bHDRLinearCapModeEn
        || pstChnRes->stRealIspInputCfg.u32HDRLinearFrameID != u32HDRLinearFrameID
        || pstChnRes->stRealIspInputCfg.u323DNRLevel != pstChnRes->stMutexChnnPara.e3DNRLevel)
    {
        MHalVpeIspRotationConfig_t stRotCfg;

        memset(&stRotCfg, 0, sizeof(MHalVpeIspRotationConfig_t));
        stRotCfg.enRotType = _MI_VPE_GetIspRotType(pstChnRes->bRealIspMirror, pstChnRes->bRealIspFlip, pstChnRes->eRealRotationType);
        for (u8IspChnId = 0; u8IspChnId < pstChnRes->stChnnAttr.u32ChannelNum; u8IspChnId++)
        {
            DBG_KMSG(3357, "chn %d subisp %d MHalVpeIspRotationConfig rotate:%d\n", pstInputTask->u32ChnId, u8IspChnId, stRotCfg.enRotType);
            MHalVpeIspRotationConfig(pstChnRes->pIspCtx[u8IspChnId], &stRotCfg);
            if (_MI_VPE_TransPixelFormatToMhal(pstSclRealPassRes->stRealSrcWin.ePixelFormat, &pstChnRes->stRealIspInputCfg.ePixelFormat,
                                               &pstChnRes->stRealIspInputCfg.eDataPrecision) != MI_SUCCESS)
            {
                DBG_ERR(3362, "Trans pixelformat %d To Mhal Fail\n", pstSclRealPassRes->stRealSrcWin.ePixelFormat);
            }
            pstChnRes->stRealIspInputCfg.u32Width = pstSclRealPassRes->stRealSrcWin.u16Width;
            pstChnRes->stRealIspInputCfg.u32Height = u16ValidSrcHeight;
            pstChnRes->stRealIspInputCfg.eCompressMode = E_MHAL_COMPRESS_MODE_NONE;
            pstChnRes->stRealIspInputCfg.u32DmaFbcEnable = pstSclRealPassRes->stRealSrcWin.eCompressMode == E_MI_SYS_COMPRESS_MODE_TO_8BIT;
            pstChnRes->stRealIspInputCfg.eHDRMode = eMhalHDRMode;
            pstChnRes->stRealIspInputCfg.bHDRLinearCapModeEn = bHDRLinearCapModeEn;
            pstChnRes->stRealIspInputCfg.u32HDRLinearFrameID = u32HDRLinearFrameID;
            pstChnRes->stRealIspInputCfg.u323DNRLevel = pstChnRes->stMutexChnnPara.e3DNRLevel;
            DBG_KMSG(3385, "chn %d subisp %d MHalVpeIspInputConfig  res:%u * %u, ePixFmt:%d, dataPre %d, eInput: %d, eHDRMode: %d, u323DNRLevel: %u, FBC %d, intype %d\n",
                     pstInputTask->u32ChnId, u8IspChnId, pstChnRes->stRealIspInputCfg.u32Width, pstChnRes->stRealIspInputCfg.u32Height,
                     pstChnRes->stRealIspInputCfg.ePixelFormat, pstChnRes->stRealIspInputCfg.eDataPrecision, pstChnRes->stRealIspInputCfg.eInput,
                     pstChnRes->stRealIspInputCfg.eHDRMode, pstChnRes->stRealIspInputCfg.u323DNRLevel, pstChnRes->stRealIspInputCfg.u32DmaFbcEnable,
                     pstChnRes->stRealIspInputCfg.enInType);
            MI_VPE_EXEC_FUNC(3390, MHalVpeIspInputConfig(pstChnRes->pIspCtx[u8IspChnId], &pstChnRes->stRealIspInputCfg));
        }

        if (pstSclRes->bUsed == TRUE)
        {
            pstSclRes->stSclInputCfg.u16Width = stIspRotAfterSize.u16Width;
            pstSclRes->stSclInputCfg.u16Height = stIspRotAfterSize.u16Height;
            pstSclRes->stSclInputCfg.eCompressMode = E_MHAL_COMPRESS_MODE_NONE;
            pstSclRes->stSclInputCfg.ePixelFormat = E_MHAL_PIXEL_FRAME_YUV422_YUYV;
            DBG_KMSG(3400, "chn %d MHalVpeSclInputConfig:  res: %u*%u, eCompressMode: %d, ePixelFormat: %d \n", pstInputTask->u32ChnId,
                     pstSclRes->stSclInputCfg.u16Width, pstSclRes->stSclInputCfg.u16Height, pstSclRes->stSclInputCfg.eCompressMode,
                     pstSclRes->stSclInputCfg.ePixelFormat);
            MI_VPE_EXEC_FUNC(3404, MHalVpeSclInputConfig(pstSclRes->pSclCtx, &pstSclRes->stSclInputCfg));
        }
    }

    if (pstOutputTask == NULL)
    {
        MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 3410, "output task %p \n", pstOutputTask);
        eTaskStatus = (pstChnRes->stChnnAttr.eRunningMode & E_MI_VPE_RUN_REALTIME_TOP_MODE) ? E_MI_SYS_TASK_RETRY_LATER : E_MI_SYS_TASK_DROP;
        pstPassDebugInfo->u32EnqueOutTaskNullCnt++;
        goto EXIT;
    }

    for (u8SclId = 0; u8SclId < MI_VPE_MAX_SCL_NUM; u8SclId++)
    {
        MI_U8 u8PassPortId = pstChnRes->stMhalSclPortInfo[u8SclId].u8PassPortId;

        _MI_VPE_GetSclResForMhalPort(pstInputTask->u32ChnId, u8SclId, &pstSclPortRes);
        if (pstChnRes->stMhalSclPortInfo[u8SclId].u8PassId != MI_VPE_SCL_REAL_PASSID)
        {
            continue;
        }
        if (pstOutputTask->pastOutputPortBufInfo[u8PassPortId])
        {
            bHasOutBuf = TRUE;
            bSclUsed = TRUE;
            pstSclRealPassRes->stPortDebugInfo[u8PassPortId].u64GetOutputBufferCnt++;
            if (pstSclPortRes->stBindSetting.u32BindMode == 0)
            {
                pstSclPortRes->stBindSetting.u32BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
            }
        }
        else if (pstSclPortRes->bEnable == TRUE)
        {
            pstSclRealPassRes->stPortDebugInfo[u8PassPortId].u64GetOutputBuffFailCnt++;
            bAllFrameRateCtl &= pstOutputTask->bOutputPortMaskedByFrmrateCtrl[u8PassPortId];
        }
    }

    for (i = 0; i < pstChnRes->u32VirtualPortNum; i++)
    {
        MI_U8 u8PortId = pstChnRes->u32VirPort[i];

        if (pstOutputTask->pastOutputPortBufInfo[u8PortId])
        {
            pstSclRealPassRes->stPortDebugInfo[u8PortId].u64GetOutputBufferCnt++;
            bHasOutBuf = TRUE;
            bSclUsed = TRUE;
        }
        else if (pstSclRealPassRes->stVirPortRes.bEnable == TRUE)
        {
            pstSclRealPassRes->stPortDebugInfo[u8PortId].u64GetOutputBuffFailCnt++;
        }
    }

    if (pstSclRealPassRes->stIspPortRes.bEnable == TRUE)
    {
        if (pstOutputTask->pastOutputPortBufInfo[3])
        {
            pstSclRealPassRes->stPortDebugInfo[3].u64GetOutputBufferCnt++;
            bHasOutBuf = TRUE;
        }
        else
        {
            pstSclRealPassRes->stPortDebugInfo[3].u64GetOutputBuffFailCnt++;
            bAllFrameRateCtl &= pstOutputTask->bOutputPortMaskedByFrmrateCtrl[3];
        }
    }

    if (pstSclRealPassRes->stIrPortRes.bEnable == TRUE)
    {
        if (pstOutputTask->pastOutputPortBufInfo[4])
        {
            pstSclRealPassRes->stPortDebugInfo[4].u64GetOutputBufferCnt++;
            bHasOutBuf = TRUE;
        }
        else
        {
            pstSclRealPassRes->stPortDebugInfo[4].u64GetOutputBuffFailCnt++;
            bAllFrameRateCtl &= pstOutputTask->bOutputPortMaskedByFrmrateCtrl[4];
        }
    }

    if (bHasOutBuf == FALSE)
    {
        MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 3488, "all output not get output buffer, drop \n");
        eTaskStatus = bAllFrameRateCtl ? E_MI_SYS_TASK_DROP : E_MI_SYS_TASK_RETRY_LATER;
        goto EXIT;
    }

    if (bSclUsed)
    {
        MI_U64 u64SclProcessBegTime = 0, u64SclProcessEndTime = 0;

        MI_VPE_GET_TIME_US(u64SclProcessBegTime);
        _MI_VPE_Scl_Process(pstInputTask->u32ChnId, pstInputTask->pastInputPortBufInfo[0], pstOutputTask, MI_VPE_SCL_REAL_PASSID);
        MI_VPE_GET_TIME_US(u64SclProcessEndTime);
        u64SclProcessCostTime = MI_VPE_TIME_DIFF(u64SclProcessEndTime, u64SclProcessBegTime);
    }

    for (u8IspChnId = 0; u8IspChnId < pstChnRes->stChnnAttr.u32ChannelNum; u8IspChnId++)
    {
        MI_PHY phyInputAddr[3] = {0};
        MI_U32 u32InputStride[3] = {0};
        MI_U32 IspInYaddrShift = 0, IspInCaddrShift = 0;
        MI_U16 u16IspRdmaStartX = 0;
        MI_U32 YaddrShift = 0, CaddrShift = 0;
        MHalVpeIspProcessConfig_t stIspProcessCfg;
        MHalFrameInfo_t stFrameInfo;

        memset(&stIspProcessCfg, 0, sizeof(MHalVpeIspProcessConfig_t));
        memset(&stFrameInfo, 0, sizeof(MHalFrameInfo_t));
        for (i = 0; i < pstOutputTask->u32MaxValidOutputPortNum; i++)
        {
            if (pstOutputTask->pastOutputPortBufInfo[i])
            {
                stFrameInfo.u64NextPTS = pstOutputTask->pastOutputPortBufInfo[i]->u64Pts;
                if (stFrameInfo.u64NextPTS == (MI_U64)-1)
                {
                    if (pstSclRes->bUsed == TRUE)
                    {
                        stFrameInfo.u64NextPTS = pstDevRes->u64SclDonePts;
                    }
                    else
                    {
                        stFrameInfo.u64NextPTS = pstDevRes->u64IspDonePts;
                    }
                }
                break;
            }
        }
        MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_PTS, 3547, "chn %d MHalVpeIspNextFramePTS %llu \n", pstInputTask->u32ChnId,
                          stFrameInfo.u64NextPTS);
        MHalVpeIspNextFramePTS(pstChnRes->pIspCtx[u8IspChnId], pstMHALCMDQ, &stFrameInfo);

        if (pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FRAME)
        {
            memcpy(u32InputStride, pstInputTask->pastInputPortBufInfo[0]->stFrameData.u32Stride, sizeof(u32InputStride));
            memcpy(phyInputAddr, pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr, sizeof(phyInputAddr));
            if (pstChnRes->stMutexChnnPara.eHDRType == E_MI_VPE_HDR_TYPE_SLF_LONG)
            {
                MI_U16 u16ValidSrcHeight = pstSclRealPassRes->stRealSrcWin.u16Height;

                if (pstInputTask->pastInputPortBufInfo[0]->stFrameData.u32BufSize >= u16ValidSrcHeight * u32InputStride[0])
                {
                    u16ValidSrcHeight = u16ValidSrcHeight / 2;
                    phyInputAddr[0] += u16ValidSrcHeight * u32InputStride[0];
                    MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_BUFFER, 3563,
                                      "chnid:%u, inputaddr:0x%llx, u16ValidSrcHeight:%u, inputframeheight:%u, stride:%u, bufsize:%u \n",
                                      pstInputTask->u32ChnId, phyInputAddr[0], u16ValidSrcHeight,
                                      pstInputTask->pastInputPortBufInfo[0]->stFrameData.u16Height, u32InputStride[0],
                                      pstInputTask->pastInputPortBufInfo[0]->stFrameData.u32BufSize);
                }
                else
                {
                    DBG_ERR(3568, "bufsize wrong, u32BufSize:%u < Height:%u * stride:%u ",
                            pstInputTask->pastInputPortBufInfo[0]->stFrameData.u32BufSize, pstSclRealPassRes->stRealSrcWin.u16Height,
                            u32InputStride[0]);
                }
            }
            else if (pstChnRes->stMutexChnnPara.eHDRType == E_MI_VPE_HDR_TYPE_SLF_SHORT)
            {
                MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_BUFFER, 3573,
                                  "chnid:%u, inputaddr:0x%llx, inputframeheight:%u, stride:%u, bufsize:%u \n", pstInputTask->u32ChnId,
                                  phyInputAddr[0], pstInputTask->pastInputPortBufInfo[0]->stFrameData.u16Height, u32InputStride[0],
                                  pstInputTask->pastInputPortBufInfo[0]->stFrameData.u32BufSize);
            }
        }
        else
        {
            MI_SYS_WindowSize_t *pstIspPortsize = &pstSclRealPassRes->stIspPortRes.stPortSize;
            MI_SYS_FrameBufExtraConfig_t stBufExtraConf;
            MI_U16 u16BuffW = 0, u16BuffH = 0;

            memset(&stBufExtraConf, 0, sizeof(MI_SYS_FrameBufExtraConfig_t));
            u32InputStride[0] = pstInputTask->pastInputPortBufInfo[0]->stFrameDataMultiPlane.stSubPlanes[u8IspChnId].u16Stride[0];
            u32InputStride[1] = pstInputTask->pastInputPortBufInfo[0]->stFrameDataMultiPlane.stSubPlanes[u8IspChnId].u16Stride[1];
            memcpy(phyInputAddr, pstInputTask->pastInputPortBufInfo[0]->stFrameDataMultiPlane.stSubPlanes[u8IspChnId].phyAddr,
                   sizeof(pstInputTask->pastInputPortBufInfo[0]->stFrameDataMultiPlane.stSubPlanes[u8IspChnId].phyAddr));
            mi_sys_GetOutputPortBufExtConf(pstDevRes->hMiDev, pstInputTask->u32ChnId, MI_VPE_SCL_REAL_PASSID, MI_VPE_SCLREALPASS_ISPPORTID,
                                           &stBufExtraConf);
            u16BuffW = MI_VPE_ALIGN_UP(pstIspPortsize->u16Width, stBufExtraConf.u16BufHAlignment);
            u16BuffH = MI_VPE_ALIGN_UP(pstIspPortsize->u16Height, stBufExtraConf.u16BufVAlignment);
            if (pstSclRealPassRes->stIspPortRes.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
            {
                YaddrShift = u16BuffW * u16BuffH * u8IspChnId;
                CaddrShift = u16BuffW * (u16BuffH / 2) * u8IspChnId;
            }
            else if (pstSclRealPassRes->stIspPortRes.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422)
            {
                YaddrShift = u16BuffW * u16BuffH * u8IspChnId;
                CaddrShift = u16BuffW * u16BuffH * u8IspChnId;
            }
            else if (pstSclRealPassRes->stIspPortRes.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
            {
                YaddrShift = u16BuffW * u16BuffH * u8IspChnId * 2;
            }
        }

        if (pstChnRes->stMutexCropWin.u16Width && pstChnRes->stMutexCropWin.u16Height)
        {
            _MI_VPE_GetIspInRdmaCropYCShift(pstChnRes, u32InputStride[0], &IspInYaddrShift, &IspInCaddrShift, &u16IspRdmaStartX);
        }
        stIspProcessCfg.stVidInfo.u32Stride[0] = u32InputStride[0];
        stIspProcessCfg.stVidInfo.u32Stride[1] = u32InputStride[1];
        stIspProcessCfg.stVidInfo.u32Stride[2] = u32InputStride[2];
        stIspProcessCfg.stVidInfo.u64PhyAddr[0] = phyInputAddr[0];
        stIspProcessCfg.stVidInfo.u64PhyAddr[1] = phyInputAddr[1];
        stIspProcessCfg.stVidInfo.u64PhyAddr[2] = phyInputAddr[2];
        stIspProcessCfg.stVidInfo.u32StartOffsetX[0] = u16IspRdmaStartX;
        stIspProcessCfg.stVidInfo.u32StartOffsetX[1] = u16IspRdmaStartX;
        stIspProcessCfg.stVidInfo.u32StartOffsetX[2] = u16IspRdmaStartX;
        stIspProcessCfg.stVidInfo.u64MetaInfo = pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_MULTIPLANE ?
                                                pstInputTask->pastInputPortBufInfo[0]->stFrameDataMultiPlane.stSubPlanes[u8IspChnId].u64FrameId :
                                                MI_SYS_CLEAR_SIDEBAND_MSG_ACK(pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg);
        stIspProcessCfg.stVidInfo.u16CustomFlag = pstInputTask->pastInputPortBufInfo[0]->u8CusFlag;

        if (pstOutputTask->pastOutputPortBufInfo[3])
        {
            MI_VPE_PortDebugInfo_t *pstIspPortDebugInfo = &pstSclRealPassRes->stPortDebugInfo[3];

            stIspProcessCfg.stExtDmaCfg.bDmaPortEn = TRUE;
            stIspProcessCfg.stExtDmaCfg.enFormat = (MHalPixelFormat_e)pstSclRealPassRes->stIspPortRes.ePixelFormat;
            if (pstChnRes->stRealHWCrop.u16Width && pstChnRes->stRealHWCrop.u16Height && pstSclRealPassRes->stIspPortRes.bEnable == TRUE)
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
            stIspProcessCfg.stExtDmaCfg.u64PhyAddr[0] = pstOutputTask->pastOutputPortBufInfo[3]->stFrameData.phyAddr[0] + YaddrShift;
            stIspProcessCfg.stExtDmaCfg.u64PhyAddr[1] = pstOutputTask->pastOutputPortBufInfo[3]->stFrameData.phyAddr[1] + CaddrShift;
            stIspProcessCfg.stExtDmaCfg.u64PhyAddr[2] = pstOutputTask->pastOutputPortBufInfo[3]->stFrameData.phyAddr[2];
            stIspProcessCfg.stExtDmaCfg.u64MetaInfo = MI_SYS_CLEAR_SIDEBAND_MSG_ACK(pstInputTask->pastInputPortBufInfo[0]->u64SidebandMsg);
            MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_BUFFER, 3660,
                              "chn %d isp output port: bcropen %d, crop(%d,%d,%d,%d), bporten %d, pixel %d, phy(0x%llx, 0x%llx), stride(%d,%d), metainfo 0x%llx\n",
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
            {
                DBG_ERR(3687, "can not only enable port 4 (IR port) \n");
            }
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
        MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_BUFFER, 3710,
                          "chn %d isp%d ir port: bporten %d, phy(0x%llx, 0x%llx), stride(%d,%d), metainfo 0x%llx \n", pstOutputTask->u32ChnId,
                          u8IspChnId, stIspProcessCfg.stIrDmaCfg.bDmaPortEn, stIspProcessCfg.stIrDmaCfg.u64PhyAddr[0],
                          stIspProcessCfg.stIrDmaCfg.u64PhyAddr[1], stIspProcessCfg.stIrDmaCfg.u32Stride[0], stIspProcessCfg.stIrDmaCfg.u32Stride[1],
                          stIspProcessCfg.stIrDmaCfg.u64MetaInfo);

        if (!(pstChnRes->stChnnAttr.eRunningMode & E_MI_VPE_RUN_REALTIME_TOP_MODE))
        {
            MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_BUFFER, 3717,
                              "chn %d subisp %d isp input buffer:  u64PhyAddr: %llu_%llu_%llu(sys buffer  %llu_%llu_%llu), u32Stride: %u_%u_%u, u64MetaInfo: %llx, startx %d_%d_%d\n",
                              pstInputTask->u32ChnId, u8IspChnId, stIspProcessCfg.stVidInfo.u64PhyAddr[0], stIspProcessCfg.stVidInfo.u64PhyAddr[1],
                              stIspProcessCfg.stVidInfo.u64PhyAddr[2], phyInputAddr[0], phyInputAddr[1], phyInputAddr[2],
                              stIspProcessCfg.stVidInfo.u32Stride[0], stIspProcessCfg.stVidInfo.u32Stride[1], stIspProcessCfg.stVidInfo.u32Stride[2],
                              stIspProcessCfg.stVidInfo.u64MetaInfo, stIspProcessCfg.stVidInfo.u32StartOffsetX[0],
                              stIspProcessCfg.stVidInfo.u32StartOffsetX[1], stIspProcessCfg.stVidInfo.u32StartOffsetX[2]);
        }

        if (pstMHALCMDQ)
        {
            MI_U32 u32idleCmdqBuffNum = 0;

            u32idleCmdqBuffNum = pstMHALCMDQ->MHAL_CMDQ_CheckBufAvailable(pstMHALCMDQ, 0);
            if (u32idleCmdqBuffNum < 2421)
            {
                DBG_WRN(3731, "idle cmdq buffer num %d \n", u32idleCmdqBuffNum);
                eTaskStatus = E_MI_SYS_TASK_DROP;
                goto EXIT;
            }
        }

        {
            MI_U64 u64IspProcessBegTime = 0, u64IspProcessEndTime = 0;

            MI_VPE_GET_TIME_US(u64IspProcessBegTime);
            MI_VPE_EXEC_FUNC(3739, MHalVpeIspProcess(pstChnRes->pIspCtx[u8IspChnId], pstMHALCMDQ, &stIspProcessCfg));
            MI_VPE_GET_TIME_US(u64IspProcessEndTime);
            u64IspProcessCostTime = MI_VPE_TIME_DIFF(u64IspProcessEndTime, u64IspProcessBegTime);
            pstSclRealPassRes->u64IspProcessMaxTime = max(pstSclRealPassRes->u64IspProcessMaxTime, u64IspProcessCostTime);
        }
    }
    if (pstInputTask->pastInputPortBufInfo[0] && pstInputTask->pastInputPortBufInfo[0]->eBufType == E_MI_SYS_BUFDATA_FRAME
        && pstInputTask->pastInputPortBufInfo[0]->stFrameData.ePhylayoutType == REALTIME_FRAME_DATA)
    {
        MI_VPE_SetEnqueueMsg(pstInputTask->u32ChnId, TRUE);
    }
    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_FLOW, 3757, "flow \n");
    pstDevRes->u32PointLine = 3758;
    eTaskStatus = E_MI_SYS_TASK_RUNING;

EXIT:
    MI_VPE_GET_TIME_US(pstPassDebugInfo->stEnqueFuncDbg.u64DoneTime);
    MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_FUNC_TIME, 3766,
                      "enque/sclprocess/ispprocess CostTime (%llu, %llu, %llu), Prepare->Enque time %llu \n",
                      MI_VPE_TIME_DIFF(pstPassDebugInfo->stEnqueFuncDbg.u64DoneTime, pstPassDebugInfo->stEnqueFuncDbg.u64EnterTime),
                      u64SclProcessCostTime, u64IspProcessCostTime,
                      MI_VPE_TIME_DIFF(pstPassDebugInfo->stEnqueFuncDbg.u64EnterTime, pstPassDebugInfo->stPrePareFuncDbg.u64DoneTime));

    if (eTaskStatus == E_MI_SYS_TASK_RETRY_LATER)
    {
        MI_BOOL bOverTime = FALSE;

        _MI_VPE_AdjustFuncRewindStatus(&pstPassDebugInfo->stEnqueFuncDbg.u64LastRewindTime, &bOverTime);
        eTaskStatus = bOverTime == TRUE ? E_MI_SYS_TASK_DROP : eTaskStatus;
    }
    else
    {
        pstPassDebugInfo->stEnqueFuncDbg.u64LastRewindTime = 0;
    }

    if (eTaskStatus == E_MI_SYS_TASK_DROP)
    {
        pstPassDebugInfo->u64DropTaskCnt++;
        MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 3784, "drop task cnt %llu \n", pstPassDebugInfo->u64DropTaskCnt);
    }

    if (eTaskStatus == E_MI_SYS_TASK_RUNING)
    {
        for (u8SclId = 0; u8SclId < MI_VPE_MAX_SCL_NUM; u8SclId++)
        {
            MI_U8 u8PassPortId = pstChnRes->stMhalSclPortInfo[u8SclId].u8PassPortId;

            _MI_VPE_GetSclResForMhalPort(pstInputTask->u32ChnId, u8SclId, &pstSclPortRes);
            if (pstChnRes->stMhalSclPortInfo[u8SclId].u8PassId == MI_VPE_SCL_REAL_PASSID && pstOutputTask->pastOutputPortBufInfo[u8PassPortId]
                && pstSclPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
            {
                if (pstDevRes->u32RingSclId == u8SclId)
                {
                    pstDevRes->u32SquenceNumber = pstOutputTask->pastOutputPortBufInfo[u8PassPortId]->u32SequenceNumber;
                }
                else if (pstDevRes->u32RingSclId > 3)
                {
                    pstDevRes->u32SquenceNumber = pstOutputTask->pastOutputPortBufInfo[u8PassPortId]->u32SequenceNumber;
                    pstDevRes->u32RingSclId = u8SclId;
                }
                else
                {
                    DBG_ERR(3809, "scl ring only support same scl, have set scl %d, new set scl %d \n", pstDevRes->u32RingSclId, u8SclId);
                }
                CamOsPrintf(KERN_DEBUG "port%d bindmode %d, seq %x \n", u8PassPortId, pstSclPortRes->stBindSetting.u32BindMode,
                            pstOutputTask->pastOutputPortBufInfo[u8PassPortId]->u32SequenceNumber);
            }
        }
    }

    MI_VPE_CHN_UP_READ(3816, pstChnRes);

    return eTaskStatus;
}

static MI_S32 _MI_SclReal_BarrierInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_U32 u32ChannelId, void *pUsrData)
{
    MI_VPE_ChnRes_t *pstChnRes = NULL;
    MHalVpeWaitDoneType_e eDoneType = E_MHAL_VPE_WAITDONE_DMAANDMDWIN;
    MI_VPE_SclRes_t *pstSclRes = NULL;
    MI_VPE_SclRealPassRes_t *pstSclRealPassRes = NULL;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    MI_VPE_CHECK_CHNID(3830, u32ChannelId);
    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_FLOW, 3834, "flow \n");
    pstDevRes->u32PointLine = 3836;
    pstChnRes = &pstDevRes->astChnRes[u32ChannelId];
    pstSclRealPassRes = &pstChnRes->stSclRealPassRes;
    pstSclRealPassRes->stPassDebugInfo.stBarierFuncDbg.u64Cnt++;
    MI_VPE_GET_TIME_US(pstSclRealPassRes->stPassDebugInfo.stBarierFuncDbg.u64EnterTime);
    pstSclRes = &pstSclRealPassRes->stSclRes;
    CamOsAtomicIncReturn(&pstSclRealPassRes->stPassDebugInfo.stAtomTask);
    MI_VPE_CHN_DOWN_READ(3842, pstChnRes);
    if (pstSclRes->bUseMDWIN == TRUE || pstSclRes->bUseDMA == TRUE)
    {
        eDoneType = (pstSclRes->bUseMDWIN == TRUE && pstSclRes->bUseDMA == TRUE) ? E_MHAL_VPE_WAITDONE_DMAANDMDWIN :
                    pstSclRes->bUseDMA == TRUE ? E_MHAL_VPE_WAITDONE_DMAONLY :
                    pstSclRes->bUseMDWIN == TRUE ? E_MHAL_VPE_WAITDONE_MDWINONLY : E_MHAL_VPE_WAITDONE_ERR;
        MI_VPE_EXEC_FUNC(3850, MHalVpeSclSetWaitDone(pstSclRes->pSclCtx, pstMHALCMDQ, eDoneType));
    }
    else if (pstMHALCMDQ == NULL)
    {
        if (CamOsTcondTimedWait(&pstDevRes->stIspWaitDone, 2000) != CAM_OS_OK)
        {
            DBG_ERR(3858, "wait Isp Done timeout\n");
        }
    }
    pstDevRes->u32PointLine = 3864;
    MI_VPE_GET_TIME_US(pstSclRealPassRes->stPassDebugInfo.stBarierFuncDbg.u64DoneTime);
    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_FLOW, 3867, "flow \n");
    MI_VPE_DBG_PRINTK(pstSclRealPassRes->stPassDebugInfo.u32Dbglev & MI_VPE_PASS_DBG_FUNC_TIME, 3869,
                      "Barrier CostTime %llu, Enque->Barrier time %llu \n",
                      MI_VPE_TIME_DIFF(pstSclRealPassRes->stPassDebugInfo.stBarierFuncDbg.u64DoneTime,
                                       pstSclRealPassRes->stPassDebugInfo.stBarierFuncDbg.u64EnterTime),
                      MI_VPE_TIME_DIFF(pstSclRealPassRes->stPassDebugInfo.stBarierFuncDbg.u64EnterTime,
                                       pstSclRealPassRes->stPassDebugInfo.stEnqueFuncDbg.u64DoneTime));
    MI_VPE_CHN_UP_READ(3873, pstChnRes);

    return MI_SUCCESS;
}

static mi_sys_TaskStatus_e _MI_SclReal_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                            MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnRes = NULL;
    MI_VPE_PassDebugInfo_t *pstPassDebugInfo = NULL;
    MI_U32 u32IsrNum = 0;
    MI_BOOL bSclPortUsed = FALSE;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;
    mi_vpe_TaskDebugInfo_t *pstTaskInfo = NULL;

    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_FLOW, 3889, "flow \n");
    MI_SYS_BUG_ON(3891, !pstInputTask);
    MI_VPE_CHECK_CHNID(3892, pstInputTask->u32ChnId);
    pstDevRes->u32PointLine = 3893;
    pstChnRes = &pstDevRes->astChnRes[pstInputTask->u32ChnId];
    pstPassDebugInfo = &pstChnRes->stSclRealPassRes.stPassDebugInfo;
    pstPassDebugInfo->stCheckInCnt.u64Cnt++;
    MI_VPE_CHN_DOWN_READ(3900, pstChnRes);
    if (pstChnRes->bCreated == FALSE)
    {
        MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 3904, "chn %d, bcreat %d \n", pstInputTask->u32ChnId, pstChnRes->bCreated);
        eStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    if (pstMHALCMDQ)
    {
        MI_U16 u16ReadFence = _MI_VPE_ReadFence(pstMHALCMDQ);

        if (_MI_VPE_CheckFenceDone(u16ReadFence, pstInputTask->u16TaskFence) == TRUE)
        {
            eStatus = E_MI_SYS_TASK_DONE;
            goto EXIT;
        }
    }
    else
    {
        MI_SYS_BUG_ON(3920, !pstInputTask->pInputTaskDrvPrivData);
        pstTaskInfo = (mi_vpe_TaskDebugInfo_t *)pstInputTask->pInputTaskDrvPrivData;
        u32IsrNum = pstTaskInfo->u32TaskIsrCnt;
        bSclPortUsed = pstTaskInfo->bSclUsed;
        if (bSclPortUsed == TRUE)
        {
            MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_TASK, 3927, "u32IsrNum %d, main scl isrcnt %d \n", u32IsrNum,
                              pstDevRes->stSclRealIsr.u32FrameDoneCnt);
            if (pstDevRes->stSclRealIsr.u32FrameDoneCnt != u32IsrNum)
            {
                eStatus = E_MI_SYS_TASK_DONE;
            }
        }
        else
        {
            MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_TASK, 3939, "u32IsrNum %d, isp isrcnt %d \n", u32IsrNum,
                              pstDevRes->stIspIsr.u32FrameDoneCnt);
            if (pstDevRes->stIspIsr.u32FrameDoneCnt != u32IsrNum)
            {
                eStatus = E_MI_SYS_TASK_DONE;
            }
        }
        if (eStatus == E_MI_SYS_TASK_DONE)
        {
            CamOsMemCacheFree(&pstDevRes->stTaskInfoMemCach, pstInputTask->pInputTaskDrvPrivData);
            goto EXIT;
        }
    }

    if (u32MillsecAfterTaskEnqueued > 2000
        || (pstPassDebugInfo->u64LastTaskDoneTime != 0 && _mi_vpe_time_diff(pstPassDebugInfo->u64LastTaskDoneTime, jiffies) > 3 * SSTAR_CONFIG_HZ))
    {
        DBG_WRN(3959, "vpe SclReal mode NO frame done  more than 3 seconds!!!, drop task\n");
        eStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

EXIT:
    MI_VPE_CHN_UP_READ(3965, pstChnRes);

    return eStatus;
}

static mi_sys_TaskStatus_e _MI_SclReal_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                        void *pUsrData)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnRes = NULL;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_DONE;
    MI_VPE_PassDebugInfo_t *pstPassDebugInfo = NULL;

    MI_SYS_BUG_ON(3975, !pstInputTask);
    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_FLOW, 3977, "flow \n");
    pstChnRes = &pstDevRes->astChnRes[pstInputTask->u32ChnId];
    pstPassDebugInfo = &pstChnRes->stSclRealPassRes.stPassDebugInfo;
    MI_VPE_CHN_DOWN_READ(3981, pstChnRes);
    if (pstChnRes->bCreated == FALSE)
    {
        MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 3986, "chn %d, bcreat %d \n", pstInputTask->u32ChnId, pstChnRes->bCreated);
        eStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    if ((pstChnRes->stChnnAttr.eRunningMode & (E_MI_VPE_RUN_CAM_TOP_MODE | E_MI_VPE_RUN_DVR_MODE)) && pstPassDebugInfo->u16DumpTaskFileNum > 0)
    {
        _MI_VPE_WriteInTaskFile(pstInputTask, MI_VPE_SCL_REAL_PASSID);
    }
    pstDevRes->u32PointLine = 3998;

EXIT:
    MI_VPE_CHN_UP_READ(4002, pstChnRes);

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
                    DBG_WRN(4030, "Scl DROP Fence %d missed, maybe picture is bad \n", pstDevRes->stSclRealDropFence[i].u16DropFence);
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
                    DBG_WRN(4063, "ISP DROP Fence %d missed, maybe picture is bad \n", pstDevRes->stIspDropFence[i].u16DropFence);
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

    if (pstChnRes->u64ChnFrameCnt < pstChnRes->u32DropEndCnt)
    {
        bNeedDrop = TRUE;
    }

    return bNeedDrop;
}

static mi_sys_TaskStatus_e _MI_SclReal_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                             MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnRes = NULL;
    MI_U32 u32IsrNum = 0;
    MI_U8 u8SclId = 0;
    MI_BOOL bSclPortUsed = FALSE;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;
    mi_vpe_TaskDebugInfo_t *pstTaskInfo = NULL;
    MI_BOOL bNeedDrop = FALSE;
    MI_BOOL bPortLowLatencyDone = FALSE;
    MI_VPE_PassDebugInfo_t *pstPassDebugInfo = NULL;

    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_FLOW, 4100, "flow \n");
    MI_SYS_BUG_ON(4102, !pstOutputTask);
    MI_VPE_CHECK_CHNID(4103, pstOutputTask->u32ChnId);
    pstDevRes->u32PointLine = 4104;
    pstChnRes = &pstDevRes->astChnRes[pstOutputTask->u32ChnId];
    pstPassDebugInfo = &pstChnRes->stSclRealPassRes.stPassDebugInfo;
    pstPassDebugInfo->stCheckOutCnt.u64Cnt++;
    MI_VPE_CHN_DOWN_READ(4110, pstChnRes);
    if (pstChnRes->bCreated == FALSE)
    {
        MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 4114, "chn %d, bcreated %d \n", pstOutputTask->u32ChnId,
                          pstChnRes->bCreated);
        eStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    for (u8SclId = 0; u8SclId < MI_VPE_MAX_SCL_NUM; u8SclId++)
    {
        if (pstDevRes->eSCLRealIrqStatus & (E_MHAL_SCL_IRQ_MATCHLINE_0 << u8SclId))
        {
            MHalVpeSclOutputBufferConfig_t stSclOutBuffConfig;
            MI_U8 u8PassPortId = pstChnRes->stMhalSclPortInfo[u8SclId].u8PassPortId;

            memset(&stSclOutBuffConfig, 0, sizeof(MHalVpeSclOutputBufferConfig_t));
            if (pstChnRes->stMhalSclPortInfo[u8SclId].u8PassId != MI_VPE_SCL_REAL_PASSID)
            {
                continue;
            }
            MHalVpeSclGetActiveBuf(&stSclOutBuffConfig);
            if (pstOutputTask->pastOutputPortBufInfo[u8PassPortId]->stFrameData.phyAddr[0] == stSclOutBuffConfig.stCfg[u8SclId].stBufferInfo.u64PhyAddr[0])
            {
                pstOutputTask->bOutputPortBufPartialDone[u8PassPortId] = TRUE;
                pstOutputTask->pastOutputPortBufInfo[u8PassPortId]->u64Pts = pstDevRes->u64SclLowLatencyDoneTime;
                bPortLowLatencyDone = TRUE;
            }
        }
    }
    if (bPortLowLatencyDone == TRUE)
    {
        eStatus = E_MI_SYS_TASK_PARTIAL_DONE;
        goto EXIT;
    }

    bNeedDrop = _MI_SclReal_NeedDropTask(pstMHALCMDQ, pstOutputTask);
    if (pstMHALCMDQ)
    {
        MI_U16 u16ReadFence = _MI_VPE_ReadFence(pstMHALCMDQ);

        if (_MI_VPE_CheckFenceDone(u16ReadFence, pstOutputTask->u16TaskFence) == TRUE)
        {
            if (bNeedDrop == TRUE)
            {
                DBG_KMSG(4156, "isp irq status %d,scl irq status %d,Vsync(Cur/End)(%d, %d) drop framefence %d \n", pstDevRes->eIspIrqStatus,
                         pstDevRes->eSCLRealIrqStatus, pstChnRes->u64ChnFrameCnt, pstChnRes->u32DropEndCnt, pstOutputTask->u16TaskFence);
                eStatus = E_MI_SYS_TASK_DROP;
            }
            else
            {
                eStatus = E_MI_SYS_TASK_DONE;
            }
        }
        else
        {
            eStatus = E_MI_SYS_TASK_RUNING;
        }
        MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_TASK, 4168,
                          "readfence %d, taskfence %d, isp irqcnt %d, mainscl irqcnt %d \n", u16ReadFence, pstOutputTask->u16TaskFence,
                          pstDevRes->stIspIsr.u32FrameDoneCnt, pstDevRes->stSclRealIsr.u32FrameDoneCnt);
    }
    else
    {
        for (u8SclId = 0; u8SclId < MI_VPE_MAX_SCL_NUM; u8SclId++)
        {
            MI_U8 u8PassPortId = pstChnRes->stMhalSclPortInfo[u8SclId].u8PassPortId;

            if (pstChnRes->stMhalSclPortInfo[u8SclId].u8PassId != MI_VPE_SCL_REAL_PASSID)
            {
                continue;
            }
            if (pstOutputTask->pastOutputPortBufInfo[u8PassPortId])
            {
                bSclPortUsed = TRUE;
                break;
            }
        }
        pstTaskInfo = (mi_vpe_TaskDebugInfo_t *)pstOutputTask->pOutputTaskDrvPrivData;
        u32IsrNum = pstTaskInfo->u32TaskIsrCnt;
        MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_TASK, 4189, "ISR num %d, main scl isrcnt %d, isp isrcnt %d \n", u32IsrNum,
                          pstDevRes->stSclRealIsr.u32FrameDoneCnt, pstDevRes->stIspIsr.u32FrameDoneCnt);
        if (bSclPortUsed == TRUE)
        {
            if (pstDevRes->stSclRealIsr.u32FrameDoneCnt != u32IsrNum)
            {
                eStatus = E_MI_SYS_TASK_DONE;
            }
        }
        else
        {
            if (pstDevRes->stIspIsr.u32FrameDoneCnt != u32IsrNum)
            {
                eStatus = E_MI_SYS_TASK_DONE;
            }
        }
        if (bNeedDrop == TRUE)
        {
            DBG_KMSG(4220, "isp irq status %d,scl irq status %d,Vsync(Cur/End)(%d, %d) drop framefence %d \n", pstDevRes->eIspIrqStatus,
                     pstDevRes->eSCLRealIrqStatus, pstChnRes->u64ChnFrameCnt, pstChnRes->u32DropEndCnt, pstOutputTask->u16TaskFence);
            eStatus = E_MI_SYS_TASK_DROP;
        }
        if (eStatus == E_MI_SYS_TASK_DONE)
        {
            CamOsMemCacheFree(&pstDevRes->stTaskInfoMemCach, pstOutputTask->pOutputTaskDrvPrivData);
        }
    }

    if (eStatus == E_MI_SYS_TASK_DONE)
    {
        MI_U8 u8SensorBindId = 0;

        pstPassDebugInfo->u64LastTaskDoneTime = jiffies;
        u8SensorBindId = pstChnRes->stChnnAttr.u32SensorBindMask & E_MI_VPE_SENSOR0 ? 0 :
                         pstChnRes->stChnnAttr.u32SensorBindMask & E_MI_VPE_SENSOR1 ? 1 :
                         pstChnRes->stChnnAttr.u32SensorBindMask & E_MI_VPE_SENSOR2 ? 2 : 3;
        for (u8SclId = 0; u8SclId < MI_VPE_MAX_SCL_NUM; u8SclId++)
        {
            MI_VPE_SclPortRes_t *pstSclPortRes = NULL;

            if (pstChnRes->stMhalSclPortInfo[u8SclId].u8PassId != MI_VPE_SCL_REAL_PASSID)
            {
                continue;
            }
            _MI_VPE_GetSclResForMhalPort(pstOutputTask->u32ChnId, u8SclId, &pstSclPortRes);
            if (pstSclPortRes->eZoomStatus == E_MI_VPE_ZOOM_STATUS_NEEDCHANGE_SNR && pstSclPortRes->u16ZoomChangeSnrTaskFence <= pstOutputTask->u16TaskFence
                && pstSclPortRes->pVirZoomTable)
            {
                MI_U8 u8SensorId = pstSclPortRes->pVirZoomTable[pstSclPortRes->u32NextZoomIndex].u8ZoomSensorId;
                MI_U32 u32CurSnrId = 0;

                MHal_SNR_GetSwitchSensorId(u8SensorBindId, &u32CurSnrId);
                if (u32CurSnrId != u8SensorId)
                {
                    MHal_VIF_InputMask(pstChnRes->stSclRealPassRes.u32VifChn, TRUE);
                    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_ZOOM, 4263, "sensor bind %d u8SensorId %d, sensormask %d\n",
                                      u8SensorBindId, u8SensorId, pstChnRes->stChnnAttr.u32SensorBindMask);
                    MHal_SNR_SwitchSensor(u8SensorBindId, u8SensorId);
                    MHal_VIF_InputMask(pstChnRes->stSclRealPassRes.u32VifChn, FALSE);
                }
                pstSclPortRes->eZoomStatus = E_MI_VPE_ZOOM_STATUS_START;
                pstChnRes->eStatus = E_MI_VPE_CHANNEL_STATUS_START;
            }
        }
        if (pstPassDebugInfo->u16DumpTaskFileNum > 0)
        {
            _MI_VPE_WriteOutTaskFile(pstOutputTask, MI_VPE_SCL_REAL_PASSID);
        }
    }

    if (eStatus == E_MI_SYS_TASK_RUNING)
    {
        if (u32MillsecAfterTaskEnqueued > 3000)
        {
            pstPassDebugInfo->u64LastTaskDoneTime = jiffies;
            DBG_WRN(4283, "vpe SclReal mode NO frame done  more than 3 seconds!!!, drop task\n");
            pstMHALCMDQ->MHAL_CMDQ_CmdqResetEngine(pstMHALCMDQ);
            MHalVpeSclReset(pstChnRes->stSclRealPassRes.stSclRes.pSclCtx);
            eStatus = E_MI_SYS_TASK_DROP;
        }
    }

EXIT:
    if (eStatus == E_MI_SYS_TASK_DROP)
    {
        pstPassDebugInfo->u64DropTaskCnt++;
        MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 4295, "Drop task cnt %llu \n", pstPassDebugInfo->u64DropTaskCnt);
    }
    if (eStatus != E_MI_SYS_TASK_RUNING)
    {
        pstChnRes->u64ChnFrameCnt++;
    }
    MI_VPE_CHN_UP_READ(4300, pstChnRes);

    return eStatus;
}

static mi_sys_TaskStatus_e _MI_SclReal_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                         void *pUsrData)
{
    MI_VPE_ChnRes_t *pstChnRes = NULL;
    MI_VPE_SclRealPassRes_t *pstSclRealPassRes = NULL;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_U8 u8PortId = 0;
    MHalVpeIspCap_t stIspCapInfo = {0};
    MI_U32 u32IspAfInfoSize = 0;
    MI_BOOL bHavePrintf = FALSE;
    mi_sys_TaskStatus_e eTaskStatus = E_MI_SYS_TASK_DONE;
    MI_VPE_PassDebugInfo_t *pstPassDebugInfo = NULL;

    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_FLOW, 4317, "flow \n");
    MI_SYS_BUG_ON(4320, !pstOutputTask);
    MI_VPE_CHECK_CHNID(4321, pstOutputTask->u32ChnId);
    pstDevRes->u32PointLine = 4322;
    pstChnRes = &pstDevRes->astChnRes[pstOutputTask->u32ChnId];
    pstSclRealPassRes = &pstChnRes->stSclRealPassRes;
    pstPassDebugInfo = &pstSclRealPassRes->stPassDebugInfo;
    MI_VPE_CHN_DOWN_READ(4328, pstChnRes);
    if (pstChnRes->bCreated == FALSE)
    {
        MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 4331, "chn %d, bcreated %d \n", pstOutputTask->u32ChnId,
                          pstChnRes->bCreated);
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }
    if (CamOsAtomicRead(&pstPassDebugInfo->stAtomTask) == 0)
    {
        DBG_ERR(4338, "%s atom==0, no enque, drop task\n", __func__);
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    if (pstChnRes->stChnnAttr.eRunningMode & (E_MI_VPE_RUN_REALTIME_BOTTOM_MODE | E_MI_VPE_RUN_CAM_BOTTOM_MODE | E_MI_VPE_RUN_DVR_MODE))
    {
        MI_RGN_ChnPort_t stRgnChnPort;
        MI_U32 u8SclId = 0;

        for (u8SclId = 0; u8SclId < MI_VPE_MAX_SCL_NUM; u8SclId++)
        {
            MI_U8 u8PassPortId = pstChnRes->stMhalSclPortInfo[u8SclId].u8PassPortId;

            if (pstChnRes->stMhalSclPortInfo[u8SclId].u8PassId == MI_VPE_SCL_REAL_PASSID && pstOutputTask->pastOutputPortBufInfo[u8PassPortId])
            {
                stRgnChnPort.eModId = E_MI_RGN_MODID_VPE;
                stRgnChnPort.s32ChnId = pstOutputTask->u32ChnId;
                stRgnChnPort.s32DevId = 0;
                stRgnChnPort.s32OutputPortId = pstChnRes->stMhalSclPortInfo[u8SclId].u8ModulePortId;
                if (mi_rgn_NotifyFrameDone(&stRgnChnPort) != MI_SUCCESS)
                {
                    DBG_ERR(4362, " mi_rgn_NotifyFenceDone failed.\n");
                }
            }
        }
    }

    pstPassDebugInfo->stDequeFuncDbg.u64Cnt++;
    MI_VPE_GET_TIME_US(pstPassDebugInfo->stDequeFuncDbg.u64EnterTime);
    MHalVpeIspGetCaps(pstChnRes->pIspCtx[0], &stIspCapInfo);
    u32IspAfInfoSize = stIspCapInfo.u32MetadataBufferSize + sizeof(MHalMetadataBufferInfo_t) - 1;
    if (pstChnRes->u32IspAFInfoSize != u32IspAfInfoSize)
    {
        if (pstChnRes->pstIspAfInfo)
        {
            CamOsMemRelease(pstChnRes->pstIspAfInfo);
        }
        pstChnRes->u32IspAFInfoSize = u32IspAfInfoSize;
        pstChnRes->pstIspAfInfo = CamOsMemAlloc(u32IspAfInfoSize);
        DBG_INFO(4384, "AF info size %d, meta size %d \n", stIspCapInfo.u32MetadataBufferSize, u32IspAfInfoSize);
    }
    _MI_VPE_DebugGetBufCnt(pstOutputTask, MI_VPE_SCL_REAL_PASSID);

    if ((pstChnRes->stChnnAttr.eRunningMode & (E_MI_VPE_RUN_REALTIME_TOP_MODE | E_MI_VPE_RUN_CAM_TOP_MODE))
        && pstSclRealPassRes->stRealSrcWin.ePixelFormat >= E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE
        && pstSclRealPassRes->stRealSrcWin.ePixelFormat < E_MI_SYS_PIXEL_FRAME_RGB_BAYER_NUM)
    {
        MI_BOOL bRet = MHalVpeIspAssignMetadataBuffer(pstChnRes->pIspCtx[0], pstChnRes->pstIspAfInfo);

        if (bRet == TRUE)
        {
            _MI_VPE_CalcAfInfo(pstChnRes, pstChnRes->pstIspAfInfo);
        }
    }
    else
    {
        pstChnRes->u32Gardient = 0;
        pstChnRes->u32LastGardient = 0;
    }

    CamOsAtomicDecReturn(&pstPassDebugInfo->stAtomTask);
    if (CamOsAtomicRead(&pstPassDebugInfo->stAtomTask) == 0)
    {
        pstPassDebugInfo->u32Atom0Cnt++;
    }

    for (u8PortId = 0; u8PortId < MI_VPE_MAX_PASS_PORT_NUM; u8PortId++)
    {
        if (pstOutputTask->pastOutputPortBufInfo[u8PortId])
        {
            MI_U8 u8SclId = pstChnRes->stPortRes[u8PortId].u8MhalSclId;

            if (u8SclId < MI_VPE_MAX_SCL_NUM)
            {
                _MI_VPE_GetSclQpHistogram(pstChnRes, u8SclId, &pstSclRealPassRes->stSclRes);
            }
            pstChnRes->u32LastQpHistogram[3] = pstChnRes->u32QpHistogram[3];
            pstChnRes->u32LastQpHistogram[4] = pstChnRes->u32QpHistogram[4];
            pstChnRes->u32QpHistogram[3] = 256 * 1024;
            pstChnRes->u32QpHistogram[4] = 256 * 1024;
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
            DBG_INFO(4439, "portid %d, GlobalGradient %d \n", u8PortId,
                     pstOutputTask->pastOutputPortBufInfo[u8PortId]->stFrameData.stFrameIspInfo.uIspInfo.u32GlobalGradient);
            if (pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64Pts == (MI_U64)-1)
            {
                if (pstSclRealPassRes->stSclRes.bUsed == TRUE)
                {
                    pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64Pts = pstDevRes->u64SclDonePts;
                }
                else
                {
                    pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64Pts = pstDevRes->u64IspDonePts;
                }
            }
            if (bHavePrintf == FALSE)
            {
                MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_PTS, 4451, "ChnID %d,sclreal pass PTS = %llu\n", pstChnRes->VpeCh,
                                  pstOutputTask->pastOutputPortBufInfo[u8PortId]->u64Pts);
                bHavePrintf = TRUE;
            }
            MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_BUFFER, 4455,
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
    MI_VPE_DBG_PRINTK(pstPassDebugInfo->u32Dbglev & MI_VPE_PASS_DBG_FUNC_TIME, 4479, "deque output CostTime %llu, Barrier->Deque time %llu \n",
                      MI_VPE_TIME_DIFF(pstPassDebugInfo->stDequeFuncDbg.u64DoneTime, pstPassDebugInfo->stDequeFuncDbg.u64EnterTime),
                      MI_VPE_TIME_DIFF(pstPassDebugInfo->stDequeFuncDbg.u64EnterTime, pstPassDebugInfo->stBarierFuncDbg.u64DoneTime));
    MI_VPE_CHN_UP_READ(4483, pstChnRes);

    return eTaskStatus;
}

static MI_S32 _MI_SclReal_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                                       mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps,
                                                       void *pUsrData)
{
    MI_SYS_BUG_ON(4491, pstPortBindCaps == NULL);

    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;

    if (pstChnCurInputPort->u32DevId == 0 && pstChnCurInputPort->u32ChnId == 0 && pstChnCurInputPort->u32PortId == 0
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
    MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[pstChnCurOutputPort->u32ChnId];
    MI_U32 i = 0;

    MI_SYS_BUG_ON(4511, pstPortBindCaps == NULL);

    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    if (pstChnPeerInputPort->eModId == E_MI_MODULE_ID_VENC)
    {
        pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_REALTIME | E_MI_SYS_BIND_TYPE_FRAME_BASE | E_MI_SYS_BIND_TYPE_HW_AUTOSYNC
                                                   | E_MI_SYS_BIND_TYPE_HW_RING;
    }

    if (pstChnRes->u32VirtualPortNum && pstChnCurOutputPort->u32PortId == pstChnRes->u32VirPort[0]
        && pstChnPeerInputPort->eModId == E_MI_MODULE_ID_DIVP && pstChnPeerInputPort->u32PortId == 0)
    {
        pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_REALTIME;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SclReal_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                          mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    DBG_KMSG(4544, "chn %d, port %d input bind type %d \n", pstChnCurInputPort->u32ChnId, pstChnCurInputPort->u32PortId, pstBindSetting->u32BindMode);

    if (pstChnCurInputPort->u32ChnId < MI_VPE_MAX_CHN_NUM)
    {
        MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[pstChnCurInputPort->u32ChnId];

        if (pstChnRes->stChnnAttr.eRunningMode & (E_MI_VPE_RUN_REALTIME_TOP_MODE | E_MI_VPE_RUN_CAM_TOP_MODE))
        {
            if (pstChnPeerOutputPort->eModId != E_MI_MODULE_ID_VIF)
            {
                DBG_ERR(4553, "VPE chn %d, runmode %d, only bind from vif \n", pstChnCurInputPort->u32ChnId, pstChnRes->stChnnAttr.eRunningMode);
                return MI_ERR_VPE_ILLEGAL_PARAM;
            }
            pstChnRes->stSclRealPassRes.u32VifChn = pstChnPeerOutputPort->u32ChnId;
        }
    }
    else
    {
        DBG_ERR(4562, "VPE chn %d, not support \n", pstChnCurInputPort->u32ChnId);
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_SclReal_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                            mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    DBG_KMSG(4569, "chn %d, port %d unbind \n", pstChnCurInputPort->u32ChnId, pstChnCurInputPort->u32PortId);

    return MI_SUCCESS;
}

static MI_S32 _MI_SclReal_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                           mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnRes = &pstDevRes->astChnRes[pstChnCurOutputPort->u32ChnId];
    MI_VPE_SclPortRes_t *pstSclPortRes = NULL;
    MI_U8 u8SclId = pstChnRes->stPortRes[pstChnCurOutputPort->u32PortId].u8MhalSclId;

    DBG_KMSG(4580, "chn %d, port %d  output bind type %d \n", pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PortId, pstBindSetting->u32BindMode);

    if (u8SclId > MI_VPE_MAX_SCL_NUM)
    {
        return MI_SUCCESS;
    }

    _MI_VPE_GetSclResForMiPort(pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PortId, &pstSclPortRes);
    if (pstDevRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6 && pstChnCurOutputPort->u32PortId == 0)
    {
        pstSclPortRes->stPortMode.u16Width = pstSclPortRes->stPortMode.u16Width / 16 * 16;
        pstSclPortRes->stShowPosition.u16Width = pstSclPortRes->stPortMode.u16Width;
        pstSclPortRes->stPortCrop.u16Width = pstSclPortRes->stPortMode.u16Width;
        pstSclPortRes->stPortCrop.u16Height = pstSclPortRes->stPortMode.u16Height;
    }

    if (pstBindSetting->u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        if (pstChnPeerInputPort->eModId != E_MI_MODULE_ID_VENC && pstChnPeerInputPort->eModId != E_MI_MODULE_ID_DIVP)
        {
            DBG_ERR(4602, "port %d, peer module %d, only  realtime connect to venc/divp \n", pstChnCurOutputPort->u32PortId, pstChnPeerInputPort->eModId);
        }
        if (pstChnPeerInputPort->eModId == E_MI_MODULE_ID_VENC)
        {
            pstDevRes->bNeedSram = TRUE;
            pstDevRes->u32UseSramChnNum++;
        }
    }

    if ((pstBindSetting->u32BindMode == E_MI_SYS_BIND_TYPE_HW_RING || pstBindSetting->u32BindMode == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
        && pstChnPeerInputPort->eModId == E_MI_MODULE_ID_VENC)
    {
        pstSclPortRes->ePortBackEndType = pstChnPeerInputPort->u32DevId == 1 ? E_MI_VPE_PORT_VENC_JPEG : E_MI_VPE_PORT_VENC_ES;
    }
    memcpy(&pstSclPortRes->stBindModeInfo, pstChnPeerInputPort, sizeof(mi_sys_BindChnPort_t));
    memcpy(&pstSclPortRes->stBindSetting, pstBindSetting, sizeof(mi_sys_BindSetting_t));

    return MI_SUCCESS;
}

static MI_S32 _MI_SclReal_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                             mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    MI_VPE_SclPortRes_t *pstSclPortRes = NULL;
    MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[pstChnCurOutputPort->u32ChnId];
    MI_U8 u8SclId = pstChnRes->stPortRes[pstChnCurOutputPort->u32PortId].u8MhalSclId;
    MI_VPE_SclRealPassRes_t *pstSclRealPassRes = &pstChnRes->stSclRealPassRes;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    DBG_KMSG(4643, "chn %d, port %d unbind \n", pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PortId);
    pstSclRealPassRes->stPassDebugInfo.u64LastTaskDoneTime = 0;

    if (u8SclId > MI_VPE_MAX_SCL_NUM)
    {
        return MI_SUCCESS;
    }

    _MI_VPE_GetSclResForMiPort(pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PortId, &pstSclPortRes);
    pstSclPortRes->ePortBackEndType = 0;
    if (pstSclPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME && pstChnPeerInputPort->eModId == E_MI_MODULE_ID_VENC)
    {
        if (pstDevRes->u32UseSramChnNum)
        {
            pstDevRes->u32UseSramChnNum--;
        }
        if (pstDevRes->u32UseSramChnNum == 0)
        {
            pstDevRes->bNeedSram = FALSE;
        }
    }
    memset(&pstSclPortRes->stBindSetting, 0, sizeof(mi_sys_BindSetting_t));

    return MI_SUCCESS;
}

MI_U32 _MI_SclReal_OnGetPassInputPortNum(void)
{
    return 1;
}

MI_U32 _MI_SclReal_GetPassOutputPortNum(void)
{
    return MI_VPE_MAX_PASS_PORT_NUM;
}

MI_U32 _MI_SclReal_OnGetPassInnerBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32ChnId, MI_U32 u32PeerOutputPassId, void *pUsrData)
{
    return 0;
}

MI_U32 _MI_SclReal_OnGetPassInnerBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32ChnId, MI_U32 u32PeerInputPassId, void *pUsrData)
{
    return MI_VPE_SCLREALPASS_ISPPORTID;
}

MI_BOOL _MI_VPE_RejectCmdq(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32PassId, MI_U32 *pu32CmdqSize, void *pUsrData)
{
    MI_BOOL bRejectCmdq = TRUE;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    if (pstDevRes->stDevDbgAttr.bPassUseCmdq[u32PassId] == TRUE)
    {
        bRejectCmdq = FALSE;
        if (u32PassId == MI_VPE_SCL_REAL_PASSID)
        {
            if (pstDevRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6E)
            {
                *pu32CmdqSize = 0x10000;
            }
            else
            {
                *pu32CmdqSize = 0xc000;
            }
        }
        else if (u32PassId == MI_VPE_LDC_PASSID)
        {
            *pu32CmdqSize = LDCCMDQSIZE;
        }
        else
        {
            *pu32CmdqSize = 0xf000;
        }
    }

    return bRejectCmdq;
}

static mi_sys_TaskPrepareRes_e _MI_VpeLdc_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                                mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    MI_VPE_ChnRes_t *pstvpeChnRest = NULL;
    MI_VPE_LdcPassRes_t *pstVpeLdcPassRest = NULL;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    mi_sys_TaskPrepareRes_e ePrePareStatus = E_MI_SYS_TASK_PREPARE_SUCCESS;

    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_FLOW, 4728, "flow \n");
    MI_SYS_BUG_ON(4730, !pstBufConfig);
    MI_SYS_BUG_ON(4731, !pstInputTask);
    MI_VPE_CHECK_CHNID(4732, pstInputTask->u32ChnId);
    pstvpeChnRest = &pstDevRes->astChnRes[pstInputTask->u32ChnId];
    pstVpeLdcPassRest = &pstvpeChnRest->stLdcPassRes;
    pstVpeLdcPassRest->stPassDebugInfo.stPrePareFuncDbg.u64Cnt++;
    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_FLOW, 4737, "flow \n");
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

    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_FLOW, 4768, "flow \n");
    MI_SYS_BUG_ON(4771, !pstInputTask);
    MI_VPE_CHECK_CHNID(4772, pstInputTask->u32ChnId);
    pstvpeChnRest = &pstDevRes->astChnRes[pstInputTask->u32ChnId];
    pstVpeLdcPassRest = &pstvpeChnRest->stLdcPassRes;
    pstVpeLdcPassRest->pstCmdQInf = pstMHALCMDQ;
    pstVpeLdcPassRest->stPassDebugInfo.stEnqueFuncDbg.u64Cnt++;
    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_FLOW, 4779, "flow \n");
    MI_VPE_GET_TIME_US(pstVpeLdcPassRest->stPassDebugInfo.stEnqueFuncDbg.u64EnterTime);
    CamOsAtomicIncReturn(&pstVpeLdcPassRest->stPassDebugInfo.stAtomTask);
    CamOsAtomicIncReturn(&pstVpeLdcPassRest->stPortDebugInfo.stAtomTask);
    if (pstVpeLdcPassRest->stPassDebugInfo.bClearInputBuffer && pstOutputTask && pstOutputTask->pastOutputPortBufInfo[0])
    {
        void *pBuffer = NULL;

        pBuffer = mi_sys_Vmap(pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.phyAddr[0],
                              pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.u32BufSize, FALSE);
        memset(pBuffer, 0, pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.u32BufSize);
        mi_sys_UnVmap(pBuffer);
    }

    eTaskStatus = mi_ldc_EnqueueInputTask(pstMHALCMDQ, pstInputTask, pstOutputTask, pUsrData);
    if (eTaskStatus == E_MI_SYS_TASK_DROP)
    {
        MI_VPE_DBG_PRINTK(pstVpeLdcPassRest->stPassDebugInfo.u32Dbglev & MI_VPE_PASS_DBG_LOOP, 4795, "output task %p \n", pstOutputTask);
        pstVpeLdcPassRest->stPassDebugInfo.u32EnqueOutTaskNullCnt++;
        CamOsAtomicDecReturn(&pstVpeLdcPassRest->stPassDebugInfo.stAtomTask);
        CamOsAtomicDecReturn(&pstVpeLdcPassRest->stPortDebugInfo.stAtomTask);
        return eTaskStatus;
    }
    _MI_VPE_ProtectOutBuffer(pstOutputTask->pastOutputPortBufInfo[0], &pstVpeLdcPassRest->stPortDebugInfo, TRUE);
    if (pstOutputTask->pastOutputPortBufInfo[0])
    {
        MI_VPE_DBG_PRINTK(pstVpeLdcPassRest->stPassDebugInfo.u32Dbglev & MI_VPE_PASS_DBG_BUFFER, 4805,
                          "Ldc outbuffer  addr[0x%llx, 0x%llx, 0x%llx] \n", pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.phyAddr[0],
                          pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.phyAddr[1],
                          pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.phyAddr[2]);
    }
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

    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_FLOW, 4824, "flow \n");
    MI_VPE_CHECK_CHNID(4826, u32ChannelId);
    pstvpeChnRest = &pstDevRes->astChnRes[u32ChannelId];
    pstVpeLdcPassRest = &pstvpeChnRest->stLdcPassRes;
    pstVpeLdcPassRest->stPassDebugInfo.stBarierFuncDbg.u64Cnt++;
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

    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_FLOW, 4848, "flow \n");
    MI_SYS_BUG_ON(4850, !pstInputTask);
    MI_VPE_CHECK_CHNID(4851, pstInputTask->u32ChnId);
    pstvpeChnRest = &pstDevRes->astChnRes[pstInputTask->u32ChnId];
    pstvpeChnRest->stLdcPassRes.stPassDebugInfo.stCheckInCnt.u64Cnt++;

    return mi_ldc_CheckInputTaskStatus(pstMHALCMDQ, pstInputTask, u32MillsecAfterTaskEnqueued, pUsrData);
}

static mi_sys_TaskStatus_e _MI_VpeLdc_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                       void *pUsrData)
{
    MI_VPE_ChnRes_t *pstvpeChnRest = NULL;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    MI_SYS_BUG_ON(4863, !pstInputTask);
    MI_VPE_CHECK_CHNID(4864, pstInputTask->u32ChnId);
    pstvpeChnRest = &pstDevRes->astChnRes[pstInputTask->u32ChnId];
    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_FLOW, 4866, "flow \n");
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

    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_FLOW, 4883, "flow \n");
    MI_SYS_BUG_ON(4885, !pstOutputTask);
    MI_VPE_CHECK_CHNID(4886, pstOutputTask->u32ChnId);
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
        DBG_WRN(4901, "vpe ldc pass NO frame done  more than 3 seconds!!!, drop task\n");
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

    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_FLOW, 4915, "flow \n");
    MI_SYS_BUG_ON(4917, !pstOutputTask);
    MI_VPE_CHECK_CHNID(4918, pstOutputTask->u32ChnId);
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

    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_FLOW, 4976, "flow \n");
    pstChnRes = &pstDevRes->astChnRes[u32ChannelId];
    if (pstChnRes->stLdcPassRes.bLdcCreat == FALSE && pstChnRes->stLdcPassRes.eLdcSkipMode == E_MI_SYS_PASS_SKIP_NONE)
    {
        DBG_ERR(4981, "chn %d, bldcCreat %d, skipmode %d \n", u32ChannelId, pstChnRes->stLdcPassRes.bLdcCreat, pstChnRes->stLdcPassRes.eLdcSkipMode);
    }

    return pstChnRes->stLdcPassRes.eLdcSkipMode;
}

MI_S32 _MI_VpeLdc_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                               mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_FLOW, 4991, "flow \n");
    MI_SYS_BUG_ON(4993, pstPortBindCaps == NULL);
    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;

    return MI_SUCCESS;
}

MI_S32 _MI_VpeLdc_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                                mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_FLOW, 5003, "flow \n");
    MI_SYS_BUG_ON(5005, pstPortBindCaps == NULL);
    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;

    return MI_SUCCESS;
}

MI_S32 _MI_VpeLdc_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                  mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    DBG_KMSG(5014, "chn %d, port %d input bind type %d \n", pstChnCurInputPort->u32ChnId, pstChnCurInputPort->u32PortId, pstBindSetting->u32BindMode);

    return MI_SUCCESS;
}

MI_S32 _MI_VpeLdc_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                    mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    DBG_KMSG(5021, "chn %d, port %d unbind \n", pstChnCurInputPort->u32ChnId, pstChnCurInputPort->u32PortId);

    return MI_SUCCESS;
}

MI_S32 _MI_VpeLdc_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                   mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    DBG_KMSG(5028, "chn %d, port %d  output bind type %d \n", pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PortId, pstBindSetting->u32BindMode);

    return MI_SUCCESS;
}

MI_S32 _MI_VpeLdc_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                     mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[pstChnCurOutputPort->u32ChnId];
    MI_VPE_PassDebugInfo_t *pstLdcPassDbgInfo = &pstChnRes->stLdcPassRes.stPassDebugInfo;

    DBG_KMSG(5037, "chn %d, port %d unbind \n", pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PortId);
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

static mi_sys_TaskPrepareRes_e _MI_SclRes_OnPreProcessInputTask(MI_U8 u8PassId, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ,
                                                                mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig,
                                                                void *pUsrData)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnRes = NULL;
    MI_VPE_SclPassRes_t *pstPassRes = NULL;
    MI_VPE_SclRes_t *pstSclRes = NULL;
    MI_VPE_SclPortRes_t *pstSclPortRes = NULL;
    MI_VPE_IsrAttr_t *pstSclIsrRes = NULL;
    MI_VPE_PassDebugInfo_t *pstPassDbgInfo = NULL;
    mi_sys_TaskPrepareRes_e ePrePareStatus = E_MI_SYS_TASK_PREPARE_SUCCESS;
    MI_SYS_BufInfo_t *pstBuffInfo = NULL;
    MI_U32 u8SclId = 0;
    MI_U32 u32AtomTask = 0;
    MI_BOOL bNeedBuf = FALSE;

    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_FLOW, 5082, "flow \n");
    MI_SYS_BUG_ON(5084, !pstBufConfig);
    MI_SYS_BUG_ON(5085, !pstInputTask);
    MI_VPE_CHECK_CHNID(5086, pstInputTask->u32ChnId);
    pstChnRes = &pstDevRes->astChnRes[pstInputTask->u32ChnId];
    pstBuffInfo = pstInputTask->pastInputPortBufInfo[0];
    if (u8PassId == MI_VPE_SCL_FRAME_PASSID)
    {
        pstPassRes = &pstChnRes->stSclFramePassRes;
        pstBuffInfo = pstInputTask->pastInputPortBufInfo[0] ? pstInputTask->pastInputPortBufInfo[0] : pstInputTask->pastInputPortBufInfo[1];
        pstSclIsrRes = &pstDevRes->stSclRdmaIsr;
    }
    else
    {
        pstPassRes = &pstChnRes->stSclYuvRealRes;
        pstSclIsrRes = &pstDevRes->stSclYuvRealIsr;
    }
    pstSclRes = &pstPassRes->stSclRes;
    pstPassDbgInfo = &pstPassRes->stPassDebugInfo;
    pstPassDbgInfo->stPrePareFuncDbg.u64Cnt++;
    MI_VPE_GET_TIME_US(pstPassDbgInfo->stPrePareFuncDbg.u64EnterTime);
    MI_VPE_CHN_DOWN_READ(5112, pstChnRes);

    if (pstBuffInfo == NULL || pstChnRes->eStatus != E_MI_VPE_CHANNEL_STATUS_START)
    {
        MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 5118, "input buffer info %p chn status %d \n", pstBuffInfo,
                          pstChnRes->eStatus);
        ePrePareStatus = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }

    if (pstPassDbgInfo->bClearBindQ == TRUE)
    {
        MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 5125, "bClearBindQ %d Drop input\n", pstPassDbgInfo->bClearBindQ);
        ePrePareStatus = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }

    u32AtomTask = CamOsAtomicRead(&pstPassDbgInfo->stAtomTask);
    if (u32AtomTask > pstDevRes->u8InitAtomValue[u8PassId])
    {
        MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 5137, "u32AtomTask = %d, and rewind\n", u32AtomTask);
        ePrePareStatus = E_MI_SYS_TASK_PREPARE_BUSY;
        goto EXIT;
    }

    _MI_VPE_ParseOutPutPortSideBandMsg(pstInputTask->u32ChnId, u8PassId);
    for (u8SclId = 0; u8SclId < MI_VPE_MAX_SCL_NUM; u8SclId++)
    {
        _MI_VPE_GetSclResForMhalPort(pstInputTask->u32ChnId, u8SclId, &pstSclPortRes);
        if (pstChnRes->stMhalSclPortInfo[u8SclId].u8PassId == u8PassId)
        {
            memcpy(&pstSclPortRes->stMutexPortMode, &pstSclPortRes->stPortMode, sizeof(MI_VPE_PortMode_t));
            if (pstSclPortRes->bSetPortCrop == TRUE)
            {
                memcpy(&pstSclPortRes->stMutexPortCrop, &pstSclPortRes->stPortCrop, sizeof(MI_SYS_WindowRect_t));
            }
            memcpy(&pstSclPortRes->stMutexShowPosition, &pstSclPortRes->stShowPosition, sizeof(MI_SYS_WindowRect_t));

            if (pstSclPortRes->bSetPortCrop == FALSE)
            {
                if (u8SclId != 2 || !(pstSclRes->u32SclOutPutMode & E_MHAL_SCL_OUTPUT_MODE_SCALING_2LEVEL_MODE))
                {
                    pstSclPortRes->stMutexPortCrop.u16X = 0;
                    pstSclPortRes->stMutexPortCrop.u16Y = 0;
                    pstSclPortRes->stMutexPortCrop.u16Width = pstBuffInfo->stFrameData.stContentCropWindow.u16Width;
                    pstSclPortRes->stMutexPortCrop.u16Height = pstBuffInfo->stFrameData.stContentCropWindow.u16Height;
                    DBG_INFO(5169, "port %d set port crop %d, %d \n", u8SclId, pstSclPortRes->stMutexPortCrop.u16Width,
                             pstSclPortRes->stMutexPortCrop.u16Height);
                }
            }

            if (pstSclPortRes->bEnable == TRUE)
            {
                if (pstSclPortRes->stMutexPortMode.u16Width == 0 || pstSclPortRes->stMutexPortMode.u16Height == 0)
                {
                    DBG_ERR(5177, "pass%d scl %d, have en, but width %d, height %d==0 \n", u8PassId, u8SclId, pstSclPortRes->stMutexPortMode.u16Width,
                            pstSclPortRes->stMutexPortMode.u16Height);
                    continue;
                }
                pstBufConfig->astOutputPortPerfBufConfig[u8SclId].eBufType = E_MI_SYS_BUFDATA_FRAME;
                pstBufConfig->astOutputPortPerfBufConfig[u8SclId].u64TargetPts = pstBuffInfo->u64Pts;
                pstBufConfig->astOutputPortPerfBufConfig[u8SclId].stFrameCfg.eFrameScanMode = pstBuffInfo->stFrameData.eFrameScanMode;
                pstBufConfig->astOutputPortPerfBufConfig[u8SclId].stFrameCfg.eFormat = pstSclPortRes->stMutexPortMode.ePixelFormat;
                pstBufConfig->astOutputPortPerfBufConfig[u8SclId].stFrameCfg.u16Width = pstSclPortRes->stMutexPortMode.u16Width;
                pstBufConfig->astOutputPortPerfBufConfig[u8SclId].stFrameCfg.u16Height = pstSclPortRes->stMutexPortMode.u16Height;
                pstBufConfig->astOutputPortPerfBufConfig[u8SclId].stFrameCfg.stFrameBufExtraConf.u16BufHAlignment = 16;
                pstBufConfig->astOutputPortPerfBufConfig[u8SclId].stFrameCfg.stFrameBufExtraConf.u16BufVAlignment = 2;
                pstBufConfig->astOutputPortPerfBufConfig[u8SclId].stFrameCfg.stFrameBufExtraConf.bClearPadding = FALSE;
                pstBufConfig->astOutputPortPerfBufConfig[u8SclId].u8CusFlag = pstBuffInfo->u8CusFlag;
                pstBufConfig->bSupportInplaceProcess[u8SclId] = FALSE;
                pstBufConfig->bNeedAllocOutputBuf[u8SclId] = TRUE;
                bNeedBuf |= pstBufConfig->bNeedAllocOutputBuf[u8SclId];
                DBG_INFO(5196, "pass%d port %d, width %d, height %d, pixel %d \n", u8PassId, u8SclId,
                         pstBufConfig->astOutputPortPerfBufConfig[u8SclId].stFrameCfg.u16Width,
                         pstBufConfig->astOutputPortPerfBufConfig[u8SclId].stFrameCfg.u16Height,
                         pstBufConfig->astOutputPortPerfBufConfig[u8SclId].stFrameCfg.eFormat);
            }
        }
    }

    if (bNeedBuf == FALSE)
    {
        ePrePareStatus = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }

    if (pstBuffInfo->stFrameData.ePhylayoutType == NORMAL_FRAME_DATA && pstPassDbgInfo->bClearInputBuffer == TRUE)
    {
        void *pBuffer = NULL;
        MI_U32 u32BuffSize = pstBuffInfo->stFrameData.u32BufSize;

        pBuffer = mi_sys_Vmap(pstBuffInfo->stFrameData.phyAddr[0], u32BuffSize, FALSE);
        memset(pBuffer, 0, u32BuffSize);
        mi_sys_UnVmap(pBuffer);
    }

EXIT:
    MI_VPE_GET_TIME_US(pstPassDbgInfo->stPrePareFuncDbg.u64DoneTime);
    MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_FUNC_TIME, 5222, "PrePare CostTime %llu, isr->Prepare time %llu \n",
                      MI_VPE_TIME_DIFF(pstPassDbgInfo->stPrePareFuncDbg.u64DoneTime, pstPassDbgInfo->stPrePareFuncDbg.u64EnterTime),
                      MI_VPE_TIME_DIFF(pstPassDbgInfo->stPrePareFuncDbg.u64EnterTime, pstSclIsrRes->u64FrameDoneTime));
    if (ePrePareStatus == E_MI_SYS_TASK_PREPARE_BUSY)
    {
        MI_BOOL bOverTime = FALSE;

        _MI_VPE_AdjustFuncRewindStatus(&pstPassDbgInfo->stPrePareFuncDbg.u64LastRewindTime, &bOverTime);
        ePrePareStatus = bOverTime == TRUE ? E_MI_SYS_TASK_PREPARE_DROP : ePrePareStatus;
    }
    else
    {
        pstPassDbgInfo->stPrePareFuncDbg.u64LastRewindTime = 0;
    }
    if (ePrePareStatus == E_MI_SYS_TASK_PREPARE_DROP)
    {
        pstPassDbgInfo->u64DropTaskCnt++;
        MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 5239, "drop task cnt %llu \n", pstPassDbgInfo->u64DropTaskCnt);
    }
    MI_VPE_CHN_UP_READ(5242, pstChnRes);

    return ePrePareStatus;
}

static mi_sys_TaskStatus_e _MI_SclRes_EnqueueInputTask(MI_U8 u8PassId, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ,
                                                       mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                       void *pUsrData)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnRes = NULL;
    MI_VPE_SclPassRes_t *pstPassRes = NULL;
    MI_VPE_SclRes_t *pstSclRes = NULL;
    MI_VPE_SclPortRes_t *pstSclPortRes = NULL;
    MI_VPE_IsrAttr_t *pstSclIsrRes = NULL;
    MI_VPE_PassDebugInfo_t *pstPassDbgInfo = NULL;
    mi_sys_TaskStatus_e eTaskStatus = E_MI_SYS_TASK_RUNING;
    MI_SYS_BufInfo_t *pstBuffInfo = NULL;
    MI_BOOL bInputChanged = FALSE;
    MI_BOOL bHasOutBuf = FALSE;
    MI_U8 u8SclId = 0;

    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_FLOW, 5263, "flow \n");
    pstDevRes->u32PointLine = 5265;
    MI_SYS_BUG_ON(5266, !pstInputTask);
    MI_VPE_CHECK_CHNID(5268, pstInputTask->u32ChnId);
    pstChnRes = &pstDevRes->astChnRes[pstInputTask->u32ChnId];
    pstBuffInfo = pstInputTask->pastInputPortBufInfo[0];
    if (u8PassId == MI_VPE_SCL_FRAME_PASSID)
    {
        pstPassRes = &pstChnRes->stSclFramePassRes;
        pstBuffInfo = pstInputTask->pastInputPortBufInfo[0] ? pstInputTask->pastInputPortBufInfo[0] : pstInputTask->pastInputPortBufInfo[1];
        pstSclIsrRes = &pstDevRes->stSclRdmaIsr;
    }
    else
    {
        pstPassRes = &pstChnRes->stSclYuvRealRes;
        pstSclIsrRes = &pstDevRes->stSclYuvRealIsr;
    }
    pstSclRes = &pstPassRes->stSclRes;
    pstPassDbgInfo = &pstPassRes->stPassDebugInfo;
    pstPassDbgInfo->stEnqueFuncDbg.u64Cnt++;
    MI_VPE_GET_TIME_US(pstPassDbgInfo->stEnqueFuncDbg.u64EnterTime);
    MI_VPE_CHN_DOWN_READ(5295, pstChnRes);

    if (pstOutputTask == NULL)
    {
        MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 5298, "OUTPUT TASK  %p\n", pstOutputTask);
        eTaskStatus = E_MI_SYS_TASK_DROP;
        pstPassDbgInfo->u32EnqueOutTaskNullCnt++;
        goto EXIT;
    }

    if (pstBuffInfo == NULL || pstChnRes->eStatus != E_MI_VPE_CHANNEL_STATUS_START)
    {
        MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 5306, "inputbufferinfo %p, chn status %d\n", pstBuffInfo,
                          pstChnRes->eStatus);
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    for (u8SclId = 0; u8SclId < MI_VPE_MAX_SCL_NUM; u8SclId++)
    {
        _MI_VPE_GetSclResForMhalPort(pstInputTask->u32ChnId, u8SclId, &pstSclPortRes);
        if (pstChnRes->stMhalSclPortInfo[u8SclId].u8PassId == u8PassId)
        {
            if (pstOutputTask->pastOutputPortBufInfo[u8SclId])
            {
                pstPassRes->stPortDebugInfo[u8SclId].u64GetOutputBufferCnt++;
                if (pstSclPortRes->stBindSetting.u32BindMode == 0)
                {
                    pstSclPortRes->stBindSetting.u32BindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
                }
                bHasOutBuf = TRUE;
            }
            else if (pstSclPortRes->bEnable == TRUE)
            {
                pstPassRes->stPortDebugInfo[u8SclId].u64GetOutputBuffFailCnt++;
            }
        }
    }

    if (bHasOutBuf == FALSE)
    {
        MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 5334, "all output not get output buffer, drop Cnt %llu \n",
                          pstPassDbgInfo->u64DropTaskCnt);
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    pstPassDbgInfo->last_jiffies = jiffies;
    pstSclRes->bUseDMA = FALSE;
    pstSclRes->pstCmdQInf = pstMHALCMDQ;
    pstOutputTask->pOutputTaskDrvPrivData = (void *)pstSclIsrRes->u32FrameDoneCnt;
    pstInputTask->pInputTaskDrvPrivData = pstOutputTask->pOutputTaskDrvPrivData;
    bInputChanged = _MI_VPE_CheckInputChanged(pstInputTask->u32ChnId, &pstPassRes->stRealSrcWin, pstBuffInfo);
    if (bInputChanged == TRUE)
    {
        if (u8PassId == MI_VPE_SCL_YUVREAL_PASSID)
        {
            MHalVpeIspInputConfig_t stIspInput;

            memset(&stIspInput, 0, sizeof(MHalVpeIspInputConfig_t));
            if (pstBuffInfo->stFrameData.ePhylayoutType != REALTIME_FRAME_DATA)
            {
                DBG_ERR(5358, "pass %d, input only support realtime bind \n", u8PassId);
                eTaskStatus = E_MI_SYS_TASK_DROP;
                goto EXIT;
            }
            pstPassRes->stRealSrcWin.u32Stride[0] = 0;
            stIspInput.u32Width = pstPassRes->stRealSrcWin.u16Width;
            stIspInput.u32Height = pstPassRes->stRealSrcWin.u16Height;
            stIspInput.ePixelFormat = (MHalPixelFormat_e)pstPassRes->stRealSrcWin.ePixelFormat;
            stIspInput.eDataPrecision = E_MHAL_DATA_PRECISION_16BPP;
            stIspInput.eInput = E_MHAL_VPE_INPUT_MODE_REALTIME_CAM_MODE;
            DBG_KMSG(5371, "chn %d isp pipe2 MHalVpeIspInputConfig  res:%u * %u, ePixFmt:%d, dataPre %d, eInput: %d, eHDRMode: %d, u323DNRLevel: %u, FBC %d, intype %d\n",
                     pstInputTask->u32ChnId, stIspInput.u32Width, stIspInput.u32Height, stIspInput.ePixelFormat, stIspInput.eDataPrecision,
                     stIspInput.eInput, stIspInput.eHDRMode, stIspInput.u323DNRLevel, stIspInput.u32DmaFbcEnable, stIspInput.enInType);
            MI_VPE_EXEC_FUNC(5375, MHalVpeIspInputConfig(pstChnRes->pIspPipe2Ctx, &stIspInput));
        }
        pstSclRes->stSclInputCfg.u16Width = MI_VPE_ALIGN_UP(pstPassRes->stRealSrcWin.u16Width, 16);
        pstSclRes->stSclInputCfg.u16Height = MI_VPE_ALIGN_UP(pstPassRes->stRealSrcWin.u16Height, 2);
        pstSclRes->stSclInputCfg.eCompressMode = (MHalPixelCompressMode_e)pstPassRes->stRealSrcWin.eCompressMode;
        pstSclRes->stSclInputCfg.ePixelFormat = (MHalPixelFormat_e)pstPassRes->stRealSrcWin.ePixelFormat;
        DBG_KMSG(5383, "show  MHalVpeSclInputConfig:  res: %u*%u, eCompressMode: %d, ePixelFormat: %d\n", pstSclRes->stSclInputCfg.u16Width,
                 pstSclRes->stSclInputCfg.u16Height, pstSclRes->stSclInputCfg.eCompressMode, pstSclRes->stSclInputCfg.ePixelFormat);
        MI_VPE_EXEC_FUNC(5386, MHalVpeSclInputConfig(pstSclRes->pSclCtx, &pstSclRes->stSclInputCfg));
    }

    if (u8PassId == MI_VPE_SCL_FRAME_PASSID && pstBuffInfo->stFrameData.ePhylayoutType != pstSclRes->eSclInputPhySignalType)
    {
        MHalVpeSclDmaConfig_t stDmaCfg = {0};
        MI_SYS_FrameData_t *pstInputFrameData = &pstBuffInfo->stFrameData;

        pstSclRes->eSclInputPhySignalType = pstInputFrameData->ePhylayoutType;
        stDmaCfg.enPort = 4;
        stDmaCfg.enCompress = (MHalPixelCompressMode_e)pstInputFrameData->eCompressMode;
        stDmaCfg.enFormat = (MHalPixelFormat_e)pstInputFrameData->ePixelFormat;
        stDmaCfg.enWdmaType = pstInputFrameData->ePhylayoutType == REALTIME_FRAME_DATA ?
                              (pstInputFrameData->u16RingBufRealTotalHeight ? E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_EMI : E_MHAL_VPE_WDMA_TYPE_HANDSHAKE_IMI) :
                              pstInputFrameData->ePhylayoutType == NORMAL_FRAME_DATA ? E_MHAL_VPE_WDMA_TYPE_NORMAL : E_MHAL_VPE_WDMA_TYPE;
        DBG_KMSG(5407, "chn %d pass %d MHalVpeSclDmaPortConfig: enPort: %d, enCompress: %d, enFormat: %d, dmatype %d，MatchLine %d\n",
                 pstOutputTask->u32ChnId, u8PassId, stDmaCfg.enPort, stDmaCfg.enCompress, stDmaCfg.enFormat, stDmaCfg.enWdmaType,
                 stDmaCfg.u16MatchLine);
        if (MHalVpeSclDmaPortConfig(pstSclRes->pSclCtx, &stDmaCfg) != TRUE)
        {
            DBG_ERR(5412, "Ch: %d sclport %d set SclDmaPortConfig fail.\n", pstChnRes->VpeCh, 4);
        }
    }
    _MI_VPE_Scl_Process(pstInputTask->u32ChnId, pstBuffInfo, pstOutputTask, u8PassId);
    pstDevRes->u32PointLine = 5418;
    eTaskStatus = E_MI_SYS_TASK_RUNING;

EXIT:
    MI_VPE_GET_TIME_US(pstPassDbgInfo->stEnqueFuncDbg.u64DoneTime);
    MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_FUNC_TIME, 5425, "Enque CostTime %llu, Prepare->enque time %llu \n",
                      MI_VPE_TIME_DIFF(pstPassDbgInfo->stEnqueFuncDbg.u64DoneTime, pstPassDbgInfo->stEnqueFuncDbg.u64EnterTime),
                      MI_VPE_TIME_DIFF(pstPassDbgInfo->stEnqueFuncDbg.u64EnterTime, pstPassDbgInfo->stPrePareFuncDbg.u64DoneTime));
    if (eTaskStatus == E_MI_SYS_TASK_DROP)
    {
        pstPassDbgInfo->u64DropTaskCnt++;
        MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 5432, "drop task cnt %d \n", pstPassDbgInfo->u64DropTaskCnt);
    }
    if (eTaskStatus == E_MI_SYS_TASK_RUNING)
    {
        for (u8SclId = 0; u8SclId < MI_VPE_MAX_SCL_NUM; u8SclId++)
        {
            MI_U8 u8PassPortId = pstChnRes->stMhalSclPortInfo[u8SclId].u8PassPortId;

            _MI_VPE_GetSclResForMhalPort(pstInputTask->u32ChnId, u8SclId, &pstSclPortRes);
            if (pstChnRes->stMhalSclPortInfo[u8SclId].u8PassId == MI_VPE_SCL_REAL_PASSID && pstOutputTask->pastOutputPortBufInfo[u8PassPortId]
                && pstSclPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
            {
                if (pstDevRes->u32RingSclId == u8SclId)
                {
                    pstDevRes->u32SquenceNumber = pstOutputTask->pastOutputPortBufInfo[u8PassPortId]->u32SequenceNumber;
                }
                else if (pstDevRes->u32RingSclId > 3)
                {
                    pstDevRes->u32SquenceNumber = pstOutputTask->pastOutputPortBufInfo[u8PassPortId]->u32SequenceNumber;
                    pstDevRes->u32RingSclId = u8SclId;
                }
                else
                {
                    DBG_ERR(5456, "scl ring only support same scl, have set scl %d, new set scl %d \n", pstDevRes->u32RingSclId, u8SclId);
                }
            }
        }
    }
    MI_VPE_CHN_UP_READ(5461, pstChnRes);

    return eTaskStatus;
}

static MI_S32 _MI_SclRes_BarrierInputTask(MI_U8 u8PassId, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_U32 u32ChannelId, void *pUsrData)
{
    MI_VPE_ChnRes_t *pstChnRes = NULL;
    MHalVpeWaitDoneType_e eDoneType = E_MHAL_VPE_WAITDONE_DMAANDMDWIN;
    MI_VPE_SclRes_t *pstSclRes = NULL;
    MI_VPE_SclPassRes_t *pstPassRes = NULL;
    MI_VPE_PassDebugInfo_t *pstPassDbgInfo = NULL;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_FLOW, 5474, "flow \n");
    MI_VPE_CHECK_CHNID(5476, u32ChannelId);
    pstChnRes = &pstDevRes->astChnRes[u32ChannelId];
    if (u8PassId == MI_VPE_SCL_FRAME_PASSID)
    {
        pstPassRes = &pstChnRes->stSclFramePassRes;
    }
    else
    {
        pstPassRes = &pstChnRes->stSclYuvRealRes;
    }
    pstSclRes = &pstPassRes->stSclRes;
    pstPassDbgInfo = &pstChnRes->stSclFramePassRes.stPassDebugInfo;
    MI_VPE_GET_TIME_US(pstPassDbgInfo->stBarierFuncDbg.u64EnterTime);
    pstDevRes->u32PointLine = 5497;
    pstPassRes->stPassDebugInfo.stBarierFuncDbg.u64Cnt++;
    MI_VPE_CHN_DOWN_READ(5500, pstChnRes);
    CamOsAtomicIncReturn(&pstPassRes->stPassDebugInfo.stAtomTask);
    if (pstSclRes->bUseMDWIN == TRUE || pstSclRes->bUseDMA == TRUE)
    {
        eDoneType = (pstSclRes->bUseMDWIN == TRUE && pstSclRes->bUseDMA == TRUE) ? E_MHAL_VPE_WAITDONE_DMAANDMDWIN :
                    pstSclRes->bUseDMA == TRUE ? E_MHAL_VPE_WAITDONE_DMAONLY :
                    pstSclRes->bUseMDWIN == TRUE ? E_MHAL_VPE_WAITDONE_MDWINONLY : E_MHAL_VPE_WAITDONE_ERR;
        MI_VPE_EXEC_FUNC(5511, MHalVpeSclSetWaitDone(pstSclRes->pSclCtx, pstMHALCMDQ, eDoneType));
    }
    else
    {
        DBG_ERR(5515, "no Scl port enable\n");
    }
    pstDevRes->u32PointLine = 5518;
    MI_VPE_GET_TIME_US(pstPassDbgInfo->stBarierFuncDbg.u64DoneTime);
    MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_FUNC_TIME, 5521, "Barrier CostTime %llu, Enque->Barrier time %llu \n",
                      MI_VPE_TIME_DIFF(pstPassDbgInfo->stBarierFuncDbg.u64DoneTime, pstPassDbgInfo->stBarierFuncDbg.u64EnterTime),
                      MI_VPE_TIME_DIFF(pstPassDbgInfo->stBarierFuncDbg.u64EnterTime, pstPassDbgInfo->stEnqueFuncDbg.u64DoneTime));
    MI_VPE_CHN_UP_READ(5525, pstChnRes);

    return MI_SUCCESS;
}

static mi_sys_TaskStatus_e _MI_SclRes_CheckInputTaskStatus(MI_U8 u8PassId, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ,
                                                           mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnRes = NULL;
    MI_VPE_SclPassRes_t *pstPassRes = NULL;
    MI_VPE_IsrAttr_t *pstSclIsrRes = NULL;
    MI_VPE_PassDebugInfo_t *pstPassDbgInfo = NULL;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;
    MI_SYS_BufInfo_t *pstBuffInfo = NULL;

    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_FLOW, 5541, "flow \n");
    MI_SYS_BUG_ON(5543, !pstInputTask);
    MI_VPE_CHECK_CHNID(5544, pstInputTask->u32ChnId);
    pstDevRes->u32PointLine = 5545;
    pstChnRes = &pstDevRes->astChnRes[pstInputTask->u32ChnId];
    pstBuffInfo = pstInputTask->pastInputPortBufInfo[0];
    if (u8PassId == MI_VPE_SCL_FRAME_PASSID)
    {
        pstPassRes = &pstChnRes->stSclFramePassRes;
        pstBuffInfo = pstInputTask->pastInputPortBufInfo[0] ? pstInputTask->pastInputPortBufInfo[0] : pstInputTask->pastInputPortBufInfo[1];
        pstSclIsrRes = &pstDevRes->stSclRdmaIsr;
    }
    else
    {
        pstPassRes = &pstChnRes->stSclYuvRealRes;
        pstSclIsrRes = &pstDevRes->stSclYuvRealIsr;
    }
    pstPassDbgInfo = &pstPassRes->stPassDebugInfo;
    pstPassDbgInfo->stCheckInCnt.u64Cnt++;
    MI_VPE_CHN_DOWN_READ(5569, pstChnRes);
    if (pstChnRes->bCreated == FALSE)
    {
        MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 5573, "chn %d, bcreat %d \n", pstInputTask->u32ChnId, pstChnRes->bCreated);
        eStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    if (pstMHALCMDQ)
    {
        MI_U16 u16ReadFence = _MI_VPE_ReadFence(pstMHALCMDQ);

        if (_MI_VPE_CheckFenceDone(u16ReadFence, pstInputTask->u16TaskFence) == TRUE)
        {
            MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_TASK, 5589,
                              "readfence %d, taskfence %d,  subscl irqcnt %d addr 0x%llx\n", u16ReadFence, pstInputTask->u16TaskFence,
                              pstDevRes->stSclRdmaIsr.u32FrameDoneCnt, pstBuffInfo->stFrameData.phyAddr[0]);
            eStatus = E_MI_SYS_TASK_DONE;
        }
        else
        {
            eStatus = E_MI_SYS_TASK_RUNING;
        }
    }
    else
    {
        if ((MI_U32)pstInputTask->pInputTaskDrvPrivData < pstSclIsrRes->u32FrameDoneCnt)
        {
            eStatus = E_MI_SYS_TASK_DONE;
        }
        else
        {
            eStatus = E_MI_SYS_TASK_RUNING;
        }
    }

EXIT:
    MI_VPE_CHN_UP_READ(5602, pstChnRes);

    return eStatus;
}

static mi_sys_TaskStatus_e _MI_SclRes_DequeueInputTask(MI_U8 u8PassId, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ,
                                                       mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData)
{
    MI_VPE_ChnRes_t *pstChnRes = NULL;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_SclPassRes_t *pstPassRes = NULL;
    MI_VPE_PassDebugInfo_t *pstPassDbgInfo = NULL;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_DONE;

    MI_SYS_BUG_ON(5614, !pstInputTask);
    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_FLOW, 5616, "flow \n");
    pstChnRes = &pstDevRes->astChnRes[pstInputTask->u32ChnId];
    if (u8PassId == MI_VPE_SCL_FRAME_PASSID)
    {
        pstPassRes = &pstChnRes->stSclFramePassRes;
    }
    else
    {
        pstPassRes = &pstChnRes->stSclYuvRealRes;
    }
    pstPassDbgInfo = &pstPassRes->stPassDebugInfo;
    MI_VPE_CHN_DOWN_READ(5635, pstChnRes);
    if (pstChnRes->bCreated == FALSE)
    {
        MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 5639, "chn %d, bcreat %d \n", pstInputTask->u32ChnId, pstChnRes->bCreated);
        eStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }
    if (pstPassDbgInfo->u16DumpTaskFileNum > 0)
    {
        _MI_VPE_WriteInTaskFile(pstInputTask, u8PassId);
    }
    pstDevRes->u32PointLine = 5648;

EXIT:
    MI_VPE_CHN_UP_READ(5652, pstChnRes);

    return eStatus;
}

static mi_sys_TaskStatus_e _MI_SclRes_CheckOutputTaskStatus(MI_U8 u8PassId, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ,
                                                            mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U32 u32MillsecAfterTaskEnqueued,
                                                            void *pUsrData)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnRes = NULL;
    MI_VPE_SclPassRes_t *pstPassRes = NULL;
    MI_VPE_IsrAttr_t *pstSclIsrRes = NULL;
    MI_VPE_PassDebugInfo_t *pstPassDbgInfo = NULL;
    MI_U8 u8SclId = 0;
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;

    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_FLOW, 5668, "flow \n");
    MI_SYS_BUG_ON(5670, !pstOutputTask);
    MI_VPE_CHECK_CHNID(5671, pstOutputTask->u32ChnId);
    pstDevRes->u32PointLine = 5672;
    pstChnRes = &pstDevRes->astChnRes[pstOutputTask->u32ChnId];
    if (u8PassId == MI_VPE_SCL_FRAME_PASSID)
    {
        pstPassRes = &pstChnRes->stSclFramePassRes;
        pstSclIsrRes = &pstDevRes->stSclRdmaIsr;
    }
    else
    {
        pstPassRes = &pstChnRes->stSclYuvRealRes;
        pstSclIsrRes = &pstDevRes->stSclYuvRealIsr;
    }
    pstPassDbgInfo = &pstPassRes->stPassDebugInfo;
    pstPassDbgInfo->stCheckOutCnt.u64Cnt++;
    MI_VPE_CHN_DOWN_READ(5694, pstChnRes);
    if (pstChnRes->bCreated == FALSE)
    {
        MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 5697, "chn %d, bcreated %d \n", pstOutputTask->u32ChnId,
                          pstChnRes->bCreated);
        eStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    if (pstMHALCMDQ)
    {
        MI_U16 u16ReadFence = _MI_VPE_ReadFence(pstMHALCMDQ);

        if (_MI_VPE_CheckFenceDone(u16ReadFence, pstOutputTask->u16TaskFence) == TRUE)
        {
            eStatus = E_MI_SYS_TASK_DONE;
        }
        else
        {
            eStatus = E_MI_SYS_TASK_RUNING;
        }
        MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_TASK, 5713, "readfence %d, taskfence %d,  subscl irqcnt %d \n", u16ReadFence,
                          pstOutputTask->u16TaskFence, pstSclIsrRes->u32FrameDoneCnt);
    }
    else
    {
        if ((MI_U32)pstOutputTask->pOutputTaskDrvPrivData < pstSclIsrRes->u32FrameDoneCnt)
        {
            eStatus = E_MI_SYS_TASK_DONE;
        }
        else
        {
            eStatus = E_MI_SYS_TASK_RUNING;
        }
        MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_TASK, 5724, "subscl irqcnt %d \n", pstSclIsrRes->u32FrameDoneCnt);
    }

    if (eStatus == E_MI_SYS_TASK_DONE)
    {
        MI_U8 u8SensorBindId = 0;

        pstPassDbgInfo->u64LastTaskDoneTime = jiffies;
        u8SensorBindId = pstChnRes->stChnnAttr.u32SensorBindMask & E_MI_VPE_SENSOR0 ? 0 :
                         pstChnRes->stChnnAttr.u32SensorBindMask & E_MI_VPE_SENSOR1 ? 1 :
                         pstChnRes->stChnnAttr.u32SensorBindMask & E_MI_VPE_SENSOR2 ? 2 : 3;
        for (u8SclId = 0; u8SclId < MI_VPE_MAX_SCL_NUM; u8SclId++)
        {
            MI_VPE_SclPortRes_t *pstSclPortRes = NULL;

            if (pstChnRes->stMhalSclPortInfo[u8SclId].u8PassId != u8PassId)
            {
                continue;
            }
            _MI_VPE_GetSclResForMhalPort(pstOutputTask->u32ChnId, u8SclId, &pstSclPortRes);
            if (pstSclPortRes->eZoomStatus == E_MI_VPE_ZOOM_STATUS_NEEDCHANGE_SNR
                && pstSclPortRes->u16ZoomChangeSnrTaskFence <= pstOutputTask->u16TaskFence)
            {
                MI_U8 u8SensorId = pstSclPortRes->pVirZoomTable[pstSclPortRes->u32NextZoomIndex].u8ZoomSensorId;

                MHal_VIF_InputMask(pstPassRes->u32VifChn, TRUE);
                MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_ZOOM, 5757, "sensor bind %d u8SensorId %d \n", u8SensorBindId,
                                  u8SensorId);
                MHal_SNR_SwitchSensor(u8SensorBindId, u8SensorId);
                MHal_VIF_InputMask(pstPassRes->u32VifChn, FALSE);
                pstSclPortRes->eZoomStatus = E_MI_VPE_ZOOM_STATUS_START;
                pstChnRes->eStatus = E_MI_VPE_CHANNEL_STATUS_START;
            }
        }
    }
    else if (u32MillsecAfterTaskEnqueued > 3000)
    {
        pstPassDbgInfo->u64LastTaskDoneTime = jiffies;
        DBG_WRN(5773, "vpe SclFrame NO frame done  more than 3 seconds!!!, drop task\n");
        pstMHALCMDQ->MHAL_CMDQ_CmdqResetEngine(pstMHALCMDQ);
        MHalVpeSclReset(pstChnRes->stSclRealPassRes.stSclRes.pSclCtx);
        eStatus = E_MI_SYS_TASK_DROP;
    }

EXIT:
    if (eStatus == E_MI_SYS_TASK_DROP)
    {
        pstPassDbgInfo->u64DropTaskCnt++;
        MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 5785, "drop task cnt %llu \n", pstPassDbgInfo->u64DropTaskCnt);
    }
    MI_VPE_CHN_UP_READ(5788, pstChnRes);

    return eStatus;
}

static mi_sys_TaskStatus_e _MI_SclRes_DequeueOutputTask(MI_U8 u8PassId, MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ,
                                                        mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnRes = NULL;
    MI_VPE_SclPassRes_t *pstPassRes = NULL;
    MI_VPE_PassDebugInfo_t *pstPassDbgInfo = NULL;
    mi_sys_TaskStatus_e eTaskStatus = E_MI_SYS_TASK_DONE;
    MI_U32 u8SclId = 0;
    MI_BOOL bHavePrintf = FALSE;
    MI_RGN_ChnPort_t stRgnChnPort;

    MI_SYS_BUG_ON(5807, !pstOutputTask);
    MI_VPE_CHECK_CHNID(5808, pstOutputTask->u32ChnId);
    pstDevRes->u32PointLine = 5809;
    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_FLOW, 5811, "flow \n");
    pstChnRes = &pstDevRes->astChnRes[pstOutputTask->u32ChnId];
    if (u8PassId == MI_VPE_SCL_FRAME_PASSID)
    {
        pstPassRes = &pstChnRes->stSclFramePassRes;
    }
    else
    {
        pstPassRes = &pstChnRes->stSclYuvRealRes;
    }
    pstPassDbgInfo = &pstPassRes->stPassDebugInfo;
    pstPassDbgInfo->stDequeFuncDbg.u64Cnt++;
    MI_VPE_GET_TIME_US(pstPassDbgInfo->stDequeFuncDbg.u64EnterTime);
    MI_VPE_CHN_DOWN_READ(5835, pstChnRes);
    if (pstChnRes->bCreated == FALSE)
    {
        MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 5838, "chn %d, bcreated %d \n", pstOutputTask->u32ChnId,
                          pstChnRes->bCreated);
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }
    if (CamOsAtomicRead(&pstPassDbgInfo->stAtomTask) == 0)
    {
        DBG_ERR(5845, "%s atom==0, no enque, drop task\n", __func__);
        eTaskStatus = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    if (pstChnRes->stChnnAttr.eRunningMode & (E_MI_VPE_RUN_REALTIME_BOTTOM_MODE | E_MI_VPE_RUN_CAM_BOTTOM_MODE | E_MI_VPE_RUN_DVR_MODE))
    {
        for (u8SclId = 0; u8SclId < MI_VPE_MAX_SCL_NUM; u8SclId++)
        {
            MI_U8 u8PassPortId = pstChnRes->stMhalSclPortInfo[u8SclId].u8PassPortId;

            if (pstChnRes->stMhalSclPortInfo[u8SclId].u8PassId == u8PassId && pstOutputTask->pastOutputPortBufInfo[u8PassPortId])
            {
                stRgnChnPort.eModId = E_MI_RGN_MODID_VPE;
                stRgnChnPort.s32ChnId = pstOutputTask->u32ChnId;
                stRgnChnPort.s32DevId = 0;
                stRgnChnPort.s32OutputPortId = u8SclId;
                if (mi_rgn_NotifyFrameDone(&stRgnChnPort) != MI_SUCCESS)
                {
                    DBG_ERR(5866, " mi_rgn_NotifyFenceDone failed.\n");
                }
            }
        }
    }

    _MI_VPE_DebugGetBufCnt(pstOutputTask, u8PassId);
    if (pstPassDbgInfo->u16DumpTaskFileNum > 0)
    {
        _MI_VPE_WriteOutTaskFile(pstOutputTask, u8PassId);
    }
    CamOsAtomicDecReturn(&pstPassDbgInfo->stAtomTask);
    if (CamOsAtomicRead(&pstPassDbgInfo->stAtomTask) == 0)
    {
        pstPassDbgInfo->u32Atom0Cnt++;
    }

    for (u8SclId = 0; u8SclId < MI_VPE_MAX_SCL_NUM; u8SclId++)
    {
        if (pstChnRes->stMhalSclPortInfo[u8SclId].u8PassId == u8PassId)
        {
            if (pstOutputTask->pastOutputPortBufInfo[u8SclId])
            {
                _MI_VPE_GetSclQpHistogram(pstChnRes, u8SclId, &pstPassRes->stSclRes);
                pstOutputTask->pastOutputPortBufInfo[u8SclId]->stFrameData.stFrameIspInfo.eType = E_MI_SYS_FRAME_ISP_INFO_TYPE_GLOBAL_GRADIENT;
                pstOutputTask->pastOutputPortBufInfo[u8SclId]->stFrameData.stFrameIspInfo.uIspInfo.u32GlobalGradient =
                    pstChnRes->u32QpHistogram[u8SclId];
                DBG_INFO(5899, "portid %d, GlobalGradient %d \n", u8SclId,
                         pstOutputTask->pastOutputPortBufInfo[u8SclId]->stFrameData.stFrameIspInfo.uIspInfo.u32GlobalGradient);
                if (bHavePrintf == FALSE)
                {
                    MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_PTS, 5903, "ChnID %d, sclframe pass PTS = %llu\n",
                                      pstChnRes->VpeCh, pstOutputTask->pastOutputPortBufInfo[u8SclId]->u64Pts);
                    bHavePrintf = TRUE;
                }
                _MI_VPE_ProtectOutBuffer(pstOutputTask->pastOutputPortBufInfo[u8SclId], &pstPassRes->stPortDebugInfo[u8SclId], FALSE);
                if (pstPassRes->stPortDebugInfo[u8SclId].bPreviewByPanel == TRUE)
                {
                    MI_PHY phy0, phy1;
                    MI_U8 u8PassPortId = pstChnRes->stMhalSclPortInfo[u8SclId].u8PassPortId;
                    MI_SYS_FrameData_t *pstFrameData = &pstOutputTask->pastOutputPortBufInfo[u8PassPortId]->stFrameData;

                    mi_sys_MemcpyPa(pstDevRes->phyPreviewBuff, pstFrameData->phyAddr[0], pstFrameData->u32BufSize);
                    phy0 = pstDevRes->phyPreviewBuff;
                    phy1 = pstDevRes->phyPreviewBuff + pstFrameData->u32Stride[0] * pstFrameData->u16Height;
                    _MI_VPE_SetBufferToPanel(phy0, phy1, pstFrameData->u16Width, pstFrameData->u16Height);
                }
            }
        }
    }

EXIT:
    pstDevRes->u32PointLine = 5929;
    MI_VPE_GET_TIME_US(pstPassDbgInfo->stDequeFuncDbg.u64DoneTime);
    MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_FUNC_TIME, 5932, "Deque CostTime %llu, Barrier->Deque time %llu \n",
                      MI_VPE_TIME_DIFF(pstPassDbgInfo->stDequeFuncDbg.u64DoneTime, pstPassDbgInfo->stDequeFuncDbg.u64EnterTime),
                      MI_VPE_TIME_DIFF(pstPassDbgInfo->stDequeFuncDbg.u64EnterTime, pstPassDbgInfo->stBarierFuncDbg.u64DoneTime));
    if (eTaskStatus == E_MI_SYS_TASK_DROP)
    {
        pstPassDbgInfo->u64DropTaskCnt++;
        MI_VPE_DBG_PRINTK(pstPassDbgInfo->u32Dbglev & MI_VPE_PASS_DBG_LOOP, 5939, "drop task cnt %d \n", pstPassDbgInfo->u64DropTaskCnt);
    }
    MI_VPE_CHN_UP_READ(5942, pstChnRes);

    return eTaskStatus;
}

mi_sys_PassSkipMode_e _MI_SclRes_CheckPassSkipMode(MI_U8 u8PassId, MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32ChannelId, void *pUsrData)
{
    MI_VPE_ChnRes_t *pstChnRes = NULL;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_SclPassRes_t *pstPassRes = NULL;

    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_FLOW, 5953, "flow \n");
    MI_VPE_CHECK_CHNID(5955, u32ChannelId);
    pstChnRes = &pstDevRes->astChnRes[u32ChannelId];
    if (u8PassId == MI_VPE_SCL_FRAME_PASSID)
    {
        pstPassRes = &pstChnRes->stSclFramePassRes;
    }
    else if (u8PassId == MI_VPE_SCL_YUVREAL_PASSID)
    {
        pstPassRes = &pstChnRes->stSclYuvRealRes;
    }
    else
    {
        DBG_ERR(5968, "passid %d no support, droptask \n", u8PassId);
        return E_MI_SYS_PASS_SKIP_PERSISTENT;
    }

    if (pstPassRes->stSclRes.bUsed == TRUE)
    {
        return E_MI_SYS_PASS_SKIP_NONE;
    }

    return E_MI_SYS_PASS_SKIP_PERSISTENT;
}

MI_S32 _MI_SclRes_OnGetInputPortBindCapability(MI_U8 u8PassId, MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                               mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_SYS_BUG_ON(5981, pstPortBindCaps == NULL);

    if (u8PassId == MI_VPE_SCL_FRAME_PASSID)
    {
        pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE | E_MI_SYS_BIND_TYPE_REALTIME;
    }
    else if (u8PassId == MI_VPE_SCL_YUVREAL_PASSID)
    {
        pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_REALTIME;
    }

    return MI_SUCCESS;
}

MI_S32 _MI_SclRes_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                                mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_SYS_BUG_ON(5998, pstPortBindCaps == NULL);

    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    if (pstChnPeerInputPort->eModId == E_MI_MODULE_ID_VENC)
    {
        pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_REALTIME | E_MI_SYS_BIND_TYPE_FRAME_BASE | E_MI_SYS_BIND_TYPE_HW_AUTOSYNC
                                                   | E_MI_SYS_BIND_TYPE_HW_RING;
    }
    if (pstChnCurOutputPort->u32PortId == 128)
    {
        pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_REALTIME;
    }

    return MI_SUCCESS;
}

MI_BOOL _MI_SclRes_NeedIndividualWorkThread(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 *pu32DummySyncRegAddr, void *pUsrData)
{
    return TRUE;
}

MI_S32 _MI_SclRes_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort,
                                  mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_VPE_ChnRes_t *pstChnRes = NULL;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    MI_VPE_CHECK_CHNID(6030, pstChnCurInputPort->u32ChnId);
    DBG_KMSG(6034, "chn %d, pass%d, port %d input bind type %d \n", pstChnCurInputPort->u32ChnId, pstChnCurInputPort->u32PassId,
             pstChnCurInputPort->u32PortId, pstBindSetting->u32BindMode);
    pstChnRes = &pstDevRes->astChnRes[pstChnCurInputPort->u32ChnId];
    if (pstChnCurInputPort->u32PassId == MI_VPE_SCL_YUVREAL_PASSID)
    {
        if (pstChnPeerOutputPort->eModId != E_MI_MODULE_ID_VIF)
        {
            DBG_ERR(6041, "VPE chn %d, input port %d, only bind from vif \n", pstChnCurInputPort->u32ChnId, pstChnCurInputPort->u32PortId);
            return MI_ERR_VPE_ILLEGAL_PARAM;
        }
        pstChnRes->stSclYuvRealRes.u32VifChn = pstChnPeerOutputPort->u32ChnId;
        memcpy(&pstChnRes->stSclYuvRealRes.stBindModeInfo, pstChnPeerOutputPort, sizeof(mi_sys_BindChnPort_t));
        memcpy(&pstChnRes->stSclYuvRealRes.stBindSetting, pstBindSetting, sizeof(mi_sys_BindSetting_t));
    }
    else if (pstChnCurInputPort->u32PassId == MI_VPE_SCL_FRAME_PASSID)
    {
        memcpy(&pstChnRes->stSclFramePassRes.stBindModeInfo, pstChnPeerOutputPort, sizeof(mi_sys_BindChnPort_t));
        memcpy(&pstChnRes->stSclFramePassRes.stBindSetting, pstBindSetting, sizeof(mi_sys_BindSetting_t));
        if (pstChnCurInputPort->u32PortId == 1 && pstBindSetting->u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
        {
            pstDevRes->bUsePreDevSram = TRUE;
            pstDevRes->u32UsePreDevSramChnNum++;
        }
    }

    return MI_SUCCESS;
}

MI_S32 _MI_SclRes_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                    mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    DBG_KMSG(6069, "chn %d, pass%d, port %d unbind \n", pstChnCurInputPort->u32ChnId, pstChnCurInputPort->u32PassId, pstChnCurInputPort->u32PortId);
    if (pstChnCurInputPort->u32PassId == MI_VPE_SCL_FRAME_PASSID && pstChnCurInputPort->u32PortId == 1)
    {
        if (pstDevRes->u32UsePreDevSramChnNum)
        {
            pstDevRes->u32UsePreDevSramChnNum--;
        }
        if (pstDevRes->u32UsePreDevSramChnNum == 0)
        {
            pstDevRes->bUsePreDevSram = FALSE;
        }
    }

    return MI_SUCCESS;
}

MI_S32 _MI_SclRes_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                   mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_SclPortRes_t *pstSclPortRes = NULL;

    DBG_KMSG(6090, "chn %d, pass %d, port %d  output bind type %d \n", pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PassId,
             pstChnCurOutputPort->u32PortId, pstBindSetting->u32BindMode);
    _MI_VPE_GetSclResForMhalPort(pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PortId, &pstSclPortRes);
    if (pstBindSetting->u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME)
    {
        if (pstChnPeerInputPort->eModId != E_MI_MODULE_ID_VENC && pstChnPeerInputPort->eModId != E_MI_MODULE_ID_DIVP)
        {
            DBG_ERR(6099, "port %d, peer module %d, only  realtime connect to venc/divp \n", pstChnCurOutputPort->u32PortId, pstChnPeerInputPort->eModId);
        }
        if (pstChnPeerInputPort->eModId == E_MI_MODULE_ID_VENC)
        {
            pstDevRes->bNeedSram = TRUE;
            pstDevRes->u32UseSramChnNum++;
        }
    }

    if ((pstBindSetting->u32BindMode == E_MI_SYS_BIND_TYPE_HW_RING || pstBindSetting->u32BindMode == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC)
        && pstChnPeerInputPort->eModId == E_MI_MODULE_ID_VENC)
    {
        pstSclPortRes->ePortBackEndType = pstChnPeerInputPort->u32DevId == 1 ? E_MI_VPE_PORT_VENC_JPEG : E_MI_VPE_PORT_VENC_ES;
    }
    memcpy(&pstSclPortRes->stBindModeInfo, pstChnPeerInputPort, sizeof(mi_sys_BindChnPort_t));
    memcpy(&pstSclPortRes->stBindSetting, pstBindSetting, sizeof(mi_sys_BindSetting_t));

    return MI_SUCCESS;
}

MI_S32 _MI_SclRes_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                     mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    MI_VPE_SclPortRes_t *pstSclPortRes = NULL;
    MI_VPE_PassDebugInfo_t *pstSclPassDbgInfo = NULL;
    MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[pstChnCurOutputPort->u32ChnId];
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    DBG_KMSG(6139, "chn %d, pass%d, port %d unbind \n", pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PassId, pstChnCurOutputPort->u32PortId);
    if (pstChnCurOutputPort->u32PassId == MI_VPE_SCL_FRAME_PASSID)
    {
        pstSclPassDbgInfo = &pstChnRes->stSclFramePassRes.stPassDebugInfo;
        pstSclPassDbgInfo->u64LastTaskDoneTime = 0;
    }
    _MI_VPE_GetSclResForMhalPort(pstChnCurOutputPort->u32ChnId, pstChnCurOutputPort->u32PortId, &pstSclPortRes);
    pstSclPortRes->ePortBackEndType = 0;
    if (pstSclPortRes->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME && pstChnPeerInputPort->eModId == E_MI_MODULE_ID_VENC)
    {
        if (pstDevRes->u32UseSramChnNum)
        {
            pstDevRes->u32UseSramChnNum--;
        }
        if (pstDevRes->u32UseSramChnNum == 0)
        {
            pstDevRes->bNeedSram = FALSE;
        }
    }
    memset(&pstSclPortRes->stBindSetting, 0, sizeof(mi_sys_BindSetting_t));

    return MI_SUCCESS;
}

static mi_sys_TaskPrepareRes_e _MI_SclFrame_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                                  mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    mi_sys_TaskPrepareRes_e eStatus = E_MI_SYS_TASK_PREPARE_SUCCESS;

    eStatus = _MI_SclRes_OnPreProcessInputTask(MI_VPE_SCL_FRAME_PASSID, pstMHALCMDQ, pstInputTask, pstBufConfig, pUsrData);

    return eStatus;
}

static mi_sys_TaskStatus_e _MI_SclFrame_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                         mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;

    if (pstInputTask->pastInputPortBufInfo[0] && pstInputTask->pastInputPortBufInfo[1])
    {
        DBG_ERR(6188, "vpe pass2 input 0/1 cannot be enable sametime \n");
        return E_MI_SYS_TASK_DROP;
    }
    eStatus = _MI_SclRes_EnqueueInputTask(MI_VPE_SCL_FRAME_PASSID, pstMHALCMDQ, pstInputTask, pstOutputTask, pUsrData);

    return eStatus;
}

static MI_S32 _MI_SclFrame_BarrierInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_U32 u32ChannelId, void *pUsrData)
{
    MI_S32 s32Status = MI_SUCCESS;

    s32Status = _MI_SclRes_BarrierInputTask(MI_VPE_SCL_FRAME_PASSID, pstMHALCMDQ, u32ChannelId, pUsrData);

    return s32Status;
}

static mi_sys_TaskStatus_e _MI_SclFrame_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                             MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;

    eStatus = _MI_SclRes_CheckInputTaskStatus(MI_VPE_SCL_FRAME_PASSID, pstMHALCMDQ, pstInputTask, u32MillsecAfterTaskEnqueued, pUsrData);

    return eStatus;
}

static mi_sys_TaskStatus_e _MI_SclFrame_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                         void *pUsrData)
{
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;

    eStatus = _MI_SclRes_DequeueInputTask(MI_VPE_SCL_FRAME_PASSID, pstMHALCMDQ, pstInputTask, pUsrData);

    return eStatus;
}

static mi_sys_TaskStatus_e _MI_SclFrame_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                              MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;

    eStatus = _MI_SclRes_CheckOutputTaskStatus(MI_VPE_SCL_FRAME_PASSID, pstMHALCMDQ, pstOutputTask, u32MillsecAfterTaskEnqueued, pUsrData);

    return eStatus;
}

static mi_sys_TaskStatus_e _MI_SclFrame_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                          void *pUsrData)
{
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;

    eStatus = _MI_SclRes_DequeueOutputTask(MI_VPE_SCL_FRAME_PASSID, pstMHALCMDQ, pstOutputTask, pUsrData);

    return eStatus;
}

mi_sys_PassSkipMode_e _MI_SclFrame_CheckPassSkipMode(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32ChannelId, void *pUsrData)
{
    mi_sys_PassSkipMode_e eSkipMode = E_MI_SYS_PASS_SKIP_NONE;

    eSkipMode = _MI_SclRes_CheckPassSkipMode(MI_VPE_SCL_FRAME_PASSID, hDrvHandle, u32ChannelId, pUsrData);

    return eSkipMode;
}

MI_S32 _MI_SclFrame_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                                 mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = _MI_SclRes_OnGetInputPortBindCapability(MI_VPE_SCL_FRAME_PASSID, hDrvHandle, pstChnCurInputPort, pstChnPeerOutputPort, pstPortBindCaps, pUsrData);

    return s32Ret;
}

MI_U32 _MI_SclFrame_OnGetPassInputPortNum(void)
{
    return 2;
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

static mi_sys_TaskPrepareRes_e _MI_SclYuvReal_OnPreProcessInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                                    mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    mi_sys_TaskPrepareRes_e eStatus = E_MI_SYS_TASK_PREPARE_SUCCESS;

    eStatus = _MI_SclRes_OnPreProcessInputTask(MI_VPE_SCL_YUVREAL_PASSID, pstMHALCMDQ, pstInputTask, pstBufConfig, pUsrData);

    return eStatus;
}

static mi_sys_TaskStatus_e _MI_SclYuvReal_EnqueueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                           mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;

    eStatus = _MI_SclRes_EnqueueInputTask(MI_VPE_SCL_YUVREAL_PASSID, pstMHALCMDQ, pstInputTask, pstOutputTask, pUsrData);

    return eStatus;
}

static MI_S32 _MI_SclYuvReal_BarrierInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, MI_U32 u32ChannelId, void *pUsrData)
{
    MI_S32 s32Status = MI_SUCCESS;

    s32Status = _MI_SclRes_BarrierInputTask(MI_VPE_SCL_YUVREAL_PASSID, pstMHALCMDQ, u32ChannelId, pUsrData);

    return s32Status;
}

static mi_sys_TaskStatus_e _MI_SclYuvReal_CheckInputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                               MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;

    eStatus = _MI_SclRes_CheckInputTaskStatus(MI_VPE_SCL_YUVREAL_PASSID, pstMHALCMDQ, pstInputTask, u32MillsecAfterTaskEnqueued, pUsrData);

    return eStatus;
}

static mi_sys_TaskStatus_e _MI_SclYuvReal_DequeueInputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                           void *pUsrData)
{
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;

    eStatus = _MI_SclRes_DequeueInputTask(MI_VPE_SCL_YUVREAL_PASSID, pstMHALCMDQ, pstInputTask, pUsrData);

    return eStatus;
}

static mi_sys_TaskStatus_e _MI_SclYuvReal_CheckOutputTaskStatus(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                                MI_U32 u32MillsecAfterTaskEnqueued, void *pUsrData)
{
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;

    eStatus = _MI_SclRes_CheckOutputTaskStatus(MI_VPE_SCL_YUVREAL_PASSID, pstMHALCMDQ, pstOutputTask, u32MillsecAfterTaskEnqueued, pUsrData);

    return eStatus;
}

static mi_sys_TaskStatus_e _MI_SclYuvReal_DequeueOutputTask(MHAL_CMDQ_CmdqInterface_t *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                            void *pUsrData)
{
    mi_sys_TaskStatus_e eStatus = E_MI_SYS_TASK_RUNING;

    eStatus = _MI_SclRes_DequeueOutputTask(MI_VPE_SCL_YUVREAL_PASSID, pstMHALCMDQ, pstOutputTask, pUsrData);

    return eStatus;
}

mi_sys_PassSkipMode_e _MI_SclYuvReal_CheckPassSkipMode(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32ChannelId, void *pUsrData)
{
    mi_sys_PassSkipMode_e eSkipMode = E_MI_SYS_PASS_SKIP_NONE;

    eSkipMode = _MI_SclRes_CheckPassSkipMode(MI_VPE_SCL_YUVREAL_PASSID, hDrvHandle, u32ChannelId, pUsrData);

    return eSkipMode;
}

MI_S32 _MI_SclYuvReal_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                                   mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = _MI_SclRes_OnGetInputPortBindCapability(MI_VPE_SCL_YUVREAL_PASSID, hDrvHandle, pstChnCurInputPort, pstChnPeerOutputPort, pstPortBindCaps, pUsrData);

    return s32Ret;
}

MI_U32 _MI_SclYuvReal_OnGetPassInputPortNum(void)
{
    return 1;
}

MI_U32 _MI_SclYuvReal_GetPassOutputPortNum(void)
{
    return MI_VPE_MAX_SCL_NUM;
}

MI_U32 _MI_SclYuvReal_OnGetPassInnerBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32ChnId, MI_U32 u32PeerOutputPassId, void *pUsrData)
{
    return 0xffff;
}

MI_U32 _MI_SclYuvReal_OnGetPassInnerBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32ChnId, MI_U32 u32PeerInputPassId, void *pUsrData)
{
    return 0;
}

MI_S32 _MI_VPE_Module_onGetInterBindInputPortPassId(MI_SYS_DRV_HANDLE hDrvHandle, MI_SYS_ChnPort_t *pstChnPort, MI_U32 *u32PassId, MI_U32 *u8PortId,
                                                    void *pUsrData)
{
    if (u32PassId == NULL || u8PortId == NULL || pstChnPort == NULL)
    {
        DBG_ERR(6402, "pass %p, u32PassId %p pstChnPort %p\n", u32PassId, u8PortId, pstChnPort);
        return MI_ERR_VPE_ILLEGAL_PARAM;
    }

    if (pstChnPort->u32PortId == 0)
    {
        *u32PassId = MI_VPE_SCL_REAL_PASSID;
        *u8PortId = 0;
    }
    else if (pstChnPort->u32PortId == 1)
    {
        *u32PassId = MI_VPE_SCL_FRAME_PASSID;
        *u8PortId = 1;
    }
    else if (pstChnPort->u32PortId == 2)
    {
        *u32PassId = MI_VPE_SCL_YUVREAL_PASSID;
        *u8PortId = 0;
    }

    return MI_SUCCESS;
}

MI_S32 _MI_VPE_ModuleonGetInterBindOutputPortPassId(MI_SYS_DRV_HANDLE hDrvHandle, MI_SYS_ChnPort_t *pstChnPort, MI_U32 *u32PassId, MI_U32 *u8PortId,
                                                    void *pUsrData)
{
    MI_VPE_PortRes_t *pstPortRest = NULL;

    if (u32PassId == NULL || u8PortId == NULL || pstChnPort == NULL)
    {
        DBG_ERR(6430, "pass %p, u32PassId %p pstChnPort %p\n", u32PassId, u8PortId, pstChnPort);
        return MI_ERR_VPE_ILLEGAL_PARAM;
    }

    if (pstChnPort->eModId != E_MI_MODULE_ID_VPE || pstChnPort->u32ChnId >= MI_VPE_MAX_CHN_NUM
        || _stModRes.stDevRes.astChnRes[pstChnPort->u32ChnId].bCreated != TRUE || pstChnPort->u32PortId >= MI_VPE_MAX_PASS_PORT_NUM)
    {
        DBG_WRN(6436, "MODEID %d, not for vpe %d\n", pstChnPort->eModId, E_MI_MODULE_ID_VPE);
        DBG_WRN(6437, "chn %d, not create \n", pstChnPort->u32ChnId);
        *u32PassId = 0;
        *u8PortId = pstChnPort->u32PortId;
        return MI_ERR_VPE_ILLEGAL_PARAM;
    }
    pstPortRest = &_stModRes.stDevRes.astChnRes[pstChnPort->u32ChnId].stPortRes[pstChnPort->u32PortId];
    *u32PassId = pstPortRest->u8PassId;
    *u8PortId = pstPortRest->u8PassPortId;

    return MI_SUCCESS;
}

MI_S32 _MI_VPE_ConfigSramBuf(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32DevId, MI_BOOL *pbNeedSram, MI_U32 *pu32SramSize, MI_BOOL *pUsePreDevBuf)
{
    MI_VPE_DevRes_t *pstDev = &_stModRes.stDevRes;

    *pbNeedSram = pstDev->bNeedSram;
    *pUsePreDevBuf = pstDev->bUsePreDevSram;
    *pu32SramSize = pstDev->u32AllocSramSize;
    DBG_INFO(6458, "needsram %d, use predevbuf %d, alloc size %d \n", *pbNeedSram, *pUsePreDevBuf, *pu32SramSize);

    return MI_SUCCESS;
}

MI_BOOL _MI_VPE_AllowPreemptionSram(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32DevId)
{
    return FALSE;
}

MI_BOOL _MI_VPE_AllowMoveableSram(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 u32DevId)
{
    return FALSE;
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
        .OnUnBindInputPortPost = _MI_SclReal_OnUnBindInputPort,
        .OnBindOutputPort = _MI_SclReal_OnBindOutputPort,
        .OnUnBindOutputPortPost = _MI_SclReal_OnUnBindOutputPort,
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
        .NeedIndividualWorkThread = _MI_SclRes_NeedIndividualWorkThread,
        .CheckPassSkipMode = _MI_SclFrame_CheckPassSkipMode,
        .OnGetInputPortBindCapability = _MI_SclFrame_OnGetInputPortBindCapability,
        .OnGetOutputPortBindCapability = _MI_SclRes_OnGetOutputPortBindCapability,
        .OnBindInputPort = _MI_SclRes_OnBindInputPort,
        .OnUnBindInputPort = _MI_SclRes_OnUnBindInputPort,
        .OnBindOutputPort = _MI_SclRes_OnBindOutputPort,
        .OnUnBindOutputPort = _MI_SclRes_OnUnBindOutputPort,
        .OnGetPassInputPortNum = _MI_SclFrame_OnGetPassInputPortNum,
        .OnGetPassOutputPortNum = _MI_SclFrame_GetPassOutputPortNum,
        .OnGetPassInnerBindInputPort = _MI_SclFrame_OnGetPassInnerBindInputPort,
        .OnGetPassInnerBindOutputPort = _MI_SclFrame_OnGetPassInnerBindOutputPort,
    },
    {
        .OnPreProcessInputTask = _MI_SclYuvReal_OnPreProcessInputTask,
        .EnqueueInputTask = _MI_SclYuvReal_EnqueueInputTask,
        .BarrierInputTask = _MI_SclYuvReal_BarrierInputTask,
        .CheckInputTaskStatus = _MI_SclYuvReal_CheckInputTaskStatus,
        .DequeueInputTask = _MI_SclYuvReal_DequeueInputTask,
        .CheckOutputTaskStatus = _MI_SclYuvReal_CheckOutputTaskStatus,
        .DequeueOutputTask = _MI_SclYuvReal_DequeueOutputTask,
        .NeedIndividualWorkThread = _MI_SclRes_NeedIndividualWorkThread,
        .CheckPassSkipMode = _MI_SclYuvReal_CheckPassSkipMode,
        .OnGetInputPortBindCapability = _MI_SclYuvReal_OnGetInputPortBindCapability,
        .OnGetOutputPortBindCapability = _MI_SclRes_OnGetOutputPortBindCapability,
        .OnBindInputPort = _MI_SclRes_OnBindInputPort,
        .OnUnBindInputPort = _MI_SclRes_OnUnBindInputPort,
        .OnBindOutputPort = _MI_SclRes_OnBindOutputPort,
        .OnUnBindOutputPort = _MI_SclRes_OnUnBindOutputPort,
        .OnGetPassInputPortNum = _MI_SclYuvReal_OnGetPassInputPortNum,
        .OnGetPassOutputPortNum = _MI_SclYuvReal_GetPassOutputPortNum,
        .OnGetPassInnerBindInputPort = _MI_SclYuvReal_OnGetPassInnerBindInputPort,
        .OnGetPassInnerBindOutputPort = _MI_SclYuvReal_OnGetPassInnerBindOutputPort,
    },
};

static MI_S32 _MI_VPE_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 i = 0;
    MI_VPE_DevRes_t *pstDev = &_stModRes.stDevRes;

    MI_SYS_BUG_ON(6580, handle.OnPrintOut == NULL);
    if (u32DevId >= MI_VPE_MAX_DEV_NUM)
    {
        return MI_ERR_VPE_NOT_SUPPORT;
    }

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump VPE DEV info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%9s%11s%7s%10s%6s%16s\n", "DevID", "InitCnt", "CreChnNum", "Point", "scllevel", "chip", "cmdq(0,1,2,3)");
    handle.OnPrintOut(handle, "%7d", u32DevId);
    handle.OnPrintOut(handle, "%9d", pstDev->u8InitCnt);
    handle.OnPrintOut(handle, "%11d", pstDev->u8CreateChnlNum);
    handle.OnPrintOut(handle, "%7d", pstDev->u32PointLine);
    handle.OnPrintOut(handle, "%10d", pstDev->stDevDbgAttr.eSclLevelMode == E_MHAL_SCL_OUTPUT_MODE_SCALING_2LEVEL_MODE ? 2 :
        pstDev->stDevDbgAttr.eSclLevelMode == E_MHAL_SCL_OUTPUT_MODE_SCALING_1LEVEL_NONE_MODE ? 1 : 0xff);
    handle.OnPrintOut(handle, "%6d", pstDev->eCurrChipIdx);
    handle.OnPrintOut(handle, "%p,%p,%p,%p\n", pstDev->astChnRes[0].stSclRealPassRes.stSclRes.pstCmdQInf, pstDev->astChnRes[0].stLdcPassRes.pstCmdQInf,
        pstDev->astChnRes[0].stSclFramePassRes.stSclRes.pstCmdQInf, pstDev->astChnRes[0].stSclYuvRealRes.stSclRes.pstCmdQInf);

    {
        MI_VPE_IsrAttr_t *pIsrAttr[MI_VPE_MAX_PASS_NUM];
        MI_S8 s8IsrName[MI_VPE_MAX_PASS_NUM][16] = {"MainScl", "SubScl", "Isp", "YUVReal"};

        handle.OnPrintOut(handle, "\r\n %7s%9s%4s%7s%5s%10s%14s%9s%19s\n", "DevID", "IrqName", "En", "Mode", "num", "VsyncCnt", "FrameDoneCnt", "DropCnt",
            "LowLatencyIsrCnt");
        pIsrAttr[0] = &pstDev->stSclRealIsr;
        pIsrAttr[1] = &pstDev->stSclRdmaIsr;
        pIsrAttr[2] = &pstDev->stIspIsr;
        pIsrAttr[3] = &pstDev->stSclYuvRealIsr;
        for (i = 0; i < MI_VPE_MAX_PASS_NUM; i++)
        {
            handle.OnPrintOut(handle, "%7d", u32DevId);
            handle.OnPrintOut(handle, "%9s", s8IsrName[i]);
            handle.OnPrintOut(handle, "%4d", pIsrAttr[i]->bEnIrq);
            handle.OnPrintOut(handle, "%4s%3x", "0x", pIsrAttr[i]->u32IrqEnMode);
            handle.OnPrintOut(handle, "%5d", pIsrAttr[i]->u32IrqNum);
            handle.OnPrintOut(handle, "%10d", pIsrAttr[i]->u32VsyncCnt);
            handle.OnPrintOut(handle, "%14d", pIsrAttr[i]->u32FrameDoneCnt);
            handle.OnPrintOut(handle, "%9d", pIsrAttr[i]->u32FrameDropCnt);
            handle.OnPrintOut(handle, "%7d,%5d,%5d\n", pIsrAttr[i]->u32LowLatencyIsrCnt[0], pIsrAttr[i]->u32LowLatencyIsrCnt[1], pIsrAttr[i]->u32LowLatencyIsrCnt[2]);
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
    MI_S8 s8Pixel[MI_VPE_MAX_CHN_NUM * MI_VPE_MAX_PASS_NUM][20] = {{0}};
    MI_U8 u8PassId = 0;

    MI_SYS_BUG_ON(6636, handle.OnPrintOut == NULL);

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump VPE CHN info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%8s%11s%8s%13s%10s%9s%21s\n", "ChnId", "status", "MaxWH", "bEnLdc", "ChnPortMode", "SensorId", "RunMode", "Crop");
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
            handle.OnPrintOut(handle, "%13x", pstChnInfo->stChnnAttr.u32ChnPortMode);
            handle.OnPrintOut(handle, "%10d", pstChnInfo->stChnnAttr.u32SensorBindMask);
            handle.OnPrintOut(handle, "%9s", pstChnInfo->stChnnAttr.eRunningMode == E_MI_VPE_RUN_INVALID ? "Invalid" :
                pstChnInfo->stChnnAttr.eRunningMode == E_MI_VPE_RUN_DVR_MODE ? "DVR" :
                pstChnInfo->stChnnAttr.eRunningMode == E_MI_VPE_RUN_CAM_TOP_MODE ? "CAM_TOP" :
                pstChnInfo->stChnnAttr.eRunningMode == E_MI_VPE_RUN_CAM_BOTTOM_MODE ? "CAM_BOT" :
                pstChnInfo->stChnnAttr.eRunningMode == E_MI_VPE_RUN_CAM_MODE ? "CAM_FRA" :
                pstChnInfo->stChnnAttr.eRunningMode == E_MI_VPE_RUN_REALTIME_TOP_MODE ? "Real_TOP" :
                pstChnInfo->stChnnAttr.eRunningMode == E_MI_VPE_RUN_REALTIME_BOTTOM_MODE ? "Real_BOT" :
                pstChnInfo->stChnnAttr.eRunningMode == E_MI_VPE_RUN_REALTIME_MODE ? "RealTime" :
                pstChnInfo->stChnnAttr.eRunningMode == E_MI_VPE_RUNNING_MODE_MAX ? "MAX" : "ERROR");
            handle.OnPrintOut(handle, "(%4d,%4d,%4d,%4d)\n", pstChnInfo->stRealHWCrop.u16X, pstChnInfo->stRealHWCrop.u16Y, pstChnInfo->stRealHWCrop.u16Width,
                pstChnInfo->stRealHWCrop.u16Height);
        }
    }

    handle.OnPrintOut(handle, "\r\n%7s%5s%12s%10s%7s%11s%13s%11s\n", "ChnId", "Rot", "bMirr/flip", "Gradient", "ActEn", "3DNRLevel", "mhalHdrMode", "miHdrMode");
    for (u32ChnId = 0; u32ChnId < MI_VPE_MAX_CHN_NUM; u32ChnId++)
    {
        pstChnInfo = &_stModRes.stDevRes.astChnRes[u32ChnId];
        if (pstChnInfo->bCreated == TRUE)
        {
            handle.OnPrintOut(handle, "%7d", u32ChnId);
            handle.OnPrintOut(handle, "%5d", pstChnInfo->eRealRotationType);
            handle.OnPrintOut(handle, "(%4d,%5d)", pstChnInfo->stMutexChnnPara.bMirror, pstChnInfo->stMutexChnnPara.bFlip);
            handle.OnPrintOut(handle, "%10d", pstChnInfo->u32Gardient);
            handle.OnPrintOut(handle, "%7d", pstChnInfo->stSclRealPassRes.bActEn);
            handle.OnPrintOut(handle, "%11d", pstChnInfo->stRealIspInputCfg.u323DNRLevel);
            handle.OnPrintOut(handle, "%13d", pstChnInfo->stRealIspInputCfg.eHDRMode);
            handle.OnPrintOut(handle, "%11d\n", pstChnInfo->stMutexChnnPara.eHDRType);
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
                    handle.OnPrintOut(handle, "%12x", pstChnInfo->stSclRealPassRes.stSclRes.u32SclOutPutMode);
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
                    MI_VPE_SclPassRes_t *pstPassRes = u8PassId == MI_VPE_SCL_FRAME_PASSID ? &pstChnInfo->stSclFramePassRes : &pstChnInfo->stSclYuvRealRes;

                    handle.OnPrintOut(handle, "%7d", u32ChnId);
                    handle.OnPrintOut(handle, "%8d", u8PassId);
                    handle.OnPrintOut(handle, "%7d", pstPassRes->stSclRes.bUsed);
                    handle.OnPrintOut(handle, "(%4dx%4d)", pstPassRes->stRealSrcWin.u16Width, pstPassRes->stRealSrcWin.u16Height);
                    TRANS_PIXEL_TOSTRING(pstPassRes->stRealSrcWin.ePixelFormat, s8Pixel[u32ChnId * 3 + u8PassId]);
                    handle.OnPrintOut(handle, "%10s", s8Pixel[u32ChnId * 3 + u8PassId]);
                    handle.OnPrintOut(handle, "%10d", pstPassRes->stRealSrcWin.u32Stride[0]);
                    handle.OnPrintOut(handle, "%12x", pstPassRes->stSclRes.u32SclOutPutMode);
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
                                                         u8PassId == MI_VPE_SCL_FRAME_PASSID ? &pstChnInfo->stSclFramePassRes.stPassDebugInfo :
                                                         &pstChnInfo->stSclYuvRealRes.stPassDebugInfo;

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
    MI_VPE_PortInfo_t *pstPortInfo = NULL;
    MI_VPE_PortDebugInfo_t *pstPortDebugInfo = NULL;
    MI_VPE_ChnRes_t *pstChnInfo = NULL;
    MI_BOOL bHaveLdcUse = FALSE;
    MI_S8 s8Pixel[MI_VPE_MAX_PASS_PORT_NUM][20] = {{0}};

    MI_SYS_BUG_ON(6770, handle.OnPrintOut == NULL);

    handle.OnPrintOut(handle, "\r\n-------------------------- start dump VPE OUTPUT PORT info -----------------------\n");
    handle.OnPrintOut(handle, "%7s%8s%8s%10s%8s%11s%12s%19s%9s%9s%11s%11s%8s%8s%9s%11s%5s\n", "ChnId", "PortId", "passid", "bindtype", "Enable", "Pixel", "bMirr/flip",
        "PortCrop", "OutputW", "OutputH", "Histogram", "MatchLine", "Stride", "GetCnt", "FailCnt", "FinishCnt", "fps");
    for (u32ChnId = 0; u32ChnId < MI_VPE_MAX_CHN_NUM; u32ChnId++)
    {
        pstChnInfo = &_stModRes.stDevRes.astChnRes[u32ChnId];
        for (u32OutPortId = 0; u32OutPortId < MI_VPE_MAX_PASS_PORT_NUM; u32OutPortId++)
        {
            pstPortRes = &pstChnInfo->stPortRes[u32OutPortId];
            if (pstChnInfo->bCreated == TRUE && ((u32OutPortId == MI_VPE_SCLREALPASS_ISPPORTID || u32OutPortId == MI_VPE_SCLREALPASS_IRPORTID)
                                                 || pstPortRes->u8MhalSclId < MI_VPE_MAX_SCL_NUM))
            {
                if (pstChnInfo->stLdcPassRes.bLdcCreat == TRUE)
                {
                    bHaveLdcUse = TRUE;
                }
                pstPortDebugInfo = pstPortRes->u8PassId == MI_VPE_SCL_REAL_PASSID ? &pstChnInfo->stSclRealPassRes.stPortDebugInfo[pstPortRes->u8PassPortId] :
                                   pstPortRes->u8PassId == MI_VPE_LDC_PASSID ? &pstChnInfo->stLdcPassRes.stPortDebugInfo :
                                   pstPortRes->u8PassId == MI_VPE_SCL_FRAME_PASSID ? &pstChnInfo->stSclFramePassRes.stPortDebugInfo[pstPortRes->u8PassPortId] :
                                   &pstChnInfo->stSclYuvRealRes.stPortDebugInfo[pstPortRes->u8PassPortId];
                pstPortInfo = u32OutPortId == MI_VPE_SCLREALPASS_ISPPORTID ? &pstChnInfo->stSclRealPassRes.stIspPortRes :
                              u32OutPortId == MI_VPE_SCLREALPASS_IRPORTID ? &pstChnInfo->stSclRealPassRes.stIrPortRes :
                              &pstChnInfo->stSclRealPassRes.stVirPortRes;
                handle.OnPrintOut(handle, "%7d", u32ChnId);
                handle.OnPrintOut(handle, "%8d", u32OutPortId);
                handle.OnPrintOut(handle, "%8d", pstPortRes->u8PassId);
                if (u32OutPortId == MI_VPE_SCLREALPASS_ISPPORTID || u32OutPortId == MI_VPE_SCLREALPASS_IRPORTID)
                {
                    handle.OnPrintOut(handle, "%16d", pstPortInfo->bEnable);
                    TRANS_PIXEL_TOSTRING(pstPortInfo->ePixelFormat, s8Pixel[4]);
                    handle.OnPrintOut(handle, "%11s", s8Pixel[4]);
                    handle.OnPrintOut(handle, "%40d", pstPortInfo->stPortSize.u16Width);
                    handle.OnPrintOut(handle, "%9d", pstPortInfo->stPortSize.u16Height);
                    handle.OnPrintOut(handle, "%11d", pstChnInfo->u32QpHistogram[3]);
                }
                else
                {
                    _MI_VPE_GetSclResForMiPort(u32ChnId, u32OutPortId, &pstSclPortInfo);
                    handle.OnPrintOut(handle, "%8s", pstSclPortInfo->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_REALTIME ? "Real" :
                        pstSclPortInfo->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_HW_RING ? "Ring" :
                        pstSclPortInfo->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_FRAME_BASE ? "Frame" :
                        pstSclPortInfo->stBindSetting.u32BindMode == E_MI_SYS_BIND_TYPE_HW_AUTOSYNC ? "HWASYNC" : "ERROR");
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
                handle.OnPrintOut(handle, "%11d", (u32OutPortId == MI_VPE_SCLREALPASS_ISPPORTID || u32OutPortId == MI_VPE_SCLREALPASS_IRPORTID) ? 0 :
                    pstSclPortInfo->u16RealMatchLine);
                handle.OnPrintOut(handle, "%8d", pstPortDebugInfo->u32OutbufStride);
                handle.OnPrintOut(handle, "%8llu", pstPortDebugInfo->u64GetOutputBufferCnt);
                handle.OnPrintOut(handle, "%9llu", pstPortDebugInfo->u64GetOutputBuffFailCnt);
                handle.OnPrintOut(handle, "%9llu", pstPortDebugInfo->u64FinishOutputBufferCnt);
                handle.OnPrintOut(handle, "%6d.%02d\n", pstPortDebugInfo->u8PortFps, pstPortDebugInfo->u8FloatFps);
            }
        }
    }
    handle.OnPrintOut(handle, "-------------------------- End dump VPE OUTPUT PORT info -------------------------\n");
    if (bHaveLdcUse == TRUE)
    {
        mi_ldc_ShowProcfs(handle, u32DevId, pUsrData);
    }

    return s32Ret;
}

static MI_S32 _MI_VPE_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_SYS_BUG_ON(6852, handle.OnPrintOut == NULL);

    handle.OnPrintOut(handle, "\r\n debugmutex       [/];\n");
    handle.OnPrintOut(handle, "\r\n setprecrop       [chnid, portid, X, Y, Width, Height];\n");
    handle.OnPrintOut(handle, "\r\n stopchnl         [chnid, ON/OFF];\n");
    handle.OnPrintOut(handle, "\r\n dumptaskfile     [chnid, Passid, Cnt, /path/, bOnlyDumpResChange, bdumpport];\n");
    handle.OnPrintOut(handle, "\r\n setatom          [passid AtomValue];\n");
    handle.OnPrintOut(handle, "\r\n setmirrorflip    [chnid, portid, bmirror, bflip];\n");
    handle.OnPrintOut(handle, "\r\n clearbuf         [chnid, passid portid bClearInput, bclearoutput, bcleardonebuff];\n");
    handle.OnPrintOut(handle, "\r\n debuglv          [level](1:isp api,2:flow,4:check irq done) \n");
    handle.OnPrintOut(handle, "                      [chnid][passid][level] (1:check buffer,2:check loop,4:check frame pts,8:check fence done,16:check func time,32:check sidebandmsg)\n");
    handle.OnPrintOut(handle, "\r\n enableport       [chnid, portid, bEn];\n");
    handle.OnPrintOut(handle, "\r\n skipframe        [chnid, skipnum];\n");
    handle.OnPrintOut(handle, "\r\n protectport      [chnid passid portid clientid ben];\n");
    handle.OnPrintOut(handle, "                      clientid:isp:0x23, LDC:0x0e, scl(0,1,2):0x19, 0x1c, 0x1d\n");
    handle.OnPrintOut(handle, "\r\n previewpanel     [chnid passid portid ben];\n");
    handle.OnPrintOut(handle, "\r\n dumptablebin     [chnid viewid /path/];\n");
    handle.OnPrintOut(handle, "\t\n bindebug         [chnid] view blk mode] (mode: 0: close, 1: pass mode, 2: skip mode)\n");
    handle.OnPrintOut(handle, "\r\n clearbindq       [chnid passid bclear];\n");
    handle.OnPrintOut(handle, "\r\n fpsth            [chnid passid portid fpsint fpsfloat];\n");
    handle.OnPrintOut(handle, "\r\n depth            [chnid passid portid userdepth totaldepth];\n");
    handle.OnPrintOut(handle, "\r\n passirqmode      [passid IrqMode];\n");

    return MI_SUCCESS;
}

MI_S32 _MI_VPE_DebugMutexInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VPE_CHANNEL VpeChn = 0;
    MI_VPE_ChnRes_t *pstChnInfo = NULL;

    MI_SYS_BUG_ON(6886, handle.OnPrintOut == NULL);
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

    MI_SYS_BUG_ON(6918, pstDevInfo->u32MagicNumber != __MI_VPE_DEV_MAGIC__);
    MI_SYS_BUG_ON(6919, handle.OnPrintOut == NULL);
    if (argc >= 7)
    {
        VpeChn = (MI_U8)CamOsStrtoul((char *)argv[1], NULL, 10);
        VpePort = (MI_U8)CamOsStrtoul((char *)argv[2], NULL, 10);
        VpePreCrop.u16X = CamOsStrtoul((char *)argv[3], NULL, 10);
        VpePreCrop.u16Y = CamOsStrtoul((char *)argv[4], NULL, 10);
        VpePreCrop.u16Width = CamOsStrtoul((char *)argv[5], NULL, 10);
        VpePreCrop.u16Height = CamOsStrtoul((char *)argv[6], NULL, 10);
        if (VpeChn < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeChn].bCreated == TRUE && VpePort < MI_VPE_MAX_PASS_PORT_NUM)
        {
            pstVpeChnRest = &_stModRes.stDevRes.astChnRes[VpeChn];
            pstPortInfo = &pstVpeChnRest->stPortRes[VpePort];
            if (pstPortInfo->u8MhalSclId >= MI_VPE_MAX_SCL_NUM)
            {
                handle.OnPrintOut(handle, "portID[%d] is not Supported.\n", VpePort);
                return s32Ret;
            }
            if (pstPortInfo->bEnable == TRUE)
            {
                MHalVpeSclPreCropConfig_t stSclPreCrop;
                MI_VPE_SclRes_t *pstSclRest = pstPortInfo->u8PassId == MI_VPE_SCL_REAL_PASSID ? &pstVpeChnRest->stSclRealPassRes.stSclRes :
                                              pstPortInfo->u8PassId == MI_VPE_SCL_FRAME_PASSID ? &pstVpeChnRest->stSclFramePassRes.stSclRes :
                                              &pstVpeChnRest->stSclYuvRealRes.stSclRes;

                stSclPreCrop.enPort = pstPortInfo->u8MhalSclId;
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

    MI_SYS_BUG_ON(6996, pstDevInfo->u32MagicNumber != __MI_VPE_DEV_MAGIC__);
    MI_SYS_BUG_ON(6997, handle.OnPrintOut == NULL);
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

    MI_SYS_BUG_ON(7041, pstDevInfo->u32MagicNumber != __MI_VPE_DEV_MAGIC__);
    MI_SYS_BUG_ON(7042, handle.OnPrintOut == NULL);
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
                               u8PassId == MI_VPE_SCL_FRAME_PASSID ? &pstChnInfo->stSclFramePassRes.stPassDebugInfo :
                               &pstChnInfo->stSclYuvRealRes.stPassDebugInfo;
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
            handle.OnPrintOut(handle, "ChanID %d pass %d u16DumpTaskFileNum %d filepath %s \r\n", VpeChn, u8PassId, u16DumpTaskFileNum, pstChnInfo->s8FilePath);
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

    MI_SYS_BUG_ON(7130, pstDevRes->u32MagicNumber != __MI_VPE_DEV_MAGIC__);
    MI_SYS_BUG_ON(7131, handle.OnPrintOut == NULL);
    if (argc >= 3)
    {
        u8Passid = CamOsStrtoul((char *)argv[1], NULL, 10);
        if (u8Passid >= MI_VPE_MAX_PASS_NUM)
        {
            DBG_ERR(7143, "argv1 passid %d > maxpasscnt %d \n", u8Passid, MI_VPE_MAX_PASS_NUM);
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

    MI_SYS_BUG_ON(7166, pstDevInfo->u32MagicNumber != __MI_VPE_DEV_MAGIC__);
    MI_SYS_BUG_ON(7167, handle.OnPrintOut == NULL);
    if (argc >= 5)
    {
        VpeChn = (MI_U8)CamOsStrtoul((char *)argv[1], NULL, 10);
        VpePort = (MI_U8)CamOsStrtoul((char *)argv[2], NULL, 10);
        bMirror = CamOsStrtoul((char *)argv[3], NULL, 10);
        bFlip = CamOsStrtoul((char *)argv[4], NULL, 10);
        if (VpeChn < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeChn].bCreated == TRUE && VpePort < MI_VPE_MAX_PASS_PORT_NUM)
        {
            pstChnInfo = &_stModRes.stDevRes.astChnRes[VpeChn];
            pstPortInfo = &pstChnInfo->stPortRes[VpePort];
            if (pstPortInfo->u8MhalSclId >= MI_VPE_MAX_SCL_NUM)
            {
                handle.OnPrintOut(handle, "portID[%d] is not Supported.\n", VpePort);
                return s32Ret;
            }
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
    MI_BOOL bClearDoneBuf = FALSE;
    MI_VPE_CHANNEL VpeChn = 0;
    MI_U8 u8Passid = 0;
    MI_U8 u8PortId = 0;
    MI_VPE_DevRes_t *pstDevRes = (MI_VPE_DevRes_t *)pUsrData;
    MI_VPE_ChnRes_t *pstChnInfo = NULL;

    MI_SYS_BUG_ON(7233, pstDevRes->u32MagicNumber != __MI_VPE_DEV_MAGIC__);
    MI_SYS_BUG_ON(7234, handle.OnPrintOut == NULL);
    if (argc >= 7)
    {
        if (VpeChn < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeChn].bCreated != TRUE)
        {
            handle.OnPrintOut(handle, "channelID[%d] is not Supported or not Create.\n", VpeChn);
            return s32Ret;
        }
        pstChnInfo = &_stModRes.stDevRes.astChnRes[VpeChn];
        VpeChn = (MI_U8)CamOsStrtoul((char *)argv[1], NULL, 10);
        u8Passid = CamOsStrtoul((char *)argv[2], NULL, 10);
        u8PortId = CamOsStrtoul((char *)argv[3], NULL, 10);
        bClearInpuBuf = CamOsStrtoul((char *)argv[4], NULL, 10);
        bClearOutpuBuf = CamOsStrtoul((char *)argv[5], NULL, 10);
        bClearDoneBuf = CamOsStrtoul((char *)argv[6], NULL, 10);
        if (u8Passid == MI_VPE_SCL_REAL_PASSID && u8PortId < MI_VPE_MAX_PASS_PORT_NUM)
        {
            pstChnInfo->stSclRealPassRes.stPassDebugInfo.bClearInputBuffer = bClearInpuBuf;
            pstChnInfo->stSclRealPassRes.stPassDebugInfo.bClearDoneBuffer = bClearDoneBuf;
        }
        else if (u8Passid == MI_VPE_LDC_PASSID)
        {
            pstChnInfo->stLdcPassRes.stPassDebugInfo.bClearInputBuffer = bClearInpuBuf;
            pstChnInfo->stLdcPassRes.stPassDebugInfo.bClearDoneBuffer = bClearDoneBuf;
            u8PortId = 0;
        }
        else if (u8Passid == MI_VPE_SCL_FRAME_PASSID && u8PortId < MI_VPE_MAX_SCL_NUM)
        {
            pstChnInfo->stSclFramePassRes.stPassDebugInfo.bClearInputBuffer = bClearInpuBuf;
            pstChnInfo->stSclFramePassRes.stPassDebugInfo.bClearDoneBuffer = bClearDoneBuf;
        }
        else if (u8Passid == MI_VPE_SCL_YUVREAL_PASSID && u8PortId < MI_VPE_MAX_SCL_NUM)
        {
            pstChnInfo->stSclYuvRealRes.stPassDebugInfo.bClearInputBuffer = bClearInpuBuf;
            pstChnInfo->stSclYuvRealRes.stPassDebugInfo.bClearDoneBuffer = bClearDoneBuf;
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

    MI_SYS_BUG_ON(7301, pstDevInfo->u32MagicNumber != __MI_VPE_DEV_MAGIC__);
    MI_SYS_BUG_ON(7302, handle.OnPrintOut == NULL);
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
        else if (u8Passid == MI_VPE_SCL_YUVREAL_PASSID)
        {
            pstChnInfo->stSclYuvRealRes.stPassDebugInfo.u32Dbglev = logLv;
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
        pstDevInfo->stDevDbgAttr.u32Dbglev = CamOsStrtoul((char *)argv[1], NULL, 10);
        handle.OnPrintOut(handle, "Set Dev Dbg level %u \r\n", pstDevInfo->stDevDbgAttr.u32Dbglev);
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
    MI_VPE_ChnRes_t *pstChnInfo = NULL;
    MI_VPE_PortRes_t *pstPortInfo = NULL;

    MI_SYS_BUG_ON(7372, pstDevInfo->u32MagicNumber != __MI_VPE_DEV_MAGIC__);
    MI_SYS_BUG_ON(7373, handle.OnPrintOut == NULL);
    if (argc >= 4)
    {
        VpeChn = (MI_U8)CamOsStrtoul((char *)argv[1], NULL, 10);
        VpePort = (MI_U8)CamOsStrtoul((char *)argv[2], NULL, 10);
        u16Enable = CamOsStrtoul((char *)argv[3], NULL, 10);
        if (VpeChn < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeChn].bCreated == TRUE && VpePort < MI_VPE_MAX_PASS_PORT_NUM)
        {
            pstChnInfo = &_stModRes.stDevRes.astChnRes[VpeChn];
            pstPortInfo = &pstChnInfo->stPortRes[VpePort];
            if (pstPortInfo->u8MhalSclId >= MI_VPE_MAX_SCL_NUM)
            {
                handle.OnPrintOut(handle, "portID[%d] is not Supported.\n", VpePort);
                return s32Ret;
            }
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

    MI_SYS_BUG_ON(7420, pstDevInfo->u32MagicNumber != __MI_VPE_DEV_MAGIC__);
    MI_SYS_BUG_ON(7421, handle.OnPrintOut == NULL);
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

    MI_SYS_BUG_ON(7457, pstDevInfo->u32MagicNumber != __MI_VPE_DEV_MAGIC__);
    MI_SYS_BUG_ON(7458, handle.OnPrintOut == NULL);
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
        else if (u8PassId == MI_VPE_SCL_YUVREAL_PASSID && u8PortId < MI_VPE_MAX_SCL_NUM)
        {
            strcpy(pstChnInfo->stSclYuvRealRes.stPortDebugInfo[u8PortId].sIPClientId, (char *)argv[4]);
            pstChnInfo->stSclYuvRealRes.stPortDebugInfo[u8PortId].bProcSetProtect = bProtect;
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

MI_S32 _MI_VPE_ProcLdcBinDeBug(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    return mi_Ldc_ProcLdcBinDebug(handle, u32DevId, argc, argv, pUsrData);
}

MI_S32 _MI_VPE_ProcClearBindQ(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VPE_CHANNEL VpeChn = 0;
    MI_U8 u8Passid = 0;
    MI_VPE_ChnRes_t *pstChnInfo = NULL;
    MI_BOOL bClearBindQ = FALSE;

    MI_SYS_BUG_ON(7588, handle.OnPrintOut == NULL);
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
            else if (u8Passid == MI_VPE_SCL_YUVREAL_PASSID)
            {
                pstChnInfo->stSclYuvRealRes.stPassDebugInfo.bClearBindQ = bClearBindQ;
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

    MI_SYS_BUG_ON(7640, handle.OnPrintOut == NULL);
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
            if (u8Passid == MI_VPE_SCL_REAL_PASSID && u8PortId < MI_VPE_MAX_PASS_PORT_NUM)
            {
                pstChnInfo->stSclRealPassRes.stPortDebugInfo[u8PortId].u8FpsTh = u8FpsTh;
                pstChnInfo->stSclRealPassRes.stPortDebugInfo[u8PortId].u16FpsFloatTh = u16FpsFloatTh;
            }
            else if (u8Passid == MI_VPE_LDC_PASSID)
            {
                pstChnInfo->stLdcPassRes.stPortDebugInfo.u8FpsTh = u8FpsTh;
                pstChnInfo->stLdcPassRes.stPortDebugInfo.u16FpsFloatTh = u16FpsFloatTh;
            }
            else if (u8Passid == MI_VPE_SCL_FRAME_PASSID && u8PortId < MI_VPE_MAX_SCL_NUM)
            {
                pstChnInfo->stSclFramePassRes.stPortDebugInfo[u8PortId].u8FpsTh = u8FpsTh;
                pstChnInfo->stSclFramePassRes.stPortDebugInfo[u8PortId].u16FpsFloatTh = u16FpsFloatTh;
            }
            else if (u8Passid == MI_VPE_SCL_YUVREAL_PASSID && u8PortId < MI_VPE_MAX_SCL_NUM)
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
    MI_SYS_BUG_ON(7699, handle.OnPrintOut == NULL);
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

MI_S32 _MI_VPE_DebugPortZoom(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_ERR_VPE_NOT_SUPPORT;
    MI_VPE_CHANNEL VpeChn = 0;
    MI_VPE_PORT VpePort = 0;
    MI_BOOL bStart = FALSE;
    MI_VPE_DevRes_t *pstDevInfo = (MI_VPE_DevRes_t *)pUsrData;
    MI_U32 u32FromEntry = 0, u32ToEntry = 0;

    MI_SYS_BUG_ON(7742, pstDevInfo->u32MagicNumber != __MI_VPE_DEV_MAGIC__);
    MI_SYS_BUG_ON(7743, handle.OnPrintOut == NULL);
    if (argc >= 6)
    {
        VpeChn = CamOsStrtoul((char *)argv[1], NULL, 10);
        VpePort = CamOsStrtoul((char *)argv[2], NULL, 10);
        bStart = CamOsStrtoul((char *)argv[3], NULL, 10);
        u32FromEntry = CamOsStrtoul((char *)argv[4], NULL, 10);
        u32ToEntry = CamOsStrtoul((char *)argv[5], NULL, 10);
        if (VpeChn >= MI_VPE_MAX_CHN_NUM || _stModRes.stDevRes.astChnRes[VpeChn].bCreated != TRUE || VpePort >= MI_VPE_MAX_PASS_PORT_NUM)
        {
            handle.OnPrintOut(handle, "channelID[%d] PORT %d is not Supported or not Create.\n", VpeChn, VpePort);
            return s32Ret;
        }
        if (bStart == TRUE)
        {
            MI_VPE_ZoomAttr_t stZoomAttr;

            stZoomAttr.u32FromEntryIndex = u32FromEntry;
            stZoomAttr.u32ToEntryIndex = u32ToEntry;
            stZoomAttr.u32CurEntryIndex = 0;
            MI_VPE_IMPL_StartPortZoom(VpeChn, VpePort, &stZoomAttr);
        }
        else
        {
            MI_VPE_IMPL_StopPortZoom(VpeChn, VpePort);
        }
        handle.OnPrintOut(handle, "ChanID %d port %d, bZoomStart %d, fromindex %d, ToIndex %d \r\n", VpeChn, VpePort, bStart, u32FromEntry, u32ToEntry);
        s32Ret = MI_SUCCESS;
    }
    else
    {
        handle.OnPrintOut(handle, "Unsupport command count: %d.\n", argc);
        handle.OnPrintOut(handle, "VPE set port zoom, channel port bEnable\n");
    }

    return s32Ret;
}

MI_S32 _MI_VPE_DebugPassIrqMode(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_ERR_VPE_NOT_SUPPORT;
    MI_U16 u16PassId = 0;
    MI_U16 u16IrqMode = 0;
    MI_VPE_IsrAttr_t *pstSclIsrRes = NULL;
    MHalVpeSclIrq_t *pstSclIrqMode = NULL;
    MI_VPE_DevRes_t *pstDevRes = (MI_VPE_DevRes_t *)pUsrData;

    MI_SYS_BUG_ON(7796, handle.OnPrintOut == NULL);
    MI_SYS_BUG_ON(7797, pstDevRes == NULL);
    if (argc < 3)
    {
        handle.OnPrintOut(handle, "param err, not support The number of arguments is less than 3 \n");
        return s32Ret;
    }

    u16PassId = CamOsStrtoul((char *)argv[1], NULL, 10);
    switch (u16PassId)
    {
        case MI_VPE_SCL_REAL_PASSID:
            pstSclIsrRes = &pstDevRes->stSclRealIsr;
            pstSclIrqMode = &pstDevRes->stSclRealIrqMode;
            break;
        case MI_VPE_SCL_FRAME_PASSID:
            pstSclIsrRes = &pstDevRes->stSclRdmaIsr;
            pstSclIrqMode = &pstDevRes->stSclRdmaIrqMode;
            break;
        case MI_VPE_SCL_YUVREAL_PASSID:
            pstSclIsrRes = &pstDevRes->stSclYuvRealIsr;
            pstSclIrqMode = &pstDevRes->stSclYuvRealIrqMode;
            break;
        default:
            handle.OnPrintOut(handle, "param err, not support PassId[%d] \n", u16PassId);
            return s32Ret;
    }

    u16IrqMode = CamOsStrtoul((char *)argv[2], NULL, 16);
    if (u16IrqMode == 0)
    {
        handle.OnPrintOut(handle, "param err, not support IrqMode[0x%x] \n", u16IrqMode);
        return s32Ret;
    }
    handle.OnPrintOut(handle, "PassId[%d] IrqMode[0x%x] \n", u16PassId, u16IrqMode);
    pstSclIrqMode->enIrqMode = u16IrqMode;
    if (pstDevRes->bSupportIrq == TRUE)
    {
        pstSclIrqMode->u8En = TRUE;
        handle.OnPrintOut(handle, "pass%d MHalVpeSclEnableIrq irqmode 0x%x, portmode 0x%x, bEn %d \n", u16PassId, pstSclIrqMode->enIrqMode, pstSclIrqMode->enOutputPort,
            pstSclIrqMode->u8En);
        MI_VPE_EXEC_FUNC(7845, MHalVpeSclEnableIrq(pstSclIrqMode));
        pstSclIsrRes->u32IrqEnMode = u16IrqMode;
        pstSclIsrRes->bEnIrq = TRUE;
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
            DBG_ERR(7884, "running mode %d err\n", pstChnnInfo->stChnnAttr.eRunningMode);
            break;
    }
    pstChnnInfo->stRealIspInputCfg.eInput = eMhalRunMode;

    return MI_SUCCESS;
}

MI_S32 mi_vpe_earlyInitDevParam(char *cmd, char (*Param)[128])
{
    MI_U8 i = 0;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_DevDbgAttr_t *pstDevDbgAttr = &pstDevRes->stDevDbgAttr;

    if (!strcmp(cmd, "help"))
    {
        MI_COMMON_Print("\r\n encmdq        [enPass0cmdq] [enPass1cmdq] [enPass2cmdq]\n");
        MI_COMMON_Print("\r\n debuglv       [level](1:isp api,2:flow,4:check irq done, 64:zoominfo)\n");
        MI_COMMON_Print("\r\n scllevel      [levell] (1:l level,2:2level)\n");
        MI_COMMON_Print("\r\n sclrdmapixel  [pixel] 0(yuv422 yuyv)/11(yuv420sp)/10(yuv422sp)\n");
        MI_COMMON_Print("\r\n protectbuff   [buffname, clientid, bProtect]\n");
        MI_COMMON_Print("\r\n halscldbg     [level](f7/ff, ff print irq)\n");
        MI_COMMON_Print("\r\n halispdbg     [level](0/1)\n");
        MI_COMMON_Print("\r\n FBC           [off/on](0/1)\n");
        MI_COMMON_Print("\r\n inputalign    [chnid passid widthAlign heightAlign]\n");
        MI_COMMON_Print("\r\n passirqmode   [passid IrqMode]\n");
    }

    if (!strcmp(cmd, "encmdq"))
    {
        for (i = 0; i < MI_VPE_MAX_PASS_NUM; i++)
        {
            pstDevDbgAttr->bPassUseCmdq[i] = CamOsStrtoul(Param[i], NULL, 10);
            MI_COMMON_Print("pass%d, cmdq en %d \n", i, pstDevDbgAttr->bPassUseCmdq[i]);
        }
    }

    if (!strcmp(cmd, "debuglv"))
    {
        pstDevDbgAttr->u32Dbglev = CamOsStrtoul(Param[0], NULL, 10);
        MI_COMMON_Print("Set Device Debug level %d \n", pstDevDbgAttr->u32Dbglev);
    }

    if (!strcmp(cmd, "scllevel"))
    {
        if (CamOsStrtoul(Param[0], NULL, 10) == 1)
        {
            pstDevDbgAttr->eSclLevelMode = E_MHAL_SCL_OUTPUT_MODE_SCALING_1LEVEL_NONE_MODE;
        }
        else if (CamOsStrtoul(Param[0], NULL, 10) == 2)
        {
            pstDevDbgAttr->eSclLevelMode = E_MHAL_SCL_OUTPUT_MODE_SCALING_2LEVEL_MODE;
        }
        else
        {
            MI_COMMON_Print("param err, only support 1(1 level)/2(2 level) \n");
        }
        MI_COMMON_Print("Set Scl level %d \n", pstDevDbgAttr->eSclLevelMode);
    }

    if (!strcmp(cmd, "sclrdmapixel"))
    {
        if (CamOsStrtoul(Param[0], NULL, 10) == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
        {
            pstDevDbgAttr->eSclRdmaPixel = E_MI_SYS_PIXEL_FRAME_YUV422_YUYV;
        }
        else if (CamOsStrtoul(Param[0], NULL, 10) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
        {
            pstDevDbgAttr->eSclRdmaPixel = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
        }
        else if (CamOsStrtoul(Param[0], NULL, 10) == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422)
        {
            pstDevDbgAttr->eSclRdmaPixel = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422;
        }
        else
        {
            MI_COMMON_Print("param err, only support 0(yuv422 yuyv)/11(yuv420 nv12)/10(yuv422sp) \n");
        }
        MI_COMMON_Print("Set Scl rdmapixel %d \n", pstDevDbgAttr->eSclRdmaPixel);
    }

    if (!strcmp(cmd, "protectbuff"))
    {
        if (strlen(Param[0]) <= sizeof(pstDevDbgAttr->s8ProtectBuffName) && strlen(Param[1]) <= sizeof(pstDevDbgAttr->s8IPClientId))
        {
            strcpy((char *)pstDevDbgAttr->s8ProtectBuffName, Param[0]);
            strcpy(pstDevDbgAttr->s8IPClientId, Param[1]);
        }
        else
        {
            MI_COMMON_Print("param[0] %s size %d, param[1] %s size %d err\n", Param[0], sizeof(pstDevDbgAttr->s8ProtectBuffName), Param[1],
                            sizeof(pstDevDbgAttr->s8IPClientId));
        }
        pstDevDbgAttr->bProtectBuff = CamOsStrtoul(Param[2], NULL, 10);
        MI_COMMON_Print("protect buffer name %s, client %d, en %d \n", pstDevDbgAttr->s8ProtectBuffName, pstDevDbgAttr->s8IPClientId,
                        pstDevDbgAttr->bProtectBuff);
    }

    if (!strcmp(cmd, "halscldbg"))
    {
        pstDevDbgAttr->u16HalSclDbgLevel = CamOsStrtoul(Param[0], NULL, 16);
        MI_COMMON_Print("Set Mhal Scl Debug level %d \n", pstDevDbgAttr->u16HalSclDbgLevel);
        MHalVpeSclDbgLevel(&pstDevDbgAttr->u16HalSclDbgLevel);
    }

    if (!strcmp(cmd, "halispdbg"))
    {
        pstDevDbgAttr->u16HalIspDbgLevel = CamOsStrtoul(Param[0], NULL, 16);
        MI_COMMON_Print("Set Mhal Isp Debug level %d \n", pstDevDbgAttr->u16HalIspDbgLevel);
        MHalVpeIspDbgLevel(&pstDevDbgAttr->u16HalIspDbgLevel);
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
        else if (u16PassId == MI_VPE_SCL_YUVREAL_PASSID)
        {
            pstVpeChnRes->stSclYuvRealRes.stPassDebugInfo.stInputAlign.u16BufHAlignment = u16WidthAlign;
            pstVpeChnRes->stSclYuvRealRes.stPassDebugInfo.stInputAlign.u16BufVAlignment = u16HeightAlign;
            pstVpeChnRes->stSclYuvRealRes.stPassDebugInfo.bDebugInputAlign = TRUE;
        }
        MI_COMMON_Print("Set input align chn %d, pass %d, W align %d, H align %d \n", u16ChnId, u16PassId, u16WidthAlign, u16HeightAlign);
    }

    if (!strcmp(cmd, "passirqmode"))
    {
        MI_U16 u16PassId = CamOsStrtoul(Param[0], NULL, 10);

        if (u16PassId >= MI_VPE_MAX_PASS_NUM || u16PassId == MI_VPE_LDC_PASSID)
        {
            MI_COMMON_Print("param err, not support PassId[%d] \n", u16PassId);
        }
        else
        {
            MI_U16 u16IrqMode = CamOsStrtoul(Param[1], NULL, 16);

            pstDevDbgAttr->u16PassIrqMode[u16PassId] = u16IrqMode;
            MI_COMMON_Print("Set PassId[%d] IrqMode[0x%x] \n", u16PassId, u16IrqMode);
        }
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

MI_S32 MI_VPE_DevInitParam(MI_U8 u8DevId)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_DevDbgAttr_t *pstDevDbgAttr = &pstDevRes->stDevDbgAttr;
    MI_U8 i = 0;

    pstDevRes->eCurrChipIdx = mi_sys_GetPlatFormIdx();
    pstDevRes->u32ChipRevision = CamOsChipRevision();
    pstDevRes->u8DevId = u8DevId;
    if (pstDevRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6E && pstDevRes->u32ChipRevision == 1)
    {
        pstDevDbgAttr->eSclRdmaPixel = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422;
    }
    else
    {
        pstDevDbgAttr->eSclRdmaPixel = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
    }
    if (pstDevRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6E)
    {
        for (i = 0; i < MI_VPE_MAX_PASS_NUM; i++)
        {
            pstDevDbgAttr->bPassUseCmdq[i] = TRUE;
        }
    }
    else
    {
        pstDevDbgAttr->bPassUseCmdq[0] = TRUE;
    }
    pstDevDbgAttr->eSclLevelMode = E_MHAL_SCL_OUTPUT_MODE_SCALING_2LEVEL_MODE;

    return MI_SUCCESS;
}

static MI_S32 _MI_VPE_CreateDevice(MI_U8 u8DevId)
{
    mi_sys_ModuleDevInfo_t stModInfo;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_DevDbgAttr_t *pstDevDbgAttr = &pstDevRes->stDevDbgAttr;
    MHalAllocPhyMem_t stAlloc;
    MI_S32 s32Ret = MI_ERR_VPE_NULL_PTR;
    int i = 0;
    CamOsThreadAttrb_t stAttr;
    mi_sys_ModuleDevProcfsOps_t stModuleProcfsOps;

    DBG_ENTER(8150, "");
    if (pstDevRes->u8InitCnt++)
    {
        DBG_WRN(8155, "Already Initialized\n");
        return MI_SUCCESS;
    }
    pstDevRes->eCurrChipIdx = mi_sys_GetPlatFormIdx();
    pstDevRes->u32ChipRevision = CamOsChipRevision();
    pstDevRes->u8DevId = u8DevId;
    pstDevRes->u32RingSclId = -1;
    pstDevRes->u32SquenceNumber = -1;
    MI_COMMON_Print("chipidx %d, revision %d \n", pstDevRes->eCurrChipIdx, pstDevRes->u32ChipRevision);

    memset(&stModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    stModInfo.eModuleId = E_MI_MODULE_ID_VPE;
    stModInfo.u32DevId = u8DevId;
    stModInfo.u32DevInputPortNum = 3;
    stModInfo.u32DevOutputPortNum = MI_VPE_MAX_PASS_PORT_NUM;
    stModInfo.u32DevChnNum = MI_VPE_MAX_CHN_NUM;
    stModInfo.u32DevPassNum = MI_VPE_MAX_PASS_NUM;
    stModInfo.u32ThreadPriority = thread_priority;
    stModInfo.astModuleDevOps.onGetInterBindInputPortPassId = _MI_VPE_Module_onGetInterBindInputPortPassId;
    stModInfo.astModuleDevOps.onGetInterBindOutputPortPassId = _MI_VPE_ModuleonGetInterBindOutputPortPassId;
    for (i = 0; i < MI_VPE_MAX_PASS_NUM; i++)
    {
        memcpy(&stModInfo.astDevPassOps[i], &_astAllPassInfo[i], sizeof(mi_sys_DevPassOpsInfo_t));
        stModInfo.astDevPassOps[i].force_accept_multi_inputtsk_count = 9;
        if (pstDevDbgAttr->bPassUseCmdq[i] == TRUE)
        {
            stModInfo.astDevPassOps[i].reject_cmdq = 0;
            if (i == MI_VPE_SCL_REAL_PASSID)
            {
                if (pstDevRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6E)
                    stModInfo.astDevPassOps[i].u32CmdqBufSize = 200000;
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

    stModuleProcfsOps.OnDumpDevAttr = _MI_VPE_OnDumpDevAttr;
    stModuleProcfsOps.OnDumpChannelAttr = _MI_VPE_OnDumpChannelAttr;
    stModuleProcfsOps.OnDumpInputPortAttr = _MI_VPE_OnDumpInputPortAttr;
    stModuleProcfsOps.OnDumpOutPortAttr = _MI_VPE_OnDumpOutPortAttr;
    stModuleProcfsOps.OnHelp = _MI_VPE_OnHelp;

    pstDevRes->hMiDev = mi_sys_RegisterDev(&stModInfo, pstDevRes, &stModuleProcfsOps, MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
    if (pstDevRes->hMiDev == NULL)
    {
        s32Ret = MI_ERR_VPE_NOTREADY;
        DBG_ERR(8237, "Fail to register dev[%d].", u8DevId);
    }
    pstDevRes->u32MagicNumber = __MI_VPE_DEV_MAGIC__;

    mi_sys_RegistCommand("debugmutex", 0, _MI_VPE_DebugMutexInfo, pstDevRes->hMiDev);
    mi_sys_RegistCommand("setprecrop", 6, _MI_VPE_DebugSetPreCop, pstDevRes->hMiDev);
    mi_sys_RegistCommand("stopchnl", 2, _MI_VPE_DebugStopChnl, pstDevRes->hMiDev);
    mi_sys_RegistCommand("dumptaskfile", 6, _MI_VPE_DumpTaskFile, pstDevRes->hMiDev);
    mi_sys_RegistCommand("setatom", 2, _MI_VPE_SetInitAtom, pstDevRes->hMiDev);
    mi_sys_RegistCommand("setmirrorflip", 4, _MI_VPE_DebugSetPortMirrorFlip, pstDevRes->hMiDev);
    mi_sys_RegistCommand("clearbuf", 6, _MI_VPE_DebugClearBuf, pstDevRes->hMiDev);
    mi_sys_RegistCommand("debuglv", 3, _MI_VPE_DebugLv, pstDevRes->hMiDev);
    mi_sys_RegistCommand("enableport", 3, _MI_VPE_DebugEnablePort, pstDevRes->hMiDev);
    mi_sys_RegistCommand("skipframe", 2, _MI_VPE_DebugSkipFrame, pstDevRes->hMiDev);
    mi_sys_RegistCommand("protectport", 5, _MI_VPE_DebugSetProtectPort, pstDevRes->hMiDev);
    mi_sys_RegistCommand("previewpanel", 4, _MI_VPE_DebugSetPreviewByPanel, pstDevRes->hMiDev);
    mi_sys_RegistCommand("dumptablebin", 3, _MI_VPE_ProcDumpLdcViewTableBin, pstDevRes->hMiDev);
    mi_sys_RegistCommand("bindebug", 4, _MI_VPE_ProcLdcBinDeBug, pstDevRes->hMiDev);
    mi_sys_RegistCommand("clearbindq", 3, _MI_VPE_ProcClearBindQ, pstDevRes->hMiDev);
    mi_sys_RegistCommand("fpsth", 5, _MI_VPE_ProcSetFpsThreshold, pstDevRes->hMiDev);
    mi_sys_RegistCommand("depth", 5, _MI_VPE_ProcSetPortDepth, pstDevRes->hMiDev);
    mi_sys_RegistCommand("startzoom", 5, _MI_VPE_DebugPortZoom, pstDevRes->hMiDev);
    mi_sys_RegistCommand("passirqmode", 2, _MI_VPE_DebugPassIrqMode, pstDevRes->hMiDev);

    stAlloc.alloc = _MI_VPE_IMPL_MiSysAlloc;
    stAlloc.free = _MI_VPE_IMPL_MiSysFree;
    stAlloc.map = _MI_VPE_IMPL_MiSysMap;
    stAlloc.unmap = _MI_VPE_IMPL_MiSysUnMap;
    stAlloc.flush_cache = _MI_VPE_IMPL_MiSysFlashCache;
    DBG_KMSG(8271, "show  MHalVpeInit:  \n");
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
        if (pstDevRes->stCallBackList[i].stCBListHead.pNext == NULL || pstDevRes->stCallBackList[i].stCBListHead.pPrev == NULL)
            CAM_OS_INIT_LIST_HEAD(&pstDevRes->stCallBackList[i].stCBListHead);
    }

    stAttr.szName = "VEP_DumpTaskThread";
    stAttr.nPriority = 30;
    stAttr.nStackSize = 1024;
    if (CamOsThreadCreate(&pstDevRes->hDumptaskThread, &stAttr, (void *)_MI_VEP_DumpTaskThread, NULL) != CAM_OS_OK)
        DBG_ERR(8320, "Fail to create dumptask Thread.\n");

    pstDevRes->stSclYuvRealIrqMode.enIrqMode = pstDevRes->stSclYuvRealIsr.u32IrqEnMode =
        pstDevDbgAttr->u16PassIrqMode[3] ? pstDevDbgAttr->u16PassIrqMode[3] : 0x401;
    pstDevRes->stSclRdmaIrqMode.enIrqMode = pstDevRes->stSclRdmaIsr.u32IrqEnMode =
        pstDevDbgAttr->u16PassIrqMode[2] ? pstDevDbgAttr->u16PassIrqMode[2] : E_MHAL_SCL_IRQ_M2M_MODE;
    pstDevRes->stSclRealIrqMode.enIrqMode = pstDevRes->stSclRealIsr.u32IrqEnMode =
        pstDevDbgAttr->u16PassIrqMode[0] ? pstDevDbgAttr->u16PassIrqMode[0] : E_MHAL_SCL_IRQ_REALTIME_MODE;
    if (pstDevRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6E)
        pstDevRes->stIspIsr.u32IrqEnMode = 1;
    else
        pstDevRes->stIspIsr.u32IrqEnMode = 2;
    {
        MI_U8 u8Ret = 0;

        u8Ret |= MHalVpeSclGetIrqNum((unsigned long *)&pstDevRes->stSclRealIsr.u32IrqNum, &pstDevRes->stSclRealIrqMode);
        u8Ret |= MHalVpeSclGetIrqNum((unsigned long *)&pstDevRes->stSclRdmaIsr.u32IrqNum, &pstDevRes->stSclRdmaIrqMode);
        u8Ret |= MHalVpeSclGetIrqNum((unsigned long *)&pstDevRes->stSclYuvRealIsr.u32IrqNum, &pstDevRes->stSclYuvRealIrqMode);
        u8Ret |= MHalVpeIspGetIrqNum(&pstDevRes->stIspIsr.u32IrqNum);
        DBG_KMSG(8343, "Main SclIrq Num %d, Sub SclIrq Num %d ispirqnum %d \n", pstDevRes->stSclRealIsr.u32IrqNum, pstDevRes->stSclRdmaIsr.u32IrqNum, pstDevRes->stIspIsr.u32IrqNum);
        if (u8Ret == 0)
        {
            DBG_WRN(8347, "Fail to get irq.\n");
            pstDevRes->bSupportIrq = FALSE;
        }
        else
        {
            pstDevRes->bSupportIrq = TRUE;
            if (_MI_VPE_RequestIrq(pstDevRes->stSclRealIsr.u32IrqNum, _MI_VPE_MainSclIsr, "VPE-MainSclIRQ", pstDevRes) < 0)
                DBG_ERR(8359, "mainscl Fail to request_irq: %d.\n", pstDevRes->stSclRealIsr.u32IrqNum);
            if (_MI_VPE_RequestIrq(pstDevRes->stSclRdmaIsr.u32IrqNum, _MI_VPE_SclRdmaIsr, "VPE-SubSclIRQ", pstDevRes) < 0)
                DBG_ERR(8365, "sclrdma Fail to request_irq: %d.\n", pstDevRes->stSclRdmaIsr.u32IrqNum);
            if (_MI_VPE_RequestIrq(pstDevRes->stIspIsr.u32IrqNum, _MI_VPE_IspIsr, "VPE-IspIRQ", pstDevRes) < 0)
                DBG_ERR(8370, "isp Fail to request_irq: %d.\n", pstDevRes->stIspIsr.u32IrqNum);
        }
    }
    DBG_EXIT(8381, "");

    return MI_SUCCESS;

EXIT:
    MI_VPE_EXEC_FUNC(8385, MHalVpeIspDeInit());
    MI_VPE_EXEC_FUNC(8386, MHalVpeDeInit());

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_Init(void)
{
    mi_sys_RecodeTimeStamp(8394, "MI_VPE_IMPL_Init");
    _MI_VPE_CreateDevice(0);

    return MI_SUCCESS;
}

static MI_S32 _MI_VPE_DestroyDevice(MI_U8 u8DevId)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_U32 u32NoRestSize = 0;

    if (pstDevRes->phyPreviewBuff)
        _MI_VPE_IMPL_MiSysFree(pstDevRes->phyPreviewBuff);
    if (pstDevRes->bSupportIrq == TRUE)
    {
        _MI_VPE_FreeIrq(pstDevRes->stSclRealIsr.u32IrqNum, pstDevRes);
        _MI_VPE_FreeIrq(pstDevRes->stSclRdmaIsr.u32IrqNum, pstDevRes);
        _MI_VPE_FreeIrq(pstDevRes->stIspIsr.u32IrqNum, pstDevRes);
    }
    DBG_KMSG(8425, "MHalDeInit \n");
    MI_VPE_EXEC_FUNC(8426, MHalVpeIspDeInit());
    MI_VPE_EXEC_FUNC(8427, MHalVpeDeInit());
    CamOsThreadStop(pstDevRes->hDumptaskThread);
    CamOsMemCacheDestroy(&pstDevRes->stTaskInfoMemCach);
    CamOsTsemDeinit(&pstDevRes->stDumpTask_semlock);
    CamOsTcondDeinit(&pstDevRes->stIspWaitDone);
    DBG_KMSG(8435, "mi_sys_unregisterdev handle %p \n", pstDevRes->hMiDev);
    s32Ret = mi_sys_UnRegisterDev(pstDevRes->hMiDev);
    if (s32Ret != MI_SUCCESS)
        DBG_ERR(8439, "mi_sys_UnRegisterDev :d%d %X\n", u8DevId, s32Ret);
    u32NoRestSize = offsetof(MI_VPE_DevRes_t, u32MagicNumber);
    memset(&pstDevRes->u32MagicNumber, 0, sizeof(MI_VPE_DevRes_t) - u32NoRestSize);

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_DeInit(void)
{
    MI_U8 u8VpeChnlId = 0, u8PortId = 0;
    MI_U8 i = 0;
    MI_VPE_DevRes_t *pstDevInfo = &_stModRes.stDevRes;

    DBG_ENTER(8457, "");
    if (pstDevInfo->u8InitCnt == 0)
    {
        DBG_ERR(8461, "-------------------MI_VPE already DeInit, return ok !-----------------------\n");
        return MI_SUCCESS;
    }
    if (--pstDevInfo->u8InitCnt)
    {
        DBG_WRN(8465, "have another bin connect MI_VPE not Deinit\n");
        return MI_SUCCESS;
    }
    DBG_INFO(8469, "MI_VPE_IMPL_DeInit !\n");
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
                CAM_OS_HLIST_ENTRY_SAFE(g_mi_vpe_isp_param_buf_hash[CAM_OS_HASH_MIN(i, CAM_OS_HASH_BITS(g_mi_vpe_isp_param_buf_hash))].pFirst, _MI_VPE_ISP_PARAM_BUF_HASH_ENTRY_t, hentry);

            if (pFirstHashEntry)
            {
                for (pos = &pFirstHashEntry->hentry; pos && ({ n = pos->pNext; 1; }); pos = n)
                {
                    _MI_VPE_ISP_PARAM_BUF_HASH_ENTRY_t *pHashEntry = CAM_OS_HLIST_ENTRY_SAFE(pos, _MI_VPE_ISP_PARAM_BUF_HASH_ENTRY_t, hentry);

                    if (pHashEntry)
                    {
                        _MI_VPE_IMPL_MiSysFree(pHashEntry->phyaddr);
                        CAM_OS_HASH_DEL(&pHashEntry->hentry);
                        CamOsMemRelease(pHashEntry);
                    }
                }
            }
        }
        CamOsTsemUp(&g_mi_vpe_isp_param_hash_semphore);
    }
    for (i = 0; i < MI_VPE_MAX_CHN_NUM; i++)
    {
        CamOsTsemDeinit(&pstDevInfo->stSetIspDataMutex[i]);
        CamOsTsemDeinit(&pstDevInfo->stGetIspDataMutex[i]);
        CamOsRwsemDeinit(&stChnnMutex[i]);
    }
    CamOsTsemDeinit(&g_mi_vpe_isp_param_hash_semphore);
    _MI_VPE_DestroyDevice(0);
    DBG_EXIT(8570, "");

    return MI_SUCCESS;
}

MI_S32 _MI_VPE_CreateSclInst(MI_VPE_CHANNEL VpeCh, MI_U8 u8PassId, MS_U32 u32OutPutMode)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnRes = &pstDevRes->astChnRes[VpeCh];
    MI_VPE_IsrAttr_t *pstSclIsrRes = NULL;
    MHalVpeSclIrq_t *pstSclIrqMode = NULL;
    MI_VPE_SclRes_t *pstSclRes = NULL;
    MHalVpeSclCreate_t stSclCreat;
    MHalAllocPhyMem_t stAlloc;

    memset(&stSclCreat, 0, sizeof(stSclCreat));
    if (u8PassId == MI_VPE_SCL_REAL_PASSID)
    {
        pstSclIsrRes = &pstDevRes->stSclRealIsr;
        pstSclIrqMode = &pstDevRes->stSclRealIrqMode;
        pstSclRes = &pstChnRes->stSclRealPassRes.stSclRes;
    }
    else if (u8PassId == MI_VPE_SCL_FRAME_PASSID)
    {
        pstSclIsrRes = &pstDevRes->stSclRdmaIsr;
        pstSclIrqMode = &pstDevRes->stSclRdmaIrqMode;
        pstSclRes = &pstChnRes->stSclFramePassRes.stSclRes;
    }
    else if (u8PassId == MI_VPE_SCL_YUVREAL_PASSID)
    {
        pstSclIsrRes = &pstDevRes->stSclYuvRealIsr;
        pstSclIrqMode = &pstDevRes->stSclYuvRealIrqMode;
        pstSclRes = &pstChnRes->stSclYuvRealRes.stSclRes;
    }
    else
    {
        DBG_ERR(8605, "Channel id: %d Pass[%d] not supported.\n", VpeCh, u8PassId);
        return FALSE;
    }
    if (pstSclIrqMode->enOutputPort == 0)
    {
        pstSclIrqMode->enOutputPort = u32OutPutMode;
    }
    else if (pstSclIrqMode->enOutputPort != u32OutPutMode)
    {
        DBG_ERR(8612, "chn %d pass%d have set portmode 0x%x, now change 0x%x \n", VpeCh, u8PassId, pstSclIrqMode->enOutputPort, u32OutPutMode);
        pstSclIrqMode->enOutputPort = pstDevRes->stSclRdmaIrqMode.enOutputPort;
    }
    stAlloc.alloc = _MI_VPE_IMPL_MiSysAlloc;
    stAlloc.free = _MI_VPE_IMPL_MiSysFree;
    stAlloc.map = _MI_VPE_IMPL_MiSysMap;
    stAlloc.unmap = _MI_VPE_IMPL_MiSysUnMap;
    stAlloc.flush_cache = _MI_VPE_IMPL_MiSysFlashCache;

    stSclCreat.enSclInstance = (u8PassId == MI_VPE_SCL_FRAME_PASSID) ? 1 : 0;
    stSclCreat.stMaxWin.u16Width = pstChnRes->stChnnAttr.u16MaxW;
    stSclCreat.stMaxWin.u16Height = pstChnRes->stChnnAttr.u16MaxH;
    if (pstChnRes->stChnnAttr.eRunningMode == E_MI_VPE_RUN_DVR_MODE)
        stSclCreat.enTopIn = E_MHAL_VPE_INPUT_MODE_FRAMEBUF_DVR_MODE;
    else if (pstChnRes->stChnnAttr.eRunningMode == E_MI_VPE_RUN_CAM_MODE)
        stSclCreat.enTopIn = E_MHAL_VPE_INPUT_MODE_FRAMEBUF_CAM_MODE;
    else
        stSclCreat.enTopIn = E_MHAL_VPE_INPUT_MODE_REALTIME_CAM_MODE;
    if (u8PassId == MI_VPE_SCL_REAL_PASSID)
        stSclCreat.enInputPortMode = E_MHAL_SCL_INPUT_MODE_REAL_TIME;
    else if (u8PassId == MI_VPE_SCL_FRAME_PASSID)
        stSclCreat.enInputPortMode = E_MHAL_SCL_INPUT_MODE_RDMA;
    else
        stSclCreat.enInputPortMode = E_MHAL_SCL_INPUT_MODE_NUM;
    stSclCreat.enOutmode = u32OutPutMode;
    DBG_KMSG(8633, "chn%d, pass%d MHalVpeCreateSclInstance: enSclInstance: %d, stMaxWin: %u * %u, enTopIn: %d, enInputPortMode: %d, enOutmode: 0x%x\n",
             VpeCh, u8PassId, stSclCreat.enSclInstance, stSclCreat.stMaxWin.u16Width, stSclCreat.stMaxWin.u16Height, stSclCreat.enTopIn,
             stSclCreat.enInputPortMode, stSclCreat.enOutmode);
    if (MHalVpeCreateSclInstance(&stAlloc, &stSclCreat, &pstSclRes->pSclCtx) == FALSE)
    {
        DBG_ERR(8637, "Channel id: %d MHalVpeCreateSclInstance Fail.\n", VpeCh);
        return FALSE;
    }
    pstSclRes->bUsed = TRUE;
    pstSclRes->u32SclOutPutMode = u32OutPutMode;
    pstSclIsrRes->u32ChnNum++;
    pstSclIrqMode->enIrqMode |= (stSclCreat.enTopIn == E_MHAL_VPE_INPUT_MODE_REALTIME_CAM_MODE) ? E_MHAL_SCL_IRQ_MULTIINT_MODE : 0;
    if (pstDevRes->bSupportIrq == TRUE)
    {
        if (pstSclIsrRes->u32ChnNum == 1)
        {
            pstSclIrqMode->u8En = TRUE;
            DBG_KMSG(8653, "chn %d pass%d MHalVpeSclEnableIrq irqmode 0x%x, portmode 0x%x, bEn %d \n", VpeCh, u8PassId, pstSclIrqMode->enIrqMode,
                     pstSclIrqMode->enOutputPort, pstSclIrqMode->u8En);
            MI_VPE_EXEC_FUNC(8656, MHalVpeSclEnableIrq(pstSclIrqMode));
            pstSclIsrRes->u32IrqEnMode = pstSclIrqMode->enIrqMode;
            pstSclIsrRes->bEnIrq = TRUE;
        }
    }

    return TRUE;
}

MI_S32 MI_VPE_IMPL_GetSubChnId(MI_VPE_CHANNEL VpeMainChn, MI_VPE_SensorChannel_e eSensorBindId, MI_VPE_CHANNEL *pVpeSubChn)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U32 i = 0;
    MHalVpeSensorID_e eSensorBind = E_MHAL_VPE_SENSOR_INVALID;

    DBG_ENTER(8672, "isp MainChnid %d, SensorBindId %d, pSubChnId %p\n", VpeMainChn, eSensorBindId, pVpeSubChn);
    if (VpeMainChn < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeMainChn].bCreated == TRUE)
    {
        if (_MI_VPE_TransSensorBindIdToMhal(eSensorBindId, &eSensorBind) != MI_SUCCESS)
        {
            DBG_ERR(8678, "Trans SensorBindId %d To Mhal Fail\n", eSensorBindId);
            return MI_ERR_VPE_ILLEGAL_PARAM;
        }
        for (i = 0; i < MI_VPE_MAX_CHN_NUM; i++)
        {
            if (_stModRes.stDevRes.astSubChnInfo[i].bUsed == TRUE && _stModRes.stDevRes.astSubChnInfo[i].MainChnId == VpeMainChn
                && _stModRes.stDevRes.astSubChnInfo[i].u32SensorBindMask == eSensorBind)
            {
                *pVpeSubChn = i;
                DBG_EXIT(8691, "isp MainChnid %d, SensorBindId %d, SubChnId %d\n", VpeMainChn, eSensorBindId, *pVpeSubChn);
                return MI_SUCCESS;
            }
        }
        DBG_ERR(8698, "isp MainChnid %d, SensorBindId %d no find SubChnId\n", VpeMainChn, eSensorBindId);
        s32Ret = MI_ERR_VPE_ILLEGAL_PARAM;
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(8705, "Invalid channel id: %d.\n", VpeMainChn);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_GetMhalChnId(MI_VPE_CHANNEL VpeCh, MI_U32 u32ChannelNum, MI_U32 u32SensorBindId, MI_U32 *pu32MhalChnId)
{
    MI_U32 i = 0;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    if (u32ChannelNum > 1)
    {
        for (i = 0; i < MI_VPE_MAX_CHN_NUM; i++)
        {
            if (pstDevRes->astSubChnInfo[i].bUsed == FALSE)
            {
                *pu32MhalChnId = i;
                pstDevRes->astSubChnInfo[i].bUsed = TRUE;
                pstDevRes->astSubChnInfo[i].MainChnId = VpeCh;
                pstDevRes->astSubChnInfo[i].u32SensorBindMask = u32SensorBindId;
                break;
            }
        }
    }
    else
    {
        *pu32MhalChnId = VpeCh;
        pstDevRes->astSubChnInfo[VpeCh].bUsed = TRUE;
        pstDevRes->astSubChnInfo[*pu32MhalChnId].MainChnId = VpeCh;
        pstDevRes->astSubChnInfo[*pu32MhalChnId].u32SensorBindMask = u32SensorBindId;
    }

    return MI_SUCCESS;
}

MI_S32 MI_VPE_IMPL_CreateChannel(MI_VPE_CHANNEL VpeCh, MI_VPE_Internal_ChnAttr_t *pstVpeChAttr)
{
    MI_S32 s32Ret = MI_ERR_VPE_NOT_SUPPORT;
    MI_VPE_DevRes_t *pstDevRes = NULL;
    MI_VPE_ChnRes_t *pstChnRes = NULL;
    MHalVpeIspCap_t stIspCapInfo = {0};
    MI_U8 u8PortId = 0;
    MI_VPE_SclRealPassRes_t *pstSclRealPassRes = NULL;
    MI_VPE_SclPassRes_t *pstSclFramePassRes = NULL;
    MI_VPE_SclPassRes_t *pstSclYuvRealPassRes = NULL;
    MI_U8 u8IspChnId = 0;
    MI_U8 u8SclId = 0;
    MI_U8 u8SensorId = 0;
    MI_BOOL bIspUsed = FALSE;
    MI_U8 u8PassId = 0;

    MI_SYS_BUG_ON(8761, !pstVpeChAttr);
    MI_VPE_CHECK_CHNID(8762, VpeCh);
    DBG_ENTER(8765, "chnl%d, Max(%dx%d), RunMode %d, PqEn(%d, %d, %d, %d,%d), ROT %d, HdrType %d, pixel %d, sensorid %d, benldc %d, chnportmode %d\n",
              VpeCh, pstVpeChAttr->u16MaxW, pstVpeChAttr->u16MaxH, pstVpeChAttr->eRunningMode, pstVpeChAttr->bNrEn, pstVpeChAttr->bEdgeEn,
              pstVpeChAttr->bEsEn, pstVpeChAttr->bContrastEn, pstVpeChAttr->bUvInvert, pstVpeChAttr->bRotation, pstVpeChAttr->eHDRType,
              pstVpeChAttr->ePixFmt, pstVpeChAttr->u32SensorBindMask, pstVpeChAttr->bEnLdc, pstVpeChAttr->u32ChnPortMode);
    DBG_ENTER(8769, "isp ChnNum %d, SensorBindMask 0x%x, sync3Atype %d, ForceOutputBufBeforeLDC %d \n", pstVpeChAttr->u32ChannelNum,
              pstVpeChAttr->u32SensorBindMask, pstVpeChAttr->u32Sync3AType, pstVpeChAttr->bForceOutputBufBeforeLDC);
    if (VpeCh < MI_VPE_MAX_CHN_NUM)
    {
        MHalPixelFormat_e eMhalPixFormat = E_MHAL_PIXEL_FRAME_FORMAT_MAX;
        MHalDataPrecision_e eMhalDataPrec = E_MHAL_DATA_PRECISION_MAX;
        MHalAllocPhyMem_t stAlloc = {0};
        MHalVpeSclWinSize_t stMaxWin = {0, 0};

        pstDevRes = &_stModRes.stDevRes;
        pstChnRes = &pstDevRes->astChnRes[VpeCh];
        pstSclRealPassRes = &pstChnRes->stSclRealPassRes;
        pstSclFramePassRes = &pstChnRes->stSclFramePassRes;
        pstSclYuvRealPassRes = &pstChnRes->stSclYuvRealRes;
        pstChnRes->VpeCh = VpeCh;

        MI_VPE_CHN_DOWN_WRITE(8789, pstChnRes);
        if (pstChnRes->bCreated == TRUE)
        {
            DBG_WRN(8794, "Channel id: %d already created.\n", VpeCh);
            s32Ret = MI_ERR_VPE_EXIST;
            goto EXIT;
        }
        if (pstDevRes->u8CreateChnlNum >= MI_VPE_MAX_CHN_NUM || pstVpeChAttr->u32ChannelNum >= MI_VPE_MAX_CHN_NUM)
        {
            DBG_ERR(8801, "current version max vpe chn num %d, have cread %d, isp subchnnum %d.\n", MI_VPE_MAX_CHN_NUM, pstDevRes->u8CreateChnlNum, pstVpeChAttr->u32ChannelNum);
            s32Ret = MI_ERR_VPE_NOT_SUPPORT;
            goto EXIT;
        }
        if (pstDevRes->bHaveCreatRealTimeChn == TRUE)
        {
            DBG_ERR(8809, "have create realtime channel, realtime only support 1 channel\n");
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
        memcpy(&pstChnRes->stChnnAttr, pstVpeChAttr, sizeof(MI_VPE_Internal_ChnAttr_t));
        if (pstVpeChAttr->eRunningMode == E_MI_VPE_RUN_REALTIME_MODE)
        {
            pstDevRes->bHaveCreatRealTimeChn = TRUE;
            pstDevRes->stSclRealIrqMode.enIrqMode = pstDevRes->stSclRealIsr.u32IrqEnMode = E_MHAL_SCL_IRQ_REALTIME_MODE | E_MHAL_SCL_IRQ_MULTIINT_MODE;
        }
        if (pstVpeChAttr->eRunningMode & (E_MI_VPE_RUN_REALTIME_MODE | E_MI_VPE_RUN_CAM_MODE | E_MI_VPE_RUN_DVR_MODE))
        {
            MI_U32 u32SclRealOutMode = 0, u32SclRdmaOutMode = 0, u32SclYuvRealOutMode = 0;

            if (!!(pstVpeChAttr->u32ChnPortMode & E_MI_VPE_OUTPUT_PORT1) != !!(pstVpeChAttr->u32ChnPortMode & E_MI_VPE_OUTPUT_PORT2))
            {
                DBG_ERR(8846, "user set ChnPortMode %d, port1/port2 must same source.\n", pstVpeChAttr->u32ChnPortMode);
                s32Ret = MI_ERR_VPE_NOT_SUPPORT;
                goto EXIT;
            }
            for (u8SclId = 0; u8SclId < MI_VPE_MAX_SCL_NUM; u8SclId++)
            {
                MI_U8 u8PortId = u8SclId;

                if (pstVpeChAttr->u32ChnPortMode & (1 << u8SclId))
                {
                    u32SclRdmaOutMode |= (1 << u8SclId);
                    u32SclRdmaOutMode |= (u8SclId == 1) ? pstDevRes->stDevDbgAttr.eSclLevelMode : 0;
                    u8PassId = MI_VPE_SCL_FRAME_PASSID;
                }
                else if (pstVpeChAttr->u32ChnPortMode & (1 << (u8SclId + 8)))
                {
                    u32SclYuvRealOutMode |= (1 << u8SclId);
                    u32SclYuvRealOutMode |= (u8SclId == 1) ? pstDevRes->stDevDbgAttr.eSclLevelMode : 0;
                    u8PassId = MI_VPE_SCL_YUVREAL_PASSID;
                }
                else
                {
                    u32SclRealOutMode |= (1 << u8SclId);
                    u32SclRealOutMode |= (u8SclId == 1) ? pstDevRes->stDevDbgAttr.eSclLevelMode : 0;
                    u8PassId = MI_VPE_SCL_REAL_PASSID;
                }
                pstChnRes->stPortRes[u8PortId].u8PassId = u8PassId;
                pstChnRes->stPortRes[u8PortId].u8PassPortId = u8PortId;
                pstChnRes->stPortRes[u8PortId].u8MhalSclId = u8SclId;
                pstChnRes->stMhalSclPortInfo[u8SclId].u8PassId = u8PassId;
                pstChnRes->stMhalSclPortInfo[u8SclId].u8PassPortId = u8PortId;
                pstChnRes->stMhalSclPortInfo[u8SclId].u8ModulePortId = u8PortId;
            }
            if (u32SclRealOutMode & 0xff)
            {
                MI_U8 i = 0;

                MI_VPE_EXEC_FUNC(8904, _MI_VPE_CreateSclInst(VpeCh, MI_VPE_SCL_REAL_PASSID, u32SclRealOutMode));
                pstChnRes->u32VirtualPortNum = 0;
                for (i = 0; i < 1; i++)
                {
                    pstChnRes->u32VirPort[i] = 0xff;
                    pstChnRes->s32VirSrcPort[i] = 0xff;
                }
            }
            if (u32SclRdmaOutMode & 0xff)
            {
                MI_SYS_FrameBufExtraConfig_t stSclRdmaBufExtCfg;

                stSclRdmaBufExtCfg.bClearPadding = FALSE;
                stSclRdmaBufExtCfg.u16BufHAlignment = 16;
                stSclRdmaBufExtCfg.u16BufVAlignment = 2;
                stSclRdmaBufExtCfg.u16BufChromaAlignment = 1;
                mi_sys_SetInputPortBufExtConf(pstDevRes->hMiDev, VpeCh, MI_VPE_SCL_FRAME_PASSID, 0, &stSclRdmaBufExtCfg);
                mi_sys_SetInputPortBufExtConf(pstDevRes->hMiDev, VpeCh, MI_VPE_SCL_FRAME_PASSID, 1, &stSclRdmaBufExtCfg);
                MI_VPE_EXEC_FUNC(8934, _MI_VPE_CreateSclInst(VpeCh, MI_VPE_SCL_FRAME_PASSID, u32SclRdmaOutMode));
            }
            if (u32SclYuvRealOutMode & 0xff)
            {
                MhalVpeIspCreate_t stIspPipe2Creat;

                memset(&stIspPipe2Creat, 0, sizeof(MhalVpeIspCreate_t));
                stIspPipe2Creat.eIspCh = VpeCh + 1 + pstVpeChAttr->u32ChannelNum;
                if (MHalVpeCreateIspInstance(&stAlloc, &stIspPipe2Creat, &pstChnRes->pIspPipe2Ctx) == FALSE)
                {
                    DBG_ERR(8950, "isp Channel id: %d MHalVpeCreateIspInstance Fail.\n", stIspPipe2Creat.eIspCh);
                    s32Ret = MI_ERR_VPE_EXIST;
                    goto EXIT;
                }
                pstDevRes->stIspIsr.u32ChnNum++;
                MI_VPE_EXEC_FUNC(8956, _MI_VPE_CreateSclInst(VpeCh, MI_VPE_SCL_YUVREAL_PASSID, u32SclYuvRealOutMode));
                bIspUsed = TRUE;
            }
            if (pstVpeChAttr->bEnLdc == TRUE)
                pstSclRealPassRes->stIspPortRes.bEnable = TRUE;
            if (pstVpeChAttr->bEnLdc == TRUE)
                pstSclRealPassRes->stIspPortRes.ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
            else if (pstSclFramePassRes->stSclRes.u32SclOutPutMode)
                pstSclRealPassRes->stIspPortRes.ePixelFormat = pstDevRes->stDevDbgAttr.eSclRdmaPixel;
            else
                pstSclRealPassRes->stIspPortRes.ePixelFormat = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
        }
        if (pstVpeChAttr->eRunningMode & (E_MI_VPE_RUN_REALTIME_TOP_MODE | E_MI_VPE_RUN_CAM_TOP_MODE | E_MI_VPE_RUN_DVR_MODE))
        {
            if (pstVpeChAttr->u32ChannelNum > 1 && pstSclRealPassRes->stSclRes.u32SclOutPutMode)
            {
                DBG_ERR(8984, "subchnnum %d, realscl output mode %d, multi isp mode, chnportmode for all scl from rdma \n", pstVpeChAttr->u32ChannelNum, pstSclRealPassRes->stSclRes.u32SclOutPutMode);
                s32Ret = MI_ERR_VPE_NOT_SUPPORT;
                goto EXIT;
            }
            for (u8IspChnId = 0; u8IspChnId < pstVpeChAttr->u32ChannelNum; u8IspChnId++)
            {
                MhalVpeIspCreate_t stISPCreat;
                MhalVpeIspSensorEarlyInitParam_t stMhalVpeIspSensorEarlyInitParam;
                MI_SYS_FrameBufExtraConfig_t stIspInputAlign;
                MI_U32 u32MhalChnId = 0;

                memset(&stIspInputAlign, 0, sizeof(stIspInputAlign));
                memset(&stISPCreat, 0, sizeof(stISPCreat));
                memset(&stMhalVpeIspSensorEarlyInitParam, 0, sizeof(stMhalVpeIspSensorEarlyInitParam));

                u8PortId = 3;
                pstChnRes->stPortRes[u8PortId].u8PassId = pstVpeChAttr->bEnLdc ? MI_VPE_LDC_PASSID : MI_VPE_SCL_REAL_PASSID;
                pstChnRes->stPortRes[u8PortId].u8PassPortId = pstVpeChAttr->bEnLdc ? 0 : MI_VPE_SCLREALPASS_ISPPORTID;
                pstChnRes->stPortRes[u8PortId].u8MhalSclId = 0xff;
                u8PortId = 4;
                pstChnRes->stPortRes[u8PortId].u8PassId = MI_VPE_SCL_REAL_PASSID;
                pstChnRes->stPortRes[u8PortId].u8PassPortId = MI_VPE_SCLREALPASS_IRPORTID;
                pstChnRes->stPortRes[u8PortId].u8MhalSclId = 0xff;

                if (_MI_VPE_TransPixelFormatToMhal(pstVpeChAttr->ePixFmt, &eMhalPixFormat, &eMhalDataPrec) != MI_SUCCESS)
                {
                    DBG_ERR(9012, "Trans pixelformat %d To Mhal Fail\n", pstVpeChAttr->ePixFmt);
                    s32Ret = MI_ERR_VPE_NOT_SUPPORT;
                    goto EXIT;
                }
                while (u8SensorId < 3)
                {
                    stISPCreat.eSensorBind = pstVpeChAttr->u32SensorBindMask & (1 << u8SensorId);
                    u8SensorId++;
                    if (stISPCreat.eSensorBind)
                    {
                        stISPCreat.eSensorBind = u8SensorId;
                        break;
                    }
                }
                MI_VPE_IMPL_GetMhalChnId(VpeCh, pstVpeChAttr->u32ChannelNum, stISPCreat.eSensorBind, &u32MhalChnId);
                stISPCreat.eIspCh = u32MhalChnId;
                stISPCreat.bForceIspSclAckEnable = !pstSclRealPassRes->stSclRes.bUsed;
                stISPCreat.eChGroupID = (pstVpeChAttr->u32ChannelNum > 1) ? (VpeCh + 1) : 0;
                stISPCreat.eChSync3AType = pstVpeChAttr->u32Sync3AType;
                pstSclRealPassRes->bActEn = stISPCreat.bForceIspSclAckEnable;
                DBG_KMSG(9041, "MHalVpeCreateIspInstance:ispChn %d, subispchn%d ctx %p, bindSensorId %d, IspSclActEn %d, 3async %d, groupid %d\n",
                         VpeCh, stISPCreat.eIspCh, pstChnRes->pIspCtx[u8IspChnId], stISPCreat.eSensorBind, stISPCreat.bForceIspSclAckEnable,
                         stISPCreat.eChSync3AType, stISPCreat.eChGroupID);
                if (MHalVpeCreateIspInstance(&stAlloc, &stISPCreat, &pstChnRes->pIspCtx[u8IspChnId]) == FALSE)
                {
                    DBG_ERR(9046, "isp Channel id: %d MHalVpeCreateIspInstance Fail.\n", u8IspChnId);
                    s32Ret = MI_ERR_VPE_EXIST;
                    goto EXIT;
                }
                if (pstVpeChAttr->tIspInitPara.u32Size)
                {
                    DBG_KMSG(9053, "MHalVpeIspSnrEarlyInitParam: version: %d, size: %d, data: %p \n", pstVpeChAttr->tIspInitPara.u32Revision,
                             pstVpeChAttr->tIspInitPara.u32Size, pstVpeChAttr->tIspInitPara.u8Data);
                    stMhalVpeIspSensorEarlyInitParam.u32Revision = pstVpeChAttr->tIspInitPara.u32Revision;
                    stMhalVpeIspSensorEarlyInitParam.u32Size = pstVpeChAttr->tIspInitPara.u32Size;
                    memcpy(stMhalVpeIspSensorEarlyInitParam.u8Data, pstVpeChAttr->tIspInitPara.u8Data, sizeof(stMhalVpeIspSensorEarlyInitParam.u8Data));
                    if (MHalVpeIspSnrEarlyInitParam(pstChnRes->pIspCtx[u8IspChnId], &stMhalVpeIspSensorEarlyInitParam) == FALSE)
                        DBG_ERR(9061, "isp Channel id: %d MHalVpeIspSnrEarlyInitParam Fail.\n", u8IspChnId);
                    gu32DefaultDropNum = 0;
                }
                MHalVpeIspGetCaps(pstChnRes->pIspCtx[u8IspChnId], &stIspCapInfo);
                pstChnRes->u32IspAFInfoSize = stIspCapInfo.u32MetadataBufferSize + sizeof(MHalMetadataBufferInfo_t) - 1;
                pstChnRes->pstIspAfInfo = CamOsMemAlloc(pstChnRes->u32IspAFInfoSize);
                DBG_INFO(9069, "AF info size %d, meta size %d \n", pstChnRes->u32IspAFInfoSize, stIspCapInfo.u32MetadataBufferSize);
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
                bIspUsed = TRUE;
            }
        }
        if (pstDevRes->bSupportIrq == TRUE)
        {
            if (bIspUsed && pstDevRes->stIspIsr.bEnIrq == FALSE)
            {
                DBG_KMSG(9095, "MHalVpeIspEnableIrq mode 0x%x, bEn True \n", pstDevRes->stIspIsr.u32IrqEnMode);
                MI_VPE_EXEC_FUNC(9096, MHalVpeIspEnableIrq(pstDevRes->stIspIsr.u32IrqEnMode, TRUE));
                pstDevRes->stIspIsr.bEnIrq = TRUE;
            }
        }
        pstDevRes->u8CreateChnlNum++;
        mi_Vpe_HalGetMode(pstChnRes);
        if (pstVpeChAttr->tIspInitPara.u32Size)
        {
            MHalVpeIspRotationConfig_t stRotCfg;

            memset(&stRotCfg, 0, sizeof(stRotCfg));
            stRotCfg.enRotType = _MI_VPE_GetIspRotType(pstChnRes->stChnnPara.bMirror, pstChnRes->stChnnPara.bFlip, pstChnRes->eRotationType);
            DBG_KMSG(9116, "chn %d MHalVpeIspRotationConfig rotate:%d\n", pstChnRes->VpeCh, stRotCfg.enRotType);
            MHalVpeIspRotationConfig(pstChnRes->pIspCtx[0], &stRotCfg);
            pstChnRes->bRealIspMirror = pstChnRes->stMutexChnnPara.bMirror = pstChnRes->stChnnPara.bMirror;
            pstChnRes->bRealIspFlip = pstChnRes->stMutexChnnPara.bFlip = pstChnRes->stChnnPara.bFlip;
            pstChnRes->eRealRotationType = pstChnRes->eMutexRotationType = pstChnRes->eRotationType;
            pstSclRealPassRes->stRealSrcWin.u16Width = pstChnRes->stRealIspInputCfg.u32Width = pstVpeChAttr->u16MaxW;
            pstSclRealPassRes->stRealSrcWin.u16Height = pstChnRes->stRealIspInputCfg.u32Height = pstVpeChAttr->u16MaxH;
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
            if (pstDevRes->eCurrChipIdx == E_MI_SYS_CHIP_IDX_I6E && (pstVpeChAttr->eRunningMode & E_MI_VPE_RUN_CAM_TOP_MODE) &&
                (eMhalDataPrec == E_MHAL_DATA_PRECISION_10BPP || eMhalDataPrec == E_MHAL_DATA_PRECISION_12BPP))
            {
                pstChnRes->stRealIspInputCfg.u32DmaFbcEnable = TRUE;
                pstSclRealPassRes->stRealSrcWin.eCompressMode = E_MI_SYS_COMPRESS_MODE_TO_8BIT;
            }
            DBG_KMSG(9150, "chn %d MHalVpeIspInputConfig  res:%u * %u, ePixFmt:%d, dataPre %d, eInput: %d, eHDRMode: %d, u323DNRLevel: %u, bFbc %d\n",
                     pstChnRes->VpeCh, pstChnRes->stRealIspInputCfg.u32Width, pstChnRes->stRealIspInputCfg.u32Height,
                     pstChnRes->stRealIspInputCfg.ePixelFormat, pstChnRes->stRealIspInputCfg.eDataPrecision,
                     pstChnRes->stRealIspInputCfg.eInput, pstChnRes->stRealIspInputCfg.eHDRMode, pstChnRes->stRealIspInputCfg.u323DNRLevel,
                     pstChnRes->stRealIspInputCfg.u32DmaFbcEnable);
            MI_VPE_EXEC_FUNC(9154, MHalVpeIspInputConfig(pstChnRes->pIspCtx[0], &pstChnRes->stRealIspInputCfg));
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
                DBG_KMSG(9172, "chn %d MHalVpeSclInputConfig:  res: %u*%u, eCompressMode: %d, ePixelFormat: %d \n", pstChnRes->VpeCh,
                         pstSclRealPassRes->stSclRes.stSclInputCfg.u16Width, pstSclRealPassRes->stSclRes.stSclInputCfg.u16Height,
                         pstSclRealPassRes->stSclRes.stSclInputCfg.eCompressMode, pstSclRealPassRes->stSclRes.stSclInputCfg.ePixelFormat);
                MI_VPE_EXEC_FUNC(9176, MHalVpeSclInputConfig(pstSclRealPassRes->stSclRes.pSclCtx, &pstSclRealPassRes->stSclRes.stSclInputCfg));
            }
        }
        if (pstVpeChAttr->bEnLdc == TRUE)
        {
            MI_SYS_FrameBufExtraConfig_t stLdcInBufExtCfg;

            memset(&stLdcInBufExtCfg, 0, sizeof(stLdcInBufExtCfg));
            mi_ldc_CreateOneChannel(0, pstChnRes->VpeCh, &pstChnRes->stChnnAttr.stLdcAttr, NULL);
            mi_ldc_RegisterIsrCallBk(_MI_VPE_LdcIsrCallBack);
            mi_ldc_GetChannelParam(0, pstChnRes->VpeCh, &pstChnRes->stChnnPara.stLdcParam);
            pstChnRes->stLdcPassRes.bLdcCreat = TRUE;
            pstChnRes->stChnnPara.bEnLdc = TRUE;
            pstChnRes->stLdcPassRes.eLdcSkipMode = E_MI_SYS_PASS_SKIP_NONE;
            stLdcInBufExtCfg.u16BufHAlignment = 32;
            stLdcInBufExtCfg.u16BufVAlignment = 2;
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
        pstSclRealPassRes->u32VifChn = 0xffff;
        pstSclYuvRealPassRes->u32VifChn = 0xffff;
        for (u8SclId = 0; u8SclId < MI_VPE_MAX_SCL_NUM; u8SclId++)
        {
            CamOsAtomicSet(&pstSclRealPassRes->stPortDebugInfo[u8SclId].stAtomTask, 0);
            CamOsAtomicSet(&pstSclFramePassRes->stPortDebugInfo[u8SclId].stAtomTask, 0);
            CamOsAtomicSet(&pstSclYuvRealPassRes->stPortDebugInfo[u8SclId].stAtomTask, 0);
            pstSclRealPassRes->stSclRes.stSclPortRes[u8SclId].stRealPortMode.ePixelFormat = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
            pstSclFramePassRes->stSclRes.stSclPortRes[u8SclId].stRealPortMode.ePixelFormat = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
            pstSclYuvRealPassRes->stSclRes.stSclPortRes[u8SclId].stRealPortMode.ePixelFormat = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
        }
        pstSclRealPassRes->stIrPortRes.ePixelFormat = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
        pstSclRealPassRes->stVirPortRes.ePixelFormat = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX;
        CamOsAtomicSet(&pstSclRealPassRes->stPassDebugInfo.stAtomTask, 0);
        CamOsAtomicSet(&pstSclFramePassRes->stPassDebugInfo.stAtomTask, 0);
        CamOsAtomicSet(&pstSclYuvRealPassRes->stPassDebugInfo.stAtomTask, 0);
        CamOsAtomicSet(&pstChnRes->stLdcPassRes.stPassDebugInfo.stAtomTask, 0);
        for (u8PassId = 0; u8PassId < MI_VPE_MAX_PASS_NUM; u8PassId++)
        {
            if (pstDevRes->stDevDbgAttr.bPassUseCmdq[u8PassId] == TRUE)
            {
                if ((u8PassId == MI_VPE_SCL_REAL_PASSID || u8PassId == MI_VPE_SCL_YUVREAL_PASSID) && pstVpeChAttr->eRunningMode == E_MI_VPE_RUN_REALTIME_MODE)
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
        MI_VPE_CHN_UP_WRITE(9261, pstChnRes);
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(9266, "Invalid channel id: %d.\n", VpeCh);
    }
    DBG_EXIT(9269, "");

    return s32Ret;
}

MI_S32 _MI_VPE_DestroySclInst(MI_VPE_CHANNEL VpeCh, MI_U8 u8PassId)
{
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnRes = &pstDevRes->astChnRes[VpeCh];
    MI_VPE_IsrAttr_t *pstSclIsrRes = NULL;
    MHalVpeSclIrq_t *pstSclIrqMode = NULL;
    MI_VPE_SclRes_t *pstSclRes = NULL;

    if (u8PassId == MI_VPE_SCL_REAL_PASSID)
    {
        pstSclIsrRes = &pstDevRes->stSclRealIsr;
        pstSclIrqMode = &pstDevRes->stSclRealIrqMode;
        pstSclRes = &pstChnRes->stSclRealPassRes.stSclRes;
    }
    else if (u8PassId == MI_VPE_SCL_FRAME_PASSID)
    {
        pstSclIsrRes = &pstDevRes->stSclRdmaIsr;
        pstSclIrqMode = &pstDevRes->stSclRdmaIrqMode;
        pstSclRes = &pstChnRes->stSclFramePassRes.stSclRes;
    }
    else if (u8PassId == MI_VPE_SCL_YUVREAL_PASSID)
    {
        pstSclIsrRes = &pstDevRes->stSclYuvRealIsr;
        pstSclIrqMode = &pstDevRes->stSclYuvRealIrqMode;
        pstSclRes = &pstChnRes->stSclYuvRealRes.stSclRes;
    }
    if (pstSclRes->pSclCtx)
    {
        DBG_KMSG(9302, "chn %d, pass%d,MHalVpeDestroySclInstance : real instance ctx %p \n", VpeCh, u8PassId, pstSclRes->pSclCtx);
        MI_VPE_EXEC_FUNC(9303, MHalVpeDestroySclInstance(pstSclRes->pSclCtx));
        pstSclIsrRes->u32ChnNum--;
    }
    if (pstDevRes->bSupportIrq == TRUE)
    {
        if (pstSclIsrRes->u32ChnNum == 0 && pstSclIrqMode->u8En == TRUE)
        {
            pstSclIrqMode->u8En = FALSE;
            DBG_KMSG(9313, "chn %d, pass%d, MHalVpeSclEnableIrq irqmode0x%x, portmode 0x%0x, bEn %d \n", VpeCh, u8PassId, pstSclIrqMode->enIrqMode,
                     pstSclIrqMode->enOutputPort, pstSclIrqMode->u8En);
            MI_VPE_EXEC_FUNC(9315, MHalVpeSclEnableIrq(pstSclIrqMode));
        }
    }

    return TRUE;
}

MI_S32 MI_VPE_IMPL_DestroyChannel(MI_VPE_CHANNEL VpeCh)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8PortId = 0;
    MI_U8 u8AtomCnt = 0;
    MI_U8 u8IspChnId = 0;

    DBG_ENTER(9329, "chnl%d", VpeCh);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeCh].bCreated == TRUE)
    {
        MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];
        MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
        MI_VPE_SclRealPassRes_t *pstSclRealPassRes = &pstChnRes->stSclRealPassRes;
        MI_VPE_SclPassRes_t *pstSclFramePassRes = &pstChnRes->stSclFramePassRes;
        MI_VPE_SclPassRes_t *pstSclYuvRealPassRes = &pstChnRes->stSclYuvRealRes;

        MI_VPE_CHN_DOWN_WRITE(9339, pstChnRes);
        for (u8PortId = 0; u8PortId < MI_VPE_MAX_PASS_PORT_NUM; u8PortId++)
        {
            MI_VPE_PortRes_t *pstPortRes = &pstChnRes->stPortRes[u8PortId];

            if (pstPortRes->bEnable == TRUE)
                DBG_WRN(9346, "ChnId %d, PortId %d, not disable \n", VpeCh, u8PortId);
        }
        while (CamOsAtomicRead(&pstSclRealPassRes->stPassDebugInfo.stAtomTask) != 0 ||
               CamOsAtomicRead(&pstSclFramePassRes->stPassDebugInfo.stAtomTask) != 0 ||
               CamOsAtomicRead(&pstChnRes->stLdcPassRes.stPassDebugInfo.stAtomTask) != 0 ||
               CamOsAtomicRead(&pstSclYuvRealPassRes->stPassDebugInfo.stAtomTask) != 0)
        {
            if (u8AtomCnt++ >= 50)
            {
                DBG_WRN(9360, "try 50, pass atom(%d,%d,%d,%d) not ==0\n", CamOsAtomicRead(&pstSclRealPassRes->stPassDebugInfo.stAtomTask),
                        CamOsAtomicRead(&pstChnRes->stLdcPassRes.stPassDebugInfo.stAtomTask),
                        CamOsAtomicRead(&pstSclFramePassRes->stPassDebugInfo.stAtomTask),
                        CamOsAtomicRead(&pstSclYuvRealPassRes->stPassDebugInfo.stAtomTask));
                break;
            }
            CamOsMsSleep(1);
        }
        if (pstChnRes->stChnnAttr.eRunningMode & (E_MI_VPE_RUN_REALTIME_MODE | E_MI_VPE_RUN_CAM_MODE | E_MI_VPE_RUN_DVR_MODE))
        {
            MI_VPE_EXEC_FUNC(9371, _MI_VPE_DestroySclInst(VpeCh, MI_VPE_SCL_REAL_PASSID));
            MI_VPE_EXEC_FUNC(9372, _MI_VPE_DestroySclInst(VpeCh, MI_VPE_SCL_FRAME_PASSID));
            MI_VPE_EXEC_FUNC(9373, _MI_VPE_DestroySclInst(VpeCh, MI_VPE_SCL_YUVREAL_PASSID));
        }
        if (pstChnRes->stChnnAttr.eRunningMode & (E_MI_VPE_RUN_REALTIME_TOP_MODE | E_MI_VPE_RUN_CAM_TOP_MODE | E_MI_VPE_RUN_DVR_MODE))
        {
            if (pstChnRes->stChnnAttr.eRunningMode & E_MI_VPE_RUN_REALTIME_TOP_MODE)
            {
                DBG_KMSG(9380, "Isp pipe0 MHal_VIF_InputMask %u TRUE\n", pstSclRealPassRes->u32VifChn);
                MHal_VIF_InputMask(pstSclRealPassRes->u32VifChn, TRUE);
            }
            if (pstChnRes->stChnnAttr.u32ChnPortMode & 0xff00)
            {
                DBG_KMSG(9386, "Isp pipe2 MHal_VIF_InputMask %u TRUE\n", pstSclYuvRealPassRes->u32VifChn);
                MHal_VIF_InputMask(pstSclYuvRealPassRes->u32VifChn, TRUE);
            }
            if (pstChnRes->pIspPipe2Ctx)
            {
                DBG_KMSG(9392, "pipe2 MHalVpeDestroyIspInstance ctx %p \n", pstChnRes->pIspPipe2Ctx);
                MI_VPE_EXEC_FUNC(9393, MHalVpeDestroyIspInstance(pstChnRes->pIspPipe2Ctx));
                pstDevRes->stIspIsr.u32ChnNum--;
            }
            for (u8IspChnId = 0; u8IspChnId < MI_VPE_MAX_CHN_NUM; u8IspChnId++)
            {
                if (pstDevRes->astSubChnInfo[u8IspChnId].MainChnId == VpeCh)
                    pstDevRes->astSubChnInfo[u8IspChnId].bUsed = FALSE;
            }
            for (u8IspChnId = 0; u8IspChnId < pstChnRes->stChnnAttr.u32ChannelNum; u8IspChnId++)
            {
                DBG_KMSG(9407, "MHalVpeDestroyIspInstance ctx %p \n", pstChnRes->pIspCtx[u8IspChnId]);
                MI_VPE_EXEC_FUNC(9408, MHalVpeDestroyIspInstance(pstChnRes->pIspCtx[u8IspChnId]));
                pstDevRes->stIspIsr.u32ChnNum--;
            }
            if (pstDevRes->bSupportIrq == TRUE)
            {
                if (pstDevRes->stIspIsr.u32ChnNum == 0 && pstDevRes->stIspIsr.bEnIrq == TRUE)
                {
                    DBG_KMSG(9416, "Isp disenirq mode %d \n", pstDevRes->stIspIsr.u32IrqEnMode);
                    MI_VPE_EXEC_FUNC(9417, MHalVpeIspEnableIrq(pstDevRes->stIspIsr.u32IrqEnMode, FALSE));
                    pstDevRes->stIspIsr.bEnIrq = FALSE;
                }
            }
            if (pstChnRes->pstIspAfInfo)
                CamOsMemRelease(pstChnRes->pstIspAfInfo);
        }
        pstDevRes->u8CreateChnlNum--;
        pstChnRes->bCreated = FALSE;
        pstChnRes->eStatus = E_MI_VPE_CHANNEL_STATUS_DESTROYED;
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
        MI_VPE_CHN_UP_WRITE(9452, pstChnRes);
        memset(pstChnRes, 0, sizeof(MI_VPE_ChnRes_t));
        DBG_EXIT(9456, "");
        s32Ret = MI_SUCCESS;
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(9461, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_GetChannelAttr(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelAttr_t *pstVpeChAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(9470, "chnl%d\n", VpeCh);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeCh].bCreated == TRUE)
    {
        MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];

        MI_VPE_CHN_DOWN_WRITE(9476, pstChnRes);
        pstVpeChAttr->u16MaxW = pstChnRes->stChnnAttr.u16MaxW;
        pstVpeChAttr->u16MaxH = pstChnRes->stChnnAttr.u16MaxH;
        pstVpeChAttr->ePixFmt = pstChnRes->stChnnAttr.ePixFmt;
        pstVpeChAttr->eHDRType = pstChnRes->stChnnAttr.eHDRType;
        pstVpeChAttr->eSensorBindId = pstChnRes->stChnnAttr.u32SensorBindMask;
        pstVpeChAttr->bNrEn = pstChnRes->stChnnAttr.bNrEn;
        pstVpeChAttr->bEdgeEn = pstChnRes->stChnnAttr.bEdgeEn;
        pstVpeChAttr->bEsEn = pstChnRes->stChnnAttr.bEsEn;
        pstVpeChAttr->bContrastEn = pstChnRes->stChnnAttr.bContrastEn;
        pstVpeChAttr->bUvInvert = pstChnRes->stChnnAttr.bUvInvert;
        pstVpeChAttr->bRotation = pstChnRes->stChnnAttr.bRotation;
        pstVpeChAttr->eRunningMode = pstChnRes->stChnnAttr.eRunningMode;
        pstVpeChAttr->bEnLdc = pstChnRes->stChnnAttr.bEnLdc;
        pstVpeChAttr->u32ChnPortMode = pstChnRes->stChnnAttr.u32ChnPortMode;
        memcpy(&pstVpeChAttr->tIspInitPara, &pstChnRes->stChnnAttr.tIspInitPara, sizeof(MI_VPE_IspInitPara_t));
        memcpy(&pstVpeChAttr->stLdcAttr, &pstChnRes->stChnnAttr.stLdcAttr, sizeof(MI_VPE_LdcAttr_t));
        MI_VPE_CHN_UP_WRITE(9493, pstChnRes);
        s32Ret = MI_SUCCESS;
        DBG_EXIT(9496, "chnl%d, Max(%dx%d), pixel %d,HDRType %d,eSensorBindId %d,PqEn(%d, %d, %d, %d,%d), rotatio %d,RunMode %d,eLdc %d,ChnPortMode %d\n",
                 VpeCh, pstVpeChAttr->u16MaxW, pstVpeChAttr->u16MaxH, pstVpeChAttr->ePixFmt, pstVpeChAttr->eHDRType, pstVpeChAttr->eSensorBindId,
                 pstVpeChAttr->bNrEn, pstVpeChAttr->bEdgeEn, pstVpeChAttr->bEsEn, pstVpeChAttr->bContrastEn, pstVpeChAttr->bUvInvert,
                 pstVpeChAttr->bRotation, pstVpeChAttr->eRunningMode, pstVpeChAttr->bEnLdc, pstVpeChAttr->u32ChnPortMode);
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(9503, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_SetChannelAttr(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelAttr_t *pstVpeChAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];

    DBG_ENTER(9514, "chnl%d, Max(%dx%d), RunMode %d, PqEn(%d, %d, %d, %d,%d)\n", VpeCh, pstVpeChAttr->u16MaxW, pstVpeChAttr->u16MaxH,
              pstVpeChAttr->eRunningMode, pstVpeChAttr->bNrEn, pstVpeChAttr->bEdgeEn, pstVpeChAttr->bEsEn, pstVpeChAttr->bContrastEn,
              pstVpeChAttr->bUvInvert);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeCh].bCreated == TRUE)
    {
        MI_VPE_CHN_DOWN_WRITE(9521, pstChnRes);
        if (pstChnRes->stChnnAttr.u16MaxW != pstVpeChAttr->u16MaxW || pstChnRes->stChnnAttr.u16MaxH != pstVpeChAttr->u16MaxH)
        {
            DBG_ERR(9525, "Channel id: %d illegal params. Try to change static params(MaxW/MaxH).\n", VpeCh);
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
            DBG_EXIT(9536, "");
        }
        MI_VPE_CHN_UP_WRITE(9538, pstChnRes);
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(9543, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_StartChannel(MI_VPE_CHANNEL VpeCh)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnRes = &pstDevRes->astChnRes[VpeCh];

    DBG_ENTER(9555, "chnl%d\n", VpeCh);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && pstChnRes->bCreated == TRUE)
    {
        MI_VPE_CHN_DOWN_WRITE(9561, pstChnRes);
        if (pstChnRes->eStatus == E_MI_VPE_CHANNEL_STATUS_START)
        {
            MI_VPE_CHN_UP_WRITE(9564, pstChnRes);
            return MI_ERR_VPE_BUSY;
        }
        pstChnRes->eStatus = E_MI_VPE_CHANNEL_STATUS_START;
        pstChnRes->u32DropEndCnt = pstChnRes->u64ChnFrameCnt + gu32DefaultDropNum;
        MI_SYS_BUG_ON(9571, MI_SUCCESS != mi_sys_EnableInputPort(pstDevRes->hMiDev, VpeCh, -1, 0));
        pstChnRes->stSclRealPassRes.bEnInput[0] = TRUE;
        if (pstChnRes->stChnnAttr.bEnLdc == TRUE)
        {
            pstChnRes->stLdcPassRes.bEnInput[0] = TRUE;
            MI_SYS_BUG_ON(9578, MI_SUCCESS != mi_sys_EnableInputPort(pstDevRes->hMiDev, VpeCh, MI_VPE_LDC_PASSID, 0));
        }
        if (pstChnRes->stSclFramePassRes.stSclRes.u32SclOutPutMode)
        {
            if (pstChnRes->stSclFramePassRes.bEnInput[1] == FALSE)
            {
                MI_SYS_BUG_ON(9585, MI_SUCCESS != mi_sys_EnableInputPort(pstDevRes->hMiDev, VpeCh, MI_VPE_SCL_FRAME_PASSID, 0));
                pstChnRes->stSclFramePassRes.bEnInput[0] = TRUE;
            }
        }
        MI_SYS_BUG_ON(9589, MI_SUCCESS != mi_sys_EnableChannel(pstDevRes->hMiDev, VpeCh));
        if (pstChnRes->stSclRealPassRes.stIspPortRes.bEnable == TRUE)
            MI_SYS_BUG_ON(9593, MI_SUCCESS != mi_sys_EnableOutputPort(pstDevRes->hMiDev, VpeCh, MI_VPE_SCL_REAL_PASSID, MI_VPE_SCLREALPASS_ISPPORTID));
        if (pstChnRes->stChnnPara.bEnLdc && pstChnRes->stLdcPassRes.bLdcCreat && pstChnRes->stChnnAttr.stLdcAttr.eMode == E_MI_VPE_LDC_MODE_DIS)
        {
            MI_SYS_BUG_ON(9599, MI_SUCCESS != mi_ldc_StartChannel(0, VpeCh));
        }
        MI_VPE_SetEnqueueMsg(VpeCh, FALSE);
        MI_VPE_CHN_UP_WRITE(9603, pstChnRes);
        s32Ret = MI_SUCCESS;
        DBG_EXIT(9606, "");
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(9611, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_StopChannel(MI_VPE_CHANNEL VpeCh)
{
    MI_S32 s32Ret = MI_SUCCESS, s32AtomCnt = 0;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    DBG_ENTER(9622, "chnl%d\n", VpeCh);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && pstDevRes->astChnRes[VpeCh].bCreated == TRUE)
    {
        MI_VPE_ChnRes_t *pstChnRes = &pstDevRes->astChnRes[VpeCh];
        MI_VPE_SclRealPassRes_t *pstSclRealPassRes = &pstChnRes->stSclRealPassRes;
        MI_VPE_SclPassRes_t *pstSclFramePassRes = &pstChnRes->stSclFramePassRes;
        MI_VPE_SclPassRes_t *pstSclYuvRealPassRes = &pstChnRes->stSclYuvRealRes;

        MI_VPE_CHN_DOWN_WRITE(9631, pstChnRes);
        if (pstChnRes->eStatus != E_MI_VPE_CHANNEL_STATUS_START)
        {
            MI_VPE_CHN_UP_WRITE(9635, pstChnRes);
            return MI_ERR_VPE_BUSY;
        }
        pstChnRes->eStatus = E_MI_VPE_CHANNEL_STATUS_STOP;
        MI_VPE_SetEnqueueMsg(VpeCh, FALSE);
        MI_VPE_CHN_UP_WRITE(9642, pstChnRes);
        while (CamOsAtomicRead(&pstSclRealPassRes->stPassDebugInfo.stAtomTask) != 0 ||
               CamOsAtomicRead(&pstSclFramePassRes->stPassDebugInfo.stAtomTask) != 0 ||
               CamOsAtomicRead(&pstChnRes->stLdcPassRes.stPassDebugInfo.stAtomTask) != 0 ||
               CamOsAtomicRead(&pstSclYuvRealPassRes->stPassDebugInfo.stAtomTask) != 0)
        {
            if (s32AtomCnt++ >= 50)
            {
                DBG_WRN(9655, "try 50, pass atom(%d,%d,%d,%d) not ==0\n", CamOsAtomicRead(&pstSclRealPassRes->stPassDebugInfo.stAtomTask),
                        CamOsAtomicRead(&pstChnRes->stLdcPassRes.stPassDebugInfo.stAtomTask),
                        CamOsAtomicRead(&pstSclFramePassRes->stPassDebugInfo.stAtomTask),
                        CamOsAtomicRead(&pstSclYuvRealPassRes->stPassDebugInfo.stAtomTask));
                break;
            }
            CamOsMsSleep(20);
        }
        if (pstChnRes->stChnnPara.bEnLdc && pstChnRes->stLdcPassRes.bLdcCreat && pstChnRes->stChnnAttr.stLdcAttr.eMode == E_MI_VPE_LDC_MODE_DIS)
        {
            MI_SYS_BUG_ON(9668, MI_SUCCESS != mi_ldc_StopChannel(0, VpeCh));
        }
        MI_SYS_BUG_ON(9671, MI_SUCCESS != mi_sys_DisableChannel(pstDevRes->hMiDev, VpeCh));
        MI_SYS_BUG_ON(9672, MI_SUCCESS != mi_sys_DisableInputPort(pstDevRes->hMiDev, VpeCh, -1, 0));
        if (pstSclRealPassRes->stIspPortRes.bEnable == TRUE)
            MI_SYS_BUG_ON(9675, MI_SUCCESS != mi_sys_DisableOutputPort(pstDevRes->hMiDev, VpeCh, MI_VPE_SCL_REAL_PASSID, MI_VPE_SCLREALPASS_ISPPORTID));
        pstSclRealPassRes->stPassDebugInfo.u64LastTaskDoneTime = 0;
        pstSclFramePassRes->stPassDebugInfo.u64LastTaskDoneTime = 0;
        pstChnRes->stLdcPassRes.stPassDebugInfo.u64LastTaskDoneTime = 0;
        pstSclYuvRealPassRes->stPassDebugInfo.u64LastTaskDoneTime = 0;
        s32Ret = MI_SUCCESS;
        DBG_EXIT(9682, "");
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_SetChannelParam(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelPara_t *pstVpeParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    DBG_ENTER(9693, "chnl%d e3DNRLevel = %d, eHDRType = %d, mirror %d, flip %d, benldc %d\n", VpeCh, pstVpeParam->e3DNRLevel, pstVpeParam->eHDRType,
              pstVpeParam->bMirror, pstVpeParam->bFlip, pstVpeParam->bEnLdc);
    if (VpeCh < MI_VPE_MAX_CHN_NUM)
    {
        pstChnRes->VpeCh = VpeCh;
        MI_VPE_CHN_DOWN_WRITE(9701, pstChnRes);
        if (pstVpeParam->e3DNRLevel < E_MI_VPE_3DNR_LEVEL3)
        {
            pstChnRes->bSetParam = TRUE;
            if (pstChnRes->eRotationType != E_MI_SYS_ROTATE_NONE && pstVpeParam->e3DNRLevel == E_MI_VPE_3DNR_LEVEL_OFF)
            {
                DBG_ERR(9710, "Rotation %d must 3dnr level %d > 0, use default 3dnrlevel 1 \n", pstChnRes->eRotationType, pstVpeParam->e3DNRLevel);
                pstVpeParam->e3DNRLevel = E_MI_VPE_3DNR_LEVEL1;
            }
        }
        else
        {
            DBG_WRN(9717, "Channel id: %d illegal params, 3dnr level %d.\n", VpeCh, pstVpeParam->e3DNRLevel);
            pstChnRes->bSetParam = TRUE;
            pstVpeParam->e3DNRLevel = E_MI_VPE_3DNR_LEVEL3;
        }
        if (pstVpeParam->eHDRType < E_MI_VPE_HDR_TYPE_MAX)
        {
            pstChnRes->bSetParam = TRUE;
        }
        else
        {
            DBG_WRN(9729, "Channel id: %d illegal params, hdr  %d.\n", VpeCh, pstVpeParam->eHDRType);
            pstVpeParam->eHDRType = E_MI_VPE_HDR_TYPE_OFF;
        }
        if (pstVpeParam->bEnLdc == TRUE)
        {
            if (pstChnRes->stLdcPassRes.bLdcCreat == FALSE)
            {
                mi_ldc_CreateOneChannel(0, pstChnRes->VpeCh, &pstChnRes->stChnnAttr.stLdcAttr, &pstVpeParam->stLdcParam);
                mi_ldc_RegisterIsrCallBk(_MI_VPE_LdcIsrCallBack);
                pstChnRes->stSclRealPassRes.stIspPortRes.ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
                pstChnRes->stPortRes[3].u8PassId = MI_VPE_LDC_PASSID;
                pstChnRes->stPortRes[3].u8PassPortId = 0;
                pstChnRes->stSclRealPassRes.stIspPortRes.bEnable = TRUE;
                if (pstDevRes->stIspIsr.bEnIrq == FALSE)
                {
                    DBG_KMSG(9754, "Isp enirq mode %d \n", pstDevRes->stIspIsr.u32IrqEnMode);
                    MI_VPE_EXEC_FUNC(9755, MHalVpeIspEnableIrq(pstDevRes->stIspIsr.u32IrqEnMode, TRUE));
                    pstDevRes->stIspIsr.bEnIrq = TRUE;
                }
                pstChnRes->stLdcPassRes.bLdcCreat = TRUE;
            }
            else
            {
                mi_ldc_SetChnParam(0, pstChnRes->VpeCh, &pstChnRes->stChnnAttr.stLdcAttr, &pstVpeParam->stLdcParam);
            }
            if (!pstChnRes->stChnnAttr.bForceOutputBufBeforeLDC)
            {
                pstChnRes->stPortRes[3].u8PassId = MI_VPE_LDC_PASSID;
                pstChnRes->stPortRes[3].u8PassPortId = 0;
            }
            else
            {
                pstChnRes->stPortRes[3].u8PassId = MI_VPE_SCL_REAL_PASSID;
                pstChnRes->stPortRes[3].u8PassPortId = MI_VPE_SCLREALPASS_ISPPORTID;
            }
            pstChnRes->stLdcPassRes.eLdcSkipMode = E_MI_SYS_PASS_SKIP_NONE;
        }
        else
        {
            pstChnRes->stLdcPassRes.eLdcSkipMode = E_MI_SYS_PASS_SKIP_PERSISTENT;
            pstChnRes->stSclRealPassRes.stIspPortRes.ePixelFormat = pstDevRes->stDevDbgAttr.eSclRdmaPixel;
            pstChnRes->stPortRes[3].u8PassId = MI_VPE_SCL_REAL_PASSID;
            pstChnRes->stPortRes[3].u8PassPortId = MI_VPE_SCLREALPASS_ISPPORTID;
            memset(&pstChnRes->stCropWin, 0, sizeof(MI_SYS_WindowRect_t));
        }
        if (pstChnRes->bRealIspMirror != pstVpeParam->bMirror || pstChnRes->bRealIspFlip != pstVpeParam->bFlip)
            pstChnRes->u32DropEndCnt = pstChnRes->u64ChnFrameCnt + 1;
        memcpy(&pstChnRes->stChnnPara, pstVpeParam, sizeof(MI_VPE_ChannelPara_t));
        s32Ret = MI_SUCCESS;
        DBG_EXIT(9794, "");
        MI_VPE_CHN_UP_WRITE(9795, pstChnRes);
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(9800, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_GetChannelParam(MI_VPE_CHANNEL VpeCh, MI_VPE_ChannelPara_t *pstVpeParam)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];

    DBG_ENTER(9810, "chnl%d\n", VpeCh);
    if (VpeCh < MI_VPE_MAX_CHN_NUM)
    {
        MI_VPE_CHN_DOWN_WRITE(9816, pstChnRes);
        memcpy(pstVpeParam, &pstChnRes->stChnnPara, sizeof(MI_VPE_ChannelPara_t));
        memset(&pstChnRes->stChnnPara.stLdcParam.stDispMapInfo, 0, sizeof(MI_LDC_DisplacementMapInfo_t));
        pstChnRes->stChnnPara.stLdcParam.pConfigAddr = NULL;
        pstChnRes->stChnnPara.stLdcParam.u32ConfigSize = 0;
        MI_VPE_CHN_UP_WRITE(9822, pstChnRes);
        s32Ret = MI_SUCCESS;
        DBG_EXIT(9825, "");
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(9830, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_SetChannelCrop(MI_VPE_CHANNEL VpeCh, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];

    DBG_ENTER(9840, "chnl%d, crop(%d, %d, %d, %d)\n", VpeCh, pstCropInfo->u16X, pstCropInfo->u16Y, pstCropInfo->u16Width, pstCropInfo->u16Height);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && pstChnRes->bCreated == TRUE)
    {
        MI_VPE_CHN_DOWN_WRITE(9846, pstChnRes);
        if (pstChnRes->stCropWin.u16X != pstCropInfo->u16X || pstChnRes->stCropWin.u16Y != pstCropInfo->u16Y ||
            pstChnRes->stCropWin.u16Width != pstCropInfo->u16Width || pstChnRes->stCropWin.u16Height != pstCropInfo->u16Height)
        {
            pstChnRes->stCropWin.u16X = MI_VPE_ALIGN(pstCropInfo->u16X, 2);
            pstChnRes->stCropWin.u16Y = MI_VPE_ALIGN(pstCropInfo->u16Y, 2);
            pstChnRes->stCropWin.u16Width = pstCropInfo->u16Width & ~1;
            pstChnRes->stCropWin.u16Height = pstCropInfo->u16Height & ~1;
            s32Ret = MI_SUCCESS;
        }
        else
        {
            s32Ret = MI_SUCCESS;
            DBG_EXIT(9864, "");
        }
        MI_VPE_CHN_UP_WRITE(9867, pstChnRes);
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(9872, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_GetChannelCrop(MI_VPE_CHANNEL VpeCh, MI_SYS_WindowRect_t *pstCropInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];

    DBG_ENTER(9882, "chnl%d\n", VpeCh);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && pstChnRes->bCreated == TRUE)
    {
        MI_VPE_CHN_DOWN_WRITE(9888, pstChnRes);
        memcpy(pstCropInfo, &pstChnRes->stCropWin, sizeof(MI_SYS_WindowRect_t));
        MI_VPE_CHN_UP_WRITE(9890, pstChnRes);
        s32Ret = MI_SUCCESS;
        DBG_EXIT(9893, "");
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(9898, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_GetChannelRegionLuma(MI_VPE_CHANNEL VpeCh, MI_VPE_RegionInfo_t *pstRegionInfo, MI_U32 *pu32LumaData, MI_S32 s32MilliSec)
{
    DBG_ENTER(9907, "");
    DBG_EXIT(9909, "");

    return MI_SUCCESS;
}

MI_S32 MI_VPE_IMPL_SetChannelRotation(MI_VPE_CHANNEL VpeCh, MI_SYS_Rotate_e eType)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(9918, "chnl%d, RotType %d\n", VpeCh, eType);
    if (VpeCh < MI_VPE_MAX_CHN_NUM)
    {
        MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];

        MI_VPE_CHN_DOWN_WRITE(9924, pstChnRes);
        if (eType < E_MI_SYS_ROTATE_NUM)
        {
            if (pstChnRes->eRotationType != eType)
                pstChnRes->u32DropEndCnt = pstChnRes->u64ChnFrameCnt + 1;
            pstChnRes->eRotationType = eType;
        }
        else
        {
            DBG_ERR(9927, "rot %d, not valid \n", eType);
        }
        if (pstChnRes->bSetParam == TRUE && pstChnRes->stChnnPara.e3DNRLevel == E_MI_VPE_3DNR_LEVEL_OFF && eType != E_MI_SYS_ROTATE_NONE)
        {
            DBG_ERR(9943, "Rotation %d must 3dnr level %d > 0, please use MI_VPE_SetChannelParam Set \n", eType, pstChnRes->stChnnPara.e3DNRLevel);
            pstChnRes->eRotationType = E_MI_SYS_ROTATE_NONE;
        }
        MI_VPE_CHN_UP_WRITE(9948, pstChnRes);
        s32Ret = MI_SUCCESS;
        DBG_EXIT(9950, "");
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(9955, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_GetChannelRotation(MI_VPE_CHANNEL VpeCh, MI_SYS_Rotate_e *pType)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(9964, "chnl %d\n", VpeCh);
    if (VpeCh < MI_VPE_MAX_CHN_NUM)
    {
        MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];

        MI_VPE_CHN_DOWN_WRITE(9970, pstChnRes);
        *pType = pstChnRes->eRotationType;
        MI_VPE_CHN_UP_WRITE(9972, pstChnRes);
        s32Ret = MI_SUCCESS;
        DBG_EXIT(9975, "");
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(9980, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 _MI_VPE_EnablePassPort(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_BOOL bEn)
{
    MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];
    MI_U8 u8PassPortId = pstChnRes->stPortRes[VpePort].u8PassPortId;

    if (pstChnRes->stPortRes[VpePort].u8PassId == MI_VPE_SCL_REAL_PASSID)
    {
        if (u8PassPortId == MI_VPE_SCLREALPASS_ISPPORTID)
        {
            pstChnRes->stSclRealPassRes.stIspPortRes.bEnable = bEn;
        }
        else if (u8PassPortId == MI_VPE_SCLREALPASS_IRPORTID)
        {
            pstChnRes->stSclRealPassRes.stIrPortRes.bEnable = bEn;
        }
        else if (u8PassPortId == 0xff)
        {
            pstChnRes->stSclRealPassRes.stVirPortRes.bEnable = bEn;
        }
        else
        {
            MI_U8 u8SclId = pstChnRes->stPortRes[VpePort].u8MhalSclId;

            pstChnRes->stSclRealPassRes.stSclRes.stSclPortRes[u8SclId].bEnable = bEn;
            pstChnRes->stMhalSclPortInfo[u8SclId].bEnable = bEn;
        }
    }
    else if (pstChnRes->stPortRes[VpePort].u8PassId == MI_VPE_SCL_FRAME_PASSID)
    {
        MI_U8 u8SclId = pstChnRes->stPortRes[VpePort].u8MhalSclId;

        MI_SYS_BUG_ON(10009, u8SclId >= MI_VPE_MAX_SCL_NUM);
        pstChnRes->stSclFramePassRes.stSclRes.stSclPortRes[u8SclId].bEnable = bEn;
        pstChnRes->stMhalSclPortInfo[u8SclId].bEnable = bEn;
    }
    else if (pstChnRes->stPortRes[VpePort].u8PassId == MI_VPE_LDC_PASSID)
    {
        MI_SYS_BUG_ON(10016, u8PassPortId > 0);
        pstChnRes->stLdcPassRes.bPortEn = bEn;
    }
    else if (pstChnRes->stPortRes[VpePort].u8PassId == MI_VPE_SCL_YUVREAL_PASSID)
    {
        MI_U8 u8SclId = pstChnRes->stPortRes[VpePort].u8MhalSclId;

        MI_SYS_BUG_ON(10022, u8SclId >= MI_VPE_MAX_SCL_NUM);
        pstChnRes->stSclYuvRealRes.stSclRes.stSclPortRes[u8SclId].bEnable = bEn;
        pstChnRes->stMhalSclPortInfo[u8SclId].bEnable = bEn;
    }

    return MI_SUCCESS;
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
    DBG_ENTER(10041, "chnl %d, port %d\n", VpeCh, VpePort);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && pstChnRes->bCreated == TRUE)
    {
        if (VpePort < MI_VPE_MAX_PASS_PORT_NUM)
        {
            MI_VPE_CHN_DOWN_WRITE(10048, pstChnRes);
            if (pstChnRes->stPortRes[VpePort].bEnable == FALSE)
            {
                MI_U8 u8PassPortId = pstChnRes->stPortRes[VpePort].u8PassPortId;

                if (VpePort == 4)
                {
                    MI_BOOL bExtPortEn = FALSE;

                    for (i = 0; i < MI_VPE_MAX_SCL_NUM; i++)
                        bExtPortEn |= pstChnRes->stSclRealPassRes.stSclRes.stSclPortRes[i].bEnable;
                    bExtPortEn |= pstChnRes->stSclRealPassRes.stIspPortRes.bEnable;
                    if (bExtPortEn == FALSE)
                        DBG_ERR(10064, "can not only enable port 4 (IR port) \n");
                    mi_sys_SetOutputPortBufClearConf(pstDevRes->hMiDev, VpeCh, pstChnRes->stPortRes[VpePort].u8PassId, u8PassPortId, TRUE);
                }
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
                    if (bIsVirPort == TRUE && pstChnRes->s32VirSrcPort[i] < (MI_U32)MI_VPE_MAX_PASS_PORT_NUM)
                    {
                        _MI_VPE_GetSclResForMhalPort(VpeCh, pstChnRes->s32VirSrcPort[i], &pstSclPortRes);
                        if (pstSclPortRes->stPortMode.u16Width == 0 || pstSclPortRes->stPortMode.u16Height == 0)
                            DBG_WRN(10086, "_MI_VPE_SetDefPortSize, src sclid %d \n", pstChnRes->s32VirSrcPort[i]);
                    }
                }
                MI_SYS_BUG_ON(10091, MI_SUCCESS != mi_sys_EnableOutputPort(pstDevRes->hMiDev, VpeCh, pstChnRes->stPortRes[VpePort].u8PassId, u8PassPortId));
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
                DBG_WRN(10104, "the port has been enabled\n");
            }
            MI_VPE_CHN_UP_WRITE(10106, pstChnRes);
            s32Ret = MI_SUCCESS;
            DBG_EXIT(10109, "");
        }
        else
        {
            s32Ret = MI_ERR_VPE_INVALID_PORTID;
            DBG_ERR(10114, "Invalid port id: %d.\n", VpePort);
        }
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(10120, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_DisablePort(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort)
{
    MI_S32 s32Ret = MI_SUCCESS, s32AtomCnt = 0;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnRes = &pstDevRes->astChnRes[VpeCh];
    MI_VPE_PortRes_t *pstPortRes = NULL;

    DBG_ENTER(10132, "chnl %d, port %d\n", VpeCh, VpePort);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && pstChnRes->bCreated == TRUE)
    {
        if (VpePort < MI_VPE_MAX_PASS_PORT_NUM)
        {
            pstPortRes = &pstChnRes->stPortRes[VpePort];
            if (pstPortRes->bEnable == TRUE)
            {
                CamOsAtomic_t *pAtom = (pstPortRes->u8PassId == MI_VPE_SCL_REAL_PASSID) ? &pstChnRes->stSclRealPassRes.stPortDebugInfo[pstPortRes->u8PassPortId].stAtomTask :
                                       (pstPortRes->u8PassId == MI_VPE_LDC_PASSID) ? &pstChnRes->stLdcPassRes.stPortDebugInfo.stAtomTask :
                                       (pstPortRes->u8PassId == MI_VPE_SCL_FRAME_PASSID) ? &pstChnRes->stSclFramePassRes.stPortDebugInfo[pstPortRes->u8PassPortId].stAtomTask :
                                       &pstChnRes->stSclYuvRealRes.stPortDebugInfo[pstPortRes->u8PassPortId].stAtomTask;
                MI_VPE_SclPortRes_t *pstSclPortRes = NULL;

                MI_VPE_CHN_DOWN_WRITE(10151, pstChnRes);
                pstPortRes->bEnable = FALSE;
                _MI_VPE_EnablePassPort(VpeCh, VpePort, FALSE);
                if (pstPortRes->u8MhalSclId < MI_VPE_MAX_SCL_NUM)
                {
                    _MI_VPE_GetSclResForMiPort(VpeCh, VpePort, &pstSclPortRes);
                    if (pstSclPortRes->pVirZoomTable || pstSclPortRes->phyZoomTableAddr)
                    {
                        _MI_VPE_IMPL_MiSysUnMap(pstSclPortRes->pVirZoomTable);
                        _MI_VPE_IMPL_MiSysFree(pstSclPortRes->phyZoomTableAddr);
                        pstSclPortRes->pVirZoomTable = NULL;
                        pstSclPortRes->phyZoomTableAddr = 0;
                        pstSclPortRes->bSetPortCrop = FALSE;
                    }
                }
                MI_VPE_CHN_UP_WRITE(10169, pstChnRes);
                while (CamOsAtomicRead(pAtom) != 0)
                {
                    if (s32AtomCnt++ >= 50)
                    {
                        DBG_WRN(10179, "chn%d port%d try 100ms, mhal not return buffer\n", VpeCh, VpePort);
                        break;
                    }
                    CamOsMsSleep(2);
                }
                MI_SYS_BUG_ON(10187, MI_SUCCESS != mi_sys_DisableOutputPort(pstDevRes->hMiDev, VpeCh, pstChnRes->stPortRes[VpePort].u8PassId, pstChnRes->stPortRes[VpePort].u8PassPortId));
            }
            else
            {
                DBG_WRN(10191, "the port has not been enabled\n");
            }
            s32Ret = MI_SUCCESS;
            DBG_EXIT(10195, "");
        }
        else
        {
            s32Ret = MI_ERR_VPE_INVALID_PORTID;
            DBG_ERR(10200, "Invalid port id: %d.\n", VpePort);
        }
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(10206, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_SetPortMode(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_VPE_PortMode_t *pstVpeMode)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    DBG_ENTER(10216, "chnl %d, port %d, size(%dx%d), pixel %d, compress %d, bmirror %d, bflip %d\n", VpeCh, VpePort, pstVpeMode->u16Width, pstVpeMode->u16Height,
              pstVpeMode->ePixelFormat, pstVpeMode->eCompressMode, pstVpeMode->bMirror, pstVpeMode->bFlip);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && pstDevRes->astChnRes[VpeCh].bCreated == TRUE)
    {
        MI_VPE_ChnRes_t *pstChnRes = &pstDevRes->astChnRes[VpeCh];

        if (VpePort >= MI_VPE_MAX_PASS_PORT_NUM)
        {
            s32Ret = MI_ERR_VPE_INVALID_PORTID;
            DBG_ERR(10226, "Invalid port id: %d.\n", VpePort);
        }
        if (VpePort == 3)
        {
            if (pstChnRes->stSclFramePassRes.stSclRes.u32SclOutPutMode == 0 && pstChnRes->stChnnAttr.bEnLdc == FALSE &&
                (pstVpeMode->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || pstVpeMode->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 ||
                 pstVpeMode->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422))
                pstChnRes->stSclRealPassRes.stIspPortRes.ePixelFormat = pstVpeMode->ePixelFormat;
            else
                DBG_WRN(10241, "port %d, scl frame output mode 0x%x, benldc %d, pixel format %d, sclframe only use yuv422/yuv420\n", VpePort,
                        pstChnRes->stSclFramePassRes.stSclRes.u32SclOutPutMode, pstChnRes->stChnnAttr.bEnLdc, pstVpeMode->ePixelFormat);
            pstChnRes->stSclRealPassRes.stIspPortRes.stPortSize.u16Width = pstVpeMode->u16Width;
            pstChnRes->stSclRealPassRes.stIspPortRes.stPortSize.u16Height = pstVpeMode->u16Height;
            return MI_SUCCESS;
        }
        else if (VpePort == 4)
        {
            DBG_WRN(10250, "port %d, ir port, width/height is src/2, pixel yuv420 nv12, auto set by internel \n", VpePort);
            pstChnRes->stSclRealPassRes.stIrPortRes.stPortSize.u16Width = pstVpeMode->u16Width;
            pstChnRes->stSclRealPassRes.stIrPortRes.stPortSize.u16Height = pstVpeMode->u16Height;
            return MI_SUCCESS;
        }
        else if (VpePort == 0xff)
        {
            DBG_WRN(10257, "port %d, VirPort, width/height/pixel is from source\n", VpePort);
            return s32Ret;
        }
        if (pstChnRes->stPortRes[VpePort].u8MhalSclId < MI_VPE_MAX_SCL_NUM)
        {
            MI_VPE_SclPortRes_t *pstSclPortRes = NULL;

            if (pstVpeMode->u16Width == 0 || pstVpeMode->u16Height == 0)
            {
                DBG_ERR(10265, "set chn %d, port %d, width %d, height %d not support \n", VpeCh, VpePort, pstVpeMode->u16Width, pstVpeMode->u16Height);
                return MI_ERR_VPE_INVALID_PORTID;
            }
            _MI_VPE_GetSclResForMiPort(VpeCh, VpePort, &pstSclPortRes);
            MI_SYS_BUG_ON(10271, VpePort != 3 && pstSclPortRes == NULL);
            MI_VPE_CHN_DOWN_WRITE(10273, pstChnRes);
            if (pstChnRes->stChnnAttr.eRunningMode & (E_MI_VPE_RUN_REALTIME_MODE | E_MI_VPE_RUN_CAM_MODE | E_MI_VPE_RUN_DVR_MODE))
            {
                memcpy(&pstSclPortRes->stPortMode, pstVpeMode, sizeof(MI_VPE_PortMode_t));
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
                DBG_EXIT(10292, "");
            }
            MI_VPE_CHN_UP_WRITE(10294, pstChnRes);
        }
        else
        {
            s32Ret = MI_ERR_VPE_INVALID_PORTID;
            DBG_ERR(10299, "Invalid port id: %d.\n", VpePort);
        }
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(10306, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_GetPortMode(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_VPE_PortMode_t *pstVpeMode)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(10315, "chnl%d, port%d\n", VpeCh, VpePort);
    memset(pstVpeMode, 0, sizeof(MI_VPE_PortMode_t));
    if (VpeCh < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeCh].bCreated == TRUE)
    {
        MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];

        if (VpePort < MI_VPE_MAX_PASS_PORT_NUM)
        {
            MI_VPE_PortRes_t *pstPortRes = &pstChnRes->stPortRes[VpePort];
            MI_U8 u8Passid = pstPortRes->u8PassId;

            if (VpePort == 3)
            {
                if (u8Passid == MI_VPE_SCL_REAL_PASSID)
                {
                    pstVpeMode->u16Width = pstChnRes->stSclRealPassRes.stIspPortRes.stPortSize.u16Width;
                    pstVpeMode->u16Height = pstChnRes->stSclRealPassRes.stIspPortRes.stPortSize.u16Height;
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
            else if (VpePort == 4)
            {
                pstVpeMode->u16Width = pstChnRes->stSclRealPassRes.stIrPortRes.stPortSize.u16Width;
                pstVpeMode->u16Height = pstChnRes->stSclRealPassRes.stIrPortRes.stPortSize.u16Height;
                pstVpeMode->ePixelFormat = pstChnRes->stSclRealPassRes.stIrPortRes.ePixelFormat;
            }
            else if (pstPortRes->u8MhalSclId >= MI_VPE_MAX_SCL_NUM)
            {
                DBG_ERR(10371, "Invalid port id: %d.\n", VpePort);
            }
            else
            {
                MI_VPE_SclPortRes_t *pstSclPortRes = NULL;

                _MI_VPE_GetSclResForMiPort(VpeCh, VpePort, &pstSclPortRes);
                MI_SYS_BUG_ON(10363, VpePort != 3 && pstSclPortRes == NULL);
                MI_VPE_CHN_DOWN_WRITE(10365, pstChnRes);
                memcpy(pstVpeMode, &pstSclPortRes->stPortMode, sizeof(MI_VPE_PortMode_t));
                MI_VPE_CHN_UP_WRITE(10367, pstChnRes);
            }
            s32Ret = MI_SUCCESS;
            DBG_EXIT(10375, "");
        }
        else
        {
            s32Ret = MI_ERR_VPE_INVALID_PORTID;
            DBG_ERR(10380, "Invalid port id: %d.\n", VpePort);
        }
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(10386, "Invalid channel id: %d.\n", VpeCh);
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

    DBG_ENTER(10538, "size %d \n", u32Size);
    _MI_VPE_IMPL_MiSysAlloc("IspApiDataBuf", u32Size, &phyaddr);
    if (!phyaddr)
    {
        DBG_ERR(10543, "ALLOC fail, size %d \n", u32Size);
        goto ALLOC_ERR;
    }
    mi_sys_Mmap(phyaddr, u32Size, &p_user, FALSE);
    if (p_user == NULL)
    {
        DBG_ERR(10551, "map user fail \n");
        goto MMAP_ERR;
    }
    p_kern = mi_sys_Vmap(phyaddr, u32Size, FALSE);
    if (p_kern == NULL)
    {
        DBG_ERR(10560, "unvmap p_kern fail \n");
        goto VMAP_ERR;
    }
    if (pHashEntry == NULL)
    {
        DBG_ERR(10570, "HASH entry is null \n");
        goto HASH_ERR;
    }
    pHashEntry->user_ptr = p_user;
    pHashEntry->kern_ptr = p_kern;
    pHashEntry->phyaddr = phyaddr;
    pHashEntry->u32size = u32Size;
    CamOsTsemDown(&g_mi_vpe_isp_param_hash_semphore);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_mi_vpe_isp_param_buf_hash, pHashEntry2, hentry, (u32)p_user)
    {
        if (pHashEntry2->user_ptr == p_user)
            MI_SYS_BUG_ON(10588, 1);
    }
    CAM_OS_HASH_ADD(g_mi_vpe_isp_param_buf_hash, &pHashEntry->hentry, (u32)pHashEntry->user_ptr);
    *pUserVirAddr = p_user;
    CamOsTsemUp(&g_mi_vpe_isp_param_hash_semphore);
    DBG_EXIT(10596, "user addr %p \n", *pUserVirAddr);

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

    DBG_ENTER(10604, "user addr %p \n", pUserBuf);
    CamOsTsemDown(&g_mi_vpe_isp_param_hash_semphore);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_mi_vpe_isp_param_buf_hash, pHashEntry, hentry, (u32)pUserBuf)
    {
        if (pHashEntry->user_ptr == pUserBuf)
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
    DBG_EXIT(10627, "");

    return MI_SUCCESS;
}

void *mi_vpe_Trans_IspUserBuf_ToKernel(void *p_user)
{
    _MI_VPE_ISP_PARAM_BUF_HASH_ENTRY_t *pHashEntry = NULL;

    CamOsTsemDown(&g_mi_vpe_isp_param_hash_semphore);
    CAM_OS_HASH_FOR_EACH_POSSIBLE(g_mi_vpe_isp_param_buf_hash, pHashEntry, hentry, (u32)p_user)
    {
        if (pHashEntry->user_ptr == p_user)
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
        MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & 0x1, 10663, "Get ispdata %p data viraddr %p, chn %d, len %d, ctrlid %d\n", pstIspDataHeader, pVirData,
                          pstIspDataHeader->u32Channel, pstIspDataHeader->u32DataLen, pstIspDataHeader->u32CtrlID);
        if (pstIspDataHeader->u32Channel < MI_VPE_MAX_CHN_NUM)
        {
            MI_VPE_ChnRes_t *pstChnRes = &pstDevRes->astChnRes[pstIspDataHeader->u32Channel];

            CamOsTsemDown(&pstDevRes->stGetIspDataMutex[pstIspDataHeader->u32Channel]);
            pIspData_KernelViraddr = mi_vpe_Trans_IspUserBuf_ToKernel(pVirData);
            if (pIspData_KernelViraddr == NULL)
            {
                if (pstIspDataHeader->u32DataLen > 80 * 1024)
                {
                    DBG_ERR(10674, "length %d is over %d\n", pstIspDataHeader->u32DataLen, 80 * 1024);
                    CamOsTsemUp(&pstDevRes->stGetIspDataMutex[pstIspDataHeader->u32Channel]);
                    return MI_ERR_VPE_ILLEGAL_PARAM;
                }
                if (pstChnRes->pvirGetIspData == NULL)
                {
                    pstChnRes->pvirGetIspData = CamOsMemAlloc(80 * 1024);
                    if (pstChnRes->pvirGetIspData == NULL)
                    {
                        DBG_ERR(10681, "CamOsMemAlloc %d fail \n", 80 * 1024);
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
                        return MI_ERR_VPE_ILLEGAL_PARAM;
                    }
                }
                pIspData_KernelViraddr = pstChnRes->pvirGetIspData;
            }
            s32Ret = MHalIspApiGet(pstIspDataHeader->u32Channel, pstIspDataHeader->u32CtrlID, pstIspDataHeader->u32DataLen, pIspData_KernelViraddr);
            mi_sys_VFlushInvCache(pIspData_KernelViraddr, pstIspDataHeader->u32DataLen);
            if (pIspData_KernelViraddr == pstChnRes->pvirGetIspData
                && copy_to_user(pVirData, pIspData_KernelViraddr, pstIspDataHeader->u32DataLen))
                s32Ret = MI_ERR_VPE_ILLEGAL_PARAM;
            CamOsTsemUp(&pstDevRes->stGetIspDataMutex[pstIspDataHeader->u32Channel]);
        }
        else
        {
            s32Ret = MI_ERR_VPE_EXIST;
            DBG_ERR(10715, "pstIspData->stHeader.u32Channel %d, not valid (0~%d) \n", pstIspDataHeader->u32Channel, MI_VPE_MAX_CHN_NUM);
        }
    }
    else
    {
        s32Ret = MI_ERR_VPE_EXIST;
        DBG_ERR(10720, "pstIspData null \n");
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
        MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & 0x1, 10736, "Get ispdata %p data viraddr %p, chn %d, len %d, ctrlid %d\n", pstIspDataHeader, pVirData,
                          pstIspDataHeader->u32Channel, pstIspDataHeader->u32DataLen, pstIspDataHeader->u32CtrlID);
        if (pstIspDataHeader->u32Channel < MI_VPE_MAX_CHN_NUM)
        {
            MI_VPE_ChnRes_t *pstChnRes = &pstDevRes->astChnRes[pstIspDataHeader->u32Channel];

            CamOsTsemDown(&pstDevRes->stSetIspDataMutex[pstIspDataHeader->u32Channel]);
            pIspData_KernelViraddr = mi_vpe_Trans_IspUserBuf_ToKernel(pVirData);
            if (pIspData_KernelViraddr == NULL)
            {
                if (pstIspDataHeader->u32DataLen > 80 * 1024)
                {
                    DBG_ERR(10747, "length %d is over %d\n", pstIspDataHeader->u32DataLen, 80 * 1024);
                    CamOsTsemUp(&pstDevRes->stSetIspDataMutex[pstIspDataHeader->u32Channel]);
                    return MI_ERR_VPE_ILLEGAL_PARAM;
                }
                if (pstChnRes->pvirSetIspData == NULL)
                {
                    pstChnRes->pvirSetIspData = CamOsMemAlloc(80 * 1024);
                    if (pstChnRes->pvirSetIspData == NULL)
                    {
                        DBG_ERR(10754, "CamOsMemAlloc %d fail \n", 80 * 1024);
                        CamOsTsemUp(&pstDevRes->stSetIspDataMutex[pstIspDataHeader->u32Channel]);
                        return MI_ERR_VPE_NOMEM;
                    }
                }
                *(MI_U32 *)pstChnRes->pvirSetIspData = 0;
                if (copy_from_user(pstChnRes->pvirSetIspData, pVirData, pstIspDataHeader->u32DataLen))
                {
                    CamOsTsemUp(&pstDevRes->stSetIspDataMutex[pstIspDataHeader->u32Channel]);
                    return MI_ERR_VPE_ILLEGAL_PARAM;
                }
                pIspData_KernelViraddr = pstChnRes->pvirSetIspData;
            }
            s32Ret = MHalIspApiSet(pstIspDataHeader->u32Channel, pstIspDataHeader->u32CtrlID, pstIspDataHeader->u32DataLen, pIspData_KernelViraddr);
            CamOsTsemUp(&pstDevRes->stSetIspDataMutex[pstIspDataHeader->u32Channel]);
        }
        else
        {
            s32Ret = MI_ERR_VPE_EXIST;
            DBG_ERR(10773, "pstIspData->stHeader.u32Channel %d, not valid (0~%d) \n", pstIspDataHeader->u32Channel, MI_VPE_MAX_CHN_NUM);
        }
    }
    else
    {
        s32Ret = MI_ERR_VPE_EXIST;
        DBG_ERR(10778, "pstIspData null \n");
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_SetPortCrop(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_SYS_WindowRect_t *pstOutCropInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(10787, "chnl%d, port%d, crop(%u,%u,%u,%u)\n", VpeCh, VpePort, pstOutCropInfo->u16X, pstOutCropInfo->u16Y, pstOutCropInfo->u16Width, pstOutCropInfo->u16Height);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeCh].bCreated == TRUE)
    {
        if (VpePort < MI_VPE_MAX_PASS_PORT_NUM)
        {
            MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];

            MI_VPE_CHN_DOWN_WRITE(10795, pstChnRes);
            if (pstChnRes->stPortRes[VpePort].u8MhalSclId < MI_VPE_MAX_SCL_NUM)
            {
                MI_VPE_SclPortRes_t *pstSclPortRes = NULL;

                if (VpePort == 3 || VpePort == 4)
                {
                    DBG_ERR(10800, "port %d, no support scl config \n", VpePort);
                    return MI_SUCCESS;
                }
                _MI_VPE_GetSclResForMiPort(VpeCh, VpePort, &pstSclPortRes);
                MI_SYS_BUG_ON(10804, (VpePort != 3) && (pstSclPortRes == NULL));
                pstSclPortRes->stPortCrop.u16X = MI_VPE_ALIGN(pstOutCropInfo->u16X, 2);
                pstSclPortRes->stPortCrop.u16Y = MI_VPE_ALIGN(pstOutCropInfo->u16Y, 2);
                pstSclPortRes->stPortCrop.u16Width = pstOutCropInfo->u16Width & ~1;
                pstSclPortRes->stPortCrop.u16Height = pstOutCropInfo->u16Height & ~1;
                if (pstSclPortRes->stPortCrop.u16Width && pstSclPortRes->stPortCrop.u16Height)
                    pstSclPortRes->bSetPortCrop = TRUE;
            }
            else if (VpePort == 3)
            {
                if (pstChnRes->stChnnAttr.bEnLdc == TRUE || pstChnRes->stChnnPara.bEnLdc == TRUE || pstChnRes->stChnnAttr.u32ChnPortMode)
                {
                    DBG_ERR(10821, "bEnldc %d, chnportmode %d, no support port3 crop \n", pstChnRes->stChnnAttr.bEnLdc, pstChnRes->stChnnAttr.u32ChnPortMode);
                    MI_VPE_CHN_UP_WRITE(10822, pstChnRes);
                    return MI_ERR_VPE_ILLEGAL_PARAM;
                }
                pstChnRes->stCropWin.u16X = MI_VPE_ALIGN(pstOutCropInfo->u16X, 2);
                pstChnRes->stCropWin.u16Y = MI_VPE_ALIGN(pstOutCropInfo->u16Y, 2);
                pstChnRes->stCropWin.u16Width = pstOutCropInfo->u16Width & ~1;
                pstChnRes->stCropWin.u16Height = pstOutCropInfo->u16Height & ~1;
            }
            else
            {
                DBG_WRN(10833, "port%d, not support crop\n", VpePort);
            }
            MI_VPE_CHN_UP_WRITE(10835, pstChnRes);
            s32Ret = MI_SUCCESS;
            DBG_EXIT(10838, "");
        }
        else
        {
            s32Ret = MI_ERR_VPE_INVALID_PORTID;
            DBG_WRN(10843, "port%d, not support\n", VpePort);
        }
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_WRN(10849, "chn%d, not support\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_GetPortCrop(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_SYS_WindowRect_t *pstOutCropInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(10858, "chnl%d, port%d\n", VpeCh, VpePort);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeCh].bCreated == TRUE)
    {
        MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];

        if (VpePort < MI_VPE_MAX_PASS_PORT_NUM && pstChnRes->stPortRes[VpePort].u8MhalSclId < MI_VPE_MAX_SCL_NUM)
        {
            MI_VPE_SclPortRes_t *pstSclPortRes = NULL;

            if (VpePort == 3 || VpePort == 4)
            {
                DBG_ERR(10867, "port %d, no support scl config \n", VpePort);
                return MI_SUCCESS;
            }
            _MI_VPE_GetSclResForMiPort(VpeCh, VpePort, &pstSclPortRes);
            MI_SYS_BUG_ON(10871, VpePort != 3 && pstSclPortRes == NULL);
            MI_VPE_CHN_DOWN_WRITE(10873, pstChnRes);
            memcpy(pstOutCropInfo, &pstSclPortRes->stPortCrop, sizeof(MI_SYS_WindowRect_t));
            MI_VPE_CHN_UP_WRITE(10875, pstChnRes);
            s32Ret = MI_SUCCESS;
            DBG_EXIT(10878, "channel %d, port%d, gerportcrop(%d,%d,%d,%d)\n", VpeCh, VpePort, pstOutCropInfo->u16X, pstOutCropInfo->u16Y, pstOutCropInfo->u16Width, pstOutCropInfo->u16Height);
        }
        else
        {
            s32Ret = MI_ERR_VPE_INVALID_PORTID;
            DBG_ERR(10884, "Invalid port id: %d.\n", VpePort);
        }
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(10890, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_SetPortShowPosition(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_SYS_WindowRect_t *pstPortPositionInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(10900, "chnl%d, port%d, PositionInfo(%u,%u,%u,%u)\n", VpeCh, VpePort, pstPortPositionInfo->u16X, pstPortPositionInfo->u16Y, pstPortPositionInfo->u16Width, pstPortPositionInfo->u16Height);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeCh].bCreated == TRUE)
    {
        MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];

        if (VpePort < MI_VPE_MAX_PASS_PORT_NUM && pstChnRes->stPortRes[VpePort].u8MhalSclId < MI_VPE_MAX_SCL_NUM)
        {
            MI_VPE_SclPortRes_t *pstSclPortRes = NULL;

            if (VpePort == 3 || VpePort == 4)
            {
                DBG_ERR(10910, "port %d, no support scl config \n", VpePort);
                return MI_SUCCESS;
            }
            _MI_VPE_GetSclResForMiPort(VpeCh, VpePort, &pstSclPortRes);
            MI_SYS_BUG_ON(10914, VpePort != 3 && pstSclPortRes == NULL);
            MI_VPE_CHN_DOWN_WRITE(10915, pstChnRes);
            pstChnRes->bSetShowPosition = TRUE;
            pstSclPortRes->stShowPosition.u16X = MI_VPE_ALIGN(pstPortPositionInfo->u16X, 2);
            pstSclPortRes->stShowPosition.u16Y = MI_VPE_ALIGN(pstPortPositionInfo->u16Y, 2);
            pstSclPortRes->stShowPosition.u16Width = pstPortPositionInfo->u16Width & ~7;
            pstSclPortRes->stShowPosition.u16Height = pstPortPositionInfo->u16Height & ~7;
            s32Ret = mi_sys_SetOutputPortBufClearConf(_stModRes.stDevRes.hMiDev, VpeCh, pstChnRes->stPortRes[VpePort].u8PassId, VpePort, TRUE);
            MI_VPE_CHN_UP_WRITE(10923, pstChnRes);
            DBG_EXIT(10924, "");
        }
        else
        {
            s32Ret = MI_ERR_VPE_INVALID_PORTID;
            DBG_ERR(10929, "port%d, not support\n", VpePort);
        }
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(10935, "chn%d, not support\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_GetPortShowPosition(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort, MI_SYS_WindowRect_t *pstPortPositionInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(10945, "chnl%d, port%d\n", VpeCh, VpePort);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeCh].bCreated == TRUE)
    {
        MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];

        if (VpePort < MI_VPE_MAX_PASS_PORT_NUM && pstChnRes->stPortRes[VpePort].u8MhalSclId < MI_VPE_MAX_SCL_NUM)
        {
            MI_VPE_SclPortRes_t *pstSclPortRes = NULL;

            if (VpePort == 3 || VpePort == 4)
            {
                DBG_ERR(10954, "port %d, no support scl config \n", VpePort);
                return MI_SUCCESS;
            }
            _MI_VPE_GetSclResForMiPort(VpeCh, VpePort, &pstSclPortRes);
            MI_SYS_BUG_ON(10958, VpePort != 3 && pstSclPortRes == NULL);
            MI_VPE_CHN_DOWN_WRITE(10960, pstChnRes);
            memcpy(pstPortPositionInfo, &pstSclPortRes->stShowPosition, sizeof(MI_SYS_WindowRect_t));
            MI_VPE_CHN_UP_WRITE(10962, pstChnRes);
            s32Ret = MI_SUCCESS;
            DBG_EXIT(10964, "channel %d, port%d, gerportcrop(%d,%d,%d,%d)\n", VpeCh, VpePort, pstPortPositionInfo->u16X, pstPortPositionInfo->u16Y, pstPortPositionInfo->u16Width, pstPortPositionInfo->u16Height);
        }
        else
        {
            s32Ret = MI_ERR_VPE_INVALID_PORTID;
            DBG_ERR(10971, "Invalid port id: %d.\n", VpePort);
        }
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(10977, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_SkipFrame(MI_VPE_CHANNEL VpeCh, MI_U32 u32FrameNum)
{
    MI_S32 s32Ret = MI_SUCCESS;

    DBG_ENTER(10987, "chnl%d, SkipFrameNum %d \n", VpeCh, u32FrameNum);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeCh].bCreated == TRUE)
    {
        MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];

        MI_VPE_CHN_DOWN_WRITE(10993, pstChnRes);
        pstChnRes->u32DropEndCnt = pstChnRes->u64ChnFrameCnt + u32FrameNum;
        MI_VPE_CHN_UP_WRITE(10997, pstChnRes);
        s32Ret = MI_SUCCESS;
        DBG_EXIT(11000, "");
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(11005, "chn%d, not support\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_LDCBegViewConfig(MI_VPE_CHANNEL VpeCh)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (VpeCh < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeCh].bCreated == TRUE)
    {
        MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];

        MI_VPE_CHN_DOWN_WRITE(11020, pstChnRes);
        if (pstChnRes->stLdcPassRes.bLdcCreat && pstChnRes->stChnnAttr.stLdcAttr.eMode == E_MI_VPE_LDC_MODE_NORMAL)
        {
            s32Ret |= mi_ldc_StopChannel(0, VpeCh);
        }
        MI_VPE_CHN_UP_WRITE(11026, pstChnRes);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_LDCEndViewConfig(MI_VPE_CHANNEL VpeCh)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (VpeCh < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeCh].bCreated == TRUE)
    {
        MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];

        MI_VPE_CHN_DOWN_WRITE(11040, pstChnRes);
        if (pstChnRes->stLdcPassRes.bLdcCreat && pstChnRes->stChnnAttr.stLdcAttr.eMode == E_MI_VPE_LDC_MODE_NORMAL)
        {
            s32Ret |= mi_ldc_StartChannel(0, VpeCh);
        }
        MI_VPE_CHN_UP_WRITE(11046, pstChnRes);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_LDCSetViewConfig(MI_VPE_CHANNEL VpeCh, void *pConfigAddr, MI_U32 u32ConfigSize)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VPE_DevRes_t *pstDevInfo = &_stModRes.stDevRes;

    if (VpeCh < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeCh].bCreated == TRUE)
    {
        MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];

        MI_VPE_CHN_DOWN_WRITE(11060, pstChnRes);
        if (pstChnRes->stLdcPassRes.bLdcCreat && pstChnRes->stChnnAttr.stLdcAttr.eMode == E_MI_VPE_LDC_MODE_NORMAL)
        {
            s32Ret |= mi_ldc_SetConfig(0, VpeCh, pConfigAddr, u32ConfigSize);
            if (pstDevInfo->stDevDbgAttr.eSclRdmaPixel != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
            {
                MI_LDC_OutputPortAttr_t stLdcOutputAttr;

                memset(&stLdcOutputAttr, 0, sizeof(stLdcOutputAttr));
                s32Ret |= mi_ldc_GetOutputPortAttr(0, VpeCh, &stLdcOutputAttr);
                stLdcOutputAttr.ePixelFmt = pstDevInfo->stDevDbgAttr.eSclRdmaPixel;
                s32Ret |= mi_ldc_SetOutputPortAttr(0, VpeCh, &stLdcOutputAttr);
            }
        }
        MI_VPE_CHN_UP_WRITE(11078, pstChnRes);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_LDCSetBatchViewConfig(MI_VPE_CHANNEL VpeCh, MI_VPE_LdcConfig_t *pCfg, MI_U32 u32CfgNum)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VPE_DevRes_t *pstDevInfo = &_stModRes.stDevRes;

    s32Ret |= mi_ldc_SetBatchViewConfig(0, VpeCh, (MI_LDC_Config_t *)pCfg, u32CfgNum);
    if (pstDevInfo->stDevDbgAttr.eSclRdmaPixel != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        MI_LDC_OutputPortAttr_t stLdcOutputAttr;

        memset(&stLdcOutputAttr, 0, sizeof(stLdcOutputAttr));
        s32Ret |= mi_ldc_GetOutputPortAttr(0, VpeCh, &stLdcOutputAttr);
        stLdcOutputAttr.ePixelFmt = pstDevInfo->stDevDbgAttr.eSclRdmaPixel;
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
        DBG_ERR(11114, "Callbackparam %p  err \n", pCallBackParam);
        return MI_ERR_VPE_NULL_PTR;
    }
    DBG_ENTER(11119, "CallbackMode %d, IsrType %d, CallbackFunc %p, Data %lld \n", pCallBackParam->stCallBackParam.eCallBackMode, pCallBackParam->stCallBackParam.eIrqType,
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
                    DBG_ERR(11139, "isrtype %d no support \n", pCallBackListNode->stCallBackParam.eIrqType);
                    s32Ret = MI_ERR_VPE_ILLEGAL_PARAM;
                    goto EXIT;
            }
            if (pstCBListHead->pNext == NULL || pstCBListHead->pPrev == NULL)
                CAM_OS_INIT_LIST_HEAD(pstCBListHead);
            CamOsSpinLock(pstCBSpinLock);
            CAM_OS_LIST_ADD_TAIL(&pCallBackListNode->stCallBackList, pstCBListHead);
            CamOsSpinUnlock(pstCBSpinLock);
            break;
        default:
            DBG_ERR(11157, "CallBackmode %d no support \n", pCallBackListNode->stCallBackParam.eCallBackMode);
            s32Ret = MI_ERR_VPE_ILLEGAL_PARAM;
            goto EXIT;
    }

    return s32Ret;

EXIT:
    CamOsMemRelease(pCallBackListNode);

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
        DBG_ERR(11179, "Callbackparam %p  err \n", pCallBackParam);
        return MI_ERR_VPE_NULL_PTR;
    }
    DBG_ENTER(11184, "CallbackMode %d, IsrType %d, CallbackFunc %p, Data %lld \n", pCallBackParam->stCallBackParam.eCallBackMode, pCallBackParam->stCallBackParam.eIrqType,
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
                    DBG_ERR(11201, "isrtype %d no support \n", pCallBackParam->stCallBackParam.eIrqType);
                    return MI_ERR_VPE_ILLEGAL_PARAM;
            }
            break;
        default:
            DBG_ERR(11208, "CallBackmode %d no support \n", pCallBackParam->stCallBackParam.eCallBackMode);
            return MI_ERR_VPE_ILLEGAL_PARAM;
    }
    CAM_OS_LIST_FOR_EACH_SAFE(pos, n, pListHead)
    {
        MI_VPE_InternalCallBackParam_t *pstCallBackParam = NULL;

        pstCallBackParam = CAM_OS_LIST_ENTRY(pos, MI_VPE_InternalCallBackParam_t, stCallBackList);
        if (pstCallBackParam == NULL)
            continue;
        DBG_ENTER(11222, "List CallBack func %p, Set func %p \n", pstCallBackParam->stCallBackParam.pfnCallBackFunc, pCallBackParam->stCallBackParam.pfnCallBackFunc);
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

MI_S32 MI_VPE_IMPL_LoadPortZoomTable(MI_VPE_CHANNEL VpeCh, MI_VPE_OutputPortId_e VpePortMask, MI_VPE_ZoomEntry_t *pVirTableAddr, MI_U32 u32EntryNum)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    MI_VPE_PORT VpePort = 0;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;

    DBG_ENTER(11244, "chn %d, port 0x%x, zoomtable pointer %p, EntryNum %d \n", VpeCh, VpePortMask, pVirTableAddr, u32EntryNum);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeCh].bCreated == TRUE)
    {
        for (VpePort = 0; VpePort < MI_VPE_MAX_SCL_NUM; VpePort++)
        {
            MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];
            MI_VPE_SclPortRes_t *pSclPortRes = NULL;
            MI_U32 u32TableSize = u32EntryNum * sizeof(MI_VPE_ZoomEntry_t);

            if (VpePortMask & (1 << VpePort))
            {
                _MI_VPE_GetSclResForMiPort(VpeCh, VpePort, &pSclPortRes);
                MI_VPE_CHN_DOWN_WRITE(11258, pstChnRes);
                if (pVirTableAddr == NULL)
                {
                    s32Ret = MI_ERR_VPE_NULL_PTR;
                    DBG_ERR(11262, "chn %d, port %d pVirTableAddr %p  err\n", VpeCh, VpePort, pVirTableAddr);
                    goto EXIT;
                }
                if (pSclPortRes->eZoomStatus != E_MI_VPE_ZOOM_STATUS_INVALID && pSclPortRes->eZoomStatus != E_MI_VPE_ZOOM_STATUS_STOP)
                {
                    s32Ret = MI_ERR_VPE_NOT_SUPPORT;
                    DBG_ERR(11270, "zoom table is running, can't change, need use MI_VPE_StopPortZoom stop \n");
                    goto EXIT;
                }
                if (pSclPortRes->pVirZoomTable)
                {
                    _MI_VPE_IMPL_MiSysUnMap(pSclPortRes->pVirZoomTable);
                    _MI_VPE_IMPL_MiSysFree(pSclPortRes->phyZoomTableAddr);
                    pSclPortRes->pVirZoomTable = NULL;
                    pSclPortRes->phyZoomTableAddr = 0;
                }
                _MI_VPE_IMPL_MiSysAlloc("vpeZoomTable", u32TableSize, &pSclPortRes->phyZoomTableAddr);
                if (!pSclPortRes->phyZoomTableAddr)
                {
                    s32Ret = MI_ERR_VPE_NOT_SUPPORT;
                    DBG_ERR(11286, "alloc zoom table buffer fail size %d \n", u32TableSize);
                    goto EXIT;
                }
                pSclPortRes->pVirZoomTable = _MI_VPE_IMPL_MiSysMap(pSclPortRes->phyZoomTableAddr, u32TableSize, FALSE);
                if (pSclPortRes->pVirZoomTable == NULL)
                {
                    s32Ret = MI_ERR_VPE_NOT_SUPPORT;
                    DBG_ERR(11294, "Map zoom table buffer fail size %d phyaddr %llx \n", u32TableSize, pSclPortRes->phyZoomTableAddr);
                    _MI_VPE_IMPL_MiSysFree(pSclPortRes->phyZoomTableAddr);
                    goto EXIT;
                }
                s32Ret = CamOsCopyFromUpperLayer(pSclPortRes->pVirZoomTable, pVirTableAddr, u32TableSize);
                if (s32Ret != MI_SUCCESS)
                {
                    DBG_ERR(11303, "copy from user Fail ret %d\n", s32Ret);
                    s32Ret = MI_ERR_VPE_NOT_SUPPORT;
                    _MI_VPE_IMPL_MiSysUnMap(pSclPortRes->pVirZoomTable);
                    _MI_VPE_IMPL_MiSysFree(pSclPortRes->phyZoomTableAddr);
                    goto EXIT;
                }
                pSclPortRes->bSetPortCrop = TRUE;
                pSclPortRes->u32EntryNum = u32EntryNum;
                pSclPortRes->u32CurZoomIndex = 0;
                {
                    MI_U32 i = 0;

                    MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_ZOOM, 11316, "u32ZoomGroupNum %d \n", u32EntryNum);
                    for (i = 0; i < pSclPortRes->u32EntryNum; i++)
                        MI_VPE_DBG_PRINTK(pstDevRes->stDevDbgAttr.u32Dbglev & MI_VPE_DEV_DBG_ZOOM, 11318, "index %d, crop(%d, %d, %d, %d), snrid %d \n", i,
                                          pSclPortRes->pVirZoomTable[i].stCropWin.u16X, pSclPortRes->pVirZoomTable[i].stCropWin.u16Y,
                                          pSclPortRes->pVirZoomTable[i].stCropWin.u16Width, pSclPortRes->pVirZoomTable[i].stCropWin.u16Height,
                                          pSclPortRes->pVirZoomTable[i].u8ZoomSensorId);
                }
                s32Ret = MI_SUCCESS;
EXIT:
                MI_VPE_CHN_UP_WRITE(11325, pstChnRes);
            }
        }
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(11331, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_StartPortZoom(MI_VPE_CHANNEL VpeCh, MI_VPE_OutputPortId_e VpePortMask, MI_VPE_ZoomAttr_t *pstZoomAttr)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    MI_VPE_PORT VpePort = 0;

    DBG_ENTER(11341, "chn %d, port 0x%x, fromindex %d, toindex %d, curindex %d \n", VpeCh, VpePortMask, pstZoomAttr->u32FromEntryIndex,
              pstZoomAttr->u32ToEntryIndex, pstZoomAttr->u32CurEntryIndex);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeCh].bCreated == TRUE)
    {
        for (VpePort = 0; VpePort < MI_VPE_MAX_SCL_NUM; VpePort++)
        {
            MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];
            MI_VPE_SclPortRes_t *pSclPortRes = NULL;

            _MI_VPE_GetSclResForMiPort(VpeCh, VpePort, &pSclPortRes);
            if (VpePortMask & (1 << VpePort))
            {
                MI_VPE_CHN_DOWN_WRITE(11354, pstChnRes);
                if (pSclPortRes->eZoomStatus != E_MI_VPE_ZOOM_STATUS_INVALID && pSclPortRes->eZoomStatus != E_MI_VPE_ZOOM_STATUS_STOP)
                {
                    s32Ret = MI_ERR_VPE_NOT_SUPPORT;
                    DBG_ERR(11358, "zoom table is running, can't restart, need use MI_VPE_StopPortZoom stop \n");
                }
                else if (pstZoomAttr->u32FromEntryIndex >= pSclPortRes->u32EntryNum || pstZoomAttr->u32ToEntryIndex >= pSclPortRes->u32EntryNum)
                {
                    s32Ret = MI_ERR_VPE_ILLEGAL_PARAM;
                    DBG_ERR(11366, "zoom FromIndex %d ToIndex %d >= max %d \n", pstZoomAttr->u32FromEntryIndex, pstZoomAttr->u32ToEntryIndex, pSclPortRes->u32EntryNum);
                }
                else
                {
                    memcpy(&pSclPortRes->stZoomAttr, pstZoomAttr, sizeof(MI_VPE_ZoomAttr_t));
                    pSclPortRes->eZoomStatus = E_MI_VPE_ZOOM_STATUS_START;
                    pSclPortRes->bStartFirst = TRUE;
                    pSclPortRes->eZoomMode = (pstZoomAttr->u32FromEntryIndex > pstZoomAttr->u32ToEntryIndex) ? E_MI_VPE_PORT_ZOOM_DECLINE_MODE :
                                             (pstZoomAttr->u32FromEntryIndex < pstZoomAttr->u32ToEntryIndex) ? E_MI_VPE_PORT_ZOOM_INCREASE_MODE :
                                             E_MI_VPE_PORT_ZOOM_DIRECT_MODE;
                    s32Ret = MI_SUCCESS;
                }
                MI_VPE_CHN_UP_WRITE(11380, pstChnRes);
            }
        }
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(11386, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_StopPortZoom(MI_VPE_CHANNEL VpeCh, MI_VPE_OutputPortId_e VpePortMask)
{
    MI_S32 s32Ret = MI_ERR_VPE_BUSY;
    MI_VPE_PORT VpePort = 0;

    DBG_ENTER(11397, "chn %d, portmask 0x%x \n", VpeCh, VpePortMask);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeCh].bCreated == TRUE)
    {
        for (VpePort = 0; VpePort < MI_VPE_MAX_SCL_NUM; VpePort++)
        {
            MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];
            MI_VPE_SclPortRes_t *pSclPortRes = NULL;

            if (VpePortMask & (1 << VpePort))
            {
                _MI_VPE_GetSclResForMiPort(VpeCh, VpePort, &pSclPortRes);
                MI_VPE_CHN_DOWN_WRITE(11411, pstChnRes);
                if (pSclPortRes->eZoomStatus == E_MI_VPE_ZOOM_STATUS_START)
                {
                    pSclPortRes->eZoomStatus = E_MI_VPE_ZOOM_STATUS_STOP;
                    s32Ret = MI_SUCCESS;
                }
                else
                {
                    s32Ret = MI_ERR_VPE_NOT_SUPPORT;
                    DBG_ERR(11414, "zoom table not start \n");
                }
                MI_VPE_CHN_UP_WRITE(11422, pstChnRes);
            }
        }
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(11428, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_GetPortCurZoomAttr(MI_VPE_CHANNEL VpeCh, MI_VPE_OutputPortId_e VpePort, MI_VPE_ZoomAttr_t *pstZoomAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VPE_PORT u32VpePortId = 0;

    DBG_ENTER(11438, "chn %d, portMask 0x%x \n", VpeCh, VpePort);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && _stModRes.stDevRes.astChnRes[VpeCh].bCreated == TRUE)
    {
        if (_MI_VPE_TransPortMaskToPortId(VpePort, &u32VpePortId) == MI_SUCCESS)
        {
            MI_VPE_ChnRes_t *pstChnRes = &_stModRes.stDevRes.astChnRes[VpeCh];
            MI_VPE_SclPortRes_t *pSclPortRes = NULL;

            _MI_VPE_GetSclResForMiPort(VpeCh, VpePort, &pSclPortRes);
            MI_VPE_CHN_DOWN_WRITE(11448, pstChnRes);
            memcpy(pstZoomAttr, &pSclPortRes->stZoomAttr, sizeof(MI_VPE_ZoomAttr_t));
            pstZoomAttr->u32CurEntryIndex = pSclPortRes->u32CurZoomIndex;
            MI_VPE_CHN_UP_WRITE(11451, pstChnRes);
            s32Ret = MI_SUCCESS;
            DBG_EXIT(11454, "chn %d port %d, index(%d,%d,%d) \n", VpeCh, VpePort, pstZoomAttr->u32FromEntryIndex, pstZoomAttr->u32ToEntryIndex, pstZoomAttr->u32CurEntryIndex);
        }
        else
        {
            s32Ret = MI_ERR_VPE_INVALID_PORTID;
            DBG_ERR(11459, "Invalid port id: 0x%x.\n", VpePort);
        }
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(11465, "Invalid channel id: %d.\n", VpeCh);
    }

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_EnableInputPort(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnRes = &pstDevRes->astChnRes[VpeCh];

    DBG_ENTER(11475, "chnl %d, input port %d\n", VpeCh, VpePort);
    MI_VPE_CHN_DOWN_WRITE(11478, pstChnRes);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && pstChnRes->bCreated == TRUE)
    {
        if (pstChnRes->eStatus == E_MI_VPE_CHANNEL_STATUS_START)
        {
            if (VpePort < 3)
            {
                if (VpePort == 0)
                {
                    MI_SYS_BUG_ON(11487, MI_SUCCESS != mi_sys_EnableInputPort(pstDevRes->hMiDev, VpeCh, -1, 0));
                    pstChnRes->stSclRealPassRes.bEnInput[0] = TRUE;
                    if (pstChnRes->stChnnAttr.bEnLdc == TRUE)
                    {
                        pstChnRes->stLdcPassRes.bEnInput[0] = TRUE;
                        MI_SYS_BUG_ON(11493, MI_SUCCESS != mi_sys_EnableInputPort(pstDevRes->hMiDev, VpeCh, MI_VPE_LDC_PASSID, 0));
                    }
                    if (pstChnRes->stSclFramePassRes.stSclRes.u32SclOutPutMode)
                    {
                        MI_SYS_BUG_ON(11498, MI_SUCCESS != mi_sys_EnableInputPort(pstDevRes->hMiDev, VpeCh, MI_VPE_SCL_FRAME_PASSID, 0));
                        pstChnRes->stSclFramePassRes.bEnInput[0] = TRUE;
                    }
                }
                else if (VpePort == 1)
                {
                    MI_SYS_BUG_ON(11504, MI_SUCCESS != mi_sys_EnableInputPort(pstDevRes->hMiDev, VpeCh, MI_VPE_SCL_FRAME_PASSID, 1));
                    MI_SYS_BUG_ON(11505, MI_SUCCESS != mi_sys_DisableInputPort(pstDevRes->hMiDev, VpeCh, MI_VPE_SCL_FRAME_PASSID, 0));
                    pstChnRes->stSclFramePassRes.bEnInput[0] = FALSE;
                    pstChnRes->stSclFramePassRes.bEnInput[1] = TRUE;
                }
                else
                {
                    MI_SYS_BUG_ON(11511, MI_SUCCESS != mi_sys_EnableInputPort(pstDevRes->hMiDev, VpeCh, MI_VPE_SCL_YUVREAL_PASSID, 0));
                    pstChnRes->stSclYuvRealRes.bEnInput[0] = TRUE;
                }
                s32Ret = MI_SUCCESS;
                DBG_EXIT(11516, "");
            }
            else
            {
                s32Ret = MI_ERR_VPE_INVALID_PORTID;
                DBG_ERR(11522, "Invalid input port id: %d.\n", VpePort);
            }
        }
        else
        {
            s32Ret = MI_ERR_VPE_INVALID_CHNID;
            DBG_ERR(11529, "Chn Status: %d,Input port id: %d\n", pstChnRes->eStatus, VpePort);
        }
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(11537, "Invalid channel id: %d.\n", VpeCh);
    }
    MI_VPE_CHN_UP_WRITE(11542, pstChnRes);

    return s32Ret;
}

MI_S32 MI_VPE_IMPL_DisableInputPort(MI_VPE_CHANNEL VpeCh, MI_VPE_PORT VpePort)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_VPE_DevRes_t *pstDevRes = &_stModRes.stDevRes;
    MI_VPE_ChnRes_t *pstChnRes = &pstDevRes->astChnRes[VpeCh];

    DBG_ENTER(11550, "chnl %d, input port %d\n", VpeCh, VpePort);
    MI_VPE_CHN_DOWN_WRITE(11553, pstChnRes);
    if (VpeCh < MI_VPE_MAX_CHN_NUM && pstChnRes->bCreated == TRUE)
    {
        if (pstChnRes->eStatus == E_MI_VPE_CHANNEL_STATUS_START)
        {
            if (VpePort < 3)
            {
                if (VpePort == 0)
                {
                    MI_SYS_BUG_ON(11562, MI_SUCCESS != mi_sys_DisableInputPort(pstDevRes->hMiDev, VpeCh, MI_VPE_SCL_REAL_PASSID, 0));
                    MI_SYS_BUG_ON(11563, MI_SUCCESS != mi_sys_DisableInputPort(pstDevRes->hMiDev, VpeCh, MI_VPE_LDC_PASSID, 0));
                    MI_SYS_BUG_ON(11564, MI_SUCCESS != mi_sys_DisableInputPort(pstDevRes->hMiDev, VpeCh, MI_VPE_SCL_FRAME_PASSID, 0));
                }
                else if (VpePort == 1)
                {
                    MI_SYS_BUG_ON(11568, MI_SUCCESS != mi_sys_DisableInputPort(pstDevRes->hMiDev, VpeCh, MI_VPE_SCL_FRAME_PASSID, 1));
                }
                else
                {
                    MI_SYS_BUG_ON(11572, MI_SUCCESS != mi_sys_DisableInputPort(pstDevRes->hMiDev, VpeCh, MI_VPE_SCL_YUVREAL_PASSID, 0));
                }
                s32Ret = MI_SUCCESS;
                DBG_EXIT(11576, "");
            }
            else
            {
                s32Ret = MI_ERR_VPE_INVALID_PORTID;
                DBG_ERR(11582, "Invalid input port id: %d.\n", VpePort);
            }
        }
        else
        {
            s32Ret = MI_ERR_VPE_INVALID_CHNID;
            DBG_ERR(11589, "Chn Status: %d,Input port id: %d\n", pstChnRes->eStatus, VpePort);
        }
    }
    else
    {
        s32Ret = MI_ERR_VPE_INVALID_CHNID;
        DBG_ERR(11596, "Invalid channel id: %d.\n", VpeCh);
    }
    MI_VPE_CHN_UP_WRITE(11600, pstChnRes);

    return s32Ret;
}
