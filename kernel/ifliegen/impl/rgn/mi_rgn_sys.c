#include "mi_rgn_datatype_internal.h"
#include "mi_sys_internal.h"
#include "mi_sys_internal_rel.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_sys.h"
#include "mi_sys_datatype.h"
#include "rgn_macros.h"

#define MI_RGN_SYS_BUF_SIZE(pstBufInfo, align) \
    ((align) ? (((pstBufInfo)->stSize.u32Height * (pstBufInfo)->u32Stride + (align) - 1) / (align) * (align)) : 0)

MI_SYS_DRV_HANDLE g_hSysDrvHandle;

MI_BOOL MI_RGN_SYS_CheckBufInfoEmpty(mi_rgn_BufInfo_t *pstBufInfo)
{
    return !pstBufInfo->stSize.u32Height && !pstBufInfo->stSize.u32Width && !pstBufInfo->u32Stride
           && !pstBufInfo->virtAddr && !pstBufInfo->phyAddr;
}

#define MI_RGN_SYS_GET_PIXEL_FORMAT(fmt, pixel)          \
    do                                                   \
    {                                                    \
        switch (fmt)                                     \
        {                                                \
            case E_MI_RGN_BUF_FMT_ARGB1555:              \
                pixel = E_MI_SYS_PIXEL_FRAME_ARGB1555;   \
                break;                                   \
            case E_MI_RGN_BUF_FMT_ARGB4444:              \
                pixel = E_MI_SYS_PIXEL_FRAME_ARGB4444;   \
                break;                                   \
            case E_MI_RGN_BUF_FMT_2BPP:                  \
                pixel = E_MI_SYS_PIXEL_FRAME_I2;         \
                break;                                   \
            case E_MI_RGN_BUF_FMT_4BPP:                  \
                pixel = E_MI_SYS_PIXEL_FRAME_I4;         \
                break;                                   \
            case E_MI_RGN_BUF_FMT_1BPP:                  \
            case E_MI_RGN_BUF_FMT_8BPP:                  \
                pixel = E_MI_SYS_PIXEL_FRAME_I8;         \
                break;                                   \
            case E_MI_RGN_BUF_FMT_RGB565:                \
                pixel = E_MI_SYS_PIXEL_FRAME_RGB565;     \
                break;                                   \
            case E_MI_RGN_BUF_FMT_ARGB8888:              \
                pixel = E_MI_SYS_PIXEL_FRAME_ARGB8888;   \
                break;                                   \
            default:                                     \
                pixel = E_MI_SYS_PIXEL_FRAME_FORMAT_MAX; \
                break;                                   \
        }                                                \
    } while (0)

