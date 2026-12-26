#include "cam_os_wrapper.h"
#include "mi_common_cjson.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_common_modparam.h"
#include "mi_fb_datatype.h"
#include "mi_fb_impl.h"
#include "mi_fb_impl_datatype.h"
#include "mi_fb_macros.h"
#include "mi_fb_normal.h"
#include "mi_fb_video.h"
#include "mi_sys_internal.h"

#define MI_FB_VISUAL_TRUECOLOR   2
#define MI_FB_VISUAL_PSEUDOCOLOR 3

#define MI_FB_MMIO_START 0x08000000
#define MI_FB_MMIO_LEN   0x10000000
#define MI_FB_MEM_ALIGN  4096
#define MI_FB_CMAP_LEN   256

cJSON *MI_COMMON_CJSON_GetCustomerCjson(const char *path);

MI_FB_IMPL_ModInfo_t g_stFbModInfo;
MI_U8 *gp_u8defaultMmaHeapName = "mma_heap_fb";
MI_U8 g_au8ReservedMemName[128] = "fb";
MI_BOOL g_bKeepBootlogo;

static MI_PHY _MI_FB_IMPL_AllocScreenMem(MI_U8 u8FbId, MI_U32 u32MemLen)
{
    mi_sys_AllocInfo_t stAllocInfo    = {0};
    MI_PHY             phyAddr        = 0;
    MI_SYS_DRV_HANDLE  miSysDrvHandle = g_stFbModInfo.ppstDevice[u8FbId]->hFbModHandle;

    stAllocInfo.u32Align = MI_FB_MEM_ALIGN;
    if (g_miSysInternalApis.mi_sys_PrivateDevChnHeapAlloc2(miSysDrvHandle, 0, gp_u8defaultMmaHeapName, "MI_FB", u32MemLen, &phyAddr, &stAllocInfo) != MI_SUCCESS)
    {
        DBG_WRN(53, "alloc memory from heap:\"%s\" failed, size:%d. Try alloc from default mma heap.\n", gp_u8defaultMmaHeapName, u32MemLen);
        if (g_miSysInternalApis.mi_sys_PrivateDevChnHeapAlloc2(miSysDrvHandle, 0, NULL, "MI_FB", u32MemLen, &phyAddr, &stAllocInfo) != MI_SUCCESS)
        {
            DBG_ERR(59, "alloc memory failed, size:%d", u32MemLen);
            return 0;
        }
    }
    return phyAddr;
}

static MI_S32 _MI_FB_IMPL_ReleaseScreenMem(MI_FB_IMPL_Device_t *pstDevice, MI_PHY phyAddr)
{
    if (g_miSysInternalApis.mi_sys_PrivateDevChnHeapFree(pstDevice->hFbModHandle, -1, phyAddr) != MI_SUCCESS)
    {
        DBG_ERR(70, "release memory(%llx) failed\n", phyAddr);
        return MI_ERR_FB_BADADDR;
    }
    return MI_SUCCESS;
}

static MI_FB_ColorFmt_e _MI_FB_IMPL_GetClrFmt(MI_FB_VarScreenInfo_t *pstVarScreenInfo)
{
    MI_FB_ColorFmt_e eColorFmt = E_MI_FB_COLOR_FMT_INVALID;

    switch (pstVarScreenInfo->u32BitsPerPixel)
    {
        case 2:
            pstVarScreenInfo->stBitFieldRed.u32Offset    = 0;
            pstVarScreenInfo->stBitFieldRed.u32Length    = 2;
            pstVarScreenInfo->stBitFieldGreen.u32Offset  = 0;
            pstVarScreenInfo->stBitFieldGreen.u32Length  = 2;
            pstVarScreenInfo->stBitFieldBlue.u32Offset   = 0;
            pstVarScreenInfo->stBitFieldBlue.u32Length   = 2;
            pstVarScreenInfo->stBitFieldTransp.u32Offset = 0;
            pstVarScreenInfo->stBitFieldTransp.u32Length = 0;
            eColorFmt = E_MI_FB_COLOR_FMT_I2;
            break;
        case 4:
            pstVarScreenInfo->stBitFieldRed.u32Offset    = 0;
            pstVarScreenInfo->stBitFieldRed.u32Length    = 4;
            pstVarScreenInfo->stBitFieldGreen.u32Offset  = 0;
            pstVarScreenInfo->stBitFieldGreen.u32Length  = 4;
            pstVarScreenInfo->stBitFieldBlue.u32Offset   = 0;
            pstVarScreenInfo->stBitFieldBlue.u32Length   = 4;
            pstVarScreenInfo->stBitFieldTransp.u32Offset = 0;
            pstVarScreenInfo->stBitFieldTransp.u32Length = 0;
            eColorFmt = E_MI_FB_COLOR_FMT_I4;
            break;
        case 1:
        case 8:
            pstVarScreenInfo->stBitFieldRed.u32Offset    = 0;
            pstVarScreenInfo->stBitFieldRed.u32Length    = 8;
            pstVarScreenInfo->stBitFieldGreen.u32Offset  = 0;
            pstVarScreenInfo->stBitFieldGreen.u32Length  = 8;
            pstVarScreenInfo->stBitFieldBlue.u32Offset   = 0;
            pstVarScreenInfo->stBitFieldBlue.u32Length   = 8;
            pstVarScreenInfo->stBitFieldTransp.u32Offset = 0;
            pstVarScreenInfo->stBitFieldTransp.u32Length = 0;
            eColorFmt = E_MI_FB_COLOR_FMT_I8;
            break;
        case 16:
            if (pstVarScreenInfo->stBitFieldTransp.u32Length && pstVarScreenInfo->stBitFieldTransp.u32Offset == 15)
            {
                pstVarScreenInfo->stBitFieldBlue.u32Offset   = 0;
                pstVarScreenInfo->stBitFieldBlue.u32Length   = 5;
                pstVarScreenInfo->stBitFieldGreen.u32Offset  = 5;
                pstVarScreenInfo->stBitFieldGreen.u32Length  = 5;
                pstVarScreenInfo->stBitFieldRed.u32Offset    = 10;
                pstVarScreenInfo->stBitFieldRed.u32Length    = 5;
                pstVarScreenInfo->stBitFieldTransp.u32Offset = 15;
                pstVarScreenInfo->stBitFieldTransp.u32Length = 1;
                eColorFmt = E_MI_FB_COLOR_FMT_ARGB1555;
            }
            else if (pstVarScreenInfo->stBitFieldTransp.u32Length && pstVarScreenInfo->stBitFieldTransp.u32Offset == 12)
            {
                pstVarScreenInfo->stBitFieldBlue.u32Offset   = 0;
                pstVarScreenInfo->stBitFieldBlue.u32Length   = 4;
                pstVarScreenInfo->stBitFieldGreen.u32Offset  = 4;
                pstVarScreenInfo->stBitFieldGreen.u32Length  = 4;
                pstVarScreenInfo->stBitFieldRed.u32Offset    = 8;
                pstVarScreenInfo->stBitFieldRed.u32Length    = 4;
                pstVarScreenInfo->stBitFieldTransp.u32Offset = 12;
                pstVarScreenInfo->stBitFieldTransp.u32Length = 4;
                eColorFmt = E_MI_FB_COLOR_FMT_ARGB4444;
            }
            else
            {
                pstVarScreenInfo->stBitFieldBlue.u32Offset   = 0;
                pstVarScreenInfo->stBitFieldBlue.u32Length   = 5;
                pstVarScreenInfo->stBitFieldGreen.u32Offset  = 5;
                pstVarScreenInfo->stBitFieldGreen.u32Length  = 6;
                pstVarScreenInfo->stBitFieldRed.u32Offset    = 11;
                pstVarScreenInfo->stBitFieldRed.u32Length    = 5;
                pstVarScreenInfo->stBitFieldTransp.u32Offset = 0;
                pstVarScreenInfo->stBitFieldTransp.u32Length = 0;
                eColorFmt = E_MI_FB_COLOR_FMT_RGB565;
            }
            break;
        case 32:
            pstVarScreenInfo->stBitFieldBlue.u32Offset   = 0;
            pstVarScreenInfo->stBitFieldBlue.u32Length   = 8;
            pstVarScreenInfo->stBitFieldGreen.u32Offset  = 8;
            pstVarScreenInfo->stBitFieldGreen.u32Length  = 8;
            pstVarScreenInfo->stBitFieldRed.u32Offset    = 16;
            pstVarScreenInfo->stBitFieldRed.u32Length    = 8;
            pstVarScreenInfo->stBitFieldTransp.u32Offset = 24;
            pstVarScreenInfo->stBitFieldTransp.u32Length = 8;
            eColorFmt = E_MI_FB_COLOR_FMT_ARGB8888;
            break;
        default:
            break;
    }
    pstVarScreenInfo->stBitFieldRed.u32MsbRight    = 0;
    pstVarScreenInfo->stBitFieldGreen.u32MsbRight  = 0;
    pstVarScreenInfo->stBitFieldBlue.u32MsbRight   = 0;
    pstVarScreenInfo->stBitFieldTransp.u32MsbRight = 0;
    return eColorFmt;
}

static void _MI_FB_IMPL_SetVisualMode(MI_U32 u32BitsPerPixel, MI_FB_FixScreenInfo_t *pstFixScreenInfo)
{
    switch (u32BitsPerPixel)
    {
        case 16:
        case 32:
            pstFixScreenInfo->u32Visual = MI_FB_VISUAL_TRUECOLOR;
            break;
        default:
            pstFixScreenInfo->u32Visual = MI_FB_VISUAL_PSEUDOCOLOR;
            break;
    }
}

