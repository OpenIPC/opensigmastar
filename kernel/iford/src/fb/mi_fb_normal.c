#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_fb_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "internal/kernel/mi_print.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "common/cjson.h"
#include "mi_fb_impl_datatype.h"
#include "mi_disp_datatype.h"
#include "disp/mi_disp_impl_datatype.h"
#include "../disp/hal_common/disp_debug.h"
#include "../disp/hal_common/drv_disp_if.h"
#include "../rgn/hal_common/mhal_rgn_datatype.h"
#include "rgn/mhal_rgn_internal.h"
#include "../disp/hal_common/drv_disp_irq.h"

MI_U8 DRV_DISP_IRQ_GetIsrNumByDevId(MI_U32 u32DevId, MI_U32 *pu32IsrNum);
MI_U8 DRV_DISP_IF_DeviceGetDisplayInfo(void *pDevCtx, MHAL_DISP_DisplayInfo_t *pstDisplayInfo);
#include "common/mi_common_cjson.h"
#include "mi_fb_log.h"

#define MHAL_RGN_API() ((MHAL_RGN_InternalApis_t *)MHAL_RGN_GetInternalApis())
#define MI_FB_VISUAL_PSEUDOCOLOR 3
#define MI_FB_PSEUDO_PALETTE_NUM    16
#define MI_FB_VISUAL_DIRECTCOLOR 4
#define MI_FB_VISUAL_TRUECOLOR   2
#define MI_FB_GOP_GROUP_ID(x)   ((x) >> 3)
#define MI_FB_NORMAL_DEVICE(pstDevice) CAM_OS_CONTAINER_OF(pstDevice, MI_FB_NORMAL_PathDevice_t, stDevice)

#define MI_FB_WAIT_TIMING_MS        5000

struct MI_FB_NORMAL_StretchWinInfo_s
{
    MI_U16 u16Xpos;
    MI_U16 u16Ypos;
    MI_U16 u16SrcWidth;
    MI_U16 u16SrcHeight;
    MI_U16 u16DstWidth;
    MI_U16 u16DstHeight;
};

typedef struct MI_FB_NORMAL_StretchWinInfo_s MI_FB_NORMAL_StretchWinInfo_t;

struct MI_FB_NORMAL_GwinInfo_s
{
    MI_U32 u32Xpos;
    MI_U32 u32Ypos;
    MI_U32 u32Width;
    MI_U32 u32Height;
    MI_U32 u32Pitch;
    MI_PHY phyAddr;
    MI_FB_ColorFmt_e eClrFmt;
};

typedef struct MI_FB_NORMAL_GwinInfo_s MI_FB_NORMAL_GwinInfo_t;

struct MI_FB_NORMAL_PathHwCursor_s
{
    MI_FB_IMPL_HwCursor_t stHwCursor;
    MI_U8 u8GopIdx;
    MI_U8 u8GwinId;
    MI_FB_NORMAL_StretchWinInfo_t stStretchWinInfo;
    MI_FB_NORMAL_GwinInfo_t stGwinInfo;
};

typedef struct MI_FB_NORMAL_PathHwCursor_s MI_FB_NORMAL_PathHwCursor_t;

struct MI_FB_NORMAL_PathDevice_s
{
    MI_FB_IMPL_Device_t stDevice;
    MI_U8 u8GopIdx;
    MI_U8 u8GwinId;
    MI_FB_NORMAL_StretchWinInfo_t stStretchWinInfo;
    MI_FB_NORMAL_GwinInfo_t stGwinInfo;
};

typedef struct MI_FB_NORMAL_PathDevice_s MI_FB_NORMAL_PathDevice_t;

struct MI_FB_NORMAL_HandleDispIsr_s
{
    struct CamOsListHead_t HandleNode;
    MI_U8 u8GopGroupId;
    MI_U8 u8RefCnt;
    MI_U32 u32IsrNum;
    MI_BOOL bDispIsrEn;
    MI_BOOL bSyncDispTiming;
    MI_FB_NORMAL_PathDevice_t *pstNormalPathDevice;
    CamOsTsem_t stSyncTimingSem;
    CamOsAtomic_t stIsrCnt;
    CamOsCondition_t stWaitIsrTcond;
    CamOsThread SyncDispTimingThread;
};

typedef struct MI_FB_NORMAL_HandleDispIsr_s MI_FB_NORMAL_HandleDispIsr_t;

struct MI_FB_NORMAL_TimingSyncInfo_s
{
    MI_U32 u32DevCnt;
    struct CamOsListHead_t HandleDispIsrLink;
    CamOsRwsem_t stCtxRwSem;
};

typedef struct MI_FB_NORMAL_TimingSyncInfo_s MI_FB_NORMAL_TimingSyncInfo_t;


MI_FB_NORMAL_TimingSyncInfo_t g_stTimingSyncInfo;


MHAL_RGN_ChipCapOps_t g_stMhalChipOps;


MI_U32 g_u32ReservedAreaBusyBitMap;


static void *g_aFbGopInsMap[8];


static void *g_aFbIfcdInsMap[8];

static MI_S32 _MI_FB_NORMAL_ConfigDevice(MI_FB_IMPL_Device_t *pstDevice, cJSON *pJson)
{
    s8 sVar1;
    u8 uVar2;
    void *pvVar3;
    MI_FB_OutputColorSpace_e MVar4;
    MI_S32 MVar5;
    MI_FB_DstDisplayplane_e MVar6;
    MI_FB_ColorFmt_e MVar7;
    MI_U32 MVar8;
    int iVar9;

    pvVar3 = mi_common_CjsonGetObjectItem(pJson,"fb_hwlayer_id");
    uVar2 = 0;
    if (pvVar3 != NULL)
        uVar2 = (u8)*(u32 *)((int)pvVar3 + 0x14);
    *(u8 *)&pstDevice[1].hFbModHandle = uVar2;
    pvVar3 = mi_common_CjsonGetObjectItem(pJson,"fb_hwwin_id");
    uVar2 = 0;
    if (pvVar3 != NULL)
        uVar2 = (u8)*(u32 *)((int)pvVar3 + 0x14);
    *(u8 *)((int)&pstDevice[1].hFbModHandle + 1) = uVar2;
    pvVar3 = mi_common_CjsonGetObjectItem(pJson,"fb_hwlayer_dst");
    if (pvVar3 == NULL)
    {
        MVar6 = E_MI_FB_DST_OP0;
    }
    else
        MVar6 = *(MI_FB_DstDisplayplane_e *)((int)pvVar3 + 0x14);
    pstDevice->eFbDestDisplayPlane = MVar6;
    pvVar3 = mi_common_CjsonGetObjectItem(pJson,"fb_hwwin_format");
    if (pvVar3 == NULL)
    {
        MVar7 = E_MI_FB_COLOR_FMT_ARGB1555;
    }
    else
        MVar7 = *(MI_FB_ColorFmt_e *)((int)pvVar3 + 0x14);
    pstDevice->ePixelFmt = MVar7;
    pvVar3 = mi_common_CjsonGetObjectItem(pJson,"fb_hwlayer_outputcolor");
    MVar4 = E_MI_FB_OUTPUT_RGB;
    if (pvVar3 != NULL)
        MVar4 = *(MI_FB_OutputColorSpace_e *)((int)pvVar3 + 0x14);
    pstDevice->eOutputColorSpace = MVar4;
    pvVar3 = mi_common_CjsonGetObjectItem(pJson,"fb_width");
    if (pvVar3 == NULL)
    {
        MVar8 = 800;
    }
    else
        MVar8 = *(MI_U32 *)((int)pvVar3 + 0x14);
    pstDevice->stVarScreenInfo.u32Xres = MVar8;
    pvVar3 = mi_common_CjsonGetObjectItem(pJson,"fb_height");
    if (pvVar3 == NULL)
    {
        MVar8 = 600;
    }
    else
        MVar8 = *(MI_U32 *)((int)pvVar3 + 0x14);
    pstDevice->stVarScreenInfo.u32Yres = MVar8;
    pstDevice->stRect.u16Width = (MI_U16)pstDevice->stVarScreenInfo.u32Xres;
    pstDevice->stRect.u16Height = (MI_U16)MVar8;
    pvVar3 = mi_common_CjsonGetObjectItem(pJson,"fb_timing_width");
    if (pvVar3 == NULL)
    {
        MVar8 = 800;
    }
    else
        MVar8 = *(MI_U32 *)((int)pvVar3 + 0x14);
    pstDevice->u32ScreenWidth = MVar8;
    pvVar3 = mi_common_CjsonGetObjectItem(pJson,"fb_timing_height");
    if (pvVar3 == NULL)
    {
        MVar8 = 600;
    }
    else
        MVar8 = *(MI_U32 *)((int)pvVar3 + 0x14);
    pstDevice->u32ScreenHeight = MVar8;
    pvVar3 = mi_common_CjsonGetObjectItem(pJson,"fb_buffer_len");
    if (pvVar3 == NULL)
    {
        iVar9 = 0x3a9;
    }
    else
        iVar9 = *(int *)((int)pvVar3 + 0x14);
    MVar8 = iVar9 * 0x400;
    if (MVar8 == 0)
    {
        DBG_ERR(123, "Key \"fb_buffer_len\" must large than zero.");
        MVar5 = MI_ERR_SYS_ILLEGAL_PARAM;
    }
    else
    {
        if (pstDevice->pstHwCursor != NULL)
            MVar8 = MVar8 + 0x20000;
        MVar5 = 0;
        sVar1 = *(s8 *)&pstDevice[1].hFbModHandle;
        pstDevice->stFixScreenInfo.u32SmemLen = MVar8;
        g_u32ReservedAreaBusyBitMap = 1 << sVar1 | g_u32ReservedAreaBusyBitMap;
    }
    return MVar5;
}

static MI_S32 _MI_FB_NORMAL_ConfigCursor(MI_FB_IMPL_HwCursor_t *pstHwCursor, cJSON *pJson)
{
    u8 uVar1;
    void *pvVar2;
    MI_FB_ColorFmt_e MVar3;

    pvVar2 = mi_common_CjsonGetObjectItem(pJson,"fb_hwlayer_id");
    uVar1 = 0;
    if (pvVar2 != NULL)
        uVar1 = (u8)*(u32 *)((int)pvVar2 + 0x14);
    *(u8 *)&pstHwCursor[1].stHwCursorOps.fpConfig = uVar1;
    pvVar2 = mi_common_CjsonGetObjectItem(pJson,"fb_hwwin_id");
    uVar1 = 0;
    if (pvVar2 != NULL)
        uVar1 = (u8)*(u32 *)((int)pvVar2 + 0x14);
    *(u8 *)((int)&pstHwCursor[1].stHwCursorOps.fpConfig + 1) = uVar1;
    pvVar2 = mi_common_CjsonGetObjectItem(pJson,"fb_hwwin_format");
    if (pvVar2 == NULL)
    {
        MVar3 = E_MI_FB_COLOR_FMT_ARGB1555;
    }
    else
        MVar3 = *(MI_FB_ColorFmt_e *)((int)pvVar2 + 0x14);
    pstHwCursor->ePixelFmt = MVar3;
    return 0;
}

static void *_MI_FB_NORMAL_GetGopInstance(MI_U8 u8GopIdx)
{
    static const u8 CSWTCH_77[] = {5, 3, 4};
    u32 v2;
    MHAL_RGN_InternalApis_t *pMVar2;
    MHAL_CMDQ_CmdqInterface_t *pMVar3;
    void *pvVar4;
    MHAL_RGN_CmdqConfig_t stMhalCmdqCfg;
    MHAL_RGN_DevAttr_t stMhalDevAttr;

    v2 = (u32)u8GopIdx;
    if (v2 < 8)
    {
        stMhalDevAttr.eDevType = (MHAL_RGN_DevType_e)g_aFbGopInsMap[v2];
        if ((void *)stMhalDevAttr.eDevType == NULL)
        {
            if (v2 < 3)
            {
                stMhalDevAttr.eTargetType = (MHAL_RGN_TargetType_e)*(u8 *)((int)&CSWTCH_77 + v2);
            }
            else
                stMhalDevAttr.eTargetType = E_MHAL_RGN_TARGET_TYPE_MAX;
            stMhalDevAttr.u32Id = 0;
            pMVar2 = MHAL_RGN_GetInternalApis();
            pMVar3 = (MHAL_CMDQ_CmdqInterface_t *)(*pMVar2->fpCreate)(&stMhalDevAttr,g_aFbGopInsMap + v2);
            if (pMVar3 != NULL)
            {
                DBG_ERR(168, "mhal create gop idx(%d) instance failed", v2);
                return NULL;
            }
            CamOsMemset(&stMhalCmdqCfg,0,4);
            stMhalCmdqCfg.pstCmdqInf = pMVar3;
            pMVar2 = MHAL_RGN_GetInternalApis();
            (*pMVar2->fpSetCmdq)(g_aFbGopInsMap[v2],&stMhalCmdqCfg);
            pMVar2 = MHAL_RGN_GetInternalApis();
            (*pMVar2->fpActive)(g_aFbGopInsMap[v2]);
        }
        pvVar4 = g_aFbGopInsMap[v2];
    }
    else
    {
        pvVar4 = NULL;
        DBG_ERR(155, "invalid gop idx:%d\n", v2);
    }
    return pvVar4;
}

