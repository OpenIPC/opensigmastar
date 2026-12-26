#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "drv_gpio_io.h"
#include "drv_ss_cus_sensor.h"
#include "ms_platform.h"
#include "registers.h"
#include "drv_csi_os.h"
#include "sensorif_log.h"
#include "hal_csi_pub.h"
#include "hal_sensor_if_pub.h"
#include "hal_sensor_if.h"
#include "reg_chiptop.h"
#include "reg_isp_vif.h"
#include "reg_padgpio.h"
#include "reg_padtop.h"
#include "sensor_macros.h"

#define SNR_PAD_NUM     3
#define SNR_VIF_CH_SIZE 0x200

#define REG_SNR_MCLK_MODE (BASE_REG_PADTOP_PA + REG_ID_6A)

#define SNR_DATA_PAD_IE(gpio, val) \
    do \
    { \
        pPadGpioHnd->reg_gpio_en_##gpio = 1; \
        pPadGpioHnd->reg_gpio_pd_##gpio = (val); \
        pPadGpioHnd->reg_gpio_pe_##gpio = (val); \
        pPadGpioHnd->reg_gpio_ie_##gpio = (val); \
    } while (0)

u32 g_u8VcmI2cMaster[4] = {0, 2, 1, 3};

u32 g_sensorI2cMaster[CUS_SENIF_BUS_MAX][SNR_PAD_NUM] = {
    {0, 1, 0},
    {0, 1, 1},
    {0, 0, 0},
    {0, 0, 2},
    {0, 0, 2},
    {3, 0, 0},
};

static SnrHandle_t g_snrHandle[E_SNR_HANDLE_ID_MAX] = {
    {NULL, 0x1f207c00, 0x200},
    {NULL, 0x1f207800, 0x200},
    {NULL, 0x1f227400, 0x200},
    {NULL, 0x1f203c00, 0x200},
    {NULL, 0x1f261000, 0x800},
};

static u32 g_snrParallelMsbShift[SNR_PAD_NUM];

void *HalSnrGetHandle(SnrHandleId_e nHandleId)
{
    return g_snrHandle[nHandleId].nHandle;
}

s32 HAL_SENSOR_SetPadMode(u8 nModeId, u32 mode)
{
    if (nModeId >= E_SNR_PAD_MODE_MAX)
        return -1;

    g_snrPadModeAttr[nModeId].nPadConfigMode = mode;

    return 0;
}

static u8 _HAL_SENSOR_GetPadMode(u8 nModeId)
{
    return g_snrPadModeAttr[nModeId].nPadConfigMode;
}

s32 HAL_SENSOR_SetI2CMaster(u32 nGroup, CUS_SENIF_BUS eBusIf, u32 nI2CMaster, u32 nNumLane)
{
    if (nGroup >= SNR_PAD_NUM || eBusIf >= CUS_SENIF_BUS_MAX)
        return -1;

    g_sensorI2cMaster[eBusIf][nGroup] = nI2CMaster;

    return 0;
}

s32 HAL_SENSOR_GetI2CMaster(u32 nGroup, CUS_SENIF_BUS eBusIf, u32 nNumLane)
{
    if (nGroup >= SNR_PAD_NUM || eBusIf >= CUS_SENIF_BUS_MAX)
        return -1;

    return g_sensorI2cMaster[eBusIf][nGroup];
}

s32 HAL_SENSOR_VcmSetI2CMaster(u32 nGroup, u32 nI2CMaster)
{
    if (nGroup >= 4)
        return -1;

    g_u8VcmI2cMaster[nGroup] = nI2CMaster;

    return 0;
}

s32 HAL_SENSOR_VcmGetI2CMaster(u32 nGroup)
{
    if (nGroup >= sizeof(g_u8VcmI2cMaster) / sizeof(g_u8VcmI2cMaster[0]))
        return -1;

    return g_u8VcmI2cMaster[nGroup];
}

