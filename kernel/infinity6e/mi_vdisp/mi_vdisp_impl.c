#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/string.h>
#include <linux/fcntl.h>
#include <asm/div64.h>

#include "cam_os_wrapper.h"
#include "cam_fs_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_syscfg_datatype.h"
#include "mi_syscfg.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal.h"
#include "mi_sys_proc_fs_internal.h"
#include "mi_print.h"
#include "mi_sys_debug.h"
#include "mi_vdisp_datatype.h"
#include "region_substract.h"
#include "sub_buf_allocator.h"
#include "vdisp_custom_allocator.h"
#include "mi_vdisp_impl.h"
#include "mi_vdisp_blit.h"

#define VDISP_CHN_NUM             20
#define VDISP_OVERLAY_CHN_START   16
#define VDISP_OVERLAY_NUM         4
#define VDISP_ALLOCATION_MAGIC    0x56445000
#define VDISP_TIMER_MS            20
#define VDISP_DEFAULT_INTERVAL_US 33333
#define VDISP_PTS_TOLERANCE       500000

#define VDISP_IS_OVERLAY_CHN(chn) ((chn) >= VDISP_OVERLAY_CHN_START && (chn) < VDISP_OVERLAY_CHN_START + VDISP_OVERLAY_NUM)

#define VDISP_FUNC_ENTRY(line, fmt, args...) MI_SYS_DBG_PRINT(MI_DBG_API, line, "\033[1;36m>>>%s[%d] \n", fmt, ##args)

struct vdisp_timer_s
{
    CamOsTimer_t timer;
    MI_U16 devId;
};

typedef struct vdisp_timer_s vdisp_timer_t;

extern struct proc_dir_entry *MI_DEVICE_GetSelfDir(void);
extern struct proc_dir_entry *MI_COMMON_RealGetSelfDir(struct proc_dir_entry *proc_dir_entry);

static vdisp_timer_t timer[VDISP_DEV_NUM];

static short vdisp_bufq_depth = 3;
module_param(vdisp_bufq_depth, short, 0644);
MODULE_PARM_DESC(vdisp_bufq_depth, "Depth of vdisp's bufq to neutralize jitter");

void vdisp_rgn_add_rect(PCLIPRGN rgn, int x, int y, int w, int h)
{
    RECT rect;

    rect.left = x;
    rect.top = y;
    rect.right = x + w;
    rect.bottom = y + h;
    AddClipRect(rgn, &rect);
}

MI_U16 vdisp_fill_buf_not_ready(MI_SYS_BufInfo_t *buf, PCLIPRGN dirtyRGN, MI_U32 u32ColorVal)
{
    MI_U16 u16Fence = 0;
    RECT rect;
    RECT *prect;
    CLIPRGN rgnM;
    CLIPRGN rgnD;

    if (IsEmptyClipRgn(dirtyRGN))
    {
        u16Fence = vdisp_blit_fill(buf, NULL, u32ColorVal);
    }
    else
    {
        InitClipRgn(&rgnM, NULL);
        InitClipRgn(&rgnD, NULL);
        rect.left = 0;
        rect.top = 0;
        rect.right = buf->stFrameData.u16Width;
        rect.bottom = buf->stFrameData.u16Height;
        AddClipRect(&rgnM, &rect);
        SubtractRegion(&rgnD, &rgnM, dirtyRGN);
        if (rgnD.head)
        {
            prect = (RECT *)rgnD.head;
            do
            {
                u16Fence = vdisp_blit_fill(buf, prect, u32ColorVal);
                prect = (RECT *)((PCLIPRECT)prect)->next;
            } while (prect);
        }
        EmptyClipRgn(&rgnD);
        EmptyClipRgn(&rgnM);
    }
    return u16Fence;
}

static vdisp_module_t _vdisp_module;
static CamOsTsem_t module_sem;

static void timer_cleanup(MI_U16 DevId)
{
    CamOsTimerDeleteSync(&timer[DevId].timer);
}

void timer_function(unsigned long arg)
{
    MI_U16 devId = *(MI_U16 *)arg;

    mi_sys_NotifyWakeupISREvent(_vdisp_module.dev[devId].devhandle, 0);
    CamOsTimerModify(&timer[devId].timer, VDISP_TIMER_MS);
}

#define VDISP_CLOSE_WAIT_MS 2000
#define VDISP_IS_OPEN(dev) ((dev)->status != VDISP_DEVICE_UNINIT && (dev)->status != VDISP_DEVICE_CLOSING)

static int _vdisp_init_inputports_allocator(vdisp_device_t *dev)
{
    vdisp_allocator_t *allocator;
    int i;
    int ret;

    for (i = 0; i < VDISP_OVERLAY_CHN_START; i++)
    {
        allocator = vdisp_allcator_create(VDISP_PORT_INPUT, &dev->inputport[i].inputport);
        if (allocator == NULL)
        {
            DBG_ERR(171, "create allocator fail\n");
            goto fail;
        }
        ret = mi_sys_SetInputPortUsrAllocator(dev->devhandle, i, 0, 0, &allocator->sys_allocator);
        if (ret < 0)
        {
            DBG_ERR(178, "set inputport allocator fail\n");
            allocator->sys_allocator.ops->OnRelease(&allocator->sys_allocator);
            goto fail;
        }
    }
    return 0;

fail:
    for (i = 0; i < VDISP_OVERLAY_CHN_START; i++)
        mi_sys_SetInputPortUsrAllocator(dev->devhandle, i, 0, 0, NULL);
    return -1;
}

static int _vdisp_deinit_inputports_allocator(vdisp_device_t *dev)
{
    int i;
    vdisp_inputport_t *inputport;

    for (i = 0; i < VDISP_OVERLAY_CHN_START; i++)
    {
        inputport = &dev->inputport[i];
        mi_sys_SetInputPortUsrAllocator(dev->devhandle, i, 0, 0, NULL);
        if (inputport->sub_buf_id >= 0)
        {
            sba_unregistersubbuf(&dev->bufqueue, inputport->sub_buf_id);
            inputport->sub_buf_id = -1;
        }
    }
    return 0;
}

static int vdisp_check_inout_compatible(MI_VDISP_InputChnAttr_t *pstInputChnAttr, MI_VDISP_OutputPortAttr_t *pstOutputPortAttr)
{
    if (pstInputChnAttr->u32OutWidth == 0 || pstInputChnAttr->u32OutHeight == 0
        || pstInputChnAttr->u32OutX >= pstOutputPortAttr->u32Width
        || pstInputChnAttr->u32OutY >= pstOutputPortAttr->u32Height
        || pstInputChnAttr->u32OutX + pstInputChnAttr->u32OutWidth > pstOutputPortAttr->u32Width
        || pstInputChnAttr->u32OutY + pstInputChnAttr->u32OutHeight > pstOutputPortAttr->u32Height)
        return 0;
    return 1;
}

static int vdisp_check_inputportattr(vdisp_device_t *dev, MI_VDISP_CHN ChnId, MI_VDISP_InputChnAttr_t *attr)
{
    int i;
    int j;
    MI_VDISP_InputChnAttr_t *attrtmp;

    for (i = 0; i < VDISP_OVERLAY_CHN_START; i++)
    {
        if (ChnId != i && dev->inputport[i].status == VDISP_INPUTPORT_ENABLED)
        {
            attrtmp = &dev->inputport[i].attr;
            if (attr->u32OutX + attr->u32OutWidth > attrtmp->u32OutX
                && attr->u32OutX < attrtmp->u32OutX + attrtmp->u32OutWidth
                && attr->u32OutY + attr->u32OutHeight > attrtmp->u32OutY
                && attr->u32OutY < attrtmp->u32OutY + attrtmp->u32OutHeight)
            {
                for (j = 0; j < VDISP_OVERLAY_CHN_START; j++)
                {
                    DBG_ERR(253, "[ChnId %d] Attr illegal :ChnId %d disbale: %d :[%d, %d,%d,%d]\n", ChnId, j,
                            dev->inputport[j].status, dev->inputport[j].attr.u32OutX, dev->inputport[j].attr.u32OutY,
                            dev->inputport[j].attr.u32OutWidth, dev->inputport[j].attr.u32OutHeight);
                }
                DBG_ERR(260, "ChnId :%d is same as others ChnId\n", ChnId);
                return 0;
            }
        }
    }
    return 1;
}

static unsigned long vdisp_pixel_offset_yuv422_yuyv(struct sba_plane_s *plane, unsigned long x, unsigned long y)
{
    MI_SYS_BUG_ON(269, x & 1);
    return plane->stride * y + x * 2;
}

static unsigned long vdisp_pixel_offset_yuv420_y(struct sba_plane_s *plane, unsigned long x, unsigned long y)
{
    MI_SYS_BUG_ON(274, x & 1);
    MI_SYS_BUG_ON(275, y & 1);
    return plane->stride * y + x;
}

static unsigned long vdisp_pixel_offset_yuv420_uv(struct sba_plane_s *plane, unsigned long x, unsigned long y)
{
    MI_SYS_BUG_ON(280, x & 1);
    MI_SYS_BUG_ON(281, y & 1);
    return plane->stride * (y / 2) + x;
}

static void vdisp_addtocopy_prev(vdisp_copyinfo_t *copyinfo, vdisp_inputport_t *inputport, sba_bufhead_t *curbuf,
                                 sba_bufhead_t *prev_buf, MI_SYS_PixelFormat_e ePixelFmt)
{
    MI_U32 u32Offset;
    vdisp_copyinfo_plane_t *copyplane;
    int cnt = prev_buf->planenum;
    int i;

    memset(copyinfo, 0, sizeof(*copyinfo));
    copyinfo->plane_num = prev_buf->planenum;
    for (i = 0; i < cnt; i++)
    {
        sba_plane_t *bufplane = &prev_buf->bufplane[i];

        copyplane = &copyinfo->plane[i];
        u32Offset = bufplane->pixel_offset(bufplane, inputport->attr.u32OutX, inputport->attr.u32OutY);
        copyplane->src_paddr = bufplane->paddr + u32Offset;
        copyplane->src_vaddr = bufplane->vaddr ? bufplane->vaddr + u32Offset : NULL;
        copyplane->src_stride = bufplane->stride;

        bufplane = &curbuf->bufplane[i];
        u32Offset = bufplane->pixel_offset(bufplane, inputport->attr.u32OutX, inputport->attr.u32OutY);
        copyplane->dst_paddr = bufplane->paddr + u32Offset;
        copyplane->dst_vaddr = bufplane->vaddr ? bufplane->vaddr + u32Offset : NULL;
        copyplane->dst_stride = bufplane->stride;
    }
    if (ePixelFmt == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
    {
        MI_SYS_BUG_ON(320, copyinfo->plane_num != 1);
        copyinfo->plane[0].width = inputport->attr.u32OutWidth * 2;
        copyinfo->plane[0].height = inputport->attr.u32OutHeight;
    }
    else if (ePixelFmt == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        MI_SYS_BUG_ON(326, copyinfo->plane_num != 2);
        copyinfo->plane[0].width = inputport->attr.u32OutWidth;
        copyinfo->plane[0].height = inputport->attr.u32OutHeight;
        copyinfo->plane[1].width = inputport->attr.u32OutWidth;
        copyinfo->plane[1].height = inputport->attr.u32OutHeight / 2;
    }
    else
    {
        MI_SYS_BUG_ON(334, 1);
    }
}

static void vdisp_addtocopy(vdisp_copyinfo_t *copyinfo, vdisp_inputport_t *inputport, sba_bufhead_t *curbuf,
                            MI_SYS_BufInfo_t *srcbuf)
{
    MI_SYS_PixelFormat_e ePixelFmt = srcbuf->stFrameData.ePixelFormat;
    vdisp_copyinfo_plane_t *copyplane;
    MI_U32 u32Offset;
    MI_U32 u32OutWidth;
    MI_U32 u32OutHeight;
    int i;

    u32OutWidth = inputport->attr.u32OutWidth;
    u32OutHeight = inputport->attr.u32OutHeight;
    if (srcbuf->stFrameData.u16Width < u32OutWidth)
        u32OutWidth = srcbuf->stFrameData.u16Width;
    if (srcbuf->stFrameData.u16Height < u32OutHeight)
        u32OutHeight = srcbuf->stFrameData.u16Height;

    memset(copyinfo, 0, sizeof(*copyinfo));
    if (ePixelFmt == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
    {
        copyinfo->plane_num = 1;
        copyinfo->plane[0].width = u32OutWidth * 2;
        copyinfo->plane[0].height = u32OutHeight;
    }
    else if (ePixelFmt == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        copyinfo->plane_num = 2;
        copyinfo->plane[0].width = u32OutWidth;
        copyinfo->plane[0].height = u32OutHeight;
        copyinfo->plane[1].width = u32OutWidth;
        copyinfo->plane[1].height = u32OutHeight / 2;
    }
    else
    {
        MI_SYS_BUG_ON(377, 1);
    }
    for (i = 0; i < copyinfo->plane_num; i++)
    {
        copyplane = &copyinfo->plane[i];
        copyplane->src_paddr = srcbuf->stFrameData.phyAddr[i];
        copyplane->src_vaddr = srcbuf->stFrameData.pVirAddr[i];
        copyplane->src_stride = srcbuf->stFrameData.u32Stride[i];
        u32Offset = curbuf->bufplane[i].pixel_offset(&curbuf->bufplane[i], inputport->attr.u32OutX, inputport->attr.u32OutY);
        copyplane->dst_paddr = curbuf->bufplane[i].paddr + u32Offset;
        copyplane->dst_vaddr = curbuf->bufplane[i].vaddr ? curbuf->bufplane[i].vaddr + u32Offset : NULL;
        copyplane->dst_stride = curbuf->bufplane[i].stride;
    }
}

static int _vdisp_enable_overlay(vdisp_device_t *dev, vdisp_inputport_t *inputport)
{
    vdisp_overlayinfo_t *overlayinfo = &dev->overlayinfo[inputport->inputport.u32ChnId - VDISP_OVERLAY_CHN_START];

    overlayinfo->overlayinputport = inputport;
    CAM_OS_INIT_LIST_HEAD(&overlayinfo->stBufInfoList);
    CamOsAtomicSet(&overlayinfo->overlayBufCnt, 0);
    return 0;
}

static int _vdisp_disable_overlay(vdisp_device_t *dev, vdisp_inputport_t *inputport)
{
    vdisp_overlayinfo_t *overlayinfo = &dev->overlayinfo[inputport->inputport.u32ChnId - VDISP_OVERLAY_CHN_START];

    MI_SYS_BUG_ON(413, inputport != overlayinfo->overlayinputport);
    overlayinfo->overlayinputport = NULL;
    CamOsAtomicSet(&overlayinfo->overlayBufCnt, 0);
    if (!CAM_OS_LIST_EMPTY(&overlayinfo->stBufInfoList))
    {
        struct CamOsListHead_t *pos;
        struct CamOsListHead_t *n;

        CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &overlayinfo->stBufInfoList)
        {
            vdisp_overlay_bufinfo_t *pstOverlayBufInfo = CAM_OS_CONTAINER_OF(pos, vdisp_overlay_bufinfo_t, stBufInfoList);

            CAM_OS_LIST_DEL(&pstOverlayBufInfo->stBufInfoList);
            CamOsMemRelease(pstOverlayBufInfo);
        }
    }
    return 0;
}

static MI_U16 _vdisp_blend_overlay(vdisp_device_t *dev, sba_bufhead_t *curbuf, PCLIPRGN reserve_rgn)
{
    vdisp_overlayinfo_t *overlay;
    vdisp_overlay_bufinfo_t *pstOverlayBufInfo;
    vdisp_copyinfo_t copyinfo;
    MI_U16 u16Fence = 0;
    int i;
    struct CamOsListHead_t *pos;
    struct CamOsListHead_t *n;

    for (i = 0; i < VDISP_OVERLAY_NUM; i++)
    {
        MI_BOOL refFound = FALSE;

        overlay = &dev->overlayinfo[i];
        if (overlay->overlayinputport)
        {
            CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &overlay->stBufInfoList)
            {
                pstOverlayBufInfo = CAM_OS_CONTAINER_OF(pos, vdisp_overlay_bufinfo_t, stBufInfoList);
                if (pstOverlayBufInfo && !pstOverlayBufInfo->done)
                {
                    vdisp_addtocopy(&copyinfo, overlay->overlayinputport, curbuf, pstOverlayBufInfo->overlaybufinfo);
                    u16Fence = vdisp_blit_copy(&copyinfo);
                    refFound = TRUE;
                    mi_sys_NotifyWakeupISREvent(dev->devhandle, 0);
                    vdisp_blit_finish(u16Fence);
                    pstOverlayBufInfo->done = TRUE;
                    u16Fence = 0;
                    break;
                }
            }
            if (!refFound && dev->prev_buf && dev->prev_buf->ePixelFormat == curbuf->ePixelFormat)
            {
                vdisp_addtocopy_prev(&copyinfo, overlay->overlayinputport, curbuf, dev->prev_buf, dev->prev_buf->ePixelFormat);
                u16Fence = vdisp_blit_copy(&copyinfo);
            }
            vdisp_rgn_add_rect(reserve_rgn, overlay->overlayinputport->attr.u32OutX, overlay->overlayinputport->attr.u32OutY,
                               overlay->overlayinputport->attr.u32OutWidth, overlay->overlayinputport->attr.u32OutHeight);
        }
    }
    return u16Fence;
}

