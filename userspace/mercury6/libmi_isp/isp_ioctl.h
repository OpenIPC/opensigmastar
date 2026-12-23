#ifndef _ISP_IOCTL_H_
#define _ISP_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_isp_datatype.h"
#include "mi_sys_datatype.h"

struct MI_ISP_IoctlDevAttr_s
{
    MI_ISP_DEV DevId;
    MI_ISP_DevAttr_t stDevAttr;
};

typedef struct MI_ISP_IoctlDevAttr_s MI_ISP_IoctlDevAttr_t;

struct MI_ISP_IoctlChnAttr_s
{
    MI_ISP_DEV DevId;
    MI_ISP_CHANNEL ChnId;
    MI_ISP_ChannelAttr_t stChAttr;
};

typedef struct MI_ISP_IoctlChnAttr_s MI_ISP_IoctlChnAttr_t;

struct MI_ISP_IoctlDevChnId_s
{
    MI_ISP_DEV DevId;
    MI_ISP_CHANNEL ChnId;
};

typedef struct MI_ISP_IoctlDevChnId_s MI_ISP_IoctlDevChnId_t;

struct MI_ISP_IoctlInputPortCrop_s
{
    MI_ISP_DEV DevId;
    MI_ISP_CHANNEL ChnId;
    MI_SYS_WindowRect_t stCropInfo;
};

typedef struct MI_ISP_IoctlInputPortCrop_s MI_ISP_IoctlInputPortCrop_t;

struct MI_ISP_IoctlChnParam_s
{
    MI_ISP_DEV DevId;
    MI_ISP_CHANNEL ChnId;
    MI_ISP_ChnParam_t stChnParam;
};

typedef struct MI_ISP_IoctlChnParam_s MI_ISP_IoctlChnParam_t;

struct MI_ISP_DevChnPortId_s
{
    MI_ISP_DEV DevId;
    MI_ISP_CHANNEL ChnId;
    MI_ISP_PORT PortId;
};

typedef struct MI_ISP_DevChnPortId_s MI_ISP_DevChnPortId_t;

struct MI_ISP_IoctlSetOutputPortParam_s
{
    MI_ISP_DevChnPortId_t stDevChnPortId;
    MI_ISP_OutPortParam_t stOutputParam;
};

typedef struct MI_ISP_IoctlSetOutputPortParam_s MI_ISP_IoctlSetOutputPortParam_t;

struct MI_ISP_AllocIQApiData_s
{
    MI_U32 u32Size;
    void *pUserVirAddr;
};

typedef struct MI_ISP_AllocIQApiData_s MI_ISP_AllocIQApiData_t;

struct MI_ISP_FreeIQApiData_s
{
    void *pUserVirAddr;
};

typedef struct MI_ISP_FreeIQApiData_s MI_ISP_FreeIQApiData_t;

struct MI_ISP_IoctlIQApiData_s
{
    MI_ISP_IQApiHeader_t stIQApiDataHeader;
    void *pVirData;
};

typedef struct MI_ISP_IoctlIQApiData_s MI_ISP_IoctlIQApiData_t;

struct MI_ISP_CallBackRegister_s
{
    MI_ISP_DEV DevId;
    MI_ISP_CallBackParam_t stCBParam;
};

typedef struct MI_ISP_CallBackRegister_s MI_ISP_CallBackRegister_t;

struct MI_ISP_SkipFrame_s
{
    MI_ISP_DEV DevId;
    MI_ISP_CHANNEL ChnId;
    MI_U32 u32SkipFrameNum;
};

typedef struct MI_ISP_SkipFrame_s MI_ISP_SkipFrame_t;

struct MI_ISP_LoadZoomTable_s
{
    MI_ISP_DEV DevId;
    MI_ISP_CHANNEL ChnId;
    MI_U32 u32EntryNum;
    MI_ISP_ZoomEntry_t *pVirTableAddr;
};

typedef struct MI_ISP_LoadZoomTable_s MI_ISP_LoadZoomTable_t;

struct MI_ISP_ZoomTableAttr_s
{
    MI_ISP_DEV DevId;
    MI_ISP_CHANNEL ChnId;
    MI_ISP_ZoomAttr_t stZoomAttr;
};

typedef struct MI_ISP_ZoomTableAttr_s MI_ISP_ZoomTableAttr_t;

struct MI_ISP_IoctlModuleInfo_s
{
    MI_U16 u16DevUseCnt;
};

typedef struct MI_ISP_IoctlModuleInfo_s MI_ISP_IoctlModuleInfo_t;

typedef struct
{
    MI_ISP_DEV DevId;
    MI_ISP_CHANNEL ChnId;
    MI_U32 eOverlap;
} MI_ISP_IoctlOverlapAttr_t;