s32 HAL_SENSOR_RegBankAddrMap(void)
{
    u32 nHandleID;
    void *pHandle;
    volatile reg_isp_vif *pPadVifHnd;

    for (nHandleID = 0; nHandleID < E_SNR_HANDLE_ID_MAX; nHandleID++)
    {
        if (g_snrHandle[nHandleID].nBasePA && !g_snrHandle[nHandleID].nHandle)
        {
            pHandle = CamOsIoremap(g_snrHandle[nHandleID].nBasePA, g_snrHandle[nHandleID].nSize);
            if (pHandle)
            {
                g_snrHandle[nHandleID].nHandle = pHandle;
            }
            else
            {
                CamOsPrintf("Reg Address ioremap fail!\n");
                return -1;
            }
        }
    }

    if (HAL_CSI_GetLaneNum(0) == 2)
    {
        pPadVifHnd = HalSnrGetHandle(E_SNR_HANDLE_VIF);
        pPadVifHnd->reg_vif_ch0_sw_used0 = 1;
        CamOsPrintf("swap flag set");
    }

    return 0;
}

void HAL_SENSOR_RegBankAddrUnmap(void)
{
    u32 nHandleID;

    for (nHandleID = 0; nHandleID < E_SNR_HANDLE_ID_MAX; nHandleID++)
    {
        if (g_snrHandle[nHandleID].nHandle)
        {
            DRV_CSI_SensorIoUnmap(g_snrHandle[nHandleID].nHandle);
            g_snrHandle[nHandleID].nHandle = NULL;
        }
    }
}

SnrPadConfig_t g_snrPadModeAttr[E_SNR_PAD_MODE_MAX] = {
    {0, "snr_sr0_par_mode"},
    {0, "snr_sr0_par_rst_mode"},
    {0, "snr_sr0_par_pdn_mode"},
    {0, "snr_sr0_par_mclk_mode"},
    {0xff, "snr_sr0_use_bus_type"},
    {0, "snr_sr0_mipi_mode"},
    {0, "snr_sr0_mipi_rst_mode"},
    {0, "snr_sr0_mipi_pdn_mode"},
    {0, "snr_sr0_mipi_mclk_mode"},
    {0xff, "snr_sr0_mipi_mclk_id"},
    {0xff, "snr_sr2_use_bus_type"},
    {0, "snr_sr2_mipi_mode"},
    {0, "snr_sr2_mipi_rst_mode"},
    {0, "snr_sr2_mipi_pdn_mode"},
    {0, "snr_sr2_mipi_mclk_mode"},
    {0xff, "snr_sr2_mipi_mclk_id"},
};

u32 SnrMclkSupport37125[SNR_PAD_NUM];

s32 SnrRstGpio[SNR_PAD_NUM] = {-1, -1, -1};

s32 SnrPdnGpio[SNR_PAD_NUM] = {-1, -1, -1};

u32 SnrRstPol[SNR_PAD_NUM];

u32 SnrPdnPol[SNR_PAD_NUM];

s32 HAL_SENSOR_SetRstGpio(u32 nSNRPadID, u32 u32Gpio)
{
    if (nSNRPadID >= SNR_PAD_NUM)
        return -1;

    SnrRstGpio[nSNRPadID] = u32Gpio;

    return 0;
}

s32 HAL_SENSOR_GetRstGpio(u32 nSNRPadID)
{
    if (nSNRPadID < SNR_PAD_NUM)
        return SnrRstGpio[nSNRPadID];

    return -1;
}

s32 HAL_SENSOR_SetPdnGpio(u32 nSNRPadID, u32 u32Gpio)
{
    if (nSNRPadID >= SNR_PAD_NUM)
        return -1;

    SnrPdnGpio[nSNRPadID] = u32Gpio;

    return 0;
}

s32 HAL_SENSOR_GetPdnGpio(u32 nSNRPadID)
{
    if (nSNRPadID < SNR_PAD_NUM)
        return SnrPdnGpio[nSNRPadID];

    return -1;
}

