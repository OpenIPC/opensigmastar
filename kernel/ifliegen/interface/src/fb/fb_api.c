#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_fb_datatype.h"
#include "mi_fb.h"
#include "fb_ioctl.h"

long MI_FB_SysCallRoute(unsigned int _cmd, void *_p);

MI_S32 MI_FB_Init(void)
{
    MI_S32 s32Ret        = MI_SUCCESS;
    MI_U32 u32DummyValue = 0;

    s32Ret = MI_FB_SysCallRoute(MI_FB_INIT, &u32DummyValue);
    return s32Ret;
}

MI_S32 MI_FB_DeInit(void)
{
    MI_S32 s32Ret        = MI_SUCCESS;
    MI_U32 u32DummyValue = 0;

    s32Ret = MI_FB_SysCallRoute(MI_FB_DEINIT, &u32DummyValue);
    return s32Ret;
}

#ifdef CHIP_IFORD
MI_S32 MI_FB_Open(MI_U8 u8FbId)
{
    return MI_FB_SysCallRoute(MI_FB_OPEN, &u8FbId);
}
#else
MI_S32 MI_FB_Open(MI_U8 u8FbId)
{
    MI_S32                s32Ret = MI_SUCCESS;
    MI_FB_IoctlOpenInfo_t stOpenInfo;

    stOpenInfo.u8FbId      = u8FbId;
#ifdef __KERNEL__
    stOpenInfo.bKernelMode = TRUE;
#else
    stOpenInfo.bKernelMode = FALSE;
#endif
    s32Ret                 = MI_FB_SysCallRoute(MI_FB_OPEN, &stOpenInfo);
    return s32Ret;
}
#endif

MI_S32 MI_FB_Close(MI_U8 u8FbId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_FB_SysCallRoute(MI_FB_CLOSE, &u8FbId);
    return s32Ret;
}

MI_S32 MI_FB_Mmap(MI_U8 u8FbId, MI_U32 u32Size, void **pVirAddr)
{
    MI_S32            s32Ret = MI_SUCCESS;
    MI_FB_IoctlMmap_t stIoctlMmap;

    CamOsMemset(&stIoctlMmap, 0, sizeof(MI_FB_IoctlMmap_t));
    stIoctlMmap.u8FbId  = u8FbId;
    stIoctlMmap.u32Size = u32Size;
    s32Ret              = MI_FB_SysCallRoute(MI_FB_MMAP, &stIoctlMmap);
    *pVirAddr           = stIoctlMmap.pVirAddr;
    return s32Ret;
}

MI_S32 MI_FB_PanDisplay(MI_U8 u8FbId, MI_FB_VarScreenInfo_t *pstVarScreenInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_FB_IoctlPanDisplay_t stIoctlPanDisplay;

    CamOsMemset(&stIoctlPanDisplay, 0, sizeof(MI_FB_IoctlPanDisplay_t));
    stIoctlPanDisplay.u8FbId = u8FbId;
    CamOsMemcpy(&stIoctlPanDisplay.stVarScreenInfo, pstVarScreenInfo, sizeof(MI_FB_VarScreenInfo_t));
    s32Ret = MI_FB_SysCallRoute(MI_FB_PAN_DISPLAY, &stIoctlPanDisplay);
    return s32Ret;
}

MI_S32 MI_FB_WaitForVsync(MI_U8 u8FbId)
{
    MI_S32 s32Ret = MI_SUCCESS;

    s32Ret = MI_FB_SysCallRoute(MI_FB_WAIT_FOR_VSYNC, &u8FbId);
    return s32Ret;
}

MI_S32 MI_FB_GetVarScreenInfo(MI_U8 u8FbId, MI_FB_VarScreenInfo_t *pstVarScreenInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_FB_IoctlVarScreenInfo_t stIoctlVarScreenInfo;

    CamOsMemset(&stIoctlVarScreenInfo, 0, sizeof(MI_FB_IoctlVarScreenInfo_t));
    stIoctlVarScreenInfo.u8FbId = u8FbId;
    s32Ret = MI_FB_SysCallRoute(MI_FB_GET_VAR_SCREENINFO, &stIoctlVarScreenInfo);
    if (s32Ret == MI_SUCCESS)
    {
        CamOsMemcpy(pstVarScreenInfo, &stIoctlVarScreenInfo.stVarScreenInfo, sizeof(MI_FB_VarScreenInfo_t));
    }
    return s32Ret;
}

