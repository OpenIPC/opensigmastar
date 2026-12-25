#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "../../../../../../interface/include/sensor/drv_sensor_earlyinit_datatype.h"
#include "../../../../../../interface/include/sensor/drv_ss_cus_sensor.h"
#include "../../../../../../interface/include/sensor/sensor_i2c_api.h"
#include "../../../../hal/chip/ifado/inc/hal_sensor_if.h"
#include "../../../../hal/pub/hal_sensor_if_pub.h"
#include "../../../inc/csi/drv_csi.h"
#include "../../../inc/sensorif/drv_sensor_i2c.h"
#include "../../../inc/sensorif/drv_sensor_if.h"
#include "../../../inc/sensorif/drv_sensor_os.h"
#include "../../../inc/sensorif/drv_sensor_pwm.h"
#include "../../../inc/sensorif/drv_sensorif_work_pool.h"
#include "../../../inc/sensorif/sensorif_earlyinit.h"
#include "../../../inc/sensorif/sensorif_log.h"
#include "mi_sensor_datatype.h"
#include "mi_sys_datatype.h"

#define SENSOR_IF_SNRPAD_NUM 3
#define SENSOR_IF_PLANE_NUM 4
#define SENSOR_IF_HANDLE_NUM (SENSOR_IF_PLANE_NUM + 1)
#define SENSOR_IF_DEV_PER_GROUP 4

#define SENSOR_HANDLE_VER_MAJOR 2
#define SENSOR_HANDLE_VER_MINOR 2
#define SENSOR_IF_VER_MAJOR 2
#define SENSOR_IF_VER_MINOR 1
#define SENSOR_I2C_VER_MAJOR 1
#define SENSOR_I2C_VER_MINOR 1

struct DRV_SENSOR_IF_Ctx_s
{
    SensorInitHandle SensorInitCallback[6];
    ss_cus_sensor *pSensorHandle[6];
    CamOsMutex_t mutex;
    CUS_SENIF_BUS SensorIF_Inf;
    MI_U8 nPlaneMode;
    MI_U16 uI2cSlaveId;
    MI_U32 uMclK;
    MI_U8 uLaneNum;
    MI_U8 uHdrLaneNum;
    MI_U8 uDenyNotify;
    CUS_CAMSENSOR_ORIT eOrit;
    VsyncAttr_t tSyncAttr;
    MI_U32 nPhyPad;
};

typedef struct DRV_SENSOR_IF_Ctx_s DRV_SENSOR_IF_Ctx_t;

DRV_SENSOR_IF_Ctx_t g_astDrvSensorCtx[SENSOR_IF_SNRPAD_NUM];

static CUS_UserDefSnrInfo_t g_stUserDefInfo[SENSOR_IF_SNRPAD_NUM];

static vif_to_sensorif_callback_t g_vif_to_sensor_callback;

static MI_U8 g_au8PhyPadUseCnt[SENSOR_IF_SNRPAD_NUM];

i2c_handle_t g_astI2cHandle[SENSOR_IF_HANDLE_NUM][SENSOR_IF_SNRPAD_NUM];

ISensorIfAPI g_astSensorIfAPI[SENSOR_IF_HANDLE_NUM][SENSOR_IF_SNRPAD_NUM];

SensorIfThreadWqPool_t g_stSensorIfWorkPool;

static DrvSnrVifDev2SnrPad_t g_astDrvSnrVifDev2SnrPadMap[SENSOR_IF_SNRPAD_NUM];

ss_cus_sensor g_astSensorHandle[SENSOR_IF_HANDLE_NUM][SENSOR_IF_SNRPAD_NUM];

static MI_S32 _DRV_SENSOR_IF_SetCsiPatGen(MI_U32 nSNRPadID, MI_U16 lane, u8 u8Enable);

#define SNR_PAD_CHECK(pad) \
    do \
    { \
        if ((MI_U32)(pad) >= SENSOR_IF_SNRPAD_NUM) \
        { \
            SNR_LOG(SNR_LOG_ERR, "SNRPAD over range 0~%d!!\n", SENSOR_IF_SNRPAD_NUM - 1); \
            return -1; \
        } \
    } while (0)

#define SNR_PLANE_CHECK(plane) \
    do \
    { \
        if ((plane) >= SENSOR_IF_PLANE_NUM) \
        { \
            SNR_LOG(SNR_LOG_ERR, "PLANE over range 0~%d!!\n", SENSOR_IF_PLANE_NUM - 1); \
            return -1; \
        } \
    } while (0)

static ss_cus_sensor *_DRV_SENSOR_IF_GetPlaneHandle(MI_U32 nSNRPadID, MI_U32 nPlaneID)
{
    return nPlaneID < SENSOR_IF_PLANE_NUM ? g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlaneID + 1] : NULL;
}

static int _DRV_SENSOR_IF_SetParllelPinPol(MI_U32 nSNRPadID, MI_U32 HsyncPol, MI_U32 VsyncPol)
{
    SNR_PAD_CHECK(nSNRPadID);

    g_astDrvSensorCtx[nSNRPadID].tSyncAttr.HsyncPol = HsyncPol;
    g_astDrvSensorCtx[nSNRPadID].tSyncAttr.VsyncPol = VsyncPol;

    return 0;
}

static void _DRV_SENSOR_IF_GatePclk(MI_U32 nPhyPad, ss_cus_sensor *pSensor, MI_U8 bGate)
{
    if (!pSensor)
        return;

    switch (pSensor->sif_bus)
    {
        case CUS_SENIF_BUS_MIPI:
            HalSnrSetVifPclkSource(nPhyPad, 0, 0, bGate);
            break;
        case CUS_SENIF_BUS_PARL:
        case CUS_SENIF_BUS_BT656:
        case CUS_SENIF_BUS_BT1120:
            HalSnrSetVifPclkSource(nPhyPad, 1, 0, bGate);
            break;
        default:
            break;
    }
}

static s32 _DrvSensorNucModeCtrl(u32 idx, CUS_NUC_MODE_CTRL_ID_e eCtl, void *pParam)
{
    return 0;
}

MI_S32 _DRV_SENSOR_IF_SetUserDefInfo(u32 idx, CUS_UserDefSnrInfo_t stUserDefInfo)
{
    SNR_PAD_CHECK(idx);

    CamOsMemcpy(&g_stUserDefInfo[idx], &stUserDefInfo, sizeof(CUS_UserDefSnrInfo_t));

    return 0;
}

int DRV_SENSOR_IF_SetVifSetIoPad(u32 nSNRPadID, CUS_SENIF_BUS eBusType, u32 nPara)
{
    if (eBusType < CUS_SENIF_BUS_MAX)
        return HalSnrSetIoPad(nSNRPadID, eBusType, nPara);

    SNR_LOG(SNR_LOG_ERR, "[%s]Unknown BUS type %d\n", __FUNCTION__, eBusType);

    return -1;
}

s32 DRV_SENSOR_IF_SetSensorMCLK(u32 nSNRPadID, u8 bONOFF, CUS_MCLK_FREQ eMclk)
{
    u32 u32ClkRate;
    u32 u32ClkId;

    SNR_PAD_CHECK(nSNRPadID);

    if (HalSnrConvertMclk(eMclk, &u32ClkRate) != 0)
        return -1;

    if (eMclk == CUS_CMU_CLK_37P125MHZ && !SnrMclkSupport37125[nSNRPadID])
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] sensor pad %d has no 37.125 MHz clock\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    if (HalSensorGetMclkId(nSNRPadID, g_astDrvSensorCtx[nSNRPadID].SensorIF_Inf, &u32ClkId) != 0)
        return -1;

    if (bONOFF)
    {
        if (DRV_SENSOR_ClkEnable(u32ClkId) != 0 || DRV_SENSOR_ClkSetRate(u32ClkId, u32ClkRate) != 0)
            return -1;
    }
    else
    {
        DRV_SENSOR_ClkSetRate(u32ClkId, 27000000);
        DRV_SENSOR_ClkDisable(u32ClkId);
    }

    return 0;
}

static s32 _DRV_SENSOR_IF_CsiCtrl(u32 pad, CUS_CSI_CTRL_ID_e eCtlId, void *pParam)
{
    s32 nRet = 0;

    switch (eCtlId)
    {
        case CUS_CSI_CTRL_ID_RESET:
        {
            CUS_CSI_RESET_PARAM_t *p = pParam;

            nRet = DRV_CSI_MacSoftwareReset(pad, p->uReset);
            break;
        }
        case CUS_CSI_CTRL_ID_VC_EN:
        {
            CUS_CSI_VC_EN_PARAM_t *p = pParam;

            nRet = DRV_CSI_MacVCEn(pad, p->uVCEn);
            break;
        }
        case CUS_CSI_CTRL_ID_VC_PD:
        {
            CUS_CSI_VC_PD_PARAM_t *p = pParam;

            nRet = DRV_CSI_AtopPdCh(pad, p->uPDEn);
            break;
        }
        default:
            return -2;
    }

    return nRet < 0 ? -1 : 0;
}

static MI_S32 _DRV_SENSOR_IF_SetCsiYuvOrderSwap(MI_U32 idx, MI_U8 swap)
{
    return DRV_CSI_SetYuvOrderSwap(idx, swap);
}

static MI_S32 _DRV_SENSOR_IF_SetCsiHDRMode(MI_U32 idx, CUS_HDR_MODE hdr_mode, MI_U8 bon_off)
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
            SNR_LOG(SNR_LOG_ERR, "[%s] HDR Mode not defined!\n", __FUNCTION__);
            return -2;
    }

    return DRV_CSI_SetHdrMode(idx, eHDRMode, bon_off);
}

static MI_S32 _DRV_SENSOR_IF_SetCsiLongPacket(MI_U32 idx, MI_U16 ctl_cfg0_15, MI_U16 ctl_cfg16_31, MI_U16 ctl_cfg32_47)
{
    return DRV_CSI_SetLongPacket(idx, ctl_cfg0_15, ctl_cfg16_31, ctl_cfg32_47);
}

static MI_S32 _DRV_SENSOR_IF_SetCsiLane(MI_U32 idx, MI_U16 lane, MI_U8 bon_off)
{
    return DRV_CSI_SetLane(idx, lane, bon_off);
}

static int _DRV_SENSOR_IF_SetSensorReset(MI_U32 nSNRPadID, CUS_CLK_POL ePOL)
{
    ss_cus_sensor *pSensor;

    if (SENSORIF_EARLYINIT_IsEarlyInitEnabled(nSNRPadID))
    {
        SNR_LOG(SNR_LOG_DBG, "[%s] skip reset\n", __FUNCTION__);
        return -1;
    }

    SNR_PAD_CHECK(nSNRPadID);

    pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
    if (pSensor)
    {
        return HalSnrSetRst(nSNRPadID, pSensor->sif_bus, ePOL == CUS_CLK_POL_NEG);
    }
    else
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] unknown sensor handle\n", __FUNCTION__);
        return -1;
    }
}

static int _DRV_SENSOR_IF_SetSensorPdwn(u32 nSNRPadID, CUS_CLK_POL ePOL)
{
    ss_cus_sensor *pSensor;

    if (SENSORIF_EARLYINIT_IsEarlyInitEnabled(nSNRPadID))
    {
        SNR_LOG(SNR_LOG_DBG, "[%s] skip pdwn\n", __FUNCTION__);
        return -1;
    }

    SNR_PAD_CHECK(nSNRPadID);

    pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
    if (pSensor)
    {
        return HalSnrSetPdwn(nSNRPadID, pSensor->sif_bus, ePOL == CUS_CLK_POL_NEG);
    }
    else
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] unknown sensor handle\n", __FUNCTION__);
        return -1;
    }
}

static MI_S32 _DRV_SENSOR_IF_ConvertCsiClk(CUS_CSI_CLK eClk, MI_U32 *nClk)
{
    switch (eClk)
    {
        case CUS_CSI_CLK_DISABLE:
            *nClk = 0;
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
            *nClk = 0;
            return -2;
    }

    return 0;
}

static MI_S32 _DRV_SENSOR_IF_SetCsiClk(MI_U32 idx, CUS_CSI_CLK eClk)
{
    MI_U32 nClk = 0;

    if (_DRV_SENSOR_IF_ConvertCsiClk(eClk, &nClk) < 0)
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] CSI Clock not defined!\n", __FUNCTION__);
        return -1;
    }

    return DRV_CSI_SetClk(idx, nClk);
}

MI_S32 DRV_SENSOR_IF_GetUserDefInfo(u32 idx, CUS_UserDefSnrInfo_t *pstUserDefInfo)
{
    SNR_PAD_CHECK(idx);

    CamOsMemcpy(pstUserDefInfo, &g_stUserDefInfo[idx], sizeof(CUS_UserDefSnrInfo_t));

    return 0;
}

