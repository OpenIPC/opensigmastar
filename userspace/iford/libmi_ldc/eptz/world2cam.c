#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "world2cam.h"
#include "debug.h"
#include "math-sll.h"
#include "q15.h"
#include "mi_eptz_linux.h"

/* size in bytes of one curve table, -1 when it does not fit its arrays or the data */
static int world2cam_trdu_check(const unsigned char *addr, unsigned int len)
{
    unsigned int offset;
    int num;
    int size;
    int total = 0;
    int i;

    if (len < 4)
    {
        return -1;
    }
    memcpy(&num, addr, 4);
    if (num < 0 || num > W2C_CURVE_NUM_MAX)
    {
        return -1;
    }
    offset = 4 + num * 4 + (num + 1) * 4;
    for (i = 0; i < num; i++)
    {
        if (offset > len || len - offset < 4)
        {
            return -1;
        }
        memcpy(&size, addr + offset, 4);
        offset += 4;
        if (size < 0 || size > W2C_PTMAP_SIZE / 2 - total || (len - offset) / 2 < (unsigned int)size)
        {
            return -1;
        }
        total += size;
        offset += size * 2;
    }
    return offset <= len ? (int)offset : -1;
}

/* checks the calibration data of the application before anything follows its counts */
int world2cam_calib_check(const mi_eptz_chnattr_t *ptchnattr, int zoom)
{
    const unsigned char *addr = ptchnattr->pCalibPolyBinAddr;
    unsigned int len = ptchnattr->u32CalibPolyBinSize;
    int num = 1;
    int size;
    int i;
    int j;

    if (zoom)
    {
        if (len < 4)
        {
            return MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;
        }
        memcpy(&num, addr, 4);
        addr += 4;
        len -= 4;
        if (num <= 0)
        {
            return MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;
        }
    }
    for (i = 0; i < num; i++)
    {
        if (len < 28)
        {
            return MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;
        }
        addr += 28;
        len -= 28;
        for (j = 0; j < 2; j++)
        {
            size = world2cam_trdu_check(addr, len);
            if (size < 0)
            {
                return MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;
            }
            addr += size;
            len -= size;
        }
    }
    return MI_EPTZ_ERR_NONE;
}

int world2cam_init_trdu_new(CamFsFd fd, LDCcurve *aptcurve)
{
    int ret = MI_EPTZ_ERR_NONE;
    int v8 = 0;
    int buf_36 = 0;
    int buf_40 = 0;
    int buf_44 = 0;
    float buf_48 = 0.0f;
    float v24 = 0.0f;
    short unsigned int *ptmap;
    short unsigned int *rdru_mapping;
    int j = 0;
    int i = 0;

    fread(&buf_36, 4, 1, fd);
    if (buf_36 < 0 || buf_36 > W2C_CURVE_NUM_MAX)
    {
        return MI_EPTZ_ERR_PARSE_FILE_READ;
    }
    aptcurve->tnum = buf_36;
    for (i = 0; i < buf_36; i++)
    {
        fread(&buf_40, 4, 1, fd);
        aptcurve->tprecision[i] = buf_40;
    }
    for (i = 0; i < buf_36; i++)
    {
        fread(&buf_48, 4, 1, fd);
        aptcurve->tend[i] = buf_48;
    }
    fread(&buf_48, 4, 1, fd);
    aptcurve->tend[i] = buf_48;
    for (i = 0; i < buf_36; i++)
    {
        v24 = aptcurve->tprecision[i] / (aptcurve->tend[i + 1] - aptcurve->tend[i]);
        aptcurve->tru_step_inv[i] = v24;
    }
    v8 = 0;
    ptmap = aptcurve->ptmap;
    for (i = 0; i < buf_36; i++)
    {
        fread(&buf_44, 4, 1, fd);
        if (buf_44 < 0 || buf_44 > W2C_PTMAP_SIZE / 2 - v8)
        {
            return MI_EPTZ_ERR_PARSE_FILE_READ;
        }
        aptcurve->tsize[i] = buf_44;
        aptcurve->rdru_mapping[i] = ptmap + v8;
        rdru_mapping = aptcurve->rdru_mapping[i];
        for (j = 0; j < buf_44; j++)
        {
            fread(rdru_mapping + j, 2, 1, fd);
        }
        v8 += buf_44;
    }
    return ret;
}

