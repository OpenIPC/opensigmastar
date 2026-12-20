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
CHECK_SIZE(eptz_data, 0x1a80);
CHECK_OFF(eptz_data, calib_img, 0x16f0);
CHECK_OFF(eptz_data, src_img, 0x1708);
CHECK_OFF(eptz_data, dst_img, 0x1724);
CHECK_OFF(eptz_data, out_table, 0x1740);
CHECK_OFF(eptz_data, crop_table, 0x175c);
CHECK_OFF(eptz_data, out_tile, 0x1778);
CHECK_OFF(eptz_data, project_mode, 0x179c);
CHECK_OFF(eptz_data, world2cam_data, 0x17a0);
CHECK_OFF(eptz_data, ldc_splitData, 0x18d8);
CHECK_OFF(eptz_data, error_state, 0x1968);
CHECK_OFF(eptz_data, pfile_path, 0x196c);
CHECK_OFF(eptz_data, mapx_Q15, 0x1970);
CHECK_OFF(eptz_data, map_yx, 0x1978);
CHECK_OFF(eptz_data, stitch_mapx_Q15, 0x197c);
CHECK_OFF(eptz_data, stitch_mapy_Q15, 0x19d8);
CHECK_OFF(eptz_data, f_stitch_map_x_Q15, 0x1a34);
CHECK_OFF(eptz_data, mapx_float, 0x1a3c);
CHECK_OFF(eptz_data, mapx_float_2, 0x1a44);
CHECK_OFF(eptz_data, rsc_dst_mapx, 0x1a4c);
CHECK_OFF(eptz_data, rsc_posmap_x, 0x1a54);
CHECK_OFF(eptz_data, bin_status, 0x1a5c);
CHECK_OFF(eptz_data, pstitch_region, 0x1a60);
CHECK_OFF(eptz_data, peis_split, 0x1a64);
CHECK_OFF(eptz_data, crop_posmap_x_Q15, 0x1a68);
CHECK_OFF(eptz_data, crop_mapx_Q15, 0x1a70);
CHECK_OFF(eptz_data, ptime_log, 0x1a78);
CHECK_SIZE(world2cam, 0x138);
CHECK_OFF(world2cam, ldc_poly, 0x24);
CHECK_OFF(world2cam, ldc_poly.trdu0.ptmap, 0x98);
CHECK_OFF(world2cam, ldc_poly.trdu1.ptmap, 0xf4);
CHECK_SIZE(ldc_split_handle, 0x90);
CHECK_OFF(ldc_split_handle, tile_num, 0x84);
CHECK_OFF(ldc_split_handle, ptile, 0x88);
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
