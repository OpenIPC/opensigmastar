#include <string.h>
#include "eptz.h"
#include "buffer.h"
#include "bypass.h"
#include "cylinder.h"
#include "debug.h"
#include "donut.h"
#include "equirectangular.h"
#include "map2bin.h"
#include "map_crop.h"
#include "out_set.h"
#include "perspective.h"
#include "rs_correct.h"
#include "st_stitch.h"
#include "time_log.h"

#define EPTZ_EIS_BUF_SIZE 0x2136c
#define EPTZ_POLY_NUM_MAX 1024
#define EPTZ_W2C_PTMAP_BUF_SIZE (2 * BUF_ALIGN(W2C_PTMAP_SIZE))

static int eptz_poly_num_get(mi_eptz_chnattr_t *ptchnattr)
{
    int poly_num;

    if (ptchnattr == NULL || ptchnattr->pCalibPolyBinAddr == NULL)
        return 0;
    poly_num = *(int *)ptchnattr->pCalibPolyBinAddr;
    if (poly_num < 1 || poly_num > EPTZ_POLY_NUM_MAX)
        return 0;

    return poly_num;
}

int eptz_get_buffer_info(mi_eptz_config_param *aptconfig_para)
{
    int grid = aptconfig_para->grid_size;
    int grid_h = aptconfig_para->grid_size_h;
    int out_width_tile = (ALIGN_UP(aptconfig_para->out_width, grid) + grid) / grid;
    int out_height_tile = (ALIGN_UP(aptconfig_para->out_height, grid_h) + grid_h) / grid_h;
    int map_width_tile = (ALIGN_UP(aptconfig_para->map_width, grid) + grid) / grid;
    int map_height_tile = (ALIGN_UP(aptconfig_para->map_height, grid_h) + grid_h) / grid_h;
    int map_size = out_width_tile * out_height_tile;
    int poly_num;
    int size;
    int i;

    aptconfig_para->out_width_tile = out_width_tile;
    aptconfig_para->out_height_tile = out_height_tile;
    aptconfig_para->map_width_tile = map_width_tile;
    aptconfig_para->map_height_tile = map_height_tile;

    size = sizeof(eptz_data) + map_size * 8;
    if (aptconfig_para->crop_en)
        size += map_size * 16;
    if (aptconfig_para->calib_type == EPTZ_CALIB_ZOOM_LENS)
    {
        poly_num = eptz_poly_num_get(aptconfig_para->ptchnattr);
        size += map_size * 8;
        size += poly_num * sizeof(LDCpoly *);
        size += poly_num * sizeof(LDCpoly);
        for (i = 0; i < poly_num; i++)
            size += EPTZ_W2C_PTMAP_BUF_SIZE;
    }
    else
    {
        size += EPTZ_W2C_PTMAP_BUF_SIZE;
    }
    size += EPTZ_FIX_BUF_SIZE;

    if (aptconfig_para->ldc_mode == LDC_MODE_MAP2BIN)
    {
        size += map_size * 8;
    }
    else if (aptconfig_para->ldc_mode == LDC_MODE_RSC)
    {
        if (aptconfig_para->ldc_eis_split == 0)
            size += map_width_tile * map_height_tile * 8;
        else if (aptconfig_para->ldc_eis_split == 1)
            return size + EPTZ_EIS_BUF_SIZE + map_size * 8;
        size += map_size * 8 + map_size * 8;
    }

    return size;
}

