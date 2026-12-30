#include <linux/gpio/driver.h>
#include "../pub/vif_datatype.h"
#include "../pub/hal_vif_reg.h"
#include "../inc/arch/infinity6b0_reg_isp_vif.h"
#include "../inc/arch/infinity6b0_reg_chiptop.h"
#include "../inc/arch/infinity6b0_reg_clkgen.h"
#include "../inc/arch/infinity6b0_reg_block.h"
#include "../../../drv/inc/vif_log.h"
#include "cam_os_wrapper.h"
#include "mdrv_padmux.h"
#include "mdrv_gpio_io.h"
#include "../../../drv/inc/vif_common.h"
#include "../../../../isp/isrcb/drv/pub/drv_isrcb.h"
#include "../../../../../include/common/mhal_common.h"
#include "../inc/arch/infinity6b0_reg_isp0.h"
#include "../../../common/isp_sys_api_vif.h"
#include "../../../drv/inc/drv_vif.h"

#define VIF_MCLK_37P125M 37125

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

void HalVifSetHandle(VifHandleId_e nHandleId, unsigned int nHandle);
inline unsigned int HalVifGetHandle(VifHandleId_e nHandleId);
unsigned int HalVifGetHandleSize(VifHandleId_e nHandleId);
unsigned int HalVifGetHandleBasePA(VifHandleId_e nHandleId);
void HalVifSetVifSnrPadMode(unsigned char nModeId, unsigned char nMode);
inline unsigned char HalVifGetVifSnrPadMode(unsigned char nModeId);
void HalVifSetVifSnrMclkMode(unsigned int nSNRPadID, unsigned char nMode);
void HalVifSetVifSnrPdnMode(unsigned char nMode);
void HalVifSetVifSnrRstMode(unsigned int nSNRPadID, unsigned char nMode);
void HalVifSetVifSnrHvsyncMode(unsigned char nMode);
void HalVifSetVifSnrPckMode(unsigned char nMode);
void HalVifSetMCLKSupport(unsigned int nSNRPadID, unsigned int nMclk, unsigned char nSupport);
int HalVifGetMCLKSupport(unsigned int nSNRPadID, unsigned int nMclk);
void HalVif_EnableIrq(VIF_CHANNEL_e ch);
int HalVif_ChnID2PhyChn(unsigned int nChnID, unsigned int *nPhyChn);
int HalVif_PhyChn2ChnID(unsigned int nPhyChn, unsigned int *nChnID);
int HalVif_ChnID2DevID(unsigned int nChnID, unsigned int *nDevID);
int HalVif_DevID2ChnID(unsigned int nDevID, unsigned int *nChnID);
int HalVif_GetChnBySNRPadID(unsigned int nSNRPadID, unsigned int *nPhyChn);
unsigned int HalVifGetHDRChnPair(VIF_CHANNEL_e ch);
int HalVifSetChnBaseAddr(VIF_CHANNEL_e ch);
void HalVifSetParallelPad(unsigned int nGroup, unsigned int nMode);
void HalVifSetMIPIPad(unsigned int nGroup, unsigned int nMode);
void HalVifSetBT656Pad(unsigned int nGroup, unsigned int nMode);
void HalVifSetVifSnrCtrlMode(unsigned int nGroup, unsigned int nMode);
void HalVifSetAllPadIn(unsigned int nGroup, unsigned int nMode);
void HalVif_SensorSWReset(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_IFStatusReset(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_SensorReset(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_SensorPowerDown(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
int HalVifDataIeConfig(unsigned int group, unsigned int nValue);
void HalVif_Ccir8BitDataPadConfig(VIF_CHANNEL_e ch, unsigned int nValue);
void HalVif_Ccir16BitDataPadConfig(VIF_CHANNEL_e ch, unsigned int nValue);
void HalVif_CcirCtrlPadConfig(VIF_CHANNEL_e ch, unsigned int nValue);
void HalVif_CcirPclkPadConfig(VIF_CHANNEL_e ch, unsigned int nValue);
void HalVif_ChannelAlignment(VIF_CHANNEL_e ch);
void HalVif_SensorChannelEnable(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_HDRen(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_HDRSelect(VIF_CHANNEL_e ch, VIF_HDR_SOURCE_e src);
VIF_ONOFF_e HalVif_SensorMask(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
unsigned int HalVif_GetSensorMask(VIF_CHANNEL_e ch);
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
void HalVif_Bt656Chanel(VIF_CHANNEL_e ch, unsigned int bt656_ch);
unsigned char HalVif_Bt656Field(VIF_CHANNEL_e ch);
void HalVIFLogDbgSel(unsigned int sel);
void HalVif_CaptureEn(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_IrqMask(VIF_CHANNEL_e ch, unsigned int mask);
void HalVif_IrqUnMask(VIF_CHANNEL_e ch, unsigned int mask);
short unsigned int HalVif_IrqMaskGet(VIF_CHANNEL_e ch);
void HalVif_IrqForce(VIF_CHANNEL_e ch, unsigned int mask);
void HalVif_IrqClr(VIF_CHANNEL_e ch, unsigned int mask);
void HalVif_IrqClr1(VIF_CHANNEL_e ch, unsigned int mask);
unsigned int HalVif_IrqFinalStatus(VIF_CHANNEL_e ch);
unsigned int HalVif_IrqRawStatus(VIF_CHANNEL_e ch);
void HalVif_Crop(VIF_CHANNEL_e ch, unsigned int x, unsigned int y, unsigned int width, unsigned int height);
void HalVif_PixCropStart(VIF_CHANNEL_e ch, unsigned int crop_start);
void HalVif_PixCropEnd(VIF_CHANNEL_e ch, unsigned int crop_end);
void HalVif_CropEnable(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_LineCropStart(VIF_CHANNEL_e ch, unsigned int crop_start);
void HalVif_LineCropEnd(VIF_CHANNEL_e ch, unsigned int crop_end);
unsigned int HalVif_GetLineCropEnd(VIF_CHANNEL_e ch);
void HalVif_Vif2IspLineCnt0(VIF_CHANNEL_e ch, unsigned int LineCnt);
void HalVif_Vif2IspLineCnt1(VIF_CHANNEL_e ch, unsigned int LineCnt);
void HalVif_LiSt(VIF_CHANNEL_e ch, unsigned int line);
void HalVif_LiCh(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_LiModeEn(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_LiEnd(VIF_CHANNEL_e ch, unsigned int line);
void HalVif_TotalPixelCount(VIF_CHANNEL_e ch, unsigned int pixel_cnt);
void HalVif_TotalLineCount(VIF_CHANNEL_e ch, unsigned int line_cnt);
void HalVif_PatTgenEn(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_PatDgenEn(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_PatHsgenEn(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_PatDgenRst(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff);
void HalVif_PatSensorArray(VIF_CHANNEL_e ch, VIF_BAYER_MODE_e bayer);
void HalVif_PatDeRate(VIF_CHANNEL_e ch, int rate);
void HalVif_PatImgWidthM1(VIF_CHANNEL_e ch, unsigned int width);
void HalVif_PatImgHeightM1(VIF_CHANNEL_e ch, unsigned int height);
void HalVif_PatVsLine(VIF_CHANNEL_e ch, unsigned int line);
void HalVif_PatHsPxl(VIF_CHANNEL_e ch, unsigned int pixel);
void HalVif_PatHblank(VIF_CHANNEL_e ch, unsigned int blankTime);
void HalVif_PatVblank(VIF_CHANNEL_e ch, unsigned int blankTime);
void HalVif_PatBlkWidthM1(VIF_CHANNEL_e ch, unsigned int width);
void HalVif_PatBlkHeightM1(VIF_CHANNEL_e ch, unsigned int height);
void HalVif_PatColorInitIdx(VIF_CHANNEL_e ch, unsigned int colorBarIndex);
void HalVif_PatColorPercent(VIF_CHANNEL_e ch, unsigned int colorPercent);
void HalVif_PatFrmChgRate(VIF_CHANNEL_e ch, unsigned int changeRate);
void HalVif_PatFrmChgX(VIF_CHANNEL_e ch, unsigned int shiftPixel);
void HalVif_PatFrmChgY(VIF_CHANNEL_e ch, unsigned int shiftPixel);
void HalVif_InputHsCnt(VIF_CHANNEL_e ch, unsigned int HSYNCCnt);
void HalVif_InputDeCnt(VIF_CHANNEL_e ch, unsigned int DECnt);
void HalVif_BT656InputSelect(VIF_CHANNEL_e ch, unsigned int bt656_input_sel);
void HalVif_BT656ChannelDetectEnable(VIF_CHANNEL_e ch, VIF_ONOFF_e bt656ch_det_en);
void HalVif_BT656ChannelDetectSelect(VIF_CHANNEL_e ch, VIF_BT656_CHANNEL_SELECT_e bt656ch_det_sel);
void HalVif_BT656BitSwap(VIF_CHANNEL_e ch, unsigned int bt656_bit_swap);
void HalVif_BT656VSDelay(VIF_CHANNEL_e ch, VIF_BT656_VSYNC_DELAY_e bt656_vs_delay);
void HalVif_BT656HsyncInvert(VIF_CHANNEL_e ch, unsigned int bt656_hsync_inv);
void HalVif_BT656VsyncInvert(VIF_CHANNEL_e ch, unsigned int bt656_vsync_inv);
void HalVif_BT656ClampEnable(VIF_CHANNEL_e ch, unsigned int bt656_clamp_en);
unsigned int HalVif_Bt656DetStatus0(VIF_CHANNEL_e ch);
unsigned int HalVif_Bt656DetStatus1(VIF_CHANNEL_e ch);
void HalVif_BT656VerticalCropSize(VIF_CHANNEL_e ch, unsigned int bt656_vertical_crop_size);
void HalVif_BT656HorizontalCropSize(VIF_CHANNEL_e ch, unsigned int bt656_horizontal_crop_size);
void HalVif_SetPclkSource(VIF_CHANNEL_e ch, VifPclk_e eClk, unsigned char inverse, unsigned char gating);
void HalVif_BT656SE1MX(unsigned int nGroup);
void HalVif_BT656DE2MX(unsigned int nGroup);
void HalVif_BT656SE2MX(unsigned int nGroup);
void HalVif_ParallelPclkSrc(unsigned int nGroup, unsigned int nChn);
int HalVif_ConvertMCLK(unsigned int nMclk, VifMclk_e *eMclk);
void HalVif_SetMCLK(unsigned int nSNRPadID, unsigned char nGating, unsigned int nMclk);
int HalVif_QueryMCLK(unsigned int nSNRPadID, unsigned int nMclk);
void HalVif_EnableParallelIF(VIF_CHANNEL_e ch, unsigned char en);
void HalVif_GetVifInfo(VIF_CHANNEL_e ch, VifInfo_t *info);
void HalVif_GlobalInit(void);
short unsigned int HalVif_FrameStartIrqFinalStatus(void);
void HalVif_FrameStartIrqMask(short unsigned int ch_bitmask, unsigned char on_off);
void HalVif_FrameStartIrqClr(short unsigned int ch_bitmask);
int HalVif_SetIOPad(unsigned int nSNRPadID, unsigned int eBusType, unsigned int nPara);
void HalVif_IspClkCtrl(VifClkgenIsp_e nFreq, unsigned char nEn);
int HalVif_ShowInfo(VIF_CHANNEL_e ch, char *sBuf, unsigned int nStrLen);
int HalVif_GetInfo(VIF_CHANNEL_e ch, HalVifInfo_t *pInfo);

unsigned int *g_VIFReg[2];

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

VifPadConfig_t g_VifSnrPadMode[10] = {
    {0, "vif_sr0_par_mode"},
    {0, "vif_sr0_parallel_rst_mode"},
    {0, "vif_sr0_parallel_pdn_mode"},
    {0, "vif_sr0_mipi_mode"},
    {0, "vif_sr0_mipi_rst_mode"},
    {0, "vif_sr0_mipi_pdn_mode"},
    {0, "vif_sr0_mclk_mode"},
    {0, "vif_sr0_hvsync_mode"},
    {0, "vif_sr0_pck_mode"},
    {0, "vif_sr0_bt656_mode"},
};

unsigned char g_VifMclkSupport_37125[1];

unsigned int g_snr_gpio_puse[1];

volatile unsigned int ulgvif_def_mask[2] = {412, 412};

const char *_StrVifSrc[6] = {"MIPI0", "MIPI1", "MIPI2", "PARALLEL0", "PARALLEL1", "BT656"};
const char _PixFmt[4] = {8, 10, 16, 12};
const char *_InputFmt[2] = {"YUV422", "RGB"};

void HalVifSetHandle(VifHandleId_e nHandleId, unsigned int nHandle)
{
    g_tVifHandle[nHandleId].nHandle = nHandle;
}

inline unsigned int HalVifGetHandle(VifHandleId_e nHandleId)
{
    return g_tVifHandle[nHandleId].nHandle;
}

unsigned int HalVifGetHandleSize(VifHandleId_e nHandleId)
{
    return g_tVifHandle[nHandleId].nSize;
}

unsigned int HalVifGetHandleBasePA(VifHandleId_e nHandleId)
{
    return g_tVifHandle[nHandleId].nBasePA;
}

void HalVifSetVifSnrPadMode(unsigned char nModeId, unsigned char nMode)
{
    g_VifSnrPadMode[nModeId].nPadConfigMode = nMode;
}

inline unsigned char HalVifGetVifSnrPadMode(unsigned char nModeId)
{
    return g_VifSnrPadMode[nModeId].nPadConfigMode;
}

void HalVifSetVifSnrMclkMode(unsigned int nSNRPadID, unsigned char nMode)
{
    infinity6b0_reg_chiptop *pChipTopHnd = (infinity6b0_reg_chiptop *)HalVifGetHandle(VIF_HANDLE_CHIPTOP);

    pChipTopHnd->reg_sr_mclk_mode = nMode;
    VIFLOG(VIF_LOG_LV_INFO, "[%s] MCLK mode= %d\n",__func__,pChipTopHnd->reg_sr_mclk_mode);
}

void HalVifSetVifSnrPdnMode(unsigned char nMode)
{
    infinity6b0_reg_chiptop *pChipTopHnd = (infinity6b0_reg_chiptop *)HalVifGetHandle(VIF_HANDLE_CHIPTOP);

    pChipTopHnd->reg_sr_pdn_mode = nMode;
    VIFLOG(VIF_LOG_LV_INFO, "[%s] PDN mode= %d\n",__func__,pChipTopHnd->reg_sr_pdn_mode);
}

void HalVifSetVifSnrRstMode(unsigned int nSNRPadID, unsigned char nMode)
{
    infinity6b0_reg_chiptop *pChipTopHnd = (infinity6b0_reg_chiptop *)HalVifGetHandle(VIF_HANDLE_CHIPTOP);

    pChipTopHnd->reg_sr_rst_mode = nMode;
    VIFLOG(VIF_LOG_LV_INFO, "[%s] RST mode= %d\n",__func__,pChipTopHnd->reg_sr_rst_mode);
}

void HalVifSetVifSnrHvsyncMode(unsigned char nMode)
{
    infinity6b0_reg_chiptop *pChipTopHnd = (infinity6b0_reg_chiptop *)HalVifGetHandle(VIF_HANDLE_CHIPTOP);

    pChipTopHnd->reg_sr_hvsync_mode = nMode;
    VIFLOG(VIF_LOG_LV_INFO, "[%s] Hvsync mode= %d\n",__func__,pChipTopHnd->reg_sr_hvsync_mode);
}

void HalVifSetVifSnrPckMode(unsigned char nMode)
{
    infinity6b0_reg_chiptop *pChipTopHnd = (infinity6b0_reg_chiptop *)HalVifGetHandle(VIF_HANDLE_CHIPTOP);

    pChipTopHnd->reg_sr_pck_mode = nMode;
    VIFLOG(VIF_LOG_LV_INFO, "[%s] PCK mode= %d\n",__func__,pChipTopHnd->reg_sr_pck_mode);
}

void HalVifSetMCLKSupport(unsigned int nSNRPadID, unsigned int nMclk, unsigned char nSupport)
{
    u32 uVar1;

    if (nSNRPadID == 0)
    {
        if (nMclk == 0x9105)
        {
            g_VifMclkSupport_37125[0] = nSupport;
            return;
        }
        uVar1 = VIFLogGetEn();
        if ((int)(uVar1 << 0x1c) < 0)
        {
            CamOsPrintf("[VIF] Invalid VIF MCLK.");
            return;
        }
    }
}

int HalVifGetMCLKSupport(unsigned int nSNRPadID, unsigned int nMclk)
{
    u32 uVar1;

    if (nSNRPadID == 0)
    {
        if (nMclk == 0x9105)
        {
            return -(u32)(g_VifMclkSupport_37125[0] == 0);
        }
        uVar1 = VIFLogGetEn();
        if ((int)(uVar1 << 0x1c) < 0)
        {
            CamOsPrintf("[VIF] Invalid VIF MCLK.");
        }
    }
    return -1;
}

void HalVif_EnableIrq(VIF_CHANNEL_e ch)
{
    u32 uVar1;

    uVar1 = VIFLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
    {
        CamOsPrintf("[%s] line:%d infinity6B0 TBD\n",__FUNCTION__,0xd5);
        return;
    }
}

int HalVif_ChnID2PhyChn(unsigned int nChnID, unsigned int *nPhyChn)
{
    switch (nChnID)
    {
        case 0:
            *nPhyChn = 0;
            break;
        case 4:
            *nPhyChn = 1;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] Error, No such chn %d\n",__func__,nChnID);
            return -1;
    }
    return 0;
}

int HalVif_PhyChn2ChnID(unsigned int nPhyChn, unsigned int *nChnID)
{
    int ret = 0;

    switch (nPhyChn)
    {
        case 0:
            *nChnID = 0;
            break;
        case 1:
            *nChnID = 4;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] Error, No such chn %d\n",__func__,nPhyChn);
            ret = -1;
            break;
    }

    return ret;
}

int HalVif_ChnID2DevID(unsigned int nChnID, unsigned int *nDevID)
{
    switch (nChnID)
    {
        case 0:
            *nDevID = 0;
            break;
        case 4:
            *nDevID = 1;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] Error, No such chn %d\n",__func__,nChnID);
            return -1;
    }
    return 0;
}

int HalVif_DevID2ChnID(unsigned int nDevID, unsigned int *nChnID)
{
    int ret = 0;

    switch (nDevID)
    {
        case 0:
            *nChnID = 0;
            break;
        case 1:
            *nChnID = 4;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] Error, No such device %d\n",__func__,nDevID);
            ret = -1;
            break;
    }

    return ret;
}

int HalVif_GetChnBySNRPadID(unsigned int nSNRPadID, unsigned int *nPhyChn)
{
    int ret = 0;

    switch (nSNRPadID)
    {
        case 0:
            *nPhyChn = 0;
            break;
        case 1:
            *nPhyChn = 2;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] Error, No such sensor pad %d\n",__func__,nSNRPadID);
            ret = -1;
            break;
    }

    return ret;
}

unsigned int HalVifGetHDRChnPair(VIF_CHANNEL_e ch)
{
    unsigned int ret = 0;

    switch (ch)
    {
        case VIF_CHANNEL_0:
            ret = 1;
            break;
        case VIF_CHANNEL_1:
            ret = 0;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] Error, No HDR pair channel \n",__func__);
            break;
    }

    return ret;
}

int HalVifSetChnBaseAddr(VIF_CHANNEL_e ch)
{
    int ret = 0;

    switch (ch)
    {
        case VIF_CHANNEL_0:
        case VIF_CHANNEL_1:
            g_VIFReg[ch] = (unsigned int *)HalVifGetHandle(VIF_HANDLE_VIF1);
            VIFLOG(VIF_LOG_LV_INFO, "[%s] g_VIFReg[%d]: %p\n",__func__,ch,g_VIFReg[ch]);
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] VIF chanel number %d not support\n",__func__,ch);
            ret = -2;
            break;
    }

    return ret;
}

void HalVifSetParallelPad(unsigned int nGroup, unsigned int nMode)
{
    infinity6b0_reg_chiptop *pChipTopHnd = (infinity6b0_reg_chiptop *)HalVifGetHandle(VIF_HANDLE_CHIPTOP);

    if (nGroup == 0)
    {
        pChipTopHnd->reg_sr_mode = nMode;
        if (nMode == 4)
        {
            pChipTopHnd->reg_sr_rst_mode = 2;
            pChipTopHnd->reg_sr_pdn_mode = 2;
        }
    }
    else
    {
        VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF group number \n",__func__);
    }
}

void HalVifSetMIPIPad(unsigned int nGroup, unsigned int nMode)
{
    infinity6b0_reg_chiptop *pChipTopHnd = (infinity6b0_reg_chiptop *)HalVifGetHandle(VIF_HANDLE_CHIPTOP);

    if (nGroup == 0)
    {
        pChipTopHnd->reg_mipi_pad_in = nMode;
    }
    else
    {
        VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF group number \n",__func__);
    }
}

void HalVifSetBT656Pad(unsigned int nGroup, unsigned int nMode)
{
    infinity6b0_reg_chiptop *pChipTopHnd = (infinity6b0_reg_chiptop *)HalVifGetHandle(VIF_HANDLE_CHIPTOP);

    if (nGroup == 0)
    {
        pChipTopHnd->reg_ccir_mode = nMode;
        if (nMode == 3)
        {
            pChipTopHnd->reg_sr_rst_mode = 2;
            pChipTopHnd->reg_sr_pdn_mode = 2;
        }
    }
    else
    {
        VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF group number \n",__func__);
    }
}

void HalVifSetVifSnrCtrlMode(unsigned int nGroup, unsigned int nMode)
{

}

void HalVifSetAllPadIn(unsigned int nGroup, unsigned int nMode)
{
    infinity6b0_reg_chiptop *pChipTopHnd = (infinity6b0_reg_chiptop *)HalVifGetHandle(VIF_HANDLE_CHIPTOP);

    if (nGroup == 0)
    {
        pChipTopHnd->reg_allpad_in = nMode;
    }
    else if (nGroup == 1)
    {
        pChipTopHnd->reg_allpad_in = nMode;
    }
    else
    {
        VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF group number \n",__func__);
    }
}

void HalVif_SensorSWReset(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_sensor_sw_rstz = OnOff;
    else
        pReg->reg_vif_ch1_sensor_sw_rstz = OnOff;
}

void HalVif_IFStatusReset(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_if_state_rst = OnOff;
    else
        pReg->reg_vif_ch1_if_state_rst = OnOff;
}

void HalVif_SensorReset(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[0];

    if (ch % 2 == 0)
        pReg->reg_sensor00_rst = OnOff;
    else
        pReg->reg_sensor01_rst = OnOff;
}

void HalVif_SensorPowerDown(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[0];

    if (ch % 2 == 0)
        pReg->reg_sensor00_pwrdn = OnOff;
    else
        pReg->reg_sensor01_pwrdn = OnOff;
}

int HalVifDataIeConfig(unsigned int group, unsigned int nValue)
{
    u32 uVar1;

    uVar1 = g_tVifHandle[10].nHandle;
    if (group == 0)
    {
        *(volatile u8 *)(g_tVifHandle[10].nHandle + 0xe0) = 0xff;
        *(volatile u8 *)(uVar1 + 0xe1) = 0xff;
        *(volatile u8 *)(uVar1 + 0xe8) = 0xff;
        *(volatile u8 *)(uVar1 + 0xe9) = 0xff;
        *(volatile u8 *)(uVar1 + 0xec) = *(volatile u8 *)(uVar1 + 0xec) | 3;
        *(volatile u8 *)(uVar1 + 0xf0) = 0;
        *(volatile u8 *)(uVar1 + 0xf4) = *(volatile u8 *)(uVar1 + 0xf4) & 0xfc;
        *(volatile u8 *)(uVar1 + 0xe4) = *(volatile u8 *)(uVar1 + 0xe4) | 3;
        *(volatile u8 *)(uVar1 + 0xf1) = 0;
        *(volatile u8 *)(uVar1 + 0xf8) = 0;
        *(volatile u8 *)(uVar1 + 0xf9) = 0;
        *(volatile u8 *)(uVar1 + 0xfc) = *(volatile u8 *)(uVar1 + 0xfc) & 0xfc;
    }
    else
    {
        uVar1 = VIFLogGetEn();
        if ((int)(uVar1 << 0x1c) < 0)
        {
            CamOsPrintf("[%s] Warning, No such group %d\n",__func__,group);
        }
    }
    return 0;
}

void HalVif_Ccir8BitDataPadConfig(VIF_CHANNEL_e ch, unsigned int nValue)
{
    u32 uVar1;

    uVar1 = VIFLogGetEn();
    if ((int)(uVar1 << 0x1c) < 0)
    {
        CamOsPrintf("[%s] line:%d infinity6b0 TBD\n",__FUNCTION__,0x224);
        return;
    }
}

void HalVif_Ccir16BitDataPadConfig(VIF_CHANNEL_e ch, unsigned int nValue)
{
    u32 uVar1;

    uVar1 = VIFLogGetEn();
    if ((int)(uVar1 << 0x1c) < 0)
    {
        CamOsPrintf("[%s] line:%d infinity6b0 TBD\n",__FUNCTION__,0x23c);
        return;
    }
}

void HalVif_CcirCtrlPadConfig(VIF_CHANNEL_e ch, unsigned int nValue)
{
    u32 uVar1;

    uVar1 = VIFLogGetEn();
    if ((int)(uVar1 << 0x1c) < 0)
    {
        CamOsPrintf("[%s] line:%d infinity6b0 TBD\n",__FUNCTION__,0x24e);
        return;
    }
}

void HalVif_CcirPclkPadConfig(VIF_CHANNEL_e ch, unsigned int nValue)
{
    u32 uVar1;

    uVar1 = VIFLogGetEn();
    if ((int)(uVar1 << 0x1c) < 0)
    {
        CamOsPrintf("[%s] line:%d infinity6b0 TBD\n",__FUNCTION__,0x266);
        return;
    }
}

void HalVif_ChannelAlignment(VIF_CHANNEL_e ch)
{
    u32 uVar1;

    uVar1 = VIFLogGetEn();
    if ((int)(uVar1 << 0x1c) < 0)
    {
        CamOsPrintf("[%s] line:%d infinity6b0 TBD\n",__FUNCTION__,0x27e);
        return;
    }
}

void HalVif_SensorChannelEnable(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_en = OnOff;
    else
        pReg->reg_vif_ch1_en = OnOff;
}

void HalVif_HDRen(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_hdr_en = OnOff;
    else
        pReg->reg_vif_ch1_hdr_en = OnOff;
}

void HalVif_HDRSelect(VIF_CHANNEL_e ch, VIF_HDR_SOURCE_e src)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_hdr_sel = src;
    else
        pReg->reg_vif_ch1_hdr_sel = src;
}

VIF_ONOFF_e HalVif_SensorMask(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];
    VIF_ONOFF_e ret;

    if (ch % 2 == 0)
    {
        ret = pReg->reg_vif_ch0_sensor_mask;
        pReg->reg_vif_ch0_sensor_mask = OnOff;
    }
    else
    {
        ret = pReg->reg_vif_ch1_sensor_mask;
        pReg->reg_vif_ch1_sensor_mask = OnOff;
    }

    return ret;
}

unsigned int HalVif_GetSensorMask(VIF_CHANNEL_e ch)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        return pReg->reg_vif_ch0_sensor_mask;
    else
        return pReg->reg_vif_ch1_sensor_mask;
}

void HalVif_IfDeMode(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_if_de_mode = OnOff;
    else
        pReg->reg_vif_ch1_if_de_mode = OnOff;
}

void HalVif_EnSWStrobe(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_en_sw_strobe = OnOff;
    else
        pReg->reg_vif_ch1_en_sw_strobe = OnOff;
}

void HalVif_SWStrobe(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_sw_strobe = OnOff;
    else
        pReg->reg_vif_ch1_sw_strobe = OnOff;
}

void HalVif_StrobePolarity(VIF_CHANNEL_e ch, VIF_STROBE_POLARITY_e polarity)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_strobe_polarity = polarity;
    else
        pReg->reg_vif_ch1_strobe_polarity = polarity;
}

void HalVif_StrobeStart(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_strobe_start = OnOff;
    else
        pReg->reg_vif_ch1_strobe_start = OnOff;
}

void HalVif_StrobeRef(VIF_CHANNEL_e ch, VIF_STROBE_VERTICAL_START_e startType)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_strobe_ref = startType;
    else
        pReg->reg_vif_ch1_strobe_ref = startType;
}

void HalVif_StrobeEnd(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_strobe_end = OnOff;
    else
        pReg->reg_vif_ch1_strobe_end = OnOff;
}

void HalVif_EnHWStrobe(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_en_hw_strobe = OnOff;
    else
        pReg->reg_vif_ch1_en_hw_strobe = OnOff;
}

void HalVif_HWStrobeCNT(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_hw_strobe_cnt = OnOff;
    else
        pReg->reg_vif_ch1_hw_strobe_cnt = OnOff;
}

void HalVif_HWLongStrobeEndRef(VIF_CHANNEL_e ch, VIF_STROBE_VERTICAL_START_e startType)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_hw_long_strobe_end_ref = startType;
    else
        pReg->reg_vif_ch1_hw_long_strobe_end_ref = startType;
}

void HalVif_HWStrobeMode(VIF_CHANNEL_e ch, VIF_STROBE_MODE_e strobMode)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_hw_strobe_mode = strobMode;
    else
        pReg->reg_vif_ch1_hw_strobe_mode = strobMode;
}

