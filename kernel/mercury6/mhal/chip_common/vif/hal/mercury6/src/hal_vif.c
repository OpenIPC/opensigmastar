#include "cam_os_wrapper.h"
#include "../../../../isp/isrcb/drv/pub/drv_isrcb.h"
#include "../pub/vif_datatype.h"
#include "../../../../../include/common/mhal_common.h"
#include "../pub/hal_vif_reg.h"
#include "../inc/arch/Mercury6_reg_isp0.h"
#include "../inc/arch/Mercury6_reg_isp1.h"
#include "../inc/arch/Mercury6_reg_isp_vif.h"
#include "../inc/arch/Mercury6_reg_padgpio.h"
#include "../inc/arch/Mercury6_reg_padtop.h"
#include "../inc/arch/Mercury6_reg_chiptop.h"
#include "../inc/arch/Mercury6_reg_clkgen.h"
#include "../inc/arch/Mercury6_reg_block.h"
#include "../inc/arch/Mercury6_reg_isp_xvr.h"
#include "../../../drv/inc/vif_common.h"
#include "../../../drv/inc/vif_log.h"
#include "../../../common/isp_sys_api_vif.h"
#include "../../../drv/inc/drv_vif.h"

volatile u32 ulg_itu_tdm_vif_def_mask[16] = {0xf, 0xf, 0xf, 0xf, 0xf, 0xf, 0xf, 0xf, 0xf, 0xf, 0xf, 0xf, 0xf, 0xf, 0xf, 0xf};

#define VIF_MCLK_37P125M 37125

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

void HalVifSetHandle(VifHandleId_e nHandleId, u32 nHandle);
inline u32 HalVifGetHandle(VifHandleId_e nHandleId);
u32 HalVifGetHandleSize(VifHandleId_e nHandleId);
u32 HalVifGetHandleBasePA(VifHandleId_e nHandleId);
void HalVifSetVifSnrPadMode(u8 nModeId, u8 nMode);
inline u8 HalVifGetVifSnrPadMode(u8 nModeId);
inline void HalVifSetVifSnrMclkMode(u32 nSNRPadID, u8 nMode);
inline void HalVifSetVifSnrPdnMode(u32 nSNRPadID, u8 nMode);
inline void HalVifSetVifSnrRstMode(u32 nSNRPadID, u8 nMode);
void HalVifSetMCLKSupport(u32 nSNRPadID, u32 nMclk, u8 nSupport);
inline s32 HalVifGetMCLKSupport(u32 nSNRPadID, u32 nMclk);
s32 HalVif_ChnID2PhyChn(u32 nChnID, u32 *nPhyChn);
s32 HalVif_PhyChn2ChnID(u32 nPhyChn, u32 *nChnID);
s32 HalVif_ChnID2DevID(u32 nChnID, u32 *nDevID);
s32 HalVif_DevID2ChnID(u32 nVifDev, u32 *nVifChn);
s32 HalVif_DevID2GroupID(u32 nVifDev, u32 *nVifGroup);
s32 HalVif_GroupID2DevID(u32 nVifGroup, u32 *nVifDev);
s32 HalVif_GetChnBySNRPadID(u32 nSNRPadID, u32 *nPhyChn);
s32 HalVif_GetDevIDBySNRPadID(u32 nSNRPadID, u32 *DevID);
s32 HalVif_GetSNRPadIDByGroupID(u32 group, u32 *nSNRPadID);
s32 HalVif_GetDefaultCHIDByPIPEID(u32 nPipeID, u32 *nChnID);
s32 HalVif_GetPipePort2ISRCBID(u32 nPipeID, u32 nPortID, u32 *IsrcbID);
s32 HalVifSetChnBaseAddr(VIF_CHANNEL_e nPhyChn);
inline void HalVifSetParallelPad(u32 nSNRPadID, u32 nMode);
inline void HalVifSetMIPIPad(u32 nGroup, u32 nMode);
inline void HalVifSetBT656Pad(u32 nGroup, u32 nMode);
inline void HalVifSetBT1120Pad(u32 nGroup, u32 nMode);
void HalVifSetBT656_SPI_MCLK(u32 ePadNum, u32 nMode);
inline void HalVifSetVifSnrCtrlMode(u32 nGroup, u32 nMode);
void HalVifSetAllPadIn(u32 nGroup, u32 nMode);
void HalVif_SensorSWReset(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);
void HalVif_IFStatusReset(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);
void HalVif_SensorReset(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);
void HalVif_SensorPowerDown(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);
s32 HalVifDataIeConfig(u32 group, u32 nValue);
void HalVif_Ccir8BitDataPadConfig(VIF_CHANNEL_e nPhyChn, u32 nValue);
void HalVif_Ccir16BitDataPadConfig(VIF_CHANNEL_e nPhyChn, u32 nValue);
void HalVif_CcirCtrlPadConfig(VIF_CHANNEL_e nPhyChn, u32 nValue);
void HalVif_CcirPclkPadConfig(VIF_CHANNEL_e nPhyChn, u32 nValue);
void HalVif_ChannelAlignment(VIF_CHANNEL_e nPhyChn);
void HalVif_SensorChannelEnable(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);
void HalVif_HDRen(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);
void HalVif_HDRSelect(VIF_CHANNEL_e nPhyChn, VIF_HDR_SOURCE_e src);
void HalVif_ResetPipeCh(u16 nPipeChBits);
void HalVif_ResetAffCh(u16 nAffChBits);
u16 HalVif_FindVifChToAffCh(VIF_CHANNEL_e nPhyChn);
u16 HalVif_FindVifChToPipeCh(VIF_CHANNEL_e nPhyChn);
VIF_ONOFF_e HalVif_SensorMask(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);
u32 HalVif_GetSensorMask(VIF_CHANNEL_e nPhyChn);
void HalVif_IfDeMode(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);
void HalVif_EnSWStrobe(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);
void HalVif_SWStrobe(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);
void HalVif_StrobePolarity(VIF_CHANNEL_e nPhyChn, VIF_STROBE_POLARITY_e polarity);
void HalVif_StrobeStart(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);
void HalVif_StrobeRef(VIF_CHANNEL_e nPhyChn, VIF_STROBE_VERTICAL_START_e startType);
void HalVif_StrobeEnd(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);
void HalVif_EnHWStrobe(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);
void HalVif_HWStrobeCNT(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);
void HalVif_HWLongStrobeEndRef(VIF_CHANNEL_e nPhyChn, VIF_STROBE_VERTICAL_START_e startType);
void HalVif_HWStrobeMode(VIF_CHANNEL_e nPhyChn, VIF_STROBE_MODE_e strobMode);
void HalVif_SensorBitSwap(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);
void HalVif_SensorHsyncPolarity(VIF_CHANNEL_e nPhyChn, VIF_SENSOR_POLARITY_e polarity);
void HalVif_SensorVsyncPolarity(VIF_CHANNEL_e nPhyChn, VIF_SENSOR_POLARITY_e polarity);
void HalVif_SensorHsyncPolarityBt656(VIF_CHANNEL_e nPhyChn, VIF_SENSOR_POLARITY_e polarity);
void HalVif_SensorVsyncPolarityBt656(VIF_CHANNEL_e nPhyChn, VIF_SENSOR_POLARITY_e polarity);
void HalVif_SensorPclkPolarity(VIF_CHANNEL_e nPhyChn, VIF_SENSOR_POLARITY_e polarity);
void HalVif_SensorFormatGroup(VIF_CHANNEL_e nPhyChn, VIF_SENSOR_PIXEL_BIT_SHIFT_e ePixelBitShift, VIF_SENSOR_BIT_MODE_e mode, VIF_SENSOR_FORMAT_e format);
void HalVif_SelectSource(VIF_CHANNEL_e nPhyChn, VIF_CHANNEL_SOURCE_e src);
void HalVif_SensorRgbIn(VIF_CHANNEL_e nPhyChn, VIF_SENSOR_INPUT_FORMAT_e format);
void HalVif_SensorYc16Bit(VIF_CHANNEL_e nPhyChn, VIF_SENSOR_YC_INPUT_FORMAT_e format);
void HalVif_SensorVsDly(VIF_CHANNEL_e nPhyChn, VIF_SENSOR_VS_DELAY_e delay);
void HalVif_SensorHsDly(VIF_CHANNEL_e nPhyChn, VIF_SENSOR_HS_DELAY_e delay);
void HalVif_Bt656Yc16bitMode(VIF_CHANNEL_e nPhyChn, VIF_SENSOR_BT656_FORMAT_e format);
void HalVif_Bt1120Yc16bitMode(VIF_CHANNEL_e nPhyChn, VIF_SENSOR_BT656_FORMAT_e format);
void HalVif_Bt656Chanel(VIF_CHANNEL_e nPhyChn, u32 bt656_ch);
u8 HalVif_Bt656Field(VIF_CHANNEL_e nPhyChn);
void HalVIF_Crop_Cnt0DbgSelc(u32 sel);
void HalVIF_Crop_Cnt1DbgSelc(u32 sel);
void HalVIF_total_Cnt0DbgSelc(u32 sel);
void HalVIF_total_Cnt1DbgSelc(u32 sel);
void HalVIFLogDbgSel(u32 sel);
void HalVif_CaptureEn(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);
void HalVif_IrqMask(VIF_CHANNEL_e nPhyChn, u32 mask);
void HalVif_IrqUnMask(VIF_CHANNEL_e nPhyChn, u32 mask);
u16 HalVif_IrqMaskGet(VIF_CHANNEL_e nPhyChn);
void HalVif_IrqForce(VIF_CHANNEL_e nPhyChn, u32 mask);
void HalVif_IrqClr(VIF_CHANNEL_e nPhyChn, u32 mask);
void HalVif_IrqClr1(VIF_CHANNEL_e nPhyChn, u32 mask);
u32 HalVif_IrqFinalStatus(VIF_CHANNEL_e nPhyChn);
u32 HalVif_IrqRawStatus(VIF_CHANNEL_e nPhyChn);
void HalVif_ITU_TDM_IrqMask(VIF_CHANNEL_e nPhyChn, u32 mask);
void HalVif_ITU_TDM_IrqUnMask(VIF_CHANNEL_e nPhyChn, u32 mask);
u16 HalVif_ITU_TDM_IrqMaskGet(VIF_CHANNEL_e nPhyChn);
void HalVif_ITU_TDM_IrqForce(VIF_CHANNEL_e nPhyChn, u32 mask);
void HalVif_ITU_TDM_IrqClr(VIF_CHANNEL_e nPhyChn, u32 mask);
void HalVif_ITU_TDM_IrqClr1(VIF_CHANNEL_e nPhyChn, u32 mask);
u32 HalVif_ITU_TDM_IrqFinalStatus(VIF_CHANNEL_e nPhyChn);
u32 HalVif_ITU_TDM_IrqRawStatus(VIF_CHANNEL_e nPhyChn);
void HalVif_Crop(VIF_CHANNEL_e nPhyChn, u32 x, u32 y, u32 width, u32 height);
void HalVif_CropEnable(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);
void HalVif_Vif2IspLineCnt0(VIF_CHANNEL_e nPhyChn, u32 LineCnt);
void HalVif_Vif2IspLineCnt1(VIF_CHANNEL_e nPhyChn, u32 LineCnt);
void HalVif_Vif2IspPixCnt(VIF_CHANNEL_e nPhyChn, u64 PixCnt);
void HalVif_LiSt(VIF_CHANNEL_e nPhyChn, u32 line);
void HalVif_LiCh(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);
void HalVif_LiModeEn(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);
void HalVif_LiEnd(VIF_CHANNEL_e nPhyChn, u32 line);
u32 HalVif_TotalPixelCount(VIF_CHANNEL_e nPhyChn, u32 pixel_cnt);
u32 HalVif_TotalLineCount(VIF_CHANNEL_e nPhyChn, u32 line_cnt);
void HalVif_PatTgenEn(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);
void HalVif_PatDgenEn(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);
void HalVif_PatHsgenEn(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);
void HalVif_PatDgenRst(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff);
void HalVif_PatSensorArray(VIF_CHANNEL_e nPhyChn, VIF_BAYER_MODE_e bayer);
void HalVif_PatDeRate(VIF_CHANNEL_e nPhyChn, int rate);
void HalVif_PatImgWidthM1(VIF_CHANNEL_e nPhyChn, u32 width);
void HalVif_PatImgHeightM1(VIF_CHANNEL_e nPhyChn, u32 height);
void HalVif_PatVsLine(VIF_CHANNEL_e nPhyChn, u32 line);
void HalVif_PatHsPxl(VIF_CHANNEL_e nPhyChn, u32 pixel);
void HalVif_PatHblank(VIF_CHANNEL_e nPhyChn, u32 blankTime);
void HalVif_PatVblank(VIF_CHANNEL_e nPhyChn, u32 blankTime);
void HalVif_PatBlkWidthM1(VIF_CHANNEL_e nPhyChn, u32 width);
void HalVif_PatBlkHeightM1(VIF_CHANNEL_e nPhyChn, u32 height);
void HalVif_PatColorInitIdx(VIF_CHANNEL_e nPhyChn, u32 colorBarIndex);
void HalVif_PatColorPercent(VIF_CHANNEL_e nPhyChn, u32 colorPercent);
void HalVif_PatFrmChgRate(VIF_CHANNEL_e nPhyChn, u32 changeRate);
void HalVif_PatFrmChgX(VIF_CHANNEL_e nPhyChn, u32 shiftPixel);
void HalVif_PatFrmChgY(VIF_CHANNEL_e nPhyChn, u32 shiftPixel);
void HalVif_InputHsCnt(VIF_CHANNEL_e nPhyChn, u32 HSYNCCnt);
void HalVif_InputDeCnt(VIF_CHANNEL_e nPhyChn, u32 DECnt);
void HalVif_BT656InputSelect(VIF_CHANNEL_e nPhyChn, u32 bt656_input_sel);
void HalVif_BT656ChannelDetectEnable(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e bt656ch_det_en);
void HalVif_BT656ChannelDetectSelect(VIF_CHANNEL_e nPhyChn, VIF_BT656_CHANNEL_SELECT_e bt656ch_det_sel);
void HalVif_BT656BitSwap(VIF_CHANNEL_e nPhyChn, u32 bt656_bit_swap);
void HalVif_BT656VSDelay(VIF_CHANNEL_e nPhyChn, VIF_BT656_VSYNC_DELAY_e bt656_vs_delay);
void HalVif_BT656HsyncInvert(VIF_CHANNEL_e nPhyChn, u32 bt656_hsync_inv);
void HalVif_BT656VsyncInvert(VIF_CHANNEL_e nPhyChn, u32 bt656_vsync_inv);
void HalVif_BT656ClampEnable(VIF_CHANNEL_e nPhyChn, u32 bt656_clamp_en);
u32 HalVif_Bt656DetStatus0(VIF_CHANNEL_e nPhyChn);
u32 HalVif_Bt656DetStatus1(VIF_CHANNEL_e nPhyChn);
void HalVif_BT656VerticalCropSize(VIF_CHANNEL_e nPhyChn, u32 bt656_vertical_crop_size);
void HalVif_BT656HorizontalCropSize(VIF_CHANNEL_e nPhyChn, u32 bt656_horizontal_crop_size);
void HalVif_SetPclkSource(VIF_CHANNEL_e nPhyChn, VifPclk_e eClk, u8 inverse, u8 gating);
void HalVif_BT656SE1MX(u32 group);
void HalVif_BT656DE1MX(u32 group);
void HalVif_BT656DE2MX(u32 group);
void HalVif_BT656SE2MX(u32 group);
void HalVif_BT656DE4MX(u32 group);
void HalVif_BT656SE4MX(u32 group);
void HalVif_ParallelPclkSrc(u32 nGroup, u32 nChn);
s32 HalVif_ConvertMCLK(u32 nMclk, u32 *eMclk);
void HalVif_SetMCLK(u32 nSNRPadID, u8 nGating, u32 nMclk);
s32 HalVif_QueryMCLK(u32 nSNRPadID, u32 nMclk);
void HalVif_SetMCLK_Ext(u32 nDevID, VifMclkExt_e nMclk);
void HalVif_EnableParallelIF(VIF_CHANNEL_e nPhyChn, u8 en);
void HalVif_GetVifInfo(VIF_CHANNEL_e nPhyChn, VifInfo_t *info);
void HalVif_GlobalInit(void);
u16 HalVif_FrameStartIrqFinalStatus(void);
void HalVif_FrameStartIrqMask(u16 ch_bitmask, u8 on_off);
void HalVif_FrameStartIrqClr(u16 ch_bitmask);
s32 HalVif_SetIOPad(u32 nSNRPadID, u32 eBusType, u32 nPara);
void HalVif_IspClkCtrl(VifClkgenIsp_e nFreq, u8 nEn);
int HalVif_ShowInfo(VIF_CHANNEL_e nPhyChn, char *sBuf, unsigned int nStrLen);
int HalVif_GetInfo(VIF_CHANNEL_e nPhyChn, HalVifInfo_t *pInfo);
int HalVif_GetDataPrecInfo(VIF_CHANNEL_e nPhyChn, HalVifInfo_t *pInfo);
void HalVif_ITU_SetPadEnable(u32 group, VIF_ONOFF_e OnOff);
void HalVif_ITU_TDMEnable(u32 group, VIF_ONOFF_e OnOff);
void HalVif_ITU_TDMConfig(u32 group, Vif_BT656_CHANNELMode_e nVcMode, VIF_BT656_CLKEDGE_e edge_mode);
void HalVif_ITU_TDM_UVSwap(VIF_CHANNEL_e nPhyChn, u32 enable);
void HalVif_ITU_TDM_YCOutSwap(VIF_CHANNEL_e nPhyChn, u32 enable);
int HalVif_ITU_TDM_GetYCOutSwap(VIF_CHANNEL_e nPhyChn);
inline void HalVif_FIFOMerge(u32 u32DevGroup, u32 u32MergeEn);
void HalVif_FIFOMUXSelect(u32 nVifChn, u32 u32AFFO, u32 u32VCEn);
void HalVif_FIFOMUXDuplicate(u32 u32AFFO, VIF_CHANNEL_e nPhyChn, u32 u32VCOut);
void HalVif_FIFOVCEnable(u32 u32DevGroup, u32 u32VCEn);
void HalVif_VCMux2PipeSelectMask(VIF_CHANNEL_e nPhyChn, u32 u32Pipe, VIF_ONOFF_e OnOff);
void HalVif_FrameMask(VIF_CHANNEL_e nPhyChn, VIF_FrameRate_e u32Chnfps);
u16 HalVifReadRegWithBankAddr(u32 u32BankAddr);
int HalVif_CheckOTPPipeCapability(u32 nVifPipe);
int HalVif_CheckOTPPortCapability(u32 nVifPort);

