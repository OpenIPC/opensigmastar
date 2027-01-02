#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "vdisp_custom_allocator.h"
#include "mi_common_datatype.h"
#include "internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "mi_vdisp_datatype.h"
#include "common/mi_common_rgnsub.h"
#include "sub_buf_allocator.h"
#include "mi_vdisp_impl.h"
#include "mi_vdisp_blit.h"
#include "mi_vdisp_log.h"
CamProcEntry_t *MI_DEVICE_GetSelfDir_vdisp(void);

static MI_U64 _MI_VDISP_IMPL_GetCurStc(void);
static sba_bufhead_t *_MI_VDISP_IMPL_Getoutputbuf(MI_VDISP_IMPL_DevRes_t *device, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);
static MI_S32 _MI_VDISP_IMPL_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData);
void MI_VDISP_IMPL_InitBufHeadFromBufInfo(sba_bufhead_t *bufhd, MI_SYS_BufInfo_t *bufinfo, long long unsigned int u64pts, unsigned int pts_tolerance);

struct vdisp_timer_s
{
    void *sysHwTimerInputTaskHandle;
    void *sysHwTimerOutputTaskHandle;
    MI_U16 devId;
    MI_S32 outJitterUs;
    MI_U64 outTickStamp;
    CamOsAtomic_t due1;
    CamOsAtomic_t due2;
};

typedef struct vdisp_timer_s vdisp_timer_t;


long unsigned int g_vdispClrFmtMap[3];


static vdisp_timer_t g_timer[4];


short int vdisp_bufq_depth = 3;


static vdisp_module_t _vdisp_module;


static CamOsTsem_t g_moduleSem;


MI_COMMON_RgnsubHandle_t g_rgnsubHandle[4];


/* shared by all devices */
static MI_VDISP_IMPL_ProcfsOps_t    g_stVdispProcfsOps;
static MI_VDISP_IMPL_ModDbgParams_t g_stModDbgParams = {.pstVdispModRes = &_vdisp_module, .pstVdispProcfsOps = &g_stVdispProcfsOps};
MI_VDISP_IMPL_ModDbgParams_t *      gp_stModDbgParams = &g_stModDbgParams;

int _MI_VDISP_IMPL_IsSupPixelFmt(MI_SYS_PixelFormat_e ePixelFmt)
{
    s32 sVar1;

    sVar1 = CAM_OS_TEST_BIT(ePixelFmt, (void *)&g_vdispClrFmtMap);
    return sVar1;
}

int _MI_VDISP_IMPL_GetBufPlaneNum(MI_SYS_PixelFormat_e ePixelFmt)
{
    int iVar1;

    if (ePixelFmt == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        iVar1 = 2;
    }
    else
    {
        iVar1 = _MI_VDISP_IMPL_IsSupPixelFmt(ePixelFmt);
        if (iVar1 == 0)
            MI_SYS_Proc_BugOn(0x56);
        iVar1 = 1;
    }
    return iVar1;
}

int _MI_VDISP_IMPL_IsSupBufInfo(MI_SYS_BufInfo_t *bufinfo)
{
    int iVar1;
    int iVar2;

    if (bufinfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        iVar1 = _MI_VDISP_IMPL_IsSupPixelFmt(bufinfo->stFrameData.ePixelFormat);
        iVar2 = 0;
        if (iVar1 != 0)
            iVar2 = 1;
    }
    else
        iVar2 = 0;
    return iVar2;
}

long unsigned int _MI_VDISP_IMPL_GetBufsizeFromBufinfo(MI_SYS_BufInfo_t *bufinfo)
{
    return bufinfo->stFrameData.u32BufSize;
}

MI_BOOL MI_VDISP_IMPL_IsSplit(MI_VDISP_IMPL_Rect_t *pstWindow, MI_VDISP_IMPL_Rect_t *pstDstRect, MI_VDISP_IMPL_Rect_t *pstOverlapRect)
{
    MI_BOOL MVar1;
    u32 uVar2;
    u32 uVar3;

    uVar3 = pstDstRect->x1;
    if ((((pstWindow->x2 < uVar3) || (uVar2 = pstWindow->x1, pstDstRect->x2 < uVar2)) || (pstWindow->y2 < pstDstRect->y1)) || (pstDstRect->y2 < pstWindow->y1))
    {
        MVar1 = 0;
    }
    else
    {
        if (uVar3 < uVar2)
        {
            pstOverlapRect->x1 = uVar2;
        }
        else
            pstOverlapRect->x1 = uVar3;
        if (pstDstRect->y1 < pstWindow->y1)
        {
            pstOverlapRect->y1 = pstWindow->y1;
        }
        else
            pstOverlapRect->y1 = pstDstRect->y1;
        if (pstWindow->x2 < pstDstRect->x2)
        {
            pstOverlapRect->x2 = pstWindow->x2;
        }
        else
            pstOverlapRect->x2 = pstDstRect->x2;
        MVar1 = 1;
        if (pstWindow->y2 < pstDstRect->y2)
        {
            pstOverlapRect->y2 = pstWindow->y2;
        }
        else
            pstOverlapRect->y2 = pstDstRect->y2;
    }
    return MVar1;
}

MI_S32 MI_VDISP_IMPL_SplitWindow(MI_VDISP_IMPL_Rect_t *pstOverlapRect, MI_VDISP_IMPL_Rect_t *pstDstRect, struct CamOsListHead_t *rectListHead)
{
    MI_U32 *pMVar1;
    int *piVar2;

    if (pstDstRect->x1 != pstOverlapRect->x1)
    {
        pMVar1 = CamOsMemCacheAlloc(&_vdisp_module.stRectCache);
        *pMVar1 = pstDstRect->x1;
        pMVar1[1] = pstOverlapRect->y1;
        pMVar1[2] = pstOverlapRect->x1 - 1;
        pMVar1[3] = pstOverlapRect->y2;
        CAM_OS_LIST_ADD_TAIL((struct CamOsListHead_t *)(pMVar1 + 4),rectListHead);
    }
    if (pstDstRect->y1 != pstOverlapRect->y1)
    {
        pMVar1 = CamOsMemCacheAlloc(&_vdisp_module.stRectCache);
        *pMVar1 = pstDstRect->x1;
        pMVar1[1] = pstDstRect->y1;
        pMVar1[2] = pstDstRect->x2;
        pMVar1[3] = pstOverlapRect->y1 - 1;
        CAM_OS_LIST_ADD_TAIL((struct CamOsListHead_t *)(pMVar1 + 4),rectListHead);
    }
    if (pstDstRect->x2 != pstOverlapRect->x2)
    {
        piVar2 = CamOsMemCacheAlloc(&_vdisp_module.stRectCache);
        *piVar2 = pstOverlapRect->x2 + 1;
        piVar2[1] = pstOverlapRect->y1;
        piVar2[2] = pstDstRect->x2;
        piVar2[3] = pstOverlapRect->y2;
        CAM_OS_LIST_ADD_TAIL((struct CamOsListHead_t *)(piVar2 + 4),rectListHead);
    }
    if (pstDstRect->y2 != pstOverlapRect->y2)
    {
        pMVar1 = CamOsMemCacheAlloc(&_vdisp_module.stRectCache);
        *pMVar1 = pstDstRect->x1;
        pMVar1[1] = pstOverlapRect->y2 + 1;
        pMVar1[2] = pstDstRect->x2;
        pMVar1[3] = pstDstRect->y2;
        CAM_OS_LIST_ADD_TAIL((struct CamOsListHead_t *)(pMVar1 + 4),rectListHead);
    }
    CAM_OS_LIST_DEL_INIT(&pstDstRect->node);
    CamOsMemCacheFree(&_vdisp_module.stRectCache,pstDstRect);
    return 0;
}

MI_BOOL MI_VDISP_IMPL_IsMerge(MI_VDISP_IMPL_Rect_t *pstRect1, MI_VDISP_IMPL_Rect_t *pstRect2, MI_VDISP_IMPL_Rect_t *pstNewRectect)
{
    MI_BOOL MVar1;
    u32 uVar2;
    int iVar3;
    int iVar4;
    u32 uVar5;
    u32 uVar6;
    u32 uVar7;
    u32 uVar8;
    u32 uVar9;
    u32 uVar10;
    int iVar11;
    u32 uVar12;
    u32 uVar13;

    uVar6 = pstRect2->x2;
    uVar7 = pstRect2->x1;
    uVar13 = pstRect1->x1;
    uVar12 = pstRect1->x2;
    uVar9 = pstRect1->y2;
    uVar10 = pstRect1->y1;
    uVar5 = pstRect2->y2;
    uVar2 = pstRect2->y1;
    uVar8 = uVar7;
    if (uVar13 <= uVar7)
        uVar8 = uVar13;
    iVar4 = ((uVar6 + 2 + uVar12) - uVar7) - uVar13;
    if (uVar6 < uVar12)
        uVar6 = uVar12;
    uVar7 = uVar2;
    if (uVar10 <= uVar2)
        uVar7 = uVar10;
    iVar11 = (uVar6 + 1) - uVar8;
    iVar3 = ((uVar5 + 2 + uVar9) - uVar2) - uVar10;
    if (uVar5 < uVar9)
        uVar5 = uVar9;
    if (((iVar11 == iVar4) && ((uVar5 + 1) - uVar7 == iVar3 / 2)) || ((iVar11 == iVar4 / 2 && ((uVar5 + 1) - uVar7 == iVar3))))
    {
        pstNewRectect->x1 = uVar8;
        pstNewRectect->y1 = uVar7;
        MVar1 = 1;
        pstNewRectect->x2 = uVar6;
        pstNewRectect->y2 = uVar5;
    }
    else
        MVar1 = 0;
    return MVar1;
}

MI_S32 MI_VDISP_IMPL_MergeIfNeed(struct CamOsListHead_t *rectList)
{
    struct CamOsListHead_t *pCVar1;
    struct CamOsListHead_t *pCVar2;
    struct CamOsListHead_t *pCVar3;
    struct CamOsListHead_t *pCVar4;
    MI_BOOL MVar5;
    MI_S32 MVar6;
    struct CamOsListHead_t *pCVar7;
    MI_VDISP_IMPL_Rect_t *pstRect1;
    MI_VDISP_IMPL_Rect_t *pstRect2;
    MI_VDISP_IMPL_Rect_t stNewRectect;

    pCVar4 = rectList->pNext->pNext;
    pCVar2 = rectList->pNext;
    do
    {
        pCVar1 = pCVar4;
        pstRect1 = (MI_VDISP_IMPL_Rect_t *)(pCVar2 + -2);
        if (rectList == pCVar2)
            return 0;
        pCVar3 = rectList->pNext->pNext;
        pCVar4 = rectList->pNext;
        while (pCVar7 = pCVar3, pstRect2 = (MI_VDISP_IMPL_Rect_t *)(pCVar4 + -2), pCVar4 != rectList)
        {
            if ((pstRect1 != pstRect2) && (MVar5 = MI_VDISP_IMPL_IsMerge(pstRect1,pstRect2,&stNewRectect), MVar5 != 0))
            {
                pstRect1->x1 = stNewRectect.x1;
                pCVar2[-2].pPrev = (struct CamOsListHead_t *)stNewRectect.y1;
                pCVar2[-1].pNext = (struct CamOsListHead_t *)stNewRectect.x2;
                pCVar2[-1].pPrev = (struct CamOsListHead_t *)stNewRectect.y2;
                CAM_OS_LIST_DEL_INIT(pCVar4);
                CamOsMemCacheFree(&_vdisp_module.stRectCache,pstRect2);
                MVar6 = MI_VDISP_IMPL_MergeIfNeed(rectList);
                return MVar6;
            }
            pCVar3 = pCVar7->pNext;
            pCVar4 = pCVar7;
        }
        pCVar4 = pCVar1->pNext;
        pCVar2 = pCVar1;
    } while ( 1 );
}

MI_S32 MI_VDISP_IMPL_ClearAllChn(MI_VDISP_IMPL_DevRes_t *pstDevRes)
{
    struct CamOsListHead_t *pCVar1;
    struct CamOsListHead_t *entry;
    struct CamOsListHead_t *pCVar2;
    struct CamOsListHead_t *pCVar3;

    pCVar3 = &pstDevRes->astInputChnRes[0].rectListHead;
    do
    {
        pCVar2 = pCVar3->pNext->pNext;
        entry = pCVar3->pNext;
        while (pCVar1 = pCVar2, entry != pCVar3)
        {
            CAM_OS_LIST_DEL_INIT(entry);
            CamOsMemCacheFree(&_vdisp_module.stRectCache,entry + -2);
            pCVar2 = pCVar1->pNext;
            entry = pCVar1;
        }
        pCVar3 = entry + 0x26;
    } while (pCVar3 != (struct CamOsListHead_t *)&pstDevRes->outputport.record.w);
    return 0;
}

MI_S32 MI_VDISP_IMPL_AddChn(MI_VDISP_IMPL_InputChnRes_t *pstInputChnRes, struct CamOsListHead_t *chnListHead)
{
    struct CamOsListHead_t *pCVar1;
    struct CamOsListHead_t *pCVar2;
    struct CamOsListHead_t *pCVar3;
    MI_BOOL MVar4;
    MI_U32 *pMVar5;
    int iVar6;
    MI_U32 MVar7;
    MI_U32 MVar8;
    struct CamOsListHead_t *pCVar9;
    struct CamOsListHead_t *pCVar10;
    MI_VDISP_IMPL_Rect_t stOverlapRect;

    if (pstInputChnRes->u16ChnId - 0x10U < 0x30)
    {
        pCVar3 = chnListHead->pNext->pNext;
        pCVar1 = chnListHead->pNext;
        while (pCVar9 = pCVar3, chnListHead != pCVar1)
        {
            pCVar1 = pCVar1 + -1;
            pCVar2 = pCVar1->pNext->pNext;
            pCVar3 = pCVar1->pNext;
            while (pCVar10 = pCVar2, pCVar1 != pCVar3)
            {
                MVar4 = MI_VDISP_IMPL_IsSplit(&pstInputChnRes->stOrginalRect,(MI_VDISP_IMPL_Rect_t *)(pCVar3 + -2), &stOverlapRect);
                if (MVar4 != 0)
                    MI_VDISP_IMPL_SplitWindow(&stOverlapRect,(MI_VDISP_IMPL_Rect_t *)(pCVar3 + -2),pCVar1);
                pCVar2 = pCVar10->pNext;
                pCVar3 = pCVar10;
            }
            pCVar3 = pCVar9->pNext;
            pCVar1 = pCVar9;
        }
    }
    else
    {
        iVar6 = CAM_OS_LIST_EMPTY_CAREFUL(chnListHead);
        if (iVar6 == 0)
        {
            pCVar1 = chnListHead->pPrev + -1;
            pCVar9 = pCVar1->pNext->pNext;
            pCVar3 = pCVar1->pNext;
            while (pCVar2 = pCVar9, pCVar1 != pCVar3)
            {
                MVar4 = MI_VDISP_IMPL_IsSplit(&pstInputChnRes->stOrginalRect,(MI_VDISP_IMPL_Rect_t *)(pCVar3 + -2), &stOverlapRect);
                if (MVar4 != 0)
                    MI_VDISP_IMPL_SplitWindow(&stOverlapRect,(MI_VDISP_IMPL_Rect_t *)(pCVar3 + -2),pCVar1);
                pCVar9 = pCVar2->pNext;
                pCVar3 = pCVar2;
            }
        }
    }
    pCVar3 = chnListHead->pNext->pNext;
    pCVar1 = chnListHead->pNext;
    while (pCVar9 = pCVar3, chnListHead != pCVar1)
    {
        MI_VDISP_IMPL_MergeIfNeed(pCVar1 + -1);
        pCVar3 = pCVar9->pNext;
        pCVar1 = pCVar9;
    }
    pMVar5 = CamOsMemCacheAlloc(&_vdisp_module.stRectCache);
    MVar7 = pstInputChnRes->pstInputChnAttr.u32OutX;
    *pMVar5 = MVar7;
    MVar8 = pstInputChnRes->pstInputChnAttr.u32OutY;
    pMVar5[1] = MVar8;
    pMVar5[2] = (MVar7 + pstInputChnRes->pstInputChnAttr.u32OutWidth) - 1;
    pMVar5[3] = (MVar8 + pstInputChnRes->pstInputChnAttr.u32OutHeight) - 1;
    CAM_OS_LIST_ADD(&pstInputChnRes->node,chnListHead);
    CAM_OS_LIST_ADD_TAIL((struct CamOsListHead_t *)(pMVar5 + 4),&pstInputChnRes->rectListHead);
    return 0;
}

MI_S32 MI_VDISP_IMPL_DeleteChn(MI_VDISP_IMPL_InputChnRes_t *pstInputChnRes)
{
    struct CamOsListHead_t *pCVar1;
    struct CamOsListHead_t *entry;
    MI_VDISP_IMPL_DevRes_t *pstDevRes;
    struct CamOsListHead_t *pCVar2;
    struct CamOsListHead_t tmpChnListHead;

    pstDevRes = pstInputChnRes->pstDevRes;
    MI_VDISP_IMPL_ClearAllChn(pstDevRes);
    CAM_OS_LIST_DEL_INIT(&pstInputChnRes->node);
    CAM_OS_INIT_LIST_HEAD(&tmpChnListHead);
    entry = pstDevRes->chnListHead.pPrev;
    pCVar2 = entry->pPrev;
    while (entry != &pstDevRes->chnListHead)
    {
        if (&entry[-0x1f].pPrev != NULL)
        {
            CAM_OS_LIST_DEL_INIT(entry);
            MI_VDISP_IMPL_AddChn((MI_VDISP_IMPL_InputChnRes_t *)&entry[-0x1f].pPrev,&tmpChnListHead);
        }
        entry = pCVar2;
        pCVar2 = pCVar2->pPrev;
    }
    CAM_OS_INIT_LIST_HEAD(entry);
    pCVar2 = (tmpChnListHead.pNext)->pNext;
    while (pCVar1 = pCVar2, tmpChnListHead.pNext != &tmpChnListHead)
    {
        CAM_OS_LIST_ADD_TAIL(tmpChnListHead.pNext,entry);
        pCVar2 = pCVar1->pNext;
        tmpChnListHead.pNext = pCVar1;
    }
    return 0;
}

MI_S32 MI_VDISP_IMPL_TopWindow(MI_VDISP_IMPL_InputChnRes_t *pstInputChnRes)
{
    MI_VDISP_IMPL_DeleteChn(pstInputChnRes);
    MI_VDISP_IMPL_AddChn(pstInputChnRes,&pstInputChnRes->pstDevRes->chnListHead);
    return 0;
}

void MI_VDISP_IMPL_VdispRgnAddRect(MI_COMMON_RgnsubHandle_t *pHandle, PCLIPRGN rgn, int x, int y, int w, int h)
{
    RECT rect;

    rect.bottom = y + h;
    rect.right = x + w;
    rect.left = x;
    rect.top = y;
    mi_common_RgnsubAddClipRect(pHandle,rgn,&rect);
}

MI_U16 MI_VDISP_IMPL_VdispFillBufNotReady(MI_COMMON_RgnsubHandle_t *pHandle, MI_SYS_BufInfo_t *buf, PCLIPRGN dirtyRGN, MI_U32 u32ColorVal)
{
    MI_U16 MVar1;
    RECT rect;
    CLIPRGN rgnM;
    CLIPRGN rgnD;
    PCLIPRECT pRect;

    rect.left = mi_common_RgnsubIsEmptyClipRgn(dirtyRGN);
    if (rect.left == 0)
    {
        mi_common_RgnsubInitClipRgn(&rgnM,NULL);
        mi_common_RgnsubInitClipRgn(&rgnD,NULL);
        rect.right = (int)buf->stFrameData.u16Width;
        rect.bottom = (int)buf->stFrameData.u16Height;
        rect.top = rect.left;
        mi_common_RgnsubAddClipRect(pHandle,&rgnM,&rect);
        mi_common_RgnsubSubtractRgn(pHandle,&rgnD,&rgnM,dirtyRGN);
        MVar1 = 0;
        for (pRect = rgnD.head; pRect != NULL; pRect = pRect->next)
            MVar1 = MI_VDISP_BLIT_VdispBlitFill(buf,&pRect->rc,u32ColorVal);
        mi_common_RgnsubEmptyClipRgn(pHandle,&rgnD);
        mi_common_RgnsubEmptyClipRgn(pHandle,&rgnM);
    }
    else
        MVar1 = MI_VDISP_BLIT_VdispBlitFill(buf,NULL,u32ColorVal);
    return MVar1;
}

