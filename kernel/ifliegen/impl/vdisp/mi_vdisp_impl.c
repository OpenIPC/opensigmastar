#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "cam_os_util_bitmap.h"
#include "cam_os_util_list.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_common_rgnsub.h"
#include "mi_device.h"
#include "mi_sys_datatype.h"
#include "mi_sys_internal.h"
#include "mi_vdisp_blit.h"
#include "mi_vdisp_datatype.h"
#include "mi_vdisp_impl.h"
#include "mi_vdisp_modparam.h"
#include "vdisp_custom_allocator.h"
#include "mi_module_define.h"

#define VDISP_MAX_DEV_NUM         4
#define VDISP_MAX_CHN_NUM         64
#define VDISP_OVERLAY_CHN_START   16
#define VDISP_OUT_QUEUE_DEPTH     4
#define VDISP_MAX_RECT_NUM        256
#define VDISP_MAX_OUT_SIZE        0xffff
#define VDISP_MAX_FRAME_RATE      1000
#define VDISP_SYNC_NONE           0xffffffff
#define VDISP_STOP_WAIT_CNT       200
#define VDISP_STOP_WAIT_MS        10
#define VDISP_THREAD_PRIORITY     98
#define VDISP_CLRFMT_MAP_BITS     96

#define DBG_VDISP(line, fmt, args...) MI_PRINT(7, 7, "", "\x1b[1;32m", line, fmt, ##args)

#define VDISP_CHECK_DEV(line, dev)                                    \
    do                                                                \
    {                                                                 \
        if ((MI_U32)(dev) >= VDISP_MAX_DEV_NUM)                       \
        {                                                             \
            DBG_ERR(line, "dev %d is invalid\n", dev);                \
            return MI_VDISP_ERR_INVALID_DEVID;                        \
        }                                                             \
    } while (0)

#define VDISP_CHECK_CHN(line, chn)                                    \
    do                                                                \
    {                                                                 \
        if ((MI_U32)(chn) >= VDISP_MAX_CHN_NUM)                       \
        {                                                             \
            DBG_ERR(line, "chn %d is invalid\n", chn);                \
            return MI_VDISP_ERR_FAIL;                                 \
        }                                                             \
    } while (0)

#define VDISP_DEV_DOWN_WRITE(line, dev)                               \
    do                                                                \
    {                                                                 \
        CamOsTsemDown(&gp_moduleSem);                                 \
        if (g_stVdispModRes.bInit)                                    \
        {                                                             \
            CamOsRwsemDownWrite(&g_stVdispModRes.stDevLock[dev]);     \
            CamOsTsemUp(&gp_moduleSem);                               \
        }                                                             \
        else                                                          \
        {                                                             \
            DBG_ERR(line, "vdisp %d is not inited!\n", dev);          \
            CamOsTsemUp(&gp_moduleSem);                               \
            return MI_VDISP_ERR_MOD_NOT_INIT;                         \
        }                                                             \
    } while (0)

#define VDISP_DEV_UP_WRITE(dev)                                       \
    do                                                                \
    {                                                                 \
        if (g_stVdispModRes.bInit)                                    \
            CamOsRwsemUpWrite(&g_stVdispModRes.stDevLock[dev]);       \
    } while (0)

#define VDISP_DEV_DOWN_READ(line, dev, ret)                           \
    do                                                                \
    {                                                                 \
        CamOsTsemDown(&gp_moduleSem);                                 \
        if (g_stVdispModRes.bInit)                                    \
        {                                                             \
            CamOsRwsemDownRead(&g_stVdispModRes.stDevLock[dev]);      \
            CamOsTsemUp(&gp_moduleSem);                               \
        }                                                             \
        else                                                          \
        {                                                             \
            DBG_ERR(line, "vdisp is not inited!\n");                  \
            CamOsTsemUp(&gp_moduleSem);                               \
            return ret;                                               \
        }                                                             \
    } while (0)

#define VDISP_DEV_UP_READ(dev)                                        \
    do                                                                \
    {                                                                 \
        if (g_stVdispModRes.bInit)                                    \
            CamOsRwsemUpRead(&g_stVdispModRes.stDevLock[dev]);        \
    } while (0)

#define VDISP_DEV_IS_OPEN(info) ((info)->eDevStatus > E_VDISP_DEV_NOT_CREATE && (info)->eDevStatus < E_VDISP_DEVICE_MAX)

#define VDISP_CHECK_DEV_OPEN(line, dev)                               \
    do                                                                \
    {                                                                 \
        MI_VDISP_IMPL_DevInfo_t *_pstDev = &g_stVdispModRes.astDevInfo[dev]; \
        if (!VDISP_DEV_IS_OPEN(_pstDev))                              \
        {                                                             \
            DBG_ERR(line, "Dev %d is not opened!\n", dev);            \
            VDISP_DEV_UP_WRITE(dev);                                  \
            return MI_VDISP_ERR_DEV_NOT_OPEN;                         \
        }                                                             \
    } while (0)

#define VDISP_QUEUE_NEXT(line, idx, max)                              \
    ({                                                                \
        MI_BUG_ON(line, !(max));                                      \
        ((idx) + 1) % (max);                                          \
    })

#define VDISP_CHN_IS_ACTIVE(info) \
    ((info)->eChnStatus == E_VDISP_INPUTPORT_ENABLED || (info)->eChnStatus == E_VDISP_INPUTPORT_PAUSED)

CamOsTsem_t gp_moduleSem;

MI_VDISP_IMPL_ModRes_t    g_stVdispModRes;
MI_COMMON_RGNSUB_Handle_t g_rgnsubHandle[VDISP_MAX_DEV_NUM];

MI_VDISP_IMPL_ModDbgParams_t g_stModDbgParams;

CAM_OS_DECLARE_BITMAP(g_vdispClrFmtMap, VDISP_CLRFMT_MAP_BITS);

static void _MI_VDISP_IMPL_InitClrFmt(void)
{
    CAM_OS_SET_BIT(E_MI_SYS_PIXEL_FRAME_YUV422_YUYV, g_vdispClrFmtMap);
    CAM_OS_SET_BIT(E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420, g_vdispClrFmtMap);
}

void MI_VDISP_IMPL_RgnAddRect(MI_COMMON_RGNSUB_Handle_t *pHandle, PCLIPRGN rgn, int x, int y, int w, int h)
{
    MI_COMMON_RGNSUB_Rect_t rect;

    rect.left   = x;
    rect.top    = y;
    rect.right  = x + w;
    rect.bottom = y + h;
    MI_COMMON_RGNSUB_AddClipRect(pHandle, rgn, &rect);
}

MI_U16 MI_VDISP_IMPL_FillBufNotReady(MI_COMMON_RGNSUB_Handle_t *pHandle, MI_SYS_BufInfo_t *buf, PCLIPRGN dirtyRGN,
                                     MI_U32 u32ColorVal)
{
    MI_U16                      u16Fence = 0;
    MI_COMMON_RGNSUB_Rect_t     rect;
    MI_COMMON_RGNSUB_Rect_t *   prect;
    MI_COMMON_RGNSUB_CliPrgn_t  rgnM;
    MI_COMMON_RGNSUB_CliPrgn_t  rgnD;
    MI_COMMON_RGNSUB_CliPrect_t *pstClip;

    if (MI_COMMON_RGNSUB_IsEmptyClipRgn(dirtyRGN))
        return MI_VDISP_BLIT_VdispBlitFill(buf, NULL, u32ColorVal);

    MI_COMMON_RGNSUB_InitClipRgn(&rgnM, NULL);
    MI_COMMON_RGNSUB_InitClipRgn(&rgnD, NULL);
    rect.left   = 0;
    rect.top    = 0;
    rect.right  = buf->stFrameData.u16Width;
    rect.bottom = buf->stFrameData.u16Height;
    MI_COMMON_RGNSUB_AddClipRect(pHandle, &rgnM, &rect);
    MI_COMMON_RGNSUB_SubtractRgn(pHandle, &rgnD, &rgnM, dirtyRGN);
    for (pstClip = rgnD.head; pstClip; pstClip = pstClip->next)
    {
        prect    = &pstClip->rc;
        u16Fence = MI_VDISP_BLIT_VdispBlitFill(buf, prect, u32ColorVal);
    }
    MI_COMMON_RGNSUB_EmptyClipRgn(pHandle, &rgnD);
    MI_COMMON_RGNSUB_EmptyClipRgn(pHandle, &rgnM);

    return u16Fence;
}

static MI_U64 _MI_VDISP_IMPL_GetCurStc(void)
{
    CamOsTimespec_t stTimeSpec = {0};

    CamOsGetMonotonicTime(&stTimeSpec);

    return (MI_U64)stTimeSpec.nSec * 1000000 + stTimeSpec.nNanoSec / 1000;
}

MI_S32 MI_VDISP_IMPL_SetOutputAlign(MI_VDISP_IMPL_DevInfo_t *pstDevInfo)
{
    MI_U32                       u32ChnId;
    MI_U32                       maxHalign   = 0;
    MI_U32                       maxValign   = 0;
    MI_VDISP_IMPL_ChnInfo_t *    pstChnInfo  = NULL;
    MI_SYS_FrameBufExtraConfig_t stBufExtCfg = {0};

    if (g_stVdispModParam.vdisp_outbuf_stride_h && g_stVdispModParam.vdisp_outbuf_stride_v)
    {
        stBufExtCfg.u16BufHAlignment = g_stVdispModParam.vdisp_outbuf_stride_h;
        stBufExtCfg.u16BufVAlignment = g_stVdispModParam.vdisp_outbuf_stride_v;
    }
    else
    {
        for (u32ChnId = 0; u32ChnId < VDISP_OVERLAY_CHN_START; u32ChnId++)
        {
            pstChnInfo = &g_stVdispModRes.astDevInfo[pstDevInfo->u32DevId].astChnInfo[u32ChnId];
            if (pstChnInfo->eChnStatus == E_VDISP_INPUTPORT_ENABLED)
            {
                maxHalign = CAM_OS_MAX(maxHalign, pstChnInfo->u16HPixelAlignment);
                maxValign = CAM_OS_MAX(maxValign, pstChnInfo->u16VPixelAlignment);
            }
        }
        stBufExtCfg.u16BufHAlignment = maxHalign ? maxHalign : 16;
        stBufExtCfg.u16BufVAlignment = maxValign ? maxValign : 2;
    }
    g_miSysInternalApis.mi_sys_SetOutputPortBufExtConf(pstDevInfo->hDevSysHandle, 0, 0, 0, &stBufExtCfg);

    return MI_SUCCESS;
}

MI_S32 MI_VDISP_IMPL_HwTimerOutputTaskHandler(void *pUsrData)
{
    MI_VDISP_IMPL_DevInfo_t *pstDevInfo = (MI_VDISP_IMPL_DevInfo_t *)pUsrData;

    pstDevInfo->stTimer.u64OutTickStamp = _MI_VDISP_IMPL_GetCurStc();
    CamOsSmpMemoryBarrier();
    CamOsAtomicSet(&pstDevInfo->stTimer.bTriggered, 1);
    g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstDevInfo->hDevSysHandle, 0, -1, FALSE);

    return MI_SUCCESS;
}

static MI_S32 _MI_VDISP_IMPL_DumpOpen(MI_VDISP_IMPL_DebugInfo_t *pstDebug, const char *name)
{
    if (CamFsOpen(&pstDebug->fd, name, CAM_FS_O_RDWR | CAM_FS_O_CREAT | CAM_FS_O_TRUNC, 0644) != CAM_FS_OK)
    {
        DBG_ERR(201, "open %s failed\n", name);
        CamOsMemset(pstDebug, 0, sizeof(*pstDebug));
        return MI_VDISP_ERR_FAIL;
    }

    return MI_SUCCESS;
}

static MI_S32 _MI_VDISP_IMPL_DumpPlane(CamFsFd fd, MI_PHY phyAddr, MI_U32 u32Stride, MI_U32 u32LineBytes,
                                       MI_U32 u32Lines)
{
    char * pVaddr;
    MI_U32 u32Line;
    MI_S32 s32Ret = MI_SUCCESS;

    pVaddr = g_miSysInternalApis.mi_sys_Vmap(phyAddr, u32Stride * u32Lines, FALSE);
    if (!pVaddr)
    {
        DBG_ERR(211, "fail to map mem!\n");
        return MI_VDISP_ERR_FAIL;
    }
    for (u32Line = 0; u32Line < u32Lines; u32Line++)
    {
        if (CamFsWrite(fd, pVaddr + u32Line * u32Stride, u32LineBytes) != u32LineBytes)
        {
            DBG_ERR(218, "write of the frame dump failed\n");
            s32Ret = MI_VDISP_ERR_FAIL;
            break;
        }
    }
    g_miSysInternalApis.mi_sys_UnVmap(pVaddr);

    return s32Ret;
}

