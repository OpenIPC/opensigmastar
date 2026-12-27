#ifndef _MI_FB_IMPL_H_
#define _MI_FB_IMPL_H_

typedef struct MI_FB_ColorKey_s MI_FB_ColorKey_t;
typedef struct MI_FB_CursorAttr_s MI_FB_CursorAttr_t;
typedef struct MI_FB_CursorImage_s MI_FB_CursorImage_t;
typedef struct MI_FB_DisplayLayerAttr_s MI_FB_DisplayLayerAttr_t;
typedef struct MI_FB_GlobalAlpha_s MI_FB_GlobalAlpha_t;
typedef struct MI_FB_Rectangle_s MI_FB_Rectangle_t;

#include "mi_common_datatype.h"
#include "mi_fb_datatype.h"

MI_S32 MI_FB_IMPL_Init(void);

MI_S32 MI_FB_IMPL_DeInit(void);

MI_S32 MI_FB_IMPL_Open(MI_U8 u8FbId, MI_BOOL bKernelMode);

MI_S32 MI_FB_IMPL_Close(MI_U8 u8FbId);

MI_S32 MI_FB_IMPL_Mmap(MI_U8 u8FbId, MI_U32 u32Size, void **pVirAddr);

MI_S32 MI_FB_IMPL_PanDisplay(MI_U8 u8FbId, MI_FB_VarScreenInfo_t *pstVarScreenInfo);

MI_S32 MI_FB_IMPL_WaitForVsync(MI_U8 u8FbId);

MI_S32 MI_FB_IMPL_GetVarScreenInfo(MI_U8 u8FbId, MI_FB_VarScreenInfo_t *pstVarScreenInfo);

MI_S32 MI_FB_IMPL_SetVarScreenInfo(MI_U8 u8FbId, MI_FB_VarScreenInfo_t *pstVarScreenInfo);

MI_S32 MI_FB_IMPL_GetFixScreenInfo(MI_U8 u8FbId, MI_FB_FixScreenInfo_t *pstFixScreenInfo);

MI_S32 MI_FB_IMPL_Munmap(MI_U8 u8FbId, void *pVirAddr, MI_U32 u32Size);

MI_S32 MI_FB_IMPL_GetScreenLocation(MI_U8 u8FbId, MI_FB_Rectangle_t *pstWinRect);

MI_S32 MI_FB_IMPL_SetScreenLocation(MI_U8 u8FbId, MI_FB_Rectangle_t *pstWinRect);

MI_S32 MI_FB_IMPL_GetDisplayLayerAttr(MI_U8 u8FbId, MI_FB_DisplayLayerAttr_t *pstDisplayLayerAttr);

MI_S32 MI_FB_IMPL_SetDisplayLayerAttr(MI_U8 u8FbId, MI_FB_DisplayLayerAttr_t *pstDisplayLayerAttr);

MI_S32 MI_FB_IMPL_GetCursorAttr(MI_U8 u8FbId, MI_FB_CursorAttr_t *pstCursorAttr);

MI_S32 MI_FB_IMPL_SetCursorAttr(MI_U8 u8FbId, MI_FB_CursorAttr_t *pstCursorAttr);

MI_S32 MI_FB_IMPL_GetAlpha(MI_U8 u8FbId, MI_FB_GlobalAlpha_t *pstAlpha);

MI_S32 MI_FB_IMPL_SetAlpha(MI_U8 u8FbId, MI_FB_GlobalAlpha_t *pstAlpha);

MI_S32 MI_FB_IMPL_GetColorKey(MI_U8 u8FbId, MI_FB_ColorKey_t *pstClrKey);

MI_S32 MI_FB_IMPL_SetColorKey(MI_U8 u8FbId, MI_FB_ColorKey_t *pstClrKey);

MI_S32 MI_FB_IMPL_GetCmap(MI_U8 u8FbId, MI_FB_Cmap_t *pstCmap);

MI_S32 MI_FB_IMPL_SetCmap(MI_U8 u8FbId, MI_FB_Cmap_t *pstCmap);

MI_S32 MI_FB_IMPL_GetShow(MI_U8 u8FbId, MI_BOOL *pbShown);

MI_S32 MI_FB_IMPL_SetShow(MI_U8 u8FbId, MI_BOOL bShown);

MI_S32 MI_FB_IMPL_GetCompressionInfo(MI_U8 u8FbId, MI_FB_Compression_t *pstCompression);

MI_S32 MI_FB_IMPL_SetCompressionInfo(MI_U8 u8FbId, MI_FB_Compression_t *pstCompression);

MI_S32 MI_FB_IMPL_GetCursorImageInfo(MI_U8 u8FbId, MI_FB_CursorImage_t *pstCursorImageInfo, void **pVirAddr);

#endif
