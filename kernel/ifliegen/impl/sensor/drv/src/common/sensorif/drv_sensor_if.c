#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "drv_sensor_earlyinit_datatype.h"
#include "drv_ss_cus_sensor.h"
#include "sensor_i2c_api.h"
#include "hal_csi_pub.h"
#include "hal_sensor_if.h"
#include "hal_sensor_if_pub.h"
#include "drv_csi.h"
#include "drv_sensor_i2c.h"
#include "drv_sensor_if.h"
#include "drv_sensor_os.h"
#include "drv_sensor_pwm.h"
#include "drv_sensor_usersnr.h"
#include "drv_sensorif_work_pool.h"
#include "sensorif_earlyinit.h"
#include "sensorif_log.h"
#include "mi_sensor_datatype.h"
#include "mi_syscfg_sensor_datatype.h"
#include "mi_sys_datatype.h"
#include "sensor_macros.h"

#define SENSOR_IF_SNRPAD_NUM 4
#define SENSOR_IF_PHYPAD_NUM 3
#define SENSOR_IF_PLANE_NUM 4
#define SENSOR_IF_HANDLE_NUM (SENSOR_IF_PLANE_NUM + 1)
#define SENSOR_IF_DEV_PER_GROUP 4

#define SENSOR_HANDLE_VER_MAJOR 2
#define SENSOR_HANDLE_VER_MINOR 2
#define SENSOR_IF_VER_MAJOR 2
#define SENSOR_IF_VER_MINOR 1
#define SENSOR_I2C_VER_MAJOR 1
#define SENSOR_I2C_VER_MINOR 1

enum
{
    E_SNR_CLK_TYPE_MCLK0 = 0,
    E_SNR_CLK_TYPE_MCLK1,
    E_SNR_CLK_TYPE_MAX,
};

DRV_SENSOR_IF_Ctx_t g_astDrvSensorCtx[SENSOR_IF_SNRPAD_NUM];

u8 g_phyPadEnableCount[SENSOR_IF_PHYPAD_NUM];

VsyncAttr_t g_syncAttr[SENSOR_IF_PHYPAD_NUM];

DrvSnrVifDev2SnrPad_t g_astDrvSnrVifDev2SnrPadMap[SENSOR_IF_PHYPAD_NUM];

SensorIfThreadWqPool_t g_stSensorIfWorkPool;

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

#define SNR_PHYPAD_CHECK(pad) \
    do \
    { \
        if ((MI_U32)(pad) >= SENSOR_IF_PHYPAD_NUM) \
        { \
            SNR_LOG(SNR_LOG_ERR, "[%s] pad %d is not on this chip\n", __FUNCTION__, pad); \
            return -1; \
        } \
    } while (0)

static ss_cus_sensor *_DRV_SENSOR_IfGetPlaneHandle(MI_U32 nSNRPadID, MI_U32 nPlaneID)
{
    return nPlaneID < SENSOR_IF_PLANE_NUM ? g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlaneID + 1] : NULL;
}

MI_S32 DRV_SENSOR_IfIrControl(MI_U32 nSNRPadID, CUS_SNR_IR_Attr_t *pstIrCfg)
{
    return 0;
}

MI_S32 DRV_SENSOR_IfGetInfo(MI_U32 nSNRPadID, MI_SNR_PADInfo_t *pInfo)
{
    ss_cus_sensor *pSensor = NULL;
    MI_U8 nOffset;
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
        case CUS_HDR_MODE_3VC:
            pInfo->eHDRMode = E_MI_SNR_HDR_TYPE_3VC;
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

    for (nOffset = 1; nOffset < SENSOR_IF_HANDLE_NUM; nOffset++)
    {
        if (!g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nOffset])
            break;
        pInfo->u32PlaneCount++;
    }

    return 0;
}

MI_S32 DRV_SENSOR_IfExSensorConvertMclk(MI_U32 mclk)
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

vif_to_sensorif_callback_t g_vifToSensorCallback;

void DRV_SENSOR_DrvSensorIfRegisterCallBack(vif_to_sensorif_callback_t callback)
{
    g_vifToSensorCallback = callback;
}

void DRV_SENSOR_DrvSensorIfUnRegisterCallBack(void)
{
    g_vifToSensorCallback.skip_frame = NULL;
    g_vifToSensorCallback.get_frame_cnt = NULL;
}

static MI_S32 _DRV_SENSOR_DrvSensorDrvSensorIfSetSkipFrame(MI_U32 idx, MI_U32 fps, MI_U32 cnt)
{
    u8 vifGroupId = 0;
    u8 planeId = 0;

    if (g_vifToSensorCallback.skip_frame)
    {
        if (DRV_SENSOR_IfSnrPad2GroupId(idx, &vifGroupId, &planeId) != 0)
            return -1;
        return g_vifToSensorCallback.skip_frame(vifGroupId, cnt);
    }
    else
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] skip frame callback is NULL!\n", __FUNCTION__);
        return -1;
    }
}

void DRV_SENSOR_IfGetParllelPinPol(u32 SnrPad, u32 *HsyncPol, u32 *VsyncPol)
{
    if (SnrPad >= SENSOR_IF_PHYPAD_NUM)
        return;

    *HsyncPol = g_syncAttr[SnrPad].HsyncPol;
    *VsyncPol = g_syncAttr[SnrPad].VsyncPol;
}

static int _DRV_SENSOR_IfSetParllelPinPol(MI_U32 nSNRPadID, MI_U32 HsyncPol, MI_U32 VsyncPol)
{
    SNR_PHYPAD_CHECK(nSNRPadID);

    g_syncAttr[nSNRPadID].HsyncPol = HsyncPol;
    g_syncAttr[nSNRPadID].VsyncPol = VsyncPol;

    return 0;
}

u32 DRV_SENSOR_IfGetParallelPinMsbShift(u32 nSNRPadID)
{
    SNR_PHYPAD_CHECK(nSNRPadID);

    return HAL_SENSOR_GetParaPinMSBShift(nSNRPadID);
}

int DRV_SENSOR_IfSetSensorReset(u32 nSNRPadID, CUS_CLK_POL ePOL)
{
    ss_cus_sensor *pSensor;

    SNR_PAD_CHECK(nSNRPadID);

    if (SENSORIF_EARLYINIT_IsEarlyInitEnabled(nSNRPadID))
        return -1;

    pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
    if (pSensor)
        return HAL_SENSOR_SetRst(nSNRPadID, pSensor->sif_bus, ePOL);

    SNR_LOG(SNR_LOG_ERR, "[%s] unknown sensor handle\n", __FUNCTION__);

    return -1;
}

int DRV_SENSOR_IfSetSensorPdwn(u32 nSNRPadID, CUS_CLK_POL ePOL)
{
    ss_cus_sensor *pSensor;

    SNR_PAD_CHECK(nSNRPadID);

    if (SENSORIF_EARLYINIT_IsEarlyInitEnabled(nSNRPadID))
        return -1;

    pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
    if (pSensor)
        return HAL_SENSOR_SetPdwn(nSNRPadID, pSensor->sif_bus, ePOL);

    SNR_LOG(SNR_LOG_ERR, "[%s] unknown sensor handle\n", __FUNCTION__);

    return -1;
}

int DRV_SENSOR_IfSetVifSetIoPad(u32 nSNRPadID, CUS_SENIF_BUS eBusType, u32 nPara)
{
    if (eBusType < CUS_SENIF_BUS_MAX)
        return HAL_SENSOR_SetIoPad(nSNRPadID, eBusType, nPara);

    SNR_LOG(SNR_LOG_ERR, "[%s]Unknown BUS type %d\n", __FUNCTION__, eBusType);

    return -1;
}

int DRV_SENSOR_IfSetSensorMCLK(u32 nSNRPadID, u8 bONOFF, CUS_MCLK_FREQ eMclk)
{
    u32 u32ClkRate;
    u32 u32ClkId;

    SNR_PAD_CHECK(nSNRPadID);

    if (HAL_SENSOR_ConvertMclk(eMclk, &u32ClkRate) != 0)
    {
        SNR_LOG(SNR_LOG_ERR, "[%s %d][ERROR] Mclk convert failed!\n", __func__, 513);
        return -1;
    }

    if (bONOFF && eMclk == CUS_CMU_CLK_37P125MHZ && !SnrMclkSupport37125[nSNRPadID])
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] sensor pad %d has no 37.125 MHz clock\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    if (HAL_SENSOR_GetMclkId(nSNRPadID, g_astDrvSensorCtx[nSNRPadID].SensorIF_Inf, &u32ClkId) != 0)
    {
        SNR_LOG(SNR_LOG_ERR, "[%s %d][ERROR] Get mclkid failed!\n", __func__, 519);
        return -1;
    }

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

static MI_S32 _DRV_SENSOR_IfSetCsiYuvOrderSwap(MI_U32 idx, MI_U8 swap)
{
    return DRV_CSI_SetYuvOrderSwap(idx, swap);
}

static MI_S32 _DRV_SENSOR_IfSetCsiLongPacket(MI_U32 idx, MI_U16 ctl_cfg0_15, MI_U16 ctl_cfg16_31, MI_U16 ctl_cfg32_47)
{
    return DRV_CSI_SetLongPacket(idx, ctl_cfg0_15, ctl_cfg16_31, ctl_cfg32_47);
}

static MI_S32 _DRV_SENSOR_IfSetCsiLane(MI_U32 idx, MI_U16 lane, MI_U8 bon_off)
{
    return DRV_CSI_SetLane(idx, lane, bon_off);
}

static MI_S32 _DRV_SENSOR_IfSetCsiClk(MI_U32 idx, CUS_CSI_CLK eClk)
{
    return DRV_CSI_SetClk(idx, eClk);
}

static MI_S32 _DRV_SENSOR_IfSetCsiHDRMode(MI_U32 idx, CUS_HDR_MODE hdr_mode, MI_U8 bon_off)
{
    CsiHdrMode_e eHDRMode;
    MI_U8 nPlaneMode;
    MI_U8 nHdOffset;
    ss_cus_sensor *pSensor;

    SNR_PAD_CHECK(idx);

    nPlaneMode = g_astDrvSensorCtx[idx].nPlaneMode;
    nHdOffset = nPlaneMode ? 1 : 0;
    pSensor = g_astDrvSensorCtx[idx].pSensorHandle[nHdOffset];
    if (!pSensor)
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] unknown sensor handle\n", __FUNCTION__);
        return -1;
    }

    switch (hdr_mode)
    {
        case CUS_HDR_MODE_NONE:
            if (pSensor->data_prec == CUS_DATAPRECISION_16)
            {
                eHDRMode = E_CSI_HDR_MODE_EMBEDDED_RAW16;
                bon_off = 1;
            }
            else
            {
                eHDRMode = E_CSI_HDR_MODE_NONE;
                bon_off = 0;
            }
            break;
        case CUS_HDR_MODE_COMP:
            if (pSensor->data_prec == CUS_DATAPRECISION_16)
            {
                eHDRMode = E_CSI_HDR_MODE_EMBEDDED_RAW16;
                bon_off = 1;
            }
            else
            {
                eHDRMode = E_CSI_HDR_MODE_NONE;
                bon_off = 0;
            }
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
            bon_off = 1;
            break;
        default:
            SNR_LOG(SNR_LOG_ERR, "[%s] HDR Mode not defined!\n", __FUNCTION__);
            return -2;
    }

    return DRV_CSI_SetHdrMode(idx, eHDRMode, bon_off);
}