static MI_S32 _MI_VDISP_IMPL_DumpFrame(MI_VDISP_IMPL_DebugInfo_t *pstDebug, MI_SYS_FrameData_t *pstFrame,
                                       MI_U32 u32LineBytes)
{
    MI_S32 s32Ret;

    s32Ret = _MI_VDISP_IMPL_DumpPlane(pstDebug->fd, pstFrame->phyAddr[0], pstFrame->u32Stride[0], u32LineBytes,
                                      pstFrame->u16Height);
    if (s32Ret == MI_SUCCESS && pstFrame->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
        s32Ret = _MI_VDISP_IMPL_DumpPlane(pstDebug->fd, pstFrame->phyAddr[1], pstFrame->u32Stride[1], u32LineBytes,
                                          pstFrame->u16Height / 2);
    if (s32Ret != MI_SUCCESS || !pstDebug->u32Cnt)
    {
        DBG_WRN(267, "frame dump done!\n\n");
        CamFsClose(pstDebug->fd);
        CamOsMemset(pstDebug, 0, sizeof(*pstDebug));
    }

    return s32Ret;
}

MI_S32 MI_VDISP_IMPL_WriteOutTaskFile(MI_VDISP_IMPL_DevInfo_t *pstDevInfo, MI_SYS_BufInfo_t *pstBufInfo)
{
    MI_SYS_FrameData_t *pstFrame = &pstBufInfo->stFrameData;
    char                name[192];

    if (!pstDevInfo->stOutDebug.fd)
    {
        MI_U32 u32Width = pstFrame->u32Stride[0];

        if (pstFrame->ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
            u32Width /= 2;
        pstDevInfo->stOutDebug.u8Path[sizeof(pstDevInfo->stOutDebug.u8Path) - 1] = '\0';
        CamOsSnprintf(name, sizeof(name), "%s/dump_out_dev%d_chn0_%dx%d_%llu.yuv", pstDevInfo->stOutDebug.u8Path,
                      pstDevInfo->u32DevId, u32Width, pstFrame->u16Height, _MI_VDISP_IMPL_GetCurStc());
        if (_MI_VDISP_IMPL_DumpOpen(&pstDevInfo->stOutDebug, name) != MI_SUCCESS)
            return MI_VDISP_ERR_FAIL;
    }

    return _MI_VDISP_IMPL_DumpFrame(&pstDevInfo->stOutDebug, pstFrame, pstFrame->u32Stride[0]);
}

MI_S32 MI_VDISP_IMPL_WriteInTaskFile(MI_VDISP_IMPL_ChnInfo_t *pstChnInfo, MI_SYS_BufInfo_t *pstBufInfo)
{
    MI_SYS_FrameData_t *pstFrame     = &pstBufInfo->stFrameData;
    MI_U32              u32LineBytes = pstFrame->u16Width;
    char                name[192];

    if (pstFrame->ePixelFormat != E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
        u32LineBytes *= 2;
    if (!pstChnInfo->stInDebug.fd)
    {
        pstChnInfo->stInDebug.u8Path[sizeof(pstChnInfo->stInDebug.u8Path) - 1] = '\0';
        CamOsSnprintf(name, sizeof(name), "%s/dump_in_chn%d_%dx%d_%llu.yuv", pstChnInfo->stInDebug.u8Path,
                      pstChnInfo->u32ChnId, pstFrame->u16Width, pstFrame->u16Height, _MI_VDISP_IMPL_GetCurStc());
        if (_MI_VDISP_IMPL_DumpOpen(&pstChnInfo->stInDebug, name) != MI_SUCCESS)
            return MI_VDISP_ERR_FAIL;
    }

    return _MI_VDISP_IMPL_DumpFrame(&pstChnInfo->stInDebug, pstFrame, u32LineBytes);
}

void MI_VDISP_IMPL_GetIntersect(MI_VDISP_IMPL_Rectangle_t *pstRectangle1, MI_VDISP_IMPL_Rectangle_t *pstRectangle2,
                                MI_VDISP_IMPL_Rectangle_t *pstIntersect)
{
    pstIntersect->u32X      = CAM_OS_MAX(pstRectangle1->u32X, pstRectangle2->u32X);
    pstIntersect->u32Y      = CAM_OS_MAX(pstRectangle1->u32Y, pstRectangle2->u32Y);
    pstIntersect->u32Width  = CAM_OS_MIN(pstRectangle1->u32X + pstRectangle1->u32Width,
                                        pstRectangle2->u32X + pstRectangle2->u32Width)
                             - pstIntersect->u32X;
    pstIntersect->u32Height = CAM_OS_MIN(pstRectangle1->u32Y + pstRectangle1->u32Height,
                                         pstRectangle2->u32Y + pstRectangle2->u32Height)
                              - pstIntersect->u32Y;
}

MI_U32 MI_VDISP_IMPL_SplitRectangle(MI_VDISP_IMPL_Rectangle_t *pstOrigin, MI_VDISP_IMPL_Rectangle_t *pstIntersect,
                                    MI_VDISP_IMPL_Rectangle_t *pstOutput)
{
    MI_U32 count = 0;

    if (pstOrigin->u32X < pstIntersect->u32X)
    {
        pstOutput[count].u32X      = pstOrigin->u32X;
        pstOutput[count].u32Y      = pstOrigin->u32Y;
        pstOutput[count].u32Width  = pstIntersect->u32X - pstOrigin->u32X;
        pstOutput[count].u32Height = pstOrigin->u32Height;
        pstOutput[count].u32ChnId  = pstOrigin->u32ChnId;
        count++;
    }
    if (pstOrigin->u32X + pstOrigin->u32Width > pstIntersect->u32X + pstIntersect->u32Width)
    {
        pstOutput[count].u32X = pstIntersect->u32X + pstIntersect->u32Width;
        pstOutput[count].u32Y = pstOrigin->u32Y;
        pstOutput[count].u32Width =
            pstOrigin->u32X + pstOrigin->u32Width - pstIntersect->u32X - pstIntersect->u32Width;
        pstOutput[count].u32Height = pstOrigin->u32Height;
        pstOutput[count].u32ChnId  = pstOrigin->u32ChnId;
        count++;
    }
    if (pstOrigin->u32Y < pstIntersect->u32Y)
    {
        pstOutput[count].u32X      = CAM_OS_MAX(pstOrigin->u32X, pstIntersect->u32X);
        pstOutput[count].u32Y      = pstOrigin->u32Y;
        pstOutput[count].u32Width  = CAM_OS_MIN(pstOrigin->u32Width, pstIntersect->u32Width);
        pstOutput[count].u32Height = pstIntersect->u32Y - pstOrigin->u32Y;
        pstOutput[count].u32ChnId  = pstOrigin->u32ChnId;
        count++;
    }
    if (pstOrigin->u32Y + pstOrigin->u32Height > pstIntersect->u32Y + pstIntersect->u32Height)
    {
        pstOutput[count].u32X     = CAM_OS_MAX(pstOrigin->u32X, pstIntersect->u32X);
        pstOutput[count].u32Y     = pstIntersect->u32Y + pstIntersect->u32Height;
        pstOutput[count].u32Width = CAM_OS_MIN(pstOrigin->u32Width, pstIntersect->u32Width);
        pstOutput[count].u32Height =
            pstOrigin->u32Y + pstOrigin->u32Height - pstIntersect->u32Y - pstIntersect->u32Height;
        pstOutput[count].u32ChnId = pstOrigin->u32ChnId;
        count++;
    }

    return count;
}

void MI_VDISP_IMPL_ReorderOverlayChn(MI_VDISP_IMPL_DevInfo_t *pstDevInfo, MI_U32 u32ChnId)
{
    MI_VDISP_IMPL_ChnInfo_t *pstChnInfo = &g_stVdispModRes.astDevInfo[pstDevInfo->u32DevId].astChnInfo[u32ChnId];
    MI_U32                   arrIdx;
    MI_U32                   insertPos;
    MI_U32                   i;
    MI_BOOL                  bMatch = FALSE;

    for (arrIdx = 0; arrIdx < pstDevInfo->u32OverlayChnCnt; arrIdx++)
    {
        if (pstDevInfo->au32ChnOrder[arrIdx] == u32ChnId)
        {
            bMatch = TRUE;
            break;
        }
    }

    if (bMatch)
    {
        if (pstChnInfo->bMoveToTop)
        {
            for (i = arrIdx; i < pstDevInfo->u32OverlayChnCnt - 1; i++)
                pstDevInfo->au32ChnOrder[i] = pstDevInfo->au32ChnOrder[i + 1];
            if (arrIdx < pstDevInfo->u32Split)
                pstDevInfo->u32Split--;
            pstDevInfo->au32ChnOrder[pstDevInfo->u32OverlayChnCnt - 1] = u32ChnId;
            pstChnInfo->bMoveToTop                                     = FALSE;
        }
    }
    else
    {
        for (insertPos = 0; insertPos < pstDevInfo->u32Split; insertPos++)
        {
            if (pstDevInfo->au32ChnOrder[insertPos] >= u32ChnId)
                break;
        }
        for (i = pstDevInfo->u32OverlayChnCnt; i > insertPos; i--)
            pstDevInfo->au32ChnOrder[i] = pstDevInfo->au32ChnOrder[i - 1];
        pstDevInfo->au32ChnOrder[insertPos] = u32ChnId;
        pstDevInfo->u32OverlayChnCnt++;
        pstDevInfo->u32Split++;
    }

    for (i = 0; i < pstDevInfo->u32OverlayChnCnt; i++)
        DBG_KMSG(498, "ChnOrder chnId= %d \n", pstDevInfo->au32ChnOrder[i]);
}

static void _MI_VDISP_IMPL_AddOverlayRectangle(MI_VDISP_IMPL_RectangleOverlay_t *pstRectOverlay,
                                               MI_VDISP_IMPL_Rectangle_t *       pstRect)
{
    if (pstRectOverlay->u32RectangleCnt >= VDISP_MAX_RECT_NUM)
    {
        DBG_WRN(527, "too many overlay pieces, a part of chn %d is not shown\n", pstRect->u32ChnId);
        return;
    }
    pstRectOverlay->stRect[pstRectOverlay->u32RectangleCnt++] = *pstRect;
}

void MI_VDISP_IMPL_GenerateOverlayRectangle(MI_VDISP_IMPL_DevInfo_t *pstDevInfo, MI_U32 u32ChnId,
                                            MI_VDISP_InputChnAttr_t *pstChnAttr)
{
    MI_VDISP_IMPL_Rectangle_t         stRectangleNew;
    MI_VDISP_IMPL_Rectangle_t         stIntersect = {0};
    MI_U32                            i;
    MI_S32                            s32Idx;
    MI_VDISP_IMPL_RectangleOverlay_t *pstRectOverlay = &pstDevInfo->stRectangleOverlay;

    stRectangleNew.u32X      = pstChnAttr->u32OutX;
    stRectangleNew.u32Y      = pstChnAttr->u32OutY;
    stRectangleNew.u32Width  = pstChnAttr->u32OutWidth;
    stRectangleNew.u32Height = pstChnAttr->u32OutHeight;
    stRectangleNew.u32ChnId  = u32ChnId;

    for (s32Idx = 0; s32Idx < pstRectOverlay->u32RectangleCnt; s32Idx++)
    {
        MI_VDISP_IMPL_Rectangle_t *pstRect = &pstRectOverlay->stRect[s32Idx];

        if (stRectangleNew.u32X < pstRect->u32X + pstRect->u32Width
            && pstRect->u32X < stRectangleNew.u32X + stRectangleNew.u32Width
            && stRectangleNew.u32Y < pstRect->u32Y + pstRect->u32Height
            && pstRect->u32Y < stRectangleNew.u32Y + stRectangleNew.u32Height)
        {
            MI_VDISP_IMPL_Rectangle_t astOutput[4] = {{0}};
            MI_VDISP_IMPL_Rectangle_t stOrigin = *pstRect;
            MI_U32                    u32SplitCnt;

            MI_VDISP_IMPL_GetIntersect(&stOrigin, &stRectangleNew, &stIntersect);
            u32SplitCnt = MI_VDISP_IMPL_SplitRectangle(&stOrigin, &stIntersect, astOutput);
            pstRectOverlay->u32RectangleCnt--;
            *pstRect = pstRectOverlay->stRect[pstRectOverlay->u32RectangleCnt];
            for (i = 0; i < u32SplitCnt; i++)
            {
                DBG_KMSG(527, "chnId= %d, split_rect_cnt= %d: idx= %d, x= %d, y= %d, w= %d, h= %d\n",
                         stOrigin.u32ChnId, u32SplitCnt, i, astOutput[i].u32X, astOutput[i].u32Y,
                         astOutput[i].u32Width, astOutput[i].u32Height);
                _MI_VDISP_IMPL_AddOverlayRectangle(pstRectOverlay, &astOutput[i]);
            }
            s32Idx--;
        }
    }
    _MI_VDISP_IMPL_AddOverlayRectangle(pstRectOverlay, &stRectangleNew);

    for (i = 0; i < pstRectOverlay->u32RectangleCnt; i++)
        DBG_KMSG(540, "total_rec_cnt= %d, chnId= %d, idx= %d, x= %d, y= %d, w= %d, h= %d\n",
                 pstRectOverlay->u32RectangleCnt, pstRectOverlay->stRect[i].u32ChnId, i, pstRectOverlay->stRect[i].u32X,
                 pstRectOverlay->stRect[i].u32Y, pstRectOverlay->stRect[i].u32Width,
                 pstRectOverlay->stRect[i].u32Height);
}

void MI_VDISP_IMPL_DeleteAndGenerateOverlayRectangle(MI_VDISP_IMPL_DevInfo_t *pstDevInfo, MI_U32 u32ChnId)
{
    MI_VDISP_InputChnAttr_t  stChnAttr = {0};
    MI_VDISP_IMPL_ChnInfo_t *pstChnInfo;
    MI_U32                   u32Idx;

    MI_VDISP_IMPL_ReorderOverlayChn(pstDevInfo, u32ChnId);
    pstDevInfo->stRectangleOverlay.u32RectangleCnt = 0;
    for (u32Idx = 0; u32Idx < pstDevInfo->u32OverlayChnCnt; u32Idx++)
    {
        u32ChnId   = pstDevInfo->au32ChnOrder[u32Idx];
        pstChnInfo = &g_stVdispModRes.astDevInfo[pstDevInfo->u32DevId].astChnInfo[u32ChnId];

        stChnAttr.u32OutX      = pstChnInfo->stChnAttr.u32OutX;
        stChnAttr.u32OutY      = pstChnInfo->stChnAttr.u32OutY;
        stChnAttr.u32OutWidth  = pstChnInfo->stChnAttr.u32OutWidth;
        stChnAttr.u32OutHeight = pstChnInfo->stChnAttr.u32OutHeight;
        if (pstChnInfo->eChnStatus != E_VDISP_INPUTPORT_DISABLED)
            MI_VDISP_IMPL_GenerateOverlayRectangle(pstDevInfo, u32ChnId, &stChnAttr);
    }
}

MI_BOOL MI_VDISP_IMPL_CheckInputAlignment(MI_VDISP_IMPL_DevInfo_t *pstDevInfo, MI_U32 u32ChnId)
{
    MI_SYS_FrameBufExtraConfig_t stBufExtraConf = {0};
    MI_VDISP_IMPL_ChnInfo_t *pstChnInfo = &g_stVdispModRes.astDevInfo[pstDevInfo->u32DevId].astChnInfo[u32ChnId];

    g_miSysInternalApis.mi_sys_GetInputPortBufExtConf(pstDevInfo->hDevSysHandle, u32ChnId, 0, 0, &stBufExtraConf);
    if (stBufExtraConf.u16BufHAlignment
        && (pstChnInfo->stChnAttr.u32OutX % stBufExtraConf.u16BufHAlignment
            || pstChnInfo->stChnAttr.u32OutWidth % stBufExtraConf.u16BufHAlignment))
    {
        DBG_ERR(586, "x: %d or w: %d is not alligned to %d, chn= %d\n", pstChnInfo->stChnAttr.u32OutX,
                pstChnInfo->stChnAttr.u32OutWidth, stBufExtraConf.u16BufHAlignment, u32ChnId);
        return FALSE;
    }

    return TRUE;
}

MI_S32 MI_VDISP_IMPL_InOutAttrCheck(MI_VDISP_InputChnAttr_t *pstInChnAttr, MI_VDISP_OutputPortAttr_t *pstOuttAttr)
{
    if (pstInChnAttr->u32OutX + pstInChnAttr->u32OutWidth > pstOuttAttr->u32Width
        || pstInChnAttr->u32OutY + pstInChnAttr->u32OutHeight > pstOuttAttr->u32Height)
    {
        DBG_ERR(599, "In or Out Attr is invalid, In: (%d, %d, %d, %d); Out: (%d, %d)!\n", pstInChnAttr->u32OutX,
                pstInChnAttr->u32OutY, pstInChnAttr->u32OutWidth, pstInChnAttr->u32OutHeight, pstOuttAttr->u32Width,
                pstOuttAttr->u32Height);
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    }

    return MI_SUCCESS;
}

MI_S32 MI_VDISP_IMPL_IntersectionCheck(MI_VDISP_IMPL_DevInfo_t *pstDevInfo, MI_VDISP_CHN ChnId,
                                       MI_VDISP_InputChnAttr_t *pstChnAttr)
{
    MI_U32                    u32Left   = pstChnAttr->u32OutX;
    MI_U32                    u32Right  = pstChnAttr->u32OutX + pstChnAttr->u32OutWidth;
    MI_U32                    u32Top    = pstChnAttr->u32OutY;
    MI_U32                    u32Bottom = pstChnAttr->u32OutY + pstChnAttr->u32OutHeight;
    MI_U32                    u32TmpLeft, u32TmpRight, u32TmpTop, u32TmpBottom;
    MI_U32                    u32ChnId;
    MI_VDISP_IMPL_ChnStatus_e eChnStatus;
    MI_VDISP_InputChnAttr_t * pstTmpChnAttr;

    for (u32ChnId = 0; u32ChnId < VDISP_OVERLAY_CHN_START; u32ChnId++)
    {
        if (ChnId == u32ChnId)
            continue;
        eChnStatus = pstDevInfo->astChnInfo[u32ChnId].eChnStatus;
        if (eChnStatus == E_VDISP_INPUTPORT_UNINIT || eChnStatus == E_VDISP_INPUTPORT_DISABLED)
            continue;
        pstTmpChnAttr = &pstDevInfo->astChnInfo[u32ChnId].stChnAttr;
        u32TmpLeft    = pstTmpChnAttr->u32OutX;
        u32TmpRight   = pstTmpChnAttr->u32OutX + pstTmpChnAttr->u32OutWidth;
        u32TmpTop     = pstTmpChnAttr->u32OutY;
        u32TmpBottom  = pstTmpChnAttr->u32OutY + pstTmpChnAttr->u32OutHeight;
        if (u32TmpRight <= u32Left || u32Right <= u32TmpLeft || u32TmpBottom <= u32Top || u32Bottom <= u32TmpTop)
            continue;
        DBG_ERR(638, "Chn attr intersection, chn= %d, attr= (%d, %d, %d, %d);  chn= %d, attr= (%d, %d, %d, %d)\n",
                ChnId, pstChnAttr->u32OutX, pstChnAttr->u32OutY, pstChnAttr->u32OutWidth, pstChnAttr->u32OutHeight,
                u32ChnId, pstTmpChnAttr->u32OutX, pstTmpChnAttr->u32OutY, pstTmpChnAttr->u32OutWidth,
                pstTmpChnAttr->u32OutHeight);
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    }

    return MI_SUCCESS;
}

void MI_VDISP_IMPL_OutBufBliting(MI_U32 u32DevId, MI_VDISP_InputChnAttr_t *pstChnAttr,
                                 MI_VDISP_IMPL_Rectangle_t *pstRectangle, MI_VDISP_OutBufInfo_t *pstOutBufInfo,
                                 MI_SYS_BufInfo_t *pstOverlayOutBuf)
{
    MI_SYS_WindowRect_t stSrc;
    MI_SYS_WindowRect_t stDest;

    stSrc.u16X       = pstRectangle->u32X - pstChnAttr->u32OutX;
    stSrc.u16Y       = pstRectangle->u32Y - pstChnAttr->u32OutY;
    stSrc.u16Width   = pstRectangle->u32Width;
    stSrc.u16Height  = pstRectangle->u32Height;
    stDest.u16X      = pstRectangle->u32X;
    stDest.u16Y      = pstRectangle->u32Y;
    stDest.u16Width  = pstRectangle->u32Width;
    stDest.u16Height = pstRectangle->u32Height;
    DBG_KMSG(665, "dev= %d, src_phy= %llx, dest_phy= %llx, x= %d, y= %d, w= %d, h= %d\n", u32DevId,
             pstOverlayOutBuf->stFrameData.phyAddr[0], pstOutBufInfo->pstSysBufInfo->stFrameData.phyAddr[0],
             stDest.u16X, stDest.u16Y, stDest.u16Width, stDest.u16Height);
    MI_VDISP_IMPL_RgnAddRect(&g_stVdispModRes.stRgnsubHandle[u32DevId], &pstOutBufInfo->dirtyRGN, pstRectangle->u32X,
                             pstRectangle->u32Y, pstRectangle->u32Width, pstRectangle->u32Height);
    g_miSysInternalApis.mi_sys_BufBlitPa(&pstOutBufInfo->pstSysBufInfo->stFrameData, &stDest,
                                         &pstOverlayOutBuf->stFrameData, &stSrc);
}

MI_S32 MI_VDISP_IMPL_OutBufPadding(MI_U32 u32DevId, MI_VDISP_IMPL_ChnInfo_t *pstChnInfo,
                                   MI_SYS_BufInfo_t *pstSrcBufInfo, MI_VDISP_IMPL_OutBufQueue_t *pstOutBufQueue,
                                   MI_U32 u32X, MI_U32 u32Y, MI_U32 u32Width, MI_U32 u32Height)
{
    MI_SYS_BufInfo_t *       pstCurOutBuf = pstOutBufQueue->pstOutBufInfo[pstOutBufQueue->u32Done].pstSysBufInfo;
    MI_VDISP_IMPL_DevInfo_t *pstDevInfo   = &g_stVdispModRes.astDevInfo[u32DevId];

    MI_VDISP_IMPL_RgnAddRect(&g_stVdispModRes.stRgnsubHandle[u32DevId],
                             &pstOutBufQueue->pstOutBufInfo[pstOutBufQueue->u32Done].dirtyRGN, u32X, u32Y, u32Width,
                             u32Height);
    if (pstSrcBufInfo->stFrameData.phyAddr[0]
        && pstSrcBufInfo->stFrameData.ePixelFormat == pstCurOutBuf->stFrameData.ePixelFormat
        && (pstChnInfo->stSyncInfo.u32SyncRead == VDISP_SYNC_NONE
            || pstChnInfo->stSyncInfo.u32SyncRead != pstOutBufQueue->u32Done))
    {
        MI_SYS_WindowRect_t stDstRect;

        stDstRect.u16X      = u32X;
        stDstRect.u16Y      = u32Y;
        stDstRect.u16Width  = u32Width;
        stDstRect.u16Height = u32Height;
        DBG_KMSG(699, "dev= %d, chn= %d, phy: prev= %llx, cur= %llx, x= %d, y= %d, w= %d, h= %d\n", u32DevId,
                 pstChnInfo->u32ChnId, pstSrcBufInfo->stFrameData.phyAddr[0], pstCurOutBuf->stFrameData.phyAddr[0],
                 u32X, u32Y, u32Width, u32Height);
        g_miSysInternalApis.mi_sys_BufBlitPa(&pstCurOutBuf->stFrameData, &stDstRect, &pstSrcBufInfo->stFrameData,
                                             &stDstRect);
    }
    else
    {
        MI_SYS_WindowRect_t stWinRect;

        stWinRect.u16X      = u32X;
        stWinRect.u16Y      = u32Y;
        stWinRect.u16Width  = u32Width;
        stWinRect.u16Height = u32Height;
        DBG_KMSG(712, "fill with color, dev= %d, chn= %d, out= %x,  phy= %llx, x= %d, y= %d, w= %d, h= %d\n", u32DevId,
                 pstChnInfo->u32ChnId, (unsigned int)(MI_VIRT)pstCurOutBuf, pstCurOutBuf->stFrameData.phyAddr[0], u32X,
                 u32Y, u32Width, u32Height);
        MI_VDISP_BLIT_Fill(pstCurOutBuf, &stWinRect, pstDevInfo->stOutPortAttr.u32BgColor);
    }

    return MI_SUCCESS;
}

MI_BOOL MI_VDISP_IMPL_AllSubBufDoneCheck(MI_U32 u32DevId, MI_VDISP_OutBufInfo_t *pstOutBufInfo,
                                         MI_VDISP_IMPL_OutBufQueue_t *pstOutBufQueue, MI_BOOL IsAlwaysWait)
{
    MI_VDISP_IMPL_DevInfo_t *pstDevInfo = &g_stVdispModRes.astDevInfo[u32DevId];
    MI_VDISP_IMPL_ChnInfo_t *pstChnInfo;
    MI_U32                   u32ChnId;
    MI_BOOL                  bDone = TRUE;

    for (u32ChnId = 0; u32ChnId < VDISP_OVERLAY_CHN_START; u32ChnId++)
    {
        pstChnInfo = &pstDevInfo->astChnInfo[u32ChnId];
        if (pstChnInfo->eChnStatus < E_VDISP_INPUTPORT_ENABLED)
            continue;
        if (pstChnInfo->stSyncInfo.u32SyncRead == pstOutBufQueue->u32Done)
            pstChnInfo->stSyncInfo.u32SyncRead = VDISP_SYNC_NONE;

        if (pstOutBufInfo->eSubBufStatus[u32ChnId] == E_MI_VDISP_RUNNING)
        {
            bDone = FALSE;
        }
        else if (pstOutBufInfo->eSubBufStatus[u32ChnId] == E_MI_VDISP_NULL)
        {
            if (IsAlwaysWait && pstChnInfo->eChnStatus == E_VDISP_INPUTPORT_ENABLED)
            {
                bDone = FALSE;
                continue;
            }
            if (!VDISP_CHN_IS_ACTIVE(pstChnInfo))
                continue;
            if (pstOutBufQueue->au32Read[u32ChnId] == pstOutBufQueue->u32Write)
            {
                DBG_KMSG(781, "No empty output buffer remained, chn= %d, w= %d, r= %d, d= %d!\n", u32ChnId,
                         pstOutBufQueue->u32Write, pstOutBufQueue->au32Read[u32ChnId], pstOutBufQueue->u32Done);
            }
            else if (pstOutBufQueue->au32Read[u32ChnId] == pstOutBufQueue->u32Done)
            {
                DBG_KMSG(787, "not alloc in time\n");
                pstOutBufQueue->au32Read[u32ChnId] =
                    VDISP_QUEUE_NEXT(788, pstOutBufQueue->au32Read[u32ChnId], pstOutBufQueue->u32OutputTaskMax);
            }
        }
    }

    for (u32ChnId = 0; u32ChnId < VDISP_OVERLAY_CHN_START; u32ChnId++)
    {
        pstChnInfo = &pstDevInfo->astChnInfo[u32ChnId];
        if (pstChnInfo->eChnStatus >= E_VDISP_INPUTPORT_ENABLED)
            DBG_KMSG(816, "chn= %d, chn_sta= %d, subbuf_sta= %d, w=%d, r= %d, d= %d\n", u32ChnId,
                     pstChnInfo->eChnStatus, pstOutBufInfo->eSubBufStatus[u32ChnId], pstOutBufQueue->u32Write,
                     pstOutBufQueue->au32Read[u32ChnId], pstOutBufQueue->u32Done);
    }

    return bDone;
}

static void _MI_VDISP_IMPL_FinishSubBuf(MI_U32 u32DevId, MI_VDISP_OutBufInfo_t *pstOutBufInfo,
                                        MI_VDISP_IMPL_OutBufQueue_t *pstOutBufQueue)
{
    MI_VDISP_IMPL_DevInfo_t *pstDevInfo = &g_stVdispModRes.astDevInfo[u32DevId];
    MI_VDISP_IMPL_ChnInfo_t *pstChnInfo;
    MI_U32                   u32ChnId;
    MI_U32                   u32X, u32Y, u32Width, u32Height;

    for (u32ChnId = 0; u32ChnId < VDISP_OVERLAY_CHN_START; u32ChnId++)
    {
        pstChnInfo = &pstDevInfo->astChnInfo[u32ChnId];
        if (pstChnInfo->eChnStatus < E_VDISP_INPUTPORT_ENABLED)
            continue;

        if (pstChnInfo->stSyncInfo.u32SyncRead == VDISP_SYNC_NONE)
        {
            u32X      = pstChnInfo->stChnAttr.u32OutX;
            u32Y      = pstChnInfo->stChnAttr.u32OutY;
            u32Width  = pstChnInfo->stChnAttr.u32OutWidth;
            u32Height = pstChnInfo->stChnAttr.u32OutHeight;
        }
        else
        {
            u32X      = pstChnInfo->stSyncInfo.u32X;
            u32Y      = pstChnInfo->stSyncInfo.u32Y;
            u32Width  = pstChnInfo->stSyncInfo.u32Width;
            u32Height = pstChnInfo->stSyncInfo.u32Height;
        }

        if (pstOutBufInfo->eSubBufStatus[u32ChnId] == E_MI_VDISP_DONE)
            MI_VDISP_IMPL_RgnAddRect(&g_stVdispModRes.stRgnsubHandle[u32DevId], &pstOutBufInfo->dirtyRGN, u32X, u32Y,
                                     u32Width, u32Height);
        else if (pstChnInfo->eChnStatus != E_VDISP_INPUTPORT_DISABLED)
            MI_VDISP_IMPL_OutBufPadding(u32DevId, pstChnInfo, &pstDevInfo->stPrevOutBuf, pstOutBufQueue, u32X, u32Y,
                                        u32Width, u32Height);
    }
}

MI_VDISP_OutBufInfo_t *MI_VDISP_IMPL_FindOutPutBuf(MI_PHY PhyAddr, MI_U32 u32ChnId,
                                                   MI_VDISP_IMPL_OutBufQueue_t *pstOutBufQueue)
{
    MI_VDISP_OutBufInfo_t *pstOutBufInfo = NULL;
    MI_U32                 u32Write      = pstOutBufQueue->u32Write;
    MI_U32                 u32Idx        = pstOutBufQueue->u32Done;
    MI_PHY                 phyStart;
    MI_PHY                 phyEnd;

    if (u32Idx == u32Write)
        DBG_KMSG(837, "vdisp buf queue is empty");
    while (u32Idx != u32Write)
    {
        phyStart = pstOutBufQueue->pstOutBufInfo[u32Idx].pstSysBufInfo->stFrameData.phyAddr[0];
        phyEnd   = phyStart + pstOutBufQueue->pstOutBufInfo[u32Idx].pstSysBufInfo->stFrameData.u32BufSize;
        DBG_KMSG(843, "idx= %d, out= %x, d= %d, start= %llx, phy= %llx, end= %llx\n\n", u32Idx,
                 (unsigned int)(MI_VIRT)pstOutBufQueue->pstOutBufInfo[u32Idx].pstSysBufInfo, pstOutBufQueue->u32Done,
                 phyStart, PhyAddr, phyEnd);
        if (PhyAddr >= phyStart && PhyAddr < phyEnd)
        {
            pstOutBufInfo = &pstOutBufQueue->pstOutBufInfo[u32Idx];
            break;
        }
        u32Idx = VDISP_QUEUE_NEXT(852, u32Idx, pstOutBufQueue->u32OutputTaskMax);
    }
    if (!pstOutBufInfo)
        DBG_KMSG(857, "input buffer phy= %llx is not requested from vdisp\n\n", PhyAddr);

    return pstOutBufInfo;
}

MI_BOOL MI_VDISP_IMPL_IsDoneInFreeFrameRate(MI_U32 u32DevId, MI_VDISP_IMPL_DevInfo_t *pstDevInfo,
                                            MI_VDISP_IMPL_OutBufQueue_t *pstOutBufQueue,
                                            MI_VDISP_OutBufInfo_t *      pstOutBufInfo)
{
    MI_BOOL                  bWait = pstDevInfo->eDevStatus != E_VDISP_DEV_STOP;
    MI_VDISP_IMPL_ChnInfo_t *pstChnInfo;
    MI_U32                   u32ChnId;

    if (!MI_VDISP_IMPL_AllSubBufDoneCheck(u32DevId, pstOutBufInfo, pstOutBufQueue, bWait))
        return FALSE;

    for (u32ChnId = VDISP_OVERLAY_CHN_START; u32ChnId < VDISP_MAX_CHN_NUM; u32ChnId++)
    {
        pstChnInfo = &g_stVdispModRes.astDevInfo[u32DevId].astChnInfo[u32ChnId];
        if (pstChnInfo->eChnStatus == E_VDISP_INPUTPORT_ENABLED && bWait
            && !pstOutBufInfo->apstOverlayBufInfo[u32ChnId - VDISP_OVERLAY_CHN_START])
            return FALSE;
    }
    _MI_VDISP_IMPL_FinishSubBuf(u32DevId, pstOutBufInfo, pstOutBufQueue);

    return TRUE;
}

MI_BOOL MI_VDISP_IMPL_IsDoneInFixFrameRate(MI_U32 u32DevId, MI_VDISP_IMPL_DevInfo_t *pstDevInfo,
                                           MI_VDISP_IMPL_OutBufQueue_t *pstOutBufQueue,
                                           MI_VDISP_OutBufInfo_t *      pstOutBufInfo)
{
    MI_VDISP_IMPL_ChnInfo_t *pstChnInfo;
    MI_U32                   u32ChnId;
    MI_U64                   u64Diff;
    MI_U32                   u32PeriodMs;
    MI_S32                   s32JitterUs;

    if (!CamOsAtomicRead(&pstDevInfo->stTimer.bTriggered)
        || !MI_VDISP_IMPL_AllSubBufDoneCheck(u32DevId, pstOutBufInfo, pstOutBufQueue, FALSE))
        return FALSE;
    _MI_VDISP_IMPL_FinishSubBuf(u32DevId, pstOutBufInfo, pstOutBufQueue);

    for (u32ChnId = 0; u32ChnId < VDISP_OVERLAY_CHN_START; u32ChnId++)
    {
        pstChnInfo = &g_stVdispModRes.astDevInfo[u32DevId].astChnInfo[u32ChnId];
        if (pstChnInfo->eChnStatus >= E_VDISP_INPUTPORT_ENABLED)
        {
            pstChnInfo->bCanSkipAlloc = TRUE;
            if (pstOutBufInfo->eSubBufStatus[u32ChnId] == E_MI_VDISP_NULL)
                pstChnInfo->u32NullCnt++;
        }
    }

    u64Diff     = _MI_VDISP_IMPL_GetCurStc() - pstDevInfo->stTimer.u64OutTickStamp;
    u32PeriodMs = 1000 / pstDevInfo->stOutPortAttr.u32FrmRate;
    s32JitterUs =
        1000000 / pstDevInfo->stOutPortAttr.u32FrmRate - u32PeriodMs * 1000 + pstDevInfo->s32OutJitterUs;
    if (u64Diff < s32JitterUs)
        pstDevInfo->s32OutJitterUs = s32JitterUs - (MI_S32)u64Diff;
    else
        pstDevInfo->s32OutJitterUs = s32JitterUs;
    u32PeriodMs += pstDevInfo->s32OutJitterUs / 1000;
    pstDevInfo->s32OutJitterUs = pstDevInfo->s32OutJitterUs % 1000;

    CamOsAtomicSet(&pstDevInfo->stTimer.bTriggered, 0);
    g_miSysInternalApis.mi_sys_ModTimer(pstDevInfo->hDevSysHandle, pstDevInfo->stTimer.sysHwTimerOutputTaskHandle,
                                        u32PeriodMs, 1);
    g_miSysInternalApis.mi_sys_EnableTimer(pstDevInfo->hDevSysHandle, pstDevInfo->stTimer.sysHwTimerOutputTaskHandle);

    return TRUE;
}

void MI_VDISP_IMPL_ClearOverlayInputTask(MI_U32 u32DevId, MI_U32 u32ChnId)
{
    MI_VDISP_IMPL_DevInfo_t *    pstDevInfo     = &g_stVdispModRes.astDevInfo[u32DevId];
    MI_VDISP_IMPL_ChnInfo_t *    pstChnInfo     = &pstDevInfo->astChnInfo[u32ChnId];
    MI_VDISP_IMPL_OutBufQueue_t *pstOutBufQueue = &pstDevInfo->stOutBufQueue;
    MI_U32                       u32Idx;

    for (u32Idx = 0; u32Idx < pstOutBufQueue->u32OutputTaskMax; u32Idx++)
    {
        if (pstOutBufQueue->pstOutBufInfo[u32Idx].apstOverlayBufInfo[u32ChnId - VDISP_OVERLAY_CHN_START])
        {
            CamOsAtomicDecReturn(&pstChnInfo->stAtomSubTask);
            pstOutBufQueue->pstOutBufInfo[u32Idx].apstOverlayBufInfo[u32ChnId - VDISP_OVERLAY_CHN_START] = NULL;
        }
    }
}

void MI_VDISP_IMPL_InitSubBufInfo(MI_SYS_BufInfo_t *pstSubBuf, MI_U64 u64TargetPts, MI_VDISP_InputChnAttr_t *pstChnAttr,
                                  MI_SYS_BufInfo_t *pstOutputBuf, MI_SYS_FrameBufExtraConfig_t *pstBufExtraConf)
{
    MI_U32 u32PlaneNum  = 0;
    MI_U32 u32Idx       = 0;
    MI_U32 u32Offset[3] = {0};

    CamOsMemset(pstSubBuf, 0, sizeof(*pstSubBuf));
    pstSubBuf->u64Pts                     = u64TargetPts;
    pstSubBuf->eBufType                   = E_MI_SYS_BUFDATA_FRAME;
    pstSubBuf->stFrameData.eCompressMode  = pstOutputBuf->stFrameData.eCompressMode;
    pstSubBuf->stFrameData.eFieldType     = pstOutputBuf->stFrameData.eFieldType;
    pstSubBuf->stFrameData.eFrameScanMode = pstOutputBuf->stFrameData.eFrameScanMode;
    pstSubBuf->stFrameData.ePixelFormat   = pstOutputBuf->stFrameData.ePixelFormat;
    pstSubBuf->stFrameData.eTileMode      = pstOutputBuf->stFrameData.eTileMode;
    pstSubBuf->stFrameData.ePhylayoutType = NORMAL_FRAME_DATA;
    pstSubBuf->stFrameData.u16Height      = pstChnAttr->u32OutHeight;
    pstSubBuf->stFrameData.u16Width       = pstChnAttr->u32OutWidth;

    switch (pstOutputBuf->stFrameData.ePixelFormat)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
            u32PlaneNum                       = 1;
            pstSubBuf->stFrameData.u32BufSize = pstChnAttr->u32OutWidth * pstChnAttr->u32OutHeight * 2;
            u32Offset[0] = pstOutputBuf->stFrameData.u32Stride[0] * pstChnAttr->u32OutY + pstChnAttr->u32OutX * 2;
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            u32PlaneNum                       = 2;
            pstSubBuf->stFrameData.u32BufSize = pstChnAttr->u32OutWidth * pstChnAttr->u32OutHeight * 3 / 2;
            u32Offset[0] = pstOutputBuf->stFrameData.u32Stride[0] * pstChnAttr->u32OutY + pstChnAttr->u32OutX;
            u32Offset[1] = pstOutputBuf->stFrameData.u32Stride[1] * (pstChnAttr->u32OutY / 2) + pstChnAttr->u32OutX;
            break;
        default:
            MI_BUG_ON(1009, TRUE);
            return;
    }
    for (u32Idx = 0; u32Idx < u32PlaneNum; u32Idx++)
    {
        pstSubBuf->stFrameData.u32Stride[u32Idx] = pstOutputBuf->stFrameData.u32Stride[u32Idx];
        pstSubBuf->stFrameData.phyAddr[u32Idx]   = pstOutputBuf->stFrameData.phyAddr[u32Idx] + u32Offset[u32Idx];
        if (pstOutputBuf->stFrameData.pVirAddr[u32Idx])
            pstSubBuf->stFrameData.pVirAddr[u32Idx] =
                (char *)pstOutputBuf->stFrameData.pVirAddr[u32Idx] + u32Offset[u32Idx];
    }
}

static MI_S32 _MI_VDISP_IMPL_OnPollingAsyncOutputTaskConfig(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                                            mi_sys_ChnTaskOutBufConfig_t *    pstOutBufConfig,
                                                            MI_U32 u32TimeoutMs, void *pUsrData)
{
    MI_U32                       u32DevId;
    MI_S32                       s32Ret     = MI_VDISP_ERR_FAIL;
    MI_VDISP_IMPL_OutBufQueue_t *pstOutBufQueue;
    MI_VDISP_IMPL_DevInfo_t *    pstDevInfo = (MI_VDISP_IMPL_DevInfo_t *)pUsrData;
    MI_VDISP_OutputPortAttr_t *  pstOutPutAttr;

    u32DevId = pstDevInfo->u32DevId;
    VDISP_DEV_DOWN_READ(1038, u32DevId, MI_VDISP_ERR_MOD_NOT_INIT);
    if (pstOutBufConfig->u16ChnId != 0)
        goto EXIT;
    if (pstDevInfo->eDevStatus != E_VDISP_DEV_START)
    {
        DBG_KMSG(1049, "dev %d is not started!\n", pstDevInfo->u32DevId);
        goto EXIT;
    }
    pstOutBufQueue = &pstDevInfo->stOutBufQueue;
    CamOsMutexLock(&pstOutBufQueue->stQueueMutex);
    if (VDISP_QUEUE_NEXT(1056, pstOutBufQueue->u32Write, pstOutBufQueue->u32OutputTaskMax) == pstOutBufQueue->u32Done)
    {
        CamOsMutexUnlock(&pstOutBufQueue->stQueueMutex);
        goto EXIT;
    }
    CamOsMutexUnlock(&pstOutBufQueue->stQueueMutex);

    pstOutPutAttr                                                            = &pstDevInfo->stOutPortAttr;
    pstOutBufConfig->bNeedAllocOutputBuf[0]                                  = TRUE;
    pstOutBufConfig->astOutputPortPerfBufConfig[0].u64TargetPts              = 0;
    pstOutBufConfig->astOutputPortPerfBufConfig[0].eBufType                  = E_MI_SYS_BUFDATA_FRAME;
    pstOutBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
    pstOutBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.eFormat        = pstOutPutAttr->ePixelFormat;
    pstOutBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Width       = pstOutPutAttr->u32Width;
    pstOutBufConfig->astOutputPortPerfBufConfig[0].stFrameCfg.u16Height      = pstOutPutAttr->u32Height;
    s32Ret                                                                   = MI_SUCCESS;

EXIT:
    VDISP_DEV_UP_READ(u32DevId);

    return s32Ret;
}

mi_sys_TaskPrepareRes_e MI_VDISP_IMPL_OnPrepareAsyncOutputTaskMetaInfo(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                                                       mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                                       void *                      pUsrData)
{
    return E_MI_SYS_TASK_PREPARE_SUCCESS;
}

mi_sys_TaskStatus_e MI_VDISP_IMPL_EnqueueAsyncOutputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                                         mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_U32                       u32DevId;
    MI_VDISP_IMPL_DevInfo_t *    pstDevInfo = (MI_VDISP_IMPL_DevInfo_t *)pUsrData;
    MI_S32                       s32Ret     = E_MI_SYS_TASK_RUNING;
    MI_VDISP_OutBufInfo_t *      pstOutBufInfo;
    MI_VDISP_IMPL_OutBufQueue_t *pstOutBufQueue;

    u32DevId = pstDevInfo->u32DevId;
    VDISP_DEV_DOWN_READ(1100, u32DevId, E_MI_SYS_TASK_DROP);
    DBG_VDISP(1102, "dev= %d\n", u32DevId);
    if (pstDevInfo->eDevStatus != E_VDISP_DEV_START)
    {
        DBG_KMSG(1106, "dev %d is not started!\n", u32DevId);
        s32Ret = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }
    if (!pstOutputTask->pastOutputPortBufInfo[0])
    {
        DBG_KMSG(1113, "Output buf is null, dev= %d\n", u32DevId);
        s32Ret = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }
    pstOutBufQueue = &pstDevInfo->stOutBufQueue;
    CamOsMutexLock(&pstOutBufQueue->stQueueMutex);
    pstOutBufInfo                = &pstOutBufQueue->pstOutBufInfo[pstOutBufQueue->u32Write];
    pstOutBufInfo->pstSysBufInfo = pstOutputTask->pastOutputPortBufInfo[0];
    MI_COMMON_RGNSUB_InitClipRgn(&pstOutBufInfo->dirtyRGN, NULL);
    DBG_KMSG(1126, "dev= %d, out= %x, phy= %llx, w= %d, d= %d\n", u32DevId,
             (unsigned int)(MI_VIRT)pstOutBufInfo->pstSysBufInfo, pstOutBufInfo->pstSysBufInfo->stFrameData.phyAddr[0],
             pstOutBufQueue->u32Write, pstOutBufQueue->u32Done);
    pstOutBufQueue->u32Write = VDISP_QUEUE_NEXT(1130, pstOutBufQueue->u32Write, pstOutBufQueue->u32OutputTaskMax);
    CamOsAtomicIncReturn(&pstDevInfo->stAtomOutTask);
    CamOsMutexUnlock(&pstOutBufQueue->stQueueMutex);

EXIT:
    VDISP_DEV_UP_READ(u32DevId);
    DBG_VDISP(1142, "dev= %d, ret= [0x%x]\n", u32DevId, s32Ret);

    return s32Ret;
}

static MI_S32 _MI_VDISP_IMPL_BarrierAsyncOutputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                                    mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    return MI_SUCCESS;
}

