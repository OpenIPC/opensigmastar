#ifndef _MI_RGN_H_
#define _MI_RGN_H_

#include "mi_common.h"
#include "mi_rgn_datatype.h"

#define RGN_MAJOR_VERSION 3
#define RGN_SUB_VERSION 0
#define MACRO_TO_STR(macro) #macro
#define RGN_VERSION_STR(major, sub) \
    ((sub) >= 100 ? "mi_rgn_version_" MACRO_TO_STR(major) "." MACRO_TO_STR(sub) \
     : (sub) >= 10 ? "mi_rgn_version_" MACRO_TO_STR(major) ".0" MACRO_TO_STR(sub) \
                   : "mi_rgn_version_" MACRO_TO_STR(major) ".00" MACRO_TO_STR(sub))
#define MI_RGN_API_VERSION RGN_VERSION_STR(RGN_MAJOR_VERSION, RGN_SUB_VERSION)

#ifdef __cplusplus
extern "C" {
#endif

MI_S32 MI_RGN_Init(MI_U16 u16SocId, MI_RGN_PaletteTable_t *pstPaletteTable);
MI_S32 MI_RGN_DeInit(MI_U16 u16SocId);
MI_S32 MI_RGN_Create(MI_U16 u16SocId, MI_RGN_HANDLE hHandle, MI_RGN_Attr_t *pstRegion);
MI_S32 MI_RGN_Destroy(MI_U16 u16SocId, MI_RGN_HANDLE hHandle);
MI_S32 MI_RGN_GetAttr(MI_U16 u16SocId, MI_RGN_HANDLE hHandle, MI_RGN_Attr_t *pstRegion);
MI_S32 MI_RGN_SetBitMap(MI_U16 u16SocId, MI_RGN_HANDLE hHandle, MI_RGN_Bitmap_t *pstBitmap);
MI_S32 MI_RGN_AttachToChn(MI_U16 u16SocId, MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort,
                          MI_RGN_ChnPortParam_t *pstChnAttr);
MI_S32 MI_RGN_DetachFromChn(MI_U16 u16SocId, MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort);
MI_S32 MI_RGN_SetDisplayAttr(MI_U16 u16SocId, MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort,
                             MI_RGN_ChnPortParam_t *pstChnPortAttr);
MI_S32 MI_RGN_GetDisplayAttr(MI_U16 u16SocId, MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort,
                             MI_RGN_ChnPortParam_t *pstChnPortAttr);
MI_S32 MI_RGN_GetCanvasInfo(MI_U16 u16SocId, MI_RGN_HANDLE hHandle, MI_RGN_CanvasInfo_t *pstCanvasInfo);
MI_S32 MI_RGN_UpdateCanvas(MI_U16 u16SocId, MI_RGN_HANDLE hHandle);
MI_S32 MI_RGN_SetColorInvertAttr(MI_U16 u16SocId, MI_RGN_ChnPort_t *pstChnPort,
                                 MI_RGN_ColorInvertAttr_t *pstColorInvertAttr);
MI_S32 MI_RGN_GetColorInvertAttr(MI_U16 u16SocId, MI_RGN_ChnPort_t *pstChnPort,
                                 MI_RGN_ColorInvertAttr_t *pstColorInvertAttr);
MI_S32 MI_RGN_GetLuma(MI_U16 u16SocId, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_LumaInfo_t *pstLuma);

#ifdef __cplusplus
}
#endif

#endif
