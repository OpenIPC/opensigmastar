#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "buffer.h"
#include "bypass.h"
#include "check_para.h"
#include "cylinder.h"
#include "debug.h"
#include "donut.h"
#include "doorbell.h"
#include "eptz.h"
#include "equirectangular.h"
#include "ldc_bin.h"
#include "ldc_split.h"
#include "map2bin.h"
#include "map_crop.h"
#include "out_set.h"
#include "perspective.h"
#include "pf_draw.h"
#include "rs_correct.h"
#include "st_stitch.h"
#include "time_log.h"
#include "world2cam.h"

int zoom_lens_buffer_info(mi_eptz_config_param *aptconfig_para)
{
    int i = 0;
    int ret = 0;
    int v16 = 0;
    mi_eptz_chnattr_t *ptchnattr;
    void *calibPolyBinAddr;

    if (aptconfig_para->calib_type == 3)
    {
        ptchnattr = aptconfig_para->ptchnattr;
        calibPolyBinAddr = ptchnattr->pCalibPolyBinAddr;
        v16 = *(int *)calibPolyBinAddr;
        ret += (v16 * 4 + 15) & -16;
        ret += (v16 * 264 + 15) & -16;
    }
    else
    {
        v16 = 1;
    }
    for (i = 0; i < v16; i++)
    {
        ret += 20496;
        ret += 20496;
    }
    return ret;
}

int eptz_get_buffer_info(mi_eptz_config_param *aptconfig_para)
{
    int ret = 0;
    int grid_size = 0;
    int grid_size_h = 0;
    int out_width = 0;
    int out_height = 0;
    int grid_size_sum_ratio = 0;
    int grid_size_h_sum_ratio = 0;
    int grid_size_mask = 0;
    int grid_size_h_mask = 0;
    int grid_size_sum = 0;
    int grid_size_h_sum = 0;
    int map_width = 0;
    int map_height = 0;
    int grid_size_sum2 = 0;
    int grid_size_h_sum2 = 0;
    int grid_size_sum2_ratio = 0;
    int grid_size_h_sum2_ratio = 0;
    int grid_size_sum2_ratio_mul = 0;

    out_width = aptconfig_para->out_width;
    out_height = aptconfig_para->out_height;
    grid_size = aptconfig_para->grid_size;
    grid_size_h = aptconfig_para->grid_size_h;
    grid_size_mask = -grid_size;
    grid_size_h_mask = -grid_size_h;
    grid_size_sum = grid_size + (grid_size_mask & (grid_size + out_width - 1));
    grid_size_h_sum = grid_size_h + (grid_size_h_mask & (grid_size_h + out_height - 1));
    grid_size_sum_ratio = grid_size_sum / grid_size;
    grid_size_h_sum_ratio = grid_size_h_sum / grid_size_h;
    aptconfig_para->out_width_tile = grid_size_sum_ratio;
    aptconfig_para->out_height_tile = grid_size_h_sum_ratio;
    map_width = aptconfig_para->map_width;
    map_height = aptconfig_para->map_height;
    grid_size_sum2 = grid_size + (grid_size_mask & (grid_size + map_width - 1));
    grid_size_sum2_ratio = grid_size_sum2 / grid_size;
    grid_size_h_sum2 = grid_size_h + (grid_size_h_mask & (grid_size_h + map_height - 1));
    grid_size_h_sum2_ratio = grid_size_h_sum2 / grid_size_h;
    aptconfig_para->map_width_tile = grid_size_sum2_ratio;
    aptconfig_para->map_height_tile = grid_size_h_sum2_ratio;
    ret += 7088;
    ret += (grid_size_sum_ratio * grid_size_h_sum_ratio * 4 + 15) & -16;
    ret += (grid_size_sum_ratio * grid_size_h_sum_ratio * 4 + 15) & -16;
    if (aptconfig_para->crop_en)
    {
        ret += (grid_size_sum_ratio * grid_size_h_sum_ratio * 4 + 15) & -16;
        ret += (grid_size_sum_ratio * grid_size_h_sum_ratio * 4 + 15) & -16;
        ret += (grid_size_sum_ratio * grid_size_h_sum_ratio * 4 + 15) & -16;
        ret += (grid_size_sum_ratio * grid_size_h_sum_ratio * 4 + 15) & -16;
    }
    ret += zoom_lens_buffer_info(aptconfig_para);
    ret += (grid_size_h_sum_ratio * 14 + 15) & -16;
    ret += (grid_size_sum_ratio * 8 + 15) & -16;
    ret += 421200;
    ret += 50176;
    if (aptconfig_para->ldc_mode == LDC_MODE_MAP2BIN)
    {
        grid_size_sum2_ratio_mul = (grid_size_sum_ratio * grid_size_h_sum_ratio * 4 + 15) & -16;
    }
    else if (aptconfig_para->ldc_mode == LDC_MODE_RSC && !aptconfig_para->ldc_eis_split)
    {
        grid_size_sum2_ratio_mul = (grid_size_sum2_ratio * grid_size_h_sum2_ratio * 4 + 15) & -16;
    }
    ret += grid_size_sum2_ratio_mul;
    ret += grid_size_sum2_ratio_mul;
    if (aptconfig_para->ldc_mode == LDC_MODE_RSC || aptconfig_para->ldc_mode == LDC_MODE_PERSPECTIVE)
    {
        if (aptconfig_para->ldc_eis_split == 1)
        {
            ret += 136048;
        }
        else
        {
            ret += (grid_size_sum_ratio * grid_size_h_sum_ratio * 4 + 15) & -16;
            ret += (grid_size_sum_ratio * grid_size_h_sum_ratio * 4 + 15) & -16;
        }
        ret += (grid_size_sum_ratio * grid_size_h_sum_ratio * 4 + 15) & -16;
        ret += (grid_size_sum_ratio * grid_size_h_sum_ratio * 4 + 15) & -16;
    }
    return ret;
}

