#include <stddef.h>
#include "world2cam.h"
#include "debug.h"
#include "math-sll.h"

typedef int w2c_int __attribute__((aligned(2), may_alias));
typedef float w2c_float __attribute__((aligned(2), may_alias));

static void world2cam_step_inv_set(LDCcurve *aptcurve, int tnum)
{
    int i;

    for (i = 0; i < tnum; i++)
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
    if (tnum > W2C_CURVE_NUM_MAX)
    {
        EPTZ_ERR("ERROR: wrong rd/ru table\n");
        return MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;
    }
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

    world2cam_step_inv_set(aptcurve, tnum);

    offset = 0;
    for (i = 0; i < tnum; i++)
    {
        ptr = aptcurve->ptmap + offset;
        CamFsRead(fd, &tsize, 4);
        if (tsize < 0 || tsize > W2C_PTMAP_SIZE / 2 - offset)
        {
            EPTZ_ERR("ERROR: wrong rd/ru table\n");
            return MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;
        }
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
    const w2c_int *head = (const w2c_int *)aptsrc;
    int tnum = head[0];
    int i, j;
    int pos;
    int offset;
    short unsigned int *ptr;
    short unsigned int *src;

    aptcurve->tnum = tnum;
    if (tnum < 1)
    {
        aptcurve->tend[0] = *(const w2c_float *)&head[1];
        return 8;
    }
    for (i = 0; i < tnum; i++)
        aptcurve->tprecision[i] = head[1 + i];
    for (i = 0; i < tnum; i++)
        aptcurve->tend[i] = *(const w2c_float *)&head[1 + tnum + i];
    aptcurve->tend[tnum] = *(const w2c_float *)&head[1 + 2 * tnum];

    world2cam_step_inv_set(aptcurve, tnum);

    pos = (2 * tnum + 2) * 4;
    offset = 0;
    for (i = 0; i < tnum; i++)
    {
        int tsize = *(const w2c_int *)((char *)aptsrc + pos);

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

static int world2cam_trdu_size_get(const char *src, int size)
{
    int tnum, tsize;
    int pos, total = 0;
    int i;

    if (size < 8)
        return -1;
    tnum = *(const w2c_int *)src;
    if (tnum < 1)
        return 8;
    if (tnum > W2C_CURVE_NUM_MAX)
        return -1;

    pos = (2 * tnum + 2) * 4;
    for (i = 0; i < tnum; i++)
    {
        if (pos + 4 > size)
            return -1;
        tsize = *(const w2c_int *)(src + pos);
        if (tsize < 0 || tsize > W2C_PTMAP_SIZE / 2 - total)
            return -1;
        total += tsize;
        pos += 4 + tsize * 2;
    }

    return pos <= size ? pos : -1;
}

static int world2cam_poly_data_check(mi_eptz_chnattr_t *ptchnattr, int offset)
{
    char *src = (char *)ptchnattr->pCalibPolyBinAddr;
    int size = ptchnattr->u32CalibPolyBinSize;
    int len, i;

    if (src == NULL)
        return -1;
    if (size == 0)
        size = 0x7fffffff;
    offset += 28;
    for (i = 0; i < 2; i++)
    {
        if (offset > size)
            return -1;
        len = world2cam_trdu_size_get(src + offset, size - offset);
        if (len < 0)
            return -1;
        offset += len;
    }

    return 0;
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
    if (tnum > W2C_CURVE_NUM_MAX)
    {
        EPTZ_ERR("ERROR: wrong rd/ru table\n");
        CamFsClose(fd);
        return MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;
    }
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
        world2cam_step_inv_set(aptcurve, tnum);

        offset = 0;
        for (i = 0; i < tnum; i++)
        {
            ptr = aptcurve->ptmap + offset;
            CamFsRead(fd, &tsize, 4);
            if (tsize < 0 || tsize > W2C_PTMAP_SIZE / 2 - offset)
            {
                EPTZ_ERR("ERROR: wrong rd/ru table\n");
                CamFsClose(fd);
                return MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;
            }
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
        if (fc > 50.0f)
            fc = 50.0f;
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

static void world2cam_poly_head_set(LDCpoly *aptpoly, char *src)
{
    aptpoly->src_img_width = *(const w2c_int *)src;
    aptpoly->src_img_height = *(const w2c_int *)(src + 4);
    aptpoly->ru180 = *(const w2c_float *)(src + 8);
    aptpoly->rd180 = *(const w2c_float *)(src + 12);
    aptpoly->rumax = *(const w2c_float *)(src + 16);
    aptpoly->rdmax = *(const w2c_float *)(src + 20);
    aptpoly->fov = *(const w2c_float *)(src + 24);
}

int world2cam_poly_new_init(LDCpoly *aptpoly, file_path_data *aptfile_path, int alin_xc, int alin_yc, int alin_fisheye_radius, int alin_xc_offset, int alin_yc_offset)
{
    CamFsFd fd;
    int ret;
    int offset;
    char *src;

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
        ret = world2cam_init_trdu_new(fd, &aptpoly->trdu0);
        if (ret == MI_EPTZ_ERR_NONE)
            ret = world2cam_init_trdu_new(fd, &aptpoly->trdu1);
        CamFsClose(fd);
        if (ret != MI_EPTZ_ERR_NONE)
            return ret;
    }
    else
    {
        if (world2cam_poly_data_check(aptpoly->ptchnattr, 0) != 0)
        {
            EPTZ_ERR("ERROR: invalid calibration data\n");
            return MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;
        }
        src = (char *)aptpoly->ptchnattr->pCalibPolyBinAddr;
        world2cam_poly_head_set(aptpoly, src);
        offset = 28;
        offset += world2cam_init_trdu_new_set((int *)(src + offset), &aptpoly->trdu0);
        world2cam_init_trdu_new_set((int *)(src + offset), &aptpoly->trdu1);
        ret = MI_EPTZ_ERR_NONE;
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
    ret = world2cam_init_trdu(aptfile_path->trdu0to180_path, &aptpoly->trdu0);
    if (ret != MI_EPTZ_ERR_NONE)
        return ret;
    ret = world2cam_init_trdu(aptfile_path->trdu180to220_path, &aptpoly->trdu1);
    world2cam_poly_fix_set(aptpoly);

    return ret;
}

int world2cam_poly_zoom_lens_init(LDCpoly **ppoly, file_path_data *aptfile_path, int alin_xc, int alin_yc, int alin_fisheye_radius, int alin_xc_offset, int alin_yc_offset, int poly_num)
{
    int ret = MI_EPTZ_ERR_NONE;
    int i;
    int offset = 0;
    int src_xc = alin_xc;
    int src_yc = alin_yc;
    char *src;
    LDCpoly *aptpoly;

    if (poly_num < 1 || ppoly[0]->ptchnattr == NULL)
        return MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;

    src = (char *)ppoly[0]->ptchnattr->pCalibPolyBinAddr;
    for (i = 0; i < poly_num; i++)
    {
        aptpoly = ppoly[i];
        if (i == 0)
            offset += 4;
        if (world2cam_poly_data_check(aptpoly->ptchnattr, offset) != 0)
        {
            EPTZ_ERR("ERROR: invalid calibration data %d\n", i);
            return MI_EPTZ_ERR_NOT_INIT_WORLD2CAM;
        }
        world2cam_poly_head_set(aptpoly, src + offset);
        offset += 28;
        offset += world2cam_init_trdu_new_set((int *)(src + offset), &aptpoly->trdu0);
        offset += world2cam_init_trdu_new_set((int *)(src + offset), &aptpoly->trdu1);
        aptpoly->inv_ru180 = 1.0f / aptpoly->ru180;
        aptpoly->focal = world2cam_poly_focal_cal(aptpoly->fov, aptpoly->rumax);
        if ((alin_xc & alin_yc) == -1)
        {
            src_xc = alin_xc_offset + aptpoly->src_img_width / 2;
            src_yc = alin_yc_offset + aptpoly->src_img_height / 2;
        }
        aptpoly->src_img_xc = src_xc;
        aptpoly->src_img_yc = src_yc;
        aptpoly->radius = alin_fisheye_radius;
        world2cam_poly_fix_set(aptpoly);
    }

    return ret;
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

    if (calib_type == 2)
        ret = world2cam_FTheta_init(ptpoly, alin_xc, alin_yc, alin_fisheye_radius);
    else if (calib_type == 3)
        ret = world2cam_poly_zoom_lens_init(world2cam_data->ppoly, aptfile_path, alin_xc, alin_yc, alin_fisheye_radius, alin_xc_offset, alin_yc_offset, world2cam_data->poly_num);
    else if (calib_type == 1)
        ret = world2cam_poly_new_init(ptpoly, aptfile_path, alin_xc, alin_yc, alin_fisheye_radius, alin_xc_offset, alin_yc_offset);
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

void world2cam_distort_intensity_set(world2cam *world2cam_data, int distort_intensity)
{
    if (distort_intensity >= 100)
        distort_intensity = 100;
    else if (distort_intensity <= -100)
        distort_intensity = -100;
    world2cam_data->distort_intensity = distort_intensity * 0.01f;
}

void world2cam_table(world2cam *world2cam_data, Q15 xc_Q15, Q15 yc_Q15, pointQ15 *m_Q15, pointQ15 *atpxy_Q15, int calib_type)
{
    LDCpoly *ldc_poly = &world2cam_data->ldc_poly;
    LDCcurve *ptrdu0 = &ldc_poly->trdu0;
    LDCcurve *ptrdu1 = &ldc_poly->trdu1;
    float inv_ru180 = ldc_poly->inv_ru180;
    float focal = ldc_poly->focal;
    float fc = world2cam_data->fc;
    Q15 rd180_Q15 = ldc_poly->rd180_Q15;
    Q15 mz_Q15 = m_Q15->z;
    float mx = Q15toFloat(m_Q15->x);
    float my = Q15toFloat(m_Q15->y);
    float mz = Q15toFloat(m_Q15->z);
    float theta = atan2_sll(my, mx);
    float ru;
    float rd;
    float distort_intensity;
    Q15 rd_Q15;
    Q15 cosine_theta_Q15;
    Q15 sine_theta_Q15;
    Q15 x_Q15;
    Q15 y_Q15;

    if (calib_type == 2)
    {
        ru = sqrt_sll(mx * mx + my * my);
        rd = atan2_sll(ru, mz) * 0.6366198f * focal * fc;
        rd_Q15 = FloatoQ15(rd);
    }
    else
    {
        ru = sqrt_sll(mx * mx + my * my) * focal * inv_ru180 * fc;
        ru = (ru > 1.0f) ? 1.0f : ru;
        if (mz_Q15 < 0)
        {
            rd_Q15 = world2cam_interpolation_LUT_0to180(ptrdu0, ru);
        }
        else
        {
            rd_Q15 = world2cam_interpolation_LUT_180to220(ptrdu1, ru);
        }
    }
    distort_intensity = world2cam_data->distort_intensity;
    if (distort_intensity != 0)
    {
        rd = Q15toFloat(rd_Q15);
        rd = rd + distort_intensity * rd * rd * rd * rd * rd;
        rd_Q15 = FloatoQ15(rd);
    }
    rd_Q15 = Q15_mul(rd_Q15, rd180_Q15);
    cosine_theta_Q15 = FloatoQ15(cosine_sll(theta));
    sine_theta_Q15 = FloatoQ15(sine_sll(theta));
    x_Q15 = Q15_mul(rd_Q15, cosine_theta_Q15);
    y_Q15 = Q15_mul(rd_Q15, sine_theta_Q15);
    atpxy_Q15->x = Q15_add(x_Q15, xc_Q15);
    atpxy_Q15->y = Q15_add(y_Q15, yc_Q15);
}

void zl_world2cam_table(world2cam *world2cam_data, Q15 xc_Q15, Q15 yc_Q15, pointQ15 *m_Q15, pointQ15 *atpxy_Q15, zoom_lens_step atstep)
{
    LDCpoly *ptpoly_l = world2cam_data->ppoly[atstep.step_l];
    LDCpoly *ptpoly_h = world2cam_data->ppoly[atstep.step_h];
    Q15 mz_Q15 = m_Q15->z;
    float mx = Q15toFloat(m_Q15->x);
    float my = Q15toFloat(m_Q15->y);
    float theta = atan2_sll(my, mx);
    float ru;
    float rd;
    float distort_intensity;
    Q15 rd_l_Q15;
    Q15 rd_h_Q15;
    Q15 rd_Q15;
    Q15 cosine_theta_Q15;
    Q15 sine_theta_Q15;
    Q15 x_Q15;
    Q15 y_Q15;

    ru = sqrt_sll(mx * mx + my * my) * atstep.focal * atstep.inv_ru180;
    ru = (ru > 1.0f) ? 1.0f : ru;
    if (mz_Q15 < 0)
    {
        rd_l_Q15 = world2cam_interpolation_LUT_0to180(&ptpoly_l->trdu0, ru);
        rd_h_Q15 = world2cam_interpolation_LUT_0to180(&ptpoly_h->trdu0, ru);
    }
    else
    {
        rd_l_Q15 = world2cam_interpolation_LUT_180to220(&ptpoly_l->trdu1, ru);
        rd_h_Q15 = world2cam_interpolation_LUT_180to220(&ptpoly_h->trdu1, ru);
    }
    rd_l_Q15 = Q15_mul(rd_l_Q15, atstep.ratio_l_Q15);
    rd_h_Q15 = Q15_mul(rd_h_Q15, atstep.ratio_h_Q15);
    rd_Q15 = Q15_add(rd_l_Q15, rd_h_Q15);
    distort_intensity = world2cam_data->distort_intensity;
    if (distort_intensity != 0)
    {
        rd = Q15toFloat(rd_Q15);
        rd = rd + distort_intensity * rd * rd * rd * rd * rd;
        rd_Q15 = FloatoQ15(rd);
    }
    rd_Q15 = Q15_mul(rd_Q15, atstep.rd180_Q15);
    cosine_theta_Q15 = FloatoQ15(cosine_sll(theta));
    sine_theta_Q15 = FloatoQ15(sine_sll(theta));
    x_Q15 = Q15_mul(rd_Q15, cosine_theta_Q15);
    y_Q15 = Q15_mul(rd_Q15, sine_theta_Q15);
    atpxy_Q15->x = Q15_add(x_Q15, xc_Q15);
    atpxy_Q15->y = Q15_add(y_Q15, yc_Q15);
}