u32 *g_VIFReg[VIF_CHANNEL_NUM];

VifHandle_t g_tVifHandle[VIF_HANDLE_ID_MAX] = {
    [VIF_HANDLE_VIF1]      = {0, 0x1F260800, 0x800},
    [VIF_HANDLE_VIF2]      = {0, 0, 0},
    [VIF_HANDLE_BDMA]      = {0, 0, 0},
    [VIF_HANDLE_MCU8051]   = {0, 0, 0},
    [VIF_HANDLE_PMSLEEP]   = {0, 0, 0},
    [VIF_HANDLE_PADGPIO]   = {0, 0x1F207C00, 0x200},
    [VIF_HANDLE_PADTOP]    = {0, 0x1F207800, 0x200},
    [VIF_HANDLE_ISPCLKGEN] = {0, 0x1F227400, 0x200},
    [VIF_HANDLE_CLKGEN]    = {0, 0x1F207000, 0x200},
    [VIF_HANDLE_RIUBASE]   = {0, 0x1F000000, 0x400000},
    [VIF_HANDLE_CHIPTOP]   = {0, 0x1F203C00, 0x200},
    [VIF_HANDLE_ISP1]      = {0, 0x1F260600, 0x200},
    [VIF_HANDLE_MSPI0]     = {0, 0x1F222000, 0x200},
    [VIF_HANDLE_ISP0]      = {0, 0x1F260400, 0x200},
    [VIF_HANDLE_ISP_XVR]   = {0, 0x1F268400, 0x200},
    [VIF_HANDLE_MAILBOX]   = {0, 0, 0},
};

VifPadConfig_t g_VifSnrPadMode[34] = {
    {0, "vif_sr0_par_mode"},
    {0, "vif_sr0_par_rst_mode"},
    {0, "vif_sr0_par_pdn_mode"},
    {0, "vif_sr0_par_mclk_mode"},
    {0, "vif_sr0_mipi_mode"},
    {0, "vif_sr0_mipi_ctrl_mode"},
    {0, "vif_sr0_mipi_rst_mode"},
    {0, "vif_sr0_mipi_pdn_mode"},
    {0, "vif_sr0_mipi_mclk_mode"},
    {0, "vif_sr0_bt656_mode"},
    {0, "vif_sr0_bt656_mclk_mode"},
    {0, "vif_sr0_bt1120_mode"},
    {0, "vif_sr1_par_mode"},
    {0, "vif_sr1_par_rst_mode"},
    {0, "vif_sr1_par_pdn_mode"},
    {0, "vif_sr1_par_mclk_mode"},
    {0, "vif_sr1_mipi_mode"},
    {0, "vif_sr1_mipi_ctrl_mode"},
    {0, "vif_sr1_mipi_rst_mode"},
    {0, "vif_sr1_mipi_pdn_mode"},
    {0, "vif_sr1_mipi_mclk_mode"},
    {0, "vif_sr1_bt656_mode"},
    {0, "vif_sr1_bt656_mclk_mode"},
    {0, "vif_sr1_bt1120_mode"},
    {0, "vif_sr2_mipi_mode"},
    {0, "vif_sr2_mipi_ctrl_mode"},
    {0, "vif_sr2_mipi_rst_mode"},
    {0, "vif_sr2_mipi_pdn_mode"},
    {0, "vif_sr2_mipi_mclk_mode"},
    {0, "vif_sr3_mipi_mode"},
    {0, "vif_sr3_mipi_ctrl_mode"},
    {0, "vif_sr3_mipi_rst_mode"},
    {0, "vif_sr3_mipi_pdn_mode"},
    {0, "vif_sr3_mipi_mclk_mode"},
};

u8 g_VifMclkSupport_37125[4];

u32 g_snr_gpio_puse[1];

void HalVifSetHandle(VifHandleId_e nHandleId, u32 nHandle)
{
    g_tVifHandle[nHandleId].nHandle = nHandle;
}

inline u32 HalVifGetHandle(VifHandleId_e nHandleId)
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

inline u8 HalVifGetVifSnrPadMode(u8 nModeId)
{
    return g_VifSnrPadMode[nModeId].nPadConfigMode;
}

inline void HalVifSetVifSnrMclkMode(u32 nSNRPadID, u8 nMode)
{
    volatile Mercury6_reg_padtop *pPadTopHnd = (volatile Mercury6_reg_padtop *)HalVifGetHandle(VIF_HANDLE_PADTOP);

    switch (nSNRPadID)
    {
        case 0:
            pPadTopHnd->reg_sr00_mclk_mode = nMode;
            break;
        case 1:
            pPadTopHnd->reg_sr10_mclk_mode = nMode;
            break;
        case 2:
            pPadTopHnd->reg_sr01_mclk_mode = nMode;
            break;
        case 3:
            pPadTopHnd->reg_sr11_mclk_mode = nMode;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF sensor number \n", __FUNCTION__);
            break;
    }
}

inline void HalVifSetVifSnrPdnMode(u32 nSNRPadID, u8 nMode)
{
    volatile Mercury6_reg_padtop *pPadTopHnd = (volatile Mercury6_reg_padtop *)HalVifGetHandle(VIF_HANDLE_PADTOP);

    switch (nSNRPadID)
    {
        case 0:
            pPadTopHnd->reg_sr00_pdn_mode = nMode;
            break;
        case 1:
            pPadTopHnd->reg_sr10_pdn_mode = nMode;
            break;
        case 2:
            pPadTopHnd->reg_sr01_pdn_mode = nMode;
            break;
        case 3:
            pPadTopHnd->reg_sr11_pdn_mode = nMode;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF sensor number \n", __FUNCTION__);
            break;
    }
}

inline void HalVifSetVifSnrRstMode(u32 nSNRPadID, u8 nMode)
{
    volatile Mercury6_reg_padtop *pPadTopHnd = (volatile Mercury6_reg_padtop *)HalVifGetHandle(VIF_HANDLE_PADTOP);

    switch (nSNRPadID)
    {
        case 0:
            pPadTopHnd->reg_sr00_rst_mode = nMode;
            break;
        case 1:
            pPadTopHnd->reg_sr10_rst_mode = nMode;
            break;
        case 2:
            pPadTopHnd->reg_sr01_rst_mode = nMode;
            break;
        case 3:
            pPadTopHnd->reg_sr11_rst_mode = nMode;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF sensor number \n", __FUNCTION__);
            break;
    }
}

void HalVifSetMCLKSupport(u32 nSNRPadID, u32 nMclk, u8 nSupport)
{
    if (nSNRPadID >= 4)
        return;

    switch (nMclk)
    {
        case VIF_MCLK_37P125M:
            g_VifMclkSupport_37125[nSNRPadID] = nSupport;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[VIF] Invalid VIF MCLK.");
            break;
    }
}

inline s32 HalVifGetMCLKSupport(u32 nSNRPadID, u32 nMclk)
{
    if (nSNRPadID >= 4)
        return -1;

    switch (nMclk)
    {
        case VIF_MCLK_37P125M:
            if (g_VifMclkSupport_37125[nSNRPadID])
                return 0;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[VIF] Invalid VIF MCLK.");
            break;
    }

    return -1;
}

s32 HalVif_ChnID2PhyChn(u32 nChnID, u32 *nPhyChn)
{
    if (nChnID >= VIF_CHANNEL_NUM)
    {
        VIFLOG(VIF_LOG_LV_INFO, "[%s] Error, No such chn %d\n", __FUNCTION__, nChnID);
        return -1;
    }
    *nPhyChn = nChnID;
    return 0;
}

s32 HalVif_PhyChn2ChnID(u32 nPhyChn, u32 *nChnID)
{
    if (nPhyChn >= VIF_CHANNEL_NUM)
    {
        VIFLOG(VIF_LOG_LV_INFO, "[%s] Error, No such chn %d\n", __FUNCTION__, nChnID);
        return -1;
    }
    *nChnID = nPhyChn;
    return 0;
}

s32 HalVif_ChnID2DevID(u32 nChnID, u32 *nDevID)
{
    if (nChnID >= VIF_CHANNEL_NUM)
    {
        VIFLOG(VIF_LOG_LV_INFO, "[%s] Error, No such dev %d\n", __FUNCTION__, nDevID);
        return -1;
    }
    *nDevID = nChnID;
    return 0;
}

s32 HalVif_DevID2ChnID(u32 nVifDev, u32 *nVifChn)
{
    if (nVifDev >= VIF_CHANNEL_NUM)
    {
        VIFLOG(VIF_LOG_LV_INFO, "[%s] Error, No such VifDev %d\n", __FUNCTION__, nVifDev);
        return -1;
    }
    *nVifChn = nVifDev;
    return 0;
}

s32 HalVif_DevID2GroupID(u32 nVifDev, u32 *nVifGroup)
{
    if (nVifDev >= VIF_CHANNEL_NUM)
    {
        VIFLOG(VIF_LOG_LV_INFO, "[%s] Error, No such VifDev %d\n", __FUNCTION__, nVifDev);
        return -1;
    }
    *nVifGroup = nVifDev / 4;
    return 0;
}

s32 HalVif_GroupID2DevID(u32 nVifGroup, u32 *nVifDev)
{
    if (nVifGroup >= VIF_CHANNEL_NUM / 4)
    {
        VIFLOG(VIF_LOG_LV_INFO, "[%s] Error, No such VifDev %d\n", __FUNCTION__, nVifGroup);
        return -1;
    }
    *nVifDev = nVifGroup * 4;
    return 0;
}

s32 HalVif_GetChnBySNRPadID(u32 nSNRPadID, u32 *nPhyChn)
{
    switch (nSNRPadID)
    {
        case 0:
            *nPhyChn = VIF_CHANNEL_0;
            break;
        case 1:
            *nPhyChn = VIF_CHANNEL_8;
            break;
        case 2:
            *nPhyChn = VIF_CHANNEL_4;
            break;
        case 3:
            *nPhyChn = VIF_CHANNEL_12;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] Error, No such sensor pad %d\n", __FUNCTION__, nSNRPadID);
            return -1;
    }
    return 0;
}

s32 HalVif_GetDevIDBySNRPadID(u32 nSNRPadID, u32 *DevID)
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
            VIFLOG(VIF_LOG_LV_INFO, "[%s] Error, No such sensor pad %d\n", __FUNCTION__, nSNRPadID);
            return -1;
    }
    return 0;
}

s32 HalVif_GetSNRPadIDByGroupID(u32 group, u32 *nSNRPadID)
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
            VIFLOG(VIF_LOG_LV_INFO, "[%s] Error, No such group %d\n", __FUNCTION__, group);
            return -1;
    }
    return 0;
}

s32 HalVif_GetDefaultCHIDByPIPEID(u32 nPipeID, u32 *nChnID)
{
    return 0;
}

s32 HalVif_GetPipePort2ISRCBID(u32 nPipeID, u32 nPortID, u32 *IsrcbID)
{
    switch (nPipeID)
    {
        case 0:
            if (nPortID == 0)
                *IsrcbID = eISRCB_ID_ISP_WDMA0_DONE;
            else if (nPortID == 1)
                *IsrcbID = eISRCB_ID_ISP_WDMA8_DONE;
            break;
        case 1:
            if (nPortID == 0)
                *IsrcbID = eISRCB_ID_ISP_WDMA1_DONE;
            else if (nPortID == 1)
                *IsrcbID = eISRCB_ID_ISP_WDMA9_DONE;
            break;
        case 2:
            if (nPortID == 0)
                *IsrcbID = eISRCB_ID_ISP_WDMA2_DONE;
            else if (nPortID == 1)
                *IsrcbID = eISRCB_ID_ISP_WDMA10_DONE;
            break;
        case 3:
            if (nPortID == 0)
                *IsrcbID = eISRCB_ID_ISP_WDMA3_DONE;
            else if (nPortID == 1)
                *IsrcbID = eISRCB_ID_ISP_WDMA11_DONE;
            break;
        case 4:
            if (nPortID == 0)
                *IsrcbID = eISRCB_ID_ISP_WDMA4_DONE;
            else if (nPortID == 1)
                *IsrcbID = eISRCB_ID_ISP_WDMA12_DONE;
            break;
        case 5:
            if (nPortID == 0)
                *IsrcbID = eISRCB_ID_ISP_WDMA5_DONE;
            else if (nPortID == 1)
                *IsrcbID = eISRCB_ID_ISP_WDMA13_DONE;
            break;
        case 6:
            if (nPortID == 0)
                *IsrcbID = eISRCB_ID_ISP_WDMA6_DONE;
            else if (nPortID == 1)
                *IsrcbID = eISRCB_ID_ISP_WDMA14_DONE;
            break;
        case 7:
            if (nPortID == 0)
                *IsrcbID = eISRCB_ID_ISP_WDMA7_DONE;
            else if (nPortID == 1)
                *IsrcbID = eISRCB_ID_ISP_WDMA15_DONE;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] Error, No such vif pipe %d\n", __FUNCTION__, nPipeID);
            return -1;
    }
    return 0;
}

