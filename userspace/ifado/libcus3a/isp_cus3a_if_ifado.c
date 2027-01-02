#include <fcntl.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "isp_cus3a_if_private.h"
#include "mi_isp_ae_datatype.h"
#include "isp/mi_isp_api_id.h"

#define CUS3A_DBG_CTRL_PAUSE 3
#define CUS3A_MAX_SYNC_CH 8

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
    u8 bAlgoMask;
} ChInfo_t;

typedef struct
{
    u32 u32ChStatus;
    u32 u32ChAeEn;
    u32 u32ChAwbEn;
    u32 u32ChAfEn;
    u32 u32ChReopen;
    u32 u32ChResume;
    u64 u64DbgCmd;
    u32 u32Ch3AMask[E_ALGO_TYPE_MAX];
} IspPollStatus_t;

typedef struct
{
    u16 uCh;
    u16 uCtrl;
    u32 uParam;
} Cus3aDbgParam_t;

typedef struct
{
    CUS3A_ISP_DEV_e eDev;
    u32 u32Reserved;
    CUS3A_ISP_CH_e eCh;
    CUS3A_ALGO_TYPE_e eType;
    u8 bEn;
} ISP_ALGO_ACK_t;

typedef struct
{
    MI_ISP_AE_HW_STATISTICS_t *pAe0Avg;
    MI_ISP_HISTO_HW_STATISTICS_t *pAeHisto0;
    MI_ISP_HISTO_HW_STATISTICS_t *pAeHisto1;
    MI_ISP_HISTO_HW_STATISTICS_t *pAeHisto0Short;
    MI_ISP_HISTO_HW_STATISTICS_t *pAeHisto1Short;
    MI_ISP_RGBIR_HISTO_HW_STATISTICS_t *pAeRgbirHisto;
    MI_ISP_AWB_HW_STATISTICS_t *pAwbAvg;
    MI_ISP_AWB_HW_STATISTICS_t *pAwbAvgShort;
    CusAFStats_t *pAfStats;
} CUS3A_AllStats_t;

#define ALGO_ADAPTOR(dev, ch, type) gCus3AChInfo[dev][ch].tAdaptor[gCus3AChInfo[dev][ch].nAdapSel[type]]

ChInfo_t gCus3AChInfo[MAX_CUST_3A_DEV_NUM][MAX_CUST_3A_CHINFO_NUM];
static CUS3A_AllStats_t gstCus3aStatsBuf[MAX_CUST_3A_DEV_NUM];
#ifndef CHIP_IFORD
static
#endif
CamOsThread g_Cus3AThread[MAX_CUST_3A_DEV_NUM];

static u32 gCus3AProcRoutineExit[MAX_CUST_3A_DEV_NUM] = {1};

CamOsMutex_t gCus3AMutexLock[MAX_CUST_3A_DEV_NUM];
CamOsMutex_t gCusAeLock[MAX_CUST_3A_DEV_NUM];
CamOsMutex_t gCusAwbLock[MAX_CUST_3A_DEV_NUM];
CamOsMutex_t gCusAfLock[MAX_CUST_3A_DEV_NUM];
#ifndef CHIP_IFORD
static u8 gbNoRgbirHisto[MAX_CUST_3A_DEV_NUM][MAX_CUST_3A_CHINFO_NUM];
#endif
static int g_RefCount[MAX_CUST_3A_DEV_NUM];

static void _CUS3A_FreeStatsBuf(CUS3A_ISP_DEV_e eDev)
{
    void **ppBuf = (void **)&gstCus3aStatsBuf[eDev];
    u32 i;

    for (i = 0; i < sizeof(CUS3A_AllStats_t) / sizeof(void *); i++)
    {
        if (ppBuf[i])
            CamOsMemRelease(ppBuf[i]);
        ppBuf[i] = NULL;
    }
}

static int _CUS3A_AllocStatsBuf(CUS3A_ISP_DEV_e eDev)
{
    CUS3A_AllStats_t *pBuf = &gstCus3aStatsBuf[eDev];

    memset(pBuf, 0, sizeof(CUS3A_AllStats_t));
    pBuf->pAe0Avg = CamOsMemAlloc(sizeof(MI_ISP_AE_HW_STATISTICS_t) * CUS3A_MAX_SYNC_CH);
    pBuf->pAeHisto0 = CamOsMemAlloc(sizeof(MI_ISP_HISTO_HW_STATISTICS_t) * CUS3A_MAX_SYNC_CH);
    pBuf->pAeHisto1 = CamOsMemAlloc(sizeof(MI_ISP_HISTO_HW_STATISTICS_t) * CUS3A_MAX_SYNC_CH);
    pBuf->pAeHisto0Short = CamOsMemAlloc(sizeof(MI_ISP_HISTO_HW_STATISTICS_t) * CUS3A_MAX_SYNC_CH);
    pBuf->pAeHisto1Short = CamOsMemAlloc(sizeof(MI_ISP_HISTO_HW_STATISTICS_t) * CUS3A_MAX_SYNC_CH);
    pBuf->pAeRgbirHisto = CamOsMemAlloc(sizeof(MI_ISP_RGBIR_HISTO_HW_STATISTICS_t) * CUS3A_MAX_SYNC_CH);
    pBuf->pAwbAvg = CamOsMemAlloc(sizeof(MI_ISP_AWB_HW_STATISTICS_t) * CUS3A_MAX_SYNC_CH);
    pBuf->pAwbAvgShort = CamOsMemAlloc(sizeof(MI_ISP_AWB_HW_STATISTICS_t) * CUS3A_MAX_SYNC_CH);
    pBuf->pAfStats = CamOsMemAlloc(sizeof(CusAFStats_t));

    if (!pBuf->pAe0Avg || !pBuf->pAeHisto0 || !pBuf->pAeHisto1 || !pBuf->pAeHisto0Short || !pBuf->pAeHisto1Short
        || !pBuf->pAeRgbirHisto || !pBuf->pAwbAvg || !pBuf->pAwbAvgShort || !pBuf->pAfStats)
    {
        _CUS3A_FreeStatsBuf(eDev);
        return -1;
    }

    return 0;
}

