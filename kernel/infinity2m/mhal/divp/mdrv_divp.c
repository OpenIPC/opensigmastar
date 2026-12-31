#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mhal_divp_datatype.h"
#include "cam_os_wrapper.h"
#include "dip_dbg.h"
#include "mhal_dip.h"
#include "mhal_dip_common.h"
#include "mdrv_divp.h"
#include "drv_dip_os.h"

extern unsigned long gDipbRecovery;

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
void MDrv_XC_DIVP_SetUVSwap(void *pstCmdQInfo, MS_BOOL bUVSwap, SCALER_DIP_WIN eWindow);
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

#define DIVP_MAX_WIDTH   1920
#define DIVP_MAX_HEIGHT  1920
#define DIVP_MAX_CHANNEL 34

char g_CtxName[32] = "DIVP_Ctx";

DivpPrivateDevData g_stDipRes[1];

static MS_BOOL g_bIsInit[1];

static MS_U32 time_start;

u32 gDipDbgLvl;

int debug_level = 1;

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
    HAL_XC_DIP_Init(pstCmdQInfo, eWindow);
    HAL_XC_DIP_InitReportSetting(pstCmdQInfo, g_stDipRes[eWindow].devinfo, &g_stDipRes[eWindow].eReport);
}

MS_BOOL DipInit(MHAL_DIVP_DeviceId_e eDevId)
{
    SCALER_DIP_WIN enDipWin;

    if (eDevId != E_MHAL_DIVP_Device0)
        return 0;

    enDipWin = (SCALER_DIP_WIN)eDevId;
    if (gDipDbgLvl & 4)
        CamOsPrintf("\0017enDipWin = %d\n", enDipWin);
    if (g_bIsInit[enDipWin])
    {
        CamOsPrintf("\x1b[1;31mDIP Device ID [%d] has already init.\n\x1b[0m", enDipWin);
        return 0;
    }
    g_bIsInit[enDipWin] = 1;
    DrvDipOsMemset(g_stDipRes, 0, sizeof(g_stDipRes));
    g_stDipRes[enDipWin].bIsInit = 1;
    DrvDipOsinit();
    DrvDIPOsClkOn(NULL, enDipWin);
    MDrv_XC_DIVP_Reset(NULL, enDipWin);
    MDrv_XC_DIVP_Init(NULL, enDipWin);
    return 1;
}

MS_BOOL DipDeInit(MHAL_DIVP_DeviceId_e eDevId)
{
    SCALER_DIP_WIN enDipWin = (SCALER_DIP_WIN)eDevId;

    if (gDipDbgLvl & 4)
        CamOsPrintf("\0017enDipWin = %d\n", enDipWin);
    if (eDevId != E_MHAL_DIVP_Device0)
        return 0;
    if (!g_bIsInit[enDipWin])
    {
        CamOsPrintf("\x1b[1;31mDIP Device ID [%d] has already deInit.\n\x1b[0m", enDipWin);
        return 0;
    }
    HAL_XC_DIP_SetInputSrc(NULL, 1, enDipWin);
    DrvDIPOsClkOff(NULL, enDipWin);
    DrvDipOsDeinit();
    g_bIsInit[enDipWin] = 0;
    DrvDipOsMemset(g_stDipRes, 0, sizeof(g_stDipRes));
    return 1;
}