s32 HalVifSetChnBaseAddr(VIF_CHANNEL_e nPhyChn)
{
    s32 ret = 0;

    switch (nPhyChn)
    {
        case VIF_CHANNEL_0:
        case VIF_CHANNEL_1:
        case VIF_CHANNEL_2:
        case VIF_CHANNEL_3:
            g_VIFReg[nPhyChn] = (u32 *)(HalVifGetHandle(VIF_HANDLE_VIF1));
            break;
        case VIF_CHANNEL_4:
        case VIF_CHANNEL_5:
        case VIF_CHANNEL_6:
        case VIF_CHANNEL_7:
            g_VIFReg[nPhyChn] = (u32 *)(HalVifGetHandle(VIF_HANDLE_VIF1) + 0x200);
            break;
        case VIF_CHANNEL_8:
        case VIF_CHANNEL_9:
        case VIF_CHANNEL_10:
        case VIF_CHANNEL_11:
            g_VIFReg[nPhyChn] = (u32 *)(HalVifGetHandle(VIF_HANDLE_VIF1) + 0x400);
            break;
        case VIF_CHANNEL_12:
        case VIF_CHANNEL_13:
        case VIF_CHANNEL_14:
        case VIF_CHANNEL_15:
            g_VIFReg[nPhyChn] = (u32 *)(HalVifGetHandle(VIF_HANDLE_VIF1) + 0x600);
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] VIF chanel number %d not support\n", __FUNCTION__, nPhyChn);
            return -2;
    }

    VIFLOG(VIF_LOG_LV_INFO, "[%s] g_VIFReg[%d]: %p\n", __FUNCTION__, nPhyChn, g_VIFReg[nPhyChn]);

    return ret;
}

inline void HalVifSetParallelPad(u32 nSNRPadID, u32 nMode)
{
    volatile Mercury6_reg_padtop *pPadTopHnd = (volatile Mercury6_reg_padtop *)HalVifGetHandle(VIF_HANDLE_PADTOP);

    switch (nSNRPadID)
    {
        case 0:
            pPadTopHnd->reg_sr0_bt601_mode = nMode;
            break;
        case 1:
            pPadTopHnd->reg_sr1_bt601_mode = nMode;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF sensor number \n", __FUNCTION__);
            break;
    }
}

inline void HalVifSetMIPIPad(u32 nGroup, u32 nMode)
{
    volatile Mercury6_reg_padtop *pPadTopHnd = (volatile Mercury6_reg_padtop *)HalVifGetHandle(VIF_HANDLE_PADTOP);

    switch (nGroup)
    {
        case 0:
            pPadTopHnd->reg_sr00_mipi_mode = nMode;
            break;
        case 1:
            pPadTopHnd->reg_sr10_mipi_mode = nMode;
            break;
        case 2:
            pPadTopHnd->reg_sr01_mipi_mode = nMode;
            break;
        case 3:
            pPadTopHnd->reg_sr11_mipi_mode = nMode;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF group number \n", __FUNCTION__);
            break;
    }
}

inline void HalVifSetBT656Pad(u32 nGroup, u32 nMode)
{
    volatile Mercury6_reg_padtop *pPadTopHnd = (volatile Mercury6_reg_padtop *)HalVifGetHandle(VIF_HANDLE_PADTOP);

    switch (nGroup)
    {
        case 0:
        case 2:
            pPadTopHnd->reg_sr00_ctrl_mode = 0;
            pPadTopHnd->reg_sr0_bt1120_mode = 0;
            pPadTopHnd->reg_sr00_bt656_mode = nMode;
            break;
        case 1:
        case 3:
            pPadTopHnd->reg_sr10_ctrl_mode = 0;
            pPadTopHnd->reg_sr1_bt1120_mode = 0;
            pPadTopHnd->reg_sr10_bt656_mode = nMode;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF group number \n", __FUNCTION__);
            break;
    }
}

inline void HalVifSetBT1120Pad(u32 nGroup, u32 nMode)
{
    volatile Mercury6_reg_padtop *pPadTopHnd = (volatile Mercury6_reg_padtop *)HalVifGetHandle(VIF_HANDLE_PADTOP);

    switch (nGroup)
    {
        case 0:
        case 2:
            pPadTopHnd->reg_sr00_ctrl_mode = 0;
            pPadTopHnd->reg_sr0_bt1120_mode = nMode;
            pPadTopHnd->reg_sr00_bt656_mode = 0;
            break;
        case 1:
        case 3:
            pPadTopHnd->reg_sr10_ctrl_mode = 0;
            pPadTopHnd->reg_sr1_bt1120_mode = nMode;
            pPadTopHnd->reg_sr10_bt656_mode = 0;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF group number \n", __FUNCTION__);
            break;
    }
}

void HalVifSetBT656_SPI_MCLK(u32 ePadNum, u32 nMode)
{
    switch (ePadNum)
    {
        case 0:
        case 1:
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF group number \n", __FUNCTION__);
            break;
    }
}

inline void HalVifSetVifSnrCtrlMode(u32 nGroup, u32 nMode)
{
    volatile Mercury6_reg_padtop *pPadTopHnd = (volatile Mercury6_reg_padtop *)HalVifGetHandle(VIF_HANDLE_PADTOP);

    switch (nGroup)
    {
        case 0:
            pPadTopHnd->reg_sr00_ctrl_mode = nMode;
            break;
        case 1:
            pPadTopHnd->reg_sr10_ctrl_mode = nMode;
            break;
        case 2:
            pPadTopHnd->reg_sr01_ctrl_mode = nMode;
            break;
        case 3:
            pPadTopHnd->reg_sr11_ctrl_mode = nMode;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF group number \n", __FUNCTION__);
            break;
    }
}

void HalVifSetAllPadIn(u32 nGroup, u32 nMode)
{
    volatile Mercury6_reg_chiptop *pChipTopHnd = (volatile Mercury6_reg_chiptop *)HalVifGetHandle(VIF_HANDLE_CHIPTOP);

    switch (nGroup)
    {
        case 0:
        case 1:
        case 2:
        case 3:
            pChipTopHnd->reg_allpad_in = nMode;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF group number \n", __FUNCTION__);
            break;
    }
}

void HalVif_SensorSWReset(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_sensor_sw_rstz = OnOff;
}

void HalVif_IFStatusReset(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_if_state_rst = OnOff;
}

void HalVif_SensorReset(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_sensor_rst = OnOff;
}

void HalVif_SensorPowerDown(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_sensor_pwrdn = OnOff;
}

s32 HalVifDataIeConfig(u32 group, u32 nValue)
{
    volatile Mercury6_reg_padtop *pPadTopHnd = (volatile Mercury6_reg_padtop *)HalVifGetHandle(VIF_HANDLE_PADTOP);
    volatile Mercury6_reg_padgpio *pPadGpioHnd = (volatile Mercury6_reg_padgpio *)HalVifGetHandle(VIF_HANDLE_PADGPIO);

    switch (group)
    {
        case 0:
            if (pPadTopHnd->reg_sr00_mipi_mode == 1)
            {
                pPadGpioHnd->reg_gpio_pe_29 = nValue;
                pPadGpioHnd->reg_gpio_ie_29 = nValue;
                pPadGpioHnd->reg_gpio_pe_30 = nValue;
                pPadGpioHnd->reg_gpio_ie_30 = nValue;
                pPadGpioHnd->reg_gpio_pe_31 = nValue;
                pPadGpioHnd->reg_gpio_ie_31 = nValue;
                pPadGpioHnd->reg_gpio_pe_32 = nValue;
                pPadGpioHnd->reg_gpio_ie_32 = nValue;
                pPadGpioHnd->reg_gpio_pe_33 = nValue;
                pPadGpioHnd->reg_gpio_ie_33 = nValue;
                pPadGpioHnd->reg_gpio_pe_34 = nValue;
                pPadGpioHnd->reg_gpio_ie_34 = nValue;
                pPadGpioHnd->reg_gpio_pe_35 = nValue;
                pPadGpioHnd->reg_gpio_ie_35 = nValue;
                pPadGpioHnd->reg_gpio_pe_36 = nValue;
                pPadGpioHnd->reg_gpio_ie_36 = nValue;
                pPadGpioHnd->reg_gpio_pe_37 = nValue;
                pPadGpioHnd->reg_gpio_ie_37 = nValue;
                pPadGpioHnd->reg_gpio_pe_38 = nValue;
                pPadGpioHnd->reg_gpio_ie_38 = nValue;
            }
            if (pPadTopHnd->reg_sr00_mipi_mode == 2)
            {
                pPadGpioHnd->reg_gpio_pe_33 = nValue;
                pPadGpioHnd->reg_gpio_ie_33 = nValue;
                pPadGpioHnd->reg_gpio_pe_34 = nValue;
                pPadGpioHnd->reg_gpio_ie_34 = nValue;
                pPadGpioHnd->reg_gpio_pe_35 = nValue;
                pPadGpioHnd->reg_gpio_ie_35 = nValue;
                pPadGpioHnd->reg_gpio_pe_36 = nValue;
                pPadGpioHnd->reg_gpio_ie_36 = nValue;
                pPadGpioHnd->reg_gpio_pe_37 = nValue;
                pPadGpioHnd->reg_gpio_ie_37 = nValue;
                pPadGpioHnd->reg_gpio_pe_38 = nValue;
                pPadGpioHnd->reg_gpio_ie_38 = nValue;
            }
            if (pPadTopHnd->reg_sr00_mipi_mode == 3)
            {
                pPadGpioHnd->reg_gpio_pe_27 = nValue;
                pPadGpioHnd->reg_gpio_ie_27 = nValue;
                pPadGpioHnd->reg_gpio_pe_28 = nValue;
                pPadGpioHnd->reg_gpio_ie_28 = nValue;
                pPadGpioHnd->reg_gpio_pe_29 = nValue;
                pPadGpioHnd->reg_gpio_ie_29 = nValue;
                pPadGpioHnd->reg_gpio_pe_30 = nValue;
                pPadGpioHnd->reg_gpio_ie_30 = nValue;
                pPadGpioHnd->reg_gpio_pe_31 = nValue;
                pPadGpioHnd->reg_gpio_ie_31 = nValue;
                pPadGpioHnd->reg_gpio_pe_32 = nValue;
                pPadGpioHnd->reg_gpio_ie_32 = nValue;
            }
            if (pPadTopHnd->reg_sr00_mipi_mode == 4)
            {
                pPadGpioHnd->reg_gpio_pe_29 = nValue;
                pPadGpioHnd->reg_gpio_ie_29 = nValue;
                pPadGpioHnd->reg_gpio_pe_30 = nValue;
                pPadGpioHnd->reg_gpio_ie_30 = nValue;
                pPadGpioHnd->reg_gpio_pe_31 = nValue;
                pPadGpioHnd->reg_gpio_ie_31 = nValue;
                pPadGpioHnd->reg_gpio_pe_32 = nValue;
                pPadGpioHnd->reg_gpio_ie_32 = nValue;
                pPadGpioHnd->reg_gpio_pe_33 = nValue;
                pPadGpioHnd->reg_gpio_ie_33 = nValue;
                pPadGpioHnd->reg_gpio_pe_34 = nValue;
                pPadGpioHnd->reg_gpio_ie_34 = nValue;
            }
            break;
        case 1:
            if (pPadTopHnd->reg_sr10_mipi_mode == 1)
            {
                pPadGpioHnd->reg_gpio_pe_49 = nValue;
                pPadGpioHnd->reg_gpio_ie_49 = nValue;
                pPadGpioHnd->reg_gpio_pe_50 = nValue;
                pPadGpioHnd->reg_gpio_ie_50 = nValue;
                pPadGpioHnd->reg_gpio_pe_51 = nValue;
                pPadGpioHnd->reg_gpio_ie_51 = nValue;
                pPadGpioHnd->reg_gpio_pe_52 = nValue;
                pPadGpioHnd->reg_gpio_ie_52 = nValue;
                pPadGpioHnd->reg_gpio_pe_53 = nValue;
                pPadGpioHnd->reg_gpio_ie_53 = nValue;
                pPadGpioHnd->reg_gpio_pe_54 = nValue;
                pPadGpioHnd->reg_gpio_ie_54 = nValue;
                pPadGpioHnd->reg_gpio_pe_55 = nValue;
                pPadGpioHnd->reg_gpio_ie_55 = nValue;
                pPadGpioHnd->reg_gpio_pe_56 = nValue;
                pPadGpioHnd->reg_gpio_ie_56 = nValue;
                pPadGpioHnd->reg_gpio_pe_57 = nValue;
                pPadGpioHnd->reg_gpio_ie_57 = nValue;
                pPadGpioHnd->reg_gpio_pe_58 = nValue;
                pPadGpioHnd->reg_gpio_ie_58 = nValue;
            }
            if (pPadTopHnd->reg_sr10_mipi_mode == 2)
            {
                pPadGpioHnd->reg_gpio_pe_53 = nValue;
                pPadGpioHnd->reg_gpio_ie_53 = nValue;
                pPadGpioHnd->reg_gpio_pe_54 = nValue;
                pPadGpioHnd->reg_gpio_ie_54 = nValue;
                pPadGpioHnd->reg_gpio_pe_55 = nValue;
                pPadGpioHnd->reg_gpio_ie_55 = nValue;
                pPadGpioHnd->reg_gpio_pe_56 = nValue;
                pPadGpioHnd->reg_gpio_ie_56 = nValue;
                pPadGpioHnd->reg_gpio_pe_57 = nValue;
                pPadGpioHnd->reg_gpio_ie_57 = nValue;
                pPadGpioHnd->reg_gpio_pe_58 = nValue;
                pPadGpioHnd->reg_gpio_ie_58 = nValue;
            }
            if (pPadTopHnd->reg_sr10_mipi_mode == 3)
            {
                pPadGpioHnd->reg_gpio_pe_47 = nValue;
                pPadGpioHnd->reg_gpio_ie_47 = nValue;
                pPadGpioHnd->reg_gpio_pe_48 = nValue;
                pPadGpioHnd->reg_gpio_ie_48 = nValue;
                pPadGpioHnd->reg_gpio_pe_49 = nValue;
                pPadGpioHnd->reg_gpio_ie_49 = nValue;
                pPadGpioHnd->reg_gpio_pe_50 = nValue;
                pPadGpioHnd->reg_gpio_ie_50 = nValue;
                pPadGpioHnd->reg_gpio_pe_51 = nValue;
                pPadGpioHnd->reg_gpio_ie_51 = nValue;
                pPadGpioHnd->reg_gpio_pe_52 = nValue;
                pPadGpioHnd->reg_gpio_ie_52 = nValue;
            }
            if (pPadTopHnd->reg_sr10_mipi_mode == 4)
            {
                pPadGpioHnd->reg_gpio_pe_49 = nValue;
                pPadGpioHnd->reg_gpio_ie_49 = nValue;
                pPadGpioHnd->reg_gpio_pe_50 = nValue;
                pPadGpioHnd->reg_gpio_ie_50 = nValue;
                pPadGpioHnd->reg_gpio_pe_51 = nValue;
                pPadGpioHnd->reg_gpio_ie_51 = nValue;
                pPadGpioHnd->reg_gpio_pe_52 = nValue;
                pPadGpioHnd->reg_gpio_ie_52 = nValue;
                pPadGpioHnd->reg_gpio_pe_53 = nValue;
                pPadGpioHnd->reg_gpio_ie_53 = nValue;
                pPadGpioHnd->reg_gpio_pe_54 = nValue;
                pPadGpioHnd->reg_gpio_ie_54 = nValue;
            }
            break;
        case 2:
            if (pPadTopHnd->reg_sr01_mipi_mode == 1)
            {
                pPadGpioHnd->reg_gpio_pe_27 = nValue;
                pPadGpioHnd->reg_gpio_ie_27 = nValue;
                pPadGpioHnd->reg_gpio_pe_28 = nValue;
                pPadGpioHnd->reg_gpio_ie_28 = nValue;
                pPadGpioHnd->reg_gpio_pe_29 = nValue;
                pPadGpioHnd->reg_gpio_ie_29 = nValue;
                pPadGpioHnd->reg_gpio_pe_30 = nValue;
                pPadGpioHnd->reg_gpio_ie_30 = nValue;
                pPadGpioHnd->reg_gpio_pe_31 = nValue;
                pPadGpioHnd->reg_gpio_ie_31 = nValue;
                pPadGpioHnd->reg_gpio_pe_32 = nValue;
                pPadGpioHnd->reg_gpio_ie_32 = nValue;
            }
            break;
        case 3:
            if (pPadTopHnd->reg_sr11_mipi_mode == 1)
            {
                pPadGpioHnd->reg_gpio_pe_47 = nValue;
                pPadGpioHnd->reg_gpio_ie_47 = nValue;
                pPadGpioHnd->reg_gpio_pe_48 = nValue;
                pPadGpioHnd->reg_gpio_ie_48 = nValue;
                pPadGpioHnd->reg_gpio_pe_49 = nValue;
                pPadGpioHnd->reg_gpio_ie_49 = nValue;
                pPadGpioHnd->reg_gpio_pe_50 = nValue;
                pPadGpioHnd->reg_gpio_ie_50 = nValue;
                pPadGpioHnd->reg_gpio_pe_51 = nValue;
                pPadGpioHnd->reg_gpio_ie_51 = nValue;
                pPadGpioHnd->reg_gpio_pe_52 = nValue;
                pPadGpioHnd->reg_gpio_ie_52 = nValue;
            }
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] Warning, No such group %d\n", __FUNCTION__, group);
            break;
    }

    return 0;
}

