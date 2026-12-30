#include "cam_os_wrapper.h"
#include "../../pub/drv_sensor_if.h"
#include "../../../../vif/drv/inc/drv_vif.h"
#include "../../../../csi/drv/pub/drv_csi.h"
#include "../../../../../sensordriver/sensor_i2c_api.h"
#include "../../../../../sensordriver/drv_ms_cus_sensor.h"
#include "../../inc/sensorif_log.h"
#include "../../../../../sensordriver/drv_sensor_earlyinit.h"
#include "../../inc/drv_sensorif_work_pool.h"
#include "../../../../isp/isrcb/drv/pub/drv_isrcb.h"
#include "../../inc/drv_sensor_i2c.h"
#include "../../inc/sensorif_earlyinit.h"
#include "../../../hal/infinity6b0/inc/hal_sensor_if.h"
#include "../../inc/sensor_drv_math.h"
#include "../../../../csi/hal/infinity6b0/pub/hal_csi.h"

int DrvVif_SNRPad2DevID(unsigned char u8SNRPadID, unsigned char *u8DevID, unsigned char *u8PlaneID);
unsigned int DrvVif_GetDev2SNRPadID(unsigned char, unsigned char *, unsigned char *);

CamOsTimer_t tTimer;
static int DrvSensorConvertMCLK(CUS_MCLK_FREQ eMclk, unsigned int *nMclk);
static int DrvSensorSetMCLK(unsigned int idx, unsigned char bONOFF, CUS_MCLK_FREQ eMclk);
static int DrvSensorQueryMCLK(unsigned int idx, CUS_MCLK_FREQ eMclk);
static inline void _TimerCallback(long unsigned int nDataAddr);
static int DrvSensorSetSkipFrame(unsigned int idx, unsigned int fps, unsigned int cnt);
static int DrvSensorQueryLaneNum(unsigned int idx, unsigned char *lane_num);
static inline int DrvSensorReset(unsigned int nSNRPadID, unsigned int ePOL);
static inline int DrvSensorPdwn(unsigned int nSNRPadID, unsigned int ePOL);
static inline int DrvSensorConvertCsiClk(CUS_CSI_CLK eClk, unsigned int *nClk);
static inline int DrvSensorSetCsiClk(unsigned int idx, CUS_CSI_CLK eClk);
static inline int DrvSensorSetHDRMode(unsigned int idx, CUS_HDR_MODE hdr_mode, unsigned char bon_off);
void DrvSensorCtxInit(void);
inline int DrvSensorHandleVer(unsigned int version_major, unsigned int version_minor);
inline int DrvSensorIFVer(unsigned int version_major, unsigned int version_minor);
inline int DrvSensorI2CVer(unsigned int version_major, unsigned int version_minor);
int DrvRegisterSensorDriverEx(unsigned int nSNRPadID, SensorInitHandle pfnSensorInitHandle, void *pPrivateData);
int DrvRegisterSensorDriver(unsigned int nSNRPadID, SensorInitHandle pfnSensorInitHandle);
int DrvRegisterPlaneDriverEx(unsigned int nSNRPadID, unsigned int nPlaneID, SensorInitHandle pfnSensorInitHandle, void *pPrivateData);
int DrvRegisterPlaneDriver(unsigned int nSNRPadID, unsigned int nPlaneID, SensorInitHandle pfnSensorInitHandle);
inline int DrvSensorExist(unsigned int nSNRPadID);
int DrvSensorInit(unsigned int nSNRPadID);
inline int DrvSensorDeInit(unsigned int nSNRPadID);
int DrvSensorSetPlaneMode(unsigned int nSNRPadID, unsigned int nEnable);
int DrvSensorGetPlaneMode(unsigned int nSNRPadID, unsigned int *nPlaneMode);
int DrvSensorGetPlaneInfo(unsigned int nSNRPadID, unsigned int nPlaneID, SensorPlaneInfo_t *pInfo);
int DrvSensorGetPlaneInfoByChn(unsigned int nChn, SensorPlaneInfo_t *pInfo);
inline int DrvSensorRelease(unsigned int nSNRPadID);
unsigned int DrvSensorTryShutter(unsigned int nChn, unsigned int us);
int DrvSensorSetUs(unsigned int nChn, unsigned int us);
int DrvSensorGetUs(unsigned int nChn, unsigned int *us);
int DrvSensorSetGain(unsigned int nChn, unsigned int gain);
unsigned int DrvSensorTryGain(unsigned int nChn, unsigned int gain);
int DrvSensorGetGain(unsigned int nChn, unsigned int *gain);
int DrvSensorSetOrien(unsigned int nSNRPadID, SensorIfOrit_e eOrit);
int DrvSensorGetOrien(unsigned int nSNRPadID, SensorIfOrit_e *eOrit);
int DrvSensorSetFPS(unsigned int nSNRPadID, unsigned int fps);
int DrvSensorGetFPS(unsigned int nSNRPadID, unsigned int *fps);
int DrvSensorAeNotify(unsigned int nChn, SensorNotifyType_e eStage);
int DrvSensorGetAEMinMaxGain(unsigned int nChn, unsigned int *min, unsigned int *max);
int DrvSensorGetShutterInfo(unsigned int nChn, SensorShutterInfo_t *info);
int DrvSensorGetInfo(unsigned int nSNRPadID, SensorInfo_t *pInfo);
int DrvSensorSetRes(unsigned int nSNRPadID, unsigned int res_idx);
int DrvSensorQueryResCount(unsigned int nSNRPadID, unsigned int *count);
int DrvSensorGetRes(unsigned int nSNRPadID, unsigned int res_idx, SensorCamRes_t *res);
int DrvSensorGetCurRes(unsigned int nSNRPadID, unsigned int *cur_idx, SensorCamRes_t *res);
inline int DrvSensorGetID(unsigned int nSNRPadID, unsigned int *pSensorID);
int DrvSensorCustFunction(unsigned int nSNRPadID, unsigned int nCmdID, void *pParam);
int DrvSensorGetBT656SrcType(unsigned int nSNRPadID, unsigned int nPlaneID, SensorAnadecSrcType_e *psrc_type);
int DrvSensorTest(void);
static void _DrvSensorifFrameEndProc(void *pData);
static void _FrameEndISR(void *pData);
int DrvSensorifInitCommon(void);
int DrvSensorifDeinitCommon(void);
int DrvSensorI2cRead(unsigned int eSNRPADId, SensorI2cParam *pParam);
int DrvSensorI2cWrite(unsigned int eSNRPADId, const SensorI2cParam *pParam);
inline int DrvSensorEarlyInitSync(unsigned int nSNRPadID);
int DrvSensorShowInfo(char *sBuf, unsigned int nStrLen);
inline int DrvRegisterSensorI2CSlaveID(unsigned int nSNRPadID, unsigned int Slaveid);
inline int DrvRegisterPlaneI2CSlaveID(unsigned int nSNRPadID, unsigned int nPlaneID, unsigned int Slaveid);

struct DrvSensorCtx
{
    SensorInitHandle SensorInitCallback[4];
    ms_cus_sensor *pSensorHandle[4];
    unsigned char nPlaneMode;
    CamOsMutex_t mutex;
};

typedef struct DrvSensorCtx DrvSensorCtx_t;

struct DrvSensorInfo
{
    u32 u32SensorID;
    u8 u8DevID;
    u8 u8PlaneID;
    u8 u8Skipcnt;
};

typedef struct DrvSensorInfo DrvSensorInfo_t;

struct DrvSensorMonitorInfo
{
    u32 nSensorMap;
    u32 nMonFSCnt[3];
    u32 nMonFECnt[3];
    CamOsTimer_t tMonitorTimer;
};

typedef struct DrvSensorMonitorInfo DrvSensorMonitorInfo_t;

#define DRV_SENSOR_PAD_NUM      1
#define DRV_SENSOR_PLANE_NUM    2

DrvSensorCtx_t gDrvSensorCtx[1];

DrvSensorInfo_t gDrvSensorInfo;

s32 DrvVif_SetIOPad(u32 nSNRPadID, u32 eBusType, u32 nLaneNum);
u32 DrvVif_ChnID2DevID(u32 nChn);

SensorIfThreadWqPool_t gSensorIfWorkPool;

ms_cus_sensor g_SensorHandle[3][1];
i2c_handle_t g_I2cHandle[3][1];
ISensorIfAPI g_ISensorIfAPI[3][1];

static int DrvSensorConvertMCLK(CUS_MCLK_FREQ eMclk, unsigned int *nMclk)
{
    u32 uVar1;

    switch(eMclk)
    {
        case CUS_CMU_CLK_27MHZ:
        uVar1 = 27000;
        break;
        case CUS_CMU_CLK_21P6MHZ:
        uVar1 = 0x5460;
        break;
        case CUS_CMU_CLK_12MHZ:
        uVar1 = 12000;
        break;
        case CUS_CMU_CLK_5P4MHZ:
        uVar1 = 0x1518;
        break;
        case CUS_CMU_CLK_36MHZ:
        uVar1 = 36000;
        break;
        case CUS_CMU_CLK_54MHZ:
        uVar1 = 54000;
        break;
        case CUS_CMU_CLK_43P2MHZ:
        uVar1 = 0xa8c0;
        break;
        case CUS_CMU_CLK_61P7MHZ:
        uVar1 = 0xf104;
        break;
        case CUS_CMU_CLK_72MHZ:
        uVar1 = 72000;
        break;
        case CUS_CMU_CLK_48MHZ:
        uVar1 = 48000;
        break;
        case CUS_CMU_CLK_24MHZ:
        uVar1 = 24000;
        break;
        case CUS_CMU_CLK_37P125MHZ:
        case CUS_CMU_CLK_LPLL_DIV1:
        uVar1 = 0x9105;
        break;
        default:
        *nMclk = 0;
        uVar1 = SNRIFLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
        {
            CamOsPrintf("[%s] sensor set mclk error!\n",__FUNCTION__);
        }
        return -2;
    }
    *nMclk = uVar1;
    return 0;
}