eptz_data *eptz_get_buffer_ptr(unsigned char *pWorkingBuffer, int working_buf_len, mi_eptz_para *apteptz_para)
{
    mi_eptz_config_param *ptconfig = &apteptz_para->tconfig_para;
    buf_handle tbuf;
    eptz_data *pteptzData;
    unsigned char *addr;
    int map_height_tile = ptconfig->map_height_tile;
    int map_width_tile = ptconfig->map_width_tile;
    int map_size = ptconfig->out_height_tile * ptconfig->out_width_tile * 4;
    int float_map_size;

    tbuf.malloc_address_now = 0;
    tbuf.working_buf = pWorkingBuffer;
    tbuf.working_buf_len = working_buf_len;
    memset(pWorkingBuffer, 0, working_buf_len);

    if (buffer_malloc(&tbuf, sizeof(eptz_data), &addr) != 0)
        return NULL;
    pteptzData = (eptz_data *)addr;
    buffer_malloc(&tbuf, map_size, &addr);
    pteptzData->mapx_Q15 = (Q15 *)addr;
    buffer_malloc(&tbuf, map_size, &addr);
    pteptzData->mapy_Q15 = (Q15 *)addr;
    if (ptconfig->crop_en)
    {
        buffer_malloc(&tbuf, map_size, &addr);
        pteptzData->crop_posmap_x_Q15 = (Q15 *)addr;
        buffer_malloc(&tbuf, map_size, &addr);
        pteptzData->crop_posmap_y_Q15 = (Q15 *)addr;
        buffer_malloc(&tbuf, map_size, &addr);
        pteptzData->crop_mapx_Q15 = (Q15 *)addr;
        buffer_malloc(&tbuf, map_size, &addr);
        pteptzData->crop_mapy_Q15 = (Q15 *)addr;
    }
    if (ptconfig->calib_type == EPTZ_CALIB_ZOOM_LENS)
    {
        world2cam *ptw2c = &pteptzData->world2cam_data;
        int poly_num = eptz_poly_num_get(ptconfig->ptchnattr);
        LDCpoly *ptpoly;
        int i;

        ptw2c->poly_num = poly_num;
        buffer_malloc(&tbuf, poly_num * sizeof(LDCpoly *), &addr);
        ptw2c->ppoly = (LDCpoly **)addr;
        buffer_malloc(&tbuf, poly_num * sizeof(LDCpoly), &addr);
        ptpoly = (LDCpoly *)addr;
        if (ptpoly == NULL)
        {
            pteptzData->error_state = MI_EPTZ_ERR_OUT_OF_MEMORY;
            return pteptzData;
        }
        for (i = 0; i < poly_num; i++)
        {
            ptw2c->ppoly[i] = &ptpoly[i];
            ptpoly[i].ptchnattr = ptconfig->ptchnattr;
            buffer_malloc(&tbuf, W2C_PTMAP_SIZE, &addr);
            ptpoly[i].trdu0.ptmap = (short unsigned int *)addr;
            buffer_malloc(&tbuf, W2C_PTMAP_SIZE, &addr);
            ptpoly[i].trdu1.ptmap = (short unsigned int *)addr;
        }
        buffer_malloc(&tbuf, map_size, &addr);
        pteptzData->zl_tmp_map_r = (float *)addr;
        buffer_malloc(&tbuf, map_size, &addr);
        pteptzData->zl_tmp_map_phi_Q15 = (Q15 *)addr;
    }
    else
    {
        buffer_malloc(&tbuf, W2C_PTMAP_SIZE, &addr);
        pteptzData->world2cam_data.ldc_poly.trdu0.ptmap = (short unsigned int *)addr;
        buffer_malloc(&tbuf, W2C_PTMAP_SIZE, &addr);
        pteptzData->world2cam_data.ldc_poly.trdu1.ptmap = (short unsigned int *)addr;
    }
    buffer_malloc(&tbuf, LDC_SPLIT_MAX_TILE * sizeof(ldc_split_tile), &addr);
    pteptzData->ldc_splitData.ptile = (ldc_split_tile *)addr;
    buffer_malloc(&tbuf, sizeof(file_path_data), &addr);
    pteptzData->pfile_path = (file_path_data *)addr;

    if (ptconfig->ldc_mode == LDC_MODE_MAP2BIN)
        float_map_size = map_size;
    else if (ptconfig->ldc_mode == LDC_MODE_RSC && ptconfig->ldc_eis_split == 0)
        float_map_size = map_height_tile * map_width_tile * 4;
    else
        float_map_size = 0;
    buffer_malloc(&tbuf, float_map_size, &addr);
    pteptzData->mapx_float = (float *)addr;
    buffer_malloc(&tbuf, float_map_size, &addr);
    pteptzData->mapy_float = (float *)addr;

    if (ptconfig->ldc_mode == LDC_MODE_RSC)
    {
        if (ptconfig->ldc_eis_split == 1)
        {
            buffer_malloc(&tbuf, EPTZ_EIS_BUF_SIZE, &addr);
            pteptzData->peis_split = addr;
        }
        else
        {
            buffer_malloc(&tbuf, map_size, &addr);
            pteptzData->rsc_posmap_x = (float *)addr;
            buffer_malloc(&tbuf, map_size, &addr);
            pteptzData->rsc_posmap_y = (float *)addr;
        }
        buffer_malloc(&tbuf, map_size, &addr);
        pteptzData->rsc_dst_mapx = (float *)addr;
        buffer_malloc(&tbuf, map_size, &addr);
        pteptzData->rsc_dst_mapy = (float *)addr;
    }
    pteptzData->error_state = (tbuf.malloc_address_now > tbuf.working_buf_len) ? MI_EPTZ_ERR_OUT_OF_MEMORY : MI_EPTZ_ERR_NONE;

    return pteptzData;
}