u8 HAL_SENSOR_GetRstPolMode(u32 nSNRPadID)
{
    if (nSNRPadID < SNR_PAD_NUM)
        return SnrRstPol[nSNRPadID];

    return 0;
}

u8 HAL_SENSOR_GetPdnPolMode(u32 nSNRPadID)
{
    if (nSNRPadID < SNR_PAD_NUM)
        return SnrPdnPol[nSNRPadID];

    return 0;
}

void HAL_SENSOR_SetParaPinMSBShift(u32 nSNRPadID, u32 ShiftBit)
{
    SensorPixelBitShift_e ePixelBitShift;

    if (nSNRPadID >= SNR_PAD_NUM)
        return;

    switch (ShiftBit)
    {
    case 2:
        ePixelBitShift = E_SENSOR_PIXEL_SHIFT_2BIT;
        break;
    case 4:
        ePixelBitShift = E_SENSOR_PIXEL_SHIFT_4BIT;
        break;
    case 6:
        ePixelBitShift = E_SENSOR_PIXEL_SHIFT_6BIT;
        break;
    default:
        ePixelBitShift = E_SENSOR_PIXEL_SHIFT_OFF;
        break;
    }

    g_snrParallelMsbShift[nSNRPadID] = ePixelBitShift;
}

u32 HAL_SENSOR_GetParaPinMSBShift(u32 nSNRPadID)
{
    return nSNRPadID < SNR_PAD_NUM ? g_snrParallelMsbShift[nSNRPadID] : E_SENSOR_PIXEL_SHIFT_OFF;
}

s32 HAL_SENSOR_ConvertMclk(CUS_MCLK_FREQ eMclk, u32 *Mclk)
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
        *Mclk = 37125000;
        break;
    default:
        *Mclk = 0;
        CamOsPrintf("Unsupported Mclk value(%d)!\n", eMclk);
        ret = -2;
        break;
    }

    return ret;
}

s32 HAL_SENSOR_GetMclkId(u32 nSNRPadID, u32 eBusType, u32 *u32MclkId)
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
        SNR_LOG(SNR_LOG_ERR, "[%s](%d) Invalid sensor pad for MCLK.", __FUNCTION__, 302);
        ret = -1;
        break;
    }

    return ret;
}

u32 HAL_SENSOR_GetMclkMax(u32 u32MclkHandleID)
{
    u32 u32MclkMax = 0;

    switch (u32MclkHandleID)
    {
    case 0:
    case 1:
        u32MclkMax = 16;
        break;
    default:
        CamOsPrintf("Unsupported mclk handler id:%d", u32MclkHandleID);
        break;
    }

    return u32MclkMax;
}

static void _HAL_SENSOR_SetParallelPad(u32 nSNRPadID, u32 nMode)
{
    volatile reg_padtop *pstPadTopHandle = HalSnrGetHandle(E_SNR_HANDLE_PADTOP);
    volatile reg_chiptop *pstChipTopHandle = HalSnrGetHandle(E_SNR_HANDLE_CHIPTOP);

    if (nSNRPadID >= SNR_PAD_NUM)
    {
        CamOsPrintf("[%s] err, over VIF sensor number \n", __func__);
        return;
    }

    pstChipTopHandle->reg_allpad_in = 0;
    pstPadTopHandle->reg_sr00_mclk_mode = 1;
    pstPadTopHandle->reg_i2c1_mode = 1;
    pstPadTopHandle->reg_sd0_cdz_mode = 1;
}

static void _HAL_SENSOR_SetMipiPad(u32 nGroup, u32 nMode)
{
    volatile reg_padtop *pstPadTopHandle = HalSnrGetHandle(E_SNR_HANDLE_PADTOP);

    if (HAL_CSI_GetLaneNum(0) == 2 && nMode == 1)
    {
        if (nGroup == 0)
            pstPadTopHandle->reg_sr01_mipi_mode = 1;
        else if (nGroup == 2)
            pstPadTopHandle->reg_sr00_mipi_mode = 1;
    }
    else
    {
        pstPadTopHandle->reg_sr0_mipi_mode = nMode;
    }
}

