#include <linux/gpio/driver.h>
#include "cam_os_wrapper.h"
#include "mdrv_padmux.h"
#include "mdrv_gpio_io.h"
#include "../pub/vif_datatype.h"
#include "../pub/hal_vif_reg.h"
#include "../inc/arch/infinity6e_reg_isp_vif.h"
#include "../inc/arch/infinity6e_reg_padtop.h"
#include "../inc/arch/infinity6e_reg_chiptop.h"
#include "../inc/arch/infinity6e_reg_clkgen.h"
#include "../inc/arch/infinity6e_reg_block.h"
#include "../../../drv/inc/vif_common.h"
#include "../../../drv/inc/vif_log.h"
#include "../../../../isp/isrcb/drv/pub/drv_isrcb.h"
#include "../../../../../include/common/mhal_common.h"
#include "../inc/arch/infinity6e_reg_isp0.h"
#include "../../../common/isp_sys_api_vif.h"
#include "../../../drv/inc/drv_vif.h"

#define VIF_MCLK_37P125M 37125

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

void HalVifSetHandle(VifHandleId_e nHandleId, u32 nHandle);
u32 HalVifGetHandle(VifHandleId_e nHandleId);
u32 HalVifGetHandleSize(VifHandleId_e nHandleId);
u32 HalVifGetHandleBasePA(VifHandleId_e nHandleId);
void HalVifSetVifSnrPadMode(u8 nModeId, u8 nMode);
u8 HalVifGetVifSnrPadMode(u8 nModeId);
void HalVifSetVifSnrMclkMode(u32 nSNRPadID, u8 nMode);
void HalVifSetVifSnrPdnMode(u8 nMode);
void HalVifSetVifSnrRstMode(u32 nSNRPadID, u8 nMode);
void HalVifSetMCLKSupport(u32 nSNRPadID, u32 nMclk, u8 nSupport);
s32 HalVifGetMCLKSupport(u32 nSNRPadID, u32 nMclk);
s32 HalVif_ChnID2PhyChn(u32 nChnID, u32 *nPhyChn);
s32 HalVif_PhyChn2ChnID(u32 nPhyChn, u32 *nChnID);
s32 HalVif_ChnID2DevID(u32 nChnID, u32 *nDevID);
s32 HalVif_DevID2ChnID(u32 nDevID, u32 *nChnID);
s32 HalVif_GetChnBySNRPadID(u32 nSNRPadID, u32 *nPhyChn);
s32 HalVifSetChnBaseAddr(VIF_CHANNEL_e ch);
void HalVifSetParallelPad(u32 nSNRPadID, u32 nMode);
void HalVifSetMIPIPad(u32 nGroup, u32 nMode);
void HalVifSetBT656Pad(u32 nGroup, u32 nMode);
void HalVifSetVifSnrCtrlMode(u32 nGroup, u32 nMode);
void HalVifSetAllPadIn(u32 nGroup, u32 nMode);
void HalVif_SensorSWReset(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_IFStatusReset(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_SensorReset(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_SensorPowerDown(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
s32 HalVifDataIeConfig(u32 group, u32 nValue);
void HalVif_Ccir8BitDataPadConfig(VIF_CHANNEL_e ch, u32 nValue);
void HalVif_Ccir16BitDataPadConfig(VIF_CHANNEL_e ch, u32 nValue);
void HalVif_CcirCtrlPadConfig(VIF_CHANNEL_e ch, u32 nValue);
void HalVif_CcirPclkPadConfig(VIF_CHANNEL_e ch, u32 nValue);
void HalVif_ChannelAlignment(VIF_CHANNEL_e ch);
void HalVif_SensorChannelEnable(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_HDRen(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_HDRSelect(VIF_CHANNEL_e ch, VIF_HDR_SOURCE_e src);
VIF_ONOFF_e HalVif_SensorMask(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
u32 HalVif_GetSensorMask(VIF_CHANNEL_e ch);
void HalVif_IfDeMode(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_EnSWStrobe(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_SWStrobe(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_StrobePolarity(VIF_CHANNEL_e ch, VIF_STROBE_POLARITY_e polarity);
void HalVif_StrobeStart(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_StrobeRef(VIF_CHANNEL_e ch, VIF_STROBE_VERTICAL_START_e startType);
void HalVif_StrobeEnd(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_EnHWStrobe(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_HWStrobeCNT(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_HWLongStrobeEndRef(VIF_CHANNEL_e ch, VIF_STROBE_VERTICAL_START_e startType);
void HalVif_HWStrobeMode(VIF_CHANNEL_e ch, VIF_STROBE_MODE_e strobMode);
void HalVif_SensorFormatLeftSht(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_SensorBitSwap(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_SensorHsyncPolarity(VIF_CHANNEL_e ch, VIF_SENSOR_POLARITY_e polarity);
void HalVif_SensorVsyncPolarity(VIF_CHANNEL_e ch, VIF_SENSOR_POLARITY_e polarity);
void HalVif_SensorHsyncPolarityBt656(VIF_CHANNEL_e ch, VIF_SENSOR_POLARITY_e polarity);
void HalVif_SensorVsyncPolarityBt656(VIF_CHANNEL_e ch, VIF_SENSOR_POLARITY_e polarity);
void HalVif_SensorPclkPolarity(VIF_CHANNEL_e ch, VIF_SENSOR_POLARITY_e polarity);
void HalVif_SensorFormat(VIF_CHANNEL_e ch, VIF_SENSOR_FORMAT_e format);
void HalVif_SelectSource(VIF_CHANNEL_e ch, VIF_CHANNEL_SOURCE_e src);
void HalVif_SensorRgbIn(VIF_CHANNEL_e ch, VIF_SENSOR_INPUT_FORMAT_e format);
void HalVif_SensorFormatExtMode(VIF_CHANNEL_e ch, VIF_SENSOR_BIT_MODE_e mode);
void HalVif_SensorYc16Bit(VIF_CHANNEL_e ch, VIF_SENSOR_YC_INPUT_FORMAT_e format);
void HalVif_SensorVsDly(VIF_CHANNEL_e ch, VIF_SENSOR_VS_DELAY_e delay);
void HalVif_SensorHsDly(VIF_CHANNEL_e ch, VIF_SENSOR_HS_DELAY_e delay);
void HalVif_Bt656Yc16bitMode(VIF_CHANNEL_e ch, VIF_SENSOR_BT656_FORMAT_e format);
void HalVif_Bt1120Yc16bitMode(VIF_CHANNEL_e ch, VIF_SENSOR_BT656_FORMAT_e format);
void HalVif_Bt656Chanel(VIF_CHANNEL_e ch, u32 bt656_ch);
u8 HalVif_Bt656Field(VIF_CHANNEL_e ch);
void HalVIFLogDbgSel(u32 sel);
void HalVif_CaptureEn(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_IrqMask(VIF_CHANNEL_e ch, u32 mask);
void HalVif_IrqUnMask(VIF_CHANNEL_e ch, u32 mask);
u16 HalVif_IrqMaskGet(VIF_CHANNEL_e ch);
void HalVif_IrqForce(VIF_CHANNEL_e ch, u32 mask);
void HalVif_IrqClr(VIF_CHANNEL_e ch, u32 mask);
void HalVif_IrqClr1(VIF_CHANNEL_e ch, u32 mask);
u32 HalVif_IrqFinalStatus(VIF_CHANNEL_e ch);
u32 HalVif_IrqRawStatus(VIF_CHANNEL_e ch);
void HalVif_Crop(VIF_CHANNEL_e ch, u32 x, u32 y, u32 width, u32 height);
void HalVif_PixCropStart(VIF_CHANNEL_e ch, u32 crop_start);
void HalVif_PixCropEnd(VIF_CHANNEL_e ch, u32 crop_end);
void HalVif_CropEnable(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_LineCropStart(VIF_CHANNEL_e ch, u32 crop_start);
void HalVif_LineCropEnd(VIF_CHANNEL_e ch, u32 crop_end);
u32 HalVif_GetLineCropEnd(VIF_CHANNEL_e ch);
void HalVif_Vif2IspLineCnt0(VIF_CHANNEL_e ch, u32 LineCnt);
void HalVif_Vif2IspLineCnt1(VIF_CHANNEL_e ch, u32 LineCnt);
void HalVif_LiSt(VIF_CHANNEL_e ch, u32 line);
void HalVif_LiCh(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_LiModeEn(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_LiEnd(VIF_CHANNEL_e ch, u32 line);
void HalVif_TotalPixelCount(VIF_CHANNEL_e ch, u32 pixel_cnt);
void HalVif_TotalLineCount(VIF_CHANNEL_e ch, u32 line_cnt);
void HalVif_PatTgenEn(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_PatDgenEn(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_PatHsgenEn(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_PatDgenRst(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_PatSensorArray(VIF_CHANNEL_e ch, VIF_BAYER_MODE_e bayer);
void HalVif_PatDeRate(VIF_CHANNEL_e ch, int rate);
void HalVif_PatImgWidthM1(VIF_CHANNEL_e ch, u32 width);
void HalVif_PatImgHeightM1(VIF_CHANNEL_e ch, u32 height);
void HalVif_PatVsLine(VIF_CHANNEL_e ch, u32 line);
void HalVif_PatHsPxl(VIF_CHANNEL_e ch, u32 pixel);
void HalVif_PatHblank(VIF_CHANNEL_e ch, u32 blankTime);
void HalVif_PatVblank(VIF_CHANNEL_e ch, u32 blankTime);
void HalVif_PatBlkWidthM1(VIF_CHANNEL_e ch, u32 width);
void HalVif_PatBlkHeightM1(VIF_CHANNEL_e ch, u32 height);
void HalVif_PatColorInitIdx(VIF_CHANNEL_e ch, u32 colorBarIndex);
void HalVif_PatColorPercent(VIF_CHANNEL_e ch, u32 colorPercent);
void HalVif_PatFrmChgRate(VIF_CHANNEL_e ch, u32 changeRate);
void HalVif_PatFrmChgX(VIF_CHANNEL_e ch, u32 shiftPixel);
void HalVif_PatFrmChgY(VIF_CHANNEL_e ch, u32 shiftPixel);
void HalVif_InputHsCnt(VIF_CHANNEL_e ch, u32 HSYNCCnt);
void HalVif_InputDeCnt(VIF_CHANNEL_e ch, u32 DECnt);
void HalVif_BT656InputSelect(VIF_CHANNEL_e ch, u32 bt656_input_sel);
void HalVif_BT656ChannelDetectEnable(VIF_CHANNEL_e ch, VIF_ONOFF_e bt656ch_det_en);
void HalVif_BT656ChannelDetectSelect(VIF_CHANNEL_e ch, VIF_BT656_CHANNEL_SELECT_e bt656ch_det_sel);
void HalVif_BT656BitSwap(VIF_CHANNEL_e ch, u32 bt656_bit_swap);
void HalVif_BT656VSDelay(VIF_CHANNEL_e ch, VIF_BT656_VSYNC_DELAY_e bt656_vs_delay);
void HalVif_BT656HsyncInvert(VIF_CHANNEL_e ch, u32 bt656_hsync_inv);
void HalVif_BT656VsyncInvert(VIF_CHANNEL_e ch, u32 bt656_vsync_inv);
void HalVif_BT656ClampEnable(VIF_CHANNEL_e ch, u32 bt656_clamp_en);
u32 HalVif_Bt656DetStatus0(VIF_CHANNEL_e ch);
u32 HalVif_Bt656DetStatus1(VIF_CHANNEL_e ch);
void HalVif_BT656VerticalCropSize(VIF_CHANNEL_e ch, u32 bt656_vertical_crop_size);
void HalVif_BT656HorizontalCropSize(VIF_CHANNEL_e ch, u32 bt656_horizontal_crop_size);
void HalVif_SetPclkSource(VIF_CHANNEL_e ch, VifPclk_e eClk, u8 inverse, u8 gating);
void HalVif_BT656SE1MX(u32 nGroup);
void HalVif_BT656DE2MX(u32 nGroup);
void HalVif_BT656SE2MX(u32 nGroup);
void HalVif_ParallelPclkSrc(u32 nGroup, u32 nChn);
s32 HalVif_ConvertMCLK(u32 nMclk, VifMclk_e *eMclk);
void HalVif_SetMCLK(u32 nSNRPadID, u8 nGating, u32 nMclk);
s32 HalVif_QueryMCLK(u32 nSNRPadID, u32 nMclk);
void HalVif_EnableParallelIF(VIF_CHANNEL_e ch, u8 en);
void HalVif_GetVifInfo(VIF_CHANNEL_e ch, VifInfo_t *info);
void HalVif_GlobalInit(void);
u16 HalVif_FrameStartIrqFinalStatus(void);
void HalVif_FrameStartIrqMask(u16 ch_bitmask, u8 on_off);
void HalVif_FrameStartIrqClr(u16 ch_bitmask);
void HalVif_FrameMask(VIF_CHANNEL_e ch, VIF_FrameRate_e u32Chnfps);
s32 HalVif_SetIOPad(u32 nSNRPadID, u32 eBusType, u32 nPara);
void HalVif_IspClkCtrl(VifClkgenIsp_e nFreq, u8 nEn);
int HalVif_ShowInfo(VIF_CHANNEL_e ch, char *sBuf, unsigned int nStrLen);
int HalVif_GetInfo(VIF_CHANNEL_e ch, HalVifInfo_t *pInfo);

volatile u32 *g_VIFReg[3];

VifHandle_t g_tVifHandle[11] = {
    {0, 0x1F260800, 1536},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0, 0x1F207800, 512},
    {0, 0x1F226600, 512},
    {0, 0x1F207000, 512},
    {0, 0x1F000000, 0x400000},
    {0, 0x1F203C00, 512},
};

VifPadConfig_t g_VifSnrPadMode[18] = {
    {0, "vif_sr0_par_mode"},
    {0, "vif_sr0_parallel_rst_mode"},
    {0, "vif_sr0_parallel_pdn_mode"},
    {0, "vif_sr0_mipi_mode"},
    {0, "vif_sr0_mipi_rst_mode"},
    {0, "vif_sr0_mipi_pdn_mode"},
    {0, "vif_sr0_mipi_ctrl_mode"},
    {0, "vif_sr0_bt656_mode"},
    {0, "vif_sr1_par_mode"},
    {0, "vif_sr1_mipi_mode"},
    {0, "vif_sr1_mipi_ctrl_mode"},
    {0, "vif_sr1_bt656_mode"},
    {0, "vif_sr1_mclk_mode"},
    {0, "vif_sr1_rst_mode"},
    {0, "vif_sr2_mipi_mode"},
    {0, "vif_sr2_mipi_ctrl_mode"},
    {0, "vif_sr2_mclk_mode"},
    {0, "vif_sr2_rst_mode"},
};

u8 g_VifMclkSupport_37125[3];

u32 g_snr_gpio_puse[1];

static u8 gMaskInit[3] = {1, 1, 1};

volatile u32 ulgvif_def_mask[3] = {0x1fe, 0x1fe, 0x1fe};

const char *_StrVifSrc[6] = {"MIPI0", "MIPI1", "MIPI2", "PARALLEL0", "PARALLEL1", "BT656"};
const char _PixFmt[4] = {8, 10, 16, 12};
const char *_InputFmt[2] = {"YUV422", "RGB"};

void HalVifSetHandle(VifHandleId_e nHandleId, u32 nHandle)
{
    g_tVifHandle[nHandleId].nHandle = nHandle;
}

u32 HalVifGetHandle(VifHandleId_e nHandleId)
{
    return g_tVifHandle[nHandleId].nHandle;
}

u32 HalVifGetHandleSize(VifHandleId_e nHandleId)
{
    return g_tVifHandle[nHandleId].nSize;
}

u32 HalVifGetHandleBasePA(VifHandleId_e nHandleId)
{
    return g_tVifHandle[nHandleId].nBasePA;
}

void HalVifSetVifSnrPadMode(u8 nModeId, u8 nMode)
{
    g_VifSnrPadMode[nModeId].nPadConfigMode = nMode;
}

u8 HalVifGetVifSnrPadMode(u8 nModeId)
{
    return g_VifSnrPadMode[nModeId].nPadConfigMode;
}

void HalVifSetVifSnrMclkMode(u32 nSNRPadID, u8 nMode)
{
    volatile infinity6e_reg_padtop *pPadTopHnd = (volatile infinity6e_reg_padtop *)HalVifGetHandle(VIF_HANDLE_PADTOP);

    switch (nSNRPadID)
    {
        case 0:
            pPadTopHnd->reg_sr00_mclk_mode = nMode;
            break;
        case 1:
            pPadTopHnd->reg_sr1_mclk_mode = nMode;
            break;
        case 2:
            pPadTopHnd->reg_sr01_mclk_mode = nMode;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF sensor number \n", __func__);
            break;
    }
}

void HalVifSetVifSnrPdnMode(u8 nMode)
{
    volatile infinity6e_reg_padtop *pPadTopHnd = (volatile infinity6e_reg_padtop *)HalVifGetHandle(VIF_HANDLE_PADTOP);

    pPadTopHnd->reg_sr00_pdn_mode = nMode;
}

void HalVifSetVifSnrRstMode(u32 nSNRPadID, u8 nMode)
{
    volatile infinity6e_reg_padtop *pPadTopHnd = (volatile infinity6e_reg_padtop *)HalVifGetHandle(VIF_HANDLE_PADTOP);

    switch (nSNRPadID)
    {
        case 0:
            pPadTopHnd->reg_sr00_rst_mode = nMode;
            break;
        case 1:
            pPadTopHnd->reg_sr1_rst_mode = nMode;
            break;
        case 2:
            pPadTopHnd->reg_sr01_rst_mode = nMode;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF sensor number \n", __func__);
            break;
    }
}

void HalVifSetMCLKSupport(u32 nSNRPadID, u32 nMclk, u8 nSupport)
{
    u32 uVar1;

    if (nSNRPadID < 3)
    {
        if (nMclk == 0x9105)
        {
            g_VifMclkSupport_37125[nSNRPadID] = nSupport;
        }
        else
        {
            uVar1 = VIFLogGetEn();
            if (uVar1 & 0x8)
            {
                CamOsPrintf("[VIF] Invalid VIF MCLK.");
                return;
            }
        }
    }
}

s32 HalVifGetMCLKSupport(u32 nSNRPadID, u32 nMclk)
{
    u32 uVar1;

    if (nSNRPadID < 3)
    {
        if (nMclk == 0x9105)
        {
            return -(u32)(g_VifMclkSupport_37125[nSNRPadID] == 0);
        }
        uVar1 = VIFLogGetEn();
        if (uVar1 & 0x8)
        {
            CamOsPrintf("[VIF] Invalid VIF MCLK.");
        }
    }
    return -1;
}

s32 HalVif_ChnID2PhyChn(u32 nChnID, u32 *nPhyChn)
{
    switch (nChnID)
    {
        case 0:
            *nPhyChn = 0;
            break;
        case 4:
            *nPhyChn = 1;
            break;
        case 8:
            *nPhyChn = 2;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] Error, No such chn %d\n",__func__,nChnID);
            return -1;
    }
    return 0;
}

s32 HalVif_PhyChn2ChnID(u32 nPhyChn, u32 *nChnID)
{
    switch (nPhyChn)
    {
        case 0:
            *nChnID = 0;
            break;
        case 1:
            *nChnID = 4;
            break;
        case 2:
            *nChnID = 8;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] Error, No such chn %d\n",__func__,nPhyChn);
            return -1;
    }
    return 0;
}

s32 HalVif_ChnID2DevID(u32 nChnID, u32 *nDevID)
{
    switch (nChnID)
    {
        case 0:
            *nDevID = 0;
            break;
        case 4:
            *nDevID = 1;
            break;
        case 8:
            *nDevID = 2;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] Error, No such chn %d\n",__func__,nChnID);
            return -1;
    }
    return 0;
}

s32 HalVif_DevID2ChnID(u32 nDevID, u32 *nChnID)
{
    switch (nDevID)
    {
        case 0:
            *nChnID = 0;
            break;
        case 1:
            *nChnID = 4;
            break;
        case 2:
            *nChnID = 8;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] Error, No such device %d\n",__func__,nDevID);
            return -1;
    }
    return 0;
}

s32 HalVif_GetChnBySNRPadID(u32 nSNRPadID, u32 *nPhyChn)
{
    switch (nSNRPadID)
    {
        case 0:
            *nPhyChn = 0;
            break;
        case 1:
            *nPhyChn = 2;
            break;
        case 2:
            *nPhyChn = 1;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] Error, No such sensor pad %d\n", __func__, nSNRPadID);
            return -1;
    }
    return 0;
}

s32 HalVifSetChnBaseAddr(VIF_CHANNEL_e ch)
{
    switch (ch)
    {
        case VIF_CHANNEL_0:
        case VIF_CHANNEL_1:
            g_VIFReg[ch] = (volatile u32 *)HalVifGetHandle(VIF_HANDLE_VIF1);
            break;
        case VIF_CHANNEL_2:
            g_VIFReg[ch] = (volatile u32 *)(HalVifGetHandle(VIF_HANDLE_VIF1) + 0x200);
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] VIF chanel number %d not support\n", __func__, ch);
            return -2;
    }
    VIFLOG(VIF_LOG_LV_INFO, "[%s] g_VIFReg[%d]: %p\n", __func__, ch, g_VIFReg[ch]);
    return 0;
}

void HalVifSetParallelPad(u32 nSNRPadID, u32 nMode)
{
    volatile infinity6e_reg_padtop *pPadTopHnd = (volatile infinity6e_reg_padtop *)HalVifGetHandle(VIF_HANDLE_PADTOP);

    switch (nSNRPadID)
    {
        case 0:
            pPadTopHnd->reg_sr00_ctrl_mode = 1;
            pPadTopHnd->reg_sr0_bt601_mode = nMode;
            break;
        case 1:
            pPadTopHnd->reg_sr1_ctrl_mode = 1;
            pPadTopHnd->reg_sr1_bt601_mode = nMode;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF sensor number \n", __func__);
            break;
    }
}

void HalVifSetMIPIPad(u32 nGroup, u32 nMode)
{
    volatile infinity6e_reg_padtop *pPadTopHnd = (volatile infinity6e_reg_padtop *)HalVifGetHandle(VIF_HANDLE_PADTOP);

    switch (nGroup)
    {
        case 0:
            pPadTopHnd->reg_sr00_mipi_mode = nMode;
            break;
        case 1:
            pPadTopHnd->reg_sr1_mipi_mode = nMode;
            break;
        case 2:
            pPadTopHnd->reg_sr01_mipi_mode = nMode;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF group number \n", __func__);
            break;
    }
}

void HalVifSetBT656Pad(u32 nGroup, u32 nMode)
{
    volatile infinity6e_reg_padtop *pPadTopHnd = (volatile infinity6e_reg_padtop *)HalVifGetHandle(VIF_HANDLE_PADTOP);

    switch (nGroup)
    {
        case 0:
            pPadTopHnd->reg_sr00_ctrl_mode = 0;
            pPadTopHnd->reg_sr0_bt656_mode = nMode;
            break;
        case 1:
            pPadTopHnd->reg_sr1_ctrl_mode = 0;
            pPadTopHnd->reg_sr1_bt656_mode = nMode;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF group number \n", __func__);
            break;
    }
}

void HalVifSetVifSnrCtrlMode(u32 nGroup, u32 nMode)
{
    volatile infinity6e_reg_padtop *pPadTopHnd = (volatile infinity6e_reg_padtop *)HalVifGetHandle(VIF_HANDLE_PADTOP);

    switch (nGroup)
    {
        case 0:
            pPadTopHnd->reg_sr00_ctrl_mode = nMode;
            break;
        case 1:
            pPadTopHnd->reg_sr1_ctrl_mode = nMode;
            break;
        case 2:
            pPadTopHnd->reg_sr01_ctrl_mode = nMode;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF group number \n", __func__);
            break;
    }
}

void HalVifSetAllPadIn(u32 nGroup, u32 nMode)
{
    volatile infinity6e_reg_chiptop *pChipTopHnd = (volatile infinity6e_reg_chiptop *)HalVifGetHandle(VIF_HANDLE_CHIPTOP);

    switch (nGroup)
    {
        case 0:
        case 1:
        case 2:
            pChipTopHnd->reg_allpad_in = nMode;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF group number \n", __func__);
            break;
    }
}

void HalVif_SensorSWReset(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_sensor_sw_rstz = OnOff;
    else
        pReg->reg_vif_ch1_sensor_sw_rstz = OnOff;
}

void HalVif_IFStatusReset(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_if_state_rst = OnOff;
    else
        pReg->reg_vif_ch1_if_state_rst = OnOff;
}

void HalVif_SensorReset(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[0];
    int pad;
    int mode;

    switch (ch)
    {
        case VIF_CHANNEL_0:
            pReg->reg_sensor00_rst = OnOff;
            break;
        case VIF_CHANNEL_1:
            if (g_snr_gpio_puse[0])
            {
                pad = mdrv_padmux_getpad(g_snr_gpio_puse[0]);
                mode = mdrv_padmux_getmode(g_snr_gpio_puse[0]);
                VIFLOG(VIF_LOG_LV_INFO, "[%s] snr 2 puse %x, gpio pad %d, gpio mode %d\n", __func__, g_snr_gpio_puse[0], pad, mode);
                if (pad == 0xFFFF || mode != 0)
                    VIFLOG(VIF_LOG_LV_ERR, "[%s] No GPIO pin for snr 2 puse %x, gpio pad %d, gpio mode %d\n", __func__, g_snr_gpio_puse[0], pad, mode);
                else
                    camdriver_gpio_set(NULL, pad, OnOff);
            }
            else
                pReg->reg_sensor01_rst = OnOff;
            break;
        case VIF_CHANNEL_2:
            pReg->reg_sensor1_rst = OnOff;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF chanel number \n", __func__);
            break;
    }
}

void HalVif_SensorPowerDown(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[0];

    switch (ch)
    {
        case VIF_CHANNEL_0:
            pReg->reg_sensor00_pwrdn = OnOff;
            break;
        case VIF_CHANNEL_1:
            pReg->reg_sensor01_pwrdn = OnOff;
            break;
        case VIF_CHANNEL_2:
            pReg->reg_sensor1_pwrdn = OnOff;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF chanel number \n", __func__);
            break;
    }
}

s32 HalVifDataIeConfig(u32 group, u32 nValue)
{
    u32 uVar1;
    u32 uVar2;
    u8 bVar3;

    uVar1 = g_tVifHandle[6].nHandle;
    if (group == 1)
    {
        uVar2 = nValue & 1;
        *(volatile u8 *)(g_tVifHandle[6].nHandle + 0x130) = *(volatile u8 *)(g_tVifHandle[6].nHandle + 0x130) & 0xaf | (u8)(uVar2 << 4) | (u8)(uVar2 << 6) ;
        *(volatile u8 *)(uVar1 + 0x134) = *(volatile u8 *)(uVar1 + 0x134) & 0xaf | (u8)(uVar2 << 4) | (u8)(uVar2 << 6);
        *(volatile u8 *)(uVar1 + 0x138) = *(volatile u8 *)(uVar1 + 0x138) & 0xaf | (u8)(uVar2 << 4) | (u8)(uVar2 << 6);
        *(volatile u8 *)(uVar1 + 0x13c) = *(volatile u8 *)(uVar1 + 0x13c) & 0xaf | (u8)(uVar2 << 4) | (u8)(uVar2 << 6);
        *(volatile u8 *)(uVar1 + 0x140) = *(volatile u8 *)(uVar1 + 0x140) & 0xaf | (u8)(uVar2 << 4) | (u8)(uVar2 << 6);
        *(volatile u8 *)(uVar1 + 0x144) = *(volatile u8 *)(uVar1 + 0x144) & 0xaf | (u8)(uVar2 << 4) | (u8)(uVar2 << 6);
        *(volatile u8 *)(uVar1 + 0x148) = *(volatile u8 *)(uVar1 + 0x148) & 0xaf | (u8)(uVar2 << 4) | (u8)(uVar2 << 6);
        *(volatile u8 *)(uVar1 + 0x14c) = *(volatile u8 *)(uVar1 + 0x14c) & 0xaf | (u8)(uVar2 << 4) | (u8)(uVar2 << 6);
        *(volatile u8 *)(uVar1 + 0x150) = *(volatile u8 *)(uVar1 + 0x150) & 0xaf | (u8)(uVar2 << 4) | (u8)(uVar2 << 6);
        *(volatile u8 *)(uVar1 + 0x154) = *(volatile u8 *)(uVar1 + 0x154) & 0xaf | (u8)(uVar2 << 4) | (u8)(uVar2 << 6);
    }
    else if (group == 2)
    {
        uVar2 = nValue & 1;
        *(volatile u8 *)(g_tVifHandle[6].nHandle + 0xd8) = *(volatile u8 *)(g_tVifHandle[6].nHandle + 0xd8) & 0xaf | (u8)(uVar2 << 4) | (u8)(uVar2 << 6);
        *(volatile u8 *)(uVar1 + 0xdc) = *(volatile u8 *)(uVar1 + 0xdc) & 0xaf | (u8)(uVar2 << 4) | (u8)(uVar2 << 6);
        *(volatile u8 *)(uVar1 + 0xe0) = *(volatile u8 *)(uVar1 + 0xe0) & 0xaf | (u8)(uVar2 << 4) | (u8)(uVar2 << 6);
        *(volatile u8 *)(uVar1 + 0xe4) = *(volatile u8 *)(uVar1 + 0xe4) & 0xaf | (u8)(uVar2 << 4) | (u8)(uVar2 << 6);
        *(volatile u8 *)(uVar1 + 0xe8) = *(volatile u8 *)(uVar1 + 0xe8) & 0xaf | (u8)(uVar2 << 4) | (u8)(uVar2 << 6);
        *(volatile u8 *)(uVar1 + 0xec) = *(volatile u8 *)(uVar1 + 0xec) & 0xaf | (u8)(uVar2 << 4) | (u8)(uVar2 << 6);
    }
    else if (group == 0)
    {
        bVar3 = *(volatile u8 *)(g_tVifHandle[6].nHandle + 0x1a4) & 7;
        if (bVar3 == 1)
        {
            uVar2 = nValue & 1;
            *(volatile u8 *)(g_tVifHandle[6].nHandle + 0xe0) = *(volatile u8 *)(g_tVifHandle[6].nHandle + 0xe0) & 0xaf | (u8)(uVar2 << 4) | (u8)(uVar2 << 6);
            *(volatile u8 *)(uVar1 + 0xe4) = *(volatile u8 *)(uVar1 + 0xe4) & 0xaf | (u8)(uVar2 << 4) | (u8)(uVar2 << 6);
            *(volatile u8 *)(uVar1 + 0xe8) = *(volatile u8 *)(uVar1 + 0xe8) & 0xaf | (u8)(uVar2 << 4) | (u8)(uVar2 << 6);
            *(volatile u8 *)(uVar1 + 0xec) = *(volatile u8 *)(uVar1 + 0xec) & 0xaf | (u8)(uVar2 << 4) | (u8)(uVar2 << 6);
        }
        else if (bVar3 != 3)
            return 0;
        uVar2 = nValue & 1;
        *(volatile u8 *)(uVar1 + 0xf0) = *(volatile u8 *)(uVar1 + 0xf0) & 0xaf | (u8)(uVar2 << 4) | (u8)(uVar2 << 6);
        *(volatile u8 *)(uVar1 + 0xf4) = *(volatile u8 *)(uVar1 + 0xf4) & 0xaf | (u8)(uVar2 << 4) | (u8)(uVar2 << 6);
        *(volatile u8 *)(uVar1 + 0xf8) = *(volatile u8 *)(uVar1 + 0xf8) & 0xaf | (u8)(uVar2 << 4) | (u8)(uVar2 << 6);
        *(volatile u8 *)(uVar1 + 0xfc) = *(volatile u8 *)(uVar1 + 0xfc) & 0xaf | (u8)(uVar2 << 4) | (u8)(uVar2 << 6);
        *(volatile u8 *)(uVar1 + 0x100) = *(volatile u8 *)(uVar1 + 0x100) & 0xaf | (u8)(uVar2 << 4) | (u8)(uVar2 << 6);
        *(volatile u8 *)(uVar1 + 0x104) = *(volatile u8 *)(uVar1 + 0x104) & 0xaf | (u8)(uVar2 << 4) | (u8)(uVar2 << 6);
    }
    else
        VIFLOG(VIF_LOG_LV_INFO, "[%s] Warning, No such group %d\n",__func__,group);
    return 0;
}

void HalVif_Ccir8BitDataPadConfig(VIF_CHANNEL_e ch, u32 nValue)
{
    if (VIFLogGetEn() & 0x8)
    {
        CamOsPrintf("[%s] line:%d infinity5 TBD\n", __FUNCTION__, 0x29d);
        return;
    }
}

void HalVif_Ccir16BitDataPadConfig(VIF_CHANNEL_e ch, u32 nValue)
{
    VIFLOG(VIF_LOG_LV_INFO, "[%s] line:%d infinity5 TBD\n", __FUNCTION__, 693);
}

void HalVif_CcirCtrlPadConfig(VIF_CHANNEL_e ch, u32 nValue)
{
    if (VIFLogGetEn() & 0x8)
    {
        CamOsPrintf("[%s] line:%d infinity5 TBD\n", __FUNCTION__, 0x2c7);
        return;
    }
}

void HalVif_CcirPclkPadConfig(VIF_CHANNEL_e ch, u32 nValue)
{
    if (VIFLogGetEn() & 0x8)
    {
        CamOsPrintf("[%s] line:%d infinity5 TBD\n", __FUNCTION__, 0x2df);
        return;
    }
}

void HalVif_ChannelAlignment(VIF_CHANNEL_e ch)
{
    if (VIFLogGetEn() & 0x8)
    {
        CamOsPrintf("[%s] line:%d infinity5 TBD\n", __FUNCTION__, 0x2f7);
        return;
    }
}

void HalVif_SensorChannelEnable(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_en = OnOff;
    else
        pReg->reg_vif_ch1_en = OnOff;
}

void HalVif_HDRen(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_hdr_en = OnOff;
    else
        pReg->reg_vif_ch1_hdr_en = OnOff;
}

void HalVif_HDRSelect(VIF_CHANNEL_e ch, VIF_HDR_SOURCE_e src)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_hdr_sel = src;
    else
        pReg->reg_vif_ch1_hdr_sel = src;
}

VIF_ONOFF_e HalVif_SensorMask(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];
    VIF_ONOFF_e eOld;

    if (OnOff == VIF_DISABLE)
        gMaskInit[ch] = 0;
    if (ch % 2 == 0)
    {
        eOld = pReg->reg_vif_ch0_sensor_mask;
        pReg->reg_vif_ch0_sensor_mask = OnOff;
    }
    else
    {
        eOld = pReg->reg_vif_ch1_sensor_mask;
        pReg->reg_vif_ch1_sensor_mask = OnOff;
    }
    return eOld;
}

u32 HalVif_GetSensorMask(VIF_CHANNEL_e ch)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (gMaskInit[ch] != 0)
        return 1;
    if (ch % 2 == 0)
        return pReg->reg_vif_ch0_sensor_mask;
    return pReg->reg_vif_ch1_sensor_mask;
}

void HalVif_IfDeMode(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_if_de_mode = OnOff;
    else
        pReg->reg_vif_ch1_if_de_mode = OnOff;
}

void HalVif_EnSWStrobe(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_en_sw_strobe = OnOff;
    else
        pReg->reg_vif_ch1_en_sw_strobe = OnOff;
}

void HalVif_SWStrobe(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_sw_strobe = OnOff;
    else
        pReg->reg_vif_ch1_sw_strobe = OnOff;
}

void HalVif_StrobePolarity(VIF_CHANNEL_e ch, VIF_STROBE_POLARITY_e polarity)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_strobe_polarity = polarity;
    else
        pReg->reg_vif_ch1_strobe_polarity = polarity;
}

void HalVif_StrobeStart(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_strobe_start = OnOff;
    else
        pReg->reg_vif_ch1_strobe_start = OnOff;
}

void HalVif_StrobeRef(VIF_CHANNEL_e ch, VIF_STROBE_VERTICAL_START_e startType)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_strobe_ref = startType;
    else
        pReg->reg_vif_ch1_strobe_ref = startType;
}

void HalVif_StrobeEnd(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_strobe_end = OnOff;
    else
        pReg->reg_vif_ch1_strobe_end = OnOff;
}

void HalVif_EnHWStrobe(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_en_hw_strobe = OnOff;
    else
        pReg->reg_vif_ch1_en_hw_strobe = OnOff;
}

void HalVif_HWStrobeCNT(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_hw_strobe_cnt = OnOff;
    else
        pReg->reg_vif_ch1_hw_strobe_cnt = OnOff;
}

void HalVif_HWLongStrobeEndRef(VIF_CHANNEL_e ch, VIF_STROBE_VERTICAL_START_e startType)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_hw_long_strobe_end_ref = startType;
    else
        pReg->reg_vif_ch1_hw_long_strobe_end_ref = startType;
}

void HalVif_HWStrobeMode(VIF_CHANNEL_e ch, VIF_STROBE_MODE_e strobMode)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_hw_strobe_mode = strobMode;
    else
        pReg->reg_vif_ch1_hw_strobe_mode = strobMode;
}

void HalVif_SensorFormatLeftSht(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_sensor_format_left_sht = OnOff;
    else
        pReg->reg_vif_ch1_sensor_format_left_sht = OnOff;
}

void HalVif_SensorBitSwap(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_sensor_bit_swap = OnOff;
    else
        pReg->reg_vif_ch1_sensor_bit_swap = OnOff;
}

void HalVif_SensorHsyncPolarity(VIF_CHANNEL_e ch, VIF_SENSOR_POLARITY_e polarity)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    VIFLOG(VIF_LOG_LV_INFO, "reg_vif_ch0_sensor_hsync_polarity:%x \n", polarity);
    if (ch % 2 == 0)
    {
        pReg->reg_vif_ch0_sensor_hsync_polarity = 0;
        if (polarity == VIF_SENSOR_POLARITY_HIGH_ACTIVE)
        {
            pReg->reg_vif_ch0_sensor_hs_dly = 1;
            pReg->reg_vif_ch0_hsync_invert = 0;
        }
        else
        {
            pReg->reg_vif_ch0_sensor_hs_dly = 0;
            pReg->reg_vif_ch0_hsync_invert = 1;
        }
    }
    else
    {
        pReg->reg_vif_ch1_sensor_hsync_polarity = 0;
        if (polarity == VIF_SENSOR_POLARITY_HIGH_ACTIVE)
        {
            pReg->reg_vif_ch0_sensor_hs_dly = 1;
            pReg->reg_vif_ch0_hsync_invert = 0;
        }
        else
        {
            pReg->reg_vif_ch0_sensor_hs_dly = 0;
            pReg->reg_vif_ch0_hsync_invert = 1;
        }
    }
}

void HalVif_SensorVsyncPolarity(VIF_CHANNEL_e ch, VIF_SENSOR_POLARITY_e polarity)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    VIFLOG(VIF_LOG_LV_INFO, "reg_vif_ch0_sensor_vsync_polarity:%x \n", polarity);
    if (ch % 2 == 0)
    {
        pReg->reg_vif_ch0_sensor_vsync_polarity = 0;
        if (polarity == VIF_SENSOR_POLARITY_HIGH_ACTIVE)
        {
            pReg->reg_vif_ch0_sensor_vs_dly = 3;
            pReg->reg_vif_ch0_vsync_invert = 0;
        }
        else
        {
            pReg->reg_vif_ch0_sensor_vs_dly = 0;
            pReg->reg_vif_ch0_vsync_invert = 1;
        }
    }
    else
    {
        pReg->reg_vif_ch1_sensor_vsync_polarity = 0;
        if (polarity == VIF_SENSOR_POLARITY_HIGH_ACTIVE)
        {
            pReg->reg_vif_ch1_sensor_vs_dly = 3;
            pReg->reg_vif_ch1_vsync_invert = 0;
        }
        else
        {
            pReg->reg_vif_ch1_sensor_vs_dly = 0;
            pReg->reg_vif_ch1_vsync_invert = 1;
        }
    }
}

void HalVif_SensorHsyncPolarityBt656(VIF_CHANNEL_e ch, VIF_SENSOR_POLARITY_e polarity)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
    {
        pReg->reg_vif_ch0_sensor_hs_dly = 1;
        pReg->reg_vif_ch0_sensor_hsync_polarity = 1;
        pReg->reg_vif_ch0_hsync_invert = 0;
    }
    else
    {
        pReg->reg_vif_ch0_sensor_hs_dly = 1;
        pReg->reg_vif_ch1_sensor_hsync_polarity = 1;
        pReg->reg_vif_ch0_hsync_invert = 0;
    }
}

void HalVif_SensorVsyncPolarityBt656(VIF_CHANNEL_e ch, VIF_SENSOR_POLARITY_e polarity)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    VIFLOG(VIF_LOG_LV_INFO, "reg_vif_ch0_sensor_vsync_polarity:%x \n", polarity);
    if (ch % 2 == 0)
    {
        pReg->reg_vif_ch0_sensor_vsync_polarity = 1;
        pReg->reg_vif_ch0_sensor_vs_dly = 3;
        pReg->reg_vif_ch0_vsync_invert = 0;
    }
    else
    {
        pReg->reg_vif_ch1_sensor_vsync_polarity = 1;
        pReg->reg_vif_ch1_sensor_vs_dly = 3;
        pReg->reg_vif_ch1_vsync_invert = 0;
    }
}

void HalVif_SensorPclkPolarity(VIF_CHANNEL_e ch, VIF_SENSOR_POLARITY_e polarity)
{
}

void HalVif_SensorFormat(VIF_CHANNEL_e ch, VIF_SENSOR_FORMAT_e format)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_sensor_format = format;
    else
        pReg->reg_vif_ch1_sensor_format = format;
}

void HalVif_SelectSource(VIF_CHANNEL_e ch, VIF_CHANNEL_SOURCE_e src)
{
    u8 bVar2;
    volatile u32 *puVar3;

    puVar3 = g_VIFReg[ch];
    if (src == VIF_CH_SRC_MIPI_1)
    {
        src = VIF_CH_SRC_MIPI_2;
    }
    else if (src == VIF_CH_SRC_MIPI_2)
        src = VIF_CH_SRC_MIPI_1;
    bVar2 = src;
    if (ch != VIF_CHANNEL_1)
    {
        if (ch == VIF_CHANNEL_2)
        {
            *(volatile u8 *)((int)puVar3 + 1) = *(volatile u8 *)((int)puVar3 + 1) & 0xe0 | bVar2 & 0x1f;
            if (src != VIF_CH_SRC_BT656)
                return;
            bVar2 = puVar3[0x34] & 7 | 10;
        }
        else
        {
            if (ch != VIF_CHANNEL_0)
            {
                VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF chanel number \n",__func__);
                if (src != VIF_CH_SRC_BT656)
                    return;
                VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF chanel number \n", __func__);
                return;
            }
            *(volatile u8 *)((int)puVar3 + 1) = *(volatile u8 *)((int)puVar3 + 1) & 0xe0 | bVar2 & 0x1f;
            if (src != VIF_CH_SRC_BT656)
                return;
            bVar2 = puVar3[0x34] & 7 | 2;
        }
        *(volatile u8 *)(puVar3 + 0x34) = bVar2;
        *(volatile u8 *)((int)puVar3 + 0xd1) = *(volatile u8 *)((int)puVar3 + 0xd1) & 0x80;
        return;
    }
    *(volatile u8 *)((int)puVar3 + 0x101) = *(volatile u8 *)((int)puVar3 + 0x101) & 0xe0 | bVar2 & 0x1f;
    if (src != VIF_CH_SRC_BT656)
        return;
    *(volatile u8 *)(puVar3 + 0x74) = (u8)puVar3[0x74] & 7 | 2;
    *(volatile u8 *)((int)puVar3 + 0x1d1) = *(volatile u8 *)((int)puVar3 + 0x1d1) & 0x80;
}

void HalVif_SensorRgbIn(VIF_CHANNEL_e ch, VIF_SENSOR_INPUT_FORMAT_e format)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_sensor_rgb_in = format;
    else
        pReg->reg_vif_ch1_sensor_rgb_in = format;
}

void HalVif_SensorFormatExtMode(VIF_CHANNEL_e ch, VIF_SENSOR_BIT_MODE_e mode)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_sensor_format_ext_mode = mode;
    else
        pReg->reg_vif_ch1_sensor_format_ext_mode = mode;
}

void HalVif_SensorYc16Bit(VIF_CHANNEL_e ch, VIF_SENSOR_YC_INPUT_FORMAT_e format)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_sensor_yc16bit = format;
    else
        pReg->reg_vif_ch1_sensor_yc16bit = format;
}

void HalVif_SensorVsDly(VIF_CHANNEL_e ch, VIF_SENSOR_VS_DELAY_e delay)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_sensor_vs_dly = delay;
    else
        pReg->reg_vif_ch1_sensor_vs_dly = delay;
}

void HalVif_SensorHsDly(VIF_CHANNEL_e ch, VIF_SENSOR_HS_DELAY_e delay)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_sensor_hs_dly = delay;
    else
        pReg->reg_vif_ch1_sensor_hs_dly = delay;
}

