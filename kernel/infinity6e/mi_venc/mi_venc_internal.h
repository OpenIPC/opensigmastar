#ifndef _MI_VENC_INTERNAL_H_
#define _MI_VENC_INTERNAL_H_

#include <linux/irqreturn.h>
#include "mi_common_datatype.h"

struct MI_VENC_DevRes_s;
struct MI_VENC_ChnRes_s;

typedef enum
{
    E_MI_VENC_DEV_ID_H26x = 0,
    E_MI_VENC_DEV_ID_JPEG = 1,
    E_MI_VENC_DEV_ID_MAX = 2,
} MI_VENC_DevId_e;

typedef enum
{
    E_MI_VENC_DEV_H264 = 0,
    E_MI_VENC_DEV_H265 = 1,
    E_MI_VENC_DEV_JPEG = 2,
    E_MI_VENC_DEV_MAX = 3,
} MI_VENC_Dev_e;

typedef irqreturn_t MI_VENC_Irqreturn_t;

typedef MI_VENC_Irqreturn_t (*MI_VENC_PFN_IRQ)(int, void *);

MI_S32 MI_VENC_RequestIrq(MI_U32 u32IrqNum, MI_VENC_PFN_IRQ pfnIsr, char *szName, void *pUserData);

MI_S32 MI_VENC_FreeIrq(MI_U32 u32IrqNum, void *pUserData);

typedef struct MI_VENC_DevRes_s MI_VENC_DevRes_t;

typedef struct MI_VENC_ChnRes_s MI_VENC_ChnRes_t;

#endif