int zoom_lens_buffer_alloc(eptz_data *apteptzData, mi_eptz_config_param *aptconfig_para, buf_handle *aptbuf)
{
    int i = 0;
    int ret = 0;
    LDCpoly *v16;
    int v20 = 0;
    mi_eptz_chnattr_t *ptchnattr;
    void *calibPolyBinAddr;
    LDCpoly **ppoly;
    void *addr;

    if (aptconfig_para->calib_type == 3)
    {
        ptchnattr = aptconfig_para->ptchnattr;
        calibPolyBinAddr = ptchnattr->pCalibPolyBinAddr;
        v20 = *(int *)calibPolyBinAddr;
        apteptzData->world2cam_data.poly_num = v20;
        ret |= buffer_malloc(aptbuf, v20 * 4, &addr);
        apteptzData->world2cam_data.ppoly = addr;
        ppoly = apteptzData->world2cam_data.ppoly;
        ret |= buffer_malloc(aptbuf, v20 * 264, &addr);
        *ppoly = addr;
        v16 = *ppoly;
        for (i = 0; i < v20; i++)
        {
            v16->ptchnattr = ptchnattr;
            ret |= buffer_malloc(aptbuf, 20482, &addr);
            v16->trdu0.ptmap = addr;
            ret |= buffer_malloc(aptbuf, 20482, &addr);
            v16->trdu1.ptmap = addr;
            v16++;
            ppoly[i + 1] = v16;
        }
    }
    else
    {
        ret |= buffer_malloc(aptbuf, 20482, &addr);
        apteptzData->world2cam_data.ldc_poly.trdu0.ptmap = addr;
        ret |= buffer_malloc(aptbuf, 20482, &addr);
        apteptzData->world2cam_data.ldc_poly.trdu1.ptmap = addr;
    }
    return ret;
}

eptz_data *eptz_get_buffer_ptr(unsigned char *pWorkingBuffer, int working_buf_len, mi_eptz_para *apteptz_para)
{
    eptz_data *data;
    int v8 = 0;
    int out_width_tile = 0;
    int out_height_tile = 0;
    int map_width_tile = 0;
    int map_height_tile = 0;
    int out_height_tile_mul;
    void *addr;
    buf_handle buf_data;
    int out_width_tile_mul = 0;

    out_width_tile = apteptz_para->tconfig_para.out_width_tile;
    out_height_tile = apteptz_para->tconfig_para.out_height_tile;
    map_width_tile = apteptz_para->tconfig_para.map_width_tile;
    map_height_tile = apteptz_para->tconfig_para.map_height_tile;
    buf_data.working_buf = pWorkingBuffer;
    buf_data.working_buf_len = working_buf_len;
    buf_data.malloc_address_now = 0;
    memset(buf_data.working_buf, 0, buf_data.working_buf_len);
    v8 |= buffer_malloc(&buf_data, 7088, &addr);
    data = addr;
    v8 |= buffer_malloc(&buf_data, out_width_tile * out_height_tile * 4, &addr);
    data->mapx_Q15 = addr;
    v8 |= buffer_malloc(&buf_data, out_width_tile * out_height_tile * 4, &addr);
    data->mapy_Q15 = addr;
    if (apteptz_para->tconfig_para.crop_en)
    {
        v8 |= buffer_malloc(&buf_data, out_width_tile * out_height_tile * 4, &addr);
        data->crop_posmap_x_Q15 = addr;
        v8 |= buffer_malloc(&buf_data, out_width_tile * out_height_tile * 4, &addr);
        data->crop_posmap_y_Q15 = addr;
        v8 |= buffer_malloc(&buf_data, out_width_tile * out_height_tile * 4, &addr);
        data->crop_mapx_Q15 = addr;
        v8 |= buffer_malloc(&buf_data, out_width_tile * out_height_tile * 4, &addr);
        data->crop_mapy_Q15 = addr;
    }
    v8 |= zoom_lens_buffer_alloc(data, &apteptz_para->tconfig_para, &buf_data);
    out_height_tile_mul = out_height_tile * 14;
    v8 |= buffer_malloc(&buf_data, out_height_tile_mul, &addr);
    data->ldc_splitData.var.curve.phcurve = addr;
    memset(addr, 0, out_height_tile_mul);
    out_height_tile_mul = out_width_tile * 8;
    v8 |= buffer_malloc(&buf_data, out_height_tile_mul, &addr);
    data->ldc_splitData.var.curve.pvcurve = addr;
    memset(addr, 0, out_height_tile_mul);
    v8 |= buffer_malloc(&buf_data, 421200, &addr);
    data->ldc_splitData.ptile = addr;
    v8 |= buffer_malloc(&buf_data, 50176, &addr);
    data->pfile_path = addr;
    if (apteptz_para->tconfig_para.ldc_mode == LDC_MODE_MAP2BIN)
    {
        out_width_tile_mul = out_width_tile * out_height_tile * 4;
    }
    else if (apteptz_para->tconfig_para.ldc_mode == LDC_MODE_RSC && !apteptz_para->tconfig_para.ldc_eis_split)
    {
        out_width_tile_mul = map_width_tile * map_height_tile * 4;
    }
    v8 |= buffer_malloc(&buf_data, out_width_tile_mul, &addr);
    data->mapx_float = addr;
    v8 |= buffer_malloc(&buf_data, out_width_tile_mul, &addr);
    data->mapy_float = addr;
    if (apteptz_para->tconfig_para.ldc_mode == LDC_MODE_RSC || apteptz_para->tconfig_para.ldc_mode == LDC_MODE_PERSPECTIVE)
    {
        if (apteptz_para->tconfig_para.ldc_eis_split == 1)
        {
            v8 |= buffer_malloc(&buf_data, 136044, &addr);
            data->peis_split = addr;
        }
        else
        {
            v8 |= buffer_malloc(&buf_data, out_width_tile * out_height_tile * 4, &addr);
            data->rsc_posmap_x = addr;
            v8 |= buffer_malloc(&buf_data, out_width_tile * out_height_tile * 4, &addr);
            data->rsc_posmap_y = addr;
        }
        v8 |= buffer_malloc(&buf_data, out_width_tile * out_height_tile * 4, &addr);
        data->rsc_dst_mapx = addr;
        v8 |= buffer_malloc(&buf_data, out_width_tile * out_height_tile * 4, &addr);
        data->rsc_dst_mapy = addr;
    }
    if (v8)
    {
        data->error_state = 521;
    }
    data->error_state = 512;
    return data;
}

