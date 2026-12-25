#include "cam_os_wrapper.h"
#include "../ifado/ifado_reg_isp0.h"
#include "../ifado/ifado_reg_isp1.h"
#include "../ifado/ifado_reg_isp2.h"
#include "../ifado/ifado_reg_isp_af1.h"
#include "../ifado/ifado_reg_isp_af.h"
#include "../ifado/ifado_reg_isp_alsc.h"
#include "../ifado/ifado_reg_isp_ci.h"
#include "../ifado/ifado_reg_isp_ct_spk.h"
#include "../ifado/ifado_reg_isp_decomp.h"
#include "../ifado/ifado_reg_isp_dnr00.h"
#include "../ifado/ifado_reg_isp_dnr01.h"
#include "../ifado/ifado_reg_isp_dnr02.h"
#include "../ifado/ifado_reg_isp_dnr03.h"
#include "../ifado/ifado_reg_isp_dnr04.h"
#include "../ifado/ifado_reg_isp_dnr05.h"
#include "../ifado/ifado_reg_isp_dnr06.h"
#include "../ifado/ifado_reg_isp_dnr07.h"
#include "../ifado/ifado_reg_isp_dobc.h"
#include "../ifado/ifado_reg_isp_dpc.h"
#include "../ifado/ifado_reg_isp_ee.h"
#include "../ifado/ifado_reg_isp_fbcd.h"
#include "../ifado/ifado_reg_isp_gain1.h"
#include "../ifado/ifado_reg_isp_hdr1.h"
#include "../ifado/ifado_reg_isp_hdr.h"
#include "../ifado/ifado_reg_isp_tnr.h"
#include "../ifado/ifado_reg_isp_log.h"
#include "../ifado/ifado_reg_isp_lsc.h"
#include "../ifado/ifado_reg_isp_mlnr0.h"
#include "../ifado/ifado_reg_isp_mlnr1.h"
#include "../ifado/ifado_reg_isp_mload.h"
#include "../ifado/ifado_reg_isp_patgen.h"
#include "../ifado/ifado_reg_isp_pxl0.h"
#include "../ifado/ifado_reg_isp_pxl1.h"
#include "../ifado/ifado_reg_isp_rgbir.h"
#include "../ifado/ifado_reg_isp_rot.h"
#include "../ifado/ifado_reg_isp_shp0.h"
#include "../ifado/ifado_reg_isp_sta.h"
#include "../ifado/ifado_reg_isp_tnr_log.h"
#include "../ifado/ifado_reg_isp_wdr0.h"
#include "../ifado/ifado_reg_isp_wdr1.h"
#include "../ifado/ifado_reg_isp_wdr2.h"
#include "../ifado/ifado_reg_isp_wdr3.h"
#include "../ifado/ifado_reg_isp_wdr4.h"
#include "../ifado/ifado_reg_isp_wdr5.h"
#include "../ifado/ifado_reg_isp_wdr6.h"
#include "../ifado/ifado_reg_isp_xnr.h"
#include "../ifado/ifado_reg_isp_xvr2.h"
#include "../ifado/ifado_reg_isp_xvr.h"
#include "../ifado/ifado_reg_isp_yee0.h"
#include "../ifado/ifado_reg_isp_yee10.h"
#include "../ifado/ifado_reg_isp_yee11.h"
#include "../ifado/ifado_reg_isp_yee12.h"
#include "../ifado/ifado_reg_isp_yee1.h"
#include "../ifado/ifado_reg_isp_yee2.h"
#include "../ifado/ifado_reg_isp_yuv0.h"
#include "../../../common/hal_common/mhal_common.h"
#include "../../../sys/hal_common/mhal_cmdq.h"
#include "../ifado/hal_isp_af.h"
#include "mi_sys_datatype.h"
#include "../drv_ms_isp_general.h"
#include "../ifado/hal_isp.h"
#include "../ifado/hal_isp_shadow.h"
#include "../ifado/hal_mload.h"
#include "../drv_isp_shadow.h"
#include "../drv_isp.h"
#include "../drv_isp_private.h"
#include "../ifado/hal_interrupt_handler.h"
#include "../isplog.h"