static int DrvSensorSetMCLK(unsigned int idx, unsigned char bONOFF, CUS_MCLK_FREQ eMclk)
{
    int iVar1;
    u32 nMclk;
    CUS_MCLK_FREQ CStack_10;

    nMclk = 0;
    CStack_10 = eMclk;
    if ((bONOFF == 0) || (iVar1 = DrvSensorConvertMCLK(eMclk,&nMclk), iVar1 == 0))
    {
        iVar1 = DrvVif_SetMclk(idx,bONOFF,nMclk);
    }
    else
    {
        iVar1 = -1;
    }
    return iVar1;
}

static int DrvSensorQueryMCLK(unsigned int idx, CUS_MCLK_FREQ eMclk)
{
    int iVar1;
    u32 local_c;

    local_c = 0;
    iVar1 = DrvSensorConvertMCLK(eMclk,&local_c);
    if (iVar1 == 0)
    {
        iVar1 = DrvVif_QueryMCLK(idx,local_c);
    }
    else
    {
        iVar1 = -1;
    }
    return iVar1;
}

static inline void _TimerCallback(long unsigned int nDataAddr)
{
    u32 uVar1;

    uVar1 = (u32)gDrvSensorInfo.u8DevID;
    if (gDrvSensorInfo.u8PlaneID == 1)
    {
        for (; uVar1 <= gDrvSensorInfo.u8DevID + 1; uVar1 = uVar1 + 1)
        {
            DrvVif_InputMaskFrameSync(uVar1,0,VifInputMaskClientSensorIF);
        }
        DrvVif_TriggerMaskChange();
    }
    else
    {
        DrvVif_InputMask(uVar1,0,VifInputMaskClientSensorIF);
    }
    uVar1 = CamOsTimerDeleteSync(&tTimer);
    if ((uVar1 != 0) && (uVar1 = SNRIFLogGetEn(), (int)(uVar1 << 0x1e) < 0))
    {
        CamOsPrintf("Timer Delete fail!\n");
        return;
    }
}

static int DrvSensorSetSkipFrame(unsigned int idx, unsigned int fps, unsigned int cnt)
{
    u32 ch;
    u32 uVar1;
    u8 u8DevID;
    u8 u8PlaneID;
    u32 local_1c;

    uVar1 = fps;
    if (999 < fps)
    {
        uVar1 = fps / 1000;
    }
    local_1c = fps;
    uVar1 = ((u32)(1000) / (u32)(uVar1));
    gDrvSensorInfo.u8Skipcnt = (u8)cnt;
    gDrvSensorInfo.u32SensorID = idx;
    DrvVif_SNRPad2DevID((u8)idx,&u8DevID,&u8PlaneID);
    ch = (u32)u8DevID;
    gDrvSensorInfo.u8PlaneID = u8PlaneID;
    gDrvSensorInfo.u8DevID = u8DevID;
    if (u8PlaneID == 1)
    {
        for (; ch <= u8DevID + 1; ch = ch + 1)
        {
            DrvVif_InputMaskFrameSync(ch,1,VifInputMaskClientSensorIF);
        }
        DrvVif_TriggerMaskChange();
    }
    else
    {
        DrvVif_InputMask(ch,1,VifInputMaskClientSensorIF);
    }
    CamOsTimerInit(&tTimer);
    local_1c = gDrvSensorInfo.u8Skipcnt * uVar1;
    CamOsTimerAdd(&tTimer,local_1c,&local_1c,_TimerCallback);
    return 0;
}

static int DrvSensorQueryLaneNum(unsigned int idx, unsigned char *lane_num)
{
    int iVar1;

    iVar1 = Drv_CSIQueryLaneNum(idx,lane_num);
    return iVar1;
}

static inline int DrvSensorReset(unsigned int nSNRPadID, unsigned int ePOL)
{
    if (DrvSensorIsEarlyInitEnabled(nSNRPadID))
    {
        SNRIF_DMSG(SNRIF_LOG_DBG, "[%s] skip reset\n", __FUNCTION__);
        return -1;
    }

    return DrvVif_SensorReset(nSNRPadID, ePOL);
}

static inline int DrvSensorPdwn(unsigned int nSNRPadID, unsigned int ePOL)
{
    if (DrvSensorIsEarlyInitEnabled(nSNRPadID))
    {
        SNRIF_DMSG(SNRIF_LOG_DBG, "[%s] skip pdwn\n", __FUNCTION__);
        return -1;
    }

    return DrvVif_SensorPdwn(nSNRPadID, ePOL);
}

static inline int DrvSensorConvertCsiClk(CUS_CSI_CLK eClk, unsigned int *nClk)
{
    switch (eClk)
    {
    case CUS_CSI_CLK_DISABLE:
        *nClk = 0;
        break;
    case CUS_CSI_CLK_108M:
        *nClk = 108000;
        break;
    case CUS_CSI_CLK_86M:
        *nClk = 86000;
        break;
    case CUS_CSI_CLK_144M:
        *nClk = 144000;
        break;
    case CUS_CSI_CLK_172M:
        *nClk = 172000;
        break;
    case CUS_CSI_CLK_216M:
        *nClk = 216000;
        break;
    case CUS_CSI_CLK_288M:
        *nClk = 288000;
        break;
    case CUS_CSI_CLK_40M:
        *nClk = 40000;
        break;
    case CUS_CSI_CLK_24M:
        *nClk = 24000;
        break;
    case CUS_CSI_CLK_12M:
        *nClk = 12000;
        break;
    case CUS_CSI_CLK_123M:
        *nClk = 123000;
        break;
    default:
        return -1;
    }
    return 0;
}

static inline int DrvSensorSetCsiClk(unsigned int idx, CUS_CSI_CLK eClk)
{
    u32 nClk;

    if (DrvSensorConvertCsiClk(eClk, &nClk) == 0)
        return Drv_CSISetClk(idx, nClk);
    SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] CSI Clock not defined!\n", __FUNCTION__);
    return -1;
}

static inline int DrvSensorSetHDRMode(unsigned int idx, CUS_HDR_MODE hdr_mode, unsigned char bon_off)
{
    CSI_HDR_MODE_e eHDRMode;

    switch (hdr_mode)
    {
    case CUS_HDR_MODE_NONE:
        eHDRMode = CSI_HDR_MODE_NONE;
        break;
    case CUS_HDR_MODE_SONY_DOL:
        eHDRMode = CSI_HDR_MODE_SONY_290_326;
        break;
    case CUS_HDR_MODE_DCG:
        return 0;
    case CUS_HDR_MODE_EMBEDDED_RAW8:
        eHDRMode = CSI_HDR_MODE_EMBEDDED_RAW8;
        break;
    case CUS_HDR_MODE_EMBEDDED_RAW10:
        eHDRMode = CSI_HDR_MODE_EMBEDDED_RAW10;
        break;
    case CUS_HDR_MODE_EMBEDDED_RAW12:
        eHDRMode = CSI_HDR_MODE_EMBEDDED_RAW12;
        break;
    case CUS_HDR_MODE_EMBEDDED_RAW16:
        eHDRMode = CSI_HDR_MODE_EMBEDDED_RAW16;
        break;
    default:
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] HDR Mode not defined!\n", __FUNCTION__);
        return -2;
    }

    return Drv_CSISetHDRMode(idx, eHDRMode, bon_off);
}

void DrvSensorCtxInit(void)
{
    memset(gDrvSensorCtx, 0, sizeof(gDrvSensorCtx));
}

inline int DrvSensorHandleVer(unsigned int version_major, unsigned int version_minor)
{
    if (version_major == 2)
    {
        if (version_minor != 2)
        {
            SNRIF_DMSG(SNRIF_LOG_WRN, "check sensor_handle minor ver: 0x%x (ver: 0x%X) \n", version_minor, 2);
        }
        return 0;
    }
    else
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "\nGet sensor_handle major ver: 0x%x Error (ver: 0x%X) \n", version_major, 2);
        return -1;
    }
}

inline int DrvSensorIFVer(unsigned int version_major, unsigned int version_minor)
{
    s32 sVar1;
    u32 uVar2;

    if (version_major == 1)
    {
        if ((version_minor != 2) && (uVar2 = SNRIFLogGetEn(), (uVar2 & 0x2) != 0))
        {
            CamOsPrintf("check sensorif minor ver: 0x%x (ver: 0x%X) \n",version_minor,2);
        }
        sVar1 = 0;
    }
    else
    {
        uVar2 = SNRIFLogGetEn();
        if (uVar2 & 0x2)
        {
            CamOsPrintf("\nGet sensorif major ver: 0x%x Error (ver: 0x%X) \n",version_major,1);
        }
        sVar1 = -1;
    }
    return sVar1;
}

inline int DrvSensorI2CVer(unsigned int version_major, unsigned int version_minor)
{
    if (version_major == 1)
    {
        if (version_minor != 1)
        {
            SNRIF_DMSG(SNRIF_LOG_WRN, "sensor i2c driver minor ver: 0x%x (ver: 0x%X) \n", version_minor, 1);
        }
        return 0;
    }
    else
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "Get Sensor i2c driver major ver: 0x%x Error (ver: 0x%X) \n", version_major, 1);
        return -1;
    }
}

