#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "drv_gpio_io.h"
#include "../../../../../../interface/include/sensor/drv_ss_cus_sensor.h"
#include "../../../../drv/inc/sensorif/drv_sensor_os.h"
#include "../../../../drv/inc/sensorif/sensorif_log.h"
#include "../../../pub/hal_csi_pub.h"
#include "../../../pub/hal_sensor_if_pub.h"
#include "../inc/hal_sensor_if.h"
#include "../inc/reg_block.h"
#include "../inc/reg_chiptop.h"
#include "../inc/reg_isp_vif.h"
#include "../inc/reg_padgpio.h"
#include "../inc/reg_padtop.h"

#define SNR_PAD_NUM      3
#define SNR_I2C_BUS_NUM  4
#define SNR_MCLK_ID_NUM  2
#define SNR_VIF_CH_SIZE  0x200
#define SNR_PCLK_2X2LANE 1

#define SNR_DATA_PAD_IE(io, ie) \
    do \
    { \
        pstPadGpio[REG_PADGPIO_SR_IO00 + (io)].reg_gpio_mode = 1; \
        pstPadGpio[REG_PADGPIO_SR_IO00 + (io)].reg_ie = (ie); \
        pstPadGpio[REG_PADGPIO_SR_IO00 + (io)].reg_pe = (ie); \
        pstPadGpio[REG_PADGPIO_SR_IO00 + (io)].reg_ie_hs = (ie); \
    } while (0)

void *HalSnrGetHandle(SnrHandleId_e nHandleId);

SnrPadConfig_t SnrPadModeAttr[E_SNR_PADMODE_MAX] = {
    {0, "snr_sr0_par_mode"},      {0, "snr_sr0_par_rst_mode"},  {0, "snr_sr0_par_pdn_mode"},  {0, "snr_sr0_par_mclk_mode"},
    {0, "snr_sr0_mipi_mode"},     {0, "snr_sr0_mipi_rst_mode"}, {0, "snr_sr0_mipi_pdn_mode"}, {0, "snr_sr0_mipi_mclk_mode"},
    {0, "snr_sr2_mipi_mode"},     {0, "snr_sr2_mipi_rst_mode"}, {0, "snr_sr2_mipi_pdn_mode"}, {0, "snr_sr2_mipi_mclk_mode"},
};

static SnrHandle_t SnrHandle[E_SNR_HANDLE_ID_MAX] = {
    {NULL, 0x1f207c00, 0x200}, {NULL, 0x1f207800, 0x200}, {NULL, 0x1f226600, 0x200}, {NULL, 0x1f203c00, 0x200}, {NULL, 0x1f261000, 0x800},
};

s32 SensorI2cMaster[6][4] = {
    {0, 1, 0, 2},
    {1, 2, 1, 2},
    {0, 0, 0, 2},
    {0, 0, 2, 2},
    {0, 0, 2, 2},
    {3, 0, 0, 2},
};

u8 SensorI2cPadMux[SNR_I2C_BUS_NUM] = {0xf, 0xf, 0x1, 0xf};

u32 g_u8VcmI2cMaster[SNR_PAD_NUM] = {0, 1, 2};

s32 SnrRstGpio[SNR_PAD_NUM] = {-1, -1, -1};

s32 SnrPdnGpio[SNR_PAD_NUM] = {-1, -1, -1};

static u32 SnrGroupId[SNR_PAD_NUM] = {0, 0xff, 1};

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
    return SnrHandle[nHandleId].nHandle;
}

static void HalSnrSetMipiPad(u32 nGroup, u32 nMode)
{
    volatile reg_padtop *pstPadTopHandle = HalSnrGetHandle(E_SNR_HANDLE_PADTOP);

    if (HalCsiGetLaneNum(0) == 2)
    {
        if (nGroup == 0)
            pstPadTopHandle->reg_sr01_mipi_mode = nMode;
        else if (nGroup == 2)
            pstPadTopHandle->reg_sr00_mipi_mode = nMode;
    }
    else if (HalCsiGetLaneNum(0) == 4)
    {
        pstPadTopHandle->reg_sr0_mipi_mode = nMode;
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
        CamOsPrintf("[%s] Error, No such sensor pad %d\n", __FUNCTION__, nSNRPadID);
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
        CamOsPrintf("[%s] Error, No such sensor pad %d\n", __FUNCTION__, nSNRPadID);
        break;
    }
}