MI_S32 DRV_SENSOR_IF_GetInfo(MI_U32 nSNRPadID, MI_SNR_PADInfo_t *pInfo)
{
    ss_cus_sensor *pSensor = NULL;
    MI_U8 i;
    u32 nPlaneMode;

    SNR_PAD_CHECK(nSNRPadID);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (i = 0; i < SENSOR_IF_PLANE_NUM; i++)
        {
            pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[i + 1];
            if (pSensor)
                break;
        }
    }
    else
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];

    if (!pSensor)
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] nSNRPadID %d is not registered!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    CamOsMemset(pInfo, 0, sizeof(MI_SNR_PADInfo_t));

    switch (pSensor->sif_bus)
    {
        case CUS_SENIF_BUS_PARL:
        case CUS_SENIF_BUS_BT601:
            pInfo->eIntfMode = E_MI_SNR_MODE_DIGITAL_CAMERA;
            break;
        case CUS_SENIF_BUS_MIPI:
            pInfo->eIntfMode = E_MI_SNR_MODE_MIPI;
            pInfo->unIntfAttr.stMipiAttr.u32DataFormat = pSensor->interface_attr.attr_mipi.mipi_data_format;
            pInfo->unIntfAttr.stMipiAttr.u32LaneNum = pSensor->interface_attr.attr_mipi.mipi_lane_num;
            break;
        case CUS_SENIF_BUS_BT656:
            pInfo->eIntfMode = E_MI_SNR_MODE_BT656;
            pInfo->unIntfAttr.stBt656Attr.eClkEdge = (MI_SNR_ClkEdge_e)pSensor->interface_attr.attr_bt656.bt656_clkedge;
            pInfo->unIntfAttr.stBt656Attr.eBitSwap = pSensor->interface_attr.attr_bt656.bt656_bit_swap;
            pInfo->unIntfAttr.stBt656Attr.stSyncAttr.VsyncDelay = pSensor->interface_attr.attr_bt656.bt656_vsync_delay;
            break;
        case CUS_SENIF_BUS_BT1120:
            pInfo->eIntfMode = E_MI_SNR_MODE_BT1120_STANDARD;
            pInfo->unIntfAttr.stBt656Attr.eClkEdge = (MI_SNR_ClkEdge_e)pSensor->interface_attr.attr_bt656.bt656_clkedge;
            pInfo->unIntfAttr.stBt656Attr.eBitSwap = pSensor->interface_attr.attr_bt656.bt656_bit_swap;
            pInfo->unIntfAttr.stBt656Attr.stSyncAttr.VsyncDelay = pSensor->interface_attr.attr_bt656.bt656_vsync_delay;
            break;
        default:
            pInfo->eIntfMode = E_MI_SNR_MODE_MAX;
            break;
    }

    switch (pSensor->sif_bus == CUS_SENIF_BUS_MIPI ? pSensor->interface_attr.attr_mipi.mipi_hdr_mode : CUS_HDR_MODE_NONE)
    {
        case CUS_HDR_MODE_NONE:
            pInfo->eHDRMode = E_MI_SNR_HDR_TYPE_OFF;
            break;
        case CUS_HDR_MODE_SONY_DOL:
            pInfo->eHDRMode = E_MI_SNR_HDR_TYPE_DOL;
            break;
        case CUS_HDR_MODE_DCG:
            pInfo->eHDRMode = E_MI_SNR_HDR_TYPE_DCG;
            break;
        case CUS_HDR_MODE_VC:
            pInfo->eHDRMode = E_MI_SNR_HDR_TYPE_VC;
            break;
        case CUS_HDR_MODE_COMP:
            pInfo->eHDRMode = E_MI_SNR_HDR_TYPE_COMP;
            break;
        case CUS_HDR_MODE_LI:
            pInfo->eHDRMode = E_MI_SNR_HDR_TYPE_LI;
            break;
        case CUS_HDR_MODE_COMP_VS:
            pInfo->eHDRMode = E_MI_SNR_HDR_TYPE_COMPVS;
            break;
        default:
            pInfo->eHDRMode = E_MI_SNR_HDR_TYPE_MAX;
            break;
    }

    if (nPlaneMode)
    {
        if (pSensor->sif_bus == CUS_SENIF_BUS_MIPI && pSensor->interface_attr.attr_mipi.mipi_hdr_fusion_type != CUS_HDR_FUSION_TYPE_NONE)
            pInfo->eHDRFusionType = (MI_SNR_HDRFusionType_e)pSensor->interface_attr.attr_mipi.mipi_hdr_fusion_type;
        else
            pInfo->eHDRFusionType = E_MI_SNR_HDR_FUSION_TYPE_2T1;
    }
    else
        pInfo->eHDRFusionType = E_MI_SNR_HDR_FUSION_TYPE_NONE;

    pInfo->bEarlyInit = SENSORIF_EARLYINIT_IsEarlyInitEnabled(nSNRPadID) ? TRUE : FALSE;

    for (i = 0; i < SENSOR_IF_PLANE_NUM; i++)
    {
        if (!g_astDrvSensorCtx[nSNRPadID].pSensorHandle[i + 1])
            break;
        pInfo->u32PlaneCount++;
    }

    return 0;
}

MI_S32 DRV_SENSOR_IF_ExSensorConvertMclk(MI_U32 mclk)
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
            SNR_LOG(SNR_LOG_ERR, "[%s] sensor not support this mclk!\n", __FUNCTION__);
            return -2;
    }
}

void _DRV_SENSOR_IF_Register_CallBack(vif_to_sensorif_callback_t callback)
{
    g_vif_to_sensor_callback = callback;
}

void _DRV_SENSOR_IF_UnRegister_CallBack(void)
{
    g_vif_to_sensor_callback.skip_frame = NULL;
}

void DRV_SENSOR_IF_GetParllelPinPol(u32 SnrPad, u32 *HsyncPol, u32 *VsyncPol)
{
    if (SnrPad >= SENSOR_IF_SNRPAD_NUM)
        return;

    *HsyncPol = g_astDrvSensorCtx[SnrPad].tSyncAttr.HsyncPol;
    *VsyncPol = g_astDrvSensorCtx[SnrPad].tSyncAttr.VsyncPol;
}

u32 DRV_SENSOR_IF_GetParallelPinMsbShift(u32 nSNRPadID)
{
    return HalSnrGetParaPinMSBShift(nSNRPadID);
}

void DRV_SENSOR_IF_CtxInit(void)
{
    u32 i;

    CamOsMemset(g_astDrvSensorCtx, 0, sizeof(g_astDrvSensorCtx));

    for (i = 0; i < SENSOR_IF_SNRPAD_NUM; i++)
    {
        g_astDrvSensorCtx[i].nPhyPad = i;
        g_au8PhyPadUseCnt[i] = 0;
    }
}

MI_S32 DRV_SENSOR_IF_RegisterSensorI2CSlaveID(MI_U32 nSNRPadID, MI_U32 Slaveid)
{
    ss_cus_sensor *pSensor;

    SNR_PAD_CHECK(nSNRPadID);

    if (!Slaveid)
        return 0;

    pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
    if (pSensor)
    {
        pSensor->i2c_cfg.address = Slaveid;
        return 0;
    }
    else
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] No Sensor handle \n", __FUNCTION__);
        return -2;
    }
}

MI_S32 DRV_SENSOR_IF_RegisterPlaneI2CSlaveID(MI_U32 nSNRPadID, MI_U32 nPlaneID, MI_U32 Slaveid)
{
    ss_cus_sensor *pSensor;

    SNR_PAD_CHECK(nSNRPadID);
    SNR_PLANE_CHECK(nPlaneID);

    if (!Slaveid)
        return 0;

    pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlaneID + 1];
    if (pSensor)
    {
        pSensor->i2c_cfg.address = Slaveid;
        return 0;
    }
    else
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] No Sensor Plane \n", __FUNCTION__);
        return -1;
    }
}

int DRV_SENSOR_IF_ExSetMclk(MI_U32 nSNRPadID, MI_U32 mclk)
{
    ss_cus_sensor *pSensor;
    MI_U8 i;
    MI_U8 nPlaneMode;

    SNR_PAD_CHECK(nSNRPadID);

    if (!mclk)
        return 0;

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (i = 0; i < SENSOR_IF_PLANE_NUM; i++)
        {
            pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[i + 1];
            if (!pSensor)
                return -2;
            pSensor->mclk = DRV_SENSOR_IF_ExSensorConvertMclk(mclk);
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor)
            pSensor->mclk = DRV_SENSOR_IF_ExSensorConvertMclk(mclk);
    }

    return 0;
}

int DRV_SENSOR_IF_ExSetLaneNum(MI_U32 nSNRPadID, int uNumLane)
{
    ss_cus_sensor *pSensor;

    SNR_PAD_CHECK(nSNRPadID);

    if (!uNumLane)
        return 0;

    pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
    if (pSensor)
    {
        pSensor->interface_attr.attr_mipi.mipi_lane_num = uNumLane;
        return 0;
    }
    else
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] No Linear Sensor handle \n", __FUNCTION__);
        return -2;
    }
}

int DRV_SENSOR_IF_ExSetHdrLaneNum(MI_U32 uSNRPadID, MI_U8 uPlaneId, MI_U8 uNumLane)
{
    ss_cus_sensor *pSensor;

    SNR_PAD_CHECK(uSNRPadID);
    SNR_PLANE_CHECK(uPlaneId);

    if (!uNumLane)
        return 0;

    pSensor = g_astDrvSensorCtx[uSNRPadID].pSensorHandle[uPlaneId + 1];
    if (pSensor)
    {
        pSensor->interface_attr.attr_mipi.mipi_lane_num = uNumLane;
        return 0;
    }
    else
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] Plane %d no HDR Sensor handle \n", __FUNCTION__, uPlaneId);
        return -2;
    }
}

int DRV_SENSOR_IF_SetAnaLaneSelect(MI_U32 usmipi_pad, MI_U32 lane_num, unsigned char *laneselect)
{
    return Drv_CSI_SetAnaLaneSelect(usmipi_pad, lane_num, laneselect);
}

int DRV_SENSOR_IF_SetAnaLaneSwap(MI_U32 usmipi_pad, MI_U32 lane_num, unsigned char *Swap)
{
    return Drv_CSI_SetAnaLaneSwap(usmipi_pad, lane_num, Swap);
}

int DRV_SENSOR_IF_SetExternalConfig(int u32SnrPad, int eHwClass, MI_SYSCFG_SENSOR_ExternalConfig_t *puExtCfg)
{
    MI_SYSCFG_SENSOR_ExternalPadMuxConfig_t *pstPadMuxConfig;
    u32 i;
    u32 nPadModeID;

    SNR_PAD_CHECK(u32SnrPad);

    switch (eHwClass)
    {
        case E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_PADMUX:
            pstPadMuxConfig = &puExtCfg->uExternalConfig.tExtCfgPadmux;
            for (i = 0; i < pstPadMuxConfig->u32ConfigGroupNum; i++)
            {
                for (nPadModeID = 0; nPadModeID < E_SNR_PADMODE_MAX; nPadModeID++)
                {
                    if (CamOsStrncmp(SnrPadModeAttr[nPadModeID].nPadConfigName, pstPadMuxConfig->stPadMuxConfig[i].cName, 32) == 0)
                    {
                        CamOsPrintf("padmux  %s:%d\n", pstPadMuxConfig->stPadMuxConfig[i].cName, pstPadMuxConfig->stPadMuxConfig[i].s32Value);
                        HalSnrSetPadMode(nPadModeID, pstPadMuxConfig->stPadMuxConfig[i].s32Value);
                        break;
                    }
                }
                if (nPadModeID == E_SNR_PADMODE_MAX)
                    SNR_LOG(SNR_LOG_DBG, "can't find this padmux!!\n");
            }
            break;
        case E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_GPIO:
            break;
        case E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_MIPI:
            g_astDrvSensorCtx[u32SnrPad].uLaneNum = puExtCfg->uExternalConfig.tExtCfgMipi.u8LaneNum;
            g_astDrvSensorCtx[u32SnrPad].uHdrLaneNum = puExtCfg->uExternalConfig.tExtCfgMipi.u8HdrLaneNum;
            g_astDrvSensorCtx[u32SnrPad].SensorIF_Inf = CUS_SENIF_BUS_MIPI;
            DRV_SENSOR_IF_SetAnaLaneSelect(u32SnrPad, puExtCfg->uExternalConfig.tExtCfgMipi.u8LaneNum, puExtCfg->uExternalConfig.tExtCfgMipi.u8LaneSelect);
            DRV_SENSOR_IF_SetAnaLaneSwap(u32SnrPad, puExtCfg->uExternalConfig.tExtCfgMipi.u8LaneNum, puExtCfg->uExternalConfig.tExtCfgMipi.u8LaneSwap);
            break;
        case E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_I2C:
            if (puExtCfg->uExternalConfig.tExtCfgI2c.u8SlaveId)
                g_astDrvSensorCtx[u32SnrPad].uI2cSlaveId = puExtCfg->uExternalConfig.tExtCfgI2c.u8SlaveId;
            break;
        case E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_CLOCK:
            g_astDrvSensorCtx[u32SnrPad].uMclK = puExtCfg->uExternalConfig.tExtCfgClock.u32Mclk;
            break;
        default:
            break;
    }

    return 0;
}

MI_S32 DRV_SENSOR_IF_SensorHandleVer(MI_U32 version_major, MI_U32 version_minor)
{
    if (version_major == SENSOR_HANDLE_VER_MAJOR)
    {
        if (version_minor != SENSOR_HANDLE_VER_MINOR)
            SNR_LOG(SNR_LOG_ERR, "check handle minor ver: 0x%x(ver:0x%X)\n", version_minor, SENSOR_HANDLE_VER_MINOR);
        return 0;
    }
    else
    {
        SNR_LOG(SNR_LOG_ERR, "\nGet handle major ver: 0x%x Error (ver:0x%X)\n", version_major, SENSOR_HANDLE_VER_MAJOR);
        return -1;
    }
}

MI_S32 DRV_SENSOR_IF_SensorIFVer(MI_U32 version_major, MI_U32 version_minor)
{
    if (version_major == SENSOR_IF_VER_MAJOR)
    {
        if (version_minor != SENSOR_IF_VER_MINOR)
            SNR_LOG(SNR_LOG_ERR, "check sensorif minor ver: 0x%x (ver:0x%X)\n", version_minor, SENSOR_IF_VER_MINOR);
        return 0;
    }
    else
    {
        SNR_LOG(SNR_LOG_ERR, "\nGet sensorif major ver: 0x%x Error (ver:0x%X)\n", version_major, SENSOR_IF_VER_MAJOR);
        return -1;
    }
}

MI_S32 DRV_SENSOR_IF_SensorI2CVer(MI_U32 version_major, MI_U32 version_minor)
{
    if (version_major == SENSOR_I2C_VER_MAJOR)
    {
        if (version_minor != SENSOR_I2C_VER_MINOR)
            SNR_LOG(SNR_LOG_ERR, "sensor i2c driver minor ver: 0x%x (ver:0x%X)\n", version_minor, SENSOR_I2C_VER_MINOR);
        return 0;
    }
    else
    {
        SNR_LOG(SNR_LOG_ERR, "Get Sensor i2c driver major ver: 0x%x Error (ver:0x%X)\n", version_major, SENSOR_I2C_VER_MAJOR);
        return -1;
    }
}