int DrvRegisterSensorDriverEx(unsigned int nSNRPadID, SensorInitHandle pfnSensorInitHandle, void *pPrivateData)
{
    ms_cus_sensor *pSensor;
    u32 nOffset = 0;

    if (nSNRPadID >= DRV_SENSOR_PAD_NUM)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }
    if (gDrvSensorCtx[nSNRPadID].pSensorHandle[nOffset])
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] There is sensor handle registered!\n", __FUNCTION__);
        return -1;
    }
    gDrvSensorCtx[nSNRPadID].SensorInitCallback[nOffset] = pfnSensorInitHandle;
    pSensor = &g_SensorHandle[nOffset][nSNRPadID];
    memset(pSensor, 0, sizeof(ms_cus_sensor));
    if (!pSensor)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] Allocate sensor memory fail!\n", __FUNCTION__);
        return -1;
    }
    CamOsMutexInit(&gDrvSensorCtx[nSNRPadID].mutex);
    memset(&g_I2cHandle[nOffset][nSNRPadID], 0, sizeof(i2c_handle_t));
    pSensor->i2c_bus = &g_I2cHandle[nOffset][nSNRPadID];
    if (!pSensor->i2c_bus)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] Allocate i2c bus memory fail!\n", __FUNCTION__);
        goto _REGISTER_SENSOR_DRV_ERR;
    }
    pSensor->sensor_if_api = &g_ISensorIfAPI[nOffset][nSNRPadID];
    if (!pSensor->sensor_if_api)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] Allocate sensorif api memory fail!\n", __FUNCTION__);
        goto _REGISTER_SENSOR_DRV_ERR;
    }
    pSensor->sensor_if_api->MCLK = DrvSensorSetMCLK;
    pSensor->sensor_if_api->PowerOff = DrvSensorPdwn;
    pSensor->sensor_if_api->Reset = DrvSensorReset;
    pSensor->sensor_if_api->SetIOPad = DrvVif_SetIOPad;
    pSensor->sensor_if_api->SetCSI_Clk = DrvSensorSetCsiClk;
    pSensor->sensor_if_api->SetCSI_Lane = Drv_CSISetLane;
    pSensor->sensor_if_api->SetCSI_LongPacketType = Drv_CSISetLongPacket;
    pSensor->sensor_if_api->SetCSI_clk_data_skip = Drv_CSISetClkDataSkip;
    pSensor->sensor_if_api->SetCSI_hdr_mode = DrvSensorSetHDRMode;
    pSensor->sensor_if_api->QueryLaneNum = DrvSensorQueryLaneNum;
    pSensor->sensor_if_api->QueryMCLK = DrvSensorQueryMCLK;
    pSensor->sensor_if_api->SetSkipFrame = DrvSensorSetSkipFrame;
    pSensor->private_data = pPrivateData;
    gDrvSensorCtx[nSNRPadID].SensorInitCallback[nOffset](pSensor);
    gDrvSensorCtx[nSNRPadID].pSensorHandle[nOffset] = pSensor;
    gDrvSensorCtx[nSNRPadID].nPlaneMode = 0;
    DrvSensorI2CAttach(nSNRPadID, pSensor->i2c_bus);
    return 0;

_REGISTER_SENSOR_DRV_ERR:
    if (pSensor->i2c_bus)
    {
        CamOsMemRelease(pSensor->i2c_bus);
        pSensor->i2c_bus = NULL;
    }
    CamOsMemRelease(pSensor);
    return -1;
}

int DrvRegisterSensorDriver(unsigned int nSNRPadID, SensorInitHandle pfnSensorInitHandle)
{
    int iVar1;

    iVar1 = DrvRegisterSensorDriverEx(nSNRPadID,pfnSensorInitHandle,NULL);
    return iVar1;
}

int DrvRegisterPlaneDriverEx(unsigned int nSNRPadID, unsigned int nPlaneID, SensorInitHandle pfnSensorInitHandle, void *pPrivateData)
{
    ms_cus_sensor *pSensor;
    u32 nOffset = nPlaneID + 1;

    if (nSNRPadID >= DRV_SENSOR_PAD_NUM || nPlaneID >= DRV_SENSOR_PLANE_NUM)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d or nPlaneID%d over range!\n", __FUNCTION__, nSNRPadID, nPlaneID);
        return -1;
    }
    if (gDrvSensorCtx[nSNRPadID].pSensorHandle[nOffset])
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] There is plane handle registered!\n", __FUNCTION__);
        return -1;
    }
    gDrvSensorCtx[nSNRPadID].SensorInitCallback[nOffset] = pfnSensorInitHandle;
    pSensor = &g_SensorHandle[nOffset][nSNRPadID];
    memset(pSensor, 0, sizeof(ms_cus_sensor));
    if (!pSensor)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] Allocate sensor memory fail!\n", __FUNCTION__);
        return -1;
    }
    CamOsMutexInit(&gDrvSensorCtx[nSNRPadID].mutex);
    memset(&g_I2cHandle[nOffset][nSNRPadID], 0, sizeof(i2c_handle_t));
    pSensor->i2c_bus = &g_I2cHandle[nOffset][nSNRPadID];
    if (!pSensor->i2c_bus)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] Allocate i2c bus memory fail!\n", __FUNCTION__);
        goto _REGISTER_PLANE_DRV_ERR;
    }
    pSensor->sensor_if_api = &g_ISensorIfAPI[nOffset][nSNRPadID];
    if (!pSensor->sensor_if_api)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] Allocate sensorif api memory fail!\n", __FUNCTION__);
        goto _REGISTER_PLANE_DRV_ERR;
    }
    pSensor->sensor_if_api->MCLK = DrvSensorSetMCLK;
    pSensor->sensor_if_api->PowerOff = DrvSensorPdwn;
    pSensor->sensor_if_api->Reset = DrvSensorReset;
    pSensor->sensor_if_api->SetIOPad = DrvVif_SetIOPad;
    pSensor->sensor_if_api->SetCSI_Clk = DrvSensorSetCsiClk;
    pSensor->sensor_if_api->SetCSI_Lane = Drv_CSISetLane;
    pSensor->sensor_if_api->SetCSI_LongPacketType = Drv_CSISetLongPacket;
    pSensor->sensor_if_api->SetCSI_clk_data_skip = Drv_CSISetClkDataSkip;
    pSensor->sensor_if_api->SetCSI_hdr_mode = DrvSensorSetHDRMode;
    pSensor->sensor_if_api->QueryLaneNum = DrvSensorQueryLaneNum;
    pSensor->sensor_if_api->QueryMCLK = DrvSensorQueryMCLK;
    pSensor->sensor_if_api->SetSkipFrame = DrvSensorSetSkipFrame;
    pSensor->private_data = pPrivateData;
    gDrvSensorCtx[nSNRPadID].SensorInitCallback[nOffset](pSensor);
    gDrvSensorCtx[nSNRPadID].pSensorHandle[nOffset] = pSensor;
    gDrvSensorCtx[nSNRPadID].nPlaneMode = 0;
    DrvSensorI2CAttach(nSNRPadID, pSensor->i2c_bus);
    return 0;

_REGISTER_PLANE_DRV_ERR:
    if (pSensor->i2c_bus)
    {
        CamOsMemRelease(pSensor->i2c_bus);
        pSensor->i2c_bus = NULL;
    }
    CamOsMemRelease(pSensor);
    return -1;
}

int DrvRegisterPlaneDriver(unsigned int nSNRPadID, unsigned int nPlaneID, SensorInitHandle pfnSensorInitHandle)
{
    return DrvRegisterPlaneDriverEx(nSNRPadID, nPlaneID, pfnSensorInitHandle, NULL);
}

inline int DrvSensorExist(unsigned int nSNRPadID)
{
    if (nSNRPadID >= DRV_SENSOR_PAD_NUM)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n",__FUNCTION__,nSNRPadID);
    }
    else
    {
        if (gDrvSensorCtx[nSNRPadID].pSensorHandle[0] != NULL)
            return 0;
        if (gDrvSensorCtx[nSNRPadID].pSensorHandle[1] != NULL)
            return 0;
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] Sensor exist fail!\n",__FUNCTION__);
    }
    return -1;
}

int DrvSensorInit(unsigned int nSNRPadID)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;
    u32 nTimtoutCnt = 0;

    if (nSNRPadID >= DRV_SENSOR_PAD_NUM)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }
    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    while (DrvSensorIsEarlyInitEnabled(nSNRPadID) == -1)
    {
        CamOsPrintf("Check EarlyInit \n");
        if (nTimtoutCnt++ > 20)
        {
            CamOsPrintf("EarlyInit time out , change to Non-EarlyInit mode");
            DrvSensorStopEarlyInit(nSNRPadID);
            DrvSensorClearEarlyInitStatus(nSNRPadID);
            break;
        }
        CamOsMsSleep(1);
    }
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < DRV_SENSOR_PLANE_NUM; nPlane++)
        {
            pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor)
            {
                CamOsMutexLock(&gDrvSensorCtx[nSNRPadID].mutex);
                if (pSensor->pCus_sensor_poweron)
                    pSensor->pCus_sensor_poweron(pSensor, 0);
                if (DrvSensorIsEarlyInitEnabled(nSNRPadID))
                {
                    DrvSensorClearEarlyInitStatus(nSNRPadID);
                }
                else
                {
                    if (pSensor->pCus_sensor_init)
                    {
                        if (pSensor->pCus_sensor_init(pSensor) < 0)
                        {
                            SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] Sensor initial fail!\n", __FUNCTION__);
                            return -1;
                        }
                    }
                }
                if (pSensor->pCus_sensor_post_init)
                    pSensor->pCus_sensor_post_init(pSensor, 0);
                CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
            }
        }
    }
    else
    {
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor)
        {
            CamOsMutexLock(&gDrvSensorCtx[nSNRPadID].mutex);
            if (pSensor->pCus_sensor_poweron)
                pSensor->pCus_sensor_poweron(pSensor, 0);
            if (DrvSensorIsEarlyInitEnabled(nSNRPadID))
            {
                DrvSensorClearEarlyInitStatus(nSNRPadID);
            }
            else
            {
                if (pSensor->pCus_sensor_init)
                {
                    if (pSensor->pCus_sensor_init(pSensor) < 0)
                    {
                        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] Sensor initial fail!\n", __FUNCTION__);
                        return -1;
                    }
                }
            }
            if (pSensor->pCus_sensor_post_init)
                pSensor->pCus_sensor_post_init(pSensor, 0);
            CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
        }
    }
    return 0;
}

