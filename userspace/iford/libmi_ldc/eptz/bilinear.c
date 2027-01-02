#include "bilinear.h"
#include "q15.h"

void putpixel(bilinear_image *aptimage, int x, int y, float value)
{
    ((float *)aptimage->pdata)[aptimage->width * y + x] = value;
}

float getpixel(bilinear_image *aptimage, int x, int y)
{
    float v8 = 0.0f;

    if (x < 0 || aptimage->width <= x)
    {
        v8 = -32768.0f;
    }
    else if (y < 0 || aptimage->height <= y)
    {
        v8 = -32768.0f;
    }
    else
    {
        v8 = ((float *)aptimage->pdata)[aptimage->width * y + x];
    }
    return v8;
}

float lerp(float s, float e, float t)
{
    return (e - s) * t + s;
}

float bilinear_blerp(float c00, float c10, float c01, float c11, float tx, float ty)
{
    if (c00 == -32768.0f || c10 == -32768.0f || c01 == -32768.0f || c11 == -32768.0f)
    {
        return -32768.0f;
    }
    return lerp(lerp(c00, c10, tx), lerp(c01, c11, tx), ty);
}

void bilinear_linearInterpolation(bilinear_image *aptsrc, bilinear_image *aptdst, bilinear_image *aptposx, bilinear_image *aptposy)
{
    int width = 0;
    int height = 0;
    int i = 0;
    int j = 0;
    int width_;
    float v28 = 0.0f;
    float v32 = 0.0f;
    int x = 0;
    int y = 0;
    float tx = 0.0f;
    float ty = 0.0f;
    float value = 0.0f;
    float c00 = 0.0f;
    float c10 = 0.0f;
    float c01 = 0.0f;
    float c11 = 0.0f;
    void *pdata;
    void *pdata2;

    width = aptdst->width;
    height = aptdst->height;
    pdata = aptposx->pdata;
    pdata2 = aptposy->pdata;
    j = 0;
    width_ = 0;
    while (j < height)
    {
        for (i = 0; i < width; i++)
        {
            v28 = ((float *)pdata)[i + width_];
            v32 = ((float *)pdata2)[i + width_];
            x = v28;
            y = v32;
            tx = v28 - x;
            ty = v32 - y;
            c00 = getpixel(aptsrc, x, y);
            c10 = getpixel(aptsrc, x + 1, y);
            c01 = getpixel(aptsrc, x, y + 1);
            c11 = getpixel(aptsrc, x + 1, y + 1);
            value = bilinear_blerp(c00, c10, c01, c11, tx, ty);
            putpixel(aptdst, i, j, value);
        }
        j++;
        width_ += width;
    }
}

void bilinear_linearInterpolation_rsc_mode(bilinear_image *aptsrc, bilinear_image *aptdst, bilinear_image *aptposx, bilinear_image *aptposy)
{
    int width = 0;
    int height = 0;
    unsigned int v20 = 0;
    int i = 0;
    float v24 = 0.0f;
    float v28 = 0.0f;
    int v32 = 0;
    int v36 = 0;
    float v40 = 0.0f;
    float v44 = 0.0f;
    float v48 = 0.0f;
    float v52 = 0.0f;
    float v56 = 0.0f;
    float v60 = 0.0f;
    unsigned int width2 = aptsrc->width;
    void *pdata;
    void *pdata2;
    unsigned int v76;

    width = aptdst->width;
    height = aptdst->height;
    pdata = aptposx->pdata;
    pdata2 = aptposy->pdata;
    for (i = 0; i < height * width; i++)
    {
        v24 = ((float *)pdata)[i];
        v28 = ((float *)pdata2)[i];
        v32 = v24;
        v36 = v28;
        v40 = v24 - v32;
        v44 = v28 - v36;
        v20 = v32 + v36 * width2;
        v76 = v20 + width2;
        v48 = ((float *)aptsrc->pdata)[v20++];
        v52 = ((float *)aptsrc->pdata)[v20];
        v56 = ((float *)aptsrc->pdata)[v76++];
        v60 = ((float *)aptsrc->pdata)[v76];
        v48 += (v52 - v48) * v40;
        v56 += (v60 - v56) * v40;
        ((float *)aptdst->pdata)[i] = (v56 - v48) * v44 + v48;
    }
}

void bilinear_linearInterpolation_Q15(bilinear_image *aptsrc, bilinear_image *aptdst, bilinear_image *aptposx, bilinear_image *aptposy)
{
    unsigned int width = 0;
    int width2 = 0;
    int height = 0;
    unsigned int i_i_sum = 0;
    int i = 0;
    int i_i = 0;
    int i_i2 = 0;
    int b = 0;
    int b2 = 0;
    int v44 = 0;
    int v48 = 0;
    int v52 = 0;
    int v56 = 0;
    void *pdata;
    void *pdata2;
    unsigned int i_i_sum_sum;

    width = aptsrc->width;
    width2 = aptdst->width;
    height = aptdst->height;
    pdata = aptposx->pdata;
    pdata2 = aptposy->pdata;
    for (i = 0; i < height * width2; i++)
    {
        i_i = Q15toInt(((Q15 *)pdata)[i]);
        i_i2 = Q15toInt(((Q15 *)pdata2)[i]);
        b = ((int *)pdata)[i] & 32767;
        b2 = ((int *)pdata2)[i] & 32767;
        i_i_sum = i_i + i_i2 * width;
        i_i_sum_sum = i_i_sum + width;
        v44 = ((int *)aptsrc->pdata)[i_i_sum++];
        v48 = ((int *)aptsrc->pdata)[i_i_sum];
        v52 = ((int *)aptsrc->pdata)[i_i_sum_sum++];
        v56 = ((int *)aptsrc->pdata)[i_i_sum_sum];
        v44 += Q15_mul(v48 - v44, b);
        v52 += Q15_mul(v56 - v52, b);
        ((int *)aptdst->pdata)[i] = Q15_mul(v52 - v44, b2) + v44;
    }
}
