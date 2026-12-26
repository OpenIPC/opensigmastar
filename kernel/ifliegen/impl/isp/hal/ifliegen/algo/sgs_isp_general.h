#ifndef _SGS_ISP_GENERAL_H_
#define _SGS_ISP_GENERAL_H_


#include "mhal_common.h"

typedef void *ISP_CFG_BUF_HANDLE;

typedef enum
{
    E_MS_FALSE = 0,
    E_MS_TRUE = 1,
    E_MS_BOOL_MAX = 2147483647,
} MS_CAM_BOOL;

typedef struct
{
    MS_U16 u2HistY[128];
} __attribute__((packed)) ISPHistX_t;

typedef struct
{
    MS_U16 HDR_stats[1024];
} ISP_HDR_STATS;

typedef struct
{
    int x_start;
    int y_start;
    int width;
    int height;
} IspCropWin_t;

#endif