inline int DrvSensorDeInit(unsigned int nSNRPadID)
{
    u32 uVar1;
    struct __ms_cus_sensor *p_Var2;
    ms_cus_sensor **ppmVar3;

    if (nSNRPadID != 0)
    {
        uVar1 = SNRIFLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
        {
            CamOsPrintf("[%s] nSNRPadID%d over range!\n",__FUNCTION__,nSNRPadID);
        }
        return -1;
    }
    if (gDrvSensorCtx[0].nPlaneMode == 0)
    {
        if ((gDrvSensorCtx[0].pSensorHandle[0] != NULL) && (gDrvSensorCtx[0].pSensorHandle[0]->pCus_sensor_poweroff != NULL))
        {
            (*gDrvSensorCtx[0].pSensorHandle[0]->pCus_sensor_poweroff) (gDrvSensorCtx[0].pSensorHandle[0],0);
        }
    }
    else
    {
        ppmVar3 = gDrvSensorCtx[0].pSensorHandle;
        do
        {
            ppmVar3 = ppmVar3 + 1;
            p_Var2 = *ppmVar3;
            if ((p_Var2 != NULL) && (p_Var2->pCus_sensor_poweroff != NULL))
            {
                (*p_Var2->pCus_sensor_poweroff)(p_Var2,0);
            }
        } while (ppmVar3 != gDrvSensorCtx[0].pSensorHandle + 2);
    }
    return 0;
}

int DrvSensorSetPlaneMode(unsigned int nSNRPadID, unsigned int nEnable)
{
    u32 uVar1;

    if (nSNRPadID != 0)
    {
        uVar1 = SNRIFLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
        {
            CamOsPrintf("[%s] nSNRPadID%d over range!\n",__FUNCTION__,nSNRPadID);
        }
        return -1;
    }
    gDrvSensorCtx[0].nPlaneMode = (u8)nEnable;
    return 0;
}

int DrvSensorGetPlaneMode(unsigned int nSNRPadID, unsigned int *nPlaneMode)
{
    u32 uVar1;

    if (nSNRPadID != 0)
    {
        uVar1 = SNRIFLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
        {
            CamOsPrintf("[%s] nSNRPadID%d over range!\n",__FUNCTION__,nSNRPadID);
        }
        return -1;
    }
    *nPlaneMode = (u32)gDrvSensorCtx[0].nPlaneMode;
    return 0;
}

int DrvSensorGetPlaneInfo(unsigned int nSNRPadID, unsigned int nPlaneID, SensorPlaneInfo_t *pInfo)
{
    ms_cus_sensor *pSensor;
    cus_camsensor_res *pSnrRes;
    u32 nOffset;
    u32 nPlaneMode;
    s32 ret = 0;

    if (nSNRPadID >= DRV_SENSOR_PAD_NUM)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    nOffset = nPlaneMode ? nPlaneID + 1 : 0;

    pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nOffset];
    if (!pSensor)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] No Sensor handle at plane %d\n", __FUNCTION__, nPlaneID);
        return -2;
    }

    strcpy(pInfo->aModelID, pSensor->model_id);
    pInfo->nSNRPadID = nSNRPadID;
    pSnrRes = &pSensor->video_res_supported.res[pSensor->video_res_supported.ulcur_res];
    pInfo->nWidth = pSnrRes->width;
    pInfo->nHeight = pSnrRes->height;
    pInfo->nMaxFps = pSnrRes->max_fps;
    pInfo->nMinFps = pSnrRes->min_fps;
    pInfo->nCropStartX = HalSensorPatchCropStartX(pSnrRes->crop_start_x);
    pInfo->nCropStartY = pSnrRes->crop_start_y;

    switch (pSensor->bayer_id)
    {
    case CUS_BAYER_RG:
        pInfo->eBayerID = SENSOR_BAYER_RG;
        break;
    case CUS_BAYER_GR:
        pInfo->eBayerID = SENSOR_BAYER_GR;
        break;
    case CUS_BAYER_BG:
        pInfo->eBayerID = SENSOR_BAYER_BG;
        break;
    case CUS_BAYER_GB:
        pInfo->eBayerID = SENSOR_BAYER_GB;
        break;
    default:
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] Not Support eBayerID %d\n", __FUNCTION__, pSensor->bayer_id);
        break;
    }

    switch (pSensor->RGBIR_id)
    {
    case CUS_RGBIR_NONE:
        pInfo->eRGBIRID = SENSOR_RGBIR_NONE;
        break;
    case CUS_RGBIR_R0:
        pInfo->eRGBIRID = SENSOR_RGBIR_R0;
        break;
    case CUS_RGBIR_G0:
        pInfo->eRGBIRID = SENSOR_RGBIR_G0;
        break;
    case CUS_RGBIR_B0:
        pInfo->eRGBIRID = SENSOR_RGBIR_B0;
        break;
    case CUS_RGBIR_G1:
        pInfo->eRGBIRID = SENSOR_RGBIR_G1;
        break;
    case CUS_RGBIR_G2:
        pInfo->eRGBIRID = SENSOR_RGBIR_G2;
        break;
    case CUS_RGBIR_I0:
        pInfo->eRGBIRID = SENSOR_RGBIR_I0;
        break;
    case CUS_RGBIR_G3:
        pInfo->eRGBIRID = SENSOR_RGBIR_G3;
        break;
    case CUS_RGBIR_I1:
        pInfo->eRGBIRID = SENSOR_RGBIR_I1;
        break;
    default:
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] Not Support RGBIR_id %d\n", __FUNCTION__, pSensor->RGBIR_id);
        break;
    }

    switch (pSensor->data_prec)
    {
    case CUS_DATAPRECISION_8:
        pInfo->eDataPrec = SENSOR_FMT_RGB_BAYER8;
        break;
    case CUS_DATAPRECISION_10:
        pInfo->eDataPrec = SENSOR_FMT_RGB_BAYER10;
        break;
    case CUS_DATAPRECISION_16:
        pInfo->eDataPrec = SENSOR_FMT_RGB_BAYER16;
        break;
    case CUS_DATAPRECISION_12:
        pInfo->eDataPrec = SENSOR_FMT_RGB_BAYER12;
        break;
    case CUS_DATAPRECISION_14:
        pInfo->eDataPrec = SENSOR_FMT_RGB_BAYER14;
        break;
    default:
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] Not Support data_prec %d\n", __FUNCTION__, pSensor->data_prec);
        break;
    }

    if (pSensor->sif_bus == CUS_SENIF_BUS_MIPI)
    {
        switch (pSensor->interface_attr.attr_mipi.mipi_hdr_mode)
        {
        case CUS_HDR_MODE_NONE:
            pInfo->eHDRMode = SENSOR_HDR_MODE_NONE;
            break;
        case CUS_HDR_MODE_SONY_DOL:
            pInfo->eHDRMode = SENSOR_HDR_MODE_SONY_DOL;
            break;
        case CUS_HDR_MODE_DCG:
            pInfo->eHDRMode = SENSOR_HDR_MODE_DCG;
            break;
        case CUS_HDR_MODE_EMBEDDED_RAW8:
            pInfo->eHDRMode = SENSOR_HDR_MODE_EMBEDDED_RAW8;
            break;
        case CUS_HDR_MODE_EMBEDDED_RAW10:
            pInfo->eHDRMode = SENSOR_HDR_MODE_EMBEDDED_RAW10;
            break;
        case CUS_HDR_MODE_EMBEDDED_RAW12:
            pInfo->eHDRMode = SENSOR_HDR_MODE_EMBEDDED_RAW12;
            break;
        case CUS_HDR_MODE_EMBEDDED_RAW16:
            pInfo->eHDRMode = SENSOR_HDR_MODE_EMBEDDED_RAW16;
            break;
        default:
            SNRIF_DMSG(SNRIF_LOG_WRN, "HDR mode not support\n");
            break;
        }
        switch (pSensor->interface_attr.attr_mipi.mipi_yuv_order)
        {
        case 0:
            pInfo->eYuvOder = SENSOR_YUV_ORDER_UYVY;
            break;
        case 1:
            pInfo->eYuvOder = SENSOR_YUV_ORDER_YUYV;
            break;
        default:
            pInfo->eYuvOder = SENSOR_YUV_ORDER_YUYV;
            SNRIF_DMSG(SNRIF_LOG_WRN, "mipi yuv order support default\n");
            break;
        }
        pInfo->u8RgbOrYuv = pSensor->interface_attr.attr_mipi.mipi_data_format;
        pInfo->nVCNum = pSensor->interface_attr.attr_mipi.mipi_hdr_virtual_channel_num;
    }
    else
    {
        pInfo->eHDRMode = SENSOR_HDR_MODE_NONE;
        pInfo->nVCNum = 0;
        pInfo->u8RgbOrYuv = 1;    }

    pInfo->nAEGainDelay = pSensor->ae_gain_delay;
    pInfo->nAEShutterDelay = pSensor->ae_shutter_delay;
    pInfo->nAEGainCtrlNum = pSensor->ae_gain_ctrl_num;
    pInfo->nAEShutterCtrlNum = pSensor->ae_shutter_ctrl_num;

    if (pSensor->pCus_sensor_GetAEUSecs)
    {
        pSensor->pCus_sensor_GetAEUSecs(pSensor, &pInfo->u32ShutterUs);
    }
    else
    {
        pInfo->u32ShutterUs = 0;
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] NOT support sensor handle of get shutter!!\n", __FUNCTION__);
        ret = -2;
    }

    if (pSensor->pCus_sensor_GetAEGain)
    {
        pSensor->pCus_sensor_GetAEGain(pSensor, &pInfo->u32SensorGainX1024);
    }
    else
    {
        pInfo->u32SensorGainX1024 = 1024;
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] NOT support sensor handle of get gain!!\n", __FUNCTION__);
        ret = -2;
    }

    pInfo->u32CompGain = 1024;

    return ret;
}

int DrvSensorGetPlaneInfoByChn(unsigned int nChn, SensorPlaneInfo_t *pInfo)
{
    u8 nPlaneID;
    u8 nSNRPadID;
    u8 nDevID = (nChn >> 2) & 0xff;

    DrvVif_GetDev2SNRPadID(nDevID, &nSNRPadID, &nPlaneID);
    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d\n", __FUNCTION__, nDevID, nSNRPadID);
    return DrvSensorGetPlaneInfo(nSNRPadID, nPlaneID, pInfo);
}

