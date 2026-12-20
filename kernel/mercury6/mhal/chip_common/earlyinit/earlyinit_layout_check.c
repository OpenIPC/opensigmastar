#include <linux/stddef.h>
#include "drv/inc/earlyinit_ut.h"
#include "drv/pub/drv_sensor_earlyinit_datatype.h"
#include "drv/pub/drv_sensor_earlyinit.h"
#include "hal/pub/hal_earlyinit_cmdq.h"
#define CHECK_SIZE(t, n) typedef char __attribute__((unused)) __CONCAT(sz_, __LINE__)[(sizeof(t) == (n)) ? 1 : -1]
#define CHECK_OFF(t, m, n) typedef char __attribute__((unused)) __CONCAT(of_, __LINE__)[(offsetof(t, m) == (n)) ? 1 : -1]
#define __CONCAT(a, b) __CONCAT2(a, b)
#define __CONCAT2(a, b) a##b
static inline void __layoutcheck(void) {
CHECK_SIZE(CmdQTable_t, 8);
}
