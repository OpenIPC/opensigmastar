#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "algo_yolo.h"

#define SCORE_LIMIT    0.9999
#define CELL_VALUES    6

float algo_sigmoid(float x)
{
	return 1.0 / (exp(-x) + 1.0);
}

/* The point is where its heat map is highest, moved one step towards the higher neighbours */
float algo_heat_point(const float *map, int width, int height, int step, float *px, float *py)
{
	float best = 0.0f;
	int x, y;

	*px = 0.0f;
	*py = 0.0f;
	for (y = 0; y < height; y++) {
		for (x = 0; x < width; x++) {
			float v = map[(y * width + x) * step];

			if (best < v) {
				best = v;
				*px = x;
				*py = y;
			}
		}
	}
	x = *px;
	y = *py;
	if (x > 1 && x < width - 1 && y > 1 && y < height - 1) {
		const float *v = &map[(y * width + x) * step];

		*px += v[step] - v[-step] > 0.0f ? 1.0f : 0.0f;
		*py += v[width * step] - v[-width * step] > 0.0f ? 1.0f : 0.0f;
	}
	return best;
}

void algo_yolo_layers(struct algo_yolo_layer *layer, const struct algo_yolo_layer *table,
		      const MI_IPU_SubNet_InputOutputDesc_t *desc)
{
	int i;

	for (i = 0; i < ALGO_YOLO_LAYERS; i++) {
		layer[i] = table[i];
		layer[i].rows = desc->astMI_OutputTensorDescs[i].u32TensorShape[2];
		layer[i].cols = desc->astMI_OutputTensorDescs[i].u32TensorShape[3];
	}
}

static float limit(float v, int size)
{
	int i = v;

	if (i >= size - 1)
		i = size - 1;
	return i < 0 ? 0 : i;
}

/* Value i of a cell: x, y, width, height, score, class */
static float cell_value(const void *data, int format, float scale, int i)
{
	if (format == MI_IPU_FORMAT_FP32)
		return ((const float *)data)[i];
	return (float)((const short *)data)[i] * scale;
}

static void box_decode(struct algo_box *b, const float *v, const struct algo_yolo_layer *l, const int *anchor, int col, int row,
		       int width, int height)
{
	float cx = (algo_sigmoid(v[0]) * 2.0f - 0.5f + (float)col) * (float)l->stride;
	float cy = (algo_sigmoid(v[1]) * 2.0f - 0.5f + (float)row) * (float)l->stride;
	double sw = algo_sigmoid(v[2]) * 2.0f;
	double sh = algo_sigmoid(v[3]) * 2.0f;
	float half_w = (float)(anchor[0] * (sw * sw)) * 0.5f;
	float half_h = (float)(anchor[1] * (sh * sh)) * 0.5f;

	b->x0 = limit((cx - half_w) * (float)width / (float)width, width);
	b->y0 = limit((cy - half_h) * (float)height / (float)height, height);
	b->x1 = limit((cx + half_w) * (float)width / (float)width, width);
	b->y1 = limit((cy + half_h) * (float)height / (float)height, height);
	b->label = 0;
}

static void layer_decode(struct algo_boxes *out, const void *data, int format, float scale,
			 const struct algo_yolo_layer *l, float threshold, float level, int width, int height)
{
	int size = CELL_VALUES * (format == MI_IPU_FORMAT_FP32 ? sizeof(float) : sizeof(short));
	struct algo_box *box = NULL;
	int count = 0;
	int row, col, a, i;

	for (row = 0; row < l->rows; row++) {
		for (col = 0; col < l->cols; col++) {
			for (a = 0; a < ALGO_YOLO_ANCHORS; a++) {
				const char *cell = (const char *)data + ((a * l->rows + row) * l->cols + col) * size;
				float score = cell_value(cell, format, scale, 4);
				float v[4];

				if (level > score)
					continue;
				score = algo_sigmoid(score);
				if (!(threshold < score) || !(score < SCORE_LIMIT))
					continue;
				for (i = 0; i < 4; i++)
					v[i] = cell_value(cell, format, scale, i);
				if (!(count & 63))
					box = realloc(box, (count + 64) * sizeof(*box));
				box[count].score = score;
				box_decode(&box[count++], v, l, l->anchor[a], col, row, width, height);
			}
		}
	}
	if (!count)
		return;
	box = realloc(box, (count + out->count) * sizeof(*box));
	if (out->count)
		memcpy(box + count, out->box, out->count * sizeof(*box));
	free(out->box);
	out->box = box;
	out->count += count;
}