int world2cam_init_trdu_new_set(int *aptsrc, LDCcurve *aptcurve)
{
    int tsize = 0;
    float v24 = 0.0f;
    short unsigned int *ptmap;
    short unsigned int *rdru_mapping;
    int j = 0;
    int i = 0;
    int ret = 0;

    aptcurve->tnum = *(int *)((char *)aptsrc + ret);
    ret += 4;
    for (i = 0; i < aptcurve->tnum; i++)
    {
        aptcurve->tprecision[i] = *(int *)((char *)aptsrc + ret);
        ret += 4;
    }
    for (i = 0; i < aptcurve->tnum; i++)
    {
        aptcurve->tend[i] = *(float *)((char *)aptsrc + ret);
        ret += 4;
    }
    aptcurve->tend[i] = *(float *)((char *)aptsrc + ret);
    ret += 4;
    for (i = 0; i < aptcurve->tnum; i++)
    {
        v24 = aptcurve->tprecision[i] / (aptcurve->tend[i + 1] - aptcurve->tend[i]);
        aptcurve->tru_step_inv[i] = v24;
    }
    tsize = 0;
    ptmap = aptcurve->ptmap;
    for (i = 0; i < aptcurve->tnum; i++)
    {
        aptcurve->tsize[i] = *(int *)((char *)aptsrc + ret);
        ret += 4;
        aptcurve->rdru_mapping[i] = ptmap + tsize;
        rdru_mapping = aptcurve->rdru_mapping[i];
        for (j = 0; j < aptcurve->tsize[i]; j++)
        {
            rdru_mapping[j] = *(unsigned short *)((char *)aptsrc + ret);
            ret += 2;
        }
        tsize += aptcurve->tsize[i];
    }
    return ret;
}

int world2cam_init_trdu(char *path, LDCcurve *aptcurve)
{
    int ret = MI_EPTZ_ERR_NONE;
    int v20 = 0;
    int buf_48 = 0;
    int buf_52 = 0;
    int buf_56 = 0;
    float buf_60 = 0.0f;
    float v32 = 0.0f;
    FILE *v36;
    short unsigned int *ptmap;
    short unsigned int *rdru_mapping;
    int j = 0;
    int i = 0;

    v36 = fopen(path, "rb");
    if (!v36)
    {
        if (DEB_MSG_LEVL & 1)
        {
            puts("ERROR: can't open rd/ru bin file");
        }
        ret = MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;
        return ret;
    }
    fread(&buf_48, 4, 1, v36);
    if (buf_48 < 0 || buf_48 > W2C_CURVE_NUM_MAX)
    {
        ret = MI_EPTZ_ERR_PARSE_FILE_READ;
        goto exit;
    }
    aptcurve->tnum = buf_48;
    for (i = 0; i < buf_48; i++)
    {
        fread(&buf_52, 4, 1, v36);
        aptcurve->tprecision[i] = buf_52;
    }
    for (i = 0; i < buf_48; i++)
    {
        fread(&buf_60, 4, 1, v36);
        aptcurve->tend[i] = buf_60;
    }
    fread(&buf_60, 4, 1, v36);
    aptcurve->tend[i] = buf_60;
    for (i = 0; i < buf_48; i++)
    {
        v32 = aptcurve->tprecision[i] / (aptcurve->tend[i + 1] - aptcurve->tend[i]);
        aptcurve->tru_step_inv[i] = v32;
    }
    v20 = 0;
    ptmap = aptcurve->ptmap;
    for (i = 0; i < buf_48; i++)
    {
        fread(&buf_56, 4, 1, v36);
        if (buf_56 < 0 || buf_56 > W2C_PTMAP_SIZE / 2 - v20)
        {
            ret = MI_EPTZ_ERR_PARSE_FILE_READ;
            if (!(DEB_MSG_LEVL & 1))
            {
                goto exit;
            }
            puts("ERROR: read table Size fail");
            goto exit;
        }
        aptcurve->tsize[i] = buf_56;
        aptcurve->rdru_mapping[i] = ptmap + v20;
        rdru_mapping = aptcurve->rdru_mapping[i];
        for (j = 0; j < buf_56; j++)
        {
            fread(rdru_mapping + j, 2, 1, v36);
        }
        v20 += buf_56;
    }
exit:
    fclose(v36);
    return ret;
}

