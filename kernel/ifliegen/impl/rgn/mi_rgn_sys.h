#ifndef _MI_RGN_SYS_H_
#define _MI_RGN_SYS_H_

typedef struct MI_RGN_Point_s MI_RGN_Point_t;
typedef struct mi_rgn_BufInfo_s mi_rgn_BufInfo_t;
typedef struct mi_rgn_ModRefOpsParam_s mi_rgn_ModRefOpsParam_t;

#include "mi_common_datatype.h"
#include "mi_rgn_datatype.h"

MI_BOOL MI_RGN_SYS_CheckBufInfoEmpty(mi_rgn_BufInfo_t *pstBufInfo);

MI_BOOL MI_RGN_SYS_CheckBufSizeAlike(const mi_rgn_BufInfo_t *pstBufInfoA, const mi_rgn_BufInfo_t *pstBufInfoB);

MI_S32 MI_RGN_SYS_BlitBuf(mi_rgn_BufInfo_t *pstBufInfoTo, mi_rgn_BufInfo_t *pstBufInfoFrom, MI_RGN_Point_t *pstPos);

MI_S32 MI_RGN_SYS_InitBuf(mi_rgn_BufInfo_t *pstBufInfo, MI_U32 u32ColorKey);

MI_S32 MI_RGN_SYS_Mmap(mi_rgn_BufInfo_t *pstBufInfo);

MI_S32 MI_RGN_SYS_Munmap(mi_rgn_BufInfo_t *pstBufInfo);

MI_S32 MI_RGN_SYS_FlushCache(mi_rgn_BufInfo_t *pstBufInfo);

MI_S32 MI_RGN_SYS_Vmap(mi_rgn_BufInfo_t *pstBufInfo);

MI_S32 MI_RGN_SYS_UnVmap(mi_rgn_BufInfo_t *pstBufInfo);

MI_S32 MI_RGN_SYS_BufAlloc(mi_rgn_BufInfo_t *pstBufInfo, MI_U8 *pu8HeapName, MI_U8 *pu8BufName, MI_BOOL bTailAlloc);

MI_S32 MI_RGN_SYS_BufFree(mi_rgn_BufInfo_t *pstBufInfo);

MI_S32 MI_RGN_SYS_Init(mi_rgn_ModRefOpsParam_t *pstRgnModDbgPams);

void MI_RGN_SYS_Deinit(void);

#endif