int DRV_ISP_ApplyShadow(DRV_ISP_HANDLE handle, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, ISP_SHAD_ENUM BlkInd);
int DrvIspApplyHdrRatio(DRV_ISP_HANDLE handle, u32 u32HdrRatio);
int DRV_ISP_ApplyDGain(DRV_ISP_HANDLE handle, IqWbgCfg_t *pWbg, u32 u32gain_p0, u32 u32gain_p0_ex, u32 u32gain_p1, u32 u32gain_post, u32 nGainGroup);
int DRV_ISP_ApplyAwbGain(DRV_ISP_HANDLE handle, IqWbgCfg_t *wbg, u32 nGainGroup);
int DRV_ISP_IsHwPost3dnr(void);
int DRV_ISP_GetHwStatisticsBufferSize(void);
int DRV_ISP_AssignHwStatisticsBuffer(DRV_ISP_HANDLE handle, ss_miu_addr_t nMiuAddr, void *pVirt, u32 nSize);
int DRV_ISP_AwbSwitchHwStatsForHdrPipe(DRV_ISP_HANDLE handle, u8 bLongFrame);
int DRV_ISP_HistoSwitchHwStatsForHdrPipe(DRV_ISP_HANDLE handle, u8 bLongFrame, int idx);
int DRV_ISP_GetAllStatsRefBufFromLayout(DRV_ISP_HANDLE handle, IspAllStats_t *pInfo);
int DRV_ISP_AssignAllStatsRefBuf(DRV_ISP_HANDLE handle, void *pVirt, IspAllStats_t *pInfo);
int DRV_ISP_CopyStatisBufInfo(DRV_ISP_HANDLE handle, IspAllStats_t *pInfo);
void DRV_ISP_IspMaskIntAll(DRV_ISP_HANDLE handle);
void DRV_ISP_ClrCmdqIrq(DRV_ISP_HANDLE handle, u32 u32Event);
void DRV_ISP_MaskCmdqIrq(DRV_ISP_HANDLE handle, u32 u32Event, MS_BOOL bEn);
void DRV_ISP_ForceCmdqIrq(DRV_ISP_HANDLE handle, u32 u32Event, MS_BOOL bEn);
void DRV_ISP_PollCmdqIrq(DRV_ISP_HANDLE handle, u32 u32Event, u32 u32PollTime);
void DRV_ISP_PollCmdqRegValue(DRV_ISP_HANDLE handle, u32 u32Event, u32 nValue, u32 nMask, u32 u32PollTime);
int DRV_ISP_RegisterCallback(DRV_ISP_HANDLE handle, DrvIspCbType_e eID, DrvIspCallback fpCB, void *pData);
DRV_ISP_HANDLE DRV_ISP_GetHandle(u32 nDevId);
DRV_ISP_HANDLE DRV_ISP_Open(u32 nDevId);
void DRV_ISP_Close(u32 nDevId, DRV_ISP_HANDLE handle);
int DRV_ISP_ResetByFlag(u32 nDevId, MS_U32 u32ResetFlag);
int DRV_ISP_Reset(u32 nDevId);
int DRV_ISP_Resume(u32 nDevId);
int DRV_ISP_Suspend(u32 nDevId);
int DRV_ISP_PowerOn(u32 nDevId, DRV_ISP_HANDLE handle, u8 FrameModeEn);
int DRV_ISP_PowerOff(u32 nDevId, DRV_ISP_HANDLE handle, u8 FrameModeEn);
int DRV_ISP_InitHw(DRV_ISP_HANDLE handle);
int DRV_ISP_3aStatisticConfig(DRV_ISP_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr);
int DRV_ISP_3aStatisticDisable(DRV_ISP_HANDLE handle);
int DRV_ISP_SetAeWin(DRV_ISP_HANDLE handle, ISP_AE_WIN *pAeWin, const RECT_t *pCropRect, const RECT_t *pCropMax);
int DRV_ISP_SetAwbWin(DRV_ISP_HANDLE handle, ISP_AWB_WIN *pAwbWin, const RECT_t *pCropRect, const RECT_t *pCropMax);
int DRV_ISP_SetHistoAttr(DRV_ISP_HANDLE handle, u32 InWidth, u32 InHeight, ISP_HISTO_ATTR *pAttr, ISP_HISTO_WIN *pStaWin);
int DRV_ISP_SetHistoWins(DRV_ISP_HANDLE handle, ISP_HISTO_WIN *pHistoWin, int idx);
int DRV_ISP_GetHistoWins(DRV_ISP_HANDLE handle, ISP_HISTO_WIN *pHistoWin, int idx);
int DRV_ISP_SetAfRoiMode(DRV_ISP_HANDLE handle, HAL_ISP_AF_ROI_MODE_e mode, u32 vertical_block_number);
int DRV_ISP_GetAfRoiMode(DRV_ISP_HANDLE handle, volatile HAL_ISP_AF_ROI_MODE_e *pmode, u32 *pvertical_block_number);
int DRV_ISP_SetAfBnr(DRV_ISP_HANDLE handle, const IspAfBnr_t *pData);
int DRV_ISP_GetAfBnr(DRV_ISP_HANDLE handle, volatile IspAfBnr_t *pData);
int DRV_ISP_SetAfYParam(DRV_ISP_HANDLE handle, u8 r, u8 g, u8 b);
int DRV_ISP_GetAfYParam(DRV_ISP_HANDLE handle, u8 *r, u8 *g, u8 *b);
int DRV_ISP_SetAfSource(DRV_ISP_HANDLE handle, u8 *source);
int DRV_ISP_GetAfSource(DRV_ISP_HANDLE handle, u8 *select);
int DRV_ISP_SetAeSource(DRV_ISP_HANDLE handle, u8 *source);
int DRV_ISP_SetAwbSource(DRV_ISP_HANDLE handle, u8 *source);
int DrvIspSetHistoSource(DRV_ISP_HANDLE handle, u8 *source);
int DRV_ISP_SetAfWin(DRV_ISP_HANDLE handle, const ISP_AF_WIN *pAfWin, int idx, u32 nWidth, u32 nHeight, u8 af_src, u8 gmode_en);
int DRV_ISP_GetAfWin(DRV_ISP_HANDLE handle, ISP_AF_WIN *pAfWin, int idx);
int DRV_ISP_SetAfFilterAttr(DRV_ISP_HANDLE handle, const IspAfFilterAttr_t *paf_filter_attr);
int DRV_ISP_GetAfFilterAttr(DRV_ISP_HANDLE handle, volatile IspAfFilterAttr_t *paf_filter_attr);
int DRV_ISP_SetAfFilterSq(DRV_ISP_HANDLE handle, const IspAfFilterSq_t *paf_filtersq);
int DRV_ISP_GetAfFilterSq(DRV_ISP_HANDLE handle, volatile IspAfFilterSq_t *paf_filtersq);
int DRV_ISP_SetAfPreFilter(DRV_ISP_HANDLE handle, const IspAfPreFilter_t *pData);
int DRV_ISP_GetAfPreFilter(DRV_ISP_HANDLE handle, volatile IspAfPreFilter_t *pData);
inline int DRV_ISP_SetAfFirFilter(DRV_ISP_HANDLE handle, const IspAfFirFilter_t *pData);
int DRV_ISP_GetAfFirFilter(DRV_ISP_HANDLE handle, volatile IspAfFirFilter_t *pData);
int DRV_ISP_SetAfYMap(DRV_ISP_HANDLE handle, const IspAfYMap_t *pData);
int DRV_ISP_GetAfYMap(DRV_ISP_HANDLE handle, volatile IspAfYMap_t *pData);
int DRV_ISP_SetAfLdg(DRV_ISP_HANDLE handle, const IspAfLdg_t *pData);
int DRV_ISP_GetAfLdg(DRV_ISP_HANDLE handle, volatile IspAfLdg_t *pData);
int DRV_ISP_SetAfPeakMode(DRV_ISP_HANDLE handle, const IspAfPeakMode_t *pData);
int DRV_ISP_GetAfPeakMode(DRV_ISP_HANDLE handle, volatile IspAfPeakMode_t *pData);
int DRV_ISP_SetAfGMode(DRV_ISP_HANDLE handle, const IspAfGMode_t *pData);
int DRV_ISP_GetAfGMode(DRV_ISP_HANDLE handle, volatile IspAfGMode_t *pData);
int DRV_ISP_3dnrManualSwingRounderEnable(DRV_ISP_HANDLE handle, MS_BOOL bEn);
int DRV_ISP_3dnrAutoSwingRounderEnable(DRV_ISP_HANDLE handle, MS_BOOL bEn);
u32 DRV_ISP_TnrGetBufSize(IspDnrAttr_t *ptDnrAttr);
int DRV_ISP_TnrEngineInit(DRV_ISP_HANDLE handle, IspMotionAttr_t *pMotionAttr, Isp3dnrCompressLevel_e eDnrCompressLevel, MS_BOOL bIsFrameMode, MS_BOOL b1stInit);
int DRV_ISP_TnrEngineDeInit(DRV_ISP_HANDLE handle);
int DRV_ISP_TnrEngineEnable(DRV_ISP_HANDLE handle, MS_BOOL bEn);
int DRV_ISP_TnrEngineUpdate(DRV_ISP_HANDLE handle, Isp3dnrCompressLevel_e eDnrCompressLevel, u32 u32FrameCount);
int DRV_ISP_TnrRingChnSwitch(DRV_ISP_HANDLE handle, u32 nChnId);
int DRV_ISP_TnrRingChnInitTry(DRV_ISP_HANDLE handle, IspMotionAttr_t *ptMotionAttr, Isp3dnrCompressLevel_e eDnrCompressLevel, MS_BOOL b1stInit);
int DRV_ISP_TnrRingChnDeinit(DRV_ISP_HANDLE handle);
int DRV_ISP_TnrRingChnEnable(DRV_ISP_HANDLE handle);
int DRV_ISP_TnrRingChnDisable(DRV_ISP_HANDLE handle);
int DRV_ISP_TnrRingChnRingUpdate(DRV_ISP_HANDLE handle, IspMotionAttr_t *pMotionAttr, Isp3dnrCompressLevel_e eDnrCompressLevel);
int DRV_ISP_TnrRingChnRingUpdateFromHw(DRV_ISP_HANDLE handle, IspMotionAttr_t *pMotionAttr, Isp3dnrCompressLevel_e eDnrCompressLevel);
int DRV_ISP_TnrRingChnRdmaUpdate(DRV_ISP_HANDLE handle, IspMotionAttr_t *pMotionAttr, Isp3dnrCompressLevel_e eDnrCompressLevel);
int DRV_ISP_TnrRingChnWdmaUpdate(DRV_ISP_HANDLE handle, IspMotionAttr_t *pMotionAttr, Isp3dnrCompressLevel_e eDnrCompressLevel);
int DRV_ISP_DnrEngineClockEnable(DRV_ISP_HANDLE handle, u32 dnr_engine, MS_BOOL dnr_enable);
int DRV_ISP_DnrEngineTrigger1stFrame(DRV_ISP_HANDLE handle, u32 dnr_engine, MS_BOOL dnr_enable);
int DRV_ISP_DnrEngineAfter1stFrame(DRV_ISP_HANDLE handle, u32 dnr_engine, MS_BOOL dnr_enable, u32 u32FrameCount, IspInOutAttr_t *ptIspInOutAttr);
int DRV_ISP_DnrEngineEnable(DRV_ISP_HANDLE handle, u32 dnr_engine, MS_BOOL dnr_enable);
int DRV_ISP_DnrEngineInit(DRV_ISP_HANDLE handle, u32 dnr_engine, IspDnrAttr_t *DnrAttr);
int DRV_ISP_DnrEngineDeInit(DRV_ISP_HANDLE handle, u32 dnr_engine);
u32 DRV_ISP_3dnrGetRefBufSize(IspDnrAttr_t *ptDnrAttr);
u32 DRV_ISP_3dnrGetHistBufSize(IspDnrAttr_t *ptDnrAttr);
int DRV_ISP_RotEngineInit(u32 nDevId, DRV_ISP_HANDLE handle, IspRotAttr_t *RotAttr);
int DRV_ISP_RotEngineDeInit(DRV_ISP_HANDLE handle);
int DRV_ISP_RotEngineInitEx(u32 nDevId, DRV_ISP_HANDLE handle, IspRotAttr_t *ptRotAttr, IspRotParam_t *ptIspRotParam_t);
u32 DRV_ISP_RotCalBufSize(IspRotParam_t *ptIspRotParam_t, u16 u16IsRealTimeMode, u16 u16IsCalClockCost);
void DRV_ISP_RotReleaseBufSize(IspRotParam_t *ptIspRotParam_t);
u32 DRV_ISP_MotionCalBufSize(u32 u32InWidth, u32 u32InHeight);
u8 DRV_ISP_MotionRdmaGetMiuReqNum(void);
int DRV_ISP_MotionEngineInit(DRV_ISP_HANDLE handle, IspMotionAttr_t *pMotionAttr);
int DRV_ISP_MotionEngineDeInit(DRV_ISP_HANDLE handle);
MS_BOOL DRV_ISP_NeIsSupported(void);
u32 DRV_ISP_NeCalBufSize(void);
int DRV_ISP_NeEngineInit(DRV_ISP_HANDLE handle, IspRotAttr_t *RotAttr, IspMotionAttr_t *pMotionAttr);
int DRV_ISP_NeEngineDeInit(DRV_ISP_HANDLE handle);
u32 DRV_ISP_WdrGetBigBufSize(void);
u32 DrvIspWdrGetSmallLv2BufSize(void);
u32 DrvIspWdrGetSmallLv3BufSize(void);
u32 DRV_ISP_WdrGetSmallBufSize(void);
void DRV_ISP_WdrSetBigBaseAddr(DRV_ISP_HANDLE handle, ss_miu_addr_t u32Buffer);
void DRV_ISP_WdrSetSmallBaseAddr(DRV_ISP_HANDLE handle, ss_miu_addr_t u32Buffer);
void DRV_ISP_WdrSetMloadBuffer(DRV_ISP_HANDLE handle, ss_miu_addr_t u32Buffer);
void DRV_ISP_WdrSetLocalSizeEX(DRV_ISP_HANDLE handle, u16 u16Width, u16 u16Height, u8 u8BoxNum, u8 u8BoxToWinRatio);
int DRV_ISP_WdrMultipleFrameEnable(DRV_ISP_HANDLE handle, MS_BOOL bEnable);
int DRV_ISP_WdrTrigger1stFrame(DRV_ISP_HANDLE handle);
unsigned int DRV_ISP_GetYuvPipeId(void);
unsigned int DRV_ISP_VifGetHdrChOffset(void);
unsigned int DRV_ISP_VifGetInputMask(DRV_ISP_HANDLE handle);
u32 DRV_ISP_VifSetInputMask(DRV_ISP_HANDLE handle, u32 ch, u32 OnOff);
u32 DRV_ISP_GetIspInputMask(DRV_ISP_HANDLE handle, u32 ch);
u32 DRV_ISP_SetIspInputMask(DRV_ISP_HANDLE handle, u32 ch, u32 OnOff, u32 u32ShadowEn, u32 uDisableTimeOut);
int DRV_ISP_WdrClkEnable(DRV_ISP_HANDLE handle, u32 OnOff);
int DRV_ISP_EnableHwRegShadow(DRV_ISP_HANDLE handle, unsigned int channel, MS_BOOL enable);
int DRV_ISP_HdrEngineEnable(DRV_ISP_HANDLE handle, MS_BOOL enable);
int DRV_ISP_HdrConfig(DRV_ISP_HANDLE handle, IspHdrCfg_t *ptIspHdrCfg);
int DRV_ISP_AwbStatsEnable(DRV_ISP_HANDLE handle, MS_BOOL enable);
int DRV_ISP_AwbGetStatsEnable(DRV_ISP_HANDLE handle, MS_BOOL *penable);
int DRV_ISP_AwbSetSourceSelect(DRV_ISP_HANDLE handle, ISP_AWB_SOURCE_SELECT_e eSource);
int DRV_ISP_AwbGetSourceSelect(DRV_ISP_HANDLE handle, ISP_AWB_SOURCE_SELECT_e *peSource);
int DRV_ISP_AwbStatisticConfigHdr(DRV_ISP_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr, ISP_AWB_SOURCE_SELECT_e eAwbSrcSel);
int DRV_ISP_HistoStatsEnable(DRV_ISP_HANDLE handle, MS_BOOL enable, int idx);
int DRV_ISP_HistoGetStatsEnable(DRV_ISP_HANDLE handle, MS_BOOL *penable, int idx);
int DRV_ISP_HistoGetSourceSelect(DRV_ISP_HANDLE handle, ISP_HISTO_SOURCE_SELECT_e *peSource, int idx);
int DRV_ISP_HistoStatisticConfigHdr(DRV_ISP_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr, ISP_HISTO_SOURCE_SELECT_e eHistoSrcSel, int idx);
void DRV_ISP_RdmaGetMiuReqParam(u32 nWidth, u32 nHeight, u8 *pMiuReqThrd, u8 *pMiuReqMax);
void DRV_ISP_WdmaGetMiuReqParam(u16 nNode, u16 nIsRingMode, u16 nIsAutoMode, u8 *pMiuReqThrd, u8 *pMiuReqMax);
int DRV_ISP_InsideLdcInit(DRV_ISP_HANDLE handle, IspInsideLdcInfo_t *info);
int DRV_ISP_InsideLdcDeinit(DRV_ISP_HANDLE handle, IspInsideLdcInfo_t *info);
int DRV_ISP_InsideLdcConfig(DRV_ISP_HANDLE handle, IspInsideLdcInfo_t *info);
int DRV_ISP_InsideLdcSetEn(DRV_ISP_HANDLE handle, IspInsideLdcInfo_t *info, MS_BOOL bEn);
int DRV_ISP_InsideLdcGetParamCur(DRV_ISP_HANDLE handle, IspInsideLdcParam_t *pstParam);
int DRV_ISP_DatagenConfig(DRV_ISP_HANDLE handle, MS_BOOL bIsFrameMode, u32 u32Width, u32 u32Height, MS_BOOL bIsSnrYuvIn, MS_BOOL bEnable, u32 u32DataOrder);
int DRV_ISP_ModulePrepare(DRV_ISP_HANDLE handle, IspPipeModule_e eIspModuleId, void *pData);
int DRV_ISP_ModuleConfirm(DRV_ISP_HANDLE handle, IspPipeModule_e eIspModuleId, void *pData);
int DRV_ISP_ModuleDown(DRV_ISP_HANDLE handle, IspPipeModule_e eIspModuleId, void *pData);

typedef struct _stTnrDscAttr stTnrRingAttr;
DrvIspHandle_t g_stDrvIspHnd[1];

int DRV_ISP_IsHwPost3dnr(void)
{
    return HalIspIsHwPost3DNR();
}

int DRV_ISP_GetHwStatisticsBufferSize(void)
{
    int s32Val;

    s32Val = HalIspHwStatisticsMemSize();
    return (s32Val + 0x3fU) & 0xffffffc0;
}

