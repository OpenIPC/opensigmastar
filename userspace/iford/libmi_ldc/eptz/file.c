#include <stdio.h>
#include "file.h"

void file_path_init(file_path_data *aptpath, mi_eptz_para *apteptz_para)
{
    file_path_data *path = aptpath;
    mi_eptz_para *ptz_para = apteptz_para;

    sprintf(path->in_folder_path, "%s", ptz_para->tconfig_para.path_name[0]);
    sprintf(path->out_folder_path, "%s", ptz_para->tconfig_para.path_name[1]);
    sprintf(path->ldc_bin_path, "%s", ptz_para->tconfig_para.path_name[2]);
    sprintf(path->src_img_path, "%s/%s", path->in_folder_path, ptz_para->tconfig_para.path_name[3]);
    sprintf(path->dst_img_path, "%s/out.jpg", path->out_folder_path);
    if (ptz_para->tconfig_para.ldc_mode == LDC_MODE_MAP2BIN)
    {
        sprintf(path->mapx_path, "%s/%s", path->in_folder_path, ptz_para->tconfig_para.path_name[5]);
        sprintf(path->mapy_path, "%s/%s", path->in_folder_path, ptz_para->tconfig_para.path_name[6]);
    }
    else
    {
        sprintf(path->mapx_path, "%s/mapx.bin", path->out_folder_path);
        sprintf(path->mapy_path, "%s/mapy.bin", path->out_folder_path);
    }
    sprintf(path->tpoly_path, "%s/Cali_LDCpoly.bin", path->in_folder_path);
    sprintf(path->trdu0to180_path, "%s/trdu0to180.bin", path->in_folder_path);
    sprintf(path->trdu180to220_path, "%s/trdu180to220.bin", path->in_folder_path);
    sprintf(path->tpoly_new_path, "%s/CalibPoly_new.bin", path->in_folder_path);
    sprintf(path->matrix_path, "%s/matrix_3x3.txt", path->in_folder_path);
}

void file_stitch_init(file_path_data *aptpath, mi_eptz_para *apteptz_para, int *apstitch_num)
{
    int i = 0;
    int v12 = 0;
    int v16 = 0;
    int *stitch_num = apstitch_num;
    mi_eptz_para *ptz_para = apteptz_para;
    char *path_name = ptz_para->tconfig_para.path_name[9];

    v16 = *stitch_num + 1;
    i = 0;
    v12 = 0;
    sprintf(aptpath->stitch_src_img_path[i], "%s/stereo_%d/in/Cap_video_%d.jpg", path_name, i, v12);
    i = 0;
    v12 = 1;
    while (i < *stitch_num)
    {
        sprintf(aptpath->stitch_src_img_path[i + 1], "%s/stereo_%d/in/Cap_video_%d.jpg", path_name, i, v12);
        i++;
    }
    for (i = 0; i < v16; i++)
    {
        sprintf(aptpath->stitch_mapx_path[i], "%s/common_rectified_cy_mapx_%d.bin", path_name, i);
        sprintf(aptpath->stitch_mapy_path[i], "%s/common_rectified_cy_mapy_%d.bin", path_name, i);
    }
}
