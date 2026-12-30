#ifndef _MVE_COMPAT_MATH_H_
#define _MVE_COMPAT_MATH_H_

extern "C"
{
    double fabs(double x);
    double sqrt(double x);
    float sqrtf(float x);
    double exp(double x);
    float expf(float x);
    double log(double x);
    float logf(float x);
    double tanh(double x);
    float tanhf(float x);
    double pow(double x, double y);
    float powf(float x, float y);
    double round(double x);
    float roundf(float x);
    double floor(double x);
    float floorf(float x);
}

#endif
