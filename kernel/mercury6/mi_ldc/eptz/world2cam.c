#include "world2cam.h"
#include "debug.h"
#include "math-sll.h"

static void world2cam_step_inv_set(LDCcurve *aptcurve)
{
    int i;

    for (i = 0; i < aptcurve->tnum; i++)
        aptcurve->tru_step_inv[i] = (float)aptcurve->tprecision[i] / (aptcurve->tend[i + 1] - aptcurve->tend[i]);
}

int world2cam_init_trdu_new(CamFsFd fd, LDCcurve *aptcurve)
{
    int tnum = 0;
    int tprecision = 0;
    int tsize = 0;
    float tend = 0;
    int i, j;
    int offset;
    short unsigned int *ptr;

    CamFsRead(fd, &tnum, 4);
    aptcurve->tnum = tnum;
    for (i = 0; i < tnum; i++)
    {
        CamFsRead(fd, &tprecision, 4);
        aptcurve->tprecision[i] = tprecision;
    }
    for (i = 0; i < tnum; i++)
    {
        CamFsRead(fd, &tend, 4);
        aptcurve->tend[i] = tend;
    }
    CamFsRead(fd, &tend, 4);
    aptcurve->tend[i] = tend;
    if (tnum < 1)
        return MI_EPTZ_ERR_NONE;

    world2cam_step_inv_set(aptcurve);

    offset = 0;
    for (i = 0; i < tnum; i++)
    {
        ptr = aptcurve->ptmap + offset;
        CamFsRead(fd, &tsize, 4);
        aptcurve->tsize[i] = tsize;
        aptcurve->rdru_mapping[i] = ptr;
        for (j = 0; j < tsize; j++)
        {
            CamFsRead(fd, ptr, 2);
            ptr++;
        }
        offset += tsize;
    }

    return MI_EPTZ_ERR_NONE;
}

int world2cam_init_trdu_new_set(int *aptsrc, LDCcurve *aptcurve)
{
    int tnum = aptsrc[0];
    int i, j;
    int pos;
    int offset;
    short unsigned int *ptr;
    short unsigned int *src;

    aptcurve->tnum = tnum;
    if (tnum < 1)
    {
        aptcurve->tend[0] = *(float *)&aptsrc[1];
        return 8;
    }
    for (i = 0; i < tnum; i++)
        aptcurve->tprecision[i] = aptsrc[1 + i];
    for (i = 0; i < tnum; i++)
        aptcurve->tend[i] = *(float *)&aptsrc[1 + tnum + i];
    aptcurve->tend[tnum] = *(float *)&aptsrc[1 + 2 * tnum];

    world2cam_step_inv_set(aptcurve);

    pos = (2 * tnum + 2) * 4;
    offset = 0;
    for (i = 0; i < tnum; i++)
    {
        int tsize = *(int *)((char *)aptsrc + pos);

        pos += 4;
        ptr = aptcurve->ptmap + offset;
        aptcurve->tsize[i] = tsize;
        aptcurve->rdru_mapping[i] = ptr;
        src = (short unsigned int *)((char *)aptsrc + pos);
        for (j = 0; j < tsize; j++)
            ptr[j] = src[j];
        if (tsize > 0)
            pos += tsize * 2;
        offset += tsize;
    }

    return pos;
}

static int world2cam_trdu_size_get(const int *src, int size)
{
    int tnum, tsize;
    int pos, total = 0;
    int i;

    if (size < 8)
        return -1;
    tnum = src[0];
    if (tnum < 1)
        return 8;
    if (tnum > 4)
        return -1;

    pos = (2 * tnum + 2) * 4;
    for (i = 0; i < tnum; i++)
    {
        if (pos + 4 > size)
            return -1;
        tsize = *(const int *)((const char *)src + pos);
        if (tsize < 1 || tsize > W2C_PTMAP_SIZE / 2 - total)
            return -1;
        total += tsize;
        pos += 4 + tsize * 2;
    }

    return pos <= size ? pos : -1;
}