inline int DrvSensorRelease(unsigned int nSNRPadID)
{
    i2c_handle_t **ppiVar1;
    u32 uVar2;

    if (nSNRPadID != 0)
    {
        uVar2 = SNRIFLogGetEn();
        if ((int)(uVar2 << 0x1e) < 0)
        {
            CamOsPrintf("[%s] nSNRPadID%d over range!\n",__FUNCTION__,nSNRPadID);
        }
        return -1;
    }
    if (gDrvSensorCtx[0].pSensorHandle[0] != NULL)
    {
        CamOsMutexDestroy(&gDrvSensorCtx[0].mutex);
        ppiVar1 = &gDrvSensorCtx[0].pSensorHandle[0]->i2c_bus;
        gDrvSensorCtx[0].SensorInitCallback[0] = (SensorInitHandle)nSNRPadID;
        gDrvSensorCtx[0].pSensorHandle[0] = (ms_cus_sensor *)nSNRPadID;
        *ppiVar1 = NULL;
    }
    if (gDrvSensorCtx[0].pSensorHandle[1] != NULL)
    {
        gDrvSensorCtx[0].pSensorHandle[1]->i2c_bus = NULL;
        gDrvSensorCtx[0].pSensorHandle[1] = NULL;
        gDrvSensorCtx[0].SensorInitCallback[1] = (SensorInitHandle)0x0;
    }
    if (gDrvSensorCtx[0].pSensorHandle[2] != NULL)
    {
        gDrvSensorCtx[0].pSensorHandle[2]->i2c_bus = NULL;
        gDrvSensorCtx[0].pSensorHandle[2] = NULL;
        gDrvSensorCtx[0].SensorInitCallback[2] = (SensorInitHandle)0x0;
    }
    gDrvSensorCtx[0].nPlaneMode = 0;
    return 0;
}

unsigned int DrvSensorTryShutter(unsigned int nChn, unsigned int us)
{
    ms_cus_sensor *pSensor;
    u32 nActualShutter = us;
    u8 nPlane;
    u8 nSNRPadID;
    u8 nDevID = (nChn >> 2) & 0xff;
    u32 nPlaneMode;

    DrvVif_GetDev2SNRPadID(nDevID, &nSNRPadID, &nPlane);
    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d, nPlane %d\n", __FUNCTION__, nDevID, nSNRPadID, nPlane);
    if (nSNRPadID >= DRV_SENSOR_PAD_NUM)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }
    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
    else
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
    if (pSensor && pSensor->pCus_sensor_TryAEShutter)
    {
        CamOsMutexLock(&gDrvSensorCtx[nSNRPadID].mutex);
        nActualShutter = pSensor->pCus_sensor_TryAEShutter(pSensor, us);
        CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
    }
    return nActualShutter;
}

int DrvSensorSetUs(unsigned int nChn, unsigned int us)
{
    ms_cus_sensor *pSensor;
    u8 nPlane;
    u8 nSNRPadID;
    u8 nDevID = (nChn >> 2) & 0xff;
    u32 nPlaneMode;

    DrvVif_GetDev2SNRPadID(nDevID, &nSNRPadID, &nPlane);
    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d, nPlane %d\n", __FUNCTION__, nDevID, nSNRPadID, nPlane);
    if (nSNRPadID >= DRV_SENSOR_PAD_NUM)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }
    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
    else
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
    if (pSensor && pSensor->pCus_sensor_SetAEUSecs)
    {
        CamOsMutexLock(&gDrvSensorCtx[nSNRPadID].mutex);
        if (pSensor->pCus_sensor_SetAEUSecs(pSensor, us) != 0)
        {
            CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
            SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor set shutter error!\n", __FUNCTION__);
            return -1;
        }
        CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
    }
    return 0;
}

int DrvSensorGetUs(unsigned int nChn, unsigned int *us)
{
    ms_cus_sensor *pSensor;
    u32 nUs = 0;
    u8 nPlane;
    u8 nSNRPadID;
    u8 nDevID = (nChn >> 2) & 0xff;
    u32 nPlaneMode;

    DrvVif_GetDev2SNRPadID(nDevID, &nSNRPadID, &nPlane);
    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d, nPlane %d\n", __FUNCTION__, nDevID, nSNRPadID, nPlane);
    if (nSNRPadID >= DRV_SENSOR_PAD_NUM)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }
    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
    else
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
    if (pSensor && pSensor->pCus_sensor_GetAEUSecs)
    {
        CamOsMutexLock(&gDrvSensorCtx[nSNRPadID].mutex);
        if (pSensor->pCus_sensor_GetAEUSecs(pSensor, &nUs) != 0)
        {
            CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
            SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor get shutter error!\n", __FUNCTION__);
            return -1;
        }
        CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
    }
    *us = nUs;
    return 0;
}

int DrvSensorSetGain(unsigned int nChn, unsigned int gain)
{
    ms_cus_sensor *pSensor;
    u8 nPlane;
    u8 nSNRPadID;
    u8 nDevID = (nChn >> 2) & 0xff;
    u32 nPlaneMode;

    DrvVif_GetDev2SNRPadID(nDevID, &nSNRPadID, &nPlane);
    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d, nPlane %d\n", __FUNCTION__, nDevID, nSNRPadID, nPlane);
    if (nSNRPadID >= DRV_SENSOR_PAD_NUM)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }
    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
    else
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
    if (pSensor && pSensor->pCus_sensor_SetAEGain)
    {
        CamOsMutexLock(&gDrvSensorCtx[nSNRPadID].mutex);
        if (pSensor->pCus_sensor_SetAEGain(pSensor, gain) != 0)
        {
            CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
            SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor set gain error!\n", __FUNCTION__);
            return -1;
        }
        CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
    }
    return 0;
}

unsigned int DrvSensorTryGain(unsigned int nChn, unsigned int gain)
{
    ms_cus_sensor *pSensor;
    u32 nActualGain = gain;
    u8 nPlane;
    u8 nSNRPadID;
    u8 nDevID = (nChn >> 2) & 0xff;
    u32 nPlaneMode;

    DrvVif_GetDev2SNRPadID(nDevID, &nSNRPadID, &nPlane);
    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d, nPlane %d\n", __FUNCTION__, nDevID, nSNRPadID, nPlane);
    if (nSNRPadID >= DRV_SENSOR_PAD_NUM)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }
    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
    else
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
    if (pSensor && pSensor->pCus_sensor_TryAEGain)
    {
        CamOsMutexLock(&gDrvSensorCtx[nSNRPadID].mutex);
        nActualGain = pSensor->pCus_sensor_TryAEGain(pSensor, gain);
        CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
    }
    return nActualGain;
}

int DrvSensorGetGain(unsigned int nChn, unsigned int *gain)
{
    ms_cus_sensor *pSensor;
    u32 nGain = 1024;
    u8 nPlane;
    u8 nSNRPadID;
    u8 nDevID = (nChn >> 2) & 0xff;
    u32 nPlaneMode;

    DrvVif_GetDev2SNRPadID(nDevID, &nSNRPadID, &nPlane);
    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d, nPlane %d\n", __FUNCTION__, nDevID, nSNRPadID, nPlane);
    if (nSNRPadID >= DRV_SENSOR_PAD_NUM)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }
    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
    else
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
    if (!pSensor)
        return -1;
    if (!pSensor->pCus_sensor_GetAEGain)
    {
        return -2;
    }
    else
    {
        CamOsMutexLock(&gDrvSensorCtx[nSNRPadID].mutex);
        if (pSensor->pCus_sensor_GetAEGain(pSensor, &nGain) != 0)
        {
            CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
            SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor get gain error!\n", __FUNCTION__);
            return -1;
        }
        CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
    }
    *gain = nGain;
    return 0;
}

int DrvSensorSetOrien(unsigned int nSNRPadID, SensorIfOrit_e eOrit)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;

    if (nSNRPadID >= DRV_SENSOR_PAD_NUM)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }
    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < DRV_SENSOR_PLANE_NUM; nPlane++)
        {
            pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_SetOrien)
            {
                CamOsMutexLock(&gDrvSensorCtx[nSNRPadID].mutex);
                if (pSensor->pCus_sensor_SetOrien(pSensor, eOrit) != 0)
                {
                    CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
                    SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor set orient error!\n", __FUNCTION__);
                    return -1;
                }
                CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
            }
        }
    }
    else
    {
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_SetOrien)
        {
            CamOsMutexLock(&gDrvSensorCtx[nSNRPadID].mutex);
            if (pSensor->pCus_sensor_SetOrien(pSensor, eOrit) != 0)
            {
                CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
                SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor set orient error!\n", __FUNCTION__);
                return -1;
            }
            CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
        }
    }
    return 0;
}

int DrvSensorGetOrien(unsigned int nSNRPadID, SensorIfOrit_e *eOrit)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;
    CUS_CAMSENSOR_ORIT orit = CUS_ORIT_M0F0;

    if (nSNRPadID >= DRV_SENSOR_PAD_NUM)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }
    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < DRV_SENSOR_PLANE_NUM; nPlane++)
        {
            pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_GetOrien)
            {
                if (pSensor->pCus_sensor_GetOrien(pSensor, &orit) != 0)
                {
                    SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor get orient error!\n", __FUNCTION__);
                    return -1;
                }
                break;
            }
        }
    }
    else
    {
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_GetOrien)
        {
            if (pSensor->pCus_sensor_GetOrien(pSensor, &orit) != 0)
            {
                SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor get orient error!\n", __FUNCTION__);
                return -1;
            }
        }
    }
    *eOrit = orit;
    return 0;
}

