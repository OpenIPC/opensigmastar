#include <math.h>

#include "audio_common.h"
#include "ssl_internal.h"

void ssl_array_init(struct ssl_object *ssl)
{
    ssl->max_lag[0] = ssl_max_lag(ssl->distance / ssl->sound_speed * (float)ssl->init.sample_rate);
    ssl_set_candidates(ssl, 0, ssl_linear_cosines);
}

void ssl_array_set_shape(struct ssl_object *ssl)
{
    const float         radius = ssl->distance * 0.5f;
    struct ssl_position first = {-radius, 0.0f}, second = {radius, 0.0f}, *offset = &ssl->offset[0];
    float               length;

    if (ssl->shape == SSL_SHAPE_CIRCULAR)
        first.y = (float)(radius * 5.3589793170057245e-08);
    offset->x = second.x - first.x;
    offset->y = second.y - first.y;
    length    = (float)sqrt((double)(offset->y * offset->y + offset->x * offset->x));

    ssl->max_lag[0] = ssl_max_lag(length / ssl->sound_speed * (float)ssl->init.sample_rate);
    if (ssl->shape == SSL_SHAPE_CIRCULAR)
        ssl_set_candidates(ssl, 0, ssl_linear_cosines);
}

void ssl_array_solve(struct ssl_object *ssl)
{
    (void)ssl;
}

void ssl_array_circular(const struct ssl_object *ssl, struct ssl_position *source)
{
    source->x = ssl->delay[0] * ssl->inverse[0].x;
    source->y = ssl->delay[0] * ssl->inverse[0].y;
}

void ssl_array_linear(struct ssl_object *ssl)
{
    float deviation = ssl->cosine[0] - ssl->cosine_average;
    float weight    = deviation != 0.0f ? 1.0f / fabsf(deviation) : 1.0f;

    ssl->weight_sum += weight;
    ssl->estimate += ssl->cosine[0] * weight / ssl->weight_sum;
}