static void *_MI_FB_NORMAL_GetIfcdInstance(MI_U8 u8GopIdx)
{
    static const u8 CSWTCH_77[] = {5, 3, 4};
    u32 v2;
    MHAL_RGN_InternalApis_t *pMVar2;
    MHAL_CMDQ_CmdqInterface_t *pMVar3;
    void *pvVar4;
    MHAL_RGN_CmdqConfig_t stMhalCmdqCfg;
    MHAL_RGN_DevAttr_t stMhalDevAttr;

    v2 = (u32)u8GopIdx;
    if (v2 < 8)
    {
        if (g_aFbIfcdInsMap[v2] == NULL)
        {
            stMhalDevAttr.eDevType = E_MHAL_RGN_DEV_TYPE_IFCD;
            if (v2 < 3)
            {
                stMhalDevAttr.eTargetType = (MHAL_RGN_TargetType_e)*(u8 *)((int)&CSWTCH_77 + v2);
            }
            else
                stMhalDevAttr.eTargetType = E_MHAL_RGN_TARGET_TYPE_MAX;
            stMhalDevAttr.u32Id = 0;
            pMVar2 = MHAL_RGN_GetInternalApis();
            pMVar3 = (MHAL_CMDQ_CmdqInterface_t *)(*pMVar2->fpCreate)(&stMhalDevAttr,g_aFbIfcdInsMap + v2) ;
            if (pMVar3 != NULL)
            {
                DBG_ERR(197, "mhal create ifcd idx(%d) instance failed", v2);
                return NULL;
            }
            CamOsMemset(&stMhalCmdqCfg,0,4);
            stMhalCmdqCfg.pstCmdqInf = pMVar3;
            pMVar2 = MHAL_RGN_GetInternalApis();
            (*pMVar2->fpSetCmdq)(g_aFbIfcdInsMap[v2],&stMhalCmdqCfg);
            pMVar2 = MHAL_RGN_GetInternalApis();
            (*pMVar2->fpActive)(g_aFbIfcdInsMap[v2]);
        }
        pvVar4 = g_aFbIfcdInsMap[v2];
    }
    else
    {
        pvVar4 = NULL;
        DBG_ERR(184, "invalid gop idx:%d\n", v2);
    }
    return pvVar4;
}

static MHAL_RGN_GopPixelFormat_e _MI_FB_NORMAL_ConvertToHalPixFmt(MI_FB_ColorFmt_e eColorFmt)
{
    MHAL_RGN_GopPixelFormat_e MVar1;

    switch (eColorFmt)
    {
        case E_MI_FB_COLOR_FMT_RGB565:
            MVar1 = E_MHAL_GOP_PIXEL_FORMAT_RGB565;
            break;
        case E_MI_FB_COLOR_FMT_ARGB4444:
            MVar1 = E_MHAL_GOP_PIXEL_FORMAT_ARGB4444;
            break;
        case E_MI_FB_COLOR_FMT_I8:
            MVar1 = E_MHAL_GOP_PIXEL_FORMAT_I8;
            break;
        case E_MI_FB_COLOR_FMT_ARGB8888:
            MVar1 = E_MHAL_GOP_PIXEL_FORMAT_ARGB8888;
            break;
        case E_MI_FB_COLOR_FMT_ARGB1555:
            MVar1 = E_MHAL_GOP_PIXEL_FORMAT_ARGB1555;
            break;
        case E_MI_FB_COLOR_FMT_YUV422:
            MVar1 = E_MHAL_GOP_PIXEL_FORMAT_UV8Y8;
            break;
        default:
            MVar1 = E_MHAL_GOP_PIXEL_FORMAT_MAX;
            break;
    }
    return MVar1;
}

static void _MI_FB_NORMAL_ClearGopInstance(MI_U8 u8GopIdx)
{
    u32 v2;
    MHAL_RGN_InternalApis_t *pMVar1;
    MHAL_RGN_CmdqConfig_t stMhalCmdqCfg;

    v2 = (u32)u8GopIdx;
    if (v2 < 8)
    {
        if (g_aFbGopInsMap[v2] != NULL)
        {
            CamOsMemset(&stMhalCmdqCfg,0,4);
            stMhalCmdqCfg.pstCmdqInf = NULL;
            pMVar1 = MHAL_RGN_GetInternalApis();
            (*pMVar1->fpSetCmdq)(g_aFbGopInsMap[v2],&stMhalCmdqCfg);
            pMVar1 = MHAL_RGN_GetInternalApis();
            (*pMVar1->fpProcess)(g_aFbGopInsMap[v2]);
            pMVar1 = MHAL_RGN_GetInternalApis();
            (*pMVar1->fpDeactive)(g_aFbGopInsMap[v2]);
            pMVar1 = MHAL_RGN_GetInternalApis();
            (*pMVar1->fpDestory)(g_aFbGopInsMap[v2]);
            g_aFbGopInsMap[v2] = NULL;
        }
    }
    else
        DBG_ERR(239, "invalid gop idx:%d\n", v2);
}

static void _MI_FB_NORMAL_ClearIfcdInstance(MI_U8 u8GopIdx)
{
    u32 v2;
    MHAL_RGN_InternalApis_t *pMVar1;
    MHAL_RGN_CmdqConfig_t stMhalCmdqCfg;

    v2 = (u32)u8GopIdx;
    if (v2 < 8)
    {
        if (g_aFbIfcdInsMap[v2] != NULL)
        {
            CamOsMemset(&stMhalCmdqCfg,0,4);
            stMhalCmdqCfg.pstCmdqInf = NULL;
            pMVar1 = MHAL_RGN_GetInternalApis();
            (*pMVar1->fpSetCmdq)(g_aFbIfcdInsMap[v2],&stMhalCmdqCfg);
            pMVar1 = MHAL_RGN_GetInternalApis();
            (*pMVar1->fpProcess)(g_aFbIfcdInsMap[v2]);
            pMVar1 = MHAL_RGN_GetInternalApis();
            (*pMVar1->fpDeactive)(g_aFbIfcdInsMap[v2]);
            pMVar1 = MHAL_RGN_GetInternalApis();
            (*pMVar1->fpDestory)(g_aFbIfcdInsMap[v2]);
            g_aFbIfcdInsMap[v2] = NULL;
        }
    }
    else
        DBG_ERR(260, "invalid gop idx:%d\n", v2);
}

static void _MI_FB_NORMAL_CalGwinSize(const MI_U32 u32StretchWidth, const MI_U32 u32StretchHeight, const MI_PHY phyAddr, const MI_U32 u32Xpos, const MI_U32 u32Ypos, const MI_FB_IMPL_Buf_t *pstBuf, MI_FB_NORMAL_GwinInfo_t *pstGwinInfo)
{
    MI_U32 MVar1;
    u32 uVar2;
    int iVar3;
    u32 uVar4;
    int iVar5;
    u32 uVar6;
    u32 uVar7;
    int iVar8;
    MI_BOOL bVar9;
    MI_BOOL bVar10;

    uVar7 = pstBuf->u32HotSpotX;
    uVar4 = pstBuf->u32HotSpotY;
    uVar6 = (pstBuf->u32Width + u32Xpos) - uVar7;
    MVar1 = pstBuf->u32Height;
    pstGwinInfo->u32Xpos = u32Xpos;
    pstGwinInfo->u32Ypos = u32Ypos;
    bVar10 = u32Ypos <= uVar4;
    bVar9 = uVar4 == u32Ypos;
    if (!bVar10 || bVar9)
    {
        bVar10 = u32Xpos <= uVar7;
        bVar9 = uVar7 == u32Xpos;
    }
    uVar2 = (MVar1 + u32Ypos) - uVar4;
    pstGwinInfo->u32Width = pstBuf->u32Width;
    MVar1 = pstBuf->u32Height;
    pstGwinInfo->phyAddr = phyAddr;
    pstGwinInfo->u32Height = MVar1;
    pstGwinInfo->eClrFmt = pstBuf->eColorFmt;
    pstGwinInfo->u32Pitch = pstBuf->u32Stride;
    if ((u32StretchWidth < uVar6 || (bVar10 && !bVar9)) || (u32StretchHeight < uVar2))
    {
        switch (pstBuf->eColorFmt)
        {
            case E_MI_FB_COLOR_FMT_RGB565:
            case E_MI_FB_COLOR_FMT_ARGB4444:
            case E_MI_FB_COLOR_FMT_ARGB1555:
            case E_MI_FB_COLOR_FMT_YUV422:
                iVar3 = 2;
                break;
            default:
                iVar3 = 0xffff;
                break;
            case E_MI_FB_COLOR_FMT_I8:
                iVar3 = 1;
                break;
            case E_MI_FB_COLOR_FMT_ARGB8888:
                iVar3 = 4;
        }
        if (u32Xpos < uVar7)
        {
            iVar8 = pstBuf->u32HotSpotX - u32Xpos;
            pstGwinInfo->u32Width = (pstBuf->u32Width + u32Xpos) - pstBuf->u32HotSpotX;
            pstGwinInfo->u32Xpos = 0;
        }
        else
            iVar8 = 0;
        if (u32Ypos < uVar4)
        {
            iVar5 = pstBuf->u32HotSpotY - u32Ypos;
            pstGwinInfo->u32Height = (pstBuf->u32Height + u32Ypos) - pstBuf->u32HotSpotY;
            pstGwinInfo->u32Ypos = 0;
        }
        else
            iVar5 = 0;
        if (u32StretchWidth < uVar6)
        {
            MVar1 = pstBuf->u32HotSpotX;
            pstGwinInfo->u32Width = (u32StretchWidth - u32Xpos) + MVar1;
            pstGwinInfo->u32Xpos = u32Xpos - MVar1;
        }
        if (u32StretchHeight < uVar2)
        {
            MVar1 = (u32StretchHeight - u32Ypos) + pstBuf->u32HotSpotY;
            pstGwinInfo->u32Height = MVar1;
            pstGwinInfo->u32Ypos = pstBuf->u32Height - MVar1;
        }
        uVar6 = pstBuf->u32Stride * iVar5;
        uVar4 = (u32)phyAddr + iVar8 * iVar3;
        *(u32 *)&pstGwinInfo->phyAddr = uVar4 + uVar6;
        *(u32 *)((int)&pstGwinInfo->phyAddr + 4) = (int)(phyAddr >> 0x20) + (u32)((u32)((u32)phyAddr) + (u32)(iVar8 * iVar3) < (u32)((u32)phyAddr)) + (u32)((u32)(uVar4) + (u32)(uVar6) < (u32)(uVar4));
    }
}

static MI_S32 _MI_FB_NORMAL_HalSetOutputColorSpace(MI_U8 u8GopIdx, MI_FB_OutputColorSpace_e eOutputClrSpace)
{
    void *pvVar1;
    MI_S32 MVar2;
    MHAL_RGN_InternalApis_t *pMVar3;
    MHAL_RGN_GopOutputFmtConfig_t stMhalOutputFmtCfg;

    pvVar1 = _MI_FB_NORMAL_GetGopInstance(u8GopIdx);
    if (pvVar1 == NULL)
    {
        DBG_ERR(340, "[gopidx:%d] get gop instance failed\n", (u32)u8GopIdx);
        MVar2 = -0x5ff5dff8;
    }
    else
    {
        CamOsMemset(&stMhalOutputFmtCfg,0,4);
        stMhalOutputFmtCfg.eFmt = (MHAL_RGN_GopOutFmtType_e)(eOutputClrSpace != E_MI_FB_OUTPUT_RGB);
        pMVar3 = MHAL_RGN_GetInternalApis();
        (*pMVar3->fpGopSetOutputFormat)(pvVar1,&stMhalOutputFmtCfg);
        pMVar3 = MHAL_RGN_GetInternalApis();
        (*pMVar3->fpProcess)(pvVar1);
        MVar2 = 0;
    }
    return MVar2;
}