MI_S32 MI_VDISP_IMPL_HwTimerInputTaskHandler(void *pUsrData)
{
    CamOsAtomicSet(&g_timer[((MI_VDISP_IMPL_DevRes_t *)pUsrData - _vdisp_module.dev)].due1,1);
    g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent (*(MI_SYS_DRV_HANDLE *)((int)pUsrData + 0x52dc),0,-1,0);
    return 0;
}

MI_S32 MI_VDISP_IMPL_HwTimerOutputTaskHandler(void *pUsrData)
{
    g_timer[((MI_VDISP_IMPL_DevRes_t *)pUsrData - _vdisp_module.dev)].outTickStamp = _MI_VDISP_IMPL_GetCurStc();
    CamOsAtomicSet(&g_timer[((MI_VDISP_IMPL_DevRes_t *)pUsrData - _vdisp_module.dev)].due2,1);
    g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent (*(MI_SYS_DRV_HANDLE *)(pUsrData + 0x52dc),0,-1,0);
    return 0;
}

static int _MI_VDISP_IMPL_Gcd(int a, int b)
{
    int r;

    while (b != 0)
    {
        r = a % b;
        a = b;
        b = r;
    }
    return a;
}

static void _MI_VDISP_IMPL_PrintBufQ(MI_VDISP_IMPL_DevRes_t *dev)
{
    int bufcnt;
    int flagMaskArray[5];
    int bufid[5];
    MI_U64 idMaskArray[5];
    MI_U64 idMaskArray1[5];

    memset(idMaskArray,0,0x28);
    memset(idMaskArray1,0,0x28);
    memset(flagMaskArray,0,0x14);
    memset(bufid,0,0x14);
    bufcnt = 0;
    SUB_BUF_ALLOCATOR_DumpbufQ(&dev->bufqueue,idMaskArray,idMaskArray1,flagMaskArray,&bufcnt,bufid);
    DBG_WRN(440, "------------------------------------------------------ bufQ Info -------------------------------------------------\n");
    DBG_WRN(443, "%-15s %16s %45s\n", "bufId", "chn(16->0)tainted/unfinished", "   flag(SKIP/COMPLETE/FRESH)");
    while (bufcnt = bufcnt + -1, -1 < bufcnt)
        DBG_WRN(448, "%-15d %llx %llx %x\n", bufid[bufcnt], (((u64)(u32)(*(u32 *)((int)idMaskArray + bufcnt * 8 + 4)) << 32) | (u32)((int)idMaskArray[bufcnt])), (((u64)(u32)(*(u32 *)((int)idMaskArray1 + bufcnt * 8 + 4)) << 32) | (u32)((int)idMaskArray1[bufcnt])), flagMaskArray[bufcnt]);
}

static MI_S32 _MI_VDISP_IMPL_CheckInputAlignment(MI_VDISP_IMPL_DevRes_t *dev, MI_U32 u16ChnId)
{
    u32 b;
    int iVar2;
    u64 uVar3;
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf;

    stBufExtraConf.u16BufHAlignment = 0;
    stBufExtraConf.u16BufVAlignment = 0;
    stBufExtraConf.u16BufChromaAlignment = 0;
    stBufExtraConf.u16BufCompressAlignment = 0;
    stBufExtraConf.u16BufExtraSize = 0;
    stBufExtraConf.bClearPadding = 0;
    *(u8 *)((char *)&stBufExtraConf + 11) = 0;
    if ((u16ChnId < 0x40) && (dev->outputport.binited != 0))
    {
        g_mi_sys_internal_apis.mi_sys_GetInputPortBufExtConf (dev->devhandle,(MI_U16)u16ChnId,0,0,&stBufExtraConf);
        if ((*(u32 *)&stBufExtraConf & 0xffff) != 0)
        {
            if (dev->outputport.attr.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
            {
                iVar2 = 1;
            }
            else
                iVar2 = 2;
            iVar2 = ((int)(*(u32 *)&stBufExtraConf & 0xffff) / (int)(iVar2));
            b = _MI_VDISP_IMPL_Gcd(iVar2,0);
            uVar3 = (((u64)((u32)(dev->astInputChnRes[u16ChnId].pstInputChnAttr.u32OutX) % (u32)(b)) << 32) | ((u32)(dev->astInputChnRes[u16ChnId].pstInputChnAttr.u32OutX) / (u32)(b)));
            if ((int)(uVar3 >> 0x20) != 0)
            {
                DBG_ERR(481, "channel [%d] X coordinate [%d] should be aligned by [%d] requested by front module \n", u16ChnId, dev->astInputChnRes[u16ChnId].pstInputChnAttr.u32OutX, b);
                return 0;
            }
            uVar3 = (((u64)((u32)(dev->astInputChnRes[u16ChnId].pstInputChnAttr.u32OutWidth) % (u32)(b)) << 32) | ((u32)(dev->astInputChnRes[u16ChnId].pstInputChnAttr.u32OutWidth) / (u32)(b)));
            if ((int)(uVar3 >> 0x20) != 0)
            {
                DBG_ERR(488, "channel [%d] width [%d] should be aligned by [%d] requested by front module \n", u16ChnId, dev->astInputChnRes[u16ChnId].pstInputChnAttr.u32OutWidth, b);
                return 0;
            }
        }
    }
    return 1;
}

static int _MI_VDISP_IMPL_InitInputportsAllocator(MI_VDISP_IMPL_DevRes_t *dev)
{
    MI_U16 MVar1;
    vdisp_allocator_t *pvVar2;
    MI_S32 MVar4;
    int iVar5;
    MI_SYS_ChnPort_t *port;

    port = &dev->astInputChnRes[0].inputport;
    iVar5 = 0;
    do
    {
        pvVar2 = VDISP_CUSTOM_ALLOCATOR_AllcatorCreate(E_VDISP_PORT_INPUT,port);
        if (pvVar2 == NULL)
        {
            DBG_ERR(508, "create allocator fail\n");
        LAB_600017d2:
            iVar5 = 0;
            do
            {
                MVar1 = (MI_U16)iVar5;
                iVar5 = iVar5 + 1;
                g_mi_sys_internal_apis.mi_sys_SetInputPortUsrAllocator (dev->devhandle,MVar1,0,0,NULL);
            } while (iVar5 != 0x10);
            return -1;
        }
        MVar4 = g_mi_sys_internal_apis.mi_sys_SetInputPortUsrAllocator (dev->devhandle,(MI_U16)iVar5,0,0,&pvVar2->sys_allocator);
        if (MVar4 < 0)
        {
            DBG_ERR(516, "set inputport allocator fail\n");
            (*(pvVar2->sys_allocator.ops)->OnRelease)(&pvVar2->sys_allocator);
            goto LAB_600017d2;
        }
        iVar5 = iVar5 + 1;
        port = port + 0x13;
        if (iVar5 == 0x10)
            return 0;
    } while ( 1 );
}

static int _MI_VDISP_IMPL_DeinitInputportsAllocator(MI_VDISP_IMPL_DevRes_t *dev)
{
    MI_VDISP_IMPL_InputChnRes_t *pMVar1;
    int sub_buf_id;
    sba_buf_queue_t *bufq;

    pMVar1 = dev->astInputChnRes;
    bufq = &dev->bufqueue;
    do
    {
        sub_buf_id = dev->astInputChnRes[0].sub_buf_id;
        if (-1 < sub_buf_id)
        {
            SUB_BUF_ALLOCATOR_Unregistersubbuf(bufq,sub_buf_id);
            dev->astInputChnRes[0].sub_buf_id = -1;
        }
        dev = (MI_VDISP_IMPL_DevRes_t *)&dev->astInputChnRes[0].record.phddr_cache;
    } while (dev != (MI_VDISP_IMPL_DevRes_t *)&pMVar1[0xf].record.phddr_cache);
    return 0;
}

static int _MI_VDISP_IMPL_CheckInoutCompatible(MI_VDISP_InputChnAttr_t *pstInputChnAttr, MI_VDISP_OutputPortAttr_t *pstOutputPortAttr)
{
    if (pstInputChnAttr->u32OutWidth != 0)
    {
        if (pstInputChnAttr->u32OutHeight == 0)
            return 0;
        if (pstInputChnAttr->u32OutX < pstOutputPortAttr->u32Width)
        {
            if ((pstInputChnAttr->u32OutY < pstOutputPortAttr->u32Height) && (pstInputChnAttr->u32OutWidth + pstInputChnAttr->u32OutX <= pstOutputPortAttr->u32Width))
            {
                if (pstInputChnAttr->u32OutHeight + pstInputChnAttr->u32OutY <= pstOutputPortAttr->u32Height )
                    return 1;
                return 0;
            }
        }
    }
    return 0;
}

static int _MI_VDISP_IMPL_CheckInputportattr(MI_VDISP_IMPL_DevRes_t *dev, MI_VDISP_CHN ChnId, MI_VDISP_InputChnAttr_t *attr)
{
    u32 uVar1;
    int iVar3;
    MI_VDISP_IMPL_DevRes_t *pMVar4;
    int iVar5;

    iVar3 = 0;
    pMVar4 = dev;
    do
    {
        if ((ChnId != iVar3) && (pMVar4->astInputChnRes[0].eChnStatus == E_VDISP_INPUTPORT_ENABLED))
        {
            uVar1 = pMVar4->astInputChnRes[0].pstInputChnAttr.u32OutX;
            if ((uVar1 < attr->u32OutWidth + attr->u32OutX) && (attr->u32OutX < uVar1 + pMVar4->astInputChnRes[0].pstInputChnAttr.u32OutWidth))
            {
                uVar1 = pMVar4->astInputChnRes[0].pstInputChnAttr.u32OutY;
                if ((uVar1 < attr->u32OutHeight + attr->u32OutY) && (attr->u32OutY < uVar1 + pMVar4->astInputChnRes[0].pstInputChnAttr.u32OutHeight))
                {
                    iVar3 = 0;
                    do
                    {
                        iVar5 = iVar3 + 1;
                        DBG_ERR(591, "[ChnId %d] Attr illegal :ChnId %d disbale: %d :[%d, %d,%d,%d]\n", ChnId, iVar3, dev->astInputChnRes[0].eChnStatus, dev->astInputChnRes[0].pstInputChnAttr.u32OutX, dev->astInputChnRes[0].pstInputChnAttr.u32OutY, dev->astInputChnRes[0].pstInputChnAttr.u32OutWidth, dev->astInputChnRes[0].pstInputChnAttr.u32OutHeight);
                        dev = (MI_VDISP_IMPL_DevRes_t *)&dev->astInputChnRes[0].record.phddr_cache;
                        iVar3 = iVar5;
                    } while (iVar5 != 0x10);
                    DBG_ERR(598, "ChnId :%d is same as others ChnId\n", ChnId);
                    return 0;
                }
            }
        }
        iVar3 = iVar3 + 1;
        pMVar4 = (MI_VDISP_IMPL_DevRes_t *)&pMVar4->astInputChnRes[0].record.phddr_cache;
        if (iVar3 == 0x10)
            return 1;
    } while ( 1 );
}

static long unsigned int _MI_VDISP_IMPL_PixelOffsetYuv422Yuyv(SbaPlane_t *plane, long unsigned int x, long unsigned int y)
{
    if ((int)(x << 0x1f) < 0)
        MI_SYS_Proc_BugOn(0x25f);
    return plane->stride * y + x * 2;
}

static long unsigned int _MI_VDISP_IMPL_PixelOffsetYuv420Y(SbaPlane_t *plane, long unsigned int x, long unsigned int y)
{
    if ((int)(x << 0x1f) < 0)
        MI_SYS_Proc_BugOn(0x264);
    if ((int)(y << 0x1f) < 0)
        MI_SYS_Proc_BugOn(0x265);
    return plane->stride * y + x;
}

static long unsigned int _MI_VDISP_IMPL_PixelOffsetYuv420Uv(SbaPlane_t *plane, long unsigned int x, long unsigned int y)
{
    if ((int)(x << 0x1f) < 0)
        MI_SYS_Proc_BugOn(0x26a);
    if ((int)(y << 0x1f) < 0)
        MI_SYS_Proc_BugOn(0x26b);
    return plane->stride * (y >> 1) + x;
}

static void _MI_VDISP_IMPL_AddtocopyPrev(vdisp_copyinfo_t *copyinfo, MI_VDISP_IMPL_InputChnRes_t *inputport, sba_bufhead_t *curbuf, sba_bufhead_t *prev_buf, MI_SYS_PixelFormat_e ePixelFmt)
{
    unsigned long *puVar1;
    unsigned long uVar2;
    void *pvVar3;
    struct SbaPlane_s *pSVar4;
    struct SbaPlane_s *pSVar5;
    vdisp_copyinfo_t *pvVar6;
    int iVar7;
    unsigned long uVar8;

    uVar8 = prev_buf->planenum;
    CamOsMemset(copyinfo,0,100);
    pSVar5 = curbuf->bufplane;
    pSVar4 = prev_buf->bufplane;
    copyinfo->plane_num = prev_buf->planenum;
    pvVar6 = copyinfo;
    for (iVar7 = 0; iVar7 < (int)uVar8; iVar7 = iVar7 + 1)
    {
        uVar2 = (*pSVar4->pixel_offset) (pSVar4,inputport->pstInputChnAttr.u32OutX, inputport->pstInputChnAttr.u32OutY);
        pvVar6->plane[0].src_paddr = pSVar4->paddr + uVar2;
        pvVar3 = pSVar4->vaddr;
        if (pvVar3 != NULL)
            pvVar3 = (void *)((int)pvVar3 + uVar2);
        pvVar6->plane[0].src_vaddr = pvVar3;
        pvVar6->plane[0].src_stride = pSVar4->stride;
        uVar2 = (*pSVar5->pixel_offset) (pSVar5,inputport->pstInputChnAttr.u32OutX, inputport->pstInputChnAttr.u32OutY);
        pvVar6->plane[0].dst_paddr = pSVar5->paddr + uVar2;
        pvVar3 = pSVar5->vaddr;
        if (pvVar3 != NULL)
            pvVar3 = (void *)((int)pvVar3 + uVar2);
        pvVar6->plane[0].dst_vaddr = pvVar3;
        puVar1 = &pSVar5->stride;
        pSVar5 = pSVar5 + 1;
        pSVar4 = pSVar4 + 1;
        pvVar6->plane[0].dst_stride = *puVar1;
        pvVar6 = (vdisp_copyinfo_t *)&pvVar6->plane[0].height;
    }
    if (ePixelFmt == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
    {
        if (copyinfo->plane_num != 1)
            MI_SYS_Proc_BugOn(0x29b);
        copyinfo->plane[0].width = inputport->pstInputChnAttr.u32OutWidth << 1;
        copyinfo->plane[0].height = inputport->pstInputChnAttr.u32OutHeight;
    }
    else
    {
        if (ePixelFmt != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
        {
            MI_SYS_Proc_BugOn(0x2a9);
            return;
        }
        if (copyinfo->plane_num != 2)
            MI_SYS_Proc_BugOn(0x2a1);
        copyinfo->plane[0].width = inputport->pstInputChnAttr.u32OutWidth;
        copyinfo->plane[0].height = inputport->pstInputChnAttr.u32OutHeight;
        copyinfo->plane[1].width = inputport->pstInputChnAttr.u32OutWidth;
        copyinfo->plane[1].height = inputport->pstInputChnAttr.u32OutHeight >> 1;
    }
}

static int _MI_VDISP_IMPL_EnableOverlay(MI_VDISP_IMPL_DevRes_t *dev, MI_VDISP_IMPL_InputChnRes_t *inputport)
{
    MI_U32 MVar1;

    MVar1 = inputport->inputport.u32ChnId;
    *(MI_VDISP_IMPL_InputChnRes_t **)(dev->outputport.record.dump_dir + MVar1 * 0x10 + 0x5c) = inputport;
    CAM_OS_INIT_LIST_HEAD((struct CamOsListHead_t *)(dev->outputport.record.dump_dir + MVar1 * 0x10 + 0x60));
    CamOsAtomicSet((CamOsAtomic_t *)(dev->outputport.record.dump_dir + MVar1 * 0x10 + 0x68),0);
    return 0;
}

static int _MI_VDISP_IMPL_DisableOverlay(MI_VDISP_IMPL_DevRes_t *dev, MI_VDISP_IMPL_InputChnRes_t *inputport)
{
    MI_U8 *pMVar1;
    int iVar2;
    struct CamOsListHead_t *pEntry;
    MI_U32 MVar3;
    struct CamOsListHead_t *head;
    struct CamOsListHead_t *pCVar4;

    MVar3 = inputport->inputport.u32ChnId;
    if (*(MI_VDISP_IMPL_InputChnRes_t **)(dev->outputport.record.dump_dir + MVar3 * 0x10 + 0x5c) != inputport)
        MI_SYS_Proc_BugOn(0x2fb);
    pMVar1 = dev->outputport.record.dump_dir + MVar3 * 0x10 + 0x5c;
    pMVar1[0] = 0;
    pMVar1[1] = 0;
    pMVar1[2] = 0;
    pMVar1[3] = 0;
    head = (struct CamOsListHead_t *)(dev->outputport.record.dump_dir + MVar3 * 0x10 + 0x60);
    CamOsAtomicSet((CamOsAtomic_t *)(dev->outputport.record.dump_dir + MVar3 * 0x10 + 0x68),0);
    iVar2 = CAM_OS_LIST_EMPTY(head);
    if (iVar2 == 0)
    {
        pEntry = *(struct CamOsListHead_t **)(dev->outputport.record.dump_dir + MVar3 * 0x10 + 0x60);
        pCVar4 = pEntry->pNext;
        while (head != pEntry)
        {
            CAM_OS_LIST_DEL(pEntry);
            CamOsMemRelease(pEntry);
            pEntry = pCVar4;
            pCVar4 = pCVar4->pNext;
        }
    }
    return 0;
}

static sba_bufhead_t *_MI_VDISP_IMPL_GetOutputbuf(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, long long unsigned int u64pts)
{
    sba_bufhead_t *bufhd;
    int iVar1;
    MI_SYS_BufInfo_t *bufinfo;

    bufhd = SUB_BUF_ALLOCATOR_Newbufhead();
    if (bufhd != NULL)
    {
        CamOsMemset(bufhd,0,0xc0);
        bufinfo = pstOutputTask->pastOutputPortBufInfo[0];
        if ((bufinfo == NULL) || (iVar1 = _MI_VDISP_IMPL_IsSupBufInfo(bufinfo), iVar1 == 0))
        {
            SUB_BUF_ALLOCATOR_Freebufhead(bufhd);
            bufhd = NULL;
        }
        else
        {
            if (bufinfo->stFrameData.eTileMode != E_MI_SYS_FRAME_TILE_MODE_NONE)
                MI_SYS_Proc_BugOn(0x362);
            if (bufinfo->stFrameData.eCompressMode != E_MI_SYS_COMPRESS_MODE_NONE)
                MI_SYS_Proc_BugOn(0x363);
            if (bufinfo->stFrameData.eFrameScanMode != E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE)
                MI_SYS_Proc_BugOn(0x364);
            if (bufinfo->stFrameData.eFieldType != E_MI_SYS_FIELDTYPE_NONE)
                MI_SYS_Proc_BugOn(0x365);
            MI_VDISP_IMPL_InitBufHeadFromBufInfo(bufhd,bufinfo,u64pts,500000);
        }
    }
    return bufhd;
}

static MI_U64 _MI_VDISP_IMPL_GetCurStc(void)
{
    u32 uVar1;
    u64 uVar2;
    CamOsTimespec_t sttime;

    CamOsMemset(&sttime,0,0x10);
    CamOsGetMonotonicTime(&sttime);
    uVar1 = (u32)((u64)(u32)sttime.nSec * 1000000000);
    uVar2 = CamOsMathDivU64((((u64)(u32)(*(u32 *)((char *)&sttime.nSec + 4) * 1000000000 + (int)((u64)(u32)sttime.nSec * 1000000000 >> 0x20) + *(u32 *)((char *)&sttime.nNanoSec + 4) + (u32)((u32)(uVar1) + (u32)((u32)sttime.nNanoSec) < (u32)(uVar1))) << 32) | (u32)(uVar1 + (u32)sttime.nNanoSec)),1000,NULL);
    return uVar2;
}

static sba_bufhead_t *_MI_VDISP_IMPL_Getoutputbuf(MI_VDISP_IMPL_DevRes_t *device, mi_sys_ChnOutputTaskInfo_t *pstOutputTask)
{
    sba_bufhead_t *psVar1;
    int iVar2;
    u32 uVar3;
    int iVar4;
    u32 uVar5;
    MI_U64 *pMVar6;

    pMVar6 = &device->outputport.attr.u64pts;
    psVar1 = _MI_VDISP_IMPL_GetOutputbuf(pstOutputTask,device->outputport.attr.u64pts);
    if (psVar1 != NULL)
    {
        uVar3 = (u32)*pMVar6;
        iVar2 = *(int *)((int)&device->outputport.attr.u64pts + 4);
        uVar5 = (u32)device->outputport.interval;
        iVar4 = *(int *)((int)&device->outputport.interval + 4);
        *(u32 *)pMVar6 = uVar3 + uVar5;
        *(u32 *)((int)&device->outputport.attr.u64pts + 4) = iVar4 + iVar2 + (u32)((u32)(uVar3) + (u32)(uVar5) < (u32)(uVar3));
    }
    return psVar1;
}

static void _MI_VDISP_IMPL_Ondevclose(MI_VDISP_IMPL_DevRes_t *device)
{
    sba_bufhead_t *buf;
    int iVar2;
    sba_buf_queue_t *bufq;

    bufq = &device->bufqueue;
    DBG_INFO(908, "VDISP DEVICE close...\n");
    device->eDevStatus = E_VDISP_DEVICE_CLOSING;
    buf = SUB_BUF_ALLOCATOR_Firstbuf(bufq);
    while (buf != NULL)
    {
        CamOsSmpMemoryBarrier();
        while (iVar2 = SUB_BUF_ALLOCATOR_Isbufempty(bufq,buf), iVar2 == 0)
            CamOsMsSleep(1);
        SUB_BUF_ALLOCATOR_Dequeuebuf(bufq);
        mi_common_RgnsubEmptyClipRgn(g_rgnsubHandle + (device - _vdisp_module.dev), &buf->dirtyRGN);
        SUB_BUF_ALLOCATOR_Freebufhead(buf);
        buf = SUB_BUF_ALLOCATOR_Firstbuf(bufq);
    }
    if (device->prev_buf != NULL)
    {
        mi_common_RgnsubEmptyClipRgn(g_rgnsubHandle + (device - _vdisp_module.dev), &device->prev_buf->dirtyRGN);
        SUB_BUF_ALLOCATOR_Freebufhead(device->prev_buf);
        device->prev_buf = NULL;
    }
    DBG_INFO(934, "VDISP DEVICE close success...\n");
}

static void _MI_VDISP_IMPL_TryRecord(vdisp_record_meta_t *pstRecMeta, MI_SYS_BufInfo_t *pstBufInfo)
{
    u16 uVar1;
    MI_PHY MVar2;
    MI_S32 MVar3;
    MI_U32 MVar4;
    void *pvVar5;
    int iVar6;
    vdisp_copyinfo_t *pvVar7;
    u32 uVar8;
    MI_U32 *pMVar9;
    MI_SYS_PixelFormat_e MVar10;
    int iVar11;
    MI_U32 *pMVar12;
    vdisp_copyinfo_t copyinfo;

    if (pstRecMeta->bRecord == 0)
        return;
    iVar6 = (int)pstRecMeta->phddr_cache;
    iVar11 = *(int *)((int)&pstRecMeta->phddr_cache + 4);
    if (iVar6 == 0 && iVar11 == 0)
    {
        MVar3 = g_mi_sys_internal_apis.mi_sys_MMA_Alloc (NULL,(MI_U8 *)"vdisp_dump_cache", pstBufInfo->stFrameData.u32BufSize,&pstRecMeta->phddr_cache);
        if (MVar3 != 0)
        {
            *(int *)&pstRecMeta->phddr_cache = iVar6;
            *(int *)((int)&pstRecMeta->phddr_cache + 4) = iVar11;
            DBG_ERR(951, " dump in alloc dump_cache fail\n");
            return;
        }
        pvVar5 = g_mi_sys_internal_apis.mi_sys_Vmap (pstRecMeta->phddr_cache,pstBufInfo->stFrameData.u32BufSize,1 );
        iVar6 = *(int *)((int)&pstRecMeta->phddr_cache + 4);
        pstRecMeta->vaddr_cache = pvVar5;
        if (iVar6 != 0 || (int)pstRecMeta->phddr_cache != 0)
            goto LAB_60000e64;
    }
    else
    {
    LAB_60000e64:
        MVar10 = pstBufInfo->stFrameData.ePixelFormat;
        uVar8 = (u32)pstRecMeta->w;
        uVar1 = pstRecMeta->h;
        CamOsMemset(&copyinfo,0,100);
        if (MVar10 == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
        {
            copyinfo.plane[0].width = uVar8 << 1;
            copyinfo.plane_num = 1;
            copyinfo.plane[0].height = (u32)uVar1;
        }
        else if (MVar10 == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
        {
            copyinfo.plane[0].height = (u32)uVar1;
            copyinfo.plane_num = 2;
            copyinfo.plane[1].width = uVar8;
            copyinfo.plane[1].height = (u32)(uVar1 >> 1);
            copyinfo.plane[0].width = uVar8;
        }
        else
            MI_SYS_Proc_BugOn(0x3d8);
        pvVar7 = &copyinfo;
        iVar6 = 0;
        pMVar9 = pstBufInfo->stFbcData.u32Stride;
        pMVar12 = pstBufInfo->stFrameData.u32Stride;
        for (iVar11 = 0; iVar11 < copyinfo.plane_num; iVar11 = iVar11 + 1)
        {
            MVar4 = *pMVar9;
            MVar2 = pstRecMeta->phddr_cache;
            pvVar7->plane[0].src_vaddr = NULL;
            pvVar7->plane[0].src_paddr = MVar4;
            MVar4 = *pMVar12;
            pvVar7->plane[0].dst_vaddr = NULL;
            pvVar7->plane[0].dst_paddr = (int)MVar2 + iVar6;
            pvVar7->plane[0].src_stride = MVar4;
            pvVar7->plane[0].dst_stride = MVar4;
            pvVar7 = (vdisp_copyinfo_t *)&pvVar7->plane[0].height;
            iVar6 = *(MI_U32 *)pvVar7 * MVar4 + iVar6;
            pMVar9 = pMVar9 + 2;
            pMVar12 = pMVar12 + 1;
        }
        MI_VDISP_BLIT_VdispBlitCopy(&copyinfo);
    }
    if (pstRecMeta->vaddr_cache != NULL)
    {
        CamFsWrite(pstRecMeta->fd,pstRecMeta->vaddr_cache,pstBufInfo->stFrameData.u32BufSize) ;
        return;
    }
    DBG_ERR(1008, "vmap dump cache fail\n");
}

static int _MI_VDISP_IMPL_CheckCanCopyPrev(MI_VDISP_IMPL_DevRes_t *device, MI_VDISP_IMPL_InputChnRes_t *inputport, sba_bufhead_t *curbuf)
{
    u32 uVar1;

    if ((inputport->sync_buf_id != 0) && ((int)(inputport->sync_buf_id - curbuf->buf_id) < 0))
        inputport->sync_buf_id = 0;
    uVar1 = 1 << (inputport->inputport.u32ChnId & 0xff);
    if (((uVar1 & (u32)device->prev_buf_map) == 0 && ((int)uVar1 >> 0x1f & *(u32 *)((int)&device->prev_buf_map + 4)) == 0) || (inputport->sync_buf_id != 0))
    {
        uVar1 = 0;
    }
    else
    {
        uVar1 = 0;
        if (device->prev_buf != NULL)
            uVar1 = (u32)(device->prev_buf->ePixelFormat == curbuf->ePixelFormat);
    }
    return uVar1;
}

MI_U32 MI_VDISP_IMPL_OnInputPortFrcChanged(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_FrameRate_t *pstFRC)
{
    MI_VDISP_IMPL_DevRes_t *pMVar1;
    MI_U32 MVar2;

    pMVar1 = MI_VDISP_IMPL_GetDevice((u32)pstChnCurInputPort->u8DevId);
    if (pstFRC->u32Num == 0)
    {
        MVar2 = 0xffffffff;
    }
    else
        MVar2 = ((u32)(pstFRC->u32Den * 1000) / (u32)(pstFRC->u32Num / 1000));
    pMVar1->astInputChnRes[pstChnCurInputPort->u16ChnId].frameInterval = MVar2;
    return 0;
}

static MI_S32 _MI_VDISP_IMPL_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    u16 uVar1;
    u16 uVar2;
    vdisp_allocator_t *allocator;
    u32 uVar5;
    MI_S32 MVar6;
    u32 uVar7;

    DBG_ENTER(1051, "\n");
    if ((((pstChnCurInputPort->eModId != E_MI_MODULE_ID_VDISP) || (3 < pstChnCurInputPort->u8DevId)) || (0x3f < pstChnCurInputPort->u16ChnId)) || (pstChnCurInputPort->u8PortId != 0))
    {
        DBG_ERR(1057, "Invalid cur port\n");
        return -1;
    }
    CamOsTsemDown(&g_moduleSem);
    if (_vdisp_module.binited == 0)
    {
        MVar6 = -1;
        DBG_ERR(1065, "Module not inited\n");
        goto LAB_600023f6;
    }
    CamOsMutexLock((void *)((int)pUsrData + 0x5310));
    uVar1 = pstChnCurInputPort->u16ChnId;
    if (*(int *)((int)pUsrData + 0x52d8) == 0)
    {
        DBG_ERR(1074, "Device not open\n");
    LAB_60002434:
        MVar6 = -1;
    }
    else
    {
        if (*(int *)((int)pUsrData + (u32)uVar1 * 0x130 + 0x108) != 0)
            MI_SYS_Proc_BugOn(0x436);
        if (0x2f < pstChnCurInputPort->u16ChnId - 0x10U)
        {
            allocator = VDISP_CUSTOM_ALLOCATOR_AllcatorCreate(E_VDISP_PORT_INPUT, (MI_SYS_ChnPort_t *) ((int)pUsrData + (u32)pstChnCurInputPort->u16ChnId * 0x130 + 0xf8));
            if (allocator == NULL)
            {
                DBG_ERR(1088, "create allocator fail\n");
                goto LAB_60002434;
            }
            MVar6 = g_mi_sys_internal_apis.mi_sys_SetPeerOutputPortCusAllocator (*(MI_SYS_DRV_HANDLE *)((int)pUsrData + 0x52dc),pstChnCurInputPort->u16ChnId ,0,0,&allocator->sys_allocator);
            if (-1 < MVar6)
                goto LAB_600024aa;
            VDISP_CUSTOM_ALLOCATOR_AllcatorRelease(allocator);
            goto LAB_60002434;
        }
    LAB_600024aa:
        uVar2 = pstChnCurInputPort->u16ChnId;
        uVar7 = *(u32 *)&pstChnPeerOutputPort->u8DevId;
        uVar5 = *(u32 *)&pstChnPeerOutputPort->u8PassId;
        *(MI_ModuleId_e *)((int)pUsrData + (u32)uVar2 * 0x130 + 0x110) = pstChnPeerOutputPort->eModId;
        *(u32 *)((int)pUsrData + (u32)uVar2 * 0x130 + 0x114) = uVar7;
        *(u32 *)((int)pUsrData + (u32)uVar2 * 0x130 + 0x118) = uVar5;
        *(u32 *)((int)pUsrData + (u32)pstChnCurInputPort->u16ChnId * 0x130 + 0x108) = 1;
        _MI_VDISP_IMPL_CheckInputAlignment(pUsrData,(u32)pstChnCurInputPort->u16ChnId);
        if (*(int *)((int)pUsrData + (u32)pstChnCurInputPort->u16ChnId * 0x130 + 0xf4) == 2)
            SUB_BUF_ALLOCATOR_Enable((sba_buf_queue_t *)((int)pUsrData + 0x4f00), *(int *)((int)pUsrData + (u32)uVar1 * 0x130 + 0x10c),1);
        MVar6 = 0;
    }
    CamOsMutexUnlock((void *)((int)pUsrData + 0x5310));
LAB_600023f6:
    CamOsTsemUp(&g_moduleSem);
    return MVar6;
}

static MI_S32 _MI_VDISP_IMPL_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    u16 uVar1;
    MI_S32 MVar4;
    MI_VDISP_IMPL_DevRes_t *dev = pUsrData;

    DBG_ENTER(1128, "\n");
    if ((((pstChnCurInputPort->eModId != E_MI_MODULE_ID_VDISP) || (3 < pstChnCurInputPort->u8DevId)) || (0x3f < pstChnCurInputPort->u16ChnId)) || (pstChnCurInputPort->u8PortId != 0))
    {
        DBG_ERR(1134, "Invalid cur port\n");
        return -1;
    }
    CamOsTsemDown(&g_moduleSem);
    if (_vdisp_module.binited == 0)
    {
        MVar4 = -1;
        DBG_ERR(1142, "Module not inited\n");
        goto LAB_600013d6;
    }
    CamOsMutexLock(&dev->mtx);
    uVar1 = pstChnCurInputPort->u16ChnId;
    if (dev->eDevStatus == E_VDISP_DEVICE_UNINIT)
    {
        MVar4 = -1;
        DBG_ERR(1151, "Device not open\n");
    LAB_p1: ;
    }
    else
    {
        if (dev->astInputChnRes[uVar1].bbind == 0)
        {
            MVar4 = -1;
            DBG_ERR(1157, "Input port not bound\n");
            goto LAB_p1;
        }
        if ((0x2f < uVar1 - 0x10U) && (MVar4 = g_mi_sys_internal_apis.mi_sys_SetPeerOutputPortCusAllocator (dev->devhandle,uVar1,0,0,NULL), MVar4 < 0 ))
        {
            MVar4 = -1;
            DBG_ERR(1166, "Set Null Custom allocator fail\n");
            goto LAB_p1;
        }
        CamOsMemset(&dev->astInputChnRes[pstChnCurInputPort->u16ChnId].bindport,0,0xc);
        MVar4 = 0;
        dev->astInputChnRes[pstChnCurInputPort->u16ChnId].bbind = 0;
    }
    CamOsMutexUnlock(&dev->mtx);
LAB_600013d6:
    CamOsTsemUp(&g_moduleSem);
    return MVar4;
}

static MI_S32 _MI_VDISP_IMPL_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_U32 u16ChnId;
    MI_U32 MVar1;
    MI_S32 MVar2;

    if ((((pstChnCurOutputPort->eModId == E_MI_MODULE_ID_VDISP) && (pstChnCurOutputPort->u8DevId < 4)) && (pstChnCurOutputPort->u16ChnId < 0x40)) && (pstChnCurOutputPort->u8PortId == 0))
    {
        CamOsTsemDown(&g_moduleSem);
        if (_vdisp_module.binited == 0)
        {
            MVar2 = -1;
        }
        else
        {
            CamOsMutexLock((void *)((int)pUsrData + 0x5310));
            u16ChnId = 0;
            do
            {
                MVar1 = u16ChnId + 1;
                _MI_VDISP_IMPL_CheckInputAlignment(pUsrData,u16ChnId);
                u16ChnId = MVar1;
            } while (MVar1 != 0x10);
            if (*(int *)((int)pUsrData + 0x52d8) == 0)
            {
                MVar2 = -1;
            }
            else
            {
                MVar2 = 0;
                *(u32 *)((int)pUsrData + 0x4e48) = 1;
            }
            CamOsMutexUnlock((void *)((int)pUsrData + 0x5310));
        }
        CamOsTsemUp(&g_moduleSem);
    }
    else
        MVar2 = -1;
    return MVar2;
}

static MI_S32 _MI_VDISP_IMPL_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    MI_S32 MVar1;
    MI_VDISP_IMPL_DevRes_t *dev = pUsrData;

    if ((((pstChnCurOutputPort->eModId == E_MI_MODULE_ID_VDISP) && (pstChnCurOutputPort->u8DevId < 4)) && (pstChnCurOutputPort->u16ChnId < 0x40)) && (pstChnCurOutputPort->u8PortId == 0))
    {
        CamOsTsemDown(&g_moduleSem);
        if (_vdisp_module.binited == 0)
        {
            MVar1 = -1;
        }
        else
        {
            CamOsMutexLock(&dev->mtx);
            if (dev->eDevStatus == E_VDISP_DEVICE_UNINIT)
            {
                MVar1 = -1;
            }
            else
            {
                dev->outputport.bbind = 0;
                MVar1 = 0;
            }
            CamOsMutexUnlock(&dev->mtx);
        }
        CamOsTsemUp(&g_moduleSem);
    }
    else
        MVar1 = -1;
    return MVar1;
}

static MI_BOOL _MI_VDISP_IMPL_NeedIndividualWorkThread(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 *pu32DummySyncRegAddr, void *pUsrData)
{
    return 1;
}

static MI_S32 _MI_VDISP_IMPL_BarrierAsyncOutputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    DBG_ENTER(1270, "\n");
    return 0;
}

