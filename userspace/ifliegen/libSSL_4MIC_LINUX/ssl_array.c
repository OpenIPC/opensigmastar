#include <math.h>

#include "ssl_internal.h"

#define DEGREES_PER_RADIAN 57.295780490442965
#define DETERMINANT_MIN    1e-09

static float add_three(float ab, float c, float d, float e, float f)
{
    return __builtin_fmaf(e, f, __builtin_fmaf(c, d, ab));
}

void ssl_array_solve(struct ssl_object *ssl)
{
    const struct ssl_position *mic = ssl->offset;
    float                      xx, xy, yy, determinant;
    int                        pair;

    if (ssl->shape != SSL_SHAPE_CIRCULAR)
        return;
    xx          = add_three(mic[0].x * mic[0].x, mic[1].x, mic[1].x, mic[2].x, mic[2].x);
    xy          = add_three(mic[1].x * mic[1].y, mic[0].x, mic[0].y, mic[2].x, mic[2].y);
    yy          = add_three(mic[1].y * mic[1].y, mic[0].y, mic[0].y, mic[2].y, mic[2].y);
    determinant = (float)((double)ssl_add_products(xx, yy, -xy, xy) + DETERMINANT_MIN);
    for (pair = 0; pair < SSL_PAIRS; pair++)
    {
        ssl->inverse[pair].x = ssl_add_products(yy / determinant, mic[pair].x, -xy / determinant, mic[pair].y);
        ssl->inverse[pair].y = ssl_add_products(-xy / determinant, mic[pair].x, xx / determinant, mic[pair].y);
    }
}

static float circular_direction(const struct ssl_object *ssl)
{
    const struct ssl_position *inverse = ssl->inverse;
    const float *              delay   = ssl->delay;
    float                      x, y, angle;

    x     = add_three(inverse[0].x * delay[0], inverse[1].x, delay[1], inverse[2].x, delay[2]);
    y     = add_three(inverse[1].y * delay[1], inverse[0].y, delay[0], inverse[2].y, delay[2]);
    angle = (float)__builtin_fma(atan2((double)y, (double)x), DEGREES_PER_RADIAN, 360.0);
    return (float)(fmod((double)angle, 360.0) - 90.0);
}

static float linear_direction(struct ssl_object *ssl)
{
    float scale;
    int   pair;

    for (pair = 0; pair < SSL_PAIRS; pair++)
        if (ssl->reliable[pair])
        {
            float deviation = ssl->cosine[pair] - ssl->cosine_average;

            ssl->weight[pair] = deviation != 0.0f ? 1.0f / fabsf(deviation) : 1.0f;
            ssl->weight_sum += ssl->weight[pair];
        }
    scale = 1.0f / ssl->weight_sum;
    for (pair = 0; pair < SSL_PAIRS; pair++)
        ssl->estimate = __builtin_fmaf(scale, ssl->weight[pair] * ssl->cosine[pair], ssl->estimate);
    return ssl_linear_direction(ssl->estimate);
}

float ssl_array_direction(struct ssl_object *ssl)
{
    return ssl->shape == SSL_SHAPE_LINEAR ? linear_direction(ssl) : circular_direction(ssl);
}
