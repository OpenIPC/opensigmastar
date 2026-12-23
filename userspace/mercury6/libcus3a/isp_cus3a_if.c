#define _GNU_SOURCE

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_isp_iq_datatype.h"
#include "mi_isp_hw_dep_datatype.h"
#include "isp_cus3a_if.h"
#include "mi_sys.h"
#include "mi_isp_cus3a_api.h"
#include "mi_isp_iq.h"
#include "mi_isp_api_id.h"
#include "isp_cus3a_if_private.h"

typedef enum
{
    E_USERSPACE_3A_DISABLE = 0,
    E_USERSPACE_3A_ENABLE = 1,
    E_USERSPACE_3A_ACTIVE = 2,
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
    u8 bEn[E_ALGO_TYPE_MAX];
    AlgoAdaptor_t tAdaptor[E_ALGO_ADAPTOR_MAX];
    u8 nAdapSel[E_ALGO_TYPE_MAX];
    u8 bAlgoInited[E_ALGO_TYPE_MAX];
    USERSPACE_3A_STATUS_e bNativeAe;
    USERSPACE_3A_STATUS_e bNativeAwb;
    USERSPACE_3A_STATUS_e bNativeAf;
} ChInfo_t;

ChInfo_t gCus3AChInfo[MAX_CUST_3A_DEV_NUM][MAX_CUST_3A_CHINFO_NUM];

typedef struct
{
    u32 u32ChStatus;
    u32 u32ChAeEn;
    u32 u32ChAwbEn;
    u32 u32ChAfEn;
    u32 u32ChReopen;
    u32 u32ChAlgoBypass[3];
} IspPollStatus_t;

int CUS3A_Init(CUS3A_ISP_DEV_e eDev);
void CUS3A_Release(CUS3A_ISP_DEV_e eDev);
static inline int _DoAeInit(u32 nDev, u32 nCh);
static inline void CUS3A_AESetInterface(u32 nDev, u32 nCh, ISP_AE_INTERFACE *pAE);
int CUS3A_EnableUserspaceAE(u32 nDev, u32 nCh, u8 bEn);
static inline void CUS3A_AWBSetInterface(u32 nDev, u32 nCh, ISP_AWB_INTERFACE *pAWB);
int CUS3A_EnableUserspaceAWB(u32 nDev, u32 nCh, u8 bEn);
static inline void CUS3A_AFSetInterface(u32 nDev, u32 nCh, ISP_AF_INTERFACE *pAF);
int CUS3A_EnableUserspaceAF(u32 nDev, u32 nCh, u8 bEn);
int CUS3A_RegInterface(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, ISP_AE_INTERFACE *pAE, ISP_AWB_INTERFACE *pAWB, ISP_AF_INTERFACE *pAF);
int CUS3A_RegInterfaceEX(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, CUS3A_ALGO_ADAPTOR_e eAdaptor, CUS3A_ALGO_TYPE_e eType, void *pAlgo);
int CUS3A_SetAlgoAdaptor(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e nCh, CUS3A_ALGO_ADAPTOR_e eAdaptor, CUS3A_ALGO_TYPE_e eType);
int CUS3A_GetAlgoAdaptor(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e nCh, CUS3A_ALGO_TYPE_e eType);
int CUS3A_AERegInterface(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, ISP_AE_INTERFACE *pAE);
int CUS3A_AWBRegInterface(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, ISP_AWB_INTERFACE *pAWB);
int CUS3A_AFRegInterface(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, ISP_AF_INTERFACE *pAF);
static inline int poll_isp(int fd, int timeout, IspPollStatus_t *pStatus);
int Cus3AOpenIspFrameSync(int *fd);
int Cus3ACloseIspFrameSync(int fd);
unsigned int Cus3AWaitIspFrameSync(int fd, int timeout);
static int Cus3A_ProcAE(unsigned int nDev, int nCh);
static inline int Cus3A_ProcAWB(unsigned int nDev, int nCh);
static int _DoAfInit(u32 nDev, u32 nCh);
static inline int Cus3A_ProcAF(int nDev, int nCh);
void *Cus3A_ProcRoutine(void *data);
int Cus3A_ProcAeCtrl(u32 nDev, u32 nCh, ISP_AE_CTRL_CMD cmd, void *param);
int Cus3A_ProcAwbCtrl(u32 nDev, u32 nCh, ISP_AWB_CTRL_CMD cmd, void *param);
int Cus3A_ProcAfCtrl(u32 nDev, u32 nCh, ISP_AWB_CTRL_CMD cmd, void *param);
static inline void _CUS3A_AlgoInit(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, CUS3A_ALGO_TYPE_e eType);
static void _CUS3A_AlgoInitForApi(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, CUS3A_ALGO_TYPE_e eType);
static inline void _CUS3A_AlgoDeinit(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, CUS3A_ALGO_TYPE_e eType);
static inline void _CUS3A_IspReopen(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh);
void *pAllocDmaBuffer(const char *pName, u32 nReqSize, u32 *pPhysAddr, u32 *pMiuAddr, u8 bCache);
int FreeDmaBuffer(const char *pName, u32 u32MiuAddr, void *pVirtAddr, u32 u32FreeSize);
int CUS3A_CreateChannel(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh);
int CUS3A_DestroyChannel(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh);
unsigned int CUS3A_GetVersion(char *pVerStr);
int CUS3A_GetAlgoStatus(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, CUS3A_ALGO_STATUS_t *pStatus);
int CUS3A_AeAvgDownSample(const ISP_AE_SAMPLE *pInBuf, ISP_AE_SAMPLE *pOutBuf, unsigned int nInBlkX, unsigned int nInBlkY, unsigned int nOutBlkX, unsigned int nOutBlkY);

static u32 gCus3AProcRoutineExit[MAX_CUST_3A_DEV_NUM] = {1, 1};
static long int m_allocator_mem_mode;
pthread_t g_thread[MAX_CUST_3A_DEV_NUM];

CamOsMutex_t gCus3AMutexLock[MAX_CUST_3A_DEV_NUM];
static int g_RefCount[MAX_CUST_3A_DEV_NUM];