float world2cam_poly_focal_cal(float fov, float rumax)
{
    float fov_ratio = 0.0f;
    float tan_fov_ratio = 0.0f;
    float v8 = 0.0f;
    float v20 = 0.0f;

    if (fov <= 0.0f)
    {
        v8 = 1.0f;
    }
    else
    {
        if (fov == 1.8e2f)
        {
            fov -= 0.1f;
        }
        fov_ratio = fov / 2.0f;
        v20 = 0.017453292f;
        tan_fov_ratio = tan_sll(fov_ratio * v20);
        v8 = fabsf(rumax / tan_fov_ratio);
        v8 = (int)(v8 * 1e3f) / 1e3f;
    }
    return v8;
}

void world2cam_fc_set(float fc, world2cam *world2cam_data)
{
    if (fc < 0.0f || fc == 0.0f)
    {
        fc = 1.0f;
    }
    else if (fc > 5e1f)
    {
        fc = 5e1f;
    }
    world2cam_data->fc = fc;
}

int world2cam_poly_new_init(LDCpoly *aptpoly, file_path_data *aptfile_path, int alin_xc, int alin_yc, int alin_fisheye_radius, int alin_xc_offset, int alin_yc_offset)
{
    int ret = MI_EPTZ_ERR_NONE;
    int v20 = 0;
    int v24 = 0;
    char *tpoly_new_path = aptfile_path->tpoly_new_path;
    mi_eptz_chnattr_t *ptchnattr = aptpoly->ptchnattr;
    void *calibPolyBinAddr;
    FILE *fd;

    if (!ptchnattr)
    {
        fd = fopen(tpoly_new_path, "rb");
        if (!fd)
        {
            if (DEB_MSG_LEVL & 1)
            {
                puts("ERROR: can't open poly bin file");
            }
            ret = MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;
            return ret;
        }
        fread(aptpoly, 4, 1, fd);
        fread(&aptpoly->src_img_height, 4, 1, fd);
        fread(&aptpoly->ru180, 4, 1, fd);
        fread(&aptpoly->rd180, 4, 1, fd);
        fread(&aptpoly->rumax, 4, 1, fd);
        fread(&aptpoly->rdmax, 4, 1, fd);
        fread(&aptpoly->fov, 4, 1, fd);
        ret = world2cam_init_trdu_new(fd, &aptpoly->trdu0);
        if (ret == MI_EPTZ_ERR_NONE)
        {
            ret = world2cam_init_trdu_new(fd, &aptpoly->trdu1);
        }
        fclose(fd);
    }
    else
    {
        calibPolyBinAddr = ptchnattr->pCalibPolyBinAddr;
        aptpoly->src_img_width = *(int *)(calibPolyBinAddr + v20);
        v20 += 4;
        aptpoly->src_img_height = *(int *)(calibPolyBinAddr + v20);
        v20 += 4;
        aptpoly->ru180 = *(float *)(calibPolyBinAddr + v20);
        v20 += 4;
        aptpoly->rd180 = *(float *)(calibPolyBinAddr + v20);
        v20 += 4;
        aptpoly->rumax = *(float *)(calibPolyBinAddr + v20);
        v20 += 4;
        aptpoly->rdmax = *(float *)(calibPolyBinAddr + v20);
        v20 += 4;
        aptpoly->fov = *(float *)(calibPolyBinAddr + v20);
        v20 += 4;
        v24 = world2cam_init_trdu_new_set(calibPolyBinAddr + v20, &aptpoly->trdu0);
        v20 += v24;
        v24 = world2cam_init_trdu_new_set(calibPolyBinAddr + v20, &aptpoly->trdu1);
        v20 += v24;
    }
    aptpoly->inv_ru180 = 1.0f / aptpoly->ru180;
    aptpoly->src_img_xc = alin_xc;
    aptpoly->src_img_yc = alin_yc;
    aptpoly->radius = alin_fisheye_radius;
    aptpoly->ru180_Q15 = FloatoQ15(aptpoly->ru180);
    aptpoly->rd180_Q15 = FloatoQ15(aptpoly->rd180);
    aptpoly->rumax_Q15 = FloatoQ15(aptpoly->rumax);
    aptpoly->rdmax_Q15 = FloatoQ15(aptpoly->rdmax);
    aptpoly->radius_Q15 = FloatoQ15(aptpoly->radius);
    aptpoly->fov_Q15 = FloatoQ15(aptpoly->fov);
    aptpoly->inv_ru180_Q15 = FloatoQ15(aptpoly->inv_ru180);
    return ret;
}

