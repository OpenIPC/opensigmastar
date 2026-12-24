#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "isp_cus3a_if_private.h"
#include "isp/mi_isp_api_id.h"

#define CUS3A_DBG_CTRL_PAUSE 3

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
} AlgoAdaptor_t;

typedef struct
{
    u8 bChEn[E_ALGO_TYPE_MAX];
    AlgoAdaptor_t tAdaptor[E_ALGO_ADAPTOR_MAX];
    u8 nAdapSel[E_ALGO_TYPE_MAX];
    u8 bAlgoInited[E_ALGO_TYPE_MAX];
    USERSPACE_3A_STATUS_e bNativeAe;
    USERSPACE_3A_STATUS_e bNativeAwb;
    USERSPACE_3A_STATUS_e bNativeAf;
    CUS3A_RUN_MODE_e eRunMode;
    u8 bAlgoPause;
} ChInfo_t;

typedef struct
{
    u32 u32ChStatus;
    u32 u32ChAeEn;
    u32 u32ChAwbEn;
    u32 u32ChAfEn;
    u32 u32ChReopen;
    u64 u64DbgCmd;
} IspPollStatus_t;

typedef struct
{
    u16 uCh;
    u16 uCtrl;
    u32 uParam;
} Cus3aDbgParam_t;

#define ALGO_ADAPTOR(dev, ch, type) gCus3AChInfo[dev][ch].tAdaptor[gCus3AChInfo[dev][ch].nAdapSel[type]]

static int _DoAfInit(u32 nDev, u32 nCh);
static inline void _CUS3A_AlgoInit(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, CUS3A_ALGO_TYPE_e eType, u8 bFroceEn);
static void _CUS3A_AlgoDeinit(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, CUS3A_ALGO_TYPE_e eType);
static inline void _CUS3A_IspReopen(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh);
static inline void _Cus3A_ProcDbgCmd(CUS3A_ISP_DEV_e eDev, u64 uDbgCmd);
void *Cus3A_ProcRoutine(void *data);

ChInfo_t gCus3AChInfo[MAX_CUST_3A_DEV_NUM][MAX_CUST_3A_CHINFO_NUM];

static u32 gCus3AProcRoutineExit[MAX_CUST_3A_DEV_NUM] = {1};
pthread_t g_thread[MAX_CUST_3A_DEV_NUM];

CamOsMutex_t gCus3AMutexLock[MAX_CUST_3A_DEV_NUM];
CamOsMutex_t gCusAeLock[MAX_CUST_3A_DEV_NUM];
CamOsMutex_t gCusAwbLock[MAX_CUST_3A_DEV_NUM];
CamOsMutex_t gCusAfLock[MAX_CUST_3A_DEV_NUM];
static int g_RefCount[MAX_CUST_3A_DEV_NUM];

int CUS3A_Init(CUS3A_ISP_DEV_e eDev)
{
    int r;
    pthread_attr_t attr;
    struct sched_param param;

    if (eDev >= MAX_CUST_3A_DEV_NUM)
        return 0;

    if (g_RefCount[eDev]++ > 0)
        return 0;

    memset(&gCus3AChInfo[eDev], 0, sizeof(gCus3AChInfo[eDev]));
    gCus3AProcRoutineExit[eDev] = 0;

    CamOsMutexInit(&gCus3AMutexLock[eDev]);
    CamOsMutexInit(&gCusAeLock[eDev]);
    CamOsMutexInit(&gCusAwbLock[eDev]);
    CamOsMutexInit(&gCusAfLock[eDev]);

    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    r = pthread_create(&g_thread[eDev], NULL, Cus3A_ProcRoutine, (void *)eDev);
    if (r == 0)
    {
        char sThreadName[32];

        CamOsSnprintf(sThreadName, sizeof(sThreadName), "3A_Proc_%d", eDev);
        pthread_setname_np(g_thread[eDev], sThreadName);
    }
    pthread_attr_destroy(&attr);

    param.sched_priority = 95;
    pthread_setschedparam(g_thread[eDev], SCHED_RR, &param);

    if (r != 0)
    {
        CamOsMutexDestroy(&gCus3AMutexLock[eDev]);
        g_RefCount[eDev]--;
    }

    return r;
}

void CUS3A_Release(CUS3A_ISP_DEV_e eDev)
{
    if (eDev >= MAX_CUST_3A_DEV_NUM)
        return;

    if (g_RefCount[eDev] > 0)
    {
        g_RefCount[eDev]--;
        if (g_RefCount[eDev] == 0)
        {
            gCus3AProcRoutineExit[eDev] = 1;
            pthread_join(g_thread[eDev], NULL);
            memset(&gCus3AChInfo[eDev], 0, sizeof(gCus3AChInfo[eDev]));
            CamOsMutexDestroy(&gCus3AMutexLock[eDev]);
            CamOsMutexDestroy(&gCusAeLock[eDev]);
            CamOsMutexDestroy(&gCusAwbLock[eDev]);
            CamOsMutexDestroy(&gCusAfLock[eDev]);
        }
    }
}

static int _DoAeInit(u32 nDev, u32 nCh, u8 bForceEn)
{
    ISP_AE_INIT_PARAM tParam;
    MI_S32 sret;
    CusAEInitParam_t *pAeInitParam;

    if (gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AE] == 0
        && ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AE).AE.init)
    {
        pAeInitParam = CamOsMemAlloc(sizeof(CusAEInitParam_t));
        if (pAeInitParam == NULL)
            return -1;

        memset(pAeInitParam, 0, sizeof(CusAEInitParam_t));
        sret = MI_ISP_CUS3A_GetAeInitStatus(nDev, nCh, pAeInitParam);
        if (!(bForceEn & 1) && sret != MI_SUCCESS)
        {
            gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AE] = 0;
            CamOsMemRelease(pAeInitParam);
            return -1;
        }

        memset(&tParam, 0, sizeof(ISP_AE_INIT_PARAM));
        tParam.Size = sizeof(ISP_AE_INIT_PARAM);
        memcpy(tParam.sensor_id, pAeInitParam->sensor_id, sizeof(tParam.sensor_id));
        tParam.shutter = pAeInitParam->shutter;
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
        tParam.u32SensorDelayValidStatsFrame = pAeInitParam->u32SensorDelayValidStatsFrame;

        ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AE).AE.init(ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AE).AE.pdata, &tParam);
        gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AE] = 1;

        CamOsMemRelease(pAeInitParam);
    }

    return 0;
}

int CUS3A_EnableUserspaceAE(u32 nDev, u32 nCh, u8 bEn)
{
    int nRet;
    ISP_AE_INTERFACE tAeIf;
    Cus3AEnable_t tEn = {1, 1, 1};

    if (nDev >= MAX_CUST_3A_DEV_NUM || nCh >= MAX_CUST_3A_CHINFO_NUM)
        return -1;

    gCus3AChInfo[nDev][nCh].bChEn[E_ALGO_TYPE_AE] = bEn;

    if (bEn)
    {
        Sigma3AGetAeInterface(nDev, nCh, &tAeIf);
        nRet = CUS3A_RegInterfaceEX(nDev, nCh, E_ALGO_ADAPTOR_NATIVE, E_ALGO_TYPE_AE, &tAeIf);
        MI_ISP_CUS3A_Enable(nDev, nCh, &tEn);
        CamOsMutexLock(&gCusAeLock[nDev]);
        _CUS3A_AlgoInit(nDev, nCh, E_ALGO_TYPE_AE, 0);
        CamOsMutexUnlock(&gCusAeLock[nDev]);
    }
    else
    {
        nRet = CUS3A_RegInterfaceEX(nDev, nCh, E_ALGO_ADAPTOR_NATIVE, E_ALGO_TYPE_AE, NULL);
    }

    return nRet;
}

