#include <linux/string.h>
#include "../../ispalgo_types.h"
#include "cam_os_wrapper.h"
#include "../../iq_utility.h"
#include "../iq_apiset.h"
#include "../iq_struct.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "mi_sys_datatype.h"
#include "../../drv_ms_isp_general.h"
#include "../dbg_id.h"
#include "../../drv_ms_rwcfg.h"
#include "../iford_reg_isp0.h"
#include "../iford_reg_isp1.h"
#include "../iford_reg_isp2.h"
#include "../iford_reg_isp_af1.h"
#include "../iford_reg_isp_af.h"
#include "../iford_reg_isp_alsc.h"
#include "../iford_reg_isp_ci.h"
#include "../iford_reg_isp_ct_spk.h"
#include "../iford_reg_isp_decomp.h"
#include "../iford_reg_isp_dnr00.h"
#include "../iford_reg_isp_dnr01.h"
#include "../iford_reg_isp_dnr02.h"
#include "../iford_reg_isp_dnr03.h"
#include "../iford_reg_isp_dnr04.h"
#include "../iford_reg_isp_dnr05.h"
#include "../iford_reg_isp_dnr06.h"
#include "../iford_reg_isp_dnr07.h"
#include "../iford_reg_isp_dobc.h"
#include "../iford_reg_isp_dpc.h"
#include "../iford_reg_isp_ee.h"
#include "../iford_reg_isp_fbcd.h"
#include "../iford_reg_isp_gain1.h"
#include "../iford_reg_isp_hdr1.h"
#include "../iford_reg_isp_hdr.h"
#include "../iford_reg_isp_tnr.h"
#include "../iford_reg_isp_log.h"
#include "../iford_reg_isp_lsc.h"
#include "../iford_reg_isp_mlnr0.h"
#include "../iford_reg_isp_mlnr1.h"
#include "../iford_reg_isp_mload.h"
#include "../iford_reg_isp_patgen.h"
#include "../iford_reg_isp_pxl0.h"
#include "../iford_reg_isp_pxl1.h"
#include "../iford_reg_isp_rgbir.h"
#include "../iford_reg_isp_rot.h"
#include "../iford_reg_isp_shp0.h"
#include "../iford_reg_isp_sta.h"
#include "../iford_reg_isp_tnr_log.h"
#include "../iford_reg_isp_wdr0.h"
#include "../iford_reg_isp_wdr1.h"
#include "../iford_reg_isp_wdr2.h"
#include "../iford_reg_isp_wdr3.h"
#include "../iford_reg_isp_wdr4.h"
#include "../iford_reg_isp_wdr5.h"
#include "../iford_reg_isp_wdr6.h"
#include "../iford_reg_isp_xnr.h"
#include "../iford_reg_isp_xvr2.h"
#include "../iford_reg_isp_xvr.h"
#include "../iford_reg_isp_yee0.h"
#include "../iford_reg_isp_yee10.h"
#include "../iford_reg_isp_yee11.h"
#include "../iford_reg_isp_yee12.h"
#include "../iford_reg_isp_yee1.h"
#include "../iford_reg_isp_yee2.h"
#include "../iford_reg_isp_yuv0.h"
#include "../hal_isp.h"
#include "../hal_isp_shadow.h"
#include "../hal_mload.h"
#include "../../drv_isp_shadow.h"
#include "mi_isp_iq_datatype.h"
#include "mi_isp_ae_datatype.h"
#include "../../isp_3a_if.h"
#include "../iq_regset.h"
#include "../iq_reg_map.h"
#include "../iq_shadow.h"
#include "../../../mi_isp_impl.h"

#define IQ_MIN(a, b)       (((a) < (b)) ? (a) : (b))
#define IQ_MAX(a, b)       (((a) > (b)) ? (a) : (b))
#define IQ_CLIP(x, lo, hi) (((x) < (lo)) ? (lo) : (((x) > (hi)) ? (hi) : (x)))

#ifndef MIN
#define MIN(a, b) (((a) < (b)) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) (((a) > (b)) ? (a) : (b))
#endif
#ifndef MINMAX
#define MINMAX(v, a, b) (((v) < (a)) ? (a) : (((v) > (b)) ? (b) : (v)))
#endif