int CUS3A_Init(CUS3A_ISP_DEV_e eDev)
{
    static char sstar_mi_sys_version_string[] = MACRO_TO_STRING(SIGMASTAR_MODULE_VERSION);
    int r;
    pthread_attr_t attr;

    struct sched_param param;

    CamOsPrintf("CUS3A ver : %s, date:%s \n", sstar_mi_sys_version_string, "Nov 16 2021");

    if (g_RefCount[eDev]++ > 0)
    {
        return 0;
    }

    memset(&gCus3AChInfo[eDev], 0, sizeof(gCus3AChInfo[eDev]));
    gCus3AProcRoutineExit[eDev] = 0;

    CamOsMutexInit(&gCus3AMutexLock[eDev]);

    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    r = pthread_create(&g_thread[eDev], NULL, Cus3A_ProcRoutine, (void *)eDev);
    if (r == 0)
    {
        char sThreadName[32];
        CamOsSnprintf(sThreadName, sizeof(sThreadName), "3A_Proc_%d", eDev);
        pthread_setname_np(g_thread[eDev], sThreadName);
        param.sched_priority = 95;
        pthread_setschedparam(g_thread[eDev], SCHED_RR, &param);
    }
    pthread_attr_destroy(&attr);

    if (r != 0)
    {
        CamOsMutexDestroy(&gCus3AMutexLock[eDev]);
        g_RefCount[eDev]--;
        CamOsPrintf("Failed to create Cus3A thread for Dev%d. err=%d\n", eDev, r);
    }

    return r;
}

void CUS3A_Release(CUS3A_ISP_DEV_e eDev)
{
    if (g_RefCount[eDev] > 0)
    {
        g_RefCount[eDev]--;
        if (g_RefCount[eDev] == 0)
        {
            gCus3AProcRoutineExit[eDev] = 1;
            pthread_join(g_thread[eDev], NULL);
            memset(&gCus3AChInfo[eDev], 0, sizeof(gCus3AChInfo[eDev]));
            CamOsMutexDestroy(&gCus3AMutexLock[eDev]);
        }
    }
}

static inline int _DoAeInit(u32 nDev, u32 nCh)
{
    ISP_AE_INIT_PARAM tParam;
    MI_S32 sret;
    CusAEInitParam_t *pAeInitParam;

    if (gCus3AChInfo[nDev][nCh].tAdaptor[gCus3AChInfo[nDev][nCh].nAdapSel[E_ALGO_TYPE_AE]].AE.init)
    {
        pAeInitParam = CamOsMemAlloc(sizeof(CusAEInitParam_t));
        memset(pAeInitParam, 0, sizeof(CusAEInitParam_t));
        sret = MI_ISP_CUS3A_GetAeInitStatus(nDev, nCh, pAeInitParam);
        if (sret != MI_SUCCESS)
        {
            CamOsPrintf("[%s] Sensor have NOT been initialized!sret = %d\n", __FUNCTION__, sret);
            gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AE] = 0;
            CamOsMemRelease(pAeInitParam);
            return -1;
        }

        if (pAeInitParam->Size == 0)
        {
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

        gCus3AChInfo[nDev][nCh].tAdaptor[gCus3AChInfo[nDev][nCh].nAdapSel[E_ALGO_TYPE_AE]].AE.init(gCus3AChInfo[nDev][nCh].tAdaptor[gCus3AChInfo[nDev][nCh].nAdapSel[E_ALGO_TYPE_AE]].AE.pdata, &tParam);
        gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AE] = 1;

        CamOsMemRelease(pAeInitParam);
    }

    return 0;
}

static inline void CUS3A_AESetInterface(u32 nDev, u32 nCh, ISP_AE_INTERFACE *pAE)
{
    ChInfo_t *pChInfo = &gCus3AChInfo[nDev][nCh];

    if (pAE)
    {
        CUS3A_AESetInterface(nDev, nCh, NULL);
        pChInfo->tAdaptor[pChInfo->nAdapSel[E_ALGO_TYPE_AE]].AE = *pAE;
        pChInfo->bEn[E_ALGO_TYPE_AE] = 1;
        pChInfo->bAlgoInited[E_ALGO_TYPE_AE] = 0;
    }
    else
    {
        _CUS3A_AlgoDeinit(nDev, nCh, E_ALGO_TYPE_AE);

        pChInfo->bEn[E_ALGO_TYPE_AE] = 0;
        memset(&pChInfo->tAdaptor[pChInfo->nAdapSel[E_ALGO_TYPE_AE]].AE, 0, sizeof(ISP_AE_INTERFACE));
    }
}

inline int CUS3A_EnableUserspaceAE(u32 nDev, u32 nCh, u8 bEn)
{
    int nRet;
    ISP_AE_INTERFACE tAeIf;
    Cus3AEnable_t tEn = {1, 1, 1};

    if (bEn)
    {
        Sigma3AGetAeInterface(nDev, nCh, &tAeIf);
        nRet = CUS3A_RegInterfaceEX(nDev, nCh, E_ALGO_ADAPTOR_NATIVE, E_ALGO_TYPE_AE, &tAeIf);
        MI_ISP_CUS3A_Enable(nDev, nCh, &tEn);
    }
    else
    {
        nRet = CUS3A_RegInterfaceEX(nDev, nCh, E_ALGO_ADAPTOR_NATIVE, E_ALGO_TYPE_AE, NULL);
    }
    return nRet;
}

static inline void CUS3A_AWBSetInterface(u32 nDev, u32 nCh, ISP_AWB_INTERFACE *pAWB)
{
    ChInfo_t *pChInfo = &gCus3AChInfo[nDev][nCh];

    if (pAWB)
    {
        CUS3A_AWBSetInterface(nDev, nCh, NULL);
        pChInfo->tAdaptor[pChInfo->nAdapSel[E_ALGO_TYPE_AWB]].AWB = *pAWB;
        pChInfo->bEn[E_ALGO_TYPE_AWB] = 1;
        pChInfo->bAlgoInited[E_ALGO_TYPE_AWB] = 0;
    }
    else
    {
        _CUS3A_AlgoDeinit(nDev, nCh, E_ALGO_TYPE_AWB);

        pChInfo->bEn[E_ALGO_TYPE_AWB] = 0;
        memset(&pChInfo->tAdaptor[pChInfo->nAdapSel[E_ALGO_TYPE_AWB]].AWB, 0, sizeof(ISP_AWB_INTERFACE));
    }
}

