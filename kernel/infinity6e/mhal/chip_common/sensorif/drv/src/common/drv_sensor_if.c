#include "cam_os_wrapper.h"
#include "../../pub/drv_sensor_if.h"
#include "../../../../vif/drv/inc/drv_vif.h"
#include "../../../../csi/drv/pub/drv_csi.h"
#include "../../../../../sensordriver/sensor_i2c_api.h"
#include "../../../../../sensordriver/drv_ms_cus_sensor.h"
#include "../../../../../sensordriver/drv_ms_cus_vcm.h"
#include "../../inc/sensorif_log.h"
#include "../../../../../sensordriver/drv_sensor_earlyinit.h"
#include "../../inc/drv_sensorif_work_pool.h"
#include "../../../../isp/isrcb/drv/pub/drv_isrcb.h"
#include "../../inc/sensorif_earlyinit.h"
#include "../../inc/drv_sensor_i2c.h"
#include "../../inc/sensor_drv_math.h"
#include "../../../../csi/hal/infinity6e/pub/hal_csi.h"

void DrvVif_SNRPad2DevID();

struct DrvSensorCtx
{
    SensorInitHandle SensorInitCallback[5];
    ms_cus_sensor *pSensorHandle[5];
    VcmInitHandle VcmInitCallback;
    ms_cus_vcm *pVcmHandle;
    u8 u8DevID;
    u8 nPlaneMode;
    CamOsMutex_t mutex;
};

typedef struct DrvSensorCtx DrvSensorCtx_t;

struct DrvSensorSkipInfo
{
    u32 u32SensorID;
    u8 u8DevID;
    u8 u8PlaneID;
    u8 u8Skipcnt;
    u8 u8Skipping;
};

typedef struct DrvSensorSkipInfo DrvSensorSkipInfo_t;

struct DrvSensorMonitorInfo
{
    u32 nSensorMap;
    u32 nMonFSCnt[3];
    u32 nMonFECnt[3];
    CamOsTimer_t tMonitorTimer;
};

typedef struct DrvSensorMonitorInfo DrvSensorMonitorInfo_t;

DrvSensorCtx_t gDrvSensorCtx[3];

DrvSensorSkipInfo_t gDrvSensorInfo[3];
CamOsTimer_t tTimer[3];
u32 gDrvSwitchSensorInfo;
static u8 gSwitchDevIDReady;

s32 DrvVif_SetIOPad(u32 nSNRPadID, u32 eBusType, u32 nLaneNum);
u32 DrvVif_ChnID2DevID(u32 nChn);

SensorIfThreadWqPool_t gSensorIfWorkPool;

ms_cus_sensor g_SensorHandle[4][3];
i2c_handle_t g_I2cHandle[4][3];
ISensorIfAPI g_ISensorIfAPI[4][3];
static s32 DrvSensorConvertMCLK(CUS_MCLK_FREQ eMclk, u32 *nMclk);
static s32 DrvSensorSetMCLK(u32 idx, u8 bONOFF, CUS_MCLK_FREQ eMclk);
static s32 DrvSensorQueryMCLK(u32 idx, CUS_MCLK_FREQ eMclk);
static s32 DrvSensorSetSkipFrame(u32 idx, u32 fps, u32 cnt);
static s32 DrvSensorSetSelectSource(u32 SensorID);
static s32 DrvSensorQueryLaneNum(u32 idx, u8 *lane_num);
static s32 DrvSensorReset(u32 nSNRPadID, u32 ePOL);
static s32 DrvSensorPdwn(u32 nSNRPadID, u32 ePOL);
static s32 DrvSensorConvertCsiClk(CUS_CSI_CLK eClk, u32 *nClk);
static s32 DrvSensorSetCsiClk(u32 idx, CUS_CSI_CLK eClk);
static s32 DrvSensorSetHDRMode(u32 idx, CUS_HDR_MODE hdr_mode, u8 bon_off);
void DrvSensorCtxInit(void);
s32 DrvSensorHandleVer(u32 version_major, u32 version_minor);
s32 DrvSensorIFVer(u32 version_major, u32 version_minor);
s32 DrvSensorI2CVer(u32 version_major, u32 version_minor);
s32 DrvRegisterSensorDriverEx(u32 nSNRPadID, SensorInitHandle pfnSensorInitHandle, void *pPrivateData);
s32 DrvRegisterSensorDriver(u32 nSNRPadID, SensorInitHandle pfnSensorInitHandle);
s32 DrvRegisterPlaneDriverEx(u32 nSNRPadID, u32 nPlaneID, SensorInitHandle pfnSensorInitHandle, void *pPrivateData);
s32 DrvRegisterPlaneDriver(u32 nSNRPadID, u32 nPlaneID, SensorInitHandle pfnSensorInitHandle);
s32 DrvSensorExist(u32 nSNRPadID);
s32 DrvSensorInit(u32 nSNRPadID);
s32 DrvSensorDeInit(u32 nSNRPadID);
s32 DrvSensorSetPlaneMode(u32 nSNRPadID, u32 nEnable);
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
s32 DrvSensorSetOrien(u32 nSNRPadID, SensorIfOrit_e eOrit);
s32 DrvSensorGetOrien(u32 nSNRPadID, SensorIfOrit_e *eOrit);
s32 DrvSensorSetFPS(u32 nSNRPadID, u32 fps);
s32 DrvSensorGetFPS(u32 nSNRPadID, u32 *fps);
s32 DrvSensorSwitchId(u32 nSNRPadID, u32 SensorId);
s32 DrvSensorGetCurSwitchId(u32 nSNRPadID, u32 *pu32SensorId);
s32 DrvSensorAeNotify(u32 nChn, SensorNotifyType_e eStage);
s32 DrvSensorGetAEMinMaxGain(u32 nChn, u32 *min, u32 *max);
s32 DrvSensorGetShutterInfo(u32 nChn, SensorShutterInfo_t *info);
s32 DrvSensorGetInfo(u32 nSNRPadID, SensorInfo_t *pInfo);
s32 DrvSensorSetRes(u32 nSNRPadID, u32 res_idx);
s32 DrvSensorQueryResCount(u32 nSNRPadID, u32 *count);
s32 DrvSensorGetRes(u32 nSNRPadID, u32 res_idx, SensorCamRes_t *res);
s32 DrvSensorGetCurRes(u32 nSNRPadID, u32 *cur_idx, SensorCamRes_t *res);
s32 DrvSensorGetID(u32 nSNRPadID, u32 *pSensorID);
s32 DrvSensorCustFunction(u32 nSNRPadID, u32 nCmdID, void *pParam);
s32 DrvSensorGetBT656SrcType(u32 nSNRPadID, u32 nPlaneID, SensorAnadecSrcType_e *psrc_type);
s32 DrvSensorTest(void);
static void _DrvSensorifMonitorProc(void *pData);
static void _MonitorTimerCb(long unsigned int nDataAddr);
s32 DrvSensorMonitor(u32 nSNRPadID, u8 nStart);
static void _DrvSensorifFrameEndProc(void *pData);
static void _FrameEndISR(void *pData);
s32 DrvSensorifInitCommon(void);
s32 DrvSensorifDeinitCommon(void);
s32 DrvSensorI2cRead(u32 eSNRPADId, SensorI2cParam *pParam);
s32 DrvSensorI2cWrite(u32 eSNRPADId, const SensorI2cParam *pParam);
s32 DrvSensorEarlyInitSync(u32 nSNRPadID);
int DrvSensorShowInfo(char *sBuf, unsigned int nStrLen);
s32 DrvRegisterSensorI2CSlaveID(u32 nSNRPadID, u32 Slaveid);
s32 DrvRegisterPlaneI2CSlaveID(u32 nSNRPadID, u32 nPlaneID, u32 Slaveid);
s32 DrvRegisterVcmDriver(u32 nSNRPadID, VcmInitHandle pfnVcmInitHandle);
s32 DrvReleaseVcmDriver(u32 nSNRPadID);
s32 DrvVcmSetPos(u32 nChn, u32 pos);
s32 DrvVcmGetCurPos(u32 nChn, u32 *cur_pos);
s32 DrvVcmGetMinMaxPos(u32 nChn, u32 *min_pos, u32 *max_pos);
ms_cus_vcm g_VcmHandle[3];
i2c_handle_t g_VcmI2cHandle[3];
VcmIfAPI g_IVcmIfAPI[3];

static s32 DrvSensorConvertMCLK(CUS_MCLK_FREQ eMclk, u32 *nMclk)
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
        *nMclk = 37125;
        break;
    case CUS_CMU_CLK_LPLL_DIV1:
        *nMclk = 37125;
        break;
    default:
        *nMclk = 0;
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor set mclk error!\n", __FUNCTION__);
        return -2;
    }
    return 0;
}

static s32 DrvSensorSetMCLK(u32 idx, u8 bONOFF, CUS_MCLK_FREQ eMclk)
{
    s32 sVar1;
    u32 local_14;
    CUS_MCLK_FREQ CStack_10;

    local_14 = 0;
    CStack_10 = eMclk;
    if ((bONOFF == 0) || (sVar1 = DrvSensorConvertMCLK(eMclk,&local_14), sVar1 == 0))
    {
        sVar1 = DrvVif_SetMclk(idx,bONOFF,local_14);
    }
    else
    {
        sVar1 = -1;
    }
    return sVar1;
}

static s32 DrvSensorQueryMCLK(u32 idx, CUS_MCLK_FREQ eMclk)
{
    s32 sVar1;
    u32 local_c;

    local_c = 0;
    sVar1 = DrvSensorConvertMCLK(eMclk,&local_c);
    if (sVar1 == 0)
    {
        sVar1 = DrvVif_QueryMCLK(idx,local_c);
    }
    else
    {
        sVar1 = -1;
    }
    return sVar1;
}

static void _SkipTimerCb(long unsigned int nDataAddr)
{
    DrvSensorSkipInfo_t *pInfo = (DrvSensorSkipInfo_t *)nDataAddr;
    u32 ch = pInfo->u8DevID;

    if (pInfo->u8PlaneID == 1)
    {
        for (; ch <= pInfo->u8DevID + 1; ch++)
            DrvVif_InputMaskFrameSync(ch, 0, VifInputMaskClientSensorIF);
        DrvVif_SetLineCntHit_MaskChange();
    }
    else
        DrvVif_InputMask(ch, 0, VifInputMaskClientSensorIF);
    if (CamOsTimerDelete(&tTimer[pInfo->u32SensorID]) != 0)
        SNRIF_DMSG(SNRIF_LOG_WRN, "Timer Delete fail!\n");
    pInfo->u8Skipping = 0;
}

void DrvSensorSkipframeInit(void)
{
    memset(gDrvSensorInfo, 0, sizeof(gDrvSensorInfo));
}

static s32 DrvSensorSetSkipFrame(u32 idx, u32 fps, u32 cnt)
{
    DrvSensorSkipInfo_t *pInfo = &gDrvSensorInfo[idx];
    u32 nMs;
    u32 ch;
    u8 u8DevID;
    u8 u8PlaneID;

    if (pInfo->u8Skipping)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "SNRPAD%d still skip frame\n", idx);
        return -1;
    }
    pInfo->u32SensorID = idx;
    pInfo->u8Skipcnt = (u8)cnt;
    pInfo->u8Skipping = 1;
    DrvVif_SNRPad2DevID((u8)idx, &u8DevID, &u8PlaneID);
    pInfo->u8DevID = u8DevID;
    pInfo->u8PlaneID = u8PlaneID;
    nMs = 1000 / (fps > 999 ? fps / 1000 : fps);
    ch = u8DevID;
    if (u8PlaneID != 1)
    {
        DrvVif_InputMask(ch, 1, VifInputMaskClientSensorIF);
    }
    else
    {
        for (; ch <= pInfo->u8DevID + 1; ch++)
            DrvVif_InputMaskFrameSync(ch, 1, VifInputMaskClientSensorIF);
        DrvVif_SetLineCntHit_MaskChange();
    }
    nMs = nMs * pInfo->u8Skipcnt;
    CamOsTimerInit(&tTimer[idx]);
    CamOsTimerAdd(&tTimer[idx], nMs, pInfo, _SkipTimerCb);
    return 0;
}

