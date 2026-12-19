#define __KERNEL__
#include "mi_common_datatype.h"
#undef __KERNEL__
#include <stddef.h>
#include "divp_ioctl.h"
#include "mi_syscall.h"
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
CHECK_SIZE(struct MI_DIVP_ChnAttrParams_s, 36);
CHECK_OFF(struct MI_DIVP_ChnAttrParams_s, DivpChn, 0);
CHECK_OFF(struct MI_DIVP_ChnAttrParams_s, stChnAttr, 4);
CHECK_SIZE(MI_DIVP_ChnAttrParams_t, 36);
CHECK_OFF(MI_DIVP_ChnAttrParams_t, DivpChn, 0);
CHECK_OFF(MI_DIVP_ChnAttrParams_t, stChnAttr, 4);
CHECK_SIZE(struct MI_DIVP_OutputPortAttrParams_s, 20);
CHECK_OFF(struct MI_DIVP_OutputPortAttrParams_s, DivpChn, 0);
CHECK_OFF(struct MI_DIVP_OutputPortAttrParams_s, stOutputPortAttr, 4);
CHECK_SIZE(MI_DIVP_OutputPortAttrParams_t, 20);
CHECK_OFF(MI_DIVP_OutputPortAttrParams_t, DivpChn, 0);
CHECK_OFF(MI_DIVP_OutputPortAttrParams_t, stOutputPortAttr, 4);
CHECK_SIZE(struct MI_DIVP_DirectBufParams_s, 108);
CHECK_OFF(struct MI_DIVP_DirectBufParams_s, stSrcBuf, 0);
CHECK_OFF(struct MI_DIVP_DirectBufParams_s, stDstBuf, 48);
CHECK_OFF(struct MI_DIVP_DirectBufParams_s, stSrcCrop, 96);
CHECK_OFF(struct MI_DIVP_DirectBufParams_s, eFilterType, 104);
CHECK_SIZE(MI_DIVP_DirectBufParams_t, 108);
CHECK_OFF(MI_DIVP_DirectBufParams_t, stSrcBuf, 0);
CHECK_OFF(MI_DIVP_DirectBufParams_t, stDstBuf, 48);
CHECK_OFF(MI_DIVP_DirectBufParams_t, stSrcCrop, 96);
CHECK_OFF(MI_DIVP_DirectBufParams_t, eFilterType, 104);
}