static MI_S32 _MI_VDISP_IMPL_OnPollingAsyncOutputTaskConfig(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnTaskOutBufConfig_t *pstOutBufConfig, MI_U32 u32TimeoutMs, void *pUsrData)
{
    void *p0;

    if (1 >= *(int *)(pUsrData + 0x52d8) - 3U)
        return 1;
    p0 = (void *)(pUsrData + 0x5310);
    CamOsMutexLock(p0);
    if (*(int *)(pUsrData + 0x52d8) != 2)
    {
        CamOsMutexUnlock(p0);
        return 1;
    }
    if (*(int *)(pUsrData + 0x4f1c) >= vdisp_bufq_depth)
    {
        CamOsMutexUnlock(p0);
        return 1;
    }
    pstOutBufConfig->bNeedAllocOutputBuf[0] = 1;
    CamOsMemset(pstOutBufConfig->astOutputPortPerfBufConfig,0,0x140);
    pstOutBufConfig->astOutputPortPerfBufConfig[0].u64TargetPts = 0;
    pstOutBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFormat = *(MI_SYS_PixelFormat_e *)(pUsrData + 0x4e1c);
    pstOutBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
    pstOutBufConfig->astOutputPortPerfBufConfig[0].eBufType = E_MI_SYS_BUFDATA_FRAME;
    pstOutBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Width = (MI_U16)*(u32 *)(pUsrData + 0x4e2c);
    pstOutBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Height = (MI_U16)*(u32 *)(pUsrData + 0x4e30);
    CamOsMutexUnlock(p0);
    return 0;
}

mi_sys_TaskPrepareRes_e MI_VDISP_IMPL_VdispOnPrepareAsyncOutputTaskMetaInfo(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    DBG_ENTER(1322, "\n");
    return E_MI_SYS_TASK_PREPARE_SUCCESS;
}

mi_sys_TaskStatus_e MI_VDISP_IMPL_VdispEnqueueAsyncOutputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    sba_bufhead_t *buf;
    u32 uVar1;
    u32 uVar2;
    u32 uVar3;
    CamOsMutex_t *p0;
    u32 uVar4;
    MI_VDISP_IMPL_DevRes_t *device = pUsrData;

    DBG_ENTER(1334, "\n");
    if (device->eDevStatus != E_VDISP_DEVICE_CLOSING)
    {
        p0 = &device->mtx;
        CamOsMutexLock(p0);
        buf = _MI_VDISP_IMPL_Getoutputbuf(device,pstOutputTask);
        if (buf == NULL)
        {
            CamOsMutexUnlock(p0);
            return E_MI_SYS_TASK_RETRY_LATER;
        }
        mi_common_RgnsubInitClipRgn(&buf->dirtyRGN,NULL);
        buf->dirtyChnMap = 0;
        buf->deprecatedChnMap = 0;
        uVar2 = *(u32 *)((int)&device->enabledChnMap + 4);
        *(int *)&buf->expectedChnMap = (int)device->enabledChnMap;
        *(u32 *)((int)&buf->expectedChnMap + 4) = uVar2;
        uVar3 = 0x10;
        do
        {
            if (*(int *)(device->outputport.record.dump_dir + uVar3 * 0x10 + 0x5c) != 0)
            {
                uVar4 = 1 << (uVar3 & 0xff);
                uVar1 = *(u32 *)((int)&buf->expectedChnMap + 4);
                *(u32 *)&buf->expectedChnMap = (u32)buf->expectedChnMap | uVar4;
                *(u32 *)((int)&buf->expectedChnMap + 4) = uVar1 | (int)uVar4 >> 0x1f;
            }
            uVar3 = uVar3 + 1;
        } while (uVar3 != 0x40);
        if (device->eDevStatus != E_VDISP_DEVICE_CLOSING)
        {
            SUB_BUF_ALLOCATOR_Queuebuf(&device->bufqueue,buf);
            CamOsMutexUnlock(p0);
            return E_MI_SYS_TASK_RUNING;
        }
        SUB_BUF_ALLOCATOR_Freebufhead(buf);
        CamOsMutexUnlock(p0);
    }
    return E_MI_SYS_TASK_DROP;
}