void HalVif_SensorFormatLeftSht(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_sensor_format_left_sht = OnOff;
    else
        pReg->reg_vif_ch1_sensor_format_left_sht = OnOff;
}

void HalVif_SensorBitSwap(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_sensor_bit_swap = OnOff;
    else
        pReg->reg_vif_ch1_sensor_bit_swap = OnOff;
}

void HalVif_SensorHsyncPolarity(VIF_CHANNEL_e ch, VIF_SENSOR_POLARITY_e polarity)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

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
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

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
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
    {
        pReg->reg_vif_ch0_sensor_hsync_polarity = 1;
        pReg->reg_vif_ch0_sensor_hs_dly = 1;
        pReg->reg_vif_ch0_hsync_invert = 0;
    }
    else
    {
        pReg->reg_vif_ch1_sensor_hsync_polarity = 1;
        pReg->reg_vif_ch0_sensor_hs_dly = 1;
        pReg->reg_vif_ch0_hsync_invert = 0;
    }
}

void HalVif_SensorVsyncPolarityBt656(VIF_CHANNEL_e ch, VIF_SENSOR_POLARITY_e polarity)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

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
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_sensor_format = format;
    else
        pReg->reg_vif_ch1_sensor_format = format;
}

void HalVif_SelectSource(VIF_CHANNEL_e ch, VIF_CHANNEL_SOURCE_e src)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_src_sel = src;
    else
        pReg->reg_vif_ch1_src_sel = src;
}

