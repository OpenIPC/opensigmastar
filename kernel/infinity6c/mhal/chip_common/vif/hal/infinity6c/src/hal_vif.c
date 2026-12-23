#include "cam_os_wrapper.h"
#include "../../../../ispscl/ispscl_isrcb/drv/pub/drv_ispscl_isrcb.h"
#include "../pub/vif_datatype.h"
#include "../pub/hal_vif_reg.h"
#include "../inc/arch/infinity6c_reg_isp1.h"
#include "../inc/arch/infinity6c_reg_isp_vif.h"
#include "../inc/arch/infinity6c_reg_padgpio.h"
#include "../inc/arch/infinity6c_reg_padtop.h"
#include "../inc/arch/infinity6c_reg_CLKGEN.h"
#include "../inc/arch/infinity6c_reg_block.h"
#include "../../../drv/inc/vif_common.h"

#include "mdrv_gpio_io.h"

#define VIF_MCLK_37P125M 37125

extern u32 g_u32VifPadMode;
s32 DrvVifGetPipeByPhyChn(u32 u32PhyChn, u32 *u32VifPipe);

void HalVifSetHandle(VifHandleId_e nHandleId, uintptr_t nHandle);
inline uintptr_t HalVifGetHandle(VifHandleId_e nHandleId);
u32 HalVifGetHandleSize(VifHandleId_e nHandleId);
u32 HalVifGetHandleBasePa(VifHandleId_e nHandleId);
void HalVifSetVifSnrPadMode(u8 nModeId, u8 nMode);
inline u8 HalVifGetVifSnrPadMode(u8 nModeId);
u8 HalVifGetDualSnrBind(u32 *SnrPad0, u32 *SnrPad1);
u8 HalVifGetDualSnrConfig(VifDualSnrPWMConfig_e nConfig);
void HalVifSetVifSnrMclkMode(u32 nSNRPadID, u8 nMode);
inline void HalVifSetVifSnrPdnMode(u32 nSNRPadID, u8 nMode);
inline void HalVifSetVifSnrRstMode(u32 nSNRPadID, u8 nMode);
void HalVifSetVifSnrPclkMode(u32 nSNRPadID, u8 nMode);
void HalVifSetMclkSupport(u32 nSNRPadID, u32 nMclk, u8 nSupport);
inline s32 HalVifGetMclkSupport(u32 nSNRPadID, u32 nMclk);
inline s32 HalVifChnId2PhyChn(u32 nChnID, u32 *nPhyChn);
s32 HalVifPhyChn2ChnId(u32 nPhyChn, u32 *nChnID);
inline s32 HalVifChnID2DevId(u32 nChnID, u32 *nDevID);
s32 HalVifDevId2ChnId(u32 nVifDev, u32 *nVifChn);
s32 HalVifDevId2GroupId(u32 nVifDev, u32 *nVifGroup);
s32 HalVifGetAfifoIDByDevID(u32 nVifDev, u32 *nFifo);
s32 HalVifGroupId2DevId(u32 nVifGroup, u32 *nVifDev);
s32 HalVifGetChnBySnrPadId(u32 nSNRPadID, u32 *nPhyChn);
s32 HalVifGetDevIdBySnrPadId(u32 nSNRPadID, u32 *DevID);
s32 HalVifGetSnrPadIdByGroupId(u32 group, u32 *nSNRPadID);
s32 HalVifGetPipePort2IsrCbId(u32 nPipeID, u32 nPortID, VifIsrType_e IsrType, u32 *IsrcbID);
s32 HalVifSetChnBaseAddr(VifChannel_e nPhyChn);
inline void HalVifSetParallelPad(u32 nSNRPadID, u32 nMode);
inline void HalVifSetMipiPad(u32 nGroup, u32 nMode);
void HalVifSetBt656Pad(u32 nSNRPadID, u32 nMode);
inline void HalVifSetVifSnrCtrlMode(u32 nGroup, u32 nMode);
void HalVifSensorSwReset(VifChannel_e nPhyChn, VifOnOff_e OnOff);
void HalVifIfStatusReset(VifChannel_e nPhyChn, VifOnOff_e OnOff);
void HalVifSensorReset(VifChannel_e nPhyChn, u32 eBusType, VifOnOff_e OnOff);
void HalVifSensorPowerDown(VifChannel_e nPhyChn, u32 eBusType, VifOnOff_e OnOff);
s32 HalVifDataIeConfig(u32 group, u32 nValue);
void HalVifSensorChannelEnable(VifChannel_e nPhyChn, VifOnOff_e OnOff);
VifChannel_e HalVifGetRealTimePipeSourceInfo(u32 nVifPipe);
VifOnOff_e HalVifSensorMask(VifChannel_e nPhyChn, VifOnOff_e OnOff);
u32 HalVifGetSensorMask(VifChannel_e nPhyChn);
void HalVifSensorMaskSel(VifChannel_e nPhyChn, u8 u8Mode);
u32 HalVifGetSensorMaskStatus(VifChannel_e nPhyChn);
void HalVifSensorBitSwap(VifChannel_e nPhyChn, VifOnOff_e OnOff);
void HalVifSensorHsyncPolarity(VifChannel_e nPhyChn, VifSensorPolarity_e polarity);
void HalVifSensorVsyncPolarity(VifChannel_e nPhyChn, VifSensorPolarity_e polarity);
void HalVifSensorHsyncPolarityBt656(VifChannel_e nPhyChn, VifSensorPolarity_e polarity);
void HalVifSensorVsyncPolarityBt656(VifChannel_e nPhyChn, VifSensorPolarity_e polarity);
void HalVifSensorFormatGroup(VifChannel_e nPhyChn, VifSensorPixelBitShift_e ePixelBitShift, VifSensorBitMode_e mode, VifSensorFormat_e format);
void HalVifSelectSource(VifChannel_e nPhyChn, VifChannelSource_e src);
void HalVifSensorRgbIn(VifChannel_e nPhyChn, VifSensorInputFormat_e format);
void HalVifSensorYc16Bit(VifChannel_e nPhyChn, VifSensorYcInputFormat_e format);
void HalVifSensorHsDly(VifChannel_e nPhyChn, VifSensorHsDelay_e delay);
u8 HalVifBt656Field(VifChannel_e nPhyChn);
void HalVifItuTdmIrqMask(VifChannel_e nPhyChn, u16 mask);
void HalVifItuTdmIrqUnMask(VifChannel_e nPhyChn, u16 mask);
u16 HalVifItuTdmIrqMaskGet(VifChannel_e nPhyChn);
void HalVifItuTdmIrqForce(VifChannel_e nPhyChn, u32 mask);
void HalVifItuTdmIrqClr(VifChannel_e nPhyChn, u32 mask);
u32 HalVifItuTdmIrqFinalStatus(VifChannel_e nPhyChn);
u32 HalVifItuTdmIrqRawStatus(VifChannel_e nPhyChn);
void HalVifCrop(VifChannel_e nPhyChn, u32 x, u32 y, u32 width, u32 height);
void HalVifCropEnable(VifChannel_e nPhyChn, VifOnOff_e OnOff);
void HalVifVif2IspLineCnt0(VifChannel_e nPhyChn, u32 LineCnt);
void HalVifVif2IspLineCnt1(VifChannel_e nPhyChn, u32 LineCnt);
void HalVifLiCh(VifChannel_e nPhyChn, VifOnOff_e OnOff);
void HalVifLiModeEn(VifChannel_e nPhyChn, VifOnOff_e OnOff);
void HalVifPatTgenEn(VifChannel_e nPhyChn, VifOnOff_e OnOff);
void HalVifPatDgenEn(VifChannel_e nPhyChn, VifOnOff_e OnOff);
void HalVifPatSensorArray(VifChannel_e nPhyChn, VifBayerMode_e bayer);
void HalVifPatDeRate(VifChannel_e nPhyChn, int rate);
void HalVifPatImgWidthM1(VifChannel_e nPhyChn, u32 width);
void HalVifPatImgHeightM1(VifChannel_e nPhyChn, u32 height);
void HalVifPatVsLine(VifChannel_e nPhyChn, u32 line);
void HalVifPatHsPxl(VifChannel_e nPhyChn, u32 pixel);
void HalVifPatHblank(VifChannel_e nPhyChn, u32 blankTime);
void HalVifPatVblank(VifChannel_e nPhyChn, u32 blankTime);
void HalVifPatBlkWidthM1(VifChannel_e nPhyChn, u32 width);
void HalVifPatBlkHeightM1(VifChannel_e nPhyChn, u32 height);
void HalVifPatColorInitIdx(VifChannel_e nPhyChn, u32 colorBarIndex);
void HalVifPatColorPercent(VifChannel_e nPhyChn, u32 colorPercent);
void HalVifPatFrmChgRate(VifChannel_e nPhyChn, u32 changeRate);
void HalVifPatFrmChgX(VifChannel_e nPhyChn, u32 shiftPixel);
void HalVifPatFrmChgY(VifChannel_e nPhyChn, u32 shiftPixel);
void HalVifPatTestYcSwap(VifChannel_e nPhyChn, u32 swap);
void HalVifPatDgen4PMode(VifChannel_e nPhyChn, u32 nEnable);
void HalVifBt656InputSelect(VifChannel_e nPhyChn, u32 bt656_input_sel);
void HalVifBt656ChannelDetectEnable(VifChannel_e nPhyChn, VifOnOff_e bt656ch_det_en);
void HalVifBt656VsDelay(VifChannel_e nPhyChn, VifBt656VsyncDelay_e bt656_vs_delay);
void HalVifBt656HorizontalCropSize(VifChannel_e nPhyChn, u32 bt656_horizontal_crop_size);
void HalVifSetPclkSource(VifChannel_e nPhyChn, VifPclk_e eClk, u8 inverse, u8 gating);
void HalVifBt656PclkSrc(u32 group);
void HalVifParallelPclkSrc(u32 nGroup, u32 nChn);
s32 HalVifConvertMclk(u32 nMclk, u32 *eMclk);
void HalVifSetMclk(u32 nSNRPadID, u32 eBusType, u8 nGating, u32 nMclk);
s32 HalVifQueryMclk(u32 nSNRPadID, u32 nMclk);
void HalVifGetVifInfo(VifChannel_e nPhyChn, VifInfo_t *info);
s32 HalVifSetIoPad(u32 nSNRPadID, u32 eBusType, u32 nPara);
void HalVifMaskFifoVsync(u32 u32AFifo, VifOnOff_e OnOff);
int HalVifShowInfo(VifChannel_e nPhyChn, char *sBuf, unsigned int nStrLen);
int HalVifGetInfo(VifChannel_e nPhyChn, HalVifInfo_t *pInfo);
void HalVifItuSetPadEnable(u32 group, VifOnOff_e OnOff);
void HalVifItuTdmEnable(u32 group, VifOnOff_e OnOff);
void HalVifItuTdmConfig(u32 group, VifBt656ChannelMode_e nVcMode, VifBt656ClkEdge_e edge_mode);
void HalVifItuTdmYcOutSwap(VifChannel_e nPhyChn, u32 enable);
void HalVifItuTdmYcInSwap(VifChannel_e nPhyChn, u32 enable);
int HalVifItuTdmGetYcOutSwap(VifChannel_e nPhyChn);
void HalVifFifoMerge(u32 u32DevGroup, u32 u32MergeEn);
void HalVifFifoMuxSelect(u32 nVifChn, u32 u32AFFO, u32 u32VCEn);
u32 HalVif_GetFifoVifSel(u32 u32AFFO);
u32 HalVif_DevGetFifoMergeStatus(u32 AFifoID);
void HalVifFifoVcEnable(u32 u32DevGroup, u32 u32VCEn);
void HalVifVcMux2PipeSelectMask(VifChannel_e nPhyChn, u32 u32Pipe, VifOnOff_e OnOff, VifAFifoType_e eAFifoType);
void HalVifFrameMask(VifChannel_e nPhyChn, VifFrameRate_e u32Chnfps);
s32 HalVifCheckPortWorkMode(u32 nVifPipe, u32 nVifPort, u32 nWorkMode);
void HalVifItuTdmUvSwap(VifChannel_e nPhyChn, u32 enable);
void HalVifPatFdEn(VifChannel_e nPhyChn, VifOnOff_e OnOff);
void HalVifPatternGenPclkSrc(u32 group);
void HalVifClearSwWdmaDoneStatus(u32 u32Pipe);
u32 HalVifGetSwWdmaDoneStatus(u32 u32Pipe);