int DrvSensorSetFPS(unsigned int nSNRPadID, unsigned int fps)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;

    if (nSNRPadID >= DRV_SENSOR_PAD_NUM)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }
    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < DRV_SENSOR_PLANE_NUM; nPlane++)
        {
            pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_SetFPS)
            {
                CamOsMutexLock(&gDrvSensorCtx[nSNRPadID].mutex);
                if (pSensor->pCus_sensor_SetFPS(pSensor, fps) != 0)
                {
                    CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
                    SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor set fps error!\n", __FUNCTION__);
                    return -1;
                }
                CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
            }
        }
    }
    else
    {
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_SetFPS)
        {
            CamOsMutexLock(&gDrvSensorCtx[nSNRPadID].mutex);
            if (pSensor->pCus_sensor_SetFPS(pSensor, fps) != 0)
            {
                CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
                SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor set fps error!\n", __FUNCTION__);
                return -1;
            }
            CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
        }
    }
    return 0;
}

int DrvSensorGetFPS(unsigned int nSNRPadID, unsigned int *fps)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;

    if (nSNRPadID >= DRV_SENSOR_PAD_NUM)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }
    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < DRV_SENSOR_PLANE_NUM; nPlane++)
        {
            pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_GetFPS)
            {
                *fps = pSensor->pCus_sensor_GetFPS(pSensor);
                break;
            }
        }
    }
    else
    {
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_GetFPS)
            *fps = pSensor->pCus_sensor_GetFPS(pSensor);
    }
    return 0;
}

int DrvSensorAeNotify(unsigned int nChn, SensorNotifyType_e eStage)
{
    ms_cus_sensor *pSensor;
    u8 nPlane;
    u8 nSNRPadID;
    u8 nDevID = (nChn >> 2) & 0xff;
    u32 nPlaneMode;

    DrvVif_GetDev2SNRPadID(nDevID, &nSNRPadID, &nPlane);
    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d, nPlane %d\n", __FUNCTION__, nDevID, nSNRPadID, nPlane);
    if (nSNRPadID >= DRV_SENSOR_PAD_NUM)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }
    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
        if (pSensor && pSensor->pCus_sensor_AEStatusNotify)
        {
            CamOsMutexLock(&gDrvSensorCtx[nSNRPadID].mutex);
            if (pSensor->pCus_sensor_AEStatusNotify(pSensor, eStage) < 0)
            {
                CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
                SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor set ae status notify error!\n", __FUNCTION__);
                return -1;
            }
            CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
        }
    }
    else
    {
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_AEStatusNotify)
        {
            CamOsMutexLock(&gDrvSensorCtx[nSNRPadID].mutex);
            if (pSensor->pCus_sensor_AEStatusNotify(pSensor, eStage) < 0)
            {
                CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
                SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor set ae status notify error!\n", __FUNCTION__);
                return -1;
            }
            CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
        }
    }
    return 0;
}

int DrvSensorGetAEMinMaxGain(unsigned int nChn, unsigned int *min, unsigned int *max)
{
    ms_cus_sensor *pSensor;
    u32 nMax = 0, nMin = 0;
    u8 nPlane;
    u8 nSNRPadID;
    u8 nDevID = (nChn >> 2) & 0xff;
    u32 nPlaneMode;

    DrvVif_GetDev2SNRPadID(nDevID, &nSNRPadID, &nPlane);
    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d, nPlane %d\n", __FUNCTION__, nDevID, nSNRPadID, nPlane);
    if (nSNRPadID >= DRV_SENSOR_PAD_NUM)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }
    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
    else
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
    if (pSensor && pSensor->pCus_sensor_GetAEMinMaxGain)
    {
        if (pSensor->pCus_sensor_GetAEMinMaxGain(pSensor, &nMin, &nMax) != 0)
        {
            SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor get ae gain info error!\n", __FUNCTION__);
            return -1;
        }
    }
    *min = nMin;
    *max = nMax;
    return 0;
}

int DrvSensorGetShutterInfo(unsigned int nChn, SensorShutterInfo_t *info)
{
    ms_cus_sensor *pSensor;
    CUS_SHUTTER_INFO cus_info;
    u8 nPlane;
    u8 nSNRPadID;
    u8 nDevID = (nChn >> 2) & 0xff;
    u32 nPlaneMode;

    DrvVif_GetDev2SNRPadID(nDevID, &nSNRPadID, &nPlane);
    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d, nPlane %d\n", __FUNCTION__, nDevID, nSNRPadID, nPlane);
    if (nSNRPadID >= DRV_SENSOR_PAD_NUM)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }
    memset(&cus_info, 0, sizeof(cus_info));
    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
    else
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
    if (pSensor && pSensor->pCus_sensor_GetShutterInfo)
    {
        if (pSensor->pCus_sensor_GetShutterInfo(pSensor, &cus_info) != 0)
        {
            SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor get ae shutter info error!\n", __FUNCTION__);
            return -1;
        }
    }
    info->length = cus_info.length;
    info->max = cus_info.max;
    info->min = cus_info.min;
    info->step = cus_info.step;
    return 0;
}

int DrvSensorGetInfo(unsigned int nSNRPadID, SensorInfo_t *pInfo)
{
    u32 uVar1;
    char *pcVar2;
    SensorIfBusType_e SVar3;
    ms_cus_sensor *pmVar4;

    if (nSNRPadID != 0)
    {
        uVar1 = SNRIFLogGetEn();
        if (-1 < (int)(uVar1 << 0x1e))
        {
            return -1;
        }
        pcVar2 = "[%s] nSNRPadID%d over range!\n";
LAB_0002c5ca:
        CamOsPrintf(pcVar2,__FUNCTION__,nSNRPadID);
        return -1;
    }
    pmVar4 = gDrvSensorCtx[0].pSensorHandle[0];
    if (((gDrvSensorCtx[0].pSensorHandle[0] == NULL) && (pmVar4 = gDrvSensorCtx[0].pSensorHandle[1], gDrvSensorCtx[0].pSensorHandle[1] == NULL)) && (pmVar4 = gDrvSensorCtx[0].pSensorHandle[2], gDrvSensorCtx[0].pSensorHandle[2] == NULL))
    {
        uVar1 = SNRIFLogGetEn();
        if (-1 < (int)(uVar1 << 0x1e))
        {
            return -1;
        }
        pcVar2 = "[%s]  No sensor handle at nSNRPadID %d\n";
        nSNRPadID = 0;
        goto LAB_0002c5ca;
    }
    switch(pmVar4->sif_bus)
    {
        case CUS_SENIF_BUS_PARL:
        pInfo->eIfBusType = SENSOR_SENIF_BUS_PARL;
        pInfo->eVsyncPol = pmVar4->VSYNC_POLARITY;
        pInfo->eHsyncPol = pmVar4->HSYNC_POLARITY;
        pInfo->ePclkPol = pmVar4->PCLK_POLARITY;
        goto LAB_0002c63e;
        case CUS_SENIF_BUS_MIPI:
        pInfo->eIfBusType = SENSOR_SENIF_BUS_MIPI;
        (pInfo->uIfAttr).attr_parallel.parallel_reserved = (pmVar4->interface_attr).attr_parallel.parallel_reserved;
        (pInfo->uIfAttr).attr_mipi.mipi_data_format = (pmVar4->interface_attr).attr_mipi.mipi_data_format;
        (pInfo->uIfAttr).attr_mipi.mipi_yuv_order = (pmVar4->interface_attr).attr_mipi.mipi_yuv_order;
        (pInfo->uIfAttr).attr_mipi.mipi_hsync_mode = (pmVar4->interface_attr).attr_mipi.mipi_hsync_mode;
        (pInfo->uIfAttr).attr_mipi.mipi_sampling_delay = (pmVar4->interface_attr).attr_mipi.mipi_sampling_delay;
        goto LAB_0002c63e;
        case CUS_SENIF_BUS_BT601:
        SVar3 = SENSOR_SENIF_BUS_BT601;
        break;
        case CUS_SENIF_BUS_BT656:
        SVar3 = SENSOR_SENIF_BUS_BT656;
        break;
        case CUS_SENIF_BUS_BT1120:
        SVar3 = SENSOR_SENIF_BUS_BT1120;
        break;
        default:
        uVar1 = SNRIFLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
        {
            CamOsPrintf("[%s]  Error Bus Type %d\n",__FUNCTION__,pmVar4->sif_bus);
        }
        goto LAB_0002c63e;
    }
    pInfo->eIfBusType = SVar3;
LAB_0002c63e:
    pInfo->nMclk = (u8)pmVar4->mclk;
    pInfo->ePwdnPol = pmVar4->pwdn_POLARITY;
    pInfo->eRstPol = pmVar4->reset_POLARITY;
    pInfo->eVsyncPol = pmVar4->VSYNC_POLARITY;
    pInfo->eHsyncPol = pmVar4->HSYNC_POLARITY;
    pInfo->ePclkPol = pmVar4->PCLK_POLARITY;
    if (gDrvSensorCtx[0].pSensorHandle[1] == NULL)
    {
        pInfo->eHDRSupport = SENSOR_HDR_MODE_NONE;
        uVar1 = 0;
    }
    else
    {
        pInfo->eHDRSupport = (gDrvSensorCtx[0].pSensorHandle[1]->interface_attr).attr_mipi.mipi_hdr_mode ;
        pInfo->nPlaneCount = 1;
        if (gDrvSensorCtx[0].pSensorHandle[2] == NULL)
        {
            return 0;
        }
        uVar1 = 2;
    }
    pInfo->nPlaneCount = uVar1;
    return 0;
}

int DrvSensorSetRes(unsigned int nSNRPadID, unsigned int res_idx)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;

    if (nSNRPadID >= DRV_SENSOR_PAD_NUM)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }
    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < DRV_SENSOR_PLANE_NUM; nPlane++)
        {
            pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_SetVideoRes)
            {
                if (pSensor->pCus_sensor_SetVideoRes(pSensor, res_idx) != 0)
                {
                    SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor set resolution error!\n", __FUNCTION__);
                    return -1;
                }
            }
        }
    }
    else
    {
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_SetVideoRes)
        {
            if (pSensor->pCus_sensor_SetVideoRes(pSensor, res_idx) != 0)
            {
                SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor set resolution error!\n", __FUNCTION__);
                return -1;
            }
        }
    }
    return 0;
}

