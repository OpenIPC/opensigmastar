#include "out_set.h"

void out_set_1P_CM(mi_eptz_para *apteptz_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    int dst_img_width = apteptz_para->ptconfig_para->out_width;
    int dst_img_height = apteptz_para->ptconfig_para->out_height;

    *apulout_flip = 0;
    aptdst_img->ulwidth = dst_img_width;
    aptdst_img->ulheight = dst_img_height;
    aptout_table->ulwidth = dst_img_width;
    aptout_table->ulheight = dst_img_height;
    aptout_table->ulx_start = 0;
    aptout_table->uly_start = 0;
    aptout_table->ulxc = aptout_table->ulwidth >> 1;
    aptout_table->ulyc = aptout_table->ulheight >> 1;
    aptdst_img->ulx_start = 0;
    aptdst_img->uly_start = 0;
    aptdst_img->ulxc = aptdst_img->ulwidth >> 1;
    aptdst_img->ulyc = aptdst_img->ulheight >> 1;
}

void out_set_1P_WM(mi_eptz_para *aptepr_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    int dst_img_width = aptepr_para->ptconfig_para->out_width;
    int dst_img_height = aptepr_para->ptconfig_para->out_height;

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

void out_set_map2bin(mi_eptz_para *apteptz_para, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    int dst_img_width = apteptz_para->ptconfig_para->out_width;
    int dst_img_height = apteptz_para->ptconfig_para->out_height;

    *apulout_flip = 0;
    aptdst_img->ulwidth = dst_img_width;
    aptdst_img->ulheight = dst_img_height;
    aptout_table->ulwidth = dst_img_width;
    aptout_table->ulheight = dst_img_height;
    aptout_table->ulx_start = 0;
    aptout_table->uly_start = 0;
    aptout_table->ulxc = aptout_table->ulwidth >> 1;
    aptout_table->ulyc = aptout_table->ulheight >> 1;
    aptdst_img->ulx_start = 0;
    aptdst_img->uly_start = 0;
    aptdst_img->ulxc = aptdst_img->ulwidth >> 1;
    aptdst_img->ulyc = aptdst_img->ulheight >> 1;
}

void out_set_2P_CM(mi_eptz_para *apteptz_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    int dst_img_width = apteptz_para->ptconfig_para->out_width;
    int dst_img_height = apteptz_para->ptconfig_para->out_height;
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
    int dst_img_width = apteptz_para->ptconfig_para->out_width;
    int dst_img_height = apteptz_para->ptconfig_para->out_height;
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
    int dst_img_width = apteptz_para->ptconfig_para->out_width;
    int dst_img_height = apteptz_para->ptconfig_para->out_height;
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
    int dst_img_width = apteptz_para->ptconfig_para->out_width;
    int dst_img_height = apteptz_para->ptconfig_para->out_height;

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
    aptdst_img->ulwidth = dst_img_width;
    aptdst_img->ulheight = dst_img_height;
    aptout_table->ulwidth = dst_img_width;
    aptout_table->ulheight = dst_img_height;
    aptout_table->ulx_start = 0;
    aptout_table->uly_start = 0;
    aptout_table->ulxc = aptout_table->ulwidth >> 1;
    aptout_table->ulyc = aptout_table->ulheight >> 1;
    aptdst_img->ulx_start = 0;
    aptdst_img->uly_start = 0;
    aptdst_img->ulxc = aptdst_img->ulwidth >> 1;
    aptdst_img->ulyc = aptdst_img->ulheight >> 1;
}

void out_set_WM_1R(mi_eptz_para *apteptz_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    int dst_img_width = apteptz_para->ptconfig_para->out_width;
    int dst_img_height = apteptz_para->ptconfig_para->out_height;

    *apulout_rot = apteptz_para->out_rot + apteptz_para->rotate;
    *apulout_flip = 0;
    aptdst_img->ulwidth = dst_img_width;
    aptdst_img->ulheight = dst_img_height;
    aptout_table->ulwidth = dst_img_width;
    aptout_table->ulheight = dst_img_height;
    aptout_table->ulx_start = 0;
    aptout_table->uly_start = 0;
    aptout_table->ulxc = aptout_table->ulwidth >> 1;
    aptout_table->ulyc = aptout_table->ulheight >> 1;
    aptdst_img->ulx_start = 0;
    aptdst_img->uly_start = 0;
    aptdst_img->ulxc = aptdst_img->ulwidth >> 1;
    aptdst_img->ulyc = aptdst_img->ulheight >> 1;
}

void out_set_RSC(mi_eptz_para *apteptz_para, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    int dst_img_width = apteptz_para->ptconfig_para->out_width;
    int dst_img_height = apteptz_para->ptconfig_para->out_height;

    *apulout_flip = 0;
    aptdst_img->ulwidth = dst_img_width;
    aptdst_img->ulheight = dst_img_height;
    aptout_table->ulwidth = dst_img_width;
    aptout_table->ulheight = dst_img_height;
    aptout_table->ulx_start = 0;
    aptout_table->uly_start = 0;
    aptout_table->ulxc = aptout_table->ulwidth >> 1;
    aptout_table->ulyc = aptout_table->ulheight >> 1;
    aptdst_img->ulx_start = 0;
    aptdst_img->uly_start = 0;
    aptdst_img->ulxc = aptdst_img->ulwidth >> 1;
    aptdst_img->ulyc = aptdst_img->ulheight >> 1;
}

void out_set_WM_4R(mi_eptz_para *apteptz_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    int dst_img_width = apteptz_para->ptconfig_para->out_width;
    int dst_img_height = apteptz_para->ptconfig_para->out_height;
    int view_index;

    *apulout_rot = apteptz_para->out_rot + apteptz_para->rotate;
    *apulout_flip = 0;
    view_index = apteptz_para->view_index;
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

void out_set_bypass(mi_eptz_para *apteptz_para, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    int dst_img_width = apteptz_para->ptconfig_para->out_width;
    int dst_img_height = apteptz_para->ptconfig_para->out_height;
    int view_index;

    *apulout_flip = 0;
    view_index = apteptz_para->view_index;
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

void out_set_cylinder(mi_eptz_para *aptepr_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    int dst_img_width = aptepr_para->ptconfig_para->out_width;
    int dst_img_height = aptepr_para->ptconfig_para->out_height;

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

void out_set_stitch(mi_eptz_para *aptepr_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    int dst_img_width = aptepr_para->ptconfig_para->out_width;
    int dst_img_height = aptepr_para->ptconfig_para->out_height;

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