static MI_S32 _DRV_SENSOR_IfSetCsiPatGen(MI_U32 nSNRPadID, MI_U16 lane, u8 u8Enable)
{
    CsiPatGenCfg_t tCsiPatgenCfg;
    MI_S32 ret;
    MI_U8 nPlaneMode;
    MI_U8 nOffset;
    ss_cus_sensor *pSensor;
    cus_camsensor_res *pSnrRes;

    SNR_PAD_CHECK(nSNRPadID);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    nOffset = nPlaneMode ? 1 : 0;
    pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nOffset];
    if (!pSensor)
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] No Sensor handle at plane %d\n", __FUNCTION__, 0);
        return -2;
    }

    pSnrRes = &pSensor->video_res_supported.res[pSensor->video_res_supported.ulcur_res];
    tCsiPatgenCfg.u16DataPrec = pSensor->data_prec == CUS_DATAPRECISION_10 ? 0 : 1;
    tCsiPatgenCfg.u16Height = pSnrRes->u16height;
    tCsiPatgenCfg.u16Width = pSnrRes->u16width;
    tCsiPatgenCfg.u16Hblank = 0x3f;
    tCsiPatgenCfg.u16Vblank = 0x1f;
    ret = DRV_CSI_SetPatternGen(nSNRPadID, lane, tCsiPatgenCfg, u8Enable);

    return ret;
}

static MI_S32 _DRV_SENSOR_IfSetClkDataSkip(MI_U32 idx, MI_U8 rx_clk_skip_ns, MI_U8 rx_data_skip_ns)
{
    SNR_PAD_CHECK(idx);

    return DRV_CSI_SetClkDataSkip(idx, rx_clk_skip_ns, rx_data_skip_ns);
}

void DRV_SENSOR_IfCtxInit(void)
{
    u32 snrId;

    CamOsMemset(g_astDrvSensorCtx, 0, sizeof(g_astDrvSensorCtx));
    CamOsMemset(g_phyPadEnableCount, 0, sizeof(g_phyPadEnableCount));

    for (snrId = 0; snrId < SENSOR_IF_SNRPAD_NUM; snrId++)
    {
        g_astDrvSensorCtx[snrId].phy_pad = snrId;
        g_astDrvSensorCtx[snrId].uDenyNotify = 1;
    }
}

MI_S32 DRV_SENSOR_IfRegisterSensorI2CSlaveId(MI_U32 nSNRPadID, MI_U32 Slaveid)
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

MI_S32 DRV_SENSOR_IfRegisterPlaneI2CSlaveId(MI_U32 nSNRPadID, MI_U32 nPlaneID, MI_U32 Slaveid)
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

int DRV_SENSOR_IfExSetMclk(MI_U32 nSNRPadID, MI_U32 mclk)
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
            pSensor->mclk = DRV_SENSOR_IfExSensorConvertMclk(mclk);
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor)
            pSensor->mclk = DRV_SENSOR_IfExSensorConvertMclk(mclk);
    }

    return 0;
}

int DRV_SENSOR_IfExSetLaneNum(MI_U32 nSNRPadID, int uNumLane)
{
    return 0;
}

int DRV_SENSOR_IfExSetHdrLaneNum(MI_U32 uSNRPadID, MI_U8 uPlaneId, MI_U8 uNumLane)
{
    return 0;
}

int DRV_SENSOR_IfSetAnaLaneSelect(MI_U32 usmipi_pad, MI_U32 lane_num, unsigned char *laneselect)
{
    return DRV_CSI_SetAnaLaneSelect(usmipi_pad, lane_num, laneselect);
}

int DRV_SENSOR_IfSetAnaLaneSwap(MI_U32 usmipi_pad, MI_U32 lane_num, unsigned char *Swap)
{
    return DRV_CSI_SetAnaLaneSwap(usmipi_pad, lane_num, Swap);
}

int DRV_SENSOR_IfSetExternalConfig(int u32SnrPad, int eHwClass, MI_SYSCFG_SENSOR_ExternalConfig_t *puExtCfg)
{
    MI_SYSCFG_SENSOR_ExternalPadMuxConfig_t *pstPadMuxConfig;
    u32 i;
    u32 nPadModeID;

    if ((u32)u32SnrPad >= SENSOR_IF_SNRPAD_NUM)
        return -1;

    switch (eHwClass)
    {
        case E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_PADMUX:
            pstPadMuxConfig = &puExtCfg->uExternalConfig.tExtCfgPadmux;
            for (i = 0; i < pstPadMuxConfig->u32ConfigGroupNum && i < sizeof(pstPadMuxConfig->stPadMuxConfig) / sizeof(pstPadMuxConfig->stPadMuxConfig[0]); i++)
            {
                for (nPadModeID = 0; nPadModeID < E_SNR_PAD_MODE_MAX; nPadModeID++)
                {
                    if (CamOsStrncmp(g_snrPadModeAttr[nPadModeID].nPadConfigName, pstPadMuxConfig->stPadMuxConfig[i].cName, 32) == 0)
                    {
                        CamOsPrintf(KERN_DEBUG "padmux  %s:%d\n", pstPadMuxConfig->stPadMuxConfig[i].cName, pstPadMuxConfig->stPadMuxConfig[i].s32Value);
                        HAL_SENSOR_SetPadMode(nPadModeID, pstPadMuxConfig->stPadMuxConfig[i].s32Value);
                        break;
                    }
                }
            }
            break;
        case E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_GPIO:
            HAL_SENSOR_SetRstGpio(u32SnrPad, puExtCfg->uExternalConfig.tExtCfgGpio.s16RstGpio);
            HAL_SENSOR_SetPdnGpio(u32SnrPad, puExtCfg->uExternalConfig.tExtCfgGpio.s16PdnGpio);
            CamOsPrintf(KERN_DEBUG "[GPIO] SnrPad=%u RstGpio=%d PdnGpio=%d\n", u32SnrPad, puExtCfg->uExternalConfig.tExtCfgGpio.s16RstGpio, puExtCfg->uExternalConfig.tExtCfgGpio.s16PdnGpio);
            break;
        case E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_MIPI:
            g_astDrvSensorCtx[u32SnrPad].uLaneNum = puExtCfg->uExternalConfig.tExtCfgMipi.u8LaneNum;
            g_astDrvSensorCtx[u32SnrPad].uHdrLaneNum = puExtCfg->uExternalConfig.tExtCfgMipi.u8HdrLaneNum;
            g_astDrvSensorCtx[u32SnrPad].SensorIF_Inf = CUS_SENIF_BUS_MIPI;
            HAL_CSI_SetLaneNum(u32SnrPad, puExtCfg->uExternalConfig.tExtCfgMipi.u8LaneNum);
            DRV_SENSOR_IfSetAnaLaneSelect(u32SnrPad, puExtCfg->uExternalConfig.tExtCfgMipi.u8LaneNum, puExtCfg->uExternalConfig.tExtCfgMipi.u8LaneSelect);
            DRV_SENSOR_IfSetAnaLaneSwap(u32SnrPad, puExtCfg->uExternalConfig.tExtCfgMipi.u8LaneNum, puExtCfg->uExternalConfig.tExtCfgMipi.u8LaneSwap);
            break;
        case E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_I2C:
            HAL_SENSOR_SetI2CMaster(u32SnrPad, g_astDrvSensorCtx[u32SnrPad].SensorIF_Inf, puExtCfg->uExternalConfig.tExtCfgI2c.u8BusMaster, 0);
            if (puExtCfg->uExternalConfig.tExtCfgI2c.u8SlaveId > 0 && puExtCfg->uExternalConfig.tExtCfgI2c.u8SlaveId < 0xff)
                g_astDrvSensorCtx[u32SnrPad].uI2cSlaveId = puExtCfg->uExternalConfig.tExtCfgI2c.u8SlaveId;
            CamOsPrintf(KERN_DEBUG "[I2C] SnrPad=%u BusMaster=%d SlaveId=0x%x\n", u32SnrPad, puExtCfg->uExternalConfig.tExtCfgI2c.u8BusMaster, puExtCfg->uExternalConfig.tExtCfgI2c.u8SlaveId);
            break;
        case E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_CLOCK:
            g_astDrvSensorCtx[u32SnrPad].uMclK = puExtCfg->uExternalConfig.tExtCfgClock.u32Mclk;
            break;
        default:
            break;
    }

    return 0;
}

static s32 _DRV_SENSOR_IfCsiCtrl(u32 pad, CUS_CSI_CTRL_ID_e eCtlId, void *pParam)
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

static s32 _DRV_SENSOR_SetNucSyncWord(u32 nSyncC0, u32 nSyncC1, u32 nSyncC2, u32 nSyncA, u32 nSyncB)
{
    return 0;
}

static s32 _DRV_SENSOR_SetNucConfig(u32 PadID, u32 nWidth, u32 nHeight, u32 nH_Blank, u32 nV_Blank, u32 nF_Blank)
{
    return 0;
}

static s32 _DRV_SENSOR_SetNucClk(u8 nClkEn, u32 nDivRatio, u8 nClkInvEn)
{
    return 0;
}

static s32 _DRV_SENSOR_SetNucDeInit(void)
{
    return 0;
}

static s32 _DRV_SENSOR_NucModeCtrl(u32 idx, CUS_NUC_MODE_CTRL_ID_e eCtl, void *pParam)
{
    return 0;
}

MI_S32 DRV_SENSOR_IfSensorHandleVer(MI_U32 version_major, MI_U32 version_minor)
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

MI_S32 DRV_SENSOR_IfSensorIFVer(MI_U32 version_major, MI_U32 version_minor)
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

MI_S32 DRV_SENSOR_IfSensorI2CVer(MI_U32 version_major, MI_U32 version_minor)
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

ss_cus_sensor g_astSensorHandle[SENSOR_IF_HANDLE_NUM][SENSOR_IF_SNRPAD_NUM];

i2c_handle_t g_astI2cHandle[SENSOR_IF_HANDLE_NUM][SENSOR_IF_SNRPAD_NUM];

ISensorIfAPI g_astSensorIfAPI[SENSOR_IF_HANDLE_NUM][SENSOR_IF_SNRPAD_NUM];

CUS_UserDefSnrInfo_t g_stUserDefInfo[SENSOR_IF_SNRPAD_NUM];

static MI_S32 _DRV_SENSOR_IfSetUserDefInfo(u32 idx, CUS_UserDefSnrInfo_t stUserDefInfo)
{
    SNR_PAD_CHECK(idx);

    CamOsMemcpy(&g_stUserDefInfo[idx], &stUserDefInfo, sizeof(CUS_UserDefSnrInfo_t));

    return 0;
}

MI_S32 DRV_SENSOR_IfGetUserDefInfo(u32 idx, CUS_UserDefSnrInfo_t *pstUserDefInfo)
{
    SNR_PAD_CHECK(idx);

    CamOsMemcpy(pstUserDefInfo, &g_stUserDefInfo[idx], sizeof(CUS_UserDefSnrInfo_t));

    return 0;
}