pf_handle *eptz_get_pf_buffer_ptr(unsigned char *pWorkingBuffer, int working_buf_len, mi_pf_para *aptpf_para)
{
    pf_handle *handle;
    int i = 0;
    int v20 = 0;
    mi_eptz_para *p_pfmode_para_in;
    mi_eptz_para *p_pfmode_para_out;
    void *addr;
    buf_handle buf_data;

    buf_data.working_buf = pWorkingBuffer;
    buf_data.working_buf_len = working_buf_len;
    buf_data.malloc_address_now = 0;
    memset(buf_data.working_buf, 0, buf_data.working_buf_len);
    v20 |= buffer_malloc(&buf_data, 188, &addr);
    handle = addr;
    handle->error_state = 512;
    v20 |= buffer_malloc(&buf_data, 7088, &addr);
    handle->ptin = addr;
    v20 |= buffer_malloc(&buf_data, 50176, &addr);
    handle->ptin->pfile_path = addr;
    p_pfmode_para_in = aptpf_para->p_pfmode_para_in;
    v20 |= zoom_lens_buffer_alloc(handle->ptin, &p_pfmode_para_in->tconfig_para, &buf_data);
    handle->ptout = NULL;
    if (aptpf_para->p_pfmode_para_out)
    {
        v20 |= buffer_malloc(&buf_data, 7088, &addr);
        handle->ptout = addr;
        v20 |= buffer_malloc(&buf_data, 50176, &addr);
        handle->ptout->pfile_path = addr;
        p_pfmode_para_out = aptpf_para->p_pfmode_para_out;
        v20 |= zoom_lens_buffer_alloc(handle->ptout, &p_pfmode_para_out->tconfig_para, &buf_data);
    }
    for (i = 0; i <= 3; i++)
    {
        if (DEB_MSG_LEVL & 2)
        {
            printf("alloc edgePointNUM_%d:%d\n", i, aptpf_para->pf_buffer.edgePointNum[i]);
        }
        v20 |= buffer_malloc(&buf_data, aptpf_para->pf_buffer.edgePointNum[i] * 4, &addr);
        handle->in_x[i] = addr;
        v20 |= buffer_malloc(&buf_data, aptpf_para->pf_buffer.edgePointNum[i] * 4, &addr);
        handle->in_y[i] = addr;
        v20 |= buffer_malloc(&buf_data, aptpf_para->pf_buffer.edgePointNum[i] * 4, &addr);
        handle->out_x[i] = addr;
        v20 |= buffer_malloc(&buf_data, aptpf_para->pf_buffer.edgePointNum[i] * 4, &addr);
        handle->out_y[i] = addr;
    }
    return handle;
}

int eptz_out_init(eptz_data *apteptzData, mi_eptz_para *apteptz_para)
{
    int ret = MI_EPTZ_ERR_NONE;
    eptz_out_tile *out_tile = &apteptzData->out_tile;
    eptz_image_data *dst_img = &apteptzData->dst_img;
    eptz_image_data *out_table = &apteptzData->out_table;
    eptz_image_data *crop_table = &apteptzData->crop_table;
    unsigned int width = 0;
    unsigned int height = 0;
    int grid_size = 0;
    int grid_size_h = 0;
    int grid_size_mask = 0;
    int grid_size_h_mask = 0;
    mi_LDC_MODE ldc_mode = apteptz_para->tconfig_para.ldc_mode;
    unsigned int grid_size_sum;
    unsigned int grid_size_h_sum;

    grid_size = apteptz_para->tconfig_para.grid_size;
    grid_size_h = apteptz_para->tconfig_para.grid_size_h;
    grid_size_mask = -grid_size;
    grid_size_h_mask = -grid_size_h;
    switch (ldc_mode)
    {
    case LDC_MODE_4R_CM:
        out_set_CM_4R(apteptz_para, &out_tile->out_rot, &out_tile->flip_mode, dst_img, out_table);
        break;
    case LDC_MODE_4R_WM:
        out_set_WM_4R(apteptz_para, &out_tile->out_rot, &out_tile->flip_mode, dst_img, out_table);
        break;
    case LDC_MODE_1R:
        out_set_1R(apteptz_para, &out_tile->out_rot, &out_tile->flip_mode, dst_img, out_table);
        break;
    case LDC_MODE_1R_WM:
        out_set_WM_1R(apteptz_para, &out_tile->out_rot, &out_tile->flip_mode, dst_img, out_table);
        break;
    default:
        return MI_EPTZ_ERR_NOT_INIT_OUT;
    }
    width = out_table->ulwidth;
    height = out_table->ulheight;
    out_tile->tile_size = grid_size;
    out_tile->tile_size_h = grid_size_h;
    grid_size_sum = grid_size + (grid_size_mask & (grid_size + width - 1));
    grid_size_h_sum = grid_size_h + (grid_size_h_mask & (grid_size_h + height - 1));
    out_tile->out_width_tile = grid_size_sum / grid_size;
    out_tile->out_height_tile = grid_size_h_sum / grid_size_h;
    out_tile->out_width_tile_stride = (out_tile->out_width_tile + 1 >> 1) * 4;
    crop_table->ulx_start = 0;
    crop_table->uly_start = 0;
    crop_table->ulwidth = apteptz_para->tconfig_para.map_width;
    crop_table->ulheight = apteptz_para->tconfig_para.map_height;
    return ret;
}