int DRV_ISP_AssignHwStatisticsBuffer(DRV_ISP_HANDLE handle, ss_miu_addr_t nMiuAddr, void *pVirt, u32 nSize)
{
    u64 u64Val;

    u64Val = nMiuAddr + 15;
    *(u32 *)&(((DrvIspHandle_t *)handle)->stDrvIspStatsBuf).uIspStatsPhys = (u32)u64Val & 0xfffffff0;
    *(int *)((int)&(((DrvIspHandle_t *)handle)->stDrvIspStatsBuf).uIspStatsPhys + 4) = (int)(u64Val >> 0x20);
    (((DrvIspHandle_t *)handle)->stDrvIspStatsBuf).pIspStatsVirt = pVirt;
    HalIspHwStatisticsBuffAddrAssign(((DrvIspHandle_t *)handle)->hHalIspHnd, pVirt, u64Val & 0xfffffffffffffff0);
    return 0;
}

int DRV_ISP_GetAllStatsRefBufFromLayout(DRV_ISP_HANDLE handle, IspAllStats_t *pInfo)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    if (isp == NULL || pInfo == NULL)
        return -1;

    pInfo->pAE0 = HalIspHwStatisticsGetBuffInfoAE(isp->hHalIspHnd, 0);
    pInfo->pAE1 = HalIspHwStatisticsGetBuffInfoAE(isp->hHalIspHnd, 1);
    pInfo->pAWB = HalIspHwStatisticsGetBuffInfoAWB(isp->hHalIspHnd, 0);
    pInfo->pHisto0 = HalIspHwStatisticsGetBuffInfoHisto(isp->hHalIspHnd, 0);
    pInfo->pHisto1 = HalIspHwStatisticsGetBuffInfoHisto(isp->hHalIspHnd, 1);
    pInfo->pAF = HalIspHwStatisticsGetBuffInfoAF(isp->hHalIspHnd, 0);
    pInfo->pAWB_short_frame = HalIspHwStatisticsGetBuffInfoAWB(isp->hHalIspHnd, 1);
    pInfo->pHisto0_Short_Frame = HalIspHwStatisticsGetBuffInfoHisto(isp->hHalIspHnd, 2);
    pInfo->pRGBIR = HalIspHwStatisticsGetBuffInfoRgbir(isp->hHalIspHnd, 0);
    pInfo->pNE = HalIspHwStatisticsGetBuffInfoNE(isp->hHalIspHnd, 0);
    pInfo->pHistoVip = NULL;

    return 0;
}

int DRV_ISP_AssignAllStatsRefBuf(DRV_ISP_HANDLE handle, void *pVirt, IspAllStats_t *pInfo)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    if (pInfo == NULL)
        return -1;

    pInfo->pAE0 = HalIspHwStatisticsGetBuffInfoAE(isp->hHalIspHnd, 0) ? (void *)((u8 *)pVirt + HalIspHwStatisticsGetOffsetAE(0)) : NULL;
    pInfo->pAE1 = HalIspHwStatisticsGetBuffInfoAE(isp->hHalIspHnd, 1) ? (void *)((u8 *)pVirt + HalIspHwStatisticsGetOffsetAE(1)) : NULL;
    pInfo->pAWB = HalIspHwStatisticsGetBuffInfoAWB(isp->hHalIspHnd, 0) ? (void *)((u8 *)pVirt + HalIspHwStatisticsGetOffsetAWB(0)) : NULL;
    pInfo->pHisto0 = HalIspHwStatisticsGetBuffInfoHisto(isp->hHalIspHnd, 0) ? (void *)((u8 *)pVirt + HalIspHwStatisticsGetOffsetHisto(0)) : NULL;
    pInfo->pHisto1 = HalIspHwStatisticsGetBuffInfoHisto(isp->hHalIspHnd, 1) ? (void *)((u8 *)pVirt + HalIspHwStatisticsGetOffsetHisto(1)) : NULL;
    pInfo->pAF = HalIspHwStatisticsGetBuffInfoAF(isp->hHalIspHnd, 0) ? (void *)((u8 *)pVirt + HalIspHwStatisticsGetOffsetAF(0)) : NULL;
    pInfo->pAWB_short_frame = HalIspHwStatisticsGetBuffInfoAWB(isp->hHalIspHnd, 1) ? (void *)((u8 *)pVirt + HalIspHwStatisticsGetOffsetAWB(1)) : NULL;
    pInfo->pHisto0_Short_Frame = HalIspHwStatisticsGetBuffInfoHisto(isp->hHalIspHnd, 2) ? (void *)((u8 *)pVirt + HalIspHwStatisticsGetOffsetHisto(2)) : NULL;
    pInfo->pRGBIR = HalIspHwStatisticsGetBuffInfoRgbir(isp->hHalIspHnd, 0) ? (void *)((u8 *)pVirt + HalIspHwStatisticsGetOffsetRgbir(0)) : NULL;
    pInfo->pNE = HalIspHwStatisticsGetBuffInfoNE(isp->hHalIspHnd, 0) ? (void *)((u8 *)pVirt + HalIspHwStatisticsGetOffsetNE(0)) : NULL;
    pInfo->pHistoVip = NULL;

    return 0;
}

void DRV_ISP_IspMaskIntAll(DRV_ISP_HANDLE handle)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    HalIspMaskIntAll(isp->hHalIspHnd);
}

void DRV_ISP_ClrCmdqIrq(DRV_ISP_HANDLE handle, u32 u32Event)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    HalIspClrCmdqIrq(isp->hHalIspHnd, u32Event);
}

void DRV_ISP_MaskCmdqIrq(DRV_ISP_HANDLE handle, u32 u32Event, MS_BOOL bEn)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    HalIspMaskCmdqIrq(isp->hHalIspHnd, u32Event, bEn);
}

void DRV_ISP_ForceCmdqIrq(DRV_ISP_HANDLE handle, u32 u32Event, MS_BOOL bEn)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    HalIspForceCmdqIrq(isp->hHalIspHnd, u32Event, bEn);
}

void DRV_ISP_PollCmdqIrq(DRV_ISP_HANDLE handle, u32 u32Event, u32 u32PollTime)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    HalIspPollCmdqIrq(isp->hHalIspHnd, u32Event, u32PollTime);
}

void DRV_ISP_PollCmdqRegValue(DRV_ISP_HANDLE handle, u32 u32Event, u32 nValue, u32 nMask, u32 u32PollTime)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    HalIspPollCmdqRegValue(isp->hHalIspHnd, u32Event, nValue, nMask, u32PollTime);
}

int DRV_ISP_RegisterCallback(DRV_ISP_HANDLE handle, DrvIspCbType_e eID, DrvIspCallback fpCB, void *pData)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    isp->stDrvIspCb[eID].fpCB = fpCB;
    isp->stDrvIspCb[eID].pData = pData;

    return 0;
}

DRV_ISP_HANDLE DRV_ISP_GetHandle(u32 nDevId)
{
    return g_stDrvIspHnd + nDevId;
}

DRV_ISP_HANDLE DRV_ISP_Open(u32 nDevId)
{

    ISPMID_DBG("[%s][%d] oooooooooooooooooooo >>>>>>>>>>\n", __FUNCTION__, nDevId);
    if ((nDevId != 0))
    {
        ISPMID_ERR("ERROR!!! [%s] nDevId %d over COMMON_ISP_DEV_MAX %d\n", __FUNCTION__, nDevId, 1);
    }
    CamOsMemset(g_stDrvIspHnd, 0, 0x78);
    HalIspInit(0, &g_stDrvIspHnd[0].hHalIspHnd);
    ISPMID_DBG("[%s] Dev ID = %d Hal=0x%x\n", __FUNCTION__, 0, g_stDrvIspHnd[0].hHalIspHnd);
    HalIspInitSwIfWdma(g_stDrvIspHnd[0].hHalIspHnd);
    return g_stDrvIspHnd;
}

void DRV_ISP_Close(u32 nDevId, DRV_ISP_HANDLE handle)
{
    if (handle != (DRV_ISP_HANDLE)0)
    {
        HalIspDeinitSwIfWdma(((DrvIspHandle_t *)handle)->hHalIspHnd);
        HalIspDeinit(((DrvIspHandle_t *)handle)->hHalIspHnd);
        return;
    }
    return;
}

int DRV_ISP_ResetByFlag(u32 nDevId, MS_U32 u32ResetFlag)
{
    void *hal;
    u32 *pResetFlag;
    int s32Val;

    hal = g_stDrvIspHnd[0].hHalIspHnd;
    if (nDevId == 0)
    {
        HalIspPrintDebugInfo(g_stDrvIspHnd[0].hHalIspHnd);
        IspHalDbgRegDump(hal, 0);
        ISPMID_DBG("ISP Reset, flag = %d\n", u32ResetFlag);
        HalIspSetIrqResetIpFlag(0, u32ResetFlag & 0x7fff);
        HalIspSetIrqResetIpStatus(0, 0);
        pResetFlag = HalIspGetIrqResetIpFlag(0);
        HalIspIrqResetIpByFlag(0, hal, pResetFlag);
        s32Val = 0;
    }
    else
    {
        s32Val = -1;
    }
    return s32Val;
}

int DRV_ISP_Reset(u32 nDevId)
{
    int s32Val;

    s32Val = DRV_ISP_ResetByFlag(nDevId, 0x7fff);
    return s32Val;
}

int DRV_ISP_Resume(u32 nDevId)
{

    HalIspInitHw(g_stDrvIspHnd[nDevId].hHalIspHnd);
    HalIspEnableInt(g_stDrvIspHnd[nDevId].hHalIspHnd);
    HalIspIrqClearCounter(nDevId);
    ISPMID_DBG("[%d]===== [%s] =====\n", nDevId, __FUNCTION__);
    return 0;
}

int DRV_ISP_Suspend(u32 nDevId)
{

    if (g_stDrvIspHnd[nDevId].hHalIspHnd != (void *)0)
    {
        ISPMID_INFO(KERN_WARNING "===== [%s] =====\n", __FUNCTION__);
    }
    return 0;
}

int DRV_ISP_PowerOn(u32 nDevId, DRV_ISP_HANDLE handle, u8 FrameModeEn)
{
    u8 enable;
    HAL_ISP_HANDLE hnd;
    ISP_PIPE_e isp_pipe;

    hnd = ((DrvIspHandle_t *)handle)->hHalIspHnd;
    ISPMID_DBG("[%d]===== [%s] =====\n", nDevId, __FUNCTION__);
    isp_pipe = E_ISP_PIPE_0;
    while (true)
    {
        HalIspSwReset(hnd, isp_pipe, 0x01);
        HalIspSwReset(hnd, isp_pipe, 0);
        HalIspIrqResetSwIf(hnd, isp_pipe, 0x01);
        HalIspIrqResetSwIf(hnd, isp_pipe, 0);
        HalIspEnableIsp(hnd, isp_pipe, 0x01);
        if (isp_pipe != E_ISP_PIPE_0)
            break;
        isp_pipe = E_ISP_PIPE_1;
    }
    HalIspExtWdmaReset(hnd, 3);
    enable = (u8)isp_pipe;
    HalIspIsp2SclEnable(hnd, enable);
    HalIspDpcClkEnable(hnd, enable);
    HalIspWdrClkEnable(hnd, enable);
    HalIspTnrSwReset(hnd, enable);
    HalIspTnrSwReset(hnd, 0);
    HalIspDnrEngineClockEnable(hnd, 0, enable);
    HalIspDnrEngineEnable(hnd, 0, 0);
    HalIspTnrEngineEnable(hnd, 0);
    HalIspDnrEngineReset(hnd, 0, 3);
    HalIspIrqClearCounter(nDevId);
    return 0;
}