static sba_bufhead_t *vdisp_get_outputbuf(vdisp_device_t *device, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, uint64_t u64pts)
{
    sba_bufhead_t *bufhd;
    MI_SYS_BufInfo_t *buf;
    MI_SYS_FrameData_t *dataFrame;

    bufhd = sba_newbufhead();
    if (bufhd == NULL)
        return NULL;
    memset(bufhd, 0, sizeof(*bufhd));
    buf = pstOutputTask->pastOutputPortBufInfo[0];
    if (buf == NULL || !MI_VDISP_IMPL_IsSupBufInfo(buf))
    {
        sba_freebufhead(bufhd);
        return NULL;
    }
    dataFrame = &buf->stFrameData;
    MI_SYS_BUG_ON(514, dataFrame->eTileMode != E_MI_SYS_FRAME_TILE_MODE_NONE);
    MI_SYS_BUG_ON(515, dataFrame->eCompressMode != E_MI_SYS_COMPRESS_MODE_NONE);
    MI_SYS_BUG_ON(516, dataFrame->eFrameScanMode != E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE);
    MI_SYS_BUG_ON(517, dataFrame->eFieldType != E_MI_SYS_FIELDTYPE_NONE);
    MI_VDISP_IMPL_InitBufHeadFromBufInfo(bufhd, buf, u64pts, VDISP_PTS_TOLERANCE);
    return bufhd;
}

static inline MI_U64 vdisp_get_cur_stc(void)
{
    CamOsTimespec_t sttime = {0};
    MI_U64 u64Value;

    CamOsGetMonotonicTime(&sttime);
    u64Value = (MI_U64)sttime.nSec * 1000000000 + sttime.nNanoSec;
    do_div(u64Value, 1000);
    return u64Value;
}

static sba_bufhead_t *vdisp_getoutputbuf(vdisp_device_t *device, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, int step_pts)
{
    uint64_t u64pts = device->outputport.attr.u64pts;
    sba_bufhead_t *buf;

    buf = vdisp_get_outputbuf(device, pstOutputTask, u64pts);
    if (buf)
        device->outputport.attr.u64pts += device->outputport.interval;
    return buf;
}

/* Nobody may write into an output picture any more when mi_sys takes it back. What a program holds of our own inputs does
 * not count: mi_sys_UnRegisterDev returns it. */
static MI_BOOL vdisp_wait_peers(MI_VDISP_DEV DevId)
{
    int i;

    for (i = 0; atomic_read(&vdisp_peer_cnt[DevId]) && i < VDISP_CLOSE_WAIT_MS; i++)
        CamOsMsSleep(1);
    return atomic_read(&vdisp_peer_cnt[DevId]) == 0;
}

/* Called with module_sem. mi_sys calls OnUnBind and waits for binds and tasks, so no lock is held while it works. */
static MI_S32 vdisp_close(MI_VDISP_DEV DevId, vdisp_device_status_e oldstatus)
{
    vdisp_device_t *dev = &_vdisp_module.dev[DevId];
    sba_bufhead_t *curbuf;
    int i;

    DBG_INFO(560, "VDISP DEVICE close...\n");
    CamOsTsemUp(&module_sem);
    if (!vdisp_wait_peers(DevId))
    {
        DBG_ERR(565, "a picture is still in use by the module in front\n");
        CamOsTsemDown(&module_sem);
        dev->status = oldstatus;
        return MI_VDISP_ERR_DEV_NOT_STOP;
    }
    CamOsMutexLock(&dev->mtx);
    for (i = 0; i < VDISP_CHN_NUM; i++)
        dev->inputport[i].status = VDISP_INPUTPORT_UNINIT;
    _vdisp_deinit_inputports_allocator(dev);
    CamOsMutexUnlock(&dev->mtx);
    mi_sys_UnRegisterDev(dev->devhandle);

    CamOsTsemDown(&module_sem);
    CamOsMutexLock(&dev->mtx);
    while ((curbuf = sba_dequeuebufnocheck(&dev->bufqueue)) != NULL)
        sba_freebufhead(curbuf);
    if (dev->prev_buf)
        sba_freebufhead(dev->prev_buf);
    dev->prev_buf = NULL;
    sba_bufqdestroy(&dev->bufqueue);
    MI_SYS_BUG_ON(2389, CamOsAtomicRead(&dev->allocator_cnt) != 0);
    dev->devhandle = NULL;
    dev->status = VDISP_DEVICE_UNINIT;
    CamOsMutexUnlock(&dev->mtx);
    module_put(THIS_MODULE);
    DBG_INFO(577, "VDISP DEVICE close success...\n");
    return MI_SUCCESS;
}

static void vdisp_try_record(vdisp_record_meta_t *pstRecMeta, MI_SYS_BufInfo_t *pstBufInfo, void *pUsrData)
{
    if (pstRecMeta->bRecord)
    {
        MI_U8 *vaddr_cache;
        vdisp_copyinfo_t copyinfo;

        if (pstRecMeta->phddr_cache == 0)
        {
            if (mi_sys_MMA_Alloc(NULL, "vdisp_dump_cache", pstBufInfo->stFrameData.u32BufSize, &pstRecMeta->phddr_cache))
            {
                pstRecMeta->phddr_cache = 0;
                DBG_ERR(600, " dump in alloc dump_cache fail\n");
            }
        }
        if (pstRecMeta->phddr_cache)
        {
            MI_SYS_PixelFormat_e ePixelFmt = pstBufInfo->stFrameData.ePixelFormat;
            vdisp_copyinfo_plane_t *copyplane;
            MI_U32 u32Offset = 0;
            MI_U32 u32OutWidth = pstRecMeta->w;
            MI_U32 u32OutHeight = pstRecMeta->h;
            int i;

            memset(&copyinfo, 0, sizeof(copyinfo));
            if (ePixelFmt == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
            {
                copyinfo.plane_num = 1;
                copyinfo.plane[0].width = u32OutWidth * 2;
                copyinfo.plane[0].height = u32OutHeight;
            }
            else if (ePixelFmt == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
            {
                copyinfo.plane_num = 2;
                copyinfo.plane[0].width = u32OutWidth;
                copyinfo.plane[0].height = u32OutHeight;
                copyinfo.plane[1].width = u32OutWidth;
                copyinfo.plane[1].height = u32OutHeight / 2;
            }
            else
            {
                MI_SYS_BUG_ON(633, 1);
            }
            for (i = 0; i < copyinfo.plane_num; i++)
            {
                copyplane = &copyinfo.plane[i];
                copyplane->src_paddr = pstBufInfo->stFrameData.phyAddr[i];
                copyplane->src_vaddr = pstBufInfo->stFrameData.pVirAddr[i];
                copyplane->src_stride = pstBufInfo->stFrameData.u32Stride[i];
                copyplane->dst_paddr = pstRecMeta->phddr_cache + u32Offset;
                copyplane->dst_vaddr = NULL;
                copyplane->dst_stride = u32OutWidth;
                u32Offset += copyplane->height * u32OutWidth;
            }
            vdisp_blit_copy(&copyinfo);
        }
        vaddr_cache = mi_sys_Vmap(pstRecMeta->phddr_cache, pstBufInfo->stFrameData.u32BufSize, TRUE);
        if (vaddr_cache)
        {
            CamFsWrite(pstRecMeta->fd, vaddr_cache, pstBufInfo->stFrameData.u32BufSize);
        }
        else
        {
            DBG_ERR(661, "vmap dump cache fail\n");
        }
    }
}

static inline int _vdisp_check_can_copy_prev(vdisp_device_t *device, vdisp_inputport_t *inputport, sba_bufhead_t *curbuf)
{
    if (inputport->sync_buf_id)
    {
        if ((long)(inputport->sync_buf_id - curbuf->buf_id) >= 0)
            return 0;
        inputport->sync_buf_id = 0;
    }
    if (!device->prev_buf)
        return 0;
    if (device->prev_buf->ePixelFormat != curbuf->ePixelFormat)
        return 0;
    return 1;
}

static MI_S32 vdisp_OnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                    mi_sys_BindChnPort_t *pstChnPeerOutputPort, mi_sys_BindSetting_t *pstBindSetting,
                                    void *pUsrData)
{
    vdisp_device_t *dev = pUsrData;
    vdisp_allocator_t *allocator;
    vdisp_inputport_t *inputport;
    int ret = -1;

    VDISP_FUNC_ENTRY(695, "\n");
    if (pstChnCurInputPort->eModId != E_MI_MODULE_ID_VDISP || pstChnCurInputPort->u32DevId >= VDISP_DEV_NUM
        || pstChnCurInputPort->u32ChnId >= VDISP_CHN_NUM || pstChnCurInputPort->u32PortId != 0)
    {
        DBG_ERR(703, "Invalid cur port\n");
        return -1;
    }
    CamOsTsemDown(&module_sem);
    if (!_vdisp_module.binited)
    {
        DBG_ERR(711, "Module not inited\n");
        goto up;
    }
    CamOsMutexLock(&dev->mtx);
    if (!VDISP_IS_OPEN(dev))
    {
        DBG_ERR(720, "Device not open\n");
        goto unlock;
    }
    MI_SYS_BUG_ON(724, dev->inputport[pstChnCurInputPort->u32ChnId].bbind);
    inputport = &dev->inputport[pstChnCurInputPort->u32ChnId];
    if (!VDISP_IS_OVERLAY_CHN(pstChnCurInputPort->u32ChnId))
    {
        allocator = vdisp_allcator_create(VDISP_PORT_OUTPUT, &inputport->inputport);
        if (allocator == NULL)
        {
            DBG_ERR(734, "create allocator fail\n");
            goto unlock;
        }
        if (mi_sys_SetPeerOutputPortCusAllocator(dev->devhandle, pstChnCurInputPort->u32ChnId, 0, 0, &allocator->sys_allocator) < 0)
        {
            allocator->sys_allocator.ops->OnRelease(&allocator->sys_allocator);
            goto unlock;
        }
    }
    dev->inputport[pstChnCurInputPort->u32ChnId].bindport = *pstChnPeerOutputPort;
    dev->inputport[pstChnCurInputPort->u32ChnId].bbind = 1;
    if (dev->inputport[pstChnCurInputPort->u32ChnId].status == VDISP_INPUTPORT_ENABLED)
        sba_enable(&dev->bufqueue, inputport->sub_buf_id, 1);
    ret = 0;

unlock:
    CamOsMutexUnlock(&dev->mtx);
up:
    CamOsTsemUp(&module_sem);
    return ret;
}

static MI_S32 vdisp_OnUnBindInputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                      mi_sys_BindChnPort_t *pstChnPeerOutputPort, void *pUsrData)
{
    vdisp_device_t *dev = pUsrData;
    int ret = -1;
    vdisp_inputport_t *inputport;

    VDISP_FUNC_ENTRY(774, "\n");
    if (pstChnCurInputPort->eModId != E_MI_MODULE_ID_VDISP || pstChnCurInputPort->u32DevId >= VDISP_DEV_NUM
        || pstChnCurInputPort->u32ChnId >= VDISP_CHN_NUM || pstChnCurInputPort->u32PortId != 0)
    {
        DBG_ERR(782, "Invalid cur port\n");
        return -1;
    }
    CamOsTsemDown(&module_sem);
    if (!_vdisp_module.binited)
    {
        DBG_ERR(790, "Module not inited\n");
        goto up;
    }
    CamOsMutexLock(&dev->mtx);
    if (dev->status == VDISP_DEVICE_UNINIT)
    {
        DBG_ERR(799, "Device not open\n");
        goto unlock;
    }
    inputport = &dev->inputport[pstChnCurInputPort->u32ChnId];
    if (!inputport->bbind)
    {
        DBG_ERR(805, "Input port not bound\n");
        goto unlock;
    }
    if (!VDISP_IS_OVERLAY_CHN(pstChnCurInputPort->u32ChnId))
    {
        if (mi_sys_SetPeerOutputPortCusAllocator(dev->devhandle, pstChnCurInputPort->u32ChnId, 0, 0, NULL) < 0)
        {
            DBG_ERR(814, "Set Null Custom allocator fail\n");
            goto unlock;
        }
    }
    memset(&dev->inputport[pstChnCurInputPort->u32ChnId].bindport, 0, sizeof(MI_SYS_ChnPort_t));
    dev->inputport[pstChnCurInputPort->u32ChnId].bbind = 0;
    ret = 0;

unlock:
    CamOsMutexUnlock(&dev->mtx);
up:
    CamOsTsemUp(&module_sem);
    return ret;
}

