#include "out_set.h"

static void out_set_center(eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    aptout_table->ulxc = aptout_table->ulwidth >> 1;
    aptout_table->ulyc = aptout_table->ulheight >> 1;
    aptdst_img->ulx_start = 0;
    aptdst_img->uly_start = 0;
    aptdst_img->ulxc = aptdst_img->ulwidth >> 1;
    aptdst_img->ulyc = aptdst_img->ulheight >> 1;
}

static void out_set_screen(mi_eptz_para *apteptz_para, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    mi_eptz_config_param *ptconfig = &apteptz_para->tconfig_para;
    unsigned int screen_width = ptconfig->screen_width;
    unsigned int screen_height = ptconfig->screen_height;

    if (screen_width == 0 && screen_height == 0)
    {
        screen_width = ptconfig->out_width;
        screen_height = ptconfig->out_height;
    }
    *apulout_flip = 0;
    aptdst_img->ulwidth = screen_width;
    aptdst_img->ulheight = screen_height;
    aptout_table->ulwidth = ptconfig->out_width;
    aptout_table->ulheight = ptconfig->out_height;
    aptout_table->ulx_start = ptconfig->out_x;
    aptout_table->uly_start = ptconfig->out_y;
    out_set_center(aptdst_img, aptout_table);
}

static void out_set_quad(mi_eptz_para *apteptz_para, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    unsigned int out_width = apteptz_para->tconfig_para.out_width;
    unsigned int out_height = apteptz_para->tconfig_para.out_height;

    aptdst_img->ulwidth = out_width << 1;
    aptdst_img->ulheight = out_height << 1;
    aptout_table->ulwidth = out_width;
    aptout_table->ulheight = out_height;
    if (apteptz_para->view_index == 1)
    {
        aptout_table->ulx_start = out_width;
        aptout_table->uly_start = 0;
    }
    else if (apteptz_para->view_index == 2)
    {
        aptout_table->ulx_start = 0;
        aptout_table->uly_start = out_height;
    }
    else if (apteptz_para->view_index >= 3)
    {
        aptout_table->ulx_start = out_width;
        aptout_table->uly_start = out_height;
    }
    else
    {
        aptout_table->ulx_start = 0;
        aptout_table->uly_start = 0;
    }
    out_set_center(aptdst_img, aptout_table);
}

static void out_set_panorama(mi_eptz_para *apteptz_para, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    unsigned int out_width = apteptz_para->tconfig_para.out_width;
    unsigned int out_height = apteptz_para->tconfig_para.out_height;

    aptdst_img->ulwidth = out_width;
    aptdst_img->ulheight = out_height << 1;
    aptout_table->ulwidth = out_width;
    aptout_table->ulheight = out_height;
    aptout_table->ulx_start = 0;
    if (apteptz_para->view_index > 0)
        aptout_table->uly_start = out_height;
    else
        aptout_table->uly_start = 0;
    out_set_center(aptdst_img, aptout_table);
}

void out_set_1P_CM(mi_eptz_para *apteptz_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    int dst_img_width = apteptz_para->tconfig_para.out_width;
    int dst_img_height = apteptz_para->tconfig_para.out_height;
    int screen_width = apteptz_para->tconfig_para.screen_width;
    int screen_height = apteptz_para->tconfig_para.screen_height;

    if (screen_width == 0 && screen_height == 0)
    {
        screen_width = dst_img_width;
        screen_height = dst_img_height;
    }
    *apulout_flip = 0;
    aptdst_img->ulwidth = screen_width;
    aptdst_img->ulheight = screen_height;
    aptout_table->ulwidth = dst_img_width;
    aptout_table->ulheight = dst_img_height;
    aptout_table->ulx_start = apteptz_para->tconfig_para.out_x;
    aptout_table->uly_start = apteptz_para->tconfig_para.out_y;
    aptout_table->ulxc = aptout_table->ulwidth >> 1;
    aptout_table->ulyc = aptout_table->ulheight >> 1;
    aptdst_img->ulx_start = 0;
    aptdst_img->uly_start = 0;
    aptdst_img->ulxc = aptdst_img->ulwidth >> 1;
    aptdst_img->ulyc = aptdst_img->ulheight >> 1;
}

