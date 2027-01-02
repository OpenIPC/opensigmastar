#include "../../../../include/common/mhal_common.h"
#include "../../../../include/common/mhal_cmdq.h"
#include "../pub/mhal_divp_datatype.h"
#include "cam_os_wrapper.h"
#include "../inc/linux/dip_dbg.h"
#include "../../hal/infinity6e/pub/mhal_dip.h"
#include "../../hal/common/mhal_dip_common.h"
#include "../inc/mdrv_divp.h"
#include "../inc/drv_dip_os.h"

extern unsigned long gDipbRecovery;

void MDrv_XC_DIVP_Recovery(MHAL_DIVP_InstPrivate_t *pDivpInst, SCALER_DIP_WIN eWindow);
u8 MDrv_XC_DIVP_ClkDisable(void);
u8 MDrv_XC_DIVP_ClkEnable(void);
u8 MDrv_XC_DIVP_ClkRegister(void);
u8 MDrv_XC_DIVP_ClkUnregister(void);
void MDrv_XC_DIVP_Trigger(void *pstCmdQInfo, SCALER_DIP_WIN eWindow);
void MDrv_XC_DIVP_Reset(void *pstCmdQInfo, SCALER_DIP_WIN eWindow);
void MDrv_XC_DIVP_EnsureIdle(void *pstCmdQInfo, SCALER_DIP_WIN eWindow);
void MDrv_XC_DIVP_Init(void *pstCmdQInfo, SCALER_DIP_WIN eWindow);
MS_BOOL DipInit(MHAL_DIVP_DeviceId_e eDevId);
MS_BOOL DipDeInit(MHAL_DIVP_DeviceId_e eDevId);
EN_DRV_XC_DWIN_DATA_FMT MDrv_XC_DIVP_TransPixelFormat(MHalPixelFormat_e InFmt);
void MDrv_XC_DIVP_GetCropInfo(MHAL_DIVP_InputInfo_t *pstDivpInputInfo, ST_XC_DIP_CROP *pstCropCfg);
MS_S32 mDrv_XC_DIVP_LimitationCheck(MHAL_DIVP_InstPrivate_t *pDivpInst, MHAL_DIVP_InputInfo_t *pstDivpInputInfo, MHAL_DIVP_OutPutInfo_t *pstDivpOutputInfo);
void MDrv_XC_DIVP_SetInputSrc(void *pstCmdQInfo, MHAL_DIVP_InstPrivate_t *pDivpInst, SCALER_DIP_WIN eWindow);
void MDrv_XC_DIVP_SetMirror(void *pstCmdQInfo, MHAL_DIVP_InstPrivate_t *pDivpInst, SCALER_DIP_WIN eWindow);
void MDrv_XC_DIVP_GetRotationInfo(ST_XC_DIP_Rotation *pCfg, MHAL_DIVP_InstPrivate_t *pDivpInst);
void MDrv_XC_DIVP_SetRotation(void *pstCmdQInfo, ST_XC_DIP_Rotation *pCfg);
void MDrv_XC_DIVP_SetWriteFmt(void *pstCmdQInfo, EN_DRV_XC_DWIN_DATA_FMT fmt, SCALER_DIP_WIN eWindow);
void MDrv_XC_DIVP_SetRGBSwap(void *pstCmdQInfo, MS_BOOL bRGBSwap, SCALER_DIP_WIN eWindow, MS_BOOL mode);
void MDrv_XC_DIVP_SetCrop(void *pstCmdQInfo, ST_XC_DIP_CROP *pstCropCfg);
void MDrv_XC_DIVP_GetScalingInfo(ST_XC_DIP_CROP *pstCropCfg, ST_XC_DIP_PROPERTY *pstDIPWProperty, ST_XC_DIP_HVSP *pstHvspCfg);
void MDrv_XC_DIVP_SetScaling(void *pstCmdQInfo, ST_XC_DIP_HVSP *pstHvspCfg);
MS_U16 MDrv_XC_DIVP_GetLfs(ST_XC_DIP_PROPERTY *pstDiprInfo);
void MDrv_XC_DIVP_GetDiprInfo(MHAL_DIVP_InputInfo_t *pstDivpInputInfo, MHAL_DIVP_InstPrivate_t *pDivpInst);
void MDrv_XC_DIVP_GetDipwInfo(MHAL_DIVP_OutPutInfo_t *pstDivpOutputInfo, MHAL_DIVP_InstPrivate_t *pDivpInst);
void MDrv_XC_DIVP_SetDIPRTileReqNum(void *pstCmdQInfo, ST_XC_DIP_PROPERTY *pstDIPRProperty, SCALER_DIP_WIN eWindow);
void MDrv_XC_DIVP_SetDIPTileReqNum(void *pstCmdQInfo, ST_XC_DIP_PROPERTY *pstDIPWProperty, SCALER_DIP_WIN eWindow);
void MDrv_XC_DIVP_SetDIPRProperty(void *pstCmdQInfo, ST_XC_DIP_PROPERTY *pstDiprInfo, SCALER_DIP_WIN eWindow);
void MDrv_XC_DIVP_SetDIPWProperty(void *pstCmdQInfo, ST_XC_DIP_PROPERTY *pstDIPWProperty, SCALER_DIP_WIN eWindow);
MS_BOOL MDrv_XC_DIVP_IsRGB(MHalPixelFormat_e fmt);
void MDrv_XC_DIVP_GetYRInfo(MHAL_DIVP_InputInfo_t *pstDivpInputInfo, MHAL_DIVP_OutPutInfo_t *pstDivpOutputInfo, ST_XC_DIP_RYTrans *pCfg);
void MDrv_XC_DIVP_SetY2R(void *pstCmdQInfo, ST_XC_DIP_RYTrans *pstRYTran);
void MDrv_XC_DIVP_SetR2Y(void *pstCmdQInfo, ST_XC_DIP_RYTrans *pstRYTran);
void MDrv_XC_DIVP_GetYCSwapInfo(MHAL_DIVP_InputInfo_t *pstDivpInputInfo, MHAL_DIVP_OutPutInfo_t *pstDivpOutputInfo, ST_XC_DIP_YCSwap *pCfg);
void MDrv_XC_DIVP_SetYCSwap(void *pstCmdQInfo, ST_XC_DIP_YCSwap *pCfg);
void MDrv_XC_DIVP_GetUVSwapInfo(MHAL_DIVP_InputInfo_t *pstDivpInputInfo, MHAL_DIVP_OutPutInfo_t *pstDivpOutputInfo, MHAL_DIVP_InstPrivate_t *pDivpInst, ST_XC_DIP_UVSwap *pCfg);
void MDrv_XC_DIVP_SetUVSwap(void *pstCmdQInfo, ST_XC_DIP_UVSwap *pCfg);
void MDrv_XC_DIVP_Set4k_422To444_md(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow);
void MDrv_XC_DIVP_Setf422en(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow);
void MDrv_XC_DIVP_Set422To444_md(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow);
void MDrv_XC_DIVP_Setf422en_osd(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow);
void MDrv_XC_DIVP_EnableIntr(void *pstCmdQInfo, MS_U16 u8mask, MS_BOOL bEnable, SCALER_DIP_WIN eWindow);
void MDrv_XC_DIVP_ClearIntr(void *pstCmdQInfo, MS_U16 u16mask, SCALER_DIP_WIN eWindow);
void MDrv_XC_DIVP_RecodeFrameDoneInfo(void);
void MDrv_XC_DIVP_CMDQ_ClearIntr(void *pstCmdQInfo, MS_U16 u16mask, SCALER_DIP_WIN eWindow);
void MDrv_XC_DIP_Int_Sel(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow);
MS_U16 MDrv_XC_DIVP_GetIntrStatus(void *pstCmdQInfo, SCALER_DIP_WIN eWindow);
void mDrv_XC_DIVP_UpdateFPS(MHAL_DIVP_InstPrivate_t *pDivpInst);
MS_S32 MHAL_DIVP_Init(MHAL_DIVP_DeviceId_e eDevId);
MS_S32 MHAL_DIVP_DeInit(MHAL_DIVP_DeviceId_e eDevId);
MS_S32 MHAL_DIVP_GetChipCapbility(MHAL_DIVP_DeviceId_e eDevId, MS_U32 *pu32Caps);
MS_S32 MHAL_DIVP_CreateInstance(MHAL_DIVP_DeviceId_e eDevId, MS_U16 u16MaxWidth, MS_U16 u16MaxHeight, PfnAlloc pfAlloc, PfnFree pfFree, MS_U8 u8ChannelId, void **ppCtx);
MS_S32 MHAL_DIVP_DestroyInstance(void *pCtx);
MS_S32 MHAL_DIVP_CaptureTiming(void *pCtx, MHAL_DIVP_CaptureInfo_t *pstCaptureInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo);
MS_S32 MHAL_DIVP_ProcessDramData(void *pCtx, MHAL_DIVP_InputInfo_t *pstDivpInputInfo, MHAL_DIVP_OutPutInfo_t *pstDivpOutputInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo);
MS_S32 MHAL_DIVP_SetAttr(void *pCtx, MHAL_DIVP_AttrType_e eAttrType, const void *pAttrParam, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo);
MS_S32 MHAL_DIVP_EnableFrameDoneIsr(MS_BOOL bEnable);
MS_S32 MHAL_DIVP_CleanFrameDoneIsr(void);
MS_S32 MHAL_DIVP_WaitCmdQFrameDone(MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MHAL_CMDQ_EventId_e eEventId);
MS_S32 MHAL_DIVP_GetIrqNum(MS_U32 *pu32IrqNum);