static MI_S32 vdisp_OnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                     mi_sys_BindChnPort_t *pstChnPeerInputPort, mi_sys_BindSetting_t *pstBindSetting,
                                     void *pUsrData)
{
    vdisp_device_t *dev = pUsrData;
    int ret = -1;

    if (pstChnCurOutputPort->eModId != E_MI_MODULE_ID_VDISP || pstChnCurOutputPort->u32DevId >= VDISP_DEV_NUM
        || pstChnCurOutputPort->u32ChnId >= VDISP_CHN_NUM || pstChnCurOutputPort->u32PortId != 0)
        return -1;
    CamOsTsemDown(&module_sem);
    if (_vdisp_module.binited)
    {
        CamOsMutexLock(&dev->mtx);
        if (VDISP_IS_OPEN(dev) && dev->status != VDISP_DEVICE_START)
        {
            dev->outputport.bbind = 1;
            ret = 0;
        }
        CamOsMutexUnlock(&dev->mtx);
    }
    CamOsTsemUp(&module_sem);
    return ret;
}

static MI_S32 vdisp_OnUnBindOutputPort(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                       mi_sys_BindChnPort_t *pstChnPeerInputPort, void *pUsrData)
{
    vdisp_device_t *dev = pUsrData;
    int ret = -1;

    if (pstChnCurOutputPort->eModId != E_MI_MODULE_ID_VDISP || pstChnCurOutputPort->u32DevId >= VDISP_DEV_NUM
        || pstChnCurOutputPort->u32ChnId >= VDISP_CHN_NUM || pstChnCurOutputPort->u32PortId != 0)
        return -1;
    CamOsTsemDown(&module_sem);
    if (_vdisp_module.binited)
    {
        CamOsMutexLock(&dev->mtx);
        if (dev->status != VDISP_DEVICE_UNINIT && dev->status != VDISP_DEVICE_START)
        {
            dev->outputport.bbind = 0;
            ret = 0;
        }
        CamOsMutexUnlock(&dev->mtx);
    }
    CamOsTsemUp(&module_sem);
    return ret;
}

static MI_BOOL vdisp_NeedIndividualWorkThread(MI_SYS_DRV_HANDLE hDrvHandle, MI_U32 *pu32DummySyncRegAddr, void *pUsrData)
{
    return TRUE;
}

static MI_S32 vdisp_BarrierAsyncOutputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_U32 u32ChannelId, void *pUsrData)
{
    VDISP_FUNC_ENTRY(906, "\n");
    return MI_SUCCESS;
}

static MI_S32 vdisp_OnPollingAsyncOutputTaskConfig(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                                   mi_sys_ChnTaskOutBufConfig_t *pstOutBufConfig, MI_U32 u32TimeoutMs,
                                                   void *pUsrData)
{
    vdisp_device_t *device = pUsrData;
    MI_SYS_BufConf_t *bufconf;

    VDISP_FUNC_ENTRY(921, "\n");
    if (device->status == VDISP_DEVICE_CLOSING)
        return 1;
    CamOsMutexLock(&device->mtx);
    if (device->status != VDISP_DEVICE_START)
    {
        CamOsMutexUnlock(&device->mtx);
        return 1;
    }
    if (device->bufqueue.count >= vdisp_bufq_depth)
    {
        CamOsMutexUnlock(&device->mtx);
        return 1;
    }
    pstOutBufConfig->bNeedAllocOutputBuf[0] = TRUE;
    bufconf = &pstOutBufConfig->astOutputPortPerfBufConfig[0];
    memset(bufconf, 0, sizeof(*bufconf));
    bufconf->eBufType = E_MI_SYS_BUFDATA_FRAME;
    bufconf->stFrameCfg.eFormat = device->outputport.attr.ePixelFormat;
    bufconf->stFrameCfg.eFrameScanMode = E_MI_SYS_FRAME_SCAN_MODE_PROGRESSIVE;
    bufconf->stFrameCfg.u16Width = device->outputport.attr.u32Width;
    bufconf->stFrameCfg.u16Height = device->outputport.attr.u32Height;
    CamOsMutexUnlock(&device->mtx);
    return 0;
}

mi_sys_TaskPrepareRes_e vdisp_OnPrepareAsyncOutputTaskMetaInfo(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                                               mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    VDISP_FUNC_ENTRY(961, "\n");
    return E_MI_SYS_TASK_PREPARE_SUCCESS;
}

mi_sys_TaskStatus_e vdisp_EnqueueAsyncOutputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                                 mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    sba_bufhead_t *buf;
    vdisp_device_t *device = pUsrData;

    VDISP_FUNC_ENTRY(975, "\n");
    if (device->status == VDISP_DEVICE_CLOSING)
        return E_MI_SYS_TASK_DROP;
    CamOsMutexLock(&device->mtx);
    buf = vdisp_getoutputbuf(device, pstOutputTask, device->outputport.interval);
    if (buf == NULL)
    {
        CamOsMutexUnlock(&device->mtx);
        return E_MI_SYS_TASK_RETRY_LATER;
    }
    sba_queuebuf(&device->bufqueue, buf);
    InitClipRgn(&buf->dirtyRGN, NULL);
    buf->dirtyChnMap = 0;
    buf->deprecatedChnMap = 0;
    CamOsMutexUnlock(&device->mtx);
    return E_MI_SYS_TASK_RUNING;
}

mi_sys_TaskStatus_e vdisp_DequeueOutputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                            mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    vdisp_device_t *device = pUsrData;
    MI_U16 u16FillFence;
    MI_U16 u16Fence = 0;
    MI_U16 u16OverlayFence;
    sba_bufhead_t *curbuf;
    vdisp_inputport_t *inputport;
    int i;
    int need_copy_cnt = 0;
    vdisp_copyinfo_t *pstcopyarray;

    VDISP_FUNC_ENTRY(1020, "\n");
    pstcopyarray = CamOsMemAlloc(sizeof(vdisp_copyinfo_t) * VDISP_OVERLAY_CHN_START);
    if (pstcopyarray == NULL)
    {
        DBG_WRN(1025, "alloc buf fail\n");
        return E_MI_SYS_TASK_DROP;
    }
    memset(pstcopyarray, 0, sizeof(vdisp_copyinfo_t) * VDISP_OVERLAY_CHN_START);
    CamOsMutexLock(&device->mtx);
    curbuf = sba_dequeuebuf(&device->bufqueue);
    if (device->status == VDISP_DEVICE_CLOSING)
    {
        if (curbuf)
            sba_freebufhead(curbuf);
        CamOsMemRelease(pstcopyarray);
        CamOsMutexUnlock(&device->mtx);
        return E_MI_SYS_TASK_DROP;
    }
    if (curbuf == NULL)
    {
        DBG_WRN(1046, "curbuf == NULL\n");
        CamOsMemRelease(pstcopyarray);
        CamOsMutexUnlock(&device->mtx);
        return E_MI_SYS_TASK_DROP;
    }
    for (i = 0; i < VDISP_OVERLAY_CHN_START; i++)
    {
        inputport = &device->inputport[i];
        if (inputport->status == VDISP_INPUTPORT_ENABLED)
        {
            if (!(curbuf->dirtyChnMap >> i & 1) || (curbuf->deprecatedChnMap >> i & 1))
            {
                if (_vdisp_check_can_copy_prev(device, inputport, curbuf))
                {
                    vdisp_copyinfo_t *copyinfo = &pstcopyarray[need_copy_cnt];

                    vdisp_addtocopy_prev(copyinfo, inputport, curbuf, device->prev_buf, device->prev_buf->ePixelFormat);
                    vdisp_rgn_add_rect(&curbuf->dirtyRGN, inputport->attr.u32OutX, inputport->attr.u32OutY,
                                       inputport->attr.u32OutWidth, inputport->attr.u32OutHeight);
                    need_copy_cnt++;
                }
            }
        }
    }
    for (i = 0; i < need_copy_cnt; i++)
    {
        vdisp_copyinfo_t *copyinfo = &pstcopyarray[i];

        u16Fence = vdisp_blit_copy(copyinfo);
    }
    u16OverlayFence = _vdisp_blend_overlay(device, curbuf, &curbuf->dirtyRGN);
    u16FillFence = vdisp_fill_buf_not_ready(pstOutputTask->pastOutputPortBufInfo[0], &curbuf->dirtyRGN,
                                            device->outputport.attr.u32BgColor);
    u16Fence = u16FillFence ? u16FillFence : (u16OverlayFence ? u16OverlayFence : u16Fence);
    if (u16Fence)
        vdisp_blit_finish(u16Fence);
    device->outputport.u64SendOk++;
    EmptyClipRgn(&curbuf->dirtyRGN);
    vdisp_try_record(&device->outputport.record, pstOutputTask->pastOutputPortBufInfo[0], NULL);
    if (device->prev_buf)
        sba_freebufhead(device->prev_buf);
    device->prev_buf = curbuf;
    CamOsMemRelease(pstcopyarray);
    CamOsMutexUnlock(&device->mtx);
    return E_MI_SYS_TASK_DONE;
}

