#include "audio_common.h"
#include "bf_internal.h"

void bf_array_set_shape(struct bf_object *bf)
{
    float distance = bf->distance;
    float radius   = distance * 0.5f;
    int   mic;

    if (bf->shape)
    {
        bf->position[0].x = -radius;
        bf->position[0].y = (float)((double)radius * 5.3589793170057245e-08);
        bf->position[1].x = (float)((double)radius * 2.6794896585028633e-08);
        bf->position[1].y = radius;
        bf->position[2].x = radius;
        bf->position[2].y = 0.0f;
        bf->position[3].x = bf->position[1].x;
        bf->position[3].y = -radius;
        return;
    }
    for (mic = 0; mic < BF_MICS; mic++)
    {
        bf->position[mic].x = distance * ((float)mic - 1.5f);
        bf->position[mic].y = 0.0f;
    }
}