int DrvSensorQueryResCount(unsigned int nSNRPadID, unsigned int *count)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;
    u32 nCount = 0;

    if (nSNRPadID >= DRV_SENSOR_PAD_NUM)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }
    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < DRV_SENSOR_PLANE_NUM; nPlane++)
        {
            pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_GetVideoResNum)
            {
                if (pSensor->pCus_sensor_GetVideoResNum(pSensor, &nCount) != 0)
                {
                    SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor query resolution counter error!\n", __FUNCTION__);
                    return -1;
                }
                break;
            }
        }
    }
    else
    {
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_GetVideoResNum)
        {
            if (pSensor->pCus_sensor_GetVideoResNum(pSensor, &nCount) != 0)
            {
                SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor query resolution counter error!\n", __FUNCTION__);
                return -1;
            }
        }
    }
    *count = nCount;
    return 0;
}

int DrvSensorGetRes(unsigned int nSNRPadID, unsigned int res_idx, SensorCamRes_t *res)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;
    cus_camsensor_res *nRes = NULL;

    if (nSNRPadID >= DRV_SENSOR_PAD_NUM)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }
    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < DRV_SENSOR_PLANE_NUM; nPlane++)
        {
            pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_GetVideoRes)
            {
                if (pSensor->pCus_sensor_GetVideoRes(pSensor, res_idx, &nRes) != 0)
                {
                    SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor get resolution error!\n", __FUNCTION__);
                    return -1;
                }
                break;
            }
        }
    }
    else
    {
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_GetVideoRes)
        {
            if (pSensor->pCus_sensor_GetVideoRes(pSensor, res_idx, &nRes) != 0)
            {
                SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor get resolution error!\n", __FUNCTION__);
                return -1;
            }
        }
    }
    if (nRes == NULL)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d no resolution info!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }
    res->width = nRes->width;
    res->height = nRes->height;
    res->max_fps = nRes->max_fps;
    res->min_fps = nRes->min_fps;
    res->crop_start_x = nRes->crop_start_x;
    res->crop_start_y = nRes->crop_start_y;
    res->nOutputWidth = nRes->nOutputWidth;
    res->nOutputHeight = nRes->nOutputHeight;
    strcpy(res->strResDesc, nRes->strResDesc);
    return 0;
}

int DrvSensorGetCurRes(unsigned int nSNRPadID, unsigned int *cur_idx, SensorCamRes_t *res)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;
    u32 nIdx = 0;
    cus_camsensor_res *nRes = NULL;

    if (nSNRPadID >= DRV_SENSOR_PAD_NUM)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }
    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < DRV_SENSOR_PLANE_NUM; nPlane++)
        {
            pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_GetCurVideoRes)
            {
                if (pSensor->pCus_sensor_GetCurVideoRes(pSensor, &nIdx, &nRes) != 0)
                {
                    SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor get current resolution error!\n", __FUNCTION__);
                    return -1;
                }
                break;
            }
        }
    }
    else
    {
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_GetCurVideoRes)
        {
            if (pSensor->pCus_sensor_GetCurVideoRes(pSensor, &nIdx, &nRes) != 0)
            {
                SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor get current resolution error!\n", __FUNCTION__);
                return -1;
            }
        }
    }
    if (nRes == NULL)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d no resolution info!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }
    *cur_idx = nIdx;
    res->width = nRes->width;
    res->height = nRes->height;
    res->max_fps = nRes->max_fps;
    res->min_fps = nRes->min_fps;
    res->crop_start_x = nRes->crop_start_x;
    res->crop_start_y = nRes->crop_start_y;
    res->nOutputWidth = nRes->nOutputWidth;
    res->nOutputHeight = nRes->nOutputHeight;
    strcpy(res->strResDesc, nRes->strResDesc);
    return 0;
}

inline int DrvSensorGetID(unsigned int nSNRPadID, unsigned int *pSensorID)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    u32 nPlane;

    if (nSNRPadID >= DRV_SENSOR_PAD_NUM)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < DRV_SENSOR_PLANE_NUM; nPlane++)
        {
            pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_GetSensorID)
            {
                if (pSensor->pCus_sensor_GetSensorID(pSensor, pSensorID) == 0)
                    break;
            }
        }
    }
    else
    {
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor)
        {
            if (pSensor->pCus_sensor_GetSensorID)
            {
                pSensor->pCus_sensor_GetSensorID(pSensor, pSensorID);
            }
            else
            {
                SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor handle get sensor id fail!\n", __FUNCTION__);
                return -2;
            }
        }
        else
        {
            SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] No sensor handle\n", __FUNCTION__);
            return -1;
        }
    }
    return 0;
}

int DrvSensorCustFunction(unsigned int nSNRPadID, unsigned int nCmdID, void *pParam)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;

    if (nSNRPadID >= DRV_SENSOR_PAD_NUM)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }
    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < DRV_SENSOR_PLANE_NUM; nPlane++)
        {
            pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_CustDefineFunction)
            {
                if (pSensor->pCus_sensor_CustDefineFunction(pSensor, nCmdID, pParam) != 0)
                {
                    SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor handle set cust function error!\n", __FUNCTION__);
                    return -1;
                }
            }
        }
    }
    else
    {
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_CustDefineFunction)
        {
            if (pSensor->pCus_sensor_CustDefineFunction(pSensor, nCmdID, pParam) != 0)
            {
                SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor handle set cust function error!\n", __FUNCTION__);
                return -1;
            }
        }
    }
    return 0;
}

int DrvSensorGetBT656SrcType(unsigned int nSNRPadID, unsigned int nPlaneID, SensorAnadecSrcType_e *psrc_type)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    CUS_SNR_ANADEC_SRC_TYPE eSrcType = CUS_SNR_ANADEC_SRC_DISCNT;

    if (nSNRPadID >= DRV_SENSOR_PAD_NUM)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }
    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlaneID + 1];
    else
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
    if (pSensor && pSensor->pCus_sensor_GetSrcType)
    {
        if (pSensor->pCus_sensor_GetSrcType(pSensor, nPlaneID, &eSrcType) != 0)
        {
            SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor handle get src type error!\n", __FUNCTION__);
            return -1;
        }
    }
    switch (eSrcType)
    {
        case CUS_SNR_ANADEC_SRC_NO_READY:
            *psrc_type = SENSOR_ANADEC_SRC_NO_READY;
            break;
        case CUS_SNR_ANADEC_SRC_DISCNT:
            *psrc_type = SENSOR_ANADEC_SRC_DISCNT;
            break;
        case CUS_SNR_ANADEC_SRC_PAL:
            *psrc_type = SENSOR_ANADEC_SRC_PAL;
            break;
        case CUS_SNR_ANADEC_SRC_NTSC:
            *psrc_type = SENSOR_ANADEC_SRC_NTSC;
            break;
        case CUS_SNR_ANADEC_SRC_HD_25P:
            *psrc_type = SENSOR_ANADEC_SRC_HD_25P;
            break;
        case CUS_SNR_ANADEC_SRC_HD_30P:
            *psrc_type = SENSOR_ANADEC_SRC_HD_30P;
            break;
        case CUS_SNR_ANADEC_SRC_HD_50P:
            *psrc_type = SENSOR_ANADEC_SRC_HD_50P;
            break;
        case CUS_SNR_ANADEC_SRC_HD_60P:
            *psrc_type = SENSOR_ANADEC_SRC_HD_60P;
            break;
        case CUS_SNR_ANADEC_SRC_FHD_25P:
            *psrc_type = SENSOR_ANADEC_SRC_FHD_25P;
            break;
        case CUS_SNR_ANADEC_SRC_FHD_30P:
            *psrc_type = SENSOR_ANADEC_SRC_FHD_30P;
            break;
        default:
            SNRIF_DMSG(SNRIF_LOG_WRN, "[%s]  Error BT656 Src Type %d\n", __FUNCTION__, eSrcType);
            return -1;
    }
    return 0;
}

int DrvSensorTest(void)
{
    u32 i;

    for (i = 1; i < 5000; i++)
    {
        short unsigned int gain_reg;
        u64 gain_double;

        gain_double = intlog10(i);
        gain_reg = ((gain_double * 200) >> 24) / 3;
        SNRIF_DMSG(SNRIF_LOG_ERR, "%d\n", gain_reg);
    }

    return 0;
}

static void _DrvSensorifFrameEndProc(void *pData)
{
    u32 u8ChnID = (u32)pData;

    DrvSensorAeNotify(u8ChnID, SENSOR_FRAME_INACTIVE);
}

static void _FrameEndISR(void *pData)
{
    SensorIfThreadWqAdd(&gSensorIfWorkPool, _DrvSensorifFrameEndProc, pData);
}

int DrvSensorifInitCommon(void)
{
    SensorIfThreadWqInit(&gSensorIfWorkPool);
    ISRCB_RegisterCallback(eISRCB_ID_ISP_VIF0_FRAME_END,_FrameEndISR,NULL);
    ISRCB_RegisterCallback(eISRCB_ID_ISP_VIF1_FRAME_END,_FrameEndISR,(void *)0x4);
    ISRCB_RegisterCallback(eISRCB_ID_ISP_VIF2_FRAME_END,_FrameEndISR,(void *)0x8);
    ISRCB_RegisterCallback(eISRCB_ID_ISP_VIF3_FRAME_END,_FrameEndISR,(void *)0xc);
    return 0;
}

int DrvSensorifDeinitCommon(void)
{
    SensorIfThreadWqDeinit(&gSensorIfWorkPool);
    return 0;
}