inline int CUS3A_EnableUserspaceAWB(u32 nDev, u32 nCh, u8 bEn)
{
    int nRet;
    ISP_AWB_INTERFACE tAwbIf;
    Cus3AEnable_t tEn = {1, 1, 1};

    if (bEn)
    {
        Sigma3AGetAwbInterface(nDev, nCh, &tAwbIf);
        nRet = CUS3A_RegInterfaceEX(nDev, nCh, E_ALGO_ADAPTOR_NATIVE, E_ALGO_TYPE_AWB, &tAwbIf);
        MI_ISP_CUS3A_Enable(nDev, nCh, &tEn);
    }
    else
    {
        nRet = CUS3A_RegInterfaceEX(nDev, nCh, E_ALGO_ADAPTOR_NATIVE, E_ALGO_TYPE_AWB, NULL);
    }
    return nRet;
}

static inline void CUS3A_AFSetInterface(u32 nDev, u32 nCh, ISP_AF_INTERFACE *pAF)
{
    ChInfo_t *pChInfo = &gCus3AChInfo[nDev][nCh];

    if (pAF)
    {
        CUS3A_AFSetInterface(nDev, nCh, NULL);
        pChInfo->tAdaptor[pChInfo->nAdapSel[E_ALGO_TYPE_AF]].AF = *pAF;
        pChInfo->bEn[E_ALGO_TYPE_AF] = 1;
        pChInfo->bAlgoInited[E_ALGO_TYPE_AF] = 0;
    }
    else
    {
        pChInfo->bEn[E_ALGO_TYPE_AF] = 0;

        _CUS3A_AlgoDeinit(nDev, nCh, E_ALGO_TYPE_AF);

        memset(&pChInfo->tAdaptor[pChInfo->nAdapSel[E_ALGO_TYPE_AF]].AF, 0, sizeof(ISP_AF_INTERFACE));
    }
}

inline int CUS3A_EnableUserspaceAF(u32 nDev, u32 nCh, u8 bEn)
{
    int nRet;
    ISP_AF_INTERFACE tAfIf;
    Cus3AEnable_t tEn = {1, 1, 1};

    if (bEn)
    {
        Sigma3AGetAfInterface(nDev, nCh, &tAfIf);
        nRet = CUS3A_RegInterfaceEX(nDev, nCh, E_ALGO_ADAPTOR_NATIVE, E_ALGO_TYPE_AF, &tAfIf);
        MI_ISP_CUS3A_Enable(nDev, nCh, &tEn);
    }
    else
    {
        nRet = CUS3A_RegInterfaceEX(nDev, nCh, E_ALGO_ADAPTOR_NATIVE, E_ALGO_TYPE_AF, NULL);
    }
    return nRet;
}

int CUS3A_RegInterface(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, ISP_AE_INTERFACE *pAE, ISP_AWB_INTERFACE *pAWB, ISP_AF_INTERFACE *pAF)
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

int CUS3A_RegInterfaceEX(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, CUS3A_ALGO_ADAPTOR_e eAdaptor, CUS3A_ALGO_TYPE_e eType, void *pAlgo)
{
    CamOsPrintf("CUS3A_RegInterfaceEX Ch=%d, Adap=%d, Type=%d\n", eCh, eAdaptor, eType);

    CamOsMutexLock(&gCus3AMutexLock[eDev]);

    if (gCus3AChInfo[eDev][eCh].nAdapSel[eType] == eAdaptor)
    {
        _CUS3A_AlgoDeinit(eDev, eCh, eType);
    }

    switch (eType)
    {
        case E_ALGO_TYPE_AE:
            if (pAlgo)
                gCus3AChInfo[eDev][eCh].tAdaptor[eAdaptor].AE = *(ISP_AE_INTERFACE *)pAlgo;
            else
                memset(&gCus3AChInfo[eDev][eCh].tAdaptor[eAdaptor].AE, 0, sizeof(ISP_AE_INTERFACE));
            break;
        case E_ALGO_TYPE_AWB:
            if (pAlgo)
                gCus3AChInfo[eDev][eCh].tAdaptor[eAdaptor].AWB = *(ISP_AWB_INTERFACE *)pAlgo;
            else
                memset(&gCus3AChInfo[eDev][eCh].tAdaptor[eAdaptor].AWB, 0, sizeof(ISP_AWB_INTERFACE));
            break;
        case E_ALGO_TYPE_AF:
            if (pAlgo)
                gCus3AChInfo[eDev][eCh].tAdaptor[eAdaptor].AF = *(ISP_AF_INTERFACE *)pAlgo;
            else
                memset(&gCus3AChInfo[eDev][eCh].tAdaptor[eAdaptor].AF, 0, sizeof(ISP_AF_INTERFACE));
            break;
        default:
            break;
    }

    CamOsMutexUnlock(&gCus3AMutexLock[eDev]);

    return 0;
}

int CUS3A_SetAlgoAdaptor(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e nCh, CUS3A_ALGO_ADAPTOR_e eAdaptor, CUS3A_ALGO_TYPE_e eType)
{
    ChInfo_t *pChInfo;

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
    int iret_val;
    Cus3AEnable_t bEn;
    ChInfo_t *pChInfo;

    CamOsMutexLock(&gCus3AMutexLock[eDev]);

    if (pAE)
    {
        CUS3A_AESetInterface(eDev, eCh, pAE);
    }
    else
        CUS3A_AESetInterface(eDev, eCh, NULL);

    CamOsMutexUnlock(&gCus3AMutexLock[eDev]);

    pChInfo = &gCus3AChInfo[eDev][eCh];
    bEn.bAE = pChInfo->bEn[E_ALGO_TYPE_AE];
    bEn.bAWB = pChInfo->bEn[E_ALGO_TYPE_AWB];
    bEn.bAF = pChInfo->bEn[E_ALGO_TYPE_AF];
    iret_val = MI_ISP_CUS3A_Enable(eDev, eCh, &bEn) ? CUS_3A_ERROR : CUS_3A_SUCCESS;

    return iret_val;
}