u32 *g_au32VifReg[12];

VifHandle_t g_astVifHandle[] = {
    [E_VIF_HANDLE_VIF_C0] = {0, 0x1F261000, 0x600},
    [E_VIF_HANDLE_ISP0] = {0, 0x1F260400, 0x200},
    [E_VIF_HANDLE_ISP1] = {0, 0x1F260600, 0x200},
    [E_VIF_HANDLE_PADGPIO] = {0, 0x1F207C00, 0x200},
    [E_VIF_HANDLE_PADTOP] = {0, 0x1F207800, 0x200},
    [E_VIF_HANDLE_ISPCLKGEN] = {0, 0x1F227400, 0x200},
    [E_VIF_HANDLE_CLKGEN] = {0, 0x1F207000, 0x200},
    [E_VIF_HANDLE_CLKGEN2] = {0, 0x1F207E00, 0x200},
    [E_VIF_HANDLE_RIUBASE] = {0, 0x1F000000, 0x400000},
    [E_VIF_HANDLE_CHIPTOP] = {0, 0x1F203C00, 0x200},
    [E_VIF_HANDLE_ISP_XVR] = {0, 0x1F261800, 0x200},
};

VifPadConfig_t g_astVifSnrPadMode[] = {
    {0, "vif_sr0_mipi_mode"},
    {0, "vif_sr0_mipi_ctrl_mode"},
    {0, "vif_sr0_mipi_rst_mode"},
    {0, "vif_sr0_mipi_pdn_mode"},
    {0, "vif_sr0_mipi_mclk_mode"},
    {0, "vif_sr1_par_mode"},
    {0, "vif_sr1_par_ctrl_mode"},
    {0, "vif_sr1_par_rst_mode"},
    {0, "vif_sr1_par_pdn_mode"},
    {0, "vif_sr1_par_mclk_mode"},
    {0, "vif_sr1_bt656_mode"},
    {0, "vif_sr1_bt656_ctrl_mode"},
    {0, "vif_sr1_bt656_rst_mode"},
    {0, "vif_sr1_bt656_pdn_mode"},
    {0, "vif_sr1_bt656_mclk_mode"},
    {0, "vif_sr2_mipi_mode"},
    {0, "vif_sr2_mipi_ctrl_mode"},
    {0, "vif_sr2_mipi_rst_mode"},
    {0, "vif_sr2_mipi_pdn_mode"},
    {0, "vif_sr2_mipi_mclk_mode"},
};

u32 g_au32VifDaulSNRBindSelect[2];

DualSNR_PWMConfig_t g_asDualSnrPWMConfig[] = {
    {0, "vif_ds_rt_pwm_sync"},
    {0, "vif_ds_rt_pwm_pin"},
    {0, "vif_ds_rt_pwm_sr0_pol"},
    {0, "vif_ds_rt_pwm_sr1_pol"},
    {0, "vif_ds_rt_pwm_cycle"},
};

u8 g_au8VifMclkSupport37125[3];

u32 g_au32SnrGpioPuse[1];

void HalVifSetHandle(VifHandleId_e nHandleId, uintptr_t nHandle)
{
    g_astVifHandle[nHandleId].nHandle = nHandle;
}

inline uintptr_t HalVifGetHandle(VifHandleId_e nHandleId)
{
    return g_astVifHandle[nHandleId].nHandle;
}

u32 HalVifGetHandleSize(VifHandleId_e nHandleId)
{
    return g_astVifHandle[nHandleId].nSize;
}

u32 HalVifGetHandleBasePa(VifHandleId_e nHandleId)
{
    return g_astVifHandle[nHandleId].nBasePA;
}

void HalVifSetVifSnrPadMode(u8 nModeId, u8 nMode)
{
    g_astVifSnrPadMode[nModeId].nPadConfigMode = nMode;
}

inline u8 HalVifGetVifSnrPadMode(u8 nModeId)
{
    return g_astVifSnrPadMode[nModeId].nPadConfigMode;
}

u8 HalVifGetDualSnrBind(u32 *SnrPad0, u32 *SnrPad1)
{
    *SnrPad0 = g_au32VifDaulSNRBindSelect[0];
    *SnrPad1 = g_au32VifDaulSNRBindSelect[1];

    return 0;
}

u8 HalVifGetDualSnrConfig(VifDualSnrPWMConfig_e nConfig)
{
    return g_asDualSnrPWMConfig[nConfig].nDualSNR_PWMConfig;
}

void HalVifSetVifSnrMclkMode(u32 nSNRPadID, u8 nMode)
{
    volatile infinity6c_reg_padtop *pstPadTopHandle = (volatile infinity6c_reg_padtop *)g_astVifHandle[E_VIF_HANDLE_PADTOP].nHandle;

    switch (nSNRPadID)
    {
        case 0:
            if (pstPadTopHandle->reg_sr0_mipi_mode == 3 || pstPadTopHandle->reg_sr0_mipi_mode == 0)
            {
                pstPadTopHandle->reg_sr01_mclk_mode = 1;
            }
            else
            {
                pstPadTopHandle->reg_sr00_mclk_mode = nMode;
            }
            break;
        case 1:
            pstPadTopHandle->reg_sr10_mclk_mode = nMode;
            break;
        case 2:
            pstPadTopHandle->reg_sr00_mclk_mode = nMode;
            break;
        default:
            break;
    }
}

inline void HalVifSetVifSnrPdnMode(u32 nSNRPadID, u8 nMode)
{
    volatile infinity6c_reg_padtop *pstPadTopHandle = (volatile infinity6c_reg_padtop *)g_astVifHandle[E_VIF_HANDLE_PADTOP].nHandle;

    switch (nSNRPadID)
    {
        case 0:
            pstPadTopHandle->reg_sr00_pdn_mode = nMode;
            break;
        case 1:
            pstPadTopHandle->reg_sr10_pdn_mode = nMode;
            break;
        case 2:
            pstPadTopHandle->reg_sr01_pdn_mode = nMode;
            break;
        default:
            break;
    }
}

inline void HalVifSetVifSnrRstMode(u32 nSNRPadID, u8 nMode)
{
    volatile infinity6c_reg_padtop *pstPadTopHandle = (volatile infinity6c_reg_padtop *)g_astVifHandle[E_VIF_HANDLE_PADTOP].nHandle;

    switch (nSNRPadID)
    {
        case 0:
            if (pstPadTopHandle->reg_sr0_mipi_mode == 3 || pstPadTopHandle->reg_sr0_mipi_mode == 0)
            {
                pstPadTopHandle->reg_sr01_rst_mode = 1;
            }
            else
            {
                pstPadTopHandle->reg_sr00_rst_mode = nMode;
            }
            break;
        case 1:
            pstPadTopHandle->reg_sr10_rst_mode = nMode;
            break;
        case 2:
            pstPadTopHandle->reg_sr00_rst_mode = nMode;
            break;
        default:
            break;
    }
}

void HalVifSetVifSnrPclkMode(u32 nSNRPadID, u8 nMode)
{
    volatile infinity6c_reg_padtop *pstPadTopHandle = (volatile infinity6c_reg_padtop *)g_astVifHandle[E_VIF_HANDLE_PADTOP].nHandle;

    switch (nSNRPadID)
    {
        case 0:
            pstPadTopHandle->reg_sr0_pclk_mode = nMode;
            break;
        case 1:
            pstPadTopHandle->reg_sr0_pclk_mode = nMode;
            break;
        case 2:
            pstPadTopHandle->reg_sr0_pclk_mode = nMode;
            break;
        default:
            break;
    }
}

void HalVifSetMclkSupport(u32 nSNRPadID, u32 nMclk, u8 nSupport)
{
    if (nMclk == VIF_MCLK_37P125M)
    {
        g_au8VifMclkSupport37125[nSNRPadID] = nSupport;
    }
}

inline s32 HalVifGetMclkSupport(u32 nSNRPadID, u32 nMclk)
{
    if (nMclk == VIF_MCLK_37P125M)
    {
        return g_au8VifMclkSupport37125[nSNRPadID] ? 0 : -1;
    }

    return -1;
}

inline s32 HalVifChnId2PhyChn(u32 nChnID, u32 *nPhyChn)
{
    if (nChnID > E_VIF_CHANNEL_NUM)
    {
        return -1;
    }

    *nPhyChn = nChnID;

    return 0;
}

s32 HalVifPhyChn2ChnId(u32 nPhyChn, u32 *nChnID)
{
    if (nPhyChn > E_VIF_CHANNEL_NUM)
    {
        return -1;
    }

    *nChnID = nPhyChn;

    return 0;
}

inline s32 HalVifChnID2DevId(u32 nChnID, u32 *nDevID)
{
    if (nChnID >= E_VIF_CHANNEL_NUM)
    {
        return -1;
    }

    *nDevID = nChnID;

    return 0;
}

s32 HalVifDevId2ChnId(u32 nVifDev, u32 *nVifChn)
{
    if (nVifDev >= E_VIF_CHANNEL_NUM)
    {
        return -1;
    }

    *nVifChn = nVifDev;

    return 0;
}

s32 HalVifDevId2GroupId(u32 nVifDev, u32 *nVifGroup)
{
    if (nVifDev >= E_VIF_CHANNEL_NUM)
    {
        return -1;
    }

    *nVifGroup = nVifDev / 4;

    return 0;
}
EXPORT_SYMBOL(HalVifDevId2GroupId);

s32 HalVifGetAfifoIDByDevID(u32 nVifDev, u32 *nFifo)
{
    if (nVifDev >= E_VIF_CHANNEL_NUM)
    {
        return -1;
    }

    if (nVifDev < 4)
    {
        *nFifo = 0;
    }
    else if (nVifDev < 8)
    {
        *nFifo = 1;
    }
    else
    {
        *nFifo = 2;
    }

    return 0;
}

s32 HalVifGroupId2DevId(u32 nVifGroup, u32 *nVifDev)
{
    if (nVifGroup >= 3)
    {
        return -1;
    }

    *nVifDev = nVifGroup * 4;

    return 0;
}

s32 HalVifGetChnBySnrPadId(u32 nSNRPadID, u32 *nPhyChn)
{
    switch (nSNRPadID)
    {
        case 0:
            *nPhyChn = E_VIF_CHANNEL_0;
            break;
        case 1:
            *nPhyChn = E_VIF_CHANNEL_8;
            break;
        case 2:
            *nPhyChn = E_VIF_CHANNEL_4;
            break;
        default:
            return -1;
    }

    return 0;
}

s32 HalVifGetDevIdBySnrPadId(u32 nSNRPadID, u32 *DevID)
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
        default:
            return -1;
    }

    return 0;
}

s32 HalVifGetSnrPadIdByGroupId(u32 group, u32 *nSNRPadID)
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
        default:
            return -1;
    }

    return 0;
}

