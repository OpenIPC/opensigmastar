#ifndef _WORLD2CAM_H_
#define _WORLD2CAM_H_

#include "cam_fs_wrapper.h"
#include "file.h"
#include "mi_eptz_linux.h"
#include "q15.h"

#define W2C_PTMAP_SIZE 0x5002
#define W2C_CURVE_NUM_MAX 4

struct _pointQ15
{
    Q15 x;
    Q15 y;
    Q15 z;
};

typedef struct _pointQ15 pointQ15;

struct _LDCcurve
{
    int tnum;
    int tprecision[4];
    float tend[5];
    int tsize[4];
    short unsigned int *rdru_mapping[4];
    float tru_step_inv[4];
    short unsigned int *ptmap;
};

typedef struct _LDCcurve LDCcurve;

struct _LDCpoly
{
    int src_img_width;
    int src_img_height;
    float ru180;
    float rd180;
    float rumax;
    float rdmax;
    float fov;
    LDCcurve trdu0;
    LDCcurve trdu1;
    int src_img_xc;
    int src_img_yc;
    float inv_ru180;
    float radius;
    Q15 ru180_Q15;
    Q15 rd180_Q15;
    Q15 inv_ru180_Q15;
    Q15 rumax_Q15;
    Q15 rdmax_Q15;
    Q15 radius_Q15;
    Q15 fov_Q15;
    mi_eptz_chnattr_t *ptchnattr;
    float focal;
};

typedef struct _LDCpoly LDCpoly;

struct _world2cam
{
    float delta_r[4];
    float delta_r_inv[4];
    unsigned int infinite_r;
    LDCpoly ldc_poly;
    int poly_num;
    LDCpoly **ppoly;
    Q15 D1_Q15;
    float distort_intensity;
    float fc;
    float pixel_size;
};

typedef struct _world2cam world2cam;

struct _zoom_lens_step
{
    float focal;
    int step_l;
    int step_h;
    Q15 ratio_l_Q15;
    Q15 ratio_h_Q15;
    float inv_ru180;
    Q15 rd180_Q15;
};

typedef struct _zoom_lens_step zoom_lens_step;

int world2cam_init_trdu_new(CamFsFd fd, LDCcurve *aptcurve);

int world2cam_init_trdu_new_set(int *aptsrc, LDCcurve *aptcurve);

int world2cam_init_trdu(char *path, LDCcurve *aptcurve);

float world2cam_poly_focal_cal(float fov, float rumax);

void world2cam_fc_set(float fc, world2cam *world2cam_data);

int world2cam_poly_new_init(LDCpoly *aptpoly, file_path_data *aptfile_path, int alin_xc, int alin_yc, int alin_fisheye_radius, int alin_xc_offset, int alin_yc_offset);

int world2cam_poly_init(LDCpoly *aptpoly, file_path_data *aptfile_path, int alin_xc, int alin_yc, int alin_fisheye_radius, int alin_xc_offset, int alin_yc_offset);

int world2cam_poly_num_get(mi_eptz_chnattr_t *ptchnattr);

int world2cam_poly_zoom_lens_init(LDCpoly **ppoly, int alin_xc, int alin_yc, int alin_fisheye_radius, int alin_xc_offset, int alin_yc_offset, int poly_num);

int world2cam_FTheta_init(LDCpoly *aptpoly, int alin_xc, int alin_yc, int alin_fisheye_radius);

int world2cam_init(world2cam *world2cam_data, file_path_data *aptfile_path, int alin_xc, int alin_yc, int alin_fisheye_radius, int alin_xc_offset, int alin_yc_offset, int calib_type);

int world2cam_interpolation_LUT_find_curve0(LDCcurve *aptcurve, float ru);

int world2cam_interpolation_LUT_find_curve1(LDCcurve *aptcurve, float ru);

Q15 world2cam_interpolation_LUT_0to180(LDCcurve *aptcurve, float ru);

Q15 world2cam_interpolation_LUT_180to220(LDCcurve *aptcurve, float ru);

void world2cam_distort_intensity_set(world2cam *world2cam_data, int distort_intensity);

int world2cam_pixel_size_is_valid(world2cam *world2cam_data);

int zoom_lens_step_calculation(float focal, int *step_l, int *step_h, int poly_num, LDCpoly **ppoly);

void zl_world2cam_table(world2cam *world2cam_data, Q15 xc_Q15, Q15 yc_Q15, pointQ15 *m_Q15, pointQ15 *atpxy_Q15, zoom_lens_step *aptstep);

void world2cam_table(world2cam *world2cam_data, Q15 xc_Q15, Q15 yc_Q15, pointQ15 *m_Q15, pointQ15 *atpxy_Q15, int calib_type);

#endif
