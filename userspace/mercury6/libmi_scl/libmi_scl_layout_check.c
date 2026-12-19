#include <stddef.h>
#include "mi_syscall.h"
#include "scl_ioctl.h"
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
CHECK_SIZE(struct MI_SCL_IoctlDevAttr_s, 8);
CHECK_OFF(struct MI_SCL_IoctlDevAttr_s, DevId, 0);
CHECK_OFF(struct MI_SCL_IoctlDevAttr_s, stDevAttr, 4);
CHECK_SIZE(MI_SCL_IoctlDevAttr_t, 8);
CHECK_OFF(MI_SCL_IoctlDevAttr_t, DevId, 0);
CHECK_OFF(MI_SCL_IoctlDevAttr_t, stDevAttr, 4);
CHECK_SIZE(struct MI_SCL_IoctlChnAttr_s, 12);
CHECK_OFF(struct MI_SCL_IoctlChnAttr_s, DevId, 0);
CHECK_OFF(struct MI_SCL_IoctlChnAttr_s, ChnId, 4);
CHECK_OFF(struct MI_SCL_IoctlChnAttr_s, stChAttr, 8);
CHECK_SIZE(MI_SCL_IoctlChnAttr_t, 12);
CHECK_OFF(MI_SCL_IoctlChnAttr_t, DevId, 0);
CHECK_OFF(MI_SCL_IoctlChnAttr_t, ChnId, 4);
CHECK_OFF(MI_SCL_IoctlChnAttr_t, stChAttr, 8);
CHECK_SIZE(struct MI_SCL_IoctlDevChnId_s, 8);
CHECK_OFF(struct MI_SCL_IoctlDevChnId_s, DevId, 0);
CHECK_OFF(struct MI_SCL_IoctlDevChnId_s, ChnId, 4);
CHECK_SIZE(MI_SCL_IoctlDevChnId_t, 8);
CHECK_OFF(MI_SCL_IoctlDevChnId_t, DevId, 0);
CHECK_OFF(MI_SCL_IoctlDevChnId_t, ChnId, 4);
CHECK_SIZE(struct MI_SCL_IoctlInputPortCrop_s, 16);
CHECK_OFF(struct MI_SCL_IoctlInputPortCrop_s, DevId, 0);
CHECK_OFF(struct MI_SCL_IoctlInputPortCrop_s, ChnId, 4);
CHECK_OFF(struct MI_SCL_IoctlInputPortCrop_s, stCropInfo, 8);
CHECK_SIZE(MI_SCL_IoctlInputPortCrop_t, 16);
CHECK_OFF(MI_SCL_IoctlInputPortCrop_t, DevId, 0);
CHECK_OFF(MI_SCL_IoctlInputPortCrop_t, ChnId, 4);
CHECK_OFF(MI_SCL_IoctlInputPortCrop_t, stCropInfo, 8);
CHECK_SIZE(struct MI_SCL_IoctlChnParam_s, 12);
CHECK_OFF(struct MI_SCL_IoctlChnParam_s, DevId, 0);
CHECK_OFF(struct MI_SCL_IoctlChnParam_s, ChnId, 4);
CHECK_OFF(struct MI_SCL_IoctlChnParam_s, stChnParam, 8);
CHECK_SIZE(MI_SCL_IoctlChnParam_t, 12);
CHECK_OFF(MI_SCL_IoctlChnParam_t, DevId, 0);
CHECK_OFF(MI_SCL_IoctlChnParam_t, ChnId, 4);
CHECK_OFF(MI_SCL_IoctlChnParam_t, stChnParam, 8);
CHECK_SIZE(struct MI_SCL_DevChnPortId_s, 12);
CHECK_OFF(struct MI_SCL_DevChnPortId_s, DevId, 0);
CHECK_OFF(struct MI_SCL_DevChnPortId_s, ChnId, 4);
CHECK_OFF(struct MI_SCL_DevChnPortId_s, PortId, 8);
CHECK_SIZE(MI_SCL_DevChnPortId_t, 12);
CHECK_OFF(MI_SCL_DevChnPortId_t, DevId, 0);
CHECK_OFF(MI_SCL_DevChnPortId_t, ChnId, 4);
CHECK_OFF(MI_SCL_DevChnPortId_t, PortId, 8);
CHECK_SIZE(struct MI_SCL_IoctlSetOutputPortParam_s, 36);
CHECK_OFF(struct MI_SCL_IoctlSetOutputPortParam_s, stDevChnPortId, 0);
CHECK_OFF(struct MI_SCL_IoctlSetOutputPortParam_s, stOutputParam, 12);
CHECK_SIZE(MI_SCL_IoctlSetOutputPortParam_t, 36);
CHECK_OFF(MI_SCL_IoctlSetOutputPortParam_t, stDevChnPortId, 0);
CHECK_OFF(MI_SCL_IoctlSetOutputPortParam_t, stOutputParam, 12);
CHECK_SIZE(struct MI_SCL_StretchBuff_s, 112);
CHECK_OFF(struct MI_SCL_StretchBuff_s, stSrcBuf, 0);
CHECK_OFF(struct MI_SCL_StretchBuff_s, stSrcCrop, 48);
CHECK_OFF(struct MI_SCL_StretchBuff_s, stDstBuf, 56);
CHECK_OFF(struct MI_SCL_StretchBuff_s, eFilterType, 104);
CHECK_SIZE(MI_SCL_StretchBuff_t, 112);
CHECK_OFF(MI_SCL_StretchBuff_t, stSrcBuf, 0);
CHECK_OFF(MI_SCL_StretchBuff_t, stSrcCrop, 48);
CHECK_OFF(MI_SCL_StretchBuff_t, stDstBuf, 56);
CHECK_OFF(MI_SCL_StretchBuff_t, eFilterType, 104);
CHECK_SIZE(struct MI_SCL_IoctlModuleInfo_s, 2);
CHECK_OFF(struct MI_SCL_IoctlModuleInfo_s, u16DevUseCnt, 0);
CHECK_SIZE(MI_SCL_IoctlModuleInfo_t, 2);
CHECK_OFF(MI_SCL_IoctlModuleInfo_t, u16DevUseCnt, 0);
}