char g_CtxName[32] = "DIVP_Ctx";

DivpPrivateDevData g_stDipRes[1];

static MS_BOOL g_bIsInit[1];

static MS_U32 time_start;

static MS_U32 time_end;

CamOsTsem_t gstTsem;

u32 gDipDbgLvl;

int debug_level = 1;

void MDrv_XC_DIVP_Recovery(MHAL_DIVP_InstPrivate_t *pDivpInst, SCALER_DIP_WIN eWindow)
{
    if (gDipbRecovery)
    {
        CamOsPrintf("\x1b[1;31m[%s]DIVP Recovery Start!!!! ch:%hhd is %s ProcessFC:%lu currentFC:%hu  @:%lu\n\x1b[0m", __FUNCTION__,
                    pDivpInst->u8ChannelId, HAL_XC_DIP_GetHWIdleStatus() ? "Idle" : "Active", pDivpInst->u32CurFrameCnt & 0xFFFF,
                    HAL_XC_DIP_GetHWFrameCnt(), DrvDIPGetCurTimeUs());
        HAL_XC_DIP_SetInputSrc(NULL, 0, eWindow);
        HAL_XC_DIP_EnsureIdle(NULL, eWindow);
        HAL_XC_DIP_SetInputSrc(NULL, pDivpInst->stAttr.eInputSrc, eWindow);
        HAL_XC_DIP_Trigger(NULL, eWindow);
        g_stDipRes[eWindow].u32RecoveryCnt++;
    }
    else
    {
        g_stDipRes[eWindow].u32RecoveryCnt = 0x5A28EDF;
    }
}

u8 MDrv_XC_DIVP_ClkDisable(void)
{
    return 1;
}

u8 MDrv_XC_DIVP_ClkEnable(void)
{
    return 1;
}

u8 MDrv_XC_DIVP_ClkRegister(void)
{
    return 1;
}

u8 MDrv_XC_DIVP_ClkUnregister(void)
{
    return 1;
}

void MDrv_XC_DIVP_Trigger(void *pstCmdQInfo, SCALER_DIP_WIN eWindow)
{
    HAL_XC_DIP_Trigger(pstCmdQInfo, eWindow);
}

void MDrv_XC_DIVP_Reset(void *pstCmdQInfo, SCALER_DIP_WIN eWindow)
{
    HAL_XC_DIP_Reset(pstCmdQInfo, eWindow);
}

void MDrv_XC_DIVP_EnsureIdle(void *pstCmdQInfo, SCALER_DIP_WIN eWindow)
{
    HAL_XC_DIP_EnsureIdle(pstCmdQInfo, eWindow);
}

void MDrv_XC_DIVP_Init(void *pstCmdQInfo, SCALER_DIP_WIN eWindow)
{
    HAL_XC_DIP_Init(pstCmdQInfo,eWindow);
    HAL_XC_DIP_SetHWIdleStatus(pstCmdQInfo,1);
    HAL_XC_DIP_InitReportSetting(pstCmdQInfo,g_stDipRes[eWindow].devinfo,&g_stDipRes[eWindow].eReport) ;
}

MS_BOOL DipInit(MHAL_DIVP_DeviceId_e eDevId)
{
    if (eDevId != E_MHAL_DIVP_Device0)
        return 0;

    if (gDipDbgLvl & 4)
        CamOsPrintf("\0017enDipWin = %d\n", eDevId);
    if (g_bIsInit[eDevId])
    {
        CamOsPrintf("\x1b[1;31mDIP Device ID [%d] has already init.\n\x1b[0m", eDevId);
        return 1;
    }
    g_bIsInit[eDevId] = 1;
    CamOsTsemInit(&gstTsem, 1);
    DrvDipOsMemset(g_stDipRes, 0, sizeof(g_stDipRes));
    g_stDipRes[eDevId].bIsInit = 1;
    DrvDipOsinit();
    DrvDIPOsClkOn(NULL, DIP_WINDOW);
    HAL_XC_DIP_Reset(NULL, DIP_WINDOW);
    MDrv_XC_DIVP_Init(NULL, DIP_WINDOW);
    return 1;
}

MS_BOOL DipDeInit(MHAL_DIVP_DeviceId_e eDevId)
{
    MS_BOOL MVar1;

    if (gDipDbgLvl & 0x4)
    {
        CamOsPrintf("\0017enDipWin = %d\n",eDevId);
    }
    if (eDevId == E_MHAL_DIVP_Device0)
    {
        if (g_bIsInit[0] == 0)
        {
            CamOsPrintf("\x1b[1;31mDIP Device ID [%d] has already deInit.\n\x1b[0m",0);
            MVar1 = 0;
        }
        else
        {
            MVar1 = 1;
            HAL_XC_DIP_SetInputSrc(NULL,1,DIP_WINDOW);
            DrvDIPOsClkOff(NULL,DIP_WINDOW);
            DrvDipOsDeinit();
            CamOsTsemDeinit(&gstTsem);
            g_bIsInit[0] = 0;
            DrvDipOsMemset(g_stDipRes,0,0xcc);
        }
    }
    else
    {
        MVar1 = 0;
    }
    return MVar1;
}

EN_DRV_XC_DWIN_DATA_FMT MDrv_XC_DIVP_TransPixelFormat(MHalPixelFormat_e InFmt)
{
    switch (InFmt)
    {
        case E_MHAL_PIXEL_FRAME_YUV422_YUYV:
        case E_MHAL_PIXEL_FRAME_YUV422_UYVY:
            return XC_DWIN_DATA_FMT_YUV422;
        case E_MHAL_PIXEL_FRAME_ARGB8888:
            return XC_DWIN_DATA_FMT_ARGB8888;
        case E_MHAL_PIXEL_FRAME_ABGR8888:
            return XC_DWIN_DATA_FMT_ABGR8888;
        case E_MHAL_PIXEL_FRAME_RGB565:
            return XC_DWIN_DATA_FMT_RGB565;
        case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_422:
            return XC_DWIN_DATA_FMT_YC422;
        case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420:
        case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
        case E_MHAL_PIXEL_FRAME_YUV_MST_420:
            return XC_DWIN_DATA_FMT_YUV420_SEMI_PLANER;
        case E_MHAL_PIXEL_FRAME_YC420_MSTTILE1_H264:
            return XC_DWIN_DATA_FMT_YUV420;
        case E_MHAL_PIXEL_FRAME_YC420_MSTTILE2_H265:
            return XC_DWIN_DATA_FMT_YUV420_H265;
        case E_MHAL_PIXEL_FRAME_YC420_MSTTILE3_H265:
            return XC_DWIN_DATA_FMT_YUV420_H265_10BITS;
        default:
            return XC_DWIN_DATA_FMT_MAX;
    }
}

void MDrv_XC_DIVP_GetCropInfo(MHAL_DIVP_InputInfo_t *pstDivpInputInfo, ST_XC_DIP_CROP *pstCropCfg)
{
    if (gDipDbgLvl & 0x4)
    {
        CamOsPrintf("\0017[%s]SetCrop...\n","MDrv_XC_DIVP_GetCropInfo");
    }
    pstCropCfg->enDipWin = DIP_WINDOW;
    pstCropCfg->u16SrcWidth = pstDivpInputInfo->u16InputWidth;
    pstCropCfg->u16SrcHeight = pstDivpInputInfo->u16InputHeight;
    pstCropCfg->u16CropHeight = (pstDivpInputInfo->stCropWin).u16Height;
    pstCropCfg->u16CropWidth = (pstDivpInputInfo->stCropWin).u16Width;
    pstCropCfg->u16X = (pstDivpInputInfo->stCropWin).u16X;
    pstCropCfg->u16Y = (pstDivpInputInfo->stCropWin).u16Y;
    HAL_XC_DIP_CheckCropEnable(pstCropCfg);
}

