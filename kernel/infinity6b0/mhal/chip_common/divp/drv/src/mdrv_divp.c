#include "../../../../include/common/mhal_common.h"
#include "../../../../include/common/mhal_cmdq.h"
#include "../pub/mhal_divp_datatype.h"
#include "cam_os_wrapper.h"
#include "../inc/linux/dip_dbg.h"
#include "../../hal/infinity6b0/pub/mhal_dip.h"
#include "../../hal/common/mhal_dip_common.h"
#include "../inc/mdrv_divp.h"
#include "../inc/drv_dip_os.h"

extern unsigned long gDipbRecovery;

unsigned char MDrv_XC_DIVP_ClkDisable(void);
unsigned char MDrv_XC_DIVP_ClkEnable(void);
inline unsigned char MDrv_XC_DIVP_ClkRegister(void);
inline unsigned char MDrv_XC_DIVP_ClkUnregister(void);
inline void MDrv_XC_DIVP_Trigger(void *pstCmdQInfo, SCALER_DIP_WIN eWindow);
inline void MDrv_XC_DIVP_Reset(void *pstCmdQInfo, SCALER_DIP_WIN eWindow);
inline void MDrv_XC_DIVP_EnsureIdle(void *pstCmdQInfo, SCALER_DIP_WIN eWindow);
void MDrv_XC_DIVP_Init(void *pstCmdQInfo, SCALER_DIP_WIN eWindow);
MS_BOOL DipInit(MHAL_DIVP_DeviceId_e eDevId);
MS_BOOL DipDeInit(MHAL_DIVP_DeviceId_e eDevId);
inline EN_DRV_XC_DWIN_DATA_FMT MDrv_XC_DIVP_TransPixelFormat(MHalPixelFormat_e InFmt);
void MDrv_XC_DIVP_GetCropInfo(MHAL_DIVP_InputInfo_t *pstDivpInputInfo, ST_XC_DIP_CROP *pstCropCfg);
MS_S32 mDrv_XC_DIVP_LimitationCheck(MHAL_DIVP_InstPrivate_t *pDivpInst, MHAL_DIVP_InputInfo_t *pstDivpInputInfo, MHAL_DIVP_OutPutInfo_t *pstDivpOutputInfo);
void MDrv_XC_DIVP_SetInputSrc(void *pstCmdQInfo, MHAL_DIVP_InstPrivate_t *pDivpInst, SCALER_DIP_WIN eWindow);
void MDrv_XC_DIVP_SetMirror(void *pstCmdQInfo, MHAL_DIVP_InstPrivate_t *pDivpInst, SCALER_DIP_WIN eWindow);
void MDrv_XC_DIVP_GetRotationInfo(ST_XC_DIP_Rotation *pCfg, MHAL_DIVP_InstPrivate_t *pDivpInst);
inline void MDrv_XC_DIVP_SetRotation(void *pstCmdQInfo, ST_XC_DIP_Rotation *pCfg);
void MDrv_XC_DIVP_SetWriteFmt(void *pstCmdQInfo, EN_DRV_XC_DWIN_DATA_FMT fmt, SCALER_DIP_WIN eWindow);
void MDrv_XC_DIVP_SetRGBSwap(void *pstCmdQInfo, MS_BOOL bRGBSwap, SCALER_DIP_WIN eWindow, MS_BOOL mode);
inline void MDrv_XC_DIVP_SetCrop(void *pstCmdQInfo, ST_XC_DIP_CROP *pstCropCfg);
void MDrv_XC_DIVP_GetScalingInfo(ST_XC_DIP_CROP *pstCropCfg, ST_XC_DIP_PROPERTY *pstDIPWProperty, ST_XC_DIP_HVSP *pstHvspCfg);
inline void MDrv_XC_DIVP_SetScaling(void *pstCmdQInfo, ST_XC_DIP_HVSP *pstHvspCfg);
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
inline void MDrv_XC_DIVP_SetYCSwap(void *pstCmdQInfo, ST_XC_DIP_YCSwap *pCfg);
void MDrv_XC_DIVP_GetUVSwapInfo(MHAL_DIVP_InputInfo_t *pstDivpInputInfo, MHAL_DIVP_OutPutInfo_t *pstDivpOutputInfo, MHAL_DIVP_InstPrivate_t *pDivpInst, ST_XC_DIP_UVSwap *pCfg);
inline void MDrv_XC_DIVP_SetUVSwap(void *pstCmdQInfo, ST_XC_DIP_UVSwap *pCfg);
void MDrv_XC_DIVP_Set4k_422To444_md(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow);
void MDrv_XC_DIVP_Setf422en(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow);
void MDrv_XC_DIVP_Set422To444_md(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow);
void MDrv_XC_DIVP_Setf422en_osd(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow);
inline void MDrv_XC_DIVP_EnableIntr(void *pstCmdQInfo, MS_U16 u8mask, MS_BOOL bEnable, SCALER_DIP_WIN eWindow);
void MDrv_XC_DIVP_ClearIntr(void *pstCmdQInfo, MS_U16 u16mask, SCALER_DIP_WIN eWindow);
void MDrv_XC_DIVP_RecodeFrameDoneInfo(void);
inline void MDrv_XC_DIVP_CMDQ_ClearIntr(void *pstCmdQInfo, MS_U16 u16mask, SCALER_DIP_WIN eWindow);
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

