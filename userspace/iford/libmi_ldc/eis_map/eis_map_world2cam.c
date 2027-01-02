#include <stdio.h>
#include <string.h>
#include "eis_map.h"
#include "math-sll.h"

struct _emap_cal_header
{
    char reserved0[16];
    unsigned char num;
    char reserved1[4];
    short width;
    short height;
    char reserved2[39];
} __attribute__((packed));

typedef struct _emap_cal_header emap_cal_header;

struct _emap_cal_block
{
    char reserved0[67];
    double focal_x;
    char reserved1[8];
    double center_x;
    char reserved2[8];
    double focal_y;
    double center_y;
    char reserved3[120];
    double coeff[14];
    char reserved4[805];
} __attribute__((packed));

typedef struct _emap_cal_block emap_cal_block;

static int emap_trdu_new_init(FILE *fd, LDCcurve *curve)
{
    int num = 0;
    int precision = 0;
    int size = 0;
    float end = 0.0f;
    int offset = 0;
    unsigned short *ptmap;
    unsigned short *mapping;
    int i;
    int j;

    fread(&num, 4, 1, fd);
    if (num < 0 || num > W2C_CURVE_NUM_MAX)
    {
        return MI_EPTZ_ERR_PARSE_FILE_READ;
    }
    curve->tnum = num;
    for (i = 0; i < num; i++)
    {
        fread(&precision, 4, 1, fd);
        curve->tprecision[i] = precision;
    }
    for (i = 0; i < num; i++)
    {
        fread(&end, 4, 1, fd);
        curve->tend[i] = end;
    }
    fread(&end, 4, 1, fd);
    curve->tend[i] = end;
    for (i = 0; i < num; i++)
    {
        curve->tru_step_inv[i] = curve->tprecision[i] / (curve->tend[i + 1] - curve->tend[i]);
    }
    ptmap = curve->ptmap;
    for (i = 0; i < num; i++)
    {
        fread(&size, 4, 1, fd);
        if (size < 0 || size > W2C_PTMAP_SIZE / 2 - offset)
        {
            return MI_EPTZ_ERR_PARSE_FILE_READ;
        }
        curve->tsize[i] = size;
        curve->rdru_mapping[i] = ptmap + offset;
        mapping = curve->rdru_mapping[i];
        for (j = 0; j < size; j++)
        {
            fread(mapping + j, 2, 1, fd);
        }
        offset += size;
    }
    return MI_EPTZ_ERR_NONE;
}

static int emap_trdu_set(void *src, LDCcurve *curve)
{
    int offset = 0;
    int total = 0;
    unsigned short *ptmap;
    int i;

    curve->tnum = *(int *)((char *)src + offset);
    offset += 4;
    for (i = 0; i < curve->tnum; i++)
    {
        curve->tprecision[i] = *(int *)((char *)src + offset);
        offset += 4;
    }
    for (i = 0; i < curve->tnum; i++)
    {
        curve->tend[i] = *(float *)((char *)src + offset);
        offset += 4;
    }
    curve->tend[i] = *(float *)((char *)src + offset);
    offset += 4;
    for (i = 0; i < curve->tnum; i++)
    {
        curve->tru_step_inv[i] = curve->tprecision[i] / (curve->tend[i + 1] - curve->tend[i]);
    }
    ptmap = curve->ptmap;
    if (ptmap)
    {
        for (i = 0; i < curve->tnum; i++)
        {
            curve->tsize[i] = *(int *)((char *)src + offset);
            offset += 4;
            curve->rdru_mapping[i] = ptmap + total;
            memcpy(curve->rdru_mapping[i], (char *)src + offset, curve->tsize[i] * 2);
            total += curve->tsize[i];
            offset += curve->tsize[i] * 2;
        }
    }
    else
    {
        for (i = 0; i < curve->tnum; i++)
        {
            curve->tsize[i] = *(int *)((char *)src + offset);
            offset += 4;
            curve->rdru_mapping[i] = (unsigned short *)((char *)src + offset);
            offset += curve->tsize[i] * 2;
        }
    }
    return offset;
}