int eptz_out_init(eptz_data *apteptzData, mi_eptz_para *apteptz_para)
{
    unsigned int grid = apteptz_para->tconfig_para.grid_size;
    unsigned int grid_h = apteptz_para->tconfig_para.grid_size_h;
    eptz_out_tile *ptout_tile = &apteptzData->out_tile;
    eptz_image_data *ptout_table = &apteptzData->out_table;

    switch ((int)apteptz_para->tconfig_para.ldc_mode)
    {
        case LDC_MODE_4R_CM:
            out_set_CM_4R(apteptz_para, &ptout_tile->out_rot, &ptout_tile->flip_mode, &apteptzData->dst_img, ptout_table);
            break;
        case LDC_MODE_4R_WM:
            out_set_WM_4R(apteptz_para, &ptout_tile->out_rot, &ptout_tile->flip_mode, &apteptzData->dst_img, ptout_table);
            break;
        case LDC_MODE_1R:
            out_set_1R(apteptz_para, &ptout_tile->out_rot, &ptout_tile->flip_mode, &apteptzData->dst_img, ptout_table);
            break;
        case LDC_MODE_1R_WM:
            out_set_WM_1R(apteptz_para, &ptout_tile->out_rot, &ptout_tile->flip_mode, &apteptzData->dst_img, ptout_table);
            break;
        default:
            return MI_EPTZ_ERR_NOT_INIT_OUT;
    }

    ptout_tile->tile_size = grid;
    ptout_tile->out_width_tile = (ALIGN_UP(ptout_table->ulwidth, grid) + grid) / grid;
    ptout_tile->out_height_tile = (ALIGN_UP(ptout_table->ulheight, grid_h) + grid_h) / grid_h;
    ptout_tile->out_width_tile_stride = ((ptout_tile->out_width_tile + 1) >> 1) << 2;
    ptout_tile->tile_size_h = grid_h;
    apteptzData->crop_table.ulwidth = apteptz_para->tconfig_para.map_width;
    apteptzData->crop_table.ulheight = apteptz_para->tconfig_para.map_height;
    apteptzData->crop_table.ulx_start = 0;
    apteptzData->crop_table.uly_start = 0;

    return MI_EPTZ_ERR_NONE;
}

int eptz_dst_init(eptz_data *apteptzData, mi_eptz_para *apteptz_para)
{
    switch ((int)apteptz_para->tconfig_para.ldc_mode)
    {
        case LDC_MODE_2P_CM:
        case LDC_MODE_1P_CM:
        case LDC_MODE_2P_DM:
        case LDC_MODE_1P_DM:
            return donut_out_init(apteptzData, apteptz_para);
        case LDC_MODE_1P_WM:
            return erp_out_init(apteptzData, apteptz_para);
        case LDC_MODE_1O:
            return bypass_out_init(apteptzData, apteptz_para);
        case LDC_MODE_RSC:
            return RSC_out_init(apteptzData, apteptz_para);
        case LDC_MODE_CYLINDER:
            return cylinder_out_init(apteptzData, apteptz_para);
        case LDC_MODE_MAP2BIN:
            return map2bin_out_init(apteptzData, apteptz_para);
        case LDC_MODE_ST_STITCH:
            return st_stitch_out_init(apteptzData, apteptz_para);
        case LDC_MODE_PERSPECTIVE:
            return perspective_out_init(apteptzData, apteptz_para);
        default:
            return eptz_out_init(apteptzData, apteptz_para);
    }
}

static int eptz_lib_fail(eptz_data *apteptzData, int err_state)
{
    apteptzData->bin_status = BIN_DONE;

    return err_state;
}

