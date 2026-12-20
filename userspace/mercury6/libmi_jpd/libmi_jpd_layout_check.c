#define __KERNEL__
#include "mi_common_datatype.h"
#undef __KERNEL__
#include <stddef.h>
#include "cam_os_wrapper.h"
#include "jpd_ioctl.h"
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
CHECK_SIZE(struct MI_JPD_CreateChn_s, 20);
CHECK_OFF(struct MI_JPD_CreateChn_s, JpdChn, 0);
CHECK_OFF(struct MI_JPD_CreateChn_s, stChnCreatConf, 4);
CHECK_SIZE(MI_JPD_CreateChn_t, 20);
CHECK_OFF(MI_JPD_CreateChn_t, JpdChn, 0);
CHECK_OFF(MI_JPD_CreateChn_t, stChnCreatConf, 4);
CHECK_SIZE(struct MI_JPD_GetChnAttr_s, 28);
CHECK_OFF(struct MI_JPD_GetChnAttr_s, JpdChn, 0);
CHECK_OFF(struct MI_JPD_GetChnAttr_s, stChnAttr, 4);
CHECK_SIZE(MI_JPD_GetChnAttr_t, 28);
CHECK_OFF(MI_JPD_GetChnAttr_t, JpdChn, 0);
CHECK_OFF(MI_JPD_GetChnAttr_t, stChnAttr, 4);
CHECK_SIZE(struct MI_JPD_GetChnStatus_s, 32);
CHECK_OFF(struct MI_JPD_GetChnStatus_s, JpdChn, 0);
CHECK_OFF(struct MI_JPD_GetChnStatus_s, stChnStatus, 4);
CHECK_SIZE(MI_JPD_GetChnStatus_t, 32);
CHECK_OFF(MI_JPD_GetChnStatus_t, JpdChn, 0);
CHECK_OFF(MI_JPD_GetChnStatus_t, stChnStatus, 4);
CHECK_SIZE(struct MI_JPD_GetStreamBuf_s, 56);
CHECK_OFF(struct MI_JPD_GetStreamBuf_s, JpdChn, 0);
CHECK_OFF(struct MI_JPD_GetStreamBuf_s, u32RequiredLength, 4);
CHECK_OFF(struct MI_JPD_GetStreamBuf_s, stRetStreamBuf, 8);
CHECK_OFF(struct MI_JPD_GetStreamBuf_s, s32MilliSecToWait, 48);
CHECK_SIZE(MI_JPD_GetStreamBuf_t, 56);
CHECK_OFF(MI_JPD_GetStreamBuf_t, JpdChn, 0);
CHECK_OFF(MI_JPD_GetStreamBuf_t, u32RequiredLength, 4);
CHECK_OFF(MI_JPD_GetStreamBuf_t, stRetStreamBuf, 8);
CHECK_OFF(MI_JPD_GetStreamBuf_t, s32MilliSecToWait, 48);
CHECK_SIZE(struct MI_JPD_PutStreamBuf_s, 48);
CHECK_OFF(struct MI_JPD_PutStreamBuf_s, JpdChn, 0);
CHECK_OFF(struct MI_JPD_PutStreamBuf_s, stRetStreamBuf, 8);
CHECK_SIZE(MI_JPD_PutStreamBuf_t, 48);
CHECK_OFF(MI_JPD_PutStreamBuf_t, JpdChn, 0);
CHECK_OFF(MI_JPD_PutStreamBuf_t, stRetStreamBuf, 8);
CHECK_SIZE(struct MI_JPD_DropStreamBuf_s, 48);
CHECK_OFF(struct MI_JPD_DropStreamBuf_s, JpdChn, 0);
CHECK_OFF(struct MI_JPD_DropStreamBuf_s, stRetStreamBuf, 8);
CHECK_SIZE(MI_JPD_DropStreamBuf_t, 48);
CHECK_OFF(MI_JPD_DropStreamBuf_t, JpdChn, 0);
CHECK_OFF(MI_JPD_DropStreamBuf_t, stRetStreamBuf, 8);
CHECK_SIZE(struct MI_JPD_QueryStreamInfo_s, 56);
CHECK_OFF(struct MI_JPD_QueryStreamInfo_s, JpdChn, 0);
CHECK_OFF(struct MI_JPD_QueryStreamInfo_s, stInputBuf, 8);
CHECK_OFF(struct MI_JPD_QueryStreamInfo_s, stStreamInfo, 32);
CHECK_SIZE(MI_JPD_QueryStreamInfo_t, 56);
CHECK_OFF(MI_JPD_QueryStreamInfo_t, JpdChn, 0);
CHECK_OFF(MI_JPD_QueryStreamInfo_t, stInputBuf, 8);
CHECK_OFF(MI_JPD_QueryStreamInfo_t, stStreamInfo, 32);
CHECK_SIZE(struct MI_JPD_DirectBuf_s, 72);
CHECK_OFF(struct MI_JPD_DirectBuf_s, JpdChn, 0);
CHECK_OFF(struct MI_JPD_DirectBuf_s, stInputBuf, 8);
CHECK_OFF(struct MI_JPD_DirectBuf_s, stOutputBuf, 32);
CHECK_SIZE(MI_JPD_DirectBuf_t, 72);
CHECK_OFF(MI_JPD_DirectBuf_t, JpdChn, 0);
CHECK_OFF(MI_JPD_DirectBuf_t, stInputBuf, 8);
CHECK_OFF(MI_JPD_DirectBuf_t, stOutputBuf, 32);
CHECK_SIZE(struct MI_JPD_RingPoolGetInfo_s, 24);
CHECK_OFF(struct MI_JPD_RingPoolGetInfo_s, hHandle, 0);
CHECK_OFF(struct MI_JPD_RingPoolGetInfo_s, PA, 8);
CHECK_OFF(struct MI_JPD_RingPoolGetInfo_s, u32Length, 16);
CHECK_SIZE(MI_JPD_RingPoolGetInfo_t, 24);
CHECK_OFF(MI_JPD_RingPoolGetInfo_t, hHandle, 0);
CHECK_OFF(MI_JPD_RingPoolGetInfo_t, PA, 8);
CHECK_OFF(MI_JPD_RingPoolGetInfo_t, u32Length, 16);
CHECK_SIZE(struct MI_JPD_RingPoolGetHandle_s, 8);
CHECK_OFF(struct MI_JPD_RingPoolGetHandle_s, JpdChn, 0);
CHECK_OFF(struct MI_JPD_RingPoolGetHandle_s, hHandle, 4);
CHECK_SIZE(MI_JPD_RingPoolGetHandle_t, 8);
CHECK_OFF(MI_JPD_RingPoolGetHandle_t, JpdChn, 0);
CHECK_OFF(MI_JPD_RingPoolGetHandle_t, hHandle, 4);
CHECK_SIZE(CamOsMutex_t, 28);
CHECK_OFF(CamOsMutex_t, nPriv, 0);
}