static void HalSnrSetMclkMode(u32 nSNRPadID, u8 nMode)
{
    volatile reg_padtop *pstPadTopHandle;
    u8 u8LaneNum;

    if (nSNRPadID >= SNR_PAD_NUM)
    {
        CamOsPrintf("[%s] err, over VIF sensor number \n", __FUNCTION__);
        return;
    }

    pstPadTopHandle = HalSnrGetHandle(E_SNR_HANDLE_PADTOP);

    u8LaneNum = HalCsiGetLaneNum(0);

    if ((u8LaneNum == 2 && nSNRPadID == 2) || (u8LaneNum != 2 && nSNRPadID == 0))
        pstPadTopHandle->reg_sr00_mclk_mode = nMode;
    else if ((u8LaneNum == 2 && nSNRPadID == 0) || (u8LaneNum != 2 && nSNRPadID == 2))
        pstPadTopHandle->reg_sr01_mclk_mode = nMode;
    else
        CamOsPrintf("[%s] Error, No such sensor pad %d\n", __FUNCTION__, nSNRPadID);
}

s32 HalSnrSetPadMode(u8 nModeId, u32 mode)
{
    if (nModeId >= E_SNR_PADMODE_MAX)
        return -1;

    SnrPadModeAttr[nModeId].nPadConfigMode = mode;

    return 0;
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
    if (nI2C_Bus < 0 || nI2C_Bus >= SNR_I2C_BUS_NUM)
        return -1;

    SensorI2cPadMux[nI2C_Bus] = nI2CPadmux;

    return 0;
}

s8 HalSensorGetI2CPadmux(s32 nI2C_Bus)
{
    if (nI2C_Bus < 0 || nI2C_Bus >= SNR_I2C_BUS_NUM)
        return -1;

    return SensorI2cPadMux[nI2C_Bus];
}

s32 HalSensorSetI2CSpeed(s32 nI2C_Bus, u32 nI2CSpeed)
{
    if (nI2C_Bus < 0 || nI2C_Bus >= SNR_I2C_BUS_NUM)
        return -1;

    SensorI2cSpeed[nI2C_Bus] = nI2CSpeed;

    return 0;
}

u32 HalSensorGetI2CSpeed(s32 nI2C_Bus)
{
    if (nI2C_Bus < 0 || nI2C_Bus >= SNR_I2C_BUS_NUM)
        return -1;

    return SensorI2cSpeed[nI2C_Bus];
}

s32 HalVcmSetI2CMaster(u32 nGroup, u32 nI2CMaster)
{
    if (nGroup >= SNR_PAD_NUM)
        return -1;

    g_u8VcmI2cMaster[nGroup] = nI2CMaster;

    return 0;
}

s32 HalVcmGetI2CMaster(u32 nGroup)
{
    if (nGroup >= SNR_PAD_NUM)
        return -1;

    return g_u8VcmI2cMaster[nGroup];
}

s32 HalSnrRegBankAddrMap(void)
{
    u32 nHandleID;
    void *pHandle;

    for (nHandleID = 0; nHandleID < E_SNR_HANDLE_ID_MAX; nHandleID++)
    {
        if (SnrHandle[nHandleID].nBasePA && !SnrHandle[nHandleID].nHandle)
        {
            pHandle = CamOsIoremap(SnrHandle[nHandleID].nBasePA, SnrHandle[nHandleID].nSize);
            if (pHandle)
            {
                SnrHandle[nHandleID].nHandle = pHandle;
            }
            else
            {
                CamOsPrintf("Reg Address ioremap fail!\n");
                return -1;
            }
        }
    }

    if (HalCsiGetLaneNum(0) == 2)
    {
        volatile reg_isp_vif *pstVif = HalSnrGetHandle(E_SNR_HANDLE_VIF);

        pstVif->reg_vif_ch0_sw_used0 = SNR_PCLK_2X2LANE;
    }

    return 0;
}

