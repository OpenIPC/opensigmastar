#include "cam_os_wrapper.h"
#include "drv_ms_cus_sensor.h"
#include "drv_ms_cus_vcm.h"
#include "../../pub/drv_sensor_if.h"
#include "../../../../vif/drv/inc/drv_vif.h"
#include "../../../../csi/drv/pub/drv_csi.h"
#include "../../../../csi/hal/mercury6/pub/hal_csi.h"
#include "../../inc/sensorif_log.h"
#include "../../inc/drv_sensorif_work_pool.h"
#include "../../../../isp/isrcb/drv/pub/drv_isrcb.h"
#include "../../inc/sensorif_earlyinit.h"
#include "../../inc/drv_sensor_i2c.h"
#include "../../inc/sensor_drv_math.h"

struct DrvSensorCtx
{
    SensorInitHandle SensorInitCallback[6];
    ms_cus_sensor *pSensorHandle[6];
    VcmInitHandle VcmInitCallback;
    ms_cus_vcm *pVcmHandle;
    u8 nPlaneMode;
    CamOsMutex_t mutex;
};

typedef struct DrvSensorCtx DrvSensorCtx_t;

DrvSensorCtx_t gDrvSensorCtx[4];

struct DrvSensorInfo
{
    u32 nSensorMap;
    u8 u8DevID;
    u8 u8PlaneID;
    u8 u8Skipcnt;
    u8 u8SkipEn;
};

typedef struct DrvSensorInfo DrvSensorSkipInfo_t;

DrvSensorSkipInfo_t gDrvSensorInfo[4];

struct DrvSensorMonitorInfo
{
    u32 nSensorMap;
    u32 nMonFSCnt[4];
    u32 nMonFECnt[4];
    CamOsTimer_t tMonitorTimer;
};

typedef struct DrvSensorMonitorInfo DrvSensorMonitorInfo_t;

s32 DrvVif_SNRPad2GroupID(u8 nSNRPadID, u8 *pGroupID, u8 *pPlaneID);
s32 DrvVif_SetIOPad(u32 nSNRPadID, u32 eBusType, u32 nLaneNum);
u32 DrvVif_ChnID2DevID(u32 nChn);
int Drv_CSISetYUVOrderSwap(u32 usmipi_pad, u8 swap);

SensorIfThreadWqPool_t gSensorIfWorkPool;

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
    u32 nMclk = 0;

    if (bONOFF)
    {
        if (DrvSensorConvertMCLK(eMclk, &nMclk) != 0)
            return -1;
    }

    return DrvVif_SetMclk(idx, bONOFF, nMclk);
}

static s32 DrvSensorQueryMCLK(u32 idx, CUS_MCLK_FREQ eMclk)
{
    u32 nMclk = 0;

    if (DrvSensorConvertMCLK(eMclk, &nMclk) != 0)
        return -1;

    return DrvVif_QueryMCLK(idx, nMclk);
}

CamOsTimer_t tTimer[4];

void DrvSensorSkipframeInit(void)
{
    memset(gDrvSensorInfo, 0, sizeof(gDrvSensorInfo));
}

static void _SkipTimerCb(long unsigned int nDataAddr)
{
    DrvSensorSkipInfo_t *tSkipHnd = (DrvSensorSkipInfo_t *)nDataAddr;
    u32 i;

    if (tSkipHnd->u8PlaneID == 1)
    {
        for (i = tSkipHnd->u8DevID; i <= tSkipHnd->u8DevID + 1; i++)
        {
            DrvVif_InputMaskFrameSync(i, 0, VifInputMaskClientSensorIF);
        }
        DrvVif_TriggerMaskChange(tSkipHnd->u8DevID);
    }
    else
    {
        DrvVif_InputMask(tSkipHnd->u8DevID, 0, VifInputMaskClientSensorIF);
    }

    if (CamOsTimerDelete(&tTimer[tSkipHnd->nSensorMap]) != CAM_OS_OK)
        SNRIF_DMSG(SNRIF_LOG_WRN, "Timer Delete fail!\n");

    tSkipHnd->u8SkipEn = 0;
}

static s32 DrvSensorSetSkipFrame(u32 idx, u32 fps, u32 cnt)
{
    u8 u8PlaneID;
    u8 u8GroupID;
    u8 u8DevID;
    u32 i;
    u32 ntimer;
    long unsigned int nTimerMs;

    if (gDrvSensorInfo[idx].u8SkipEn)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "SNRPAD%d still skip frame\n", idx);
        return -1;
    }

    gDrvSensorInfo[idx].nSensorMap = idx;
    gDrvSensorInfo[idx].u8Skipcnt = cnt;
    gDrvSensorInfo[idx].u8SkipEn = 1;
    if (DrvVif_SNRPad2GroupID(idx, &u8GroupID, &u8PlaneID) == -1)
        return -1;

    u8DevID = u8GroupID << 2;
    gDrvSensorInfo[idx].u8DevID = u8DevID;
    gDrvSensorInfo[idx].u8PlaneID = u8PlaneID;

    if (fps >= 1000)
        fps = fps / 1000;

    nTimerMs = 1000 / fps;

    if (u8PlaneID == 1)
    {
        for (i = u8DevID; i <= gDrvSensorInfo[idx].u8DevID + 1; i++)
        {
            DrvVif_InputMaskFrameSync(i, 1, VifInputMaskClientSensorIF);
        }
        DrvVif_TriggerMaskChange(u8DevID);
    }
    else
    {
        DrvVif_InputMask(u8DevID, 1, VifInputMaskClientSensorIF);
    }

    ntimer = nTimerMs * gDrvSensorInfo[idx].u8Skipcnt;

    CamOsTimerInit(&tTimer[idx]);
    CamOsTimerAdd(&tTimer[idx], ntimer, &gDrvSensorInfo[idx], _SkipTimerCb);

    return 0;
}

static s32 DrvSensorQueryLaneNum(u32 idx, u8 *lane_num)
{
    return Drv_CSIQueryLaneNum(idx, lane_num);
}

static inline s32 DrvSensorReset(u32 nSNRPadID, u32 ePOL)
{
    if (DrvSensorIsEarlyInitEnabled(nSNRPadID))
    {
        SNRIF_DMSG(SNRIF_LOG_DBG, "[%s] skip reset\n", __FUNCTION__);
        return -1;
    }

    return DrvVif_SensorReset(nSNRPadID, ePOL);
}

static inline s32 DrvSensorPdwn(u32 nSNRPadID, u32 ePOL)
{
    if (DrvSensorIsEarlyInitEnabled(nSNRPadID))
    {
        SNRIF_DMSG(SNRIF_LOG_DBG, "[%s] skip reset\n", __FUNCTION__);
        return -1;
    }

    return DrvVif_SensorPdwn(nSNRPadID, ePOL);
}