mi_sys_TaskStatus_e vdisp_CheckOutputTaskStatus(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                                mi_sys_ChnOutputTaskInfo_t *pstOutputTask,
                                                MI_U32 u32MillsecAfterTaskEnqueuedvoid, void *pUsrData)
{
    vdisp_device_t *device = pUsrData;
    sba_bufhead_t *curbuf;
    MI_U32 chnNotReady;

    VDISP_FUNC_ENTRY(1117, "\n");
    if (device->status == VDISP_DEVICE_CLOSING)
        return E_MI_SYS_TASK_DROP;
    CamOsMutexLock(&device->mtx);
    curbuf = sba_firstbuf(&device->bufqueue);
    if (curbuf == NULL)
    {
        CamOsMutexUnlock(&device->mtx);
        return E_MI_SYS_TASK_DROP;
    }
    if (MI_VDISP_IMPL_GetBufInfoFromBufhead(curbuf)->stFrameData.phyAddr[0]
        != pstOutputTask->pastOutputPortBufInfo[0]->stFrameData.phyAddr[0])
        goto running;
    if (device->outputport.attr.u32FrmRate == 0)
    {
        chnNotReady = device->enabledChnMap ^ curbuf->dirtyChnMap;
        if (chnNotReady)
        {
            if (abs((MI_S64)(vdisp_get_cur_stc() - device->u64next_stc)) < 20000
                || vdisp_get_cur_stc() > device->u64next_stc)
            {
                if (!sba_isbufempty(&device->bufqueue, curbuf))
                    goto running;
                sba_completebuf(&device->bufqueue, curbuf);
                sba_skipallocfromfirst(&device->bufqueue);
            }
            else
            {
                goto running;
            }
        }
    }
    else
    {
        if ((MI_S64)(vdisp_get_cur_stc() - device->u64next_stc) < 0)
            goto running;
    }
    if (sba_isbufcomplete(&device->bufqueue, curbuf))
    {
        device->u64next_stc = vdisp_get_cur_stc() + device->outputport.interval;
        mi_sys_NotifyWakeupISREvent(device->devhandle, 0);
        CamOsMutexUnlock(&device->mtx);
        return E_MI_SYS_TASK_DONE;
    }
running:
    CamOsMutexUnlock(&device->mtx);
    return E_MI_SYS_TASK_RUNING;
}

MI_S32 vdisp_OnOutputPortBufRelease(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurryPort,
                                    MI_SYS_BufInfo_t *pstBufInfo)
{
    return MI_SUCCESS;
}

mi_sys_TaskPrepareRes_e vdisp_OnPreProcessInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                                    mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                                    mi_sys_ChnTaskOutBufConfig_t *pstBufConfig, void *pUsrData)
{
    vdisp_device_t *device = pUsrData;

    VDISP_FUNC_ENTRY(1230, "\n");
    if (device->bufqueue.count < vdisp_bufq_depth)
        mi_sys_NotifyWakeupISREvent(device->devhandle, 0);
    return E_MI_SYS_TASK_PREPARE_SUCCESS;
}

MI_S32 vdisp_BarrierInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ, MI_U32 u32ChannelId, void *pUsrData)
{
    VDISP_FUNC_ENTRY(1245, "\n");
    return MI_SUCCESS;
}

mi_sys_TaskStatus_e vdisp_EnqueueInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                           mi_sys_ChnInputTaskInfo_t *pstInputTask,
                                           mi_sys_ChnOutputTaskInfo_t *pstOutputTask, void *pUsrData)
{
    vdisp_device_t *device = pUsrData;
    MI_U16 u16PortId = 0;
    MI_SYS_BufInfo_t *bufinfo;
    sba_bufhead_t *curbuf;
    vdisp_allocation_t *allocation;

    VDISP_FUNC_ENTRY(1263, "\n");
    if (device->status == VDISP_DEVICE_CLOSING)
        return E_MI_SYS_TASK_DROP;
    CamOsMutexLock(&device->mtx);
    if (pstInputTask->u32ChnId >= VDISP_CHN_NUM)
        goto drop;
    if (device->inputport[pstInputTask->u32ChnId].status != VDISP_INPUTPORT_ENABLED)
        goto drop;
    bufinfo = pstInputTask->pastInputPortBufInfo[u16PortId];
    if (bufinfo == NULL)
        goto retry;
    if (VDISP_IS_OVERLAY_CHN(pstInputTask->u32ChnId))
    {
        vdisp_overlayinfo_t *overlayinfo = &device->overlayinfo[pstInputTask->u32ChnId - VDISP_OVERLAY_CHN_START];
        vdisp_overlay_bufinfo_t *pstOverlayBufInfo;

        if (overlayinfo->overlayinputport == NULL)
            goto drop;
        pstOverlayBufInfo = CamOsMemAlloc(sizeof(vdisp_overlay_bufinfo_t));
        if (pstOverlayBufInfo == NULL)
            goto retry;
        pstOverlayBufInfo->overlaybufinfo = bufinfo;
        pstOverlayBufInfo->done = FALSE;
        CAM_OS_LIST_ADD_TAIL(&pstOverlayBufInfo->stBufInfoList, &overlayinfo->stBufInfoList);
        CamOsAtomicIncReturn(&overlayinfo->overlayBufCnt);
        CamOsMutexUnlock(&device->mtx);
        return E_MI_SYS_TASK_RUNING;
    }
    allocation = vdisp_bufinfo2allocation(bufinfo);
    if (allocation == NULL || allocation->magic != VDISP_ALLOCATION_MAGIC)
    {
        DBG_WRN(1325, "Dev %d-inputport %d: get buf not from our allocator: allocation=%p, bufinfo=[%llx]\n",
                device - _vdisp_module.dev, pstInputTask->u32ChnId, allocation, bufinfo->stFrameData.phyAddr[0]);
        goto drop;
    }
    curbuf = allocation->subbufhd->buf;
    if (curbuf == NULL)
        goto retry;
    vdisp_rgn_add_rect(&curbuf->dirtyRGN, device->inputport[pstInputTask->u32ChnId].attr.u32OutX,
                       device->inputport[pstInputTask->u32ChnId].attr.u32OutY,
                       device->inputport[pstInputTask->u32ChnId].attr.u32OutWidth,
                       device->inputport[pstInputTask->u32ChnId].attr.u32OutHeight);
    curbuf->dirtyChnMap |= 1 << pstInputTask->u32ChnId;
    device->inputport[pstInputTask->u32ChnId].u64RecvOk++;
    if (device->outputport.attr.u32FrmRate == 0 && device->enabledChnMap == curbuf->dirtyChnMap)
    {
        sba_completebuf(&device->bufqueue, curbuf);
        mi_sys_NotifyWakeupISREvent(device->devhandle, 0);
    }
    CamOsMutexUnlock(&device->mtx);
    return E_MI_SYS_TASK_DONE;

retry:
    CamOsMutexUnlock(&device->mtx);
    return E_MI_SYS_TASK_RETRY_LATER;
drop:
    CamOsMutexUnlock(&device->mtx);
    return E_MI_SYS_TASK_DROP;
}

mi_sys_TaskStatus_e vdisp_DequeueInputTask(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                           mi_sys_ChnInputTaskInfo_t *pstInputTask, void *pUsrData)
{
    return E_MI_SYS_TASK_DONE;
}

mi_sys_TaskStatus_e vdisp_CheckInputTaskStatus(struct MHAL_CMDQ_CmdqInterface_s *pstMHALCMDQ,
                                               mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U32 u32MillsecAfterTaskEnqueued,
                                               void *pUsrData)
{
    vdisp_device_t *device = pUsrData;

    if (device->status == VDISP_DEVICE_CLOSING)
        return E_MI_SYS_TASK_DROP;
    if (VDISP_IS_OVERLAY_CHN(pstInputTask->u32ChnId)
        && device->inputport[pstInputTask->u32ChnId].status == VDISP_INPUTPORT_ENABLED)
    {
        vdisp_overlayinfo_t *overlayinfo = &device->overlayinfo[pstInputTask->u32ChnId - VDISP_OVERLAY_CHN_START];
        vdisp_overlay_bufinfo_t *pstOverlayBufInfo;
        struct CamOsListHead_t *pos;
        struct CamOsListHead_t *n;

        CamOsMutexLock(&device->mtx);
        CAM_OS_LIST_FOR_EACH_SAFE(pos, n, &overlayinfo->stBufInfoList)
        {
            pstOverlayBufInfo = CAM_OS_CONTAINER_OF(pos, vdisp_overlay_bufinfo_t, stBufInfoList);
            if (pstOverlayBufInfo && pstOverlayBufInfo->done
                && pstOverlayBufInfo->overlaybufinfo == pstInputTask->pastInputPortBufInfo[0])
            {
                CamOsAtomicDecReturn(&overlayinfo->overlayBufCnt);
                CAM_OS_LIST_DEL(&pstOverlayBufInfo->stBufInfoList);
                CamOsMemRelease(pstOverlayBufInfo);
                device->inputport[pstInputTask->u32ChnId].u64RecvOk++;
                CamOsMutexUnlock(&device->mtx);
                return E_MI_SYS_TASK_DONE;
            }
        }
        CamOsMutexUnlock(&device->mtx);
        return E_MI_SYS_TASK_RUNING;
    }
    return E_MI_SYS_TASK_DONE;
}

MI_S32 vdisp_OnGetInputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurInputPort,
                                          mi_sys_BindChnPort_t *pstChnPeerOutputPort,
                                          mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    return MI_SUCCESS;
}

MI_S32 vdisp_OnGetOutputPortBindCapability(MI_SYS_DRV_HANDLE hDrvHandle, mi_sys_BindChnPort_t *pstChnCurOutputPort,
                                           mi_sys_BindChnPort_t *pstChnPeerInputPort,
                                           mi_sys_PortBindCaps_t *pstPortBindCaps, void *pUsrData)
{
    pstPortBindCaps->u32ExtSupportedBindMode = E_MI_SYS_BIND_TYPE_FRAME_BASE;
    return MI_SUCCESS;
}

vdisp_device_t *MI_VDISP_IMPL_GetDevice(MI_VDISP_DEV DevId)
{
    return &_vdisp_module.dev[DevId];
}

MI_U32 _MI_VDISP_IMPL_CalFrameSize(MI_SYS_PixelFormat_e ePixelFmt, MI_U16 u16Width, MI_U16 u16Height)
{
    MI_U32 size;

    switch (ePixelFmt)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
            size = u16Width * 2;
            size = size * u16Height;
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            size = u16Height * u16Width;
            size = size * 3 / 2;
            break;
        default:
            size = 0;
            DBG_ERR(1464, "unsupported pixel format %d \n", ePixelFmt);
            break;
    }
    return size;
}

void MI_VDISP_IMPL_InitBufInfoFromSubBuf(MI_SYS_BufInfo_t *bufinfo, sba_subbufhead_t *subbufhd, MI_U64 u64TargetPts)
{
    MI_SYS_FrameData_t *dataFrame;
    MI_SYS_FrameData_t *bigDataFrame;
    MI_U32 u32Offset;
    int cnt;
    int i;
    sba_bufhead_t *buf = subbufhd->buf;
    MI_SYS_BufInfo_t *bigbufinfo = buf->priv;

    buf->flags &= ~4;
    memset(bufinfo, 0, sizeof(*bufinfo));
    cnt = buf->planenum;
    bufinfo->eBufType = E_MI_SYS_BUFDATA_FRAME;
    dataFrame = &bufinfo->stFrameData;
    dataFrame->ePhylayoutType = NORMAL_FRAME_DATA;
    bufinfo->u64Pts = u64TargetPts;
    bigDataFrame = &bigbufinfo->stFrameData;
    dataFrame->eTileMode = bigDataFrame->eTileMode;
    dataFrame->ePixelFormat = bigDataFrame->ePixelFormat;
    dataFrame->eCompressMode = bigDataFrame->eCompressMode;
    dataFrame->eFrameScanMode = bigDataFrame->eFrameScanMode;
    dataFrame->eFieldType = bigDataFrame->eFieldType;
    dataFrame->u16Width = sba_subbufvalidwidth(subbufhd);
    dataFrame->u16Height = sba_subbufvalidheight(subbufhd);
    dataFrame->u32BufSize = _MI_VDISP_IMPL_CalFrameSize(dataFrame->ePixelFormat, dataFrame->u16Width, dataFrame->u16Height);
    for (i = 0; i < cnt; i++)
    {
        dataFrame->u32Stride[i] = subbufhd->buf->bufplane[i].stride;
        u32Offset = buf->bufplane[i].pixel_offset(&buf->bufplane[i], subbufhd->suballcinfo->x, subbufhd->suballcinfo->y);
        dataFrame->phyAddr[i] = buf->bufplane[i].paddr + u32Offset;
        dataFrame->pVirAddr[i] = subbufhd->buf->bufplane[i].vaddr ? buf->bufplane[i].vaddr + u32Offset : NULL;
    }
}

