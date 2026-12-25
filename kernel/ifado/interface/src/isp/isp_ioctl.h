#ifndef _INTERFACE_SRC_ISP_ISP_IOCTL_H_
#define _INTERFACE_SRC_ISP_ISP_IOCTL_H_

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

struct MI_ISP_IoctlChnLdcAttr_s
{
    MI_ISP_DEV DevId;
    MI_ISP_CHANNEL ChnId;
    MI_ISP_LdcAttr_t stLdcAttr;
};

typedef struct MI_ISP_IoctlChnLdcAttr_s MI_ISP_IoctlChnLdcAttr_t;

struct MI_ISP_IoctlSubChnParam_s
{
    MI_ISP_DEV DevId;
    MI_ISP_CHANNEL ChnId;
    MI_ISP_SUB_CHANNEL SubChnId;
    MI_ISP_ChnParam_t stChnParam;
};

typedef struct MI_ISP_IoctlSubChnParam_s MI_ISP_IoctlSubChnParam_t;

struct MI_ISP_GetSubChnId_s
{
    MI_ISP_DEV DevId;
    MI_ISP_CHANNEL MainChnId;
    MI_ISP_BindSnrId_e eSensorBindId;
    MI_U32 u32SubChnId;
};

typedef struct MI_ISP_GetSubChnId_s MI_ISP_GetSubChnId_t;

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
    MI_PTR64 p64UserVirAddr;
};

typedef struct MI_ISP_AllocIQApiData_s MI_ISP_AllocIQApiData_t;

struct MI_ISP_FreeIQApiData_s
{
    MI_PTR64 p64UserVirAddr;
};

typedef struct MI_ISP_FreeIQApiData_s MI_ISP_FreeIQApiData_t;

struct MI_ISP_IoctlIQApiData_s
{
    MI_ISP_IQApiHeader_t stIQApiDataHeader;
    MI_PTR64 p64VirData;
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
    union
    {
        MI_ISP_ZoomEntry_t *pVirTableAddr;
        MI_PTR64 reserved;
    };
};

typedef struct MI_ISP_LoadZoomTable_s MI_ISP_LoadZoomTable_t;

struct MI_ISP_ZoomTableAttr_s
{
    MI_ISP_DEV DevId;
    MI_ISP_CHANNEL ChnId;
    MI_ISP_ZoomAttr_t stZoomAttr;
};

typedef struct MI_ISP_ZoomTableAttr_s MI_ISP_ZoomTableAttr_t;

struct MI_ISP_IoctlGetAllMhalChnId_s
{
    MI_ISP_DEV DevId;
    MI_ISP_CHANNEL ChnId;
    MI_U32 u32MhalChnNum;
    MI_U32 au32MhalChnId[8];
};

typedef struct MI_ISP_IoctlGetAllMhalChnId_s MI_ISP_IoctlGetAllMhalChnId_t;

#endif