static inline s32 DrvSensorConvertCsiClk(CUS_CSI_CLK eClk, u32 *nClk)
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

static inline s32 DrvSensorSetCsiClk(u32 idx, CUS_CSI_CLK eClk)
{
    u32 nClk;

    if (DrvSensorConvertCsiClk(eClk, &nClk) != 0)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] CSI Clock not defined!\n", __FUNCTION__);
        return -1;
    }

    return Drv_CSISetClk(idx, nClk);
}

static inline s32 DrvSensorSetHDRMode(u32 idx, CUS_HDR_MODE hdr_mode, u8 bon_off)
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

inline s32 DrvSensorHandleVer(u32 version_major, u32 version_minor)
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
EXPORT_SYMBOL(DrvSensorHandleVer);

inline s32 DrvSensorIFVer(u32 version_major, u32 version_minor)
{
    if (version_major == 2)
    {
        if (version_minor != 1)
        {
            SNRIF_DMSG(SNRIF_LOG_WRN, "check sensorif minor ver: 0x%x (ver: 0x%X) \n", version_minor, 1);
        }
        return 0;
    }
    else
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "\nGet sensorif major ver: 0x%x Error (ver: 0x%X) \n", version_major, 2);
        return -1;
    }
}
EXPORT_SYMBOL(DrvSensorIFVer);

inline s32 DrvSensorI2CVer(u32 version_major, u32 version_minor)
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
EXPORT_SYMBOL(DrvSensorI2CVer);

ms_cus_sensor g_SensorHandle[5][4];
i2c_handle_t g_I2cHandle[5][4];
ISensorIfAPI g_ISensorIfAPI[5][4];

s32 DrvRegisterSensorDriverEx(u32 nSNRPadID, SensorInitHandle pfnSensorInitHandle, void *pPrivateData)
{
    ms_cus_sensor *pSensor;
    u32 nOffset = 0;

    if (nSNRPadID >= 4)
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
    CamOsMutexInit(&gDrvSensorCtx[nSNRPadID].mutex);
    pSensor->i2c_bus = memset(&g_I2cHandle[nOffset][nSNRPadID], 0, sizeof(i2c_handle_t));
    pSensor->snr_pad_group = nSNRPadID;
    pSensor->sensor_if_api = &g_ISensorIfAPI[nOffset][nSNRPadID];
    pSensor->private_data = pPrivateData;
    pSensor->sensor_if_api->MCLK = DrvSensorSetMCLK;
    pSensor->sensor_if_api->PowerOff = (int (*)(u32, CUS_CLK_POL))DrvSensorPdwn;
    pSensor->sensor_if_api->Reset = (int (*)(u32, CUS_CLK_POL))DrvSensorReset;
    pSensor->sensor_if_api->SetIOPad = (int (*)(u32, CUS_SENIF_BUS, u32))DrvVif_SetIOPad;
    pSensor->sensor_if_api->SetCSI_Clk = DrvSensorSetCsiClk;
    pSensor->sensor_if_api->SetCSI_Lane = Drv_CSISetLane;
    pSensor->sensor_if_api->SetCSI_LongPacketType = Drv_CSISetLongPacket;
    pSensor->sensor_if_api->SetCSI_clk_data_skip = Drv_CSISetClkDataSkip;
    pSensor->sensor_if_api->SetCSI_hdr_mode = DrvSensorSetHDRMode;
    pSensor->sensor_if_api->SetCSI_yuv_order_swap = Drv_CSISetYUVOrderSwap;
    pSensor->sensor_if_api->QueryLaneNum = DrvSensorQueryLaneNum;
    pSensor->sensor_if_api->QueryMCLK = DrvSensorQueryMCLK;
    pSensor->sensor_if_api->SetSkipFrame = DrvSensorSetSkipFrame;

    gDrvSensorCtx[nSNRPadID].SensorInitCallback[nOffset](pSensor);
    gDrvSensorCtx[nSNRPadID].pSensorHandle[nOffset] = pSensor;
    gDrvSensorCtx[nSNRPadID].nPlaneMode = 0;

    DrvSensorI2CAttach(nSNRPadID, pSensor->i2c_bus);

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

    if (nSNRPadID >= 4 || nPlaneID >= 4)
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
    CamOsMutexInit(&gDrvSensorCtx[nSNRPadID].mutex);
    pSensor->i2c_bus = memset(&g_I2cHandle[nOffset][nSNRPadID], 0, sizeof(i2c_handle_t));
    pSensor->sensor_if_api = &g_ISensorIfAPI[nOffset][nSNRPadID];
    pSensor->snr_pad_group = nSNRPadID;
    pSensor->sensor_if_api->MCLK = DrvSensorSetMCLK;
    pSensor->sensor_if_api->PowerOff = (int (*)(u32, CUS_CLK_POL))DrvSensorPdwn;
    pSensor->sensor_if_api->Reset = (int (*)(u32, CUS_CLK_POL))DrvSensorReset;
    pSensor->sensor_if_api->SetIOPad = (int (*)(u32, CUS_SENIF_BUS, u32))DrvVif_SetIOPad;
    pSensor->sensor_if_api->SetCSI_Clk = DrvSensorSetCsiClk;
    pSensor->sensor_if_api->SetCSI_Lane = Drv_CSISetLane;
    pSensor->sensor_if_api->SetCSI_LongPacketType = Drv_CSISetLongPacket;
    pSensor->sensor_if_api->SetCSI_clk_data_skip = Drv_CSISetClkDataSkip;
    pSensor->sensor_if_api->SetCSI_hdr_mode = DrvSensorSetHDRMode;
    pSensor->sensor_if_api->SetCSI_yuv_order_swap = Drv_CSISetYUVOrderSwap;
    pSensor->sensor_if_api->QueryLaneNum = DrvSensorQueryLaneNum;
    pSensor->sensor_if_api->QueryMCLK = DrvSensorQueryMCLK;
    pSensor->sensor_if_api->SetSkipFrame = DrvSensorSetSkipFrame;
    pSensor->private_data = pPrivateData;

    gDrvSensorCtx[nSNRPadID].SensorInitCallback[nOffset](pSensor);
    gDrvSensorCtx[nSNRPadID].pSensorHandle[nOffset] = pSensor;
    gDrvSensorCtx[nSNRPadID].nPlaneMode = 0;

    DrvSensorI2CAttach(nSNRPadID, pSensor->i2c_bus);

    return 0;
}
EXPORT_SYMBOL(DrvRegisterPlaneDriverEx);

s32 DrvRegisterPlaneDriver(u32 nSNRPadID, u32 nPlaneID, SensorInitHandle pfnSensorInitHandle)
{
    return DrvRegisterPlaneDriverEx(nSNRPadID, nPlaneID, pfnSensorInitHandle, NULL);
}
EXPORT_SYMBOL(DrvRegisterPlaneDriver);