static int _DoAeInit(u32 nDev, u32 nCh, u8 bForceEn)
{
    ChInfo_t *pChInfo = &gCus3AChInfo[nDev][nCh];
    ISP_AE_INTERFACE *pAe = &ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AE).AE;
    ISP_AE_INIT_PARAM tParam;
    CusAEInitParam_t tAeInitParam;

    if (pChInfo->bAlgoInited[E_ALGO_TYPE_AE] || pAe->init == NULL)
        return 0;

#ifndef CHIP_IFORD
    gbNoRgbirHisto[nDev][nCh] = 0;
#endif
    memset(&tAeInitParam, 0, sizeof(CusAEInitParam_t));
    if (MI_ISP_CUS3A_GetAeInitStatus(nDev, nCh, &tAeInitParam) != MI_SUCCESS && !(bForceEn & 1))
        return -1;

    memset(&tParam, 0, sizeof(ISP_AE_INIT_PARAM));
    tParam.Size = sizeof(ISP_AE_INIT_PARAM);
    memcpy(tParam.sensor_id, tAeInitParam.sensor_id, sizeof(tParam.sensor_id));
    tParam.FNx10 = tAeInitParam.FNx10;
    tParam.fps = tAeInitParam.fps;
    tParam.shutter = tAeInitParam.shutter;
    tParam.shutter_step = tAeInitParam.shutter_step;
    tParam.shutter_min = tAeInitParam.shutter_min;
    tParam.shutter_max = tAeInitParam.shutter_max;
    tParam.sensor_gain = tAeInitParam.sensor_gain;
    tParam.sensor_gain_min = tAeInitParam.sensor_gain_min;
    tParam.sensor_gain_max = tAeInitParam.sensor_gain_max;
    tParam.isp_gain = tAeInitParam.isp_gain;
    tParam.isp_gain_max = tAeInitParam.isp_gain_max;
    tParam.shutterHDRShort_step = tAeInitParam.shutterHDRShort_step;
    tParam.shutterHDRShort_min = tAeInitParam.shutterHDRShort_min;
    tParam.shutterHDRShort_max = tAeInitParam.shutterHDRShort_max;
    tParam.sensor_gainHDRShort_min = tAeInitParam.sensor_gainHDRShort_min;
    tParam.sensor_gainHDRShort_max = tAeInitParam.sensor_gainHDRShort_max;
    tParam.AvgBlkX = tAeInitParam.AvgBlkX;
    tParam.AvgBlkY = tAeInitParam.AvgBlkY;

    if (pAe->init(pAe->pdata, &tParam) < 0)
    {
        CamOsPrintf("[%s][Dev%d][Ch%d] FAIL!\n\n", __FUNCTION__, nDev, nCh);
        return -1;
    }

    return 0;
}

static int _DoAwbInit(u32 nDev, u32 nCh)
{
    ISP_AWB_INTERFACE *pAwb = &ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AWB).AWB;

    if (pAwb->init && pAwb->init(pAwb->pdata, NULL) < 0)
    {
        CamOsPrintf("[%s][Dev%d][Ch%d] Awb init FAIL!\n\n", __FUNCTION__, nDev, nCh);
        return -1;
    }

    return 0;
}

static int _DoAfInit(u32 nDev, u32 nCh)
{
    ISP_AF_INTERFACE *pAf = &ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AF).AF;
    CusAFInfo_t tCusAfInfo;
    ISP_AF_INIT_PARAM tAfInitParam;

    if (pAf->init == NULL)
        return 0;

    memset(&tCusAfInfo, 0, sizeof(CusAFInfo_t));
    memset(&tAfInitParam, 0, sizeof(ISP_AF_INIT_PARAM));

    if (MI_ISP_CUS3A_GetAfStatus(nDev, nCh, &tCusAfInfo) != MI_SUCCESS)
        return -1;

    tAfInitParam.Size = sizeof(ISP_AF_INIT_PARAM);
    tAfInitParam.CurPos = tCusAfInfo.CurPos;
    tAfInitParam.MaxPos = tCusAfInfo.MaxPos;
    tAfInitParam.MinPos = tCusAfInfo.MinPos;
    tAfInitParam.MinStep = 1;
    tAfInitParam.MaxStep = tCusAfInfo.MaxPos - tCusAfInfo.MinPos;
    pAf->init(pAf->pdata, &tAfInitParam);

    return 0;
}

static CamOsMutex_t *_CUS3A_AlgoLock(CUS3A_ISP_DEV_e eDev, CUS3A_ALGO_TYPE_e eType)
{
    if (eType == E_ALGO_TYPE_AE)
        return &gCusAeLock[eDev];
    if (eType == E_ALGO_TYPE_AWB)
        return &gCusAwbLock[eDev];

    return &gCusAfLock[eDev];
}