MI_S32 MI_FB_SetVarScreenInfo(MI_U8 u8FbId, MI_FB_VarScreenInfo_t *pstVarScreenInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_FB_IoctlVarScreenInfo_t stIoctlVarScreenInfo;

    CamOsMemset(&stIoctlVarScreenInfo, 0, sizeof(MI_FB_IoctlVarScreenInfo_t));
    stIoctlVarScreenInfo.u8FbId = u8FbId;
    CamOsMemcpy(&stIoctlVarScreenInfo.stVarScreenInfo, pstVarScreenInfo, sizeof(MI_FB_VarScreenInfo_t));
    s32Ret = MI_FB_SysCallRoute(MI_FB_SET_VAR_SCREENINFO, &stIoctlVarScreenInfo);
    return s32Ret;
}

MI_S32 MI_FB_GetFixScreenInfo(MI_U8 u8FbId, MI_FB_FixScreenInfo_t *pstFixScreenInfo)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_FB_IoctlFixScreenInfo_t stIoctlFixScreenInfo;

    CamOsMemset(&stIoctlFixScreenInfo, 0, sizeof(MI_FB_IoctlFixScreenInfo_t));
    stIoctlFixScreenInfo.u8FbId = u8FbId;
    s32Ret = MI_FB_SysCallRoute(MI_FB_GET_FIX_SCREENINFO, &stIoctlFixScreenInfo);
    if (s32Ret == MI_SUCCESS)
    {
        CamOsMemcpy(pstFixScreenInfo, &stIoctlFixScreenInfo.stFixScreenInfo, sizeof(MI_FB_FixScreenInfo_t));
    }
    return s32Ret;
}

MI_S32 MI_FB_Munmap(MI_U8 u8FbId, void *pVirAddr, MI_U32 u32Size)
{
    MI_S32              s32Ret = MI_SUCCESS;
    MI_FB_IoctlMunmap_t stIoctlMunmap;

    CamOsMemset(&stIoctlMunmap, 0, sizeof(MI_FB_IoctlMunmap_t));
    stIoctlMunmap.u8FbId   = u8FbId;
    stIoctlMunmap.pVirAddr = pVirAddr;
    stIoctlMunmap.u32Size  = u32Size;
    s32Ret                 = MI_FB_SysCallRoute(MI_FB_MUNMAP, &stIoctlMunmap);
    return s32Ret;
}

MI_S32 MI_FB_GetScreenLocation(MI_U8 u8FbId, MI_FB_Rectangle_t *pstWinRect)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_FB_IoctlWinRect_t stIoctlWinRect;

    CamOsMemset(&stIoctlWinRect, 0, sizeof(MI_FB_IoctlWinRect_t));
    stIoctlWinRect.u8FbId = u8FbId;
    s32Ret = MI_FB_SysCallRoute(MI_FB_GET_SCREEN_LOCATION, &stIoctlWinRect);
    if (s32Ret == MI_SUCCESS)
    {
        CamOsMemcpy(pstWinRect, &stIoctlWinRect.stWinRect, sizeof(MI_FB_Rectangle_t));
    }
    return s32Ret;
}

MI_S32 MI_FB_SetScreenLocation(MI_U8 u8FbId, MI_FB_Rectangle_t *pstWinRect)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_FB_IoctlWinRect_t stIoctlWinRect;

    CamOsMemset(&stIoctlWinRect, 0, sizeof(MI_FB_IoctlWinRect_t));
    stIoctlWinRect.u8FbId = u8FbId;
    CamOsMemcpy(&stIoctlWinRect.stWinRect, pstWinRect, sizeof(MI_FB_Rectangle_t));
    s32Ret = MI_FB_SysCallRoute(MI_FB_SET_SCREEN_LOCATION, &stIoctlWinRect);
    return s32Ret;
}