MI_S32 DRV_SENSOR_IF_RegisterSensorDriverEx(MI_U32 nSNRPadID, SensorInitHandle pfnSensorInitHandle, void *pPrivateData)
{
    ss_cus_sensor *pSensor;
    MI_U32 nOffset = 0;

    SNR_PAD_CHECK(nSNRPadID);

    CamOsPrintf("pad %d register", nSNRPadID);

    if (g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nOffset])
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] There is sensor handle registered!\n", __FUNCTION__);
        return -1;
    }

    g_astDrvSensorCtx[nSNRPadID].SensorInitCallback[nOffset] = pfnSensorInitHandle;
    pSensor = &g_astSensorHandle[nOffset][nSNRPadID];
    CamOsMemset(pSensor, 0, sizeof(ss_cus_sensor));
    CamOsMemset(&g_astI2cHandle[nOffset][nSNRPadID], 0, sizeof(i2c_handle_t));

    pSensor->private_data = pPrivateData;
    pSensor->i2c_bus = &g_astI2cHandle[nOffset][nSNRPadID];
    pSensor->i2c_bus->nSensorID = nSNRPadID;
    pSensor->sensor_if_api = &g_astSensorIfAPI[nOffset][nSNRPadID];
    pSensor->sensor_if_api->MCLK = DRV_SENSOR_IF_SetSensorMCLK;
    pSensor->sensor_if_api->PowerOff = _DRV_SENSOR_IF_SetSensorPdwn;
    pSensor->sensor_if_api->Reset = _DRV_SENSOR_IF_SetSensorReset;
    pSensor->sensor_if_api->SetVIF_ParPinPol = _DRV_SENSOR_IF_SetParllelPinPol;
    pSensor->sensor_if_api->SetIOPad = DRV_SENSOR_IF_SetVifSetIoPad;
    pSensor->sensor_if_api->SetCSI_Clk = _DRV_SENSOR_IF_SetCsiClk;
    pSensor->sensor_if_api->SetCSI_Lane = _DRV_SENSOR_IF_SetCsiLane;
    pSensor->sensor_if_api->SetCSI_LongPacketType = _DRV_SENSOR_IF_SetCsiLongPacket;
    pSensor->sensor_if_api->SetCSI_hdr_mode = _DRV_SENSOR_IF_SetCsiHDRMode;
    pSensor->sensor_if_api->SetCSI_yuv_order_swap = _DRV_SENSOR_IF_SetCsiYuvOrderSwap;
    pSensor->sensor_if_api->SetCSI_PatternGen = _DRV_SENSOR_IF_SetCsiPatGen;
    pSensor->sensor_if_api->CsiCtrl = _DRV_SENSOR_IF_CsiCtrl;
    pSensor->sensor_if_api->SetSkipFrame = _DRV_SENSOR_IF_SetSkipFrame;
    pSensor->sensor_if_api->NucModeCtrl = _DrvSensorNucModeCtrl;
    pSensor->sensor_if_api->SetUserDefInfo = _DRV_SENSOR_IF_SetUserDefInfo;

    g_astDrvSensorCtx[nSNRPadID].SensorInitCallback[nOffset](pSensor);
    g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nOffset] = pSensor;
    g_astDrvSensorCtx[nSNRPadID].nPlaneMode = 0;
    pSensor->i2c_bus->pdata = pSensor;

    DRV_SENSOR_I2C_Attach(nSNRPadID, pSensor->i2c_bus);

    if (g_astDrvSensorCtx[nSNRPadID].uI2cSlaveId)
        DRV_SENSOR_IF_RegisterSensorI2CSlaveID(nSNRPadID, g_astDrvSensorCtx[nSNRPadID].uI2cSlaveId);

    if (g_astDrvSensorCtx[nSNRPadID].uMclK)
        DRV_SENSOR_IF_ExSetMclk(nSNRPadID, g_astDrvSensorCtx[nSNRPadID].uMclK / 1000);

    if (g_astDrvSensorCtx[nSNRPadID].uLaneNum)
        DRV_SENSOR_IF_ExSetLaneNum(nSNRPadID, g_astDrvSensorCtx[nSNRPadID].uLaneNum);

    return 0;
}

MI_S32 DRV_SENSOR_IF_RegisterSensorDriver(MI_U32 nSNRPadID, SensorInitHandle pfnSensorInitHandle)
{
    return DRV_SENSOR_IF_RegisterSensorDriverEx(nSNRPadID, pfnSensorInitHandle, NULL);
}

MI_S32 DRV_SENSOR_IF_RegisterPlaneDriverEx(MI_U32 nSNRPadID, MI_U32 nPlaneID, SensorInitHandle pfnSensorInitHandle, void *pPrivateData)
{
    ss_cus_sensor *pSensor;
    MI_U32 nOffset = nPlaneID + 1;

    SNR_PAD_CHECK(nSNRPadID);
    SNR_PLANE_CHECK(nPlaneID);

    if (g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nOffset])
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] There is plane handle registered!\n", __FUNCTION__);
        return -1;
    }

    g_astDrvSensorCtx[nSNRPadID].SensorInitCallback[nOffset] = pfnSensorInitHandle;
    pSensor = &g_astSensorHandle[nOffset][nSNRPadID];
    CamOsMemset(pSensor, 0, sizeof(ss_cus_sensor));
    CamOsMemset(&g_astI2cHandle[nOffset][nSNRPadID], 0, sizeof(i2c_handle_t));

    pSensor->i2c_bus = &g_astI2cHandle[nOffset][nSNRPadID];
    pSensor->sensor_if_api = &g_astSensorIfAPI[nOffset][nSNRPadID];
    pSensor->private_data = pPrivateData;
    pSensor->sensor_if_api->MCLK = DRV_SENSOR_IF_SetSensorMCLK;
    pSensor->sensor_if_api->PowerOff = _DRV_SENSOR_IF_SetSensorPdwn;
    pSensor->sensor_if_api->Reset = _DRV_SENSOR_IF_SetSensorReset;
    pSensor->sensor_if_api->SetVIF_ParPinPol = _DRV_SENSOR_IF_SetParllelPinPol;
    pSensor->sensor_if_api->SetIOPad = DRV_SENSOR_IF_SetVifSetIoPad;
    pSensor->sensor_if_api->SetCSI_Clk = _DRV_SENSOR_IF_SetCsiClk;
    pSensor->sensor_if_api->SetCSI_Lane = _DRV_SENSOR_IF_SetCsiLane;
    pSensor->sensor_if_api->SetCSI_LongPacketType = _DRV_SENSOR_IF_SetCsiLongPacket;
    pSensor->sensor_if_api->SetCSI_hdr_mode = _DRV_SENSOR_IF_SetCsiHDRMode;
    pSensor->sensor_if_api->SetCSI_yuv_order_swap = _DRV_SENSOR_IF_SetCsiYuvOrderSwap;
    pSensor->sensor_if_api->SetCSI_PatternGen = _DRV_SENSOR_IF_SetCsiPatGen;
    pSensor->sensor_if_api->SetSkipFrame = _DRV_SENSOR_IF_SetSkipFrame;
    pSensor->sensor_if_api->CsiCtrl = _DRV_SENSOR_IF_CsiCtrl;
    pSensor->sensor_if_api->NucModeCtrl = _DrvSensorNucModeCtrl;
    pSensor->sensor_if_api->SetUserDefInfo = _DRV_SENSOR_IF_SetUserDefInfo;

    g_astDrvSensorCtx[nSNRPadID].SensorInitCallback[nOffset](pSensor);
    g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nOffset] = pSensor;
    g_astDrvSensorCtx[nSNRPadID].nPlaneMode = 0;
    pSensor->i2c_bus->pdata = pSensor;

    DRV_SENSOR_I2C_Attach(nSNRPadID, pSensor->i2c_bus);

    if (g_astDrvSensorCtx[nSNRPadID].uI2cSlaveId)
        DRV_SENSOR_IF_RegisterPlaneI2CSlaveID(nSNRPadID, nPlaneID, g_astDrvSensorCtx[nSNRPadID].uI2cSlaveId);

    if (g_astDrvSensorCtx[nSNRPadID].uHdrLaneNum)
        DRV_SENSOR_IF_ExSetHdrLaneNum(nSNRPadID, nPlaneID, g_astDrvSensorCtx[nSNRPadID].uHdrLaneNum);

    return 0;
}

MI_S32 DRV_SENSOR_IF_RegisterPlaneDriver(MI_U32 nSNRPadID, MI_U32 nPlaneID, SensorInitHandle pfnSensorInitHandle)
{
    return DRV_SENSOR_IF_RegisterPlaneDriverEx(nSNRPadID, nPlaneID, pfnSensorInitHandle, NULL);
}

MI_S32 DRV_SENSOR_IF_Exist(MI_U32 nSNRPadID)
{
    SNR_PAD_CHECK(nSNRPadID);

    if (g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0] || g_astDrvSensorCtx[nSNRPadID].pSensorHandle[1])
        return 0;

    SNR_LOG(SNR_LOG_ERR, "[%s] Sensor %d exist fail!\n", __FUNCTION__, nSNRPadID);

    return -1;
}

MI_S32 DRV_SENSOR_IF_Enable(MI_U32 nSNRPadID)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlaneMode;
    MI_U8 nPlane;
    MI_U8 nStop = 0;
    MI_U8 nPhyPad;
    ss_cus_sensor *pLast = NULL;
    MI_U32 nTimtoutCnt = 0;
    MI_SNR_PADInfo_t tInfo;

    SNR_PAD_CHECK(nSNRPadID);

    if (DRV_SENSOR_IF_GetInfo(nSNRPadID, &tInfo) != 0)
        return -1;

    nPhyPad = g_astDrvSensorCtx[nSNRPadID].nPhyPad;
    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    g_astDrvSensorCtx[nPhyPad].uDenyNotify = 0;
    g_au8PhyPadUseCnt[nPhyPad]++;

    while (SENSORIF_EARLYINIT_IsEarlyInitEnabled(nSNRPadID) == -1)
    {
        EarlyInitSensorInfo_t tSnrInfo;

        SENSORIF_EARLYINIT_GetEarlyInitInfo(nSNRPadID, &tSnrInfo);
        if (nTimtoutCnt > tSnrInfo.u32TimeoutMs)
        {
            SNR_LOG(SNR_LOG_ERR, "[%s] EarlyInit %d ms timeout, change to Non-EarlyInit mode\n", __FUNCTION__, tSnrInfo.u32TimeoutMs);
            SENSORIF_EARLYINIT_StopEarlyInit(nSNRPadID);
            SENSORIF_EARLYINIT_ClearEarlyInitStatus(nSNRPadID);
            nStop = 1;
            break;
        }
        nTimtoutCnt++;
        CamOsMsSleep(1);
    }

    for (nPlane = 1; nPlane < SENSOR_IF_HANDLE_NUM; nPlane++)
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlaneMode ? nPlane : 0];
        if (pSensor)
        {
            pLast = pSensor;
            CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            if (nStop)
                pSensor->sensor_ae_info_cfg.enType = CUS_FASTAE_EXEC_TYPE_OFF;
            if (pSensor->pCus_sensor_poweron && g_au8PhyPadUseCnt[nPhyPad] == 1)
                pSensor->pCus_sensor_poweron(pSensor, nSNRPadID);
            if (!SENSORIF_EARLYINIT_IsEarlyInitEnabled(nSNRPadID))
            {
                if (pSensor->pCus_sensor_init)
                {
                    if (pSensor->pCus_sensor_init(pSensor) < 0)
                    {
                        SNR_LOG(SNR_LOG_ERR, "[%s] Sensor initial fail!\n", __FUNCTION__);
                        g_au8PhyPadUseCnt[nPhyPad]--;
                        if (g_au8PhyPadUseCnt[nPhyPad] == 0)
                        {
                            for (; nPlane > 0; nPlane--)
                            {
                                pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlaneMode ? nPlane : 0];
                                if (pSensor && pSensor->pCus_sensor_poweroff)
                                    pSensor->pCus_sensor_poweroff(pSensor, nSNRPadID);
                            }
                        }
                        CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                        return -1;
                    }
                }
            }
            if (pSensor->pCus_sensor_post_init)
                pSensor->pCus_sensor_post_init(pSensor, nSNRPadID);
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        }
        if (!nPlaneMode)
            break;
    }

    _DRV_SENSOR_IF_GatePclk(nPhyPad, pLast, 0);
    DRV_SNR_PWM_MulSnrRTPwmEnable(nSNRPadID);

    return 0;
}

MI_S32 DRV_SENSOR_IF_Disable(MI_U32 nSNRPadID)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlaneMode;
    MI_U8 nPlane;
    MI_U8 nPhyPad;
    ss_cus_sensor *pLast = NULL;

    SNR_PAD_CHECK(nSNRPadID);

    nPhyPad = g_astDrvSensorCtx[nSNRPadID].nPhyPad;
    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (g_au8PhyPadUseCnt[nPhyPad] == 0)
        return 0;

    g_au8PhyPadUseCnt[nPhyPad]--;
    if (g_au8PhyPadUseCnt[nPhyPad])
        return 0;

    for (nPlane = 1; nPlane < SENSOR_IF_HANDLE_NUM; nPlane++)
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlaneMode ? nPlane : 0];
        if (pSensor)
            pLast = pSensor;
        if (pSensor && pSensor->pCus_sensor_poweroff)
            pSensor->pCus_sensor_poweroff(pSensor, nSNRPadID);
        if (!nPlaneMode)
            break;
    }

    DRV_SNR_PWM_MulSnrRTPwmDisable(nSNRPadID);
    SENSORIF_EARLYINIT_ClearEarlyInitStatus(nSNRPadID);

    _DRV_SENSOR_IF_GatePclk(nPhyPad, pLast, 1);

    return 0;
}

MI_S32 DRV_SENSOR_IF_EarlyInitStreamOn(MI_U32 nSNRPadID)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlaneMode;
    MI_U8 nPlane;
    EarlyInitSensorInfo_t tEarlyInfo;

    SNR_PAD_CHECK(nSNRPadID);

    SENSORIF_EARLYINIT_GetEarlyInitInfo(nSNRPadID, &tEarlyInfo);

    if (!SENSORIF_EARLYINIT_IsEarlyInitEnabled(nSNRPadID) || tEarlyInfo.u8StreamOnoff == 1)
        return 0;

    CamOsPrintf(KERN_DEBUG "[%s] earlyinit shutter LEF:%u, MEF:%u, SEF:%u\n", __FUNCTION__, tEarlyInfo.u32ShutterUs, tEarlyInfo.u32ShutterMedUs, tEarlyInfo.u32ShutterShortUs);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < SENSOR_IF_PLANE_NUM; nPlane++)
        {
            pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_streamon)
            {
                CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                pSensor->pCus_sensor_streamon(pSensor, nSNRPadID);
                CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            }
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_streamon)
        {
            CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            pSensor->pCus_sensor_streamon(pSensor, nSNRPadID);
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        }
    }

    return 0;
}

MI_S32 DRV_SENSOR_IF_GetPlaneMode(MI_U32 nSNRPadID, MI_U8 *nPlaneMode)
{
    SNR_PAD_CHECK(nSNRPadID);

    *nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;

    return 0;
}

