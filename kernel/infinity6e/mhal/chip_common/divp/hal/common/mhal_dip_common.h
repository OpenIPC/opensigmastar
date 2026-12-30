#ifndef _CHIP_COMMON_DIVP_HAL_COMMON_MHAL_DIP_COMMON_H_
#define _CHIP_COMMON_DIVP_HAL_COMMON_MHAL_DIP_COMMON_H_

#include "../../../../include/common/mhal_common.h"
#include "../infinity6e/pub/mhal_dip.h"

typedef enum
{
    E_HAL_DIPHVSP_SRAM_DUMP_HVSP = 0,
    E_HAL_DIPHVSP_SRAM_DUMP_NUM = 1,
} HalDipHvspSramDumpType_e;

typedef enum
{
    E_HAL_DIPHVSP_FILTER_MODE_BYPASS = 0,
    E_HAL_DIPHVSP_FILTER_MODE_BILINEAR = 1,
    E_HAL_DIPHVSP_FILTER_MODE_SRAM_0 = 2,
    E_HAL_DIPHVSP_FILTER_MODE_SRAM_1 = 3,
} HalDipHvspFilterMode_e;

typedef enum
{
    E_HAL_DIPHVSP_SRAM_COLOR_LUMA = 0,
    E_HAL_DIPHVSP_SRAM_COLOR_CHROMA = 1,
} HalDipHvspSramColorType_e;

typedef enum
{
    E_XC_DIP_ROTATION_90 = 0,
    E_XC_DIP_ROTATION_270 = 1,
    E_XC_DIP_ROTATION_MAX = 2,
} EN_XC_DIP_ROTATION;

typedef enum
{
    XC_DWIN_DATA_FMT_YUV422 = 0,
    XC_DWIN_DATA_FMT_RGB565 = 1,
    XC_DWIN_DATA_FMT_ARGB8888 = 2,
    XC_DWIN_DATA_FMT_ABGR8888 = 3,
    XC_DWIN_DATA_FMT_YUV420_SEMI_PLANER = 4,
    XC_DWIN_DATA_FMT_MAX = 5,
    XC_DWIN_DATA_FMT_YUV420 = 6,
    XC_DWIN_DATA_FMT_YC422 = 7,
    XC_DWIN_DATA_FMT_YUV420_H265 = 8,
    XC_DWIN_DATA_FMT_YUV420_H265_10BITS = 9,
    XC_DWIN_DATA_FMT_YUV420_PLANER = 10,
} EN_DRV_XC_DWIN_DATA_FMT;

typedef struct
{
    MS_U16 u16Width;
    MS_U16 u16Height;
    MS_U16 u16Pitch;
    MS_U32 u32YBufAddr;
    MS_U32 u32CBufAddr;
    EN_DRV_XC_DWIN_DATA_FMT enDataFmt;
    MS_BOOL bRot;
} ST_XC_DIP_PROPERTY;

typedef struct
{
    MS_U16 u16SrcWidth;
    MS_U16 u16SrcHeight;
    MS_U16 u16DspWidth;
    MS_U16 u16DspHeight;
    MS_BOOL bEnableHsp;
    MS_BOOL bEnableVsp;
    MS_BOOL bRot;
    SCALER_DIP_WIN enDipWin;
} ST_XC_DIP_HVSP;

typedef struct
{
    MS_U16 u16SrcWidth;
    MS_U16 u16SrcHeight;
    MS_U16 u16X;
    MS_U16 u16Y;
    MS_U16 u16CropWidth;
    MS_U16 u16CropHeight;
    MS_BOOL bEnableCrop;
    SCALER_DIP_WIN enDipWin;
} ST_XC_DIP_CROP;

typedef struct
{
    MS_BOOL bInputRGB;
    MS_BOOL bOutputRGB;
    MS_BOOL bEn;
    SCALER_DIP_WIN enDipWin;
} ST_XC_DIP_RYTrans;

typedef struct
{
    MS_BOOL bInYCSwap;
    MS_BOOL bOutYCSwap;
    SCALER_DIP_WIN enDipWin;
} ST_XC_DIP_YCSwap;