void HalVif_Ccir8BitDataPadConfig(VIF_CHANNEL_e nPhyChn, u32 nValue)
{
    VIFLOG(VIF_LOG_LV_INFO, "[%s] line:%d mercury6 TBD\n", __FUNCTION__, 1073);
}

void HalVif_Ccir16BitDataPadConfig(VIF_CHANNEL_e nPhyChn, u32 nValue)
{
    VIFLOG(VIF_LOG_LV_INFO, "[%s] line:%d mercury6 TBD\n", __FUNCTION__, 1077);
}

void HalVif_CcirCtrlPadConfig(VIF_CHANNEL_e nPhyChn, u32 nValue)
{
    VIFLOG(VIF_LOG_LV_INFO, "[%s] line:%d mercury6 TBD\n", __FUNCTION__, 1081);
}

void HalVif_CcirPclkPadConfig(VIF_CHANNEL_e nPhyChn, u32 nValue)
{
    VIFLOG(VIF_LOG_LV_INFO, "[%s] line:%d mercury6 TBD\n", __FUNCTION__, 1085);
}

void HalVif_ChannelAlignment(VIF_CHANNEL_e nPhyChn)
{
    VIFLOG(VIF_LOG_LV_INFO, "[%s] line:%d mercury6 TBD\n", __FUNCTION__, 1089);
}

void HalVif_SensorChannelEnable(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff)
{
    Mercury6_reg_isp_vif *pvif_handle = (Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_en = OnOff;
}

void HalVif_HDRen(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff)
{
    VIFLOG(VIF_LOG_LV_INFO, "[%s] line:%d mercury6 TBD\n", __FUNCTION__, 1104);
}

void HalVif_HDRSelect(VIF_CHANNEL_e nPhyChn, VIF_HDR_SOURCE_e src)
{
    VIFLOG(VIF_LOG_LV_INFO, "[%s] line:%d mercury6 TBD\n", __FUNCTION__, 1111);
}

void HalVif_ResetPipeCh(u16 nPipeChBits)
{
    Mercury6_reg_isp_xvr *pIsp_xvr_hand = (Mercury6_reg_isp_xvr *)HalVifGetHandle(VIF_HANDLE_ISP_XVR);
    unsigned int a;

    if ((nPipeChBits & 0x01) && pIsp_xvr_hand->reg_isp_xvr_p0_disp_clk_en)
    {
        a = pIsp_xvr_hand->reg_isp_xvr_disp_p0_rstz;
        pIsp_xvr_hand->reg_isp_xvr_disp_p0_rstz = 0;
        VIFLOG(VIF_LOG_LV_ERR, "\0017^rs8^\n");
        pIsp_xvr_hand->reg_isp_xvr_disp_p0_rstz = a;
    }

    if ((nPipeChBits & 0x02) && pIsp_xvr_hand->reg_isp_xvr_p1_disp_clk_en)
    {
        a = pIsp_xvr_hand->reg_isp_xvr_disp_p1_rstz;
        pIsp_xvr_hand->reg_isp_xvr_disp_p1_rstz = 0;
        VIFLOG(VIF_LOG_LV_ERR, "\0017^rs9^\n");
        pIsp_xvr_hand->reg_isp_xvr_disp_p1_rstz = a;
    }

    if ((nPipeChBits & 0x04) && pIsp_xvr_hand->reg_isp_xvr_p2_disp_clk_en)
    {
        a = pIsp_xvr_hand->reg_isp_xvr_disp_p2_rstz;
        pIsp_xvr_hand->reg_isp_xvr_disp_p2_rstz = 0;
        VIFLOG(VIF_LOG_LV_ERR, "\0017^rs10^\n");
        pIsp_xvr_hand->reg_isp_xvr_disp_p2_rstz = a;
    }

    if ((nPipeChBits & 0x08) && pIsp_xvr_hand->reg_isp_xvr_p3_disp_clk_en)
    {
        a = pIsp_xvr_hand->reg_isp_xvr_disp_p3_rstz;
        pIsp_xvr_hand->reg_isp_xvr_disp_p3_rstz = 0;
        VIFLOG(VIF_LOG_LV_ERR, "\0017^rs11^\n");
        pIsp_xvr_hand->reg_isp_xvr_disp_p3_rstz = a;
    }

    if ((nPipeChBits & 0x10) && pIsp_xvr_hand->reg_isp_xvr_p4_disp_clk_en)
    {
        a = pIsp_xvr_hand->reg_isp_xvr_disp_p4_rstz;
        pIsp_xvr_hand->reg_isp_xvr_disp_p4_rstz = 0;
        VIFLOG(VIF_LOG_LV_ERR, "\0017^rs12^\n");
        pIsp_xvr_hand->reg_isp_xvr_disp_p4_rstz = a;
    }

    if ((nPipeChBits & 0x20) && pIsp_xvr_hand->reg_isp_xvr_p5_disp_clk_en)
    {
        a = pIsp_xvr_hand->reg_isp_xvr_disp_p5_rstz;
        pIsp_xvr_hand->reg_isp_xvr_disp_p5_rstz = 0;
        VIFLOG(VIF_LOG_LV_ERR, "\0017^rs13^\n");
        pIsp_xvr_hand->reg_isp_xvr_disp_p5_rstz = a;
    }

    if ((nPipeChBits & 0x40) && pIsp_xvr_hand->reg_isp_xvr_p6_disp_clk_en)
    {
        a = pIsp_xvr_hand->reg_isp_xvr_disp_p6_rstz;
        pIsp_xvr_hand->reg_isp_xvr_disp_p6_rstz = 0;
        VIFLOG(VIF_LOG_LV_ERR, "\0017^rs14^\n");
        pIsp_xvr_hand->reg_isp_xvr_disp_p6_rstz = a;
    }

    if ((nPipeChBits & 0x80) && pIsp_xvr_hand->reg_isp_xvr_p7_disp_clk_en)
    {
        a = pIsp_xvr_hand->reg_isp_xvr_disp_p7_rstz;
        pIsp_xvr_hand->reg_isp_xvr_disp_p7_rstz = 0;
        VIFLOG(VIF_LOG_LV_ERR, "\0017^rs15^\n");
        pIsp_xvr_hand->reg_isp_xvr_disp_p7_rstz = a;
    }
}

void HalVif_ResetAffCh(u16 nAffChBits)
{
    Mercury6_reg_isp0 *pIsp0_hand = (Mercury6_reg_isp0 *)HalVifGetHandle(VIF_HANDLE_ISP0);

    if (nAffChBits & 0x01)
    {
        pIsp0_hand->reg_isp_sw_aff0_rstz = 0;
        VIFLOG(VIF_LOG_LV_ERR, "\0017\n-cf0-");
        pIsp0_hand->reg_isp_sw_aff0_rstz = 1;
    }

    if (nAffChBits & 0x02)
    {
        pIsp0_hand->reg_isp_sw_aff1_rstz = 0;
        VIFLOG(VIF_LOG_LV_ERR, "\0017\n-cf1-");
        pIsp0_hand->reg_isp_sw_aff1_rstz = 1;
    }

    if (nAffChBits & 0x04)
    {
        pIsp0_hand->reg_isp_sw_aff2_rstz = 0;
        VIFLOG(VIF_LOG_LV_ERR, "\0017\n-cf2-");
        pIsp0_hand->reg_isp_sw_aff2_rstz = 1;
    }

    if (nAffChBits & 0x08)
    {
        pIsp0_hand->reg_isp_sw_aff3_rstz = 0;
        VIFLOG(VIF_LOG_LV_ERR, "\0017\n-cf3-");
        pIsp0_hand->reg_isp_sw_aff3_rstz = 1;
    }
}

u16 HalVif_FindVifChToAffCh(VIF_CHANNEL_e nPhyChn)
{
    Mercury6_reg_isp1 *pIsp1_hand = (Mercury6_reg_isp1 *)HalVifGetHandle(VIF_HANDLE_ISP1);
    u16 nResultAffChBits = 0;
    u16 nTempVifNum = nPhyChn / 4;

    if (pIsp1_hand->reg_aff0_vif_sel == nTempVifNum)
        nResultAffChBits |= 0x01;
    if (pIsp1_hand->reg_aff1_vif_sel == nTempVifNum)
        nResultAffChBits |= 0x02;
    if (pIsp1_hand->reg_aff2_vif_sel == nTempVifNum)
        nResultAffChBits |= 0x04;
    if (pIsp1_hand->reg_aff3_vif_sel == nTempVifNum)
        nResultAffChBits |= 0x08;

    return nResultAffChBits;
}

u16 HalVif_FindVifChToPipeCh(VIF_CHANNEL_e nPhyChn)
{
    Mercury6_reg_isp1 *pIsp1_hand = (Mercury6_reg_isp1 *)HalVifGetHandle(VIF_HANDLE_ISP1);
    u16 nResultPipeChBits = 0;
    u16 nMappingAffChBits = HalVif_FindVifChToAffCh(nPhyChn);

    if (!(pIsp1_hand->reg_srcp0_aff_sel & 0x4))
    {
        u16 nTempAffChBit = 1 << pIsp1_hand->reg_srcp0_aff_sel;

        if ((nTempAffChBit & nMappingAffChBits) && (pIsp1_hand->reg_srcp0_vc_sel == (nPhyChn % 4)))
            nResultPipeChBits |= 0x01;
    }

    if (!(pIsp1_hand->reg_srcp1_aff_sel & 0x4))
    {
        u16 nTempAffChBit = 1 << pIsp1_hand->reg_srcp1_aff_sel;

        if ((nTempAffChBit & nMappingAffChBits) && (pIsp1_hand->reg_srcp1_vc_sel == (nPhyChn % 4)))
            nResultPipeChBits |= 0x02;
    }

    if (!(pIsp1_hand->reg_srcp2_aff_sel & 0x4))
    {
        u16 nTempAffChBit = 1 << pIsp1_hand->reg_srcp2_aff_sel;

        if ((nTempAffChBit & nMappingAffChBits) && (pIsp1_hand->reg_srcp2_vc_sel == (nPhyChn % 4)))
            nResultPipeChBits |= 0x04;
    }

    if (!(pIsp1_hand->reg_srcp3_aff_sel & 0x4))
    {
        u16 nTempAffChBit = 1 << pIsp1_hand->reg_srcp3_aff_sel;

        if ((nTempAffChBit & nMappingAffChBits) && (pIsp1_hand->reg_srcp3_vc_sel == (nPhyChn % 4)))
            nResultPipeChBits |= 0x08;
    }

    if (!(pIsp1_hand->reg_srcp4_aff_sel & 0x4))
    {
        u16 nTempAffChBit = 1 << pIsp1_hand->reg_srcp4_aff_sel;

        if ((nTempAffChBit & nMappingAffChBits) && (pIsp1_hand->reg_srcp4_vc_sel == (nPhyChn % 4)))
            nResultPipeChBits |= 0x10;
    }

    if (!(pIsp1_hand->reg_srcp5_aff_sel & 0x4))
    {
        u16 nTempAffChBit = 1 << pIsp1_hand->reg_srcp5_aff_sel;

        if ((nTempAffChBit & nMappingAffChBits) && (pIsp1_hand->reg_srcp5_vc_sel == (nPhyChn % 4)))
            nResultPipeChBits |= 0x20;
    }

    if (!(pIsp1_hand->reg_srcp6_aff_sel & 0x4))
    {
        u16 nTempAffChBit = 1 << pIsp1_hand->reg_srcp6_aff_sel;

        if ((nTempAffChBit & nMappingAffChBits) && (pIsp1_hand->reg_srcp6_vc_sel == (nPhyChn % 4)))
            nResultPipeChBits |= 0x40;
    }

    if (!(pIsp1_hand->reg_srcp7_aff_sel & 0x4))
    {
        u16 nTempAffChBit = 1 << pIsp1_hand->reg_srcp7_aff_sel;

        if ((nTempAffChBit & nMappingAffChBits) && (pIsp1_hand->reg_srcp7_vc_sel == (nPhyChn % 4)))
            nResultPipeChBits |= 0x80;
    }

    return nResultPipeChBits;
}

VIF_ONOFF_e HalVif_SensorMask(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff)
{
    VIF_ONOFF_e eCurVal = VIF_DISABLE;
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];
    u32 nPipe;

    {
        static u32 s_nVifChMaskStatus = 0xFFFF;

        if (OnOff == VIF_DISABLE)
        {
            if (s_nVifChMaskStatus & (1 << nPhyChn))
            {
                if (pvif_handle->reg_vif_ch0_sensor_mask_vc0 && pvif_handle->reg_vif_ch0_sensor_mask_vc1
                    && pvif_handle->reg_vif_ch0_sensor_mask_vc2 && pvif_handle->reg_vif_ch0_sensor_mask_vc3)
                {
                    u16 nMappingAffChBits = HalVif_FindVifChToAffCh(nPhyChn);
                    HalVif_ResetAffCh(nMappingAffChBits);
                }

                if (((nPhyChn % 4) == 0) ? pvif_handle->reg_vif_ch0_sensor_mask_vc0
                    : ((nPhyChn % 4) == 1) ? pvif_handle->reg_vif_ch0_sensor_mask_vc1
                    : ((nPhyChn % 4) == 2) ? pvif_handle->reg_vif_ch0_sensor_mask_vc2
                    : pvif_handle->reg_vif_ch0_sensor_mask_vc3)
                {
                    u16 nMappingPipeChBits = HalVif_FindVifChToPipeCh(nPhyChn);
                    HalVif_ResetPipeCh(nMappingPipeChBits);
                }
            }

            VIFLOG(VIF_LOG_LV_ERR, "\0017[%s]nPhyChn=%d, MaskBits=0x%x, Hit=%d---\n", __func__, nPhyChn,
                   s_nVifChMaskStatus, s_nVifChMaskStatus & (1 << nPhyChn));
            s_nVifChMaskStatus &= ~(1 << nPhyChn);
        }
        else
        {
            s_nVifChMaskStatus |= (1 << nPhyChn);
        }
    }

    DrvVif_GetPipeByPhyChn(nPhyChn, &nPipe);
    VIFLOG(VIF_LOG_LV_ERR, "\0017Ch%d pipe%d mask %d\n", nPhyChn, nPipe, OnOff);

    switch (nPhyChn % 4)
    {
        case 0:
            eCurVal = pvif_handle->reg_vif_ch0_sensor_mask_vc0;
            pvif_handle->reg_vif_ch0_sensor_mask_vc0 = OnOff;
            break;
        case 1:
            eCurVal = pvif_handle->reg_vif_ch0_sensor_mask_vc1;
            pvif_handle->reg_vif_ch0_sensor_mask_vc1 = OnOff;
            break;
        case 2:
            eCurVal = pvif_handle->reg_vif_ch0_sensor_mask_vc2;
            pvif_handle->reg_vif_ch0_sensor_mask_vc2 = OnOff;
            break;
        case 3:
            eCurVal = pvif_handle->reg_vif_ch0_sensor_mask_vc3;
            pvif_handle->reg_vif_ch0_sensor_mask_vc3 = OnOff;
            break;
    }

    return eCurVal;
}

