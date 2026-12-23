#include "cam_os_wrapper.h"
#include "../../../../../include/common/mhal_common.h"
#include "../../pub/drv_sensor_if.h"
#include "../../../../vif/hal/infinity6c/pub/vif_datatype.h"
#include "../../../../ispscl/ispscl_isrcb/drv/pub/drv_ispscl_isrcb.h"
#include "../../../../vif/drv/inc/drv_vif.h"
#include "../../../../csi/drv/pub/drv_csi.h"
#include "../../../../../../driver/SensorDriver/drv/pub/sensor_i2c_api.h"
#include "../../../../../../driver/SensorDriver/drv/pub/sensor_spi_api.h"
#include "../../../../../../driver/SensorDriver/drv/pub/drv_ms_cus_sensor.h"
#include "../../../../../../driver/SensorDriver/drv/pub/drv_ms_cus_vcm.h"
#include "../../inc/drv_sensor_pwm.h"
#include "../../inc/sensorif_log.h"
#include "../../../../../../driver/SensorDriver/earlyinit/drv/pub/drv_sensor_earlyinit_datatype.h"
#include "../../inc/drv_sensorif_work_pool.h"
#include "../../inc/drv_sensor_i2c.h"
#include "../../inc/drv_sensor_spi.h"
#include "../../inc/sensor_drv_math.h"
#include "../../inc/sensorif_earlyinit.h"
#include "../../../hal/infinity6c/inc/hal_sensor_if.h"

#define SNRIF_LOG_WRN (0x2)
#define SNRIF_LOG_DBG (0x8)
#define SNRIF_DMSG(level, fmt, args...)     \
    do                                      \
    {                                       \
        if (SNRIFLogGetEn() & (level))      \
            CamOsPrintf(fmt, ##args);       \
    } while (0)

extern int DrvCsiSetYuvOrderSwap(u32 usmipi_pad, u8 swap);
extern s32 DrvVifSnrPad2GroupId(u8 u8SNRPadID, u8 *u8GroupID, u8 *u8PlaneID);
extern u32 DrvVifChnId2DevId(u32 nChnID);
extern u32 DrvVifDualSnrRTEnablePwm(bool *PwmOnOff);
extern u32 DrvVifDualSnrRTGetPad(u32 *SnrPadID0, u32 *SnrPadID1);
extern u32 DrvVifDualSnrRTConfigPwm(u32 *BaseClock, u32 *HiDuty, u32 *LoDuty);
extern u32 DrvVifDualSnrRTGetPwmPin(u32 *PwmPin);

struct DrvSensorCtx_s
{
    SensorInitHandle SensorInitCallback[4];
    ms_cus_sensor *pSensorHandle[4];
    VcmInitHandle VcmInitCallback;
    ms_cus_vcm *pVcmHandle;
    u8 nPlaneMode;
    CamOsMutex_t mutex;
    ISPSCL_ISRCB_Handle hFrameEndCb[4];
    CUS_SENIF_BUS SensorIF_Inf;
    u8 nFps;
    u32 nGain;
    u32 nShutter;
    u8 nOrien;
    u8 reserved;
    u16 uI2cSlaveId;
    u32 uMclK;
    u32 uLaneNum;
    u32 uHdrLaneNum;
    u32 DuaSnrRT_FPS;
    u32 DuaSnrRT_RowTime;
    u32 DuaSnrRT_CurVTS;
    u8 DuaSnrRT_VTSChange;
};

typedef struct DrvSensorCtx_s DrvSensorCtx_t;

struct DrvSensorSkipInfo_s
{
    u32 nSensorMap;
    u8 u8DevID;
    u8 u8PlaneID;
    u8 u8Skipcnt;
    u8 u8SkipEn;
};

typedef struct DrvSensorSkipInfo_s DrvSensorSkipInfo_t;

struct DrvSensorMonitorInfo_s
{
    u32 nSensorMap;
    u32 nMonFSCnt[3];
    u32 nMonFECnt[3];
    CamOsTimer_t tMonitorTimer;
};

typedef struct DrvSensorMonitorInfo_s DrvSensorMonitorInfo_t;

static inline s32 _DrvSensorConvertMCLK(CUS_MCLK_FREQ eMclk, u32 *nMclk);
static int _DrvSensorSetMCLK(u32 nSNRPadID, u8 bONOFF, CUS_MCLK_FREQ eMclk);
void DrvSensorSkipframeInit(void);
static void _DrvSensorifSkipFrameProc(void *pData);
static void _SkipFrameCb(void *nDataAddr);
static s32 _DrvSensorSetSkipFrame(u32 idx, u32 fps, u32 cnt);
static int _DrvSensorReset(u32 nSNRPadID, CUS_CLK_POL ePOL);
static int _DrvVifSetIoPad(u32 nSNRPadID, CUS_SENIF_BUS eBusType, u32 nPara);
static int _DrvSensorPdwn(u32 nSNRPadID, CUS_CLK_POL ePOL);
static inline s32 _DrvSensorConvertCsiClk(CUS_CSI_CLK eClk, u32 *nClk);
static s32 _DrvSensorSetCsiClk(u32 idx, CUS_CSI_CLK eClk);
static s32 _DrvSensorSetHDRMode(u32 idx, CUS_HDR_MODE hdr_mode, u8 bon_off);
void DrvSensorCtxInit(void);
inline s32 DrvSensorHandleVer(u32 version_major, u32 version_minor);
s32 DrvSensorIFVer(u32 version_major, u32 version_minor);
s32 DrvSensorI2CVer(u32 version_major, u32 version_minor);
s32 DrvRegisterSensorDriverEx(u32 nSNRPadID, SensorInitHandle pfnSensorInitHandle, void *pPrivateData);
s32 DrvRegisterSensorDriver(u32 nSNRPadID, SensorInitHandle pfnSensorInitHandle);
s32 DrvRegisterPlaneDriverEx(u32 nSNRPadID, u32 nPlaneID, SensorInitHandle pfnSensorInitHandle, void *pPrivateData);
s32 DrvRegisterPlaneDriver(u32 nSNRPadID, u32 nPlaneID, SensorInitHandle pfnSensorInitHandle);
static void _DrvSensorifFrameEndProc(void *pData);
static void _FrameEndISR(void *pData, void *pDevId);
s32 DrvSensorExist(u32 nSNRPadID);
s32 DrvSensorInit(u32 nSNRPadID);
s32 DrvSensorDeInit(u32 nSNRPadID);
inline s32 DrvSensorSetPlaneMode(u32 nSNRPadID, u32 nEnable);
s32 DrvSensorGetPlaneMode(u32 nSNRPadID, u32 *nPlaneMode);
s32 DrvSensorGetPlaneInfo(u32 nSNRPadID, u32 nPlaneID, SensorPlaneInfo_t *pInfo);
s32 DrvSensorGetPlaneInfoByChn(u32 nChn, SensorPlaneInfo_t *pInfo);
s32 DrvSensorRelease(u32 nSNRPadID);
u32 DrvSensorTryShutter(u32 nChn, u32 us);
s32 DrvSensorSetUs(u32 nChn, u32 us);
s32 DrvSensorGetUs(u32 nChn, u32 *us);
s32 DrvSensorSetGain(u32 nChn, u32 gain);
u32 DrvSensorTryGain(u32 nChn, u32 gain);
s32 DrvSensorGetGain(u32 nChn, u32 *gain);
s32 DrvSensorSetOrien(u32 nSNRPadID, SensorOrit_e eOrit);
s32 DrvSensorGetOrien(u32 nSNRPadID, SensorOrit_e *eOrit);
inline s32 DrvSensorSetFPS(u32 nSNRPadID, u32 fps);
inline s32 DrvSensorGetFPS(u32 nSNRPadID, u32 *fps);
s32 DrvSensorSwitchId(u32 nSNRPadID, u32 SensorId);
s32 DrvSensorGetCurSwitchId(u32 nSNRPadID, u32 *pu32SensorId);
s32 DrvSensorAeNotify(u32 nChn, SensorNotifyType_e eStage);
s32 DrvSensorGetAEMinMaxGain(u32 nChn, u32 *min, u32 *max);
s32 DrvSensorGetShutterInfo(u32 nChn, SensorShutterInfo_t *info);
s32 DrvSensorGetInfo(u32 nSNRPadID, SensorInfo_t *pInfo);
inline s32 DrvSensorSetRes(u32 nSNRPadID, u32 res_idx);
s32 DrvSensorQueryResCount(u32 nSNRPadID, u32 *count);
s32 DrvSensorGetRes(u32 nSNRPadID, u32 res_idx, SensorCamRes_t *res);
s32 DrvSensorGetCurRes(u32 nSNRPadID, u32 *cur_idx, SensorCamRes_t *res);
s32 DrvSensorCustFunction(u32 nSNRPadID, u32 nCmdID, void *pParam);
s32 DrvSensorGetAnadecSrcAttr(u32 nSNRPadID, u32 nPlaneID, SensorAnadecSrcAttr_t *psrcAttr);
s32 DrvSensorSetAnadecSrcAttr(u32 nSNRPadID, u32 nPlaneID, SensorAnadecSrcAttr_t *psrcAttr);
s32 DrvSensorTest(void);
static void _DrvSensorifMonitorProc(void *pData);
static void _MonitorTimerCb(void *nDataAddr);
s32 DrvSensorMonitor(u32 nSNRPadID, u8 nStart);
s32 DrvSensorifInitCommon(void);
s32 DrvSensorifDeinitCommon(void);
s32 DrvSensorI2cRead(u32 eSNRPADId, SensorI2cParam_t *pParam);
s32 DrvSensorI2cWrite(u32 eSNRPADId, const SensorI2cParam_t *pParam);
s32 DrvSensorSPIRead(u32 eSNRPADId, SensorSPIParam *pParam);
s32 DrvSensorSPIWrite(u32 eSNRPADId, const SensorSPIParam *pParam);
inline s32 DrvSensorEarlyInitSync(u32 nSNRPadID);
int DrvSensorShowInfo(char *sBuf, unsigned int nStrLen);
s32 DrvRegisterSensorI2CSlaveID(u32 nSNRPadID, u32 Slaveid);
s32 DrvRegisterPlaneI2CSlaveID(u32 nSNRPadID, u32 nPlaneID, u32 Slaveid);
s32 DrvRegisterVcmDriver(u32 nSNRPadID, VcmInitHandle pfnVcmInitHandle);
s32 DrvReleaseVcmDriver(u32 nSNRPadID);
s32 DrvVcmSetPos(u32 nChn, u32 pos);
s32 DrvVcmGetCurPos(u32 nChn, u32 *cur_pos);
s32 DrvVcmGetMinMaxPos(u32 nChn, u32 *min_pos, u32 *max_pos);
s32 DrvVcmGetAEFNInfo(u32 nChn, SensorAEFNInfo_t *info);
s32 DrvVcmSetAEFN(u32 nChn, u32 value);
s32 DrvVcmGetAEFN(u32 nChn, u32 *value);
inline s32 DrvVcmSetAperture(u32 nChn, u32 group);
inline int DrvEX_SetMclk(u32 nSNRPadID, u32 mclk);
static inline int DrvSensorExSetLaneNum(u32 nSNRPadID, int uNumLane);
static inline int DrvSensorExSetHdrLaneNum(u32 uSNRPadID, u8 uPlaneId, u8 uNumLane);
s32 DrvEx_SensorConvertMCLK(u32 mclk);
int Drv_SetAnaLaneSelect(u32 usmipi_pad, u32 lane_num, unsigned char *laneselect);
int Drv_SetAnaLaneSwap(u32 usmipi_pad, u32 lane_num, unsigned char *Swap);
inline int DrvSensorSetExternalConfig(int u32SnrPad, int eHwClass, MHal_ExternalConfig_u *puExtCfg);

DrvSensorCtx_t g_astDrvSensorCtx[3];

DrvSensorSkipInfo_t g_astDrvSensorInfo[3];

SensorIfThreadWqPool_t g_stSensorIfWorkPool;

SensorIfThreadWqPool_t g_stSensorIfWorkPool1;

static CamOsMutex_t gSnrMonitorLock;

static inline s32 _DrvSensorConvertMCLK(CUS_MCLK_FREQ eMclk, u32 *nMclk)
{
    switch (eMclk)
    {
    case CUS_CMU_CLK_27MHZ:
        *nMclk = 27000;
        break;
    case CUS_CMU_CLK_21P6MHZ:
        *nMclk = 21600;
        break;
    case CUS_CMU_CLK_12MHZ:
        *nMclk = 12000;
        break;
    case CUS_CMU_CLK_5P4MHZ:
        *nMclk = 5400;
        break;
    case CUS_CMU_CLK_36MHZ:
        *nMclk = 36000;
        break;
    case CUS_CMU_CLK_54MHZ:
        *nMclk = 54000;
        break;
    case CUS_CMU_CLK_43P2MHZ:
        *nMclk = 43200;
        break;
    case CUS_CMU_CLK_61P7MHZ:
        *nMclk = 61700;
        break;
    case CUS_CMU_CLK_72MHZ:
        *nMclk = 72000;
        break;
    case CUS_CMU_CLK_48MHZ:
        *nMclk = 48000;
        break;
    case CUS_CMU_CLK_24MHZ:
        *nMclk = 24000;
        break;
    case CUS_CMU_CLK_37P125MHZ:
    case CUS_CMU_CLK_LPLL_DIV1:
        *nMclk = 37125;
        break;
    default:
        return -1;
    }

    return 0;
}

static int _DrvSensorSetMCLK(u32 nSNRPadID, u8 bONOFF, CUS_MCLK_FREQ eMclk)
{
    u32 nMclk = 0;
    ms_cus_sensor *pSensor;

    if (bONOFF)
    {
        if (_DrvSensorConvertMCLK(eMclk, &nMclk) != 0)
            return -1;
    }

    pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
    if (!pSensor)
        return -1;

    return DrvVifSetMclk(nSNRPadID, pSensor->sif_bus, bONOFF, nMclk);
}

CamOsTimer_t g_astTimer[3];

void DrvSensorSkipframeInit(void)
{
    memset(g_astDrvSensorInfo, 0, sizeof(g_astDrvSensorInfo));
}

static void _DrvSensorifSkipFrameProc(void *pData)
{
    DrvSensorSkipInfo_t *tSkipHnd = (DrvSensorSkipInfo_t *)pData;
    u32 i;

    if (tSkipHnd->u8PlaneID == 1)
    {
        for (i = tSkipHnd->u8DevID; i <= tSkipHnd->u8DevID + 1; i++)
            DrvVifInputMaskFrameSync(i, 0, E_VIF_INPUT_MASK_CLIENT_SENSORIF);
        DrvVifTriggerMaskChange(tSkipHnd->u8DevID);
    }
    else
        DrvVifInputMask(tSkipHnd->u8DevID, 0, E_VIF_INPUT_MASK_CLIENT_SENSORIF);

    CamOsTimerDeleteSync(&g_astTimer[tSkipHnd->nSensorMap]);
    tSkipHnd->u8SkipEn = 0;
}

static void _SkipFrameCb(void *nDataAddr)
{
    SensorIfThreadWqAdd(&g_stSensorIfWorkPool1, _DrvSensorifSkipFrameProc, nDataAddr);
}

static s32 _DrvSensorSetSkipFrame(u32 idx, u32 fps, u32 cnt)
{
    u8 u8GroupID, u8PlaneID, u8DevID;
    u32 i, ntimer;
    unsigned long nTimerMs;

    if (g_astDrvSensorInfo[idx].u8SkipEn)
        return -1;

    g_astDrvSensorInfo[idx].u8SkipEn = 1;
    g_astDrvSensorInfo[idx].nSensorMap = idx;
    g_astDrvSensorInfo[idx].u8Skipcnt = cnt;

    if (DrvVifSnrPad2GroupId(idx, &u8GroupID, &u8PlaneID) == -1)
    {
        g_astDrvSensorInfo[idx].u8SkipEn = 0;
        return -1;
    }

    u8DevID = u8GroupID << 2;
    g_astDrvSensorInfo[idx].u8DevID = u8DevID;
    g_astDrvSensorInfo[idx].u8PlaneID = u8PlaneID;

    if (fps >= 1000)
        fps /= 1000;
    ntimer = 1000 / fps;

    if (u8PlaneID == 1)
    {
        for (i = u8DevID; i <= g_astDrvSensorInfo[idx].u8DevID + 1; i++)
            DrvVifInputMaskFrameSync(i, 1, E_VIF_INPUT_MASK_CLIENT_SENSORIF);
        DrvVifTriggerMaskChange(u8DevID);
    }
    else
        DrvVifInputMask(u8DevID, 1, E_VIF_INPUT_MASK_CLIENT_SENSORIF);

    nTimerMs = ntimer * g_astDrvSensorInfo[idx].u8Skipcnt;
    CamOsTimerInit(&g_astTimer[idx]);
    CamOsTimerAdd(&g_astTimer[idx], nTimerMs, &g_astDrvSensorInfo[idx], _SkipFrameCb);

    return 0;
}

static int _DrvSensorReset(u32 nSNRPadID, CUS_CLK_POL ePOL)
{
    ms_cus_sensor *pSensor;

    if (DrvSensorIsEarlyInitEnabled(nSNRPadID))
        return -1;

    pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
    if (!pSensor)
        return -1;

    return DrvVifSensorReset(nSNRPadID, pSensor->sif_bus, ePOL);
}

static int _DrvVifSetIoPad(u32 nSNRPadID, CUS_SENIF_BUS eBusType, u32 nPara)
{
    VifBusType_e eVifBusType = (VifBusType_e)eBusType;

    if ((int)eBusType > CUS_SENIF_BUS_BT1120)
        return -1;

    return DrvVifSetIoPad(nSNRPadID, eVifBusType, nPara);
}

static int _DrvSensorPdwn(u32 nSNRPadID, CUS_CLK_POL ePOL)
{
    ms_cus_sensor *pSensor;

    if (DrvSensorIsEarlyInitEnabled(nSNRPadID))
        return -1;

    pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
    if (!pSensor)
        return -1;

    return DrvVifSensorPdwn(nSNRPadID, pSensor->sif_bus, ePOL);
}

static inline s32 _DrvSensorConvertCsiClk(CUS_CSI_CLK eClk, u32 *nClk)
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
    case CUS_CSI_CLK_320M:
        *nClk = 320000;
        break;
    case CUS_CSI_CLK_384M:
        *nClk = 384000;
        break;
    case CUS_CSI_CLK_432M:
        *nClk = 432000;
        break;
    default:
        return -1;
    }

    return 0;
}

