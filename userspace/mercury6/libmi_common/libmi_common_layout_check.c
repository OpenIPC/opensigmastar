#include <stddef.h>
#include "mi_os_datatype.h"
#define CHECK_SIZE(t, n) typedef char __attribute__((unused)) __CONCAT(sz_, __LINE__)[(sizeof(t) == (n)) ? 1 : -1]
#define CHECK_OFF(t, m, n) typedef char __attribute__((unused)) __CONCAT(of_, __LINE__)[(offsetof(t, m) == (n)) ? 1 : -1]
#define __CONCAT(a, b) __CONCAT2(a, b)
#define __CONCAT2(a, b) a##b
static inline void __layoutcheck(void) {
CHECK_SIZE(struct MI_OS_Mutex_s, 44);
CHECK_OFF(struct MI_OS_Mutex_s, au8Priv, 0);
CHECK_SIZE(MI_OS_Mutex_t, 44);
CHECK_OFF(MI_OS_Mutex_t, au8Priv, 0);
CHECK_SIZE(struct MI_OS_Semaphore_s, 80);
CHECK_OFF(struct MI_OS_Semaphore_s, au8Priv, 0);
CHECK_SIZE(MI_OS_Semaphore_t, 80);
CHECK_OFF(MI_OS_Semaphore_t, au8Priv, 0);
CHECK_SIZE(struct MI_OS_WaitCond_s, 80);
CHECK_OFF(struct MI_OS_WaitCond_s, au8Priv, 0);
CHECK_SIZE(MI_OS_WaitCond_t, 80);
CHECK_OFF(MI_OS_WaitCond_t, au8Priv, 0);
CHECK_SIZE(struct MI_OS_TimeSpec_s, 8);
CHECK_OFF(struct MI_OS_TimeSpec_s, u32Sec, 0);
CHECK_OFF(struct MI_OS_TimeSpec_s, u32NanoSec, 4);
CHECK_SIZE(MI_OS_TimeSpec_t, 8);
CHECK_OFF(MI_OS_TimeSpec_t, u32Sec, 0);
CHECK_OFF(MI_OS_TimeSpec_t, u32NanoSec, 4);
CHECK_SIZE(struct MI_OS_ThreadAttr_s, 4);
CHECK_OFF(struct MI_OS_ThreadAttr_s, u16Priority, 0);
CHECK_OFF(struct MI_OS_ThreadAttr_s, u16StackSize, 2);
CHECK_SIZE(MI_OS_ThreadAttr_t, 4);
CHECK_OFF(MI_OS_ThreadAttr_t, u16Priority, 0);
CHECK_OFF(MI_OS_ThreadAttr_t, u16StackSize, 2);
CHECK_SIZE(struct MI_OS_Atomic_s, 4);
CHECK_SIZE(MI_OS_Atomic_t, 4);
}