int CUS3A_EnableUserspaceAWB(u32 nDev, u32 nCh, u8 bEn)
{
    int nRet;
    ISP_AWB_INTERFACE tAwbIf;
    Cus3AEnable_t tEn = {1, 1, 1};

    if (nDev >= MAX_CUST_3A_DEV_NUM || nCh >= MAX_CUST_3A_CHINFO_NUM)
        return -1;

    gCus3AChInfo[nDev][nCh].bChEn[E_ALGO_TYPE_AWB] = bEn;

    if (bEn)
    {
        Sigma3AGetAwbInterface(nDev, nCh, &tAwbIf);
        nRet = CUS3A_RegInterfaceEX(nDev, nCh, E_ALGO_ADAPTOR_NATIVE, E_ALGO_TYPE_AWB, &tAwbIf);
        MI_ISP_CUS3A_Enable(nDev, nCh, &tEn);
        CamOsMutexLock(&gCusAwbLock[nDev]);
        _CUS3A_AlgoInit(nDev, nCh, E_ALGO_TYPE_AWB, 0);
        CamOsMutexUnlock(&gCusAwbLock[nDev]);
    }
    else
    {
        nRet = CUS3A_RegInterfaceEX(nDev, nCh, E_ALGO_ADAPTOR_NATIVE, E_ALGO_TYPE_AWB, NULL);
    }

    return nRet;
}

int CUS3A_EnableUserspaceAF(u32 nDev, u32 nCh, u8 bEn)
{
    int nRet;
    ISP_AF_INTERFACE tAfIf;
    Cus3AEnable_t tEn = {1, 1, 1};

    if (nDev >= MAX_CUST_3A_DEV_NUM || nCh >= MAX_CUST_3A_CHINFO_NUM)
        return -1;

    gCus3AChInfo[nDev][nCh].bChEn[E_ALGO_TYPE_AF] = bEn;

    if (bEn)
    {
        Sigma3AGetAfInterface(nDev, nCh, &tAfIf);
        nRet = CUS3A_RegInterfaceEX(nDev, nCh, E_ALGO_ADAPTOR_NATIVE, E_ALGO_TYPE_AF, &tAfIf);
        MI_ISP_CUS3A_Enable(nDev, nCh, &tEn);
        CamOsMutexLock(&gCusAfLock[nDev]);
        _CUS3A_AlgoInit(nDev, nCh, E_ALGO_TYPE_AF, 0);
        CamOsMutexUnlock(&gCusAfLock[nDev]);
    }
    else
    {
        nRet = CUS3A_RegInterfaceEX(nDev, nCh, E_ALGO_ADAPTOR_NATIVE, E_ALGO_TYPE_AF, NULL);
    }

    return nRet;
}

int CUS3A_RegInterface(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, ISP_AE_INTERFACE *pAE, ISP_AWB_INTERFACE *pAWB,
                       ISP_AF_INTERFACE *pAF)
{
    int iret_val;
    Cus3AEnable_t bEn = {1, 1, 1};

    if (pAE)
    {
        CUS3A_RegInterfaceEX(eDev, eCh, E_ALGO_ADAPTOR_1, E_ALGO_TYPE_AE, pAE);
        CUS3A_SetAlgoAdaptor(eDev, eCh, E_ALGO_ADAPTOR_1, E_ALGO_TYPE_AE);
    }
    else
    {
        CUS3A_SetAlgoAdaptor(eDev, eCh, E_ALGO_ADAPTOR_NATIVE, E_ALGO_TYPE_AE);
    }

    if (pAWB)
    {
        CUS3A_RegInterfaceEX(eDev, eCh, E_ALGO_ADAPTOR_1, E_ALGO_TYPE_AWB, pAWB);
        CUS3A_SetAlgoAdaptor(eDev, eCh, E_ALGO_ADAPTOR_1, E_ALGO_TYPE_AWB);
    }
    else
    {
        CUS3A_SetAlgoAdaptor(eDev, eCh, E_ALGO_ADAPTOR_NATIVE, E_ALGO_TYPE_AWB);
    }

    if (pAF)
    {
        CUS3A_RegInterfaceEX(eDev, eCh, E_ALGO_ADAPTOR_1, E_ALGO_TYPE_AF, pAF);
        CUS3A_SetAlgoAdaptor(eDev, eCh, E_ALGO_ADAPTOR_1, E_ALGO_TYPE_AF);
    }
    else
    {
        CUS3A_SetAlgoAdaptor(eDev, eCh, E_ALGO_ADAPTOR_NATIVE, E_ALGO_TYPE_AF);
    }

    iret_val = MI_ISP_CUS3A_Enable(eDev, eCh, &bEn) ? CUS_3A_ERROR : CUS_3A_SUCCESS;

    return iret_val;
}

int CUS3A_RegInterfaceEX(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, CUS3A_ALGO_ADAPTOR_e eAdaptor,
                         CUS3A_ALGO_TYPE_e eType, void *pAlgo)
{
    if ((u32)eDev >= MAX_CUST_3A_DEV_NUM || (u32)eCh >= MAX_CUST_3A_CHINFO_NUM)
        return -1;

    CamOsMutexLock(&gCus3AMutexLock[eDev]);

    if (gCus3AChInfo[eDev][eCh].nAdapSel[eType] == eAdaptor)
        _CUS3A_AlgoDeinit(eDev, eCh, eType);

    switch (eType)
    {
        case E_ALGO_TYPE_AE:
            if (pAlgo)
                memcpy(&gCus3AChInfo[eDev][eCh].tAdaptor[eAdaptor].AE, pAlgo, sizeof(ISP_AE_INTERFACE));
            else
                memset(&gCus3AChInfo[eDev][eCh].tAdaptor[eAdaptor].AE, 0, sizeof(ISP_AE_INTERFACE));
            break;
        case E_ALGO_TYPE_AWB:
            if (pAlgo)
                memcpy(&gCus3AChInfo[eDev][eCh].tAdaptor[eAdaptor].AWB, pAlgo, sizeof(ISP_AWB_INTERFACE));
            else
                memset(&gCus3AChInfo[eDev][eCh].tAdaptor[eAdaptor].AWB, 0, sizeof(ISP_AWB_INTERFACE));
            break;
        case E_ALGO_TYPE_AF:
            if (pAlgo)
                memcpy(&gCus3AChInfo[eDev][eCh].tAdaptor[eAdaptor].AF, pAlgo, sizeof(ISP_AF_INTERFACE));
            else
                memset(&gCus3AChInfo[eDev][eCh].tAdaptor[eAdaptor].AF, 0, sizeof(ISP_AF_INTERFACE));
            break;
        default:
            break;
    }

    CamOsMutexUnlock(&gCus3AMutexLock[eDev]);

    return 0;
}

