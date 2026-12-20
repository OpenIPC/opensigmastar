#include <stddef.h>
#include "cam_os_wrapper.h"
#include "mi_syscall.h"
#include "rgn_ioctl.h"
#define CHECK_SIZE(t, n) typedef char __attribute__((unused)) LC_CONCAT(sz_, __LINE__)[(sizeof(t) == (n)) ? 1 : -1]
#define CHECK_OFF(t, m, n) typedef char __attribute__((unused)) LC_CONCAT(of_, __LINE__)[(offsetof(t, m) == (n)) ? 1 : -1]
#define LC_CONCAT(a, b) LC_CONCAT2(a, b)
#define LC_CONCAT2(a, b) a##b
static inline void __layoutcheck(void) {
CHECK_SIZE(CamOsTsem_t, 20);
CHECK_OFF(CamOsTsem_t, nPriv, 0);
CHECK_SIZE(struct mi_device_attr_s, 8);
CHECK_OFF(struct mi_device_attr_s, midev_fd, 0);
CHECK_OFF(struct mi_device_attr_s, mipid, 4);
CHECK_SIZE(mi_device_attr_t, 8);
CHECK_OFF(mi_device_attr_t, midev_fd, 0);
CHECK_OFF(mi_device_attr_t, mipid, 4);
CHECK_SIZE(struct MI_RGN_CreatePara_s, 20);
CHECK_OFF(struct MI_RGN_CreatePara_s, hHandle, 0);
CHECK_OFF(struct MI_RGN_CreatePara_s, stRegion, 4);
CHECK_SIZE(MI_RGN_CreatePara_t, 20);
CHECK_OFF(MI_RGN_CreatePara_t, hHandle, 0);
CHECK_OFF(MI_RGN_CreatePara_t, stRegion, 4);
CHECK_SIZE(struct MI_RGN_SetBitMapPara_s, 20);
CHECK_OFF(struct MI_RGN_SetBitMapPara_s, hHandle, 0);
CHECK_OFF(struct MI_RGN_SetBitMapPara_s, stBitmap, 4);
CHECK_SIZE(MI_RGN_SetBitMapPara_t, 20);
CHECK_OFF(MI_RGN_SetBitMapPara_t, hHandle, 0);
CHECK_OFF(MI_RGN_SetBitMapPara_t, stBitmap, 4);
CHECK_SIZE(struct MI_RGN_AttachToChnPara_s, 60);
CHECK_OFF(struct MI_RGN_AttachToChnPara_s, hHandle, 0);
CHECK_OFF(struct MI_RGN_AttachToChnPara_s, stChnPort, 4);
CHECK_OFF(struct MI_RGN_AttachToChnPara_s, stChnAttr, 20);
CHECK_SIZE(MI_RGN_AttachToChnPara_t, 60);
CHECK_OFF(MI_RGN_AttachToChnPara_t, hHandle, 0);
CHECK_OFF(MI_RGN_AttachToChnPara_t, stChnPort, 4);
CHECK_OFF(MI_RGN_AttachToChnPara_t, stChnAttr, 20);
CHECK_SIZE(struct MI_RGN_DetachFromChnPara_s, 20);
CHECK_OFF(struct MI_RGN_DetachFromChnPara_s, hHandle, 0);
CHECK_OFF(struct MI_RGN_DetachFromChnPara_s, stChnPort, 4);
CHECK_SIZE(MI_RGN_DetachFromChnPara_t, 20);
CHECK_OFF(MI_RGN_DetachFromChnPara_t, hHandle, 0);
CHECK_OFF(MI_RGN_DetachFromChnPara_t, stChnPort, 4);
CHECK_SIZE(struct MI_RGN_GetCanvasInfoPara_s, 40);
CHECK_OFF(struct MI_RGN_GetCanvasInfoPara_s, hHandle, 0);
CHECK_OFF(struct MI_RGN_GetCanvasInfoPara_s, stCanvasInfo, 8);
CHECK_SIZE(MI_RGN_GetCanvasInfoPara_t, 40);
CHECK_OFF(MI_RGN_GetCanvasInfoPara_t, hHandle, 0);
CHECK_OFF(MI_RGN_GetCanvasInfoPara_t, stCanvasInfo, 8);
CHECK_SIZE(struct MI_RGN_ScaleRectPara_s, 32);
CHECK_OFF(struct MI_RGN_ScaleRectPara_s, stChnPort, 0);
CHECK_OFF(struct MI_RGN_ScaleRectPara_s, stCanvasSize, 16);
CHECK_OFF(struct MI_RGN_ScaleRectPara_s, stScreenSize, 24);
CHECK_SIZE(MI_RGN_ScaleRectPara_t, 32);
CHECK_OFF(MI_RGN_ScaleRectPara_t, stChnPort, 0);
CHECK_OFF(MI_RGN_ScaleRectPara_t, stCanvasSize, 16);
CHECK_OFF(MI_RGN_ScaleRectPara_t, stScreenSize, 24);
}