Reginfo Regmap[1376] = {
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {0},
    {.bank = 40, .offset = 3, .mask = 16},
    {.bank = 40, .offset = 3, .mask = 768},
    {.bank = 40, .offset = 48, .mask = 1},
    {.bank = 40, .offset = 48, .mask = 0x1f00},
    {.bank = 22, .offset = 5, .mask = 1},
    {.bank = 22, .offset = 5, .mask = 2},
    {.bank = 22, .offset = 5, .mask = 4},
    {.bank = 22, .offset = 5, .mask = 8},
    {.bank = 22, .offset = 5, .mask = 16},
    {.bank = 22, .offset = 5, .mask = 256},
    {.bank = 22, .offset = 5, .mask = 512},
    {.bank = 22, .offset = 5, .mask = 1024},
    {.bank = 22, .offset = 5, .mask = 2048},
    {.bank = 22, .offset = 5, .mask = 0x1000},
    {.bank = 56, .offset = 3, .mask = 1},
    {.bank = 56, .offset = 3, .mask = 16},
    {.bank = 56, .offset = 3, .mask = 256},
    {.bank = 56, .offset = 4, .mask = 1},
    {.bank = 56, .offset = 4, .mask = 16},
    {.bank = 56, .offset = 4, .mask = 256},
    {.bank = 56, .offset = 5, .mask = 1},
    {.bank = 56, .offset = 5, .mask = 16},
    {.bank = 56, .offset = 6, .mask = 1},
    {.bank = 56, .offset = 6, .mask = 16},
    {.bank = 56, .offset = 6, .mask = 256},
    {.bank = 57, .offset = 17, .mask = 1},
    {.bank = 57, .offset = 17, .mask = 16},
    {.bank = 57, .offset = 17, .mask = 256},
    {.bank = 57, .offset = 18, .mask = 16},
    {.bank = 57, .offset = 18, .mask = 256},
    {.bank = 57, .offset = 19, .mask = 1},
    {.bank = 57, .offset = 19, .mask = 16},
    {.bank = 57, .offset = 20, .mask = 1},
    {.bank = 57, .offset = 20, .mask = 16},
    {.bank = 57, .offset = 20, .mask = 256},
    {.bank = 51, .offset = 1, .mask = 63},
    {.bank = 51, .offset = 1, .mask = 0x3f00},
    {.bank = 51, .offset = 2, .mask = 63},
    {.bank = 51, .offset = 2, .mask = 0x3f00},
    {.bank = 51, .offset = 3, .mask = 63},
    {.bank = 51, .offset = 3, .mask = 0x3f00},
    {.bank = 51, .offset = 4, .mask = 63},
    {.bank = 51, .offset = 4, .mask = 0x3f00},
    {.bank = 51, .offset = 5, .mask = 63},
    {.bank = 51, .offset = 5, .mask = 0x3f00},
    {.bank = 51, .offset = 6, .mask = 63},
    {.bank = 51, .offset = 6, .mask = 0x3f00},
    {.bank = 51, .offset = 16, .mask = 255},
    {.bank = 51, .offset = 20, .mask = 255},
    {.bank = 51, .offset = 24, .mask = 255},
    {.bank = 51, .offset = 28, .mask = 255},
    {.bank = 51, .offset = 32, .mask = 255},
    {.bank = 51, .offset = 36, .mask = 255},
    {.bank = 51, .offset = 40, .mask = 255},
    {.bank = 51, .offset = 48, .mask = 255},
    {.bank = 51, .offset = 56, .mask = 255},
    {.bank = 51, .offset = 60, .mask = 255},
    {.bank = 51, .offset = 64, .mask = 255},
    {.bank = 51, .offset = 72, .mask = 255},
    {.bank = 51, .offset = 75, .mask = 7},
    {.bank = 51, .offset = 75, .mask = 112},
    {.bank = 51, .offset = 75, .mask = 1792},
    {.bank = 51, .offset = 75, .mask = 0x7000},
    {.bank = 51, .offset = 76, .mask = 7},
    {.bank = 51, .offset = 76, .mask = 112},
    {.bank = 51, .offset = 76, .mask = 1792},
    {.bank = 51, .offset = 76, .mask = 0x7000},
    {.bank = 51, .offset = 77, .mask = 7},
    {.bank = 51, .offset = 77, .mask = 112},
    {.bank = 51, .offset = 77, .mask = 1792},
    {.bank = 51, .offset = 77, .mask = 0x7000},
    {.bank = 51, .offset = 78, .mask = 127},
    {.bank = 51, .offset = 78, .mask = 0x7f00},
    {.bank = 51, .offset = 79, .mask = 127},
    {.bank = 51, .offset = 79, .mask = 0x7f00},
    {.bank = 51, .offset = 80, .mask = 127},
    {.bank = 51, .offset = 80, .mask = 0x7f00},
    {.bank = 51, .offset = 81, .mask = 127},
    {.bank = 51, .offset = 81, .mask = 0x7f00},
    {.bank = 51, .offset = 82, .mask = 127},
    {.bank = 51, .offset = 82, .mask = 0x7f00},
    {.bank = 51, .offset = 83, .mask = 127},
    {.bank = 51, .offset = 83, .mask = 0x7f00},
    {.bank = 68, .offset = 2, .mask = 0x3f00},
    {.bank = 68, .offset = 4, .mask = 0x3f00},
    {.bank = 68, .offset = 24, .mask = 255},
    {.bank = 68, .offset = 36, .mask = 255},
    {.bank = 68, .offset = 76, .mask = 1792},
    {.bank = 68, .offset = 76, .mask = 0x7000},
    {.bank = 68, .offset = 81, .mask = 127},
    {.bank = 68, .offset = 81, .mask = 0x7f00},
    {0},
    {0},
    {.bank = 17, .mask = 1},
    {.bank = 17, .offset = 1, .mask = 0xffff},
    {.bank = 17, .offset = 2, .mask = 31},
    {.bank = 17, .offset = 3, .mask = 0xffff},
    {.bank = 17, .offset = 4, .mask = 0xffff},
    {.bank = 17, .offset = 5, .mask = 31},
    {.bank = 17, .offset = 6, .mask = 0xffff},
    {.bank = 17, .offset = 7, .mask = 0xffff},
    {.bank = 17, .offset = 8, .mask = 31},
    {.bank = 17, .offset = 9, .mask = 0xffff},
    {.bank = 17, .offset = 10, .mask = 0xffff},
    {.bank = 17, .offset = 11, .mask = 31},
    {.bank = 17, .offset = 12, .mask = 0xffff},
    {.bank = 17, .offset = 13, .mask = 0xffff},
    {.bank = 17, .offset = 14, .mask = 31},
    {.bank = 17, .offset = 15, .mask = 0xffff},
    {.bank = 17, .offset = 16, .mask = 0xffff},
    {.bank = 17, .offset = 17, .mask = 31},
    {.bank = 17, .offset = 18, .mask = 0xffff},
    {.bank = 17, .offset = 19, .mask = 0xffff},
    {.bank = 17, .offset = 20, .mask = 31},
    {.bank = 17, .offset = 21, .mask = 0xffff},
    {.bank = 17, .offset = 22, .mask = 0xffff},
    {.bank = 17, .offset = 23, .mask = 31},
    {.bank = 17, .offset = 24, .mask = 0xffff},
    {.bank = 17, .offset = 25, .mask = 0xffff},
    {.bank = 17, .offset = 26, .mask = 31},
    {.bank = 17, .offset = 27, .mask = 0xffff},
    {.bank = 17, .offset = 28, .mask = 0xffff},
    {.bank = 17, .offset = 29, .mask = 31},
    {.bank = 17, .offset = 30, .mask = 0xffff},
    {.bank = 17, .offset = 31, .mask = 0xffff},
    {.bank = 17, .offset = 32, .mask = 31},
    {.bank = 17, .offset = 33, .mask = 0xffff},
    {.bank = 17, .offset = 34, .mask = 0xffff},
    {.bank = 17, .offset = 35, .mask = 31},
    {.bank = 17, .offset = 36, .mask = 0xffff},
    {.bank = 17, .offset = 37, .mask = 0xffff},
    {.bank = 17, .offset = 38, .mask = 31},
    {.bank = 17, .offset = 39, .mask = 0xffff},
    {.bank = 17, .offset = 40, .mask = 0xffff},
    {.bank = 17, .offset = 41, .mask = 31},
    {.bank = 17, .offset = 42, .mask = 0xffff},
    {.bank = 17, .offset = 43, .mask = 0xffff},
    {.bank = 17, .offset = 44, .mask = 31},
    {.bank = 17, .offset = 45, .mask = 0xffff},
    {.bank = 17, .offset = 46, .mask = 0xffff},
    {.bank = 17, .offset = 47, .mask = 0xffff},
    {.bank = 17, .offset = 48, .mask = 0xffff},
    {.bank = 17, .offset = 49, .mask = 0xffff},
    {.bank = 17, .offset = 50, .mask = 0xffff},
    {.bank = 17, .offset = 51, .mask = 0xffff},
    {.bank = 17, .offset = 52, .mask = 0xffff},
    {.bank = 17, .offset = 53, .mask = 0xffff},
    {.bank = 17, .offset = 54, .mask = 0xffff},
    {.bank = 17, .offset = 55, .mask = 0xffff},
    {.bank = 17, .offset = 56, .mask = 0xffff},
    {.bank = 17, .offset = 57, .mask = 0xffff},
    {.bank = 17, .offset = 58, .mask = 0xffff},
    {.bank = 17, .offset = 59, .mask = 0xffff},
    {.bank = 17, .offset = 60, .mask = 3},
    {0},
    {0},
    {.bank = 40, .offset = 3, .mask = 1},
    {.bank = 40, .offset = 3, .mask = 8},
    {.bank = 40, .offset = 3, .mask = 32},
    {.bank = 40, .offset = 3, .mask = 64},
    {.bank = 40, .offset = 3, .mask = 128},
    {.bank = 40, .offset = 5, .mask = 15},
    {.bank = 40, .offset = 5, .mask = 240},
    {.bank = 40, .offset = 38, .mask = 31},
    {.bank = 40, .offset = 39, .mask = 992},
    {.bank = 40, .offset = 32, .mask = 127},
    {.bank = 40, .offset = 49, .mask = 4095},
    {.bank = 40, .offset = 48, .mask = 240},
    {.bank = 40, .offset = 65, .mask = 7},
    {.bank = 40, .offset = 69, .mask = 255},
    {.bank = 40, .offset = 96, .mask = 0x7fff},
    {.bank = 40, .offset = 97, .mask = 0x7fff},
    {.bank = 40, .offset = 98, .mask = 0x7fff},
    {.bank = 40, .offset = 99, .mask = 0x7fff},
    {.bank = 40, .offset = 100, .mask = 15},
    {.bank = 40, .offset = 102, .mask = 15},
    {.bank = 40, .offset = 104, .mask = 3},
    {.bank = 41, .mask = 0x3fff},
    {.bank = 41, .offset = 13, .mask = 0x3fff},
    {.bank = 41, .offset = 26, .mask = 0x3fff},
    {.bank = 41, .offset = 39, .mask = 0x1fff},
    {.bank = 41, .offset = 52, .mask = 0x1fff},
    {.bank = 41, .offset = 65, .mask = 0x1fff},
    {.bank = 41, .offset = 77, .mask = 63},
    {.bank = 41, .offset = 85, .mask = 63},
    {.bank = 41, .offset = 93, .mask = 63},
    {.bank = 41, .offset = 101, .mask = 63},
    {.bank = 42, .mask = 0x3fff},
    {.bank = 42, .offset = 13, .mask = 0x3fff},
    {.bank = 42, .offset = 26, .mask = 0x3fff},
    {.bank = 42, .offset = 39, .mask = 0x1fff},
    {.bank = 42, .offset = 52, .mask = 0x1fff},
    {.bank = 42, .offset = 65, .mask = 0x1fff},
    {.bank = 42, .offset = 96, .mask = 0xffff},
    {.bank = 117, .offset = 48, .mask = 1},
    {.bank = 117, .offset = 48, .mask = 2},
    {.bank = 117, .offset = 49, .mask = 127},
    {.bank = 117, .offset = 49, .mask = 0x7f00},
    {.bank = 117, .offset = 60, .mask = 768},
    {.bank = 117, .offset = 64, .mask = 255},
    {.bank = 72, .mask = 1},
    {.bank = 72, .mask = 2},
    {.bank = 72, .offset = 1, .mask = 1023},
    {.bank = 72, .offset = 16, .mask = 1023},
    {.bank = 72, .offset = 32, .mask = 0x3fff},
    {.bank = 72, .offset = 48, .mask = 0x3fff},
    {.bank = 72, .offset = 64, .mask = 511},
    {.bank = 72, .offset = 80, .mask = 511},
    {.bank = 72, .offset = 96, .mask = 0x3fff},
    {.bank = 72, .offset = 112, .mask = 0x3fff},
    {.bank = 255, .offset = 100, .mask = 0x3fff},
    {.bank = 255, .offset = 124, .mask = 0x3fff},
    {.bank = 255, .offset = 148, .mask = 0x3fff},
    {.bank = 255, .mask = 0x3fff},
    {.bank = 255, .mask = 0x3fff},
    {.bank = 255, .mask = 0x3fff},
    {.bank = 255, .offset = 100, .mask = 0x3fff},
    {.bank = 255, .offset = 124, .mask = 0x3fff},
    {.bank = 255, .offset = 148, .mask = 0x3fff},
    {.bank = 255, .mask = 0x3fff},
    {.bank = 255, .mask = 0x3fff},
    {.bank = 255, .mask = 0x3fff},
    {.bank = 255, .mask = 255},
    {.bank = 255, .mask = 255},
    {.bank = 255, .mask = 255},
    {.bank = 255, .mask = 255},
    {0},
    {0},
    {.bank = 21, .mask = 1},
    {.bank = 21, .mask = 2},
    {.bank = 21, .mask = 8},
    {.bank = 21, .offset = 80, .mask = 0xffff},
    {.bank = 21, .offset = 81, .mask = 0xffff},
    {.bank = 21, .offset = 82, .mask = 0xffff},
    {.bank = 21, .offset = 83, .mask = 0xffff},
    {.bank = 21, .offset = 64, .mask = 0x3fff},
    {.bank = 21, .offset = 65, .mask = 0x3fff},
    {.bank = 21, .offset = 66, .mask = 0x3fff},
    {.bank = 21, .offset = 67, .mask = 0x3fff},
    {.bank = 21, .offset = 16, .mask = 0xffff},
    {.bank = 21, .offset = 24, .mask = 0xffff},
    {.bank = 21, .offset = 32, .mask = 0xffff},
    {.bank = 21, .offset = 48, .mask = 31},
    {.bank = 21, .offset = 50, .mask = 992},
    {.bank = 21, .offset = 52, .mask = 0x7c00},
    {0},
    {0},
    {.bank = 19, .mask = 1},
    {.bank = 19, .mask = 2},
    {.bank = 19, .offset = 1, .mask = 0xffff},
    {.bank = 19, .offset = 2, .mask = 0xffff},
    {.bank = 19, .offset = 3, .mask = 0xffff},
    {.bank = 19, .offset = 4, .mask = 0xffff},
    {.bank = 19, .offset = 5, .mask = 0x3fff},
    {.bank = 19, .offset = 6, .mask = 0x3fff},
    {.bank = 19, .offset = 7, .mask = 0x3fff},
    {.bank = 19, .offset = 8, .mask = 0x3fff},
    {0},
    {0},
    {.bank = 25, .mask = 1},
    {.bank = 25, .mask = 2},
    {.bank = 25, .offset = 1, .mask = 0x1fff},
    {.bank = 25, .offset = 2, .mask = 0x1fff},
    {.bank = 25, .offset = 3, .mask = 31},
    {.bank = 25, .offset = 4, .mask = 255},
    {.bank = 25, .offset = 5, .mask = 2047},
    {.bank = 25, .offset = 6, .mask = 2047},
    {.bank = 25, .offset = 16, .mask = 4095},
    {.bank = 25, .offset = 48, .mask = 4095},
    {.bank = 25, .offset = 80, .mask = 4095},
    {0},
    {0},
    {.bank = 29, .offset = 64, .mask = 1},
    {.bank = 29, .offset = 64, .mask = 2},
    {.bank = 29, .offset = 64, .mask = 4},
    {.bank = 29, .offset = 65, .mask = 4095},
    {.bank = 29, .offset = 66, .mask = 4095},
    {.bank = 29, .offset = 67, .mask = 255},
    {.bank = 29, .offset = 67, .mask = 0xff00},
    {.bank = 29, .offset = 68, .mask = 255},
    {.bank = 29, .offset = 74, .mask = 4095},
    {.bank = 29, .offset = 75, .mask = 4095},
    {.bank = 29, .offset = 80, .mask = 255},
    {.bank = 29, .offset = 96, .mask = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {0},
    {0},
    {.bank = 30, .mask = 1},
    {.bank = 30, .mask = 4},
    {.bank = 30, .mask = 8},
    {.bank = 30, .mask = 16},
    {.bank = 30, .mask = 32},
    {.bank = 30, .mask = 64},
    {.bank = 30, .mask = 128},
    {.bank = 30, .mask = 256},
    {.bank = 255},
    {.bank = 30, .offset = 1, .mask = 0x1fff},
    {.bank = 30, .offset = 2, .mask = 255},
    {.bank = 30, .offset = 2, .mask = 0xff00},
    {.bank = 30, .offset = 6, .mask = 2047},
    {.bank = 30, .offset = 6, .mask = 0x4000},
    {.bank = 30, .offset = 6, .mask = 0x8000},
    {.bank = 30, .offset = 7, .mask = 0xffff},
    {.bank = 30, .offset = 8, .mask = 0x1fff},
    {.bank = 30, .offset = 9, .mask = 0x1fff},
    {.bank = 30, .offset = 10, .mask = 3},
    {.bank = 30, .offset = 10, .mask = 12},
    {.bank = 30, .offset = 11, .mask = 2047},
    {.bank = 30, .offset = 43, .mask = 1},
    {.bank = 30, .offset = 43, .mask = 0x7000},
    {.bank = 30, .offset = 43, .mask = 192},
    {.bank = 30, .offset = 44, .mask = 1023},
    {.bank = 30, .offset = 45, .mask = 1023},
    {.bank = 30, .offset = 46, .mask = 0xffff},
    {.bank = 30, .offset = 48, .mask = 0x3fff},
    {.bank = 30, .offset = 66, .mask = 15},
    {.bank = 30, .offset = 68, .mask = 511},
    {.bank = 30, .offset = 75, .mask = 15},
    {.bank = 30, .offset = 77, .mask = 511},
    {.bank = 30, .offset = 84, .mask = 4095},
    {.bank = 30, .offset = 85, .mask = 0xffff},
    {.bank = 30, .offset = 86, .mask = 0xffff},
    {.bank = 30, .offset = 87, .mask = 0xffff},
    {.bank = 30, .offset = 88, .mask = 0xffff},
    {.bank = 30, .offset = 89, .mask = 4095},
    {.bank = 30, .offset = 90, .mask = 0x3ffff},
    {.bank = 30, .offset = 92, .mask = 0x3ffff},
    {.bank = 30, .offset = 94, .mask = 0x3ffff},
    {.bank = 30, .offset = 96, .mask = 0x3ffff},
    {.bank = 30, .offset = 98, .mask = 4095},
    {.bank = 30, .offset = 99, .mask = 4095},
    {.bank = 30, .offset = 100, .mask = 4095},
    {.bank = 30, .offset = 101, .mask = 4095},
    {.bank = 30, .offset = 102, .mask = 0x3fff},
    {.bank = 30, .offset = 103, .mask = 0x3fff},
    {.bank = 30, .offset = 104, .mask = 0x3fff},
    {.bank = 30, .offset = 105, .mask = 0x3fff},
    {.bank = 30, .offset = 106, .mask = 0xffff},
    {.bank = 30, .offset = 107, .mask = 4095},
    {.bank = 30, .offset = 108, .mask = 4095},
    {.bank = 30, .offset = 109, .mask = 4095},
    {.bank = 30, .offset = 110, .mask = 4095},
    {.bank = 30, .offset = 111, .mask = 0x3fff},
    {.bank = 30, .offset = 112, .mask = 0x3fff},
    {.bank = 30, .offset = 113, .mask = 0x3fff},
    {.bank = 30, .offset = 114, .mask = 0x3fff},
    {.bank = 30, .offset = 115, .mask = 4095},
    {.bank = 30, .offset = 116, .mask = 1023},
    {.bank = 30, .offset = 117, .mask = 1023},
    {.bank = 30, .offset = 118, .mask = 0xffff},
    {.bank = 31, .mask = 15},
    {.bank = 31, .offset = 2, .mask = 511},
    {.bank = 31, .offset = 16, .mask = 1023},
    {.bank = 31, .offset = 17, .mask = 511},
    {.bank = 31, .offset = 18, .mask = 15},
    {.bank = 31, .offset = 19, .mask = 511},
    {.bank = 31, .offset = 20, .mask = 511},
    {.bank = 31, .offset = 21, .mask = 511},
    {.bank = 31, .offset = 24, .mask = 2047},
    {.bank = 31, .offset = 25, .mask = 2047},
    {.bank = 31, .offset = 26, .mask = 2047},
    {.bank = 31, .offset = 27, .mask = 2047},
    {.bank = 31, .offset = 28, .mask = 2047},
    {.bank = 31, .offset = 29, .mask = 2047},
    {.bank = 31, .offset = 30, .mask = 2047},
    {.bank = 31, .offset = 31, .mask = 2047},
    {.bank = 31, .offset = 32, .mask = 15},
    {.bank = 31, .offset = 34, .mask = 511},
    {.bank = 31, .offset = 64, .mask = 1},
    {.bank = 31, .offset = 65, .mask = 63},
    {.bank = 31, .offset = 65, .mask = 0x3f00},
    {.bank = 31, .offset = 66, .mask = 15},
    {.bank = 31, .offset = 68, .mask = 255},
    {.bank = 31, .offset = 72, .mask = 15},
    {.bank = 31, .offset = 74, .mask = 255},
    {.bank = 31, .offset = 78, .mask = 7},
    {.bank = 31, .offset = 80, .mask = 255},
    {0},
    {0},
    {.bank = 32, .mask = 1},
    {.bank = 32, .offset = 1, .mask = 0xffff},
    {.bank = 32, .offset = 16, .mask = 4095},
    {.bank = 32, .offset = 32, .mask = 2047},
    {.bank = 32, .offset = 48, .mask = 0xfffff},
    {0},
    {0},
    {.bank = 22, .mask = 1},
    {.bank = 22, .mask = 6},
    {.bank = 22, .mask = 16},
    {.bank = 22, .mask = 32},
    {.bank = 22, .mask = 64},
    {.bank = 22, .mask = 256},
    {.bank = 22, .offset = 1, .mask = 4095},
    {.bank = 22, .offset = 2, .mask = 4095},
    {.bank = 22, .offset = 3, .mask = 4095},
    {.bank = 22, .offset = 4, .mask = 4095},
    {.bank = 22, .offset = 8, .mask = 255},
    {.bank = 22, .offset = 9, .mask = 4095},
    {.bank = 22, .offset = 10, .mask = 255},
    {.bank = 22, .offset = 13, .mask = 255},
    {.bank = 22, .offset = 16, .mask = 4095},
    {.bank = 22, .offset = 17, .mask = 4095},
    {.bank = 22, .offset = 18, .mask = 4095},
    {.bank = 22, .offset = 19, .mask = 4095},
    {.bank = 22, .offset = 20, .mask = 4095},
    {.bank = 22, .offset = 21, .mask = 4095},
    {.bank = 22, .offset = 22, .mask = 4095},
    {.bank = 22, .offset = 23, .mask = 4095},
    {.bank = 22, .offset = 24, .mask = 4095},
    {.bank = 22, .offset = 25, .mask = 4095},
    {.bank = 22, .offset = 26, .mask = 4095},
    {.bank = 22, .offset = 31, .mask = 2047},
    {.bank = 22, .offset = 36, .mask = 0xffff},
    {.bank = 22, .offset = 42, .mask = 4095},
    {.bank = 22, .offset = 47, .mask = 2047},
    {.bank = 22, .offset = 52, .mask = 0xffff},
    {.bank = 22, .offset = 80, .mask = 1},
    {.bank = 22, .offset = 80, .mask = 2},
    {.bank = 22, .offset = 80, .mask = 4},
    {.bank = 22, .offset = 80, .mask = 8},
    {.bank = 22, .offset = 80, .mask = 16},
    {.bank = 22, .offset = 80, .mask = 32},
    {.bank = 22, .offset = 81, .mask = 15},
    {.bank = 22, .offset = 83, .mask = 4095},
    {.bank = 22, .offset = 89, .mask = 4095},
    {.bank = 22, .offset = 95, .mask = 4095},
    {0},
    {0},
    {.bank = 23, .mask = 1},
    {.bank = 23, .mask = 2},
    {.bank = 23, .mask = 4},
    {.bank = 23, .mask = 8},
    {.bank = 23, .offset = 4, .mask = 255},
    {.bank = 23, .offset = 5, .mask = 255},
    {.bank = 23, .offset = 6, .mask = 4095},
    {.bank = 23, .offset = 7, .mask = 15},
    {.bank = 23, .offset = 8, .mask = 255},
    {0},
    {0},
    {.bank = 24, .mask = 1},
    {.bank = 24, .mask = 2},
    {.bank = 24, .mask = 4},
    {.bank = 24, .mask = 8},
    {.bank = 24, .mask = 16},
    {.bank = 24, .mask = 32},
    {.bank = 24, .offset = 4, .mask = 15},
    {.bank = 24, .offset = 6, .mask = 4095},
    {.bank = 24, .offset = 12, .mask = 4095},
    {.bank = 24, .offset = 18, .mask = 4095},
    {.bank = 24, .offset = 25, .mask = 4095},
    {.bank = 24, .offset = 25, .mask = 0xf000},
    {0},
    {0},
    {.bank = 255},
    {.bank = 33, .mask = 1},
    {.bank = 33, .offset = 116, .mask = 768},
    {.bank = 33, .mask = 12},
    {.bank = 33, .mask = 48},
    {.bank = 33, .mask = 64},
    {.bank = 33, .mask = 128},
    {.bank = 33, .mask = 512},
    {.bank = 33, .mask = 2048},
    {.bank = 33, .mask = 0x1000},
    {.bank = 33, .mask = 0x2000},
    {.bank = 33, .mask = 0xc000},
    {.bank = 33, .offset = 1, .mask = 1},
    {.bank = 33, .offset = 1, .mask = 2},
    {.bank = 33, .offset = 1, .mask = 4},
    {.bank = 33, .offset = 1, .mask = 8},
    {.bank = 33, .offset = 1, .mask = 16},
    {.bank = 33, .offset = 1, .mask = 32},
    {.bank = 33, .offset = 1, .mask = 128},
    {.bank = 33, .offset = 1, .mask = 0xff00},
    {.bank = 33, .offset = 2, .mask = 4095},
    {.bank = 33, .offset = 2, .mask = 0xc000},
    {.bank = 33, .offset = 3, .mask = 4095},
    {.bank = 33, .offset = 3, .mask = 0xc000},
    {.bank = 33, .offset = 4, .mask = 255},
    {.bank = 33, .offset = 4, .mask = 0xff00},
    {.bank = 33, .offset = 7, .mask = 255},
    {.bank = 33, .offset = 7, .mask = 0x7f00},
    {.bank = 33, .offset = 7, .mask = 0x8000},
    {.bank = 33, .offset = 8, .mask = 15},
    {.bank = 33, .offset = 8, .mask = 240},
    {.bank = 33, .offset = 8, .mask = 3840},
    {.bank = 33, .offset = 12, .mask = 1},
    {.bank = 33, .offset = 12, .mask = 2},
    {.bank = 33, .offset = 12, .mask = 4},
    {.bank = 33, .offset = 12, .mask = 0xff00},
    {.bank = 33, .offset = 13, .mask = 7},
    {.bank = 33, .offset = 13, .mask = 48},
    {.bank = 33, .offset = 13, .mask = 1792},
    {.bank = 33, .offset = 13, .mask = 0x3000},
    {.bank = 33, .offset = 18, .mask = 255},
    {.bank = 33, .offset = 20, .mask = 255},
    {.bank = 33, .offset = 22, .mask = 255},
    {.bank = 33, .offset = 23, .mask = 4095},
    {.bank = 33, .offset = 24, .mask = 4095},
    {.bank = 33, .offset = 26, .mask = 2047},
    {.bank = 33, .offset = 40, .mask = 255},
    {.bank = 33, .offset = 48, .mask = 255},
    {.bank = 33, .offset = 56, .mask = 255},
    {.bank = 33, .offset = 80, .mask = 1},
    {.bank = 33, .offset = 80, .mask = 16},
    {.bank = 33, .offset = 80, .mask = 1792},
    {.bank = 33, .offset = 81, .mask = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 34, .mask = 4095},
    {.bank = 34, .offset = 9, .mask = 4095},
    {.bank = 34, .offset = 10, .mask = 4095},
    {.bank = 34, .offset = 11, .mask = 0x1fff},
    {.bank = 34, .offset = 12, .mask = 0x1fff},
    {.bank = 34, .offset = 13, .mask = 31},
    {.bank = 34, .offset = 13, .mask = 0x1f00},
    {.bank = 34, .offset = 16, .mask = 511},
    {.bank = 34, .offset = 32, .mask = 511},
    {.bank = 35, .mask = 15},
    {.bank = 35, .mask = 0xff00},
    {.bank = 35, .offset = 1, .mask = 255},
    {.bank = 35, .offset = 2, .mask = 255},
    {.bank = 35, .offset = 3, .mask = 3},
    {.bank = 35, .offset = 3, .mask = 1792},
    {.bank = 35, .offset = 4, .mask = 127},
    {.bank = 35, .offset = 5, .mask = 127},
    {.bank = 35, .offset = 6, .mask = 255},
    {.bank = 35, .offset = 7, .mask = 15},
    {.bank = 35, .offset = 7, .mask = 0x7ff0},
    {.bank = 35, .offset = 8, .mask = 1},
    {.bank = 35, .offset = 9, .mask = 0xffff},
    {.bank = 35, .offset = 11, .mask = 1023},
    {.bank = 35, .offset = 12, .mask = 1},
    {.bank = 35, .offset = 13, .mask = 0xffff},
    {.bank = 35, .offset = 15, .mask = 1023},
    {.bank = 35, .offset = 16, .mask = 63},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {0},
    {0},
    {.bank = 33, .offset = 88, .mask = 1},
    {.bank = 33, .offset = 89, .mask = 4095},
    {.bank = 33, .offset = 90, .mask = 4095},
    {.bank = 33, .offset = 91, .mask = 4095},
    {.bank = 33, .offset = 92, .mask = 0xffff},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {0},
    {0},
    {.bank = 23, .offset = 32, .mask = 1},
    {.bank = 23, .offset = 32, .mask = 2},
    {.bank = 23, .offset = 33, .mask = 15},
    {.bank = 23, .offset = 34, .mask = 1023},
    {.bank = 23, .offset = 35, .mask = 31},
    {.bank = 23, .offset = 36, .mask = 1023},
    {.bank = 23, .offset = 37, .mask = 7},
    {.bank = 23, .offset = 38, .mask = 7},
    {.bank = 23, .offset = 39, .mask = 7},
    {.bank = 23, .offset = 40, .mask = 1023},
    {.bank = 23, .offset = 48, .mask = 4095},
    {.bank = 23, .offset = 53, .mask = 2047},
    {.bank = 23, .offset = 58, .mask = 0xffff},
    {.bank = 23, .offset = 64, .mask = 15},
    {.bank = 23, .offset = 65, .mask = 255},
    {0},
    {0},
    {.bank = 37, .mask = 1},
    {.bank = 37, .mask = 16},
    {.bank = 37, .mask = 256},
    {.bank = 37, .mask = 1024},
    {.bank = 37, .mask = 0x3000},
    {.bank = 37, .mask = 0x8000},
    {.bank = 37, .offset = 1, .mask = 0xffff},
    {.bank = 37, .offset = 2, .mask = 63},
    {.bank = 37, .offset = 4, .mask = 63},
    {.bank = 37, .offset = 5, .mask = 15},
    {.bank = 37, .offset = 7, .mask = 15},
    {.bank = 37, .offset = 9, .mask = 255},
    {.bank = 37, .offset = 27, .mask = 7},
    {.bank = 37, .offset = 28, .mask = 255},
    {.bank = 37, .offset = 29, .mask = 1},
    {.bank = 37, .offset = 29, .mask = 2},
    {.bank = 37, .offset = 29, .mask = 4},
    {.bank = 37, .offset = 29, .mask = 112},
    {.bank = 37, .offset = 30, .mask = 255},
    {.bank = 37, .offset = 31, .mask = 31},
    {.bank = 37, .offset = 32, .mask = 7},
    {.bank = 37, .offset = 33, .mask = 255},
    {.bank = 37, .offset = 34, .mask = 31},
    {.bank = 37, .offset = 35, .mask = 15},
    {.bank = 37, .offset = 36, .mask = 255},
    {0},
    {0},
    {.bank = 56, .mask = 1},
    {.bank = 56, .offset = 8, .mask = 0x1fff},
    {.bank = 56, .offset = 17, .mask = 0x1fff},
    {.bank = 56, .offset = 18, .mask = 0x1fff},
    {.bank = 56, .offset = 19, .mask = 0x1fff},
    {.bank = 255},
    {.bank = 255},
    {0},
    {0},
    {.bank = 56, .offset = 32, .mask = 1},
    {.bank = 56, .offset = 32, .mask = 2},
    {.bank = 56, .offset = 32, .mask = 4},
    {.bank = 56, .offset = 32, .mask = 8},
    {.bank = 56, .offset = 32, .mask = 48},
    {.bank = 56, .offset = 32, .mask = 192},
    {.bank = 56, .offset = 32, .mask = 768},
    {.bank = 56, .offset = 32, .mask = 3072},
    {.bank = 56, .offset = 32, .mask = 0x3000},
    {.bank = 56, .offset = 32, .mask = 0x4000},
    {.bank = 56, .offset = 32, .mask = 0x8000},
    {.bank = 56, .offset = 33, .mask = 1},
    {.bank = 56, .offset = 33, .mask = 2},
    {.bank = 56, .offset = 33, .mask = 4},
    {.bank = 56, .offset = 33, .mask = 8},
    {.bank = 56, .offset = 33, .mask = 16},
    {.bank = 56, .offset = 33, .mask = 32},
    {.bank = 56, .offset = 33, .mask = 64},
    {.bank = 56, .offset = 33, .mask = 128},
    {.bank = 56, .offset = 33, .mask = 256},
    {.bank = 56, .offset = 33, .mask = 512},
    {.bank = 56, .offset = 33, .mask = 1024},
    {.bank = 56, .offset = 33, .mask = 2048},
    {.bank = 56, .offset = 33, .mask = 0x1000},
    {.bank = 56, .offset = 33, .mask = 0x2000},
    {.bank = 56, .offset = 33, .mask = 0x4000},
    {.bank = 56, .offset = 52, .mask = 255},
    {.bank = 56, .offset = 56, .mask = 0xff00},
    {.bank = 56, .offset = 61, .mask = 15},
    {.bank = 56, .offset = 63, .mask = 15},
    {.bank = 56, .offset = 65, .mask = 1023},
    {.bank = 56, .offset = 65, .mask = 0xe000},
    {.bank = 56, .offset = 66, .mask = 255},
    {.bank = 56, .offset = 84, .mask = 1023},
    {.bank = 56, .offset = 93, .mask = 1023},
    {.bank = 56, .offset = 102, .mask = 1023},
    {.bank = 56, .offset = 111, .mask = 1023},
    {.bank = 56, .offset = 120, .mask = 15},
    {.bank = 56, .offset = 122, .mask = 511},
    {.bank = 56, .offset = 122, .mask = 0xfc00},
    {.bank = 56, .offset = 123, .mask = 255},
    {.bank = 56, .offset = 127, .mask = 0xff00},
    {.bank = 57, .offset = 64, .mask = 15},
    {.bank = 57, .offset = 66, .mask = 15},
    {.bank = 57, .offset = 68, .mask = 1023},
    {.bank = 57, .offset = 102, .mask = 0xfc00},
    {.bank = 57, .offset = 103, .mask = 0xfc00},
    {.bank = 57, .offset = 104, .mask = 255},
    {.bank = 57, .offset = 108, .mask = 0xff00},
    {.bank = 57, .offset = 113, .mask = 15},
    {.bank = 57, .offset = 115, .mask = 15},
    {.bank = 57, .offset = 117, .mask = 63},
    {.bank = 57, .offset = 117, .mask = 0xff80},
    {.bank = 57, .offset = 118, .mask = 63},
    {.bank = 57, .offset = 118, .mask = 0xff80},
    {.bank = 57, .offset = 119, .mask = 63},
    {.bank = 57, .offset = 119, .mask = 0xff80},
    {.bank = 57, .offset = 120, .mask = 63},
    {.bank = 57, .offset = 120, .mask = 0xff00},
    {.bank = 57, .offset = 121, .mask = 1023},
    {.bank = 57, .offset = 121, .mask = 0xf000},
    {.bank = 57, .offset = 122, .mask = 63},
    {.bank = 57, .offset = 123, .mask = 255},
    {.bank = 57, .offset = 122, .mask = 0xff00},
    {.bank = 57, .offset = 123, .mask = 0xff00},
    {.bank = 56, .offset = 34, .mask = 255},
    {0},
    {0},
    {.bank = 57, .mask = 1},
    {.bank = 255, .mask = 4095},
    {.bank = 255, .mask = 4095},
    {.bank = 255, .mask = 4095},
    {.bank = 57, .offset = 2, .mask = 1},
    {.bank = 57, .offset = 3, .mask = 1023},
    {0},
    {0},
    {.bank = 57, .offset = 16, .mask = 1},
    {.bank = 57, .offset = 21, .mask = 0x1fff},
    {.bank = 57, .offset = 18, .mask = 1},
    {0},
    {0},
    {.bank = 51, .mask = 1},
    {.bank = 51, .mask = 2},
    {.bank = 51, .mask = 4},
    {.bank = 51, .mask = 8},
    {.bank = 51, .mask = 16},
    {.bank = 51, .mask = 32},
    {.bank = 51, .mask = 64},
    {.bank = 51, .mask = 128},
    {.bank = 51, .mask = 768},
    {.bank = 51, .offset = 84, .mask = 127},
    {.bank = 51, .offset = 84, .mask = 0x7f00},
    {.bank = 51, .offset = 85, .mask = 127},
    {.bank = 51, .offset = 85, .mask = 0x7f00},
    {.bank = 51, .offset = 90, .mask = 127},
    {.bank = 51, .offset = 90, .mask = 0x7f00},
    {.bank = 51, .offset = 96, .mask = 511},
    {.bank = 51, .offset = 112, .mask = 511},
    {.bank = 52, .mask = 255},
    {.bank = 52, .offset = 1, .mask = 0x1f00},
    {.bank = 52, .offset = 2, .mask = 3},
    {.bank = 52, .offset = 3, .mask = 255},
    {.bank = 52, .offset = 4, .mask = 0x1f00},
    {.bank = 52, .offset = 5, .mask = 3},
    {.bank = 52, .offset = 6, .mask = 511},
    {.bank = 52, .offset = 8, .mask = 511},
    {.bank = 52, .offset = 10, .mask = 511},
    {.bank = 52, .offset = 12, .mask = 511},
    {.bank = 52, .offset = 14, .mask = 15},
    {.bank = 52, .offset = 15, .mask = 511},
    {.bank = 52, .offset = 24, .mask = 255},
    {.bank = 52, .offset = 48, .mask = 255},
    {.bank = 52, .offset = 54, .mask = 15},
    {.bank = 52, .offset = 55, .mask = 0x1f00},
    {.bank = 52, .offset = 56, .mask = 255},
    {.bank = 52, .offset = 59, .mask = 255},
    {.bank = 52, .offset = 64, .mask = 15},
    {.bank = 52, .offset = 66, .mask = 255},
    {.bank = 52, .offset = 70, .mask = 15},
    {.bank = 52, .offset = 72, .mask = 255},
    {.bank = 52, .offset = 96, .mask = 15},
    {.bank = 52, .offset = 98, .mask = 1023},
    {.bank = 52, .offset = 105, .mask = 2047},
    {.bank = 52, .offset = 112, .mask = 15},
    {.bank = 52, .offset = 114, .mask = 1023},
    {.bank = 52, .offset = 121, .mask = 2047},
    {.bank = 53, .mask = 255},
    {.bank = 53, .offset = 5, .mask = 255},
    {.bank = 53, .offset = 10, .mask = 1023},
    {.bank = 53, .offset = 16, .mask = 255},
    {.bank = 53, .offset = 24, .mask = 255},
    {.bank = 53, .offset = 30, .mask = 0x1fff},
    {.bank = 53, .offset = 31, .mask = 0x1fff},
    {.bank = 53, .offset = 32, .mask = 2047},
    {.bank = 53, .offset = 33, .mask = 2047},
    {.bank = 53, .offset = 35, .mask = 15},
    {.bank = 53, .offset = 37, .mask = 255},
    {.bank = 53, .offset = 56, .mask = 2047},
    {.bank = 53, .offset = 65, .mask = 2047},
    {.bank = 53, .offset = 74, .mask = 15},
    {.bank = 53, .offset = 76, .mask = 15},
    {.bank = 53, .offset = 78, .mask = 255},
    {.bank = 53, .offset = 82, .mask = 255},
    {.bank = 53, .offset = 86, .mask = 255},
    {.bank = 53, .offset = 94, .mask = 15},
    {.bank = 53, .offset = 94, .mask = 240},
    {.bank = 53, .offset = 96, .mask = 255},
    {.bank = 60, .mask = 2},
    {.bank = 60, .mask = 4},
    {.bank = 60, .mask = 8},
    {.bank = 60, .mask = 16},
    {.bank = 60, .mask = 32},
    {.bank = 60, .mask = 64},
    {.bank = 60, .offset = 16, .mask = 255},
    {.bank = 60, .offset = 20, .mask = 15},
    {.bank = 60, .offset = 23, .mask = 255},
    {.bank = 60, .offset = 35, .mask = 255},
    {.bank = 60, .offset = 36, .mask = 0x1fff},
    {.bank = 60, .offset = 37, .mask = 1023},
    {.bank = 60, .offset = 38, .mask = 1023},
    {.bank = 60, .offset = 39, .mask = 255},
    {.bank = 60, .offset = 40, .mask = 15},
    {.bank = 60, .offset = 42, .mask = 255},
    {.bank = 60, .offset = 48, .mask = 4095},
    {.bank = 60, .offset = 57, .mask = 4095},
    {0},
    {0},
    {.bank = 61, .mask = 1},
    {.bank = 61, .offset = 4, .mask = 1023},
    {.bank = 61, .offset = 5, .mask = 1023},
    {.bank = 61, .offset = 6, .mask = 1023},
    {.bank = 61, .offset = 7, .mask = 1023},
    {.bank = 61, .offset = 8, .mask = 1023},
    {.bank = 61, .offset = 9, .mask = 1023},
    {.bank = 61, .offset = 10, .mask = 1023},
    {.bank = 61, .offset = 11, .mask = 1023},
    {.bank = 61, .offset = 12, .mask = 1023},
    {.bank = 61, .offset = 13, .mask = 1023},
    {.bank = 61, .offset = 16, .mask = 3},
    {.bank = 61, .offset = 18, .mask = 1023},
    {.bank = 61, .offset = 19, .mask = 15},
    {.bank = 61, .offset = 22, .mask = 127},
    {.bank = 61, .offset = 23, .mask = 127},
    {.bank = 61, .offset = 24, .mask = 127},
    {.bank = 61, .offset = 27, .mask = 255},
    {.bank = 61, .offset = 28, .mask = 511},
    {.bank = 61, .offset = 29, .mask = 1},
    {.bank = 61, .offset = 32, .mask = 255},
    {0},
    {0},
    {.bank = 58, .mask = 1},
    {.bank = 58, .offset = 1, .mask = 1},
    {.bank = 58, .offset = 1, .mask = 48},
    {.bank = 58, .offset = 2, .mask = 255},
    {.bank = 58, .offset = 3, .mask = 255},
    {.bank = 58, .offset = 3, .mask = 0x3f00},
    {.bank = 58, .offset = 4, .mask = 255},
    {.bank = 58, .offset = 5, .mask = 255},
    {.bank = 58, .offset = 5, .mask = 0x3f00},
    {.bank = 58, .offset = 6, .mask = 2047},
    {.bank = 58, .offset = 7, .mask = 255},
    {.bank = 58, .offset = 8, .mask = 0xffff},
    {.bank = 58, .offset = 16, .mask = 0xffff},
    {.bank = 58, .offset = 24, .mask = 0xffff},
    {.bank = 58, .offset = 32, .mask = 0xffff},
    {.bank = 58, .offset = 40, .mask = 0xffff},
    {.bank = 58, .offset = 48, .mask = 255},
    {.bank = 58, .offset = 56, .mask = 255},
    {0},
    {0},
    {.bank = 33, .mask = 256},
    {.bank = 33, .offset = 116, .mask = 7},
    {.bank = 33, .offset = 5, .mask = 1},
    {.bank = 33, .offset = 5, .mask = 2},
    {.bank = 33, .offset = 5, .mask = 4},
    {.bank = 33, .offset = 5, .mask = 0x1f00},
    {.bank = 33, .offset = 64, .mask = 1},
    {.bank = 33, .offset = 64, .mask = 2},
    {.bank = 33, .offset = 64, .mask = 240},
    {.bank = 33, .offset = 65, .mask = 3},
    {.bank = 33, .offset = 66, .mask = 255},
    {.bank = 33, .offset = 67, .mask = 63},
    {.bank = 33, .offset = 68, .mask = 255},
    {.bank = 33, .offset = 69, .mask = 63},
    {.bank = 33, .offset = 70, .mask = 1},
    {.bank = 33, .offset = 71, .mask = 15},
    {.bank = 33, .offset = 72, .mask = 15},
    {.bank = 33, .offset = 73, .mask = 15},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {.bank = 255},
    {0},
    {0},
    {.bank = 48, .mask = 1},
    {.bank = 48, .mask = 2},
    {.bank = 48, .mask = 4},
    {.bank = 48, .mask = 8},
    {.bank = 48, .mask = 48},
    {.bank = 48, .mask = 64},
    {.bank = 48, .mask = 128},
    {.bank = 48, .mask = 256},
    {.bank = 48, .mask = 512},
    {.bank = 48, .mask = 1024},
    {.bank = 48, .mask = 2048},
    {.bank = 48, .mask = 0x1000},
    {.bank = 48, .mask = 0x2000},
    {.bank = 48, .mask = 0x4000},
    {.bank = 48, .mask = 0x8000},
    {.bank = 48, .offset = 1, .mask = 15},
    {.bank = 48, .offset = 2, .mask = 255},
    {.bank = 48, .offset = 10, .mask = 255},
    {.bank = 48, .offset = 14, .mask = 2047},
    {.bank = 48, .offset = 15, .mask = 2047},
    {.bank = 48, .offset = 16, .mask = 0x1fff},
    {.bank = 48, .offset = 17, .mask = 0x1fff},
    {.bank = 48, .offset = 18, .mask = 511},
    {.bank = 48, .offset = 20, .mask = 15},
    {.bank = 48, .offset = 20, .mask = 0xff00},
    {.bank = 48, .offset = 24, .mask = 255},
    {.bank = 48, .offset = 32, .mask = 255},
    {.bank = 48, .offset = 40, .mask = 255},
    {.bank = 48, .offset = 48, .mask = 255},
    {.bank = 48, .offset = 50, .mask = 255},
    {.bank = 48, .offset = 56, .mask = 255},
    {.bank = 48, .offset = 64, .mask = 255},
    {.bank = 48, .offset = 76, .mask = 255},
    {.bank = 48, .offset = 77, .mask = 0x1fff},
    {.bank = 48, .offset = 78, .mask = 1023},
    {.bank = 48, .offset = 79, .mask = 1023},
    {.bank = 48, .offset = 80, .mask = 255},
    {.bank = 48, .offset = 84, .mask = 15},
    {.bank = 48, .offset = 84, .mask = 240},
    {.bank = 48, .offset = 85, .mask = 31},
    {.bank = 48, .offset = 86, .mask = 15},
    {.bank = 48, .offset = 88, .mask = 255},
    {.bank = 48, .offset = 96, .mask = 255},
    {.bank = 48, .offset = 104, .mask = 255},
    {.bank = 48, .offset = 105, .mask = 15},
    {.bank = 48, .offset = 108, .mask = 255},
    {.bank = 48, .offset = 111, .mask = 1},
    {.bank = 48, .offset = 112, .mask = 0x1fff},
    {.bank = 48, .offset = 120, .mask = 15},
    {.bank = 49, .offset = 64, .mask = 255},
    {.bank = 49, .offset = 68, .mask = 1},
    {.bank = 49, .offset = 70, .mask = 4095},
    {.bank = 49, .offset = 71, .mask = 4095},
    {.bank = 49, .offset = 72, .mask = 255},
    {.bank = 49, .offset = 76, .mask = 15},
    {.bank = 49, .offset = 80, .mask = 255},
    {.bank = 49, .offset = 88, .mask = 255},
    {0},
    {0},
    {.bank = 68, .mask = 1},
    {.bank = 68, .mask = 2},
    {.bank = 68, .mask = 8},
    {.bank = 68, .mask = 16},
    {.bank = 68, .mask = 32},
    {.bank = 68, .mask = 64},
    {.bank = 68, .mask = 128},
    {.bank = 68, .mask = 768},
    {.bank = 68, .offset = 84, .mask = 0x7f00},
    {.bank = 68, .offset = 85, .mask = 0x7f00},
    {.bank = 68, .offset = 112, .mask = 511},
    {.bank = 69, .mask = 255},
    {.bank = 69, .offset = 1, .mask = 0x1f00},
    {.bank = 69, .offset = 2, .mask = 3},
    {.bank = 69, .offset = 10, .mask = 511},
    {.bank = 69, .offset = 12, .mask = 511},
    {.bank = 69, .offset = 24, .mask = 255},
    {.bank = 69, .offset = 48, .mask = 255},
    {.bank = 69, .offset = 54, .mask = 15},
    {.bank = 69, .offset = 55, .mask = 0x1f00},
    {.bank = 69, .offset = 56, .mask = 255},
    {.bank = 69, .offset = 59, .mask = 255},
    {.bank = 70, .mask = 255},
    {.bank = 70, .offset = 5, .mask = 255},
    {.bank = 70, .offset = 10, .mask = 1023},
    {.bank = 70, .offset = 16, .mask = 255},
    {.bank = 70, .offset = 24, .mask = 255},
    {.bank = 70, .offset = 30, .mask = 0x1fff},
    {.bank = 70, .offset = 31, .mask = 0x1fff},
    {.bank = 70, .offset = 32, .mask = 2047},
    {.bank = 70, .offset = 33, .mask = 2047},
    {.bank = 70, .offset = 35, .mask = 15},
    {.bank = 70, .offset = 37, .mask = 255},
    {.bank = 70, .offset = 40, .mask = 15},
    {.bank = 70, .offset = 42, .mask = 1023},
    {.bank = 70, .offset = 49, .mask = 2047},
    {.bank = 70, .offset = 56, .mask = 2047},
    {.bank = 70, .offset = 65, .mask = 2047},
    {.bank = 70, .offset = 74, .mask = 15},
    {.bank = 70, .offset = 76, .mask = 15},
    {.bank = 70, .offset = 78, .mask = 255},
    {.bank = 70, .offset = 82, .mask = 255},
    {.bank = 70, .offset = 86, .mask = 255},
    {.bank = 70, .offset = 96, .mask = 255},
    {.bank = 60, .offset = 8, .mask = 2},
    {.bank = 60, .offset = 8, .mask = 4},
    {.bank = 60, .offset = 8, .mask = 8},
    {.bank = 60, .offset = 8, .mask = 32},
    {.bank = 60, .offset = 8, .mask = 64},
    {.bank = 60, .offset = 80, .mask = 255},
    {.bank = 60, .offset = 84, .mask = 15},
    {.bank = 60, .offset = 87, .mask = 255},
    {.bank = 60, .offset = 99, .mask = 255},
    {.bank = 60, .offset = 100, .mask = 0x1fff},
    {.bank = 60, .offset = 101, .mask = 1023},
    {.bank = 60, .offset = 102, .mask = 1023},
    {0},
    {0},
    {.bank = 60, .offset = 8, .mask = 16},
    {.bank = 60, .offset = 103, .mask = 0x1fff},
    {.bank = 60, .offset = 104, .mask = 0x1fff},
    {.bank = 60, .offset = 105, .mask = 2047},
    {.bank = 60, .offset = 106, .mask = 2047},
    {.bank = 60, .offset = 107, .mask = 0xffff},
    {.bank = 60, .offset = 108, .mask = 1023},
    {.bank = 60, .offset = 109, .mask = 1023},
    {.bank = 60, .offset = 110, .mask = 1023},
    {.bank = 60, .offset = 111, .mask = 31},
    {0},
    {0},
    {.bank = 62, .offset = 32, .mask = 1},
    {.bank = 62, .offset = 32, .mask = 12},
    {.bank = 62, .offset = 32, .mask = 16},
    {.bank = 62, .offset = 33, .mask = 15},
    {.bank = 62, .offset = 34, .mask = 240},
    {.bank = 62, .offset = 38, .mask = 255},
    {.bank = 62, .offset = 41, .mask = 255},
    {.bank = 62, .offset = 44, .mask = 255},
    {.bank = 62, .offset = 47, .mask = 255},
    {.bank = 62, .offset = 56, .mask = 255},
    {0},
    {0},
    {.bank = 62, .offset = 64, .mask = 1},
    {.bank = 62, .offset = 65, .mask = 64},
    {.bank = 62, .offset = 65, .mask = 128},
    {.bank = 255, .mask = 1023},
    {.bank = 255, .mask = 1023},
    {.bank = 255, .mask = 1023},
    {.bank = 62, .offset = 75, .mask = 1},
    {.bank = 62, .offset = 76, .mask = 1023},
    {.bank = 62, .offset = 77, .mask = 1023},
    {.bank = 62, .offset = 78, .mask = 1023},
    {0},
    {0},
    {.bank = 62, .offset = 96, .mask = 1},
    {.bank = 62, .offset = 96, .mask = 2},
    {.bank = 62, .offset = 97, .mask = 255},
    {.bank = 62, .offset = 98, .mask = 127},
    {.bank = 62, .offset = 99, .mask = 0xffff},
    {0},
    {0},
    {.bank = 62, .offset = 104, .mask = 1},
    {.bank = 62, .offset = 104, .mask = 2},
    {.bank = 62, .offset = 104, .mask = 12},
    {.bank = 62, .offset = 105, .mask = 1023},
    {.bank = 62, .offset = 114, .mask = 2047},
    {.bank = 62, .offset = 115, .mask = 2047},
    {.bank = 62, .offset = 116, .mask = 2047},
    {.bank = 62, .offset = 118, .mask = 1023},
    {.bank = 62, .offset = 119, .mask = 1023},
    {.bank = 62, .offset = 120, .mask = 1023},
    {.bank = 62, .offset = 121, .mask = 1023},
    {0},
    {0},
    {.bank = 57, .offset = 48, .mask = 1},
    {.bank = 57, .offset = 49, .mask = 1023},
    {.bank = 57, .offset = 50, .mask = 1023},
    {.bank = 57, .offset = 51, .mask = 1023},
    {.bank = 57, .offset = 52, .mask = 4095},
    {.bank = 57, .offset = 53, .mask = 4095},
    {.bank = 57, .offset = 54, .mask = 4095},
    {.bank = 57, .offset = 55, .mask = 1023},
    {.bank = 57, .offset = 56, .mask = 1023},
    {.bank = 57, .offset = 57, .mask = 1023},
    {.bank = 57, .offset = 58, .mask = 1023},
    {.bank = 57, .offset = 59, .mask = 1023},
    {.bank = 57, .offset = 60, .mask = 1023},
    {.bank = 57, .offset = 61, .mask = 1023},
    {.bank = 57, .offset = 62, .mask = 1023},
    {.bank = 57, .offset = 63, .mask = 1023},
};

void WriteRegs(ISP_CFG_BUF_HANDLE iq_dbg, HalIspRegShadow_t *handle, HalIspRegShadowPerFrame_t *handle1, MS_U8 *src, MS_U32 tag);
int IspRegSetINIT(iq_handle_t *handle);
int IspRegSetDECOMP(iq_handle_t *handle, IQ_DECOMP_CFG *cfg);
int IspRegSetBNR(iq_handle_t *handle, IQ_BNR_CFG *cfg);
void IspPerframeRegSetNR3D(iq_handle_t *handle);
int IspRegSetNR3D(iq_handle_t *handle, IQ_NR3D_CFG *cfg);
int IspRegSetNR3D_P1(iq_handle_t *handle, IQ_NR3D_P1_CFG *cfg);
int IspRegSetFPN(iq_handle_t *handle, IQ_FPN_CFG *cfg);
int IspRegSetFPN_P1(iq_handle_t *handle, IQ_FPN_P1_CFG *cfg);
int IspRegSetDOBC(iq_handle_t *handle, IQ_DOBC_CFG *cfg);
int IspRegSetOBC_P1(iq_handle_t *handle, IQ_OBC_P1_CFG *cfg);
int IspRegSetOBC_P2(iq_handle_t *handle, IQ_OBC_P2_CFG *cfg);
int IspRegSetGAMA_16to16_ISP(iq_handle_t *handle, IQ_GAMA_16to16_ISP_CFG *cfg);
int IspRegSetGAMA_C2C_P1_ISP(iq_handle_t *handle, IQ_GAMA_C2C_P1_ISP_CFG *cfg);
int IspRegSetLSC(iq_handle_t *handle, IQ_LSC_CFG *cfg);
int IspRegSetLSC_P1(iq_handle_t *handle, IQ_LSC_P1_CFG *cfg);
int IspRegSetALSC_MirrorFlipTbl(MS_U16 *src, MS_U16 *dst, IQ_ORIT orit_cur, MS_U8 tblW, MS_U8 tblH);
MS_S32 IspRegSetALSC_MirrorFlip(iq_handle_t *handle, char MirrorFlip);
int IspRegSetALSC_P1(iq_handle_t *handle, IQ_ALSC_P1_CFG *cfg);
int IspRegSetUVM(iq_handle_t *handle, IQ_UVM_CFG *cfg);
int IspRegSetDARK_SHADING(iq_handle_t *handle, IQ_DARK_SHADING_CFG *cfg);
int IspRegSetDEFOG(iq_handle_t *handle, IQ_DEFOG_CFG *cfg);
int IspRegSetYC_CT(iq_handle_t *handle, IQ_YC_CT_CFG *cfg);
int IspRegSetHDR(iq_handle_t *handle, IQ_HDR_CFG *cfg);
int IspRegSetGAMA_16to12(iq_handle_t *handle, IQ_GAMA_16to12_CFG *cfg);
int IspRegSetDPC(iq_handle_t *handle, IQ_DPC_CFG *cfg);
int IspRegSetGE(iq_handle_t *handle, IQ_GE_CFG *cfg);
int IspRegSetANTICT(iq_handle_t *handle, IQ_ANTICT_CFG *cfg);
int IspRegSetRGBIR(iq_handle_t *handle, IQ_RGBIR_CFG *cfg);
int IspRegSetLOG(iq_handle_t *handle, IQ_LOG_CFG *cfg);
int IspRegSetGAMA_12to16(iq_handle_t *handle, IQ_GAMA_12to16_CFG *cfg);
void IspRegSetWDRLOC_LocalSizeEX(HalIspRegShadowPerFrame_t *handle, u16 u16Width, u16 u16Height, u16 u16Bg1Num, u8 u8Bg2Num, u8 u8Bg2Ly3Num, u8 *u8Bg1NumW, u8 *u8Bg1NumH, u8 *u8Bg2Ly2NumW, u8 *u8Bg2Ly2NumH, u8 *u8Bg2Ly3NumW, u8 *u8Bg2Ly3NumH);
int IspRegSetSpikeNR(iq_handle_t *handle, IQ_SpikeNR_CFG *cfg);
int IspRegSetSDC(iq_handle_t *handle, IQ_SDC_CFG *cfg);
int IspRegSetDM(iq_handle_t *handle, IQ_DM_CFG *cfg);
int IspRegSetCCM(iq_handle_t *handle, IQ_CCM_CFG *cfg);
int IspRegSetHSV(iq_handle_t *handle, IQ_HSV_CFG *cfg);
int IspRegSetR2Y(iq_handle_t *handle, IQ_R2Y_CFG *cfg);
int IspRegSetNLM(iq_handle_t *handle, IQ_NLM_CFG *cfg);
int IspRegSetXNR(iq_handle_t *handle, IQ_XNR_CFG *cfg);
int IspRegSetYEE(iq_handle_t *handle, IQ_YEE_CFG *cfg);
int IspRegSetYEE1(iq_handle_t *handle, IQ_YEE1_CFG *cfg);
int IspRegSetSIIR(iq_handle_t *handle, IQ_SIIR_CFG *cfg);
int IspRegSetACLUT(iq_handle_t *handle, IQ_ACLUT_CFG *cfg);
int IspRegSetGNR(iq_handle_t *handle, IQ_GNR_CFG *cfg);
int IspRegSetWDRGBL(iq_handle_t *handle, IQ_WDRGBL_CFG *cfg);
int IspRegSetLCE(iq_handle_t *handle, IQ_LCE_CFG *cfg);
int IspRegSetDLC(iq_handle_t *handle, IQ_DLC_CFG *cfg);
int IspRegSetUVC(iq_handle_t *handle, IQ_UVC_CFG *cfg);
int IspRegSetIXC(iq_handle_t *handle, IQ_IXC_CFG *cfg);
int IspRegSetFCC(iq_handle_t *handle, IQ_FCC_CFG *cfg);
int IspRegSetACK(iq_handle_t *handle, IQ_ACK_CFG *cfg);
int IspRegSetADJUV(iq_handle_t *handle, IQ_ADJUV_CFG *cfg);
int IspRegSetMXNR(iq_handle_t *handle, IQ_MXNR_CFG *cfg);
int IspRegSetYCUVM10(iq_handle_t *handle, IQ_YCUVM10_CFG *cfg);
int IspRegSetROI(iq_handle_t *handle);
int IspRegSetCOLORTRANS(iq_handle_t *handle, IQ_COLORTRANS_CFG *cfg);
int IspMLoadSetFPN_DF(iq_handle_t *handle);
int IspMLoadSetFPN(iq_handle_t *handle);
int IspMLoadSetFPN_P1(iq_handle_t *handle);
int IspMLoadSetGAMA_16to16_ISP(iq_handle_t *handle);
int IspMLoadSetGAMA_C2C_P1_ISP(iq_handle_t *handle);
int IspMLoadSetALSC_H(iq_handle_t *handle);
int IspMLoadSetALSC_V(iq_handle_t *handle);
int IspMLoadSetALSC(iq_handle_t *handle);
int IspRegSetALSC(iq_handle_t *handle, IQ_ALSC_CFG *cfg);
int IspMLoadSetALSC_P1(iq_handle_t *handle);
int IspMLoadSetWDRLOC(iq_handle_t *handle);
int IspRegSetWDRLOC(iq_handle_t *handle, IQ_WDRLOC_CFG *cfg);
int IspMLoadSetDEFOG(iq_handle_t *handle);
int IspMLoadSetPFC(iq_handle_t *handle);
int IspRegSetPFC(iq_handle_t *handle, IQ_PFC_CFG *cfg);
int IspMLoadSetSDC(iq_handle_t *handle);
int IspMLoadSetGAMA_C2A_ISP(iq_handle_t *handle);
int IspRegSetGAMA_C2A_ISP(iq_handle_t *handle, IQ_GAMA_C2A_ISP_CFG *cfg);
int IspMLoadSetROIGAMA(iq_handle_t *handle);
int IspMLoadSetYUVGAMA(iq_handle_t *handle);
int IspRegSetYUVGAMA(iq_handle_t *handle, IQ_YUVGAMA_CFG *cfg);

void WriteRegs(ISP_CFG_BUF_HANDLE iq_dbg, HalIspRegShadow_t *handle, HalIspRegShadowPerFrame_t *handle1, MS_U8 *src, MS_U32 tag)
{
    MS_U16 *dst = NULL;
    MS_U16 src16 = 0;
    iq_cfg_info info;
    int bank, offset, mask, byte, size;
    int tmpMask, i, j, sft;
    int bit, bit_init;
    int size_first, size_general, size_last;
    int reg_written;
    int aa, bb;

    bank = Regmap[tag].bank;
    mask = Regmap[tag].mask;
    offset = Regmap[tag].offset * 2;

    cfg_getcfg_info_byenum(iq_dbg, tag, NULL, &info);
    byte = IQ_PARAMETER_TYPE(info.type);
    size = info.col;

    switch (bank) {
    case 0x02:
        dst = (MS_U16 *)&handle->isp0_cfg + offset;
        break;
    case 0x11:
        dst = (MS_U16 *)&handle->isp_decomp_cfg + offset;
        break;
    case 0x13:
        dst = (MS_U16 *)&handle1->isp_gain1_cfg + offset;
        break;
    case 0x15:
        dst = (MS_U16 *)&handle1->isp_dobc0_cfg + offset;
        break;
    case 0x16:
        dst = (MS_U16 *)&handle->isp_dpc_cfg + offset;
        break;
    case 0x17:
        dst = (MS_U16 *)&handle->isp_ct_spk_cfg + offset;
        break;
    case 0x18:
        dst = (MS_U16 *)&handle->isp_rgbir_cfg + offset;
        break;
    case 0x19:
        dst = (MS_U16 *)&handle->isp_lsc_cfg + offset;
        break;
    case 0x1A:
        dst = (MS_U16 *)&handle->isp_af_cfg + offset;
        break;
    case 0x1B:
        dst = (MS_U16 *)&handle->isp_sta_cfg + offset;
        break;
    case 0x1C:
        dst = (MS_U16 *)&handle->isp_af1_cfg + offset;
        break;
    case 0x1D:
        dst = (MS_U16 *)&handle->isp_alsc_cfg + offset;
        break;
    case 0x1E:
        dst = (MS_U16 *)&handle->isp_hdr_cfg + offset;
        break;
    case 0x1F:
        dst = (MS_U16 *)&handle->isp_hdr1_cfg + offset;
        break;
    case 0x20:
        dst = (MS_U16 *)&handle1->isp_log_cfg + offset;
        break;
    case 0x21:
        dst = (MS_U16 *)&handle1->isp_wdr0_cfg + offset;
        break;
    case 0x22:
        dst = (MS_U16 *)&handle1->isp_wdr1_cfg + offset;
        break;
    case 0x23:
        dst = (MS_U16 *)&handle1->isp_wdr2_cfg + offset;
        break;
    case 0x25:
        dst = (MS_U16 *)&handle->isp_ci_cfg + offset;
        break;
    case 0x28:
        dst = (MS_U16 *)&handle1->isp_3dnr0_cfg + offset;
        break;
    case 0x29:
        dst = (MS_U16 *)&handle1->isp_3dnr1_cfg + offset;
        break;
    case 0x2A:
        dst = (MS_U16 *)&handle1->isp_3dnr2_cfg + offset;
        break;
    case 0x2B:
        dst = (MS_U16 *)&handle->isp_3dnr3_cfg + offset;
        break;
    case 0x30:
        dst = (MS_U16 *)&handle1->isp_mlnr0_cfg + offset;
        break;
    case 0x31:
        dst = (MS_U16 *)&handle->isp_mlnr1_cfg + offset;
        break;
    case 0x33:
        dst = (MS_U16 *)&handle->isp_yee00_cfg + offset;
        break;
    case 0x34:
        dst = (MS_U16 *)&handle->isp_yee01_cfg + offset;
        break;
    case 0x35:
        dst = (MS_U16 *)&handle1->isp_yee02_cfg + offset;
        break;
    case 0x38:
        dst = (MS_U16 *)&handle->isp_pxl0_cfg + offset;
        break;
    case 0x39:
        dst = (MS_U16 *)&handle->isp_pxl1_cfg + offset;
        break;
    case 0x3A:
        dst = (MS_U16 *)&handle->isp_shp_cfg + offset;
        break;
    case 0x3C:
        dst = (MS_U16 *)&handle->isp_ee_cfg + offset;
        break;
    case 0x3D:
        dst = (MS_U16 *)&handle->isp_xnr_cfg + offset;
        break;
    case 0x3E:
        dst = (MS_U16 *)&handle->isp_yuv_cfg + offset;
        break;
    case 0x44:
        dst = (MS_U16 *)&handle->isp_yee10_cfg + offset;
        break;
    case 0x45:
        dst = (MS_U16 *)&handle->isp_yee11_cfg + offset;
        break;
    case 0x46:
        dst = (MS_U16 *)&handle1->isp_yee12_cfg + offset;
        break;
    case 0x48:
        dst = (MS_U16 *)&handle->isp_tnr_log_cfg + offset;
        break;
    case 0x4B:
        dst = (MS_U16 *)&handle1->isp_dobc1_cfg + offset;
        break;
    case 0x75:
        dst = (MS_U16 *)&handle->isp_tnr_cfg + offset - 0x60;
        break;
    case 0xFF:
        return;
    default:
        break;
    }

    bit = 0;
    tmpMask = mask;
    for (i = 0; i < 16; i++) {
        if (tmpMask & 1)
            bit++;
        tmpMask = tmpMask >> 1;
    }

    tmpMask = mask;
    for (bit_init = 0; bit_init < 16;) {
        if (tmpMask & 1)
            break;
        bit_init++;
        tmpMask = tmpMask >> 1;
    }

    size_first = (16 - bit_init) / bit;
    size_general = 16 / bit;
    size_last = (size - size_first) % size_general;

    for (i = 0, reg_written = 0; i < size;) {
        if (tag == DBG_IQ_NR3D_NPF_NODE_DIST) {
            if (i == 10)
                reg_written += 12;
            src16 = src[i];
            dst[reg_written] = src16;
            i += 1;
            reg_written += 2;
        } else if (tag == DBG_IQ_HSV_HUE_BY_HUE_TABLE_X) {
            src16 = (((MS_U16 *)src)[i] & 0xFF) | (((MS_U16 *)src)[i + 1] << 8);
            dst[reg_written] = src16;
            i += 2;
            reg_written += 2;
        } else if (tag == DBG_IQ_XNR_DESAT_BYMOT) {
            src16 = src[i];
            dst[reg_written] = src16;
            i += 1;
            reg_written += 2;
        } else if (tag == DBG_IQ_HSV_LIG_GRAY_TABLE_X) {
            if (i == 0) {
                src16 = (dst[reg_written] & 0xFF) | (((MS_U16 *)src)[0] << 8);
                dst[reg_written] = src16;
                i = 1;
            } else {
                src16 = (((MS_U16 *)src)[i] & 0xFF) | (((MS_U16 *)src)[i + 1] << 8);
                dst[reg_written] = src16;
                i += 2;
            }
            reg_written += 2;
        } else if ((tag == DBG_IQ_HSV_HUE_BY_LIG_TABLE_X) || (tag == DBG_IQ_HSV_LIG_BY_LIG_TABLE_X)) {
            if (i == 0) {
                src16 = (dst[reg_written] & 0xFF) | (src[0] << 8);
                dst[reg_written] = src16;
                i = 1;
            } else {
                src16 = src[i] | (src[i + 1] << 8);
                dst[reg_written] = src16;
                i += 2;
            }
            reg_written += 2;
        } else if ((tag == DBG_IQ_HSV_HUE_LPF_TH) || (tag == DBG_IQ_HSV_SAT_LPF_TH) || (tag == DBG_IQ_HSV_LIG_LPF_TH)) {
            dst[reg_written] = (dst[reg_written] & 0x3F) | (((MS_U16 *)src)[i] << 7);
            return;
        } else if (tag == DBG_IQ_HSV_LIG_GAIN) {
            dst[reg_written] = (dst[reg_written] & 0xFF) | (((MS_U16 *)src)[i] << 8);
            return;
        } else if (tag == DBG_IQ_HSV_SAT_GAIN_BY_DELTA_Y_LIMIT) {
            dst[reg_written] = (dst[reg_written] & 0xFFF) | (((MS_U16 *)src)[i] << 12);
            return;
        } else if (tag == DBG_IQ_HSV_HUE_GRAY) {
            dst[reg_written] = (dst[reg_written] & 0xFF) | (((MS_U16 *)src)[i] << 8);
            return;
        } else if ((tag == DBG_IQ_YEE_EE_SAT_TH) || (tag == DBG_IQ_YEE1_EE_SAT_TH)) {
            dst[reg_written] = (src[i] & 0x7F) | ((src[i + 1] & 0x7F) << 8);
            return;
        } else if ((tag == DBG_IQ_YEE_EE_STDV_GAIN_SFT_X) || (tag == DBG_IQ_YEE1_EE_STDV_GAIN_SFT_X)) {
            if (i == 0) {
                src16 = src[0] & 0xF;
                dst[reg_written] = src16;
                i = 1;
            } else if (i <= 3) {
                src16 = ((src[i] & 0xF) << 4) | ((src[i + 1] & 0xF) << 8) | ((src[i + 2] & 0xF) << 12);
                dst[reg_written] = src16;
                i += 3;
            } else {
                src16 = (src[i] & 0xF) | ((src[i + 1] & 0xF) << 4);
                dst[reg_written] = src16;
                i += 2;
            }
            reg_written += 2;
        } else if (tag == DBG_IQ_NR3D_HIST_UPDATE_PERIOD_M2S) {
            if (i < 15) {
                src16 = (src[i] & 0x7) | ((src[i + 1] & 0x7) << 3) | ((src[i + 2] & 0x7) << 6) | ((src[i + 3] & 0x7) << 9) |
                        ((src[i + 4] & 0x7) << 12);
                dst[reg_written] = src16;
                i += 5;
            } else {
                src16 = src[i] & 0x7;
                dst[reg_written] = src16;
                i += 2;
            }
            reg_written += 2;
        } else if ((bit <= 8) && (size > 1)) {
            if ((bit_init != 0) && (i == 0)) {
                for (i = 0, sft = bit_init; i < size_first; i++, sft += bit) {
                    src16 = src[i] << sft;
                    tmpMask = 0;
                    for (j = 0; j < bit; j++)
                        tmpMask += (1 << (j + sft));
                    dst[reg_written] = (dst[reg_written] & ~tmpMask) | (src16 & tmpMask);
                }
            } else if (i == size - size_last) {
                for (aa = 0, sft = 0; aa < size_last; aa++, sft += bit) {
                    src16 = src[i + aa] << sft;
                    tmpMask = 0;
                    for (bb = 0; bb < bit; bb++)
                        tmpMask += (1 << (bb + sft));
                    dst[reg_written] = (dst[reg_written] & ~tmpMask) | (src16 & tmpMask);
                }
                i += size_last;
            } else {
                for (aa = 0, sft = 0; aa < size_general; aa++, sft += bit) {
                    src16 = src[i + aa] << sft;
                    tmpMask = 0;
                    for (bb = 0; bb < bit; bb++)
                        tmpMask += (1 << (bb + sft));
                    dst[reg_written] = (dst[reg_written] & ~tmpMask) | (src16 & tmpMask);
                }
                i += size_general;
            }
            reg_written += 2;
        } else {
            if (mask > 0xFFFF) {
                src16 = ((MS_U32 *)src)[i] & 0xFFFF;
                dst[reg_written] = src16;
                src16 = ((MS_U32 *)src)[i] >> 16;
                dst[reg_written + 2] = src16;
                i++;
                reg_written += 4;
            } else {
                if (byte == 1)
                    src16 = src[i];
                else if (byte == 2)
                    src16 = ((MS_U16 *)src)[i];

                tmpMask = mask;
                for (sft = 0; sft < 16; sft++) {
                    if (tmpMask & 1)
                        break;
                    src16 = src16 << 1;
                    tmpMask = tmpMask >> 1;
                }
                dst[reg_written] = (dst[reg_written] & ~mask) | (src16 & mask);
                i++;
                reg_written += 2;
            }
        }
    }
}

int IspRegSetINIT(iq_handle_t *handle)
{
    int i;
    int str = DBG_IQ_INIT_START + 1;
    int cnt = DBG_IQ_INIT_END - DBG_IQ_INIT_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, handle->iq.IQ_INIT[0].data + iq_INIT_offset[i], str + i);

    return 0;
}