static int emap_trdu_init(char *path, LDCcurve *curve)
{
    int num = 0;
    int precision = 0;
    int size = 0;
    float end = 0.0f;
    int offset = 0;
    unsigned short *ptmap;
    unsigned short *mapping;
    FILE *fd;
    int i;
    int j;

    fd = fopen(path, "rb");
    if (!fd)
    {
        puts("ERROR: can't open rd/ru bin file");
        return MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;
    }
    fread(&num, 4, 1, fd);
    if (num < 0 || num > W2C_CURVE_NUM_MAX)
    {
        fclose(fd);
        return MI_EPTZ_ERR_PARSE_FILE_READ;
    }
    curve->tnum = num;
    for (i = 0; i < num; i++)
    {
        fread(&precision, 4, 1, fd);
        curve->tprecision[i] = precision;
    }
    for (i = 0; i < num; i++)
    {
        fread(&end, 4, 1, fd);
        curve->tend[i] = end;
    }
    fread(&end, 4, 1, fd);
    curve->tend[i] = end;
    for (i = 0; i < num; i++)
    {
        curve->tru_step_inv[i] = curve->tprecision[i] / (curve->tend[i + 1] - curve->tend[i]);
    }
    ptmap = curve->ptmap;
    for (i = 0; i < num; i++)
    {
        fread(&size, 4, 1, fd);
        if (size < 0 || size > W2C_PTMAP_SIZE / 2 - offset)
        {
            fclose(fd);
            return MI_EPTZ_ERR_PARSE_FILE_READ;
        }
        curve->tsize[i] = size;
        curve->rdru_mapping[i] = ptmap + offset;
        mapping = curve->rdru_mapping[i];
        for (j = 0; j < size; j++)
        {
            fread(mapping + j, 2, 1, fd);
        }
        offset += size;
    }
    fclose(fd);
    return MI_EPTZ_ERR_NONE;
}

void emap_fc_set(float fc, emap_world2cam *w2c)
{
    if (fc <= 0.0f)
    {
        fc = 1.0f;
    }
    else if (fc > 50.0f)
    {
        fc = 50.0f;
    }
    w2c->fc = fc;
}

static inline void emap_poly_Q15_set(emap_poly *poly)
{
    poly->ru180_Q15 = FloatoQ15(poly->ru180);
    poly->rd180_Q15 = FloatoQ15(poly->rd180);
    poly->rumax_Q15 = FloatoQ15(poly->rumax);
    poly->rdmax_Q15 = FloatoQ15(poly->rdmax);
    poly->radius_Q15 = FloatoQ15(poly->radius);
    poly->fov_Q15 = FloatoQ15(poly->fov);
    poly->inv_ru180_Q15 = FloatoQ15(poly->inv_ru180);
    poly->inv_rd180_Q15 = FloatoQ15(1.0f / poly->rd180);
}

