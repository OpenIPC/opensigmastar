#include <math.h>

#include "ssl_internal.h"

void ssl_array_solve(struct ssl_object *ssl)
{
    (void)ssl;
}

float ssl_array_direction(struct ssl_object *ssl)
{
    float deviation = ssl->cosine[0] - ssl->cosine_average;
    float weight    = deviation != 0.0f ? 1.0f / fabsf(deviation) : 1.0f;

    ssl->weight_sum += weight;
    ssl->estimate += weight * ssl->cosine[0] / ssl->weight_sum;
    return ssl_linear_direction(ssl->estimate);
}