int IspRegSetDECOMP(iq_handle_t *handle, IQ_DECOMP_CFG *cfg)
{
    int i;
    int str = DBG_IQ_DECOMP_START + 1;
    int cnt = DBG_IQ_DECOMP_END - DBG_IQ_DECOMP_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_DECOMP_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_DECOMP] = 1;

    return 0;
}

inline int IspRegSetBNR(iq_handle_t *handle, IQ_BNR_CFG *cfg)
{
    return 0;
}

int IspRegSetNR3D(iq_handle_t *handle, IQ_NR3D_CFG *cfg)
{
    u8 bVar1;
    short sVar2;
    MS_S32 MVar3;
    u32 uVar4;
    u8 bVar5;
    int iVar6;
    u32 uVar7;
    const u16 *puVar8;
    DrvIspShd_t *pDVar9;
    u32 uVar10;
    MS_U32 tag;
    MS_U32 MVar11;
    u32 uVar12;
    MS_U32 MotLut[8];
    MS_U32 node_tbl_obc[11];
    MS_U32 MdTH[12];
    MS_U32 MdGain[12];

    node_tbl_obc[0] = 6;
    node_tbl_obc[1] = 3;
    node_tbl_obc[2] = 3;
    node_tbl_obc[3] = 3;
    node_tbl_obc[4] = 4;
    node_tbl_obc[5] = 4;
    node_tbl_obc[6] = 4;
    node_tbl_obc[7] = 4;
    node_tbl_obc[8] = 4;
    node_tbl_obc[9] = 5;
    node_tbl_obc[10] = 5;
    puVar8 = iq_NR3D_offset;
    tag = 0x1a7;
    do
    {
        MVar11 = tag + 1;
        WriteRegs(handle->IqDbgBuf,&handle->IspRegShd->Shd,&handle->IspRegShd->ShdPerFrame, cfg->data + *puVar8,tag);
        puVar8 = puVar8 + 1;
        tag = MVar11;
    } while (MVar11 != 0x1ed);
    handle->IspRegShd->dirty[1] = 1;
    pDVar9 = handle->IspRegShd;
    pDVar9->Shd.isp0_cfg.reg_mask_isp_misc_frame_done = pDVar9->Shd.isp_tnr_cfg.reg_tnr_dbg == 1;
    if ((handle->doIP1st[2] == 0) && (cfg->data[0xc] != 0))
    {
        pDVar9->ShdPerFrame.isp_3dnr0_cfg.reg_1st_frame = 1;
        handle->doIP1st[2] = 1;
        (*handle->pIQ_IQTrigger)(handle,4,2);
    }
    else
        pDVar9->ShdPerFrame.isp_3dnr0_cfg.reg_1st_frame = 0;
    pDVar9->ShdPerFrame.isp_3dnr0_cfg.reg_manual_frame_count_en = 1;
    pDVar9->ShdPerFrame.isp_3dnr0_cfg.reg_manual_frame_count = handle->IqInput->nFrameCount;
    if (handle->bIsRetrigger == 1)
    {
        bVar5 = *((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x181);
        *((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x180) = 0xff;
        *((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x184) = 0xff;
        *((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x181) = (bVar5 & 0x80) | 0xf;
        bVar5 = *((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x185);
        *((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x188) = 0xff;
        *((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x18c) = 0xff;
        *((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x185) = (bVar5 & 0x80) | 0xf;
        *((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x189) = (*((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x189) & 0x80) | 0xf;
        *((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x18d) = (*((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x18d) & 0x80) | 0xf;
        (*handle->pIQ_IQTrigger)(handle,4,2);
        handle->bIsRetrigger = 0;
    }
    else
    {
        if (((handle->IqInput->nMode == IQ_MODE_NORMAL) && (handle->IQAPI20.DUMMY_EX.bEnable == E_SS_IQ_TRUE)) && (sVar2 = handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx3, 0 < sVar2))
        {
            if (sVar2 == 1)
            {
                CamOsMemcpy(((u8 *)&handle->IspRegShd->ShdPerFrame.isp_3dnr2_cfg + 0x0) + (u32)Regmap[0x1cc].offset * 4,node_tbl_obc,0x28);
                handle->IspRegShd->ShdPerFrame.isp_3dnr2_cfg.reg_npf_node_dist_10 = node_tbl_obc[10];
                uVar4 = 0;
                uVar7 = 0;
                uVar10 = 0;
                uVar12 = 0;
            }
            else
            {
                uVar10 = ((u32)(*(u16 *)(handle->iq_sub.IQ_DOBC.data + 3) >> 2) * 7) / 10;
                uVar12 = ((u32)(*(u16 *)(handle->iq_sub.IQ_DOBC.data + 5) >> 2) * 7) / 10;
                uVar7 = ((u32)(*(u16 *)(handle->iq_sub.IQ_DOBC.data + 9) >> 2) * 7) / 10;
                uVar4 = ((u32)(*(u16 *)(handle->iq_sub.IQ_DOBC.data + 7) >> 2) * 7) / 10;
            }
            *((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x180) = (s8)uVar10;
            bVar5 = *((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x181);
            *((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x184) = (s8)uVar12;
            *((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x188) = (s8)uVar4;
            bVar1 = *((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x185);
            *((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x18c) = (s8)uVar7;
            *((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x181) = (bVar5 & 0x80) | (u8)((uVar10 << 0x11) >> 0x19);
            bVar5 = *((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x189);
            *((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x185) = (bVar1 & 0x80) | (u8)((uVar12 << 0x11) >> 0x19);
            *((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x189) = (bVar5 & 0x80) | (u8)((uVar4 << 0x11) >> 0x19);
            bVar5 = (u8)((uVar7 << 0x11) >> 0x19) | (*((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x18d) & 0x80);
        }
        else
        {
            bVar5 = *((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x181);
            *((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x180) = 0;
            *((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x181) = bVar5 & 0x80;
            bVar5 = *((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x185);
            *((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x184) = 0;
            *((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x188) = 0;
            *((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x185) = bVar5 & 0x80;
            *((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x18c) = 0;
            bVar5 = *((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x18d);
            *((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x189) = *((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x189) & 0x80;
            bVar5 = bVar5 & 0x80;
        }
        *((u8 *)&pDVar9->ShdPerFrame.isp_3dnr0_cfg + 0x18d) = bVar5;
    }
    if (handle->D3DCount != 0)
    {
        handle->IspRegShd->dirty[0x1f] = 1;
        handle->IspRegShd->dirty[0x37] = 1;
        handle->IspRegShd->dirty[0x33] = 1;
        uVar4 = (u32)*(u16 *)(handle->iq_sub.IQ_YEE.data + 0x115);
        iVar6 = uVar4 * (100 - handle->D3DPercentValue);
        if (iVar6 < 100)
        {
            iVar6 = 0;
        }
        else if (iVar6 < 0x18f9c)
        {
            iVar6 = iVar6 / 100;
        }
        else
            iVar6 = 0x3ff;
        MVar3 = MinMaxNormalizationS32((u32)handle->D3DCount,(u32)handle->D3DCounterThr,1,iVar6,uVar4) ;
        handle->IspRegShd->ShdPerFrame.isp_yee02_cfg.reg_yee_edge_gain = MVar3;
        uVar4 = (u32)*(u16 *)(handle->iq_sub.IQ_YEE1.data + 0x74);
        iVar6 = uVar4 * (100 - handle->D3DPercentValue);
        if (iVar6 < 100)
        {
            iVar6 = 0;
        }
        else if (iVar6 < 0x18f9c)
        {
            iVar6 = iVar6 / 100;
        }
        else
            iVar6 = 0x3ff;
        MVar3 = MinMaxNormalizationS32((u32)handle->D3DCount,(u32)handle->D3DCounterThr,1,iVar6,uVar4) ;
        handle->IspRegShd->ShdPerFrame.isp_yee12_cfg.reg_yee_edge_gain = MVar3;
        uVar4 = (u32)*(u16 *)(handle->iq_sub.IQ_GNR.data + 0x31);
        iVar6 = uVar4 * (handle->D3DPercentValue + 100);
        if (iVar6 < 100)
        {
            MVar3 = 0;
        }
        else if (iVar6 < 0x6400)
        {
            MVar3 = iVar6 / 100;
        }
        else
            MVar3 = 0x100;
        MVar3 = MinMaxNormalizationS32((u32)handle->D3DCount,(u32)handle->D3DCounterThr,1,MVar3,uVar4) ;
        handle->IspRegShd->ShdPerFrame.isp_mlnr0_cfg.reg_mlnr_nrstr0 = MVar3;
        uVar4 = (u32)*(u16 *)(handle->iq_sub.IQ_GNR.data + 0x33);
        iVar6 = uVar4 * (handle->D3DPercentValue + 100);
        if (iVar6 < 100)
        {
            MVar3 = 0;
        }
        else if (iVar6 < 0x6400)
        {
            MVar3 = iVar6 / 100;
        }
        else
            MVar3 = 0x100;
        MVar3 = MinMaxNormalizationS32((u32)handle->D3DCount,(u32)handle->D3DCounterThr,1,MVar3,uVar4) ;
        handle->IspRegShd->ShdPerFrame.isp_mlnr0_cfg.reg_mlnr_nrstr1 = MVar3;
        if (handle->D3DCount == 1)
        {
            (*handle->pIQ_IQTrigger)(handle,4,31);
            (*handle->pIQ_IQTrigger)(handle,4,'9');
            (*handle->pIQ_IQTrigger)(handle,4,'#');
        }
        else if (handle->D3DCounterThr == handle->D3DCount)
        {
            memset(MdTH,0,0x30);
            MdGain[0] = 0x1000;
            MdGain[1] = 0x1000;
            MdGain[2] = 0x1000;
            MdGain[3] = 0x1000;
            MdGain[4] = 0x1000;
            MdGain[5] = 0x1000;
            MdGain[6] = 0x1000;
            MdGain[7] = 0x1000;
            MdGain[8] = 0x1000;
            MdGain[9] = 0x1000;
            MdGain[10] = 0x1000;
            MdGain[0xb] = 0x1000;
            memset(MotLut,0,0x20);
            CamOsMemcpy(((u8 *)&handle->IspRegShd->ShdPerFrame.isp_3dnr2_cfg + 0x0) + (u32)Regmap[0x1c6].offset * 4,MdTH,0x30);
            CamOsMemcpy(((u8 *)&handle->IspRegShd->ShdPerFrame.isp_3dnr2_cfg + 0x0) + (u32)Regmap[0x1c7].offset * 4,MdTH,0x30);
            CamOsMemcpy(((u8 *)&handle->IspRegShd->ShdPerFrame.isp_3dnr2_cfg + 0x0) + (u32)Regmap[0x1c8].offset * 4,MdTH,0x30);
            CamOsMemcpy(((u8 *)&handle->IspRegShd->ShdPerFrame.isp_3dnr1_cfg + 0x0) + (u32)Regmap[0x1bc].offset * 4,MdTH,0x30);
            CamOsMemcpy(((u8 *)&handle->IspRegShd->ShdPerFrame.isp_3dnr1_cfg + 0x0) + (u32)Regmap[0x1bd].offset * 4,MdTH,0x30);
            CamOsMemcpy(((u8 *)&handle->IspRegShd->ShdPerFrame.isp_3dnr1_cfg + 0x0) + (u32)Regmap[0x1be].offset * 4,MdTH,0x30);
            CamOsMemcpy(((u8 *)&handle->IspRegShd->ShdPerFrame.isp_3dnr2_cfg + 0x0) + (u32)Regmap[0x1c9].offset * 4,MdGain,0x30);
            CamOsMemcpy(((u8 *)&handle->IspRegShd->ShdPerFrame.isp_3dnr2_cfg + 0x0) + (u32)Regmap[0x1ca].offset * 4,MdGain,0x30);
            CamOsMemcpy(((u8 *)&handle->IspRegShd->ShdPerFrame.isp_3dnr2_cfg + 0x0) + (u32)Regmap[0x1cb].offset * 4,MdGain,0x30);
            CamOsMemcpy(((u8 *)&handle->IspRegShd->ShdPerFrame.isp_3dnr1_cfg + 0x0) + (u32)Regmap[0x1bf].offset * 4,MdGain,0x30);
            CamOsMemcpy(((u8 *)&handle->IspRegShd->ShdPerFrame.isp_3dnr1_cfg + 0x0) + (u32)Regmap[0x1c0].offset * 4,MdGain,0x30);
            CamOsMemcpy(((u8 *)&handle->IspRegShd->ShdPerFrame.isp_3dnr1_cfg + 0x0) + (u32)Regmap[0x1c1].offset * 4,MdGain,0x30);
            CamOsMemcpy(((u8 *)&handle->IspRegShd->ShdPerFrame.isp_3dnr0_cfg + 0x0) + (u32)Regmap[0x1b4].offset * 4,MotLut,0x20);
        }
    }
    return 0;
}

int IspRegSetNR3D_P1(iq_handle_t *handle, IQ_NR3D_P1_CFG *cfg)
{
    return IspRegSetBNR(handle, (IQ_BNR_CFG *)cfg);
}


int IspRegSetFPN(iq_handle_t *handle, IQ_FPN_CFG *cfg)
{
    return IspRegSetBNR(handle, (IQ_BNR_CFG *)cfg);
}


int IspRegSetFPN_P1(iq_handle_t *handle, IQ_FPN_P1_CFG *cfg)
{
    return IspRegSetBNR(handle, (IQ_BNR_CFG *)cfg);
}


int IspRegSetDOBC(iq_handle_t *handle, IQ_DOBC_CFG *cfg)
{
    u8 bVar1;
    u8 bVar2;
    u8 bVar3;
    u8 bVar4;
    MS_U8 MVar5;
    u16 uVar6;
    u16 uVar7;
    u16 uVar8;
    u16 uVar9;
    u16 uVar10;
    u16 uVar11;
    u16 uVar12;
    u16 uVar13;
    u32 uVar14;
    u32 b;
    IQMode_e IVar15;
    MS_U32 tag;
    MS_U32 MVar16;
    DrvIspShd_t *pDVar17;
    const u16 *puVar18;
    int iVar19;
    u32 uVar20;
    MS_U8 *pMVar21;
    MS_U32 *pMVar22;
    MI_BOOL bVar23;
    MS_U32 obc_offset_cur[4];
    MS_U32 obc_offset_bef[4];
    MS_U32 obc_offset_aft[4];
    MS_U32 obc1_luma_ofst_r[8];
    MS_U32 obc1_luma_ofst_g[8];
    MS_U32 obc1_luma_ofst_b[8];
    MS_U32 obc0_luma_ofst_r[8];
    MS_U32 obc0_luma_ofst_g[8];
    MS_U32 obc0_luma_ofst_b[8];

    tag = 0x1ef;
    puVar18 = iq_DOBC_offset;
    do
    {
        MVar16 = tag + 1;
        WriteRegs(handle->IqDbgBuf,&handle->IspRegShd->Shd,&handle->IspRegShd->ShdPerFrame, cfg->data + *puVar18,tag);
        tag = MVar16;
        puVar18 = puVar18 + 1;
    } while (MVar16 != 0x200);
    handle->IspRegShd->dirty[5] = 1;
    pDVar17 = handle->IspRegShd;
    CamOsMemcpy(&pDVar17->ShdPerFrame.isp_dobc1_cfg,&pDVar17->ShdPerFrame.isp_dobc0_cfg,0x150);
    IVar15 = handle->IqInput->nMode;
    if (IVar15 - IQ_MODE_HDR < 3)
    {
        uVar6 = *(u16 *)(handle->iq_sub.IQ_DOBC.data + 7);
        uVar7 = *(u16 *)(handle->iq_sub.IQ_DOBC.data + 5);
        uVar8 = *(u16 *)(handle->iq_sub.IQ_DOBC.data + 3);
        pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_ofst_b = *(u16 *)(handle->iq_sub.IQ_DOBC.data + 9);
        pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_ofst_gr = uVar7;
        pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_ofst_r = uVar8;
        pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_ofst_gb = uVar6;
        bVar1 = *((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x101);
        *((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x100) = 0;
        *((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x104) = 0;
        *((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x101) = (bVar1 & 0xc0) | 4;
        bVar1 = *((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x105);
        *((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x108) = 0;
        *((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x10c) = 0;
        *((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x105) = (bVar1 & 0xc0) | 4;
        *((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x109) = (*((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x109) & 0xc0) | 4;
        *((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x10d) = (*((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x10d) & 0xc0) | 4;
        if ((handle->iq_sub.IQ_DOBC.data[1] == 0) || (1 < handle->IqInput->nMode - IQ_MODE_HDR))
        {
            pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_en = 0;
        }
        else
        {
            pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_by_luma_en = 1;
            pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_by_luma_en = 0;
        }
    }
    else if (IVar15 == IQ_MODE_NORMAL)
    {
        if ((handle->IQAPI20.DUMMY_EX.bEnable == E_SS_IQ_TRUE) && (0 < handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx3))
        {
            pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_en = 0;
            uVar6 = *(u16 *)(handle->iq_sub.IQ_DOBC.data + 0xb);
            uVar7 = *(u16 *)(handle->iq_sub.IQ_DOBC.data + 0xd);
            uVar8 = *(u16 *)(handle->iq_sub.IQ_DOBC.data + 0xf);
            uVar9 = *(u16 *)(handle->iq_sub.IQ_DOBC.data + 0x11);
            uVar10 = *(u16 *)(handle->iq_sub.IQ_DOBC.data + 3);
            uVar11 = *(u16 *)(handle->iq_sub.IQ_DOBC.data + 5);
            uVar12 = *(u16 *)(handle->iq_sub.IQ_DOBC.data + 7);
            uVar13 = *(u16 *)(handle->iq_sub.IQ_DOBC.data + 9);
            pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_en = handle->iq_sub.IQ_DOBC.data[0];
            *((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x100) = (s8)uVar6;
            bVar1 = *((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x101);
            *((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x104) = (s8)uVar7;
            *((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x108) = (s8)uVar8;
            bVar2 = *((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x105);
            *((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x10c) = (s8)uVar9;
            pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_ofst_r = uVar10;
            bVar3 = *((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x109);
            pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_ofst_gr = uVar11;
            pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_ofst_gb = uVar12;
            bVar4 = *((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x10d);
            pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_ofst_b = uVar13;
            *((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x101) = (bVar1 & 0xc0) | (u8)(((u32)uVar6 << 0x12) >> 0x1a);
            *((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x105) = (bVar2 & 0xc0) | (u8)(((u32)uVar7 << 0x12) >> 0x1a);
            *((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x109) = (bVar3 & 0xc0) | (u8)(((u32)uVar8 << 0x12) >> 0x1a);
            *((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x10d) = (bVar4 & 0xc0) | (u8)(((u32)uVar9 << 0x12) >> 0x1a);
        }
        else
        {
            b = handle->IqInput->nIspGain;
            MVar5 = handle->iq_sub.IQ_DOBC.data[0];
            obc_offset_cur[0] = (u32)*(u16 *)(handle->iq_sub.IQ_DOBC.data + 3);
            obc_offset_cur[1] = (u32)*(u16 *)(handle->iq_sub.IQ_DOBC.data + 5);
            obc_offset_cur[2] = (u32)*(u16 *)(handle->iq_sub.IQ_DOBC.data + 7);
            obc_offset_cur[3] = (u32)*(u16 *)(handle->iq_sub.IQ_DOBC.data + 9);
            if (handle->iq_sub.IQ_DOBC.data[1] == 0)
            {
                iVar19 = 0;
                pMVar22 = obc_offset_cur;
                do
                {
                    uVar20 = b * *pMVar22 >> 10;
                    if (uVar20 < 0x401)
                    {
                        obc_offset_aft[iVar19] = uVar20;
                        obc_offset_bef[iVar19] = 0;
                    }
                    else
                    {
                        uVar14 = ((u32)((uVar20 - 0x400) * 0x400) / (u32)(b));
                        obc_offset_bef[iVar19] = uVar14;
                        obc_offset_aft[iVar19] = uVar20 - (b * uVar14 >> 10);
                    }
                    iVar19 = iVar19 + 1;
                    pMVar22 = pMVar22 + 1;
                } while (iVar19 != 4);
            }
            else
            {
                pMVar21 = handle->iq_sub.IQ_DOBC.data + 0x11;
                iVar19 = 0;
                do
                {
                    pMVar21 = pMVar21 + 2;
                    uVar20 = b * *(u16 *)pMVar21 >> 10;
                    if (uVar20 < 0x401)
                    {
                        obc1_luma_ofst_r[iVar19] = uVar20;
                        obc0_luma_ofst_r[iVar19] = 0;
                    }
                    else
                    {
                        uVar14 = ((u32)((uVar20 - 0x400) * 0x400) / (u32)(b));
                        obc0_luma_ofst_r[iVar19] = uVar14;
                        obc1_luma_ofst_r[iVar19] = uVar20 - (b * uVar14 >> 10);
                    }
                    iVar19 = iVar19 + 1;
                } while (iVar19 != 8);
                pMVar21 = handle->iq_sub.IQ_DOBC.data + 0x21;
                iVar19 = 0;
                do
                {
                    pMVar21 = pMVar21 + 2;
                    uVar20 = b * *(u16 *)pMVar21 >> 10;
                    if (uVar20 < 0x401)
                    {
                        obc1_luma_ofst_g[iVar19] = uVar20;
                        obc0_luma_ofst_g[iVar19] = 0;
                    }
                    else
                    {
                        uVar14 = ((u32)((uVar20 - 0x400) * 0x400) / (u32)(b));
                        obc0_luma_ofst_g[iVar19] = uVar14;
                        obc1_luma_ofst_g[iVar19] = uVar20 - (b * uVar14 >> 10);
                    }
                    iVar19 = iVar19 + 1;
                } while (iVar19 != 8);
                pMVar21 = handle->iq_sub.IQ_DOBC.data + 0x31;
                iVar19 = 0;
                do
                {
                    pMVar21 = pMVar21 + 2;
                    uVar20 = b * *(u16 *)pMVar21 >> 10;
                    if (uVar20 < 0x401)
                    {
                        obc1_luma_ofst_b[iVar19] = uVar20;
                        obc0_luma_ofst_b[iVar19] = 0;
                    }
                    else
                    {
                        uVar14 = ((u32)((uVar20 - 0x400) * 0x400) / (u32)(b));
                        obc0_luma_ofst_b[iVar19] = uVar14;
                        obc1_luma_ofst_b[iVar19] = uVar20 - (b * uVar14 >> 10);
                    }
                    iVar19 = iVar19 + 1;
                } while (iVar19 != 8);
            }
            bVar23 = MVar5 != 0;
            uVar6 = *(u16 *)(handle->iq_sub.IQ_DOBC.data + 0xb);
            uVar7 = *(u16 *)(handle->iq_sub.IQ_DOBC.data + 0xd);
            uVar8 = *(u16 *)(handle->iq_sub.IQ_DOBC.data + 0xf);
            uVar9 = *(u16 *)(handle->iq_sub.IQ_DOBC.data + 0x11);
            pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_en = bVar23;
            pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_en = bVar23;
            bVar1 = *((u8 *)&pDVar17->ShdPerFrame.isp_dobc0_cfg + 0x101);
            *((u8 *)&pDVar17->ShdPerFrame.isp_dobc0_cfg + 0x100) = 0;
            *((u8 *)&pDVar17->ShdPerFrame.isp_dobc0_cfg + 0x104) = 0;
            *((u8 *)&pDVar17->ShdPerFrame.isp_dobc0_cfg + 0x101) = (bVar1 & 0xc0) | 4;
            bVar1 = *((u8 *)&pDVar17->ShdPerFrame.isp_dobc0_cfg + 0x105);
            *((u8 *)&pDVar17->ShdPerFrame.isp_dobc0_cfg + 0x108) = 0;
            *((u8 *)&pDVar17->ShdPerFrame.isp_dobc0_cfg + 0x10c) = 0;
            *((u8 *)&pDVar17->ShdPerFrame.isp_dobc0_cfg + 0x105) = (bVar1 & 0xc0) | 4;
            *((u8 *)&pDVar17->ShdPerFrame.isp_dobc0_cfg + 0x109) = (*((u8 *)&pDVar17->ShdPerFrame.isp_dobc0_cfg + 0x109) & 0xc0) | 4;
            *((u8 *)&pDVar17->ShdPerFrame.isp_dobc0_cfg + 0x10d) = (*((u8 *)&pDVar17->ShdPerFrame.isp_dobc0_cfg + 0x10d) & 0xc0) | 4;
            *((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x100) = (s8)uVar6;
            bVar1 = *((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x101);
            *((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x104) = (s8)uVar7;
            *((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x108) = (s8)uVar8;
            *((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x101) = (bVar1 & 0xc0) | (u8)(((u32)uVar6 << 0x12) >> 0x1a);
            bVar1 = *((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x105);
            bVar2 = *((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x10d);
            *((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x10c) = (s8)uVar9;
            *((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x105) = (bVar1 & 0xc0) | (u8)(((u32)uVar7 << 0x12) >> 0x1a);
            *((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x109) = (*((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x109) & 0xc0) | (u8)(((u32)uVar8 << 0x12) >> 0x1a);
            *((u8 *)&pDVar17->ShdPerFrame.isp_dobc1_cfg + 0x10d) = (bVar2 & 0xc0) | (u8)(((u32)uVar9 << 0x12) >> 0x1a);
            if (handle->iq_sub.IQ_DOBC.data[1] == 0)
            {
                pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_ofst_r = (u16)obc_offset_bef[0];
                pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_ofst_gr = (u16)obc_offset_bef[1];
                pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_ofst_gb = (u16)obc_offset_bef[2];
                pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_ofst_b = (u16)obc_offset_bef[3];
                pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_ofst_r = (u16)obc_offset_aft[0];
                pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_ofst_gr = (u16)obc_offset_aft[1];
                pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_ofst_gb = (u16)obc_offset_aft[2];
                pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_ofst_b = (u16)obc_offset_aft[3];
            }
            else
            {
                pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_luma_ofst_r_0 = (u16)obc0_luma_ofst_r[0];
                pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_luma_ofst_r_1 = (u16)obc0_luma_ofst_r[1];
                pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_luma_ofst_r_2 = (u16)obc0_luma_ofst_r[2];
                pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_luma_ofst_r_3 = (u16)obc0_luma_ofst_r[3];
                pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_luma_ofst_r_4 = (u16)obc0_luma_ofst_r[4];
                pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_luma_ofst_r_5 = (u16)obc0_luma_ofst_r[5];
                pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_luma_ofst_r_6 = (u16)obc0_luma_ofst_r[6];
                pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_luma_ofst_r_7 = (u16)obc0_luma_ofst_r[7];
                pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_luma_ofst_g_0 = (u16)obc0_luma_ofst_g[0];
                pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_luma_ofst_g_1 = (u16)obc0_luma_ofst_g[1];
                pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_luma_ofst_g_2 = (u16)obc0_luma_ofst_g[2];
                pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_luma_ofst_g_3 = (u16)obc0_luma_ofst_g[3];
                pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_luma_ofst_g_4 = (u16)obc0_luma_ofst_g[4];
                pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_luma_ofst_g_5 = (u16)obc0_luma_ofst_g[5];
                pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_luma_ofst_g_6 = (u16)obc0_luma_ofst_g[6];
                pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_luma_ofst_g_7 = (u16)obc0_luma_ofst_g[7];
                pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_luma_ofst_b_0 = (u16)obc0_luma_ofst_b[0];
                pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_luma_ofst_b_1 = (u16)obc0_luma_ofst_b[1];
                pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_luma_ofst_b_2 = (u16)obc0_luma_ofst_b[2];
                pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_luma_ofst_b_3 = (u16)obc0_luma_ofst_b[3];
                pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_luma_ofst_b_4 = (u16)obc0_luma_ofst_b[4];
                pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_luma_ofst_b_5 = (u16)obc0_luma_ofst_b[5];
                pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_luma_ofst_b_6 = (u16)obc0_luma_ofst_b[6];
                pDVar17->ShdPerFrame.isp_dobc0_cfg.reg_dobc_luma_ofst_b_7 = (u16)obc0_luma_ofst_b[7];
                pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_luma_ofst_r_0 = (u16)obc1_luma_ofst_r[0];
                pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_luma_ofst_r_1 = (u16)obc1_luma_ofst_r[1];
                pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_luma_ofst_r_2 = (u16)obc1_luma_ofst_r[2];
                pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_luma_ofst_r_3 = (u16)obc1_luma_ofst_r[3];
                pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_luma_ofst_r_4 = (u16)obc1_luma_ofst_r[4];
                pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_luma_ofst_r_5 = (u16)obc1_luma_ofst_r[5];
                pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_luma_ofst_r_6 = (u16)obc1_luma_ofst_r[6];
                pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_luma_ofst_r_7 = (u16)obc1_luma_ofst_r[7];
                pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_luma_ofst_g_0 = (u16)obc1_luma_ofst_g[0];
                pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_luma_ofst_g_1 = (u16)obc1_luma_ofst_g[1];
                pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_luma_ofst_g_2 = (u16)obc1_luma_ofst_g[2];
                pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_luma_ofst_g_3 = (u16)obc1_luma_ofst_g[3];
                pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_luma_ofst_g_4 = (u16)obc1_luma_ofst_g[4];
                pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_luma_ofst_g_5 = (u16)obc1_luma_ofst_g[5];
                pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_luma_ofst_g_6 = (u16)obc1_luma_ofst_g[6];
                pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_luma_ofst_g_7 = (u16)obc1_luma_ofst_g[7];
                pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_luma_ofst_b_0 = (u16)obc1_luma_ofst_b[0];
                pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_luma_ofst_b_1 = (u16)obc1_luma_ofst_b[1];
                pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_luma_ofst_b_2 = (u16)obc1_luma_ofst_b[2];
                pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_luma_ofst_b_3 = (u16)obc1_luma_ofst_b[3];
                pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_luma_ofst_b_4 = (u16)obc1_luma_ofst_b[4];
                pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_luma_ofst_b_5 = (u16)obc1_luma_ofst_b[5];
                pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_luma_ofst_b_6 = (u16)obc1_luma_ofst_b[6];
                pDVar17->ShdPerFrame.isp_dobc1_cfg.reg_dobc_luma_ofst_b_7 = (u16)obc1_luma_ofst_b[7];
            }
        }
        (*handle->pIQ_IQTrigger)(handle,4,2);
    }
    return 0;
}

int IspRegSetOBC_P1(iq_handle_t *handle, IQ_OBC_P1_CFG *cfg)
{
    MS_U32 tag;
    MS_U32 MVar1;
    const u16 *puVar2;

    tag = 0x202;
    puVar2 = iq_OBC_P1_offset;
    do
    {
        MVar1 = tag + 1;
        WriteRegs(handle->IqDbgBuf,&handle->IspRegShd->Shd,&handle->IspRegShd->ShdPerFrame, cfg->data + *puVar2,tag);
        tag = MVar1;
        puVar2 = puVar2 + 1;
    } while (MVar1 != 0x20c);
    handle->IspRegShd->dirty[6] = 1;
    return 0;
}

int IspRegSetOBC_P2(iq_handle_t *handle, IQ_OBC_P2_CFG *cfg)
{
    return IspRegSetBNR(handle, (IQ_BNR_CFG *)cfg);
}


int IspRegSetGAMA_16to16_ISP(iq_handle_t *handle, IQ_GAMA_16to16_ISP_CFG *cfg)
{
    return IspRegSetBNR(handle, (IQ_BNR_CFG *)cfg);
}


int IspRegSetGAMA_C2C_P1_ISP(iq_handle_t *handle, IQ_GAMA_C2C_P1_ISP_CFG *cfg)
{
    return IspRegSetBNR(handle, (IQ_BNR_CFG *)cfg);
}


int IspRegSetLSC(iq_handle_t *handle, IQ_LSC_CFG *cfg)
{
    int i;
    int str = DBG_IQ_LSC_START + 1;
    int cnt = DBG_IQ_LSC_END - DBG_IQ_LSC_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_LSC_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_LSC] = 1;

    if (handle->iq_sub.IQ_LSC.data[6] == 0) {
        iford_reg_isp_lsc *isp_lsc_cfg = &handle->IspRegShd->Shd.isp_lsc_cfg;
        int ImgWidth = handle->IqInput->nCropSizeW;
        int ImgHeight = handle->IqInput->nCropSizeH;
        int Dx = ImgWidth / 2;
        int Dy = ImgHeight / 2;
        int distance = Dx * Dx + Dy * Dy;
        int log2_distance = 0;

        while (distance > 1) {
            distance = distance >> 1;
            log2_distance++;
        }

        isp_lsc_cfg->reg_isp_lsc_center_x = Dx;
        isp_lsc_cfg->reg_isp_lsc_center_y = Dy;
        isp_lsc_cfg->reg_isp_lsc_shift = MINMAX(log2_distance - 8, 0, 31);
    }

    return 0;
}

int IspRegSetLSC_P1(iq_handle_t *handle, IQ_LSC_P1_CFG *cfg)
{
    return IspRegSetBNR(handle, (IQ_BNR_CFG *)cfg);
}


int IspRegSetALSC_MirrorFlipTbl(MS_U16 *src, MS_U16 *dst, IQ_ORIT orit_cur, MS_U8 tblW, MS_U8 tblH)
{
    int i, j;
    MS_U16 *pS = src, *pD = dst, *pTemp;

    if ((orit_cur == IQ_ORIT_M1F0R0) || (orit_cur == IQ_ORIT_M1F1R0) || (orit_cur == IQ_ORIT_M1F0R1) || (orit_cur == IQ_ORIT_M1F1R1)) {
        for (i = 0; i < tblH; i++)
            for (j = 0; j < tblW; j++)
                pD[i * tblW + j] = pS[i * tblW + (tblW - 1 - j)];
        pTemp = pS;
        pS = pD;
        pD = pTemp;
    }
    if ((orit_cur == IQ_ORIT_M0F1R0) || (orit_cur == IQ_ORIT_M1F1R0) || (orit_cur == IQ_ORIT_M0F1R1) || (orit_cur == IQ_ORIT_M1F1R1)) {
        for (i = 0; i < tblH; i++)
            for (j = 0; j < tblW; j++)
                pD[i * tblW + j] = pS[(tblH - 1 - i) * tblW + j];
        pTemp = pS;
        pS = pD;
        pD = pTemp;
    }
    if ((orit_cur == IQ_ORIT_M0F0R1) || (orit_cur == IQ_ORIT_M1F0R1) || (orit_cur == IQ_ORIT_M0F1R1) || (orit_cur == IQ_ORIT_M1F1R1)) {
        for (i = 0; i < tblH; i++)
            for (j = 0; j < tblW; j++)
                pD[j * tblH + i] = pS[i * tblW + j];
        pTemp = pS;
        pS = pD;
        pD = pTemp;
    }

    if (pS != dst)
        CamOsMemcpy(dst, pS, tblW * tblH * sizeof(MS_U16));

    return 0;
}

MS_S32 IspRegSetALSC_MirrorFlip(iq_handle_t *handle, char MirrorFlip)
{
    MS_U16 *src;
    MS_U16 *dst;
    IQ_ORIT orit_cur;
    MS_U8 *p1;
    MS_U8 *p1_00;
    MS_U8 *p1_01;

    orit_cur = (IQ_ORIT)MirrorFlip;
    src = CamOsMemCalloc((u32)handle->uALSCTblH * (u32)handle->uALSCTblW,2);
    dst = CamOsMemCalloc((u32)handle->uALSCTblH * (u32)handle->uALSCTblW,2);
    if (orit_cur != IQ_ORIT_M0F0R0)
    {
        p1_00 = handle->iq_sub.IQ_ALSC.data + 0x44;
        CamOsMemcpy(src,p1_00, (int)(short)(u16)handle->uALSCTblW * (int)(short)(u16)handle->uALSCTblH * 2);
        IspRegSetALSC_MirrorFlipTbl(src,dst,orit_cur,handle->uALSCTblW,handle->uALSCTblH);
        p1_01 = handle->iq_sub.IQ_ALSC.data + 0x3da;
        p1 = handle->iq_sub.IQ_ALSC.data + 0x770;
        CamOsMemcpy(p1_00,dst, (int)(short)(u16)handle->uALSCTblW * (int)(short)(u16)handle->uALSCTblH * 2);
        CamOsMemcpy(src,p1_01, (int)(short)(u16)handle->uALSCTblW * (int)(short)(u16)handle->uALSCTblH * 2);
        IspRegSetALSC_MirrorFlipTbl(src,dst,orit_cur,handle->uALSCTblW,handle->uALSCTblH);
        CamOsMemcpy(p1_01,dst, (int)(short)(u16)handle->uALSCTblW * (int)(short)(u16)handle->uALSCTblH * 2);
        CamOsMemcpy(src,p1,(int)(short)(u16)handle->uALSCTblW * (int)(short)(u16)handle->uALSCTblH * 2);
        IspRegSetALSC_MirrorFlipTbl(src,dst,orit_cur,handle->uALSCTblW,handle->uALSCTblH);
        CamOsMemcpy(p1,dst,(int)(short)(u16)handle->uALSCTblW * (int)(short)(u16)handle->uALSCTblH * 2);
    }
    CamOsMemRelease(src);
    CamOsMemRelease(dst);
    return 0;
}

int IspRegSetALSC_P1(iq_handle_t *handle, IQ_ALSC_P1_CFG *cfg)
{
    return IspRegSetBNR(handle, (IQ_BNR_CFG *)cfg);
}


int IspRegSetUVM(iq_handle_t *handle, IQ_UVM_CFG *cfg)
{
    return IspRegSetBNR(handle, (IQ_BNR_CFG *)cfg);
}


int IspRegSetDARK_SHADING(iq_handle_t *handle, IQ_DARK_SHADING_CFG *cfg)
{
    int i;
    int str = DBG_IQ_DARK_SHADING_START + 1;
    int cnt = DBG_IQ_DARK_SHADING_END - DBG_IQ_DARK_SHADING_START - 1;
    iford_reg_isp_ee *isp_ee_cfg = &handle->IspRegShd->Shd.isp_ee_cfg;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_DARK_SHADING_offset[i], str + i);

    isp_ee_cfg->reg_ee1_dark_shading_center_x = handle->IqInput->nCropSizeW >> 1;
    isp_ee_cfg->reg_ee1_dark_shading_center_y = handle->IqInput->nCropSizeH >> 1;
    isp_ee_cfg->reg_ee1_dark_shading_y_val = 0;

    handle->IspRegShd->dirty[SHAD_DARKSHADING] = 1;

    return 0;
}

int IspRegSetDEFOG(iq_handle_t *handle, IQ_DEFOG_CFG *cfg)
{
    MS_U32 tag;
    MS_U32 MVar1;
    const u16 *puVar2;

    tag = 0x351;
    puVar2 = iq_DEFOG_offset;
    do
    {
        MVar1 = tag + 1;
        WriteRegs(handle->IqDbgBuf,&handle->IspRegShd->Shd,&handle->IspRegShd->ShdPerFrame, cfg->data + *puVar2,tag);
        tag = MVar1;
        puVar2 = puVar2 + 1;
    } while (MVar1 != 0x359);
    if (cfg->data[0] == 1)
        IspMLoadSetDEFOG(handle);
    handle->IspRegShd->dirty[0x3a] = 1;
    return 0;
}

int IspRegSetYC_CT(iq_handle_t *handle, IQ_YC_CT_CFG *cfg)
{
    int i;
    int str = DBG_IQ_YC_CT_START + 1;
    int cnt = DBG_IQ_YC_CT_END - DBG_IQ_YC_CT_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_YC_CT_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_YCCT] = 1;

    return 0;
}

int IspRegSetGAMA_16to12(iq_handle_t *handle, IQ_GAMA_16to12_CFG *cfg)
{
    int i;
    int str = DBG_IQ_GAMA_16to12_START + 1;
    int cnt = DBG_IQ_GAMA_16to12_END - DBG_IQ_GAMA_16to12_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_GAMA_16to12_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_GAMA_16to12] = 1;

    return 0;
}

int IspRegSetDPC(iq_handle_t *handle, IQ_DPC_CFG *cfg)
{
    int i;
    int str = DBG_IQ_DPC_START + 1;
    int cnt = DBG_IQ_DPC_END - DBG_IQ_DPC_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_DPC_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_DPC] = 1;

    return 0;
}

int IspRegSetGE(iq_handle_t *handle, IQ_GE_CFG *cfg)
{
    return IspRegSetBNR(handle, (IQ_BNR_CFG *)cfg);
}


int IspRegSetANTICT(iq_handle_t *handle, IQ_ANTICT_CFG *cfg)
{
    int i;
    int str = DBG_IQ_ANTICT_START + 1;
    int cnt = DBG_IQ_ANTICT_END - DBG_IQ_ANTICT_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_ANTICT_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_ANTICT] = 1;

    return 0;
}

int IspRegSetLOG(iq_handle_t *handle, IQ_LOG_CFG *cfg)
{
    return IspRegSetBNR(handle, (IQ_BNR_CFG *)cfg);
}


int IspRegSetGAMA_12to16(iq_handle_t *handle, IQ_GAMA_12to16_CFG *cfg)
{
    return IspRegSetBNR(handle, (IQ_BNR_CFG *)cfg);
}


int IspRegSetSpikeNR(iq_handle_t *handle, IQ_SpikeNR_CFG *cfg)
{
    int i;
    int str = DBG_IQ_SpikeNR_START + 1;
    int cnt = DBG_IQ_SpikeNR_END - DBG_IQ_SpikeNR_START - 1;
    iford_reg_isp_ct_spk *spk;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_SpikeNR_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_SpikeNR] = 1;

    spk = &handle->IspRegShd->Shd.isp_ct_spk_cfg;
    spk->reg_spk_blend_slope0 = (spk->reg_spk_blend_out0 << 10) / spk->reg_spk_blend_in0;
    spk->reg_spk_blend_slope1 = ((spk->reg_spk_blend_out1 - spk->reg_spk_blend_out0) << 10) / (spk->reg_spk_blend_in1 - spk->reg_spk_blend_in0);
    spk->reg_spk_blend_slope2 = ((spk->reg_spk_blend_out2 - spk->reg_spk_blend_out1) << 10) / (spk->reg_spk_blend_in2 - spk->reg_spk_blend_in1);
    spk->reg_spk_blend_slope3 = ((spk->reg_spk_blend_out3 - spk->reg_spk_blend_out2) << 10) / (spk->reg_spk_blend_in3 - spk->reg_spk_blend_in2);
    spk->reg_spk_blend_slope4 = ((spk->reg_spk_blend_out4 - spk->reg_spk_blend_out3) << 10) / (spk->reg_spk_blend_in4 - spk->reg_spk_blend_in3);
    spk->reg_spk_blend_slope5 = ((0x400 - spk->reg_spk_blend_out4) << 10) / (600 - spk->reg_spk_blend_in4);

    return 0;
}

int IspRegSetSDC(iq_handle_t *handle, IQ_SDC_CFG *cfg)
{
    return IspRegSetBNR(handle, (IQ_BNR_CFG *)cfg);
}


int IspRegSetDM(iq_handle_t *handle, IQ_DM_CFG *cfg)
{
    int i;
    int str = DBG_IQ_DM_START + 1;
    int cnt = DBG_IQ_DM_END - DBG_IQ_DM_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_DM_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_DM] = 1;

    return 0;
}

int IspRegSetCCM(iq_handle_t *handle, IQ_CCM_CFG *cfg)
{
    int i;
    int str = DBG_IQ_CCM_START + 1;
    int cnt = DBG_IQ_CCM_END - DBG_IQ_CCM_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_CCM_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_CCM] = 1;

    return 0;
}

int IspRegSetHSV(iq_handle_t *handle, IQ_HSV_CFG *cfg)
{
    int i;
    int str = DBG_IQ_HSV_START + 1;
    int cnt = DBG_IQ_HSV_END - DBG_IQ_HSV_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_HSV_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_HSV] = 1;

    return 0;
}

int IspRegSetR2Y(iq_handle_t *handle, IQ_R2Y_CFG *cfg)
{
    int i;
    int str = DBG_IQ_R2Y_START + 1;
    int cnt = DBG_IQ_R2Y_END - DBG_IQ_R2Y_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_R2Y_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_R2Y] = 1;

    return 0;
}

int IspRegSetNLM(iq_handle_t *handle, IQ_NLM_CFG *cfg)
{
    return IspRegSetBNR(handle, (IQ_BNR_CFG *)cfg);
}


int IspRegSetXNR(iq_handle_t *handle, IQ_XNR_CFG *cfg)
{
    int i;
    int str = DBG_IQ_XNR_START + 1;
    int cnt = DBG_IQ_XNR_END - DBG_IQ_XNR_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_XNR_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_XNR] = 1;

    return 0;
}

int IspRegSetYEE(iq_handle_t *handle, IQ_YEE_CFG *cfg)
{
    int i;
    int str = DBG_IQ_YEE_START + 1;
    int cnt = DBG_IQ_YEE_END - DBG_IQ_YEE_START - 1;
    MS_U8 flt_choose;
    volatile iford_reg_isp_ee *isp_ee_cfg;

    if ((handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx1[1] > 0) && (handle->iq_sub.IQ_YEE.data[415] == 1))
        handle->iq_sub.IQ_YEE.data[8] = MIN(handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx1[1], 3);

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_YEE_offset[i], str + i);

    if (handle->YEE_Copied == 0) {
        CamOsMemcpy(&handle->YEE_FLT[0], (MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_H_VH_CEN].offset, 2 * sizeof(MS_U32));
        CamOsMemcpy(&handle->YEE_FLT[2], (MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_H_VH].offset, 11 * sizeof(MS_U32));
        CamOsMemcpy(&handle->YEE_FLT[13], (MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_H_EI].offset, 6 * sizeof(MS_U32));
        handle->YEE_FLT[19] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_vh_sft;
        handle->YEE_FLT[20] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_vh_gain;
        handle->YEE_FLT[21] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_nz_sft;
        handle->YEE_FLT[22] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_nz_gain;
        handle->YEE_FLT[23] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_ei_sft;
        handle->YEE_FLT[24] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_ei_gain;
        handle->YEE_FLT[25] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_all_sft;
        handle->YEE_FLT[26] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_all_gain;

        CamOsMemcpy(&handle->YEE_FLT[27], (MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_M_VH_CEN].offset, 2 * sizeof(MS_U32));
        CamOsMemcpy(&handle->YEE_FLT[29], (MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_M_VH].offset, 11 * sizeof(MS_U32));
        CamOsMemcpy(&handle->YEE_FLT[40], (MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_M_EI].offset, 6 * sizeof(MS_U32));
        handle->YEE_FLT[46] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_vh_sft;
        handle->YEE_FLT[47] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_vh_gain;
        handle->YEE_FLT[48] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_nz_sft;
        handle->YEE_FLT[49] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_nz_gain;
        handle->YEE_FLT[50] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_ei_sft;
        handle->YEE_FLT[51] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_ei_gain;
        handle->YEE_FLT[52] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_all_sft;
        handle->YEE_FLT[53] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_all_gain;

        CamOsMemcpy(&handle->YEE_FLT[54], (MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_ML_VH_CEN].offset, 2 * sizeof(MS_U32));
        CamOsMemcpy(&handle->YEE_FLT[56], (MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_ML_VH].offset, 8 * sizeof(MS_U32));
        CamOsMemcpy(&handle->YEE_FLT[64], (MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_ML_ALL].offset, 3 * sizeof(MS_U32));
        CamOsMemcpy(&handle->YEE_FLT[67], (MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_ML_EI].offset, 6 * sizeof(MS_U32));
        handle->YEE_FLT[73] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_vh_sft;
        handle->YEE_FLT[74] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_vh_gain;
        handle->YEE_FLT[75] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_nz_sft;
        handle->YEE_FLT[76] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_nz_gain;
        handle->YEE_FLT[77] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_ei_sft;
        handle->YEE_FLT[78] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_ei_gain;
        handle->YEE_FLT[79] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_all_sft;
        handle->YEE_FLT[80] = handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_all_gain;

        handle->YEE_Copied = 1;
    }

    flt_choose = 0;
    if ((handle->IQAPI20.DUMMY_EX.bEnable == E_SS_IQ_TRUE) && (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[4] >= 0) &&
        (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[4] < 3))
        flt_choose = handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[4];
    CamOsMemcpy((MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_H_VH_CEN].offset, &handle->YEE_FLT[flt_choose * 27 + 0], 2 * sizeof(MS_U32));
    CamOsMemcpy((MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_H_VH].offset, &handle->YEE_FLT[flt_choose * 27 + 2], 11 * sizeof(MS_U32));
    CamOsMemcpy((MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_H_EI].offset, &handle->YEE_FLT[flt_choose * 27 + 13], 6 * sizeof(MS_U32));
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_vh_sft = handle->YEE_FLT[flt_choose * 27 + 19];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_vh_gain = handle->YEE_FLT[flt_choose * 27 + 20];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_nz_sft = handle->YEE_FLT[flt_choose * 27 + 21];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_nz_gain = handle->YEE_FLT[flt_choose * 27 + 22];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_ei_sft = handle->YEE_FLT[flt_choose * 27 + 23];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_ei_gain = handle->YEE_FLT[flt_choose * 27 + 24];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_all_sft = handle->YEE_FLT[flt_choose * 27 + 25];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_h_all_gain = handle->YEE_FLT[flt_choose * 27 + 26];

    flt_choose = 1;
    if ((handle->IQAPI20.DUMMY_EX.bEnable == E_SS_IQ_TRUE) && (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[5] >= 0) &&
        (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[5] < 3))
        flt_choose = handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[5];
    CamOsMemcpy((MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_M_VH_CEN].offset, &handle->YEE_FLT[flt_choose * 27 + 0], 2 * sizeof(MS_U32));
    CamOsMemcpy((MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_M_VH].offset, &handle->YEE_FLT[flt_choose * 27 + 2], 11 * sizeof(MS_U32));
    CamOsMemcpy((MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_M_EI].offset, &handle->YEE_FLT[flt_choose * 27 + 13], 6 * sizeof(MS_U32));
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_vh_sft = handle->YEE_FLT[flt_choose * 27 + 19];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_vh_gain = handle->YEE_FLT[flt_choose * 27 + 20];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_nz_sft = handle->YEE_FLT[flt_choose * 27 + 21];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_nz_gain = handle->YEE_FLT[flt_choose * 27 + 22];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_ei_sft = handle->YEE_FLT[flt_choose * 27 + 23];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_ei_gain = handle->YEE_FLT[flt_choose * 27 + 24];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_all_sft = handle->YEE_FLT[flt_choose * 27 + 25];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_m_all_gain = handle->YEE_FLT[flt_choose * 27 + 26];

    flt_choose = 2;
    if ((handle->IQAPI20.DUMMY_EX.bEnable == E_SS_IQ_TRUE) && (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[6] >= 0) &&
        (handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[6] < 3))
        flt_choose = handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[6];
    CamOsMemcpy((MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_ML_VH_CEN].offset, &handle->YEE_FLT[flt_choose * 27 + 0], 2 * sizeof(MS_U32));
    CamOsMemcpy((MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_ML_VH].offset, &handle->YEE_FLT[flt_choose * 27 + 2], 8 * sizeof(MS_U32));
    CamOsMemcpy((MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_ML_ALL].offset, &handle->YEE_FLT[flt_choose * 27 + 10], 3 * sizeof(MS_U32));
    CamOsMemcpy((MS_U32 *)&handle->IspRegShd->Shd.isp_yee00_cfg + Regmap[DBG_IQ_INIT_YEE_FLT_ML_EI].offset, &handle->YEE_FLT[flt_choose * 27 + 13], 6 * sizeof(MS_U32));
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_vh_sft = handle->YEE_FLT[flt_choose * 27 + 19];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_vh_gain = handle->YEE_FLT[flt_choose * 27 + 20];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_nz_sft = handle->YEE_FLT[flt_choose * 27 + 21];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_nz_gain = handle->YEE_FLT[flt_choose * 27 + 22];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_ei_sft = handle->YEE_FLT[flt_choose * 27 + 23];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_ei_gain = handle->YEE_FLT[flt_choose * 27 + 24];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_all_sft = handle->YEE_FLT[flt_choose * 27 + 25];
    handle->IspRegShd->Shd.isp_yee00_cfg.reg_yee_flt_ml_all_gain = handle->YEE_FLT[flt_choose * 27 + 26];

    handle->IspRegShd->dirty[SHAD_YEE] = 1;

    isp_ee_cfg = &handle->IspRegShd->Shd.isp_ee_cfg;
    isp_ee_cfg->reg_ee_sat_slope = 4096 / MAX(isp_ee_cfg->reg_ee_sat_th2 - isp_ee_cfg->reg_ee_sat_th1, 1);

    return 0;
}

int IspRegSetYEE1(iq_handle_t *handle, IQ_YEE1_CFG *cfg)
{
    u8 bVar1;
    int iVar2;
    short sVar3;
    DrvIspShd_t *pDVar4;
    MS_U32 tag;
    MS_U32 MVar5;
    const u16 *puVar6;

    sVar3 = handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx1[2];
    if ((0 < sVar3) && (handle->iq_sub.IQ_YEE1.data[0x11e] == 1))
    {
        if (1 < sVar3)
            sVar3 = 2;
        handle->iq_sub.IQ_YEE1.data[7] = (MS_U8)sVar3;
    }
    tag = 0x4bb;
    puVar6 = iq_YEE1_offset;
    do
    {
        MVar5 = tag + 1;
        WriteRegs(handle->IqDbgBuf,&handle->IspRegShd->Shd,&handle->IspRegShd->ShdPerFrame, cfg->data + *puVar6,tag);
        tag = MVar5;
        puVar6 = puVar6 + 1;
    } while (MVar5 != 0x4f3);
    handle->IspRegShd->dirty[0x37] = 1;
    pDVar4 = handle->IspRegShd;
    iVar2 = pDVar4->Shd.isp_ee_cfg.reg_ee1_sat_th2 - pDVar4->Shd.isp_ee_cfg.reg_ee1_sat_th1;
    if (iVar2 < 1)
        iVar2 = 1;
    iVar2 = ((int)(0x1000) / (int)(iVar2));
    bVar1 = *((u8 *)&pDVar4->Shd.isp_ee_cfg + 0x191);
    *((u8 *)&pDVar4->Shd.isp_ee_cfg + 0x190) = (s8)iVar2;
    *((u8 *)&pDVar4->Shd.isp_ee_cfg + 0x191) = (u8)((u32)(iVar2 << 0x13) >> 0x1b) | (bVar1 & 0xe0);
    return 0;
}

int IspRegSetSIIR(iq_handle_t *handle, IQ_SIIR_CFG *cfg)
{
    int i;
    int str = DBG_IQ_SIIR_START + 1;
    int cnt = DBG_IQ_SIIR_END - DBG_IQ_SIIR_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_SIIR_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_SIIR] = 1;

    return 0;
}

int IspRegSetACLUT(iq_handle_t *handle, IQ_ACLUT_CFG *cfg)
{
    return IspRegSetBNR(handle, (IQ_BNR_CFG *)cfg);
}


int IspRegSetGNR(iq_handle_t *handle, IQ_GNR_CFG *cfg)
{
    int i;
    int str = DBG_IQ_GNR_START + 1;
    int cnt = DBG_IQ_GNR_END - DBG_IQ_GNR_START - 1;
    int cenX, cenY, DistSft;
    volatile iford_reg_isp_mlnr0 *isp_mlnr0_cfg;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_GNR_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_GNR] = 1;

    cenX = handle->IqInput->nCropSizeW >> 1;
    cenY = handle->IqInput->nCropSizeH >> 1;
    isp_mlnr0_cfg = &handle->IspRegShd->ShdPerFrame.isp_mlnr0_cfg;
    DistSft = Ceil_Log2(cenX * cenX + cenY * cenY);

    isp_mlnr0_cfg->reg_mlnr_cen_x = cenX;
    isp_mlnr0_cfg->reg_mlnr_cen_y = cenY;
    isp_mlnr0_cfg->reg_mlnr_dist_sft = DistSft - 10;
    isp_mlnr0_cfg->reg_mlnr_str_by_sat_slope = 4096 / MAX(isp_mlnr0_cfg->reg_mlnr_str_by_sat_th2 - isp_mlnr0_cfg->reg_mlnr_str_by_sat_th1, 1);

    return 0;
}

int IspRegSetWDRGBL(iq_handle_t *handle, IQ_WDRGBL_CFG *cfg)
{
    return IspRegSetBNR(handle, (IQ_BNR_CFG *)cfg);
}


int IspRegSetLCE(iq_handle_t *handle, IQ_LCE_CFG *cfg)
{
    return IspRegSetBNR(handle, (IQ_BNR_CFG *)cfg);
}


int IspRegSetDLC(iq_handle_t *handle, IQ_DLC_CFG *cfg)
{
    return IspRegSetBNR(handle, (IQ_BNR_CFG *)cfg);
}


int IspRegSetUVC(iq_handle_t *handle, IQ_UVC_CFG *cfg)
{
    return IspRegSetBNR(handle, (IQ_BNR_CFG *)cfg);
}


int IspRegSetIXC(iq_handle_t *handle, IQ_IXC_CFG *cfg)
{
    return IspRegSetBNR(handle, (IQ_BNR_CFG *)cfg);
}


int IspRegSetFCC(iq_handle_t *handle, IQ_FCC_CFG *cfg)
{
    return IspRegSetBNR(handle, (IQ_BNR_CFG *)cfg);
}


int IspRegSetACK(iq_handle_t *handle, IQ_ACK_CFG *cfg)
{
    return IspRegSetBNR(handle, (IQ_BNR_CFG *)cfg);
}


int IspRegSetADJUV(iq_handle_t *handle, IQ_ADJUV_CFG *cfg)
{
    int i;
    int str = DBG_IQ_ADJUV_START + 1;
    int cnt = DBG_IQ_ADJUV_END - DBG_IQ_ADJUV_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_ADJUV_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_ADJUV] = 1;

    return 0;
}

int IspRegSetMXNR(iq_handle_t *handle, IQ_MXNR_CFG *cfg)
{
    return IspRegSetBNR(handle, (IQ_BNR_CFG *)cfg);
}


int IspRegSetYCUVM10(iq_handle_t *handle, IQ_YCUVM10_CFG *cfg)
{
    int i;
    int str = DBG_IQ_YCUVM10_START + 1;
    int cnt = DBG_IQ_YCUVM10_END - DBG_IQ_YCUVM10_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_YCUVM10_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_YCUVM10] = 1;

    return 0;
}

int IspRegSetROI(iq_handle_t *handle)
{
    u32 uVar1;
    DrvIspShd_t *pDVar2;
    u32 uVar3;
    iford_reg_isp_mlnr1 *p0;
    MI_ISP_IQ_ROIWinType_t *pMVar4;
    MS_U32 Cordinate[6];

    WriteRegs(handle->IqDbgBuf,&handle->IspRegShd->Shd,&handle->IspRegShd->ShdPerFrame, handle->iq_sub.IQ_YEE.data + 0x9d,0x403);
    WriteRegs(handle->IqDbgBuf,&handle->IspRegShd->Shd,&handle->IspRegShd->ShdPerFrame, handle->iq_sub.IQ_YEE1.data + 0x5a,0x4d0);
    WriteRegs(handle->IqDbgBuf,&handle->IspRegShd->Shd,&handle->IspRegShd->ShdPerFrame, handle->iq_sub.IQ_GNR.data + 0x9f,0x4a4);
    pDVar2 = handle->IspRegShd;
    pMVar4 = handle->IQAPI20.ROI.stROI;
    pDVar2->Shd.isp_yee00_cfg.reg_yee_roi_gbl_en = handle->iq_sub.IQ_YEE.data[6];
    pDVar2->Shd.isp_yee10_cfg.reg_yee_roi_gbl_en = handle->iq_sub.IQ_YEE1.data[5];
    pDVar2->ShdPerFrame.isp_mlnr0_cfg.reg_mlnr_str_by_roi_en = handle->iq_sub.IQ_GNR.data[5];
    p0 = &pDVar2->Shd.isp_mlnr1_cfg;
    pDVar2->Shd.isp_yuv_cfg.reg_yuv_gamma_roi_en = handle->iq_sub.IQ_YEE.data[6];
    do
    {
        Cordinate[0] = (MS_U32)pMVar4->u16StartX;
        uVar3 = handle->IqInput->nCropSizeW;
        uVar1 = handle->IqInput->nCropSizeH;
        if (uVar3 < Cordinate[0])
            Cordinate[0] = uVar3;
        Cordinate[1] = (MS_U32)pMVar4->u16StartY;
        if (uVar1 < Cordinate[1])
            Cordinate[1] = uVar1;
        Cordinate[2] = (MS_U32)pMVar4->u16Width;
        if (Cordinate[2] == 0)
        {
            Cordinate[2] = 1;
        }
        else if (uVar3 <= Cordinate[2])
            Cordinate[2] = uVar3;
        uVar3 = (u32)pMVar4->u16Height;
        if (uVar3 == 0)
        {
            uVar3 = 1;
        }
        else if (uVar1 <= uVar3)
            uVar3 = uVar1;
        Cordinate[3] = uVar3;
        Cordinate[4] = ((u32)(0x4000) / (u32)(Cordinate[2]));
        pMVar4 = pMVar4 + 1;
        Cordinate[5] = ((u32)(0x4000) / (u32)(uVar3));
        CamOsMemcpy(p0,Cordinate,0x18);
        p0 = (iford_reg_isp_mlnr1 *)((u8 *)p0 + 0x20);
    } while ((MI_ISP_IQ_ROIWinType_t *)handle->IQAPI20.ROI.u8SharpStr != pMVar4);
    handle->IspRegShd->dirty[0x39] = 1;
    IspMLoadSetROIGAMA(handle);
    return 0;
}

int IspRegSetCOLORTRANS(iq_handle_t *handle, IQ_COLORTRANS_CFG *cfg)
{
    int i;
    int str = DBG_IQ_COLORTRANS_START + 1;
    int cnt = DBG_IQ_COLORTRANS_END - DBG_IQ_COLORTRANS_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_COLORTRANS_offset[i], str + i);

    handle->pIQ_IQTrigger(handle, IQ_IP_TRIG_CCT, ENU_YCUVM10);
    handle->IspRegShd->dirty[SHAD_COLORTRANS] = 1;

    return 0;
}

int IspMLoadSetFPN_DF(iq_handle_t *handle)
{
    return 0;
}


inline int IspMLoadSetFPN(iq_handle_t *handle)
{
    return 0;
}

int IspMLoadSetFPN_P1(iq_handle_t *handle)
{
    return 0;
}


int IspMLoadSetGAMA_16to16_ISP(iq_handle_t *handle)
{
    return 0;
}


int IspMLoadSetGAMA_C2C_P1_ISP(iq_handle_t *handle)
{
    return 0;
}


int IspRegSetALSC(iq_handle_t *handle, IQ_ALSC_CFG *cfg)
{
    int iVar1;
    u32 uVar2;
    u8 bVar3;
    u8 bVar4;
    MS_U8 *src;
    DrvIspShd_t *pDVar5;
    MS_U32 tag;
    MS_U32 MVar6;
    MS_U8 *pMVar7;
    const u16 *puVar8;
    int iVar9;

    tag = 0x21b;
    puVar8 = iq_ALSC_offset;
    do
    {
        MVar6 = tag + 1;
        WriteRegs(handle->IqDbgBuf,&handle->IspRegShd->Shd,&handle->IspRegShd->ShdPerFrame, cfg->data + *puVar8,tag);
        tag = MVar6;
        puVar8 = puVar8 + 1;
    } while (MVar6 != 0x22b);
    handle->IspRegShd->dirty[0xb] = 1;
    if ((cfg->data[0] == 1) && ((handle->orit_cur == IQ_ORIT_M0F0R0 || (IspRegSetALSC_MirrorFlip(handle,(s8)handle->orit_cur), cfg->data[0] == 1))))
    {
        IspMLoadSetALSC_H(handle);
        IspMLoadSetALSC_V(handle);
        IspMLoadSetALSC(handle);
    }
    pMVar7 = cfg->data + 0xe;
    pDVar5 = handle->IspRegShd;
    bVar3 = *((u8 *)&pDVar5->Shd.isp_alsc_cfg + 0x100);
    if (handle->orit_cur - IQ_ORIT_M0F0R1 < 4)
    {
        *((u8 *)&pDVar5->Shd.isp_alsc_cfg + 0x100) = bVar3 | 4;
        pDVar5->Shd.isp_alsc_cfg.reg_alsc_gtbl_width_m1 = handle->uALSCTblH - 1;
        pDVar5->Shd.isp_alsc_cfg.reg_alsc_gtbl_height_m1 = handle->uALSCTblW - 1;
        pDVar5->Shd.isp_alsc_cfg.reg_alsc_gtbl_pitch = handle->uALSCTblH;
        WriteRegs(handle->IqDbgBuf,&handle->IspRegShd->Shd,&handle->IspRegShd->ShdPerFrame,pMVar7,0x226) ;
        src = cfg->data + 0x28;
        WriteRegs(handle->IqDbgBuf,&handle->IspRegShd->Shd,&handle->IspRegShd->ShdPerFrame,src,0x225);
        iVar1 = 0;
        for (; (int)(src + (-0x28 - (int)cfg)) < (int)(u32)pDVar5->Shd.isp_alsc_cfg.reg_alsc_gtbl_width_m1; src = src + 1)
            iVar1 = iVar1 + (u32)*src * 0x10;
        iVar9 = 0;
        for (; (int)(pMVar7 + (-0xe - (int)cfg)) < (int)(u32)pDVar5->Shd.isp_alsc_cfg.reg_alsc_gtbl_height_m1; pMVar7 = pMVar7 + 1)
            iVar9 = iVar9 + (u32)*pMVar7 * 0x10;
    }
    else
    {
        *((u8 *)&pDVar5->Shd.isp_alsc_cfg + 0x100) = bVar3 & 0xfb;
        iVar1 = 0;
        bVar3 = handle->uALSCTblW - 1;
        pDVar5->Shd.isp_alsc_cfg.reg_alsc_gtbl_width_m1 = bVar3;
        bVar4 = handle->uALSCTblH - 1;
        pDVar5->Shd.isp_alsc_cfg.reg_alsc_gtbl_height_m1 = bVar4;
        pDVar5->Shd.isp_alsc_cfg.reg_alsc_gtbl_pitch = handle->uALSCTblW;
        for (; (int)(pMVar7 + (-0xe - (int)cfg)) < (int)(u32)bVar3; pMVar7 = pMVar7 + 1)
            iVar1 = iVar1 + (u32)*pMVar7 * 0x10;
        iVar9 = 0;
        for (pMVar7 = cfg->data + 0x28; (int)(pMVar7 + (-0x28 - (int)cfg)) < (int)(u32)bVar4; pMVar7 = pMVar7 + 1)
            iVar9 = iVar9 + (u32)*pMVar7 * 0x10;
    }
    uVar2 = ((u32)(iVar1 << 10) / (u32)(handle->IqInput->nCropSizeW));
    bVar3 = *((u8 *)&pDVar5->Shd.isp_alsc_cfg + 0x129);
    *((u8 *)&pDVar5->Shd.isp_alsc_cfg + 0x128) = (s8)uVar2;
    *((u8 *)&pDVar5->Shd.isp_alsc_cfg + 0x129) = (u8)((uVar2 << 0x14) >> 0x1c) | (bVar3 & 0xf0);
    uVar2 = ((u32)(iVar9 << 10) / (u32)(handle->IqInput->nCropSizeH));
    bVar3 = *((u8 *)&pDVar5->Shd.isp_alsc_cfg + 0x12d);
    *((u8 *)&pDVar5->Shd.isp_alsc_cfg + 0x12c) = (s8)uVar2;
    *((u8 *)&pDVar5->Shd.isp_alsc_cfg + 0x12d) = (u8)((uVar2 << 0x14) >> 0x1c) | (bVar3 & 0xf0);
    return 0;
}

int IspRegSetHDR(iq_handle_t *handle, IQ_HDR_CFG *cfg)
{
    static MS_U16 fin_gain = 0x400;
    int i;
    int nScale;
    int nTh1;
    int nTh2;
    int nCnt = 0;
    int nNorm;
    MS_U16 u2Sum = 0;
    MS_U16 u2Avg;
    MS_U16 u2Ratio;
    MS_U16 u2ExpRatio;
    MS_S16 s2Str = handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx0[2];
    IQHDREst_t *pHdrDyn;
    iford_reg_isp_hdr *hdr;

    if (s2Str >= 0)
    {
        s2Str = IQ_MIN(s2Str, 0x100);
        for (i = 0; i < 7; i++)
        {
            *(MS_U16 *)&handle->iq_sub.IQ_HDR.data[0x106 + i * 2] = 0x100;
            *(MS_U16 *)&handle->iq_sub.IQ_HDR.data[0xd7 + i * 2] = 0x100;
            *(MS_S16 *)&handle->iq_sub.IQ_HDR.data[0x69 + i * 2] = s2Str;
            *(MS_S16 *)&handle->iq_sub.IQ_HDR.data[0x7d + i * 2] = s2Str;
        }
    }

    for (i = 0; i < 0x287 - 0x22d; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_HDR_offset[i], 0x22d + i);

    handle->IspRegShd->dirty[0xd] = 1;

    hdr = &handle->IspRegShd->Shd.isp_hdr_cfg;
    pHdrDyn = handle->IqInput->pHDRDyn;
    u2Ratio = *(MS_U16 *)&cfg->data[8];

    nScale = 0x1000000 / u2Ratio;
    nScale = IQ_MIN(nScale, 0x1fff);
    nTh1 = nScale * 10 >> 10;
    nTh2 = nScale * 1000 >> 10;
    hdr->reg_hdr_l_val_scaling = nScale;
    hdr->reg_hdr_bin_x_th1 = nTh1;
    hdr->reg_hdr_bin_x_th2 = nTh2;
    hdr->reg_hdr_bin_width_norm = 0x10000 / ((nTh2 - nTh1) >> 4);

    for (i = 0; i < 16; i++)
    {
        if (pHdrDyn->nalignGain[i] > fin_gain / 2 && pHdrDyn->nalignGain[i] < fin_gain * 3 / 2)
        {
            nCnt++;
            u2Sum += pHdrDyn->nalignGain[i];
        }
    }
    u2Avg = nCnt ? u2Sum / nCnt : 0x400;
    fin_gain = (fin_gain * 3 + u2Avg) >> 2;
    if (handle->iq_sub.IQ_HDR.data[0x11] == 0)
        fin_gain = 0x400;

    nNorm = hdr->reg_hdr_ywt_th2 - hdr->reg_hdr_ywt_th1;
    nNorm = 0x10000 / IQ_MAX(nNorm, 1);
    hdr->reg_hdr_ywt_norm = IQ_MIN(nNorm, 0xffff);
    nNorm = hdr->reg_hdr_ywt_nr_th2 - hdr->reg_hdr_ywt_nr_th1;
    nNorm = 0x10000 / IQ_MAX(nNorm, 1);
    hdr->reg_hdr_ywt_nr_norm = IQ_MIN(nNorm, 0xffff);

    u2ExpRatio = (u2Ratio >> 10) << 6;
    hdr->reg_hdr_exp_ratio = IQ_MAX(u2ExpRatio, 0x80);
    hdr->reg_hdr_ob_add_oft_r = 0;
    hdr->reg_hdr_ob_add_oft_gr = 0;
    hdr->reg_hdr_ob_add_oft_gb = 0;
    hdr->reg_hdr_ob_add_oft_b = 0;
    hdr->reg_hdr_luma_ob_minus_oft_r_0 = 0;
    hdr->reg_hdr_luma_ob_minus_oft_r_1 = 0;
    hdr->reg_hdr_luma_ob_minus_oft_gr_0 = 0;
    hdr->reg_hdr_luma_ob_minus_oft_gr_1 = 0;
    hdr->reg_hdr_luma_ob_minus_oft_gb_0 = 0;
    hdr->reg_hdr_luma_ob_minus_oft_gb_1 = 0;
    hdr->reg_hdr_luma_ob_minus_oft_b_0 = 0;
    hdr->reg_hdr_luma_ob_minus_oft_b_1 = 0;
    hdr->reg_hdr_long_obc_en = 0;
    hdr->reg_hdr_long_wbg_en = 1;
    hdr->reg_hdr_short_obc_en = 0;
    hdr->reg_hdr_short_wbg_en = 1;
    hdr->reg_hdr_dyn_ratio0 = fin_gain;
    hdr->reg_hdr_dyn_ratio1 = fin_gain;
    hdr->reg_hdr_dyn_ratio2 = fin_gain;
    hdr->reg_hdr_dyn_ratio3 = fin_gain;
    hdr->reg_hdr_dyn_ratio4 = fin_gain;
    hdr->reg_hdr_dyn_ratio5 = fin_gain;
    hdr->reg_hdr_dyn_ratio6 = fin_gain;
    hdr->reg_hdr_dyn_ratio7 = fin_gain;
    hdr->reg_hdr_dyn_ratio8 = fin_gain;
    hdr->reg_hdr_dyn_ratio9 = fin_gain;
    hdr->reg_hdr_dyn_ratio10 = fin_gain;
    hdr->reg_hdr_dyn_ratio11 = fin_gain;
    hdr->reg_hdr_dyn_ratio12 = fin_gain;
    hdr->reg_hdr_dyn_ratio13 = fin_gain;
    hdr->reg_hdr_dyn_ratio14 = fin_gain;
    hdr->reg_hdr_dyn_ratio15 = fin_gain;
    hdr->reg_hdr_long_wbg_gain_r = handle->IqInput->nAwbRx1024;
    hdr->reg_hdr_long_wbg_gain_gr = handle->IqInput->nAwbGx1024;
    hdr->reg_hdr_long_wbg_gain_gb = handle->IqInput->nAwbGx1024;
    hdr->reg_hdr_long_wbg_gain_b = handle->IqInput->nAwbBx1024;
    hdr->reg_hdr_short_wbg_gain_r = handle->IqInput->nAwbRx1024;
    hdr->reg_hdr_short_wbg_gain_gr = handle->IqInput->nAwbGx1024;
    hdr->reg_hdr_short_wbg_gain_gb = handle->IqInput->nAwbGx1024;
    hdr->reg_hdr_short_wbg_gain_b = handle->IqInput->nAwbBx1024;
    hdr->reg_hdr_long_clip_ub = (nScale * 0xfff + 0x200) >> 10;
    hdr->reg_hdr_short_yc_up = 0x3ffc00 / u2Ratio;
    hdr->reg_hdr_short_clip_ub = 0xfff;

    return 0;
}

int IspRegSetRGBIR(iq_handle_t *handle, IQ_RGBIR_CFG *cfg)
{
    MS_U32 tag;
    MS_U32 MVar1;
    const u16 *puVar2;

    tag = 0x2c5;
    puVar2 = iq_RGBIR_offset;
    do
    {
        MVar1 = tag + 1;
        WriteRegs(handle->IqDbgBuf,&handle->IspRegShd->Shd,&handle->IspRegShd->ShdPerFrame, cfg->data + *puVar2,tag);
        tag = MVar1;
        puVar2 = puVar2 + 1;
    } while (MVar1 != 0x2d1);
    handle->IspRegShd->dirty[0x11] = 1;
    return 0;
}

void IspRegSetWDRLOC_LocalSizeEX(HalIspRegShadowPerFrame_t *handle, u16 u16Width, u16 u16Height, u16 u16Bg1Num, u8 u8Bg2Num, u8 u8Bg2Ly3Num, u8 *u8Bg1NumW, u8 *u8Bg1NumH, u8 *u8Bg2Ly2NumW, u8 *u8Bg2Ly2NumH, u8 *u8Bg2Ly3NumW, u8 *u8Bg2Ly3NumH)
{
    static const u32 s_au32Init[] = {0x90010, 0xc0015, 0xe0018, 0x10001c, 0x9000c, 0xc0010, 0xf0014, 0x120018, 0xa000a, 0xc000c, 0xf000f, 0x120012};
    MI_BOOL bVar2;
    u32 uVar3;
    u32 uVar4;
    u32 uVar6;
    const u32 *puVar7;
    const u32 *puVar8;
    int iVar9;
    u32 uVar10;
    u16 uVar11;

    u32 *pauVar12;
    u32 uVar13;
    u32 uVar14;
    u16 u16Bg1NumSet [3] [4] [2];
    uVar4 = (u32)u16Height;
    uVar6 = (u32)u16Width;
    pauVar12 = (u32 *)u16Bg1NumSet;
    puVar7 = s_au32Init;
    do
    {
        puVar8 = puVar7 + 2;
        pauVar12[0] = puVar7[0];
        pauVar12[1] = puVar7[1];
        pauVar12 = pauVar12 + 2;
        puVar7 = puVar8;
    } while (puVar8 != s_au32Init + 12);
    uVar10 = 0;
    if (u16Bg1Num != 0)
    {
        if (3 < u16Bg1Num)
            u16Bg1Num = 4;
        uVar10 = (u32)(u16)(u16Bg1Num - 1);
    }
    if (uVar6 < uVar4)
    {
        uVar3 = ((int)(uVar6 << 4) / (int)(uVar4));
        if ((uVar3 & 0xffff) < 10)
        {
            iVar9 = 0;
        }
        else if ((uVar3 & 0xffff) < 0xd)
        {
            iVar9 = 1;
        }
        else
            iVar9 = 2;
        uVar13 = (u32)u16Bg1NumSet[iVar9][uVar10][0];
        uVar10 = ((int)((uVar4 - 1) + uVar13) / (int)(uVar13));
        uVar3 = uVar10 & 0xffff;
        uVar14 = (uVar10 & 0xffff) >> 1;
        if ((((uVar3 < 9) || (uVar3 < u16Width >> 5)) || ((u32)(((u64)u16Width * 2) / 0xb) < uVar3)) || (((uVar3 < u16Height >> 5 || ((u32)(((u64)u16Height * 2) / 0xb) < uVar3)) || (uVar4 < 0x280))))
        {
            bVar2 = 0;
        }
        else
        {
            for (; (int)uVar14 < (int)(uVar3 * uVar13 - uVar4); uVar13 = (uVar13 - 1) & 0xffff)
                ;
            bVar2 = 1;
        }
        uVar11 = (u16)((uVar10 << 0x14) >> 0x10);
        handle->isp_wdr1_cfg.reg_wdr_bg1_boxw = uVar11 >> 4;
        handle->isp_wdr1_cfg.reg_wdr_bg1_boxh = uVar11 >> 4;
        iVar9 = ((int)(uVar6 + uVar14) / (int)(uVar3));
        uVar11 = (((short)iVar9 - 1U) & 0x1f) | (u16)(((uVar13 - 1) & 0x1f) << 8);
    }
    else
    {
        uVar3 = ((int)(uVar4 << 4) / (int)(uVar6));
        if ((uVar3 & 0xffff) < 10)
        {
            iVar9 = 0;
        }
        else if ((uVar3 & 0xffff) < 0xd)
        {
            iVar9 = 1;
        }
        else
            iVar9 = 2;
        uVar13 = (u32)u16Bg1NumSet[iVar9][uVar10][0];
        uVar10 = ((int)((uVar6 - 1) + uVar13) / (int)(uVar13));
        uVar3 = uVar10 & 0xffff;
        uVar14 = (uVar10 & 0xffff) >> 1;
        if (((uVar3 < 9) || (uVar3 < u16Width >> 5)) || (((u32)(((u64)u16Width * 2) / 0xb) < uVar3 || (((uVar3 < u16Height >> 5 || ((u32)(((u64)u16Height * 2) / 0xb) < uVar3)) || (uVar6 < 0x280))))))
        {
            bVar2 = 0;
        }
        else
        {
            for (; (int)uVar14 < (int)(uVar3 * uVar13 - uVar6); uVar13 = (uVar13 - 1) & 0xffff)
                ;
            bVar2 = 1;
        }
        uVar11 = (u16)((uVar10 << 0x14) >> 0x10);
        handle->isp_wdr1_cfg.reg_wdr_bg1_boxw = uVar11 >> 4;
        handle->isp_wdr1_cfg.reg_wdr_bg1_boxh = uVar11 >> 4;
        iVar9 = ((int)(uVar4 + uVar14) / (int)(uVar3));
        uVar11 = (((short)uVar13 - 1U) & 0x1f) | (u16)(((iVar9 - 1U) & 0x1f) << 8);
    }
    *(u16 *)((u8 *)&(handle->isp_wdr1_cfg) + 0x34) = uVar11 | (*(u16 *)((u8 *)&(handle->isp_wdr1_cfg) + 0x34) & 0xe0e0);
    iVar9 = ((int)(0x10000) / (int)(handle->isp_wdr1_cfg.reg_wdr_bg1_boxw));
    handle->isp_wdr1_cfg.reg_wdr_bg1_reci_mw = iVar9;
    iVar9 = ((int)(0x10000) / (int)(handle->isp_wdr1_cfg.reg_wdr_bg1_boxh));
    uVar10 = uVar6;
    if (uVar4 <= uVar6)
        uVar10 = uVar4;
    *(u16 *)((u8 *)&(handle->isp_wdr1_cfg) + 0x30) = (*(u16 *)((u8 *)&(handle->isp_wdr1_cfg) + 0x30) & 0xe000) | ((u16)iVar9 & 0x1fff);
    if (uVar10 < 0x18)
    {
        bVar2 = 0;
    }
    else
    {
        uVar3 = 0;
        uVar10 = ((uVar10 & 0x7fff) << 1) / 3;
        do
        {
            if (uVar10 < 2)
                break;
            uVar3 = uVar3 + 1;
            uVar10 = uVar10 >> 1;
        } while (uVar3 != 8);
        uVar10 = 9 - u8Bg2Num;
        if ((int)uVar10 < 4)
        {
            uVar3 = 4;
        }
        else
        {
            if ((int)uVar10 <= (int)uVar3)
                uVar3 = uVar10;
            uVar3 = uVar3 & 0xffff;
        }
        uVar14 = 1 << (uVar3 & 0xff);
        uVar13 = (uVar14 & 0xffff) >> 1;
        uVar10 = ((int)(uVar13 + uVar6) / (int)(uVar14));
        uVar4 = ((int)(uVar13 + uVar4) / (int)(uVar14));
        handle->isp_wdr2_cfg.reg_wdr_bg2_ly2_s = uVar3;
        handle->isp_wdr2_cfg.reg_wdr_bg2_ly2_wm1 = (s8)uVar14 - 1;
        handle->isp_wdr2_cfg.reg_wdr_bg2_ly2_xm1 = (s8)uVar10 - 1;
        handle->isp_wdr2_cfg.reg_wdr_bg2_ly2_ym1 = (s8)uVar4 - 1;
        iVar9 = ((int)(1 << ((uVar3 + 10) & 0xff)) / (int)(uVar14 + 1));
        handle->isp_wdr2_cfg.reg_wdr_bg2_ly2_reci = iVar9;
        uVar6 = uVar10 & 0xffff;
        if ((uVar4 & 0xffff) <= (uVar10 & 0xffff))
            uVar6 = uVar4 & 0xffff;
        uVar6 = (uVar6 & 0x7fff) * 2;
        if (uVar6 < 6)
        {
            uVar13 = 0;
        }
        else
        {
            uVar13 = 1;
            if (uVar6 / 6 != 1)
            {
                if (uVar6 / 0xc == 1)
                {
                    uVar13 = 2;
                }
                else
                    uVar13 = 3;
            }
        }
        uVar6 = 4 - u8Bg2Ly3Num;
        if ((int)uVar6 < 0)
        {
            uVar13 = 0;
        }
        else
        {
            if ((int)uVar6 <= (int)uVar13)
                uVar13 = uVar6;
            uVar13 = uVar13 & 0xff;
        }
        uVar14 = 1 << uVar13;
        uVar3 = uVar3 + uVar13;
        uVar6 = (uVar14 & 0xffff) >> 1;
        if (uVar3 < 4)
            uVar3 = 4;
        *(u16 *)((u8 *)&(handle->isp_wdr2_cfg) + 0xc) = (((u16)uVar13 | (short)(s8)((s8)uVar14 + -1) << 8) & 0x703) | (*(u16 *)((u8 *)&(handle->isp_wdr2_cfg) + 0xc) & 0xf8fc);
        iVar9 = ((int)(uVar6 + (uVar10 & 0xffff)) / (int)(uVar14));
        handle->isp_wdr2_cfg.reg_wdr_bg2_ly3_xm1 = (s8)iVar9 - 1;
        iVar9 = ((int)(uVar6 + (uVar4 & 0xffff)) / (int)(uVar14));
        handle->isp_wdr2_cfg.reg_wdr_bg2_ly3_ym1 = (s8)iVar9 - 1;
        *(u16 *)((u8 *)&(handle->isp_wdr2_cfg) + 0x1c) = (u16)(((uVar3 | ((1 << (uVar3 & 0xff)) + -1) * 0x10) << 0x11) >> 0x11) | (*(u16 *)((u8 *)&(handle->isp_wdr2_cfg) + 0x1c) & 0x8000);
        iVar9 = ((int)(1 << ((uVar13 + 10) & 0xff)) / (int)(uVar14 + 1));
        handle->isp_wdr2_cfg.reg_wdr_bg2_ly3_reci = iVar9;
    }
    uVar6 = handle->isp_wdr1_cfg.reg_wdr_bg1_ynum_m1;
    uVar4 = uVar6 + 1;
    uVar10 = handle->isp_wdr1_cfg.reg_wdr_bg1_xnum_m1;
    if (((uVar10 * uVar4 + uVar4 < 0x201) && (uVar10 + 1 <= uVar4 * 3)) && ((uVar4 <= (uVar10 + 1) * 3 && (4 < uVar10))))
    {
        if (uVar6 < 5)
            bVar2 = 0;
    }
    else
        bVar2 = 0;
    *u8Bg1NumW = handle->isp_wdr1_cfg.reg_wdr_bg1_xnum_m1 + 1;
    *u8Bg1NumH = handle->isp_wdr1_cfg.reg_wdr_bg1_ynum_m1 + 1;
    *u8Bg2Ly2NumW = handle->isp_wdr2_cfg.reg_wdr_bg2_ly2_xm1 + 1;
    *u8Bg2Ly2NumH = handle->isp_wdr2_cfg.reg_wdr_bg2_ly2_ym1 + 1;
    *u8Bg2Ly3NumW = handle->isp_wdr2_cfg.reg_wdr_bg2_ly3_xm1 + 1;
    *u8Bg2Ly3NumH = handle->isp_wdr2_cfg.reg_wdr_bg2_ly3_ym1 + 1;
    if (!bVar2)
        handle->isp_wdr0_cfg.reg_wdr_en = 0;
}

int IspRegSetWDRLOC(iq_handle_t *handle, IQ_WDRLOC_CFG *cfg)
{
    static const u32 s_au32Init[] = {0x8000000, 0x18001000, 0x28002000, 0x38003000, 0x48004000, 0x58005000, 0x68005ff7, 0x78007000, 0x88008000, 0x98009000, 0xa800a000, 0xb800b000, 0xc800c000, 0xd800d000, 0xe800e000, 0xf800f000, 0xffff};
    u64 p1;
    MS_S32 MVar1;
    DrvMloadShd_t **ppDVar2;
    s8 sVar3;
    u8 bVar4;
    u16 uVar5;
    u32 uVar6;
    u32 uVar7;
    IqInput_t *pIVar8;
    DrvIspShd_t *pDVar9;
    int iVar10;
    int iVar11;
    MS_U8 *pMVar12;
    MS_U32 MVar13;
    u16 uVar14;
    const u16 *puVar15;
    u32 uVar16;
    MS_U32 MVar17;
    u32 uVar18;
    MI_BOOL bVar19;
    u64 uVar20;
    u64 uVar21;
    MS_U64 nRemainder;
    MS_U16 linear_c[33];

    if (handle->D3DCount != 0)
    {
        pMVar12 = handle->iq_sub.IQ_WDRLOC.data + 0x35;
        do
        {
            pMVar12 = pMVar12 + 2;
            iVar10 = (u32)*(u16 *)pMVar12 * (100 - handle->D3DPercentValue);
            if (iVar10 < 100)
            {
                iVar10 = 0;
            }
            else if (iVar10 < 0x31f9c)
            {
                iVar10 = iVar10 / 100;
            }
            else
                iVar10 = 0x7ff;
            MVar1 = MinMaxNormalizationS32((u32)handle->D3DCount,(u32)handle->D3DCounterThr,1,iVar10, (u32)*(u16 *)pMVar12);
            *(u16 *)pMVar12 = (u16)MVar1;
        } while (handle->iq_sub.IQ_WDRLOC.data + 0x3d != pMVar12);
    }
    MVar17 = 0x2d3;
    puVar15 = iq_WDRLOC_offset;
    do
    {
        MVar13 = MVar17 + 1;
        WriteRegs(handle->IqDbgBuf,&handle->IspRegShd->Shd,&handle->IspRegShd->ShdPerFrame, cfg->data + *puVar15,MVar17);
        MVar17 = MVar13;
        puVar15 = puVar15 + 1;
    } while (MVar13 != 0x34f);
    if ((cfg->data[1] != 1) || (cfg->data[0] != 0))
    {
        if (cfg->data[0] == 1)
        {
            pDVar9 = handle->IspRegShd;
            MVar17 = handle->IqInput->nCropSizeW;
            MVar13 = handle->IqInput->nCropSizeH;
            memcpy(linear_c,(void *)s_au32Init,0x42);
            pDVar9->ShdPerFrame.isp_wdr0_cfg.reg_wdr_en = 1;
            handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_nr_en = 0;
            handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_strength = 0;
            handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_blend_gamma = 0;
            handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_blend_f = 0;
            handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_cigdgn = 0x20;
            handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_cirblimit = 0;
            handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_sat_hgain = 0;
            IspRegSetWDRLOC_LocalSizeEX(&handle->IspRegShd->ShdPerFrame,(u16)MVar17,(u16)MVar13,(u16)cfg->data[0x99], cfg->data[0x9a],cfg->data[0x9b],&handle->uWDRBg1NumW,&handle->uWDRBg1NumH, &handle->uWDRBg2Ly2NumW,&handle->uWDRBg2Ly2NumH,&handle->uWDRBg2Ly3NumW, &handle->uWDRBg2Ly3NumH);
            IspMLoadSetWDRLOC(handle);
            if (handle->frameCnt == 0)
            {
                if ((handle->doIP1st[0x15] == 0) && (cfg->data[1] == 1))
                    handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_frame_1st_en = 1;
            }
            else
            {
                handle->doIP1st[0x15] = cfg->data[1];
                handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_frame_1st_en = 0;
            }
            ppDVar2 = &handle->MloadShd;
            handle->MloadShd->Shd.i6d_wdr_tbl0[0xf0] = 0x1000;
            handle->MloadShd->Shd.i6d_wdr_tbl0[0xf1] = 0x1111;
            handle->MloadShd->Shd.i6d_wdr_tbl0[0xf2] = 0x1111;
            handle->MloadShd->Shd.i6d_wdr_tbl0[0xf4] = 0x1111;
            handle->MloadShd->Shd.i6d_wdr_tbl0[0xf5] = 0x8011;
            handle->MloadShd->Shd.i6d_wdr_tbl0[0xf6] = 0x800;
            iVar10 = 0xf8;
            do
            {
                ((*ppDVar2)->Shd).i6d_wdr_tbl0[iVar10] = 0x80;
                ((*ppDVar2)->Shd).i6d_wdr_tbl0[iVar10 + 1] = 0x8008;
                iVar11 = iVar10 + 4;
                ((*ppDVar2)->Shd).i6d_wdr_tbl0[iVar10 + 2] = 0x800;
                iVar10 = iVar11;
            } while (iVar11 != 0x118);
            uVar6 = 0;
            do
            {
                uVar18 = uVar6 + 1;
                bVar19 = (uVar18 & 3) != 0;
                uVar7 = 0;
                uVar16 = uVar6;
                if (bVar19)
                {
                    uVar7 = (int)uVar6 >> 2;
                    uVar16 = uVar6 & 3;
                }
                if (bVar19)
                    uVar7 = (u32)linear_c[uVar7 * 3 + uVar16];
                ((*ppDVar2)->Shd).i6d_wdr_tbl2[uVar6] = (u16)uVar7;
                uVar6 = uVar18;
            } while (uVar18 != 0x2c);
            handle->MloadShd->dirty[5] = 1;
            handle->MloadShd->dirty[7] = 1;
        }
        goto LAB_60057c9c;
    }
    IspMLoadSetWDRLOC(handle);
    bVar4 = *((u8 *)&handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg + 0x1);
    if (handle->IqInput->nMode - IQ_MODE_HDR < 2)
    {
        bVar4 = bVar4 & 0xfd;
    }
    else
        bVar4 = bVar4 | 2;
    *((u8 *)&handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg + 0x1) = bVar4;
    uVar6 = handle->PreTotalGain;
    pIVar8 = handle->IqInput;
    nRemainder = 0;
    uVar7 = handle->PreShutter;
    uVar18 = pIVar8->nTotalGain;
    uVar16 = pIVar8->nShutter;
    IspRegSetWDRLOC_LocalSizeEX(&handle->IspRegShd->ShdPerFrame,(u16)pIVar8->nCropSizeW,(u16)pIVar8->nCropSizeH, (u16)cfg->data[0x99],cfg->data[0x9a],cfg->data[0x9b],&handle->uWDRBg1NumW, &handle->uWDRBg1NumH,&handle->uWDRBg2Ly2NumW,&handle->uWDRBg2Ly2NumH, &handle->uWDRBg2Ly3NumW,&handle->uWDRBg2Ly3NumH);
    pDVar9 = handle->IspRegShd;
    bVar4 = pDVar9->ShdPerFrame.isp_wdr2_cfg.reg_wdr_bg2_ly2_wm1;
    uVar14 = pDVar9->ShdPerFrame.isp_wdr1_cfg.reg_wdr_bg1_xnum_m1;
    uVar5 = pDVar9->ShdPerFrame.isp_wdr2_cfg.reg_wdr_bg2_ly3_wm1;
    if (((handle->bg1_boxnum != uVar14) || (handle->bg2_ly2boxnum != (u16)bVar4)) || (handle->bg2_ly3boxnum != uVar5))
    {
        if (handle->bg1_boxnum != 0)
        {
            pDVar9->dirty[1] = 1;
            handle->IspRegShd->Shd.isp_tnr_cfg.reg_tnr_str_y = 0x7f;
            handle->IspRegShd->Shd.isp_tnr_cfg.reg_tnr_str_c = 0x7f;
            handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_syn_c1_1 = 0;
            handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_syn_c1_2 = 0;
            handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_syn_c1_4 = 0;
            handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_syn_c1_3 = 0;
            handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_syn_c2_1 = 0;
            handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_syn_c2_2 = 0;
            handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_syn_c2_3 = 0;
            handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_syn_c2_4 = 0;
            (*handle->pIQ_IQTrigger)(handle,4,2);
            (*handle->pIQ_IQTrigger)(handle,4,21);
        }
        handle->bg1_boxnum = uVar14;
        handle->bg2_ly2boxnum = (u16)bVar4;
        handle->bg2_ly3boxnum = uVar5;
    }
    pDVar9 = handle->IspRegShd;
    if (handle->IqInput->n1stFrame == MS_FALSE)
    {
        handle->doIP1st[0x15] = cfg->data[1];
        pDVar9->ShdPerFrame.isp_wdr0_cfg.reg_wdr_frame_1st_en = 0;
        if ((((uVar18 == uVar6) && (uVar16 == uVar7)) || ((-1 < handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx1[0] && (handle->IQAPI20.DUMMY_EX.bEnable == E_SS_IQ_TRUE)))) || (handle->frameCnt < 0xb))
            goto LAB_60057c50;
        uVar21 = (u64)uVar18 * (u64)uVar16;
        handle->IspRegShd->ShdPerFrame.isp_3dnr0_cfg.reg_bn_log_out_5 = 9;
        p1 = (u64)uVar6 * (u64)uVar7;
        uVar20 = uVar21;
        if (uVar21 == 0)
            uVar20 = 1;
        uVar20 = CamOsMathDivU64(p1 * 0x400,uVar20,&nRemainder);
        uVar6 = (u32)uVar20;
        if (uVar6 < 0x4000)
        {
            if (uVar6 < 0x2000)
            {
                if (uVar6 < 0x1000)
                {
                    sVar3 = 0;
                }
                else
                    sVar3 = 1;
            }
            else
                sVar3 = 2;
        }
        else
            sVar3 = 3;
        uVar6 = uVar6 >> sVar3;
        if (0xffe < uVar6)
            uVar6 = 0xfff;
        handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_ef_ratio = uVar6;
        handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_ef_base = sVar3;
        if (p1 == 0)
            p1 = 1;
        uVar21 = CamOsMathDivU64(uVar21 * 0x400,p1,&nRemainder);
        uVar6 = (u32)uVar21;
        if (uVar6 < 0x4000)
        {
            if (uVar6 < 0x2000)
            {
                if (uVar6 < 0x1000)
                {
                    sVar3 = 0;
                }
                else
                    sVar3 = 1;
            }
            else
                sVar3 = 2;
        }
        else
            sVar3 = 3;
        uVar6 = uVar6 >> sVar3;
        if (0xffe < uVar6)
            uVar6 = 0xfff;
        handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_efr_ratio = uVar6;
        handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_efr_base = sVar3;
    }
    else
    {
        if ((handle->doIP1st[0x15] == 0) && (cfg->data[1] == 1))
            pDVar9->ShdPerFrame.isp_wdr0_cfg.reg_wdr_frame_1st_en = 1;
    LAB_60057c50:
        handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_ef_ratio = 0x400;
        handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_ef_base = 0;
        handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_efr_ratio = 0x400;
        handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg.reg_wdr_efr_base = 0;
    }
    handle->PreTotalGain = uVar18;
    handle->PreShutter = uVar16;
LAB_60057c9c:
    handle->IspRegShd->dirty[0x12] = 1;
    return 0;
}

int IspMLoadSetALSC_P1(iq_handle_t *handle)
{
    return 0;
}


int IspMLoadSetDEFOG(iq_handle_t *handle)
{
    int iVar1;
    u32 uVar2;
    u32 uVar3;
    u32 uVar4;
    u32 uVar5;
    u32 uVar6;
    u32 uVar7;
    MS_U8 *pMVar8;
    u32 uVar9;
    MS_U64 tmp_line;

    handle->MloadShd->Shd.i6d_wdr_tbl0[0x1b8] = (u16)(((u32)*(u16 *)(handle->iq_sub.IQ_DEFOG.data + 9) << 0x14) >> 0x14) + (u16)handle->iq_sub.IQ_DEFOG.data[0xb] * 0x1000;
    uVar5 = 0;
    tmp_line = 0;
    pMVar8 = handle->iq_sub.IQ_DEFOG.data + 0xc;
    do
    {
        uVar2 = uVar5 - 0x20;
        uVar7 = 0x20 - uVar5;
        uVar3 = *pMVar8 & 0xf;
        uVar6 = uVar5 & 0xff;
        uVar5 = uVar5 + 4;
        *(u32 *)&tmp_line = (u32)tmp_line | uVar3 << uVar6;
        *(u32 *)((char *)&tmp_line + 4) = *(u32 *)((char *)&tmp_line + 4) | uVar3 << (uVar2 & 0xff) | uVar3 >> (uVar7 & 0xff);
        pMVar8 = pMVar8 + 1;
    } while (uVar5 != 0x14);
    uVar6 = 0;
    CamOsMemcpy(handle->MloadShd->Shd.i6d_wdr_tbl0 + 0x1b9,&tmp_line,6);
    handle->MloadShd->Shd.i6d_wdr_tbl0[0x1bc] = 0;
    uVar5 = (u32)*(u16 *)(handle->iq_sub.IQ_DEFOG.data + 0x11);
    uVar2 = 2;
    *(u32 *)&tmp_line = uVar5 << 0x18;
    *(u32 *)((char *)&tmp_line + 4) = (uVar5 & 0xfff) >> 8 | (*(u16 *)(handle->iq_sub.IQ_DEFOG.data + 0x13) & 0xfff) << 4;
    CamOsMemcpy(handle->MloadShd->Shd.i6d_wdr_tbl0 + 0x1bc,&tmp_line,8);
    do
    {
        uVar5 = 0;
        tmp_line = 0;
        do
        {
            iVar1 = uVar2 * 2;
            uVar7 = uVar5 - 0x20;
            uVar9 = 0x20 - uVar5;
            uVar6 = (uVar6 + 1) & 0xffff;
            uVar2 = (uVar2 + 1) & 0xffff;
            uVar4 = *(u16 *)(handle->iq_sub.IQ_DEFOG.data + iVar1 + 0x11) & 0xfff;
            uVar3 = uVar5 & 0xff;
            uVar5 = uVar5 + 0xc;
            *(u32 *)&tmp_line = uVar4 << uVar3 | (u32)tmp_line;
            *(u32 *)((char *)&tmp_line + 4) = *(u32 *)((char *)&tmp_line + 4) | uVar4 << (uVar7 & 0xff) | uVar4 >> (uVar9 & 0xff);
            if (uVar5 == 0x30)
                break;
        } while (uVar6 < 5);
        CamOsMemcpy(handle->MloadShd->Shd.i6d_wdr_tbl0 + ((uVar6 - 1) & 0xfffffffc) + 0x1c0,&tmp_line,8) ;
        if (4 < uVar6)
        {
            handle->MloadShd->dirty[5] = 1;
            return 0;
        }
    } while ( 1 );
}

int IspRegSetPFC(iq_handle_t *handle, IQ_PFC_CFG *cfg)
{
    int i;
    int str = DBG_IQ_PFC_START + 1;
    int cnt = DBG_IQ_PFC_END - DBG_IQ_PFC_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_PFC_offset[i], str + i);

    if (cfg->data[0] == 1)
        IspMLoadSetPFC(handle);
    handle->IspRegShd->dirty[SHAD_PFC] = 1;

    return 0;
}

int IspMLoadSetSDC(iq_handle_t *handle)
{
    return 0;
}


int IspRegSetGAMA_C2A_ISP(iq_handle_t *handle, IQ_GAMA_C2A_ISP_CFG *cfg)
{
    int i;
    int str = DBG_IQ_GAMA_C2A_ISP_START + 1;
    int cnt = DBG_IQ_GAMA_C2A_ISP_END - DBG_IQ_GAMA_C2A_ISP_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_GAMA_C2A_ISP_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_GAMA_C2A_ISP] = 1;
    if (cfg->data[0] == 1)
        IspMLoadSetGAMA_C2A_ISP(handle);

    return 0;
}

int IspMLoadSetROIGAMA(iq_handle_t *handle)
{
    DrvMloadShd_t **ppDVar1;
    MI_ISP_IQ_YuvGammaParam_t *pMVar2;
    int iVar3;
    int iVar4;
    MI_S16 *pMVar5;

    ppDVar1 = &handle->MloadShd;
    pMVar2 = &handle->IQAPI20.ROI.stYUVGamma;
    iVar4 = 3;
    do
    {
        ((*ppDVar1)->Shd).i6d_roi_gm[iVar4 + -1] = pMVar2->u16LutY[0];
        iVar3 = iVar4 + 4;
        ((*ppDVar1)->Shd).i6d_roi_gm[iVar4] = 0;
        pMVar2 = (MI_ISP_IQ_YuvGammaParam_t *)(pMVar2->u16LutY + 1);
        iVar4 = iVar3;
    } while (iVar3 != 0x403);
    iVar4 = 1;
    pMVar5 = handle->IQAPI20.ROI.stYUVGamma.s16LutU;
    do
    {
        ((*ppDVar1)->Shd).i6d_roi_gm[iVar4 + -1] = *pMVar5;
        ((*ppDVar1)->Shd).i6d_roi_gm[iVar4] = pMVar5[0x80];
        ((*ppDVar1)->Shd).i6d_roi_gm[iVar4 + 0x1ff] = *pMVar5;
        iVar3 = iVar4 + 4;
        ((*ppDVar1)->Shd).i6d_roi_gm[iVar4 + 0x200] = pMVar5[0x80];
        iVar4 = iVar3;
        pMVar5 = pMVar5 + 1;
    } while (iVar3 != 0x201);
    (*ppDVar1)->dirty[4] = 1;
    return 0;
}

int IspRegSetYUVGAMA(iq_handle_t *handle, IQ_YUVGAMA_CFG *cfg)
{
    int i;
    int str = DBG_IQ_YUVGAMA_START + 1;
    int cnt = DBG_IQ_YUVGAMA_END - DBG_IQ_YUVGAMA_START - 1;

    for (i = 0; i < cnt; i++)
        WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, cfg->data + iq_YUVGAMA_offset[i], str + i);

    handle->IspRegShd->dirty[SHAD_YUVGAMA] = 1;
    if (cfg->data[0] == 1)
        IspMLoadSetYUVGAMA(handle);

    return 0;
}

int IspMLoadSetALSC_H(iq_handle_t *handle)
{
    static const u32 u4DefaultH[129] = { 0xfd369736, 0xfd369736, 0xfd379735, 0xfd379735, 0xfd389734, 0xfd389734, 0xfd399733, 0xfd399733, 0xfd3a9732, 0xfd3a9732, 0xfd3b9731, 0xfd3b9731, 0xfd3c9730, 0xfc3d9730, 0xfc3e972f, 0xfc3e972f, 0xfc3f972e, 0xfc3f972e, 0xfd3f972d, 0xfd3f972d, 0xfd3f972d, 0xfd40972c, 0xfd40972c, 0xfd42962b, 0xfd42962b, 0xfd43962a, 0xfd43962a, 0xfd449629, 0xfd449629, 0xfd459628, 0xfd459628, 0xfd459628, 0xfd469627, 0xfd479527, 0xfd489526, 0xfd489526, 0xfd499525, 0xfd499525, 0xfd499525, 0xfd4a9524, 0xfd4b9424, 0xfd4c9423, 0xfd4c9423, 0xfd4d9422, 0xfd4d9422, 0xfd4d9422, 0xfd4f9321, 0xfd4f9321, 0xfd509320, 0xfd509320, 0xfd509320, 0xfd51931f, 0xfd52921f, 0xfe52921e, 0xfe52921e, 0xfe52921e, 0xfe53921d, 0xfe54911d, 0xfe55911c, 0xfe55911c, 0xfe55911c, 0xfe57901b, 0xfe57901b, 0xfe57901b, 0xfe58901a, 0xfe598f1a, 0xfe5a8f19, 0xfe5a8f19, 0xfe5a8f19, 0xff5b8e18, 0xff5b8e18, 0xff5b8e18, 0xff5c8e17, 0xff5d8d17, 0xff5d8d17, 0xff5e8d16, 0xff5f8c16, 0xff5f8c16, 0x5f8c15, 0x608b15, 0x608b15, 0x618b14, 0x618b14, 0x628a14, 0x638a13, 0x638a13, 0x648913, 0x1648912, 0x1648912, 0x1658812, 0x1668811, 0x1668811, 0x1678711, 0x1688710, 0x1688710, 0x2688610, 0x2688610, 0x26a850f, 0x26a850f, 0x26a850f, 0x26c840e, 0x26c840e, 0x26c840e, 0x26d830e, 0x36d830d, 0x36e820d, 0x36e820d, 0x36d820c, 0x46f810c, 0x46f810c, 0x470800c, 0x471800b, 0x471800b, 0x4727f0b, 0x4727f0b, 0x6727e0a, 0x5737e0a, 0x5747d0a, 0x5747d0a, 0x6747d09, 0x6757c09, 0x6757c09, 0x6767b09, 0x7767b08, 0x7777a08, 0x7777a08, 0x7777a08, 0x7787908, 0x7787908 };
    const u32 *puVar1;
    u32 uVar2;
    int iVar3;
    int iVar4;
    puVar1 = u4DefaultH;
    iVar3 = 0;
    do
    {
        uVar2 = *puVar1;
        handle->MloadShd->Shd.i6d_alsc_h[iVar3] = (u16)uVar2;
        iVar4 = iVar3 + 2;
        handle->MloadShd->Shd.i6d_alsc_h[iVar3 + 1] = (u16)(uVar2 >> 0x10);
        puVar1 = puVar1 + 1;
        iVar3 = iVar4;
    } while (iVar4 != 0x102);
    handle->MloadShd->dirty[0] = 1;
    return 0;
}

int IspMLoadSetALSC_V(iq_handle_t *handle)
{
    static const u32 u4DefaultV[129] = { 0xfd369736, 0xfd369736, 0xfd379735, 0xfd379735, 0xfd389734, 0xfd389734, 0xfd399733, 0xfd399733, 0xfd3a9732, 0xfd3a9732, 0xfd3b9731, 0xfd3b9731, 0xfd3c9730, 0xfc3d9730, 0xfc3e972f, 0xfc3e972f, 0xfc3f972e, 0xfc3f972e, 0xfd3f972d, 0xfd3f972d, 0xfd3f972d, 0xfd40972c, 0xfd40972c, 0xfd42962b, 0xfd42962b, 0xfd43962a, 0xfd43962a, 0xfd449629, 0xfd449629, 0xfd459628, 0xfd459628, 0xfd459628, 0xfd469627, 0xfd479527, 0xfd489526, 0xfd489526, 0xfd499525, 0xfd499525, 0xfd499525, 0xfd4a9524, 0xfd4b9424, 0xfd4c9423, 0xfd4c9423, 0xfd4d9422, 0xfd4d9422, 0xfd4d9422, 0xfd4f9321, 0xfd4f9321, 0xfd509320, 0xfd509320, 0xfd509320, 0xfd51931f, 0xfd52921f, 0xfe52921e, 0xfe52921e, 0xfe52921e, 0xfe53921d, 0xfe54911d, 0xfe55911c, 0xfe55911c, 0xfe55911c, 0xfe57901b, 0xfe57901b, 0xfe57901b, 0xfe58901a, 0xfe598f1a, 0xfe5a8f19, 0xfe5a8f19, 0xfe5a8f19, 0xff5b8e18, 0xff5b8e18, 0xff5b8e18, 0xff5c8e17, 0xff5d8d17, 0xff5d8d17, 0xff5e8d16, 0xff5f8c16, 0xff5f8c16, 0x5f8c15, 0x608b15, 0x608b15, 0x618b14, 0x618b14, 0x628a14, 0x638a13, 0x638a13, 0x648913, 0x1648912, 0x1648912, 0x1658812, 0x1668811, 0x1668811, 0x1678711, 0x1688710, 0x1688710, 0x2688610, 0x2688610, 0x26a850f, 0x26a850f, 0x26a850f, 0x26c840e, 0x26c840e, 0x26c840e, 0x26d830e, 0x36d830d, 0x36e820d, 0x36e820d, 0x36f820c, 0x46f810c, 0x46f810c, 0x470800c, 0x471800b, 0x471800b, 0x4727f0b, 0x4727f0b, 0x6727e0a, 0x5737e0a, 0x5747d0a, 0x5747d0a, 0x6747d09, 0x6757c09, 0x6757c09, 0x6767b09, 0x7767b08, 0x7777a08, 0x7777a08, 0x7777a08, 0x7787908, 0x7787908 };
    const u32 *puVar1;
    u32 uVar2;
    int iVar3;
    int iVar4;
    puVar1 = u4DefaultV;
    iVar3 = 0;
    do
    {
        uVar2 = *puVar1;
        handle->MloadShd->Shd.i6d_alsc_v[iVar3] = (u16)uVar2;
        iVar4 = iVar3 + 2;
        handle->MloadShd->Shd.i6d_alsc_v[iVar3 + 1] = (u16)(uVar2 >> 0x10);
        puVar1 = puVar1 + 1;
        iVar3 = iVar4;
    } while (iVar4 != 0x102);
    handle->MloadShd->dirty[1] = 1;
    return 0;
}

int IspMLoadSetALSC(iq_handle_t *handle)
{
    MS_U8 *pMVar1;
    int iVar2;
    int iVar3;
    int iVar4;

    pMVar1 = handle->iq_sub.IQ_ALSC.data + 0x42;
    iVar2 = 0;
    for (iVar3 = 0; iVar4 = (int)(short)(u16)handle->uALSCTblW * (int)(short)(u16)handle->uALSCTblH, iVar4 - iVar3 != 0 && iVar3 <= iVar4; iVar3 = iVar3 + 1)
    {
        handle->MloadShd->Shd.i6d_alsc_p0[iVar2] = *(u16 *)(pMVar1 + 2);
        handle->MloadShd->Shd.i6d_alsc_p0[iVar2 + 1] = *(u16 *)(pMVar1 + 0x398);
        handle->MloadShd->Shd.i6d_alsc_p0[iVar2 + 2] = *(u16 *)(pMVar1 + 0x72e);
        handle->MloadShd->Shd.i6d_alsc_p0[iVar2 + 3] = 0;
        pMVar1 = pMVar1 + 2;
        iVar2 = iVar2 + 4;
    }
    handle->MloadShd->dirty[2] = 1;
    return 0;
}

int IspMLoadSetWDRLOC(iq_handle_t *handle)
{
    u16 uVar1;
    MI_BOOL bVar2;
    u32 uVar3;
    u32 uVar4;
    u32 uVar5;
    u32 uVar6;
    u32 uVar7;
    u32 uVar8;
    int iVar9;
    DrvMloadShd_t **ppDVar10;
    u32 uVar11;
    MS_U8 *pMVar12;
    int iVar13;
    u32 uVar14;
    u32 uVar15;
    MS_U8 *pMVar16;
    MS_U64 tmp_line;

    handle->MloadShd->Shd.i6d_wdr_tbl0[0] = (u16)(((u32)*(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0xd5) << 0x14) >> 0x14) + (u16)handle->iq_sub.IQ_WDRLOC.data[0xd7] * 0x1000;
    uVar8 = 0;
    tmp_line = 0;
    pMVar12 = handle->iq_sub.IQ_WDRLOC.data + 0xd8;
    do
    {
        uVar3 = uVar8 - 0x20;
        uVar14 = 0x20 - uVar8;
        uVar5 = *pMVar12 & 0xf;
        uVar11 = uVar8 & 0xff;
        uVar8 = uVar8 + 4;
        *(u32 *)&tmp_line = (u32)tmp_line | uVar5 << uVar11;
        *(u32 *)((char *)&tmp_line + 4) = *(u32 *)((char *)&tmp_line + 4) | uVar5 << (uVar3 & 0xff) | uVar5 >> (uVar14 & 0xff);
        pMVar12 = pMVar12 + 1;
    } while (uVar8 != 0x20);
    ppDVar10 = &handle->MloadShd;
    uVar8 = 2;
    CamOsMemcpy(handle->MloadShd->Shd.i6d_wdr_tbl0 + 1,&tmp_line,6);
    uVar11 = (u32)*(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0xe3);
    iVar13 = 0xe3;
    *(u32 *)((char *)&tmp_line + 4) = (uVar11 & 0xfff) >> 8 | (*(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0xe5) & 0xfff) << 4;
    *(u32 *)&tmp_line = (handle->iq_sub.IQ_WDRLOC.data[0xe0] & 0xf) | (handle->iq_sub.IQ_WDRLOC.data[0xe2] & 0xf) << 8 | (handle->iq_sub.IQ_WDRLOC.data[0xe1] & 0xf) << 4 | uVar11 << 0x18;
    CamOsMemcpy(handle->MloadShd->Shd.i6d_wdr_tbl0 + 4,&tmp_line,8);
    uVar11 = 0;
    do
    {
        tmp_line = 0;
        uVar5 = 0;
        bVar2 = 0;
        uVar14 = 0;
        uVar3 = 0;
        do
        {
            if (0x17 < uVar11)
            {
                if (!bVar2)
                    goto LAB_60056b90;
                break;
            }
            uVar6 = uVar5 - 0x20;
            uVar4 = 0x20 - uVar5;
            if (uVar11 == 0xb)
            {
                uVar8 = 0;
                iVar13 = 0xfd;
            }
            iVar9 = uVar8 * 2;
            uVar11 = (uVar11 + 1) & 0xffff;
            uVar8 = (uVar8 + 1) & 0xffff;
            uVar15 = *(u16 *)(handle->iq_sub.IQ_WDRLOC.data + iVar13 + iVar9) & 0xfff;
            uVar7 = uVar5 & 0xff;
            uVar5 = uVar5 + 0xc;
            uVar14 = uVar15 << uVar7 | uVar14;
            uVar3 = uVar3 | uVar15 << (uVar6 & 0xff) | uVar15 >> (uVar4 & 0xff);
            bVar2 = 1;
        } while (uVar5 != 0x30);
        *(u32 *)&tmp_line = uVar14;
        *(u32 *)((char *)&tmp_line + 4) = uVar3;
    LAB_60056b90:
        CamOsMemcpy(((*ppDVar10)->Shd).i6d_wdr_tbl0 + ((uVar11 - 1) & 0xfffffffc) + 8,&tmp_line,8);
    } while (uVar11 < 0x18);
    ((*ppDVar10)->Shd).i6d_wdr_tbl0[0x28] = (u16)(((u32)*(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x117) << 0x14) >> 0x14) + (u16)handle->iq_sub.IQ_WDRLOC.data[0x119] * 0x1000;
    uVar8 = 0;
    tmp_line = 0;
    pMVar12 = handle->iq_sub.IQ_WDRLOC.data + 0x11a;
    do
    {
        uVar3 = uVar8 - 0x20;
        uVar14 = 0x20 - uVar8;
        uVar5 = *pMVar12 & 0xf;
        uVar11 = uVar8 & 0xff;
        uVar8 = uVar8 + 4;
        *(u32 *)&tmp_line = uVar5 << uVar11 | (u32)tmp_line;
        *(u32 *)((char *)&tmp_line + 4) = *(u32 *)((char *)&tmp_line + 4) | uVar5 << (uVar3 & 0xff) | uVar5 >> (uVar14 & 0xff);
        pMVar12 = pMVar12 + 1;
    } while (uVar8 != 0x20);
    iVar13 = 0x125;
    uVar8 = 2;
    CamOsMemcpy(handle->MloadShd->Shd.i6d_wdr_tbl0 + 0x29,&tmp_line,6);
    uVar11 = (u32)*(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x125);
    *(u32 *)&tmp_line = (handle->iq_sub.IQ_WDRLOC.data[0x122] & 0xf) | (handle->iq_sub.IQ_WDRLOC.data[0x124] & 0xf) << 8 | (handle->iq_sub.IQ_WDRLOC.data[0x123] & 0xf) << 4 | uVar11 << 0x18;
    *(u32 *)((char *)&tmp_line + 4) = (uVar11 & 0xfff) >> 8 | (*(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x127) & 0xfff) << 4;
    uVar11 = 0;
    CamOsMemcpy(handle->MloadShd->Shd.i6d_wdr_tbl0 + 0x2c,&tmp_line,8);
    do
    {
        tmp_line = 0;
        uVar5 = 0;
        bVar2 = 0;
        uVar14 = 0;
        uVar3 = 0;
        do
        {
            if (0x17 < uVar11)
            {
                if (!bVar2)
                    goto LAB_60056c9a;
                break;
            }
            uVar6 = uVar5 - 0x20;
            uVar4 = 0x20 - uVar5;
            if (uVar11 == 0xb)
            {
                uVar8 = 0;
                iVar13 = 0x13f;
            }
            iVar9 = uVar8 * 2;
            uVar11 = (uVar11 + 1) & 0xffff;
            uVar8 = (uVar8 + 1) & 0xffff;
            uVar15 = *(u16 *)(handle->iq_sub.IQ_WDRLOC.data + iVar13 + iVar9) & 0xfff;
            uVar7 = uVar5 & 0xff;
            uVar5 = uVar5 + 0xc;
            uVar14 = uVar15 << uVar7 | uVar14;
            uVar3 = uVar3 | uVar15 << (uVar6 & 0xff) | uVar15 >> (uVar4 & 0xff);
            bVar2 = 1;
        } while (uVar5 != 0x30);
        *(u32 *)&tmp_line = uVar14;
        *(u32 *)((char *)&tmp_line + 4) = uVar3;
    LAB_60056c9a:
        CamOsMemcpy(((*ppDVar10)->Shd).i6d_wdr_tbl0 + ((uVar11 - 1) & 0xfffffffc) + 0x30,&tmp_line,8);
    } while (uVar11 < 0x18);
    ((*ppDVar10)->Shd).i6d_wdr_tbl0[0x50] = (u16)(((u32)*(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x159) << 0x14) >> 0x14) + (u16)handle->iq_sub.IQ_WDRLOC.data[0x15b] * 0x1000;
    uVar8 = 0;
    tmp_line = 0;
    pMVar12 = handle->iq_sub.IQ_WDRLOC.data + 0x15c;
    do
    {
        uVar3 = uVar8 - 0x20;
        uVar14 = 0x20 - uVar8;
        uVar5 = *pMVar12 & 0xf;
        uVar11 = uVar8 & 0xff;
        uVar8 = uVar8 + 4;
        *(u32 *)&tmp_line = uVar5 << uVar11 | (u32)tmp_line;
        *(u32 *)((char *)&tmp_line + 4) = *(u32 *)((char *)&tmp_line + 4) | uVar5 << (uVar3 & 0xff) | uVar5 >> (uVar14 & 0xff);
        pMVar12 = pMVar12 + 1;
    } while (uVar8 != 0x20);
    iVar13 = 0x167;
    uVar8 = 2;
    CamOsMemcpy(handle->MloadShd->Shd.i6d_wdr_tbl0 + 0x51,&tmp_line,6);
    uVar11 = (u32)*(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x167);
    *(u32 *)&tmp_line = (handle->iq_sub.IQ_WDRLOC.data[0x164] & 0xf) | (handle->iq_sub.IQ_WDRLOC.data[0x166] & 0xf) << 8 | (handle->iq_sub.IQ_WDRLOC.data[0x165] & 0xf) << 4 | uVar11 << 0x18;
    *(u32 *)((char *)&tmp_line + 4) = (uVar11 & 0xfff) >> 8 | (*(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x169) & 0xfff) << 4;
    uVar11 = 0;
    CamOsMemcpy(handle->MloadShd->Shd.i6d_wdr_tbl0 + 0x54,&tmp_line,8);
    do
    {
        tmp_line = 0;
        uVar5 = 0;
        bVar2 = 0;
        uVar14 = 0;
        uVar3 = 0;
        do
        {
            if (0x17 < uVar11)
            {
                if (!bVar2)
                    goto LAB_60056da8;
                break;
            }
            uVar6 = uVar5 - 0x20;
            uVar4 = 0x20 - uVar5;
            if (uVar11 == 0xb)
            {
                uVar8 = 0;
                iVar13 = 0x181;
            }
            iVar9 = uVar8 * 2;
            uVar11 = (uVar11 + 1) & 0xffff;
            uVar8 = (uVar8 + 1) & 0xffff;
            uVar15 = *(u16 *)(handle->iq_sub.IQ_WDRLOC.data + iVar13 + iVar9) & 0xfff;
            uVar7 = uVar5 & 0xff;
            uVar5 = uVar5 + 0xc;
            uVar14 = uVar15 << uVar7 | uVar14;
            uVar3 = uVar3 | uVar15 << (uVar6 & 0xff) | uVar15 >> (uVar4 & 0xff);
            bVar2 = 1;
        } while (uVar5 != 0x30);
        *(u32 *)&tmp_line = uVar14;
        *(u32 *)((char *)&tmp_line + 4) = uVar3;
    LAB_60056da8:
        CamOsMemcpy(((*ppDVar10)->Shd).i6d_wdr_tbl0 + ((uVar11 - 1) & 0xfffffffc) + 0x58,&tmp_line,8);
    } while (uVar11 < 0x18);
    ((*ppDVar10)->Shd).i6d_wdr_tbl0[0x78] = (u16)(((u32)*(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x259) << 0x14) >> 0x14) + (u16)handle->iq_sub.IQ_WDRLOC.data[0x25b] * 0x1000;
    uVar8 = 0;
    tmp_line = 0;
    pMVar12 = handle->iq_sub.IQ_WDRLOC.data + 0x25c;
    do
    {
        uVar3 = uVar8 - 0x20;
        uVar14 = 0x20 - uVar8;
        uVar5 = *pMVar12 & 0xf;
        uVar11 = uVar8 & 0xff;
        uVar8 = uVar8 + 4;
        *(u32 *)&tmp_line = uVar5 << uVar11 | (u32)tmp_line;
        *(u32 *)((char *)&tmp_line + 4) = *(u32 *)((char *)&tmp_line + 4) | uVar5 << (uVar3 & 0xff) | uVar5 >> (uVar14 & 0xff);
        pMVar12 = pMVar12 + 1;
    } while (uVar8 != 0x20);
    CamOsMemcpy(handle->MloadShd->Shd.i6d_wdr_tbl0 + 0x79,&tmp_line,6);
    uVar8 = 0;
    uVar11 = 0;
    uVar3 = 0;
    pMVar12 = handle->iq_sub.IQ_WDRLOC.data + 0x264;
    do
    {
        uVar4 = uVar8 - 0x20;
        uVar14 = 0x20 - uVar8;
        uVar6 = *pMVar12 & 0xf;
        uVar5 = uVar8 & 0xff;
        uVar8 = uVar8 + 4;
        uVar11 = uVar6 << uVar5 | uVar11;
        uVar3 = uVar6 << (uVar4 & 0xff) | uVar6 >> (uVar14 & 0xff) | uVar3;
        pMVar12 = pMVar12 + 1;
    } while (uVar8 != 0x18);
    uVar8 = (u32)*(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x26a);
    uVar5 = 2;
    *(u32 *)&tmp_line = uVar11 | uVar8 << 0x18;
    *(u32 *)((char *)&tmp_line + 4) = (uVar8 & 0xfff) >> 8 | (*(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x26c) & 0xfff) << 4 | uVar3;
    uVar8 = 0;
    CamOsMemcpy(handle->MloadShd->Shd.i6d_wdr_tbl0 + 0x7c,&tmp_line,8);
    do
    {
        tmp_line = 0;
        uVar3 = 0;
        bVar2 = 0;
        uVar14 = 0;
        uVar11 = 0;
        do
        {
            if (0xd < uVar8)
            {
                if (!bVar2)
                    goto LAB_60056ec6;
                break;
            }
            iVar13 = uVar5 * 2;
            uVar15 = uVar3 - 0x20;
            uVar6 = 0x20 - uVar3;
            uVar8 = (uVar8 + 1) & 0xffff;
            uVar5 = (uVar5 + 1) & 0xffff;
            uVar7 = *(u16 *)(handle->iq_sub.IQ_WDRLOC.data + iVar13 + 0x26a) & 0xfff;
            uVar4 = uVar3 & 0xff;
            uVar3 = uVar3 + 0xc;
            uVar14 = uVar7 << uVar4 | uVar14;
            uVar11 = uVar11 | uVar7 << (uVar15 & 0xff) | uVar7 >> (uVar6 & 0xff);
            bVar2 = 1;
        } while (uVar3 != 0x30);
        *(u32 *)&tmp_line = uVar14;
        *(u32 *)((char *)&tmp_line + 4) = uVar11;
    LAB_60056ec6:
        CamOsMemcpy(((*ppDVar10)->Shd).i6d_wdr_tbl0 + ((uVar8 - 1) & 0xfffffffc) + 0x80,&tmp_line,8);
    } while (uVar8 < 0xe);
    ((*ppDVar10)->Shd).i6d_wdr_tbl0[0xa0] = (u16)(((u32)*(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x28a) << 0x14) >> 0x14) + (u16)handle->iq_sub.IQ_WDRLOC.data[0x28c] * 0x1000;
    uVar8 = 0;
    tmp_line = 0;
    pMVar12 = handle->iq_sub.IQ_WDRLOC.data + 0x28d;
    do
    {
        uVar3 = uVar8 - 0x20;
        uVar14 = 0x20 - uVar8;
        uVar5 = *pMVar12 & 0xf;
        uVar11 = uVar8 & 0xff;
        uVar8 = uVar8 + 4;
        *(u32 *)&tmp_line = uVar5 << uVar11 | (u32)tmp_line;
        *(u32 *)((char *)&tmp_line + 4) = *(u32 *)((char *)&tmp_line + 4) | uVar5 << (uVar3 & 0xff) | uVar5 >> (uVar14 & 0xff);
        pMVar12 = pMVar12 + 1;
    } while (uVar8 != 0x20);
    CamOsMemcpy(handle->MloadShd->Shd.i6d_wdr_tbl0 + 0xa1,&tmp_line,6);
    uVar3 = (u32)*(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x298);
    uVar11 = 2;
    uVar8 = 0;
    *(u32 *)((char *)&tmp_line + 4) = (uVar3 & 0xfff) >> 8 | (*(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x29a) & 0xfff) << 4;
    *(u32 *)&tmp_line = (handle->iq_sub.IQ_WDRLOC.data[0x295] & 0xf) | (handle->iq_sub.IQ_WDRLOC.data[0x297] & 0xf) << 8 | (handle->iq_sub.IQ_WDRLOC.data[0x296] & 0xf) << 4 | uVar3 << 0x18;
    CamOsMemcpy(handle->MloadShd->Shd.i6d_wdr_tbl0 + 0xa4,&tmp_line,8);
    do
    {
        uVar5 = 0;
        tmp_line = 0;
        bVar2 = 0;
        uVar14 = 0;
        uVar3 = 0;
        do
        {
            if (10 < uVar8)
            {
                if (!bVar2)
                    goto LAB_60056fc8;
                break;
            }
            iVar13 = uVar11 * 2;
            uVar6 = uVar5 - 0x20;
            uVar15 = 0x20 - uVar5;
            uVar8 = (uVar8 + 1) & 0xffff;
            uVar11 = (uVar11 + 1) & 0xffff;
            uVar7 = *(u16 *)(handle->iq_sub.IQ_WDRLOC.data + iVar13 + 0x298) & 0xfff;
            uVar4 = uVar5 & 0xff;
            uVar5 = uVar5 + 0xc;
            uVar14 = uVar7 << uVar4 | uVar14;
            uVar3 = uVar3 | uVar7 << (uVar6 & 0xff) | uVar7 >> (uVar15 & 0xff);
            bVar2 = 1;
        } while (uVar5 != 0x30);
        *(u32 *)&tmp_line = uVar14;
        *(u32 *)((char *)&tmp_line + 4) = uVar3;
    LAB_60056fc8:
        CamOsMemcpy(((*ppDVar10)->Shd).i6d_wdr_tbl0 + ((uVar8 - 1) & 0xfffffffc) + 0xa8,&tmp_line,8);
    } while (uVar8 < 0xb);
    ((*ppDVar10)->Shd).i6d_wdr_tbl0[200] = (u16)(((u32)*(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x2b2) << 0x14) >> 0x14) + (u16)handle->iq_sub.IQ_WDRLOC.data[0x2b4] * 0x1000;
    uVar8 = 0;
    tmp_line = 0;
    pMVar12 = handle->iq_sub.IQ_WDRLOC.data + 0x2b5;
    do
    {
        uVar3 = uVar8 - 0x20;
        uVar14 = 0x20 - uVar8;
        uVar5 = *pMVar12 & 0xf;
        uVar11 = uVar8 & 0xff;
        uVar8 = uVar8 + 4;
        *(u32 *)&tmp_line = (u32)tmp_line | uVar5 << uVar11;
        *(u32 *)((char *)&tmp_line + 4) = *(u32 *)((char *)&tmp_line + 4) | uVar5 << (uVar3 & 0xff) | uVar5 >> (uVar14 & 0xff);
        pMVar12 = pMVar12 + 1;
    } while (uVar8 != 0x20);
    uVar3 = 2;
    uVar11 = 0;
    CamOsMemcpy(handle->MloadShd->Shd.i6d_wdr_tbl0 + 0xc9,&tmp_line,6);
    uVar8 = (u32)*(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x2c0);
    *(u32 *)((char *)&tmp_line + 4) = (uVar8 & 0xfff) >> 8 | (*(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x2c2) & 0xfff) << 4;
    *(u32 *)&tmp_line = (handle->iq_sub.IQ_WDRLOC.data[0x2bd] & 0xf) | (handle->iq_sub.IQ_WDRLOC.data[0x2bf] & 0xf) << 8 | (handle->iq_sub.IQ_WDRLOC.data[0x2be] & 0xf) << 4 | uVar8 << 0x18;
    CamOsMemcpy(handle->MloadShd->Shd.i6d_wdr_tbl0 + 0xcc,&tmp_line,8);
    ppDVar10 = &handle->MloadShd;
    do
    {
        uVar5 = 0;
        tmp_line = 0;
        bVar2 = 0;
        uVar14 = 0;
        uVar8 = 0;
        do
        {
            if (10 < uVar11)
            {
                if (!bVar2)
                    goto LAB_600570d4;
                break;
            }
            iVar13 = uVar3 * 2;
            uVar6 = uVar5 - 0x20;
            uVar15 = 0x20 - uVar5;
            uVar11 = (uVar11 + 1) & 0xffff;
            uVar3 = (uVar3 + 1) & 0xffff;
            uVar7 = *(u16 *)(handle->iq_sub.IQ_WDRLOC.data + iVar13 + 0x2c0) & 0xfff;
            uVar4 = uVar5 & 0xff;
            uVar5 = uVar5 + 0xc;
            uVar14 = uVar7 << uVar4 | uVar14;
            uVar8 = uVar8 | uVar7 << (uVar6 & 0xff) | uVar7 >> (uVar15 & 0xff);
            bVar2 = 1;
        } while (uVar5 != 0x30);
        *(u32 *)&tmp_line = uVar14;
        *(u32 *)((char *)&tmp_line + 4) = uVar8;
    LAB_600570d4:
        CamOsMemcpy(((*ppDVar10)->Shd).i6d_wdr_tbl0 + ((uVar11 - 1) & 0xfffffffc) + 0xd0,&tmp_line,8);
    } while (uVar11 < 0xb);
    ((*ppDVar10)->Shd).i6d_wdr_tbl0[0xf0] = (u16)(((u32)*(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x386) << 0x14) >> 0x14) + (u16)handle->iq_sub.IQ_WDRLOC.data[0x388] * 0x1000;
    uVar8 = 0;
    tmp_line = 0;
    pMVar12 = handle->iq_sub.IQ_WDRLOC.data + 0x389;
    do
    {
        uVar3 = uVar8 - 0x20;
        uVar14 = 0x20 - uVar8;
        uVar5 = *pMVar12 & 0xf;
        uVar11 = uVar8 & 0xff;
        uVar8 = uVar8 + 4;
        *(u32 *)&tmp_line = (u32)tmp_line | uVar5 << uVar11;
        *(u32 *)((char *)&tmp_line + 4) = *(u32 *)((char *)&tmp_line + 4) | uVar5 << (uVar3 & 0xff) | uVar5 >> (uVar14 & 0xff);
        pMVar12 = pMVar12 + 1;
    } while (uVar8 != 0x20);
    CamOsMemcpy(handle->MloadShd->Shd.i6d_wdr_tbl0 + 0xf1,&tmp_line,6);
    uVar8 = 0;
    uVar11 = 0;
    uVar3 = 0;
    pMVar12 = handle->iq_sub.IQ_WDRLOC.data + 0x391;
    do
    {
        uVar4 = uVar8 - 0x20;
        uVar14 = 0x20 - uVar8;
        uVar6 = *pMVar12 & 0xf;
        uVar5 = uVar8 & 0xff;
        uVar8 = uVar8 + 4;
        uVar11 = uVar11 | uVar6 << uVar5;
        uVar3 = uVar6 << (uVar4 & 0xff) | uVar6 >> (uVar14 & 0xff) | uVar3;
        pMVar12 = pMVar12 + 1;
    } while (uVar8 != 0x18);
    uVar8 = (u32)*(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x397);
    iVar13 = 0x397;
    *(u32 *)&tmp_line = uVar11 | uVar8 << 0x18;
    *(u32 *)((char *)&tmp_line + 4) = (uVar8 & 0xfff) >> 8 | (*(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x399) & 0xfff) << 4 | uVar3;
    CamOsMemcpy(handle->MloadShd->Shd.i6d_wdr_tbl0 + 0xf4,&tmp_line,8);
    uVar11 = 0;
    uVar8 = 2;
    do
    {
        tmp_line = 0;
        uVar5 = 0;
        bVar2 = 0;
        uVar14 = 0;
        uVar3 = 0;
        do
        {
            if (0x1d < uVar11)
            {
                if (!bVar2)
                    goto LAB_600571f4;
                break;
            }
            uVar6 = uVar5 - 0x20;
            uVar4 = 0x20 - uVar5;
            if (uVar11 == 0xe)
            {
                uVar8 = 0;
                iVar13 = 0x3b7;
            }
            iVar9 = uVar8 * 2;
            uVar11 = (uVar11 + 1) & 0xffff;
            uVar8 = (uVar8 + 1) & 0xffff;
            uVar15 = *(u16 *)(handle->iq_sub.IQ_WDRLOC.data + iVar13 + iVar9) & 0xfff;
            uVar7 = uVar5 & 0xff;
            uVar5 = uVar5 + 0xc;
            uVar14 = uVar15 << uVar7 | uVar14;
            uVar3 = uVar3 | uVar15 << (uVar6 & 0xff) | uVar15 >> (uVar4 & 0xff);
            bVar2 = 1;
        } while (uVar5 != 0x30);
        *(u32 *)&tmp_line = uVar14;
        *(u32 *)((char *)&tmp_line + 4) = uVar3;
    LAB_600571f4:
        CamOsMemcpy(((*ppDVar10)->Shd).i6d_wdr_tbl0 + ((uVar11 - 1) & 0xfffffffc) + 0xf8,&tmp_line,8);
    } while (uVar11 < 0x1e);
    ((*ppDVar10)->Shd).i6d_wdr_tbl0[0x118] = (u16)(((u32)*(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x3d7) << 0x14) >> 0x14) + (u16)handle->iq_sub.IQ_WDRLOC.data[0x3d9] * 0x1000;
    uVar8 = 0;
    tmp_line = 0;
    pMVar12 = handle->iq_sub.IQ_WDRLOC.data + 0x3da;
    do
    {
        uVar3 = uVar8 - 0x20;
        uVar14 = 0x20 - uVar8;
        uVar5 = *pMVar12 & 0xf;
        uVar11 = uVar8 & 0xff;
        uVar8 = uVar8 + 4;
        *(u32 *)&tmp_line = (u32)tmp_line | uVar5 << uVar11;
        *(u32 *)((char *)&tmp_line + 4) = *(u32 *)((char *)&tmp_line + 4) | uVar5 << (uVar3 & 0xff) | uVar5 >> (uVar14 & 0xff);
        pMVar12 = pMVar12 + 1;
    } while (uVar8 != 0x1c);
    uVar11 = 0;
    iVar13 = 0x3e1;
    CamOsMemcpy(handle->MloadShd->Shd.i6d_wdr_tbl0 + 0x119,&tmp_line,6);
    handle->MloadShd->Shd.i6d_wdr_tbl0[0x11c] = 0;
    uVar8 = (u32)*(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x3e1);
    *(u32 *)&tmp_line = uVar8 << 0x18;
    *(u32 *)((char *)&tmp_line + 4) = (uVar8 & 0xfff) >> 8 | (*(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x3e3) & 0xfff) << 4;
    uVar8 = 2;
    CamOsMemcpy(handle->MloadShd->Shd.i6d_wdr_tbl0 + 0x11c,&tmp_line,8);
    do
    {
        tmp_line = 0;
        uVar5 = 0;
        bVar2 = 0;
        uVar14 = 0;
        uVar3 = 0;
        do
        {
            if (0xf < uVar11)
            {
                if (!bVar2)
                    goto LAB_600572de;
                break;
            }
            uVar6 = uVar5 - 0x20;
            uVar4 = 0x20 - uVar5;
            if (uVar11 == 7)
            {
                uVar8 = 0;
                iVar13 = 0x3f3;
            }
            iVar9 = uVar8 * 2;
            uVar11 = (uVar11 + 1) & 0xffff;
            uVar8 = (uVar8 + 1) & 0xffff;
            uVar15 = *(u16 *)(handle->iq_sub.IQ_WDRLOC.data + iVar13 + iVar9) & 0xfff;
            uVar7 = uVar5 & 0xff;
            uVar5 = uVar5 + 0xc;
            uVar14 = uVar15 << uVar7 | uVar14;
            uVar3 = uVar3 | uVar15 << (uVar6 & 0xff) | uVar15 >> (uVar4 & 0xff);
            bVar2 = 1;
        } while (uVar5 != 0x30);
        *(u32 *)&tmp_line = uVar14;
        *(u32 *)((char *)&tmp_line + 4) = uVar3;
    LAB_600572de:
        CamOsMemcpy(((*ppDVar10)->Shd).i6d_wdr_tbl0 + ((uVar11 - 1) & 0xfffffffc) + 0x120,&tmp_line,8);
    } while (uVar11 < 0x10);
    ((*ppDVar10)->Shd).i6d_wdr_tbl0[400] = (u16)(((u32)*(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x2da) << 0x14) >> 0x14) + (u16)handle->iq_sub.IQ_WDRLOC.data[0x2dc] * 0x1000;
    uVar8 = 0;
    tmp_line = 0;
    pMVar12 = handle->iq_sub.IQ_WDRLOC.data + 0x2dd;
    do
    {
        uVar3 = uVar8 - 0x20;
        uVar14 = 0x20 - uVar8;
        uVar5 = *pMVar12 & 0xf;
        uVar11 = uVar8 & 0xff;
        uVar8 = uVar8 + 4;
        *(u32 *)&tmp_line = (u32)tmp_line | uVar5 << uVar11;
        *(u32 *)((char *)&tmp_line + 4) = *(u32 *)((char *)&tmp_line + 4) | uVar5 << (uVar3 & 0xff) | uVar5 >> (uVar14 & 0xff);
        pMVar12 = pMVar12 + 1;
    } while (uVar8 != 0x20);
    uVar11 = 2;
    CamOsMemcpy(handle->MloadShd->Shd.i6d_wdr_tbl0 + 0x191,&tmp_line,6);
    uVar3 = (u32)*(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x2e8);
    uVar8 = 0;
    *(u32 *)&tmp_line = (handle->iq_sub.IQ_WDRLOC.data[0x2e5] & 0xf) | (handle->iq_sub.IQ_WDRLOC.data[0x2e7] & 0xf) << 8 | (handle->iq_sub.IQ_WDRLOC.data[0x2e6] & 0xf) << 4 | uVar3 << 0x18;
    *(u32 *)((char *)&tmp_line + 4) = (uVar3 & 0xfff) >> 8 | (*(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x2ea) & 0xfff) << 4;
    CamOsMemcpy(handle->MloadShd->Shd.i6d_wdr_tbl0 + 0x194,&tmp_line,8);
    do
    {
        uVar5 = 0;
        tmp_line = 0;
        bVar2 = 0;
        uVar14 = 0;
        uVar3 = 0;
        do
        {
            if (10 < uVar8)
            {
                if (!bVar2)
                    goto LAB_600573de;
                break;
            }
            iVar13 = uVar11 * 2;
            uVar6 = uVar5 - 0x20;
            uVar15 = 0x20 - uVar5;
            uVar8 = (uVar8 + 1) & 0xffff;
            uVar11 = (uVar11 + 1) & 0xffff;
            uVar7 = *(u16 *)(handle->iq_sub.IQ_WDRLOC.data + iVar13 + 0x2e8) & 0xfff;
            uVar4 = uVar5 & 0xff;
            uVar5 = uVar5 + 0xc;
            uVar14 = uVar7 << uVar4 | uVar14;
            uVar3 = uVar3 | uVar7 << (uVar6 & 0xff) | uVar7 >> (uVar15 & 0xff);
            bVar2 = 1;
        } while (uVar5 != 0x30);
        *(u32 *)&tmp_line = uVar14;
        *(u32 *)((char *)&tmp_line + 4) = uVar3;
    LAB_600573de:
        CamOsMemcpy(((*ppDVar10)->Shd).i6d_wdr_tbl0 + ((uVar8 - 1) & 0xfffffffc) + 0x198,&tmp_line,8);
        if (10 < uVar8)
        {
            iVar13 = 0;
            do
            {
                iVar9 = iVar13 + 1;
                ((*ppDVar10)->Shd).i6d_wdr_tbl1[iVar13] = ((*ppDVar10)->Shd).i6d_wdr_tbl1[iVar13 + 0x2c];
                iVar13 = iVar9;
            } while (iVar9 != 0x2c);
            if (handle->IqInput->nMode == IQ_MODE_HDR)
            {
                uVar8 = 0;
                iVar13 = 0;
                do
                {
                    uVar11 = uVar8 + 1;
                    if ((uVar11 & 3) == 0)
                    {
                        ((*ppDVar10)->Shd).i6d_wdr_tbl1[uVar8 + 0x2c] = 0;
                        iVar9 = iVar13;
                    }
                    else
                    {
                        iVar9 = iVar13 + 1;
                        ((*ppDVar10)->Shd).i6d_wdr_tbl1[uVar8 + 0x2c] = (handle->iq_sub.IQ_WDRLOC.data[iVar13 * 4 + 0x1fa] & 0xf) + (u16)handle->iq_sub.IQ_WDRLOC.data[iVar13 * 4 + 0x1fd] * 0x1000 + (handle->iq_sub.IQ_WDRLOC.data[iVar13 * 4 + 0x1fb] & 0xf) * 0x10 + (handle->iq_sub.IQ_WDRLOC.data[iVar13 * 4 + 0x1fc] & 0xf) * 0x100;
                    }
                    uVar8 = uVar11;
                    iVar13 = iVar9;
                } while (uVar11 != 9);
                pMVar12 = handle->iq_sub.IQ_WDRLOC.data + 0x219;
                handle->MloadShd->Shd.i6d_wdr_tbl1[0x35] = ((u16)(u8)(handle->iq_sub.IQ_WDRLOC.data[0x217] << 4) | (handle->iq_sub.IQ_WDRLOC.data[0x218] & 0xf) << 8) + (handle->iq_sub.IQ_WDRLOC.data[0x216] & 0xf);
                handle->MloadShd->Shd.i6d_wdr_tbl1[0x36] = *(short *)(handle->iq_sub.IQ_WDRLOC.data + 0x219) << 4;
                iVar13 = 1;
                do
                {
                    uVar8 = 0;
                    tmp_line = 0;
                    pMVar16 = pMVar12;
                    do
                    {
                        pMVar16 = pMVar16 + 2;
                        uVar3 = uVar8 - 0x20;
                        uVar14 = 0x20 - uVar8;
                        uVar5 = *(u16 *)pMVar16 & 0xfff;
                        uVar11 = uVar8 & 0xff;
                        uVar8 = uVar8 + 0xc;
                        *(u32 *)&tmp_line = uVar5 << uVar11 | (u32)tmp_line;
                        *(u32 *)((char *)&tmp_line + 4) = *(u32 *)((char *)&tmp_line + 4) | uVar5 << (uVar3 & 0xff) | uVar5 >> (uVar14 & 0xff);
                    } while (uVar8 != 0x30);
                    iVar9 = iVar13 + 0x37;
                    iVar13 = iVar13 + 4;
                    CamOsMemcpy(((*ppDVar10)->Shd).i6d_wdr_tbl1 + iVar9,&tmp_line,8);
                    pMVar12 = pMVar12 + 8;
                } while (iVar13 != 0x1d);
                uVar8 = (*(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x253) & 0xfff) | (*(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x255) & 0xfff) << 0xc;
                uVar1 = *(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 599);
            }
            else
            {
                uVar8 = 0;
                iVar13 = 0;
                do
                {
                    uVar11 = uVar8 + 1;
                    if ((uVar11 & 3) == 0)
                    {
                        ((*ppDVar10)->Shd).i6d_wdr_tbl1[uVar8 + 0x2c] = 0;
                        iVar9 = iVar13;
                    }
                    else
                    {
                        iVar9 = iVar13 + 1;
                        ((*ppDVar10)->Shd).i6d_wdr_tbl1[uVar8 + 0x2c] = (handle->iq_sub.IQ_WDRLOC.data[iVar13 * 4 + 0x19b] & 0xf) + (u16)handle->iq_sub.IQ_WDRLOC.data[iVar13 * 4 + 0x19e] * 0x1000 + (handle->iq_sub.IQ_WDRLOC.data[iVar13 * 4 + 0x19c] & 0xf) * 0x10 + (handle->iq_sub.IQ_WDRLOC.data[iVar13 * 4 + 0x19d] & 0xf) * 0x100;
                    }
                    uVar8 = uVar11;
                    iVar13 = iVar9;
                } while (uVar11 != 9);
                pMVar12 = handle->iq_sub.IQ_WDRLOC.data + 0x1ba;
                iVar13 = 1;
                handle->MloadShd->Shd.i6d_wdr_tbl1[0x35] = ((u16)(u8)(handle->iq_sub.IQ_WDRLOC.data[0x1b8] << 4) | (handle->iq_sub.IQ_WDRLOC.data[0x1b9] & 0xf) << 8) + (handle->iq_sub.IQ_WDRLOC.data[0x1b7] & 0xf);
                handle->MloadShd->Shd.i6d_wdr_tbl1[0x36] = *(short *)(handle->iq_sub.IQ_WDRLOC.data + 0x1ba) << 4;
                do
                {
                    uVar8 = 0;
                    tmp_line = 0;
                    pMVar16 = pMVar12;
                    do
                    {
                        pMVar16 = pMVar16 + 2;
                        uVar3 = uVar8 - 0x20;
                        uVar14 = 0x20 - uVar8;
                        uVar5 = *(u16 *)pMVar16 & 0xfff;
                        uVar11 = uVar8 & 0xff;
                        uVar8 = uVar8 + 0xc;
                        *(u32 *)&tmp_line = uVar5 << uVar11 | (u32)tmp_line;
                        *(u32 *)((char *)&tmp_line + 4) = *(u32 *)((char *)&tmp_line + 4) | uVar5 << (uVar3 & 0xff) | uVar5 >> (uVar14 & 0xff);
                    } while (uVar8 != 0x30);
                    iVar9 = iVar13 + 0x37;
                    iVar13 = iVar13 + 4;
                    CamOsMemcpy(((*ppDVar10)->Shd).i6d_wdr_tbl1 + iVar9,&tmp_line,8);
                    pMVar12 = pMVar12 + 8;
                } while (iVar13 != 0x1d);
                uVar8 = (*(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 500) & 0xfff) | (*(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x1f6) & 0xfff) << 0xc;
                uVar1 = *(u16 *)(handle->iq_sub.IQ_WDRLOC.data + 0x1f8);
            }
            *(u32 *)&tmp_line = uVar8 | (u32)uVar1 << 0x18;
            *(u32 *)((char *)&tmp_line + 4) = (uVar1 & 0xfff) >> 8;
            CamOsMemcpy(((*ppDVar10)->Shd).i6d_wdr_tbl1 + 0x54,&tmp_line,8);
            uVar11 = 1;
            uVar8 = 0;
            do
            {
                if ((uVar11 & 3) == 0)
                {
                    ((*ppDVar10)->Shd).i6d_wdr_tbl2[uVar11 - 1] = 0;
                }
                else
                {
                    iVar13 = uVar8 * 2;
                    uVar8 = (uVar8 + 1) & 0xff;
                    ((*ppDVar10)->Shd).i6d_wdr_tbl2[uVar11 - 1] = *(u16 *)(handle->iq_sub.IQ_WDRLOC.data + iVar13 + 0x302);
                }
                uVar11 = uVar11 + 1;
            } while (uVar11 != 0x2d);
            uVar11 = 1;
            uVar8 = 0;
            do
            {
                if ((uVar11 & 3) == 0)
                {
                    ((*ppDVar10)->Shd).i6d_wdr_tbl2[uVar11 + 0x2b] = 0;
                }
                else
                {
                    iVar13 = uVar8 * 2;
                    uVar8 = (uVar8 + 1) & 0xff;
                    ((*ppDVar10)->Shd).i6d_wdr_tbl2[uVar11 + 0x2b] = *(u16 *)(handle->iq_sub.IQ_WDRLOC.data + iVar13 + 0x344);
                }
                uVar11 = uVar11 + 1;
            } while (uVar11 != 0x2d);
            handle->MloadShd->dirty[5] = 1;
            handle->MloadShd->dirty[6] = 1;
            handle->MloadShd->dirty[7] = 1;
            return 0;
        }
    } while ( 1 );
}

int IspMLoadSetPFC(iq_handle_t *handle)
{
    int iVar1;
    u32 uVar2;
    MI_BOOL bVar3;
    u32 uVar4;
    u32 uVar5;
    u32 uVar6;
    u32 uVar7;
    u32 uVar8;
    u32 uVar9;
    DrvMloadShd_t **ppDVar10;
    int iVar11;
    u32 uVar12;
    MS_U8 *pMVar13;
    u32 uVar14;
    MS_U64 tmp_line;

    handle->MloadShd->Shd.i6d_wdr_tbl0[0x140] = (u16)(((u32)*(u16 *)(handle->iq_sub.IQ_PFC.data + 0x13) << 0x14) >> 0x14) + (u16)handle->iq_sub.IQ_PFC.data[0x15] * 0x1000;
    uVar8 = 0;
    tmp_line = 0;
    pMVar13 = handle->iq_sub.IQ_PFC.data + 0x16;
    do
    {
        uVar4 = uVar8 - 0x20;
        uVar12 = 0x20 - uVar8;
        uVar6 = *pMVar13 & 0xf;
        uVar9 = uVar8 & 0xff;
        uVar8 = uVar8 + 4;
        *(u32 *)&tmp_line = (u32)tmp_line | uVar6 << uVar9;
        *(u32 *)((char *)&tmp_line + 4) = *(u32 *)((char *)&tmp_line + 4) | uVar6 << (uVar4 & 0xff) | uVar6 >> (uVar12 & 0xff);
        pMVar13 = pMVar13 + 1;
    } while (uVar8 != 0x20);
    ppDVar10 = &handle->MloadShd;
    uVar9 = 0;
    CamOsMemcpy(handle->MloadShd->Shd.i6d_wdr_tbl0 + 0x141,&tmp_line,6);
    uVar8 = (u32)*(u16 *)(handle->iq_sub.IQ_PFC.data + 0x22);
    iVar11 = 0x22;
    *(u32 *)((char *)&tmp_line + 4) = (uVar8 & 0xfff) >> 8 | (*(u16 *)(handle->iq_sub.IQ_PFC.data + 0x24) & 0xfff) << 4;
    *(u32 *)&tmp_line = (handle->iq_sub.IQ_PFC.data[0x1f] & 0xf) << 4 | (handle->iq_sub.IQ_PFC.data[0x20] & 0xf) << 8 | (handle->iq_sub.IQ_PFC.data[0x1e] & 0xf) | (handle->iq_sub.IQ_PFC.data[0x21] & 0xf) << 0xc | uVar8 << 0x18;
    uVar8 = 2;
    CamOsMemcpy(handle->MloadShd->Shd.i6d_wdr_tbl0 + 0x144,&tmp_line,8);
    do
    {
        tmp_line = 0;
        uVar6 = 0;
        bVar3 = 0;
        uVar12 = 0;
        uVar4 = 0;
        do
        {
            if (0x19 < uVar9)
            {
                if (!bVar3)
                    goto LAB_60058316;
                break;
            }
            uVar14 = uVar6 - 0x20;
            uVar5 = 0x20 - uVar6;
            if (uVar9 == 0xc)
            {
                uVar8 = 0;
                iVar11 = 0x3e;
            }
            iVar1 = uVar8 * 2;
            uVar9 = (uVar9 + 1) & 0xffff;
            uVar8 = (uVar8 + 1) & 0xffff;
            uVar7 = *(u16 *)(handle->iq_sub.IQ_PFC.data + iVar11 + iVar1) & 0xfff;
            uVar2 = uVar6 & 0xff;
            uVar6 = uVar6 + 0xc;
            uVar12 = uVar7 << uVar2 | uVar12;
            uVar4 = uVar4 | uVar7 << (uVar14 & 0xff) | uVar7 >> (uVar5 & 0xff);
            bVar3 = 1;
        } while (uVar6 != 0x30);
        *(u32 *)&tmp_line = uVar12;
        *(u32 *)((char *)&tmp_line + 4) = uVar4;
    LAB_60058316:
        CamOsMemcpy(((*ppDVar10)->Shd).i6d_wdr_tbl0 + ((uVar9 - 1) & 0xfffffffc) + 0x148,&tmp_line,8);
    } while (uVar9 < 0x1a);
    ((*ppDVar10)->Shd).i6d_wdr_tbl0[0x168] = (u16)handle->iq_sub.IQ_PFC.data[0x5a] + (u16)handle->iq_sub.IQ_PFC.data[0x5b] * 0x1000;
    uVar8 = 0;
    tmp_line = 0;
    pMVar13 = handle->iq_sub.IQ_PFC.data + 0x5c;
    do
    {
        uVar4 = uVar8 - 0x20;
        uVar12 = 0x20 - uVar8;
        uVar6 = *pMVar13 & 0xf;
        uVar9 = uVar8 & 0xff;
        uVar8 = uVar8 + 4;
        *(u32 *)&tmp_line = (u32)tmp_line | uVar6 << uVar9;
        *(u32 *)((char *)&tmp_line + 4) = *(u32 *)((char *)&tmp_line + 4) | uVar6 << (uVar4 & 0xff) | uVar6 >> (uVar12 & 0xff);
        pMVar13 = pMVar13 + 1;
    } while (uVar8 != 0x20);
    uVar8 = 2;
    CamOsMemcpy(handle->MloadShd->Shd.i6d_wdr_tbl0 + 0x169,&tmp_line,6);
    handle->MloadShd->Shd.i6d_wdr_tbl0[0x16c] = 0;
    uVar9 = (u32)*(u16 *)(handle->iq_sub.IQ_PFC.data + 100);
    uVar4 = 0;
    iVar11 = 100;
    *(u32 *)&tmp_line = uVar9 << 0x18;
    *(u32 *)((char *)&tmp_line + 4) = (uVar9 & 0xfff) >> 8 | (*(u16 *)(handle->iq_sub.IQ_PFC.data + 0x66) & 0xfff) << 4;
    CamOsMemcpy(handle->MloadShd->Shd.i6d_wdr_tbl0 + 0x16c,&tmp_line,8);
    do
    {
        tmp_line = 0;
        uVar6 = 0;
        bVar3 = 0;
        uVar12 = 0;
        uVar9 = 0;
        do
        {
            if (0x11 < uVar4)
            {
                if (!bVar3)
                    goto LAB_600583fc;
                break;
            }
            uVar14 = uVar6 - 0x20;
            uVar5 = 0x20 - uVar6;
            if (uVar4 == 8)
            {
                uVar8 = 0;
                iVar11 = 0x78;
            }
            iVar1 = uVar8 * 2;
            uVar4 = (uVar4 + 1) & 0xffff;
            uVar8 = (uVar8 + 1) & 0xffff;
            uVar7 = *(u16 *)(handle->iq_sub.IQ_PFC.data + iVar11 + iVar1) & 0xfff;
            uVar2 = uVar6 & 0xff;
            uVar6 = uVar6 + 0xc;
            uVar12 = uVar7 << uVar2 | uVar12;
            uVar9 = uVar9 | uVar7 << (uVar14 & 0xff) | uVar7 >> (uVar5 & 0xff);
            bVar3 = 1;
        } while (uVar6 != 0x30);
        *(u32 *)&tmp_line = uVar12;
        *(u32 *)((char *)&tmp_line + 4) = uVar9;
    LAB_600583fc:
        CamOsMemcpy(((*ppDVar10)->Shd).i6d_wdr_tbl0 + ((uVar4 - 1) & 0xfffffffc) + 0x170,&tmp_line,8);
        if (0x11 < uVar4)
        {
            uVar9 = 1;
            uVar8 = 0;
            do
            {
                if ((uVar9 & 3) == 0)
                {
                    ((*ppDVar10)->Shd).i6d_wdr_tbl2[uVar9 + 0x57] = 0;
                }
                else
                {
                    iVar11 = uVar8 + 0x8c;
                    uVar8 = (uVar8 + 1) & 0xff;
                    ((*ppDVar10)->Shd).i6d_wdr_tbl2[uVar9 + 0x57] = (u16)handle->iq_sub.IQ_PFC.data[iVar11];
                }
                uVar9 = uVar9 + 1;
            } while (uVar9 != 0x2b);
            uVar9 = 1;
            uVar8 = 0;
            do
            {
                if ((uVar9 & 3) == 0)
                {
                    ((*ppDVar10)->Shd).i6d_wdr_tbl2[uVar9 + 0x83] = 0;
                }
                else
                {
                    iVar11 = uVar8 + 0xac;
                    uVar8 = (uVar8 + 1) & 0xff;
                    ((*ppDVar10)->Shd).i6d_wdr_tbl2[uVar9 + 0x83] = (u16)handle->iq_sub.IQ_PFC.data[iVar11];
                }
                uVar9 = uVar9 + 1;
            } while (uVar9 != 0x2b);
            handle->MloadShd->dirty[5] = 1;
            handle->MloadShd->dirty[7] = 1;
            return 0;
        }
    } while ( 1 );
}

int IspMLoadSetGAMA_C2A_ISP(iq_handle_t *handle)
{
    MS_U8 *pMVar1;
    int iVar2;
    int iVar3;

    pMVar1 = handle->iq_sub.IQ_HSV.data + 0x1aa;
    iVar2 = 1;
    do
    {
        handle->MloadShd->Shd.i6d_gm12to10[iVar2 + -1] = *(u16 *)(pMVar1 + 2);
        handle->MloadShd->Shd.i6d_gm12to10[iVar2] = *(u16 *)(pMVar1 + 0x202);
        handle->MloadShd->Shd.i6d_gm12to10[iVar2 + 1] = *(u16 *)(pMVar1 + 0x402);
        iVar3 = iVar2 + 4;
        handle->MloadShd->Shd.i6d_gm12to10[iVar2 + 2] = 0;
        pMVar1 = pMVar1 + 2;
        iVar2 = iVar3;
    } while (iVar3 != 0x401);
    handle->MloadShd->dirty[8] = 1;
    return 0;
}

int IspMLoadSetYUVGAMA(iq_handle_t *handle)
{
    MS_U8 *pMVar1;
    MS_U8 *pMVar2;
    DrvMloadShd_t **ppDVar3;
    int iVar4;
    int iVar5;

    pMVar2 = handle->iq_sub.IQ_YUVGAMA.data + 1;
    ppDVar3 = &handle->MloadShd;
    iVar5 = 3;
    do
    {
        pMVar2 = pMVar2 + 2;
        ((*ppDVar3)->Shd).i6d_yuv_gm[iVar5 + -1] = *(u16 *)pMVar2;
        iVar4 = iVar5 + 4;
        ((*ppDVar3)->Shd).i6d_yuv_gm[iVar5] = 0;
        iVar5 = iVar4;
    } while (iVar4 != 0x403);
    pMVar2 = handle->iq_sub.IQ_YUVGAMA.data + 0x201;
    iVar5 = 1;
    do
    {
        pMVar1 = pMVar2 + 2;
        ((*ppDVar3)->Shd).i6d_yuv_gm[iVar5 + -1] = *(u16 *)pMVar1;
        ((*ppDVar3)->Shd).i6d_yuv_gm[iVar5] = *(u16 *)(pMVar2 + 0x102);
        ((*ppDVar3)->Shd).i6d_yuv_gm[iVar5 + 0x1ff] = *(u16 *)pMVar1;
        iVar4 = iVar5 + 4;
        ((*ppDVar3)->Shd).i6d_yuv_gm[iVar5 + 0x200] = *(u16 *)(pMVar2 + 0x102);
        pMVar2 = pMVar1;
        iVar5 = iVar4;
    } while (iVar4 != 0x201);
    (*ppDVar3)->dirty[3] = 1;
    return 0;
}
