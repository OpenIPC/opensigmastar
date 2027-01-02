#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"
#include "mi_disp_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "disp/mi_disp_impl_datatype.h"
#include "iford/hal_disp_chip.h"
#include "hal_disp_st.h"
#include "hal_disp_irq.h"
#include "iford/hal_disp_color.h"
#include "iford/hal_disp.h"
#include "iford/hal_disp_picture.h"
#include "disp_debug.h"
#include "drv_disp_ctx.h"
#include "hal_disp_if.h"
#include "drv_disp_irq.h"
#include "drv_disp_if.h"

#define DISP_DBG_LEVEL_CTX          0x00000008
#define HAL_DISP_DEVICE_MAX    1
#define DRV_DISP_CTX_CONTAIN_MAX 1
#define HAL_DISP_VIDLAYER_MAX  1
#define HAL_DISP_INPUTPORT_MAX 1
#define HAL_DISP_DMA_MAX       0




DRV_DISP_CTX_Contain_t g_stDispCtxContainTbl[1];


MI_U8 g_bDispCtxInit;


DRV_DISP_CTX_Config_t *g_pastCurDispDevCtx[1];


DRV_DISP_CTX_Config_t *g_pastCurVidLayerCtx[1];


DRV_DISP_CTX_Config_t *g_pastCurInputPortCtx[1];


DRV_DISP_CTX_Config_t *g_pastCurDmaCtx[0];

MI_U32 DRV_DISP_CTX_GetDeviceContainIdx(MI_U32 u32DevId)
{
    return 0;
}

static MI_U8 _DRV_DISP_CTX_BindInputPortWidthVidLayer(DRV_DISP_CTX_Config_t *pstVidLayerCtx, MI_U16 u16InputPortCtxId, MI_U16 u16InputPortId)
{
    MI_U8 MVar1;
    DRV_DISP_CTX_InputPortContain_t *pDVar2;
    DRV_DISP_CTX_VideoLayerContain_t *pDVar3;

    if (((pstVidLayerCtx->enCtxType == E_DRV_DISP_CTX_TYPE_VIDLAYER) && (u16InputPortCtxId != 1)) && (u16InputPortId == 0))
    {
        pDVar3 = pstVidLayerCtx->pstCtxContain->pstVidLayerContain[pstVidLayerCtx->u32ContainIdx];
        pDVar2 = pstVidLayerCtx->pstCtxContain->pstInputPortContain[u16InputPortCtxId];
        pDVar3->pstInputPortContain[0] = pDVar2;
        pDVar2->pstVidLayerContain = pDVar3;
        MVar1 = 1;
    }
    else
        MVar1 = 0;
    return MVar1;
}