MI_S32 DRV_SENSOR_IF_GetPlaneInfo(MI_U32 nSNRPadID, MI_U32 nPlaneID, MI_SNR_PlaneInfo_t *pInfo)
{
    ss_cus_sensor *pSensor;
    cus_camsensor_res *pSnrRes;
    MI_U8 nPlaneMode;
    MI_U8 bSetPixel = 1;

    SNR_PAD_CHECK(nSNRPadID);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    pSensor = nPlaneMode ? _DRV_SENSOR_IF_GetPlaneHandle(nSNRPadID, nPlaneID) : g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
    if (!pSensor)
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] No Sensor handle at plane %d\n", __FUNCTION__, nPlaneID);
        return -2;
    }

    if (!pInfo)
        return -1;

    CamOsMemset(pInfo, 0, sizeof(MI_SNR_PlaneInfo_t));
    CamOsStrncpy((char *)pInfo->s8SensorName, pSensor->strSensorStreamName, sizeof(pInfo->s8SensorName) - 1);
    pInfo->u32PlaneID = nPlaneID;
    pInfo->eHdrSrc = E_MI_SNR_HDR_SOURCE_VC0;
    pSnrRes = &pSensor->video_res_supported.res[pSensor->video_res_supported.ulcur_res];
    pInfo->stCapRect.u16Width = pSnrRes->u16width;
    pInfo->stCapRect.u16Height = pSnrRes->u16height;
    pInfo->stCapRect.u16X = pSnrRes->u16crop_start_x;
    pInfo->stCapRect.u16Y = pSnrRes->u16crop_start_y;

    switch (pSensor->data_prec)
    {
        case CUS_DATAPRECISION_8:
            pInfo->ePixPrecision = E_MI_SYS_DATA_PRECISION_8BPP;
            break;
        case CUS_DATAPRECISION_10:
            pInfo->ePixPrecision = E_MI_SYS_DATA_PRECISION_10BPP;
            break;
        case CUS_DATAPRECISION_12:
            pInfo->ePixPrecision = E_MI_SYS_DATA_PRECISION_12BPP;
            break;
        case CUS_DATAPRECISION_16:
            pInfo->ePixPrecision = E_MI_SYS_DATA_PRECISION_16BPP;
            break;
        case CUS_DATAPRECISION_14:
            pInfo->ePixPrecision = E_MI_SYS_DATA_PRECISION_14BPP;
            break;
        default:
            SNR_LOG(SNR_LOG_ERR, "[%s] Not Support data_prec %d\n", __FUNCTION__, pSensor->data_prec);
            break;
    }

    switch (pSensor->RGBIR_id)
    {
        case CUS_RGBIR_R0:
            pInfo->eBayerId = E_MI_SYS_PIXEL_RGBIR_R0;
            break;
        case CUS_RGBIR_G0:
            pInfo->eBayerId = E_MI_SYS_PIXEL_RGBIR_G0;
            break;
        case CUS_RGBIR_B0:
            pInfo->eBayerId = E_MI_SYS_PIXEL_RGBIR_B0;
            break;
        case CUS_RGBIR_G1:
            pInfo->eBayerId = E_MI_SYS_PIXEL_RGBIR_G1;
            break;
        case CUS_RGBIR_G2:
            pInfo->eBayerId = E_MI_SYS_PIXEL_RGBIR_G2;
            break;
        case CUS_RGBIR_I0:
            pInfo->eBayerId = E_MI_SYS_PIXEL_RGBIR_I0;
            break;
        case CUS_RGBIR_G3:
            pInfo->eBayerId = E_MI_SYS_PIXEL_RGBIR_G3;
            break;
        case CUS_RGBIR_I1:
            pInfo->eBayerId = E_MI_SYS_PIXEL_RGBIR_I1;
            break;
        case CUS_RGBIR_NONE:
            switch (pSensor->bayer_id)
            {
                case CUS_BAYER_RG:
                    pInfo->eBayerId = E_MI_SYS_PIXEL_BAYERID_RG;
                    break;
                case CUS_BAYER_GR:
                    pInfo->eBayerId = E_MI_SYS_PIXEL_BAYERID_GR;
                    break;
                case CUS_BAYER_BG:
                    pInfo->eBayerId = E_MI_SYS_PIXEL_BAYERID_BG;
                    break;
                case CUS_BAYER_GB:
                    pInfo->eBayerId = E_MI_SYS_PIXEL_BAYERID_GB;
                    break;
                default:
                    break;
            }

            if (pSensor->sif_bus == CUS_SENIF_BUS_MIPI)
            {
                if (!pSensor->interface_attr.attr_mipi.mipi_data_format)
                {
                    bSetPixel = 0;
                    switch (pSensor->interface_attr.attr_mipi.mipi_yuv_order)
                    {
                        case 1:
                            pInfo->ePixel = E_MI_SYS_PIXEL_FRAME_YUV422_YUYV;
                            break;
                        case 0:
                            pInfo->ePixel = E_MI_SYS_PIXEL_FRAME_YUV422_UYVY;
                            break;
                        default:
                            pInfo->ePixel = E_MI_SYS_PIXEL_FRAME_YUV422_YUYV;
                            SNR_LOG(SNR_LOG_ERR, "mipi yuv order support default\n");
                            break;
                    }
                }
                pInfo->eHdrSrc = pSensor->interface_attr.attr_mipi.mipi_hdr_virtual_channel_num;
            }
            else if (pSensor->sif_bus == CUS_SENIF_BUS_PARL)
            {
                if (!pSensor->interface_attr.attr_parallel.paral_data_format)
                {
                    bSetPixel = 0;
                    switch (pSensor->interface_attr.attr_parallel.paral_yuv_order)
                    {
                        case 1:
                            pInfo->ePixel = E_MI_SYS_PIXEL_FRAME_YUV422_YUYV;
                            break;
                        case 0:
                            pInfo->ePixel = E_MI_SYS_PIXEL_FRAME_YUV422_UYVY;
                            break;
                        default:
                            pInfo->ePixel = E_MI_SYS_PIXEL_FRAME_YUV422_YUYV;
                            SNR_LOG(SNR_LOG_ERR, "parallel yuv order support default\n");
                            break;
                    }
                }
            }
            else if (pSensor->sif_bus == CUS_SENIF_BUS_BT656 || pSensor->sif_bus == CUS_SENIF_BUS_BT1120)
            {
                bSetPixel = 0;
                pInfo->ePixel = E_MI_SYS_PIXEL_FRAME_YUV422_UYVY;
            }
            break;
        default:
            SNR_LOG(SNR_LOG_ERR, "[%s] Not Support RGBIR_id %d\n", __FUNCTION__, pSensor->RGBIR_id);
            break;
    }

    if (bSetPixel)
        pInfo->ePixel = RGB_BAYER_PIXEL(pInfo->ePixPrecision, pInfo->eBayerId);

    if (pSensor->pCus_sensor_GetAEUSecs)
        pSensor->pCus_sensor_GetAEUSecs(pSensor, &pInfo->u32ShutterUs);

    if (pSensor->pCus_sensor_GetAEGain)
        pSensor->pCus_sensor_GetAEGain(pSensor, &pInfo->u32SensorGainX1024);

    pInfo->u32CompGain = 1024;

    return 0;
}

static MI_S32 _DRV_SENSOR_IF_SetCsiPatGen(MI_U32 nSNRPadID, MI_U16 lane, u8 u8Enable)
{
    CsiPatGenCfg_t tCsiPatgenCfg;
    MI_SNR_PlaneInfo_t tPlaneInfo;

    if (DRV_SENSOR_IF_GetPlaneInfo(nSNRPadID, 0, &tPlaneInfo) != 0)
        return -1;

    tCsiPatgenCfg.u16DataPrec = tPlaneInfo.ePixPrecision == E_MI_SYS_DATA_PRECISION_10BPP ? 0 : 1;
    tCsiPatgenCfg.u16Height = tPlaneInfo.stCapRect.u16Height;
    tCsiPatgenCfg.u16Width = tPlaneInfo.stCapRect.u16Width;
    tCsiPatgenCfg.u16Hblank = 0x3f;
    tCsiPatgenCfg.u16Vblank = 0x1f;

    return DRV_CSI_SetPatternGen(nSNRPadID, lane, tCsiPatgenCfg, u8Enable);
}

MI_S32 DRV_SENSOR_IF_Release(MI_U32 nSNRPadID)
{
    MI_U32 i;
    MI_U32 nOffset;

    SNR_PAD_CHECK(nSNRPadID);

    if (g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0])
    {
        g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0]->i2c_bus = NULL;
        g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0] = NULL;
        g_astDrvSensorCtx[nSNRPadID].SensorInitCallback[0] = NULL;
    }

    for (i = 0; i < SENSOR_IF_PLANE_NUM; i++)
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

MI_S32 DRV_SENSOR_IF_SetOrien(MI_U32 nSNRPadID, MS_BOOL bMirror, MS_BOOL bFlip)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlaneMode;
    MI_U8 nPlane;
    CUS_CAMSENSOR_ORIT eOrit = CUS_ORIT_M0F0;

    SNR_PAD_CHECK(nSNRPadID);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;

    if (bMirror == TRUE)
        eOrit |= CUS_ORIT_M1F0;
    if (bFlip == TRUE)
        eOrit |= CUS_ORIT_M0F1;

    g_astDrvSensorCtx[nSNRPadID].eOrit = eOrit;

    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < SENSOR_IF_PLANE_NUM; nPlane++)
        {
            pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_SetOrien)
            {
                CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                if (pSensor->pCus_sensor_SetOrien(pSensor, eOrit) != 0)
                {
                    CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                    SNR_LOG(SNR_LOG_ERR, "[%s] sensor set orient error!\n", __FUNCTION__);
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
            if (pSensor->pCus_sensor_SetOrien(pSensor, eOrit) != 0)
            {
                CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                SNR_LOG(SNR_LOG_ERR, "[%s] sensor set orient error!\n", __FUNCTION__);
                return -1;
            }
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        }
    }

    return 0;
}

MI_S32 DRV_SENSOR_IF_GetOrien(MI_U32 nSNRPadID, MS_BOOL *bMirror, MS_BOOL *bFlip)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlaneMode;
    MI_U8 nPlane;
    CUS_CAMSENSOR_ORIT orit = CUS_ORIT_M0F0;

    SNR_PAD_CHECK(nSNRPadID);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < SENSOR_IF_PLANE_NUM; nPlane++)
        {
            pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_GetOrien)
            {
                if (pSensor->pCus_sensor_GetOrien(pSensor, &orit) != 0)
                {
                    SNR_LOG(SNR_LOG_ERR, "[%s] sensor get orient error!\n", __FUNCTION__);
                    return -1;
                }
                break;
            }
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_GetOrien)
        {
            if (pSensor->pCus_sensor_GetOrien(pSensor, &orit) != 0)
            {
                SNR_LOG(SNR_LOG_ERR, "[%s] sensor get orient error!\n", __FUNCTION__);
                return -1;
            }
        }
    }

    switch (orit)
    {
        case CUS_ORIT_M0F0:
            *bMirror = FALSE;
            *bFlip = FALSE;
            break;
        case CUS_ORIT_M1F0:
            *bMirror = TRUE;
            *bFlip = FALSE;
            break;
        case CUS_ORIT_M0F1:
            *bMirror = FALSE;
            *bFlip = TRUE;
            break;
        case CUS_ORIT_M1F1:
            *bMirror = TRUE;
            *bFlip = TRUE;
            break;
        default:
            break;
    }

    return 0;
}

MI_S32 DRV_SENSOR_IF_SetFPS(MI_U32 nSNRPadID, MI_U32 fps)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlaneMode;
    MI_U8 nPlane;

    SNR_PAD_CHECK(nSNRPadID);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < SENSOR_IF_PLANE_NUM; nPlane++)
        {
            pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_SetFPS)
            {
                CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                if (pSensor->pCus_sensor_SetFPS(pSensor, fps) != 0)
                {
                    CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                    SNR_LOG(SNR_LOG_ERR, "[%s] sensor set fps error!\n", __FUNCTION__);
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
                SNR_LOG(SNR_LOG_ERR, "[%s] sensor set fps error!\n", __FUNCTION__);
                return -1;
            }
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        }
    }

    DRV_SNR_PWM_MulSnrRTConfigPwm(nSNRPadID, fps);

    return 0;
}

MI_S32 DRV_SENSOR_IF_GetFPS(MI_U32 nSNRPadID, MI_U32 *fps)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlaneMode;
    MI_U8 nPlane;

    if (nSNRPadID >= SENSOR_IF_SNRPAD_NUM)
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < SENSOR_IF_PLANE_NUM; nPlane++)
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

MI_S32 DRV_SENSOR_IF_SwitchId(MI_U32 nSNRPadID, MI_U32 SensorId)
{
    return 0;
}

MI_S32 DRV_SENSOR_IF_GetCurSwitchId(MI_U32 nSNRPadID, MI_U32 *pu32SensorId)
{
    return 0;
}

MI_S32 DRV_SENSOR_IF_SetRes(MI_U32 nSNRPadID, MI_U32 res_idx)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlaneMode;
    MI_U8 nPlane;

    SNR_PAD_CHECK(nSNRPadID);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < SENSOR_IF_PLANE_NUM; nPlane++)
        {
            pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_SetVideoRes)
            {
                if (pSensor->pCus_sensor_SetVideoRes(pSensor, res_idx) != 0)
                {
                    SNR_LOG(SNR_LOG_ERR, "[%s] sensor set resolution error!\n", __FUNCTION__);
                    return -1;
                }
            }
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_SetVideoRes)
        {
            if (pSensor->pCus_sensor_SetVideoRes(pSensor, res_idx) != 0)
            {
                SNR_LOG(SNR_LOG_ERR, "[%s] sensor set resolution error!\n", __FUNCTION__);
                return -1;
            }
        }
    }

    return 0;
}

MI_S32 DRV_SENSOR_IF_QueryResCount(MI_U32 nSNRPadID, MI_U32 *count)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlaneMode;
    MI_U8 nPlane;
    MI_U32 nCount = 0;

    SNR_PAD_CHECK(nSNRPadID);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < SENSOR_IF_PLANE_NUM; nPlane++)
        {
            pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_GetVideoResNum)
            {
                if (pSensor->pCus_sensor_GetVideoResNum(pSensor, &nCount) != 0)
                {
                    SNR_LOG(SNR_LOG_ERR, "[%s] sensor query resolution counter error!\n", __FUNCTION__);
                    return -1;
                }
                break;
            }
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_GetVideoResNum)
        {
            if (pSensor->pCus_sensor_GetVideoResNum(pSensor, &nCount) != 0)
            {
                SNR_LOG(SNR_LOG_ERR, "[%s] sensor query resolution counter error!\n", __FUNCTION__);
                return -1;
            }
        }
    }

    *count = nCount;

    return 0;
}

MI_S32 DRV_SENSOR_IF_GetRes(MI_U32 nSNRPadID, MI_U32 res_idx, MI_SNR_Res_t *res)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlaneMode;
    MI_U8 nPlane;
    cus_camsensor_res *nRes = NULL;

    SNR_PAD_CHECK(nSNRPadID);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < SENSOR_IF_PLANE_NUM; nPlane++)
        {
            pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_GetVideoRes)
            {
                if (pSensor->pCus_sensor_GetVideoRes(pSensor, res_idx, &nRes) != 0)
                {
                    SNR_LOG(SNR_LOG_ERR, "[%s] sensor get resolution error!\n", __FUNCTION__);
                    return -1;
                }
                break;
            }
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_GetVideoRes)
        {
            if (pSensor->pCus_sensor_GetVideoRes(pSensor, res_idx, &nRes) != 0)
            {
                SNR_LOG(SNR_LOG_ERR, "[%s] sensor get resolution error!\n", __FUNCTION__);
                return -1;
            }
        }
    }

    if (nRes)
    {
        CamOsMemset(res, 0, sizeof(MI_SNR_Res_t));
        res->stCropRect.u16X = nRes->u16crop_start_x;
        res->stCropRect.u16Y = nRes->u16crop_start_y;
        res->stCropRect.u16Width = nRes->u16width;
        res->stCropRect.u16Height = nRes->u16height;
        res->stOutputSize.u16Width = nRes->u16OutputWidth;
        res->stOutputSize.u16Height = nRes->u16OutputHeight;
        res->u32MaxFps = nRes->u16max_fps;
        res->u32MinFps = nRes->u16min_fps;
        CamOsStrncpy((char *)res->strResDesc, nRes->strResDesc, sizeof(res->strResDesc) - 1);
        return 0;
    }
    else
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] nSNRPadID%d no resolution info!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }
}