void HalVif_Bt656Yc16bitMode(VIF_CHANNEL_e ch, VIF_SENSOR_BT656_FORMAT_e format)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_bt656_yc16bit_mode = format;
    else
        pReg->reg_vif_ch1_bt656_yc16bit_mode = format;
}

void HalVif_Bt1120Yc16bitMode(VIF_CHANNEL_e ch, VIF_SENSOR_BT656_FORMAT_e format)
{
	if (VIFLogGetEn() & 0x8)
		CamOsPrintf("[%s] err, not support bt1120 \n", __func__);
}

void HalVif_Bt656Chanel(VIF_CHANNEL_e ch, u32 bt656_ch)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_bt656_ch = bt656_ch;
    else
        pReg->reg_vif_ch1_bt656_ch = bt656_ch;
}

u8 HalVif_Bt656Field(VIF_CHANNEL_e ch)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        return pReg->reg_vif_ch0_bt656_fd;
    return pReg->reg_vif_ch1_bt656_fd;
}

void HalVIFLogDbgSel(u32 sel)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[0];

    pReg->reg_vif_debug_sel = sel;
}

void HalVif_CaptureEn(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_capture_en = OnOff;
    else
        pReg->reg_vif_ch1_capture_en = OnOff;
}

void HalVif_IrqMask(VIF_CHANNEL_e ch, u32 mask)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_c_irq_mask |= (u16)mask;
    else
        pReg->reg_vif_ch1_c_irq_mask |= (u16)mask;
}