static void _DrvSensorifFrameEndProc(void *pData)
{
    u32 u8ChnID = (u32)pData;

    DrvSensorAeNotify(u8ChnID, SENSOR_FRAME_INACTIVE);
}

static void _FrameEndISR(void *pData)
{
    SensorIfThreadWqAdd(&gSensorIfWorkPool, _DrvSensorifFrameEndProc, pData);
}

inline s32 DrvSensorExist(u32 nSNRPadID)
{
    if (nSNRPadID >= 4)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    if (gDrvSensorCtx[nSNRPadID].pSensorHandle[0] || gDrvSensorCtx[nSNRPadID].pSensorHandle[1])
        return 0;

    SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] Sensor %d exist fail!\n", __FUNCTION__, nSNRPadID);
    return -1;
}
EXPORT_SYMBOL(DrvSensorExist);

inline s32 DrvSensorMonitor(u32 nSNRPadID, u8 nStart);

s32 DrvSensorInit(u32 nSNRPadID)
{
    ms_cus_sensor *pSensor;
    ms_cus_vcm *pVcm;
    u32 nPlaneMode;
    u32 nPlane;
    u32 nTimtoutCnt = 0;
    SensorInfo_t tInfo;

    if (nSNRPadID >= 4)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    if (DrvSensorGetInfo(nSNRPadID, &tInfo) != 0)
        return -1;

    if (tInfo.eIfBusType == SENSOR_SENIF_BUS_PARL)
    {
        if (nSNRPadID == 0)
        {
            ISRCB_RegisterCallback(eISRCB_ID_ISP_VIF0_FRAME_END, _FrameEndISR, (void *)0);
        }
        else if (nSNRPadID == 1)
        {
            ISRCB_RegisterCallback(eISRCB_ID_ISP_VIF8_FRAME_END, _FrameEndISR, (void *)8);
        }
    }
    else if (tInfo.eIfBusType == SENSOR_SENIF_BUS_MIPI)
    {
        if (nSNRPadID == 0)
        {
            ISRCB_RegisterCallback(eISRCB_ID_ISP_VIF0_FRAME_END, _FrameEndISR, (void *)0);
            ISRCB_RegisterCallback(eISRCB_ID_ISP_VIF1_FRAME_END, _FrameEndISR, (void *)1);
            ISRCB_RegisterCallback(eISRCB_ID_ISP_VIF2_FRAME_END, _FrameEndISR, (void *)2);
            ISRCB_RegisterCallback(eISRCB_ID_ISP_VIF3_FRAME_END, _FrameEndISR, (void *)3);
        }
        else if (nSNRPadID == 1)
        {
            ISRCB_RegisterCallback(eISRCB_ID_ISP_VIF8_FRAME_END, _FrameEndISR, (void *)8);
            ISRCB_RegisterCallback(eISRCB_ID_ISP_VIF9_FRAME_END, _FrameEndISR, (void *)9);
            ISRCB_RegisterCallback(eISRCB_ID_ISP_VIF10_FRAME_END, _FrameEndISR, (void *)10);
            ISRCB_RegisterCallback(eISRCB_ID_ISP_VIF11_FRAME_END, _FrameEndISR, (void *)11);
        }
        else if (nSNRPadID == 2)
        {
            ISRCB_RegisterCallback(eISRCB_ID_ISP_VIF4_FRAME_END, _FrameEndISR, (void *)4);
            ISRCB_RegisterCallback(eISRCB_ID_ISP_VIF5_FRAME_END, _FrameEndISR, (void *)5);
            ISRCB_RegisterCallback(eISRCB_ID_ISP_VIF6_FRAME_END, _FrameEndISR, (void *)6);
            ISRCB_RegisterCallback(eISRCB_ID_ISP_VIF7_FRAME_END, _FrameEndISR, (void *)7);
        }
        else
        {
            ISRCB_RegisterCallback(eISRCB_ID_ISP_VIF12_FRAME_END, _FrameEndISR, (void *)12);
            ISRCB_RegisterCallback(eISRCB_ID_ISP_VIF13_FRAME_END, _FrameEndISR, (void *)13);
            ISRCB_RegisterCallback(eISRCB_ID_ISP_VIF14_FRAME_END, _FrameEndISR, (void *)14);
            ISRCB_RegisterCallback(eISRCB_ID_ISP_VIF15_FRAME_END, _FrameEndISR, (void *)15);
        }
    }

    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;

    while (DrvSensorIsEarlyInitEnabled(nSNRPadID) == -1)
    {
        EarlyInitSensorInfo_t tSnrInfo;

        DrvSensorGetEarlyInitInfo(nSNRPadID, &tSnrInfo);

        CamOsPrintf("Check EarlyInit \n");
        if (nTimtoutCnt > tSnrInfo.u32TimeoutMs)
        {
            CamOsPrintf("[%s] EarlyInit %d ms timeout, change to Non-EarlyInit mode\n", __FUNCTION__, tSnrInfo.u32TimeoutMs);
            DrvSensorStopEarlyInit(nSNRPadID);
            DrvSensorClearEarlyInitStatus(nSNRPadID);
            break;
        }
        nTimtoutCnt++;
        CamOsMsSleep(1);
    }

    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < 4; nPlane++)
        {
            pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor)
            {
                CamOsMutexLock(&gDrvSensorCtx[nSNRPadID].mutex);
                if (pSensor->pCus_sensor_poweron)
                    pSensor->pCus_sensor_poweron(pSensor, nSNRPadID);

                if (!DrvSensorIsEarlyInitEnabled(nSNRPadID))
                {
                    if (pSensor->pCus_sensor_init)
                    {
                        if (pSensor->pCus_sensor_init(pSensor) < 0)
                        {
                            SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] Sensor initial fail!\n", __FUNCTION__);
                            CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
                            return -1;
                        }
                    }
                }
                else
                {
                    DrvSensorClearEarlyInitStatus(nSNRPadID);
                }

                if (pSensor->pCus_sensor_post_init)
                    pSensor->pCus_sensor_post_init(pSensor, nSNRPadID);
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
                pSensor->pCus_sensor_poweron(pSensor, nSNRPadID);

            if (!DrvSensorIsEarlyInitEnabled(nSNRPadID))
            {
                if (pSensor->pCus_sensor_init)
                {
                    if (pSensor->pCus_sensor_init(pSensor) < 0)
                    {
                        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] Sensor initial fail!\n", __FUNCTION__);
                        CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
                        return -1;
                    }
                }
            }
            else
            {
                DrvSensorClearEarlyInitStatus(nSNRPadID);
            }

            if (pSensor->pCus_sensor_post_init)
                pSensor->pCus_sensor_post_init(pSensor, nSNRPadID);
            CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
        }
    }

    pVcm = gDrvSensorCtx[nSNRPadID].pVcmHandle;
    if (pVcm)
    {
        if (pVcm->pCus_vcm_PowerOn)
            pVcm->pCus_vcm_PowerOn(pVcm, nSNRPadID);

        if (pVcm->pCus_vcm_Init)
            pVcm->pCus_vcm_Init(pVcm);
    }

    if (DrvSensorGetInfo(nSNRPadID, &tInfo) != 0)
        return -1;

    if (tInfo.eIfBusType == SENSOR_SENIF_BUS_PARL || tInfo.eIfBusType == SENSOR_SENIF_BUS_MIPI)
    {
        DrvSensorMonitor(nSNRPadID, 1);
    }

    return 0;
}
EXPORT_SYMBOL(DrvSensorInit);