MI_S32 DRV_SENSOR_IF_GetCurRes(MI_U32 nSNRPadID, MI_U8 *cur_idx, MI_SNR_Res_t *res)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlaneMode;
    MI_U8 nPlane;
    MI_U32 nIdx = 0;
    cus_camsensor_res *nRes = NULL;

    SNR_PAD_CHECK(nSNRPadID);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < SENSOR_IF_PLANE_NUM; nPlane++)
        {
            pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_GetCurVideoRes)
            {
                if (pSensor->pCus_sensor_GetCurVideoRes(pSensor, &nIdx, &nRes) != 0)
                {
                    SNR_LOG(SNR_LOG_ERR, "[%s] sensor get current resolution error!\n", __FUNCTION__);
                    return -1;
                }
                break;
            }
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_GetCurVideoRes)
        {
            if (pSensor->pCus_sensor_GetCurVideoRes(pSensor, &nIdx, &nRes) != 0)
            {
                SNR_LOG(SNR_LOG_ERR, "[%s] sensor get current resolution error!\n", __FUNCTION__);
                return -1;
            }
        }
    }

    if (nRes)
    {
        CamOsMemset(res, 0, sizeof(MI_SNR_Res_t));
        *cur_idx = nIdx;
        res->stCropRect.u16X = nRes->u16crop_start_x;
        res->stCropRect.u16Y = nRes->u16crop_start_y;
        res->stCropRect.u16Width = nRes->u16width;
        res->stCropRect.u16Height = nRes->u16height;
        res->stOutputSize.u16Width = nRes->u16OutputWidth;
        res->stOutputSize.u16Height = nRes->u16OutputHeight;
        res->u32MaxFps = nRes->u16max_fps;
        res->u32MinFps = nRes->u16min_fps;
        CamOsStrncpy((char *)res->strResDesc, nRes->strResDesc, sizeof(res->strResDesc) - 1);
        return 0;
    }
    else
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] nSNRPadID%d no resolution info!\n", __FUNCTION__, nSNRPadID);
        return -1;
    }
}

MI_S32 DRV_SENSOR_IF_CustFunction(MI_U32 nSNRPadID, MI_U32 nCmdID, void *pParam)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlaneMode;
    MI_U8 nPlane;

    SNR_PAD_CHECK(nSNRPadID);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < SENSOR_IF_PLANE_NUM; nPlane++)
        {
            pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_CustDefineFunction)
            {
                if (pSensor->pCus_sensor_CustDefineFunction(pSensor, nCmdID, pParam) != 0)
                {
                    SNR_LOG(SNR_LOG_ERR, "[%s] sensor handle set cust function error!\n", __FUNCTION__);
                    return -1;
                }
            }
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_CustDefineFunction)
        {
            if (pSensor->pCus_sensor_CustDefineFunction(pSensor, nCmdID, pParam) != 0)
            {
                SNR_LOG(SNR_LOG_ERR, "[%s] sensor handle set cust function error!\n", __FUNCTION__);
                return -1;
            }
        }
    }

    return 0;
}

MI_S32 DRV_SENSOR_IF_GetAnadecSrcAttr(MI_U32 nSNRPadID, MI_U32 nPlaneID, MI_SNR_Anadec_SrcAttr_t *psrcAttr)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlaneMode;
    CUS_SNR_Anadec_SrcAttr_t stBt656SrcType;

    CamOsMemset(&stBt656SrcType, 0, sizeof(CUS_SNR_Anadec_SrcAttr_t));

    SNR_PAD_CHECK(nSNRPadID);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
        pSensor = _DRV_SENSOR_IF_GetPlaneHandle(nSNRPadID, nPlaneID);
    else
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];

    if (pSensor && pSensor->pCus_sensor_GetSrcAttr)
    {
        if (pSensor->pCus_sensor_GetSrcAttr(pSensor, nPlaneID, &stBt656SrcType) != 0)
        {
            SNR_LOG(SNR_LOG_ERR, "[%s] sensor handle get src type error!\n", __FUNCTION__);
            return -1;
        }
    }

    psrcAttr->stRes.u16Width = stBt656SrcType.width;
    psrcAttr->stRes.u16Height = stBt656SrcType.height;
    psrcAttr->u32Fps = stBt656SrcType.u32Fps;

    switch (stBt656SrcType.eStatus)
    {
        case CUS_SNR_ANADEC_STATUS_NO_READY:
            psrcAttr->eStatus = E_MI_SNR_ANADEC_STATUS_NO_READY;
            break;
        case CUS_SNR_ANADEC_STATUS_DISCNT:
            psrcAttr->eStatus = E_MI_SNR_ANADEC_STATUS_DISCNT;
            break;
        case CUS_SNR_ANADEC_STATUS_CONNECT:
            psrcAttr->eStatus = E_MI_SNR_ANADEC_STATUS_CONNECT;
            break;
        default:
            SNR_LOG(SNR_LOG_ERR, "[%s]  Error BT656 Src status err %d\n", __FUNCTION__, stBt656SrcType.eStatus);
            psrcAttr->eStatus = E_MI_SNR_ANADEC_STATUS_NUM;
            break;
    }

    switch (stBt656SrcType.eTransferMode)
    {
        case CUS_SNR_ANADEC_TRANSFERMODE_CVBS:
            psrcAttr->eTransferMode = E_MI_SNR_ANADEC_TRANSFERMODE_CVBS;
            break;
        case CUS_SNR_ANADEC_TRANSFERMODE_CVI:
            psrcAttr->eTransferMode = E_MI_SNR_ANADEC_TRANSFERMODE_CVI;
            break;
        case CUS_SNR_ANADEC_TRANSFERMODE_TVI:
            psrcAttr->eTransferMode = E_MI_SNR_ANADEC_TRANSFERMODE_TVI;
            break;
        case CUS_SNR_ANADEC_TRANSFERMODE_AHD:
            psrcAttr->eTransferMode = E_MI_SNR_ANADEC_TRANSFERMODE_AHD;
            break;
        default:
            SNR_LOG(SNR_LOG_ERR, "[%s]  Error BT656 Src Transformat err %d\n", __FUNCTION__, stBt656SrcType.eTransferMode);
            psrcAttr->eTransferMode = E_MI_SNR_ANADEC_TRANSFERMODE_NUM;
            break;
    }

    switch (stBt656SrcType.eFormat)
    {
        case CUS_SNR_ANADEC_FORMAT_NTSC:
            psrcAttr->eFormat = E_MI_SNR_ANADEC_FORMAT_NTSC;
            break;
        case CUS_SNR_ANADEC_FORMAT_PAL:
            psrcAttr->eFormat = E_MI_SNR_ANADEC_FORMAT_PAL;
            break;
        default:
            SNR_LOG(SNR_LOG_ERR, "[%s]  Error BT656 Src format err %d\n", __FUNCTION__, stBt656SrcType.eFormat);
            psrcAttr->eFormat = E_MI_SNR_ANADEC_FORMAT_NUM;
            break;
    }

    return 0;
}

MI_S32 DRV_SENSOR_IF_SetAnadecSrcAttr(MI_U32 nSNRPadID, MI_U32 nPlaneID, MI_SNR_Anadec_SrcAttr_t *psrcAttr)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlaneMode;
    CUS_SNR_Anadec_SrcAttr_t stBt656SrcType;

    CamOsMemset(&stBt656SrcType, 0, sizeof(CUS_SNR_Anadec_SrcAttr_t));

    stBt656SrcType.width = psrcAttr->stRes.u16Width;
    stBt656SrcType.height = psrcAttr->stRes.u16Height;
    stBt656SrcType.u32Fps = psrcAttr->u32Fps;

    switch (psrcAttr->eTransferMode)
    {
        case E_MI_SNR_ANADEC_TRANSFERMODE_CVBS:
            stBt656SrcType.eTransferMode = CUS_SNR_ANADEC_TRANSFERMODE_CVBS;
            break;
        case E_MI_SNR_ANADEC_TRANSFERMODE_CVI:
            stBt656SrcType.eTransferMode = CUS_SNR_ANADEC_TRANSFERMODE_CVI;
            break;
        case E_MI_SNR_ANADEC_TRANSFERMODE_TVI:
            stBt656SrcType.eTransferMode = CUS_SNR_ANADEC_TRANSFERMODE_TVI;
            break;
        case E_MI_SNR_ANADEC_TRANSFERMODE_AHD:
            stBt656SrcType.eTransferMode = CUS_SNR_ANADEC_TRANSFERMODE_AHD;
            break;
        default:
            SNR_LOG(SNR_LOG_ERR, "[%s]  Error BT656 Src Transformat err %d\n", __FUNCTION__, psrcAttr->eTransferMode);
            stBt656SrcType.eTransferMode = CUS_SNR_ANADEC_TRANSFERMODE_NUM;
            break;
    }

    switch (psrcAttr->eFormat)
    {
        case E_MI_SNR_ANADEC_FORMAT_NTSC:
            stBt656SrcType.eFormat = CUS_SNR_ANADEC_FORMAT_NTSC;
            break;
        case E_MI_SNR_ANADEC_FORMAT_PAL:
            stBt656SrcType.eFormat = CUS_SNR_ANADEC_FORMAT_PAL;
            break;
        default:
            SNR_LOG(SNR_LOG_ERR, "[%s]  Error BT656 Src format err %d\n", __FUNCTION__, psrcAttr->eFormat);
            stBt656SrcType.eFormat = CUS_SNR_ANADEC_FORMAT_NUM;
            break;
    }

    SNR_PAD_CHECK(nSNRPadID);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        pSensor = _DRV_SENSOR_IF_GetPlaneHandle(nSNRPadID, nPlaneID);
        if (pSensor && pSensor->pCus_sensor_SetSrcAttr)
        {
            if (pSensor->pCus_sensor_SetSrcAttr(pSensor, nPlaneID, &stBt656SrcType) != 0)
            {
                SNR_LOG(SNR_LOG_ERR, "[%s] sensor handle get src type error!\n", __FUNCTION__);
                return -1;
            }
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_SetSrcAttr)
        {
            if (pSensor->pCus_sensor_SetSrcAttr(pSensor, nPlaneID, &stBt656SrcType) != 0)
            {
                SNR_LOG(SNR_LOG_ERR, "[%s] sensor handle get src type error!\n", __FUNCTION__);
                return -1;
            }
        }
    }

    return 0;
}

void DRV_SENSOR_IF_InitRxPadAttr(void)
{
    u32 nPadModeID;
    u32 nSnrCnt;
    u32 proval;
    u32 uBusType;
    char acBufName[32];
    char strBusType[6][8] = {"paral", "mipi", "bt601", "bt656", "bt1120", "lvds"};

    for (nPadModeID = 0; nPadModeID < E_SNR_PADMODE_MAX; nPadModeID++)
    {
        if (SensorOfPropertyReadU32(SnrPadModeAttr[nPadModeID].nPadConfigName, &proval) == 0)
        {
            SnrPadModeAttr[nPadModeID].nPadConfigMode = proval;
            SNR_LOG(SNR_LOG_DBG, "%s = %d\n", SnrPadModeAttr[nPadModeID].nPadConfigName, proval);
        }
        else
            CamOsPrintf("%s: no value!!\n", SnrPadModeAttr[nPadModeID].nPadConfigName);
    }

    for (nSnrCnt = 0; nSnrCnt < SENSOR_IF_SNRPAD_NUM; nSnrCnt++)
    {
        CamOsSprintf(acBufName, "snr_sr%d_mclk_37p125", nSnrCnt);
        if (SensorOfPropertyReadU32(acBufName, &proval) == 0)
        {
            SnrMclkSupport37125[nSnrCnt] = proval;
            SNR_LOG(SNR_LOG_DBG, "%s = %d\n", acBufName, proval);
        }
    }

    for (nSnrCnt = 0; nSnrCnt < SENSOR_IF_SNRPAD_NUM; nSnrCnt++)
    {
        CamOsSprintf(acBufName, "snr_sr%d_rst_gpio", nSnrCnt);
        if (SensorOfPropertyReadU32(acBufName, &proval) == 0)
        {
            HalSnrSetRstGpio(nSnrCnt, proval);
            CamOsPrintf("%s = %d\n", acBufName, proval);
        }
        else
            HalSnrSetRstGpio(nSnrCnt, -1);
    }

    for (nSnrCnt = 0; nSnrCnt < SENSOR_IF_SNRPAD_NUM; nSnrCnt++)
    {
        CamOsSprintf(acBufName, "snr_sr%d_rst_pol", nSnrCnt);
        if (SensorOfPropertyReadU32(acBufName, &proval) == 0)
        {
            HalSnrSetRstPolMode(nSnrCnt, (u8)proval);
            CamOsPrintf("%s = %d\n", acBufName, proval);
        }
        else
            HalSnrSetRstPolMode(nSnrCnt, 0);
    }

    for (nSnrCnt = 0; nSnrCnt < SENSOR_IF_SNRPAD_NUM; nSnrCnt++)
    {
        CamOsSprintf(acBufName, "snr_sr%d_pdn_gpio", nSnrCnt);
        if (SensorOfPropertyReadU32(acBufName, &proval) == 0)
        {
            HalSnrSetPdnGpio(nSnrCnt, proval);
            CamOsPrintf("%s = %d\n", acBufName, proval);
        }
        else
            HalSnrSetPdnGpio(nSnrCnt, -1);
    }

    for (nSnrCnt = 0; nSnrCnt < SENSOR_IF_SNRPAD_NUM; nSnrCnt++)
    {
        CamOsSprintf(acBufName, "snr%d_par_msb_shift", nSnrCnt);
        if (SensorOfPropertyReadU32(acBufName, &proval) == 0)
        {
            HalSnrSetParaPinMSBShift(nSnrCnt, (u8)proval);
            SNR_LOG(SNR_LOG_DBG, "%s = %d\n", acBufName, proval);
        }
    }

    for (uBusType = 0; uBusType < CUS_SENIF_BUS_MAX; uBusType++)
    {
        for (nSnrCnt = 0; nSnrCnt < SENSOR_IF_SNRPAD_NUM; nSnrCnt++)
        {
            CamOsSnprintf(acBufName, sizeof(acBufName), "snr%d_%s_i2c", nSnrCnt, strBusType[uBusType]);
            if (SensorOfPropertyReadU32(acBufName, &proval) == 0)
            {
                HalSensorSetI2CMaster(nSnrCnt, uBusType, proval, 4);
                SNR_LOG(SNR_LOG_DBG, "%s = %d\n", acBufName, proval);
            }
        }
    }
}