MS_BOOL HAL_XC_DIP_CheckRotFormatSupport(EN_DRV_XC_DWIN_DATA_FMT enDataFmt);

char g_CtxName[32] = "DIVP_Ctx";

DivpPrivateDevData g_stDipRes[1];

static MS_BOOL g_bIsInit[1];

static MS_U32 time_start;

static MS_U32 time_end;

CamOsTsem_t gstTsem;

unsigned int gDipDbgLvl;

int debug_level = 1;

unsigned char MDrv_XC_DIVP_ClkDisable(void)
{
    return 1;
}

unsigned char MDrv_XC_DIVP_ClkEnable(void)
{
    return 1;
}

inline unsigned char MDrv_XC_DIVP_ClkRegister(void)
{
    return 1;
}

inline unsigned char MDrv_XC_DIVP_ClkUnregister(void)
{
    return 1;
}

inline void MDrv_XC_DIVP_Trigger(void *pstCmdQInfo, SCALER_DIP_WIN eWindow)
{
    HAL_XC_DIP_Trigger(pstCmdQInfo, eWindow);
}

inline void MDrv_XC_DIVP_Reset(void *pstCmdQInfo, SCALER_DIP_WIN eWindow)
{
    HAL_XC_DIP_Reset(pstCmdQInfo, eWindow);
}

inline void MDrv_XC_DIVP_EnsureIdle(void *pstCmdQInfo, SCALER_DIP_WIN eWindow)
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

    if ((gDipDbgLvl & 4) != 0)
        CamOsPrintf("\0017enDipWin = %d\n", eDevId);
    if (eDevId == E_MHAL_DIVP_Device0)
    {
        if (g_bIsInit[0] == 0)
        {
            CamOsPrintf("\x1b[1;31mDIP Device ID [%d] has already deInit.\n\x1b[0m", 0);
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
            DrvDipOsMemset(g_stDipRes,0,200);
        }
        return MVar1;
    }
    return 0;
}