void HalVif_IrqUnMask(VIF_CHANNEL_e ch, u32 mask)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_c_irq_mask &= (u16)~mask;
    else
        pReg->reg_vif_ch1_c_irq_mask &= (u16)~mask;
}

u16 HalVif_IrqMaskGet(VIF_CHANNEL_e ch)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        return pReg->reg_vif_ch0_c_irq_mask;
    return pReg->reg_vif_ch1_c_irq_mask;
}

void HalVif_IrqForce(VIF_CHANNEL_e ch, u32 mask)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_c_irq_force = mask;
    else
        pReg->reg_vif_ch1_c_irq_force = mask;
}

void HalVif_IrqClr(VIF_CHANNEL_e ch, u32 mask)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_c_irq_clr = mask;
    else
        pReg->reg_vif_ch1_c_irq_clr = mask;
}

void HalVif_IrqClr1(VIF_CHANNEL_e ch, u32 mask)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_c_irq_clr &= (u16)~mask;
    else
        pReg->reg_vif_ch1_c_irq_clr &= (u16)~mask;
}

u32 HalVif_IrqFinalStatus(VIF_CHANNEL_e ch)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        return pReg->reg_vif_ch0_irq_final_status;
    return pReg->reg_vif_ch1_irq_final_status;
}

u32 HalVif_IrqRawStatus(VIF_CHANNEL_e ch)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        return pReg->reg_vif_ch0_irq_raw_status;
    return pReg->reg_vif_ch1_irq_raw_status;
}