static void _CUS3A_AlgoInit(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, CUS3A_ALGO_TYPE_e eType, u8 bForceEn)
{
    int ret = -1;

    if (gCus3AChInfo[eDev][eCh].bAlgoInited[eType])
        return;

    if (eType == E_ALGO_TYPE_AE)
        ret = _DoAeInit(eDev, eCh, bForceEn);
    else if (eType == E_ALGO_TYPE_AWB)
        ret = _DoAwbInit(eDev, eCh);
    else if (eType == E_ALGO_TYPE_AF)
        ret = _DoAfInit(eDev, eCh);

    if (ret == 0)
        gCus3AChInfo[eDev][eCh].bAlgoInited[eType] = 1;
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

int CUS3A_EnableUserspaceAE(u32 nDev, u32 nCh, u8 bEn)
{
    int nRet;
    ISP_AE_INTERFACE tAeIf;

    if (nDev >= MAX_CUST_3A_DEV_NUM || nCh >= MAX_CUST_3A_CHINFO_NUM)
        return -1;

    gCus3AChInfo[nDev][nCh].bChEn[E_ALGO_TYPE_AE] = bEn;
    if (!bEn)
        return CUS3A_RegInterfaceEX(nDev, nCh, E_ALGO_ADAPTOR_NATIVE, E_ALGO_TYPE_AE, NULL);

    Sigma3AGetAeInterface(nDev, nCh, &tAeIf);
    nRet = CUS3A_RegInterfaceEX(nDev, nCh, E_ALGO_ADAPTOR_NATIVE, E_ALGO_TYPE_AE, &tAeIf);
    CamOsMutexLock(&gCusAeLock[nDev]);
    _CUS3A_AlgoInit(nDev, nCh, E_ALGO_TYPE_AE, 0);
    CamOsMutexUnlock(&gCusAeLock[nDev]);

    return nRet;
}

int CUS3A_EnableUserspaceAWB(u32 nDev, u32 nCh, u8 bEn)
{
    int nRet;
    ISP_AWB_INTERFACE tAwbIf;

    if (nDev >= MAX_CUST_3A_DEV_NUM || nCh >= MAX_CUST_3A_CHINFO_NUM)
        return -1;

    gCus3AChInfo[nDev][nCh].bChEn[E_ALGO_TYPE_AWB] = bEn;
    if (!bEn)
        return CUS3A_RegInterfaceEX(nDev, nCh, E_ALGO_ADAPTOR_NATIVE, E_ALGO_TYPE_AWB, NULL);

    Sigma3AGetAwbInterface(nDev, nCh, &tAwbIf);
    nRet = CUS3A_RegInterfaceEX(nDev, nCh, E_ALGO_ADAPTOR_NATIVE, E_ALGO_TYPE_AWB, &tAwbIf);
    CamOsMutexLock(&gCusAwbLock[nDev]);
    _CUS3A_AlgoInit(nDev, nCh, E_ALGO_TYPE_AWB, 0);
    CamOsMutexUnlock(&gCusAwbLock[nDev]);

    return nRet;
}

int CUS3A_EnableUserspaceAF(u32 nDev, u32 nCh, u8 bEn)
{
    int nRet;
    ISP_AF_INTERFACE tAfIf;

    if (nDev >= MAX_CUST_3A_DEV_NUM || nCh >= MAX_CUST_3A_CHINFO_NUM)
        return -1;

    gCus3AChInfo[nDev][nCh].bChEn[E_ALGO_TYPE_AF] = bEn;
    if (!bEn)
        return CUS3A_RegInterfaceEX(nDev, nCh, E_ALGO_ADAPTOR_NATIVE, E_ALGO_TYPE_AF, NULL);

    Sigma3AGetAfInterface(nDev, nCh, &tAfIf);
    nRet = CUS3A_RegInterfaceEX(nDev, nCh, E_ALGO_ADAPTOR_NATIVE, E_ALGO_TYPE_AF, &tAfIf);
    CamOsMutexLock(&gCusAfLock[nDev]);
    _CUS3A_AlgoInit(nDev, nCh, E_ALGO_TYPE_AF, 0);
    CamOsMutexUnlock(&gCusAfLock[nDev]);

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

    if (pAE)
    {
        CamOsMutexLock(&gCusAeLock[eDev]);
        _CUS3A_AlgoInit(eDev, eCh, E_ALGO_TYPE_AE, 0);
        CamOsMutexUnlock(&gCusAeLock[eDev]);
    }
    if (pAWB)
    {
        CamOsMutexLock(&gCusAwbLock[eDev]);
        _CUS3A_AlgoInit(eDev, eCh, E_ALGO_TYPE_AWB, 0);
        CamOsMutexUnlock(&gCusAwbLock[eDev]);
    }
    if (pAF)
    {
        CamOsMutexLock(&gCusAfLock[eDev]);
        _CUS3A_AlgoInit(eDev, eCh, E_ALGO_TYPE_AF, 0);
        CamOsMutexUnlock(&gCusAfLock[eDev]);
    }

    iret_val = MI_ISP_CUS3A_Enable(eDev, eCh, &bEn) ? CUS_3A_ERROR : CUS_3A_SUCCESS;

    return iret_val;
}

int CUS3A_RegInterfaceEX(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh, CUS3A_ALGO_ADAPTOR_e eAdaptor,
                         CUS3A_ALGO_TYPE_e eType, void *pAlgo)
{
    CamOsMutex_t *pLock;

    if ((u32)eDev >= MAX_CUST_3A_DEV_NUM || (u32)eCh >= MAX_CUST_3A_CHINFO_NUM)
        return -1;

    pLock = _CUS3A_AlgoLock(eDev, eType);

    CamOsMutexLock(&gCus3AMutexLock[eDev]);
    CamOsMutexLock(pLock);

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

    CamOsMutexUnlock(pLock);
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
        CamOsMutexLock(_CUS3A_AlgoLock(eDev, eType));
        _CUS3A_AlgoDeinit(eDev, nCh, eType);
        pChInfo->nAdapSel[eType] = eAdaptor;
        CamOsMutexUnlock(_CUS3A_AlgoLock(eDev, eType));
    }
    CamOsMutexUnlock(&gCus3AMutexLock[eDev]);

    return 0;
}