static s32 _DrvSensorSetCsiClk(u32 idx, CUS_CSI_CLK eClk)
{
    u32 nClk;

    if (_DrvSensorConvertCsiClk(eClk, &nClk) != 0)
        return -1;

    return DrvCsiSetClk(idx, nClk);
}

static s32 _DrvSensorSetHDRMode(u32 idx, CUS_HDR_MODE hdr_mode, u8 bon_off)
{
    CsiHdrMode_e eHDRMode;

    switch (hdr_mode)
    {
    case CUS_HDR_MODE_NONE:
        eHDRMode = E_CSI_HDR_MODE_NONE;
        break;
    case CUS_HDR_MODE_SONY_DOL:
        eHDRMode = E_CSI_HDR_MODE_SONY_290_326;
        break;
    case CUS_HDR_MODE_DCG:
        return 0;
    case CUS_HDR_MODE_EMBEDDED_RAW8:
        eHDRMode = E_CSI_HDR_MODE_EMBEDDED_RAW8;
        break;
    case CUS_HDR_MODE_EMBEDDED_RAW10:
        eHDRMode = E_CSI_HDR_MODE_EMBEDDED_RAW10;
        break;
    case CUS_HDR_MODE_EMBEDDED_RAW12:
        eHDRMode = E_CSI_HDR_MODE_EMBEDDED_RAW12;
        break;
    case CUS_HDR_MODE_EMBEDDED_RAW16:
        eHDRMode = E_CSI_HDR_MODE_EMBEDDED_RAW16;
        break;
    default:
        return -2;
    }

    return DrvCsiSetHdrMode(idx, eHDRMode, bon_off);
}

void DrvSensorCtxInit(void)
{
    memset(g_astDrvSensorCtx, 0, sizeof(g_astDrvSensorCtx));
}

inline s32 DrvSensorHandleVer(u32 version_major, u32 version_minor)
{
    if (version_major == 2)
    {
        if (version_minor != 2)
        {
        }
        return 0;
    }
    else
        return -1;
}
EXPORT_SYMBOL(DrvSensorHandleVer);

s32 DrvSensorIFVer(u32 version_major, u32 version_minor)
{
    if (version_major == 2)
    {
        if (version_minor != 1)
        {
        }
        return 0;
    }
    else
        return -1;
}
EXPORT_SYMBOL(DrvSensorIFVer);

s32 DrvSensorI2CVer(u32 version_major, u32 version_minor)
{
    if (version_major == 1)
    {
        if (version_minor != 1)
        {
        }
        return 0;
    }
    else
        return -1;
}
EXPORT_SYMBOL(DrvSensorI2CVer);

ms_cus_sensor g_astSensorHandle[3][3];

i2c_handle_t g_astI2cHandle[3][3];

spi_handle_t g_SPIHandle[3][3];

ISensorIfAPI g_astSensorIfAPI[3][3];

s32 DrvRegisterSensorDriverEx(u32 nSNRPadID, SensorInitHandle pfnSensorInitHandle, void *pPrivateData)
{
    ms_cus_sensor *pSensor;
    u32 nOffset = 0;

    if (nSNRPadID >= 3)
        return -1;

    if (g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nOffset])
        return -1;

    g_astDrvSensorCtx[nSNRPadID].SensorInitCallback[nOffset] = pfnSensorInitHandle;
    pSensor = &g_astSensorHandle[nOffset][nSNRPadID];
    memset(pSensor, 0, sizeof(ms_cus_sensor));
    pSensor->i2c_bus = memset(&g_astI2cHandle[nOffset][nSNRPadID], 0, sizeof(i2c_handle_t));
    pSensor->spi_bus = memset(&g_SPIHandle[nOffset][nSNRPadID], 0, sizeof(spi_handle_t));
    pSensor->sensor_if_api = &g_astSensorIfAPI[nOffset][nSNRPadID];
    pSensor->private_data = pPrivateData;
    pSensor->sensor_if_api->MCLK = _DrvSensorSetMCLK;
    pSensor->sensor_if_api->PowerOff = _DrvSensorPdwn;
    pSensor->sensor_if_api->Reset = _DrvSensorReset;
    pSensor->sensor_if_api->SetIOPad = _DrvVifSetIoPad;
    pSensor->sensor_if_api->SetCSI_Clk = _DrvSensorSetCsiClk;
    pSensor->sensor_if_api->SetCSI_Lane = DrvCsiSetLane;
    pSensor->sensor_if_api->SetCSI_LongPacketType = DrvCsiSetLongPacket;
    pSensor->sensor_if_api->SetCSI_clk_data_skip = DrvCsiSetClkDataSkip;
    pSensor->sensor_if_api->SetCSI_hdr_mode = _DrvSensorSetHDRMode;
    pSensor->sensor_if_api->SetCSI_yuv_order_swap = DrvCsiSetYuvOrderSwap;
    pSensor->sensor_if_api->SetSkipFrame = _DrvSensorSetSkipFrame;

    g_astDrvSensorCtx[nSNRPadID].SensorInitCallback[nOffset](pSensor);
    g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nOffset] = pSensor;
    g_astDrvSensorCtx[nSNRPadID].nPlaneMode = 0;

    pSensor->i2c_bus->pdata = pSensor;
    DrvSensorI2CAttach(nSNRPadID, pSensor->i2c_bus);
    DrvSensorSPIAttach(nSNRPadID, pSensor->spi_bus);

    if (g_astDrvSensorCtx[nSNRPadID].uI2cSlaveId)
        DrvRegisterSensorI2CSlaveID(nSNRPadID, g_astDrvSensorCtx[nSNRPadID].uI2cSlaveId);
    if (g_astDrvSensorCtx[nSNRPadID].uMclK)
        DrvEX_SetMclk(nSNRPadID, g_astDrvSensorCtx[nSNRPadID].uMclK / 1000);
    if (g_astDrvSensorCtx[nSNRPadID].uLaneNum)
        DrvSensorExSetLaneNum(nSNRPadID, g_astDrvSensorCtx[nSNRPadID].uLaneNum);

    return 0;
}
EXPORT_SYMBOL(DrvRegisterSensorDriverEx);