int DRV_ISP_PowerOff(u32 nDevId, DRV_ISP_HANDLE handle, u8 FrameModeEn)
{
    HAL_ISP_HANDLE hnd;

    hnd = ((DrvIspHandle_t *)handle)->hHalIspHnd;
    HalIspInputMaskRegShadow(hnd, 0, 0);
    HalIspInputMask(hnd, 0, 0x01);
    HalIspInputMaskRegShadow(hnd, 1, 0);
    HalIspInputMask(hnd, 1, 0x01);
    HalIspMaskInt1(hnd, 0x400);
    HalIspSwReset(hnd, E_ISP_PIPE_0, 0x01);
    HalIspSwReset(hnd, E_ISP_PIPE_0, 0);
    HalIspSwReset(hnd, E_ISP_PIPE_1, 0x01);
    HalIspSwReset(hnd, E_ISP_PIPE_1, 0);
    HalIspIsp2SclEnable(hnd, 0);
    HalIspDpcClkEnable(hnd, 0);
    HalIspWdrClkEnable(hnd, 0);
    HalIspEnableIsp(hnd, E_ISP_PIPE_0, 0);
    HalIspEnableIsp(hnd, E_ISP_PIPE_1, 0);
    HalIspRdmaReset(hnd, E_ISP_DMA_PIPE0, 3);
    HalIspRdmaReset(hnd, E_ISP_DMA_PIPE1, 3);
    HalIspDma420SwReset(hnd, 0x01);
    HalIspDma420SwReset(hnd, 0);
    HalIspTnrSwReset(hnd, 0x01);
    HalIspTnrSwReset(hnd, 0);
    return 0;
}


int DRV_ISP_InitHw(DRV_ISP_HANDLE handle)
{
    HAL_ISP_HANDLE hnd;

    hnd = ((DrvIspHandle_t *)handle)->hHalIspHnd;
    HalIspLatchMode(hnd, 0);
    HalIspSwReset(hnd, E_ISP_PIPE_0, 0x01);
    HalIspSwReset(hnd, E_ISP_PIPE_0, 0);
    HalIspEnableIsp(hnd, E_ISP_PIPE_0, 0);
    HalIspSwReset(hnd, E_ISP_PIPE_1, 0x01);
    HalIspSwReset(hnd, E_ISP_PIPE_1, 0);
    HalIspEnableIsp(hnd, E_ISP_PIPE_1, 0);
    HalIspRotationSwReset(hnd, 0x01);
    HalIspRotationSwReset(hnd, 0);
    HalIspEnableDblBuf(hnd, E_ISP_PIPE_0, 0);
    HalIspEnableDblBuf(hnd, E_ISP_PIPE_1, 0);
    HalIspSenFmtConv(hnd, E_SEN_10TO12_11200);
    HalIspIqEnable(hnd, 0, 0);
    HalIspIqEnable(hnd, 4, 0);
    HalIspIqEnable(hnd, 5, 0);
    HalIspIqEnable(hnd, 7, 0);
    HalIspIqEnable(hnd, 8, 0);
    HalIspIqEnable(hnd, 9, 0);
    HalIspIqEnable(hnd, 10, 0);
    HalIspIqEnable(hnd, 11, 0);
    HalIspIqEnable(hnd, 13, 0);
    HalIspIqEnable(hnd, 14, 0);
    HalIspIqEnable(hnd, 0x11, 0);
    HalIspIqEnable(hnd, 0x13, 0);
    HalIspIqEnable(hnd, 0x14, 0);
    HalIspIqEnable(hnd, 0x15, 0);
    HalIspIqEnable(hnd, 0x16, 0);
    HalIspRdmaEnable(hnd, E_ISP_DMA_PIPE0, 0);
    HalIspRdmaEnable(hnd, E_ISP_DMA_PIPE1, 0);
    HalIspWmuxSrc(hnd, E_ISP_PIPE_0, E_ISP_WMUX_ISP);
    HalIspWmuxSrc(hnd, E_ISP_PIPE_1, E_ISP_WMUX_ISP);
    HalIspInitReg(hnd);
    return 0;
}

int DRV_ISP_3aStatisticDisable(DRV_ISP_HANDLE handle)
{
    HAL_ISP_HANDLE hnd;

    hnd = ((DrvIspHandle_t *)handle)->hHalIspHnd;
    HalIspAfStatsEnable(hnd, 0);
    HalIspAwbStatsEnable(hnd, 0);
    HalIspAeStatsEnable(hnd, 0);
    HalIspHistoStatsEnable(hnd, 0, 0);
    HalIspHistoStatsEnable(hnd, 0, 1);
    HalIspRgbirStatsEnable(hnd, 0);
    return 0;
}

int DRV_ISP_SetHistoAttr(DRV_ISP_HANDLE handle, u32 InWidth, u32 InHeight, ISP_HISTO_ATTR *pAttr, ISP_HISTO_WIN *pStaWin)
{
    u64 u64Val;
    u16 u16Val;
    u32 u32Val;
    int s32Val;
    u32 u32Val2;
    HAL_ISP_HANDLE hnd;

    hnd = ((DrvIspHandle_t *)handle)->hHalIspHnd;
    if ((InWidth < 0x78) || (InHeight < 5))
    {
        ISPMID_ERR("[%s] Image W/H(%d, %d) is smaller than (%d, %d)!!!\n", __FUNCTION__, InWidth, InHeight, 0x78, 5);
        s32Val = -1;
    }
    else
    {
        pAttr->acc_sft = 0;
        u32Val = InHeight;
        if (InWidth < 0xa00)
        {
            u32Val = 0xcccccccd;
        }
        pAttr->u2BlkNum_x = 0x80;
        pAttr->u2BlkNum_y = 0x5a;
        u32Val2 = 0x5a;
        if (InWidth < 0xa00)
        {
            u64Val = (u64)u32Val;
            u32Val = (u32)(InWidth * u64Val);
            u32Val2 = (u32)(InWidth * u64Val >> 0x24);
            pAttr->u2BlkNum_x = (u16)u32Val2;
        }
        if (InHeight < 0x5a)
        {
            pAttr->u2BlkNum_y = (u16)InHeight;
        }
        u16Val = ((InWidth) / (pAttr->u2BlkNum_x));
        pAttr->u2BlkSize_x = u16Val;
        u16Val = ((InHeight) / (pAttr->u2BlkNum_y));
        pAttr->u2Blk_h_offset = 0;
        pAttr->u2Blk_v_offset = 0;
        pAttr->u2BlkSize_y = u16Val;
        HalIspHistoSetAttr(hnd, pAttr);
        pStaWin->u2Stawin_x_offset = 0;
        pStaWin->u2Stawin_y_offset = 0;
        s32Val = 0;
        pStaWin->u2Stawin_x_size = pAttr->u2BlkNum_x;
        pStaWin->u2Stawin_y_size = pAttr->u2BlkNum_y;
    }
    return s32Val;
}

int DRV_ISP_SetHistoWins(DRV_ISP_HANDLE handle, ISP_HISTO_WIN *pHistoWin, int idx)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    if (pHistoWin == NULL)
        return 0;

    return HalIspHistoSetWins(isp->hHalIspHnd, pHistoWin, idx);
}

int DRV_ISP_GetHistoWins(DRV_ISP_HANDLE handle, ISP_HISTO_WIN *pHistoWin, int idx)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    if (pHistoWin == NULL)
        return 0;

    return HalIspHistoGetWins(isp->hHalIspHnd, pHistoWin, idx);
}

int DRV_ISP_SetAfRoiMode(DRV_ISP_HANDLE handle, HAL_ISP_AF_ROI_MODE_e mode, u32 vertical_block_number)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfSetRoiMode(isp->hHalIspHnd, mode, vertical_block_number);
}

int DRV_ISP_GetAfRoiMode(DRV_ISP_HANDLE handle, volatile HAL_ISP_AF_ROI_MODE_e *pmode, u32 *pvertical_block_number)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfGetRoiMode(isp->hHalIspHnd, pmode, pvertical_block_number);
}

int DRV_ISP_SetAfBnr(DRV_ISP_HANDLE handle, const IspAfBnr_t *pData)
{
    int s32Val;

    s32Val = HalIspAfSetBnr(((DrvIspHandle_t *)handle)->hHalIspHnd, pData);
    return s32Val;
}

int DRV_ISP_GetAfBnr(DRV_ISP_HANDLE handle, volatile IspAfBnr_t *pData)
{
    int s32Val;

    s32Val = HalIspAfGetBnr(((DrvIspHandle_t *)handle)->hHalIspHnd, pData);
    return s32Val;
}





int DRV_ISP_SetAfYParam(DRV_ISP_HANDLE handle, u8 r, u8 g, u8 b)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfSetYParam(isp->hHalIspHnd, r, g, b);
}

int DRV_ISP_GetAfYParam(DRV_ISP_HANDLE handle, u8 *r, u8 *g, u8 *b)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfGetYParam(isp->hHalIspHnd, r, g, b);
}

int DRV_ISP_SetAfSource(DRV_ISP_HANDLE handle, u8 *source)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfSourceSelect(isp->hHalIspHnd, *source);
}

int DRV_ISP_GetAfSource(DRV_ISP_HANDLE handle, u8 *select)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfGetSourceSelect(isp->hHalIspHnd, select);
}

int DRV_ISP_SetAeSource(DRV_ISP_HANDLE handle, u8 *source)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAeSourceSelect(isp->hHalIspHnd, *source);
}

int DRV_ISP_SetAwbSource(DRV_ISP_HANDLE handle, u8 *source)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAwbSourceSelect(isp->hHalIspHnd, *source);
}

int DrvIspSetHistoSource(DRV_ISP_HANDLE handle, u8 *source)
{
    int s32Val;

    s32Val = HalIspHistoSourceSelect(((DrvIspHandle_t *)handle)->hHalIspHnd, (u32)*source);
    return s32Val;
}

int DRV_ISP_SetAfWin(DRV_ISP_HANDLE handle, const ISP_AF_WIN *pAfWin, int idx, u32 nWidth, u32 nHeight, u8 af_src, u8 gmode_en)
{
    ISP_AF_WIN win;
    u32 u32Val;
    u32 u32Val2;
    HAL_ISP_HANDLE hnd;
    u32 u32Val3;
    u32 u32Val4;
    int s32Val;
    int s32Val2;

    u32Val4 = pAfWin->x_end;
    u32Val3 = pAfWin->y_end;
    hnd = ((DrvIspHandle_t *)handle)->hHalIspHnd;
    s32Val = pAfWin->x_start;
    s32Val2 = pAfWin->y_start;
    u32Val = pAfWin->x_start;
    u32Val2 = pAfWin->y_start;
    win.y_start = u32Val2;
    win.x_start = u32Val;
    if ((nWidth <= u32Val4) || (nHeight <= u32Val3))
    {
        ISPMID_ERR("[%s] AfWin_changed(%d):%d, %d, %d, %d, ~W:%d, H:%d~\n", __FUNCTION__, idx, s32Val, s32Val2, u32Val4, u32Val3, nWidth, nHeight);
        if (u32Val4 < nWidth)
        {
            u32Val4 = pAfWin->x_end;
        }
        else
        {
            u32Val4 = nWidth - 2;
        }
        if (u32Val3 < nHeight)
        {
            u32Val3 = pAfWin->y_end;
        }
        else
        {
            u32Val3 = nHeight - 2;
        }
    }
    win.x_end = u32Val4;
    win.y_end = u32Val3;
    s32Val = HalIspAfSetWins(hnd, win, idx, af_src, gmode_en);
    return s32Val;
}