int pf_mode_init(mi_pf_para *aptpf_para, mi_pf_buffer *aptpf_buffer)
{
    int i;
    mi_pf_buffer *pf_buffer;
    int *pf_inputPointY;
    int (*v20)[2];
    int (*v24)[2];
    int *v28;
    int v32;
    int v36;
    unsigned int v40;
    unsigned int v44;
    int len_x[4] = {0};
    int len_y[4] = {0};
    int num_x[4] = {0};
    int num_y[4] = {0};

    pf_buffer = aptpf_buffer;
    pf_inputPointY = aptpf_buffer->pf_inputPointY;
    v20 = aptpf_buffer->edgeCornerX;
    v24 = aptpf_buffer->edgeCornerY;
    v28 = aptpf_buffer->edgePointNum;
    v32 = aptpf_para->p_pfmode_para_in->tconfig_para.out_width;
    v36 = aptpf_para->p_pfmode_para_in->tconfig_para.out_height;
    v40 = aptpf_para->p_pfmode_para_in->tconfig_para.grid_size;
    v44 = aptpf_para->p_pfmode_para_in->tconfig_para.grid_size_h;
    for (i = 0; i <= 3; i++)
    {
        pf_buffer->pf_inputPointX[i] = v32 - 1 < pf_buffer->pf_inputPointX[i] ? v32 - 1 : pf_buffer->pf_inputPointX[i];
        pf_inputPointY[i] = v36 - 1 < pf_inputPointY[i] ? v36 - 1 : pf_inputPointY[i];
    }
    (*v20)[0] = pf_buffer->pf_inputPointX[0];
    (*v24)[0] = *pf_inputPointY;
    (*v20)[1] = pf_buffer->pf_inputPointX[1];
    (*v24)[1] = pf_inputPointY[1];
    v20[1][0] = pf_buffer->pf_inputPointX[0];
    v24[1][0] = *pf_inputPointY;
    v20[1][1] = pf_buffer->pf_inputPointX[2];
    v24[1][1] = pf_inputPointY[2];
    v20[2][0] = pf_buffer->pf_inputPointX[1];
    v24[2][0] = pf_inputPointY[1];
    v20[2][1] = pf_buffer->pf_inputPointX[3];
    v24[2][1] = pf_inputPointY[3];
    v20[3][0] = pf_buffer->pf_inputPointX[2];
    v24[3][0] = pf_inputPointY[2];
    v20[3][1] = pf_buffer->pf_inputPointX[3];
    v24[3][1] = pf_inputPointY[3];
    for (i = 0; i <= 3; i++)
    {
        len_x[i] = abs(v20[i][1] - v20[i][0]) + 1;
        len_y[i] = abs(v24[i][1] - v24[i][0]) + 1;
        num_x[i] = len_x[i] / v40 + 1;
        num_y[i] = len_y[i] / v44 + 1;
        v28[i] = num_y[i] >= num_x[i] ? num_y[i] : num_x[i];
    }
    return 0;
}

int eptz_dst_init(eptz_data *apteptzData, mi_eptz_para *apteptz_para)
{
    mi_LDC_MODE ldc_mode = apteptz_para->tconfig_para.ldc_mode;
    int ret = MI_EPTZ_ERR_NONE;

    switch (ldc_mode)
    {
    case LDC_MODE_4R_CM:
    case LDC_MODE_4R_WM:
    case LDC_MODE_1R:
    case LDC_MODE_1R_WM:
        ret = eptz_out_init(apteptzData, apteptz_para);
        break;
    case LDC_MODE_2P_CM:
    case LDC_MODE_1P_CM:
    case LDC_MODE_2P_DM:
    case LDC_MODE_1P_DM:
        ret = donut_out_init(apteptzData, apteptz_para);
        break;
    case LDC_MODE_1P_WM:
        ret = erp_out_init(apteptzData, apteptz_para);
        break;
    case LDC_MODE_RSC:
        ret = RSC_out_init(apteptzData, apteptz_para);
        break;
    case LDC_MODE_1O:
        ret = bypass_out_init(apteptzData, apteptz_para);
        break;
    case LDC_MODE_CYLINDER:
        ret = cylinder_out_init(apteptzData, apteptz_para);
        break;
    case LDC_MODE_MAP2BIN:
        ret = map2bin_out_init(apteptzData, apteptz_para);
        break;
    case LDC_MODE_ST_STITCH:
        ret = st_stitch_out_init(apteptzData, apteptz_para);
        break;
    case LDC_MODE_PERSPECTIVE:
        ret = perspective_out_init(apteptzData, apteptz_para);
        break;
    case LDC_MODE_DOORBELL:
        ret = doorbell_out_init(apteptzData, apteptz_para);
        break;
    default:
        ret = eptz_out_init(apteptzData, apteptz_para);
    }
    return ret;
}