s32 DrvRegisterSensorDriver(u32 nSNRPadID, SensorInitHandle pfnSensorInitHandle)
{
    return DrvRegisterSensorDriverEx(nSNRPadID, pfnSensorInitHandle, NULL);
}
EXPORT_SYMBOL(DrvRegisterSensorDriver);

s32 DrvRegisterPlaneDriverEx(u32 nSNRPadID, u32 nPlaneID, SensorInitHandle pfnSensorInitHandle, void *pPrivateData)
{
    ms_cus_sensor *pSensor;
    u32 nOffset = nPlaneID + 1;

    if (nSNRPadID >= 3 || nPlaneID >= 2)
        return -1;

    if (g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nOffset])
        return -1;

    g_astDrvSensorCtx[nSNRPadID].SensorInitCallback[nOffset] = pfnSensorInitHandle;
    pSensor = &g_astSensorHandle[nOffset][nSNRPadID];
    memset(pSensor, 0, sizeof(ms_cus_sensor));
    pSensor->i2c_bus = memset(&g_astI2cHandle[nOffset][nSNRPadID], 0, sizeof(i2c_handle_t));
    pSensor->spi_bus = memset(&g_SPIHandle[nOffset][nSNRPadID], 0, sizeof(spi_handle_t));
    pSensor->sensor_if_api = &g_astSensorIfAPI[nOffset][nSNRPadID];
    pSensor->sensor_if_api->MCLK = _DrvSensorSetMCLK;
    pSensor->sensor_if_api->PowerOff = _DrvSensorPdwn;
    pSensor->sensor_if_api->Reset = _DrvSensorReset;
    pSensor->sensor_if_api->SetIOPad = _DrvVifSetIoPad;
    pSensor->sensor_if_api->SetCSI_Clk = _DrvSensorSetCsiClk;
    pSensor->sensor_if_api->SetCSI_Lane = DrvCsiSetLane;
    pSensor->sensor_if_api->SetCSI_LongPacketType = DrvCsiSetLongPacket;
    pSensor->sensor_if_api->SetCSI_clk_data_skip = DrvCsiSetClkDataSkip;
    pSensor->sensor_if_api->SetCSI_hdr_mode = _DrvSensorSetHDRMode;
    pSensor->sensor_if_api->SetCSI_yuv_order_swap = DrvCsiSetYuvOrderSwap;
    pSensor->sensor_if_api->SetSkipFrame = _DrvSensorSetSkipFrame;
    pSensor->private_data = pPrivateData;

    g_astDrvSensorCtx[nSNRPadID].SensorInitCallback[nOffset](pSensor);
    g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nOffset] = pSensor;
    g_astDrvSensorCtx[nSNRPadID].nPlaneMode = 0;

    pSensor->i2c_bus->pdata = pSensor;
    DrvSensorI2CAttach(nSNRPadID, pSensor->i2c_bus);
    DrvSensorSPIAttach(nSNRPadID, pSensor->spi_bus);

    if (g_astDrvSensorCtx[nSNRPadID].uI2cSlaveId)
        DrvRegisterPlaneI2CSlaveID(nSNRPadID, nPlaneID, g_astDrvSensorCtx[nSNRPadID].uI2cSlaveId);
    if (g_astDrvSensorCtx[nSNRPadID].uHdrLaneNum)
        DrvSensorExSetHdrLaneNum(nSNRPadID, nPlaneID, g_astDrvSensorCtx[nSNRPadID].uHdrLaneNum);

    return 0;
}
EXPORT_SYMBOL(DrvRegisterPlaneDriverEx);

s32 DrvRegisterPlaneDriver(u32 nSNRPadID, u32 nPlaneID, SensorInitHandle pfnSensorInitHandle)
{
    return DrvRegisterPlaneDriverEx(nSNRPadID, nPlaneID, pfnSensorInitHandle, NULL);
}
EXPORT_SYMBOL(DrvRegisterPlaneDriver);

static u64 pre_duty;

static u64 pre_period;

static void _DrvSensorifFrameEndProc(void *pData)
{
    u64 u64ChnID = (uintptr_t)pData;

    DrvSensorAeNotify((u32)u64ChnID, E_SENSOR_FRAME_INACTIVE);
}

static void _FrameEndISR(void *pData, void *pDevId)
{
    SensorIfThreadWqAdd(&g_stSensorIfWorkPool, _DrvSensorifFrameEndProc, pData);
}

s32 DrvSensorExist(u32 nSNRPadID)
{
    if (nSNRPadID >= 3)
        return -1;

    if (g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0] || g_astDrvSensorCtx[nSNRPadID].pSensorHandle[1])
        return 0;

    return -1;
}
EXPORT_SYMBOL(DrvSensorExist);

s32 DrvSensorInit(u32 nSNRPadID)
{
    ms_cus_sensor *pSensor;
    ms_cus_vcm *pVcm;
    u32 nPlaneMode;
    u32 nPlane;
    u32 nTimtoutCnt = 0;
    SensorInfo_t tInfo;
    uintptr_t nCoreId = 0;
    DrvSensorCtx_t *pCtx;
    bool DualSnrPWM_EN;

    if (nSNRPadID >= 3)
        return -1;

    if (DrvSensorGetInfo(nSNRPadID, &tInfo) != 0)
        return -1;

    pCtx = &g_astDrvSensorCtx[nSNRPadID];

    if (tInfo.eIfBusType == E_SENSOR_SENIF_BUS_PARL)
    {
        if (nSNRPadID == 0)
            pCtx->hFrameEndCb[0] = ISPSCL_ISRCB_RegisterCallback(nCoreId, eISRCB_ID_ISPSCL_VIF0_FRAME_END, _FrameEndISR, (void *)0, (void *)nCoreId);
        else if (nSNRPadID == 1)
            pCtx->hFrameEndCb[0] = ISPSCL_ISRCB_RegisterCallback(nCoreId, eISRCB_ID_ISPSCL_VIF8_FRAME_END, _FrameEndISR, (void *)8, (void *)nCoreId);
    }
    else if (tInfo.eIfBusType == E_SENSOR_SENIF_BUS_MIPI || tInfo.eIfBusType == E_SENSOR_SENIF_BUS_LVDS)
    {
        if (nSNRPadID == 0)
        {
            pCtx->hFrameEndCb[0] = ISPSCL_ISRCB_RegisterCallback(nCoreId, eISRCB_ID_ISPSCL_VIF0_FRAME_END, _FrameEndISR, (void *)0, (void *)nCoreId);
            pCtx->hFrameEndCb[1] = ISPSCL_ISRCB_RegisterCallback(nCoreId, eISRCB_ID_ISPSCL_VIF1_FRAME_END, _FrameEndISR, (void *)1, (void *)nCoreId);
            pCtx->hFrameEndCb[2] = ISPSCL_ISRCB_RegisterCallback(nCoreId, eISRCB_ID_ISPSCL_VIF2_FRAME_END, _FrameEndISR, (void *)2, (void *)nCoreId);
            pCtx->hFrameEndCb[3] = ISPSCL_ISRCB_RegisterCallback(nCoreId, eISRCB_ID_ISPSCL_VIF3_FRAME_END, _FrameEndISR, (void *)3, (void *)nCoreId);
        }
        else if (nSNRPadID == 1)
        {
            pCtx->hFrameEndCb[0] = ISPSCL_ISRCB_RegisterCallback(nCoreId, eISRCB_ID_ISPSCL_VIF8_FRAME_END, _FrameEndISR, (void *)8, (void *)nCoreId);
            pCtx->hFrameEndCb[1] = ISPSCL_ISRCB_RegisterCallback(nCoreId, eISRCB_ID_ISPSCL_VIF9_FRAME_END, _FrameEndISR, (void *)9, (void *)nCoreId);
            pCtx->hFrameEndCb[2] = ISPSCL_ISRCB_RegisterCallback(nCoreId, eISRCB_ID_ISPSCL_VIF10_FRAME_END, _FrameEndISR, (void *)10, (void *)nCoreId);
            pCtx->hFrameEndCb[3] = ISPSCL_ISRCB_RegisterCallback(nCoreId, eISRCB_ID_ISPSCL_VIF11_FRAME_END, _FrameEndISR, (void *)11, (void *)nCoreId);
        }
        else if (nSNRPadID == 2)
        {
            pCtx->hFrameEndCb[0] = ISPSCL_ISRCB_RegisterCallback(nCoreId, eISRCB_ID_ISPSCL_VIF4_FRAME_END, _FrameEndISR, (void *)4, (void *)nCoreId);
            pCtx->hFrameEndCb[1] = ISPSCL_ISRCB_RegisterCallback(nCoreId, eISRCB_ID_ISPSCL_VIF5_FRAME_END, _FrameEndISR, (void *)5, (void *)nCoreId);
            pCtx->hFrameEndCb[2] = ISPSCL_ISRCB_RegisterCallback(nCoreId, eISRCB_ID_ISPSCL_VIF6_FRAME_END, _FrameEndISR, (void *)6, (void *)nCoreId);
            pCtx->hFrameEndCb[3] = ISPSCL_ISRCB_RegisterCallback(nCoreId, eISRCB_ID_ISPSCL_VIF7_FRAME_END, _FrameEndISR, (void *)7, (void *)nCoreId);
        }
    }

    DrvVifDualSnrRTEnablePwm(&DualSnrPWM_EN);
    if (DualSnrPWM_EN)
    {
        u32 SNRPadID0, SNRPadID1;
        u32 BaseClock, HiDuty, LoDuty;

        DrvVifDualSnrRTGetPad(&SNRPadID0, &SNRPadID1);
        DrvVifDualSnrRTConfigPwm(&BaseClock, &HiDuty, &LoDuty);
        if (SNRPadID0 == nSNRPadID)
        {
            u32 PwmPin;
            VIFCamPwmState_t tCamPwmState;

            DrvVifDualSnrRTGetPwmPin(&PwmPin);
            tCamPwmState.period = 1000000000 / BaseClock;
            tCamPwmState.duty = tCamPwmState.period / 2;
            tCamPwmState.enabled = 1;
            tCamPwmState.polarity = 0;
            DrvSensorPWMConfig(PwmPin, &tCamPwmState);
        }
    }

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;

    while (DrvSensorIsEarlyInitEnabled(nSNRPadID) == -1)
    {
        EarlyInitSensorInfo_t tSnrInfo;

        DrvSensorGetEarlyInitInfo(nSNRPadID, &tSnrInfo);

        if (nTimtoutCnt > tSnrInfo.u32TimeoutMs)
        {
            DrvSensorStopEarlyInit(nSNRPadID);
            DrvSensorClearEarlyInitStatus(nSNRPadID);
            break;
        }
        nTimtoutCnt++;
        CamOsMsSleep(1);
    }

    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < 2; nPlane++)
        {
            pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor)
            {
                CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                if (pSensor->pCus_sensor_poweron)
                    pSensor->pCus_sensor_poweron(pSensor, nSNRPadID);

                if (!DrvSensorIsEarlyInitEnabled(nSNRPadID))
                {
                    if (pSensor->pCus_sensor_init)
                    {
                        if (pSensor->pCus_sensor_init(pSensor) < 0)
                        {
                            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                            return -1;
                        }
                    }
                }
                else
                    DrvSensorClearEarlyInitStatus(nSNRPadID);

                if (pSensor->pCus_sensor_post_init)
                    pSensor->pCus_sensor_post_init(pSensor, nSNRPadID);
                CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            }
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor)
        {
            CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            if (pSensor->pCus_sensor_poweron)
                pSensor->pCus_sensor_poweron(pSensor, nSNRPadID);

            if (!DrvSensorIsEarlyInitEnabled(nSNRPadID))
            {
                if (pSensor->pCus_sensor_init)
                {
                    if (pSensor->pCus_sensor_init(pSensor) < 0)
                    {
                        CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                        return -1;
                    }
                }
            }
            else
                DrvSensorClearEarlyInitStatus(nSNRPadID);

            if (pSensor->pCus_sensor_post_init)
                pSensor->pCus_sensor_post_init(pSensor, nSNRPadID);
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        }
    }

    pVcm = g_astDrvSensorCtx[nSNRPadID].pVcmHandle;
    if (pVcm)
    {
        if (pVcm->pCus_vcm_PowerOn)
            pVcm->pCus_vcm_PowerOn(pVcm, nSNRPadID);

        if (pVcm->pCus_vcm_Init)
            pVcm->pCus_vcm_Init(pVcm);
    }

    if (DrvSensorGetInfo(nSNRPadID, &tInfo) != 0)
        return -1;

    if (tInfo.eIfBusType == E_SENSOR_SENIF_BUS_PARL || tInfo.eIfBusType == E_SENSOR_SENIF_BUS_MIPI || tInfo.eIfBusType == E_SENSOR_SENIF_BUS_LVDS)
        DrvSensorMonitor(nSNRPadID, 1);

    return 0;
}
EXPORT_SYMBOL(DrvSensorInit);