typedef struct
{
    MI_ISP_DEV DevId;
    MI_ISP_CHANNEL ChnId;
    MI_U32 u32SubChnNum;
    MI_U32 au32SubChnId[32];
} MI_ISP_IoctlAllSubChnId_t;

typedef struct
{
    MI_ISP_DEV DevId;
    MI_ISP_CHANNEL ChnId;
    MI_U32 u32SensorBindId;
    MI_U32 u32SubChnId;
} MI_ISP_IoctlSubChnId_t;

enum
{
    E_MI_ISP_CMD_CREATE_DEVICE,
    E_MI_ISP_CMD_DESTROY_DEVICE,
    E_MI_ISP_CMD_CREATE_CHANNEL,
    E_MI_ISP_CMD_DESTROY_CHANNEL,
    E_MI_ISP_CMD_SET_INPUT_CROP,
    E_MI_ISP_CMD_GET_INPUT_CROP,
    E_MI_ISP_CMD_SET_CHANNEL_PARAM,
    E_MI_ISP_CMD_GET_CHANNEL_PARAM,
    E_MI_ISP_CMD_START_CHANNEL,
    E_MI_ISP_CMD_STOP_CHANNEL,
    E_MI_ISP_CMD_SET_OUTPUT_PARAM,
    E_MI_ISP_CMD_GET_OUTPUT_PARAM,
    E_MI_ISP_CMD_ENABLE_OUTPUT_PORT,
    E_MI_ISP_CMD_DISABLE_OUTPUT_PORT,
    E_MI_ISP_CMD_ALLOC_IQDATA_BUFF,
    E_MI_ISP_CMD_FREE_IQDATA_BUFF,
    E_MI_ISP_CMD_SET_IQAPI_DATA,
    E_MI_ISP_CMD_GET_IQAPI_DATA,
    E_MI_ISP_CMD_CALLBACK_REGISTER,
    E_MI_ISP_CMD_CALLBACK_UNREGISTER,
    E_MI_ISP_CMD_SKIP_FRAME,
    E_MI_ISP_CMD_LOAD_PORT_ZOOMTABLE,
    E_MI_ISP_CMD_START_PORT_ZOOM,
    E_MI_ISP_CMD_STOP_PORT_ZOOM,
    E_MI_ISP_CMD_GET_CUR_ZOOMATTR,
    E_MI_ISP_CMD_SET_OVERLAP_ATTR,
    E_MI_ISP_CMD_GET_OVERLAP_ATTR,
    E_MI_ISP_CMD_GET_ALL_SUBCHNID,
    E_MI_ISP_CMD_GET_SUBCHNID,
    E_MI_ISP_CMD_MAX,
};

