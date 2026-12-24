#include <math.h>
#include <stdio.h>
#include "cosine_lut.h"
#include "mi_eptz.h"
#include "world2cam.h"

#define WORLD2CAM_TRDU_NUM 10241

int world2cam_init_trdu(char *trdu_path, LDCcurve *atrdu)
{
    int err_state = MI_EPTZ_ERR_NONE;
    int map_index = 0;
    int curve_num = 0;
    int table_precision = 0;
    int table_size = 0;
    float rdu_end = 0.0f;
    float tru_step_inv;
    int i, k;
    unsigned short *pu16map;
    unsigned short *pu16table;
    FILE *pfile;

    pfile = fopen(trdu_path, "rb");
    if (pfile == NULL)
    {
        printf("ERROR: can't open rd/ru bin file\n");
        return MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;
    }
    fread(&curve_num, sizeof(int), 1, pfile);
    if (curve_num < 0 || curve_num > (int)(sizeof(atrdu->tsize) / sizeof(atrdu->tsize[0])))
    {
        printf("ERROR: wrong curve number in rd/ru bin file\n");
        fclose(pfile);
        return MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;
    }
    atrdu->tnum = curve_num;
    for (i = 0; i < curve_num; i++)
    {
        fread(&table_precision, sizeof(int), 1, pfile);
        atrdu->tprecision[i] = table_precision;
    }
    for (i = 0; i < curve_num; i++)
    {
        fread(&rdu_end, sizeof(float), 1, pfile);
        atrdu->tend[i] = rdu_end;
    }
    fread(&rdu_end, sizeof(float), 1, pfile);
    atrdu->tend[i] = rdu_end;
    for (i = 0; i < curve_num; i++)
    {
        tru_step_inv = atrdu->tprecision[i] / (atrdu->tend[i + 1] - atrdu->tend[i]);
        atrdu->tru_step_inv[i] = tru_step_inv;
    }
    pu16map = atrdu->ptmap;
    for (i = 0; i < curve_num; i++)
    {
        fread(&table_size, sizeof(int), 1, pfile);
        if (table_size < 0 || table_size > WORLD2CAM_TRDU_NUM - map_index)
        {
            printf("ERROR: wrong table size in rd/ru bin file\n");
            fclose(pfile);
            return MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;
        }
        atrdu->tsize[i] = table_size;
        pu16table = pu16map + map_index;
        atrdu->rdru_mapping[i] = pu16table;
        for (k = 0; k < table_size; k++)
        {
            fread(&pu16table[k], sizeof(unsigned short), 1, pfile);
        }
        map_index += table_size;
    }
    fclose(pfile);

    return err_state;
}

