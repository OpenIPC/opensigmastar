#include <linux/ioctl.h>
#include <linux/string.h>
#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "internal/kernel/mi_common_internal.h"
#include "internal/kernel/mi_device.h"
#include "mi_fb_datatype.h"
#include "fb_ioctl.h"

#define TRUE  1

typedef struct
{
    MI_U16 u16SocId;
    int s32Len;
    MI_U64 u64Arg;
} MI_FB_KapiArg_t;

MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction_fb(int cmd) __attribute__((weak));
MI_S32 MI_DEVICE_Ioctl_KAPI(MI_ModuleId_e eModuleId, MI_U32 u32Cmd, void *pArg) __attribute__((weak));

#define FB_IOCTL(cmd, pstArg)                                                                                            \
    ({                                                                                                                   \
        MI_S32          _s32Ret = MI_ERR_FB_UNEXIST;                                                                     \
        MI_FB_KapiArg_t _stArg  = {.u16SocId = 0, .s32Len = sizeof(*(pstArg)), .u64Arg = (unsigned long)(pstArg)};       \
        if (MI_DEVICE_WrapperFunction_fb)                                                                                \
        {                                                                                                                \
            MI_DEVICE_Context_t _env;                                                                                    \
            memset(&_env, 0, sizeof(_env));                                                                              \
            _s32Ret = MI_DEVICE_WrapperFunction_fb(cmd)(&_env, pstArg);                                                  \
            if (_env.pstRwsem)                                                                                           \
            {                                                                                                            \
                if (_env.bRwsem)                                                                                         \
                    CamOsRwsemUpWrite(_env.pstRwsem);                                                                    \
                else                                                                                                     \
                    CamOsRwsemUpRead(_env.pstRwsem);                                                                     \
            }                                                                                                            \
        }                                                                                                                \
        else if (MI_DEVICE_Ioctl_KAPI)                                                                                   \
        {                                                                                                                \
            _s32Ret = MI_DEVICE_Ioctl_KAPI(E_MI_MODULE_ID_FB, cmd, &_stArg);                                             \
            if (_s32Ret != 0)                                                                                            \
                CamOsPrintf(KERN_WARNING "[mod:%d] failed to ioctl, cmd:%d\n", E_MI_MODULE_ID_FB, _IOC_NR(cmd));         \
        }                                                                                                                \
        else                                                                                                             \
            CamOsPrintf(KERN_ERR "No find symbol \"MI_DEVICE_Ioctl_KAPI\" or \"MI_DEVICE_WrapperFunction_fb\"");          \
        _s32Ret;                                                                                                         \
    })

MI_S32 MI_FB_Init(void)
{
    MI_S32 MVar2;
    MI_U32 u32DummyValue;

    u32DummyValue = 0;
    MVar2 = FB_IOCTL(0x40046900, &u32DummyValue);
    return MVar2;
}

MI_S32 MI_FB_DeInit(void)
{
    MI_S32 MVar2;
    MI_U32 u32DummyValue;

    u32DummyValue = 0;
    MVar2 = FB_IOCTL(0x40046901, &u32DummyValue);
    return MVar2;
}

MI_S32 MI_FB_Open(MI_U8 u8FbId)
{
    MI_U8 u8Id = u8FbId;

    return FB_IOCTL(0x40016902, &u8Id);
}

MI_S32 MI_FB_Close(MI_U8 u8FbId)
{
    MI_U8 u8Id = u8FbId;

    return FB_IOCTL(0x40016903, &u8Id);
}

MI_S32 MI_FB_Mmap(MI_U8 u8FbId, MI_U32 u32Size, void **pVirAddr)
{
    MI_S32 MVar2;
    MI_FB_IoctlMmap_t stIoctlMmap;

    CamOsMemset(&stIoctlMmap,0,0xc);
    stIoctlMmap.u8FbId = u8FbId;
    stIoctlMmap.u32Size = u32Size;
    MVar2 = FB_IOCTL(0xc00c6904, &stIoctlMmap);
    *pVirAddr = stIoctlMmap.pVirAddr;
    return MVar2;
}