s32 HalVifGetPipePort2IsrCbId(u32 nPipeID, u32 nPortID, VifIsrType_e IsrType, u32 *IsrcbID)
{
    if (nPortID == 1)
    {
        return -1;
    }

    switch (IsrType)
    {
        case E_VIF_ISR_WDMA_DONE:
            switch (nPipeID)
            {
                case 0:
                    *IsrcbID = eISRCB_ID_ISPSCL_WDMA0_DONE;
                    break;
                case 1:
                    *IsrcbID = eISRCB_ID_ISPSCL_WDMA1_DONE;
                    break;
                case 2:
                    *IsrcbID = eISRCB_ID_ISPSCL_WDMA2_DONE;
                    break;
                case 3:
                    *IsrcbID = eISRCB_ID_ISPSCL_WDMA3_DONE;
                    break;
                default:
                    return -1;
            }
            break;
        case E_VIF_ISR_WDMA_LINECNT0:
            switch (nPipeID)
            {
                case 0:
                    *IsrcbID = eISRCB_ID_ISPSCL_WDMA0_HIT_LINE_CNT;
                    break;
                case 1:
                    *IsrcbID = eISRCB_ID_ISPSCL_WDMA1_HIT_LINE_CNT;
                    break;
                case 2:
                    *IsrcbID = eISRCB_ID_ISPSCL_WDMA2_HIT_LINE_CNT;
                    break;
                case 3:
                    *IsrcbID = eISRCB_ID_ISPSCL_WDMA3_HIT_LINE_CNT;
                    break;
                default:
                    return -1;
            }
            break;
        case E_VIF_ISR_WDMA_FRAME_START:
            switch (nPipeID)
            {
                case 0:
                    *IsrcbID = eISRCB_ID_ISPSCL_WDMA0_FRAME_START;
                    break;
                case 1:
                    *IsrcbID = eISRCB_ID_ISPSCL_WDMA1_FRAME_START;
                    break;
                case 2:
                    *IsrcbID = eISRCB_ID_ISPSCL_WDMA2_FRAME_START;
                    break;
                case 3:
                    *IsrcbID = eISRCB_ID_ISPSCL_WDMA3_FRAME_START;
                    break;
                default:
                    return -1;
            }
            break;
        default:
            break;
    }

    return 0;
}

s32 HalVifSetChnBaseAddr(VifChannel_e nPhyChn)
{
    switch (nPhyChn)
    {
        case E_VIF_CHANNEL_0 ... E_VIF_CHANNEL_3:
            g_au32VifReg[nPhyChn] = (u32 *)g_astVifHandle[E_VIF_HANDLE_VIF_C0].nHandle;
            break;
        case E_VIF_CHANNEL_4 ... E_VIF_CHANNEL_7:
            g_au32VifReg[nPhyChn] = (u32 *)(g_astVifHandle[E_VIF_HANDLE_VIF_C0].nHandle + 0x200);
            break;
        case E_VIF_CHANNEL_8 ... E_VIF_CHANNEL_11:
            g_au32VifReg[nPhyChn] = (u32 *)(g_astVifHandle[E_VIF_HANDLE_VIF_C0].nHandle + 0x400);
            break;
        default:
            return -2;
    }

    return 0;
}

inline void HalVifSetParallelPad(u32 nSNRPadID, u32 nMode)
{
    volatile infinity6c_reg_padtop *pstPadTopHandle = (volatile infinity6c_reg_padtop *)g_astVifHandle[E_VIF_HANDLE_PADTOP].nHandle;

    if (nSNRPadID == 1)
    {
        pstPadTopHandle->reg_sr0_mode = nMode;
    }
}

inline void HalVifSetMipiPad(u32 nGroup, u32 nMode)
{
    volatile infinity6c_reg_padtop *pstPadTopHandle = (volatile infinity6c_reg_padtop *)g_astVifHandle[E_VIF_HANDLE_PADTOP].nHandle;

    switch (nGroup)
    {
        case 0:
        case 2:
            pstPadTopHandle->reg_sr0_mipi_mode = nMode;
            break;
        default:
            break;
    }
}

void HalVifSetBt656Pad(u32 nSNRPadID, u32 nMode)
{
    volatile infinity6c_reg_padtop *pstPadTopHandle = (volatile infinity6c_reg_padtop *)g_astVifHandle[E_VIF_HANDLE_PADTOP].nHandle;
    volatile infinity6c_reg_block *pstPclkHandle = (volatile infinity6c_reg_block *)g_astVifHandle[E_VIF_HANDLE_ISPCLKGEN].nHandle;

    if (nSNRPadID == 1)
    {
        pstPclkHandle->reg_ckg_snr2 = 0x80;
        pstPadTopHandle->reg_sr0_bt656_mode = nMode;
        pstPadTopHandle->reg_sr0_bt1120_mode = 0;
    }

    pstPadTopHandle->reg_mipi_rx0_gpio_en = 0xFFFF;
    pstPadTopHandle->reg_mipi_rx1_gpio_en = 0xFFFF;
    pstPadTopHandle->reg_mipi_rx2_gpio_en = 0xFFFF;
    pstPadTopHandle->reg_mipi_rx3_gpio_en = 0xFFFF;
    pstPadTopHandle->reg_mipi_tx_gpio_en = 0xFFFF;
}

inline void HalVifSetVifSnrCtrlMode(u32 nGroup, u32 nMode)
{
}

void HalVifSensorSwReset(VifChannel_e nPhyChn, VifOnOff_e OnOff)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_sensor_sw_rstz = OnOff;
    }
}

void HalVifIfStatusReset(VifChannel_e nPhyChn, VifOnOff_e OnOff)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_if_state_rst = OnOff;
    }
}

void HalVifSensorReset(VifChannel_e nPhyChn, u32 eBusType, VifOnOff_e OnOff)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[0];
    volatile infinity6c_reg_isp_vif *reg1 = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[4];
    volatile infinity6c_reg_padtop *pstPadTopHandle = (volatile infinity6c_reg_padtop *)g_astVifHandle[E_VIF_HANDLE_PADTOP].nHandle;

    if (pstPadTopHandle->reg_sr0_mode == 0
        && (pstPadTopHandle->reg_sr0_mipi_mode == 3 || pstPadTopHandle->reg_sr0_mipi_mode == 0))
    {
        if (nPhyChn == E_VIF_CHANNEL_0)
        {
            reg1->reg_vif_ch0_sensor_rst = OnOff;
        }
        else if (nPhyChn == E_VIF_CHANNEL_4)
        {
            reg->reg_vif_ch0_sensor_rst = OnOff;
        }
    }
    else
    {
        reg->reg_vif_ch0_sensor_rst = OnOff;
    }
}

void HalVifSensorPowerDown(VifChannel_e nPhyChn, u32 eBusType, VifOnOff_e OnOff)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[0];
    volatile infinity6c_reg_padtop *pstPadTopHandle = (volatile infinity6c_reg_padtop *)g_astVifHandle[E_VIF_HANDLE_PADTOP].nHandle;

    if (pstPadTopHandle->reg_sr0_mode == 0)
    {
        if (pstPadTopHandle->reg_sr0_mipi_mode == 1 || pstPadTopHandle->reg_sr0_mipi_mode == 2)
        {
            if (pstPadTopHandle->reg_sr00_pdn_mode == 0)
            {
                camdriver_gpio_request(NULL, 0x4B);
                camdriver_gpio_direction_output(NULL, 0x4B, OnOff);
            }
            else
            {
                reg->reg_vif_ch0_sensor_pwrdn = OnOff;
            }
        }
    }
    else
    {
        reg->reg_vif_ch0_sensor_pwrdn = OnOff;
    }
}

