#ifndef _CHIP_COMMON_GE_HAL_MERCURY6_INCLUDE_HALGE_H_
#define _CHIP_COMMON_GE_HAL_MERCURY6_INCLUDE_HALGE_H_

#include "../../../../common/mhal_common.h"
#include "../../../drv/src/drv/include/drvGE.h"
#include "cam_os_wrapper.h"

struct _GE_ColorDelta
{
    MS_U32 r;
    MS_U32 g;
    MS_U32 b;
    MS_U16 a;
};

typedef struct _GE_ColorDelta GE_ColorDelta;

typedef struct
{
    MS_BOOL bGE_DirectToReg;
    MS_U16 global_tagID;
    MS_U16 u16ShareRegImage[128];
    MS_U16 u16ShareRegImageEx[128];
} __attribute__((packed)) GE_CTX_HAL_SHARED;

typedef struct
{
    GE_CTX_HAL_SHARED *pHALShared;
    GE_CHIP_PROPERTY *pGeChipPro;
    MS_U32 va_mmio_base;
    MS_U32 va_mmio_base2;
    MS_U16 u16RegGETable[128];
    MS_U16 u16RegGETableEX[128];
    MS_BOOL bIsComp;
    MS_BOOL bPaletteDirty;
    MS_U32 u32Palette[256];
    MS_BOOL bYScalingPatch;
} GE_CTX_HAL_LOCAL;

void GE_Chip_Proprity_Init(GE_CTX_HAL_LOCAL *pGEHalLocal);

void GE_ResetState(GE_CTX_HAL_LOCAL *pGEHalLocal);

void GE_WaitIdle(GE_CTX_HAL_LOCAL *pGEHalLocal);

GE_Result GE_Map_Share_Reg(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 addr);

void GE_WriteReg(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 addr, MS_U16 value);

MS_U16 GE_ReadReg(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 addr);

GE_Result GE_InitCtxHalPalette(GE_CTX_HAL_LOCAL *pGEHalLocal);

void GE_Init_HAL_Context(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_CTX_HAL_SHARED *pHALShared, MS_BOOL bNeedInitShared);

void GE_Init(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_Config *cfg);

GE_Result GE_SetRotate(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_RotateAngle geRotAngle);

GE_Result GE_SetOnePixelMode(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL enable);

GE_Result GE_SetBlend(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_BlendOp eBlendOp);

GE_Result GE_SetAlpha(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_AlphaSrc eAlphaSrc);

GE_Result GE_QueryDFBBldCaps(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 *pU16SupportedBldFlags);

GE_Result GE_EnableDFBBld(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL enable);

GE_Result GE_SetDFBBldFlags(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 u16DFBBldFlags);

GE_Result GE_SetDFBBldOP(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_DFBBldOP geSrcBldOP, GE_DFBBldOP geDstBldOP);

GE_Result GE_SetDFBBldConstColor(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_RgbColor geRgbColor);

GE_Result GE_SetDFBBldSrcColorMask(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_RgbColor geRgbColor);

GE_Result GE_WriteProtect(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U8 miu, MS_PHY addr_low, MS_PHY addr_high, GE_WPType eWPType);

GE_Result GE_SetSrcTile(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL tile);

GE_Result GE_SetDstTile(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL tile);

GE_Result GE_GetFmtCaps(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_BufFmt fmt, GE_BufType type, GE_FmtCaps *caps);

GE_Result GE_Set_IOMap_Base(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_VIRT addr);

GE_Result GE_Set_IOMap_Base2(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_VIRT addr);

MS_U16 GE_GetNextTAGID(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL bStepTagBefore);

GE_Result GE_WaitTAGID(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 tagID);

GE_Result GE_Restore_HAL_Context(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL bNotFirstInit);

GE_Result GE_CalcBltScaleRatio(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 u16SrcWidth, MS_U16 u16SrcHeight, MS_U16 u16DstWidth, MS_U16 u16DstHeight, GE_ScaleInfo *pScaleinfo);

GE_Result GE_SetBltScaleRatio(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_Rect *src, GE_DstBitBltType *dst, GE_Flag flags, GE_ScaleInfo *scaleinfo);

GE_Result GE_BitBltEX_Trape(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_Rect *pSrcRect, GE_Normalized_Trapezoid *pGENormTrapezoid, MS_U32 u32Flags, GE_ScaleInfo *pScaleinfo);

GE_Result GE_FillTrapezoid(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL bYTrapezoid, GE_Normalized_Trapezoid *pGENormTrapezoid, MS_U32 u32Color, GE_ColorDelta *pColorDeltaX, GE_ColorDelta *pColorDeltaY);

GE_Result GE_EnableTrapezoidAA(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL bEnable);

GE_Result GE_EnableTrapSubPixCorr(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL bEnable);

GE_Result GE_SetVCmdBuffer(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_PHY PhyAddr, GE_VcmqBufSize enBufSize);

MS_PHY GE_ConvertAPIAddr2HAL(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U8 u8MIUId, MS_PHY PhyGE_APIAddrInMIU);

void GE_SetActiveCtrlMiu1(GE_CTX_HAL_LOCAL *pGEHalLocal);

GE_Result GE_SetClock(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL bOnOff);

MS_BOOL GE_NonOnePixelModeCaps(GE_CTX_HAL_LOCAL *pGEHalLocal, PatchBitBltInfo *patchInfo);

GE_Result HAL_GE_EnableCalcSrc_WidthHeight(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL bEnable);

GE_Result GEWD_ReadReg(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 addr, MS_U16 *value);

GE_Result GEWD_WriteReg(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 addr, MS_U16 value);

GE_Result GE_SetTLBMode(GE_CTX_HAL_LOCAL *pGEHalLocal, GE_TLB_Mode tlb_type);

GE_Result GE_GetTLBSRCADDR(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_PHY *addr);

GE_Result GE_GetTLBDSTADDR(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_PHY *addr);

GE_Result GE_SetTLBSrcBaseAddr(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_PHY addr);

GE_Result GE_SetTLBDstBaseAddr(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_PHY addr);

GE_Result GE_FlushTLBTable(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL bEnable);

GE_Result GE_SetTLBTag(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 tag);

GE_Result GE_StopFlushTLB(GE_CTX_HAL_LOCAL *pGEHalLocal);

GE_Result HAL_GE_AdjustDstWin(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL bDstXInv);

GE_Result HAL_GE_AdjustRotateDstWin(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U8 u8Rotate);

GE_Result HAL_GE_exit(GE_CTX_HAL_LOCAL *pGEHalLocal);

GE_Result HAL_GE_SetBurstMiuLen(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_BOOL bEnable, MS_U32 u32BurstLen);

GE_Result GE_Enable_INT(GE_CTX_HAL_LOCAL *pGEHalLocal);

GE_Result GE_Disable_INT(GE_CTX_HAL_LOCAL *pGEHalLocal);

GE_Result GE_Clear_INT(GE_CTX_HAL_LOCAL *pGEHalLocal);

MS_BOOL GE_Tag_Finish(GE_CTX_HAL_LOCAL *pGEHalLocal, MS_U16 tagID);

void GE_SetIsrNum(u32 u32IsrNum);

void GE_GetIsrNum(u32 *u32IsrNum);

GE_Result GE_SetBltScaleCoeff(MS_U16 scallingcoeff);

GE_Result GE_GetBltScaleCoeff(MS_U16 *scallingcoeff);

#endif