MI_S32 MI_FB_GetDisplayLayerAttr(MI_U8 u8FbId, MI_FB_DisplayLayerAttr_t *pstDisplayLayerAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_FB_IoctlDisplayLayerAttr_t stIoctlDisplayLayerAttr;

    CamOsMemset(&stIoctlDisplayLayerAttr, 0, sizeof(MI_FB_IoctlDisplayLayerAttr_t));
    stIoctlDisplayLayerAttr.u8FbId = u8FbId;
    s32Ret = MI_FB_SysCallRoute(MI_FB_GET_DISPLAYLAYER_ATTR, &stIoctlDisplayLayerAttr);
    if (s32Ret == MI_SUCCESS)
    {
        CamOsMemcpy(pstDisplayLayerAttr, &stIoctlDisplayLayerAttr.stDisplayLayerAttr, sizeof(MI_FB_DisplayLayerAttr_t));
    }
    return s32Ret;
}

MI_S32 MI_FB_SetDisplayLayerAttr(MI_U8 u8FbId, MI_FB_DisplayLayerAttr_t *pstDisplayLayerAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_FB_IoctlDisplayLayerAttr_t stIoctlDisplayLayerAttr;

    CamOsMemset(&stIoctlDisplayLayerAttr, 0, sizeof(MI_FB_IoctlDisplayLayerAttr_t));
    stIoctlDisplayLayerAttr.u8FbId = u8FbId;
    CamOsMemcpy(&stIoctlDisplayLayerAttr.stDisplayLayerAttr, pstDisplayLayerAttr, sizeof(MI_FB_DisplayLayerAttr_t));
    s32Ret = MI_FB_SysCallRoute(MI_FB_SET_DISPLAYLAYER_ATTR, &stIoctlDisplayLayerAttr);
    return s32Ret;
}

MI_S32 MI_FB_GetCursorAttr(MI_U8 u8FbId, MI_FB_CursorAttr_t *pstCursorAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_FB_IoctlCursorAttr_t stIoctlCursorAttr;

    CamOsMemset(&stIoctlCursorAttr, 0, sizeof(MI_FB_IoctlCursorAttr_t));
    stIoctlCursorAttr.u8FbId = u8FbId;
    s32Ret = MI_FB_SysCallRoute(MI_FB_GET_CURSOR_ATTR, &stIoctlCursorAttr);
    if (s32Ret == MI_SUCCESS)
    {
        CamOsMemcpy(pstCursorAttr, &stIoctlCursorAttr.stCursorAttr, sizeof(MI_FB_CursorAttr_t));
    }
    return s32Ret;
}

static MI_S32 _MI_FB_AllocMem(MI_U32 u32Len, MI_PHY *phyAddr, MI_U8 **ppu8Addr)
{
    MI_PHY phy   = 0;
    void * pAddr = NULL;

    phy = (MI_PHY)CamOsContiguousMemAlloc(u32Len);
    if (!phy)
    {
        return MI_ERR_FB_NOMEM;
    }
    pAddr = CamOsMemMap((ss_phys_addr_t)phy, u32Len, TRUE);
    if (!pAddr)
    {
        CamOsContiguousMemRelease((ss_phys_addr_t)phy);
        return MI_ERR_FB_BADADDR;
    }
    *phyAddr  = phy;
    *ppu8Addr = pAddr;
    return MI_SUCCESS;
}

static void _MI_FB_ReleaseMem(MI_PHY phyAddr, MI_U8 *pu8Addr, MI_U32 u32Len)
{
    if (pu8Addr)
    {
        CamOsMemUnmap(pu8Addr, u32Len);
    }
    if (phyAddr)
    {
        CamOsContiguousMemRelease((ss_phys_addr_t)phyAddr);
    }
}