MI_S32 MI_FB_PanDisplay(MI_U8 u8FbId, MI_FB_VarScreenInfo_t *pstVarScreenInfo)
{
    MI_S32 MVar2;
    MI_FB_IoctlPanDisplay_t stIoctlPanDisplay;

    CamOsMemset(&stIoctlPanDisplay,0,0x70);
    stIoctlPanDisplay.u8FbId = u8FbId;
    CamOsMemcpy(&stIoctlPanDisplay.stVarScreenInfo,pstVarScreenInfo,0x6c);
    MVar2 = FB_IOCTL(0x40706905, &stIoctlPanDisplay);
    return MVar2;
}

MI_S32 MI_FB_WaitForVsync(MI_U8 u8FbId)
{
    MI_U8 u8Id = u8FbId;

    return FB_IOCTL(0x40016906, &u8Id);
}

MI_S32 MI_FB_GetVarScreenInfo(MI_U8 u8FbId, MI_FB_VarScreenInfo_t *pstVarScreenInfo)
{
    int iVar2;
    MI_FB_IoctlVarScreenInfo_t stIoctlVarScreenInfo;

    CamOsMemset(&stIoctlVarScreenInfo,0,0x70);
    stIoctlVarScreenInfo.u8FbId = u8FbId;
    iVar2 = FB_IOCTL(0xc0706907, &stIoctlVarScreenInfo);
    if (iVar2 == 0)
    {
        iVar2 = 0;
        CamOsMemcpy(pstVarScreenInfo,&stIoctlVarScreenInfo.stVarScreenInfo,0x6c);
    }
    return iVar2;
}

MI_S32 MI_FB_SetVarScreenInfo(MI_U8 u8FbId, MI_FB_VarScreenInfo_t *pstVarScreenInfo)
{
    MI_S32 MVar2;
    MI_FB_IoctlVarScreenInfo_t stIoctlVarScreenInfo;

    CamOsMemset(&stIoctlVarScreenInfo,0,0x70);
    stIoctlVarScreenInfo.u8FbId = u8FbId;
    CamOsMemcpy(&stIoctlVarScreenInfo.stVarScreenInfo,pstVarScreenInfo,0x6c);
    MVar2 = FB_IOCTL(0x40706908, &stIoctlVarScreenInfo);
    return MVar2;
}

MI_S32 MI_FB_GetFixScreenInfo(MI_U8 u8FbId, MI_FB_FixScreenInfo_t *pstFixScreenInfo)
{
    int iVar2;
    MI_FB_IoctlFixScreenInfo_t stIoctlFixScreenInfo;

    CamOsMemset(&stIoctlFixScreenInfo,0,0x58);
    stIoctlFixScreenInfo.u8FbId = u8FbId;
    iVar2 = FB_IOCTL(0xc0586909, &stIoctlFixScreenInfo);
    if (iVar2 == 0)
    {
        iVar2 = 0;
        CamOsMemcpy(pstFixScreenInfo,&stIoctlFixScreenInfo.stFixScreenInfo,0x50);
    }
    return iVar2;
}

MI_S32 MI_FB_Munmap(MI_U8 u8FbId, void *pVirAddr, MI_U32 u32Size)
{
    MI_S32 MVar2;
    MI_FB_IoctlMunmap_t stIoctlMunmap;

    CamOsMemset(&stIoctlMunmap,0,0xc);
    stIoctlMunmap.u8FbId = u8FbId;
    stIoctlMunmap.u32Size = u32Size;
    stIoctlMunmap.pVirAddr = pVirAddr;
    MVar2 = FB_IOCTL(0x400c690a, &stIoctlMunmap);
    return MVar2;
}

MI_S32 MI_FB_GetScreenLocation(MI_U8 u8FbId, MI_FB_Rectangle_t *pstWinRect)
{
    int iVar2;
    MI_FB_IoctlWinRect_t stIoctlWinRect;

    CamOsMemset(&stIoctlWinRect,0,10);
    stIoctlWinRect.u8FbId = u8FbId;
    iVar2 = FB_IOCTL(0xc00a690b, &stIoctlWinRect);
    if (iVar2 == 0)
    {
        iVar2 = 0;
        CamOsMemcpy(pstWinRect,&stIoctlWinRect.stWinRect,8);
    }
    return iVar2;
}

