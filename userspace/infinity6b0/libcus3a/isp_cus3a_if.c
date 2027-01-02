#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "isp_cus3a_if.h"
#include "mi_sys.h"
#include "mi_isp.h"
#include "mi_isp_iq.h"
#include "isp_cus3a_if_private.h"

typedef enum
{
    E_USERSPACE_3A_DISABLE,
    E_USERSPACE_3A_ENABLE,
    E_USERSPACE_3A_ACTIVE,
} USERSPACE_3A_STATUS_e;

typedef struct
{
    Cus3AEnable_t bEn;
    ISP_AE_INTERFACE AE;
    ISP_AWB_INTERFACE AWB;
    ISP_AF_INTERFACE AF;
    MI_BOOL bAeInit;
    USERSPACE_3A_STATUS_e bNativeAe;
    USERSPACE_3A_STATUS_e bNativeAwb;
} ChInfo_t;

ChInfo_t gCus3AChInfo[MAX_CUST_3A_CHINFO_NUM];
pthread_mutex_t gCus3AMutexLock = PTHREAD_MUTEX_INITIALIZER;
pthread_t thread;

static u32 gCus3AProcRoutineExit = 1;
static int g_RefCount;

void *Cus3A_ProcRoutine(void *data);

int CUS3A_Init(void)
{
    static char sstar_mi_sys_version_string[] = MACRO_TO_STRING(SIGMASTAR_MODULE_VERSION);
    int r;
    pthread_attr_t attr;
    struct sched_param param;

    printf("CUS3A ver : %s\n", sstar_mi_sys_version_string);

    if (g_RefCount++ > 0)
        return 0;

    memset(gCus3AChInfo, 0, sizeof(gCus3AChInfo));
    gCus3AProcRoutineExit = 0;

    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    r = pthread_create(&thread, NULL, Cus3A_ProcRoutine, NULL);
    if (r == 0)
        pthread_setname_np(thread, "3A_Proc");
    pthread_attr_destroy(&attr);

    param.sched_priority = 95;
    pthread_setschedparam(thread, SCHED_RR, &param);

    if (r != 0)
    {
        g_RefCount--;
        printf("Failed to create Cus3A thread. err=%d", r);
    }

    return r;
}

void CUS3A_Release(void)
{
    if (g_RefCount > 0)
    {
        g_RefCount--;
        if (g_RefCount == 0)
        {
            gCus3AProcRoutineExit = 1;
            pthread_join(thread, NULL);
            memset(gCus3AChInfo, 0, sizeof(gCus3AChInfo));
        }
    }
}

static int _DoAeInit(u32 nCh)
{
    ISP_AE_INIT_PARAM tParam;
    MI_S32 sret;
    CusAEInitParam_t *pAeInitParam;

    if (gCus3AChInfo[nCh].AE.init)
    {
        pAeInitParam = malloc(sizeof(CusAEInitParam_t));
        memset(pAeInitParam, 0, sizeof(CusAEInitParam_t));
        sret = MI_ISP_CUS3A_GetAeInitStatus(nCh, pAeInitParam);
        if (sret != MI_SUCCESS)
        {
            printf("[%s] Sensor have NOT been initialized!sret = %d\n", __FUNCTION__, sret);
            gCus3AChInfo[nCh].bAeInit = 0;
            free(pAeInitParam);
            return -1;
        }

        memset(&tParam, 0, sizeof(ISP_AE_INIT_PARAM));
        tParam.Size = sizeof(ISP_AE_INIT_PARAM);
        memcpy(tParam.sensor_id, pAeInitParam->sensor_id, sizeof(tParam.sensor_id));
        tParam.shutter_step = pAeInitParam->shutter_step;
        tParam.shutter_min = pAeInitParam->shutter_min;
        tParam.shutter_max = pAeInitParam->shutter_max;
        tParam.sensor_gain = pAeInitParam->sensor_gain;
        tParam.sensor_gain_min = pAeInitParam->sensor_gain_min;
        tParam.sensor_gain_max = pAeInitParam->sensor_gain_max;
        tParam.isp_gain = pAeInitParam->isp_gain;
        tParam.isp_gain_max = pAeInitParam->isp_gain_max;
        tParam.FNx10 = pAeInitParam->FNx10;
        tParam.fps = pAeInitParam->fps;
        tParam.shutterHDRShort_step = pAeInitParam->shutterHDRShort_step;
        tParam.shutterHDRShort_min = pAeInitParam->shutterHDRShort_min;
        tParam.shutterHDRShort_max = pAeInitParam->shutterHDRShort_max;
        tParam.sensor_gainHDRShort_min = pAeInitParam->sensor_gainHDRShort_min;
        tParam.sensor_gainHDRShort_max = pAeInitParam->sensor_gainHDRShort_max;

        tParam.AvgBlkX = pAeInitParam->AvgBlkX;
        tParam.AvgBlkY = pAeInitParam->AvgBlkY;

        gCus3AChInfo[nCh].AE.init(gCus3AChInfo[nCh].AE.pdata, &tParam);

        gCus3AChInfo[nCh].bAeInit = 1;
        free(pAeInitParam);
    }

    return 0;
}