int eptz_lib_parameter_set(eptz_data *apteptzData, mi_eptz_para *aptmi_erp_para)
{
    int err_state;

    DEB_MSG_LEVL = aptmi_erp_para->deb_state;
    if (DEB_MSG_LEVL == 0)
        DEB_MSG_LEVL = DEB_LEVEL_ERR;

    if (apteptzData->bin_status == BIN_RUN && apteptzData->error_state != MI_EPTZ_ERR_NONE)
    {
        apteptzData->error_state = MI_EPTZ_ERR_NONE;
        apteptzData->bin_status = BIN_DONE;
    }
    if (apteptzData->bin_status != BIN_DONE)
    {
        err_state = MI_EPTZ_ERR_BIN_NOT_DONE;
        goto debug;
    }
    apteptzData->bin_status = BIN_READY;

    switch ((int)apteptzData->para.tconfig_para.ldc_mode)
    {
        case LDC_MODE_2P_CM:
        case LDC_MODE_1P_CM:
        case LDC_MODE_2P_DM:
        case LDC_MODE_1P_DM:
            kernel_neon_begin();
            err_state = donut_parameter_set(aptmi_erp_para->view_index, aptmi_erp_para->r_inside, aptmi_erp_para->r_outside,
                                            aptmi_erp_para->theta_start, aptmi_erp_para->theta_end, aptmi_erp_para->out_rot,
                                            aptmi_erp_para->fc, apteptzData);
            kernel_neon_end();
            break;
        case LDC_MODE_1P_WM:
            kernel_neon_begin();
            err_state = erp_parameter_set(aptmi_erp_para->view_index, aptmi_erp_para->pan, aptmi_erp_para->tilt,
                                          aptmi_erp_para->rotate, aptmi_erp_para->zoom_h, aptmi_erp_para->zoom_v,
                                          aptmi_erp_para->out_rot, aptmi_erp_para->fc, aptmi_erp_para->distort_intensity,
                                          apteptzData);
            kernel_neon_end();
            kernel_neon_begin();
            world2cam_distort_intensity_set(&apteptzData->world2cam_data, aptmi_erp_para->distort_intensity);
            kernel_neon_end();
            break;
        case LDC_MODE_1O:
            kernel_neon_begin();
            err_state = bypass_parameter_set(aptmi_erp_para->view_index, aptmi_erp_para->out_rot, apteptzData);
            kernel_neon_end();
            break;
        case LDC_MODE_RSC:
            kernel_neon_begin();
            err_state = RSC_parameter_set(aptmi_erp_para->view_index, aptmi_erp_para->zoom, aptmi_erp_para->m33,
                                          &aptmi_erp_para->rsc_region, apteptzData);
            kernel_neon_end();
            break;
        case LDC_MODE_CYLINDER:
            kernel_neon_begin();
            err_state = cylinder_parameter_set(aptmi_erp_para->view_index, aptmi_erp_para->pan, aptmi_erp_para->tilt,
                                               aptmi_erp_para->zoom_h, aptmi_erp_para->zoom_v, aptmi_erp_para->fc,
                                               apteptzData);
            kernel_neon_end();
            kernel_neon_begin();
            world2cam_distort_intensity_set(&apteptzData->world2cam_data, aptmi_erp_para->distort_intensity);
            kernel_neon_end();
            break;
        case LDC_MODE_MAP2BIN:
            kernel_neon_begin();
            err_state = map2bin_parameter_set(aptmi_erp_para->view_index, apteptzData);
            kernel_neon_end();
            break;
        case LDC_MODE_PERSPECTIVE:
            kernel_neon_begin();
            err_state = perspective_parameter_set(aptmi_erp_para->view_index, aptmi_erp_para->m33, apteptzData);
            kernel_neon_end();
            break;
        default:
            kernel_neon_begin();
            err_state = eptz_parameter_set(aptmi_erp_para->view_index, aptmi_erp_para->pan, aptmi_erp_para->tilt,
                                           aptmi_erp_para->rotate, aptmi_erp_para->zoom, aptmi_erp_para->out_rot,
                                           aptmi_erp_para->distort_intensity, aptmi_erp_para->zl_param.fov_h,
                                           aptmi_erp_para->zl_param.fov_v, apteptzData);
            kernel_neon_end();
            kernel_neon_begin();
            world2cam_distort_intensity_set(&apteptzData->world2cam_data, aptmi_erp_para->distort_intensity);
            kernel_neon_end();
            break;
    }

    apteptzData->out_table.ulxc -= apteptzData->para.tconfig_para.output_offset_x;
    apteptzData->out_table.ulyc -= apteptzData->para.tconfig_para.output_offset_y;
    if (err_state != MI_EPTZ_ERR_NONE)
        return eptz_lib_fail(apteptzData, err_state);

    ldc_split_init(&apteptzData->ldc_splitData, apteptzData);
    kernel_neon_begin();
    world2cam_fc_set(apteptzData->para.fc, &apteptzData->world2cam_data);
    kernel_neon_end();

debug:
    kernel_neon_begin();
    debug_mi_eptz_para(&apteptzData->para);
    kernel_neon_end();

    return err_state;
}