s32 DrvSensorDeInit(u32 nSNRPadID)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;
    u32 nSubCh;
    bool DualSnrPWM_EN;

    if (nSNRPadID >= 3)
        return -1;

    DrvSensorMonitor(nSNRPadID, 0);

    DrvVifDualSnrRTEnablePwm(&DualSnrPWM_EN);
    if (DualSnrPWM_EN)
    {
        u32 PwmPin;
        VIFCamPwmState_t tCamPwmState;

        DrvVifDualSnrRTGetPwmPin(&PwmPin);
        tCamPwmState.duty = 1;
        tCamPwmState.period = 2;
        tCamPwmState.enabled = 0;
        tCamPwmState.polarity = 0;
        DrvSensorPWMConfig(PwmPin, &tCamPwmState);
        pre_duty = 0;
        pre_period = 0;
    }

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;

    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < 2; nPlane++)
        {
            pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];

            if (pSensor)
                if (pSensor->pCus_sensor_poweroff)
                    pSensor->pCus_sensor_poweroff(pSensor, nSNRPadID);
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor)
            if (pSensor->pCus_sensor_poweroff)
                pSensor->pCus_sensor_poweroff(pSensor, nSNRPadID);
    }

    for (nSubCh = 0; nSubCh < 4; nSubCh++)
    {
        DrvSensorCtx_t *pCtx = &g_astDrvSensorCtx[nSNRPadID];

        if (pCtx->hFrameEndCb[nSubCh])
        {
            ISPSCL_ISRCB_UnRegisterCallback(pCtx->hFrameEndCb[nSubCh]);
            pCtx->hFrameEndCb[nSubCh] = NULL;
        }
    }

    return 0;
}
EXPORT_SYMBOL(DrvSensorDeInit);

inline s32 DrvSensorSetPlaneMode(u32 nSNRPadID, u32 nEnable)
{
    if (nSNRPadID >= 3)
        return -1;

    g_astDrvSensorCtx[nSNRPadID].nPlaneMode = nEnable;

    return 0;
}

s32 DrvSensorGetPlaneMode(u32 nSNRPadID, u32 *nPlaneMode)
{
    if (nSNRPadID >= 3)
        return -1;

    *nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;

    return 0;
}
EXPORT_SYMBOL(DrvSensorGetPlaneMode);

s32 DrvSensorGetPlaneInfo(u32 nSNRPadID, u32 nPlaneID, SensorPlaneInfo_t *pInfo)
{
    ms_cus_sensor *pSensor;
    cus_camsensor_res *pSnrRes;
    u32 nOffset;
    u32 nPlaneMode;
    s32 ret = 0;

    if (nSNRPadID >= 3)
        return -1;

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    nOffset = nPlaneMode ? nPlaneID + 1 : 0;

    pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nOffset];
    if (!pSensor)
        return -2;

    strcpy(pInfo->aModelID, pSensor->model_id);
    pInfo->nSNRPadID = nSNRPadID;
    pSnrRes = &pSensor->video_res_supported.res[pSensor->video_res_supported.ulcur_res];
    pInfo->nWidth = pSnrRes->width;
    pInfo->nHeight = pSnrRes->height;
    pInfo->nMaxFps = pSnrRes->max_fps;
    pInfo->nMinFps = pSnrRes->min_fps;
    pInfo->nCropStartX = pSnrRes->crop_start_x;
    pInfo->nCropStartY = pSnrRes->crop_start_y;

    switch (pSensor->bayer_id)
    {
    case CUS_BAYER_RG:
        pInfo->eBayerID = E_SENSOR_BAYER_RG;
        break;
    case CUS_BAYER_GR:
        pInfo->eBayerID = E_SENSOR_BAYER_GR;
        break;
    case CUS_BAYER_BG:
        pInfo->eBayerID = E_SENSOR_BAYER_BG;
        break;
    case CUS_BAYER_GB:
        pInfo->eBayerID = E_SENSOR_BAYER_GB;
        break;
    default:
        break;
    }

    switch (pSensor->RGBIR_id)
    {
    case CUS_RGBIR_NONE:
        pInfo->eRGBIRID = E_SENSOR_RGBIR_NONE;
        break;
    case CUS_RGBIR_R0:
        pInfo->eRGBIRID = E_SENSOR_RGBIR_R0;
        break;
    case CUS_RGBIR_G0:
        pInfo->eRGBIRID = E_SENSOR_RGBIR_G0;
        break;
    case CUS_RGBIR_B0:
        pInfo->eRGBIRID = E_SENSOR_RGBIR_B0;
        break;
    case CUS_RGBIR_G1:
        pInfo->eRGBIRID = E_SENSOR_RGBIR_G1;
        break;
    case CUS_RGBIR_G2:
        pInfo->eRGBIRID = E_SENSOR_RGBIR_G2;
        break;
    case CUS_RGBIR_I0:
        pInfo->eRGBIRID = E_SENSOR_RGBIR_I0;
        break;
    case CUS_RGBIR_G3:
        pInfo->eRGBIRID = E_SENSOR_RGBIR_G3;
        break;
    case CUS_RGBIR_I1:
        pInfo->eRGBIRID = E_SENSOR_RGBIR_I1;
        break;
    default:
        break;
    }

    switch (pSensor->data_prec)
    {
    case CUS_DATAPRECISION_8:
        pInfo->eDataPrec = E_SENSOR_FMT_RGB_BAYER8;
        break;
    case CUS_DATAPRECISION_10:
        pInfo->eDataPrec = E_SENSOR_FMT_RGB_BAYER10;
        break;
    case CUS_DATAPRECISION_16:
        pInfo->eDataPrec = E_SENSOR_FMT_RGB_BAYER16;
        break;
    case CUS_DATAPRECISION_12:
        pInfo->eDataPrec = E_SENSOR_FMT_RGB_BAYER12;
        break;
    case CUS_DATAPRECISION_14:
        pInfo->eDataPrec = E_SENSOR_FMT_RGB_BAYER14;
        break;
    default:
        break;
    }

    if (pSensor->sif_bus == CUS_SENIF_BUS_MIPI)
    {
        switch (pSensor->interface_attr.attr_mipi.mipi_yuv_order)
        {
        case 0:
            pInfo->eYuvOder = E_SENSOR_YUV_ORDER_UYVY;
            break;
        case 1:
            pInfo->eYuvOder = E_SENSOR_YUV_ORDER_YUYV;
            break;
        default:
            pInfo->eYuvOder = E_SENSOR_YUV_ORDER_YUYV;
            break;
        }
        pInfo->u8RgbOrYuv = pSensor->interface_attr.attr_mipi.mipi_data_format;
        pInfo->nVCNum = pSensor->interface_attr.attr_mipi.mipi_hdr_virtual_channel_num;
    }
    else
    {
        if (pSensor->sif_bus == CUS_SENIF_BUS_PARL)
        {
            pInfo->nVCNum = 0;
            if (pInfo->eBayerID <= E_SENSOR_BAYER_GB)
                pInfo->u8RgbOrYuv = 1;
            else
                pInfo->u8RgbOrYuv = 0;
        }
        else
        {
            pInfo->nVCNum = 0;
            pInfo->u8RgbOrYuv = 0;
        }
        pInfo->eYuvOder = E_SENSOR_YUV_ORDER_UYVY;
    }

    pInfo->nAEGainDelay = pSensor->ae_gain_delay;
    pInfo->nAEShutterDelay = pSensor->ae_shutter_delay;
    pInfo->nAEGainCtrlNum = pSensor->ae_gain_ctrl_num;
    pInfo->nAEShutterCtrlNum = pSensor->ae_shutter_ctrl_num;

    if (pSensor->pCus_sensor_GetAEUSecs)
        pSensor->pCus_sensor_GetAEUSecs(pSensor, &pInfo->u32ShutterUs);
    else
    {
        pInfo->u32ShutterUs = 0;
        ret = -2;
    }

    if (pSensor->pCus_sensor_GetAEGain)
        pSensor->pCus_sensor_GetAEGain(pSensor, &pInfo->u32SensorGainX1024);
    else
    {
        pInfo->u32SensorGainX1024 = 1024;
        ret = -2;
    }

    pInfo->u32CompGain = 1024;

    g_astDrvSensorCtx[nSNRPadID].DuaSnrRT_FPS = pSnrRes->max_fps;
    g_astDrvSensorCtx[nSNRPadID].DuaSnrRT_RowTime = pSnrRes->nRowTime;

    return ret;
}
EXPORT_SYMBOL(DrvSensorGetPlaneInfo);

s32 DrvSensorGetPlaneInfoByChn(u32 nChn, SensorPlaneInfo_t *pInfo)
{
    u8 nPlaneID;
    u8 nSNRPadID;
    u8 nDevID;

    nDevID = DrvVifChnId2DevId(nChn);
    DrvVifGetDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlaneID);

    return DrvSensorGetPlaneInfo(nSNRPadID, nPlaneID, pInfo);
}
EXPORT_SYMBOL(DrvSensorGetPlaneInfoByChn);

s32 DrvSensorRelease(u32 nSNRPadID)
{
    u32 i;
    u32 nOffset;

    if (nSNRPadID >= 3)
        return -1;

    if (g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0])
    {
        g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0]->i2c_bus = NULL;
        g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0] = NULL;
        g_astDrvSensorCtx[nSNRPadID].SensorInitCallback[0] = NULL;
    }

    for (i = 0; i < 2; i++)
    {
        nOffset = i + 1;
        if (g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nOffset])
        {
            g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nOffset]->i2c_bus = NULL;
            g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nOffset] = NULL;
            g_astDrvSensorCtx[nSNRPadID].SensorInitCallback[nOffset] = NULL;
        }
    }

    g_astDrvSensorCtx[nSNRPadID].nPlaneMode = 0;

    return 0;
}
EXPORT_SYMBOL(DrvSensorRelease);

u32 DrvSensorTryShutter(u32 nChn, u32 us)
{
    ms_cus_sensor *pSensor;
    u8 nPlane;
    u8 nSNRPadID;
    u32 nPlaneMode;
    u32 nActualShutter = us;
    u8 nDevID;

    nDevID = DrvVifChnId2DevId(nChn);
    DrvVifGetDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    if (nSNRPadID >= 3)
        return -1;

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
    else
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];

    if (pSensor && pSensor->pCus_sensor_TryAEShutter)
    {
        CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        nActualShutter = pSensor->pCus_sensor_TryAEShutter(pSensor, us);
        CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
    }

    return nActualShutter;
}
EXPORT_SYMBOL(DrvSensorTryShutter);

s32 DrvSensorSetUs(u32 nChn, u32 us)
{
    ms_cus_sensor *pSensor;
    u8 nPlane;
    u8 nSNRPadID;
    u32 nPlaneMode;
    u8 nDevID;
    bool DualSnrPWM_EN;

    nDevID = DrvVifChnId2DevId(nChn);
    DrvVifGetDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    if (nSNRPadID >= 3)
        return -1;

    g_astDrvSensorCtx[nSNRPadID].nShutter = us;

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
    else
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];

    if (pSensor && pSensor->pCus_sensor_SetAEUSecs)
    {
        CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        if (pSensor->pCus_sensor_SetAEUSecs(pSensor, us) != 0)
        {
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            return -1;
        }
        CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
    }

    DrvVifDualSnrRTEnablePwm(&DualSnrPWM_EN);
    if (DualSnrPWM_EN)
        g_astDrvSensorCtx[nSNRPadID].DuaSnrRT_CurVTS = pSensor->CurTotalVertLine;

    return 0;
}
EXPORT_SYMBOL(DrvSensorSetUs);