int world2cam_init(world2cam *world2cam_data, file_path_data *aptfile_path, int alin_xc, int alin_yc, int alin_fisheye_radius, int alin_xc_offset, int alin_yc_offset)
{
    int err_state = MI_EPTZ_ERR_NONE;
    FILE *pfile;
    char *tpoly_path = aptfile_path->tpoly_path;
    char *trdu0to180_path = aptfile_path->trdu0to180_path;
    char *trdu180to220_path = aptfile_path->trdu180to220_path;

    world2cam_data->infinite_r = 0xffffffff;
    pfile = fopen(tpoly_path, "rb");
    if (pfile == NULL)
    {
        printf("ERROR: can't open poly bin file\n");
        return MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;
    }
    fread(&world2cam_data->ldc_poly.src_img_width, sizeof(int), 1, pfile);
    fread(&world2cam_data->ldc_poly.src_img_height, sizeof(int), 1, pfile);
    fread(&world2cam_data->ldc_poly.ru180, sizeof(float), 1, pfile);
    fread(&world2cam_data->ldc_poly.rd180, sizeof(float), 1, pfile);
    fread(&world2cam_data->ldc_poly.rumax, sizeof(float), 1, pfile);
    fread(&world2cam_data->ldc_poly.rdmax, sizeof(float), 1, pfile);
    fread(&world2cam_data->ldc_poly.fov, sizeof(float), 1, pfile);
    fclose(pfile);
    world2cam_data->ldc_poly.inv_ru180 = 1.0f / world2cam_data->ldc_poly.ru180;
    if (alin_xc == -1 && alin_yc == -1)
    {
        world2cam_data->ldc_poly.src_img_xc = world2cam_data->ldc_poly.src_img_width / 2 + alin_xc_offset;
        world2cam_data->ldc_poly.src_img_yc = world2cam_data->ldc_poly.src_img_height / 2 + alin_yc_offset;
    }
    else
    {
        world2cam_data->ldc_poly.src_img_xc = alin_xc;
        world2cam_data->ldc_poly.src_img_yc = alin_yc;
    }
    world2cam_data->ldc_poly.radius = alin_fisheye_radius;
    err_state = world2cam_init_trdu(trdu0to180_path, &world2cam_data->ldc_poly.trdu0);
    if (err_state != MI_EPTZ_ERR_NONE)
    {
        return err_state;
    }
    err_state = world2cam_init_trdu(trdu180to220_path, &world2cam_data->ldc_poly.trdu1);
    world2cam_data->ldc_poly.ru180_Q15 = FloatoQ15(world2cam_data->ldc_poly.ru180);
    world2cam_data->ldc_poly.rd180_Q15 = FloatoQ15(world2cam_data->ldc_poly.rd180);
    world2cam_data->ldc_poly.rumax_Q15 = FloatoQ15(world2cam_data->ldc_poly.rumax);
    world2cam_data->ldc_poly.rdmax_Q15 = FloatoQ15(world2cam_data->ldc_poly.rdmax);
    world2cam_data->ldc_poly.radius_Q15 = FloatoQ15(world2cam_data->ldc_poly.radius);
    world2cam_data->ldc_poly.fov_Q15 = FloatoQ15(world2cam_data->ldc_poly.fov);
    world2cam_data->ldc_poly.inv_ru180_Q15 = FloatoQ15(world2cam_data->ldc_poly.inv_ru180);
    world2cam_data->D1_Q15 = IntoQ15(1);

    return err_state;
}

int world2cam_interpolation_LUT_find_curve0(LDCcurve *atrdu, float afx)
{
    int i;
    int curve_index = 0;

    for (i = 0; i < atrdu->tnum; i++)
    {
        if (afx >= atrdu->tend[i] && afx <= atrdu->tend[i + 1])
        {
            curve_index = i;
            break;
        }
    }

    return curve_index;
}

int world2cam_interpolation_LUT_find_curve1(LDCcurve *atrdu, float afx)
{
    int i;
    int curve_index = 0;

    for (i = 0; i < atrdu->tnum; i++)
    {
        if (afx >= atrdu->tend[i + 1] && afx <= atrdu->tend[i])
        {
            curve_index = i;
            break;
        }
    }

    return curve_index;
}

static inline Q15 world2cam_LUT_value_get(const unsigned short *trdru_mapping, int index)
{
    return (index < 0) ? 0 : trdru_mapping[index];
}

Q15 world2cam_interpolation_LUT_0to180(LDCcurve *aptrdu0, float x)
{
    Q15 w_Q15;
    Q15 cur_LUT_Q15;
    Q15 nxt_LUT_Q15;
    Q15 angle_new_Q15;
    int x_int;
    int cur_index;
    int nxt_index;
    int cindex;
    int tsize;
    float w;
    float tru_start;
    float tru_step_inv;
    float x_float;
    unsigned short *trdru_mapping;

    cindex = world2cam_interpolation_LUT_find_curve0(aptrdu0, x);
    trdru_mapping = aptrdu0->rdru_mapping[cindex];
    tru_start = aptrdu0->tend[cindex];
    tru_step_inv = aptrdu0->tru_step_inv[cindex];
    tsize = aptrdu0->tsize[cindex];
    x_float = (x - tru_start) * tru_step_inv;
    x_int = (int)x_float;
    w = x_float - x_int;
    w_Q15 = FloatoQ15(w);
    cur_index = x_int;
    nxt_index = x_int + 1;
    cur_index = (cur_index < tsize - 1) ? cur_index : tsize - 1;
    nxt_index = (nxt_index < tsize - 1) ? nxt_index : tsize - 1;
    cur_LUT_Q15 = world2cam_LUT_value_get(trdru_mapping, cur_index);
    nxt_LUT_Q15 = world2cam_LUT_value_get(trdru_mapping, nxt_index);
    angle_new_Q15 = cur_LUT_Q15 + Q15_mul(w_Q15, nxt_LUT_Q15 - cur_LUT_Q15);

    return angle_new_Q15;
}