static void _MI_FB_IMPL_SetBitfield(MI_FB_ColorFmt_e eColorFmt, MI_FB_VarScreenInfo_t *pstVarScreenInfo)
{
    switch (eColorFmt)
    {
        case E_MI_FB_COLOR_FMT_RGB565:
            pstVarScreenInfo->stBitFieldBlue.u32Offset   = 0;
            pstVarScreenInfo->stBitFieldBlue.u32Length   = 5;
            pstVarScreenInfo->stBitFieldGreen.u32Offset  = 5;
            pstVarScreenInfo->stBitFieldGreen.u32Length  = 6;
            pstVarScreenInfo->stBitFieldRed.u32Offset    = 11;
            pstVarScreenInfo->stBitFieldRed.u32Length    = 5;
            pstVarScreenInfo->stBitFieldTransp.u32Offset = 0;
            pstVarScreenInfo->stBitFieldTransp.u32Length = 0;
            break;
        case E_MI_FB_COLOR_FMT_ARGB4444:
            pstVarScreenInfo->stBitFieldBlue.u32Offset   = 0;
            pstVarScreenInfo->stBitFieldBlue.u32Length   = 4;
            pstVarScreenInfo->stBitFieldGreen.u32Offset  = 4;
            pstVarScreenInfo->stBitFieldGreen.u32Length  = 4;
            pstVarScreenInfo->stBitFieldRed.u32Offset    = 8;
            pstVarScreenInfo->stBitFieldRed.u32Length    = 4;
            pstVarScreenInfo->stBitFieldTransp.u32Offset = 12;
            pstVarScreenInfo->stBitFieldTransp.u32Length = 4;
            break;
        case E_MI_FB_COLOR_FMT_ARGB8888:
            pstVarScreenInfo->stBitFieldRed.u32Offset    = 16;
            pstVarScreenInfo->stBitFieldRed.u32Length    = 8;
            pstVarScreenInfo->stBitFieldGreen.u32Offset  = 8;
            pstVarScreenInfo->stBitFieldGreen.u32Length  = 8;
            pstVarScreenInfo->stBitFieldBlue.u32Offset   = 0;
            pstVarScreenInfo->stBitFieldBlue.u32Length   = 8;
            pstVarScreenInfo->stBitFieldTransp.u32Offset = 24;
            pstVarScreenInfo->stBitFieldTransp.u32Length = 8;
            break;
        case E_MI_FB_COLOR_FMT_ARGB1555:
            pstVarScreenInfo->stBitFieldBlue.u32Offset   = 0;
            pstVarScreenInfo->stBitFieldBlue.u32Length   = 5;
            pstVarScreenInfo->stBitFieldGreen.u32Offset  = 5;
            pstVarScreenInfo->stBitFieldGreen.u32Length  = 5;
            pstVarScreenInfo->stBitFieldRed.u32Offset    = 10;
            pstVarScreenInfo->stBitFieldRed.u32Length    = 5;
            pstVarScreenInfo->stBitFieldTransp.u32Offset = 15;
            pstVarScreenInfo->stBitFieldTransp.u32Length = 1;
            break;
        case E_MI_FB_COLOR_FMT_I8:
            pstVarScreenInfo->stBitFieldRed.u32Offset    = 0;
            pstVarScreenInfo->stBitFieldRed.u32Length    = 8;
            pstVarScreenInfo->stBitFieldGreen.u32Offset  = 0;
            pstVarScreenInfo->stBitFieldGreen.u32Length  = 8;
            pstVarScreenInfo->stBitFieldBlue.u32Offset   = 0;
            pstVarScreenInfo->stBitFieldBlue.u32Length   = 8;
            pstVarScreenInfo->stBitFieldTransp.u32Offset = 0;
            pstVarScreenInfo->stBitFieldTransp.u32Length = 0;
            break;
        case E_MI_FB_COLOR_FMT_I4:
            pstVarScreenInfo->stBitFieldRed.u32Offset    = 0;
            pstVarScreenInfo->stBitFieldRed.u32Length    = 4;
            pstVarScreenInfo->stBitFieldGreen.u32Offset  = 0;
            pstVarScreenInfo->stBitFieldGreen.u32Length  = 4;
            pstVarScreenInfo->stBitFieldBlue.u32Offset   = 0;
            pstVarScreenInfo->stBitFieldBlue.u32Length   = 4;
            pstVarScreenInfo->stBitFieldTransp.u32Offset = 0;
            pstVarScreenInfo->stBitFieldTransp.u32Length = 0;
            break;
        case E_MI_FB_COLOR_FMT_I2:
            pstVarScreenInfo->stBitFieldRed.u32Offset    = 0;
            pstVarScreenInfo->stBitFieldRed.u32Length    = 2;
            pstVarScreenInfo->stBitFieldGreen.u32Offset  = 0;
            pstVarScreenInfo->stBitFieldGreen.u32Length  = 2;
            pstVarScreenInfo->stBitFieldBlue.u32Offset   = 0;
            pstVarScreenInfo->stBitFieldBlue.u32Length   = 2;
            pstVarScreenInfo->stBitFieldTransp.u32Offset = 0;
            pstVarScreenInfo->stBitFieldTransp.u32Length = 0;
            break;
        default:
            DBG_INFO(294, "set_fb_bitfield colorFmt=%d \n", eColorFmt);
            break;
    }
}

static void _MI_FB_IMPL_CopyCmapFromUser(const MI_FB_Cmap_t *pstFrom, MI_FB_Cmap_t *pstTo)
{
    MI_U16 *pu16Red    = NULL;
    MI_U16 *pu16Green  = NULL;
    MI_U16 *pu16Blue   = NULL;
    MI_U16 *pu16Transp = NULL;
    MI_U32  u32Size    = (pstFrom->u32Len < pstTo->u32Len ? pstFrom->u32Len : pstTo->u32Len) * sizeof(MI_U16);

    pu16Red   = CamOsMemMap(pstFrom->_pu64ReservedRed, pstFrom->u32Len * sizeof(MI_U16), FALSE);
    pu16Green = CamOsMemMap(pstFrom->_pu64ReservedGreen, pstFrom->u32Len * sizeof(MI_U16), FALSE);
    pu16Blue  = CamOsMemMap(pstFrom->_pu64ReservedBlue, pstFrom->u32Len * sizeof(MI_U16), FALSE);
    if (pstFrom->pu16Transp)
    {
        pu16Transp = CamOsMemMap(pstFrom->_pu64ReservedTransp, pstFrom->u32Len * sizeof(MI_U16), FALSE);
    }
    if (pu16Red)
    {
        CamOsMemcpy(pstTo->pu16Red, pu16Red, u32Size);
        CamOsMemUnmap(pu16Red, pstFrom->u32Len * sizeof(MI_U16));
    }
    if (pu16Green)
    {
        CamOsMemcpy(pstTo->pu16Green, pu16Green, u32Size);
        CamOsMemUnmap(pu16Green, pstFrom->u32Len * sizeof(MI_U16));
    }
    if (pu16Blue)
    {
        CamOsMemcpy(pstTo->pu16Blue, pu16Blue, u32Size);
        CamOsMemUnmap(pu16Blue, pstFrom->u32Len * sizeof(MI_U16));
    }
    if (pu16Transp)
    {
        CamOsMemcpy(pstTo->pu16Transp, pu16Transp, u32Size);
        CamOsMemUnmap(pu16Transp, pstFrom->u32Len * sizeof(MI_U16));
    }
    pstTo->u32Start = pstFrom->u32Start;
}

static void _MI_FB_IMPL_CopyCmapToUser(const MI_FB_Cmap_t *pstFrom, MI_FB_Cmap_t *pstTo)
{
    MI_U16 *pu16Red    = NULL;
    MI_U16 *pu16Green  = NULL;
    MI_U16 *pu16Blue   = NULL;
    MI_U16 *pu16Transp = NULL;
    MI_U32  u32Size    = (pstFrom->u32Len < pstTo->u32Len ? pstFrom->u32Len : pstTo->u32Len) * sizeof(MI_U16);

    pu16Red   = CamOsMemMap(pstTo->_pu64ReservedRed, pstTo->u32Len * sizeof(MI_U16), FALSE);
    pu16Green = CamOsMemMap(pstTo->_pu64ReservedGreen, pstTo->u32Len * sizeof(MI_U16), FALSE);
    pu16Blue  = CamOsMemMap(pstTo->_pu64ReservedBlue, pstTo->u32Len * sizeof(MI_U16), FALSE);
    if (pstTo->pu16Transp)
    {
        pu16Transp = CamOsMemMap(pstTo->_pu64ReservedTransp, pstTo->u32Len * sizeof(MI_U16), FALSE);
    }
    if (pu16Red)
    {
        CamOsMemcpy(pu16Red, pstFrom->pu16Red, u32Size);
        CamOsMemUnmap(pu16Red, pstTo->u32Len * sizeof(MI_U16));
    }
    if (pu16Green)
    {
        CamOsMemcpy(pu16Green, pstFrom->pu16Green, u32Size);
        CamOsMemUnmap(pu16Green, pstTo->u32Len * sizeof(MI_U16));
    }
    if (pu16Blue)
    {
        CamOsMemcpy(pu16Blue, pstFrom->pu16Blue, u32Size);
        CamOsMemUnmap(pu16Blue, pstTo->u32Len * sizeof(MI_U16));
    }
    if (pu16Transp)
    {
        CamOsMemcpy(pu16Transp, pstFrom->pu16Transp, u32Size);
        CamOsMemUnmap(pu16Transp, pstTo->u32Len * sizeof(MI_U16));
    }
}

static MI_S32 _MI_FB_IMPL_AllocCmap(MI_FB_Cmap_t *pstCmap, MI_U32 u32Len, MI_BOOL bTransp)
{
    MI_S32 s32Ret  = MI_SUCCESS;
    MI_U32 u32Size = u32Len * sizeof(MI_U16);

    if (pstCmap->pu16Red || pstCmap->pu16Green || pstCmap->pu16Blue || pstCmap->pu16Transp)
    {
        goto exit;
    }
    if (u32Len == 0)
    {
        DBG_ERR(388, "invalid cmap len:%d\n", u32Len);
        s32Ret = MI_ERR_FB_ILLEGAL_PARAM;
        goto exit;
    }
    pstCmap->pu16Red = CamOsMemAlloc(u32Size);
    if (!pstCmap->pu16Red)
    {
        goto alloc_cmap_err;
    }
    pstCmap->pu16Green = CamOsMemAlloc(u32Size);
    if (!pstCmap->pu16Green)
    {
        goto alloc_cmap_err;
    }
    pstCmap->pu16Blue = CamOsMemAlloc(u32Size);
    if (!pstCmap->pu16Blue)
    {
        goto alloc_cmap_err;
    }
    if (bTransp)
    {
        pstCmap->pu16Transp = CamOsMemAlloc(u32Size);
        if (!pstCmap->pu16Transp)
        {
            goto alloc_cmap_err;
        }
    }
    else
    {
        pstCmap->pu16Transp = NULL;
    }
    pstCmap->u32Start = 0;
    pstCmap->u32Len   = u32Len;
    goto exit;

alloc_cmap_err:
    DBG_ERR(424, "alloc cmap failed\n");
    s32Ret = MI_ERR_FB_NOMEM;
exit:
    return s32Ret;
}