int CUS3A_AWBRegInterface(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, ISP_AWB_INTERFACE *pAWB)
{
    int iret_val;
    Cus3AEnable_t bEn;
    ChInfo_t *pChInfo;

    CamOsMutexLock(&gCus3AMutexLock[eDev]);

    if (pAWB)
    {
        CUS3A_AWBSetInterface(eDev, eCh, pAWB);
    }
    else
        CUS3A_AWBSetInterface(eDev, eCh, NULL);

    CamOsMutexUnlock(&gCus3AMutexLock[eDev]);

    pChInfo = &gCus3AChInfo[eDev][eCh];
    bEn.bAE = pChInfo->bEn[E_ALGO_TYPE_AE];
    bEn.bAWB = pChInfo->bEn[E_ALGO_TYPE_AWB];
    bEn.bAF = pChInfo->bEn[E_ALGO_TYPE_AF];
    iret_val = MI_ISP_CUS3A_Enable(eDev, eCh, &bEn) ? CUS_3A_ERROR : CUS_3A_SUCCESS;

    return iret_val;
}

int CUS3A_AFRegInterface(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, ISP_AF_INTERFACE *pAF)
{
    int iret_val;
    Cus3AEnable_t bEn;
    ChInfo_t *pChInfo;

    CamOsMutexLock(&gCus3AMutexLock[eDev]);

    if (pAF)
    {
        CUS3A_AFSetInterface(eDev, eCh, pAF);
    }
    else
        CUS3A_AFSetInterface(eDev, eCh, NULL);

    CamOsMutexUnlock(&gCus3AMutexLock[eDev]);

    pChInfo = &gCus3AChInfo[eDev][eCh];
    bEn.bAE = pChInfo->bEn[E_ALGO_TYPE_AE];
    bEn.bAWB = pChInfo->bEn[E_ALGO_TYPE_AWB];
    bEn.bAF = pChInfo->bEn[E_ALGO_TYPE_AF];
    iret_val = MI_ISP_CUS3A_Enable(eDev, eCh, &bEn) ? CUS_3A_ERROR : CUS_3A_SUCCESS;

    return iret_val;
}

static inline int poll_isp(int fd, int timeout, IspPollStatus_t *pStatus)
{
    struct pollfd pfd[1];
    int ret;
    IspPollStatus_t tStatus;

    memset(&tStatus, 0, sizeof(tStatus));

    pfd[0].fd = fd;
    pfd[0].events = POLLIN;

    ret = poll(pfd, 1, timeout);
    if (ret > 0)
    {
        if (pfd[0].revents)
        {
            read(fd, &tStatus, sizeof(tStatus));
        }
    }

    *pStatus = tStatus;

    return ret;
}

int Cus3AOpenIspFrameSync(int *fd)
{
    *fd = open("/dev/isp_fe", O_RDWR);
    if (*fd < 0)
    {
        CamOsPrintf("[%s] Open fail!fd = %d\n", __FUNCTION__, *fd);
        return -1;
    }
    return 0;
}

int Cus3ACloseIspFrameSync(int fd)
{
    close(fd);
    return 0;
}

unsigned int Cus3AWaitIspFrameSync(int fd, int timeout)
{
    int ret;
    IspPollStatus_t tStatus;

    ret = poll_isp(fd, timeout, &tStatus);
    if (ret < 0)
    {
        CamOsPrintf("[%s] poll error\n", __FUNCTION__);
    }

    return tStatus.u32ChStatus;
}