EN_DRV_XC_DWIN_DATA_FMT MDrv_XC_DIVP_TransPixelFormat(MHalPixelFormat_e InFmt)
{
    switch (InFmt)
    {
        case E_MHAL_PIXEL_FRAME_YUV422_YUYV:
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
        CamOsPrintf("\0017[%s]SetCrop...\n",__FUNCTION__);
    }
    pstCropCfg->bEnableCrop = 0;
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
    ST_XC_DIP_HVSP stHvspCfg;
    ST_XC_DIP_CROP stCropCfg;
    EN_DRV_XC_DWIN_DATA_FMT InputFmt;
    EN_DRV_XC_DWIN_DATA_FMT OutputFmt;

    InputFmt = MDrv_XC_DIVP_TransPixelFormat(pstDivpInputInfo->ePxlFmt);
    OutputFmt = MDrv_XC_DIVP_TransPixelFormat(pstDivpOutputInfo->ePxlFmt);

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
    if (HAL_XC_DIP_CheckDmaBaseAddressSupport(pstDivpInputInfo->u64BufAddr, InputFmt) || HAL_XC_DIP_CheckDmaBaseAddressSupport(pstDivpOutputInfo->u64BufAddr, OutputFmt))
    {
        CamOsPrintf("\x1b[1;31m[%s] Input/Output buffer address need %d alignment!!!!\n\x1b[0m", __FUNCTION__, 16);
        return -1;
    }
    if (pstDivpInputInfo->stCropWin.u16Width > DIVP_MAX_WIDTH || pstDivpInputInfo->stCropWin.u16Height > DIVP_MAX_HEIGHT || pstDivpInputInfo->u16InputWidth > DIVP_MAX_WIDTH || pstDivpInputInfo->u16InputHeight > DIVP_MAX_HEIGHT || pstDivpOutputInfo->u16OutputWidth > DIVP_MAX_WIDTH || pstDivpOutputInfo->u16OutputHeight > DIVP_MAX_HEIGHT)
    {
        CamOsPrintf("\x1b[1;31m[%s] Input/Output width/height is too large!!!!\n\x1b[0m", __FUNCTION__);
        return -1;
    }
    if (pstDivpOutputInfo->u16OutputWidth < 64 || pstDivpOutputInfo->u16OutputHeight < 4)
    {
        CamOsPrintf("\x1b[1;31m[%s] Output width/height is too small!!!!\n\x1b[0m", __FUNCTION__);
        return -1;
    }
    if (pstDivpInputInfo->u16InputWidth < 64 || pstDivpInputInfo->u16InputHeight < 4)
    {
        CamOsPrintf("\x1b[1;31m[%s] Input width/height is too small!!!!\n\x1b[0m", __FUNCTION__);
        return -1;
    }
    if (pstDivpInputInfo->u16InputWidth & 1)
    {
        CamOsPrintf("\x1b[1;31m[%s] Input width need %d alignment!!!!\n\x1b[0m", __FUNCTION__, 2);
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
    if (HAL_XC_DIP_CheckDmaFormatSupport(InputFmt))
    {
        CamOsPrintf("\x1b[1;31m[%s] Input format don't support!!!!\n\x1b[0m", __FUNCTION__);
        return -1;
    }
    if (HAL_XC_DIP_CheckDmaFormatSupport(OutputFmt))
    {
        CamOsPrintf("\x1b[1;31m[%s] Output format don't support!!!!\n\x1b[0m", __FUNCTION__);
        return -1;
    }
    if (HAL_XC_DIP_CheckDmaWidthAlignSupport(pstDivpInputInfo->u16InputWidth, InputFmt))
    {
        CamOsPrintf("\x1b[1;31mInput size need %d alignment!!!!\n\x1b[0m", 2);
        return -1;
    }
    if (HAL_XC_DIP_CheckDmaWidthAlignSupport(pstDivpOutputInfo->u16OutputWidth, OutputFmt))
    {
        CamOsPrintf("\x1b[1;31mOutput size need %d alignment!!!!\n\x1b[0m", 2);
        return -1;
    }
    if (HAL_XC_DIP_CheckDmaStrideAlignSupport(pstDivpInputInfo->u16Stride[0], InputFmt))
    {
        CamOsPrintf("\x1b[1;31mInput stride need %d alignment!!!!\n\x1b[0m", 2);
        return -1;
    }
    if (HAL_XC_DIP_CheckDmaStrideAlignSupport(pstDivpOutputInfo->u16Stride[0], OutputFmt))
    {
        CamOsPrintf("\x1b[1;31mOutput stride need %d alignment!!!!\n\x1b[0m", 2);
        return -1;
    }
    if (pDivpInst->stAttr.eRotateType == E_MHAL_DIVP_ROTATE_90 || pDivpInst->stAttr.eRotateType == E_MHAL_DIVP_ROTATE_270)
    {
        CamOsPrintf("\x1b[1;31mRotation Not Support!!!!\n\x1b[0m");
        return -1;
    }
    if (stHvspCfg.bEnableHsp || stHvspCfg.bEnableVsp)
    {
        if ((MS_U16)(pstDivpInputInfo->stCropWin.u16Width / pstDivpOutputInfo->u16OutputWidth) > 6)
        {
            CamOsPrintf("\x1b[1;31mHScaling ratio (in/out) can't larger than %d !!!!\n\x1b[0m", 6);
            return -1;
        }
        if ((MS_U16)(pstDivpInputInfo->stCropWin.u16Height / pstDivpOutputInfo->u16OutputHeight) > 4)
        {
            CamOsPrintf("\x1b[1;31mVScaling ratio (in/out) can't larger than %d !!!!\n\x1b[0m", 4);
            return -1;
        }
    }
    return 0;
}

void MDrv_XC_DIVP_SetInputSrc(void *pstCmdQInfo, MHAL_DIVP_InstPrivate_t *pDivpInst, SCALER_DIP_WIN eWindow)
{
    if (gDipDbgLvl & 4)
        CamOsPrintf("\0017[%s]SetInputSrc...\n", __FUNCTION__);
    if (gDipDbgLvl & 4)
        CamOsPrintf("\0017[%s]InputSrc : %d\n", __FUNCTION__, pDivpInst->stAttr.eInputSrc);
    HAL_XC_DIP_SetInputSrc(pstCmdQInfo, pDivpInst->stAttr.eInputSrc, eWindow);
}

void MDrv_XC_DIVP_SetMirror(void *pstCmdQInfo, MHAL_DIVP_InstPrivate_t *pDivpInst, SCALER_DIP_WIN eWindow)
{
    if (gDipDbgLvl & 4)
        CamOsPrintf("\0017[%s]SetMirror...\n", __FUNCTION__);
    if (gDipDbgLvl & 4)
        CamOsPrintf("\0017[%s]HMirror : %s\n", __FUNCTION__, pDivpInst->stAttr.stMirror.bHMirror ? "Enable" : "Disable");
    if (gDipDbgLvl & 4)
        CamOsPrintf("\0017[%s]VMirror : %s\n", __FUNCTION__, pDivpInst->stAttr.stMirror.bVMirror ? "Enable" : "Disable");
    if (HAL_XC_DIP_CheckMirrorNeedUVSwap(&pDivpInst->stDipwInfo, pDivpInst->stAttr.stMirror.bHMirror, pDivpInst->stAttr.stMirror.bVMirror))
        MDrv_XC_DIVP_SetUVSwap(pstCmdQInfo, 1, eWindow);
    else
        MDrv_XC_DIVP_SetUVSwap(pstCmdQInfo, 0, eWindow);
    HAL_XC_DIP_SetMirror(pstCmdQInfo, pDivpInst->stAttr.stMirror.bHMirror, pDivpInst->stAttr.stMirror.bVMirror, eWindow);
}

void MDrv_XC_DIVP_GetRotationInfo(ST_XC_DIP_Rotation *pCfg, MHAL_DIVP_InstPrivate_t *pDivpInst)
{
    if (gDipDbgLvl & 4)
        CamOsPrintf("\0017[%s]SetRotation...\n", __FUNCTION__);
    if (gDipDbgLvl & 4)
        CamOsPrintf("\0017[%s]Rotate : %s\n", __FUNCTION__, pDivpInst->stAttr.eRotateType == E_MHAL_DIVP_ROTATE_90 ? "90" : "270");
    pCfg->bRot = pDivpInst->bRot;
    pCfg->eRotationType = pDivpInst->stAttr.eRotateType == E_MHAL_DIVP_ROTATE_90 ? E_XC_DIP_ROTATION_90 : E_XC_DIP_ROTATION_270;
    pCfg->enDataFmt = pDivpInst->stDiprInfo.enDataFmt;
    pCfg->u16SrcWidth = pDivpInst->stDiprInfo.u16Width;
    pCfg->u16SrcHeight = pDivpInst->stDiprInfo.u16Height;
    pCfg->u16DspWidth = pDivpInst->stDipwInfo.u16Width;
    pCfg->u16DspHeight = pDivpInst->stDipwInfo.u16Height;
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
    if (gDipDbgLvl & 4)
        CamOsPrintf("\0017[%s]SetScaling...\n", __FUNCTION__);
    pstHvspCfg->enDipWin = DIP_WINDOW;
    pstHvspCfg->u16DspHeight = pstDIPWProperty->u16Height;
    pstHvspCfg->u16DspWidth = pstDIPWProperty->u16Width;
    pstHvspCfg->u16SrcWidth = pstCropCfg->bEnableCrop ? pstCropCfg->u16CropWidth : pstCropCfg->u16SrcWidth;
    pstHvspCfg->u16SrcHeight = pstCropCfg->bEnableCrop ? pstCropCfg->u16CropHeight : pstCropCfg->u16SrcHeight;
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
    switch (fmt)
    {
        case E_MHAL_PIXEL_FRAME_YUV422_YUYV:
        case E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            return 0;
        default:
            return 1;
    }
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

void MDrv_XC_DIVP_SetUVSwap(void *pstCmdQInfo, MS_BOOL bUVSwap, SCALER_DIP_WIN eWindow)
{
    HAL_XC_DIP_SetUVSwap(pstCmdQInfo, bUVSwap, eWindow);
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
    HAL_XC_DIP_ClearIntr(pstCmdQInfo, u16mask, eWindow);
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
    MS_U32 cur_time;
    MS_U32 dt;

    cur_time = DrvDIPGetCurTimeUs() / 1000;
    pDivpInst->u32CurFrameCnt++;
    if (pDivpInst->u64PreTime == 0)
    {
        pDivpInst->u64PreTime = cur_time;
        pDivpInst->u32PreFrameCnt = 0;
        pDivpInst->u32CurFrameCnt = 0;
    }
    else if (pDivpInst->u64PreTime > cur_time || pDivpInst->u32CurFrameCnt < pDivpInst->u32PreFrameCnt)
    {
        pDivpInst->u64PreTime = cur_time;
        pDivpInst->u32PreFrameCnt = pDivpInst->u32CurFrameCnt;
    }
    else if (cur_time >= pDivpInst->u64PreTime + 1000)
    {
        dt = cur_time - pDivpInst->u64PreTime;
        pDivpInst->fps = (pDivpInst->u32CurFrameCnt - pDivpInst->u32PreFrameCnt) * 1000 / dt;
        pDivpInst->u64PreTime = cur_time;
        pDivpInst->u32PreFrameCnt = pDivpInst->u32CurFrameCnt;
    }
}

MS_S32 MHAL_DIVP_Init(MHAL_DIVP_DeviceId_e eDevId)
{
    if (eDevId != E_MHAL_DIVP_Device0)
    {
        CamOsPrintf("\x1b[1;31m[%s] Device ID is not support : eDevId = %u .\n\x1b[0m", __FUNCTION__, eDevId);
        return -1;
    }
    if (!DipInit(eDevId))
    {
        CamOsPrintf("\x1b[1;31mDipInit fail .\n\x1b[0m");
        return -1;
    }
    return 0;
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

    if (!pu32Caps)
    {
        CamOsPrintf("\x1b[1;31mNull pointer : pu32Caps = %p .\n\x1b[0m", pu32Caps);
        return -1;
    }
    stCfg.enDipWin = (SCALER_DIP_WIN)eDevId;
    return HAL_XC_DIP_GetChipCapbility(&stCfg, pu32Caps);
}

MS_S32 MHAL_DIVP_CreateInstance(MHAL_DIVP_DeviceId_e eDevId, MS_U16 u16MaxWidth, MS_U16 u16MaxHeight, PfnAlloc pfAlloc, PfnFree pfFree, MS_U8 u8ChannelId, void **ppCtx)
{
    MHAL_DIVP_InstPrivate_t *pDivpInst = NULL;
    SCALER_DIP_WIN enDipWin;
    DivpPrivateDevData *dev;

    if (eDevId != E_MHAL_DIVP_Device0)
    {
        CamOsPrintf("\x1b[1;31m[%s] Device ID is not support : eDevId = %u .\n\x1b[0m", __FUNCTION__, eDevId);
        return -1;
    }
    enDipWin = (SCALER_DIP_WIN)eDevId;
    dev = &g_stDipRes[enDipWin];
    if (gDipDbgLvl & 4)
        CamOsPrintf("\0017id = %d, MaxW = %d, MaxH = %d\n", eDevId, u16MaxWidth, u16MaxHeight);
    if (u16MaxWidth > DIVP_MAX_WIDTH || u16MaxHeight > DIVP_MAX_HEIGHT)
    {
        CamOsPrintf("\x1b[1;31m[%s] Input parameter error : u16MaxWidth = %d(limit=%d), u16MaxHeight = %d(limit=%d)\n\x1b[0m", __FUNCTION__, u16MaxWidth, DIVP_MAX_WIDTH, u16MaxHeight, DIVP_MAX_HEIGHT);
        return -1;
    }
    pDivpInst = CamOsMemAlloc(sizeof(MHAL_DIVP_InstPrivate_t));
    if (pDivpInst)
    {
        DrvDipOsMemset(pDivpInst, 0, sizeof(MHAL_DIVP_InstPrivate_t));
        pDivpInst->bRot = 0;
        pDivpInst->bInit = 1;
        pDivpInst->eId = eDevId;
        pDivpInst->nMaxWidth = u16MaxWidth;
        pDivpInst->nMaxHeight = u16MaxHeight;
        pDivpInst->u64AllocAddr = 0;
        pDivpInst->u32AllocSize = 0;
        if (pfAlloc)
        {
            pDivpInst->pfAlloc = pfAlloc;
            dev->pfAlloc = pfAlloc;
        }
        if (pfFree)
        {
            pDivpInst->pfFree = pfFree;
            dev->pfFree = pfFree;
        }
        dev->u8NumOpening++;
        CamOsSnprintf(pDivpInst->pCtxString, sizeof(pDivpInst->pCtxString), "%s%d", g_CtxName, dev->u8NumOpening);
        pDivpInst->u8ChannelId = 0;
        do
        {
            if (!dev->ctx[pDivpInst->u8ChannelId])
            {
                dev->ctx[pDivpInst->u8ChannelId] = pDivpInst;
                *ppCtx = pDivpInst;
                if (gDipDbgLvl & 4)
                    CamOsPrintf("\0017[%s] NumOpen=%d, ChanId=%d Ctx=0x%x\n", pDivpInst->pCtxString, dev->u8NumOpening, pDivpInst->u8ChannelId, pDivpInst);
                return 0;
            }
            pDivpInst->u8ChannelId++;
        } while (pDivpInst->u8ChannelId < DIVP_MAX_CHANNEL);
        CamOsPrintf("\x1b[1;31m[%s] Open too many channels!!!!\n\x1b[0m", __FUNCTION__);
        dev->u8NumOpening--;
        CamOsMemRelease(pDivpInst);
        return -1;
    }

    CamOsPrintf("\x1b[1;31m[%s] DIP malloc error, pDivpInst == NULL\n\x1b[0m", __FUNCTION__);
    return -1;
}

MS_S32 MHAL_DIVP_DestroyInstance(void *pCtx)
{
    MHAL_DIVP_InstPrivate_t *pDivpInst = pCtx;

    if (pDivpInst)
    {
        SCALER_DIP_WIN enDipWin = (SCALER_DIP_WIN)pDivpInst->eId;
        DivpPrivateDevData *dev = &g_stDipRes[enDipWin];

        if (gDipDbgLvl & 4)
            CamOsPrintf("\0017pDivpInst = 0x%x, enDipWin = %d\n", pDivpInst, enDipWin);
        dev->ctx[pDivpInst->u8ChannelId] = NULL;
        if (dev->u8NumOpening)
            dev->u8NumOpening--;
        if (pDivpInst->u64AllocAddr)
        {
            SCALER_DIP_WIN enDipWin = (SCALER_DIP_WIN)pDivpInst->eId;
            PfnFree pfMemFree = g_stDipRes[enDipWin].pfFree;

            if (!pfMemFree)
            {
                CamOsPrintf("\x1b[1;31m[%s] pfMemFree is null(%p).\n\x1b[0m", __FUNCTION__, pfMemFree);
                return -1;
            }
            pfMemFree(pDivpInst->u64AllocAddr);
        }
        if (pDivpInst->pfAlloc)
            pDivpInst->pfAlloc = NULL;
        if (pDivpInst->pfFree)
            pDivpInst->pfFree = NULL;
        CamOsMemRelease(pDivpInst);
        return 0;
    }

    CamOsPrintf("\x1b[1;31m[%s] Free memory error, pDivpInst == NULL\n\x1b[0m", __FUNCTION__);
    return -1;
}

MS_S32 MHAL_DIVP_CaptureTiming(void *pCtx, MHAL_DIVP_CaptureInfo_t *pstCaptureInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo)
{
    CamOsPrintf("\x1b[1;31m[%s] is not support .\n\x1b[0m", __FUNCTION__);
    return -1;
}

MS_S32 MHAL_DIVP_ProcessDramData(void *pCtx, MHAL_DIVP_InputInfo_t *pstDivpInputInfo, MHAL_DIVP_OutPutInfo_t *pstDivpOutputInfo, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo)
{
    MHAL_DIVP_InstPrivate_t *pDivpInst = pCtx;
    MS_S32 ret;
    ST_XC_DIP_PROPERTY *pstDipwInfo = &pDivpInst->stDipwInfo;
    ST_XC_DIP_PROPERTY *pstDiprInfo = &pDivpInst->stDiprInfo;
    ST_XC_DIP_HVSP stHvspCfg;
    ST_XC_DIP_CROP stCropCfg;
    ST_XC_DIP_RYTrans stRYTran;
    ST_XC_DIP_Rotation stRot;
    MS_U16 u16Count = 101;

    while (g_stDipRes[DIP_WINDOW].bUpdateHvsp)
    {
        u16Count--;
        CamOsMsSleep(10);
        if (u16Count == 0)
        {
            CamOsPrintf("\x1b[1;31m[%s]HVSP update Maybe Fail\n\x1b[0m", __FUNCTION__);
            g_stDipRes[DIP_WINDOW].bUpdateHvsp = 0;
            break;
        }
    }
    MDrv_XC_DIVP_EnsureIdle(pstCmdQInfo, DIP_WINDOW);
    ret = mDrv_XC_DIVP_LimitationCheck(pDivpInst, pstDivpInputInfo, pstDivpOutputInfo);
    if (ret)
        return ret;

    g_stDipRes[DIP_WINDOW].u8FinalChannelId = pDivpInst->u8ChannelId;
    g_stDipRes[DIP_WINDOW].pstCmdQInfo = pstCmdQInfo;
    time_start = DrvDIPGetCurTimeUs();
    HAL_CMDQ_MultiWrite_Init();
    MDrv_XC_DIVP_SetInputSrc(pstCmdQInfo, pDivpInst, DIP_WINDOW);
    MDrv_XC_DIVP_GetDiprInfo(pstDivpInputInfo, pDivpInst);
    MDrv_XC_DIVP_SetDIPRProperty(pstCmdQInfo, pstDiprInfo, DIP_WINDOW);
    MDrv_XC_DIVP_GetDipwInfo(pstDivpOutputInfo, pDivpInst);
    MDrv_XC_DIVP_SetDIPWProperty(pstCmdQInfo, pstDipwInfo, DIP_WINDOW);
    MDrv_XC_DIVP_SetMirror(pstCmdQInfo, pDivpInst, DIP_WINDOW);
    MDrv_XC_DIVP_GetRotationInfo(&stRot, pDivpInst);
    MDrv_XC_DIVP_SetRotation(pstCmdQInfo, &stRot);
    MDrv_XC_DIVP_GetCropInfo(pstDivpInputInfo, &stCropCfg);
    MDrv_XC_DIVP_SetCrop(pstCmdQInfo, &stCropCfg);
    MDrv_XC_DIVP_GetScalingInfo(&stCropCfg, pstDipwInfo, &stHvspCfg);
    MDrv_XC_DIVP_SetScaling(pstCmdQInfo, &stHvspCfg);
    MDrv_XC_DIVP_GetYRInfo(pstDivpInputInfo, pstDivpOutputInfo, &stRYTran);
    MDrv_XC_DIVP_SetY2R(pstCmdQInfo, &stRYTran);
    MDrv_XC_DIVP_SetR2Y(pstCmdQInfo, &stRYTran);
    if (gDipDbgLvl & 4)
        CamOsPrintf("\0017[%s]Trigger...\n", __FUNCTION__);
    MDrv_XC_DIVP_Trigger(pstCmdQInfo, DIP_WINDOW);
    if (gDipDbgLvl & 4)
        CamOsPrintf("\0017[%s]Trigger done!\n", __FUNCTION__);
    mDrv_XC_DIVP_UpdateFPS(pDivpInst);
    HAL_XC_DIP_SetHWCh(pstCmdQInfo, pDivpInst->u8ChannelId);
    HAL_XC_DIP_SetHWFrameCnt(pstCmdQInfo, pDivpInst->u32CurFrameCnt);
    HAL_CMDQ_MultiWrite_End(pstCmdQInfo);
    pDivpInst->time_elapsed = DrvDIPGetCurTimeUs() - time_start;
    return ret;
}

MS_S32 MHAL_DIVP_SetAttr(void *pCtx, MHAL_DIVP_AttrType_e eAttrType, const void *pAttrParam, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo)
{
    MHAL_DIVP_InstPrivate_t *pDivpInst = pCtx;
    MS_BOOL bRet = 0;

    if (!pDivpInst)
    {
        CamOsPrintf("\x1b[1;31mNo instance existed, please get an instance by calling MHAL_DIVP_CreateInstance() first\n\x1b[0m");
        return -1;
    }

    switch (eAttrType)
    {
        case E_MHAL_DIVP_ATTR_TNR:
            pDivpInst->stAttr.eTnrLevel = *(MHAL_DIVP_TnrLevel_e *)pAttrParam;
            if (pDivpInst->stAttr.eTnrLevel != E_MHAL_DIVP_TNR_LEVEL_OFF)
            {
                CamOsPrintf("\x1b[1;31m[%s] E_MHAL_DIVP_ATTR_TNR is not support .\n\x1b[0m", __FUNCTION__);
                bRet = -1;
            }
            break;
        case E_MHAL_DIVP_ATTR_DI:
            pDivpInst->stAttr.eDiType = *(MHAL_DIVP_DiType_e *)pAttrParam;
            if (pDivpInst->stAttr.eDiType != E_MHAL_DIVP_DI_TYPE_OFF)
            {
                CamOsPrintf("\x1b[1;31m[%s] E_MHAL_DIVP_ATTR_DI is not support .\n\x1b[0m", __FUNCTION__);
                bRet = -1;
            }
            break;
        case E_MHAL_DIVP_ATTR_ROTATE:
            CamOsPrintf("\x1b[1;31m[%s] E_MHAL_DIVP_ATTR_ROTATE is not support .\n\x1b[0m", __FUNCTION__);
            pDivpInst->bRot = 0;
            bRet = -1;
            break;
        case E_MHAL_DIVP_ATTR_CROP:
            pDivpInst->stAttr.stCropWin.u16X = ((MHAL_DIVP_Window_t *)pAttrParam)->u16X;
            pDivpInst->stAttr.stCropWin.u16Y = ((MHAL_DIVP_Window_t *)pAttrParam)->u16Y;
            pDivpInst->stAttr.stCropWin.u16Width = ((MHAL_DIVP_Window_t *)pAttrParam)->u16Width;
            pDivpInst->stAttr.stCropWin.u16Height = ((MHAL_DIVP_Window_t *)pAttrParam)->u16Height;
            break;
        case E_MHAL_DIVP_ATTR_MIRROR:
            pDivpInst->stAttr.stMirror.bHMirror = ((MHAL_DIVP_Mirror_t *)pAttrParam)->bHMirror;
            pDivpInst->stAttr.stMirror.bVMirror = ((MHAL_DIVP_Mirror_t *)pAttrParam)->bVMirror;
            pDivpInst->stAttr.stMirror.bHMirror ^= pDivpInst->stAttr.eRotateType == E_MHAL_DIVP_ROTATE_180;
            pDivpInst->stAttr.stMirror.bVMirror ^= pDivpInst->stAttr.eRotateType == E_MHAL_DIVP_ROTATE_180;
            break;
        case E_MHAL_DIVP_ATTR_INPUTSRC:
            pDivpInst->stAttr.eInputSrc = *(MHAL_DIVP_InputSrc_e *)pAttrParam;
            break;
        default:
            CamOsPrintf("\x1b[1;31mUnkonwn parameter type !!!!\n\x1b[0m");
            return -1;
    }
    return bRet;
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
    if (!pstCmdQInfo)
    {
        CamOsPrintf("\x1b[1;31m[%s] no CmdQ\n\x1b[0m", __FUNCTION__);
        return -1;
    }
    if (eEventId == E_MHAL_CMDQEVE_DIP_TRIG)
    {
        pstCmdQInfo->MHAL_CMDQ_CmdqAddWaitEventCmd(pstCmdQInfo, eEventId);
    }
    else
    {
        CamOsPrintf("\x1b[1;31mUnkonwn CmdQ event ID!!!!\n\x1b[0m");
        return -1;
    }
    HAL_CMDQ_MultiWrite_Init();
    MDrv_XC_DIVP_CMDQ_ClearIntr(pstCmdQInfo, 1, DIP_WINDOW);
    HAL_CMDQ_MultiWrite_End(pstCmdQInfo);
    return 0;
}

MS_S32 MHAL_DIVP_GetIrqNum(MS_U32 *pu32IrqNum)
{
    DrvDIPGetIrqNum(pu32IrqNum);
    return 0;
}

