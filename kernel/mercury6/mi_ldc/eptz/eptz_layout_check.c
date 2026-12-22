#include <linux/stddef.h>
#include "eis_spliter.h"
#include "eptz.h"
#include "map_protection.h"
#include "mi_st_stitch.h"
#include "region.h"
#include "st_stitch.h"
#define CHECK_SIZE(t, n) typedef char __attribute__((unused)) __CONCAT(sz_, __LINE__)[(sizeof(t) == (n)) ? 1 : -1]
#define CHECK_OFF(t, m, n) typedef char __attribute__((unused)) __CONCAT(of_, __LINE__)[(offsetof(t, m) == (n)) ? 1 : -1]
#define __CONCAT(a, b) __CONCAT2(a, b)
#define __CONCAT2(a, b) a##b
static inline void __layoutcheck(void) {
CHECK_SIZE(mi_eptz_para, 0x16f0);
CHECK_SIZE(world2cam, 0x138);
CHECK_OFF(world2cam, ldc_poly, 0x24);
CHECK_OFF(world2cam, ldc_poly.trdu0.ptmap, 0x98);
CHECK_OFF(world2cam, ldc_poly.trdu1.ptmap, 0xf4);
CHECK_SIZE(ldc_split_tile, 10976);
CHECK_SIZE(file_path_data, 0xc400);
CHECK_OFF(file_path_data, stitch_mapx_path, 0x4800);
CHECK_OFF(file_path_data, stitch_mapy_path, 0x7800);
CHECK_SIZE(eis_split_tile, 68);
CHECK_SIZE(eis_split_node, 76);
CHECK_SIZE(region_info, 32);
CHECK_SIZE(region_roi, 32);
CHECK_SIZE(map_region, 24);
CHECK_SIZE(st_stitch_view, 48);
CHECK_OFF(st_stitch_region, base_width, 0x24);
CHECK_OFF(st_stitch_region, stitch_map_width, 0x3c);
CHECK_OFF(st_stitch_region, overlap, 0x54);
CHECK_OFF(st_stitch_region, view, 0x264);
CHECK_OFF(st_stitch_out, bin_size, 0x60);
CHECK_OFF(st_stitch_out, layout, 0xbc);
CHECK_OFF(st_stitch_layout, total_width, 0x178);
CHECK_OFF(st_stitch_layout, blend_mode, 0x180);
CHECK_OFF(st_stitch_layout, level_num, 0x184);
CHECK_OFF(st_stitch_layout, mask, 0x188);
CHECK_SIZE(st_stitch_mask, 0xa88);
CHECK_SIZE(st_stitch_rect, 48);
CHECK_SIZE(st_stitch_autocrop, 64);
}