inline s32 DrvSensorDeInit(u32 nSNRPadID)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;

    if (nSNRPadID >= 4)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    DrvSensorMonitor(nSNRPadID, 0);

    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;

    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < 4; nPlane++)
        {
            pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];

            if (pSensor)
                if (pSensor->pCus_sensor_poweroff)
                    pSensor->pCus_sensor_poweroff(pSensor, nSNRPadID);
        }
    }
    else
    {
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor)
            if (pSensor->pCus_sensor_poweroff)
                pSensor->pCus_sensor_poweroff(pSensor, nSNRPadID);
    }

    return 0;
}
EXPORT_SYMBOL(DrvSensorDeInit);

inline s32 DrvSensorSetPlaneMode(u32 nSNRPadID, u32 nEnable)
{
    if (nSNRPadID >= 4)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    gDrvSensorCtx[nSNRPadID].nPlaneMode = nEnable;

    return 0;
}

inline s32 DrvSensorGetPlaneMode(u32 nSNRPadID, u32 *nPlaneMode)
{
    if (nSNRPadID >= 4)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    *nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;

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

    if (nSNRPadID >= 4)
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
    pInfo->nCropStartX = pSnrRes->crop_start_x;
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
        if (pSensor->sif_bus == CUS_SENIF_BUS_PARL)
        {
            pInfo->nVCNum = 0;
            if (pInfo->eBayerID <= SENSOR_BAYER_GB)
                pInfo->u8RgbOrYuv = 1;
            else
                pInfo->u8RgbOrYuv = 0;
        }
        else
        {
            pInfo->nVCNum = 0;
            pInfo->u8RgbOrYuv = 0;
        }
        pInfo->eYuvOder = SENSOR_YUV_ORDER_UYVY;
    }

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
EXPORT_SYMBOL(DrvSensorGetPlaneInfo);

s32 DrvSensorGetPlaneInfoByChn(u32 nChn, SensorPlaneInfo_t *pInfo)
{
    u8 nPlaneID;
    u8 nSNRPadID;
    u8 nDevID;

    nDevID = DrvVif_ChnID2DevID(nChn);
    DrvVif_GetDev2SNRPadID(nDevID >> 2, nDevID, &nSNRPadID, &nPlaneID);

    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d\n", __FUNCTION__, nDevID, nSNRPadID);

    return DrvSensorGetPlaneInfo(nSNRPadID, nPlaneID, pInfo);
}
EXPORT_SYMBOL(DrvSensorGetPlaneInfoByChn);

inline s32 DrvSensorRelease(u32 nSNRPadID)
{
    u32 i;
    u32 nOffset;

    if (nSNRPadID >= 4)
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

    for (i = 0; i < 4; i++)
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
EXPORT_SYMBOL(DrvSensorRelease);

u32 DrvSensorTryShutter(u32 nChn, u32 us)
{
    ms_cus_sensor *pSensor;
    u8 nPlane;
    u8 nSNRPadID;
    u32 nPlaneMode;
    u32 nActualShutter = us;
    u8 nDevID;

    nDevID = DrvVif_ChnID2DevID(nChn);
    DrvVif_GetDev2SNRPadID(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d, nPlane %d\n", __FUNCTION__, nDevID, nSNRPadID, nPlane);

    if (nSNRPadID >= 4)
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
EXPORT_SYMBOL(DrvSensorTryShutter);

s32 DrvSensorSetUs(u32 nChn, u32 us)
{
    ms_cus_sensor *pSensor;
    u8 nPlane;
    u8 nSNRPadID;
    u32 nPlaneMode;
    u8 nDevID;

    nDevID = DrvVif_ChnID2DevID(nChn);
    DrvVif_GetDev2SNRPadID(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d, nPlane %d\n", __FUNCTION__, nDevID, nSNRPadID, nPlane);

    if (nSNRPadID >= 4)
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
EXPORT_SYMBOL(DrvSensorSetUs);

s32 DrvSensorGetUs(u32 nChn, u32 *us)
{
    ms_cus_sensor *pSensor;
    u8 nPlane;
    u8 nSNRPadID;
    u32 nPlaneMode;
    u32 nUs = 0;
    u8 nDevID;

    nDevID = DrvVif_ChnID2DevID(nChn);
    DrvVif_GetDev2SNRPadID(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d, nPlane %d\n", __FUNCTION__, nDevID, nSNRPadID, nPlane);

    if (nSNRPadID >= 4)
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

s32 DrvSensorSetGain(u32 nChn, u32 gain)
{
    ms_cus_sensor *pSensor;
    u8 nPlane;
    u8 nSNRPadID;
    u32 nPlaneMode;
    u8 nDevID;

    nDevID = DrvVif_ChnID2DevID(nChn);
    DrvVif_GetDev2SNRPadID(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d, nPlane %d\n", __FUNCTION__, nDevID, nSNRPadID, nPlane);

    if (nSNRPadID >= 4)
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
EXPORT_SYMBOL(DrvSensorSetGain);

u32 DrvSensorTryGain(u32 nChn, u32 gain)
{
    ms_cus_sensor *pSensor;
    u8 nPlane;
    u8 nSNRPadID;
    u32 nPlaneMode;
    u32 nActualGain = gain;
    u8 nDevID;

    nDevID = DrvVif_ChnID2DevID(nChn);
    DrvVif_GetDev2SNRPadID(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d, nPlane %d\n", __FUNCTION__, nDevID, nSNRPadID, nPlane);

    if (nSNRPadID >= 4)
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
EXPORT_SYMBOL(DrvSensorTryGain);

s32 DrvSensorGetGain(u32 nChn, u32 *gain)
{
    ms_cus_sensor *pSensor;
    u8 nPlane;
    u8 nSNRPadID;
    u32 nPlaneMode;
    u32 nGain = 1024;
    u8 nDevID;

    nDevID = DrvVif_ChnID2DevID(nChn);
    DrvVif_GetDev2SNRPadID(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d, nPlane %d\n", __FUNCTION__, nDevID, nSNRPadID, nPlane);

    if (nSNRPadID >= 4)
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
        return -2;

    CamOsMutexLock(&gDrvSensorCtx[nSNRPadID].mutex);
    if (pSensor->pCus_sensor_GetAEGain(pSensor, &nGain) != 0)
    {
        CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor get gain error!\n", __FUNCTION__);
        return -1;
    }
    CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);

    *gain = nGain;

    return 0;
}

s32 DrvSensorSetOrien(u32 nSNRPadID, SensorIfOrit_e eOrit)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;

    if (nSNRPadID >= 4)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < 4; nPlane++)
        {
            pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_SetOrien)
            {
                CamOsMutexLock(&gDrvSensorCtx[nSNRPadID].mutex);
                if (pSensor->pCus_sensor_SetOrien(pSensor, (CUS_CAMSENSOR_ORIT)eOrit) != 0)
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
            if (pSensor->pCus_sensor_SetOrien(pSensor, (CUS_CAMSENSOR_ORIT)eOrit) != 0)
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
EXPORT_SYMBOL(DrvSensorSetOrien);

s32 DrvSensorGetOrien(u32 nSNRPadID, SensorIfOrit_e *eOrit)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;
    CUS_CAMSENSOR_ORIT orit = CUS_ORIT_M0F0;
    int ret = 0;

    if (nSNRPadID >= 4)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < 4; nPlane++)
        {
            pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_GetOrien)
            {
                ret = pSensor->pCus_sensor_GetOrien(pSensor, &orit);
                break;
            }
        }
    }
    else
    {
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_GetOrien)
            ret = pSensor->pCus_sensor_GetOrien(pSensor, &orit);
    }

    if (ret != 0)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor get orient error!\n", __FUNCTION__);
        return -1;
    }

    *eOrit = (SensorIfOrit_e)orit;

    return 0;
}
EXPORT_SYMBOL(DrvSensorGetOrien);

s32 DrvSensorSetFPS(u32 nSNRPadID, u32 fps)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;

    if (nSNRPadID >= 4)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < 4; nPlane++)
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
EXPORT_SYMBOL(DrvSensorSetFPS);

inline s32 DrvSensorGetFPS(u32 nSNRPadID, u32 *fps)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;

    if (nSNRPadID >= 4)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;

    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < 4; nPlane++)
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
EXPORT_SYMBOL(DrvSensorGetFPS);

s32 DrvSensorSwitchId(u32 nSNRPadID, u32 SensorId)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;

    if (nSNRPadID >= 4)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < 4; nPlane++)
        {
            pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_SwitchgSensorId)
            {
                CamOsMutexLock(&gDrvSensorCtx[nSNRPadID].mutex);
                if (pSensor->pCus_sensor_SwitchgSensorId(pSensor, SensorId) != 0)
                {
                    CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
                    return -1;
                }
                CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
            }
        }
    }
    else
    {
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_SwitchgSensorId)
        {
            CamOsMutexLock(&gDrvSensorCtx[nSNRPadID].mutex);
            if (pSensor->pCus_sensor_SwitchgSensorId(pSensor, SensorId) != 0)
            {
                CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
                return -1;
            }
            CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
        }
    }

    return 0;
}

