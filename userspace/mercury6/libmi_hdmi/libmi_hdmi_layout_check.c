#define __KERNEL__
#include "mi_common_datatype.h"
#undef __KERNEL__
#include <stddef.h>
#include "cam_os_wrapper.h"
#include "hdmi_ioctl.h"
#include "mi_print.h"
#include "mi_syscall.h"
#define CHECK_SIZE(t, n) typedef char __attribute__((unused)) __CONCAT(sz_, __LINE__)[(sizeof(t) == (n)) ? 1 : -1]
#define CHECK_OFF(t, m, n) typedef char __attribute__((unused)) __CONCAT(of_, __LINE__)[(offsetof(t, m) == (n)) ? 1 : -1]
#undef __CONCAT
#undef __CONCAT
#define __CONCAT(a, b) __CONCAT2(a, b)
#define __CONCAT2(a, b) a##b
static inline void __layoutcheck(void) {
CHECK_SIZE(struct mi_device_attr_s, 8);
CHECK_OFF(struct mi_device_attr_s, midev_fd, 0);
CHECK_OFF(struct mi_device_attr_s, mipid, 4);
CHECK_SIZE(mi_device_attr_t, 8);
CHECK_OFF(mi_device_attr_t, midev_fd, 0);
CHECK_OFF(mi_device_attr_t, mipid, 4);
CHECK_SIZE(struct MI_HDMI_SetAttr_s, 48);
CHECK_OFF(struct MI_HDMI_SetAttr_s, eHdmi, 0);
CHECK_OFF(struct MI_HDMI_SetAttr_s, stAttr, 4);
CHECK_SIZE(MI_HDMI_SetAttr_t, 48);
CHECK_OFF(MI_HDMI_SetAttr_t, eHdmi, 0);
CHECK_OFF(MI_HDMI_SetAttr_t, stAttr, 4);
CHECK_SIZE(struct MI_HDMI_GetAttr_s, 48);
CHECK_OFF(struct MI_HDMI_GetAttr_s, eHdmi, 0);
CHECK_OFF(struct MI_HDMI_GetAttr_s, stAttr, 4);
CHECK_SIZE(MI_HDMI_GetAttr_t, 48);
CHECK_OFF(MI_HDMI_GetAttr_t, eHdmi, 0);
CHECK_OFF(MI_HDMI_GetAttr_t, stAttr, 4);
CHECK_SIZE(struct MI_HDMI_SetAvMute_s, 8);
CHECK_OFF(struct MI_HDMI_SetAvMute_s, eHdmi, 0);
CHECK_OFF(struct MI_HDMI_SetAvMute_s, bAvMute, 4);
CHECK_SIZE(MI_HDMI_SetAvMute_t, 8);
CHECK_OFF(MI_HDMI_SetAvMute_t, eHdmi, 0);
CHECK_OFF(MI_HDMI_SetAvMute_t, bAvMute, 4);
CHECK_SIZE(struct MI_HDMI_FroceGetEdid_s, 524);
CHECK_OFF(struct MI_HDMI_FroceGetEdid_s, eHdmi, 0);
CHECK_OFF(struct MI_HDMI_FroceGetEdid_s, stEdidData, 4);
CHECK_SIZE(MI_HDMI_FroceGetEdid_t, 524);
CHECK_OFF(MI_HDMI_FroceGetEdid_t, eHdmi, 0);
CHECK_OFF(MI_HDMI_FroceGetEdid_t, stEdidData, 4);
CHECK_SIZE(struct MI_HDMI_SetInfoFrame_s, 44);
CHECK_OFF(struct MI_HDMI_SetInfoFrame_s, eHdmi, 0);
CHECK_OFF(struct MI_HDMI_SetInfoFrame_s, stInfoFrame, 4);
CHECK_SIZE(MI_HDMI_SetInfoFrame_t, 44);
CHECK_OFF(MI_HDMI_SetInfoFrame_t, eHdmi, 0);
CHECK_OFF(MI_HDMI_SetInfoFrame_t, stInfoFrame, 4);
CHECK_SIZE(struct MI_HDMI_GetInfoFrame_s, 48);
CHECK_OFF(struct MI_HDMI_GetInfoFrame_s, eHdmi, 0);
CHECK_OFF(struct MI_HDMI_GetInfoFrame_s, eInfoFrameType, 4);
CHECK_OFF(struct MI_HDMI_GetInfoFrame_s, stInfoFrame, 8);
CHECK_SIZE(MI_HDMI_GetInfoFrame_t, 48);
CHECK_OFF(MI_HDMI_GetInfoFrame_t, eHdmi, 0);
CHECK_OFF(MI_HDMI_GetInfoFrame_t, eInfoFrameType, 4);
CHECK_OFF(MI_HDMI_GetInfoFrame_t, stInfoFrame, 8);
CHECK_SIZE(struct MI_HDMI_SetAnalogDrvCurrent_s, 16);
CHECK_OFF(struct MI_HDMI_SetAnalogDrvCurrent_s, eHdmi, 0);
CHECK_OFF(struct MI_HDMI_SetAnalogDrvCurrent_s, stAnalogDrvCurrent, 4);
CHECK_SIZE(MI_HDMI_SetAnalogDrvCurrent_t, 16);
CHECK_OFF(MI_HDMI_SetAnalogDrvCurrent_t, eHdmi, 0);
CHECK_OFF(MI_HDMI_SetAnalogDrvCurrent_t, stAnalogDrvCurrent, 4);
CHECK_SIZE(struct MI_HDMI_IsSupportTiming_s, 12);
CHECK_OFF(struct MI_HDMI_IsSupportTiming_s, eHdmi, 0);
CHECK_OFF(struct MI_HDMI_IsSupportTiming_s, eTiming, 4);
CHECK_OFF(struct MI_HDMI_IsSupportTiming_s, bSupport, 8);
CHECK_SIZE(MI_HDMI_IsSupportTiming_t, 12);
CHECK_OFF(MI_HDMI_IsSupportTiming_t, eHdmi, 0);
CHECK_OFF(MI_HDMI_IsSupportTiming_t, eTiming, 4);
CHECK_OFF(MI_HDMI_IsSupportTiming_t, bSupport, 8);
}
