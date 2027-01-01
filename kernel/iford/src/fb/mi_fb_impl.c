#include <linux/string.h>
#include "mi_common_datatype.h"

#include "mi_fb_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "cam_os_wrapper.h"
#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "common/cjson.h"
#include "mi_fb_impl_datatype.h"
#include "common/mi_common_modparam.h"
#include "common/mi_common_cjson.h"
#include "mi_fb_normal.h"
#include "mi_fb_log.h"

#define MI_FB_CHECK_OPEN(line, pstDevice)                                              \
    do                                                                                 \
    {                                                                                  \
        if ((pstDevice)->u32RefCnt == 0)                                               \
        {                                                                              \
            DBG_EXIT_ERR(line, "FB did not open\n", MI_SYS_Proc_FuncName(), line);     \
            return MI_ERR_FB_BUSY;                                                     \
        }                                                                              \
    } while (0)
#define MI_FB_CHECK_POINTER(line, ptr, ret)                       \
    do                                                            \
    {                                                             \
        if ((ptr) == NULL)                                        \
        {                                                         \
            DBG_EXIT_ERR(line, "parameter pointer is null.\n");   \
            return ret;                                           \
        }                                                         \
    } while (0)

/* Each of the two cursor buffers, 128x128 with 4 bytes per pixel */
#define FB_CURSOR_BUF_SIZE 0x10000

cJSON *mi_common_CjsonGetCustomerCjson(const char *path);
MI_S32 MI_FB_IMPL_Close(MI_U8 u8FbId);
CamProcEntry_t *MI_DEVICE_GetSelfDir_fb(void);

static MI_FB_IMPL_Device_t *_MI_FB_IMPL_CreateDeviceByType(MI_BOOL bSupportCursor);




MI_FB_IMPL_ModInfo_t g_stFbModInfo;


MI_U8 *gp_u8defaultMmaHeapName = (MI_U8 *)"mma_heap_fb";


MI_U8 g_au8ReservedMemName[128] = {102, 98};


MI_FB_IMPL_ModRefOpsParam_t *gp_stFbModDbgPams;

static MI_PHY _MI_FB_IMPL_AllocScreenMem(MI_U8 u8FbId, MI_U32 u32MemLen)
{
    MI_S32 MVar1;
    MI_SYS_DRV_HANDLE pvVar3;
    MI_PHY phyAddr;
    MI_SYS_AllocInfo_t stAllocInfo;

    stAllocInfo.bTail = 0;
    memset((u8 *)&stAllocInfo + 1, 0, 3);
    phyAddr = 0;
    pvVar3 = g_stFbModInfo.ppstDevice[u8FbId]->hFbModHandle;
    stAllocInfo.u32Align = 0x1000;
    MVar1 = g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapAlloc2 (pvVar3,0,gp_u8defaultMmaHeapName,(MI_U8 *)"MI_FB",u32MemLen,&phyAddr, &stAllocInfo);
    if (MVar1 != 0)
    {
        DBG_WRN(80, "alloc memory from heap:\"%s\" failed, size:%d. Try alloc from default mma heap.\n", (char *)gp_u8defaultMmaHeapName, u32MemLen);
        MVar1 = g_mi_sys_internal_apis.mi_sys_PrivateDevChnHeapAlloc2 (pvVar3,0,NULL,(MI_U8 *)"MI_FB",u32MemLen,&phyAddr,&stAllocInfo);
        if (MVar1 != 0)
        {
            DBG_ERR(86, "alloc memory failed, size:%d", u32MemLen);
            phyAddr = 0;
        }
    }
    return phyAddr;
}

static MI_S32 _MI_FB_IMPL_ReleaseScreenMem(MI_PHY phyAddr)
{
    MI_S32 MVar1;
    MI_S32 MVar2;

    MVar1 = g_mi_sys_internal_apis.mi_sys_MMA_Free(phyAddr);
    MVar2 = 0;
    if (MVar1 != 0)
    {
        DBG_ERR(97, "release memory(%llx) failed\n", phyAddr);
        MVar2 = MI_ERR_FB_BADADDR;
    }
    return MVar2;
}

static MI_FB_ColorFmt_e _MI_FB_IMPL_GetClrFmt(MI_FB_VarScreenInfo_t *pstVarScreenInfo)
{
    MI_FB_ColorFmt_e MVar1;
    u32 uVar2;
    MI_U32 MVar3;

    uVar2 = pstVarScreenInfo->u32BitsPerPixel;
    if (uVar2 != 0x10)
    {
        if (uVar2 < 0x11)
        {
            if ((uVar2 == 1) || (uVar2 == 8))
            {
                MVar1 = E_MI_FB_COLOR_FMT_I8;
                pstVarScreenInfo->stBitFieldRed.u32Offset = 0;
                pstVarScreenInfo->stBitFieldRed.u32Length = 8;
                pstVarScreenInfo->stBitFieldGreen.u32Offset = 0;
                pstVarScreenInfo->stBitFieldGreen.u32Length = 8;
                pstVarScreenInfo->stBitFieldBlue.u32Offset = 0;
                pstVarScreenInfo->stBitFieldBlue.u32Length = 8;
                pstVarScreenInfo->stBitFieldTransp.u32Offset = 0;
                pstVarScreenInfo->stBitFieldTransp.u32Length = 0;
                goto LAB_60001dec;
            }
        }
        else if (uVar2 == 0x20)
        {
            pstVarScreenInfo->stBitFieldBlue.u32Offset = 0;
            pstVarScreenInfo->stBitFieldRed.u32Offset = 0x10;
            pstVarScreenInfo->stBitFieldRed.u32Length = 8;
            pstVarScreenInfo->stBitFieldBlue.u32Length = 8;
            pstVarScreenInfo->stBitFieldGreen.u32Offset = 8;
            pstVarScreenInfo->stBitFieldGreen.u32Length = 8;
            pstVarScreenInfo->stBitFieldTransp.u32Offset = 0x18;
            pstVarScreenInfo->stBitFieldTransp.u32Length = 8;
            MVar1 = E_MI_FB_COLOR_FMT_ARGB8888;
            goto LAB_60001dec;
        }
        MVar1 = E_MI_FB_COLOR_FMT_INVALID;
        goto LAB_60001dec;
    }
    if (pstVarScreenInfo->stBitFieldTransp.u32Length == 0)
    {
        if (pstVarScreenInfo->stBitFieldRed.u32Length == 0x10)
        {
            pstVarScreenInfo->stBitFieldRed.u32Offset = 0;
            pstVarScreenInfo->stBitFieldGreen.u32Offset = 0;
            pstVarScreenInfo->stBitFieldGreen.u32Length = 0x10;
            pstVarScreenInfo->stBitFieldBlue.u32Offset = 0;
            pstVarScreenInfo->stBitFieldBlue.u32Length = 0x10;
            pstVarScreenInfo->stBitFieldTransp.u32Offset = 0;
            MVar1 = E_MI_FB_COLOR_FMT_YUV422;
            goto LAB_60001dec;
        }
    }
    else
    {
        MVar3 = pstVarScreenInfo->stBitFieldTransp.u32Offset;
        if (MVar3 == 0xf)
        {
            pstVarScreenInfo->stBitFieldBlue.u32Offset = 0;
            pstVarScreenInfo->stBitFieldBlue.u32Length = 5;
            pstVarScreenInfo->stBitFieldGreen.u32Offset = 5;
            pstVarScreenInfo->stBitFieldGreen.u32Length = 5;
            pstVarScreenInfo->stBitFieldRed.u32Offset = 10;
            pstVarScreenInfo->stBitFieldRed.u32Length = 5;
            pstVarScreenInfo->stBitFieldTransp.u32Length = 1;
            MVar1 = E_MI_FB_COLOR_FMT_ARGB1555;
            goto LAB_60001dec;
        }
        if (MVar3 == 0xc)
        {
            pstVarScreenInfo->stBitFieldBlue.u32Offset = 0;
            pstVarScreenInfo->stBitFieldBlue.u32Length = 4;
            pstVarScreenInfo->stBitFieldGreen.u32Offset = 4;
            pstVarScreenInfo->stBitFieldGreen.u32Length = 4;
            pstVarScreenInfo->stBitFieldRed.u32Offset = 8;
            pstVarScreenInfo->stBitFieldRed.u32Length = 4;
            pstVarScreenInfo->stBitFieldTransp.u32Length = 4;
            MVar1 = E_MI_FB_COLOR_FMT_ARGB4444;
            goto LAB_60001dec;
        }
    }
    pstVarScreenInfo->stBitFieldBlue.u32Offset = 0;
    pstVarScreenInfo->stBitFieldBlue.u32Length = 5;
    pstVarScreenInfo->stBitFieldGreen.u32Length = 6;
    pstVarScreenInfo->stBitFieldGreen.u32Offset = 5;
    pstVarScreenInfo->stBitFieldRed.u32Offset = 0xb;
    pstVarScreenInfo->stBitFieldRed.u32Length = 5;
    MVar1 = E_MI_FB_COLOR_FMT_RGB565;
    pstVarScreenInfo->stBitFieldTransp.u32Offset = 0;
    pstVarScreenInfo->stBitFieldTransp.u32Length = 0;
LAB_60001dec:
    pstVarScreenInfo->stBitFieldRed.u32MsbRight = 0;
    pstVarScreenInfo->stBitFieldGreen.u32MsbRight = 0;
    pstVarScreenInfo->stBitFieldBlue.u32MsbRight = 0;
    pstVarScreenInfo->stBitFieldTransp.u32MsbRight = 0;
    return MVar1;
}

static void _MI_FB_IMPL_SetVisualMode(MI_U32 u32BitsPerPixel, MI_FB_FixScreenInfo_t *pstFixScreenInfo)
{
    if ((u32BitsPerPixel == 0x10) || (u32BitsPerPixel == 0x20))
    {
        pstFixScreenInfo->u32Visual = 2;
    }
    else
        pstFixScreenInfo->u32Visual = (u32BitsPerPixel == 1) ? 0 : 3;
}