void HalVif_SensorRgbIn(VIF_CHANNEL_e ch, VIF_SENSOR_INPUT_FORMAT_e format)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_sensor_rgb_in = format;
    else
        pReg->reg_vif_ch1_sensor_rgb_in = format;
}

void HalVif_SensorFormatExtMode(VIF_CHANNEL_e ch, VIF_SENSOR_BIT_MODE_e mode)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_sensor_format_ext_mode = mode;
    else
        pReg->reg_vif_ch1_sensor_format_ext_mode = mode;
}

void HalVif_SensorYc16Bit(VIF_CHANNEL_e ch, VIF_SENSOR_YC_INPUT_FORMAT_e format)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_sensor_yc16bit = format;
    else
        pReg->reg_vif_ch1_sensor_yc16bit = format;
}

void HalVif_SensorVsDly(VIF_CHANNEL_e ch, VIF_SENSOR_VS_DELAY_e delay)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_sensor_vs_dly = delay;
    else
        pReg->reg_vif_ch1_sensor_vs_dly = delay;
}

void HalVif_SensorHsDly(VIF_CHANNEL_e ch, VIF_SENSOR_HS_DELAY_e delay)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_sensor_hs_dly = delay;
    else
        pReg->reg_vif_ch1_sensor_hs_dly = delay;
}