mi_sys_TaskStatus_e MI_VDISP_IMPL_CheckOutputTaskStatus(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                                        mi_sys_ChnOutputTaskInfo_t *      pstOutputTask,
                                                        MI_U64 u64MillsecAfterTaskEnqueuedvoid, void *pUsrData)
{
    MI_VDISP_IMPL_DevInfo_t *    pstDevInfo = (MI_VDISP_IMPL_DevInfo_t *)pUsrData;
    MI_U32                       u32DevId   = pstDevInfo->u32DevId;
    MI_S32                       s32Ret     = E_MI_SYS_TASK_RUNING;
    MI_VDISP_OutBufInfo_t *      pstOutBufInfo;
    MI_VDISP_IMPL_OutBufQueue_t *pstOutBufQueue = &pstDevInfo->stOutBufQueue;
    MI_BOOL                      IsDone         = FALSE;
    MI_U32                       u32ChnId;
    MI_VDISP_IMPL_ChnInfo_t *    pstChnInfo;

    VDISP_DEV_DOWN_READ(1171, u32DevId, E_MI_SYS_TASK_DROP);
    DBG_VDISP(1173, "dev= %d\n", u32DevId);
    CamOsMutexLock(&pstOutBufQueue->stQueueMutex);
    pstOutBufInfo = &pstOutBufQueue->pstOutBufInfo[pstOutBufQueue->u32Done];
    if (pstOutBufInfo->pstSysBufInfo != pstOutputTask->pastOutputPortBufInfo[0])
        goto EXIT;

    if (pstDevInfo->stOutPortAttr.u32FrmRate)
    {
        IsDone = MI_VDISP_IMPL_IsDoneInFixFrameRate(u32DevId, pstDevInfo, pstOutBufQueue, pstOutBufInfo);
        if (IsDone == TRUE)
        {
            pstOutBufInfo->bAllSubBufDone = TRUE;
            s32Ret                        = E_MI_SYS_TASK_DONE;
        }
        goto EXIT;
    }

    IsDone = MI_VDISP_IMPL_IsDoneInFreeFrameRate(u32DevId, pstDevInfo, pstOutBufQueue, pstOutBufInfo);
    if (!IsDone)
        goto EXIT;
    for (u32ChnId = 0; u32ChnId < VDISP_OVERLAY_CHN_START; u32ChnId++)
    {
        pstChnInfo = &g_stVdispModRes.astDevInfo[u32DevId].astChnInfo[u32ChnId];
        if (pstOutBufInfo->eSubBufStatus[u32ChnId] != E_MI_VDISP_DROP
            && pstChnInfo->eChnStatus == E_VDISP_INPUTPORT_ENABLED)
            break;
    }
    if (u32ChnId == VDISP_OVERLAY_CHN_START && (pstDevInfo->u64EnableChns & 0xffff))
    {
        pstOutBufInfo->bDrop = TRUE;
        s32Ret               = E_MI_SYS_TASK_DROP;
    }
    else
    {
        pstOutBufInfo->bAllSubBufDone = TRUE;
        s32Ret                        = E_MI_SYS_TASK_DONE;
    }

EXIT:
    CamOsMutexUnlock(&pstOutBufQueue->stQueueMutex);
    VDISP_DEV_UP_READ(u32DevId);
    DBG_VDISP(1228, "dev= %d, ret= [0x%x]\n", u32DevId, s32Ret);

    return s32Ret;
}

