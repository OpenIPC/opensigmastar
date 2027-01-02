#include "mi_sys.h"
#include "mi_av_priv.h"
#include "mi_os.h"
#include "mi_osd_priv.h"
#include "mi_procfs.h"
#include "mi_vat.h"
#include "omx_wraper.h"
#include "isp_wraper.h"
#include "mdrv_msys_io.h"

__typeof__(MS_IQ_ERR_CODE) MS_IQ_ERR_CODE;

unsigned int g_uDbgLogLevel = DBG_LEV_INFO;
unsigned int g_uDbgLogModule = DBG_MODULE_ALL;
unsigned int g_uDbgISPStatus;

static BOOL g_bIspDebug;
static BOOL g_bBypass;
static BOOL g_bIsVideoInit;
static pthread_mutex_t sys_mutex = PTHREAD_MUTEX_INITIALIZER;

#define MI_VERSION "MVX2####g8790473MI##########[BR:I3/sz1109]#XVM"
#define MI_API_VERSION "MS_API[MI_1.0.0]"

MI_RET _MI_SYS_Prop_Init(void);

MI_RET MI_SYS_SetConf(const SysConf_t *pstSysConf)
{
    return MI_RET_SUCCESS;
}

MI_RET MI_SYS_GetConf(SysConf_t *pstSysConf)
{
    return MI_RET_SUCCESS;
}

MI_RET MI_SYS_Init(void)
{
    MI_RET mi_err;

    pthread_mutex_lock(&sys_mutex);
    printf("[MI_SYS_Init]MI version:%s\n", MI_VERSION);
    g_uDbgLogLevel = _MI_OS_GetProp_U32("mi.debug.level", DBG_LEV_INFO);
    printf("[MI_SYS_Init]MI log level:%d\n", g_uDbgLogLevel);
    g_uDbgLogModule = _MI_OS_GetProp_U32("mi.debug.module", 0xffffffff);
    printf("[MI_SYS_Init]MI log module:0x%x\n", g_uDbgLogModule);
    g_uDbgISPStatus = _MI_OS_GetProp_U32("mi.isp.status.check", FALSE);
    printf("[MI_SYS_Init]MI ISP status_check:%s\n", g_uDbgISPStatus == TRUE ? "TRUE" : "FALSE");
    _MI_SYS_Prop_Init();
    OMX_Wraper_Init();
    mi_err = MI_SYS_Video_Init();
    if (mi_err != MI_RET_SUCCESS)
    {
        pthread_mutex_unlock(&sys_mutex);
        return mi_err;
    }
    MI_Procfs_InitClassAndDeviceList();
    pthread_mutex_unlock(&sys_mutex);
    return MI_RET_SUCCESS;
}

MI_RET MI_SYS_Exit(void)
{
    OMX_ERRORTYPE omxRet;

    pthread_mutex_lock(&sys_mutex);
    MI_SYS_Video_Exit();
    MI_Procfs_DeinitClassAndDeviceList();
    omxRet = OMX_Wraper_Deinit();
    LOG_DEBUG(DBG_MODULE_SYS, " %s: OMX_Wraper_Deinit return is %d\n", __func__, omxRet);
    Wraper_Deinit();
    _MI_OS_DeinitProp();
    pthread_mutex_unlock(&sys_mutex);
    return MI_RET_SUCCESS;
}

MI_RET MI_SYS_GetVersion(SysVersion_t *pstVersion)
{
    if (pstVersion == NULL)
        return MI_RET_BAD_PARAMETER;

    strcpy(pstVersion->version, MI_API_VERSION);
    return MI_RET_SUCCESS;
}

void MI_SYS_PrintMeminfo(void)
{
#ifdef __GLIBC__
#if __GLIBC_PREREQ(2, 33)
    struct mallinfo2 mi = mallinfo2();
#else
    struct mallinfo mi = mallinfo();
#endif

    LOG_INFO(DBG_MODULE_SYS, "Total non-mmapped bytes (arena):       %d\n", (int)mi.arena);
    LOG_INFO(DBG_MODULE_SYS, "# of free chunks (ordblks):            %d\n", (int)mi.ordblks);
    LOG_INFO(DBG_MODULE_SYS, "# of free fastbin blocks (smblks):     %d\n", (int)mi.smblks);
    LOG_INFO(DBG_MODULE_SYS, "# of mapped regions (hblks):           %d\n", (int)mi.hblks);
    LOG_INFO(DBG_MODULE_SYS, "Bytes in mapped regions (hblkhd):      %d\n", (int)mi.hblkhd);
    LOG_INFO(DBG_MODULE_SYS, "Max. total allocated space (usmblks):  %d\n", (int)mi.usmblks);
    LOG_INFO(DBG_MODULE_SYS, "Free bytes held in fastbins (fsmblks): %d\n", (int)mi.fsmblks);
    LOG_INFO(DBG_MODULE_SYS, "Total allocated space (uordblks):      %d\n", (int)mi.uordblks);
    LOG_INFO(DBG_MODULE_SYS, "Total free space (fordblks):           %d\n", (int)mi.fordblks);
    LOG_INFO(DBG_MODULE_SYS, "Topmost releasable block (keepcost):   %d\n", (int)mi.keepcost);
#else
    LOG_INFO(DBG_MODULE_SYS, "%s: the C library has no malloc statistics\n", __func__);
#endif
}