inline EN_DRV_XC_DWIN_DATA_FMT MDrv_XC_DIVP_TransPixelFormat(MHalPixelFormat_e InFmt)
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
        CamOsPrintf("\0017[%s]SetCrop...\n", __FUNCTION__);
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
    static const u32 au32Tbl40[] = {0x5030200, 0x5050501, 0x4070505, 0x5000404, 0x9080605};
    u16 u16Width;
    char *pcVar2;
    char *a1;
    u32 uVar3;
    int a2;
    EN_DRV_XC_DWIN_DATA_FMT enDataFmt;
    EN_DRV_XC_DWIN_DATA_FMT enDataFmt_00;
    ST_XC_DIP_HVSP stHvspCfg;
    ST_XC_DIP_CROP stCropCfg;

    enDataFmt_00 = (pstDivpInputInfo->ePxlFmt < E_MHAL_PIXEL_FRAME_RGB_BAYER_8BPP_RG) ? (EN_DRV_XC_DWIN_DATA_FMT)(u8)(((u8 *)au32Tbl40))[pstDivpInputInfo->ePxlFmt] : XC_DWIN_DATA_FMT_MAX;
    enDataFmt = (pstDivpOutputInfo->ePxlFmt < E_MHAL_PIXEL_FRAME_RGB_BAYER_8BPP_RG) ? (EN_DRV_XC_DWIN_DATA_FMT)(u8)(((u8 *)au32Tbl40))[pstDivpOutputInfo->ePxlFmt] : XC_DWIN_DATA_FMT_MAX;
    if ((int)(gDipDbgLvl << 0x1d) < 0)
        CamOsPrintf("\0017[%s]InputConfigCheck...\n", __FUNCTION__);
    MDrv_XC_DIVP_GetCropInfo(pstDivpInputInfo,&stCropCfg);
    stHvspCfg.enDipWin = DIP_WINDOW;
    stHvspCfg.bRot = pDivpInst->bRot;
    stHvspCfg.u16DspHeight = pstDivpOutputInfo->u16OutputHeight;
    stHvspCfg.u16DspWidth = pstDivpOutputInfo->u16OutputWidth;
    if (stCropCfg.bEnableCrop != 0)
    {
        stHvspCfg.u16SrcWidth = (pstDivpInputInfo->stCropWin).u16Width;
        stHvspCfg.u16SrcHeight = (pstDivpInputInfo->stCropWin).u16Height;
    }
    else
    {
        stHvspCfg.u16SrcWidth = pstDivpInputInfo->u16InputWidth;
        stHvspCfg.u16SrcHeight = pstDivpInputInfo->u16InputHeight;
    }
    HAL_XC_DIP_CheckHvspEnable(&stHvspCfg);
    if ((int)(gDipDbgLvl << 0x1d) < 0)
        CamOsPrintf("\0017CropX=%d, CropY=%d\n", (u32)(pstDivpInputInfo->stCropWin).u16X, (u32)(pstDivpInputInfo->stCropWin).u16Y);
    if ((int)(gDipDbgLvl << 0x1d) < 0)
        CamOsPrintf("\0017CropW=%d, CropH=%d\n", (u32)(pstDivpInputInfo->stCropWin).u16Width, (u32)(pstDivpInputInfo->stCropWin).u16Height);
    if ((int)(gDipDbgLvl << 0x1d) < 0)
        CamOsPrintf("\0017pstDivpInputInfo: Addr0=0x%x, Addr1=0x%x\n", (u32)pstDivpInputInfo->u64BufAddr[0], (u32)pstDivpInputInfo->u64BufAddr[1]);
    if ((int)(gDipDbgLvl << 0x1d) < 0)
        CamOsPrintf("\0017    InW=%d,       InH=%d\n", (u32)pstDivpInputInfo->u16InputWidth, (u32)pstDivpInputInfo->u16InputHeight);
    if ((int)(gDipDbgLvl << 0x1d) < 0)
        CamOsPrintf("\0017    u16Stride=%d, ePxlFmt=%d\n", (u32)pstDivpInputInfo->u16Stride[0], pstDivpInputInfo->ePxlFmt);
    if ((int)(gDipDbgLvl << 0x1d) < 0)
        CamOsPrintf("\0017pstDivpOutputInfo: Addr=0x%x, Addr1=0x%x\n", (u32)pstDivpOutputInfo->u64BufAddr[0], (u32)pstDivpOutputInfo->u64BufAddr[1]);
    if ((int)(gDipDbgLvl << 0x1d) < 0)
        CamOsPrintf("\0017    OutW=%d,      OutH=%d\n", (u32)pstDivpOutputInfo->u16OutputWidth, (u32)pstDivpOutputInfo->u16OutputHeight);
    if ((int)(gDipDbgLvl << 0x1d) < 0)
        CamOsPrintf("\0017    u16Stride=%d, ePxlFmt=%d\n", (u32)pstDivpOutputInfo->u16Stride[0], pstDivpOutputInfo->ePxlFmt);
    HAL_XC_DIP_CheckInputSrcDataCorrect ((pDivpInst->stAttr).eInputSrc,pstDivpInputInfo->u64BufAddr,pstDivpInputInfo->u16Stride) ;
    if ((HAL_XC_DIP_CheckDmaBaseAddressSupport(pstDivpInputInfo->u64BufAddr,enDataFmt_00) != 0) || HAL_XC_DIP_CheckDmaBaseAddressSupport(pstDivpOutputInfo->u64BufAddr,enDataFmt) != 0)
    {
        pcVar2 = "\x1b[1;31m[%s] Input/Output buffer address need %d alignment!!!!\n\x1b[0m";
        a2 = 0x10;
        CamOsPrintf(pcVar2,__FUNCTION__,a2);
        return -1;
    }
    if ((pstDivpInputInfo->stCropWin).u16Width >= 0xa81 || (pstDivpInputInfo->stCropWin).u16Height >= 0xa81 || (u16Width = pstDivpInputInfo->u16InputWidth, u16Width >= 0xa81) || pstDivpInputInfo->u16InputHeight >= 0xa81 || (uVar3 = (u32)pstDivpOutputInfo->u16OutputWidth, uVar3 >= 0xa81) || pstDivpOutputInfo->u16OutputHeight >= 0xa81)
    {
        pcVar2 = "\x1b[1;31m[%s] Input/Output width/height is too large!!!!\n\x1b[0m";
    }
    else if ((uVar3 < 0x40) || (pstDivpOutputInfo->u16OutputHeight < 4))
    {
        pcVar2 = "\x1b[1;31m[%s] Output width/height is too small!!!!\n\x1b[0m";
    }
    else if (u16Width >= 0x40 && pstDivpInputInfo->u16InputHeight >= 4)
    {
        if ((u16Width & 0xf) != 0)
        {
            pcVar2 = "\x1b[1;31m[%s] Input width need %d alignment!!!!\n\x1b[0m";
            a2 = 0x10;
            CamOsPrintf(pcVar2,__FUNCTION__,a2);
            return -1;
        }
        if ((int)(uVar3 << 0x1f) < 0)
        {
            pcVar2 = "\x1b[1;31m[%s] Output width need %d alignment!!!!\n\x1b[0m";
            a2 = 2;
            CamOsPrintf(pcVar2,__FUNCTION__,a2);
            return -1;
        }
        if (HAL_XC_DIP_CheckWidthLimit(u16Width) == 0)
        {
            if (((((int)((u32)(pstDivpInputInfo->stCropWin).u16X << 0x1f) < 0) || ((int)((u32)(pstDivpInputInfo->stCropWin).u16Width << 0x1f) < 0)) || ((int)((u32)(pstDivpInputInfo->stCropWin).u16Y << 0x1f) < 0)) || ((int)((u32)(pstDivpInputInfo->stCropWin).u16Height << 0x1f) < 0))
            {
                pcVar2 = "\x1b[1;31mCrop StartX/Y/width/height need %d alignment!!!!\n\x1b[0m";
                a1 = (char *)0x2;
                CamOsPrintf(pcVar2,a1);
                return -1;
            }
            if (HAL_XC_DIP_CheckDmaFormatSupport(enDataFmt_00) == 0)
            {
                if (HAL_XC_DIP_CheckDmaFormatSupport(enDataFmt) == 0)
                {
                    if ((HAL_XC_DIP_CheckDmaWidthAlignSupport (pstDivpInputInfo->u16InputWidth,enDataFmt_00)) != 0)
                    {
                        pcVar2 = "\x1b[1;31mInput size need %d alignment!!!!\n\x1b[0m";
                    }
                    else if ((HAL_XC_DIP_CheckDmaWidthAlignSupport (pstDivpOutputInfo->u16OutputWidth,enDataFmt)) != 0)
                    {
                        pcVar2 = "\x1b[1;31mOutput size need %d alignment!!!!\n\x1b[0m";
                    }
                    else if ((HAL_XC_DIP_CheckDmaStrideAlignSupport (pstDivpInputInfo->u16Stride[0],enDataFmt_00)) == 0)
                    {
                        if ((HAL_XC_DIP_CheckDmaStrideAlignSupport (pstDivpOutputInfo->u16Stride[0],enDataFmt)) == 0)
                        {
                            if (((pDivpInst->stAttr).eRotateType & ~E_MHAL_DIVP_ROTATE_180) == E_MHAL_DIVP_ROTATE_90)
                            {
                                CamOsPrintf("\x1b[1;31mRotation Not Support!!!!\n\x1b[0m");
                                return -1;
                            }
                            if (*(u16 *)((char *)&stHvspCfg + 8) != 0)
                            {
                                uVar3 = ((u32)((u32)(pstDivpInputInfo->stCropWin).u16Width) / (u32)((u32)pstDivpOutputInfo->u16OutputWidth));
                                if ((uVar3 & 0xffff) < 7)
                                {
                                    uVar3 = ((u32)((u32)(pstDivpInputInfo->stCropWin).u16Height) / (u32)((u32)pstDivpOutputInfo->u16OutputHeight));
                                    if ((uVar3 & 0xffff) < 5)
                                        return 0;
                                    pcVar2 = "\x1b[1;31mVScaling ratio (in/out) can\'t larger than %d !!!!\n\x1b[0m";
                                    a1 = (char *)0x4;
                                }
                                else
                                {
                                    pcVar2 = "\x1b[1;31mHScaling ratio (in/out) can\'t larger than %d !!!!\n\x1b[0m";
                                    a1 = (char *)0x6;
                                }
                                CamOsPrintf(pcVar2,a1);
                                return -1;
                            }
                            return 0;
                        }
                        pcVar2 = "\x1b[1;31mOutput stride need %d alignment!!!!\n\x1b[0m";
                    }
                    else
                        pcVar2 = "\x1b[1;31mInput stride need %d alignment!!!!\n\x1b[0m";
                    a1 = (char *)0x2;
                    CamOsPrintf(pcVar2,a1);
                    return -1;
                }
                pcVar2 = "\x1b[1;31m[%s] Output format don\'t support!!!!\n\x1b[0m";
            }
            else
                pcVar2 = "\x1b[1;31m[%s] Input format don\'t support!!!!\n\x1b[0m";
        }
        else
            pcVar2 = "\x1b[1;31m[%s] Input width Set Limitation!!!!\n\x1b[0m";
    }
    else
        pcVar2 = "\x1b[1;31m[%s] Input width/height is too small!!!!\n\x1b[0m";
    a1 = __FUNCTION__;
    CamOsPrintf(pcVar2,a1);
    return -1;
}