static void CUS3A_AESetInterface(u32 nCh, ISP_AE_INTERFACE *pAE)
{
    if (pAE)
    {
        memcpy(&gCus3AChInfo[nCh].AE, pAE, sizeof(ISP_AE_INTERFACE));
        gCus3AChInfo[nCh].bEn.bAE = 1;
        gCus3AChInfo[nCh].bAeInit = 0;
    }
    else
    {
        gCus3AChInfo[nCh].bEn.bAE = 0;
        gCus3AChInfo[nCh].bAeInit = 0;
        if (gCus3AChInfo[nCh].AE.release)
            gCus3AChInfo[nCh].AE.release(gCus3AChInfo[nCh].AE.pdata);

        memset(&gCus3AChInfo[nCh].AE, 0, sizeof(ISP_AE_INTERFACE));
    }
}

static void CUS3A_ActiveUserspaceAE(u32 nCh)
{
    ISP_AE_INTERFACE tAeIf;

    Sigma3AGetAeInterface(nCh, &tAeIf);
    CUS3A_AESetInterface(nCh, &tAeIf);
    gCus3AChInfo[nCh].bNativeAe = E_USERSPACE_3A_ACTIVE;
    MI_ISP_CUS3A_Enable(nCh, &gCus3AChInfo[nCh].bEn);
}

int CUS3A_EnableUserspaceAE(u32 nCh, u8 bEn)
{
    int nRet = 0;

    pthread_mutex_lock(&gCus3AMutexLock);

    if (bEn)
    {
        switch (gCus3AChInfo[nCh].bNativeAe)
        {
            case E_USERSPACE_3A_DISABLE:
                gCus3AChInfo[nCh].bNativeAe = E_USERSPACE_3A_ENABLE;
                if (gCus3AChInfo[nCh].bEn.bAE == 0)
                    CUS3A_ActiveUserspaceAE(nCh);
                break;
            case E_USERSPACE_3A_ENABLE:
            case E_USERSPACE_3A_ACTIVE:
                break;
            default:
                nRet = -1;
                break;
        }
    }
    else
    {
        switch (gCus3AChInfo[nCh].bNativeAe)
        {
            case E_USERSPACE_3A_DISABLE:
            case E_USERSPACE_3A_ENABLE:
                gCus3AChInfo[nCh].bNativeAe = E_USERSPACE_3A_DISABLE;
                break;
            case E_USERSPACE_3A_ACTIVE:
                CUS3A_AESetInterface(nCh, NULL);
                gCus3AChInfo[nCh].bNativeAe = E_USERSPACE_3A_DISABLE;
                break;
            default:
                nRet = -1;
                break;
        }
    }

    pthread_mutex_unlock(&gCus3AMutexLock);

    return nRet;
}

static void CUS3A_AWBSetInterface(u32 nCh, ISP_AWB_INTERFACE *pAWB)
{
    if (pAWB)
    {
        memcpy(&gCus3AChInfo[nCh].AWB, pAWB, sizeof(ISP_AWB_INTERFACE));
        gCus3AChInfo[nCh].bEn.bAWB = 1;
        if (gCus3AChInfo[nCh].AWB.init)
            gCus3AChInfo[nCh].AWB.init(gCus3AChInfo[nCh].AWB.pdata);
    }
    else
    {
        gCus3AChInfo[nCh].bEn.bAWB = 0;
        if (gCus3AChInfo[nCh].AWB.release)
            gCus3AChInfo[nCh].AWB.release(gCus3AChInfo[nCh].AWB.pdata);

        memset(&gCus3AChInfo[nCh].AWB, 0, sizeof(ISP_AWB_INTERFACE));
    }
}

static void CUS3A_ActiveUserspaceAWB(u32 nCh)
{
    ISP_AWB_INTERFACE tAwbIf;

    Sigma3AGetAwbInterface(nCh, &tAwbIf);
    CUS3A_AWBSetInterface(nCh, &tAwbIf);
    gCus3AChInfo[nCh].bNativeAwb = E_USERSPACE_3A_ACTIVE;
    MI_ISP_CUS3A_Enable(nCh, &gCus3AChInfo[nCh].bEn);
}

