#include <stddef.h>
#include "ldc_ioctl.h"
#include "mi_print.h"
#include "mi_syscall.h"
#define CHECK_SIZE(t, n) typedef char __attribute__((unused)) LC_CONCAT(sz_, __LINE__)[(sizeof(t) == (n)) ? 1 : -1]
#define CHECK_OFF(t, m, n) typedef char __attribute__((unused)) LC_CONCAT(of_, __LINE__)[(offsetof(t, m) == (n)) ? 1 : -1]
#define LC_CONCAT(a, b) LC_CONCAT2(a, b)
#define LC_CONCAT2(a, b) a##b
static inline void __layoutcheck(void) {
CHECK_SIZE(struct mi_device_attr_s, 8);
CHECK_OFF(struct mi_device_attr_s, midev_fd, 0);
CHECK_OFF(struct mi_device_attr_s, mipid, 4);
CHECK_SIZE(mi_device_attr_t, 8);
CHECK_OFF(mi_device_attr_t, midev_fd, 0);
CHECK_OFF(mi_device_attr_t, mipid, 4);
CHECK_SIZE(struct MI_LDC_CreateDevice_s, 4);
CHECK_OFF(struct MI_LDC_CreateDevice_s, devId, 0);
CHECK_SIZE(MI_LDC_CreateDevice_t, 4);
CHECK_OFF(MI_LDC_CreateDevice_t, devId, 0);
CHECK_SIZE(struct MI_LDC_CreateChannel_s, 84);
CHECK_OFF(struct MI_LDC_CreateChannel_s, devId, 0);
CHECK_OFF(struct MI_LDC_CreateChannel_s, chnId, 4);
CHECK_OFF(struct MI_LDC_CreateChannel_s, stChnnAttr, 8);
CHECK_SIZE(MI_LDC_CreateChannel_t, 84);
CHECK_OFF(MI_LDC_CreateChannel_t, devId, 0);
CHECK_OFF(MI_LDC_CreateChannel_t, chnId, 4);
CHECK_OFF(MI_LDC_CreateChannel_t, stChnnAttr, 8);
CHECK_SIZE(struct MI_LDC_DestroyChannel_s, 8);
CHECK_OFF(struct MI_LDC_DestroyChannel_s, devId, 0);
CHECK_OFF(struct MI_LDC_DestroyChannel_s, chnId, 4);
CHECK_SIZE(MI_LDC_DestroyChannel_t, 8);
CHECK_OFF(MI_LDC_DestroyChannel_t, devId, 0);
CHECK_OFF(MI_LDC_DestroyChannel_t, chnId, 4);
CHECK_SIZE(struct MI_LDC_SetOutputPortAttr_s, 16);
CHECK_OFF(struct MI_LDC_SetOutputPortAttr_s, devId, 0);
CHECK_OFF(struct MI_LDC_SetOutputPortAttr_s, chnId, 4);
CHECK_OFF(struct MI_LDC_SetOutputPortAttr_s, stSetOutputAttr, 8);
CHECK_SIZE(MI_LDC_SetOutputPortAttr_t, 16);
CHECK_OFF(MI_LDC_SetOutputPortAttr_t, devId, 0);
CHECK_OFF(MI_LDC_SetOutputPortAttr_t, chnId, 4);
CHECK_OFF(MI_LDC_SetOutputPortAttr_t, stSetOutputAttr, 8);
CHECK_SIZE(struct MI_LDC_GetOutputPortAttr_s, 16);
CHECK_OFF(struct MI_LDC_GetOutputPortAttr_s, devId, 0);
CHECK_OFF(struct MI_LDC_GetOutputPortAttr_s, chnId, 4);
CHECK_OFF(struct MI_LDC_GetOutputPortAttr_s, stGetOutputAttr, 8);
CHECK_SIZE(MI_LDC_GetOutputPortAttr_t, 16);
CHECK_OFF(MI_LDC_GetOutputPortAttr_t, devId, 0);
CHECK_OFF(MI_LDC_GetOutputPortAttr_t, chnId, 4);
CHECK_OFF(MI_LDC_GetOutputPortAttr_t, stGetOutputAttr, 8);
CHECK_SIZE(struct MI_LDC_StartChannel_s, 8);
CHECK_OFF(struct MI_LDC_StartChannel_s, devId, 0);
CHECK_OFF(struct MI_LDC_StartChannel_s, chnId, 4);
CHECK_SIZE(MI_LDC_StartChannel_t, 8);
CHECK_OFF(MI_LDC_StartChannel_t, devId, 0);
CHECK_OFF(MI_LDC_StartChannel_t, chnId, 4);
CHECK_SIZE(struct MI_LDC_StopChannel_s, 8);
CHECK_OFF(struct MI_LDC_StopChannel_s, devId, 0);
CHECK_OFF(struct MI_LDC_StopChannel_s, chnId, 4);
CHECK_SIZE(MI_LDC_StopChannel_t, 8);
CHECK_OFF(MI_LDC_StopChannel_t, devId, 0);
CHECK_OFF(MI_LDC_StopChannel_t, chnId, 4);
CHECK_SIZE(struct MI_LDC_SetChnParam_s, 76);
CHECK_OFF(struct MI_LDC_SetChnParam_s, devId, 0);
CHECK_OFF(struct MI_LDC_SetChnParam_s, chnId, 4);
CHECK_OFF(struct MI_LDC_SetChnParam_s, stChnParam, 8);
CHECK_SIZE(MI_LDC_SetChnParam_t, 76);
CHECK_OFF(MI_LDC_SetChnParam_t, devId, 0);
CHECK_OFF(MI_LDC_SetChnParam_t, chnId, 4);
CHECK_OFF(MI_LDC_SetChnParam_t, stChnParam, 8);
CHECK_SIZE(struct MI_LDC_DoLutDirectTask_s, 168);
CHECK_OFF(struct MI_LDC_DoLutDirectTask_s, devId, 0);
CHECK_OFF(struct MI_LDC_DoLutDirectTask_s, chnId, 4);
CHECK_OFF(struct MI_LDC_DoLutDirectTask_s, stLutTask, 8);
CHECK_SIZE(MI_LDC_DoLutDirectTask_t, 168);
CHECK_OFF(MI_LDC_DoLutDirectTask_t, devId, 0);
CHECK_OFF(MI_LDC_DoLutDirectTask_t, chnId, 4);
CHECK_OFF(MI_LDC_DoLutDirectTask_t, stLutTask, 8);
CHECK_SIZE(MI_LDC_CreateChannelV2_t, 92);
CHECK_SIZE(MI_LDC_SetChnParamV2_t, 80);
CHECK_SIZE(MI_LDC_GetChnAttrV2_t, 92);
CHECK_SIZE(struct MI_LDC_IoctlModuleInfo_s, 2);
CHECK_OFF(struct MI_LDC_IoctlModuleInfo_s, u16DevUseCnt, 0);
CHECK_SIZE(MI_LDC_IoctlModuleInfo_t, 2);
CHECK_OFF(MI_LDC_IoctlModuleInfo_t, u16DevUseCnt, 0);
}