mi_sys_TaskStatus_e MI_VDISP_IMPL_DequeueOutputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                                    mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_VDISP_IMPL_DevInfo_t *         pstDevInfo     = (MI_VDISP_IMPL_DevInfo_t *)pUsrData;
    MI_VDISP_IMPL_OutBufQueue_t *     pstOutBufQueue = &pstDevInfo->stOutBufQueue;
    MI_VDISP_IMPL_ChnInfo_t *         pstChnInfo;
    MI_U32                            u32Done, u32Idx, u32ChnId;
    MI_U32                            u32DevId            = pstDevInfo->u32DevId;
    MI_VDISP_IMPL_RectangleOverlay_t *pstRectangleOverlay = &pstDevInfo->stRectangleOverlay;
    MI_VDISP_IMPL_OverlayDoneInfo_t * pstOverlayDoneBuf;
    MI_SYS_BufInfo_t *                pstOverlayOutBuf;
    MI_S32                            s32Ret = E_MI_SYS_TASK_DONE;

    VDISP_DEV_DOWN_READ(1247, u32DevId, E_MI_SYS_TASK_DROP);
    CamOsMutexLock(&pstOutBufQueue->stQueueMutex);
    u32Done = pstOutBufQueue->u32Done;
    for (u32ChnId = VDISP_OVERLAY_CHN_START; u32ChnId < VDISP_MAX_CHN_NUM; u32ChnId++)
    {
        pstChnInfo = &g_stVdispModRes.astDevInfo[u32DevId].astChnInfo[u32ChnId];
        if (pstChnInfo->stSyncInfo.u32SyncRead != VDISP_SYNC_NONE && pstChnInfo->stSyncInfo.u32SyncRead == u32Done
            && VDISP_CHN_IS_ACTIVE(pstChnInfo))
        {
            MI_VDISP_IMPL_DeleteAndGenerateOverlayRectangle(pstDevInfo, u32ChnId);
            pstChnInfo->stSyncInfo.u32SyncRead = VDISP_SYNC_NONE;
            break;
        }
    }

    for (u32Idx = 0; u32Idx < pstRectangleOverlay->u32RectangleCnt; u32Idx++)
    {
        MI_VDISP_InputChnAttr_t    stChnAttr = {0};
        MI_BOOL                    bMatch    = FALSE;
        MI_VDISP_IMPL_Rectangle_t *pstRect   = &pstRectangleOverlay->stRect[u32Idx];

        u32ChnId         = pstRect->u32ChnId;
        pstChnInfo       = &g_stVdispModRes.astDevInfo[u32DevId].astChnInfo[u32ChnId];
        pstOverlayOutBuf = pstOutBufQueue->pstOutBufInfo[u32Done].apstOverlayBufInfo[u32ChnId - VDISP_OVERLAY_CHN_START];
        if (pstOverlayOutBuf)
        {
            if (pstChnInfo->stSyncInfo.u32SyncRead != VDISP_SYNC_NONE
                && pstChnInfo->stSyncInfo.u32SyncRead != pstOutBufQueue->u32Done)
            {
                if (pstOverlayOutBuf->stFrameData.u16Height == pstChnInfo->stSyncInfo.u32Height
                    && pstOverlayOutBuf->stFrameData.u16Width == pstChnInfo->stSyncInfo.u32Width)
                {
                    bMatch                 = TRUE;
                    stChnAttr.u32OutX      = pstChnInfo->stSyncInfo.u32X;
                    stChnAttr.u32OutY      = pstChnInfo->stSyncInfo.u32Y;
                    stChnAttr.u32OutWidth  = pstChnInfo->stSyncInfo.u32Width;
                    stChnAttr.u32OutHeight = pstChnInfo->stSyncInfo.u32Height;
                }
                else
                {
                    DBG_WRN(1296, "stSyncInfo w or h not equal, (%d, %d) != (%d, %d)\n",
                            pstOverlayOutBuf->stFrameData.u16Width, pstOverlayOutBuf->stFrameData.u16Height,
                            pstChnInfo->stSyncInfo.u32Width, pstChnInfo->stSyncInfo.u32Height);
                }
            }
            else
            {
                if (pstOverlayOutBuf->stFrameData.u16Height == pstChnInfo->stChnAttr.u32OutHeight
                    && pstOverlayOutBuf->stFrameData.u16Width == pstChnInfo->stChnAttr.u32OutWidth)
                {
                    bMatch = TRUE;
                    CamOsMemcpy(&stChnAttr, &pstChnInfo->stChnAttr, sizeof(stChnAttr));
                }
                else
                {
                    DBG_WRN(1311, "pstChnInfo w or h not equal, (%d, %d) != (%d, %d)\n",
                            pstOverlayOutBuf->stFrameData.u16Width, pstOverlayOutBuf->stFrameData.u16Height,
                            pstChnInfo->stChnAttr.u32OutWidth, pstChnInfo->stChnAttr.u32OutHeight);
                }
            }
        }
        if (bMatch)
            MI_VDISP_IMPL_OutBufBliting(u32DevId, &stChnAttr, pstRect, &pstOutBufQueue->pstOutBufInfo[u32Done],
                                        pstOverlayOutBuf);
        else
            MI_VDISP_IMPL_OutBufPadding(u32DevId, pstChnInfo, &pstDevInfo->stPrevOutBuf, pstOutBufQueue, pstRect->u32X,
                                        pstRect->u32Y, pstRect->u32Width, pstRect->u32Height);
    }

    for (u32ChnId = VDISP_OVERLAY_CHN_START; u32ChnId < VDISP_MAX_CHN_NUM; u32ChnId++)
    {
        pstChnInfo       = &g_stVdispModRes.astDevInfo[u32DevId].astChnInfo[u32ChnId];
        pstOverlayOutBuf = pstOutBufQueue->pstOutBufInfo[u32Done].apstOverlayBufInfo[u32ChnId - VDISP_OVERLAY_CHN_START];
        if (pstOverlayOutBuf)
        {
            DBG_KMSG(1340, "chn= %d, chn_sta= %d, sub_out= %x, w= %d, r= %d, d= %d\n", u32ChnId,
                     pstChnInfo->eChnStatus, (unsigned int)(MI_VIRT)pstOverlayOutBuf, pstOutBufQueue->u32Write,
                     pstOutBufQueue->au32Read[u32ChnId], pstOutBufQueue->u32Done);
            pstChnInfo->u32DoneCnt++;
            pstOverlayDoneBuf = CamOsMemAlloc(sizeof(*pstOverlayDoneBuf));
            if (pstOverlayDoneBuf)
            {
                pstOverlayDoneBuf->pstDoneBuf = pstOverlayOutBuf;
                CAM_OS_LIST_ADD_TAIL(&pstOverlayDoneBuf->stListNode, &pstChnInfo->OverlayDoneListHead);
            }
            else
            {
                DBG_ERR(1345, "fail to alloc mem!\n");
                CamOsAtomicDecReturn(&pstChnInfo->stAtomSubTask);
            }
        }
        else if (pstChnInfo->eChnStatus == E_VDISP_INPUTPORT_INIT || VDISP_CHN_IS_ACTIVE(pstChnInfo))
        {
            DBG_KMSG(1363, "chn= %d, sub_out= 0x0, w= %d, r= %d, d= %d\n", u32ChnId, pstOutBufQueue->u32Write,
                     pstOutBufQueue->au32Read[u32ChnId], pstOutBufQueue->u32Done);
            pstChnInfo->u32NullCnt++;
            if (pstOutBufQueue->au32Read[u32ChnId] == pstOutBufQueue->u32Write)
            {
                DBG_KMSG(1369, "No empty output buffer remained, chn= %d, w= %d, r= %d, d= %d!\n", u32ChnId,
                         pstOutBufQueue->u32Write, pstOutBufQueue->au32Read[u32ChnId], pstOutBufQueue->u32Done);
            }
            else if (pstOutBufQueue->au32Read[u32ChnId] == pstOutBufQueue->u32Done)
            {
                DBG_KMSG(1375, "not input in time!\n");
                pstOutBufQueue->au32Read[u32ChnId] =
                    VDISP_QUEUE_NEXT(1376, pstOutBufQueue->au32Read[u32ChnId], pstOutBufQueue->u32OutputTaskMax);
            }
        }
    }

    MI_VDISP_IMPL_FillBufNotReady(&g_stVdispModRes.stRgnsubHandle[u32DevId],
                                  pstOutBufQueue->pstOutBufInfo[u32Done].pstSysBufInfo,
                                  &pstOutBufQueue->pstOutBufInfo[u32Done].dirtyRGN,
                                  pstDevInfo->stOutPortAttr.u32BgColor);
    MI_COMMON_RGNSUB_EmptyClipRgn(&g_stVdispModRes.stRgnsubHandle[u32DevId],
                                  &pstOutBufQueue->pstOutBufInfo[u32Done].dirtyRGN);
    DBG_KMSG(1393, "done out buf= %x, phy= %llx\n", (unsigned int)(MI_VIRT)pstOutputTask->pastOutputPortBufInfo[0],
             pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.phyAddr[0]);
    if (!pstOutBufQueue->pstOutBufInfo[u32Done].bDrop)
    {
        CamOsMemcpy(&pstDevInfo->stPrevOutBuf, pstOutBufQueue->pstOutBufInfo[u32Done].pstSysBufInfo,
                    sizeof(pstDevInfo->stPrevOutBuf));
        pstDevInfo->u32OutDoneCnt++;
    }
    else
    {
        s32Ret = E_MI_SYS_TASK_DROP;
    }
    CamOsMemset(&pstOutBufQueue->pstOutBufInfo[u32Done], 0, sizeof(pstOutBufQueue->pstOutBufInfo[u32Done]));

    for (u32ChnId = 0; u32ChnId < VDISP_OVERLAY_CHN_START; u32ChnId++)
    {
        pstChnInfo = &g_stVdispModRes.astDevInfo[u32DevId].astChnInfo[u32ChnId];
        if (VDISP_CHN_IS_ACTIVE(pstChnInfo) && pstOutBufQueue->u32Done == pstOutBufQueue->au32Read[u32ChnId])
            pstOutBufQueue->au32Read[u32ChnId] =
                VDISP_QUEUE_NEXT(1419, pstOutBufQueue->au32Read[u32ChnId], pstOutBufQueue->u32OutputTaskMax);
    }
    pstOutBufQueue->u32Done = VDISP_QUEUE_NEXT(1425, u32Done, pstOutBufQueue->u32OutputTaskMax);
    CamOsMutexUnlock(&pstOutBufQueue->stQueueMutex);
    CamOsAtomicDecReturn(&pstDevInfo->stAtomOutTask);
    if (pstDevInfo->stOutDebug.u32Cnt)
    {
        pstDevInfo->stOutDebug.u32Cnt--;
        MI_VDISP_IMPL_WriteOutTaskFile(pstDevInfo, pstOutputTask->pastOutputPortBufInfo[0]);
    }
    VDISP_DEV_UP_READ(u32DevId);
    DBG_VDISP(1440, "dev= %d\n", u32DevId);

    return s32Ret;
}