void HalSnrRegBankAddrUnmap(void)
{
    u32 nHandleID;

    for (nHandleID = 0; nHandleID < E_SNR_HANDLE_ID_MAX; nHandleID++)
    {
        if (SnrHandle[nHandleID].nHandle)
        {
            SensorIoUnmap(SnrHandle[nHandleID].nHandle);
            SnrHandle[nHandleID].nHandle = NULL;
        }
    }
}

s32 HalSnrSetRstGpio(u32 nSNRPadID, s32 nGpio)
{
    if (nSNRPadID >= SNR_PAD_NUM)
        return -1;

    SnrRstGpio[nSNRPadID] = nGpio;

    return 0;
}

s32 HalSnrGetRstGpio(u32 nSNRPadID)
{
    return SnrRstGpio[nSNRPadID];
}

s32 HalSnrSetPdnGpio(u32 nSNRPadID, s32 nGpio)
{
    if (nSNRPadID >= SNR_PAD_NUM)
        return -1;

    SnrPdnGpio[nSNRPadID] = nGpio;

    return 0;
}

s32 HalSnrGetPdnGpio(u32 nSNRPadID)
{
    return SnrPdnGpio[nSNRPadID];
}

s32 HalSnrSetRstPolMode(u32 nSNRPadID, u32 nPol)
{
    if (nSNRPadID < SNR_PAD_NUM)
        SnrRstPol[nSNRPadID] = nPol;

    return 0;
}

u8 HalSnrGetRstPolMode(u32 nSNRPadID)
{
    return SnrRstPol[nSNRPadID];
}

s32 HalSnrSetPdnPolMode(u32 nSNRPadID, u32 nPol)
{
    if (nSNRPadID < SNR_PAD_NUM)
        SnrPdnPol[nSNRPadID] = nPol;

    return 0;
}

u8 HalSnrGetPdnPolMode(u32 nSNRPadID)
{
    return SnrPdnPol[nSNRPadID];
}

void HalSnrSetParaPinMSBShift(u32 nSNRPadID, u32 ShiftBit)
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

    SnrParallelMsbShift[nSNRPadID] = ePixelBitShift;
}

u32 HalSnrGetParaPinMSBShift(u32 nSNRPadID)
{
    return nSNRPadID < SNR_PAD_NUM ? SnrParallelMsbShift[nSNRPadID] : E_SENSOR_PIXEL_SHIFT_OFF;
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
        SNR_LOG(SNR_LOG_ERR, "[%s](%d) Invalid sensor pad for MCLK.", __FUNCTION__, 348);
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
        CamOsPrintf("Unsupported mclk handler id:%d", u32MclkHandleID);
        break;
    }

    return u32MclkMax;
}

void HalSnrSetAllPadIn(u32 nSNRPadID, u8 bEnable)
{
    volatile reg_chiptop *pstChipTop = HalSnrGetHandle(E_SNR_HANDLE_CHIPTOP);

    switch (nSNRPadID)
    {
    case 0:
        pstChipTop->reg_all_pad_in = bEnable;
        break;
    case 1:
        pstChipTop->reg_all_pad_in = bEnable;
        break;
    case 2:
        pstChipTop->reg_all_pad_in = bEnable;
        break;
    case 3:
        pstChipTop->reg_all_pad_in = bEnable;
        break;
    default:
        CamOsPrintf("[%s] err, over VIF group number \n", __FUNCTION__);
        break;
    }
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
                CamOsPrintf("[%s] Error, No such sensor pad %d\n", __FUNCTION__, nSNRPadID);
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
        CamOsPrintf("[sensor] rst %d pol %d\n", HalSnrGetRstGpio(nSNRPadID), OnOff);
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
            CamOsPrintf("[%s] Error, No such sensor pad %d\n", __FUNCTION__, nSNRPadID);
            return -1;
        }

        pPadVifHnd->reg_vif_ch0_sensor_pwrdn = OnOff;
    }
    else
    {
        CamOsPrintf("[sensor] pdn %d pol %d\n", HalSnrGetPdnGpio(nSNRPadID), OnOff);
        camdriver_gpio_request(NULL, HalSnrGetPdnGpio(nSNRPadID));
        camdriver_gpio_direction_output(NULL, HalSnrGetPdnGpio(nSNRPadID), OnOff);
    }

    return 0;
}