int CUS3A_SetAlgoAdaptor(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e nCh, CUS3A_ALGO_ADAPTOR_e eAdaptor,
                         CUS3A_ALGO_TYPE_e eType)
{
    ChInfo_t *pChInfo;

    if ((u32)eDev >= MAX_CUST_3A_DEV_NUM || (u32)nCh >= MAX_CUST_3A_CHINFO_NUM)
        return -1;

    CamOsMutexLock(&gCus3AMutexLock[eDev]);
    pChInfo = &gCus3AChInfo[eDev][nCh];
    if (pChInfo->nAdapSel[eType] != eAdaptor)
    {
        _CUS3A_AlgoDeinit(eDev, nCh, eType);
        pChInfo->nAdapSel[eType] = eAdaptor;
    }
    CamOsMutexUnlock(&gCus3AMutexLock[eDev]);

    return 0;
}

int CUS3A_GetAlgoAdaptor(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e nCh, CUS3A_ALGO_TYPE_e eType)
{
    return gCus3AChInfo[eDev][nCh].nAdapSel[eType];
}

int CUS3A_AERegInterface(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, ISP_AE_INTERFACE *pAE)
{
    return 0;
}

int CUS3A_AWBRegInterface(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, ISP_AWB_INTERFACE *pAWB)
{
    return 0;
}

int CUS3A_AFRegInterface(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, ISP_AF_INTERFACE *pAF)
{
    return 0;
}

static inline int poll_isp(int fd, int timeout, IspPollStatus_t *pStatus)
{
    struct pollfd pfd[1];
    int ret;
    IspPollStatus_t tStatus;

    memset(pStatus, 0, sizeof(IspPollStatus_t));
    memset(&tStatus, 0, sizeof(IspPollStatus_t));

    pfd[0].fd = fd;
    pfd[0].events = POLLIN;

    ret = poll(pfd, 1, timeout);
    if (ret > 0)
    {
        if (pfd[0].revents)
            read(fd, &tStatus, sizeof(tStatus));
    }

    *pStatus = tStatus;

    return ret;
}

int Cus3AOpenIspFrameSync(int *fd)
{
    *fd = open("/dev/isp_fe", O_RDWR);
    if (*fd < 0)
        return -1;

    return 0;
}

int Cus3ACloseIspFrameSync(int fd)
{
    close(fd);
    return 0;
}

unsigned int Cus3AWaitIspFrameSync(int fd, int timeout)
{
    IspPollStatus_t tStatus;

    poll_isp(fd, timeout, &tStatus);

    return tStatus.u32ChStatus;
}