MI_S32 MI_FB_SetScreenLocation(MI_U8 u8FbId, MI_FB_Rectangle_t *pstWinRect)
{
    MI_S32 MVar2;
    MI_FB_IoctlWinRect_t stIoctlWinRect;

    CamOsMemset(&stIoctlWinRect,0,10);
    stIoctlWinRect.u8FbId = u8FbId;
    CamOsMemcpy(&stIoctlWinRect.stWinRect,pstWinRect,8);
    MVar2 = FB_IOCTL(0x400a690c, &stIoctlWinRect);
    return MVar2;
}

MI_S32 MI_FB_GetDisplayLayerAttr(MI_U8 u8FbId, MI_FB_DisplayLayerAttr_t *pstDisplayLayerAttr)
{
    int iVar2;
    MI_FB_IoctlDisplayLayerAttr_t stIoctlDisplayLayerAttr;

    CamOsMemset(&stIoctlDisplayLayerAttr,0,0x38);
    stIoctlDisplayLayerAttr.u8FbId = u8FbId;
    iVar2 = FB_IOCTL(0xc038690d, &stIoctlDisplayLayerAttr);
    if (iVar2 == 0)
    {
        iVar2 = 0;
        CamOsMemcpy(pstDisplayLayerAttr,&stIoctlDisplayLayerAttr.stDisplayLayerAttr,0x34);
    }
    return iVar2;
}

MI_S32 MI_FB_SetDisplayLayerAttr(MI_U8 u8FbId, MI_FB_DisplayLayerAttr_t *pstDisplayLayerAttr)
{
    MI_S32 MVar2;
    MI_FB_IoctlDisplayLayerAttr_t stIoctlDisplayLayerAttr;

    CamOsMemset(&stIoctlDisplayLayerAttr,0,0x38);
    stIoctlDisplayLayerAttr.u8FbId = u8FbId;
    CamOsMemcpy(&stIoctlDisplayLayerAttr.stDisplayLayerAttr,pstDisplayLayerAttr,0x34);
    MVar2 = FB_IOCTL(0x4038690e, &stIoctlDisplayLayerAttr);
    return MVar2;
}

MI_S32 MI_FB_GetCursorAttr(MI_U8 u8FbId, MI_FB_CursorAttr_t *pstCursorAttr)
{
    int iVar2;
    MI_FB_IoctlCursorAttr_t stIoctlCursorAttr;

    CamOsMemset(&stIoctlCursorAttr,0,0x48);
    stIoctlCursorAttr.u8FbId = u8FbId;
    iVar2 = FB_IOCTL(0xc048690f, &stIoctlCursorAttr);
    if (iVar2 == 0)
    {
        iVar2 = 0;
        CamOsMemcpy(pstCursorAttr,&stIoctlCursorAttr.stCursorAttr,0x40);
    }
    return iVar2;
}

static MI_U16 _MI_FB_GetBytesPerPixel(MI_FB_ColorFmt_e eColorFmt)
{
    switch (eColorFmt)
    {
        case E_MI_FB_COLOR_FMT_RGB565:
        case E_MI_FB_COLOR_FMT_ARGB4444:
        case E_MI_FB_COLOR_FMT_ARGB1555:
        case E_MI_FB_COLOR_FMT_YUV422:
            return 2;
        default:
            return 0xffff;
        case E_MI_FB_COLOR_FMT_I8:
            return 1;
        case E_MI_FB_COLOR_FMT_ARGB8888:
            return 4;
    }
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
    if (pu8Addr != NULL)
        CamOsMemUnmap(pu8Addr,u32Len);
    if (phyAddr != 0)
    {
        CamOsContiguousMemRelease(phyAddr);
        return;
    }
}