int emap_poly_new_init(emap_poly *poly, emap_file_path *path, int xc, int yc, int radius, int xc_offset, int yc_offset)
{
    int ret;
    int offset;
    char *addr;
    FILE *fd;

    if (!poly->ptchnattr)
    {
        fd = fopen(path->tpoly_new_path, "rb");
        if (!fd)
        {
            puts("ERROR: can't open poly bin file");
            return EMAP_ERR_POLY_NEW;
        }
        fread(&poly->src_img_width, 4, 1, fd);
        fread(&poly->src_img_height, 4, 1, fd);
        fread(&poly->ru180, 4, 1, fd);
        fread(&poly->rd180, 4, 1, fd);
        fread(&poly->rumax, 4, 1, fd);
        fread(&poly->rdmax, 4, 1, fd);
        fread(&poly->fov, 4, 1, fd);
        ret = emap_trdu_new_init(fd, &poly->trdu0);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            fclose(fd);
            return ret;
        }
        ret = emap_trdu_new_init(fd, &poly->trdu1);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            fclose(fd);
            return ret;
        }
        fclose(fd);
    }
    else
    {
        addr = poly->ptchnattr->pCalibPolyBinAddr;
        poly->src_img_width = *(int *)addr;
        poly->src_img_height = *(int *)(addr + 4);
        poly->ru180 = *(float *)(addr + 8);
        poly->rd180 = *(float *)(addr + 12);
        poly->rumax = *(float *)(addr + 16);
        poly->rdmax = *(float *)(addr + 20);
        poly->fov = *(float *)(addr + 24);
        offset = 28;
        offset += emap_trdu_set(addr + offset, &poly->trdu0);
        emap_trdu_set(addr + offset, &poly->trdu1);
    }
    poly->src_img_xc = xc == -1 && yc == -1 ? poly->src_img_width / 2 + xc_offset : xc;
    poly->src_img_yc = xc == -1 && yc == -1 ? poly->src_img_height / 2 + yc_offset : yc;
    poly->inv_ru180 = 1.0f / poly->ru180;
    poly->radius = radius;
    emap_poly_Q15_set(poly);
    return MI_EPTZ_ERR_NONE;
}

static int emap_poly_init(emap_poly *poly, emap_file_path *path, int xc, int yc, int radius, int xc_offset, int yc_offset)
{
    int ret;
    FILE *fd;

    fd = fopen(path->tpoly_path, "rb");
    if (!fd)
    {
        puts("ERROR: can't open poly bin file");
        return MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;
    }
    fread(&poly->src_img_width, 4, 1, fd);
    fread(&poly->src_img_height, 4, 1, fd);
    fread(&poly->ru180, 4, 1, fd);
    fread(&poly->rd180, 4, 1, fd);
    fread(&poly->rumax, 4, 1, fd);
    fread(&poly->rdmax, 4, 1, fd);
    fread(&poly->fov, 4, 1, fd);
    fclose(fd);
    poly->src_img_xc = xc == -1 && yc == -1 ? poly->src_img_width / 2 + xc_offset : xc;
    poly->src_img_yc = xc == -1 && yc == -1 ? poly->src_img_height / 2 + yc_offset : yc;
    poly->inv_ru180 = 1.0f / poly->ru180;
    poly->radius = radius;
    ret = emap_trdu_init(path->trdu0to180_path, &poly->trdu0);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    ret = emap_trdu_init(path->trdu180to220_path, &poly->trdu1);
    if (ret != MI_EPTZ_ERR_NONE)
    {
        return ret;
    }
    emap_poly_Q15_set(poly);
    return ret;
}

static int emap_FTheta_init(emap_poly *poly, int xc, int yc, int radius)
{
    if (xc == -1 && yc == -1)
    {
        return EMAP_ERR_FTHETA;
    }
    poly->src_img_xc = xc;
    poly->src_img_yc = yc;
    poly->radius = radius;
    poly->radius_Q15 = FloatoQ15(poly->radius);
    return MI_EPTZ_ERR_NONE;
}