int world2cam_poly_init(LDCpoly *aptpoly, file_path_data *aptfile_path, int alin_xc, int alin_yc, int alin_fisheye_radius, int alin_xc_offset, int alin_yc_offset)
{
    int ret = MI_EPTZ_ERR_NONE;
    char *tpoly_path = aptfile_path->tpoly_path;
    char *trdu0to180_path = aptfile_path->trdu0to180_path;
    char *trdu180to220_path = aptfile_path->trdu180to220_path;
    FILE *v32;

    v32 = fopen(tpoly_path, "rb");
    if (!v32)
    {
        if (DEB_MSG_LEVL & 1)
        {
            puts("ERROR: can't open poly bin file");
        }
        ret = MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;
        return ret;
    }
    if (fread(aptpoly, 4, 1, v32) != 1)
    {
        ret = MI_EPTZ_ERR_PARSE_FILE_READ;
    }
    if (fread(&aptpoly->src_img_height, 4, 1, v32) != 1)
    {
        ret = MI_EPTZ_ERR_PARSE_FILE_READ;
    }
    if (fread(&aptpoly->ru180, 4, 1, v32) != 1)
    {
        ret = MI_EPTZ_ERR_PARSE_FILE_READ;
    }
    if (fread(&aptpoly->rd180, 4, 1, v32) != 1)
    {
        ret = MI_EPTZ_ERR_PARSE_FILE_READ;
    }
    if (fread(&aptpoly->rumax, 4, 1, v32) != 1)
    {
        ret = MI_EPTZ_ERR_PARSE_FILE_READ;
    }
    if (fread(&aptpoly->rdmax, 4, 1, v32) != 1)
    {
        ret = MI_EPTZ_ERR_PARSE_FILE_READ;
    }
    if (fread(&aptpoly->fov, 4, 1, v32) != 1)
    {
        ret = MI_EPTZ_ERR_PARSE_FILE_READ;
    }
    fclose(v32);
    aptpoly->inv_ru180 = 1.0f / aptpoly->ru180;
    aptpoly->src_img_xc = alin_xc;
    aptpoly->src_img_yc = alin_yc;
    aptpoly->radius = alin_fisheye_radius;
    ret = world2cam_init_trdu(trdu0to180_path, &aptpoly->trdu0);
    if (ret == MI_EPTZ_ERR_NONE)
    {
        ret = world2cam_init_trdu(trdu180to220_path, &aptpoly->trdu1);
    }
    aptpoly->ru180_Q15 = FloatoQ15(aptpoly->ru180);
    aptpoly->rd180_Q15 = FloatoQ15(aptpoly->rd180);
    aptpoly->rumax_Q15 = FloatoQ15(aptpoly->rumax);
    aptpoly->rdmax_Q15 = FloatoQ15(aptpoly->rdmax);
    aptpoly->radius_Q15 = FloatoQ15(aptpoly->radius);
    aptpoly->fov_Q15 = FloatoQ15(aptpoly->fov);
    aptpoly->inv_ru180_Q15 = FloatoQ15(aptpoly->inv_ru180);
    return ret;
}

int world2cam_FTheta_init(LDCpoly *aptpoly, int alin_xc, int alin_yc, int alin_fisheye_radius)
{
    int ret = MI_EPTZ_ERR_NONE;

    if (alin_xc == -1 && alin_yc == -1)
    {
        ret = MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;
        return ret;
    }
    aptpoly->src_img_xc = alin_xc;
    aptpoly->src_img_yc = alin_yc;
    aptpoly->radius = alin_fisheye_radius;
    aptpoly->radius_Q15 = FloatoQ15(aptpoly->radius);
    return ret;
}

