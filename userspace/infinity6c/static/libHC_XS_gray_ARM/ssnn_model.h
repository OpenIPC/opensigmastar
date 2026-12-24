#ifndef _SSNN_MODEL_H
#define _SSNN_MODEL_H

#include "HC_XS_gray_param.h"
#include "HC_XS_gray_weight.h"

static const int out_ids[1] = {74};
static const float norms[3] = {1.f / 255.f, 1.f / 255.f, 1.f / 255.f};

#define SSNN_MAX_PROBS 1

static const ModelInfo models[] = {
    {
        "#MODEL0:HC_XS_gray_2020-02-05#", HC_XS_gray_param, HC_XS_gray_weight, out_ids, 1, NULL, NULL, NULL, 0, NULL,
        norms, 1, 1, MODEL_CLASSIFIER, 5, 210000, 440000
    },
};

#endif