void out_set_1P_WM(mi_eptz_para *aptepr_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    int dst_img_width = aptepr_para->tconfig_para.out_width;
    int dst_img_height = aptepr_para->tconfig_para.out_height;
    int screen_width = aptepr_para->tconfig_para.screen_width;
    int screen_height = aptepr_para->tconfig_para.screen_height;

    if (screen_width == 0 && screen_height == 0)
    {
        screen_width = dst_img_width;
        screen_height = dst_img_height;
    }
    *apulout_flip = 0;
    aptout_table->ulwidth = dst_img_width;
    aptout_table->ulheight = dst_img_height;
    aptout_table->ulx_start = aptepr_para->tconfig_para.out_x;
    aptout_table->uly_start = aptepr_para->tconfig_para.out_y;
    aptout_table->ulxc = aptout_table->ulwidth >> 1;
    aptout_table->ulyc = aptout_table->ulheight >> 1;
    aptdst_img->ulwidth = screen_width;
    aptdst_img->ulheight = screen_height;
    aptdst_img->ulx_start = 0;
    aptdst_img->uly_start = 0;
    aptdst_img->ulxc = aptdst_img->ulwidth >> 1;
    aptdst_img->ulyc = aptdst_img->ulheight >> 1;
}

void out_set_map2bin(mi_eptz_para *apteptz_para, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    unsigned int out_width = apteptz_para->tconfig_para.out_width;
    unsigned int out_height = apteptz_para->tconfig_para.out_height;

    *apulout_flip = 0;
    aptdst_img->ulwidth = out_width;
    aptdst_img->ulheight = out_height;
    aptout_table->ulwidth = out_width;
    aptout_table->ulheight = out_height;
    aptout_table->ulx_start = 0;
    aptout_table->uly_start = 0;
    out_set_center(aptdst_img, aptout_table);
}

void out_set_2P_CM(mi_eptz_para *apteptz_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    int dst_img_width = apteptz_para->tconfig_para.out_width;
    int dst_img_height = apteptz_para->tconfig_para.out_height;
    int positive_start = -5, positive_end = 185;
    int negative_start = -365, negative_end = -175;
    int filp_state = 0;
    int temp;
    int view_index;

    *apulout_rot = apteptz_para->out_rot + apteptz_para->rotate;
    view_index = apteptz_para->view_index;
    if ((apteptz_para->theta_start <= positive_end && apteptz_para->theta_start >= positive_start && apteptz_para->theta_end <= positive_end && apteptz_para->theta_end >= positive_start)
        || (apteptz_para->theta_start <= negative_end && apteptz_para->theta_start >= negative_start && apteptz_para->theta_end <= negative_end && apteptz_para->theta_end >= negative_start))
    {
        filp_state = 1;
        *apulout_flip = 3;
    }
    else
    {
        *apulout_flip = 0;
    }
    if (filp_state)
    {
        if (apteptz_para->r_inside > apteptz_para->r_outside)
        {
            temp = apteptz_para->r_outside;
            apteptz_para->r_outside = apteptz_para->r_inside;
            apteptz_para->r_inside = temp;
        }
        if (apteptz_para->theta_start < apteptz_para->theta_end)
        {
            temp = apteptz_para->theta_end;
            apteptz_para->theta_end = apteptz_para->theta_start;
            apteptz_para->theta_start = temp;
        }
    }
    aptdst_img->ulwidth = dst_img_width;
    aptdst_img->ulheight = dst_img_height << 1;
    aptout_table->ulwidth = dst_img_width;
    aptout_table->ulheight = dst_img_height;
    if (view_index <= 0)
    {
        aptout_table->ulx_start = 0;
        aptout_table->uly_start = 0;
    }
    else
    {
        aptout_table->ulx_start = 0;
        aptout_table->uly_start = dst_img_height;
    }
    aptout_table->ulxc = aptout_table->ulwidth >> 1;
    aptout_table->ulyc = aptout_table->ulheight >> 1;
    aptdst_img->ulx_start = 0;
    aptdst_img->uly_start = 0;
    aptdst_img->ulxc = aptdst_img->ulwidth >> 1;
    aptdst_img->ulyc = aptdst_img->ulheight >> 1;
}

