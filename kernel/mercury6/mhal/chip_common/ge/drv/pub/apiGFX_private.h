#ifndef _CHIP_COMMON_GE_DRV_PUB_APIGFX_PRIVATE_H_
#define _CHIP_COMMON_GE_DRV_PUB_APIGFX_PRIVATE_H_

#include "../../../common/mhal_common.h"
#include "apiGFX.h"
#include "apiGFX_v2.h"

typedef struct
{
    GFX_FireInfo *pFireInfo;
    GFX_OvalFillInfo *pDrawOvalInfo;
} GFX_Set_DrawOvalInfo;

typedef struct
{
    GFX_FireInfo *pFireInfo;
    MS_S32 fHandle;
    MS_U8 charArray[256];
    MS_U32 u32StrWidth;
    GFX_TextOutInfo *pTextInfo;
    GFX_FontInfo *pFonttable;
} GFX_TextOut_V2;

MS_U16 Ioctl_GFX_Init(void *pInstance, void *pArgs);

MS_S32 Ioctl_GFX_SetConfig(void *pInstance, void *pArgs);

MS_S32 Ioctl_GFX_SetABL(void *pInstance, void *pArgs);

MS_U16 Ioctl_GFX_GetInfo(void *pInstance, void *pArgs);

MS_S32 Ioctl_GFX_LineDraw(void *pInstance, void *pArgs);

MS_S32 Ioctl_GFX_RectFill(void *pInstance, void *pArgs);

MS_S32 Ioctl_GFX_TriFill(void *pInstance, void *pArgs);

MS_S32 Ioctl_GFX_SpanFill(void *pInstance, void *pArgs);

MS_S32 Ioctl_GFX_MISC(void *pInstance, void *pArgs);

MS_U16 Ioctl_GFX_GetCaps(void *pInstance, void *pArgs);

MS_S32 Ioctl_GFX_TLB(void *pInstance, void *pArgs);

MS_S32 Ioctl_GFX_DrawOval(void *pInstance, void *pArgs);

MS_S32 Ioctl_GFX_PowerState(void *pInstance, void *pArgs);

MS_S32 Ioctl_GFX_Font(void *pInstance, void *pArgs);

MS_S32 Ioctl_GFX_Bitmap(void *pInstance, void *pArgs);

MS_S32 Ioctl_GFX_BitBlt(void *pInstance, void *pArgs);

MS_S32 Ioctl_GFX_TwoSrcBitBlt(void *pInstance, void *pArgs);

MS_U16 Ioctl_GFX_GetConfig(void *pInstance, void *pArgs);

MS_S32 Ioctl_GFX_EnableInterrupt(void *pInstance, void *pArgs);

MS_S32 Ioctl_GFX_DisableInterrupt(void *pInstance, void *pArgs);

MS_S32 Ioctl_GFX_ClearInterrupt(void *pInstance, void *pArgs);

MS_S32 Ioctl_GFX_TagIsFinish(void *pInstance, void *pArgs);

MS_S32 Ioctl_GFX_SupportInterrupt(void *pInstance, void *pArgs);

void Ioctl_GFX_GetIrqNum(void *pInstance, MS_U32 *u32IrqNum);

#endif