MI_S32 DRV_SENSOR_IfRegisterSensorDriverEx(MI_U32 nSNRPadID, SensorInitHandle pfnSensorInitHandle, void *pPrivateData)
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

    pSensor->i2c_bus = &g_astI2cHandle[nOffset][nSNRPadID];
    pSensor->sensor_if_api = &g_astSensorIfAPI[nOffset][nSNRPadID];
    pSensor->sensor_if_api->MCLK = DRV_SENSOR_IfSetSensorMCLK;
    pSensor->sensor_if_api->PowerOff = DRV_SENSOR_IfSetSensorPdwn;
    pSensor->sensor_if_api->Reset = DRV_SENSOR_IfSetSensorReset;
    pSensor->sensor_if_api->SetVIF_ParPinPol = _DRV_SENSOR_IfSetParllelPinPol;
    pSensor->sensor_if_api->SetIOPad = DRV_SENSOR_IfSetVifSetIoPad;
    pSensor->sensor_if_api->SetCSI_Clk = _DRV_SENSOR_IfSetCsiClk;
    pSensor->sensor_if_api->SetCSI_Lane = _DRV_SENSOR_IfSetCsiLane;
    pSensor->sensor_if_api->SetCSI_LongPacketType = _DRV_SENSOR_IfSetCsiLongPacket;
    pSensor->sensor_if_api->SetCSI_hdr_mode = _DRV_SENSOR_IfSetCsiHDRMode;
    pSensor->sensor_if_api->SetCSI_yuv_order_swap = _DRV_SENSOR_IfSetCsiYuvOrderSwap;
    pSensor->sensor_if_api->SetCSI_PatternGen = _DRV_SENSOR_IfSetCsiPatGen;
    pSensor->sensor_if_api->SetCSI_clk_data_skip = _DRV_SENSOR_IfSetClkDataSkip;
    pSensor->sensor_if_api->CsiCtrl = _DRV_SENSOR_IfCsiCtrl;
    pSensor->sensor_if_api->SetSkipFrame = _DRV_SENSOR_DrvSensorDrvSensorIfSetSkipFrame;
    pSensor->sensor_if_api->NucModeCtrl = _DRV_SENSOR_NucModeCtrl;
    pSensor->sensor_if_api->SetUserDefInfo = _DRV_SENSOR_IfSetUserDefInfo;
    pSensor->sensor_if_api->SensorIrCtrl = DRV_SENSOR_IfIrControl;
    pSensor->sensor_if_api->SetSSM_Init = DRV_SENSOR_IfSsmInit;
    pSensor->sensor_if_api->SetSSM_Deinit = DRV_SENSOR_IfSsmDeinit;
    pSensor->sensor_if_api->SetSSM_EnableXvs = DRV_SENSOR_IfSsmEnableXvs;
    pSensor->sensor_if_api->SlaveModeCtrl = DRV_SENSOR_IfSsmSlaveModeCtrl;

    pSensor->private_data = pPrivateData;
    pSensor->i2c_bus->nSensorID = nSNRPadID;
    g_astDrvSensorCtx[nSNRPadID].SensorInitCallback[nOffset](pSensor);
    g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nOffset] = pSensor;
    g_astDrvSensorCtx[nSNRPadID].nPlaneMode = 0;
    pSensor->i2c_bus->pdata = pSensor;

    DRV_SENSOR_I2CAttach(nSNRPadID, pSensor->i2c_bus);

    if (g_astDrvSensorCtx[nSNRPadID].uI2cSlaveId)
        DRV_SENSOR_IfRegisterSensorI2CSlaveId(nSNRPadID, g_astDrvSensorCtx[nSNRPadID].uI2cSlaveId);

    if (g_astDrvSensorCtx[nSNRPadID].uMclK)
        DRV_SENSOR_IfExSetMclk(nSNRPadID, g_astDrvSensorCtx[nSNRPadID].uMclK / 1000);

    return 0;
}

MI_S32 DRV_SENSOR_IfRegisterSensorDriver(MI_U32 nSNRPadID, SensorInitHandle pfnSensorInitHandle)
{
    return DRV_SENSOR_IfRegisterSensorDriverEx(nSNRPadID, pfnSensorInitHandle, NULL);
}

MI_S32 DRV_SENSOR_IfRegisterPlaneDriverEx(MI_U32 nSNRPadID, MI_U32 nPlaneID, SensorInitHandle pfnSensorInitHandle, void *pPrivateData)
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
    pSensor->sensor_if_api->MCLK = DRV_SENSOR_IfSetSensorMCLK;
    pSensor->sensor_if_api->PowerOff = DRV_SENSOR_IfSetSensorPdwn;
    pSensor->sensor_if_api->Reset = DRV_SENSOR_IfSetSensorReset;
    pSensor->sensor_if_api->SetVIF_ParPinPol = _DRV_SENSOR_IfSetParllelPinPol;
    pSensor->sensor_if_api->SetIOPad = DRV_SENSOR_IfSetVifSetIoPad;
    pSensor->sensor_if_api->SetCSI_Clk = _DRV_SENSOR_IfSetCsiClk;
    pSensor->sensor_if_api->SetCSI_Lane = _DRV_SENSOR_IfSetCsiLane;
    pSensor->sensor_if_api->SetCSI_LongPacketType = _DRV_SENSOR_IfSetCsiLongPacket;
    pSensor->sensor_if_api->SetCSI_hdr_mode = _DRV_SENSOR_IfSetCsiHDRMode;
    pSensor->sensor_if_api->SetCSI_yuv_order_swap = _DRV_SENSOR_IfSetCsiYuvOrderSwap;
    pSensor->sensor_if_api->SetCSI_PatternGen = _DRV_SENSOR_IfSetCsiPatGen;
    pSensor->sensor_if_api->SetCSI_clk_data_skip = _DRV_SENSOR_IfSetClkDataSkip;
    pSensor->sensor_if_api->SetSkipFrame = _DRV_SENSOR_DrvSensorDrvSensorIfSetSkipFrame;
    pSensor->sensor_if_api->CsiCtrl = _DRV_SENSOR_IfCsiCtrl;
    pSensor->sensor_if_api->NucModeCtrl = _DRV_SENSOR_NucModeCtrl;
    pSensor->sensor_if_api->SetUserDefInfo = _DRV_SENSOR_IfSetUserDefInfo;
    pSensor->sensor_if_api->SensorIrCtrl = DRV_SENSOR_IfIrControl;
    pSensor->sensor_if_api->SetSSM_Init = DRV_SENSOR_IfSsmInit;
    pSensor->sensor_if_api->SetSSM_Deinit = DRV_SENSOR_IfSsmDeinit;
    pSensor->sensor_if_api->SetSSM_EnableXvs = DRV_SENSOR_IfSsmEnableXvs;
    pSensor->sensor_if_api->SlaveModeCtrl = DRV_SENSOR_IfSsmSlaveModeCtrl;

    pSensor->private_data = pPrivateData;
    g_astDrvSensorCtx[nSNRPadID].SensorInitCallback[nOffset](pSensor);
    g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nOffset] = pSensor;
    g_astDrvSensorCtx[nSNRPadID].nPlaneMode = 0;
    pSensor->i2c_bus->pdata = pSensor;

    DRV_SENSOR_I2CAttach(nSNRPadID, pSensor->i2c_bus);

    if (g_astDrvSensorCtx[nSNRPadID].uI2cSlaveId)
        DRV_SENSOR_IfRegisterPlaneI2CSlaveId(nSNRPadID, nPlaneID, g_astDrvSensorCtx[nSNRPadID].uI2cSlaveId);

    return 0;
}

MI_S32 DRV_SENSOR_IfRegisterPlaneDriver(MI_U32 nSNRPadID, MI_U32 nPlaneID, SensorInitHandle pfnSensorInitHandle)
{
    return DRV_SENSOR_IfRegisterPlaneDriverEx(nSNRPadID, nPlaneID, pfnSensorInitHandle, NULL);
}

MI_S32 DRV_SENSOR_IfExist(MI_U32 nSNRPadID)
{
    SNR_PAD_CHECK(nSNRPadID);

    if (g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0] || g_astDrvSensorCtx[nSNRPadID].pSensorHandle[1])
        return 0;

    SNR_LOG(SNR_LOG_ERR, "[%s] Sensor %d exist fail!\n", __FUNCTION__, nSNRPadID);

    return -1;
}

MI_S32 DRV_SENSOR_IfInit(MI_U32 nSNRPadID)
{
    ss_cus_sensor *pSensor;
    ss_cus_vcm *pVcm;
    MI_U32 phyPadId;
    MI_U8 nPlaneMode;
    MI_U8 nPlane;
    MI_U8 nStop = 0;
    MI_U8 hdOffset;
    MI_U32 nTimtoutCnt = 0;
    MI_SNR_PlaneInfo_t tPlaneInfo;

    SNR_PAD_CHECK(nSNRPadID);

    if (DRV_SENSOR_IfGetPlaneInfo(nSNRPadID, 0, &tPlaneInfo) != 0)
        return -1;

    phyPadId = g_astDrvSensorCtx[nSNRPadID].phy_pad;
    SNR_PHYPAD_CHECK(phyPadId);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    g_phyPadEnableCount[phyPadId]++;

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
        hdOffset = nPlaneMode ? nPlane : 0;
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[hdOffset];
        if (pSensor)
        {
            CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);

            if (nStop)
                pSensor->sensor_ae_info_cfg.enType = CUS_FASTAE_EXEC_TYPE_OFF;

            if (pSensor->pCus_sensor_poweron && g_phyPadEnableCount[phyPadId] == 1)
                pSensor->pCus_sensor_poweron(pSensor, phyPadId);

            if (!SENSORIF_EARLYINIT_IsEarlyInitEnabled(nSNRPadID))
            {
                if (pSensor->pCus_sensor_init)
                {
                    if (pSensor->pCus_sensor_init(pSensor) < 0)
                    {
                        SNR_LOG(SNR_LOG_ERR, "[%s] Sensor initial fail!\n", __FUNCTION__);
                        g_phyPadEnableCount[phyPadId]--;
                        g_astDrvSensorCtx[nSNRPadID].uDenyNotify = 1;
                        if (g_phyPadEnableCount[phyPadId] == 0)
                        {
                            for (; nPlane > 0; nPlane--)
                            {
                                pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlaneMode ? nPlane : 0];
                                if (pSensor && pSensor->pCus_sensor_poweroff)
                                    pSensor->pCus_sensor_poweroff(pSensor, phyPadId);
                            }
                        }
                        CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                        return -1;
                    }
                }
            }

            if (pSensor->pCus_sensor_post_init)
                pSensor->pCus_sensor_post_init(pSensor, nSNRPadID);

            g_astDrvSensorCtx[nSNRPadID].uDenyNotify = 0;
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        }

        if (!nPlaneMode)
            break;
    }

    pVcm = g_astDrvSensorCtx[nSNRPadID].pVcmHandle;
    if (pVcm)
    {
        if (pVcm->pCus_vcm_PowerOn)
            pVcm->pCus_vcm_PowerOn(pVcm, nSNRPadID);
        if (pVcm->pCus_vcm_Init)
            pVcm->pCus_vcm_Init(pVcm);
    }

    DRV_SENSOR_MulSnrRTPwmEnable(nSNRPadID);

    return 0;
}

MI_S32 DRV_SENSOR_IfDeInit(MI_U32 nSNRPadID)
{
    ss_cus_sensor *pSensor;
    MI_U8 phyPadId;
    MI_U8 nPlaneMode;
    MI_U8 nPlane;
    MI_U8 hdOffset;

    SNR_PAD_CHECK(nSNRPadID);

    phyPadId = g_astDrvSensorCtx[nSNRPadID].phy_pad;
    SNR_PHYPAD_CHECK(phyPadId);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (g_phyPadEnableCount[phyPadId] == 0)
        return 0;

    g_phyPadEnableCount[phyPadId]--;
    if (g_phyPadEnableCount[phyPadId])
    {
        DRV_SENSOR_MulSnrRTPwmDisable(nSNRPadID);
        return 0;
    }

    for (nPlane = 1; nPlane < SENSOR_IF_HANDLE_NUM; nPlane++)
    {
        hdOffset = nPlaneMode ? nPlane : 0;
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[hdOffset];
        if (pSensor)
        {
            CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            g_astDrvSensorCtx[nSNRPadID].uDenyNotify = 1;
            if (pSensor->pCus_sensor_poweroff)
                pSensor->pCus_sensor_poweroff(pSensor, phyPadId);
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        }

        if (!nPlaneMode)
            break;
    }

    SENSORIF_EARLYINIT_ClearEarlyInitStatus(nSNRPadID);
    DRV_SENSOR_MulSnrRTPwmDisable(nSNRPadID);

    return 0;
}