int CUS3A_EnableUserspaceAWB(u32 nCh, u8 bEn)
{
    int nRet = 0;

    pthread_mutex_lock(&gCus3AMutexLock);

    if (bEn)
    {
        switch (gCus3AChInfo[nCh].bNativeAwb)
        {
            case E_USERSPACE_3A_DISABLE:
                gCus3AChInfo[nCh].bNativeAwb = E_USERSPACE_3A_ENABLE;
                if (gCus3AChInfo[nCh].bEn.bAWB == 0)
                    CUS3A_ActiveUserspaceAWB(nCh);
                break;
            case E_USERSPACE_3A_ENABLE:
            case E_USERSPACE_3A_ACTIVE:
                break;
            default:
                nRet = -1;
                break;
        }
    }
    else
    {
        switch (gCus3AChInfo[nCh].bNativeAwb)
        {
            case E_USERSPACE_3A_DISABLE:
            case E_USERSPACE_3A_ENABLE:
                gCus3AChInfo[nCh].bNativeAwb = E_USERSPACE_3A_DISABLE;
                break;
            case E_USERSPACE_3A_ACTIVE:
                CUS3A_AWBSetInterface(nCh, NULL);
                gCus3AChInfo[nCh].bNativeAwb = E_USERSPACE_3A_DISABLE;
                break;
            default:
                nRet = -1;
                break;
        }
    }

    pthread_mutex_unlock(&gCus3AMutexLock);

    return nRet;
}

static void CUS3A_AFSetInterface(u32 nCh, ISP_AF_INTERFACE *pAF)
{
    if (pAF)
    {
        ISP_AF_INIT_PARAM taf_param;

        memcpy(&gCus3AChInfo[nCh].AF, pAF, sizeof(ISP_AF_INTERFACE));
        if (gCus3AChInfo[nCh].AF.init)
            gCus3AChInfo[nCh].AF.init(gCus3AChInfo[nCh].AF.pdata, &taf_param);
        gCus3AChInfo[nCh].bEn.bAF = 1;
    }
    else
    {
        gCus3AChInfo[nCh].bEn.bAF = 0;
        if (gCus3AChInfo[nCh].AF.release)
            gCus3AChInfo[nCh].AF.release(gCus3AChInfo[nCh].AF.pdata);

        memset(&gCus3AChInfo[nCh].AF, 0, sizeof(ISP_AF_INTERFACE));
    }
}

int CUS3A_RegInterface(u32 nCh, ISP_AE_INTERFACE *pAE, ISP_AWB_INTERFACE *pAWB, ISP_AF_INTERFACE *pAF)
{
    int iret_val;

    pthread_mutex_lock(&gCus3AMutexLock);

    if (pAE)
    {
        if (gCus3AChInfo[nCh].bNativeAe == E_USERSPACE_3A_ACTIVE)
            gCus3AChInfo[nCh].bNativeAe = E_USERSPACE_3A_ENABLE;
        CUS3A_AESetInterface(nCh, NULL);
        CUS3A_AESetInterface(nCh, pAE);
    }
    else if (gCus3AChInfo[nCh].bNativeAe == E_USERSPACE_3A_ENABLE)
    {
        CUS3A_ActiveUserspaceAE(nCh);
    }

    if (pAWB)
    {
        if (gCus3AChInfo[nCh].bNativeAwb == E_USERSPACE_3A_ACTIVE)
            gCus3AChInfo[nCh].bNativeAwb = E_USERSPACE_3A_ENABLE;
        CUS3A_AWBSetInterface(nCh, NULL);
        CUS3A_AWBSetInterface(nCh, pAWB);
    }
    else if (gCus3AChInfo[nCh].bNativeAwb == E_USERSPACE_3A_ENABLE)
    {
        CUS3A_ActiveUserspaceAWB(nCh);
    }

    if (pAF)
        CUS3A_AFSetInterface(nCh, NULL);
    CUS3A_AFSetInterface(nCh, pAF);

    pthread_mutex_unlock(&gCus3AMutexLock);

    iret_val = MI_ISP_CUS3A_Enable(nCh, &gCus3AChInfo[nCh].bEn) ? CUS_3A_ERROR : CUS_3A_SUCCESS;

    return iret_val;
}

int CUS3A_AERegInterface(u32 nCh, ISP_AE_INTERFACE *pAE)
{
    int iret_val;

    pthread_mutex_lock(&gCus3AMutexLock);
    if (pAE)
        CUS3A_AESetInterface(nCh, NULL);
    CUS3A_AESetInterface(nCh, pAE);
    pthread_mutex_unlock(&gCus3AMutexLock);

    iret_val = MI_ISP_CUS3A_Enable(nCh, &gCus3AChInfo[nCh].bEn) ? CUS_3A_ERROR : CUS_3A_SUCCESS;

    return iret_val;
}