MS_S32 mDrv_XC_DIVP_LimitationCheck(MHAL_DIVP_InstPrivate_t *pDivpInst, MHAL_DIVP_InputInfo_t *pstDivpInputInfo, MHAL_DIVP_OutPutInfo_t *pstDivpOutputInfo)
{
    ST_XC_DIP_CROP stCropCfg;
    ST_XC_DIP_HVSP stHvspCfg;
    EN_DRV_XC_DWIN_DATA_FMT enInFmt = MDrv_XC_DIVP_TransPixelFormat(pstDivpInputInfo->ePxlFmt);
    EN_DRV_XC_DWIN_DATA_FMT enOutFmt = MDrv_XC_DIVP_TransPixelFormat(pstDivpOutputInfo->ePxlFmt);
    MS_BOOL bRot90;

    if (gDipDbgLvl & 4)
        CamOsPrintf("\0017[%s]InputConfigCheck...\n", __FUNCTION__);
    MDrv_XC_DIVP_GetCropInfo(pstDivpInputInfo, &stCropCfg);
    stHvspCfg.enDipWin = DIP_WINDOW;
    stHvspCfg.bRot = pDivpInst->bRot;
    stHvspCfg.u16DspWidth = pstDivpOutputInfo->u16OutputWidth;
    stHvspCfg.u16DspHeight = pstDivpOutputInfo->u16OutputHeight;
    stHvspCfg.u16SrcWidth = stCropCfg.bEnableCrop ? pstDivpInputInfo->stCropWin.u16Width : pstDivpInputInfo->u16InputWidth;
    stHvspCfg.u16SrcHeight = stCropCfg.bEnableCrop ? pstDivpInputInfo->stCropWin.u16Height : pstDivpInputInfo->u16InputHeight;
    HAL_XC_DIP_CheckHvspEnable(&stHvspCfg);

    if (gDipDbgLvl & 4)
        CamOsPrintf("\0017CropX=%d, CropY=%d\n", pstDivpInputInfo->stCropWin.u16X, pstDivpInputInfo->stCropWin.u16Y);
    if (gDipDbgLvl & 4)
        CamOsPrintf("\0017CropW=%d, CropH=%d\n", pstDivpInputInfo->stCropWin.u16Width, pstDivpInputInfo->stCropWin.u16Height);
    if (gDipDbgLvl & 4)
        CamOsPrintf("\0017pstDivpInputInfo: Addr0=0x%x, Addr1=0x%x\n", (MS_U32)pstDivpInputInfo->u64BufAddr[0], (MS_U32)pstDivpInputInfo->u64BufAddr[1]);
    if (gDipDbgLvl & 4)
        CamOsPrintf("\0017    InW=%d,       InH=%d\n", pstDivpInputInfo->u16InputWidth, pstDivpInputInfo->u16InputHeight);
    if (gDipDbgLvl & 4)
        CamOsPrintf("\0017    u16Stride=%d, ePxlFmt=%d\n", pstDivpInputInfo->u16Stride[0], pstDivpInputInfo->ePxlFmt);
    if (gDipDbgLvl & 4)
        CamOsPrintf("\0017pstDivpOutputInfo: Addr=0x%x, Addr1=0x%x\n", (MS_U32)pstDivpOutputInfo->u64BufAddr[0], (MS_U32)pstDivpOutputInfo->u64BufAddr[1]);
    if (gDipDbgLvl & 4)
        CamOsPrintf("\0017    OutW=%d,      OutH=%d\n", pstDivpOutputInfo->u16OutputWidth, pstDivpOutputInfo->u16OutputHeight);
    if (gDipDbgLvl & 4)
        CamOsPrintf("\0017    u16Stride=%d, ePxlFmt=%d\n", pstDivpOutputInfo->u16Stride[0], pstDivpOutputInfo->ePxlFmt);

    HAL_XC_DIP_CheckInputSrcDataCorrect(pDivpInst->stAttr.eInputSrc, pstDivpInputInfo->u64BufAddr, pstDivpInputInfo->u16Stride);
    if (HAL_XC_DIP_CheckDmaBaseAddressSupport(pstDivpInputInfo->u64BufAddr, enInFmt) || HAL_XC_DIP_CheckDmaBaseAddressSupport(pstDivpOutputInfo->u64BufAddr, enOutFmt))
    {
        CamOsPrintf("\x1b[1;31m[%s] Input/Output buffer address need %d alignment!!!!\n\x1b[0m", __FUNCTION__, 16);
        return -1;
    }
    if (pstDivpInputInfo->stCropWin.u16Width > 3840 || pstDivpInputInfo->stCropWin.u16Height > 3840 || pstDivpInputInfo->u16InputWidth > 3840 || pstDivpInputInfo->u16InputHeight > 3840 || pstDivpOutputInfo->u16OutputWidth > 3840 || pstDivpOutputInfo->u16OutputHeight > 3840)
    {
        CamOsPrintf("\x1b[1;31m[%s] Input/Output width/height is too large!!!!\n\x1b[0m", __FUNCTION__);
        return -1;
    }

    bRot90 = (pDivpInst->stAttr.eRotateType & ~E_MHAL_DIVP_ROTATE_180) == E_MHAL_DIVP_ROTATE_90;
    if (pstDivpOutputInfo->u16OutputWidth < (bRot90 ? 16 : 32) || pstDivpOutputInfo->u16OutputHeight < (bRot90 ? 2 : 4))
    {
        CamOsPrintf("\x1b[1;31m[%s] Output width/height is too small!!!!\n\x1b[0m", __FUNCTION__);
        return -1;
    }
    if (pstDivpInputInfo->u16InputWidth < (bRot90 ? 128 : 32) || pstDivpInputInfo->u16InputHeight < (bRot90 ? 128 : 4))
    {
        CamOsPrintf("\x1b[1;31m[%s] Input width/height is too small!!!!\n\x1b[0m", __FUNCTION__);
        return -1;
    }
    if (pstDivpInputInfo->u16InputWidth & 0xF)
    {
        CamOsPrintf("\x1b[1;31m[%s] Input width need %d alignment!!!!\n\x1b[0m", __FUNCTION__, 16);
        return -1;
    }
    if (pstDivpOutputInfo->u16OutputWidth & 1)
    {
        CamOsPrintf("\x1b[1;31m[%s] Output width need %d alignment!!!!\n\x1b[0m", __FUNCTION__, 2);
        return -1;
    }
    if (HAL_XC_DIP_CheckWidthLimit(pstDivpInputInfo->u16InputWidth))
    {
        CamOsPrintf("\x1b[1;31m[%s] Input width Set Limitation!!!!\n\x1b[0m", __FUNCTION__);
        return -1;
    }
    if ((pstDivpInputInfo->stCropWin.u16X & 1) || (pstDivpInputInfo->stCropWin.u16Width & 1) || (pstDivpInputInfo->stCropWin.u16Y & 1) || (pstDivpInputInfo->stCropWin.u16Height & 1))
    {
        CamOsPrintf("\x1b[1;31mCrop StartX/Y/width/height need %d alignment!!!!\n\x1b[0m", 2);
        return -1;
    }
    if (HAL_XC_DIP_CheckDmaFormatSupport(enInFmt))
    {
        CamOsPrintf("\x1b[1;31m[%s] Input format don't support!!!!\n\x1b[0m", __FUNCTION__);
        return -1;
    }
    if (HAL_XC_DIP_CheckDmaFormatSupport(enOutFmt))
    {
        CamOsPrintf("\x1b[1;31m[%s] Output format don't support!!!!\n\x1b[0m", __FUNCTION__);
        return -1;
    }
    if (HAL_XC_DIP_CheckDmaWidthAlignSupport(pstDivpInputInfo->u16InputWidth, enInFmt))
    {
        CamOsPrintf("\x1b[1;31mInput size need %d alignment!!!!\n\x1b[0m", 2);
        return -1;
    }
    if (HAL_XC_DIP_CheckDmaWidthAlignSupport(pstDivpOutputInfo->u16OutputWidth, enOutFmt))
    {
        CamOsPrintf("\x1b[1;31mOutput size need %d alignment!!!!\n\x1b[0m", 2);
        return -1;
    }
    if (HAL_XC_DIP_CheckDmaStrideAlignSupport(pstDivpInputInfo->u16Stride[0], enInFmt))
    {
        CamOsPrintf("\x1b[1;31mInput stride need %d alignment!!!!\n\x1b[0m", 2);
        return -1;
    }
    if (HAL_XC_DIP_CheckDmaStrideAlignSupport(pstDivpOutputInfo->u16Stride[0], enOutFmt))
    {
        CamOsPrintf("\x1b[1;31mOutput stride need %d alignment!!!!\n\x1b[0m", 2);
        return -1;
    }

    switch (pDivpInst->stAttr.eRotateType & ~E_MHAL_DIVP_ROTATE_180)
    {
        case E_MHAL_DIVP_ROTATE_90:
            if (!HAL_XC_DIP_CheckRotFormatSupport(enInFmt))
            {
                CamOsPrintf("\x1b[1;31mRotation Not support  format %d!!!!\n\x1b[0m", pstDivpInputInfo->ePxlFmt);
                return -1;
            }
            if ((pstDivpInputInfo->u16InputWidth & 0x3F) || (pstDivpInputInfo->u16InputHeight & 0x3F) || (pstDivpOutputInfo->u16OutputWidth & 0xF) || (pstDivpOutputInfo->u16OutputHeight & 1))
            {
                CamOsPrintf("\x1b[1;31mNeed Input (%d,%d), Output (%d,%d) alignment with Rotation 90/270!!!!\n\x1b[0m", 64, 64, 16, 2);
                return -1;
            }
            if (stCropCfg.bEnableCrop)
            {
                CamOsPrintf("\x1b[1;31mCan't support Crop with Rotation!!!!\n\x1b[0m");
                return -1;
            }
            if (stHvspCfg.bEnableHsp || stHvspCfg.bEnableVsp)
            {
                CamOsPrintf("\x1b[1;31mCan't support scaling up/down with Rotation!!!!\n\x1b[0m");
                return -1;
            }
            if (pDivpInst->stAttr.stMirror.bHMirror)
            {
                CamOsPrintf("\x1b[1;31mCan't support H mirror with Rotation!!!!\n\x1b[0m");
                return -1;
            }
            if (pDivpInst->stAttr.stMirror.bVMirror)
            {
                CamOsPrintf("\x1b[1;31mCan't support V mirror with Rotation!!!!\n\x1b[0m");
                return -1;
            }
            break;
        case E_MHAL_DIVP_ROTATE_NONE:
            if (stHvspCfg.bEnableHsp || stHvspCfg.bEnableVsp)
            {
                if ((pstDivpInputInfo->stCropWin.u16Width / pstDivpOutputInfo->u16OutputWidth) > 6)
                {
                    CamOsPrintf("\x1b[1;31mHScaling ratio (in/out) can't larger than %d !!!!\n\x1b[0m", 6);
                    return -1;
                }
                if ((pstDivpInputInfo->stCropWin.u16Height / pstDivpOutputInfo->u16OutputHeight) > 4)
                {
                    CamOsPrintf("\x1b[1;31mVScaling ratio (in/out) can't larger than %d !!!!\n\x1b[0m", 4);
                    return -1;
                }
            }
            break;
        default:
            CamOsPrintf("\x1b[1;31mRotation type error!!!!\n\x1b[0m");
            return -1;
    }
    return 0;
}