static MI_S32 _MI_FB_IMPL_StoreCmap(const MI_FB_Cmap_t *pstFrom, MI_FB_Cmap_t *pstTo)
{
    MI_U32 u32ToOff = 0, u32FromOff = 0;
    MI_U32 u32Size = 0;

    if (pstTo->u32Start > pstFrom->u32Start)
    {
        u32FromOff = pstTo->u32Start - pstFrom->u32Start;
    }
    else
    {
        u32ToOff = pstFrom->u32Start - pstTo->u32Start;
    }
    if (u32FromOff >= pstFrom->u32Len || u32ToOff >= pstTo->u32Len)
    {
        return MI_ERR_FB_ILLEGAL_PARAM;
    }
    u32Size = (pstTo->u32Len - u32ToOff) < (pstFrom->u32Len - u32FromOff) ? (pstTo->u32Len - u32ToOff) : (pstFrom->u32Len - u32FromOff);
    if (u32Size == 0)
    {
        return MI_ERR_FB_ILLEGAL_PARAM;
    }
    u32Size *= sizeof(MI_U16);
    CamOsMemcpy(pstTo->pu16Red + u32ToOff, pstFrom->pu16Red + u32FromOff, u32Size);
    CamOsMemcpy(pstTo->pu16Green + u32ToOff, pstFrom->pu16Green + u32FromOff, u32Size);
    CamOsMemcpy(pstTo->pu16Blue + u32ToOff, pstFrom->pu16Blue + u32FromOff, u32Size);
    if (pstFrom->pu16Transp && pstTo->pu16Transp)
    {
        CamOsMemcpy(pstTo->pu16Transp + u32ToOff, pstFrom->pu16Transp + u32FromOff, u32Size);
    }
    return MI_SUCCESS;
}

static void _MI_FB_IMPL_DeallocCmap(MI_FB_Cmap_t *pstCmap)
{
    if (pstCmap->pu16Red)
    {
        CamOsMemRelease(pstCmap->pu16Red);
    }
    if (pstCmap->pu16Green)
    {
        CamOsMemRelease(pstCmap->pu16Green);
    }
    if (pstCmap->pu16Blue)
    {
        CamOsMemRelease(pstCmap->pu16Blue);
    }
    if (pstCmap->pu16Transp)
    {
        CamOsMemRelease(pstCmap->pu16Transp);
    }
    pstCmap->pu16Red = pstCmap->pu16Green = pstCmap->pu16Blue = pstCmap->pu16Transp = NULL;
    pstCmap->u32Len                                                                 = 0;
}

static MI_FB_IMPL_Device_t *_MI_FB_IMPL_CreateDeviceByType(MI_FB_OverlayPath_e enType, MI_BOOL bSupportCursor)
{
    MI_FB_IMPL_Device_t *pstDevice = NULL;

    switch (enType)
    {
        case E_MI_FB_OVERLAY_DISP_PATH:
            pstDevice = MI_FB_NORMAL_CreateDevice(bSupportCursor);
            break;
        case E_MI_FB_OVERLAY_VIDEO_PATH:
            pstDevice = MI_FB_VIDEO_CreateDevice();
            break;
        default:
            break;
    }
    if (pstDevice)
    {
        pstDevice->eOverlayPath                              = enType;
        g_stFbModInfo.ppstDevice[g_stFbModInfo.u32DevCnt] = pstDevice;
        g_stFbModInfo.u32DevCnt++;
        CamOsTsemInit(&pstDevice->stProcessSem, 1);
    }
    return pstDevice;
}

static void _MI_FB_IMPL_DestroyDevice(MI_FB_IMPL_Device_t *pstDevice)
{
    CamOsTsemDeinit(&pstDevice->stProcessSem);
    switch (pstDevice->eOverlayPath)
    {
        case E_MI_FB_OVERLAY_DISP_PATH:
            MI_FB_NORMAL_DestroyDevice(pstDevice);
            break;
        case E_MI_FB_OVERLAY_VIDEO_PATH:
            MI_FB_VIDEO_DestroyDevice(pstDevice);
            break;
        default:
            DBG_ERR(548, "Unsupport overlay path");
            break;
    }
}

static void _MI_FB_IMPL_GetDevice(MI_U8 u8FbId, MI_FB_IMPL_Device_t **ppstDevice)
{
    if (u8FbId < g_stFbModInfo.u32DevCnt)
    {
        *ppstDevice = g_stFbModInfo.ppstDevice[u8FbId];
    }
    else
    {
        *ppstDevice = NULL;
    }
}

static MI_U32 _MI_FB_IMPL_OnSuspendNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData)
{
    MI_FB_IMPL_Device_t *pstDevice = (MI_FB_IMPL_Device_t *)pUsrData;

    if (!pstDevice)
    {
        return MI_ERR_FB_UNEXIST;
    }
    CamOsTsemDown(&pstDevice->stProcessSem);
    if (pstDevice->pstHwCursor)
    {
        pstDevice->pstHwCursor->stHwCursorOps.fpSuspend(pstDevice->pstHwCursor);
    }
    if (pstDevice->stDeviceOps.fpSuspend)
    {
        pstDevice->stDeviceOps.fpSuspend(pstDevice);
    }
    CamOsTsemUp(&pstDevice->stProcessSem);
    return MI_SUCCESS;
}

static MI_U32 _MI_FB_IMPL_OnResumeNotify(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, void *pUsrData)
{
    MI_FB_IMPL_Device_t *pstDevice = (MI_FB_IMPL_Device_t *)pUsrData;

    if (!pstDevice)
    {
        return MI_ERR_FB_UNEXIST;
    }
    CamOsTsemDown(&pstDevice->stProcessSem);
    if (pstDevice->pstHwCursor)
    {
        pstDevice->pstHwCursor->stHwCursorOps.fpResume(pstDevice->pstHwCursor);
    }
    if (pstDevice->stDeviceOps.fpResume)
    {
        pstDevice->stDeviceOps.fpResume(pstDevice);
    }
    CamOsTsemUp(&pstDevice->stProcessSem);
    return MI_SUCCESS;
}

static MI_FB_IMPL_ModRefOpsParam_t g_stFbModDbgPams = {
    .pu8ReservedMemName = g_au8ReservedMemName,
    .pGetDevice         = _MI_FB_IMPL_GetDevice,
};

