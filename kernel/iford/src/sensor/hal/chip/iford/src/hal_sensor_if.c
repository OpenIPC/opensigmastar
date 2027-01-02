#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "drv_gpio_io.h"
#include "sensor/drv_ss_cus_sensor.h"
#include "../../../../drv/inc/sensorif/sensorif_log.h"
#include "../../../pub/hal_csi_pub.h"
#include "../../../pub/hal_sensor_if_pub.h"
#include "../inc/hal_sensor_if.h"
#include "../inc/reg_block.h"
#include "../inc/reg_isp_vif.h"
#include "../inc/reg_padtop.h"

#define SNR_PAD_NUM     3
#define SNR_I2C_BUS_NUM 4
#define SNR_VCM_NUM     4
#define SNR_VIF_CH_SIZE 0x200

SnrPadConfig_t SnrPadModeAttr[E_SNR_PADMODE_MAX] = {
    {0, "snr_sr0_mipi_mode"}, {0, "snr_sr0_mipi_rst_mode"}, {0, "snr_sr0_mipi_pdn_mode"}, {0, "snr_sr0_mipi_mclk_mode"},
    {0, "snr_sr2_mipi_mode"}, {0, "snr_sr2_mipi_rst_mode"}, {0, "snr_sr2_mipi_pdn_mode"}, {0, "snr_sr2_mipi_mclk_mode"},
};

static SnrHandle_t SnrHandle[E_SNR_HANDLE_ID_MAX] = {
    {NULL, 0x1f207c00, 0x200}, {NULL, 0x1f207800, 0x200}, {NULL, 0x1f227400, 0x200}, {NULL, 0x1f203c00, 0x200}, {NULL, 0x1f261000, 0x800},
};

u32 g_au32DaulSnrBindSelect[2] = {0xff, 0};

DualSnrPwmConfig_t g_asDualSnrPWMConfig[E_SNR_DUALSNR_RT_PWM_MAX] = {
    {0, "snr_ds_rt_pwm_sync"},
    {0, "snr_ds_rt_pwm_pin"},
    {0, "snr_ds_rt_pwm_cycle"},
};

s32 SensorI2cMaster[6][SNR_PAD_NUM] = {
    {0, 1, 0},
    {-1, -1, -1},
    {0, 0, 0},
    {0, 0, 2},
    {0, 0, 2},
    {3, 0, 0},
};

u8 SensorI2cPadMux[SNR_I2C_BUS_NUM] = {0xf, 0xf, 0x1, 0xf};

u32 g_u8VcmI2cMaster[SNR_VCM_NUM] = {0, 2, 1, 3};

s32 SnrRstGpio[SNR_PAD_NUM] = {-1, -1, -1};

s32 SnrPdnGpio[SNR_PAD_NUM] = {-1, -1, -1};

u32 SensorI2cSpeed[SNR_I2C_BUS_NUM];

u32 SnrRstPol[SNR_PAD_NUM];

u32 SnrPdnPol[SNR_PAD_NUM];

u32 SnrParallelMsbShift[SNR_PAD_NUM];

u32 SnrMclkSupport37125[SNR_PAD_NUM];

static u8 HalSnrGetPadMode(u8 nModeId)
{
    return SnrPadModeAttr[nModeId].nPadConfigMode;
}

void *HalSnrGetHandle(SnrHandleId_e nHandleId)
{
    if (nHandleId < E_SNR_HANDLE_ID_MAX)
        return SnrHandle[nHandleId].nHandle;

    return NULL;
}

static void HalSnrSetMipiPad(u32 nGroup, u32 nMode)
{
    volatile reg_padtop *pstPadTopHandle = HalSnrGetHandle(E_SNR_HANDLE_PADTOP);

    switch (nGroup)
    {
        case 0:
            pstPadTopHandle->reg_sr0_mipi_mode = nMode;
            break;
        case 2:
            pstPadTopHandle->reg_sr0_mipi_mode = nMode;
            break;
        default:
            break;
    }
}