static int world2cam_poly_data_set(LDCpoly *aptpoly, int *src, int size)
{
    int size0, size1;

    if (src == NULL || size < 28)
        return -1;
    size0 = world2cam_trdu_size_get(src + 7, size - 28);
    if (size0 < 0)
        return -1;
    size1 = world2cam_trdu_size_get((int *)((char *)(src + 7) + size0), size - 28 - size0);
    if (size1 < 0)
        return -1;

    aptpoly->src_img_width = src[0];
    aptpoly->src_img_height = src[1];
    aptpoly->ru180 = *(float *)&src[2];
    aptpoly->rd180 = *(float *)&src[3];
    aptpoly->rumax = *(float *)&src[4];
    aptpoly->rdmax = *(float *)&src[5];
    aptpoly->fov = *(float *)&src[6];
    world2cam_init_trdu_new_set(src + 7, &aptpoly->trdu0);
    world2cam_init_trdu_new_set((int *)((char *)(src + 7) + size0), &aptpoly->trdu1);

    return 28 + size0 + size1;
}

int world2cam_init_trdu(char *path, LDCcurve *aptcurve)
{
    CamFsFd fd;
    int tnum = 0;
    int tprecision = 0;
    int tsize = 0;
    float tend = 0;
    int i, j;
    int offset;
    short unsigned int *ptr;

    if (CamFsOpen(&fd, path, 0, 0777) != CAM_FS_OK)
    {
        EPTZ_ERR("ERROR: can't open rd/ru bin file\n");
        return MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;
    }

    CamFsRead(fd, &tnum, 4);
    aptcurve->tnum = tnum;
    for (i = 0; i < tnum; i++)
    {
        CamFsRead(fd, &tprecision, 4);
        aptcurve->tprecision[i] = tprecision;
    }
    for (i = 0; i < tnum; i++)
    {
        CamFsRead(fd, &tend, 4);
        aptcurve->tend[i] = tend;
    }
    CamFsRead(fd, &tend, 4);
    aptcurve->tend[i] = tend;
    if (tnum > 0)
    {
        world2cam_step_inv_set(aptcurve);

        offset = 0;
        for (i = 0; i < tnum; i++)
        {
            ptr = aptcurve->ptmap + offset;
            CamFsRead(fd, &tsize, 4);
            aptcurve->tsize[i] = tsize;
            aptcurve->rdru_mapping[i] = ptr;
            for (j = 0; j < tsize; j++)
            {
                CamFsRead(fd, ptr, 2);
                ptr++;
            }
            offset += tsize;
        }
    }
    CamFsClose(fd);

    return MI_EPTZ_ERR_NONE;
}

float world2cam_poly_focal_cal(float fov, float rumax)
{
    float half_fov;

    if (fov <= 0)
        return 1.0f;

    if (fov == 180.0f)
        half_fov = 1.5699236f;
    else
        half_fov = fov * 0.008726646f;

    return (float)(int)(__builtin_fabsf(rumax / tan_sll(half_fov)) * 1000.0f) * 0.001f;
}

void world2cam_fc_set(float fc, world2cam *world2cam_data)
{
    if (fc > 0)
    {
        if (fc > 10.0f)
            fc = 10.0f;
        world2cam_data->fc = fc;
    }
    else
    {
        world2cam_data->fc = 1.0f;
    }
}

static void world2cam_poly_fix_set(LDCpoly *aptpoly)
{
    aptpoly->ru180_Q15 = FloatoQ15(aptpoly->ru180);
    aptpoly->rd180_Q15 = FloatoQ15(aptpoly->rd180);
    aptpoly->rumax_Q15 = FloatoQ15(aptpoly->rumax);
    aptpoly->rdmax_Q15 = FloatoQ15(aptpoly->rdmax);
    aptpoly->radius_Q15 = FloatoQ15(aptpoly->radius);
    aptpoly->fov_Q15 = FloatoQ15(aptpoly->fov);
    aptpoly->inv_ru180_Q15 = FloatoQ15(aptpoly->inv_ru180);
}

