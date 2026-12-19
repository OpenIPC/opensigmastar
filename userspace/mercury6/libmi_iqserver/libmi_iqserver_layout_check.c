#include <stddef.h>
#include "iqserver_cali_func.h"
#include "iqserver_cmd_handle.h"
#include "iqserver_net_fun.h"
#include "iqserver_type.h"
#include "iqserver_uart_func.h"
#define CHECK_SIZE(t, n) typedef char __attribute__((unused)) __CONCAT(sz_, __LINE__)[(sizeof(t) == (n)) ? 1 : -1]
#define CHECK_OFF(t, m, n) typedef char __attribute__((unused)) __CONCAT(of_, __LINE__)[(offsetof(t, m) == (n)) ? 1 : -1]
#undef __CONCAT
#define __CONCAT(a, b) __CONCAT2(a, b)
#define __CONCAT2(a, b) a##b
static inline void __layoutcheck(void) {
CHECK_SIZE(struct MI_IQSERVER_CmdResponse_s, 8);
CHECK_OFF(struct MI_IQSERVER_CmdResponse_s, ResCode, 0);
CHECK_OFF(struct MI_IQSERVER_CmdResponse_s, DataLen, 4);
CHECK_SIZE(MI_IQSERVER_CmdResponse_t, 8);
CHECK_OFF(MI_IQSERVER_CmdResponse_t, ResCode, 0);
CHECK_OFF(MI_IQSERVER_CmdResponse_t, DataLen, 4);
CHECK_SIZE(struct MI_IQSERVER_SensorInfo_s, 16);
CHECK_OFF(struct MI_IQSERVER_SensorInfo_s, width, 0);
CHECK_OFF(struct MI_IQSERVER_SensorInfo_s, height, 4);
CHECK_OFF(struct MI_IQSERVER_SensorInfo_s, bayer_id, 8);
CHECK_OFF(struct MI_IQSERVER_SensorInfo_s, precision, 12);
CHECK_SIZE(MI_IQSERVER_SensorInfo_t, 16);
CHECK_OFF(MI_IQSERVER_SensorInfo_t, width, 0);
CHECK_OFF(MI_IQSERVER_SensorInfo_t, height, 4);
CHECK_OFF(MI_IQSERVER_SensorInfo_t, bayer_id, 8);
CHECK_OFF(MI_IQSERVER_SensorInfo_t, precision, 12);
CHECK_SIZE(struct MI_IQSERVER_ImageInfo_s, 8);
CHECK_OFF(struct MI_IQSERVER_ImageInfo_s, width, 0);
CHECK_OFF(struct MI_IQSERVER_ImageInfo_s, height, 4);
CHECK_SIZE(MI_IQSERVER_ImageInfo_t, 8);
CHECK_OFF(MI_IQSERVER_ImageInfo_t, width, 0);
CHECK_OFF(MI_IQSERVER_ImageInfo_t, height, 4);
CHECK_SIZE(struct MI_IQSERVER_CmdHeader_s, 8);
CHECK_OFF(struct MI_IQSERVER_CmdHeader_s, CmdType, 0);
CHECK_OFF(struct MI_IQSERVER_CmdHeader_s, CmdLen, 4);
CHECK_SIZE(MI_IQSERVER_CmdHeader_t, 8);
CHECK_OFF(MI_IQSERVER_CmdHeader_t, CmdType, 0);
CHECK_OFF(MI_IQSERVER_CmdHeader_t, CmdLen, 4);
CHECK_SIZE(struct MI_IQSERVER_Buff_s, 12);
CHECK_OFF(struct MI_IQSERVER_Buff_s, pAddr, 0);
CHECK_OFF(struct MI_IQSERVER_Buff_s, u32Size, 4);
CHECK_OFF(struct MI_IQSERVER_Buff_s, u32ContentSize, 8);
CHECK_SIZE(MI_IQSERVER_Buff_t, 12);
CHECK_OFF(MI_IQSERVER_Buff_t, pAddr, 0);
CHECK_OFF(MI_IQSERVER_Buff_t, u32Size, 4);
CHECK_OFF(MI_IQSERVER_Buff_t, u32ContentSize, 8);
CHECK_SIZE(struct MI_IQSERVER_BuffArray_s, 28);
CHECK_OFF(struct MI_IQSERVER_BuffArray_s, buff, 0);
CHECK_OFF(struct MI_IQSERVER_BuffArray_s, reserved, 12);
CHECK_OFF(struct MI_IQSERVER_BuffArray_s, type, 16);
CHECK_OFF(struct MI_IQSERVER_BuffArray_s, next, 20);
CHECK_OFF(struct MI_IQSERVER_BuffArray_s, back, 24);
CHECK_SIZE(MI_IQSERVER_BuffArray_t, 28);
CHECK_OFF(MI_IQSERVER_BuffArray_t, buff, 0);
CHECK_OFF(MI_IQSERVER_BuffArray_t, reserved, 12);
CHECK_OFF(MI_IQSERVER_BuffArray_t, type, 16);
CHECK_OFF(MI_IQSERVER_BuffArray_t, next, 20);
CHECK_OFF(MI_IQSERVER_BuffArray_t, back, 24);
CHECK_SIZE(RawDataInfo_t, 12);
CHECK_OFF(RawDataInfo_t, u32PicWidth, 0);
CHECK_OFF(RawDataInfo_t, u32PicHeight, 4);
CHECK_OFF(RawDataInfo_t, u32PixelFormat, 8);
}