int DRV_ISP_3aStatisticConfig(DRV_ISP_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr)
{
    MS_BOOL enable;
    MS_BOOL enable_00;
    u16 u16Val;
    s16 s16Val;
    u32 nHeight;
    MS_BOOL enable_01;
    u16 u16Val2;
    SEN_RGBIR RGBIR_ID;
    int s32Val;
    u32 nWidth;
    HAL_ISP_HANDLE hnd;
    u16 u16Val3;
    IspInOutAttr_t *pVal;
    MS_BOOL enable_02;
    int s32Val2;
    MS_U32 stMSU32;
    MS_U32 stMSU322;
    MS_U32 stMSU323;
    MS_U32 stMSU324;
    ISP_HISTO_WIN stISPHISTOWIN;
    ISP_HISTO_ATTR stISPHISTOATTR;
    RECT_t stRECT;
    RECT_t stRECT2;
    IspRgbirWin_t stIspRgbirWin;

    stMSU32 = (ptIspInOutAttr->tCrop).w;
    stMSU322 = (ptIspInOutAttr->tCrop).h;
    hnd = ((DrvIspHandle_t *)handle)->hHalIspHnd;
    u16Val2 = ptIspInOutAttr->u16IQWidth;
    u16Val = ptIspInOutAttr->u16IQHeight;
    if ((handle == (DRV_ISP_HANDLE)0) || (hnd == (HAL_ISP_HANDLE)0))
    {
        return -1;
    }
    stMSU323 = stMSU32;
    stMSU324 = stMSU322;
    HalIsp3AStatisticConfig(hnd, ptIspInOutAttr, &stRECT, &stRECT2, &stMSU32, &stMSU322, &stMSU323, &stMSU324);
    RGBIR_ID = ptIspInOutAttr->eSnrRgbIrId;
    if (RGBIR_ID == RGBIR_NONE)
    {
        HalIspSenRgbirFmt(hnd, RGBIR_R0);
    }
    else
    {
        HalIspSenRgbirFmt(hnd, RGBIR_ID);
        u16Val3 = (u16Val2 >> 8) * 2 - 1;
        HalIspIqWbgLscAlscSrcSel(hnd, 0x01);
        stIspRgbirWin.blk_width = u16Val3;
        stIspRgbirWin.roi_x_offset = 0;
        stIspRgbirWin.roi_x_size = 0x7f;
        stIspRgbirWin.roi_y_offset = 0;
        stIspRgbirWin.roi_y_size = 0x59;
        stIspRgbirWin.blk_x_offset = 0;
        stIspRgbirWin.blk_y_offset = 0;
        s16Val = ((u16Val) / (0xb4));
        u16Val2 = s16Val * 2 - 1;
        stIspRgbirWin.blk_height = u16Val2;
        s32Val = u16Val2 + 1;
        stIspRgbirWin.roi_div = 0x40000 / (u16Val3 * s32Val + s32Val);
        HalIspRgbirSetWins(hnd, &stIspRgbirWin);
    }
    HalIspRgbirStatsEnable(hnd, RGBIR_ID != RGBIR_NONE);
    if (ptIspInOutAttr->_bIsDomainYUV == 0)
    {
        enable = ptIspInOutAttr->bAeEnable;
        enable_00 = ptIspInOutAttr->bAwbEnable;
        enable_01 = ptIspInOutAttr->bAfEnable;
        enable_02 = enable;
        if (ptIspInOutAttr->u8ThermalIrMode != 0)
        {
            enable_02 = 0x01;
        }
        if (enable != 0)
        {
            DRV_ISP_SetAeWin(handle, &ptIspInOutAttr->tAeWin, &stRECT, &ptIspInOutAttr->tAeWinCropMax);
        }
        HalIspAeStatsEnable(hnd, enable);
        DRV_ISP_SetAwbWin(handle, (ISP_AWB_WIN *)&ptIspInOutAttr->tAwbWin, &stRECT2,
                          &ptIspInOutAttr->tAwbWinCropMax);
        HalIspAeAwbStatsMode(hnd, E_AEAWB_MODE_CONT);
        HalIspAwbStatsEnable(hnd, enable_00);
        DRV_ISP_SetHistoAttr(handle, stMSU32, stMSU322, &stISPHISTOATTR, &stISPHISTOWIN);
        HalIspHistoSetWins(hnd, &stISPHISTOWIN, 0);
        HalIspHistoSetWins(hnd, &stISPHISTOWIN, 1);
        HalIspHistoStatsEnable(hnd, enable_02, 0);
        HalIspHistoStatsEnable(hnd, enable_02, 1);
        if (stMSU323 < 5)
        {
            return 0;
        }
        if (stMSU324 < 5)
        {
            return 0;
        }
        (ptIspInOutAttr->tAfWin).u32InWidth = stMSU323;
        (ptIspInOutAttr->tAfWin).u32InHeight = stMSU324;
        HalIspAfFilterAttrConfig(hnd, ptIspInOutAttr);
        HalIspAfFilterSqConfig(hnd, ptIspInOutAttr);
        HalIspAfBnrConfig(hnd, ptIspInOutAttr);
        HalIspAfYParamConfig(hnd, ptIspInOutAttr);
        HalIspAfPreFilterConfig(hnd, ptIspInOutAttr);
        HalIspAfFirFilterConfig(hnd, ptIspInOutAttr);
        HalIspAfYMapConfig(hnd, ptIspInOutAttr);
        HalIspAfLdgConfig(hnd, ptIspInOutAttr);
        HalIspAfPeakModeConfig(hnd, ptIspInOutAttr);
        HalIspAfGModeConfig(hnd, ptIspInOutAttr);
        pVal = ptIspInOutAttr;
        s32Val = 0;
        do
        {
            nWidth = (ptIspInOutAttr->tAfWin).u32InWidth;
            nHeight = (ptIspInOutAttr->tAfWin).u32InHeight;
            ISP_PART(stIspRgbirWin, u32, 0) = nWidth * (pVal->tAfWin).AfSubWin[0].x_start >> 10;
            ISP_PART(stIspRgbirWin, u32, 12) = nHeight * (pVal->tAfWin).AfSubWin[0].y_end >> 10;
            ISP_PART(stIspRgbirWin, u32, 8) = nWidth * (pVal->tAfWin).AfSubWin[0].x_end >> 10;
            ISP_PART(stIspRgbirWin, u32, 4) = nHeight * (pVal->tAfWin).AfSubWin[0].y_start >> 10;
            s32Val2 = s32Val + 1;
            DRV_ISP_SetAfWin(handle, (ISP_AF_WIN *)&stIspRgbirWin, s32Val, nWidth, nHeight,
                             ptIspInOutAttr->u8AfSource, (ptIspInOutAttr->tAfGMode).gmode_en);
            pVal = (IspInOutAttr_t *)&(pVal->tCrop).y;
            s32Val = s32Val2;
        } while (s32Val2 != 0x10);
        DRV_ISP_SetAfRoiMode(handle, (u32)(ptIspInOutAttr->tAfWin).u16AfRoiMode,
                             (u32)(ptIspInOutAttr->tAfWin).u16VerticalBlockNum);
    }
    else
    {
        HalIspAeStatsEnable(hnd, 0);
        HalIspAwbStatsEnable(hnd, 0);
        HalIspHistoStatsEnable(hnd, 0, 0);
        HalIspHistoStatsEnable(hnd, 0, 1);
        enable_01 = 0;
    }
    HalIspAfStatsEnable(hnd, enable_01);
    return 0;
}

int DRV_ISP_GetAfWin(DRV_ISP_HANDLE handle, ISP_AF_WIN *pAfWin, int idx)
{
    int s32Val;

    if (pAfWin != (ISP_AF_WIN *)0)
    {
        s32Val = HalIspAfGetWins(((DrvIspHandle_t *)handle)->hHalIspHnd, pAfWin, idx);
        return s32Val;
    }
    return 0;
}

int DRV_ISP_SetAfFilterAttr(DRV_ISP_HANDLE handle, const IspAfFilterAttr_t *paf_filter_attr)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfSetFilterAttr(isp->hHalIspHnd, paf_filter_attr);
}

int DRV_ISP_GetAfFilterAttr(DRV_ISP_HANDLE handle, volatile IspAfFilterAttr_t *paf_filter_attr)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfGetFilterAttr(isp->hHalIspHnd, paf_filter_attr);
}

int DRV_ISP_SetAfFilterSq(DRV_ISP_HANDLE handle, const IspAfFilterSq_t *paf_filtersq)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfSetFilterSq(isp->hHalIspHnd, paf_filtersq);
}

int DRV_ISP_GetAfFilterSq(DRV_ISP_HANDLE handle, volatile IspAfFilterSq_t *paf_filtersq)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfGetFilterSq(isp->hHalIspHnd, paf_filtersq);
}

int DRV_ISP_SetAfPreFilter(DRV_ISP_HANDLE handle, const IspAfPreFilter_t *pData)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfSetPreFilter(isp->hHalIspHnd, pData);
}

int DRV_ISP_GetAfPreFilter(DRV_ISP_HANDLE handle, volatile IspAfPreFilter_t *pData)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfGetPreFilter(isp->hHalIspHnd, pData);
}

inline int DRV_ISP_SetAfFirFilter(DRV_ISP_HANDLE handle, const IspAfFirFilter_t *pData)
{
    return 0;
}

int DRV_ISP_GetAfFirFilter(DRV_ISP_HANDLE handle, volatile IspAfFirFilter_t *pData)
{
    return 0;
}

int DRV_ISP_SetAfYMap(DRV_ISP_HANDLE handle, const IspAfYMap_t *pData)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfSetYMap(isp->hHalIspHnd, pData);
}

int DRV_ISP_GetAfYMap(DRV_ISP_HANDLE handle, volatile IspAfYMap_t *pData)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfGetYMap(isp->hHalIspHnd, pData);
}

int DRV_ISP_SetAfLdg(DRV_ISP_HANDLE handle, const IspAfLdg_t *pData)
{
    int s32Val;

    s32Val = HalIspAfSetLdg(((DrvIspHandle_t *)handle)->hHalIspHnd, pData);
    return s32Val;
}

int DRV_ISP_GetAfLdg(DRV_ISP_HANDLE handle, volatile IspAfLdg_t *pData)
{
    int s32Val;

    s32Val = HalIspAfGetLdg(((DrvIspHandle_t *)handle)->hHalIspHnd, pData);
    return s32Val;
}

int DRV_ISP_SetAfPeakMode(DRV_ISP_HANDLE handle, const IspAfPeakMode_t *pData)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfSetPeakMode(isp->hHalIspHnd, pData);
}

int DRV_ISP_GetAfPeakMode(DRV_ISP_HANDLE handle, volatile IspAfPeakMode_t *pData)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAfGetPeakMode(isp->hHalIspHnd, pData);
}

int DRV_ISP_SetAfGMode(DRV_ISP_HANDLE handle, const IspAfGMode_t *pData)
{
    return 0;
}

int DRV_ISP_GetAfGMode(DRV_ISP_HANDLE handle, volatile IspAfGMode_t *pData)
{
    return 0;
}

int DRV_ISP_3dnrManualSwingRounderEnable(DRV_ISP_HANDLE handle, MS_BOOL bEn)
{
    return 0;
}

int DRV_ISP_3dnrAutoSwingRounderEnable(DRV_ISP_HANDLE handle, MS_BOOL bEn)
{
    return 0;
}

u32 DRV_ISP_TnrGetBufSize(IspDnrAttr_t *ptDnrAttr)
{
    u32 u32Val;
    u32 u32Val2;

    u32Val2 = 0;
    if (ptDnrAttr != (IspDnrAttr_t *)0)
    {
        u32Val = HalIspTnrGetBufSize((u32)ptDnrAttr->u16InWidth, (u32)ptDnrAttr->u16InHeight,
                                     ptDnrAttr->eCompressLevel);
        u32Val2 = (u32Val + 0x3f) & 0xffffffc0;
    }
    return u32Val2;
}