void HalSnrSetVifPclkSource(u32 nSNRPadID, SnrPclk_e eClk, u8 inverse, u8 gating)
{
    volatile reg_block *pPclk = HalSnrGetHandle(E_SNR_HANDLE_BLOCK);
    volatile reg_isp_vif *pstVif = HalSnrGetHandle(E_SNR_HANDLE_VIF);
    u32 clk;
    u32 group;

    if (nSNRPadID == 0)
        group = 0;
    else if (nSNRPadID == 2)
        group = 1;
    else
        group = eClk;

    clk = (gating & 1) | (eClk << 2) | ((inverse & 1) << 1);

    if (pstVif->reg_vif_ch0_sw_used0 == SNR_PCLK_2X2LANE)
        group = 1 - group;

    switch (group)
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

s32 HalSnrDataIeConfig(u32 nSNRPadID, u8 u8Ie)
{
    volatile reg_padtop *pstPadTopHandle = HalSnrGetHandle(E_SNR_HANDLE_PADTOP);
    volatile reg_padgpio *pstPadGpio = HalSnrGetHandle(E_SNR_HANDLE_PADGPIO);

    switch (nSNRPadID)
    {
    case 0:
        if (HalCsiGetLaneNum(0) == 4 && pstPadTopHandle->reg_sr0_mipi_mode == 1)
        {
            SNR_DATA_PAD_IE(1, u8Ie);
            SNR_DATA_PAD_IE(2, u8Ie);
            SNR_DATA_PAD_IE(3, u8Ie);
            SNR_DATA_PAD_IE(4, u8Ie);
            SNR_DATA_PAD_IE(5, u8Ie);
            SNR_DATA_PAD_IE(6, u8Ie);
            SNR_DATA_PAD_IE(7, u8Ie);
            SNR_DATA_PAD_IE(8, u8Ie);
            SNR_DATA_PAD_IE(9, u8Ie);
            SNR_DATA_PAD_IE(10, u8Ie);
        }
        else if (HalCsiGetLaneNum(0) == 4 && pstPadTopHandle->reg_sr0_mipi_mode == 2)
        {
            SNR_DATA_PAD_IE(2, u8Ie);
            SNR_DATA_PAD_IE(3, u8Ie);
            SNR_DATA_PAD_IE(4, u8Ie);
            SNR_DATA_PAD_IE(5, u8Ie);
            SNR_DATA_PAD_IE(6, u8Ie);
            SNR_DATA_PAD_IE(7, u8Ie);
            SNR_DATA_PAD_IE(8, u8Ie);
            SNR_DATA_PAD_IE(9, u8Ie);
            SNR_DATA_PAD_IE(10, u8Ie);
            SNR_DATA_PAD_IE(11, u8Ie);
        }
        else if (HalCsiGetLaneNum(0) == 2 && pstPadTopHandle->reg_sr01_mipi_mode == 1)
        {
            SNR_DATA_PAD_IE(0, u8Ie);
            SNR_DATA_PAD_IE(1, u8Ie);
            SNR_DATA_PAD_IE(2, u8Ie);
            SNR_DATA_PAD_IE(3, u8Ie);
            SNR_DATA_PAD_IE(4, u8Ie);
            SNR_DATA_PAD_IE(5, u8Ie);
        }
        else if (HalCsiGetLaneNum(0) == 2 && pstPadTopHandle->reg_sr0_mipi_mode == 3)
        {
            SNR_DATA_PAD_IE(1, u8Ie);
            SNR_DATA_PAD_IE(2, u8Ie);
            SNR_DATA_PAD_IE(3, u8Ie);
            SNR_DATA_PAD_IE(4, u8Ie);
            SNR_DATA_PAD_IE(5, u8Ie);
            SNR_DATA_PAD_IE(6, u8Ie);
        }
        else if (HalCsiGetLaneNum(0) == 1 && pstPadTopHandle->reg_sr0_mipi_mode == 5)
        {
            SNR_DATA_PAD_IE(0, u8Ie);
            SNR_DATA_PAD_IE(1, u8Ie);
            SNR_DATA_PAD_IE(2, u8Ie);
            SNR_DATA_PAD_IE(3, u8Ie);
        }
        break;
    case 2:
        if (HalCsiGetLaneNum(2) == 2 && pstPadTopHandle->reg_sr00_mipi_mode == 1)
        {
            SNR_DATA_PAD_IE(6, u8Ie);
            SNR_DATA_PAD_IE(7, u8Ie);
            SNR_DATA_PAD_IE(8, u8Ie);
            SNR_DATA_PAD_IE(9, u8Ie);
            SNR_DATA_PAD_IE(10, u8Ie);
            SNR_DATA_PAD_IE(11, u8Ie);
        }
        break;
    default:
        CamOsPrintf("[%s] Warning, No such group %d\n", __FUNCTION__, nSNRPadID);
        break;
    }

    return 0;
}

s32 HalSnrSetIoPad(u32 nSNRPadID, u32 eBusType, u32 nPara)
{
    s32 ret = 0;

    switch (nSNRPadID)
    {
    case 0:
        switch (eBusType)
        {
        case CUS_SENIF_BUS_MIPI:
            HalSnrSetMipiPad(nSNRPadID, HalSnrGetPadMode(E_SNR_PADMODE_SR0_MIPI));
            HalSnrSetPdnMode(nSNRPadID, HalSnrGetPadMode(E_SNR_PADMODE_SR0_MIPI_PDN));
            HalSnrSetRstMode(nSNRPadID, HalSnrGetPadMode(E_SNR_PADMODE_SR0_MIPI_RST));
            HalSnrSetMclkMode(nSNRPadID, HalSnrGetPadMode(E_SNR_PADMODE_SR0_MIPI_MCLK));
            HalSnrDataIeConfig(nSNRPadID, 0);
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
            HalSnrSetMipiPad(nSNRPadID, HalSnrGetPadMode(E_SNR_PADMODE_SR2_MIPI));
            HalSnrSetPdnMode(nSNRPadID, HalSnrGetPadMode(E_SNR_PADMODE_SR2_MIPI_PDN));
            HalSnrSetRstMode(nSNRPadID, HalSnrGetPadMode(E_SNR_PADMODE_SR2_MIPI_RST));
            HalSnrSetMclkMode(nSNRPadID, HalSnrGetPadMode(E_SNR_PADMODE_SR2_MIPI_MCLK));
            HalSnrDataIeConfig(nSNRPadID, 0);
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

s32 HalSnrGetGroupIdBySnrPadId(u32 nSNRPadID, u32 *group)
{
    if (nSNRPadID < SNR_PAD_NUM)
    {
        *group = SnrGroupId[nSNRPadID];
        return 0;
    }

    CamOsPrintf("[%s] Error, No such sensor pad %d\n", __FUNCTION__, nSNRPadID);

    return -1;
}

s32 HalSnrSetGroupIdBySnrPadId(u32 nSNRPadID, u32 group)
{
    if (nSNRPadID < SNR_PAD_NUM)
    {
        SnrGroupId[nSNRPadID] = group;
        return 0;
    }

    CamOsPrintf("[%s] Error, No such vif group %d\n", __FUNCTION__, group);

    return -1;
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