#ifdef CHIP_IFORD
static MI_U16 _MI_FB_GetBytesPerPixel(MI_FB_ColorFmt_e eColorFmt)
{
    switch (eColorFmt)
    {
        case E_MI_FB_COLOR_FMT_I8:
            return 1;
        case E_MI_FB_COLOR_FMT_RGB565:
        case E_MI_FB_COLOR_FMT_ARGB4444:
        case E_MI_FB_COLOR_FMT_ARGB1555:
        case E_MI_FB_COLOR_FMT_YUV422:
            return 2;
        case E_MI_FB_COLOR_FMT_ARGB8888:
            return 4;
        default:
            return 0xFFFF;
    }
}

MI_S32 MI_FB_SetCursorAttr(MI_U8 u8FbId, MI_FB_CursorAttr_t *pstCursorAttr)
{
    MI_S32                  s32Ret = MI_SUCCESS;
    MI_FB_IoctlCursorAttr_t stIoctlCursorAttr;
    MI_U8 *                 pu8Data       = NULL;
    MI_PHY                  phyMiuBusAddr = 0;
    MI_U32                  u32Len        = 0;

    u32Len = pstCursorAttr->stCursorImageInfo.u32Pitch * pstCursorAttr->stCursorImageInfo.u32Height
             * _MI_FB_GetBytesPerPixel(pstCursorAttr->stCursorImageInfo.eColorFmt);
    CamOsMemset(&stIoctlCursorAttr, 0, sizeof(MI_FB_IoctlCursorAttr_t));
    stIoctlCursorAttr.u8FbId = u8FbId;
    CamOsMemcpy(&stIoctlCursorAttr.stCursorAttr, pstCursorAttr, sizeof(MI_FB_CursorAttr_t));
    if (!(pstCursorAttr->u16CursorAttrMask & E_MI_FB_CURSOR_ATTR_MASK_ICON))
    {
        return MI_FB_SysCallRoute(MI_FB_SET_CURSOR_ATTR, &stIoctlCursorAttr);
    }

    s32Ret = _MI_FB_AllocMem(u32Len, &phyMiuBusAddr, &pu8Data);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    CamOsCopyFromUpperLayer(pu8Data, pstCursorAttr->stCursorImageInfo.data, u32Len);
    CamOsMemFlush(pu8Data, u32Len);
    stIoctlCursorAttr.stCursorAttr.stCursorImageInfo._p64Reserved = phyMiuBusAddr;
    s32Ret = MI_FB_SysCallRoute(MI_FB_SET_CURSOR_ATTR, &stIoctlCursorAttr);
    _MI_FB_ReleaseMem(phyMiuBusAddr, pu8Data, u32Len);
    return s32Ret;
}
#else
MI_S32 MI_FB_SetCursorAttr(MI_U8 u8FbId, MI_FB_CursorAttr_t *pstCursorAttr)
{
    MI_S32                       s32Ret = MI_SUCCESS;
    MI_FB_IoctlCursorAttr_t      stIoctlCursorAttr;
    MI_FB_IoctlCursorImageInfo_t stIoctlCursorImageInfo;
    MI_U32                       u32Index          = 0;
    MI_U8 *                      pu8CursorImageSrc = NULL;
    MI_U8 *                      pu8CursorImageDst = NULL;
    MI_U32                       u32SrcStride      = 0;
    MI_U32                       u32DstStride      = 0;

    CamOsMemset(&stIoctlCursorAttr, 0, sizeof(MI_FB_IoctlCursorAttr_t));
    CamOsMemset(&stIoctlCursorImageInfo, 0, sizeof(MI_FB_IoctlCursorImageInfo_t));
    stIoctlCursorAttr.u8FbId      = u8FbId;
    stIoctlCursorImageInfo.u8FbId = u8FbId;
    if (pstCursorAttr->u16CursorAttrMask & E_MI_FB_CURSOR_ATTR_MASK_ICON)
    {
        s32Ret = MI_FB_SysCallRoute(MI_FB_GET_CURSOR_IMAGEINFO, &stIoctlCursorImageInfo);
        if (s32Ret != MI_SUCCESS)
        {
            return s32Ret;
        }
        u32SrcStride = pstCursorAttr->stCursorImageInfo.u32Pitch;
        u32DstStride = stIoctlCursorImageInfo.stCursorImage.u32Pitch;
        if (u32SrcStride > u32DstStride)
        {
            CamOsPrintf("[fb:%d] pitch(%d) should > 0 and <= %d\n", u8FbId, u32SrcStride, u32DstStride);
            return MI_ERR_FB_ILLEGAL_PARAM;
        }
        pu8CursorImageDst = (MI_U8 *)stIoctlCursorImageInfo.data;
        pu8CursorImageSrc = (MI_U8 *)pstCursorAttr->stCursorImageInfo.data;
        for (u32Index = 0; u32Index < pstCursorAttr->stCursorImageInfo.u32Height; u32Index++)
        {
            CamOsCopyFromUpperLayer(pu8CursorImageDst + u32Index * u32DstStride, pu8CursorImageSrc + u32Index * u32SrcStride, u32SrcStride);
        }
    }
    CamOsMemcpy(&stIoctlCursorAttr.stCursorAttr, pstCursorAttr, sizeof(MI_FB_CursorAttr_t));
    s32Ret = MI_FB_SysCallRoute(MI_FB_SET_CURSOR_ATTR, &stIoctlCursorAttr);
    return s32Ret;
}
#endif