int world2cam_poly_new_init(LDCpoly *aptpoly, file_path_data *aptfile_path, int alin_xc, int alin_yc, int alin_fisheye_radius, int alin_xc_offset, int alin_yc_offset)
{
    CamFsFd fd;
    int ret;

    if (aptpoly->ptchnattr == NULL)
    {
        if (CamFsOpen(&fd, aptfile_path->tpoly_new_path, 0, 0777) != CAM_FS_OK)
        {
            EPTZ_ERR("ERROR: can't open poly bin file\n");
            return MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;
        }
        CamFsRead(fd, &aptpoly->src_img_width, 4);
        CamFsRead(fd, &aptpoly->src_img_height, 4);
        CamFsRead(fd, &aptpoly->ru180, 4);
        CamFsRead(fd, &aptpoly->rd180, 4);
        CamFsRead(fd, &aptpoly->rumax, 4);
        CamFsRead(fd, &aptpoly->rdmax, 4);
        CamFsRead(fd, &aptpoly->fov, 4);
        world2cam_init_trdu_new(fd, &aptpoly->trdu0);
        ret = world2cam_init_trdu_new(fd, &aptpoly->trdu1);
        CamFsClose(fd);
    }
    else
    {
        ret = MI_EPTZ_ERR_NONE;
        if (world2cam_poly_data_set(aptpoly, aptpoly->ptchnattr->pCalibPolyBinAddr, aptpoly->ptchnattr->u32CalibPolyBinSize) < 0)
        {
            EPTZ_ERR("ERROR: invalid calibration data\n");
            return MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;
        }
    }

    aptpoly->inv_ru180 = 1.0f / aptpoly->ru180;
    if ((alin_xc & alin_yc) == -1)
    {
        alin_xc = alin_xc_offset + aptpoly->src_img_width / 2;
        alin_yc = alin_yc_offset + aptpoly->src_img_height / 2;
    }
    aptpoly->src_img_xc = alin_xc;
    aptpoly->src_img_yc = alin_yc;
    aptpoly->radius = alin_fisheye_radius;
    world2cam_poly_fix_set(aptpoly);

    return ret;
}

int world2cam_poly_init(LDCpoly *aptpoly, file_path_data *aptfile_path, int alin_xc, int alin_yc, int alin_fisheye_radius, int alin_xc_offset, int alin_yc_offset)
{
    CamFsFd fd;
    int ret;

    if (CamFsOpen(&fd, aptfile_path->tpoly_path, 0, 0777) != CAM_FS_OK)
    {
        EPTZ_ERR("ERROR: can't open poly bin file\n");
        return MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;
    }
    CamFsRead(fd, &aptpoly->src_img_width, 4);
    CamFsRead(fd, &aptpoly->src_img_height, 4);
    CamFsRead(fd, &aptpoly->ru180, 4);
    CamFsRead(fd, &aptpoly->rd180, 4);
    CamFsRead(fd, &aptpoly->rumax, 4);
    CamFsRead(fd, &aptpoly->rdmax, 4);
    CamFsRead(fd, &aptpoly->fov, 4);
    CamFsClose(fd);

    aptpoly->inv_ru180 = 1.0f / aptpoly->ru180;
    if ((alin_xc & alin_yc) == -1)
    {
        alin_xc = alin_xc_offset + aptpoly->src_img_width / 2;
        alin_yc = alin_yc_offset + aptpoly->src_img_height / 2;
    }
    aptpoly->src_img_xc = alin_xc;
    aptpoly->src_img_yc = alin_yc;
    aptpoly->radius = alin_fisheye_radius;
    world2cam_init_trdu(aptfile_path->trdu0to180_path, &aptpoly->trdu0);
    ret = world2cam_init_trdu(aptfile_path->trdu180to220_path, &aptpoly->trdu1);
    world2cam_poly_fix_set(aptpoly);

    return ret;
}

int world2cam_poly_num_get(mi_eptz_chnattr_t *ptchnattr)
{
    int poly_num;

    if (ptchnattr == NULL || ptchnattr->pCalibPolyBinAddr == NULL || ptchnattr->u32CalibPolyBinSize < 4)
        return 0;
    poly_num = *(int *)ptchnattr->pCalibPolyBinAddr;
    if (poly_num < 1 || poly_num > (int)ptchnattr->u32CalibPolyBinSize / 44)
        return 0;

    return poly_num;
}

