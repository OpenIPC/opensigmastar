#ifndef _INTERFACE_SRC_VPE_VPE_IOCTL_H_
#define _INTERFACE_SRC_VPE_VPE_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_vpe_datatype.h"

struct CreateChannel_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_VPE_ChannelAttr_t stVpeChAttr;
};

typedef struct CreateChannel_s MI_VPE_CreateChannel_t;

struct GetChannelAttr_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_VPE_ChannelAttr_t stVpeChAttr;
};

typedef struct GetChannelAttr_s MI_VPE_GetChannelAttr_t;

struct SetChannelAttr_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_VPE_ChannelAttr_t stVpeChAttr;
};

typedef struct SetChannelAttr_s MI_VPE_SetChannelAttr_t;

struct SetChannelParam_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_VPE_ChannelPara_t stVpeParam;
};

typedef struct SetChannelParam_s MI_VPE_SetChannelParam_t;

struct GetChannelParam_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_VPE_ChannelPara_t stVpeParam;
};

typedef struct GetChannelParam_s MI_VPE_GetChannelParam_t;

struct SetChannelCrop_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_SYS_WindowRect_t stCropInfo;
};

typedef struct SetChannelCrop_s MI_VPE_SetChannelCrop_t;

struct GetChannelCrop_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_SYS_WindowRect_t stCropInfo;
};

typedef struct GetChannelCrop_s MI_VPE_GetChannelCrop_t;

struct GetChannelRegionLuma_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_SYS_WindowRect_t astWinRect[6];
    MI_U32 u32RegionNum;
    MI_U32 au32LumaData[6];
    MI_S32 s32MilliSec;
};

typedef struct GetChannelRegionLuma_s MI_VPE_GetChannelRegionLuma_t;

struct SetChannelRotation_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_SYS_Rotate_e eType;
};

typedef struct SetChannelRotation_s MI_VPE_SetChannelRotation_t;

struct GetChannelRotation_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_SYS_Rotate_e Type;
};

typedef struct GetChannelRotation_s MI_VPE_GetChannelRotation_t;

struct EnablePort_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_VPE_PORT VpePort;
};

typedef struct EnablePort_s MI_VPE_EnablePort_t;

struct DisablePort_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_VPE_PORT VpePort;
};

typedef struct DisablePort_s MI_VPE_DisablePort_t;

struct SetPortMode_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_VPE_PORT VpePort;
    MI_VPE_PortMode_t stVpeMode;
};

typedef struct SetPortMode_s MI_VPE_SetPortMode_t;

struct GetPortMode_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_VPE_PORT VpePort;
    MI_VPE_PortMode_t stVpeMode;
};

typedef struct GetPortMode_s MI_VPE_GetPortMode_t;

struct SetPortCrop_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_VPE_PORT VpePort;
    MI_SYS_WindowRect_t stOutCropInfo;
};

typedef struct SetPortCrop_s MI_VPE_SetPortCrop_t;

struct GetPortCrop_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_VPE_PORT VpePort;
    MI_SYS_WindowRect_t stOutCropInfo;
};

typedef struct GetPortCrop_s MI_VPE_GetPortCrop_t;

struct PortPosition_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_VPE_PORT VpePort;
    MI_SYS_WindowRect_t stPortPositionInfo;
};

typedef struct PortPosition_s MI_VPE_PortPosition_t;

struct SkipFrame_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_U32 u32SkipFrameNum;
};

typedef struct SkipFrame_s MI_VPE_SkipFrame_t;

struct AllocIspData_s
{
    MI_U32 u32Size;
    void *pUserVirAddr;
};

typedef struct AllocIspData_s MI_VPE_AllocIspData_t;

struct FreeIspData_s
{
    void *pUserVirAddr;
};

typedef struct FreeIspData_s MI_VPE_FreeIspData_t;

struct IspApiData_s
{
    MI_VPE_IspApiHeader_t stIspApiDataHeader;
    void *pVirData;
};

typedef struct IspApiData_s MI_VPE_IspApiData_t;

struct SetConfig_s
{
    MI_VPE_CHANNEL chnId;
    void *pConfAddr;
    MI_U32 u32Size;
};

typedef struct SetConfig_s MI_VPE_SetConfig_t;

#endif