mi_sys_TaskStatus_e MI_VDISP_IMPL_VdispDequeueOutputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_VDISP_IMPL_DevRes_t *device = pUsrData;
    MI_SYS_BufInfo_t *pstBufInfo = pstOutputTask->pastOutputPortBufInfo[0];
    MI_VDISP_IMPL_InputChnRes_t *inputport;
    vdisp_overlay_bufinfo_t *pstOverlay;
    vdisp_copyinfo_t *pstCopyInfo;
    MI_VDISP_IMPL_Rect_t *pstRect;
    MI_VDISP_IMPL_Rect_t *pstRectNext;
    MI_SYS_WindowRect_t stDstRect;
    MI_SYS_WindowRect_t stSrcRect;
    MI_SYS_WindowRect_t stFillRect;
    sba_bufhead_t *curbuf;
    MI_U32 u32Interval = 0;
    MI_U16 u16Fence = 0;
    int nCopyCnt = 0;
    int i;

    DBG_ENTER(1397, "\n");
    pstCopyInfo = CamOsMemAlloc(sizeof(vdisp_copyinfo_t) * 16);
    if (pstCopyInfo == NULL)
    {
        DBG_WRN(1404, "alloc buf fail\n");
        return E_MI_SYS_TASK_DROP;
    }
    CamOsMemset(pstCopyInfo, 0, sizeof(vdisp_copyinfo_t) * 16);
    CamOsMutexLock(&device->mtx);
    curbuf = SUB_BUF_ALLOCATOR_Dequeuebuf(&device->bufqueue);
    if (device->eDevStatus == E_VDISP_DEVICE_STOP || device->eDevStatus == E_VDISP_DEVICE_CLOSING)
    {
        if (curbuf != NULL)
        {
            mi_common_RgnsubEmptyClipRgn(g_rgnsubHandle + (device - _vdisp_module.dev), &curbuf->dirtyRGN);
            SUB_BUF_ALLOCATOR_Freebufhead(curbuf);
        }
        CamOsMemRelease(pstCopyInfo);
        CamOsMutexUnlock(&device->mtx);
        device->prev_buf_map = 0;
        return E_MI_SYS_TASK_DROP;
    }
    if (curbuf == NULL)
    {
        CamOsMemRelease(pstCopyInfo);
        CamOsMutexUnlock(&device->mtx);
        device->prev_buf = NULL;
        device->prev_buf_map = 0;
        return E_MI_SYS_TASK_DROP;
    }
    for (i = 0; i < 16; i++)
    {
        inputport = &device->astInputChnRes[i];
        if (inputport->eChnStatus != E_VDISP_INPUTPORT_ENABLED && inputport->eChnStatus != E_VDISP_INPUTPORT_PAUSED)
            continue;
        if (inputport->eChnStatus == E_VDISP_INPUTPORT_ENABLED && device->outputport.attr.u32FrmRate == 0)
        {
            if (u32Interval == 0 || (inputport->frameInterval < u32Interval && inputport->frameInterval != 0))
                u32Interval = inputport->frameInterval;
        }
        if ((!(curbuf->dirtyChnMap >> i & 1) || (curbuf->deprecatedChnMap >> i & 1))
            && _MI_VDISP_IMPL_CheckCanCopyPrev(device, inputport, curbuf))
        {
            _MI_VDISP_IMPL_AddtocopyPrev(&pstCopyInfo[nCopyCnt++], inputport, curbuf, device->prev_buf, curbuf->ePixelFormat);
            MI_VDISP_IMPL_VdispRgnAddRect(g_rgnsubHandle + (device - _vdisp_module.dev), &curbuf->dirtyRGN,
                                          inputport->pstInputChnAttr.u32OutX, inputport->pstInputChnAttr.u32OutY,
                                          inputport->pstInputChnAttr.u32OutWidth, inputport->pstInputChnAttr.u32OutHeight);
        }
    }
    if (u32Interval != 0 && device->outputport.attr.u32FrmRate == 0)
        device->outputport.interval = u32Interval;
    for (i = 0; i < nCopyCnt; i++)
        u16Fence = MI_VDISP_BLIT_VdispBlitCopy(&pstCopyInfo[i]);

    for (i = 0; i < 48; i++)
    {
        inputport = device->overlayinfo[i].overlayinputport;
        if (inputport == NULL)
            continue;
        if (!CAM_OS_LIST_EMPTY_CAREFUL(&device->overlayinfo[i].stBufInfoList))
        {
            /* the first picture not shown yet, or the last one again */
            struct CamOsListHead_t *pos;
            struct CamOsListHead_t *n;

            CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &device->overlayinfo[i].stBufInfoList)
            {
                if (CAM_OS_LIST_ENTRY(pos, vdisp_overlay_bufinfo_t, stBufInfoList)->done != 1)
                    break;
            }
            if (pos == &device->overlayinfo[i].stBufInfoList)
                pos = pos->pPrev;
            pstOverlay = CAM_OS_LIST_ENTRY(pos, vdisp_overlay_bufinfo_t, stBufInfoList);
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstRect, pstRectNext, &device->overlayinfo[i].overlayinputport->rectListHead, node)
            {
                stDstRect.u16X = pstRect->x1;
                stDstRect.u16Y = pstRect->y1;
                stDstRect.u16Width = pstRect->x2 + 1 - pstRect->x1;
                stDstRect.u16Height = pstRect->y2 + 1 - pstRect->y1;
                stSrcRect.u16X = pstRect->x1 - device->overlayinfo[i].overlayinputport->stOrginalRect.x1;
                stSrcRect.u16Y = pstRect->y1 - device->overlayinfo[i].overlayinputport->stOrginalRect.y1;
                stSrcRect.u16Width = pstRect->x2 + 1 - pstRect->x1;
                stSrcRect.u16Height = pstRect->y2 + 1 - pstRect->y1;
                g_mi_sys_internal_apis.mi_sys_BufBlitPa(&pstBufInfo->stFrameData, &stDstRect, &pstOverlay->overlaybufinfo->stFrameData, &stSrcRect);
            }
            pstOverlay->done = 1;
        }
        else
        {
            CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstRect, pstRectNext, &device->overlayinfo[i].overlayinputport->rectListHead, node)
            {
                if (device->prev_FrameData.u16Width != pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.u16Width
                    || device->prev_FrameData.u16Height != pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.u16Height)
                    continue;
                stDstRect.u16X = pstRect->x1;
                stDstRect.u16Y = pstRect->y1;
                stDstRect.u16Width = pstRect->x2 + 1 - pstRect->x1;
                stDstRect.u16Height = pstRect->y2 + 1 - pstRect->y1;
                stSrcRect.u16X = pstRect->x1;
                stSrcRect.u16Y = pstRect->y1;
                stSrcRect.u16Width = pstRect->x2 + 1 - pstRect->x1;
                stSrcRect.u16Height = pstRect->y2 + 1 - pstRect->y1;
                g_mi_sys_internal_apis.mi_sys_BufBlitPa(&pstBufInfo->stFrameData, &stDstRect, &device->prev_FrameData, &stSrcRect);
            }
        }
    }

    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstRect, pstRectNext, &device->astInputChnRes[64].rectListHead, node)
    {
        stFillRect.u16X = pstRect->x1;
        stFillRect.u16Y = pstRect->y1;
        stFillRect.u16Width = pstRect->x2 + 1 - pstRect->x1;
        stFillRect.u16Height = pstRect->y2 + 1 - pstRect->y1;
        g_mi_sys_internal_apis.mi_sys_BufFillPa(&pstOutputTask->pastOutputPortBufInfo[0]->stFrameData, device->outputport.attr.u32BgColor, &stFillRect);
    }
    if (u16Fence != 0)
        MI_VDISP_BLIT_VdispBlitFinish(u16Fence);
    device->outputport.u64SendOk++;
    mi_common_RgnsubEmptyClipRgn(g_rgnsubHandle + (device - _vdisp_module.dev), &curbuf->dirtyRGN);
    _MI_VDISP_IMPL_TryRecord(&device->outputport.record, pstOutputTask->pastOutputPortBufInfo[0]);
    if (device->prev_buf != NULL)
    {
        SUB_BUF_ALLOCATOR_Freebufhead(device->prev_buf);
        device->prev_buf = NULL;
    }
    if (device->eDevStatus == E_VDISP_DEVICE_CLOSING)
    {
        SUB_BUF_ALLOCATOR_Freebufhead(curbuf);
    }
    else
    {
        device->prev_buf = curbuf;
        device->prev_buf_map = curbuf->expectedChnMap;
    }
    CamOsMemcpy(&device->prev_FrameData, &pstOutputTask->pastOutputPortBufInfo[0]->stFrameData, sizeof(MI_SYS_FrameData_t));
    CamOsMemRelease(pstCopyInfo);
    CamOsMutexUnlock(&device->mtx);
    return E_MI_SYS_TASK_DONE;
}

mi_sys_TaskStatus_e MI_VDISP_IMPL_VdispCheckOutputTaskStatus(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U64 u64MillsecAfterTaskEnqueued, void *pUsrData)
{
    s64 lVar1;
    MI_BOOL MVar2;
    sba_bufhead_t *buf;
    int iVar3;
    CamOsAtomic_t *p0;
    u32 uVar4;
    void *p0_00;
    sba_buf_queue_t *bufq;
    u32 uVar5;
    u32 uVar6;
    MI_BOOL bVar7;
    MI_U64 MVar8;
    u64 uVar9;
    u32 local_38;
    u32 local_34;

    p0_00 = (void *)((int)pUsrData + 0x5310);
    bufq = (sba_buf_queue_t *)((int)pUsrData + 0x4f00);
    DBG_ENTER(1589, "\n");
    CamOsMutexLock(p0_00);
    buf = SUB_BUF_ALLOCATOR_Firstbuf(bufq);
    if (buf == NULL)
    {
        CamOsMutexUnlock(p0_00);
        return E_MI_SYS_TASK_DROP;
    }
    if (*(int *)((int)buf->priv + 0x5c) != *(int *)((int)pstOutputTask->pastOutputPortBufInfo[0]->stFrameDataMultiPlane. stSubPlanes[0].phyAddr + 0xc) || *(int *)((int)buf->priv + 0x58) != (int)pstOutputTask->pastOutputPortBufInfo[0]->stFrameDataMultiPlane.stSubPlanes[0]. phyAddr[1])
        goto LAB_60001128;
    uVar4 = ((MI_VDISP_IMPL_DevRes_t *)pUsrData - _vdisp_module.dev);
    if (*(int *)((int)pUsrData + 0x4e28) == 0)
    {
        if ((*(int *)((int)pUsrData + 0x531c) != *(int *)((int)&buf->dirtyChnMap + 4) || *(int *)((int)pUsrData + 0x5318) != (int)buf->dirtyChnMap) || (MVar2 = SUB_BUF_ALLOCATOR_Skipalloc(bufq,buf), MVar2 == 0))
        {
            p0 = &g_timer[uVar4 & 0xff].due1;
            goto LAB_60001100;
        }
    }
    else
    {
        p0 = &g_timer[uVar4 & 0xff].due2;
    LAB_60001100:
        iVar3 = CamOsAtomicRead(p0);
        if ((((iVar3 == 0) && (1 < *(int *)((int)pUsrData + 0x52d8) - 3U)) || (iVar3 = SUB_BUF_ALLOCATOR_Isbufempty(bufq,buf), iVar3 == 0)) || (MVar2 = SUB_BUF_ALLOCATOR_Skipalloc(bufq,buf), MVar2 == 0))
            goto LAB_60001128;
    }
    SUB_BUF_ALLOCATOR_Completebuf(bufq,buf);
    iVar3 = SUB_BUF_ALLOCATOR_Isbufcomplete(bufq,buf);
    if (iVar3 != 0)
    {
        MVar8 = _MI_VDISP_IMPL_GetCurStc();
        uVar4 = uVar4 & 0xff;
        uVar6 = *(u32 *)((int)pUsrData + 0x4e58);
        *(MI_U64 *)((int)pUsrData + 0x52e8) = MVar8 + *(s64 *)((int)pUsrData + 0x4e58);
        uVar5 = *(u32 *)((int)pUsrData + 0x4e28);
        if (uVar5 == 0)
        {
            if (*(int *)((int)pUsrData + 0x4e5c) != 0 || uVar6 != 10000000)
            {
                uVar9 = ((u64)((((u64)(u32)(*(int *)((int)pUsrData + 0x4e5c) + (u32)(0xfffffc17 < uVar6)) << 32) | (u32)(uVar6 + 1000))) / (u64)(1000));
                g_mi_sys_internal_apis.mi_sys_ModTimer (*(MI_SYS_DRV_HANDLE *)((int)pUsrData + 0x52dc), g_timer[uVar4].sysHwTimerInputTaskHandle,(MI_U32)uVar9,1);
            }
        }
        else
        {
            lVar1 = MVar8 - g_timer[uVar4].outTickStamp;
            uVar6 = ((u32)(1000) / (u32)(uVar5));
            uVar5 = ((u32)(1000000) / (u32)(uVar5));
            local_38 = (u32)lVar1;
            local_34 = (u32)((u64)lVar1 >> 0x20);
            uVar5 = uVar5 + uVar6 * -1000 + g_timer[uVar4].outJitterUs;
            bVar7 = (u32)((int)uVar5 >> 0x1f) <= local_34;
            if (local_34 == (int)uVar5 >> 0x1f)
                bVar7 = uVar5 <= local_38;
            if (!bVar7)
                uVar5 = uVar5 - local_38;
            g_timer[uVar4].outJitterUs = uVar5;
            iVar3 = g_timer[uVar4].outJitterUs;
            uVar9 = (((u64)(u32)((int)(iVar3) % (int)(1000)) << 32) | (u32)((int)(iVar3) / (int)(1000)));
            g_timer[uVar4].outJitterUs = (MI_S32)(uVar9 >> 0x20);
            g_mi_sys_internal_apis.mi_sys_ModTimer (*(MI_SYS_DRV_HANDLE *)((int)pUsrData + 0x52dc), g_timer[uVar4].sysHwTimerOutputTaskHandle,iVar3 / 1000 + uVar6,1);
            g_mi_sys_internal_apis.mi_sys_EnableTimer (*(MI_SYS_DRV_HANDLE *)((int)pUsrData + 0x52dc), g_timer[uVar4].sysHwTimerOutputTaskHandle);
        }
        CamOsAtomicSet(&g_timer[uVar4].due1,0);
        CamOsAtomicSet(&g_timer[uVar4].due2,0);
        g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent (*(MI_SYS_DRV_HANDLE *)((int)pUsrData + 0x52dc),0,-1,0);
        CamOsMutexUnlock(p0_00);
        return E_MI_SYS_TASK_DONE;
    }
LAB_60001128:
    CamOsMutexUnlock(p0_00);
    return E_MI_SYS_TASK_RUNING;
}

mi_sys_TaskPrepareRes_e MI_VDISP_IMPL_VdispOnPreProcessInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    MI_VDISP_IMPL_DevRes_t *device = pUsrData;

    DBG_ENTER(1769, "\n");
    if (device->bufqueue.count < (int)vdisp_bufq_depth)
        g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent(device->devhandle,0,-1,0);
    if (0x2f < pstInputTask->u16ChnId - 0x10U)
        _MI_VDISP_IMPL_CheckInputAlignment(device,(u32)pstInputTask->u16ChnId);
    return E_MI_SYS_TASK_PREPARE_SUCCESS;
}

MI_S32 MI_VDISP_IMPL_VdispBarrierInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    DBG_ENTER(1791, "\n");
    return 0;
}

mi_sys_TaskStatus_e MI_VDISP_IMPL_VdispEnqueueInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    u16 uVar1;
    u32 uVar3;
    struct CamOsListHead_t *pNew;
    vdisp_allocation_t *allocation;
    int iVar4;
    u32 uVar5;
    vdisp_inputport_status_e vVar6;
    sba_bufhead_t *psVar7;
    CamOsMutex_t *p0;
    MI_SYS_BufInfo_t *bufinfo;
    MI_VDISP_IMPL_DevRes_t *device = pUsrData;

    DBG_ENTER(1806, "\n");
    if (device->eDevStatus != E_VDISP_DEVICE_CLOSING)
    {
        p0 = &device->mtx;
        CamOsMutexLock(p0);
        uVar5 = (u32)pstInputTask->u16ChnId;
        if ((uVar5 < 0x40) && ((uVar3 = (uVar5 - 0x10) & 0xffff, uVar3 < 0x30 || (device->astInputChnRes[uVar5].bbind != 0) )))
        {
            vVar6 = device->astInputChnRes[uVar5].eChnStatus;
            if (vVar6 == E_VDISP_INPUTPORT_PAUSED)
            {
            LAB_600037be:
                CamOsMutexUnlock(p0);
                return E_MI_SYS_TASK_RETRY_LATER;
            }
            if (vVar6 == E_VDISP_INPUTPORT_ENABLED)
            {
                bufinfo = pstInputTask->pastInputPortBufInfo[0];
                if (bufinfo == NULL)
                    goto LAB_600037be;
                if (uVar3 < 0x30)
                {
                    if (*(int *)(device->outputport.record.dump_dir + uVar5 * 0x10 + 0x5c) != 0)
                    {
                        pNew = CamOsMemAlloc(0x10);
                        if (pNew != NULL)
                        {
                            *(u8 *)&pNew[1].pPrev = 0;
                            pNew[1].pNext = (struct CamOsListHead_t *)bufinfo;
                            CAM_OS_LIST_ADD_TAIL(pNew,(struct CamOsListHead_t *) (device->outputport.record.dump_dir + uVar5 * 0x10 + 0x60));
                            if (device->enabledChnMap == 0)
                                g_mi_sys_internal_apis.mi_sys_EnableTimer (device->devhandle, g_timer[(device - _vdisp_module.dev)]. sysHwTimerInputTaskHandle);
                            CamOsAtomicIncReturn((CamOsAtomic_t *)(device->outputport.record.dump_dir + uVar5 * 0x10 + 0x68));
                            CamOsMutexUnlock(p0);
                            return E_MI_SYS_TASK_RUNING;
                        }
                        DBG_ERR(1867, "alloc vdisp_overlay_bufinfo_t failed\n");
                        goto LAB_600037be;
                    }
                }
                else
                {
                    allocation = VDISP_CUSTOM_ALLOCATOR_Bufinfo2allocation(bufinfo);
                    if ((allocation != NULL) && (iVar4 = _VDISP_CUSTOM_ALLOCATOR_IsCorrectAllocation(allocation), iVar4 != 0))
                    {
                        psVar7 = allocation->subbufhd->buf;
                        if (psVar7 != NULL)
                        {
                            iVar4 = device - _vdisp_module.dev;
                            uVar1 = pstInputTask->u16ChnId;
                            MI_VDISP_IMPL_VdispRgnAddRect(g_rgnsubHandle + iVar4,&psVar7->dirtyRGN, device->astInputChnRes[uVar1].pstInputChnAttr.u32OutX, device->astInputChnRes[uVar1].pstInputChnAttr.u32OutY, device->astInputChnRes[uVar1].pstInputChnAttr.u32OutWidth, device->astInputChnRes[uVar1].pstInputChnAttr.u32OutHeight);
                            if (psVar7->dirtyChnMap == 0)
                            {
                                g_mi_sys_internal_apis.mi_sys_DisableTimer (device->devhandle,g_timer[iVar4].sysHwTimerInputTaskHandle) ;
                                g_mi_sys_internal_apis.mi_sys_EnableTimer (device->devhandle,g_timer[iVar4].sysHwTimerInputTaskHandle) ;
                            }
                            uVar5 = (u32)pstInputTask->u16ChnId;
                            uVar3 = *(u32 *)((int)&psVar7->dirtyChnMap + 4);
                            *(u32 *)&psVar7->dirtyChnMap = 1 << (uVar5 & 0xff) | (u32)psVar7->dirtyChnMap;
                            *(u32 *)((int)&psVar7->dirtyChnMap + 4) = 1 << ((uVar5 - 0x20) & 0xff) | 1U >> ((0x20 - uVar5) & 0xff) | uVar3;
                            uVar1 = pstInputTask->u16ChnId;
                            uVar5 = (u32)device->astInputChnRes[uVar1].u64RecvOk;
                            iVar4 = *(int *)((int)&device->astInputChnRes[uVar1].u64RecvOk + 4);
                            *(u32 *)&device->astInputChnRes[uVar1].u64RecvOk = uVar5 + 1;
                            *(u32 *)((int)&device->astInputChnRes[uVar1].u64RecvOk + 4) = iVar4 + (u32)(0xfffffffe < uVar5);
                            if (*(int *)((int)&device->enabledChnMap + 4) == *(int *)((int)&psVar7->dirtyChnMap + 4) && (int)device->enabledChnMap == (int)psVar7->dirtyChnMap)
                                g_mi_sys_internal_apis.mi_sys_NotifyWakeupISREvent (device->devhandle,0,-1,0);
                            CamOsMutexUnlock(p0);
                            return E_MI_SYS_TASK_DONE;
                        }
                        goto LAB_600037be;
                    }
                    DBG_WRN(1889, "Dev %d-inputport %d: get buf not from our allocator: allocation=%px, bufinfo=[%llx]\n", (device - _vdisp_module.dev), (u32)pstInputTask->u16ChnId, allocation, bufinfo->stFrameData.phyAddr[0]);
                }
            }
        }
        CamOsMutexUnlock(p0);
    }
    return E_MI_SYS_TASK_DROP;
}