s32 DrvSensorGetUs(u32 nChn, u32 *us)
{
    ms_cus_sensor *pSensor;
    u8 nPlane;
    u8 nSNRPadID;
    u32 nPlaneMode;
    u32 nUs = 0;
    u8 nDevID;

    nDevID = DrvVifChnId2DevId(nChn);
    DrvVifGetDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    if (nSNRPadID >= 3)
        return -1;

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
    else
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];

    if (pSensor && pSensor->pCus_sensor_GetAEUSecs)
    {
        CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        if (pSensor->pCus_sensor_GetAEUSecs(pSensor, &nUs) != 0)
        {
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            return -1;
        }
        CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
    }

    *us = nUs;

    return 0;
}
EXPORT_SYMBOL(DrvSensorGetUs);

s32 DrvSensorSetGain(u32 nChn, u32 gain)
{
    ms_cus_sensor *pSensor;
    u8 nPlane;
    u8 nSNRPadID;
    u32 nPlaneMode;
    u8 nDevID;

    nDevID = DrvVifChnId2DevId(nChn);
    DrvVifGetDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    if (nSNRPadID >= 3)
        return -1;

    g_astDrvSensorCtx[nSNRPadID].nGain = gain;

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
    else
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];

    if (pSensor && pSensor->pCus_sensor_SetAEGain)
    {
        CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        if (pSensor->pCus_sensor_SetAEGain(pSensor, gain) != 0)
        {
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            return -1;
        }
        CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
    }

    return 0;
}
EXPORT_SYMBOL(DrvSensorSetGain);

u32 DrvSensorTryGain(u32 nChn, u32 gain)
{
    ms_cus_sensor *pSensor;
    u8 nPlane;
    u8 nSNRPadID;
    u32 nPlaneMode;
    u32 nActualGain = gain;
    u8 nDevID;

    nDevID = DrvVifChnId2DevId(nChn);
    DrvVifGetDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    if (nSNRPadID >= 3)
        return -1;

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
    else
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];

    if (pSensor && pSensor->pCus_sensor_TryAEGain)
    {
        CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        nActualGain = pSensor->pCus_sensor_TryAEGain(pSensor, gain);
        CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
    }

    return nActualGain;
}
EXPORT_SYMBOL(DrvSensorTryGain);

s32 DrvSensorGetGain(u32 nChn, u32 *gain)
{
    ms_cus_sensor *pSensor;
    u8 nPlane;
    u8 nSNRPadID;
    u32 nPlaneMode;
    u32 nGain = 1024;
    u8 nDevID;

    nDevID = DrvVifChnId2DevId(nChn);
    DrvVifGetDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    if (nSNRPadID >= 3)
        return -1;

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
    else
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];

    if (!pSensor)
        return -1;

    if (!pSensor->pCus_sensor_GetAEGain)
        return -2;

    CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
    if (pSensor->pCus_sensor_GetAEGain(pSensor, &nGain) != 0)
    {
        CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        return -1;
    }
    CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);

    *gain = nGain;

    return 0;
}
EXPORT_SYMBOL(DrvSensorGetGain);

s32 DrvSensorSetOrien(u32 nSNRPadID, SensorOrit_e eOrit)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;

    if (nSNRPadID >= 3)
        return -1;

    if (eOrit == E_SENSOR_ORIT_M1F0 || eOrit == E_SENSOR_ORIT_M0F1 || eOrit == E_SENSOR_ORIT_M1F1)
        g_astDrvSensorCtx[nSNRPadID].nOrien = eOrit;
    else
        g_astDrvSensorCtx[nSNRPadID].nOrien = 0;

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < 2; nPlane++)
        {
            pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_SetOrien)
            {
                CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                if (pSensor->pCus_sensor_SetOrien(pSensor, (CUS_CAMSENSOR_ORIT)eOrit) != 0)
                {
                    CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                    return -1;
                }
                CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            }
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_SetOrien)
        {
            CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            if (pSensor->pCus_sensor_SetOrien(pSensor, (CUS_CAMSENSOR_ORIT)eOrit) != 0)
            {
                CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                return -1;
            }
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        }
    }

    return 0;
}
EXPORT_SYMBOL(DrvSensorSetOrien);

s32 DrvSensorGetOrien(u32 nSNRPadID, SensorOrit_e *eOrit)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;
    CUS_CAMSENSOR_ORIT orit = CUS_ORIT_M0F0;
    int ret = 0;

    if (nSNRPadID >= 3)
        return -1;

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < 2; nPlane++)
        {
            pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_GetOrien)
            {
                ret = pSensor->pCus_sensor_GetOrien(pSensor, &orit);
                break;
            }
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_GetOrien)
            ret = pSensor->pCus_sensor_GetOrien(pSensor, &orit);
    }

    if (ret != 0)
        return -1;

    *eOrit = (SensorOrit_e)orit;

    return 0;
}
EXPORT_SYMBOL(DrvSensorGetOrien);

inline s32 DrvSensorSetFPS(u32 nSNRPadID, u32 fps)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;
    bool DualSnrPWM_EN;

    if (nSNRPadID >= 3)
        return -1;

    DrvVifDualSnrRTEnablePwm(&DualSnrPWM_EN);
    if (DualSnrPWM_EN)
        g_astDrvSensorCtx[nSNRPadID].DuaSnrRT_FPS = fps;

    g_astDrvSensorCtx[nSNRPadID].nFps = fps;

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < 2; nPlane++)
        {
            pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_SetFPS)
            {
                CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                if (pSensor->pCus_sensor_SetFPS(pSensor, fps) != 0)
                {
                    CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                    return -1;
                }
                CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            }
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_SetFPS)
        {
            CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            if (pSensor->pCus_sensor_SetFPS(pSensor, fps) != 0)
            {
                CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                return -1;
            }
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        }
    }

    return 0;
}
EXPORT_SYMBOL(DrvSensorSetFPS);

inline s32 DrvSensorGetFPS(u32 nSNRPadID, u32 *fps)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;

    if (nSNRPadID >= 3)
        return -1;

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;

    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < 2; nPlane++)
        {
            pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_GetFPS)
            {
                *fps = pSensor->pCus_sensor_GetFPS(pSensor);
                break;
            }
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_GetFPS)
            *fps = pSensor->pCus_sensor_GetFPS(pSensor);
    }

    return 0;
}
EXPORT_SYMBOL(DrvSensorGetFPS);

s32 DrvSensorSwitchId(u32 nSNRPadID, u32 SensorId)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;

    if (nSNRPadID >= 3)
        return -1;

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < 2; nPlane++)
        {
            pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_SwitchgSensorId)
            {
                CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                if (pSensor->pCus_sensor_SwitchgSensorId(pSensor, SensorId) != 0)
                {
                    CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                    return -1;
                }
                CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            }
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_SwitchgSensorId)
        {
            CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            if (pSensor->pCus_sensor_SwitchgSensorId(pSensor, SensorId) != 0)
            {
                CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                return -1;
            }
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        }
    }

    return 0;
}

s32 DrvSensorGetCurSwitchId(u32 nSNRPadID, u32 *pu32SensorId)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;

    if (nSNRPadID >= 3)
        return -1;

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < 2; nPlane++)
        {
            pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_GetCurSwtichSensorId)
            {
                CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                if (pSensor->pCus_sensor_GetCurSwtichSensorId(pSensor, pu32SensorId) != 0)
                {
                    CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                    return -1;
                }
                CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            }
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_GetCurSwtichSensorId)
        {
            CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            if (pSensor->pCus_sensor_GetCurSwtichSensorId(pSensor, pu32SensorId) != 0)
            {
                CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                return -1;
            }
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        }
    }

    return 0;
}

s32 DrvSensorAeNotify(u32 nChn, SensorNotifyType_e eStage)
{
    ms_cus_sensor *pSensor;
    u8 nPlane;
    u8 nSNRPadID;
    u32 nPlaneMode;
    u8 nDevID;
    bool DualSnrPWM_EN;

    nDevID = DrvVifChnId2DevId(nChn);
    DrvVifGetDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    if (nSNRPadID >= 3)
        return -1;

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
    else
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];

    if (pSensor)
        pSensor->snr_pad_group = nSNRPadID;

    DrvVifDualSnrRTEnablePwm(&DualSnrPWM_EN);
    if (DualSnrPWM_EN)
    {
        u32 SNRPad0, SNRPad1;

        DrvVifDualSnrRTGetPad(&SNRPad0, &SNRPad1);
        if (nSNRPadID == SNRPad1 && eStage == E_SENSOR_FRAME_INACTIVE)
        {
            u32 PwmPin;
            u64 u64DuaSnrTotalUs;
            u64 u64S0TotalUs = g_astDrvSensorCtx[SNRPad0].DuaSnrRT_RowTime * g_astDrvSensorCtx[SNRPad0].DuaSnrRT_CurVTS;
            u64 u64S1TotalUs = g_astDrvSensorCtx[nSNRPadID].DuaSnrRT_RowTime * g_astDrvSensorCtx[nSNRPadID].DuaSnrRT_CurVTS;
            u64 u64PWMPeriod;
            VIFCamPwmState_t tCamPwmState;

            if (u64S0TotalUs == 0 || u64S1TotalUs == 0)
                return 0;

            DrvVifDualSnrRTGetPwmPin(&PwmPin);
            u64PWMPeriod = 1000000000 / g_astDrvSensorCtx[nSNRPadID].DuaSnrRT_FPS;
            u64DuaSnrTotalUs = u64S0TotalUs + u64S1TotalUs;
            if (u64DuaSnrTotalUs > u64PWMPeriod)
                u64PWMPeriod = (u64S0TotalUs >= u64S1TotalUs) ? u64S0TotalUs : u64S1TotalUs;

            tCamPwmState.period = u64PWMPeriod;
            tCamPwmState.duty = u64PWMPeriod >> 1;
            if (pre_duty != tCamPwmState.duty || pre_period != tCamPwmState.period)
            {
                pre_duty = tCamPwmState.duty;
                pre_period = tCamPwmState.period;
                tCamPwmState.enabled = 1;
                tCamPwmState.polarity = 0;
                DrvSensorPWMConfig(PwmPin, &tCamPwmState);
                if (pSensor)
                    pSensor->bChangeVTS = 1;
                g_astDrvSensorCtx[SNRPad0].DuaSnrRT_VTSChange = 1;
            }
        }
    }

    if (pSensor && pSensor->pCus_sensor_AEStatusNotify)
    {
        if (DualSnrPWM_EN)
        {
            u32 SNRPad0, SNRPad1;

            DrvVifDualSnrRTGetPad(&SNRPad0, &SNRPad1);
            if (nSNRPadID == SNRPad0 && g_astDrvSensorCtx[nSNRPadID].DuaSnrRT_VTSChange)
            {
                pSensor->bChangeVTS = 1;
                g_astDrvSensorCtx[nSNRPadID].DuaSnrRT_VTSChange = 0;
            }
        }

        CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        if (pSensor->pCus_sensor_AEStatusNotify(pSensor, (CUS_CAMSENSOR_AE_STATUS_NOTIFY)eStage) < 0)
        {
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            return -1;
        }
        CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
    }

    return 0;
}
EXPORT_SYMBOL(DrvSensorAeNotify);

s32 DrvSensorGetAEMinMaxGain(u32 nChn, u32 *min, u32 *max)
{
    ms_cus_sensor *pSensor;
    u32 nMax = 0;
    u32 nMin = 0;
    u8 nPlane;
    u8 nSNRPadID;
    u32 nPlaneMode;
    u8 nDevID;

    nDevID = DrvVifChnId2DevId(nChn);
    DrvVifGetDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    if (nSNRPadID >= 3)
        return -1;

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        if (nPlane >= 2)
            return -1;
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
    }
    else
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];

    if (pSensor && pSensor->pCus_sensor_GetAEMinMaxGain)
    {
        if (pSensor->pCus_sensor_GetAEMinMaxGain(pSensor, &nMin, &nMax) != 0)
            return -1;
    }

    *min = nMin;
    *max = nMax;

    return 0;
}
EXPORT_SYMBOL(DrvSensorGetAEMinMaxGain);