void HalVif_Crop(VIF_CHANNEL_e ch, u32 x, u32 y, u32 width, u32 height)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
    {
        pReg->reg_vif_ch0_pix_crop_st = x;
        pReg->reg_vif_ch0_pix_crop_end = x + width - 1;
        pReg->reg_vif_ch0_line_crop_st = y;
        pReg->reg_vif_ch0_line_crop_end = y + height - 1;
    }
    else
    {
        pReg->reg_vif_ch1_pix_crop_st = x;
        pReg->reg_vif_ch1_pix_crop_end = x + width - 1;
        pReg->reg_vif_ch1_line_crop_st = y;
        pReg->reg_vif_ch1_line_crop_end = y + height - 1;
    }
}

void HalVif_PixCropStart(VIF_CHANNEL_e ch, u32 crop_start)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pix_crop_st = crop_start;
    else
        pReg->reg_vif_ch1_pix_crop_st = crop_start;
}

void HalVif_PixCropEnd(VIF_CHANNEL_e ch, u32 crop_end)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pix_crop_end = crop_end;
    else
        pReg->reg_vif_ch1_pix_crop_end = crop_end;
}

void HalVif_CropEnable(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_crop_en = OnOff;
    else
        pReg->reg_vif_ch1_crop_en = OnOff;
}