static int Cus3A_ProcAE(unsigned int nDev, int nCh)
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

    if (gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AE] == 0 || gCus3AChInfo[nDev][nCh].tAdaptor[gCus3AChInfo[nDev][nCh].nAdapSel[E_ALGO_TYPE_AE]].AE.run == NULL)
        return 0;

    static MI_ISP_AE_HW_STATISTICS_t tAeAvg;
    static MI_ISP_HISTO_HW_STATISTICS_t tAeHisto0;
    static MI_ISP_HISTO_HW_STATISTICS_t tAeHisto1;
    static MI_ISP_RGBIR_HISTO_HW_STATISTICS_t tRgbIrHisto;

    pAvg = &tAeAvg;
    pHisto0 = &tAeHisto0;
    pHisto1 = &tAeHisto1;
    pRgbIrHisto = &tRgbIrHisto;

    sret = MI_ISP_AE_GetAeHwAvgStats(nDev, nCh, pAvg);
    if (sret != MI_SUCCESS)
    {
        CamOsPrintf("%s,%d error!\n", __FUNCTION__, 889);
        return 0;
    }

    sret = MI_ISP_AE_GetHisto0HwStats(nDev, nCh, pHisto0);
    if (sret != MI_SUCCESS)
    {
        CamOsPrintf("%s,%d error!\n", __FUNCTION__, 897);
        return 0;
    }

    sret = MI_ISP_AE_GetHisto1HwStats(nDev, nCh, pHisto1);
    if (sret != MI_SUCCESS)
    {
        memset(pHisto1, 0, sizeof(MI_ISP_HISTO_HW_STATISTICS_t));
    }

    sret = MI_ISP_AE_GetRgbIrHistoHwStats(nDev, nCh, pRgbIrHisto);
    if (sret != MI_SUCCESS)
    {
        memset(pRgbIrHisto, 0, sizeof(MI_ISP_RGBIR_HISTO_HW_STATISTICS_t));
    }

    memset(&tCusAeInfo, 0, sizeof(CusAEInfo_t));
    sret = MI_ISP_CUS3A_GetAeStatus(nDev, nCh, &tCusAeInfo);
    if (sret != MI_SUCCESS)
    {
        printf("%s,%d error!\n", __FUNCTION__, 921);
        return 0;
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

    if (gCus3AChInfo[nDev][nCh].tAdaptor[gCus3AChInfo[nDev][nCh].nAdapSel[E_ALGO_TYPE_AE]].AE.run)
    {
        gCus3AChInfo[nDev][nCh].tAdaptor[gCus3AChInfo[nDev][nCh].nAdapSel[E_ALGO_TYPE_AE]].AE.run(gCus3AChInfo[nDev][nCh].tAdaptor[gCus3AChInfo[nDev][nCh].nAdapSel[E_ALGO_TYPE_AE]].AE.pdata, &tAeInfo, &tAeResult);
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

    sret = MI_ISP_CUS3A_SetAeParam(nDev, nCh, &tCusAeResult);
    if (sret != MI_SUCCESS)
    {
        CamOsPrintf("%s,%d error!\n", __FUNCTION__, 993);
    }

    return 0;
}

static inline int Cus3A_ProcAWB(unsigned int nDev, int nCh)
{
    MI_ISP_AWB_HW_STATISTICS_t *pAvg;
    MI_ISP_AWB_HW_STATISTICS_t *pAvgShort = NULL;
    CusAWBInfo_t tCusAwbInfo;
    CusAWBResult_t tCusAwbResult;
    ISP_AWB_INFO tAwbInfo;
    ISP_AWB_RESULT tAwbResult;
    MI_S32 sret;

    if (gCus3AChInfo[nDev][nCh].tAdaptor[gCus3AChInfo[nDev][nCh].nAdapSel[E_ALGO_TYPE_AWB]].AWB.run == NULL)
        return 0;

    static MI_ISP_AWB_HW_STATISTICS_t gAwbAvg;

    pAvg = &gAwbAvg;

    sret = MI_ISP_AWB_GetAwbHwAvgStats(nDev, nCh, pAvg);
    if (sret != MI_SUCCESS)
    {
        CamOsPrintf("%s,%d error!\n", __FUNCTION__, 1039);
        return 0;
    }

    memset(&tCusAwbInfo, 0, sizeof(CusAWBInfo_t));
    sret = MI_ISP_CUS3A_GetAwbStatus(nDev, nCh, &tCusAwbInfo);
    if (sret != MI_SUCCESS)
    {
        CamOsPrintf("%s,%d error!\n", __FUNCTION__, 1049);
        return 0;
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
        static MI_ISP_AWB_HW_STATISTICS_t tAvgShort;

        pAvgShort = &tAvgShort;
        sret = MI_ISP_AWB_GetAwbHwAvgStatsShort(nDev, nCh, pAvgShort);
        if (sret != MI_SUCCESS)
        {
            CamOsPrintf("%s,%d error!\n", __FUNCTION__, 1078);
            return 0;
        }
    }
    tAwbInfo.pAwbStatisShort = pAvgShort ? (ISP_AWB_SAMPLE *)pAvgShort->nAvg : NULL;

    memset(&tAwbResult, 0, sizeof(ISP_AWB_RESULT));
    tAwbResult.Size = sizeof(ISP_AWB_RESULT);
    tAwbResult.Change = 0;
    tAwbResult.R_gain = tCusAwbInfo.CurRGain;
    tAwbResult.G_gain = tCusAwbInfo.CurGGain;
    tAwbResult.B_gain = tCusAwbInfo.CurBGain;

    if (gCus3AChInfo[nDev][nCh].tAdaptor[gCus3AChInfo[nDev][nCh].nAdapSel[E_ALGO_TYPE_AWB]].AWB.run)
    {
        gCus3AChInfo[nDev][nCh].tAdaptor[gCus3AChInfo[nDev][nCh].nAdapSel[E_ALGO_TYPE_AWB]].AWB.run(gCus3AChInfo[nDev][nCh].tAdaptor[gCus3AChInfo[nDev][nCh].nAdapSel[E_ALGO_TYPE_AWB]].AWB.pdata, &tAwbInfo, &tAwbResult);
    }

    tCusAwbResult.Size = sizeof(CusAEResult_t);
    tCusAwbResult.Change = tAwbResult.Change;
    tCusAwbResult.ColorTmp = tAwbResult.ColorTmp;
    tCusAwbResult.R_gain = tAwbResult.R_gain;
    tCusAwbResult.G_gain = tAwbResult.G_gain;
    tCusAwbResult.B_gain = tAwbResult.B_gain;

    sret = MI_ISP_CUS3A_SetAwbParam(nDev, nCh, &tCusAwbResult);
    if (sret != MI_SUCCESS)
    {
        CamOsPrintf("%s,%d error!\n", __FUNCTION__, 1114);
    }

    return 0;
}

static int _DoAfInit(u32 nDev, u32 nCh)
{
    if (gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AF] == 0
        && gCus3AChInfo[nDev][nCh].tAdaptor[gCus3AChInfo[nDev][nCh].nAdapSel[E_ALGO_TYPE_AF]].AF.init)
    {
        CusAFInfo_t tCusAfInfo;
        ISP_AF_INIT_PARAM tAfInitParam;

        memset(&tCusAfInfo, 0, sizeof(CusAFInfo_t));
        memset(&tAfInitParam, 0, sizeof(ISP_AF_INIT_PARAM));

        MI_ISP_CUS3A_GetAfStatus(nDev, nCh, &tCusAfInfo);

        tAfInitParam.Size = sizeof(ISP_AF_INIT_PARAM);
        tAfInitParam.CurPos = tCusAfInfo.CurPos;
        tAfInitParam.MaxPos = tCusAfInfo.MaxPos;
        tAfInitParam.MinPos = tCusAfInfo.MinPos;
        tAfInitParam.MinStep = 1;
        tAfInitParam.MaxStep = tCusAfInfo.MaxPos - tCusAfInfo.MinPos;

        gCus3AChInfo[nDev][nCh].tAdaptor[gCus3AChInfo[nDev][nCh].nAdapSel[E_ALGO_TYPE_AF]].AF.init(gCus3AChInfo[nDev][nCh].tAdaptor[gCus3AChInfo[nDev][nCh].nAdapSel[E_ALGO_TYPE_AF]].AF.pdata, &tAfInitParam);
    }

    return 0;
}