/* Half of the passes a full sort needs: the first half ends up in order */
static void boxes_sort(struct algo_box *box, int count)
{
	struct algo_box tmp;
	int i, j;

	for (i = 0; i < count / 2; i++) {
		for (j = count - 1; j > 0; j--) {
			if (box[j - 1].score < box[j].score) {
				tmp = box[j];
				box[j] = box[j - 1];
				box[j - 1] = tmp;
			}
		}
	}
}

static float box_area(const struct algo_box *b)
{
	return (b->x1 - b->x0 + 1.0f) * (b->y1 - b->y0 + 1.0f);
}

static float box_overlap(const struct algo_box *a, const struct algo_box *b)
{
	float w = fminf(a->x1, b->x1) - fmaxf(a->x0, b->x0) + 1.0f;
	float h = fminf(a->y1, b->y1) - fmaxf(a->y0, b->y0) + 1.0f;
	float inter;

	w = w <= 0.0f ? 0.0f : w;
	h = h <= 0.0f ? 0.0f : h;
	inter = w * h;
	return inter / (box_area(a) + box_area(b) - inter);
}

void algo_boxes_nms(struct algo_boxes *b, float threshold)
{
	int i, j, left;

	boxes_sort(b->box, b->count);
	for (i = 0; i < b->count; i++) {
		left = i + 1;
		for (j = i + 1; j < b->count; j++) {
			if (!(threshold <= box_overlap(&b->box[i], &b->box[j])))
				b->box[left++] = b->box[j];
		}
		if (left < b->count)
			b->count = left;
	}
}

/*
 * Boxes of all layers, those of the last layer first. A cell whose raw score is
 * below level is left out before the score is worked out.
 */
void algo_yolo_find(struct algo_boxes *out, const MI_IPU_SubNet_InputOutputDesc_t *desc, const MI_IPU_TensorVector_t *data,
		    const struct algo_yolo_layer *layer, float threshold, float level)
{
	const MI_IPU_TensorDesc_t *tensor = desc->astMI_OutputTensorDescs;
	int format = tensor[0].eElmFormat;
	int height = desc->astMI_InputTensorDescs[0].u32TensorShape[1];
	int width = desc->astMI_InputTensorDescs[0].u32TensorShape[2];
	int i;

	if (format != MI_IPU_FORMAT_FP32 && format != MI_IPU_FORMAT_INT16)
		return;
	for (i = 0; i < ALGO_YOLO_LAYERS; i++)
		layer_decode(out, data->astArrayTensors[i].ptTensorData[0], format, tensor[i].fScalar, &layer[i], threshold,
			     level, width, height);
}

/* Three classes, one step apart: the centre is shifted by the model */
static float stage_sum(const float *part, float shift, int i)
{
	return (shift - 1.0f) * part[3 * i] + 0.0f + (shift + 0.0f) * part[3 * i + 1] + (shift + 1.0f) * part[3 * i + 2];
}

static float stage_width(float *delta, int i)
{
	if (delta[i] == -1.0f)
		delta[i] = -0.999999f;
	return (delta[i] + 1.0f) * 3.0f;
}

/*
 * The angle is refined in three stages; each has three tensors: the weight of
 * the classes, the shift of the centre and the change of the width.
 */
float algo_face_angle(const MI_IPU_TensorVector_t *out, int i)
{
	const float *t[9];
	float w0, w1, w2;
	int k;

	for (k = 0; k < 9; k++)
		t[k] = out->astArrayTensors[k].ptTensorData[0];
	w0 = stage_width((float *)t[2], i);
	w1 = stage_width((float *)t[5], i);
	w2 = stage_width((float *)t[8], i);
	return (stage_sum(t[6], t[7][i], i) / w0 / w1 / w2 +
		(stage_sum(t[0], t[1][i], i) / w0 + stage_sum(t[3], t[4][i], i) / w0 / w1)) * 99.0f;
}