static void _MI_FB_IMPL_SetBitfield(MI_FB_ColorFmt_e eColorFmt, MI_FB_VarScreenInfo_t *pstVarScreenInfo)
{
    MI_U32 MVar1;
    MI_U32 MVar2;

    switch (eColorFmt)
    {
        case E_MI_FB_COLOR_FMT_RGB565:
            pstVarScreenInfo->stBitFieldGreen.u32Length = 6;
            pstVarScreenInfo->stBitFieldBlue.u32Offset = 0;
            pstVarScreenInfo->stBitFieldBlue.u32Length = 5;
            pstVarScreenInfo->stBitFieldGreen.u32Offset = 5;
            pstVarScreenInfo->stBitFieldRed.u32Offset = 0xb;
            pstVarScreenInfo->stBitFieldRed.u32Length = 5;
            goto LAB_60001f06;
        case E_MI_FB_COLOR_FMT_ARGB4444:
            MVar2 = 4;
            pstVarScreenInfo->stBitFieldRed.u32Offset = 8;
            pstVarScreenInfo->stBitFieldRed.u32Length = 4;
            MVar1 = 0xc;
            pstVarScreenInfo->stBitFieldGreen.u32Offset = 4;
            pstVarScreenInfo->stBitFieldGreen.u32Length = 4;
            pstVarScreenInfo->stBitFieldBlue.u32Offset = 0;
            pstVarScreenInfo->stBitFieldBlue.u32Length = 4;
            break;
        default:
            DBG_INFO(300, "set_fb_bitfield colorFmt=%d \n", eColorFmt);
            return;
        case E_MI_FB_COLOR_FMT_I8:
            MVar2 = 8;
            pstVarScreenInfo->stBitFieldRed.u32Offset = 0;
            goto LAB_60001f5c;
        case E_MI_FB_COLOR_FMT_ARGB8888:
            MVar2 = 8;
            pstVarScreenInfo->stBitFieldBlue.u32Offset = 0;
            pstVarScreenInfo->stBitFieldBlue.u32Length = 8;
            pstVarScreenInfo->stBitFieldRed.u32Offset = 0x10;
            pstVarScreenInfo->stBitFieldRed.u32Length = 8;
            MVar1 = 0x18;
            pstVarScreenInfo->stBitFieldGreen.u32Offset = 8;
            pstVarScreenInfo->stBitFieldGreen.u32Length = 8;
            break;
        case E_MI_FB_COLOR_FMT_ARGB1555:
            pstVarScreenInfo->stBitFieldGreen.u32Offset = 5;
            pstVarScreenInfo->stBitFieldGreen.u32Length = 5;
            pstVarScreenInfo->stBitFieldBlue.u32Offset = 0;
            pstVarScreenInfo->stBitFieldBlue.u32Length = 5;
            pstVarScreenInfo->stBitFieldRed.u32Offset = 10;
            pstVarScreenInfo->stBitFieldRed.u32Length = 5;
            pstVarScreenInfo->stBitFieldTransp.u32Offset = 0xf;
            MVar2 = 1;
            goto LAB_60001f20;
        case E_MI_FB_COLOR_FMT_YUV422:
            MVar2 = 0x10;
            pstVarScreenInfo->stBitFieldRed.u32Offset = 0;
        LAB_60001f5c:
            pstVarScreenInfo->stBitFieldRed.u32Length = MVar2;
            pstVarScreenInfo->stBitFieldGreen.u32Offset = 0;
            pstVarScreenInfo->stBitFieldGreen.u32Length = MVar2;
            pstVarScreenInfo->stBitFieldBlue.u32Offset = 0;
            pstVarScreenInfo->stBitFieldBlue.u32Length = MVar2;
        LAB_60001f06:
            MVar2 = 0;
            pstVarScreenInfo->stBitFieldTransp.u32Offset = 0;
            goto LAB_60001f20;
    }
    pstVarScreenInfo->stBitFieldTransp.u32Offset = MVar1;
LAB_60001f20:
    pstVarScreenInfo->stBitFieldTransp.u32Length = MVar2;
}

static void _MI_FB_IMPL_UnmapUser(void *pVirtAddr, u32 u32Size)
{
    if (pVirtAddr != NULL)
        CamOsMemUnmap(pVirtAddr,u32Size);
}

static MI_S32 _MI_FB_IMPL_CopyCmapFromUser(const MI_FB_Cmap_t *pstFrom, MI_FB_Cmap_t *pstTo)
{
    MI_S32 s32Ret = MI_ERR_FB_NOMEM;
    void *p1;
    void *p1_00;
    void *p1_01;
    void *p1_02;
    u32 uVar1;
    u32 uVar2;

    uVar1 = pstFrom->u32Len;
    uVar2 = pstTo->u32Len;
    if (uVar1 <= pstTo->u32Len)
        uVar2 = uVar1;
    p1 = CamOsMemMap(pstFrom->_pu64ReservedRed,uVar1 << 1,0);
    uVar2 = uVar2 << 1;
    p1_00 = CamOsMemMap(pstFrom->_pu64ReservedGreen,pstFrom->u32Len << 1,0);
    p1_01 = CamOsMemMap(pstFrom->_pu64ReservedBlue,pstFrom->u32Len << 1,0);
    p1_02 = NULL;
    if (pstFrom->pu16Transp != NULL)
        p1_02 = CamOsMemMap(pstFrom->_pu64ReservedTransp,pstFrom->u32Len << 1,0);
    if (p1 != NULL && p1_00 != NULL && p1_01 != NULL && (p1_02 != NULL || pstFrom->pu16Transp == NULL))
    {
        CamOsMemcpy(pstTo->pu16Red,p1,uVar2);
        CamOsMemcpy(pstTo->pu16Green,p1_00,uVar2);
        CamOsMemcpy(pstTo->pu16Blue,p1_01,uVar2);
        if (p1_02 != NULL)
            CamOsMemcpy(pstTo->pu16Transp,p1_02,uVar2);
        s32Ret = MI_SUCCESS;
    }
    _MI_FB_IMPL_UnmapUser(p1,uVar1 << 1);
    _MI_FB_IMPL_UnmapUser(p1_00,uVar1 << 1);
    _MI_FB_IMPL_UnmapUser(p1_01,uVar1 << 1);
    _MI_FB_IMPL_UnmapUser(p1_02,uVar1 << 1);
    return s32Ret;
}

static MI_S32 _MI_FB_IMPL_CopyCmapToUser(const MI_FB_Cmap_t *pstFrom, MI_FB_Cmap_t *pstTo)
{
    MI_S32 s32Ret = MI_ERR_FB_NOMEM;
    void *p0;
    void *p0_00;
    void *p0_01;
    void *p0_02;
    u32 uVar2;

    uVar2 = pstFrom->u32Len;
    if (pstTo->u32Len <= pstFrom->u32Len)
        uVar2 = pstTo->u32Len;
    if (uVar2 == 0)
        return MI_SUCCESS;
    uVar2 = uVar2 << 1;
    p0 = CamOsMemMap(pstTo->_pu64ReservedRed,uVar2,0);
    p0_00 = CamOsMemMap(pstTo->_pu64ReservedGreen,uVar2,0);
    p0_01 = CamOsMemMap(pstTo->_pu64ReservedBlue,uVar2,0);
    p0_02 = NULL;
    if (pstTo->pu16Transp != NULL)
        p0_02 = CamOsMemMap(pstTo->_pu64ReservedTransp,uVar2,0);
    if (p0 != NULL && p0_00 != NULL && p0_01 != NULL && (p0_02 != NULL || pstTo->pu16Transp == NULL))
    {
        CamOsMemcpy(p0,pstFrom->pu16Red,uVar2);
        CamOsMemcpy(p0_00,pstFrom->pu16Green,uVar2);
        CamOsMemcpy(p0_01,pstFrom->pu16Blue,uVar2);
        if (p0_02 != NULL)
            CamOsMemcpy(p0_02,pstFrom->pu16Transp,uVar2);
        s32Ret = MI_SUCCESS;
    }
    _MI_FB_IMPL_UnmapUser(p0,uVar2);
    _MI_FB_IMPL_UnmapUser(p0_00,uVar2);
    _MI_FB_IMPL_UnmapUser(p0_01,uVar2);
    _MI_FB_IMPL_UnmapUser(p0_02,uVar2);
    return s32Ret;
}