MI_S32 MI_FB_SetCursorAttr(MI_U8 u8FbId, MI_FB_CursorAttr_t *pstCursorAttr)
{
    MI_U16 MVar1;
    MI_U32 MVar2;
    MI_S32 MVar3;
    MI_U32 MVar5;
    MI_U8 *pu8Data;
    MI_PHY phyMiuBusAddr;

    MI_FB_IoctlCursorAttr_t stIoctlCursorAttr;
    MVar5 = pstCursorAttr->stCursorImageInfo.u32Height;
    MVar2 = pstCursorAttr->stCursorImageInfo.u32Pitch;
    pu8Data = NULL;
    phyMiuBusAddr = 0;
    MVar1 = _MI_FB_GetBytesPerPixel(pstCursorAttr->stCursorImageInfo.eColorFmt);
    MVar2 = (u32)MVar1 * MVar2 * MVar5;
    CamOsMemset(&stIoctlCursorAttr,0,0x48);
    stIoctlCursorAttr.u8FbId = u8FbId;
    CamOsMemcpy(&stIoctlCursorAttr.stCursorAttr,pstCursorAttr,0x40);
    if ((int)((u32)pstCursorAttr->u16CursorAttrMask << 0x1f) < 0)
    {
        MVar3 = _MI_FB_AllocMem(MVar2,&phyMiuBusAddr,&pu8Data);
        if (MVar3 != 0)
            return MVar3;
        CamOsCopyFromUpperLayer(pu8Data,pstCursorAttr->stCursorImageInfo.data,MVar2);
        CamOsMemFlush(pu8Data,MVar2);
        stIoctlCursorAttr.stCursorAttr.stCursorImageInfo._p64Reserved = phyMiuBusAddr;
    }
    MVar3 = FB_IOCTL(0x40486910, &stIoctlCursorAttr);
    _MI_FB_ReleaseMem(phyMiuBusAddr,pu8Data,MVar2);
    return MVar3;
}

MI_S32 MI_FB_GetAlpha(MI_U8 u8FbId, MI_FB_GlobalAlpha_t *pstAlpha)
{
    int iVar2;
    MI_FB_IoctlAlpha_t stIoctlAlpha;

    CamOsMemset(&stIoctlAlpha,0,10);
    stIoctlAlpha.u8FbId = u8FbId;
    iVar2 = FB_IOCTL(0xc00a6911, &stIoctlAlpha);
    if (iVar2 == 0)
    {
        iVar2 = 0;
        CamOsMemcpy(pstAlpha,&stIoctlAlpha.stAlpha,8);
    }
    return iVar2;
}

MI_S32 MI_FB_SetAlpha(MI_U8 u8FbId, MI_FB_GlobalAlpha_t *pstAlpha)
{
    MI_S32 MVar2;
    MI_FB_IoctlAlpha_t stIoctlAlpha;

    CamOsMemset(&stIoctlAlpha,0,10);
    stIoctlAlpha.u8FbId = u8FbId;
    CamOsMemcpy(&stIoctlAlpha.stAlpha,pstAlpha,8);
    MVar2 = FB_IOCTL(0x400a6912, &stIoctlAlpha);
    return MVar2;
}

MI_S32 MI_FB_GetColorKey(MI_U8 u8FbId, MI_FB_ColorKey_t *pstClrKey)
{
    int iVar2;
    MI_FB_IoctlClrKey_t stIoctlClrKey;

    CamOsMemset(&stIoctlClrKey,0,5);
    stIoctlClrKey.u8FbId = u8FbId;
    iVar2 = FB_IOCTL(0xc0056913, &stIoctlClrKey);
    if (iVar2 == 0)
    {
        iVar2 = 0;
        CamOsMemcpy(pstClrKey,&stIoctlClrKey.stClrKey,4);
    }
    return iVar2;
}

MI_S32 MI_FB_SetColorKey(MI_U8 u8FbId, MI_FB_ColorKey_t *pstClrKey)
{
    MI_S32 MVar2;
    MI_FB_IoctlClrKey_t stIoctlClrKey;

    CamOsMemset(&stIoctlClrKey,0,5);
    stIoctlClrKey.u8FbId = u8FbId;
    CamOsMemcpy(&stIoctlClrKey.stClrKey,pstClrKey,4);
    MVar2 = FB_IOCTL(0x40056914, &stIoctlClrKey);
    return MVar2;
}