void MDrv_XC_DIVP_SetInputSrc(void *pstCmdQInfo, MHAL_DIVP_InstPrivate_t *pDivpInst, SCALER_DIP_WIN eWindow)
{
    if (gDipDbgLvl & 0x4)
    {
        CamOsPrintf("\0017[%s]SetInputSrc...\n","MDrv_XC_DIVP_SetInputSrc");
        if (gDipDbgLvl & 0x4)
        {
            CamOsPrintf("\0017[%s]InputSrc : %d\n","MDrv_XC_DIVP_SetInputSrc",(pDivpInst->stAttr).eInputSrc);
        }
    }
    HAL_XC_DIP_SetInputSrc(pstCmdQInfo,(pDivpInst->stAttr).eInputSrc,eWindow);
}

void MDrv_XC_DIVP_SetMirror(void *pstCmdQInfo, MHAL_DIVP_InstPrivate_t *pDivpInst, SCALER_DIP_WIN eWindow)
{
    char *pcVar1;

    if (((gDipDbgLvl & 0x4) != 0) && (CamOsPrintf("\0017[%s]SetMirror...\n","MDrv_XC_DIVP_SetMirror"), (gDipDbgLvl & 0x4) != 0))
    {
        if ((pDivpInst->stAttr).stMirror.bHMirror == 0)
        {
            pcVar1 = "Disable";
        }
        else
        {
            pcVar1 = "Enable";
        }
        CamOsPrintf("\0017[%s]HMirror : %s\n","MDrv_XC_DIVP_SetMirror",pcVar1);
        if (gDipDbgLvl & 0x4)
        {
            if ((pDivpInst->stAttr).stMirror.bVMirror == 0)
            {
                pcVar1 = "Disable";
            }
            else
            {
                pcVar1 = "Enable";
            }
            CamOsPrintf("\0017[%s]VMirror : %s\n","MDrv_XC_DIVP_SetMirror",pcVar1);
        }
    }
    HAL_XC_DIP_SetMirror (pstCmdQInfo,(pDivpInst->stAttr).stMirror.bHMirror,(pDivpInst->stAttr).stMirror.bVMirror ,eWindow);
}

void MDrv_XC_DIVP_GetRotationInfo(ST_XC_DIP_Rotation *pCfg, MHAL_DIVP_InstPrivate_t *pDivpInst)
{
    u8 *puVar1;

    if (((gDipDbgLvl & 0x4) != 0) && (CamOsPrintf("\0017[%s]SetRotation...\n","MDrv_XC_DIVP_GetRotationInfo"), (gDipDbgLvl & 0x4) != 0))
    {
        puVar1 = "90";
        if ((pDivpInst->stAttr).eRotateType != E_MHAL_DIVP_ROTATE_90)
        {
            puVar1 = "270";
        }
        CamOsPrintf("\0017[%s]Rotate : %s\n","MDrv_XC_DIVP_GetRotationInfo",puVar1);
    }
    pCfg->bRot = pDivpInst->bRot;
    pCfg->eRotationType = (u32)((pDivpInst->stAttr).eRotateType != E_MHAL_DIVP_ROTATE_90);
    pCfg->enDataFmt = (pDivpInst->stDiprInfo).enDataFmt;
    pCfg->u16SrcWidth = (pDivpInst->stDiprInfo).u16Width;
    pCfg->u16SrcHeight = (pDivpInst->stDiprInfo).u16Height;
    pCfg->u16DspWidth = (pDivpInst->stDipwInfo).u16Width;
    pCfg->u16DspHeight = (pDivpInst->stDipwInfo).u16Height;
    pCfg->enDipWin = DIP_WINDOW;
}

void MDrv_XC_DIVP_SetRotation(void *pstCmdQInfo, ST_XC_DIP_Rotation *pCfg)
{
    HAL_XC_DIP_SetRotation(pstCmdQInfo, pCfg);
}

void MDrv_XC_DIVP_SetWriteFmt(void *pstCmdQInfo, EN_DRV_XC_DWIN_DATA_FMT fmt, SCALER_DIP_WIN eWindow)
{
    HAL_XC_DIP_SetWriteFmt(pstCmdQInfo, fmt, eWindow);
}

void MDrv_XC_DIVP_SetRGBSwap(void *pstCmdQInfo, MS_BOOL bRGBSwap, SCALER_DIP_WIN eWindow, MS_BOOL mode)
{
    HAL_XC_DIP_SetRGBSwap(pstCmdQInfo, bRGBSwap, eWindow, mode);
}

void MDrv_XC_DIVP_SetCrop(void *pstCmdQInfo, ST_XC_DIP_CROP *pstCropCfg)
{
    HAL_XC_DIP_SetCrop(pstCmdQInfo, pstCropCfg);
}

void MDrv_XC_DIVP_GetScalingInfo(ST_XC_DIP_CROP *pstCropCfg, ST_XC_DIP_PROPERTY *pstDIPWProperty, ST_XC_DIP_HVSP *pstHvspCfg)
{
    MS_U16 MVar1;

    if (gDipDbgLvl & 0x4)
    {
        CamOsPrintf("\0017[%s]SetScaling...\n","MDrv_XC_DIVP_GetScalingInfo");
    }
    pstHvspCfg->enDipWin = DIP_WINDOW;
    pstHvspCfg->u16DspHeight = pstDIPWProperty->u16Height;
    pstHvspCfg->u16DspWidth = pstDIPWProperty->u16Width;
    if (pstCropCfg->bEnableCrop == 0)
    {
        MVar1 = pstCropCfg->u16SrcWidth;
    }
    else
    {
        MVar1 = pstCropCfg->u16CropWidth;
    }
    pstHvspCfg->u16SrcWidth = MVar1;
    if (pstCropCfg->bEnableCrop == 0)
    {
        MVar1 = pstCropCfg->u16SrcHeight;
    }
    else
    {
        MVar1 = pstCropCfg->u16CropHeight;
    }
    pstHvspCfg->u16SrcHeight = MVar1;
    pstHvspCfg->bRot = pstDIPWProperty->bRot;
    HAL_XC_DIP_CheckHvspEnable(pstHvspCfg);
}