static s32 DrvSensorSetSelectSource(u32 SensorID)
{
    int i;

    SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] switch Sensor_id %d, mapping to DevID %d\n", __FUNCTION__, SensorID, gDrvSensorCtx[gDrvSwitchSensorInfo].u8DevID);
    DrvVif_SetSelectSource(SensorID, gDrvSensorCtx[gDrvSwitchSensorInfo].u8DevID);
    if (SensorID == 0)
    {
        for (i = 0; i < 3; i++)
            DrvVif_SetDev2SNRPadMap(gDrvSensorCtx[i].u8DevID, i, gDrvSensorCtx[i].nPlaneMode);
    }
    else
    {
        DrvVif_SetDev2SNRPadMap(gDrvSensorCtx[0].u8DevID, SensorID, gDrvSensorCtx[0].nPlaneMode);
        DrvVif_SetDev2SNRPadMap(gDrvSensorCtx[SensorID].u8DevID, 0, gDrvSensorCtx[SensorID].nPlaneMode);
    }
    return 0;
}

static s32 DrvSensorQueryLaneNum(u32 idx, u8 *lane_num)
{
    return Drv_CSIQueryLaneNum(idx, lane_num);
}

static s32 DrvSensorReset(u32 nSNRPadID, u32 ePOL)
{
    if (DrvSensorIsEarlyInitEnabled(nSNRPadID))
    {
        SNRIF_DMSG(SNRIF_LOG_DBG, "[%s] skip reset\n", __FUNCTION__);
        return -1;
    }

    return DrvVif_SensorReset(nSNRPadID, ePOL);
}

static s32 DrvSensorPdwn(u32 nSNRPadID, u32 ePOL)
{
    if (DrvSensorIsEarlyInitEnabled(nSNRPadID))
    {
        SNRIF_DMSG(SNRIF_LOG_DBG, "[%s] skip pdwn\n", __FUNCTION__);
        return -1;
    }

    return DrvVif_SensorPdwn(nSNRPadID, ePOL);
}

static s32 DrvSensorConvertCsiClk(CUS_CSI_CLK eClk, u32 *nClk)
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

static s32 DrvSensorSetCsiClk(u32 idx, CUS_CSI_CLK eClk)
{
    u32 nClk;

    if (DrvSensorConvertCsiClk(eClk, &nClk) == 0)
        return Drv_CSISetClk(idx, nClk);
    SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] CSI Clock not defined!\n", __FUNCTION__);
    return -1;
}

static s32 DrvSensorSetHDRMode(u32 idx, CUS_HDR_MODE hdr_mode, u8 bon_off)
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

s32 DrvSensorHandleVer(u32 version_major, u32 version_minor)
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

s32 DrvSensorIFVer(u32 version_major, u32 version_minor)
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

s32 DrvSensorI2CVer(u32 version_major, u32 version_minor)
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

s32 DrvRegisterSensorDriverEx(u32 nSNRPadID, SensorInitHandle pfnSensorInitHandle, void *pPrivateData)
{
    i2c_handle_t *piVar2;
    ms_cus_sensor *__s;

    if (nSNRPadID >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n",__FUNCTION__,nSNRPadID);
    }
    else
    {
        if (gDrvSensorCtx[nSNRPadID].pSensorHandle[0] == NULL)
        {
            gDrvSensorCtx[nSNRPadID].SensorInitCallback[0] = pfnSensorInitHandle;
            __s = g_SensorHandle[0] + nSNRPadID;
            memset(__s, 0, sizeof(ms_cus_sensor));
            CamOsMutexInit(nSNRPadID * 0x60 + (int)&gDrvSensorCtx[0].mutex);
            piVar2 = memset(g_I2cHandle[0] + nSNRPadID,0,0x30);
            g_SensorHandle[0][nSNRPadID].i2c_bus = piVar2;
            g_SensorHandle[0][nSNRPadID].private_data = pPrivateData;
            g_SensorHandle[0][nSNRPadID].sensor_if_api = g_ISensorIfAPI[0] + nSNRPadID;
            g_SensorHandle[0][nSNRPadID].snr_pad_group = nSNRPadID;
            g_ISensorIfAPI[0][nSNRPadID].MCLK = DrvSensorSetMCLK;
            g_ISensorIfAPI[0][nSNRPadID].PowerOff = DrvSensorPdwn;
            g_ISensorIfAPI[0][nSNRPadID].Reset = DrvSensorReset;
            g_ISensorIfAPI[0][nSNRPadID].SetIOPad = DrvVif_SetIOPad;
            g_ISensorIfAPI[0][nSNRPadID].SetCSI_Clk = DrvSensorSetCsiClk;
            g_ISensorIfAPI[0][nSNRPadID].SetCSI_Lane = Drv_CSISetLane;
            g_ISensorIfAPI[0][nSNRPadID].SetCSI_LongPacketType = Drv_CSISetLongPacket;
            g_ISensorIfAPI[0][nSNRPadID].SetCSI_clk_data_skip = Drv_CSISetClkDataSkip;
            g_ISensorIfAPI[0][nSNRPadID].SetCSI_hdr_mode = DrvSensorSetHDRMode;
            g_ISensorIfAPI[0][nSNRPadID].QueryLaneNum = DrvSensorQueryLaneNum;
            g_ISensorIfAPI[0][nSNRPadID].QueryMCLK = DrvSensorQueryMCLK;
            g_ISensorIfAPI[0][nSNRPadID].SetSkipFrame = DrvSensorSetSkipFrame;
            g_ISensorIfAPI[0][nSNRPadID].SetVIFSelectSource = DrvSensorSetSelectSource;
            (*gDrvSensorCtx[nSNRPadID].SensorInitCallback[0])(__s);
            piVar2 = g_SensorHandle[0][nSNRPadID].i2c_bus;
            gDrvSensorCtx[nSNRPadID].pSensorHandle[0] = __s;
            gDrvSensorCtx[nSNRPadID].nPlaneMode = 0;
            DrvSensorI2CAttach(nSNRPadID,piVar2);
            return 0;
        }
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] There is sensor handle registered!\n",__FUNCTION__);
    }
    return -1;
}

s32 DrvRegisterSensorDriver(u32 nSNRPadID, SensorInitHandle pfnSensorInitHandle)
{
    return DrvRegisterSensorDriverEx(nSNRPadID, pfnSensorInitHandle, NULL);
}

s32 DrvRegisterPlaneDriverEx(u32 nSNRPadID, u32 nPlaneID, SensorInitHandle pfnSensorInitHandle, void *pPrivateData)
{
    i2c_handle_t *piVar2;
    int iVar3;
    ms_cus_sensor *__s;

    iVar3 = nPlaneID + 1;
    if (nSNRPadID >= 3 || nPlaneID >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d or nPlaneID%d over range!\n",__FUNCTION__, nSNRPadID,nPlaneID);
    }
    else
    {
        if (gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlaneID + 1] == NULL)
        {
            gDrvSensorCtx[nSNRPadID].SensorInitCallback[nPlaneID + 1] = pfnSensorInitHandle;
            __s = g_SensorHandle[iVar3] + nSNRPadID;
            memset(__s, 0, sizeof(ms_cus_sensor));
            CamOsMutexInit(nSNRPadID * 0x60 + (int)&gDrvSensorCtx[0].mutex);
            piVar2 = memset(g_I2cHandle[iVar3] + nSNRPadID,0,0x30);
            g_SensorHandle[iVar3][nSNRPadID].i2c_bus = piVar2;
            g_SensorHandle[iVar3][nSNRPadID].sensor_if_api = g_ISensorIfAPI[iVar3] + nSNRPadID;
            g_SensorHandle[iVar3][nSNRPadID].snr_pad_group = nSNRPadID;
            g_ISensorIfAPI[iVar3][nSNRPadID].MCLK = DrvSensorSetMCLK;
            g_ISensorIfAPI[iVar3][nSNRPadID].PowerOff = DrvSensorPdwn;
            g_ISensorIfAPI[iVar3][nSNRPadID].Reset = DrvSensorReset;
            g_ISensorIfAPI[iVar3][nSNRPadID].SetIOPad = DrvVif_SetIOPad;
            g_ISensorIfAPI[iVar3][nSNRPadID].SetCSI_Clk = DrvSensorSetCsiClk;
            g_ISensorIfAPI[iVar3][nSNRPadID].SetCSI_Lane = Drv_CSISetLane;
            g_ISensorIfAPI[iVar3][nSNRPadID].SetCSI_LongPacketType = Drv_CSISetLongPacket;
            g_ISensorIfAPI[iVar3][nSNRPadID].SetCSI_clk_data_skip = Drv_CSISetClkDataSkip;
            g_ISensorIfAPI[iVar3][nSNRPadID].SetCSI_hdr_mode = DrvSensorSetHDRMode;
            g_ISensorIfAPI[iVar3][nSNRPadID].QueryLaneNum = DrvSensorQueryLaneNum;
            g_ISensorIfAPI[iVar3][nSNRPadID].QueryMCLK = DrvSensorQueryMCLK;
            g_ISensorIfAPI[iVar3][nSNRPadID].SetSkipFrame = DrvSensorSetSkipFrame;
            g_ISensorIfAPI[iVar3][nSNRPadID].SetVIFSelectSource = DrvSensorSetSelectSource;
            g_SensorHandle[iVar3][nSNRPadID].private_data = pPrivateData;
            (*gDrvSensorCtx[nSNRPadID].SensorInitCallback[nPlaneID + 1])(__s);
            piVar2 = g_SensorHandle[iVar3][nSNRPadID].i2c_bus;
            gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlaneID + 1] = __s;
            gDrvSensorCtx[nSNRPadID].nPlaneMode = 0;
            DrvSensorI2CAttach(nSNRPadID,piVar2);
            return 0;
        }
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] There is plane handle registered!\n",__FUNCTION__);
    }
    return -1;
}

s32 DrvRegisterPlaneDriver(u32 nSNRPadID, u32 nPlaneID, SensorInitHandle pfnSensorInitHandle)
{
    return DrvRegisterPlaneDriverEx(nSNRPadID, nPlaneID, pfnSensorInitHandle, NULL);
}

s32 DrvSensorExist(u32 nSNRPadID)
{
    if (nSNRPadID >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n","DrvSensorExist",nSNRPadID);
    }
    else
    {
        if (gDrvSensorCtx[nSNRPadID].pSensorHandle[0] != NULL)
            return 0;
        if (gDrvSensorCtx[nSNRPadID].pSensorHandle[1] != NULL)
            return 0;
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] Sensor exist fail!\n","DrvSensorExist");
    }
    return -1;
}

