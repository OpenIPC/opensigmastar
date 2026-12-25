#ifndef _IMPL_VIF_DRV_INC_DRV_VIF_EVENT_H_
#define _IMPL_VIF_DRV_INC_DRV_VIF_EVENT_H_

#include "../../hal/pub/hal_vif_datatype_pub.h"
#include "../pub/drv_vif_datatype.h"
#include "../pub/drv_wdma_isrcb.h"
#include "cam_os_wrapper.h"
#include "drv_vif_subdev.h"

typedef void (*DRV_VIF_EventCallback_fp)(u32, DRV_VIF_EventType_e, void *);

typedef void (*DRV_VIF_FrameEventCallback_fp)(u32, DRV_VIF_FrameEventType_e, void *);

struct VifEventCBInfo_s
{
    ISPSCL_ISRCB_fp fpISRCB;
    void *pData;
    void *pDevId;
};

typedef struct VifEventCBInfo_s VifEventCBInfo_t;

struct VifEventCallBack_s
{
    void *pEventCb[5];
    void *pEventData[5];
};

typedef struct VifEventCallBack_s VifEventCallBack_t;

struct VifFrameEventCallBack_s
{
    void *pEventCb[5];
    void *pEventData[5];
};

typedef struct VifFrameEventCallBack_s VifFrameEventCallBack_t;

struct VifEventHandle_s
{
    VifEventCBInfo_t *ispscl_cbs;
    VifEventCallBack_t event_cbs[8];
    VifFrameEventCallBack_t frame_event_cbs[2];
};

typedef struct VifEventHandle_s VifEventHandle_t;

s32 DRV_VIF_EventInit(void);

void DRV_VIF_EventDeInit(void);

s32 DRV_VIF_RegisterEventCb(u32 chn_id, DRV_VIF_EventType_e event_type, void *CallBack, void *pPrivateData);

s32 DRV_VIF_RegisterFrameEventCb(VifSubdev_t *wdma_sd, DRV_VIF_FrameEventType_e event_type, void *CallBack, void *pPrivateData);

int DRV_VIF_EventIsr(u32 core_id, enum vif_irq_type irq_type);

s32 DRV_VIF_ShowWdmaIsrStat(u32 wdma, void *m);

s32 DRV_VIF_ShowAffIsrStat(u32 aff, void *m);

s32 DRV_VIF_ShowIsrStat(u32 ch, void *m);

void DRV_VIF_RunEventCb(VifSubdev_t *chn_sd, DRV_VIF_EventType_e event_type);

#endif