static void HalSnrSetPdnMode(u32 nSNRPadID, u8 nMode)
{
    volatile reg_padtop *pstPadTopHandle = HalSnrGetHandle(E_SNR_HANDLE_PADTOP);

    switch (nSNRPadID)
    {
        case 0:
            pstPadTopHandle->reg_sr00_pdn_mode = nMode;
            break;
        case 2:
            pstPadTopHandle->reg_sr01_pdn_mode = nMode;
            break;
        default:
            break;
    }
}

static void HalSnrSetRstMode(u32 nSNRPadID, u8 nMode)
{
    volatile reg_padtop *pstPadTopHandle = HalSnrGetHandle(E_SNR_HANDLE_PADTOP);

    switch (nSNRPadID)
    {
        case 0:
            pstPadTopHandle->reg_sr00_rst_mode = nMode;
            break;
        case 2:
            pstPadTopHandle->reg_sr01_rst_mode = nMode;
            break;
        default:
            break;
    }
}

static void HalSnrSetMclkMode(u32 nSNRPadID, u8 nMode)
{
    volatile reg_padtop *pstPadTopHandle = HalSnrGetHandle(E_SNR_HANDLE_PADTOP);

    switch (nSNRPadID)
    {
        case 0:
            pstPadTopHandle->reg_sr00_mclk_mode = nMode;
            break;
        case 2:
            pstPadTopHandle->reg_sr01_mclk_mode = nMode;
            break;
        default:
            break;
    }
}

s32 HalSnrSetPadMode(u8 nModeId, u32 mode)
{
    if (nModeId >= E_SNR_PADMODE_MAX)
        return -1;

    SnrPadModeAttr[nModeId].nPadConfigMode = mode;

    return 0;
}

u8 HalSnrGetDualSnrPad(u8 *SnrPad0, u8 *SnrPad1)
{
    *SnrPad0 = g_au32DaulSnrBindSelect[0];
    *SnrPad1 = g_au32DaulSnrBindSelect[1];

    return 0;
}

u8 HalSnrGetDualSnrConfig(SnrDualSnrPwmConfig_e nConfig)
{
    return g_asDualSnrPWMConfig[nConfig].nDualSnrPwmConfig;
}

s32 HalSensorSetI2CMaster(u32 nPad, CUS_SENIF_BUS eBusIf, u32 nI2CMaster, u32 nNumLane)
{
    if (nPad >= SNR_PAD_NUM || eBusIf >= CUS_SENIF_BUS_MAX)
        return -1;

    SensorI2cMaster[eBusIf][nPad] = nI2CMaster;

    return 0;
}

s32 HalSensorGetI2CMaster(u32 nPad, CUS_SENIF_BUS eBusIf, u32 nNumLane)
{
    if (nPad >= SNR_PAD_NUM || eBusIf >= CUS_SENIF_BUS_MAX)
        return -1;

    return SensorI2cMaster[eBusIf][nPad];
}

s32 HalSensorSetI2CPadmux(s32 nI2C_Bus, u8 nI2CPadmux)
{
    if (nI2C_Bus >= SNR_I2C_BUS_NUM)
        return -1;

    SensorI2cPadMux[nI2C_Bus] = nI2CPadmux;

    return 0;
}

s8 HalSensorGetI2CPadmux(s32 nI2C_Bus)
{
    if (nI2C_Bus >= SNR_I2C_BUS_NUM)
        return -1;

    return SensorI2cPadMux[nI2C_Bus];
}

s32 HalSensorSetI2CSpeed(s32 nI2C_Bus, u32 nI2CSpeed)
{
    if (nI2C_Bus >= SNR_I2C_BUS_NUM)
        return -1;

    SensorI2cSpeed[nI2C_Bus] = nI2CSpeed;

    return 0;
}