s32 DrvSensorGetCurSwitchId(u32 nSNRPadID, u32 *pu32SensorId)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;

    if (nSNRPadID >= 4)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < 4; nPlane++)
        {
            pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_GetCurSwtichSensorId)
            {
                CamOsMutexLock(&gDrvSensorCtx[nSNRPadID].mutex);
                if (pSensor->pCus_sensor_GetCurSwtichSensorId(pSensor, pu32SensorId) != 0)
                {
                    CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
                    return -1;
                }
                CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
            }
        }
    }
    else
    {
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_GetCurSwtichSensorId)
        {
            CamOsMutexLock(&gDrvSensorCtx[nSNRPadID].mutex);
            if (pSensor->pCus_sensor_GetCurSwtichSensorId(pSensor, pu32SensorId) != 0)
            {
                CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
                return -1;
            }
            CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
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

    nDevID = DrvVif_ChnID2DevID(nChn);
    DrvVif_GetDev2SNRPadID(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nChn %d, nSNRPadID %d, nPlane %d\n", __FUNCTION__, nDevID, nChn, nSNRPadID, nPlane);

    if (nSNRPadID >= 4)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID %d mapping to DevID %d over range!\n", __FUNCTION__, nSNRPadID, nDevID);
        return -1;
    }

    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
    else
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];

    if (pSensor)
        pSensor->snr_pad_group = nSNRPadID;

    if (pSensor && pSensor->pCus_sensor_AEStatusNotify)
    {
        CamOsMutexLock(&gDrvSensorCtx[nSNRPadID].mutex);
        if (pSensor->pCus_sensor_AEStatusNotify(pSensor, (CUS_CAMSENSOR_AE_STATUS_NOTIFY)eStage) < 0)
        {
            CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
            SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor set ae status notify error!\n", __FUNCTION__);
            return -1;
        }
        CamOsMutexUnlock(&gDrvSensorCtx[nSNRPadID].mutex);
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

    nDevID = DrvVif_ChnID2DevID(nChn);
    DrvVif_GetDev2SNRPadID(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d, nPlane %d\n", __FUNCTION__, nDevID, nSNRPadID, nPlane);

    if (nSNRPadID >= 4)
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
EXPORT_SYMBOL(DrvSensorGetAEMinMaxGain);

s32 DrvSensorGetShutterInfo(u32 nChn, SensorShutterInfo_t *info)
{
    ms_cus_sensor *pSensor;
    u8 nPlane;
    u8 nSNRPadID;
    u32 nPlaneMode;
    u8 nDevID;
    CUS_SHUTTER_INFO cus_info;

    nDevID = DrvVif_ChnID2DevID(nChn);
    DrvVif_GetDev2SNRPadID(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d, nPlane %d\n", __FUNCTION__, nDevID, nSNRPadID, nPlane);

    if (nSNRPadID >= 4)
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
EXPORT_SYMBOL(DrvSensorGetShutterInfo);

s32 DrvSensorGetInfo(u32 nSNRPadID, SensorInfo_t *pInfo)
{
    ms_cus_sensor *pSensor = NULL;
    u32 nOffset;
    u32 i;

    if (nSNRPadID >= 4)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    for (nOffset = 0; nOffset < 5; nOffset++)
    {
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nOffset];
        if (pSensor)
            break;
    }

    if (!pSensor)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s]  No sensor handle at nSNRPadID %d\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    switch (pSensor->sif_bus)
    {
    case CUS_SENIF_BUS_PARL:
        pInfo->eIfBusType = SENSOR_SENIF_BUS_PARL;
        pInfo->eVsyncPol = pSensor->VSYNC_POLARITY;
        pInfo->eHsyncPol = pSensor->HSYNC_POLARITY;
        pInfo->ePclkPol = pSensor->PCLK_POLARITY;
        break;
    case CUS_SENIF_BUS_MIPI:
        pInfo->eIfBusType = SENSOR_SENIF_BUS_MIPI;
        pInfo->uIfAttr.attr_mipi.mipi_lane_num = pSensor->interface_attr.attr_mipi.mipi_lane_num;
        pInfo->uIfAttr.attr_mipi.mipi_data_format = pSensor->interface_attr.attr_mipi.mipi_data_format;
        pInfo->uIfAttr.attr_mipi.mipi_yuv_order = pSensor->interface_attr.attr_mipi.mipi_yuv_order;
        pInfo->uIfAttr.attr_mipi.mipi_hsync_mode = pSensor->interface_attr.attr_mipi.mipi_hsync_mode;
        pInfo->uIfAttr.attr_mipi.mipi_sampling_delay = pSensor->interface_attr.attr_mipi.mipi_sampling_delay;
        break;
    case CUS_SENIF_BUS_BT601:
        pInfo->eIfBusType = SENSOR_SENIF_BUS_BT601;
        break;
    case CUS_SENIF_BUS_BT656:
        pInfo->eIfBusType = SENSOR_SENIF_BUS_BT656;
        pInfo->uIfAttr.attr_bt656.bt656_clkedge = (SensorBT656_ClkEdge_e)pSensor->interface_attr.attr_bt656.bt656_clkedge;
        break;
    case CUS_SENIF_BUS_BT1120:
        pInfo->eIfBusType = SENSOR_SENIF_BUS_BT1120;
        pInfo->uIfAttr.attr_bt656.bt656_clkedge = (SensorBT656_ClkEdge_e)pSensor->interface_attr.attr_bt656.bt656_clkedge;
        break;
    default:
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s]  Error Bus Type %d\n", __FUNCTION__, pSensor->sif_bus);
        break;
    }

    pInfo->nMclk = pSensor->mclk;
    pInfo->ePwdnPol = pSensor->pwdn_POLARITY;
    pInfo->eRstPol = pSensor->reset_POLARITY;
    pInfo->eVsyncPol = pSensor->VSYNC_POLARITY;
    pInfo->eHsyncPol = pSensor->HSYNC_POLARITY;
    pInfo->ePclkPol = pSensor->PCLK_POLARITY;

    if (gDrvSensorCtx[nSNRPadID].pSensorHandle[1])
        pInfo->eHDRSupport = (SensorHDRMode_e)gDrvSensorCtx[nSNRPadID].pSensorHandle[1]->interface_attr.attr_mipi.mipi_hdr_mode;
    else
        pInfo->eHDRSupport = SENSOR_HDR_MODE_NONE;

    pInfo->nPlaneCount = 0;
    for (i = 0; i < 4; i++)
    {
        if (!gDrvSensorCtx[nSNRPadID].pSensorHandle[i + 1])
            break;
        pInfo->nPlaneCount++;
    }

    return 0;
}
EXPORT_SYMBOL(DrvSensorGetInfo);

s32 DrvSensorSetRes(u32 nSNRPadID, u32 res_idx)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;

    if (nSNRPadID >= 4)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < 4; nPlane++)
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

