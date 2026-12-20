#define __KERNEL__
#include "mi_common_datatype.h"
#undef __KERNEL__
#include <stddef.h>
#include "mi_print.h"
#include "mi_syscall.h"
#include "vdec_framing.h"
#include "vdec_ioctl.h"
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
CHECK_SIZE(struct MI_VDEC_InitDev_s, 1);
CHECK_OFF(struct MI_VDEC_InitDev_s, stInitParam, 0);
CHECK_SIZE(MI_VDEC_InitDev_t, 1);
CHECK_OFF(MI_VDEC_InitDev_t, stInitParam, 0);
CHECK_SIZE(struct MI_VDEC_CreateChn_s, 40);
CHECK_OFF(struct MI_VDEC_CreateChn_s, VdecChn, 0);
CHECK_OFF(struct MI_VDEC_CreateChn_s, stChnAttr, 4);
CHECK_SIZE(MI_VDEC_CreateChn_t, 40);
CHECK_OFF(MI_VDEC_CreateChn_t, VdecChn, 0);
CHECK_OFF(MI_VDEC_CreateChn_t, stChnAttr, 4);
CHECK_SIZE(struct MI_VDEC_GetChnStat_s, 36);
CHECK_OFF(struct MI_VDEC_GetChnStat_s, VdecChn, 0);
CHECK_OFF(struct MI_VDEC_GetChnStat_s, stChnStat, 4);
CHECK_SIZE(MI_VDEC_GetChnStat_t, 36);
CHECK_OFF(MI_VDEC_GetChnStat_t, VdecChn, 0);
CHECK_OFF(MI_VDEC_GetChnStat_t, stChnStat, 4);
CHECK_SIZE(struct MI_VDEC_GetChnParam_s, 16);
CHECK_OFF(struct MI_VDEC_GetChnParam_s, VdecChn, 0);
CHECK_OFF(struct MI_VDEC_GetChnParam_s, stChnParam, 4);
CHECK_SIZE(MI_VDEC_GetChnParam_t, 16);
CHECK_OFF(MI_VDEC_GetChnParam_t, VdecChn, 0);
CHECK_OFF(MI_VDEC_GetChnParam_t, stChnParam, 4);
CHECK_SIZE(struct MI_VDEC_ChnVideoStream_s, 40);
CHECK_OFF(struct MI_VDEC_ChnVideoStream_s, VdecChn, 0);
CHECK_OFF(struct MI_VDEC_ChnVideoStream_s, stVideoStream, 8);
CHECK_OFF(struct MI_VDEC_ChnVideoStream_s, s32MilliSec, 32);
CHECK_SIZE(MI_VDEC_ChnVideoStream_t, 40);
CHECK_OFF(MI_VDEC_ChnVideoStream_t, VdecChn, 0);
CHECK_OFF(MI_VDEC_ChnVideoStream_t, stVideoStream, 8);
CHECK_OFF(MI_VDEC_ChnVideoStream_t, s32MilliSec, 32);
CHECK_SIZE(struct MI_VDEC_GetDisplayMode_s, 8);
CHECK_OFF(struct MI_VDEC_GetDisplayMode_s, VdecChn, 0);
CHECK_OFF(struct MI_VDEC_GetDisplayMode_s, eDisplayMode, 4);
CHECK_SIZE(MI_VDEC_GetDisplayMode_t, 8);
CHECK_OFF(MI_VDEC_GetDisplayMode_t, VdecChn, 0);
CHECK_OFF(MI_VDEC_GetDisplayMode_t, eDisplayMode, 4);
CHECK_SIZE(struct MI_VDEC_GetUserData_s, 2060);
CHECK_OFF(struct MI_VDEC_GetUserData_s, VdecChn, 0);
CHECK_OFF(struct MI_VDEC_GetUserData_s, bValid, 4);
CHECK_OFF(struct MI_VDEC_GetUserData_s, u16DataLen, 6);
CHECK_OFF(struct MI_VDEC_GetUserData_s, s32MilliSec, 8);
CHECK_OFF(struct MI_VDEC_GetUserData_s, au8UserData, 12);
CHECK_SIZE(MI_VDEC_GetUserData_t, 2060);
CHECK_OFF(MI_VDEC_GetUserData_t, VdecChn, 0);
CHECK_OFF(MI_VDEC_GetUserData_t, bValid, 4);
CHECK_OFF(MI_VDEC_GetUserData_t, u16DataLen, 6);
CHECK_OFF(MI_VDEC_GetUserData_t, s32MilliSec, 8);
CHECK_OFF(MI_VDEC_GetUserData_t, au8UserData, 12);
CHECK_SIZE(struct MI_VDEC_GetOutputPortAttr_s, 8);
CHECK_OFF(struct MI_VDEC_GetOutputPortAttr_s, VdecChn, 0);
CHECK_OFF(struct MI_VDEC_GetOutputPortAttr_s, stOutputPortAttr, 4);
CHECK_SIZE(MI_VDEC_GetOutputPortAttr_t, 8);
CHECK_OFF(MI_VDEC_GetOutputPortAttr_t, VdecChn, 0);
CHECK_OFF(MI_VDEC_GetOutputPortAttr_t, stOutputPortAttr, 4);
CHECK_SIZE(struct MI_VDEC_GetOutbufLayoutMode_s, 4);
CHECK_OFF(struct MI_VDEC_GetOutbufLayoutMode_s, eBufTileMode, 0);
CHECK_SIZE(MI_VDEC_GetOutbufLayoutMode_t, 4);
CHECK_OFF(MI_VDEC_GetOutbufLayoutMode_t, eBufTileMode, 0);
CHECK_SIZE(struct MI_VDEC_GetDestCrop_s, 16);
CHECK_OFF(struct MI_VDEC_GetDestCrop_s, VdecChn, 0);
CHECK_OFF(struct MI_VDEC_GetDestCrop_s, stCropCfg, 4);
CHECK_SIZE(MI_VDEC_GetDestCrop_t, 16);
CHECK_OFF(MI_VDEC_GetDestCrop_t, VdecChn, 0);
CHECK_OFF(MI_VDEC_GetDestCrop_t, stCropCfg, 4);
CHECK_SIZE(struct MI_VDEC_SetChnErrHandlePolicy_s, 8);
CHECK_OFF(struct MI_VDEC_SetChnErrHandlePolicy_s, VdecChn, 0);
CHECK_OFF(struct MI_VDEC_SetChnErrHandlePolicy_s, stErrHandlePolicy, 4);
CHECK_SIZE(MI_VDEC_SetChnErrHandlePolicy_t, 8);
CHECK_OFF(MI_VDEC_SetChnErrHandlePolicy_t, VdecChn, 0);
CHECK_OFF(MI_VDEC_SetChnErrHandlePolicy_t, stErrHandlePolicy, 4);
}