void MI_VDISP_IMPL_InitBufHeadFromBufInfo(sba_bufhead_t *bufhd, MI_SYS_BufInfo_t *bufinfo, uint64_t u64pts,
                                          uint32_t pts_tolerance)
{
    int cnt = MI_VDISP_IMPL_GetBufPlaneNum(bufinfo->stFrameData.ePixelFormat);
    int i;

    bufhd->priv = bufinfo;
    bufhd->type = VIDSP_BUF_TYPE_NORMAL;
    bufhd->u64pts = u64pts;
    bufhd->planenum = cnt;
    bufhd->width = bufinfo->stFrameData.u16Width;
    bufhd->height = bufinfo->stFrameData.u16Height;
    bufhd->ePixelFormat = bufinfo->stFrameData.ePixelFormat;
    bufhd->pts_tolerance = pts_tolerance;
    for (i = 0; i < cnt; i++)
    {
        bufhd->bufplane[i].paddr = bufinfo->stFrameData.phyAddr[i];
        bufhd->bufplane[i].vaddr = bufinfo->stFrameData.pVirAddr[i];
        bufhd->bufplane[i].stride = bufinfo->stFrameData.u32Stride[i];
    }
    if (bufinfo->stFrameData.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
    {
        bufhd->bufplane[0].pixel_offset = vdisp_pixel_offset_yuv422_yuyv;
    }
    else if (bufinfo->stFrameData.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
    {
        bufhd->bufplane[0].pixel_offset = vdisp_pixel_offset_yuv420_y;
        bufhd->bufplane[1].pixel_offset = vdisp_pixel_offset_yuv420_uv;
    }
    else
    {
        MI_SYS_BUG_ON(1548, 1);
    }
}

MI_SYS_BufInfo_t *MI_VDISP_IMPL_GetBufInfoFromBufhead(sba_bufhead_t *bufhd)
{
    return bufhd->priv;
}

MI_S32 MI_VDISP_IMPL_Init(void)
{
    int i;
    int j;
    int ret = MI_SUCCESS;
    static MI_BOOL brecord[VDISP_DEV_NUM][VDISP_CHN_NUM];
    static MI_U8 brecordDir[VDISP_DEV_NUM][VDISP_CHN_NUM][128];

    VDISP_FUNC_ENTRY(1565, "Vdisp Module Init\n");
    /* not again while it is in use; this runs under the mutex of the device */
    if (!_vdisp_module.binited)
        CamOsTsemInit(&module_sem, 1);
    CamOsTsemDown(&module_sem);
    if (_vdisp_module.binited)
    {
        DBG_ERR(1571, "VDISP IMPL: inited already\n");
        ret = MI_VDISP_ERR_MOD_INITED;
        goto out;
    }
    if (sba_init() < 0)
    {
        DBG_ERR(1578, "VDISP IMPL: subbuf allocator init fail\n");
        ret = MI_VDISP_ERR_FAIL;
        goto out;
    }
    vdisp_allcator_init();
    for (i = 0; i < VDISP_DEV_NUM; i++)
    {
        for (j = 0; j < VDISP_CHN_NUM; j++)
        {
            brecord[i][j] = _vdisp_module.dev[i].inputport[j].record.bRecord;
            strcpy(brecordDir[i][j], _vdisp_module.dev[i].inputport[j].record.dump_dir);
        }
    }
    memset(&_vdisp_module, 0, sizeof(_vdisp_module));
    for (i = 0; i < VDISP_DEV_NUM; i++)
    {
        for (j = 0; j < VDISP_CHN_NUM; j++)
        {
            _vdisp_module.dev[i].inputport[j].record.bRecord = brecord[i][j];
            strcpy(_vdisp_module.dev[i].inputport[j].record.dump_dir, brecordDir[i][j]);
        }
    }
    for (i = 0; i < VDISP_DEV_NUM; i++)
        CamOsMutexInit(&_vdisp_module.dev[i].mtx);
    vdisp_blit_open();
    region_substract_init();
    _vdisp_module.binited = 1;
out:
    CamOsTsemUp(&module_sem);
    return ret;
}

MI_S32 MI_VDISP_IMPL_Exit(void)
{
    int ret = MI_SUCCESS;
    int i;
    vdisp_device_t *dev;

    VDISP_FUNC_ENTRY(1626, "Vdisp Module Exit\n");
    if (!_vdisp_module.binited)
        return MI_SUCCESS;
    for (i = 0; i < VDISP_DEV_NUM; i++)
        MI_VDISP_IMPL_CloseDevice(i);
    CamOsTsemDown(&module_sem);
    for (i = 0; i < VDISP_DEV_NUM; i++)
    {
        dev = &_vdisp_module.dev[i];
        if (dev->status != VDISP_DEVICE_UNINIT)
        {
            DBG_ERR(1644, "Device %d not closed\n", i);
            ret = MI_VDISP_ERR_DEV_NOT_CLOSE;
            goto out;
        }
    }
    if (sba_deinit() < 0)
    {
        DBG_ERR(1652, "Sub buf allocator deinit fail\n");
        ret = MI_VDISP_ERR_FAIL;
        goto out;
    }
    vdisp_allcator_deinit();
    for (i = 0; i < VDISP_DEV_NUM; i++)
        CamOsMutexDestroy(&_vdisp_module.dev[i].mtx);
    vdisp_blit_close();
    region_substract_deinit();
    _vdisp_module.binited = 0;
    CamOsTsemUp(&module_sem);
    CamOsTsemDeinit(&module_sem);
    return ret;
out:
    CamOsTsemUp(&module_sem);
    return ret;
}

/* The last program has gone, perhaps without closing anything. */
void MI_VDISP_IMPL_Abandon(void)
{
    vdisp_device_t *dev;
    vdisp_device_status_e oldstatus;
    int i;
    int j;

    if (!_vdisp_module.binited)
        return;
    for (i = 0; i < VDISP_DEV_NUM; i++)
    {
        dev = &_vdisp_module.dev[i];
        if (dev->status == VDISP_DEVICE_UNINIT)
            continue;
        MI_VDISP_IMPL_StopDev(i);
        for (j = 0; j < VDISP_CHN_NUM; j++)
        {
            if (dev->inputport[j].status == VDISP_INPUTPORT_ENABLED)
                MI_VDISP_IMPL_DisableInputChannel(i, j);
        }
        CamOsTsemDown(&module_sem);
        CamOsMutexLock(&dev->mtx);
        oldstatus = dev->status;
        dev->status = VDISP_DEVICE_CLOSING;
        CamOsMutexUnlock(&dev->mtx);
        vdisp_close(i, oldstatus);
        CamOsTsemUp(&module_sem);
    }
    MI_VDISP_IMPL_Exit();
}

static const char *mi_vdisp_DevStatus2Str(vdisp_device_status_e status)
{
    switch (status)
    {
        case VDISP_DEVICE_UNINIT:
            return "UnInit";
        case VDISP_DEVICE_INIT:
            return "Init";
        case VDISP_DEVICE_START:
            return "Start";
        case VDISP_DEVICE_STOP:
            return "Stop";
        default:
            return "Unkown";
    }
}

static const char *mi_vdisp_InportStatus2Str(vdisp_inputport_status_e status)
{
    switch (status)
    {
        case VDISP_INPUTPORT_UNINIT:
            return "UnInit";
        case VDISP_INPUTPORT_INIT:
            return "Init";
        case VDISP_INPUTPORT_ENABLED:
            return "Enabled";
        case VDISP_INPUTPORT_DISABLED:
            return "Disabled";
        default:
            return "Unkown";
    }
}

MI_S32 mi_vdisp_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    vdisp_device_t *dev = &_vdisp_module.dev[u32DevId];

    handle.OnPrintOut(handle, "\n");
    handle.OnPrintOut(handle, "======================================Private Vdisp%d Info ======================================\n", u32DevId);
    handle.OnPrintOut(handle, "%11s%10s\n", "DevStatus", "AllocCnt");
    handle.OnPrintOut(handle, "%11s", mi_vdisp_DevStatus2Str(dev->status));
    handle.OnPrintOut(handle, "%10d", dev->allocator_cnt);
    return MI_SUCCESS;
}

MI_S32 mi_vdisp_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 mi_vdisp_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    MI_S32 i;
    vdisp_device_t *dev;
    vdisp_inputport_t *inputport;

    if (u32DevId >= VDISP_DEV_NUM)
    {
        DBG_ERR(1745, "Invalid DevId=%d\n", u32DevId);
        return MI_VDISP_ERR_INVALID_DEVID;
    }
    dev = &_vdisp_module.dev[u32DevId];
    handle.OnPrintOut(handle, "------------------------------------------------------- Input Port Info ------------------------------------------------\n");
    handle.OnPrintOut(handle, "%8s%12s%6s%6s%6s%6s%11s%15s\n", "PortID", "PortStatus", "ChnX", "ChnY", "ChnW", "ChnH", "IsFreeRun", "RecvOk");
    for (i = 0; i < VDISP_CHN_NUM; i++)
    {
        inputport = &dev->inputport[i];
        handle.OnPrintOut(handle, "%8d", i);
        handle.OnPrintOut(handle, "%12s", mi_vdisp_InportStatus2Str(inputport->status));
        handle.OnPrintOut(handle, "%6d", inputport->attr.u32OutX);
        handle.OnPrintOut(handle, "%6d", inputport->attr.u32OutY);
        handle.OnPrintOut(handle, "%6d", inputport->attr.u32OutWidth);
        handle.OnPrintOut(handle, "%6d", inputport->attr.u32OutHeight);
        handle.OnPrintOut(handle, "%11d", inputport->attr.s32IsFreeRun);
        handle.OnPrintOut(handle, "%15llu\n", inputport->u64RecvOk);
    }
    return MI_SUCCESS;
}

MI_S32 mi_vdisp_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    vdisp_device_t *dev = &_vdisp_module.dev[u32DevId];
    int idMaskArray[5] = {0};
    int idMaskArray1[5] = {0};
    int flagMaskArray[5] = {0};
    int bufid[5] = {0};
    int bufcnt = 0;

    handle.OnPrintOut(handle, "------------------------------------------------------ Output Port Info -------------------------------------------------\n");
    handle.OnPrintOut(handle, "%8s%13s%9s%10s%9s%7s%8s%15s\n", "Inited", "FrmInterval", "BgColor", "PixelFmt", "FrmRate", "Width", "Height", "SendOk");
    handle.OnPrintOut(handle, "%8d", dev->outputport.binited);
    handle.OnPrintOut(handle, "%13llu", dev->outputport.interval);
    handle.OnPrintOut(handle, "%9d", dev->outputport.attr.u32BgColor);
    handle.OnPrintOut(handle, "%10d", dev->outputport.attr.ePixelFormat);
    handle.OnPrintOut(handle, "%9d", dev->outputport.attr.u32FrmRate);
    handle.OnPrintOut(handle, "%7d", dev->outputport.attr.u32Width);
    handle.OnPrintOut(handle, "%8d", dev->outputport.attr.u32Height);
    handle.OnPrintOut(handle, "%15llu\n", dev->outputport.u64SendOk);
    CamOsMutexLock(&dev->mtx);
    sba_dumpbufQ(&dev->bufqueue, idMaskArray, idMaskArray1, flagMaskArray, &bufcnt, bufid);
    handle.OnPrintOut(handle, "------------------------------------------------------ bufQ Info -------------------------------------------------\n");
    handle.OnPrintOut(handle, "%5s %22s %25s\n", "bufId", "chn(31->0)tainted/unfinished", "   flag(SKIP/COMPLETE/FRESH)");
    for (bufcnt--; bufcnt >= 0; bufcnt--)
    {
        int i;

        handle.OnPrintOut(handle, "%5d", bufid[bufcnt]);
        handle.OnPrintOut(handle, "   ");
        for (i = 16; i > 0; i--)
        {
            if (i % 4 == 0)
                handle.OnPrintOut(handle, " ");
            handle.OnPrintOut(handle, "%1X", (idMaskArray[bufcnt] & (1 << (i - 1))) >> (i - 1));
        }
        handle.OnPrintOut(handle, "           ");
        for (i = 0; i < 3; i++)
            handle.OnPrintOut(handle, "%3X/", (flagMaskArray[bufcnt] & (1 << i)) >> i);
        handle.OnPrintOut(handle, "\n");
        handle.OnPrintOut(handle, "        ");
        for (i = 16; i > 0; i--)
        {
            if (i % 4 == 0)
                handle.OnPrintOut(handle, " ");
            handle.OnPrintOut(handle, "%1X", (idMaskArray1[bufcnt] & (1 << (i - 1))) >> (i - 1));
        }
        handle.OnPrintOut(handle, "\n");
    }
    CamOsMutexUnlock(&dev->mtx);
    return MI_SUCCESS;
}

MI_S32 mi_vdisp_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, void *pUsrData)
{
    return MI_SUCCESS;
}

MI_S32 mi_vdisp_DebugSetChnStatus(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8ChnId;
    MI_U8 u8Status;

    if (argc < 3)
    {
        DBG_ERR(1842, "1.ChnID 2.Status[0/1]\n");
        s32Ret = E_MI_ERR_FAILED;
        return s32Ret;
    }
    u8ChnId = CamOsStrtoul(argv[1], NULL, 10);
    u8Status = CamOsStrtoul(argv[2], NULL, 10);
    handle.OnPrintOut(handle, "ChnID(%d), Status(%d)\r\n", u8ChnId, u8Status);
    if (u8Status == 1)
        MI_VDISP_IMPL_EnableInputChannel(u32DevId, u8ChnId);
    else if (u8Status == 0)
        MI_VDISP_IMPL_DisableInputChannel(u32DevId, u8ChnId);
    return s32Ret;
}

MI_S32 mi_vdisp_DebugSetChnFreeRun(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8ChnId;
    MI_U8 u8isFreeRun;
    MI_VDISP_InputChnAttr_t stInputPortAttr;

    if (argc < 3)
    {
        DBG_ERR(1874, "1.ChnId 2.isFreeRun[0/1]\n");
        return E_MI_ERR_FAILED;
    }
    u8ChnId = CamOsStrtoul(argv[1], NULL, 10);
    u8isFreeRun = CamOsStrtoul(argv[2], NULL, 10);
    handle.OnPrintOut(handle, "ChnId(%d), FreeRun(%d)\r\n", u8ChnId, u8isFreeRun);
    if (MI_VDISP_IMPL_GetInputChannelAttr(u32DevId, u8ChnId, &stInputPortAttr) == MI_SUCCESS)
    {
        stInputPortAttr.s32IsFreeRun = u8isFreeRun;
        if (MI_VDISP_IMPL_SetInputChannelAttr(u32DevId, u8ChnId, &stInputPortAttr) == MI_SUCCESS)
        {
            DBG_INFO(1889, "Vdisp set input chn attr dev(%d) chn(%d)\n", u32DevId, u8ChnId);
        }
    }
    return s32Ret;
}