int CUS3A_GetAlgoAdaptor(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e nCh, CUS3A_ALGO_TYPE_e eType)
{
    return gCus3AChInfo[eDev][nCh].nAdapSel[eType];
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

static u32 _CUS3A_SyncChNum(MI_U32 bSync, MI_U32 nPostProcessing, MI_U8 nGroupSyncChNum, u32 *pStatsNum)
{
    u32 nNum = nGroupSyncChNum > CUS3A_MAX_SYNC_CH ? CUS3A_MAX_SYNC_CH : nGroupSyncChNum;

    *pStatsNum = 1;
    if (!bSync || nPostProcessing > 1)
        return 1;

    if (nPostProcessing == 1)
        *pStatsNum = nNum;

    return nNum;
}

static int Cus3A_ProcAE(unsigned int nDev, int nCh)
{
    ISP_AE_INTERFACE *pAe = &ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AE).AE;
    CUS3A_AllStats_t *pStats = &gstCus3aStatsBuf[nDev];
    CusAEInfo_t tCusAeInfo;
    CusAEResult_t tCusAeResult;
    ISP_AE_INFO tAeInfo;
    ISP_AE_RESULT tAeResult;
    MI_S32 sret;
    u32 nGetStatsCount;
    u32 nSetAeCount;
    u32 nDevId;
    u32 nChId;
    u32 i;

    if (pAe->run == NULL)
        return 0;

    memset(&tCusAeInfo, 0, sizeof(CusAEInfo_t));
    sret = MI_ISP_CUS3A_GetAeStatus(nDev, nCh, &tCusAeInfo);
    if (sret != MI_SUCCESS)
        return sret;

    nSetAeCount = _CUS3A_SyncChNum(tCusAeInfo.nChSync3AType & 1, tCusAeInfo.nAeStatsPostProcessing,
                                   tCusAeInfo.nGroupSyncChNum, &nGetStatsCount);

    for (i = 0; i < nGetStatsCount; i++)
    {
        nDevId = nGetStatsCount == 1 ? nDev : tCusAeInfo.stSync3AChMap[i].nDevId;
        nChId = nGetStatsCount == 1 ? nCh : tCusAeInfo.stSync3AChMap[i].nCh;

        sret = MI_ISP_AE_GetAeHwAvgStats(nDevId, nChId, &pStats->pAe0Avg[i]);
        if (sret != MI_SUCCESS)
            return sret;

        sret = MI_ISP_AE_GetHisto0HwStats(nDevId, nChId, &pStats->pAeHisto0[i]);
        if (sret != MI_SUCCESS)
            return sret;

        if (MI_ISP_AE_GetHisto1HwStats(nDevId, nChId, &pStats->pAeHisto1[i]) != MI_SUCCESS)
            memset(&pStats->pAeHisto1[i], 0, sizeof(MI_ISP_HISTO_HW_STATISTICS_t));

#ifndef CHIP_IFORD
        if (!gbNoRgbirHisto[nDev][nCh]
            && MI_ISP_AE_GetRgbIrHistoHwStats(nDevId, nChId, &pStats->pAeRgbirHisto[i]) != MI_SUCCESS)
            gbNoRgbirHisto[nDev][nCh] = 1;
        if (gbNoRgbirHisto[nDev][nCh])
            memset(&pStats->pAeRgbirHisto[i], 0, sizeof(MI_ISP_RGBIR_HISTO_HW_STATISTICS_t));
#endif

        if (tCusAeInfo.HDRCtlMode)
        {
            if (MI_ISP_AE_GetHisto0HwStatsShort(nDevId, nChId, &pStats->pAeHisto0Short[i]) != MI_SUCCESS)
                memset(&pStats->pAeHisto0Short[i], 0, sizeof(MI_ISP_HISTO_HW_STATISTICS_t));
            if (MI_ISP_AE_GetHisto1HwStatsShort(nDevId, nChId, &pStats->pAeHisto1Short[i]) != MI_SUCCESS)
                memset(&pStats->pAeHisto1Short[i], 0, sizeof(MI_ISP_HISTO_HW_STATISTICS_t));
        }
    }

    memset(&tAeInfo, 0, sizeof(ISP_AE_INFO));
    tAeInfo.Size = sizeof(ISP_AE_INFO);
    tAeInfo.hist1 = (ISP_HISTX *)pStats->pAeHisto0;
    tAeInfo.hist2 = (ISP_HISTX *)pStats->pAeHisto1;
    tAeInfo.hist1_short = (ISP_HISTX *)pStats->pAeHisto0Short;
    tAeInfo.hist2_short = (ISP_HISTX *)pStats->pAeHisto1Short;
    tAeInfo.histIR = (ISP_IR_HISTX *)pStats->pAeRgbirHisto;
    tAeInfo.AvgBlkX = tCusAeInfo.AvgBlkX;
    tAeInfo.AvgBlkY = tCusAeInfo.AvgBlkY;
    tAeInfo.avgs = (ISP_AE_SAMPLE *)pStats->pAe0Avg->nAvg;
    tAeInfo.FNx10 = tCusAeInfo.FNx10;
    tAeInfo.Shutter = tCusAeInfo.Shutter;
    tAeInfo.SensorGain = tCusAeInfo.SensorGain;
    tAeInfo.IspGain = tCusAeInfo.IspGain;
    tAeInfo.ShutterHDRShort = tCusAeInfo.ShutterHDRShort;
    tAeInfo.SensorGainHDRShort = tCusAeInfo.SensorGainHDRShort;
    tAeInfo.IspGainHDRShort = tCusAeInfo.IspGainHDRShort;
    tAeInfo.PreWeightY = tCusAeInfo.PreWeightY;
    tAeInfo.PreAvgY = tCusAeInfo.PreAvgY;
    tAeInfo.HDRCtlMode = tCusAeInfo.HDRCtlMode;
    tAeInfo.CurFPS = tCusAeInfo.CurFPS;
    tAeInfo.nTotalStatsNum = nGetStatsCount;
    tAeInfo.nNextStatsOffset = sizeof(MI_ISP_AE_HW_STATISTICS_t);
    tAeInfo.u32SensorDelayValidStatsFrame = tCusAeInfo.u32SensorDelayValidStatsFrame;

    memset(&tAeResult, 0, sizeof(ISP_AE_RESULT));
    tAeResult.Size = sizeof(ISP_AE_RESULT);
    tAeResult.FNx10 = tCusAeInfo.FNx10;
    tAeResult.Shutter = tCusAeInfo.Shutter;
    tAeResult.SensorGain = tCusAeInfo.SensorGain;
    tAeResult.IspGain = tCusAeInfo.IspGain;
    tAeResult.ShutterHdrShort = tCusAeInfo.ShutterHDRShort;
    tAeResult.SensorGainHdrShort = tCusAeInfo.SensorGainHDRShort;
    tAeResult.IspGainHdrShort = tCusAeInfo.IspGainHDRShort;
    tAeResult.AvgY = tCusAeInfo.PreAvgY;

    pAe->run(pAe->pdata, &tAeInfo, &tAeResult);

    memset(&tCusAeResult, 0, sizeof(CusAEResult_t));
    tCusAeResult.Size = sizeof(CusAEResult_t);
    tCusAeResult.Change = tAeResult.Change;
    tCusAeResult.Shutter = tAeResult.Shutter;
    tCusAeResult.SensorGain = tAeResult.SensorGain;
    tCusAeResult.IspGain = tAeResult.IspGain;
    tCusAeResult.ShutterHdrShort = tAeResult.ShutterHdrShort;
    tCusAeResult.SensorGainHdrShort = tAeResult.SensorGainHdrShort;
    tCusAeResult.IspGainHdrShort = tAeResult.IspGainHdrShort;
    tCusAeResult.i4BVx16384 = tAeResult.i4BVx16384;
    tCusAeResult.AvgY = tAeResult.AvgY;
    tCusAeResult.HdrRatio = tAeResult.HdrRatio;
    tCusAeResult.FNx10 = tAeResult.FNx10;
    tCusAeResult.DebandFPS = tAeResult.DebandFPS;
    tCusAeResult.WeightY = tAeResult.WeightY;
    tCusAeResult.GMBlendRatio = tAeResult.GMBlendRatio;

    for (i = 0; i < nSetAeCount; i++)
    {
        nDevId = nSetAeCount == 1 ? nDev : tCusAeInfo.stSync3AChMap[i].nDevId;
        nChId = nSetAeCount == 1 ? nCh : tCusAeInfo.stSync3AChMap[i].nCh;

        sret = MI_ISP_CUS3A_SetAeParam(nDevId, nChId, &tCusAeResult);
        if (sret != MI_SUCCESS)
            return sret;
    }

    return 0;
}