mi_sys_TaskPrepareRes_e MI_VDISP_IMPL_OnPreProcessInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                                            mi_sys_ChnInputTaskInfo_t *       pstInputTask,
                                                            mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    MI_VDISP_IMPL_DevInfo_t *    pstDevInfo = (MI_VDISP_IMPL_DevInfo_t *)pUsrData;
    MI_U32                       u32DevId   = pstDevInfo->u32DevId;
    MI_S32                       s32Ret     = E_MI_SYS_TASK_PREPARE_SUCCESS;
    MI_VDISP_IMPL_ChnInfo_t *    pstChnInfo;
    MI_VDISP_IMPL_OutBufQueue_t *pstOutBufQueue = &pstDevInfo->stOutBufQueue;

    MI_BUG_ON(1459, !pstInputTask);
    VDISP_DEV_DOWN_READ(1461, u32DevId, E_MI_SYS_TASK_PREPARE_DROP);
    DBG_VDISP(1463, "dev= %d\n", u32DevId);
    if (pstInputTask->u16ChnId < VDISP_OVERLAY_CHN_START)
    {
        g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstDevInfo->hDevSysHandle, 0, -1, FALSE);
        goto EXIT;
    }
    pstChnInfo = &g_stVdispModRes.astDevInfo[u32DevId].astChnInfo[pstInputTask->u16ChnId];
    if (pstDevInfo->eDevStatus != E_VDISP_DEV_START || pstChnInfo->eChnStatus != E_VDISP_INPUTPORT_ENABLED)
    {
        DBG_KMSG(1472, "dev %d or chn %d is not started, dev status %d, chn status %d\n", u32DevId,
                 pstInputTask->u16ChnId, pstDevInfo->eDevStatus, pstChnInfo->eChnStatus);
        s32Ret = E_MI_SYS_TASK_PREPARE_DROP;
        goto EXIT;
    }
    CamOsMutexLock(&pstOutBufQueue->stQueueMutex);
    if (pstOutBufQueue->au32Read[pstInputTask->u16ChnId] == pstOutBufQueue->u32Write)
        s32Ret = E_MI_SYS_TASK_PREPARE_DROP;
    CamOsMutexUnlock(&pstOutBufQueue->stQueueMutex);

EXIT:
    VDISP_DEV_UP_READ(u32DevId);
    DBG_VDISP(1498, "dev= %d, ret= [0x%x]\n", u32DevId, s32Ret);

    return s32Ret;
}

mi_sys_TaskStatus_e MI_VDISP_IMPL_EnqueueInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                                   mi_sys_ChnInputTaskInfo_t *       pstInputTask,
                                                   mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    MI_VDISP_IMPL_DevInfo_t *    pstDevInfo = (MI_VDISP_IMPL_DevInfo_t *)pUsrData;
    MI_VDISP_IMPL_OutBufQueue_t *pstOutBufQueue;
    MI_VDISP_IMPL_ChnInfo_t *    pstChnInfo;
    MI_VDISP_OutBufInfo_t *      pstOutBufInfo;
    MI_U32                       u32ChnId;
    MI_U32                       u32DevId;
    MI_S32                       s32Ret = E_MI_SYS_TASK_DONE;

    MI_BUG_ON(1515, !pstInputTask);
    u32DevId       = pstDevInfo->u32DevId;
    u32ChnId       = pstInputTask->u16ChnId;
    pstOutBufQueue = &pstDevInfo->stOutBufQueue;
    pstChnInfo     = &g_stVdispModRes.astDevInfo[u32DevId].astChnInfo[u32ChnId];

    VDISP_DEV_DOWN_READ(1523, u32DevId, E_MI_SYS_TASK_DROP);
    DBG_VDISP(1524, "dev= %d\n", u32DevId);
    if (!pstInputTask->pastInputPortBufInfo[0])
    {
        DBG_ERR(1531, "Input buf is null, chn= %d\n", u32ChnId);
        s32Ret = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }

    if (u32ChnId >= VDISP_OVERLAY_CHN_START)
    {
        MI_U32 u32Read;

        if (pstDevInfo->eDevStatus != E_VDISP_DEV_START)
        {
            DBG_WRN(1541, "dev %d is not started!\n", u32DevId);
            s32Ret = E_MI_SYS_TASK_DROP;
            goto EXIT;
        }
        if (pstChnInfo->eChnStatus != E_VDISP_INPUTPORT_ENABLED)
        {
            DBG_WRN(1548, "dev %d chn %d is not started!\n", u32DevId, u32ChnId);
            s32Ret = E_MI_SYS_TASK_DROP;
            goto EXIT;
        }
        CamOsMutexLock(&pstOutBufQueue->stQueueMutex);
        u32Read = pstOutBufQueue->au32Read[u32ChnId];
        pstOutBufQueue->pstOutBufInfo[u32Read].apstOverlayBufInfo[u32ChnId - VDISP_OVERLAY_CHN_START] =
            pstInputTask->pastInputPortBufInfo[0];
        DBG_KMSG(1559, "dev= %d, chn= %d, in= %x, w= %d, r= %d, d= %d", u32DevId, u32ChnId,
                 (unsigned int)(MI_VIRT)pstInputTask->pastInputPortBufInfo[0], pstOutBufQueue->u32Write,
                 pstOutBufQueue->au32Read[u32ChnId], pstOutBufQueue->u32Done);
        pstOutBufQueue->au32Read[u32ChnId] = VDISP_QUEUE_NEXT(1563, u32Read, pstOutBufQueue->u32OutputTaskMax);
        CamOsMutexUnlock(&pstOutBufQueue->stQueueMutex);
        CamOsAtomicIncReturn(&pstChnInfo->stAtomSubTask);
        if (!pstDevInfo->stOutPortAttr.u32FrmRate && !(pstDevInfo->u64EnableChns & 0xffff))
            g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstDevInfo->hDevSysHandle, 0, -1, FALSE);
        s32Ret = E_MI_SYS_TASK_RUNING;
    }
    else
    {
        CamOsMutexLock(&pstOutBufQueue->stQueueMutex);
        pstOutBufInfo = MI_VDISP_IMPL_FindOutPutBuf(pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[0],
                                                    u32ChnId, pstOutBufQueue);
        if (!pstOutBufInfo)
        {
            CamOsMutexUnlock(&pstOutBufQueue->stQueueMutex);
            VDISP_DEV_UP_READ(u32DevId);
            return E_MI_SYS_TASK_DROP;
        }
        pstOutBufInfo->s64TaskBufContentTimeStampInNS = pstInputTask->s64TaskBufContentTimeStampInNS;
        DBG_KMSG(1591, "dev= %d, chn= %d, in= %x, phy= %llx, w= %d, r= %d, d= %d", u32DevId, u32ChnId,
                 (unsigned int)(MI_VIRT)pstInputTask->pastInputPortBufInfo[0],
                 pstInputTask->pastInputPortBufInfo[0]->stFrameData.phyAddr[0], pstOutBufQueue->u32Write,
                 pstOutBufQueue->au32Read[u32ChnId], pstOutBufQueue->u32Done);
        pstOutBufInfo->eSubBufStatus[u32ChnId] = E_MI_VDISP_DONE;
        pstChnInfo->u32DoneCnt++;
        if (CamOsAtomicRead(&pstDevInfo->stTimer.bTriggered)
            && pstOutBufInfo->pstSysBufInfo == pstOutBufQueue->pstOutBufInfo[pstOutBufQueue->u32Done].pstSysBufInfo)
        {
            if (pstOutBufQueue->au32Read[u32ChnId] == pstOutBufQueue->u32Write)
            {
                DBG_KMSG(1603, "No empty output buffer remained, chn= %d, w= %d, r= %d, d= %d!\n", u32ChnId,
                         pstOutBufQueue->u32Write, pstOutBufQueue->au32Read[u32ChnId], pstOutBufQueue->u32Done);
            }
            else
            {
                DBG_KMSG(1608, "skip alloc!\n");
                pstOutBufQueue->au32Read[u32ChnId] =
                    VDISP_QUEUE_NEXT(1609, pstOutBufQueue->au32Read[u32ChnId], pstOutBufQueue->u32OutputTaskMax);
            }
        }
        CamOsMutexUnlock(&pstOutBufQueue->stQueueMutex);
        g_miSysInternalApis.mi_sys_NotifyWakeupIsrEvent(pstDevInfo->hDevSysHandle, 0, -1, FALSE);
    }

    if (pstChnInfo->stInDebug.u32Cnt)
    {
        pstChnInfo->stInDebug.u32Cnt--;
        MI_VDISP_IMPL_WriteInTaskFile(pstChnInfo, pstInputTask->pastInputPortBufInfo[0]);
    }

EXIT:
    VDISP_DEV_UP_READ(u32DevId);
    DBG_VDISP(1628, "dev=%d, ret= [0x%x]\n", u32DevId, s32Ret);

    return s32Ret;
}

MI_S32 MI_VDISP_IMPL_BarrierInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                      mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                      void *pUsrData)
{
    return MI_SUCCESS;
}

mi_sys_TaskStatus_e MI_VDISP_IMPL_CheckInputTaskStatus(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                                       mi_sys_ChnInputTaskInfo_t *       pstInputTask,
                                                       MI_U64 u64MillsecAfterTaskEnqueued, void *pUsrData)
{
    MI_VDISP_IMPL_DevInfo_t *        pstDevInfo = (MI_VDISP_IMPL_DevInfo_t *)pUsrData;
    MI_VDISP_IMPL_ChnInfo_t *        pstChnInfo;
    MI_U32                           u32DevId = pstDevInfo->u32DevId;
    MI_U32                           u32ChnId = pstInputTask->u16ChnId;
    MI_S32                           s32Ret   = E_MI_SYS_TASK_RUNING;
    MI_VDISP_IMPL_OverlayDoneInfo_t *pstOverlayDoneInfo;
    MI_VDISP_IMPL_OverlayDoneInfo_t *n;

    pstChnInfo = &g_stVdispModRes.astDevInfo[u32DevId].astChnInfo[u32ChnId];
    VDISP_DEV_DOWN_READ(1658, u32DevId, E_MI_SYS_TASK_DROP);
    DBG_VDISP(1660, "dev= %d\n", u32DevId);
    CamOsMutexLock(&pstDevInfo->stOutBufQueue.stQueueMutex);
    if (!CamOsAtomicRead(&pstChnInfo->stAtomSubTask))
    {
        s32Ret = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }
    if (CAM_OS_LIST_EMPTY(&pstChnInfo->OverlayDoneListHead))
    {
        if (pstDevInfo->eDevStatus == E_VDISP_DEV_STOP || pstChnInfo->eChnStatus == E_VDISP_INPUTPORT_DISABLED)
            s32Ret = E_MI_SYS_TASK_DROP;
        goto EXIT;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstOverlayDoneInfo, n, &pstChnInfo->OverlayDoneListHead, stListNode)
    {
        if (pstInputTask->pastInputPortBufInfo[0] == pstOverlayDoneInfo->pstDoneBuf)
        {
            DBG_KMSG(1683, "dev= %d, chn = %d, in= %lx\n", u32DevId, u32ChnId,
                     (unsigned long)pstInputTask->pastInputPortBufInfo[0]);
            CamOsAtomicDecReturn(&pstChnInfo->stAtomSubTask);
            CAM_OS_LIST_DEL(&pstOverlayDoneInfo->stListNode);
            CamOsMemRelease(pstOverlayDoneInfo);
            s32Ret = E_MI_SYS_TASK_DONE;
            break;
        }
    }

EXIT:
    CamOsMutexUnlock(&pstDevInfo->stOutBufQueue.stQueueMutex);
    VDISP_DEV_UP_READ(u32DevId);
    DBG_VDISP(1696, "dev= %d, ret= [0x%x]\n", u32DevId, s32Ret);

    return s32Ret;
}

mi_sys_TaskStatus_e MI_VDISP_IMPL_DequeueInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                                   mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData)
{
    return E_MI_SYS_TASK_DONE;
}

static MI_S32 _MI_VDISP_IMPL_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                             mi_sys_BindChnPort_t * pstChnPeerOutputPort,
                                             mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_VDISP_IMPL_DevInfo_t *        pstDevInfo = (MI_VDISP_IMPL_DevInfo_t *)pUsrData;
    MI_VDISP_CUSTOM_AllocatorInfo_t *pstAllocatorInfo;
    MI_U32                           u32DevId;
    MI_U32                           u32ChnId;
    MI_S32                           s32Ret = MI_SUCCESS;
    MI_VDISP_IMPL_ChnInfo_t *        pstChnInfo;

    if (pstChnCurInputPort->eModId != E_MI_MODULE_ID_VDISP || pstChnCurInputPort->u8PortId != 0)
    {
        DBG_ERR(1724, "parameter error!\n");
        return E_MI_ERR_FAILED;
    }
    u32DevId = pstChnCurInputPort->u8DevId;
    u32ChnId = pstChnCurInputPort->u16ChnId;
    VDISP_CHECK_DEV(1727, u32DevId);
    VDISP_CHECK_CHN(1728, u32ChnId);
    VDISP_DEV_DOWN_WRITE(1730, u32DevId);
    VDISP_CHECK_DEV_OPEN(1731, u32DevId);
    DBG_VDISP(1733, "dev= %d\n", u32DevId);
    pstChnInfo = &g_stVdispModRes.astDevInfo[u32DevId].astChnInfo[u32ChnId];
    if (u32ChnId < VDISP_OVERLAY_CHN_START)
    {
        pstAllocatorInfo = VDISP_CUSTOM_AllcatorCreate(u32DevId, u32ChnId);
        if (!pstAllocatorInfo)
        {
            DBG_ERR(1742, "fail to create alloator!\n");
            s32Ret = E_MI_ERR_FAILED;
            goto EXIT;
        }
        if (g_miSysInternalApis.mi_sys_SetPeerOutputPortCusAllocator(pstDevInfo->hDevSysHandle, u32ChnId, 0, 0,
                                                                     &pstAllocatorInfo->stSysAllocator)
            != MI_SUCCESS)
        {
            CamOsAtomicDecReturn(&pstDevInfo->stAllocatorCnt);
            VDISP_CUSTOM_AllcatorDestroy(pstAllocatorInfo);
            DBG_ERR(1752, "fail to set alloator!\n");
            s32Ret = E_MI_ERR_FAILED;
            goto EXIT;
        }
        pstChnInfo->u16HPixelAlignment = pstBindSetting->u16HPixelAlignment;
        pstChnInfo->u16VPixelAlignment = pstBindSetting->u16VPixelAlignment;
    }
    CamOsMemcpy(&pstChnInfo->stBindPeerInfo, pstChnPeerOutputPort, sizeof(pstChnInfo->stBindPeerInfo));