void MDrv_XC_DIVP_SetInputSrc(void *pstCmdQInfo, MHAL_DIVP_InstPrivate_t *pDivpInst, SCALER_DIP_WIN eWindow)
{
    if ((gDipDbgLvl & 4) != 0)
        CamOsPrintf("\0017[%s]SetInputSrc...\n", __FUNCTION__);
    if ((int)(gDipDbgLvl << 0x1d) < 0)
        CamOsPrintf("\0017[%s]InputSrc : %d\n", __FUNCTION__, (pDivpInst->stAttr).eInputSrc);
    HAL_XC_DIP_SetInputSrc(pstCmdQInfo,(pDivpInst->stAttr).eInputSrc,eWindow);
}

void MDrv_XC_DIVP_SetMirror(void *pstCmdQInfo, MHAL_DIVP_InstPrivate_t *pDivpInst, SCALER_DIP_WIN eWindow)
{
    char *pcVar1;

    if ((int)(gDipDbgLvl << 0x1d) < 0)
        CamOsPrintf("\0017[%s]SetMirror...\n", __FUNCTION__);
    if ((int)(gDipDbgLvl << 0x1d) < 0)
    {
        pcVar1 = "Enable";
        if ((pDivpInst->stAttr).stMirror.bHMirror == 0)
            pcVar1 = "Disable";
        CamOsPrintf("\0017[%s]HMirror : %s\n", __FUNCTION__, pcVar1);
    }
    if ((int)(gDipDbgLvl << 0x1d) < 0)
    {
        pcVar1 = "Enable";
        if ((pDivpInst->stAttr).stMirror.bVMirror == 0)
            pcVar1 = "Disable";
        CamOsPrintf("\0017[%s]VMirror : %s\n", __FUNCTION__, pcVar1);
    }
    HAL_XC_DIP_SetMirror (pstCmdQInfo,(pDivpInst->stAttr).stMirror.bHMirror,(pDivpInst->stAttr).stMirror.bVMirror ,eWindow);
}

