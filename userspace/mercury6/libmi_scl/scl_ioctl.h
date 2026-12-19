#ifndef _SCL_IOCTL_H_
#define _SCL_IOCTL_H_

#include <linux/ioctl.h>
#include "mi_common_datatype.h"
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

struct MI_SCL_IoctlModuleInfo_s
{
    MI_U16 u16DevUseCnt;
};

typedef struct MI_SCL_IoctlModuleInfo_s MI_SCL_IoctlModuleInfo_t;

typedef enum
{
    E_MI_SCL_CMD_CREATE_DEVICE,
    E_MI_SCL_CMD_DESTROY_DEVICE,
    E_MI_SCL_CMD_CREATE_CHANNEL,
    E_MI_SCL_CMD_DESTROY_CHANNEL,
    E_MI_SCL_CMD_SET_INPUTPORT_CROP,
    E_MI_SCL_CMD_GET_INPUTPORT_CROP,
    E_MI_SCL_CMD_SET_CHN_PARAM,
    E_MI_SCL_CMD_GET_CHN_PARAM,
    E_MI_SCL_CMD_START_CHANNEL,
    E_MI_SCL_CMD_STOP_CHANNEL,
    E_MI_SCL_CMD_SET_OUTPUTPORT_PARAM,
    E_MI_SCL_CMD_GET_OUTPUTPORT_PARAM,
    E_MI_SCL_CMD_ENABLE_OUTPUTPORT,
    E_MI_SCL_CMD_DISABLE_OUTPUTPORT,
    E_MI_SCL_CMD_STRETCH_BUF,
    E_MI_SCL_CMD_MAX,
} MI_SCL_Cmd_e;

#define MI_SCL_CREATE_DEVICE _IOW('i', E_MI_SCL_CMD_CREATE_DEVICE, MI_SCL_IoctlDevAttr_t)
#define MI_SCL_DESTROY_DEVICE _IOW('i', E_MI_SCL_CMD_DESTROY_DEVICE, MI_SCL_DEV)
#define MI_SCL_CREATE_CHANNEL _IOW('i', E_MI_SCL_CMD_CREATE_CHANNEL, MI_SCL_IoctlChnAttr_t)
#define MI_SCL_DESTROY_CHANNEL _IOW('i', E_MI_SCL_CMD_DESTROY_CHANNEL, MI_SCL_IoctlDevChnId_t)
#define MI_SCL_SET_INPUTPORT_CROP _IOW('i', E_MI_SCL_CMD_SET_INPUTPORT_CROP, MI_SCL_IoctlInputPortCrop_t)
#define MI_SCL_GET_INPUTPORT_CROP _IOWR('i', E_MI_SCL_CMD_GET_INPUTPORT_CROP, MI_SCL_IoctlInputPortCrop_t)
#define MI_SCL_SET_CHN_PARAM _IOW('i', E_MI_SCL_CMD_SET_CHN_PARAM, MI_SCL_IoctlChnParam_t)
#define MI_SCL_GET_CHN_PARAM _IOWR('i', E_MI_SCL_CMD_GET_CHN_PARAM, MI_SCL_IoctlChnParam_t)
#define MI_SCL_START_CHANNEL _IOW('i', E_MI_SCL_CMD_START_CHANNEL, MI_SCL_IoctlDevChnId_t)
#define MI_SCL_STOP_CHANNEL _IOW('i', E_MI_SCL_CMD_STOP_CHANNEL, MI_SCL_IoctlDevChnId_t)
#define MI_SCL_SET_OUTPUTPORT_PARAM _IOW('i', E_MI_SCL_CMD_SET_OUTPUTPORT_PARAM, MI_SCL_IoctlSetOutputPortParam_t)
#define MI_SCL_GET_OUTPUTPORT_PARAM _IOWR('i', E_MI_SCL_CMD_GET_OUTPUTPORT_PARAM, MI_SCL_IoctlSetOutputPortParam_t)
#define MI_SCL_ENABLE_OUTPUTPORT _IOW('i', E_MI_SCL_CMD_ENABLE_OUTPUTPORT, MI_SCL_DevChnPortId_t)
#define MI_SCL_DISABLE_OUTPUTPORT _IOW('i', E_MI_SCL_CMD_DISABLE_OUTPUTPORT, MI_SCL_DevChnPortId_t)
#define MI_SCL_STRETCH_BUF _IOW('i', E_MI_SCL_CMD_STRETCH_BUF, MI_SCL_StretchBuff_t)

#endif