void MDrv_XC_DIVP_SetScaling(void *pstCmdQInfo, ST_XC_DIP_HVSP *pstHvspCfg)
{
    HAL_XC_DIP_SetScaling(pstCmdQInfo, pstHvspCfg);
}

MS_U16 MDrv_XC_DIVP_GetLfs(ST_XC_DIP_PROPERTY *pstDiprInfo)
{
    u16 uVar1;
    MS_U16 MVar2;
    u64 uVar3;
    MS_U64 u64Remain;

    MVar2 = HAL_XC_DIP_GetBPP(pstDiprInfo->enDataFmt);
    if ((pstDiprInfo->u16Pitch == 0) || (MVar2 == 0))
    {
        uVar1 = pstDiprInfo->u16Width;
    }
    else
    {
        uVar3 = CamOsMathDivU64((u64)(u32)pstDiprInfo->u16Pitch,(u64)MVar2,&u64Remain);
        uVar1 = (u16)uVar3;
        if (uVar1 < pstDiprInfo->u16Width)
        {
            CamOsPrintf("\x1b[1;31mPitch is not correct\n\x1b[0m",(int)(uVar3 >> 0x20));
            return 0;
        }
    }
    if (gDipDbgLvl & 0x4)
    {
        CamOsPrintf("\0017[DIPR]u16Bpp=%d, u16LineOft=%d\n",MVar2,uVar1);
    }
    return uVar1;
}

void MDrv_XC_DIVP_GetDiprInfo(MHAL_DIVP_InputInfo_t *pstDivpInputInfo, MHAL_DIVP_InstPrivate_t *pDivpInst)
{
    ST_XC_DIP_PROPERTY *pstProperty = &pDivpInst->stDiprInfo;

    if (gDipDbgLvl & 4)
        CamOsPrintf("\0017[%s]SetDIPRProperty...\n", __FUNCTION__);
    DrvDipOsMemset(pstProperty, 0, sizeof(ST_XC_DIP_PROPERTY));
    pstProperty->u16Width = pstDivpInputInfo->u16InputWidth;
    pstProperty->u16Height = pstDivpInputInfo->u16InputHeight;
    pstProperty->u16Pitch = pstDivpInputInfo->u16Stride[0];
    pstProperty->u32YBufAddr = pstDivpInputInfo->u64BufAddr[0];
    pstProperty->u32CBufAddr = pstDivpInputInfo->u64BufAddr[1];
    pstProperty->enDataFmt = MDrv_XC_DIVP_TransPixelFormat(pstDivpInputInfo->ePxlFmt);
    pstProperty->u16Pitch = MDrv_XC_DIVP_GetLfs(pstProperty);
    pstProperty->bRot = pDivpInst->bRot;
}

void MDrv_XC_DIVP_GetDipwInfo(MHAL_DIVP_OutPutInfo_t *pstDivpOutputInfo, MHAL_DIVP_InstPrivate_t *pDivpInst)
{
    ST_XC_DIP_PROPERTY *pstProperty = &pDivpInst->stDipwInfo;

    if (gDipDbgLvl & 4)
        CamOsPrintf("\0017[%s]SetDIPWProperty...\n", __FUNCTION__);
    DrvDipOsMemset(pstProperty, 0, sizeof(ST_XC_DIP_PROPERTY));
    pstProperty->u16Width = pstDivpOutputInfo->u16OutputWidth;
    pstProperty->u16Height = pstDivpOutputInfo->u16OutputHeight;
    pstProperty->u16Pitch = pstDivpOutputInfo->u16Stride[0];
    pstProperty->u32YBufAddr = pstDivpOutputInfo->u64BufAddr[0];
    pstProperty->u32CBufAddr = pstDivpOutputInfo->u64BufAddr[1];
    pstProperty->enDataFmt = MDrv_XC_DIVP_TransPixelFormat(pstDivpOutputInfo->ePxlFmt);
    pstProperty->u16Pitch = MDrv_XC_DIVP_GetLfs(pstProperty);
    pstProperty->bRot = pDivpInst->bRot;
}

void MDrv_XC_DIVP_SetDIPRTileReqNum(void *pstCmdQInfo, ST_XC_DIP_PROPERTY *pstDIPRProperty, SCALER_DIP_WIN eWindow)
{
    MS_BOOL MVar1;

    MVar1 = HAL_XC_DIP_CheckSetDIPRTileReqNum(pstDIPRProperty);
    if (MVar1 != 0)
    {
        HAL_XC_DIP_SetDIPRTileReqNum(pstCmdQInfo,pstDIPRProperty,eWindow);
        return;
    }
}

void MDrv_XC_DIVP_SetDIPTileReqNum(void *pstCmdQInfo, ST_XC_DIP_PROPERTY *pstDIPWProperty, SCALER_DIP_WIN eWindow)
{
    MS_BOOL MVar1;

    MVar1 = HAL_XC_DIP_CheckSetDIPTileReqNum(pstDIPWProperty);
    if (MVar1 != 0)
    {
        HAL_XC_DIP_SetDIPTileReqNum(pstCmdQInfo,pstDIPWProperty,eWindow);
        return;
    }
}

void MDrv_XC_DIVP_SetDIPRProperty(void *pstCmdQInfo, ST_XC_DIP_PROPERTY *pstDiprInfo, SCALER_DIP_WIN eWindow)
{
    HAL_XC_DIP_SetMiuSelect(pstCmdQInfo,pstDiprInfo,eWindow,0);
    HAL_XC_DIP_SetDIPRProperty(pstCmdQInfo,pstDiprInfo,eWindow);
    MDrv_XC_DIVP_SetDIPRTileReqNum(pstCmdQInfo,pstDiprInfo,eWindow);
}

void MDrv_XC_DIVP_SetDIPWProperty(void *pstCmdQInfo, ST_XC_DIP_PROPERTY *pstDIPWProperty, SCALER_DIP_WIN eWindow)
{
    HAL_XC_DIP_SetMiuSelect(pstCmdQInfo,pstDIPWProperty,eWindow,1);
    HAL_XC_DIP_SetDIPWProperty(pstCmdQInfo,pstDIPWProperty,eWindow);
    MDrv_XC_DIVP_SetDIPTileReqNum(pstCmdQInfo,pstDIPWProperty,eWindow);
}

MS_BOOL MDrv_XC_DIVP_IsRGB(MHalPixelFormat_e fmt)
{
    if (fmt < E_MHAL_PIXEL_FRAME_YUV422_YVYU)
        return ~(u8)(0x5801 >> (fmt & 0xff)) & 1;
    return 1;
}

void MDrv_XC_DIVP_GetYRInfo(MHAL_DIVP_InputInfo_t *pstDivpInputInfo, MHAL_DIVP_OutPutInfo_t *pstDivpOutputInfo, ST_XC_DIP_RYTrans *pCfg)
{
    pCfg->bInputRGB = MDrv_XC_DIVP_IsRGB(pstDivpInputInfo->ePxlFmt);
    pCfg->bOutputRGB = MDrv_XC_DIVP_IsRGB(pstDivpOutputInfo->ePxlFmt);
    pCfg->enDipWin = DIP_WINDOW;
}

void MDrv_XC_DIVP_SetY2R(void *pstCmdQInfo, ST_XC_DIP_RYTrans *pstRYTran)
{
    HAL_XC_DIP_CheckToSetY2R(pstRYTran);
    HAL_XC_DIP_SetY2R(pstCmdQInfo,pstRYTran->bEn,pstRYTran->enDipWin);
}

void MDrv_XC_DIVP_SetR2Y(void *pstCmdQInfo, ST_XC_DIP_RYTrans *pstRYTran)
{
    HAL_XC_DIP_CheckToSetR2Y(pstRYTran);
    HAL_XC_DIP_SetR2Y(pstCmdQInfo,pstRYTran->bEn,pstRYTran->enDipWin);
}

void MDrv_XC_DIVP_GetYCSwapInfo(MHAL_DIVP_InputInfo_t *pstDivpInputInfo, MHAL_DIVP_OutPutInfo_t *pstDivpOutputInfo, ST_XC_DIP_YCSwap *pCfg)
{
    pCfg->bInYCSwap = pstDivpInputInfo->ePxlFmt == E_MHAL_PIXEL_FRAME_YUV422_UYVY;
    pCfg->bOutYCSwap = pstDivpOutputInfo->ePxlFmt == E_MHAL_PIXEL_FRAME_YUV422_UYVY;
    pCfg->enDipWin = DIP_WINDOW;
}