mi_sys_TaskStatus_e MI_VDISP_IMPL_VdispDequeueInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData)
{
    return E_MI_SYS_TASK_DONE;
}

mi_sys_TaskStatus_e MI_VDISP_IMPL_VdispCheckInputTaskStatus(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U64 u64MillsecAfterTaskEnqueued, void *pUsrData)
{
    u16 uVar1;
    struct CamOsListHead_t *pCVar2;
    mi_sys_TaskStatus_e mVar3;
    struct CamOsListHead_t *head;
    int iVar4;
    struct CamOsListHead_t *pCVar5;
    u32 uVar6;
    struct CamOsListHead_t *pEntry;
    void *p0;
    int iVar7;

    if (*(int *)((int)pUsrData + 0x52d8) == 4)
    {
        mVar3 = E_MI_SYS_TASK_DROP;
    }
    else
    {
        if (pstInputTask->u16ChnId - 0x10U < 0x30)
        {
            p0 = (void *)((int)pUsrData + 0x5310);
            CamOsMutexLock(p0);
            iVar4 = *(int *)((int)pUsrData + (u32)pstInputTask->u16ChnId * 0x130 + 0xf4);
            if ((iVar4 == 2) || (iVar4 == 4))
            {
                iVar4 = pstInputTask->u16ChnId - 0x10;
                iVar7 = iVar4 * 0x10;
                head = (struct CamOsListHead_t *)(iVar4 * 0x10 + 0x4fdc + (int)pUsrData);
                iVar4 = CAM_OS_LIST_EMPTY(head);
                if (iVar4 == 0)
                {
                    pEntry = *(struct CamOsListHead_t **)((int)pUsrData + iVar7 + 0x4fdc);
                    pCVar2 = pEntry->pNext;
                    while ( 1 )
                    {
                        pCVar5 = pCVar2;
                        if (head == pEntry)
                        {
                            CamOsMutexUnlock(p0);
                            return E_MI_SYS_TASK_RUNING;
                        }
                        if (((pEntry != NULL) && (*(s8 *)&pEntry[1].pPrev != 0)) && ((MI_SYS_BufInfo_t *)pEntry[1].pNext == pstInputTask->pastInputPortBufInfo[0]))
                            break;
                        pCVar2 = pCVar5->pNext;
                        pEntry = pCVar5;
                    }
                    CamOsAtomicDecReturn((void *)(iVar7 + 0x4fe4 + (int)pUsrData));
                    CAM_OS_LIST_DEL(pEntry);
                    CamOsMemRelease(pEntry);
                    uVar1 = pstInputTask->u16ChnId;
                    uVar6 = *(u32 *)((int)pUsrData + (u32)uVar1 * 0x130 + 0x120);
                    iVar4 = *(int *)((int)pUsrData + (u32)uVar1 * 0x130 + 0x124);
                    *(u32 *)((int)pUsrData + (u32)uVar1 * 0x130 + 0x120) = uVar6 + 1;
                    *(u32 *)((int)pUsrData + (u32)uVar1 * 0x130 + 0x124) = iVar4 + (u32)(0xfffffffe < uVar6);
                }
            }
            CamOsMutexUnlock(p0);
        }
        mVar3 = E_MI_SYS_TASK_DONE;
    }
    return mVar3;
}

MI_S32 MI_VDISP_IMPL_VdispOnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort, mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    pstPortBindCaps->u16ExtSupportedBindMode = 1;
    return 0;
}

MI_S32 MI_VDISP_IMPL_VdispOnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort, mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    return MI_VDISP_IMPL_VdispOnGetInputPortBindCapability(hDrvHandle, pstChnCurOutputPort, pstChnPeerInputPort, pstPortBindCaps, pUsrData);
}

MI_VDISP_IMPL_DevRes_t *MI_VDISP_IMPL_GetDevice(MI_VDISP_DEV DevId)
{
    return _vdisp_module.dev + DevId;
}