u32 HalSensorGetI2CSpeed(s32 nI2C_Bus)
{
    if (nI2C_Bus >= SNR_I2C_BUS_NUM)
        return -1;

    return SensorI2cSpeed[nI2C_Bus];
}

s32 HalVcmSetI2CMaster(u32 nGroup, u32 nI2CMaster)
{
    if (nGroup >= SNR_VCM_NUM)
        return -1;

    g_u8VcmI2cMaster[nGroup] = nI2CMaster;

    return 0;
}

s32 HalVcmGetI2CMaster(u32 nGroup)
{
    if (nGroup >= SNR_VCM_NUM)
        return -1;

    return g_u8VcmI2cMaster[nGroup];
}

s32 HalSnrRegBankAddrMap(void)
{
    u32 nHandleID;
    void *pHandle;

    for (nHandleID = 0; nHandleID < E_SNR_HANDLE_ID_MAX; nHandleID++)
    {
        if (SnrHandle[nHandleID].nBasePA)
        {
            pHandle = CamOsIoremap(SnrHandle[nHandleID].nBasePA, SnrHandle[nHandleID].nSize);
            if (pHandle)
                SnrHandle[nHandleID].nHandle = pHandle;
            else
                return -1;
        }
    }

    return 0;
}

s32 HalSnrGetRstGpio(u32 nSNRPadID)
{
    if (nSNRPadID >= SNR_PAD_NUM)
        return -1;

    return SnrRstGpio[nSNRPadID];
}

s32 HalSnrGetPdnGpio(u32 nSNRPadID)
{
    if (nSNRPadID >= SNR_PAD_NUM)
        return -1;

    return SnrPdnGpio[nSNRPadID];
}

u8 HalSnrGetRstPolMode(u32 nSNRPadID)
{
    if (nSNRPadID >= SNR_PAD_NUM)
        return 0;

    return SnrRstPol[nSNRPadID];
}

u8 HalSnrGetPdnPolMode(u32 nSNRPadID)
{
    if (nSNRPadID >= SNR_PAD_NUM)
        return 0;

    return SnrPdnPol[nSNRPadID];
}

void HalSnrSetParaPinMSBShift(u32 nSNRPadID, u32 ShiftBit)
{
    SnrParallelMsbShift[nSNRPadID] = ShiftBit >> 1;
}

u32 HalSnrGetParaPinMSBShift(u32 nSNRPadID)
{
    return SnrParallelMsbShift[nSNRPadID];
}

s32 HalSnrConvertMclk(CUS_MCLK_FREQ eMclk, u32 *Mclk)
{
    s32 ret = 0;

    switch (eMclk)
    {
    case CUS_CMU_CLK_27MHZ:
        *Mclk = 27000000;
        break;
    case CUS_CMU_CLK_21P6MHZ:
        *Mclk = 21600000;
        break;
    case CUS_CMU_CLK_12MHZ:
        *Mclk = 12000000;
        break;
    case CUS_CMU_CLK_5P4MHZ:
        *Mclk = 5400000;
        break;
    case CUS_CMU_CLK_36MHZ:
        *Mclk = 36000000;
        break;
    case CUS_CMU_CLK_54MHZ:
        *Mclk = 54000000;
        break;
    case CUS_CMU_CLK_43P2MHZ:
        *Mclk = 43200000;
        break;
    case CUS_CMU_CLK_61P7MHZ:
        *Mclk = 61700000;
        break;
    case CUS_CMU_CLK_72MHZ:
        *Mclk = 72000000;
        break;
    case CUS_CMU_CLK_48MHZ:
        *Mclk = 48000000;
        break;
    case CUS_CMU_CLK_24MHZ:
        *Mclk = 24000000;
        break;
    case CUS_CMU_CLK_37P125MHZ:
        *Mclk = 36000000;
        break;
    default:
        *Mclk = 0;
        ret = -2;
        break;
    }

    return ret;
}