int eptz_bin_size_calculate(int tile_num)
{
    return tile_num * sizeof(MHAL_LDC_BLK_CONFIG_T) + EPTZ_BIN_HEADER_SIZE;
}

static int eptz_lib_mode_map_gen(eptz_data *apteptzData)
{
    int err_state;

    switch ((int)apteptzData->para.tconfig_para.ldc_mode)
    {
        case LDC_MODE_2P_CM:
        case LDC_MODE_1P_CM:
        case LDC_MODE_2P_DM:
        case LDC_MODE_1P_DM:
            kernel_neon_begin();
            err_state = donut_map_gen(apteptzData);
            kernel_neon_end();
            break;
        case LDC_MODE_1P_WM:
            kernel_neon_begin();
            err_state = erp_map_gen(apteptzData);
            kernel_neon_end();
            break;
        case LDC_MODE_1O:
            kernel_neon_begin();
            err_state = bypass_map_gen(apteptzData);
            kernel_neon_end();
            break;
        case LDC_MODE_RSC:
            kernel_neon_begin();
            err_state = RSC_map_gen(apteptzData);
            kernel_neon_end();
            break;
        case LDC_MODE_CYLINDER:
            kernel_neon_begin();
            err_state = cylinder_map_gen(apteptzData);
            kernel_neon_end();
            break;
        case LDC_MODE_MAP2BIN:
            kernel_neon_begin();
            err_state = map2bin_map_gen(apteptzData);
            kernel_neon_end();
            break;
        case LDC_MODE_PERSPECTIVE:
            kernel_neon_begin();
            err_state = perspective_map_gen(apteptzData);
            kernel_neon_end();
            break;
        default:
            kernel_neon_begin();
            err_state = eptz_map_gen(apteptzData);
            kernel_neon_end();
            break;
    }

    return err_state;
}

int eptz_lib_map_gen(eptz_data *apteptzData, ldc_bin_mi_cfg *aptldc_bin_cfg, LDC_BIN_HANDLE *apldc_bin, int *aplbin_size)
{
    int err_state;

    if (apteptzData->bin_status == BIN_READY)
    {
        apteptzData->bin_status = BIN_RUN;
        err_state = eptz_lib_mode_map_gen(apteptzData);
        if (err_state != MI_EPTZ_ERR_NONE)
            return eptz_lib_fail(apteptzData, err_state);

        if (apteptzData->para.tconfig_para.crop_en)
        {
            kernel_neon_begin();
            err_state = map_crop_process(apteptzData);
            kernel_neon_end();
            if (err_state != MI_EPTZ_ERR_NONE)
                return eptz_lib_fail(apteptzData, err_state);
        }

        EPTZ_DBG("[DEBUG] deb_state: %d\n", 0x410);
        err_state = ldc_split_process(&apteptzData->ldc_splitData, apteptzData->mapx_Q15, apteptzData->mapy_Q15);
        if (err_state != MI_EPTZ_ERR_NONE)
            return eptz_lib_fail(apteptzData, err_state);

        EPTZ_DBG("[DEBUG] deb_state: %d\n", 0x411);
        err_state = ldc_bin_gen(aptldc_bin_cfg, apteptzData);
        if (err_state != MI_EPTZ_ERR_NONE)
            return eptz_lib_fail(apteptzData, err_state);

        *apldc_bin = aptldc_bin_cfg->pstheader;
        *aplbin_size = eptz_bin_size_calculate(aptldc_bin_cfg->stldc_bin.header->u32NumRuns);
        apteptzData->bin_status = BIN_DONE;
    }

    kernel_neon_begin();
    err_state = time_log_show(apteptzData->ptime_log);
    kernel_neon_end();

    return err_state;
}