MI_S32 mi_vdisp_DebugSetDevPause(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Ret = MI_SUCCESS;
    MI_U8 u8Pause;

    if (argc < 2)
    {
        DBG_ERR(1905, "1.Pause[0/1]\n");
        s32Ret = E_MI_ERR_FAILED;
        return s32Ret;
    }
    u8Pause = CamOsStrtoul(argv[1], NULL, 10);
    handle.OnPrintOut(handle, "u32DevId(%d), Pause(%d)\r\n", u32DevId, u8Pause);
    if (u8Pause == 1)
        MI_VDISP_IMPL_StartDev(u32DevId);
    else if (u8Pause == 0)
        MI_VDISP_IMPL_StopDev(u32DevId);
    return s32Ret;
}

MI_S32 _mi_vdisp_DebugDumpIn(vdisp_device_t *device, MI_U8 u8DevId, MI_U8 u8ChnId, MI_U8 *u8DirPath, MI_BOOL bStart)
{
    CamFsFd fd;
    CamFsRet_e eRet;
    char szFn[128];
    MI_U64 u64Time;

    if (device->inputport[u8ChnId].status == VDISP_INPUTPORT_UNINIT || device->inputport[u8ChnId].status == VDISP_INPUTPORT_DISABLED)
    {
        DBG_ERR(1936, " input chn [%d] status=[%d] wrong \n", device->inputport[u8ChnId].status);
        return MI_VDISP_ERR_FAIL;
    }
    if (bStart)
    {
        {
            CamOsTimespec_t sttime = {0};

            CamOsGetMonotonicTime(&sttime);
            u64Time = (MI_U64)sttime.nSec * 1000000 + sttime.nNanoSec / 1000;
        }
        sprintf(szFn, "%s/dump_in_%d_%lld_%dx%d.vdisp", u8DirPath, u8ChnId, u64Time,
                device->inputport[u8ChnId].attr.u32OutWidth, device->inputport[u8ChnId].attr.u32OutHeight);
        eRet = CamFsOpen(&fd, szFn, O_RDWR | O_CREAT | O_TRUNC | O_SYNC, 0644);
        if (eRet != CAM_FS_OK)
        {
            DBG_ERR(1950, " open file fail \n");
            return MI_VDISP_ERR_FAIL;
        }
        device->inputport[u8ChnId].record.bRecord = TRUE;
        device->inputport[u8ChnId].record.fd = fd;
        device->inputport[u8ChnId].record.phddr_cache = 0;
        device->inputport[u8ChnId].record.vaddr_cache = NULL;
        strcpy(device->inputport[u8ChnId].record.dump_dir, u8DirPath);
        device->inputport[u8ChnId].record.w = device->inputport[u8ChnId].attr.u32OutWidth;
        device->inputport[u8ChnId].record.h = device->inputport[u8ChnId].attr.u32OutHeight;
    }
    else
    {
        if (device->inputport[u8ChnId].record.fd)
        {
            CamFsClose(device->inputport[u8ChnId].record.fd);
            mi_sys_UnVmap(device->inputport[u8ChnId].record.vaddr_cache);
            mi_sys_MMA_Free(device->inputport[u8ChnId].record.phddr_cache);
            device->inputport[u8ChnId].record.fd = NULL;
        }
        device->inputport[u8ChnId].record.bRecord = FALSE;
        device->inputport[u8ChnId].record.vaddr_cache = NULL;
        device->inputport[u8ChnId].record.phddr_cache = 0;
    }
    return MI_SUCCESS;
}

MI_S32 _mi_vdisp_DebugDumpOut(vdisp_device_t *device, MI_U8 u8DevId, MI_U8 u8PortId, MI_U8 *u8DirPath, MI_BOOL bStart)
{
    CamFsFd fd;
    char szFn[128];
    MI_U64 u64Time;
    CamFsRet_e eRet;

    if (bStart)
    {
        {
            CamOsTimespec_t sttime = {0};

            CamOsGetMonotonicTime(&sttime);
            u64Time = (MI_U64)sttime.nSec * 1000000 + sttime.nNanoSec / 1000;
        }
        sprintf(szFn, "%s/dump_out_%d_%lld_%dx%d.vdisp", u8DirPath, u8PortId, u64Time,
                device->outputport.attr.u32Width, device->outputport.attr.u32Height);
        eRet = CamFsOpen(&fd, szFn, O_RDWR | O_CREAT | O_TRUNC | O_SYNC, 0644);
        if (eRet != CAM_FS_OK)
        {
            DBG_ERR(2005, " open file fail \n");
            return MI_VDISP_ERR_FAIL;
        }
        device->outputport.record.bRecord = TRUE;
        device->outputport.record.fd = fd;
        device->outputport.record.phddr_cache = 0;
        device->outputport.record.vaddr_cache = NULL;
        strcpy(device->outputport.record.dump_dir, u8DirPath);
        device->outputport.record.w = device->outputport.attr.u32Width;
        device->outputport.record.w = device->outputport.attr.u32Height;
    }
    else
    {
        if (device->outputport.record.fd)
        {
            CamFsClose(device->outputport.record.fd);
            mi_sys_UnVmap(device->outputport.record.vaddr_cache);
            mi_sys_MMA_Free(device->outputport.record.phddr_cache);
            device->outputport.record.fd = NULL;
        }
        device->outputport.record.bRecord = FALSE;
        device->outputport.record.vaddr_cache = NULL;
        device->outputport.record.phddr_cache = 0;
    }
    return MI_SUCCESS;
}

MI_S32 mi_vdisp_DebugDumpIn(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U8 u8DevId;
    MI_U8 u8ChnId;
    MI_U8 *u8DirPath;
    MI_BOOL bStart;
    vdisp_device_t *device = &_vdisp_module.dev[0];

    if (argc < 5)
    {
        DBG_ERR(2052, "1.u8DevId 2.ChnId 3.DirPath 4.Start/Stop:<1/0>\n");
        return MI_VDISP_ERR_FAIL;
    }
    u8DevId = CamOsStrtoul(argv[1], NULL, 10);
    u8ChnId = CamOsStrtoul(argv[2], NULL, 10);
    u8DirPath = argv[3];
    bStart = CamOsStrtoul(argv[4], NULL, 10);
    CamOsMutexLock(&device->mtx);
    _mi_vdisp_DebugDumpIn(device, u8DevId, u8ChnId, u8DirPath, bStart);
    CamOsMutexUnlock(&device->mtx);
    return MI_SUCCESS;
}

MI_S32 mi_vdisp_DebugDumpOut(MI_SYS_DEBUG_HANDLE_t handle, MI_U32 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U8 u8DevId;
    MI_U8 u8PortId;
    MI_U8 *u8DirPath;
    MI_BOOL bStart;
    vdisp_device_t *device = &_vdisp_module.dev[0];

    if (argc < 5)
    {
        DBG_ERR(2086, "1.u8DevId 2.PortId 3.DirPath 4.Start/Stop:<1/0>\n");
        return MI_VDISP_ERR_FAIL;
    }
    DBG_WRN(2091, "\n");
    u8DevId = CamOsStrtoul(argv[1], NULL, 10);
    u8PortId = CamOsStrtoul(argv[2], NULL, 10);
    u8DirPath = argv[3];
    bStart = CamOsStrtoul(argv[4], NULL, 10);
    CamOsMutexLock(&device->mtx);
    _mi_vdisp_DebugDumpOut(device, u8DevId, u8PortId, u8DirPath, bStart);
    CamOsMutexUnlock(&device->mtx);
    return MI_SUCCESS;
}

MI_S32 MI_VDISP_IMPL_OpenDevice(MI_VDISP_DEV DevId)
{
    vdisp_device_t *dev;
    mi_sys_ModuleDevInfo_t modinfo;
    int i;
    int ret = MI_SUCCESS;
    mi_sys_ModuleDevProcfsOps_t pstModuleProcfsOps;

    VDISP_FUNC_ENTRY(2123, "Vdisp Open device %d\n", DevId);
    if (DevId < 0 || DevId >= VDISP_DEV_NUM)
    {
        DBG_ERR(2128, "Invalid Device Id\n");
        return MI_VDISP_ERR_INVALID_DEVID;
    }
    CamOsTsemDown(&module_sem);
    if (!_vdisp_module.binited)
    {
        DBG_ERR(2136, "Module not inited\n");
        ret = MI_VDISP_ERR_MOD_NOT_INIT;
        goto up;
    }
    dev = &_vdisp_module.dev[DevId];
    CamOsMutexLock(&dev->mtx);
    if (dev->status != VDISP_DEVICE_UNINIT)
    {
        DBG_ERR(2146, "Device Opened already\n");
        ret = MI_VDISP_ERR_DEV_OPENED;
        goto unlock;
    }
    dev->prev_buf = NULL;
    dev->u64next_stc = 0;
    CamOsAtomicSet(&dev->allocator_cnt, 0);
    for (i = 0; i < VDISP_CHN_NUM; i++)
    {
        dev->inputport[i].inputport.eModId = E_MI_MODULE_ID_VDISP;
        dev->inputport[i].inputport.u32DevId = DevId;
        dev->inputport[i].inputport.u32ChnId = i;
        dev->inputport[i].inputport.u32PortId = 0;
        dev->inputport[i].sub_buf_id = -1;
        dev->inputport[i].u64RecvOk = 0;
    }
    dev->outputport.outputport.eModId = E_MI_MODULE_ID_VDISP;
    dev->outputport.outputport.u32DevId = DevId;
    dev->outputport.outputport.u32ChnId = 0;
    dev->outputport.outputport.u32PortId = 0;
    dev->outputport.u64SendOk = 0;
    if (sba_bufqinit(&dev->bufqueue) < 0)
    {
        DBG_ERR(2179, "sub buf allocator bufq init fail\n");
        ret = MI_VDISP_ERR_FAIL;
        goto unlock;
    }
    memset(&modinfo, 0, sizeof(modinfo));
    modinfo.eModuleId = E_MI_MODULE_ID_VDISP;
    modinfo.u32DevId = DevId;
    modinfo.u32DevChnNum = VDISP_CHN_NUM;
    modinfo.u32DevInputPortNum = 1;
    modinfo.u32DevOutputPortNum = 1;
    modinfo.u32DevPassNum = 1;
    dev->passOps[0].reject_cmdq = 1;
    dev->passOps[0].OnBindInputPortPost = vdisp_OnBindInputPort;
    dev->passOps[0].OnBindOutputPortPost = vdisp_OnBindOutputPort;
    dev->passOps[0].OnUnBindInputPort = vdisp_OnUnBindInputPort;
    dev->passOps[0].OnUnBindOutputPort = vdisp_OnUnBindOutputPort;
    dev->passOps[0].force_accept_multi_inputtsk_count = vdisp_bufq_depth * VDISP_CHN_NUM;
    dev->passOps[0].NeedIndividualWorkThread = vdisp_NeedIndividualWorkThread;
    dev->passOps[0].BarrierAsyncOutputTask = vdisp_BarrierAsyncOutputTask;
    dev->passOps[0].EnqueueAsyncOutputTask = vdisp_EnqueueAsyncOutputTask;
    dev->passOps[0].OnPollingAsyncOutputTaskConfig = vdisp_OnPollingAsyncOutputTaskConfig;
    dev->passOps[0].OnPrepareAsyncOutputTaskMetaInfo = vdisp_OnPrepareAsyncOutputTaskMetaInfo;
    dev->passOps[0].OnOutputPortBufRelease = vdisp_OnOutputPortBufRelease;
    dev->passOps[0].DequeueOutputTask = vdisp_DequeueOutputTask;
    dev->passOps[0].CheckOutputTaskStatus = vdisp_CheckOutputTaskStatus;
    dev->passOps[0].BarrierInputTask = vdisp_BarrierInputTask;
    dev->passOps[0].EnqueueInputTask = vdisp_EnqueueInputTask;
    dev->passOps[0].CheckInputTaskStatus = vdisp_CheckInputTaskStatus;
    dev->passOps[0].OnGetInputPortBindCapability = vdisp_OnGetInputPortBindCapability;
    dev->passOps[0].OnGetOutputPortBindCapability = vdisp_OnGetOutputPortBindCapability;
    dev->passOps[0].OnPreProcessInputTask = vdisp_OnPreProcessInputTask;
    dev->passOps[0].DequeueInputTask = vdisp_DequeueInputTask;
    memcpy(modinfo.astDevPassOps, dev->passOps, sizeof(dev->passOps));
    pstModuleProcfsOps.OnDumpDevAttr = mi_vdisp_OnDumpDevAttr;
    pstModuleProcfsOps.OnDumpChannelAttr = mi_vdisp_OnDumpChannelAttr;
    pstModuleProcfsOps.OnDumpInputPortAttr = mi_vdisp_OnDumpInputPortAttr;
    pstModuleProcfsOps.OnDumpOutPortAttr = mi_vdisp_OnDumpOutPortAttr;
    pstModuleProcfsOps.OnHelp = mi_vdisp_OnHelp;
    dev->devhandle = mi_sys_RegisterDev(&modinfo, dev, &pstModuleProcfsOps, MI_COMMON_RealGetSelfDir(MI_DEVICE_GetSelfDir()));
    if (dev->devhandle == NULL)
    {
        DBG_ERR(2261, "Register Module Device fail\n");
        ret = MI_VDISP_ERR_FAIL;
        goto unlock;
    }
    mi_sys_EnsureOutportBkRefFifoDepth(dev->devhandle, 0, 0, 0, 1);
    mi_sys_RegistCommand("setchnstatus", 2, mi_vdisp_DebugSetChnStatus, dev->devhandle);
    mi_sys_RegistCommand("setchnfreerun", 2, mi_vdisp_DebugSetChnFreeRun, dev->devhandle);
    mi_sys_RegistCommand("setdevpause", 1, mi_vdisp_DebugSetDevPause, dev->devhandle);
    mi_sys_RegistCommand("dump_in", 4, mi_vdisp_DebugDumpIn, dev->devhandle);
    mi_sys_RegistCommand("dump_out", 4, mi_vdisp_DebugDumpOut, dev->devhandle);
    if (_vdisp_init_inputports_allocator(dev) < 0)
    {
        DBG_ERR(2277, "Set inputport allocator fail\n");
        ret = MI_VDISP_ERR_FAIL;
        goto unregister;
    }
    /* the timer uses the handle */
    CamOsTimerInit(&timer[DevId].timer);
    timer[DevId].devId = DevId;
    CamOsTimerAdd(&timer[DevId].timer, VDISP_TIMER_MS, &timer[DevId].devId, timer_function);
    dev->status = VDISP_DEVICE_INIT;
    __module_get(THIS_MODULE);
    CamOsMutexUnlock(&dev->mtx);
    goto up;

unregister:
    mi_sys_UnRegisterDev(dev->devhandle);
unlock:
    CamOsMutexUnlock(&dev->mtx);
up:
    CamOsTsemUp(&module_sem);
    return ret;
}

