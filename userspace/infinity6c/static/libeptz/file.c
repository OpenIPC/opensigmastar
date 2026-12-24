#include <stdio.h>
#include "file.h"

void file_path_init(file_path_data *aptpath, void *apteptz_para)
{
    file_path_data *ptpath = aptpath;
    mi_eptz_config_param *pteptz_para = (mi_eptz_config_param *)apteptz_para;

    sprintf(ptpath->in_folder_path, "%s", pteptz_para->path_name[PATH_IN_FOLDER]);
    sprintf(ptpath->out_folder_path, "%s", pteptz_para->path_name[PATH_OUT_FOLDER]);
    sprintf(ptpath->ldc_bin_path, "%s", pteptz_para->path_name[PATH_LDC_BIN]);
    sprintf(ptpath->src_img_path, "%s/%s", ptpath->in_folder_path, pteptz_para->path_name[PATH_SRC_IMAGE]);
    sprintf(ptpath->src_img_path_2, "%s/%s", ptpath->in_folder_path, pteptz_para->path_name[PATH_SRC_IMAGE_2]);
    sprintf(ptpath->src_img_path_3, "%s/%s", ptpath->in_folder_path, pteptz_para->path_name[PATH_SRC_IMAGE_3]);
    sprintf(ptpath->src_img_path_4, "%s/%s", ptpath->in_folder_path, pteptz_para->path_name[PATH_SRC_IMAGE_4]);
    sprintf(ptpath->dst_img_path, "%s/out.jpg", ptpath->out_folder_path);
    if (pteptz_para->ldc_mode == LDC_MODE_MAP2BIN || pteptz_para->ldc_mode == LDC_MODE_ST_STITCH)
    {
        sprintf(ptpath->mapx_path, "%s/%s", ptpath->in_folder_path, pteptz_para->path_name[PATH_MAP_X]);
        sprintf(ptpath->mapy_path, "%s/%s", ptpath->in_folder_path, pteptz_para->path_name[PATH_MAP_Y]);
        if (pteptz_para->ldc_mode == LDC_MODE_ST_STITCH)
        {
            sprintf(ptpath->mapx_2_path, "%s/%s", ptpath->in_folder_path, pteptz_para->path_name[PATH_MAP_X_2]);
            sprintf(ptpath->mapy_2_path, "%s/%s", ptpath->in_folder_path, pteptz_para->path_name[PATH_MAP_Y_2]);
        }
    }
    else
    {
        sprintf(ptpath->mapx_path, "%s/mapx.bin", ptpath->out_folder_path);
        sprintf(ptpath->mapy_path, "%s/mapy.bin", ptpath->out_folder_path);
    }
    sprintf(ptpath->tpoly_path, "%s/Cali_LDCpoly.bin", ptpath->in_folder_path);
    sprintf(ptpath->trdu0to180_path, "%s/trdu0to180.bin", ptpath->in_folder_path);
    sprintf(ptpath->trdu180to220_path, "%s/trdu180to220.bin", ptpath->in_folder_path);
    sprintf(ptpath->atan_path, "%s/atan2_Q15.bin", ptpath->in_folder_path);
    sprintf(ptpath->sine_path, "%s/sin_Q15.bin", ptpath->in_folder_path);
}