typedef struct
{
    MS_BOOL bInUVSwap;
    MS_BOOL bOutUVSwap;
    SCALER_DIP_WIN enDipWin;
} ST_XC_DIP_UVSwap;

typedef struct
{
    MS_BOOL bRot;
    EN_XC_DIP_ROTATION eRotationType;
    EN_DRV_XC_DWIN_DATA_FMT enDataFmt;
    MS_U16 u16SrcWidth;
    MS_U16 u16SrcHeight;
    MS_U16 u16DspWidth;
    MS_U16 u16DspHeight;
    SCALER_DIP_WIN enDipWin;
} ST_XC_DIP_Rotation;

typedef struct
{
    SCALER_DIP_WIN enDipWin;
} ST_XC_DIP_Cap;

void HAL_XC_DIP_Reset(void *pstCmdQInfo, SCALER_DIP_WIN eWindow);

void HAL_XC_DIP_EnsureIdle(void *pstCmdQInfo, SCALER_DIP_WIN eWindow);

void HAL_XC_DIP_Init(void *pstCmdQInfo, SCALER_DIP_WIN eWindow);

void HAL_XC_DIP_InitReportSetting(void *pstCmdQInfo, void **devinfo, MS_U32 *enType);

void HAL_XC_DIP_SetYCSwap(void *pstCmdQInfo, ST_XC_DIP_YCSwap *pCfg);

void HAL_XC_DIP_SetUVSwap(void *pstCmdQInfo, ST_XC_DIP_UVSwap *pCfg);

void HAL_XC_DIP_SetInputSrc(void *pstCmdQInfo, MS_U32 u32Sel, SCALER_DIP_WIN eWindow);

void HAL_XC_DIP_SetMirror(void *pstCmdQInfo, MS_BOOL bHMirror, MS_BOOL bVMirror, SCALER_DIP_WIN eWindow);

void HAL_XC_DIP_SetRotation(void *pstCmdQInfo, ST_XC_DIP_Rotation *pCfg);

void HAL_XC_DIP_SetWriteFmt(void *pstCmdQInfo, EN_DRV_XC_DWIN_DATA_FMT fmt, SCALER_DIP_WIN eWindow);

void HAL_XC_DIP_SetRGBSwap(void *pstCmdQInfo, MS_BOOL bRGBSwap, SCALER_DIP_WIN eWindow, MS_BOOL mode);

void HAL_XC_DIP_SetCrop(void *pstCmdQInfo, ST_XC_DIP_CROP *pstCropCfg);

void HAL_XC_DIP_SetScaling(void *pstCmdQInfo, ST_XC_DIP_HVSP *pstHvspCfg);

void HAL_XC_DIP_CheckHvspEnable(ST_XC_DIP_HVSP *pstHvspCfg);

void HAL_XC_DIP_CheckCropEnable(ST_XC_DIP_CROP *pstCropCfg);

void HAL_XC_DIP_SetMiuSelect(void *pstCmdQInfo, ST_XC_DIP_PROPERTY *pstDIPProperty, SCALER_DIP_WIN eWindow, MS_BOOL mode);

void HAL_XC_DIP_SetDIPRProperty(void *pstCmdQInfo, ST_XC_DIP_PROPERTY *pstDIPRProperty, SCALER_DIP_WIN eWindow);

void HAL_XC_DIP_SetDIPRTileReqNum(void *pstCmdQInfo, ST_XC_DIP_PROPERTY *pstDIPRProperty, SCALER_DIP_WIN eWindow);

void HAL_XC_DIP_SetDIPWProperty(void *pstCmdQInfo, ST_XC_DIP_PROPERTY *pstDIPWProperty, SCALER_DIP_WIN eWindow);

void HAL_XC_DIP_SetY2R(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow);

void HAL_XC_DIP_CheckToSetY2R(ST_XC_DIP_RYTrans *pstRYTran);

void HAL_XC_DIP_CheckToSetR2Y(ST_XC_DIP_RYTrans *pstRYTran);

void HAL_XC_DIP_SetR2Y(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow);