void out_set_2P_DM(mi_eptz_para *apteptz_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    int dst_img_width = apteptz_para->tconfig_para.out_width;
    int dst_img_height = apteptz_para->tconfig_para.out_height;
    int positive_start = 175, positive_end = 365;
    int negative_start = -185, negative_end = 5;
    int filp_state = 0;
    int temp;
    int view_index;

    *apulout_rot = apteptz_para->out_rot + apteptz_para->rotate;
    view_index = apteptz_para->view_index;
    if ((apteptz_para->theta_start <= positive_end && apteptz_para->theta_start >= positive_start && apteptz_para->theta_end <= positive_end && apteptz_para->theta_end >= positive_start)
        || (apteptz_para->theta_start <= negative_end && apteptz_para->theta_start >= negative_start && apteptz_para->theta_end <= negative_end && apteptz_para->theta_end >= negative_start))
    {
        filp_state = 1;
        *apulout_flip = 3;
    }
    else
    {
        *apulout_flip = 0;
    }
    if (filp_state)
    {
        if (apteptz_para->r_inside < apteptz_para->r_outside)
        {
            temp = apteptz_para->r_outside;
            apteptz_para->r_outside = apteptz_para->r_inside;
            apteptz_para->r_inside = temp;
        }
        if (apteptz_para->theta_start > apteptz_para->theta_end)
        {
            temp = apteptz_para->theta_end;
            apteptz_para->theta_end = apteptz_para->theta_start;
            apteptz_para->theta_start = temp;
        }
    }
    aptdst_img->ulwidth = dst_img_width;
    aptdst_img->ulheight = dst_img_height << 1;
    aptout_table->ulwidth = dst_img_width;
    aptout_table->ulheight = dst_img_height;
    if (view_index <= 0)
    {
        aptout_table->ulx_start = 0;
        aptout_table->uly_start = 0;
    }
    else
    {
        aptout_table->ulx_start = 0;
        aptout_table->uly_start = dst_img_height;
    }
    aptout_table->ulxc = aptout_table->ulwidth >> 1;
    aptout_table->ulyc = aptout_table->ulheight >> 1;
    aptdst_img->ulx_start = 0;
    aptdst_img->uly_start = 0;
    aptdst_img->ulxc = aptdst_img->ulwidth >> 1;
    aptdst_img->ulyc = aptdst_img->ulheight >> 1;
}

void out_set_CM_4R(mi_eptz_para *apteptz_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    int dst_img_width = apteptz_para->tconfig_para.out_width;
    int dst_img_height = apteptz_para->tconfig_para.out_height;
    int view_index = apteptz_para->view_index;

    if (apteptz_para->rotate >= 90 && apteptz_para->rotate <= 270)
    {
        *apulout_rot = apteptz_para->out_rot + 180;
        *apulout_flip = 3;
    }
    else
    {
        *apulout_rot = apteptz_para->out_rot;
        *apulout_flip = 0;
    }
    aptdst_img->ulwidth = dst_img_width << 1;
    aptdst_img->ulheight = dst_img_height << 1;
    aptout_table->ulwidth = dst_img_width;
    aptout_table->ulheight = dst_img_height;
    if (view_index == 2)
    {
        aptout_table->uly_start = dst_img_height;
        aptout_table->ulx_start = 0;
    }
    else if (view_index <= 0)
    {
        aptout_table->uly_start = 0;
        aptout_table->ulx_start = 0;
    }
    else if (view_index == 1)
    {
        aptout_table->uly_start = 0;
        aptout_table->ulx_start = dst_img_width;
    }
    else
    {
        aptout_table->uly_start = dst_img_height;
        aptout_table->ulx_start = dst_img_width;
    }
    aptout_table->ulxc = aptout_table->ulwidth >> 1;
    aptout_table->ulyc = aptout_table->ulheight >> 1;
    aptdst_img->ulx_start = 0;
    aptdst_img->uly_start = 0;
    aptdst_img->ulxc = aptdst_img->ulwidth >> 1;
    aptdst_img->ulyc = aptdst_img->ulheight >> 1;
}

