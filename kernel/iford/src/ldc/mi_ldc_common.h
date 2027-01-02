#ifndef _IMPL_LDC_MI_LDC_COMMON_H_
#define _IMPL_LDC_MI_LDC_COMMON_H_

#include "mi_ldc_log.h"
#include "include/mi_ldc_share_datatype.h"
#include "mhal_common.h"
#include "hal/ldc/hal_common/drv_ldc.h"
#include "mi_common_datatype.h"
#include "mi_ldc_impl_datatype.h"
#include "mi_sys_datatype.h"

MI_LDC_IMPL_ModRes_t *MI_LDC_COMMON_GetLdcModRes(void);

MI_LDC_IMPL_DevInfo_t *MI_LDC_COMMON_GetLdcDevInfo(MI_U8 u8DevId, MI_LDC_IMPL_ChnInfo_t *pstChnInfo);

MI_LDC_IMPL_ChnInfo_t *MI_LDC_COMMON_GetLdcChnInfo(MI_U8 u8DevId, MI_U16 u16ChnId);

void MI_LDC_COMMON_TraceTime(MI_LDC_IMPL_TimeTrace_t *pstTrace, MI_BOOL bEnd);

MI_S64 MI_LDC_COMMON_TimeDiff(MI_LDC_IMPL_TimeTrace_t *pstTrace);

MI_S32 MI_LDC_COMMON_WriteFile(char *pName, void *pBuf, MI_U32 u32Len, MI_U32 u32Offset);

MI_S32 MI_LDC_COMMON_Memcpy(void *pdst, void *psrc, MI_U32 u32Length, MI_BOOL bIsPhy);

MI_S32 MI_LDC_COMMON_MemFree(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, mi_ldc_MMaBuf_t *pstBuf, MI_BOOL bCache);

MI_S32 MI_LDC_COMMON_MemAlloc(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, char *pu8Name, mi_ldc_MMaBuf_t *pstBuf, MI_U32 u32BufSize, MI_BOOL bCache, MI_BOOL bTail);

MI_S32 MI_LDC_COMMON_FlushCache(void *pVirtAddr, MI_U32 u32Size);

void *MI_LDC_COMMON_Vmap(MI_PHY PhyAddr, MI_U32 u32Size, MS_BOOL bCache);

void MI_LDC_COMMON_UnVmap(void *pVirtAddr, MI_U32 u32Size);

MI_S32 MI_LDC_COMMON_GetLdcChnCnt(MI_U8 u8DevId);

void MI_LDC_COMMON_InitMmaMgmt(MI_LDC_IMPL_ChnInfo_t *pstChnInfo);

void MI_LDC_COMMON_CheckAndFreeAllMmaNode(MI_LDC_IMPL_ChnInfo_t *pstChnInfo);

MI_S32 MI_LDC_COMMON_ChannelLockOperate(void *pPrivate, MI_U8 devId, MI_U16 chnId, MI_U8 operate);

static inline DRV_LDC_RDMA_FMT_e _MI_LDC_COMMON_ConvertSysFmt2HalFmt(MI_SYS_PixelFormat_e sysFmt)
{
    DRV_LDC_RDMA_FMT_e DVar2;

    if (sysFmt == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        DVar2 = E_DRV_LDC_RDMA_FMT_YUV420_SEMI_PLANAR;
    }
    else
    {
        DBG_ERR(268, "invalid ldc pixel format %d \n", sysFmt);
        DVar2 = E_DRV_LDC_RDMA_FMT_NUM;
    }
    return DVar2;
}

static inline DRV_LDC_WDMA_FMT_e _MI_LDC_COMMON_ConvertSysFmt2WdmaFmt(MI_SYS_PixelFormat_e sysFmt)
{
    DRV_LDC_WDMA_FMT_e DVar2;

    if (sysFmt == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
    {
        DVar2 = E_DRV_LDC_WDMA_FMT_YUV422_PACK;
    }
    else if (sysFmt == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        DVar2 = E_DRV_LDC_WDMA_FMT_YUV420_SEMI_PLANAR;
    }
    else
    {
        DBG_ERR(292, "invalid ldc pixel format %d \n", sysFmt);
        DBG_ERR(295, "Not Support Fmt:%d \n\n", sysFmt);
        DVar2 = E_DRV_LDC_WDMA_FMT_NUM;
    }
    return DVar2;
}

static inline MI_S32 _MI_LDC_COMMON_MapTableModeToGridSz(MI_S32 s32TableMode)
{
    MI_S32 s32GridSz = 0;

    switch (s32TableMode)
    {
        case 1:
            s32GridSz = 1;
            break;
        case 2:
            s32GridSz = 2;
            break;
        case 3:
            s32GridSz = 4;
            break;
        case 4:
            s32GridSz = 8;
            break;
        case 5:
            s32GridSz = 16;
            break;
        case 6:
            s32GridSz = 32;
            break;
        default:
            DBG_ERR(329, "no support :%d\n", s32TableMode);
            break;
    }
    DBG_TRACE(333, "grid size:%d", s32GridSz);
    return s32GridSz;
}

#endif