void HalVif_Bt656Yc16bitMode(VIF_CHANNEL_e ch, VIF_SENSOR_BT656_FORMAT_e format)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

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

void HalVif_Bt656Chanel(VIF_CHANNEL_e ch, unsigned int bt656_ch)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_bt656_ch = bt656_ch;
    else
        pReg->reg_vif_ch1_bt656_ch = bt656_ch;
}

unsigned char HalVif_Bt656Field(VIF_CHANNEL_e ch)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        return pReg->reg_vif_ch0_bt656_fd;
    return pReg->reg_vif_ch1_bt656_fd;
}

void HalVIFLogDbgSel(unsigned int sel)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[0];

    pReg->reg_vif_debug_sel = sel;
}

void HalVif_CaptureEn(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_capture_en = OnOff;
    else
        pReg->reg_vif_ch1_capture_en = OnOff;
}

void HalVif_IrqMask(VIF_CHANNEL_e ch, unsigned int mask)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
    {
        pReg->reg_vif_ch0_c_irq_mask |= mask;
    }
    else
    {
        pReg->reg_vif_ch1_c_irq_mask |= mask;
    }
}

void HalVif_IrqUnMask(VIF_CHANNEL_e ch, unsigned int mask)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
    {
        pReg->reg_vif_ch0_c_irq_mask &= ~mask;
    }
    else
    {
        pReg->reg_vif_ch1_c_irq_mask &= ~mask;
    }
}