static int Cus3A_ProcAWB(unsigned int nDev, int nCh)
{
    ISP_AWB_INTERFACE *pAwb = &ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AWB).AWB;
    CUS3A_AllStats_t *pStats = &gstCus3aStatsBuf[nDev];
    CusAWBInfo_t tCusAwbInfo;
    CusAWBResult_t tCusAwbResult;
    ISP_AWB_INFO tAwbInfo;
    ISP_AWB_RESULT tAwbResult;
    MI_S32 sret;
    MI_U32 bSync;
    u32 nGetStatsCount;
    u32 nSetAwbCount;
    u32 nDevId;
    u32 nChId;
    u32 i;

    if (pAwb->run == NULL)
        return 0;

    memset(&tCusAwbInfo, 0, sizeof(CusAWBInfo_t));
    sret = MI_ISP_CUS3A_GetAwbStatus(nDev, nCh, &tCusAwbInfo);
    if (sret != MI_SUCCESS)
        return sret;

    bSync = tCusAwbInfo.nChSync3AType & 2;
    nSetAwbCount = _CUS3A_SyncChNum(bSync, tCusAwbInfo.nAwbStatsPostProcessing, tCusAwbInfo.nGroupSyncChNum,
                                    &nGetStatsCount);

    for (i = 0; i < nGetStatsCount; i++)
    {
        nDevId = nGetStatsCount == 1 ? nDev : tCusAwbInfo.stSync3AChMap[i].nDevId;
        nChId = nGetStatsCount == 1 ? nCh : tCusAwbInfo.stSync3AChMap[i].nCh;

        sret = MI_ISP_AWB_GetAwbHwAvgStats(nDevId, nChId, &pStats->pAwbAvg[i]);
        if (sret != MI_SUCCESS)
            return sret;

        if (tCusAwbInfo.HDRMode)
        {
            sret = MI_ISP_AWB_GetAwbHwAvgStatsShort(nDevId, nChId, &pStats->pAwbAvgShort[i]);
            if (sret != MI_SUCCESS)
                return sret;
        }
    }

    tAwbInfo.Size = sizeof(ISP_AWB_INFO);
    tAwbInfo.AvgBlkX = tCusAwbInfo.AvgBlkX;
    tAwbInfo.AvgBlkY = tCusAwbInfo.AvgBlkY;
    tAwbInfo.CurRGain = tCusAwbInfo.CurRGain;
    tAwbInfo.CurGGain = tCusAwbInfo.CurGGain;
    tAwbInfo.CurBGain = tCusAwbInfo.CurBGain;
    tAwbInfo.avgs = (ISP_AWB_SAMPLE *)pStats->pAwbAvg->nAvg;
    tAwbInfo.HDRMode = tCusAwbInfo.HDRMode;
    tAwbInfo.pAwbStatisShort = (ISP_AWB_SAMPLE *)pStats->pAwbAvgShort->nAvg;
    tAwbInfo.i4BVx16384 = tCusAwbInfo.i4BVx16384;
    tAwbInfo.WeightY = tCusAwbInfo.WeightY;
    tAwbInfo.nTotalStatsNum = nGetStatsCount;
    tAwbInfo.nNextStatsOffset = sizeof(MI_ISP_AWB_HW_STATISTICS_t);

    memset(&tAwbResult, 0, sizeof(ISP_AWB_RESULT));
    tAwbResult.Size = sizeof(ISP_AWB_RESULT);
    tAwbResult.R_gain = tCusAwbInfo.CurRGain;
    tAwbResult.G_gain = tCusAwbInfo.CurGGain;
    tAwbResult.B_gain = tCusAwbInfo.CurBGain;

    pAwb->run(pAwb->pdata, &tAwbInfo, &tAwbResult);

    memset(&tCusAwbResult, 0, sizeof(CusAWBResult_t));