void MDrv_XC_DIVP_GetRotationInfo(ST_XC_DIP_Rotation *pCfg, MHAL_DIVP_InstPrivate_t *pDivpInst)
{
    u8 *puVar1;

    if ((gDipDbgLvl & 4) != 0)
        CamOsPrintf("\0017[%s]SetRotation...\n", __FUNCTION__);
    if ((int)(gDipDbgLvl << 0x1d) < 0)
    {
        puVar1 = "90";
        if ((pDivpInst->stAttr).eRotateType != E_MHAL_DIVP_ROTATE_90)
            puVar1 = "270";
        CamOsPrintf("\0017[%s]Rotate : %s\n", __FUNCTION__, puVar1);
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

inline void MDrv_XC_DIVP_SetRotation(void *pstCmdQInfo, ST_XC_DIP_Rotation *pCfg)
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

inline void MDrv_XC_DIVP_SetCrop(void *pstCmdQInfo, ST_XC_DIP_CROP *pstCropCfg)
{
    HAL_XC_DIP_SetCrop(pstCmdQInfo, pstCropCfg);
}

void MDrv_XC_DIVP_GetScalingInfo(ST_XC_DIP_CROP *pstCropCfg, ST_XC_DIP_PROPERTY *pstDIPWProperty, ST_XC_DIP_HVSP *pstHvspCfg)
{
    MS_U16 MVar1;

    if (gDipDbgLvl & 0x4)
        CamOsPrintf("\0017[%s]SetScaling...\n", __FUNCTION__);
    pstHvspCfg->enDipWin = DIP_WINDOW;
    pstHvspCfg->u16DspHeight = pstDIPWProperty->u16Height;
    pstHvspCfg->u16DspWidth = pstDIPWProperty->u16Width;
    MVar1 = (pstCropCfg->bEnableCrop != 0) ? pstCropCfg->u16CropWidth : pstCropCfg->u16SrcWidth;
    pstHvspCfg->u16SrcWidth = MVar1;
    if (pstCropCfg->bEnableCrop != 0)
    {
        MVar1 = pstCropCfg->u16CropHeight;
    }
    else
        MVar1 = pstCropCfg->u16SrcHeight;
    pstHvspCfg->u16SrcHeight = MVar1;
    pstHvspCfg->bRot = pstDIPWProperty->bRot;
    HAL_XC_DIP_CheckHvspEnable(pstHvspCfg);
}

inline void MDrv_XC_DIVP_SetScaling(void *pstCmdQInfo, ST_XC_DIP_HVSP *pstHvspCfg)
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
    if ((fmt != E_MHAL_PIXEL_FRAME_YUV422_YUYV) && (fmt != E_MHAL_PIXEL_FRAME_YUV422_UYVY))
    {
        return 1 < fmt - E_MHAL_PIXEL_FRAME_YUV_SEMIPLANAR_420;
    }
    return 0;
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

inline void MDrv_XC_DIVP_SetYCSwap(void *pstCmdQInfo, ST_XC_DIP_YCSwap *pCfg)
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

inline void MDrv_XC_DIVP_SetUVSwap(void *pstCmdQInfo, ST_XC_DIP_UVSwap *pCfg)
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

inline void MDrv_XC_DIVP_EnableIntr(void *pstCmdQInfo, MS_U16 u8mask, MS_BOOL bEnable, SCALER_DIP_WIN eWindow)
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

inline void MDrv_XC_DIVP_CMDQ_ClearIntr(void *pstCmdQInfo, MS_U16 u16mask, SCALER_DIP_WIN eWindow)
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
    if (eDevId != E_MHAL_DIVP_Device0)
    {
        CamOsPrintf("\x1b[1;31m[%s] Device ID is not support : eDevId = %u .\n\x1b[0m", __FUNCTION__, eDevId);
    }
    else
    {
        if (DipInit(E_MHAL_DIVP_Device0) != 0)
            return 0;
        CamOsPrintf("\x1b[1;31mDipInit fail .\n\x1b[0m");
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

    uVar1 = u16MaxWidth;
    if (eDevId != E_MHAL_DIVP_Device0)
    {
        CamOsPrintf("\x1b[1;31m[%s] Device ID is not support : eDevId = %u .\n\x1b[0m", __FUNCTION__, eDevId);
    }
    else
    {
        if ((int)(gDipDbgLvl << 0x1d) < 0)
            CamOsPrintf("\0017id = %d, MaxW = %d, MaxH = %d\n", 0, uVar1, (u16MaxHeight));
        if (uVar1 >= 0xa81 || (u16MaxHeight) >= 0xa81)
        {
            CamOsPrintf("\x1b[1;31m[%s] Input parameter error : u16MaxWidth = %d(limit=%d), u16MaxHeight = %d(limit=%d)\n\x1b[0m", __FUNCTION__, uVar1, 0xa80, (u16MaxHeight), 0xa80);
        }
        else
        {
            pstCfg = CamOsMemAlloc(0xc0);
            if (pstCfg != NULL)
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
                CamOsSnprintf(pstCfg->pCtxString, 0x20, "%s%d", g_CtxName, g_stDipRes[0].u8NumOpening);
                pstCfg->u8ChannelId = 0;
                do
                {
                    uVar1 = pstCfg->u8ChannelId;
                    if (g_stDipRes[0].ctx[uVar1] == NULL)
                    {
                        g_stDipRes[0].ctx[uVar1] = pstCfg;
                        *ppCtx = pstCfg;
                        if ((gDipDbgLvl & 4) == 0)
                            return 0;
                        CamOsPrintf("\0017[%s] NumOpen=%d, ChanId=%d Ctx=0x%x\n", pstCfg->pCtxString, g_stDipRes[0].u8NumOpening, pstCfg->u8ChannelId, pstCfg);
                        return 0;
                    }
                    pstCfg->u8ChannelId = (MS_U8)(uVar1 + 1);
                } while ((uVar1 + 1 & 0xff) < 0x22);
                CamOsPrintf("\x1b[1;31m[%s] Open too many channels!!!!\n\x1b[0m", __FUNCTION__) ;
                CamOsMemRelease(pstCfg);
            }
            else
                CamOsPrintf("\x1b[1;31m[%s] DIP malloc error, pDivpInst == NULL\n\x1b[0m", __FUNCTION__);
        }
    }
    return -1;
}

MS_S32 MHAL_DIVP_DestroyInstance(void *pCtx)
{
    SCALER_DIP_WIN eWindow;

    if (pCtx != NULL)
    {
        eWindow = *(SCALER_DIP_WIN *)((int)pCtx + 4);
        if ((int)(gDipDbgLvl << 0x1d) < 0)
            CamOsPrintf("\0017pDivpInst = 0x%x, enDipWin = %d\n", pCtx, eWindow);
        g_stDipRes[eWindow].ctx[*(u8 *)((int)pCtx + 8)] = NULL;
        if (g_stDipRes[eWindow].u8NumOpening != 0)
            g_stDipRes[eWindow].u8NumOpening = g_stDipRes[eWindow].u8NumOpening + 0xff;
        if (g_stDipRes[eWindow].u8NumOpening == 0)
            MDrv_XC_DIVP_Init(NULL,eWindow);
        if (*(int *)((int)pCtx + 0x10) != 0 || *(int *)((int)pCtx + 0x14) != 0)
        {
            if (g_stDipRes[*(int *)((int)pCtx + 4)].pfFree == (PfnFree)0x0)
            {
                CamOsPrintf("\x1b[1;31m[%s] pfMemFree is null(%p).\n\x1b[0m", __FUNCTION__, NULL);
                return -1;
            }
            (*g_stDipRes[*(int *)((int)pCtx + 4)].pfFree)(*(MS_U64 *)((int)pCtx + 0x10));
        }
        if (*(int *)((int)pCtx + 0x1c) != 0)
            *(u32 *)((int)pCtx + 0x1c) = 0;
        if (*(int *)((int)pCtx + 0x20) != 0)
            *(u32 *)((int)pCtx + 0x20) = 0;
        CamOsMemRelease(pCtx);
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
    u32 uVar1;
    MS_S32 MVar2;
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
LAB_00052c5e:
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
                if ((int)(gDipDbgLvl << 0x1d) < 0)
                {
                    CamOsPrintf("\0017[%s]Trigger...\n",__FUNCTION__);
                }
                HAL_XC_DIP_Trigger(pstCmdQInfo,DIP_WINDOW);
                if ((int)(gDipDbgLvl << 0x1d) < 0)
                {
                    CamOsPrintf("\0017[%s]Trigger done!\n",__FUNCTION__);
                }
                mDrv_XC_DIVP_UpdateFPS(pCtx);
                HAL_XC_DIP_SetHWCh(pstCmdQInfo,(u16)*(u8 *)((int)pCtx + 8));
                HAL_XC_DIP_SetHWFrameCnt(pstCmdQInfo,*(MS_U16 *)((int)pCtx + 0xac));
                HAL_CMDQ_MultiWrite_End(pstCmdQInfo);
                time_end = DrvDIPGetCurTimeUs();
                *(MS_U32 *)((int)pCtx + 0xb8) = time_end - time_start;
            }
            return MVar2;
        }
        uVar1 = CamOsTsemTimedDown(&gstTsem,5000);
        if (uVar1 == 0xfffffffc)
        {
            CamOsPrintf("\x1b[1;31m[%s]HVSP update Maybe Fail\n\x1b[0m",__FUNCTION__);
            g_stDipRes[0].bUpdateHvsp = 0;
            goto LAB_00052c5e;
        }
        CamOsTsemUp(&gstTsem);
    } while( true );
}