short unsigned int HalVif_IrqMaskGet(VIF_CHANNEL_e ch)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        return pReg->reg_vif_ch0_c_irq_mask;
    else
        return pReg->reg_vif_ch1_c_irq_mask;
}

void HalVif_IrqForce(VIF_CHANNEL_e ch, unsigned int mask)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_c_irq_force = mask;
    else
        pReg->reg_vif_ch1_c_irq_force = mask;
}

void HalVif_IrqClr(VIF_CHANNEL_e ch, unsigned int mask)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
    {
        pReg->reg_vif_ch0_c_irq_clr = mask;
    }
    else
    {
        pReg->reg_vif_ch1_c_irq_clr = mask;
    }
}

void HalVif_IrqClr1(VIF_CHANNEL_e ch, unsigned int mask)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
    {
        pReg->reg_vif_ch0_c_irq_clr |= mask;
        pReg->reg_vif_ch0_c_irq_clr &= ~mask;
    }
    else
    {
        pReg->reg_vif_ch1_c_irq_clr |= mask;
        pReg->reg_vif_ch1_c_irq_clr &= ~mask;
    }
}

unsigned int HalVif_IrqFinalStatus(VIF_CHANNEL_e ch)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        return pReg->reg_vif_ch0_irq_final_status;
    else
        return pReg->reg_vif_ch1_irq_final_status;
}

unsigned int HalVif_IrqRawStatus(VIF_CHANNEL_e ch)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        return pReg->reg_vif_ch0_irq_raw_status;
    else
        return pReg->reg_vif_ch1_irq_raw_status;
}

void HalVif_Crop(VIF_CHANNEL_e ch, unsigned int x, unsigned int y, unsigned int width, unsigned int height)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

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

void HalVif_PixCropStart(VIF_CHANNEL_e ch, unsigned int crop_start)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pix_crop_st = crop_start;
    else
        pReg->reg_vif_ch1_pix_crop_st = crop_start;
}

void HalVif_PixCropEnd(VIF_CHANNEL_e ch, unsigned int crop_end)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pix_crop_end = crop_end;
    else
        pReg->reg_vif_ch1_pix_crop_end = crop_end;
}

void HalVif_CropEnable(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_crop_en = OnOff;
    else
        pReg->reg_vif_ch1_crop_en = OnOff;
}

void HalVif_LineCropStart(VIF_CHANNEL_e ch, unsigned int crop_start)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_line_crop_st = crop_start;
    else
        pReg->reg_vif_ch1_line_crop_st = crop_start;
}

void HalVif_LineCropEnd(VIF_CHANNEL_e ch, unsigned int crop_end)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_line_crop_end = crop_end;
    else
        pReg->reg_vif_ch1_line_crop_end = crop_end;
}

unsigned int HalVif_GetLineCropEnd(VIF_CHANNEL_e ch)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        return pReg->reg_vif_ch0_line_crop_end;
    else
        return pReg->reg_vif_ch1_line_crop_end;
}

void HalVif_Vif2IspLineCnt0(VIF_CHANNEL_e ch, unsigned int LineCnt)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_vif2isp_line_cnt0 = LineCnt;
    else
        pReg->reg_vif_ch1_vif2isp_line_cnt0 = LineCnt;
}

void HalVif_Vif2IspLineCnt1(VIF_CHANNEL_e ch, unsigned int LineCnt)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_vif2isp_line_cnt1 = LineCnt;
    else
        pReg->reg_vif_ch1_vif2isp_line_cnt1 = LineCnt;
}