s32 DRV_SENSOR_IF_RegBankAddrMap(void)
{
    return HalSnrRegBankAddrMap();
}

void DRV_SENSOR_IF_RegBankAddrUnmap(void)
{
    HalSnrRegBankAddrUnmap();
}

MI_S32 DRV_SENSOR_IF_InitCommon(void)
{
    MI_U32 u32SnrPadId, ClkCnt;

    DRV_SENSORIF_WORK_ThreadWqInit(&g_stSensorIfWorkPool, 95, "SensorIfThreadWq");

    for (ClkCnt = 0; ClkCnt < 2; ClkCnt++)
        DRV_SENSOR_ClkInit(ClkCnt);

    for (u32SnrPadId = 0; u32SnrPadId < SENSOR_IF_SNRPAD_NUM; u32SnrPadId++)
    {
        CamOsMutexInit(&g_astDrvSensorCtx[u32SnrPadId].mutex);
        HalSnrSetVifPclkSource(u32SnrPadId, 0, 0, 1);
    }

    return 0;
}

MI_S32 DRV_SENSOR_IF_DeinitCommon(void)
{
    MI_U32 u32SnrPadId;

    DRV_SENSORIF_WORK_ThreadWqDeinit(&g_stSensorIfWorkPool);

    for (u32SnrPadId = 0; u32SnrPadId < SENSOR_IF_SNRPAD_NUM; u32SnrPadId++)
        CamOsMutexDestroy(&g_astDrvSensorCtx[u32SnrPadId].mutex);

    DRV_SENSOR_ClkDeInit();

    return 0;
}

MI_S32 DRV_SENSOR_IF_I2cRead(MI_U32 eSNRPADId, SensorI2cParam_t *pParam)
{
    MI_U16 u16Data = 0;
    i2c_handle_t tHnd;
    app_i2c_cfg tCfg;
    MI_S32 nRet;

    tCfg.mode = I2C_NORMAL_MODE;
    tCfg.speed = pParam->u32I2cSpeed;
    tCfg.address = pParam->u32SlaveAddr;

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

    SNR_PAD_CHECK(eSNRPADId);

    tHnd.pdata = g_astDrvSensorCtx[eSNRPADId].pSensorHandle[0] ? g_astDrvSensorCtx[eSNRPADId].pSensorHandle[0] : g_astDrvSensorCtx[eSNRPADId].pSensorHandle[1];
    if (!tHnd.pdata)
        return -1;

    DRV_SENSOR_I2C_Attach(eSNRPADId, &tHnd);
    tHnd.i2c_open(&tHnd, &tCfg);
    nRet = tHnd.i2c_rx(&tHnd, &tCfg, pParam->u32Reg, &u16Data);
    tHnd.i2c_close(&tHnd);
    pParam->u32Data = u16Data;

    return nRet;
}

MI_S32 DRV_SENSOR_IF_I2cWrite(MI_U32 eSNRPADId, const SensorI2cParam_t *pParam)
{
    i2c_handle_t tHnd;
    app_i2c_cfg tCfg;
    MI_S32 nRet;

    tCfg.mode = I2C_NORMAL_MODE;
    tCfg.speed = pParam->u32I2cSpeed;
    tCfg.address = pParam->u32SlaveAddr;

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

    SNR_PAD_CHECK(eSNRPADId);

    tHnd.pdata = g_astDrvSensorCtx[eSNRPADId].pSensorHandle[0] ? g_astDrvSensorCtx[eSNRPADId].pSensorHandle[0] : g_astDrvSensorCtx[eSNRPADId].pSensorHandle[1];
    if (!tHnd.pdata)
        return -1;

    DRV_SENSOR_I2C_Attach(eSNRPADId, &tHnd);
    tHnd.i2c_open(&tHnd, &tCfg);
    nRet = tHnd.i2c_tx(&tHnd, &tCfg, pParam->u32Reg, pParam->u32Data);
    tHnd.i2c_close(&tHnd);

    return nRet;
}

s32 DrvSensorSetEarlyInitSetting(u32 nSNRPadID, EarlyInitSensorInfo_t *tEarlyInfo)
{
    ss_cus_sensor *pSensor;
    u32 nPlaneMode;
    u32 nPlane;

    SNR_PAD_CHECK(nSNRPadID);

    if (!tEarlyInfo)
        return 0;

    if (!(tEarlyInfo->eEarlyinitType & (EARLYINIT_EXEC_TYPE_ENABLE_RTOS | EARLYINIT_EXEC_TYPE_ENABLE_IPL)))
        return 0;

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    SNR_LOG(SNR_LOG_DBG, "%s nSNRPadID :%d fps:%d gain:%d us:%d @:%llu\n", __FUNCTION__, nSNRPadID, tEarlyInfo->u32FpsX1000, tEarlyInfo->u32GainX1024, tEarlyInfo->u32ShutterUs, CamOsGetTimeInMs());

    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < SENSOR_IF_PLANE_NUM; nPlane++)
        {
            pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor)
            {
                CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                pSensor->sensor_ae_info_cfg.enType = tEarlyInfo->eEarlyinitType & EARLYINIT_EXEC_TYPE_SENSORFASTAE ? CUS_FASTAE_EXEC_TYPE_SENSOR
                                                         : tEarlyInfo->eEarlyinitType & EARLYINIT_EXEC_TYPE_SYSFASTAE ? CUS_FASTAE_EXEC_TYPE_SYSTEM : CUS_FASTAE_EXEC_TYPE_OFF;
                if (pSensor->pCus_sensor_SetVideoRes)
                    pSensor->pCus_sensor_SetVideoRes(pSensor, tEarlyInfo->u8ResId);
                if (pSensor->pCus_sensor_SetFPS)
                    pSensor->pCus_sensor_SetFPS(pSensor, tEarlyInfo->u32FpsX1000);
                if (nPlane == 1)
                {
                    if (pSensor->pCus_sensor_SetAEGain)
                        pSensor->pCus_sensor_SetAEGain(pSensor, tEarlyInfo->u32GainShortX1024);
                    if (pSensor->pCus_sensor_SetAEUSecs)
                        pSensor->pCus_sensor_SetAEUSecs(pSensor, tEarlyInfo->u32ShutterShortUs);
                }
                else
                {
                    if (pSensor->pCus_sensor_SetAEGain)
                        pSensor->pCus_sensor_SetAEGain(pSensor, tEarlyInfo->u32GainX1024);
                    if (pSensor->pCus_sensor_SetAEUSecs)
                        pSensor->pCus_sensor_SetAEUSecs(pSensor, tEarlyInfo->u32ShutterUs);
                }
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
            pSensor->sensor_ae_info_cfg.enType = tEarlyInfo->eEarlyinitType & EARLYINIT_EXEC_TYPE_SENSORFASTAE ? CUS_FASTAE_EXEC_TYPE_SENSOR
                                                     : tEarlyInfo->eEarlyinitType & EARLYINIT_EXEC_TYPE_SYSFASTAE ? CUS_FASTAE_EXEC_TYPE_SYSTEM : CUS_FASTAE_EXEC_TYPE_OFF;
            if (pSensor->pCus_sensor_SetVideoRes)
                pSensor->pCus_sensor_SetVideoRes(pSensor, tEarlyInfo->u8ResId);
            if (pSensor->pCus_sensor_SetFPS)
                pSensor->pCus_sensor_SetFPS(pSensor, tEarlyInfo->u32FpsX1000);
            if (pSensor->pCus_sensor_SetAEGain)
                pSensor->pCus_sensor_SetAEGain(pSensor, tEarlyInfo->u32GainX1024);
            if (pSensor->pCus_sensor_SetAEUSecs)
                pSensor->pCus_sensor_SetAEUSecs(pSensor, tEarlyInfo->u32ShutterUs);
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        }
    }

    return 0;
}

MI_S32 DRV_SENSOR_IF_GetSnrInfo(MI_U32 eSNRPADId, MI_SNR_INTERNAL_Info_t *pstSnrInfo)
{
    SensorInfo_t tInfo;
    MI_SNR_Res_t res;
    cus_camsensor_res *nRes = NULL;
    MI_U8 nPlaneMode;
    MI_U8 nPlane;
    ss_cus_sensor *pSensor;
    MI_U32 u32fps = 0;
    MI_U32 u32CurIdx = 0;

    CamOsMemset(&tInfo, 0, sizeof(tInfo));
    CamOsMemset(&res, 0, sizeof(res));

    if (eSNRPADId >= SENSOR_IF_SNRPAD_NUM)
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] nSNRPadID%d over range!\n", __FUNCTION__, eSNRPADId);
        return -1;
    }

    nPlaneMode = g_astDrvSensorCtx[eSNRPADId].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < SENSOR_IF_PLANE_NUM; nPlane++)
        {
            pSensor = g_astDrvSensorCtx[eSNRPADId].pSensorHandle[nPlane + 1];
            if (pSensor && pSensor->pCus_sensor_GetCurVideoRes)
            {
                if (pSensor->pCus_sensor_GetCurVideoRes(pSensor, &u32CurIdx, &nRes) != 0)
                {
                    SNR_LOG(SNR_LOG_ERR, "[%s] sensor get current resolution error!\n", __FUNCTION__);
                    return -1;
                }
                break;
            }
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[eSNRPADId].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_GetCurVideoRes)
        {
            if (pSensor->pCus_sensor_GetCurVideoRes(pSensor, &u32CurIdx, &nRes) != 0)
            {
                SNR_LOG(SNR_LOG_ERR, "[%s] sensor get current resolution error!\n", __FUNCTION__);
                return -1;
            }
        }
    }

    if (!nRes || DRV_SENSOR_IF_GetFPS(eSNRPADId, &u32fps) != 0)
        return -1;

    pstSnrInfo->stActiveRect.u16X = nRes->u16crop_start_x;
    pstSnrInfo->stActiveRect.u16Y = nRes->u16crop_start_y;
    pstSnrInfo->stActiveRect.u16Width = nRes->u16width;
    pstSnrInfo->stActiveRect.u16Height = nRes->u16height;
    pstSnrInfo->u32FrameLengthLine = nRes->u16MinFrameLengthLine;
    pstSnrInfo->u32RowTime = nRes->u16RowTime;
    pstSnrInfo->u32FrameActiveLine = nRes->u16height;
    pstSnrInfo->u32FrameRate = u32fps < 1000 ? u32fps * 1000 : u32fps;

    return 0;
}

void DRV_SENSOR_IF_Dev2SnrPadCtxInit(void)
{
    u32 i, j;

    for (i = 0; i < SENSOR_IF_SNRPAD_NUM; i++)
    {
        g_astDrvSnrVifDev2SnrPadMap[i].snr_pad = i == 0 ? 0 : SENSOR_IF_SNRPAD_NUM - i;
        g_astDrvSnrVifDev2SnrPadMap[i].default_snr_pad = i == 0 ? 0 : SENSOR_IF_SNRPAD_NUM - i;
        for (j = 0; j < SENSOR_IF_DEV_PER_GROUP; j++)
            g_astDrvSnrVifDev2SnrPadMap[i].plane_id[j] = 0xff;
    }
}

int DRV_SENSOR_IF_SetDev2SnrPadMap(u8 nVifGroup, u8 nVifDev, u8 nSnrPad, u8 nPlaneId)
{
    u32 nVifSubDev;

    SNR_LOG(SNR_LOG_DBG, "[%s]VIFGroup%d VIFDev%d to SnrPad[%d], plane%d\n", __FUNCTION__, nVifGroup, nVifDev, nSnrPad, nPlaneId);

    if (nVifGroup >= SENSOR_IF_SNRPAD_NUM)
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] pad %d has no VIF group\n", __FUNCTION__, nSnrPad);
        return -1;
    }

    nVifSubDev = nVifDev % SENSOR_IF_DEV_PER_GROUP;
    g_astDrvSnrVifDev2SnrPadMap[nVifGroup].snr_pad = nSnrPad;
    g_astDrvSnrVifDev2SnrPadMap[nVifGroup].plane_id[nVifSubDev] = nPlaneId;

    return 0;
}

int DRV_SENSOR_IF_Dev2SnrPadId(u8 nVifGroup, u8 nVifDev, u8 *nSnrPad, u8 *nPlaneId)
{
    if (nVifGroup >= SENSOR_IF_SNRPAD_NUM || g_astDrvSnrVifDev2SnrPadMap[nVifGroup].snr_pad >= SENSOR_IF_SNRPAD_NUM)
    {
        *nSnrPad = 0xff;
        *nPlaneId = 0xff;
        return -2;
    }
    else
    {
        *nSnrPad = g_astDrvSnrVifDev2SnrPadMap[nVifGroup].snr_pad;
        *nPlaneId = g_astDrvSnrVifDev2SnrPadMap[nVifGroup].plane_id[nVifDev % SENSOR_IF_DEV_PER_GROUP];
        return 0;
    }
}

