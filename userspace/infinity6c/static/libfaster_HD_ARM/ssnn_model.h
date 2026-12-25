#ifndef _SSNN_MODEL_H
#define _SSNN_MODEL_H

#include "faster_HD3_param.h"
#include "faster_HD3_weight.h"

static const int out_ids[3] = {142, 154, 164};
static const float norms[3] = {1.f / 255.f, 1.f / 255.f, 1.f / 255.f};
static const short num_boxes[3] = {3, 3, 3};
static const short mask1[3] = {6, 7, 8};
static const short mask2[3] = {3, 4, 5};
static const short mask3[3] = {0, 1, 2};
static const short* const masks[3] = {mask1, mask2, mask3};
static const float anchors[18] = {
    10.f, 13.f, 16.f, 30.f, 33.f, 23.f, 30.f, 61.f, 62.f, 45.f, 59.f, 119.f, 116.f, 90.f, 156.f, 198.f, 373.f, 326.f,
};

#define SSNN_MAX_PROBS 0

static const ModelInfo models[] = {
    {
        "#MODEL0:LanceDetV21_2019-10-25#", faster_HD3_param, faster_HD3_weight, out_ids, 3, num_boxes, masks, anchors, 18,
        NULL, norms, 3, 1, MODEL_DETECTOR_ANCHORS, 5, 560000, 810000
    },
};

#endif
