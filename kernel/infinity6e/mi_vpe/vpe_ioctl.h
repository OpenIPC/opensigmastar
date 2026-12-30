#ifndef _VPE_IOCTL_H_
#define _VPE_IOCTL_H_

#include <linux/ioctl.h>
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_vpe_datatype.h"

struct MI_VPE_Ioctl_ChnAttr_s
{
    MI_U16 u16MaxW;
    MI_U16 u16MaxH;
    MI_SYS_PixelFormat_e ePixFmt;
    MI_VPE_HDRType_e eHDRType;
    MI_BOOL bNrEn;
    MI_BOOL bEdgeEn;
    MI_BOOL bEsEn;
    MI_BOOL bContrastEn;
    MI_BOOL bUvInvert;
    MI_BOOL bRotation;
    MI_VPE_RunningMode_e eRunningMode;
    MI_VPE_IspInitPara_t tIspInitPara;
    MI_VPE_LdcAttr_t stLdcAttr;
    MI_BOOL bEnLdc;
    MI_U32 u32ChnPortMode;
    MI_U32 u32ChannelNum;
    MI_U32 u32SensorBindMask;
    MI_U32 u32Sync3AType;
    MI_BOOL bForceOutputBufBeforeLDC;
};

typedef struct MI_VPE_Ioctl_ChnAttr_s MI_VPE_Ioctl_ChnAttr_t;

struct CreateChannel_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_VPE_Ioctl_ChnAttr_t stVpeChAttr;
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

struct GetSubChnId_s
{
    MI_VPE_CHANNEL VpeMainChn;
    MI_VPE_SensorChannel_e eSensorBindId;
    MI_VPE_CHANNEL VpeSubChn;
};

typedef struct GetSubChnId_s MI_VPE_GetSubChnId_t;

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

struct SetBatchViewConfig_s
{
    MI_VPE_CHANNEL chnId;
    MI_VPE_LdcConfig_t *pstViewCfg;
    MI_U32 u32CfgNum;
};

typedef struct SetBatchViewConfig_s MI_VPE_SetBatchViewConfig_t;

struct LoadZoomTable_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_VPE_PORT VpePort;
    MI_U32 u32EntryNum;
    MI_VPE_ZoomEntry_t *pVirTableAddr;
};

typedef struct LoadZoomTable_s MI_VPE_LoadZoomTable_t;

struct StartZoomTable_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_VPE_PORT VpePort;
    MI_VPE_ZoomAttr_t stZoomAttr;
};

typedef struct StartZoomTable_s MI_VPE_StartZoomTable_t;

struct StopZoomTable_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_VPE_PORT VpePort;
};

typedef struct StopZoomTable_s MI_VPE_StopZoomTable_t;

struct GetZoomAttr_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_VPE_PORT VpePort;
    MI_VPE_ZoomAttr_t stZoomAttr;
};

typedef struct GetZoomAttr_s MI_VPE_GetZoomAttr_t;

