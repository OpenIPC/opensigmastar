#ifndef _MHAL_CHIP_COMMON_ISP_ISRCB_DRV_PUB_DRV_ISRCB_H_
#define _MHAL_CHIP_COMMON_ISP_ISRCB_DRV_PUB_DRV_ISRCB_H_


typedef enum
{
    eISRCB_ID_MAX = 0,
} ISRCB_ID_e;

typedef void *ISRCB_Handle;

typedef void (*ISRCB_fp)(void *, void *);

#endif