static int Cus3A_ProcAE(unsigned int nDev, int nCh)
{
    MI_ISP_AE_HW_STATISTICS_t *pgAvg = NULL;
    MI_ISP_HISTO_HW_STATISTICS_t *pgHisto0 = NULL;
    MI_ISP_HISTO_HW_STATISTICS_t *pgHisto1 = NULL;
    MI_ISP_HISTO_HW_STATISTICS_t *pgHisto0_short = NULL;
    MI_ISP_HISTO_HW_STATISTICS_t *pgHisto1_short = NULL;
    MI_ISP_RGBIR_HISTO_HW_STATISTICS_t *pgRgbIrHisto = NULL;
    MI_ISP_AE_HW_STATISTICS_t *pAvg = NULL;
    MI_ISP_HISTO_HW_STATISTICS_t *pHisto0 = NULL;
    MI_ISP_HISTO_HW_STATISTICS_t *pHisto1 = NULL;
    MI_ISP_HISTO_HW_STATISTICS_t *pHisto0_short = NULL;
    MI_ISP_HISTO_HW_STATISTICS_t *pHisto1_short = NULL;
    MI_ISP_RGBIR_HISTO_HW_STATISTICS_t *pRgbIrHisto = NULL;
    CusAEInfo_t tCusAeInfo;
    CusAEResult_t tCusAeResult;
    ISP_AE_INFO tAeInfo;
    ISP_AE_RESULT tAeResult;
    MI_S32 sret;
    MI_U8 nChIdx = 0;
    MI_U8 nGroupSyncChNum = 0;
    MI_U8 nStatisticChNum = 1;
    MI_U32 nDevId = 0;
    MI_U32 nChId = 0;
    MI_U32 nChSync3AType = 0;

    if (gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AE] == 0
        || ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AE).AE.run == NULL)
        return 0;

    pgAvg = CamOsMemAlloc(sizeof(MI_ISP_AE_HW_STATISTICS_t) * MAX_CUST_3A_DEV_NUM);
    pgHisto0 = CamOsMemAlloc(sizeof(MI_ISP_HISTO_HW_STATISTICS_t) * MAX_CUST_3A_DEV_NUM);
    pgHisto1 = CamOsMemAlloc(sizeof(MI_ISP_HISTO_HW_STATISTICS_t) * MAX_CUST_3A_DEV_NUM);
    pgRgbIrHisto = CamOsMemAlloc(sizeof(MI_ISP_RGBIR_HISTO_HW_STATISTICS_t) * MAX_CUST_3A_DEV_NUM);
    pgHisto0_short = CamOsMemAlloc(sizeof(MI_ISP_HISTO_HW_STATISTICS_t) * MAX_CUST_3A_DEV_NUM);
    pgHisto1_short = CamOsMemAlloc(sizeof(MI_ISP_HISTO_HW_STATISTICS_t) * MAX_CUST_3A_DEV_NUM);

    if (!pgAvg || !pgHisto0 || !pgHisto1 || !pgRgbIrHisto || !pgHisto0_short || !pgHisto1_short)
        goto Cus3A_ProcAE_EXIT;

    pAvg = &pgAvg[nDev];
    pHisto0 = &pgHisto0[nDev];
    pHisto1 = &pgHisto1[nDev];
    pRgbIrHisto = &pgRgbIrHisto[nDev];
    pHisto0_short = &pgHisto0_short[nDev];
    pHisto1_short = &pgHisto1_short[nDev];

    memset(&tCusAeInfo, 0, sizeof(CusAEInfo_t));
    sret = MI_ISP_CUS3A_GetAeStatus(nDev, nCh, &tCusAeInfo);
    if (sret != MI_SUCCESS)
    {
        printf("%s,%d error!\n", __FUNCTION__, __LINE__);
        goto Cus3A_ProcAE_EXIT;
    }

    nGroupSyncChNum = tCusAeInfo.nGroupSyncChNum;
    nChSync3AType = tCusAeInfo.nChSync3AType;

    if (tCusAeInfo.nChGroupID && nChSync3AType && nGroupSyncChNum)
    {
        if (nChSync3AType & 8)
            nStatisticChNum = nGroupSyncChNum > 8 ? 8 : nGroupSyncChNum;
        else
            nStatisticChNum = 1;

        for (nChIdx = 0; nChIdx < nStatisticChNum; nChIdx++)
        {
            nDevId = tCusAeInfo.stSync3AChMap[nChIdx].nDevId;
            nChId = tCusAeInfo.stSync3AChMap[nChIdx].nCh;

            sret = MI_ISP_AE_GetAeHwAvgStats(nDevId, nChId, &pgAvg[nDev * nChIdx]);
            if (sret != MI_SUCCESS)
                goto Cus3A_ProcAE_EXIT;

            sret = MI_ISP_AE_GetHisto0HwStats(nDevId, nChId, &pgHisto0[nDev * nChIdx]);
            if (sret != MI_SUCCESS)
                goto Cus3A_ProcAE_EXIT;

            sret = MI_ISP_AE_GetHisto1HwStats(nDevId, nChId, &pgHisto1[nDev * nChIdx]);
            if (sret != MI_SUCCESS)
                memset(&pgHisto1[nDev * nChIdx], 0, sizeof(MI_ISP_HISTO_HW_STATISTICS_t));

            sret = MI_ISP_AE_GetHisto0HwStatsShort(nDevId, nChId, &pgHisto0_short[nDev * nChIdx]);
            if (sret != MI_SUCCESS)
                memset(&pgHisto0_short[nDev * nChIdx], 0, sizeof(MI_ISP_HISTO_HW_STATISTICS_t));

            sret = MI_ISP_AE_GetHisto1HwStatsShort(nDevId, nChId, &pgHisto1_short[nDev * nChIdx]);
            if (sret != MI_SUCCESS)
                memset(&pgHisto1_short[nDev * nChIdx], 0, sizeof(MI_ISP_HISTO_HW_STATISTICS_t));
        }
    }
    else
    {
        sret = MI_ISP_AE_GetAeHwAvgStats(nDev, nCh, pAvg);
        if (sret != MI_SUCCESS)
            goto Cus3A_ProcAE_EXIT;

        sret = MI_ISP_AE_GetHisto0HwStats(nDev, nCh, pHisto0);
        if (sret != MI_SUCCESS)
            goto Cus3A_ProcAE_EXIT;

        sret = MI_ISP_AE_GetHisto1HwStats(nDev, nCh, pHisto1);
        if (sret != MI_SUCCESS)
            memset(pHisto1, 0, sizeof(MI_ISP_HISTO_HW_STATISTICS_t));

        sret = MI_ISP_AE_GetHisto0HwStatsShort(nDev, nCh, pHisto0_short);
        if (sret != MI_SUCCESS)
            memset(pHisto0_short, 0, sizeof(MI_ISP_HISTO_HW_STATISTICS_t));

        sret = MI_ISP_AE_GetHisto1HwStatsShort(nDev, nCh, pHisto1_short);
        if (sret != MI_SUCCESS)
            memset(pHisto1_short, 0, sizeof(MI_ISP_HISTO_HW_STATISTICS_t));

        sret = MI_ISP_AE_GetRgbIrHistoHwStats(nDev, nCh, pRgbIrHisto);
        if (sret != MI_SUCCESS)
            memset(pRgbIrHisto, 0, sizeof(MI_ISP_RGBIR_HISTO_HW_STATISTICS_t));
    }

    tAeInfo.Size = sizeof(ISP_AE_INFO);
    tAeInfo.hist1 = (ISP_HISTX *)pHisto0;
    tAeInfo.hist2 = (ISP_HISTX *)pHisto1;
    tAeInfo.hist1_short = (ISP_HISTX *)pHisto0_short;
    tAeInfo.hist2_short = (ISP_HISTX *)pHisto1_short;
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
    tAeInfo.nTotalStatsNum = nStatisticChNum;
    tAeInfo.nNextStatsOffset = sizeof(MI_ISP_AE_HW_STATISTICS_t);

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

    if (ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AE).AE.run)
        ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AE)
            .AE.run(ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AE).AE.pdata, &tAeInfo, &tAeResult);

    tCusAeResult.Size = sizeof(CusAEResult_t);
    tCusAeResult.Change = tAeResult.Change;
    tCusAeResult.u4BVx16384 = tAeResult.u4BVx16384;
    tCusAeResult.HdrRatio = tAeResult.HdrRatio;
    tCusAeResult.ShutterHdrShort = tAeResult.ShutterHdrShort;
    tCusAeResult.Shutter = tAeResult.Shutter;
    tCusAeResult.IspGain = tAeResult.IspGain;
    tCusAeResult.SensorGain = tAeResult.SensorGain;
    tCusAeResult.SensorGainHdrShort = tAeResult.SensorGainHdrShort;
    tCusAeResult.IspGainHdrShort = tAeResult.IspGainHdrShort;
    tCusAeResult.AvgY = tAeResult.AvgY;
    tCusAeResult.FNx10 = tAeResult.FNx10;
    tCusAeResult.DebandFPS = tAeResult.DebandFPS;
    tCusAeResult.WeightY = tAeResult.WeightY;

    MI_ISP_CUS3A_SetAeParam(nDev, nCh, &tCusAeResult);

Cus3A_ProcAE_EXIT:
    if (pgAvg)
        CamOsMemRelease(pgAvg);
    if (pgHisto0)
        CamOsMemRelease(pgHisto0);
    if (pgHisto1)
        CamOsMemRelease(pgHisto1);
    if (pgRgbIrHisto)
        CamOsMemRelease(pgRgbIrHisto);
    if (pgHisto0_short)
        CamOsMemRelease(pgHisto0_short);
    if (pgHisto1_short)
        CamOsMemRelease(pgHisto1_short);

    return 0;
}