static inline int Cus3A_ProcAF(int nDev, int nCh)
{
    ISP_AF_RESULT result;
    ISP_AF_INFO *af_info;
    CusAFInfo_t tCusAfInfo;
    CusAfResult_t tCusAfResult;
    MI_S32 sret;

    if (gCus3AChInfo[nDev][nCh].tAdaptor[gCus3AChInfo[nDev][nCh].nAdapSel[E_ALGO_TYPE_AF]].AF.run == NULL)
        return 0;

    if (gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AF] == 0)
        return 0;

    memset(&result, 0, sizeof(ISP_AF_RESULT));

    static ISP_AF_INFO t_af_info;
    static ISP_AF_INFO_STATS af_stats;

    af_info = &t_af_info;
    af_info->pStats = &af_stats;

    tCusAfInfo.Size = sizeof(CusAFInfo_t);
    MI_ISP_CUS3A_GetAfStatus(nDev, nCh, &tCusAfInfo);
    af_info->CurPos = tCusAfInfo.CurPos;
    af_info->MaxPos = tCusAfInfo.MaxPos;
    af_info->MinPos = tCusAfInfo.MinPos;

    af_info->Size = sizeof(af_info);
    sret = MI_ISP_CUS3A_GetAFStats(nDev, nCh, (CusAFStats_t *)af_info->pStats);
    if (sret != MI_SUCCESS)
    {
        CamOsPrintf("%s,%d error!\n", __FUNCTION__, 1203);
        return 0;
    }

    if (gCus3AChInfo[nDev][nCh].tAdaptor[gCus3AChInfo[nDev][nCh].nAdapSel[E_ALGO_TYPE_AF]].AF.run)
    {
        gCus3AChInfo[nDev][nCh].tAdaptor[gCus3AChInfo[nDev][nCh].nAdapSel[E_ALGO_TYPE_AF]].AF.run(gCus3AChInfo[nDev][nCh].tAdaptor[gCus3AChInfo[nDev][nCh].nAdapSel[E_ALGO_TYPE_AF]].AF.pdata, af_info, &result);
    }

    tCusAfResult.Size = sizeof(CusAfResult_t);
    tCusAfResult.NextPos = result.NextPos;
    tCusAfResult.Change = result.Change;

    sret = MI_ISP_CUS3A_SetAfParam(nDev, nCh, &tCusAfResult);
    if (sret != MI_SUCCESS)
    {
        CamOsPrintf("%s,%d error!\n", __FUNCTION__, 1221);
    }

    return 0;
}

void *Cus3A_ProcRoutine(void *data)
{
    int nCh;
    int isp_fe = open("/dev/isp_fe", O_RDWR);
    u32 nDev = (u32)data;

    while (!gCus3AProcRoutineExit[nDev])
    {
        int ret;
        IspPollStatus_t tStatus;

        ret = poll_isp(isp_fe, 1000, &tStatus);
        u32 u32FrameStatus = tStatus.u32ChStatus;

        if (ret < 0)
        {
            CamOsPrintf("[Cus3A_ProcRoutine] err exit. %d\n", ret);
            break;
        }

        if (ret == 0)
        {
            continue;
        }

        for (nCh = 0; nCh < MAX_CUST_3A_CHINFO_NUM && !gCus3AProcRoutineExit[nDev]; nCh++)
        {
            if (tStatus.u32ChAeEn & (1 << nCh))
            {
                if (!gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AE])
                {
                    CamOsMutexLock(&gCus3AMutexLock[nDev]);
                    _CUS3A_AlgoInit(nDev, nCh, E_ALGO_TYPE_AE);
                    CamOsMutexUnlock(&gCus3AMutexLock[nDev]);
                }
            }
            else if (gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AE])
            {
                CamOsMutexLock(&gCus3AMutexLock[nDev]);
                _CUS3A_AlgoDeinit(nDev, nCh, E_ALGO_TYPE_AE);
                CamOsMutexUnlock(&gCus3AMutexLock[nDev]);
            }

            if (tStatus.u32ChAwbEn & (1 << nCh))
            {
                if (!gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AWB] && !gCus3AProcRoutineExit[nDev])
                {
                    CamOsMutexLock(&gCus3AMutexLock[nDev]);
                    _CUS3A_AlgoInit(nDev, nCh, E_ALGO_TYPE_AWB);
                    CamOsMutexUnlock(&gCus3AMutexLock[nDev]);
                }
            }
            else if (gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AWB])
            {
                CamOsMutexLock(&gCus3AMutexLock[nDev]);
                _CUS3A_AlgoDeinit(nDev, nCh, E_ALGO_TYPE_AWB);
                CamOsMutexUnlock(&gCus3AMutexLock[nDev]);
            }

            if (tStatus.u32ChAfEn & (1 << nCh))
            {
                if (!gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AF] && !gCus3AProcRoutineExit[nDev])
                {
                    CamOsMutexLock(&gCus3AMutexLock[nDev]);
                    _CUS3A_AlgoInit(nDev, nCh, E_ALGO_TYPE_AF);
                    CamOsMutexUnlock(&gCus3AMutexLock[nDev]);
                }
            }
            else if (gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AF])
            {
                CamOsMutexLock(&gCus3AMutexLock[nDev]);
                _CUS3A_AlgoDeinit(nDev, nCh, E_ALGO_TYPE_AF);
                CamOsMutexUnlock(&gCus3AMutexLock[nDev]);
            }

            if ((tStatus.u32ChReopen & (1 << nCh)) && !gCus3AProcRoutineExit[nDev])
            {
                CamOsPrintf("CUS3A camera reopen CH%d\n", nCh);
                CamOsMutexLock(&gCus3AMutexLock[nDev]);
                _CUS3A_IspReopen(nDev, nCh);
                CamOsMutexUnlock(&gCus3AMutexLock[nDev]);
            }
        }

        for (nCh = 0; nCh < MAX_CUST_3A_CHINFO_NUM && !gCus3AProcRoutineExit[nDev]; nCh++)
        {
            if ((u32FrameStatus & ~tStatus.u32ChAlgoBypass[E_ALGO_TYPE_AE] & (1 << nCh)) && gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AE])
            {
                CamOsMutexLock(&gCus3AMutexLock[nDev]);
                Cus3A_ProcAE(nDev, nCh);
                CamOsMutexUnlock(&gCus3AMutexLock[nDev]);
            }

            if ((u32FrameStatus & ~tStatus.u32ChAlgoBypass[E_ALGO_TYPE_AWB] & (1 << nCh)) && gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AWB] && !gCus3AProcRoutineExit[nDev])
            {
                CamOsMutexLock(&gCus3AMutexLock[nDev]);
                Cus3A_ProcAWB(nDev, nCh);
                CamOsMutexUnlock(&gCus3AMutexLock[nDev]);
            }

            if ((u32FrameStatus & (1 << nCh)) && gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AF] && !gCus3AProcRoutineExit[nDev])
            {
                CamOsMutexLock(&gCus3AMutexLock[nDev]);
                Cus3A_ProcAF(nDev, nCh);
                CamOsMutexUnlock(&gCus3AMutexLock[nDev]);
            }
        }
    }

    close(isp_fe);
    CamOsPrintf("[Cus3A_ProcRoutine] exit.\n");

    return NULL;
}