s32 DrvSensorGetShutterInfo(u32 nChn, SensorShutterInfo_t *info)
{
    ms_cus_sensor *pSensor;
    CUS_SHUTTER_INFO stCusInfo;
    u8 nPlane;
    u8 nSNRPadID;
    u32 nPlaneMode;
    u8 nDevID;

    nDevID = DrvVifChnId2DevId(nChn);
    DrvVifGetDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);
    CamOsPrintf("[%s]nDevID %d, nSNRPadID %d, nPlane %d\n", __FUNCTION__, nDevID, nSNRPadID, nPlane);

    if (nSNRPadID >= 3)
    {
        CamOsPrintf("[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    memset(&stCusInfo, 0, sizeof(stCusInfo));

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        if (nPlane >= 2)
            return -1;
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
    }
    else
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];

    if (pSensor && pSensor->pCus_sensor_GetShutterInfo)
    {
        if (pSensor->pCus_sensor_GetShutterInfo(pSensor, &stCusInfo) != 0)
            return -1;
    }

    info->length = stCusInfo.length;
    info->max = stCusInfo.max;
    info->min = stCusInfo.min;
    info->step = stCusInfo.step;

    return 0;
}
EXPORT_SYMBOL(DrvSensorGetShutterInfo);

s32 DrvSensorGetInfo(u32 nSNRPadID, SensorInfo_t *pInfo)
{
    ms_cus_sensor *pSensor = NULL;
    u32 nOffset;
    u32 i;

    if (nSNRPadID >= 3)
        return -1;

    for (nOffset = 0; nOffset < 3; nOffset++)
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nOffset];
        if (pSensor)
            break;
    }

    if (!pSensor)
        return -1;

    switch (pSensor->sif_bus)
    {
    case CUS_SENIF_BUS_PARL:
        pInfo->eIfBusType = E_SENSOR_SENIF_BUS_PARL;
        break;
    case CUS_SENIF_BUS_MIPI:
        pInfo->eIfBusType = E_SENSOR_SENIF_BUS_MIPI;
        pInfo->uIfAttr.attr_mipi.mipi_lane_num = pSensor->interface_attr.attr_mipi.mipi_lane_num;
        pInfo->uIfAttr.attr_mipi.mipi_data_format = pSensor->interface_attr.attr_mipi.mipi_data_format;
        pInfo->uIfAttr.attr_mipi.mipi_yuv_order = pSensor->interface_attr.attr_mipi.mipi_yuv_order;
        pInfo->uIfAttr.attr_mipi.mipi_hsync_mode = pSensor->interface_attr.attr_mipi.mipi_hsync_mode;
        pInfo->uIfAttr.attr_mipi.mipi_sampling_delay = pSensor->interface_attr.attr_mipi.mipi_sampling_delay;
        break;
    case CUS_SENIF_BUS_BT601:
        pInfo->eIfBusType = E_SENSOR_SENIF_BUS_BT601;
        break;
    case CUS_SENIF_BUS_BT656:
        pInfo->eIfBusType = E_SENSOR_SENIF_BUS_BT656;
        pInfo->uIfAttr.attr_bt656.bt656_clkedge = (SensorBT656_ClkEdge_e)pSensor->interface_attr.attr_bt656.bt656_clkedge;
        break;
    case CUS_SENIF_BUS_BT1120:
        pInfo->eIfBusType = E_SENSOR_SENIF_BUS_BT1120;
        pInfo->uIfAttr.attr_bt656.bt656_clkedge = (SensorBT656_ClkEdge_e)pSensor->interface_attr.attr_bt656.bt656_clkedge;
        break;
    default:
        break;
    }

    if (g_astDrvSensorCtx[nSNRPadID].pSensorHandle[1])
        pInfo->eHDRSupport = (SensorHDRMode_e)g_astDrvSensorCtx[nSNRPadID].pSensorHandle[1]->interface_attr.attr_mipi.mipi_hdr_mode;
    else
        pInfo->eHDRSupport = E_SENSOR_HDR_MODE_NONE;

    pInfo->nPlaneCount = 0;
    for (i = 0; i < 2; i++)
    {
        if (!g_astDrvSensorCtx[nSNRPadID].pSensorHandle[i + 1])
            break;
        pInfo->nPlaneCount++;
    }

    return 0;
}
EXPORT_SYMBOL(DrvSensorGetInfo);

inline s32 DrvSensorSetRes(u32 nSNRPadID, u32 res_idx)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;

    if (nSNRPadID >= 3)
        return -1;

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < 2; nPlane++)
        {
            pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_SetVideoRes)
            {
                if (pSensor->pCus_sensor_SetVideoRes(pSensor, res_idx) != 0)
                    return -1;
            }
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_SetVideoRes)
        {
            if (pSensor->pCus_sensor_SetVideoRes(pSensor, res_idx) != 0)
                return -1;
        }
    }

    return 0;
}

s32 DrvSensorQueryResCount(u32 nSNRPadID, u32 *count)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;
    u32 nCount = 0;
    int ret = 0;

    if (nSNRPadID >= 3)
        return -1;

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < 2; nPlane++)
        {
            pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_GetVideoResNum)
            {
                ret = pSensor->pCus_sensor_GetVideoResNum(pSensor, &nCount);
                break;
            }
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_GetVideoResNum)
            ret = pSensor->pCus_sensor_GetVideoResNum(pSensor, &nCount);
    }

    if (ret != 0)
        return -1;

    *count = nCount;

    return 0;
}

s32 DrvSensorGetRes(u32 nSNRPadID, u32 res_idx, SensorCamRes_t *res)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;
    cus_camsensor_res *nRes = NULL;
    int ret = 0;

    if (nSNRPadID >= 3)
        return -1;

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < 2; nPlane++)
        {
            pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_GetVideoRes)
            {
                ret = pSensor->pCus_sensor_GetVideoRes(pSensor, res_idx, &nRes);
                break;
            }
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_GetVideoRes)
            ret = pSensor->pCus_sensor_GetVideoRes(pSensor, res_idx, &nRes);
    }

    if (ret != 0)
        return -1;

    if (!nRes)
        return -1;

    res->width = nRes->width;
    res->height = nRes->height;
    res->max_fps = nRes->max_fps;
    res->min_fps = nRes->min_fps;
    res->crop_start_x = nRes->crop_start_x;
    res->crop_start_y = nRes->crop_start_y;
    res->nOutputWidth = nRes->nOutputWidth;
    res->nOutputHeight = nRes->nOutputHeight;
    strcpy(res->strResDesc, nRes->strResDesc);
    res->nMinFrameLengthLine = nRes->nMinFrameLengthLine;
    res->nRowTime = nRes->nRowTime;

    return 0;
}

s32 DrvSensorGetCurRes(u32 nSNRPadID, u32 *cur_idx, SensorCamRes_t *res)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;
    u32 nIdx = 0;
    cus_camsensor_res *nRes = NULL;
    int ret = 0;

    if (nSNRPadID >= 3)
        return -1;

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < 2; nPlane++)
        {
            pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_GetCurVideoRes)
            {
                ret = pSensor->pCus_sensor_GetCurVideoRes(pSensor, &nIdx, &nRes);
                break;
            }
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_GetCurVideoRes)
            ret = pSensor->pCus_sensor_GetCurVideoRes(pSensor, &nIdx, &nRes);
    }

    if (ret != 0)
        return -1;

    if (!nRes)
        return -1;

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
    res->nMinFrameLengthLine = nRes->nMinFrameLengthLine;
    res->nRowTime = nRes->nRowTime;

    return 0;
}

s32 DrvSensorCustFunction(u32 nSNRPadID, u32 nCmdID, void *pParam)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;

    if (nSNRPadID >= 3)
        return -1;

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < 2; nPlane++)
        {
            pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_CustDefineFunction)
            {
                if (pSensor->pCus_sensor_CustDefineFunction(pSensor, nCmdID, pParam) != 0)
                    return -1;
            }
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_CustDefineFunction)
        {
            if (pSensor->pCus_sensor_CustDefineFunction(pSensor, nCmdID, pParam) != 0)
                return -1;
        }
    }

    return 0;
}

s32 DrvSensorGetAnadecSrcAttr(u32 nSNRPadID, u32 nPlaneID, SensorAnadecSrcAttr_t *psrcAttr)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    CUS_SNR_Anadec_SrcAttr_t stBt656SrcType;

    memset(&stBt656SrcType, 0, sizeof(stBt656SrcType));

    if (nSNRPadID >= 3)
        return -1;

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlaneID + 1];
    else
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];

    if (pSensor && pSensor->pCus_sensor_GetSrcAttr)
    {
        if (pSensor->pCus_sensor_GetSrcAttr(pSensor, nPlaneID, &stBt656SrcType) != 0)
            return -1;
    }

    psrcAttr->width = stBt656SrcType.width;
    psrcAttr->height = stBt656SrcType.height;
    psrcAttr->u32Fps = stBt656SrcType.u32Fps;

    switch (stBt656SrcType.eStatus)
    {
    case CUS_SNR_ANADEC_STATUS_NO_READY:
    case CUS_SNR_ANADEC_STATUS_DISCNT:
    case CUS_SNR_ANADEC_STATUS_CONNECT:
        break;
    default:
        stBt656SrcType.eStatus = CUS_SNR_ANADEC_STATUS_NUM;
        break;
    }
    psrcAttr->eStatus = (SensorAnadecStatus_e)stBt656SrcType.eStatus;

    switch (stBt656SrcType.eTransferMode)
    {
    case CUS_SNR_ANADEC_TRANSFERMODE_CVBS:
        psrcAttr->eTransferMode = E_SENSOR_ANADEC_TRANSFERMODE_CVBS;
        break;
    case CUS_SNR_ANADEC_TRANSFERMODE_CVI:
        psrcAttr->eTransferMode = E_SENSOR_ANADEC_TRANSFERMODE_CVI;
        break;
    case CUS_SNR_ANADEC_TRANSFERMODE_TVI:
        psrcAttr->eTransferMode = E_SENSOR_ANADEC_TRANSFERMODE_TVI;
        break;
    case CUS_SNR_ANADEC_TRANSFERMODE_AHD:
        psrcAttr->eTransferMode = E_SENSOR_ANADEC_TRANSFERMODE_AHD;
        break;
    default:
        psrcAttr->eTransferMode = E_SENSOR_ANADEC_TRANSFERMODE_NUM;
        break;
    }

    switch (stBt656SrcType.eFormat)
    {
    case CUS_SNR_ANADEC_FORMAT_NTSC:
        psrcAttr->eFormat = E_SENSOR_ANADEC_FORMAT_NTSC;
        break;
    case CUS_SNR_ANADEC_FORMAT_PAL:
        psrcAttr->eFormat = E_SENSOR_ANADEC_FORMAT_PAL;
        break;
    default:
        psrcAttr->eFormat = E_SENSOR_ANADEC_FORMAT_NUM;
        break;
    }

    return 0;
}

s32 DrvSensorSetAnadecSrcAttr(u32 nSNRPadID, u32 nPlaneID, SensorAnadecSrcAttr_t *psrcAttr)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    CUS_SNR_Anadec_SrcAttr_t stBt656SrcType;

    memset(&stBt656SrcType, 0, sizeof(stBt656SrcType));

    if (nSNRPadID >= 3)
        return -1;

    stBt656SrcType.width = psrcAttr->width;
    stBt656SrcType.height = psrcAttr->height;
    stBt656SrcType.u32Fps = psrcAttr->u32Fps;

    switch (psrcAttr->eTransferMode)
    {
    case E_SENSOR_ANADEC_TRANSFERMODE_CVBS:
        stBt656SrcType.eTransferMode = CUS_SNR_ANADEC_TRANSFERMODE_CVBS;
        break;
    case E_SENSOR_ANADEC_TRANSFERMODE_CVI:
        stBt656SrcType.eTransferMode = CUS_SNR_ANADEC_TRANSFERMODE_CVI;
        break;
    case E_SENSOR_ANADEC_TRANSFERMODE_TVI:
        stBt656SrcType.eTransferMode = CUS_SNR_ANADEC_TRANSFERMODE_TVI;
        break;
    case E_SENSOR_ANADEC_TRANSFERMODE_AHD:
        stBt656SrcType.eTransferMode = CUS_SNR_ANADEC_TRANSFERMODE_AHD;
        break;
    default:
        stBt656SrcType.eTransferMode = CUS_SNR_ANADEC_TRANSFERMODE_NUM;
        break;
    }

    stBt656SrcType.eFormat = (CUS_SNR_Anadec_Format_e)psrcAttr->eFormat;
    if (stBt656SrcType.eFormat != CUS_SNR_ANADEC_FORMAT_NTSC && stBt656SrcType.eFormat != CUS_SNR_ANADEC_FORMAT_PAL)
        stBt656SrcType.eFormat = CUS_SNR_ANADEC_FORMAT_NUM;

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlaneID + 1];
    else
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];

    if (pSensor && pSensor->pCus_sensor_SetSrcAttr)
    {
        if (pSensor->pCus_sensor_SetSrcAttr(pSensor, nPlaneID, &stBt656SrcType) != 0)
            return -1;
    }

    return 0;
}