#ifdef CHIP_IFORD
    tCusAwbResult.Size = sizeof(CusAEResult_t);
#else
    tCusAwbResult.Size = sizeof(CusAWBResult_t);
#endif
    tCusAwbResult.Change = tAwbResult.Change;
    tCusAwbResult.R_gain = tAwbResult.R_gain;
    tCusAwbResult.G_gain = tAwbResult.G_gain;
    tCusAwbResult.B_gain = tAwbResult.B_gain;
    tCusAwbResult.ColorTmp = tAwbResult.ColorTmp;

    for (i = 0; i < nSetAwbCount; i++)
    {
        nDevId = bSync ? tCusAwbInfo.stSync3AChMap[i].nDevId : nDev;
        nChId = bSync ? tCusAwbInfo.stSync3AChMap[i].nCh : nCh;

        sret = MI_ISP_CUS3A_SetAwbParam(nDevId, nChId, &tCusAwbResult);
        if (sret != MI_SUCCESS)
            return sret;
    }

    return 0;
}

static int Cus3A_ProcAF(int nDev, int nCh)
{
    ISP_AF_INTERFACE *pAf = &ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AF).AF;
    ISP_AF_RESULT tResult;
    ISP_AF_INFO tAfInfo;
    CusAFInfo_t tCusAfInfo;
    CusAfResult_t tCusAfResult;
    MI_S32 sret;

    if (pAf->run == NULL)
        return 0;

    memset(&tCusAfInfo, 0, sizeof(CusAFInfo_t));
    tCusAfInfo.Size = sizeof(CusAFInfo_t);
    MI_ISP_CUS3A_GetAfStatus(nDev, nCh, &tCusAfInfo);

    tAfInfo.Size = sizeof(ISP_AF_INFO);
    tAfInfo.pStats = (ISP_AF_INFO_STATS *)gstCus3aStatsBuf[nDev].pAfStats;
    tAfInfo.CurPos = tCusAfInfo.CurPos;
    tAfInfo.MinPos = tCusAfInfo.MinPos;
    tAfInfo.MaxPos = tCusAfInfo.MaxPos;

    sret = MI_ISP_CUS3A_GetAFStats(nDev, nCh, gstCus3aStatsBuf[nDev].pAfStats);
    if (sret != MI_SUCCESS)
        return sret;

    memset(&tResult, 0, sizeof(ISP_AF_RESULT));
    pAf->run(pAf->pdata, &tAfInfo, &tResult);

    tCusAfResult.Size = sizeof(CusAfResult_t);
    tCusAfResult.Change = tResult.Change;
    tCusAfResult.NextPos = tResult.NextPos;

    return MI_ISP_CUS3A_SetAfParam(nDev, nCh, &tCusAfResult);
}

int Cus3A_ProcAeCtrl(u32 nDev, u32 nCh, ISP_AE_CTRL_CMD cmd, void *param)
{
    ISP_AE_INTERFACE *pAe = &ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AE).AE;
    int ret = -1;

    CamOsMutexLock(&gCusAeLock[nDev]);
    if (gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AE] && pAe->ctrl)
    {
        pAe->ctrl(pAe->pdata, cmd, param);
        ret = 0;
    }
    CamOsMutexUnlock(&gCusAeLock[nDev]);

    return ret;
}

int Cus3A_ProcAwbCtrl(u32 nDev, u32 nCh, ISP_AWB_CTRL_CMD cmd, void *param)
{
    ISP_AWB_INTERFACE *pAwb = &ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AWB).AWB;
    int ret = -1;

    CamOsMutexLock(&gCusAwbLock[nDev]);
    if (gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AWB] && pAwb->ctrl)
    {
        pAwb->ctrl(pAwb->pdata, cmd, param);
        ret = 0;
    }
    CamOsMutexUnlock(&gCusAwbLock[nDev]);

    return ret;
}

int Cus3A_ProcAfCtrl(u32 nDev, u32 nCh, ISP_AWB_CTRL_CMD cmd, void *param)
{
    ISP_AF_INTERFACE *pAf = &ALGO_ADAPTOR(nDev, nCh, E_ALGO_TYPE_AF).AF;
    int ret = -1;

    CamOsMutexLock(&gCusAfLock[nDev]);
    if (gCus3AChInfo[nDev][nCh].bAlgoInited[E_ALGO_TYPE_AF] && pAf->ctrl)
    {
        pAf->ctrl(pAf->pdata, (ISP_AF_CTRL_CMD)cmd, param);
        ret = 0;
    }
    CamOsMutexUnlock(&gCusAfLock[nDev]);

    return ret;
}

static void _CUS3A_IspReopen(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eCh)
{
    ChInfo_t *pChInfo = &gCus3AChInfo[eDev][eCh];
    ISP_AE_INTERFACE *pAe = &ALGO_ADAPTOR(eDev, eCh, E_ALGO_TYPE_AE).AE;
    ISP_AWB_INTERFACE *pAwb = &ALGO_ADAPTOR(eDev, eCh, E_ALGO_TYPE_AWB).AWB;
    ISP_AF_INTERFACE *pAf = &ALGO_ADAPTOR(eDev, eCh, E_ALGO_TYPE_AF).AF;
    CusAEInitParam_t tAeInitParam;
    MI_S32 sret;

    memset(&tAeInitParam, 0, sizeof(CusAEInitParam_t));
    sret = MI_ISP_CUS3A_GetAeInitStatus(eDev, eCh, &tAeInitParam);
#ifdef CHIP_IFORD
    if (sret != MI_SUCCESS)
        return;
#endif

    if (pChInfo->bAlgoInited[E_ALGO_TYPE_AE] && pAe->ctrl)
        pAe->ctrl(pAe->pdata, ID_API_COMMON_REOPEN, sret == MI_SUCCESS ? &tAeInitParam : NULL);
    if (pChInfo->bAlgoInited[E_ALGO_TYPE_AWB] && pAwb->ctrl)
        pAwb->ctrl(pAwb->pdata, ID_API_COMMON_REOPEN, NULL);
    if (pChInfo->bAlgoInited[E_ALGO_TYPE_AF] && pAf->ctrl)
        pAf->ctrl(pAf->pdata, ID_API_COMMON_REOPEN, NULL);
}