int Cus3A_ProcAeCtrl(u32 nDev, u32 nCh, ISP_AE_CTRL_CMD cmd, void *param)
{
    int ret = 0;

    CamOsMutexLock(&gCus3AMutexLock[nDev]);
    _CUS3A_AlgoInitForApi(nDev, nCh, E_ALGO_TYPE_AE);
    if (gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AE] && gCus3AChInfo[nDev][nCh].tAdaptor[gCus3AChInfo[nDev][nCh].nAdapSel[E_ALGO_TYPE_AE]].AE.ctrl)
    {
        gCus3AChInfo[nDev][nCh].tAdaptor[gCus3AChInfo[nDev][nCh].nAdapSel[E_ALGO_TYPE_AE]].AE.ctrl(gCus3AChInfo[nDev][nCh].tAdaptor[gCus3AChInfo[nDev][nCh].nAdapSel[E_ALGO_TYPE_AE]].AE.pdata, cmd, param);
    }
    else
    {
        ret = -1;
    }
    CamOsMutexUnlock(&gCus3AMutexLock[nDev]);

    return ret;
}

int Cus3A_ProcAwbCtrl(u32 nDev, u32 nCh, ISP_AWB_CTRL_CMD cmd, void *param)
{
    int ret = 0;

    CamOsMutexLock(&gCus3AMutexLock[nDev]);
    _CUS3A_AlgoInitForApi(nDev, nCh, E_ALGO_TYPE_AWB);
    if (gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AWB] && gCus3AChInfo[nDev][nCh].tAdaptor[gCus3AChInfo[nDev][nCh].nAdapSel[E_ALGO_TYPE_AWB]].AWB.ctrl)
    {
        gCus3AChInfo[nDev][nCh].tAdaptor[gCus3AChInfo[nDev][nCh].nAdapSel[E_ALGO_TYPE_AWB]].AWB.ctrl(gCus3AChInfo[nDev][nCh].tAdaptor[gCus3AChInfo[nDev][nCh].nAdapSel[E_ALGO_TYPE_AWB]].AWB.pdata, cmd, param);
    }
    else
    {
        ret = -1;
    }
    CamOsMutexUnlock(&gCus3AMutexLock[nDev]);

    return ret;
}

int Cus3A_ProcAfCtrl(u32 nDev, u32 nCh, ISP_AWB_CTRL_CMD cmd, void *param)
{
    int ret = 0;

    CamOsMutexLock(&gCus3AMutexLock[nDev]);
    if (gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AF] && gCus3AChInfo[nDev][nCh].tAdaptor[gCus3AChInfo[nDev][nCh].nAdapSel[E_ALGO_TYPE_AF]].AF.ctrl)
    {
        gCus3AChInfo[nDev][nCh].tAdaptor[gCus3AChInfo[nDev][nCh].nAdapSel[E_ALGO_TYPE_AF]].AF.ctrl(gCus3AChInfo[nDev][nCh].tAdaptor[gCus3AChInfo[nDev][nCh].nAdapSel[E_ALGO_TYPE_AF]].AF.pdata, (ISP_AF_CTRL_CMD)cmd, param);
    }
    else
    {
        ret = -1;
    }
    CamOsMutexUnlock(&gCus3AMutexLock[nDev]);

    return ret;
}

static inline void _CUS3A_AlgoInit(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, CUS3A_ALGO_TYPE_e eType)
{
    if (!gCus3AChInfo[eDev][eCh].bAlgoInited[eType])
    {
        switch (eType)
        {
            case E_ALGO_TYPE_AE:
                if (_DoAeInit(eDev, eCh) < 0)
                    return;
                break;
            case E_ALGO_TYPE_AWB:
                if (gCus3AChInfo[eDev][eCh].tAdaptor[gCus3AChInfo[eDev][eCh].nAdapSel[E_ALGO_TYPE_AWB]].AWB.init)
                    gCus3AChInfo[eDev][eCh].tAdaptor[gCus3AChInfo[eDev][eCh].nAdapSel[E_ALGO_TYPE_AWB]].AWB.init(gCus3AChInfo[eDev][eCh].tAdaptor[gCus3AChInfo[eDev][eCh].nAdapSel[E_ALGO_TYPE_AWB]].AWB.pdata);
                break;
            case E_ALGO_TYPE_AF:
                if (_DoAfInit(eDev, eCh) < 0)
                    return;
                break;
            default:
                break;
        }
    }

    gCus3AChInfo[eDev][eCh].bAlgoInited[eType] = 1;
}

static void _CUS3A_AlgoInitForApi(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, CUS3A_ALGO_TYPE_e eType)
{
    ChInfo_t *pChInfo = &gCus3AChInfo[eDev][eCh];
    MI_ISP_IQ_PARAM_INIT_INFO_TYPE_t tInitInfo;

    if (pChInfo->bAlgoInited[eType] || pChInfo->nAdapSel[eType] != E_ALGO_ADAPTOR_NATIVE)
        return;

    if (eType == E_ALGO_TYPE_AE && !pChInfo->tAdaptor[E_ALGO_ADAPTOR_NATIVE].AE.init)
        return;

    if (eType == E_ALGO_TYPE_AWB && !pChInfo->tAdaptor[E_ALGO_ADAPTOR_NATIVE].AWB.init)
        return;

    memset(&tInitInfo, 0, sizeof(tInitInfo));
    if (MI_ISP_IQ_GetParaInitStatus(eDev, eCh, &tInitInfo) != MI_SUCCESS || !tInitInfo.stParaAPI.bFlag)
        return;

    _CUS3A_AlgoInit(eDev, eCh, eType);
}