MI_S32 MI_RGN_SYS_BlitBuf(mi_rgn_BufInfo_t *pstBufInfoTo, mi_rgn_BufInfo_t *pstBufInfoFrom, MI_RGN_Point_t *pstPos)
{
    MI_SYS_FrameData_t stDstBuf;
    MI_SYS_WindowRect_t stDstRect;
    MI_SYS_FrameData_t stSrcBuf;
    MI_SYS_WindowRect_t stSrcRect;

    MI_BUG_ON(175, MI_RGN_SYS_CheckBufInfoEmpty(pstBufInfoTo));
    MI_BUG_ON(176, MI_RGN_SYS_CheckBufInfoEmpty(pstBufInfoFrom));
    DBG_INFO(178,
             "Blit from size w %d h %d, stride : %d to size w %d h %d, start pos x: %d y: %d stride : %d (va %lx,pa "
             "%llx) to (va %lx,pa %llx)\n",
             pstBufInfoFrom->stSize.u32Width, pstBufInfoFrom->stSize.u32Height, pstBufInfoFrom->u32Stride,
             pstBufInfoTo->stSize.u32Width, pstBufInfoTo->stSize.u32Height, pstPos->s32X, pstPos->s32Y,
             pstBufInfoTo->u32Stride, pstBufInfoFrom->virtAddr, pstBufInfoFrom->phyAddr, pstBufInfoTo->virtAddr,
             pstBufInfoTo->phyAddr);
    CamOsMemset(&stDstBuf, 0, sizeof(stDstBuf));
    CamOsMemset(&stDstRect, 0, sizeof(stDstRect));
    CamOsMemset(&stSrcBuf, 0, sizeof(stSrcBuf));
    CamOsMemset(&stSrcRect, 0, sizeof(stSrcRect));
    MI_RGN_SYS_GET_PIXEL_FORMAT(pstBufInfoTo->eFmt, stDstBuf.ePixelFormat);
    stDstBuf.u16Width = pstBufInfoTo->stSize.u32Width;
    stDstBuf.u16Height = pstBufInfoTo->stSize.u32Height;
    stDstBuf.u32Stride[0] = pstBufInfoTo->u32Stride;
    stDstBuf.phyAddr[0] = pstBufInfoTo->phyAddr;
    stDstRect.u16X = pstPos->s32X;
    stDstRect.u16Y = pstPos->s32Y;
    stDstRect.u16Width = pstBufInfoFrom->stSize.u32Width;
    stDstRect.u16Height = pstBufInfoFrom->stSize.u32Height;
    MI_RGN_SYS_GET_PIXEL_FORMAT(pstBufInfoFrom->eFmt, stSrcBuf.ePixelFormat);
    stSrcBuf.u16Width = pstBufInfoFrom->stSize.u32Width;
    stSrcBuf.u16Height = pstBufInfoFrom->stSize.u32Height;
    stSrcBuf.u32Stride[0] = pstBufInfoFrom->u32Stride;
    stSrcBuf.phyAddr[0] = pstBufInfoFrom->phyAddr;
    stSrcRect.u16X = 0;
    stSrcRect.u16Y = 0;
    stSrcRect.u16Width = pstBufInfoFrom->stSize.u32Width;
    stSrcRect.u16Height = pstBufInfoFrom->stSize.u32Height;
    g_miSysInternalApis.mi_sys_BufBlitPa(&stDstBuf, &stDstRect, &stSrcBuf, &stSrcRect);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_SYS_InitBuf(mi_rgn_BufInfo_t *pstBufInfo, MI_U32 u32ColorKey)
{
    MI_U32 u32Size = pstBufInfo->u32Stride * pstBufInfo->stSize.u32Height;

    switch (pstBufInfo->eFmt)
    {
        case E_MI_RGN_BUF_FMT_1BPP:
        case E_MI_RGN_BUF_FMT_2BPP:
        case E_MI_RGN_BUF_FMT_4BPP:
        case E_MI_RGN_BUF_FMT_8BPP:
            g_miSysInternalApis.mi_sys_MemsetPa(pstBufInfo->phyAddr, 0, u32Size);
            break;
        case E_MI_RGN_BUF_FMT_ARGB1555:
            g_miSysInternalApis.mi_sys_MemsetPa(pstBufInfo->phyAddr, u32ColorKey & 0x7FFF7FFF, u32Size);
            break;
        case E_MI_RGN_BUF_FMT_ARGB4444:
            g_miSysInternalApis.mi_sys_MemsetPa(pstBufInfo->phyAddr, u32ColorKey & 0x0FFF0FFF, u32Size);
            break;
        case E_MI_RGN_BUF_FMT_ARGB8888:
            g_miSysInternalApis.mi_sys_MemsetPa(pstBufInfo->phyAddr, u32ColorKey & 0xFFFFFF, u32Size);
            break;
        case E_MI_RGN_BUF_FMT_RGB565:
            g_miSysInternalApis.mi_sys_MemsetPa(pstBufInfo->phyAddr, u32ColorKey, u32Size);
            break;
        default:
            MI_SYS_PROC_BugOn(257);
            break;
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_SYS_Mmap(mi_rgn_BufInfo_t *pstBufInfo)
{
    void *pAddr = NULL;
    MI_U32 u32Size;
    MI_U32 u32CacheLineSize = CamOsGetCacheLineSize();

    u32Size = MI_RGN_SYS_BUF_SIZE(pstBufInfo, u32CacheLineSize);
    if (g_miSysInternalApis.mi_sys_Mmap(pstBufInfo->phyAddr, u32Size, &pAddr, TRUE) != MI_SUCCESS || !pAddr)
    {
        DBG_ERR(275, "Mmap failed.\n");
        return MI_ERR_RGN_BADADDR;
    }
    pstBufInfo->virtAddr = (MI_VIRT)pAddr;
    pstBufInfo->bMmap = TRUE;
    g_miSysInternalApis.mi_sys_VFlushInvCache(pAddr, u32Size);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_SYS_Munmap(mi_rgn_BufInfo_t *pstBufInfo)
{
    MI_U32 u32Size;
    MI_U32 u32CacheLineSize = CamOsGetCacheLineSize();

    if (pstBufInfo->virtAddr)
    {
        u32Size = MI_RGN_SYS_BUF_SIZE(pstBufInfo, u32CacheLineSize);
        g_miSysInternalApis.mi_sys_Munmap((void *)pstBufInfo->virtAddr, u32Size);
        pstBufInfo->virtAddr = 0;
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_SYS_FlushCache(mi_rgn_BufInfo_t *pstBufInfo)
{
    MI_U32 u32Size;
    MI_U32 u32CacheLineSize = CamOsGetCacheLineSize();

    if (pstBufInfo->virtAddr)
    {
        u32Size = MI_RGN_SYS_BUF_SIZE(pstBufInfo, u32CacheLineSize);
        g_miSysInternalApis.mi_sys_VFlushInvCache((void *)pstBufInfo->virtAddr, u32Size);
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_SYS_Vmap(mi_rgn_BufInfo_t *pstBufInfo)
{
    void *pAddr;
    MI_U32 u32Size;
    MI_U32 u32CacheLineSize = CamOsGetCacheLineSize();

    u32Size = MI_RGN_SYS_BUF_SIZE(pstBufInfo, u32CacheLineSize);
    if (pstBufInfo->virtAddr)
    {
        return MI_SUCCESS;
    }
    pAddr = g_miSysInternalApis.mi_sys_Vmap(pstBufInfo->phyAddr, u32Size, TRUE);
    if (!pAddr)
    {
        DBG_ERR(333, "Vmap failed!\n");
        return MI_ERR_RGN_BADADDR;
    }
    pstBufInfo->virtAddr = (MI_VIRT)pAddr;
    pstBufInfo->bMmap = FALSE;
    g_miSysInternalApis.mi_sys_VFlushInvCache(pAddr, u32Size);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_SYS_UnVmap(mi_rgn_BufInfo_t *pstBufInfo)
{
    if (pstBufInfo && pstBufInfo->virtAddr)
    {
        MI_RGN_SYS_FlushCache(pstBufInfo);
        g_miSysInternalApis.mi_sys_UnVmap((void *)pstBufInfo->virtAddr);
        pstBufInfo->virtAddr = 0;
    }
    return MI_SUCCESS;
}

MI_BOOL MI_RGN_SYS_CheckBufSizeAlike(const mi_rgn_BufInfo_t *pstBufInfoA, const mi_rgn_BufInfo_t *pstBufInfoB)
{
    return pstBufInfoA->eFmt == pstBufInfoB->eFmt && pstBufInfoA->stSize.u32Width == pstBufInfoB->stSize.u32Width
           && pstBufInfoA->stSize.u32Height == pstBufInfoB->stSize.u32Height
           && pstBufInfoA->u32Stride == pstBufInfoB->u32Stride;
}

MI_S32 MI_RGN_SYS_BufAlloc(mi_rgn_BufInfo_t *pstBufInfo, MI_U8 *pu8HeapName, MI_U8 *pu8BufName, MI_BOOL bTailAlloc)
{
    MI_S32 s32ErrorCode;
    MI_U32 u32Size;
    MI_U32 u32CacheLineSize = CamOsGetCacheLineSize();

    u32Size = MI_RGN_SYS_BUF_SIZE(pstBufInfo, u32CacheLineSize);
    MI_BUG_ON(376, !u32Size);
    if (pstBufInfo->eFmt >= E_MI_RGN_BUF_FMT_MAX)
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    s32ErrorCode = g_miSysInternalApis.mi_sys_PrivateDevChnHeapAlloc(g_hSysDrvHandle, 0, NULL, pu8BufName, u32Size,
                                                                  &pstBufInfo->phyAddr, bTailAlloc);
    if (s32ErrorCode != MI_SUCCESS)
    {
        DBG_WRN(386, "RGN Buf pool is too small, please check!!! Alloc from mma!\n");
        s32ErrorCode = g_miSysInternalApis.mi_sys_MmaAlloc(pu8HeapName, pu8BufName, u32Size, &pstBufInfo->phyAddr);
    }
    if (s32ErrorCode != MI_SUCCESS)
    {
        return MI_ERR_RGN_NOMEM;
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_SYS_BufFree(mi_rgn_BufInfo_t *pstBufInfo)
{
    if (pstBufInfo->bMmap && pstBufInfo->virtAddr)
    {
        MI_RGN_SYS_Munmap(pstBufInfo);
    }
    if (!pstBufInfo->bMmap && pstBufInfo->virtAddr)
    {
        MI_RGN_SYS_UnVmap(pstBufInfo);
    }
    if (g_miSysInternalApis.mi_sys_PrivateDevChnHeapFree(g_hSysDrvHandle, 0, pstBufInfo->phyAddr) != MI_SUCCESS)
    {
        return MI_ERR_RGN_BADADDR;
    }
    CamOsMemset(pstBufInfo, 0, sizeof(mi_rgn_BufInfo_t));
    return MI_SUCCESS;
}

MI_S32 MI_RGN_SYS_Init(mi_rgn_ModRefOpsParam_t *pstRgnModDbgPams)
{
    mi_sys_ModuleDevInfo_t *pstRgnModInfo;

    pstRgnModInfo = CamOsMemAlloc(sizeof(mi_sys_ModuleDevInfo_t));
    MI_BUG_ON(422, !pstRgnModInfo);
    CamOsMemset(pstRgnModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    pstRgnModInfo->eModuleId = E_MI_MODULE_ID_RGN;
    pstRgnModInfo->u8DevId = 0;
    pstRgnModInfo->u16DevChnNum = 0;
    pstRgnModInfo->u8DevPassNum = 0;
    g_hSysDrvHandle = g_miSysInternalApis.mi_sys_RegisterDev(pstRgnModInfo, NULL, pstRgnModDbgPams,
                                                                MI_DEVICE_GetSelfDir_rgn());
    CamOsMemRelease(pstRgnModInfo);
    if (!g_hSysDrvHandle)
    {
        DBG_ERR(441, "Sys register error.\n");
        return MI_ERR_RGN_INVALID_DEVID;
    }
    return MI_SUCCESS;
}

void MI_RGN_SYS_Deinit(void)
{
    if (g_hSysDrvHandle)
    {
        g_miSysInternalApis.mi_sys_UnRegisterDev(g_hSysDrvHandle);
        g_hSysDrvHandle = NULL;
    }
}