static void _CUS3A_HoldExposure(u32 nDev, u32 nCh)
{
    CusAEInfo_t tCusAeInfo;
    MI_ISP_AE_ModeType_e eMode = E_SS_AE_MODE_M;
    MI_ISP_AE_ExpoValueType_t tExpo;

    memset(&tCusAeInfo, 0, sizeof(CusAEInfo_t));
    MI_ISP_CUS3A_GetAeStatus(nDev, nCh, &tCusAeInfo);
    tExpo.u32FNx10 = tCusAeInfo.FNx10;
    tExpo.u32SensorGain = tCusAeInfo.SensorGain;
    tExpo.u32ISPGain = tCusAeInfo.IspGain;
    tExpo.u32US = tCusAeInfo.Shutter;
    CUS3A_IspApiSet(nCh, ID_API_ISP_AE_EXPO_MODE, sizeof(eMode), &eMode);
    CUS3A_IspApiSet(nCh, ID_API_ISP_AE_MANUAL_EXPO, sizeof(tExpo), &tExpo);
}

static void _CUS3A_AckAlgo(int fd, CUS3A_ISP_CH_e eCh, CUS3A_ALGO_TYPE_e eType, u8 bEn)
{
    ISP_ALGO_ACK_t tAck;

    memset(&tAck, 0, sizeof(ISP_ALGO_ACK_t));
    tAck.eCh = eCh;
    tAck.eType = eType;
    tAck.bEn = bEn;
    if (write(fd, &tAck, sizeof(ISP_ALGO_ACK_t)) < 0)
    {
#ifndef CHIP_IFORD /* the first ones are refused there, before a stream runs */
        CamOsPrintf("[%s][Ch%d] algorithm %d: write failed\n", __FUNCTION__, eCh, eType);
#endif
    }
}

static void _CUS3A_FollowEnable(int fd, u32 nDev, u32 nCh, CUS3A_ALGO_TYPE_e eType, u32 bEn)
{
    ChInfo_t *pChInfo = &gCus3AChInfo[nDev][nCh];
    CamOsMutex_t *pLock = _CUS3A_AlgoLock(nDev, eType);

    if (!pChInfo->bChEn[eType])
        return;

    if (bEn && !pChInfo->bAlgoInited[eType] && !gCus3AProcRoutineExit[nDev])
    {
        CamOsMutexLock(pLock);
        _CUS3A_AlgoInit(nDev, nCh, eType, 0);
        CamOsMutexUnlock(pLock);
        _CUS3A_AckAlgo(fd, nCh, eType, 1);
    }
    else if (!bEn && pChInfo->bAlgoInited[eType])
    {
        CamOsMutexLock(pLock);
        _CUS3A_AlgoDeinit(nDev, nCh, eType);
        CamOsMutexUnlock(pLock);
        _CUS3A_AckAlgo(fd, nCh, eType, 0);
    }
}