int eptz_lib_parameter_set(eptz_data *apteptzData, mi_eptz_para *aptmi_erp_para)
{
    int ret = MI_EPTZ_ERR_NONE;
    mi_eptz_para *erp_para = aptmi_erp_para;
    mi_LDC_MODE ldc_mode;

    if (!erp_para->deb_state)
    {
        DEB_MSG_LEVL = 1;
    }
    else
    {
        DEB_MSG_LEVL = erp_para->deb_state;
    }
    if (apteptzData->bin_status == BIN_DONE)
    {
        apteptzData->bin_status = BIN_READY;
        ldc_mode = apteptzData->para.tconfig_para.ldc_mode;
        switch (ldc_mode)
        {
        case LDC_MODE_4R_CM:
        case LDC_MODE_4R_WM:
        case LDC_MODE_1R:
        case LDC_MODE_1R_WM:
            ret = eptz_parameter_set(erp_para->view_index, erp_para->pan, erp_para->tilt, erp_para->rotate, erp_para->zoom, erp_para->out_rot, erp_para->distort_intensity, erp_para->zl_param.fov_h, erp_para->zl_param.fov_v, apteptzData);
            world2cam_distort_intensity_set(&apteptzData->world2cam_data, erp_para->distort_intensity);
            break;
        case LDC_MODE_1P_WM:
            ret = erp_parameter_set(erp_para->view_index, erp_para->pan, erp_para->tilt, erp_para->rotate, erp_para->zoom_h, erp_para->zoom_v, erp_para->out_rot, erp_para->fc, erp_para->distort_intensity, apteptzData);
            world2cam_distort_intensity_set(&apteptzData->world2cam_data, erp_para->distort_intensity);
            break;
        case LDC_MODE_2P_CM:
        case LDC_MODE_1P_CM:
        case LDC_MODE_2P_DM:
        case LDC_MODE_1P_DM:
            ret = donut_parameter_set(erp_para->view_index, erp_para->r_inside, erp_para->r_outside, erp_para->theta_start, erp_para->theta_end, erp_para->out_rot, erp_para->fc, apteptzData);
            break;
        case LDC_MODE_1O:
            ret = bypass_parameter_set(erp_para->view_index, erp_para->out_rot, apteptzData);
            break;
        case LDC_MODE_RSC:
            ret = RSC_parameter_set(erp_para->view_index, erp_para->zoom, erp_para->m33, &erp_para->rsc_region, apteptzData);
            break;
        case LDC_MODE_CYLINDER:
            ret = cylinder_parameter_set(erp_para->view_index, erp_para->pan, erp_para->tilt, erp_para->zoom_h, erp_para->zoom_v, erp_para->fc, apteptzData);
            world2cam_distort_intensity_set(&apteptzData->world2cam_data, erp_para->distort_intensity);
            break;
        case LDC_MODE_MAP2BIN:
            ret = map2bin_parameter_set(erp_para->view_index, apteptzData);
            break;
        case LDC_MODE_PERSPECTIVE:
            ret = perspective_parameter_set(erp_para->view_index, erp_para->m33, apteptzData);
            break;
        case LDC_MODE_DOORBELL:
            ret = doorbell_parameter_set(erp_para->view_index, &erp_para->doorbell_param, apteptzData);
            break;
        default:
            ret = eptz_parameter_set(erp_para->view_index, erp_para->pan, erp_para->tilt, erp_para->rotate, erp_para->zoom, erp_para->out_rot, erp_para->distort_intensity, erp_para->zl_param.fov_h, erp_para->zl_param.fov_v, apteptzData);
            world2cam_distort_intensity_set(&apteptzData->world2cam_data, erp_para->distort_intensity);
        }
        apteptzData->para.tconfig_para.split_mode = erp_para->tconfig_para.split_mode;
        apteptzData->out_table.ulxc -= apteptzData->para.tconfig_para.output_offset_x;
        apteptzData->out_table.ulyc -= apteptzData->para.tconfig_para.output_offset_y;
        if (ret != MI_EPTZ_ERR_NONE)
        {
            return ret;
        }
        ldc_split_init(&apteptzData->ldc_splitData, apteptzData);
        world2cam_fc_set(apteptzData->para.fc, &apteptzData->world2cam_data);
    }
    else
    {
        ret = MI_EPTZ_ERR_BIN_NOT_DONE;
    }
    debug_mi_eptz_para(&apteptzData->para);
    return ret;
}

int eptz_delta_size_calculate(ldc_split_tile *aptile, int tile_num, int eis_split)
{
    unsigned int ret = 0;
    unsigned int delta_size = 0;
    int i = 0;
    ldc_split_tile *ile_sum;

    if (!eis_split)
    {
        if (tile_num > 649)
        {
            if (DEB_MSG_LEVL & 1)
            {
                puts("[ERR] eptz_delta_size_calculate: Over max tile number");
            }
            return -1;
        }
        for (i = 0; i < tile_num; i++)
        {
            ile_sum = aptile + i;
            delta_size += ile_sum->delta_size;
        }
        ret = delta_size;
    }
    return ret;
}

int eptz_bin_size_calculate(ldc_split_tile *aptile, int tile_num, int eis_split)
{
    int v8 = 0;
    int tile_num_mul_;
    int tile_num_mul;

    tile_num_mul_ = ((tile_num * 64 + 31) & -32) + 96;
    v8 = (eptz_delta_size_calculate(aptile, tile_num, eis_split) + 31) & -32;
    if (v8 < 0)
    {
        return -1;
    }
    tile_num_mul_ += v8;
    tile_num_mul = 0;
    tile_num_mul = tile_num * 256;
    tile_num_mul_ += tile_num_mul;
    return tile_num_mul_;
}

int eptz_lib_map_gen(eptz_data *apteptzData, ldc_bin_mi_cfg *aptldc_bin_cfg, LDC_BIN_HANDLE *apldc_bin, int *aplbin_size)
{
    mi_LDC_MODE v20 = LDC_MODE_4R_CM;
    unsigned int u32NumRuns = 0;
    mi_eptz_err ret = MI_EPTZ_ERR_NONE;
    eptz_data *ptz_data = apteptzData;

    if (ptz_data->bin_status == BIN_READY)
    {
        ptz_data->bin_status = BIN_RUN;
        v20 = ptz_data->para.tconfig_para.ldc_mode;
        switch (v20)
        {
        case LDC_MODE_4R_CM:
        case LDC_MODE_4R_WM:
        case LDC_MODE_1R:
        case LDC_MODE_1R_WM:
            ret = eptz_map_gen(ptz_data);
            break;
        case LDC_MODE_1P_WM:
            ret = erp_map_gen(ptz_data);
            break;
        case LDC_MODE_2P_CM:
        case LDC_MODE_1P_CM:
        case LDC_MODE_2P_DM:
        case LDC_MODE_1P_DM:
            ret = donut_map_gen(ptz_data);
            break;
        case LDC_MODE_1O:
            ret = bypass_map_gen(ptz_data);
            break;
        case LDC_MODE_RSC:
            ret = RSC_map_gen(ptz_data);
            break;
        case LDC_MODE_CYLINDER:
            ret = cylinder_map_gen(ptz_data);
            break;
        case LDC_MODE_MAP2BIN:
            ret = map2bin_map_gen(ptz_data);
            break;
        case LDC_MODE_PERSPECTIVE:
            ret = perspective_map_gen(ptz_data);
            break;
        case LDC_MODE_DOORBELL:
            ret = doorbell_map_gen(ptz_data);
            break;
        default:
            ret = eptz_map_gen(ptz_data);
        }
        if (ret != MI_EPTZ_ERR_NONE)
        {
            return ret;
        }
        if (ptz_data->para.tconfig_para.crop_en)
        {
            ret = map_crop_process(ptz_data);
            if (ret != MI_EPTZ_ERR_NONE)
            {
                return ret;
            }
        }
        if (DEB_MSG_LEVL & 2)
        {
            printf("[DEBUG] deb_state: %d\n", 1040);
        }
        ret = ldc_split_process(&ptz_data->ldc_splitData, ptz_data->mapx_Q15, ptz_data->mapy_Q15);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            return ret;
        }
        if (DEB_MSG_LEVL & 2)
        {
            printf("[DEBUG] deb_state: %d\n", 1041);
        }
        ret = ldc_bin_gen(aptldc_bin_cfg, ptz_data);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            return ret;
        }
        u32NumRuns = aptldc_bin_cfg->stldc_bin.header->u32NumRuns;
        *apldc_bin = aptldc_bin_cfg->pstheader;
        *aplbin_size = eptz_bin_size_calculate(ptz_data->ldc_splitData.ptile, u32NumRuns, ptz_data->para.tconfig_para.ldc_eis_split);
        ptz_data->bin_status = BIN_DONE;
    }
    else
    {
        ret = MI_EPTZ_ERR_BIN_NOT_READY;
    }
    ret = time_log_show(ptz_data->ptime_log);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    return ret;
}