EXIT:
    VDISP_DEV_UP_WRITE(u32DevId);
    DBG_VDISP(1766, "dev= %d, ret= [0x%x]\n", u32DevId, s32Ret);

    return s32Ret;
}

static MI_S32 _MI_VDISP_IMPL_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                               mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    MI_VDISP_IMPL_DevInfo_t *pstDevInfo = (MI_VDISP_IMPL_DevInfo_t *)pUsrData;
    MI_U32                   u32DevId;
    MI_U32                   u32ChnId;
    MI_S32                   s32Ret = MI_SUCCESS;
    MI_VDISP_IMPL_ChnInfo_t *pstChnInfo;

    if (pstChnCurInputPort->eModId != E_MI_MODULE_ID_VDISP || pstChnCurInputPort->u8PortId != 0)
    {
        DBG_ERR(1783, "parameter error!\n");
        return E_MI_ERR_FAILED;
    }
    u32DevId = pstChnCurInputPort->u8DevId;
    u32ChnId = pstChnCurInputPort->u16ChnId;
    VDISP_CHECK_DEV(1786, u32DevId);
    VDISP_CHECK_CHN(1787, u32ChnId);
    VDISP_DEV_DOWN_READ(1791, u32DevId, MI_VDISP_ERR_MOD_NOT_INIT);
    if (!VDISP_DEV_IS_OPEN(pstDevInfo))
    {
        DBG_ERR(1792, "Dev %d is not opened!\n", u32DevId);
        VDISP_DEV_UP_READ(u32DevId);
        return MI_VDISP_ERR_DEV_NOT_OPEN;
    }
    DBG_VDISP(1794, "dev= %d\n", u32DevId);
    pstChnInfo = &g_stVdispModRes.astDevInfo[u32DevId].astChnInfo[u32ChnId];
    if (u32ChnId < VDISP_OVERLAY_CHN_START
        && g_miSysInternalApis.mi_sys_SetPeerOutputPortCusAllocator(pstDevInfo->hDevSysHandle, u32ChnId, 0, 0, NULL)
               != MI_SUCCESS)
    {
        DBG_ERR(1803, "fail to set alloator to null!\n");
        s32Ret = E_MI_ERR_FAILED;
        goto EXIT;
    }
    CamOsMemset(&pstChnInfo->stBindPeerInfo, 0, sizeof(pstChnInfo->stBindPeerInfo));

EXIT:
    VDISP_DEV_UP_READ(u32DevId);
    DBG_VDISP(1814, "dev= %d, ret= [0x%x]\n", u32DevId, s32Ret);

    return s32Ret;
}

static MI_S32 _MI_VDISP_IMPL_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                              mi_sys_BindChnPort_t *pstChnPeerInputPort,
                                              mi_sys_BindSetting_t *pstBindSetting, void *pUsrData)
{
    MI_U32 u32DevId;
    MI_U32 u32ChnId;
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstChnCurOutputPort->eModId != E_MI_MODULE_ID_VDISP || pstChnCurOutputPort->u8PortId != 0)
    {
        DBG_ERR(1832, "parameter error!\n");
        return E_MI_ERR_FAILED;
    }
    u32DevId = pstChnCurOutputPort->u8DevId;
    u32ChnId = pstChnCurOutputPort->u16ChnId;
    VDISP_CHECK_DEV(1835, u32DevId);
    VDISP_CHECK_CHN(1836, u32ChnId);
    VDISP_DEV_DOWN_WRITE(1838, u32DevId);
    VDISP_CHECK_DEV_OPEN(1839, u32DevId);
    VDISP_DEV_UP_WRITE(u32DevId);

    return s32Ret;
}

static MI_S32 _MI_VDISP_IMPL_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                                mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    MI_U32 u32DevId;
    MI_U32 u32ChnId;
    MI_S32 s32Ret = MI_SUCCESS;

    if (pstChnCurOutputPort->eModId != E_MI_MODULE_ID_VDISP || pstChnCurOutputPort->u8PortId != 0)
    {
        DBG_ERR(1857, "parameter error!\n");
        return E_MI_ERR_FAILED;
    }
    u32DevId = pstChnCurOutputPort->u8DevId;
    u32ChnId = pstChnCurOutputPort->u16ChnId;
    VDISP_CHECK_DEV(1860, u32DevId);
    VDISP_CHECK_CHN(1861, u32ChnId);
    VDISP_DEV_DOWN_WRITE(1863, u32DevId);
    VDISP_CHECK_DEV_OPEN(1864, u32DevId);
    VDISP_DEV_UP_WRITE(u32DevId);

    return s32Ret;
}

static MI_BOOL _MI_VDISP_IMPL_NeedIndividualWorkThread(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 *pu32DummySyncRegAddr,
                                                       void *pUsrData)
{
    return TRUE;
}

MI_S32 MI_VDISP_IMPL_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE     hDrvHandle,
                                                  mi_sys_BindChnPort_t *pstChnCurInputPort,
                                                  mi_sys_BindChnPort_t *pstChnPeerOutputPort,
                                                  mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    pstPortBindCaps->u16ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;

    return MI_SUCCESS;
}

MI_S32 MI_VDISP_IMPL_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE     hDrvHandle,
                                                   mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                                   mi_sys_BindChnPort_t *pstChnPeerInputPort,
                                                   mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    pstPortBindCaps->u16ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;

    return MI_SUCCESS;
}

MI_S32 MI_VDISP_IMPL_Init(void)
{
    MI_U32 u32DevId;
    MI_S32 s32Ret = MI_SUCCESS;

    CamOsTsemDown(&gp_moduleSem);
    DBG_KMSG(1911, "Enter\n");
    if (g_stVdispModRes.bInit)
    {
        DBG_ERR(1914, "vdisp had been Inited!\n");
        s32Ret = MI_VDISP_ERR_MOD_INITED;
        goto EXIT;
    }
    if (VDISP_CUSTOM_AllcatorInit() != MI_SUCCESS)
    {
        s32Ret = MI_VDISP_ERR_FAIL;
        goto EXIT;
    }
    CamOsMemset(&g_stVdispModRes, 0, sizeof(g_stVdispModRes));
    g_stModDbgParams.pstVdispProcfsOps = CamOsMemAlloc(sizeof(*g_stModDbgParams.pstVdispProcfsOps));
    if (!g_stModDbgParams.pstVdispProcfsOps)
    {
        DBG_ERR(1931, "fatil to alloc mem!\n");
        VDISP_CUSTOM_AllcatorDeinit();
        s32Ret = MI_VDISP_ERR_FAIL;
        goto EXIT;
    }
    CamOsMemset(g_stModDbgParams.pstVdispProcfsOps, 0, sizeof(*g_stModDbgParams.pstVdispProcfsOps));
    g_stModDbgParams.pstVdispModRes                                      = &g_stVdispModRes;
    g_stModDbgParams.pstVdispProcfsOps->MI_VDISP_IMPL_EnableInputChannel  = MI_VDISP_IMPL_EnableInputChannel;
    g_stModDbgParams.pstVdispProcfsOps->MI_VDISP_IMPL_DisableInputChannel = MI_VDISP_IMPL_DisableInputChannel;
    g_stModDbgParams.pstVdispProcfsOps->MI_VDISP_IMPL_PauseInputChannel   = MI_VDISP_IMPL_PauseInputChannel;
    g_stModDbgParams.pstVdispProcfsOps->MI_VDISP_IMPL_ResumeInputChannel  = MI_VDISP_IMPL_ResumeInputChannel;
    g_stModDbgParams.pstVdispProcfsOps->MI_VDISP_IMPL_StartDev            = MI_VDISP_IMPL_StartDev;
    g_stModDbgParams.pstVdispProcfsOps->MI_VDISP_IMPL_StopDev             = MI_VDISP_IMPL_StopDev;
    g_stModDbgParams.pstVdispProcfsOps->MI_VDISP_IMPL_MoveToTop           = MI_VDISP_IMPL_MoveToTop;
    for (u32DevId = 0; u32DevId < VDISP_MAX_DEV_NUM; u32DevId++)
    {
        CamOsRwsemInit(&g_stVdispModRes.stDevLock[u32DevId]);
        MI_COMMON_RGNSUB_InitRgn(&g_stVdispModRes.stRgnsubHandle[u32DevId]);
    }
    MI_VDISP_MODPARAM_Init();
    _MI_VDISP_IMPL_InitClrFmt();
    MI_VDISP_BLIT_VdispBlitOpen();
    g_stVdispModRes.bInit = TRUE;

EXIT:
    CamOsTsemUp(&gp_moduleSem);
    DBG_KMSG(1960, "ret= [0x%x]\n", s32Ret);

    return s32Ret;
}

MI_S32 MI_VDISP_IMPL_Exit(void)
{
    MI_U32 u32DevId;
    MI_S32 s32Ret = MI_SUCCESS;

    CamOsTsemDown(&gp_moduleSem);
    DBG_KMSG(1969, "Enter\n");
    if (!g_stVdispModRes.bInit)
    {
        CamOsTsemUp(&gp_moduleSem);
        return MI_SUCCESS;
    }
    for (u32DevId = 0; u32DevId < VDISP_MAX_DEV_NUM; u32DevId++)
    {
        if (g_stVdispModRes.astDevInfo[u32DevId].eDevStatus != E_VDISP_DEV_NOT_CREATE)
        {
            DBG_ERR(1982, "dev %d is not destroyed!\n", u32DevId);
            s32Ret = MI_VDISP_ERR_DEV_NOT_CLOSE;
            goto EXIT;
        }
    }
    for (u32DevId = 0; u32DevId < VDISP_MAX_DEV_NUM; u32DevId++)
    {
        CamOsRwsemDeinit(&g_stVdispModRes.stDevLock[u32DevId]);
        MI_COMMON_RGNSUB_DeinitRgn(&g_stVdispModRes.stRgnsubHandle[u32DevId]);
        CamOsMemset(&g_stVdispModRes.astDevInfo[u32DevId], 0, sizeof(g_stVdispModRes.astDevInfo[u32DevId]));
    }
    CamOsMemRelease(g_stModDbgParams.pstVdispProcfsOps);
    g_stModDbgParams.pstVdispProcfsOps = NULL;
    VDISP_CUSTOM_AllcatorDeinit();
    MI_VDISP_MODPARAM_Deinit();
    MI_VDISP_BLIT_VdispBlitClose();
    g_stVdispModRes.bInit = FALSE;

EXIT:
    CamOsTsemUp(&gp_moduleSem);
    DBG_KMSG(2001, "ret= [0x%x]\n", s32Ret);

    return s32Ret;
}

MI_S32 MI_VDISP_IMPL_CreateDevice(MI_VDISP_DEV DevId)
{
    MI_VDISP_IMPL_DevInfo_t *pstDevInfo;
    mi_sys_ModuleDevInfo_t * pstModInfo;
    MI_S32                   s32Ret = MI_SUCCESS;
    MI_U32                   u32ChnId;
    MI_SYS_ChnPort_t         stChnPort = {0};
    MI_U32                   u32QueueDepth = VDISP_OUT_QUEUE_DEPTH;

    VDISP_CHECK_DEV(2016, DevId);
    VDISP_DEV_DOWN_WRITE(2018, DevId);
    DBG_KMSG(2019, "Enter\n");
    pstDevInfo = &g_stVdispModRes.astDevInfo[DevId];
    if (VDISP_DEV_IS_OPEN(pstDevInfo))
    {
        DBG_ERR(2026, "Dev %d had been opened!\n", DevId);
        s32Ret = MI_VDISP_ERR_DEV_OPENED;
        goto EXIT;
    }
    CamOsMemset(pstDevInfo, 0, sizeof(*pstDevInfo));
    CamOsMutexInit(&pstDevInfo->stOutBufQueue.stQueueMutex);
    CamOsAtomicSet(&pstDevInfo->stAllocatorCnt, 0);
    CamOsAtomicSet(&pstDevInfo->stAtomOutTask, 0);
    for (u32ChnId = 0; u32ChnId < VDISP_MAX_CHN_NUM; u32ChnId++)
    {
        CAM_OS_INIT_LIST_HEAD(&pstDevInfo->astChnInfo[u32ChnId].OverlayDoneListHead);
        pstDevInfo->astChnInfo[u32ChnId].bCanSkipAlloc = TRUE;
    }

    pstModInfo = CamOsMemAlloc(sizeof(*pstModInfo));
    if (!pstModInfo)
    {
        DBG_ERR(2046, "fail to alloc mem\n");
        s32Ret = MI_VDISP_ERR_FAIL;
        goto EXIT;
    }
    CamOsMemset(pstModInfo, 0, sizeof(*pstModInfo));
    if (g_stVdispModParam.vdisp_bufq_depth > 1)
        u32QueueDepth = g_stVdispModParam.vdisp_bufq_depth;
    pstDevInfo->stOutBufQueue.u32OutputTaskMax = u32QueueDepth;
    pstDevInfo->stOutBufQueue.pstOutBufInfo    = CamOsMemAlloc(u32QueueDepth * sizeof(MI_VDISP_OutBufInfo_t));
    if (!pstDevInfo->stOutBufQueue.pstOutBufInfo)
    {
        DBG_ERR(2128, "fail to alloc mem\n");
        s32Ret = MI_VDISP_ERR_FAIL;
        goto EXIT_RELEASE;
    }
    CamOsMemset(pstDevInfo->stOutBufQueue.pstOutBufInfo, 0, u32QueueDepth * sizeof(MI_VDISP_OutBufInfo_t));
    pstModInfo->eModuleId          = E_MI_MODULE_ID_VDISP;
    pstModInfo->u8DevId            = DevId;
    pstModInfo->u8DevInputPortNum  = 1;
    pstModInfo->u8DevOutputPortNum = 1;
    pstModInfo->u16DevChnNum       = VDISP_MAX_CHN_NUM;
    pstModInfo->u8DevPassNum       = 1;
    pstModInfo->u8ThreadPriority   = VDISP_THREAD_PRIORITY;

    pstModInfo->astDevPassOps[0].OnBindInputPortPost               = _MI_VDISP_IMPL_OnBindInputPort;
    pstModInfo->astDevPassOps[0].OnUnBindInputPort                 = _MI_VDISP_IMPL_OnUnBindInputPort;
    pstModInfo->astDevPassOps[0].OnBindOutputPortPost              = _MI_VDISP_IMPL_OnBindOutputPort;
    pstModInfo->astDevPassOps[0].OnUnBindOutputPort                = _MI_VDISP_IMPL_OnUnBindOutputPort;
    pstModInfo->astDevPassOps[0].force_accept_multi_inputtsk_count = 256;
    pstModInfo->astDevPassOps[0].NeedIndividualWorkThread          = _MI_VDISP_IMPL_NeedIndividualWorkThread;
    pstModInfo->astDevPassOps[0].BarrierAsyncOutputTask            = _MI_VDISP_IMPL_BarrierAsyncOutputTask;
    pstModInfo->astDevPassOps[0].EnqueueAsyncOutputTask            = MI_VDISP_IMPL_EnqueueAsyncOutputTask;
    pstModInfo->astDevPassOps[0].OnPollingAsyncOutputTaskConfig    = _MI_VDISP_IMPL_OnPollingAsyncOutputTaskConfig;
    pstModInfo->astDevPassOps[0].OnPrepareAsyncOutputTaskMetaInfo  = MI_VDISP_IMPL_OnPrepareAsyncOutputTaskMetaInfo;
    pstModInfo->astDevPassOps[0].DequeueOutputTask                 = MI_VDISP_IMPL_DequeueOutputTask;
    pstModInfo->astDevPassOps[0].CheckOutputTaskStatus             = MI_VDISP_IMPL_CheckOutputTaskStatus;
    pstModInfo->astDevPassOps[0].BarrierInputTask                  = MI_VDISP_IMPL_BarrierInputTask;
    pstModInfo->astDevPassOps[0].EnqueueInputTask                  = MI_VDISP_IMPL_EnqueueInputTask;
    pstModInfo->astDevPassOps[0].CheckInputTaskStatus              = MI_VDISP_IMPL_CheckInputTaskStatus;
    pstModInfo->astDevPassOps[0].OnGetInputPortBindCapability      = MI_VDISP_IMPL_OnGetInputPortBindCapability;
    pstModInfo->astDevPassOps[0].OnGetOutputPortBindCapability     = MI_VDISP_IMPL_OnGetOutputPortBindCapability;
    pstModInfo->astDevPassOps[0].OnPreProcessInputTask             = MI_VDISP_IMPL_OnPreProcessInputTask;
    pstModInfo->astDevPassOps[0].DequeueInputTask                  = MI_VDISP_IMPL_DequeueInputTask;

    pstDevInfo->hDevSysHandle =
        g_miSysInternalApis.mi_sys_RegisterDev(pstModInfo, pstDevInfo, &g_stModDbgParams, MI_DEVICE_GetSelfDir_vdisp());
    if (!pstDevInfo->hDevSysHandle)
    {
        DBG_ERR(2102, "fail to register dev %d\n", DevId);
        s32Ret = MI_VDISP_ERR_FAIL;
        goto EXIT_RELEASE;
    }
    CamOsAtomicSet(&pstDevInfo->stTimer.bTriggered, 0);
    if (g_miSysInternalApis.mi_sys_RegisterHwTimer(pstDevInfo->hDevSysHandle, MI_VDISP_IMPL_HwTimerOutputTaskHandler,
                                                   pstDevInfo, -1, &pstDevInfo->stTimer.sysHwTimerOutputTaskHandle)
        != MI_SUCCESS)
    {
        DBG_ERR(2102, "fail to register the timer of dev %d\n", DevId);
        s32Ret = MI_VDISP_ERR_FAIL;
        VDISP_DEV_UP_WRITE(DevId);
        g_miSysInternalApis.mi_sys_UnRegisterDev(pstDevInfo->hDevSysHandle);
        CamOsRwsemDownWrite(&g_stVdispModRes.stDevLock[DevId]);
        goto EXIT_RELEASE;
    }

    if (g_stVdispModParam.vdisp_bufq_depth > 1)
    {
        stChnPort.eModId    = E_MI_MODULE_ID_VDISP;
        stChnPort.u32DevId  = DevId;
        stChnPort.u32ChnId  = 0;
        stChnPort.u32PortId = 0;
        g_miSysInternalApis.mi_sys_SetChnOutputPortDepth(&stChnPort, 0, u32QueueDepth);
        g_miSysInternalApis.mi_sys_SetMaxEnqueueTasks(pstDevInfo->hDevSysHandle, 0, 0, u32QueueDepth);
    }
    pstDevInfo->u32DevId   = DevId;
    pstDevInfo->eDevStatus = E_VDISP_DEV_CREATED;

EXIT_RELEASE:
    CamOsMemRelease(pstModInfo);
EXIT:
    if (s32Ret != MI_SUCCESS && !VDISP_DEV_IS_OPEN(pstDevInfo))
    {
        CamOsMutexDestroy(&pstDevInfo->stOutBufQueue.stQueueMutex);
        if (pstDevInfo->stOutBufQueue.pstOutBufInfo)
            CamOsMemRelease(pstDevInfo->stOutBufQueue.pstOutBufInfo);
        CamOsMemset(pstDevInfo, 0, sizeof(*pstDevInfo));
    }
    VDISP_DEV_UP_WRITE(DevId);
    DBG_KMSG(2142, "dev=%d, ret= [0x%x]\n", DevId, s32Ret);

    return s32Ret;
}