int CUS3A_AWBRegInterface(u32 nCh, ISP_AWB_INTERFACE *pAWB)
{
    int iret_val;

    pthread_mutex_lock(&gCus3AMutexLock);
    if (pAWB)
        CUS3A_AWBSetInterface(nCh, NULL);
    CUS3A_AWBSetInterface(nCh, pAWB);
    pthread_mutex_unlock(&gCus3AMutexLock);

    iret_val = MI_ISP_CUS3A_Enable(nCh, &gCus3AChInfo[nCh].bEn) ? CUS_3A_ERROR : CUS_3A_SUCCESS;

    return iret_val;
}

int CUS3A_AFRegInterface(u32 nCh, ISP_AF_INTERFACE *pAF)
{
    int iret_val;

    pthread_mutex_lock(&gCus3AMutexLock);
    if (pAF)
        CUS3A_AFSetInterface(nCh, NULL);
    CUS3A_AFSetInterface(nCh, pAF);
    pthread_mutex_unlock(&gCus3AMutexLock);

    iret_val = MI_ISP_CUS3A_Enable(nCh, &gCus3AChInfo[nCh].bEn) ? CUS_3A_ERROR : CUS_3A_SUCCESS;

    return iret_val;
}

static u32 poll_isp(int fd0, int fd1, int timeout)
{
    struct pollfd pfd[2];
    int ret;
    u32 framecnt = 0;
    int flag = 0;

    pfd[0].fd = fd0;
    pfd[0].events = POLLIN;
    pfd[1].fd = fd1;
    pfd[1].events = POLLIN;

    ret = poll(pfd, 2, timeout);
    if (ret > 0)
    {
        if (pfd[0].revents)
        {
            read(fd0, &framecnt, sizeof(framecnt));
        }
        if (pfd[1].revents)
        {
            read(fd1, &flag, sizeof(flag));
            write(fd1, &flag, sizeof(flag));
        }
    }

    return framecnt;
}

int Cus3AOpenIspFrameSync(int *fd0, int *fd1)
{
    *fd0 = open("/dev/isp_fe", O_RDWR);
    if (*fd0 < 0)
    {
        printf("[%s] Open fail!fd0 = %d\n", __FUNCTION__, *fd0);
        return -1;
    }
    *fd1 = open("/dev/ispmid_cusapi", O_RDWR);
    if (*fd1 < 0)
    {
        printf("[%s] Open fail!fd1 = %d\n", __FUNCTION__, *fd1);
        return -1;
    }
    return 0;
}

int Cus3ACloseIspFrameSync(int fd0, int fd1)
{
    close(fd0);
    close(fd1);
    return 0;
}

unsigned int Cus3AWaitIspFrameSync(int fd0, int fd1, int timeout)
{
    unsigned int status = poll_isp(fd0, fd1, timeout);

    return status;
}