int eptz_lib_bin_size(eptz_data *apteptzData, int *aplbin_size)
{
    int err_state = MI_EPTZ_ERR_BIN_NOT_READY;

    if (apteptzData->bin_status == BIN_READY)
    {
        apteptzData->bin_status = BIN_RUN;
        err_state = eptz_lib_mode_map_gen(apteptzData);
        if (err_state != MI_EPTZ_ERR_NONE)
            return eptz_lib_fail(apteptzData, err_state);

        if (apteptzData->para.tconfig_para.crop_en)
        {
            kernel_neon_begin();
            err_state = map_crop_process(apteptzData);
            kernel_neon_end();
            if (err_state != MI_EPTZ_ERR_NONE)
                return eptz_lib_fail(apteptzData, err_state);
        }

        EPTZ_DBG("[DEBUG] deb_state: %d\n", 0x410);
        err_state = ldc_split_process(&apteptzData->ldc_splitData, apteptzData->mapx_Q15, apteptzData->mapy_Q15);
        if (err_state != MI_EPTZ_ERR_NONE)
            return eptz_lib_fail(apteptzData, err_state);

        *aplbin_size = eptz_bin_size_calculate(apteptzData->ldc_splitData.tile_num);
    }

    return err_state;
}

int eptz_lib_bin_gen(eptz_data *apteptzData, ldc_bin_mi_cfg *aptldc_bin_cfg, void **ppbin_buf)
{
    int err_state;
    int tile_num;

    if (apteptzData->bin_status == BIN_RUN)
    {
        tile_num = apteptzData->ldc_splitData.tile_num;
        EPTZ_DBG("[DEBUG] deb_state: %d\n", 0x411);
        kernel_neon_begin();
        err_state = ldc_bin_gen_with_ptr(aptldc_bin_cfg, apteptzData, *ppbin_buf, eptz_bin_size_calculate(tile_num));
        kernel_neon_end();
        apteptzData->error_state = err_state;
        if (err_state != MI_EPTZ_ERR_NONE)
            return err_state;

        *ppbin_buf = aptldc_bin_cfg->pstheader;
        apteptzData->bin_status = BIN_DONE;
    }

    kernel_neon_begin();
    err_state = time_log_show(apteptzData->ptime_log);
    kernel_neon_end();

    return err_state;
}

eptz_data *eptz_map_init(unsigned char *pWorkingBuffer, int working_buf_len, mi_eptz_para *apteptz_para)
{
    int ldc_mode = apteptz_para->tconfig_para.ldc_mode;
    eptz_data *pteptzData = eptz_get_buffer_ptr(pWorkingBuffer, working_buf_len, apteptz_para);

    if (pteptzData == NULL)
        return NULL;
    if (pteptzData->error_state != MI_EPTZ_ERR_NONE)
    {
        EPTZ_ERR("get buffer ptr err: %d\n", pteptzData->error_state);
        return pteptzData;
    }

    kernel_neon_begin();
    pteptzData->error_state = eptz_init(pteptzData, apteptz_para);
    kernel_neon_end();
    if (pteptzData->error_state != MI_EPTZ_ERR_NONE)
    {
        EPTZ_ERR("eptz_init err: %d\n", pteptzData->error_state);
        return pteptzData;
    }

    if (ldc_mode == LDC_MODE_RSC && apteptz_para->tconfig_para.ldc_eis_split == 0)
    {
        kernel_neon_begin();
        pteptzData->error_state = RSC_dispmap_gen(pteptzData->para.zoom, pteptzData, pteptzData->mapx_float, pteptzData->mapy_float);
        kernel_neon_end();
        if (pteptzData->error_state != MI_EPTZ_ERR_NONE)
            EPTZ_ERR("RSC_dispmap_gen err: %d\n", pteptzData->error_state);
    }

    return pteptzData;
}

int eptz_align_out(unsigned int *apwidth, unsigned int *apheight, int align_w, int align_h)
{
    if ((int)*apwidth % align_w == 0 && (int)*apheight % align_h == 0)
        return MI_EPTZ_ERR_NONE;

    *apwidth = ALIGN_UP(*apwidth, align_w);
    *apheight = ALIGN_UP(*apheight, align_h);

    return MI_EPTZ_ERR_OUT_SIZE_ALIGN;
}

int eptz_align_in(unsigned int *apwidth, unsigned int *apheight)
{
    if ((*apwidth & 0x1f) == 0 && (*apheight & 1) == 0)
        return MI_EPTZ_ERR_NONE;

    return MI_EPTZ_ERR_INPUT_SIZE_ALIGN;
}