MI_S32 MI_FB_GetAlpha(MI_U8 u8FbId, MI_FB_GlobalAlpha_t *pstAlpha)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_FB_IoctlAlpha_t stIoctlAlpha;

    CamOsMemset(&stIoctlAlpha, 0, sizeof(MI_FB_IoctlAlpha_t));
    stIoctlAlpha.u8FbId = u8FbId;
    s32Ret = MI_FB_SysCallRoute(MI_FB_GET_ALPHA, &stIoctlAlpha);
    if (s32Ret == MI_SUCCESS)
    {
        CamOsMemcpy(pstAlpha, &stIoctlAlpha.stAlpha, sizeof(MI_FB_GlobalAlpha_t));
    }
    return s32Ret;
}

MI_S32 MI_FB_SetAlpha(MI_U8 u8FbId, MI_FB_GlobalAlpha_t *pstAlpha)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_FB_IoctlAlpha_t stIoctlAlpha;

    CamOsMemset(&stIoctlAlpha, 0, sizeof(MI_FB_IoctlAlpha_t));
    stIoctlAlpha.u8FbId = u8FbId;
    CamOsMemcpy(&stIoctlAlpha.stAlpha, pstAlpha, sizeof(MI_FB_GlobalAlpha_t));
    s32Ret = MI_FB_SysCallRoute(MI_FB_SET_ALPHA, &stIoctlAlpha);
    return s32Ret;
}

MI_S32 MI_FB_GetColorKey(MI_U8 u8FbId, MI_FB_ColorKey_t *pstClrKey)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_FB_IoctlClrKey_t stIoctlClrKey;

    CamOsMemset(&stIoctlClrKey, 0, sizeof(MI_FB_IoctlClrKey_t));
    stIoctlClrKey.u8FbId = u8FbId;
    s32Ret = MI_FB_SysCallRoute(MI_FB_GET_COLORKEY, &stIoctlClrKey);
    if (s32Ret == MI_SUCCESS)
    {
        CamOsMemcpy(pstClrKey, &stIoctlClrKey.stClrKey, sizeof(MI_FB_ColorKey_t));
    }
    return s32Ret;
}

MI_S32 MI_FB_SetColorKey(MI_U8 u8FbId, MI_FB_ColorKey_t *pstClrKey)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_FB_IoctlClrKey_t stIoctlClrKey;

    CamOsMemset(&stIoctlClrKey, 0, sizeof(MI_FB_IoctlClrKey_t));
    stIoctlClrKey.u8FbId = u8FbId;
    CamOsMemcpy(&stIoctlClrKey.stClrKey, pstClrKey, sizeof(MI_FB_ColorKey_t));
    s32Ret = MI_FB_SysCallRoute(MI_FB_SET_COLORKEY, &stIoctlClrKey);
    return s32Ret;
}

