#define __KERNEL__
#include "mi_common_datatype.h"
#undef __KERNEL__
#include <stddef.h>
#include "mi_syscall.h"
#include "vdisp_ioctl.h"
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
CHECK_SIZE(struct MI_VDISP_SetOutputPortAttr_s, 40);
CHECK_OFF(struct MI_VDISP_SetOutputPortAttr_s, DevId, 0);
CHECK_OFF(struct MI_VDISP_SetOutputPortAttr_s, PortId, 4);
CHECK_OFF(struct MI_VDISP_SetOutputPortAttr_s, stOutputPortAttr, 8);
CHECK_SIZE(MI_VDISP_SetOutputPortAttr_t, 40);
CHECK_OFF(MI_VDISP_SetOutputPortAttr_t, DevId, 0);
CHECK_OFF(MI_VDISP_SetOutputPortAttr_t, PortId, 4);
CHECK_OFF(MI_VDISP_SetOutputPortAttr_t, stOutputPortAttr, 8);
CHECK_SIZE(struct MI_VDISP_GetOutputPortAttr_s, 40);
CHECK_OFF(struct MI_VDISP_GetOutputPortAttr_s, DevId, 0);
CHECK_OFF(struct MI_VDISP_GetOutputPortAttr_s, PortId, 4);
CHECK_OFF(struct MI_VDISP_GetOutputPortAttr_s, stOutputPortAttr, 8);
CHECK_SIZE(MI_VDISP_GetOutputPortAttr_t, 40);
CHECK_OFF(MI_VDISP_GetOutputPortAttr_t, DevId, 0);
CHECK_OFF(MI_VDISP_GetOutputPortAttr_t, PortId, 4);
CHECK_OFF(MI_VDISP_GetOutputPortAttr_t, stOutputPortAttr, 8);
CHECK_SIZE(struct MI_VDISP_SetInputChnAttr_s, 28);
CHECK_OFF(struct MI_VDISP_SetInputChnAttr_s, DevId, 0);
CHECK_OFF(struct MI_VDISP_SetInputChnAttr_s, ChnId, 4);
CHECK_OFF(struct MI_VDISP_SetInputChnAttr_s, stInputChnAttr, 8);
CHECK_SIZE(MI_VDISP_SetInputChnAttr_t, 28);
CHECK_OFF(MI_VDISP_SetInputChnAttr_t, DevId, 0);
CHECK_OFF(MI_VDISP_SetInputChnAttr_t, ChnId, 4);
CHECK_OFF(MI_VDISP_SetInputChnAttr_t, stInputChnAttr, 8);
CHECK_SIZE(struct MI_VDISP_GetInputChnAttr_s, 28);
CHECK_OFF(struct MI_VDISP_GetInputChnAttr_s, DevId, 0);
CHECK_OFF(struct MI_VDISP_GetInputChnAttr_s, ChnId, 4);
CHECK_OFF(struct MI_VDISP_GetInputChnAttr_s, stInputChnAttr, 8);
CHECK_SIZE(MI_VDISP_GetInputChnAttr_t, 28);
CHECK_OFF(MI_VDISP_GetInputChnAttr_t, DevId, 0);
CHECK_OFF(MI_VDISP_GetInputChnAttr_t, ChnId, 4);
CHECK_OFF(MI_VDISP_GetInputChnAttr_t, stInputChnAttr, 8);
CHECK_SIZE(struct MI_VDISP_EnableInputChn_s, 8);
CHECK_OFF(struct MI_VDISP_EnableInputChn_s, DevId, 0);
CHECK_OFF(struct MI_VDISP_EnableInputChn_s, ChnId, 4);
CHECK_SIZE(MI_VDISP_EnableInputChn_t, 8);
CHECK_OFF(MI_VDISP_EnableInputChn_t, DevId, 0);
CHECK_OFF(MI_VDISP_EnableInputChn_t, ChnId, 4);
CHECK_SIZE(struct MI_VDISP_DisableInputChn_s, 8);
CHECK_OFF(struct MI_VDISP_DisableInputChn_s, DevId, 0);
CHECK_OFF(struct MI_VDISP_DisableInputChn_s, ChnId, 4);
CHECK_SIZE(MI_VDISP_DisableInputChn_t, 8);
CHECK_OFF(MI_VDISP_DisableInputChn_t, DevId, 0);
CHECK_OFF(MI_VDISP_DisableInputChn_t, ChnId, 4);
}