static MI_S32 _MI_FB_IMPL_AllocCmap(MI_FB_Cmap_t *pstCmap, MI_U32 u32Len, MI_BOOL bTransp)
{
    MI_S32 s32Ret  = MI_SUCCESS;
    MI_U32 u32Size = u32Len * sizeof(MI_U16);

    if (pstCmap->pu16Red || pstCmap->pu16Green || pstCmap->pu16Blue || pstCmap->pu16Transp)
    {
        goto exit;
    }
    if (u32Len == 0 || u32Len > 0xffffffff / sizeof(MI_U16))
    {
        DBG_ERR(368, "invalid cmap len:%d\n", u32Len);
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
    DBG_ERR(404, "alloc cmap failed\n");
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
    if (pstCmap->pu16Red != NULL)
        CamOsMemRelease(pstCmap->pu16Red);
    if (pstCmap->pu16Green != NULL)
        CamOsMemRelease(pstCmap->pu16Green);
    if (pstCmap->pu16Blue != NULL)
        CamOsMemRelease(pstCmap->pu16Blue);
    if (pstCmap->pu16Transp != NULL)
        CamOsMemRelease(pstCmap->pu16Transp);
    pstCmap->pu16Transp = NULL;
    pstCmap->pu16Blue = NULL;
    pstCmap->pu16Green = NULL;
    pstCmap->u32Len = 0;
    pstCmap->pu16Red = NULL;
}

static MI_FB_IMPL_Device_t *_MI_FB_IMPL_CreateDeviceByType(MI_BOOL bSupportCursor)
{
    MI_FB_IMPL_Device_t *pMVar1;

    pMVar1 = MI_FB_NORMAL_CreateDevice(bSupportCursor);
    if (pMVar1 != NULL)
    {
        pMVar1->eOverlayPath = E_MI_FB_OVERLAY_DISP_PATH;
        g_stFbModInfo.ppstDevice[g_stFbModInfo.u32DevCnt] = pMVar1;
        g_stFbModInfo.u32DevCnt = g_stFbModInfo.u32DevCnt + 1;
    }
    return pMVar1;
}

static void _MI_FB_IMPL_DestroyDevice(MI_FB_IMPL_Device_t *pstDevice)
{
    if (pstDevice->eOverlayPath == E_MI_FB_OVERLAY_DISP_PATH)
    {
        MI_FB_NORMAL_DestroyDevice(pstDevice);
        g_stFbModInfo.u32DevCnt = g_stFbModInfo.u32DevCnt - 1;
    }
    else
        DBG_ERR(523, "Unsupport overlay path");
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

static MI_U32 _MI_FB_IMPL_OnReset(MI_SYS_DRV_HANDLE hDrvHandle, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, void *pUsrData)
{
    return 0;
}

static MI_S32 _MI_FB_IMPL_OnSuspend(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    return 0;
}

static MI_S32 _MI_FB_IMPL_OnResume(MI_SYS_DRV_HANDLE hDrvHandle, MI_U8 u8PassId, struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_SYS_PmMode_e ePmMode, void *pUsrData)
{
    MI_S32 MVar2;
    struct MI_FB_IMPL_HwCursor_s *pMVar3;
    MI_FB_IMPL_Device_t *pstDevice;

    pstDevice = NULL;
    _MI_FB_IMPL_GetDevice((MI_U8)(MI_U32)pUsrData,&pstDevice);
    if (pstDevice == NULL)
    {
        DBG_EXIT_ERR(574, "parameter pointer is null.\n");
        MVar2 = -0x5ff5dfff;
    }
    else
    {
        (*pstDevice->stDeviceOps.fpResume)(pstDevice);
        pMVar3 = pstDevice->pstHwCursor;
        MVar2 = 0;
        if (pMVar3 != NULL)
        {
            (*pMVar3->stHwCursorOps.fpResume)(pMVar3);
            MVar2 = 0;
        }
    }
    return MVar2;
}

static MI_S32 _MI_FB_IMPL_ModuleRegister(MI_U8 u8FbId)
{
    MI_FB_IMPL_ModRefOpsParam_t *pMVar1;
    void * (*p_Var2)(mi_sys_ModuleDevInfo_t *, void *, void *, CamProcEntry_t *);
    mi_sys_ModuleDevInfo_t *p0;
    CamProcEntry_t *pCVar5;
    MI_SYS_DRV_HANDLE pvVar6;
    MI_FB_IMPL_Device_t *pMVar7;

    DBG_ENTER(589, "_MI_FB_IMPL_ModuleRegister Enter\n");
    p0 = CamOsMemAlloc(0x3a8);
    if (p0 == NULL)
    {
        DBG_ERR(593, "pstFbModInfo malloc failed!\n");
    }
    else
    {
        CamOsMemset(p0,0,0x3a8);
        p0->u16DevChnNum = 0;
        p0->eModuleId = E_MI_MODULE_ID_FB;
        p0->u8DevId = u8FbId;
        p0->astDevPassOps[0].OnResetDevPass = _MI_FB_IMPL_OnReset;
        p0->u8DevPassNum = 1;
        p0->astDevPassOps[0].OnSuspend = _MI_FB_IMPL_OnSuspend;
        p0->astDevPassOps[0].OnResume = _MI_FB_IMPL_OnResume;
        gp_stFbModDbgPams = CamOsMemAlloc(8);
        if (gp_stFbModDbgPams != NULL)
        {
            gp_stFbModDbgPams->pu8ReservedMemName = g_au8ReservedMemName;
            pMVar1 = gp_stFbModDbgPams;
            gp_stFbModDbgPams->pGetDevice = _MI_FB_IMPL_GetDevice;
            p_Var2 = g_mi_sys_internal_apis.mi_sys_RegisterDev;
            pCVar5 = MI_DEVICE_GetSelfDir_fb();
            pMVar7 = g_stFbModInfo.ppstDevice[(short)(u16)u8FbId];
            pvVar6 = (*p_Var2)(p0,NULL,pMVar1,pCVar5);
            pMVar7->hFbModHandle = pvVar6;
            CamOsMemRelease(p0);
            if (g_stFbModInfo.ppstDevice[(short)(u16)u8FbId]->hFbModHandle == (MI_SYS_DRV_HANDLE)0x0)
            {
                DBG_EXIT_ERR(630, "mi_sys_RegisterDev error.\n");
                return MI_ERR_FB_NULL_PTR;
            }
            return 0;
        }
        CamOsMemRelease(p0);
        DBG_ERR(610, "gp_stFbModDbgPams malloc failed!\n");
    }
    return MI_ERR_SYS_NOMEM;
}

static MI_S32 _MI_FB_IMPL_CfgLoadFbInfo(MI_U8 u8FbId)
{
    MI_FB_IMPL_Device_t *pMVar1;
    MI_FB_IMPL_Device_t *pMVar2;
    MI_S32 MVar3;
    u32 uVar4;
    int iVar5;
    MI_FB_IMPL_Device_t *pstDevice;
    MI_U8 au8StrId[16];

    au8StrId[0] = 0;
    au8StrId[1] = 0;
    au8StrId[2] = 0;
    au8StrId[3] = 0;
    au8StrId[4] = 0;
    au8StrId[5] = 0;
    au8StrId[6] = 0;
    au8StrId[7] = 0;
    au8StrId[8] = 0;
    au8StrId[9] = 0;
    au8StrId[10] = 0;
    au8StrId[0xb] = 0;
    au8StrId[0xc] = 0;
    au8StrId[0xd] = 0;
    au8StrId[0xe] = 0;
    au8StrId[0xf] = 0;
    pstDevice = NULL;
    _MI_FB_IMPL_GetDevice(u8FbId,&pstDevice);
    pMVar1 = pstDevice;
    if (pstDevice == NULL)
    {
        DBG_EXIT_ERR(645, "parameter pointer is null.\n");
        MVar3 = MI_ERR_FB_INVALID_DEVID;
    }
    else
    {
        CamOsSnprintf((char *)au8StrId,0x10,"SStar FB%d",(u32)u8FbId);
        uVar4 = CamOsStrlen((char *)au8StrId);
        CamOsMemcpy(&pMVar1->stFixScreenInfo,au8StrId,uVar4);
        pMVar1->stFixScreenInfo.u32Type = 0;
        pMVar1->stFixScreenInfo.u16XpanStep = 1;
        pMVar1->stFixScreenInfo.u16YpanStep = 1;
        pMVar1->stFixScreenInfo.u16YwrapStep = 1;
        switch (pstDevice->ePixelFmt)
        {
            case E_MI_FB_COLOR_FMT_RGB565:
            case E_MI_FB_COLOR_FMT_ARGB4444:
            case E_MI_FB_COLOR_FMT_ARGB1555:
            case E_MI_FB_COLOR_FMT_YUV422:
                iVar5 = 2;
                break;
            default:
                iVar5 = 0xffff;
                break;
            case E_MI_FB_COLOR_FMT_I8:
                iVar5 = 1;
                break;
            case E_MI_FB_COLOR_FMT_ARGB8888:
                iVar5 = 4;
        }
        MVar3 = 0;
        pMVar1->stFixScreenInfo.u32LineLength = iVar5 * (u32)pstDevice->stRect.u16Width;
        _MI_FB_IMPL_SetVisualMode(iVar5 << 3,&pMVar1->stFixScreenInfo);
        pMVar2 = pstDevice;
        *(u32 *)&pMVar1->stFixScreenInfo.phyMmioStart = 0x8000000;
        *(u32 *)((int)&pMVar1->stFixScreenInfo.phyMmioStart + 4) = 0;
        pMVar1->stFixScreenInfo.u32MmioLen = 0x10000000;
        pMVar1->stFixScreenInfo.u32Accel = 0;
        uVar4 = (u32)pstDevice->stRect.u16Width;
        pMVar1->stVarScreenInfo.u32Xres = uVar4;
        pMVar1->stVarScreenInfo.u32Yres = (u32)pstDevice->stRect.u16Height;
        pMVar1->stVarScreenInfo.u32Xres_virtual = uVar4;
        uVar4 = ((u32)(pstDevice->stFixScreenInfo.u32SmemLen) / (u32)(pstDevice->stFixScreenInfo.u32LineLength));
        pMVar1->stVarScreenInfo.u32BitsPerPixel = iVar5 << 3;
        pMVar1->stVarScreenInfo.u32Grayscale = 0;
        pMVar1->stVarScreenInfo.u32Yres_virtual = uVar4;
        _MI_FB_IMPL_SetBitfield(pMVar2->ePixelFmt,&pMVar1->stVarScreenInfo);
    }
    return MVar3;
}

static MI_S32 _MI_FB_IMPL_CfgAllocFbInfo(cJSON *pJsonFbDispPath, cJSON *pJsonFbVideoPath)
{
    MI_U32 u32FbdevCnt = 0;

    if (pJsonFbDispPath)
    {
        u32FbdevCnt += mi_common_CjsonGetArraySize(pJsonFbDispPath);
    }
    if (pJsonFbVideoPath)
    {
        u32FbdevCnt += mi_common_CjsonGetArraySize(pJsonFbVideoPath);
    }
    if (u32FbdevCnt == 0)
    {
        DBG_ERR(706, "Not found any fb device, please check config.json");
        return MI_ERR_FB_NOT_CONFIG;
    }
    g_stFbModInfo.ppstDevice = CamOsMemAlloc(u32FbdevCnt * sizeof(MI_FB_IMPL_Device_t *));
    if (!g_stFbModInfo.ppstDevice)
    {
        DBG_ERR(712, "Alloc failed, maybe out-of-memory");
        return MI_ERR_FB_NOMEM;
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_FB_IMPL_CfgParsing(void)
{
    void *pvVar1;
    cJSON *pJsonFbDispPath;
    cJSON *pcVar2;
    MI_S32 MVar3;
    int iVar4;
    cJSON *pcVar5;
    MI_FB_IMPL_Device_t *pMVar6;
    struct MI_FB_IMPL_Device_s *pMVar7;
    MI_S32 (*p_Var8)(struct MI_FB_IMPL_Device_s *, cJSON *);
    u32 uVar9;
    int p1;

    pvVar1 = mi_common_CjsonGetCustomerCjson(NULL);
    if (pvVar1 == NULL)
    {
        DBG_ERR(729, "mi_common_CjsonGetCustomerCjson failed, config file is not exist\n");
    }
    else
    {
        pvVar1 = mi_common_CjsonGetObjectItem(pvVar1,"mi_fb");
        if (pvVar1 != NULL)
        {
            pJsonFbDispPath = mi_common_CjsonGetObjectItem(pvVar1,"fb_device_disp_path");
            pcVar2 = mi_common_CjsonGetObjectItem(pvVar1,"fb_device_video_path");
            MVar3 = _MI_FB_IMPL_CfgAllocFbInfo(pJsonFbDispPath,pcVar2);
            if (MVar3 != 0)
                return MVar3;
            if (pJsonFbDispPath != NULL)
            {
                iVar4 = mi_common_CjsonGetArraySize(pJsonFbDispPath);
                for (p1 = 0; p1 != iVar4; p1 = p1 + 1)
                {
                    pcVar2 = mi_common_CjsonGetArrayItem(pJsonFbDispPath,p1);
                    pcVar5 = mi_common_CjsonGetObjectItem(pcVar2,"cursor");
                    if (pcVar5 == NULL)
                    {
                        pMVar7 = _MI_FB_IMPL_CreateDeviceByType(0);
                        if (pMVar7 == NULL)
                            return MI_ERR_FB_NOT_SUPPORT;
                        p_Var8 = pMVar7->stDeviceOps.fpConfig;
                    }
                    else
                    {
                        pMVar6 = _MI_FB_IMPL_CreateDeviceByType(1);
                        if (pMVar6 == NULL)
                            return MI_ERR_FB_NOT_SUPPORT;
                        MVar3 = (*pMVar6->stDeviceOps.fpConfig)(pMVar6,pcVar2);
                        if (MVar3 != 0)
                            return MVar3;
                        pMVar7 = (struct MI_FB_IMPL_Device_s *)pMVar6->pstHwCursor;
                        p_Var8 = (void *) ((MI_FB_IMPL_HwCursorOps_t *)&pMVar7->hFbModHandle)->fpConfig;
                        pcVar2 = pcVar5;
                    }
                    MVar3 = (*p_Var8)(pMVar7,pcVar2);
                    if (MVar3 != 0)
                        return MVar3;
                }
            }
            for (uVar9 = 0; uVar9 < g_stFbModInfo.u32DevCnt; uVar9 = uVar9 + 1)
                _MI_FB_IMPL_CfgLoadFbInfo((MI_U8)uVar9);
            return 0;
        }
        DBG_ERR(735, "Key \"mi_fb\", is not exist\n");
    }
    return MI_ERR_FB_UNEXIST;
}

MI_S32 MI_FB_IMPL_Init(void)
{
    MI_S32 MVar2;

    if (g_stFbModInfo.bInited != 0)
    {
        MVar2 = 0;
        g_stFbModInfo.u32RefCnt = g_stFbModInfo.u32RefCnt + 1;
    }
    else
    {
        MI_COMMON_MODPARAM_GETSTRING("E_MI_MODULE_ID_FB","default_reserved_mem_name",0x80,g_au8ReservedMemName);
        MVar2 = _MI_FB_IMPL_CfgParsing();
        if (MVar2 != 0)
        {
            DBG_ERR(838, "parsing ini config failed\n");
        }
        else
        {
            g_stFbModInfo.u32RefCnt = g_stFbModInfo.u32RefCnt + 1;
            g_stFbModInfo.bInited = 1;
        }
    }
    return MVar2;
}

MI_S32 MI_FB_IMPL_DeInit(void)
{
    u8 u8FbId;
    MI_FB_IMPL_Device_t *pMVar1;
    MI_FB_IMPL_Device_t *pstDevice;

    if (g_stFbModInfo.bInited != 0)
    {
        pMVar1 = (MI_FB_IMPL_Device_t *)(g_stFbModInfo.u32RefCnt - 1);
        g_stFbModInfo.u32RefCnt = (MI_U32)pMVar1;
        if (pMVar1 == NULL)
        {
            for (u8FbId = 0; u8FbId < g_stFbModInfo.u32DevCnt; u8FbId = u8FbId + 1)
            {
                pstDevice = pMVar1;
                _MI_FB_IMPL_GetDevice(u8FbId,&pstDevice);
                if ((pstDevice != NULL) && (pstDevice->u32RefCnt != 0))
                {
                    pstDevice->u32RefCnt = 1;
                    MI_FB_IMPL_Close(u8FbId);
                }
                _MI_FB_IMPL_DestroyDevice(pstDevice);
            }
            CamOsMemRelease(g_stFbModInfo.ppstDevice);
            g_stFbModInfo.bInited = 0;
        }
    }
    return 0;
}

MI_S32 MI_FB_IMPL_Open(MI_U8 u8FbId)
{
    MI_FB_IMPL_Device_t *pMVar1;
    MI_FB_IMPL_Device_t *pMVar2;
    u32 v2;
    int iVar4;
    int iVar5;
    MI_S32 MVar6;
    MI_PHY MVar7;
    MI_FB_IMPL_Device_t *pstDevice;

    v2 = (u32)u8FbId;
    MVar6 = 0;
    pstDevice = NULL;
    _MI_FB_IMPL_GetDevice(u8FbId,&pstDevice);
    pMVar1 = pstDevice;
    if (pstDevice == NULL)
    {
        MVar6 = MI_ERR_FB_INVALID_DEVID;
        DBG_EXIT_ERR(881, "parameter pointer is null.\n");
    }
    else if (pstDevice->u32RefCnt == 0)
    {
        MVar6 = _MI_FB_IMPL_ModuleRegister(u8FbId);
        pMVar2 = pstDevice;
        if (MVar6 == 0)
        {
            if (pstDevice->phyAddr == 0)
            {
                MVar7 = _MI_FB_IMPL_AllocScreenMem(u8FbId,pMVar1->stFixScreenInfo.u32SmemLen);
                pMVar2->phyAddr = MVar7;
                iVar4 = (int)pstDevice->phyAddr;
                iVar5 = *(int *)((int)&pstDevice->phyAddr + 4);
                MVar7 = pstDevice->phyAddr;
                if (iVar4 == 0 && iVar5 == 0)
                {
                    MVar6 = MI_ERR_FB_NOMEM;
                    DBG_ERR(901, "[fb:%d] alloc framebuff failed\n", v2);
                    goto LAB_60002a00;
                }
                *(int *)&pMVar1->stFixScreenInfo.phySmemStart = iVar4;
                *(int *)((int)&pMVar1->stFixScreenInfo.phySmemStart + 4) = iVar5;
                MVar6 = g_mi_sys_internal_apis.mi_sys_MemsetPa (MVar7,0,pMVar1->stFixScreenInfo.u32SmemLen);
                if (MVar6 != 0)
                    DBG_WRN(907, "[fb:%d] erase framebuffer failed, more info in kmsg.\n", v2);
            }
            MVar6 = _MI_FB_IMPL_AllocCmap(&pstDevice->stCmap,0x100,1);
            if (MVar6 == 0)
            {
                pstDevice->bShown = 0;
                CamOsMemset(&pstDevice->stClrKey,0,4);
                pstDevice->stAlpha.u8AlphaMode = 1;
                pstDevice->stAlpha.u16PlaneAlpha = 0;
                pstDevice->stAlpha.u8Alpha0 = 0;
                pstDevice->stAlpha.u8Alpha1 = 0xff;
                pstDevice->stAlpha.u8GlobalAlpha = 0xff;
                CamOsMemset(&pstDevice->stCompression,0,0xc);
                MVar6 = (*pstDevice->stDeviceOps.fpInit)(pstDevice);
                if (MVar6 == 0)
                {
                    pstDevice->u32RefCnt = pstDevice->u32RefCnt + 1;
                    goto LAB_60002a00;
                }
                _MI_FB_IMPL_DeallocCmap(&pstDevice->stCmap);
            }
            else
                DBG_ERR(913, "[fb:%d] cmap alloc failed\n", v2);
            _MI_FB_IMPL_ReleaseScreenMem(pstDevice->phyAddr);
            g_mi_sys_internal_apis.mi_sys_UnRegisterDev(pstDevice->hFbModHandle);
            pstDevice->hFbModHandle = (MI_SYS_DRV_HANDLE)0x0;
            pstDevice->phyAddr = 0;
            pMVar1->stFixScreenInfo.phySmemStart = 0;
        }
    }
    else
    {
        pstDevice->u32RefCnt = pstDevice->u32RefCnt + 1;
        DBG_KMSG(885, "[fb:%d] this fb has been opened\n", v2);
    }
LAB_60002a00:
    return MVar6;
}

MI_S32 MI_FB_IMPL_Close(MI_U8 u8FbId)
{
    struct MI_FB_IMPL_HwCursor_s *pMVar2;
    void *pvVar3;
    MI_S32 MVar4;
    MI_U32 MVar5;
    MI_FB_IMPL_Device_t *pstDevice;

    MVar4 = 0;
    pstDevice = NULL;
    _MI_FB_IMPL_GetDevice(u8FbId,&pstDevice);
    if (pstDevice == NULL)
    {
        DBG_EXIT_ERR(945, "parameter pointer is null.\n");
        MVar4 = MI_ERR_FB_INVALID_DEVID;
    }
    else if (pstDevice->u32RefCnt == 0)
    {
        DBG_ERR(948, "[fb:%d] this fb is not open.\n", (u32)u8FbId);
        MVar4 = MI_ERR_FB_BUSY;
    }
    else
    {
        MVar5 = pstDevice->u32RefCnt - 1;
        pstDevice->u32RefCnt = MVar5;
        if (MVar5 == 0)
        {
            pMVar2 = pstDevice->pstHwCursor;
            if ((pMVar2 != NULL) && (pMVar2->bInitialized != 0))
            {
                (*pMVar2->stHwCursorOps.fpDeinit)(pMVar2);
                pvVar3 = (void *)pstDevice->pstHwCursor->virHwCursorVaddr[0];
                if (pvVar3 != NULL)
                {
                    g_mi_sys_internal_apis.mi_sys_UnVmap(pvVar3);
                    pstDevice->pstHwCursor->virHwCursorVaddr[0] = 0;
                }
                pstDevice->pstHwCursor->bShown = 0;
                pstDevice->pstHwCursor->bInitialized = 0;
            }
            (*pstDevice->stDeviceOps.fpDeinit)(pstDevice);
            pstDevice->bShown = 0;
            _MI_FB_IMPL_DeallocCmap(&pstDevice->stCmap);
            if ((void *)pstDevice->virtAddr != NULL)
            {
                g_mi_sys_internal_apis.mi_sys_Munmap ((void *)pstDevice->virtAddr,pstDevice->stFixScreenInfo.u32SmemLen);
                pstDevice->virtAddr = 0;
            }
            if (pstDevice->phyAddr != 0)
            {
                g_mi_sys_internal_apis.mi_sys_MMA_Free(pstDevice->phyAddr);
                pstDevice->phyAddr = 0;
                pstDevice->stFixScreenInfo.phySmemStart = 0;
            }
            if (gp_stFbModDbgPams != NULL)
            {
                CamOsMemRelease(gp_stFbModDbgPams);
                gp_stFbModDbgPams = NULL;
            }
            g_mi_sys_internal_apis.mi_sys_UnRegisterDev(pstDevice->hFbModHandle);
            MVar4 = 0;
            pstDevice->hFbModHandle = (MI_SYS_DRV_HANDLE)0x0;
        }
        else
            DBG_KMSG(953, "[fb:%d] this fb may be used by others\n", (u32)u8FbId);
    }
    return MVar4;
}

MI_S32 MI_FB_IMPL_Mmap(MI_U8 u8FbId, MI_U32 u32Size, void **pVirAddr)
{
    void *                 pUsrVirAddr      = NULL;
    MI_FB_IMPL_Device_t *  pstDevice        = NULL;
    MI_FB_FixScreenInfo_t *pstFixScreenInfo = NULL;

    _MI_FB_IMPL_GetDevice(u8FbId, &pstDevice);
    MI_FB_CHECK_POINTER(1002, pstDevice, MI_ERR_FB_INVALID_DEVID);
    MI_FB_CHECK_OPEN(1003, pstDevice);
    if (pstDevice->virtAddr)
    {
        DBG_WRN(1007, "framebuff has been mapped\n");
        return MI_ERR_FB_EXIST;
    }
    pstFixScreenInfo = &pstDevice->stFixScreenInfo;
    if (pstFixScreenInfo->u32SmemLen != u32Size)
    {
        DBG_WRN(1014, "mmap frame buff size is not equal to total size\n");
        return MI_ERR_FB_ILLEGAL_PARAM;
    }
    g_mi_sys_internal_apis.mi_sys_Mmap(pstDevice->phyAddr, pstFixScreenInfo->u32SmemLen, &pUsrVirAddr, FALSE);
    if (!pUsrVirAddr)
    {
        DBG_ERR(1021, "mmap usr virt addr failed\n");
        return MI_ERR_FB_BADADDR;
    }
    *pVirAddr           = pUsrVirAddr;
    pstDevice->virtAddr = (MI_VIRT)pUsrVirAddr;
    return MI_SUCCESS;
}

MI_S32 MI_FB_IMPL_PanDisplay(MI_U8 u8FbId, MI_FB_VarScreenInfo_t *pstVarScreenInfo)
{
    MI_FB_IMPL_Device_t *pMVar1;
    u32 uVar3;
    MI_U32 MVar4;
    u32 uVar5;
    int iVar6;
    void (*p_Var7)(struct MI_FB_IMPL_Device_s *, MI_U8 *);
    MI_S32 MVar8;
    MI_FB_IMPL_Device_t *pstDevice;
    MI_FB_IMPL_Buf_t stBuf;

    pstDevice = NULL;
    _MI_FB_IMPL_GetDevice(u8FbId,&pstDevice);
    if (pstDevice == NULL)
    {
        MVar8 = MI_ERR_FB_INVALID_DEVID;
        DBG_EXIT_ERR(1038, "parameter pointer is null.\n");
    }
    else if (pstDevice->u32RefCnt == 0)
    {
        MI_SYS_Proc_FuncName();
        MVar8 = MI_ERR_FB_BUSY;
        DBG_EXIT_ERR(1039, "FB did not open\n");
    }
    else
    {
        uVar3 = pstVarScreenInfo->u32Xres;
        if ((((uVar3 == 0) || (uVar5 = pstVarScreenInfo->u32Yres, uVar5 == 0)) || (pstVarScreenInfo->u32Xres_virtual < pstVarScreenInfo->u32Xoffset + uVar3)) || (((pstVarScreenInfo->u32Yres_virtual < pstVarScreenInfo->u32Yoffset + uVar5 || (pstDevice->stRect.u16Width < uVar3)) || (pstDevice->stRect.u16Height < uVar5))))
        {
            MVar8 = MI_ERR_FB_ILLEGAL_PARAM;
            DBG_ERR(1047, "fb:%d invalid var info\n", (u32)u8FbId);
        }
        else if (pstDevice->bMaskPan == 0)
        {
            CamOsMemset(&stBuf,0,0x18);
            stBuf.u32HotSpotY = pstVarScreenInfo->u32Yoffset;
            stBuf.u32HotSpotX = pstVarScreenInfo->u32Xoffset;
            stBuf.eColorFmt = pstDevice->ePixelFmt;
            stBuf.u32Height = pstDevice->stVarScreenInfo.u32Yres;
            stBuf.u32Width = pstDevice->stVarScreenInfo.u32Xres;
            switch (stBuf.eColorFmt)
            {
                case E_MI_FB_COLOR_FMT_RGB565:
                case E_MI_FB_COLOR_FMT_ARGB4444:
                case E_MI_FB_COLOR_FMT_ARGB1555:
                case E_MI_FB_COLOR_FMT_YUV422:
                    iVar6 = 2;
                    break;
                default:
                    iVar6 = 0xffff;
                    break;
                case E_MI_FB_COLOR_FMT_I8:
                    iVar6 = 1;
                    break;
                case E_MI_FB_COLOR_FMT_ARGB8888:
                    iVar6 = 4;
            }
            stBuf.u32Stride = iVar6 * (stBuf.u32HotSpotX + stBuf.u32Width);
            MVar8 = (*pstDevice->stDeviceOps.fpSetWindow)(pstDevice,&pstDevice->stRect,&stBuf);
            if (MVar8 != 0)
                return MVar8;
            MVar8 = (*pstDevice->stDeviceOps.fpSetShow)(pstDevice,1);
            if (MVar8 != 0)
                return MVar8;
            (*pstDevice->stDeviceOps.fpEndTransaction)(pstDevice);
            pMVar1 = pstDevice;
            pstDevice->bShown = 1;
            uVar3 = pstDevice->stFixScreenInfo.u32SmemLen;
            pstDevice->stVarScreenInfo.u32Xoffset = pstVarScreenInfo->u32Xoffset;
            pstDevice->stVarScreenInfo.u32Yoffset = pstVarScreenInfo->u32Yoffset;
            MVar4 = pstVarScreenInfo->u32Xoffset + pstDevice->stVarScreenInfo.u32Xres;
            pstDevice->stVarScreenInfo.u32Xres_virtual = MVar4;
            uVar5 = MVar4 * pstDevice->stVarScreenInfo.u32BitsPerPixel >> 3;
            uVar3 = ((u32)(uVar3) / (u32)((-uVar5 & 0x1f) + uVar5));
            p_Var7 = pMVar1->stDeviceOps.fpTryReserveMem;
            pMVar1->stVarScreenInfo.u32Yres_virtual = uVar3;
            if (p_Var7 != NULL)
                (*p_Var7)(pMVar1,g_au8ReservedMemName);
            if (pstDevice->bMaskPan == 0)
                return 0;
            MVar8 = 0;
            DBG_INFO(1091, "Pandisplay operation masked\n");
        }
        else
        {
            MVar8 = 0;
            DBG_INFO(1052, "Pandisplay operation masked\n");
        }
    }
    return MVar8;
}

MI_S32 MI_FB_IMPL_WaitForVsync(MI_U8 u8FbId)
{
    MI_FB_IMPL_Device_t *pstDevice = NULL;

    _MI_FB_IMPL_GetDevice(u8FbId, &pstDevice);
    MI_FB_CHECK_POINTER(1103, pstDevice, MI_ERR_FB_INVALID_DEVID);
    MI_FB_CHECK_OPEN(1104, pstDevice);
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
    MI_FB_IMPL_Device_t *pMVar1;
    MI_FB_ColorFmt_e MVar3;
    u32 uVar5;
    MI_FB_IMPL_Device_t *pstDevice;
    MI_FB_VarScreenInfo_t stVarScreenInfo;

    pstDevice = NULL;
    _MI_FB_IMPL_GetDevice(u8FbId,&pstDevice);
    if (pstDevice == NULL)
        return MI_ERR_FB_INVALID_DEVID;
    if (pstDevice->u32RefCnt == 0)
    {
        MI_SYS_Proc_FuncName();
        DBG_EXIT_ERR(1132, "FB did not open\n");
        return MI_ERR_FB_BUSY;
    }
    CamOsMemcpy(&stVarScreenInfo,pstVarScreenInfo,0x6c);
    if (stVarScreenInfo.u32BitsPerPixel < 2)
    {
        stVarScreenInfo.u32BitsPerPixel = 1;
    }
    else if (stVarScreenInfo.u32BitsPerPixel < 9)
    {
        stVarScreenInfo.u32BitsPerPixel = 8;
    }
    else if (stVarScreenInfo.u32BitsPerPixel < 0x11)
    {
        stVarScreenInfo.u32BitsPerPixel = 0x10;
    }
    else
    {
        if (0x20 < stVarScreenInfo.u32BitsPerPixel)
        {
            DBG_ERR(1154, "fb:%d bits_pre_pixel illegal\n", (u32)u8FbId);
            return MI_ERR_FB_ILLEGAL_PARAM;
        }
        stVarScreenInfo.u32BitsPerPixel = 0x20;
    }
    MVar3 = _MI_FB_IMPL_GetClrFmt(&stVarScreenInfo);
    pMVar1 = pstDevice;
    if (MVar3 == E_MI_FB_COLOR_FMT_INVALID)
    {
        DBG_ERR(1161, "fb:%d invalid color fmt\n", (u32)u8FbId);
    }
    else
    {
        if (stVarScreenInfo.u32Xres == 0)
            stVarScreenInfo.u32Xres = pstDevice->stVarScreenInfo.u32Xres;
        if (stVarScreenInfo.u32Yres == 0)
            stVarScreenInfo.u32Yres = pstDevice->stVarScreenInfo.u32Yres;
        stVarScreenInfo.u32Xres_virtual = stVarScreenInfo.u32Xres + stVarScreenInfo.u32Xoffset;
        uVar5 = stVarScreenInfo.u32Xres_virtual * stVarScreenInfo.u32BitsPerPixel >> 3;
        uVar5 = (-uVar5 & 0x1f) + uVar5;
        stVarScreenInfo.u32Yres_virtual = ((u32)(pstDevice->stFixScreenInfo.u32SmemLen) / (u32)(uVar5));
        if (stVarScreenInfo.u32Yoffset + stVarScreenInfo.u32Yres <= stVarScreenInfo.u32Yres_virtual)
        {
            CamOsMemcpy(&pMVar1->stVarScreenInfo,&stVarScreenInfo,0x6c);
            _MI_FB_IMPL_SetVisualMode(stVarScreenInfo.u32BitsPerPixel,&pstDevice->stFixScreenInfo);
            pstDevice->stFixScreenInfo.u32LineLength = uVar5;
            pstDevice->ePixelFmt = MVar3;
            return 0;
        }
        DBG_ERR(1182, "fb:%d yres_virtual < yoffset + yres\n", (u32)u8FbId);
    }
    return MI_ERR_FB_ILLEGAL_PARAM;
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
    MI_FB_CHECK_POINTER(1212, pstDevice, MI_ERR_FB_INVALID_DEVID);
    MI_FB_CHECK_OPEN(1213, pstDevice);
    if (pVirAddr != (void *)pstDevice->virtAddr || u32Size != pstDevice->stFixScreenInfo.u32SmemLen)
    {
        DBG_ERR(1217, "invalid framebuff addr:%px size:%d\n", pVirAddr, u32Size);
        return MI_ERR_FB_ILLEGAL_PARAM;
    }
    g_mi_sys_internal_apis.mi_sys_Munmap(pVirAddr, u32Size);
    pstDevice->virtAddr = 0;
    return MI_SUCCESS;
}

MI_S32 MI_FB_IMPL_GetScreenLocation(MI_U8 u8FbId, MI_FB_Rectangle_t *pstWinRect)
{
    MI_FB_IMPL_Device_t *pstDevice = NULL;

    _MI_FB_IMPL_GetDevice(u8FbId, &pstDevice);
    MI_FB_CHECK_POINTER(1232, pstDevice, MI_ERR_FB_INVALID_DEVID);
    MI_FB_CHECK_OPEN(1233, pstDevice);
    pstWinRect->u16Xpos   = pstDevice->stRect.u16Xpos;
    pstWinRect->u16Ypos   = pstDevice->stRect.u16Ypos;
    pstWinRect->u16Width  = pstDevice->stRect.u16Width;
    pstWinRect->u16Height = pstDevice->stRect.u16Height;
    return MI_SUCCESS;
}

MI_S32 MI_FB_IMPL_SetScreenLocation(MI_U8 u8FbId, MI_FB_Rectangle_t *pstWinRect)
{
    MI_FB_IMPL_Device_t *pMVar1;
    MI_S32 MVar3;
    u32 uVar4;
    int iVar5;
    u32 uVar6;
    MI_S32 (*p_Var7)(struct MI_FB_IMPL_Device_s *, MI_BOOL);
    u32 uVar8;
    MI_FB_IMPL_Device_t *pstDevice;
    MI_FB_IMPL_Buf_t stBuf;

    pstDevice = NULL;
    _MI_FB_IMPL_GetDevice(u8FbId,&pstDevice);
    pMVar1 = pstDevice;
    if (pstDevice == NULL)
    {
        DBG_EXIT_ERR(1251, "parameter pointer is null.\n");
        return MI_ERR_FB_INVALID_DEVID;
    }
    if (pstDevice->u32RefCnt == 0)
    {
        MI_SYS_Proc_FuncName();
        DBG_EXIT_ERR(1252, "FB did not open\n");
        return MI_ERR_FB_BUSY;
    }
    uVar6 = (u32)pstWinRect->u16Width;
    if ((((pstDevice->stRect.u16Xpos == pstWinRect->u16Xpos) && (pstWinRect->u16Ypos == pstDevice->stRect.u16Ypos)) && (pstDevice->stRect.u16Width == uVar6)) && (pstWinRect->u16Height == pstDevice->stRect.u16Height))
    {
        DBG_INFO(1259, "fb:%d screen location setting is not changed\n", (u32)u8FbId);
        return 0;
    }
    uVar8 = pstDevice->stVarScreenInfo.u32Xres;
    if (uVar8 <= uVar6)
    {
        uVar4 = pstDevice->stVarScreenInfo.u32Yres;
        if (uVar4 <= pstWinRect->u16Height)
        {
            if (((uVar8 < uVar6) && (uVar4 < pstWinRect->u16Height)) && ((pstWinRect->u16Xpos != 0 || (pstWinRect->u16Ypos != 0))))
            {
                DBG_ERR(1272, "FB only support scale up at posx/posy at 0\n");
                return MI_ERR_FB_ILLEGAL_PARAM;
            }
            CamOsMemset(&stBuf,0,0x18);
            stBuf.u32HotSpotY = pMVar1->stVarScreenInfo.u32Yoffset;
            stBuf.u32HotSpotX = pMVar1->stVarScreenInfo.u32Xoffset;
            stBuf.eColorFmt = pstDevice->ePixelFmt;
            stBuf.u32Width = pMVar1->stVarScreenInfo.u32Xres;
            stBuf.u32Height = pMVar1->stVarScreenInfo.u32Yres;
            switch (stBuf.eColorFmt)
            {
                case E_MI_FB_COLOR_FMT_RGB565:
                case E_MI_FB_COLOR_FMT_ARGB4444:
                case E_MI_FB_COLOR_FMT_ARGB1555:
                case E_MI_FB_COLOR_FMT_YUV422:
                    iVar5 = 2;
                    break;
                default:
                    iVar5 = 0xffff;
                    break;
                case E_MI_FB_COLOR_FMT_I8:
                    iVar5 = 1;
                    break;
                case E_MI_FB_COLOR_FMT_ARGB8888:
                    iVar5 = 4;
            }
            stBuf.u32Stride = iVar5 * (stBuf.u32HotSpotX + stBuf.u32Width);
            MVar3 = (*pstDevice->stDeviceOps.fpSetWindow)(pstDevice,pstWinRect,&stBuf);
            if (MVar3 == 0)
            {
                p_Var7 = pstDevice->stDeviceOps.fpSetTimingSyncOnOff;
                if (p_Var7 != NULL)
                    (*p_Var7)(pstDevice,0);
                (*pstDevice->stDeviceOps.fpEndTransaction)(pstDevice);
                CamOsMemcpy(&pstDevice->stRect,pstWinRect,8);
                return 0;
            }
            return MVar3;
        }
    }
    DBG_ERR(1264, "fb:%d src size(%d,%d) is larger than dst size(%d,%d)\n", (u32)u8FbId, pMVar1->stVarScreenInfo.u32Xres, pMVar1->stVarScreenInfo.u32Yres, (u32)pstWinRect->u16Width, (u32)pstWinRect->u16Height);
    return MI_ERR_FB_ILLEGAL_PARAM;
}

MI_S32 MI_FB_IMPL_GetDisplayLayerAttr(MI_U8 u8FbId, MI_FB_DisplayLayerAttr_t *pstDisplayLayerAttr)
{
    MI_FB_IMPL_Device_t *pstDevice       = NULL;
    MI_U32               u32ScreenWidth  = 0;
    MI_U32               u32ScreenHeight = 0;

    _MI_FB_IMPL_GetDevice(u8FbId, &pstDevice);
    MI_FB_CHECK_POINTER(1305, pstDevice, MI_ERR_FB_INVALID_DEVID);
    MI_FB_CHECK_OPEN(1306, pstDevice);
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
    MI_FB_IMPL_Device_t *pMVar1;
    u32 uVar3;
    MI_S32 (*p_Var4)(struct MI_FB_IMPL_Device_s *, MI_BOOL);
    MI_U32 MVar5;
    int iVar6;
    MI_FB_ColorFmt_e eColorFmt;
    MI_BOOL bVar7;
    MI_BOOL bVar8;
    MI_BOOL bVar9;
    MI_BOOL bVar10;
    MI_FB_IMPL_Device_t *pstDevice;
    MI_FB_Rectangle_t stRect;
    MI_FB_GlobalAlpha_t stAlpha;
    MI_FB_IMPL_Buf_t stBuf;
    MI_FB_VarScreenInfo_t stVarScreenInfo;

    pstDevice = NULL;
    _MI_FB_IMPL_GetDevice(u8FbId,&pstDevice);
    if (pstDevice == NULL)
    {
        MVar5 = MI_ERR_FB_INVALID_DEVID;
        DBG_EXIT_ERR(1340, "parameter pointer is null.\n");
    }
    else if (pstDevice->u32RefCnt == 0)
    {
        MI_SYS_Proc_FuncName();
        MVar5 = MI_ERR_FB_BUSY;
        DBG_EXIT_ERR(1341, "FB did not open\n");
    }
    else
    {
        eColorFmt = pstDevice->ePixelFmt;
        CamOsMemcpy(&stRect,&pstDevice->stRect,8);
        CamOsMemcpy(&stVarScreenInfo,&pstDevice->stVarScreenInfo,0x6c);
        uVar3 = pstDisplayLayerAttr->u32SetAttrMask;
        bVar10 = (uVar3 & 1) != 0;
        if (bVar10)
        {
            stRect.u16Xpos = (MI_U16)pstDisplayLayerAttr->u32YPos;
            stRect.u16Ypos = stRect.u16Xpos;
        }
        bVar7 = (int)(uVar3 << 0x1e) < 0;
        if (bVar7)
        {
            stRect.u16Width = (MI_U16)pstDisplayLayerAttr->u32dstWidth;
            stRect.u16Height = (MI_U16)pstDisplayLayerAttr->u32dstHeight;
        }
        bVar8 = (int)(uVar3 << 0x1d) < 0;
        if (bVar8)
        {
            stVarScreenInfo.u32Xres = pstDisplayLayerAttr->u32DisplayWidth;
            stVarScreenInfo.u32Yres = pstDisplayLayerAttr->u32DisplayHeight;
        }
        bVar9 = (int)(uVar3 << 0x1a) < 0;
        if (bVar9)
            eColorFmt = pstDisplayLayerAttr->eFbColorFmt;
        if ((stRect.u16Width < stVarScreenInfo.u32Xres) || (stRect.u16Height < stVarScreenInfo.u32Yres))
        {
            MVar5 = MI_ERR_FB_ILLEGAL_PARAM;
            DBG_ERR(1372, "This GOP not support scale down, src[%d,%d] dst[%d,%d]\n", stVarScreenInfo.u32Xres, stVarScreenInfo.u32Yres, (u32)stRect.u16Width, (u32)stRect.u16Height);
        }
        else
        {
            MVar5 = 0;
            if (bVar9 || (bVar8 || (bVar7 || bVar10)))
            {
                CamOsMemset(&stBuf,0,0x18);
                switch (eColorFmt)
                {
                    case E_MI_FB_COLOR_FMT_RGB565:
                    case E_MI_FB_COLOR_FMT_ARGB4444:
                    case E_MI_FB_COLOR_FMT_ARGB1555:
                    case E_MI_FB_COLOR_FMT_YUV422:
                        iVar6 = 2;
                        break;
                    default:
                        iVar6 = 0xffff;
                        break;
                    case E_MI_FB_COLOR_FMT_I8:
                        iVar6 = 1;
                        break;
                    case E_MI_FB_COLOR_FMT_ARGB8888:
                        iVar6 = 4;
                }
                stBuf.u32HotSpotY = stVarScreenInfo.u32Yoffset;
                stBuf.u32HotSpotX = stVarScreenInfo.u32Xoffset;
                stBuf.u32Width = stVarScreenInfo.u32Xres;
                stBuf.u32Stride = iVar6 * (stVarScreenInfo.u32Xoffset + stVarScreenInfo.u32Xres);
                stBuf.u32Height = stVarScreenInfo.u32Yres;
                stBuf.eColorFmt = eColorFmt;
                MVar5 = (*pstDevice->stDeviceOps.fpSetWindow)(pstDevice,&stRect,&stBuf);
                if (MVar5 == 0)
                {
                    CamOsMemcpy(&pstDevice->stRect,&stRect,8);
                    stVarScreenInfo.u32BitsPerPixel = iVar6 << 3;
                    stVarScreenInfo.u32Xoffset = MVar5;
                    stVarScreenInfo.u32Yoffset = MVar5;
                    if (((int)(pstDisplayLayerAttr->u32SetAttrMask << 0x1e) < 0) && (p_Var4 = pstDevice->stDeviceOps.fpSetTimingSyncOnOff, p_Var4 != NULL))
                        (*p_Var4)(pstDevice,0);
                    _MI_FB_IMPL_SetBitfield(eColorFmt,&stVarScreenInfo);
                    pstDevice->stFixScreenInfo.u32LineLength = stVarScreenInfo.u32Xres * iVar6;
                    _MI_FB_IMPL_SetVisualMode(stVarScreenInfo.u32BitsPerPixel,&pstDevice->stFixScreenInfo);
                    pMVar1 = pstDevice;
                    stVarScreenInfo.u32Xres_virtual = stVarScreenInfo.u32Xres + stVarScreenInfo.u32Xoffset;
                    uVar3 = stVarScreenInfo.u32Xres_virtual * stVarScreenInfo.u32BitsPerPixel >> 3;
                    stVarScreenInfo.u32Yres_virtual = ((u32)(pstDevice->stFixScreenInfo.u32SmemLen) / (u32)((-uVar3 & 0x1f) + uVar3));
                    CamOsMemcpy(&pMVar1->stVarScreenInfo,&stVarScreenInfo,0x6c);
                    pstDevice->ePixelFmt = stBuf.eColorFmt;
                    if ((int)(pstDisplayLayerAttr->u32SetAttrMask << 0x1a) < 0)
                    {
                        CamOsMemset(&stAlpha,0,8);
                        stAlpha.u8AlphaMode = 1;
                        stAlpha.u16PlaneAlpha = 0;
                        stAlpha.u8Alpha0 = 0;
                        stAlpha.u8Alpha1 = 0xff;
                        stAlpha.u8GlobalAlpha = 0xff;
                        (*pstDevice->stDeviceOps.fpSetAlpha)(pstDevice,&stAlpha);
                        CamOsMemcpy(&pstDevice->stAlpha,&stAlpha,8);
                    }
                    (*pstDevice->stDeviceOps.fpEndTransaction)(pstDevice);
                }
            }
        }
    }
    return MVar5;
}

MI_S32 MI_FB_IMPL_GetCursorAttr(MI_U8 u8FbId, MI_FB_CursorAttr_t *pstCursorAttr)
{
    MI_U16 MVar1;
    MI_U8 MVar2;
    MI_U8 MVar3;
    MI_U8 MVar4;
    u8 uVar5;
    MI_S32 MVar7;
    int iVar8;
    MI_FB_IMPL_HwCursor_t *pMVar9;
    MI_FB_ColorFmt_e MVar10;
    MI_FB_IMPL_Device_t *pstDevice;

    pstDevice = NULL;
    _MI_FB_IMPL_GetDevice(u8FbId,&pstDevice);
    if (pstDevice == NULL)
    {
        DBG_EXIT_ERR(1439, "parameter pointer is null.\n");
        MVar7 = MI_ERR_FB_INVALID_DEVID;
    }
    else if (pstDevice->u32RefCnt == 0)
    {
        MI_SYS_Proc_FuncName();
        DBG_EXIT_ERR(1440, "FB did not open\n");
        MVar7 = MI_ERR_FB_BUSY;
    }
    else
    {
        pMVar9 = pstDevice->pstHwCursor;
        if (pMVar9 == NULL)
        {
            DBG_ERR(1444, "no found fb cursor info, please check fb ini config\n");
            MVar7 = MI_ERR_FB_NOT_CONFIG;
        }
        else
        {
            switch (pMVar9->ePixelFmt)
            {
                case E_MI_FB_COLOR_FMT_RGB565:
                case E_MI_FB_COLOR_FMT_ARGB4444:
                case E_MI_FB_COLOR_FMT_ARGB1555:
                case E_MI_FB_COLOR_FMT_YUV422:
                    iVar8 = 2;
                    break;
                default:
                    iVar8 = 0xffff;
                    break;
                case E_MI_FB_COLOR_FMT_I8:
                    iVar8 = 1;
                    break;
                case E_MI_FB_COLOR_FMT_ARGB8888:
                    iVar8 = 4;
            }
            pstCursorAttr->u32XPos = (u32)pMVar9->u16PositionX;
            pstCursorAttr->u32YPos = (u32)pMVar9->u16PositionY;
            pstCursorAttr->u32HotSpotX = (u32)pMVar9->u16HotSpotX;
            pstCursorAttr->u32HotSpotY = (u32)pMVar9->u16HotSpotY;
            MVar1 = pMVar9->stAlpha.u16PlaneAlpha;
            MVar2 = pMVar9->stAlpha.u8Alpha0;
            MVar3 = pMVar9->stAlpha.u8Alpha1;
            MVar4 = pMVar9->stAlpha.u8GlobalAlpha;
            uVar5 = *((u8 *)&(pMVar9->stAlpha) + 0x7);
            pstCursorAttr->stAlpha.u8AlphaMode = pMVar9->stAlpha.u8AlphaMode;
            pstCursorAttr->stAlpha.u16PlaneAlpha = MVar1;
            pstCursorAttr->stAlpha.u8Alpha0 = MVar2;
            pstCursorAttr->stAlpha.u8Alpha1 = MVar3;
            pstCursorAttr->stAlpha.u8GlobalAlpha = MVar4;
            *((u8 *)&(pstCursorAttr->stAlpha) + 0x7) = uVar5;
            MVar7 = 0;
            pstCursorAttr->stColorKey = pMVar9->stClrKey;
            pstCursorAttr->bShown = pMVar9->bShown;
            pstCursorAttr->stCursorImageInfo.u32Width = (u32)pMVar9->u16IconWidth;
            pstCursorAttr->stCursorImageInfo.u32Height = (u32)pMVar9->u16IconHeight;
            pstCursorAttr->stCursorImageInfo.u32Pitch = (u32)pMVar9->u16IconWidth * iVar8;
            MVar10 = pMVar9->ePixelFmt;
            pstCursorAttr->stCursorImageInfo.data = NULL;
            pstCursorAttr->u16CursorAttrMask = 0;
            pstCursorAttr->stCursorImageInfo.eColorFmt = MVar10;
        }
    }
    return MVar7;
}

MI_S32 MI_FB_IMPL_SetCursorAttr(MI_U8 u8FbId, MI_FB_CursorAttr_t *pstCursorAttr)
{
    u32 v2;
    void *pvVar2;
    MI_S32 MVar3;
    void *pvVar4;
    int iVar5;
    int iVar6;
    u32 uVar7;
    u32 uVar8;
    struct MI_FB_IMPL_HwCursor_s *pMVar9;
    int iVar10;
    u32 uVar11;
    u32 uVar12;
    u32 p2;
    u32 uVar14;
    u32 uVar15;
    MI_FB_IMPL_Device_t *pstDevice;
    MI_FB_IMPL_Buf_t stBuf;

    v2 = (u32)u8FbId;
    pstDevice = NULL;
    _MI_FB_IMPL_GetDevice(u8FbId,&pstDevice);
    if (pstDevice == NULL)
    {
        DBG_EXIT_ERR(1482, "parameter pointer is null.\n");
        return MI_ERR_FB_INVALID_DEVID;
    }
    if (pstDevice->u32RefCnt == 0)
    {
        MI_SYS_Proc_FuncName();
        DBG_EXIT_ERR(1483, "FB did not open\n");
        return MI_ERR_FB_BUSY;
    }
    pMVar9 = pstDevice->pstHwCursor;
    if (pMVar9 == NULL)
    {
        DBG_ERR(1487, "no found fb cursor info, please check fb ini config\n");
        return MI_ERR_FB_NOT_CONFIG;
    }
    switch (pstCursorAttr->stCursorImageInfo.eColorFmt)
    {
        case E_MI_FB_COLOR_FMT_RGB565:
        case E_MI_FB_COLOR_FMT_ARGB4444:
        case E_MI_FB_COLOR_FMT_ARGB1555:
        case E_MI_FB_COLOR_FMT_YUV422:
            iVar10 = 2;
            break;
        default:
            iVar10 = 0xffff;
            break;
        case E_MI_FB_COLOR_FMT_I8:
            iVar10 = 1;
            break;
        case E_MI_FB_COLOR_FMT_ARGB8888:
            iVar10 = 4;
    }
    if (pMVar9->bInitialized == 0)
    {
        uVar8 = (u32)pstDevice->stFixScreenInfo.phySmemStart;
        iVar5 = *(int *)((int)&pstDevice->stFixScreenInfo.phySmemStart + 4);
        if (uVar8 == 0 && iVar5 == 0)
        {
            DBG_ERR(1496, "fb:%d hw cursor mem alloc failed\n", v2);
            return MI_ERR_FB_NULL_PTR;
        }
        uVar15 = pstDevice->stFixScreenInfo.u32SmemLen;
        uVar12 = uVar8 + uVar15;
        iVar5 = iVar5 + (u32)((u32)(uVar8) + (u32)(uVar15) < (u32)(uVar8));
        iVar6 = iVar5 + -1 + (u32)(0x1ffff < uVar12);
        *(u32 *)(pMVar9->phyHwCursorAddr + 1) = uVar12 - 0x10000;
        *(u32 *)((int)pMVar9->phyHwCursorAddr + 0xc) = iVar5 + -1 + (u32)(0xffff < uVar12);
        *(u32 *)pMVar9->phyHwCursorAddr = uVar12 - 0x20000;
        *(int *)((int)pMVar9->phyHwCursorAddr + 4) = iVar6;
        pvVar2 = g_mi_sys_internal_apis.mi_sys_Vmap((((u64)(u32)(iVar6) << 32) | (u32)(uVar12 - 0x20000)),0x20000,0);
        pMVar9->virHwCursorVaddr[0] = (MI_VIRT)pvVar2;
        pMVar9->virHwCursorVaddr[1] = (int)pvVar2 + 0x10000;
        CamOsMemset(pvVar2,0,0x20000);
        pMVar9->u8DstbufIdx = 0;
        CamOsMemset(&pMVar9->stClrKey,0,4);
        pMVar9->stAlpha.u8Alpha0 = 0;
        pMVar9->stAlpha.u8Alpha1 = 0xff;
        pMVar9->stAlpha.u8AlphaMode = 1;
        pMVar9->stAlpha.u16PlaneAlpha = 0;
        pMVar9->stAlpha.u8GlobalAlpha = 0xff;
        MVar3 = (*pMVar9->stHwCursorOps.fpInit)(pstDevice);
        if (MVar3 != 0)
            DBG_ERR(1517, "[fb:%d] init cursor failed\n", v2);
        pMVar9->bInitialized = 1;
    }
    if ((pstCursorAttr->u16CursorAttrMask & 0x3f) == 0)
    {
        DBG_ERR(1524, "[fb:%d] invalid cursor info mask bit(0x%x)\n", v2, (u32)pstCursorAttr->u16CursorAttrMask);
        return MI_ERR_FB_ILLEGAL_PARAM;
    }
    CamOsMemset(&stBuf,0,0x18);
    stBuf.u32Width = (MI_U32)pMVar9->u16IconWidth;
    stBuf.u32Height = (MI_U32)pMVar9->u16IconHeight;
    uVar15 = (u32)pMVar9->u8DstbufIdx;
    stBuf.u32Stride = stBuf.u32Width * iVar10;
    stBuf.eColorFmt = pMVar9->ePixelFmt;
    stBuf.u32HotSpotX = (MI_U32)pMVar9->u16HotSpotX;
    stBuf.u32HotSpotY = (MI_U32)pMVar9->u16HotSpotY;
    uVar11 = pstCursorAttr->u16CursorAttrMask & 1;
    uVar8 = (u32)pMVar9->u16PositionX;
    uVar12 = (u32)pMVar9->u16PositionY;
    if ((pstCursorAttr->u16CursorAttrMask & 1) != 0)
    {
        switch (pstCursorAttr->stCursorImageInfo.eColorFmt)
        {
            case E_MI_FB_COLOR_FMT_RGB565:
            case E_MI_FB_COLOR_FMT_ARGB4444:
            case E_MI_FB_COLOR_FMT_ARGB1555:
            case E_MI_FB_COLOR_FMT_YUV422:
                uVar11 = 2;
                break;
            default:
                DBG_ERR(1545, "[fb:%d] invalid colorfmt", v2);
                return MI_ERR_FB_ILLEGAL_PARAM;
            case E_MI_FB_COLOR_FMT_I8:
                break;
            case E_MI_FB_COLOR_FMT_ARGB8888:
                uVar11 = 4;
        }
        uVar15 = (uVar15 + 1) & 1;
        uVar7 = pstCursorAttr->stCursorImageInfo.u32Height;
        uVar14 = pstCursorAttr->stCursorImageInfo.u32Pitch;
        if (uVar14 > FB_CURSOR_BUF_SIZE || (u64)uVar14 * uVar11 * uVar7 > FB_CURSOR_BUF_SIZE)
        {
            DBG_ERR(1556, "[fb:%d] cursor icon too large, pitch:%d height:%d\n", v2, uVar14, uVar7);
            return MI_ERR_FB_ILLEGAL_PARAM;
        }
        p2 = uVar14 * uVar11 * uVar7;
        if (p2 != 0)
        {
            pvVar4 = CamOsMemMap(pstCursorAttr->stCursorImageInfo._p64Reserved,p2,0);
            if (pvVar4 == NULL)
            {
                DBG_ERR(1564, "[fb:%d] map cursor icon failed\n", v2);
                return MI_ERR_FB_NOMEM;
            }
            CamOsMemcpy((void *)pMVar9->virHwCursorVaddr[uVar15],pvVar4,p2);
            CamOsMemUnmap(pvVar4,p2);
        }
        stBuf.u32HotSpotX = pstCursorAttr->u32HotSpotX;
        stBuf.u32HotSpotY = pstCursorAttr->u32HotSpotY;
        stBuf.eColorFmt = pstCursorAttr->stCursorImageInfo.eColorFmt;
        stBuf.u32Width = pstCursorAttr->stCursorImageInfo.u32Width;
        stBuf.u32Stride = stBuf.u32Width * uVar11;
        uVar11 = 1;
        stBuf.u32Height = uVar7;
    }
    if ((int)((u32)pstCursorAttr->u16CursorAttrMask << 0x1e) < 0)
    {
        uVar8 = pstCursorAttr->u32XPos;
        uVar12 = pstCursorAttr->u32YPos;
    LAB_60004030:
        switch (stBuf.eColorFmt)
        {
            case E_MI_FB_COLOR_FMT_RGB565:
            case E_MI_FB_COLOR_FMT_ARGB4444:
            case E_MI_FB_COLOR_FMT_ARGB1555:
            case E_MI_FB_COLOR_FMT_YUV422:
                iVar10 = 2;
                break;
            default:
                iVar10 = 0xffff;
                break;
            case E_MI_FB_COLOR_FMT_I8:
                iVar10 = 1;
                break;
            case E_MI_FB_COLOR_FMT_ARGB8888:
                iVar10 = 4;
        }
        stBuf.u32Stride = stBuf.u32Width * iVar10;
        MVar3 = (*pMVar9->stHwCursorOps.fpSetWindow)(pstDevice,(MI_U8)uVar15,uVar8,uVar12,&stBuf);
        if (MVar3 == 0)
        {
            pMVar9->u8DstbufIdx = (MI_U8)uVar15;
            pMVar9->u16PositionX = (MI_U16)uVar8;
            pMVar9->u16HotSpotX = (MI_U16)stBuf.u32HotSpotX;
            pMVar9->u16PositionY = (MI_U16)uVar12;
            pMVar9->u16HotSpotY = (MI_U16)stBuf.u32HotSpotY;
            pMVar9->u16IconWidth = (MI_U16)stBuf.u32Width;
            pMVar9->u16IconHeight = (MI_U16)stBuf.u32Height;
            pMVar9->ePixelFmt = stBuf.eColorFmt;
            goto LAB_600040da;
        }
        DBG_ERR(1581, "[fb:%d] set cursor icon failed", v2);
    LAB_p1: ;
    }
    else
    {
        if (uVar11 != 0)
            goto LAB_60004030;
    LAB_600040da:
        if ((int)((u32)pstCursorAttr->u16CursorAttrMask << 0x1b) < 0)
        {
            MVar3 = (*pMVar9->stHwCursorOps.fpSetShow)(pMVar9,0);
            if (MVar3 != 0)
            {
                DBG_ERR(1598, "[fb:%d] set cursor show off failed", v2);
                goto LAB_p1;
            }
            pMVar9->bShown = 0;
        }
        if ((int)((u32)pstCursorAttr->u16CursorAttrMask << 0x1c) < 0)
        {
            MVar3 = (*pMVar9->stHwCursorOps.fpSetShow)(pMVar9,1);
            if (MVar3 != 0)
            {
                DBG_ERR(1608, "[fb:%d] set cursor show on failed", v2);
                goto LAB_p1;
            }
            pMVar9->bShown = 1;
        }
        if ((int)((u32)pstCursorAttr->u16CursorAttrMask << 0x1a) < 0)
        {
            MVar3 = (*pMVar9->stHwCursorOps.fpSetColorKey)(pMVar9,&pstCursorAttr->stColorKey);
            if (MVar3 != 0)
            {
                DBG_ERR(1618, "[fb:%d] set cursor colorkey failed", v2);
                goto LAB_p1;
            }
            CamOsMemcpy(&pMVar9->stClrKey,&pstCursorAttr->stColorKey,4);
        }
        if ((int)((u32)pstCursorAttr->u16CursorAttrMask << 0x1d) < 0)
        {
            MVar3 = (*pMVar9->stHwCursorOps.fpSetAlpha)(pMVar9,&pstCursorAttr->stAlpha);
            if (MVar3 != 0)
            {
                DBG_ERR(1628, "[fb:%d] set cursor alpha failed", v2);
                goto LAB_p1;
            }
            CamOsMemcpy(&pMVar9->stAlpha,&pstCursorAttr->stAlpha,8);
        }
        MVar3 = 0;
        (*pstDevice->stDeviceOps.fpEndTransaction)(pstDevice);
    }
    return MVar3;
}

MI_S32 MI_FB_IMPL_GetAlpha(MI_U8 u8FbId, MI_FB_GlobalAlpha_t *pstAlpha)
{
    MI_FB_IMPL_Device_t *pstDevice = NULL;

    _MI_FB_IMPL_GetDevice(u8FbId, &pstDevice);
    MI_FB_CHECK_POINTER(1643, pstDevice, MI_ERR_FB_INVALID_DEVID);
    MI_FB_CHECK_OPEN(1644, pstDevice);
    CamOsMemcpy(pstAlpha, &pstDevice->stAlpha, sizeof(MI_FB_GlobalAlpha_t));
    return MI_SUCCESS;
}

MI_S32 MI_FB_IMPL_SetAlpha(MI_U8 u8FbId, MI_FB_GlobalAlpha_t *pstAlpha)
{
    void *pvVar2;
    int iVar3;
    MI_S32 MVar4;
    MI_FB_IMPL_Device_t *pstDevice;

    pstDevice = NULL;
    _MI_FB_IMPL_GetDevice(u8FbId,&pstDevice);
    if (pstDevice == NULL)
    {
        MVar4 = MI_ERR_FB_INVALID_DEVID;
        DBG_EXIT_ERR(1657, "parameter pointer is null.\n");
    }
    else if (pstDevice->u32RefCnt == 0)
    {
        pvVar2 = MI_SYS_Proc_FuncName();
        MVar4 = MI_ERR_FB_BUSY;
        DBG_EXIT_ERR(1658, "FB did not open\n", pvVar2, 0x67a);
    }
    else
    {
        iVar3 = CamOsMemcmp(&pstDevice->stAlpha,pstAlpha,8);
        if (iVar3 == 0)
        {
            DBG_INFO(1662, "fb:%d alpha setting is not changed\n", (u32)u8FbId);
            MVar4 = 0;
        }
        else
        {
            MVar4 = (*pstDevice->stDeviceOps.fpSetAlpha)(pstDevice,pstAlpha);
            if (MVar4 == 0)
                CamOsMemcpy(&pstDevice->stAlpha,pstAlpha,8);
            (*pstDevice->stDeviceOps.fpEndTransaction)(pstDevice);
        }
    }
    return MVar4;
}

MI_S32 MI_FB_IMPL_GetColorKey(MI_U8 u8FbId, MI_FB_ColorKey_t *pstClrKey)
{
    MI_FB_IMPL_Device_t *pstDevice = NULL;

    _MI_FB_IMPL_GetDevice(u8FbId, &pstDevice);
    MI_FB_CHECK_POINTER(1681, pstDevice, MI_ERR_FB_INVALID_DEVID);
    MI_FB_CHECK_OPEN(1682, pstDevice);
    CamOsMemcpy(pstClrKey, &pstDevice->stClrKey, sizeof(MI_FB_ColorKey_t));
    return MI_SUCCESS;
}

MI_S32 MI_FB_IMPL_SetColorKey(MI_U8 u8FbId, MI_FB_ColorKey_t *pstClrKey)
{
    void *pvVar2;
    int iVar3;
    MI_S32 MVar4;
    MI_FB_IMPL_Device_t *pstDevice;

    pstDevice = NULL;
    _MI_FB_IMPL_GetDevice(u8FbId,&pstDevice);
    if (pstDevice == NULL)
    {
        MVar4 = MI_ERR_FB_INVALID_DEVID;
        DBG_EXIT_ERR(1695, "parameter pointer is null.\n");
    }
    else if (pstDevice->u32RefCnt == 0)
    {
        pvVar2 = MI_SYS_Proc_FuncName();
        MVar4 = MI_ERR_FB_BUSY;
        DBG_EXIT_ERR(1696, "FB did not open\n", pvVar2, 0x6a0);
    }
    else
    {
        iVar3 = CamOsMemcmp(&pstDevice->stClrKey,pstClrKey,4);
        if (iVar3 == 0)
        {
            DBG_INFO(1700, "fb:%d color key setting is not changed\n", (u32)u8FbId);
            MVar4 = 0;
        }
        else
        {
            MVar4 = (*pstDevice->stDeviceOps.fpSetColorKey)(pstDevice,pstClrKey);
            if (MVar4 == 0)
                CamOsMemcpy(&pstDevice->stClrKey,pstClrKey,4);
            (*pstDevice->stDeviceOps.fpEndTransaction)(pstDevice);
        }
    }
    return MVar4;
}

MI_S32 MI_FB_IMPL_GetCmap(MI_U8 u8FbId, MI_FB_Cmap_t *pstCmap)
{
    MI_S32               s32Ret    = MI_SUCCESS;
    MI_FB_IMPL_Device_t *pstDevice = NULL;

    _MI_FB_IMPL_GetDevice(u8FbId, &pstDevice);
    MI_FB_CHECK_POINTER(1720, pstDevice, MI_ERR_FB_INVALID_DEVID);
    MI_FB_CHECK_OPEN(1721, pstDevice);
    if (!pstCmap->u32Len || !pstCmap->pu16Red || !pstCmap->pu16Green || !pstCmap->pu16Blue || !pstCmap->pu16Transp)
    {
        DBG_ERR(1725, "[fb:%d] invalid param, get cmap failed\n", u8FbId);
        return MI_ERR_FB_NULL_PTR;
    }
    s32Ret = _MI_FB_IMPL_CopyCmapToUser(&pstDevice->stCmap, pstCmap);
    return s32Ret;
}

MI_S32 MI_FB_IMPL_SetCmap(MI_U8 u8FbId, MI_FB_Cmap_t *pstCmap)
{
    MI_S32 (*p_Var2)(struct MI_FB_IMPL_Device_s *, const MI_FB_Cmap_t *);
    MI_S32 MVar3;
    MI_FB_IMPL_Device_t *pstDevice;
    MI_FB_Cmap_t stCmap;

    pstDevice = NULL;
    _MI_FB_IMPL_GetDevice(u8FbId,&pstDevice);
    if (pstDevice == NULL)
    {
        MVar3 = MI_ERR_FB_INVALID_DEVID;
        DBG_EXIT_ERR(1741, "parameter pointer is null.\n");
    }
    else if (pstDevice->u32RefCnt == 0)
    {
        MI_SYS_Proc_FuncName();
        MVar3 = MI_ERR_FB_BUSY;
        DBG_EXIT_ERR(1742, "FB did not open\n");
    }
    else
    {
        CamOsMemset(&stCmap,0,0x28);
        MVar3 = _MI_FB_IMPL_AllocCmap(&stCmap,pstCmap->u32Len,pstCmap->pu16Transp != NULL);
        if (MVar3 == 0)
            MVar3 = _MI_FB_IMPL_CopyCmapFromUser(pstCmap,&stCmap);
        if (MVar3 == 0)
        {
            stCmap.u32Start = pstCmap->u32Start;
            p_Var2 = pstDevice->stDeviceOps.fpSetCmap;
            if ((p_Var2 != NULL) && (MVar3 = (*p_Var2)(pstDevice,&stCmap), MVar3 == 0))
                _MI_FB_IMPL_StoreCmap(&stCmap,&pstDevice->stCmap);
        }
        _MI_FB_IMPL_DeallocCmap(&stCmap);
    }
    return MVar3;
}

MI_S32 MI_FB_IMPL_GetShow(MI_U8 u8FbId, MI_BOOL *pbShown)
{
    MI_FB_IMPL_Device_t *pstDevice = NULL;

    _MI_FB_IMPL_GetDevice(u8FbId, &pstDevice);
    MI_FB_CHECK_POINTER(1774, pstDevice, MI_ERR_FB_INVALID_DEVID);
    MI_FB_CHECK_OPEN(1775, pstDevice);
    *pbShown = pstDevice->bShown;
    return MI_SUCCESS;
}

MI_S32 MI_FB_IMPL_SetShow(MI_U8 u8FbId, MI_BOOL bShown)
{
    void *pvVar2;
    MI_S32 MVar3;
    MI_FB_IMPL_Device_t *pstDevice;

    pstDevice = NULL;
    _MI_FB_IMPL_GetDevice(u8FbId,&pstDevice);
    if (pstDevice == NULL)
    {
        MVar3 = MI_ERR_FB_INVALID_DEVID;
        DBG_EXIT_ERR(1788, "parameter pointer is null.\n");
    }
    else if (pstDevice->u32RefCnt == 0)
    {
        pvVar2 = MI_SYS_Proc_FuncName();
        MVar3 = MI_ERR_FB_BUSY;
        DBG_EXIT_ERR(1789, "FB did not open\n", pvVar2, 0x6fd);
    }
    else
    {
        MVar3 = (*pstDevice->stDeviceOps.fpSetShow)(pstDevice,bShown);
        if (MVar3 == 0)
            pstDevice->bShown = bShown;
        (*pstDevice->stDeviceOps.fpEndTransaction)(pstDevice);
    }
    return MVar3;
}

MI_S32 MI_FB_IMPL_GetCompressionInfo(MI_U8 u8FbId, MI_FB_Compression_t *pstCompression)
{
    MI_BOOL MVar1;
    MI_BOOL MVar2;
    u8 uVar3;
    MI_U16 MVar4;
    MI_U16 MVar5;
    MI_FB_ColorFmt_e MVar7;
    MI_S32 MVar8;
    MI_FB_IMPL_Device_t *pstDevice;

    MVar8 = 0;
    pstDevice = NULL;
    _MI_FB_IMPL_GetDevice(u8FbId,&pstDevice);
    if (pstDevice == NULL)
    {
        DBG_EXIT_ERR(1806, "parameter pointer is null.\n");
        MVar8 = MI_ERR_FB_INVALID_DEVID;
    }
    else if (pstDevice->u32RefCnt == 0)
    {
        MI_SYS_Proc_FuncName();
        DBG_EXIT_ERR(1807, "FB did not open\n");
        MVar8 = MI_ERR_FB_BUSY;
    }
    else
    {
        MVar1 = pstDevice->stCompression.bBlockSplit;
        MVar2 = pstDevice->stCompression.bColorTransform;
        uVar3 = *((u8 *)&(pstDevice->stCompression) + 0x3);
        MVar7 = pstDevice->stCompression.eColorFmt;
        MVar4 = pstDevice->stCompression.u16Width;
        MVar5 = pstDevice->stCompression.u16Height;
        pstCompression->bEnable = pstDevice->stCompression.bEnable;
        pstCompression->bBlockSplit = MVar1;
        pstCompression->bColorTransform = MVar2;
        *((u8 *)pstCompression + 0x3) = uVar3;
        pstCompression->eColorFmt = MVar7;
        pstCompression->u16Width = MVar4;
        pstCompression->u16Height = MVar5;
    }
    return MVar8;
}

MI_S32 MI_FB_IMPL_SetCompressionInfo(MI_U8 u8FbId, MI_FB_Compression_t *pstCompression)
{
    MI_BOOL MVar1;
    MI_BOOL MVar2;
    u8 uVar3;
    MI_U16 MVar4;
    MI_U16 MVar5;
    MI_FB_ColorFmt_e MVar7;
    MI_S32 (*p_Var8)(struct MI_FB_IMPL_Device_s *, const MI_FB_Compression_t *);
    MI_S32 MVar9;
    MI_FB_IMPL_Device_t *pstDevice;

    pstDevice = NULL;
    _MI_FB_IMPL_GetDevice(u8FbId,&pstDevice);
    if (pstDevice == NULL)
    {
        MVar9 = MI_ERR_FB_INVALID_DEVID;
        DBG_EXIT_ERR(1820, "parameter pointer is null.\n");
    }
    else if (pstDevice->u32RefCnt == 0)
    {
        MI_SYS_Proc_FuncName();
        MVar9 = MI_ERR_FB_BUSY;
        DBG_EXIT_ERR(1821, "FB did not open\n");
    }
    else
    {
        p_Var8 = pstDevice->stDeviceOps.fpSetCompressionInfo;
        if (p_Var8 == NULL)
        {
            MVar9 = MI_ERR_FB_NOT_SUPPORT;
        }
        else
        {
            MVar9 = (*p_Var8)(pstDevice,pstCompression);
            if (MVar9 == 0)
            {
                (*pstDevice->stDeviceOps.fpEndTransaction)(pstDevice);
                MVar1 = pstCompression->bBlockSplit;
                MVar2 = pstCompression->bColorTransform;
                uVar3 = *((u8 *)pstCompression + 0x3);
                MVar7 = pstCompression->eColorFmt;
                MVar4 = pstCompression->u16Width;
                MVar5 = pstCompression->u16Height;
                pstDevice->stCompression.bEnable = pstCompression->bEnable;
                pstDevice->stCompression.bBlockSplit = MVar1;
                pstDevice->stCompression.bColorTransform = MVar2;
                *((u8 *)&(pstDevice->stCompression) + 0x3) = uVar3;
                pstDevice->stCompression.eColorFmt = MVar7;
                pstDevice->stCompression.u16Width = MVar4;
                pstDevice->stCompression.u16Height = MVar5;
                (*pstDevice->stDeviceOps.fpEndTransaction)(pstDevice);
            }
        }
    }
    return MVar9;
}