MI_RET MI_SYS_Bind(Chn_t *pSrcChn, Chn_t *pDestChn)
{
    MI_RET mi_ret = MI_RET_FAIL;

    if (pSrcChn == NULL || pDestChn == NULL)
        return MI_RET_BAD_PARAMETER;

    pthread_mutex_lock(&sys_mutex);
    if (pSrcChn->chnType == VI_CHANNEL && pDestChn->chnType == VENC_CHANNEL)
        mi_ret = MI_VM_Bind(pSrcChn->chnID, pDestChn->chnID);
    else if (pSrcChn->chnType == AI_CHANNEL && pDestChn->chnType == AENC_CHANNEL)
        mi_ret = MI_AM_Bind(pSrcChn, pDestChn);
    else if (pSrcChn->chnType == ADEC_CHANNEL && pDestChn->chnType == AO_CHANNEL)
        mi_ret = MI_AM_Bind(pSrcChn, pDestChn);
    pthread_mutex_unlock(&sys_mutex);
    return mi_ret;
}

MI_RET MI_SYS_UnBind(Chn_t *pSrcChn, Chn_t *pDestChn)
{
    MI_RET mi_ret = MI_RET_FAIL;

    if (pSrcChn == NULL || pDestChn == NULL)
        return MI_RET_BAD_PARAMETER;

    pthread_mutex_lock(&sys_mutex);
    if (pSrcChn->chnType == VI_CHANNEL && pDestChn->chnType == VENC_CHANNEL)
        mi_ret = MI_VM_UnBind(pSrcChn->chnID, pDestChn->chnID);
    else if (pSrcChn->chnType == AI_CHANNEL && pDestChn->chnType == AENC_CHANNEL)
        mi_ret = MI_AM_UnBind(pSrcChn, pDestChn);
    else if (pSrcChn->chnType == ADEC_CHANNEL && pDestChn->chnType == AO_CHANNEL)
        mi_ret = MI_AM_UnBind(pSrcChn, pDestChn);
    pthread_mutex_unlock(&sys_mutex);
    return mi_ret;
}

MI_RET MI_SYS_ResetToUboot(void)
{
    int devfd;

    devfd = open("/dev/msys", O_RDONLY);
    if (devfd == -1)
    {
        printf("Can't open /dev/system\n");
        return MI_RET_FAIL;
    }
    ioctl(devfd, IOCTL_MSYS_RESET_TO_UBOOT, 0);
    return MI_RET_SUCCESS;
}

MI_RET MI_SYS_SyncAVPts(void)
{
    MI_RET mi_ret;

    pthread_mutex_lock(&sys_mutex);
    mi_ret = _MI_SYS_SyncAVPts();
    pthread_mutex_unlock(&sys_mutex);
    return mi_ret;
}

MI_RET _MI_SYS_IspDebug_Init(void)
{
    S32 debug = _MI_OS_GetProp_S32("mi.vi.isp.debug", 0);

    g_bIspDebug = debug != 0 ? TRUE : FALSE;
    return MI_RET_SUCCESS;
}

BOOL _MI_SYS_IsIspDebug_Enable(void)
{
    return g_bIspDebug;
}

MI_RET _MI_SYS_Bypass_Init(void)
{
    S32 debug = _MI_OS_GetProp_S32("mi.omx.buffer.bypass", 0);

    g_bBypass = debug != 0 ? TRUE : FALSE;
    LOG_DEBUG(DBG_MODULE_SYS, " %s: omx buffer bypass = %d\n", __func__, _MI_SYS_IsBypass());
    return MI_RET_SUCCESS;
}

BOOL _MI_SYS_IsBypass(void)
{
    return g_bBypass;
}

MI_RET _MI_SYS_Prop_Init(void)
{
    _MI_SYS_IspDebug_Init();
    _MI_SYS_Bypass_Init();
    return MI_RET_SUCCESS;
}

MI_RET _MI_SYS_SyncAVPts(void)
{
    return MI_RET_SUCCESS;
}

MI_RET MI_SYS_SetCustomID(CustomID_t id)
{
    return MI_VAT_SetCustomID(id);
}

MI_RET MI_SYS_Video_Init(void)
{
    MI_RET mi_err;

    if (g_bIsVideoInit == TRUE)
        return MI_RET_SUCCESS;

    ISP_Wraper_init();
    mi_err = _MI_VI_Init();
    if (mi_err != MI_RET_SUCCESS)
        return mi_err;
    mi_err = _MI_VENC_Init();
    if (mi_err != MI_RET_SUCCESS)
        return mi_err;
    MI_ISP_Init();
    _MI_OSD_Init();
    g_bIsVideoInit = TRUE;
    return MI_RET_SUCCESS;
}

MI_RET MI_SYS_Video_Exit(void)
{
    if (g_bIsVideoInit != FALSE)
    {
        _MI_OSD_Deinit();
        _MI_VENC_Deinit();
        _MI_VI_Deinit();
        ISP_Wraper_deinit();
        g_bIsVideoInit = FALSE;
    }
    return MI_RET_SUCCESS;
}