s32 HalVifDataIeConfig(u32 group, u32 nValue)
{
    volatile infinity6c_reg_padtop *pstPadTopHandle = (volatile infinity6c_reg_padtop *)g_astVifHandle[E_VIF_HANDLE_PADTOP].nHandle;
    volatile infinity6c_reg_padgpio *pPadGpioHnd = (volatile infinity6c_reg_padgpio *)g_astVifHandle[E_VIF_HANDLE_PADGPIO].nHandle;

    switch (group)
    {
        case 0:
            if (pstPadTopHandle->reg_sr0_mipi_mode == 0)
            {
                pPadGpioHnd->reg_gpio_en_67 = 1;
                pPadGpioHnd->reg_gpio_pd_67 = nValue;
                pPadGpioHnd->reg_gpio_pe_67 = nValue;
                pPadGpioHnd->reg_gpio_ie_67 = nValue;
                pPadGpioHnd->reg_gpio_en_68 = 1;
                pPadGpioHnd->reg_gpio_pd_68 = nValue;
                pPadGpioHnd->reg_gpio_pe_68 = nValue;
                pPadGpioHnd->reg_gpio_ie_68 = nValue;
                pPadGpioHnd->reg_gpio_en_69 = 1;
                pPadGpioHnd->reg_gpio_pd_69 = nValue;
                pPadGpioHnd->reg_gpio_pe_69 = nValue;
                pPadGpioHnd->reg_gpio_ie_69 = nValue;
                pPadGpioHnd->reg_gpio_en_70 = 1;
                pPadGpioHnd->reg_gpio_pd_70 = nValue;
                pPadGpioHnd->reg_gpio_pe_70 = nValue;
                pPadGpioHnd->reg_gpio_ie_70 = nValue;
                pPadGpioHnd->reg_gpio_en_71 = 1;
                pPadGpioHnd->reg_gpio_pd_71 = nValue;
                pPadGpioHnd->reg_gpio_pe_71 = nValue;
                pPadGpioHnd->reg_gpio_ie_71 = nValue;
                pPadGpioHnd->reg_gpio_en_72 = 1;
                pPadGpioHnd->reg_gpio_pd_72 = nValue;
                pPadGpioHnd->reg_gpio_pe_72 = nValue;
                pPadGpioHnd->reg_gpio_ie_72 = nValue;
                pPadGpioHnd->reg_gpio_en_72 = 1;
                pPadGpioHnd->reg_gpio_pd_72 = nValue;
                pPadGpioHnd->reg_gpio_pe_72 = nValue;
                pPadGpioHnd->reg_gpio_ie_72 = nValue;
                pPadGpioHnd->reg_gpio_en_73 = 1;
                pPadGpioHnd->reg_gpio_pd_73 = nValue;
                pPadGpioHnd->reg_gpio_pe_73 = nValue;
                pPadGpioHnd->reg_gpio_ie_73 = nValue;
                pPadGpioHnd->reg_gpio_en_74 = 1;
                pPadGpioHnd->reg_gpio_pd_74 = nValue;
                pPadGpioHnd->reg_gpio_pe_74 = nValue;
                pPadGpioHnd->reg_gpio_ie_74 = nValue;
                pPadGpioHnd->reg_gpio_en_75 = 1;
                pPadGpioHnd->reg_gpio_pd_75 = nValue;
                pPadGpioHnd->reg_gpio_pe_75 = nValue;
                pPadGpioHnd->reg_gpio_ie_75 = nValue;
                pPadGpioHnd->reg_gpio_en_76 = 1;
                pPadGpioHnd->reg_gpio_pd_76 = nValue;
                pPadGpioHnd->reg_gpio_pe_76 = nValue;
                pPadGpioHnd->reg_gpio_ie_76 = nValue;
                pPadGpioHnd->reg_gpio_en_77 = 1;
                pPadGpioHnd->reg_gpio_pd_77 = nValue;
                pPadGpioHnd->reg_gpio_pe_77 = nValue;
                pPadGpioHnd->reg_gpio_ie_77 = nValue;
                pPadGpioHnd->reg_gpio_en_78 = 1;
                pPadGpioHnd->reg_gpio_pd_78 = nValue;
                pPadGpioHnd->reg_gpio_pe_78 = nValue;
                pPadGpioHnd->reg_gpio_ie_78 = nValue;
            }
            else if (pstPadTopHandle->reg_sr0_mipi_mode == 1)
            {
                pPadGpioHnd->reg_gpio_pe_68 = nValue;
                pPadGpioHnd->reg_gpio_ie_68 = nValue;
                pPadGpioHnd->reg_gpio_pe_69 = nValue;
                pPadGpioHnd->reg_gpio_ie_69 = nValue;
                pPadGpioHnd->reg_gpio_pe_70 = nValue;
                pPadGpioHnd->reg_gpio_ie_70 = nValue;
                pPadGpioHnd->reg_gpio_pe_71 = nValue;
                pPadGpioHnd->reg_gpio_ie_71 = nValue;
                pPadGpioHnd->reg_gpio_pe_72 = nValue;
                pPadGpioHnd->reg_gpio_ie_72 = nValue;
                pPadGpioHnd->reg_gpio_pe_73 = nValue;
                pPadGpioHnd->reg_gpio_ie_73 = nValue;
                pPadGpioHnd->reg_gpio_pe_74 = nValue;
                pPadGpioHnd->reg_gpio_ie_74 = nValue;
                pPadGpioHnd->reg_gpio_pe_75 = nValue;
                pPadGpioHnd->reg_gpio_ie_75 = nValue;
                pPadGpioHnd->reg_gpio_pe_76 = nValue;
                pPadGpioHnd->reg_gpio_ie_76 = nValue;
                pPadGpioHnd->reg_gpio_pe_77 = nValue;
                pPadGpioHnd->reg_gpio_ie_77 = nValue;
            }
            else if (pstPadTopHandle->reg_sr0_mipi_mode == 2)
            {
                pPadGpioHnd->reg_gpio_pe_69 = nValue;
                pPadGpioHnd->reg_gpio_ie_69 = nValue;
                pPadGpioHnd->reg_gpio_pe_70 = nValue;
                pPadGpioHnd->reg_gpio_ie_70 = nValue;
                pPadGpioHnd->reg_gpio_pe_71 = nValue;
                pPadGpioHnd->reg_gpio_ie_71 = nValue;
                pPadGpioHnd->reg_gpio_pe_72 = nValue;
                pPadGpioHnd->reg_gpio_ie_72 = nValue;
                pPadGpioHnd->reg_gpio_pe_73 = nValue;
                pPadGpioHnd->reg_gpio_ie_73 = nValue;
                pPadGpioHnd->reg_gpio_pe_74 = nValue;
                pPadGpioHnd->reg_gpio_ie_74 = nValue;
                pPadGpioHnd->reg_gpio_pe_75 = nValue;
                pPadGpioHnd->reg_gpio_ie_75 = nValue;
                pPadGpioHnd->reg_gpio_pe_76 = nValue;
                pPadGpioHnd->reg_gpio_ie_76 = nValue;
                pPadGpioHnd->reg_gpio_pe_77 = nValue;
                pPadGpioHnd->reg_gpio_ie_77 = nValue;
                pPadGpioHnd->reg_gpio_pe_78 = nValue;
                pPadGpioHnd->reg_gpio_ie_78 = nValue;
            }
            else if (pstPadTopHandle->reg_sr0_mipi_mode == 3)
            {
                pPadGpioHnd->reg_gpio_pe_67 = nValue;
                pPadGpioHnd->reg_gpio_ie_67 = nValue;
                pPadGpioHnd->reg_gpio_pe_68 = nValue;
                pPadGpioHnd->reg_gpio_ie_68 = nValue;
                pPadGpioHnd->reg_gpio_pe_69 = nValue;
                pPadGpioHnd->reg_gpio_ie_69 = nValue;
                pPadGpioHnd->reg_gpio_pe_70 = nValue;
                pPadGpioHnd->reg_gpio_ie_70 = nValue;
                pPadGpioHnd->reg_gpio_pe_71 = nValue;
                pPadGpioHnd->reg_gpio_ie_71 = nValue;
                pPadGpioHnd->reg_gpio_pe_72 = nValue;
                pPadGpioHnd->reg_gpio_ie_72 = nValue;
            }
            else if (pstPadTopHandle->reg_sr0_mipi_mode == 4)
            {
                pPadGpioHnd->reg_gpio_pe_73 = nValue;
                pPadGpioHnd->reg_gpio_ie_73 = nValue;
                pPadGpioHnd->reg_gpio_pe_74 = nValue;
                pPadGpioHnd->reg_gpio_ie_74 = nValue;
                pPadGpioHnd->reg_gpio_pe_75 = nValue;
                pPadGpioHnd->reg_gpio_ie_75 = nValue;
                pPadGpioHnd->reg_gpio_pe_76 = nValue;
                pPadGpioHnd->reg_gpio_ie_76 = nValue;
                pPadGpioHnd->reg_gpio_pe_77 = nValue;
                pPadGpioHnd->reg_gpio_ie_77 = nValue;
                pPadGpioHnd->reg_gpio_pe_78 = nValue;
                pPadGpioHnd->reg_gpio_ie_78 = nValue;
            }
            break;
        case 2:
            if (pstPadTopHandle->reg_sr0_mipi_mode == 0)
            {
                pPadGpioHnd->reg_gpio_en_67 = 1;
                pPadGpioHnd->reg_gpio_pd_67 = nValue;
                pPadGpioHnd->reg_gpio_pu_67 = nValue;
                pPadGpioHnd->reg_gpio_pe_67 = nValue;
                pPadGpioHnd->reg_gpio_ie_67 = nValue;
                pPadGpioHnd->reg_gpio_en_68 = 1;
                pPadGpioHnd->reg_gpio_pd_68 = nValue;
                pPadGpioHnd->reg_gpio_pu_68 = nValue;
                pPadGpioHnd->reg_gpio_pe_68 = nValue;
                pPadGpioHnd->reg_gpio_ie_68 = nValue;
                pPadGpioHnd->reg_gpio_en_69 = 1;
                pPadGpioHnd->reg_gpio_pd_69 = nValue;
                pPadGpioHnd->reg_gpio_pu_69 = nValue;
                pPadGpioHnd->reg_gpio_pe_69 = nValue;
                pPadGpioHnd->reg_gpio_ie_69 = nValue;
                pPadGpioHnd->reg_gpio_en_70 = 1;
                pPadGpioHnd->reg_gpio_pd_70 = nValue;
                pPadGpioHnd->reg_gpio_pu_70 = nValue;
                pPadGpioHnd->reg_gpio_pe_70 = nValue;
                pPadGpioHnd->reg_gpio_ie_70 = nValue;
                pPadGpioHnd->reg_gpio_en_71 = 1;
                pPadGpioHnd->reg_gpio_pd_71 = nValue;
                pPadGpioHnd->reg_gpio_pu_71 = nValue;
                pPadGpioHnd->reg_gpio_pe_71 = nValue;
                pPadGpioHnd->reg_gpio_ie_71 = nValue;
                pPadGpioHnd->reg_gpio_en_72 = 1;
                pPadGpioHnd->reg_gpio_pd_72 = nValue;
                pPadGpioHnd->reg_gpio_pe_72 = nValue;
                pPadGpioHnd->reg_gpio_ie_72 = nValue;
                pPadGpioHnd->reg_gpio_en_72 = 1;
                pPadGpioHnd->reg_gpio_pd_72 = nValue;
                pPadGpioHnd->reg_gpio_pu_72 = nValue;
                pPadGpioHnd->reg_gpio_pe_72 = nValue;
                pPadGpioHnd->reg_gpio_ie_72 = nValue;
                pPadGpioHnd->reg_gpio_en_73 = 1;
                pPadGpioHnd->reg_gpio_pd_73 = nValue;
                pPadGpioHnd->reg_gpio_pu_73 = nValue;
                pPadGpioHnd->reg_gpio_pe_73 = nValue;
                pPadGpioHnd->reg_gpio_ie_73 = nValue;
                pPadGpioHnd->reg_gpio_en_74 = 1;
                pPadGpioHnd->reg_gpio_pd_74 = nValue;
                pPadGpioHnd->reg_gpio_pu_74 = nValue;
                pPadGpioHnd->reg_gpio_pe_74 = nValue;
                pPadGpioHnd->reg_gpio_ie_74 = nValue;
                pPadGpioHnd->reg_gpio_en_75 = 1;
                pPadGpioHnd->reg_gpio_pd_75 = nValue;
                pPadGpioHnd->reg_gpio_pu_75 = nValue;
                pPadGpioHnd->reg_gpio_pe_75 = nValue;
                pPadGpioHnd->reg_gpio_ie_75 = nValue;
                pPadGpioHnd->reg_gpio_en_76 = 1;
                pPadGpioHnd->reg_gpio_pd_76 = nValue;
                pPadGpioHnd->reg_gpio_pu_76 = nValue;
                pPadGpioHnd->reg_gpio_pe_76 = nValue;
                pPadGpioHnd->reg_gpio_ie_76 = nValue;
                pPadGpioHnd->reg_gpio_en_77 = 1;
                pPadGpioHnd->reg_gpio_pd_77 = nValue;
                pPadGpioHnd->reg_gpio_pu_77 = nValue;
                pPadGpioHnd->reg_gpio_pe_77 = nValue;
                pPadGpioHnd->reg_gpio_ie_77 = nValue;
                pPadGpioHnd->reg_gpio_en_78 = 1;
                pPadGpioHnd->reg_gpio_pd_78 = nValue;
                pPadGpioHnd->reg_gpio_pu_78 = nValue;
                pPadGpioHnd->reg_gpio_pe_78 = nValue;
                pPadGpioHnd->reg_gpio_ie_78 = nValue;
            }
            else if (pstPadTopHandle->reg_sr0_mipi_mode == 3)
            {
                pPadGpioHnd->reg_gpio_pe_67 = nValue;
                pPadGpioHnd->reg_gpio_ie_67 = nValue;
                pPadGpioHnd->reg_gpio_pe_68 = nValue;
                pPadGpioHnd->reg_gpio_ie_68 = nValue;
                pPadGpioHnd->reg_gpio_pe_69 = nValue;
                pPadGpioHnd->reg_gpio_ie_69 = nValue;
                pPadGpioHnd->reg_gpio_pe_70 = nValue;
                pPadGpioHnd->reg_gpio_ie_70 = nValue;
                pPadGpioHnd->reg_gpio_pe_71 = nValue;
                pPadGpioHnd->reg_gpio_ie_71 = nValue;
                pPadGpioHnd->reg_gpio_pe_72 = nValue;
                pPadGpioHnd->reg_gpio_ie_72 = nValue;
            }
            else if (pstPadTopHandle->reg_sr0_mipi_mode == 4)
            {
                pPadGpioHnd->reg_gpio_pe_73 = nValue;
                pPadGpioHnd->reg_gpio_ie_73 = nValue;
                pPadGpioHnd->reg_gpio_pe_74 = nValue;
                pPadGpioHnd->reg_gpio_ie_74 = nValue;
                pPadGpioHnd->reg_gpio_pe_75 = nValue;
                pPadGpioHnd->reg_gpio_ie_75 = nValue;
                pPadGpioHnd->reg_gpio_pe_76 = nValue;
                pPadGpioHnd->reg_gpio_ie_76 = nValue;
                pPadGpioHnd->reg_gpio_pe_77 = nValue;
                pPadGpioHnd->reg_gpio_ie_77 = nValue;
                pPadGpioHnd->reg_gpio_pe_78 = nValue;
                pPadGpioHnd->reg_gpio_ie_78 = nValue;
            }
            break;
        default:
            break;
    }

    return 0;
}

void HalVifSensorChannelEnable(VifChannel_e nPhyChn, VifOnOff_e OnOff)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    reg->reg_vif_ch0_en = OnOff;
}