static MI_S32 _MI_FB_NORMAL_HalSetColorKey(MI_U8 u8GopIdx, const MI_FB_ColorKey_t *pstClrKey)
{
    void *pvVar1;
    MI_S32 MVar2;
    MHAL_RGN_InternalApis_t *pMVar3;
    MHAL_RGN_GopColorKeyConfig_t stMhalColorKeyCfg;

    pvVar1 = _MI_FB_NORMAL_GetGopInstance(u8GopIdx);
    if (pvVar1 == NULL)
    {
        DBG_ERR(359, "[gopidx:%d] get gop instance failed\n", (u32)u8GopIdx);
        MVar2 = MI_ERR_FB_NOT_SUPPORT;
    }
    else
    {
        CamOsMemset(&stMhalColorKeyCfg,0,4);
        stMhalColorKeyCfg.bEn = pstClrKey->bKeyEnable != 0;
        if ((MI_BOOL)stMhalColorKeyCfg.bEn)
        {
            stMhalColorKeyCfg.u8R = pstClrKey->u8Red;
            stMhalColorKeyCfg.u8G = pstClrKey->u8Green;
            stMhalColorKeyCfg.u8B = pstClrKey->u8Blue;
        }
        pMVar3 = MHAL_RGN_GetInternalApis();
        (*pMVar3->fpGopSetColorKey)(pvVar1,&stMhalColorKeyCfg);
        pMVar3 = MHAL_RGN_GetInternalApis();
        (*pMVar3->fpProcess)(pvVar1);
        MVar2 = 0;
    }
    return MVar2;
}

static MI_S32 _MI_FB_NORMAL_HalSetPalette(MI_U8 u8GopIdx, MI_FB_IMPL_Device_t *pstDevice, MI_U32 u32Index, MI_U16 u16Transp, MI_U16 u16Red, MI_U16 u16Green, MI_U16 u16Blue)
{
    void *pvVar1;
    MI_S32 MVar2;
    MHAL_RGN_InternalApis_t *pMVar3;
    MI_U32 MVar4;
    u32 uVar5;
    u32 uVar6;
    u32 uVar7;
    u32 uVar8;
    MHAL_RGN_GopPaletteConfig_t stMhalPaletteCfg;

    pvVar1 = _MI_FB_NORMAL_GetGopInstance(u8GopIdx);
    if (pvVar1 == NULL)
    {
        DBG_ERR(391, "[gopidx:%d] get gop instance failed\n", (u32)u8GopIdx);
    LAB_p1:
        MVar2 = MI_ERR_FB_NOT_SUPPORT;
    }
    else
    {
        MVar4 = pstDevice->stFixScreenInfo.u32Visual;
        if (MVar4 == 3)
        {
            CamOsMemset(&stMhalPaletteCfg,0,5);
            stMhalPaletteCfg.u8Idx = (MS_U8)u32Index;
            stMhalPaletteCfg.stEntry.u8A = (MS_U8)u16Transp;
            stMhalPaletteCfg.stEntry.u8R = (MS_U8)u16Red;
            stMhalPaletteCfg.stEntry.u8G = (MS_U8)u16Green;
            stMhalPaletteCfg.stEntry.u8B = (MS_U8)u16Blue;
            pMVar3 = MHAL_RGN_GetInternalApis();
            (*pMVar3->fpGopSetPalette)(pvVar1,&stMhalPaletteCfg);
            pMVar3 = MHAL_RGN_GetInternalApis();
            (*pMVar3->fpProcess)(pvVar1);
            if (pstDevice->pstHwCursor != NULL)
            {
                pvVar1 = _MI_FB_NORMAL_GetGopInstance(*(MI_U8 *)&pstDevice->pstHwCursor[1].stHwCursorOps.fpConfig);
                if (pvVar1 == NULL)
                {
                    DBG_ERR(436, "[gopidx:%d] get gop instance failed\n", (u32)u8GopIdx);
                    goto LAB_p1;
                }
                pMVar3 = MHAL_RGN_GetInternalApis();
                (*pMVar3->fpGopSetPalette)(pvVar1,&stMhalPaletteCfg);
                pMVar3 = MHAL_RGN_GetInternalApis();
                (*pMVar3->fpProcess)(pvVar1);
            }
        }
        else if (((MVar4 == 4) || (MVar4 == 2)) && (u32Index < 0x10))
        {
            uVar5 = (u32)u16Transp << (pstDevice->stVarScreenInfo.stBitFieldTransp.u32Offset & 0xff);
            uVar8 = (u32)u16Red << (pstDevice->stVarScreenInfo.stBitFieldRed.u32Offset & 0xff);
            uVar7 = (u32)u16Green << (pstDevice->stVarScreenInfo.stBitFieldGreen.u32Offset & 0xff);
            uVar6 = (u32)u16Blue << (pstDevice->stVarScreenInfo.stBitFieldBlue.u32Offset & 0xff);
            CamOsMemset(&stMhalPaletteCfg,0,5);
            stMhalPaletteCfg.u8Idx = (MS_U8)u32Index;
            stMhalPaletteCfg.stEntry.u8A = (MS_U8)uVar5;
            stMhalPaletteCfg.stEntry.u8R = (MS_U8)uVar8;
            stMhalPaletteCfg.stEntry.u8G = (MS_U8)uVar7;
            stMhalPaletteCfg.stEntry.u8B = (MS_U8)uVar6;
            pMVar3 = MHAL_RGN_GetInternalApis();
            (*pMVar3->fpGopSetPalette)(pvVar1,&stMhalPaletteCfg);
            pMVar3 = MHAL_RGN_GetInternalApis();
            (*pMVar3->fpProcess)(pvVar1);
            pstDevice->u32PseudoPalette[u32Index] = (uVar5 | uVar8 | uVar7 | uVar6) & 0xffff;
        }
        MVar2 = 0;
    }
    return MVar2;
}

static MI_S32 _MI_FB_NORMAL_HalSetAlphaForCur(MI_U8 u8GopIdx, MI_U8 u8GwinId, MI_FB_ColorFmt_e eClrFmt, const MI_FB_GlobalAlpha_t *pstAlpha)
{
    u16 uVar1;
    void *pvVar2;
    MHAL_RGN_InternalApis_t *pMVar3;
    MHAL_RGN_GopAlphaZeroOpaqueConfig_t stMhalAlphaZeroOpaqueCfg;
    MHAL_RGN_GopBlendConfig_t stMhalBlendCfg;
    MHAL_RGN_GopGwinAlphaConfig_t stMhalGwinAlphaCfg;
    MHAL_RGN_GopGwinArgb1555AlphaConfig_t stMhalArgb1555Cfg;

    pvVar2 = _MI_FB_NORMAL_GetGopInstance(u8GopIdx);
    if (pvVar2 == NULL)
    {
        DBG_ERR(462, "[gopidx:%d] get gop instance failed\n");
        return MI_ERR_FB_NOT_SUPPORT;
    }
    CamOsMemset(&stMhalAlphaZeroOpaqueCfg,0,8);
    CamOsMemset(&stMhalGwinAlphaCfg,0,0xc);
    CamOsMemset(&stMhalBlendCfg,0,8);
    CamOsMemset(&stMhalArgb1555Cfg,0,0xc);
    stMhalAlphaZeroOpaqueCfg.bEn = 0;
    stMhalAlphaZeroOpaqueCfg.bConstAlpha = ~(u8)pstAlpha->u8AlphaMode & 1;
    stMhalAlphaZeroOpaqueCfg.ePixelFormat = _MI_FB_NORMAL_ConvertToHalPixFmt(eClrFmt);
    pMVar3 = MHAL_RGN_GetInternalApis();
    (*pMVar3->fpGopSetAlphaZeroOpaque)(pvVar2,&stMhalAlphaZeroOpaqueCfg);
    stMhalGwinAlphaCfg.eAlphaType = pstAlpha->u8AlphaMode & E_MHAL_GOP_GWIN_ALPHA_PIXEL;
    if ((pstAlpha->u8AlphaMode & 1) == 0)
    {
        stMhalGwinAlphaCfg.u8ConstAlphaVal = pstAlpha->u8GlobalAlpha;
    }
    else
    {
        stMhalGwinAlphaCfg.eAlphaType = E_MHAL_GOP_GWIN_ALPHA_PIXEL;
        if (eClrFmt != E_MI_FB_COLOR_FMT_ARGB1555)
            stMhalGwinAlphaCfg.u8ConstAlphaVal = 0xff;
    }
    stMhalGwinAlphaCfg.u32GwinId = (u32)u8GwinId;
    pMVar3 = MHAL_RGN_GetInternalApis();
    (*pMVar3->fpGopGwinSetAlphaType)(pvVar2,&stMhalGwinAlphaCfg);
    if ((int)((u32)pstAlpha->u8AlphaMode << 0x1f) < 0)
    {
        stMhalArgb1555Cfg.eAlphaType = E_MHAL_GOP_GWIN_ARGB1555_ALPHA0;
        stMhalArgb1555Cfg.u8AlphaVal = pstAlpha->u8Alpha0;
        pMVar3 = MHAL_RGN_GetInternalApis();
        (*pMVar3->fpGopSetArgb1555AlphaVal)(pvVar2,&stMhalArgb1555Cfg);
        stMhalArgb1555Cfg.eAlphaType = E_MHAL_GOP_GWIN_ARGB1555_ALPHA1;
        stMhalArgb1555Cfg.u8AlphaVal = pstAlpha->u8Alpha1;
        pMVar3 = MHAL_RGN_GetInternalApis();
        (*pMVar3->fpGopSetArgb1555AlphaVal)(pvVar2,&stMhalArgb1555Cfg);
    }
    uVar1 = pstAlpha->u8AlphaMode;
    stMhalBlendCfg.eBlendType = uVar1 & 8;
    if ((int)((u32)uVar1 << 0x1d) < 0)
    {
        if ((uVar1 & 8) == 0)
        {
            stMhalBlendCfg.eBlendType = E_MHAL_GOP_BLEND_SRC_DEST_ALPHA;
            goto LAB_600051a2;
        }
        stMhalBlendCfg.eBlendType = E_MHAL_GOP_BLEND_SRC_PLANE_DEST_ALPHA_PLANE;
    }
    else
    {
        if ((uVar1 & 8) == 0)
            goto LAB_600051a2;
        stMhalBlendCfg.eBlendType = E_MHAL_GOP_BLEND_SRC_ALPHA_PALNE_DEST_PLANE;
    }
    stMhalBlendCfg.u16PlaneAlpha = pstAlpha->u16PlaneAlpha;
LAB_600051a2:
    pMVar3 = MHAL_RGN_GetInternalApis();
    (*pMVar3->fpGopSetBlend)(pvVar2,&stMhalBlendCfg);
    pMVar3 = MHAL_RGN_GetInternalApis();
    (*pMVar3->fpProcess)(pvVar2);
    return 0;
}

static MI_S32 _MI_FB_NORMAL_HalSetAlphaForUi(MI_U8 u8GopIdx, MI_U8 u8GwinId, MI_FB_ColorFmt_e eClrFmt, const MI_FB_GlobalAlpha_t *pstAlpha)
{
    u16 uVar1;
    u8 bVar2;
    void *pvVar3;
    MHAL_RGN_InternalApis_t *pMVar4;
    MHAL_RGN_GopBlendConfig_t stMhalBlendCfg;
    MHAL_RGN_GopAlphaZeroOpaqueConfig_t stMhalAlphaZeroOpaqueCfg;
    MHAL_RGN_GopGwinAlphaConfig_t stMhalGwinAlphaCfg;

    pvVar3 = _MI_FB_NORMAL_GetGopInstance(u8GopIdx);
    if (pvVar3 == NULL)
    {
        DBG_ERR(537, "[gopidx:%d] get gop instance failed\n", (u32)u8GopIdx);
        return MI_ERR_FB_NOT_SUPPORT;
    }
    CamOsMemset(&stMhalAlphaZeroOpaqueCfg,0,8);
    CamOsMemset(&stMhalGwinAlphaCfg,0,0xc);
    CamOsMemset(&stMhalBlendCfg,0,8);
    bVar2 = (u8)pstAlpha->u8AlphaMode;
    if (eClrFmt == E_MI_FB_COLOR_FMT_ARGB1555)
    {
        stMhalAlphaZeroOpaqueCfg.bEn = bVar2 & 2;
    }
    else
        stMhalAlphaZeroOpaqueCfg.bEn = 0;
    stMhalAlphaZeroOpaqueCfg.bConstAlpha = ~bVar2 & 1;
    stMhalAlphaZeroOpaqueCfg.ePixelFormat = _MI_FB_NORMAL_ConvertToHalPixFmt(eClrFmt);
    pMVar4 = MHAL_RGN_GetInternalApis();
    (*pMVar4->fpGopSetAlphaZeroOpaque)(pvVar3,&stMhalAlphaZeroOpaqueCfg);
    uVar1 = pstAlpha->u8AlphaMode;
    stMhalGwinAlphaCfg.eAlphaType = uVar1 & E_MHAL_GOP_GWIN_ALPHA_PIXEL;
    if ((uVar1 & 1) == 0)
    {
        stMhalGwinAlphaCfg.u8ConstAlphaVal = pstAlpha->u8GlobalAlpha;
    }
    else
    {
        stMhalGwinAlphaCfg.eAlphaType = E_MHAL_GOP_GWIN_ALPHA_PIXEL;
        if (eClrFmt == E_MI_FB_COLOR_FMT_ARGB1555)
        {
            stMhalGwinAlphaCfg.u8ConstAlphaVal = pstAlpha->u8Alpha1;
            if (-1 < (int)((u32)uVar1 << 0x1e))
                stMhalGwinAlphaCfg.u8ConstAlphaVal = ~stMhalGwinAlphaCfg.u8ConstAlphaVal;
        }
        else
            stMhalGwinAlphaCfg.u8ConstAlphaVal = 0xff;
    }
    stMhalGwinAlphaCfg.u32GwinId = (u32)u8GwinId;
    pMVar4 = MHAL_RGN_GetInternalApis();
    (*pMVar4->fpGopGwinSetAlphaType)(pvVar3,&stMhalGwinAlphaCfg);
    uVar1 = pstAlpha->u8AlphaMode;
    stMhalBlendCfg.eBlendType = uVar1 & 8;
    if ((uVar1 & 4) == 0)
    {
        if ((uVar1 & 8) == 0)
            goto LAB_600052dc;
        stMhalBlendCfg.eBlendType = E_MHAL_GOP_BLEND_SRC_ALPHA_PALNE_DEST_PLANE;
    }
    else
    {
        if ((uVar1 & 8) == 0)
        {
            stMhalBlendCfg.eBlendType = E_MHAL_GOP_BLEND_SRC_DEST_ALPHA;
            goto LAB_600052dc;
        }
        stMhalBlendCfg.eBlendType = E_MHAL_GOP_BLEND_SRC_PLANE_DEST_ALPHA_PLANE;
    }
    stMhalBlendCfg.u16PlaneAlpha = pstAlpha->u16PlaneAlpha;
LAB_600052dc:
    pMVar4 = MHAL_RGN_GetInternalApis();
    (*pMVar4->fpGopSetBlend)(pvVar3,&stMhalBlendCfg);
    pMVar4 = MHAL_RGN_GetInternalApis();
    (*pMVar4->fpProcess)(pvVar3);
    return 0;
}

