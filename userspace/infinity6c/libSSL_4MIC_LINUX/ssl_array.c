#include <math.h>

#include "audio_common.h"
#include "ssl_internal.h"

static const double circular_cosines[SSL_PAIRS][SSL_CANDIDATES] = {
    {
        0.7071068078790854,
        0.38268342961080154,
        7.549789954891874e-08,
        -0.3826834002438957,
        -0.7071067854026294,
        -0.9238795047603525,
        -0.9999999999999886,
        -0.9238795290886961,
        -0.7071068303555407,
    },
    {
        1.0,
        0.9238795397342354,
        0.7071068078790854,
        0.38268342961080154,
        7.549789954891874e-08,
        -0.3826834002438957,
        -0.7071067854026294,
        -0.9238795047603525,
        -0.9999999999999886,
    },
    {
        0.7071068078790854,
        0.9238795397342354,
        1.0,
        0.9238795397342354,
        0.7071068078790854,
        0.38268342961080154,
        7.549789954891874e-08,
        -0.3826834002438957,
        -0.7071067854026294,
    },
};

void ssl_array_init(struct ssl_object *ssl)
{
    const float slowness = 1.0f / ssl->sound_speed;
    int         pair;

    for (pair = 0; pair < SSL_PAIRS; pair++)
    {
        float length = ssl->distance * (float)(pair + 1);

        ssl->max_lag[pair] = ssl_max_lag(length * slowness * (float)ssl->init.sample_rate);
        ssl_set_candidates(ssl, pair, ssl_linear_cosines);
    }
}

void ssl_array_set_shape(struct ssl_object *ssl)
{
    const float         rate = (float)ssl->init.sample_rate / ssl->sound_speed;
    struct ssl_position mic[SSL_MICS] = {{0}};
    int                 i, pair;

    if (ssl->shape == SSL_SHAPE_LINEAR)
    {
        for (i = 0; i < SSL_MICS; i++)
            mic[i].x = ssl->distance * ((float)i - 1.5f);
    }
    else
    {
        float radius = ssl->distance * 0.5f;
        float small  = (float)(radius * 2.6794896585028633e-08);

        mic[0].x = -radius;
        mic[0].y = (float)(radius * 5.3589793170057245e-08);
        mic[1].x = small;
        mic[1].y = radius;
        mic[2].x = radius;
        mic[3].x = small;
        mic[3].y = -radius;
    }
    for (pair = 0; pair < SSL_PAIRS; pair++)
    {
        struct ssl_position *offset = &ssl->offset[pair];
        float                length;

        offset->x = mic[pair + 1].x - mic[0].x;
        offset->y = mic[pair + 1].y - mic[0].y;
        length    = (float)sqrt((double)(offset->y * offset->y + offset->x * offset->x));

        ssl->max_lag[pair] = ssl_max_lag(length * rate);
        if (ssl->shape == SSL_SHAPE_CIRCULAR)
            ssl_set_candidates(ssl, pair, circular_cosines[pair]);
    }
}

void ssl_array_solve(struct ssl_object *ssl)
{
    const struct ssl_position *offset = ssl->offset;
    float                      xx = 0, xy = 0, yy = 0, scale;
    int                        pair;

    if (ssl->shape != SSL_SHAPE_CIRCULAR)
        return;
    for (pair = 0; pair < SSL_PAIRS; pair++)
    {
        xx += offset[pair].x * offset[pair].x;
        xy += offset[pair].x * offset[pair].y;
        yy += offset[pair].y * offset[pair].y;
    }
    scale = 1.0f / (float)((double)(xx * yy - xy * xy) + 1e-9);
    for (pair = 0; pair < SSL_PAIRS; pair++)
    {
        ssl->inverse[pair].x = yy * scale * offset[pair].x + -(scale * xy) * offset[pair].y;
        ssl->inverse[pair].y = -(scale * xy) * offset[pair].x + xx * scale * offset[pair].y;
    }
}

void ssl_array_circular(const struct ssl_object *ssl, struct ssl_position *source)
{
    const struct ssl_position *inverse = ssl->inverse;
    const float *              delay   = ssl->delay;

    source->x = delay[1] * inverse[1].x + delay[0] * inverse[0].x + delay[2] * inverse[2].x;
    source->y = delay[1] * inverse[1].y + delay[0] * inverse[0].y + delay[2] * inverse[2].y;
}

void ssl_array_linear(struct ssl_object *ssl)
{
    const float *cosine = ssl->cosine;
    float *      weight = ssl->weight;
    float        scale;
    int          pair;

    for (pair = 0; pair < SSL_PAIRS; pair++)
        if (ssl->reliable[pair])
        {
            float deviation = cosine[pair] - ssl->cosine_average;

            weight[pair] = deviation != 0.0f ? 1.0f / fabsf(deviation) : 1.0f;
            ssl->weight_sum += weight[pair];
        }
    scale         = 1.0f / ssl->weight_sum;
    ssl->estimate = weight[0] * cosine[0] * scale + weight[1] * cosine[1] * scale + ssl->estimate +
                    weight[2] * cosine[2] * scale;
}