MI_S32 MI_FB_SetCmap(MI_U8 u8FbId, MI_FB_Cmap_t *pstCmap)
{
    MI_S32 MVar1;
    MI_U32 MVar3;
    MI_U32 u32Len;
    u32 p2;
    MI_U8 *pu8Data;
    MI_PHY phyMiuBusAddr;

    MI_FB_IoctlCmap_t stIoctlCmap;
    MVar3 = pstCmap->u32Len;
    phyMiuBusAddr = 0;
    pu8Data = NULL;
    if (pstCmap->pu16Transp == NULL)
    {
        u32Len = MVar3 * 6;
    }
    else
        u32Len = MVar3 << 3;
    CamOsMemset(&stIoctlCmap,0,0x30);
    stIoctlCmap.u8FbId = u8FbId;
    CamOsMemcpy(&stIoctlCmap.stCmap,pstCmap,0x28);
    MVar1 = _MI_FB_AllocMem(u32Len,&phyMiuBusAddr,&pu8Data);
    if (MVar1 == 0)
    {
        p2 = MVar3 * 2;
        CamOsMemcpy(pu8Data,pstCmap->pu16Red,p2);
        CamOsMemcpy(pu8Data + p2,pstCmap->pu16Green,p2);
        CamOsMemcpy(pu8Data + MVar3 * 4,pstCmap->pu16Blue,p2);
        if (pstCmap->pu16Transp != NULL)
            CamOsMemcpy(pu8Data + MVar3 * 6,pstCmap->pu16Transp,p2);
        CamOsMemFlush(pu8Data,u32Len);
        stIoctlCmap.stCmap._pu64ReservedGreen = phyMiuBusAddr + p2;
        stIoctlCmap.stCmap._pu64ReservedBlue = phyMiuBusAddr + MVar3 * 4;
        stIoctlCmap.stCmap._pu64ReservedRed = phyMiuBusAddr;
        if (pstCmap->pu16Transp != NULL)
        {
            stIoctlCmap.stCmap._pu64ReservedTransp = phyMiuBusAddr + MVar3 * 6;
        }
        MVar1 = FB_IOCTL(0x40306915, &stIoctlCmap);
        _MI_FB_ReleaseMem(phyMiuBusAddr,pu8Data,u32Len);
    }
    return MVar1;
}

MI_S32 MI_FB_GetCmap(MI_U8 u8FbId, MI_FB_Cmap_t *pstCmap)
{
    MI_S32 MVar1;
    MI_S32 MVar3;
    MI_U32 MVar4;
    u32 p2;
    MI_U32 u32Len;
    MI_U8 *pu8Data;
    MI_PHY phyMiuBusAddr;

    MI_FB_IoctlCmap_t stIoctlCmap;
    MVar4 = pstCmap->u32Len;
    phyMiuBusAddr = 0;
    pu8Data = NULL;
    if (pstCmap->pu16Transp == NULL)
    {
        u32Len = MVar4 * 6;
    }
    else
        u32Len = MVar4 << 3;
    CamOsMemset(&stIoctlCmap,0,0x30);
    stIoctlCmap.u8FbId = u8FbId;
    CamOsMemcpy(&stIoctlCmap.stCmap,pstCmap,0x28);
    MVar1 = _MI_FB_AllocMem(u32Len,&phyMiuBusAddr,&pu8Data);
    MVar3 = MVar1;
    if (MVar1 == 0)
    {
        p2 = MVar4 * 2;
        stIoctlCmap.stCmap._pu64ReservedGreen = phyMiuBusAddr + p2;
        stIoctlCmap.stCmap._pu64ReservedBlue = phyMiuBusAddr + MVar4 * 4;
        stIoctlCmap.stCmap._pu64ReservedRed = phyMiuBusAddr;
        if (pstCmap->pu16Transp != NULL)
        {
            stIoctlCmap.stCmap._pu64ReservedTransp = phyMiuBusAddr + MVar4 * 6;
        }
        MVar3 = FB_IOCTL(0xc0306916, &stIoctlCmap);
        if (MVar3 == 0)
        {
            CamOsMemcpy(pstCmap->pu16Red,pu8Data,p2);
            CamOsMemcpy(pstCmap->pu16Green,pu8Data + p2,p2);
            CamOsMemcpy(pstCmap->pu16Blue,pu8Data + MVar4 * 4,p2);
            MVar3 = MVar1;
            if (pstCmap->pu16Transp != NULL)
                CamOsMemcpy(pstCmap->pu16Transp,pu8Data + MVar4 * 6,p2);
        }
        _MI_FB_ReleaseMem(phyMiuBusAddr,pu8Data,u32Len);
    }
    return MVar3;
}

