#ifndef _FILE_H_
#define _FILE_H_

#include "mi_eptz_linux.h"

#define FILE_STITCH_MAX 12

struct _file_path_data
{
    char out_folder_path[512];
    char in_folder_path[512];
    char src_img_path[1024];
    char stitch_src_img_path[FILE_STITCH_MAX][1024];
    char dst_img_path[1024];
    char ldc_bin_path[1024];
    char mapx_path[1024];
    char mapy_path[1024];
    char stitch_mapx_path[FILE_STITCH_MAX][1024];
    char stitch_mapy_path[FILE_STITCH_MAX][1024];
    char tpoly_path[1024];
    char trdu0to180_path[1024];
    char trdu180to220_path[1024];
    char tpoly_new_path[1024];
    char atan_path[1024];
    char sine_path[1024];
    char matrix_path[1024];
};

typedef struct _file_path_data file_path_data;

void file_path_init(file_path_data *aptpath, mi_eptz_para *apteptz_para);

void file_stitch_init(file_path_data *aptpath, mi_eptz_para *apteptz_para, int *apstitch_num);

#endif