void out_set_1R(mi_eptz_para *apteptz_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    int dst_img_width = apteptz_para->tconfig_para.out_width;
    int dst_img_height = apteptz_para->tconfig_para.out_height;
    int screen_width = apteptz_para->tconfig_para.screen_width;
    int screen_height = apteptz_para->tconfig_para.screen_height;

    if (screen_width == 0 && screen_height == 0)
    {
        screen_width = dst_img_width;
        screen_height = dst_img_height;
    }
    if (apteptz_para->rotate >= 90 && apteptz_para->rotate <= 270)
    {
        *apulout_rot = apteptz_para->out_rot + 180;
        *apulout_flip = 3;
    }
    else
    {
        *apulout_rot = apteptz_para->out_rot;
        *apulout_flip = 0;
    }
    aptdst_img->ulwidth = screen_width;
    aptdst_img->ulheight = screen_height;
    aptout_table->ulwidth = dst_img_width;
    aptout_table->ulheight = dst_img_height;
    aptout_table->ulx_start = apteptz_para->tconfig_para.out_x;
    aptout_table->uly_start = apteptz_para->tconfig_para.out_y;
    aptout_table->ulxc = aptout_table->ulwidth >> 1;
    aptout_table->ulyc = aptout_table->ulheight >> 1;
    aptdst_img->ulx_start = 0;
    aptdst_img->uly_start = 0;
    aptdst_img->ulxc = aptdst_img->ulwidth >> 1;
    aptdst_img->ulyc = aptdst_img->ulheight >> 1;
}

void out_set_WM_1R(mi_eptz_para *apteptz_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    int dst_img_width = apteptz_para->tconfig_para.out_width;
    int dst_img_height = apteptz_para->tconfig_para.out_height;
    int screen_width = apteptz_para->tconfig_para.screen_width;
    int screen_height = apteptz_para->tconfig_para.screen_height;

    if (screen_width == 0 && screen_height == 0)
    {
        screen_width = dst_img_width;
        screen_height = dst_img_height;
    }
    *apulout_rot = apteptz_para->out_rot + apteptz_para->rotate;
    *apulout_flip = 0;
    aptdst_img->ulwidth = screen_width;
    aptdst_img->ulheight = screen_height;
    aptout_table->ulwidth = dst_img_width;
    aptout_table->ulheight = dst_img_height;
    aptout_table->ulx_start = apteptz_para->tconfig_para.out_x;
    aptout_table->uly_start = apteptz_para->tconfig_para.out_y;
    aptout_table->ulxc = aptout_table->ulwidth >> 1;
    aptout_table->ulyc = aptout_table->ulheight >> 1;
    aptdst_img->ulx_start = 0;
    aptdst_img->uly_start = 0;
    aptdst_img->ulxc = aptdst_img->ulwidth >> 1;
    aptdst_img->ulyc = aptdst_img->ulheight >> 1;
}

int out_set_RSC(mi_eptz_para *apteptz_para, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    int dst_img_width = apteptz_para->tconfig_para.out_width;
    int dst_img_height = apteptz_para->tconfig_para.out_height;
    int region_x = apteptz_para->rsc_region.x;
    int region_y = apteptz_para->rsc_region.y;
    int region_w = apteptz_para->rsc_region.w;
    int region_h = apteptz_para->rsc_region.h;

    *apulout_flip = 0;
    aptdst_img->ulwidth = dst_img_width;
    aptdst_img->ulheight = dst_img_height;
    aptdst_img->ulx_start = 0;
    aptdst_img->uly_start = 0;
    aptdst_img->ulxc = aptdst_img->ulwidth >> 1;
    aptdst_img->ulyc = aptdst_img->ulheight >> 1;
    aptout_table->ulwidth = region_w;
    aptout_table->ulheight = region_h;
    aptout_table->ulx_start = region_x;
    aptout_table->uly_start = region_y;
    aptout_table->ulxc = aptdst_img->ulxc;
    aptout_table->ulyc = aptdst_img->ulyc;

    return 0;
}

void out_set_WM_4R(mi_eptz_para *apteptz_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    *apulout_rot = apteptz_para->rotate + apteptz_para->out_rot;
    *apulout_flip = 0;
    out_set_quad(apteptz_para, aptdst_img, aptout_table);
}