u32 HalVif_GetSensorMask(VIF_CHANNEL_e nPhyChn)
{
    u32 eCurVal = 0;
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    switch (nPhyChn % 4)
    {
        case 0:
            eCurVal = pvif_handle->reg_vif_ch0_sensor_mask_vc0;
            break;
        case 1:
            eCurVal = pvif_handle->reg_vif_ch0_sensor_mask_vc1;
            break;
        case 2:
            eCurVal = pvif_handle->reg_vif_ch0_sensor_mask_vc2;
            break;
        case 3:
            eCurVal = pvif_handle->reg_vif_ch0_sensor_mask_vc3;
            break;
    }

    return eCurVal;
}

void HalVif_IfDeMode(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_if_de_mode = OnOff;
}

void HalVif_EnSWStrobe(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_en_sw_strobe = OnOff;
}

void HalVif_SWStrobe(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_sw_strobe = OnOff;
}

void HalVif_StrobePolarity(VIF_CHANNEL_e nPhyChn, VIF_STROBE_POLARITY_e polarity)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_strobe_polarity = polarity;
}

void HalVif_StrobeStart(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_strobe_start = OnOff;
}

void HalVif_StrobeRef(VIF_CHANNEL_e nPhyChn, VIF_STROBE_VERTICAL_START_e startType)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_strobe_ref = startType;
}

void HalVif_StrobeEnd(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_strobe_end = OnOff;
}

void HalVif_EnHWStrobe(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_en_hw_strobe = OnOff;
}

void HalVif_HWStrobeCNT(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_hw_strobe_cnt = OnOff;
}

void HalVif_HWLongStrobeEndRef(VIF_CHANNEL_e nPhyChn, VIF_STROBE_VERTICAL_START_e startType)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_hw_long_strobe_end_ref = startType;
}

void HalVif_HWStrobeMode(VIF_CHANNEL_e nPhyChn, VIF_STROBE_MODE_e strobMode)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_hw_strobe_mode = strobMode;
}

void HalVif_SensorBitSwap(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_sensor_bit_swap = OnOff;
}

void HalVif_SensorHsyncPolarity(VIF_CHANNEL_e nPhyChn, VIF_SENSOR_POLARITY_e polarity)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
    {
        VIFLOG(VIF_LOG_LV_INFO, "reg_vif_ch0_sensor_hsync_polarity:%x \n", polarity);
        pvif_handle->reg_vif_ch0_sensor_hsync_polarity = 0;
        if (polarity == VIF_SENSOR_POLARITY_HIGH_ACTIVE)
        {
            pvif_handle->reg_vif_ch0_sensor_hs_dly = 1;
            pvif_handle->reg_vif_ch0_hsync_invert = 0;
        }
        else
        {
            pvif_handle->reg_vif_ch0_sensor_hs_dly = 0;
            pvif_handle->reg_vif_ch0_hsync_invert = 1;
        }
    }
}

void HalVif_SensorVsyncPolarity(VIF_CHANNEL_e nPhyChn, VIF_SENSOR_POLARITY_e polarity)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
    {
        VIFLOG(VIF_LOG_LV_INFO, "reg_vif_ch0_sensor_vsync_polarity:%x \n", polarity);
        pvif_handle->reg_vif_ch0_sensor_vsync_polarity = 0;
        if (polarity == VIF_SENSOR_POLARITY_HIGH_ACTIVE)
        {
            pvif_handle->reg_vif_ch0_sensor_vs_dly = 3;
            pvif_handle->reg_vif_ch0_vsync_invert = 0;
        }
        else
        {
            pvif_handle->reg_vif_ch0_sensor_vs_dly = 0;
            pvif_handle->reg_vif_ch0_vsync_invert = 1;
        }
    }
}

void HalVif_SensorHsyncPolarityBt656(VIF_CHANNEL_e nPhyChn, VIF_SENSOR_POLARITY_e polarity)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
    {
        pvif_handle->reg_vif_ch0_sensor_hsync_polarity = 1;
        pvif_handle->reg_vif_ch0_sensor_hs_dly = 1;
        pvif_handle->reg_vif_ch0_hsync_invert = 0;
    }
}

void HalVif_SensorVsyncPolarityBt656(VIF_CHANNEL_e nPhyChn, VIF_SENSOR_POLARITY_e polarity)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
    {
        VIFLOG(VIF_LOG_LV_INFO, "reg_vif_ch0_sensor_vsync_polarity:%x \n", polarity);
        pvif_handle->reg_vif_ch0_sensor_vsync_polarity = 1;
        pvif_handle->reg_vif_ch0_sensor_vs_dly = 3;
        pvif_handle->reg_vif_ch0_vsync_invert = 0;
    }
}

void HalVif_SensorPclkPolarity(VIF_CHANNEL_e nPhyChn, VIF_SENSOR_POLARITY_e polarity)
{
}

void HalVif_SensorFormatGroup(VIF_CHANNEL_e nPhyChn, VIF_SENSOR_PIXEL_BIT_SHIFT_e ePixelBitShift, VIF_SENSOR_BIT_MODE_e mode, VIF_SENSOR_FORMAT_e format)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];
    u32 i;
    u32 nVif_Frame_Mask;

    pvif_handle->reg_vif_ch0_cfg_sel = 1;
    pvif_handle->reg_vif_ch0_cfg_addr = nPhyChn % 4;
    pvif_handle->reg_vif_ch0_cfg_re = 1;
    for (i = 0; i < 3; i++)
        pvif_handle->reg_vif_ch0_dummy1 = 0;

    nVif_Frame_Mask = pvif_handle->reg_vif_ch0_cfg_rd & 0xF00;

    pvif_handle->reg_vif_ch0_cfg_wd = (ePixelBitShift & 0x3) | ((mode & 0x3) << 2) | ((format & 0x3) << 4) | nVif_Frame_Mask;

    pvif_handle->reg_vif_ch0_cfg_we = 1;

    for (i = 0; i < 3; i++)
        pvif_handle->reg_vif_ch0_dummy1 = 0;
}

void HalVif_SelectSource(VIF_CHANNEL_e nPhyChn, VIF_CHANNEL_SOURCE_e src)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
    {
        if (src == VIF_CH_SRC_BT656)
        {
            pvif_handle->reg_vif_ch0_src_sel = VIF_CH_SRC_BT656_BT1120_ITU;
            pvif_handle->reg_vif_ch0_itu_tdm_bt1120_en = 0;
            pvif_handle->reg_vif_ch0_bt656_ext_mux0 = 0;
            pvif_handle->reg_vif_ch0_dummy = 0;
            pvif_handle->reg_vif_ch0_hsync_line_st = 0;

            if (nPhyChn == VIF_CHANNEL_4 || nPhyChn == VIF_CHANNEL_8)
            {
                pvif_handle->reg_vif_ch0_dummy = 1;
            }
        }
        else if (src == VIF_CH_SRC_BT1120)
        {
            pvif_handle->reg_vif_ch0_src_sel = VIF_CH_SRC_BT656_BT1120_ITU;
            pvif_handle->reg_vif_ch0_itu_tdm_bt1120_en = 1;
        }
        else
        {
            pvif_handle->reg_vif_ch0_src_sel = src;
            pvif_handle->reg_vif_ch0_itu_tdm_bt1120_en = 0;
        }
    }
}

void HalVif_SensorRgbIn(VIF_CHANNEL_e nPhyChn, VIF_SENSOR_INPUT_FORMAT_e format)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_sensor_rgb_in = format;
}

void HalVif_SensorYc16Bit(VIF_CHANNEL_e nPhyChn, VIF_SENSOR_YC_INPUT_FORMAT_e format)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_sensor_yc16bit = format;
}

void HalVif_SensorVsDly(VIF_CHANNEL_e nPhyChn, VIF_SENSOR_VS_DELAY_e delay)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_sensor_vs_dly = delay;
}

void HalVif_SensorHsDly(VIF_CHANNEL_e nPhyChn, VIF_SENSOR_HS_DELAY_e delay)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_sensor_hs_dly = delay;
}

void HalVif_Bt656Yc16bitMode(VIF_CHANNEL_e nPhyChn, VIF_SENSOR_BT656_FORMAT_e format)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_bt656_yc16bit_mode = format;
}

void HalVif_Bt1120Yc16bitMode(VIF_CHANNEL_e nPhyChn, VIF_SENSOR_BT656_FORMAT_e format)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_bt1120_yc16bit_mode = format;
}

void HalVif_Bt656Chanel(VIF_CHANNEL_e nPhyChn, u32 bt656_ch)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_bt656_ch = bt656_ch;
}

u8 HalVif_Bt656Field(VIF_CHANNEL_e nPhyChn)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        return pvif_handle->reg_vif_ch0_bt656_fd;

    return 0;
}

void HalVIF_Crop_Cnt0DbgSelc(u32 sel)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[VIF_CHANNEL_0];

    pvif_handle->reg_vif_ch0_crop_cnt0_select = sel;
}

void HalVIF_Crop_Cnt1DbgSelc(u32 sel)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[VIF_CHANNEL_0];

    pvif_handle->reg_vif_ch0_crop_cnt1_select = sel;
}

void HalVIF_total_Cnt0DbgSelc(u32 sel)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[VIF_CHANNEL_0];

    pvif_handle->reg_vif_ch0_total_cnt0_select = sel;
}

void HalVIF_total_Cnt1DbgSelc(u32 sel)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[VIF_CHANNEL_0];

    pvif_handle->reg_vif_ch0_total_cnt1_select = sel;
}

void HalVIFLogDbgSel(u32 sel)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[VIF_CHANNEL_0];

    pvif_handle->reg_vif_debug_sel = sel;
}

void HalVif_CaptureEn(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_capture_en = OnOff;
}

void HalVif_IrqMask(VIF_CHANNEL_e nPhyChn, u32 mask)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_c_irq_mask |= mask;
}

void HalVif_IrqUnMask(VIF_CHANNEL_e nPhyChn, u32 mask)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_c_irq_mask &= ~mask;
}

u16 HalVif_IrqMaskGet(VIF_CHANNEL_e nPhyChn)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        return pvif_handle->reg_vif_ch0_c_irq_mask;

    return 0;
}

void HalVif_IrqForce(VIF_CHANNEL_e nPhyChn, u32 mask)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_c_irq_force = mask;
}

void HalVif_IrqClr(VIF_CHANNEL_e nPhyChn, u32 mask)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_c_irq_clr = mask;
}

void HalVif_IrqClr1(VIF_CHANNEL_e nPhyChn, u32 mask)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
    {
        pvif_handle->reg_vif_ch0_c_irq_clr |= (u16)mask;
        pvif_handle->reg_vif_ch0_c_irq_clr &= ~((u16)mask);
    }
}

u32 HalVif_IrqFinalStatus(VIF_CHANNEL_e nPhyChn)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    return pvif_handle->reg_vif_ch0_irq_final_status;
}

u32 HalVif_IrqRawStatus(VIF_CHANNEL_e nPhyChn)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    return pvif_handle->reg_vif_ch0_irq_raw_status;
}

void HalVif_ITU_TDM_IrqMask(VIF_CHANNEL_e nPhyChn, u32 mask)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    pvif_handle->reg_vif_ch0_new_irq_mask_4 |= 0xF;

    switch (nPhyChn % 4)
    {
        case 0:
            pvif_handle->reg_vif_ch0_new_irq_mask0 |= mask;
            break;
        case 1:
            pvif_handle->reg_vif_ch0_new_irq_mask1 |= mask;
            break;
        case 2:
            pvif_handle->reg_vif_ch0_new_irq_mask2 |= mask;
            break;
        case 3:
            pvif_handle->reg_vif_ch0_new_irq_mask3 |= mask;
            break;
    }
}

void HalVif_ITU_TDM_IrqUnMask(VIF_CHANNEL_e nPhyChn, u32 mask)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    switch (nPhyChn % 4)
    {
        case 0:
            pvif_handle->reg_vif_ch0_new_irq_mask0 &= ~mask;
            break;
        case 1:
            pvif_handle->reg_vif_ch0_new_irq_mask1 &= ~mask;
            break;
        case 2:
            pvif_handle->reg_vif_ch0_new_irq_mask2 &= ~mask;
            break;
        case 3:
            pvif_handle->reg_vif_ch0_new_irq_mask3 &= ~mask;
            break;
    }
}

u16 HalVif_ITU_TDM_IrqMaskGet(VIF_CHANNEL_e nPhyChn)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    switch (nPhyChn % 4)
    {
        case 1:
            return pvif_handle->reg_vif_ch0_new_irq_mask1;
        case 2:
            return pvif_handle->reg_vif_ch0_new_irq_mask2;
        case 3:
            return pvif_handle->reg_vif_ch0_new_irq_mask3;
        case 0:
        default:
            return pvif_handle->reg_vif_ch0_new_irq_mask0;
    }
}

void HalVif_ITU_TDM_IrqForce(VIF_CHANNEL_e nPhyChn, u32 mask)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    pvif_handle->reg_vif_ch0_new_irq_force = mask << ((nPhyChn % 4) * 4);
}

void HalVif_ITU_TDM_IrqClr(VIF_CHANNEL_e nPhyChn, u32 mask)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    pvif_handle->reg_vif_ch0_new_irq_clr = mask << ((nPhyChn % 4) * 4);
}

void HalVif_ITU_TDM_IrqClr1(VIF_CHANNEL_e nPhyChn, u32 mask)
{
    HalVif_ITU_TDM_IrqClr(nPhyChn, mask);
}

u32 HalVif_ITU_TDM_IrqFinalStatus(VIF_CHANNEL_e nPhyChn)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    return (pvif_handle->reg_vif_ch0_new_irq_final_status >> ((nPhyChn % 4) * 4)) & 0xF;
}

u32 HalVif_ITU_TDM_IrqRawStatus(VIF_CHANNEL_e nPhyChn)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    return pvif_handle->reg_vif_ch0_irq_raw_status >> ((nPhyChn % 4) * 4);
}

void HalVif_Crop(VIF_CHANNEL_e nPhyChn, u32 x, u32 y, u32 width, u32 height)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];
    u32 i;

    pvif_handle->reg_vif_ch0_cfg_sel = 2;
    pvif_handle->reg_vif_ch0_cfg_wd = x;
    pvif_handle->reg_vif_ch0_cfg_wd_1 = x + width - 1;
    pvif_handle->reg_vif_ch0_cfg_wd_2 = y;
    pvif_handle->reg_vif_ch0_cfg_wd_3 = y + height - 1;
    pvif_handle->reg_vif_ch0_cfg_addr = nPhyChn % 4;
    pvif_handle->reg_vif_ch0_cfg_we = 1;

    for (i = 0; i < 3; i++)
        pvif_handle->reg_vif_ch0_dummy1 = 0;
}

void HalVif_CropEnable(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    pvif_handle->reg_vif_ch0_crop_en_all_vc |= (OnOff << (nPhyChn % 4));
}

