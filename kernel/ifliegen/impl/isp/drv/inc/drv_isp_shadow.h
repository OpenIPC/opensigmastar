#ifndef _DRV_ISP_SHADOW_H_
#define _DRV_ISP_SHADOW_H_


#include "cam_os_wrapper.h"
#include "hal_isp_iq.h"
#include "hal_isp_mload.h"

typedef struct
{
    HalIspRegShadow_t Shd __attribute__((aligned(4)));
    HalIspRegShadowPerFrame_t ShdPerFrame __attribute__((aligned(4)));
    u8 dirty[72];
} __attribute__((aligned(4))) DrvIspShd_t;

typedef struct
{
} SclIqShd_t;

typedef struct
{
    SclIqShd_t Shd;
    u8 dirty[0];
    u8 dirtyShd[0];
} DrvSclShd_t;

typedef struct
{
    ISP_MLoadMemLayout_t Shd __attribute__((aligned(16)));
    ISP_MLoadPerSlice_t ShdPerSlice[1] __attribute__((aligned(16)));
    u64 dirty;
} __attribute__((aligned(64))) DrvMloadShd_t;

#endif