static MI_U8 _DRV_DISP_CTX_UnBindInputPortWidthVidLayer(DRV_DISP_CTX_Config_t *pstInputPortCtx)
{
    MI_U8 bRet = 1;
    DRV_DISP_CTX_VideoLayerContain_t *pstVidLayerContain;
    DRV_DISP_CTX_InputPortContain_t *pstInputPortContain;

    if (pstInputPortCtx->enCtxType == E_DRV_DISP_CTX_TYPE_INPUTPORT)
    {
        pstInputPortContain = pstInputPortCtx->pstCtxContain->pstInputPortContain[pstInputPortCtx->u32ContainIdx];
        pstVidLayerContain = pstInputPortContain->pstVidLayerContain;
        pstVidLayerContain->pstInputPortContain[pstInputPortContain->u32PortId] = NULL;
        pstInputPortCtx->pstCtxContain->pstInputPortContain[pstInputPortCtx->u32ContainIdx]->pstVidLayerContain = NULL;
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

static MI_U8 _DRV_DISP_CTX_InitDeviceContain(void)
{
    MI_BOOL bVar1;

    g_stDispCtxContainTbl[0].bDevContainUsed[0] = 0;
    g_stDispCtxContainTbl[0].pstDevContain[0] = CamOsMemAlloc(0x398);
    bVar1 = g_stDispCtxContainTbl[0].pstDevContain[0] != NULL;
    if (bVar1)
        CamOsMemset(g_stDispCtxContainTbl[0].pstDevContain[0],0,0x398);
    return bVar1;
}

static void _DRV_DISP_CTX_DeInitDeviceContain(void)
{
    if (g_stDispCtxContainTbl[0].pstDevContain[0] != NULL)
    {
        CamOsMemRelease(g_stDispCtxContainTbl[0].pstDevContain[0]);
        g_stDispCtxContainTbl[0].pstDevContain[0] = NULL;
        g_stDispCtxContainTbl[0].bDevContainUsed[0] = 0;
    }
}

static MI_U8 _DRV_DISP_CTX_InitVidLayerContain(void)
{
    MI_BOOL bVar1;

    g_stDispCtxContainTbl[0].bVidLayerContainUsed[0] = 0;
    g_stDispCtxContainTbl[0].pstVidLayerContain[0] = CamOsMemAlloc(0x58);
    bVar1 = g_stDispCtxContainTbl[0].pstVidLayerContain[0] != NULL;
    if (bVar1)
        CamOsMemset(g_stDispCtxContainTbl[0].pstVidLayerContain[0],0,0x58);
    return bVar1;
}

static void _DRV_DISP_CTX_DeInitVidLayerContain(void)
{
    if (g_stDispCtxContainTbl[0].pstVidLayerContain[0] != NULL)
    {
        CamOsMemRelease(g_stDispCtxContainTbl[0].pstVidLayerContain[0]);
        g_stDispCtxContainTbl[0].pstVidLayerContain[0] = NULL;
        g_stDispCtxContainTbl[0].bVidLayerContainUsed[0] = 0;
    }
}

static MI_U8 _DRV_DISP_CTX_InitInputPortContain(void)
{
    MI_BOOL bVar1;

    g_stDispCtxContainTbl[0].bInputPortContainUsed[0] = 0;
    g_stDispCtxContainTbl[0].pstInputPortContain[0] = CamOsMemAlloc(0xb8);
    bVar1 = g_stDispCtxContainTbl[0].pstInputPortContain[0] != NULL;
    if (bVar1)
        CamOsMemset(g_stDispCtxContainTbl[0].pstInputPortContain[0],0,0xb8);
    return bVar1;
}

static void _DRV_DISP_CTX_DeInitInputPortContain(void)
{
    if (g_stDispCtxContainTbl[0].pstInputPortContain[0] != NULL)
    {
        CamOsMemRelease(g_stDispCtxContainTbl[0].pstInputPortContain[0]);
        g_stDispCtxContainTbl[0].pstInputPortContain[0] = NULL;
        g_stDispCtxContainTbl[0].bInputPortContainUsed[0] = 0;
    }
}

static MI_U8 _DRV_DISP_CTX_InitDmaContain(void)
{
    return 1;
}

static MI_U8 _DRV_DISP_CTX_InitHalHwContain(void)
{
    HAL_DISP_HwContain_t *p0;

    p0 = CamOsMemAlloc(0xc);
    g_stDispCtxContainTbl[0].pstHalHwContain = p0;
    CamOsMemset(p0,0,0xc);
    return p0 != NULL;
}

static void _DRV_DISP_CTX_DeInitHalHwContain(void)
{
    if (g_stDispCtxContainTbl[0].pstHalHwContain != NULL)
    {
        CamOsMemRelease(g_stDispCtxContainTbl[0].pstHalHwContain);
        g_stDispCtxContainTbl[0].pstHalHwContain = NULL;
    }
}

static MI_U8 _DRV_DISP_CTX_AllocDevContain(DRV_DISP_CTX_AllocConfig_t *pstAllocCfg, DRV_DISP_CTX_Config_t **pCtx)
{
    MI_U16 i, j, u16EmptyIdx, u16DevContainId;
    MI_U8 bRet = 1;
    DRV_DISP_CTX_Config_t *pstDispCtx = NULL;

    u16EmptyIdx = DRV_DISP_CTX_CONTAIN_MAX;
    u16DevContainId = 0;
    for (i = 0; i < DRV_DISP_CTX_CONTAIN_MAX; i++)
    {
        for (j = 0; j < HAL_DISP_DEVICE_MAX; j++)
        {
            if (g_stDispCtxContainTbl[i].bDevContainUsed[j] == 0)
            {
                u16EmptyIdx = i;
                u16DevContainId = j;
                break;
            }
        }
    }
    if (u16EmptyIdx < DRV_DISP_CTX_CONTAIN_MAX)
    {
        pstDispCtx = CamOsMemAlloc(sizeof(DRV_DISP_CTX_Config_t));
        if (pstDispCtx)
        {
            CamOsMemset(pstDispCtx, 0, sizeof(DRV_DISP_CTX_Config_t));
            pstDispCtx->enCtxType = E_DRV_DISP_CTX_TYPE_DEVICE;
            pstDispCtx->u32CtxIdx = u16EmptyIdx;
            pstDispCtx->u32ContainIdx = u16DevContainId;
            pstDispCtx->pstCtxContain = &g_stDispCtxContainTbl[u16EmptyIdx];
            CamOsMemset(pstDispCtx->pstCtxContain->pstDevContain[u16DevContainId], 0,
                        sizeof(DRV_DISP_CTX_DeviceContain_t));
            pstDispCtx->pstCtxContain->bDevContainUsed[u16DevContainId] = 1;
            pstDispCtx->pstCtxContain->pstDevContain[u16DevContainId]->u32DevId = pstAllocCfg->u32DevId;
            pstDispCtx->pstCtxContain->stMemAllcCfg.alloc = pstAllocCfg->stMemAllcCfg.alloc;
            pstDispCtx->pstCtxContain->stMemAllcCfg.free = pstAllocCfg->stMemAllcCfg.free;
            pstDispCtx->pstCtxContain->pstDevContain[u16DevContainId]->stListHead.next =
                &pstDispCtx->pstCtxContain->pstDevContain[u16DevContainId]->stListTail;
            pstDispCtx->pstCtxContain->pstDevContain[u16DevContainId]->stListTail.prev =
                &pstDispCtx->pstCtxContain->pstDevContain[u16DevContainId]->stListHead;
            *pCtx = pstDispCtx;
        }
        else
        {
            *pCtx = NULL;
            bRet = 0;
        }
    }
    else
    {
        *pCtx = NULL;
        bRet = 0;
    }
    return bRet;
}

static MI_U8 _DRV_DISP_CTX_FreeDevContain(DRV_DISP_CTX_Config_t *pCtx)
{
    MI_BOOL bVar1;

    bVar1 = pCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DEVICE;
    if (bVar1)
    {
        CamOsMemset(pCtx->pstCtxContain->pstDevContain[pCtx->u32ContainIdx],0,0x398);
        pCtx->pstCtxContain->bDevContainUsed[pCtx->u32ContainIdx] = 0;
        CamOsMemRelease(pCtx);
    }
    return bVar1;
}

static MI_U8 _DRV_DISP_CTX_AllocVidLayerContain(DRV_DISP_CTX_AllocConfig_t *pstAllocCfg, DRV_DISP_CTX_Config_t **pCtx)
{
    MI_U16 i, j, u16EmptyIdx, u16VidLayerContainId;
    DRV_DISP_CTX_Config_t *pstDispCtx = NULL;
    MI_U8 bRet = 1;

    u16EmptyIdx = DRV_DISP_CTX_CONTAIN_MAX;
    u16VidLayerContainId = 0;
    for (i = 0; i < DRV_DISP_CTX_CONTAIN_MAX; i++)
    {
        for (j = 0; j < HAL_DISP_VIDLAYER_MAX; j++)
        {
            if (g_stDispCtxContainTbl[i].bVidLayerContainUsed[j] == 0)
            {
                u16EmptyIdx = i;
                u16VidLayerContainId = j;
                break;
            }
        }
    }
    if (u16EmptyIdx < DRV_DISP_CTX_CONTAIN_MAX)
    {
        pstDispCtx = CamOsMemAlloc(sizeof(DRV_DISP_CTX_Config_t));
        if (pstDispCtx)
        {
            CamOsMemset(pstDispCtx, 0, sizeof(DRV_DISP_CTX_Config_t));
            pstDispCtx->enCtxType = E_DRV_DISP_CTX_TYPE_VIDLAYER;
            pstDispCtx->u32CtxIdx = u16EmptyIdx;
            pstDispCtx->u32ContainIdx = u16VidLayerContainId;
            pstDispCtx->pstCtxContain = &g_stDispCtxContainTbl[u16EmptyIdx];
            CamOsMemset(pstDispCtx->pstCtxContain->pstVidLayerContain[u16VidLayerContainId], 0,
                        sizeof(DRV_DISP_CTX_VideoLayerContain_t));
            pstDispCtx->pstCtxContain->bVidLayerContainUsed[u16VidLayerContainId] = 1;
            pstDispCtx->pstCtxContain->pstVidLayerContain[u16VidLayerContainId]->eVidLayerType = pstAllocCfg->u32DevId;
            pstDispCtx->pstCtxContain->pstVidLayerContain[u16VidLayerContainId]->u32BindDevId = HAL_DISP_DEVICE_MAX;
            pstDispCtx->pstCtxContain->pstVidLayerContain[u16VidLayerContainId]->stVidList.entry = pstDispCtx;
            *pCtx = pstDispCtx;
        }
        else
        {
            *pCtx = NULL;
            bRet = 0;
        }
    }
    else
    {
        *pCtx = NULL;
        bRet = 0;
    }
    return bRet;
}

static MI_U8 _DRV_DISP_CTX_FreeVidLayerContain(DRV_DISP_CTX_Config_t *pCtx)
{
    MI_U8 MVar1;
    DRV_DISP_CTX_VideoLayerContain_t *p0;

    if (pCtx->enCtxType == E_DRV_DISP_CTX_TYPE_VIDLAYER)
    {
        p0 = pCtx->pstCtxContain->pstVidLayerContain[pCtx->u32ContainIdx];
        if (p0->pstDevCtx != NULL)
        {
            pCtx->u8bCpuDirectAccess = 1;
            DRV_DISP_IF_VideoLayerUnBind(pCtx,NULL);
            pCtx->u8bCpuDirectAccess = 0;
        }
        CamOsMemset(p0,0,0x58);
        pCtx->pstCtxContain->bVidLayerContainUsed[pCtx->u32ContainIdx] = 0;
        CamOsMemRelease(pCtx);
        MVar1 = 1;
    }
    else
        MVar1 = 0;
    return MVar1;
}

static MI_U8 _DRV_DISP_CTX_AllocInputPortContain(DRV_DISP_CTX_AllocConfig_t *pstAllocCfg, DRV_DISP_CTX_Config_t **pCtx)
{
    MI_U16 i, j, u16EmptyIdx, u16InputPortContainId;
    DRV_DISP_CTX_Config_t *pstDispCtx = NULL;
    MI_U8 bRet = 1;

    u16EmptyIdx = DRV_DISP_CTX_CONTAIN_MAX;
    u16InputPortContainId = 0;
    for (i = 0; i < DRV_DISP_CTX_CONTAIN_MAX; i++)
    {
        for (j = 0; j < HAL_DISP_INPUTPORT_MAX; j++)
        {
            if (g_stDispCtxContainTbl[i].bInputPortContainUsed[j] == 0)
            {
                u16EmptyIdx = i;
                u16InputPortContainId = j;
                break;
            }
        }
    }
    if (u16EmptyIdx < DRV_DISP_CTX_CONTAIN_MAX)
    {
        pstDispCtx = CamOsMemAlloc(sizeof(DRV_DISP_CTX_Config_t));
        if (pstDispCtx)
        {
            CamOsMemset(pstDispCtx, 0, sizeof(DRV_DISP_CTX_Config_t));
            pstDispCtx->enCtxType = E_DRV_DISP_CTX_TYPE_INPUTPORT;
            pstDispCtx->u32CtxIdx = u16EmptyIdx;
            pstDispCtx->u32ContainIdx = u16InputPortContainId;
            pstDispCtx->pstCtxContain = &g_stDispCtxContainTbl[u16EmptyIdx];
            CamOsMemset(pstDispCtx->pstCtxContain->pstInputPortContain[u16InputPortContainId], 0,
                        sizeof(DRV_DISP_CTX_InputPortContain_t));
            if (_DRV_DISP_CTX_BindInputPortWidthVidLayer(pstAllocCfg->pstBindCtx, u16InputPortContainId,
                                                         pstAllocCfg->u32DevId))
            {
                pstDispCtx->pstCtxContain->bInputPortContainUsed[u16InputPortContainId] = 1;
                pstDispCtx->pstCtxContain->pstInputPortContain[u16InputPortContainId]->u32PortId = pstAllocCfg->u32DevId;
                pstDispCtx->pstCtxContain->pstInputPortContain[u16InputPortContainId]->bUsedInputPort = 1;
                *pCtx = pstDispCtx;
            }
            else
            {
                CamOsMemRelease(pstDispCtx);
                *pCtx = NULL;
                bRet = 0;
            }
        }
        else
        {
            *pCtx = NULL;
            bRet = 0;
        }
    }
    else
    {
        *pCtx = NULL;
        bRet = 0;
    }
    return bRet;
}

static MI_U8 _DRV_DISP_CTX_FreeInputPortContain(DRV_DISP_CTX_Config_t *pCtx)
{
    MI_U8 MVar1;
    DRV_DISP_CTX_InputPortContain_t *p0;

    if (pCtx->enCtxType == E_DRV_DISP_CTX_TYPE_INPUTPORT)
    {
        p0 = pCtx->pstCtxContain->pstInputPortContain[pCtx->u32ContainIdx];
        if (p0->bEnInPort != 0)
        {
            pCtx->u8bCpuDirectAccess = 1;
            DRV_DISP_IF_InputPortEnable(pCtx,0);
            pCtx->u8bCpuDirectAccess = 0;
        }
        MVar1 = _DRV_DISP_CTX_UnBindInputPortWidthVidLayer(pCtx);
        if (MVar1 != 0)
        {
            CamOsMemset(p0,0,0xb8);
            pCtx->pstCtxContain->bInputPortContainUsed[pCtx->u32ContainIdx] = 0;
            CamOsMemRelease(pCtx);
            return 1;
        }
    }
    return 0;
}

static MI_U8 _DRV_DISP_CTX_AllocDmaContain(DRV_DISP_CTX_Config_t **pCtx)
{
    *pCtx = NULL;
    return 0;
}

static MI_U8 _DRV_DISP_CTX_FreeDmaContain(DRV_DISP_CTX_Config_t *pCtx)
{
    MI_BOOL bVar1;

    bVar1 = pCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DMA;
    if (bVar1)
    {
        CamOsMemset(pCtx->pstCtxContain->pstInputPortContain[pCtx->u32ContainIdx + 1],0,0x70);
        pCtx->pstCtxContain->bInputPortContainUsed[pCtx->u32ContainIdx + 1] = 0;
        CamOsMemRelease(pCtx);
    }
    return bVar1;
}

void DRV_DISP_CTX_ListAddList(DRV_DISP_CTX_List_t *pstNew, DRV_DISP_CTX_List_t *pstPrev)
{
    DRV_DISP_CTX_List_t *pstNextEntry = pstPrev->next;

    pstNextEntry = pstPrev->next;
    pstPrev->next = pstNew;
    pstNew->next = pstNextEntry;
    pstNew->prev = pstPrev;
    pstNextEntry->prev = pstNew;
}

void DRV_DISP_CTX_ListDelList(DRV_DISP_CTX_List_t *pstDel)
{
    DRV_DISP_CTX_List_t *pDVar1;
    DRV_DISP_CTX_List_t *pDVar2;

    pDVar2 = pstDel->next;
    pDVar1 = pstDel->prev;
    pDVar1->next = pDVar2;
    pDVar2->prev = pDVar1;
    pstDel->next = NULL;
    pstDel->prev = NULL;
}

MI_U8 DRV_DISP_CTX_Init(void)
{
    MI_U8 MVar1;

    if (g_bDispCtxInit == 1)
        return 1;
    DRV_DISP_IRQ_Init();
    CamOsMemset(g_stDispCtxContainTbl,0,0x14);
    HAL_DISP_IF_Init();
    g_pastCurDispDevCtx[0] = NULL;
    g_pastCurVidLayerCtx[0] = NULL;
    g_pastCurInputPortCtx[0] = NULL;
    MVar1 = _DRV_DISP_CTX_InitDeviceContain();
    if (MVar1 != 0)
    {
        MVar1 = _DRV_DISP_CTX_InitVidLayerContain();
        if (MVar1 != 0)
        {
            MVar1 = _DRV_DISP_CTX_InitInputPortContain();
            if ((MVar1 == 0) || (MVar1 = _DRV_DISP_CTX_InitDmaContain(), MVar1 == 0))
            {
                _DRV_DISP_CTX_DeInitInputPortContain();
                _DRV_DISP_CTX_DeInitVidLayerContain();
                _DRV_DISP_CTX_DeInitDeviceContain();
                g_bDispCtxInit = 1;
                return 0;
            }
            MVar1 = _DRV_DISP_CTX_InitHalHwContain();
            if (MVar1 != 0)
            {
                g_stDispCtxContainTbl[0].stMemAllcCfg.alloc = (P_DISP_MEM_ALLOC)0x0;
                g_stDispCtxContainTbl[0].stMemAllcCfg.free = (P_DISP_MEM_FREE)0x0;
                g_stDispCtxContainTbl[0].stStr.u8bSuspendEn = 0;
                g_bDispCtxInit = 1;
                return 1;
            }
            _DRV_DISP_CTX_DeInitHalHwContain();
            _DRV_DISP_CTX_DeInitInputPortContain();
        }
        _DRV_DISP_CTX_DeInitVidLayerContain();
    }
    _DRV_DISP_CTX_DeInitDeviceContain();
    g_bDispCtxInit = 1;
    return 0;
}

MI_U8 DRV_DISP_CTX_DeInit(void)
{
    MI_BOOL bVar1;

    bVar1 = g_bDispCtxInit != 0;
    if (bVar1)
    {
        _DRV_DISP_CTX_DeInitHalHwContain();
        _DRV_DISP_CTX_DeInitInputPortContain();
        _DRV_DISP_CTX_DeInitVidLayerContain();
        _DRV_DISP_CTX_DeInitDeviceContain();
        g_stDispCtxContainTbl[0].stMemAllcCfg.alloc = (P_DISP_MEM_ALLOC)0x0;
        g_stDispCtxContainTbl[0].stMemAllcCfg.free = (P_DISP_MEM_FREE)0x0;
        g_stDispCtxContainTbl[0].stStr.u8bSuspendEn = 0;
        g_pastCurDispDevCtx[0] = NULL;
        g_pastCurVidLayerCtx[0] = NULL;
        g_pastCurInputPortCtx[0] = NULL;
        HAL_DISP_IF_DeInit();
        g_bDispCtxInit = 0;
    }
    return bVar1;
}

MI_U8 DRV_DISP_CTX_Allocate(DRV_DISP_CTX_AllocConfig_t *pstAllocCfg, DRV_DISP_CTX_Config_t **pCtx)
{
    MI_U8 MVar1;
    DRV_DISP_CTX_Type_e DVar2;

    DVar2 = pstAllocCfg->enType;
    if (DVar2 == E_DRV_DISP_CTX_TYPE_DEVICE)
    {
        MVar1 = _DRV_DISP_CTX_AllocDevContain(pstAllocCfg,pCtx);
        return MVar1;
    }
    if (DVar2 == E_DRV_DISP_CTX_TYPE_VIDLAYER)
    {
        MVar1 = _DRV_DISP_CTX_AllocVidLayerContain(pstAllocCfg,pCtx);
        return MVar1;
    }
    if (DVar2 == E_DRV_DISP_CTX_TYPE_INPUTPORT)
    {
        MVar1 = _DRV_DISP_CTX_AllocInputPortContain(pstAllocCfg,pCtx);
        return MVar1;
    }
    if (DVar2 == E_DRV_DISP_CTX_TYPE_DMA)
    {
        MVar1 = _DRV_DISP_CTX_AllocDmaContain(pCtx);
        return MVar1;
    }
    return 0;
}

MI_U8 DRV_DISP_CTX_Free(DRV_DISP_CTX_Config_t *pCtx)
{
    MI_U8 bRet = 0;

    if (pCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DEVICE)
    {
        bRet = _DRV_DISP_CTX_FreeDevContain(pCtx);
    }
    else if (pCtx->enCtxType == E_DRV_DISP_CTX_TYPE_VIDLAYER)
    {
        bRet = _DRV_DISP_CTX_FreeVidLayerContain(pCtx);
    }
    else if (pCtx->enCtxType == E_DRV_DISP_CTX_TYPE_INPUTPORT)
    {
        bRet = _DRV_DISP_CTX_FreeInputPortContain(pCtx);
    }
    else if (pCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DMA)
    {
        bRet = _DRV_DISP_CTX_FreeDmaContain(pCtx);
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_CTX_IsLastDeviceCtx(DRV_DISP_CTX_Config_t *pCtx)
{
    return g_stDispCtxContainTbl[0].bDevContainUsed[0] == 1;
}

MI_U8 DRV_DISP_CTX_IsAllFree(void)
{
    return g_stDispCtxContainTbl[0].bDevContainUsed[0] == 0 && g_stDispCtxContainTbl[0].bVidLayerContainUsed[0] == 0
           && g_stDispCtxContainTbl[0].bInputPortContainUsed[0] == 0;
}

MI_U8 DRV_DISP_CTX_SetCurCtx(DRV_DISP_CTX_Config_t *pCtx, MI_U32 u32Idx)
{
    MI_U8 bRet = 1;

    if (pCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DEVICE && u32Idx < HAL_DISP_DEVICE_MAX)
    {
        g_pastCurDispDevCtx[u32Idx] = pCtx;
    }
    else if (pCtx->enCtxType == E_DRV_DISP_CTX_TYPE_VIDLAYER && u32Idx < HAL_DISP_VIDLAYER_MAX)
    {
        g_pastCurVidLayerCtx[u32Idx] = pCtx;
    }
    else if (pCtx->enCtxType == E_DRV_DISP_CTX_TYPE_INPUTPORT && u32Idx < HAL_DISP_INPUTPORT_MAX)
    {
        g_pastCurInputPortCtx[u32Idx] = pCtx;
    }
    else if (pCtx->enCtxType == E_DRV_DISP_CTX_TYPE_DMA && u32Idx < HAL_DISP_DMA_MAX)
    {
        g_pastCurDmaCtx[u32Idx] = pCtx;
    }
    else
    {
        bRet = 0;
    }
    return bRet;
}

MI_U8 DRV_DISP_CTX_GetDeviceCurCtx(MI_U32 u32DeviceId, DRV_DISP_CTX_Config_t **pCtx)
{
    MI_U8 bRet = 1;
    MI_U32 u32ContainIdx = 0;

    if (u32DeviceId < HAL_DISP_DEVICE_MAX)
    {
        u32ContainIdx = DRV_DISP_CTX_GetDeviceContainIdx(u32DeviceId);
        *pCtx = g_pastCurDispDevCtx[u32ContainIdx];
    }
    else
    {
        *pCtx = NULL;
        bRet = 0;
    }
    return bRet;
}