MI_S32 MI_VDISP_IMPL_CloseDevice(MI_VDISP_DEV DevId)
{
    vdisp_device_t *dev;
    vdisp_inputport_t *inputport;
    vdisp_device_status_e oldstatus;
    int ret = -1;
    int i;

    DBG_INFO(2302, "Vdisp Close device %d\n", DevId);
    if (DevId < 0 || DevId >= VDISP_DEV_NUM)
    {
        DBG_ERR(2307, "Invalid DevId=%d\n", DevId);
        return MI_VDISP_ERR_INVALID_DEVID;
    }
    CamOsTsemDown(&module_sem);
    if (!_vdisp_module.binited)
    {
        DBG_ERR(2314, "Module not init\n");
        ret = MI_VDISP_ERR_MOD_NOT_INIT;
        goto up;
    }
    dev = &_vdisp_module.dev[DevId];
    if (dev->status != VDISP_DEVICE_UNINIT)
    {
        CamOsTsemUp(&module_sem);
        MI_VDISP_IMPL_StopDev(DevId);
        CamOsTsemDown(&module_sem);
    }
    else
    {
        DBG_INFO(2328, "Device already stopped\n");
        goto up;
    }
    CamOsMutexLock(&dev->mtx);
    if (dev->status != VDISP_DEVICE_INIT && dev->status != VDISP_DEVICE_STOP)
    {
        DBG_ERR(2336, "Device not stopped: %d\n", dev->status);
        ret = MI_VDISP_ERR_DEV_NOT_STOP;
        goto unlock;
    }
    for (i = 0; i < VDISP_CHN_NUM; i++)
    {
        inputport = &dev->inputport[i];
        if (inputport->status == VDISP_INPUTPORT_ENABLED)
        {
            DBG_ERR(2347, "Inputport %d is still enabled\n", i);
            ret = MI_VDISP_ERR_PORT_NOT_DISABLE;
            goto unlock;
        }
        if (inputport->bbind)
        {
            DBG_ERR(2354, "Inputport %d is still bound\n", i);
            ret = MI_VDISP_ERR_PORT_NOT_UNBIND;
            goto unlock;
        }
    }
    MI_SYS_BUG_ON(2371, dev->devhandle == NULL);
    oldstatus = dev->status;
    dev->status = VDISP_DEVICE_CLOSING;
    CamOsMutexUnlock(&dev->mtx);
    ret = vdisp_close(DevId, oldstatus);
    goto up;
unlock:
    CamOsMutexUnlock(&dev->mtx);
up:
    CamOsTsemUp(&module_sem);
    return ret;
}

MI_S32 MI_VDISP_IMPL_SetOutputPortAttr(MI_VDISP_DEV DevId, MI_VDISP_PORT PortId, MI_VDISP_OutputPortAttr_t *pstOutputPortAttr)
{
    vdisp_device_t *dev;
    int ret = MI_SUCCESS;
    int i;

    DBG_INFO(2411, "Vdisp Set Outputport: dev=%d, PortId=%d, (cl=%08x, fmt=%d, pts=%lld, fr=%d, w=%d, h=%d)\n", DevId, PortId,
             pstOutputPortAttr->u32BgColor, pstOutputPortAttr->ePixelFormat, pstOutputPortAttr->u64pts,
             pstOutputPortAttr->u32FrmRate, pstOutputPortAttr->u32Width, pstOutputPortAttr->u32Height);
    if (DevId < 0 || DevId >= VDISP_DEV_NUM)
    {
        DBG_ERR(2424, "Invalid DevId=%d\n", DevId);
        return MI_VDISP_ERR_INVALID_DEVID;
    }
    if (PortId != 0)
    {
        DBG_ERR(2430, "Invalid PortId=%d\n", PortId);
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    }
    CamOsTsemDown(&module_sem);
    if (!_vdisp_module.binited)
    {
        DBG_ERR(2438, "Module not inited\n");
        ret = MI_VDISP_ERR_MOD_NOT_INIT;
        goto up;
    }
    dev = &_vdisp_module.dev[DevId];
    CamOsMutexLock(&dev->mtx);
    if (!VDISP_IS_OPEN(dev))
    {
        DBG_ERR(2448, "device %d not open\n", DevId);
        ret = MI_VDISP_ERR_DEV_NOT_OPEN;
        goto unlock;
    }
    for (i = 0; i < VDISP_OVERLAY_CHN_START; i++)
    {
        if (dev->inputport[i].status == VDISP_INPUTPORT_ENABLED)
        {
            if (!vdisp_check_inout_compatible(&dev->inputport[i].attr, pstOutputPortAttr))
            {
                DBG_ERR(2460, "Attr not compatible with inputport %d\n", i);
                ret = MI_VDISP_ERR_ILLEGAL_PARAM;
                goto unlock;
            }
        }
    }
    if (!MI_VDISP_IMPL_IsSupPixelFmt(pstOutputPortAttr->ePixelFormat))
    {
        DBG_ERR(2468, "Not supported pixel format\n");
        ret = MI_VDISP_ERR_NOT_SUPPORT;
        goto unlock;
    }
    if (pstOutputPortAttr->u32Width & 1)
    {
        DBG_ERR(2475, "Output width is not 2 aligment\n");
        ret = MI_VDISP_ERR_ILLEGAL_PARAM;
        goto unlock;
    }
    if (pstOutputPortAttr->ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420 && (pstOutputPortAttr->u32Height & 1))
    {
        DBG_ERR(2483, "Output height is not 2 aligment\n");
        ret = MI_VDISP_ERR_ILLEGAL_PARAM;
        goto unlock;
    }
    mi_sys_EnsureOutportBkRefFifoDepth(dev->devhandle, 0, 0, 0, 1);
    dev->outputport.attr = *pstOutputPortAttr;
    dev->outputport.attr.u32FrmRate = 0;
    dev->outputport.interval = pstOutputPortAttr->u32FrmRate ? 1000000 / pstOutputPortAttr->u32FrmRate : VDISP_DEFAULT_INTERVAL_US;
    dev->outputport.binited = 1;
    if (dev->outputport.record.bRecord && dev->outputport.record.fd == NULL)
        _mi_vdisp_DebugDumpOut(dev, DevId, PortId, dev->outputport.record.dump_dir, TRUE);
unlock:
    CamOsMutexUnlock(&dev->mtx);
up:
    CamOsTsemUp(&module_sem);
    return ret;
}

MI_S32 MI_VDISP_IMPL_GetOutputPortAttr(MI_VDISP_DEV DevId, MI_VDISP_PORT PortId, MI_VDISP_OutputPortAttr_t *pstOutputPortAttr)
{
    vdisp_device_t *dev;
    int ret = MI_SUCCESS;

    DBG_INFO(2519, "Vdisp Get Outputport: dev=%d, port=%d\n", DevId, PortId);
    if (DevId < 0 || DevId >= VDISP_DEV_NUM)
    {
        DBG_ERR(2525, "Invalid DevId=%d\n", DevId);
        return MI_VDISP_ERR_INVALID_DEVID;
    }
    if (PortId != 0)
    {
        DBG_ERR(2531, "Invalid PortId=%d\n", PortId);
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    }
    CamOsTsemDown(&module_sem);
    if (!_vdisp_module.binited)
    {
        DBG_ERR(2539, "Module not inited\n");
        ret = MI_VDISP_ERR_MOD_NOT_INIT;
        goto up;
    }
    dev = &_vdisp_module.dev[DevId];
    CamOsMutexLock(&dev->mtx);
    if (!dev->outputport.binited)
    {
        DBG_ERR(2549, "Output port not inited\n");
        ret = MI_VDISP_ERR_NOT_CONFIG;
        goto unlock;
    }
    *pstOutputPortAttr = dev->outputport.attr;
unlock:
    CamOsMutexUnlock(&dev->mtx);
up:
    CamOsTsemUp(&module_sem);
    return ret;
}

MI_S32 MI_VDISP_IMPL_SetInputChannelAttr(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId, MI_VDISP_InputChnAttr_t *pstInputChnAttr)
{
    vdisp_device_t *dev;
    int ret = MI_SUCCESS;
    vdisp_inputport_t *inputport;

    DBG_INFO(2571, "Vdisp Set Inputport: dev=%d, ChnId=%d, (x=%d, y=%d, w=%d, h=%d, frn=%d)\n", DevId, ChnId,
             pstInputChnAttr->u32OutX, pstInputChnAttr->u32OutY, pstInputChnAttr->u32OutWidth, pstInputChnAttr->u32OutHeight,
             pstInputChnAttr->s32IsFreeRun);
    if (DevId < 0 || DevId >= VDISP_DEV_NUM)
    {
        DBG_ERR(2583, "Invalid DevId=%d\n", DevId);
        return MI_VDISP_ERR_INVALID_DEVID;
    }
    if (ChnId < 0 || ChnId >= VDISP_CHN_NUM)
    {
        DBG_ERR(2589, "Invalid ChnId=%d\n", ChnId);
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    }
    CamOsTsemDown(&module_sem);
    if (!_vdisp_module.binited)
    {
        DBG_ERR(2597, "Module not inited\n");
        ret = MI_VDISP_ERR_MOD_NOT_INIT;
        goto up;
    }
    dev = &_vdisp_module.dev[DevId];
    inputport = &dev->inputport[ChnId];
    CamOsMutexLock(&dev->mtx);
    if (dev->status == VDISP_DEVICE_UNINIT)
    {
        DBG_ERR(2608, "device %d not open\n", DevId);
        ret = MI_VDISP_ERR_DEV_NOT_OPEN;
        goto unlock;
    }
    if (dev->outputport.binited)
    {
        if (!vdisp_check_inout_compatible(pstInputChnAttr, &dev->outputport.attr))
        {
            DBG_ERR(2617, "Attr not compatible with outputport:[%d, %d,%d,%d],[%d,%d]\n", pstInputChnAttr->u32OutX,
                    pstInputChnAttr->u32OutY, pstInputChnAttr->u32OutWidth, pstInputChnAttr->u32OutHeight,
                    dev->outputport.attr.u32Width, dev->outputport.attr.u32Height);
            ret = MI_VDISP_ERR_ILLEGAL_PARAM;
            goto unlock;
        }
    }
    if (!VDISP_IS_OVERLAY_CHN(ChnId))
    {
        if (!vdisp_check_inputportattr(dev, ChnId, pstInputChnAttr))
        {
            DBG_ERR(2631, "Attr illegal :[%d, %d,%d,%d]\n", pstInputChnAttr->u32OutX, pstInputChnAttr->u32OutY,
                    pstInputChnAttr->u32OutWidth, pstInputChnAttr->u32OutHeight);
            ret = MI_VDISP_ERR_ILLEGAL_PARAM;
            goto unlock;
        }
    }
    if ((pstInputChnAttr->u32OutX & 1) || (pstInputChnAttr->u32OutWidth & 1))
    {
        DBG_ERR(2642, "Output x or w not 2 alignment:x=%d, w=%d\n", pstInputChnAttr->u32OutX, pstInputChnAttr->u32OutWidth);
        ret = MI_VDISP_ERR_ILLEGAL_PARAM;
        goto unlock;
    }
    if (dev->outputport.attr.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420
        && ((pstInputChnAttr->u32OutHeight & 1) || (pstInputChnAttr->u32OutY & 1)))
    {
        DBG_ERR(2653, "Output y or h not 2 alignment:y=%d, h=%d\n", pstInputChnAttr->u32OutY, pstInputChnAttr->u32OutHeight);
        ret = MI_VDISP_ERR_ILLEGAL_PARAM;
        goto unlock;
    }
    inputport->attr = *pstInputChnAttr;
    if (!VDISP_IS_OVERLAY_CHN(ChnId))
    {
        inputport->sub_buf_id = sba_registersubbuf(&dev->bufqueue, inputport->attr.u32OutX, inputport->attr.u32OutY,
                                                   inputport->attr.u32OutWidth, inputport->attr.u32OutHeight,
                                                   inputport->sub_buf_id, inputport);
        DBG_INFO(2669, "register sub buf: %d\n", inputport->sub_buf_id);
        if (inputport->sub_buf_id < 0)
        {
            DBG_ERR(2674, "register sub buf fail\n");
            ret = MI_VDISP_ERR_FAIL;
            goto unlock;
        }
        inputport->sync_buf_id = sba_getnextbufid(&dev->bufqueue, inputport->sub_buf_id);
    }
    if (inputport->status == VDISP_INPUTPORT_UNINIT)
        inputport->status = VDISP_INPUTPORT_INIT;
unlock:
    CamOsMutexUnlock(&dev->mtx);
up:
    CamOsTsemUp(&module_sem);
    return ret;
}

