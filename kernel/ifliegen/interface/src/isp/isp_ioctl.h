#ifndef _ISP_IOCTL_H_
#define _ISP_IOCTL_H_

typedef struct MI_ISP_AiWdrAttr_s MI_ISP_AiWdrAttr_t;
typedef struct MI_ISP_AllocIQApiData_s MI_ISP_AllocIQApiData_t;
typedef struct MI_ISP_CallBackParam_s MI_ISP_CallBackParam_t;
typedef struct MI_ISP_CallBackRegister_s MI_ISP_CallBackRegister_t;
typedef struct MI_ISP_ChannelAttr_s MI_ISP_ChannelAttr_t;
typedef struct MI_ISP_ChnParam_s MI_ISP_ChnParam_t;
typedef struct MI_ISP_DevAttr_s MI_ISP_DevAttr_t;
typedef struct MI_ISP_DevChnPortId_s MI_ISP_DevChnPortId_t;
typedef struct MI_ISP_FreeIQApiData_s MI_ISP_FreeIQApiData_t;
typedef struct MI_ISP_GetSubChnId_s MI_ISP_GetSubChnId_t;
typedef struct MI_ISP_IQApiHeader_s MI_ISP_IQApiHeader_t;
typedef struct MI_ISP_IoctlChnAiBnrAttr_s MI_ISP_IoctlChnAiBnrAttr_t;
typedef struct MI_ISP_IoctlChnAiExtAttr_s MI_ISP_IoctlChnAiBnrExtAttr_t;
typedef struct MI_ISP_IoctlChnAiWdrAttr_s MI_ISP_IoctlChnAiWdrAttr_t;
typedef struct MI_ISP_IoctlChnAiWdrExtAttr_s MI_ISP_IoctlChnAiWdrExtAttr_t;
typedef struct MI_ISP_IoctlChnAttr_s MI_ISP_IoctlChnAttr_t;
typedef struct MI_ISP_IoctlChnLdcAttr_s MI_ISP_IoctlChnLdcAttr_t;
typedef struct MI_ISP_IoctlChnParam_s MI_ISP_IoctlChnParam_t;
typedef struct MI_ISP_IoctlDevAttr_s MI_ISP_IoctlDevAttr_t;
typedef struct MI_ISP_IoctlDevChnId_s MI_ISP_IoctlDevChnId_t;
typedef struct MI_ISP_IoctlGetAllMhalChnId_s MI_ISP_IoctlGetAllMhalChnId_t;
typedef struct MI_ISP_IoctlIQApiData_s MI_ISP_IoctlIQApiData_t;
typedef struct MI_ISP_IoctlInputPortCrop_s MI_ISP_IoctlInputPortCrop_t;
typedef struct MI_ISP_IoctlOverlap_s MI_ISP_IoctlOverlap_t;
typedef struct MI_ISP_IoctlSetOutputPortParam_s MI_ISP_IoctlSetOutputPortParam_t;
typedef struct MI_ISP_IoctlSubChnParam_s MI_ISP_IoctlSubChnParam_t;
typedef struct MI_ISP_LdcAttr_s MI_ISP_LdcAttr_t;
typedef struct MI_ISP_LoadZoomTable_s MI_ISP_LoadZoomTable_t;
typedef struct MI_ISP_OutPortParam_s MI_ISP_OutPortParam_t;
typedef struct MI_ISP_SkipFrame_s MI_ISP_SkipFrame_t;
typedef struct MI_ISP_ZoomAttr_s MI_ISP_ZoomAttr_t;
typedef struct MI_ISP_ZoomEntry_s MI_ISP_ZoomEntry_t;
typedef struct MI_ISP_ZoomTableAttr_s MI_ISP_ZoomTableAttr_t;
typedef struct MI_SYS_WindowRect_s MI_SYS_WindowRect_t;
typedef struct mi_isp_AiBnrAttr_s mi_isp_AiBnrAttr_t;
typedef struct mi_isp_AiDesc_s mi_isp_AiDesc_t;

#include "mi_common_datatype.h"
#include "mi_isp_datatype.h"
#include "mi_isp_internal_ipu.h"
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

struct MI_ISP_IoctlChnAiBnrAttr_s
{
    MI_ISP_DEV DevId;
    MI_ISP_CHANNEL ChnId;
    mi_isp_AiBnrAttr_t stAiAttr;
};

typedef struct MI_ISP_IoctlChnAiBnrAttr_s MI_ISP_IoctlChnAiBnrAttr_t;

struct MI_ISP_IoctlChnAiExtAttr_s
{
    MI_ISP_DEV DevId;
    MI_ISP_CHANNEL ChnId;
    mi_isp_AiDesc_t AiDesc;
};

typedef struct MI_ISP_IoctlChnAiExtAttr_s MI_ISP_IoctlChnAiBnrExtAttr_t;

struct MI_ISP_IoctlChnAiWdrAttr_s
{
    MI_ISP_DEV DevId;
    MI_ISP_CHANNEL ChnId;
    MI_ISP_AiWdrAttr_t stAiAttr;
};

typedef struct MI_ISP_IoctlChnAiWdrAttr_s MI_ISP_IoctlChnAiWdrAttr_t;

struct MI_ISP_IoctlChnAiWdrExtAttr_s
{
    MI_ISP_DEV DevId;
    MI_ISP_CHANNEL ChnId;
    MI_U32 u32IpuChnId;
    MI_BOOL bIsLoadModel;
    mi_isp_AiDesc_t AiDesc;
};

typedef struct MI_ISP_IoctlChnAiWdrExtAttr_s MI_ISP_IoctlChnAiWdrExtAttr_t;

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
    MI_U16 u16SCLOutputPortMask;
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
    MI_U32 au32MhalChnId[4];
};

typedef struct MI_ISP_IoctlGetAllMhalChnId_s MI_ISP_IoctlGetAllMhalChnId_t;

struct MI_ISP_IoctlOverlap_s
{
    MI_ISP_DEV DevId;
    MI_ISP_CHANNEL ChnId;
    MI_ISP_Overlap_e eOverlap;
};

typedef struct MI_ISP_IoctlOverlap_s MI_ISP_IoctlOverlap_t;

#endif