void HalVif_Vif2IspLineCnt0(VIF_CHANNEL_e nPhyChn, u32 LineCnt)
{
    u32 line_cnt1;
    u32 pix_cnt_l;
    u32 pix_cnt_h;
    u8 i;
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    pvif_handle->reg_vif_ch0_cfg_re = 1;
    pvif_handle->reg_vif_ch0_cfg_sel = 3;
    pvif_handle->reg_vif_ch0_cfg_addr = nPhyChn % 4;

    line_cnt1 = pvif_handle->reg_vif_ch0_cfg_rd_1;
    pix_cnt_l = pvif_handle->reg_vif_ch0_cfg_rd_2;
    pix_cnt_h = pvif_handle->reg_vif_ch0_cfg_rd_3;

    pvif_handle->reg_vif_ch0_cfg_wd = LineCnt;
    pvif_handle->reg_vif_ch0_cfg_wd_1 = line_cnt1;
    pvif_handle->reg_vif_ch0_cfg_wd_2 = pix_cnt_l;
    pvif_handle->reg_vif_ch0_cfg_wd_3 = pix_cnt_h;
    pvif_handle->reg_vif_ch0_cfg_addr = nPhyChn % 4;
    pvif_handle->reg_vif_ch0_cfg_we = 1;

    for (i = 0; i < 3; i++)
        pvif_handle->reg_vif_ch0_dummy1 = 0;
}

void HalVif_Vif2IspLineCnt1(VIF_CHANNEL_e nPhyChn, u32 LineCnt)
{
    u32 line_cnt0;
    u32 pix_cnt_l;
    u32 pix_cnt_h;
    u8 i;
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    pvif_handle->reg_vif_ch0_cfg_re = 1;
    pvif_handle->reg_vif_ch0_cfg_sel = 3;
    pvif_handle->reg_vif_ch0_cfg_addr = nPhyChn % 4;

    line_cnt0 = pvif_handle->reg_vif_ch0_cfg_rd;
    pix_cnt_l = pvif_handle->reg_vif_ch0_cfg_rd_2;
    pix_cnt_h = pvif_handle->reg_vif_ch0_cfg_rd_3;

    pvif_handle->reg_vif_ch0_cfg_wd = line_cnt0;
    pvif_handle->reg_vif_ch0_cfg_wd_1 = LineCnt;
    pvif_handle->reg_vif_ch0_cfg_wd_2 = pix_cnt_l;
    pvif_handle->reg_vif_ch0_cfg_wd_3 = pix_cnt_h;
    pvif_handle->reg_vif_ch0_cfg_addr = nPhyChn % 4;
    pvif_handle->reg_vif_ch0_cfg_we = 1;

    for (i = 0; i < 3; i++)
        pvif_handle->reg_vif_ch0_dummy1 = 0;
}

void HalVif_Vif2IspPixCnt(VIF_CHANNEL_e nPhyChn, u64 PixCnt)
{
    u32 line_cnt0;
    u32 line_cnt1;
    u32 pix_cnt_l;
    u32 pix_cnt_h;
    u8 i;
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    pvif_handle->reg_vif_ch0_cfg_re = 1;
    pvif_handle->reg_vif_ch0_cfg_sel = 3;
    pvif_handle->reg_vif_ch0_cfg_addr = nPhyChn % 4;

    line_cnt0 = pvif_handle->reg_vif_ch0_cfg_rd;
    line_cnt1 = pvif_handle->reg_vif_ch0_cfg_rd_1;

    pix_cnt_l = PixCnt & 0xFFFF;
    pix_cnt_h = (PixCnt >> 16) & 0xFF;

    pvif_handle->reg_vif_ch0_cfg_wd = line_cnt0;
    pvif_handle->reg_vif_ch0_cfg_wd_1 = line_cnt1;
    pvif_handle->reg_vif_ch0_cfg_wd_2 = pix_cnt_l;
    pvif_handle->reg_vif_ch0_cfg_wd_3 = pix_cnt_h;
    pvif_handle->reg_vif_ch0_cfg_addr = nPhyChn % 4;
    pvif_handle->reg_vif_ch0_cfg_we = 1;

    for (i = 0; i < 3; i++)
        pvif_handle->reg_vif_ch0_dummy1 = 0;
}

void HalVif_LiSt(VIF_CHANNEL_e nPhyChn, u32 line)
{
    VIFLOG(VIF_LOG_LV_INFO, "[%s] line:%d mercury6 TBD\n", __FUNCTION__, 2325);
}

void HalVif_LiCh(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_li_ch = OnOff;
}

void HalVif_LiModeEn(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_li_mode_en = OnOff;
}

void HalVif_LiEnd(VIF_CHANNEL_e nPhyChn, u32 line)
{
    VIFLOG(VIF_LOG_LV_INFO, "[%s] line:%d mercury6 TBD\n", __FUNCTION__, 2388);
}

u32 HalVif_TotalPixelCount(VIF_CHANNEL_e nPhyChn, u32 pixel_cnt)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    return pvif_handle->reg_vif_ch0_total_pix_cnt0;
}

u32 HalVif_TotalLineCount(VIF_CHANNEL_e nPhyChn, u32 line_cnt)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    return pvif_handle->reg_vif_ch0_total_line_cnt1;
}

void HalVif_PatTgenEn(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_pat_tgen_en = OnOff;
}

void HalVif_PatDgenEn(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_pat_dgen_en = OnOff;
}

void HalVif_PatHsgenEn(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_pat_hsgen_en = OnOff;
}

void HalVif_PatDgenRst(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e OnOff)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_pat_dgen_rst = OnOff;
}

void HalVif_PatSensorArray(VIF_CHANNEL_e nPhyChn, VIF_BAYER_MODE_e bayer)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_pat_sensor_array = bayer;
}

void HalVif_PatDeRate(VIF_CHANNEL_e nPhyChn, int rate)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_pat_de_rate = rate;
}

void HalVif_PatImgWidthM1(VIF_CHANNEL_e nPhyChn, u32 width)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_pat_img_width_m1 = width;
}

void HalVif_PatImgHeightM1(VIF_CHANNEL_e nPhyChn, u32 height)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_pat_img_height_m1 = height;
}

void HalVif_PatVsLine(VIF_CHANNEL_e nPhyChn, u32 line)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_pat_vs_line = line;
}

void HalVif_PatHsPxl(VIF_CHANNEL_e nPhyChn, u32 pixel)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_pat_hs_pxl = pixel;
}

void HalVif_PatHblank(VIF_CHANNEL_e nPhyChn, u32 blankTime)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_pat_hblank = blankTime;
}

void HalVif_PatVblank(VIF_CHANNEL_e nPhyChn, u32 blankTime)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_pat_vblank = blankTime;
}

void HalVif_PatBlkWidthM1(VIF_CHANNEL_e nPhyChn, u32 width)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_pat_blk_width_m1 = width;
}

void HalVif_PatBlkHeightM1(VIF_CHANNEL_e nPhyChn, u32 height)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_pat_blk_height_m1 = height;
}

void HalVif_PatColorInitIdx(VIF_CHANNEL_e nPhyChn, u32 colorBarIndex)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_pat_color_init_idx = colorBarIndex;
}

void HalVif_PatColorPercent(VIF_CHANNEL_e nPhyChn, u32 colorPercent)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_pat_color_percent = colorPercent;
}

void HalVif_PatFrmChgRate(VIF_CHANNEL_e nPhyChn, u32 changeRate)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_pat_frm_chg_rate = changeRate;
}

void HalVif_PatFrmChgX(VIF_CHANNEL_e nPhyChn, u32 shiftPixel)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_pat_frm_chg_x = shiftPixel;
}

void HalVif_PatFrmChgY(VIF_CHANNEL_e nPhyChn, u32 shiftPixel)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_pat_frm_chg_y = shiftPixel;
}

void HalVif_InputHsCnt(VIF_CHANNEL_e nPhyChn, u32 HSYNCCnt)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_input_hs_cnt = HSYNCCnt;
}

void HalVif_InputDeCnt(VIF_CHANNEL_e nPhyChn, u32 DECnt)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_input_de_cnt = DECnt;
}

void HalVif_BT656InputSelect(VIF_CHANNEL_e nPhyChn, u32 bt656_input_sel)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_bt656_input_sel = bt656_input_sel;
}

void HalVif_BT656ChannelDetectEnable(VIF_CHANNEL_e nPhyChn, VIF_ONOFF_e bt656ch_det_en)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_bt656_ch_det_en = bt656ch_det_en;
}

void HalVif_BT656ChannelDetectSelect(VIF_CHANNEL_e nPhyChn, VIF_BT656_CHANNEL_SELECT_e bt656ch_det_sel)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_bt656_ch_det_sel = bt656ch_det_sel;
}

void HalVif_BT656BitSwap(VIF_CHANNEL_e nPhyChn, u32 bt656_bit_swap)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_bt656_bit_swap = bt656_bit_swap;
}

void HalVif_BT656VSDelay(VIF_CHANNEL_e nPhyChn, VIF_BT656_VSYNC_DELAY_e bt656_vs_delay)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_bt656_vs_sel = bt656_vs_delay;
}

void HalVif_BT656HsyncInvert(VIF_CHANNEL_e nPhyChn, u32 bt656_hsync_inv)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_bt656_hs_inv = bt656_hsync_inv;
}

void HalVif_BT656VsyncInvert(VIF_CHANNEL_e nPhyChn, u32 bt656_vsync_inv)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_bt656_vs_inv = bt656_vsync_inv;
}

void HalVif_BT656ClampEnable(VIF_CHANNEL_e nPhyChn, u32 bt656_clamp_en)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if ((nPhyChn % 4) == 0)
        pvif_handle->reg_vif_ch0_bt656_clamp_en = bt656_clamp_en;
}

u32 HalVif_Bt656DetStatus0(VIF_CHANNEL_e nPhyChn)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    return pvif_handle->reg_vif_ch0_bt656_det_status0;
}

u32 HalVif_Bt656DetStatus1(VIF_CHANNEL_e nPhyChn)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    return pvif_handle->reg_vif_ch0_bt656_det_status1;
}

void HalVif_BT656VerticalCropSize(VIF_CHANNEL_e nPhyChn, u32 bt656_vertical_crop_size)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    pvif_handle->reg_vif_ch0_bt656_crop_v = bt656_vertical_crop_size;
}

void HalVif_BT656HorizontalCropSize(VIF_CHANNEL_e nPhyChn, u32 bt656_horizontal_crop_size)
{
    volatile Mercury6_reg_isp_vif *pvif_handle = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    pvif_handle->reg_vif_ch0_bt656_crop_h = bt656_horizontal_crop_size;
}

void HalVif_SetPclkSource(VIF_CHANNEL_e nPhyChn, VifPclk_e eClk, u8 inverse, u8 gating)
{
    volatile Mercury6_reg_block *pPclk = (volatile Mercury6_reg_block *)HalVifGetHandle(VIF_HANDLE_ISPCLKGEN);
    u32 clk;

    if ((nPhyChn % 4) != 0)
        return;

    if (eClk == VIF_PCLK_MIPI_1)
        eClk = VIF_PCLK_MIPI_2;
    else if (eClk == VIF_PCLK_MIPI_2)
        eClk = VIF_PCLK_MIPI_1;

    clk = (gating & 0x1) | ((inverse & 0x1) << 1) | (eClk << 2);

    switch (nPhyChn)
    {
        case VIF_CHANNEL_0:
            pPclk->reg_ckg_snr0 = clk;
            break;
        case VIF_CHANNEL_4:
            pPclk->reg_ckg_snr1 = clk;
            break;
        case VIF_CHANNEL_8:
            pPclk->reg_ckg_snr2 = clk;
            break;
        case VIF_CHANNEL_12:
            pPclk->reg_ckg_snr3 = clk;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF chanel number \n", __FUNCTION__);
            break;
    }
}

void HalVif_BT656SE1MX(u32 group)
{
    volatile Mercury6_reg_block *pPclk = (volatile Mercury6_reg_block *)HalVifGetHandle(VIF_HANDLE_ISPCLKGEN);

    pPclk->reg_ckg_bt656_0 = 0xC;
    VIFLOG(VIF_LOG_LV_INFO, "[%s] Set BT656 ITU mode \n", __FUNCTION__);
    pPclk->reg_ckg_snr0 = 0x40;
    if (group == 2)
        pPclk->reg_ckg_snr2 = 0x60;
    else if (group == 3)
        pPclk->reg_ckg_snr3 = 0x40;
    else if (group == 1)
        pPclk->reg_ckg_snr1 = 0x60;
}

void HalVif_BT656DE1MX(u32 group)
{
    volatile Mercury6_reg_block *pPclk = (volatile Mercury6_reg_block *)HalVifGetHandle(VIF_HANDLE_ISPCLKGEN);

    pPclk->reg_ckg_bt656_0 = 0xC;
    VIFLOG(VIF_LOG_LV_INFO, "[%s] Set BT656 ITU mode \n", __FUNCTION__);
    pPclk->reg_ckg_snr0 = 0x40;
    if (group == 2)
        pPclk->reg_ckg_snr2 = 0x60;
    else if (group == 3)
        pPclk->reg_ckg_snr3 = 0x40;
    else if (group == 1)
        pPclk->reg_ckg_snr1 = 0x60;
}

void HalVif_BT656DE2MX(u32 group)
{
    volatile Mercury6_reg_block *pPclk = (volatile Mercury6_reg_block *)HalVifGetHandle(VIF_HANDLE_ISPCLKGEN);

    pPclk->reg_ckg_bt656_0 = 0xC;
    VIFLOG(VIF_LOG_LV_INFO, "[%s] Set BT656 ITU mode \n", __FUNCTION__);
    pPclk->reg_ckg_snr0 = 0x40;
    if (group == 2)
        pPclk->reg_ckg_snr2 = 0x60;
    else if (group == 3)
        pPclk->reg_ckg_snr3 = 0x40;
    else if (group == 1)
        pPclk->reg_ckg_snr1 = 0x60;
}

void HalVif_BT656SE2MX(u32 group)
{
    volatile Mercury6_reg_block *pPclk = (volatile Mercury6_reg_block *)HalVifGetHandle(VIF_HANDLE_ISPCLKGEN);

    VIFLOG(VIF_LOG_LV_INFO, "[%s] Set BT656 ITU mode \n", __FUNCTION__);
    pPclk->reg_ckg_bt656_0 = 0xC;
    pPclk->reg_ckg_snr0 = 0x40;
    if (group == 2)
        pPclk->reg_ckg_snr2 = 0x60;
    else if (group == 3)
        pPclk->reg_ckg_snr3 = 0x40;
    else if (group == 1)
        pPclk->reg_ckg_snr1 = 0x60;
}

void HalVif_BT656DE4MX(u32 group)
{
    volatile Mercury6_reg_block *pPclk = (volatile Mercury6_reg_block *)HalVifGetHandle(VIF_HANDLE_ISPCLKGEN);

    VIFLOG(VIF_LOG_LV_INFO, "[%s] Set BT656 ITU mode \n", __FUNCTION__);
    pPclk->reg_ckg_bt656_0 = 0xC;
    pPclk->reg_ckg_snr0 = 0x40;
    if (group == 2)
        pPclk->reg_ckg_snr2 = 0x60;
    else if (group == 3)
        pPclk->reg_ckg_snr3 = 0x40;
    else if (group == 1)
        pPclk->reg_ckg_snr1 = 0x60;
}

void HalVif_BT656SE4MX(u32 group)
{
    volatile Mercury6_reg_block *pPclk = (volatile Mercury6_reg_block *)HalVifGetHandle(VIF_HANDLE_ISPCLKGEN);

    VIFLOG(VIF_LOG_LV_INFO, "[%s] Set BT656 ITU mode \n", __FUNCTION__);
    pPclk->reg_ckg_bt656_0 = 0xC;
    pPclk->reg_ckg_snr0 = 0x40;
    if (group == 2)
        pPclk->reg_ckg_snr2 = 0x60;
    else if (group == 3)
        pPclk->reg_ckg_snr3 = 0x40;
    else if (group == 1)
        pPclk->reg_ckg_snr1 = 0x60;
}