void *Cus3A_ProcRoutine(void *data)
{
    u32 nDev = (u32)data;
    u32 u32ChResume = 0;
    int isp_fe = 0;
    u32 nCh;

    if (nDev >= MAX_CUST_3A_DEV_NUM)
        return NULL;

    isp_fe = open("/dev/isp_fe", O_RDWR);

    while (!gCus3AProcRoutineExit[nDev])
    {
        IspPollStatus_t tStatus;
        Cus3aDbgParam_t *pParam = (Cus3aDbgParam_t *)&tStatus.u64DbgCmd;

        if (poll_isp(isp_fe, 1000, &tStatus) <= 0)
            continue;

        if (tStatus.u64DbgCmd && pParam->uCtrl == CUS3A_DBG_CTRL_PAUSE)
            CUS3A_SetAlgoPause(nDev, pParam->uCh, pParam->uParam);

        CamOsMutexLock(&gCus3AMutexLock[nDev]);

        for (nCh = 0; nCh < MAX_CUST_3A_CHINFO_NUM && !gCus3AProcRoutineExit[nDev]; nCh++)
        {
            if (gCus3AChInfo[nDev][nCh].eRunMode != E_CUS3A_MODE_NORMAL)
                continue;

            _CUS3A_FollowEnable(isp_fe, nDev, nCh, E_ALGO_TYPE_AE, (tStatus.u32ChAeEn >> nCh) & 1);
            _CUS3A_FollowEnable(isp_fe, nDev, nCh, E_ALGO_TYPE_AWB, (tStatus.u32ChAwbEn >> nCh) & 1);
            _CUS3A_FollowEnable(isp_fe, nDev, nCh, E_ALGO_TYPE_AF, (tStatus.u32ChAfEn >> nCh) & 1);

            if (((tStatus.u32ChReopen >> nCh) & 1) && !gCus3AProcRoutineExit[nDev])
                _CUS3A_IspReopen(nDev, nCh);

            if (((tStatus.u32ChResume >> nCh) & 1) && !gCus3AProcRoutineExit[nDev])
            {
                _CUS3A_HoldExposure(nDev, nCh);
                u32ChResume |= 1 << nCh;
            }
        }

        for (nCh = 0; nCh < MAX_CUST_3A_CHINFO_NUM && !gCus3AProcRoutineExit[nDev]; nCh++)
        {
            ChInfo_t *pChInfo = &gCus3AChInfo[nDev][nCh];
            u8 bPause;

            if (pChInfo->eRunMode != E_CUS3A_MODE_NORMAL)
                continue;

            pChInfo->bAlgoMask = (((tStatus.u32Ch3AMask[E_ALGO_TYPE_AE] >> nCh) & 1) << E_ALGO_TYPE_AE)
                                 | (((tStatus.u32Ch3AMask[E_ALGO_TYPE_AWB] >> nCh) & 1) << E_ALGO_TYPE_AWB)
                                 | (((tStatus.u32Ch3AMask[E_ALGO_TYPE_AF] >> nCh) & 1) << E_ALGO_TYPE_AF);
            bPause = pChInfo->bAlgoPause | pChInfo->bAlgoMask;

            if (!((tStatus.u32ChStatus >> nCh) & 1))
                continue;

            if (pChInfo->bAlgoInited[E_ALGO_TYPE_AE] && !(bPause & (1 << E_ALGO_TYPE_AE)))
            {
                CamOsMutexLock(&gCusAeLock[nDev]);
                Cus3A_ProcAE(nDev, nCh);
                CamOsMutexUnlock(&gCusAeLock[nDev]);

                if ((u32ChResume >> nCh) & 1)
                {
                    MI_ISP_AE_ModeType_e eMode = E_SS_AE_MODE_A;

                    CUS3A_IspApiSet(nCh, ID_API_ISP_AE_EXPO_MODE, sizeof(eMode), &eMode);
                    u32ChResume &= ~(1 << nCh);
                }
            }

            if (pChInfo->bAlgoInited[E_ALGO_TYPE_AWB] && !(bPause & (1 << E_ALGO_TYPE_AWB))
                && !gCus3AProcRoutineExit[nDev])
            {
                CamOsMutexLock(&gCusAwbLock[nDev]);
                Cus3A_ProcAWB(nDev, nCh);
                CamOsMutexUnlock(&gCusAwbLock[nDev]);
            }

            if (pChInfo->bAlgoInited[E_ALGO_TYPE_AF] && !(bPause & (1 << E_ALGO_TYPE_AF))
                && !gCus3AProcRoutineExit[nDev])
            {
                CamOsMutexLock(&gCusAfLock[nDev]);
                Cus3A_ProcAF(nDev, nCh);
                CamOsMutexUnlock(&gCusAfLock[nDev]);
            }
        }

        CamOsMutexUnlock(&gCus3AMutexLock[nDev]);
    }

    close(isp_fe);

    return NULL;
}

int CUS3A_Init(CUS3A_ISP_DEV_e eDev)
{
    CamOsThreadAttrb_t tAttr;

    if (eDev >= MAX_CUST_3A_DEV_NUM)
        return -1;

    if (g_RefCount[eDev]++ > 0)
        return 0;

    memset(&gCus3AChInfo[eDev], 0, sizeof(gCus3AChInfo[eDev]));
    gCus3AProcRoutineExit[eDev] = 0;

#ifdef CHIP_IFORD
    if (CamOsMutexInit(&gCus3AMutexLock[eDev]) == CAM_OS_OK && CamOsMutexInit(&gCusAeLock[eDev]) == CAM_OS_OK
        && CamOsMutexInit(&gCusAwbLock[eDev]) == CAM_OS_OK && CamOsMutexInit(&gCusAfLock[eDev]) == CAM_OS_OK
        && _CUS3A_AllocStatsBuf(eDev) == 0)
#else
    CamOsMutexInit(&gCus3AMutexLock[eDev]);
    CamOsMutexInit(&gCusAeLock[eDev]);
    CamOsMutexInit(&gCusAwbLock[eDev]);
    CamOsMutexInit(&gCusAfLock[eDev]);

    if (_CUS3A_AllocStatsBuf(eDev) == 0)
#endif
    {
        memset(&tAttr, 0, sizeof(CamOsThreadAttrb_t));
        tAttr.nPriority = 95;
        tAttr.szName = "CUS3A";
        if (CamOsThreadCreate(&g_Cus3AThread[eDev], &tAttr, Cus3A_ProcRoutine, (void *)eDev) == CAM_OS_OK)
            return 0;
        _CUS3A_FreeStatsBuf(eDev);
    }

    gCus3AProcRoutineExit[eDev] = 1;
    CamOsMutexDestroy(&gCus3AMutexLock[eDev]);
    CamOsMutexDestroy(&gCusAeLock[eDev]);
    CamOsMutexDestroy(&gCusAwbLock[eDev]);
    CamOsMutexDestroy(&gCusAfLock[eDev]);
    g_RefCount[eDev]--;

    return -1;
}

void CUS3A_Release(CUS3A_ISP_DEV_e eDev)
{
    if (eDev >= MAX_CUST_3A_DEV_NUM || g_RefCount[eDev] <= 0)
        return;

    if (--g_RefCount[eDev] > 0)
        return;

    gCus3AProcRoutineExit[eDev] = 1;
    CamOsThreadJoin(g_Cus3AThread[eDev]);
    memset(&gCus3AChInfo[eDev], 0, sizeof(gCus3AChInfo[eDev]));
    CamOsMutexDestroy(&gCus3AMutexLock[eDev]);
    CamOsMutexDestroy(&gCusAeLock[eDev]);
    CamOsMutexDestroy(&gCusAwbLock[eDev]);
    CamOsMutexDestroy(&gCusAfLock[eDev]);
    _CUS3A_FreeStatsBuf(eDev);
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

unsigned int CUS3A_SetAlgoPause(CUS3A_ISP_DEV_e eDev, CUS3A_ISP_CH_e eIspCh, u8 uFlag)
{
    gCus3AChInfo[eDev][eIspCh].bAlgoPause = uFlag;

    return 0;
}