static int Cus3A_ProcAE(int nCh)
{
    MI_ISP_AE_HW_STATISTICS_t *pAvg;
    MI_ISP_HISTO_HW_STATISTICS_t *pHisto0;
    MI_ISP_HISTO_HW_STATISTICS_t *pHisto1;
    MI_ISP_RGBIR_HISTO_HW_STATISTICS_t *pRgbIrHisto;
    CusAEInfo_t tCusAeInfo;
    CusAEResult_t tCusAeResult;
    ISP_AE_INFO tAeInfo;
    ISP_AE_RESULT tAeResult;
    MI_S32 sret;

    if (gCus3AChInfo[nCh].bAeInit == 0)
    {
        _DoAeInit(nCh);
        gCus3AChInfo[nCh].bAeInit = 1;
    }

    if (gCus3AChInfo[nCh].bEn.bAE == 0 || gCus3AChInfo[nCh].AE.run == NULL)
        return 0;

    pAvg = malloc(sizeof(MI_ISP_AE_HW_STATISTICS_t));
    pHisto0 = malloc(sizeof(MI_ISP_HISTO_HW_STATISTICS_t));
    pHisto1 = malloc(sizeof(MI_ISP_HISTO_HW_STATISTICS_t));
    pRgbIrHisto = malloc(sizeof(MI_ISP_RGBIR_HISTO_HW_STATISTICS_t));

    sret = MI_ISP_AE_GetAeHwAvgStats(nCh, pAvg);
    if (sret != MI_SUCCESS)
    {
        printf("%s,%d error!\n", __FUNCTION__, 663);
        goto out;
    }

    sret = MI_ISP_AE_GetHisto0HwStats(nCh, pHisto0);
    if (sret != MI_SUCCESS)
    {
        printf("%s,%d error!\n", __FUNCTION__, 671);
        goto out;
    }

    sret = MI_ISP_AE_GetHisto1HwStats(nCh, pHisto1);
    if (sret != MI_SUCCESS)
    {
        memset(pHisto1, 0, sizeof(MI_ISP_HISTO_HW_STATISTICS_t));
    }

    sret = MI_ISP_AE_GetRgbIrHistoHwStats(nCh, pRgbIrHisto);
    if (sret != MI_SUCCESS)
    {
        memset(pRgbIrHisto, 0, sizeof(MI_ISP_RGBIR_HISTO_HW_STATISTICS_t));
    }

    memset(&tCusAeInfo, 0, sizeof(CusAEInfo_t));
    sret = MI_ISP_CUS3A_GetAeStatus(nCh, &tCusAeInfo);
    if (sret != MI_SUCCESS)
    {
        printf("%s,%d error!\n", __FUNCTION__, 711);
        goto out;
    }

    tAeInfo.Size = sizeof(CusAEInfo_t);
    tAeInfo.hist1 = (ISP_HISTX *)pHisto0;
    tAeInfo.hist2 = (ISP_HISTX *)pHisto1;
    tAeInfo.histIR = (ISP_IR_HISTX *)pRgbIrHisto;
    tAeInfo.AvgBlkX = tCusAeInfo.AvgBlkX;
    tAeInfo.AvgBlkY = tCusAeInfo.AvgBlkY;
    tAeInfo.avgs = (ISP_AE_SAMPLE *)pAvg->nAvg;
    tAeInfo.Shutter = tCusAeInfo.Shutter;
    tAeInfo.SensorGain = tCusAeInfo.SensorGain;
    tAeInfo.IspGain = tCusAeInfo.IspGain;
    tAeInfo.ShutterHDRShort = tCusAeInfo.ShutterHDRShort;
    tAeInfo.SensorGainHDRShort = tCusAeInfo.SensorGainHDRShort;
    tAeInfo.IspGainHDRShort = tCusAeInfo.IspGainHDRShort;

    tAeInfo.PreAvgY = tCusAeInfo.PreAvgY;
    tAeInfo.HDRCtlMode = tCusAeInfo.HDRCtlMode;

    tAeInfo.FNx10 = tCusAeInfo.FNx10;
    tAeInfo.CurFPS = tCusAeInfo.CurFPS;
    tAeInfo.PreWeightY = tCusAeInfo.PreWeightY;

    memset(&tAeResult, 0, sizeof(ISP_AE_RESULT));
    tAeResult.Size = sizeof(ISP_AE_RESULT);
    tAeResult.Change = 0;
    tAeResult.Shutter = tCusAeInfo.Shutter;
    tAeResult.SensorGain = tCusAeInfo.SensorGain;
    tAeResult.IspGain = tCusAeInfo.IspGain;
    tAeResult.ShutterHdrShort = tCusAeInfo.ShutterHDRShort;
    tAeResult.SensorGainHdrShort = tCusAeInfo.SensorGainHDRShort;
    tAeResult.IspGainHdrShort = tCusAeInfo.IspGainHDRShort;
    tAeResult.FNx10 = tCusAeInfo.FNx10;
    tAeResult.AvgY = tCusAeInfo.PreAvgY;

    if (gCus3AChInfo[nCh].bEn.bAE && gCus3AChInfo[nCh].AE.run)
    {
        gCus3AChInfo[nCh].AE.run(gCus3AChInfo[nCh].AE.pdata, &tAeInfo, &tAeResult);
    }

    tCusAeResult.Size = sizeof(CusAEResult_t);
    tCusAeResult.Change = tAeResult.Change;
    tCusAeResult.u4BVx16384 = tAeResult.u4BVx16384;
    tCusAeResult.HdrRatio = tAeResult.HdrRatio;
    tCusAeResult.ShutterHdrShort = tAeResult.ShutterHdrShort;
    tCusAeResult.Shutter = tAeResult.Shutter;
    tCusAeResult.SensorGain = tAeResult.SensorGain;
    tCusAeResult.IspGain = tAeResult.IspGain;
    tCusAeResult.SensorGainHdrShort = tAeResult.SensorGainHdrShort;
    tCusAeResult.IspGainHdrShort = tAeResult.IspGainHdrShort;
    tCusAeResult.AvgY = tAeResult.AvgY;
    tCusAeResult.FNx10 = tAeResult.FNx10;
    tCusAeResult.DebandFPS = tAeResult.DebandFPS;
    tCusAeResult.WeightY = tAeResult.WeightY;

    sret = MI_ISP_CUS3A_SetAeParam(nCh, &tCusAeResult);
    if (sret != MI_SUCCESS)
    {
        printf("%s,%d error!\n", __FUNCTION__, 788);
    }

out:
    free(pAvg);
    free(pHisto0);
    free(pHisto1);
    free(pRgbIrHisto);

    return 0;
}