void HalVif_LiSt(VIF_CHANNEL_e ch, unsigned int line)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_li_st = line;
    else
        pReg->reg_vif_ch1_li_st = line;
}

void HalVif_LiCh(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_li_ch = OnOff;
    else
        pReg->reg_vif_ch1_li_ch = OnOff;
}

void HalVif_LiModeEn(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_li_mode_en = OnOff;
    else
        pReg->reg_vif_ch1_li_mode_en = OnOff;
}

void HalVif_LiEnd(VIF_CHANNEL_e ch, unsigned int line)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_li_end = line;
    else
        pReg->reg_vif_ch1_li_end = line;
}

void HalVif_TotalPixelCount(VIF_CHANNEL_e ch, unsigned int pixel_cnt)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_total_pix_cnt = pixel_cnt;
    else
        pReg->reg_vif_ch1_total_pix_cnt = pixel_cnt;
}

void HalVif_TotalLineCount(VIF_CHANNEL_e ch, unsigned int line_cnt)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_total_line_cnt = line_cnt;
    else
        pReg->reg_vif_ch1_total_line_cnt = line_cnt;
}

void HalVif_PatTgenEn(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pat_tgen_en = OnOff;
    else
        pReg->reg_vif_ch1_pat_tgen_en = OnOff;
}

void HalVif_PatDgenEn(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pat_dgen_en = OnOff;
    else
        pReg->reg_vif_ch1_pat_dgen_en = OnOff;
}

void HalVif_PatHsgenEn(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pat_hsgen_en = OnOff;
    else
        pReg->reg_vif_ch1_pat_hsgen_en = OnOff;
}

void HalVif_PatDgenRst(VIF_CHANNEL_e ch, VIF_ONOFF_e OnOff)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pat_dgen_rst = OnOff;
    else
        pReg->reg_vif_ch1_pat_dgen_rst = OnOff;
}

void HalVif_PatSensorArray(VIF_CHANNEL_e ch, VIF_BAYER_MODE_e bayer)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pat_sensor_array = bayer;
    else
        pReg->reg_vif_ch1_pat_sensor_array = bayer;
}

void HalVif_PatDeRate(VIF_CHANNEL_e ch, int rate)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pat_de_rate = rate;
    else
        pReg->reg_vif_ch1_pat_de_rate = rate;
}

void HalVif_PatImgWidthM1(VIF_CHANNEL_e ch, unsigned int width)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pat_img_width_m1 = width;
    else
        pReg->reg_vif_ch1_pat_img_width_m1 = width;
}

void HalVif_PatImgHeightM1(VIF_CHANNEL_e ch, unsigned int height)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pat_img_height_m1 = height;
    else
        pReg->reg_vif_ch1_pat_img_height_m1 = height;
}

void HalVif_PatVsLine(VIF_CHANNEL_e ch, unsigned int line)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pat_vs_line = line;
    else
        pReg->reg_vif_ch1_pat_vs_line = line;
}

void HalVif_PatHsPxl(VIF_CHANNEL_e ch, unsigned int pixel)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pat_hs_pxl = pixel;
    else
        pReg->reg_vif_ch1_pat_hs_pxl = pixel;
}

void HalVif_PatHblank(VIF_CHANNEL_e ch, unsigned int blankTime)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pat_hblank = blankTime;
    else
        pReg->reg_vif_ch1_pat_hblank = blankTime;
}

void HalVif_PatVblank(VIF_CHANNEL_e ch, unsigned int blankTime)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pat_vblank = blankTime;
    else
        pReg->reg_vif_ch1_pat_vblank = blankTime;
}

void HalVif_PatBlkWidthM1(VIF_CHANNEL_e ch, unsigned int width)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pat_blk_width_m1 = width;
    else
        pReg->reg_vif_ch1_pat_blk_width_m1 = width;
}

void HalVif_PatBlkHeightM1(VIF_CHANNEL_e ch, unsigned int height)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pat_blk_height_m1 = height;
    else
        pReg->reg_vif_ch1_pat_blk_height_m1 = height;
}

void HalVif_PatColorInitIdx(VIF_CHANNEL_e ch, unsigned int colorBarIndex)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pat_color_init_idx = colorBarIndex;
    else
        pReg->reg_vif_ch1_pat_color_init_idx = colorBarIndex;
}

void HalVif_PatColorPercent(VIF_CHANNEL_e ch, unsigned int colorPercent)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pat_color_percent = colorPercent;
    else
        pReg->reg_vif_ch1_pat_color_percent = colorPercent;
}

void HalVif_PatFrmChgRate(VIF_CHANNEL_e ch, unsigned int changeRate)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pat_frm_chg_rate = changeRate;
    else
        pReg->reg_vif_ch1_pat_frm_chg_rate = changeRate;
}

void HalVif_PatFrmChgX(VIF_CHANNEL_e ch, unsigned int shiftPixel)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pat_frm_chg_x = shiftPixel;
    else
        pReg->reg_vif_ch1_pat_frm_chg_x = shiftPixel;
}

void HalVif_PatFrmChgY(VIF_CHANNEL_e ch, unsigned int shiftPixel)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_pat_frm_chg_y = shiftPixel;
    else
        pReg->reg_vif_ch1_pat_frm_chg_y = shiftPixel;
}

void HalVif_InputHsCnt(VIF_CHANNEL_e ch, unsigned int HSYNCCnt)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_input_hs_cnt = HSYNCCnt;
    else
        pReg->reg_vif_ch1_input_hs_cnt = HSYNCCnt;
}

void HalVif_InputDeCnt(VIF_CHANNEL_e ch, unsigned int DECnt)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_input_de_cnt = DECnt;
    else
        pReg->reg_vif_ch1_input_de_cnt = DECnt;
}

void HalVif_BT656InputSelect(VIF_CHANNEL_e ch, unsigned int bt656_input_sel)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
    {
        pReg->reg_vif_ch0_bt656_input_sel = bt656_input_sel;
        pReg->reg_vif_ch0_bt656_ext_mux0 = bt656_input_sel;
        pReg->reg_vif_ch0_dummy = 0;
    }
    else
    {
        pReg->reg_vif_ch1_bt656_input_sel = bt656_input_sel;
        pReg->reg_vif_ch1_bt656_ext_mux0 = bt656_input_sel;
        pReg->reg_vif_ch1_dummy = 0;
    }
}

void HalVif_BT656ChannelDetectEnable(VIF_CHANNEL_e ch, VIF_ONOFF_e bt656ch_det_en)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_bt656_ch_det_en = bt656ch_det_en;
    else
        pReg->reg_vif_ch1_bt656_ch_det_en = bt656ch_det_en;
}

void HalVif_BT656ChannelDetectSelect(VIF_CHANNEL_e ch, VIF_BT656_CHANNEL_SELECT_e bt656ch_det_sel)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_bt656_ch_det_sel = bt656ch_det_sel;
    else
        pReg->reg_vif_ch1_bt656_ch_det_sel = bt656ch_det_sel;
}

void HalVif_BT656BitSwap(VIF_CHANNEL_e ch, unsigned int bt656_bit_swap)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_bt656_bit_swap = bt656_bit_swap;
    else
        pReg->reg_vif_ch1_bt656_bit_swap = bt656_bit_swap;
}

void HalVif_BT656VSDelay(VIF_CHANNEL_e ch, VIF_BT656_VSYNC_DELAY_e bt656_vs_delay)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_bt656_vs_sel = bt656_vs_delay;
    else
        pReg->reg_vif_ch1_bt656_vs_sel = bt656_vs_delay;
}

