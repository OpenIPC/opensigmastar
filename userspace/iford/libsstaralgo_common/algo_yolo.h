#ifndef ALGO_YOLO_H
#define ALGO_YOLO_H

#include "mi_common.h"
#include "mi_ipu.h"

#define ALGO_YOLO_LAYERS   3
#define ALGO_YOLO_ANCHORS  3

struct algo_box {
	float x0;
	float y0;
	float x1;
	float y1;
	float score;
	int label;
};

struct algo_boxes {
	struct algo_box *box;
	int count;
};

struct algo_yolo_layer {
	int stride;
	int rows;
	int cols;
	int anchor[ALGO_YOLO_ANCHORS][2];
};

#pragma GCC visibility push(hidden)

float algo_sigmoid(float x);
float algo_heat_point(const float *map, int width, int height, int step, float *x, float *y);

void algo_yolo_layers(struct algo_yolo_layer *layer, const struct algo_yolo_layer *table,
		      const MI_IPU_SubNet_InputOutputDesc_t *desc);
void algo_yolo_find(struct algo_boxes *out, const MI_IPU_SubNet_InputOutputDesc_t *desc, const MI_IPU_TensorVector_t *data,
		    const struct algo_yolo_layer *layer, float threshold, float level);
void algo_boxes_nms(struct algo_boxes *b, float threshold);
float algo_face_angle(const MI_IPU_TensorVector_t *out, int i);

#pragma GCC visibility pop

#endif
