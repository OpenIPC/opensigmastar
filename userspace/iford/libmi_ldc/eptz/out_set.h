#ifndef _OUT_SET_H_
#define _OUT_SET_H_

#include "eptz.h"

void out_set_1P_CM(mi_eptz_para *apteptz_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table);

void out_set_1P_WM(mi_eptz_para *aptepr_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table);

void out_set_map2bin(mi_eptz_para *apteptz_para, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table);

void out_set_2P_CM(mi_eptz_para *apteptz_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table);

void out_set_2P_DM(mi_eptz_para *apteptz_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table);

void out_set_CM_4R(mi_eptz_para *apteptz_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table);

void out_set_1R(mi_eptz_para *apteptz_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table);

void out_set_WM_1R(mi_eptz_para *apteptz_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table);

int out_set_RSC(mi_eptz_para *apteptz_para, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table);

void out_set_WM_4R(mi_eptz_para *apteptz_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table);

void out_set_bypass(mi_eptz_para *apteptz_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table);

void out_set_cylinder(mi_eptz_para *aptepr_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table);

void out_set_stitch(mi_eptz_para *aptepr_para, unsigned int *apulout_rot, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table);

void out_set_projective(mi_eptz_para *apteptz_para, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table);

void out_set_doorbell(mi_eptz_para *apteptz_para, unsigned int *apulout_flip, eptz_image_data *aptdst_img, eptz_image_data *aptout_table);

#endif