static void _HAL_SENSOR_SetMclkMode(u32 nSNRPadID, u8 nMode)
{
    u32 nSNRPadIDRev = nSNRPadID;

    if (nSNRPadID >= SNR_PAD_NUM)
    {
        CamOsPrintf("[%s] err, over VIF sensor number \n", __func__);
        return;
    }

    switch (nSNRPadIDRev)
    {
    case 0:
        OUTREGMSK16_BIT_OP(REG_SNR_MCLK_MODE, nMode, 0x3);
        break;
    case 2:
        OUTREGMSK16_BIT_OP(REG_SNR_MCLK_MODE, nMode << 2, 0xc);
        break;
    default:
        CamOsPrintf("[%s] Error, No such sensor pad %d\n", __func__, nSNRPadIDRev);
        break;
    }
}

static void _HAL_SENSOR_SetPdnMode(u32 nSNRPadID, u8 nMode)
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
        CamOsPrintf("[%s] Error, No such sensor pad %d\n", __func__, nSNRPadID);
        break;
    }
}

static void _HAL_SENSOR_SetRstMode(u32 nSNRPadID, u8 nMode)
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
        CamOsPrintf("[%s] Error, No such sensor pad %d\n", __func__, nSNRPadID);
        break;
    }
}

void HAL_SENSOR_SetAllPadIn(u32 nGroup, u32 nMode)
{
    volatile reg_chiptop *pChipTopHnd = HalSnrGetHandle(E_SNR_HANDLE_CHIPTOP);

    switch (nGroup)
    {
    case 0:
        pChipTopHnd->reg_allpad_in = nMode;
        break;
    case 1:
        pChipTopHnd->reg_allpad_in = nMode;
        break;
    case 2:
        pChipTopHnd->reg_allpad_in = nMode;
        break;
    case 3:
        pChipTopHnd->reg_allpad_in = nMode;
        break;
    default:
        CamOsPrintf("[%s] err, over VIF group number \n", __func__);
        break;
    }
}

s32 HAL_SENSOR_SetIoPad(u32 nSNRPadID, u32 eBusType, u32 nPara)
{
    s32 ret = 0;

    switch (nSNRPadID)
    {
    case 0:
        switch (eBusType)
        {
        case CUS_SENIF_BUS_MIPI:
            _HAL_SENSOR_SetMipiPad(nSNRPadID, _HAL_SENSOR_GetPadMode(E_VIF_SNR0_PAD_MIPI_MODE));
            _HAL_SENSOR_SetPdnMode(nSNRPadID, _HAL_SENSOR_GetPadMode(E_VIF_SNR0_PAD_MIPI_PDN_MODE));
            _HAL_SENSOR_SetRstMode(nSNRPadID, _HAL_SENSOR_GetPadMode(E_VIF_SNR0_PAD_MIPI_RST_MODE));
            _HAL_SENSOR_SetMclkMode(nSNRPadID, _HAL_SENSOR_GetPadMode(E_VIF_SNR0_PAD_MIPI_MCLK_MODE));
            HAL_SENSOR_DataIeConfig(nSNRPadID, 0);
            break;
        case CUS_SENIF_BUS_PARL:
            _HAL_SENSOR_SetParallelPad(nSNRPadID, _HAL_SENSOR_GetPadMode(E_VIF_SNR0_PAD_PAR_MODE));
            break;
        default:
            CamOsPrintf("[%s] VIF bus type %d not support\n", __FUNCTION__, eBusType);
            ret = -2;
            break;
        }
        break;
    case 2:
        switch (eBusType)
        {
        case CUS_SENIF_BUS_MIPI:
            _HAL_SENSOR_SetMipiPad(nSNRPadID, _HAL_SENSOR_GetPadMode(E_VIF_SNR2_PAD_MIPI_MODE));
            _HAL_SENSOR_SetPdnMode(nSNRPadID, _HAL_SENSOR_GetPadMode(E_VIF_SNR2_PAD_MIPI_PDN_MODE));
            _HAL_SENSOR_SetRstMode(nSNRPadID, _HAL_SENSOR_GetPadMode(E_VIF_SNR2_PAD_MIPI_RST_MODE));
            _HAL_SENSOR_SetMclkMode(nSNRPadID, _HAL_SENSOR_GetPadMode(E_VIF_SNR2_PAD_MIPI_MCLK_MODE));
            HAL_SENSOR_DataIeConfig(nSNRPadID, 0);
            break;
        default:
            CamOsPrintf("[%s] VIF bus type %d not support\n", __FUNCTION__, eBusType);
            ret = -2;
            break;
        }
        break;
    default:
        break;
    }

    return ret;
}