int world2cam_poly_zoom_lens_init(LDCpoly **ppoly, file_path_data *aptfile_path, int alin_xc, int alin_yc, int alin_fisheye_radius, int alin_xc_offset, int alin_yc_offset, int poly_num)
{
    int ret = MI_EPTZ_ERR_NONE;
    int v8 = 0;
    int i;
    int v20 = 0;
    LDCpoly **ppoly2 = ppoly;
    LDCpoly *v28;
    mi_eptz_chnattr_t *ptchnattr;
    char *calibPolyBinAddr;

    v28 = *ppoly2;
    ptchnattr = v28->ptchnattr;
    if (!ptchnattr)
    {
        ret = MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;
        return ret;
    }
    calibPolyBinAddr = ptchnattr->pCalibPolyBinAddr;
    for (i = 0; i < poly_num; i++)
    {
        if (!i)
        {
            v8 += 4;
        }
        v28 = ppoly2[i];
        v28->src_img_width = *(int *)(calibPolyBinAddr + v8);
        v8 += 4;
        v28->src_img_height = *(int *)(calibPolyBinAddr + v8);
        v8 += 4;
        v28->ru180 = *(float *)(calibPolyBinAddr + v8);
        v8 += 4;
        v28->rd180 = *(float *)(calibPolyBinAddr + v8);
        v8 += 4;
        v28->rumax = *(float *)(calibPolyBinAddr + v8);
        v8 += 4;
        v28->rdmax = *(float *)(calibPolyBinAddr + v8);
        v8 += 4;
        v28->fov = *(float *)(calibPolyBinAddr + v8);
        v8 += 4;
        v20 = world2cam_init_trdu_new_set((int *)(calibPolyBinAddr + v8), &v28->trdu0);
        v8 += v20;
        v20 = world2cam_init_trdu_new_set((int *)(calibPolyBinAddr + v8), &v28->trdu1);
        v8 += v20;
        v28->inv_ru180 = 1.0f / v28->ru180;
        v28->focal = world2cam_poly_focal_cal(v28->fov, v28->rumax);
        v28->src_img_xc = alin_xc;
        v28->src_img_yc = alin_yc;
        v28->radius = alin_fisheye_radius;
        v28->ru180_Q15 = FloatoQ15(v28->ru180);
        v28->rd180_Q15 = FloatoQ15(v28->rd180);
        v28->rumax_Q15 = FloatoQ15(v28->rumax);
        v28->rdmax_Q15 = FloatoQ15(v28->rdmax);
        v28->radius_Q15 = FloatoQ15(v28->radius);
        v28->fov_Q15 = FloatoQ15(v28->fov);
        v28->inv_ru180_Q15 = FloatoQ15(v28->inv_ru180);
    }
    return ret;
}