void HalVif_LineCropStart(VIF_CHANNEL_e ch, u32 crop_start)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_line_crop_st = crop_start;
    else
        pReg->reg_vif_ch1_line_crop_st = crop_start;
}

void HalVif_LineCropEnd(VIF_CHANNEL_e ch, u32 crop_end)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_line_crop_end = crop_end;
    else
        pReg->reg_vif_ch1_line_crop_end = crop_end;
}

u32 HalVif_GetLineCropEnd(VIF_CHANNEL_e ch)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        return pReg->reg_vif_ch0_line_crop_end;
    return pReg->reg_vif_ch1_line_crop_end;
}

void HalVif_Vif2IspLineCnt0(VIF_CHANNEL_e ch, u32 LineCnt)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_vif2isp_line_cnt0 = LineCnt;
    else
        pReg->reg_vif_ch1_vif2isp_line_cnt0 = LineCnt;
}

void HalVif_Vif2IspLineCnt1(VIF_CHANNEL_e ch, u32 LineCnt)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_vif2isp_line_cnt1 = LineCnt;
    else
        pReg->reg_vif_ch1_vif2isp_line_cnt1 = LineCnt;
}

void HalVif_LiSt(VIF_CHANNEL_e ch, u32 line)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_li_st = line;
    else
        pReg->reg_vif_ch1_li_st = line;
}

void HalVif_LiCh(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_li_ch = OnOff;
    else
        pReg->reg_vif_ch1_li_ch = OnOff;
}

void HalVif_LiModeEn(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_li_mode_en = OnOff;
    else
        pReg->reg_vif_ch1_li_mode_en = OnOff;
}

void HalVif_LiEnd(VIF_CHANNEL_e ch, u32 line)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_li_end = line;
    else
        pReg->reg_vif_ch1_li_end = line;
}

void HalVif_TotalPixelCount(VIF_CHANNEL_e ch, u32 pixel_cnt)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
    {
        pReg->reg_vif_ch0_frame_total_pix_cnt_set = pixel_cnt;
        pReg->reg_vif_ch0_frame_total_pix_cnt_set_1 = pixel_cnt >> 16;
    }
    else
    {
        pReg->reg_vif_ch1_frame_total_pix_cnt_set = pixel_cnt;
        pReg->reg_vif_ch1_frame_total_pix_cnt_set_1 = pixel_cnt >> 16;
    }
}

void HalVif_TotalLineCount(VIF_CHANNEL_e ch, u32 line_cnt)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_total_line_cnt = line_cnt;
    else
        pReg->reg_vif_ch1_total_line_cnt = line_cnt;
}

void HalVif_PatTgenEn(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pat_tgen_en = OnOff;
    else
        pReg->reg_vif_ch1_pat_tgen_en = OnOff;
}