void MDrv_XC_DIVP_SetYCSwap(void *pstCmdQInfo, ST_XC_DIP_YCSwap *pCfg)
{
    HAL_XC_DIP_SetYCSwap(pstCmdQInfo, pCfg);
}

void MDrv_XC_DIVP_GetUVSwapInfo(MHAL_DIVP_InputInfo_t *pstDivpInputInfo, MHAL_DIVP_OutPutInfo_t *pstDivpOutputInfo, MHAL_DIVP_InstPrivate_t *pDivpInst, ST_XC_DIP_UVSwap *pCfg)
{
    u8 bVar1;

    bVar1 = HAL_XC_DIP_CheckMirrorNeedUVSwap (&pDivpInst->stDipwInfo,(pDivpInst->stAttr).stMirror.bHMirror, (pDivpInst->stAttr).stMirror.bVMirror);
    pCfg->bInUVSwap = pstDivpInputInfo->ePxlFmt == E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21;
    if (pstDivpOutputInfo->ePxlFmt == E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21)
        bVar1 = bVar1 ^ 1;
    pCfg->bOutUVSwap = bVar1;
    pCfg->enDipWin = DIP_WINDOW;
}

void MDrv_XC_DIVP_SetUVSwap(void *pstCmdQInfo, ST_XC_DIP_UVSwap *pCfg)
{
    HAL_XC_DIP_SetUVSwap(pstCmdQInfo, pCfg);
}

void MDrv_XC_DIVP_Set4k_422To444_md(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow)
{
    HAL_XC_DIP_Set4k_422To444_md(pstCmdQInfo, bEnable, eWindow);
}

void MDrv_XC_DIVP_Setf422en(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow)
{
    HAL_XC_DIP_Setf422en(pstCmdQInfo, bEnable, eWindow);
}

void MDrv_XC_DIVP_Set422To444_md(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow)
{
    HAL_XC_DIP_Set422To444_md(pstCmdQInfo, bEnable, eWindow);
}

void MDrv_XC_DIVP_Setf422en_osd(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow)
{
    HAL_XC_DIP_Setf422en_osd(pstCmdQInfo, bEnable, eWindow);
}

void MDrv_XC_DIVP_EnableIntr(void *pstCmdQInfo, MS_U16 u8mask, MS_BOOL bEnable, SCALER_DIP_WIN eWindow)
{
    HAL_XC_DIP_EnableIntr(pstCmdQInfo, u8mask, bEnable, eWindow);
}

void MDrv_XC_DIVP_ClearIntr(void *pstCmdQInfo, MS_U16 u16mask, SCALER_DIP_WIN eWindow)
{
    HAL_XC_DIP_ClearIntr(pstCmdQInfo,u16mask,eWindow);
    if (g_stDipRes[0].bUpdateHvsp == 2)
    {
        g_stDipRes[0].bUpdateHvsp = 3;
        CamOsTsemUp(&gstTsem);
        return;
    }
}

void MDrv_XC_DIVP_RecodeFrameDoneInfo(void)
{
    MS_U16 MVar1;

    MVar1 = HAL_XC_DIP_GetHWIdleStatus();
    if (MVar1 != 0)
    {
        g_stDipRes[0].stBufferInfo.stDoneInfo.u16ChanId = HAL_XC_DIP_GetHWCh();
        g_stDipRes[0].stBufferInfo.stDoneInfo.u16FrameId = HAL_XC_DIP_GetHWFrameCnt();
        g_stDipRes[0].stBufferInfo.stDoneInfo.u32DoneTimeStamp = DrvDIPGetCurTimeUs();
        DrvDipOsMemcpy(&g_stDipRes[0].stBufferInfo.stPrepareInfo,&g_stDipRes[0].stBufferInfo,8);
        return;
    }
    DrvDipOsMemcpy(&g_stDipRes[0].stBufferInfo,&g_stDipRes[0].stBufferInfo.stPrepareInfo,8);
    g_stDipRes[0].stBufferInfo.stPrepareInfo.u16ChanId = HAL_XC_DIP_GetHWCh();
    g_stDipRes[0].stBufferInfo.stPrepareInfo.u16FrameId = HAL_XC_DIP_GetHWFrameCnt();
    g_stDipRes[0].stBufferInfo.stPrepareInfo.u32DoneTimeStamp = DrvDIPGetCurTimeUs();
}

void MDrv_XC_DIVP_CMDQ_ClearIntr(void *pstCmdQInfo, MS_U16 u16mask, SCALER_DIP_WIN eWindow)
{
    HAL_XC_DIP_CMDQ_ClearIntr(pstCmdQInfo, u16mask, eWindow);
}

void MDrv_XC_DIP_Int_Sel(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow)
{
    HAL_XC_DIP_Int_Sel(pstCmdQInfo, bEnable, eWindow);
}

MS_U16 MDrv_XC_DIVP_GetIntrStatus(void *pstCmdQInfo, SCALER_DIP_WIN eWindow)
{
    return HAL_XC_DIP_GetIntrStatus(pstCmdQInfo, eWindow);
}

void mDrv_XC_DIVP_UpdateFPS(MHAL_DIVP_InstPrivate_t *pDivpInst)
{
    MS_U32 MVar1;
    u32 uVar3;
    u32 uVar4;

    MVar1 = DrvDIPGetCurTimeUs();
    uVar3 = pDivpInst->u32CurFrameCnt + 1;
    pDivpInst->u32CurFrameCnt = uVar3;
    uVar4 = MVar1 / 1000;
    if (pDivpInst->u64PreTime == 0)
    {
        pDivpInst->u64PreTime = uVar4;
        pDivpInst->u32PreFrameCnt = 0;
        pDivpInst->u32CurFrameCnt = 0;
    }
    else
    {
        if ((pDivpInst->u64PreTime <= uVar4) && (pDivpInst->u32PreFrameCnt <= uVar3))
        {
            if (uVar4 < pDivpInst->u64PreTime + 1000)
                return;
            MVar1 = (((uVar3 - pDivpInst->u32PreFrameCnt) * 1000) / (uVar4 - pDivpInst->u64PreTime));
            pDivpInst->fps = MVar1;
        }
        pDivpInst->u64PreTime = uVar4;
        pDivpInst->u32PreFrameCnt = uVar3;
    }
}

MS_S32 MHAL_DIVP_Init(MHAL_DIVP_DeviceId_e eDevId)
{
    MS_BOOL MVar1;

    if (eDevId == E_MHAL_DIVP_Device0)
    {
        MVar1 = DipInit(E_MHAL_DIVP_Device0);
        if (MVar1 != 0)
        {
            return 0;
        }
        CamOsPrintf("\x1b[1;31mDipInit fail .\n\x1b[0m");
    }
    else
    {
        CamOsPrintf("\x1b[1;31m[%s] Device ID is not support : eDevId = %u .\n\x1b[0m","MHAL_DIVP_Init",eDevId);
    }
    return -1;
}

MS_S32 MHAL_DIVP_DeInit(MHAL_DIVP_DeviceId_e eDevId)
{
    if (eDevId != E_MHAL_DIVP_Device0)
    {
        CamOsPrintf("\x1b[1;31m[%s] Device ID is not support : eDevId = %u .\n\x1b[0m", __FUNCTION__, eDevId);
        return -1;
    }
    if (!DipDeInit(eDevId))
    {
        CamOsPrintf("\x1b[1;31mDipDeInit fail .\n\x1b[0m");
        return -1;
    }
    return 0;
}

MS_S32 MHAL_DIVP_GetChipCapbility(MHAL_DIVP_DeviceId_e eDevId, MS_U32 *pu32Caps)
{
    ST_XC_DIP_Cap stCfg;

    if (pu32Caps == NULL)
    {
        stCfg.enDipWin = (SCALER_DIP_WIN)pu32Caps;
        CamOsPrintf("\x1b[1;31mNull pointer : pu32Caps = %p .\n\x1b[0m", pu32Caps);
        return -1;
    }
    stCfg.enDipWin = eDevId;
    return HAL_XC_DIP_GetChipCapbility(&stCfg,pu32Caps);
}