MI_S32 DRV_SENSOR_IfStrDefault(ss_cus_sensor *handle, MI_U32 nSNRPadID, CUS_SENSOR_STR_MODE Mode, MI_U8 nOffset)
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

    CamOsPrintf(KERN_DEBUG "[%s]str plane %d mode %d @:%llu \n", __FUNCTION__, nOffset, Mode, CamOsGetTimeInMs());

    return 0;
}

MI_S32 DRV_SENSOR_IfSuspend(MI_U32 nSNRPadID)
{
    int ret = 0;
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
                {
                    ret = pSensor->pCus_sensor_suspend(pSensor, nSNRPadID);
                    if (ret)
                        DRV_SENSOR_IfStrDefault(pSensor, nSNRPadID, CUS_SENSOR_SUSPEND, nPlane + 1);
                }
                else
                {
                    DRV_SENSOR_IfStrDefault(pSensor, nSNRPadID, CUS_SENSOR_SUSPEND, nPlane + 1);
                }
            }
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor)
        {
            if (pSensor->pCus_sensor_suspend)
            {
                ret = pSensor->pCus_sensor_suspend(pSensor, nSNRPadID);
                if (ret)
                    DRV_SENSOR_IfStrDefault(pSensor, nSNRPadID, CUS_SENSOR_SUSPEND, 1);
            }
            else
            {
                DRV_SENSOR_IfStrDefault(pSensor, nSNRPadID, CUS_SENSOR_SUSPEND, 0);
            }
        }
    }

    DRV_SENSOR_MulSnrRTPwmDisable(nSNRPadID);

    return 0;
}

MI_S32 DRV_SENSOR_IfResume(MI_U32 nSNRPadID)
{
    int ret = 0;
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
                if (pSensor->pCus_sensor_resume)
                {
                    ret = pSensor->pCus_sensor_resume(pSensor, nSNRPadID);
                    if (ret)
                        DRV_SENSOR_IfStrDefault(pSensor, nSNRPadID, CUS_SENSOR_RESUME, nPlane + 1);
                }
                else
                {
                    DRV_SENSOR_IfStrDefault(pSensor, nSNRPadID, CUS_SENSOR_RESUME, nPlane + 1);
                }
            }
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor)
        {
            if (pSensor->pCus_sensor_resume)
            {
                ret = pSensor->pCus_sensor_resume(pSensor, nSNRPadID);
                if (ret)
                    DRV_SENSOR_IfStrDefault(pSensor, nSNRPadID, CUS_SENSOR_RESUME, 1);
            }
            else
            {
                DRV_SENSOR_IfStrDefault(pSensor, nSNRPadID, CUS_SENSOR_RESUME, 1);
            }
        }
    }

    CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
    g_astDrvSensorCtx[nSNRPadID].uDenyNotify = 0;
    CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);

    DRV_SENSOR_MulSnrRTPwmEnable(nSNRPadID);

    return 0;
}

MI_S32 DRV_SENSOR_IfEarlyInitStreamOn(MI_U32 nSNRPadID)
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
        for (nPlane = 1; nPlane < SENSOR_IF_HANDLE_NUM; nPlane++)
        {
            pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane];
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

MI_S32 DRV_SENSOR_IfSetPlaneMode(MI_U32 nSNRPadID, MI_U8 nEnable)
{
    MI_SNR_PADInfo_t tInfo;
    MI_U32 nDevID;
    MI_U32 nGroupID;
    MI_U8 nOldMode;

    SNR_PAD_CHECK(nSNRPadID);

    nGroupID = DRV_SENSOR_IfGetGroupIdBySnrPadId(nSNRPadID);
    if (nGroupID >= SENSOR_IF_PHYPAD_NUM)
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] pad %d has no VIF group\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    nOldMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    g_astDrvSensorCtx[nSNRPadID].nPlaneMode = nEnable;

    if (DRV_SENSOR_IfGetInfo(nSNRPadID, &tInfo) != 0)
    {
        g_astDrvSensorCtx[nSNRPadID].nPlaneMode = nOldMode;
        return -1;
    }

    nDevID = DRV_SENSOR_IfGetDevIdBySnrPadId(nSNRPadID);

    switch (tInfo.eIntfMode)
    {
        case E_MI_SNR_MODE_DIGITAL_CAMERA:
            DRV_SENSOR_IfSetDev2SnrPadMap(nGroupID, nDevID, nSNRPadID, 0);
            DRV_SENSOR_IfSetDev2SnrPadMap(nGroupID, nDevID + 1, nSNRPadID, 0xff);
            DRV_SENSOR_IfSetDev2SnrPadMap(nGroupID, nDevID + 2, nSNRPadID, 0xff);
            break;
        case E_MI_SNR_MODE_MIPI:
        case E_MI_SNR_MODE_LVDS:
            DRV_SENSOR_IfSetDev2SnrPadMap(nGroupID, nDevID, nSNRPadID, 0);
            DRV_SENSOR_IfSetDev2SnrPadMap(nGroupID, nDevID + 1, nSNRPadID, 1);
            DRV_SENSOR_IfSetDev2SnrPadMap(nGroupID, nDevID + 2, nSNRPadID, 2);
            break;
        case E_MI_SNR_MODE_BT656:
        case E_MI_SNR_MODE_BT1120_STANDARD:
        case E_MI_SNR_MODE_BT1120_INTERLEAVED:
            DRV_SENSOR_IfSetDev2SnrPadMap(nGroupID, nDevID, nSNRPadID, 0xff);
            DRV_SENSOR_IfSetDev2SnrPadMap(nGroupID, nDevID + 1, nSNRPadID, 0xff);
            DRV_SENSOR_IfSetDev2SnrPadMap(nGroupID, nDevID + 2, nSNRPadID, 0xff);
            DRV_SENSOR_IfSetDev2SnrPadMap(nGroupID, nDevID + 3, nSNRPadID, 0xff);
            break;
        default:
            SNR_LOG(SNR_LOG_ERR, "[%s] Get IfBusType Error\n", __FUNCTION__);
            break;
    }

    return 0;
}

MI_S32 DRV_SENSOR_IfGetPlaneMode(MI_U32 nSNRPadID, MI_U8 *nPlaneMode)
{
    SNR_PAD_CHECK(nSNRPadID);

    *nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;

    return 0;
}

MI_S32 DRV_SENSOR_IfGetPlaneInfo(MI_U32 nSNRPadID, MI_U32 nPlaneID, MI_SNR_PlaneInfo_t *pInfo)
{
    ss_cus_sensor *pSensor;
    cus_camsensor_res *pSnrRes;
    MI_U8 nPlaneMode;
    MI_U8 bSetPixel = 1;

    SNR_PAD_CHECK(nSNRPadID);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    pSensor = nPlaneMode ? _DRV_SENSOR_IfGetPlaneHandle(nSNRPadID, nPlaneID) : g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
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
                    pInfo->eBayerId = E_MI_SYS_PIXEL_BAYERID_MAX;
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
                    pInfo->eBayerId = E_MI_SYS_PIXEL_BAYERID_MAX;
                }
            }
            else if (pSensor->sif_bus == CUS_SENIF_BUS_BT656 || pSensor->sif_bus == CUS_SENIF_BUS_BT1120)
            {
                bSetPixel = 0;
                pInfo->ePixel = E_MI_SYS_PIXEL_FRAME_YUV422_UYVY;
                pInfo->eBayerId = E_MI_SYS_PIXEL_BAYERID_MAX;
            }
            break;
        default:
            SNR_LOG(SNR_LOG_ERR, "[%s] Not Support RGBIR_id %d\n", __FUNCTION__, pSensor->RGBIR_id);
            break;
    }

    if (bSetPixel)
        pInfo->ePixel = RGB_BAYER_PIXEL(pInfo->ePixPrecision, pInfo->eBayerId);

    CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
    if (pSensor->pCus_sensor_GetAEUSecs)
        pSensor->pCus_sensor_GetAEUSecs(pSensor, &pInfo->u32ShutterUs);
    if (pSensor->pCus_sensor_GetAEGain)
        pSensor->pCus_sensor_GetAEGain(pSensor, &pInfo->u32SensorGainX1024);
    CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);

    pInfo->u32CompGain = 1024;

    return 0;
}

MI_S32 DRV_SENSOR_IfGetPlaneInfoByChn(MI_U32 nChn, SensorPlaneInfo_t *pInfo)
{
    ss_cus_sensor *pSensor;
    cus_camsensor_res *pSnrRes;
    MI_S32 ret = 0;
    MI_U8 nPlaneID;
    MI_U8 nSNRPadID;
    MI_U8 nDevID = nChn;
    MI_U8 nPlaneMode;
    CUS_SENSOR_AE_INFO_t nSensorAeInfo;

    if (DRV_SENSOR_IfDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlaneID) != 0)
    {
        SNR_LOG(SNR_LOG_ERR, "invild devId%d", nDevID);
        return -1;
    }

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    pSensor = nPlaneMode ? _DRV_SENSOR_IfGetPlaneHandle(nSNRPadID, nPlaneID) : g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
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

    switch (pSensor->sensor_prec)
    {
        case CUS_DATAPRECISION_8:
            pInfo->eSensorPrec = E_SENSOR_FMT_RGB_BAYER8;
            break;
        case CUS_DATAPRECISION_10:
            pInfo->eSensorPrec = E_SENSOR_FMT_RGB_BAYER10;
            break;
        case CUS_DATAPRECISION_12:
            pInfo->eSensorPrec = E_SENSOR_FMT_RGB_BAYER12;
            break;
        case CUS_DATAPRECISION_16:
            pInfo->eSensorPrec = E_SENSOR_FMT_RGB_BAYER16;
            break;
        case CUS_DATAPRECISION_14:
            pInfo->eSensorPrec = E_SENSOR_FMT_RGB_BAYER14;
            break;
        case CUS_DATAPRECISION_20:
            pInfo->eSensorPrec = E_SENSOR_FMT_RGB_BAYER20;
            break;
        case CUS_DATAPRECISION_24:
            pInfo->eSensorPrec = E_SENSOR_FMT_RGB_BAYER24;
            break;
        default:
            SNR_LOG(SNR_LOG_ERR, "[%s] Not Support sensor_prec %d\n", __FUNCTION__, pSensor->sensor_prec);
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

    CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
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

    CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);

    pInfo->u32CompGain = 1024;

    return ret;
}

static MI_S32 _DRV_SENSOR_IfSetHdrType(MI_U32 nSNRPadID, CUS_HDR_MODE eHdrType)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlane;

    for (nPlane = 0; nPlane < SENSOR_IF_HANDLE_NUM; nPlane++)
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nPlane];
        if (pSensor && pSensor->pCus_sensor_SetHdrType)
        {
            if (pSensor->pCus_sensor_SetHdrType(pSensor, eHdrType) != 0)
            {
                SNR_LOG(SNR_LOG_ERR, "[%s] sensor set HDR mode error!\n", __FUNCTION__);
                return nPlane;
            }
        }
    }

    return 0;
}