static MI_S32 _MI_FB_IMPL_ModuleRegister(MI_U8 u8FbId)
{
    mi_sys_ModuleDevInfo_t *pstFbModInfo = NULL;

    DBG_ENTER(608, "_MI_FB_IMPL_ModuleRegister Enter\n");
    pstFbModInfo = CamOsMemAlloc(sizeof(mi_sys_ModuleDevInfo_t));
    if (!pstFbModInfo)
    {
        DBG_ERR(612, "pstFbModInfo malloc failed!\n");
        return MI_ERR_SYS_NOMEM;
    }
    CamOsMemset(pstFbModInfo, 0, sizeof(mi_sys_ModuleDevInfo_t));
    pstFbModInfo->eModuleId                          = E_MI_MODULE_ID_FB;
    pstFbModInfo->u8DevId                            = u8FbId;
    pstFbModInfo->u16DevChnNum                       = 0;
    pstFbModInfo->u8DevPassNum                       = 1;
    pstFbModInfo->astDevPassOps[0].OnResetDevPass    = NULL;
    pstFbModInfo->astDevPassOps[0].OnPmSuspendNotify = _MI_FB_IMPL_OnSuspendNotify;
    pstFbModInfo->astDevPassOps[0].OnPmResumeNotify  = _MI_FB_IMPL_OnResumeNotify;
    pstFbModInfo->astDevPassOps[0].OnSuspend         = NULL;
    pstFbModInfo->astDevPassOps[0].OnResume          = NULL;
    g_stFbModInfo.ppstDevice[u8FbId]->hFbModHandle =
        g_miSysInternalApis.mi_sys_RegisterDev(pstFbModInfo, g_stFbModInfo.ppstDevice[u8FbId], &g_stFbModDbgPams, MI_DEVICE_SELF_DIR_NAME(EXTRA_MODULE_NAME)());
    CamOsMemRelease(pstFbModInfo);
    if (!g_stFbModInfo.ppstDevice[u8FbId]->hFbModHandle)
    {
        DBG_EXIT_ERR(652, "mi_sys_RegisterDev error.\n");
        return MI_ERR_FB_NULL_PTR;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_IMPL_CfgLoadFbInfo(MI_U8 u8FbId)
{
    MI_U8                  au8StrId[16]     = {0};
    MI_U16                 u16Bpp           = 0;
    MI_FB_IMPL_Device_t *  pstDevice        = NULL;
    MI_FB_FixScreenInfo_t *pstFixScreenInfo = NULL;
    MI_FB_VarScreenInfo_t *pstVarScreenInfo = NULL;

    _MI_FB_IMPL_GetDevice(u8FbId, &pstDevice);
    MI_FB_CHECK_POINTER(667, pstDevice, MI_ERR_FB_INVALID_DEVID);
    pstFixScreenInfo            = &pstDevice->stFixScreenInfo;
    pstVarScreenInfo            = &pstDevice->stVarScreenInfo;
    pstDevice->stRect.u16Width  = pstDevice->stRect.u16Width / pstDevice->stHwCap.u16WidthAlign * pstDevice->stHwCap.u16WidthAlign;
    pstDevice->stRect.u16Height = pstDevice->stRect.u16Height / pstDevice->stHwCap.u16HeightAlign * pstDevice->stHwCap.u16HeightAlign;
    CamOsSnprintf(au8StrId, sizeof(au8StrId), "FB%d", u8FbId);
    CamOsMemcpy(pstFixScreenInfo->u8Id, au8StrId, CamOsStrlen(au8StrId));
    u16Bpp                          = MI_FB_GET_BPP(pstDevice->ePixelFmt);
    pstFixScreenInfo->u32Type       = 0;
    pstFixScreenInfo->u16XpanStep   = pstDevice->stHwCap.u16PitchAlign << 3 / u16Bpp;
    pstFixScreenInfo->u16YpanStep   = 1;
    pstFixScreenInfo->u16YwrapStep  = 0;
    pstFixScreenInfo->u32LineLength = MI_FB_ALIGN_UP((pstDevice->stRect.u16Width * u16Bpp) >> 3, pstDevice->stHwCap.u16PitchAlign);
    _MI_FB_IMPL_SetVisualMode(u16Bpp, pstFixScreenInfo);
    pstFixScreenInfo->phyMmioStart    = MI_FB_MMIO_START;
    pstFixScreenInfo->u32MmioLen      = MI_FB_MMIO_LEN;
    pstFixScreenInfo->u32Accel        = 0;
    pstVarScreenInfo->u32Xres         = pstDevice->stRect.u16Width;
    pstVarScreenInfo->u32Yres         = pstDevice->stRect.u16Height;
    pstVarScreenInfo->u32Xres_virtual = pstVarScreenInfo->u32Xres;
    pstVarScreenInfo->u32Yres_virtual = pstDevice->stFixScreenInfo.u32SmemLen / pstDevice->stFixScreenInfo.u32LineLength;
    pstVarScreenInfo->u32BitsPerPixel = u16Bpp;
    pstVarScreenInfo->u32Grayscale    = 0;
    _MI_FB_IMPL_SetBitfield(pstDevice->ePixelFmt, pstVarScreenInfo);
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_IMPL_CfgAllocFbInfo(cJSON *pJsonFbDispPath, cJSON *pJsonFbVideoPath)
{
    MI_U32 u32FbdevCnt = 0;

    if (pJsonFbDispPath)
    {
        u32FbdevCnt += MI_COMMON_CJSON_GetArraySize(pJsonFbDispPath);
    }
    if (pJsonFbVideoPath)
    {
        u32FbdevCnt += MI_COMMON_CJSON_GetArraySize(pJsonFbVideoPath);
    }
    if (u32FbdevCnt == 0)
    {
        DBG_ERR(731, "Not found any fb device, please check config.json");
        return MI_ERR_FB_NOT_CONFIG;
    }
    g_stFbModInfo.ppstDevice = CamOsMemAlloc(u32FbdevCnt * sizeof(MI_FB_IMPL_Device_t *));
    if (!g_stFbModInfo.ppstDevice)
    {
        DBG_ERR(737, "Alloc failed, maybe out-of-memory");
        return MI_ERR_FB_NOMEM;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_IMPL_CfgParsing(void)
{
    cJSON *pJsonConfig = NULL, *pJsonFb = NULL;
    cJSON *pJsonFbDispPath = NULL, *pJsonFbVideoPath = NULL;
    MI_S32 s32Ret   = MI_SUCCESS;
    MI_U32 u32Index = 0;

    pJsonConfig = MI_COMMON_CJSON_GetCustomerCjson(NULL);
    if (!pJsonConfig)
    {
        DBG_ERR(755, "MI_COMMON_CJSON_GetCustomerCjson failed, config file is not exist\n");
        return MI_ERR_FB_UNEXIST;
    }
    pJsonFb = MI_COMMON_CJSON_GetObjectItem(pJsonConfig, "mi_fb");
    if (!pJsonFb)
    {
        DBG_ERR(761, "Key \"mi_fb\", is not exist\n");
        return MI_ERR_FB_UNEXIST;
    }
    pJsonFbDispPath  = MI_COMMON_CJSON_GetObjectItem(pJsonFb, "fb_device_disp_path");
    pJsonFbVideoPath = MI_COMMON_CJSON_GetObjectItem(pJsonFb, "fb_device_video_path");
    s32Ret           = _MI_FB_IMPL_CfgAllocFbInfo(pJsonFbDispPath, pJsonFbVideoPath);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    if (pJsonFbDispPath)
    {
        cJSON *              pJsonFbNode   = NULL;
        MI_FB_IMPL_Device_t *pstDevice     = NULL;
        MI_U32               u32FbListSize = MI_COMMON_CJSON_GetArraySize(pJsonFbDispPath);

        for (u32Index = 0; u32Index < u32FbListSize; u32Index++)
        {
            pJsonFbNode = MI_COMMON_CJSON_GetArrayItem(pJsonFbDispPath, u32Index);
            pstDevice   = _MI_FB_IMPL_CreateDeviceByType(E_MI_FB_OVERLAY_DISP_PATH, FALSE);
            if (!pstDevice)
            {
                return MI_ERR_FB_NOT_SUPPORT;
            }
            s32Ret = pstDevice->stDeviceOps.fpConfig(pstDevice, pJsonFbNode);
            if (s32Ret != MI_SUCCESS)
            {
                return s32Ret;
            }
        }
    }
    if (pJsonFbVideoPath)
    {
        cJSON *              pJsonFbNode   = NULL;
        MI_FB_IMPL_Device_t *pstDevice     = NULL;
        MI_U32               u32FbListSize = MI_COMMON_CJSON_GetArraySize(pJsonFbVideoPath);

        for (u32Index = 0; u32Index < u32FbListSize; u32Index++)
        {
            pJsonFbNode = MI_COMMON_CJSON_GetArrayItem(pJsonFbVideoPath, u32Index);
            pstDevice   = _MI_FB_IMPL_CreateDeviceByType(E_MI_FB_OVERLAY_VIDEO_PATH, FALSE);
            if (!pstDevice)
            {
                return MI_ERR_FB_NOT_SUPPORT;
            }
            s32Ret = pstDevice->stDeviceOps.fpConfig(pstDevice, pJsonFbNode);
            if (s32Ret != MI_SUCCESS)
            {
                return s32Ret;
            }
        }
    }
    for (u32Index = 0; u32Index < g_stFbModInfo.u32DevCnt; u32Index++)
    {
        _MI_FB_IMPL_CfgLoadFbInfo(u32Index);
    }
    return MI_SUCCESS;
}

static void _MI_FB_IMPL_DestroyAllDevices(void)
{
    MI_U32               u32Index  = 0;
    MI_FB_IMPL_Device_t *pstDevice = NULL;

    for (u32Index = 0; u32Index < g_stFbModInfo.u32DevCnt; u32Index++)
    {
        pstDevice = g_stFbModInfo.ppstDevice[u32Index];
        if (pstDevice->u32RefCnt)
        {
            pstDevice->u32RefCnt = 1;
            MI_FB_IMPL_Close(u32Index);
        }
    }
    while (g_stFbModInfo.u32DevCnt)
    {
        g_stFbModInfo.u32DevCnt--;
        _MI_FB_IMPL_DestroyDevice(g_stFbModInfo.ppstDevice[g_stFbModInfo.u32DevCnt]);
    }
    CamOsMemRelease(g_stFbModInfo.ppstDevice);
    g_stFbModInfo.ppstDevice = NULL;
}

MI_S32 MI_FB_IMPL_Init(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (g_stFbModInfo.u32RefCnt && g_stFbModInfo.bInited)
    {
        g_stFbModInfo.u32RefCnt++;
        goto out;
    }
    if (g_stFbModInfo.bInited)
    {
        g_stFbModInfo.u32RefCnt = 1;
        goto out;
    }
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_FB", "b_keep_bootlogo", E_MI_MODPARAMTYPE_MI_BOOL, &g_bKeepBootlogo);
    CamOsPrintf("[FB] keep bootlogo: %s", g_bKeepBootlogo ? "true" : "false");
    s32Ret = _MI_FB_IMPL_CfgParsing();
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(874, "parsing ini config failed\n");
        _MI_FB_IMPL_DestroyAllDevices();
        goto out;
    }
    g_stFbModInfo.u32RefCnt++;
    g_stFbModInfo.bInited = TRUE;
out:
    return s32Ret;
}

MI_S32 MI_FB_IMPL_DeInit(void)
{
    if (!g_stFbModInfo.bInited)
    {
        return MI_SUCCESS;
    }
    g_stFbModInfo.u32RefCnt--;
    if (g_stFbModInfo.u32RefCnt)
    {
        return MI_SUCCESS;
    }
    _MI_FB_IMPL_DestroyAllDevices();
    g_stFbModInfo.bInited = FALSE;
    return MI_SUCCESS;
}

MI_S32 MI_FB_IMPL_Open(MI_U8 u8FbId, MI_BOOL bKernelMode)
{
    MI_S32                 s32Ret           = MI_SUCCESS;
    MI_FB_FixScreenInfo_t *pstFixScreenInfo = NULL;
    MI_FB_IMPL_Device_t *  pstDevice        = NULL;

    _MI_FB_IMPL_GetDevice(u8FbId, &pstDevice);
    MI_FB_CHECK_POINTER(921, pstDevice, MI_ERR_FB_INVALID_DEVID);
    if (pstDevice->u32RefCnt)
    {
        pstDevice->u32RefCnt++;
        DBG_KMSG(925, "[fb:%d] this fb has been opened\n", u8FbId);
        return MI_SUCCESS;
    }
    pstFixScreenInfo = &pstDevice->stFixScreenInfo;
    s32Ret           = _MI_FB_IMPL_ModuleRegister(u8FbId);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    if (!pstDevice->phyAddr)
    {
        pstDevice->phyAddr = _MI_FB_IMPL_AllocScreenMem(u8FbId, pstDevice->u32MemLen);
        if (!pstDevice->phyAddr)
        {
            DBG_ERR(941, "[fb:%d] alloc framebuff failed\n", u8FbId);
            s32Ret = MI_ERR_FB_NOMEM;
            goto unregister_dev;
        }
        pstFixScreenInfo->phySmemStart = pstDevice->phyAddr;
        if (g_miSysInternalApis.mi_sys_MemsetPa(pstDevice->phyAddr, 0, pstDevice->u32MemLen) != MI_SUCCESS)
        {
            DBG_WRN(947, "[fb:%d] erase framebuffer failed, more info in kmsg.\n", u8FbId);
        }
    }
    s32Ret = _MI_FB_IMPL_AllocCmap(&pstDevice->stCmap, MI_FB_CMAP_LEN, TRUE);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR(953, "[fb:%d] cmap alloc failed\n", u8FbId);
        goto release_cmap;
    }
    pstDevice->bShown      = TRUE;
    pstDevice->bKernelMode = bKernelMode;
    CamOsMemset(&pstDevice->stClrKey, 0, sizeof(MI_FB_ColorKey_t));
    pstDevice->stAlpha.u8AlphaMode   = E_MI_FB_ALPHA_CHANNEL;
    pstDevice->stAlpha.u16PlaneAlpha = 0;
    pstDevice->stAlpha.u8Alpha0      = 0;
    pstDevice->stAlpha.u8Alpha1      = 0xFF;
    pstDevice->stAlpha.u8GlobalAlpha = 0xFF;
    CamOsMemset(&pstDevice->stCompression, 0, sizeof(MI_FB_Compression_t));
    if (!g_bKeepBootlogo)
    {
        CamOsTsemDown(&pstDevice->stProcessSem);
        s32Ret = pstDevice->stDeviceOps.fpInit(pstDevice);
        if (s32Ret != MI_SUCCESS)
        {
            CamOsTsemUp(&pstDevice->stProcessSem);
            DBG_ERR(973, "fb:%d uiInit failed\n", u8FbId);
            goto release_cmap;
        }
        pstDevice->bInitialized = TRUE;
        pstDevice->stDeviceOps.fpEndTransaction(pstDevice);
        CamOsTsemUp(&pstDevice->stProcessSem);
    }
    pstDevice->u32RefCnt++;
    return MI_SUCCESS;

release_cmap:
    _MI_FB_IMPL_DeallocCmap(&pstDevice->stCmap);
    _MI_FB_IMPL_ReleaseScreenMem(pstDevice, pstDevice->phyAddr);
    pstDevice->phyAddr             = 0;
    pstFixScreenInfo->phySmemStart = 0;
unregister_dev:
    g_miSysInternalApis.mi_sys_UnRegisterDev(pstDevice->hFbModHandle);
    pstDevice->hFbModHandle = NULL;
    return s32Ret;
}

MI_S32 MI_FB_IMPL_Close(MI_U8 u8FbId)
{
    MI_FB_IMPL_Device_t *pstDevice = NULL;

    _MI_FB_IMPL_GetDevice(u8FbId, &pstDevice);
    MI_FB_CHECK_POINTER(1064, pstDevice, MI_ERR_FB_INVALID_DEVID);
    if (pstDevice->u32RefCnt == 0)
    {
        DBG_ERR(1067, "[fb:%d] this fb is not open.\n", u8FbId);
        return MI_ERR_FB_BUSY;
    }
    pstDevice->u32RefCnt--;
    if (pstDevice->u32RefCnt)
    {
        DBG_KMSG(1072, "[fb:%d] this fb may be used by others\n", u8FbId);
        return MI_SUCCESS;
    }
    pstDevice->stDeviceOps.fpDeinit(pstDevice);
    pstDevice->bInitialized = FALSE;
    pstDevice->bShown       = FALSE;
    _MI_FB_IMPL_DeallocCmap(&pstDevice->stCmap);
    if (pstDevice->virtAddr)
    {
        g_miSysInternalApis.mi_sys_Munmap((void *)pstDevice->virtAddr, pstDevice->stFixScreenInfo.u32SmemLen);
        pstDevice->virtAddr = 0;
    }
    if (pstDevice->phyAddr)
    {
        _MI_FB_IMPL_ReleaseScreenMem(pstDevice, pstDevice->phyAddr);
        pstDevice->phyAddr                      = 0;
        pstDevice->stFixScreenInfo.phySmemStart = 0;
    }
    g_miSysInternalApis.mi_sys_UnRegisterDev(pstDevice->hFbModHandle);
    pstDevice->hFbModHandle = NULL;
    return MI_SUCCESS;
}

MI_S32 MI_FB_IMPL_Mmap(MI_U8 u8FbId, MI_U32 u32Size, void **pVirAddr)
{
    void *                 pUsrVirAddr      = NULL;
    MI_FB_IMPL_Device_t *  pstDevice        = NULL;
    MI_FB_FixScreenInfo_t *pstFixScreenInfo = NULL;

    _MI_FB_IMPL_GetDevice(u8FbId, &pstDevice);
    MI_FB_CHECK_POINTER(1131, pstDevice, MI_ERR_FB_INVALID_DEVID);
    MI_FB_CHECK_OPEN(1132, pstDevice);
    if (pstDevice->virtAddr)
    {
        DBG_WRN(1136, "framebuff has been mapped\n");
        return MI_ERR_FB_EXIST;
    }
    pstFixScreenInfo = &pstDevice->stFixScreenInfo;
    if (pstFixScreenInfo->u32SmemLen != u32Size)
    {
        DBG_WRN(1143, "mmap frame buff size is not equal to total size\n");
        return MI_ERR_FB_ILLEGAL_PARAM;
    }
    g_miSysInternalApis.mi_sys_Mmap(pstDevice->phyAddr, pstFixScreenInfo->u32SmemLen, &pUsrVirAddr, FALSE);
    if (!pUsrVirAddr)
    {
        DBG_ERR(1150, "mmap usr virt addr failed\n");
        return MI_ERR_FB_BADADDR;
    }
    *pVirAddr           = pUsrVirAddr;
    pstDevice->virtAddr = (MI_VIRT)pUsrVirAddr;
    return MI_SUCCESS;
}

MI_S32 MI_FB_IMPL_PanDisplay(MI_U8 u8FbId, MI_FB_VarScreenInfo_t *pstVarScreenInfo)
{
    MI_S32               s32Ret = MI_SUCCESS;
    MI_FB_IMPL_Buf_t     stBuf;
    MI_FB_IMPL_Device_t *pstDevice = NULL;
    MI_FB_Rectangle_t    stRect;
    MI_U32               u32Xres_virtual = 0, u32Yres_virtual = 0;
    MI_U32               u32Xres = 0, u32Yres = 0;

    _MI_FB_IMPL_GetDevice(u8FbId, &pstDevice);
    MI_FB_CHECK_POINTER(1167, pstDevice, MI_ERR_FB_INVALID_DEVID);
    MI_FB_CHECK_OPEN(1168, pstDevice);
    if (pstVarScreenInfo->u32Xoffset % pstDevice->stFixScreenInfo.u16XpanStep || pstVarScreenInfo->u32Yoffset % pstDevice->stFixScreenInfo.u16YpanStep)
    {
        DBG_ERR(1173, "[fb:%d] Illegal pandisplay step, please check xoffset or yoffset.\n", u8FbId);
        return MI_ERR_FB_ILLEGAL_PARAM;
    }
    u32Xres         = pstDevice->stVarScreenInfo.u32Xres;
    u32Yres         = pstDevice->stVarScreenInfo.u32Yres;
    u32Xres_virtual = pstDevice->stVarScreenInfo.u32Xres_virtual;
    u32Yres_virtual = pstDevice->stVarScreenInfo.u32Yres_virtual;
    if (u32Xres > u32Xres_virtual || pstVarScreenInfo->u32Xoffset > u32Xres_virtual - u32Xres || u32Yres > u32Yres_virtual || pstVarScreenInfo->u32Yoffset > u32Yres_virtual - u32Yres)
    {
        DBG_ERR(1179, "fb:%d invalid offset info offset:[%d, %d] Visible:[%d, %d] Virtual:[%d, %d]\n", u8FbId, pstVarScreenInfo->u32Xoffset, pstVarScreenInfo->u32Yoffset, u32Xres, u32Yres,
                u32Xres_virtual, u32Yres_virtual);
        return MI_ERR_FB_ILLEGAL_PARAM;
    }
    if (pstDevice->bMaskPan)
    {
        DBG_INFO(1186, "Pandisplay operation masked\n");
        return MI_SUCCESS;
    }
    CamOsMemset(&stBuf, 0, sizeof(MI_FB_IMPL_Buf_t));
    stBuf.eColorFmt   = pstDevice->ePixelFmt;
    stBuf.u32HotSpotX = pstVarScreenInfo->u32Xoffset;
    stBuf.u32HotSpotY = pstVarScreenInfo->u32Yoffset;
    stBuf.u32Width    = pstDevice->stVarScreenInfo.u32Xres;
    stBuf.u32Height   = pstDevice->stVarScreenInfo.u32Yres;
    stBuf.u32Stride   = pstDevice->stFixScreenInfo.u32LineLength;
    CamOsTsemDown(&pstDevice->stProcessSem);
    if (!pstDevice->bInitialized)
    {
        s32Ret = pstDevice->stDeviceOps.fpInit(pstDevice);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR(1204, "fb:%d uiInit failed\n", u8FbId);
            goto out;
        }
        pstDevice->bInitialized = TRUE;
        if (pstDevice->stDeviceOps.fpSetCmap)
        {
            s32Ret = pstDevice->stDeviceOps.fpSetCmap(pstDevice, &pstDevice->stCmap);
            if (s32Ret != MI_SUCCESS)
            {
                DBG_ERR(1211, "fb:%d setCmap failed\n", u8FbId);
                pstDevice->stDeviceOps.fpDeinit(pstDevice);
                pstDevice->bInitialized = FALSE;
                goto out;
            }
        }
        g_bKeepBootlogo = FALSE;
    }
    CamOsMemcpy(&stRect, &pstDevice->stRect, sizeof(MI_FB_Rectangle_t));
    stRect.u16Width  = stRect.u16Width > u32Xres ? stRect.u16Width : u32Xres;
    stRect.u16Height = stRect.u16Height > u32Yres ? stRect.u16Height : u32Yres;
    if (pstDevice->stHwCap.eScaleUpType == E_MHAL_RGN_SCALEUP_TYPE_MAX)
    {
        stRect.u16Width  = stBuf.u32Width;
        stRect.u16Height = stBuf.u32Height;
    }
    if (pstDevice->stDeviceOps.fpGetScreenSize)
    {
        MI_U32 u32ScreenWidth = 0, u32ScreenHeight = 0;

        if (pstDevice->stDeviceOps.fpGetScreenSize(pstDevice, &u32ScreenWidth, &u32ScreenHeight) == MI_SUCCESS)
        {
            stRect.u16Width  = stRect.u16Width < u32ScreenWidth ? stRect.u16Width : u32ScreenWidth;
            stRect.u16Height = stRect.u16Height < u32ScreenHeight ? stRect.u16Height : u32ScreenHeight;
        }
    }
    s32Ret = pstDevice->stDeviceOps.fpSetWindow(pstDevice, &stRect, &stBuf);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsTsemUp(&pstDevice->stProcessSem);
        return s32Ret;
    }
    s32Ret = pstDevice->stDeviceOps.fpSetShow(pstDevice, TRUE);
    if (s32Ret != MI_SUCCESS)
    {
        CamOsTsemUp(&pstDevice->stProcessSem);
        return s32Ret;
    }
    pstDevice->stDeviceOps.fpEndTransaction(pstDevice);
    pstDevice->bShown                     = TRUE;
    pstDevice->stVarScreenInfo.u32Xoffset = pstVarScreenInfo->u32Xoffset;
    pstDevice->stVarScreenInfo.u32Yoffset = pstVarScreenInfo->u32Yoffset;
    CamOsMemcpy(&pstDevice->stRect, &stRect, sizeof(MI_FB_Rectangle_t));
    CamOsTsemUp(&pstDevice->stProcessSem);
    if (pstDevice->stDeviceOps.fpTryReserveMem)
    {
        pstDevice->stDeviceOps.fpTryReserveMem(pstDevice, g_au8ReservedMemName);
    }
    return MI_SUCCESS;

out:
    CamOsTsemUp(&pstDevice->stProcessSem);
    return s32Ret;
}

MI_S32 MI_FB_IMPL_WaitForVsync(MI_U8 u8FbId)
{
    MI_FB_IMPL_Device_t *pstDevice = NULL;

    _MI_FB_IMPL_GetDevice(u8FbId, &pstDevice);
    MI_FB_CHECK_POINTER(1272, pstDevice, MI_ERR_FB_INVALID_DEVID);
    MI_FB_CHECK_OPEN(1273, pstDevice);
    pstDevice->stDeviceOps.fpEndTransaction(pstDevice);
    return MI_SUCCESS;
}

MI_S32 MI_FB_IMPL_GetVarScreenInfo(MI_U8 u8FbId, MI_FB_VarScreenInfo_t *pstVarScreenInfo)
{
    MI_FB_IMPL_Device_t *pstDevice = NULL;

    _MI_FB_IMPL_GetDevice(u8FbId, &pstDevice);
    if (!pstDevice)
    {
        return MI_ERR_FB_INVALID_DEVID;
    }
    CamOsMemcpy(pstVarScreenInfo, &pstDevice->stVarScreenInfo, sizeof(MI_FB_VarScreenInfo_t));
    return MI_SUCCESS;
}

MI_S32 MI_FB_IMPL_SetVarScreenInfo(MI_U8 u8FbId, MI_FB_VarScreenInfo_t *pstVarScreenInfo)
{
    MI_U32                u32LineLength = 0;
    MI_FB_IMPL_Device_t * pstDevice     = NULL;
    MI_FB_VarScreenInfo_t stVarScreenInfo;
    MI_FB_ColorFmt_e      eColorFmt   = E_MI_FB_COLOR_FMT_INVALID;
    MI_U16                u16Bpp      = 0;
    MI_U16                u16XpanStep = 0;

    _MI_FB_IMPL_GetDevice(u8FbId, &pstDevice);
    if (!pstDevice)
    {
        return MI_ERR_FB_INVALID_DEVID;
    }
    MI_FB_CHECK_OPEN(1303, pstDevice);
    CamOsMemcpy(&stVarScreenInfo, pstVarScreenInfo, sizeof(MI_FB_VarScreenInfo_t));
    if (stVarScreenInfo.u32BitsPerPixel <= 1)
    {
        stVarScreenInfo.u32BitsPerPixel = 1;
    }
    else if (stVarScreenInfo.u32BitsPerPixel <= 2)
    {
        stVarScreenInfo.u32BitsPerPixel = 2;
    }
    else if (stVarScreenInfo.u32BitsPerPixel <= 4)
    {
        stVarScreenInfo.u32BitsPerPixel = 4;
    }
    else if (stVarScreenInfo.u32BitsPerPixel <= 8)
    {
        stVarScreenInfo.u32BitsPerPixel = 8;
    }
    else if (stVarScreenInfo.u32BitsPerPixel <= 16)
    {
        stVarScreenInfo.u32BitsPerPixel = 16;
    }
    else if (stVarScreenInfo.u32BitsPerPixel <= 32)
    {
        stVarScreenInfo.u32BitsPerPixel = 32;
    }
    else
    {
        DBG_ERR(1333, "fb:%d bits_pre_pixel illegal\n", u8FbId);
        return MI_ERR_FB_ILLEGAL_PARAM;
    }
    if (pstVarScreenInfo->u32Xres == 0 || pstVarScreenInfo->u32Yres == 0)
    {
        DBG_ERR(1338, "[fb:%d]Visible screen can't be zero\n", u8FbId);
        return MI_ERR_FB_ILLEGAL_PARAM;
    }
    if (pstVarScreenInfo->u32Xres > 0xFFFF || pstVarScreenInfo->u32Yres > 0xFFFF || pstVarScreenInfo->u32Xres_virtual > 0xFFFF)
    {
        DBG_ERR(__LINE__, "[fb:%d] Visible[%d, %d] or virtual width %d is too large\n", u8FbId, pstVarScreenInfo->u32Xres, pstVarScreenInfo->u32Yres, pstVarScreenInfo->u32Xres_virtual);
        return MI_ERR_FB_ILLEGAL_PARAM;
    }
    if (pstVarScreenInfo->u32Xres % pstDevice->stHwCap.u16WidthAlign || pstVarScreenInfo->u32Yres % pstDevice->stHwCap.u16HeightAlign)
    {
        DBG_ERR(1344, "[fb:%d] Display width or height is not follow alignment.\n", u8FbId);
        return MI_ERR_FB_ILLEGAL_PARAM;
    }
    eColorFmt = _MI_FB_IMPL_GetClrFmt(&stVarScreenInfo);
    if (eColorFmt == E_MI_FB_COLOR_FMT_INVALID)
    {
        DBG_ERR(1351, "fb:%d invalid color fmt\n", u8FbId);
        return MI_ERR_FB_ILLEGAL_PARAM;
    }
    u16Bpp = MI_FB_GET_BPP(eColorFmt);
    if (u16Bpp == MI_FB_INVALID_BPP)
    {
        DBG_ERR(1357, "[fb:%d] invalid colorfmt", u8FbId);
        return MI_ERR_FB_ILLEGAL_PARAM;
    }
    u16XpanStep = pstDevice->stHwCap.u16PitchAlign << 3 / u16Bpp;
    if (pstVarScreenInfo->u32Xoffset % u16XpanStep || pstVarScreenInfo->u32Yoffset % pstDevice->stFixScreenInfo.u16YpanStep)
    {
        DBG_ERR(1364, "[fb:%d] Illegal pandisplay step, please check xoffset or yoffset.\n", u8FbId);
        return MI_ERR_FB_ILLEGAL_PARAM;
    }
    stVarScreenInfo.u32Xoffset      = pstVarScreenInfo->u32Xoffset;
    stVarScreenInfo.u32Yoffset      = pstVarScreenInfo->u32Yoffset;
    stVarScreenInfo.u32Xres         = pstVarScreenInfo->u32Xres;
    stVarScreenInfo.u32Yres         = pstVarScreenInfo->u32Yres;
    stVarScreenInfo.u32Xres_virtual = pstVarScreenInfo->u32Xres_virtual > pstVarScreenInfo->u32Xres ? pstVarScreenInfo->u32Xres_virtual : pstVarScreenInfo->u32Xres;
    u32LineLength                   = (stVarScreenInfo.u32Xres_virtual * u16Bpp) >> 3;
    u32LineLength += (-(u32LineLength & (pstDevice->stHwCap.u16PitchAlign - 1))) & (pstDevice->stHwCap.u16PitchAlign - 1);
    if (u32LineLength == 0 || stVarScreenInfo.u32Xoffset > stVarScreenInfo.u32Xres_virtual - stVarScreenInfo.u32Xres)
    {
        DBG_ERR(__LINE__, "fb:%d xres_virtual < xoffset + xres\n", u8FbId);
        return MI_ERR_FB_ILLEGAL_PARAM;
    }
    stVarScreenInfo.u32Yres_virtual = pstDevice->stFixScreenInfo.u32SmemLen / u32LineLength;
    if (stVarScreenInfo.u32Yres_virtual < stVarScreenInfo.u32Yres || stVarScreenInfo.u32Yoffset > stVarScreenInfo.u32Yres_virtual - stVarScreenInfo.u32Yres)
    {
        DBG_ERR(1378, "fb:%d yres_virtual < yoffset + yres\n", u8FbId);
        return MI_ERR_FB_ILLEGAL_PARAM;
    }
    CamOsMemcpy(&pstDevice->stVarScreenInfo, &stVarScreenInfo, sizeof(MI_FB_VarScreenInfo_t));
    _MI_FB_IMPL_SetVisualMode(stVarScreenInfo.u32BitsPerPixel, &pstDevice->stFixScreenInfo);
    pstDevice->stFixScreenInfo.u32LineLength = u32LineLength;
    pstDevice->stFixScreenInfo.u16XpanStep   = u16XpanStep;
    pstDevice->ePixelFmt                     = eColorFmt;
    pstDevice->u16BitsPerPixel               = u16Bpp;
    return MI_SUCCESS;
}

MI_S32 MI_FB_IMPL_GetFixScreenInfo(MI_U8 u8FbId, MI_FB_FixScreenInfo_t *pstFixScreenInfo)
{
    MI_FB_IMPL_Device_t *pstDevice = NULL;

    _MI_FB_IMPL_GetDevice(u8FbId, &pstDevice);
    if (!pstDevice)
    {
        return MI_ERR_FB_INVALID_DEVID;
    }
    CamOsMemcpy(pstFixScreenInfo, &pstDevice->stFixScreenInfo, sizeof(MI_FB_FixScreenInfo_t));
    return MI_SUCCESS;
}

MI_S32 MI_FB_IMPL_Munmap(MI_U8 u8FbId, void *pVirAddr, MI_U32 u32Size)
{
    MI_FB_IMPL_Device_t *pstDevice = NULL;

    _MI_FB_IMPL_GetDevice(u8FbId, &pstDevice);
    MI_FB_CHECK_POINTER(1409, pstDevice, MI_ERR_FB_INVALID_DEVID);
    MI_FB_CHECK_OPEN(1410, pstDevice);
    if (pVirAddr != (void *)pstDevice->virtAddr || u32Size != pstDevice->stFixScreenInfo.u32SmemLen)
    {
        DBG_ERR(1414, "invalid framebuff addr:%px size:%d\n", pVirAddr, u32Size);
        return MI_ERR_FB_ILLEGAL_PARAM;
    }
    g_miSysInternalApis.mi_sys_Munmap(pVirAddr, u32Size);
    pstDevice->virtAddr = 0;
    return MI_SUCCESS;
}

MI_S32 MI_FB_IMPL_GetScreenLocation(MI_U8 u8FbId, MI_FB_Rectangle_t *pstWinRect)
{
    MI_FB_IMPL_Device_t *pstDevice = NULL;

    _MI_FB_IMPL_GetDevice(u8FbId, &pstDevice);
    MI_FB_CHECK_POINTER(1429, pstDevice, MI_ERR_FB_INVALID_DEVID);
    MI_FB_CHECK_OPEN(1430, pstDevice);
    pstWinRect->u16Xpos   = pstDevice->stRect.u16Xpos;
    pstWinRect->u16Ypos   = pstDevice->stRect.u16Ypos;
    pstWinRect->u16Width  = pstDevice->stRect.u16Width;
    pstWinRect->u16Height = pstDevice->stRect.u16Height;
    return MI_SUCCESS;
}

MI_S32 MI_FB_IMPL_SetScreenLocation(MI_U8 u8FbId, MI_FB_Rectangle_t *pstWinRect)
{
    MI_S32                 s32Ret    = MI_SUCCESS;
    MI_FB_IMPL_Device_t *  pstDevice = NULL;
    MI_FB_IMPL_Buf_t       stBuf;
    MI_FB_VarScreenInfo_t *pstVarScreenInfo = NULL;

    _MI_FB_IMPL_GetDevice(u8FbId, &pstDevice);
    MI_FB_CHECK_POINTER(1448, pstDevice, MI_ERR_FB_INVALID_DEVID);
    MI_FB_CHECK_OPEN(1449, pstDevice);
    pstVarScreenInfo = &pstDevice->stVarScreenInfo;
    if (pstWinRect->u16Xpos == pstDevice->stRect.u16Xpos && pstWinRect->u16Ypos == pstDevice->stRect.u16Ypos && pstWinRect->u16Width == pstDevice->stRect.u16Width
        && pstWinRect->u16Height == pstDevice->stRect.u16Height)
    {
        DBG_INFO(1456, "fb:%d screen location setting is not changed\n", u8FbId);
        return MI_SUCCESS;
    }
    if (pstWinRect->u16Width < pstVarScreenInfo->u32Xres || pstWinRect->u16Height < pstVarScreenInfo->u32Yres)
    {
        DBG_ERR(1461, "This GOP not support scale down, src[%d,%d] dst[%d,%d]\n", pstVarScreenInfo->u32Xres, pstVarScreenInfo->u32Yres, pstWinRect->u16Width, pstWinRect->u16Height);
        return MI_ERR_FB_ILLEGAL_PARAM;
    }
    CamOsMemset(&stBuf, 0, sizeof(MI_FB_IMPL_Buf_t));
    stBuf.eColorFmt   = pstDevice->ePixelFmt;
    stBuf.u32HotSpotX = pstVarScreenInfo->u32Xoffset;
    stBuf.u32HotSpotY = pstVarScreenInfo->u32Yoffset;
    stBuf.u32Width    = pstVarScreenInfo->u32Xres;
    stBuf.u32Height   = pstVarScreenInfo->u32Yres;
    stBuf.u32Stride   = pstDevice->stFixScreenInfo.u32LineLength;
    CamOsTsemDown(&pstDevice->stProcessSem);
    s32Ret = pstDevice->stDeviceOps.fpSetWindow(pstDevice, pstWinRect, &stBuf);
    if (s32Ret == MI_SUCCESS)
    {
        if (pstDevice->stDeviceOps.fpSetTimingSyncOnOff)
        {
            pstDevice->stDeviceOps.fpSetTimingSyncOnOff(pstDevice, FALSE);
        }
        pstDevice->stDeviceOps.fpEndTransaction(pstDevice);
        CamOsMemcpy(&pstDevice->stRect, pstWinRect, sizeof(MI_FB_Rectangle_t));
    }
    CamOsTsemUp(&pstDevice->stProcessSem);
    return s32Ret;
}

MI_S32 MI_FB_IMPL_GetDisplayLayerAttr(MI_U8 u8FbId, MI_FB_DisplayLayerAttr_t *pstDisplayLayerAttr)
{
    MI_FB_IMPL_Device_t *pstDevice       = NULL;
    MI_U32               u32ScreenWidth  = 0;
    MI_U32               u32ScreenHeight = 0;

    _MI_FB_IMPL_GetDevice(u8FbId, &pstDevice);
    MI_FB_CHECK_POINTER(1495, pstDevice, MI_ERR_FB_INVALID_DEVID);
    MI_FB_CHECK_OPEN(1496, pstDevice);
    if (pstDevice->stDeviceOps.fpGetScreenSize)
    {
        pstDevice->stDeviceOps.fpGetScreenSize(pstDevice, &u32ScreenWidth, &u32ScreenHeight);
    }
    pstDisplayLayerAttr->u32Xpos             = pstDevice->stRect.u16Xpos;
    pstDisplayLayerAttr->u32YPos             = pstDevice->stRect.u16Ypos;
    pstDisplayLayerAttr->u32dstWidth         = pstDevice->stRect.u16Width;
    pstDisplayLayerAttr->u32dstHeight        = pstDevice->stRect.u16Height;
    pstDisplayLayerAttr->u32DisplayWidth     = pstDevice->stVarScreenInfo.u32Xres;
    pstDisplayLayerAttr->u32DisplayHeight    = pstDevice->stVarScreenInfo.u32Yres;
    pstDisplayLayerAttr->u32ScreenWidth      = u32ScreenWidth;
    pstDisplayLayerAttr->u32ScreenHeight     = u32ScreenHeight;
    pstDisplayLayerAttr->eFbColorFmt         = pstDevice->ePixelFmt;
    pstDisplayLayerAttr->eFbOutputColorSpace = pstDevice->eOutputColorSpace;
    pstDisplayLayerAttr->eFbDestDisplayPlane = pstDevice->eFbDestDisplayPlane;
    pstDisplayLayerAttr->bPreMul             = pstDevice->bPremultiply;
    return MI_SUCCESS;
}

MI_S32 MI_FB_IMPL_SetDisplayLayerAttr(MI_U8 u8FbId, MI_FB_DisplayLayerAttr_t *pstDisplayLayerAttr)
{
    MI_S32                s32Ret        = MI_SUCCESS;
    MI_BOOL               bUpdateWindow = FALSE;
    MI_FB_IMPL_Device_t * pstDevice     = NULL;
    MI_FB_ColorFmt_e      ePixelFmt     = E_MI_FB_COLOR_FMT_INVALID;
    MI_FB_Rectangle_t     stRect;
    MI_FB_VarScreenInfo_t stVarScreenInfo;
    MI_FB_IMPL_Buf_t      stBuf;
    MI_U16                u16Bpp = 0;

    _MI_FB_IMPL_GetDevice(u8FbId, &pstDevice);
    MI_FB_CHECK_POINTER(1530, pstDevice, MI_ERR_FB_INVALID_DEVID);
    MI_FB_CHECK_OPEN(1531, pstDevice);
    ePixelFmt = pstDevice->ePixelFmt;
    CamOsMemcpy(&stRect, &pstDevice->stRect, sizeof(MI_FB_Rectangle_t));
    CamOsMemcpy(&stVarScreenInfo, &pstDevice->stVarScreenInfo, sizeof(MI_FB_VarScreenInfo_t));
    if (pstDisplayLayerAttr->u32SetAttrMask & E_MI_FB_DISPLAYLAYER_ATTR_MASK_DISP_POS)
    {
        stRect.u16Xpos = pstDisplayLayerAttr->u32Xpos;
        stRect.u16Ypos = pstDisplayLayerAttr->u32YPos;
        bUpdateWindow  = TRUE;
    }
    if (pstDisplayLayerAttr->u32SetAttrMask & E_MI_FB_DISPLAYLAYER_ATTR_MASK_DISP_SIZE)
    {
        stRect.u16Width  = pstDisplayLayerAttr->u32dstWidth;
        stRect.u16Height = pstDisplayLayerAttr->u32dstHeight;
        bUpdateWindow    = TRUE;
    }
    if (pstDisplayLayerAttr->u32SetAttrMask & E_MI_FB_DISPLAYLAYER_ATTR_MASK_BUFFER_SIZE)
    {
        if (pstDisplayLayerAttr->u32DisplayWidth % pstDevice->stHwCap.u16WidthAlign || pstDisplayLayerAttr->u32DisplayHeight % pstDevice->stHwCap.u16HeightAlign)
        {
            DBG_ERR(1553, "Display width or height is not follow alignment.\n");
            return MI_ERR_FB_ILLEGAL_PARAM;
        }
        stVarScreenInfo.u32Xres = pstDisplayLayerAttr->u32DisplayWidth;
        stVarScreenInfo.u32Yres = pstDisplayLayerAttr->u32DisplayHeight;
        if (!(pstDisplayLayerAttr->u32SetAttrMask & E_MI_FB_DISPLAYLAYER_ATTR_MASK_DISP_SIZE))
        {
            if (pstDevice->stHwCap.eScaleUpType == E_MHAL_RGN_SCALEUP_TYPE_MAX || stRect.u16Width < stVarScreenInfo.u32Xres || stRect.u16Height < stVarScreenInfo.u32Yres)
            {
                stRect.u16Width  = stVarScreenInfo.u32Xres;
                stRect.u16Height = stVarScreenInfo.u32Yres;
            }
        }
        bUpdateWindow = TRUE;
    }
    if (pstDisplayLayerAttr->u32SetAttrMask & E_MI_FB_DISPLAYLAYER_ATTR_MASK_COLOR_FMB)
    {
        ePixelFmt     = pstDisplayLayerAttr->eFbColorFmt;
        bUpdateWindow = TRUE;
    }
    if (stRect.u16Width < stVarScreenInfo.u32Xres || stRect.u16Height < stVarScreenInfo.u32Yres)
    {
        DBG_ERR(1584, "This GOP not support scale down, src[%d,%d] dst[%d,%d]\n", stVarScreenInfo.u32Xres, stVarScreenInfo.u32Yres, stRect.u16Width, stRect.u16Height);
        return MI_ERR_FB_ILLEGAL_PARAM;
    }
    if (bUpdateWindow)
    {
        MI_U32 u32LineLength      = 0;
        MI_U16 u16OldBitsPerPixel = 0;

        CamOsMemset(&stBuf, 0, sizeof(MI_FB_IMPL_Buf_t));
        u16Bpp = MI_FB_GET_BPP(ePixelFmt);
        if (u16Bpp == MI_FB_INVALID_BPP)
        {
            DBG_ERR(1597, "[fb:%d] invalid colorfmt", u8FbId);
            return MI_ERR_FB_ILLEGAL_PARAM;
        }
        stVarScreenInfo.u32BitsPerPixel = u16Bpp;
        stVarScreenInfo.u32Xres_virtual = stVarScreenInfo.u32Xres;
        stVarScreenInfo.u32Xoffset      = 0;
        stVarScreenInfo.u32Yoffset      = 0;
        u32LineLength                   = MI_FB_ALIGN_UP((stVarScreenInfo.u32Xres_virtual * u16Bpp) >> 3, pstDevice->stHwCap.u16PitchAlign);
        if (u32LineLength == 0 || stVarScreenInfo.u32Yres == 0 || stVarScreenInfo.u32Yres > pstDevice->stFixScreenInfo.u32SmemLen / u32LineLength)
        {
            DBG_ERR(__LINE__, "[fb:%d] buffer size[%d,%d] is zero or does not fit in the framebuffer\n", u8FbId, stVarScreenInfo.u32Xres, stVarScreenInfo.u32Yres);
            return MI_ERR_FB_ILLEGAL_PARAM;
        }
        stBuf.eColorFmt                 = ePixelFmt;
        stBuf.u32HotSpotX               = 0;
        stBuf.u32HotSpotY               = 0;
        stBuf.u32Width                  = stVarScreenInfo.u32Xres;
        stBuf.u32Height                 = stVarScreenInfo.u32Yres;
        stBuf.u32Stride                 = u32LineLength;
        CamOsTsemDown(&pstDevice->stProcessSem);
        u16OldBitsPerPixel         = pstDevice->u16BitsPerPixel;
        pstDevice->u16BitsPerPixel = u16Bpp;
        s32Ret                     = pstDevice->stDeviceOps.fpSetWindow(pstDevice, &stRect, &stBuf);
        if (s32Ret != MI_SUCCESS)
        {
            pstDevice->u16BitsPerPixel = u16OldBitsPerPixel;
        }
        else
        {
            CamOsMemcpy(&pstDevice->stRect, &stRect, sizeof(MI_FB_Rectangle_t));
            if ((pstDisplayLayerAttr->u32SetAttrMask & E_MI_FB_DISPLAYLAYER_ATTR_MASK_DISP_SIZE) && pstDevice->stDeviceOps.fpSetTimingSyncOnOff)
            {
                pstDevice->stDeviceOps.fpSetTimingSyncOnOff(pstDevice, FALSE);
            }
            _MI_FB_IMPL_SetBitfield(ePixelFmt, &stVarScreenInfo);
            _MI_FB_IMPL_SetVisualMode(stVarScreenInfo.u32BitsPerPixel, &pstDevice->stFixScreenInfo);
            stVarScreenInfo.u32Yres_virtual          = pstDevice->stFixScreenInfo.u32SmemLen / u32LineLength;
            pstDevice->stFixScreenInfo.u32LineLength = u32LineLength;
            pstDevice->stFixScreenInfo.u16XpanStep   = pstDevice->stHwCap.u16PitchAlign << 3 / u16Bpp;
            CamOsMemcpy(&pstDevice->stVarScreenInfo, &stVarScreenInfo, sizeof(MI_FB_VarScreenInfo_t));
            pstDevice->ePixelFmt = stBuf.eColorFmt;
            if (pstDisplayLayerAttr->u32SetAttrMask & E_MI_FB_DISPLAYLAYER_ATTR_MASK_COLOR_FMB)
            {
                MI_FB_GlobalAlpha_t stAlpha;

                CamOsMemset(&stAlpha, 0, sizeof(MI_FB_GlobalAlpha_t));
                stAlpha.u8AlphaMode   = E_MI_FB_ALPHA_CHANNEL;
                stAlpha.u16PlaneAlpha = 0;
                stAlpha.u8Alpha0      = 0;
                stAlpha.u8Alpha1      = 0xFF;
                stAlpha.u8GlobalAlpha = 0xFF;
                pstDevice->stDeviceOps.fpSetAlpha(pstDevice, &stAlpha);
                CamOsMemcpy(&pstDevice->stAlpha, &stAlpha, sizeof(MI_FB_GlobalAlpha_t));
            }
            pstDevice->stDeviceOps.fpEndTransaction(pstDevice);
        }
        CamOsTsemUp(&pstDevice->stProcessSem);
    }
    return s32Ret;
}

MI_S32 MI_FB_IMPL_GetCursorAttr(MI_U8 u8FbId, MI_FB_CursorAttr_t *pstCursorAttr)
{
    return MI_ERR_FB_NOT_SUPPORT;
}

MI_S32 MI_FB_IMPL_GetCursorImageInfo(MI_U8 u8FbId, MI_FB_CursorImage_t *pstCursorImageInfo, void **pVirAddr)
{
    return MI_ERR_FB_NOT_SUPPORT;
}

MI_S32 MI_FB_IMPL_SetCursorAttr(MI_U8 u8FbId, MI_FB_CursorAttr_t *pstCursorAttr)
{
    return MI_ERR_FB_NOT_SUPPORT;
}

MI_S32 MI_FB_IMPL_GetAlpha(MI_U8 u8FbId, MI_FB_GlobalAlpha_t *pstAlpha)
{
    MI_FB_IMPL_Device_t *pstDevice = NULL;

    _MI_FB_IMPL_GetDevice(u8FbId, &pstDevice);
    MI_FB_CHECK_POINTER(1900, pstDevice, MI_ERR_FB_INVALID_DEVID);
    MI_FB_CHECK_OPEN(1901, pstDevice);
    CamOsMemcpy(pstAlpha, &pstDevice->stAlpha, sizeof(MI_FB_GlobalAlpha_t));
    return MI_SUCCESS;
}

MI_S32 MI_FB_IMPL_SetAlpha(MI_U8 u8FbId, MI_FB_GlobalAlpha_t *pstAlpha)
{
    MI_S32               s32Ret    = MI_SUCCESS;
    MI_FB_IMPL_Device_t *pstDevice = NULL;

    _MI_FB_IMPL_GetDevice(u8FbId, &pstDevice);
    MI_FB_CHECK_POINTER(1914, pstDevice, MI_ERR_FB_INVALID_DEVID);
    MI_FB_CHECK_OPEN(1915, pstDevice);
    if (CamOsMemcmp(&pstDevice->stAlpha, pstAlpha, sizeof(MI_FB_GlobalAlpha_t)) == 0)
    {
        DBG_INFO(1919, "fb:%d alpha setting is not changed\n", u8FbId);
        return MI_SUCCESS;
    }
    CamOsTsemDown(&pstDevice->stProcessSem);
    s32Ret = pstDevice->stDeviceOps.fpSetAlpha(pstDevice, pstAlpha);
    if (s32Ret == MI_SUCCESS)
    {
        CamOsMemcpy(&pstDevice->stAlpha, pstAlpha, sizeof(MI_FB_GlobalAlpha_t));
    }
    pstDevice->stDeviceOps.fpEndTransaction(pstDevice);
    CamOsTsemUp(&pstDevice->stProcessSem);
    return s32Ret;
}

MI_S32 MI_FB_IMPL_GetColorKey(MI_U8 u8FbId, MI_FB_ColorKey_t *pstClrKey)
{
    MI_FB_IMPL_Device_t *pstDevice = NULL;

    _MI_FB_IMPL_GetDevice(u8FbId, &pstDevice);
    MI_FB_CHECK_POINTER(1939, pstDevice, MI_ERR_FB_INVALID_DEVID);
    MI_FB_CHECK_OPEN(1940, pstDevice);
    CamOsMemcpy(pstClrKey, &pstDevice->stClrKey, sizeof(MI_FB_ColorKey_t));
    return MI_SUCCESS;
}

MI_S32 MI_FB_IMPL_SetColorKey(MI_U8 u8FbId, MI_FB_ColorKey_t *pstClrKey)
{
    MI_S32               s32Ret    = MI_SUCCESS;
    MI_FB_IMPL_Device_t *pstDevice = NULL;

    _MI_FB_IMPL_GetDevice(u8FbId, &pstDevice);
    MI_FB_CHECK_POINTER(1953, pstDevice, MI_ERR_FB_INVALID_DEVID);
    MI_FB_CHECK_OPEN(1954, pstDevice);
    if (CamOsMemcmp(&pstDevice->stClrKey, pstClrKey, sizeof(MI_FB_ColorKey_t)) == 0)
    {
        DBG_INFO(1958, "fb:%d color key setting is not changed\n", u8FbId);
        return MI_SUCCESS;
    }
    CamOsTsemDown(&pstDevice->stProcessSem);
    s32Ret = pstDevice->stDeviceOps.fpSetColorKey(pstDevice, pstClrKey);
    if (s32Ret == MI_SUCCESS)
    {
        CamOsMemcpy(&pstDevice->stClrKey, pstClrKey, sizeof(MI_FB_ColorKey_t));
    }
    pstDevice->stDeviceOps.fpEndTransaction(pstDevice);
    CamOsTsemUp(&pstDevice->stProcessSem);
    return s32Ret;
}

MI_S32 MI_FB_IMPL_GetCmap(MI_U8 u8FbId, MI_FB_Cmap_t *pstCmap)
{
    MI_S32               s32Ret    = MI_SUCCESS;
    MI_FB_IMPL_Device_t *pstDevice = NULL;

    _MI_FB_IMPL_GetDevice(u8FbId, &pstDevice);
    MI_FB_CHECK_POINTER(1980, pstDevice, MI_ERR_FB_INVALID_DEVID);
    MI_FB_CHECK_OPEN(1981, pstDevice);
    if (!pstCmap->u32Len || !pstCmap->pu16Red || !pstCmap->pu16Green || !pstCmap->pu16Blue || !pstCmap->pu16Transp)
    {
        DBG_ERR(1985, "[fb:%d] invalid param, get cmap failed\n", u8FbId);
        return MI_ERR_FB_NULL_PTR;
    }
    _MI_FB_IMPL_CopyCmapToUser(&pstDevice->stCmap, pstCmap);
    return s32Ret;
}

MI_S32 MI_FB_IMPL_SetCmap(MI_U8 u8FbId, MI_FB_Cmap_t *pstCmap)
{
    MI_S32               s32Ret    = MI_SUCCESS;
    MI_FB_IMPL_Device_t *pstDevice = NULL;
    MI_FB_Cmap_t         stCmap;

    _MI_FB_IMPL_GetDevice(u8FbId, &pstDevice);
    MI_FB_CHECK_POINTER(2001, pstDevice, MI_ERR_FB_INVALID_DEVID);
    MI_FB_CHECK_OPEN(2002, pstDevice);
    if (pstCmap->u32Len > MI_FB_CMAP_LEN || pstCmap->u32Start > MI_FB_CMAP_LEN - pstCmap->u32Len)
    {
        DBG_ERR(__LINE__, "[fb:%d] cmap start %d, len %d is out of range\n", u8FbId, pstCmap->u32Start, pstCmap->u32Len);
        return MI_ERR_FB_ILLEGAL_PARAM;
    }
    CamOsMemset(&stCmap, 0, sizeof(MI_FB_Cmap_t));
    s32Ret = _MI_FB_IMPL_AllocCmap(&stCmap, pstCmap->u32Len, pstCmap->pu16Transp != NULL);
    if (s32Ret != MI_SUCCESS)
    {
        s32Ret = MI_ERR_FB_NOMEM;
        goto set_palette_err;
    }
    _MI_FB_IMPL_CopyCmapFromUser(pstCmap, &stCmap);
    if (pstDevice->stDeviceOps.fpSetCmap)
    {
        if (pstDevice->bInitialized)
        {
            CamOsTsemDown(&pstDevice->stProcessSem);
            s32Ret = pstDevice->stDeviceOps.fpSetCmap(pstDevice, &stCmap);
            CamOsTsemUp(&pstDevice->stProcessSem);
        }
        if (s32Ret == MI_SUCCESS)
        {
            _MI_FB_IMPL_StoreCmap(&stCmap, &pstDevice->stCmap);
        }
    }
set_palette_err:
    _MI_FB_IMPL_DeallocCmap(&stCmap);
    return s32Ret;
}

MI_S32 MI_FB_IMPL_GetShow(MI_U8 u8FbId, MI_BOOL *pbShown)
{
    MI_FB_IMPL_Device_t *pstDevice = NULL;

    _MI_FB_IMPL_GetDevice(u8FbId, &pstDevice);
    MI_FB_CHECK_POINTER(2039, pstDevice, MI_ERR_FB_INVALID_DEVID);
    MI_FB_CHECK_OPEN(2040, pstDevice);
    *pbShown = pstDevice->bShown;
    return MI_SUCCESS;
}

MI_S32 MI_FB_IMPL_SetShow(MI_U8 u8FbId, MI_BOOL bShown)
{
    MI_S32               s32Ret    = MI_SUCCESS;
    MI_FB_IMPL_Device_t *pstDevice = NULL;

    _MI_FB_IMPL_GetDevice(u8FbId, &pstDevice);
    MI_FB_CHECK_POINTER(2053, pstDevice, MI_ERR_FB_INVALID_DEVID);
    MI_FB_CHECK_OPEN(2054, pstDevice);
    CamOsTsemDown(&pstDevice->stProcessSem);
    s32Ret = pstDevice->stDeviceOps.fpSetShow(pstDevice, bShown);
    if (s32Ret == MI_SUCCESS)
    {
        pstDevice->bShown = bShown;
    }
    pstDevice->stDeviceOps.fpEndTransaction(pstDevice);
    CamOsTsemUp(&pstDevice->stProcessSem);
    return s32Ret;
}

MI_S32 MI_FB_IMPL_GetCompressionInfo(MI_U8 u8FbId, MI_FB_Compression_t *pstCompression)
{
    return MI_ERR_FB_NOT_SUPPORT;
}

MI_S32 MI_FB_IMPL_SetCompressionInfo(MI_U8 u8FbId, MI_FB_Compression_t *pstCompression)
{
    return MI_ERR_FB_NOT_SUPPORT;
}
