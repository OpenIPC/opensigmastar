#include "../../interface/include/rgn/mi_rgn_datatype_internal.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_rgn_datatype.h"
#include "mi_rgn_local.h"
#include "mi_rgn_sys.h"
#include "mi_sys_datatype.h"

#define MI_RGN_SYS_ALIGN_CACHE(size) \
    (((size) - 1 + CamOsGetCacheLineSize()) / CamOsGetCacheLineSize() * CamOsGetCacheLineSize())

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

MI_S32 MI_RGN_SYS_FillRectBuf(mi_rgn_BufInfo_t *pstBufInfo, MI_RGN_Rect_t *pstRect, MI_U32 u32ColorVal)
{
    MI_SYS_FrameData_t  stFrameData;
    MI_SYS_WindowRect_t stRect;
    MI_U32              u32FillVal;

    MI_BUG_ON(90, !pstBufInfo->phyAddr);
    MI_BUG_ON(91, MI_RGN_SYS_CheckBufInfoEmpty(pstBufInfo));
    if (pstRect->u32Width + pstRect->s32X > pstBufInfo->stSize.u32Width
        || pstRect->u32Height + pstRect->s32Y > pstBufInfo->stSize.u32Height)
    {
        DBG_INFO(95, "Buf fill size over range!!!Surface w: %d h: %d fill pos x: %d y: %d size w: %d h: %d\n",
                 pstBufInfo->stSize.u32Width, pstBufInfo->stSize.u32Height, pstRect->s32X, pstRect->s32Y,
                 pstRect->u32Width, pstRect->u32Height);
    }
    CamOsMemset(&stFrameData, 0, sizeof(stFrameData));
    CamOsMemset(&stRect, 0, sizeof(stRect));
    MI_RGN_SYS_GET_PIXEL_FORMAT(pstBufInfo->eFmt, stFrameData.ePixelFormat);
    stFrameData.phyAddr[0]   = pstBufInfo->phyAddr;
    stFrameData.u16Width     = pstBufInfo->stSize.u32Width;
    stFrameData.u16Height    = pstBufInfo->stSize.u32Height;
    stFrameData.u32Stride[0] = pstBufInfo->u32Stride;
    stRect.u16X              = pstRect->s32X;
    stRect.u16Y              = pstRect->s32Y;
    stRect.u16Width          = pstRect->u32Width;
    stRect.u16Height         = pstRect->u32Height;
    switch (pstBufInfo->eFmt)
    {
        case E_MI_RGN_BUF_FMT_ARGB1555:
            u32FillVal = ((u32ColorVal >> 3) & 0x1F) | ((u32ColorVal >> 6) & 0x3E0) | ((u32ColorVal >> 9) & 0x7C00)
                         | ((u32ColorVal >> 16) & 0xFFFF8000);
            u32FillVal = u32FillVal | (u32FillVal << 16);
            break;
        case E_MI_RGN_BUF_FMT_ARGB4444:
            u32FillVal = ((u32ColorVal >> 4) & 0xF) | ((u32ColorVal >> 8) & 0xF0) | ((u32ColorVal >> 12) & 0xF00)
                         | ((u32ColorVal >> 16) & 0xFFFFF000);
            u32FillVal = u32FillVal | (u32FillVal << 16);
            break;
        case E_MI_RGN_BUF_FMT_1BPP:
            stFrameData.u16Width = pstBufInfo->stSize.u32Width >> 3;
            stRect.u16Width      = pstRect->u32Width >> 3;
            u32FillVal           = 0;
            break;
        case E_MI_RGN_BUF_FMT_2BPP:
        case E_MI_RGN_BUF_FMT_4BPP:
        case E_MI_RGN_BUF_FMT_8BPP:
            u32FillVal = 0;
            break;
        case E_MI_RGN_BUF_FMT_RGB565:
            u32FillVal = ((u32ColorVal >> 3) & 0x1F) | ((u32ColorVal >> 5) & 0x7E0) | ((u32ColorVal >> 8) & 0xFFFFF800);
            u32FillVal = (MI_U16)u32FillVal | (u32FillVal << 16);
            break;
        case E_MI_RGN_BUF_FMT_ARGB8888:
            u32FillVal = u32ColorVal;
            break;
        default:
            MI_SYS_Proc_BugOn(152);
            u32FillVal = 0;
            break;
    }
    DBG_INFO(155, "DMA Src w: %d h: %d format : %d phy %llx fill pos x: %d y: %d size w: %d h: %d color %x\n",
             stFrameData.u16Width, stFrameData.u16Height, stFrameData.ePixelFormat, stFrameData.phyAddr[0], stRect.u16X,
             stRect.u16Y, stRect.u16Width, stRect.u16Height, u32FillVal);
    g_mi_sys_internal_apis.mi_sys_BufFillPa(&stFrameData, u32FillVal, &stRect);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_SYS_BlitBuf(mi_rgn_BufInfo_t *pstBufInfoTo, mi_rgn_BufInfo_t *pstBufInfoFrom, MI_RGN_Point_t *pstPos)
{
    MI_SYS_FrameData_t  stFrameDataTo;
    MI_SYS_FrameData_t  stFrameDataFrom;
    MI_SYS_WindowRect_t stRectTo;
    MI_SYS_WindowRect_t stRectFrom;

    MI_BUG_ON(173, MI_RGN_SYS_CheckBufInfoEmpty(pstBufInfoTo));
    MI_BUG_ON(174, MI_RGN_SYS_CheckBufInfoEmpty(pstBufInfoFrom));
    DBG_INFO(176,
             "Blit from size w %d h %d, stride : %d to size w %d h %d, start pos x: %d y: %d stride : %d (va %lx,pa "
             "%llx) to (va %lx,pa %llx)\n",
             pstBufInfoFrom->stSize.u32Width, pstBufInfoFrom->stSize.u32Height, pstBufInfoFrom->u32Stride,
             pstBufInfoTo->stSize.u32Width, pstBufInfoTo->stSize.u32Height, pstPos->u32X, pstPos->u32Y,
             pstBufInfoTo->u32Stride, pstBufInfoFrom->virtAddr, pstBufInfoFrom->phyAddr, pstBufInfoTo->virtAddr,
             pstBufInfoTo->phyAddr);
    CamOsMemset(&stFrameDataTo, 0, sizeof(stFrameDataTo));
    CamOsMemset(&stRectTo, 0, sizeof(stRectTo));
    CamOsMemset(&stFrameDataFrom, 0, sizeof(stFrameDataFrom));
    CamOsMemset(&stRectFrom, 0, sizeof(stRectFrom));
    MI_RGN_SYS_GET_PIXEL_FORMAT(pstBufInfoTo->eFmt, stFrameDataTo.ePixelFormat);
    stFrameDataTo.phyAddr[0]   = pstBufInfoTo->phyAddr;
    stFrameDataTo.u16Width     = pstBufInfoTo->stSize.u32Width;
    stFrameDataTo.u16Height    = pstBufInfoTo->stSize.u32Height;
    stFrameDataTo.u32Stride[0] = pstBufInfoTo->u32Stride;
    stRectTo.u16X              = pstPos->u32X;
    stRectTo.u16Y              = pstPos->u32Y;
    stRectTo.u16Width          = pstBufInfoFrom->stSize.u32Width;
    stRectTo.u16Height         = pstBufInfoFrom->stSize.u32Height;
    MI_RGN_SYS_GET_PIXEL_FORMAT(pstBufInfoFrom->eFmt, stFrameDataFrom.ePixelFormat);
    stFrameDataFrom.phyAddr[0]   = pstBufInfoFrom->phyAddr;
    stFrameDataFrom.u16Width     = pstBufInfoFrom->stSize.u32Width;
    stFrameDataFrom.u16Height    = pstBufInfoFrom->stSize.u32Height;
    stFrameDataFrom.u32Stride[0] = pstBufInfoFrom->u32Stride;
    stRectFrom.u16X              = 0;
    stRectFrom.u16Y              = 0;
    stRectFrom.u16Width          = pstBufInfoFrom->stSize.u32Width;
    stRectFrom.u16Height         = pstBufInfoFrom->stSize.u32Height;
    if (pstBufInfoFrom->eFmt == E_MI_RGN_BUF_FMT_1BPP)
    {
        stFrameDataFrom.u16Width = pstBufInfoFrom->stSize.u32Width >> 3;
        stRectFrom.u16Width      = pstBufInfoFrom->stSize.u32Width >> 3;
        stFrameDataTo.u16Width   = pstBufInfoTo->stSize.u32Width >> 3;
        stRectTo.u16Width        = pstBufInfoFrom->stSize.u32Width >> 3;
    }
    g_mi_sys_internal_apis.mi_sys_BufBlitPa(&stFrameDataTo, &stRectTo, &stFrameDataFrom, &stRectFrom);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_SYS_InitBuf(mi_rgn_BufInfo_t *pstBufInfo, MI_U32 u32ColorKey)
{
    MI_U32 u32Size = pstBufInfo->u32Stride * pstBufInfo->stSize.u32Height;

    switch (pstBufInfo->eFmt)
    {
        case E_MI_RGN_BUF_FMT_ARGB1555:
            g_mi_sys_internal_apis.mi_sys_MemsetPa(pstBufInfo->phyAddr, u32ColorKey & 0x7FFF7FFF, u32Size);
            break;
        case E_MI_RGN_BUF_FMT_ARGB4444:
            g_mi_sys_internal_apis.mi_sys_MemsetPa(pstBufInfo->phyAddr, u32ColorKey & 0x0FFF0FFF, u32Size);
            break;
        case E_MI_RGN_BUF_FMT_1BPP:
        case E_MI_RGN_BUF_FMT_2BPP:
        case E_MI_RGN_BUF_FMT_4BPP:
        case E_MI_RGN_BUF_FMT_8BPP:
            g_mi_sys_internal_apis.mi_sys_MemsetPa(pstBufInfo->phyAddr, 0, u32Size);
            break;
        case E_MI_RGN_BUF_FMT_ARGB8888:
            g_mi_sys_internal_apis.mi_sys_MemsetPa(pstBufInfo->phyAddr, u32ColorKey & 0xFFFFFF, u32Size);
            break;
        case E_MI_RGN_BUF_FMT_RGB565:
            g_mi_sys_internal_apis.mi_sys_MemsetPa(pstBufInfo->phyAddr, u32ColorKey, u32Size);
            break;
        default:
            MI_SYS_Proc_BugOn(253);
            break;
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_SYS_Mmap(mi_rgn_BufInfo_t *pstBufInfo)
{
    void  *pVirAddr = NULL;
    MI_U32 u32Size  = MI_RGN_SYS_ALIGN_CACHE(pstBufInfo->u32Stride * pstBufInfo->stSize.u32Height);

    if (g_mi_sys_internal_apis.mi_sys_Mmap(pstBufInfo->phyAddr, u32Size, &pVirAddr, TRUE) != MI_SUCCESS || !pVirAddr)
    {
        return MI_ERR_RGN_BADADDR;
    }
    pstBufInfo->virtAddr = (MI_VIRT)pVirAddr;
    g_mi_sys_internal_apis.mi_sys_VFlushInvCache(pVirAddr, u32Size);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_SYS_Munmap(mi_rgn_BufInfo_t *pstBufInfo)
{
    MI_U32 u32Size;

    if (pstBufInfo->virtAddr)
    {
        u32Size = MI_RGN_SYS_ALIGN_CACHE(pstBufInfo->u32Stride * pstBufInfo->stSize.u32Height);
        g_mi_sys_internal_apis.mi_sys_Munmap((void *)pstBufInfo->virtAddr, u32Size);
        pstBufInfo->virtAddr = 0;
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_SYS_FlushCache(mi_rgn_BufInfo_t *pstBufInfo)
{
    MI_U32 u32Size;

    if (pstBufInfo->virtAddr)
    {
        u32Size = MI_RGN_SYS_ALIGN_CACHE(pstBufInfo->u32Stride * pstBufInfo->stSize.u32Height);
        g_mi_sys_internal_apis.mi_sys_VFlushInvCache((void *)pstBufInfo->virtAddr, u32Size);
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_SYS_Vmap(mi_rgn_BufInfo_t *pstBufInfo)
{
    void  *pVirAddr;
    MI_U32 u32Size = MI_RGN_SYS_ALIGN_CACHE(pstBufInfo->u32Stride * pstBufInfo->stSize.u32Height);

    pVirAddr = g_mi_sys_internal_apis.mi_sys_Vmap(pstBufInfo->phyAddr, u32Size, FALSE);
    if (!pVirAddr)
    {
        return MI_ERR_RGN_BADADDR;
    }
    pstBufInfo->virtAddr = (MI_VIRT)pVirAddr;
    g_mi_sys_internal_apis.mi_sys_VFlushInvCache(pVirAddr, u32Size);
    return MI_SUCCESS;
}

MI_S32 MI_RGN_SYS_UnVmap(mi_rgn_BufInfo_t *pstBufInfo)
{
    if (pstBufInfo && pstBufInfo->virtAddr)
    {
        g_mi_sys_internal_apis.mi_sys_UnVmap((void *)pstBufInfo->virtAddr);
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
    MI_S32 s32Ret;
    MI_U32 u32Size = MI_RGN_SYS_ALIGN_CACHE(pstBufInfo->u32Stride * pstBufInfo->stSize.u32Height);

    MI_BUG_ON(342, !u32Size);
    if (pstBufInfo->eFmt >= E_MI_RGN_BUF_FMT_MAX)
    {
        return MI_ERR_RGN_ILLEGAL_PARAM;
    }
    s32Ret = g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapAlloc(g_hSysDrvHandle, 0, NULL, pu8BufName, u32Size,
                                                                  &pstBufInfo->phyAddr, bTailAlloc);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_WRN(352, "RGN Buf pool is too small, please check!!! Alloc from mma!\n");
        s32Ret = g_mi_sys_internal_apis.mi_sys_MMA_Alloc(pu8HeapName, pu8BufName, u32Size, &pstBufInfo->phyAddr);
        if (s32Ret != MI_SUCCESS)
        {
            return MI_ERR_RGN_NOMEM;
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_RGN_SYS_BufFree(mi_rgn_BufInfo_t *pstBufInfo)
{
    if (g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapFree(g_hSysDrvHandle, 0, pstBufInfo->phyAddr) != MI_SUCCESS)
    {
        return MI_ERR_RGN_BADADDR;
    }
    CamOsMemset(pstBufInfo, 0, sizeof(mi_rgn_BufInfo_t));
    return MI_SUCCESS;
}

MI_S32 MI_RGN_SYS_Init(mi_rgn_ModRefOpsParam_t *pstRgnModDbgPams)
{
    mi_sys_ModuleDevInfo_t *pstModInfo;

    pstModInfo = CamOsMemAlloc(sizeof(mi_sys_ModuleDevInfo_t));
    MI_BUG_ON(380, !pstModInfo);
    CamOsMemset(pstModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    pstModInfo->eModuleId    = E_MI_MODULE_ID_RGN;
    pstModInfo->u8DevId      = 0;
    pstModInfo->u16DevChnNum = 0;
    pstModInfo->u8DevPassNum = 0;
    g_hSysDrvHandle          = g_mi_sys_internal_apis.mi_sys_RegisterDev(pstModInfo, NULL, pstRgnModDbgPams,
                                                                MI_DEVICE_GetSelfDir_rgn());
    if (pstModInfo)
    {
        CamOsMemRelease(pstModInfo);
    }
    if (!g_hSysDrvHandle)
    {
        DBG_EXIT_ERR(401, "mi_sys_RegisterDev error.\n");
        return MI_ERR_RGN_INVALID_DEVID;
    }
    return MI_SUCCESS;
}

void MI_RGN_SYS_Deinit(void)
{
    if (g_hSysDrvHandle)
    {
        g_mi_sys_internal_apis.mi_sys_UnRegisterDev(g_hSysDrvHandle);
        g_hSysDrvHandle = NULL;
    }
}
