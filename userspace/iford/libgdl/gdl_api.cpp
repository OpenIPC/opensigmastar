/* Coordinates between a wide-angle camera (WAC) and a pan-tilt-zoom camera (PTZ) */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <list>
#include <vector>

#include "ezsift.h"
#include "gdl_homography.h"
#include "mi_gdl.h"

#define GDL_DEBUG_ENV "SIGMASTAR_GDL_DEBUG_ENV"
#define GDL_MIN_PAIRS 4
#define GDL_API __attribute__((visibility("default")))

typedef ezsift::Image<unsigned char> GrayImage;

static bool debug_enabled()
{
    const char *value = getenv(GDL_DEBUG_ENV);

    return value && strtol(value, NULL, 10) != 0;
}

static void print_matrix(const char *name, const float (*m)[3])
{
    if (debug_enabled())
        printf("%s:\n [%f, %f, %f,\n %f, %f, %f,\n %f, %f, %f]\n", name, m[0][0], m[0][1], m[0][2],
               m[1][0], m[1][1], m[1][2], m[2][0], m[2][1], m[2][2]);
}

static void multiply_3x3(const float (*a)[3], const float (*b)[3], float (*c)[3])
{
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            c[i][j] = a[i][0] * b[0][j] + a[i][1] * b[1][j] + a[i][2] * b[2][j];
}

static inline __attribute__((always_inline)) int invert_3x3(const float (*a)[3], float (*b)[3])
{
    float det = a[0][0] * (a[1][1] * a[2][2] - a[1][2] * a[2][1]) -
                a[0][1] * (a[1][0] * a[2][2] - a[1][2] * a[2][0]) +
                a[0][2] * (a[1][0] * a[2][1] - a[1][1] * a[2][0]);

    if (det == 0) {
        printf("matrix can not be inverted, det = 0\n");
        return 1;
    }
    b[0][0] = (a[1][1] * a[2][2] - a[1][2] * a[2][1]) / det;
    b[0][1] = (a[0][2] * a[2][1] - a[0][1] * a[2][2]) / det;
    b[0][2] = (a[0][1] * a[1][2] - a[0][2] * a[1][1]) / det;
    b[1][0] = (a[1][2] * a[2][0] - a[1][0] * a[2][2]) / det;
    b[1][1] = (a[0][0] * a[2][2] - a[0][2] * a[2][0]) / det;
    b[1][2] = (a[0][2] * a[1][0] - a[0][0] * a[1][2]) / det;
    b[2][0] = (a[1][0] * a[2][1] - a[1][1] * a[2][0]) / det;
    b[2][1] = (a[0][1] * a[2][0] - a[0][0] * a[2][1]) / det;
    b[2][2] = (a[0][0] * a[1][1] - a[0][1] * a[1][0]) / det;
    return 0;
}

/* Not inlined: that would let the compiler share products of a symmetric matrix and round otherwise */
__attribute__((noinline)) static int invert_symmetric_3x3(const float (*a)[3], float (*b)[3])
{
    return invert_3x3(a, b);
}

/* Least squares fit of R in R * (x, y, 1) = distance * direction */
static MI_GDL_ErrorType_e gen_matrix(const MI_GDL_Intr *intr, int num, const MI_GDL_RectCoord_t *wac,
                                     const MI_GDL_SphCoord_t *ptz, MI_GDL_Wac2PtzMatrix_t *matrix)
{
    float sum_x = 0, sum_y = 0, sum_xx = 0, sum_xy = 0, sum_yy = 0;
    float xty[3][3] = {}, inverse[3][3];

    for (int i = 0; i < num; i++) {
        float x = (wac[i].x - intr->cx) / intr->fx;
        float y = (wac[i].y - intr->cy) / intr->fy;
        float phi = ptz[i].phi * M_PI / 180.0;
        float theta = ptz[i].theta * M_PI / 180.0;
        float distance = sqrt(1.0 + (double)x * x + (double)y * y);
        float cos_theta = cosf(theta), sin_theta = sinf(theta);
        float flat = cosf(phi) * distance;
        float target[3] = {cos_theta * flat, sin_theta * flat, sinf(phi) * distance};

        sum_xx += x * x;
        sum_xy += x * y;
        sum_yy += y * y;
        sum_x += x;
        sum_y += y;
        for (int k = 0; k < 3; k++) {
            xty[k][0] += x * target[k];
            xty[k][1] += y * target[k];
            xty[k][2] += target[k];
        }
    }
    const float xtx[3][3] = {{sum_xx, sum_xy, sum_x}, {sum_xy, sum_yy, sum_y}, {sum_x, sum_y, (float)num}};

    print_matrix("XTX", xtx);
    print_matrix("XTY", xty);
    if (invert_symmetric_3x3(xtx, inverse)) {
        printf("[ERROR] Failed to inverse the Matrix!\n");
        fflush(stdout);
        return MI_GDL_ERR_INVALID_PARA_E;
    }
    print_matrix("XTX_Inv", inverse);
    multiply_3x3(xty, inverse, matrix->R);
    print_matrix("R", matrix->R);
    return MI_GDL_SUCCESS_E;
}