void out_set_bypass(mi_eptz_para *apteptz_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    mi_eptz_config_param *ptconfig = &apteptz_para->tconfig_para;
    unsigned int out_width = ptconfig->out_width;
    unsigned int out_height = ptconfig->out_height;
    unsigned int screen_width = ptconfig->screen_width;
    unsigned int screen_height = ptconfig->screen_height;

    if (screen_width == 0 && screen_height == 0)
    {
        screen_width = out_width << 1;
        screen_height = out_height << 1;
        if (apteptz_para->view_index == 1)
        {
            aptout_table->ulx_start = screen_width;
            aptout_table->uly_start = 0;
        }
        else if (apteptz_para->view_index == 2)
        {
            aptout_table->ulx_start = 0;
            aptout_table->uly_start = screen_height;
        }
        else if (apteptz_para->view_index >= 3)
        {
            aptout_table->ulx_start = screen_width;
            aptout_table->uly_start = screen_height;
        }
        else
        {
            aptout_table->ulx_start = 0;
            aptout_table->uly_start = 0;
        }
    }
    else
    {
        aptout_table->ulx_start = ptconfig->out_x;
        aptout_table->uly_start = ptconfig->out_y;
    }
    *apulout_rot = apteptz_para->out_rot;
    *apulout_flip = 0;
    aptdst_img->ulwidth = screen_width;
    aptdst_img->ulheight = screen_height;
    aptout_table->ulwidth = out_width;
    aptout_table->ulheight = out_height;
    out_set_center(aptdst_img, aptout_table);
}

void out_set_cylinder(mi_eptz_para *aptepr_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    int dst_img_width = aptepr_para->tconfig_para.out_width;
    int dst_img_height = aptepr_para->tconfig_para.out_height;
    int screen_width = aptepr_para->tconfig_para.screen_width;
    int screen_height = aptepr_para->tconfig_para.screen_height;

    if (screen_width == 0 && screen_height == 0)
    {
        screen_width = dst_img_width;
        screen_height = dst_img_height;
    }
    *apulout_flip = 0;
    aptout_table->ulwidth = dst_img_width;
    aptout_table->ulheight = dst_img_height;
    aptout_table->ulx_start = aptepr_para->tconfig_para.out_x;
    aptout_table->uly_start = aptepr_para->tconfig_para.out_y;
    aptout_table->ulxc = aptout_table->ulwidth >> 1;
    aptout_table->ulyc = aptout_table->ulheight >> 1;
    aptdst_img->ulwidth = screen_width;
    aptdst_img->ulheight = screen_height;
    aptdst_img->ulx_start = 0;
    aptdst_img->uly_start = 0;
    aptdst_img->ulxc = aptdst_img->ulwidth >> 1;
    aptdst_img->ulyc = aptdst_img->ulheight >> 1;
}

void out_set_stitch(mi_eptz_para *aptepr_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    int dst_img_width = aptepr_para->tconfig_para.out_width;
    int dst_img_height = aptepr_para->tconfig_para.out_height;

    *apulout_flip = 0;
    aptout_table->ulwidth = dst_img_width;
    aptout_table->ulheight = dst_img_height;
    aptout_table->ulx_start = 0;
    aptout_table->uly_start = 0;
    aptout_table->ulxc = aptout_table->ulwidth >> 1;
    aptout_table->ulyc = aptout_table->ulheight >> 1;
    aptdst_img->ulwidth = dst_img_width;
    aptdst_img->ulheight = dst_img_height;
    aptdst_img->ulx_start = 0;
    aptdst_img->uly_start = 0;
    aptdst_img->ulxc = aptdst_img->ulwidth >> 1;
    aptdst_img->ulyc = aptdst_img->ulheight >> 1;
}

void out_set_projective(mi_eptz_para *apteptz_para, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    int dst_img_width = apteptz_para->tconfig_para.out_width;
    int dst_img_height = apteptz_para->tconfig_para.out_height;
    int screen_width = apteptz_para->tconfig_para.screen_width;
    int screen_height = apteptz_para->tconfig_para.screen_height;

    if (screen_width == 0 && screen_height == 0)
    {
        screen_width = dst_img_width;
        screen_height = dst_img_height;
    }
    *apulout_flip = 0;
    aptout_table->ulwidth = dst_img_width;
    aptout_table->ulheight = dst_img_height;
    aptout_table->ulx_start = apteptz_para->tconfig_para.out_x;
    aptout_table->uly_start = apteptz_para->tconfig_para.out_y;
    aptout_table->ulxc = aptout_table->ulwidth >> 1;
    aptout_table->ulyc = aptout_table->ulheight >> 1;
    aptdst_img->ulwidth = screen_width;
    aptdst_img->ulheight = screen_height;
    aptdst_img->ulx_start = 0;
    aptdst_img->uly_start = 0;
    aptdst_img->ulxc = aptdst_img->ulwidth >> 1;
    aptdst_img->ulyc = aptdst_img->ulheight >> 1;
}