int DrvSensorI2cRead(unsigned int eSNRPADId, SensorI2cParam *pParam)
{
    u16 u16Data = 0;
    i2c_handle_t tHnd;
    app_i2c_cfg tCfg;

    tCfg.address = pParam->u32SlaveAddr;
    tCfg.mode = I2C_NORMAL_MODE;
    tCfg.speed = pParam->u32I2cSpeed;

    if (pParam->u32RegLen == 1)
    {
        if (pParam->u32DataLen == 1)
            tCfg.fmt = I2C_FMT_A8D8;
        else
            tCfg.fmt = I2C_FMT_A8D16;
    }
    else
    {
        if (pParam->u32DataLen == 1)
            tCfg.fmt = I2C_FMT_A16D8;
        else
            tCfg.fmt = I2C_FMT_A16D16;
    }

    DrvSensorI2CAttach(eSNRPADId, &tHnd);
    tHnd.i2c_open(&tHnd, &tCfg);
    tHnd.i2c_rx(&tHnd, &tCfg, pParam->u32Reg, &u16Data);
    tHnd.i2c_close(&tHnd);
    pParam->u32Data = u16Data;

    return 0;
}

int DrvSensorI2cWrite(unsigned int eSNRPADId, const SensorI2cParam *pParam)
{
    i2c_handle_t tHnd;
    app_i2c_cfg tCfg;

    tCfg.address = pParam->u32SlaveAddr;
    tCfg.mode = I2C_NORMAL_MODE;
    tCfg.speed = pParam->u32I2cSpeed;

    if (pParam->u32RegLen == 1)
    {
        if (pParam->u32DataLen == 1)
            tCfg.fmt = I2C_FMT_A8D8;
        else
            tCfg.fmt = I2C_FMT_A8D16;
    }
    else
    {
        if (pParam->u32DataLen == 1)
            tCfg.fmt = I2C_FMT_A16D8;
        else
            tCfg.fmt = I2C_FMT_A16D16;
    }

    DrvSensorI2CAttach(eSNRPADId, &tHnd);
    tHnd.i2c_open(&tHnd, &tCfg);
    tHnd.i2c_tx(&tHnd, &tCfg, pParam->u32Reg, pParam->u32Data);
    tHnd.i2c_close(&tHnd);

    return 0;
}

inline int DrvSensorEarlyInitSync(unsigned int nSNRPadID)
{
    u8 local_3e;
    u8 u8PlaneID;
    EarlyInitSensorInfo_t tEarlyInfo;

    if (DrvSensorIsEarlyInitEnabled(nSNRPadID) != 0)
    {
        DrvVif_SNRPad2DevID(nSNRPadID,&local_3e,&u8PlaneID);
        DrvSensorGetEarlyInitInfo(nSNRPadID,&tEarlyInfo);
        if (tEarlyInfo.u8HdrMode != 0)
            DrvSensorSetPlaneMode(nSNRPadID,1);
        DrvSensorSetRes(nSNRPadID,tEarlyInfo.u8ResId);
        DrvSensorSetFPS(nSNRPadID,tEarlyInfo.u32FpsX1000);
        DrvSensorSetUs(local_3e << 2,tEarlyInfo.u32ShutterUs);
        DrvSensorSetGain(local_3e << 2,tEarlyInfo.u32GainX1024);
        return 0;
    }
    return 0;
}

int DrvSensorShowInfo(char *sBuf, unsigned int nStrLen)
{
    char *str = sBuf;
    u8 u8DevID;
    u8 u8PlaneID;
    u32 nPlaneMode, nMaxPlaneNum;
    u32 nVal, nSNRPadID, n;
    EarlyInitSensorInfo_t tEarlyInfo;

    for (nSNRPadID = 0; nSNRPadID < DRV_SENSOR_PAD_NUM; nSNRPadID++)
    {
        str += CamOsSnprintf(str, nStrLen - (str - sBuf), "== SENSOR PAD %d ==\n", nSNRPadID);
        DrvVif_SNRPad2DevID(nSNRPadID, &u8DevID, &u8PlaneID);
        if (DrvSensorIsEarlyInitEnabled(nSNRPadID))
        {
            DrvSensorGetEarlyInitInfo(nSNRPadID, &tEarlyInfo);
            str += CamOsSnprintf(str, nStrLen - (str - sBuf), "EarlyInit :\t Enable=%d, ResID=%d W=%d, H=%d, Shutter=%d, Gain=%d, Fps=%d\n", DrvSensorIsEarlyInitEnabled(nSNRPadID), tEarlyInfo.u8ResId, tEarlyInfo.u32Width, tEarlyInfo.u32Height, tEarlyInfo.u32ShutterUs, tEarlyInfo.u32GainX1024, tEarlyInfo.u32FpsX1000);
        }
        else
        {
            str += CamOsSnprintf(str, nStrLen - (str - sBuf), "EarlyInit :\t Enable=0\n");
        }
        DrvSensorGetFPS(nSNRPadID, &nVal);
        str += CamOsSnprintf(str, nStrLen - (str - sBuf), "Fps x1000:\t %d\n", nVal);
        DrvSensorGetPlaneMode(nSNRPadID, &nPlaneMode);
        nMaxPlaneNum = nPlaneMode ? DRV_SENSOR_PLANE_NUM : 1;
        for (n = 0; n < nMaxPlaneNum; n++)
        {
            SensorPlaneInfo_t tInfo;

            if (DrvSensorGetPlaneInfo(nSNRPadID, n, &tInfo) == 0)
            {
                str += CamOsSnprintf(str, nStrLen - (str - sBuf), "  == Plane %d ==\n", u8PlaneID + n);
                str += CamOsSnprintf(str, nStrLen - (str - sBuf), "  Sensor output:  X=%d, Y=%d, W=%d, H=%d\n", tInfo.nCropStartX, tInfo.nCropStartY, tInfo.nWidth, tInfo.nHeight);
                str += CamOsSnprintf(str, nStrLen - (str - sBuf), "  Shutter :\t %d us\n", tInfo.u32ShutterUs);
                str += CamOsSnprintf(str, nStrLen - (str - sBuf), "  Gain    :\t %d\n", tInfo.u32SensorGainX1024);
                str += CamOsSnprintf(str, nStrLen - (str - sBuf), "  ShutterDelay:\t %d\n", tInfo.nAEShutterDelay);
                str += CamOsSnprintf(str, nStrLen - (str - sBuf), "  GainDelay:\t %d\n", tInfo.nAEGainDelay);
                str += CamOsSnprintf(str, nStrLen - (str - sBuf), "  VChnNum:\t %d\n", tInfo.nVCNum);
            }
        }
    }
    return str - sBuf;
}

inline int DrvRegisterSensorI2CSlaveID(unsigned int nSNRPadID, unsigned int Slaveid)
{
    u32 uVar1;

    if (nSNRPadID != 0)
    {
        uVar1 = SNRIFLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
        {
            CamOsPrintf("[%s] nSNRPadID%d over range!\n",__FUNCTION__,nSNRPadID);
        }
        return -1;
    }
    if (Slaveid != 0)
    {
        if (gDrvSensorCtx[0].pSensorHandle[0] != NULL)
        {
            (gDrvSensorCtx[0].pSensorHandle[0]->i2c_cfg).address = (u16)Slaveid;
            return 0;
        }
        uVar1 = SNRIFLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
        {
            CamOsPrintf("[%s] No Sensor handle \n",__FUNCTION__);
        }
        return -2;
    }
    return 0;
}

inline int DrvRegisterPlaneI2CSlaveID(unsigned int nSNRPadID, unsigned int nPlaneID, unsigned int Slaveid)
{
    ms_cus_sensor *pSensor;

    if (nSNRPadID >= DRV_SENSOR_PAD_NUM || nPlaneID >= DRV_SENSOR_PLANE_NUM)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d or nPlaneID%d over range!\n", __FUNCTION__, nSNRPadID, nPlaneID);
        return -1;
    }
    if (Slaveid)
    {
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlaneID + 1];
        if (pSensor)
        {
            pSensor->i2c_cfg.address = Slaveid;
        }
        else
        {
            SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] No Sensor Plane \n", __FUNCTION__);
            return -1;
        }
        return 0;
    }
    return 0;
}

EXPORT_SYMBOL(DrvSensorHandleVer);
EXPORT_SYMBOL(DrvSensorIFVer);
EXPORT_SYMBOL(DrvSensorI2CVer);
EXPORT_SYMBOL(DrvRegisterSensorDriverEx);
EXPORT_SYMBOL(DrvRegisterSensorDriver);
EXPORT_SYMBOL(DrvRegisterPlaneDriverEx);
EXPORT_SYMBOL(DrvRegisterPlaneDriver);
EXPORT_SYMBOL(DrvSensorExist);
EXPORT_SYMBOL(DrvSensorInit);
EXPORT_SYMBOL(DrvSensorDeInit);
EXPORT_SYMBOL(DrvSensorGetPlaneMode);
EXPORT_SYMBOL(DrvSensorGetPlaneInfo);
EXPORT_SYMBOL(DrvSensorGetPlaneInfoByChn);
EXPORT_SYMBOL(DrvSensorRelease);
EXPORT_SYMBOL(DrvSensorTryShutter);
EXPORT_SYMBOL(DrvSensorSetUs);
EXPORT_SYMBOL(DrvSensorSetGain);
EXPORT_SYMBOL(DrvSensorTryGain);
EXPORT_SYMBOL(DrvSensorSetOrien);
EXPORT_SYMBOL(DrvSensorGetOrien);
EXPORT_SYMBOL(DrvSensorSetFPS);
EXPORT_SYMBOL(DrvSensorGetFPS);
EXPORT_SYMBOL(DrvSensorAeNotify);
EXPORT_SYMBOL(DrvSensorGetAEMinMaxGain);
EXPORT_SYMBOL(DrvSensorGetShutterInfo);
EXPORT_SYMBOL(DrvSensorGetInfo);
EXPORT_SYMBOL(DrvSensorGetID);
EXPORT_SYMBOL(DrvSensorI2cRead);
EXPORT_SYMBOL(DrvSensorI2cWrite);
EXPORT_SYMBOL(DrvSensorEarlyInitSync);
EXPORT_SYMBOL(DrvSensorShowInfo);
EXPORT_SYMBOL(DrvRegisterSensorI2CSlaveID);
EXPORT_SYMBOL(DrvRegisterPlaneI2CSlaveID);
