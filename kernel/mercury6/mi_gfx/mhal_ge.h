#ifndef _MHAL_GE_H_
#define _MHAL_GE_H_

#include "apiGFX.h"

#define GFXDRAW_FLAG_DEFAULT 0
#define GFXDRAW_FLAG_SCALE   1

GFX_Result MApi_GE_ClearInterrupt(void);

GFX_Result MApi_GE_DisableInterrupt(void);

GFX_Result MApi_GE_EnableInterrupt(void);

void MApi_GE_Exit(void);

GFX_Result MAPI_GE_GetIrqNum(MS_U32 *pu32IrqNum);

MS_BOOL MApi_GE_SupportInterrupt(void);

MS_BOOL MApi_GE_TagIsFinish(MS_U16 u16TagID);

GFX_Result MApi_GFX_BeginDraw(void);

GFX_Result MApi_GFX_BitBlt(GFX_DrawRect *drawbuf, MS_U32 drawflag);

GFX_Result MApi_GFX_DrawLine(GFX_DrawLineInfo *pline);

GFX_Result MApi_GFX_EnableAlphaBlending(MS_BOOL enable);

GFX_Result MApi_GFX_EnableDFBBlending(MS_BOOL enable);

GFX_Result MApi_GFX_EnableVCmdQueue(MS_U16 blEnable);

GFX_Result MApi_GFX_EndDraw(void);

void MApi_GFX_Init(GFX_Config *geConfig);

GFX_Result MApi_GFX_RectFill(GFX_RectFillInfo *pfillblock);

GFX_Result MApi_GFX_SetAlpha_ARGB1555(MS_U8 coef);

GFX_Result MApi_GFX_SetAlphaThr_ARGB1555(MS_U8 threshold);

GFX_Result MApi_GFX_SetClip(GFX_Point *v0, GFX_Point *v1);

GFX_Result MApi_GFX_SetDFBBldConstColor(GFX_RgbColor color);

GFX_Result MApi_GFX_SetDFBBldFlags(MS_U16 u16DFBBldFlags);

GFX_Result MApi_GFX_SetDFBBldOP(GFX_DFBBldOP gfxSrcBldOP, GFX_DFBBldOP gfxDstBldOP);

GFX_Result MApi_GFX_SetDstBufferInfo(PGFX_BufferInfo bufInfo, MS_U32 offsetofByte);

GFX_Result MApi_GFX_SetDstColorKey(MS_BOOL enable, GFX_ColorKeyMode opMode, GFX_Buffer_Format fmt, void *ps_color, void *pe_color);

GFX_Result MApi_GFX_SetMirror(MS_BOOL isMirrorX, MS_BOOL isMirrorY);

MS_U16 MApi_GFX_SetNextTAGID(void);

GFX_Result MApi_GFX_SetPaletteOpt(GFX_PaletteEntry *pPalArray, MS_U16 u32PalStart, MS_U16 u32PalEnd);

GFX_Result MApi_GFX_SetRotate(GFX_RotateAngle angle);

GFX_Result MApi_GFX_SetScallingCoeff(MS_U16 u16ScallingCoeff);

GFX_Result MApi_GFX_SetSrcBufferInfo(PGFX_BufferInfo bufInfo, MS_U32 offsetofByte);

GFX_Result MApi_GFX_SetSrcColorKey(MS_BOOL enable, GFX_ColorKeyMode opMode, GFX_Buffer_Format fmt, void *ps_color, void *pe_color);

GFX_Result MApi_GFX_SetVCmdBuffer(MS_PHY u32Addr, GFX_VcmqBufSize enBufSize);

GFX_Result MApi_GFX_WaitForTAGID(MS_U16 tagID);

#endif