static int Cus3A_ProcAWB(unsigned int nDev, int nCh)
{
    MI_ISP_AWB_HW_STATISTICS_t *pgAvg = NULL;
    MI_ISP_AWB_HW_STATISTICS_t *pgAvgShort = NULL;
    MI_ISP_AWB_HW_STATISTICS_t *pAvg = NULL;
    MI_ISP_AWB_HW_STATISTICS_t *pAvgShort = NULL;
    CusAWBInfo_t tCusAwbInfo;
    CusAWBResult_t tCusAwbResult;
    ISP_AWB_INFO tAwbInfo;
    ISP_AWB_RESULT tAwbResult;
    MI_S32 sret;
    MI_U8 nChIdx = 0;
    MI_U8 nGroupSyncChNum = 0;
    MI_U8 nStatisticChNum = 1;
    MI_U32 nDevId = 0;
    MI_U32 nChId = 0;
    MI_U32 nChSync3AType = 0;

    if (ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AWB).AWB.run == NULL)
        return 0;

    pgAvg = CamOsMemAlloc(sizeof(MI_ISP_AWB_HW_STATISTICS_t) * MAX_CUST_3A_DEV_NUM);
    if (!pgAvg)
        goto Cus3A_ProcAWB_EXIT;

    pAvg = &pgAvg[nDev];

    memset(&tCusAwbInfo, 0, sizeof(CusAWBInfo_t));
    sret = MI_ISP_CUS3A_GetAwbStatus(nDev, nCh, &tCusAwbInfo);
    if (sret != MI_SUCCESS)
        goto Cus3A_ProcAWB_EXIT;

    nGroupSyncChNum = tCusAwbInfo.nGroupSyncChNum;
    nChSync3AType = tCusAwbInfo.nChSync3AType;

    if (tCusAwbInfo.nChGroupID && nChSync3AType && nGroupSyncChNum)
    {
        for (nChIdx = 0; nChIdx < nStatisticChNum; nChIdx++)
        {
            nDevId = tCusAwbInfo.stSync3AChMap[nChIdx].nDevId;
            nChId = tCusAwbInfo.stSync3AChMap[nChIdx].nCh;

            sret = MI_ISP_AWB_GetAwbHwAvgStats(nDevId, nChId, &pgAvg[nDev * nChIdx]);
            if (sret != MI_SUCCESS)
                goto Cus3A_ProcAWB_EXIT;
        }
    }
    else
    {
        sret = MI_ISP_AWB_GetAwbHwAvgStats(nDev, nCh, pAvg);
        if (sret != MI_SUCCESS)
            goto Cus3A_ProcAWB_EXIT;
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
        pgAvgShort = CamOsMemAlloc(sizeof(MI_ISP_AWB_HW_STATISTICS_t) * MAX_CUST_3A_DEV_NUM);
        if (!pgAvgShort)
            goto Cus3A_ProcAWB_EXIT;

        pAvgShort = &pgAvgShort[nDev];
        sret = MI_ISP_AWB_GetAwbHwAvgStatsShort(nDev, nCh, pAvgShort);
        if (sret != MI_SUCCESS)
            goto Cus3A_ProcAWB_EXIT;
    }
    tAwbInfo.pAwbStatisShort = (ISP_AWB_SAMPLE *)pAvgShort;
    tAwbInfo.nTotalStatsNum = nStatisticChNum;
    tAwbInfo.nNextStatsOffset = sizeof(MI_ISP_AWB_HW_STATISTICS_t);

    memset(&tAwbResult, 0, sizeof(ISP_AWB_RESULT));
    tAwbResult.Size = sizeof(ISP_AWB_RESULT);
    tAwbResult.Change = 0;
    tAwbResult.R_gain = tCusAwbInfo.CurRGain;
    tAwbResult.G_gain = tCusAwbInfo.CurGGain;
    tAwbResult.B_gain = tCusAwbInfo.CurBGain;

    if (ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AWB).AWB.run)
        ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AWB)
            .AWB.run(ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AWB).AWB.pdata, &tAwbInfo, &tAwbResult);

    tCusAwbResult.Size = sizeof(CusAEResult_t);
    tCusAwbResult.Change = tAwbResult.Change;
    tCusAwbResult.ColorTmp = tAwbResult.ColorTmp;
    tCusAwbResult.R_gain = tAwbResult.R_gain;
    tCusAwbResult.G_gain = tAwbResult.G_gain;
    tCusAwbResult.B_gain = tAwbResult.B_gain;

    MI_ISP_CUS3A_SetAwbParam(nDev, nCh, &tCusAwbResult);

Cus3A_ProcAWB_EXIT:
    if (pgAvg)
        CamOsMemRelease(pgAvg);
    if (pgAvgShort)
        CamOsMemRelease(pgAvgShort);

    return 0;
}

static int _DoAfInit(u32 nDev, u32 nCh)
{
    CusAFInfo_t tCusAfInfo;
    ISP_AF_INIT_PARAM tAfInitParam;

    if (gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AF] == 0
        && ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AF).AF.init)
    {
        memset(&tCusAfInfo, 0, sizeof(CusAFInfo_t));
        memset(&tAfInitParam, 0, sizeof(ISP_AF_INIT_PARAM));

        MI_ISP_CUS3A_GetAfStatus(nDev, nCh, &tCusAfInfo);

        tAfInitParam.Size = sizeof(ISP_AF_INIT_PARAM);
        tAfInitParam.CurPos = tCusAfInfo.CurPos;
        tAfInitParam.MaxPos = tCusAfInfo.MaxPos;
        tAfInitParam.MinPos = tCusAfInfo.MinPos;
        tAfInitParam.MinStep = 1;
        tAfInitParam.MaxStep = tCusAfInfo.MaxPos - tCusAfInfo.MinPos;

        ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AF)
            .AF.init(ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AF).AF.pdata, &tAfInitParam);
    }

    return 0;
}

static int Cus3A_ProcAF(int nDev, int nCh)
{
    ISP_AF_RESULT result;
    ISP_AF_INFO *af_info;
    CusAFInfo_t tCusAfInfo;
    CusAfResult_t tCusAfResult;
    MI_S32 sret;

    if (ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AF).AF.run == NULL)
        return 0;

    if (gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AF] == 0)
        return 0;

    memset(&result, 0, sizeof(ISP_AF_RESULT));

    af_info = CamOsMemAlloc(sizeof(ISP_AF_INFO));
    if (af_info == NULL)
        return 0;

    af_info->pStats = CamOsMemAlloc(sizeof(ISP_AF_INFO_STATS));
    if (af_info->pStats)
    {
        tCusAfInfo.Size = sizeof(CusAFInfo_t);
        MI_ISP_CUS3A_GetAfStatus(nDev, nCh, &tCusAfInfo);
        af_info->CurPos = tCusAfInfo.CurPos;
        af_info->MaxPos = tCusAfInfo.MaxPos;
        af_info->MinPos = tCusAfInfo.MinPos;
        af_info->Size = sizeof(af_info);

        sret = MI_ISP_CUS3A_GetAFStats(nDev, nCh, (CusAFStats_t *)af_info->pStats);
        if (sret == MI_SUCCESS)
        {
            if (ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AF).AF.run)
                ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AF)
                    .AF.run(ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AF).AF.pdata, af_info, &result);

            tCusAfResult.Size = sizeof(CusAfResult_t);
            tCusAfResult.NextPos = result.NextPos;
            tCusAfResult.Change = result.Change;

            MI_ISP_CUS3A_SetAfParam(nDev, nCh, &tCusAfResult);
        }

        if (af_info->pStats)
            CamOsMemRelease(af_info->pStats);
    }
    CamOsMemRelease(af_info);

    return 0;
}