void HalVif_PatDgenEn(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pat_dgen_en = OnOff;
    else
        pReg->reg_vif_ch1_pat_dgen_en = OnOff;
}

void HalVif_PatHsgenEn(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pat_hsgen_en = OnOff;
    else
        pReg->reg_vif_ch1_pat_hsgen_en = OnOff;
}

void HalVif_PatDgenRst(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pat_dgen_rst = OnOff;
    else
        pReg->reg_vif_ch1_pat_dgen_rst = OnOff;
}

void HalVif_PatSensorArray(VIF_CHANNEL_e ch, VIF_BAYER_MODE_e bayer)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pat_sensor_array = bayer;
    else
        pReg->reg_vif_ch1_pat_sensor_array = bayer;
}

void HalVif_PatDeRate(VIF_CHANNEL_e ch, int rate)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pat_de_rate = rate;
    else
        pReg->reg_vif_ch1_pat_de_rate = rate;
}

void HalVif_PatImgWidthM1(VIF_CHANNEL_e ch, u32 width)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pat_img_width_m1 = width;
    else
        pReg->reg_vif_ch1_pat_img_width_m1 = width;
}

void HalVif_PatImgHeightM1(VIF_CHANNEL_e ch, u32 height)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pat_img_height_m1 = height;
    else
        pReg->reg_vif_ch1_pat_img_height_m1 = height;
}

void HalVif_PatVsLine(VIF_CHANNEL_e ch, u32 line)
{
    if (!(ch & 0x1))
    {
        *(volatile char *)(g_VIFReg[ch] + 0x23) = (char)line;
    }
    else
        *(volatile char *)(g_VIFReg[ch] + 99) = (char)line;
}

void HalVif_PatHsPxl(VIF_CHANNEL_e ch, u32 pixel)
{
    if (!(ch & 0x1))
    {
        *(volatile char *)((int)g_VIFReg[ch] + 0x8d) = (char)pixel;
    }
    else
        *(volatile char *)((int)g_VIFReg[ch] + 0x18d) = (char)pixel;
}

void HalVif_PatHblank(VIF_CHANNEL_e ch, u32 blankTime)
{
    if (!(ch & 0x1))
    {
        *(volatile char *)(g_VIFReg[ch] + 0x24) = (char)blankTime;
    }
    else
        *(volatile char *)(g_VIFReg[ch] + 100) = (char)blankTime;
}

void HalVif_PatVblank(VIF_CHANNEL_e ch, u32 blankTime)
{
    if (!(ch & 0x1))
    {
        *(volatile char *)((int)g_VIFReg[ch] + 0x91) = (char)blankTime;
    }
    else
        *(volatile char *)((int)g_VIFReg[ch] + 0x191) = (char)blankTime;
}

void HalVif_PatBlkWidthM1(VIF_CHANNEL_e ch, u32 width)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pat_blk_width_m1 = width;
    else
        pReg->reg_vif_ch1_pat_blk_width_m1 = width;
}

void HalVif_PatBlkHeightM1(VIF_CHANNEL_e ch, u32 height)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pat_blk_height_m1 = height;
    else
        pReg->reg_vif_ch1_pat_blk_height_m1 = height;
}

void HalVif_PatColorInitIdx(VIF_CHANNEL_e ch, u32 colorBarIndex)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pat_color_init_idx = colorBarIndex;
    else
        pReg->reg_vif_ch1_pat_color_init_idx = colorBarIndex;
}

void HalVif_PatColorPercent(VIF_CHANNEL_e ch, u32 colorPercent)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pat_color_percent = colorPercent;
    else
        pReg->reg_vif_ch1_pat_color_percent = colorPercent;
}

void HalVif_PatFrmChgRate(VIF_CHANNEL_e ch, u32 changeRate)
{
    if (!(ch & 0x1))
    {
        *(volatile char *)(g_VIFReg[ch] + 0x28) = (char)changeRate;
    }
    else
        *(volatile char *)(g_VIFReg[ch] + 0x68) = (char)changeRate;
}

void HalVif_PatFrmChgX(VIF_CHANNEL_e ch, u32 shiftPixel)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pat_frm_chg_x = shiftPixel;
    else
        pReg->reg_vif_ch1_pat_frm_chg_x = shiftPixel;
}

void HalVif_PatFrmChgY(VIF_CHANNEL_e ch, u32 shiftPixel)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pat_frm_chg_y = shiftPixel;
    else
        pReg->reg_vif_ch1_pat_frm_chg_y = shiftPixel;
}

void HalVif_InputHsCnt(VIF_CHANNEL_e ch, u32 HSYNCCnt)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_input_hs_cnt = HSYNCCnt;
    else
        pReg->reg_vif_ch1_input_hs_cnt = HSYNCCnt;
}

void HalVif_InputDeCnt(VIF_CHANNEL_e ch, u32 DECnt)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_input_de_cnt = DECnt;
    else
        pReg->reg_vif_ch1_input_de_cnt = DECnt;
}

void HalVif_BT656InputSelect(VIF_CHANNEL_e ch, u32 bt656_input_sel)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_bt656_input_sel = bt656_input_sel;
    else
        pReg->reg_vif_ch1_bt656_input_sel = bt656_input_sel;
}

void HalVif_BT656ChannelDetectEnable(VIF_CHANNEL_e ch, VIF_ONOFF_e bt656ch_det_en)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_bt656_ch_det_en = bt656ch_det_en;
    else
        pReg->reg_vif_ch1_bt656_ch_det_en = bt656ch_det_en;
}

void HalVif_BT656ChannelDetectSelect(VIF_CHANNEL_e ch, VIF_BT656_CHANNEL_SELECT_e bt656ch_det_sel)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_bt656_ch_det_sel = bt656ch_det_sel;
    else
        pReg->reg_vif_ch1_bt656_ch_det_sel = bt656ch_det_sel;
}

void HalVif_BT656BitSwap(VIF_CHANNEL_e ch, u32 bt656_bit_swap)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_bt656_bit_swap = bt656_bit_swap;
    else
        pReg->reg_vif_ch1_bt656_bit_swap = bt656_bit_swap;
}

void HalVif_BT656VSDelay(VIF_CHANNEL_e ch, VIF_BT656_VSYNC_DELAY_e bt656_vs_delay)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_bt656_vs_sel = bt656_vs_delay;
    else
        pReg->reg_vif_ch1_bt656_vs_sel = bt656_vs_delay;
}

void HalVif_BT656HsyncInvert(VIF_CHANNEL_e ch, u32 bt656_hsync_inv)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_bt656_hs_inv = bt656_hsync_inv;
    else
        pReg->reg_vif_ch1_bt656_hs_inv = bt656_hsync_inv;
}

void HalVif_BT656VsyncInvert(VIF_CHANNEL_e ch, u32 bt656_vsync_inv)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_bt656_vs_inv = bt656_vsync_inv;
    else
        pReg->reg_vif_ch1_bt656_vs_inv = bt656_vsync_inv;
}

void HalVif_BT656ClampEnable(VIF_CHANNEL_e ch, u32 bt656_clamp_en)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_bt656_clamp_en = bt656_clamp_en;
    else
        pReg->reg_vif_ch1_bt656_clamp_en = bt656_clamp_en;
}

u32 HalVif_Bt656DetStatus0(VIF_CHANNEL_e ch)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        return pReg->reg_vif_ch0_bt656_det_status0;
    return pReg->reg_vif_ch1_bt656_det_status0;
}

u32 HalVif_Bt656DetStatus1(VIF_CHANNEL_e ch)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        return pReg->reg_vif_ch0_bt656_det_status1;
    return pReg->reg_vif_ch1_bt656_det_status1;
}

void HalVif_BT656VerticalCropSize(VIF_CHANNEL_e ch, u32 bt656_vertical_crop_size)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_bt656_crop_v = bt656_vertical_crop_size;
    else
        pReg->reg_vif_ch1_bt656_crop_v = bt656_vertical_crop_size;
}

void HalVif_BT656HorizontalCropSize(VIF_CHANNEL_e ch, u32 bt656_horizontal_crop_size)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_bt656_crop_h = bt656_horizontal_crop_size;
    else
        pReg->reg_vif_ch1_bt656_crop_h = bt656_horizontal_crop_size;
}

void HalVif_SetPclkSource(VIF_CHANNEL_e ch, VifPclk_e eClk, u8 inverse, u8 gating)
{
    u8 bVar1;
    u8 bVar2;

    if (eClk == VIF_PCLK_MIPI_1)
    {
        eClk = VIF_PCLK_MIPI_2;
    }
    else if (eClk == VIF_PCLK_MIPI_2)
        eClk = VIF_PCLK_MIPI_1;
    bVar1 = (inverse & 1) << 1 | gating & 1;
    bVar2 = (u8)(eClk << 2);
    if (ch == VIF_CHANNEL_1)
    {
        *(volatile u8 *)(g_tVifHandle[7].nHandle + 0xa1) = *(volatile u8 *)(g_tVifHandle[7].nHandle + 0xa1) & 0xe0 | bVar1 | bVar2 & 0x1f;
    }
    else if (ch == VIF_CHANNEL_2)
    {
        *(volatile u8 *)(g_tVifHandle[7].nHandle + 0xa4) = *(volatile u8 *)(g_tVifHandle[7].nHandle + 0xa4) & 0xe0 | bVar1 | bVar2 & 0x1f;
    }
    else if (ch == VIF_CHANNEL_0)
    {
        *(volatile u8 *)(g_tVifHandle[7].nHandle + 0xa0) = *(volatile u8 *)(g_tVifHandle[7].nHandle + 0xa0) & 0xe0 | bVar1 | bVar2 & 0x1f;
    }
    else if (VIFLogGetEn() & 0x8)
    {
        CamOsPrintf("[%s] err, over VIF chanel number \n", __func__);
        return;
    }
}

void HalVif_BT656SE1MX(u32 nGroup)
{
    u32 uVar1;

    uVar1 = g_tVifHandle[7].nHandle;
    if (nGroup == 0)
    {
        *(volatile u8 *)(g_tVifHandle[7].nHandle + 0x9c) = *(volatile u8 *)(g_tVifHandle[7].nHandle + 0x9c) & 0xf0 | 0xc;
        *(volatile u8 *)(uVar1 + 0xa0) = *(volatile u8 *)(uVar1 + 0xa0) & 0xe0 | 0x10;
        *(volatile u8 *)(uVar1 + 0xa1) = *(volatile u8 *)(uVar1 + 0xa1) & 0xe0 | 0x10;
        return;
    }
    if (nGroup != 1)
        return;
    *(volatile u8 *)(g_tVifHandle[7].nHandle + 0x9d) = *(volatile u8 *)(g_tVifHandle[7].nHandle + 0x9d) & 0xf0 | 0xc ;
    *(volatile u8 *)(uVar1 + 0xa4) = *(volatile u8 *)(uVar1 + 0xa4) & 0xe0 | 0x10;
}

