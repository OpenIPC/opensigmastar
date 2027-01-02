#ifndef _IMPL_VDISP_MI_VDISP_IMPL_H_
#define _IMPL_VDISP_MI_VDISP_IMPL_H_

#include <linux/types.h>
#include "common/mi_common_rgnsub.h"
#include "sys/mi_sys_internal.h"
#include "sys/mi_sys_internal_rel.h"
#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_vdisp_datatype.h"
#include "sub_buf_allocator.h"

struct CamOsListHead_t;
struct MI_VDISP_IMPL_DevRes_s;
struct MI_VDISP_IMPL_InputChnRes_s;

typedef enum
{
    E_VDISP_INPUTPORT_UNINIT = 0,
    E_VDISP_INPUTPORT_INIT = 1,
    E_VDISP_INPUTPORT_ENABLED = 2,
    E_VDISP_INPUTPORT_DISABLED = 3,
    E_VDISP_INPUTPORT_PAUSED = 4,
} vdisp_inputport_status_e;

typedef enum
{
    E_VDISP_DEVICE_UNINIT = 0,
    E_VDISP_DEVICE_INIT = 1,
    E_VDISP_DEVICE_START = 2,
    E_VDISP_DEVICE_STOP = 3,
    E_VDISP_DEVICE_CLOSING = 4,
} vdisp_device_status_e;

typedef struct
{
    MI_BOOL bRecord;
    CamFsFd fd;
    MI_PHY phddr_cache;
    void *vaddr_cache;
    MI_U8 dump_dir[128];
    MI_U16 w;
    MI_U16 h;
} vdisp_record_meta_t;

typedef struct
{
    struct CamOsListHead_t stBufInfoList;
    MI_SYS_BufInfo_t *overlaybufinfo;
    MI_BOOL done;
} vdisp_overlay_bufinfo_t;