int world2cam_poly_zoom_lens_init(LDCpoly **ppoly, int alin_xc, int alin_yc, int alin_fisheye_radius, int alin_xc_offset, int alin_yc_offset, int poly_num)
{
    mi_eptz_chnattr_t *ptchnattr;
    char *src;
    int size, len;
    int i;

    if (ppoly == NULL || poly_num < 1)
        return MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;

    ptchnattr = ppoly[0]->ptchnattr;
    src = (char *)ptchnattr->pCalibPolyBinAddr + 4;
    size = ptchnattr->u32CalibPolyBinSize - 4;
    for (i = 0; i < poly_num; i++)
    {
        LDCpoly *ptpoly = ppoly[i];

        len = world2cam_poly_data_set(ptpoly, (int *)src, size);
        if (len < 0)
        {
            EPTZ_ERR("ERROR: invalid calibration data %d\n", i);
            return MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;
        }
        src += len;
        size -= len;

        ptpoly->inv_ru180 = 1.0f / ptpoly->ru180;
        ptpoly->focal = world2cam_poly_focal_cal(ptpoly->fov, ptpoly->rumax);
        if ((alin_xc & alin_yc) == -1)
        {
            ptpoly->src_img_xc = alin_xc_offset + ptpoly->src_img_width / 2;
            ptpoly->src_img_yc = alin_yc_offset + ptpoly->src_img_height / 2;
        }
        else
        {
            ptpoly->src_img_xc = alin_xc;
            ptpoly->src_img_yc = alin_yc;
        }
        ptpoly->radius = alin_fisheye_radius;
        world2cam_poly_fix_set(ptpoly);
    }

    return MI_EPTZ_ERR_NONE;
}

int world2cam_FTheta_init(LDCpoly *aptpoly, int alin_xc, int alin_yc, int alin_fisheye_radius)
{
    if ((alin_xc & alin_yc) == -1)
        return MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;

    aptpoly->src_img_xc = alin_xc;
    aptpoly->src_img_yc = alin_yc;
    aptpoly->radius = alin_fisheye_radius;
    aptpoly->radius_Q15 = FloatoQ15(aptpoly->radius);

    return MI_EPTZ_ERR_NONE;
}

int world2cam_init(world2cam *world2cam_data, file_path_data *aptfile_path, int alin_xc, int alin_yc, int alin_fisheye_radius, int alin_xc_offset, int alin_yc_offset, int calib_type)
{
    LDCpoly *ptpoly = &world2cam_data->ldc_poly;
    int ret;

    world2cam_data->infinite_r = 0xFFFFFFFF;
    world2cam_data->D1_Q15 = IntoQ15(1);

    if (calib_type == 1)
        ret = world2cam_poly_new_init(ptpoly, aptfile_path, alin_xc, alin_yc, alin_fisheye_radius, alin_xc_offset, alin_yc_offset);
    else if (calib_type == 2)
        ret = world2cam_FTheta_init(ptpoly, alin_xc, alin_yc, alin_fisheye_radius);
    else if (calib_type == 3)
        ret = world2cam_poly_zoom_lens_init(world2cam_data->ppoly, alin_xc, alin_yc, alin_fisheye_radius, alin_xc_offset, alin_yc_offset,
                                            world2cam_data->poly_num);
    else
        ret = world2cam_poly_init(ptpoly, aptfile_path, alin_xc, alin_yc, alin_fisheye_radius, alin_xc_offset, alin_yc_offset);

    if (ret != MI_EPTZ_ERR_NONE)
    {
        EPTZ_ERR("ERROR: can't init poly\n");
        return MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;
    }

    if (ptpoly->rdmax < 0)
    {
        float rdmax = ptpoly->rdmax;

        ptpoly->rdmax = -rdmax;
        ptpoly->radius = (-ptpoly->radius / rdmax) * ptpoly->rd180;
        ptpoly->radius_Q15 = FloatoQ15(ptpoly->radius);
    }

    ptpoly->focal = world2cam_poly_focal_cal(ptpoly->fov, ptpoly->rumax);

    return MI_EPTZ_ERR_NONE;
}

