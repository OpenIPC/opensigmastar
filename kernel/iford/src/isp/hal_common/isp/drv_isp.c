#include "cam_os_wrapper.h"
#include "../iford/iford_reg_isp0.h"
#include "../iford/iford_reg_isp1.h"
#include "../iford/iford_reg_isp2.h"
#include "../iford/iford_reg_isp_af1.h"
#include "../iford/iford_reg_isp_af.h"
#include "../iford/iford_reg_isp_alsc.h"
#include "../iford/iford_reg_isp_ci.h"
#include "../iford/iford_reg_isp_ct_spk.h"
#include "../iford/iford_reg_isp_decomp.h"
#include "../iford/iford_reg_isp_dnr00.h"
#include "../iford/iford_reg_isp_dnr01.h"
#include "../iford/iford_reg_isp_dnr02.h"
#include "../iford/iford_reg_isp_dnr03.h"
#include "../iford/iford_reg_isp_dnr04.h"
#include "../iford/iford_reg_isp_dnr05.h"
#include "../iford/iford_reg_isp_dnr06.h"
#include "../iford/iford_reg_isp_dnr07.h"
#include "../iford/iford_reg_isp_dobc.h"
#include "../iford/iford_reg_isp_dpc.h"
#include "../iford/iford_reg_isp_ee.h"
#include "../iford/iford_reg_isp_fbcd.h"
#include "../iford/iford_reg_isp_gain1.h"
#include "../iford/iford_reg_isp_hdr1.h"
#include "../iford/iford_reg_isp_hdr.h"
#include "../iford/iford_reg_isp_tnr.h"
#include "../iford/iford_reg_isp_log.h"
#include "../iford/iford_reg_isp_lsc.h"
#include "../iford/iford_reg_isp_mlnr0.h"
#include "../iford/iford_reg_isp_mlnr1.h"
#include "../iford/iford_reg_isp_mload.h"
#include "../iford/iford_reg_isp_patgen.h"
#include "../iford/iford_reg_isp_pxl0.h"
#include "../iford/iford_reg_isp_pxl1.h"
#include "../iford/iford_reg_isp_rgbir.h"
#include "../iford/iford_reg_isp_rot.h"
#include "../iford/iford_reg_isp_shp0.h"
#include "../iford/iford_reg_isp_sta.h"
#include "../iford/iford_reg_isp_tnr_log.h"
#include "../iford/iford_reg_isp_wdr0.h"
#include "../iford/iford_reg_isp_wdr1.h"
#include "../iford/iford_reg_isp_wdr2.h"
#include "../iford/iford_reg_isp_wdr3.h"
#include "../iford/iford_reg_isp_wdr4.h"
#include "../iford/iford_reg_isp_wdr5.h"
#include "../iford/iford_reg_isp_wdr6.h"
#include "../iford/iford_reg_isp_xnr.h"
#include "../iford/iford_reg_isp_xvr2.h"
#include "../iford/iford_reg_isp_xvr.h"
#include "../iford/iford_reg_isp_yee0.h"
#include "../iford/iford_reg_isp_yee10.h"
#include "../iford/iford_reg_isp_yee11.h"
#include "../iford/iford_reg_isp_yee12.h"
#include "../iford/iford_reg_isp_yee1.h"
#include "../iford/iford_reg_isp_yee2.h"
#include "../iford/iford_reg_isp_yuv0.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "../iford/hal_isp_af.h"
#include "mi_sys_datatype.h"
#include "../drv_ms_isp_general.h"
#include "../iford/hal_isp.h"
#include "../iford/hal_isp_shadow.h"
#include "../iford/hal_mload.h"
#include "../drv_isp_shadow.h"
#include "../drv_isp.h"
#include "../drv_isp_private.h"
#include "../iford/hal_interrupt_handler.h"
#include "../isplog.h"
#include "../iford/hal_isp_private.h"

struct _stTnrDscAttr
{
    ss_miu_addr_t u32WdmaBaseAddr;
    ss_miu_addr_t u32WdmaCurAddr;
    u32 u32WdmaCurPos;
    ss_miu_addr_t u32RdmaBaseAddr;
    ss_miu_addr_t u32RdmaCurAddr;
    u32 u32RdmaCurPos;
    u32 u32ExtRingHeight;
    u32 u32RingBufferHeight;
    u32 u32ImgHeight;
    u32 u32DscHeight;
    MS_BOOL bEnable;
    u32 u32RingPos;
    u32 u32RenewDelay;
};

int DRV_ISP_ApplyShadow(DRV_ISP_HANDLE handle, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, ISP_SHAD_ENUM BlkInd);
int DrvIspApplyHdrRatio(DRV_ISP_HANDLE handle, u32 u32HdrRatio);
int DRV_ISP_ApplyDGain(DRV_ISP_HANDLE handle, u32 u32gain_p0_pre, u32 u32gain_p0, u32 u32gain_p1, u32 u32gain_post, u32 nGainGroup);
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
int DRV_ISP_SetAfFirFilter(DRV_ISP_HANDLE handle, const IspAfFirFilter_t *pData);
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
    u32 uVar1;

    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("[%s][%d] oooooooooooooooooooo >>>>>>>>>>\n","DRV_ISP_Open",nDevId);
    if ((nDevId != 0) && (uVar1 = IspLogGetEn(), (int)(uVar1 << 0x1e) < 0))
        CamOsPrintf("ERROR!!! [%s] nDevId %d over COMMON_ISP_DEV_MAX %d\n","DRV_ISP_Open",nDevId,1);
    CamOsMemset(g_stDrvIspHnd,0,0x80);
    HalIspInit(0,&g_stDrvIspHnd[0].hHalIspHnd);
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("[%s] Dev ID = %d Hal=0x%x\n","DRV_ISP_Open",0,(u32)g_stDrvIspHnd[0].hHalIspHnd);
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
    u32 uVar1;
    u32 *pResetFlag;
    int iVar2;

    hal = g_stDrvIspHnd[0].hHalIspHnd;
    if (nDevId == 0)
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1f) < 0)
            CamOsPrintf("ISP Reset, flag = %d\n",u32ResetFlag);
        HalIspSetIrqResetIpFlag(0,u32ResetFlag & 0x7fff);
        HalIspSetIrqResetIpStatus(0,0);
        pResetFlag = HalIspGetIrqResetIpFlag(0);
        HalIspIrqResetIpByFlag(0,hal,pResetFlag);
        iVar2 = 0;
    }
    else
        iVar2 = -1;
    return iVar2;
}

int DRV_ISP_Reset(u32 nDevId)
{
    int s32Val;

    s32Val = DRV_ISP_ResetByFlag(nDevId, 0x7fff);
    return s32Val;
}

int DRV_ISP_Resume(u32 nDevId)
{

    HalIspDisableInt(g_stDrvIspHnd[nDevId].hHalIspHnd);
    HalIspInitHw(g_stDrvIspHnd[nDevId].hHalIspHnd);
    HalIspIrqClearCounter(nDevId);
    ISPMID_DBG("[%d]===== [%s] =====\n", nDevId, __FUNCTION__);
    return 0;
}

int DRV_ISP_Suspend(u32 nDevId)
{
    u32 uVar1;

    if (g_stDrvIspHnd[nDevId].hHalIspHnd != (HAL_ISP_HANDLE)0x0)
    {
        HalIspDisableInt(g_stDrvIspHnd[nDevId].hHalIspHnd);
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1c) < 0)
            CamOsPrintf("\0014===== [%s] =====\n","DRV_ISP_Suspend");
    }
    return 0;
}