s32 HAL_SENSOR_SetRst(u32 nSNRPadID, u32 eBusType, u32 OnOff)
{
    volatile reg_isp_vif *pPadVifHnd;

    if (HAL_SENSOR_GetRstPolMode(nSNRPadID))
        OnOff = !OnOff;

    if (HAL_SENSOR_GetRstGpio(nSNRPadID) < 0)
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
            case 1:
                pPadVifHnd = HalSnrGetHandle(E_SNR_HANDLE_VIF) + SNR_VIF_CH_SIZE * 2;
                break;
            case 2:
                pPadVifHnd = HalSnrGetHandle(E_SNR_HANDLE_VIF) + SNR_VIF_CH_SIZE;
                break;
            case 3:
                pPadVifHnd = HalSnrGetHandle(E_SNR_HANDLE_VIF) + SNR_VIF_CH_SIZE * 3;
                break;
            default:
                CamOsPrintf("[%s] Error, No such sensor pad %d\n", __func__, nSNRPadID);
                return -1;
            }
            break;
        default:
            CamOsPrintf("Unsupported sensor bus type!\n");
            return -1;
        }

        pPadVifHnd->reg_vif_ch0_sensor_rst = OnOff;
    }
    else
    {
        CamOsPrintf("[sensor] rst %d pol %d\n", HAL_SENSOR_GetRstGpio(nSNRPadID), OnOff);
        camdriver_gpio_request(NULL, HAL_SENSOR_GetRstGpio(nSNRPadID));
        camdriver_gpio_direction_output(NULL, HAL_SENSOR_GetRstGpio(nSNRPadID), OnOff);
    }

    return 0;
}

s32 HAL_SENSOR_SetPdwn(u32 nSNRPadID, u32 eBusType, u32 OnOff)
{
    volatile reg_isp_vif *pPadVifHnd;

    if (HAL_SENSOR_GetPdnPolMode(nSNRPadID))
        OnOff = !OnOff;

    if (HAL_SENSOR_GetPdnGpio(nSNRPadID) < 0)
    {
        switch (nSNRPadID)
        {
        case 0:
            pPadVifHnd = HalSnrGetHandle(E_SNR_HANDLE_VIF);
            break;
        case 1:
            pPadVifHnd = HalSnrGetHandle(E_SNR_HANDLE_VIF) + SNR_VIF_CH_SIZE * 2;
            break;
        case 2:
            pPadVifHnd = HalSnrGetHandle(E_SNR_HANDLE_VIF) + SNR_VIF_CH_SIZE;
            break;
        case 3:
            pPadVifHnd = HalSnrGetHandle(E_SNR_HANDLE_VIF) + SNR_VIF_CH_SIZE * 3;
            break;
        default:
            CamOsPrintf("[%s] Error, No such sensor pad %d\n", __func__, nSNRPadID);
            return -1;
        }

        pPadVifHnd->reg_vif_ch0_sensor_pwrdn = OnOff;
    }
    else
    {
        CamOsPrintf("[sensor] pdn %d pol %d\n", HAL_SENSOR_GetPdnGpio(nSNRPadID), OnOff);
        camdriver_gpio_request(NULL, HAL_SENSOR_GetPdnGpio(nSNRPadID));
        camdriver_gpio_direction_output(NULL, HAL_SENSOR_GetPdnGpio(nSNRPadID), OnOff);
    }

    return 0;
}