int emap_poly_zoom_init(emap_poly **ppoly, int xc, int yc, int radius, int xc_offset, int yc_offset, int poly_num)
{
    int offset = 0;
    float fov = 0.0f;
    emap_poly *poly;
    mi_eptz_chnattr_t *ptchnattr;
    char *addr;
    int i;

    if (poly_num == 1)
    {
        poly = (emap_poly *)ppoly;
    }
    else
    {
        poly = *ppoly;
    }
    ptchnattr = poly->ptchnattr;
    if (!ptchnattr)
    {
        return EMAP_ERR_POLY_ZOOM;
    }
    addr = ptchnattr->pCalibPolyBinAddr;
    for (i = 0; i < poly_num; i++)
    {
        if (i == 0)
        {
            offset += 4;
        }
        if (poly_num != 1)
        {
            poly = ppoly[i];
        }
        poly->src_img_width = *(int *)(addr + offset);
        poly->src_img_height = *(int *)(addr + offset + 4);
        poly->ru180 = *(float *)(addr + offset + 8);
        poly->rd180 = *(float *)(addr + offset + 12);
        poly->rumax = *(float *)(addr + offset + 16);
        poly->rdmax = *(float *)(addr + offset + 20);
        poly->fov = *(float *)(addr + offset + 24);
        if (i != 0 && poly->fov > fov)
        {
            puts("ERROR: Lens spec data error !!!");
            return EMAP_ERR_POLY_ZOOM;
        }
        fov = poly->fov;
        offset += 28;
        offset += emap_trdu_set(addr + offset, &poly->trdu0);
        offset += emap_trdu_set(addr + offset, &poly->trdu1);
        poly->inv_ru180 = 1.0f / poly->ru180;
        poly->focal = world2cam_poly_focal_cal(poly->fov, poly->ru180);
        poly->src_img_xc = xc == -1 && yc == -1 ? poly->src_img_width / 2 + xc_offset : xc;
        poly->src_img_yc = xc == -1 && yc == -1 ? poly->src_img_height / 2 + yc_offset : yc;
        poly->radius = radius;
        emap_poly_Q15_set(poly);
    }
    return MI_EPTZ_ERR_NONE;
}

static int emap_cal_init(emap_poly *poly, emap_cal *cal, emap_file_path *path)
{
    emap_cal_header header;
    char buf[1152] = {0};
    char *addr;
    emap_cal_header *head;
    emap_cal_block *block;
    FILE *fd;

    if (!poly->ptchnattr)
    {
        fd = fopen(path->calib_cal_path, "rb");
        if (!fd)
        {
            puts("ERROR: can't open calib.cal file");
            return EMAP_ERR_CALIB_CAL;
        }
        if (fread(&header, 64, 1, fd) != 1)
        {
            fclose(fd);
            return EMAP_ERR_CALIB_CAL;
        }
        fread(buf, sizeof(buf), header.num ? 1 : 0, fd);
        fclose(fd);
        block = (emap_cal_block *)buf;
        cal->width = header.width;
        cal->height = header.height;
    }
    else
    {
        addr = poly->ptchnattr->pCalibPolyBinAddr;
        head = (emap_cal_header *)addr;
        block = (emap_cal_block *)(addr + 64);
        cal->width = head->width;
        cal->height = head->height;
    }
    cal->focal_x_Q15 = FloatoQ15(block->focal_x);
    if (!cal->focal_x_Q15)
    {
        puts("ERROR: cam_focal_x fail");
        return EMAP_ERR_CALIB_CAL;
    }
    cal->focal_y_Q15 = FloatoQ15(block->focal_y);
    if (!cal->focal_y_Q15)
    {
        puts("ERROR: cam_focal_y fail");
        return EMAP_ERR_CALIB_CAL;
    }
    cal->center_x_Q15 = FloatoQ15(block->center_x);
    if (!cal->center_x_Q15)
    {
        puts("ERROR: center_x fail");
        return EMAP_ERR_CALIB_CAL;
    }
    cal->center_y_Q15 = FloatoQ15(block->center_y);
    if (!cal->center_y_Q15)
    {
        puts("ERROR: center_y fail");
        return EMAP_ERR_CALIB_CAL;
    }
    cal->coeff[0] = block->coeff[0];
    if (cal->coeff[0] == 0.0f)
    {
        puts("ERROR: dis_coeff fail");
        return EMAP_ERR_CALIB_CAL;
    }
    cal->coeff[1] = block->coeff[1];
    cal->coeff[2] = block->coeff[2];
    cal->coeff[3] = block->coeff[3];
    cal->coeff[4] = block->coeff[4];
    cal->coeff[5] = block->coeff[5];
    cal->coeff[6] = block->coeff[6];
    cal->coeff[7] = block->coeff[7];
    cal->coeff[8] = block->coeff[8];
    cal->coeff[9] = block->coeff[9];
    cal->coeff[10] = block->coeff[10];
    cal->coeff[11] = block->coeff[11];
    cal->coeff[12] = block->coeff[12];
    cal->coeff[13] = block->coeff[13];
    return MI_EPTZ_ERR_NONE;
}