int DRV_ISP_PowerOn(u32 nDevId, DRV_ISP_HANDLE handle, u8 FrameModeEn)
{
    u32 uVar1;
    IspHalHandle_t *hnd;
    ISP_PIPE_e isp_pipe;
    ISP_PIPE_e IVar2;
    DrvIspHandle_t *isp = (void *)handle;

    hnd = isp->hHalIspHnd;
    uVar1 = IspLogGetEn();
    if ((int)(uVar1 << 0x1f) < 0)
        CamOsPrintf("[%d]===== [%s] =====\n",nDevId,"DRV_ISP_PowerOn");
    isp_pipe = E_ISP_PIPE_0;
    do
    {
        HalIspSwReset(hnd,isp_pipe,1);
        HalIspSwReset(hnd,isp_pipe,0);
        HalIspIrqResetSwIf(hnd,isp_pipe,1);
        HalIspIrqResetSwIf(hnd,isp_pipe,0);
        IVar2 = isp_pipe + E_ISP_PIPE_1;
        HalIspEnableIsp(hnd,isp_pipe,1);
        isp_pipe = IVar2;
    } while (IVar2 != E_ISP_PIPE_MAX);
    HalIspExtWdmaReset(hnd,3);
    HalIspEnableInt(hnd);
    HalIspIsp2SclEnable(hnd,1);
    HalIspDpcClkEnable(hnd,1);
    HalIspWdrClkEnable(hnd,1);
    HalIspTnrSwReset(hnd,1);
    HalIspTnrSwReset(hnd,0);
    HalIspDnrEngineClockEnable(hnd,0,1);
    HalIspDnrEngineEnable(hnd,0,0);
    HalIspTnrEngineEnable(hnd,0);
    HalIspDnrEngineReset(hnd,0,3);
    HalIspIrqClearCounter(nDevId);
    return 0;
}

int DRV_ISP_PowerOff(u32 nDevId, DRV_ISP_HANDLE handle, u8 FrameModeEn)
{
    HAL_ISP_HANDLE hnd;
    ISP_PIPE_e isp_pipe;
    ISP_PIPE_e IVar1;

    hnd = *(HAL_ISP_HANDLE *)handle;
    HalIspInputMaskRegShadow(hnd,0,0);
    HalIspInputMaskRegShadow(hnd,1,0);
    HalIspInputMask(hnd,0,1);
    HalIspInputMask(hnd,1,1);
    isp_pipe = E_ISP_PIPE_0;
    do
    {
        HalIspSwReset(hnd,isp_pipe,1);
        IVar1 = isp_pipe + E_ISP_PIPE_1;
        HalIspSwReset(hnd,isp_pipe,0);
        isp_pipe = IVar1;
    } while (IVar1 != E_ISP_PIPE_MAX);
    HalIspIsp2SclEnable(hnd,0);
    HalIspDpcClkEnable(hnd,0);
    HalIspWdrClkEnable(hnd,0);
    HalIspEnableIsp(hnd,E_ISP_PIPE_0,0);
    HalIspEnableIsp(hnd,E_ISP_PIPE_1,0);
    HalIspEnableIsp(hnd,E_ISP_PIPE_2,0);
    HalIspRdmaReset(hnd,E_ISP_DMA_PIPE0,3);
    HalIspRdmaReset(hnd,E_ISP_DMA_PIPE1,3);
    HalIspDma420SwReset(hnd,1);
    HalIspDma420SwReset(hnd,0);
    HalIspTnrSwReset(hnd,1);
    HalIspTnrSwReset(hnd,0);
    HalIspHandShake2LDCConfig(hnd,0,0,0);
    return 0;
}