s32 HAL_SENSOR_DataIeConfig(u32 group, u32 nValue)
{
    volatile reg_padtop *pstPadTopHandle = HalSnrGetHandle(E_SNR_HANDLE_PADTOP);
    volatile reg_padgpio *pPadGpioHnd = HalSnrGetHandle(E_SNR_HANDLE_PADGPIO);

    switch (group)
    {
    case 0:
        if (HAL_CSI_GetLaneNum(0) == 4 && pstPadTopHandle->reg_sr0_mipi_mode == 1)
        {
            SNR_DATA_PAD_IE(68, nValue);
            SNR_DATA_PAD_IE(69, nValue);
            SNR_DATA_PAD_IE(70, nValue);
            SNR_DATA_PAD_IE(71, nValue);
            SNR_DATA_PAD_IE(72, nValue);
            SNR_DATA_PAD_IE(73, nValue);
            SNR_DATA_PAD_IE(74, nValue);
            SNR_DATA_PAD_IE(75, nValue);
            SNR_DATA_PAD_IE(76, nValue);
            SNR_DATA_PAD_IE(77, nValue);
        }
        else if (HAL_CSI_GetLaneNum(0) == 4 && pstPadTopHandle->reg_sr0_mipi_mode == 2)
        {
            SNR_DATA_PAD_IE(69, nValue);
            SNR_DATA_PAD_IE(70, nValue);
            SNR_DATA_PAD_IE(71, nValue);
            SNR_DATA_PAD_IE(72, nValue);
            SNR_DATA_PAD_IE(73, nValue);
            SNR_DATA_PAD_IE(74, nValue);
            SNR_DATA_PAD_IE(75, nValue);
            SNR_DATA_PAD_IE(76, nValue);
            SNR_DATA_PAD_IE(77, nValue);
            SNR_DATA_PAD_IE(78, nValue);
        }
        else if (HAL_CSI_GetLaneNum(0) == 2 && pstPadTopHandle->reg_sr01_mipi_mode == 1)
        {
            SNR_DATA_PAD_IE(67, nValue);
            SNR_DATA_PAD_IE(68, nValue);
            SNR_DATA_PAD_IE(69, nValue);
            SNR_DATA_PAD_IE(70, nValue);
            SNR_DATA_PAD_IE(71, nValue);
            SNR_DATA_PAD_IE(72, nValue);
        }
        else if (pstPadTopHandle->reg_sr0_mipi_mode == 3)
        {
            SNR_DATA_PAD_IE(68, nValue);
            SNR_DATA_PAD_IE(69, nValue);
            SNR_DATA_PAD_IE(70, nValue);
            SNR_DATA_PAD_IE(71, nValue);
            SNR_DATA_PAD_IE(72, nValue);
            SNR_DATA_PAD_IE(73, nValue);
        }
        else if (HAL_CSI_GetLaneNum(0) == 1 && pstPadTopHandle->reg_sr0_mipi_mode == 5)
        {
            SNR_DATA_PAD_IE(67, nValue);
            SNR_DATA_PAD_IE(68, nValue);
            SNR_DATA_PAD_IE(69, nValue);
            SNR_DATA_PAD_IE(70, nValue);
        }
        break;
    case 2:
        if (HAL_CSI_GetLaneNum(2) == 2 && pstPadTopHandle->reg_sr00_mipi_mode == 1)
        {
            SNR_DATA_PAD_IE(73, nValue);
            SNR_DATA_PAD_IE(74, nValue);
            SNR_DATA_PAD_IE(75, nValue);
            SNR_DATA_PAD_IE(76, nValue);
            SNR_DATA_PAD_IE(77, nValue);
            SNR_DATA_PAD_IE(78, nValue);
        }
        break;
    default:
        CamOsPrintf("[%s] Warning, No such group %d\n", __func__, group);
        break;
    }

    return 0;
}