MI_U32 MI_VDISP_IMPL_VdispImplCalFrameSize(MI_SYS_PixelFormat_e ePixelFmt, MI_U16 u16Width, MI_U16 u16Height)
{
    if (ePixelFmt != E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
    {
        if (ePixelFmt != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
        {
            DBG_ERR(2042, "unsupported pixel format %d \n", ePixelFmt);
            return 0;
        }
        return u16Width * (u32)u16Height * 3 >> 1;
    }
    return u16Width * 2 * u16Height;
}

void MI_VDISP_IMPL_InitBufInfoFromSubBuf(MI_SYS_BufInfo_t *bufinfo, sba_subbufhead_t *subbufhd, MI_U64 u64TargetPts)
{
    unsigned long uVar1;
    MI_U32 MVar2;
    MI_PTR pvVar3;
    MI_U32 *pMVar4;
    sba_bufhead_t *psVar5;
    struct SbaPlane_s *pSVar6;
    void *pvVar7;
    int iVar8;
    unsigned long uVar9;

    void **paVar10;
    psVar5 = subbufhd->buf;
    pSVar6 = psVar5->bufplane;
    pvVar7 = psVar5->priv;
    psVar5->flags = psVar5->flags & 0xfffffffb;
    CamOsMemset(bufinfo,0,0x270);
    uVar9 = psVar5->planenum;
    bufinfo->eBufType = E_MI_SYS_BUFDATA_FRAME;
    bufinfo->stFrameData.ePhylayoutType = NORMAL_FRAME_DATA;
    bufinfo->u64Pts = u64TargetPts;
    pMVar4 = bufinfo->stFbcData.u32Stride;
    bufinfo->stFrameData.eTileMode = *(MI_SYS_FrameTileMode_e *)((int)pvVar7 + 0x20);
    bufinfo->stFrameData.ePixelFormat = *(MI_SYS_PixelFormat_e *)((int)pvVar7 + 0x24);
    bufinfo->stFrameData.eCompressMode = *(MI_SYS_CompressMode_e *)((int)pvVar7 + 0x28);
    bufinfo->stFrameData.eFrameScanMode = *(MI_SYS_FrameScanMode_e *)((int)pvVar7 + 0x2c);
    bufinfo->stFrameData.eFieldType = *(MI_SYS_FieldType_e *)((int)pvVar7 + 0x30);
    uVar1 = SUB_BUF_ALLOCATOR_Subbufvalidwidth(subbufhd);
    bufinfo->stFrameData.u16Width = (MI_U16)uVar1;
    uVar1 = SUB_BUF_ALLOCATOR_Subbufvalidheight(subbufhd);
    bufinfo->stFrameData.u16Height = (MI_U16)uVar1;
    MVar2 = MI_VDISP_IMPL_VdispImplCalFrameSize(bufinfo->stFrameData.ePixelFormat, bufinfo->stFrameData.u16Width,(MI_U16)uVar1);
    bufinfo->stFrameData.u32BufSize = MVar2;
    paVar10 = bufinfo->stFrameDataMultiPlane.stSubPlanes[0].pVirAddr;
    for (iVar8 = 0; iVar8 < (int)uVar9; iVar8 = iVar8 + 1)
    {
        paVar10[0xc] = (MI_PTR)subbufhd->buf->bufplane[iVar8].stride;
        uVar1 = (*pSVar6->pixel_offset)(pSVar6,subbufhd->suballcinfo->x,subbufhd->suballcinfo->y);
        *pMVar4 = pSVar6->paddr + uVar1;
        pMVar4[1] = 0;
        pMVar4 = pMVar4 + 2;
        pvVar3 = (MI_PTR)0x0;
        if (subbufhd->buf->bufplane[iVar8].vaddr != NULL)
            pvVar3 = (MI_PTR)((int)pSVar6->vaddr + uVar1);
        pSVar6 = pSVar6 + 1;
        paVar10[0] = pvVar3;
        paVar10 = paVar10 + 1;
    }
}

void MI_VDISP_IMPL_InitBufHeadFromBufInfo(sba_bufhead_t *bufhd, MI_SYS_BufInfo_t *bufinfo, long long unsigned int u64pts, unsigned int pts_tolerance)
{
    unsigned long uVar1;

    void **paVar2;
    MI_SYS_PixelFormat_e MVar3;
    SbaPlane_t *pSVar4;
    int iVar5;
    MI_U32 *pMVar6;
    uVar1 = _MI_VDISP_IMPL_GetBufPlaneNum(bufinfo->stFrameData.ePixelFormat);
    bufhd->u64pts = u64pts;
    bufhd->priv = bufinfo;
    bufhd->type = E_VIDSP_BUF_TYPE_NORMAL;
    bufhd->planenum = uVar1;
    bufhd->width = (u32)bufinfo->stFrameData.u16Width;
    bufhd->height = (u32)bufinfo->stFrameData.u16Height;
    MVar3 = bufinfo->stFrameData.ePixelFormat;
    bufhd->pts_tolerance = pts_tolerance;
    bufhd->ePixelFormat = MVar3;
    paVar2 = bufinfo->stFrameDataMultiPlane.stSubPlanes[0].pVirAddr;
    pSVar4 = bufhd->bufplane;
    pMVar6 = bufinfo->stFbcData.u32Stride;
    for (iVar5 = 0; iVar5 < (int)uVar1; iVar5 = iVar5 + 1)
    {
        pSVar4->paddr = *pMVar6;
        pSVar4->vaddr = paVar2[0];
        pSVar4->stride = (unsigned long)paVar2[0xc];
        paVar2 = paVar2 + 1;
        pSVar4 = pSVar4 + 1;
        pMVar6 = pMVar6 + 2;
    }
    MVar3 = bufinfo->stFrameData.ePixelFormat;
    if (MVar3 == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
    {
        bufhd->bufplane[0].pixel_offset = _MI_VDISP_IMPL_PixelOffsetYuv422Yuyv;
    }
    else
    {
        if (MVar3 != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
        {
            MI_SYS_Proc_BugOn(0x84d);
            return;
        }
        bufhd->bufplane[0].pixel_offset = _MI_VDISP_IMPL_PixelOffsetYuv420Y;
        bufhd->bufplane[1].pixel_offset = _MI_VDISP_IMPL_PixelOffsetYuv420Uv;
    }
}

MI_SYS_BufInfo_t *MI_VDISP_IMPL_GetBufInfoFromBufhead(sba_bufhead_t *bufhd)
{
    return bufhd->priv;
}

static void _MI_VDISP_IMPL_InitClrFmt(void)
{
    CAM_OS_SET_BIT(0, (void *)&g_vdispClrFmtMap);
    CAM_OS_SET_BIT(0xb, (void *)&g_vdispClrFmtMap);
}

MI_S32 MI_VDISP_IMPL_Init(void)
{
    static MI_BOOL s_brecord[4][64];
    static MI_U8 s_brecordDir[4][64][128];
    int iVar2;
    int iVar3;
    u32 uVar4;
    MI_BOOL *pMVar5;
    MI_S32 MVar6;
    vdisp_module_t *pvVar7;
    struct CamOsListHead_t *pList;
    int iVar8;
    MI_U8 *pMVar9;
    struct CamOsListHead_t *pList_00;

    MI_U8(*paaMVar10) [64] [128];
    MI_COMMON_RgnsubHandle_t *p0;
    int iVar11;
    MI_U8(*paMVar12) [128];
    MI_U8(*paaMVar13) [64] [128];
    if (_vdisp_module.binited == 0) /* else it is in use */
        CamOsTsemInit(&g_moduleSem,1);
    DBG_ENTER(2146, "Vdisp Module Init\n");
    CamOsTsemDown(&g_moduleSem);
    if (_vdisp_module.binited == 0)
    {
        iVar2 = SUB_BUF_ALLOCATOR_Init();
        if (iVar2 < 0)
        {
            MVar6 = MI_VDISP_ERR_FAIL;
            DBG_ERR(2159, "VDISP IMPL: subbuf allocator init fail\n");
        }
        else
        {
            VDISP_CUSTOM_ALLOCATOR_AllcatorInit();
            paaMVar10 = s_brecordDir;
            iVar8 = -0x14;
            paaMVar13 = s_brecordDir;
            iVar2 = 0;
            do
            {
                iVar11 = 0;
                pMVar5 = s_brecord[0] + iVar2;
                paMVar12 = *paaMVar13;
                pMVar9 = _vdisp_module.dev[0].astInputChnRes[0].record.dump_dir + iVar8 + 0x14;
                do
                {
                    iVar11 = iVar11 + 1;
                    *pMVar5 = ((vdisp_record_meta_t *)(pMVar9 + -0x14))->bRecord;
                    iVar3 = CamOsStrlen((char *)pMVar9);
                    CamOsStrncpy((char *)paMVar12,(char *)pMVar9,iVar3 + 1);
                    paMVar12 = paMVar12 + 1;
                    pMVar5 = pMVar5 + 1;
                    pMVar9 = pMVar9 + 0x130;
                } while (iVar11 != 0x40);
                iVar2 = iVar2 + 0x40;
                paaMVar13 = (MI_U8 (*) [64] [128])((int)paaMVar13 + 0x2000);
                iVar8 = iVar8 + 0x5330;
            } while (iVar2 != 0x100);
            iVar8 = 0;
            CamOsMemset(&_vdisp_module,0,0x14cc8);
            iVar2 = -0x14;
            do
            {
                iVar11 = 0;
                pMVar9 = _vdisp_module.dev[0].astInputChnRes[0].record.dump_dir + iVar2 + 0x14;
                pMVar5 = s_brecord[0] + iVar8;
                paMVar12 = *paaMVar10;
                do
                {
                    iVar11 = iVar11 + 1;
                    ((vdisp_record_meta_t *)(pMVar9 + -0x14))->bRecord = *pMVar5;
                    iVar3 = CamOsStrlen((char *)paMVar12);
                    CamOsStrncpy((char *)pMVar9,(char *)paMVar12,iVar3 + 1);
                    pMVar9 = pMVar9 + 0x130;
                    pMVar5 = pMVar5 + 1;
                    paMVar12 = paMVar12 + 1;
                } while (iVar11 != 0x40);
                iVar8 = iVar8 + 0x40;
                paaMVar10 = (MI_U8 (*) [64] [128])((int)paaMVar10 + 0x2000);
                iVar2 = iVar2 + 0x5330;
            } while (iVar8 != 0x100);
            p0 = g_rgnsubHandle;
            iVar2 = 0;
            pvVar7 = &_vdisp_module;
            do
            {
                pList = &pvVar7->dev[0].chnListHead;
                CamOsMutexInit(&pvVar7->dev[0].mtx);
                pList_00 = &pvVar7->dev[0].astInputChnRes[0].stBufInfoList;
                mi_common_RgnsubInitRgn(p0);
                CAM_OS_INIT_LIST_HEAD(pList);
                iVar8 = 0;
                do
                {
                    CAM_OS_INIT_LIST_HEAD(pList_00);
                    pvVar7->dev[0].astInputChnRes[0].bDrop = 0;
                    pvVar7->dev[0].astInputChnRes[0].bPause = 0;
                    CamOsMutexInit((void **)(pList_00 + 7));
                    CAM_OS_INIT_LIST_HEAD(pList_00 + 1);
                    pList_00 = pList_00 + 0x26;
                    iVar8 = iVar8 + 1;
                    pvVar7 = (vdisp_module_t *)&pvVar7->dev[0].astInputChnRes[0].record;
                } while (iVar8 != 0x41);
                iVar2 = iVar2 + 0x5330;
                p0 = p0 + 1;
                pvVar7 = (vdisp_module_t *)pList;
            } while (iVar2 != 0x14cc0);
            uVar4 = CamOsMemCacheCreate(&_vdisp_module.stRectCache,"vdispRect-cache",0x18,0);
            if (uVar4 == 0)
            {
                _MI_VDISP_IMPL_InitClrFmt();
                MI_VDISP_BLIT_VdispBlitOpen();
                _vdisp_module.binited = 1;
                MVar6 = 0;
            }
            else
            {
                MVar6 = -1;
                DBG_ERR(2206, "create vdispRect-cache is fail\n");
            }
        }
    }
    else
    {
        MVar6 = MI_VDISP_ERR_MOD_INITED;
        DBG_ERR(2152, "VDISP IMPL: inited already\n");
    }
    CamOsTsemUp(&g_moduleSem);
    return MVar6;
}

/* a program that ended cannot disable its channels any more, and a device with enabled ones is not closed */
void MI_VDISP_IMPL_DisableAllInputChannels(void)
{
    MI_U32 i, j;

    if (_vdisp_module.binited == 0)
        return;
    for (i = 0; i < CAM_OS_ARRAY_SIZE(_vdisp_module.dev); i++)
    {
        if (_vdisp_module.dev[i].eDevStatus == E_VDISP_DEVICE_UNINIT)
            continue;
        for (j = 0; j < 64; j++)
        {
            if (_vdisp_module.dev[i].astInputChnRes[j].eChnStatus == E_VDISP_INPUTPORT_ENABLED)
                MI_VDISP_IMPL_DisableInputChannel(i, j);
        }
    }
}

MI_S32 MI_VDISP_IMPL_Exit(void)
{
    int iVar2;
    MI_S32 MVar3;
    CamOsMutex_t *p0;
    CamOsMutex_t *p0_00;
    int iVar4;
    MI_COMMON_RgnsubHandle_t *p0_01;

    DBG_ENTER(2223, "Vdisp Module Exit\n");
    MVar3 = 0;
    if (_vdisp_module.binited != 0)
    {
        iVar2 = 0;
        MI_VDISP_IMPL_CloseDevice(0);
        MI_VDISP_IMPL_CloseDevice(1);
        MI_VDISP_IMPL_CloseDevice(2);
        MI_VDISP_IMPL_CloseDevice(3);
        CamOsTsemDown(&g_moduleSem);
        do
        {
            if (_vdisp_module.dev[iVar2].eDevStatus != E_VDISP_DEVICE_UNINIT)
            {
                MVar3 = MI_VDISP_ERR_DEV_NOT_CLOSE;
                DBG_ERR(2244, "Device %d not closed\n", iVar2);
                goto LAB_6000488a;
            }
            iVar2 = iVar2 + 1;
        } while (iVar2 != 4);
        iVar2 = SUB_BUF_ALLOCATOR_Deinit();
        if (iVar2 < 0)
        {
            MVar3 = MI_VDISP_ERR_FAIL;
            DBG_ERR(2252, "Sub buf allocator deinit fail\n");
        LAB_6000488a:
            CamOsTsemUp(&g_moduleSem);
        }
        else
        {
            VDISP_CUSTOM_ALLOCATOR_AllcatorDeinit();
            p0_00 = &_vdisp_module.dev[0].mtx;
            p0_01 = g_rgnsubHandle;
            iVar2 = 0;
            do
            {
                iVar4 = 0;
                p0 = p0_00 + -0x1445;
                do
                {
                    iVar4 = iVar4 + 1;
                    CamOsMutexDestroy(p0);
                    p0 = p0 + 0x4c;
                } while (iVar4 != 0x41);
                iVar2 = iVar2 + 0x5330;
                CamOsMutexDestroy(p0_00);
                mi_common_RgnsubDeinitRgn(p0_01);
                p0_00 = p0_00 + 0x14cc;
                p0_01 = p0_01 + 1;
            } while (iVar2 != 0x14cc0);
            MVar3 = 0;
            CamOsMemCacheDestroy(&_vdisp_module.stRectCache);
            MI_VDISP_BLIT_VdispBlitClose();
            _vdisp_module.binited = 0;
            CamOsTsemUp(&g_moduleSem);
            CamOsTsemDeinit(&g_moduleSem);
        }
    }
    return MVar3;
}

MI_S32 MI_VDISP_IMPL_OpenDevice(MI_VDISP_DEV DevId)
{
    MI_VDISP_IMPL_ModDbgParams_t *pMVar1;
    void * (*p_Var3)(mi_sys_ModuleDevInfo_t *, void *, void *, CamProcEntry_t *);
    mi_sys_ModuleDevInfo_t *p0;
    CamProcEntry_t *pCVar6;
    MI_SYS_DRV_HANDLE pvVar7;
    MI_S32 MVar8;
    MI_VDISP_IMPL_DevRes_t *dev;
    struct CamOsListHead_t *pCVar9;
    int iVar10;
    CamOsMutex_t *p0_00;

    DBG_ENTER(2290, "Vdisp Open device %d\n", DevId);
    if (3 < (u32)DevId)
    {
        DBG_ERR(2295, "Invalid Device Id\n");
        return MI_VDISP_ERR_INVALID_DEVID;
    }
    CamOsTsemDown(&g_moduleSem);
    if (_vdisp_module.binited == 0)
    {
        MVar8 = MI_VDISP_ERR_MOD_NOT_INIT;
        DBG_ERR(2303, "Module not inited\n");
    }
    else
    {
        p0_00 = &_vdisp_module.dev[DevId].mtx;
        pCVar9 = &_vdisp_module.dev[DevId + -1].chnListHead;
        CamOsMutexLock(p0_00);
        if (_vdisp_module.dev[DevId].eDevStatus == E_VDISP_DEVICE_UNINIT)
        {
            _vdisp_module.dev[DevId].prev_buf = NULL;
            _vdisp_module.dev[DevId].prev_buf_map = 0;
            _vdisp_module.dev[DevId].u64next_stc = 0;
            CamOsAtomicSet(&_vdisp_module.dev[DevId].allocator_cnt,0);
            iVar10 = 0;
            do
            {
                *(int *)(pCVar9 + 0x21) = iVar10;
                *(u32 *)((int)(pCVar9 + 0x21) + 4) = 0;
                iVar10 = iVar10 + 1;
                pCVar9[0x20].pNext = (struct CamOsListHead_t *)0xe;
                *(MI_VDISP_DEV *)((int)(pCVar9 + 0x20) + 4) = DevId;
                *(u32 *)((int)(pCVar9 + 0x22) + 4) = 0xffffffff;
                pCVar9[0x25].pNext = 0;
                *(u32 *)((int)(pCVar9 + 0x25) + 4) = 0;
                pCVar9 = pCVar9 + 0x26;
            } while (iVar10 != 0x40);
            _vdisp_module.dev[DevId].outputport.outputport.eModId = E_MI_MODULE_ID_VDISP;
            _vdisp_module.dev[DevId].outputport.outputport.u32DevId = DevId;
            _vdisp_module.dev[DevId].outputport.outputport.u32ChnId = 0;
            _vdisp_module.dev[DevId].outputport.outputport.u32PortId = 0;
            _vdisp_module.dev[DevId].outputport.u64SendOk = 0;
            iVar10 = SUB_BUF_ALLOCATOR_Bufqinit(&_vdisp_module.dev[DevId].bufqueue);
            if (iVar10 < 0)
            {
                DBG_ERR(2342, "sub buf allocator bufq init fail\n");
            }
            else
            {
                p0 = CamOsMemAlloc(0x3a8);
                if (p0 == NULL)
                {
                    DBG_ERR(2351, "fail to alloc mem\n");
                    CamOsMutexUnlock(p0_00);
                    CamOsTsemUp(&g_moduleSem);
                    return MI_VDISP_ERR_FAIL;
                }
                CamOsMemset(p0,0,0x3a8);
                p0->u8DevInputPortNum = 1;
                p0->u8DevOutputPortNum = 1;
                p0->u8DevPassNum = 1;
                dev = _vdisp_module.dev + DevId;
                p0->eModuleId = E_MI_MODULE_ID_VDISP;
                p0->u8ThreadPriority = 'b';
                p0->u8DevId = (MI_U8)DevId;
                p0->u16DevChnNum = 0x40;
                _vdisp_module.dev[DevId].passOps[0].OnBindInputPortPost = _MI_VDISP_IMPL_OnBindInputPort;
                _vdisp_module.dev[DevId].passOps[0].OnBindOutputPortPost = _MI_VDISP_IMPL_OnBindOutputPort;
                _vdisp_module.dev[DevId].passOps[0].OnUnBindInputPort = _MI_VDISP_IMPL_OnUnBindInputPort;
                _vdisp_module.dev[DevId].passOps[0].OnUnBindOutputPort = _MI_VDISP_IMPL_OnUnBindOutputPort;
                _vdisp_module.dev[DevId].passOps[0].force_accept_multi_inputtsk_count = 0x100;
                _vdisp_module.dev[DevId].passOps[0].NeedIndividualWorkThread = _MI_VDISP_IMPL_NeedIndividualWorkThread;
                _vdisp_module.dev[DevId].passOps[0].BarrierAsyncOutputTask = _MI_VDISP_IMPL_BarrierAsyncOutputTask;
                _vdisp_module.dev[DevId].passOps[0].EnqueueAsyncOutputTask = MI_VDISP_IMPL_VdispEnqueueAsyncOutputTask;
                _vdisp_module.dev[DevId].passOps[0].OnPollingAsyncOutputTaskConfig = _MI_VDISP_IMPL_OnPollingAsyncOutputTaskConfig;
                _vdisp_module.dev[DevId].passOps[0].OnPrepareAsyncOutputTaskMetaInfo = MI_VDISP_IMPL_VdispOnPrepareAsyncOutputTaskMetaInfo;
                _vdisp_module.dev[DevId].passOps[0].DequeueOutputTask = MI_VDISP_IMPL_VdispDequeueOutputTask ;
                _vdisp_module.dev[DevId].passOps[0].CheckOutputTaskStatus = MI_VDISP_IMPL_VdispCheckOutputTaskStatus;
                _vdisp_module.dev[DevId].passOps[0].BarrierInputTask = MI_VDISP_IMPL_VdispBarrierInputTask;
                _vdisp_module.dev[DevId].passOps[0].EnqueueInputTask = MI_VDISP_IMPL_VdispEnqueueInputTask;
                _vdisp_module.dev[DevId].passOps[0].CheckInputTaskStatus = MI_VDISP_IMPL_VdispCheckInputTaskStatus;
                _vdisp_module.dev[DevId].passOps[0].OnGetInputPortBindCapability = MI_VDISP_IMPL_VdispOnGetInputPortBindCapability;
                _vdisp_module.dev[DevId].passOps[0].OnGetOutputPortBindCapability = MI_VDISP_IMPL_VdispOnGetOutputPortBindCapability;
                _vdisp_module.dev[DevId].passOps[0].OnPreProcessInputTask = MI_VDISP_IMPL_VdispOnPreProcessInputTask;
                _vdisp_module.dev[DevId].passOps[0].DequeueInputTask = MI_VDISP_IMPL_VdispDequeueInputTask;
                _vdisp_module.dev[DevId].passOps[0].OnInputPortFrcChanged = MI_VDISP_IMPL_OnInputPortFrcChanged;
                CamOsMemcpy(p0->astDevPassOps,dev,0xe0);
                gp_stModDbgParams->pstVdispProcfsOps->SUB_BUF_ALLOCATOR_DumpbufQ = SUB_BUF_ALLOCATOR_DumpbufQ;
                pMVar1 = gp_stModDbgParams;
                gp_stModDbgParams->pstVdispProcfsOps->MI_VDISP_IMPL_EnableInputChannel = MI_VDISP_IMPL_EnableInputChannel;
                pMVar1->pstVdispProcfsOps->MI_VDISP_IMPL_DisableInputChannel = MI_VDISP_IMPL_DisableInputChannel;
                p_Var3 = g_mi_sys_internal_apis.mi_sys_RegisterDev;
                pMVar1->pstVdispProcfsOps->MI_VDISP_IMPL_GetInputChannelAttr = MI_VDISP_IMPL_GetInputChannelAttr;
                pMVar1->pstVdispProcfsOps->MI_VDISP_IMPL_SetInputChannelAttr = MI_VDISP_IMPL_SetInputChannelAttr;
                pMVar1->pstVdispProcfsOps->MI_VDISP_IMPL_StartDev = MI_VDISP_IMPL_StartDev;
                pMVar1->pstVdispProcfsOps->MI_VDISP_IMPL_StopDev = MI_VDISP_IMPL_StopDev;
                pCVar6 = MI_DEVICE_GetSelfDir_vdisp();
                pvVar7 = (*p_Var3)(p0,dev,pMVar1,pCVar6);
                _vdisp_module.dev[DevId].devhandle = pvVar7;
                if (pvVar7 == (MI_SYS_DRV_HANDLE)0x0)
                {
                    DBG_ERR(2424, "Register Module Device fail\n");
                    CamOsMemRelease(p0);
                }
                else
                {
                    iVar10 = dev - _vdisp_module.dev;
                    CamOsAtomicSet(&g_timer[iVar10].due1,0);
                    CamOsAtomicSet(&g_timer[iVar10].due2,0);
                    g_mi_sys_internal_apis.mi_sys_RegisterHwTimer (_vdisp_module.dev[DevId].devhandle,MI_VDISP_IMPL_HwTimerInputTaskHandler,dev, 0xffffffff,&g_timer[DevId].sysHwTimerInputTaskHandle);
                    g_mi_sys_internal_apis.mi_sys_RegisterHwTimer (_vdisp_module.dev[DevId].devhandle,MI_VDISP_IMPL_HwTimerOutputTaskHandler,dev, 0xffffffff,&g_timer[DevId].sysHwTimerOutputTaskHandle);
                    g_mi_sys_internal_apis.mi_sys_SetMaxEnqueueTasks (_vdisp_module.dev[DevId].devhandle,0,0,(int)vdisp_bufq_depth);
                    CamOsMemRelease(p0);
                    iVar10 = _MI_VDISP_IMPL_InitInputportsAllocator(dev);
                    if (-1 < iVar10)
                    {
                        MVar8 = 0;
                        CamOsMutexUnlock(p0_00);
                        _vdisp_module.dev[DevId].eDevStatus = E_VDISP_DEVICE_INIT;
                        goto LAB_600040c0;
                    }
                    DBG_ERR(2448, "Set inputport allocator fail\n");
                    g_mi_sys_internal_apis.mi_sys_UnRegisterDev(_vdisp_module.dev[DevId].devhandle);
                }
            }
            MVar8 = MI_VDISP_ERR_FAIL;
        }
        else
        {
            MVar8 = MI_VDISP_ERR_DEV_OPENED;
            DBG_ERR(2313, "Device Opened already\n");
        }
        CamOsMutexUnlock(p0_00);
    }
LAB_600040c0:
    CamOsTsemUp(&g_moduleSem);
    return MVar8;
}

MI_S32 MI_VDISP_IMPL_CloseDevice(MI_VDISP_DEV DevId)
{
    vdisp_device_status_e vVar2;
    struct CamOsListHead_t *pCVar3;
    struct CamOsListHead_t *pCVar4;
    MI_S32 MVar5;
    CamOsMutex_t *p0;
    int iVar6;
    MI_VDISP_IMPL_DevRes_t *pstDevRes;

    DBG_INFO(2472, "Vdisp Close device %d\n", DevId);
    if ((u32)DevId < 4)
    {
        CamOsTsemDown(&g_moduleSem);
        if (_vdisp_module.binited == 0)
        {
            MVar5 = MI_VDISP_ERR_MOD_NOT_INIT;
            DBG_ERR(2485, "Module not init\n");
        }
        else
        {
            pCVar4 = &_vdisp_module.dev[DevId + -1].chnListHead;
            if (_vdisp_module.dev[DevId].eDevStatus == E_VDISP_DEVICE_UNINIT)
            {
                MVar5 = -1;
                DBG_INFO(2500, "Device already stopped\n");
            }
            else
            {
                CamOsTsemUp(&g_moduleSem);
                p0 = &_vdisp_module.dev[DevId].mtx;
                MI_VDISP_IMPL_StopDev(DevId);
                CamOsTsemDown(&g_moduleSem);
                CamOsMutexLock(p0);
                vVar2 = _vdisp_module.dev[DevId].eDevStatus;
                if ((vVar2 & ~E_VDISP_DEVICE_START) == E_VDISP_DEVICE_INIT)
                {
                    iVar6 = 0;
                    pCVar3 = pCVar4;
                    do
                    {
                        if ((*(int *)((int)(pCVar3 + 0x1f) + 4) == 2) && (vVar2 != E_VDISP_DEVICE_STOP))
                        {
                            MVar5 = MI_VDISP_ERR_PORT_NOT_DISABLE;
                            DBG_ERR(2519, "Inputport %d is still enabled\n", iVar6);
                            goto LAB_600046a4;
                        }
                        iVar6 = iVar6 + 1;
                        pCVar3 = pCVar3 + 0x26;
                    } while (iVar6 != 0x40);
                    iVar6 = 0;
                    do
                    {
                        if (*(int *)((int)(pCVar4 + 0x1f) + 4) != 0)
                            *(u32 *)((int)(pCVar4 + 0x1f) + 4) = 0;
                        iVar6 = iVar6 + 1;
                        pCVar4 = pCVar4 + 0x26;
                    } while (iVar6 != 0x40);
                    if (_vdisp_module.dev[DevId].devhandle == (MI_SYS_DRV_HANDLE)0x0)
                        MI_SYS_Proc_BugOn(0x9e7);
                    pstDevRes = _vdisp_module.dev + DevId;
                    _vdisp_module.dev[DevId].eDevStatus = E_VDISP_DEVICE_CLOSING;
                    MI_VDISP_IMPL_ClearAllChn(pstDevRes);
                    CamOsMutexUnlock(p0);
                    CamOsTsemUp(&g_moduleSem);
                    CamOsSmpMemoryBarrier();
                    g_mi_sys_internal_apis.mi_sys_UnRegisterDev(_vdisp_module.dev[DevId].devhandle);
                    _MI_VDISP_IMPL_Ondevclose(pstDevRes);
                    CamOsTsemDown(&g_moduleSem);
                    CamOsMutexLock(p0);
                    g_mi_sys_internal_apis.mi_sys_UnRegisterHwTimer (_vdisp_module.dev[DevId].devhandle,g_timer[DevId].sysHwTimerOutputTaskHandle);
                    g_mi_sys_internal_apis.mi_sys_UnRegisterHwTimer (_vdisp_module.dev[DevId].devhandle,g_timer[DevId].sysHwTimerInputTaskHandle);
                    _MI_VDISP_IMPL_DeinitInputportsAllocator(pstDevRes);
                    SUB_BUF_ALLOCATOR_Bufqdestroy(&_vdisp_module.dev[DevId].bufqueue);
                    iVar6 = CamOsAtomicRead(&_vdisp_module.dev[DevId].allocator_cnt);
                    if (iVar6 != 0)
                        MI_SYS_Proc_BugOn(0xa07);
                    MVar5 = 0;
                    _vdisp_module.dev[DevId].eDevStatus = E_VDISP_DEVICE_UNINIT;
                }
                else
                {
                    MVar5 = MI_VDISP_ERR_DEV_NOT_STOP;
                    DBG_ERR(2508, "Device not stopped: %d\n", _vdisp_module.dev[DevId].eDevStatus);
                }
            LAB_600046a4:
                CamOsMutexUnlock(p0);
            }
        }
        CamOsTsemUp(&g_moduleSem);
    }
    else
    {
        MVar5 = MI_VDISP_ERR_INVALID_DEVID;
        DBG_ERR(2477, "Invalid DevId=%d\n", DevId);
    }
    return MVar5;
}

MI_S32 MI_VDISP_IMPL_SetOutputPortAttr(MI_VDISP_DEV DevId, MI_VDISP_PORT PortId, MI_VDISP_OutputPortAttr_t *pstOutputPortAttr)
{
    int iVar2;
    u32 *puVar4;
    u32 uVar5;
    CamOsMutex_t *p0;
    MI_S32 MVar6;
    struct CamOsListHead_t *pCVar7;
    int iVar8;

    DBG_INFO(2590, "Vdisp Set Outputport: dev=%d, PortId=%d, (cl=%08x, fmt=%d, pts=%lld, fr=%d, w=%d, h=%d)\n", DevId, PortId, pstOutputPortAttr->u32BgColor, pstOutputPortAttr->ePixelFormat, pstOutputPortAttr->u64pts, pstOutputPortAttr->u32FrmRate, pstOutputPortAttr->u32Width, pstOutputPortAttr->u32Height);
    if (3 < (u32)DevId)
    {
        DBG_ERR(2597, "Invalid DevId=%d\n", DevId);
        return MI_VDISP_ERR_INVALID_DEVID;
    }
    if (PortId != 0)
    {
        DBG_ERR(2603, "Invalid PortId=%d\n", PortId);
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    }
    CamOsTsemDown(&g_moduleSem);
    if (_vdisp_module.binited == 0)
    {
        MVar6 = MI_VDISP_ERR_MOD_NOT_INIT;
        DBG_ERR(2611, "Module not inited\n");
        goto LAB_60004a52;
    }
    p0 = &_vdisp_module.dev[DevId].mtx;
    CamOsMutexLock(p0);
    pCVar7 = &_vdisp_module.dev[DevId + -1].chnListHead;
    if (_vdisp_module.dev[DevId].eDevStatus == E_VDISP_DEVICE_UNINIT)
    {
        MVar6 = MI_VDISP_ERR_DEV_NOT_OPEN;
        DBG_ERR(2621, "device %d not open\n", DevId);
    }
    else
    {
        iVar8 = 0;
        do
        {
            if (((*(int *)((int)(pCVar7 + 0x1f) + 4) == 2) || (*(int *)((int)(pCVar7 + 0x1f) + 4) == 4)) && (iVar2 = _MI_VDISP_IMPL_CheckInoutCompatible ((MI_VDISP_InputChnAttr_t *)(pCVar7 + 0x1d),pstOutputPortAttr), iVar2 == 0))
            {
                DBG_ERR(2636, "Attr not compatible with inputport %d\n", iVar8);
                goto LAB_60004af6;
            }
            iVar8 = iVar8 + 1;
            pCVar7 = pCVar7 + 0x26;
        } while (iVar8 != 0x10);
        iVar8 = _MI_VDISP_IMPL_IsSupPixelFmt(pstOutputPortAttr->ePixelFormat);
        if (iVar8 == 0)
        {
            MVar6 = MI_VDISP_ERR_NOT_SUPPORT;
            DBG_ERR(2644, "Not supported pixel format\n");
        }
        else
        {
            if ((int)(pstOutputPortAttr->u32Width << 0x1f) < 0)
            {
                DBG_ERR(2651, "Output width is not 2 aligment\n");
            }
            else
            {
                if ((pstOutputPortAttr->ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420) || (-1 < (int)(pstOutputPortAttr->u32Height << 0x1f)))
                {
                    puVar4 = CamOsMemCacheAlloc(&_vdisp_module.stRectCache);
                    if (puVar4 == NULL)
                    {
                        MVar6 = MI_VDISP_ERR_NOMEM;
                        DBG_ERR(2667, "fail to alloc mem\n");
                    }
                    else
                    {
                        *puVar4 = 0;
                        puVar4[1] = 0;
                        puVar4[2] = pstOutputPortAttr->u32Width - 1;
                        puVar4[3] = pstOutputPortAttr->u32Height - 1;
                        CAM_OS_LIST_ADD_TAIL((struct CamOsListHead_t *)(puVar4 + 4), &_vdisp_module.dev[DevId].astInputChnRes[0x40].rectListHead);
                        _vdisp_module.dev[DevId].astInputChnRes[0x40].u16ChnId = 0x40;
                        _vdisp_module.dev[DevId].astInputChnRes[0x40].pstDevRes = &_vdisp_module.dev[DevId];
                        _vdisp_module.dev[DevId].astInputChnRes[0x40].stOrginalRect.x1 = 0;
                        _vdisp_module.dev[DevId].astInputChnRes[0x40].stOrginalRect.y1 = 0;
                        _vdisp_module.dev[DevId].astInputChnRes[0x40].stOrginalRect.x2 = puVar4[2];
                        _vdisp_module.dev[DevId].astInputChnRes[0x40].stOrginalRect.y2 = puVar4[3];
                        _vdisp_module.dev[DevId].astInputChnRes[0x40].pstInputChnAttr.u32OutX = 0;
                        _vdisp_module.dev[DevId].astInputChnRes[0x40].pstInputChnAttr.u32OutY = 0;
                        _vdisp_module.dev[DevId].astInputChnRes[0x40].pstInputChnAttr.u32OutWidth = pstOutputPortAttr->u32Width;
                        _vdisp_module.dev[DevId].astInputChnRes[0x40].pstInputChnAttr.u32OutHeight = pstOutputPortAttr->u32Height;
                        CAM_OS_LIST_ADD_TAIL(&_vdisp_module.dev[DevId].astInputChnRes[0x40].node, &_vdisp_module.dev[DevId].chnListHead);
                        g_mi_sys_internal_apis.mi_sys_EnsureOutportBkRefFifoDepth (_vdisp_module.dev[DevId].devhandle,0,0,0,1);
                        CamOsMemcpy(&_vdisp_module.dev[DevId].outputport.attr,pstOutputPortAttr,0x20);
                        if (pstOutputPortAttr->u32FrmRate == 0)
                        {
                            uVar5 = 10000000;
                        }
                        else
                            uVar5 = ((u32)(1000000) / (u32)(pstOutputPortAttr->u32FrmRate));
                        *(u32 *)&_vdisp_module.dev[DevId].outputport.interval = uVar5;
                        *(u32 *)((int)&_vdisp_module.dev[DevId].outputport.interval + 4) = 0;
                        _vdisp_module.dev[DevId].outputport.binited = 1;
                        MVar6 = 0;
                    }
                    goto LAB_60004aa0;
                }
                DBG_ERR(2659, "Output height is not 2 aligment\n");
            }
        LAB_60004af6:
            MVar6 = MI_VDISP_ERR_ILLEGAL_PARAM;
        }
    }
LAB_60004aa0:
    CamOsMutexUnlock(p0);
LAB_60004a52:
    CamOsTsemUp(&g_moduleSem);
    return MVar6;
}

MI_S32 MI_VDISP_IMPL_GetOutputPortAttr(MI_VDISP_DEV DevId, MI_VDISP_PORT PortId, MI_VDISP_OutputPortAttr_t *pstOutputPortAttr)
{
    MI_U64 MVar1;
    MI_SYS_PixelFormat_e MVar3;
    MI_U32 MVar4;
    MI_U32 MVar5;
    u32 uVar6;
    MI_S32 MVar7;
    CamOsMutex_t *p0;

    DBG_INFO(2717, "Vdisp Get Outputport: dev=%d, port=%d\n", DevId, PortId);
    if ((u32)DevId < 4)
    {
        if (PortId == 0)
        {
            CamOsTsemDown(&g_moduleSem);
            if (_vdisp_module.binited == 0)
            {
                MVar7 = MI_VDISP_ERR_MOD_NOT_INIT;
                DBG_ERR(2736, "Module not inited\n");
            }
            else
            {
                p0 = &_vdisp_module.dev[DevId].mtx;
                CamOsMutexLock(p0);
                if (_vdisp_module.dev[DevId].outputport.binited == 0)
                {
                    MVar7 = MI_VDISP_ERR_NOT_CONFIG;
                    DBG_ERR(2746, "Output port not inited\n");
                }
                else
                {
                    MVar3 = _vdisp_module.dev[DevId].outputport.attr.ePixelFormat;
                    MVar1 = _vdisp_module.dev[DevId].outputport.attr.u64pts;
                    uVar6 = *(u32 *)((int)&_vdisp_module.dev[DevId].outputport.attr.u64pts + 4);
                    pstOutputPortAttr->u32BgColor = _vdisp_module.dev[DevId].outputport.attr.u32BgColor;
                    pstOutputPortAttr->ePixelFormat = MVar3;
                    *(int *)&pstOutputPortAttr->u64pts = (int)MVar1;
                    *(u32 *)((int)&pstOutputPortAttr->u64pts + 4) = uVar6;
                    MVar4 = _vdisp_module.dev[DevId].outputport.attr.u32Width;
                    MVar5 = _vdisp_module.dev[DevId].outputport.attr.u32Height;
                    uVar6 = *(u32 *)((u8 *)&_vdisp_module.dev[DevId].outputport.attr + 0x1c);
                    pstOutputPortAttr->u32FrmRate = _vdisp_module.dev[DevId].outputport.attr.u32FrmRate;
                    pstOutputPortAttr->u32Width = MVar4;
                    pstOutputPortAttr->u32Height = MVar5;
                    *(u32 *)((u8 *)pstOutputPortAttr + 0x1c) = uVar6;
                    MVar7 = 0;
                }
                CamOsMutexUnlock(p0);
            }
            CamOsTsemUp(&g_moduleSem);
        }
        else
        {
            MVar7 = MI_VDISP_ERR_ILLEGAL_PARAM;
            DBG_ERR(2728, "Invalid PortId=%d\n", PortId);
        }
    }
    else
    {
        MVar7 = MI_VDISP_ERR_INVALID_DEVID;
        DBG_ERR(2722, "Invalid DevId=%d\n", DevId);
    }
    return MVar7;
}

MI_S32 MI_VDISP_IMPL_MoveToTop(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId)
{
    MI_S32 MVar3;
    CamOsMutex_t *p0;

    if (3 < (u32)DevId)
    {
        DBG_ERR(2768, "Illegal DevId=%d\n", DevId);
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    }
    if (0x3f < (u32)ChnId)
    {
        DevId = ChnId;
        DBG_ERR(2774, "Illegal ChnId=%d\n", DevId);
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    }
    CamOsTsemDown(&g_moduleSem);
    if (_vdisp_module.binited == 0)
    {
        MVar3 = MI_VDISP_ERR_MOD_NOT_INIT;
        DBG_ERR(2782, "Module not inited\n");
        goto LAB_60004f0e;
    }
    p0 = &_vdisp_module.dev[DevId].mtx;
    CamOsMutexLock(p0);
    if (_vdisp_module.dev[DevId].eDevStatus == E_VDISP_DEVICE_UNINIT)
    {
        MVar3 = MI_VDISP_ERR_DEV_NOT_OPEN;
        DBG_ERR(2792, "Device is not open\n");
    }
    else
    {
        if (ChnId < 0x10)
        {
            DBG_WRN(2798, "This no support set as the top_window\n");
        }
        else
        {
            if ((u32)_vdisp_module.dev[DevId].astInputChnRes[ChnId].u16ChnId == ChnId)
            {
                MVar3 = 0;
                MI_VDISP_IMPL_TopWindow(_vdisp_module.dev[DevId].astInputChnRes + ChnId);
                goto LAB_60004f5a;
            }
            DBG_WRN(2810, "window is not exist \n");
        }
        MVar3 = MI_VDISP_ERR_FAIL;
    }
LAB_60004f5a:
    CamOsMutexUnlock(p0);
LAB_60004f0e:
    CamOsTsemUp(&g_moduleSem);
    return MVar3;
}

MI_S32 MI_VDISP_IMPL_SetInputChannelAttr(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId, MI_VDISP_InputChnAttr_t *pstInputChnAttr)
{
    int iVar2;
    unsigned long uVar4;
    CamOsMutex_t *p0;
    MI_S32 MVar7;
    sba_buf_queue_t *bufq;
    MI_VDISP_IMPL_InputChnRes_t *p0_00;

    DBG_INFO(2825, "Vdisp Set Inputport: dev=%d, ChnId=%d, (x=%d, y=%d, w=%d, h=%d, frn=%d)\n", DevId, ChnId, pstInputChnAttr->u32OutX, pstInputChnAttr->u32OutY, pstInputChnAttr->u32OutWidth, pstInputChnAttr->u32OutHeight, pstInputChnAttr->s32IsFreeRun);
    if (3 < (u32)DevId)
    {
        DBG_ERR(2832, "Invalid DevId=%d\n", DevId);
        return MI_VDISP_ERR_INVALID_DEVID;
    }
    if (0x3f < (u32)ChnId)
    {
        DBG_ERR(2838, "Invalid ChnId=%d\n", ChnId);
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    }
    CamOsTsemDown(&g_moduleSem);
    if (_vdisp_module.binited == 0)
    {
        MVar7 = MI_VDISP_ERR_MOD_NOT_INIT;
        DBG_ERR(2846, "Module not inited\n");
        goto LAB_60002060;
    }
    p0 = &_vdisp_module.dev[DevId].mtx;
    CamOsMutexLock(p0);
    if (_vdisp_module.dev[DevId].eDevStatus == E_VDISP_DEVICE_UNINIT)
    {
        MVar7 = MI_VDISP_ERR_DEV_NOT_OPEN;
        DBG_ERR(2857, "device %d not open\n", DevId);
    }
    else
    {
        if ((_vdisp_module.dev[DevId].outputport.binited == 0) || (iVar2 = _MI_VDISP_IMPL_CheckInoutCompatible (pstInputChnAttr,&_vdisp_module.dev[DevId].outputport.attr), iVar2 != 0))
        {
            if (0x2f < ChnId - 0x10U)
            {
                iVar2 = _MI_VDISP_IMPL_CheckInputportattr(_vdisp_module.dev + DevId,ChnId,pstInputChnAttr);
                if ((iVar2 == 0) || (MVar7 = _MI_VDISP_IMPL_CheckInputAlignment(_vdisp_module.dev + DevId,ChnId), MVar7 == 0) )
                {
                    DBG_ERR(2879, "Attr illegal :[%d, %d,%d,%d]\n", pstInputChnAttr->u32OutX, pstInputChnAttr->u32OutY, pstInputChnAttr->u32OutWidth, pstInputChnAttr->u32OutHeight);
                    goto LAB_60002112;
                }
            }
            if (((int)(pstInputChnAttr->u32OutX << 0x1f) < 0) || ((int)(pstInputChnAttr->u32OutWidth << 0x1f) < 0))
            {
                DBG_ERR(2888, "Output x or w not 2 alignment:x=%d, w=%d\n", pstInputChnAttr->u32OutX, pstInputChnAttr->u32OutWidth);
            }
            else
            {
                if ((_vdisp_module.dev[DevId].outputport.attr.ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420) || ((-1 < (int)(pstInputChnAttr->u32OutHeight << 0x1f) && (-1 < (int)(pstInputChnAttr->u32OutY << 0x1f)))))
                {
                    p0_00 = _vdisp_module.dev[DevId].astInputChnRes + ChnId;
                    CamOsMemcpy(p0_00,pstInputChnAttr,0x14);
                    if (0x2f < ChnId - 0x10U)
                    {
                        bufq = &_vdisp_module.dev[DevId].bufqueue;
                        iVar2 = SUB_BUF_ALLOCATOR_Registersubbuf(bufq,_vdisp_module.dev[DevId].astInputChnRes[ChnId].pstInputChnAttr. u32OutX, _vdisp_module.dev[DevId].astInputChnRes[ChnId].pstInputChnAttr. u32OutY,_vdisp_module.dev[DevId].astInputChnRes[ChnId]. pstInputChnAttr.u32OutWidth, _vdisp_module.dev[DevId].astInputChnRes[ChnId].pstInputChnAttr. u32OutHeight, _vdisp_module.dev[DevId].astInputChnRes[ChnId].sub_buf_id,p0_00);
                        _vdisp_module.dev[DevId].astInputChnRes[ChnId].sub_buf_id = iVar2;
                        DBG_INFO(2910, "register sub buf: %d\n", _vdisp_module.dev[DevId].astInputChnRes[ChnId].sub_buf_id);
                        iVar2 = _vdisp_module.dev[DevId].astInputChnRes[ChnId].sub_buf_id;
                        if (iVar2 < 0)
                        {
                            MVar7 = MI_VDISP_ERR_FAIL;
                            DBG_ERR(2915, "register sub buf fail\n");
                            goto LAB_600020ae;
                        }
                        uVar4 = SUB_BUF_ALLOCATOR_Getnextbufid(bufq,iVar2);
                        _vdisp_module.dev[DevId].astInputChnRes[ChnId].sync_buf_id = uVar4;
                    }
                    if (_vdisp_module.dev[DevId].astInputChnRes[ChnId].eChnStatus == E_VDISP_INPUTPORT_UNINIT)
                        _vdisp_module.dev[DevId].astInputChnRes[ChnId].eChnStatus = E_VDISP_INPUTPORT_INIT;
                    MVar7 = 0;
                    _vdisp_module.dev[DevId].astInputChnRes[ChnId].u16ChnId = (MI_U16)ChnId;
                    goto LAB_600020ae;
                }
                DBG_ERR(2896, "Output y or h not 2 alignment:y=%d, h=%d\n", pstInputChnAttr->u32OutY, pstInputChnAttr->u32OutHeight);
            }
        }
        else
            DBG_ERR(2866, "Attr not compatible with outputport:[%d, %d,%d,%d],[%d,%d]\n", pstInputChnAttr->u32OutX, pstInputChnAttr->u32OutY, pstInputChnAttr->u32OutWidth, pstInputChnAttr->u32OutHeight, _vdisp_module.dev[DevId].outputport.attr.u32Width, _vdisp_module.dev[DevId].outputport.attr.u32Height);
    LAB_60002112:
        MVar7 = MI_VDISP_ERR_ILLEGAL_PARAM;
    }
LAB_600020ae:
    CamOsMutexUnlock(p0);
LAB_60002060:
    CamOsTsemUp(&g_moduleSem);
    return MVar7;
}

MI_S32 MI_VDISP_IMPL_GetInputChannelAttr(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId, MI_VDISP_InputChnAttr_t *pstInputChnAttr)
{
    MI_U32 MVar2;
    MI_U32 MVar3;
    MI_U32 MVar4;
    MI_S32 MVar5;
    CamOsMutex_t *p0;

    DBG_INFO(2941, "Vdisp Get Inputport: dev=%d, ChnId=%d\n", DevId, ChnId);
    if ((u32)DevId < 4)
    {
        if ((u32)ChnId < 0x40)
        {
            CamOsTsemDown(&g_moduleSem);
            if (_vdisp_module.binited == 0)
            {
                MVar5 = MI_VDISP_ERR_MOD_NOT_INIT;
                DBG_ERR(2960, "Module not inited\n");
            }
            else
            {
                p0 = &_vdisp_module.dev[DevId].mtx;
                CamOsMutexLock(p0);
                if (_vdisp_module.dev[DevId].astInputChnRes[ChnId].eChnStatus == E_VDISP_INPUTPORT_UNINIT)
                {
                    MVar5 = MI_VDISP_ERR_NOT_CONFIG;
                    DBG_ERR(2970, "Input port not inited\n");
                }
                else
                {
                    MVar2 = _vdisp_module.dev[DevId].astInputChnRes[ChnId].pstInputChnAttr.u32OutY;
                    MVar3 = _vdisp_module.dev[DevId].astInputChnRes[ChnId].pstInputChnAttr.u32OutWidth;
                    MVar4 = _vdisp_module.dev[DevId].astInputChnRes[ChnId].pstInputChnAttr.u32OutHeight;
                    pstInputChnAttr->u32OutX = _vdisp_module.dev[DevId].astInputChnRes[ChnId].pstInputChnAttr.u32OutX;
                    pstInputChnAttr->u32OutY = MVar2;
                    pstInputChnAttr->u32OutWidth = MVar3;
                    pstInputChnAttr->u32OutHeight = MVar4;
                    MVar5 = 0;
                    pstInputChnAttr->s32IsFreeRun = _vdisp_module.dev[DevId].astInputChnRes[ChnId].pstInputChnAttr.s32IsFreeRun;
                }
                CamOsMutexUnlock(p0);
            }
            CamOsTsemUp(&g_moduleSem);
        }
        else
        {
            MVar5 = MI_VDISP_ERR_ILLEGAL_PARAM;
            DBG_ERR(2952, "Invalid ChnId=%d\n", ChnId);
        }
    }
    else
    {
        MVar5 = MI_VDISP_ERR_INVALID_DEVID;
        DBG_ERR(2946, "Invalid DevId=%d\n", DevId);
    }
    return MVar5;
}

MI_S32 MI_VDISP_IMPL_EnableInputChannel(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId)
{
    int iVar2;
    MI_U32 MVar3;
    u32 uVar4;
    MI_U32 MVar5;
    CamOsMutex_t *p0;
    MI_U32 MVar6;
    MI_S32 MVar7;
    MI_VDISP_IMPL_DevRes_t *dev;
    MI_VDISP_IMPL_InputChnRes_t *inputport;

    DBG_INFO(2989, "Vdisp Enable Inputport: dev=%d, ChnId=%d\n", DevId, ChnId);
    if (3 < (u32)DevId)
    {
        DBG_ERR(2994, "Invalid DevId=%d\n", DevId);
        return MI_VDISP_ERR_INVALID_DEVID;
    }
    if (0x3f < (u32)ChnId)
    {
        DBG_ERR(3000, "Invalid ChnId=%d\n", ChnId);
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    }
    CamOsTsemDown(&g_moduleSem);
    if (_vdisp_module.binited == 0)
    {
        MVar7 = MI_VDISP_ERR_MOD_NOT_INIT;
        DBG_ERR(3008, "Module not inited\n");
        goto LAB_60002b46;
    }
    p0 = &_vdisp_module.dev[DevId].mtx;
    CamOsMutexLock(p0);
    if (_vdisp_module.dev[DevId].astInputChnRes[ChnId].eChnStatus == E_VDISP_INPUTPORT_UNINIT)
    {
        MVar7 = MI_VDISP_ERR_NOT_CONFIG;
        DBG_ERR(3018, "Input chn not inited\n");
    }
    else
    {
        inputport = _vdisp_module.dev[DevId].astInputChnRes + ChnId;
        if ((_vdisp_module.dev[DevId].outputport.binited == 0) || (iVar2 = _MI_VDISP_IMPL_CheckInoutCompatible (&inputport->pstInputChnAttr,&_vdisp_module.dev[DevId].outputport.attr), iVar2 != 0))
        {
            dev = _vdisp_module.dev + DevId;
            if ((ChnId - 0x10U < 0x30) || (iVar2 = _MI_VDISP_IMPL_CheckInputportattr(dev,ChnId,&inputport->pstInputChnAttr), iVar2 != 0))
            {
                DBG_INFO(3047, "enable sub buf: %d\n", _vdisp_module.dev[DevId].astInputChnRes[ChnId].sub_buf_id);
                iVar2 = _vdisp_module.dev[DevId].astInputChnRes[ChnId].sub_buf_id;
                if (-1 < iVar2)
                    SUB_BUF_ALLOCATOR_Enable(&_vdisp_module.dev[DevId].bufqueue,iVar2,1);
                g_mi_sys_internal_apis.mi_sys_EnableChannel (_vdisp_module.dev[DevId].devhandle,(MI_U16)ChnId);
                g_mi_sys_internal_apis.mi_sys_EnableInputPort (_vdisp_module.dev[DevId].devhandle,(MI_U16)ChnId,0,0);
                if (_vdisp_module.dev[DevId].astInputChnRes[ChnId].eChnStatus != E_VDISP_INPUTPORT_ENABLED)
                {
                    if (ChnId - 0x10U < 0x30)
                    {
                        _MI_VDISP_IMPL_EnableOverlay(dev,inputport);
                    }
                    else
                    {
                        uVar4 = *(u32 *)((int)&_vdisp_module.dev[DevId].enabledChnMap + 4);
                        *(u32 *)&_vdisp_module.dev[DevId].enabledChnMap = 1 << (ChnId & 0xffU) | (u32)_vdisp_module.dev[DevId].enabledChnMap;
                        *(u32 *)((int)&_vdisp_module.dev[DevId].enabledChnMap + 4) = 1U >> ((0x20U - ChnId) & 0xff) | 1 << ((ChnId - 0x20U) & 0xff) | uVar4;
                    }
                    _vdisp_module.dev[DevId].astInputChnRes[ChnId].eChnStatus = E_VDISP_INPUTPORT_ENABLED;
                }
                MVar3 = _vdisp_module.dev[DevId].astInputChnRes[ChnId].pstInputChnAttr.u32OutX;
                MVar5 = _vdisp_module.dev[DevId].astInputChnRes[ChnId].pstInputChnAttr.u32OutWidth;
                MVar6 = _vdisp_module.dev[DevId].astInputChnRes[ChnId].pstInputChnAttr.u32OutY;
                _vdisp_module.dev[DevId].astInputChnRes[ChnId].stOrginalRect.x1 = MVar3;
                _vdisp_module.dev[DevId].astInputChnRes[ChnId].stOrginalRect.x2 = (MVar5 + MVar3) - 1;
                MVar3 = _vdisp_module.dev[DevId].astInputChnRes[ChnId].pstInputChnAttr.u32OutHeight;
                _vdisp_module.dev[DevId].astInputChnRes[ChnId].stOrginalRect.y1 = MVar6;
                _vdisp_module.dev[DevId].astInputChnRes[ChnId].pstDevRes = dev;
                _vdisp_module.dev[DevId].astInputChnRes[ChnId].stOrginalRect.y2 = (MVar6 + MVar3) - 1;
                MI_VDISP_IMPL_AddChn(inputport,&_vdisp_module.dev[DevId].chnListHead);
                MVar7 = 0;
                goto LAB_60002b98;
            }
            DBG_ERR(3037, "Attr illegal :[%d, %d,%d,%d]\n", _vdisp_module.dev[DevId].astInputChnRes[ChnId].pstInputChnAttr.u32OutX, _vdisp_module.dev[DevId].astInputChnRes[ChnId].pstInputChnAttr.u32OutY, _vdisp_module.dev[DevId].astInputChnRes[ChnId].pstInputChnAttr.u32OutWidth, _vdisp_module.dev[DevId].astInputChnRes[ChnId].pstInputChnAttr.u32OutHeight) ;
        }
        else
            DBG_ERR(3027, "Input chn attr not compatible with output port\n");
        MVar7 = MI_VDISP_ERR_ILLEGAL_PARAM;
    }
LAB_60002b98:
    CamOsMutexUnlock(p0);
LAB_60002b46:
    CamOsTsemUp(&g_moduleSem);
    return MVar7;
}

MI_S32 MI_VDISP_IMPL_DisableInputChannel(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId)
{
    u32 uVar2;
    void *p0;
    int sub_buf_id;
    u32 uVar3;
    MI_S32 MVar4;
    CamOsMutex_t *p0_00;
    MI_VDISP_IMPL_InputChnRes_t *inputport;
    u32 uVar5;

    DBG_INFO(3106, "Vdisp Disable Inputchn: dev=%d, chn=%d\n", DevId, ChnId);
    if ((u32)DevId < 4)
    {
        if ((u32)ChnId < 0x40)
        {
            CamOsTsemDown(&g_moduleSem);
            if (_vdisp_module.binited == 0)
            {
                MVar4 = MI_VDISP_ERR_MOD_NOT_INIT;
                DBG_ERR(3125, "Module not inited\n");
            }
            else
            {
                p0_00 = &_vdisp_module.dev[DevId].mtx;
                CamOsMutexLock(p0_00);
                if (_vdisp_module.dev[DevId].astInputChnRes[ChnId].eChnStatus == E_VDISP_INPUTPORT_UNINIT)
                {
                    MVar4 = MI_VDISP_ERR_NOT_CONFIG;
                    DBG_ERR(3135, "Input chn not inited\n");
                }
                else
                {
                    uVar2 = 1 << ((ChnId - 0x20U) & 0xff) | 1U >> ((0x20U - ChnId) & 0xff);
                    uVar5 = 1 << (ChnId & 0xffU);
                    uVar3 = *(u32 *)((int)&_vdisp_module.dev[DevId].prev_buf_map + 4);
                    *(u32 *)&_vdisp_module.dev[DevId].prev_buf_map = (u32)_vdisp_module.dev[DevId].prev_buf_map & ~uVar5;
                    sub_buf_id = _vdisp_module.dev[DevId].astInputChnRes[ChnId].sub_buf_id;
                    *(u32 *)((int)&_vdisp_module.dev[DevId].prev_buf_map + 4) = uVar3 & ~uVar2;
                    if (-1 < sub_buf_id)
                        SUB_BUF_ALLOCATOR_Enable(&_vdisp_module.dev[DevId].bufqueue,sub_buf_id,0);
                    inputport = _vdisp_module.dev[DevId].astInputChnRes + ChnId;
                    if (_vdisp_module.dev[DevId].astInputChnRes[ChnId].eChnStatus == E_VDISP_INPUTPORT_ENABLED )
                    {
                        if (ChnId - 0x10U < 0x30)
                        {
                            _MI_VDISP_IMPL_DisableOverlay(_vdisp_module.dev + DevId,inputport);
                        }
                        else
                        {
                            uVar3 = *(u32 *)((int)&_vdisp_module.dev[DevId].enabledChnMap + 4);
                            *(u32 *)&_vdisp_module.dev[DevId].enabledChnMap = (u32)_vdisp_module.dev[DevId].enabledChnMap & ~uVar5;
                            *(u32 *)((int)&_vdisp_module.dev[DevId].enabledChnMap + 4) = uVar3 & ~uVar2;
                        }
                        _vdisp_module.dev[DevId].astInputChnRes[ChnId].eChnStatus = E_VDISP_INPUTPORT_DISABLED;
                    }
                    CamOsMutexUnlock(p0_00);
                    while ( 1 )
                    {
                        MVar4 = g_mi_sys_internal_apis.mi_sys_DisableInputPort (_vdisp_module.dev[DevId].devhandle,(MI_U16)ChnId,0,0,300);
                        if (MVar4 == 0)
                            break;
                        DBG_WRN(3167, "fail\n");
                        _MI_VDISP_IMPL_PrintBufQ(_vdisp_module.dev + DevId);
                        CamOsUsSleep(1000);
                    }
                    CamOsMutexLock(p0_00);
                    if (_vdisp_module.dev[DevId].astInputChnRes[ChnId].record.bRecord != 0)
                    {
                        p0 = _vdisp_module.dev[DevId].astInputChnRes[ChnId].record.fd;
                        if (p0 != NULL)
                        {
                            CamFsClose(p0);
                            g_mi_sys_internal_apis.mi_sys_UnVmap (_vdisp_module.dev[DevId].astInputChnRes[ChnId].record.vaddr_cache);
                            g_mi_sys_internal_apis.mi_sys_MMA_Free (_vdisp_module.dev[DevId].astInputChnRes[ChnId].record.phddr_cache);
                            _vdisp_module.dev[DevId].astInputChnRes[ChnId].record.fd = (CamFsFd)0x0;
                        }
                        _vdisp_module.dev[DevId].astInputChnRes[ChnId].record.vaddr_cache = NULL;
                        *(u32 *)&_vdisp_module.dev[DevId].astInputChnRes[ChnId].record.phddr_cache = 0;
                        *(u32 *) ((int)&_vdisp_module.dev[DevId].astInputChnRes[ChnId].record.phddr_cache + 4) = 0;
                    }
                    MI_VDISP_IMPL_DeleteChn(inputport);
                    MVar4 = 0;
                }
                CamOsMutexUnlock(p0_00);
            }
            CamOsTsemUp(&g_moduleSem);
        }
        else
        {
            MVar4 = MI_VDISP_ERR_ILLEGAL_PARAM;
            DBG_ERR(3117, "Invalid ChnId=%d\n", ChnId);
        }
    }
    else
    {
        MVar4 = MI_VDISP_ERR_INVALID_DEVID;
        DBG_ERR(3111, "Invalid DevId=%d\n", DevId);
    }
    return MVar4;
}

MI_S32 MI_VDISP_IMPL_ResumeInputChannel(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId)
{
    int iVar2;
    vdisp_inputport_status_e vVar3;
    MI_S32 MVar4;
    CamOsMutex_t *p0;

    DBG_INFO(3202, "Vdisp Enable Inputport: dev=%d, ChnId=%d\n", DevId, ChnId);
    if (3 < (u32)DevId)
    {
        DBG_ERR(3207, "Invalid DevId=%d\n", DevId);
        return MI_VDISP_ERR_INVALID_DEVID;
    }
    if (0x3f < (u32)ChnId)
    {
        DBG_ERR(3213, "Invalid ChnId=%d\n", ChnId);
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    }
    CamOsTsemDown(&g_moduleSem);
    if (_vdisp_module.binited == 0)
    {
        MVar4 = MI_VDISP_ERR_MOD_NOT_INIT;
        DBG_ERR(3221, "Module not inited\n");
        goto LAB_600050ce;
    }
    p0 = &_vdisp_module.dev[DevId].mtx;
    CamOsMutexLock(p0);
    vVar3 = _vdisp_module.dev[DevId].astInputChnRes[ChnId].eChnStatus;
    if (vVar3 == E_VDISP_INPUTPORT_UNINIT)
    {
        DBG_ERR(3231, "Input chn not inited\n");
    LAB_60005122:
        MVar4 = MI_VDISP_ERR_NOT_CONFIG;
    }
    else
    {
        if (vVar3 != E_VDISP_INPUTPORT_PAUSED)
            goto LAB_60005122;
        if ((_vdisp_module.dev[DevId].outputport.binited == 0) || (iVar2 = _MI_VDISP_IMPL_CheckInoutCompatible (&_vdisp_module.dev[DevId].astInputChnRes[ChnId].pstInputChnAttr, &_vdisp_module.dev[DevId].outputport.attr), iVar2 != 0))
        {
            if (0x2f < ChnId - 0x10U)
            {
                iVar2 = _MI_VDISP_IMPL_CheckInputportattr(_vdisp_module.dev + DevId,ChnId, &_vdisp_module.dev[DevId].astInputChnRes[ChnId].pstInputChnAttr);
                if (iVar2 == 0)
                {
                    DBG_ERR(3254, "Attr illegal :[%d, %d,%d,%d]\n", _vdisp_module.dev[DevId].astInputChnRes[ChnId].pstInputChnAttr.u32OutX, _vdisp_module.dev[DevId].astInputChnRes[ChnId].pstInputChnAttr.u32OutY, _vdisp_module.dev[DevId].astInputChnRes[ChnId].pstInputChnAttr. u32OutWidth, _vdisp_module.dev[DevId].astInputChnRes[ChnId].pstInputChnAttr. u32OutHeight);
                    goto LAB_6000516c;
                }
            }
            iVar2 = _vdisp_module.dev[DevId].astInputChnRes[ChnId].sub_buf_id;
            if (-1 < iVar2)
                SUB_BUF_ALLOCATOR_Enable(&_vdisp_module.dev[DevId].bufqueue,iVar2,1);
            _vdisp_module.dev[DevId].astInputChnRes[ChnId].eChnStatus = E_VDISP_INPUTPORT_ENABLED;
            MVar4 = 0;
        }
        else
        {
            DBG_ERR(3244, "Input chn attr not compatible with output port\n");
        LAB_6000516c:
            MVar4 = MI_VDISP_ERR_ILLEGAL_PARAM;
        }
    }
    CamOsMutexUnlock(p0);
LAB_600050ce:
    CamOsTsemUp(&g_moduleSem);
    return MVar4;
}

MI_S32 MI_VDISP_IMPL_PauseInputChannel(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId)
{
    int sub_buf_id;
    vdisp_inputport_status_e vVar2;
    MI_S32 MVar3;
    CamOsMutex_t *p0;

    DBG_INFO(3282, "Vdisp Disable Inputchn: dev=%d, chn=%d\n", DevId, ChnId);
    if (3 < (u32)DevId)
    {
        DBG_ERR(3287, "Invalid DevId=%d\n", DevId);
        return -0x5ff1dfff;
    }
    if (0x3f < (u32)ChnId)
    {
        DBG_ERR(3293, "Invalid ChnId=%d\n", ChnId);
        return -0x5ff1dffd;
    }
    CamOsTsemDown(&g_moduleSem);
    if (_vdisp_module.binited == 0)
    {
        MVar3 = -0x5ff1dfeb;
        DBG_ERR(3301, "Module not inited\n");
        goto LAB_00015330;
    }
    p0 = &_vdisp_module.dev[DevId].mtx;
    CamOsMutexLock(p0);
    vVar2 = _vdisp_module.dev[DevId].astInputChnRes[ChnId].eChnStatus;
    if (vVar2 == E_VDISP_INPUTPORT_UNINIT)
    {
        DBG_ERR(3311, "Input chn not inited\n");
    LAB_0001537e:
        MVar3 = -0x5ff1dff9;
    }
    else
    {
        if (vVar2 != E_VDISP_INPUTPORT_ENABLED)
            goto LAB_0001537e;
        sub_buf_id = _vdisp_module.dev[DevId].astInputChnRes[ChnId].sub_buf_id;
        if (-1 < sub_buf_id)
            SUB_BUF_ALLOCATOR_Enable(&_vdisp_module.dev[DevId].bufqueue,sub_buf_id,0);
        _vdisp_module.dev[DevId].astInputChnRes[ChnId].eChnStatus = E_VDISP_INPUTPORT_PAUSED;
        MVar3 = 0;
    }
    CamOsMutexUnlock(p0);
LAB_00015330:
    CamOsTsemUp(&g_moduleSem);
    return MVar3;
}

MI_S32 MI_VDISP_IMPL_StartDev(MI_VDISP_DEV DevId)
{
    u32 b;
    vdisp_device_status_e vVar2;
    MI_S32 MVar3;
    struct CamOsListHead_t *pCVar4;
    int iVar5;
    CamOsMutex_t *p0;
    MI_U64 MVar6;
    MI_U32 local_2c;

    DBG_ENTER(3342, "Vdisp Start device %d\n", DevId);
    if ((u32)DevId < 4)
    {
        CamOsTsemDown(&g_moduleSem);
        if (_vdisp_module.binited == 0)
        {
            MVar3 = MI_VDISP_ERR_MOD_NOT_INIT;
            DBG_ERR(3355, "Module not inited\n");
        }
        else
        {
            p0 = &_vdisp_module.dev[DevId].mtx;
            CamOsMutexLock(p0);
            vVar2 = _vdisp_module.dev[DevId].eDevStatus;
            if ((vVar2 == E_VDISP_DEVICE_UNINIT) || (_vdisp_module.dev[DevId].outputport.binited == 0))
            {
                MVar3 = MI_VDISP_ERR_NOT_CONFIG;
                DBG_ERR(3365, "Device not open or Outputport not inited\n");
            }
            else
            {
                if (vVar2 != E_VDISP_DEVICE_START)
                {
                    SUB_BUF_ALLOCATOR_Enable(&_vdisp_module.dev[DevId].bufqueue,-1,1);
                    _vdisp_module.dev[DevId].eDevStatus = E_VDISP_DEVICE_START;
                }
                pCVar4 = &_vdisp_module.dev[DevId + -1].chnListHead;
                iVar5 = 0;
                do
                {
                    if (*(int *)((int)(pCVar4 + 0x1f) + 4) == 2)
                        g_mi_sys_internal_apis.mi_sys_EnableChannel (_vdisp_module.dev[DevId].devhandle,(MI_U16)iVar5);
                    iVar5 = iVar5 + 1;
                    pCVar4 = pCVar4 + 0x26;
                } while (iVar5 != 0x40);
                g_mi_sys_internal_apis.mi_sys_EnableChannel(_vdisp_module.dev[DevId].devhandle,0);
                g_mi_sys_internal_apis.mi_sys_EnableOutputPort (_vdisp_module.dev[DevId].devhandle,0,0,0);
                b = _vdisp_module.dev[DevId].outputport.attr.u32FrmRate;
                if (b == 0)
                {
                    local_2c = 0xffffffff;
                }
                else
                    local_2c = ((u32)(1000) / (u32)(b));
                g_mi_sys_internal_apis.mi_sys_ModTimer (_vdisp_module.dev[DevId].devhandle,g_timer[DevId].sysHwTimerInputTaskHandle, local_2c,-1);
                if (_vdisp_module.dev[DevId].outputport.attr.u32FrmRate != 0)
                {
                    g_mi_sys_internal_apis.mi_sys_ModTimer (_vdisp_module.dev[DevId].devhandle,g_timer[DevId].sysHwTimerOutputTaskHandle, local_2c,1);
                    g_mi_sys_internal_apis.mi_sys_EnableTimer (_vdisp_module.dev[DevId].devhandle,g_timer[DevId].sysHwTimerOutputTaskHandle);
                }
                MVar6 = _MI_VDISP_IMPL_GetCurStc();
                _vdisp_module.dev[DevId].u64next_stc = MVar6;
                MVar3 = 0;
            }
            CamOsMutexUnlock(p0);
        }
        CamOsTsemUp(&g_moduleSem);
    }
    else
    {
        MVar3 = MI_VDISP_ERR_INVALID_DEVID;
        DBG_ERR(3347, "Invalid DevId=%d\n", DevId);
    }
    return MVar3;
}

MI_S32 MI_VDISP_IMPL_StopDev(MI_VDISP_DEV DevId)
{
    void *p0;
    vdisp_device_status_e vVar2;
    CamOsMutex_t *p0_00;
    struct CamOsListHead_t *pCVar3;
    MI_S32 MVar4;
    int iVar5;
    MI_SYS_DRV_HANDLE *ppvVar6;

    DBG_ENTER(3411, "Vdisp Stop device %d\n", DevId);
    if ((u32)DevId < 4)
    {
        CamOsTsemDown(&g_moduleSem);
        if (_vdisp_module.binited == 0)
        {
            MVar4 = MI_VDISP_ERR_MOD_NOT_INIT;
            DBG_ERR(3424, "Module not inited\n");
        }
        else
        {
            p0_00 = &_vdisp_module.dev[DevId].mtx;
            pCVar3 = &_vdisp_module.dev[DevId + -1].chnListHead;
            CamOsMutexLock(p0_00);
            vVar2 = _vdisp_module.dev[DevId].eDevStatus;
            if (vVar2 == E_VDISP_DEVICE_UNINIT)
            {
                MVar4 = MI_VDISP_ERR_DEV_NOT_OPEN;
                DBG_ERR(3434, "Device not open\n");
            }
            else if (vVar2 == E_VDISP_DEVICE_STOP)
            {
                MVar4 = 0;
            }
            else
            {
                iVar5 = 0;
                do
                {
                    if ((*(int *)((int)(pCVar3 + 0x1f) + 4) == 2) || (*(int *)((int)(pCVar3 + 0x1f) + 4) == 4) )
                        g_mi_sys_internal_apis.mi_sys_DisableChannel (_vdisp_module.dev[DevId].devhandle,(MI_U16)iVar5);
                    iVar5 = iVar5 + 1;
                    pCVar3 = pCVar3 + 0x26;
                } while (iVar5 != 0x40);
                if (_vdisp_module.dev[DevId].eDevStatus == E_VDISP_DEVICE_START)
                {
                    SUB_BUF_ALLOCATOR_Enable(&_vdisp_module.dev[DevId].bufqueue,-1,0);
                    if (_vdisp_module.dev[DevId].outputport.record.bRecord != 0)
                    {
                        p0 = _vdisp_module.dev[DevId].outputport.record.fd;
                        if (p0 != NULL)
                        {
                            CamFsClose(p0);
                            g_mi_sys_internal_apis.mi_sys_UnVmap (_vdisp_module.dev[DevId].outputport.record.vaddr_cache);
                            g_mi_sys_internal_apis.mi_sys_MMA_Free (_vdisp_module.dev[DevId].outputport.record.phddr_cache);
                            _vdisp_module.dev[DevId].outputport.record.fd = (CamFsFd)0x0;
                        }
                        _vdisp_module.dev[DevId].outputport.record.vaddr_cache = NULL;
                        _vdisp_module.dev[DevId].outputport.record.phddr_cache = 0;
                    }
                    _vdisp_module.dev[DevId].eDevStatus = E_VDISP_DEVICE_STOP;
                }
                CamOsMutexUnlock(p0_00);
                while ( 1 )
                {
                    ppvVar6 = &_vdisp_module.dev[DevId].devhandle;
                    MVar4 = g_mi_sys_internal_apis.mi_sys_DisableOutputPort (_vdisp_module.dev[DevId].devhandle,0,0,0,300);
                    if (MVar4 == 0)
                        break;
                    DBG_WRN(3478, "fail\n");
                    _MI_VDISP_IMPL_PrintBufQ(_vdisp_module.dev + DevId);
                    CamOsUsSleep(1000);
                }
                g_mi_sys_internal_apis.mi_sys_DisableChannel(*ppvVar6,0);
                CamOsMutexLock(p0_00);
                _vdisp_module.dev[DevId].prev_buf_map = 0;
                g_mi_sys_internal_apis.mi_sys_DisableTimer (*ppvVar6,g_timer[DevId].sysHwTimerOutputTaskHandle);
                g_mi_sys_internal_apis.mi_sys_DisableTimer (*ppvVar6,g_timer[DevId].sysHwTimerInputTaskHandle);
                MVar4 = 0;
            }
            CamOsMutexUnlock(p0_00);
        }
        CamOsTsemUp(&g_moduleSem);
    }
    else
    {
        MVar4 = MI_VDISP_ERR_INVALID_DEVID;
        DBG_ERR(3416, "Invalid DevId=%d\n", DevId);
    }
    return MVar4;
}