static MI_S32 _MI_FB_NORMAL_HalSetStretchWin(MI_U8 u8GopIdx, MI_FB_NORMAL_StretchWinInfo_t *pstStretchWinInfo)
{
    void *pvVar1;
    MI_S32 MVar2;
    MHAL_RGN_InternalApis_t *pMVar3;
    MHAL_RGN_GopStretchWinConfig_t stMhalStretchWinCfg;

    pvVar1 = _MI_FB_NORMAL_GetGopInstance(u8GopIdx);
    if (pvVar1 == NULL)
    {
        DBG_ERR(603, "[gopidx:%d] get gop instance failed\n", (u32)u8GopIdx);
        MVar2 = MI_ERR_FB_NOT_SUPPORT;
    }
    else
    {
        CamOsMemset(&stMhalStretchWinCfg,0,0x20);
        stMhalStretchWinCfg.stSrcWinCfg.u32Y = (MS_U32)pstStretchWinInfo->u16Ypos;
        stMhalStretchWinCfg.stSrcWinCfg.u32Width = (MS_U32)pstStretchWinInfo->u16SrcWidth;
        stMhalStretchWinCfg.stSrcWinCfg.u32X = (MS_U32)pstStretchWinInfo->u16Xpos;
        stMhalStretchWinCfg.stDestWinCfg.u32Width = (MS_U32)pstStretchWinInfo->u16DstWidth;
        stMhalStretchWinCfg.stSrcWinCfg.u32Height = (MS_U32)pstStretchWinInfo->u16SrcHeight;
        stMhalStretchWinCfg.stDestWinCfg.u32Height = (MS_U32)pstStretchWinInfo->u16DstHeight;
        stMhalStretchWinCfg.stDestWinCfg.u32X = stMhalStretchWinCfg.stSrcWinCfg.u32X;
        stMhalStretchWinCfg.stDestWinCfg.u32Y = stMhalStretchWinCfg.stSrcWinCfg.u32Y;
        pMVar3 = MHAL_RGN_GetInternalApis();
        (*pMVar3->fpGopSetBaseWindow)(pvVar1,&stMhalStretchWinCfg);
        pMVar3 = MHAL_RGN_GetInternalApis();
        (*pMVar3->fpProcess)(pvVar1);
        MVar2 = 0;
    }
    return MVar2;
}

static MI_S32 _MI_FB_NORMAL_HalSetGwin(MI_U8 u8GopIdx, MI_U8 u8GwinId, MI_FB_NORMAL_GwinInfo_t *pstGwinInfo)
{
    void *pvVar1;
    MI_S32 MVar2;
    MS_U32 MVar3;
    u32 uVar4;
    MHAL_RGN_InternalApis_t *pMVar5;
    MHAL_RGN_GopGwinPixelFmtConfig_t stMhalGwinPixelFmtCfg;
    MHAL_RGN_GopGwinBufferConfig_t stMhalBufferCfg;
    MHAL_RGN_GopGwinWinConfig_t stMhalGwinWinCfg;

    uVar4 = (u32)u8GwinId;
    pvVar1 = _MI_FB_NORMAL_GetGopInstance(u8GopIdx);
    if (pvVar1 == NULL)
    {
        DBG_ERR(633, "[gopidx:%d] get gop instance failed\n", (u32)u8GopIdx);
        MVar2 = MI_ERR_FB_NOT_SUPPORT;
    }
    else
    {
        MVar2 = 0;
        CamOsMemset(&stMhalGwinPixelFmtCfg,0,8);
        CamOsMemset(&stMhalGwinWinCfg,0,0x28);
        CamOsMemset(&stMhalBufferCfg,0,0x10);
        stMhalGwinPixelFmtCfg.u32GwinId = uVar4;
        stMhalGwinPixelFmtCfg.ePixelFormat = _MI_FB_NORMAL_ConvertToHalPixFmt(pstGwinInfo->eClrFmt);
        stMhalGwinWinCfg.u32Stride = pstGwinInfo->u32Pitch;
        stMhalGwinWinCfg.stWinCfg.u32X = pstGwinInfo->u32Xpos;
        stMhalBufferCfg.u16Xoffset = 0;
        stMhalGwinWinCfg.stWinCfg.u32Y = pstGwinInfo->u32Ypos;
        stMhalGwinWinCfg.stWinCfg.u32Width = pstGwinInfo->u32Width;
        stMhalGwinWinCfg.stWinCfg.u32Height = pstGwinInfo->u32Height;
        stMhalBufferCfg.phyAddr = pstGwinInfo->phyAddr;
        stMhalBufferCfg.u32GwinId = uVar4;
        stMhalGwinWinCfg.u32GwinId = uVar4;
        MVar3 = (*g_stMhalChipOps.fpGetGopXPosAlign)(stMhalGwinPixelFmtCfg.ePixelFormat);
        uVar4 = ((u32)(pstGwinInfo->u32Xpos) / (u32)(MVar3 & 0xff));
        stMhalGwinWinCfg.stWinCfg.u32X = uVar4 * (MVar3 & 0xff);
        pMVar5 = MHAL_RGN_GetInternalApis();
        (*pMVar5->fpGopGwinSetPixelFormat)(pvVar1,&stMhalGwinPixelFmtCfg);
        pMVar5 = MHAL_RGN_GetInternalApis();
        (*pMVar5->fpGopGwinSetWindow)(pvVar1,&stMhalGwinWinCfg);
        pMVar5 = MHAL_RGN_GetInternalApis();
        (*pMVar5->fpGopGwinSetBuffer)(pvVar1,&stMhalBufferCfg);
        pMVar5 = MHAL_RGN_GetInternalApis();
        (*pMVar5->fpProcess)(pvVar1);
    }
    return MVar2;
}

static MI_S32 _MI_FB_NORMAL_HalSetGwinOnOff(MI_U8 u8GopIdx, MI_U8 u8GwinId, MI_BOOL bEnable)
{
    void *pvVar1;
    MI_S32 MVar2;
    MHAL_RGN_InternalApis_t *pMVar3;
    MHAL_RGN_GopGwinOnOffConfig_t stMhalGwinOnOffCfg;

    pvVar1 = _MI_FB_NORMAL_GetGopInstance(u8GopIdx);
    if (pvVar1 == NULL)
    {
        DBG_ERR(673, "[gopidx:%d] get gop instance failed\n", (u32)u8GopIdx);
        MVar2 = -0x5ff5dff8;
    }
    else
    {
        CamOsMemset(&stMhalGwinOnOffCfg,0,8);
        stMhalGwinOnOffCfg.u32GwinId = (u32)u8GwinId;
        stMhalGwinOnOffCfg.bEn = bEnable;
        pMVar3 = MHAL_RGN_GetInternalApis();
        (*pMVar3->fpGopGwinSetOnOff)(pvVar1,&stMhalGwinOnOffCfg);
        pMVar3 = MHAL_RGN_GetInternalApis();
        (*pMVar3->fpProcess)(pvVar1);
        MVar2 = 0;
    }
    return MVar2;
}

static MI_S32 _MI_FB_NORMAL_HalSetCompressionInfoOnOff(MI_U8 u8GopIdx, MI_BOOL bEnable)
{
    static const u8 CSWTCH_77[] = {5, 3, 4};
    u8 uVar1;
    MS_BOOL MVar2;
    void *pvVar4;
    MHAL_RGN_InternalApis_t *pMVar5;
    u32 uVar6;
    MHAL_RGN_IfcdOnOffConfig_t stMhalOnOffCfg;

    uVar6 = u8GopIdx & 7;
    if (uVar6 < 3)
    {
        uVar1 = *(u8 *)((int)&CSWTCH_77 + uVar6);
    }
    else
        uVar1 = 9;
    if ((g_stMhalChipOps.fpIsSupportIfcd == NULL) || (MVar2 = (*g_stMhalChipOps.fpIsSupportIfcd)((MHAL_RGN_TargetType_e)uVar1), MVar2 == 0))
    {
        DBG_INFO(695, "This GOP Unsupport IFCD\n");
    }
    else
    {
        pvVar4 = _MI_FB_NORMAL_GetIfcdInstance(u8GopIdx);
        if (pvVar4 == NULL)
        {
            DBG_ERR(701, "[gopidx:%d] set ifcd instance failed\n", (u32)u8GopIdx);
            return MI_ERR_FB_NOT_SUPPORT;
        }
        CamOsMemset(&stMhalOnOffCfg,0,1);
        stMhalOnOffCfg.bEn = bEnable;
        pMVar5 = MHAL_RGN_GetInternalApis();
        (*pMVar5->fpIfcdSetOnOff)(pvVar4,&stMhalOnOffCfg);
        pMVar5 = MHAL_RGN_GetInternalApis();
        (*pMVar5->fpProcess)(pvVar4);
    }
    return 0;
}

static MI_S32 _MI_FB_NORMAL_HalSetCompressionInfo(MI_U8 u8GopIdx, MI_PHY phyAttr, MI_PHY imiAttr, MI_FB_Compression_t *pstCompression)
{
    static const u8 CSWTCH_77[] = {5, 3, 4};
    u8 uVar1;
    MS_BOOL MVar2;
    void *pvVar4;
    MHAL_RGN_InternalApis_t *pMVar5;
    u32 uVar6;
    MHAL_RGN_IfcdAttrConfig_t stAttrCfg;
    MHAL_RGN_IfcdBufferConfig_t stBufferCfg;

    uVar6 = u8GopIdx & 7;
    if (uVar6 < 3)
    {
        uVar1 = *(u8 *)((int)&CSWTCH_77 + uVar6);
    }
    else
        uVar1 = 9;
    if ((g_stMhalChipOps.fpIsSupportIfcd == NULL) || (MVar2 = (*g_stMhalChipOps.fpIsSupportIfcd)((MHAL_RGN_TargetType_e)uVar1), MVar2 == 0))
    {
        DBG_INFO(720, "This GOP Unsupport IFCD\n");
    }
    else
    {
        pvVar4 = _MI_FB_NORMAL_GetIfcdInstance(u8GopIdx);
        if (pvVar4 == NULL)
        {
            DBG_ERR(727, "[gopidx:%d] set ifcd instance failed\n", (u32)u8GopIdx);
            return MI_ERR_FB_NOT_SUPPORT;
        }
        if (pstCompression->bEnable == 0)
            return 0;
        CamOsMemset(&stAttrCfg,0,0xc);
        CamOsMemset(&stBufferCfg,0,0x10);
        stAttrCfg.bHalfBlock = 1;
        stAttrCfg.bBlockSplit = pstCompression->bBlockSplit;
        stAttrCfg.bColorTransform = pstCompression->bColorTransform;
        stAttrCfg.ePixelFmt = _MI_FB_NORMAL_ConvertToHalPixFmt(pstCompression->eColorFmt);
        if (stAttrCfg.ePixelFmt == E_MHAL_GOP_PIXEL_FORMAT_ARGB8888)
            stAttrCfg.ePixelFmt = E_MHAL_GOP_PIXEL_FORMAT_ABGR8888;
        stAttrCfg.u16Width = pstCompression->u16Width;
        stAttrCfg.u16Height = pstCompression->u16Height;
        stBufferCfg.phyHeaderAddr = phyAttr;
        stBufferCfg.phyImiAddr = imiAttr;
        pMVar5 = MHAL_RGN_GetInternalApis();
        (*pMVar5->fpIfcdSetAttr)(pvVar4,&stAttrCfg);
        pMVar5 = MHAL_RGN_GetInternalApis();
        (*pMVar5->fpIfcdSetBuffer)(pvVar4,&stBufferCfg);
        pMVar5 = MHAL_RGN_GetInternalApis();
        (*pMVar5->fpProcess)(pvVar4);
    }
    return 0;
}

