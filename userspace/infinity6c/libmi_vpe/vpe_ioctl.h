#ifndef _VPE_IOCTL_H_
#define _VPE_IOCTL_H_

#include "mi_common_datatype.h"
#include "mi_vpe_datatype.h"

typedef struct MI_VPE_Ioctl_ChnAttr_s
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
    MI_BOOL bEnLdc;
    MI_U32 u32ChnPortMode;
    MI_U32 u32ChannelNum;
    MI_U32 u32SensorBindMask;
    MI_U32 u32Sync3AType;
    MI_BOOL bForceOutputBufBeforeLDC;
} MI_VPE_Ioctl_ChnAttr_t;

typedef struct CreateChannel_s
{
    MI_VPE_CHANNEL VpeCh;
    MI_VPE_Ioctl_ChnAttr_t stVpeChAttr;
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

#endif