s32 DrvSensorQueryResCount(u32 nSNRPadID, u32 *count)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;
    u32 nCount = 0;
    int ret = 0;

    if (nSNRPadID >= 4)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < 4; nPlane++)
        {
            pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_GetVideoResNum)
            {
                ret = pSensor->pCus_sensor_GetVideoResNum(pSensor, &nCount);
                break;
            }
        }
    }
    else
    {
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_GetVideoResNum)
            ret = pSensor->pCus_sensor_GetVideoResNum(pSensor, &nCount);
    }

    if (ret != 0)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor query resolution counter error!\n", __FUNCTION__);
        return -1;
    }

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

    if (nSNRPadID >= 4)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < 4; nPlane++)
        {
            pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_GetVideoRes)
            {
                ret = pSensor->pCus_sensor_GetVideoRes(pSensor, res_idx, &nRes);
                break;
            }
        }
    }
    else
    {
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_GetVideoRes)
            ret = pSensor->pCus_sensor_GetVideoRes(pSensor, res_idx, &nRes);
    }

    if (ret != 0)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor get resolution error!\n", __FUNCTION__);
        return -1;
    }

    if (!nRes)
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

s32 DrvSensorGetCurRes(u32 nSNRPadID, u32 *cur_idx, SensorCamRes_t *res)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;
    u32 nIdx = 0;
    cus_camsensor_res *nRes = NULL;
    int ret = 0;

    if (nSNRPadID >= 4)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < 4; nPlane++)
        {
            pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_GetCurVideoRes)
            {
                ret = pSensor->pCus_sensor_GetCurVideoRes(pSensor, &nIdx, &nRes);
                break;
            }
        }
    }
    else
    {
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_GetCurVideoRes)
            ret = pSensor->pCus_sensor_GetCurVideoRes(pSensor, &nIdx, &nRes);
    }

    if (ret != 0)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor get current resolution error!\n", __FUNCTION__);
        return -1;
    }

    if (!nRes)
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

inline s32 DrvSensorGetID(u32 nSNRPadID, u32 *pSensorID)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    u32 nPlane;

    if (nSNRPadID >= 4)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < 4; nPlane++)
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
EXPORT_SYMBOL(DrvSensorGetID);

s32 DrvSensorCustFunction(u32 nSNRPadID, u32 nCmdID, void *pParam)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;

    if (nSNRPadID >= 4)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < 4; nPlane++)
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