int eptz_lib_check_para(eptz_data *apteptzData)
{
    mi_LDC_MODE v12 = LDC_MODE_4R_CM;
    int ret = MI_EPTZ_ERR_NONE;
    eptz_data *ptz_data = apteptzData;

    v12 = ptz_data->para.tconfig_para.ldc_mode;
    switch (v12)
    {
    case LDC_MODE_4R_CM:
    case LDC_MODE_4R_WM:
    case LDC_MODE_1R:
    case LDC_MODE_1R_WM:
        ret = eptz_check_para(ptz_data);
        break;
    case LDC_MODE_2P_CM:
    case LDC_MODE_1P_CM:
    case LDC_MODE_2P_DM:
    case LDC_MODE_1P_DM:
        ret = donut_check_para(ptz_data);
        break;
    case LDC_MODE_1P_WM:
        ret = erp_check_para(ptz_data);
        break;
    default:
        break;
    }
    return ret;
}

int eptz_lib_bin_size(eptz_data *apteptzData, int *aplbin_size)
{
    mi_LDC_MODE v20 = LDC_MODE_4R_CM;
    int tile_num = 0;
    int ret = MI_EPTZ_ERR_NONE;
    eptz_data *ptz_data = apteptzData;

    if (ptz_data->bin_status == BIN_READY)
    {
        ptz_data->bin_status = BIN_RUN;
        v20 = ptz_data->para.tconfig_para.ldc_mode;
        switch (v20)
        {
        case LDC_MODE_4R_CM:
        case LDC_MODE_4R_WM:
        case LDC_MODE_1R:
        case LDC_MODE_1R_WM:
            ret = eptz_map_gen(ptz_data);
            break;
        case LDC_MODE_1P_WM:
            ret = erp_map_gen(ptz_data);
            break;
        case LDC_MODE_2P_CM:
        case LDC_MODE_1P_CM:
        case LDC_MODE_2P_DM:
        case LDC_MODE_1P_DM:
            ret = donut_map_gen(ptz_data);
            break;
        case LDC_MODE_1O:
            ret = bypass_map_gen(ptz_data);
            break;
        case LDC_MODE_RSC:
            ret = RSC_map_gen(ptz_data);
            break;
        case LDC_MODE_CYLINDER:
            ret = cylinder_map_gen(ptz_data);
            break;
        case LDC_MODE_MAP2BIN:
            ret = map2bin_map_gen(ptz_data);
            break;
        case LDC_MODE_PERSPECTIVE:
            ret = perspective_map_gen(ptz_data);
            break;
        case LDC_MODE_DOORBELL:
            ret = doorbell_map_gen(ptz_data);
            break;
        default:
            ret = eptz_map_gen(ptz_data);
        }
        if (ret != MI_EPTZ_ERR_NONE)
        {
            return ret;
        }
        if (ptz_data->para.tconfig_para.crop_en)
        {
            ret = map_crop_process(ptz_data);
            if (ret != MI_EPTZ_ERR_NONE)
            {
                return ret;
            }
        }
        if (ptz_data->para.tconfig_para.disable_split_map == 1)
        {
            if (DEB_MSG_LEVL & 2)
            {
                printf("[DEBUG] disable_split_map: %d\n", ptz_data->para.tconfig_para.disable_split_map);
            }
            *aplbin_size = ptz_data->out_tile.out_width_tile * ptz_data->out_tile.out_height_tile * 4;
            return ret;
        }
        if (DEB_MSG_LEVL & 2)
        {
            printf("[DEBUG] deb_state: %d\n", 1040);
        }
        ret = ldc_split_process(&ptz_data->ldc_splitData, ptz_data->mapx_Q15, ptz_data->mapy_Q15);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            return ret;
        }
        tile_num = ptz_data->ldc_splitData.tile_num;
        *aplbin_size = eptz_bin_size_calculate(ptz_data->ldc_splitData.ptile, tile_num, ptz_data->para.tconfig_para.ldc_eis_split);
        if (!ptz_data->para.tconfig_para.ldc_eis_split)
        {
            *aplbin_size += eptz_delta_Q15_size_calculate(ptz_data->ldc_splitData.ptile, tile_num);
        }
    }
    else
    {
        ret = MI_EPTZ_ERR_BIN_NOT_READY;
    }
    return ret;
}