void HAL_XC_DIP_Set4k_422To444_md(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow);

void HAL_XC_DIP_Setf422en(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow);

void HAL_XC_DIP_Set422To444_md(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow);

void HAL_XC_DIP_Setf422en_osd(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow);

void HAL_XC_DIP_Trigger(void *pstCmdQInfo, SCALER_DIP_WIN eWindow);

void HAL_XC_DIP_SetHWIdleStatus(void *pstCmdQInfo, MS_U16 bIdle);

MS_U16 HAL_XC_DIP_GetHWIdleStatus(void);

void HAL_XC_DIP_EnableIntr(void *pstCmdQInfo, MS_U16 u8mask, MS_BOOL bEnable, SCALER_DIP_WIN eWindow);

void HAL_XC_DIP_SetHWFrameCnt(void *pstCmdQInfo, MS_U16 u16FrameCnt);

MS_U16 HAL_XC_DIP_GetHWFrameCnt(void);

void HAL_XC_DIP_SetHWCh(void *pstCmdQInfo, MS_U16 u16Ch);

MS_U16 HAL_XC_DIP_GetHWCh(void);

void HAL_XC_DIP_ClearIntr(void *pstCmdQInfo, MS_U16 u16mask, SCALER_DIP_WIN eWindow);

void HAL_XC_DIP_CMDQ_ClearIntr(void *pstCmdQInfo, MS_U16 u16mask, SCALER_DIP_WIN eWindow);

void HAL_XC_DIP_Int_Sel(void *pstCmdQInfo, MS_BOOL bEnable, SCALER_DIP_WIN eWindow);

MS_BOOL HAL_XC_DIP_CheckWidthLimit(MS_U16 u16Width);

MS_BOOL HAL_XC_DIP_CheckDmaWidthAlignSupport(MS_U16 u16Width, EN_DRV_XC_DWIN_DATA_FMT enDataFmt);

MS_BOOL HAL_XC_DIP_CheckDmaStrideAlignSupport(MS_U16 u16Stride, EN_DRV_XC_DWIN_DATA_FMT enDataFmt);

void HAL_XC_DIP_SetDIPTileReqNum(void *pstCmdQInfo, ST_XC_DIP_PROPERTY *pstDIPWProperty, SCALER_DIP_WIN eWindow);

MS_BOOL HAL_XC_DIP_CheckSetDIPTileReqNum(ST_XC_DIP_PROPERTY *pstDIPWProperty);

MS_BOOL HAL_XC_DIP_CheckSetDIPRTileReqNum(ST_XC_DIP_PROPERTY *pstDIPRProperty);

MS_BOOL HAL_XC_DIP_CheckDmaFormatSupport(EN_DRV_XC_DWIN_DATA_FMT enDataFmt);

MS_BOOL HAL_XC_DIP_CheckDmaBaseAddressSupport(MS_U64 *p64Addr, EN_DRV_XC_DWIN_DATA_FMT enDataFmt);

MS_BOOL HAL_XC_DIP_CheckRotFormatSupport(EN_DRV_XC_DWIN_DATA_FMT enDataFmt);

MS_BOOL HAL_XC_DIP_CheckMirrorNeedUVSwap(ST_XC_DIP_PROPERTY *pstDIPRProperty, MS_BOOL bH, MS_BOOL bV);

void HAL_XC_DIP_CheckInputSrcDataCorrect(MS_U32 u32Sel, MS_U64 *p64Addr, MS_U16 *p16Stride);

void HAL_CMDQ_MultiWrite_Init(void);

MS_BOOL HAL_CMDQ_MultiWrite_End(void *pstCmdQInfo);

MS_U16 HAL_XC_DIP_GetBPP(EN_DRV_XC_DWIN_DATA_FMT fbFmt);

MS_U16 HAL_XC_DIP_GetIntrStatus(void *pstCmdQInfo, SCALER_DIP_WIN eWindow);

MS_S32 HAL_XC_DIP_GetChipCapbility(ST_XC_DIP_Cap *pCfg, MS_U32 *pu32Caps);

#endif
