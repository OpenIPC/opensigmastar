#include <stdio.h>
#include "eis_map.h"

#define EMAP_ALIGN_W 16
#define EMAP_ALIGN_H 2

static int size_align_check(int *width, int *height, int align_w, int align_h)
{
    if (*width % align_w || *height % align_h)
    {
        return MI_EPTZ_ERR_INPUT_SIZE_ALIGN;
    }
    return MI_EPTZ_ERR_NONE;
}

static int stride_check(int *width, int *height, int *stride_w, int *stride_h, int align_w, int align_h)
{
    if (!*stride_w && !*stride_h)
    {
        if (*width % align_w || *height % align_h)
        {
            return MI_EPTZ_ERR_INPUT_SIZE_ALIGN;
        }
        *stride_w = *width;
        *stride_h = *height;
        return MI_EPTZ_ERR_NONE;
    }
    if (*stride_w % align_w || *stride_h % align_h)
    {
        return MI_EPTZ_ERR_INPUT_SIZE_ALIGN;
    }
    return MI_EPTZ_ERR_NONE;
}

int emap_version_check(emap_config_param *config)
{
    if (config->size != sizeof(*config) || config->version != EMAP_VERSION)
    {
        printf("The parameter size:(%u vs %u) version:(%u vs %u) does not match\n", config->size, (unsigned int)sizeof(*config), config->version, EMAP_VERSION);
        printf("ERROR: EPTZ lib and header version/structure are not aligned - Ver : %d !!!\n", config->version);
        return EMAP_ERR_VERSION;
    }
    return MI_EPTZ_ERR_NONE;
}

static int final_size_set(int *width, int *height, int *width_final, int *height_final)
{
    int w = *width;
    int h = *height;

    if (*width_final > 0 && *height_final > 0)
    {
        *width = *width_final;
        *height = *height_final;
        *width_final = w;
        *height_final = h;
        return MI_EPTZ_ERR_NONE;
    }
    if (!*width_final && !*height_final)
    {
        *width_final = w;
        *height_final = h;
        return MI_EPTZ_ERR_NONE;
    }
    return EMAP_ERR_ALIGN_OUT_STRIDE;
}

static int crop_check(int ldc_mode, int *crop_en)
{
    if (ldc_mode == LDC_MODE_RSC || (ldc_mode != LDC_MODE_1R && ldc_mode != LDC_MODE_1R_WM))
    {
        *crop_en = 0;
    }
    return MI_EPTZ_ERR_NONE;
}

static int multiview_check(emap_config_param *config)
{
    if (!config)
    {
        return MI_EPTZ_ERR_MULTIVIEW_CHECK_PARAM;
    }
    if (config->screen_width <= 0)
    {
        return MI_EPTZ_ERR_MULTIVIEW_CHECK_SCREEN_SCOPE;
    }
    if (config->out_x < 0 || config->screen_height <= config->out_y || config->screen_width <= config->out_x)
    {
        return MI_EPTZ_ERR_MULTIVIEW_CHECK_VIEW_SCOPE;
    }
    if (config->out_y + config->out_height > config->screen_height || config->out_x + config->out_width > config->screen_width)
    {
        return MI_EPTZ_ERR_MULTIVIEW_CHECK_VIEW_SCOPE;
    }
    switch (config->ldc_mode)
    {
    case LDC_MODE_4R_CM:
    case LDC_MODE_4R_WM:
    case LDC_MODE_2P_CM:
    case LDC_MODE_2P_DM:
        return MI_EPTZ_ERR_MULTIVIEW_CHECK_LDC_MODE;
    default:
        return MI_EPTZ_ERR_NONE;
    }
}

