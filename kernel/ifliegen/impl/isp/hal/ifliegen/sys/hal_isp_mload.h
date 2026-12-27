#ifndef _HAL_ISP_MLOAD_H_
#define _HAL_ISP_MLOAD_H_


#include "cam_os_wrapper.h"

typedef struct
{
    u16 alsc_h[258] __attribute__((aligned(16)));
    u16 alsc_v[258] __attribute__((aligned(16)));
    u16 alsc_p0[1836] __attribute__((aligned(16)));
    u16 yuv_gm[1024] __attribute__((aligned(16)));
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    u16 wdr_tbl0[616] __attribute__((aligned(16)));
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    u16 wdr_tbl1[184] __attribute__((aligned(16)));
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    u16 wdr_tbl2[272] __attribute__((aligned(16)));
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    u16 gm12to10[1024] __attribute__((aligned(16)));
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    u16 fpn[1920] __attribute__((aligned(16)));
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    u16 fpn_df[1836] __attribute__((aligned(16)));
    u16 fpn_df_h[258] __attribute__((aligned(16)));
    u16 fpn_df_v[258] __attribute__((aligned(16)));
    u16 alsc_sta_h[258] __attribute__((aligned(16)));
    u16 alsc_sta_v[258] __attribute__((aligned(16)));
    u16 alsc_sta_p0[1836] __attribute__((aligned(16)));
} __attribute__((aligned(16))) ISP_MLoadMemLayout_t;

typedef struct
{
    u16 alsc_p0[1836] __attribute__((aligned(16)));
    u16 alsc_sta_p0[1836] __attribute__((aligned(16)));
} __attribute__((aligned(16))) ISP_MLoadPerSlice_t;

#endif