s32 HalSensorGetMclkId(u32 nSNRPadID, u32 eBusType, u32 *u32MclkId)
{
    s32 ret = 0;

    switch (nSNRPadID)
    {
    case 0:
        *u32MclkId = 0;
        break;
    case 2:
        *u32MclkId = 1;
        break;
    default:
        ret = -1;
        break;
    }

    return ret;
}

u32 HalSnrGetMclkMax(u32 u32MclkHandleID)
{
    u32 u32MclkMax = 0;

    switch (u32MclkHandleID)
    {
    case 0:
    case 1:
        u32MclkMax = 16;
        break;
    default:
        break;
    }

    return u32MclkMax;
}

s32 HalSnrSetRst(u32 nSNRPadID, u32 eBusType, u32 OnOff)
{
    volatile reg_isp_vif *pPadVifHnd;

    if (HalSnrGetRstPolMode(nSNRPadID))
        OnOff = !OnOff;

    if (HalSnrGetRstGpio(nSNRPadID) < 0)
    {
        switch (eBusType)
        {
        case CUS_SENIF_BUS_PARL:
        case CUS_SENIF_BUS_MIPI:
        case CUS_SENIF_BUS_BT601:
        case CUS_SENIF_BUS_BT656:
        case CUS_SENIF_BUS_BT1120:
            switch (nSNRPadID)
            {
            case 0:
                pPadVifHnd = HalSnrGetHandle(E_SNR_HANDLE_VIF);
                break;
            case 2:
                pPadVifHnd = HalSnrGetHandle(E_SNR_HANDLE_VIF) + SNR_VIF_CH_SIZE;
                break;
            default:
                return -1;
            }
            break;
        default:
            return -1;
        }

        pPadVifHnd->reg_vif_ch0_sensor_rst = OnOff;
    }
    else
    {
        camdriver_gpio_request(NULL, HalSnrGetRstGpio(nSNRPadID));
        camdriver_gpio_direction_output(NULL, HalSnrGetRstGpio(nSNRPadID), OnOff);
    }

    return 0;
}

s32 HalSnrSetPdwn(u32 nSNRPadID, u32 eBusType, u32 OnOff)
{
    volatile reg_isp_vif *pPadVifHnd;

    if (HalSnrGetPdnPolMode(nSNRPadID))
        OnOff = !OnOff;

    if (HalSnrGetPdnGpio(nSNRPadID) < 0)
    {
        switch (nSNRPadID)
        {
        case 0:
            pPadVifHnd = HalSnrGetHandle(E_SNR_HANDLE_VIF);
            break;
        case 2:
            pPadVifHnd = HalSnrGetHandle(E_SNR_HANDLE_VIF) + SNR_VIF_CH_SIZE;
            break;
        default:
            return -1;
        }

        pPadVifHnd->reg_vif_ch0_sensor_pwrdn = OnOff;
    }
    else
    {
        camdriver_gpio_request(NULL, HalSnrGetPdnGpio(nSNRPadID));
        camdriver_gpio_direction_output(NULL, HalSnrGetPdnGpio(nSNRPadID), OnOff);
    }

    return 0;
}

void HalSnrSetVifPclkSource(u32 nSNRPadID, SnrPclk_e eClk, u8 inverse, u8 gating)
{
    volatile reg_block *pPclk = HalSnrGetHandle(E_SNR_HANDLE_BLOCK);
    u32 clk;

    if (nSNRPadID == 2)
        eClk += 1;

    clk = (gating & 1) | ((inverse & 1) << 1) | (eClk << 2);

    switch (eClk)
    {
    case 0:
        pPclk->reg_ckg_snr0 = clk;
        break;
    case 1:
        pPclk->reg_ckg_snr1 = clk;
        break;
    default:
        break;
    }
}