int emap_world2cam_init(emap_world2cam *w2c, emap_file_path *path, int xc, int yc, int radius, int xc_offset, int yc_offset, int calib_type)
{
    int ret;

    w2c->infinite_r = 0xffffffff;
    w2c->D1_Q15 = IntoQ15(1);
    switch (calib_type)
    {
    case EMAP_CALIB_NEW:
    case EMAP_CALIB_NONE:
        ret = emap_poly_new_init(&w2c->ldc_poly, path, xc, yc, radius, xc_offset, yc_offset);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            puts("ERROR: can't init poly new");
            return EMAP_ERR_POLY_NEW;
        }
        break;
    case EMAP_CALIB_FTHETA:
        ret = emap_FTheta_init(&w2c->ldc_poly, xc, yc, radius);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            puts("ERROR: can't init FTheta");
            return EMAP_ERR_FTHETA;
        }
        break;
    case EMAP_CALIB_ZOOM:
        ret = emap_poly_zoom_init(w2c->ppoly, xc, yc, radius, xc_offset, yc_offset, w2c->poly_num);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            puts("ERROR: can't init poly zoom lens");
            return EMAP_ERR_POLY_ZOOM;
        }
        break;
    case EMAP_CALIB_CAL:
        ret = emap_cal_init(&w2c->ldc_poly, &w2c->cal, path);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            puts("ERROR: can't init calib.cal");
            return EMAP_ERR_CALIB_CAL;
        }
        return ret;
    default:
        ret = emap_poly_init(&w2c->ldc_poly, path, xc, yc, radius, xc_offset, yc_offset);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            puts("ERROR: can't init poly");
            return MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;
        }
        break;
    }
    if (w2c->ldc_poly.rdmax < 0.0f)
    {
        w2c->ldc_poly.rdmax = -w2c->ldc_poly.rdmax;
        w2c->ldc_poly.radius = w2c->ldc_poly.radius / w2c->ldc_poly.rdmax * w2c->ldc_poly.rd180;
        w2c->ldc_poly.radius_Q15 = FloatoQ15(w2c->ldc_poly.radius);
    }
    w2c->ldc_poly.focal = world2cam_poly_focal_cal(w2c->ldc_poly.fov, w2c->ldc_poly.ru180);
    return MI_EPTZ_ERR_NONE;
}

void emap_distort_intensity_set(emap_world2cam *w2c, int distort_intensity)
{
    distort_intensity = distort_intensity > -1000 ? distort_intensity : -1000;
    distort_intensity = distort_intensity < 1000 ? distort_intensity : 1000;
    w2c->distort_intensity = distort_intensity / 100.0f;
}

static void emap_scale_offset(emap_world2cam *w2c, pointQ15 *xy_Q15)
{
    xy_Q15->x = Q15_mul(xy_Q15->x, w2c->rs_ratio_x_Q15);
    xy_Q15->y = Q15_mul(xy_Q15->y, w2c->rs_ratio_y_Q15);
    xy_Q15->x = Q15_sub(xy_Q15->x, w2c->offset_x_Q15);
    xy_Q15->y = Q15_sub(xy_Q15->y, w2c->offset_y_Q15);
}

