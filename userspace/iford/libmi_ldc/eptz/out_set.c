#include "out_set.h"

void out_set_1P_CM(mi_eptz_para *apteptz_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    int out_width = 0;
    int out_height = 0;
    int out_width2 = 0;
    int out_height2 = 0;
    int out_x = 0;
    int out_y = 0;

    if (!apteptz_para->tconfig_para.screen_width && !apteptz_para->tconfig_para.screen_height)
    {
        out_width = apteptz_para->tconfig_para.out_width;
        out_height = apteptz_para->tconfig_para.out_height;
    }
    else
    {
        out_width = apteptz_para->tconfig_para.screen_width;
        out_height = apteptz_para->tconfig_para.screen_height;
    }
    out_width2 = apteptz_para->tconfig_para.out_width;
    out_height2 = apteptz_para->tconfig_para.out_height;
    out_x = apteptz_para->tconfig_para.out_x;
    out_y = apteptz_para->tconfig_para.out_y;
    aptdst_img->ulwidth = out_width;
    aptdst_img->ulheight = out_height;
    aptout_table->ulwidth = out_width2;
    aptout_table->ulheight = out_height2;
    aptout_table->ulx_start = out_x;
    aptout_table->uly_start = out_y;
    aptout_table->ulxc = aptout_table->ulwidth >> 1;
    aptout_table->ulyc = aptout_table->ulheight >> 1;
    aptdst_img->ulx_start = 0;
    aptdst_img->uly_start = 0;
    aptdst_img->ulxc = aptdst_img->ulwidth >> 1;
    aptdst_img->ulyc = aptdst_img->ulheight >> 1;
}

void out_set_1P_WM(mi_eptz_para *aptepr_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    int out_width = 0;
    int out_height = 0;
    int out_width2 = 0;
    int out_height2 = 0;
    int out_x = 0;
    int out_y = 0;

    if (!aptepr_para->tconfig_para.screen_width && !aptepr_para->tconfig_para.screen_height)
    {
        out_width = aptepr_para->tconfig_para.out_width;
        out_height = aptepr_para->tconfig_para.out_height;
    }
    else
    {
        out_width = aptepr_para->tconfig_para.screen_width;
        out_height = aptepr_para->tconfig_para.screen_height;
    }
    out_width2 = aptepr_para->tconfig_para.out_width;
    out_height2 = aptepr_para->tconfig_para.out_height;
    out_x = aptepr_para->tconfig_para.out_x;
    out_y = aptepr_para->tconfig_para.out_y;
    aptout_table->ulwidth = out_width2;
    aptout_table->ulheight = out_height2;
    aptout_table->ulx_start = out_x;
    aptout_table->uly_start = out_y;
    aptout_table->ulxc = aptout_table->ulwidth >> 1;
    aptout_table->ulyc = aptout_table->ulheight >> 1;
    aptdst_img->ulwidth = out_width;
    aptdst_img->ulheight = out_height;
    aptdst_img->ulx_start = 0;
    aptdst_img->uly_start = 0;
    aptdst_img->ulxc = aptdst_img->ulwidth >> 1;
    aptdst_img->ulyc = aptdst_img->ulheight >> 1;
}

void out_set_map2bin(mi_eptz_para *apteptz_para, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    int out_width = 0;
    int out_height = 0;
    int out_width2 = 0;
    int out_height2 = 0;
    int out_x = 0;
    int out_y = 0;

    if (!apteptz_para->tconfig_para.screen_width && !apteptz_para->tconfig_para.screen_height)
    {
        out_width = apteptz_para->tconfig_para.out_width;
        out_height = apteptz_para->tconfig_para.out_height;
    }
    else
    {
        out_width = apteptz_para->tconfig_para.screen_width;
        out_height = apteptz_para->tconfig_para.screen_height;
    }
    out_width2 = apteptz_para->tconfig_para.out_width;
    out_height2 = apteptz_para->tconfig_para.out_height;
    out_x = apteptz_para->tconfig_para.out_x;
    out_y = apteptz_para->tconfig_para.out_y;
    aptdst_img->ulwidth = out_width;
    aptdst_img->ulheight = out_height;
    aptout_table->ulwidth = out_width2;
    aptout_table->ulheight = out_height2;
    aptout_table->ulx_start = out_x;
    aptout_table->uly_start = out_y;
    aptout_table->ulxc = aptout_table->ulwidth >> 1;
    aptout_table->ulyc = aptout_table->ulheight >> 1;
    aptdst_img->ulx_start = 0;
    aptdst_img->uly_start = 0;
    aptdst_img->ulxc = aptdst_img->ulwidth >> 1;
    aptdst_img->ulyc = aptdst_img->ulheight >> 1;
}

