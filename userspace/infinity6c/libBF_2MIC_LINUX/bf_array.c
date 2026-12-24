#include "audio_common.h"
#include "bf_internal.h"

void bf_array_set_shape(struct bf_object *bf)
{
    float distance = bf->distance;

    bf->position[0].x = distance * -0.5f;
    bf->position[0].y = bf->shape ? (float)((double)distance * 2.6794896585028623e-08) : 0.0f;
    bf->position[1].x = distance * 0.5f;
    bf->position[1].y = 0.0f;
}