MI_S32 DRV_SENSOR_IF_GetPlaneInfoByChn(MI_U32 nChn, SensorPlaneInfo_t *pInfo)
{
    ss_cus_sensor *pSensor;
    cus_camsensor_res *pSnrRes;
    MI_S32 ret = 0;
    MI_U8 nPlaneID;
    MI_U8 nSNRPadID;
    MI_U8 nDevID = nChn;
    MI_U8 nPlaneMode;
    CUS_SENSOR_AE_INFO_t nSensorAeInfo;

    if (DRV_SENSOR_IF_Dev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlaneID) != 0)
    {
        SNR_LOG(SNR_LOG_ERR, "invild devId%d", nDevID);
        return -1;
    }

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    pSensor = nPlaneMode ? _DRV_SENSOR_IF_GetPlaneHandle(nSNRPadID, nPlaneID) : g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
    if (!pSensor)
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] No Sensor handle at plane %d\n", __FUNCTION__, nPlaneID);
        return -2;
    }

    pInfo->nSNRPadID = nSNRPadID;
    pSnrRes = &pSensor->video_res_supported.res[pSensor->video_res_supported.ulcur_res];
    pInfo->nWidth = pSnrRes->u16width;
    pInfo->nHeight = pSnrRes->u16height;
    pInfo->nMaxFps = pSnrRes->u16max_fps;
    pInfo->nMinFps = pSnrRes->u16min_fps;
    pInfo->nCropStartX = pSnrRes->u16crop_start_x;
    pInfo->nCropStartY = pSnrRes->u16crop_start_y;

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
            SNR_LOG(SNR_LOG_ERR, "[%s] Not Support eBayerID %d\n", __FUNCTION__, pSensor->bayer_id);
            break;
    }

    switch (pSensor->RGBIR_id)
    {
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
        case CUS_RGBIR_NONE:
            pInfo->eRGBIRID = E_SENSOR_RGBIR_NONE;
            break;
        default:
            SNR_LOG(SNR_LOG_ERR, "[%s] Not Support RGBIR_id %d\n", __FUNCTION__, pSensor->RGBIR_id);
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
        case CUS_DATAPRECISION_12:
            pInfo->eDataPrec = E_SENSOR_FMT_RGB_BAYER12;
            break;
        case CUS_DATAPRECISION_16:
            pInfo->eDataPrec = E_SENSOR_FMT_RGB_BAYER16;
            break;
        case CUS_DATAPRECISION_14:
            pInfo->eDataPrec = E_SENSOR_FMT_RGB_BAYER14;
            break;
        default:
            SNR_LOG(SNR_LOG_ERR, "[%s] Not Support data_prec %d\n", __FUNCTION__, pSensor->data_prec);
            break;
    }

    if (pSensor->sif_bus == CUS_SENIF_BUS_MIPI)
    {
        switch (pSensor->interface_attr.attr_mipi.mipi_yuv_order)
        {
            case 1:
                pInfo->eYuvOder = E_SENSOR_YUV_ORDER_YUYV;
                break;
            case 0:
                pInfo->eYuvOder = E_SENSOR_YUV_ORDER_UYVY;
                break;
            default:
                pInfo->eYuvOder = E_SENSOR_YUV_ORDER_YUYV;
                SNR_LOG(SNR_LOG_ERR, "mipi yuv order support default\n");
                break;
        }
        pInfo->u8RgbOrYuv = pSensor->interface_attr.attr_mipi.mipi_data_format;
        pInfo->nVCNum = pSensor->interface_attr.attr_mipi.mipi_hdr_virtual_channel_num;
        pInfo->u32CurLaneNum = pSensor->interface_attr.attr_mipi.mipi_lane_num;
    }
    else if (pSensor->sif_bus == CUS_SENIF_BUS_PARL)
    {
        pInfo->nVCNum = 0;
        if (pInfo->eBayerID <= E_SENSOR_BAYER_GB)
            pInfo->u8RgbOrYuv = 1;
        else
            pInfo->u8RgbOrYuv = 0;
        pInfo->eYuvOder = E_SENSOR_YUV_ORDER_UYVY;
    }
    else
    {
        pInfo->nVCNum = 0;
        pInfo->u8RgbOrYuv = 0;
        pInfo->eYuvOder = E_SENSOR_YUV_ORDER_UYVY;
    }

    if (pSensor->pCus_sensor_GetAEInfo)
    {
        if (pSensor->pCus_sensor_GetAEInfo(pSensor, &nSensorAeInfo) != 0)
        {
            SNR_LOG(SNR_LOG_ERR, "[%s] sensor get orient error!\n", __FUNCTION__);
            return -1;
        }
        pInfo->nAEGainDelay = nSensorAeInfo.u8AEGainDelay;
        pInfo->nAEShutterDelay = nSensorAeInfo.u8AEShutterDelay;
        pInfo->nAEGainCtrlNum = nSensorAeInfo.u8AEGainCtrlNum;
        pInfo->nAEShutterCtrlNum = nSensorAeInfo.u8AEShutterCtrlNum;
        pInfo->u32AEGain_min = nSensorAeInfo.u32AEGain_min;
        pInfo->u32AEGain_max = nSensorAeInfo.u32AEGain_max;
        pInfo->u32AEShutter_min = nSensorAeInfo.u32AEShutter_min;
        pInfo->u32AEShutter_max = nSensorAeInfo.u32AEShutter_max;
        pInfo->u32AEShutter_step = nSensorAeInfo.u32AEShutter_step;
    }

    if (pSensor->pCus_sensor_GetAEUSecs)
        pSensor->pCus_sensor_GetAEUSecs(pSensor, &pInfo->u32ShutterUs);
    else
    {
        pInfo->u32ShutterUs = 0;
        SNR_LOG(SNR_LOG_ERR, "[%s] NOT support sensor handle of get shutter!!\n", __FUNCTION__);
        ret = -2;
    }

    if (pSensor->pCus_sensor_GetAEGain)
        pSensor->pCus_sensor_GetAEGain(pSensor, &pInfo->u32SensorGainX1024);
    else
    {
        pInfo->u32SensorGainX1024 = 1024;
        SNR_LOG(SNR_LOG_ERR, "[%s] NOT support sensor handle of get gain!!\n", __FUNCTION__);
        ret = -2;
    }

    pInfo->u32CompGain = 1024;

    return ret;
}

MI_U32 DRV_SENSOR_IF_TryShutter(MI_U32 nChn, MI_U32 us)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlane;
    MI_U8 nSNRPadID;
    MI_U8 nPlaneMode;
    MI_U32 nActualShutter = us;
    MI_U8 nDevID = nChn;

    if (DRV_SENSOR_IF_Dev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane) != 0)
        return us;

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        pSensor = _DRV_SENSOR_IF_GetPlaneHandle(nSNRPadID, nPlane);
        if (pSensor && pSensor->pCus_sensor_TryAEShutter)
        {
            CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            nActualShutter = pSensor->pCus_sensor_TryAEShutter(pSensor, us);
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_TryAEShutter)
        {
            CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            nActualShutter = pSensor->pCus_sensor_TryAEShutter(pSensor, us);
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        }
    }

    return nActualShutter;
}

MI_S32 DRV_SENSOR_IF_SetUs(MI_U32 nChn, MI_U32 us)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlane;
    MI_U8 nSNRPadID;
    MI_U8 nPlaneMode;
    MI_U8 nDevID = nChn;

    DRV_SENSOR_IF_Dev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    SNR_PAD_CHECK(nSNRPadID);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        pSensor = _DRV_SENSOR_IF_GetPlaneHandle(nSNRPadID, nPlane);
        if (pSensor && pSensor->pCus_sensor_SetAEUSecs)
        {
            CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            if (pSensor->pCus_sensor_SetAEUSecs(pSensor, us) != 0)
            {
                CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                SNR_LOG(SNR_LOG_ERR, "[%s] sensor set shutter error!\n", __FUNCTION__);
                return -1;
            }
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_SetAEUSecs)
        {
            CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            if (pSensor->pCus_sensor_SetAEUSecs(pSensor, us) != 0)
            {
                CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                SNR_LOG(SNR_LOG_ERR, "[%s] sensor set shutter error!\n", __FUNCTION__);
                return -1;
            }
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        }
    }

    return 0;
}

MI_S32 DRV_SENSOR_IF_GetUs(MI_U32 nChn, MI_U32 *us)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlane;
    MI_U8 nSNRPadID;
    MI_U8 nPlaneMode;
    MI_U32 nUs = 0;
    MI_U8 nDevID = nChn;

    DRV_SENSOR_IF_Dev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    SNR_PAD_CHECK(nSNRPadID);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
        pSensor = _DRV_SENSOR_IF_GetPlaneHandle(nSNRPadID, nPlane);
    else
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];

    if (pSensor && pSensor->pCus_sensor_GetAEUSecs)
    {
        CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        if (pSensor->pCus_sensor_GetAEUSecs(pSensor, &nUs) != 0)
        {
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            SNR_LOG(SNR_LOG_ERR, "[%s] sensor get shutter error!\n", __FUNCTION__);
            return -1;
        }
        CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
    }

    *us = nUs;

    return 0;
}

MI_S32 DRV_SENSOR_IF_SetGain(MI_U32 nChn, MI_U32 gain)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlane;
    MI_U8 nSNRPadID;
    MI_U8 nPlaneMode;
    MI_U8 nDevID = nChn;

    DRV_SENSOR_IF_Dev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    SNR_PAD_CHECK(nSNRPadID);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        pSensor = _DRV_SENSOR_IF_GetPlaneHandle(nSNRPadID, nPlane);
        if (pSensor && pSensor->pCus_sensor_SetAEGain)
        {
            CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            if (pSensor->pCus_sensor_SetAEGain(pSensor, gain) != 0)
            {
                CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                SNR_LOG(SNR_LOG_ERR, "[%s] sensor set gain error!\n", __FUNCTION__);
                return -1;
            }
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_SetAEGain)
        {
            CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            if (pSensor->pCus_sensor_SetAEGain(pSensor, gain) != 0)
            {
                CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                SNR_LOG(SNR_LOG_ERR, "[%s] sensor set gain error!\n", __FUNCTION__);
                return -1;
            }
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        }
    }

    return 0;
}

MI_U32 DRV_SENSOR_IF_TryGain(MI_U32 nChn, MI_U32 gain)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlane;
    MI_U8 nSNRPadID;
    MI_U8 nPlaneMode;
    MI_U32 nActualGain = gain;
    MI_U8 nDevID = nChn;

    if (DRV_SENSOR_IF_Dev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane) != 0)
        return gain;

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        pSensor = _DRV_SENSOR_IF_GetPlaneHandle(nSNRPadID, nPlane);
        if (pSensor && pSensor->pCus_sensor_TryAEGain)
        {
            CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            nActualGain = pSensor->pCus_sensor_TryAEGain(pSensor, gain);
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_TryAEGain)
        {
            CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            nActualGain = pSensor->pCus_sensor_TryAEGain(pSensor, gain);
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        }
    }

    return nActualGain;
}

MI_S32 DRV_SENSOR_IF_GetGain(MI_U32 nChn, MI_U32 *gain)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlane;
    MI_U8 nSNRPadID;
    MI_U8 nPlaneMode;
    MI_U32 nGain = 1024;
    MI_U8 nDevID = nChn;

    DRV_SENSOR_IF_Dev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    SNR_PAD_CHECK(nSNRPadID);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
        pSensor = _DRV_SENSOR_IF_GetPlaneHandle(nSNRPadID, nPlane);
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
        SNR_LOG(SNR_LOG_ERR, "[%s] sensor get gain error!\n", __FUNCTION__);
        return -1;
    }
    CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);

    *gain = nGain;

    return 0;
}

MI_S32 DRV_SENSOR_IF_AeNotify(MI_U32 nChn, SensorNotifyType_e eStage)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlane;
    MI_U8 nSNRPadID;
    MI_U8 nPlaneMode;
    MI_U8 nDevID = nChn;

    DRV_SENSOR_IF_Dev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    SNR_PAD_CHECK(nSNRPadID);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        pSensor = _DRV_SENSOR_IF_GetPlaneHandle(nSNRPadID, nPlane);
        if (pSensor && pSensor->pCus_sensor_AEStatusNotify)
        {
            CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            if (g_astDrvSensorCtx[nSNRPadID].uDenyNotify)
            {
                CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                SNR_LOG(SNR_LOG_DBG, "[%s] Dev %d deny ae status notify!\n", __FUNCTION__, nDevID);
                return -1;
            }
            if (pSensor->pCus_sensor_AEStatusNotify(pSensor, nSNRPadID, (CUS_CAMSENSOR_AE_STATUS_NOTIFY)eStage) < 0)
            {
                CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                SNR_LOG(SNR_LOG_ERR, "[%s] sensor set ae status notify error!\n", __FUNCTION__);
                return -1;
            }
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_AEStatusNotify)
        {
            CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            if (g_astDrvSensorCtx[nSNRPadID].uDenyNotify)
            {
                CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                SNR_LOG(SNR_LOG_DBG, "[%s] Dev %d deny ae status notify!\n", __FUNCTION__, nDevID);
                return -1;
            }
            if (pSensor->pCus_sensor_AEStatusNotify(pSensor, nSNRPadID, (CUS_CAMSENSOR_AE_STATUS_NOTIFY)eStage) < 0)
            {
                CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                SNR_LOG(SNR_LOG_ERR, "[%s] sensor set ae status notify error!\n", __FUNCTION__);
                return -1;
            }
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        }
    }

    return 0;
}

static void _DRV_SENSOR_IF_FrameEndProc(void *pData)
{
    u32 ChnID = *(u32 *)pData;

    DRV_SENSOR_IF_AeNotify(ChnID, E_SENSOR_FRAME_INACTIVE);
}

u32 DRV_SENSOR_IF_GetGroupIdBySnrPadId(u32 nSNRPadID)
{
    u32 nGroupID = 0xff;

    HalSnrGetGroupIdBySnrPadId(nSNRPadID, &nGroupID);

    return nGroupID;
}

MI_S32 DRV_SENSOR_IF_SetPlaneMode(MI_U32 nSNRPadID, MI_U8 nEnable)
{
    MI_SNR_PADInfo_t tInfo;
    MI_U32 nDevID, nGroupID;
    MI_U8 nOldMode;

    SNR_PAD_CHECK(nSNRPadID);

    nGroupID = DRV_SENSOR_IF_GetGroupIdBySnrPadId(nSNRPadID);
    if (nGroupID >= SENSOR_IF_SNRPAD_NUM)
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] pad %d has no VIF group\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    nOldMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    g_astDrvSensorCtx[nSNRPadID].nPlaneMode = nEnable;

    if (DRV_SENSOR_IF_GetInfo(nSNRPadID, &tInfo) != 0)
    {
        g_astDrvSensorCtx[nSNRPadID].nPlaneMode = nOldMode;
        return -1;
    }

    nDevID = nGroupID * SENSOR_IF_DEV_PER_GROUP;

    switch (tInfo.eIntfMode)
    {
        case E_MI_SNR_MODE_DIGITAL_CAMERA:
            DRV_SENSOR_IF_SetDev2SnrPadMap(nGroupID, nDevID, nSNRPadID, 0xff);
            break;
        case E_MI_SNR_MODE_MIPI:
        case E_MI_SNR_MODE_LVDS:
            if (nEnable)
            {
                DRV_SENSOR_IF_SetDev2SnrPadMap(nGroupID, nDevID, nSNRPadID, 1);
                DRV_SENSOR_IF_SetDev2SnrPadMap(nGroupID, nDevID + 1, nSNRPadID, 0);
                DRV_SENSOR_IF_SetDev2SnrPadMap(nGroupID, nDevID + 2, nSNRPadID, 2);
            }
            else
                DRV_SENSOR_IF_SetDev2SnrPadMap(nGroupID, nDevID, nSNRPadID, 0xff);
            break;
        case E_MI_SNR_MODE_BT656:
        case E_MI_SNR_MODE_BT1120_STANDARD:
        case E_MI_SNR_MODE_BT1120_INTERLEAVED:
            DRV_SENSOR_IF_SetDev2SnrPadMap(nGroupID, nDevID, nSNRPadID, 0xff);
            DRV_SENSOR_IF_SetDev2SnrPadMap(nGroupID, nDevID + 1, nSNRPadID, 0xff);
            DRV_SENSOR_IF_SetDev2SnrPadMap(nGroupID, nDevID + 2, nSNRPadID, 0xff);
            DRV_SENSOR_IF_SetDev2SnrPadMap(nGroupID, nDevID + 3, nSNRPadID, 0xff);
            break;
        default:
            SNR_LOG(SNR_LOG_ERR, "[%s] Get IfBusType Error\n", __FUNCTION__);
            break;
    }

    return 0;
}

