#ifndef _DRV_VIF_EVENT_H_
#define _DRV_VIF_EVENT_H_

typedef struct DRV_VIF_EventCallBack_s VifEventCallBack_t;
typedef struct DRV_VIF_EventCbInfo_s VifEventCbInfo_t;
typedef struct DRV_VIF_VifEventHandle_s VifEventHandle_t;
typedef struct DRV_VIF_FrameEventCallBack_s VifFrameEventCallBack_t;
typedef struct VifSubdev_s VifSubdev_t;

#include "cam_os_wrapper.h"
#include "drv_vif_datatype.h"
#include "drv_wdma_isrcb.h"
#include "hal_vif_datatype_pub.h"

typedef void (*DRV_VIF_EVENT_CALLBACK_FP)(u32, VifEventType_e, void *);

typedef void (*DRV_VIF_FRAME_EVENT_CALLBACK_FP)(u32, VifFrameEventType_e, void *);

struct DRV_VIF_EventCbInfo_s
{
    IISPSCL_ISRCB_FP fpISRCB;
    void *pData;
    void *pDevId;
};

typedef struct DRV_VIF_EventCbInfo_s VifEventCbInfo_t;

struct DRV_VIF_EventCallBack_s
{
    void *pEventCb[5];
    void *pEventData[5];
};

typedef struct DRV_VIF_EventCallBack_s VifEventCallBack_t;

struct DRV_VIF_FrameEventCallBack_s
{
    void *pEventCb[5];
    void *pEventData[5];
};

typedef struct DRV_VIF_FrameEventCallBack_s VifFrameEventCallBack_t;

struct DRV_VIF_VifEventHandle_s
{
    VifEventCbInfo_t *ispscl_cbs;
    VifEventCallBack_t event_cbs[8];
    VifFrameEventCallBack_t frame_event_cbs[3];
};

typedef struct DRV_VIF_VifEventHandle_s VifEventHandle_t;

s32 DRV_VIF_EventInit(void);

void DRV_VIF_EventDeInit(void);

s32 DRV_VIF_RegisterEventCb(u32 chnId, VifEventType_e event_type, void *CallBack, void *pPrivateData);

s32 DRV_VIF_RegisterFrameEventCb(VifSubdev_t *wdmaSd, VifFrameEventType_e event_type, void *CallBack, void *pPrivateData);

int DRV_VIF_EventIsr(u32 coreId, VifIrqType_e irq_type);

s32 DRV_VIF_ShowWdmaIsrStat(u32 wdma, void *m);

s32 DRV_VIF_ShowStaIsrStat(u32 sta, void *m);

s32 DRV_VIF_ShowAffIsrStat(u32 aff, void *m);

s32 DRV_VIF_ShowIsrStat(u32 ch, void *m);

void DRV_VIF_RunEventCb(VifSubdev_t *ch_sd, VifEventType_e event_type);

s32 DRV_VIF_GetFrameCnt(u8 vif_group_id, u64 *frame_start_cnt, u64 *frame_end_cnt);

#endif