int world2cam_interpolation_LUT_find_curve0(LDCcurve *aptcurve, float ru)
{
    int tnum = aptcurve->tnum;

    if (tnum > 0 && (ru < aptcurve->tend[0] || ru > aptcurve->tend[1]))
    {
        if (tnum == 1)
            return 0;
        if (ru >= aptcurve->tend[1] && ru <= aptcurve->tend[2])
            return 1;
        if (tnum == 2)
            return 0;
        if (ru >= aptcurve->tend[2] && ru <= aptcurve->tend[3])
            return 2;
        if (tnum == 3)
            return 0;
        if (ru >= aptcurve->tend[3] && ru <= aptcurve->tend[4])
            return 3;
    }

    return 0;
}

int world2cam_interpolation_LUT_find_curve1(LDCcurve *aptcurve, float ru)
{
    int tnum = aptcurve->tnum;

    if (tnum > 0 && (ru < aptcurve->tend[1] || ru > aptcurve->tend[0]))
    {
        if (tnum == 1)
            return 0;
        if (ru >= aptcurve->tend[2] && ru <= aptcurve->tend[1])
            return 1;
        if (tnum == 2)
            return 0;
        if (ru >= aptcurve->tend[3] && ru <= aptcurve->tend[2])
            return 2;
        if (tnum == 3)
            return 0;
        if (ru >= aptcurve->tend[4] && ru <= aptcurve->tend[3])
            return 3;
    }

    return 0;
}

Q15 world2cam_interpolation_LUT_0to180(LDCcurve *aptcurve, float ru)
{
    int curve = world2cam_interpolation_LUT_find_curve0(aptcurve, ru);
    int last = aptcurve->tsize[curve] - 1;
    short unsigned int *map = aptcurve->rdru_mapping[curve];
    float pos = (ru - aptcurve->tend[curve]) * aptcurve->tru_step_inv[curve];
    int index = (int)pos;
    Q15 ratio_Q15 = FloatoQ15(pos - (float)index);
    int lo = index < last ? index : last;
    int hi = index + 1 <= last ? index + 1 : last;

    return Q15_mul(ratio_Q15, map[hi] - map[lo]) + map[lo];
}

Q15 world2cam_interpolation_LUT_180to220(LDCcurve *aptcurve, float ru)
{
    int curve = world2cam_interpolation_LUT_find_curve1(aptcurve, ru);
    int last = aptcurve->tsize[curve] - 1;
    short unsigned int *map = aptcurve->rdru_mapping[curve];
    int index = (int)((ru - aptcurve->tend[curve]) * aptcurve->tru_step_inv[curve]);
    Q15 ratio_Q15 = 0;
    int lo = index < last ? index : last;
    int hi = index + 1 <= last ? index + 1 : last;

    return Q15_mul(ratio_Q15, map[hi] - map[lo]) + map[lo];
}

void world2cam_distort_intensity_set(world2cam *world2cam_data, int distort_intensity)
{
    if (distort_intensity < -100)
        distort_intensity = -100;
    if (distort_intensity > 99)
        distort_intensity = 100;
    world2cam_data->distort_intensity = (float)distort_intensity * 0.01f;
}

int world2cam_pixel_size_is_valid(world2cam *world2cam_data)
{
    return world2cam_data->pixel_size >= 0.9 && world2cam_data->pixel_size <= 10.0f;
}

int zoom_lens_step_calculation(float focal, int *step_l, int *step_h, int poly_num, LDCpoly **ppoly)
{
    int i;

    for (i = 1; i < poly_num; i++)
    {
        if (ppoly[i]->focal <= ppoly[i - 1]->focal)
            return 1;
    }
    if (poly_num < 1)
        return 1;

    if (focal < ppoly[0]->focal)
    {
        *step_l = 0;
        *step_h = 0;
        return 0;
    }
    if (focal >= ppoly[poly_num - 1]->focal)
    {
        *step_l = poly_num - 1;
        *step_h = poly_num - 1;
        return 0;
    }
    for (i = 0; focal >= ppoly[i + 1]->focal; i++)
        ;
    *step_l = i;
    *step_h = i + 1;

    return 0;
}