#define MI_ISP_IOCTL_MAGIC 'i'
#define MI_ISP_CREATE_DEVICE _IOW(MI_ISP_IOCTL_MAGIC, E_MI_ISP_CMD_CREATE_DEVICE, MI_ISP_IoctlDevAttr_t)
#define MI_ISP_DESTROY_DEVICE _IOW(MI_ISP_IOCTL_MAGIC, E_MI_ISP_CMD_DESTROY_DEVICE, MI_ISP_DEV)
#define MI_ISP_CREATE_CHANNEL _IOW(MI_ISP_IOCTL_MAGIC, E_MI_ISP_CMD_CREATE_CHANNEL, MI_ISP_IoctlChnAttr_t)
#define MI_ISP_DESTROY_CHANNEL _IOW(MI_ISP_IOCTL_MAGIC, E_MI_ISP_CMD_DESTROY_CHANNEL, MI_ISP_IoctlDevChnId_t)
#define MI_ISP_SET_INPUT_CROP _IOW(MI_ISP_IOCTL_MAGIC, E_MI_ISP_CMD_SET_INPUT_CROP, MI_ISP_IoctlInputPortCrop_t)
#define MI_ISP_GET_INPUT_CROP _IOWR(MI_ISP_IOCTL_MAGIC, E_MI_ISP_CMD_GET_INPUT_CROP, MI_ISP_IoctlInputPortCrop_t)
#define MI_ISP_SET_CHANNEL_PARAM _IOW(MI_ISP_IOCTL_MAGIC, E_MI_ISP_CMD_SET_CHANNEL_PARAM, MI_ISP_IoctlChnParam_t)
#define MI_ISP_GET_CHANNEL_PARAM _IOWR(MI_ISP_IOCTL_MAGIC, E_MI_ISP_CMD_GET_CHANNEL_PARAM, MI_ISP_IoctlChnParam_t)
#define MI_ISP_START_CHANNEL _IOW(MI_ISP_IOCTL_MAGIC, E_MI_ISP_CMD_START_CHANNEL, MI_ISP_IoctlDevChnId_t)
#define MI_ISP_STOP_CHANNEL _IOW(MI_ISP_IOCTL_MAGIC, E_MI_ISP_CMD_STOP_CHANNEL, MI_ISP_IoctlDevChnId_t)
#define MI_ISP_SET_OUTPUT_PARAM _IOW(MI_ISP_IOCTL_MAGIC, E_MI_ISP_CMD_SET_OUTPUT_PARAM, MI_ISP_IoctlSetOutputPortParam_t)
#define MI_ISP_GET_OUTPUT_PARAM _IOWR(MI_ISP_IOCTL_MAGIC, E_MI_ISP_CMD_GET_OUTPUT_PARAM, MI_ISP_IoctlSetOutputPortParam_t)
#define MI_ISP_ENABLE_OUTPUT_PORT _IOW(MI_ISP_IOCTL_MAGIC, E_MI_ISP_CMD_ENABLE_OUTPUT_PORT, MI_ISP_DevChnPortId_t)
#define MI_ISP_DISABLE_OUTPUT_PORT _IOW(MI_ISP_IOCTL_MAGIC, E_MI_ISP_CMD_DISABLE_OUTPUT_PORT, MI_ISP_DevChnPortId_t)
#define MI_ISP_ALLOC_IQDATA_BUFF _IOWR(MI_ISP_IOCTL_MAGIC, E_MI_ISP_CMD_ALLOC_IQDATA_BUFF, MI_ISP_AllocIQApiData_t)
#define MI_ISP_FREE_IQDATA_BUFF _IOW(MI_ISP_IOCTL_MAGIC, E_MI_ISP_CMD_FREE_IQDATA_BUFF, MI_ISP_AllocIQApiData_t)
#define MI_ISP_SET_IQAPI_DATA _IOW(MI_ISP_IOCTL_MAGIC, E_MI_ISP_CMD_SET_IQAPI_DATA, MI_ISP_IoctlIQApiData_t)
#define MI_ISP_GET_IQAPI_DATA _IOW(MI_ISP_IOCTL_MAGIC, E_MI_ISP_CMD_GET_IQAPI_DATA, MI_ISP_IoctlIQApiData_t)
#define MI_ISP_CALLBACK_REGISTER _IOW(MI_ISP_IOCTL_MAGIC, E_MI_ISP_CMD_CALLBACK_REGISTER, MI_ISP_CallBackRegister_t)
#define MI_ISP_CALLBACK_UNREGISTER _IOW(MI_ISP_IOCTL_MAGIC, E_MI_ISP_CMD_CALLBACK_UNREGISTER, MI_ISP_CallBackRegister_t)
#define MI_ISP_SKIP_FRAME _IOW(MI_ISP_IOCTL_MAGIC, E_MI_ISP_CMD_SKIP_FRAME, MI_ISP_SkipFrame_t)
#define MI_ISP_LOAD_PORT_ZOOMTABLE _IOW(MI_ISP_IOCTL_MAGIC, E_MI_ISP_CMD_LOAD_PORT_ZOOMTABLE, MI_ISP_LoadZoomTable_t)
#define MI_ISP_START_PORT_ZOOM _IOW(MI_ISP_IOCTL_MAGIC, E_MI_ISP_CMD_START_PORT_ZOOM, MI_ISP_ZoomTableAttr_t)
#define MI_ISP_STOP_PORT_ZOOM _IOW(MI_ISP_IOCTL_MAGIC, E_MI_ISP_CMD_STOP_PORT_ZOOM, MI_ISP_IoctlDevChnId_t)
#define MI_ISP_GET_CUR_ZOOMATTR _IOWR(MI_ISP_IOCTL_MAGIC, E_MI_ISP_CMD_GET_CUR_ZOOMATTR, MI_ISP_ZoomTableAttr_t)
#define MI_ISP_SET_OVERLAP_ATTR _IOWR(MI_ISP_IOCTL_MAGIC, E_MI_ISP_CMD_SET_OVERLAP_ATTR, MI_ISP_IoctlOverlapAttr_t)
#define MI_ISP_GET_OVERLAP_ATTR _IOWR(MI_ISP_IOCTL_MAGIC, E_MI_ISP_CMD_GET_OVERLAP_ATTR, MI_ISP_IoctlOverlapAttr_t)
#define MI_ISP_GET_ALL_SUBCHNID _IOWR(MI_ISP_IOCTL_MAGIC, E_MI_ISP_CMD_GET_ALL_SUBCHNID, MI_ISP_IoctlAllSubChnId_t)
#define MI_ISP_GET_SUBCHNID _IOWR(MI_ISP_IOCTL_MAGIC, E_MI_ISP_CMD_GET_SUBCHNID, MI_ISP_IoctlSubChnId_t)

#endif
