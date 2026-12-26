#ifndef _MI_RGN_IMPL_H_
#define _MI_RGN_IMPL_H_

typedef struct MI_RGN_Attr_s MI_RGN_Attr_t;
typedef struct MI_RGN_Bitmap_s MI_RGN_Bitmap_t;
typedef struct MI_RGN_CanvasInfo_s MI_RGN_CanvasInfo_t;
typedef struct MI_RGN_ChnPortParam_s MI_RGN_ChnPortParam_t;
typedef struct MI_RGN_ChnPort_s MI_RGN_ChnPort_t;
typedef struct MI_RGN_ColorInvertAttr_s MI_RGN_ColorInvertAttr_t;
typedef struct MI_RGN_LumaInfo_s MI_RGN_LumaInfo_t;
typedef struct MI_RGN_PaletteTable_s MI_RGN_PaletteTable_t;

#include "mi_common_datatype.h"
#include "mi_rgn_datatype.h"

MI_S32 MI_RGN_IMPL_Init(MI_RGN_PaletteTable_t *pstPaletteTable);

MI_S32 MI_RGN_IMPL_DeInit(void);

MI_S32 MI_RGN_IMPL_Create(MI_RGN_HANDLE hHandle, MI_RGN_Attr_t *pstRegion);

MI_S32 MI_RGN_IMPL_Destroy(MI_RGN_HANDLE hHandle);

MI_S32 MI_RGN_IMPL_GetAttr(MI_RGN_HANDLE hHandle, MI_RGN_Attr_t *pstRegion);

MI_S32 MI_RGN_IMPL_SetBitMap(MI_RGN_HANDLE hHandle, MI_RGN_Bitmap_t *pstBitmap);

MI_S32 MI_RGN_IMPL_AttachToChn(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnAttr);

MI_S32 MI_RGN_IMPL_DetachFromChn(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort);

MI_S32 MI_RGN_IMPL_SetDisplayAttr(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnPortAttr);

MI_S32 MI_RGN_IMPL_GetDisplayAttr(MI_RGN_HANDLE hHandle, MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ChnPortParam_t *pstChnPortAttr);

MI_S32 MI_RGN_IMPL_GetCanvasInfo(MI_RGN_HANDLE hHandle, MI_RGN_CanvasInfo_t *pstCanvasInfo);

MI_S32 MI_RGN_IMPL_GetCanvasVirtAddr(MI_RGN_HANDLE hHandle, MI_VIRT *pVirtAddr, MI_U32 *pu32Length);

MI_S32 MI_RGN_IMPL_UpdateCanvas(MI_RGN_HANDLE hHandle);

MI_S32 MI_RGN_IMPL_GetLumaVirtAddr(MI_RGN_ChnPort_t *pstChnPort, MI_VIRT *pvirtAddr, MI_U32 *pu32Length);

MI_S32 MI_RGN_IMPL_SetColorInvertAttr(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ColorInvertAttr_t *pstColorInvertAttr);

MI_S32 MI_RGN_IMPL_GetColorInvertAttr(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_ColorInvertAttr_t *pstColorInvertAttr);

MI_S32 MI_RGN_IMPL_GetLuma(MI_RGN_ChnPort_t *pstChnPort, MI_RGN_LumaInfo_t *pstLuma);

MI_S32 MI_RGN_IMPL_SetEnv(void);

void MI_RGN_IMPL_Rmmod(void);

MI_BOOL MI_RGN_IMPL_GetInitState(void);

#endif