int eptz_lib_bin_gen(eptz_data *apteptzData, ldc_bin_mi_cfg *aptldc_bin_cfg, void **ppbin_buf)
{
    int bin_size = 0;
    int tile_num = 0;
    mi_eptz_err ret = MI_EPTZ_ERR_NONE;
    eptz_data *ptz_data = apteptzData;

    if (ptz_data->bin_status == BIN_RUN)
    {
        tile_num = ptz_data->ldc_splitData.tile_num;
        bin_size = eptz_bin_size_calculate(apteptzData->ldc_splitData.ptile, tile_num, ptz_data->para.tconfig_para.ldc_eis_split);
        if (!ptz_data->para.tconfig_para.ldc_eis_split)
        {
            bin_size += eptz_delta_Q15_size_calculate(apteptzData->ldc_splitData.ptile, tile_num);
        }
        if (DEB_MSG_LEVL & 2)
        {
            printf("[DEBUG] deb_state: %d\n", 1041);
        }
        ret = ldc_bin_gen_with_ptr(aptldc_bin_cfg, ptz_data, *ppbin_buf, bin_size);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            return ret;
        }
        *ppbin_buf = aptldc_bin_cfg->pstheader;
        ptz_data->bin_status = BIN_DONE;
    }
    else
    {
        ret = MI_EPTZ_ERR_BIN_NOT_READY;
    }
    ret = time_log_show(ptz_data->ptime_log);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    return ret;
}

eptz_data *eptz_map_init(unsigned char *pWorkingBuffer, int working_buf_len, mi_eptz_para *apteptz_para)
{
    mi_LDC_MODE ldc_mode = apteptz_para->tconfig_para.ldc_mode;
    eptz_data *ptz_data;
    int *error_state;
    eptz_data *ptz_data_;

    ptz_data = eptz_get_buffer_ptr(pWorkingBuffer, working_buf_len, apteptz_para);
    error_state = &ptz_data->error_state;
    if (*error_state != 512)
    {
        if (DEB_MSG_LEVL & 1)
        {
            printf("get buffer ptr err: %d\n", *error_state);
        }
        return ptz_data;
    }
    *error_state = eptz_init(ptz_data, apteptz_para);
    if (*error_state != 512)
    {
        if (DEB_MSG_LEVL & 1)
        {
            printf("eptz_init err: %d\n", *error_state);
        }
        return ptz_data;
    }
    if (ldc_mode == LDC_MODE_RSC && !apteptz_para->tconfig_para.ldc_eis_split)
    {
        ptz_data_ = ptz_data;
        *error_state = RSC_dispmap_gen(ptz_data_->para.zoom, ptz_data, ptz_data->mapx_float, ptz_data->mapy_float);
        if (*error_state != 512)
        {
            if (DEB_MSG_LEVL & 1)
            {
                printf("RSC_dispmap_gen err: %d\n", *error_state);
            }
            return ptz_data;
        }
    }
    return ptz_data;
}

int eptz_align_out(int *apwidth, int *apheight, int align_w, int align_h)
{
    int ret = MI_EPTZ_ERR_NONE;
    int ign_w_mask = 0;
    int ign_h_mask = 0;
    int ign_w = 0;
    int ign_h = 0;

    ign_w = align_w;
    ign_h = align_h;
    if (*apwidth % ign_w || *apheight % ign_h)
    {
        ret = MI_EPTZ_ERR_OUT_SIZE_ALIGN;
        ign_w_mask = -ign_w;
        ign_h_mask = -ign_h;
        *apwidth = (*apwidth + ign_w - 1) & ign_w_mask;
        *apheight = (*apheight + ign_h - 1) & ign_h_mask;
    }
    return ret;
}

int eptz_align_in(unsigned int *apwidth, unsigned int *apheight)
{
    int ret = MI_EPTZ_ERR_NONE;

    if (*apwidth & 31 || *apheight & 1)
    {
        ret = MI_EPTZ_ERR_INPUT_SIZE_ALIGN;
    }
    return ret;
}

int eptz_get_pf_buffer_info(mi_pf_para *aptpf_para)
{
    int i = 0;
    int ret = 0;

    ret += 192;
    ret += 7088;
    ret += 7088;
    ret += 50176;
    ret += 50176;
    ret += zoom_lens_buffer_info(&aptpf_para->p_pfmode_para_in->tconfig_para);
    if (aptpf_para->p_pfmode_para_out)
    {
        ret += zoom_lens_buffer_info(&aptpf_para->p_pfmode_para_out->tconfig_para);
    }
    aptpf_para->pf_buffer.pf_inputPointX[0] = 0;
    aptpf_para->pf_buffer.pf_inputPointY[0] = 0;
    aptpf_para->pf_buffer.pf_inputPointX[1] = aptpf_para->p_pfmode_para_in->tconfig_para.out_width - 1;
    aptpf_para->pf_buffer.pf_inputPointY[1] = 0;
    aptpf_para->pf_buffer.pf_inputPointX[2] = 0;
    aptpf_para->pf_buffer.pf_inputPointY[2] = aptpf_para->p_pfmode_para_in->tconfig_para.out_height - 1;
    aptpf_para->pf_buffer.pf_inputPointX[3] = aptpf_para->p_pfmode_para_in->tconfig_para.out_width - 1;
    aptpf_para->pf_buffer.pf_inputPointY[3] = aptpf_para->p_pfmode_para_in->tconfig_para.out_height - 1;
    pf_mode_init(aptpf_para, &aptpf_para->pf_buffer);
    for (i = 0; i <= 3; i++)
    {
        ret += (aptpf_para->pf_buffer.edgePointNum[i] * 4 + 15) & -16;
        ret += (aptpf_para->pf_buffer.edgePointNum[i] * 4 + 15) & -16;
        ret += (aptpf_para->pf_buffer.edgePointNum[i] * 4 + 15) & -16;
        ret += (aptpf_para->pf_buffer.edgePointNum[i] * 4 + 15) & -16;
    }
    return ret;
}

