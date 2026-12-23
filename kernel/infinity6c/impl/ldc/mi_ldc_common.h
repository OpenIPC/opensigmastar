#ifndef _IMPL_LDC_MI_LDC_COMMON_H_
#define _IMPL_LDC_MI_LDC_COMMON_H_

#include "../../mhal/include/ldc/mhal_ldc.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "mi_common_datatype.h"
#include "mi_ldc_debug.h"
#include "mi_ldc_impl_datatype.h"
#include "mi_sys_datatype.h"

static inline MHAL_LDC_IMG_FMT_E _MI_LDC_COMMON_ConvertSysFmt2HalFmt(MI_SYS_PixelFormat_e sysFmt)
{
    switch (sysFmt)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            return MHAL_LDC_IMG_FMT_YUV420_SEMI_PLANAR;
        default:
            LDC_IMPL_ERR(250, "invalid ldc pixel format %d \n", sysFmt);
            return MHAL_LDC_IMG_FMT_NUM;
    }
}

static inline MHAL_LDC_WDMA_FMT_E _MI_LDC_COMMON_ConvertSysFmt2WdmaFmt(MI_SYS_PixelFormat_e sysFmt)
{
    switch (sysFmt)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            return MHAL_LDC_WDMA_FMT_YUV420_SEMI_PLANAR;
        default:
            LDC_IMPL_ERR(270, "invalid ldc pixel format %d \n", sysFmt);
            LDC_IMPL_ERR(273, "Not Support Fmt:%d \n\n", sysFmt);
            return MHAL_LDC_WDMA_FMT_NUM;
    }
}

MI_LDC_IMPL_ModRes_t *MI_LDC_COMMON_GetLdcModRes(void);

MI_LDC_IMPL_ModParam_t *MI_LDC_COMMON_GetLdcModParam(void);

MI_S32 MI_LDC_COMMON_GetLdcDevInfo(MI_U32 u32DevId, void *UserData, MI_LDC_IMPL_DevInfo_t **ppstDevInfo);

MI_S32 MI_LDC_COMMON_GetLdcChnInfo(MI_U32 u32DevId, MI_U32 u32ChnId, MI_LDC_IMPL_ChnInfo_t **ppstChnInfo);

MI_S32 MI_LDC_COMMON_GetLdcAttachedChn(MI_U32 u32DevId, MI_U32 u32ChnId, MI_SYS_ChnPort_t *pstAttachedChnPort, MI_LDC_IMPL_ChnInfo_t **ppstChnInfo);

void MI_LDC_COMMON_TraceTime(MI_LDC_IMPL_TimeTrace_t *pstTrace, MI_BOOL bEnd);

MI_S64 MI_LDC_COMMON_TimeDiff(MI_LDC_IMPL_TimeTrace_t *pstTrace);

MI_S32 MI_LDC_COMMON_WriteFile(char *pName, void *pBuf, MI_U32 u32Len, MI_U32 u32Offset);

MI_S32 MI_LDC_COMMON_Memcpy(void *pdst, void *psrc, MI_U32 u32Length, MI_BOOL bIsPhy);

MI_S32 MI_LDC_COMMON_MmaFree(MI_LDC_IMPL_DevInfo_t *pstDevInfo, MI_LDC_IMPL_MmaBuf_t *pstBuf, MI_BOOL bCache);

MI_S32 MI_LDC_COMMON_MemFree(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_MmaBuf_t *pstBuf, MI_BOOL bCache);

MI_S32 MI_LDC_COMMON_MmaAlloc(MI_LDC_IMPL_DevInfo_t *pstDevInfo, char *pu8Name, MI_LDC_IMPL_MmaBuf_t *pstBuf, MI_U32 u32BufSize, MI_BOOL bCache, MI_BOOL bTail);

MI_S32 MI_LDC_COMMON_MemAlloc(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, char *pu8Name, MI_LDC_IMPL_MmaBuf_t *pstBuf, MI_U32 u32BufSize, MI_BOOL bCache, MI_BOOL bTail);

MI_S32 MI_LDC_COMMON_FlushCache(void *pVirtAddr, MI_U32 u32Size);

#endif