int DRV_ISP_TnrEngineInit(DRV_ISP_HANDLE handle, IspMotionAttr_t *pMotionAttr, Isp3dnrCompressLevel_e eDnrCompressLevel, MS_BOOL bIsFrameMode, MS_BOOL b1stInit)
{
    u32 u32Val;
    u32 u32Val2;
    u32 u32Val3;
    u32 u32Val4;
    u32 u32Val5;
    u32 u32Val6;
    HAL_ISP_HANDLE hnd;

    hnd = ((DrvIspHandle_t *)handle)->hHalIspHnd;
    u32Val = HalIspTnrSetFrameAddress(hnd, pMotionAttr->u32MotBaseRdmaAddr, pMotionAttr->u32MotBaseWdmaAddr,
                                      pMotionAttr->bRingMode);
    u32Val2 = HalIspTnrWdmaSetEn(hnd, pMotionAttr->bDnrEnable);
    u32Val3 = HalIspTnrRdmaSetEn(hnd, pMotionAttr->bDnrEnable);
    u32Val4 = HalIspTnrSetRdmaConfig(hnd, pMotionAttr, eDnrCompressLevel);
    u32Val5 = HalIspTnrSetWdmaConfig(hnd, pMotionAttr, eDnrCompressLevel);
    u32Val6 = HalIspTnrEngineConfig(hnd, eDnrCompressLevel, pMotionAttr->bDnrEnable);
    return u32Val6 | u32Val | u32Val2 | u32Val3 | u32Val4 | u32Val5;
}

int DRV_ISP_TnrEngineDeInit(DRV_ISP_HANDLE handle)
{
    u32 u32Val;
    u32 u32Val2;
    u32 u32Val3;
    HAL_ISP_HANDLE hnd;

    hnd = ((DrvIspHandle_t *)handle)->hHalIspHnd;
    u32Val = HalIspTnrWdmaSetEn(hnd, 0);
    u32Val2 = HalIspTnrRdmaSetEn(hnd, 0);
    u32Val3 = HalIspTnrEngineEnable(hnd, 0);
    return u32Val3 | u32Val | u32Val2;
}

int DRV_ISP_TnrEngineEnable(DRV_ISP_HANDLE handle, MS_BOOL bEn)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspTnrEngineEnable(isp->hHalIspHnd, bEn);
}

int DRV_ISP_TnrEngineUpdate(DRV_ISP_HANDLE handle, Isp3dnrCompressLevel_e eDnrCompressLevel, u32 u32FrameCount)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspTnrEngineUpdate(isp->hHalIspHnd, eDnrCompressLevel, u32FrameCount);
}

int DRV_ISP_DnrEngineClockEnable(DRV_ISP_HANDLE handle, u32 dnr_engine, MS_BOOL dnr_enable)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspDnrEngineClockEnable(isp->hHalIspHnd, dnr_engine, dnr_enable);
}

int DRV_ISP_DnrEngineTrigger1stFrame(DRV_ISP_HANDLE handle, u32 dnr_engine, MS_BOOL dnr_enable)
{
    int s32Val;

    if (dnr_enable != 0)
    {
        s32Val = HalIspDnrTrigger1stFrame(((DrvIspHandle_t *)handle)->hHalIspHnd, dnr_engine);
        return s32Val;
    }
    s32Val = HalIspDnrEngineReset(((DrvIspHandle_t *)handle)->hHalIspHnd, 0, 3);
    return s32Val;
}

int DRV_ISP_DnrEngineEnable(DRV_ISP_HANDLE handle, u32 dnr_engine, MS_BOOL dnr_enable)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    HAL_ISP_HANDLE hal = isp->hHalIspHnd;
    int s32RetVal = 0;

    if (dnr_enable)
        s32RetVal |= HalIspDnrEngineEnable(hal, dnr_engine, 1);
    else
        s32RetVal |= HalIspDnrEngineEnable(hal, dnr_engine, 0);

    return s32RetVal;
}

int DRV_ISP_DnrEngineInit(DRV_ISP_HANDLE handle, u32 dnr_engine, IspDnrAttr_t *DnrAttr)
{
    u32 u32Val;
    u32 u32Val2;
    u32 u32Val3;
    u32 u32Val4;
    u32 u32Val5;
    u32 u32Val6;
    u32 u32Val7;
    HAL_ISP_HANDLE hnd;

    hnd = ((DrvIspHandle_t *)handle)->hHalIspHnd;
    u32Val = HalIspDnrSetInputImageResolution(hnd, dnr_engine, DnrAttr->u16InWidth, DnrAttr->u16InHeight);
    u32Val2 = HalIspDnrCompressBitDepth(hnd, dnr_engine, DnrAttr->eCompressLevel, DnrAttr->u16InWidth);
    u32Val3 = HalIspDnrSetHistoryFrameAddress(hnd, dnr_engine, DnrAttr->u32HistBaseAddr);
    u32Val4 = HalIspDnrSetReferenceFrameAddress(hnd, dnr_engine, DnrAttr->u32RefBaseRdmaAddr, DnrAttr->u32RefBaseWdmaAddr, 0);
    u32Val5 = HalIspDnrPreHistDsSelect(hnd, dnr_engine, DnrAttr->ePreHistDS, DnrAttr->u16InWidth);
    u32Val6 = HalIspDnrSetRdmaConfig(hnd, dnr_engine, DnrAttr->u16InWidth, DnrAttr->u16InHeight, DnrAttr->eCompressLevel, DnrAttr->ePreHistDS, 0, 0);
    u32Val7 = HalIspDnrSetWdmaConfig(hnd, dnr_engine, DnrAttr->u16InWidth, DnrAttr->u16InHeight, DnrAttr->eCompressLevel, DnrAttr->ePreHistDS, 0, 0);
    return u32Val7 | u32Val | u32Val2 | u32Val3 | u32Val4 | u32Val5 | u32Val6;
}

int DRV_ISP_DnrEngineDeInit(DRV_ISP_HANDLE handle, u32 dnr_engine)
{
    int s32RetVal = 0;

    s32RetVal |= DRV_ISP_DnrEngineEnable(handle, dnr_engine, 0);

    return s32RetVal;
}

u32 DRV_ISP_3dnrGetRefBufSize(IspDnrAttr_t *ptDnrAttr)
{
    u32 u32Val;
    u32 u32Val2;

    u32Val2 = 0;
    if (ptDnrAttr != (IspDnrAttr_t *)0)
    {
        u32Val = HalIsp3dnrGetRefBufSizeByLevel((u32)ptDnrAttr->u16InWidth, (u32)ptDnrAttr->u16InHeight,
                                                ptDnrAttr->eCompressLevel);
        u32Val2 = (u32Val + 0x3f) & 0xffffffc0;
    }
    return u32Val2;
}

u32 DRV_ISP_3dnrGetHistBufSize(IspDnrAttr_t *ptDnrAttr)
{
    u32 u32Val;
    u32 u32Val2;

    u32Val2 = 0;
    if (ptDnrAttr != (IspDnrAttr_t *)0)
    {
        u32Val = HalIsp3dnrGetHistBufSize((u32)ptDnrAttr->u16InWidth, (u32)ptDnrAttr->u16InHeight,
                                          ptDnrAttr->ePreHistDS);
        u32Val2 = (u32Val + 0x3f) & 0xffffffc0;
    }
    return u32Val2;
}

int DRV_ISP_RotEngineInit(u32 nDevId, DRV_ISP_HANDLE handle, IspRotAttr_t *RotAttr)
{
    MS_BOOL enable;
    u32 u32Val;
    u32 u32Val2;
    u32 u32Val3;
    u32 u32Val4;
    HAL_ISP_HANDLE hnd;

    hnd = ((DrvIspHandle_t *)handle)->hHalIspHnd;
    enable = HalIsp3DnrRotEngineIsTrue(RotAttr->eRotType);
    u32Val = HalIspRotDirection(hnd, RotAttr->eRotType);
    if (enable != 0)
    {
        u32Val2 = HalIspRotBitDepth(hnd, RotAttr->eBitDepth, RotAttr->u16InWidth);
        u32Val3 = HalIspRotRdmaMiuReqNum(hnd, RotAttr->u8MiuReqNum);
        u32Val4 = HalIspRotRdmaMiuReqCycle(hnd, RotAttr->u8MiuReqCycle);
        u32Val = u32Val | u32Val2 | u32Val3 | u32Val4;
    }
    u32Val2 = HalIspRotEngineEnable(hnd, enable);
    u32Val3 = HalIspRotRdmaEnable(hnd, enable);
    return u32Val3 | u32Val | u32Val2;
}

int DRV_ISP_RotEngineDeInit(DRV_ISP_HANDLE handle)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    HAL_ISP_HANDLE hal = isp->hHalIspHnd;
    int s32RetVal = 0;

    s32RetVal |= HalIspRotDirection(hal, eIspRotationType_0);
    s32RetVal |= HalIspRotSetRdmaRingMode(hal, 0, 1);
    s32RetVal |= HalIspRotRdmaEnable(hal, 0);
    s32RetVal |= HalIspRotEngineEnable(hal, 0);

    return s32RetVal;
}

int DRV_ISP_RotEngineInitEx(u32 nDevId, DRV_ISP_HANDLE handle, IspRotAttr_t *ptRotAttr, IspRotParam_t *ptIspRotParam_t)
{
    MS_BOOL enable;
    u32 u32Val;
    u32 u32Val2;
    u32 u32Val3;
    u32 u32Val4;
    HAL_ISP_HANDLE hnd;

    hnd = ((DrvIspHandle_t *)handle)->hHalIspHnd;
    u32Val = HalIspRotDmaMiuReqParam(hnd);
    u32Val2 = HalIspRotDirection(hnd, ptRotAttr->eRotType);
    u32Val3 = HalIspRotConfig(hnd, ptRotAttr, ptIspRotParam_t);
    enable = HalIspRotEngineMode(ptRotAttr->eRotType);
    u32Val4 = HalIspRotEngineEnable(hnd, enable);
    return u32Val4 | u32Val | u32Val2 | u32Val3;
}

u32 DRV_ISP_RotCalBufSize(IspRotParam_t *ptIspRotParam_t, u16 u16IsRealTimeMode, u16 u16IsCalClockCost)
{
    u32 u32Val;

    u32Val = HalIspRotCalBufSize(ptIspRotParam_t, u16IsRealTimeMode, u16IsCalClockCost);
    return (u32Val + 0x3f) & 0xffffffc0;
}

void DRV_ISP_RotReleaseBufSize(IspRotParam_t *ptIspRotParam_t)
{
    HalIspRotReleaseBufSize(ptIspRotParam_t);
}

u32 DRV_ISP_MotionCalBufSize(u32 u32InWidth, u32 u32InHeight)
{
    return HalIspMotionCalRefBufSize(u32InWidth, u32InHeight);
}

u8 DRV_ISP_MotionRdmaGetMiuReqNum(void)
{
    return HalIspMotionRdmaGetMiuReqNum();
}

int DRV_ISP_MotionEngineDeInit(DRV_ISP_HANDLE handle)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    HAL_ISP_HANDLE hal = isp->hHalIspHnd;

    return HalIspMotionEnable(hal, 0);
}

MS_BOOL DRV_ISP_NeIsSupported(void)
{
    return HalIspNeIsSupported();
}

u32 DRV_ISP_NeCalBufSize(void)
{
    u32 u32Val;

    u32Val = HalIspNeCalRefBufSize();
    return (u32Val + 0x3f) & 0xffffffc0;
}

int DRV_ISP_NeEngineDeInit(DRV_ISP_HANDLE handle)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;
    HAL_ISP_HANDLE hal = isp->hHalIspHnd;

    return HalIspNeEnable(hal, 0);
}