void *Cus3A_ProcRoutine(void *data)
{
    int nCh;
    char stTxtBuf[64];
    int isp_fe = 0;
    u32 nDev = (u32)data;

    if (nDev == 0)
        CamOsSnprintf(stTxtBuf, sizeof(stTxtBuf), "/dev/isp_fe");
    else
        CamOsSnprintf(stTxtBuf, sizeof(stTxtBuf), "/dev/isp%d_fe", nDev);

    if (nDev >= MAX_CUST_3A_DEV_NUM)
        return NULL;

    isp_fe = open(stTxtBuf, O_RDWR);

    while (!gCus3AProcRoutineExit[nDev])
    {
        int ret;
        IspPollStatus_t tStatus;
        u32 u32FrameStatus;

        ret = poll_isp(isp_fe, 1000, &tStatus);
        u32FrameStatus = tStatus.u32ChStatus;

        if (ret > 0)
        {
            if (tStatus.u64DbgCmd)
                _Cus3A_ProcDbgCmd(nDev, tStatus.u64DbgCmd);

            CamOsMutexLock(&gCus3AMutexLock[nDev]);

            for (nCh = 0; nCh < MAX_CUST_3A_CHINFO_NUM && !gCus3AProcRoutineExit[nDev]; nCh++)
            {
                if (gCus3AChInfo[nDev][nCh].eRunMode != E_CUS3A_MODE_NORMAL)
                    continue;

                if (((tStatus.u32ChAeEn >> nCh) & 1) && !gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AE])
                {
                    CamOsMutexLock(&gCusAeLock[nDev]);
                    _CUS3A_AlgoInit(nDev, nCh, E_ALGO_TYPE_AE, 0);
                    CamOsMutexUnlock(&gCusAeLock[nDev]);
                }
                else if (!((tStatus.u32ChAeEn >> nCh) & 1) && gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AE])
                {
                    CamOsMutexLock(&gCusAeLock[nDev]);
                    _CUS3A_AlgoDeinit(nDev, nCh, E_ALGO_TYPE_AE);
                    CamOsMutexUnlock(&gCusAeLock[nDev]);
                }

                if (((tStatus.u32ChAwbEn >> nCh) & 1) && !gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AWB]
                    && !gCus3AProcRoutineExit[nDev])
                {
                    CamOsMutexLock(&gCusAwbLock[nDev]);
                    _CUS3A_AlgoInit(nDev, nCh, E_ALGO_TYPE_AWB, 0);
                    CamOsMutexUnlock(&gCusAwbLock[nDev]);
                }
                else if (!((tStatus.u32ChAwbEn >> nCh) & 1) && gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AWB])
                {
                    _CUS3A_AlgoDeinit(nDev, nCh, E_ALGO_TYPE_AWB);
                }

                if (((tStatus.u32ChAfEn >> nCh) & 1) && !gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AF]
                    && !gCus3AProcRoutineExit[nDev])
                {
                    CamOsMutexLock(&gCusAfLock[nDev]);
                    _CUS3A_AlgoInit(nDev, nCh, E_ALGO_TYPE_AF, 0);
                    CamOsMutexUnlock(&gCusAfLock[nDev]);
                }
                else if (!((tStatus.u32ChAfEn >> nCh) & 1) && gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AF])
                {
                    _CUS3A_AlgoDeinit(nDev, nCh, E_ALGO_TYPE_AF);
                }

                if (((tStatus.u32ChReopen >> nCh) & 1) && !gCus3AProcRoutineExit[nDev])
                    _CUS3A_IspReopen(nDev, nCh);
            }

            for (nCh = 0; nCh < MAX_CUST_3A_CHINFO_NUM && !gCus3AProcRoutineExit[nDev]; nCh++)
            {
                u8 bPause;

                if (gCus3AChInfo[nDev][nCh].eRunMode != E_CUS3A_MODE_NORMAL)
                    continue;

                if (!((u32FrameStatus >> nCh) & 1))
                    continue;

                bPause = ~gCus3AChInfo[nDev][nCh].bAlgoPause;

                if (gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AE] && (bPause & (1 << E_ALGO_TYPE_AE)))
                {
                    CamOsMutexLock(&gCusAeLock[nDev]);
                    Cus3A_ProcAE(nDev, nCh);
                    CamOsMutexUnlock(&gCusAeLock[nDev]);
                }

                if (gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AWB] && !gCus3AProcRoutineExit[nDev]
                    && (bPause & (1 << E_ALGO_TYPE_AWB)))
                {
                    CamOsMutexLock(&gCusAwbLock[nDev]);
                    Cus3A_ProcAWB(nDev, nCh);
                    CamOsMutexUnlock(&gCusAwbLock[nDev]);
                }

                if (gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AF] && !gCus3AProcRoutineExit[nDev]
                    && (bPause & (1 << E_ALGO_TYPE_AF)))
                {
                    CamOsMutexLock(&gCusAfLock[nDev]);
                    Cus3A_ProcAF(nDev, nCh);
                    CamOsMutexUnlock(&gCusAfLock[nDev]);
                }
            }

            CamOsMutexUnlock(&gCus3AMutexLock[nDev]);
        }
        else if (ret < 0)
        {
            break;
        }
    }

    close(isp_fe);

    return NULL;
}

int Cus3A_ProcAeCtrl(u32 nDev, u32 nCh, ISP_AE_CTRL_CMD cmd, void *param)
{
    int ret = 0;

    CamOsMutexLock(&gCus3AMutexLock[nDev]);
    CamOsMutexLock(&gCusAeLock[nDev]);
    if (gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AE] && ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AE).AE.ctrl)
        ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AE)
            .AE.ctrl(ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AE).AE.pdata, cmd, param);
    else
        ret = -1;
    CamOsMutexUnlock(&gCusAeLock[nDev]);
    CamOsMutexUnlock(&gCus3AMutexLock[nDev]);

    return ret;
}

int Cus3A_ProcAwbCtrl(u32 nDev, u32 nCh, ISP_AWB_CTRL_CMD cmd, void *param)
{
    int ret = 0;

    CamOsMutexLock(&gCus3AMutexLock[nDev]);
    CamOsMutexLock(&gCusAwbLock[nDev]);
    if (gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AWB] && ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AWB).AWB.ctrl)
        ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AWB)
            .AWB.ctrl(ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AWB).AWB.pdata, cmd, param);
    else
        ret = -1;
    CamOsMutexUnlock(&gCusAwbLock[nDev]);
    CamOsMutexUnlock(&gCus3AMutexLock[nDev]);

    return ret;
}

int Cus3A_ProcAfCtrl(u32 nDev, u32 nCh, ISP_AWB_CTRL_CMD cmd, void *param)
{
    int ret = 0;

    CamOsMutexLock(&gCus3AMutexLock[nDev]);
    CamOsMutexLock(&gCusAfLock[nDev]);
    if (gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AF] && ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AF).AF.ctrl)
        ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AF)
            .AF.ctrl(ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AF).AF.pdata, (ISP_AF_CTRL_CMD)cmd, param);
    else
        ret = -1;
    CamOsMutexUnlock(&gCusAfLock[nDev]);
    CamOsMutexUnlock(&gCus3AMutexLock[nDev]);

    return ret;
}

static inline void _CUS3A_AlgoInit(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, CUS3A_ALGO_TYPE_e eType, u8 bFroceEn)
{
    if (!gCus3AChInfo[eDev][eCh].bAlgoInited[eType])
    {
        switch (eType)
        {
            case E_ALGO_TYPE_AE:
                if (_DoAeInit(eDev, eCh, bFroceEn) < 0)
                    return;
                break;
            case E_ALGO_TYPE_AWB:
                if (ALGO_ADAPTOR(eDev, eCh, E_ALGO_TYPE_AWB).AWB.init)
                    ALGO_ADAPTOR(eDev, eCh, E_ALGO_TYPE_AWB)
                        .AWB.init(ALGO_ADAPTOR(eDev, eCh, E_ALGO_TYPE_AWB).AWB.pdata);
                break;
            case E_ALGO_TYPE_AF:
                if (_DoAfInit(eDev, eCh) < 0)
                    return;
                break;
            default:
                return;
        }

        gCus3AChInfo[eDev][eCh].bAlgoInited[eType] = 1;
    }
}