int DRV_ISP_InitHw(DRV_ISP_HANDLE handle)
{
    HAL_ISP_HANDLE hnd;
    ISP_PIPE_e isp_pipe;
    ISP_PIPE_e IVar1;

    hnd = *(HAL_ISP_HANDLE *)handle;
    HalIspLatchMode(hnd,0);
    isp_pipe = E_ISP_PIPE_0;
    do
    {
        HalIspSwReset(hnd,isp_pipe,1);
        HalIspSwReset(hnd,isp_pipe,0);
        IVar1 = isp_pipe + E_ISP_PIPE_1;
        HalIspEnableIsp(hnd,isp_pipe,0);
        isp_pipe = IVar1;
    } while (IVar1 != E_ISP_PIPE_MAX);
    HalIspRotationSwReset(hnd,1);
    HalIspRotationSwReset(hnd,0);
    HalIspEnableDblBuf(hnd,E_ISP_PIPE_0,0);
    HalIspEnableDblBuf(hnd,E_ISP_PIPE_1,0);
    HalIspSenFmtConv(hnd,E_SEN_10TO12_11200);
    HalIspIqEnable(hnd,E_ISP_DMA_PIPE0,0);
    HalIspIqEnable(hnd,E_ISP_DMA_PIPE4,0);
    HalIspIqEnable(hnd,E_ISP_DMA_PIPE5,0);
    HalIspIqEnable(hnd,E_ISP_DMA_PIPE7,0);
    HalIspIqEnable(hnd,E_ISP_DMA_PIPE8,0);
    HalIspIqEnable(hnd,E_ISP_DMA_PIPE9,0);
    HalIspIqEnable(hnd,E_ISP_DMA_PIPE10,0);
    HalIspIqEnable(hnd,E_ISP_DMA_PIPE11,0);
    HalIspIqEnable(hnd,E_ISP_DMA_PIPE13,0);
    HalIspIqEnable(hnd,E_ISP_DMA_PIPE14,0);
    HalIspIqEnable(hnd,E_ISP_DMA_GENERAL|E_ISP_DMA_PIPE1,0);
    HalIspIqEnable(hnd,E_ISP_DMA_GENERAL|E_ISP_DMA_PIPE3,0);
    HalIspIqEnable(hnd,E_ISP_DMA_GENERAL|E_ISP_DMA_PIPE4,0);
    HalIspIqEnable(hnd,E_ISP_DMA_GENERAL|E_ISP_DMA_PIPE5,0);
    HalIspIqEnable(hnd,E_ISP_DMA_GENERAL|E_ISP_DMA_PIPE6,0);
    HalIspRdmaEnable(hnd,E_ISP_DMA_PIPE0,0);
    HalIspRdmaEnable(hnd,E_ISP_DMA_PIPE1,0);
    HalIspWmuxSrc(hnd,E_ISP_PIPE_0,E_ISP_WMUX_ISP);
    HalIspWmuxSrc(hnd,E_ISP_PIPE_1,E_ISP_WMUX_ISP);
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
    u16 uVar1;
    int iVar2;
    u32 nHeight;
    MS_BOOL enable_01;
    SEN_RGBIR RGBIR_ID;
    u32 uVar3;
    u32 nWidth;
    IspHalHandle_t *hnd;
    u16 uVar4;
    IspInOutAttr_t *pIVar5;
    MS_BOOL enable_02;
    int iVar6;
    u32 u32HistoInWidth;
    u32 u32HistoInHeight;
    u32 u32AfInWidth;
    u32 u32AfInHeight;
    ISP_HISTO_WIN stHistoWin;
    ISP_HISTO_ATTR stHistoAttr;
    RECT_t tAeCrop;
    RECT_t tAwbCrop;
    IspRgbirWin_t tRgbIrWin;
    DrvIspHandle_t *isp = (void *)handle;

    u32HistoInWidth = ptIspInOutAttr->tCrop.w;
    u32HistoInHeight = ptIspInOutAttr->tCrop.h;
    hnd = isp->hHalIspHnd;
    uVar4 = ptIspInOutAttr->u16IQWidth;
    uVar1 = ptIspInOutAttr->u16IQHeight;
    if ((isp == NULL) || (hnd == NULL))
        return -1;
    u32AfInWidth = u32HistoInWidth;
    u32AfInHeight = u32HistoInHeight;
    HalIsp3AStatisticConfig(hnd,ptIspInOutAttr,&tAeCrop,&tAwbCrop,&u32HistoInWidth,&u32HistoInHeight,&u32AfInWidth, &u32AfInHeight);
    RGBIR_ID = ptIspInOutAttr->eSnrRgbIrId;
    if (RGBIR_ID == RGBIR_NONE)
    {
        HalIspSenRgbirFmt(hnd,RGBIR_R0);
    }
    else
    {
        HalIspSenRgbirFmt(hnd,RGBIR_ID);
        uVar4 = (uVar4 >> 8) * 2 - 1;
        HalIspIqWbgLscAlscSrcSel(hnd,1);
        tRgbIrWin.blk_width = uVar4;
        tRgbIrWin.roi_x_offset = 0;
        tRgbIrWin.roi_x_size = 0x7f;
        tRgbIrWin.roi_y_offset = 0;
        tRgbIrWin.roi_y_size = 0x59;
        tRgbIrWin.blk_x_offset = 0;
        tRgbIrWin.blk_y_offset = 0;
        iVar2 = ((int)((u32)uVar1) / (int)(0xb4));
        uVar3 = iVar2 * 2 - 1;
        tRgbIrWin.blk_height = (u16)uVar3;
        iVar2 = (uVar3 & 0xffff) + 1;
        tRgbIrWin.roi_div = ((int)(0x40000) / (int)((u32)uVar4 * iVar2 + iVar2));
        HalIspRgbirSetWins(hnd,&tRgbIrWin);
    }
    HalIspRgbirStatsEnable(hnd,RGBIR_ID != RGBIR_NONE);
    if (ptIspInOutAttr->_bIsDomainYUV == 0)
    {
        enable = ptIspInOutAttr->bAeEnable;
        enable_00 = ptIspInOutAttr->bAwbEnable;
        uVar3 = ptIspInOutAttr->earlyAwbDone.ratio;
        enable_01 = ptIspInOutAttr->bAfEnable;
        enable_02 = enable;
        if (ptIspInOutAttr->u8ThermalIrMode != 0)
            enable_02 = 1;
        if (ptIspInOutAttr->earlyAwbDone.ratio == 0)
        {
            uVar3 = 0x46;
        }
        else if (0x32 < ((uVar3 + 0x7fce) & 0x7fff))
            uVar3 = 100;
        tAwbCrop.h = (uVar3 * tAwbCrop.h) / 100;
        u32HistoInHeight = (uVar3 * u32HistoInHeight) / 100;
        if (enable != 0)
            DRV_ISP_SetAeWin(isp,&ptIspInOutAttr->tAeWin,&tAeCrop,&ptIspInOutAttr->tAeWinCropMax);
        HalIspAeStatsEnable(hnd,enable);
        DRV_ISP_SetAwbWin(isp,(ISP_AWB_WIN *)&ptIspInOutAttr->tAwbWin,&tAwbCrop, &ptIspInOutAttr->tAwbWinCropMax);
        HalIspAeAwbStatsMode(hnd,E_AEAWB_MODE_CONT);
        HalIspAwbStatsEnable(hnd,enable_00);
        DRV_ISP_SetHistoAttr(isp,u32HistoInWidth,u32HistoInHeight,&stHistoAttr,&stHistoWin);
        HalIspHistoSetWins(hnd,&stHistoWin,0);
        HalIspHistoSetWins(hnd,&stHistoWin,1);
        HalIspHistoStatsEnable(hnd,enable_02,0);
        HalIspHistoStatsEnable(hnd,enable_02,1);
        if (u32AfInWidth < 5)
            return 0;
        if (u32AfInHeight < 5)
            return 0;
        ptIspInOutAttr->tAfWin.u32InWidth = u32AfInWidth;
        ptIspInOutAttr->tAfWin.u32InHeight = u32AfInHeight;
        HalIspAfFilterAttrConfig(hnd,ptIspInOutAttr);
        HalIspAfFilterSqConfig(hnd,ptIspInOutAttr);
        HalIspAfBnrConfig(hnd,ptIspInOutAttr);
        HalIspAfYParamConfig(hnd,ptIspInOutAttr);
        HalIspAfPreFilterConfig(hnd,ptIspInOutAttr);
        HalIspAfFirFilterConfig(hnd,ptIspInOutAttr);
        HalIspAfYMapConfig(hnd,ptIspInOutAttr);
        HalIspAfLdgConfig(hnd,ptIspInOutAttr);
        HalIspAfPeakModeConfig(hnd,ptIspInOutAttr);
        HalIspAfGModeConfig(hnd,ptIspInOutAttr);
        pIVar5 = ptIspInOutAttr;
        iVar2 = 0;
        do
        {
            nWidth = ptIspInOutAttr->tAfWin.u32InWidth;
            nHeight = ptIspInOutAttr->tAfWin.u32InHeight;
            *(u32 *)&tRgbIrWin = nWidth * pIVar5->tAfWin.AfSubWin[0].x_start >> 10;
            *(u32 *)((char *)&tRgbIrWin + 12) = nHeight * pIVar5->tAfWin.AfSubWin[0].y_end >> 10;
            *(u32 *)((char *)&tRgbIrWin + 8) = nWidth * pIVar5->tAfWin.AfSubWin[0].x_end >> 10;
            *(u32 *)((char *)&tRgbIrWin + 4) = nHeight * pIVar5->tAfWin.AfSubWin[0].y_start >> 10;
            iVar6 = iVar2 + 1;
            DRV_ISP_SetAfWin(isp,(ISP_AF_WIN *)&tRgbIrWin,iVar2,nWidth,nHeight, ptIspInOutAttr->u8AfSource,ptIspInOutAttr->tAfGMode.gmode_en);
            pIVar5 = (IspInOutAttr_t *)&pIVar5->tCrop.h;
            iVar2 = iVar6;
        } while (iVar6 != 0x10);
        DRV_ISP_SetAfRoiMode(isp,(u32)ptIspInOutAttr->tAfWin.u16AfRoiMode, (u32)ptIspInOutAttr->tAfWin.u16VerticalBlockNum);
    }
    else
    {
        HalIspAeStatsEnable(hnd,0);
        HalIspAwbStatsEnable(hnd,0);
        HalIspHistoStatsEnable(hnd,0,0);
        HalIspHistoStatsEnable(hnd,0,1);
        enable_01 = 0;
    }
    HalIspAfStatsEnable(hnd,enable_01);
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
    return DRV_ISP_SetAfFirFilter(handle, (const IspAfFirFilter_t *)pData);
}


int DRV_ISP_GetAfGMode(DRV_ISP_HANDLE handle, volatile IspAfGMode_t *pData)
{
    return DRV_ISP_SetAfFirFilter(handle, (const IspAfFirFilter_t *)pData);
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
    MS_BOOL MVar1;
    u32 uVar2;
    u32 uVar3;
    u32 uVar4;
    u32 uVar5;
    u32 uVar6;
    u32 uVar7;
    IspHalHandle_t *hnd;
    DrvIspHandle_t *isp = (void *)handle;

    hnd = isp->hHalIspHnd;
    uVar2 = HalIspTnrSetFrameAddress(hnd, pMotionAttr->u32MotBaseRdmaAddr, pMotionAttr->u32MotBaseWdmaAddr, pMotionAttr->bRingMode);
    MVar1 = HalIspDscIsUsed(eDnrCompressLevel);
    if (MVar1 == 0)
    {
        if (bIsFrameMode != 0 || b1stInit != 0)
        {
            HalIspTnrRingRdmaSetRingEn(hnd,0);
            HalIspTnrRingWdmaSetRingEn(hnd,0);
        }
    }
    else
    {
        uVar3 = DRV_ISP_TnrRingChnInitTry(isp,pMotionAttr,eDnrCompressLevel,b1stInit);
        uVar4 = DRV_ISP_TnrRingChnDisable(isp);
        uVar5 = DRV_ISP_TnrRingChnEnable(isp);
        uVar2 = uVar3 | uVar4 | uVar2 | uVar5;
    }
    uVar3 = HalIspTnrSetRdmaConfig(hnd,pMotionAttr,eDnrCompressLevel);
    uVar4 = HalIspTnrRdmaSetEn(hnd,pMotionAttr->bDnrEnable);
    uVar5 = HalIspTnrSetWdmaConfig(hnd,pMotionAttr,eDnrCompressLevel);
    uVar6 = HalIspTnrWdmaSetEn(hnd,pMotionAttr->bDnrEnable);
    uVar7 = HalIspTnrEngineConfig(hnd,eDnrCompressLevel,pMotionAttr->bDnrEnable);
    return uVar7 | uVar2 | uVar3 | uVar4 | uVar5 | uVar6;
}