void HalVif_BT656HsyncInvert(VIF_CHANNEL_e ch, unsigned int bt656_hsync_inv)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_bt656_hs_inv = bt656_hsync_inv;
    else
        pReg->reg_vif_ch1_bt656_hs_inv = bt656_hsync_inv;
}

void HalVif_BT656VsyncInvert(VIF_CHANNEL_e ch, unsigned int bt656_vsync_inv)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_bt656_vs_inv = bt656_vsync_inv;
    else
        pReg->reg_vif_ch1_bt656_vs_inv = bt656_vsync_inv;
}

void HalVif_BT656ClampEnable(VIF_CHANNEL_e ch, unsigned int bt656_clamp_en)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_bt656_clamp_en = bt656_clamp_en;
    else
        pReg->reg_vif_ch1_bt656_clamp_en = bt656_clamp_en;
}

unsigned int HalVif_Bt656DetStatus0(VIF_CHANNEL_e ch)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        return pReg->reg_vif_ch0_bt656_det_status0;
    return pReg->reg_vif_ch1_bt656_det_status0;
}

unsigned int HalVif_Bt656DetStatus1(VIF_CHANNEL_e ch)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        return pReg->reg_vif_ch0_bt656_det_status1;
    return pReg->reg_vif_ch1_bt656_det_status1;
}

void HalVif_BT656VerticalCropSize(VIF_CHANNEL_e ch, unsigned int bt656_vertical_crop_size)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_bt656_crop_v = bt656_vertical_crop_size;
    else
        pReg->reg_vif_ch1_bt656_crop_v = bt656_vertical_crop_size;
}

void HalVif_BT656HorizontalCropSize(VIF_CHANNEL_e ch, unsigned int bt656_horizontal_crop_size)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 == 0)
        pReg->reg_vif_ch0_bt656_crop_h = bt656_horizontal_crop_size;
    else
        pReg->reg_vif_ch1_bt656_crop_h = bt656_horizontal_crop_size;
}

void HalVif_SetPclkSource(VIF_CHANNEL_e ch, VifPclk_e eClk, unsigned char inverse, unsigned char gating)
{
    volatile infinity6b0_reg_block *pPclk = (volatile infinity6b0_reg_block *)HalVifGetHandle(VIF_HANDLE_ISPCLKGEN);
    unsigned int clk = ((eClk << 2) | (gating & 1)) | ((inverse & 1) << 1);

    switch (ch)
    {
        case VIF_CHANNEL_0:
            pPclk->reg_ckg_snr0 = clk;
            break;
        case VIF_CHANNEL_1:
            pPclk->reg_ckg_snr1 = clk;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF chanel number \n",__func__);
            break;
    }
}

void HalVif_BT656SE1MX(unsigned int nGroup)
{
    volatile infinity6b0_reg_block *pPclk = (volatile infinity6b0_reg_block *)HalVifGetHandle(VIF_HANDLE_ISPCLKGEN);

    switch (nGroup)
    {
        case 0:
            pPclk->reg_ckg_bt656_0 = 0xc;
            pPclk->reg_ckg_snr0 = 4;
            break;
        case 1:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF group number \n",__func__);
            break;
    }
}

void HalVif_BT656DE2MX(unsigned int nGroup)
{
    volatile infinity6b0_reg_block *pPclk = (volatile infinity6b0_reg_block *)HalVifGetHandle(VIF_HANDLE_ISPCLKGEN);

    if (nGroup == 0)
    {
        pPclk->reg_ckg_bt656_0 = 0;
        pPclk->reg_ckg_snr0 = 4;
        pPclk->reg_ckg_snr1 = 8;
    }
}

void HalVif_BT656SE2MX(unsigned int nGroup)
{
    volatile infinity6b0_reg_block *pPclk = (volatile infinity6b0_reg_block *)HalVifGetHandle(VIF_HANDLE_ISPCLKGEN);

    if (nGroup == 0)
    {
        pPclk->reg_ckg_bt656_0 = 0;
        pPclk->reg_ckg_snr0 = 4;
        pPclk->reg_ckg_snr1 = 8;
    }
}

void HalVif_ParallelPclkSrc(unsigned int nGroup, unsigned int nChn)
{
    u32 uVar1;
    char *a0;
    u32 uVar2;

    uVar1 = g_tVifHandle[7].nHandle;
    if (nGroup != 0)
    {
        if (nGroup < 3)
        {
            uVar1 = VIFLogGetEn();
            if (-1 < (int)(uVar1 << 0x1c))
            {
                return;
            }
            a0 = "[%s] err, over VIF group number \n";
        }
        else
        {
            uVar1 = VIFLogGetEn();
            if (-1 < (int)(uVar1 << 0x1c))
            {
                return;
            }
            a0 = "[%s] err, over VIF sensor number \n";
        }
LAB_0004cc8e:
        CamOsPrintf(a0,"HalVif_ParallelPclkSrc");
        return;
    }
    *(volatile u32 *)(g_tVifHandle[7].nHandle + 0x9c) = *(volatile u32 *)(g_tVifHandle[7].nHandle + 0x9c) & 0xfffffff0 ;
    if (nChn == 1)
    {
        uVar2 = *(volatile u32 *)(uVar1 + 0xa0) & 0xfffff0ff | 0xc00;
    }
    else
    {
        if (nChn != 0)
        {
            uVar1 = VIFLogGetEn();
            if (-1 < (int)(uVar1 << 0x1c))
            {
                return;
            }
            a0 = "[%s] err, over VIF channel number \n";
            goto LAB_0004cc8e;
        }
        uVar2 = *(volatile u32 *)(uVar1 + 0xa0) & 0xfffffff0 | 0xc;
    }
    *(volatile u32 *)(uVar1 + 0xa0) = uVar2;
}

int HalVif_ConvertMCLK(unsigned int nMclk, VifMclk_e *eMclk)
{
    int ret = 0;

    switch (nMclk)
    {
        case 27000:
            *eMclk = VIF_MCLK_27M;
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
        case 36000:
            *eMclk = VIF_MCLK_36M;
            break;
        case 54000:
            *eMclk = VIF_MCLK_54M;
            break;
        case 43200:
            *eMclk = VIF_MCLK_43P2M;
            break;
        case 61700:
            *eMclk = VIF_MCLK_61P7M;
            break;
        case 72000:
            *eMclk = VIF_MCLK_72M;
            break;
        case 48000:
            *eMclk = VIF_MCLK_48M;
            break;
        case 24000:
            *eMclk = VIF_MCLK_24M;
            break;
        case 37125:
            *eMclk = VIF_MCLK_LPLL;
            break;
        default:
            *eMclk = VIF_MCLK_27M;
            ret = -1;
            break;
    }
    return ret;
}

void HalVif_SetMCLK(unsigned int nSNRPadID, unsigned char nGating, unsigned int nMclk)
{
    volatile infinity6b0_reg_clkgen *pClkgenHnd = (volatile infinity6b0_reg_clkgen *)HalVifGetHandle(VIF_HANDLE_CLKGEN);
    int ret;
    short unsigned int nVal;
    VifMclk_e eMclk;

    ret = HalVif_ConvertMCLK(nMclk, &eMclk);
    if (ret == 0)
        nVal = (eMclk << 2) | (nGating ? 1 : 0);
    else
        nVal = 1;
    if (nSNRPadID == 0)
        pClkgenHnd->reg_ckg_sr_mclk = nVal;
    else
        VIFLOG(VIF_LOG_LV_INFO, "[VIF] Invalid VIF group for MCLK.");
}

