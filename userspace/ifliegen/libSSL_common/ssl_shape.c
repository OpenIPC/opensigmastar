#include <math.h>
#include <string.h>

#include "ssl_internal.h"

#define SSL_PI      3.1415926
#define SAMPLES_MAX 1.0e6f

static const float linear_cosines[SSL_CANDIDATES] = {
    1.0f,       0.92387956f,  0.7071068f, 0.38268343f, 7.54979e-08f,
    -0.3826834f, -0.70710677f, -0.9238795f, -1.0f,
};

static int max_lag(const struct ssl_object *ssl, float distance)
{
    float samples = distance / ssl->sound_speed * (float)ssl->init.sample_rate;

    if (samples > SAMPLES_MAX)
        samples = SAMPLES_MAX;
    if (samples < -SAMPLES_MAX)
        samples = -SAMPLES_MAX;
    return (int)samples + 1;
}

void ssl_shape_init(struct ssl_object *ssl)
{
    int pair, i;

    for (pair = 0; pair < SSL_PAIRS; pair++)
    {
        ssl->max_lag[pair] = max_lag(ssl, (float)(pair + 1) * ssl->distance);
        for (i = 0; i < SSL_CANDIDATES; i++)
            ssl->linear_candidate[pair][i] = (float)ssl->max_lag[pair] * linear_cosines[i];
    }
    memcpy(ssl->candidate, ssl->linear_candidate, sizeof(ssl->candidate));
}

static void measure_pairs(struct ssl_object *ssl, const struct ssl_position *mic)
{
    int pair;

    for (pair = 0; pair < SSL_PAIRS; pair++)
    {
        struct ssl_position *offset = &ssl->offset[pair];
        float                length;

        offset->x          = mic[pair + 1].x - mic[0].x;
        offset->y          = mic[pair + 1].y - mic[0].y;
        length             = sqrtf(ssl_add_products(offset->x, offset->x, offset->y, offset->y));
        ssl->max_lag[pair] = max_lag(ssl, length);
        if (offset->y == 0.0f)
            ssl->spacing[pair] = offset->x;
        else
            ssl->spacing[pair] = offset->x < 0.0f || (offset->x == 0.0f && offset->y < 0.0f) ? -length : length;
    }
}

static void place_linear(const struct ssl_object *ssl, struct ssl_position *mic)
{
    int i;

    for (i = 0; i < SSL_MICS; i++)
    {
        mic[i].x = ssl->distance * (SSL_MICS * -0.5f + ((float)i + 0.5f));
        mic[i].y = 0.0f;
    }
}

static void place_circular(const struct ssl_object *ssl, struct ssl_position *mic)
{
    double radius = (double)(ssl->distance * 0.5f);
    int    i;

    for (i = 0; i < SSL_MICS; i++)
    {
        double angle = (1.0 - i * (2.0 / SSL_MICS)) * SSL_PI;

        mic[i].x = (float)(cos(angle) * radius);
        mic[i].y = (float)(sin(angle) * radius);
    }
}

void ssl_shape_set(struct ssl_object *ssl, int shape)
{
    struct ssl_position mic[SSL_MICS];
    int                 pair, i;

    ssl->shape = shape;
    if (shape == SSL_SHAPE_LINEAR)
    {
        place_linear(ssl, mic);
        measure_pairs(ssl, mic);
        memcpy(ssl->candidate, ssl->linear_candidate, sizeof(ssl->candidate));
        return;
    }
    place_circular(ssl, mic);
    measure_pairs(ssl, mic);
    for (pair = 0; pair < SSL_PAIRS; pair++)
        for (i = 0; i < SSL_CANDIDATES; i++)
        {
            double part  = 0.5 + i * 0.125 - (pair + 1) * (1.0 / SSL_MICS);
            float  angle = (float)(part * SSL_PI);

            ssl->candidate[pair][i] = (float)(cos((double)angle) * (double)ssl->max_lag[pair]);
        }
}

static float pair_angle(const struct ssl_position *offset)
{
    if (offset->x == 0.0f)
        return (float)(SSL_PI / 2);
    return offset->y == 0.0f ? 0.0f : atanf(offset->y / offset->x);
}

void ssl_shape_set_positions(struct ssl_object *ssl, const float *position)
{
    struct ssl_position mic[SSL_MICS];
    float               x = 0.0f, y = 0.0f, first;
    int                 pair, i;

    for (i = 0; i < SSL_MICS; i++)
    {
        x += position[2 * i] * (1.0f / SSL_MICS);
        y += position[2 * i + 1] * (1.0f / SSL_MICS);
    }
    for (i = 0; i < SSL_MICS; i++)
    {
        mic[i].x = (position[2 * i] - x) * 0.01f;
        mic[i].y = (position[2 * i + 1] - y) * 0.01f;
    }
    measure_pairs(ssl, mic);
    first      = pair_angle(&ssl->offset[0]);
    ssl->shape = SSL_SHAPE_LINEAR;
    for (pair = 0; pair < SSL_PAIRS; pair++)
    {
        float  angle = pair_angle(&ssl->offset[pair]);
        double lag   = ssl->spacing[pair] < 0.0f ? -ssl->max_lag[pair] : ssl->max_lag[pair];

        if (angle != first)
            ssl->shape = SSL_SHAPE_CIRCULAR;
        for (i = 0; i < SSL_CANDIDATES; i++)
            ssl->candidate[pair][i] = (float)(cos((double)(float)((double)angle + i * 0.125 * SSL_PI)) * lag);
    }
}