MS_S32 MHAL_DIVP_CreateInstance(MHAL_DIVP_DeviceId_e eDevId, MS_U16 u16MaxWidth, MS_U16 u16MaxHeight, PfnAlloc pfAlloc, PfnFree pfFree, MS_U8 u8ChannelId, void **ppCtx)
{
    MHAL_DIVP_InstPrivate_t *pstCfg;
    u32 uVar1;
    u32 uVar2;
    u32 uVar3;
    u32 uVar4;

    uVar1 = (u32)u16MaxHeight;
    uVar2 = (u32)u16MaxWidth;
    if (eDevId == E_MHAL_DIVP_Device0)
    {
        uVar3 = uVar2;
        uVar4 = uVar1;
        if (gDipDbgLvl & 0x4)
        {
            CamOsPrintf("\0017id = %d, MaxW = %d, MaxH = %d\n",0,uVar2,uVar1);
        }
        if ((uVar2 < 0xf01) && (uVar1 < 0xf01))
        {
            pstCfg = CamOsMemAlloc(0xc0);
            if (pstCfg == NULL)
            {
                CamOsPrintf("\x1b[1;31m[%s] DIP malloc error, pDivpInst == NULL\n\x1b[0m","MHAL_DIVP_CreateInstance");
            }
            else
            {
                DrvDipOsMemset(pstCfg,0,0xc0);
                pstCfg->bRot = 0;
                pstCfg->bInit = 1;
                pstCfg->eId = E_MHAL_DIVP_Device0;
                pstCfg->nMaxWidth = u16MaxWidth;
                pstCfg->nMaxHeight = u16MaxHeight;
                *(u32 *)&pstCfg->u64AllocAddr = 0;
                *(u32 *)((int)&pstCfg->u64AllocAddr + 4) = 0;
                pstCfg->u32AllocSize = 0;
                if (pfAlloc != (PfnAlloc)0x0)
                {
                    pstCfg->pfAlloc = pfAlloc;
                    g_stDipRes[0].pfAlloc = pfAlloc;
                }
                if (pfFree != (PfnFree)0x0)
                {
                    pstCfg->pfFree = pfFree;
                    g_stDipRes[0].pfFree = pfFree;
                }
                g_stDipRes[0].u8NumOpening = g_stDipRes[0].u8NumOpening + 1;
                CamOsSnprintf(pstCfg->pCtxString,0x20,"%s%d",g_CtxName,g_stDipRes[0].u8NumOpening);
                pstCfg->u8ChannelId = 0;
                do
                {
                    uVar2 = (u32)pstCfg->u8ChannelId;
                    if (g_stDipRes[0].ctx[uVar2] == NULL)
                    {
                        g_stDipRes[0].ctx[uVar2] = pstCfg;
                        *ppCtx = pstCfg;
                        if ((gDipDbgLvl & 4) == 0)
                        {
                            return 0;
                        }
                        CamOsPrintf("\0017[%s] NumOpen=%d, ChanId=%d Ctx=0x%x\n",pstCfg->pCtxString,g_stDipRes[0].u8NumOpening, pstCfg->u8ChannelId,pstCfg);
                        return 0;
                    }
                    pstCfg->u8ChannelId = (MS_U8)(uVar2 + 1);
                } while ((uVar2 + 1 & 0xff) < 0x22);
                CamOsPrintf("\x1b[1;31m[%s] Open too many channels!!!!\n\x1b[0m","MHAL_DIVP_CreateInstance");
                CamOsMemRelease(pstCfg);
            }
        }
        else
        {
            CamOsPrintf("\x1b[1;31m[%s] Input parameter error : u16MaxWidth = %d(limit=%d), u16MaxHeight = %d(limit=%d)\n\x1b[0m","MHAL_DIVP_CreateInstance",uVar2,0xf00,uVar1,0xf00);
        }
    }
    else
    {
        CamOsPrintf("\x1b[1;31m[%s] Device ID is not support : eDevId = %u .\n\x1b[0m","MHAL_DIVP_CreateInstance",eDevId);
    }
    return -1;
}

MS_S32 MHAL_DIVP_DestroyInstance(void *pCtx)
{
    MS_U8 MVar1;
    MS_S32 MVar2;
    SCALER_DIP_WIN eWindow;

    if (pCtx == NULL)
    {
        CamOsPrintf("\x1b[1;31m[%s] Free memory error, pDivpInst == NULL\n\x1b[0m","MHAL_DIVP_DestroyInstance");
LAB_0005c3e2:
        MVar2 = -1;
    }
    else
    {
        eWindow = *(SCALER_DIP_WIN *)((int)pCtx + 4);
        if (gDipDbgLvl & 0x4)
        {
            CamOsPrintf("\0017pDivpInst = 0x%x, enDipWin = %d\n",pCtx,eWindow);
        }
        g_stDipRes[eWindow].ctx[*(u8 *)((int)pCtx + 8)] = NULL;
        MVar1 = g_stDipRes[eWindow].u8NumOpening;
        if ((MVar1 == 0) || (g_stDipRes[eWindow].u8NumOpening = MVar1 + 0xff, MVar1 == 1))
        {
            MDrv_XC_DIVP_Init(NULL,eWindow);
        }
        if (*(int *)((int)pCtx + 0x10) != 0 || *(int *)((int)pCtx + 0x14) != 0)
        {
            if (g_stDipRes[*(int *)((int)pCtx + 4)].pfFree == (PfnFree)0x0)
            {
                CamOsPrintf("\x1b[1;31m[%s] pfMemFree is null(%p).\n\x1b[0m","MHAL_DIVP_DestroyInstance",g_stDipRes[*(int *)((int)pCtx + 4)].pfFree);
                goto LAB_0005c3e2;
            }
            (*g_stDipRes[*(int *)((int)pCtx + 4)].pfFree)(*(MS_U64 *)((int)pCtx + 0x10));
        }
        if (*(int *)((int)pCtx + 0x1c) != 0)
        {
            *(u32 *)((int)pCtx + 0x1c) = 0;
        }
        if (*(int *)((int)pCtx + 0x20) != 0)
        {
            *(u32 *)((int)pCtx + 0x20) = 0;
        }
        CamOsMemRelease(pCtx);
        MVar2 = 0;
    }
    return MVar2;
}

MS_S32 MHAL_DIVP_CaptureTiming(void *pCtx, MHAL_DIVP_CaptureInfo_t *pstCaptureInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo)
{
    CamOsPrintf("\x1b[1;31m[%s] is not support .\n\x1b[0m", __FUNCTION__);
    return -1;
}