void HalVif_ParallelPclkSrc(u32 nGroup, u32 nChn)
{
    volatile Mercury6_reg_block *pPclk = (volatile Mercury6_reg_block *)HalVifGetHandle(VIF_HANDLE_ISPCLKGEN);

    nChn = nChn / 4;
    VIFLOG(VIF_LOG_LV_INFO, "[%s] nGroup %d, nChn %d \n", __FUNCTION__, nGroup, nChn);
    switch (nGroup)
    {
        case 0:
            pPclk->reg_ckg_bt656_0 = 0xC;
            pPclk->reg_ckg_snr0 = 0x10;
            switch (nChn)
            {
                case 0:
                    break;
                case 1:
                    pPclk->reg_ckg_snr1 = 0x10;
                    break;
                case 2:
                    pPclk->reg_ckg_snr2 = 0x10;
                    break;
                default:
                    VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF channel number \n", __FUNCTION__);
                    break;
            }
            break;
        case 1:
            pPclk->reg_ckg_bt656_1 = 0xC;
            pPclk->reg_ckg_snr0 = 0x18;
            switch (nChn)
            {
                case 0:
                    break;
                case 1:
                    pPclk->reg_ckg_snr1 = 0x18;
                    break;
                case 2:
                    pPclk->reg_ckg_snr2 = 0x18;
                    break;
                default:
                    VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF channel number \n", __FUNCTION__);
                    break;
            }
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF sensor number \n", __FUNCTION__);
            break;
    }
}

s32 HalVif_ConvertMCLK(u32 nMclk, u32 *eMclk)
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
    volatile Mercury6_reg_clkgen *pClkgenHnd = (volatile Mercury6_reg_clkgen *)HalVifGetHandle(VIF_HANDLE_CLKGEN);
    s32 ret;
    u16 nVal;
    VifMclk_e eMclk;

    ret = HalVif_ConvertMCLK(nMclk, (u32 *)&eMclk);

    if (ret == 0)
        nVal = (nGating ? 1 : 0) | (eMclk << 2);
    else
        nVal = 1;

    pClkgenHnd->reg_ckg_sr = 0;
    switch (nSNRPadID)
    {
        case 0:
            pClkgenHnd->reg_ckg_sr00_mclk = nVal & 0x3D;
            break;
        case 2:
            pClkgenHnd->reg_ckg_sr01_mclk = nVal & 0x3D;
            break;
        case 1:
            pClkgenHnd->reg_ckg_sr1_mclk = nVal & 0x3D;
            break;
        case 3:
            pClkgenHnd->reg_ckg_sr2_mclk = nVal & 0x3D;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[VIF] Invalid VIF group for MCLK.");
            break;
    }
}

s32 HalVif_QueryMCLK(u32 nSNRPadID, u32 nMclk)
{
    VifMclk_e eMclk;

    if (nMclk == VIF_MCLK_37P125M)
        return HalVifGetMCLKSupport(nSNRPadID, nMclk);

    return HalVif_ConvertMCLK(nMclk, (u32 *)&eMclk);
}

void HalVif_SetMCLK_Ext(u32 nDevID, VifMclkExt_e nMclk)
{
    switch (nMclk)
    {
        case VIF_EXT_MCLK_27MHZ:
            break;
        case VIF_EXT_MCLK_12MHZ:
        case VIF_EXT_MCLK_18MHZ:
        case VIF_EXT_MCLK_36MHZ:
        case VIF_EXT_MCLK_54MHZ:
        case VIF_EXT_MCLK_108MHZ:
            VIFLOG(VIF_LOG_LV_INFO, "un-implement!\n");
            break;
        default:
            VIFLOG(VIF_LOG_LV_ERR, "[VIF] Invalid MCLK Setting for channel for BT656");
            break;
    }
}

void HalVif_EnableParallelIF(VIF_CHANNEL_e nPhyChn, u8 en)
{
    volatile Mercury6_reg_isp_vif *vif = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    if (nPhyChn == VIF_CHANNEL_0)
        vif->reg_vif_ch0_sensor_sw_rstz = en ? 1 : 0;
    else
        VIFLOG(VIF_LOG_LV_INFO, "[VIF] Invalid VIF channel for parallel interface.");
}

void HalVif_GetVifInfo(VIF_CHANNEL_e nPhyChn, VifInfo_t *info)
{
    volatile Mercury6_reg_isp_vif *vif = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    info->uReceiveWidth = vif->reg_vif_ch0_total_pix_cnt0;
    info->uReceiveHeight = vif->reg_vif_ch0_total_line_cnt0;
}

void HalVif_GlobalInit(void)
{
    VIF_CHANNEL_e nPhyChn;

    for (nPhyChn = VIF_CHANNEL_0; nPhyChn < VIF_CHANNEL_NUM; nPhyChn++)
        HalVif_SensorChannelEnable(nPhyChn, VIF_DISABLE);
}

u16 HalVif_FrameStartIrqFinalStatus(void)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d Mercury6 TBD\n", __FUNCTION__, 3209);
    return 0;
}

void HalVif_FrameStartIrqMask(u16 ch_bitmask, u8 on_off)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d Mercury6 TBD\n", __FUNCTION__, 3221);
}

void HalVif_FrameStartIrqClr(u16 ch_bitmask)
{
    VIFLOG(VIF_LOG_LV_DBG, "[%s] line:%d Mercury6 TBD\n", __FUNCTION__, 3235);
}

s32 HalVif_SetIOPad(u32 nSNRPadID, u32 eBusType, u32 nPara)
{
    s32 ret = 0;

    switch (nSNRPadID)
    {
        case 0:
            switch (eBusType)
            {
                case 0:
                    HalVifSetParallelPad(0, HalVifGetVifSnrPadMode(0));
                    HalVifSetVifSnrPdnMode(0, HalVifGetVifSnrPadMode(2));
                    HalVifSetVifSnrRstMode(0, HalVifGetVifSnrPadMode(1));
                    HalVifSetVifSnrMclkMode(0, HalVifGetVifSnrPadMode(3));
                    break;
                case 1:
                    HalVifSetMIPIPad(0, HalVifGetVifSnrPadMode(4));
                    HalVifSetVifSnrPdnMode(0, HalVifGetVifSnrPadMode(7));
                    HalVifSetVifSnrRstMode(0, HalVifGetVifSnrPadMode(6));
                    HalVifSetVifSnrCtrlMode(0, HalVifGetVifSnrPadMode(5));
                    HalVifSetVifSnrMclkMode(0, HalVifGetVifSnrPadMode(8));
                    HalVifDataIeConfig(0, 0);
                    break;
                case 3:
                    HalVifSetBT656Pad(0, HalVifGetVifSnrPadMode(9));
                    HalVifSetVifSnrMclkMode(0, HalVifGetVifSnrPadMode(10));
                    break;
                case 4:
                    HalVifSetBT1120Pad(0, HalVifGetVifSnrPadMode(11));
                    break;
                default:
                    VIFLOG(VIF_LOG_LV_INFO, "[%s] VIF bus type %d not support\n", __FUNCTION__, eBusType);
                    return -2;
            }
            break;
        case 1:
            switch (eBusType)
            {
                case 0:
                    HalVifSetParallelPad(1, HalVifGetVifSnrPadMode(12));
                    HalVifSetVifSnrPdnMode(1, HalVifGetVifSnrPadMode(14));
                    HalVifSetVifSnrRstMode(1, HalVifGetVifSnrPadMode(13));
                    HalVifSetVifSnrMclkMode(1, HalVifGetVifSnrPadMode(15));
                    break;
                case 1:
                    HalVifSetMIPIPad(1, HalVifGetVifSnrPadMode(16));
                    HalVifSetVifSnrCtrlMode(1, HalVifGetVifSnrPadMode(17));
                    HalVifSetVifSnrPdnMode(1, HalVifGetVifSnrPadMode(19));
                    HalVifSetVifSnrRstMode(1, HalVifGetVifSnrPadMode(18));
                    HalVifSetVifSnrMclkMode(1, HalVifGetVifSnrPadMode(20));
                    HalVifDataIeConfig(1, 0);
                    break;
                case 3:
                    HalVifSetBT656Pad(1, HalVifGetVifSnrPadMode(21));
                    HalVifSetVifSnrMclkMode(1, HalVifGetVifSnrPadMode(22));
                    break;
                case 4:
                    HalVifSetBT1120Pad(1, HalVifGetVifSnrPadMode(23));
                    break;
                default:
                    VIFLOG(VIF_LOG_LV_INFO, "[%s] VIF bus type %d not support\n", __FUNCTION__, eBusType);
                    return -2;
            }
            break;
        case 2:
            switch (eBusType)
            {
                case 1:
                    HalVifSetMIPIPad(2, HalVifGetVifSnrPadMode(24));
                    HalVifSetVifSnrCtrlMode(2, HalVifGetVifSnrPadMode(25));
                    HalVifSetVifSnrPdnMode(2, HalVifGetVifSnrPadMode(27));
                    HalVifSetVifSnrRstMode(2, HalVifGetVifSnrPadMode(26));
                    HalVifSetVifSnrMclkMode(2, HalVifGetVifSnrPadMode(28));
                    HalVifDataIeConfig(2, 0);
                    break;
                case 3:
                    HalVifSetBT656Pad(2, HalVifGetVifSnrPadMode(9));
                    break;
                default:
                    VIFLOG(VIF_LOG_LV_INFO, "[%s] VIF bus type %d not support\n", __FUNCTION__, eBusType);
                    return -2;
            }
            break;
        case 3:
            HalVif_FIFOMerge(3, 1);
            switch (eBusType)
            {
                case 1:
                    HalVifSetMIPIPad(3, HalVifGetVifSnrPadMode(29));
                    HalVifSetVifSnrCtrlMode(3, HalVifGetVifSnrPadMode(30));
                    HalVifSetVifSnrPdnMode(3, HalVifGetVifSnrPadMode(32));
                    HalVifSetVifSnrRstMode(3, HalVifGetVifSnrPadMode(31));
                    HalVifSetVifSnrMclkMode(3, HalVifGetVifSnrPadMode(33));
                    HalVifDataIeConfig(3, 0);
                    break;
                case 3:
                    HalVifSetBT656Pad(3, HalVifGetVifSnrPadMode(21));
                    break;
                default:
                    VIFLOG(VIF_LOG_LV_INFO, "[%s] VIF bus type %d not support\n", __FUNCTION__, eBusType);
                    return -2;
            }
            break;
        default:
            break;
    }

    return ret;
}

void HalVif_IspClkCtrl(VifClkgenIsp_e nFreq, u8 nEn)
{
    volatile Mercury6_reg_clkgen *pClkgenHnd = (volatile Mercury6_reg_clkgen *)HalVifGetHandle(VIF_HANDLE_CLKGEN);
    u8 clk_dis = 0;
    u8 clk_inv = 0;

    if (!nEn)
        clk_dis = 1;

    CamOsPrintf("%s ISP_CLK:%d\n", nFreq);
    pClkgenHnd->reg_ckg_isp = (clk_dis | (clk_inv << 1) | (nFreq << 2)) & 0x1D;
}

const char *_StrVifSrc[7] = {"MIPI0", "MIPI1", "MIPI2", "PARALLEL", "BT656_ITU", "BT656", "BT1120"};
const char _PixFmt[4] = {8, 10, 16, 12};
const char *_InputFmt[2] = {"YUV422", "RGB"};

int HalVif_ShowInfo(VIF_CHANNEL_e nPhyChn, char *sBuf, unsigned int nStrLen)
{
    char *str = sBuf;
    volatile Mercury6_reg_isp_vif *reg = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];
    u32 i;

    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "CH_EN: %d\n", reg->reg_vif_ch0_en);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "SRC: %s\n", _StrVifSrc[reg->reg_vif_ch0_src_sel]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "INPUT_FMT: %s\n", _InputFmt[reg->reg_vif_ch0_sensor_rgb_in]);

    reg->reg_vif_ch0_cfg_sel = 1;
    reg->reg_vif_ch0_cfg_addr = 0;
    reg->reg_vif_ch0_cfg_re = 1;
    for (i = 0; i < 3; i++)
        reg->reg_vif_ch0_dummy1 = 0;
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "PIX_FMT: %d bits\n", _PixFmt[(reg->reg_vif_ch0_cfg_rd & 0xFF) >> 4]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "CROP_EN: %d\n", reg->reg_vif_ch0_crop_en_all_vc);

    reg->reg_vif_ch0_cfg_sel = 2;
    reg->reg_vif_ch0_cfg_addr = 0;
    reg->reg_vif_ch0_cfg_re = 1;
    for (i = 0; i < 3; i++)
        reg->reg_vif_ch0_dummy1 = 0;
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "CROP_START_X: %d - %d\t\n", reg->reg_vif_ch0_cfg_rd,
                         reg->reg_vif_ch0_cfg_rd_1);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "CROP_START_Y: %d - %d\t\n", reg->reg_vif_ch0_cfg_rd_2,
                         reg->reg_vif_ch0_cfg_rd_3);

    reg->reg_vif_ch0_crop_cnt0_select = nPhyChn % 4;
    reg->reg_vif_ch0_total_cnt0_select = nPhyChn % 4;
    for (i = 0; i < 3; i++)
        reg->reg_vif_ch0_dummy1 = 0;
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "PIXEL_CNT: %d\n", reg->reg_vif_ch0_crop_pix_cnt0);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "LINE_CNT: %d\n", reg->reg_vif_ch0_crop_line_cnt0);

    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "TOTAL_PIXEL_CNT: %d\n", reg->reg_vif_ch0_total_pix_cnt0);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "TOTAL_LINE_CNT: %d\n", reg->reg_vif_ch0_total_line_cnt0);

    return str - sBuf;
}

int HalVif_GetInfo(VIF_CHANNEL_e nPhyChn, HalVifInfo_t *pInfo)
{
    volatile Mercury6_reg_isp_vif *reg = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];
    u32 i;
    u32 u32VChn = nPhyChn % 4;

    pInfo->bEn = reg->reg_vif_ch0_en;
    pInfo->nSrc = reg->reg_vif_ch0_src_sel;
    pInfo->nInputFmt = reg->reg_vif_ch0_sensor_rgb_in;

    reg->reg_vif_ch0_cfg_addr = u32VChn;
    reg->reg_vif_ch0_cfg_sel = 1;
    reg->reg_vif_ch0_cfg_re = 1;
    for (i = 0; i < 5; i++)
        reg->reg_vif_ch0_dummy1 = 0;
    pInfo->nPixelFmt = (reg->reg_vif_ch0_cfg_rd >> 4) & 0x3;
    pInfo->nVC = reg->reg_vif_ch0_src_sel;

    reg->reg_vif_ch0_cfg_addr = u32VChn;
    reg->reg_vif_ch0_cfg_sel = 2;
    reg->reg_vif_ch0_cfg_re = 1;
    for (i = 0; i < 5; i++)
        reg->reg_vif_ch0_dummy1 = 0;
    pInfo->nCropW = reg->reg_vif_ch0_cfg_rd_1;
    pInfo->nCropH = reg->reg_vif_ch0_cfg_rd_3;
    pInfo->nCropW = reg->reg_vif_ch0_cfg_rd_1 - reg->reg_vif_ch0_cfg_rd + 1;
    pInfo->nCropH = reg->reg_vif_ch0_cfg_rd_3 - reg->reg_vif_ch0_cfg_rd_2 + 1;
    pInfo->nRecvW = reg->reg_vif_ch0_crop_pix_cnt0;
    pInfo->nRecvH = reg->reg_vif_ch0_crop_line_cnt0;
    pInfo->nCropX = reg->reg_vif_ch0_cfg_rd;
    pInfo->nCropY = reg->reg_vif_ch0_cfg_rd_2;

    return 0;
}