s32 HAL_SENSOR_GetChnBySnrPadId(u32 nSNRPadID, u32 *nVifDev)
{
    switch (nSNRPadID)
    {
    case 0:
        *nVifDev = 0;
        break;
    case 1:
        *nVifDev = 8;
        break;
    case 2:
        *nVifDev = 4;
        break;
    case 3:
        *nVifDev = 12;
        break;
    default:
        CamOsPrintf("[%s] Error, No such sensor pad %d\n", __func__, nSNRPadID);
        return -1;
    }

    return 0;
}

s32 HAL_SENSOR_GetDevIdBySnrPadId(u32 nSNRPadID, u32 *DevID)
{
    switch (nSNRPadID)
    {
    case 0:
        *DevID = 0;
        break;
    case 1:
        *DevID = 8;
        break;
    case 2:
        *DevID = 4;
        break;
    case 3:
        *DevID = 12;
        break;
    default:
        CamOsPrintf("[%s] Error, No such sensor pad %d\n", __func__, nSNRPadID);
        return -1;
    }

    return 0;
}

s32 HAL_SENSOR_GetSnrPadIdByGroupId(u32 group, u32 *nSNRPadID)
{
    switch (group)
    {
    case 0:
        *nSNRPadID = 0;
        break;
    case 1:
        *nSNRPadID = 2;
        break;
    case 2:
        *nSNRPadID = 1;
        break;
    case 3:
        *nSNRPadID = 3;
        break;
    default:
        CamOsPrintf("[%s] Error, No such vif group %d\n", __func__, group);
        return -1;
    }

    return 0;
}

static u32 g_sensor2VifGroupMap[SNR_PAD_NUM] = {0, 2, 1};

s32 HAL_SENSOR_GetGroupIdBySnrPadId(u32 nSNRPadID, u32 *pGroupId)
{
    if (nSNRPadID < SNR_PAD_NUM)
    {
        *pGroupId = g_sensor2VifGroupMap[nSNRPadID];
        return 0;
    }

    CamOsPrintf("[%s] Error, No such sensor pad %d\n", __func__, nSNRPadID);

    return -1;
}

s32 HAL_SENSOR_SetGroupIdBySnrPadId(u32 nSNRPadID, u32 groupId)
{
    if (nSNRPadID < SNR_PAD_NUM)
    {
        g_sensor2VifGroupMap[nSNRPadID] = groupId;
        return 0;
    }

    CamOsPrintf("[%s] Error, No such vif group %d\n", __func__, groupId);

    return -1;
}

int HalSnrShowInfo(void *m)
{
    u32 idx;
    CUS_SENIF_BUS eBusIf;
    s32 i2cId;
    volatile reg_isp_vif *pstVifHandlevif0;

    for (idx = 0; idx < E_SNR_PAD_MODE_MAX; idx++)
        CamProcSeqPrintf(m, "%s: %d\n", g_snrPadModeAttr[idx].nPadConfigName, g_snrPadModeAttr[idx].nPadConfigMode);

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

        i2cId = HAL_SENSOR_GetI2CMaster(idx, eBusIf, 0);
        CamProcSeqPrintf(m, "i2cId group:%d If:%d Id:%d\n", idx, eBusIf, i2cId);

        if (eBusIf == CUS_SENIF_BUS_MIPI && !(idx & 1))
            HAL_CSI_ShowLaneInfo(m, idx);
    }

    return 0;
}