s32 DrvSensorGetAnadecSrcAttr(u32 nSNRPadID, u32 nPlaneID, SensorAnadecSrcAttr_t *psrcAttr)
{
    ms_cus_sensor *pSensor;
    u32 nPlaneMode;
    CUS_SNR_Anadec_SrcAttr_t stBt656SrcType;

    memset(&stBt656SrcType, 0, sizeof(stBt656SrcType));

    if (nSNRPadID >= 4)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlaneID + 1];
    else
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];

    if (pSensor && pSensor->pCus_sensor_GetSrcAttr)
    {
        if (pSensor->pCus_sensor_GetSrcAttr(pSensor, nPlaneID, &stBt656SrcType) != 0)
        {
            SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor handle get src type error!\n", __FUNCTION__);
            return -1;
        }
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
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s]  Error BT656 Src status err %d\n", __FUNCTION__, stBt656SrcType.eStatus);
        stBt656SrcType.eStatus = CUS_SNR_ANADEC_STATUS_NUM;
        break;
    }
    psrcAttr->eStatus = (SensorAnadecStatus_e)stBt656SrcType.eStatus;

    switch (stBt656SrcType.eTransferMode)
    {
    case CUS_SNR_ANADEC_TRANSFERMODE_CVBS:
        psrcAttr->eTransferMode = SENSOR_ANADEC_TRANSFERMODE_CVBS;
        break;
    case CUS_SNR_ANADEC_TRANSFERMODE_CVI:
        psrcAttr->eTransferMode = SENSOR_ANADEC_TRANSFERMODE_CVI;
        break;
    case CUS_SNR_ANADEC_TRANSFERMODE_TVI:
        psrcAttr->eTransferMode = SENSOR_ANADEC_TRANSFERMODE_TVI;
        break;
    case CUS_SNR_ANADEC_TRANSFERMODE_AHD:
        psrcAttr->eTransferMode = SENSOR_ANADEC_TRANSFERMODE_AHD;
        break;
    default:
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s]  Error BT656 Src Transformat err %d\n", __FUNCTION__, stBt656SrcType.eTransferMode);
        psrcAttr->eTransferMode = SENSOR_ANADEC_TRANSFERMODE_NUM;
        break;
    }

    switch (stBt656SrcType.eFormat)
    {
    case CUS_SNR_ANADEC_FORMAT_NTSC:
        psrcAttr->eFormat = SENSOR_ANADEC_FORMAT_NTSC;
        break;
    case CUS_SNR_ANADEC_FORMAT_PAL:
        psrcAttr->eFormat = SENSOR_ANADEC_FORMAT_PAL;
        break;
    default:
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s]  Error BT656 Src format err %d\n", __FUNCTION__, psrcAttr->eFormat);
        psrcAttr->eFormat = SENSOR_ANADEC_FORMAT_NUM;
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

    if (nSNRPadID >= 4)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    stBt656SrcType.width = psrcAttr->width;
    stBt656SrcType.height = psrcAttr->height;
    stBt656SrcType.u32Fps = psrcAttr->u32Fps;

    switch (psrcAttr->eTransferMode)
    {
    case SENSOR_ANADEC_TRANSFERMODE_CVBS:
        stBt656SrcType.eTransferMode = CUS_SNR_ANADEC_TRANSFERMODE_CVBS;
        break;
    case SENSOR_ANADEC_TRANSFERMODE_CVI:
        stBt656SrcType.eTransferMode = CUS_SNR_ANADEC_TRANSFERMODE_CVI;
        break;
    case SENSOR_ANADEC_TRANSFERMODE_TVI:
        stBt656SrcType.eTransferMode = CUS_SNR_ANADEC_TRANSFERMODE_TVI;
        break;
    case SENSOR_ANADEC_TRANSFERMODE_AHD:
        stBt656SrcType.eTransferMode = CUS_SNR_ANADEC_TRANSFERMODE_AHD;
        break;
    default:
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s]  Error BT656 Src Transformat err %d\n", __FUNCTION__, psrcAttr->eTransferMode);
        stBt656SrcType.eTransferMode = CUS_SNR_ANADEC_TRANSFERMODE_NUM;
        break;
    }

    stBt656SrcType.eFormat = (CUS_SNR_Anadec_Format_e)psrcAttr->eFormat;
    if (stBt656SrcType.eFormat != CUS_SNR_ANADEC_FORMAT_NTSC && stBt656SrcType.eFormat != CUS_SNR_ANADEC_FORMAT_PAL)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s]  Error BT656 Src format err %d\n", __FUNCTION__, psrcAttr->eFormat);
        stBt656SrcType.eFormat = CUS_SNR_ANADEC_FORMAT_NUM;
    }

    nPlaneMode = gDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[nPlaneID + 1];
    else
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];

    if (pSensor && pSensor->pCus_sensor_SetSrcAttr)
    {
        if (pSensor->pCus_sensor_SetSrcAttr(pSensor, nPlaneID, &stBt656SrcType) != 0)
        {
            SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] sensor handle get src type error!\n", __FUNCTION__);
            return -1;
        }
    }

    return 0;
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
    DrvSensorMonitorInfo_t *tMonHnd = (DrvSensorMonitorInfo_t *)nDataAddr;
    u32 nSNRPadID;
    VifIntInfo_t tVifInt;
    u8 u8GroupID, u8DevID, u8ChnID;
    u8 u8PlaneID;

    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s] %d\n", __FUNCTION__, tMonHnd->nSensorMap);

    for (nSNRPadID = 0; nSNRPadID < 4; nSNRPadID++)
    {
        if (!(tMonHnd->nSensorMap & (1 << nSNRPadID)))
            continue;

        DrvVif_SNRPad2GroupID(nSNRPadID, &u8GroupID, &u8PlaneID);
        if (u8GroupID == 0xff)
            continue;

        u8DevID = u8GroupID << 2;

        DrvVif_Dev2ChnID(u8DevID, &u8ChnID);
        if (DrvVif_GetStreamMask(u8DevID))
        {
            SNRIF_DMSG(SNRIF_LOG_DBG, "[%s] nSNRPadID %d mask streaming!!!!!!!!!!\n", __FUNCTION__, nSNRPadID);
            continue;
        }

        DrvVif_IntGet(u8ChnID, &tVifInt);
        SNRIF_DMSG(SNRIF_LOG_DBG, "[%s] nSNRPadID %d, u8PhyChnID %d, FSCnt %d, FECnt %d\n", __FUNCTION__, nSNRPadID, u8ChnID, tVifInt.u32RisingCnt, tVifInt.u32LineCntHit0);
        if (tMonHnd->nMonFSCnt[nSNRPadID] == tVifInt.u32RisingCnt || tMonHnd->nMonFECnt[nSNRPadID] == tVifInt.u32LineCntHit0)
        {
            SensorIfThreadWqAdd(&gSensorIfWorkPool, _DrvSensorifMonitorProc, (void *)nSNRPadID);
        }
        else
        {
            tMonHnd->nMonFSCnt[nSNRPadID] = tVifInt.u32RisingCnt;
            tMonHnd->nMonFECnt[nSNRPadID] = tVifInt.u32LineCntHit0;
        }
    }

    CamOsTimerModify(&tMonHnd->tMonitorTimer, 1500);
}

inline s32 DrvSensorMonitor(u32 nSNRPadID, u8 nStart)
{
    static DrvSensorMonitorInfo_t tMonitorHandle;
    static u32 bTimerOn;

    if (nStart)
        tMonitorHandle.nSensorMap |= (1 << nSNRPadID);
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
    else
    {
        if (bTimerOn == 1)
        {
            SNRIF_DMSG(SNRIF_LOG_DBG, "[%s] Monitor timer delete\n", __FUNCTION__);
            CamOsTimerDelete(&tMonitorHandle.tMonitorTimer);
            bTimerOn = 0;
        }
    }

    return 0;
}