int world2cam_init(world2cam *world2cam_data, file_path_data *aptfile_path, int alin_xc, int alin_yc, int alin_fisheye_radius, int alin_xc_offset, int alin_yc_offset, int calib_type)
{
    int ret = MI_EPTZ_ERR_NONE;
    int poly_num;

    world2cam_data->infinite_r = 0xffffffff;
    world2cam_data->D1_Q15 = IntoQ15(1);
    switch (calib_type)
    {
    case 1:
        ret = world2cam_poly_new_init(&world2cam_data->ldc_poly, aptfile_path, alin_xc, alin_yc, alin_fisheye_radius, alin_xc_offset, alin_yc_offset);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            if (DEB_MSG_LEVL & 1)
            {
                printf("ERROR: can't init poly, Calib_type:%d\n", calib_type);
            }
            ret = MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;
            return ret;
        }
        break;
    case 2:
        ret = world2cam_FTheta_init(&world2cam_data->ldc_poly, alin_xc, alin_yc, alin_fisheye_radius);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            if (DEB_MSG_LEVL & 1)
            {
                printf("ERROR: can't init poly, Calib_type:%d\n", calib_type);
            }
            ret = MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;
            return ret;
        }
        break;
    case 3:
        poly_num = world2cam_data->poly_num;
        ret = world2cam_poly_zoom_lens_init(world2cam_data->ppoly, aptfile_path, alin_xc, alin_yc, alin_fisheye_radius, alin_xc_offset, alin_yc_offset, poly_num);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            if (DEB_MSG_LEVL & 1)
            {
                printf("ERROR: can't init poly, Calib_type:%d\n", calib_type);
            }
            ret = MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;
            return ret;
        }
        break;
    default:
        ret = world2cam_poly_init(&world2cam_data->ldc_poly, aptfile_path, alin_xc, alin_yc, alin_fisheye_radius, alin_xc_offset, alin_yc_offset);
        if (ret != MI_EPTZ_ERR_NONE)
        {
            if (DEB_MSG_LEVL & 1)
            {
                printf("ERROR: can't init poly, Calib_type:%d\n", calib_type);
            }
            ret = MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;
            return ret;
        }
        break;
    }
    if (world2cam_data->ldc_poly.rdmax < 0.0f)
    {
        world2cam_data->ldc_poly.rdmax = -world2cam_data->ldc_poly.rdmax;
        world2cam_data->ldc_poly.radius = world2cam_data->ldc_poly.radius / world2cam_data->ldc_poly.rdmax * world2cam_data->ldc_poly.rd180;
        world2cam_data->ldc_poly.radius_Q15 = FloatoQ15(world2cam_data->ldc_poly.radius);
    }
    world2cam_data->ldc_poly.focal = world2cam_poly_focal_cal(world2cam_data->ldc_poly.fov, world2cam_data->ldc_poly.rumax);
    return ret;
}

int world2cam_interpolation_LUT_find_curve0(LDCcurve *aptcurve, float ru)
{
    int i = 0;
    int ret = 0;

    for (i = 0; i < aptcurve->tnum; i++)
    {
        if (ru >= aptcurve->tend[i] && ru <= aptcurve->tend[i + 1])
        {
            ret = i;
            break;
        }
    }
    return ret;
}

int world2cam_interpolation_LUT_find_curve1(LDCcurve *aptcurve, float ru)
{
    int i = 0;
    int ret = 0;

    for (i = 0; i < aptcurve->tnum; i++)
    {
        if (ru >= aptcurve->tend[i + 1] && ru <= aptcurve->tend[i])
        {
            ret = i;
            break;
        }
    }
    return ret;
}

Q15 world2cam_interpolation_LUT_0to180(LDCcurve *aptcurve, float ru)
{
    Q15 a = 0;
    int v12 = 0;
    int v16 = 0;
    int ret = 0;
    int tru_step_inv_mul_ = 0;
    int tru_step_inv_mul__ = 0;
    int tru_step_inv_mul___sum = 0;
    int v36 = 0;
    int tsize = 0;
    float f = 0.0f;
    float tend = 0.0f;
    float tru_step_inv = 0.0f;
    float tru_step_inv_mul = 0.0f;
    short unsigned int *rdru_mapping = NULL;

    v36 = world2cam_interpolation_LUT_find_curve0(aptcurve, ru);
    rdru_mapping = aptcurve->rdru_mapping[v36];
    tend = aptcurve->tend[v36];
    tru_step_inv = aptcurve->tru_step_inv[v36];
    tsize = aptcurve->tsize[v36];
    tru_step_inv_mul = tru_step_inv * (ru - tend);
    tru_step_inv_mul_ = tru_step_inv_mul;
    f = tru_step_inv_mul - tru_step_inv_mul_;
    a = FloatoQ15(f);
    tru_step_inv_mul__ = tru_step_inv_mul_;
    tru_step_inv_mul___sum = tru_step_inv_mul__ + 1;
    tru_step_inv_mul__ = tru_step_inv_mul__ < tsize - 1 ? tru_step_inv_mul__ : tsize - 1;
    tru_step_inv_mul___sum = tru_step_inv_mul___sum < tsize - 1 ? tru_step_inv_mul___sum : tsize - 1;
    v12 = rdru_mapping[tru_step_inv_mul__];
    v16 = rdru_mapping[tru_step_inv_mul___sum];
    ret = v12 + Q15_mul(a, v16 - v12);
    return ret;
}