static int Cus3A_ProcAWB(int nCh)
{
    MI_ISP_AWB_HW_STATISTICS_t *pAvg;
    MI_ISP_AWB_HW_STATISTICS_t *pAvgShort = NULL;
    CusAWBInfo_t tCusAwbInfo;
    CusAWBResult_t tCusAwbResult;
    ISP_AWB_INFO tAwbInfo;
    ISP_AWB_RESULT tAwbResult;
    MI_S32 sret;

    if (gCus3AChInfo[nCh].AWB.run == NULL)
        return 0;

    pAvg = malloc(sizeof(MI_ISP_AWB_HW_STATISTICS_t));

    sret = MI_ISP_AWB_GetAwbHwAvgStats(nCh, pAvg);
    if (sret != MI_SUCCESS)
    {
        printf("%s,%d error!\n", __FUNCTION__, 823);
        goto out;
    }

    memset(&tCusAwbInfo, 0, sizeof(CusAWBInfo_t));
    sret = MI_ISP_CUS3A_GetAwbStatus(nCh, &tCusAwbInfo);
    if (sret != MI_SUCCESS)
    {
        printf("%s,%d error!\n", __FUNCTION__, 833);
        goto out;
    }

    tAwbInfo.Size = sizeof(ISP_AWB_INFO);
    tAwbInfo.AvgBlkX = tCusAwbInfo.AvgBlkX;
    tAwbInfo.AvgBlkY = tCusAwbInfo.AvgBlkY;
    tAwbInfo.avgs = (ISP_AWB_SAMPLE *)pAvg->nAvg;
    tAwbInfo.CurRGain = tCusAwbInfo.CurRGain;
    tAwbInfo.CurGGain = tCusAwbInfo.CurGGain;
    tAwbInfo.CurBGain = tCusAwbInfo.CurBGain;

    tAwbInfo.HDRMode = tCusAwbInfo.HDRMode;
    tAwbInfo.u4BVx16384 = tCusAwbInfo.u4BVx16384;
    tAwbInfo.WeightY = tCusAwbInfo.WeightY;

    if (tCusAwbInfo.HDRMode)
    {
        pAvgShort = malloc(sizeof(MI_ISP_AWB_HW_STATISTICS_t));
        sret = MI_ISP_AWB_GetAwbHwAvgStatsShort(nCh, pAvgShort);
        if (sret != MI_SUCCESS)
        {
            printf("%s,%d error!\n", __FUNCTION__, 857);
            goto out;
        }
    }
    tAwbInfo.pAwbStatisShort = (ISP_AWB_SAMPLE *)pAvgShort;

    memset(&tAwbResult, 0, sizeof(ISP_AWB_RESULT));
    tAwbResult.Size = sizeof(ISP_AWB_RESULT);
    tAwbResult.Change = 0;
    tAwbResult.R_gain = tCusAwbInfo.CurRGain;
    tAwbResult.G_gain = tCusAwbInfo.CurGGain;
    tAwbResult.B_gain = tCusAwbInfo.CurBGain;

    if (gCus3AChInfo[nCh].bEn.bAWB && gCus3AChInfo[nCh].AWB.run)
    {
        gCus3AChInfo[nCh].AWB.run(gCus3AChInfo[nCh].AWB.pdata, &tAwbInfo, &tAwbResult);
    }

    tCusAwbResult.Size = sizeof(CusAEResult_t);
    tCusAwbResult.Change = tAwbResult.Change;
    tCusAwbResult.ColorTmp = tAwbResult.ColorTmp;
    tCusAwbResult.R_gain = tAwbResult.R_gain;
    tCusAwbResult.G_gain = tAwbResult.G_gain;
    tCusAwbResult.B_gain = tAwbResult.B_gain;

    sret = MI_ISP_CUS3A_SetAwbParam(nCh, &tCusAwbResult);
    if (sret != MI_SUCCESS)
    {
        printf("%s,%d error!\n", __FUNCTION__, 890);
    }

out:
    if (pAvg)
        free(pAvg);
    if (pAvgShort)
        free(pAvgShort);

    return 0;
}