static MI_S32 _MI_FB_NORMAL_GetDispTimingInfo(MI_U8 u8GopIdx, MHAL_DISP_DisplayInfo_t *pstDisplayInfo)
{
    void *                  pDispCtx = NULL;
    MHAL_DISP_DisplayInfo_t stDisplayInfo;

    CamOsMemset(&stDisplayInfo, 0, sizeof(MHAL_DISP_DisplayInfo_t));
    DRV_DISP_IF_DeviceGetInstance(MI_FB_GOP_GROUP_ID(u8GopIdx), &pDispCtx);
    if (!pDispCtx || DRV_DISP_IF_DeviceGetDisplayInfo(pDispCtx, &stDisplayInfo) != TRUE)
    {
        return MI_ERR_FB_UNEXIST;
    }
    CamOsMemcpy(pstDisplayInfo, &stDisplayInfo, sizeof(MHAL_DISP_DisplayInfo_t));
    return MI_SUCCESS;
}

static void _MI_FB_NORMAL_SharedDispIsrHandler(u32 eIntNum, void *data)
{
    CamOsAtomicIncReturn((void *)((int)data + 0x1c));
    CamOsConditionWakeUpAll((void *)((int)data + 0x20));
}

static MI_S32 _MI_FB_NORMAL_GetScreenWinSize(MI_U8 u8GopIdx, MI_U32 *pu32ScreenWidth, MI_U32 *pu32ScreenHeight)
{
    MHAL_DISP_DisplayInfo_t stDisplayInfo;

    CamOsMemset(&stDisplayInfo, 0, sizeof(MHAL_DISP_DisplayInfo_t));
    if (_MI_FB_NORMAL_GetDispTimingInfo(u8GopIdx, &stDisplayInfo) != MI_SUCCESS)
    {
        DBG_ERR(791, "[gopidx:%d] get display timing failed\n", u8GopIdx);
        return MI_ERR_FB_BUSY;
    }
    *pu32ScreenWidth  = stDisplayInfo.u16Width;
    *pu32ScreenHeight = stDisplayInfo.u16Height;
    DBG_INFO(796, "Get disp screen size [%d, %d]\n", *pu32ScreenWidth, *pu32ScreenHeight);
    return MI_SUCCESS;
}

static void *_MI_FB_NORMAL_SyncDispTimingThread(void *data)
{
    MI_U8 MVar1;
    u32 uVar2;
    int iVar3;
    void *p0;
    int iVar4;
    MI_S32 MVar5;
    MI_FB_IMPL_HwCursor_t *pMVar6;
    MI_FB_NORMAL_PathDevice_t *pMVar7;
    CamOsAtomic_t *p0_00;
    u64 uVar8;
    u64 uVar9;
    MHAL_DISP_DisplayInfo_t stDisplayInfo;
    MI_FB_NORMAL_HandleDispIsr_t *pstHandleDispIsr = data;

    do
    {
        uVar2 = CamOsThreadShouldStop();
        if (uVar2 == 0)
            return NULL;
        p0_00 = &pstHandleDispIsr->stIsrCnt;
        uVar2 = 5000;
        iVar3 = CamOsAtomicRead(p0_00);
        uVar8 = CamOsGetTimeInMs();
        p0 = _CamOsConditionTokenAlloc(&pstHandleDispIsr->stWaitIsrTcond);
        do
        {
            iVar4 = CamOsAtomicRead(p0_00);
            if (iVar3 != iVar4)
                goto LAB_60006482;
            iVar4 = _CamOsConditionTokenTimedWait(p0,uVar2);
            if (iVar4 != 0)
                break;
            uVar9 = CamOsGetTimeInMs();
            uVar2 = ((int)uVar8 + 5000) - (int)uVar9;
        } while (uVar2 < 0x1389);
        CamOsAtomicRead(p0_00);
    LAB_60006482:
        _CamOsConditionTokenFree(&pstHandleDispIsr->stWaitIsrTcond,p0);
        CamOsTsemDown(&pstHandleDispIsr->stSyncTimingSem);
        pMVar7 = pstHandleDispIsr->pstNormalPathDevice;
        MVar1 = pMVar7->u8GopIdx;
        CamOsMemset(&stDisplayInfo,0,0xe);
        MVar5 = _MI_FB_NORMAL_GetDispTimingInfo(MVar1,&stDisplayInfo);
        if (MVar5 == 0)
        {
            pstHandleDispIsr->pstNormalPathDevice->stDevice.u32ScreenWidth = (u32)stDisplayInfo.u16Width;
            pstHandleDispIsr->pstNormalPathDevice->stDevice.u32ScreenHeight = (u32)stDisplayInfo.u16Height;
            if ((pstHandleDispIsr->bSyncDispTiming != 0) && (((u32)pMVar7->stStretchWinInfo.u16DstWidth != (u32)stDisplayInfo.u16Width || ((u32)pMVar7->stStretchWinInfo.u16DstHeight != (u32)stDisplayInfo.u16Height))))
            {
                pMVar7->stStretchWinInfo.u16DstWidth = stDisplayInfo.u16Width;
                pMVar7->stStretchWinInfo.u16DstHeight = stDisplayInfo.u16Height;
                _MI_FB_NORMAL_HalSetStretchWin(MVar1,&pMVar7->stStretchWinInfo);
            }
            pMVar6 = pstHandleDispIsr->pstNormalPathDevice->stDevice.pstHwCursor;
            if (pMVar6 != NULL)
            {
                MVar1 = *(MI_U8 *)&pMVar6[1].stHwCursorOps.fpConfig;
                if ((*(MI_U16 *)((int)&pMVar6[1].stHwCursorOps.fpDeinit + 2) != stDisplayInfo.u16Width) || (*(MI_U16 *)&pMVar6[1].stHwCursorOps.fpSetWindow != stDisplayInfo.u16Height))
                {
                    *(MI_U16 *)((int)&pMVar6[1].stHwCursorOps.fpDeinit + 2) = stDisplayInfo.u16Width;
                    *(MI_U16 *)&pMVar6[1].stHwCursorOps.fpSetWindow = stDisplayInfo.u16Height;
                    _MI_FB_NORMAL_HalSetStretchWin(MVar1,(MI_FB_NORMAL_StretchWinInfo_t *) ((int)&pMVar6[1].stHwCursorOps.fpConfig + 2));
                }
            }
            CamOsTsemUp(&pstHandleDispIsr->stSyncTimingSem);
        }
    } while ( 1 );
}

static void _MI_FB_NORMAL_GetDispIsrHandler(MI_U8 u8GopIdx, MI_FB_NORMAL_HandleDispIsr_t **ppstGopHandleDispIsr)
{
    MI_FB_NORMAL_HandleDispIsr_t *pstPosGopHandleDispIsr = NULL;

    CAM_OS_LIST_FOR_EACH_ENTRY(pstPosGopHandleDispIsr, &g_stTimingSyncInfo.HandleDispIsrLink, HandleNode)
    {
        if (pstPosGopHandleDispIsr->u8GopGroupId == MI_FB_GOP_GROUP_ID(u8GopIdx))
        {
            *ppstGopHandleDispIsr = pstPosGopHandleDispIsr;
            return;
        }
    }
    *ppstGopHandleDispIsr = NULL;
}

static MI_S32 _MI_FB_NORMAL_CreateDispIsrHandler(MI_FB_NORMAL_PathDevice_t *pstNormalPathDevice)
{
    u8 bVar1;
    u8 uVar2;
    struct CamOsListHead_t *pList;
    u32 uVar3;
    MI_S32 MVar4;
    MI_U32 u32DispDevCnt;
    CamOsThreadAttrb_t stThreadAttr;

    bVar1 = pstNormalPathDevice->u8GopIdx;
    u32DispDevCnt = 0;
    pList = CamOsMemAlloc(0x28);
    if (pList == NULL)
    {
        MVar4 = MI_ERR_FB_NOMEM;
    }
    else
    {
        *(u8 *)&pList[1].pNext = bVar1 >> 3;
        CAM_OS_INIT_LIST_HEAD(pList);
        CamOsTsemInit((void **)(pList + 3),1);
        CamOsAtomicSet((CamOsAtomic_t *)&pList[3].pPrev,0);
        CamOsConditionInit((void **)(pList + 4));
        pList[2].pPrev = (struct CamOsListHead_t *)pstNormalPathDevice;
        CAM_OS_LIST_ADD_TAIL(pList, (void *)((u8 *)&g_stTimingSyncInfo + 4));
        *(s8 *)((int)&pList[1].pNext + 1) = *(s8 *)((int)&pList[1].pNext + 1) + 1;
        uVar2 = DRV_DISP_IF_DeviceGetHwCount(&u32DispDevCnt);
        if ((((uVar2 == 1) && (*(u8 *)&pList[1].pNext < u32DispDevCnt)) && (uVar2 = DRV_DISP_IRQ_GetIsrNumByDevId((u32)*(u8 *)&pList[1].pNext,(MI_U32 *)&pList[1].pPrev), uVar2 == 1)) && (uVar3 = CamOsIrqRequest((u32)pList[1].pPrev,_MI_FB_NORMAL_SharedDispIsrHandler, "MI_FB_SYNC_DISP",pList), uVar3 == 0))
        {
            *(u16 *)&pList[2].pNext = 0x101;
            CamOsMemset(&stThreadAttr,0,0x14);
            stThreadAttr.nPriority = 0x32;
            stThreadAttr.nStackSize = 0x1000;
            stThreadAttr.szName = "MI_FB_SYNC_DISP";
            CamOsThreadCreate((void **)&pList[4].pPrev,&stThreadAttr,_MI_FB_NORMAL_SyncDispTimingThread,pList);
            MVar4 = 0;
        }
        else
            MVar4 = 0;
    }
    return MVar4;
}

static MI_S32 _MI_FB_NORMAL_SyncDispTimingConfig(MI_FB_NORMAL_PathDevice_t *pstNormalPathDevice)
{
    MI_S32 MVar1;
    MI_FB_NORMAL_HandleDispIsr_t *pstHandleDispIsr;
    MHAL_DISP_DisplayInfo_t stDisplayInfo;

    pstHandleDispIsr = NULL;
    CamOsMemset(&stDisplayInfo,0,0xe);
    MVar1 = _MI_FB_NORMAL_GetDispTimingInfo(pstNormalPathDevice->u8GopIdx,&stDisplayInfo);
    if (MVar1 == 0)
    {
        pstNormalPathDevice->stDevice.u32ScreenWidth = (u32)stDisplayInfo.u16Width;
        pstNormalPathDevice->stDevice.u32ScreenHeight = (u32)stDisplayInfo.u16Height;
    }
    CamOsRwsemDownRead(&g_stTimingSyncInfo.stCtxRwSem);
    _MI_FB_NORMAL_GetDispIsrHandler(pstNormalPathDevice->u8GopIdx,&pstHandleDispIsr);
    if (pstHandleDispIsr == NULL)
    {
        MVar1 = _MI_FB_NORMAL_CreateDispIsrHandler(pstNormalPathDevice);
        if (MVar1 != 0)
        {
            DBG_ERR(940, "gopidx:%d alloc disp isr handle node failed\n", (u32)pstNormalPathDevice->u8GopIdx);
            CamOsRwsemUpRead(&g_stTimingSyncInfo.stCtxRwSem);
            return MVar1;
        }
    }
    else
        pstHandleDispIsr->u8RefCnt = pstHandleDispIsr->u8RefCnt + 1;
    CamOsRwsemUpRead(&g_stTimingSyncInfo.stCtxRwSem);
    return 0;
}

static MI_S32 _MI_FB_NORMAL_UiSetAlpha(MI_FB_IMPL_Device_t *pstDevice, const MI_FB_GlobalAlpha_t *pstAlpha)
{
    u8 u8GopIdx;
    MI_U8 u8GwinId;
    MI_S32 MVar1;

    u8GopIdx = *(u8 *)&pstDevice[1].hFbModHandle;
    u8GwinId = *(MI_U8 *)((int)&pstDevice[1].hFbModHandle + 1);
    if ((u8GopIdx & 7) == 1)
    {
        MVar1 = _MI_FB_NORMAL_HalSetAlphaForUi(u8GopIdx,u8GwinId,pstDevice->ePixelFmt,pstAlpha);
        return MVar1;
    }
    MVar1 = _MI_FB_NORMAL_HalSetAlphaForCur(u8GopIdx,u8GwinId,pstDevice->ePixelFmt,pstAlpha);
    return MVar1;
}