MS_S32 MHAL_DIVP_SetAttr(void *pCtx, MHAL_DIVP_AttrType_e eAttrType, const void *pAttrParam, MHAL_CMDQ_CmdqInterface_t *pstCmdQInfo)
{
    u8 bVar1;
    u8 bVar2;
    char *pcVar3;
    int iVar4;
    bool bVar5;

    if (pCtx == NULL)
    {
        pcVar3 = "\x1b[1;31mNo instance existed, please get an instance by calling MHAL_DIVP_CreateInstance() first\n\x1b[0m" ;
        CamOsPrintf(pcVar3);
        return -1;
    }
    switch (eAttrType)
    {
        case E_MHAL_DIVP_ATTR_TNR:
            iVar4 = *(int *)pAttrParam;
            *(int *)((int)pCtx + 0x34) = iVar4;
            if (iVar4 == 0)
                return 0;
            pcVar3 = "\x1b[1;31m[%s] E_MHAL_DIVP_ATTR_TNR is not support .\n\x1b[0m";
            CamOsPrintf(pcVar3,__FUNCTION__);
            return 0xff;
        case E_MHAL_DIVP_ATTR_DI:
            iVar4 = *(int *)pAttrParam;
            *(int *)((int)pCtx + 0x38) = iVar4;
            if (iVar4 == 0)
                return 0;
            pcVar3 = "\x1b[1;31m[%s] E_MHAL_DIVP_ATTR_DI is not support .\n\x1b[0m";
            CamOsPrintf(pcVar3,__FUNCTION__);
            return 0xff;
        case E_MHAL_DIVP_ATTR_ROTATE:
            CamOsPrintf("\x1b[1;31m[%s] E_MHAL_DIVP_ATTR_ROTATE is not support .\n\x1b[0m", __FUNCTION__);
            *(u8 *)((int)pCtx + 0xa5) = 0;
            return 0xff;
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
            bVar5 = *(int *)((int)pCtx + 0x24) == 2;
            *(u8 *)((int)pCtx + 0x30) = bVar1 ^ bVar5;
            *(u8 *)((int)pCtx + 0x31) = bVar5 ^ bVar2;
            break;
        case E_MHAL_DIVP_ATTR_INPUTSRC:
            *(u32 *)((int)pCtx + 0x3c) = *(u32 *)pAttrParam;
            break;
        default:
            pcVar3 = "\x1b[1;31mUnkonwn parameter type !!!!\n\x1b[0m";
            CamOsPrintf(pcVar3);
            return -1;
    }
    return 0;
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
    if (eEventId == E_MHAL_CMDQEVE_DIP_TRIG)
    {
        (*pstCmdQInfo->MHAL_CMDQ_CmdqAddWaitEventCmd)(pstCmdQInfo,E_MHAL_CMDQEVE_DIP_TRIG);
        HAL_CMDQ_MultiWrite_Init();
        HAL_XC_DIP_CMDQ_ClearIntr(pstCmdQInfo,1,DIP_WINDOW);
        HAL_CMDQ_MultiWrite_End(pstCmdQInfo);
        return 0;
    }
    CamOsPrintf("\x1b[1;31mUnkonwn CmdQ event ID!!!!\n\x1b[0m");
    return -1;
}

MS_S32 MHAL_DIVP_GetIrqNum(MS_U32 *pu32IrqNum)
{
    DrvDIPGetIrqNum(pu32IrqNum);
    return 0;
}