static int Cus3A_ProcAF(int nCh)
{
    ISP_AF_RESULT result;
    ISP_AF_INFO *af_info;
    MI_S32 sret;

    if (gCus3AChInfo[nCh].AF.run == NULL)
        return 0;

    af_info = malloc(sizeof(ISP_AF_INFO));
    memset(af_info, 0, sizeof(ISP_AF_INFO));

    sret = MI_ISP_CUS3A_GetAFStats(nCh, (CusAFStats_t *)&af_info->af_stats);
    if (sret != MI_SUCCESS)
    {
        printf("%s,%d error!\n", __FUNCTION__, 918);
        goto out;
    }

    if (gCus3AChInfo[nCh].bEn.bAF && gCus3AChInfo[nCh].AF.run)
    {
        gCus3AChInfo[nCh].AF.run(gCus3AChInfo[nCh].AWB.pdata, af_info, &result);
    }

out:
    free(af_info);

    return 0;
}

void *Cus3A_ProcRoutine(void *data)
{
    int nCh;
    int isp_fe = open("/dev/isp_fe", O_RDWR);
    int ispmid_cusapi = open("/dev/ispmid_cusapi", O_RDWR);

    while (!gCus3AProcRoutineExit)
    {
        unsigned int status = poll_isp(isp_fe, ispmid_cusapi, 500);

        for (nCh = 0; nCh < MAX_CUST_3A_CHINFO_NUM && !gCus3AProcRoutineExit; nCh++)
        {
            pthread_mutex_lock(&gCus3AMutexLock);
            if (((status >> nCh) & 1) && gCus3AChInfo[nCh].bEn.bAE && !gCus3AProcRoutineExit)
                Cus3A_ProcAE(nCh);
            pthread_mutex_unlock(&gCus3AMutexLock);

            pthread_mutex_lock(&gCus3AMutexLock);
            if (((status >> nCh) & 1) && gCus3AChInfo[nCh].bEn.bAWB && !gCus3AProcRoutineExit)
                Cus3A_ProcAWB(nCh);
            pthread_mutex_unlock(&gCus3AMutexLock);

            pthread_mutex_lock(&gCus3AMutexLock);
            if (((status >> nCh) & 1) && gCus3AChInfo[nCh].bEn.bAF && !gCus3AProcRoutineExit)
                Cus3A_ProcAF(nCh);
            pthread_mutex_unlock(&gCus3AMutexLock);
        }
    }

    close(isp_fe);
    close(ispmid_cusapi);

    return NULL;
}

int Cus3A_ProcAeCtrl(int nCh, ISP_AE_CTRL_CMD cmd, void *param)
{
    int ret = 0;

    pthread_mutex_lock(&gCus3AMutexLock);
    if (gCus3AChInfo[nCh].bEn.bAE && gCus3AChInfo[nCh].AE.ctrl)
    {
        if (gCus3AChInfo[nCh].AE.ctrl(gCus3AChInfo[nCh].AE.pdata, cmd, param) < 0)
            ret = -1;
    }
    else
    {
        ret = -1;
    }
    pthread_mutex_unlock(&gCus3AMutexLock);

    return ret;
}

int Cus3A_ProcAwbCtrl(int nCh, ISP_AWB_CTRL_CMD cmd, void *param)
{
    int ret = 0;

    pthread_mutex_lock(&gCus3AMutexLock);
    if (gCus3AChInfo[nCh].bEn.bAWB && gCus3AChInfo[nCh].AWB.ctrl)
    {
        if (gCus3AChInfo[nCh].AWB.ctrl(gCus3AChInfo[nCh].AWB.pdata, cmd, param) < 0)
            ret = -1;
    }
    else
    {
        ret = -1;
    }
    pthread_mutex_unlock(&gCus3AMutexLock);

    return ret;
}

int Cus3A_ProcAfCtrl(int nCh, ISP_AWB_CTRL_CMD cmd, void *param)
{
    int ret = 0;

    pthread_mutex_lock(&gCus3AMutexLock);
    if (gCus3AChInfo[nCh].bEn.bAF && gCus3AChInfo[nCh].AF.ctrl)
    {
        gCus3AChInfo[nCh].AF.ctrl(gCus3AChInfo[nCh].AF.pdata, (ISP_AF_CTRL_CMD)cmd, param);
    }
    else
    {
        ret = -1;
    }
    pthread_mutex_unlock(&gCus3AMutexLock);

    return ret;
}