Q15 world2cam_interpolation_LUT_180to220(LDCcurve *aptcurve, float ru)
{
    int a = 0;
    int v12 = 0;
    int v16 = 0;
    int ret = 0;
    int tru_step_inv_mul_ = 0;
    int tru_step_inv_mul__ = 0;
    int tru_step_inv_mul___sum = 0;
    int v36 = 0;
    int tsize = 0;
    float tend = 0.0f;
    float tru_step_inv = 0.0f;
    float tru_step_inv_mul = 0.0f;
    short unsigned int *rdru_mapping = NULL;

    v36 = world2cam_interpolation_LUT_find_curve1(aptcurve, ru);
    rdru_mapping = aptcurve->rdru_mapping[v36];
    tend = aptcurve->tend[v36];
    tru_step_inv = aptcurve->tru_step_inv[v36];
    tsize = aptcurve->tsize[v36];
    tru_step_inv_mul = tru_step_inv * (ru - tend);
    tru_step_inv_mul_ = tru_step_inv_mul;
    tru_step_inv_mul__ = tru_step_inv_mul_;
    tru_step_inv_mul___sum = tru_step_inv_mul__ + 1;
    tru_step_inv_mul__ = tru_step_inv_mul__ < tsize - 1 ? tru_step_inv_mul__ : tsize - 1;
    tru_step_inv_mul___sum = tru_step_inv_mul___sum < tsize - 1 ? tru_step_inv_mul___sum : tsize - 1;
    v12 = rdru_mapping[tru_step_inv_mul__];
    v16 = rdru_mapping[tru_step_inv_mul___sum];
    ret = v12 + Q15_mul(a, v16 - v12);
    return ret;
}

void world2cam_distort_intensity_set(world2cam *world2cam_data, int distort_intensity)
{
    distort_intensity = distort_intensity >= -100 ? distort_intensity : -100;
    distort_intensity = distort_intensity < 100 ? distort_intensity : 100;
    world2cam_data->distort_intensity = distort_intensity / 1e2f;
}

void world2cam_table(world2cam *world2cam_data, Q15 xc_Q15, Q15 yc_Q15, pointQ15 *m_Q15, pointQ15 *atpxy_Q15, int calib_type)
{
    Q15 z = 0;
    unsigned int infinite_r = 0;
    Q15 cos_angle_Q15 = 0;
    Q15 sin_angle_Q15 = 0;
    Q15 a = 0;
    Q15 a2 = 0;
    float x_f = 0.0f;
    float y_f = 0.0f;
    float z_f = 0.0f;
    float len = 0.0f;
    float inv_ru180 = 0.0f;
    float angle = 0.0f;
    float infinite_r_f_mul = 0.0f;
    float infinite_r_f = 0.0f;
    float distort_intensity = 0.0f;
    float focal = 0.0f;
    float fc = 0.0f;
    float len2 = 0.0f;
    float angle2 = 0.0f;
    Q15 rd180_Q15 = 0;
    LDCpoly *ldc_poly = &world2cam_data->ldc_poly;
    LDCcurve *trdu0 = &ldc_poly->trdu0;
    LDCcurve *trdu1 = &ldc_poly->trdu1;

    inv_ru180 = ldc_poly->inv_ru180;
    infinite_r = world2cam_data->infinite_r;
    focal = ldc_poly->focal;
    fc = world2cam_data->fc;
    z = m_Q15->z;
    x_f = Q15toFloat(m_Q15->x);
    y_f = Q15toFloat(m_Q15->y);
    z_f = Q15toFloat(m_Q15->z);
    angle = atan2_sll(y_f, x_f);
    rd180_Q15 = ldc_poly->rd180_Q15;
    if (calib_type == 2)
    {
        len2 = sqrt_sll(x_f * x_f + y_f * y_f);
        angle2 = atan2_sll(len2, z_f);
        angle2 = (angle2 + angle2) / 3.1415927f;
        infinite_r_f = focal * angle2;
        infinite_r_f *= fc;
        infinite_r = FloatoQ15(infinite_r_f);
    }
    else
    {
        len = sqrt_sll(x_f * x_f + y_f * y_f);
        len *= focal;
        len *= fc;
        len *= inv_ru180;
        if (len > 1.0f)
        {
            len = 1.0f;
        }
        if (z < 0)
        {
            infinite_r = world2cam_interpolation_LUT_0to180(trdu0, len);
        }
        else
        {
            infinite_r = world2cam_interpolation_LUT_180to220(trdu1, len);
        }
    }
    if (world2cam_data->distort_intensity != 0.0f)
    {
        distort_intensity = world2cam_data->distort_intensity;
        infinite_r_f = Q15toFloat(infinite_r);
        infinite_r_f_mul = infinite_r_f * (distort_intensity * infinite_r_f * infinite_r_f * infinite_r_f * infinite_r_f + 1.0f);
        infinite_r = FloatoQ15(infinite_r_f_mul);
    }
    infinite_r = Q15_mul(infinite_r, rd180_Q15);
    cos_angle_Q15 = FloatoQ15(cosine_sll(angle));
    sin_angle_Q15 = FloatoQ15(sine_sll(angle));
    a = Q15_mul(infinite_r, cos_angle_Q15);
    a2 = Q15_mul(infinite_r, sin_angle_Q15);
    atpxy_Q15->x = Q15_add(a, xc_Q15);
    atpxy_Q15->y = Q15_add(a2, yc_Q15);
}