MI_S32 MI_FB_SetCmap(MI_U8 u8FbId, MI_FB_Cmap_t *pstCmap)
{
    MI_S32            s32Ret = MI_SUCCESS;
    MI_FB_IoctlCmap_t stIoctlCmap;
    MI_PHY            phyMiuBusAddr = 0;
    MI_U32            u32Size       = 0;
    MI_U8 *           pu8Data       = NULL;
    MI_U32            u32Offset     = pstCmap->u32Len;

    if (pstCmap->pu16Transp)
    {
        u32Size = u32Offset * 4 * sizeof(MI_U16);
    }
    else
    {
        u32Size = u32Offset * 3 * sizeof(MI_U16);
    }
    CamOsMemset(&stIoctlCmap, 0, sizeof(MI_FB_IoctlCmap_t));
    stIoctlCmap.u8FbId = u8FbId;
    CamOsMemcpy(&stIoctlCmap.stCmap, pstCmap, sizeof(MI_FB_Cmap_t));
    s32Ret = _MI_FB_AllocMem(u32Size, &phyMiuBusAddr, &pu8Data);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    CamOsMemcpy(pu8Data, pstCmap->pu16Red, u32Offset * sizeof(MI_U16));
    CamOsMemcpy(pu8Data + u32Offset * sizeof(MI_U16), pstCmap->pu16Green, u32Offset * sizeof(MI_U16));
    CamOsMemcpy(pu8Data + u32Offset * 2 * sizeof(MI_U16), pstCmap->pu16Blue, u32Offset * sizeof(MI_U16));
    if (pstCmap->pu16Transp)
    {
        CamOsMemcpy(pu8Data + u32Offset * 3 * sizeof(MI_U16), pstCmap->pu16Transp, u32Offset * sizeof(MI_U16));
    }
    CamOsMemFlush(pu8Data, u32Size);
    stIoctlCmap.stCmap._pu64ReservedRed   = phyMiuBusAddr;
    stIoctlCmap.stCmap._pu64ReservedGreen = phyMiuBusAddr + u32Offset * sizeof(MI_U16);
    stIoctlCmap.stCmap._pu64ReservedBlue  = phyMiuBusAddr + u32Offset * 2 * sizeof(MI_U16);
    if (pstCmap->pu16Transp)
    {
        stIoctlCmap.stCmap._pu64ReservedTransp = phyMiuBusAddr + u32Offset * 3 * sizeof(MI_U16);
    }
    s32Ret = MI_FB_SysCallRoute(MI_FB_SET_CMAP, &stIoctlCmap);
    _MI_FB_ReleaseMem(phyMiuBusAddr, pu8Data, u32Size);
    return s32Ret;
}

MI_S32 MI_FB_GetCmap(MI_U8 u8FbId, MI_FB_Cmap_t *pstCmap)
{
    MI_S32            s32Ret = MI_SUCCESS;
    MI_FB_IoctlCmap_t stIoctlCmap;
    MI_PHY            phyMiuBusAddr = 0;
    MI_U32            u32Size       = 0;
    MI_U8 *           pu8Data       = NULL;
    MI_U32            u32Offset     = pstCmap->u32Len;

    if (pstCmap->pu16Transp)
    {
        u32Size = u32Offset * 4 * sizeof(MI_U16);
    }
    else
    {
        u32Size = u32Offset * 3 * sizeof(MI_U16);
    }
    CamOsMemset(&stIoctlCmap, 0, sizeof(MI_FB_IoctlCmap_t));
    stIoctlCmap.u8FbId = u8FbId;
    CamOsMemcpy(&stIoctlCmap.stCmap, pstCmap, sizeof(MI_FB_Cmap_t));
    s32Ret = _MI_FB_AllocMem(u32Size, &phyMiuBusAddr, &pu8Data);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    stIoctlCmap.stCmap._pu64ReservedRed   = phyMiuBusAddr;
    stIoctlCmap.stCmap._pu64ReservedGreen = phyMiuBusAddr + u32Offset * sizeof(MI_U16);
    stIoctlCmap.stCmap._pu64ReservedBlue  = phyMiuBusAddr + u32Offset * 2 * sizeof(MI_U16);
    if (pstCmap->pu16Transp)
    {
        stIoctlCmap.stCmap._pu64ReservedTransp = phyMiuBusAddr + u32Offset * 3 * sizeof(MI_U16);
    }
    s32Ret = MI_FB_SysCallRoute(MI_FB_GET_CMAP, &stIoctlCmap);
    if (s32Ret == MI_SUCCESS)
    {
        CamOsMemcpy(pstCmap->pu16Red, pu8Data, u32Offset * sizeof(MI_U16));
        CamOsMemcpy(pstCmap->pu16Green, pu8Data + u32Offset * sizeof(MI_U16), u32Offset * sizeof(MI_U16));
        CamOsMemcpy(pstCmap->pu16Blue, pu8Data + u32Offset * 2 * sizeof(MI_U16), u32Offset * sizeof(MI_U16));
        if (pstCmap->pu16Transp)
        {
            CamOsMemcpy(pstCmap->pu16Transp, pu8Data + u32Offset * 3 * sizeof(MI_U16), u32Offset * sizeof(MI_U16));
        }
    }
    _MI_FB_ReleaseMem(phyMiuBusAddr, pu8Data, u32Size);
    return s32Ret;
}

