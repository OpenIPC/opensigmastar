#include <linux/stddef.h>
#include "drv/inc/mdrv_ipu_common.h"
#include "drv/pub/mdrv_ipu_datatype.h"
#include "hal/mercury6/inc/mhal_ipu.h"
#define CHECK_SIZE(t, n) typedef char __attribute__((unused)) __CONCAT(sz_, __LINE__)[(sizeof(t) == (n)) ? 1 : -1]
#define CHECK_OFF(t, m, n) typedef char __attribute__((unused)) __CONCAT(of_, __LINE__)[(offsetof(t, m) == (n)) ? 1 : -1]
#define __CONCAT(a, b) __CONCAT2(a, b)
#define __CONCAT2(a, b) a##b
static inline void __layoutcheck(void) {
CHECK_SIZE(struct MI_IPU_IRQ_s, 16);
CHECK_OFF(struct MI_IPU_IRQ_s, irq, 0);
CHECK_OFF(struct MI_IPU_IRQ_s, mask, 4);
CHECK_OFF(struct MI_IPU_IRQ_s, sts, 8);
CHECK_OFF(struct MI_IPU_IRQ_s, clr, 12);
CHECK_SIZE(MI_IPU_IRQ_t, 16);
CHECK_OFF(MI_IPU_IRQ_t, irq, 0);
CHECK_OFF(MI_IPU_IRQ_t, mask, 4);
CHECK_OFF(MI_IPU_IRQ_t, sts, 8);
CHECK_OFF(MI_IPU_IRQ_t, clr, 12);
CHECK_SIZE(struct MI_IPU_FREQ_s, 8);
CHECK_OFF(struct MI_IPU_FREQ_s, high, 0);
CHECK_OFF(struct MI_IPU_FREQ_s, mid, 1);
CHECK_OFF(struct MI_IPU_FREQ_s, low, 2);
CHECK_OFF(struct MI_IPU_FREQ_s, freq_mhz, 4);
CHECK_SIZE(MI_IPU_FREQ_t, 8);
CHECK_OFF(MI_IPU_FREQ_t, high, 0);
CHECK_OFF(MI_IPU_FREQ_t, mid, 1);
CHECK_OFF(MI_IPU_FREQ_t, low, 2);
CHECK_OFF(MI_IPU_FREQ_t, freq_mhz, 4);
CHECK_SIZE(struct MHAL_IPU_FirmwareSize_s, 12);
CHECK_OFF(struct MHAL_IPU_FirmwareSize_s, codeSize, 0);
CHECK_OFF(struct MHAL_IPU_FirmwareSize_s, dataSize, 4);
CHECK_OFF(struct MHAL_IPU_FirmwareSize_s, heapSize, 8);
CHECK_SIZE(MHAL_IPU_FirmwareSize_t, 12);
CHECK_OFF(MHAL_IPU_FirmwareSize_t, codeSize, 0);
CHECK_OFF(MHAL_IPU_FirmwareSize_t, dataSize, 4);
CHECK_OFF(MHAL_IPU_FirmwareSize_t, heapSize, 8);
CHECK_SIZE(struct MHAL_IPU_InitFirmware_s, 48);
CHECK_OFF(struct MHAL_IPU_InitFirmware_s, phyFirmware, 0);
CHECK_OFF(struct MHAL_IPU_InitFirmware_s, firmware_heap_start, 8);
CHECK_OFF(struct MHAL_IPU_InitFirmware_s, firmware_heap_end, 16);
CHECK_OFF(struct MHAL_IPU_InitFirmware_s, firmware_code_addr, 24);
CHECK_OFF(struct MHAL_IPU_InitFirmware_s, firmware_data_addr, 32);
CHECK_OFF(struct MHAL_IPU_InitFirmware_s, firmware_code_size, 40);
CHECK_OFF(struct MHAL_IPU_InitFirmware_s, firmware_data_size, 44);
CHECK_SIZE(MHAL_IPU_InitFirmware_t, 48);
CHECK_OFF(MHAL_IPU_InitFirmware_t, phyFirmware, 0);
CHECK_OFF(MHAL_IPU_InitFirmware_t, firmware_heap_start, 8);
CHECK_OFF(MHAL_IPU_InitFirmware_t, firmware_heap_end, 16);
CHECK_OFF(MHAL_IPU_InitFirmware_t, firmware_code_addr, 24);
CHECK_OFF(MHAL_IPU_InitFirmware_t, firmware_data_addr, 32);
CHECK_OFF(MHAL_IPU_InitFirmware_t, firmware_code_size, 40);
CHECK_OFF(MHAL_IPU_InitFirmware_t, firmware_data_size, 44);
CHECK_SIZE(struct MHAL_Freq_Vol_s, 8);
CHECK_OFF(struct MHAL_Freq_Vol_s, freq_mhz, 0);
CHECK_OFF(struct MHAL_Freq_Vol_s, voltage_mv, 4);
CHECK_SIZE(MHAL_Freq_Vol_t, 8);
CHECK_OFF(MHAL_Freq_Vol_t, freq_mhz, 0);
CHECK_OFF(MHAL_Freq_Vol_t, voltage_mv, 4);
}