Q15 world2cam_interpolation_LUT_180to220(LDCcurve *aptrdu1, float x)
{
    Q15 w_Q15;
    Q15 cur_LUT_Q15;
    Q15 nxt_LUT_Q15;
    Q15 angle_new_Q15;
    int x_int;
    int cur_index;
    int nxt_index;
    int cindex;
    int tsize;
    float w;
    float tru_start;
    float tru_step_inv;
    float x_float;
    unsigned short *trdru_mapping;

    cindex = world2cam_interpolation_LUT_find_curve1(aptrdu1, x);
    trdru_mapping = aptrdu1->rdru_mapping[cindex];
    tru_start = aptrdu1->tend[cindex];
    tru_step_inv = aptrdu1->tru_step_inv[cindex];
    tsize = aptrdu1->tsize[cindex];
    x_float = (x - tru_start) * tru_step_inv;
    x_int = (int)x_float;
    w = x_float - x_int;
    w_Q15 = (w > 0) ? FloatoQ15(w) : 0;
    cur_index = x_int;
    nxt_index = x_int + 1;
    cur_index = (cur_index < tsize - 1) ? cur_index : tsize - 1;
    nxt_index = (nxt_index < tsize - 1) ? nxt_index : tsize - 1;
    cur_LUT_Q15 = world2cam_LUT_value_get(trdru_mapping, cur_index);
    nxt_LUT_Q15 = world2cam_LUT_value_get(trdru_mapping, nxt_index);
    angle_new_Q15 = cur_LUT_Q15 + Q15_mul(w_Q15, nxt_LUT_Q15 - cur_LUT_Q15);

    return angle_new_Q15;
}

void world2cam_table(world2cam *world2cam_data, sine_handle *aptsine_handle, atan2_handle *aptatan2_handle, Q15 xc_Q15, Q15 yc_Q15, pointQ15 *m_Q15, pointQ15 *atpxy_Q15)
{
    Q15 radius_Q15;
    Q15 mx_Q15;
    Q15 my_Q15;
    Q15 mz_Q15;
    Q15 theta_Q15;
    Q15 rd_Q15;
    Q15 cosine_theta_Q15;
    Q15 sine_theta_Q15;
    Q15 x_Q15;
    Q15 y_Q15;
    float mx;
    float my;
    float ru;
    float inv_ru180;
    LDCpoly *ldc_poly = &world2cam_data->ldc_poly;
    LDCcurve *ptrdu0 = &ldc_poly->trdu0;
    LDCcurve *ptrdu1 = &ldc_poly->trdu1;

    inv_ru180 = ldc_poly->inv_ru180;
    radius_Q15 = ldc_poly->radius_Q15;
    mx_Q15 = m_Q15->x;
    my_Q15 = m_Q15->y;
    mz_Q15 = m_Q15->z;
    mx = Q15toFloat(mx_Q15);
    my = Q15toFloat(m_Q15->y);
    ru = sqrtf(mx * mx + my * my);
    theta_Q15 = atan2_LUT(aptatan2_handle, my_Q15, mx_Q15);
    ru = ru * inv_ru180;
    ru = (ru > 1.0f) ? 1.0f : ru;
    if (mz_Q15 < 0)
    {
        rd_Q15 = world2cam_interpolation_LUT_0to180(ptrdu0, ru);
    }
    else
    {
        rd_Q15 = world2cam_interpolation_LUT_180to220(ptrdu1, ru);
    }
    rd_Q15 = Q15_mul(rd_Q15, radius_Q15);
    cosine_theta_Q15 = cosine_LUT(aptsine_handle, theta_Q15);
    sine_theta_Q15 = sine_LUT(aptsine_handle, theta_Q15);
    x_Q15 = Q15_mul(rd_Q15, cosine_theta_Q15);
    y_Q15 = Q15_mul(rd_Q15, sine_theta_Q15);
    atpxy_Q15->x = Q15_add(x_Q15, xc_Q15);
    atpxy_Q15->y = Q15_add(y_Q15, yc_Q15);
}