static void _CUS3A_AlgoDeinit(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, CUS3A_ALGO_TYPE_e eType)
{
    if (gCus3AChInfo[eDev][eCh].bAlgoInited[eType])
    {
        switch (eType)
        {
            case E_ALGO_TYPE_AE:
                if (ALGO_ADAPTOR(eDev, eCh, E_ALGO_TYPE_AE).AE.release)
                    ALGO_ADAPTOR(eDev, eCh, E_ALGO_TYPE_AE)
                        .AE.release(ALGO_ADAPTOR(eDev, eCh, E_ALGO_TYPE_AE).AE.pdata);
                break;
            case E_ALGO_TYPE_AWB:
                if (ALGO_ADAPTOR(eDev, eCh, E_ALGO_TYPE_AWB).AWB.release)
                    ALGO_ADAPTOR(eDev, eCh, E_ALGO_TYPE_AWB)
                        .AWB.release(ALGO_ADAPTOR(eDev, eCh, E_ALGO_TYPE_AWB).AWB.pdata);
                break;
            case E_ALGO_TYPE_AF:
                if (ALGO_ADAPTOR(eDev, eCh, E_ALGO_TYPE_AF).AF.release)
                    ALGO_ADAPTOR(eDev, eCh, E_ALGO_TYPE_AF)
                        .AF.release(ALGO_ADAPTOR(eDev, eCh, E_ALGO_TYPE_AF).AF.pdata);
                break;
            default:
                return;
        }

        gCus3AChInfo[eDev][eCh].bAlgoInited[eType] = 0;
    }
}

static inline void _CUS3A_IspReopen(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh)
{
    CusAEInitParam_t *pAeInitParam;

    if (gCus3AChInfo[eDev][eCh].bAlgoInited[E_ALGO_TYPE_AE])
    {
        pAeInitParam = CamOsMemAlloc(sizeof(CusAEInitParam_t));
        if (pAeInitParam)
        {
            memset(pAeInitParam, 0, sizeof(CusAEInitParam_t));
            if (MI_ISP_CUS3A_GetAeInitStatus(eDev, eCh, pAeInitParam) == MI_SUCCESS)
            {
                if (ALGO_ADAPTOR(eDev, eCh, E_ALGO_TYPE_AE).AE.ctrl)
                    ALGO_ADAPTOR(eDev, eCh, E_ALGO_TYPE_AE)
                        .AE.ctrl(ALGO_ADAPTOR(eDev, eCh, E_ALGO_TYPE_AE).AE.pdata, ID_API_COMMON_REOPEN, pAeInitParam);
            }
            CamOsMemRelease(pAeInitParam);
        }
    }

    if (gCus3AChInfo[eDev][eCh].bAlgoInited[E_ALGO_TYPE_AWB])
    {
        if (ALGO_ADAPTOR(eDev, eCh, E_ALGO_TYPE_AWB).AWB.ctrl)
            ALGO_ADAPTOR(eDev, eCh, E_ALGO_TYPE_AWB)
                .AWB.ctrl(ALGO_ADAPTOR(eDev, eCh, E_ALGO_TYPE_AWB).AWB.pdata, ID_API_COMMON_REOPEN, NULL);
    }

    if (gCus3AChInfo[eDev][eCh].bAlgoInited[E_ALGO_TYPE_AF])
    {
        if (ALGO_ADAPTOR(eDev, eCh, E_ALGO_TYPE_AF).AF.ctrl)
            ALGO_ADAPTOR(eDev, eCh, E_ALGO_TYPE_AF)
                .AF.ctrl(ALGO_ADAPTOR(eDev, eCh, E_ALGO_TYPE_AF).AF.pdata, ID_API_COMMON_REOPEN, NULL);
    }
}

void *pAllocDmaBuffer(const char *pName, u32 nReqSize, u32 *pPhysAddr, u32 *pMiuAddr, u8 bCache)
{
    int s32Ret;
    u64 u64PhyAddr = 0;
    void *pVirtAddr = NULL;

    s32Ret = MI_SYS_MMA_Alloc(0, NULL, nReqSize, &u64PhyAddr);
    if (s32Ret != MI_SUCCESS)
        return NULL;

    *pMiuAddr = u64PhyAddr;
    *pPhysAddr = u64PhyAddr;

    s32Ret = MI_SYS_Mmap(u64PhyAddr, nReqSize, &pVirtAddr, bCache);
    if (s32Ret != MI_SUCCESS)
    {
        MI_SYS_MMA_Free(0, u64PhyAddr);
        return NULL;
    }

    return pVirtAddr;
}

int FreeDmaBuffer(const char *pName, u32 u32MiuAddr, void *pVirtAddr, u32 u32FreeSize)
{
    MI_SYS_Munmap(pVirtAddr, u32FreeSize);
    MI_SYS_MMA_Free(0, u32MiuAddr);

    return 0;
}

int CUS3A_CreateChannel(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh)
{
    int nRet;

    nRet = CUS3A_EnableUserspaceAE(eDev, eCh, 1);
    if (nRet != 0)
        return -1;

    nRet = CUS3A_EnableUserspaceAWB(eDev, eCh, 1);
    if (nRet != 0)
        return -1;

    nRet = CUS3A_EnableUserspaceAF(eDev, eCh, 1);
    if (nRet != 0)
        return -1;

    return nRet;
}

int CUS3A_DestroyChannel(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh)
{
    CUS3A_EnableUserspaceAE(eDev, eCh, 0);
    CUS3A_EnableUserspaceAWB(eDev, eCh, 0);
    CUS3A_EnableUserspaceAF(eDev, eCh, 0);

    return 0;
}

unsigned int CUS3A_GetVersion(char *pVerStr)
{
    if (pVerStr)
        strcpy(pVerStr, CUS3A_VER_STR);

    return (CUS3A_VER_MAJOR << 16) | CUS3A_VER_MINOR;
}

int CUS3A_GetAlgoStatus(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, CUS3A_ALGO_STATUS_t *pStatus)
{
    if (gCus3AChInfo[eDev][eCh].bAlgoInited[E_ALGO_TYPE_AE])
        pStatus->Ae = E_ALGO_STATUS_RUNNING;
    else
        pStatus->Ae = E_ALGO_STATUS_UNINIT;

    if (gCus3AChInfo[eDev][eCh].bAlgoInited[E_ALGO_TYPE_AWB])
        pStatus->Awb = E_ALGO_STATUS_RUNNING;
    else
        pStatus->Awb = E_ALGO_STATUS_UNINIT;

    if (gCus3AChInfo[eDev][eCh].bAlgoInited[E_ALGO_TYPE_AF])
        pStatus->Af = E_ALGO_STATUS_RUNNING;
    else
        pStatus->Af = E_ALGO_STATUS_UNINIT;

    return 0;
}

int CUS3A_SetRunMode(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, CUS3A_RUN_MODE_e eMode)
{
    CusInject3AEnable_t tEn;

    if (eMode >= E_CUS3A_MODE_MAX)
        return -1;

    CamOsMutexLock(&gCus3AMutexLock[eDev]);
    gCus3AChInfo[eDev][eCh].eRunMode = eMode;
    CamOsMutexUnlock(&gCus3AMutexLock[eDev]);

    tEn.bInject3A = (eMode == E_CUS3A_MODE_INJECT) ? 1 : 0;
    MI_ISP_CUS3A_InjectModeEnable(eDev, eCh, &tEn);

    return 0;
}