u32 DRV_ISP_WdrGetBigBufSize(void)
{
    return HalIspWdrGetBigBufSize();
}

u32 DrvIspWdrGetSmallLv2BufSize(void)
{
    return 0;
}

u32 DrvIspWdrGetSmallLv3BufSize(void)
{
    return 0;
}

u32 DRV_ISP_WdrGetSmallBufSize(void)
{
    u32 u32Val;

    u32Val = HalIspWdrGetSmallBufSize();
    return (u32Val + 0x3f) & 0xffffffc0;
}

void DRV_ISP_WdrSetBigBaseAddr(DRV_ISP_HANDLE handle, ss_miu_addr_t u32Buffer)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    HalIspWdrSetBigBaseAddr(isp->hHalIspHnd, u32Buffer);
}

void DRV_ISP_WdrSetSmallBaseAddr(DRV_ISP_HANDLE handle, ss_miu_addr_t u32Buffer)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    HalIspWdrSetSmallBaseAddr(isp->hHalIspHnd, u32Buffer);
}

void DRV_ISP_WdrSetMloadBuffer(DRV_ISP_HANDLE handle, ss_miu_addr_t u32Buffer)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    HalIspWdrSetMloadBuffer(isp->hHalIspHnd, u32Buffer);
}

void DRV_ISP_WdrSetLocalSizeEX(DRV_ISP_HANDLE handle, u16 u16Width, u16 u16Height, u8 u8BoxNum, u8 u8BoxToWinRatio)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspWdrSetLocalSizeEX(isp->hHalIspHnd, u16Width, u16Height, u8BoxNum, u8BoxToWinRatio);
}

int DRV_ISP_WdrMultipleFrameEnable(DRV_ISP_HANDLE handle, MS_BOOL bEnable)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspWdrMultipleFrameEnable(isp->hHalIspHnd, bEnable);
}

int DRV_ISP_WdrTrigger1stFrame(DRV_ISP_HANDLE handle)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    if (isp->hHalIspHnd == NULL)
        return -1;

    return HalIspWdrTrigger1stFrame(isp->hHalIspHnd);
}

unsigned int DRV_ISP_GetYuvPipeId(void)
{
    return HalIspGetYuvPipeId();
}

unsigned int DRV_ISP_VifGetHdrChOffset(void)
{
    return HalIspVifGetHdrChOffset();
}

unsigned int DRV_ISP_VifGetInputMask(DRV_ISP_HANDLE handle)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspVifGetSensorMask(isp->hHalIspHnd);
}

u32 DRV_ISP_VifSetInputMask(DRV_ISP_HANDLE handle, u32 ch, u32 OnOff)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspVifSensorMask(isp->hHalIspHnd, ch, OnOff);
}

u32 DRV_ISP_GetIspInputMask(DRV_ISP_HANDLE handle, u32 ch)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspGetInputMask(isp->hHalIspHnd, ch);
}

u32 DRV_ISP_SetIspInputMask(DRV_ISP_HANDLE handle, u32 ch, u32 OnOff, u32 u32ShadowEn, u32 uDisableTimeOut)
{
    MS_BOOL bVal;
    u8 u8Val;
    u8 u8Val2;
    u32 u32Val;
    HAL_ISP_HANDLE hnd;
    u32 u32Val2;

    hnd = ((DrvIspHandle_t *)handle)->hHalIspHnd;
    if (u32ShadowEn == 0)
    {
        HalIspInputMaskRegShadow(hnd, ch, 0x01);
        HalIspInputMask(hnd, ch, (MS_BOOL)OnOff);
        u32Val2 = uDisableTimeOut;
        while (((bVal = HalIspGetInputMask(hnd, ch), bVal == 0 ||
                                                         (bVal = HalIspGetRawIspIdle(hnd), bVal == 0)) &&
                (u32Val2 != 0)))
        {
            CamOsMsSleep(1);
            if (uDisableTimeOut != 0)
            {
                u32Val2--;
            }
        }
        u32Val = IspLogGetEn();
        if (u32Val & 1)
        {
            u8Val = HalIspGetInputMask(hnd, ch);
            u8Val2 = HalIspGetRawIspIdle(hnd);
            CamOsPrintf("[%s] Ch=%d(M%d,D%d)\n", __FUNCTION__, ch, (u32)u8Val, (u32)u8Val2);
        }
    }
    HalIspInputMaskRegShadow(hnd, ch, (MS_BOOL)u32ShadowEn);
    u8Val = HalIspInputMask(hnd, ch, (MS_BOOL)OnOff);
    return (u32)u8Val;
}

int DRV_ISP_WdrClkEnable(DRV_ISP_HANDLE handle, u32 OnOff)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspWdrClkEnable(isp->hHalIspHnd, OnOff);
}

int DRV_ISP_EnableHwRegShadow(DRV_ISP_HANDLE handle, unsigned int channel, MS_BOOL enable)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspEnableDblBuf(isp->hHalIspHnd, E_ISP_PIPE_0, enable);
}

int DRV_ISP_HdrEngineEnable(DRV_ISP_HANDLE handle, MS_BOOL enable)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspHdrEnable(isp->hHalIspHnd, enable);
}

int DRV_ISP_HdrConfig(DRV_ISP_HANDLE handle, IspHdrCfg_t *ptIspHdrCfg)
{
    return 0;
}

int DRV_ISP_AwbStatsEnable(DRV_ISP_HANDLE handle, MS_BOOL enable)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAwbStatsEnable(isp->hHalIspHnd, enable);
}

int DRV_ISP_AwbGetStatsEnable(DRV_ISP_HANDLE handle, MS_BOOL *penable)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAwbGetStatsEnable(isp->hHalIspHnd, penable);
}

int DRV_ISP_AwbSetSourceSelect(DRV_ISP_HANDLE handle, ISP_AWB_SOURCE_SELECT_e eSource)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAwbSourceSelect(isp->hHalIspHnd, eSource);
}

int DRV_ISP_AwbGetSourceSelect(DRV_ISP_HANDLE handle, ISP_AWB_SOURCE_SELECT_e *peSource)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspAwbGetSourceSelect(isp->hHalIspHnd, peSource);
}

int DRV_ISP_HistoStatsEnable(DRV_ISP_HANDLE handle, MS_BOOL enable, int idx)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspHistoStatsEnable(isp->hHalIspHnd, enable, idx);
}

int DRV_ISP_HistoGetStatsEnable(DRV_ISP_HANDLE handle, MS_BOOL *penable, int idx)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspHistoGetStatsEnable(isp->hHalIspHnd, penable, idx);
}

int DRV_ISP_HistoGetSourceSelect(DRV_ISP_HANDLE handle, ISP_HISTO_SOURCE_SELECT_e *peSource, int idx)
{
    DrvIspHandle_t *isp = (DrvIspHandle_t *)handle;

    return HalIspHistoGetSourceSelect(isp->hHalIspHnd, peSource, idx);
}

void DRV_ISP_RdmaGetMiuReqParam(u32 nWidth, u32 nHeight, u8 *pMiuReqThrd, u8 *pMiuReqMax)
{
    HalIspRdmaGetMiuReqParam(nWidth, nHeight, pMiuReqThrd, pMiuReqMax);
}

void DRV_ISP_WdmaGetMiuReqParam(u16 nNode, u16 nIsRingMode, u16 nIsAutoMode, u8 *pMiuReqThrd, u8 *pMiuReqMax)
{
    HalIspWdmaGetMiuReqParam(nNode, nIsRingMode, nIsAutoMode, pMiuReqThrd, pMiuReqMax);
}

int DRV_ISP_InsideLdcInit(DRV_ISP_HANDLE handle, IspInsideLdcInfo_t *info)
{
    void *pVal;
    HAL_ISP_HANDLE hnd;
    u32 u32Val;

    hnd = ((DrvIspHandle_t *)handle)->hHalIspHnd;
    u32Val = 0;
    if ((info->IspLdcPrivData == (void *)0) &&
        (HalIspInsideLdcGetInfoSize(hnd, &u32Val), u32Val != 0))
    {
        pVal = CamOsMemAlloc(u32Val);
        info->IspLdcPrivData = pVal;
        HalIspInsideLdcSetEn(hnd, 0);
        return 0;
    }
    return -1;
}

int DRV_ISP_InsideLdcDeinit(DRV_ISP_HANDLE handle, IspInsideLdcInfo_t *info)
{
    int s32Val;

    if (info->IspLdcPrivData == (void *)0)
    {
        s32Val = -1;
    }
    else
    {
        CamOsMemRelease(info->IspLdcPrivData);
        s32Val = 0;
        info->IspLdcPrivData = (void *)0;
    }
    return s32Val;
}

int DRV_ISP_InsideLdcConfig(DRV_ISP_HANDLE handle, IspInsideLdcInfo_t *info)
{
    int s32Val;
    HAL_ISP_HANDLE hnd;

    hnd = ((DrvIspHandle_t *)handle)->hHalIspHnd;
    if (info->IspLdcPrivData == (void *)0)
    {
        s32Val = -1;
    }
    else
    {
        HalIspInsideLdcSetParam(hnd, info->stParam);
        HalIspInsideLdcSetSize(hnd, *info);
        HalIspInsideLdcSetCrop(hnd, *info);
        s32Val = 0;
    }
    return s32Val;
}

int DRV_ISP_InsideLdcSetEn(DRV_ISP_HANDLE handle, IspInsideLdcInfo_t *info, MS_BOOL bEn)
{
    int s32Val;

    if (info->IspLdcPrivData == (void *)0)
    {
        s32Val = -1;
    }
    else
    {
        HalIspInsideLdcSetEn(((DrvIspHandle_t *)handle)->hHalIspHnd, bEn);
        s32Val = 0;
    }
    return s32Val;
}

int DRV_ISP_ModulePrepare(DRV_ISP_HANDLE handle, IspPipeModule_e eIspModuleId, void *pData)
{
    MS_U32 u32ModuleId;
    HAL_ISP_HANDLE hnd;

    hnd = ((DrvIspHandle_t *)handle)->hHalIspHnd;
    switch (eIspModuleId)
    {
    case E_ISP_MODULE_HDR:
        u32ModuleId = 0x20;
        break;
    case E_ISP_MODULE_ROT:
        u32ModuleId = 4;
        break;
    default:
        return -1;
    case E_ISP_MODULE_3DNR:
        u32ModuleId = 1;
        break;
    case E_ISP_MODULE_WDR:
        u32ModuleId = 8;
        break;
    case E_ISP_MODULE_TNR:
        u32ModuleId = 2;
        break;
    case E_ISP_MODULE_DMA420:
        u32ModuleId = 0x10;
        break;
    case E_ISP_MODULE_RDMA:
        HalIspMcgRdmaClkSetEn(hnd, (MS_U32)pData, 0x01);
        u32ModuleId = (u32)pData | 0x80000000;
        goto next;
    case E_ISP_MODULE_WDMA:
        HalIspMcgWdmaClkSetEn(hnd, (MS_U32)pData, 0x01);
        u32ModuleId = (u32)pData | 0x40000000;
        goto next;
    }
    HalIspMcgMoudleClkSetEn(hnd, u32ModuleId, 0x01);
next:
    HalIspMcgGateCtrl(hnd, u32ModuleId, 0);
    return 0;
}

