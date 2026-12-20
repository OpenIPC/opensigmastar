#include "bilinear.h"

void putpixel(bilinear_image *aptimage, int x, int y, float value)
{
    ((float *)aptimage->pdata)[aptimage->width * y + x] = value;
}

float getpixel(bilinear_image *aptimage, unsigned int x, unsigned int y)
{
    if (x >= aptimage->width || y >= aptimage->height)
        return BILINEAR_INVALID;

    return ((float *)aptimage->pdata)[y * aptimage->width + x];
}

float lerp(float s, float e, float t)
{
    return s + (e - s) * t;
}

float bilinear_blerp(float c00, float c10, float c01, float c11, float tx, float ty)
{
    if (c00 == BILINEAR_INVALID || c10 == BILINEAR_INVALID || c01 == BILINEAR_INVALID || c11 == BILINEAR_INVALID)
        return BILINEAR_INVALID;

    return lerp(lerp(c00, c10, tx), lerp(c01, c11, tx), ty);
}

void bilinear_linearInterpolation(bilinear_image *aptsrc, bilinear_image *aptdst, bilinear_image *aptposx, bilinear_image *aptposy)
{
    float *dst = aptdst->pdata;
    float *posx = aptposx->pdata;
    float *posy = aptposy->pdata;
    int x, y;
    int index = 0;

    for (y = 0; y < aptdst->height; y++)
    {
        for (x = 0; x < aptdst->width; x++)
        {
            float gx = posx[index + x];
            float gy = posy[index + x];
            int gxi = (int)gx;
            int gyi = (int)gy;
            float c00 = getpixel(aptsrc, gxi, gyi);
            float c10 = getpixel(aptsrc, gxi + 1, gyi);
            float c01 = getpixel(aptsrc, gxi, gyi + 1);
            float c11 = getpixel(aptsrc, gxi + 1, gyi + 1);

            dst[index + x] = bilinear_blerp(c00, c10, c01, c11, gx - gxi, gy - gyi);
        }
        index += aptdst->width;
    }
}

void bilinear_linearInterpolation_rsc_mode(bilinear_image *aptsrc, bilinear_image *aptdst, bilinear_image *aptposx, bilinear_image *aptposy)
{
    float *src = aptsrc->pdata;
    float *dst = aptdst->pdata;
    float *posx = aptposx->pdata;
    float *posy = aptposy->pdata;
    int width = aptsrc->width;
    int i;

    for (i = 0; i < aptdst->height * aptdst->width; i++)
    {
        float gx = posx[i];
        float gy = posy[i];
        int gxi = (int)gx;
        int gyi = (int)gy;
        float *top = &src[gyi * width + gxi];
        float *bottom = &src[gyi * width + gxi + width];

        dst[i] = lerp(lerp(top[0], top[1], gx - gxi), lerp(bottom[0], bottom[1], gx - gxi), gy - gyi);
    }
}

void bilinear_linearInterpolation_Q15(bilinear_image *aptsrc, bilinear_image *aptdst, bilinear_image *aptposx, bilinear_image *aptposy)
{
    Q15 *posx = aptposx->pdata;
    Q15 *posy = aptposy->pdata;
    int width = aptsrc->width;
    int i;

    for (i = 0; i < aptdst->height * aptdst->width; i++)
    {
        int index = Q15toInt(posy[i]) * width + Q15toInt(posx[i]);
        Q15 *src = aptsrc->pdata;
        Q15 c00 = src[index];
        Q15 c10 = src[index + 1];
        Q15 c01 = src[index + width];
        Q15 c11 = src[index + width + 1];
        Q15 top = c00 + Q15_mul(c10 - c00, posx[i] & 0x7fff);
        Q15 bottom = c01 + Q15_mul(c11 - c01, posx[i] & 0x7fff);

        ((Q15 *)aptdst->pdata)[i] = top + Q15_mul(bottom - top, posy[i] & 0x7fff);
    }
}