int DRV_ISP_TnrEngineDeInit(DRV_ISP_HANDLE handle)
{
    u32 uVar1;
    u32 uVar2;
    u32 uVar3;
    u32 uVar4;
    u32 uVar5;
    IspHalHandle_t *hnd;
    DrvIspHandle_t *isp = (void *)handle;

    hnd = isp->hHalIspHnd;
    uVar1 = DRV_ISP_TnrRingChnDisable(isp);
    uVar2 = DRV_ISP_TnrRingChnDeinit(isp);
    uVar3 = HalIspTnrWdmaSetEn(hnd,0);
    uVar4 = HalIspTnrRdmaSetEn(hnd,0);
    uVar5 = HalIspTnrEngineEnable(hnd,0);
    return uVar5 | uVar1 | uVar2 | uVar3 | uVar4;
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

static u32 gu32TnrRingCurChnId;

static stTnrRingAttr *gpstTnrRingAttr[4];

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
    u32 uVar1;
    u32 uVar2;
    u32 uVar3;
    u32 uVar4;
    u32 uVar5;
    u32 uVar6;
    u32 uVar7;
    u32 uVar8;
    HAL_ISP_HANDLE hnd;

    hnd = *(HAL_ISP_HANDLE *)handle;
    uVar1 = HalIspDnrSetInputImageResolution(hnd,dnr_engine,DnrAttr->u16InWidth,DnrAttr->u16InHeight);
    uVar2 = HalIspDnrCompressBitDepth(hnd,dnr_engine,DnrAttr->eCompressLevel,DnrAttr->u16InWidth);
    uVar3 = HalIspDnrDscConfigPPS(hnd,dnr_engine,DnrAttr->eCompressLevel,DnrAttr->u16InWidth,DnrAttr->u16InHeight );
    uVar4 = HalIspDnrSetHistoryFrameAddress(hnd,dnr_engine,DnrAttr->u32HistBaseAddr);
    uVar5 = HalIspDnrSetReferenceFrameAddress(hnd,dnr_engine,DnrAttr->u32RefBaseRdmaAddr,DnrAttr->u32RefBaseWdmaAddr,0);
    uVar6 = HalIspDnrPreHistDsSelect(hnd,dnr_engine,DnrAttr->ePreHistDS,DnrAttr->u16InWidth);
    uVar7 = HalIspDnrSetRdmaConfig(hnd,dnr_engine,DnrAttr->u16InWidth,DnrAttr->u16InHeight,DnrAttr->eCompressLevel ,DnrAttr->ePreHistDS,0,0);
    uVar8 = HalIspDnrSetWdmaConfig(hnd,dnr_engine,DnrAttr->u16InWidth,DnrAttr->u16InHeight,DnrAttr->eCompressLevel ,DnrAttr->ePreHistDS,0,0);
    return uVar8 | uVar1 | uVar2 | uVar3 | uVar4 | uVar5 | uVar6 | uVar7;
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
    u32 uVar1;

    uVar1 = HalIspMotionCalRefBufSize(u32InWidth,u32InHeight);
    return (uVar1 + 0x3f) & 0xffffffc0;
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
    u32 uVar1;

    uVar1 = HalIspWdrGetBigBufSize();
    return (uVar1 + 0x3f) & 0xffffffc0;
}

u32 DrvIspWdrGetSmallLv2BufSize(void)
{
    u32 uVar1;

    uVar1 = HalIspWdrGetSmallLv2BufSize();
    return (uVar1 + 0x3f) & 0xffffffc0;
}

u32 DrvIspWdrGetSmallLv3BufSize(void)
{
    u32 uVar1;

    uVar1 = HalIspWdrGetSmallLv3BufSize();
    return (uVar1 + 0x3f) & 0xffffffc0;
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
    return DRV_ISP_SetAfFirFilter(handle, (const IspAfFirFilter_t *)ptIspHdrCfg);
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
    DrvIspHandle_t *isp = (void *)handle;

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
    HalIspMcgGateCtrl(isp->hHalIspHnd,u32ModuleId,1);
    return 0;
}

int DRV_ISP_ModuleDown(DRV_ISP_HANDLE handle, IspPipeModule_e eIspModuleId, void *pData)
{
    MS_U32 u32ModuleId;
    HAL_ISP_HANDLE hnd;
    DrvIspHandle_t *isp = (void *)handle;

    hnd = isp->hHalIspHnd;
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
            HalIspMcgGateCtrl(hnd,(u32)pData | 0x80000000,1);
            HalIspMcgRdmaClkSetEn(hnd,(MS_U32)pData,0);
            return 0;
        case E_ISP_MODULE_WDMA:
            HalIspMcgGateCtrl(hnd,(u32)pData | 0x40000000,1);
            HalIspMcgWdmaClkSetEn(hnd,(MS_U32)pData,0);
            return 0;
    }
    HalIspMcgGateCtrl(hnd,u32ModuleId,1);
    HalIspMcgMoudleClkSetEn(hnd,u32ModuleId,0);
    return 0;
}