s32 DrvSensorInit(u32 nSNRPadID)
{
    int iVar4;
    int iVar6;
    ms_cus_sensor **ppmVar7;
    struct __ms_cus_vcm *p_Var8;
    struct __ms_cus_sensor *p_Var9;

    if (nSNRPadID >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n",__FUNCTION__,nSNRPadID);
        return -1;
    }
    iVar6 = 0x16;
    while (iVar4 = DrvSensorIsEarlyInitEnabled(nSNRPadID), iVar4 == -1)
    {
        CamOsPrintf("Check EarlyInit \n");
        iVar6 = iVar6 + -1;
        if (iVar6 == 0)
        {
            CamOsPrintf("EarlyInit time out , change to Non-EarlyInit mode");
            DrvSensorStopEarlyInit(nSNRPadID);
            DrvSensorClearEarlyInitStatus(nSNRPadID);
            break;
        }
        CamOsMsSleep(1);
    }
    iVar6 = nSNRPadID * 0x60;
    if (gDrvSensorCtx[nSNRPadID].nPlaneMode != 0)
    {
        ppmVar7 = gDrvSensorCtx[nSNRPadID].pSensorHandle;
        for (iVar4 = 0; iVar4 < 3; iVar4++)
        {
            ppmVar7 = ppmVar7 + 1;
            p_Var9 = *ppmVar7;
            if (p_Var9 != NULL)
            {
                CamOsMutexLock(iVar6 + (int)&gDrvSensorCtx[0].mutex);
                if (p_Var9->pCus_sensor_poweron != NULL)
                    (*p_Var9->pCus_sensor_poweron)(p_Var9,nSNRPadID);
                if (DrvSensorIsEarlyInitEnabled(nSNRPadID) == 0)
                {
                    if ((p_Var9->pCus_sensor_init != NULL) && (*p_Var9->pCus_sensor_init)(p_Var9) < 0)
                    {
                        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] Sensor initial fail!\n",__FUNCTION__);
                        CamOsMutexUnlock(iVar6 + (int)&gDrvSensorCtx[0].mutex);
                        return -1;
                    }
                }
                else
                    DrvSensorClearEarlyInitStatus(nSNRPadID);
                if (p_Var9->pCus_sensor_post_init != NULL)
                    (*p_Var9->pCus_sensor_post_init)(p_Var9,nSNRPadID);
                CamOsMutexUnlock(iVar6 + (int)&gDrvSensorCtx[0].mutex);
            }
        }
    }
    else
    {
        p_Var9 = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (p_Var9 != NULL)
        {
            CamOsMutexLock(iVar6 + (int)&gDrvSensorCtx[0].mutex);
            if (p_Var9->pCus_sensor_poweron != NULL)
                (*p_Var9->pCus_sensor_poweron)(p_Var9,nSNRPadID);
            iVar4 = DrvSensorIsEarlyInitEnabled(nSNRPadID);
            if (iVar4 == 0)
            {
                if ((p_Var9->pCus_sensor_init != NULL) && (iVar4 = (*p_Var9->pCus_sensor_init)(p_Var9), iVar4 < 0))
                {
                    SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] Sensor initial fail!\n",__FUNCTION__);
                    CamOsMutexUnlock(iVar6 + (int)&gDrvSensorCtx[0].mutex);
                    return -1;
                }
            }
            else
                DrvSensorClearEarlyInitStatus(nSNRPadID);
            if (p_Var9->pCus_sensor_post_init != NULL)
                (*p_Var9->pCus_sensor_post_init)(p_Var9,nSNRPadID);
            CamOsMutexUnlock(iVar6 + (int)&gDrvSensorCtx[0].mutex);
        }
    }
    p_Var8 = gDrvSensorCtx[nSNRPadID].pVcmHandle;
    if (p_Var8 != NULL)
    {
        if (p_Var8->pCus_vcm_PowerOn != NULL)
            (*p_Var8->pCus_vcm_PowerOn)(p_Var8,nSNRPadID);
        if (p_Var8->pCus_vcm_Init != NULL)
            (*p_Var8->pCus_vcm_Init)(p_Var8);
    }
    DrvSensorMonitor(nSNRPadID,1);
    return 0;
}

s32 DrvSensorDeInit(u32 nSNRPadID)
{
    struct __ms_cus_sensor *p_Var3;
    ms_cus_sensor **ppmVar4;
    int iVar5;

    if (nSNRPadID >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n","DrvSensorDeInit",nSNRPadID);
        return -1;
    }
    if (gDrvSensorCtx[nSNRPadID].nPlaneMode != 0)
    {
        ppmVar4 = gDrvSensorCtx[nSNRPadID].pSensorHandle;
        for (iVar5 = 0; iVar5 < 3; iVar5++)
        {
            ppmVar4 = ppmVar4 + 1;
            p_Var3 = *ppmVar4;
            if ((p_Var3 != NULL) && (p_Var3->pCus_sensor_poweroff != NULL))
                (*p_Var3->pCus_sensor_poweroff)(p_Var3,nSNRPadID);
        }
    }
    else
    {
        p_Var3 = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if ((p_Var3 != NULL) && (p_Var3->pCus_sensor_poweroff != NULL))
            (*p_Var3->pCus_sensor_poweroff)(p_Var3,nSNRPadID);
    }
    DrvSensorMonitor(nSNRPadID,0);
    return 0;
}

s32 DrvSensorSetPlaneMode(u32 nSNRPadID, u32 nEnable)
{
    if (nSNRPadID >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }
    gDrvSensorCtx[nSNRPadID].nPlaneMode = nEnable;
    return 0;
}

s32 DrvSensorGetPlaneMode(u32 nSNRPadID, u32 *nPlaneMode)
{
    if (nSNRPadID >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }
    *nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    return 0;
}

s32 DrvSensorGetPlaneInfo(u32 nSNRPadID, u32 nPlaneID, SensorPlaneInfo_t *pInfo)
{
    int iVar2;
    u32 uVar3;
    SensorBayerID_e SVar4;
    SensorRGBIRID_e SVar5;
    SensorDataPrec_e SVar6;
    SensorHDRMode_e SVar7;
    struct __ms_cus_sensor *p_Var8;
    s32 sVar9;

    if (2 < nSNRPadID)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n","DrvSensorGetPlaneInfo",nSNRPadID);
        return -1;
    }
    iVar2 = 0;
    if (gDrvSensorCtx[nSNRPadID].nPlaneMode != 0)
        iVar2 = nPlaneID + 1;
    p_Var8 = gDrvSensorCtx[nSNRPadID].pSensorHandle[iVar2];
    if (p_Var8 == NULL)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] No Sensor handle at plane %d\n","DrvSensorGetPlaneInfo",nPlaneID);
        return -2;
    }
    strcpy(pInfo->aModelID,p_Var8->model_id);
    pInfo->nSNRPadID = nSNRPadID;
    uVar3 = (p_Var8->video_res_supported).ulcur_res;
    pInfo->nWidth = (p_Var8->video_res_supported).res[uVar3].width;
    pInfo->nHeight = (p_Var8->video_res_supported).res[uVar3].height;
    pInfo->nMaxFps = (p_Var8->video_res_supported).res[uVar3].max_fps;
    pInfo->nMinFps = (p_Var8->video_res_supported).res[uVar3].min_fps;
    pInfo->nCropStartX = (p_Var8->video_res_supported).res[uVar3].crop_start_x;
    pInfo->nCropStartY = (p_Var8->video_res_supported).res[uVar3].crop_start_y;
    switch (p_Var8->bayer_id)
    {
        case CUS_BAYER_RG:
            SVar4 = SENSOR_BAYER_RG;
            break;
        case CUS_BAYER_GR:
            SVar4 = SENSOR_BAYER_GR;
            break;
        case CUS_BAYER_BG:
            SVar4 = SENSOR_BAYER_BG;
            break;
        case CUS_BAYER_GB:
            SVar4 = SENSOR_BAYER_GB;
            break;
        default:
            SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] Not Support eBayerID %d\n","DrvSensorGetPlaneInfo",p_Var8->bayer_id);
            goto LAB_00032a94;
    }
    pInfo->eBayerID = SVar4;
LAB_00032a94:
    switch (p_Var8->RGBIR_id)
    {
        case CUS_RGBIR_NONE:
            SVar5 = SENSOR_RGBIR_NONE;
            break;
        case CUS_RGBIR_R0:
            SVar5 = SENSOR_RGBIR_R0;
            break;
        case CUS_RGBIR_G0:
            SVar5 = SENSOR_RGBIR_G0;
            break;
        case CUS_RGBIR_B0:
            SVar5 = SENSOR_RGBIR_B0;
            break;
        case CUS_RGBIR_G1:
            SVar5 = SENSOR_RGBIR_G1;
            break;
        case CUS_RGBIR_G2:
            SVar5 = SENSOR_RGBIR_G2;
            break;
        case CUS_RGBIR_I0:
            SVar5 = SENSOR_RGBIR_I0;
            break;
        case CUS_RGBIR_G3:
            SVar5 = SENSOR_RGBIR_G3;
            break;
        case CUS_RGBIR_I1:
            SVar5 = SENSOR_RGBIR_I1;
            break;
        default:
            SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] Not Support RGBIR_id %d\n","DrvSensorGetPlaneInfo",p_Var8->RGBIR_id);
            goto LAB_00032acc;
    }
    pInfo->eRGBIRID = SVar5;
LAB_00032acc:
    switch (p_Var8->data_prec)
    {
        case CUS_DATAPRECISION_8:
            SVar6 = SENSOR_FMT_RGB_BAYER8;
            break;
        case CUS_DATAPRECISION_10:
            SVar6 = SENSOR_FMT_RGB_BAYER10;
            break;
        case CUS_DATAPRECISION_16:
            SVar6 = SENSOR_FMT_RGB_BAYER16;
            break;
        case CUS_DATAPRECISION_12:
            SVar6 = SENSOR_FMT_RGB_BAYER12;
            break;
        case CUS_DATAPRECISION_14:
            SVar6 = SENSOR_FMT_RGB_BAYER14;
            break;
        default:
            SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] Not Support data_prec %d\n","DrvSensorGetPlaneInfo",p_Var8->data_prec);
            goto LAB_00032b14;
    }
    pInfo->eDataPrec = SVar6;
LAB_00032b14:
    if (p_Var8->sif_bus != CUS_SENIF_BUS_MIPI)
    {
        if (p_Var8->sif_bus == CUS_SENIF_BUS_PARL)
        {
            pInfo->nVCNum = 0;
            pInfo->u8RgbOrYuv = pInfo->eBayerID < 4;
        }
        else
        {
            pInfo->eHDRMode = SENSOR_HDR_MODE_NONE;
            pInfo->nVCNum = 0;
            pInfo->u8RgbOrYuv = 0;
            uVar3 = (p_Var8->interface_attr).attr_bt656.bt656_yuv_order;
            if (uVar3 != 0)
            {
                pInfo->eYuvOder = SENSOR_YUV_ORDER_YUYV;
                if ((uVar3 != 1) && (SNRIFLogGetEn() & 0x2) != 0)
                    CamOsPrintf("bt656 yuv order support default\n");
                goto LAB_00032b76;
            }
        }
        pInfo->eYuvOder = SENSOR_YUV_ORDER_UYVY;
        goto LAB_00032b76;
    }
    switch ((p_Var8->interface_attr).attr_mipi.mipi_hdr_mode)
    {
        case CUS_HDR_MODE_NONE:
            SVar7 = SENSOR_HDR_MODE_NONE;
            break;
        case CUS_HDR_MODE_SONY_DOL:
            SVar7 = SENSOR_HDR_MODE_SONY_DOL;
            break;
        case CUS_HDR_MODE_DCG:
            SVar7 = SENSOR_HDR_MODE_DCG;
            break;
        case CUS_HDR_MODE_EMBEDDED_RAW8:
            SVar7 = SENSOR_HDR_MODE_EMBEDDED_RAW8;
            break;
        case CUS_HDR_MODE_EMBEDDED_RAW10:
            SVar7 = SENSOR_HDR_MODE_EMBEDDED_RAW10;
            break;
        case CUS_HDR_MODE_EMBEDDED_RAW12:
            SVar7 = SENSOR_HDR_MODE_EMBEDDED_RAW12;
            break;
        case CUS_HDR_MODE_EMBEDDED_RAW16:
            SVar7 = SENSOR_HDR_MODE_EMBEDDED_RAW16;
            break;
        default:
            SNRIF_DMSG(SNRIF_LOG_WRN, "HDR mode not support\n");
            goto LAB_00032b56;
    }
    pInfo->eHDRMode = SVar7;