int HalVif_GetDataPrecInfo(VIF_CHANNEL_e nPhyChn, HalVifInfo_t *pInfo)
{
    volatile Mercury6_reg_isp_vif *reg = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];
    u32 i;
    u32 u32VChn = nPhyChn % 4;

    reg->reg_vif_ch0_cfg_sel = 1;
    reg->reg_vif_ch0_cfg_addr = u32VChn;
    reg->reg_vif_ch0_cfg_re = 1;
    for (i = 0; i < 10; i++)
        reg->reg_vif_ch0_dummy1 = 0;
    pInfo->nPixelFmt = (reg->reg_vif_ch0_cfg_rd >> 4) & 0x3;

    return 0;
}

void HalVif_ITU_SetPadEnable(u32 group, VIF_ONOFF_e OnOff)
{
    Mercury6_reg_padtop *pPadTopHnd = (Mercury6_reg_padtop *)HalVifGetHandle(VIF_HANDLE_PADTOP);

    switch (group)
    {
        case 0:
        case 1:
            pPadTopHnd->reg_sr0_itu_en = OnOff;
            break;
        case 2:
        case 3:
            pPadTopHnd->reg_sr1_itu_en = OnOff;
            break;
        default:
            break;
    }
}

void HalVif_ITU_TDMEnable(u32 group, VIF_ONOFF_e OnOff)
{
    Mercury6_reg_isp_vif *pvif_handle;

    if (group >= 4)
        return;

    pvif_handle = (Mercury6_reg_isp_vif *)g_VIFReg[group * 4];
    pvif_handle->reg_vif_ch0_itu_tdm_en = OnOff;
}

void HalVif_ITU_TDMConfig(u32 group, Vif_BT656_CHANNELMode_e nVcMode, VIF_BT656_CLKEDGE_e edge_mode)
{
    Mercury6_reg_isp_vif *pvif_handle;

    if (group >= 4)
        return;

    pvif_handle = (Mercury6_reg_isp_vif *)g_VIFReg[group * 4];

    switch (nVcMode)
    {
        case VIF_BT656_CH_MODE_1MULTIPLEX:
            pvif_handle->reg_vif_ch0_itu_tdm_ch_num = 0;
            pvif_handle->reg_vif_ch0_itu_tdm_ch_num_embed = 0;
            break;
        case VIF_BT656_CH_MODE_2MULTIPLEX:
            pvif_handle->reg_vif_ch0_itu_tdm_ch_num = 1;
            pvif_handle->reg_vif_ch0_itu_tdm_ch_num_embed = 1;
            break;
        case VIF_BT656_CH_MODE_4MULTIPLEX:
            pvif_handle->reg_vif_ch0_itu_tdm_ch_num = 3;
            pvif_handle->reg_vif_ch0_itu_tdm_ch_num_embed = 1;
            break;
        default:
            break;
    }

    if (edge_mode == VIF_CLK_EDGE_DOUBLE)
        pvif_handle->reg_vif_ch0_itu_tdm_dual_edge_en = 1;
    else
        pvif_handle->reg_vif_ch0_itu_tdm_dual_edge_en = 0;
}

void HalVif_ITU_TDM_UVSwap(VIF_CHANNEL_e nPhyChn, u32 enable)
{
    Mercury6_reg_isp_vif *pvif_handle = (Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    pvif_handle->reg_vif_ch0_itu_tdm_cbcr_swap_en = enable;
}

void HalVif_ITU_TDM_YCOutSwap(VIF_CHANNEL_e nPhyChn, u32 enable)
{
    Mercury6_reg_isp_vif *pvif_handle = (Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    pvif_handle->reg_vif_ch0_itu_tdm_yc_out_swap_en = enable;
}

int HalVif_ITU_TDM_GetYCOutSwap(VIF_CHANNEL_e nPhyChn)
{
    Mercury6_reg_isp_vif *pvif_handle = (Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];

    return pvif_handle->reg_vif_ch0_itu_tdm_yc_out_swap_en;
}

inline void HalVif_FIFOMerge(u32 u32DevGroup, u32 u32MergeEn)
{
    Mercury6_reg_isp1 *pIsp1_hand = (Mercury6_reg_isp1 *)HalVifGetHandle(VIF_HANDLE_ISP1);

    switch (u32DevGroup)
    {
        case 0:
            pIsp1_hand->reg_sfifo0_2in1_en = ~u32MergeEn;
            break;
        case 1:
            pIsp1_hand->reg_sfifo0_2in1_en = 1;
            break;
        case 2:
            pIsp1_hand->reg_sfifo2_2in1_en = ~u32MergeEn;
            break;
        case 3:
            pIsp1_hand->reg_sfifo2_2in1_en = 1;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over evGroup number \n", __FUNCTION__);
            break;
    }
}

void HalVif_FIFOMUXSelect(u32 nVifChn, u32 u32AFFO, u32 u32VCEn)
{
    Mercury6_reg_isp1 *pIsp1_hand = (Mercury6_reg_isp1 *)HalVifGetHandle(VIF_HANDLE_ISP1);
    u32 nVIFGroup = nVifChn / 4;
    u32 Vcstatus = nVifChn % 4;

    if (u32VCEn)
        Vcstatus |= 0x10;

    switch (u32AFFO)
    {
        case 0:
            pIsp1_hand->reg_aff0_vif_sel = nVIFGroup;
            pIsp1_hand->reg_aff0_vc_sel = Vcstatus;
            break;
        case 1:
            pIsp1_hand->reg_aff1_vif_sel = nVIFGroup;
            pIsp1_hand->reg_aff1_vc_sel = Vcstatus;
            break;
        case 2:
            pIsp1_hand->reg_aff2_vif_sel = nVIFGroup;
            pIsp1_hand->reg_aff2_vc_sel = Vcstatus;
            break;
        case 3:
            pIsp1_hand->reg_aff3_vif_sel = nVIFGroup;
            pIsp1_hand->reg_aff3_vc_sel = Vcstatus;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over u32AFFO number\n", __FUNCTION__);
            break;
    }
}

void HalVif_FIFOMUXDuplicate(u32 u32AFFO, VIF_CHANNEL_e nPhyChn, u32 u32VCOut)
{
    Mercury6_reg_isp1 *pIsp1_hand = (Mercury6_reg_isp1 *)HalVifGetHandle(VIF_HANDLE_ISP1);

    switch (u32AFFO)
    {
        case 0:
            pIsp1_hand->reg_aff0_vif_sel = nPhyChn;
            pIsp1_hand->reg_aff0_vc_sel = u32VCOut;
            break;
        case 1:
            pIsp1_hand->reg_aff1_vif_sel = nPhyChn;
            pIsp1_hand->reg_aff1_vc_sel = u32VCOut;
            break;
        case 2:
            pIsp1_hand->reg_aff2_vif_sel = nPhyChn;
            pIsp1_hand->reg_aff2_vc_sel = u32VCOut;
            break;
        case 3:
            pIsp1_hand->reg_aff3_vif_sel = nPhyChn;
            pIsp1_hand->reg_aff3_vc_sel = u32VCOut;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over u32AFFO number\n", __FUNCTION__);
            break;
    }
}

void HalVif_FIFOVCEnable(u32 u32DevGroup, u32 u32VCEn)
{
    Mercury6_reg_isp1 *pIsp1_hand = (Mercury6_reg_isp1 *)HalVifGetHandle(VIF_HANDLE_ISP1);
    u32 Vcstatus = u32VCEn ? 0x10 : 0;

    switch (u32DevGroup)
    {
        case 0:
            pIsp1_hand->reg_aff0_vc_sel = Vcstatus;
            break;
        case 1:
            pIsp1_hand->reg_aff1_vc_sel = Vcstatus;
            break;
        case 2:
            pIsp1_hand->reg_aff2_vc_sel = Vcstatus;
            break;
        case 3:
            pIsp1_hand->reg_aff3_vc_sel = Vcstatus;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over Dev\n", __FUNCTION__);
            break;
    }
}

void HalVif_VCMux2PipeSelectMask(VIF_CHANNEL_e nPhyChn, u32 u32Pipe, VIF_ONOFF_e OnOff)
{
    Mercury6_reg_isp1 *pIsp1_hand = (Mercury6_reg_isp1 *)HalVifGetHandle(VIF_HANDLE_ISP1);
    u32 nVIFGroup = nPhyChn / 4;
    u32 nVcCh = nPhyChn % 4;

    switch (u32Pipe)
    {
        case 0:
            pIsp1_hand->reg_srcp0_aff_sel = (~OnOff << 2) | nVIFGroup;
            pIsp1_hand->reg_srcp0_vc_sel = nVcCh;
            break;
        case 1:
            pIsp1_hand->reg_srcp1_aff_sel = (~OnOff << 2) | nVIFGroup;
            pIsp1_hand->reg_srcp1_vc_sel = nVcCh;
            break;
        case 2:
            pIsp1_hand->reg_srcp2_aff_sel = (~OnOff << 2) | nVIFGroup;
            pIsp1_hand->reg_srcp2_vc_sel = nVcCh;
            break;
        case 3:
            pIsp1_hand->reg_srcp3_aff_sel = (~OnOff << 2) | nVIFGroup;
            pIsp1_hand->reg_srcp3_vc_sel = nVcCh;
            break;
        case 4:
            pIsp1_hand->reg_srcp4_aff_sel = (~OnOff << 2) | nVIFGroup;
            pIsp1_hand->reg_srcp4_vc_sel = nVcCh;
            break;
        case 5:
            pIsp1_hand->reg_srcp5_aff_sel = (~OnOff << 2) | nVIFGroup;
            pIsp1_hand->reg_srcp5_vc_sel = nVcCh;
            break;
        case 6:
            pIsp1_hand->reg_srcp6_aff_sel = (~OnOff << 2) | nVIFGroup;
            pIsp1_hand->reg_srcp6_vc_sel = nVcCh;
            break;
        case 7:
            pIsp1_hand->reg_srcp7_aff_sel = (~OnOff << 2) | nVIFGroup;
            pIsp1_hand->reg_srcp7_vc_sel = nVcCh;
            break;
        default:
            VIFLOG(VIF_LOG_LV_INFO, "[%s] err, over VIF Pipe number\n", __FUNCTION__);
            break;
    }
}

void HalVif_FrameMask(VIF_CHANNEL_e nPhyChn, VIF_FrameRate_e u32Chnfps)
{
    volatile Mercury6_reg_isp_vif *reg = (volatile Mercury6_reg_isp_vif *)g_VIFReg[nPhyChn];
    u32 i;
    u32 nVif_cfg_sel;

    reg->reg_vif_ch0_cfg_sel = 1;
    reg->reg_vif_ch0_cfg_addr = nPhyChn % 4;
    reg->reg_vif_ch0_cfg_re = 1;
    for (i = 0; i < 3; i++)
        reg->reg_vif_ch0_dummy1 = 0;

    nVif_cfg_sel = reg->reg_vif_ch0_cfg_rd & 0xFF;
    reg->reg_vif_ch0_frame_mask_clr_all_vc = 0;

    switch (u32Chnfps)
    {
        case VIF_FRAMERATE_FULL:
            reg->reg_vif_ch0_cfg_wd = nVif_cfg_sel;
            break;
        case VIF_FRAMERATE_HALF:
            reg->reg_vif_ch0_cfg_wd = nVif_cfg_sel | 0x800;
            break;
        case VIF_FRAMERATE_QUARTER:
            reg->reg_vif_ch0_cfg_wd = nVif_cfg_sel | 0x400;
            break;
        case VIF_FRAMERATE_OCTANT:
            reg->reg_vif_ch0_cfg_wd = nVif_cfg_sel | 0x200;
            break;
        case VIF_FRAMERATE_THREE_QUARTERS:
            reg->reg_vif_ch0_cfg_wd = nVif_cfg_sel | 0xC00;
            break;
        default:
            reg->reg_vif_ch0_cfg_wd = nVif_cfg_sel;
            VIFLOG(VIF_LOG_LV_ERR, "[%s] unsupport frame rate\n", __FUNCTION__);
            break;
    }

    reg->reg_vif_ch0_cfg_sel = 1;
    reg->reg_vif_ch0_cfg_addr = nPhyChn % 4;
    reg->reg_vif_ch0_cfg_we = 1;
    for (i = 0; i < 3; i++)
        reg->reg_vif_ch0_dummy1 = 0;
}

u16 HalVifReadRegWithBankAddr(u32 u32BankAddr)
{
    u32 ulCurAddr;
    u16 u16Value;

    ulCurAddr = (u32)VifIspSysGetRegBase() + ((u32BankAddr & 0xFFFFFF) << 1);
    u16Value = *(u16 *)ulCurAddr;

    return u16Value;
}

int HalVif_CheckOTPPipeCapability(u32 nVifPipe)
{
    MS_BOOL bSupport = TRUE;
    u16 u16OtpFun_2Eh = HalVifReadRegWithBankAddr(0x101F5C) & 0x3;
    u16 u16OtpFun_26h = HalVifReadRegWithBankAddr(0x101F4C) & 0x800;
    u16 u16OtpFun_2Fh = HalVifReadRegWithBankAddr(0x101F5E) & 0x3;
    u16 u16OtpFun_2Ch = HalVifReadRegWithBankAddr(0x101F58) & 0x800;

    VIFLOG(VIF_LOG_LV_INFO, "[%s] 2Eh 0x%x, 26h 0x%x, 2Fh 0x%x, 2Ch 0x%x\n", __FUNCTION__, u16OtpFun_2Eh, u16OtpFun_26h,
           u16OtpFun_2Fh, u16OtpFun_2Ch);

    if (u16OtpFun_2Eh == 0x0)
    {
        bSupport = TRUE;
    }
    else if (u16OtpFun_2Eh == 0x3)
    {
        if (u16OtpFun_2Fh == 0x0 || u16OtpFun_2Fh == 0x3)
        {
            bSupport = TRUE;
        }
        else if (u16OtpFun_2Ch)
        {
            bSupport = (nVifPipe < 6) ? TRUE : FALSE;
        }
        else
        {
            bSupport = TRUE;
        }
    }
    else
    {
        if (u16OtpFun_26h)
            bSupport = (nVifPipe < 6) ? TRUE : FALSE;
        else
            bSupport = TRUE;
    }

    return bSupport;
}

int HalVif_CheckOTPPortCapability(u32 nVifPort)
{
    MS_BOOL bSupport = TRUE;
    u16 u16OtpFun_2Eh = HalVifReadRegWithBankAddr(0x101F5C) & 0x3;
    u16 u16OtpFun_26h = HalVifReadRegWithBankAddr(0x101F4C) & 0x800;
    u16 u16OtpFun_2Fh = HalVifReadRegWithBankAddr(0x101F5E) & 0x3;
    u16 u16OtpFun_2Ch = HalVifReadRegWithBankAddr(0x101F58) & 0x800;

    VIFLOG(VIF_LOG_LV_INFO, "[%s] 2Eh 0x%x, 26h 0x%x, 2Fh 0x%x, 2Ch 0x%x\n", __FUNCTION__, u16OtpFun_2Eh, u16OtpFun_26h,
           u16OtpFun_2Fh, u16OtpFun_2Ch);

    if (u16OtpFun_2Eh == 0x0)
    {
        bSupport = TRUE;
    }
    else if (u16OtpFun_2Eh == 0x3)
    {
        if (u16OtpFun_2Fh == 0x0 || u16OtpFun_2Fh == 0x3)
        {
            bSupport = TRUE;
        }
        else if (u16OtpFun_2Ch)
        {
            bSupport = (nVifPort != 1) ? TRUE : FALSE;
        }
        else
        {
            bSupport = TRUE;
        }
    }
    else
    {
        if (u16OtpFun_26h)
            bSupport = (nVifPort != 1) ? TRUE : FALSE;
        else
            bSupport = TRUE;
    }

    return bSupport;
}