void zl_world2cam_table(world2cam *world2cam_data, Q15 xc_Q15, Q15 yc_Q15, pointQ15 *m_Q15, float len_scale, pointQ15 *atpxy_Q15, zoom_lens_step atstep)
{
    Q15 z = 0;
    Q15 a = 0;
    Q15 cos_angle_Q15 = 0;
    Q15 sin_angle_Q15 = 0;
    Q15 a3 = 0;
    Q15 a4 = 0;
    float x_f = 0.0f;
    float y_f = 0.0f;
    float len = 0.0f;
    Q15 a2;
    float angle = 0.0f;
    float f = 0.0f;
    float a_f = 0.0f;
    float distort_intensity = 0.0f;
    LDCpoly **ppoly = world2cam_data->ppoly;
    LDCpoly *v76;
    LDCpoly *v80;

    v76 = ppoly[atstep.step_l];
    v80 = ppoly[atstep.step_h];
    a2 = 0;
    z = m_Q15->z;
    x_f = Q15toFloat(m_Q15->x);
    y_f = Q15toFloat(m_Q15->y);
    angle = atan2_sll(y_f, x_f);
    len = sqrt_sll(x_f * x_f + y_f * y_f);
    len *= len_scale;
    len *= atstep.inv_ru180;
    if (len > 1.0f)
    {
        len = 1.0f;
    }
    if (z < 0)
    {
        a = world2cam_interpolation_LUT_0to180(&v76->trdu0, len);
        a2 = world2cam_interpolation_LUT_0to180(&v80->trdu0, len);
    }
    else
    {
        a = world2cam_interpolation_LUT_180to220(&v76->trdu1, len);
        a2 = world2cam_interpolation_LUT_180to220(&v80->trdu1, len);
    }
    a = Q15_add(Q15_mul(a, atstep.ratio_l_Q15), Q15_mul(a2, atstep.ratio_h_Q15));
    if (world2cam_data->distort_intensity != 0.0f)
    {
        distort_intensity = world2cam_data->distort_intensity;
        a_f = Q15toFloat(a);
        f = a_f * (distort_intensity * a_f * a_f * a_f * a_f + 1.0f);
        a = FloatoQ15(f);
    }
    a = Q15_mul(a, atstep.rd180_Q15);
    cos_angle_Q15 = FloatoQ15(cosine_sll(angle));
    sin_angle_Q15 = FloatoQ15(sine_sll(angle));
    a3 = Q15_mul(a, cos_angle_Q15);
    a4 = Q15_mul(a, sin_angle_Q15);
    atpxy_Q15->x = Q15_add(a3, xc_Q15);
    atpxy_Q15->y = Q15_add(a4, yc_Q15);
}
