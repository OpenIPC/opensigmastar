#ifndef _FILE_H_
#define _FILE_H_

#include "mi_eptz.h"

struct _file_path_data
{
    char out_folder_path[512];
    char in_folder_path[512];
    char src_img_path[1024];
    char src_img_path_2[1024];
    char src_img_path_3[1024];
    char src_img_path_4[1024];
    char dst_img_path[1024];
    char ldc_bin_path[1024];
    char mapx_path[1024];
    char mapy_path[1024];
    char mapx_2_path[1024];
    char mapy_2_path[1024];
    char tpoly_path[1024];
    char trdu0to180_path[1024];
    char trdu180to220_path[1024];
    char atan_path[1024];
    char sine_path[1024];
};

typedef struct _file_path_data file_path_data;

void file_path_init(file_path_data *aptpath, void *apteptz_para);

#endif