static MI_GDL_ErrorType_e map_wac_to_ptz(const MI_GDL_Intr *intr, const MI_GDL_Wac2PtzMatrix_t *matrix,
                                         const MI_GDL_RectCoord_t *wac, MI_GDL_SphCoord_t *ptz)
{
    const float (*r)[3] = matrix->R;
    float x = (wac->x - intr->cx) / intr->fx;
    float y = (wac->y - intr->cy) / intr->fy;
    float distance = sqrt(1.0 + (double)x * x + (double)y * y);
    float v0 = (r[0][0] * x + r[0][1] * y + r[0][2]) / distance;
    float v1 = (r[1][0] * x + r[1][1] * y + r[1][2]) / distance;
    float v2 = (r[2][0] * x + r[2][1] * y + r[2][2]) / distance;

    ptz->theta = atanf(v1 / v0) * 180.0f / M_PI;
    ptz->phi = asinf(v2) * 180.0f / M_PI;
    if (debug_enabled())
        printf("sin(phi): %f, phi: %f, theta: %f\n", v2, ptz->phi, ptz->theta);

    if (ptz->theta < -180.0f)
        ptz->theta += 360.0f;
    else if (ptz->theta > 180.0f)
        ptz->theta -= 360.0f;
    if (ptz->phi < -90.0f)
        ptz->phi = -90.0f;
    else if (ptz->phi > 90.0f)
        ptz->phi = 90.0f;
    return MI_GDL_SUCCESS_E;
}

static MI_GDL_ErrorType_e map_ptz_to_wac(const MI_GDL_Intr *intr, const MI_GDL_Wac2PtzMatrix_t *matrix,
                                         const MI_GDL_SphCoord_t *ptz, MI_GDL_RectCoord_t *wac)
{
    float inverse[3][3];

    if (invert_3x3(matrix->R, inverse)) {
        printf("Error! Failed to inverse the Matrix!\n");
        return MI_GDL_ERR_INVALID_PARA_E;
    }
    if (!(ptz->phi > -90.0f && ptz->phi < 90.0f && ptz->theta > -90.0f && ptz->theta < 90.0f)) {
        printf("Error! The Angle of Ball is not reasonable! Tha angle should be in the range(-90 ~ 90)\n");
        return MI_GDL_ERR_INVALID_PARA_E;
    }
    double phi = ptz->phi * M_PI / 180.0;
    double theta = ptz->theta * M_PI / 180.0;
    float v0 = cos(phi) * cos(theta);
    float v1 = cos(phi) * sin(theta);
    float v2 = sin(phi);

    if (debug_enabled())
        printf("cos(phi)cos(theta): %f, cos(phi)sin(theta): %f, cos(phi): %f\n", v0, v1, v2);

    float x = inverse[0][0] * v0 + inverse[0][1] * v1 + inverse[0][2] * v2;
    float y = inverse[1][0] * v0 + inverse[1][1] * v1 + inverse[1][2] * v2;
    float z = inverse[2][0] * v0 + inverse[2][1] * v1 + inverse[2][2] * v2;

    wac->x = intr->fx * (x / z) + intr->cx;
    wac->y = intr->fy * (y / z) + intr->cy;
    if (wac->x < 0 || wac->y < 0) {
        printf("Error! Out of the reasonable region\n");
        return MI_GDL_ERR_INVALID_PARA_E;
    }
    return MI_GDL_SUCCESS_E;
}

/* The stride is not used: the lines must follow each other without a gap */
static bool read_data(GrayImage &image, const MI_GDL_Image_t *src)
{
    if (!src->width || !src->height) {
        printf("read_data:Invalid image width or height\n");
        return false;
    }
    image.init(src->width, src->height);
    memcpy(image.data, src->data, src->width * src->height);
    return true;
}