VifChannel_e HalVifGetRealTimePipeSourceInfo(u32 nVifPipe)
{
    volatile infinity6c_reg_isp1 *pstIsp1HandleC0 = (volatile infinity6c_reg_isp1 *)g_astVifHandle[E_VIF_HANDLE_ISP1].nHandle;

    if (pstIsp1HandleC0->reg_srcp0_aff_sel & 0x4)
    {
        return E_VIF_CHANNEL_0;
    }

    return (pstIsp1HandleC0->reg_srcp0_aff_sel & 0x3) * 4 + pstIsp1HandleC0->reg_srcp0_vc_sel;
}

VifOnOff_e HalVifSensorMask(VifChannel_e nPhyChn, VifOnOff_e OnOff)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];
    VifOnOff_e eCurVal;
    u32 nPipe;

    if (OnOff == E_VIF_ENABLE)
    {
        DrvVifGetPipeByPhyChn(nPhyChn, &nPipe);
    }

    switch (nPhyChn % 4)
    {
        case E_VIF_CHANNEL_1:
            eCurVal = reg->reg_vif_ch0_sensor_mask_vc1;
            reg->reg_vif_ch0_sensor_mask_vc1 = OnOff;
            break;
        case E_VIF_CHANNEL_2:
            eCurVal = reg->reg_vif_ch0_sensor_mask_vc2;
            reg->reg_vif_ch0_sensor_mask_vc2 = OnOff;
            break;
        case E_VIF_CHANNEL_3:
            eCurVal = reg->reg_vif_ch0_sensor_mask_vc3;
            reg->reg_vif_ch0_sensor_mask_vc3 = OnOff;
            break;
        default:
            eCurVal = reg->reg_vif_ch0_sensor_mask_vc0;
            reg->reg_vif_ch0_sensor_mask_vc0 = OnOff;
            break;
    }

    return eCurVal;
}

u32 HalVifGetSensorMask(VifChannel_e nPhyChn)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    switch (nPhyChn % 4)
    {
        case E_VIF_CHANNEL_1:
            return reg->reg_vif_ch0_sensor_mask_vc1;
        case E_VIF_CHANNEL_2:
            return reg->reg_vif_ch0_sensor_mask_vc2;
        case E_VIF_CHANNEL_3:
            return reg->reg_vif_ch0_sensor_mask_vc3;
        default:
            return reg->reg_vif_ch0_sensor_mask_vc0;
    }
}

void HalVifSensorMaskSel(VifChannel_e nPhyChn, u8 u8Mode)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    switch (nPhyChn % 4)
    {
        case E_VIF_CHANNEL_0:
            reg->reg_vif_ch0_sensor_mask_sel_vc0 = u8Mode;
            break;
        case E_VIF_CHANNEL_1:
            reg->reg_vif_ch0_sensor_mask_sel_vc1 = u8Mode;
            break;
        default:
            break;
    }
}

u32 HalVifGetSensorMaskStatus(VifChannel_e nPhyChn)
{
    volatile infinity6c_reg_isp_vif *reg;

    if (nPhyChn == 0x10)
    {
        return 1;
    }

    reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    switch (nPhyChn % 4)
    {
        case E_VIF_CHANNEL_0:
            return reg->reg_vif_ch0_sensor_mask_status_vc0;
        case E_VIF_CHANNEL_1:
            return reg->reg_vif_ch0_sensor_mask_status_vc1;
        default:
            return 1;
    }
}

void HalVifSensorBitSwap(VifChannel_e nPhyChn, VifOnOff_e OnOff)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_sensor_bit_swap = OnOff;
    }
}

void HalVifSensorHsyncPolarity(VifChannel_e nPhyChn, VifSensorPolarity_e polarity)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_sensor_hsync_polarity = 0;
        if (polarity == E_VIF_SENSOR_POLARITY_HIGH_ACTIVE)
        {
            reg->reg_vif_ch0_sensor_hs_dly = 1;
            reg->reg_vif_ch0_hsync_invert = 0;
        }
        else
        {
            reg->reg_vif_ch0_sensor_hs_dly = 0;
            reg->reg_vif_ch0_hsync_invert = 1;
        }
    }
}

void HalVifSensorVsyncPolarity(VifChannel_e nPhyChn, VifSensorPolarity_e polarity)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_sensor_vsync_polarity = 0;
        if (polarity == E_VIF_SENSOR_POLARITY_HIGH_ACTIVE)
        {
            reg->reg_vif_ch0_sensor_vs_dly = 3;
            reg->reg_vif_ch0_vsync_invert = 0;
        }
        else
        {
            reg->reg_vif_ch0_sensor_vs_dly = 0;
            reg->reg_vif_ch0_vsync_invert = 1;
        }
    }
}

void HalVifSensorHsyncPolarityBt656(VifChannel_e nPhyChn, VifSensorPolarity_e polarity)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_sensor_hsync_polarity = 1;
        reg->reg_vif_ch0_sensor_hs_dly = 1;
        reg->reg_vif_ch0_hsync_invert = 0;
    }
}

void HalVifSensorVsyncPolarityBt656(VifChannel_e nPhyChn, VifSensorPolarity_e polarity)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_sensor_vsync_polarity = 1;
        reg->reg_vif_ch0_sensor_vs_dly = 3;
        reg->reg_vif_ch0_vsync_invert = 0;
    }
}

void HalVifSensorFormatGroup(VifChannel_e nPhyChn, VifSensorPixelBitShift_e ePixelBitShift, VifSensorBitMode_e mode, VifSensorFormat_e format)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];
    u16 nDummy = reg->reg_vif_ch0_dummy1;

    reg->reg_vif_ch0_cfg_sel = 1;
    reg->reg_vif_ch0_cfg_addr = nPhyChn % 4;
    reg->reg_vif_ch0_cfg_wd = (reg->reg_vif_ch0_cfg_rd & 0xF00) | (ePixelBitShift & 0x3) | ((mode & 0x3) << 2) | ((format & 0x3) << 4);
    reg->reg_vif_ch0_cfg_we = 1;
    reg->reg_vif_ch0_dummy1 = nDummy;
    reg->reg_vif_ch0_dummy1 = nDummy;
    reg->reg_vif_ch0_dummy1 = nDummy;
}

void HalVifSelectSource(VifChannel_e nPhyChn, VifChannelSource_e src)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        if (src == E_VIF_CH_SRC_BT656)
        {
            reg->reg_vif_ch0_src_sel = E_VIF_CH_SRC_BT656_BT1120_ITU;
            reg->reg_vif_ch0_itu_tdm_bt1120_en = 0;
            reg->reg_vif_ch0_bt656_ext_mux0 = 0;
            reg->reg_vif_ch0_dummy = 0;
            reg->reg_vif_ch0_hsync_line_st = 0;
        }
        else
        {
            reg->reg_vif_ch0_src_sel = src;
            reg->reg_vif_ch0_itu_tdm_bt1120_en = 0;
        }
    }
}

void HalVifSensorRgbIn(VifChannel_e nPhyChn, VifSensorInputFormat_e format)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_sensor_rgb_in = format;
    }
}

void HalVifSensorYc16Bit(VifChannel_e nPhyChn, VifSensorYcInputFormat_e format)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_sensor_yc16bit = format;
    }
}

void HalVifSensorHsDly(VifChannel_e nPhyChn, VifSensorHsDelay_e delay)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_sensor_hs_dly = delay;
    }
}

u8 HalVifBt656Field(VifChannel_e nPhyChn)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        return reg->reg_vif_ch0_bt656_fd;
    }

    return 0;
}

void HalVifItuTdmIrqMask(VifChannel_e nPhyChn, u16 mask)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    reg->reg_vif_ch0_new_irq_mask_4 = 0xF;

    switch (nPhyChn % 4)
    {
        case E_VIF_CHANNEL_1:
            reg->reg_vif_ch0_new_irq_mask1 = mask | reg->reg_vif_ch0_new_irq_mask1;
            break;
        case E_VIF_CHANNEL_2:
            reg->reg_vif_ch0_new_irq_mask2 = mask | reg->reg_vif_ch0_new_irq_mask2;
            break;
        case E_VIF_CHANNEL_3:
            reg->reg_vif_ch0_new_irq_mask3 = mask | reg->reg_vif_ch0_new_irq_mask3;
            break;
        default:
            reg->reg_vif_ch0_new_irq_mask0 = mask | reg->reg_vif_ch0_new_irq_mask0;
            break;
    }
}

void HalVifItuTdmIrqUnMask(VifChannel_e nPhyChn, u16 mask)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    switch (nPhyChn % 4)
    {
        case E_VIF_CHANNEL_1:
            reg->reg_vif_ch0_new_irq_mask1 = ~mask & reg->reg_vif_ch0_new_irq_mask1;
            break;
        case E_VIF_CHANNEL_2:
            reg->reg_vif_ch0_new_irq_mask2 = ~mask & reg->reg_vif_ch0_new_irq_mask2;
            break;
        case E_VIF_CHANNEL_3:
            reg->reg_vif_ch0_new_irq_mask3 = ~mask & reg->reg_vif_ch0_new_irq_mask3;
            break;
        default:
            reg->reg_vif_ch0_new_irq_mask0 = ~mask & reg->reg_vif_ch0_new_irq_mask0;
            break;
    }
}
EXPORT_SYMBOL(HalVifItuTdmIrqUnMask);

u16 HalVifItuTdmIrqMaskGet(VifChannel_e nPhyChn)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    switch (nPhyChn % 4)
    {
        case E_VIF_CHANNEL_1:
            return reg->reg_vif_ch0_new_irq_mask1;
        case E_VIF_CHANNEL_2:
            return reg->reg_vif_ch0_new_irq_mask2;
        case E_VIF_CHANNEL_3:
            return reg->reg_vif_ch0_new_irq_mask3;
        default:
            return reg->reg_vif_ch0_new_irq_mask0;
    }
}

void HalVifItuTdmIrqForce(VifChannel_e nPhyChn, u32 mask)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    reg->reg_vif_ch0_new_irq_force = mask << ((nPhyChn % 4) * 4);
}

void HalVifItuTdmIrqClr(VifChannel_e nPhyChn, u32 mask)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    reg->reg_vif_ch0_new_irq_clr = mask << ((nPhyChn % 4) * 4);
}

u32 HalVifItuTdmIrqFinalStatus(VifChannel_e nPhyChn)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    return (reg->reg_vif_ch0_new_irq_final_status >> ((nPhyChn % 4) * 4)) & 0xF;
}

u32 HalVifItuTdmIrqRawStatus(VifChannel_e nPhyChn)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    return reg->reg_vif_ch0_irq_raw_status >> ((nPhyChn % 4) * 4);
}

void HalVifCrop(VifChannel_e nPhyChn, u32 x, u32 y, u32 width, u32 height)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];
    u16 nDummy = reg->reg_vif_ch0_dummy1;

    reg->reg_vif_ch0_cfg_sel = 2;
    reg->reg_vif_ch0_cfg_wd = x;
    reg->reg_vif_ch0_cfg_wd_1 = x + width - 1;
    reg->reg_vif_ch0_cfg_wd_2 = y;
    reg->reg_vif_ch0_cfg_wd_3 = y + height - 1;
    reg->reg_vif_ch0_cfg_addr = nPhyChn % 4;
    reg->reg_vif_ch0_cfg_we = 1;
    reg->reg_vif_ch0_dummy1 = nDummy;
    reg->reg_vif_ch0_dummy1 = nDummy;
    reg->reg_vif_ch0_dummy1 = nDummy;
}

void HalVifCropEnable(VifChannel_e nPhyChn, VifOnOff_e OnOff)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    switch (nPhyChn % 4)
    {
        case E_VIF_CHANNEL_1:
            reg->reg_vif_ch0_crop_en_all_vc1 = OnOff;
            break;
        case E_VIF_CHANNEL_2:
            reg->reg_vif_ch0_crop_en_all_vc2 = OnOff;
            break;
        case E_VIF_CHANNEL_3:
            reg->reg_vif_ch0_crop_en_all_vc3 = OnOff;
            break;
        default:
            reg->reg_vif_ch0_crop_en_all_vc0 = OnOff;
            break;
    }
}