s32 DrvSensorTest(void)
{
    u32 i;

    for (i = 1; i < 5000; i++)
    {
        u16 u16GainReg;
        u64 u64GainDouble;

        u64GainDouble = intlog10(i);
        u16GainReg = ((u64GainDouble * 200) >> 24) / 3;
    }

    return 0;
}

static void _DrvSensorifMonitorProc(void *pData)
{
    u64 nSNRPadID = (uintptr_t)pData;

    DrvSensorInit((u32)nSNRPadID);
}

static void _MonitorTimerCb(void *nDataAddr)
{
    DrvSensorMonitorInfo_t *tMonHnd = (DrvSensorMonitorInfo_t *)nDataAddr;
    VifIntInfo_t tVifInt;
    uintptr_t nSNRPadID;
    u8 u8GroupID, u8DevID, u8ChnID;
    u8 u8PlaneID;

    for (nSNRPadID = 0; nSNRPadID < 3; nSNRPadID++)
    {
        if (!(tMonHnd->nSensorMap & (1 << nSNRPadID)))
            continue;

        DrvVifSnrPad2GroupId(nSNRPadID, &u8GroupID, &u8PlaneID);
        if (u8GroupID == 0xff)
            continue;

        u8DevID = u8GroupID << 2;

        DrvVifDev2ChnId(u8DevID, &u8ChnID);
        if (DrvVifGetStreamMask(u8DevID))
            continue;

        DrvVifIntGet(u8ChnID, &tVifInt);
        if (tMonHnd->nMonFSCnt[nSNRPadID] == tVifInt.u32RisingCnt || tMonHnd->nMonFECnt[nSNRPadID] == tVifInt.u32LineCntHit0)
            SensorIfThreadWqAdd(&g_stSensorIfWorkPool1, _DrvSensorifMonitorProc, (void *)nSNRPadID);
        else
        {
            tMonHnd->nMonFSCnt[nSNRPadID] = tVifInt.u32RisingCnt;
            tMonHnd->nMonFECnt[nSNRPadID] = tVifInt.u32LineCntHit0;
        }
    }

    CamOsTimerModify(&tMonHnd->tMonitorTimer, 1500);
}

s32 DrvSensorMonitor(u32 nSNRPadID, u8 nStart)
{
    static DrvSensorMonitorInfo_t tMonitorHandle;
    static u32 bTimerOn;

    CamOsMutexLock(&gSnrMonitorLock);

    if (nStart == 1)
        tMonitorHandle.nSensorMap |= (1 << nSNRPadID);
    else if (nStart == 0 || nStart == 2)
        tMonitorHandle.nSensorMap &= ~(1 << nSNRPadID);

    if (tMonitorHandle.nSensorMap)
    {
        if (!bTimerOn)
        {
            CamOsTimerInit(&tMonitorHandle.tMonitorTimer);
            CamOsTimerAdd(&tMonitorHandle.tMonitorTimer, 1500, &tMonitorHandle, _MonitorTimerCb);
            bTimerOn = 1;
        }
    }
    else
    {
        if (bTimerOn == 1)
        {
            CamOsTimerDeleteSync(&tMonitorHandle.tMonitorTimer);
            bTimerOn = 0;
        }
    }

    CamOsMutexUnlock(&gSnrMonitorLock);

    return 0;
}

s32 DrvSensorifInitCommon(void)
{
    u32 u32SnrPadId;

    SensorIfThreadWqInit(&g_stSensorIfWorkPool, 95, "SensorIfThreadWq");
    SensorIfThreadWqInit(&g_stSensorIfWorkPool1, 90, "SensorIfThreadWq1");

    for (u32SnrPadId = 0; u32SnrPadId < 3; u32SnrPadId++)
        CamOsMutexInit(&g_astDrvSensorCtx[u32SnrPadId].mutex);
    CamOsMutexInit(&gSnrMonitorLock);

    return 0;
}

s32 DrvSensorifDeinitCommon(void)
{
    u32 u32SnrPadId;

    SensorIfThreadWqDeinit(&g_stSensorIfWorkPool);
    SensorIfThreadWqDeinit(&g_stSensorIfWorkPool1);

    for (u32SnrPadId = 0; u32SnrPadId < 3; u32SnrPadId++)
        CamOsMutexDestroy(&g_astDrvSensorCtx[u32SnrPadId].mutex);
    CamOsMutexDestroy(&gSnrMonitorLock);

    return 0;
}

s32 DrvSensorI2cRead(u32 eSNRPADId, SensorI2cParam_t *pParam)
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

    tHnd.pdata = g_astDrvSensorCtx[eSNRPADId].pSensorHandle[0];
    DrvSensorI2CAttach(eSNRPADId, &tHnd);
    tHnd.i2c_open(&tHnd, &tCfg);
    tHnd.i2c_rx(&tHnd, &tCfg, pParam->u32Reg, &u16Data);
    tHnd.i2c_close(&tHnd);
    pParam->u32Data = u16Data;

    return 0;
}
EXPORT_SYMBOL(DrvSensorI2cRead);

s32 DrvSensorI2cWrite(u32 eSNRPADId, const SensorI2cParam_t *pParam)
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

    tHnd.pdata = g_astDrvSensorCtx[eSNRPADId].pSensorHandle[0];
    DrvSensorI2CAttach(eSNRPADId, &tHnd);
    tHnd.i2c_open(&tHnd, &tCfg);
    tHnd.i2c_tx(&tHnd, &tCfg, pParam->u32Reg, pParam->u32Data);
    tHnd.i2c_close(&tHnd);

    return 0;
}
EXPORT_SYMBOL(DrvSensorI2cWrite);

s32 DrvSensorSPIRead(u32 eSNRPADId, SensorSPIParam *pParam)
{
    u16 u16Data = 0;
    spi_handle_t tHnd;
    app_spi_cfg tCfg;

    tCfg.u8bis_per_word = pParam->u8bis_per_word;
    tCfg.u8Mode = 0;
    tCfg.Speed = pParam->u32SPISpeed;

    if (pParam->u8RegLen == 1)
    {
        if (pParam->u8DataLen == 1)
            tCfg.fmt = SPI_FMT_A8D8;
        else
            tCfg.fmt = SPI_FMT_A8D16;
    }
    else
    {
        if (pParam->u8DataLen == 1)
            tCfg.fmt = SPI_FMT_A16D8;
        else
            tCfg.fmt = SPI_FMT_A16D16;
    }

    DrvSensorSPIAttach(eSNRPADId, &tHnd);
    tHnd.spi_open(&tHnd, &tCfg);
    tHnd.spi_rx(&tHnd, &tCfg, pParam->u16Reg, &u16Data);
    tHnd.spi_close(&tHnd);
    pParam->u16Data = u16Data;

    return 0;
}
EXPORT_SYMBOL(DrvSensorSPIRead);

s32 DrvSensorSPIWrite(u32 eSNRPADId, const SensorSPIParam *pParam)
{
    spi_handle_t tHnd;
    app_spi_cfg tCfg;

    tCfg.u8bis_per_word = pParam->u8bis_per_word;
    tCfg.u8Mode = 3;
    tCfg.Speed = pParam->u32SPISpeed;

    if (pParam->u8RegLen == 1)
    {
        if (pParam->u8DataLen == 1)
            tCfg.fmt = SPI_FMT_A8D8;
        else
            tCfg.fmt = SPI_FMT_A8D16;
    }
    else
    {
        if (pParam->u8DataLen == 1)
            tCfg.fmt = SPI_FMT_A16D8;
        else
            tCfg.fmt = SPI_FMT_A16D16;
    }

    DrvSensorSPIAttach(eSNRPADId, &tHnd);
    tHnd.spi_open(&tHnd, &tCfg);
    tHnd.spi_tx(&tHnd, &tCfg, pParam->u16Reg, pParam->u16Data);
    tHnd.spi_close(&tHnd);

    return 0;
}
EXPORT_SYMBOL(DrvSensorSPIWrite);

inline s32 DrvSensorEarlyInitSync(u32 nSNRPadID)
{
    if (DrvSensorIsEarlyInitEnabled(nSNRPadID))
    {
        u8 u8GroupID;
        u8 u8PlaneID;
        u32 nChn;
        EarlyInitSensorInfo_t tEarlyInfo;

        DrvVifSnrPad2GroupId(nSNRPadID, &u8GroupID, &u8PlaneID);

        DrvSensorGetEarlyInitInfo(nSNRPadID, &tEarlyInfo);

        nChn = u8GroupID * 4;

        if (tEarlyInfo.u8HdrMode)
            DrvSensorSetPlaneMode(nSNRPadID, 1);

        DrvSensorSetRes(nSNRPadID, tEarlyInfo.u8ResId);
        DrvSensorSetFPS(nSNRPadID, tEarlyInfo.u32FpsX1000);
        DrvSensorSetUs(nChn, tEarlyInfo.u32ShutterUs);
        DrvSensorSetGain(nChn, tEarlyInfo.u32GainX1024);
    }

    return 0;
}
EXPORT_SYMBOL(DrvSensorEarlyInitSync);

int DrvSensorShowInfo(char *sBuf, unsigned int nStrLen)
{
    char *str = sBuf;

    return str - sBuf;
}
EXPORT_SYMBOL(DrvSensorShowInfo);

s32 DrvRegisterSensorI2CSlaveID(u32 nSNRPadID, u32 Slaveid)
{
    ms_cus_sensor *pSensor;

    if (nSNRPadID >= 3)
        return -1;

    if (Slaveid)
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor)
            pSensor->i2c_cfg.address = Slaveid;
        else
            return -2;
    }

    return 0;
}
EXPORT_SYMBOL(DrvRegisterSensorI2CSlaveID);

s32 DrvRegisterPlaneI2CSlaveID(u32 nSNRPadID, u32 nPlaneID, u32 Slaveid)
{
    ms_cus_sensor *pSensor;

    if (nSNRPadID >= 3 || nPlaneID >= 2)
        return -1;

    if (Slaveid)
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlaneID + 1];
        if (pSensor)
            pSensor->i2c_cfg.address = Slaveid;
        else
            return -1;
    }

    return 0;
}
EXPORT_SYMBOL(DrvRegisterPlaneI2CSlaveID);

ms_cus_vcm g_astVcmHandle[3];

i2c_handle_t g_astVcmI2cHandle[3];

spi_handle_t g_astVcmSPIHandle[3];

VcmIfAPI g_astVcmIfApi[3];

s32 DrvRegisterVcmDriver(u32 nSNRPadID, VcmInitHandle pfnVcmInitHandle)
{
    ms_cus_vcm *pVcm;

    if (nSNRPadID >= 3)
        return -1;

    if (g_astDrvSensorCtx[nSNRPadID].pVcmHandle)
        return -1;

    g_astDrvSensorCtx[nSNRPadID].VcmInitCallback = pfnVcmInitHandle;

    pVcm = &g_astVcmHandle[nSNRPadID];
    memset(pVcm, 0, sizeof(ms_cus_vcm));

    pVcm->i2c_bus = memset(&g_astVcmI2cHandle[nSNRPadID], 0, sizeof(i2c_handle_t));
    pVcm->spi_bus = memset(&g_astVcmSPIHandle[nSNRPadID], 0, sizeof(spi_handle_t));
    pVcm->vcm_if_api = &g_astVcmIfApi[nSNRPadID];

    g_astDrvSensorCtx[nSNRPadID].VcmInitCallback(pVcm);
    g_astDrvSensorCtx[nSNRPadID].pVcmHandle = pVcm;

    pVcm->i2c_bus->pdata = pVcm;
    DrvSensorI2CAttach(nSNRPadID, pVcm->i2c_bus);
    DrvSensorSPIAttach(nSNRPadID, pVcm->spi_bus);

    return 0;
}
EXPORT_SYMBOL(DrvRegisterVcmDriver);

s32 DrvReleaseVcmDriver(u32 nSNRPadID)
{
    return 0;
}
EXPORT_SYMBOL(DrvReleaseVcmDriver);

