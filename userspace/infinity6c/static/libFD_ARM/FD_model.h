#ifndef _FD_MODEL_H
#define _FD_MODEL_H

#include "FD_param.h"
#include "FD_weight.h"

static const int FD_out_ids[3] = {99, 106, 111};
static const float FD_norms[3] = {1.f / 255.f, 1.f / 255.f, 1.f / 255.f};
static const short FD_num_boxes[3] = {2, 3, 3};
static const short FD_mask1[2] = {7, 8};
static const short FD_mask2[3] = {4, 5, 6};
static const short FD_mask3[3] = {1, 2, 3};
static const short* const FD_masks[3] = {FD_mask1, FD_mask2, FD_mask3};
static const float FD_anchors[18] = {
    8.f, 8.f, 20.f, 20.f, 30.f, 30.f, 40.f, 40.f, 64.f, 64.f, 96.f, 96.f, 128.f, 128.f, 192.f, 192.f, 384.f, 384.f,
};

#define FD_MODEL(index)                                                                                        \
    {                                                                                                          \
        "#MODEL" #index ":LanceDet-faceV3_2019-01-04#", FD_param, FD_weight, FD_out_ids, 3, FD_num_boxes,      \
            FD_masks, FD_anchors, 18, NULL, FD_norms, 3, 1, MODEL_DETECTOR_ANCHORS, 6, 370000, 430000          \
    }

#endif
