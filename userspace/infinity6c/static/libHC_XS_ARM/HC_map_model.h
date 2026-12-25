#ifndef _HC_MAP_MODEL_H
#define _HC_MAP_MODEL_H

#include "HC_map_param.h"
#include "HC_map_weight.h"

static const int HC_map_out_ids[1] = {74};
static const float HC_map_norms[3] = {1.f / 255.f, 1.f / 255.f, 1.f / 255.f};

#define HC_MAP_MODEL(index)                                                                                    \
    {                                                                                                          \
        "#MODEL" #index ":HC-map_2019-07-25#", HC_map_param, HC_map_weight, HC_map_out_ids, 1, NULL, NULL,     \
            NULL, 0, NULL, HC_map_norms, 3, 1, MODEL_CLASSIFIER, 5, 210000, 440000                             \
    }

#endif
