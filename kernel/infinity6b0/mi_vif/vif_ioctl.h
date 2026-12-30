#ifndef _INTERFACE_SRC_VIF_VIF_IOCTL_H_
#define _INTERFACE_SRC_VIF_VIF_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_vif_datatype.h"

struct MI_VIF_SetDevAttr_s
{
    MI_VIF_DEV u32VifDev;
    MI_VIF_DevAttr_t stDevAttr;
};

typedef struct MI_VIF_SetDevAttr_s MI_VIF_SetDevAttr_t;

struct MI_VIF_GetDevAttr_s
{
    MI_VIF_DEV u32VifDev;
    MI_VIF_DevAttr_t stDevAttr;
};

typedef struct MI_VIF_GetDevAttr_s MI_VIF_GetDevAttr_t;

struct MI_VIF_EnableDev_s
{
    MI_VIF_DEV u32VifDev;
};

typedef struct MI_VIF_EnableDev_s MI_VIF_EnableDev_t;

struct MI_VIF_DisableDev_s
{
    MI_VIF_DEV u32VifDev;
};

typedef struct MI_VIF_DisableDev_s MI_VIF_DisableDev_t;

struct MI_VIF_SetChnPortAttr_s
{
    MI_VIF_CHN u32VifChn;
    MI_VIF_PORT u32ChnPort;
    MI_VIF_ChnPortAttr_t stAttr;
};

typedef struct MI_VIF_SetChnPortAttr_s MI_VIF_SetChnPortAttr_t;

struct MI_VIF_GetChnPortAttr_s
{
    MI_VIF_CHN u32VifChn;
    MI_VIF_PORT u32ChnPort;
    MI_VIF_ChnPortAttr_t stAttr;
};

typedef struct MI_VIF_GetChnPortAttr_s MI_VIF_GetChnPortAttr_t;

struct MI_VIF_EnableChnPort_s
{
    MI_VIF_CHN u32VifChn;
    MI_VIF_PORT u32ChnPort;
};

typedef struct MI_VIF_EnableChnPort_s MI_VIF_EnableChnPort_t;

struct MI_VIF_DisableChnPort_s
{
    MI_VIF_CHN u32VifChn;
    MI_VIF_PORT u32ChnPort;
};

typedef struct MI_VIF_DisableChnPort_s MI_VIF_DisableChnPort_t;

struct MI_VIF_Query_s
{
    MI_VIF_CHN u32VifChn;
    MI_VIF_PORT u32ChnPort;
    MI_VIF_ChnPortStat_t stStat;
};

typedef struct MI_VIF_Query_s MI_VIF_Query_t;

struct MI_VIF_Dev2SnrPadMux_s
{
    MI_U8 u8Length;
    MI_VIF_Dev2SnrPadMuxCfg_t *pstVifDevMap;
};

typedef struct MI_VIF_Dev2SnrPadMux_s MI_VIF_Dev2SnrPadMux_t;

#endif