MS_S32 MHAL_DIVP_ProcessDramData(void *pCtx, MHAL_DIVP_InputInfo_t *pstDivpInputInfo, MHAL_DIVP_OutPutInfo_t *pstDivpOutputInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo)
{
    u32 uVar1;
    MS_S32 MVar2;
    MS_U32 MVar3;
    ST_XC_DIP_RYTrans stRYTran;
    ST_XC_DIP_YCSwap stYCSwap;
    ST_XC_DIP_UVSwap stUVSwap;
    ST_XC_DIP_HVSP stHvspCfg;
    ST_XC_DIP_CROP stCropCfg;
    ST_XC_DIP_Rotation stRot;

    do
    {
        if (g_stDipRes[0].bUpdateHvsp == 0)
        {
LAB_0005c482:
            if (pstCmdQInfo != NULL)
                g_stDipRes[0].bUpdateHvsp = 4;
            MVar2 = mDrv_XC_DIVP_LimitationCheck(pCtx,pstDivpInputInfo,pstDivpOutputInfo);
            if (MVar2 == 0)
            {
                HAL_XC_DIP_EnsureIdle(pstCmdQInfo,DIP_WINDOW);
                g_stDipRes[0].u8FinalChannelId = *(MS_U8 *)((int)pCtx + 8);
                g_stDipRes[0].pstCmdQInfo = pstCmdQInfo;
                time_start = DrvDIPGetCurTimeUs();
                HAL_CMDQ_MultiWrite_Init();
                MDrv_XC_DIVP_SetInputSrc(pstCmdQInfo,pCtx,DIP_WINDOW);
                MDrv_XC_DIVP_GetDiprInfo(pstDivpInputInfo,pCtx);
                MDrv_XC_DIVP_SetDIPRProperty (pstCmdQInfo,(ST_XC_DIP_PROPERTY *)((int)pCtx + 0x74),DIP_WINDOW);
                MDrv_XC_DIVP_GetDipwInfo(pstDivpOutputInfo,pCtx);
                MDrv_XC_DIVP_SetDIPWProperty (pstCmdQInfo,(ST_XC_DIP_PROPERTY *)((int)pCtx + 0x8c),DIP_WINDOW);
                MDrv_XC_DIVP_SetMirror(pstCmdQInfo,pCtx,DIP_WINDOW);
                MDrv_XC_DIVP_GetRotationInfo(&stRot,pCtx);
                HAL_XC_DIP_SetRotation(pstCmdQInfo,&stRot);
                MDrv_XC_DIVP_GetCropInfo(pstDivpInputInfo,&stCropCfg);
                HAL_XC_DIP_SetCrop(pstCmdQInfo,&stCropCfg);
                MDrv_XC_DIVP_GetScalingInfo(&stCropCfg,(ST_XC_DIP_PROPERTY *)((int)pCtx + 0x8c),&stHvspCfg);
                HAL_XC_DIP_SetScaling(pstCmdQInfo,&stHvspCfg);
                MDrv_XC_DIVP_GetYRInfo(pstDivpInputInfo,pstDivpOutputInfo,&stRYTran);
                MDrv_XC_DIVP_SetY2R(pstCmdQInfo,&stRYTran);
                MDrv_XC_DIVP_SetR2Y(pstCmdQInfo,&stRYTran);
                MDrv_XC_DIVP_GetYCSwapInfo(pstDivpInputInfo,pstDivpOutputInfo,&stYCSwap);
                HAL_XC_DIP_SetYCSwap(pstCmdQInfo,&stYCSwap);
                MDrv_XC_DIVP_GetUVSwapInfo(pstDivpInputInfo,pstDivpOutputInfo,pCtx,&stUVSwap);
                HAL_XC_DIP_SetUVSwap(pstCmdQInfo,&stUVSwap);
                if (gDipDbgLvl & 0x4)
                {
                    CamOsPrintf("\0017[%s]Trigger...\n","MHAL_DIVP_ProcessDramData");
                }
                HAL_XC_DIP_Trigger(pstCmdQInfo,DIP_WINDOW);
                if (gDipDbgLvl & 0x4)
                {
                    CamOsPrintf("\0017[%s]Trigger done!\n","MHAL_DIVP_ProcessDramData");
                }
                mDrv_XC_DIVP_UpdateFPS(pCtx);
                HAL_XC_DIP_SetHWCh(pstCmdQInfo,(u16)*(u8 *)((int)pCtx + 8));
                HAL_XC_DIP_SetHWFrameCnt(pstCmdQInfo,*(MS_U16 *)((int)pCtx + 0xac));
                HAL_CMDQ_MultiWrite_End(pstCmdQInfo);
                MVar3 = DrvDIPGetCurTimeUs();
                *(MS_U32 *)((int)pCtx + 0xb8) = MVar3 - time_start;
                if (pstCmdQInfo != NULL && g_stDipRes[0].bUpdateHvsp == 4)
                    g_stDipRes[0].bUpdateHvsp = 0;
            }
            return MVar2;
        }
        uVar1 = CamOsTsemTimedDown(&gstTsem,5000);
        if (uVar1 == 0xfffffffc)
        {
            CamOsPrintf("\x1b[1;31m[%s]HVSP update Maybe Fail\n\x1b[0m","MHAL_DIVP_ProcessDramData");
            g_stDipRes[0].bUpdateHvsp = 0;
            goto LAB_0005c482;
        }
        CamOsTsemUp(&gstTsem);
    } while( true );
}

MS_S32 MHAL_DIVP_SetAttr(void *pCtx, MHAL_DIVP_AttrType_e eAttrType, const void *pAttrParam, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo)
{
    u8 bVar1;
    u8 bVar2;
    u32 uVar3;
    u8 *puVar4;
    MS_S32 MVar5;
    int iVar6;
    u32 uVar7;
    bool bVar8;

    if (pCtx == NULL)
    {
        puVar4 = "\x1b[1;31mNo instance existed, please get an instance by calling MHAL_DIVP_CreateInstance() first\n\x1b[0m";
LAB_0005c5e4:
        CamOsPrintf(puVar4);
        MVar5 = -1;
    }
    else
    {
        switch(eAttrType)
        {
            case E_MHAL_DIVP_ATTR_TNR:
            iVar6 = *(int *)pAttrParam;
            *(int *)((int)pCtx + 0x34) = iVar6;
            if (iVar6 != 0)
            {
                puVar4 = "\x1b[1;31m[%s] E_MHAL_DIVP_ATTR_TNR is not support .\n\x1b[0m";
LAB_0005c60a:
                CamOsPrintf(puVar4,"MHAL_DIVP_SetAttr");
                return 0xff;
            }
            break;
            case E_MHAL_DIVP_ATTR_DI:
            iVar6 = *(int *)pAttrParam;
            *(int *)((int)pCtx + 0x38) = iVar6;
            if (iVar6 != 0)
            {
                puVar4 = "\x1b[1;31m[%s] E_MHAL_DIVP_ATTR_DI is not support .\n\x1b[0m";
                goto LAB_0005c60a;
            }
            break;
            case E_MHAL_DIVP_ATTR_ROTATE:
            bVar8 = *(int *)((int)pCtx + 0x24) == 2;
            *(u8 *)((int)pCtx + 0x30) = *(u8 *)((int)pCtx + 0x30) ^ bVar8;
            *(u8 *)((int)pCtx + 0x31) = bVar8 ^ *(u8 *)((int)pCtx + 0x31);
            uVar3 = gDipDbgLvl;
            *(u32 *)((int)pCtx + 0x24) = *(u32 *)pAttrParam;
            if (uVar3 & 0x4)
            {
                CamOsPrintf("\0017ROTATE=%d\n", *(u32 *)pAttrParam);
            }
            uVar7 = *(u32 *)((int)pCtx + 0x24);
            *(u8 *)((int)pCtx + 0x30) = *(u8 *)((int)pCtx + 0x30) ^ uVar7 == 2;
            *(u8 *)((int)pCtx + 0x31) = uVar7 == 2 ^ *(u8 *)((int)pCtx + 0x31);
            *(bool *)((int)pCtx + 0xa5) = (uVar7 & 0xfffffffd) == 1;
            break;
            case E_MHAL_DIVP_ATTR_CROP:
            *(u16 *)((int)pCtx + 0x28) = *(u16 *)pAttrParam;
            *(u16 *)((int)pCtx + 0x2a) = *(u16 *)((int)pAttrParam + 2);
            *(u16 *)((int)pCtx + 0x2c) = *(u16 *)((int)pAttrParam + 4);
            *(u16 *)((int)pCtx + 0x2e) = *(u16 *)((int)pAttrParam + 6);
            break;
            case E_MHAL_DIVP_ATTR_MIRROR:
            bVar1 = *(u8 *)pAttrParam;
            *(u8 *)((int)pCtx + 0x30) = bVar1;
            bVar2 = *(u8 *)((int)pAttrParam + 1);
            bVar8 = *(int *)((int)pCtx + 0x24) == 2;
            *(u8 *)((int)pCtx + 0x30) = bVar1 ^ bVar8;
            *(u8 *)((int)pCtx + 0x31) = bVar8 ^ bVar2;
            break;
            case E_MHAL_DIVP_ATTR_INPUTSRC:
            *(u32 *)((int)pCtx + 0x3c) = *(u32 *)pAttrParam;
            break;
            case E_MHAL_DIVP_ATTR_RECOVERY:
            MDrv_XC_DIVP_Recovery(pCtx,*(SCALER_DIP_WIN *)((int)pCtx + 4));
            break;
            default:
            puVar4 = "\x1b[1;31mUnkonwn parameter type !!!!\n\x1b[0m";
            goto LAB_0005c5e4;
        }
        MVar5 = 0;
    }
    return MVar5;
}

MS_S32 MHAL_DIVP_EnableFrameDoneIsr(MS_BOOL bEnable)
{
    HAL_XC_DIP_EnableIntr(NULL,1,bEnable,DIP_WINDOW);
    return 0;
}

MS_S32 MHAL_DIVP_CleanFrameDoneIsr(void)
{
    MDrv_XC_DIVP_ClearIntr(NULL, 1, DIP_WINDOW);
    MDrv_XC_DIVP_RecodeFrameDoneInfo();
    return 0;
}

MS_S32 MHAL_DIVP_WaitCmdQFrameDone(MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo, MHAL_CMDQ_EventId_e eEventId)
{
    if (pstCmdQInfo != NULL && eEventId == E_MHAL_CMDQEVE_DIP_TRIG)
        pstCmdQInfo->MHAL_CMDQ_CmdqAddWaitEventCmd(pstCmdQInfo, eEventId);
    else
        CamOsPrintf("\x1b[1;31mUnkonwn CmdQ event ID!!!!\n\x1b[0m");
    HAL_CMDQ_MultiWrite_Init();
    HAL_XC_DIP_CMDQ_ClearIntr(pstCmdQInfo, 1, DIP_WINDOW);
    HAL_CMDQ_MultiWrite_End(pstCmdQInfo);
    return pstCmdQInfo ? 0 : -1;
}

MS_S32 MHAL_DIVP_GetIrqNum(MS_U32 *pu32IrqNum)
{
    DrvDIPGetIrqNum(pu32IrqNum);
    return 0;
}