MI_S32 DRV_SENSOR_IfSetHdrType(MI_U32 nSNRPadID, CUS_HDR_MODE eHdrType)
{
    MI_SNR_PADInfo_t tInfo;

    SNR_PAD_CHECK(nSNRPadID);

    if (DRV_SENSOR_IfGetInfo(nSNRPadID, &tInfo) != 0)
        return -1;

    _DRV_SENSOR_IfSetHdrType(nSNRPadID, eHdrType);

    return 0;
}

MI_S32 DRV_SENSOR_IfGetHdrCap(MI_U32 nSNRPadID, MI_U32 *uHdrCap)
{
    ss_cus_sensor *pSensor;

    SNR_PAD_CHECK(nSNRPadID);

    pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0] ? g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0] : g_astDrvSensorCtx[nSNRPadID].pSensorHandle[1];
    if (!pSensor)
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] pad %d has no sensor\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    *uHdrCap = pSensor->u32HdrCap;

    return 0;
}

static MI_U32 _DRV_SENSOR_IfGetDefMap(CUS_HDR_MODE eHdrMode)
{
    switch (eHdrMode)
    {
        case CUS_HDR_MODE_NONE:
            return 0x00010001;
        case CUS_HDR_MODE_VC:
        case CUS_HDR_MODE_SONY_DOL:
            return 0x00210021;
        case CUS_HDR_MODE_COMP:
        case CUS_HDR_MODE_LI:
        case CUS_HDR_MODE_COMP_VS:
        case CUS_HDR_MODE_DCG:
            return 0x03210311;
        default:
            return 0;
    }
}

MI_U32 DRV_SENSOR_IfGetShutterGainShare(MI_U32 nSNRPadID)
{
    MI_U32 u32Table = 0;
    u8 u8Idx, u8SrPad = 0xff, u8Plane = 0xff;
    u32 u8Dev;
    u32 u32AeToPlaneMap;
    ss_cus_sensor *pSensor;

    if (nSNRPadID >= SENSOR_IF_SNRPAD_NUM)
        return 0;

    pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[g_astDrvSensorCtx[nSNRPadID].nPlaneMode ? 1 : 0];
    if (!pSensor)
        return 0;

    u32AeToPlaneMap = pSensor->u32ShutterGainMap;
    if (u32AeToPlaneMap == 0)
        u32AeToPlaneMap = _DRV_SENSOR_IfGetDefMap(pSensor->interface_attr.attr_mipi.mipi_hdr_mode);
    else if (u32AeToPlaneMap == 0xffffffff)
        u32AeToPlaneMap = 0;

    HAL_SENSOR_GetDevIdBySnrPadId(nSNRPadID, &u8Dev);

    for (u8Idx = 0; u8Idx < SENSOR_IF_DEV_PER_GROUP; u8Idx++)
    {
        DRV_SENSOR_IfDev2SnrPadId(u8Dev >> 2, u8Dev + u8Idx, &u8SrPad, &u8Plane);
        if (u8Plane < SENSOR_IF_PLANE_NUM)
        {
            u32Table |= ((u32AeToPlaneMap >> (u8Plane * 4)) & 0xf) << (u8Idx * 4);
            u32Table |= ((u32AeToPlaneMap >> (u8Plane * 4 + 16)) & 0xf) << (u8Idx * 4 + 16);
        }
    }

    return u32Table;
}

MI_S32 DRV_SENSOR_IfRelease(MI_U32 nSNRPadID)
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

MI_U32 DRV_SENSOR_IfTryShutter(MI_U32 nChn, MI_U32 us)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlane;
    MI_U8 nSNRPadID;
    MI_U8 nPlaneMode;
    MI_U32 nActualShutter = us;
    MI_U8 nDevID = nChn;

    if (DRV_SENSOR_IfDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane) != 0)
        return us;

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        pSensor = _DRV_SENSOR_IfGetPlaneHandle(nSNRPadID, nPlane);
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

MI_S32 DRV_SENSOR_IfSetUs(MI_U32 nChn, MI_U32 us)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlane;
    MI_U8 nSNRPadID;
    MI_U8 nPlaneMode;
    MI_U8 nDevID = nChn;

    DRV_SENSOR_IfDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    SNR_PAD_CHECK(nSNRPadID);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        pSensor = _DRV_SENSOR_IfGetPlaneHandle(nSNRPadID, nPlane);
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

MI_S32 DRV_SENSOR_IfGetUs(MI_U32 nChn, MI_U32 *us)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlane;
    MI_U8 nSNRPadID;
    MI_U8 nPlaneMode;
    MI_U32 nUs = 0;
    MI_U8 nDevID = nChn;

    DRV_SENSOR_IfDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    SNR_PAD_CHECK(nSNRPadID);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
        pSensor = _DRV_SENSOR_IfGetPlaneHandle(nSNRPadID, nPlane);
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

MI_S32 DRV_SENSOR_IfSetGain(MI_U32 nChn, MI_U32 gain)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlane;
    MI_U8 nSNRPadID;
    MI_U8 nPlaneMode;
    MI_U8 nDevID = nChn;

    DRV_SENSOR_IfDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    SNR_PAD_CHECK(nSNRPadID);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        pSensor = _DRV_SENSOR_IfGetPlaneHandle(nSNRPadID, nPlane);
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

MI_U32 DRV_SENSOR_IfTryGain(MI_U32 nChn, MI_U32 gain)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlane;
    MI_U8 nSNRPadID;
    MI_U8 nPlaneMode;
    MI_U32 nActualGain = gain;
    MI_U8 nDevID = nChn;

    if (DRV_SENSOR_IfDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane) != 0)
        return gain;

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        pSensor = _DRV_SENSOR_IfGetPlaneHandle(nSNRPadID, nPlane);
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

MI_S32 DRV_SENSOR_IfGetGain(MI_U32 nChn, MI_U32 *gain)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlane;
    MI_U8 nSNRPadID;
    MI_U8 nPlaneMode;
    MI_U32 nGain = 1024;
    MI_U8 nDevID = nChn;

    DRV_SENSOR_IfDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    SNR_PAD_CHECK(nSNRPadID);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
        pSensor = _DRV_SENSOR_IfGetPlaneHandle(nSNRPadID, nPlane);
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

MI_S32 DRV_SENSOR_IfSetISPConverStatus(MI_U32 nChn, MI_BOOL bStable)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlane;
    MI_U8 nSNRPadID;
    MI_U8 nPlaneMode;
    MI_U8 nDevID = nChn;

    DRV_SENSOR_IfDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    SNR_PAD_CHECK(nSNRPadID);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
    {
        pSensor = _DRV_SENSOR_IfGetPlaneHandle(nSNRPadID, nPlane);
        if (pSensor && pSensor->pCus_sensor_SetISPConverStatus)
        {
            CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            if (pSensor->pCus_sensor_SetISPConverStatus(pSensor, bStable) != 0)
            {
                CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                SNR_LOG(SNR_LOG_ERR, "[%s] sensor set ISP Convergence Status!\n", __FUNCTION__);
                return -1;
            }
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor && pSensor->pCus_sensor_SetISPConverStatus)
        {
            CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            if (pSensor->pCus_sensor_SetISPConverStatus(pSensor, bStable) != 0)
            {
                CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                SNR_LOG(SNR_LOG_ERR, "[%s] sensor set ISP Convergence Status!\n", __FUNCTION__);
                return -1;
            }
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        }
    }

    return 0;
}

MI_S32 DRV_SENSOR_IfSetOrien(MI_U32 nSNRPadID, MS_BOOL bMirror, MS_BOOL bFlip)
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

MI_S32 DRV_SENSOR_IfGetOrien(MI_U32 nSNRPadID, MS_BOOL *bMirror, MS_BOOL *bFlip)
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

MI_S32 DRV_SENSOR_IfUpdateAiBnrLimitFPS(MI_U32 nSNRPadID, MI_U32 u32AiFpsLimit)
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
                pSensor->nAiBnrFpsLimit = u32AiFpsLimit;
        }
    }
    else
    {
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
        if (pSensor)
            pSensor->nAiBnrFpsLimit = u32AiFpsLimit;
    }

    return 0;
}

MI_S32 DRV_SENSOR_IfSetFPS(MI_U32 nSNRPadID, MI_U32 fps)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlaneMode;
    MI_U8 nPlane;
    MI_U8 hdOffset;

    SNR_PAD_CHECK(nSNRPadID);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    for (nPlane = 1; nPlane < SENSOR_IF_HANDLE_NUM; nPlane++)
    {
        hdOffset = nPlaneMode ? nPlane : 0;
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[hdOffset];
        if (pSensor && pSensor->pCus_sensor_SetFPS)
        {
            u32 pad;

            CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            if (g_astDrvSensorCtx[nSNRPadID].fpsChanging)
            {
                CamOsPrintf("pad:%d no need change\n", nSNRPadID);
                CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                return 0;
            }

            for (pad = 0; pad < SENSOR_IF_SNRPAD_NUM; pad++)
            {
                if (pSensor->fpsSyncPad & (1 << pad))
                    g_astDrvSensorCtx[pad].fpsChanging = 1;
            }

            if (pSensor->pCus_sensor_SetFPS(pSensor, fps) != 0)
            {
                for (pad = 0; pad < SENSOR_IF_SNRPAD_NUM; pad++)
                {
                    if (pSensor->fpsSyncPad & (1 << pad))
                        g_astDrvSensorCtx[pad].fpsChanging = 0;
                }
                CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                SNR_LOG(SNR_LOG_ERR, "[%s] sensor set fps error!\n", __FUNCTION__);
                return -1;
            }
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        }

        if (!nPlaneMode)
            break;
    }

    return 0;
}

MI_S32 DRV_SENSOR_IfGetFPS(MI_U32 nSNRPadID, MI_U32 *fps)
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

MI_S32 DRV_SENSOR_IfSwitchId(MI_U32 nSNRPadID, MI_U32 SensorId)
{
    return 0;
}

MI_S32 DRV_SENSOR_IfAeNotify(MI_U32 nChn, SensorNotifyType_e eStage)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlane;
    MI_U8 nSNRPadID;
    MI_U8 nPlaneMode;
    MI_U8 nDevID = nChn;

    DRV_SENSOR_IfDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    SNR_PAD_CHECK(nSNRPadID);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
        pSensor = _DRV_SENSOR_IfGetPlaneHandle(nSNRPadID, nPlane);
    else
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];

    if (pSensor && pSensor->pCus_sensor_AEStatusNotify)
    {
        CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        if (g_astDrvSensorCtx[nSNRPadID].uDenyNotify)
        {
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            return -1;
        }

        if (pSensor->pCus_sensor_AEStatusNotify(pSensor, nSNRPadID, (CUS_CAMSENSOR_AE_STATUS_NOTIFY)eStage) < 0)
        {
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            SNR_LOG(SNR_LOG_ERR, "[%s] set ae status notify error!\n", __FUNCTION__);
            return -1;
        }

        if ((pSensor->fpsSyncPad & (1 << nSNRPadID)) && eStage == E_SENSOR_FRAME_ACTIVE && g_astDrvSensorCtx[nSNRPadID].fpsChanging)
        {
            if (nSNRPadID == 0)
            {
                u32 curFps;

                DRV_SENSOR_IfGetFPS(nSNRPadID, &curFps);
                DRV_SENSOR_MulSnrRTConfigPwm(nSNRPadID, curFps);
                g_astDrvSensorCtx[nSNRPadID].fpsChanging = 2;
                CamOsPrintf("pwm changed:%d\n", curFps);
            }
            else if (g_astDrvSensorCtx[0].fpsChanging == 2)
            {
                u32 pad;

                for (pad = 0; pad < SENSOR_IF_SNRPAD_NUM; pad++)
                {
                    if (pSensor->fpsSyncPad & (1 << pad))
                        g_astDrvSensorCtx[pad].fpsChanging = 0;
                }
            }
        }
        CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
    }

    return 0;
}

