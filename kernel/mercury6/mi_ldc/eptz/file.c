#include <linux/kernel.h>
#include "file.h"

void file_path_init(file_path_data *aptpath, mi_eptz_para *apteptz_para)
{
    mi_eptz_config_param *ptconfig = &apteptz_para->tconfig_para;

    sprintf(aptpath->in_folder_path, "%s", ptconfig->path_name[PATH_IN_FOLDER]);
    sprintf(aptpath->out_folder_path, "%s", ptconfig->path_name[PATH_OUT_FOLDER]);
    sprintf(aptpath->ldc_bin_path, "%s", ptconfig->path_name[PATH_LDC_BIN]);
    sprintf(aptpath->src_img_path, "%s/%s", aptpath->in_folder_path, ptconfig->path_name[PATH_SRC_IMAGE]);
    sprintf(aptpath->dst_img_path, "%s/out.jpg", aptpath->out_folder_path);
    if (ptconfig->ldc_mode == LDC_MODE_MAP2BIN)
    {
        sprintf(aptpath->mapx_path, "%s/%s", aptpath->in_folder_path, ptconfig->path_name[PATH_MAP_X]);
        sprintf(aptpath->mapy_path, "%s/%s", aptpath->in_folder_path, ptconfig->path_name[PATH_MAP_Y]);
    }
    else
    {
        sprintf(aptpath->mapx_path, "%s/mapx.bin", aptpath->out_folder_path);
        sprintf(aptpath->mapy_path, "%s/mapy.bin", aptpath->out_folder_path);
    }
    sprintf(aptpath->tpoly_path, "%s/Cali_LDCpoly.bin", aptpath->in_folder_path);
    sprintf(aptpath->trdu0to180_path, "%s/trdu0to180.bin", aptpath->in_folder_path);
    sprintf(aptpath->trdu180to220_path, "%s/trdu180to220.bin", aptpath->in_folder_path);
    sprintf(aptpath->tpoly_new_path, "%s/CalibPoly_new.bin", aptpath->in_folder_path);
    sprintf(aptpath->matrix_path, "%s/matrix_3x3.txt", aptpath->in_folder_path);
}

void file_stitch_init(file_path_data *aptpath, mi_eptz_para *apteptz_para, int *apstitch_num)
{
    int i;
    int num = *apstitch_num;
    char *stitch_folder = apteptz_para->tconfig_para.path_name[PATH_STITCH_FOLDER];

    sprintf(aptpath->stitch_src_img_path[0], "%s/stereo_%d/in/Cap_video_%d.jpg", stitch_folder, 0, 0);
    for (i = 0; i < *apstitch_num; i++)
        sprintf(aptpath->stitch_src_img_path[i + 1], "%s/stereo_%d/in/Cap_video_%d.jpg", stitch_folder, i, 1);

    for (i = 0; i <= num; i++)
    {
        sprintf(aptpath->stitch_mapx_path[i], "%s/common_rectified_cy_mapx_%d.bin", stitch_folder, i);
        sprintf(aptpath->stitch_mapy_path[i], "%s/common_rectified_cy_mapy_%d.bin", stitch_folder, i);
    }
}