int DRV_ISP_ModuleConfirm(DRV_ISP_HANDLE handle, IspPipeModule_e eIspModuleId, void *pData)
{
    MS_U32 u32ModuleId;

    switch (eIspModuleId)
    {
    case E_ISP_MODULE_HDR:
        u32ModuleId = 0x20;
        break;
    case E_ISP_MODULE_ROT:
        u32ModuleId = 4;
        break;
    default:
        return -1;
    case E_ISP_MODULE_3DNR:
        u32ModuleId = 1;
        break;
    case E_ISP_MODULE_WDR:
        u32ModuleId = 8;
        break;
    case E_ISP_MODULE_TNR:
        u32ModuleId = 2;
        break;
    case E_ISP_MODULE_DMA420:
        u32ModuleId = 0x10;
        break;
    case E_ISP_MODULE_RDMA:
        u32ModuleId = (u32)pData | 0x80000000;
        break;
    case E_ISP_MODULE_WDMA:
        u32ModuleId = (u32)pData | 0x40000000;
    }
    HalIspMcgGateCtrl(((DrvIspHandle_t *)handle)->hHalIspHnd, u32ModuleId, 0x01);
    return 0;
}

int DRV_ISP_ModuleDown(DRV_ISP_HANDLE handle, IspPipeModule_e eIspModuleId, void *pData)
{
    MS_U32 u32ModuleId;
    HAL_ISP_HANDLE hnd;

    hnd = ((DrvIspHandle_t *)handle)->hHalIspHnd;
    switch (eIspModuleId)
    {
    case E_ISP_MODULE_HDR:
        u32ModuleId = 0x20;
        break;
    case E_ISP_MODULE_ROT:
        u32ModuleId = 4;
        break;
    default:
        return -1;
    case E_ISP_MODULE_3DNR:
        u32ModuleId = 1;
        break;
    case E_ISP_MODULE_WDR:
        u32ModuleId = 8;
        break;
    case E_ISP_MODULE_TNR:
        u32ModuleId = 2;
        break;
    case E_ISP_MODULE_DMA420:
        u32ModuleId = 0x10;
        break;
    case E_ISP_MODULE_RDMA:
        HalIspMcgGateCtrl(hnd, (u32)pData | 0x80000000, 0x01);
        HalIspMcgRdmaClkSetEn(hnd, (MS_U32)pData, 0);
        return 0;
    case E_ISP_MODULE_WDMA:
        HalIspMcgGateCtrl(hnd, (u32)pData | 0x40000000, 0x01);
        HalIspMcgWdmaClkSetEn(hnd, (MS_U32)pData, 0);
        return 0;
    }
    HalIspMcgGateCtrl(hnd, u32ModuleId, 0x01);
    HalIspMcgMoudleClkSetEn(hnd, u32ModuleId, 0);
    return 0;
}

int DRV_ISP_ApplyShadow(DRV_ISP_HANDLE handle, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, ISP_SHAD_ENUM BlkInd)
{
    u32 u32Val;

    switch (BlkInd)
    {
    case SHAD_DECOMP:
        HalIspApplyDECOMP(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_NR3D:
        u32Val = 0;
        goto next;
    case SHAD_NR3D_P1:
        u32Val = 1;
    next:
        HalIspApply3DNR(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT, u32Val);
        break;
    case SHAD_FPN:
        HalIspApplyFPN(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_FPN_P1:
        HalIspApplyFPNP1(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_OBC:
        HalIspApplyOBC(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        HalIspApplyOBCb(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_OBC_P1:
        HalIspApplyOBCP1(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_GAMA_16to16_ISP:
        HalIspApplyGama16to16Isp(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_GAMA_C2C_P1_ISP:
        HalIspApplyGamaC2CP1(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_LSC:
        HalIspApplyLSC(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_LSC_P1:
        HalIspApplyLSCP1(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_ALSC:
        HalIspApplyALSC(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_ALSC_P1:
        HalIspApplyALSCP1(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_HDR:
        HalIspApplyHDR(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_DPC:
        HalIspApplyDPC(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_GE:
        HalIspApplyGE(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_ANTICT:
        HalIspApplyANTICT(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_RGBIR:
        HalIspApplyRgbir(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_WDRLOC:
        HalIspApplyWdrLoc(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_SpikeNR:
        HalIspApplySpikeNR(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_SDC:
        HalIspApplySDC(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_DM:
        HalIspApplyDM(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_CCM:
        HalIspApplyCCM(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_HSV:
        HalIspApplyHSV(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_GAMA_C2A_ISP:
        HalIspApplyGammaC2A(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_R2Y:
        HalIspApplyR2Y(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_WDRTBL:
        HalIspApplyWdrTbl(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_NR3D_NE:
        u32Val = 0;
        goto next2;
    case SHAD_NR3D_NE_P1:
        u32Val = 1;
    next2:
        HalIspApply3dnrNe(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT, u32Val);
        break;
    case SHAD_XNR:
        HalIspApplyXNR(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_YEE:
        HalIspApplyYEE(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_SIIR:
        HalIspApplySIIR(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_PFC:
        HalIspApplyPFC(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_LCE:
        HalIspApplyLCE(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_DLC:
        HalIspApplyDLC(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_UVC:
        HalIspApplyUVC(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_IXC:
        HalIspApplyIXC(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_FCC:
        HalIspApplyFCC(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_ACK:
        HalIspApplyACK(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_ADJUV:
        HalIspApplyAdjUv(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_MXNR:
        HalIspApplyMXNR(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_YUVGAMA:
        HalIspApplyYuvGama(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_YCUVM10:
        HalIspApplyYCUVM10(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_COLORTRANS:
        HalIspApplyColorTrans(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_GAMA_16to12:
        HalIspApplyGama16to12(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_GAMA_12to16:
        HalIspApplyGama12to16(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_BNR:
        HalIspApplyBnr(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_GNR:
        HalIspApplyGnr(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_UVM:
        HalIspApplyUVM(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_DARKSHADING:
        HalIspApplyDS(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_YEE1:
        HalIspApplyYEE1(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_YCCT:
        HalIspApplyYCCT(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, E_ISP_SHAD_INIT);
        break;
    case SHAD_DOBC:
        HalIspApplyDOBC0(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, 0);
        HalIspApplyDOBC1(((DrvIspHandle_t *)handle)->hHalIspHnd, pIspShd, pIspShdPerFrame, 0);
        break;
    default:
        break;
    }
    return 0;
}

int DRV_ISP_ApplyDGain(DRV_ISP_HANDLE handle, IqWbgCfg_t *pWbg, u32 u32gain_p0, u32 u32gain_p0_ex, u32 u32gain_p1, u32 u32gain_post, u32 nGainGroup)
{
    HAL_ISP_HANDLE hnd = ((DrvIspHandle_t *)handle)->hHalIspHnd;

    if (nGainGroup & 0x2)
    {
        HalIspAeSetDgainP0(hnd, u32gain_p0 != 0, u32gain_p0, u32gain_p0_ex != 0, u32gain_p0_ex);
        HalIspAeSetDgainP1(hnd, u32gain_p1 != 0, u32gain_p1);
    }
    if (nGainGroup & 0x8)
    {
        HalIspIqWbgCfg(hnd, pWbg);
        HalIspAeSetDgainPost(hnd, 1, u32gain_post);
    }
    return 0;
}

int DRV_ISP_SetAeWin(DRV_ISP_HANDLE handle, ISP_AE_WIN *pAeWin, const RECT_t *pCropRect, const RECT_t *pCropMax)
{
    HAL_ISP_HANDLE hnd = ((DrvIspHandle_t *)handle)->hHalIspHnd;
    ISP_AE_WIN win;
    u32 nBlkNumX;
    u32 nBlkNumY;

    if (pCropRect->w < 60 || pCropRect->h < 40)
    {
        ISPMID_ERR("[%s] Image W/H(%d, %d) is smaller than (%d, %d)!!!\n", __FUNCTION__, pCropRect->w, pCropRect->h, 60, 40);
        return -1;
    }
    if (pCropRect->x + pCropRect->w > pCropMax->w || pCropRect->y + pCropRect->h > pCropMax->h)
    {
        ISPMID_ERR("[%s] Image W/H(%d, %d) is greater than (%d, %d)!!!\n", __FUNCTION__, pCropRect->w, pCropRect->h, pCropMax->w, pCropMax->h);
        return -1;
    }
    nBlkNumX = pAeWin->u2BlkNum_x;
    nBlkNumY = pAeWin->u2BlkNum_y;
    if (nBlkNumX == 0)
    {
        nBlkNumX = 128;
    }
    if (pCropRect->w < nBlkNumX * 10)
    {
        nBlkNumX = (u16)(pCropRect->w / 10);
        pAeWin->u2BlkNum_x = nBlkNumX;
    }
    if (nBlkNumY == 0)
    {
        nBlkNumY = 90;
    }
    if (pCropRect->h < nBlkNumY * 8)
    {
        nBlkNumY = (u16)(pCropRect->h / 8);
        pAeWin->u2BlkNum_y = nBlkNumY;
    }
    win.u2BlkNum_x = nBlkNumX;
    win.u2BlkNum_y = nBlkNumY;
    win.u2BlkSize_x = pCropRect->w / nBlkNumX;
    win.u2BlkSize_y = pCropRect->h / nBlkNumY;
    win.u2BlkOfst_h = pCropRect->x + ((pCropRect->w % nBlkNumX + 1) >> 1);
    win.u2BlkOfst_v = pCropRect->y + ((pCropRect->h % nBlkNumY + 1) >> 1);
    return HalIspAeSetWin(hnd, win);
}

int DRV_ISP_SetAwbWin(DRV_ISP_HANDLE handle, ISP_AWB_WIN *pAwbWin, const RECT_t *pCropRect, const RECT_t *pCropMax)
{
    HAL_ISP_HANDLE hnd = ((DrvIspHandle_t *)handle)->hHalIspHnd;
    ISP_AWB_WIN win;
    u32 nBlkNum;

    if (pCropRect->w < 60 || pCropRect->h < 40)
    {
        ISPMID_ERR("[%s] Image W/H(%d, %d) is smaller than (%d, %d)!!!\n", __FUNCTION__, pCropRect->w, pCropRect->h, 60, 40);
        return -1;
    }
    if (pCropRect->x + pCropRect->w > pCropMax->w || pCropRect->y + pCropRect->h > pCropMax->h)
    {
        ISPMID_ERR("[%s] Image W/H(%d, %d) is greater than (%d, %d)!!!\n", __FUNCTION__, pCropRect->w, pCropRect->h, pCropMax->w, pCropMax->h);
        return -1;
    }
    nBlkNum = (u16)(pCropRect->w / 10);
    win.u2BlkNum_x = nBlkNum > 127 ? 128 : nBlkNum;
    pAwbWin->u2BlkNum_x = win.u2BlkNum_x;
    nBlkNum = pCropRect->h > 8 ? (u16)(pCropRect->h / 8) : 1;
    win.u2BlkNum_y = nBlkNum > 89 ? 90 : nBlkNum;
    pAwbWin->u2BlkNum_y = win.u2BlkNum_y;
    win.u2BlkVaild_x = pAwbWin->u2BlkVaild_x ? pAwbWin->u2BlkVaild_x : 4;
    win.u2BlkVaild_y = pAwbWin->u2BlkVaild_y ? pAwbWin->u2BlkVaild_y : 2;
    win.u2BlkValidLowLux_x = pAwbWin->u2BlkValidLowLux_x ? pAwbWin->u2BlkValidLowLux_x : 10;
    win.u2BlkValidLowLux_y = pAwbWin->u2BlkValidLowLux_y ? pAwbWin->u2BlkValidLowLux_y : 8;
    win.AccEnhanceRatio = pAwbWin->AccEnhanceRatio ? pAwbWin->AccEnhanceRatio : 1;
    return HalIspAwbSetWin(hnd, *pCropRect, win);
}

int DRV_ISP_TnrRingChnSwitch(DRV_ISP_HANDLE handle, u32 nChnId)
{
    return 0;
}