MI_S32 DRV_SENSOR_IfGetCurSwitchId(MI_U32 nSNRPadID, MI_U32 *pu32SensorId)
{
    return 0;
}

MI_S32 DRV_SENSOR_IfSetRes(MI_U32 nSNRPadID, MI_U32 res_idx)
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

MI_S32 DRV_SENSOR_IfQueryResCount(MI_U32 nSNRPadID, MI_U32 *count)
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

MI_S32 DRV_SENSOR_IfGetRes(MI_U32 nSNRPadID, MI_U32 res_idx, MI_SNR_Res_t *res)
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

MI_S32 DRV_SENSOR_IfGetCurRes(MI_U32 nSNRPadID, MI_U8 *cur_idx, MI_SNR_Res_t *res)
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

MI_S32 DRV_SENSOR_IfCustFunction(MI_U32 nSNRPadID, MI_U32 nCmdID, void *pParam)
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

MI_S32 DRV_SENSOR_IfGetAnadecSrcAttr(MI_U32 nSNRPadID, MI_U32 nPlaneID, MI_SNR_Anadec_SrcAttr_t *psrcAttr)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlaneMode;
    CUS_SNR_Anadec_SrcAttr_t stBt656SrcType;

    CamOsMemset(&stBt656SrcType, 0, sizeof(CUS_SNR_Anadec_SrcAttr_t));

    SNR_PAD_CHECK(nSNRPadID);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
        pSensor = _DRV_SENSOR_IfGetPlaneHandle(nSNRPadID, nPlaneID);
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

MI_S32 DRV_SENSOR_IfSetAnadecSrcAttr(MI_U32 nSNRPadID, MI_U32 nPlaneID, MI_SNR_Anadec_SrcAttr_t *psrcAttr)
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
        pSensor = _DRV_SENSOR_IfGetPlaneHandle(nSNRPadID, nPlaneID);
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

s32 DRV_SENSOR_IfRegBankAddrMap(void)
{
    return HAL_SENSOR_RegBankAddrMap();
}

void DRV_SENSOR_IfInitRxPadAttr(void)
{
    u8 uBusType;
    u32 nPadModeID, nSnrCnt, proval;
    char acBufName[32];
    char strBusType[6][8] = {"paral", "mipi", "bt601", "bt656", "bt1120", "lvds"};

    for (nPadModeID = 0; nPadModeID < E_SNR_PAD_MODE_MAX; nPadModeID++)
    {
        if (DRV_SENSOR_OfPropertyReadU32(g_snrPadModeAttr[nPadModeID].nPadConfigName, &proval) == 0)
            g_snrPadModeAttr[nPadModeID].nPadConfigMode = proval;
        else
            CamOsPrintf("%s: no value!!\n", g_snrPadModeAttr[nPadModeID].nPadConfigName);
    }

    for (nSnrCnt = 0; nSnrCnt < SENSOR_IF_PHYPAD_NUM; nSnrCnt++)
    {
        CamOsSprintf(acBufName, "snr_sr%d_mclk_37p125", nSnrCnt);
        if (DRV_SENSOR_OfPropertyReadU32(acBufName, &proval) == 0)
            SnrMclkSupport37125[nSnrCnt] = proval;
    }

    for (nSnrCnt = 0; nSnrCnt < SENSOR_IF_PHYPAD_NUM; nSnrCnt++)
    {
        CamOsSprintf(acBufName, "snr_sr%d_rst_gpio", nSnrCnt);
        if (DRV_SENSOR_OfPropertyReadU32(acBufName, &proval) == 0)
        {
            SnrRstGpio[nSnrCnt] = proval;
            CamOsPrintf("%s = %d\n", acBufName, proval);
        }
        else
            SnrRstGpio[nSnrCnt] = -1;
    }

    for (nSnrCnt = 0; nSnrCnt < SENSOR_IF_PHYPAD_NUM; nSnrCnt++)
    {
        CamOsSprintf(acBufName, "snr_sr%d_pdn_gpio", nSnrCnt);
        if (DRV_SENSOR_OfPropertyReadU32(acBufName, &proval) == 0)
        {
            SnrPdnGpio[nSnrCnt] = proval;
            CamOsPrintf("%s = %d\n", acBufName, proval);
        }
        else
            SnrPdnGpio[nSnrCnt] = -1;
    }

    for (nSnrCnt = 0; nSnrCnt < SENSOR_IF_PHYPAD_NUM; nSnrCnt++)
    {
        CamOsSprintf(acBufName, "snr_sr%d_rst_pol", nSnrCnt);
        if (DRV_SENSOR_OfPropertyReadU32(acBufName, &proval) == 0)
        {
            SnrRstPol[nSnrCnt] = proval;
            CamOsPrintf("%s = %d\n", acBufName, proval);
        }
        else
            SnrRstPol[nSnrCnt] = 0;
    }

    for (nSnrCnt = 0; nSnrCnt < SENSOR_IF_PHYPAD_NUM; nSnrCnt++)
    {
        CamOsSprintf(acBufName, "snr_sr%d_pdn_pol", nSnrCnt);
        if (DRV_SENSOR_OfPropertyReadU32(acBufName, &proval) == 0)
        {
            SnrPdnPol[nSnrCnt] = proval;
            CamOsPrintf("%s = %d\n", acBufName, proval);
        }
        else
            SnrPdnPol[nSnrCnt] = 0;
    }

    for (nSnrCnt = 0; nSnrCnt < SENSOR_IF_PHYPAD_NUM; nSnrCnt++)
    {
        CamOsSprintf(acBufName, "snr%d_par_msb_shift", nSnrCnt);
        if (DRV_SENSOR_OfPropertyReadU32(acBufName, &proval) == 0)
            HAL_SENSOR_SetParaPinMSBShift(nSnrCnt, (u8)proval);
    }

    for (uBusType = 0; uBusType < CUS_SENIF_BUS_MAX; uBusType++)
    {
        for (nSnrCnt = 0; nSnrCnt < SENSOR_IF_SNRPAD_NUM; nSnrCnt++)
        {
            CamOsSnprintf(acBufName, sizeof(acBufName), "snr%d_%s_i2c", nSnrCnt, strBusType[uBusType]);
            if (DRV_SENSOR_OfPropertyReadU32(acBufName, &proval) == 0)
                HAL_SENSOR_SetI2CMaster(nSnrCnt, uBusType, proval, 4);
        }
    }
}

MI_S32 DRV_SENSOR_IfInitCommon(void)
{
    MI_U32 u32SnrPadId, clkCnt;

    DRV_SENSORIF_WorkThreadWqInit(&g_stSensorIfWorkPool, 95, "SensorIfThreadWq");

    for (clkCnt = 0; clkCnt < E_SNR_CLK_TYPE_MAX; clkCnt++)
        DRV_SENSOR_ClkInit(clkCnt);

    for (u32SnrPadId = 0; u32SnrPadId < SENSOR_IF_SNRPAD_NUM; u32SnrPadId++)
        CamOsMutexInit(&g_astDrvSensorCtx[u32SnrPadId].mutex);

    SENSORIF_LOG_SetEn(1, 0);
    SENSORIF_LOG_SetEn(8, 0);
    DRV_SENSOR_UserSnrMemAlloc();

    return 0;
}

MI_S32 DRV_SENSOR_IfDeinitCommon(void)
{
    MI_U32 u32SnrPadId;

    DRV_SENSORIF_WorkThreadWqDeinit(&g_stSensorIfWorkPool);

    for (u32SnrPadId = 0; u32SnrPadId < SENSOR_IF_SNRPAD_NUM; u32SnrPadId++)
        CamOsMutexDestroy(&g_astDrvSensorCtx[u32SnrPadId].mutex);

    DRV_SENSOR_ClkDeInit();
    DRV_SENSOR_UserSnrMemFree();
    HAL_SENSOR_RegBankAddrUnmap();

    return 0;
}

MI_S32 DRV_SENSOR_IfI2cRead(MI_U32 eSNRPADId, SensorI2cParam_t *pParam)
{
    MI_U16 u16Data = 0;
    i2c_handle_t tHnd;
    app_i2c_cfg tCfg;
    MI_S32 nRet;

    SNR_PAD_CHECK(eSNRPADId);

    CamOsMemset(&tHnd, 0, sizeof(tHnd));
    CamOsMemset(&tCfg, 0, sizeof(tCfg));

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

    tHnd.pdata = g_astDrvSensorCtx[eSNRPADId].pSensorHandle[0] ? g_astDrvSensorCtx[eSNRPADId].pSensorHandle[0] : g_astDrvSensorCtx[eSNRPADId].pSensorHandle[1];
    if (!tHnd.pdata)
        return -1;

    DRV_SENSOR_I2CAttach(eSNRPADId, &tHnd);
    tHnd.i2c_open(&tHnd, &tCfg);
    nRet = tHnd.i2c_rx(&tHnd, &tCfg, pParam->u32Reg, &u16Data);
    tHnd.i2c_close(&tHnd);
    pParam->u32Data = u16Data;

    return nRet;
}

MI_S32 DRV_SENSOR_IfI2cWrite(MI_U32 eSNRPADId, const SensorI2cParam_t *pParam)
{
    i2c_handle_t tHnd;
    app_i2c_cfg tCfg;
    MI_S32 nRet;

    SNR_PAD_CHECK(eSNRPADId);

    CamOsMemset(&tHnd, 0, sizeof(tHnd));
    CamOsMemset(&tCfg, 0, sizeof(tCfg));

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

    tHnd.pdata = g_astDrvSensorCtx[eSNRPADId].pSensorHandle[0] ? g_astDrvSensorCtx[eSNRPADId].pSensorHandle[0] : g_astDrvSensorCtx[eSNRPADId].pSensorHandle[1];
    if (!tHnd.pdata)
        return -1;

    DRV_SENSOR_I2CAttach(eSNRPADId, &tHnd);
    tHnd.i2c_open(&tHnd, &tCfg);
    nRet = tHnd.i2c_tx(&tHnd, &tCfg, pParam->u32Reg, pParam->u32Data);
    tHnd.i2c_close(&tHnd);

    return nRet;
}