pf_handle *eptz_pf_init(unsigned char *pWorkingBuffer, int working_buf_len, mi_pf_para *aptpf_para)
{
    pf_handle *v16 = NULL;
    int *error_state = NULL;

    v16 = eptz_get_pf_buffer_ptr(pWorkingBuffer, working_buf_len, aptpf_para);
    error_state = &v16->error_state;
    if (*error_state != 512)
    {
        if (DEB_MSG_LEVL & 1)
        {
            printf("get buffer ptr err: %d\n", *error_state);
        }
        return v16;
    }
    eptz_init(v16->ptin, aptpf_para->p_pfmode_para_in);
    eptz_init(v16->ptout, aptpf_para->p_pfmode_para_out);
    return v16;
}

int eptz_lib_pf_point(pf_handle *aptpf, mi_pf_para *aptpf_para, pf_point *aptout, pf_point *aptin)
{
    int ret = MI_EPTZ_ERR_NONE;
    int i = 0;
    int j = 0;
    int edgePointNum = 0;
    int v24;
    int v28;

    pf_mode_init(aptpf_para, &aptpf_para->pf_buffer);
    for (i = 0; i <= 3; i++)
    {
        v24 = aptpf_para->pf_buffer.edgeCornerX[i][1] - aptpf_para->pf_buffer.edgeCornerX[i][0] + 1;
        v28 = aptpf_para->pf_buffer.edgeCornerY[i][1] - aptpf_para->pf_buffer.edgeCornerY[i][0] + 1;
        for (j = 0; j < aptpf_para->pf_buffer.edgePointNum[i]; j++)
        {
            aptpf->in_x[i][j] = aptpf_para->pf_buffer.edgeCornerX[i][1] < aptpf_para->pf_buffer.edgeCornerX[i][0] + v24 / (aptpf_para->pf_buffer.edgePointNum[i] - 1) * j ? aptpf_para->pf_buffer.edgeCornerX[i][1] : aptpf_para->pf_buffer.edgeCornerX[i][0] + v24 / (aptpf_para->pf_buffer.edgePointNum[i] - 1) * j;
            aptpf->in_y[i][j] = aptpf_para->pf_buffer.edgeCornerY[i][1] < aptpf_para->pf_buffer.edgeCornerY[i][0] + v28 / (aptpf_para->pf_buffer.edgePointNum[i] - 1) * j ? aptpf_para->pf_buffer.edgeCornerY[i][1] : aptpf_para->pf_buffer.edgeCornerY[i][0] + v28 / (aptpf_para->pf_buffer.edgePointNum[i] - 1) * j;
        }
    }
    memcpy(aptpf->inputPointX, &aptpf_para->pf_buffer, 16);
    memcpy(aptpf->inputPointY, aptpf_para->pf_buffer.pf_inputPointY, 16);
    memcpy(aptpf->edgePointNum, aptpf_para->pf_buffer.edgePointNum, 16);
    for (i = 0; i <= 3; i++)
    {
        aptpf->edgeCornerX[i][0] = aptpf_para->pf_buffer.edgeCornerX[i][0];
        aptpf->edgeCornerY[i][1] = aptpf_para->pf_buffer.edgeCornerY[i][1];
    }
    ret = pf_draw_process(aptpf);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    edgePointNum = 0;
    i = 0;
    for (j = 0; j < aptpf->edgePointNum[i]; j++)
    {
        aptout[edgePointNum + j].x = aptpf->out_x[i][j];
        aptout[edgePointNum + j].y = aptpf->out_y[i][j];
    }
    edgePointNum += aptpf->edgePointNum[i];
    i = 2;
    for (j = 0; j < aptpf->edgePointNum[i]; j++)
    {
        aptout[edgePointNum + j].x = aptpf->out_x[i][j];
        aptout[edgePointNum + j].y = aptpf->out_y[i][j];
    }
    edgePointNum += aptpf->edgePointNum[i];
    i = 3;
    for (j = 0; j < aptpf->edgePointNum[i]; j++)
    {
        aptout[edgePointNum + j].x = aptpf->out_x[i][aptpf->edgePointNum[i] - j - 1];
        aptout[edgePointNum + j].y = aptpf->out_y[i][aptpf->edgePointNum[i] - j - 1];
    }
    edgePointNum += aptpf->edgePointNum[i];
    i = 1;
    for (j = 0; j < aptpf->edgePointNum[i]; j++)
    {
        aptout[edgePointNum + j].x = aptpf->out_x[i][aptpf->edgePointNum[i] - j - 1];
        aptout[edgePointNum + j].y = aptpf->out_y[i][aptpf->edgePointNum[i] - j - 1];
    }
    edgePointNum += aptpf->edgePointNum[i];
    if (aptin)
    {
        edgePointNum = 0;
        i = 0;
        for (j = 0; j < aptpf->edgePointNum[i]; j++)
        {
            aptin[edgePointNum + j].x = aptpf->in_x[i][j];
            aptin[edgePointNum + j].y = aptpf->in_y[i][j];
        }
        edgePointNum += aptpf->edgePointNum[i];
        i = 2;
        for (j = 0; j < aptpf->edgePointNum[i]; j++)
        {
            aptin[edgePointNum + j].x = aptpf->in_x[i][j];
            aptin[edgePointNum + j].y = aptpf->in_y[i][j];
        }
        edgePointNum += aptpf->edgePointNum[i];
        i = 3;
        for (j = 0; j < aptpf->edgePointNum[i]; j++)
        {
            aptin[edgePointNum + j].x = aptpf->in_x[i][aptpf->edgePointNum[i] - j - 1];
            aptin[edgePointNum + j].y = aptpf->in_y[i][aptpf->edgePointNum[i] - j - 1];
        }
        edgePointNum += aptpf->edgePointNum[i];
        i = 1;
        for (j = 0; j < aptpf->edgePointNum[i]; j++)
        {
            aptin[edgePointNum + j].x = aptpf->in_x[i][aptpf->edgePointNum[i] - j - 1];
            aptin[edgePointNum + j].y = aptpf->in_y[i][aptpf->edgePointNum[i] - j - 1];
        }
        edgePointNum += aptpf->edgePointNum[i];
    }
    return ret;
}