LAB_00032b56:
    uVar3 = (p_Var8->interface_attr).attr_mipi.mipi_yuv_order;
    if (uVar3 == 0)
    {
        pInfo->eYuvOder = SENSOR_YUV_ORDER_UYVY;
    }
    else
    {
        pInfo->eYuvOder = SENSOR_YUV_ORDER_YUYV;
        if ((uVar3 != 1) && (SNRIFLogGetEn() & 0x2) != 0)
            CamOsPrintf("mipi yuv order support default\n");
    }
    pInfo->u8RgbOrYuv = (u8)(p_Var8->interface_attr).attr_mipi.mipi_data_format;
    pInfo->nVCNum = (p_Var8->interface_attr).attr_mipi.mipi_hdr_virtual_channel_num;
LAB_00032b76:
    pInfo->nAEGainDelay = p_Var8->ae_gain_delay;
    pInfo->nAEShutterDelay = p_Var8->ae_shutter_delay;
    pInfo->nAEGainCtrlNum = p_Var8->ae_gain_ctrl_num;
    pInfo->nAEShutterCtrlNum = p_Var8->ae_shutter_ctrl_num;
    if (p_Var8->pCus_sensor_GetAEUSecs != NULL)
    {
        sVar9 = 0;
        (*p_Var8->pCus_sensor_GetAEUSecs)(p_Var8,&pInfo->u32ShutterUs);
    }
    else
    {
        pInfo->u32ShutterUs = 0;
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] NOT support sensor handle of get shutter!!\n","DrvSensorGetPlaneInfo");
        sVar9 = -2;
    }
    if (p_Var8->pCus_sensor_GetAEGain != NULL)
    {
        (*p_Var8->pCus_sensor_GetAEGain)(p_Var8,&pInfo->u32SensorGainX1024);
    }
    else
    {
        pInfo->u32SensorGainX1024 = 0x400;
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] NOT support sensor handle of get gain!!\n","DrvSensorGetPlaneInfo");
        sVar9 = -2;
    }
    pInfo->u32CompGain = 0x400;
    return sVar9;
}

s32 DrvSensorGetPlaneInfoByChn(u32 nChn, SensorPlaneInfo_t *pInfo)
{
    u8 uStack_14_2;
    u8 uStack_14_3;

    DrvVif_GetDev2SNRPadID ((u8)((nChn << 0x16) >> 0x18),&uStack_14_3,&uStack_14_2);
    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d\n",__FUNCTION__,(nChn & 0x3ff) >> 2, uStack_14_3);
    return DrvSensorGetPlaneInfo(uStack_14_3,uStack_14_2,pInfo);
}

s32 DrvSensorRelease(u32 nSNRPadID)
{
    u32 i;
    u32 nOffset;

    if (nSNRPadID >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }
    if (gDrvSensorCtx[nSNRPadID].pSensorHandle[0])
    {
        CamOsMutexDestroy(&gDrvSensorCtx[nSNRPadID].mutex);
        gDrvSensorCtx[nSNRPadID].pSensorHandle[0]->i2c_bus = NULL;
        gDrvSensorCtx[nSNRPadID].pSensorHandle[0] = NULL;
        gDrvSensorCtx[nSNRPadID].SensorInitCallback[0] = NULL;
    }
    for (i = 0; i < 3; i++)
    {
        nOffset = i + 1;
        if (gDrvSensorCtx[nSNRPadID].pSensorHandle[nOffset])
        {
            gDrvSensorCtx[nSNRPadID].pSensorHandle[nOffset]->i2c_bus = NULL;
            gDrvSensorCtx[nSNRPadID].pSensorHandle[nOffset] = NULL;
            gDrvSensorCtx[nSNRPadID].SensorInitCallback[nOffset] = NULL;
        }
    }
    gDrvSensorCtx[nSNRPadID].nPlaneMode = 0;
    return 0;
}

u32 DrvSensorTryShutter(u32 nChn, u32 us)
{
    u32 uVar2;
    struct __ms_cus_sensor *p_Var3;
    u8 uStack_1c_2;
    u8 uStack_1c_3;

    uVar2 = nChn & 0x3ff;
    DrvVif_GetDev2SNRPadID ((u8)((nChn << 0x16) >> 0x18),&uStack_1c_3,&uStack_1c_2);
    if (SNRIFLogGetEn() & 0x8)
    {
        nChn = uStack_1c_2;
        CamOsPrintf("[%s]nDevID %d, nSNRPadID %d, nPlane %d\n", __FUNCTION__, uVar2 >> 2, uStack_1c_3, nChn);
    }
    uVar2 = uStack_1c_3;
    if (uVar2 >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n","DrvSensorTryShutter",uStack_1c_3);
        us = 0xffffffff;
    }
    else
    {
        p_Var3 = (gDrvSensorCtx[uVar2].nPlaneMode != 0) ? gDrvSensorCtx[uVar2].pSensorHandle[(uStack_1c_2) + 1] : gDrvSensorCtx[uVar2].pSensorHandle[0];
        if ((p_Var3 != NULL) && (p_Var3->pCus_sensor_TryAEShutter != NULL))
        {
            CamOsMutexLock(&gDrvSensorCtx[(short)uStack_1c_3].mutex);
            us = (*p_Var3->pCus_sensor_TryAEShutter)(p_Var3,us);
            CamOsMutexUnlock(&gDrvSensorCtx[(short)uStack_1c_3].mutex);
        }
    }
    return us;
}

s32 DrvSensorSetUs(u32 nChn, u32 us)
{
    struct __ms_cus_sensor *p_Var3;
    u8 local_22;
    u8 local_21;

    DrvVif_GetDev2SNRPadID((u8)((nChn << 0x16) >> 0x18),&local_21,&local_22);
    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d, nPlane %d\n","DrvSensorSetUs",(nChn & 0x3ff) >> 2, local_21,local_22);
    if ((local_21) >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n","DrvSensorSetUs",local_21);
    }
    else
    {
        p_Var3 = (gDrvSensorCtx[(local_21)].nPlaneMode != 0) ? gDrvSensorCtx[(local_21)].pSensorHandle[local_22 + 1] : gDrvSensorCtx[(local_21)].pSensorHandle[0];
        if (p_Var3 == NULL)
            return 0;
        if (p_Var3->pCus_sensor_SetAEUSecs == NULL)
            return 0;
        CamOsMutexLock(&gDrvSensorCtx[(short)local_21].mutex);
        if (((*p_Var3->pCus_sensor_SetAEUSecs)(p_Var3,us)) == 0)
        {
            CamOsMutexUnlock(&gDrvSensorCtx[(short)local_21].mutex);
            return 0;
        }
        CamOsMutexUnlock(&gDrvSensorCtx[(short)local_21].mutex);
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor set shutter error!\n","DrvSensorSetUs");
    }
    return -1;
}

s32 DrvSensorGetUs(u32 nChn, u32 *us)
{
    struct __ms_cus_sensor *p_Var4;
    u32 local_1c;
    u8 uStack_20_2;
    u8 uStack_20_3;

    local_1c = 0;
    DrvVif_GetDev2SNRPadID ((u8)((nChn << 0x16) >> 0x18),&uStack_20_3,&uStack_20_2);
    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d, nPlane %d\n","DrvSensorGetUs",(nChn & 0x3ff) >> 2, uStack_20_3,uStack_20_2);
    if ((uStack_20_3) >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n","DrvSensorGetUs",uStack_20_3);
        return -1;
    }
    p_Var4 = (gDrvSensorCtx[(uStack_20_3)].nPlaneMode != 0) ? gDrvSensorCtx[(uStack_20_3)].pSensorHandle[(uStack_20_2) + 1] : gDrvSensorCtx[(uStack_20_3)].pSensorHandle[0];
    if ((p_Var4 != NULL) && (p_Var4->pCus_sensor_GetAEUSecs != NULL))
    {
        CamOsMutexLock(&gDrvSensorCtx[(short)uStack_20_3].mutex);
        if (((*p_Var4->pCus_sensor_GetAEUSecs)(p_Var4,&local_1c)) != 0)
        {
            CamOsMutexUnlock(&gDrvSensorCtx[(short)uStack_20_3].mutex);
            SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor get shutter error!\n","DrvSensorGetUs");
            return -1;
        }
        CamOsMutexUnlock(&gDrvSensorCtx[(short)uStack_20_3].mutex);
    }
    *us = local_1c;
    return 0;
}

s32 DrvSensorSetGain(u32 nChn, u32 gain)
{
    struct __ms_cus_sensor *p_Var3;
    u8 local_22;
    u8 local_21;

    DrvVif_GetDev2SNRPadID((u8)((nChn << 0x16) >> 0x18),&local_21,&local_22);
    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d, nPlane %d\n","DrvSensorSetGain",(nChn & 0x3ff) >> 2, local_21,local_22);
    if ((local_21) >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n","DrvSensorSetGain",local_21);
    }
    else
    {
        p_Var3 = (gDrvSensorCtx[(local_21)].nPlaneMode != 0) ? gDrvSensorCtx[(local_21)].pSensorHandle[local_22 + 1] : gDrvSensorCtx[(local_21)].pSensorHandle[0];
        if (p_Var3 == NULL)
            return 0;
        if (p_Var3->pCus_sensor_SetAEGain == NULL)
            return 0;
        CamOsMutexLock(&gDrvSensorCtx[(short)local_21].mutex);
        if (((*p_Var3->pCus_sensor_SetAEGain)(p_Var3,gain)) == 0)
        {
            CamOsMutexUnlock(&gDrvSensorCtx[(short)local_21].mutex);
            return 0;
        }
        CamOsMutexUnlock(&gDrvSensorCtx[(short)local_21].mutex);
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor set gain error!\n","DrvSensorSetGain");
    }
    return -1;
}

u32 DrvSensorTryGain(u32 nChn, u32 gain)
{
    u32 uVar2;
    struct __ms_cus_sensor *p_Var3;
    u8 uStack_1c_2;
    u8 uStack_1c_3;

    uVar2 = nChn & 0x3ff;
    DrvVif_GetDev2SNRPadID ((u8)((nChn << 0x16) >> 0x18),&uStack_1c_3,&uStack_1c_2);
    if (SNRIFLogGetEn() & 0x8)
    {
        nChn = uStack_1c_2;
        CamOsPrintf("[%s]nDevID %d, nSNRPadID %d, nPlane %d\n", __FUNCTION__, uVar2 >> 2, uStack_1c_3, nChn);
    }
    uVar2 = uStack_1c_3;
    if (uVar2 >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n","DrvSensorTryGain",uStack_1c_3);
        gain = 0xffffffff;
    }
    else
    {
        p_Var3 = (gDrvSensorCtx[uVar2].nPlaneMode != 0) ? gDrvSensorCtx[uVar2].pSensorHandle[(uStack_1c_2) + 1] : gDrvSensorCtx[uVar2].pSensorHandle[0];
        if ((p_Var3 != NULL) && (p_Var3->pCus_sensor_TryAEGain != NULL))
        {
            CamOsMutexLock(&gDrvSensorCtx[(short)uStack_1c_3].mutex);
            gain = (*p_Var3->pCus_sensor_TryAEGain)(p_Var3,gain);
            CamOsMutexUnlock(&gDrvSensorCtx[(short)uStack_1c_3].mutex);
        }
    }
    return gain;
}