void out_set_2P_CM(mi_eptz_para *apteptz_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    int out_width = apteptz_para->tconfig_para.out_width;
    int out_height = apteptz_para->tconfig_para.out_height;
    int view_index;

    *apulout_rot = apteptz_para->out_rot + apteptz_para->rotate;
    view_index = apteptz_para->view_index;
    aptdst_img->ulwidth = out_width;
    aptdst_img->ulheight = out_height * 2;
    aptout_table->ulwidth = out_width;
    aptout_table->ulheight = out_height;
    view_index = view_index < 1 ? view_index : 1;
    switch (view_index)
    {
    case 0:
        aptout_table->ulx_start = 0;
        aptout_table->uly_start = 0;
        break;
    case 1:
        aptout_table->ulx_start = 0;
        aptout_table->uly_start = out_height;
        break;
    default:
        aptout_table->ulx_start = 0;
        aptout_table->uly_start = 0;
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
    int out_width = apteptz_para->tconfig_para.out_width;
    int out_height = apteptz_para->tconfig_para.out_height;
    int view_index;

    *apulout_rot = apteptz_para->out_rot + apteptz_para->rotate;
    view_index = apteptz_para->view_index;
    aptdst_img->ulwidth = out_width;
    aptdst_img->ulheight = out_height * 2;
    aptout_table->ulwidth = out_width;
    aptout_table->ulheight = out_height;
    view_index = view_index < 1 ? view_index : 1;
    switch (view_index)
    {
    case 0:
        aptout_table->ulx_start = 0;
        aptout_table->uly_start = 0;
        break;
    case 1:
        aptout_table->ulx_start = 0;
        aptout_table->uly_start = out_height;
        break;
    default:
        aptout_table->ulx_start = 0;
        aptout_table->uly_start = 0;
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
    int out_width = apteptz_para->tconfig_para.out_width;
    int out_height = apteptz_para->tconfig_para.out_height;
    int view_index = apteptz_para->view_index;

    *apulout_rot = apteptz_para->out_rot;
    aptdst_img->ulwidth = out_width * 2;
    aptdst_img->ulheight = out_height * 2;
    aptout_table->ulwidth = out_width;
    aptout_table->ulheight = out_height;
    view_index = view_index < 3 ? view_index : 3;
    switch (view_index)
    {
    case 0:
        aptout_table->ulx_start = 0;
        aptout_table->uly_start = 0;
        break;
    case 1:
        aptout_table->ulx_start = out_width;
        aptout_table->uly_start = 0;
        break;
    case 2:
        aptout_table->ulx_start = 0;
        aptout_table->uly_start = out_height;
        break;
    case 3:
        aptout_table->ulx_start = out_width;
        aptout_table->uly_start = out_height;
        break;
    default:
        aptout_table->ulx_start = 0;
        aptout_table->uly_start = 0;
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
    int out_width = 0;
    int out_height = 0;
    int out_width2 = 0;
    int out_height2 = 0;
    int out_x = 0;
    int out_y = 0;

    if (!apteptz_para->tconfig_para.screen_width && !apteptz_para->tconfig_para.screen_height)
    {
        out_width = apteptz_para->tconfig_para.out_width;
        out_height = apteptz_para->tconfig_para.out_height;
    }
    else
    {
        out_width = apteptz_para->tconfig_para.screen_width;
        out_height = apteptz_para->tconfig_para.screen_height;
    }
    out_width2 = apteptz_para->tconfig_para.out_width;
    out_height2 = apteptz_para->tconfig_para.out_height;
    out_x = apteptz_para->tconfig_para.out_x;
    out_y = apteptz_para->tconfig_para.out_y;
    *apulout_rot = apteptz_para->out_rot;
    aptdst_img->ulwidth = out_width;
    aptdst_img->ulheight = out_height;
    aptout_table->ulwidth = out_width2;
    aptout_table->ulheight = out_height2;
    aptout_table->ulx_start = out_x;
    aptout_table->uly_start = out_y;
    aptout_table->ulxc = aptout_table->ulwidth >> 1;
    aptout_table->ulyc = aptout_table->ulheight >> 1;
    aptdst_img->ulx_start = 0;
    aptdst_img->uly_start = 0;
    aptdst_img->ulxc = aptdst_img->ulwidth >> 1;
    aptdst_img->ulyc = aptdst_img->ulheight >> 1;
}

void out_set_WM_1R(mi_eptz_para *apteptz_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    int out_width = 0;
    int out_height = 0;
    int out_width2 = 0;
    int out_height2 = 0;
    int out_x = 0;
    int out_y = 0;

    if (!apteptz_para->tconfig_para.screen_width && !apteptz_para->tconfig_para.screen_height)
    {
        out_width = apteptz_para->tconfig_para.out_width;
        out_height = apteptz_para->tconfig_para.out_height;
    }
    else
    {
        out_width = apteptz_para->tconfig_para.screen_width;
        out_height = apteptz_para->tconfig_para.screen_height;
    }
    out_width2 = apteptz_para->tconfig_para.out_width;
    out_height2 = apteptz_para->tconfig_para.out_height;
    out_x = apteptz_para->tconfig_para.out_x;
    out_y = apteptz_para->tconfig_para.out_y;
    *apulout_rot = apteptz_para->out_rot + apteptz_para->rotate;
    aptout_table->ulx_start = out_x;
    aptout_table->uly_start = out_y;
    aptout_table->ulwidth = out_width2;
    aptout_table->ulheight = out_height2;
    aptout_table->ulxc = aptout_table->ulwidth >> 1;
    aptout_table->ulyc = aptout_table->ulheight >> 1;
    aptdst_img->ulx_start = 0;
    aptdst_img->uly_start = 0;
    aptdst_img->ulwidth = out_width;
    aptdst_img->ulheight = out_height;
    aptdst_img->ulxc = aptdst_img->ulwidth >> 1;
    aptdst_img->ulyc = aptdst_img->ulheight >> 1;
}

int out_set_RSC(mi_eptz_para *apteptz_para, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    int ret = 0;
    int out_width = 0;
    int out_height = 0;
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;

    out_width = apteptz_para->tconfig_para.out_width;
    out_height = apteptz_para->tconfig_para.out_height;
    x = apteptz_para->rsc_region.x;
    y = apteptz_para->rsc_region.y;
    w = apteptz_para->rsc_region.w;
    h = apteptz_para->rsc_region.h;
    aptdst_img->ulx_start = 0;
    aptdst_img->uly_start = 0;
    aptdst_img->ulwidth = out_width;
    aptdst_img->ulheight = out_height;
    aptdst_img->ulxc = aptdst_img->ulwidth >> 1;
    aptdst_img->ulyc = aptdst_img->ulheight >> 1;
    aptout_table->ulx_start = x;
    aptout_table->uly_start = y;
    aptout_table->ulwidth = w;
    aptout_table->ulheight = h;
    aptout_table->ulxc = aptdst_img->ulxc;
    aptout_table->ulyc = aptdst_img->ulyc;
    return ret;
}

void out_set_WM_4R(mi_eptz_para *apteptz_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    int out_width = apteptz_para->tconfig_para.out_width;
    int out_height = apteptz_para->tconfig_para.out_height;
    int view_index;

    *apulout_rot = apteptz_para->out_rot + apteptz_para->rotate;
    view_index = apteptz_para->view_index;
    aptdst_img->ulwidth = out_width * 2;
    aptdst_img->ulheight = out_height * 2;
    aptout_table->ulwidth = out_width;
    aptout_table->ulheight = out_height;
    view_index = view_index < 3 ? view_index : 3;
    switch (view_index)
    {
    case 0:
        aptout_table->ulx_start = 0;
        aptout_table->uly_start = 0;
        break;
    case 1:
        aptout_table->ulx_start = out_width;
        aptout_table->uly_start = 0;
        break;
    case 2:
        aptout_table->ulx_start = 0;
        aptout_table->uly_start = out_height;
        break;
    case 3:
        aptout_table->ulx_start = out_width;
        aptout_table->uly_start = out_height;
        break;
    default:
        aptout_table->ulx_start = 0;
        aptout_table->uly_start = 0;
    }
    aptout_table->ulxc = aptout_table->ulwidth >> 1;
    aptout_table->ulyc = aptout_table->ulheight >> 1;
    aptdst_img->ulx_start = 0;
    aptdst_img->uly_start = 0;
    aptdst_img->ulxc = aptdst_img->ulwidth >> 1;
    aptdst_img->ulyc = aptdst_img->ulheight >> 1;
}

void out_set_bypass(mi_eptz_para *apteptz_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    int screen_width = 0;
    int screen_height = 0;
    int out_width = 0;
    int out_height = 0;
    int view_index = apteptz_para->view_index;

    if (!apteptz_para->tconfig_para.screen_width && !apteptz_para->tconfig_para.screen_height)
    {
        screen_width = apteptz_para->tconfig_para.out_width * 2;
        screen_height = apteptz_para->tconfig_para.out_height * 2;
        view_index = view_index < 3 ? view_index : 3;
        switch (view_index)
        {
        case 0:
            aptout_table->ulx_start = 0;
            aptout_table->uly_start = 0;
            break;
        case 1:
            aptout_table->ulx_start = screen_width;
            aptout_table->uly_start = 0;
            break;
        case 2:
            aptout_table->ulx_start = 0;
            aptout_table->uly_start = screen_height;
            break;
        case 3:
            aptout_table->ulx_start = screen_width;
            aptout_table->uly_start = screen_height;
            break;
        default:
            aptout_table->ulx_start = 0;
            aptout_table->uly_start = 0;
        }
    }
    else
    {
        screen_width = apteptz_para->tconfig_para.screen_width;
        screen_height = apteptz_para->tconfig_para.screen_height;
        aptout_table->ulx_start = apteptz_para->tconfig_para.out_x;
        aptout_table->uly_start = apteptz_para->tconfig_para.out_y;
    }
    out_width = apteptz_para->tconfig_para.out_width;
    out_height = apteptz_para->tconfig_para.out_height;
    *apulout_rot = apteptz_para->out_rot;
    aptdst_img->ulwidth = screen_width;
    aptdst_img->ulheight = screen_height;
    aptout_table->ulwidth = out_width;
    aptout_table->ulheight = out_height;
    aptout_table->ulxc = aptout_table->ulwidth >> 1;
    aptout_table->ulyc = aptout_table->ulheight >> 1;
    aptdst_img->ulx_start = 0;
    aptdst_img->uly_start = 0;
    aptdst_img->ulxc = aptdst_img->ulwidth >> 1;
    aptdst_img->ulyc = aptdst_img->ulheight >> 1;
}

void out_set_cylinder(mi_eptz_para *aptepr_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    int out_width = 0;
    int out_height = 0;
    int out_width2 = 0;
    int out_height2 = 0;
    int out_x = 0;
    int out_y = 0;

    if (!aptepr_para->tconfig_para.screen_width && !aptepr_para->tconfig_para.screen_height)
    {
        out_width = aptepr_para->tconfig_para.out_width;
        out_height = aptepr_para->tconfig_para.out_height;
    }
    else
    {
        out_width = aptepr_para->tconfig_para.screen_width;
        out_height = aptepr_para->tconfig_para.screen_height;
    }
    out_width2 = aptepr_para->tconfig_para.out_width;
    out_height2 = aptepr_para->tconfig_para.out_height;
    out_x = aptepr_para->tconfig_para.out_x;
    out_y = aptepr_para->tconfig_para.out_y;
    aptout_table->ulwidth = out_width2;
    aptout_table->ulheight = out_height2;
    aptout_table->ulx_start = out_x;
    aptout_table->uly_start = out_y;
    aptout_table->ulxc = aptout_table->ulwidth >> 1;
    aptout_table->ulyc = aptout_table->ulheight >> 1;
    aptdst_img->ulwidth = out_width;
    aptdst_img->ulheight = out_height;
    aptdst_img->ulx_start = 0;
    aptdst_img->uly_start = 0;
    aptdst_img->ulxc = aptdst_img->ulwidth >> 1;
    aptdst_img->ulyc = aptdst_img->ulheight >> 1;
}

void out_set_stitch(mi_eptz_para *aptepr_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    int out_width = aptepr_para->tconfig_para.out_width;
    int out_height = aptepr_para->tconfig_para.out_height;

    aptout_table->ulwidth = out_width;
    aptout_table->ulheight = out_height;
    aptout_table->ulx_start = 0;
    aptout_table->uly_start = 0;
    aptout_table->ulxc = aptout_table->ulwidth >> 1;
    aptout_table->ulyc = aptout_table->ulheight >> 1;
    aptdst_img->ulwidth = out_width;
    aptdst_img->ulheight = out_height;
    aptdst_img->ulx_start = 0;
    aptdst_img->uly_start = 0;
    aptdst_img->ulxc = aptdst_img->ulwidth >> 1;
    aptdst_img->ulyc = aptdst_img->ulheight >> 1;
}

void out_set_projective(mi_eptz_para *apteptz_para, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    int out_width = 0;
    int out_height = 0;
    int out_width2 = 0;
    int out_height2 = 0;
    int out_x = 0;
    int out_y = 0;

    if (!apteptz_para->tconfig_para.screen_width && !apteptz_para->tconfig_para.screen_height)
    {
        out_width = apteptz_para->tconfig_para.out_width;
        out_height = apteptz_para->tconfig_para.out_height;
    }
    else
    {
        out_width = apteptz_para->tconfig_para.screen_width;
        out_height = apteptz_para->tconfig_para.screen_height;
    }
    out_width2 = apteptz_para->tconfig_para.out_width;
    out_height2 = apteptz_para->tconfig_para.out_height;
    out_x = apteptz_para->tconfig_para.out_x;
    out_y = apteptz_para->tconfig_para.out_y;
    aptout_table->ulwidth = out_width2;
    aptout_table->ulheight = out_height2;
    aptout_table->ulx_start = out_x;
    aptout_table->uly_start = out_y;
    aptout_table->ulxc = aptout_table->ulwidth >> 1;
    aptout_table->ulyc = aptout_table->ulheight >> 1;
    aptdst_img->ulwidth = out_width;
    aptdst_img->ulheight = out_height;
    aptdst_img->ulx_start = 0;
    aptdst_img->uly_start = 0;
    aptdst_img->ulxc = aptdst_img->ulwidth >> 1;
    aptdst_img->ulyc = aptdst_img->ulheight >> 1;
}

void out_set_doorbell(mi_eptz_para *apteptz_para, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table)
{
    int out_width = 0;
    int out_height = 0;
    int out_width2 = 0;
    int out_height2 = 0;
    int out_x = 0;
    int out_y = 0;

    if (!apteptz_para->tconfig_para.screen_width && !apteptz_para->tconfig_para.screen_height)
    {
        out_width = apteptz_para->tconfig_para.out_width;
        out_height = apteptz_para->tconfig_para.out_height;
    }
    else
    {
        out_width = apteptz_para->tconfig_para.screen_width;
        out_height = apteptz_para->tconfig_para.screen_height;
    }
    out_width2 = apteptz_para->tconfig_para.out_width;
    out_height2 = apteptz_para->tconfig_para.out_height;
    out_x = apteptz_para->tconfig_para.out_x;
    out_y = apteptz_para->tconfig_para.out_y;
    aptout_table->ulx_start = out_x;
    aptout_table->uly_start = out_y;
    aptout_table->ulwidth = out_width2;
    aptout_table->ulheight = out_height2;
    aptout_table->ulxc = aptout_table->ulwidth >> 1;
    aptout_table->ulyc = aptout_table->ulheight >> 1;
    aptdst_img->ulx_start = 0;
    aptdst_img->uly_start = 0;
    aptdst_img->ulwidth = out_width;
    aptdst_img->ulheight = out_height;
    aptdst_img->ulxc = aptdst_img->ulwidth >> 1;
    aptdst_img->ulyc = aptdst_img->ulheight >> 1;
}