typedef struct
{
    struct MI_VDISP_IMPL_InputChnRes_s *overlayinputport;
    struct CamOsListHead_t stBufInfoList;
    CamOsAtomic_t overlayBufCnt;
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

struct MI_VDISP_IMPL_Rect_s
{
    MI_U32 x1;
    MI_U32 y1;
    MI_U32 x2;
    MI_U32 y2;
    struct CamOsListHead_t node;
};

typedef struct MI_VDISP_IMPL_Rect_s MI_VDISP_IMPL_Rect_t;

struct MI_VDISP_IMPL_InputChnRes_s
{
    MI_VDISP_InputChnAttr_t pstInputChnAttr;
    vdisp_inputport_status_e eChnStatus;
    MI_SYS_ChnPort_t inputport;
    int bbind;
    int sub_buf_id;
    mi_sys_BindChnPort_t bindport;
    long unsigned int sync_buf_id;
    MI_U64 u64RecvOk;
    vdisp_record_meta_t record;
    MI_BOOL bDrop;
    MI_BOOL bPause;
    MI_U16 u16ChnId;
    struct CamOsListHead_t stBufInfoList;
    struct CamOsListHead_t rectListHead;
    struct CamOsListHead_t node;
    struct CamOsListHead_t tempNode;
    MI_VDISP_IMPL_Rect_t stOrginalRect;
    CamOsMutex_t mtx;
    MI_BOOL bInit;
    struct MI_VDISP_IMPL_DevRes_s *pstDevRes;
    MI_U32 frameInterval;
};

typedef struct MI_VDISP_IMPL_InputChnRes_s MI_VDISP_IMPL_InputChnRes_t;

struct MI_VDISP_IMPL_DevRes_s
{
    mi_sys_DevPassOpsInfo_t passOps[1];
    MI_VDISP_IMPL_InputChnRes_t astInputChnRes[65];
    vdisp_outputport_t outputport;
    sba_buf_queue_t bufqueue;
    sba_bufhead_t *prev_buf;
    MI_SYS_FrameData_t prev_FrameData;
    vdisp_overlayinfo_t overlayinfo[48];
    vdisp_device_status_e eDevStatus;
    MI_SYS_DRV_HANDLE devhandle;
    CamOsAtomic_t allocator_cnt;
    MI_U64 u64next_stc;
    CLIPRGN dirtyRGN;
    CamOsMutex_t mtx;
    MI_U64 enabledChnMap;
    MI_U64 prev_buf_map;
    struct CamOsListHead_t chnListHead;
};

typedef struct MI_VDISP_IMPL_DevRes_s MI_VDISP_IMPL_DevRes_t;

typedef struct
{
    int binited;
    CamOsMemCache_t stRectCache;
    MI_VDISP_IMPL_DevRes_t dev[4];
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

struct MI_VDISP_IMPL_ProcfsOps_s
{
    void (*SUB_BUF_ALLOCATOR_DumpbufQ)(sba_buf_queue_t *, MI_U64 *, MI_U64 *, int *, int *, int *);
    MI_S32 (*MI_VDISP_IMPL_EnableInputChannel)(MI_VDISP_DEV, MI_VDISP_CHN);
    MI_S32 (*MI_VDISP_IMPL_DisableInputChannel)(MI_VDISP_DEV, MI_VDISP_CHN);
    MI_S32 (*MI_VDISP_IMPL_GetInputChannelAttr)(MI_VDISP_DEV, MI_VDISP_CHN, MI_VDISP_InputChnAttr_t *);
    MI_S32 (*MI_VDISP_IMPL_SetInputChannelAttr)(MI_VDISP_DEV, MI_VDISP_CHN, MI_VDISP_InputChnAttr_t *);
    MI_S32 (*MI_VDISP_IMPL_StartDev)(MI_VDISP_DEV);
    MI_S32 (*MI_VDISP_IMPL_StopDev)(MI_VDISP_DEV);
};

typedef struct MI_VDISP_IMPL_ProcfsOps_s MI_VDISP_IMPL_ProcfsOps_t;

struct MI_VDISP_IMPL_ModDbgParams_s
{
    vdisp_module_t *pstVdispModRes;
    MI_VDISP_IMPL_ProcfsOps_t *pstVdispProcfsOps;
};

typedef struct MI_VDISP_IMPL_ModDbgParams_s MI_VDISP_IMPL_ModDbgParams_t;

MI_VDISP_IMPL_DevRes_t *MI_VDISP_IMPL_GetDevice(MI_VDISP_DEV DevId);

int _MI_VDISP_IMPL_GetBufPlaneNum(MI_SYS_PixelFormat_e ePixelFmt);

int _MI_VDISP_IMPL_IsSupBufInfo(MI_SYS_BufInfo_t *bufinfo);

long unsigned int _MI_VDISP_IMPL_GetBufsizeFromBufinfo(MI_SYS_BufInfo_t *bufinfo);

void MI_VDISP_IMPL_InitBufInfoFromSubBuf(MI_SYS_BufInfo_t *bufinfo, sba_subbufhead_t *subbufhd, MI_U64 u64TargetPts);

MI_SYS_BufInfo_t *MI_VDISP_IMPL_GetBufInfoFromBufhead(sba_bufhead_t *bufhd);

MI_S32 MI_VDISP_IMPL_Init(void);

MI_S32 MI_VDISP_IMPL_Exit(void);

void MI_VDISP_IMPL_DisableAllInputChannels(void);

MI_S32 MI_VDISP_IMPL_OpenDevice(MI_VDISP_DEV DevId);

MI_S32 MI_VDISP_IMPL_CloseDevice(MI_VDISP_DEV DevId);

MI_S32 MI_VDISP_IMPL_SetOutputPortAttr(MI_VDISP_DEV DevId, MI_VDISP_PORT PortId, MI_VDISP_OutputPortAttr_t *pstOutputPortAttr);

MI_S32 MI_VDISP_IMPL_GetOutputPortAttr(MI_VDISP_DEV DevId, MI_VDISP_PORT PortId, MI_VDISP_OutputPortAttr_t *pstOutputPortAttr);

MI_S32 MI_VDISP_IMPL_SetInputChannelAttr(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId, MI_VDISP_InputChnAttr_t *pstInputChnAttr);

MI_S32 MI_VDISP_IMPL_GetInputChannelAttr(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId, MI_VDISP_InputChnAttr_t *pstInputChnAttr);

MI_S32 MI_VDISP_IMPL_EnableInputChannel(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId);

MI_S32 MI_VDISP_IMPL_DisableInputChannel(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId);

MI_S32 MI_VDISP_IMPL_ResumeInputChannel(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId);

MI_S32 MI_VDISP_IMPL_PauseInputChannel(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId);

MI_S32 MI_VDISP_IMPL_StartDev(MI_VDISP_DEV DevId);

MI_S32 MI_VDISP_IMPL_StopDev(MI_VDISP_DEV DevId);

MI_S32 MI_VDISP_IMPL_MoveToTop(MI_VDISP_DEV DevId, MI_VDISP_CHN ChnId);

#endif