int DRV_ISP_ApplyShadow(DRV_ISP_HANDLE handle, HalIspRegShadow_t *pIspShd, HalIspRegShadowPerFrame_t *pIspShdPerFrame, ISP_SHAD_ENUM BlkInd)
{
    u32 uVar1;
    DrvIspHandle_t *isp = (void *)handle;

    switch (BlkInd)
    {
        case SHAD_DECOMP:
            HalIspApplyDECOMP(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_NR3D:
            uVar1 = 0;
            goto LAB_60012090;
        case SHAD_NR3D_P1:
            uVar1 = 1;
        LAB_60012090:
            HalIspApply3DNR(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT,uVar1);
            break;
        case SHAD_FPN:
            HalIspApplyFPN(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_FPN_P1:
            HalIspApplyFPNP1(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_OBC:
            HalIspApplyOBC(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            HalIspApplyOBCb(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_OBC_P1:
            HalIspApplyOBCP1(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_GAMA_16to16_ISP:
            HalIspApplyGama16to16Isp(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_GAMA_C2C_P1_ISP:
            HalIspApplyGamaC2CP1(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_LSC:
            HalIspApplyLSC(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_LSC_P1:
            HalIspApplyLSCP1(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_ALSC:
            HalIspApplyALSC(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_ALSC_P1:
            HalIspApplyALSCP1(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_HDR:
            HalIspApplyHDR(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_DPC:
            HalIspApplyDPC(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_GE:
            HalIspApplyGE(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_ANTICT:
            HalIspApplyANTICT(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_RGBIR:
            HalIspApplyRgbir(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_WDRLOC:
            HalIspApplyWdrLoc(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_SpikeNR:
            HalIspApplySpikeNR(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_SDC:
            HalIspApplySDC(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_DM:
            HalIspApplyDM(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_CCM:
            HalIspApplyCCM(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_HSV:
            HalIspApplyHSV(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_GAMA_C2A_ISP:
            HalIspApplyGammaC2A(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_R2Y:
            HalIspApplyR2Y(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_WDRTBL:
            HalIspApplyWdrTbl(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_NR3D_NE:
            uVar1 = 0;
            goto LAB_6001209c;
        case SHAD_NR3D_NE_P1:
            uVar1 = 1;
        LAB_6001209c:
            HalIspApply3dnrNe(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT,uVar1);
            break;
        case SHAD_XNR:
            HalIspApplyXNR(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_YEE:
            HalIspApplyYEE(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_SIIR:
            HalIspApplySIIR(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_PFC:
            HalIspApplyPFC(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_LCE:
            HalIspApplyLCE(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_DLC:
            HalIspApplyDLC(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_UVC:
            HalIspApplyUVC(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_IXC:
            HalIspApplyIXC(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_FCC:
            HalIspApplyFCC(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_ACK:
            HalIspApplyACK(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_ADJUV:
            HalIspApplyAdjUv(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_MXNR:
            HalIspApplyMXNR(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_YUVGAMA:
            HalIspApplyYuvGama(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_YCUVM10:
            HalIspApplyYCUVM10(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_COLORTRANS:
            HalIspApplyColorTrans(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_GAMA_16to12:
            HalIspApplyGama16to12(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_GAMA_12to16:
            HalIspApplyGama12to16(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_BNR:
            HalIspApplyBnr(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_GNR:
            HalIspApplyGnr(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_UVM:
            HalIspApplyUVM(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_DARKSHADING:
            HalIspApplyDS(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_YEE1:
            HalIspApplyYEE1(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_YCCT:
            HalIspApplyYCCT(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        case SHAD_DEFOG:
            HalIspApplyDEFOG(isp->hHalIspHnd,pIspShd,pIspShdPerFrame,E_ISP_SHAD_INIT);
            break;
        default:
            break;
    }
    return 0;
}

int DrvIspApplyHdrRatio(DRV_ISP_HANDLE handle, u32 u32HdrRatio)
{
    int iVar1;
    DrvIspHandle_t *isp = (void *)handle;

    iVar1 = HalIspApplyHdrRatio(isp->hHalIspHnd,u32HdrRatio);
    return iVar1;
}

int DRV_ISP_ApplyDGain(DRV_ISP_HANDLE handle, u32 u32gain_p0_pre, u32 u32gain_p0, u32 u32gain_p1, u32 u32gain_post, u32 nGainGroup)
{
    HAL_ISP_HANDLE hnd;

    hnd = *(HAL_ISP_HANDLE *)handle;
    if ((int)(nGainGroup << 0x1e) < 0)
    {
        HalIspAeSetDgainP0(hnd,(u32)(u32gain_p0_pre != 0),u32gain_p0_pre,(u32)(u32gain_p0 != 0), u32gain_p0);
        HalIspAeSetDgainP1(hnd,(u32)(u32gain_p1 != 0),u32gain_p1);
    }
    if ((int)(nGainGroup << 0x1c) < 0)
        HalIspAeSetDgainPost(hnd,1,u32gain_post);
    return 0;
}

int DRV_ISP_ApplyAwbGain(DRV_ISP_HANDLE handle, IqWbgCfg_t *wbg, u32 nGainGroup)
{
    if ((int)(nGainGroup << 0x1c) < 0)
        HalIspIqWbgCfg(*(HAL_ISP_HANDLE *)handle,wbg);
    return 0;
}

int DRV_ISP_AwbSwitchHwStatsForHdrPipe(DRV_ISP_HANDLE handle, u8 bLongFrame)
{
    u32 uVar1;
    int iVar2;
    IspHalHandle_t *hnd;
    u32 uVar3;
    DrvIspHandle_t *isp = (void *)handle;

    if (isp->stDrvIspStatsBuf.pIspStatsVirt == NULL)
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
            CamOsPrintf("%s, line:%d error!\n","DRV_ISP_AwbSwitchHwStatsForHdrPipe",0x1cb);
        iVar2 = -1;
    }
    else
    {
        hnd = isp->hHalIspHnd;
        uVar3 = (u32)isp->stDrvIspStatsBuf.uIspStatsPhys;
        iVar2 = *(int *)((int)&isp->stDrvIspStatsBuf.uIspStatsPhys + 4);
        uVar1 = HalIspHwStatisticsGetOffsetAWB((u32)(bLongFrame == 0));
        HalIspAwbSetStatsBuf(hnd,(((u64)(u32)(iVar2 + (u32)((u32)(uVar3) + (u32)(uVar1) < (u32)(uVar3))) << 32) | (u32)(uVar3 + uVar1)));
        iVar2 = 0;
    }
    return iVar2;
}

int DRV_ISP_HistoSwitchHwStatsForHdrPipe(DRV_ISP_HANDLE handle, u8 bLongFrame, int idx)
{
    u32 uVar1;
    int iVar2;
    u32 uVar3;
    HAL_ISP_HANDLE hnd;

    if (*(int *)((int)handle + 0x10) == 0)
    {
        uVar1 = IspLogGetEn();
        if ((int)(uVar1 << 0x1e) < 0)
            CamOsPrintf("%s, line:%d error!\n","DRV_ISP_HistoSwitchHwStatsForHdrPipe",0x1e6);
        iVar2 = -1;
    }
    else
    {
        hnd = *(HAL_ISP_HANDLE *)handle;
        uVar1 = *(u32 *)((int)handle + 8);
        iVar2 = *(int *)((int)handle + 0xc);
        if (bLongFrame == 0)
        {
            uVar3 = 2;
        }
        else
            uVar3 = 0;
        uVar3 = HalIspHwStatisticsGetOffsetHisto(uVar3);
        HalIspHistoSetStatsBuf(hnd,(((u64)(u32)(iVar2 + (u32)((u32)(uVar1) + (u32)(uVar3) < (u32)(uVar1))) << 32) | (u32)(uVar1 + uVar3)));
        iVar2 = 0;
    }
    return iVar2;
}

int DRV_ISP_CopyStatisBufInfo(DRV_ISP_HANDLE handle, IspAllStats_t *pInfo)
{
    void *pvVar1;
    u32 uVar2;
    int iVar3;

    if ((handle == (DRV_ISP_HANDLE)0x0) || (pInfo == NULL))
    {
        iVar3 = -1;
    }
    else
    {
        pvVar1 = HalIspHwStatisticsGetBuffInfoAE(*(HAL_ISP_HANDLE *)handle,0);
        uVar2 = HalIspHwStatisticsGetSizeAE();
        if ((pvVar1 != NULL) && (uVar2 != 0))
            CamOsMemcpy(pInfo->pAE0,pvVar1,uVar2);
        pvVar1 = HalIspHwStatisticsGetBuffInfoHisto(*(HAL_ISP_HANDLE *)handle,0);
        uVar2 = HalIspHwStatisticsGetSizeHisto();
        if ((pvVar1 != NULL) && (uVar2 != 0))
            CamOsMemcpy(pInfo->pHisto0,pvVar1,uVar2);
        pvVar1 = HalIspHwStatisticsGetBuffInfoHisto(*(HAL_ISP_HANDLE *)handle,1);
        uVar2 = HalIspHwStatisticsGetSizeHisto();
        if ((pvVar1 != NULL) && (uVar2 != 0))
            CamOsMemcpy(pInfo->pHisto1,pvVar1,uVar2);
        pvVar1 = HalIspHwStatisticsGetBuffInfoHisto(*(HAL_ISP_HANDLE *)handle,2);
        uVar2 = HalIspHwStatisticsGetSizeHisto();
        if ((pvVar1 != NULL) && (uVar2 != 0))
            CamOsMemcpy(pInfo->pHisto0_Short_Frame,pvVar1,uVar2);
        pvVar1 = HalIspHwStatisticsGetBuffInfoAWB(*(HAL_ISP_HANDLE *)handle,0);
        uVar2 = HalIspHwStatisticsGetSizeAWB();
        if ((pvVar1 != NULL) && (uVar2 != 0))
            CamOsMemcpy(pInfo->pAWB,pvVar1,uVar2);
        pvVar1 = HalIspHwStatisticsGetBuffInfoAF(*(HAL_ISP_HANDLE *)handle,0);
        uVar2 = HalIspHwStatisticsGetSizeAF();
        if ((pvVar1 != NULL) && (uVar2 != 0))
            CamOsMemcpy(pInfo->pAF,pvVar1,uVar2);
        pvVar1 = HalIspHwStatisticsGetBuffInfoAWB(*(HAL_ISP_HANDLE *)handle,1);
        uVar2 = HalIspHwStatisticsGetSizeAWB();
        if ((pvVar1 != NULL) && (uVar2 != 0))
            CamOsMemcpy(pInfo->pAWB_short_frame,pvVar1,uVar2);
        pvVar1 = HalIspHwStatisticsGetBuffInfoRgbir(*(HAL_ISP_HANDLE *)handle,0);
        uVar2 = HalIspHwStatisticsGetSizeRgbir();
        if ((pvVar1 != NULL) && (uVar2 != 0))
            CamOsMemcpy(pInfo->pRGBIR,pvVar1,uVar2);
        pvVar1 = HalIspHwStatisticsGetBuffInfoNE(*(HAL_ISP_HANDLE *)handle,0);
        uVar2 = HalIspHwStatisticsGetSizeNE();
        if (pvVar1 != NULL)
        {
            if (uVar2 == 0)
                return 0;
            CamOsMemcpy(pInfo->pNE,pvVar1,uVar2);
        }
        iVar3 = 0;
    }
    return iVar3;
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
    win.u2BlkNum_x = pAwbWin->u2BlkNum_x ? pAwbWin->u2BlkNum_x : 128;
    win.u2BlkNum_y = pAwbWin->u2BlkNum_y ? pAwbWin->u2BlkNum_y : 90;
    if (pCropRect->w < win.u2BlkNum_x * 10)
    {
        win.u2BlkNum_x = pCropRect->w / 10;
        pAwbWin->u2BlkNum_x = win.u2BlkNum_x;
    }
    if (pCropRect->h < win.u2BlkNum_y * 8)
    {
        win.u2BlkNum_y = pCropRect->h / 8;
        pAwbWin->u2BlkNum_y = win.u2BlkNum_y;
    }
    win.u2BlkVaild_x = pAwbWin->u2BlkVaild_x ? pAwbWin->u2BlkVaild_x : 4;
    win.u2BlkVaild_y = pAwbWin->u2BlkVaild_y ? pAwbWin->u2BlkVaild_y : 2;
    win.u2BlkValidLowLux_x = pAwbWin->u2BlkValidLowLux_x ? pAwbWin->u2BlkValidLowLux_x : 10;
    win.u2BlkValidLowLux_y = pAwbWin->u2BlkValidLowLux_y ? pAwbWin->u2BlkValidLowLux_y : 8;
    win.AccEnhanceRatio = pAwbWin->AccEnhanceRatio ? pAwbWin->AccEnhanceRatio : 1;
    return HalIspAwbSetWin(hnd, *pCropRect, win);
}

int DRV_ISP_TnrRingChnSwitch(DRV_ISP_HANDLE handle, u32 nChnId)
{
    gu32TnrRingCurChnId = nChnId;
    return 0;
}

int DRV_ISP_TnrRingChnInitTry(DRV_ISP_HANDLE handle, IspMotionAttr_t *ptMotionAttr, Isp3dnrCompressLevel_e eDnrCompressLevel, MS_BOOL b1stInit)
{
    ss_miu_addr_t sVar1;
    stTnrRingAttr *psVar2;
    u32 uVar3;
    u32 uVar4;
    u32 uVar5;
    IspHalHandle_t *hnd;
    u32 uVar6;
    u32 uVar7;
    u32 uVar8;
    u32 u32RdmaPos;
    u32 local_40;
    u32 uStack_3c;
    u32 local_38;
    u32 uStack_34;
    u32 local_30;
    u32 uStack_2c;
    DrvIspHandle_t *isp = (void *)handle;

    uVar8 = gu32TnrRingCurChnId;
    hnd = isp->hHalIspHnd;
    if (gpstTnrRingAttr[gu32TnrRingCurChnId] == NULL)
    {
        psVar2 = CamOsMemAlloc(0x48);
        gpstTnrRingAttr[uVar8] = psVar2;
    }
    psVar2 = gpstTnrRingAttr[gu32TnrRingCurChnId];
    if (psVar2 != NULL)
    {
        if (b1stInit == 0)
        {
            local_40 = (u32)psVar2->u32WdmaCurAddr;
            uStack_3c = *(u32 *)((int)&psVar2->u32WdmaCurAddr + 4);
            uVar6 = (u32)psVar2->u32WdmaBaseAddr;
            uVar7 = *(u32 *)((int)&psVar2->u32WdmaBaseAddr + 4);
            uVar8 = psVar2->u32WdmaCurPos;
            local_38 = (u32)psVar2->u32RdmaBaseAddr;
            uStack_34 = *(u32 *)((int)&psVar2->u32RdmaBaseAddr + 4);
            u32RdmaPos = psVar2->u32RdmaCurPos;
            local_30 = (u32)psVar2->u32RdmaCurAddr;
            uStack_2c = *(u32 *)((int)&psVar2->u32RdmaCurAddr + 4);
        }
        else
        {
            CamOsMemset(psVar2,0,0x48);
            uVar5 = *(u32 *)((int)ptMotionAttr->u32MotBaseWdmaAddr + 4);
            psVar2 = gpstTnrRingAttr[gu32TnrRingCurChnId];
            *(u32 *)&psVar2->u32WdmaBaseAddr = (u32)ptMotionAttr->u32MotBaseWdmaAddr[0] >> 4 | uVar5 << 0x1c;
            *(u32 *)((int)&psVar2->u32WdmaBaseAddr + 4) = uVar5 >> 4;
            sVar1 = ptMotionAttr->u32MotBaseWdmaAddr[0];
            uVar5 = *(u32 *)((int)ptMotionAttr->u32MotBaseWdmaAddr + 4);
            psVar2->u32WdmaCurPos = 0;
            *(u32 *)&psVar2->u32WdmaCurAddr = (u32)sVar1 >> 4 | uVar5 << 0x1c;
            *(u32 *)((int)&psVar2->u32WdmaCurAddr + 4) = uVar5 >> 4;
            uVar5 = *(u32 *)((int)ptMotionAttr->u32MotBaseRdmaAddr + 4);
            *(u32 *)&psVar2->u32RdmaBaseAddr = (u32)ptMotionAttr->u32MotBaseRdmaAddr[0] >> 4 | uVar5 << 0x1c;
            *(u32 *)((int)&psVar2->u32RdmaBaseAddr + 4) = uVar5 >> 4;
            sVar1 = ptMotionAttr->u32MotBaseRdmaAddr[0];
            uVar5 = *(u32 *)((int)ptMotionAttr->u32MotBaseRdmaAddr + 4);
            psVar2->u32RdmaCurPos = 0;
            *(u32 *)&psVar2->u32RdmaCurAddr = (u32)sVar1 >> 4 | uVar5 << 0x1c;
            *(u32 *)((int)&psVar2->u32RdmaCurAddr + 4) = uVar5 >> 4;
            psVar2->u32ImgHeight = (u32)ptMotionAttr->u16InHeight;
            uVar3 = HalIspTnrRingGetDataFrameHeight((u32)ptMotionAttr->u16InWidth,(u32)ptMotionAttr->u16InHeight, eDnrCompressLevel);
            psVar2 = gpstTnrRingAttr[gu32TnrRingCurChnId];
            psVar2->u32RenewDelay = 1000;
            psVar2->u32DscHeight = uVar3;
            uVar4 = HalIspTnrRingGetExtHeight();
            psVar2 = gpstTnrRingAttr[gu32TnrRingCurChnId];
            local_40 = (u32)psVar2->u32WdmaCurAddr;
            uStack_3c = *(u32 *)((int)&psVar2->u32WdmaCurAddr + 4);
            uVar8 = psVar2->u32WdmaCurPos;
            u32RdmaPos = psVar2->u32RdmaCurPos;
            local_38 = (u32)psVar2->u32RdmaBaseAddr;
            uStack_34 = *(u32 *)((int)&psVar2->u32RdmaBaseAddr + 4);
            local_30 = (u32)psVar2->u32RdmaCurAddr;
            uStack_2c = *(u32 *)((int)&psVar2->u32RdmaCurAddr + 4);
            uVar6 = (u32)psVar2->u32WdmaBaseAddr;
            uVar7 = *(u32 *)((int)&psVar2->u32WdmaBaseAddr + 4);
            psVar2->u32RingBufferHeight = uVar4 + uVar3;
        }
        uVar3 = HalIspTnrRingGetDataFramePitch((u32)ptMotionAttr->u16InWidth,(u32)ptMotionAttr->u16InHeight, eDnrCompressLevel);
        HalIspTnrRingFrameConfig(hnd,(((u64)(u32)(uVar7) << 32) | (u32)(uVar6)),(((u64)(u32)(uStack_3c) << 32) | (u32)(local_40)),uVar8, (((u64)(u32)(uStack_34) << 32) | (u32)(local_38)),(((u64)(u32)(uStack_2c) << 32) | (u32)(local_30)),u32RdmaPos,uVar3, gpstTnrRingAttr[gu32TnrRingCurChnId]->u32DscHeight);
    }
    return 0;
}

int DRV_ISP_TnrRingChnDeinit(DRV_ISP_HANDLE handle)
{
    stTnrRingAttr *p0;
    int iVar1;

    p0 = gpstTnrRingAttr[gu32TnrRingCurChnId];
    if ((p0 == NULL) || (p0->bEnable != 0))
    {
        iVar1 = -1;
    }
    else
    {
        CamOsMemRelease(p0);
        gpstTnrRingAttr[gu32TnrRingCurChnId] = NULL;
        iVar1 = 0;
    }
    return iVar1;
}

int DRV_ISP_TnrRingChnEnable(DRV_ISP_HANDLE handle)
{
    stTnrRingAttr *psVar1;
    IspHalHandle_t *hnd;
    DrvIspHandle_t *isp = (void *)handle;

    psVar1 = gpstTnrRingAttr[gu32TnrRingCurChnId];
    if ((psVar1 != NULL) && (psVar1->bEnable == 0))
    {
        hnd = isp->hHalIspHnd;
        HalIspTnrRingWdmaSetRingEn(hnd,1);
        HalIspTnrRingRdmaSetRingEn(hnd,1);
        psVar1->bEnable = 1;
    }
    return 0;
}

int DRV_ISP_TnrRingChnDisable(DRV_ISP_HANDLE handle)
{
    stTnrRingAttr *psVar1;
    IspHalHandle_t *hnd;
    DrvIspHandle_t *isp = (void *)handle;

    psVar1 = gpstTnrRingAttr[gu32TnrRingCurChnId];
    if ((psVar1 != NULL) && (psVar1->bEnable == 1))
    {
        hnd = isp->hHalIspHnd;
        HalIspTnrRingWdmaSetRingEn(hnd,0);
        HalIspTnrRingRdmaSetRingEn(hnd,0);
        psVar1->bEnable = 0;
    }
    return 0;
}

int DRV_ISP_TnrRingChnRingUpdate(DRV_ISP_HANDLE handle, IspMotionAttr_t *pMotionAttr, Isp3dnrCompressLevel_e eDnrCompressLevel)
{
    MS_BOOL MVar1;
    u32 uVar2;
    int iVar3;
    u32 uVar4;
    u32 uVar5;
    u32 uVar6;
    stTnrRingAttr *psVar7;
    IspHalHandle_t *hnd;
    u32 uVar8;
    u32 uVar9;
    int iVar10;
    u64 uVar11;
    MS_BOOL bReset;
    DrvIspHandle_t *isp = (void *)handle;

    hnd = isp->hHalIspHnd;
    psVar7 = gpstTnrRingAttr[gu32TnrRingCurChnId];
    MVar1 = HalIspDscIsUsed(eDnrCompressLevel);
    iVar3 = 0;
    if (MVar1 != 0)
    {
        if ((psVar7 == NULL) || (psVar7->bEnable != 1))
        {
            uVar4 = IspLogGetEn();
            if ((int)(uVar4 << 0x1e) < 0)
                CamOsPrintf("TNR ring without init!!!");
            iVar3 = -1;
        }
        else
        {
            HalIspTnrRingGetResetFlag(hnd,&bReset);
            if (bReset != 0)
            {
                uVar5 = *(u32 *)((int)&psVar7->u32RdmaBaseAddr + 4);
                psVar7->u32RdmaCurPos = 0;
                psVar7->u32WdmaCurPos = 0;
                *(int *)&psVar7->u32RdmaCurAddr = (int)psVar7->u32RdmaBaseAddr;
                *(u32 *)((int)&psVar7->u32RdmaCurAddr + 4) = uVar5;
                uVar5 = *(u32 *)((int)&psVar7->u32WdmaBaseAddr + 4);
                *(int *)&psVar7->u32WdmaCurAddr = (int)psVar7->u32WdmaBaseAddr;
                *(u32 *)((int)&psVar7->u32WdmaCurAddr + 4) = uVar5;
            }
            uVar8 = psVar7->u32WdmaCurPos;
            uVar6 = psVar7->u32DscHeight;
            uVar2 = HalIspTnrRingGetExtHeight();
            uVar11 = (((u64)((u32)(uVar6 + uVar8 + 1) % (u32)(psVar7->u32DscHeight + uVar2)) << 32) | ((u32)(uVar6 + uVar8 + 1) / (u32)(psVar7->u32DscHeight + uVar2)));
            uVar2 = (u32)(uVar11 >> 0x20);
            uVar9 = (u32)psVar7->u32WdmaBaseAddr;
            iVar10 = *(int *)((int)&psVar7->u32WdmaBaseAddr + 4);
            iVar3 = HalIspTnrRingGetDataFramePitch((u32)pMotionAttr->u16InWidth,(u32)pMotionAttr->u16InHeight, eDnrCompressLevel);
            uVar5 = *(u32 *)((int)&psVar7->u32WdmaCurAddr + 4);
            *(int *)&psVar7->u32RdmaCurAddr = (int)psVar7->u32WdmaCurAddr;
            *(u32 *)((int)&psVar7->u32RdmaCurAddr + 4) = uVar5;
            uVar6 = psVar7->u32WdmaCurPos;
            psVar7->u32WdmaCurPos = uVar2;
            psVar7->u32RdmaCurPos = uVar6;
            uVar4 = uVar2 * iVar3;
            iVar3 = 0;
            *(u32 *)&psVar7->u32WdmaCurAddr = uVar9 + uVar4;
            *(u32 *)((int)&psVar7->u32WdmaCurAddr + 4) = iVar10 + (u32)((u32)(uVar9) + (u32)(uVar4) < (u32)(uVar9));
        }
    }
    return iVar3;
}

int DRV_ISP_TnrRingChnRingUpdateFromHw(DRV_ISP_HANDLE handle, IspMotionAttr_t *pMotionAttr, Isp3dnrCompressLevel_e eDnrCompressLevel)
{
    MS_BOOL MVar1;
    int iVar2;
    u32 uVar3;
    stTnrRingAttr *psVar4;
    HAL_ISP_HANDLE hnd;
    u32 uVar5;
    u16 wHeight;
    u16 rHeight;
    DrvIspHandle_t *isp = (void *)handle;

    hnd = isp->hHalIspHnd;
    psVar4 = gpstTnrRingAttr[gu32TnrRingCurChnId];
    MVar1 = HalIspDscIsUsed(eDnrCompressLevel);
    iVar2 = 0;
    if (MVar1 != 0)
    {
        if ((psVar4 == NULL) || (psVar4->bEnable != 1))
        {
            uVar3 = IspLogGetEn();
            if ((int)(uVar3 << 0x1e) < 0)
                CamOsPrintf("TNR ring without init!!!");
            iVar2 = -1;
        }
        else
        {
            HalIspTnrRingRdmaGetHeight(hnd,&rHeight);
            HalIspTnrRingWdmaGetHeight(hnd,&wHeight);
            uVar3 = rHeight;
            iVar2 = HalIspTnrRingGetDataFramePitch((u32)pMotionAttr->u16InWidth,(u32)pMotionAttr->u16InHeight, eDnrCompressLevel);
            psVar4->u32RdmaCurPos = rHeight;
            uVar3 = uVar3 * iVar2;
            uVar5 = wHeight;
            psVar4->u32RdmaCurAddr = psVar4->u32RdmaBaseAddr + (int)uVar3;
            iVar2 = HalIspTnrRingGetDataFramePitch((u32)pMotionAttr->u16InWidth,(u32)pMotionAttr->u16InHeight, eDnrCompressLevel);
            psVar4->u32WdmaCurPos = wHeight;
            uVar5 = uVar5 * iVar2;
            iVar2 = 0;
            psVar4->u32WdmaCurAddr = psVar4->u32WdmaBaseAddr + (int)uVar5;
        }
    }
    return iVar2;
}

int DRV_ISP_TnrRingChnRdmaUpdate(DRV_ISP_HANDLE handle, IspMotionAttr_t *pMotionAttr, Isp3dnrCompressLevel_e eDnrCompressLevel)
{
    ss_miu_addr_t u32CurAddr;
    u32 u32DataFramePitch;
    int iVar1;
    stTnrRingAttr *psVar2;
    IspHalHandle_t *hnd;
    u32 u32RingHeightTotal;
    u32 u32RingHeightCur;
    DrvIspHandle_t *isp = (void *)handle;

    hnd = isp->hHalIspHnd;
    psVar2 = gpstTnrRingAttr[gu32TnrRingCurChnId];
    if ((psVar2 == NULL) || (psVar2->bEnable != 1))
    {
        iVar1 = -1;
    }
    else
    {
        u32CurAddr = psVar2->u32RdmaCurAddr;
        u32RingHeightTotal = psVar2->u32RingBufferHeight;
        u32RingHeightCur = psVar2->u32RdmaCurPos;
        u32DataFramePitch = HalIspTnrRingGetDataFramePitch((u32)pMotionAttr->u16InWidth,(u32)pMotionAttr->u16InHeight,eDnrCompressLevel);
        HalIspTnrRingRdmaSetConfig(hnd,u32CurAddr,u32RingHeightTotal,u32RingHeightCur,u32DataFramePitch, eDnrCompressLevel);
        iVar1 = 0;
    }
    return iVar1;
}

int DRV_ISP_TnrRingChnWdmaUpdate(DRV_ISP_HANDLE handle, IspMotionAttr_t *pMotionAttr, Isp3dnrCompressLevel_e eDnrCompressLevel)
{
    ss_miu_addr_t u32CurAddr;
    u32 u32DataFramePitch;
    int iVar1;
    stTnrRingAttr *psVar2;
    IspHalHandle_t *hnd;
    u32 u32RingHeightTotal;
    u32 u32RingHeightCur;
    DrvIspHandle_t *isp = (void *)handle;

    hnd = isp->hHalIspHnd;
    psVar2 = gpstTnrRingAttr[gu32TnrRingCurChnId];
    if ((psVar2 == NULL) || (psVar2->bEnable != 1))
    {
        iVar1 = -1;
    }
    else
    {
        u32CurAddr = psVar2->u32WdmaCurAddr;
        u32RingHeightTotal = psVar2->u32RingBufferHeight;
        u32RingHeightCur = psVar2->u32WdmaCurPos;
        u32DataFramePitch = HalIspTnrRingGetDataFramePitch((u32)pMotionAttr->u16InWidth,(u32)pMotionAttr->u16InHeight,eDnrCompressLevel);
        HalIspTnrRingWdmaSetConfig(hnd,u32CurAddr,u32RingHeightTotal,u32RingHeightCur,u32DataFramePitch, eDnrCompressLevel);
        iVar1 = 0;
    }
    return iVar1;
}

int DRV_ISP_DnrEngineAfter1stFrame(DRV_ISP_HANDLE handle, u32 dnr_engine, MS_BOOL dnr_enable, u32 u32FrameCount, IspInOutAttr_t *ptIspInOutAttr)
{
    int iVar1;

    iVar1 = HalIspDnrAfter1stFrame(*(HAL_ISP_HANDLE *)handle,dnr_engine,u32FrameCount,ptIspInOutAttr);
    return iVar1;
}

int DRV_ISP_MotionEngineInit(DRV_ISP_HANDLE handle, IspMotionAttr_t *pMotionAttr)
{
    MS_BOOL MVar1;
    u32 uVar2;
    u32 uVar3;
    u32 uVar4;
    u32 uVar5;
    u32 uVar6;
    HAL_ISP_HANDLE hnd;
    DrvIspHandle_t *isp = (void *)handle;

    hnd = isp->hHalIspHnd;
    MVar1 = HalIsp3DnrRotEngineIsTrue(pMotionAttr->eRotType);
    uVar6 = 0;
    if (MVar1 != 0)
    {
        uVar2 = HalIspMotionSetBaseAddr(hnd,pMotionAttr->u32MotBaseWdmaAddr,pMotionAttr->u32MotBaseRdmaAddr, pMotionAttr->bRingMode);
        uVar3 = HalIspMotionWdmaMiuReqNum(hnd,pMotionAttr->u8WdmaMiuReqNum);
        uVar4 = HalIspMotionWdmaMiuReqCycle(hnd,pMotionAttr->u8WdmaMiuReqCycle);
        uVar5 = HalIspMotionRdmaMiuReqNum(hnd,pMotionAttr->u8RdmaMiuReqNum);
        uVar6 = HalIspMotionRdmaMiuReqCycle(hnd,pMotionAttr->u8RdmaMiuReqCycle);
        uVar6 = uVar2 | uVar3 | uVar4 | uVar5 | uVar6;
    }
    uVar2 = HalIspMotionEnable(hnd,pMotionAttr->bDnrEnable);
    return uVar2 | uVar6;
}

int DRV_ISP_NeEngineInit(DRV_ISP_HANDLE handle, IspRotAttr_t *RotAttr, IspMotionAttr_t *pMotionAttr)
{
    MS_BOOL MVar1;
    int iVar2;
    HAL_ISP_HANDLE hnd;

    hnd = *(HAL_ISP_HANDLE *)handle;
    MVar1 = DRV_ISP_NeIsSupported();
    if (((MVar1 != 0) && (MVar1 = HalIsp3DnrRotEngineIsTrue(pMotionAttr->eRotType), MVar1 == 0)) && (pMotionAttr->bDnrEnable != 0))
    {
        HalIspRotEngineEnable(hnd,1);
        HalIspRotSetRdmaRingMode(hnd,0,1);
        HalIspNeEnable(hnd,1);
        iVar2 = HalIspMotionEnable(hnd,0);
        return iVar2;
    }
    iVar2 = HalIspNeEnable(hnd,0);
    return iVar2;
}

int DRV_ISP_AwbStatisticConfigHdr(DRV_ISP_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr, ISP_AWB_SOURCE_SELECT_e eAwbSrcSel)
{
    int iVar1;
    RECT_t tAwbCrop;

    if ((handle == (DRV_ISP_HANDLE)0x0) || (*(HAL_ISP_HANDLE *)handle == (HAL_ISP_HANDLE)0x0))
    {
        iVar1 = -1;
    }
    else
    {
        HalIspAwbStatisticSrcConfig(*(HAL_ISP_HANDLE *)handle,ptIspInOutAttr,eAwbSrcSel,&tAwbCrop);
        DRV_ISP_SetAwbWin(handle,(ISP_AWB_WIN *)&ptIspInOutAttr->tAwbWin,&tAwbCrop, &ptIspInOutAttr->tAwbWinCropMax);
        iVar1 = 0;
    }
    return iVar1;
}

int DRV_ISP_HistoStatisticConfigHdr(DRV_ISP_HANDLE handle, IspInOutAttr_t *ptIspInOutAttr, ISP_HISTO_SOURCE_SELECT_e eHistoSrcSel, int idx)
{
    int iVar1;
    ISP_HISTO_WIN stIspHistoWin;
    DrvIspHandle_t *isp = (void *)handle;

    if ((isp == NULL) || (isp->hHalIspHnd == (HAL_ISP_HANDLE)0x0))
    {
        iVar1 = -1;
    }
    else
    {
        HalIspHistoStatisticSrcConfig(isp->hHalIspHnd,ptIspInOutAttr,eHistoSrcSel,&stIspHistoWin,idx) ;
        iVar1 = 0;
    }
    return iVar1;
}

int DRV_ISP_InsideLdcGetParamCur(DRV_ISP_HANDLE handle, IspInsideLdcParam_t *pstParam)
{
    HalIspInsideLdcGetParamCur(*(HAL_ISP_HANDLE *)handle,pstParam);
    return 0;
}

int DRV_ISP_DatagenConfig(DRV_ISP_HANDLE handle, MS_BOOL bIsFrameMode, u32 u32Width, u32 u32Height, MS_BOOL bIsSnrYuvIn, MS_BOOL bEnable, u32 u32DataOrder)
{
    int iVar1;

    iVar1 = HalIspDatagenConfig(*(HAL_ISP_HANDLE *)handle,(u32)bIsFrameMode,u32Width,u32Height, bIsSnrYuvIn,bEnable,u32DataOrder);
    return iVar1;
}
