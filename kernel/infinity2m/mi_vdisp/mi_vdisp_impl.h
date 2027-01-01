#ifndef _MI_VDISP_IMPL_H_
#define _MI_VDISP_IMPL_H_

#include <linux/types.h>
#include <linux/fs.h>
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_vdisp_sys.h"
#include "mi_vdisp_datatype.h"
#include "mi_sys_debug.h"
#include "region_substract.h"
#include "sub_buf_allocator.h"

typedef enum
{
    VDISP_INPUTPORT_UNINIT = 0,
    VDISP_INPUTPORT_INIT = 1,
    VDISP_INPUTPORT_ENABLED = 2,
    VDISP_INPUTPORT_DISABLED = 3,
} vdisp_inputport_status_e;

typedef enum
{
    VDISP_DEVICE_UNINIT = 0,
    VDISP_DEVICE_INIT = 1,
    VDISP_DEVICE_START = 2,
    VDISP_DEVICE_STOP = 3,
    VDISP_DEVICE_CLOSING = 4,
} vdisp_device_status_e;

typedef struct
{
    MI_BOOL bRecord;
    struct file *fd;
    MI_PHY phddr_cache;
    void *vaddr_cache;
    MI_U8 dump_dir[128];
    MI_U16 w;
    MI_U16 h;
} vdisp_record_meta_t;

typedef struct
{
    MI_VDISP_InputChnAttr_t attr;
    vdisp_inputport_status_e status;
    MI_SYS_ChnPort_t inputport;
    int bbind;
    int sub_buf_id;
    mi_sys_BindChnPort_t bindport;
    long unsigned int sync_buf_id;
    MI_U64 u64RecvOk;
    vdisp_record_meta_t record;
} vdisp_inputport_t;

typedef struct
{
    struct CamOsListHead_t stBufInfoList;
    MI_SYS_BufInfo_t *overlaybufinfo;
    MI_BOOL done;
} vdisp_overlay_bufinfo_t;

typedef struct
{
    vdisp_inputport_t *overlayinputport;
    struct CamOsListHead_t stBufInfoList;
    atomic_t overlayBufCnt;
} vdisp_overlayinfo_t;

typedef struct
{
    int binited;
    MI_VDISP_OutputPortAttr_t attr;
    MI_SYS_ChnPort_t outputport;
    int bbind;
    mi_sys_BindChnPort_t bindport;
    MI_U64 interval;
    MI_U64 u64SendOk;
    vdisp_record_meta_t record;
} vdisp_outputport_t;

typedef struct
{
    mi_sys_DevPassOpsInfo_t passOps[1];
    vdisp_inputport_t inputport[20];
    vdisp_outputport_t outputport;
    sba_buf_queue_t bufqueue;
    sba_bufhead_t *prev_buf;
    vdisp_overlayinfo_t overlayinfo[4];
    vdisp_device_status_e status;
    MI_SYS_DRV_HANDLE devhandle;
    atomic_t allocator_cnt;
    atomic_t peer_cnt; /* pictures that the modules in front of us write to */
    MI_U64 u64next_stc;
    CLIPRGN dirtyRGN;
    CamOsMutex_t mtx;
} vdisp_device_t;

typedef struct
{
    int binited;
    vdisp_device_t dev[4];
} vdisp_module_t;

typedef struct
{
    void *src_vaddr;
    phys_addr_t src_paddr;
    MI_U32 src_stride;
    void *dst_vaddr;
    phys_addr_t dst_paddr;
    MI_U32 dst_stride;
    MI_U32 width;
    MI_U32 height;
} vdisp_copyinfo_plane_t;

typedef struct
{
    int plane_num;
    vdisp_copyinfo_plane_t plane[3];
} vdisp_copyinfo_t;

vdisp_device_t *MI_VDISP_IMPL_GetDevice(MI_VDISP_DEV DevId);

static inline int MI_VDISP_IMPL_GetBufPlaneNum(MI_SYS_PixelFormat_e ePixelFmt)
{
    switch (ePixelFmt)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
            return 1;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            return 2;
        default:
            MI_SYS_BUG_ON(180, 1);
            return 0;
    }
}

static inline int MI_VDISP_IMPL_IsSupPixelFmt(MI_SYS_PixelFormat_e ePixelFormat)
{
    return ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV || ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
}

static inline int MI_VDISP_IMPL_IsSupBufInfo(MI_SYS_BufInfo_t *bufinfo)
{
    return bufinfo->eBufType == E_MI_SYS_BUFDATA_FRAME && MI_VDISP_IMPL_IsSupPixelFmt(bufinfo->stFrameData.ePixelFormat);
}

static inline unsigned long MI_VDISP_IMPL_GetBufsizeFromBufinfo(MI_SYS_BufInfo_t *bufinfo)
{
    if (bufinfo->stFrameData.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV422_YUYV)
        return bufinfo->stFrameData.u16Height * bufinfo->stFrameData.u32Stride[0];
    if (bufinfo->stFrameData.ePixelFormat == E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420)
        return bufinfo->stFrameData.u16Height * bufinfo->stFrameData.u32Stride[0] * 3 / 2;
    return 0;
}

void MI_VDISP_IMPL_InitBufInfoFromSubBuf(MI_SYS_BufInfo_t *bufinfo, sba_subbufhead_t *subbufhd, MI_U64 u64TargetPts);

void MI_VDISP_IMPL_InitBufHeadFromBufInfo(sba_bufhead_t *bufhd, MI_SYS_BufInfo_t *bufinfo, uint64_t u64pts, uint32_t pts_tolerance);

MI_SYS_BufInfo_t *MI_VDISP_IMPL_GetBufInfoFromBufhead(sba_bufhead_t *bufhd);

MI_S32 MI_VDISP_IMPL_Init(void);

MI_S32 MI_VDISP_IMPL_Exit(void);

void MI_VDISP_IMPL_Abandon(void);

MI_S32 MI_VDISP_IMPL_OpenDevice(MI_VDISP_DEV DevId);

MI_S32 MI_VDISP_IMPL_CloseDevice(MI_VDISP_DEV DevId);

MI_S32 MI_VDISP_IMPL_SetOutputPortAttr(MI_VDISP_DEV DevId, MI_VDISP_PORT PortId, MI_VDISP_OutputPortAttr_t *pstOutputPortAttr);

MI_S32 MI_VDISP_IMPL_GetOutputPortAttr(MI_VDISP_DEV DevId, MI_VDISP_PORT PortId, MI_VDISP_OutputPortAttr_t *pstOutputPortAttr);

MI_S32 MI_VDISP_IMPL_SetInputChannelAttr(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId, MI_VDISP_InputChnAttr_t *pstInputChnAttr);

MI_S32 MI_VDISP_IMPL_GetInputChannelAttr(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId, MI_VDISP_InputChnAttr_t *pstInputChnAttr);

MI_S32 MI_VDISP_IMPL_EnableInputChannel(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId);

MI_S32 MI_VDISP_IMPL_DisableInputChannel(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId);

MI_S32 MI_VDISP_IMPL_StartDev(MI_VDISP_DEV DevId);

MI_S32 MI_VDISP_IMPL_StopDev(MI_VDISP_DEV DevId);

#endif