MI_S32 MI_FB_GetShow(MI_U8 u8FbId, MI_BOOL *pbShown)
{
    MI_S32            s32Ret = MI_SUCCESS;
    MI_FB_IoctlShow_t stIoctlShow;

    CamOsMemset(&stIoctlShow, 0, sizeof(MI_FB_IoctlShow_t));
    stIoctlShow.u8FbId = u8FbId;
    s32Ret             = MI_FB_SysCallRoute(MI_FB_GET_SHOW, &stIoctlShow);
    if (s32Ret == MI_SUCCESS)
    {
        *pbShown = stIoctlShow.bShown;
    }
    return s32Ret;
}

MI_S32 MI_FB_SetShow(MI_U8 u8FbId, MI_BOOL bShown)
{
    MI_S32            s32Ret = MI_SUCCESS;
    MI_FB_IoctlShow_t stIoctlShow;

    CamOsMemset(&stIoctlShow, 0, sizeof(MI_FB_IoctlShow_t));
    stIoctlShow.u8FbId = u8FbId;
    stIoctlShow.bShown = bShown;
    s32Ret             = MI_FB_SysCallRoute(MI_FB_SET_SHOW, &stIoctlShow);
    return s32Ret;
}

MI_S32 MI_FB_GetCompressionInfo(MI_U8 u8FbId, MI_FB_Compression_t *pstCompression)
{
    MI_S32                   s32Ret = MI_SUCCESS;
    MI_FB_IoctlCompression_t stIoctlCompression;

    CamOsMemset(&stIoctlCompression, 0, sizeof(MI_FB_IoctlCompression_t));
    stIoctlCompression.u8FbId        = u8FbId;
    stIoctlCompression.stCompression = *pstCompression;
    s32Ret                           = MI_FB_SysCallRoute(MI_FB_GET_COMPRESSIONINFO, &stIoctlCompression);
    if (s32Ret == MI_SUCCESS)
    {
        CamOsMemcpy(pstCompression, &stIoctlCompression.stCompression, sizeof(MI_FB_Compression_t));
    }
    return s32Ret;
}

MI_S32 MI_FB_SetCompressionInfo(MI_U8 u8FbId, MI_FB_Compression_t *pstCompression)
{
    MI_S32                   s32Ret = MI_SUCCESS;
    MI_FB_IoctlCompression_t stIoctlCompression;

    CamOsMemset(&stIoctlCompression, 0, sizeof(MI_FB_IoctlCompression_t));
    stIoctlCompression.u8FbId        = u8FbId;
    stIoctlCompression.stCompression = *pstCompression;
    s32Ret                           = MI_FB_SysCallRoute(MI_FB_SET_COMPRESSIONINFO, &stIoctlCompression);
    return s32Ret;
}