MI_S32 MI_FB_GetShow(MI_U8 u8FbId, MI_BOOL *pbShown)
{
    int iVar2;
    MI_FB_IoctlShow_t stIoctlShow;

    CamOsMemset(&stIoctlShow,0,2);
    stIoctlShow.u8FbId = u8FbId;
    iVar2 = FB_IOCTL(0xc0026917, &stIoctlShow);
    if (iVar2 == 0)
    {
        iVar2 = 0;
        *pbShown = stIoctlShow.bShown;
    }
    return iVar2;
}

MI_S32 MI_FB_SetShow(MI_U8 u8FbId, MI_BOOL bShown)
{
    MI_S32 MVar2;
    MI_FB_IoctlShow_t stIoctlShow;

    CamOsMemset(&stIoctlShow,0,2);
    stIoctlShow.u8FbId = u8FbId;
    stIoctlShow.bShown = bShown;
    MVar2 = FB_IOCTL(0x40026918, &stIoctlShow);
    return MVar2;
}

MI_S32 MI_FB_GetCompressionInfo(MI_U8 u8FbId, MI_FB_Compression_t *pstCompression)
{
    int iVar2;
    MI_FB_IoctlCompression_t stIoctlCompression;

    CamOsMemset(&stIoctlCompression,0,0x10);
    stIoctlCompression.stCompression.bEnable = pstCompression->bEnable;
    stIoctlCompression.stCompression.bBlockSplit = pstCompression->bBlockSplit;
    stIoctlCompression.stCompression.bColorTransform = pstCompression->bColorTransform;
    *(u8 *)((char *)&stIoctlCompression.stCompression + 3) = *((u8 *)pstCompression + 0x3);
    stIoctlCompression.stCompression.eColorFmt = pstCompression->eColorFmt;
    stIoctlCompression.stCompression.u16Width = pstCompression->u16Width;
    stIoctlCompression.stCompression.u16Height = pstCompression->u16Height;
    stIoctlCompression.u8FbId = u8FbId;
    iVar2 = FB_IOCTL(0xc010691a, &stIoctlCompression);
    if (iVar2 == 0)
    {
        iVar2 = 0;
        CamOsMemcpy(pstCompression,&stIoctlCompression.stCompression,0xc);
    }
    return iVar2;
}

MI_S32 MI_FB_SetCompressionInfo(MI_U8 u8FbId, MI_FB_Compression_t *pstCompression)
{
    MI_S32 MVar2;
    MI_FB_IoctlCompression_t stIoctlCompression;

    CamOsMemset(&stIoctlCompression,0,0x10);
    stIoctlCompression.stCompression.bEnable = pstCompression->bEnable;
    stIoctlCompression.stCompression.bBlockSplit = pstCompression->bBlockSplit;
    stIoctlCompression.stCompression.bColorTransform = pstCompression->bColorTransform;
    *(u8 *)((char *)&stIoctlCompression.stCompression + 3) = *((u8 *)pstCompression + 0x3);
    stIoctlCompression.stCompression.eColorFmt = pstCompression->eColorFmt;
    stIoctlCompression.stCompression.u16Width = pstCompression->u16Width;
    stIoctlCompression.stCompression.u16Height = pstCompression->u16Height;
    stIoctlCompression.u8FbId = u8FbId;
    MVar2 = FB_IOCTL(0x40106919, &stIoctlCompression);
    return MVar2;
}