static void emap_poly_table(emap_world2cam *w2c, Q15 xc_Q15, Q15 yc_Q15, pointQ15 *m_Q15, pointQ15 *xy_Q15, int calib_type)
{
    Q15 z = m_Q15->z;
    Q15 r_Q15;
    Q15 rd180_Q15;
    Q15 cos_Q15;
    Q15 sin_Q15;
    float inv_ru180 = w2c->ldc_poly.inv_ru180;
    float focal = w2c->ldc_poly.focal;
    float fc = w2c->fc;
    float distort;
    float x;
    float y;
    float zf;
    float angle;
    float len;
    float r;

    x = Q15toFloat(m_Q15->x);
    y = Q15toFloat(m_Q15->y);
    zf = Q15toFloat(m_Q15->z);
    angle = atan2_sll(y, x);
    rd180_Q15 = w2c->ldc_poly.rd180_Q15;
    if (calib_type == EMAP_CALIB_FTHETA)
    {
        len = sqrt_sll(x * x + y * y);
        r = atan2_sll(len, zf);
        r = (r + r) / 3.1415925f;
        r = fc * (r * focal);
        r_Q15 = FloatoQ15(r);
    }
    else
    {
        len = sqrt_sll(x * x + y * y);
        len = inv_ru180 * (fc * (len * focal));
        if (len > 1.0f)
        {
            len = 1.0f;
        }
        if (z < 0)
        {
            r_Q15 = world2cam_interpolation_LUT_0to180(&w2c->ldc_poly.trdu0, len);
            if (w2c->ldc_poly.fov < 180.0f && r_Q15 > 32736)
            {
                r_Q15 = 32800;
            }
        }
        else
        {
            r_Q15 = world2cam_interpolation_LUT_180to220(&w2c->ldc_poly.trdu1, len);
        }
    }
    distort = w2c->distort_intensity;
    if (distort != 0.0f)
    {
        r = Q15toFloat(r_Q15);
        r = r * (distort * r * r * r * r + 1.0f);
        r_Q15 = FloatoQ15(r);
    }
    r_Q15 = Q15_mul(r_Q15, rd180_Q15);
    cos_Q15 = FloatoQ15(cosine_sll(angle));
    sin_Q15 = FloatoQ15(sine_sll(angle));
    cos_Q15 = Q15_mul(r_Q15, cos_Q15);
    sin_Q15 = Q15_mul(r_Q15, sin_Q15);
    xy_Q15->x = Q15_add(cos_Q15, xc_Q15);
    xy_Q15->y = Q15_add(sin_Q15, yc_Q15);
    emap_scale_offset(w2c, xy_Q15);
}

static void emap_cal_table(emap_world2cam *w2c, pointQ15 *m_Q15, pointQ15 *xy_Q15)
{
    emap_cal *cal = &w2c->cal;
    float k1 = cal->coeff[0];
    float k2 = cal->coeff[1];
    float k3 = cal->coeff[4];
    float k4 = cal->coeff[5];
    float k5 = cal->coeff[6];
    float k6 = cal->coeff[7];
    Q15 center_x_Q15;
    Q15 center_y_Q15;
    Q15 focal_x_Q15;
    Q15 focal_y_Q15;
    Q15 num_Q15;
    Q15 den_Q15;
    Q15 x_Q15;
    Q15 y_Q15;
    float x;
    float y;
    float r2;
    float r4 = 1.0f;
    float r6;
    float num = 0.0f;
    float den = 0.0f;

    x = Q15toFloat(m_Q15->x);
    y = Q15toFloat(m_Q15->y);
    center_x_Q15 = cal->center_x_Q15;
    center_y_Q15 = cal->center_y_Q15;
    focal_x_Q15 = cal->focal_x_Q15;
    focal_y_Q15 = cal->focal_y_Q15;
    r2 = x * x + y * y;
    if (k1 != 0.0f)
    {
        num = k1 * r2;
    }
    if (k4 != 0.0f)
    {
        den = k4 * r2;
    }
    if (k2 != 0.0f)
    {
        r4 = r2 * r2;
        num += k2 * r4;
    }
    if (k5 != 0.0f)
    {
        den += r4 * k5;
    }
    r6 = r4 * r2;
    if (k3 != 0.0f)
    {
        num += r6 * k3;
    }
    if (k6 != 0.0f)
    {
        den += r6 * k5;
    }
    if (w2c->distort_intensity != 0.0f)
    {
        num = num * (w2c->distort_intensity * num + 1.0f);
    }
    num_Q15 = Q15_add(FloatoQ15(num), 32768);
    x_Q15 = Q15_mul(m_Q15->x, num_Q15);
    y_Q15 = Q15_mul(m_Q15->y, num_Q15);
    den_Q15 = Q15_add(FloatoQ15(den), 32768);
    x_Q15 = Q15_div(x_Q15, den_Q15);
    y_Q15 = Q15_div(y_Q15, den_Q15);
    x_Q15 = Q15_mul(x_Q15, focal_x_Q15);
    y_Q15 = Q15_mul(y_Q15, focal_y_Q15);
    xy_Q15->x = Q15_add(x_Q15, center_x_Q15);
    xy_Q15->y = Q15_add(y_Q15, center_y_Q15);
}