s32 DrvSensorifInitCommon(void)
{
    SensorIfThreadWqInit(&gSensorIfWorkPool);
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
EXPORT_SYMBOL(DrvSensorI2cRead);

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
EXPORT_SYMBOL(DrvSensorI2cWrite);

inline s32 DrvSensorEarlyInitSync(u32 nSNRPadID)
{
    if (DrvSensorIsEarlyInitEnabled(nSNRPadID))
    {
        u8 u8GroupID;
        u8 u8PlaneID;
        u32 nChn;
        EarlyInitSensorInfo_t tEarlyInfo;

        DrvVif_SNRPad2GroupID(nSNRPadID, &u8GroupID, &u8PlaneID);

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
    u8 u8GroupID;
    u8 u8PlaneID;
    u32 nPlaneMode, nMaxPlaneNum;
    u32 nVal, nSNRPadID, n;
    EarlyInitSensorInfo_t tEarlyInfo;

    for (nSNRPadID = 0; nSNRPadID < 4; nSNRPadID++)
    {
        str += CamOsSnprintf(str, nStrLen - (str - sBuf), "== SENSOR PAD %d ==\n", nSNRPadID);

        DrvVif_SNRPad2GroupID(nSNRPadID, &u8GroupID, &u8PlaneID);

        if (DrvSensorIsEarlyInitEnabled(nSNRPadID))
        {
            DrvSensorGetEarlyInitInfo(nSNRPadID, &tEarlyInfo);
            str += CamOsSnprintf(str, nStrLen - (str - sBuf),
                                 "EarlyInit :\t Enable=%d, ResID=%d W=%d, H=%d, Shutter=%d, Gain=%d, Fps=%d\n",
                                 DrvSensorIsEarlyInitEnabled(nSNRPadID), tEarlyInfo.u8ResId, tEarlyInfo.u32Width,
                                 tEarlyInfo.u32Height, tEarlyInfo.u32ShutterUs, tEarlyInfo.u32GainX1024,
                                 tEarlyInfo.u32FpsX1000);
        }
        else
        {
            str += CamOsSnprintf(str, nStrLen - (str - sBuf), "EarlyInit :\t Enable=0\n");
        }

        DrvSensorGetFPS(nSNRPadID, &nVal);
        str += CamOsSnprintf(str, nStrLen - (str - sBuf), "Fps x1000:\t %d\n", nVal);

        DrvSensorGetPlaneMode(nSNRPadID, &nPlaneMode);
        nMaxPlaneNum = nPlaneMode ? 2 : 1;

        for (n = 0; n < nMaxPlaneNum; n++)
        {
            SensorPlaneInfo_t tInfo;

            if (DrvSensorGetPlaneInfo(nSNRPadID, n, &tInfo) == 0)
            {
                str += CamOsSnprintf(str, nStrLen - (str - sBuf), "  == Plane %d ==\n", u8PlaneID + n);
                str += CamOsSnprintf(str, nStrLen - (str - sBuf), "  Sensor output:  X=%d, Y=%d, W=%d, H=%d\n",
                                     tInfo.nCropStartX, tInfo.nCropStartY, tInfo.nWidth, tInfo.nHeight);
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
EXPORT_SYMBOL(DrvSensorShowInfo);

inline s32 DrvRegisterSensorI2CSlaveID(u32 nSNRPadID, u32 Slaveid)
{
    ms_cus_sensor *pSensor;

    if (nSNRPadID >= 4)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    if (Slaveid)
    {
        pSensor = gDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor)
        {
            pSensor->i2c_cfg.address = Slaveid;
        }
        else
        {
            SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] No Sensor handle \n", __FUNCTION__);
            return -2;
        }
    }

    return 0;
}
EXPORT_SYMBOL(DrvRegisterSensorI2CSlaveID);

inline s32 DrvRegisterPlaneI2CSlaveID(u32 nSNRPadID, u32 nPlaneID, u32 Slaveid)
{
    ms_cus_sensor *pSensor;

    if (nSNRPadID >= 4 || nPlaneID >= 4)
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
    }

    return 0;
}
EXPORT_SYMBOL(DrvRegisterPlaneI2CSlaveID);

ms_cus_vcm g_VcmHandle[4];
i2c_handle_t g_VcmI2cHandle[4];
VcmIfAPI g_IVcmIfAPI[4];

inline s32 DrvRegisterVcmDriver(u32 nSNRPadID, VcmInitHandle pfnVcmInitHandle)
{
    ms_cus_vcm *pVcm;

    if (nSNRPadID >= 4)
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

    pVcm = &g_VcmHandle[nSNRPadID];
    memset(pVcm, 0, sizeof(ms_cus_vcm));

    pVcm->i2c_bus = memset(&g_VcmI2cHandle[nSNRPadID], 0, sizeof(i2c_handle_t));
    pVcm->vcm_if_api = &g_IVcmIfAPI[nSNRPadID];

    gDrvSensorCtx[nSNRPadID].VcmInitCallback(pVcm);
    gDrvSensorCtx[nSNRPadID].pVcmHandle = pVcm;

    DrvSensorI2CAttach(nSNRPadID, pVcm->i2c_bus);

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

    nDevID = DrvVif_ChnID2DevID(nChn);
    DrvVif_GetDev2SNRPadID(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d, nPlane %d\n", __FUNCTION__, nDevID, nSNRPadID, nPlane);

    if (nSNRPadID >= 4)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    pVcm = gDrvSensorCtx[nSNRPadID].pVcmHandle;
    if (pVcm && pVcm->pCus_vcm_SetPos)
    {
        if (pVcm->pCus_vcm_SetPos(pVcm, pos) != 0)
        {
            SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] vcm set pos error!\n", __FUNCTION__);
            return -1;
        }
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

    nDevID = DrvVif_ChnID2DevID(nChn);
    DrvVif_GetDev2SNRPadID(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d, nPlane %d\n", __FUNCTION__, nDevID, nSNRPadID, nPlane);

    if (nSNRPadID >= 4)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    pVcm = gDrvSensorCtx[nSNRPadID].pVcmHandle;
    if (pVcm && pVcm->pCus_vcm_GetCurPos)
    {
        if (pVcm->pCus_vcm_GetCurPos(pVcm, &nPos) != 0)
        {
            SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] vcm get pos error!\n", __FUNCTION__);
            return -1;
        }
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

    nDevID = DrvVif_ChnID2DevID(nChn);
    DrvVif_GetDev2SNRPadID(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    SNRIF_DMSG(SNRIF_LOG_DBG, "[%s]nDevID %d, nSNRPadID %d, nPlane %d\n", __FUNCTION__, nDevID, nSNRPadID, nPlane);

    if (nSNRPadID >= 4)
    {
        SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    pVcm = gDrvSensorCtx[nSNRPadID].pVcmHandle;
    if (pVcm && pVcm->pCus_vcm_GetMinMaxPos)
    {
        if (pVcm->pCus_vcm_GetMinMaxPos(pVcm, &nMinPos, &nMaxPos) != 0)
        {
            SNRIF_DMSG(SNRIF_LOG_WRN, "[%s] vcm get pos error!\n", __FUNCTION__);
            return -1;
        }
    }

    *min_pos = nMinPos;
    *max_pos = nMaxPos;

    return 0;
}
EXPORT_SYMBOL(DrvVcmGetMinMaxPos);