s32 DrvSensorGetGain(u32 nChn, u32 *gain)
{
    struct __ms_cus_sensor *p_Var3;
    u32 local_1c;
    u8 uStack_20_2;
    u8 uStack_20_3;

    local_1c = 0x400;
    DrvVif_GetDev2SNRPadID ((u8)((nChn << 0x16) >> 0x18),&uStack_20_3,&uStack_20_2);
    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d, nPlane %d\n","DrvSensorGetGain",(nChn & 0x3ff) >> 2, uStack_20_3,uStack_20_2);
    if ((uStack_20_3) >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n","DrvSensorGetGain",uStack_20_3);
    }
    else
    {
        p_Var3 = (gDrvSensorCtx[(uStack_20_3)].nPlaneMode != 0) ? gDrvSensorCtx[(uStack_20_3)].pSensorHandle[(uStack_20_2) + 1] : gDrvSensorCtx[(uStack_20_3)].pSensorHandle[0];
        if (p_Var3 != NULL)
        {
            if (p_Var3->pCus_sensor_GetAEGain == NULL)
                return -2;
            CamOsMutexLock(&gDrvSensorCtx[(short)uStack_20_3].mutex);
            if (((*p_Var3->pCus_sensor_GetAEGain)(p_Var3,&local_1c)) == 0)
            {
                CamOsMutexUnlock(&gDrvSensorCtx[(short)uStack_20_3].mutex);
                *gain = local_1c;
                return 0;
            }
            CamOsMutexUnlock(&gDrvSensorCtx[(short)uStack_20_3].mutex);
            SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor get gain error!\n","DrvSensorGetGain");
        }
    }
    return -1;
}

s32 DrvSensorSetOrien(u32 nSNRPadID, SensorIfOrit_e eOrit)
{
    int iVar3;
    ms_cus_sensor **ppmVar4;
    struct __ms_cus_sensor *p_Var6;
    int iVar7;

    if (nSNRPadID >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n",__FUNCTION__,nSNRPadID);
        return -1;
    }
    iVar3 = nSNRPadID * 0x60;
    if (gDrvSensorCtx[nSNRPadID].nPlaneMode != 0)
    {
        ppmVar4 = gDrvSensorCtx[nSNRPadID].pSensorHandle;
        for (iVar7 = 0; iVar7 < 3; iVar7++)
        {
            ppmVar4 = ppmVar4 + 1;
            p_Var6 = *ppmVar4;
            if ((p_Var6 != NULL) && (p_Var6->pCus_sensor_SetOrien != NULL) )
            {
                CamOsMutexLock(iVar3 + (int)&gDrvSensorCtx[0].mutex);
                if (((*p_Var6->pCus_sensor_SetOrien)(p_Var6,eOrit)) != 0)
                {
                    CamOsMutexUnlock(iVar3 + (int)&gDrvSensorCtx[0].mutex);
                    SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor set orient error!\n",__FUNCTION__);
                    return -1;
                }
                CamOsMutexUnlock(iVar3 + (int)&gDrvSensorCtx[0].mutex);
            }
        }
    }
    else
    {
        p_Var6 = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if ((p_Var6 != NULL) && (p_Var6->pCus_sensor_SetOrien != NULL))
        {
            CamOsMutexLock(iVar3 + (int)&gDrvSensorCtx[0].mutex);
            iVar7 = (*p_Var6->pCus_sensor_SetOrien)(p_Var6,eOrit);
            if (iVar7 != 0)
            {
                CamOsMutexUnlock(iVar3 + (int)&gDrvSensorCtx[0].mutex);
                SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor set orient error!\n",__FUNCTION__);
                return -1;
            }
            CamOsMutexUnlock(iVar3 + (int)&gDrvSensorCtx[0].mutex);
            return 0;
        }
    }
    return 0;
}

s32 DrvSensorGetOrien(u32 nSNRPadID, SensorIfOrit_e *eOrit)
{
    struct __ms_cus_sensor *p_Var3;
    ms_cus_sensor **ppmVar4;
    int iVar5;
    CUS_CAMSENSOR_ORIT local_1c;

    iVar5 = 0;
    local_1c = CUS_ORIT_M0F0;
    if (nSNRPadID >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n",__FUNCTION__,nSNRPadID);
        return -1;
    }
    if (gDrvSensorCtx[nSNRPadID].nPlaneMode != 0)
    {
        ppmVar4 = gDrvSensorCtx[nSNRPadID].pSensorHandle;
        do
        {
            ppmVar4 = ppmVar4 + 1;
            p_Var3 = *ppmVar4;
            iVar5 = iVar5 + 1;
            if ((p_Var3 != NULL) && (p_Var3->pCus_sensor_GetOrien != NULL))
            {
                iVar5 = (*p_Var3->pCus_sensor_GetOrien)(p_Var3,&local_1c);
                goto LAB_0003220c;
            }
        } while (iVar5 != 3);
    }
    else
    {
        p_Var3 = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if ((p_Var3 != NULL) && (p_Var3->pCus_sensor_GetOrien != NULL))
        {
            iVar5 = (*p_Var3->pCus_sensor_GetOrien)(p_Var3,&local_1c);
        LAB_0003220c:
            if (iVar5 != 0)
            {
                SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor get orient error!\n",__FUNCTION__);
                return -1;
            }
        }
    }
    *eOrit = local_1c;
    return 0;
}

s32 DrvSensorSetFPS(u32 nSNRPadID, u32 fps)
{
    int iVar3;
    ms_cus_sensor **ppmVar4;
    struct __ms_cus_sensor *p_Var6;
    int iVar7;

    if (nSNRPadID >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n",__FUNCTION__,nSNRPadID);
        return -1;
    }
    iVar3 = nSNRPadID * 0x60;
    if (gDrvSensorCtx[nSNRPadID].nPlaneMode != 0)
    {
        ppmVar4 = gDrvSensorCtx[nSNRPadID].pSensorHandle;
        for (iVar7 = 0; iVar7 < 3; iVar7++)
        {
            ppmVar4 = ppmVar4 + 1;
            p_Var6 = *ppmVar4;
            if ((p_Var6 != NULL) && (p_Var6->pCus_sensor_SetFPS != NULL))
            {
                CamOsMutexLock(iVar3 + (int)&gDrvSensorCtx[0].mutex);
                if (((*p_Var6->pCus_sensor_SetFPS)(p_Var6,fps)) != 0)
                {
                    CamOsMutexUnlock(iVar3 + (int)&gDrvSensorCtx[0].mutex);
                    SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor set fps error!\n",__FUNCTION__);
                    return -1;
                }
                CamOsMutexUnlock(iVar3 + (int)&gDrvSensorCtx[0].mutex);
            }
        }
    }
    else
    {
        p_Var6 = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if ((p_Var6 != NULL) && (p_Var6->pCus_sensor_SetFPS != NULL))
        {
            CamOsMutexLock(iVar3 + (int)&gDrvSensorCtx[0].mutex);
            iVar7 = (*p_Var6->pCus_sensor_SetFPS)(p_Var6,fps);
            if (iVar7 != 0)
            {
                CamOsMutexUnlock(iVar3 + (int)&gDrvSensorCtx[0].mutex);
                SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor set fps error!\n",__FUNCTION__);
                return -1;
            }
            CamOsMutexUnlock(iVar3 + (int)&gDrvSensorCtx[0].mutex);
            return 0;
        }
    }
    return 0;
}