static MI_GDL_ErrorType_e map_ptz_center(const MI_GDL_Image_t *wac, const MI_GDL_Image_t *ptz,
                                         MI_GDL_RectCoord_t *point)
{
    GrayImage wac_image, ptz_image;
    std::list<ezsift::SiftKeypoint> wac_keys, ptz_keys;
    std::list<ezsift::MatchPair> matches;
    std::vector<ezsift::MatchPair> pairs;
    double h[9] = {};

    if (!wac->data) {
        printf("Error! Wac Image data is NULL!");
        return MI_GDL_ERR_INVALID_PARA_E;
    }
    if (!ptz->data) {
        printf("Error! Ptz Image data is NULL!");
        return MI_GDL_ERR_INVALID_PARA_E;
    }
    if (!read_data(wac_image, wac) || !read_data(ptz_image, ptz))
        return MI_GDL_ERR_INVALID_PARA_E;

    ezsift::double_original_image(false);
    ezsift::sift_cpu_block(ptz_image, ptz_keys, true);
    ezsift::sift_cpu_block(wac_image, wac_keys, true);
    ezsift::match_keypoints(ptz_keys, wac_keys, matches);

    pairs.reserve(matches.size());
    for (const ezsift::MatchPair &p : matches) {
        if (debug_enabled())
            printf("[%d, %d] =>[%d, %d]\n", p.c1, p.r1, p.c2, p.r2);
        pairs.push_back(p);
    }
    if (pairs.size() < GDL_MIN_PAIRS) {
        printf("Error! Wac & Ptz Image match point too little!\n");
        return MI_GDL_ERR_INVALID_PARA_E;
    }
    gdl_find_homography(pairs, h);

    double width = ptz->width;
    double height = ptz->height;
    double z = width * h[6] * 0.5 + height * h[7] * 0.5 + h[8];

    point->x = (width * h[0] * 0.5 + height * h[1] * 0.5 + h[2]) / z;
    point->y = (width * h[3] * 0.5 + height * h[4] * 0.5 + h[5]) / z;
    return MI_GDL_SUCCESS_E;
}

/* The functions below work on copies; the result is copied out after an error too */
GDL_API MI_GDL_ErrorType_e MI_GDL_GenWac2PtzMatrix(MI_GDL_Intr *pstWacIntr, MI_U16 u16CoordNum, MI_GDL_RectCoord_t *pstWacCoord,
                                                   MI_GDL_SphCoord_t *pstPtzCoord, MI_GDL_Wac2PtzMatrix_t *pstMatrix)
{
    MI_GDL_Wac2PtzMatrix_t matrix;
    MI_GDL_ErrorType_e ret = gen_matrix(pstWacIntr, u16CoordNum, pstWacCoord, pstPtzCoord, &matrix);

    *pstMatrix = matrix;
    return ret;
}

GDL_API MI_GDL_ErrorType_e MI_GDL_MapWac2Ptz(MI_GDL_Intr *pstWacIntr, MI_GDL_Wac2PtzMatrix_t *pstMatrix,
                                             MI_GDL_RectCoord_t *pstWacPoint, MI_GDL_SphCoord_t *pstPtzPoint)
{
    MI_GDL_SphCoord_t point;
    MI_GDL_ErrorType_e ret = map_wac_to_ptz(pstWacIntr, pstMatrix, pstWacPoint, &point);

    *pstPtzPoint = point;
    return ret;
}

GDL_API MI_GDL_ErrorType_e MI_GDL_MapPtz2Wac(MI_GDL_Intr *pstWacIntr, MI_GDL_Wac2PtzMatrix_t *pstMatrix,
                                             MI_GDL_SphCoord_t *pstPtzPoint, MI_GDL_RectCoord_t *pstWacPoint)
{
    MI_GDL_RectCoord_t point;
    MI_GDL_ErrorType_e ret = map_ptz_to_wac(pstWacIntr, pstMatrix, pstPtzPoint, &point);

    *pstWacPoint = point;
    return ret;
}

GDL_API MI_GDL_ErrorType_e MI_GDL_MapPtzCenter2Wac(MI_GDL_Image_t *pstWacImg, MI_GDL_Image_t *pstPtzImg,
                                                   MI_GDL_RectCoord_t *pstWacPoint)
{
    MI_GDL_RectCoord_t point;
    MI_GDL_ErrorType_e ret = map_ptz_center(pstWacImg, pstPtzImg, &point);

    *pstWacPoint = point;
    return ret;
}
