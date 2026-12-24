#ifndef _WORLD2CAM_H_
#define _WORLD2CAM_H_

#include "atan2_lut.h"
#include "file.h"
#include "q15.h"
#include "sine_lut.h"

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
    float tru_step_inv[4];
    unsigned short *rdru_mapping[4];
    unsigned short *ptmap;
};

typedef struct _LDCcurve LDCcurve;

struct _LDCpoly
{
    int src_img_width;
    int src_img_height;
    int src_img_xc;
    int src_img_yc;
    float ru180;
    float rd180;
    float inv_ru180;
    float rumax;
    float rdmax;
    float radius;
    float fov;
    Q15 ru180_Q15;
    Q15 rd180_Q15;
    Q15 inv_ru180_Q15;
    Q15 rumax_Q15;
    Q15 rdmax_Q15;
    Q15 radius_Q15;
    Q15 fov_Q15;
    LDCcurve trdu0;
    LDCcurve trdu1;
};

typedef struct _LDCpoly LDCpoly;

struct _world2cam
{
    float delta_r[4];
    float delta_r_inv[4];
    unsigned int infinite_r;
    LDCpoly ldc_poly;
    Q15 D1_Q15;
};

typedef struct _world2cam world2cam;

int world2cam_init(world2cam *world2cam_data, file_path_data *aptfile_path, int alin_xc, int alin_yc, int alin_fisheye_radius, int alin_xc_offset, int alin_yc_offset);

void world2cam_table(world2cam *world2cam_data, sine_handle *aptsine_handle, atan2_handle *aptatan2_handle, Q15 xc_Q15, Q15 yc_Q15, pointQ15 *m_Q15, pointQ15 *atpxy_Q15);

int world2cam_init_trdu(char *trdu_path, LDCcurve *atrdu);

int world2cam_interpolation_LUT_find_curve0(LDCcurve *atrdu, float afx);

int world2cam_interpolation_LUT_find_curve1(LDCcurve *atrdu, float afx);

Q15 world2cam_interpolation_LUT_0to180(LDCcurve *aptrdu0, float x);

Q15 world2cam_interpolation_LUT_180to220(LDCcurve *aptrdu1, float x);

#endif