s32 DrvSensorGetFPS(u32 nSNRPadID, u32 *fps)
{
    ms_cus_sensor *pSensor;
    u32 nPlane;

    if (nSNRPadID >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }
    if (gDrvSensorCtx[nSNRPadID].nPlaneMode)
    {
        for (nPlane = 0; nPlane < 3; nPlane++)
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

s32 DrvSensorSwitchId(u32 nSNRPadID, u32 SensorId)
{
    int iVar3;
    ms_cus_sensor **ppmVar4;
    struct __ms_cus_sensor *p_Var6;
    int iVar7;
    int i;
    u8 u8DevID = 0;
    u8 u8PlaneID = 0;

    if (nSNRPadID >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n",__FUNCTION__,nSNRPadID);
        return -1;
    }
    iVar3 = nSNRPadID * 0x60;
    if (!gSwitchDevIDReady)
    {
        for (i = 0; i < 3; i++)
        {
            DrvVif_SNRPad2DevID((u8)i, &u8DevID, &u8PlaneID);
            gDrvSensorCtx[i].u8DevID = u8DevID;
        }
        gSwitchDevIDReady = 1;
    }
    gDrvSwitchSensorInfo = nSNRPadID;
    if (gDrvSensorCtx[nSNRPadID].nPlaneMode != 0)
    {
        ppmVar4 = gDrvSensorCtx[nSNRPadID].pSensorHandle;
        for (iVar7 = 0; iVar7 < 3; iVar7++)
        {
            ppmVar4 = ppmVar4 + 1;
            p_Var6 = *ppmVar4;
            if ((p_Var6 != NULL) && (p_Var6->pCus_sensor_SwitchgSensorId != NULL))
            {
                CamOsMutexLock(iVar3 + (int)&gDrvSensorCtx[0].mutex);
                if (((*p_Var6->pCus_sensor_SwitchgSensorId)(p_Var6,SensorId)) != 0)
                {
                    CamOsMutexUnlock(iVar3 + (int)&gDrvSensorCtx[0].mutex);
                    return -1;
                }
                CamOsMutexUnlock(iVar3 + (int)&gDrvSensorCtx[0].mutex);
            }
        }
    }
    else
    {
        p_Var6 = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if ((p_Var6 != NULL) && (p_Var6->pCus_sensor_SwitchgSensorId != NULL))
        {
            CamOsMutexLock(iVar3 + (int)&gDrvSensorCtx[0].mutex);
            iVar7 = (*p_Var6->pCus_sensor_SwitchgSensorId)(p_Var6,SensorId);
            if (iVar7 != 0)
            {
                CamOsMutexUnlock(iVar3 + (int)&gDrvSensorCtx[0].mutex);
                return -1;
            }
            CamOsMutexUnlock(iVar3 + (int)&gDrvSensorCtx[0].mutex);
            return 0;
        }
    }
    return 0;
}

s32 DrvSensorGetCurSwitchId(u32 nSNRPadID, u32 *pu32SensorId)
{
    int iVar3;
    ms_cus_sensor **ppmVar4;
    struct __ms_cus_sensor *p_Var6;
    int iVar7;

    if (nSNRPadID >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n",__FUNCTION__,nSNRPadID);
        return -1;
    }
    iVar3 = nSNRPadID * 0x60;
    if (gDrvSensorCtx[nSNRPadID].nPlaneMode != 0)
    {
        ppmVar4 = gDrvSensorCtx[nSNRPadID].pSensorHandle;
        for (iVar7 = 0; iVar7 < 3; iVar7++)
        {
            ppmVar4 = ppmVar4 + 1;
            p_Var6 = *ppmVar4;
            if ((p_Var6 != NULL) && (p_Var6->pCus_sensor_GetCurSwtichSensorId != NULL ))
            {
                CamOsMutexLock(iVar3 + (int)&gDrvSensorCtx[0].mutex);
                if (((*p_Var6->pCus_sensor_GetCurSwtichSensorId)(p_Var6,pu32SensorId)) != 0)
                {
                    CamOsMutexUnlock(iVar3 + (int)&gDrvSensorCtx[0].mutex);
                    return -1;
                }
                CamOsMutexUnlock(iVar3 + (int)&gDrvSensorCtx[0].mutex);
            }
        }
    }
    else
    {
        p_Var6 = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if ((p_Var6 != NULL) && (p_Var6->pCus_sensor_GetCurSwtichSensorId != NULL))
        {
            CamOsMutexLock(iVar3 + (int)&gDrvSensorCtx[0].mutex);
            iVar7 = (*p_Var6->pCus_sensor_GetCurSwtichSensorId)(p_Var6,pu32SensorId);
            if (iVar7 != 0)
            {
                CamOsMutexUnlock(iVar3 + (int)&gDrvSensorCtx[0].mutex);
                return -1;
            }
            CamOsMutexUnlock(iVar3 + (int)&gDrvSensorCtx[0].mutex);
            return 0;
        }
    }
    return 0;
}

s32 DrvSensorAeNotify(u32 nChn, SensorNotifyType_e eStage)
{
    int iVar3;
    int iVar4;
    struct __ms_cus_sensor *p_Var5;
    u8 local_22;
    u8 local_21;

    DrvVif_GetDev2SNRPadID((u8)((nChn << 0x16) >> 0x18),&local_21,&local_22);
    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d, nPlane %d\n",__FUNCTION__,(nChn & 0x3ff) >> 2, local_21,local_22);
    if ((local_21) >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n",__FUNCTION__,local_21);
        return -1;
    }
    if (gDrvSensorCtx[(local_21)].nPlaneMode != 0)
    {
        p_Var5 = gDrvSensorCtx[(local_21)].pSensorHandle[local_22 + 1];
        if (p_Var5 != NULL)
        {
            if (p_Var5->pCus_sensor_AEStatusNotify == NULL)
                return 0;
            CamOsMutexLock((short)local_21 * 0x60 + (int)&gDrvSensorCtx[0].mutex);
            iVar3 = (*p_Var5->pCus_sensor_AEStatusNotify)(p_Var5,eStage);
            goto LAB_000330d4;
        }
    }
    else
    {
        p_Var5 = gDrvSensorCtx[(local_21)].pSensorHandle[0];
        if (p_Var5 == NULL)
            return 0;
        if (p_Var5->pCus_sensor_AEStatusNotify == NULL)
            return 0;
        CamOsMutexLock((short)local_21 * 0x60 + (int)&gDrvSensorCtx[0].mutex);
        iVar3 = (*p_Var5->pCus_sensor_AEStatusNotify)(p_Var5,eStage);
    LAB_000330d4:
        iVar4 = (short)local_21 * 0x60 + (int)&gDrvSensorCtx[0].mutex;
        if (iVar3 < 0)
        {
            CamOsMutexUnlock(iVar4);
            SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor set ae status notify error!\n",__FUNCTION__);
            return -1;
        }
        CamOsMutexUnlock(iVar4);
    }
    return 0;
}

s32 DrvSensorGetAEMinMaxGain(u32 nChn, u32 *min, u32 *max)
{
    struct __ms_cus_sensor *p_Var2;
    u8 local_1a;
    u8 local_19;
    u32 local_18;
    u32 local_14;

    local_18 = 0;
    local_14 = 0;
    DrvVif_GetDev2SNRPadID((u8)((nChn << 0x16) >> 0x18),&local_19,&local_1a);
    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d, nPlane %d\n",__FUNCTION__, (nChn & 0x3ff) >> 2,local_19,local_1a);
    if ((local_19) >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n",__FUNCTION__,local_19);
    }
    else
    {
        p_Var2 = (gDrvSensorCtx[(local_19)].nPlaneMode != 0) ? gDrvSensorCtx[(local_19)].pSensorHandle[local_1a + 1] : gDrvSensorCtx[(local_19)].pSensorHandle[0];
        if (((p_Var2 == NULL) || (p_Var2->pCus_sensor_GetAEMinMaxGain == NULL )) || (*p_Var2->pCus_sensor_GetAEMinMaxGain)(p_Var2,&local_14,&local_18) == 0)
        {
            *min = local_14;
            *max = local_18;
            return 0;
        }
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor get ae gain info error!\n",__FUNCTION__);
    }
    return -1;
}

s32 DrvSensorGetShutterInfo(u32 nChn, SensorShutterInfo_t *info)
{
    struct __ms_cus_sensor *p_Var2;
    u8 local_22;
    u8 local_21;
    CUS_SHUTTER_INFO cus_info;

    DrvVif_GetDev2SNRPadID((u8)((nChn << 0x16) >> 0x18),&local_21,&local_22);
    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d, nPlane %d\n",__FUNCTION__, (nChn & 0x3ff) >> 2,local_21,local_22);
    if ((local_21) >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n",__FUNCTION__,local_21);
    }
    else
    {
        memset(&cus_info,0,0x10);
        p_Var2 = (gDrvSensorCtx[(local_21)].nPlaneMode != 0) ? gDrvSensorCtx[(local_21)].pSensorHandle[local_22 + 1] : gDrvSensorCtx[(local_21)].pSensorHandle[0];
        if (((p_Var2 == NULL) || (p_Var2->pCus_sensor_GetShutterInfo == NULL)) || (*p_Var2->pCus_sensor_GetShutterInfo)(p_Var2,&cus_info) == 0)
        {
            info->length = cus_info.length;
            info->max = cus_info.max;
            info->min = cus_info.min;
            info->step = cus_info.step;
            return 0;
        }
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor get ae shutter info error!\n",__FUNCTION__);
    }
    return -1;
}

s32 DrvSensorGetInfo(u32 nSNRPadID, SensorInfo_t *pInfo)
{
    char *pcVar2;
    int iVar3;
    ms_cus_sensor **ppmVar4;
    CUS_HDR_MODE CVar5;
    SensorIfBusType_e SVar6;
    ms_cus_sensor *pmVar7;

    if (nSNRPadID >= 3)
    {
        if (!(SNRIFLogGetEn() & 0x2))
            return -1;
        pcVar2 = "[%s] nSNRPadID%d over range!\n";
        CamOsPrintf(pcVar2,__FUNCTION__,nSNRPadID);
        return -1;
    }
    iVar3 = 0;
    ppmVar4 = gDrvSensorCtx[nSNRPadID].pSensorHandle;
LAB_00032284:
    pmVar7 = *ppmVar4;
    if (pmVar7 == NULL)
    {
        iVar3 = iVar3 + 1;
        ppmVar4 = ppmVar4 + 1;
        if (iVar3 == 4)
        {
            if (!(SNRIFLogGetEn() & 0x2))
                return -1;
            pcVar2 = "[%s]  No sensor handle at nSNRPadID %d\n";
            CamOsPrintf(pcVar2,__FUNCTION__,nSNRPadID);
            return -1;
        }
        goto LAB_00032284;
    }
    switch (pmVar7->sif_bus)
    {
        case CUS_SENIF_BUS_PARL:
            pInfo->eIfBusType = SENSOR_SENIF_BUS_PARL;
            pInfo->eVsyncPol = pmVar7->VSYNC_POLARITY;
            pInfo->eHsyncPol = pmVar7->HSYNC_POLARITY;
            pInfo->ePclkPol = pmVar7->PCLK_POLARITY;
            goto LAB_000322b2;
        case CUS_SENIF_BUS_MIPI:
            pInfo->eIfBusType = SENSOR_SENIF_BUS_MIPI;
            (pInfo->uIfAttr).attr_parallel.parallel_reserved = (pmVar7->interface_attr).attr_parallel.parallel_reserved;
            (pInfo->uIfAttr).attr_mipi.mipi_data_format = (pmVar7->interface_attr).attr_mipi.mipi_data_format;
            (pInfo->uIfAttr).attr_mipi.mipi_yuv_order = (pmVar7->interface_attr).attr_mipi.mipi_yuv_order;
            (pInfo->uIfAttr).attr_mipi.mipi_hsync_mode = (pmVar7->interface_attr).attr_mipi.mipi_hsync_mode;
            (pInfo->uIfAttr).attr_mipi.mipi_sampling_delay = (pmVar7->interface_attr).attr_mipi.mipi_sampling_delay;
            goto LAB_000322b2;
        case CUS_SENIF_BUS_BT601:
            SVar6 = SENSOR_SENIF_BUS_BT601;
            break;
        case CUS_SENIF_BUS_BT656:
            SVar6 = SENSOR_SENIF_BUS_BT656;
            break;
        case CUS_SENIF_BUS_BT1120:
            SVar6 = SENSOR_SENIF_BUS_BT1120;
            break;
        default:
            SNRIF_DMSG(SNRIF_LOG_WRN, "[%s]  Error Bus Type %d\n",__FUNCTION__,pmVar7->sif_bus);
            goto LAB_000322b2;
    }
    pInfo->eIfBusType = SVar6;
LAB_000322b2:
    pInfo->nMclk = pmVar7->mclk;
    pInfo->nPixelSize = pmVar7->nPixelSize;
    pInfo->ePwdnPol = pmVar7->pwdn_POLARITY;
    pInfo->eRstPol = pmVar7->reset_POLARITY;
    pInfo->eVsyncPol = pmVar7->VSYNC_POLARITY;
    pInfo->eHsyncPol = pmVar7->HSYNC_POLARITY;
    pInfo->ePclkPol = pmVar7->PCLK_POLARITY;
    CVar5 = CUS_HDR_MODE_NONE;
    if (gDrvSensorCtx[nSNRPadID].pSensorHandle[1] != NULL)
        CVar5 = (gDrvSensorCtx[nSNRPadID].pSensorHandle[1]->interface_attr).attr_mipi.mipi_hdr_mode;
    pInfo->nPlaneCount = 0;
    ppmVar4 = gDrvSensorCtx[nSNRPadID].pSensorHandle;
    pInfo->eHDRSupport = CVar5;
    for (iVar3 = 0; iVar3 < 3; iVar3++)
    {
        ppmVar4 = ppmVar4 + 1;
        if (*ppmVar4 == NULL)
            return 0;
        pInfo->nPlaneCount = pInfo->nPlaneCount + 1;
    }
    return 0;
}

s32 DrvSensorSetRes(u32 nSNRPadID, u32 res_idx)
{
    struct __ms_cus_sensor *p_Var3;
    ms_cus_sensor **ppmVar5;
    int iVar6;

    if (nSNRPadID >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n",__FUNCTION__,nSNRPadID);
        return -1;
    }
    if (gDrvSensorCtx[nSNRPadID].nPlaneMode != 0)
    {
        ppmVar5 = gDrvSensorCtx[nSNRPadID].pSensorHandle;
        for (iVar6 = 0; iVar6 < 3; iVar6++)
        {
            ppmVar5 = ppmVar5 + 1;
            p_Var3 = *ppmVar5;
            if (((p_Var3 != NULL) && (p_Var3->pCus_sensor_SetVideoRes != NULL)) && (*p_Var3->pCus_sensor_SetVideoRes)(p_Var3,res_idx) != 0)
            {
                SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor set resolution error!\n",__FUNCTION__);
                return -1;
            }
        }
    }
    else
    {
        p_Var3 = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (((p_Var3 != NULL) && (p_Var3->pCus_sensor_SetVideoRes != NULL)) && (iVar6 = (*p_Var3->pCus_sensor_SetVideoRes)(p_Var3,res_idx), iVar6 != 0))
        {
            SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor set resolution error!\n",__FUNCTION__);
            return -1;
        }
    }
    return 0;
}

s32 DrvSensorQueryResCount(u32 nSNRPadID, u32 *count)
{
    struct __ms_cus_sensor *p_Var3;
    ms_cus_sensor **ppmVar4;
    int iVar5;
    u32 local_1c;

    iVar5 = 0;
    local_1c = 0;
    if (nSNRPadID >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n",__FUNCTION__,nSNRPadID);
        return -1;
    }
    if (gDrvSensorCtx[nSNRPadID].nPlaneMode != 0)
    {
        ppmVar4 = gDrvSensorCtx[nSNRPadID].pSensorHandle;
        do
        {
            ppmVar4 = ppmVar4 + 1;
            p_Var3 = *ppmVar4;
            iVar5 = iVar5 + 1;
            if ((p_Var3 != NULL) && (p_Var3->pCus_sensor_GetVideoResNum != NULL))
            {
                iVar5 = (*p_Var3->pCus_sensor_GetVideoResNum)(p_Var3,&local_1c);
                goto LAB_00034266;
            }
        } while (iVar5 != 3);
    }
    else
    {
        p_Var3 = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if ((p_Var3 != NULL) && (p_Var3->pCus_sensor_GetVideoResNum != NULL))
        {
            iVar5 = (*p_Var3->pCus_sensor_GetVideoResNum)(p_Var3,&local_1c);
        LAB_00034266:
            if (iVar5 != 0)
            {
                SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor query resolution counter error!\n",__FUNCTION__);
                return -1;
            }
        }
    }
    *count = local_1c;
    return 0;
}

s32 DrvSensorGetRes(u32 nSNRPadID, u32 res_idx, SensorCamRes_t *res)
{
    char *pcVar2;
    struct __ms_cus_sensor *p_Var3;
    ms_cus_sensor **ppmVar4;
    int iVar5;
    cus_camsensor_res *local_1c;

    iVar5 = 0;
    local_1c = NULL;
    if (nSNRPadID >= 3)
    {
        if (!(SNRIFLogGetEn() & 0x2))
            return -1;
        pcVar2 = "[%s] nSNRPadID%d over range!\n";
    }
    else
    {
        if (gDrvSensorCtx[nSNRPadID].nPlaneMode != 0)
        {
            ppmVar4 = gDrvSensorCtx[nSNRPadID].pSensorHandle;
            do
            {
                ppmVar4 = ppmVar4 + 1;
                p_Var3 = *ppmVar4;
                iVar5 = iVar5 + 1;
                if ((p_Var3 != NULL) && (p_Var3->pCus_sensor_GetVideoRes != NULL))
                {
                    iVar5 = (*p_Var3->pCus_sensor_GetVideoRes)(p_Var3,res_idx,&local_1c);
                    goto LAB_00034302;
                }
            } while (iVar5 != 3);
        }
        else
        {
            p_Var3 = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
            if ((p_Var3 != NULL) && (p_Var3->pCus_sensor_GetVideoRes != NULL))
            {
                iVar5 = (*p_Var3->pCus_sensor_GetVideoRes)(p_Var3,res_idx,&local_1c);
            LAB_00034302:
                if (iVar5 != 0)
                {
                    SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor get resolution error!\n", __FUNCTION__);
                    return -1;
                }
            }
        }
        if (local_1c != NULL)
        {
            res->width = local_1c->width;
            res->height = local_1c->height;
            res->max_fps = local_1c->max_fps;
            res->min_fps = local_1c->min_fps;
            res->crop_start_x = local_1c->crop_start_x;
            res->crop_start_y = local_1c->crop_start_y;
            res->nOutputWidth = local_1c->nOutputWidth;
            res->nOutputHeight = local_1c->nOutputHeight;
            strcpy(res->strResDesc,local_1c->strResDesc);
            res->nMinFrameLengthLine = local_1c->nMinFrameLengthLine;
            res->nRowTime = local_1c->nRowTime;
            return 0;
        }
        if (!(SNRIFLogGetEn() & 0x2))
            return -1;
        pcVar2 = "[%s] nSNRPadID%d no resolution info!\n";
    }
    CamOsPrintf(pcVar2,__FUNCTION__,nSNRPadID);
    return -1;
}

s32 DrvSensorGetCurRes(u32 nSNRPadID, u32 *cur_idx, SensorCamRes_t *res)
{
    char *pcVar2;
    struct __ms_cus_sensor *p_Var3;
    ms_cus_sensor **ppmVar4;
    int iVar5;
    u32 local_20;
    cus_camsensor_res *local_1c;

    iVar5 = 0;
    local_20 = 0;
    local_1c = NULL;
    if (nSNRPadID >= 3)
    {
        if (!(SNRIFLogGetEn() & 0x2))
            return -1;
        pcVar2 = "[%s] nSNRPadID%d over range!\n";
    }
    else
    {
        if (gDrvSensorCtx[nSNRPadID].nPlaneMode != 0)
        {
            ppmVar4 = gDrvSensorCtx[nSNRPadID].pSensorHandle;
            do
            {
                ppmVar4 = ppmVar4 + 1;
                p_Var3 = *ppmVar4;
                iVar5 = iVar5 + 1;
                if ((p_Var3 != NULL) && (p_Var3->pCus_sensor_GetCurVideoRes != NULL))
                {
                    iVar5 = (*p_Var3->pCus_sensor_GetCurVideoRes)(p_Var3,&local_20,&local_1c);
                    goto LAB_000343ea;
                }
            } while (iVar5 != 3);
        }
        else
        {
            p_Var3 = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
            if ((p_Var3 != NULL) && (p_Var3->pCus_sensor_GetCurVideoRes != NULL))
            {
                iVar5 = (*p_Var3->pCus_sensor_GetCurVideoRes)(p_Var3,&local_20,&local_1c);
            LAB_000343ea:
                if (iVar5 != 0)
                {
                    SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor get current resolution error!\n", __FUNCTION__);
                    return -1;
                }
            }
        }
        if (local_1c != NULL)
        {
            *cur_idx = local_20;
            res->width = local_1c->width;
            res->height = local_1c->height;
            res->max_fps = local_1c->max_fps;
            res->min_fps = local_1c->min_fps;
            res->crop_start_x = local_1c->crop_start_x;
            res->crop_start_y = local_1c->crop_start_y;
            res->nOutputWidth = local_1c->nOutputWidth;
            res->nOutputHeight = local_1c->nOutputHeight;
            strcpy(res->strResDesc,local_1c->strResDesc);
            res->nMinFrameLengthLine = local_1c->nMinFrameLengthLine;
            res->nRowTime = local_1c->nRowTime;
            return 0;
        }
        if (!(SNRIFLogGetEn() & 0x2))
            return -1;
        pcVar2 = "[%s] nSNRPadID%d no resolution info!\n";
    }
    CamOsPrintf(pcVar2,__FUNCTION__,nSNRPadID);
    return -1;
}

s32 DrvSensorGetID(u32 nSNRPadID, u32 *pSensorID)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    u32 nPlane;

    if (nSNRPadID >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < 3; nPlane++)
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

s32 DrvSensorCustFunction(u32 nSNRPadID, u32 nCmdID, void *pParam)
{
    struct __ms_cus_sensor *p_Var3;
    ms_cus_sensor **ppmVar5;
    int iVar6;

    if (nSNRPadID >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n",__FUNCTION__,nSNRPadID);
        return -1;
    }
    if (gDrvSensorCtx[nSNRPadID].nPlaneMode != 0)
    {
        ppmVar5 = gDrvSensorCtx[nSNRPadID].pSensorHandle;
        for (iVar6 = 0; iVar6 < 3; iVar6++)
        {
            ppmVar5 = ppmVar5 + 1;
            p_Var3 = *ppmVar5;
            if (((p_Var3 != NULL) && (p_Var3->pCus_sensor_CustDefineFunction != NULL)) && (*p_Var3->pCus_sensor_CustDefineFunction)(p_Var3,nCmdID,pParam) != 0)
            {
                SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor handle set cust function error!\n",__FUNCTION__);
                return -1;
            }
        }
    }
    else
    {
        p_Var3 = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (((p_Var3 != NULL) && (p_Var3->pCus_sensor_CustDefineFunction != NULL)) && (iVar6 = (*p_Var3->pCus_sensor_CustDefineFunction)(p_Var3,nCmdID,pParam), iVar6 != 0))
        {
            SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor handle set cust function error!\n",__FUNCTION__);
            return -1;
        }
    }
    return 0;
}

s32 DrvSensorGetBT656SrcType(u32 nSNRPadID, u32 nPlaneID, SensorAnadecSrcType_e *psrc_type)
{
    s32 sVar2;
    char *pcVar3;
    struct __ms_cus_sensor *p_Var4;
    SensorAnadecSrcType_e SVar6;
    CUS_SNR_ANADEC_SRC_TYPE local_14;

    local_14 = CUS_SNR_ANADEC_SRC_DISCNT;
    if (2 < nSNRPadID)
    {
        if (SNRIFLogGetEn() & 0x2)
        {
            pcVar3 = "[%s] nSNRPadID%d over range!\n";
            CamOsPrintf(pcVar3,__FUNCTION__,nSNRPadID);
            return -1;
        }
        return -1;
    }
    p_Var4 = (gDrvSensorCtx[nSNRPadID].nPlaneMode != 0) ? gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlaneID + 1] : gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
    if (p_Var4 != NULL && p_Var4->pCus_sensor_GetSrcType != NULL)
    {
        if (((*p_Var4->pCus_sensor_GetSrcType)(p_Var4,nPlaneID,&local_14)) != 0)
        {
            SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor handle get src type error!\n",__FUNCTION__);
            return -1;
        }
        switch (local_14)
        {
            case CUS_SNR_ANADEC_SRC_NO_READY:
                *psrc_type = SENSOR_ANADEC_SRC_NO_READY;
                return 0;
            case CUS_SNR_ANADEC_SRC_DISCNT:
                SVar6 = SENSOR_ANADEC_SRC_DISCNT;
                sVar2 = 0;
                *psrc_type = SVar6;
                return sVar2;
            case CUS_SNR_ANADEC_SRC_PAL:
                SVar6 = SENSOR_ANADEC_SRC_PAL;
                break;
            case CUS_SNR_ANADEC_SRC_NTSC:
                SVar6 = SENSOR_ANADEC_SRC_NTSC;
                break;
            case CUS_SNR_ANADEC_SRC_HD_25P:
                SVar6 = SENSOR_ANADEC_SRC_HD_25P;
                break;
            case CUS_SNR_ANADEC_SRC_HD_30P:
                SVar6 = SENSOR_ANADEC_SRC_HD_30P;
                break;
            case CUS_SNR_ANADEC_SRC_HD_50P:
                SVar6 = SENSOR_ANADEC_SRC_HD_50P;
                break;
            case CUS_SNR_ANADEC_SRC_HD_60P:
                SVar6 = SENSOR_ANADEC_SRC_HD_60P;
                break;
            case CUS_SNR_ANADEC_SRC_FHD_25P:
                SVar6 = SENSOR_ANADEC_SRC_FHD_25P;
                break;
            case CUS_SNR_ANADEC_SRC_FHD_30P:
                SVar6 = SENSOR_ANADEC_SRC_FHD_30P;
                break;
            default:
                if (!(SNRIFLogGetEn() & 0x2))
                    return -1;
                pcVar3 = "[%s]  Error BT656 Src Type %d\n";
                nSNRPadID = local_14;
                CamOsPrintf(pcVar3,__FUNCTION__,nSNRPadID);
                return -1;
        }
        sVar2 = 0;
        *psrc_type = SVar6;
        return sVar2;
    }
    SVar6 = SENSOR_ANADEC_SRC_DISCNT;
    sVar2 = 0;
    *psrc_type = SVar6;
    return sVar2;
}

s32 DrvSensorTest(void)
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

static void _DrvSensorifMonitorProc(void *pData)
{
    u32 nSNRPadID = (u32)pData;

    SNRIF_DMSG(SNRIF_LOG_WRN, "Sensor is abnormal @sensor pad %d, \n", nSNRPadID);
    DrvSensorInit(nSNRPadID);
}

static void _MonitorTimerCb(long unsigned int nDataAddr)
{
    u32 *puVar1;
    u8 bVar2;
    void *pData;
    u32 *puVar4;
    u8 local_37;
    u8 local_36;
    u8 u8PlaneID;
    VifIntInfo_t tVifInt;

    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s] %d\n",__FUNCTION__,*(u32 *)nDataAddr);
    pData = NULL;
    puVar1 = (u32 *)nDataAddr;
    do
    {
        puVar4 = puVar1 + 1;
        if ((1 << ((u32)pData & 0xff) & *(u32 *)nDataAddr) != 0)
        {
            DrvVif_SNRPad2DevID(pData,&local_37,&u8PlaneID);
            DrvVif_Dev2ChnID(local_37,&local_36);
            bVar2 = local_36 >> 2;
            DrvVif_IntGet(bVar2,&tVifInt);
            SNRIF_DMSG(SNRIF_LOG_DBG, "[%s] nSNRPadID %d, u8PhyChnID %d, FSCnt %d, FECnt %d\n",__FUNCTION__,pData ,bVar2,tVifInt.u32RisingCnt,tVifInt.u32LineCntHit0);
            if ((*puVar4 == tVifInt.u32RisingCnt) || (puVar1[4] == tVifInt.u32LineCntHit0))
            {
                SensorIfThreadWqAdd(&gSensorIfWorkPool,_DrvSensorifMonitorProc,pData);
            }
            else
            {
                *puVar4 = tVifInt.u32RisingCnt;
                puVar1[4] = tVifInt.u32LineCntHit0;
            }
        }
        pData = (void *)((int)pData + 1);
        puVar1 = puVar4;
    } while (pData != (void *)0x3);
    CamOsTimerModify(nDataAddr + 0x1c,0x5dc);
}