static MI_S32 _MI_FB_NORMAL_UiSetWindow(MI_FB_IMPL_Device_t *pstDevice, MI_FB_Rectangle_t *pstWinRect, const MI_FB_IMPL_Buf_t *pstBuf)
{
    MI_U16 MVar1;
    MI_U16 MVar2;
    MS_U32 (*p_Var3)(MHAL_RGN_GopPixelFormat_e);
    MI_S32 MVar5;
    MHAL_RGN_GopPixelFormat_e MVar6;
    MS_U32 MVar7;
    u32 uVar9;
    u32 uVar10;
    int iVar11;
    u32 uVar12;
    u32 uVar13;
    int iVar14;
    MI_U32 u32ScreenWidth;
    MI_U32 u32ScreenHeight;
    MI_FB_NORMAL_StretchWinInfo_t stStretchWinInfo;
    MI_FB_IMPL_Buf_t stBuf;
    MI_FB_NORMAL_GwinInfo_t stGwinInfo;

    u32ScreenWidth = 0;
    u32ScreenHeight = 0;
    if (((u32)pstDevice[1].hFbModHandle & 7) == 1)
    {
    LAB_60005fc8:
        MVar5 = _MI_FB_NORMAL_GetScreenWinSize(*(MI_U8 *)&pstDevice[1].hFbModHandle,&u32ScreenWidth,&u32ScreenHeight);
        if (MVar5 != 0)
        {
            DBG_INFO(1001, "[gopidx:%d] get screen win size failed\n", (u32)*(u8 *)&pstDevice[1].hFbModHandle);
            u32ScreenWidth = pstDevice->u32ScreenWidth;
            u32ScreenHeight = pstDevice->u32ScreenHeight;
        }
        if ((u32ScreenWidth == 0) || (u32ScreenHeight == 0))
        {
            DBG_ERR(1007, "[gopidx:%d] screen win size is [%d, %d]\n", (u32)*(u8 *)&pstDevice[1].hFbModHandle, u32ScreenWidth, u32ScreenHeight);
            return MI_ERR_FB_BUSY;
        }
        pstDevice->u32ScreenWidth = u32ScreenWidth;
        pstDevice->u32ScreenHeight = u32ScreenHeight;
        if ((u32ScreenWidth < pstWinRect->u16Width) || (u32ScreenHeight < pstWinRect->u16Height))
        {
            DBG_ERR(1015, "[gopidx:%d] WinRect size(%d:%d) can\'t larger than screen size(%d:%d)\n", (u32)*(u8 *)&pstDevice[1].hFbModHandle, (u32)pstWinRect->u16Width, (u32)pstWinRect->u16Height, u32ScreenWidth, u32ScreenHeight);
        }
        else
        {
            CamOsMemset(&stGwinInfo,0,0x28);
            CamOsMemcpy(&stBuf,pstBuf,0x18);
            stBuf.u32HotSpotX = 0;
            stBuf.u32HotSpotY = 0;
            uVar12 = (u32)pstDevice->phyAddr;
            uVar9 = pstBuf->u32HotSpotY * pstBuf->u32Stride;
            uVar13 = uVar12 + uVar9;
            switch (pstBuf->eColorFmt)
            {
                case E_MI_FB_COLOR_FMT_RGB565:
                case E_MI_FB_COLOR_FMT_ARGB4444:
                case E_MI_FB_COLOR_FMT_ARGB1555:
                case E_MI_FB_COLOR_FMT_YUV422:
                    iVar11 = 2;
                    break;
                default:
                    iVar11 = 0xffff;
                    break;
                case E_MI_FB_COLOR_FMT_I8:
                    iVar11 = 1;
                    break;
                case E_MI_FB_COLOR_FMT_ARGB8888:
                    iVar11 = 4;
            }
            uVar10 = pstBuf->u32HotSpotX * iVar11;
            iVar11 = uVar13 + uVar10;
            iVar14 = *(int *)((int)&pstDevice->phyAddr + 4) + (u32)((u32)(uVar12) + (u32)(uVar9) < (u32)(uVar12)) + (u32)((u32)(uVar13) + (u32)(uVar10) < (u32)(uVar13));
            _MI_FB_NORMAL_CalGwinSize(u32ScreenWidth,u32ScreenHeight,(((u64)(u32)(iVar14) << 32) | (u32)(iVar11)),(u32)pstWinRect->u16Xpos, (u32)pstWinRect->u16Ypos,&stBuf,&stGwinInfo);
            p_Var3 = g_stMhalChipOps.fpGetGopWidthAlign;
            if ((g_stMhalChipOps.fpGetGopWidthAlign == NULL) || (g_stMhalChipOps.fpGetGopPitchAlign == NULL))
            {
                DBG_ERR(1031, "Unsupport GOP.\n");
                goto LAB_p1;
            }
            MVar6 = _MI_FB_NORMAL_ConvertToHalPixFmt(pstBuf->eColorFmt);
            MVar7 = (*p_Var3)(MVar6);
            uVar9 = (MVar7 & 0xff) - 1;
            if ((-(stGwinInfo.u32Width & uVar9) & uVar9) == 0)
            {
                MVar7 = (*g_stMhalChipOps.fpGetGopPitchAlign)();
                uVar9 = (MVar7 & 0xff) - 1;
                if ((-(stGwinInfo.u32Pitch & uVar9) & uVar9) == 0)
                {
                    CamOsMemset(&stStretchWinInfo,0,0xc);
                    stStretchWinInfo.u16Xpos = 0;
                    stStretchWinInfo.u16Ypos = 0;
                    MVar1 = (MI_U16)pstBuf->u32Width;
                    MVar2 = (MI_U16)pstBuf->u32Height;
                    stStretchWinInfo.u16SrcWidth = pstWinRect->u16Xpos + MVar1;
                    stStretchWinInfo.u16SrcHeight = pstWinRect->u16Ypos + MVar2;
                    stStretchWinInfo.u16DstWidth = pstWinRect->u16Xpos + pstWinRect->u16Width;
                    stStretchWinInfo.u16DstHeight = pstWinRect->u16Ypos + pstWinRect->u16Height;
                    if ((MVar1 == pstWinRect->u16Width) && (MVar2 == pstWinRect->u16Height))
                    {
                        stStretchWinInfo.u16DstWidth = (MI_U16)u32ScreenWidth;
                        stStretchWinInfo.u16SrcWidth = (MI_U16)u32ScreenWidth;
                        stStretchWinInfo.u16DstHeight = (MI_U16)u32ScreenHeight;
                        stStretchWinInfo.u16SrcHeight = (MI_U16)u32ScreenHeight;
                    }
                    _MI_FB_NORMAL_HalSetStretchWin(*(MI_U8 *)&pstDevice[1].hFbModHandle,&stStretchWinInfo);
                    _MI_FB_NORMAL_HalSetGwin(*(MI_U8 *)&pstDevice[1].hFbModHandle, *(MI_U8 *)((int)&pstDevice[1].hFbModHandle + 1),&stGwinInfo);
                    _MI_FB_NORMAL_HalSetCompressionInfo(*(MI_U8 *)&pstDevice[1].hFbModHandle,(((u64)(u32)(iVar14) << 32) | (u32)(iVar11)),pstDevice->imiAddr ,&pstDevice->stCompression);
                    CamOsMemcpy((void *)((int)&pstDevice[1].hFbModHandle + 2),&stStretchWinInfo,0xc);
                    CamOsMemcpy(&pstDevice[1].stDeviceOps.fpEndTransaction,&stGwinInfo,0x28);
                    return 0;
                }
                stGwinInfo.u32Width = stGwinInfo.u32Pitch;
                DBG_ERR(1043, "pitch:%d can\'t align\n", stGwinInfo.u32Width);
            }
            else
                DBG_ERR(1037, "width:%d can\'t align\n", stGwinInfo.u32Width);
        }
        MVar5 = MI_ERR_FB_ILLEGAL_PARAM;
    }
    else
    {
        if ((((pstWinRect->u16Width == pstDevice->stRect.u16Width) || (pstWinRect->u16Height == pstDevice->stRect.u16Height)) || (pstDevice->stVarScreenInfo.u32Xres == pstBuf->u32Width)) || (pstBuf->u32Height == pstDevice->stVarScreenInfo.u32Yres))
        {
            pstWinRect->u16Width = (MI_U16)pstBuf->u32Width;
            pstWinRect->u16Height = (MI_U16)pstBuf->u32Height;
        }
        if (((u32)pstWinRect->u16Width <= pstBuf->u32Width) && ((u32)pstWinRect->u16Height <= pstBuf->u32Height))
            goto LAB_60005fc8;
        DBG_ERR(994, "This GOP not support scale up\n");
    LAB_p1:
        MVar5 = MI_ERR_FB_NOT_SUPPORT;
    }
    return MVar5;
}

static MI_S32 _MI_FB_NORMAL_UiSetColorKey(MI_FB_IMPL_Device_t *pstDevice, const MI_FB_ColorKey_t *pstClrKey)
{
    MI_FB_NORMAL_PathDevice_t *pstNormalPathDevice = MI_FB_NORMAL_DEVICE(pstDevice);

    return _MI_FB_NORMAL_HalSetColorKey(pstNormalPathDevice->u8GopIdx, pstClrKey);
}

static MI_S32 _MI_FB_NORMAL_UiSetCmap(MI_FB_IMPL_Device_t *pstDevice, const MI_FB_Cmap_t *pstCmap)
{
    MI_S32 MVar1;
    MI_U32 u32Index;
    MI_U16 u16Transp;
    MI_U16 *pMVar2;
    MI_U16 *pMVar3;
    MI_U16 *pMVar4;
    MI_U16 *pMVar5;
    MI_U16 *pMVar6;

    u16Transp = 0;
    u32Index = pstCmap->u32Start;
    pMVar2 = pstCmap->pu16Transp;
    pMVar4 = pstCmap->pu16Red;
    pMVar5 = pstCmap->pu16Green;
    pMVar6 = pstCmap->pu16Blue;
    do
    {
        if (pstCmap->u32Len <= u32Index)
            return 0;
        pMVar3 = pMVar2;
        if (pMVar2 != NULL)
        {
            pMVar3 = pMVar2 + 1;
            u16Transp = *pMVar2;
        }
        MVar1 = _MI_FB_NORMAL_HalSetPalette(*(MI_U8 *)&pstDevice[1].hFbModHandle,pstDevice,u32Index,u16Transp,*pMVar4, *pMVar5,*pMVar6);
        u32Index = u32Index + 1;
        pMVar2 = pMVar3;
        pMVar4 = pMVar4 + 1;
        pMVar5 = pMVar5 + 1;
        pMVar6 = pMVar6 + 1;
    } while (MVar1 == 0);
    DBG_ERR(1107, "[gopidx:%d] set cmap failed\n", (u32)*(u8 *)&pstDevice[1].hFbModHandle);
    return MVar1;
}

static MI_S32 _MI_FB_NORMAL_UiSetShow(MI_FB_IMPL_Device_t *pstDevice, MI_BOOL bShow)
{
    static const u8 CSWTCH_77[] = {5, 3, 4};
    u8 uVar1;
    MS_BOOL MVar2;
    MI_S32 MVar3;
    u32 uVar4;

    uVar4 = *(u8 *)&pstDevice[1].hFbModHandle & 7;
    if (uVar4 < 3)
    {
        uVar1 = *(u8 *)((int)&CSWTCH_77 + uVar4);
    }
    else
        uVar1 = 9;
    if ((g_stMhalChipOps.fpIsSupportIfcd != NULL) && (MVar2 = (*g_stMhalChipOps.fpIsSupportIfcd)((MHAL_RGN_TargetType_e)uVar1), MVar2 != 0))
        _MI_FB_NORMAL_HalSetCompressionInfoOnOff(*(MI_U8 *)&pstDevice[1].hFbModHandle,pstDevice->stCompression.bEnable);
    MVar3 = _MI_FB_NORMAL_HalSetGwinOnOff(*(MI_U8 *)&pstDevice[1].hFbModHandle, *(MI_U8 *)((int)&pstDevice[1].hFbModHandle + 1),bShow);
    return MVar3;
}

static MI_S32 _MI_FB_NORMAL_UiGetScreenSize(MI_FB_IMPL_Device_t *pstDevice, MI_U32 *pu32ScreenWidth, MI_U32 *pu32ScreenHeight)
{
    MI_FB_NORMAL_PathDevice_t *pstNormalPathDevice = MI_FB_NORMAL_DEVICE(pstDevice);

    return _MI_FB_NORMAL_GetScreenWinSize(pstNormalPathDevice->u8GopIdx, pu32ScreenWidth, pu32ScreenHeight);
}