void emap_world2cam_table(emap_world2cam *w2c, Q15 xc_Q15, Q15 yc_Q15, pointQ15 *m_Q15, pointQ15 *xy_Q15, int calib_type)
{
    switch (calib_type)
    {
    case 0:
    case EMAP_CALIB_NEW:
    case EMAP_CALIB_FTHETA:
        emap_poly_table(w2c, xc_Q15, yc_Q15, m_Q15, xy_Q15, calib_type);
        break;
    case EMAP_CALIB_CAL:
        emap_cal_table(w2c, m_Q15, xy_Q15);
        break;
    default:
        break;
    }
}

void emap_zoom_world2cam_table(emap_world2cam *w2c, Q15 xc_Q15, Q15 yc_Q15, pointQ15 *m_Q15, float len_scale, pointQ15 *xy_Q15, emap_zoom_step step)
{
    emap_poly *poly_l = w2c->ppoly[step.step_l];
    emap_poly *poly_h = w2c->ppoly[step.step_h];
    Q15 z = m_Q15->z;
    Q15 r_Q15;
    Q15 r_h_Q15;
    Q15 cos_Q15;
    Q15 sin_Q15;
    float x;
    float y;
    float angle;
    float len;
    float r;

    x = Q15toFloat(m_Q15->x);
    y = Q15toFloat(m_Q15->y);
    angle = atan2_sll(y, x);
    len = sqrt_sll(x * x + y * y);
    len *= len_scale;
    len *= step.inv_ru180;
    if (len > 1.0f)
    {
        len = 1.0f;
    }
    if (z < 0)
    {
        r_Q15 = world2cam_interpolation_LUT_0to180(&poly_l->trdu0, len);
        r_h_Q15 = world2cam_interpolation_LUT_0to180(&poly_h->trdu0, len);
    }
    else
    {
        r_Q15 = world2cam_interpolation_LUT_180to220(&poly_l->trdu1, len);
        r_h_Q15 = world2cam_interpolation_LUT_180to220(&poly_h->trdu1, len);
    }
    r_Q15 = Q15_add(Q15_mul(r_Q15, step.ratio_l_Q15), Q15_mul(r_h_Q15, step.ratio_h_Q15));
    if (w2c->distort_intensity != 0.0f)
    {
        r = Q15toFloat(r_Q15);
        r = r * (w2c->distort_intensity * r * r * r * r + 1.0f);
        r_Q15 = FloatoQ15(r);
    }
    r_Q15 = Q15_mul(r_Q15, step.rd180_Q15);
    cos_Q15 = FloatoQ15(cosine_sll(angle));
    sin_Q15 = FloatoQ15(sine_sll(angle));
    cos_Q15 = Q15_mul(r_Q15, cos_Q15);
    sin_Q15 = Q15_mul(r_Q15, sin_Q15);
    xy_Q15->x = Q15_add(cos_Q15, xc_Q15);
    xy_Q15->y = Q15_add(sin_Q15, yc_Q15);
}
