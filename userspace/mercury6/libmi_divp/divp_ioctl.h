#ifndef _DIVP_IOCTL_H_
#define _DIVP_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_divp_datatype.h"

typedef MI_S32 MI_DIVP_CHN;

enum
{
    E_MI_DIVP_CMD_CREATE_CHN,
    E_MI_DIVP_CMD_DESTROY_CHN,
    E_MI_DIVP_CMD_SET_CHN_ATTR,
    E_MI_DIVP_CMD_GET_CHN_ATTR,
    E_MI_DIVP_CMD_START_CHN,
    E_MI_DIVP_CMD_STOP_CHN,
    E_MI_DIVP_CMD_SET_OUTPUT_PORT_ATTR,
    E_MI_DIVP_CMD_GET_OUTPUT_PORT_ATTR,
    E_MI_DIVP_CMD_REFRESH_CHN,
    E_MI_DIVP_CMD_STRETCH_BUF,
    E_MI_DIVP_CMD_STRETCH_BLIT_EX,
    E_MI_DIVP_CMD_MAX,
};

struct MI_DIVP_ChnAttrParams_s
{
    MI_DIVP_CHN DivpChn;
    MI_DIVP_ChnAttr_t stChnAttr;
};

typedef struct MI_DIVP_ChnAttrParams_s MI_DIVP_ChnAttrParams_t;

struct MI_DIVP_OutputPortAttrParams_s
{
    MI_DIVP_CHN DivpChn;
    MI_DIVP_OutputPortAttr_t stOutputPortAttr;
};

typedef struct MI_DIVP_OutputPortAttrParams_s MI_DIVP_OutputPortAttrParams_t;

struct MI_DIVP_DirectBufParams_s
{
    MI_DIVP_DirectBuf_t stSrcBuf;
    MI_DIVP_DirectBuf_t stDstBuf;
    MI_SYS_WindowRect_t stSrcCrop;
    MI_DIVP_FilterType_e eFilterType;
};

typedef struct MI_DIVP_DirectBufParams_s MI_DIVP_DirectBufParams_t;

#define MI_DIVP_IOCTL_MAGIC 'i'
#define MI_DIVP_CREATE_CHN _IOW(MI_DIVP_IOCTL_MAGIC, E_MI_DIVP_CMD_CREATE_CHN, MI_DIVP_ChnAttrParams_t)
#define MI_DIVP_DESTROY_CHN _IOW(MI_DIVP_IOCTL_MAGIC, E_MI_DIVP_CMD_DESTROY_CHN, MI_DIVP_CHN)
#define MI_DIVP_SET_CHN_ATTR _IOW(MI_DIVP_IOCTL_MAGIC, E_MI_DIVP_CMD_SET_CHN_ATTR, MI_DIVP_ChnAttrParams_t)
#define MI_DIVP_GET_CHN_ATTR _IOWR(MI_DIVP_IOCTL_MAGIC, E_MI_DIVP_CMD_GET_CHN_ATTR, MI_DIVP_ChnAttrParams_t)
#define MI_DIVP_START_CHN _IOW(MI_DIVP_IOCTL_MAGIC, E_MI_DIVP_CMD_START_CHN, MI_DIVP_CHN)
#define MI_DIVP_STOP_CHN _IOW(MI_DIVP_IOCTL_MAGIC, E_MI_DIVP_CMD_STOP_CHN, MI_DIVP_CHN)
#define MI_DIVP_SET_OUTPUT_PORT_ATTR _IOW(MI_DIVP_IOCTL_MAGIC, E_MI_DIVP_CMD_SET_OUTPUT_PORT_ATTR, MI_DIVP_OutputPortAttrParams_t)
#define MI_DIVP_GET_OUTPUT_PORT_ATTR _IOWR(MI_DIVP_IOCTL_MAGIC, E_MI_DIVP_CMD_GET_OUTPUT_PORT_ATTR, MI_DIVP_OutputPortAttrParams_t)
#define MI_DIVP_REFRESH_CHN _IOW(MI_DIVP_IOCTL_MAGIC, E_MI_DIVP_CMD_REFRESH_CHN, MI_DIVP_CHN)
#define MI_DIVP_STRETCH_BUF _IOW(MI_DIVP_IOCTL_MAGIC, E_MI_DIVP_CMD_STRETCH_BUF, MI_DIVP_DirectBufParams_t)

#endif