static MI_S32 _MI_FB_NORMAL_UiDumpInfo(MI_FB_IMPL_Device_t *pstDevice, MI_SYS_DEBUG_HANDLE_t handle)
{
    MI_S32 (*p_Var1)(struct MI_SYS_DEBUG_HANDLE_s,  char *, ...);
    void *pvVar2;
    u32 uVar3;

    pvVar2 = handle.file;
    handle.OnPrintOut(handle, "Gop ID=%d\n", (u32)*(u8 *)&pstDevice[1].hFbModHandle);
    handle.OnPrintOut(handle, "Gwin ID=%d\n", (u32)*(u8 *)((int)&pstDevice[1].hFbModHandle + 1));
    uVar3 = (u32)*(u16 *)((int)&pstDevice[1].stDeviceOps.fpConfig + 2);
    handle.OnPrintOut(handle, "StretchWindow Info ==>    Pos=[%d, %d]    Src=[%d, %d]    Dst=[%d, %d]\n", (u32)*(u16 *)((int)&pstDevice[1].hFbModHandle + 2), (u32)*(u16 *)&pstDevice[1].stDeviceOps.fpConfig,uVar3, (u32)*(u16 *)&pstDevice[1].stDeviceOps.fpInit,uVar3, (u32)*(u16 *)&pstDevice[1].stDeviceOps.fpDeinit);
    handle.OnPrintOut(handle, "Gwin Info ==>    Pos=[%d, %d]    Size=[%d, %d]    colorFmt=%d    pitch=%d    phyAddr:0x%llx\n", pstDevice[1].stDeviceOps.fpEndTransaction,pstDevice[1].stDeviceOps.fpTryReserveMem, pstDevice[1].stDeviceOps.fpSetWindow,pstDevice[1].stDeviceOps.fpSetAlpha, pstDevice[1].stDeviceOps.fpGetScreenSize,pstDevice[1].stDeviceOps.fpSetColorKey, *(MI_U64 *)((char *)pstDevice + 0x210));
    handle.OnPrintOut(handle, "Current timing=[%d, %d]\n",pstDevice->u32ScreenWidth, pstDevice->u32ScreenHeight);
    return 0;
}

static void _MI_FB_NORMAL_UiEndTransaction(MI_FB_IMPL_Device_t *pstDevice)
{
    int iVar1;
    void *p0;
    int iVar2;
    u32 p1;
    u64 uVar3;
    u64 uVar4;
    MI_FB_NORMAL_HandleDispIsr_t *pstHandleDispIsr;
    void *pDevCtx;

    pstHandleDispIsr = NULL;
    pDevCtx = NULL;
    DRV_DISP_IF_DeviceGetInstance((u32)(*(u8 *)&pstDevice[1].hFbModHandle >> 3),&pDevCtx);
    if (pDevCtx == NULL)
    {
        DBG_INFO(1175, "[gopidx:%d] Get mhal disp instance failed\n", (u32)*(u8 *)&pstDevice[1].hFbModHandle);
    }
    else
    {
        CamOsRwsemDownRead(&g_stTimingSyncInfo.stCtxRwSem);
        _MI_FB_NORMAL_GetDispIsrHandler(*(MI_U8 *)&pstDevice[1].hFbModHandle,&pstHandleDispIsr);
        if (pstHandleDispIsr != NULL)
        {
            p1 = 100;
            iVar1 = CamOsAtomicRead(&pstHandleDispIsr->stIsrCnt);
            uVar3 = CamOsGetTimeInMs();
            p0 = _CamOsConditionTokenAlloc(&pstHandleDispIsr->stWaitIsrTcond);
            do
            {
                iVar2 = CamOsAtomicRead(&pstHandleDispIsr->stIsrCnt);
                if (iVar1 != iVar2)
                    goto LAB_6000634e;
                iVar2 = _CamOsConditionTokenTimedWait(p0,p1);
                if (iVar2 != 0)
                    break;
                uVar4 = CamOsGetTimeInMs();
                p1 = ((int)uVar3 + 100) - (int)uVar4;
            } while (p1 < 0x65);
            CamOsAtomicRead(&pstHandleDispIsr->stIsrCnt);
        LAB_6000634e:
            _CamOsConditionTokenFree(&pstHandleDispIsr->stWaitIsrTcond,p0);
        }
        CamOsRwsemUpRead(&g_stTimingSyncInfo.stCtxRwSem);
    }
    return;
}

static void _MI_FB_NORMAL_UiTryReserveMem(MI_FB_IMPL_Device_t *pstDevice, MI_U8 *pu8ReserveMemName)
{
    g_u32ReservedAreaBusyBitMap = g_u32ReservedAreaBusyBitMap & ~(1 << *(s8 *)&pstDevice[1].hFbModHandle);
    if (g_u32ReservedAreaBusyBitMap == 0)
    {
        g_mi_sys_internal_apis.mi_sys_FreeMMAPReservedArea(pu8ReserveMemName);
        g_u32ReservedAreaBusyBitMap = g_u32ReservedAreaBusyBitMap | 0x80000000;
    }
}

static MI_S32 _MI_FB_NORMAL_SetTimingSyncOnOff(MI_FB_IMPL_Device_t *pstDevice, MI_BOOL bOn)
{
    MI_FB_NORMAL_HandleDispIsr_t *pstHandleDispIsr;

    pstHandleDispIsr = NULL;
    CamOsRwsemDownRead(&g_stTimingSyncInfo.stCtxRwSem);
    _MI_FB_NORMAL_GetDispIsrHandler(*(MI_U8 *)&pstDevice[1].hFbModHandle,&pstHandleDispIsr);
    if (pstHandleDispIsr != NULL)
    {
        CamOsTsemDown(&pstHandleDispIsr->stSyncTimingSem);
        pstHandleDispIsr->bSyncDispTiming = bOn;
        CamOsTsemUp(&pstHandleDispIsr->stSyncTimingSem);
    }
    CamOsRwsemUpRead(&g_stTimingSyncInfo.stCtxRwSem);
    return 0;
}

static MI_S32 _MI_FB_NORMAL_SetCompressionInfo(MI_FB_IMPL_Device_t *pstDevice, const MI_FB_Compression_t *pstCompression)
{
    MI_S32 MVar1;

    MVar1 = -0x5ff5dffd;
    if (pstCompression->eColorFmt >= E_MI_FB_COLOR_FMT_INVALID)
        return MVar1;
    return 0;
}

static MI_S32 _MI_FB_NORMAL_Resume(MI_FB_IMPL_Device_t *pstDevice)
{
    void *pvVar1;
    MHAL_RGN_InternalApis_t *pMVar2;

    pvVar1 = _MI_FB_NORMAL_GetGopInstance(*(MI_U8 *)&pstDevice[1].hFbModHandle);
    if (pvVar1 != NULL)
    {
        pMVar2 = MHAL_RGN_GetInternalApis();
        (*pMVar2->fpResume)(pvVar1);
        pMVar2 = MHAL_RGN_GetInternalApis();
        (*pMVar2->fpProcess)(pvVar1);
    }
    return 0;
}

static MI_S32 _MI_FB_NORMAL_UiInit(MI_FB_IMPL_Device_t *pstDevice)
{
    MI_S32 MVar1;

    MVar1 = _MI_FB_NORMAL_SyncDispTimingConfig((MI_FB_NORMAL_PathDevice_t *)pstDevice);
    if (MVar1 != 0)
    {
        DBG_ERR(1253, "sync disp timing config failed\n");
    }
    else
    {
        _MI_FB_NORMAL_HalSetOutputColorSpace(*(MI_U8 *)&pstDevice[1].hFbModHandle,pstDevice->eOutputColorSpace);
        if (pstDevice->pstHwCursor != NULL)
            _MI_FB_NORMAL_HalSetOutputColorSpace(*(MI_U8 *)&pstDevice->pstHwCursor[1].stHwCursorOps.fpConfig, pstDevice->eOutputColorSpace);
        _MI_FB_NORMAL_HalSetColorKey(*(MI_U8 *)&pstDevice[1].hFbModHandle,&pstDevice->stClrKey);
        _MI_FB_NORMAL_UiSetAlpha(pstDevice,&pstDevice->stAlpha);
    }
    return MVar1;
}

static MI_S32 _MI_FB_NORMAL_UiDeinit(MI_FB_IMPL_Device_t *pstDevice)
{
    MI_U8 MVar1;
    MI_FB_NORMAL_HandleDispIsr_t *pstHandleDispIsr;

    pstHandleDispIsr = NULL;
    _MI_FB_NORMAL_UiSetShow(pstDevice,0);
    _MI_FB_NORMAL_UiEndTransaction(pstDevice);
    _MI_FB_NORMAL_ClearIfcdInstance(*(MI_U8 *)&pstDevice[1].hFbModHandle);
    _MI_FB_NORMAL_ClearGopInstance(*(MI_U8 *)&pstDevice[1].hFbModHandle);
    CamOsRwsemDownWrite(&g_stTimingSyncInfo.stCtxRwSem);
    _MI_FB_NORMAL_GetDispIsrHandler(*(MI_U8 *)&pstDevice[1].hFbModHandle,&pstHandleDispIsr);
    if ((pstHandleDispIsr != NULL) && (MVar1 = pstHandleDispIsr->u8RefCnt + 0xff, pstHandleDispIsr->u8RefCnt = MVar1, MVar1 == 0))
    {
        CamOsThreadStop(pstHandleDispIsr->SyncDispTimingThread);
        CamOsIrqFree(pstHandleDispIsr->u32IsrNum,pstHandleDispIsr);
        CAM_OS_LIST_DEL(&pstHandleDispIsr->HandleNode);
        CamOsMemRelease(pstHandleDispIsr);
    }
    CamOsRwsemUpWrite(&g_stTimingSyncInfo.stCtxRwSem);
    return 0;
}

static MI_S32 _MI_FB_NORMAL_CursorSetShow(MI_FB_IMPL_HwCursor_t *pstHwCursor, const MI_BOOL bShow)
{
    MI_S32 MVar1;

    MVar1 = _MI_FB_NORMAL_HalSetGwinOnOff(*(MI_U8 *)&pstHwCursor[1].stHwCursorOps.fpConfig, *(MI_U8 *)((int)&pstHwCursor[1].stHwCursorOps.fpConfig + 1),bShow);
    return MVar1;
}

static MI_S32 _MI_FB_NORMAL_CursorSetAlpha(MI_FB_IMPL_HwCursor_t *pstHwCursor, const MI_FB_GlobalAlpha_t *pstAlpha)
{
    u8 u8GopIdx;
    MI_U8 u8GwinId;
    MI_S32 MVar1;

    u8GopIdx = *(u8 *)&pstHwCursor[1].stHwCursorOps.fpConfig;
    u8GwinId = *(MI_U8 *)((int)&pstHwCursor[1].stHwCursorOps.fpConfig + 1);
    if ((u8GopIdx & 7) == 1)
    {
        MVar1 = _MI_FB_NORMAL_HalSetAlphaForUi(u8GopIdx,u8GwinId,pstHwCursor->ePixelFmt,pstAlpha);
        return MVar1;
    }
    MVar1 = _MI_FB_NORMAL_HalSetAlphaForCur(u8GopIdx,u8GwinId,pstHwCursor->ePixelFmt,pstAlpha);
    return MVar1;
}

static MI_S32 _MI_FB_NORMAL_CursorSetColorKey(MI_FB_IMPL_HwCursor_t *pstHwCursor, const MI_FB_ColorKey_t *pstClrKey)
{
    MI_S32 MVar1;

    MVar1 = _MI_FB_NORMAL_HalSetColorKey(*(MI_U8 *)&pstHwCursor[1].stHwCursorOps.fpConfig,pstClrKey);
    return MVar1;
}