void *pAllocDmaBuffer(const char *pName, u32 nReqSize, u32 *pPhysAddr, u32 *pMiuAddr, u8 bCache)
{
    int s32Ret;
    u64 u64PhyAddr = 0;
    void *pVirtAddr = NULL;

    s32Ret = MI_SYS_MMA_Alloc(NULL, nReqSize, &u64PhyAddr);
    if (s32Ret != MI_SUCCESS)
    {
        printf("MI_SYS_MMA_Alloc failed\n");
        return NULL;
    }

    *pMiuAddr = u64PhyAddr;
    *pPhysAddr = u64PhyAddr;

    s32Ret = MI_SYS_Mmap(u64PhyAddr, nReqSize, &pVirtAddr, bCache);
    if (s32Ret != MI_SUCCESS)
    {
        MI_SYS_MMA_Free(u64PhyAddr);
        printf("MI_SYS_Mmap failed\n");
        return NULL;
    }

    printf("%s, size:%d, cached:%d\n", __FUNCTION__, nReqSize, bCache);
    printf("[MI_SYS] MIU addr = 0x%X\n", *pMiuAddr);
    printf("[MI_SYS] Phys addr = 0x%X\n", *pPhysAddr);
    printf("[MI_SYS] Vir addr=0x%X\n", (u32)pVirtAddr);

    return pVirtAddr;
}

int FreeDmaBuffer(const char *pName, u32 u32MiuAddr, void *pVirtAddr, u32 u32FreeSize)
{
    MI_SYS_Munmap(pVirtAddr, u32FreeSize);
    MI_SYS_MMA_Free(u32MiuAddr);
    printf("%s, size:%d\n", __FUNCTION__, u32FreeSize);
    printf("[MI_SYS] MIU addr = 0x%X\n", u32MiuAddr);
    printf("[MI_SYS] Vir addr=0x%X\n", (u32)pVirtAddr);

    return 0;
}

unsigned int CUS3A_GetVersion(char *pVerStr)
{
    if (pVerStr)
    {
        strcpy(pVerStr, CUS3A_VER_STR);
    }
    return (CUS3A_VER_MAJOR << 16) | CUS3A_VER_MINOR;
}

int CUS3A_AeAvgDownSample(const ISP_AE_SAMPLE *pInBuf, ISP_AE_SAMPLE *pOutBuf, unsigned int nInBlkX, unsigned int nInBlkY, unsigned int nOutBlkX, unsigned int nOutBlkY)
{
    u8 NumX_User;
    u8 NumY_User;
    u8 NumX_Max = nInBlkX;
    u8 NumY_Max = nInBlkY;
    const ISP_AE_SAMPLE *In_Buf = pInBuf;
    ISP_AE_SAMPLE *Out_Buf = pOutBuf;

    u8 i, j, m, n;
    u8 Start_X, End_X, Start_Y, End_Y;
    u16 Sum;

    if (nOutBlkX > nInBlkX || nOutBlkY > nInBlkY)
        return -1;

    NumX_User = ((u8)nOutBlkX < NumX_Max) ? (u8)nOutBlkX : NumX_Max;
    NumY_User = ((u8)nOutBlkY < NumY_Max) ? (u8)nOutBlkY : NumY_Max;

    for (j = 0; j < NumY_User; j++)
    {
        for (i = 0; i < NumX_User; i++)
        {
            Start_X = (NumX_Max * i) / NumX_User;
            End_X = (NumX_Max * (i + 1)) / NumX_User;
            Start_Y = (NumY_Max * j) / NumY_User;
            End_Y = (NumY_Max * (j + 1)) / NumY_User;

            Sum = 0;
            for (m = Start_X; m < End_X; m++)
            {
                for (n = Start_Y; n < End_Y; n++)
                {
                    Sum += In_Buf[n * NumX_Max + m].r;
                }
            }
            Out_Buf[i + j * NumX_User].r = (Sum + (((End_X - Start_X) * (End_Y - Start_Y)) >> 1)) / ((End_X - Start_X) * (End_Y - Start_Y));

            Sum = 0;
            for (m = Start_X; m < End_X; m++)
            {
                for (n = Start_Y; n < End_Y; n++)
                {
                    Sum += In_Buf[n * NumX_Max + m].g;
                }
            }
            Out_Buf[i + j * NumX_User].g = (Sum + (((End_X - Start_X) * (End_Y - Start_Y)) >> 1)) / ((End_X - Start_X) * (End_Y - Start_Y));

            Sum = 0;
            for (m = Start_X; m < End_X; m++)
            {
                for (n = Start_Y; n < End_Y; n++)
                {
                    Sum += In_Buf[n * NumX_Max + m].b;
                }
            }
            Out_Buf[i + j * NumX_User].b = (Sum + (((End_X - Start_X) * (End_Y - Start_Y)) >> 1)) / ((End_X - Start_X) * (End_Y - Start_Y));

            Sum = 0;
            for (m = Start_X; m < End_X; m++)
            {
                for (n = Start_Y; n < End_Y; n++)
                {
                    Sum += In_Buf[n * NumX_Max + m].y;
                }
            }
            Out_Buf[i + j * NumX_User].y = (Sum + (((End_X - Start_X) * (End_Y - Start_Y)) >> 1)) / ((End_X - Start_X) * (End_Y - Start_Y));
        }
    }

    return 0;
}