void HalVifVif2IspLineCnt0(VifChannel_e nPhyChn, u32 LineCnt)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];
    u16 nDummy = reg->reg_vif_ch0_dummy1;
    u32 u32LineCnt0;
    u32 u32LineCnt1;
    u32 u32PixCntL;
    u32 u32PixCntH;

    reg->reg_vif_ch0_cfg_re = 1;
    reg->reg_vif_ch0_cfg_sel = 3;
    reg->reg_vif_ch0_cfg_addr = nPhyChn % 4;
    u32LineCnt0 = reg->reg_vif_ch0_cfg_rd;
    u32LineCnt1 = reg->reg_vif_ch0_cfg_rd_1;
    u32PixCntL = reg->reg_vif_ch0_cfg_rd_2;
    u32PixCntH = reg->reg_vif_ch0_cfg_rd_3;
    u32LineCnt0 = LineCnt;
    reg->reg_vif_ch0_cfg_wd = u32LineCnt0;
    reg->reg_vif_ch0_cfg_wd_1 = u32LineCnt1;
    reg->reg_vif_ch0_cfg_wd_2 = u32PixCntL;
    reg->reg_vif_ch0_cfg_wd_3 = u32PixCntH;
    reg->reg_vif_ch0_cfg_addr = nPhyChn % 4;
    reg->reg_vif_ch0_cfg_we = 1;
    reg->reg_vif_ch0_dummy1 = nDummy;
    reg->reg_vif_ch0_dummy1 = nDummy;
    reg->reg_vif_ch0_dummy1 = nDummy;
}

void HalVifVif2IspLineCnt1(VifChannel_e nPhyChn, u32 LineCnt)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];
    u16 nDummy = reg->reg_vif_ch0_dummy1;
    u32 u32LineCnt0;
    u32 u32LineCnt1;
    u32 u32PixCntL;
    u32 u32PixCntH;

    reg->reg_vif_ch0_cfg_re = 1;
    reg->reg_vif_ch0_cfg_sel = 3;
    reg->reg_vif_ch0_cfg_addr = nPhyChn % 4;
    u32LineCnt0 = reg->reg_vif_ch0_cfg_rd;
    u32LineCnt1 = reg->reg_vif_ch0_cfg_rd_1;
    u32PixCntL = reg->reg_vif_ch0_cfg_rd_2;
    u32PixCntH = reg->reg_vif_ch0_cfg_rd_3;
    u32LineCnt1 = LineCnt;
    reg->reg_vif_ch0_cfg_wd = u32LineCnt0;
    reg->reg_vif_ch0_cfg_wd_1 = u32LineCnt1;
    reg->reg_vif_ch0_cfg_wd_2 = u32PixCntL;
    reg->reg_vif_ch0_cfg_wd_3 = u32PixCntH;
    reg->reg_vif_ch0_cfg_addr = nPhyChn % 4;
    reg->reg_vif_ch0_cfg_we = 1;
    reg->reg_vif_ch0_dummy1 = nDummy;
    reg->reg_vif_ch0_dummy1 = nDummy;
    reg->reg_vif_ch0_dummy1 = nDummy;
}

void HalVifLiCh(VifChannel_e nPhyChn, VifOnOff_e OnOff)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_li_ch = OnOff;
    }
}

void HalVifLiModeEn(VifChannel_e nPhyChn, VifOnOff_e OnOff)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_li_mode_en = OnOff;
    }
}

void HalVifPatTgenEn(VifChannel_e nPhyChn, VifOnOff_e OnOff)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_pat_tgen_en = OnOff;
    }
}

void HalVifPatDgenEn(VifChannel_e nPhyChn, VifOnOff_e OnOff)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_pat_dgen_en = OnOff;
    }
}

void HalVifPatSensorArray(VifChannel_e nPhyChn, VifBayerMode_e bayer)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_pat_sensor_array = bayer;
    }
}

void HalVifPatDeRate(VifChannel_e nPhyChn, int rate)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_pat_de_rate = rate;
    }
}

void HalVifPatImgWidthM1(VifChannel_e nPhyChn, u32 width)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_pat_img_width_m1 = width;
    }
}

void HalVifPatImgHeightM1(VifChannel_e nPhyChn, u32 height)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_pat_img_height_m1 = height;
    }
}

void HalVifPatVsLine(VifChannel_e nPhyChn, u32 line)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_pat_vs_line = line;
    }
}

void HalVifPatHsPxl(VifChannel_e nPhyChn, u32 pixel)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_pat_hs_pxl = pixel;
    }
}

void HalVifPatHblank(VifChannel_e nPhyChn, u32 blankTime)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_pat_hblank = blankTime;
    }
}

void HalVifPatVblank(VifChannel_e nPhyChn, u32 blankTime)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_pat_vblank = blankTime;
    }
}

void HalVifPatBlkWidthM1(VifChannel_e nPhyChn, u32 width)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_pat_blk_width_m1 = width;
    }
}

void HalVifPatBlkHeightM1(VifChannel_e nPhyChn, u32 height)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_pat_blk_height_m1 = height;
    }
}

void HalVifPatColorInitIdx(VifChannel_e nPhyChn, u32 colorBarIndex)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_pat_color_init_idx = colorBarIndex;
    }
}

void HalVifPatColorPercent(VifChannel_e nPhyChn, u32 colorPercent)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_pat_color_percent = colorPercent;
    }
}

void HalVifPatFrmChgRate(VifChannel_e nPhyChn, u32 changeRate)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_pat_frm_chg_rate = changeRate;
    }
}

void HalVifPatFrmChgX(VifChannel_e nPhyChn, u32 shiftPixel)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_pat_frm_chg_x = shiftPixel;
    }
}

void HalVifPatFrmChgY(VifChannel_e nPhyChn, u32 shiftPixel)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_pat_frm_chg_y = shiftPixel;
    }
}

void HalVifPatTestYcSwap(VifChannel_e nPhyChn, u32 swap)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_test_yc_swap = swap;
    }
}

void HalVifPatDgen4PMode(VifChannel_e nPhyChn, u32 nEnable)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_pat_dgen_4p_mode = nEnable;
    }
}

void HalVifBt656InputSelect(VifChannel_e nPhyChn, u32 bt656_input_sel)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_bt656_input_sel = bt656_input_sel;
    }
}

void HalVifBt656ChannelDetectEnable(VifChannel_e nPhyChn, VifOnOff_e bt656ch_det_en)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_bt656_ch_det_en = bt656ch_det_en;
    }
}

void HalVifBt656VsDelay(VifChannel_e nPhyChn, VifBt656VsyncDelay_e bt656_vs_delay)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_bt656_vs_sel = bt656_vs_delay;
    }
}

void HalVifBt656HorizontalCropSize(VifChannel_e nPhyChn, u32 bt656_horizontal_crop_size)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    reg->reg_vif_ch0_bt656_crop_h = bt656_horizontal_crop_size;
}

void HalVifSetPclkSource(VifChannel_e nPhyChn, VifPclk_e eClk, u8 inverse, u8 gating)
{
    volatile infinity6c_reg_block *pPclk = (volatile infinity6c_reg_block *)g_astVifHandle[E_VIF_HANDLE_ISPCLKGEN].nHandle;
    u32 nVal;

    if (eClk == E_VIF_PCLK_MIPI_1)
    {
        eClk = E_VIF_PCLK_MIPI_2;
    }
    else if (eClk == E_VIF_PCLK_MIPI_2)
    {
        eClk = E_VIF_PCLK_MIPI_1;
    }

    nVal = (eClk << 2) | ((inverse & 0x1) << 1) | (gating & 0x1);

    switch (nPhyChn)
    {
        case E_VIF_CHANNEL_0:
            pPclk->reg_ckg_snr0 = nVal;
            break;
        case E_VIF_CHANNEL_4:
        case E_VIF_CHANNEL_5:
            pPclk->reg_ckg_snr1 = 4;
            break;
        case E_VIF_CHANNEL_8:
            pPclk->reg_ckg_snr2 = nVal;
            break;
        default:
            break;
    }
}

void HalVifBt656PclkSrc(u32 group)
{
    volatile infinity6c_reg_block *pPclk = (volatile infinity6c_reg_block *)g_astVifHandle[E_VIF_HANDLE_ISPCLKGEN].nHandle;

    pPclk->reg_ckg_bt656_0 = 0xC;

    switch (group)
    {
        case 0:
            pPclk->reg_ckg_snr1 = 0x40;
            break;
        case 1:
            pPclk->reg_ckg_snr1 = 0x60;
            break;
        case 2:
            pPclk->reg_ckg_snr2 = 0x80;
            break;
        default:
            break;
    }
}

void HalVifParallelPclkSrc(u32 nGroup, u32 nChn)
{
    volatile infinity6c_reg_block *pPclk = (volatile infinity6c_reg_block *)g_astVifHandle[E_VIF_HANDLE_ISPCLKGEN].nHandle;

    if (nGroup == 1)
    {
        pPclk->reg_ckg_bt656_0 = 0xC;
        pPclk->reg_ckg_snr0 = 0x10;

        if (nChn / 4 == 1)
        {
            pPclk->reg_ckg_snr1 = 0x10;
        }
        else if (nChn / 4 == 2)
        {
            pPclk->reg_ckg_snr2 = 0x10;
        }
    }

    if (g_u32VifPadMode == 1)
    {
        pPclk->reg_ckg_bt656_0 = 0;
        pPclk->reg_ckg_bt656_1 = 0;
        pPclk->reg_ckg_snr0 = 0x10;
        pPclk->reg_ckg_snr1 = 0x10;
        pPclk->reg_ckg_snr2 = 0;
    }
}

s32 HalVifConvertMclk(u32 nMclk, u32 *eMclk)
{
    switch (nMclk)
    {
        case 27000:
            *eMclk = E_VIF_MCLK_27M;
            break;
        case 72000:
            *eMclk = E_VIF_MCLK_72M;
            break;
        case 61700:
            *eMclk = E_VIF_MCLK_61P7M;
            break;
        case 54000:
            *eMclk = E_VIF_MCLK_54M;
            break;
        case 48000:
            *eMclk = E_VIF_MCLK_48M;
            break;
        case 43200:
            *eMclk = E_VIF_MCLK_43P2M;
            break;
        case 36000:
            *eMclk = E_VIF_MCLK_36M;
            break;
        case 24000:
            *eMclk = E_VIF_MCLK_24M;
            break;
        case 21600:
            *eMclk = E_VIF_MCLK_21P6M;
            break;
        case 12000:
            *eMclk = E_VIF_MCLK_12M;
            break;
        case 5400:
            *eMclk = E_VIF_MCLK_5P4M;
            break;
        case VIF_MCLK_37P125M:
            *eMclk = E_VIF_MCLK_LPLL;
            break;
        default:
            *eMclk = 0;
            return -1;
    }

    return 0;
}

