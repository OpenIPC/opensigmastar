#include "bypass.h"
#include "out_set.h"

int bypass_out_init(eptz_data *apteptzData, mi_eptz_para *apteptz_para)
{
    int err_state = MI_EPTZ_ERR_NONE;
    eptz_out_tile *pteptz_out = &apteptzData->out_tile;
    eptz_image_data *ptdst_img = &apteptzData->dst_img;
    eptz_image_data *ptout_table = &apteptzData->out_table;
    int out_table_width;
    int out_table_height;
    int out_width_align;
    int out_height_align;
    int tile_size = apteptz_para->ptconfig_para->grid_size;
    int avaliable_bit = -tile_size;

    out_set_bypass(apteptz_para, &pteptz_out->flip_mode, ptdst_img, ptout_table);
    out_table_width = ptout_table->ulwidth;
    out_table_height = ptout_table->ulheight;
    pteptz_out->tile_size = tile_size;
    out_width_align = (out_table_width + (tile_size - 1)) & avaliable_bit;
    out_height_align = (out_table_height + (tile_size - 1)) & avaliable_bit;
    pteptz_out->out_width_tile = (out_width_align + pteptz_out->tile_size) / pteptz_out->tile_size;
    pteptz_out->out_height_tile = (out_height_align + pteptz_out->tile_size) / pteptz_out->tile_size;
    pteptz_out->out_width_tile_stride = ((pteptz_out->out_width_tile + 1) >> 1) << 2;

    return err_state;
}

int bypass_parameter_set(int v_index, eptz_data *apteptzData)
{
    int error_state;
    mi_eptz_para *pteptz_para = &apteptzData->para;

    pteptz_para->view_index = v_index;
    error_state = bypass_out_init(apteptzData, pteptz_para);

    return error_state;
}

int bypass_calculate(eptz_data *apteptz_data)
{
    int eptz_state = MI_EPTZ_ERR_NONE;
    int in_width = apteptz_data->src_img.ulwidth, in_height = apteptz_data->src_img.ulheight;
    int out_width = apteptz_data->out_table.ulwidth, out_height = apteptz_data->out_table.ulheight;
    int out_width_tile = apteptz_data->out_tile.out_width_tile, out_height_tile = apteptz_data->out_tile.out_height_tile;
    unsigned int tile_size = apteptz_data->out_tile.tile_size;
    int i, j;
    int i_out, j_out;
    Q15 *mapx_Q15 = apteptz_data->mapx_Q15;
    Q15 *mapy_Q15 = apteptz_data->mapy_Q15;
    int numerator_x, denominator_x;
    int numerator_y, denominator_y;
    float tmp_x, tmp_y;

    for (j = 0; j < out_height_tile; j++)
    {
        j_out = j * tile_size;
        if (j_out >= out_height)
            j_out = out_height;
        numerator_y = j_out * in_height;
        denominator_y = out_height;
        tmp_y = (float)numerator_y / (float)denominator_y;
        for (i = 0; i < out_width_tile; i++)
        {
            i_out = i * tile_size;
            if (i_out >= out_width)
                i_out = out_width;
            numerator_x = i_out * in_width;
            denominator_x = out_width;
            tmp_x = (float)numerator_x / (float)denominator_x;
            mapx_Q15[j * out_width_tile + i] = FloatoQ15(tmp_x);
            mapy_Q15[j * out_width_tile + i] = FloatoQ15(tmp_y);
        }
    }

    return eptz_state;
}

int bypass_process(eptz_data *apteptzData)
{
    int eptz_state;

    eptz_state = bypass_calculate(apteptzData);

    return eptz_state;
}

int bypass_map_gen(eptz_data *apteptzData)
{
    int error_state;
    eptz_data *eptzData = apteptzData;

    error_state = bypass_process(eptzData);

    return error_state;
}