s32 DrvSensorMonitor(u32 nSNRPadID, u8 nStart)
{
    static DrvSensorMonitorInfo_t tMonitorHandle;
    static u32 bTimerOn;

    if (nStart)
    {
        tMonitorHandle.nSensorMap |= (1 << nSNRPadID);
    }
    else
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
    else if (bTimerOn == 1)
    {
        SNRIF_DMSG(SNRIF_LOG_DBG, "[%s] Monitor timer delete\n", __FUNCTION__);
        CamOsTimerDeleteSync(&tMonitorHandle.tMonitorTimer);
        bTimerOn = 0;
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

s32 DrvSensorifInitCommon(void)
{
    SensorIfThreadWqInit(&gSensorIfWorkPool);
    ISRCB_RegisterCallback(eISRCB_ID_ISP_VIF0_FRAME_END,_FrameEndISR,NULL);
    ISRCB_RegisterCallback(eISRCB_ID_ISP_VIF1_FRAME_END,_FrameEndISR,(void *)0x4);
    ISRCB_RegisterCallback(eISRCB_ID_ISP_VIF2_FRAME_END,_FrameEndISR,(void *)0x8);
    ISRCB_RegisterCallback(eISRCB_ID_ISP_VIF3_FRAME_END,_FrameEndISR,(void *)0xc);
    return 0;
}

s32 DrvSensorifDeinitCommon(void)
{
    SensorIfThreadWqDeinit(&gSensorIfWorkPool);
    return 0;
}

s32 DrvSensorI2cRead(u32 eSNRPADId, SensorI2cParam *pParam)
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

s32 DrvSensorI2cWrite(u32 eSNRPADId, const SensorI2cParam *pParam)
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

s32 DrvSensorEarlyInitSync(u32 nSNRPadID)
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
    int iVar1;
    u32 uVar3;
    char *pcVar4;
    u32 nSNRPadID;
    int iVar5;
    u32 nPlaneID;
    u8 u8DevID;
    u8 local_d5;
    u32 local_d4;
    u32 local_d0;
    EarlyInitSensorInfo_t tEarlyInfo;
    SensorPlaneInfo_t tInfo;

    pcVar4 = sBuf;
    for (nSNRPadID = 0; nSNRPadID < 3; nSNRPadID++)
    {
        iVar1 = CamOsSnprintf(pcVar4, nStrLen - (pcVar4 - sBuf), "== SENSOR PAD %d ==\n", nSNRPadID);
        pcVar4 = pcVar4 + iVar1;
        DrvVif_SNRPad2DevID(nSNRPadID,&u8DevID,&local_d5);
        iVar5 = nStrLen - (pcVar4 - sBuf);
        iVar1 = DrvSensorIsEarlyInitEnabled(nSNRPadID);
        if (iVar1 != 0)
        {
            DrvSensorGetEarlyInitInfo(nSNRPadID,&tEarlyInfo);
            iVar1 = DrvSensorIsEarlyInitEnabled(nSNRPadID);
            iVar1 = CamOsSnprintf(pcVar4, iVar5, "EarlyInit :\t Enable=%d, ResID=%d W=%d, H=%d, Shutter=%d, Gain=%d, Fps=%d\n", iVar1, tEarlyInfo.u8ResId, tEarlyInfo.u32Width, tEarlyInfo.u32Height, tEarlyInfo.u32ShutterUs, tEarlyInfo.u32GainX1024, tEarlyInfo.u32FpsX1000);
        }
        else
            iVar1 = CamOsSnprintf(pcVar4, iVar5, "EarlyInit :\t Enable=0\n");
        pcVar4 = pcVar4 + iVar1;
        DrvSensorGetFPS(nSNRPadID,&local_d0);
        iVar1 = CamOsSnprintf(pcVar4, nStrLen - (pcVar4 - sBuf), "Fps x1000:\t %d\n", local_d0);
        pcVar4 = pcVar4 + iVar1;
        DrvSensorGetPlaneMode(nSNRPadID,&local_d4);
        nPlaneID = 0;
        uVar3 = (local_d4 != 0) ? 2 : 1;
        do
        {
            if (DrvSensorGetPlaneInfo(nSNRPadID,nPlaneID,&tInfo) == 0)
            {
                iVar1 = CamOsSnprintf(pcVar4, nStrLen - (pcVar4 - sBuf), "  == Plane %d ==\n", local_d5 + nPlaneID);
                pcVar4 = pcVar4 + iVar1;
                iVar1 = CamOsSnprintf(pcVar4, nStrLen - (pcVar4 - sBuf), "  Sensor output:  X=%d, Y=%d, W=%d, H=%d\n", tInfo.nCropStartX, tInfo.nCropStartY, tInfo.nWidth, tInfo.nHeight);
                pcVar4 = pcVar4 + iVar1;
                iVar1 = CamOsSnprintf(pcVar4, nStrLen - (pcVar4 - sBuf), "  Shutter :\t %d us\n", tInfo.u32ShutterUs);
                pcVar4 = pcVar4 + iVar1;
                iVar1 = CamOsSnprintf(pcVar4, nStrLen - (pcVar4 - sBuf), "  Gain    :\t %d\n", tInfo.u32SensorGainX1024);
                pcVar4 = pcVar4 + iVar1;
                iVar1 = CamOsSnprintf(pcVar4, nStrLen - (pcVar4 - sBuf), "  ShutterDelay:\t %d\n", tInfo.nAEShutterDelay);
                pcVar4 = pcVar4 + iVar1;
                iVar1 = CamOsSnprintf(pcVar4, nStrLen - (pcVar4 - sBuf), "  GainDelay:\t %d\n", tInfo.nAEGainDelay);
                pcVar4 = pcVar4 + iVar1;
                iVar1 = CamOsSnprintf(pcVar4, nStrLen - (pcVar4 - sBuf), "  VChnNum:\t %d\n", tInfo.nVCNum);
                pcVar4 = pcVar4 + iVar1;
            }
            nPlaneID = nPlaneID + 1;
        } while (uVar3 != nPlaneID);
    }
    return pcVar4 - sBuf;
}

s32 DrvRegisterSensorI2CSlaveID(u32 nSNRPadID, u32 Slaveid)
{
    if (nSNRPadID >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }
    if (!Slaveid)
        return 0;
    if (gDrvSensorCtx[nSNRPadID].pSensorHandle[0])
    {
        gDrvSensorCtx[nSNRPadID].pSensorHandle[0]->i2c_cfg.address = Slaveid;
    }
    else
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] No Sensor handle \n", __FUNCTION__);
        return -2;
    }
    return 0;
}