void HalVifSetMclk(u32 nSNRPadID, u32 eBusType, u8 nGating, u32 nMclk)
{
    volatile infinity6c_reg_padtop *pstPadTopHandle = (volatile infinity6c_reg_padtop *)g_astVifHandle[E_VIF_HANDLE_PADTOP].nHandle;
    volatile infinity6c_reg_CLKGEN *pClkgenHnd = (volatile infinity6c_reg_CLKGEN *)g_astVifHandle[E_VIF_HANDLE_CLKGEN].nHandle;
    VifMclk_e eMclk;
    u16 nVal;

    if (HalVifConvertMclk(nMclk, (u32 *)&eMclk) == 0)
    {
        nVal = (eMclk << 2) | (nGating ? 1 : 0);
    }
    else
    {
        nVal = 1;
    }

    pClkgenHnd->reg_ckg_sr = 0;

    switch (nSNRPadID)
    {
        case 0:
            if (pstPadTopHandle->reg_sr0_mipi_mode == 3 || pstPadTopHandle->reg_sr0_mipi_mode == 0)
            {
                pClkgenHnd->reg_ckg_sr01_mclk = nVal & 0x3D;
            }
            else
            {
                pClkgenHnd->reg_ckg_sr00_mclk = nVal & 0x3D;
            }
            break;
        case 1:
        case 2:
            pClkgenHnd->reg_ckg_sr00_mclk = nVal & 0x3D;
            break;
        default:
            break;
    }
}

s32 HalVifQueryMclk(u32 nSNRPadID, u32 nMclk)
{
    VifMclk_e eMclk;

    if (nMclk == VIF_MCLK_37P125M)
    {
        return HalVifGetMclkSupport(nSNRPadID, nMclk);
    }

    return HalVifConvertMclk(nMclk, (u32 *)&eMclk);
}

void HalVifGetVifInfo(VifChannel_e nPhyChn, VifInfo_t *info)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    info->uReceiveWidth = reg->reg_vif_ch0_total_pix_cnt0;
    info->uReceiveHeight = reg->reg_vif_ch0_total_line_cnt0;
}

s32 HalVifSetIoPad(u32 nSNRPadID, u32 eBusType, u32 nPara)
{
    switch (nSNRPadID)
    {
        case 0:
            if (eBusType == E_VIF_BUS_TYPE_MIPI)
            {
                HalVifSetMipiPad(nSNRPadID, HalVifGetVifSnrPadMode(0));
                HalVifSetVifSnrPdnMode(nSNRPadID, HalVifGetVifSnrPadMode(3));
                HalVifSetVifSnrRstMode(nSNRPadID, HalVifGetVifSnrPadMode(2));
                HalVifSetVifSnrMclkMode(nSNRPadID, HalVifGetVifSnrPadMode(4));
                HalVifDataIeConfig(nSNRPadID, 0);
            }
            else
            {
                return -2;
            }
            break;
        case 1:
            if (eBusType == E_VIF_BUS_TYPE_PARL)
            {
                HalVifSetParallelPad(nSNRPadID, HalVifGetVifSnrPadMode(5));
                HalVifSetVifSnrPdnMode(nSNRPadID, HalVifGetVifSnrPadMode(8));
                HalVifSetVifSnrRstMode(nSNRPadID, HalVifGetVifSnrPadMode(7));
                HalVifSetVifSnrMclkMode(nSNRPadID, HalVifGetVifSnrPadMode(9));
            }
            else if (eBusType == E_VIF_BUS_TYPE_BT656)
            {
                HalVifSetBt656Pad(nSNRPadID, HalVifGetVifSnrPadMode(10));
                HalVifSetVifSnrPdnMode(nSNRPadID, HalVifGetVifSnrPadMode(13));
                HalVifSetVifSnrRstMode(nSNRPadID, HalVifGetVifSnrPadMode(12));
                HalVifSetVifSnrMclkMode(nSNRPadID, HalVifGetVifSnrPadMode(14));
            }
            else
            {
                return -2;
            }
            break;
        case 2:
            if (eBusType == E_VIF_BUS_TYPE_MIPI)
            {
                HalVifSetMipiPad(nSNRPadID, HalVifGetVifSnrPadMode(15));
                HalVifSetVifSnrPdnMode(nSNRPadID, HalVifGetVifSnrPadMode(18));
                HalVifSetVifSnrRstMode(nSNRPadID, HalVifGetVifSnrPadMode(17));
                HalVifSetVifSnrMclkMode(nSNRPadID, HalVifGetVifSnrPadMode(19));
                HalVifDataIeConfig(nSNRPadID, 0);
            }
            else
            {
                return -2;
            }
            break;
        default:
            break;
    }

    return 0;
}

void HalVifMaskFifoVsync(u32 u32AFifo, VifOnOff_e OnOff)
{
    volatile infinity6c_reg_isp1 *pstIsp1HandleC0 = (volatile infinity6c_reg_isp1 *)g_astVifHandle[E_VIF_HANDLE_ISP1].nHandle;
    u8 nVal = 1 << u32AFifo;

    if (OnOff)
    {
        pstIsp1HandleC0->reg_mask_fifo_in_vs = pstIsp1HandleC0->reg_mask_fifo_in_vs | nVal;
    }
    else
    {
        pstIsp1HandleC0->reg_mask_fifo_in_vs = pstIsp1HandleC0->reg_mask_fifo_in_vs & ~nVal;
    }
}

const char *_StrVifSrc[] = {"MIPI0", "NULL", "NULL", "PARALLEL0", "BT656_ITU", "BT656", "NULL", "BT1120"};

const char _PixFmt[] = {8, 10, 16, 12};

const char *_InputFmt[] = {"YUV422", "RGB"};

int HalVifShowInfo(VifChannel_e nPhyChn, char *sBuf, unsigned int nStrLen)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];
    u16 nDummy = reg->reg_vif_ch0_dummy1;
    char *str = sBuf;
    u32 nVC = nPhyChn % 4;
    u32 nCropEn;
    u32 nSrc;

    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "CH_EN: %d\n", reg->reg_vif_ch0_en);
    nSrc = reg->reg_vif_ch0_src_sel;
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "SRC: %s\n", nSrc < 8 ? _StrVifSrc[nSrc] : "unknown");
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "INPUT_FMT: %s\n", _InputFmt[reg->reg_vif_ch0_sensor_rgb_in]);

    reg->reg_vif_ch0_cfg_sel = 1;
    reg->reg_vif_ch0_cfg_addr = nVC;
    reg->reg_vif_ch0_cfg_re = 1;
    reg->reg_vif_ch0_dummy1 = nDummy;
    reg->reg_vif_ch0_dummy1 = nDummy;
    reg->reg_vif_ch0_dummy1 = nDummy;
    reg->reg_vif_ch0_dummy1 = nDummy;
    reg->reg_vif_ch0_dummy1 = nDummy;
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "PIX_FMT: %d bits\n", _PixFmt[(reg->reg_vif_ch0_cfg_rd & 0xFF) >> 4]);

    switch (nVC)
    {
        case 1:
            nCropEn = reg->reg_vif_ch0_crop_en_all_vc1;
            break;
        case 2:
            nCropEn = reg->reg_vif_ch0_crop_en_all_vc2;
            break;
        case 3:
            nCropEn = reg->reg_vif_ch0_crop_en_all_vc3;
            break;
        default:
            nCropEn = reg->reg_vif_ch0_crop_en_all_vc0;
            break;
    }
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "CROP_EN: %d\n", nCropEn);

    reg->reg_vif_ch0_cfg_sel = 2;
    reg->reg_vif_ch0_cfg_addr = nVC;
    reg->reg_vif_ch0_cfg_re = 1;
    reg->reg_vif_ch0_crop_cnt0_select = nVC;
    reg->reg_vif_ch0_total_cnt0_select = nVC;
    reg->reg_vif_ch0_dummy1 = nDummy;
    reg->reg_vif_ch0_dummy1 = nDummy;
    reg->reg_vif_ch0_dummy1 = nDummy;
    reg->reg_vif_ch0_dummy1 = nDummy;
    reg->reg_vif_ch0_dummy1 = nDummy;
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "CROP_START_X: %d - %d\t\n", reg->reg_vif_ch0_cfg_rd, reg->reg_vif_ch0_cfg_rd_1);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "CROP_START_Y: %d - %d\t\n", reg->reg_vif_ch0_cfg_rd_2, reg->reg_vif_ch0_cfg_rd_3);

    reg->reg_vif_ch0_dummy1 = nDummy;
    reg->reg_vif_ch0_dummy1 = nDummy;
    reg->reg_vif_ch0_dummy1 = nDummy;
    reg->reg_vif_ch0_dummy1 = nDummy;
    reg->reg_vif_ch0_dummy1 = nDummy;
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "PIXEL_CNT: %d\n", reg->reg_vif_ch0_crop_pix_cnt0);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "LINE_CNT: %d\n", reg->reg_vif_ch0_crop_line_cnt0);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "TOTAL_PIXEL_CNT: %d\n", reg->reg_vif_ch0_total_pix_cnt0);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "TOTAL_LINE_CNT: %d\n", reg->reg_vif_ch0_total_line_cnt0);

    return str - sBuf;
}

int HalVifGetInfo(VifChannel_e nPhyChn, HalVifInfo_t *pInfo)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];
    u16 nDummy = reg->reg_vif_ch0_dummy1;

    pInfo->bEn = reg->reg_vif_ch0_en;
    pInfo->nSrc = reg->reg_vif_ch0_src_sel;
    pInfo->nInputFmt = reg->reg_vif_ch0_sensor_rgb_in;
    reg->reg_vif_ch0_cfg_addr = nPhyChn % 4;
    reg->reg_vif_ch0_cfg_sel = 1;
    reg->reg_vif_ch0_cfg_re = 1;
    reg->reg_vif_ch0_dummy1 = nDummy;
    reg->reg_vif_ch0_dummy1 = nDummy;
    reg->reg_vif_ch0_dummy1 = nDummy;
    pInfo->nPixelFmt = (reg->reg_vif_ch0_cfg_rd >> 4) & 0x3;
    pInfo->nVC = reg->reg_vif_ch0_src_sel;
    reg->reg_vif_ch0_cfg_addr = nPhyChn % 4;
    reg->reg_vif_ch0_cfg_sel = 2;
    reg->reg_vif_ch0_cfg_re = 1;
    reg->reg_vif_ch0_crop_cnt0_select = nPhyChn % 4;
    reg->reg_vif_ch0_total_cnt0_select = nPhyChn % 4;
    reg->reg_vif_ch0_dummy1 = nDummy;
    reg->reg_vif_ch0_dummy1 = nDummy;
    reg->reg_vif_ch0_dummy1 = nDummy;
    pInfo->nCropW = reg->reg_vif_ch0_cfg_rd_1 - reg->reg_vif_ch0_cfg_rd + 1;
    pInfo->nCropH = reg->reg_vif_ch0_cfg_rd_3 - reg->reg_vif_ch0_cfg_rd_2 + 1;
    pInfo->nRecvW = reg->reg_vif_ch0_crop_pix_cnt0;
    pInfo->nRecvH = reg->reg_vif_ch0_crop_line_cnt0;
    pInfo->nRecvTotalW = reg->reg_vif_ch0_total_pix_cnt0;
    pInfo->nRecvTotalH = reg->reg_vif_ch0_total_line_cnt0;
    pInfo->nCropX = reg->reg_vif_ch0_cfg_rd;
    pInfo->nCropY = reg->reg_vif_ch0_cfg_rd_2;

    return 0;
}
EXPORT_SYMBOL(HalVifGetInfo);

void HalVifItuSetPadEnable(u32 group, VifOnOff_e OnOff)
{
    volatile infinity6c_reg_padtop *pstPadTopHandle = (volatile infinity6c_reg_padtop *)g_astVifHandle[E_VIF_HANDLE_PADTOP].nHandle;

    if (group == 2)
    {
        pstPadTopHandle->reg_isp0_itu_en = OnOff;
    }
}

void HalVifItuTdmEnable(u32 group, VifOnOff_e OnOff)
{
    volatile infinity6c_reg_isp_vif *reg;

    if (group >= 3)
    {
        return;
    }

    reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[group * 4];
    reg->reg_vif_ch0_itu_tdm_en = OnOff;
}