static MI_S32 _MI_FB_NORMAL_CursorSetWindow(MI_FB_IMPL_Device_t *pstDevice, const MI_U8 u8BufIdx, const MI_U32 u32Xpos, const MI_U32 u32Ypos, const MI_FB_IMPL_Buf_t *pstBuf)
{
    MI_S32 MVar2;
    MI_FB_IMPL_HwCursor_t *pMVar3;
    MI_U32 u32ScreenWidth;
    MI_U32 u32ScreenHeight;
    MI_FB_NORMAL_StretchWinInfo_t stStretchWinInfo;
    MI_FB_NORMAL_GwinInfo_t stGwinInfo;

    pMVar3 = pstDevice->pstHwCursor;
    u32ScreenWidth = 0;
    u32ScreenHeight = 0;
    if (pMVar3 == NULL)
        MI_SYS_Proc_BugOn(0x535);
    if ((pstBuf->u32Width < 0x81) && (pstBuf->u32Height < 0x81))
    {
        if ((pstBuf->u32HotSpotX <= pstBuf->u32Width) && (pstBuf->u32HotSpotY <= pstBuf->u32Height))
        {
            MVar2 = _MI_FB_NORMAL_GetScreenWinSize(*(MI_U8 *)&pMVar3[1].stHwCursorOps.fpConfig,&u32ScreenWidth, &u32ScreenHeight);
            if (MVar2 != 0)
            {
                DBG_INFO(1349, "[gopidx:%d] get screen win size failed\n", (u32)*(u8 *)&pMVar3[1].stHwCursorOps.fpConfig);
                u32ScreenWidth = pstDevice->u32ScreenWidth;
                u32ScreenHeight = pstDevice->u32ScreenHeight;
            }
            if ((u32ScreenWidth != 0) && (u32ScreenHeight != 0))
            {
                CamOsMemset(&stGwinInfo,0,0x28);
                _MI_FB_NORMAL_CalGwinSize(u32ScreenWidth,u32ScreenHeight,pMVar3->phyHwCursorAddr[u8BufIdx],u32Xpos,u32Ypos, pstBuf,&stGwinInfo);
                CamOsMemset(&stStretchWinInfo,0,0xc);
                stStretchWinInfo.u16SrcHeight = (MI_U16)u32ScreenHeight;
                stStretchWinInfo.u16DstHeight = (MI_U16)u32ScreenHeight;
                stStretchWinInfo.u16SrcWidth = (MI_U16)u32ScreenWidth;
                stStretchWinInfo.u16DstWidth = (MI_U16)u32ScreenWidth;
                stStretchWinInfo.u16Xpos = 0;
                stStretchWinInfo.u16Ypos = 0;
                _MI_FB_NORMAL_HalSetStretchWin(*(MI_U8 *)&pMVar3[1].stHwCursorOps.fpConfig,&stStretchWinInfo);
                _MI_FB_NORMAL_HalSetGwin(*(MI_U8 *)&pMVar3[1].stHwCursorOps.fpConfig, *(MI_U8 *)((int)&pMVar3[1].stHwCursorOps.fpConfig + 1),&stGwinInfo);
                CamOsMemcpy((void *)((int)&pMVar3[1].stHwCursorOps.fpConfig + 2),&stStretchWinInfo,0xc);
                CamOsMemcpy(&pMVar3[1].stHwCursorOps.fpSetAlpha,&stGwinInfo,0x28);
                return 0;
            }
            DBG_ERR(1355, "[gopidx:%d] screen win size is [%d, %d]\n", (u32)*(u8 *)&pMVar3[1].stHwCursorOps.fpConfig, u32ScreenWidth, u32ScreenHeight);
            return MI_ERR_FB_BUSY;
        }
        DBG_ERR(1343, "Hotspot larger than cursor icon size\n");
    }
    else
        DBG_ERR(1338, "Cursor icon width/height larger than %d\n", 0x80);
    return MI_ERR_FB_ILLEGAL_PARAM;
}

static MI_S32 _MI_FB_NORMAL_CursorDumpInfo(MI_FB_IMPL_HwCursor_t *pstHwCursor, MI_SYS_DEBUG_HANDLE_t handle)
{
    MI_S32 (*p_Var1)(struct MI_SYS_DEBUG_HANDLE_s,  char *, ...);
    void *pvVar2;
    u32 uVar3;
    u32 uVar4;

    pvVar2 = handle.file;
    handle.OnPrintOut(handle, "Gop ID=%d\n", (u32)*(u8 *)&pstHwCursor[1].stHwCursorOps.fpConfig);
    handle.OnPrintOut(handle, "Gwin ID=%d\n", (u32)*(u8 *)((int)&pstHwCursor[1].stHwCursorOps.fpConfig + 1));
    uVar3 = (u32)*(u16 *)((int)&pstHwCursor[1].stHwCursorOps.fpInit + 2);
    handle.OnPrintOut(handle, "StretchWindow Info ==>    Pos=[%d, %d]    Src=[%d, %d]    Dst=[%d, %d]\n", (u32)*(u16 *)((int)&pstHwCursor[1].stHwCursorOps.fpConfig + 2), (u32)*(u16 *)&pstHwCursor[1].stHwCursorOps.fpInit,uVar3, (u32)*(u16 *)&pstHwCursor[1].stHwCursorOps.fpDeinit,uVar3, (u32)*(u16 *)&pstHwCursor[1].stHwCursorOps.fpSetWindow);
    *(u16 *)((char *)&uVar4 + 0) = pstHwCursor[1].u16IconWidth;
    *(u16 *)((char *)&uVar4 + 2) = pstHwCursor[1].u16IconHeight;
    handle.OnPrintOut(handle, "Gwin Info ==>    Pos=[%d, %d]    Size=[%d, %d]    colorFmt=%d    pitch=%d    phyAddr:0x%llx\n", pstHwCursor[1].stHwCursorOps.fpSetAlpha,pstHwCursor[1].stHwCursorOps.fpSetColorKey, pstHwCursor[1].stHwCursorOps.fpSetCmap,pstHwCursor[1].stHwCursorOps.fpSetShow,uVar4, pstHwCursor[1].stHwCursorOps.fpDumpPathInfo, *(MI_U64 *)((char *)pstHwCursor + 0x90));
    return 0;
}

static MI_S32 _MI_FB_NORMAL_CursorResume(MI_FB_IMPL_HwCursor_t *pstHwCursor)
{
    void *pvVar1;
    MHAL_RGN_InternalApis_t *pMVar2;

    pvVar1 = _MI_FB_NORMAL_GetGopInstance(*(MI_U8 *)&pstHwCursor[1].stHwCursorOps.fpConfig);
    if (pvVar1 != NULL)
    {
        pMVar2 = MHAL_RGN_GetInternalApis();
        (*pMVar2->fpResume)(pvVar1);
    }
    return 0;
}

static MI_S32 _MI_FB_NORMAL_CursorInit(MI_FB_IMPL_Device_t *pstDevice)
{
    int iVar1;
    MI_FB_IMPL_HwCursor_t *pstHwCursor;
    MI_FB_IMPL_Buf_t stBuf;

    pstHwCursor = pstDevice->pstHwCursor;
    if (pstHwCursor == NULL)
        MI_SYS_Proc_BugOn(0x58a);
    _MI_FB_NORMAL_HalSetColorKey(*(MI_U8 *)&pstHwCursor[1].stHwCursorOps.fpConfig,&pstHwCursor->stClrKey);
    _MI_FB_NORMAL_CursorSetAlpha(pstHwCursor,&pstHwCursor->stAlpha);
    CamOsMemset(&stBuf,0,0x18);
    stBuf.u32Height = (MI_U32)pstHwCursor->u16IconHeight;
    stBuf.u32Width = (MI_U32)pstHwCursor->u16IconWidth;
    stBuf.eColorFmt = pstHwCursor->ePixelFmt;
    switch (stBuf.eColorFmt)
    {
        case E_MI_FB_COLOR_FMT_RGB565:
        case E_MI_FB_COLOR_FMT_ARGB4444:
        case E_MI_FB_COLOR_FMT_ARGB1555:
        case E_MI_FB_COLOR_FMT_YUV422:
            iVar1 = 2;
            break;
        default:
            iVar1 = 0xffff;
            break;
        case E_MI_FB_COLOR_FMT_I8:
            iVar1 = 1;
            break;
        case E_MI_FB_COLOR_FMT_ARGB8888:
            iVar1 = 4;
    }
    stBuf.u32Stride = iVar1 * stBuf.u32Width;
    stBuf.u32HotSpotX = (MI_U32)pstHwCursor->u16HotSpotX;
    stBuf.u32HotSpotY = (MI_U32)pstHwCursor->u16HotSpotY;
    _MI_FB_NORMAL_CursorSetWindow(pstDevice,0,(u32)pstHwCursor->u16PositionX,(u32)pstHwCursor->u16PositionY,&stBuf);
    return 0;
}

static MI_S32 _MI_FB_NORMAL_CursorDeinit(MI_FB_IMPL_HwCursor_t *pstHwCursor)
{
    _MI_FB_NORMAL_HalSetGwinOnOff(*(MI_U8 *)&pstHwCursor[1].stHwCursorOps.fpConfig, *(MI_U8 *)((int)&pstHwCursor[1].stHwCursorOps.fpConfig + 1),0);
    _MI_FB_NORMAL_ClearGopInstance(*(MI_U8 *)&pstHwCursor[1].stHwCursorOps.fpConfig);
    return 0;
}

static MI_S32 _MI_FB_NORMAL_GetDeviceOps(MI_FB_IMPL_DeviceOps_t *pstDeviceOps)
{
    pstDeviceOps->fpConfig = _MI_FB_NORMAL_ConfigDevice;
    pstDeviceOps->fpInit = _MI_FB_NORMAL_UiInit;
    pstDeviceOps->fpDeinit = _MI_FB_NORMAL_UiDeinit;
    pstDeviceOps->fpEndTransaction = _MI_FB_NORMAL_UiEndTransaction;
    pstDeviceOps->fpTryReserveMem = _MI_FB_NORMAL_UiTryReserveMem;
    pstDeviceOps->fpSetWindow = _MI_FB_NORMAL_UiSetWindow;
    pstDeviceOps->fpSetCmap = _MI_FB_NORMAL_UiSetCmap;
    pstDeviceOps->fpSetShow = _MI_FB_NORMAL_UiSetShow;
    pstDeviceOps->fpSetAlpha = _MI_FB_NORMAL_UiSetAlpha;
    pstDeviceOps->fpSetColorKey = _MI_FB_NORMAL_UiSetColorKey;
    pstDeviceOps->fpGetScreenSize = _MI_FB_NORMAL_UiGetScreenSize;
    pstDeviceOps->fpDumpPathInfo = _MI_FB_NORMAL_UiDumpInfo;
    pstDeviceOps->fpSetTimingSyncOnOff = _MI_FB_NORMAL_SetTimingSyncOnOff;
    pstDeviceOps->fpSetCompressionInfo = _MI_FB_NORMAL_SetCompressionInfo;
    pstDeviceOps->fpResume = _MI_FB_NORMAL_Resume;
    return 0;
}

static MI_S32 _MI_FB_NORMAL_GetHwCursorOps(MI_FB_IMPL_HwCursorOps_t *pstHwCursorOps)
{
    pstHwCursorOps->fpConfig = _MI_FB_NORMAL_ConfigCursor;
    pstHwCursorOps->fpInit = _MI_FB_NORMAL_CursorInit;
    pstHwCursorOps->fpDeinit = _MI_FB_NORMAL_CursorDeinit;
    pstHwCursorOps->fpSetWindow = _MI_FB_NORMAL_CursorSetWindow;
    pstHwCursorOps->fpSetShow = _MI_FB_NORMAL_CursorSetShow;
    pstHwCursorOps->fpSetAlpha = _MI_FB_NORMAL_CursorSetAlpha;
    pstHwCursorOps->fpSetColorKey = _MI_FB_NORMAL_CursorSetColorKey;
    pstHwCursorOps->fpDumpPathInfo = _MI_FB_NORMAL_CursorDumpInfo;
    pstHwCursorOps->fpResume = _MI_FB_NORMAL_CursorResume;
    return 0;
}

MI_FB_IMPL_Device_t *MI_FB_NORMAL_CreateDevice(MI_BOOL bSupportCursor)
{
    MI_FB_IMPL_Device_t *p0;
    MHAL_RGN_InternalApis_t *pMVar1;
    MI_FB_IMPL_HwCursor_t *pstHwCursorOps;

    p0 = CamOsMemAlloc(0x220);
    if (p0 != NULL)
    {
        if (g_stTimingSyncInfo.u32DevCnt == 0)
        {
            pMVar1 = MHAL_RGN_GetInternalApis();
            (*pMVar1->fpGetChipCapOps)(&g_stMhalChipOps);
            CamOsRwsemInit(&g_stTimingSyncInfo.stCtxRwSem);
            CAM_OS_INIT_LIST_HEAD(&g_stTimingSyncInfo.HandleDispIsrLink);
        }
        g_stTimingSyncInfo.u32DevCnt = g_stTimingSyncInfo.u32DevCnt + 1;
        CamOsMemset(p0,0,0x220);
        _MI_FB_NORMAL_GetDeviceOps(&p0->stDeviceOps);
        if (bSupportCursor != 0)
        {
            pstHwCursorOps = CamOsMemAlloc(0xa0);
            if (pstHwCursorOps == NULL)
            {
                CamOsMemRelease(p0);
                p0 = NULL;
            }
            else
            {
                _MI_FB_NORMAL_GetHwCursorOps(&pstHwCursorOps->stHwCursorOps);
                p0->pstHwCursor = pstHwCursorOps;
            }
        }
    }
    return p0;
}

MI_S32 MI_FB_NORMAL_DestroyDevice(MI_FB_IMPL_Device_t *pstDevice)
{
    if (pstDevice->pstHwCursor != NULL)
        CamOsMemRelease(pstDevice->pstHwCursor);
    g_stTimingSyncInfo.u32DevCnt = g_stTimingSyncInfo.u32DevCnt - 1;
    if (g_stTimingSyncInfo.u32DevCnt == 0)
        CamOsRwsemDeinit(&g_stTimingSyncInfo.stCtxRwSem);
    CamOsMemRelease(pstDevice);
    return 0;
}