s32 HalSnrSetIoPad(u32 nSNRPadID, u32 eBusType, u32 nPara)
{
    switch (eBusType)
    {
    case CUS_SENIF_BUS_MIPI:
        switch (nSNRPadID)
        {
        case 0:
            HalSnrSetMipiPad(nSNRPadID, HalSnrGetPadMode(E_SNR_PADMODE_SR0_MIPI));
            HalSnrSetPdnMode(nSNRPadID, HalSnrGetPadMode(E_SNR_PADMODE_SR0_MIPI_PDN));
            HalSnrSetRstMode(nSNRPadID, HalSnrGetPadMode(E_SNR_PADMODE_SR0_MIPI_RST));
            HalSnrSetMclkMode(nSNRPadID, HalSnrGetPadMode(E_SNR_PADMODE_SR0_MIPI_MCLK));
            break;
        case 2:
            HalSnrSetMipiPad(nSNRPadID, HalSnrGetPadMode(E_SNR_PADMODE_SR2_MIPI));
            HalSnrSetPdnMode(nSNRPadID, HalSnrGetPadMode(E_SNR_PADMODE_SR2_MIPI_PDN));
            HalSnrSetRstMode(nSNRPadID, HalSnrGetPadMode(E_SNR_PADMODE_SR2_MIPI_RST));
            HalSnrSetMclkMode(nSNRPadID, HalSnrGetPadMode(E_SNR_PADMODE_SR2_MIPI_MCLK));
            break;
        default:
            break;
        }
        break;
    default:
        return -2;
    }

    return 0;
}

s32 HalSnrGetDevIdBySnrPadId(u32 nSNRPadID, u32 *DevID)
{
    switch (nSNRPadID)
    {
    case 0:
        *DevID = 0;
        break;
    case 2:
        *DevID = 4;
        break;
    default:
        return -1;
    }

    return 0;
}

s32 HalSnrGetChnBySnrPadId(u32 nSNRPadID, u32 *nVifDev)
{
    return HalSnrGetDevIdBySnrPadId(nSNRPadID, nVifDev);
}

s32 HalSnrGetSnrPadIdByGroupId(u32 group, u32 *nSNRPadID)
{
    switch (group)
    {
    case 0:
        *nSNRPadID = 0;
        break;
    case 1:
        *nSNRPadID = 2;
        break;
    default:
        return -1;
    }

    return 0;
}

int HalSnrShowInfo(void *m)
{
    u32 idx;
    CUS_SENIF_BUS eBusIf;
    s32 I2cId;
    volatile reg_isp_vif *pstVifHandlevif0;

    for (idx = 0; idx < E_SNR_PADMODE_MAX; idx++)
        CamProcSeqPrintf(m, "%s: %d\n", SnrPadModeAttr[idx].nPadConfigName, SnrPadModeAttr[idx].nPadConfigMode);

    for (idx = 0; idx < SNR_PAD_NUM; idx++)
        CamProcSeqPrintf(m, "pad:%d RstGpio %d RstPol %d PdnGpio %d PdnPol %d\n", idx, SnrRstGpio[idx], SnrRstPol[idx], SnrPdnGpio[idx], SnrPdnPol[idx]);

    for (idx = 0; idx < SNR_PAD_NUM; idx++)
    {
        pstVifHandlevif0 = (volatile reg_isp_vif *)HalSnrGetHandle(E_SNR_HANDLE_VIF) + idx;

        if (pstVifHandlevif0->reg_vif_ch0_src_sel == 3)
            eBusIf = CUS_SENIF_BUS_PARL;
        else if (pstVifHandlevif0->reg_vif_ch0_src_sel & 4)
            eBusIf = CUS_SENIF_BUS_BT656;
        else
            eBusIf = CUS_SENIF_BUS_MIPI;

        I2cId = HalSensorGetI2CMaster(idx, eBusIf, 0);
        CamProcSeqPrintf(m, "I2cId group:%d If:%d Id:%d\n", idx, eBusIf, I2cId);

        if (eBusIf == CUS_SENIF_BUS_MIPI && !(idx & 1))
            HalCsiShowLaneInfo(m, idx);
    }

    return 0;
}