static int parameter_check(emap_config_param *config)
{
    if (!config->x_resize_ratio)
    {
        config->x_resize_ratio = 100;
    }
    if (!config->y_resize_ratio)
    {
        config->y_resize_ratio = 100;
    }
    if (!config->in_xc_offset)
    {
        config->in_xc_offset = -1;
    }
    if (!config->in_yc_offset)
    {
        config->in_yc_offset = -1;
    }
    if (config->fov_out_1p < 0 || config->fov_out_1p > 360)
    {
        printf("fov_out_1p = %d, -fv over FOV range from 0 to 360\n", config->fov_out_1p);
        return MI_EPTZ_ERR_PARSE_FOV_OUT_1P;
    }
    if (!config->in_xc || !config->in_yc || !config->in_fisheye_radius || config->in_xc_offset != -1 || config->in_yc_offset != -1)
    {
        config->in_xc = -1;
        config->in_yc = -1;
    }
    if (!config->grid_size_h)
    {
        config->grid_size_h = config->grid_size;
    }
    switch (config->grid_size)
    {
    case 1:
    case 2:
    case 4:
    case 8:
    case 16:
    case 32:
    case 64:
        break;
    default:
        printf("grid_size = %d, -d expects 64, 32, 16, 8, 4, 2 or 1\n", config->grid_size);
        return MI_EPTZ_ERR_PARSE_GRIDE_SIZE;
    }
    if (config->ldc_mode < 0 || config->ldc_mode > 18)
    {
        printf("ldc_mode = %d, -m expects 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17 or 18\n", config->ldc_mode);
        return MI_EPTZ_ERR_PARSE_LDC_MODE;
    }
    if (config->ldc_mode == LDC_MODE_RSC)
    {
        config->map_ratio = config->map_ratio < 2 ? 2 : config->map_ratio;
        config->map_ratio = config->map_ratio > 4 ? 5 : config->map_ratio;
        if (!config->eis.focal)
        {
            if (!config->ptchnattr)
            {
                puts("focal error, please set focal or ptchnattr");
                return EMAP_ERR_FOCAL;
            }
        }
        else if (!EMAP_NO_CALIB(config->calib_type) && !config->ptchnattr)
        {
            puts("ptchnattr = NULL, CalibPoly_new.bin must be existed");
            return MI_EPTZ_ERR_PARSE_LDC_EIS;
        }
    }
    if (config->hw_mode < -1 || config->hw_mode > 4)
    {
        printf("hw_mod = %d, -h expects -1, 0, 1, 2, 3 or 4\n", config->hw_mode);
        return MI_EPTZ_ERR_PARSE_HW_LIMITATION;
    }
    if (config->calib_type < 0 || config->calib_type > 5)
    {
        printf("calib_type = %d, -k expects 0, 1, 2, 3, 4 or 5\n", config->calib_type);
        return MI_EPTZ_ERR_PARSE_CALIB_TYPE;
    }
    if (config->ldc_eis_split != 0 && config->ldc_eis_split != 1)
    {
        printf("ldc_eis_split = %d, -e expects 0, 1. 0: ldc split, 1: eis split\n", config->ldc_eis_split);
        return MI_EPTZ_ERR_PARSE_LDC_EIS;
    }
    if (config->table_width && (config->table_width < 32 || config->table_width > 256 || config->table_width % 32))
    {
        printf("table_width = %d, -y must aligned to 32\n", config->table_width);
        return MI_EPTZ_ERR_PARSE_HW_LIMIT_TABLE_WITH;
    }
    if (config->xBaseBits && config->yBaseBits &&
        ((config->xBaseBits != 3 && config->xBaseBits != 4) || (config->yBaseBits != 3 && config->yBaseBits != 4)))
    {
        printf("Invalid xBaseBists or yBaseBits, xBaseBits = %d, yBaseBits = %d\n", config->xBaseBits, config->yBaseBits);
        return MI_EPTZ_ERR_PARSE_HW_LIMITATION;
    }
    if (config->table_mode != 0 && config->table_mode != 1)
    {
        printf("table_mode = %d, -mt expects table_mode with grid mode \'0\' or per pixel mode \'1\'\n", config->table_mode);
        return MI_EPTZ_ERR_PARSE_TABLE_MODE;
    }
    return MI_EPTZ_ERR_NONE;
}

int emap_config_check(emap_config_param *config)
{
    int ret;

    ret = parameter_check(config);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    if (config->screen_height && config->screen_width)
    {
        ret = multiview_check(config);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            return ret;
        }
    }
    if (config->eis.scale_w && config->eis.scale_h)
    {
        if (!config->out_width_final && !config->out_height_final)
        {
            config->out_width_final = config->out_width;
            config->out_height_final = config->out_height;
        }
        config->out_width *= config->eis.scale_w;
        config->out_height *= config->eis.scale_h;
    }
    ret = final_size_set(&config->out_width, &config->out_height, &config->out_width_final, &config->out_height_final);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    ret = crop_check(config->ldc_mode, &config->crop_en);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    ret = stride_check(&config->in_width, &config->in_height, &config->in_width_stride, &config->in_height_stride, EMAP_ALIGN_W, EMAP_ALIGN_H);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        printf("[ERR] The input width should be multiples of %d and the input height should be multiples of %d. w:%d, h:%d ,w_stride:%d, h_stride:%d\n",
               EMAP_ALIGN_W, EMAP_ALIGN_H, config->in_width, config->in_height, config->in_width_stride, config->in_height_stride);
        return ret;
    }
    ret = size_align_check(&config->out_width, &config->out_height, EMAP_ALIGN_W, EMAP_ALIGN_H);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        printf("[ERR] The output width should be multiples of %d and the output height should be multiples of %d. w:%d, h:%d\n",
               EMAP_ALIGN_W, EMAP_ALIGN_H, config->out_width, config->out_height);
        return MI_EPTZ_ERR_OUT_SIZE_ALIGN;
    }
    if (!config->table_width)
    {
        config->table_width = 256;
    }
    if (config->ldc_mode == EMAP_MODE_PANINI)
    {
        config->map_width = config->out_width;
        config->map_height = config->out_height;
    }
    return MI_EPTZ_ERR_NONE;
}