MI_S32 DRV_SENSOR_IF_EarlyInitSync(MI_U32 nSNRPadID)
{
    if (SENSORIF_EARLYINIT_IsEarlyInitEnabled(nSNRPadID))
    {
        EarlyInitSensorInfo_t tEarlyInfo;

        SENSORIF_EARLYINIT_GetEarlyInitInfo(nSNRPadID, &tEarlyInfo);
        if (tEarlyInfo.u8HdrMode)
            DRV_SENSOR_IF_SetPlaneMode(nSNRPadID, 1);
        DrvSensorSetEarlyInitSetting(nSNRPadID, &tEarlyInfo);
    }

    return 0;
}

s32 DRV_SENSOR_IF_SetGroupIdBySnrPadId(u32 nSNRPadID, u32 nGroupID)
{
    return HalSnrSetGroupIdBySnrPadId(nSNRPadID, nGroupID);
}

int DRV_SENSOR_IF_SnrPad2GroupId(u8 u8SNRPadID, u8 *u8GroupID, u8 *u8PlaneID)
{
    *u8GroupID = DRV_SENSOR_IF_GetGroupIdBySnrPadId(u8SNRPadID);

    return *u8GroupID < SENSOR_IF_SNRPAD_NUM ? 0 : -1;
}

MI_S32 _DRV_SENSOR_IF_SetSkipFrame(MI_U32 idx, MI_U32 fps, MI_U32 cnt)
{
    u8 VifGroupId, PlaneId;

    if (g_vif_to_sensor_callback.skip_frame)
    {
        if (DRV_SENSOR_IF_SnrPad2GroupId(idx, &VifGroupId, &PlaneId) != 0)
        {
            SNR_LOG(SNR_LOG_ERR, "[%s] Sensor Pad %d is NULL!\n", __FUNCTION__, idx);
            return -1;
        }
        return g_vif_to_sensor_callback.skip_frame(VifGroupId, cnt);
    }
    else
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] skip frame callback is NULL!\n", __FUNCTION__);
        return -1;
    }
}

MI_S32 DRV_SENSOR_IF_ShowInfo(void *m)
{
    MI_U8 u8GroupID = 0;
    MI_U8 u8PlaneID = 0;
    MI_U8 nPlaneMode = 0;
    MI_U8 nMaxPlaneNum;
    const char *_StrEarlyinitBus[6] = {"PARALLEL0", "MIPI0", "BT601", "BT656", "BT1120", "UNK"};
    const char *_StrEPixFmt[6] = {"8", "10", "12", "14", "16", "UNK"};
    const char *_StrEPixBId[5] = {"RG", "GR", "BG", "GB", "UNK"};
    MI_U32 nVal, nSNRPadID, n;
    EarlyInitSensorInfo_t tEarlyInfo;

    for (nSNRPadID = 0; nSNRPadID < SENSOR_IF_SNRPAD_NUM; nSNRPadID++)
    {
        CamProcSeqPrintf(m, "== SENSOR PAD %d ==\n", nSNRPadID);
        DRV_SENSOR_IF_SnrPad2GroupId(nSNRPadID, &u8GroupID, &u8PlaneID);

        if (SENSORIF_EARLYINIT_IsEarlyInitEnabled(nSNRPadID))
        {
            SENSORIF_EARLYINIT_GetEarlyInitInfo(nSNRPadID, &tEarlyInfo);
            if (tEarlyInfo.eIfBusType > EARLYINIT_BUS_TYPE_BT1120)
                tEarlyInfo.eIfBusType = 5;
            if (tEarlyInfo.eBayerID > E_EARLYINIT_SNR_BAYER_GB)
                tEarlyInfo.eBayerID = 4;
            if (tEarlyInfo.ePixelDepth > EARLYINIT_DATAPRECISION_16)
                tEarlyInfo.ePixelDepth = 5;

            CamProcSeqPrintf(m, "--- Earlyinit Info (%x:%d) ---\n", tEarlyInfo.eEarlyinitType, tEarlyInfo.u8StreamOnoff);
            CamProcSeqPrintf(m, "EarlyInit:\tEnable=%d, BUS:%s ResID=%d HDR:%d W=%d, H=%d, X=%d, Y=%d Fps=%d\n",
                             SENSORIF_EARLYINIT_IsEarlyInitEnabled(nSNRPadID), _StrEarlyinitBus[tEarlyInfo.eIfBusType], tEarlyInfo.u8ResId, tEarlyInfo.u8HdrMode,
                             tEarlyInfo.u32Width, tEarlyInfo.u32Height, tEarlyInfo.u32CropX, tEarlyInfo.u32CropY, tEarlyInfo.u32FpsX1000);
            CamProcSeqPrintf(m, "\tShutter      :\t%d us", tEarlyInfo.u32ShutterUs);
            if (tEarlyInfo.u8HdrMode)
            {
                CamProcSeqPrintf(m, "\tSef:%d us", tEarlyInfo.u32ShutterShortUs);
                if (tEarlyInfo.u32ShutterMedUs)
                    CamProcSeqPrintf(m, "\tMef:%d us", tEarlyInfo.u32ShutterMedUs);
            }
            CamProcSeqPrintf(m, "\n");
            CamProcSeqPrintf(m, "\tGain         :\t%d", tEarlyInfo.u32GainX1024);
            if (tEarlyInfo.u8HdrMode)
            {
                CamProcSeqPrintf(m, "\tSef:%d ", tEarlyInfo.u32GainShortX1024);
                if (tEarlyInfo.u32GainMedX1024)
                    CamProcSeqPrintf(m, "\tMef:%d ", tEarlyInfo.u32GainMedX1024);
            }
            CamProcSeqPrintf(m, "\n");
            CamProcSeqPrintf(m, "\tMirror       :\t%d\n\tFlip         :\t%d\n", tEarlyInfo.u8Mirror, tEarlyInfo.u8Flip);
            CamProcSeqPrintf(m, "\tBayer        :\t%s PixelDepth:%s Lane:%d\n", _StrEPixBId[tEarlyInfo.eBayerID], _StrEPixFmt[tEarlyInfo.ePixelDepth], tEarlyInfo.u8NumLanes);
            CamProcSeqPrintf(m, "---------------------------\n");
        }
        else
            CamProcSeqPrintf(m, "EarlyInit:\tEnable=0\n");

        nVal = 0;
        DRV_SENSOR_IF_GetFPS(nSNRPadID, &nVal);
        CamProcSeqPrintf(m, "Fps x1000:\t%d\n", nVal);
        DRV_SENSOR_IF_GetPlaneMode(nSNRPadID, &nPlaneMode);
        nMaxPlaneNum = nPlaneMode ? 2 : 1;

        for (n = 0; n < nMaxPlaneNum; n++)
        {
            MI_SNR_PlaneInfo_t tInfo;

            if (DRV_SENSOR_IF_GetPlaneInfo(nSNRPadID, n, &tInfo) == 0)
            {
                if (tInfo.ePixPrecision > E_MI_SYS_DATA_PRECISION_MAX)
                    tInfo.ePixPrecision = E_MI_SYS_DATA_PRECISION_MAX;

                CamProcSeqPrintf(m, "\t== Plane %d ==\n", u8PlaneID + n);
                CamProcSeqPrintf(m, "\tName         :\t%s\n", tInfo.s8SensorName);
                CamProcSeqPrintf(m, "\tSensor output:\tX=%d, Y=%d, W=%d, H=%d\n", tInfo.stCapRect.u16X, tInfo.stCapRect.u16Y, tInfo.stCapRect.u16Width, tInfo.stCapRect.u16Height);
                CamProcSeqPrintf(m, "\tShutter      :\t%d us\n", tInfo.u32ShutterUs);
                CamProcSeqPrintf(m, "\tGain         :\t%d\n", tInfo.u32SensorGainX1024);
                CamProcSeqPrintf(m, "\tVc num       :\t%d\n", tInfo.eHdrSrc);
                if (n == 0)
                {
                    CamProcSeqPrintf(m, "\tBayerId      :\t%s\n",
                                     tInfo.eBayerId == E_MI_SYS_PIXEL_BAYERID_RG   ? "BAYERID_RG"
                                     : tInfo.eBayerId == E_MI_SYS_PIXEL_BAYERID_GR ? "BAYERID_GR"
                                     : tInfo.eBayerId == E_MI_SYS_PIXEL_BAYERID_BG ? "BAYERID_BG"
                                     : tInfo.eBayerId == E_MI_SYS_PIXEL_BAYERID_GB ? "BAYERID_GB"
                                     : tInfo.eBayerId == E_MI_SYS_PIXEL_RGBIR_R0   ? "RGBIR_R0"
                                     : tInfo.eBayerId == E_MI_SYS_PIXEL_RGBIR_G0   ? "RGBIR_G0"
                                     : tInfo.eBayerId == E_MI_SYS_PIXEL_RGBIR_B0   ? "RGBIR_B0"
                                     : tInfo.eBayerId == E_MI_SYS_PIXEL_RGBIR_G1   ? "RGBIR_G1"
                                     : tInfo.eBayerId == E_MI_SYS_PIXEL_RGBIR_G2   ? "RGBIR_G2"
                                     : tInfo.eBayerId == E_MI_SYS_PIXEL_RGBIR_I0   ? "RGBIR_I0"
                                     : tInfo.eBayerId == E_MI_SYS_PIXEL_RGBIR_G3   ? "RGBIR_G3"
                                     : tInfo.eBayerId == E_MI_SYS_PIXEL_RGBIR_I1   ? "RGBIR_I1"
                                                                                   : "UNKNOWN");
                    CamProcSeqPrintf(m, "\tPixPrecision :\t%s bit (%d)\n", _StrEPixFmt[tInfo.ePixPrecision], tInfo.ePixPrecision);
                    CamProcSeqPrintf(m, "\tPixel        :\t%d (%d+ %d*%d + BId = %d)\n", tInfo.ePixel, E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE, tInfo.ePixPrecision, E_MI_SYS_PIXEL_BAYERID_MAX,
                                     tInfo.ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE - tInfo.ePixPrecision * E_MI_SYS_PIXEL_BAYERID_MAX);
                }
            }
        }
    }

    CamProcSeqPrintf(m, "== SENSOR PINMUX INFO ==\n");
    HalSnrShowInfo(m);

    return 0;
}

s32 DRV_SENSOR_IF_SetPhyPadBySnrId(u32 nSNRPadID, u32 nPhyPadID)
{
    SNR_PAD_CHECK(nSNRPadID);
    SNR_PAD_CHECK(nPhyPadID);

    g_astDrvSensorCtx[nSNRPadID].nPhyPad = nPhyPadID;

    return 0;
}

void DRV_SENSOR_IF_FrameEndNotify(u32 ch)
{
    DRV_SENSORIF_WORK_ThreadWqAdd(&g_stSensorIfWorkPool, _DRV_SENSOR_IF_FrameEndProc, &ch, sizeof(ch));
}

MI_S32 DRV_SENSOR_IF_StrDefault(struct __ss_cus_sensor *handle, MI_U32 nSNRPadID, CUS_SENSOR_STR_MODE Mode, MI_U8 nOffset)
{
    if (Mode == CUS_SENSOR_RESUME)
    {
        if (handle->pCus_sensor_poweron)
            handle->pCus_sensor_poweron(handle, nSNRPadID);
        if (handle->pCus_sensor_SetOrien)
            handle->pCus_sensor_SetOrien(handle, g_astDrvSensorCtx[nSNRPadID].eOrit);
        if (handle->pCus_sensor_init)
            handle->pCus_sensor_init(handle);
    }
    else if (Mode == CUS_SENSOR_SUSPEND)
    {
        if (handle->pCus_sensor_poweroff)
            handle->pCus_sensor_poweroff(handle, nSNRPadID);
    }

    SNR_LOG(SNR_LOG_ERR, KERN_DEBUG "[%s]str plane %d mode %d @:%llu \n", __FUNCTION__, nOffset, Mode, CamOsGetTimeInMs());

    return 0;
}

MI_S32 DRV_SENSOR_IF_Suspend(MI_U32 nSNRPadID)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlaneMode;
    MI_U8 nPlane;

    SNR_PAD_CHECK(nSNRPadID);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;

    CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
    g_astDrvSensorCtx[nSNRPadID].uDenyNotify = 1;
    CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);

    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < SENSOR_IF_PLANE_NUM; nPlane++)
        {
            pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor)
            {
                if (pSensor->pCus_sensor_suspend)
                    pSensor->pCus_sensor_suspend(pSensor, nSNRPadID);
                else
                    DRV_SENSOR_IF_StrDefault(pSensor, nSNRPadID, CUS_SENSOR_SUSPEND, nPlane + 1);
            }
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor)
        {
            if (pSensor->pCus_sensor_suspend)
                pSensor->pCus_sensor_suspend(pSensor, nSNRPadID);
            else
                DRV_SENSOR_IF_StrDefault(pSensor, nSNRPadID, CUS_SENSOR_SUSPEND, 0);
        }
    }

    DRV_SNR_PWM_MulSnrRTPwmDisable(nSNRPadID);

    return 0;
}

MI_S32 DRV_SENSOR_IF_Resume(MI_U32 nSNRPadID, MI_BOOL bReOpen)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlaneMode;
    MI_U8 nPlane;

    SNR_PAD_CHECK(nSNRPadID);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        for (nPlane = 0; nPlane < SENSOR_IF_PLANE_NUM; nPlane++)
        {
            pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane + 1];
            if (pSensor)
            {
                if (bReOpen == TRUE)
                {
                    if (pSensor->pCus_sensor_reopen)
                        pSensor->pCus_sensor_reopen(pSensor, nSNRPadID);
                }
                else
                {
                    if (pSensor->pCus_sensor_resume)
                        pSensor->pCus_sensor_resume(pSensor, nSNRPadID);
                    else
                        DRV_SENSOR_IF_StrDefault(pSensor, nSNRPadID, CUS_SENSOR_RESUME, nPlane + 1);
                }
            }
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor)
        {
            if (bReOpen == TRUE)
            {
                if (pSensor->pCus_sensor_reopen)
                    pSensor->pCus_sensor_reopen(pSensor, nSNRPadID);
            }
            else
            {
                if (pSensor->pCus_sensor_resume)
                    pSensor->pCus_sensor_resume(pSensor, nSNRPadID);
                else
                    DRV_SENSOR_IF_StrDefault(pSensor, nSNRPadID, CUS_SENSOR_RESUME, 1);
            }
        }
    }

    CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
    g_astDrvSensorCtx[nSNRPadID].uDenyNotify = 0;
    CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);

    DRV_SNR_PWM_MulSnrRTPwmEnable(nSNRPadID);

    return 0;
}

MI_S32 DRV_SENSOR_IF_ResumeEarly(void)
{
    return DRV_SENSOR_IF_RegBankAddrMap();
}
