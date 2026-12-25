#include <stdio.h>
#include <stdlib.h>
#include "mi_eptz.h"

int main(int argc, char **argv)
{
    int i;
    unsigned char *pWorkingBuffer;
    int working_buf_len;
    int table_gen_num;
    int table_step;
    int bin_size = 0;
    mi_eptz_para teptz_para;
    LDC_BIN_HANDLE tldc_bin;
    mi_eptz_config_param tconfig_para;
    mi_eptz_err err_state;
    EPTZ_DEV_HANDLE eptz_handle;
    ldc_bin_info ldc_bin_result;

    err_state = mi_eptz_config_parse(argv[1], &tconfig_para);
    if (err_state != MI_EPTZ_ERR_NONE)
    {
        printf("config file read error: %d\n", err_state);
        return err_state;
    }
    working_buf_len = mi_eptz_get_buffer_info(&tconfig_para);
    pWorkingBuffer = (unsigned char *)malloc(working_buf_len);
    if (pWorkingBuffer == NULL)
    {
        printf("buffer allocate error\n");
        return MI_EPTZ_ERR_MEM_ALLOCATE_FAIL;
    }
    teptz_para.ptconfig_para = &tconfig_para;
    eptz_handle = mi_eptz_runtime_init(pWorkingBuffer, working_buf_len, &teptz_para);
    if (eptz_handle == NULL)
    {
        printf("EPTZ init error\n");
        return MI_EPTZ_ERR_NOT_INIT;
    }
    switch (tconfig_para.ldc_mode)
    {
        case LDC_MODE_4R_CM:
            teptz_para.view_index = 0;
            teptz_para.pan = 0;
            teptz_para.tilt = -50;
            teptz_para.zoom = 150;
            teptz_para.out_rot = 0;
            table_gen_num = 360;
            table_step = 8;
            for (i = 0; i < table_gen_num; i += table_step)
            {
                teptz_para.rotate = i;
                printf("Rotate = %d\n", teptz_para.rotate);
                err_state = mi_eptz_runtime_map_gen(eptz_handle, &teptz_para, &tldc_bin, &bin_size);
                if (err_state != MI_EPTZ_ERR_NONE)
                {
                    printf("[MODE %d ERR] =  %d !! \n", tconfig_para.ldc_mode, err_state);
                }
                err_state = mi_eptz_buffer_free(tldc_bin);
                if (err_state != MI_EPTZ_ERR_NONE)
                {
                    printf("[MODE %d FREE ERR] =  %d !! \n", tconfig_para.ldc_mode, err_state);
                }
            }
            break;
        case LDC_MODE_4R_WM:
            teptz_para.view_index = 1;
            teptz_para.pan = 0;
            teptz_para.tilt = 50;
            teptz_para.zoom = 150;
            teptz_para.out_rot = 0;
            table_gen_num = 360;
            table_step = 8;
            for (i = 0; i < table_gen_num; i += table_step)
            {
                teptz_para.rotate = i;
                err_state = mi_eptz_runtime_map_gen(eptz_handle, &teptz_para, &tldc_bin, &bin_size);
                if (err_state != MI_EPTZ_ERR_NONE)
                {
                    printf("[MODE %d ERR] =  %d !! \n", tconfig_para.ldc_mode, err_state);
                }
                err_state = mi_eptz_buffer_free(tldc_bin);
                if (err_state != MI_EPTZ_ERR_NONE)
                {
                    printf("[MODE %d FREE ERR] =  %d !! \n", tconfig_para.ldc_mode, err_state);
                }
            }
            break;
        case LDC_MODE_1R:
            teptz_para.view_index = 0;
            teptz_para.pan = 0;
            teptz_para.tilt = 0;
            teptz_para.rotate = 0;
            teptz_para.zoom = 150;
            teptz_para.out_rot = 0;
            err_state = mi_eptz_runtime_map_gen(eptz_handle, &teptz_para, &tldc_bin, &bin_size);
            if (err_state != MI_EPTZ_ERR_NONE)
            {
                printf("[MODE %d ERR] =  %d !! \n", tconfig_para.ldc_mode, err_state);
            }
            err_state = mi_eptz_buffer_free(tldc_bin);
            if (err_state != MI_EPTZ_ERR_NONE)
            {
                printf("[MODE %d FREE ERR] =  %d !! \n", tconfig_para.ldc_mode, err_state);
            }
            break;
        case LDC_MODE_1R_WM:
            teptz_para.view_index = 0;
            teptz_para.pan = 0;
            teptz_para.tilt = 0;
            teptz_para.rotate = 0;
            teptz_para.zoom = 150;
            teptz_para.out_rot = 0;
            err_state = mi_eptz_runtime_map_gen(eptz_handle, &teptz_para, &tldc_bin, &bin_size);
            if (err_state != MI_EPTZ_ERR_NONE)
            {
                printf("[MODE %d ERR] =  %d !! \n", tconfig_para.ldc_mode, err_state);
            }
            err_state = mi_eptz_buffer_free(tldc_bin);
            if (err_state != MI_EPTZ_ERR_NONE)
            {
                printf("[MODE %d FREE ERR] =  %d !! \n", tconfig_para.ldc_mode, err_state);
            }
            break;
        case LDC_MODE_1P_CM:
        case LDC_MODE_2P_CM:
        case LDC_MODE_2P_DM:
            teptz_para.view_index = 0;
            teptz_para.r_inside = 550;
            teptz_para.r_outside = 10;
            teptz_para.theta_start = 0;
            teptz_para.theta_end = 180;
            printf("Theta from %d to %d\n", teptz_para.theta_start, teptz_para.theta_end);
            err_state = mi_donut_runtime_map_gen(eptz_handle, &teptz_para, &tldc_bin, &bin_size);
            if (err_state != MI_EPTZ_ERR_NONE)
            {
                printf("[MODE %d ERR] =  %d !! \n", tconfig_para.ldc_mode, err_state);
            }
            err_state = mi_eptz_buffer_free(tldc_bin);
            if (err_state != MI_EPTZ_ERR_NONE)
            {
                printf("[MODE %d FREE ERR] =  %d !! \n", tconfig_para.ldc_mode, err_state);
            }
            break;
        case LDC_MODE_1P_WM:
            teptz_para.view_index = 0;
            teptz_para.pan = 0;
            teptz_para.tilt = 0;
            teptz_para.zoom_h = 100;
            teptz_para.zoom_v = 100;
            teptz_para.rotate = 0;
            teptz_para.out_rot = 0;
            printf("pan = %d\n", teptz_para.pan);
            printf("tilt = %d\n", teptz_para.tilt);
            printf("zoom_h = %f\n", teptz_para.zoom_h);
            printf("zoom_v = %f\n", teptz_para.zoom_v);
            err_state = mi_erp_runtime_map_gen(eptz_handle, &teptz_para, &tldc_bin, &bin_size);
            if (err_state != MI_EPTZ_ERR_NONE)
            {
                printf("[MODE %d ERR] =  %d !! \n", tconfig_para.ldc_mode, err_state);
            }
            err_state = mi_eptz_buffer_free(tldc_bin);
            if (err_state != MI_EPTZ_ERR_NONE)
            {
                printf("[MODE %d FREE ERR] =  %d !! \n", tconfig_para.ldc_mode, err_state);
            }
            break;
        case LDC_MODE_RSC:
            teptz_para.view_index = 0;
            teptz_para.pan = 0;
            teptz_para.tilt = 0;
            teptz_para.rotate = 0;
            teptz_para.out_rot = 0;
            teptz_para.zoom = 135;
            teptz_para.cx = -0.05f;
            teptz_para.cy = 0;
            err_state = mi_rsc_runtime_map_gen(eptz_handle, &teptz_para, &tldc_bin, &bin_size);
            if (err_state != MI_EPTZ_ERR_NONE)
            {
                printf("[MODE %d ERR] =  %d !! \n", tconfig_para.ldc_mode, err_state);
                return err_state;
            }
            err_state = mi_eptz_buffer_free(tldc_bin);
            if (err_state != MI_EPTZ_ERR_NONE)
            {
                printf("[MODE %d FREE ERR] =  %d !! \n", tconfig_para.ldc_mode, err_state);
            }
            break;
        case LDC_MODE_1O:
            teptz_para.view_index = 0;
            err_state = mi_bypass_runtime_map_gen(eptz_handle, &teptz_para, &tldc_bin, &bin_size);
            if (err_state != MI_EPTZ_ERR_NONE)
            {
                printf("[MODE %d ERR] =  %d !! \n", tconfig_para.ldc_mode, err_state);
                return err_state;
            }
            err_state = mi_eptz_buffer_free(tldc_bin);
            if (err_state != MI_EPTZ_ERR_NONE)
            {
                printf("[MODE %d FREE ERR] =  %d !! \n", tconfig_para.ldc_mode, err_state);
            }
            break;
        case LDC_MODE_CYLINDER:
            teptz_para.view_index = 0;
            teptz_para.pan = 0;
            teptz_para.tilt = 0;
            teptz_para.zoom_h = 80;
            teptz_para.zoom_v = 80;
            teptz_para.fc = 3.0f;
            err_state = mi_cylinder_runtime_map_gen(eptz_handle, &teptz_para, &tldc_bin, &bin_size);
            if (err_state != MI_EPTZ_ERR_NONE)
            {
                printf("[MODE %d ERR] =  %d !! \n", tconfig_para.ldc_mode, err_state);
            }
            err_state = mi_eptz_buffer_free(tldc_bin);
            if (err_state != MI_EPTZ_ERR_NONE)
            {
                printf("[MODE %d FREE ERR] =  %d !! \n", tconfig_para.ldc_mode, err_state);
            }
            break;
        case LDC_MODE_STITCH:
            err_state = mi_stitch_runtime_map_gen(eptz_handle, &ldc_bin_result);
            if (err_state != MI_EPTZ_ERR_NONE)
            {
                printf("[MODE %d ERR] =  %d !! \n", tconfig_para.ldc_mode, err_state);
            }
            for (i = 0; i < 3; i++)
            {
                printf("Bin %d = %d %d %d %d\n", i, ldc_bin_result.region_info[i].x_info, ldc_bin_result.region_info[i].y_info, ldc_bin_result.region_info[i].r_width, ldc_bin_result.region_info[i].r_height);
            }
            printf("Final width = %d and height = %d\n", ldc_bin_result.region_info[2].x_info + ldc_bin_result.region_info[2].r_width, ldc_bin_result.region_info[2].r_height);
            err_state = mi_stitch_buffer_free(ldc_bin_result);
            if (err_state != MI_EPTZ_ERR_NONE)
            {
                printf("[MODE %d FREE ERR] =  %d !! \n", tconfig_para.ldc_mode, err_state);
            }
            break;
        case LDC_MODE_MAP2BIN:
            teptz_para.view_index = 0;
            err_state = mi_map2bin_runtime_map_gen(eptz_handle, &teptz_para, &tldc_bin, &bin_size);
            if (err_state != MI_EPTZ_ERR_NONE)
            {
                printf("[MODE %d ERR] =  %d !! \n", tconfig_para.ldc_mode, err_state);
            }
            err_state = mi_eptz_buffer_free(tldc_bin);
            if (err_state != MI_EPTZ_ERR_NONE)
            {
                printf("[MODE %d FREE ERR] =  %d !! \n", tconfig_para.ldc_mode, err_state);
            }
            break;
        case LDC_MODE_ST_STITCH:
            err_state = mi_st_stitch_runtime_map_gen(eptz_handle, &ldc_bin_result);
            if (err_state != MI_EPTZ_ERR_NONE)
            {
                printf("[MODE %d ERR] =  %d !! \n", tconfig_para.ldc_mode, err_state);
            }
            for (i = 0; i < 3; i++)
            {
                printf("Bin %d = %d %d %d %d\n", i, ldc_bin_result.region_info[i].x_info, ldc_bin_result.region_info[i].y_info, ldc_bin_result.region_info[i].r_width, ldc_bin_result.region_info[i].r_height);
            }
            printf("Final width = %d and height = %d\n", ldc_bin_result.region_info[2].x_info + ldc_bin_result.region_info[2].r_width, ldc_bin_result.region_info[2].r_height);
            err_state = mi_stitch_buffer_free(ldc_bin_result);
            if (err_state != MI_EPTZ_ERR_NONE)
            {
                printf("[MODE %d FREE ERR] =  %d !! \n", tconfig_para.ldc_mode, err_state);
            }
            break;
        default:
            teptz_para.view_index = 0;
            teptz_para.pan = 0;
            teptz_para.tilt = 0;
            teptz_para.rotate = 0;
            teptz_para.zoom = 150;
            teptz_para.out_rot = 0;
            err_state = mi_eptz_runtime_map_gen(eptz_handle, &teptz_para, &tldc_bin, &bin_size);
            if (err_state != MI_EPTZ_ERR_NONE)
            {
                printf("[MODE %d ERR] =  %d !! \n", tconfig_para.ldc_mode, err_state);
            }
            err_state = mi_eptz_buffer_free(tldc_bin);
            if (err_state != MI_EPTZ_ERR_NONE)
            {
                printf("[MODE %d FREE ERR] =  %d !! \n", tconfig_para.ldc_mode, err_state);
            }
            break;
    }
    free(pWorkingBuffer);

    return 0;
}