void HalVifItuTdmConfig(u32 group, VifBt656ChannelMode_e nVcMode, VifBt656ClkEdge_e edge_mode)
{
    volatile infinity6c_reg_isp_vif *reg;

    if (group >= 3)
    {
        return;
    }

    reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[group * 4];

    switch (nVcMode)
    {
        case E_VIF_BT656_CH_MODE_1MULTIPLEX:
            reg->reg_vif_ch0_itu_tdm_ch_num = 0;
            reg->reg_vif_ch0_itu_tdm_ch_num_embed = 0;
            break;
        case E_VIF_BT656_CH_MODE_2MULTIPLEX:
            reg->reg_vif_ch0_itu_tdm_ch_num = 1;
            reg->reg_vif_ch0_itu_tdm_ch_num_embed = 1;
            break;
        case E_VIF_BT656_CH_MODE_4MULTIPLEX:
            reg->reg_vif_ch0_itu_tdm_ch_num = 3;
            reg->reg_vif_ch0_itu_tdm_ch_num_embed = 1;
            break;
        default:
            break;
    }

    if (edge_mode == E_VIF_CLK_EDGE_DOUBLE)
    {
        reg->reg_vif_ch0_itu_tdm_dual_edge_en = 1;
    }
    else
    {
        reg->reg_vif_ch0_itu_tdm_dual_edge_en = 0;
    }
}

void HalVifItuTdmYcOutSwap(VifChannel_e nPhyChn, u32 enable)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    reg->reg_vif_ch0_itu_tdm_yc_out_swap_en = enable;
}

void HalVifItuTdmYcInSwap(VifChannel_e nPhyChn, u32 enable)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    reg->reg_vif_ch0_itu_tdm_yc_in_swap_en = enable;
}

int HalVifItuTdmGetYcOutSwap(VifChannel_e nPhyChn)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    return reg->reg_vif_ch0_itu_tdm_yc_out_swap_en;
}

void HalVifFifoMerge(u32 u32DevGroup, u32 u32MergeEn)
{
    volatile infinity6c_reg_isp1 *pstIsp1HandleC0 = (volatile infinity6c_reg_isp1 *)g_astVifHandle[E_VIF_HANDLE_ISP1].nHandle;

    switch (u32DevGroup)
    {
        case 0:
            pstIsp1HandleC0->reg_sfifo0_2in1_en = ~u32MergeEn;
            break;
        case 1:
            pstIsp1HandleC0->reg_sfifo0_2in1_en = 1;
            break;
        case 2:
            pstIsp1HandleC0->reg_sfifo2_2in1_en = ~u32MergeEn;
            break;
        default:
            break;
    }
}

void HalVifFifoMuxSelect(u32 nVifChn, u32 u32AFFO, u32 u32VCEn)
{
    volatile infinity6c_reg_isp1 *pstIsp1HandleC0 = (volatile infinity6c_reg_isp1 *)g_astVifHandle[E_VIF_HANDLE_ISP1].nHandle;
    u32 nVC = u32VCEn ? 0x10 : (nVifChn % 4);

    switch (u32AFFO)
    {
        case 0:
            pstIsp1HandleC0->reg_aff0_vif_sel = (nVifChn == E_VIF_CHANNEL_NUM) ? 4 : (nVifChn / 4);
            pstIsp1HandleC0->reg_aff0_vc_sel = nVC;
            break;
        case 1:
            pstIsp1HandleC0->reg_aff1_vif_sel = (nVifChn == E_VIF_CHANNEL_NUM) ? 4 : (nVifChn / 4);
            pstIsp1HandleC0->reg_aff1_vc_sel = nVC;
            break;
        case 2:
            pstIsp1HandleC0->reg_aff2_vif_sel = (nVifChn == E_VIF_CHANNEL_NUM) ? 4 : (nVifChn / 4);
            pstIsp1HandleC0->reg_aff2_vc_sel = nVC;
            break;
        case 3:
            pstIsp1HandleC0->reg_aff3_vif_sel = (nVifChn == E_VIF_CHANNEL_NUM) ? 4 : (nVifChn / 4);
            pstIsp1HandleC0->reg_aff3_vc_sel = nVC;
            break;
        default:
            break;
    }
}

u32 HalVif_GetFifoVifSel(u32 u32AFFO)
{
    volatile infinity6c_reg_isp1 *pstIsp1HandleC0 = (volatile infinity6c_reg_isp1 *)g_astVifHandle[E_VIF_HANDLE_ISP1].nHandle;
    u32 nVif = 0;
    u32 nVC = 0;

    switch (u32AFFO)
    {
        case 0:
            nVif = pstIsp1HandleC0->reg_aff0_vif_sel;
            nVC = pstIsp1HandleC0->reg_aff0_vc_sel & 0x3;
            break;
        case 1:
            nVif = pstIsp1HandleC0->reg_aff1_vif_sel;
            nVC = pstIsp1HandleC0->reg_aff1_vc_sel & 0x3;
            break;
        case 2:
            nVif = pstIsp1HandleC0->reg_aff2_vif_sel;
            nVC = pstIsp1HandleC0->reg_aff2_vc_sel & 0x3;
            break;
        case 3:
            nVif = pstIsp1HandleC0->reg_aff3_vif_sel;
            nVC = pstIsp1HandleC0->reg_aff3_vc_sel & 0x3;
            break;
        default:
            break;
    }

    return nVif * 4 + nVC;
}

u32 HalVif_DevGetFifoMergeStatus(u32 AFifoID)
{
    volatile infinity6c_reg_isp1 *pstIsp1HandleC0 = (volatile infinity6c_reg_isp1 *)g_astVifHandle[E_VIF_HANDLE_ISP1].nHandle;

    switch (AFifoID)
    {
        case 0:
        case 1:
            return pstIsp1HandleC0->reg_sfifo0_2in1_en;
        case 2:
        case 3:
            return pstIsp1HandleC0->reg_sfifo2_2in1_en;
        default:
            return -1;
    }
}

void HalVifFifoVcEnable(u32 u32DevGroup, u32 u32VCEn)
{
    volatile infinity6c_reg_isp1 *pstIsp1HandleC0 = (volatile infinity6c_reg_isp1 *)g_astVifHandle[E_VIF_HANDLE_ISP1].nHandle;
    u32 nVal = u32VCEn ? 0x10 : 0;

    switch (u32DevGroup)
    {
        case 0:
            pstIsp1HandleC0->reg_aff0_vc_sel = nVal;
            break;
        case 1:
            pstIsp1HandleC0->reg_aff1_vc_sel = nVal;
            break;
        case 2:
            pstIsp1HandleC0->reg_aff2_vc_sel = nVal;
            break;
        default:
            break;
    }
}

void HalVifVcMux2PipeSelectMask(VifChannel_e nPhyChn, u32 u32Pipe, VifOnOff_e OnOff, VifAFifoType_e eAFifoType)
{
    volatile infinity6c_reg_isp1 *pstIsp1HandleC0 = (volatile infinity6c_reg_isp1 *)g_astVifHandle[E_VIF_HANDLE_ISP1].nHandle;
    u32 nVal = (nPhyChn & 0xF) >> 2;

    switch (u32Pipe)
    {
        case 0:
            pstIsp1HandleC0->reg_srcp0_aff_sel = (~OnOff << 2) | nVal;
            pstIsp1HandleC0->reg_srcp0_src_sel = eAFifoType;
            pstIsp1HandleC0->reg_srcp0_vc_sel = nPhyChn;
            break;
        case 1:
            pstIsp1HandleC0->reg_srcp1_aff_sel = (~OnOff << 2) | nVal;
            pstIsp1HandleC0->reg_srcp1_src_sel = eAFifoType;
            pstIsp1HandleC0->reg_srcp1_vc_sel = nPhyChn;
            break;
        case 2:
            pstIsp1HandleC0->reg_srcp2_aff_sel = (~OnOff << 2) | nVal;
            pstIsp1HandleC0->reg_srcp2_src_sel = eAFifoType;
            pstIsp1HandleC0->reg_srcp2_vc_sel = nPhyChn;
            break;
        case 3:
            pstIsp1HandleC0->reg_srcp3_aff_sel = (~OnOff << 2) | nVal;
            pstIsp1HandleC0->reg_srcp3_src_sel = eAFifoType;
            pstIsp1HandleC0->reg_srcp3_vc_sel = nPhyChn;
            break;
        default:
            break;
    }
}

void HalVifFrameMask(VifChannel_e nPhyChn, VifFrameRate_e u32Chnfps)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];
    u16 nDummy = reg->reg_vif_ch0_dummy1;
    u32 nVC = nPhyChn % 4;
    u16 u32VifFrameMask = 1 << nVC;
    u16 u32VifCfgSel;

    reg->reg_vif_ch0_cfg_sel = 1;
    reg->reg_vif_ch0_cfg_addr = nVC;
    reg->reg_vif_ch0_cfg_re = 1;
    reg->reg_vif_ch0_dummy1 = nDummy;
    reg->reg_vif_ch0_dummy1 = nDummy;
    reg->reg_vif_ch0_dummy1 = nDummy;
    u32VifCfgSel = reg->reg_vif_ch0_cfg_rd & 0xFF;
    reg->reg_vif_ch0_frame_mask_clr_all_vc = reg->reg_vif_ch0_frame_mask_clr_all_vc | u32VifFrameMask;

    switch (u32Chnfps)
    {
        case E_VIF_FRAMERATE_HALF:
            u32VifCfgSel |= 0x800;
            break;
        case E_VIF_FRAMERATE_OCTANT:
            u32VifCfgSel |= 0x200;
            break;
        case E_VIF_FRAMERATE_THREE_QUARTERS:
            u32VifCfgSel |= 0xC00;
            break;
        default:
            break;
    }

    reg->reg_vif_ch0_cfg_wd = u32VifCfgSel;
    reg->reg_vif_ch0_cfg_sel = 1;
    reg->reg_vif_ch0_cfg_addr = nVC;
    reg->reg_vif_ch0_cfg_we = 1;
    reg->reg_vif_ch0_dummy1 = nDummy;
    reg->reg_vif_ch0_dummy1 = nDummy;
    reg->reg_vif_ch0_dummy1 = nDummy;
    reg->reg_vif_ch0_frame_mask_clr_all_vc = reg->reg_vif_ch0_frame_mask_clr_all_vc & ~u32VifFrameMask;
}
EXPORT_SYMBOL(HalVifFrameMask);

s32 HalVifCheckPortWorkMode(u32 nVifPipe, u32 nVifPort, u32 nWorkMode)
{
    if (nVifPipe < 3 && nVifPort == 0)
    {
        return 0;
    }

    if (nWorkMode == 0)
    {
        return -1;
    }

    return 0;
}

void HalVifItuTdmUvSwap(VifChannel_e nPhyChn, u32 enable)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    reg->reg_vif_ch0_itu_tdm_cbcr_swap_en = enable;
}

void HalVifPatFdEn(VifChannel_e nPhyChn, VifOnOff_e OnOff)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[nPhyChn];

    if (nPhyChn % 4 == E_VIF_CHANNEL_0)
    {
        reg->reg_vif_ch0_pat_fd_en = OnOff;
    }
}

void HalVifPatternGenPclkSrc(u32 group)
{
}

void HalVifClearSwWdmaDoneStatus(u32 u32Pipe)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[0];

    reg->reg_vif_ch0_sw_used0 = reg->reg_vif_ch0_sw_used0 & ~(1 << u32Pipe);
}

u32 HalVifGetSwWdmaDoneStatus(u32 u32Pipe)
{
    volatile infinity6c_reg_isp_vif *reg = (volatile infinity6c_reg_isp_vif *)g_au32VifReg[0];

    return reg->reg_vif_ch0_sw_used0 & (1 << u32Pipe);
}