s32 DrvVcmSetPos(u32 nChn, u32 pos)
{
    ms_cus_vcm *pVcm;
    u8 nPlane;
    u8 nSNRPadID;
    u8 nDevID;

    nDevID = DrvVifChnId2DevId(nChn);
    DrvVifGetDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    if (nSNRPadID >= 3)
        return -1;

    pVcm = g_astDrvSensorCtx[nSNRPadID].pVcmHandle;
    if (pVcm && pVcm->pCus_vcm_SetPos)
    {
        if (pVcm->pCus_vcm_SetPos(pVcm, pos) != 0)
            return -1;
    }

    return 0;
}
EXPORT_SYMBOL(DrvVcmSetPos);

s32 DrvVcmGetCurPos(u32 nChn, u32 *cur_pos)
{
    ms_cus_vcm *pVcm;
    u8 nPlane;
    u8 nSNRPadID;
    u32 nPos = 0;
    u8 nDevID;

    nDevID = DrvVifChnId2DevId(nChn);
    DrvVifGetDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    if (nSNRPadID >= 3)
        return -1;

    pVcm = g_astDrvSensorCtx[nSNRPadID].pVcmHandle;
    if (pVcm && pVcm->pCus_vcm_GetCurPos)
    {
        if (pVcm->pCus_vcm_GetCurPos(pVcm, &nPos) != 0)
            return -1;
    }

    *cur_pos = nPos;

    return 0;
}
EXPORT_SYMBOL(DrvVcmGetCurPos);

s32 DrvVcmGetMinMaxPos(u32 nChn, u32 *min_pos, u32 *max_pos)
{
    ms_cus_vcm *pVcm;
    u8 nPlane;
    u8 nSNRPadID;
    u32 nMinPos = 0;
    u32 nMaxPos = 0;
    u8 nDevID;

    nDevID = DrvVifChnId2DevId(nChn);
    DrvVifGetDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    if (nSNRPadID >= 3)
        return -1;

    pVcm = g_astDrvSensorCtx[nSNRPadID].pVcmHandle;
    if (pVcm && pVcm->pCus_vcm_GetMinMaxPos)
    {
        if (pVcm->pCus_vcm_GetMinMaxPos(pVcm, &nMinPos, &nMaxPos) != 0)
            return -1;
    }

    *min_pos = nMinPos;
    *max_pos = nMaxPos;

    return 0;
}
EXPORT_SYMBOL(DrvVcmGetMinMaxPos);

s32 DrvVcmGetAEFNInfo(u32 nChn, SensorAEFNInfo_t *info)
{
    CUS_AEFN_INFO cus_info;
    ms_cus_vcm *pVcm;
    u8 nPlane;
    u8 nSNRPadID;
    u8 nDevID;
    s32 Ret = -1;

    nDevID = DrvVifChnId2DevId(nChn);
    DrvVifGetDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);
    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d, nPlane %d\n", __FUNCTION__, nDevID, nSNRPadID, nPlane);

    if (nSNRPadID >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    pVcm = g_astDrvSensorCtx[nSNRPadID].pVcmHandle;
    memset(&cus_info, 0, sizeof(cus_info));
    if (pVcm && pVcm->pCus_vcm_GetAEFNInfo)
    {
        Ret = 0;
        if (pVcm->pCus_vcm_GetAEFNInfo(pVcm, &cus_info) != 0)
        {
            SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] vcm get pos error!\n", __FUNCTION__);
            return -1;
        }
    }

    info->max = cus_info.maxFN;
    info->min = cus_info.minFN;
    info->nAEFnDelay = cus_info.ae_fn_delay;
    info->p16FNVCM_table = cus_info.p16FNVCM_table;
    info->nTotalFN_Number = cus_info.total_fn_number;

    return Ret;
}
EXPORT_SYMBOL(DrvVcmGetAEFNInfo);

s32 DrvVcmSetAEFN(u32 nChn, u32 value)
{
    ms_cus_vcm *pVcm;
    u8 nPlane;
    u8 nSNRPadID;
    u8 nDevID;
    s32 Ret = -1;

    nDevID = DrvVifChnId2DevId(nChn);
    DrvVifGetDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);
    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d, nPlane %d\n", __FUNCTION__, nDevID, nSNRPadID, nPlane);

    if (nSNRPadID >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    pVcm = g_astDrvSensorCtx[nSNRPadID].pVcmHandle;
    if (pVcm && pVcm->pCus_vcm_SetFN)
    {
        Ret = 0;
        if (pVcm->pCus_vcm_SetFN(pVcm, value) != 0)
        {
            SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] vcm set pos error!\n", __FUNCTION__);
            return -1;
        }
    }

    return Ret;
}
EXPORT_SYMBOL(DrvVcmSetAEFN);

s32 DrvVcmGetAEFN(u32 nChn, u32 *value)
{
    ms_cus_vcm *pVcm;
    u8 nPlane;
    u8 nSNRPadID;
    u8 nDevID;
    s32 Ret = -1;

    nDevID = DrvVifChnId2DevId(nChn);
    DrvVifGetDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);
    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d, nPlane %d\n", __FUNCTION__, nDevID, nSNRPadID, nPlane);

    if (nSNRPadID >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    pVcm = g_astDrvSensorCtx[nSNRPadID].pVcmHandle;
    if (pVcm && pVcm->pCus_vcm_GetFN)
    {
        Ret = 0;
        *value = pVcm->pCus_vcm_GetFN(pVcm);
    }

    return Ret;
}
EXPORT_SYMBOL(DrvVcmGetAEFN);

inline s32 DrvVcmSetAperture(u32 nChn, u32 group)
{
    ms_cus_vcm *pVcm;
    u8 nPlane;
    u8 nSNRPadID;
    u8 nDevID;
    s32 Ret = -1;

    nDevID = DrvVifChnId2DevId(nChn);
    DrvVifGetDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    if (nSNRPadID >= 3)
        return -1;

    pVcm = g_astDrvSensorCtx[nSNRPadID].pVcmHandle;
    if (pVcm && pVcm->pCus_vcm_SetAperture)
    {
        Ret = 0;
        if (pVcm->pCus_vcm_SetAperture(pVcm, group) != 0)
        {
            SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] vcm set aperture error!\n", __FUNCTION__);
            return -1;
        }
    }

    return Ret;
}
EXPORT_SYMBOL(DrvVcmSetAperture);

inline int DrvEX_SetMclk(u32 nSNRPadID, u32 mclk)
{
    ms_cus_sensor *pSensor;
    int i;
    u32 nPlaneMode;

    if (nSNRPadID >= 3)
        return -1;

    if (mclk)
    {
        nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
        if (nPlaneMode)
        {
            for (i = 0; i < 2; i++)
            {
                pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[i + 1];
                if (!pSensor)
                    return -2;
                pSensor->mclk = DrvEx_SensorConvertMCLK(mclk);
            }
        }
        else
        {
            pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
            if (pSensor)
                pSensor->mclk = DrvEx_SensorConvertMCLK(mclk);
        }
    }

    return 0;
}
EXPORT_SYMBOL(DrvEX_SetMclk);

static inline int DrvSensorExSetLaneNum(u32 nSNRPadID, int uNumLane)
{
    ms_cus_sensor *pSensor;

    if (nSNRPadID >= 3)
        return -1;

    if (uNumLane)
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (!pSensor)
            return -2;
        pSensor->interface_attr.attr_mipi.mipi_lane_num = uNumLane;
    }

    return 0;
}

static inline int DrvSensorExSetHdrLaneNum(u32 uSNRPadID, u8 uPlaneId, u8 uNumLane)
{
    ms_cus_sensor *pSensor;

    if (uSNRPadID >= 3 || uPlaneId >= 2)
        return -1;

    if (uNumLane)
    {
        pSensor = g_astDrvSensorCtx[uSNRPadID].pSensorHandle[uPlaneId + 1];
        if (!pSensor)
            return -2;
        pSensor->interface_attr.attr_mipi.mipi_lane_num = uNumLane;
    }

    return 0;
}

s32 DrvEx_SensorConvertMCLK(u32 mclk)
{
    switch (mclk)
    {
    case 27000:
        return CUS_CMU_CLK_27MHZ;
    case 21600:
        return CUS_CMU_CLK_21P6MHZ;
    case 12000:
        return CUS_CMU_CLK_12MHZ;
    case 5400:
        return CUS_CMU_CLK_5P4MHZ;
    case 36000:
        return CUS_CMU_CLK_36MHZ;
    case 54000:
        return CUS_CMU_CLK_54MHZ;
    case 43200:
        return CUS_CMU_CLK_43P2MHZ;
    case 61700:
        return CUS_CMU_CLK_61P7MHZ;
    case 72000:
        return CUS_CMU_CLK_72MHZ;
    case 48000:
        return CUS_CMU_CLK_48MHZ;
    case 24000:
        return CUS_CMU_CLK_24MHZ;
    case 37125:
        return CUS_CMU_CLK_37P125MHZ;
    default:
        return -2;
    }
}
EXPORT_SYMBOL(DrvEx_SensorConvertMCLK);

int Drv_SetAnaLaneSelect(u32 usmipi_pad, u32 lane_num, unsigned char *laneselect)
{
    int ret;

    ret = Drv_CSISetAnaLaneSelect(usmipi_pad, lane_num, laneselect);
    return ret;
}
EXPORT_SYMBOL(Drv_SetAnaLaneSelect);

int Drv_SetAnaLaneSwap(u32 usmipi_pad, u32 lane_num, unsigned char *Swap)
{
    int ret;

    ret = Drv_CSISetAnaLaneSwap(usmipi_pad, lane_num, Swap);
    return ret;
}
EXPORT_SYMBOL(Drv_SetAnaLaneSwap);

inline int DrvSensorSetExternalConfig(int u32SnrPad, int eHwClass, MHal_ExternalConfig_u *puExtCfg)
{
    switch (eHwClass)
    {
    case E_MHAL_EXTERNAL_CONFIG_HW_CLASS_PARALLEL:
        g_astDrvSensorCtx[u32SnrPad].SensorIF_Inf = CUS_SENIF_BUS_PARL;
        break;
    case E_MHAL_EXTERNAL_CONFIG_HW_CLASS_MIPI:
        g_astDrvSensorCtx[u32SnrPad].uLaneNum = puExtCfg->tExtCfgMipi.u8LaneNum;
        g_astDrvSensorCtx[u32SnrPad].uHdrLaneNum = puExtCfg->tExtCfgMipi.u8HdrLaneNum;
        g_astDrvSensorCtx[u32SnrPad].SensorIF_Inf = CUS_SENIF_BUS_MIPI;
        Drv_SetAnaLaneSelect(u32SnrPad, puExtCfg->tExtCfgMipi.u8LaneNum, puExtCfg->tExtCfgMipi.au8LaneSelect);
        Drv_SetAnaLaneSwap(u32SnrPad, puExtCfg->tExtCfgMipi.u8LaneNum, puExtCfg->tExtCfgMipi.au8LaneSwap);
        break;
    case E_MHAL_EXTERNAL_CONFIG_HW_CLASS_BT601:
        g_astDrvSensorCtx[u32SnrPad].SensorIF_Inf = CUS_SENIF_BUS_BT601;
        break;
    case E_MHAL_EXTERNAL_CONFIG_HW_CLASS_BT656:
        g_astDrvSensorCtx[u32SnrPad].SensorIF_Inf = CUS_SENIF_BUS_BT656;
        break;
    case E_MHAL_EXTERNAL_CONFIG_HW_CLASS_BT1120:
        g_astDrvSensorCtx[u32SnrPad].SensorIF_Inf = CUS_SENIF_BUS_BT1120;
        break;
    case E_MHAL_EXTERNAL_CONFIG_HW_CLASS_LVDS:
        break;
    case E_MHAL_EXTERNAL_CONFIG_HW_CLASS_I2C:
        HalSensorSetI2CMaster(u32SnrPad, g_astDrvSensorCtx[u32SnrPad].SensorIF_Inf, puExtCfg->tExtCfgI2c.u8BusMaster, 0);
        if (puExtCfg->tExtCfgI2c.u8SlaveId)
            g_astDrvSensorCtx[u32SnrPad].uI2cSlaveId = puExtCfg->tExtCfgI2c.u8SlaveId;
        break;
    case E_MHAL_EXTERNAL_CONFIG_HW_CLASS_CLOCK:
        g_astDrvSensorCtx[u32SnrPad].uMclK = puExtCfg->tExtCfgClock.u32Mclk;
        break;
    default:
        break;
    }

    return 0;
}
EXPORT_SYMBOL(DrvSensorSetExternalConfig);