static inline void _CUS3A_AlgoDeinit(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, CUS3A_ALGO_TYPE_e eType)
{
    if (gCus3AChInfo[eDev][eCh].bAlgoInited[eType])
    {
        switch (eType)
        {
            case E_ALGO_TYPE_AE:
                if (gCus3AChInfo[eDev][eCh].tAdaptor[gCus3AChInfo[eDev][eCh].nAdapSel[E_ALGO_TYPE_AE]].AE.release)
                    gCus3AChInfo[eDev][eCh].tAdaptor[gCus3AChInfo[eDev][eCh].nAdapSel[E_ALGO_TYPE_AE]].AE.release(gCus3AChInfo[eDev][eCh].tAdaptor[gCus3AChInfo[eDev][eCh].nAdapSel[E_ALGO_TYPE_AE]].AE.pdata);
                break;
            case E_ALGO_TYPE_AWB:
                if (gCus3AChInfo[eDev][eCh].tAdaptor[gCus3AChInfo[eDev][eCh].nAdapSel[E_ALGO_TYPE_AWB]].AWB.release)
                    gCus3AChInfo[eDev][eCh].tAdaptor[gCus3AChInfo[eDev][eCh].nAdapSel[E_ALGO_TYPE_AWB]].AWB.release(gCus3AChInfo[eDev][eCh].tAdaptor[gCus3AChInfo[eDev][eCh].nAdapSel[E_ALGO_TYPE_AWB]].AWB.pdata);
                break;
            case E_ALGO_TYPE_AF:
                if (gCus3AChInfo[eDev][eCh].tAdaptor[gCus3AChInfo[eDev][eCh].nAdapSel[E_ALGO_TYPE_AF]].AF.release)
                    gCus3AChInfo[eDev][eCh].tAdaptor[gCus3AChInfo[eDev][eCh].nAdapSel[E_ALGO_TYPE_AF]].AF.release(gCus3AChInfo[eDev][eCh].tAdaptor[gCus3AChInfo[eDev][eCh].nAdapSel[E_ALGO_TYPE_AF]].AF.pdata);
                break;
            default:
                return;
        }
    }

    gCus3AChInfo[eDev][eCh].bAlgoInited[eType] = 0;
}

static inline void _CUS3A_IspReopen(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh)
{
    if (gCus3AChInfo[eDev][eCh].bAlgoInited[E_ALGO_TYPE_AE])
    {
        if (gCus3AChInfo[eDev][eCh].tAdaptor[gCus3AChInfo[eDev][eCh].nAdapSel[E_ALGO_TYPE_AE]].AE.ctrl)
            gCus3AChInfo[eDev][eCh].tAdaptor[gCus3AChInfo[eDev][eCh].nAdapSel[E_ALGO_TYPE_AE]].AE.ctrl(gCus3AChInfo[eDev][eCh].tAdaptor[gCus3AChInfo[eDev][eCh].nAdapSel[E_ALGO_TYPE_AE]].AE.pdata, ID_API_COMMON_REOPEN, NULL);
    }

    if (gCus3AChInfo[eDev][eCh].bAlgoInited[E_ALGO_TYPE_AWB])
    {
        if (gCus3AChInfo[eDev][eCh].tAdaptor[gCus3AChInfo[eDev][eCh].nAdapSel[E_ALGO_TYPE_AWB]].AWB.ctrl)
            gCus3AChInfo[eDev][eCh].tAdaptor[gCus3AChInfo[eDev][eCh].nAdapSel[E_ALGO_TYPE_AWB]].AWB.ctrl(gCus3AChInfo[eDev][eCh].tAdaptor[gCus3AChInfo[eDev][eCh].nAdapSel[E_ALGO_TYPE_AWB]].AWB.pdata, ID_API_COMMON_REOPEN, NULL);
    }

    if (gCus3AChInfo[eDev][eCh].bAlgoInited[E_ALGO_TYPE_AF])
    {
        if (gCus3AChInfo[eDev][eCh].tAdaptor[gCus3AChInfo[eDev][eCh].nAdapSel[E_ALGO_TYPE_AF]].AF.ctrl)
            gCus3AChInfo[eDev][eCh].tAdaptor[gCus3AChInfo[eDev][eCh].nAdapSel[E_ALGO_TYPE_AF]].AF.ctrl(gCus3AChInfo[eDev][eCh].tAdaptor[gCus3AChInfo[eDev][eCh].nAdapSel[E_ALGO_TYPE_AF]].AF.pdata, ID_API_COMMON_REOPEN, NULL);
    }
}

void *pAllocDmaBuffer(const char *pName, u32 nReqSize, u32 *pPhysAddr, u32 *pMiuAddr, u8 bCache)
{
    int s32Ret;
    u64 u64PhyAddr = 0;
    void *pVirtAddr = NULL;

    s32Ret = MI_SYS_MMA_Alloc(0, NULL, nReqSize, &u64PhyAddr);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsPrintf("MI_SYS_MMA_Alloc failed\n");
        return NULL;
    }

    *pMiuAddr = u64PhyAddr;
    *pPhysAddr = u64PhyAddr;

    s32Ret = MI_SYS_Mmap(u64PhyAddr, nReqSize, &pVirtAddr, bCache);
    if (s32Ret != MI_SUCCESS)
    {
        MI_SYS_MMA_Free(0, u64PhyAddr);
        CamOsPrintf("MI_SYS_Mmap failed\n");
        return NULL;
    }

    CamOsPrintf("%s, size:%d, cached:%d\n", __FUNCTION__, nReqSize, bCache);
    CamOsPrintf("[MI_SYS] MIU addr = 0x%X\n", *pMiuAddr);
    CamOsPrintf("[MI_SYS] Phys addr = 0x%X\n", *pPhysAddr);
    CamOsPrintf("[MI_SYS] Vir addr=0x%X\n", pVirtAddr);

    return pVirtAddr;
}

int FreeDmaBuffer(const char *pName, u32 u32MiuAddr, void *pVirtAddr, u32 u32FreeSize)
{
    MI_SYS_Munmap(pVirtAddr, u32FreeSize);
    MI_SYS_MMA_Free(0, u32MiuAddr);
    CamOsPrintf("%s, size:%d\n", __FUNCTION__, u32FreeSize);
    CamOsPrintf("[MI_SYS] MIU addr = 0x%X\n", u32MiuAddr);
    CamOsPrintf("[MI_SYS] Vir addr=0x%X\n", pVirtAddr);

    return 0;
}

int CUS3A_CreateChannel(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh)
{
    int nRet;

    nRet = CUS3A_EnableUserspaceAE(eDev, eCh, 1);
    if (nRet != 0)
    {
        CamOsPrintf("Failed to active native AE.\n");
        return -1;
    }

    nRet = CUS3A_EnableUserspaceAWB(eDev, eCh, 1);
    if (nRet != 0)
    {
        CamOsPrintf("Failed to active native AWB.\n");
        return -1;
    }

    nRet = CUS3A_EnableUserspaceAF(eDev, eCh, 1);
    if (nRet != 0)
    {
        CamOsPrintf("Failed to active native AF.\n");
        return -1;
    }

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
    {
        strcpy(pVerStr, CUS3A_VER_STR);
    }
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