s32 DRV_SENSOR_SetEarlyInitSetting(u32 nSNRPadID, EarlyInitSensorInfo_t *tEarlyInfo)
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
                else if (nPlane == 2)
                {
                    if (pSensor->pCus_sensor_SetAEGain)
                        pSensor->pCus_sensor_SetAEGain(pSensor, tEarlyInfo->u32GainMedX1024);
                    if (pSensor->pCus_sensor_SetAEUSecs)
                        pSensor->pCus_sensor_SetAEUSecs(pSensor, tEarlyInfo->u32ShutterMedUs);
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

MI_S32 DRV_SENSOR_IfEarlyInitSync(MI_U32 nSNRPadID)
{
    SNR_PAD_CHECK(nSNRPadID);

    if (SENSORIF_EARLYINIT_IsEarlyInitEnabled(nSNRPadID))
    {
        EarlyInitSensorInfo_t tEarlyInfo;

        SENSORIF_EARLYINIT_GetEarlyInitInfo(nSNRPadID, &tEarlyInfo);
        if (tEarlyInfo.u8HdrMode)
            DRV_SENSOR_IfSetPlaneMode(nSNRPadID, 1);
        DRV_SENSOR_SetEarlyInitSetting(nSNRPadID, &tEarlyInfo);
    }

    return 0;
}

MI_S32 DRV_SENSOR_IfShowInfo(void *m)
{
    MI_U8 u8GroupID = 0;
    MI_U8 u8PlaneID = 0;
    MI_U8 nPlaneMode = 0;
    MI_U8 nMaxPlaneNum;
    const char *strEarlyinitBus[6] = {"PARALLEL0", "MIPI0", "BT601", "BT656", "BT1120", "UNK"};
    const char *strEPixFmt[6] = {"8", "10", "12", "14", "16", "UNK"};
    const char *strEPixBId[5] = {"RG", "GR", "BG", "GB", "UNK"};
    MI_U32 nVal, nSNRPadID, n;
    EarlyInitSensorInfo_t tEarlyInfo;

    for (nSNRPadID = 0; nSNRPadID < SENSOR_IF_SNRPAD_NUM; nSNRPadID++)
    {
        CamProcSeqPrintf(m, "== SENSOR PAD %d ==\n", nSNRPadID);
        DRV_SENSOR_IfSnrPad2GroupId(nSNRPadID, &u8GroupID, &u8PlaneID);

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
                             SENSORIF_EARLYINIT_IsEarlyInitEnabled(nSNRPadID), strEarlyinitBus[tEarlyInfo.eIfBusType], tEarlyInfo.u8ResId, tEarlyInfo.u8HdrMode,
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
            CamProcSeqPrintf(m, "\tBayer        :\t%s PixelDepth:%s Lane:%d\n", strEPixBId[tEarlyInfo.eBayerID], strEPixFmt[tEarlyInfo.ePixelDepth], tEarlyInfo.u8NumLanes);
            CamProcSeqPrintf(m, "---------------------------\n");
        }
        else
            CamProcSeqPrintf(m, "EarlyInit:\tEnable=0\n");

        nVal = 0;
        DRV_SENSOR_IfGetFPS(nSNRPadID, &nVal);
        CamProcSeqPrintf(m, "Fps x1000:\t%d\n", nVal);
        DRV_SENSOR_IfGetPlaneMode(nSNRPadID, &nPlaneMode);
        nMaxPlaneNum = nPlaneMode ? 3 : 1;

        for (n = 0; n < nMaxPlaneNum; n++)
        {
            MI_SNR_PlaneInfo_t tInfo;

            if (DRV_SENSOR_IfGetPlaneInfo(nSNRPadID, n, &tInfo) == 0)
            {
                if (tInfo.ePixPrecision > E_MI_SYS_DATA_PRECISION_MAX)
                    tInfo.ePixPrecision = E_MI_SYS_DATA_PRECISION_MAX;

                CamProcSeqPrintf(m, "\t== Plane %d ==\n", n);
                CamProcSeqPrintf(m, "\tName         :\t%s\n", tInfo.s8SensorName);
                CamProcSeqPrintf(m, "\tSensor output:\tX=%d, Y=%d, W=%d, H=%d\n", tInfo.stCapRect.u16X, tInfo.stCapRect.u16Y, tInfo.stCapRect.u16Width, tInfo.stCapRect.u16Height);
                CamProcSeqPrintf(m, "\tShutter      :\t%d us\n", tInfo.u32ShutterUs);
                CamProcSeqPrintf(m, "\tGain         :\t%d\n", tInfo.u32SensorGainX1024);
                CamProcSeqPrintf(m, "\tVc num       :\t%d\n", tInfo.eHdrSrc);

                {
                    MI_U8 u8PlaneId;
                    MI_U8 u8SrPad = 0;
                    MI_U32 u32Dev = 0;
                    MI_U32 u32GroupId;

                    u32GroupId = DRV_SENSOR_IfGetDevIdBySnrPadId(nSNRPadID) >> 2;
                    for (u32Dev = 0; u32Dev < SENSOR_IF_DEV_PER_GROUP; u32Dev++)
                    {
                        DRV_SENSOR_IfDev2SnrPadId(u32GroupId, u32Dev, &u8SrPad, &u8PlaneId);
                        if (u8PlaneId == n)
                        {
                            SensorPlaneInfo_t tSrInfo;

                            u32Dev += u32GroupId << 2;
                            CamOsMemset(&tSrInfo, 0, sizeof(tSrInfo));
                            DRV_SENSOR_IfGetPlaneInfoByChn(u32Dev, &tSrInfo);
                            CamProcSeqPrintf(m, "\tDev          :\t%d\n", u32Dev);
                            CamProcSeqPrintf(m, "\tShutter range:\t%d,%d us\n", tSrInfo.u32AEShutter_min / 1000, tSrInfo.u32AEShutter_max / 1000);
                            CamProcSeqPrintf(m, "\tGain range   :\t%d,%d\n", tSrInfo.u32AEGain_min, tSrInfo.u32AEGain_max);
                            break;
                        }
                    }
                }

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
                    CamProcSeqPrintf(m, "\tPixPrecision :\t%s bit (%d)\n", strEPixFmt[tInfo.ePixPrecision], tInfo.ePixPrecision);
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

MI_S32 DRV_SENSOR_IfGetSnrInfo(MI_U32 eSNRPADId, MI_SNR_INTERNAL_Info_t *pstSnrInfo)
{
    SensorInfo_t tInfo;
    MI_SNR_Res_t res;
    cus_camsensor_res *nRes = NULL;
    MI_U8 nPlaneMode;
    MI_U8 nPlane;
    ss_cus_sensor *pSensor;
    MI_U32 u32fps = 0;
    MI_U32 u32CurIdx = 0;

    SNR_PAD_CHECK(eSNRPADId);

    nPlaneMode = g_astDrvSensorCtx[eSNRPADId].nPlaneMode;
    CamOsMemset(&tInfo, 0, sizeof(tInfo));
    CamOsMemset(&res, 0, sizeof(res));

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

    if (DRV_SENSOR_IfGetFPS(eSNRPADId, &u32fps) != 0)
        return -1;

    if (nRes)
    {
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

    SNR_LOG(SNR_LOG_ERR, "[%s][%d] nRes is NULL pointer, error!\n", __FUNCTION__, 4232);

    return -1;
}

void DRV_SENSOR_IfDev2SnrPadCtxInit(void)
{
    u32 i, j;

    for (i = 0; i < SENSOR_IF_PHYPAD_NUM; i++)
    {
        g_astDrvSnrVifDev2SnrPadMap[i].snr_pad = 0xff;
        for (j = 0; j < SENSOR_IF_DEV_PER_GROUP; j++)
            g_astDrvSnrVifDev2SnrPadMap[i].plane_id[j] = 0xff;
    }

    g_astDrvSnrVifDev2SnrPadMap[0].snr_pad = 0;
    g_astDrvSnrVifDev2SnrPadMap[1].snr_pad = 2;
    g_astDrvSnrVifDev2SnrPadMap[2].snr_pad = 1;
}

int DRV_SENSOR_IfSetDev2SnrPadMap(u8 nVifGroup, u8 nVifDev, u8 nSnrPad, u8 nPlaneId)
{
    u32 nVifSubDev = nVifDev % SENSOR_IF_DEV_PER_GROUP;

    if (nVifGroup >= SENSOR_IF_PHYPAD_NUM)
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] pad %d has no VIF group\n", __FUNCTION__, nSnrPad);
        return -1;
    }

    g_astDrvSnrVifDev2SnrPadMap[nVifGroup].snr_pad = nSnrPad;
    g_astDrvSnrVifDev2SnrPadMap[nVifGroup].plane_id[nVifSubDev] = nPlaneId;

    return 0;
}

int DRV_SENSOR_IfDev2SnrPadId(u8 nVifGroup, u8 nVifDev, u8 *nSnrPad, u8 *nPlaneId)
{
    u32 ret = 0;
    u32 nVifSubDev = nVifDev % SENSOR_IF_DEV_PER_GROUP;

    if (nVifGroup < SENSOR_IF_PHYPAD_NUM && g_astDrvSnrVifDev2SnrPadMap[nVifGroup].snr_pad < SENSOR_IF_SNRPAD_NUM)
    {
        *nSnrPad = g_astDrvSnrVifDev2SnrPadMap[nVifGroup].snr_pad;
        *nPlaneId = g_astDrvSnrVifDev2SnrPadMap[nVifGroup].plane_id[nVifSubDev];
    }
    else
    {
        *nSnrPad = 0xff;
        *nPlaneId = 0xff;
        ret = -2;
    }

    return ret;
}

u32 DRV_SENSOR_IfGetDevIdBySnrPadId(u32 nSNRPadID)
{
    u32 nVIFDev = 0;

    HAL_SENSOR_GetDevIdBySnrPadId(nSNRPadID, &nVIFDev);

    return nVIFDev;
}

u32 DRV_SENSOR_IfGetGroupIdBySnrPadId(u32 nSNRPadID)
{
    u32 nVIFGroup = 0xff;

    HAL_SENSOR_GetGroupIdBySnrPadId(nSNRPadID, &nVIFGroup);

    return nVIFGroup;
}

s32 DRV_SENSOR_IfSetGroupIdBySnrPadId(u32 u8SNRPadID, u32 nVIFGroup)
{
    return HAL_SENSOR_SetGroupIdBySnrPadId(u8SNRPadID, nVIFGroup);
}

int DRV_SENSOR_IfSnrPad2GroupId(u8 u8SNRPadID, u8 *u8GroupID, u8 *u8PlaneID)
{
    *u8GroupID = DRV_SENSOR_IfGetGroupIdBySnrPadId(u8SNRPadID);

    return *u8GroupID < SENSOR_IF_PHYPAD_NUM ? 0 : -1;
}

s32 DRV_SENSOR_IfSetPhyPadBySnrId(u32 snr_id, u32 phy_pad)
{
    CUS_SENIF_BUS eBusIf;
    s32 i2cBus;

    if (snr_id >= SENSOR_IF_SNRPAD_NUM || phy_pad >= SENSOR_IF_PHYPAD_NUM)
        return -1;

    g_astDrvSensorCtx[snr_id].phy_pad = phy_pad;

    for (eBusIf = CUS_SENIF_BUS_PARL; eBusIf < CUS_SENIF_BUS_MAX; eBusIf++)
    {
        i2cBus = HAL_SENSOR_GetI2CMaster(phy_pad, eBusIf, 0);
        HAL_SENSOR_SetI2CMaster(snr_id, eBusIf, i2cBus, 0);
    }

    return 0;
}

static void _DRV_SENSOR_IfFrameEndProc(void *pData)
{
    u32 chnID = *(u32 *)pData;

    DRV_SENSOR_IfAeNotify(chnID, E_SENSOR_FRAME_INACTIVE);
}

void DRV_SENSOR_IfFrameEndNotify(u32 ch)
{
    DRV_SENSORIF_WorkThreadWqAdd(&g_stSensorIfWorkPool, _DRV_SENSOR_IfFrameEndProc, &ch, sizeof(ch));
}

void DRV_SENSOR_IfFrameStartNotify(MI_U32 ch, void *pData)
{
    DrvSnrVifVsInfo_t *pCfg = pData;

    CamOsMemset(pCfg, 0, sizeof(DrvSnrVifVsInfo_t));
}

MI_S32 DRV_SENSOR_IfSetAwbGain(u32 chn, u32 rgain, u32 ggain, u32 bgain, u8 *reverse)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlane;
    MI_U8 nSNRPadID;
    MI_U8 nPlaneMode;
    MI_U8 nDevID = chn;
    int nRet = 0;

    DRV_SENSOR_IfDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    SNR_PAD_CHECK(nSNRPadID);

    if (!reverse)
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] sensor reverse pointer is null!\n", __FUNCTION__);
        return -1;
    }

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
        pSensor = _DRV_SENSOR_IfGetPlaneHandle(nSNRPadID, nPlane);
    else
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];

    if (!pSensor)
        return -1;
    if (!pSensor->pCus_sensor_SetAwbGain)
        return -2;

    CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
    if (pSensor->pCus_sensor_SetAwbGain(pSensor, rgain, ggain, bgain, reverse) != 0)
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] sensor set awb gain error!\n", __FUNCTION__);
        nRet = -1;
    }
    CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);

    return nRet;
}

