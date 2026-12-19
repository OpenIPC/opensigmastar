#include <linux/stddef.h>
#include "drv/inc/csi_log.h"
#include "drv/inc/drv_csi_isr.h"
#include "drv/pub/drv_csi.h"
#include "drv/pub/mdrv_csi_io.h"
#include "hal/mercury6/inc/Mercury6_reg_CLKGEN.h"
#include "hal/mercury6/inc/Mercury6_reg_csi2_mac_2lane.h"
#include "hal/mercury6/inc/Mercury6_reg_csi2_mac_4lane.h"
#include "hal/mercury6/inc/Mercury6_reg_csi2_mipi0.h"
#include "hal/mercury6/inc/Mercury6_reg_dphy_ana_2lane.h"
#include "hal/mercury6/inc/Mercury6_reg_dphy_ana_4lane.h"
#include "hal/mercury6/inc/Mercury6_reg_dphy_dig_2lane.h"
#include "hal/mercury6/inc/Mercury6_reg_dphy_dig_4lane.h"
#include "hal/mercury6/pub/hal_csi.h"
#define CHECK_SIZE(t, n) typedef char __attribute__((unused)) __CONCAT(sz_, __LINE__)[(sizeof(t) == (n)) ? 1 : -1]
#define CHECK_OFF(t, m, n) typedef char __attribute__((unused)) __CONCAT(of_, __LINE__)[(offsetof(t, m) == (n)) ? 1 : -1]
#define __CONCAT(a, b) __CONCAT2(a, b)
#define __CONCAT2(a, b) a##b
static inline void __layoutcheck(void) {
CHECK_SIZE(CSImac_t, 512);
CHECK_SIZE(CSImac4Lane_t, 512);
CHECK_SIZE(DPHYAna_t, 512);
CHECK_SIZE(DPHYAna4Lane_t, 512);
CHECK_SIZE(DPHYdig_t, 512);
CHECK_SIZE(DPHYdig4Lane_t, 512);
CHECK_SIZE(MIPIGroup_t, 512);
CHECK_SIZE(union CSI_IOCTL_CMD, 16);
CHECK_SIZE(CSI_CMD_st, 16);
CHECK_SIZE(Mercury6_reg_CLKGEN, 512);
}
