#ifndef _MI_HDMI_IMPL_H_
#define _MI_HDMI_IMPL_H_

#include "mi_hdmi_datatype.h"
#include "hdmi_ioctl.h"

MI_BOOL MI_HDMI_TryLock(void);
void MI_HDMI_Unlock(void);

MI_BOOL MI_HDMI_SupportTimimg(MI_HDMI_TimingType_e eTimingType);

MI_S32 MI_HDMI_IMPL_Init(void);
MI_S32 MI_HDMI_IMPL_DeInit(void);
MI_S32 MI_HDMI_IMPL_Open(MI_HDMI_DeviceId_e eHdmi);
MI_S32 MI_HDMI_IMPL_Close(MI_HDMI_DeviceId_e eHdmi);
MI_S32 MI_HDMI_IMPL_SetAnalogDrvCurrent(MI_HDMI_DeviceId_e eHdmi, MI_HDMI_AnalogDrvCurrentPd_t *pstAnalogDrvCurrent);
MI_S32 MI_HDMI_IMPL_SetAttr(MI_HDMI_DeviceId_e eHdmi, MI_HDMI_Attr_t *pstAttr);
MI_S32 MI_HDMI_IMPL_GetAttr(MI_HDMI_DeviceId_e eHdmi, MI_HDMI_Attr_t *pstAttr);
MI_S32 MI_HDMI_IMPL_Start(MI_HDMI_DeviceId_e eHdmi);
MI_S32 MI_HDMI_IMPL_Stop(MI_HDMI_DeviceId_e eHdmi);
MI_S32 MI_HDMI_IMPL_SetAvMute(MI_HDMI_DeviceId_e eHdmi, MI_BOOL bAvMute);
MI_S32 MI_HDMI_IMPL_ForceGetEdid(MI_HDMI_DeviceId_e eHdmi, MI_HDMI_Edid_t *pstEdidData);
MI_S32 MI_HDMI_IMPL_SetInfoFrame(MI_HDMI_DeviceId_e eHdmi, MI_HDMI_InfoFrame_t *pstInfoFrame);
MI_S32 MI_HDMI_IMPL_GetInfoFrame(MI_HDMI_DeviceId_e eHdmi, MI_HDMI_InfoFrameType_e eInfoFrameType, MI_HDMI_InfoFrame_t *pstInfoFrame);

#endif