s32 DrvRegisterPlaneI2CSlaveID(u32 nSNRPadID, u32 nPlaneID, u32 Slaveid)
{
    ms_cus_sensor *pSensor;

    if (nSNRPadID >= 3 || nPlaneID >= 3)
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

s32 DrvRegisterVcmDriver(u32 nSNRPadID, VcmInitHandle pfnVcmInitHandle)
{
    if (nSNRPadID >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }
    if (gDrvSensorCtx[nSNRPadID].pVcmHandle)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] There is vcm handle registered!\n", __FUNCTION__);
        return -1;
    }
    gDrvSensorCtx[nSNRPadID].VcmInitCallback = pfnVcmInitHandle;
    memset((&g_VcmHandle[nSNRPadID]), 0, sizeof(ms_cus_vcm));
    (&g_VcmHandle[nSNRPadID])->i2c_bus = memset(&g_VcmI2cHandle[nSNRPadID], 0, sizeof(i2c_handle_t));
    (&g_VcmHandle[nSNRPadID])->vcm_if_api = &g_IVcmIfAPI[nSNRPadID];
    gDrvSensorCtx[nSNRPadID].VcmInitCallback((&g_VcmHandle[nSNRPadID]));
    gDrvSensorCtx[nSNRPadID].pVcmHandle = (&g_VcmHandle[nSNRPadID]);
    DrvSensorI2CAttach(nSNRPadID, (&g_VcmHandle[nSNRPadID])->i2c_bus);
    return 0;
}

s32 DrvReleaseVcmDriver(u32 nSNRPadID)
{
    return 0;
}

s32 DrvVcmSetPos(u32 nChn, u32 pos)
{
    u8 local_12;
    u8 local_11;

    DrvVif_GetDev2SNRPadID((u8)((nChn << 0x16) >> 0x18),&local_11,&local_12);
    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d, nPlane %d\n",__FUNCTION__,(nChn & 0x3ff) >> 2, local_11,local_12);
    if (local_11 >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n",__FUNCTION__,local_11);
    }
    else
    {
        if (((gDrvSensorCtx[local_11].pVcmHandle == NULL) || (gDrvSensorCtx[local_11].pVcmHandle->pCus_vcm_SetPos == NULL)) || (*gDrvSensorCtx[local_11].pVcmHandle->pCus_vcm_SetPos)(gDrvSensorCtx[local_11].pVcmHandle,pos) == 0)
            return 0;
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] vcm set pos error!\n",__FUNCTION__);
    }
    return -1;
}

s32 DrvVcmGetCurPos(u32 nChn, u32 *cur_pos)
{
    u8 local_16;
    u8 local_15;
    u32 local_14;

    local_14 = 0;
    DrvVif_GetDev2SNRPadID((u8)((nChn << 0x16) >> 0x18),&local_15,&local_16);
    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d, nPlane %d\n",__FUNCTION__,(nChn & 0x3ff) >> 2, local_15,local_16);
    if (local_15 >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n",__FUNCTION__,local_15);
    }
    else
    {
        if ((gDrvSensorCtx[local_15].pVcmHandle == NULL) || (gDrvSensorCtx[local_15].pVcmHandle->pCus_vcm_GetCurPos == NULL))
        {
            *cur_pos = local_14;
            return 0;
        }
        if ((*gDrvSensorCtx[local_15].pVcmHandle->pCus_vcm_GetCurPos)(gDrvSensorCtx[local_15].pVcmHandle,&local_14) == 0)
        {
            *cur_pos = local_14;
            return 0;
        }
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] vcm get pos error!\n",__FUNCTION__);
    }
    return -1;
}

s32 DrvVcmGetMinMaxPos(u32 nChn, u32 *min_pos, u32 *max_pos)
{
    u8 local_1a;
    u8 local_19;
    u32 local_18;
    u32 local_14;

    local_18 = 0;
    local_14 = 1;
    DrvVif_GetDev2SNRPadID((u8)((nChn << 0x16) >> 0x18),&local_19,&local_1a);
    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d, nPlane %d\n",__FUNCTION__,(nChn & 0x3ff) >> 2, local_19,local_1a);
    if (local_19 >= 3)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n",__FUNCTION__,local_19);
    }
    else
    {
        if ((gDrvSensorCtx[local_19].pVcmHandle == NULL) || (gDrvSensorCtx[local_19].pVcmHandle->pCus_vcm_GetMinMaxPos == NULL))
        {
            *min_pos = local_18;
            *max_pos = local_14;
            return 0;
        }
        if ((*gDrvSensorCtx[local_19].pVcmHandle->pCus_vcm_GetMinMaxPos)(gDrvSensorCtx[local_19].pVcmHandle,&local_18,&local_14) == 0)
        {
            *min_pos = local_18;
            *max_pos = local_14;
            return 0;
        }
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] vcm get pos error!\n",__FUNCTION__);
    }
    return -1;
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
EXPORT_SYMBOL(DrvRegisterVcmDriver);
EXPORT_SYMBOL(DrvReleaseVcmDriver);
EXPORT_SYMBOL(DrvVcmSetPos);
EXPORT_SYMBOL(DrvVcmGetCurPos);
EXPORT_SYMBOL(DrvVcmGetMinMaxPos);
