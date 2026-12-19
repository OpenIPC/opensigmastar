#ifndef _BILINEAR_H_
#define _BILINEAR_H_

#include "q15.h"

#define BILINEAR_INVALID (-32768.0f)

struct _bilinear_image
{
    void *pdata;
    int width;
    int height;
};

typedef struct _bilinear_image bilinear_image;

void putpixel(bilinear_image *aptimage, int x, int y, float value);

float getpixel(bilinear_image *aptimage, unsigned int x, unsigned int y);

float lerp(float s, float e, float t);

float bilinear_blerp(float c00, float c10, float c01, float c11, float tx, float ty);

void bilinear_linearInterpolation(bilinear_image *aptsrc, bilinear_image *aptdst, bilinear_image *aptposx, bilinear_image *aptposy);

void bilinear_linearInterpolation_rsc_mode(bilinear_image *aptsrc, bilinear_image *aptdst, bilinear_image *aptposx, bilinear_image *aptposy);

void bilinear_linearInterpolation_Q15(bilinear_image *aptsrc, bilinear_image *aptdst, bilinear_image *aptposx, bilinear_image *aptposy);

#endif