void HalVif_BT656DE2MX(u32 nGroup)
{
    u32 uVar1;

    uVar1 = g_tVifHandle[7].nHandle;
    if (nGroup == 0)
    {
        *(volatile u8 *)(g_tVifHandle[7].nHandle + 0x9c) = *(volatile u8 *)(g_tVifHandle[7].nHandle + 0x9c) & 0xf0;
        *(volatile u8 *)(uVar1 + 0xa0) = *(volatile u8 *)(uVar1 + 0xa0) & 0xe0 | 0x10;
        *(volatile u8 *)(uVar1 + 0xa1) = *(volatile u8 *)(uVar1 + 0xa1) & 0xe0 | 0x14;
    }
}

void HalVif_BT656SE2MX(u32 nGroup)
{
    u32 uVar1;

    uVar1 = g_tVifHandle[7].nHandle;
    if (nGroup == 0)
    {
        *(volatile u8 *)(g_tVifHandle[7].nHandle + 0x9c) = *(volatile u8 *)(g_tVifHandle[7].nHandle + 0x9c) & 0xf0;
        *(volatile u8 *)(uVar1 + 0xa0) = *(volatile u8 *)(uVar1 + 0xa0) & 0xe0 | 0x10;
        *(volatile u8 *)(uVar1 + 0xa1) = *(volatile u8 *)(uVar1 + 0xa1) & 0xe0 | 0x14;
    }
}

void HalVif_ParallelPclkSrc(u32 nGroup, u32 nChn)
{
    u32 nReg = HalVifGetHandle(VIF_HANDLE_ISPCLKGEN);

    if (nGroup == 0)
    {
        *(volatile u8 *)(nReg + 0x9c) = (*(volatile u8 *)(nReg + 0x9c) & 0xf0) | 0xc;
        switch (nChn)
        {
            case 0:
                *(volatile u8 *)(nReg + 0xa0) = (*(volatile u8 *)(nReg + 0xa0) & 0xe0) | 0x10;
                break;
            case 1:
                *(volatile u8 *)(nReg + 0xa1) = (*(volatile u8 *)(nReg + 0xa1) & 0xe0) | 0x10;
                break;
            case 2:
                *(volatile u8 *)(nReg + 0xa4) = (*(volatile u8 *)(nReg + 0xa4) & 0xe0) | 0x18;
                break;
            default:
                VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF channel number \n", __func__);
        }
    }
    else if (nGroup == 1)
    {
        *(volatile u8 *)(nReg + 0x9d) = (*(volatile u8 *)(nReg + 0x9d) & 0xf0) | 0xc;
        switch (nChn)
        {
            case 0:
                *(volatile u8 *)(nReg + 0xa0) = (*(volatile u8 *)(nReg + 0xa0) & 0xe0) | 0x10;
                break;
            case 1:
                *(volatile u8 *)(nReg + 0xa1) = (*(volatile u8 *)(nReg + 0xa1) & 0xe0) | 0x10;
                break;
            case 2:
                *(volatile u8 *)(nReg + 0xa4) = (*(volatile u8 *)(nReg + 0xa4) & 0xe0) | 0x10;
                break;
            default:
                VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF channel number \n", __func__);
        }
    }
    else if (nGroup == 2)
        VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF channel number \n", __func__);
    else
        VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF sensor number \n", __func__);
}

s32 HalVif_ConvertMCLK(u32 nMclk, VifMclk_e *eMclk)
{
    s32 ret = 0;

    switch (nMclk)
    {
        case 27000:
            *eMclk = VIF_MCLK_27M;
            break;
        case 72000:
            *eMclk = VIF_MCLK_72M;
            break;
        case 61700:
            *eMclk = VIF_MCLK_61P7M;
            break;
        case 54000:
            *eMclk = VIF_MCLK_54M;
            break;
        case 48000:
            *eMclk = VIF_MCLK_48M;
            break;
        case 43200:
            *eMclk = VIF_MCLK_43P2M;
            break;
        case 36000:
            *eMclk = VIF_MCLK_36M;
            break;
        case 24000:
            *eMclk = VIF_MCLK_24M;
            break;
        case 21600:
            *eMclk = VIF_MCLK_21P6M;
            break;
        case 12000:
            *eMclk = VIF_MCLK_12M;
            break;
        case 5400:
            *eMclk = VIF_MCLK_5P4M;
            break;
        case VIF_MCLK_37P125M:
            *eMclk = VIF_MCLK_LPLL;
            break;
        default:
            *eMclk = VIF_MCLK_27M;
            ret = -1;
            break;
    }
    return ret;
}

void HalVif_SetMCLK(u32 nSNRPadID, u8 nGating, u32 nMclk)
{
    u32 uVar1;
    u8 bVar4;
    VifMclk_e local_14;

    uVar1 = g_tVifHandle[8].nHandle;
    if (HalVif_ConvertMCLK(nMclk,&local_14) == 0)
    {
        if (nGating != VIF_MCLK_27M)
            nGating = 1;
        bVar4 = nGating | (u8)((local_14 & 0x3fff) << 2);
    }
    else
        bVar4 = 1;
    if (nSNRPadID == 1)
    {
        *(volatile u8 *)(uVar1 + 0x195) = *(volatile u8 *)(uVar1 + 0x195) & 0xc0 | bVar4 & 0x3d;
    }
    else if (nSNRPadID == 2)
    {
        *(volatile u8 *)(uVar1 + 0x194) = *(volatile u8 *)(uVar1 + 0x194) & 0xc0 | bVar4 & 0x3d;
    }
    else if (nSNRPadID == 0)
    {
        *(volatile u8 *)(uVar1 + 0x189) = *(volatile u8 *)(uVar1 + 0x189) & 0xc0 | bVar4 & 0x3d;
    }
    else
        VIFLOG(VIF_LOG_LV_INFO, "[VIF] Invalid VIF group for MCLK.");
}

s32 HalVif_QueryMCLK(u32 nSNRPadID, u32 nMclk)
{
    VifMclk_e eMclk;

    if (nMclk == VIF_MCLK_37P125M)
        return HalVifGetMCLKSupport(nSNRPadID, nMclk);

    return HalVif_ConvertMCLK(nMclk, (u32 *)&eMclk);
}

void HalVif_EnableParallelIF(VIF_CHANNEL_e ch, u8 en)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[0];

    if (ch == VIF_CHANNEL_0)
        pReg->reg_vif_ch0_sensor_sw_rstz = en != 0;
    else
        VIFLOG(VIF_LOG_LV_INFO, "[VIF] Invalid VIF channel for parallel interface.");
}

void HalVif_GetVifInfo(VIF_CHANNEL_e ch, VifInfo_t *info)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    info->uReceiveWidth = pReg->reg_vif_ch1_total_pix_cnt;
    info->uReceiveHeight = pReg->reg_vif_ch1_total_line_cnt;
}

void HalVif_GlobalInit(void)
{
    VIF_CHANNEL_e nPhyChn;

    for (nPhyChn = VIF_CHANNEL_0; nPhyChn < VIF_CHANNEL_NUM; nPhyChn++)
        HalVif_SensorChannelEnable(nPhyChn, VIF_DISABLE);
}

u16 HalVif_FrameStartIrqFinalStatus(void)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d infinity5 TBD\n",__FUNCTION__,3048);
    return 0;
}

void HalVif_FrameStartIrqMask(u16 ch_bitmask, u8 on_off)
{
    if (VIFLogGetEn() & 0x1)
    {
        CamOsPrintf("[%s] line:%d infinity5 TBD\n", __FUNCTION__, 3061);
        return;
    }
}

void HalVif_FrameStartIrqClr(u16 ch_bitmask)
{
    if (VIFLogGetEn() & 0x1)
    {
        CamOsPrintf("[%s] line:%d infinity5 TBD\n", __FUNCTION__, 3075);
        return;
    }
}

void HalVif_FrameMask(VIF_CHANNEL_e ch, VIF_FrameRate_e u32Chnfps)
{
    volatile infinity6e_reg_ispsc_vif *pReg = (volatile infinity6e_reg_ispsc_vif *)g_VIFReg[ch];

    switch (u32Chnfps)
    {
        case VIF_FRAMERATE_FULL:
            pReg->reg_vif_ch0_frame_mask_set = 0;
            break;
        case VIF_FRAMERATE_HALF:
            pReg->reg_vif_ch0_frame_mask_set = 8;
            break;
        case VIF_FRAMERATE_OCTANT:
            pReg->reg_vif_ch0_frame_mask_set = 2;
            break;
        case VIF_FRAMERATE_THREE_QUARTERS:
            pReg->reg_vif_ch0_frame_mask_set = 0xc;
            break;
        default:
            pReg->reg_vif_ch0_frame_mask_set = 0;
            VIFLOG(VIF_LOG_LV_ERR, "[%s] unsupport frame rate\n", __func__);
            break;
    }
}