int HalVif_QueryMCLK(unsigned int nSNRPadID, unsigned int nMclk)
{
    VifMclk_e eMclk;

    if (nMclk == VIF_MCLK_37P125M)
        return HalVifGetMCLKSupport(nSNRPadID, nMclk);

    return HalVif_ConvertMCLK(nMclk, (u32 *)&eMclk);
}

void HalVif_EnableParallelIF(VIF_CHANNEL_e ch, unsigned char en)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch == VIF_CHANNEL_0)
        pReg->reg_vif_ch0_sensor_sw_rstz = en != 0;
    else
        VIFLOG(VIF_LOG_LV_INFO, "[VIF] Invalid VIF channel for parallel interface.");
}

void HalVif_GetVifInfo(VIF_CHANNEL_e ch, VifInfo_t *info)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    info->uReceiveWidth = pReg->reg_vif_ch1_total_pix_cnt;
    info->uReceiveHeight = pReg->reg_vif_ch1_total_line_cnt;
}

void HalVif_GlobalInit(void)
{
    VIF_CHANNEL_e nPhyChn;

    for (nPhyChn = VIF_CHANNEL_0; nPhyChn < VIF_CHANNEL_NUM; nPhyChn++)
        HalVif_SensorChannelEnable(nPhyChn, VIF_DISABLE);
}

short unsigned int HalVif_FrameStartIrqFinalStatus(void)
{
    u32 uVar1;

    uVar1 = VIFLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
    {
        CamOsPrintf("[%s] line:%d infinity5 TBD\n",__FUNCTION__,0xb40);
    }
    return 0;
}

void HalVif_FrameStartIrqMask(short unsigned int ch_bitmask, unsigned char on_off)
{
    if (VIFLogGetEn() & 0x1)
    {
        CamOsPrintf("[%s] line:%d infinity5 TBD\n", __FUNCTION__, 2893);
        return;
    }
}

void HalVif_FrameStartIrqClr(short unsigned int ch_bitmask)
{
    if (VIFLogGetEn() & 0x1)
    {
        CamOsPrintf("[%s] line:%d infinity5 TBD\n", __FUNCTION__, 2907);
        return;
    }
}

int HalVif_SetIOPad(unsigned int nSNRPadID, unsigned int eBusType, unsigned int nPara)
{
    int ret = 0;

    if (nSNRPadID == 0)
    {
        switch (eBusType)
        {
            case 0:
                HalVifSetParallelPad(nSNRPadID, HalVifGetVifSnrPadMode(0));
                HalVifSetVifSnrPdnMode(HalVifGetVifSnrPadMode(2));
                HalVifSetVifSnrRstMode(nSNRPadID, HalVifGetVifSnrPadMode(1));
                HalVifSetVifSnrMclkMode(nSNRPadID, HalVifGetVifSnrPadMode(6));
                HalVifSetVifSnrHvsyncMode(HalVifGetVifSnrPadMode(7));
                HalVifSetVifSnrPckMode(HalVifGetVifSnrPadMode(8));
                break;
            case 1:
                HalVifSetMIPIPad(nSNRPadID, HalVifGetVifSnrPadMode(3));
                HalVifSetVifSnrPdnMode(HalVifGetVifSnrPadMode(5));
                HalVifSetVifSnrRstMode(nSNRPadID, HalVifGetVifSnrPadMode(4));
                HalVifSetVifSnrMclkMode(nSNRPadID, HalVifGetVifSnrPadMode(6));
                HalVifSetVifSnrHvsyncMode(HalVifGetVifSnrPadMode(7));
                HalVifSetVifSnrPckMode(HalVifGetVifSnrPadMode(8));
                HalVifDataIeConfig(nSNRPadID, 0);
                break;
            case 3:
                HalVifSetBT656Pad(nSNRPadID, HalVifGetVifSnrPadMode(9));
                break;
            case 4:
                break;
            default:
                VIFLOG(VIF_LOG_LV_INFO, "[%s] VIF bus type %d not support\n",__FUNCTION__,eBusType);
                ret = -2;
                break;
        }
    }

    return ret;
}

void HalVif_IspClkCtrl(VifClkgenIsp_e nFreq, unsigned char nEn)
{
    volatile infinity6b0_reg_clkgen *pClkgenHnd = (volatile infinity6b0_reg_clkgen *)HalVifGetHandle(VIF_HANDLE_CLKGEN);
    unsigned char clk_dis;
    unsigned char clk_inv;

    CamOsPrintf("%s ISP_CLK:%d\n",(char *)nFreq);
    clk_dis = nEn ? 0 : 1;
    clk_inv = 0;
    pClkgenHnd->reg_ckg_isp = (nFreq << 2) | (clk_inv << 1) | clk_dis;
}

int HalVif_ShowInfo(VIF_CHANNEL_e ch, char *sBuf, unsigned int nStrLen)
{
    char *str = sBuf;
    infinity6b0_reg_ispsc_vif *reg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 != 0)
        reg = (infinity6b0_reg_ispsc_vif *)((unsigned int *)reg + 0x40);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "CH_EN: %d\n",reg->reg_vif_ch0_en);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "SRC: %s\n",_StrVifSrc[reg->reg_vif_ch0_src_sel]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "INPUT_FMT: %s\n",_InputFmt[reg->reg_vif_ch0_sensor_rgb_in]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "PIX_FMT: %d bits\n",_PixFmt[reg->reg_vif_ch0_sensor_format]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "HDR_EN: %d \n HDR_CH: VC%d\n",reg->reg_vif_ch0_hdr_en,reg->reg_vif_ch0_hdr_sel);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "CROP_EN: %d\n",reg->reg_vif_ch0_crop_en);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "CROP_START_X: %d - %d\t\n",reg->reg_vif_ch0_pix_crop_st,reg->reg_vif_ch0_pix_crop_end);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "CROP_START_Y: %d - %d\t\n",reg->reg_vif_ch0_line_crop_st,reg->reg_vif_ch0_line_crop_end);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "PIXEL_CNT: %d\n",reg->reg_vif_ch0_crop_pix_cnt);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "LINE_CNT: %d\n",reg->reg_vif_ch0_crop_line_cnt);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "TOTAL_PIXEL_CNT: %d\n",reg->reg_vif_ch0_total_pix_cnt);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "TOTAL_LINE_CNT: %d\n",reg->reg_vif_ch0_total_line_cnt);

    return str - sBuf;
}

int HalVif_GetInfo(VIF_CHANNEL_e ch, HalVifInfo_t *pInfo)
{
    infinity6b0_reg_ispsc_vif *pReg = (infinity6b0_reg_ispsc_vif *)g_VIFReg[ch];

    if (ch % 2 != 0)
        pReg = (infinity6b0_reg_ispsc_vif *)((unsigned int *)pReg + 0x40);
    pInfo->bEn = pReg->reg_vif_ch0_en;
    pInfo->nSrc = pReg->reg_vif_ch0_src_sel;
    pInfo->nInputFmt = pReg->reg_vif_ch0_sensor_rgb_in;
    pInfo->nPixelFmt = pReg->reg_vif_ch0_sensor_format;
    pInfo->bHDR = pReg->reg_vif_ch0_hdr_en;
    pInfo->nVC = pReg->reg_vif_ch0_src_sel;
    pInfo->nCropW = pReg->reg_vif_ch0_pix_crop_end - pReg->reg_vif_ch0_pix_crop_st + 1;
    pInfo->nCropH = pReg->reg_vif_ch0_line_crop_end - pReg->reg_vif_ch0_line_crop_st + 1;
    pInfo->nRecvW = pReg->reg_vif_ch0_crop_pix_cnt;
    pInfo->nRecvH = pReg->reg_vif_ch0_crop_line_cnt;

    return 0;
}