MI_S32 MI_VDISP_IMPL_DestroyDevice(MI_VDISP_DEV DevId)
{
    MI_VDISP_IMPL_DevInfo_t *pstDevInfo;
    MI_U32                   u32ChnId;
    MI_VDISP_IMPL_OverlayDoneInfo_t *pstOverlayDoneInfo;
    MI_VDISP_IMPL_OverlayDoneInfo_t *n;
    MI_S32                   s32Ret = MI_SUCCESS;

    VDISP_CHECK_DEV(2151, DevId);
    VDISP_DEV_DOWN_WRITE(2152, DevId);
    DBG_KMSG(2153, "Enter\n");
    pstDevInfo = &g_stVdispModRes.astDevInfo[DevId];
    switch (pstDevInfo->eDevStatus)
    {
        case E_VDISP_DEV_NOT_CREATE:
            goto EXIT;
        case E_VDISP_DEV_START:
            DBG_ERR(2162, "dev %d is starting!\n", DevId);
            s32Ret = MI_VDISP_ERR_DEV_NOT_STOP;
            goto EXIT;
        case E_VDISP_DEV_CREATED:
        case E_VDISP_DEV_STOP:
            break;
        default:
            DBG_ERR(2169, "dev %d status error!\n", DevId);
            goto EXIT;
    }
    VDISP_DEV_UP_WRITE(DevId);
    g_miSysInternalApis.mi_sys_UnRegisterHwTimer(pstDevInfo->hDevSysHandle,
                                                 pstDevInfo->stTimer.sysHwTimerOutputTaskHandle);
    g_miSysInternalApis.mi_sys_UnRegisterDev(pstDevInfo->hDevSysHandle);
    VDISP_DEV_DOWN_WRITE(2152, DevId);
    VDISP_CUSTOM_AllcatorDeviceGone(DevId);
    for (u32ChnId = 0; u32ChnId < VDISP_MAX_CHN_NUM; u32ChnId++)
    {
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstOverlayDoneInfo, n, &pstDevInfo->astChnInfo[u32ChnId].OverlayDoneListHead,
                                        stListNode)
        {
            CAM_OS_LIST_DEL(&pstOverlayDoneInfo->stListNode);
            CamOsMemRelease(pstOverlayDoneInfo);
        }
        if (pstDevInfo->astChnInfo[u32ChnId].stInDebug.fd)
            CamFsClose(pstDevInfo->astChnInfo[u32ChnId].stInDebug.fd);
    }
    if (pstDevInfo->stOutDebug.fd)
        CamFsClose(pstDevInfo->stOutDebug.fd);
    CamOsMutexDestroy(&pstDevInfo->stOutBufQueue.stQueueMutex);
    CamOsMemRelease(pstDevInfo->stOutBufQueue.pstOutBufInfo);
    CamOsMemset(pstDevInfo, 0, sizeof(*pstDevInfo));
    VDISP_DEV_UP_WRITE(DevId);

    return MI_SUCCESS;

EXIT:
    VDISP_DEV_UP_WRITE(DevId);
    DBG_KMSG(2192, "dev=%d, ret= [0x%x]\n", DevId, s32Ret);

    return s32Ret;
}

MI_S32 MI_VDISP_IMPL_SetOutputPortAttr(MI_VDISP_DEV DevId, MI_VDISP_PORT PortId,
                                       MI_VDISP_OutputPortAttr_t *pstOutputPortAttr)
{
    MI_VDISP_IMPL_DevInfo_t *pstDevInfo;
    MI_VDISP_IMPL_ChnInfo_t *pstChnInfo;
    MI_U32                   u32ChnId;
    MI_S32                   s32Ret = MI_SUCCESS;

    if (!pstOutputPortAttr || !pstOutputPortAttr->u32Height || !pstOutputPortAttr->u32Width)
    {
        DBG_ERR(2207, "parameter error!");
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    }
    if (pstOutputPortAttr->u32Width > VDISP_MAX_OUT_SIZE || pstOutputPortAttr->u32Height > VDISP_MAX_OUT_SIZE
        || pstOutputPortAttr->u32FrmRate > VDISP_MAX_FRAME_RATE)
    {
        DBG_ERR(2207, "size (%d, %d) or framerate %d is too large\n", pstOutputPortAttr->u32Width,
                pstOutputPortAttr->u32Height, pstOutputPortAttr->u32FrmRate);
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    }
    VDISP_CHECK_DEV(2211, DevId);
    if (PortId != 0)
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    if ((pstOutputPortAttr->u32Width | pstOutputPortAttr->u32Height) & 1)
    {
        DBG_ERR(2213, "wh (%d, %d) is not alligned to 2\n", pstOutputPortAttr->u32Width, pstOutputPortAttr->u32Height);
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    }
    VDISP_DEV_DOWN_WRITE(2215, DevId);
    VDISP_CHECK_DEV_OPEN(2216, DevId);
    DBG_KMSG(2217, "Enter\n");
    pstDevInfo = &g_stVdispModRes.astDevInfo[DevId];
    if ((MI_U32)pstOutputPortAttr->ePixelFormat >= VDISP_CLRFMT_MAP_BITS
        || !CAM_OS_TEST_BIT(pstOutputPortAttr->ePixelFormat, g_vdispClrFmtMap))
    {
        DBG_ERR(2221, "Not supported format [%d]\n", pstOutputPortAttr->ePixelFormat);
        s32Ret = MI_VDISP_ERR_NOT_SUPPORT;
        goto EXIT;
    }
    for (u32ChnId = 0; u32ChnId < VDISP_MAX_CHN_NUM; u32ChnId++)
    {
        pstChnInfo = &pstDevInfo->astChnInfo[u32ChnId];
        if (pstChnInfo->eChnStatus == E_VDISP_INPUTPORT_UNINIT)
            continue;
        s32Ret = MI_VDISP_IMPL_InOutAttrCheck(&pstChnInfo->stChnAttr, pstOutputPortAttr);
        if (s32Ret != MI_SUCCESS)
            goto EXIT;
    }
    if (pstDevInfo->eDevStatus == E_VDISP_DEV_START
        && ((pstOutputPortAttr->u32FrmRate && !pstDevInfo->stOutPortAttr.u32FrmRate)
            || (!pstOutputPortAttr->u32FrmRate && pstDevInfo->stOutPortAttr.u32FrmRate)))
    {
        DBG_ERR(2246, "Not support to change framerate from non-zero to zero or from zero to non-zero dynamically!\n");
        s32Ret = MI_VDISP_ERR_NOT_SUPPORT;
        goto EXIT;
    }
    g_miSysInternalApis.mi_sys_EnsureOutportBkRefFifoDepth(pstDevInfo->hDevSysHandle, 0, 0, 0, 1);
    CamOsMemcpy(&pstDevInfo->stOutPortAttr, pstOutputPortAttr, sizeof(pstDevInfo->stOutPortAttr));
    if (pstDevInfo->eDevStatus == E_VDISP_DEV_START && pstDevInfo->stOutPortAttr.u32FrmRate)
    {
        MI_U32 tick = 1000 / pstDevInfo->stOutPortAttr.u32FrmRate;

        g_miSysInternalApis.mi_sys_ModTimer(pstDevInfo->hDevSysHandle, pstDevInfo->stTimer.sysHwTimerOutputTaskHandle,
                                            tick, 1);
    }

EXIT:
    VDISP_DEV_UP_WRITE(DevId);
    DBG_KMSG(2265, "dev=%d, ret= [0x%x]\n", DevId, s32Ret);

    return s32Ret;
}

MI_S32 MI_VDISP_IMPL_GetOutputPortAttr(MI_VDISP_DEV DevId, MI_VDISP_PORT PortId,
                                       MI_VDISP_OutputPortAttr_t *pstOutputPortAttr)
{
    MI_VDISP_IMPL_DevInfo_t *pstDevInfo;

    if (!pstOutputPortAttr)
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    VDISP_CHECK_DEV(2277, DevId);
    if (PortId != 0)
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    VDISP_DEV_DOWN_WRITE(2280, DevId);
    VDISP_CHECK_DEV_OPEN(2281, DevId);
    DBG_KMSG(2282, "Enter\n");
    pstDevInfo = &g_stVdispModRes.astDevInfo[DevId];
    CamOsMemcpy(pstOutputPortAttr, &pstDevInfo->stOutPortAttr, sizeof(*pstOutputPortAttr));
    VDISP_DEV_UP_WRITE(DevId);

    return MI_SUCCESS;
}

MI_S32 MI_VDISP_IMPL_MoveToTop(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId)
{
    MI_VDISP_IMPL_DevInfo_t *pstDevInfo;
    MI_VDISP_IMPL_ChnInfo_t *pstChnInfo;
    MI_S32                   s32Ret = MI_SUCCESS;

    VDISP_CHECK_DEV(2299, DevId);
    VDISP_CHECK_CHN(2300, ChnId);
    if (ChnId < VDISP_OVERLAY_CHN_START)
    {
        DBG_ERR(2304, "Chn %d is not suppoeted\n", ChnId);
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    }
    VDISP_DEV_DOWN_WRITE(2308, DevId);
    VDISP_CHECK_DEV_OPEN(2309, DevId);
    DBG_KMSG(2310, "Enter\n");
    pstDevInfo = &g_stVdispModRes.astDevInfo[DevId];
    pstChnInfo = &pstDevInfo->astChnInfo[ChnId];
    if (pstChnInfo->eChnStatus != E_VDISP_INPUTPORT_ENABLED)
    {
        DBG_ERR(2317, "chn %d is not enabled!\n", ChnId);
        s32Ret = MI_VDISP_ERR_NOT_CONFIG;
        goto EXIT;
    }
    pstChnInfo->bMoveToTop = TRUE;
    MI_VDISP_IMPL_DeleteAndGenerateOverlayRectangle(pstDevInfo, ChnId);

EXIT:
    VDISP_DEV_UP_WRITE(DevId);
    DBG_KMSG(2328, "dev=%d, ret= [0x%x]\n", DevId, s32Ret);

    return s32Ret;
}

MI_S32 MI_VDISP_IMPL_SetInputChannelAttr(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId, MI_VDISP_InputChnAttr_t *pstChnAttr)
{
    MI_VDISP_IMPL_DevInfo_t *pstDevInfo;
    MI_VDISP_IMPL_ChnInfo_t *pstChnInfo;
    MI_S32                   s32Ret = MI_SUCCESS;

    if (!pstChnAttr || !pstChnAttr->u32OutHeight || !pstChnAttr->u32OutWidth)
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    VDISP_CHECK_DEV(2343, DevId);
    VDISP_CHECK_CHN(2344, ChnId);
    if (pstChnAttr->u32OutX > VDISP_MAX_OUT_SIZE || pstChnAttr->u32OutY > VDISP_MAX_OUT_SIZE
        || pstChnAttr->u32OutWidth > VDISP_MAX_OUT_SIZE || pstChnAttr->u32OutHeight > VDISP_MAX_OUT_SIZE)
    {
        DBG_ERR(2344, "window (%d, %d, %d, %d) is too large\n", pstChnAttr->u32OutX, pstChnAttr->u32OutY,
                pstChnAttr->u32OutWidth, pstChnAttr->u32OutHeight);
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    }
    if ((pstChnAttr->u32OutX & 1) || (pstChnAttr->u32OutY & 1))
    {
        DBG_ERR(2345, "xy (%d, %d) is not alligned to 2\n", pstChnAttr->u32OutX, pstChnAttr->u32OutY);
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    }
    if ((pstChnAttr->u32OutWidth & 1) || (pstChnAttr->u32OutHeight & 1))
    {
        DBG_ERR(2346, "wh (%d, %d) is not alligned to 2\n", pstChnAttr->u32OutWidth, pstChnAttr->u32OutHeight);
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    }
    VDISP_DEV_DOWN_WRITE(2348, DevId);
    VDISP_CHECK_DEV_OPEN(2349, DevId);
    DBG_KMSG(2350, "Enter\n");
    pstDevInfo = &g_stVdispModRes.astDevInfo[DevId];
    pstChnInfo = &pstDevInfo->astChnInfo[ChnId];
    if (pstDevInfo->stOutPortAttr.u32Width)
    {
        s32Ret = MI_VDISP_IMPL_InOutAttrCheck(pstChnAttr, &pstDevInfo->stOutPortAttr);
        if (s32Ret != MI_SUCCESS)
            goto EXIT;
    }
    if (ChnId < VDISP_OVERLAY_CHN_START)
    {
        s32Ret = MI_VDISP_IMPL_IntersectionCheck(pstDevInfo, ChnId, pstChnAttr);
        if (s32Ret != MI_SUCCESS)
            goto EXIT;
    }
    if (pstChnInfo->eChnStatus == E_VDISP_INPUTPORT_UNINIT)
    {
        pstChnInfo->eChnStatus             = E_VDISP_INPUTPORT_INIT;
        pstChnInfo->stSyncInfo.u32SyncRead = VDISP_SYNC_NONE;
    }
    else
    {
        if (pstChnInfo->stSyncInfo.u32SyncRead != VDISP_SYNC_NONE)
        {
            DBG_WRN(2384, "busy state, set not fail dev= %d, chn= %d, x= %d, y= %d, w= %d, h= %d\n\n", DevId, ChnId,
                    pstChnAttr->u32OutX, pstChnAttr->u32OutY, pstChnAttr->u32OutWidth, pstChnAttr->u32OutHeight);
            s32Ret = MI_VDISP_ERR_BUSY;
            goto EXIT;
        }
        CamOsMutexLock(&pstDevInfo->stOutBufQueue.stQueueMutex);
        if (pstChnInfo->eChnStatus != E_VDISP_INPUTPORT_DISABLED)
            pstChnInfo->stSyncInfo.u32SyncRead = pstDevInfo->stOutBufQueue.au32Read[ChnId];
        DBG_KMSG(2393, "dev= %d, chn= %d, u32SyncRead= %d\n", DevId, ChnId, pstChnInfo->stSyncInfo.u32SyncRead);
        CamOsMutexUnlock(&pstDevInfo->stOutBufQueue.stQueueMutex);
    }
    pstChnInfo->stSyncInfo.u32X      = pstChnInfo->stChnAttr.u32OutX;
    pstChnInfo->stSyncInfo.u32Y      = pstChnInfo->stChnAttr.u32OutY;
    pstChnInfo->stSyncInfo.u32Width  = pstChnInfo->stChnAttr.u32OutWidth;
    pstChnInfo->stSyncInfo.u32Height = pstChnInfo->stChnAttr.u32OutHeight;
    DBG_KMSG(2401, "dev= %d, chn= %d, x= %d, y= %d, w= %d, h= %d\n", DevId, ChnId, pstChnAttr->u32OutX,
             pstChnAttr->u32OutY, pstChnAttr->u32OutWidth, pstChnAttr->u32OutHeight);
    pstChnInfo->u32ChnId = ChnId;
    CamOsMemcpy(&pstChnInfo->stChnAttr, pstChnAttr, sizeof(pstChnInfo->stChnAttr));

EXIT:
    VDISP_DEV_UP_WRITE(DevId);
    DBG_KMSG(2409, "dev=%d, ret= [0x%x]\n", DevId, s32Ret);

    return s32Ret;
}

