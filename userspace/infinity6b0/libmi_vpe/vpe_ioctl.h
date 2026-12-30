#ifndef _VPE_IOCTL_H_
#define _VPE_IOCTL_H_

#include <sys/ioctl.h>

typedef struct CreateChannel_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_VPE_ChannelAttr_t stVpeChAttr;
} MI_VPE_CreateChannel_t;

typedef struct GetChannelAttr_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_VPE_ChannelAttr_t stVpeChAttr;
} MI_VPE_GetChannelAttr_t;

typedef struct SetChannelAttr_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_VPE_ChannelAttr_t stVpeChAttr;
} MI_VPE_SetChannelAttr_t;

typedef struct SetChannelParam_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_VPE_ChannelPara_t stVpeParam;
} MI_VPE_SetChannelParam_t;

typedef struct GetChannelParam_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_VPE_ChannelPara_t stVpeParam;
} MI_VPE_GetChannelParam_t;

typedef struct SetChannelCrop_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_SYS_WindowRect_t stCropInfo;
} MI_VPE_SetChannelCrop_t;

typedef struct GetChannelCrop_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_SYS_WindowRect_t stCropInfo;
} MI_VPE_GetChannelCrop_t;

typedef struct GetChannelRegionLuma_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_SYS_WindowRect_t astWinRect[6];
    MI_U32 u32RegionNum;
    MI_U32 au32LumaData[6];
    MI_S32 s32MilliSec;
} MI_VPE_GetChannelRegionLuma_t;

typedef struct SetChannelRotation_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_SYS_Rotate_e eType;
} MI_VPE_SetChannelRotation_t;

typedef struct GetChannelRotation_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_SYS_Rotate_e Type;
} MI_VPE_GetChannelRotation_t;

typedef struct EnablePort_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_VPE_PORT VpePort;
} MI_VPE_EnablePort_t;

typedef struct DisablePort_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_VPE_PORT VpePort;
} MI_VPE_DisablePort_t;

typedef struct SetPortMode_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_VPE_PORT VpePort;
    MI_VPE_PortMode_t stVpeMode;
} MI_VPE_SetPortMode_t;

typedef struct GetPortMode_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_VPE_PORT VpePort;
    MI_VPE_PortMode_t stVpeMode;
} MI_VPE_GetPortMode_t;

typedef struct SetPortCrop_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_VPE_PORT VpePort;
    MI_SYS_WindowRect_t stOutCropInfo;
} MI_VPE_SetPortCrop_t;

typedef struct GetPortCrop_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_VPE_PORT VpePort;
    MI_SYS_WindowRect_t stOutCropInfo;
} MI_VPE_GetPortCrop_t;

typedef struct PortPosition_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_VPE_PORT VpePort;
    MI_SYS_WindowRect_t stPortPositionInfo;
} MI_VPE_PortPosition_t;

typedef struct SkipFrame_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_U32 u32SkipFrameNum;
} MI_VPE_SkipFrame_t;

typedef struct AllocIspData_s
{
    MI_U32 u32Size;
    void *pUserVirAddr;
} MI_VPE_AllocIspData_t;

typedef struct FreeIspData_s
{
    void *pUserVirAddr;
} MI_VPE_FreeIspData_t;

typedef struct IspApiData_s
{
    MI_VPE_IspApiHeader_t stIspApiDataHeader;
    void *pVirData;
} MI_VPE_IspApiData_t;

typedef struct SetConfig_s
{
    MI_VPE_CHANNEL chnId;
    void *pConfAddr;
    MI_U32 u32Size;
} MI_VPE_SetConfig_t;

#define MI_VPE_CREATE_CHANNEL          _IOW('i', 0, MI_VPE_CreateChannel_t)
#define MI_VPE_DESTROY_CHANNEL         _IOW('i', 1, MI_VPE_CHANNEL)
#define MI_VPE_GET_CHANNEL_ATTR        _IOWR('i', 2, MI_VPE_GetChannelAttr_t)
#define MI_VPE_SET_CHANNEL_ATTR        _IOW('i', 3, MI_VPE_SetChannelAttr_t)
#define MI_VPE_START_CHANNEL           _IOW('i', 4, MI_VPE_CHANNEL)
#define MI_VPE_STOP_CHANNEL            _IOW('i', 5, MI_VPE_CHANNEL)
#define MI_VPE_SET_CHANNEL_PARAM       _IOW('i', 6, MI_VPE_SetChannelParam_t)
#define MI_VPE_GET_CHANNEL_PARAM       _IOWR('i', 7, MI_VPE_GetChannelParam_t)
#define MI_VPE_SET_CHANNEL_CROP        _IOW('i', 8, MI_VPE_SetChannelCrop_t)
#define MI_VPE_GET_CHANNEL_CROP        _IOWR('i', 9, MI_VPE_GetChannelCrop_t)
#define MI_VPE_GET_CHANNEL_REGION_LUMA _IOWR('i', 10, MI_VPE_GetChannelRegionLuma_t)
#define MI_VPE_SET_CHANNEL_ROTATION    _IOW('i', 11, MI_VPE_SetChannelRotation_t)
#define MI_VPE_GET_CHANNEL_ROTATION    _IOWR('i', 12, MI_VPE_GetChannelRotation_t)
#define MI_VPE_ENABLE_PORT             _IOW('i', 13, MI_VPE_EnablePort_t)
#define MI_VPE_DISABLE_PORT            _IOW('i', 14, MI_VPE_DisablePort_t)
#define MI_VPE_SET_PORT_MODE           _IOW('i', 15, MI_VPE_SetPortMode_t)
#define MI_VPE_GET_PORT_MODE           _IOWR('i', 16, MI_VPE_GetPortMode_t)
#define MI_VPE_SET_PORT_CROP           _IOW('i', 17, MI_VPE_SetPortCrop_t)
#define MI_VPE_GET_PORT_CROP           _IOWR('i', 18, MI_VPE_GetPortCrop_t)
#define MI_VPE_SET_PORT_SHOW_POSITION  _IOW('i', 19, MI_VPE_PortPosition_t)
#define MI_VPE_GET_PORT_SHOW_POSITION  _IOWR('i', 20, MI_VPE_PortPosition_t)
#define MI_VPE_SET_ISP_API_DATA        _IOW('i', 21, MI_VPE_IspApiData_t)
#define MI_VPE_GET_ISP_API_DATA        _IOW('i', 22, MI_VPE_IspApiData_t)
#define MI_VPE_SKIP_FRAME              _IOW('i', 23, MI_VPE_SkipFrame_t)
#define MI_VPE_ALLOC_ISP_DATA_BUF      _IOWR('i', 24, MI_VPE_AllocIspData_t)
#define MI_VPE_FREE_ISP_DATA_BUF       _IOW('i', 25, MI_VPE_FreeIspData_t)
#define MI_VPE_LDC_BEG_VIEW_CONFIG     _IOW('i', 26, MI_VPE_CHANNEL)
#define MI_VPE_LDC_END_VIEW_CONFIG     _IOW('i', 27, MI_VPE_CHANNEL)
#define MI_VPE_LDC_SET_VIEW_CONFIG     _IOW('i', 28, MI_VPE_SetConfig_t)

#endif
