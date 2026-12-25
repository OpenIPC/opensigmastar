#ifndef _INTERFACE_SRC_SCL_SCL_IOCTL_H_
#define _INTERFACE_SRC_SCL_SCL_IOCTL_H_

#include "mi_scl_datatype.h"
#include "mi_sys_datatype.h"

struct MI_SCL_IoctlDevAttr_s
{
    MI_SCL_DEV DevId;
    MI_SCL_DevAttr_t stDevAttr;
};

typedef struct MI_SCL_IoctlDevAttr_s MI_SCL_IoctlDevAttr_t;

struct MI_SCL_IoctlChnAttr_s
{
    MI_SCL_DEV DevId;
    MI_SCL_CHANNEL ChnId;
    MI_SCL_ChannelAttr_t stChAttr;
};

typedef struct MI_SCL_IoctlChnAttr_s MI_SCL_IoctlChnAttr_t;

struct MI_SCL_IoctlDevChnId_s
{
    MI_SCL_DEV DevId;
    MI_SCL_CHANNEL ChnId;
};

typedef struct MI_SCL_IoctlDevChnId_s MI_SCL_IoctlDevChnId_t;

struct MI_SCL_IoctlInputPortCrop_s
{
    MI_SCL_DEV DevId;
    MI_SCL_CHANNEL ChnId;
    MI_SYS_WindowRect_t stCropInfo;
};

typedef struct MI_SCL_IoctlInputPortCrop_s MI_SCL_IoctlInputPortCrop_t;

struct MI_SCL_IoctlChnParam_s
{
    MI_SCL_DEV DevId;
    MI_SCL_CHANNEL ChnId;
    MI_SCL_ChnParam_t stChnParam;
};

typedef struct MI_SCL_IoctlChnParam_s MI_SCL_IoctlChnParam_t;

struct MI_SCL_DevChnPortId_s
{
    MI_SCL_DEV DevId;
    MI_SCL_CHANNEL ChnId;
    MI_SCL_PORT PortId;
};

typedef struct MI_SCL_DevChnPortId_s MI_SCL_DevChnPortId_t;

struct MI_SCL_IoctlSetOutputPortParam_s
{
    MI_SCL_DevChnPortId_t stDevChnPortId;
    MI_SCL_OutPortParam_t stOutputParam;
};

typedef struct MI_SCL_IoctlSetOutputPortParam_s MI_SCL_IoctlSetOutputPortParam_t;

struct MI_SCL_StretchBuff_s
{
    MI_SCL_DirectBuf_t stSrcBuf;
    MI_SYS_WindowRect_t stSrcCrop;
    MI_SCL_DirectBuf_t stDstBuf;
    MI_SCL_FilterType_e eFilterType;
};

typedef struct MI_SCL_StretchBuff_s MI_SCL_StretchBuff_t;

struct MI_SCL_StretchBuffOsd_s
{
    MI_SCL_DirectBuf_t stSrcBuf;
    MI_SYS_WindowRect_t stSrcCrop;
    MI_SCL_DirectBuf_t stDstBuf;
    MI_SCL_DirectOsdBuf_t stDstOsdBuf;
    MI_SCL_FilterType_e eFilterType;
};

typedef struct MI_SCL_StretchBuffOsd_s MI_SCL_StretchBuffOsd_t;

#endif