#define MI_VPE_CMD_CREATE_CHANNEL              _IOW('i', 0, MI_VPE_CreateChannel_t)
#define MI_VPE_CMD_CREATE_MULTI_CHANNEL_STITCH _IOW('i', 0, MI_VPE_CreateChannel_t)
#define MI_VPE_CMD_DESTROY_CHANNEL             _IOW('i', 1, MI_VPE_CHANNEL)
#define MI_VPE_CMD_GET_CHANNEL_ATTR            _IOWR('i', 2, MI_VPE_GetChannelAttr_t)
#define MI_VPE_CMD_SET_CHANNEL_ATTR            _IOW('i', 3, MI_VPE_SetChannelAttr_t)
#define MI_VPE_CMD_START_CHANNEL               _IOW('i', 4, MI_VPE_CHANNEL)
#define MI_VPE_CMD_STOP_CHANNEL                _IOW('i', 5, MI_VPE_CHANNEL)
#define MI_VPE_CMD_SET_CHANNEL_PARAM           _IOW('i', 6, MI_VPE_SetChannelParam_t)
#define MI_VPE_CMD_GET_CHANNEL_PARAM           _IOWR('i', 7, MI_VPE_GetChannelParam_t)
#define MI_VPE_CMD_SET_CHANNEL_CROP            _IOW('i', 8, MI_VPE_SetChannelCrop_t)
#define MI_VPE_CMD_GET_CHANNEL_CROP            _IOWR('i', 9, MI_VPE_GetChannelCrop_t)
#define MI_VPE_CMD_GET_CHANNEL_REGION_LUMA     _IOWR('i', 10, MI_VPE_GetChannelRegionLuma_t)
#define MI_VPE_CMD_SET_CHANNEL_ROTATION        _IOW('i', 11, MI_VPE_SetChannelRotation_t)
#define MI_VPE_CMD_GET_CHANNEL_ROTATION        _IOWR('i', 12, MI_VPE_GetChannelRotation_t)
#define MI_VPE_CMD_GET_SUB_CHNID              _IOWR('i', 13, MI_VPE_GetSubChnId_t)
#define MI_VPE_CMD_ENABLE_PORT                 _IOW('i', 14, MI_VPE_EnablePort_t)
#define MI_VPE_CMD_DISABLE_PORT                _IOW('i', 15, MI_VPE_DisablePort_t)
#define MI_VPE_CMD_SET_PORT_MODE               _IOW('i', 16, MI_VPE_SetPortMode_t)
#define MI_VPE_CMD_GET_PORT_MODE               _IOWR('i', 17, MI_VPE_GetPortMode_t)
#define MI_VPE_CMD_SET_PORT_CROP               _IOW('i', 18, MI_VPE_SetPortCrop_t)
#define MI_VPE_CMD_GET_PORT_CROP               _IOWR('i', 19, MI_VPE_GetPortCrop_t)
#define MI_VPE_CMD_SET_PORT_SHOW_POSITION      _IOW('i', 20, MI_VPE_PortPosition_t)
#define MI_VPE_CMD_GET_PORT_SHOW_POSITION      _IOWR('i', 21, MI_VPE_PortPosition_t)
#define MI_VPE_CMD_SET_ISP_API_DATA            _IOW('i', 22, MI_VPE_IspApiData_t)
#define MI_VPE_CMD_GET_ISP_API_DATA            _IOW('i', 23, MI_VPE_IspApiData_t)
#define MI_VPE_CMD_SKIP_FRAME                  _IOW('i', 24, MI_VPE_SkipFrame_t)
#define MI_VPE_CMD_ALLOC_ISP_DATA_BUF          _IOWR('i', 25, MI_VPE_AllocIspData_t)
#define MI_VPE_CMD_FREE_ISP_DATA_BUF           _IOW('i', 26, MI_VPE_FreeIspData_t)
#define MI_VPE_CMD_LDC_BEG_VIEW_CONFIG         _IOW('i', 27, MI_VPE_CHANNEL)
#define MI_VPE_CMD_LDC_END_VIEW_CONFIG         _IOW('i', 28, MI_VPE_CHANNEL)
#define MI_VPE_CMD_LDC_SET_VIEW_CONFIG         _IOW('i', 29, MI_VPE_SetConfig_t)
#define MI_VPE_CMD_CALL_BACK_TASK_REGISTER     _IOW('i', 30, MI_VPE_CallBackParam_t)
#define MI_VPE_CMD_CALL_BACK_TASK_UNREGISTER   _IOW('i', 31, MI_VPE_CallBackParam_t)
#define MI_VPE_CMD_LOAD_PORT_ZOOM_TABLE        _IOW('i', 32, MI_VPE_LoadZoomTable_t)
#define MI_VPE_CMD_START_PORT_ZOOM             _IOW('i', 33, MI_VPE_StartZoomTable_t)
#define MI_VPE_CMD_STOP_PORT_ZOOM              _IOW('i', 34, MI_VPE_StopZoomTable_t)
#define MI_VPE_CMD_GET_PORT_CUR_ZOOM_ATTR      _IOWR('i', 35, MI_VPE_GetZoomAttr_t)
#define MI_VPE_CMD_ENABLE_INPUT_PORT           _IOW('i', 36, MI_VPE_EnablePort_t)
#define MI_VPE_CMD_DISABLE_INPUT_PORT          _IOW('i', 37, MI_VPE_DisablePort_t)
#define MI_VPE_CMD_LDC_SET_BATCH_VIEW_CONFIG   _IOW('i', 38, MI_VPE_SetBatchViewConfig_t)

#endif