int CUS3A_RunOnceEn(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, u8 bAeEn, u8 bAwbEn, u8 bAfEn)
{
    CamOsMutexLock(&gCus3AMutexLock[eDev]);

    if ((bAeEn & 1) && !gCus3AChInfo[eDev][eCh].bAlgoInited[E_ALGO_TYPE_AE] && !gCus3AProcRoutineExit[eDev])
    {
        CamOsMutexLock(&gCusAeLock[eDev]);
        _CUS3A_AlgoInit(eDev, eCh, E_ALGO_TYPE_AE, 1);
        CamOsMutexUnlock(&gCusAeLock[eDev]);
    }
    else if (!(bAeEn & 1) && gCus3AChInfo[eDev][eCh].bAlgoInited[E_ALGO_TYPE_AE])
    {
        CamOsMutexLock(&gCusAeLock[eDev]);
        _CUS3A_AlgoDeinit(eDev, eCh, E_ALGO_TYPE_AE);
        CamOsMutexUnlock(&gCusAeLock[eDev]);
    }

    if ((bAwbEn & 1) && !gCus3AChInfo[eDev][eCh].bAlgoInited[E_ALGO_TYPE_AWB] && !gCus3AProcRoutineExit[eDev])
    {
        CamOsMutexLock(&gCusAwbLock[eDev]);
        _CUS3A_AlgoInit(eDev, eCh, E_ALGO_TYPE_AWB, 1);
        CamOsMutexUnlock(&gCusAwbLock[eDev]);
    }
    else if (!(bAwbEn & 1) && gCus3AChInfo[eDev][eCh].bAlgoInited[E_ALGO_TYPE_AWB])
    {
        _CUS3A_AlgoDeinit(eDev, eCh, E_ALGO_TYPE_AWB);
    }

    if ((bAfEn & 1) && !gCus3AChInfo[eDev][eCh].bAlgoInited[E_ALGO_TYPE_AF] && !gCus3AProcRoutineExit[eDev])
    {
        CamOsMutexLock(&gCusAfLock[eDev]);
        _CUS3A_AlgoInit(eDev, eCh, E_ALGO_TYPE_AF, 1);
        CamOsMutexUnlock(&gCusAfLock[eDev]);
    }
    else if (!(bAfEn & 1) && gCus3AChInfo[eDev][eCh].bAlgoInited[E_ALGO_TYPE_AF])
    {
        _CUS3A_AlgoDeinit(eDev, eCh, E_ALGO_TYPE_AF);
    }

    CamOsMutexUnlock(&gCus3AMutexLock[eDev]);

    return 0;
}

int CUS3A_RunOnce(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh)
{
    CamOsMutexLock(&gCus3AMutexLock[eDev]);

    if (gCus3AChInfo[eDev][eCh].bAlgoInited[E_ALGO_TYPE_AE] && !gCus3AProcRoutineExit[eDev])
    {
        CamOsMutexLock(&gCusAeLock[eDev]);
        Cus3A_ProcAE(eDev, eCh);
        CamOsMutexUnlock(&gCusAeLock[eDev]);
    }

    if (gCus3AChInfo[eDev][eCh].bAlgoInited[E_ALGO_TYPE_AWB] && !gCus3AProcRoutineExit[eDev])
    {
        CamOsMutexLock(&gCusAwbLock[eDev]);
        Cus3A_ProcAWB(eDev, eCh);
        CamOsMutexUnlock(&gCusAwbLock[eDev]);
    }

    if (gCus3AChInfo[eDev][eCh].bAlgoInited[E_ALGO_TYPE_AF] && !gCus3AProcRoutineExit[eDev])
    {
        CamOsMutexLock(&gCusAfLock[eDev]);
        Cus3A_ProcAF(eDev, eCh);
        CamOsMutexUnlock(&gCusAfLock[eDev]);
    }

    CamOsMutexUnlock(&gCus3AMutexLock[eDev]);

    return 0;
}

int CUS3A_AeAvgDownSample(const ISP_AE_SAMPLE *pInBuf, ISP_AE_SAMPLE *pOutBuf, unsigned int nInBlkX,
                          unsigned int nInBlkY, unsigned int nOutBlkX, unsigned int nOutBlkY)
{
    u8 NumX_User = nOutBlkX;
    u8 NumY_User = nOutBlkY;
    u8 NumX_Max = nInBlkX;
    u8 NumY_Max = nInBlkY;
    const ISP_AE_SAMPLE *In_Buf = pInBuf;
    ISP_AE_SAMPLE *Out_Buf = pOutBuf;

    u8 i, j, m, n;
    u8 Start_X, End_X, Start_Y, End_Y;
    u16 Sum;

    if (nOutBlkX > nInBlkX || nOutBlkY > nInBlkY)
        return -1;

    NumX_User = (NumX_User < NumX_Max) ? NumX_User : NumX_Max;
    NumY_User = (NumY_User < NumY_Max) ? NumY_User : NumY_Max;

    for (i = 0; i < NumX_User; i++)
    {
        for (j = 0; j < NumY_User; j++)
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
            Out_Buf[i + j * NumX_User].r = (Sum + (((End_X - Start_X) * (End_Y - Start_Y)) >> 1))
                                               / ((End_X - Start_X) * (End_Y - Start_Y));

            Sum = 0;
            for (m = Start_X; m < End_X; m++)
            {
                for (n = Start_Y; n < End_Y; n++)
                {
                    Sum += In_Buf[n * NumX_Max + m].g;
                }
            }
            Out_Buf[i + j * NumX_User].g = (Sum + (((End_X - Start_X) * (End_Y - Start_Y)) >> 1))
                                               / ((End_X - Start_X) * (End_Y - Start_Y));

            Sum = 0;
            for (m = Start_X; m < End_X; m++)
            {
                for (n = Start_Y; n < End_Y; n++)
                {
                    Sum += In_Buf[n * NumX_Max + m].b;
                }
            }
            Out_Buf[i + j * NumX_User].b = (Sum + (((End_X - Start_X) * (End_Y - Start_Y)) >> 1))
                                               / ((End_X - Start_X) * (End_Y - Start_Y));

            Sum = 0;
            for (m = Start_X; m < End_X; m++)
            {
                for (n = Start_Y; n < End_Y; n++)
                {
                    Sum += In_Buf[n * NumX_Max + m].y;
                }
            }
            Out_Buf[i + j * NumX_User].y = (Sum + (((End_X - Start_X) * (End_Y - Start_Y)) >> 1))
                                               / ((End_X - Start_X) * (End_Y - Start_Y));
        }
    }

    return 0;
}

unsigned int CUS3A_SetAlgoPause(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eIspCh, u8 uFlag)
{
    gCus3AChInfo[eDev][eIspCh].bAlgoPause = uFlag;

    return 0;
}

static inline void _Cus3A_ProcDbgCmd(CUS3A_ISP_DEV_e eDev, u64 uDbgCmd)
{
    Cus3aDbgParam_t *pParam = (Cus3aDbgParam_t *)&uDbgCmd;

    switch (pParam->uCtrl)
    {
        case CUS3A_DBG_CTRL_PAUSE:
            CUS3A_SetAlgoPause(eDev, pParam->uCh, pParam->uParam);
            break;
        default:
            break;
    }
}