s32 HalVif_SetIOPad(u32 nSNRPadID, u32 eBusType, u32 nPara)
{
    int pad;
    int mode;

    if (nSNRPadID == 0)
    {
        switch (eBusType)
        {
            case 0:
                HalVifSetParallelPad(0, g_VifSnrPadMode[0].nPadConfigMode);
                HalVifSetVifSnrPdnMode(g_VifSnrPadMode[2].nPadConfigMode);
                HalVifSetVifSnrRstMode(0, g_VifSnrPadMode[1].nPadConfigMode);
                break;
            case 1:
                HalVifSetMIPIPad(0, g_VifSnrPadMode[3].nPadConfigMode);
                HalVifSetVifSnrPdnMode(g_VifSnrPadMode[5].nPadConfigMode);
                HalVifSetVifSnrRstMode(0, g_VifSnrPadMode[4].nPadConfigMode);
                HalVifSetVifSnrCtrlMode(0, g_VifSnrPadMode[6].nPadConfigMode);
                HalVifDataIeConfig(0, 0);
                break;
            case 3:
                HalVifSetBT656Pad(0, g_VifSnrPadMode[7].nPadConfigMode);
                break;
            case 4:
                break;
            default:
                VIFLOG(VIF_LOG_LV_INFO, "[%s] VIF bus type %d not support\n", __func__, eBusType);
                return -2;
        }
    }
    else if (nSNRPadID == 1)
    {
        switch (eBusType)
        {
            case 0:
                HalVifSetParallelPad(1, 1);
                HalVifSetVifSnrCtrlMode(1, 1);
                break;
            case 1:
                HalVifSetMIPIPad(1, g_VifSnrPadMode[9].nPadConfigMode);
                HalVifSetVifSnrCtrlMode(1, g_VifSnrPadMode[10].nPadConfigMode);
                HalVifSetVifSnrMclkMode(1, g_VifSnrPadMode[12].nPadConfigMode);
                HalVifSetVifSnrRstMode(1, g_VifSnrPadMode[13].nPadConfigMode);
                HalVifDataIeConfig(1, 0);
                break;
            case 3:
                HalVifSetBT656Pad(1, g_VifSnrPadMode[11].nPadConfigMode);
                break;
            default:
                VIFLOG(VIF_LOG_LV_INFO, "[%s] VIF bus type %d not support\n", __func__, eBusType);
                return -2;
        }
    }
    else if (nSNRPadID == 2)
    {
        switch (eBusType)
        {
            case 1:
                HalVifSetMIPIPad(2, g_VifSnrPadMode[14].nPadConfigMode);
                HalVifSetVifSnrCtrlMode(2, g_VifSnrPadMode[15].nPadConfigMode);
                HalVifSetVifSnrMclkMode(2, g_VifSnrPadMode[16].nPadConfigMode);
                HalVifDataIeConfig(2, 0);
                if (g_snr_gpio_puse[0])
                {
                    pad = mdrv_padmux_getpad(g_snr_gpio_puse[0]);
                    mode = mdrv_padmux_getmode(g_snr_gpio_puse[0]);
                    VIFLOG(VIF_LOG_LV_INFO, "[%s] snr 2 puse %x, gpio pad %d, gpio mode %d\n", __func__, g_snr_gpio_puse[0], pad, mode);
                    if (pad == 0xFFFF || mode != 0)
                    {
                        VIFLOG(VIF_LOG_LV_ERR, "[%s] No GPIO pin for snr 2 puse %x, gpio pad %d, gpio mode %d\n", __func__, g_snr_gpio_puse[0], pad, mode);
                    }
                    else
                        camdriver_gpio_direction_output(NULL, pad, 1);
                }
                break;
            default:
                VIFLOG(VIF_LOG_LV_INFO, "[%s] VIF bus type %d not support\n", __func__, eBusType);
                return -2;
        }
    }
    return 0;
}

void HalVif_IspClkCtrl(VifClkgenIsp_e nFreq, u8 nEn)
{
    volatile infinity6e_reg_clkgen *pClkgenHnd = (volatile infinity6e_reg_clkgen *)HalVifGetHandle(VIF_HANDLE_CLKGEN);
    u8 clk_dis = 0;
    u8 clk_inv = 0;

    if (!nEn)
        clk_dis = 1;

    CamOsPrintf("%s ISP_CLK:%d\n", nFreq);
    pClkgenHnd->reg_ckg_isp = (clk_dis | (clk_inv << 1) | (nFreq << 2)) & 0x1D;
}

int HalVif_ShowInfo(VIF_CHANNEL_e ch, char *sBuf, unsigned int nStrLen)
{
    int iVar1;
    volatile u32 *puVar3;
    char *pcVar4;

    puVar3 = g_VIFReg[ch];
    if (ch & 0x1)
        puVar3 = puVar3 + 0x40;
    iVar1 = CamOsSnprintf(sBuf, nStrLen, "CH_EN: %d\n", *(volatile u8 *)((int)puVar3 + 1) >> 7);
    pcVar4 = sBuf + iVar1 + CamOsSnprintf(sBuf + iVar1, nStrLen - iVar1, "SRC: %s\n", _StrVifSrc[*(volatile u8 *)((int)puVar3 + 1) & 0x1f]);
    iVar1 = CamOsSnprintf(pcVar4, nStrLen - ((int)pcVar4 - (int)sBuf), "INPUT_FMT: %s\n", _InputFmt[-((int)((u32)*(volatile u8 *)((int)puVar3 + 0x19) << 0x1b) >> 0x1f)]);
    pcVar4 = pcVar4 + iVar1;
    iVar1 = CamOsSnprintf(pcVar4, nStrLen - ((int)pcVar4 - (int)sBuf), "PIX_FMT: %d bits\n", "\b\n\x10\f"[(*(volatile u8 *)((int)puVar3 + 0x19) & 0xf) >> 2]);
    pcVar4 = pcVar4 + iVar1;
    iVar1 = CamOsSnprintf(pcVar4, nStrLen - ((int)pcVar4 - (int)sBuf), "HDR_EN: %d \n HDR_CH: VC%d\n", ((u8)*puVar3 & 0x1f) >> 4, ((u8)*puVar3 & 0x7f) >> 5);
    pcVar4 = pcVar4 + iVar1;
    iVar1 = CamOsSnprintf(pcVar4, nStrLen - ((int)pcVar4 - (int)sBuf), "CROP_EN: %d\n", *(volatile u8 *)((int)puVar3 + 0x41) >> 7);
    pcVar4 = pcVar4 + iVar1;
    iVar1 = CamOsSnprintf(pcVar4, nStrLen - ((int)pcVar4 - (int)sBuf), "CROP_START_X: %d - %d\t\n", (u32)(u8)puVar3[0x10] | (*(volatile u8 *)((int)puVar3 + 0x41) & 0x1f) << 8, (u32)(u8)puVar3[0x11] | (*(volatile u8 *)((int)puVar3 + 0x45) & 0x1f) << 8);
    pcVar4 = pcVar4 + iVar1;
    iVar1 = CamOsSnprintf(pcVar4, nStrLen - ((int)pcVar4 - (int)sBuf), "CROP_START_Y: %d - %d\t\n", (u32)(u8)puVar3[0x12] | (*(volatile u8 *)((int)puVar3 + 0x49) & 0x1f) << 8, (u32)(u8)puVar3[0x13] | (*(volatile u8 *)((int)puVar3 + 0x4d) & 0x1f) << 8);
    pcVar4 = pcVar4 + iVar1;
    iVar1 = CamOsSnprintf(pcVar4, nStrLen - ((int)pcVar4 - (int)sBuf), "PIXEL_CNT: %d\n", (u32)(u8)puVar3[0x1c] | (*(volatile u8 *)((int)puVar3 + 0x71) & 0x1f) << 8);
    pcVar4 = pcVar4 + iVar1;
    iVar1 = CamOsSnprintf(pcVar4, nStrLen - ((int)pcVar4 - (int)sBuf), "LINE_CNT: %d\n", (u32)(u8)puVar3[0x1d] | (*(volatile u8 *)((int)puVar3 + 0x75) & 0x1f) << 8);
    pcVar4 = pcVar4 + iVar1;
    iVar1 = CamOsSnprintf(pcVar4, nStrLen - ((int)pcVar4 - (int)sBuf), "TOTAL_PIXEL_CNT: %d\n", (u32)(u8)puVar3[0x1e] | (*(volatile u8 *)((int)puVar3 + 0x79) & 0x1f) << 8);
    pcVar4 = pcVar4 + iVar1;
    iVar1 = CamOsSnprintf(pcVar4, nStrLen - ((int)pcVar4 - (int)sBuf), "TOTAL_LINE_CNT: %d\n", (u32)(u8)puVar3[0x1f] | (*(volatile u8 *)((int)puVar3 + 0x7d) & 0x1f) << 8);
    pcVar4 = pcVar4 + iVar1;
    iVar1 = CamOsSnprintf(pcVar4, nStrLen - ((int)pcVar4 - (int)sBuf), "LINE_HIT_CNT0: %d\n", (u32)(u8)puVar3[0x14] | (*(volatile u8 *)((int)puVar3 + 0x51) & 0x1f) << 8);
    pcVar4 = pcVar4 + iVar1;
    iVar1 = CamOsSnprintf(pcVar4, nStrLen - ((int)pcVar4 - (int)sBuf), "LINE_HIT_CNT1: %d\n", (u32)(u8)puVar3[0x15] | (*(volatile u8 *)((int)puVar3 + 0x55) & 0x1f) << 8);
    return (int)(pcVar4 + (iVar1 - (int)sBuf));
}

int HalVif_GetInfo(VIF_CHANNEL_e ch, HalVifInfo_t *pInfo)
{
    volatile u32 *puVar1;

    puVar1 = g_VIFReg[ch];
    if (ch & 0x1)
        puVar1 = puVar1 + 0x40;
    pInfo->bEn = *(volatile u8 *)((int)puVar1 + 1) >> 7;
    pInfo->nSrc = (u8)(((u32)*(volatile u8 *)((int)puVar1 + 1) << 0x1b) >> 0x1b);
    pInfo->nInputFmt = (u8)(((u32)*(volatile u8 *)((int)puVar1 + 0x19) << 0x1b) >> 0x1f);
    pInfo->nPixelFmt = (u8)(((u32)*(volatile u8 *)((int)puVar1 + 0x19) << 0x1c) >> 0x1e);
    pInfo->bHDR = (u8)(((u32)(u8)*puVar1 << 0x1b) >> 0x1f);
    pInfo->nVC = (u8)(((u32)*(volatile u8 *)((int)puVar1 + 1) << 0x1b) >> 0x1b);
    pInfo->nCropW = (((u32)(u8)puVar1[0x11] | (*(volatile u8 *)((int)puVar1 + 0x45) & 0x1f) << 8) + 1) - ((u32)(u8)puVar1[0x10] | (*(volatile u8 *)((int)puVar1 + 0x41) & 0x1f) << 8);
    pInfo->nCropH = (((u32)(u8)puVar1[0x13] | (*(volatile u8 *)((int)puVar1 + 0x4d) & 0x1f) << 8) + 1) - ((u32)(u8)puVar1[0x12] | (*(volatile u8 *)((int)puVar1 + 0x49) & 0x1f) << 8);
    pInfo->nRecvW = (u32)(u8)puVar1[0x1c] | (*(volatile u8 *)((int)puVar1 + 0x71) & 0x1f) << 8;
    pInfo->nRecvH = (u32)(u8)puVar1[0x1d] | (*(volatile u8 *)((int)puVar1 + 0x75) & 0x1f) << 8;
    pInfo->nCropX = (u32)(u8)puVar1[0x10] | (*(volatile u8 *)((int)puVar1 + 0x41) & 0x1f) << 8;
    pInfo->nCropY = (u32)(u8)puVar1[0x12] | (*(volatile u8 *)((int)puVar1 + 0x49) & 0x1f) << 8;
    return 0;
}
