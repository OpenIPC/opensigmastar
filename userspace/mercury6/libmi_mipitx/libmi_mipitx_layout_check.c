#define __KERNEL__
#include "mi_common_datatype.h"
#undef __KERNEL__
#include <stddef.h>
#include "mi_syscall.h"
#include "mipitx_ioctl.h"
#define CHECK_SIZE(t, n) typedef char __attribute__((unused)) __CONCAT(sz_, __LINE__)[(sizeof(t) == (n)) ? 1 : -1]
#define CHECK_OFF(t, m, n) typedef char __attribute__((unused)) __CONCAT(of_, __LINE__)[(offsetof(t, m) == (n)) ? 1 : -1]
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
CHECK_SIZE(struct MI_Mipitx_ChannelAttr_s, 32);
CHECK_OFF(struct MI_Mipitx_ChannelAttr_s, u32Chnid, 0);
CHECK_OFF(struct MI_Mipitx_ChannelAttr_s, stChnAttr, 4);
CHECK_SIZE(MI_Mipitx_ChannelAttr_t, 32);
CHECK_OFF(MI_Mipitx_ChannelAttr_t, u32Chnid, 0);
CHECK_OFF(MI_Mipitx_ChannelAttr_t, stChnAttr, 4);
CHECK_SIZE(struct MI_Mipitx_TimingConfig_s, 16);
CHECK_OFF(struct MI_Mipitx_TimingConfig_s, u32Chnid, 0);
CHECK_OFF(struct MI_Mipitx_TimingConfig_s, stMipitxTiming, 4);
CHECK_SIZE(MI_Mipitx_TimingConfig_t, 16);
CHECK_OFF(MI_Mipitx_TimingConfig_t, u32Chnid, 0);
CHECK_OFF(MI_Mipitx_TimingConfig_t, stMipitxTiming, 4);
}