static Q15 zl_world2cam_rd_get(LDCpoly *ptpoly, Q15 z_Q15, float ru)
{
    if (z_Q15 < 0)
        return world2cam_interpolation_LUT_0to180(&ptpoly->trdu0, ru);

    return world2cam_interpolation_LUT_180to220(&ptpoly->trdu1, ru);
}

void zl_world2cam_table(world2cam *world2cam_data, Q15 xc_Q15, Q15 yc_Q15, pointQ15 *m_Q15, pointQ15 *atpxy_Q15, zoom_lens_step *aptstep)
{
    LDCpoly *ptpoly_l = world2cam_data->ppoly[aptstep->step_l];
    LDCpoly *ptpoly_h = world2cam_data->ppoly[aptstep->step_h];
    float x = Q15toFloat(m_Q15->x);
    float y = Q15toFloat(m_Q15->y);
    float phi = atan2_sll(y, x);
    float ru = aptstep->focal * aptstep->inv_ru180 * sqrt_sll(y * y + x * x);
    float rd;
    Q15 rd_Q15;
    Q15 r_Q15;

    if (ru > 1.0f)
        ru = 1.0f;
    rd_Q15 = Q15_add(Q15_mul(zl_world2cam_rd_get(ptpoly_l, m_Q15->z, ru), aptstep->ratio_l_Q15),
                     Q15_mul(zl_world2cam_rd_get(ptpoly_h, m_Q15->z, ru), aptstep->ratio_h_Q15));
    if (world2cam_data->distort_intensity != 0)
    {
        rd = Q15toFloat(rd_Q15);
        rd_Q15 = FloatoQ15(rd + rd * rd * rd * rd * world2cam_data->distort_intensity * rd);
    }

    r_Q15 = Q15_mul(rd_Q15, aptstep->rd180_Q15);
    atpxy_Q15->x = Q15_add(Q15_mul(r_Q15, FloatoQ15(cosine_sll(phi))), xc_Q15);
    atpxy_Q15->y = Q15_add(Q15_mul(r_Q15, FloatoQ15(sine_sll(phi))), yc_Q15);
}

void world2cam_table(world2cam *world2cam_data, Q15 xc_Q15, Q15 yc_Q15, pointQ15 *m_Q15, pointQ15 *atpxy_Q15, int calib_type)
{
    float inv_ru180 = world2cam_data->ldc_poly.inv_ru180;
    float focal = world2cam_data->ldc_poly.focal;
    float fc = world2cam_data->fc;
    Q15 rd180_Q15 = world2cam_data->ldc_poly.rd180_Q15;
    float x = Q15toFloat(m_Q15->x);
    float y = Q15toFloat(m_Q15->y);
    float z = Q15toFloat(m_Q15->z);
    float phi = atan2_sll(y, x);
    float r2 = y * y + x * x;
    float ru;
    float rd;
    Q15 rd_Q15;
    Q15 r_Q15;
    Q15 cos_Q15, sin_Q15;

    if (calib_type == 2)
    {
        rd_Q15 = FloatoQ15(focal * fc * 0.6366198f * atan2_sll(sqrt_sll(r2), z));
    }
    else
    {
        ru = inv_ru180 * focal * fc * sqrt_sll(r2);
        if (ru > 1.0f)
            ru = 1.0f;
        if (m_Q15->z >= 0)
            rd_Q15 = world2cam_interpolation_LUT_180to220(&world2cam_data->ldc_poly.trdu1, ru);
        else
            rd_Q15 = world2cam_interpolation_LUT_0to180(&world2cam_data->ldc_poly.trdu0, ru);
    }

    if (world2cam_data->distort_intensity != 0)
    {
        rd = Q15toFloat(rd_Q15);
        rd_Q15 = FloatoQ15(rd + rd * rd * rd * rd * world2cam_data->distort_intensity * rd);
    }

    r_Q15 = Q15_mul(rd_Q15, rd180_Q15);
    cos_Q15 = FloatoQ15(cosine_sll(phi));
    sin_Q15 = FloatoQ15(sine_sll(phi));
    atpxy_Q15->x = Q15_add(Q15_mul(r_Q15, cos_Q15), xc_Q15);
    atpxy_Q15->y = Q15_add(Q15_mul(r_Q15, sin_Q15), yc_Q15);
}