MI_S32 DRV_SENSOR_IfSetAwbGainRatio(u32 chn, u32 rgainRatio, u32 ggainRatio, u32 bgainRatio)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlane;
    MI_U8 nSNRPadID;
    MI_U8 nPlaneMode;
    MI_U8 nDevID = chn;
    int nRet = 0;

    DRV_SENSOR_IfDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    SNR_PAD_CHECK(nSNRPadID);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
        pSensor = _DRV_SENSOR_IfGetPlaneHandle(nSNRPadID, nPlane);
    else
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];

    if (!pSensor || !pSensor->pCus_sensor_SetAwbGainRatio)
        return -1;

    CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
    if (pSensor->pCus_sensor_SetAwbGainRatio(pSensor, rgainRatio, ggainRatio, bgainRatio) != 0)
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] sensor set awb gain Ratio error!\n", __FUNCTION__);
        nRet = -1;
    }
    CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);

    return nRet;
}

ss_cus_vcm g_astVcmHandle[SENSOR_IF_SNRPAD_NUM];

i2c_handle_t g_astVcmI2cHandle[SENSOR_IF_SNRPAD_NUM];

VcmIfAPI g_astVcmIfApi[SENSOR_IF_SNRPAD_NUM];

MI_S32 DRV_SENSOR_IfRegisterVcmDriver(MI_U32 nSNRPadID, VcmInitHandle pfnVcmInitHandle)
{
    ss_cus_vcm *pVcm;
    ss_cus_sensor *pSensor;

    SNR_PAD_CHECK(nSNRPadID);

    if (g_astDrvSensorCtx[nSNRPadID].pVcmHandle)
    {
        SNR_LOG(SNR_LOG_ERR, "[Err] vcm handle registered!\n");
        goto REGISTER_PLANE_DRV_ERR;
    }

    g_astDrvSensorCtx[nSNRPadID].VcmInitCallback = pfnVcmInitHandle;
    pVcm = &g_astVcmHandle[nSNRPadID];
    CamOsMemset(pVcm, 0, sizeof(ss_cus_vcm));
    CamOsMemset(&g_astVcmI2cHandle[nSNRPadID], 0, sizeof(i2c_handle_t));

    pVcm->i2c_bus = &g_astVcmI2cHandle[nSNRPadID];
    pVcm->vcm_if_api = &g_astVcmIfApi[nSNRPadID];
    g_astDrvSensorCtx[nSNRPadID].VcmInitCallback(pVcm);
    g_astDrvSensorCtx[nSNRPadID].pVcmHandle = pVcm;
    pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];
    pVcm->i2c_bus->pdata = pSensor;

    DRV_SENSOR_I2CAttach(nSNRPadID, pVcm->i2c_bus);

    return 0;

REGISTER_PLANE_DRV_ERR:
    return -1;
}

MI_S32 DRV_SENSOR_IfReleaseVcmDriver(MI_U32 nSNRPadID)
{
    return 0;
}

MI_S32 DRV_SENSOR_IfVcmSetPos(MI_U32 nChn, MI_U32 pos)
{
    ss_cus_vcm *pVcm;
    MI_U8 nPlane;
    MI_U8 nSNRPadID;
    MI_U8 nDevID = nChn;

    DRV_SENSOR_IfDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    SNR_PAD_CHECK(nSNRPadID);

    pVcm = g_astDrvSensorCtx[nSNRPadID].pVcmHandle;
    if (pVcm && pVcm->pCus_vcm_SetPos)
    {
        if (pVcm->pCus_vcm_SetPos(pVcm, pos) != 0)
        {
            SNR_LOG(SNR_LOG_ERR, "Err] vcm set pos error!\n");
            return -1;
        }
    }

    return 0;
}

MI_S32 DRV_SENSOR_IfVcmGetCurPos(MI_U32 nChn, MI_U32 *cur_pos)
{
    ss_cus_vcm *pVcm;
    MI_U8 nPlane;
    MI_U8 nSNRPadID;
    MI_U8 nDevID = nChn;

    DRV_SENSOR_IfDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    SNR_PAD_CHECK(nSNRPadID);

    pVcm = g_astDrvSensorCtx[nSNRPadID].pVcmHandle;
    if (pVcm && pVcm->pCus_vcm_GetCurPos)
    {
        if (pVcm->pCus_vcm_GetCurPos(pVcm, cur_pos) != 0)
        {
            SNR_LOG(SNR_LOG_ERR, "[Err] vcm get pos error!\n");
            return -1;
        }
    }

    return 0;
}

MI_S32 DRV_SENSOR_IfVcmGetMinMaxPos(MI_U32 nChn, MI_U32 *min_pos, MI_U32 *max_pos)
{
    ss_cus_vcm *pVcm;
    MI_U8 nPlane;
    MI_U8 nSNRPadID;
    MI_U8 nDevID = nChn;

    DRV_SENSOR_IfDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    SNR_PAD_CHECK(nSNRPadID);

    pVcm = g_astDrvSensorCtx[nSNRPadID].pVcmHandle;
    if (pVcm && pVcm->pCus_vcm_GetMinMaxPos)
    {
        if (pVcm->pCus_vcm_GetMinMaxPos(pVcm, min_pos, max_pos) != 0)
        {
            SNR_LOG(SNR_LOG_ERR, "[Err] vcm get pos error!\n");
            return -1;
        }
    }

    return 0;
}

MI_S32 DRV_SENSOR_IfGetCsiRecvSize(MI_U32 nSNRPadID, MI_U32 *PixelCnt, MI_U32 *LineCnt, MI_BOOL clearEnable)
{
    DRV_CSI_GetRecvSize(nSNRPadID, PixelCnt, LineCnt, clearEnable);

    return 0;
}

MI_S32 DRV_SENSOR_IfGetHDRCompCurve(MI_U32 nChn, SensorCompCurveInfo_t *tCurveInfo)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlane, nSNRPadID, nHdOffset;
    MI_U32 nPlaneMode;
    CUS_SNR_COMP_CURVE_INFO_t tmpCurveInfo;
    MI_U8 nDevID = nChn;

    CamOsMemset(&tmpCurveInfo, 0, sizeof(CUS_SNR_COMP_CURVE_INFO_t));

    if (DRV_SENSOR_IfDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane) != 0)
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] get nSnrPadID failed, cur nSNRPadID%d !\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    SNR_PAD_CHECK(nSNRPadID);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    for (nPlane = 0; nPlane < SENSOR_IF_PLANE_NUM; nPlane++)
    {
        nHdOffset = nPlaneMode ? nPlane + 1 : 0;
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nHdOffset];
        if (pSensor && pSensor->pCus_sensor_GetCompCurveInfo)
        {
            CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            if (pSensor->pCus_sensor_GetCompCurveInfo(pSensor, &tmpCurveInfo) != 0)
            {
                CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                SNR_LOG(SNR_LOG_ERR, "[%s] sensorIF get HDR Compress Curve error!\n", __FUNCTION__);
                return -1;
            }
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        }

        if (!nPlaneMode)
            break;
    }

    CamOsMemcpy(tCurveInfo, &tmpCurveInfo, sizeof(CUS_SNR_COMP_CURVE_INFO_t));

    return 0;
}

MI_S32 DRV_SENSOR_IfGetHDRCompCurveTab(MI_U32 nChn, SensorCompCurveTab_t *tCurveTab)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlane, nSNRPadID;
    MI_U8 nDevID = nChn;
    MI_U8 nHdOffset;
    MI_U32 nPlaneMode;
    CUS_SNR_COMP_CURVE_TAB_t *tmpCurveTab;

    if (DRV_SENSOR_IfDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane) != 0)
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] get nSnrPadID failed, cur nSNRPadID%d !\n", __FUNCTION__, nSNRPadID);
        return -1;
    }

    SNR_PAD_CHECK(nSNRPadID);

    tmpCurveTab = CamOsMemAlloc(sizeof(CUS_SNR_COMP_CURVE_TAB_t));
    if (!tmpCurveTab)
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] temp Curve Table memory alloc FAIL!\n", __FUNCTION__);
        return -1;
    }
    CamOsMemset(tmpCurveTab, 0, sizeof(CUS_SNR_COMP_CURVE_TAB_t));

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    for (nPlane = 0; nPlane < SENSOR_IF_PLANE_NUM; nPlane++)
    {
        nHdOffset = nPlaneMode ? nPlane + 1 : 0;
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[nHdOffset];
        if (pSensor && pSensor->pCus_sensor_GetCompCurveTab)
        {
            CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            if (pSensor->pCus_sensor_GetCompCurveTab(pSensor, tmpCurveTab) != 0)
            {
                CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
                SNR_LOG(SNR_LOG_ERR, "[%s] sensorIF get HDR Compress Curve Table error!\n", __FUNCTION__);
                CamOsMemRelease(tmpCurveTab);
                return -1;
            }
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        }

        if (!nPlaneMode)
            break;
    }

    CamOsMemcpy(tCurveTab, tmpCurveTab, sizeof(CUS_SNR_COMP_CURVE_TAB_t));
    CamOsMemRelease(tmpCurveTab);

    return 0;
}

MI_S32 DRV_SENSOR_IfGetTempInfo(MI_U32 nChn, MI_U32 *pu32Temp)
{
    ss_cus_sensor *pSensor;
    MI_U8 nPlane;
    MI_U8 nSNRPadID;
    MI_U8 nPlaneMode;
    MI_U32 u32Temp = 20;
    MI_U8 nDevID = nChn;

    DRV_SENSOR_IfDev2SnrPadId(nDevID >> 2, nDevID, &nSNRPadID, &nPlane);

    SNR_PAD_CHECK(nSNRPadID);

    nPlaneMode = g_astDrvSensorCtx[nSNRPadID].nPlaneMode;
    if (nPlaneMode)
        pSensor = _DRV_SENSOR_IfGetPlaneHandle(nSNRPadID, nPlane);
    else
        pSensor = g_astDrvSensorCtx[nSNRPadID].pSensorHandle[0];

    if (pSensor && pSensor->pCus_sensor_GetTempInfo)
    {
        CamOsMutexLock(&g_astDrvSensorCtx[nSNRPadID].mutex);
        if (pSensor->pCus_sensor_GetTempInfo(pSensor, &u32Temp) != 0)
        {
            CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
            SNR_LOG(SNR_LOG_ERR, "[%s] sensor get shutter error!\n", __FUNCTION__);
            return -1;
        }
        CamOsMutexUnlock(&g_astDrvSensorCtx[nSNRPadID].mutex);
    }

    *pu32Temp = u32Temp;

    return 0;
}