MI_S32 MI_VDISP_IMPL_GetInputChannelAttr(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId, MI_VDISP_InputChnAttr_t *pstInputChnAttr)
{
    vdisp_device_t *dev;
    int ret = MI_SUCCESS;

    DBG_INFO(2701, "Vdisp Get Inputport: dev=%d, ChnId=%d\n", DevId, ChnId);
    if (DevId < 0 || DevId >= VDISP_DEV_NUM)
    {
        DBG_ERR(2707, "Invalid DevId=%d\n", DevId);
        return MI_VDISP_ERR_INVALID_DEVID;
    }
    if (ChnId < 0 || ChnId >= VDISP_CHN_NUM)
    {
        DBG_ERR(2713, "Invalid ChnId=%d\n", ChnId);
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    }
    CamOsTsemDown(&module_sem);
    if (!_vdisp_module.binited)
    {
        DBG_ERR(2721, "Module not inited\n");
        ret = MI_VDISP_ERR_MOD_NOT_INIT;
        goto up;
    }
    dev = &_vdisp_module.dev[DevId];
    CamOsMutexLock(&dev->mtx);
    if (dev->inputport[ChnId].status == VDISP_INPUTPORT_UNINIT)
    {
        DBG_ERR(2731, "Input port not inited\n");
        ret = MI_VDISP_ERR_NOT_CONFIG;
        goto unlock;
    }
    *pstInputChnAttr = dev->inputport[ChnId].attr;
unlock:
    CamOsMutexUnlock(&dev->mtx);
up:
    CamOsTsemUp(&module_sem);
    return ret;
}

MI_S32 MI_VDISP_IMPL_EnableInputChannel(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId)
{
    vdisp_device_t *dev;
    int ret = MI_SUCCESS;

    DBG_INFO(2751, "Vdisp Enable Inputport: dev=%d, ChnId=%d\n", DevId, ChnId);
    if (DevId < 0 || DevId >= VDISP_DEV_NUM)
    {
        DBG_ERR(2757, "Invalid DevId=%d\n", DevId);
        return MI_VDISP_ERR_INVALID_DEVID;
    }
    if (ChnId < 0 || ChnId >= VDISP_CHN_NUM)
    {
        DBG_ERR(2763, "Invalid ChnId=%d\n", ChnId);
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    }
    CamOsTsemDown(&module_sem);
    if (!_vdisp_module.binited)
    {
        DBG_ERR(2771, "Module not inited\n");
        ret = MI_VDISP_ERR_MOD_NOT_INIT;
        goto up;
    }
    dev = &_vdisp_module.dev[DevId];
    CamOsMutexLock(&dev->mtx);
    if (dev->inputport[ChnId].status == VDISP_INPUTPORT_UNINIT)
    {
        DBG_ERR(2781, "Input chn not inited\n");
        ret = MI_VDISP_ERR_NOT_CONFIG;
        goto unlock;
    }
    if (dev->outputport.binited)
    {
        if (!vdisp_check_inout_compatible(&dev->inputport[ChnId].attr, &dev->outputport.attr))
        {
            DBG_ERR(2790, "Input chn attr not compatible with output port\n");
            ret = MI_VDISP_ERR_ILLEGAL_PARAM;
            goto unlock;
        }
    }
    if (!VDISP_IS_OVERLAY_CHN(ChnId))
    {
        if (!vdisp_check_inputportattr(dev, ChnId, &dev->inputport[ChnId].attr))
        {
            DBG_ERR(2800, "Attr illegal :[%d, %d,%d,%d]\n", dev->inputport[ChnId].attr.u32OutX, dev->inputport[ChnId].attr.u32OutY,
                    dev->inputport[ChnId].attr.u32OutWidth, dev->inputport[ChnId].attr.u32OutHeight);
            ret = MI_VDISP_ERR_ILLEGAL_PARAM;
            goto unlock;
        }
    }
    DBG_INFO(2810, "enable sub buf: %d\n", dev->inputport[ChnId].sub_buf_id);
    if (dev->inputport[ChnId].sub_buf_id >= 0)
        sba_enable(&dev->bufqueue, dev->inputport[ChnId].sub_buf_id, 1);
    mi_sys_EnableChannel(dev->devhandle, ChnId);
    mi_sys_EnableInputPort(dev->devhandle, ChnId, 0, 0);
    if (dev->inputport[ChnId].status != VDISP_INPUTPORT_ENABLED)
    {
        if (VDISP_IS_OVERLAY_CHN(ChnId))
            _vdisp_enable_overlay(dev, &dev->inputport[ChnId]);
        else
            dev->enabledChnMap |= 1 << ChnId;
        dev->inputport[ChnId].status = VDISP_INPUTPORT_ENABLED;
    }
    if (dev->inputport[ChnId].record.bRecord && dev->inputport[ChnId].record.fd == NULL)
        _mi_vdisp_DebugDumpIn(dev, DevId, ChnId, dev->inputport[ChnId].record.dump_dir, TRUE);
unlock:
    CamOsMutexUnlock(&dev->mtx);
up:
    CamOsTsemUp(&module_sem);
    return ret;
}

MI_S32 MI_VDISP_IMPL_DisableInputChannel(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId)
{
    vdisp_device_t *dev;
    int ret = MI_SUCCESS;

    DBG_INFO(2862, "Vdisp Disable Inputchn: dev=%d, chn=%d\n", DevId, ChnId);
    if (DevId < 0 || DevId >= VDISP_DEV_NUM)
    {
        DBG_ERR(2868, "Invalid DevId=%d\n", DevId);
        return MI_VDISP_ERR_INVALID_DEVID;
    }
    if (ChnId < 0 || ChnId >= VDISP_CHN_NUM)
    {
        DBG_ERR(2874, "Invalid ChnId=%d\n", ChnId);
        return MI_VDISP_ERR_ILLEGAL_PARAM;
    }
    CamOsTsemDown(&module_sem);
    if (!_vdisp_module.binited)
    {
        DBG_ERR(2882, "Module not inited\n");
        ret = MI_VDISP_ERR_MOD_NOT_INIT;
        goto up;
    }
    dev = &_vdisp_module.dev[DevId];
    CamOsMutexLock(&dev->mtx);
    if (dev->inputport[ChnId].status == VDISP_INPUTPORT_UNINIT)
    {
        DBG_ERR(2892, "Input chn not inited\n");
        ret = MI_VDISP_ERR_NOT_CONFIG;
        goto unlock;
    }
    mi_sys_DisableChannel(dev->devhandle, ChnId);
    mi_sys_DisableInputPort(dev->devhandle, ChnId, 0, 0);
    if (dev->inputport[ChnId].sub_buf_id >= 0)
        sba_enable(&dev->bufqueue, dev->inputport[ChnId].sub_buf_id, 0);
    if (dev->inputport[ChnId].status == VDISP_INPUTPORT_ENABLED)
    {
        if (VDISP_IS_OVERLAY_CHN(ChnId))
            _vdisp_disable_overlay(dev, &dev->inputport[ChnId]);
        dev->inputport[ChnId].status = VDISP_INPUTPORT_DISABLED;
        dev->enabledChnMap &= ~(1 << ChnId);
    }
    if (dev->inputport[ChnId].record.bRecord)
    {
        if (dev->inputport[ChnId].record.fd)
        {
            CamFsClose(dev->inputport[ChnId].record.fd);
            mi_sys_UnVmap(dev->inputport[ChnId].record.vaddr_cache);
            mi_sys_MMA_Free(dev->inputport[ChnId].record.phddr_cache);
            dev->inputport[ChnId].record.fd = NULL;
        }
        dev->inputport[ChnId].record.vaddr_cache = NULL;
        dev->inputport[ChnId].record.phddr_cache = 0;
    }
unlock:
    CamOsMutexUnlock(&dev->mtx);
up:
    CamOsTsemUp(&module_sem);
    return ret;
}

MI_S32 MI_VDISP_IMPL_StartDev(MI_VDISP_DEV DevId)
{
    vdisp_device_t *dev;
    int ret = MI_SUCCESS;
    int i;

    VDISP_FUNC_ENTRY(2947, "Vdisp Start device %d\n", DevId);
    if (DevId < 0 || DevId >= VDISP_DEV_NUM)
    {
        DBG_ERR(2952, "Invalid DevId=%d\n", DevId);
        return MI_VDISP_ERR_INVALID_DEVID;
    }
    CamOsTsemDown(&module_sem);
    if (!_vdisp_module.binited)
    {
        DBG_ERR(2960, "Module not inited\n");
        ret = MI_VDISP_ERR_MOD_NOT_INIT;
        goto up;
    }
    dev = &_vdisp_module.dev[DevId];
    CamOsMutexLock(&dev->mtx);
    if (!VDISP_IS_OPEN(dev) || !dev->outputport.binited)
    {
        DBG_ERR(2970, "Device not open or Outputport not inited\n");
        ret = MI_VDISP_ERR_NOT_CONFIG;
        goto unlock;
    }
    if (dev->status != VDISP_DEVICE_START)
    {
        sba_enable(&dev->bufqueue, -1, 1);
        dev->status = VDISP_DEVICE_START;
    }
    for (i = 0; i < VDISP_CHN_NUM; i++)
    {
        if (dev->inputport[i].status == VDISP_INPUTPORT_ENABLED)
            mi_sys_EnableChannel(dev->devhandle, i);
    }
    mi_sys_EnableChannel(dev->devhandle, 0);
    mi_sys_EnableOutputPort(dev->devhandle, 0, 0, 0);
    dev->u64next_stc = vdisp_get_cur_stc();
unlock:
    CamOsMutexUnlock(&dev->mtx);
up:
    CamOsTsemUp(&module_sem);
    return ret;
}

MI_S32 MI_VDISP_IMPL_StopDev(MI_VDISP_DEV DevId)
{
    vdisp_device_t *dev;
    int ret = -1;
    int i;

    VDISP_FUNC_ENTRY(3007, "Vdisp Stop device %d\n", DevId);
    if (DevId < 0 || DevId >= VDISP_DEV_NUM)
    {
        DBG_ERR(3012, "Invalid DevId=%d\n", DevId);
        return MI_VDISP_ERR_INVALID_DEVID;
    }
    CamOsTsemDown(&module_sem);
    if (!_vdisp_module.binited)
    {
        DBG_ERR(3020, "Module not inited\n");
        ret = MI_VDISP_ERR_MOD_NOT_INIT;
        goto up;
    }
    dev = &_vdisp_module.dev[DevId];
    CamOsMutexLock(&dev->mtx);
    if (!VDISP_IS_OPEN(dev))
    {
        DBG_ERR(3030, "Device not open\n");
        ret = MI_VDISP_ERR_DEV_NOT_OPEN;
        goto unlock;
    }
    if (dev->status == VDISP_DEVICE_STOP)
    {
        ret = MI_SUCCESS;
        goto unlock;
    }
    for (i = 0; i < VDISP_CHN_NUM; i++)
    {
        if (dev->inputport[i].status == VDISP_INPUTPORT_ENABLED)
            mi_sys_DisableChannel(dev->devhandle, i);
    }
    mi_sys_DisableChannel(dev->devhandle, 0);
    if (dev->status == VDISP_DEVICE_START)
    {
        sba_enable(&dev->bufqueue, -1, 0);
        if (dev->outputport.record.bRecord)
        {
            if (dev->outputport.record.fd)
            {
                CamFsClose(dev->outputport.record.fd);
                mi_sys_UnVmap(dev->outputport.record.vaddr_cache);
                mi_sys_MMA_Free(dev->outputport.record.phddr_cache);
                dev->outputport.record.fd = NULL;
            }
            dev->outputport.record.vaddr_cache = NULL;
            dev->outputport.record.phddr_cache = 0;
        }
        dev->status = VDISP_DEVICE_STOP;
    }
    mi_sys_DisableOutputPort(dev->devhandle, 0, 0, 0);
    timer_cleanup(DevId);
    CamOsMutexUnlock(&dev->mtx);
    ret = MI_SUCCESS;
    goto up;
unlock:
    CamOsMutexUnlock(&dev->mtx);
up:
    CamOsTsemUp(&module_sem);
    return ret;
}
