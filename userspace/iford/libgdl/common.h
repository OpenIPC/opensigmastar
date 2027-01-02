/*  Copyright (c) 2013, Robert Wang, email: robertwgh (at) gmail.com
   All rights reserved. https://github.com/robertwgh/ezSIFT

   Revision history:
      September, 15, 2013: initial version.
      July 2nd, 2018: code refactor.
*/
/* Changed for libgdl: without the debug parts, get_pixel_f comes from image_utility.h. */
/* Changed for libgdl: without the debug parts. */

#ifndef COMMOM_H
#define COMMOM_H

#include <math.h>

namespace ezsift {

// Optimization options
#define USE_FAST_FUNC 1

// Macro definition
#define PI 3.141592653589793f
#define _2PI 6.283185307179586f
#define PI_4 0.785398163397448f
#define PI_3_4 2.356194490192345f
#define SQRT2 1.414213562373095f

#define MAX(a, b) (a >= b ? a : b)
#define MIN(a, b) (a <= b ? a : b)

// Get pixel value from an image with float data type.
inline float get_pixel_f(float *imageData, int w, int h, int r, int c)
{
    float val;
    if (c >= 0 && c < w && r >= 0 && r < h) {
        val = imageData[r * w + c];
    }
    else if (c < 0) {
        val = imageData[r * w];
    }
    else if (c >= w) {
        val = imageData[r * w + w - 1];
    }
    else if (r < 0) {
        val = imageData[c];
    }
    else if (r >= h) {
        val = imageData[(h - 1) * w + c];
    }
    else {
        val = 0.0f;
    }
    return val;
}

// Fast math functions
// Fast Atan2() function
#define EPSILON_F 1.19209290E-07F
inline float fast_atan2_f(float y, float x)
{
    float angle, r;
    float const c3 = 0.1821F;
    float const c1 = 0.9675F;
    float abs_y = fabsf(y) + EPSILON_F;

    if (x >= 0) {
        r = (x - abs_y) / (x + abs_y);
        angle = PI_4;
    }
    else {
        r = (x + abs_y) / (abs_y - x);
        angle = PI_3_4;
    }
    angle += (c3 * r * r - c1) * r;

    return (y < 0) ? _2PI - angle : angle;
}

// Fast Sqrt() function
inline float fast_resqrt_f(float x)
{
    // 32-bit version
    union {
        float x;
        int i;
    } u;

    float xhalf = (float)0.5 * x;

    // convert floating point value in RAW integer
    u.x = x;

    // gives initial guess y0
    u.i = 0x5f3759df - (u.i >> 1);

    // two Newton steps
    u.x = u.x * ((float)1.5 - xhalf * u.x * u.x);
    u.x = u.x * ((float)1.5 - xhalf * u.x * u.x);
    return u.x;
}

inline float fast_sqrt_f(float x)
{
    return (x < 1e-8) ? 0 : x * fast_resqrt_f(x);
}

} // end namespace ezsift

#endif