MI_S32 MI_VDISP_IMPL_GetInputChannelAttr(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId,
                                         MI_VDISP_InputChnAttr_t *pstInputChnAttr)
{
    MI_VDISP_IMPL_ChnInfo_t *pstChnInfo;

    if (!pstInputChnAttr)
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    VDISP_CHECK_DEV(2423, DevId);
    VDISP_CHECK_CHN(2424, ChnId);
    VDISP_DEV_DOWN_WRITE(2426, DevId);
    VDISP_CHECK_DEV_OPEN(2427, DevId);
    pstChnInfo = &g_stVdispModRes.astDevInfo[DevId].astChnInfo[ChnId];
    CamOsMemcpy(pstInputChnAttr, &pstChnInfo->stChnAttr, sizeof(*pstInputChnAttr));
    VDISP_DEV_UP_WRITE(DevId);

    return MI_SUCCESS;
}

MI_S32 MI_VDISP_IMPL_EnableInputChannel(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId)
{
    MI_VDISP_IMPL_DevInfo_t *    pstDevInfo;
    MI_VDISP_IMPL_ChnInfo_t *    pstChnInfo;
    MI_S32                       s32Ret = MI_SUCCESS;
    MI_VDISP_IMPL_OutBufQueue_t *pstOutBufQueue;

    VDISP_CHECK_DEV(2444, DevId);
    VDISP_CHECK_CHN(2445, ChnId);
    VDISP_DEV_DOWN_WRITE(2447, DevId);
    VDISP_CHECK_DEV_OPEN(2448, DevId);
    DBG_KMSG(2449, "Enter\n");
    pstDevInfo     = &g_stVdispModRes.astDevInfo[DevId];
    pstChnInfo     = &pstDevInfo->astChnInfo[ChnId];
    pstOutBufQueue = &pstDevInfo->stOutBufQueue;
    if (pstChnInfo->eChnStatus == E_VDISP_INPUTPORT_ENABLED)
    {
        DBG_WRN(2458, "chn %d had been enabled!\n", ChnId);
        goto EXIT;
    }
    if (pstChnInfo->eChnStatus == E_VDISP_INPUTPORT_UNINIT)
    {
        DBG_ERR(2464, "Chn %d attr is not set!\n", ChnId);
        s32Ret = MI_VDISP_ERR_NOT_CONFIG;
        goto EXIT;
    }
    if (!pstDevInfo->stOutPortAttr.u32Width || !pstDevInfo->stOutPortAttr.u32Height)
    {
        DBG_ERR(2471, "output attr (%d, %d) is not set!\n", pstDevInfo->stOutPortAttr.u32Width,
                pstDevInfo->stOutPortAttr.u32Height);
        s32Ret = MI_VDISP_ERR_NOT_CONFIG;
        goto EXIT;
    }
    g_miSysInternalApis.mi_sys_EnableChannel(pstDevInfo->hDevSysHandle, ChnId);
    g_miSysInternalApis.mi_sys_EnableInputPort(pstDevInfo->hDevSysHandle, ChnId, 0, 0);
    pstDevInfo->u64EnableChns |= 1ULL << ChnId;
    CamOsMutexLock(&pstOutBufQueue->stQueueMutex);
    pstOutBufQueue->au32Read[ChnId] = pstOutBufQueue->u32Done;
    DBG_KMSG(2483, "dev= %d, chn= %d, w= %d ,r= %d, d= %d\n", DevId, ChnId, pstOutBufQueue->u32Write,
             pstOutBufQueue->au32Read[ChnId], pstOutBufQueue->u32Done);
    CamOsMutexUnlock(&pstOutBufQueue->stQueueMutex);
    pstChnInfo->eChnStatus   = E_VDISP_INPUTPORT_ENABLED;
    pstChnInfo->private_data = pstDevInfo;
    DBG_KMSG(2489, "dev %d chn %d enabling, chn status %d!\n", DevId, ChnId, pstChnInfo->eChnStatus);
    if (ChnId < VDISP_OVERLAY_CHN_START)
        MI_VDISP_IMPL_SetOutputAlign(pstDevInfo);
    else
        MI_VDISP_IMPL_DeleteAndGenerateOverlayRectangle(pstDevInfo, ChnId);

EXIT:
    VDISP_DEV_UP_WRITE(DevId);
    DBG_KMSG(2502, "dev=%d, ret= [0x%x]\n", DevId, s32Ret);

    return s32Ret;
}

MI_S32 MI_VDISP_IMPL_DisableInputChannel(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId)
{
    MI_VDISP_IMPL_DevInfo_t *pstDevInfo;
    MI_VDISP_IMPL_ChnInfo_t *pstChnInfo;
    MI_S32                   s32Ret = MI_SUCCESS;
    MI_U32                   u32Cnt = VDISP_STOP_WAIT_CNT;

    VDISP_CHECK_DEV(2512, DevId);
    VDISP_CHECK_CHN(2513, ChnId);
    VDISP_DEV_DOWN_WRITE(2515, DevId);
    VDISP_CHECK_DEV_OPEN(2516, DevId);
    DBG_KMSG(2517, "Enter\n");
    pstDevInfo = &g_stVdispModRes.astDevInfo[DevId];
    pstChnInfo = &pstDevInfo->astChnInfo[ChnId];
    if (pstChnInfo->eChnStatus != E_VDISP_INPUTPORT_ENABLED)
    {
        DBG_ERR(2524, "chn %d is not enabled!\n", ChnId);
        s32Ret = MI_VDISP_ERR_NOT_CONFIG;
        goto EXIT;
    }
    pstChnInfo->eChnStatus = E_VDISP_INPUTPORT_DISABLED;
    if (ChnId >= VDISP_OVERLAY_CHN_START)
        MI_VDISP_IMPL_ClearOverlayInputTask(DevId, ChnId);
    while (u32Cnt && CamOsAtomicRead(&pstChnInfo->stAtomSubTask))
    {
        VDISP_DEV_UP_WRITE(DevId);
        CamOsMsSleep(VDISP_STOP_WAIT_MS);
        VDISP_DEV_DOWN_WRITE(2543, DevId);
        u32Cnt--;
    }
    DBG_KMSG(2552, "dev %d chn %d disabling!\n", DevId, ChnId);
    VDISP_DEV_UP_WRITE(DevId);
    g_miSysInternalApis.mi_sys_DisableInputPort(pstDevInfo->hDevSysHandle, ChnId, 0, 0, 0);
    VDISP_DEV_DOWN_WRITE(2557, DevId);
    pstDevInfo->u64EnableChns &= ~(1ULL << ChnId);
    if (ChnId < VDISP_OVERLAY_CHN_START)
        MI_VDISP_IMPL_SetOutputAlign(pstDevInfo);
    else
        MI_VDISP_IMPL_DeleteAndGenerateOverlayRectangle(pstDevInfo, ChnId);

EXIT:
    VDISP_DEV_UP_WRITE(DevId);
    DBG_KMSG(2571, "dev=%d, ret= [0x%x]\n", DevId, s32Ret);

    return s32Ret;
}

MI_S32 MI_VDISP_IMPL_ResumeInputChannel(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId)
{
    MI_VDISP_IMPL_ChnInfo_t *pstChnInfo;
    MI_S32                   s32Ret = MI_SUCCESS;

    VDISP_CHECK_DEV(2580, DevId);
    VDISP_CHECK_CHN(2581, ChnId);
    VDISP_DEV_DOWN_WRITE(2583, DevId);
    VDISP_CHECK_DEV_OPEN(2584, DevId);
    DBG_KMSG(2585, "Enter\n");
    pstChnInfo = &g_stVdispModRes.astDevInfo[DevId].astChnInfo[ChnId];
    if (pstChnInfo->eChnStatus != E_VDISP_INPUTPORT_PAUSED)
    {
        DBG_ERR(2591, "chn %d is not paused!\n", ChnId);
        s32Ret = MI_VDISP_ERR_NOT_CONFIG;
        goto EXIT;
    }
    pstChnInfo->eChnStatus = E_VDISP_INPUTPORT_ENABLED;

EXIT:
    VDISP_DEV_UP_WRITE(DevId);
    DBG_KMSG(2601, "dev=%d, ret= [0x%x]\n", DevId, s32Ret);

    return s32Ret;
}

MI_S32 MI_VDISP_IMPL_PauseInputChannel(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId)
{
    MI_VDISP_IMPL_ChnInfo_t *pstChnInfo;
    MI_S32                   s32Ret = MI_SUCCESS;

    VDISP_CHECK_DEV(2609, DevId);
    VDISP_CHECK_CHN(2610, ChnId);
    VDISP_DEV_DOWN_WRITE(2612, DevId);
    VDISP_CHECK_DEV_OPEN(2613, DevId);
    DBG_KMSG(2614, "Enter\n");
    pstChnInfo = &g_stVdispModRes.astDevInfo[DevId].astChnInfo[ChnId];
    if (pstChnInfo->eChnStatus != E_VDISP_INPUTPORT_ENABLED)
    {
        DBG_ERR(2620, "chn %d is not enabled!\n", ChnId);
        s32Ret = MI_VDISP_ERR_NOT_CONFIG;
        goto EXIT;
    }
    pstChnInfo->eChnStatus = E_VDISP_INPUTPORT_PAUSED;

EXIT:
    VDISP_DEV_UP_WRITE(DevId);
    DBG_KMSG(2630, "dev=%d, ret= [0x%x]\n", DevId, s32Ret);

    return s32Ret;
}

MI_S32 MI_VDISP_IMPL_StartDev(MI_VDISP_DEV DevId)
{
    MI_VDISP_IMPL_DevInfo_t *pstDevInfo;
    MI_VDISP_IMPL_ChnInfo_t *pstChnInfo;
    MI_U32                   u32ChnId;
    MI_S32                   s32Ret = MI_SUCCESS;

    VDISP_CHECK_DEV(2641, DevId);
    VDISP_DEV_DOWN_WRITE(2643, DevId);
    VDISP_CHECK_DEV_OPEN(2644, DevId);
    DBG_KMSG(2645, "Enter\n");
    pstDevInfo = &g_stVdispModRes.astDevInfo[DevId];
    if (pstDevInfo->eDevStatus == E_VDISP_DEV_START)
    {
        DBG_WRN(2651, "dev %d had been started!\n", DevId);
        goto EXIT;
    }
    for (u32ChnId = 0; u32ChnId < VDISP_MAX_CHN_NUM; u32ChnId++)
    {
        pstChnInfo = &pstDevInfo->astChnInfo[u32ChnId];
        if (pstChnInfo->eChnStatus == E_VDISP_INPUTPORT_ENABLED)
            g_miSysInternalApis.mi_sys_EnableChannel(pstDevInfo->hDevSysHandle, u32ChnId);
    }
    g_miSysInternalApis.mi_sys_EnableChannel(pstDevInfo->hDevSysHandle, 0);
    g_miSysInternalApis.mi_sys_EnableOutputPort(pstDevInfo->hDevSysHandle, 0, 0, 0);
    MI_VDISP_IMPL_SetOutputAlign(pstDevInfo);
    if (pstDevInfo->stOutPortAttr.u32FrmRate)
    {
        MI_U32 tick = 1000 / pstDevInfo->stOutPortAttr.u32FrmRate;

        g_miSysInternalApis.mi_sys_ModTimer(pstDevInfo->hDevSysHandle, pstDevInfo->stTimer.sysHwTimerOutputTaskHandle,
                                            tick, 1);
        CamOsAtomicSet(&pstDevInfo->stTimer.bTriggered, 0);
        g_miSysInternalApis.mi_sys_EnableTimer(pstDevInfo->hDevSysHandle,
                                               pstDevInfo->stTimer.sysHwTimerOutputTaskHandle);
    }
    pstDevInfo->stOutBufQueue.u32Write = 0;
    pstDevInfo->stOutBufQueue.u32Done  = 0;
    for (u32ChnId = 0; u32ChnId < VDISP_MAX_CHN_NUM; u32ChnId++)
        pstDevInfo->stOutBufQueue.au32Read[u32ChnId] = 0;
    pstDevInfo->eDevStatus = E_VDISP_DEV_START;

EXIT:
    VDISP_DEV_UP_WRITE(DevId);
    DBG_KMSG(2688, "dev=%d, ret= [0x%x]\n", DevId, s32Ret);

    return s32Ret;
}

MI_S32 MI_VDISP_IMPL_StopDev(MI_VDISP_DEV DevId)
{
    MI_VDISP_IMPL_DevInfo_t *pstDevInfo;
    MI_VDISP_IMPL_ChnInfo_t *pstChnInfo;
    MI_U32                   u32ChnId;
    MI_S32                   s32Ret = MI_SUCCESS;
    MI_U32                   u32Cnt = VDISP_STOP_WAIT_CNT;

    VDISP_CHECK_DEV(2699, DevId);
    VDISP_DEV_DOWN_WRITE(2701, DevId);
    VDISP_CHECK_DEV_OPEN(2702, DevId);
    DBG_KMSG(2703, "Enter\n");
    pstDevInfo = &g_stVdispModRes.astDevInfo[DevId];
    if (pstDevInfo->eDevStatus != E_VDISP_DEV_START)
    {
        DBG_ERR(2709, "dev %d is not started!\n", DevId);
        s32Ret = MI_VDISP_ERR_NOT_CONFIG;
        goto EXIT;
    }
    pstDevInfo->eDevStatus = E_VDISP_DEV_STOP;
    for (u32ChnId = VDISP_OVERLAY_CHN_START; u32ChnId < VDISP_MAX_CHN_NUM; u32ChnId++)
        MI_VDISP_IMPL_ClearOverlayInputTask(DevId, u32ChnId);
    while (u32Cnt && CamOsAtomicRead(&pstDevInfo->stAtomOutTask))
    {
        VDISP_DEV_UP_WRITE(DevId);
        CamOsMsSleep(VDISP_STOP_WAIT_MS);
        VDISP_DEV_DOWN_WRITE(2729, DevId);
        u32Cnt--;
    }
    if (!u32Cnt)
    {
        MI_U32 u32Done;
        MI_U32 u32Task;

        DBG_WRN(2742, "task always exits, task_cnt= %d, w= %d, d= %d\n\n", CamOsAtomicRead(&pstDevInfo->stAtomOutTask),
                pstDevInfo->stOutBufQueue.u32Write, pstDevInfo->stOutBufQueue.u32Done);
        u32Done = pstDevInfo->stOutBufQueue.u32Done;
        for (u32Task = 0; u32Task < CamOsAtomicRead(&pstDevInfo->stAtomOutTask); u32Task++)
        {
            for (u32ChnId = 0; u32ChnId < VDISP_MAX_CHN_NUM; u32ChnId++)
            {
                pstChnInfo = &pstDevInfo->astChnInfo[u32ChnId];
                if (pstChnInfo->eChnStatus != E_VDISP_INPUTPORT_UNINIT)
                    DBG_WRN(2754, "idx= %d, chn = %d, r= %d, chn_sta= %d, sub_buf_sta= %d\n\n", u32Done, u32ChnId,
                            pstDevInfo->stOutBufQueue.au32Read[u32ChnId], pstChnInfo->eChnStatus,
                            pstDevInfo->stOutBufQueue.pstOutBufInfo[u32Done].eSubBufStatus[u32ChnId]);
            }
            u32Done = VDISP_QUEUE_NEXT(2758, u32Done, pstDevInfo->stOutBufQueue.u32OutputTaskMax);
        }
    }
    for (u32ChnId = 0; u32ChnId < VDISP_MAX_CHN_NUM; u32ChnId++)
    {
        pstChnInfo = &pstDevInfo->astChnInfo[u32ChnId];
        if (VDISP_CHN_IS_ACTIVE(pstChnInfo))
            g_miSysInternalApis.mi_sys_DisableChannel(pstDevInfo->hDevSysHandle, u32ChnId);
    }
    g_miSysInternalApis.mi_sys_DisableOutputPort(pstDevInfo->hDevSysHandle, 0, 0, 0, 0);
    g_miSysInternalApis.mi_sys_DisableChannel(pstDevInfo->hDevSysHandle, 0);
    g_miSysInternalApis.mi_sys_DisableTimer(pstDevInfo->hDevSysHandle, pstDevInfo->stTimer.sysHwTimerOutputTaskHandle);
    CamOsMemset(&pstDevInfo->stPrevOutBuf, 0, sizeof(pstDevInfo->stPrevOutBuf));

EXIT:
    VDISP_DEV_UP_WRITE(DevId);
    DBG_KMSG(2784, "dev=%d, ret= [0x%x]\n", DevId, s32Ret);

    return s32Ret;
}
