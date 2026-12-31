#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "det_internal.h"

#define NMS_THRESHOLD  0.45f
#define MAX_OUTPUTS    6

/* Boxes only; the key points that some models find as well have no place in the API */
struct layout {
	int classes;
	int points;
};

static const struct {
	const char *name;
	struct layout layout;
} names[] = {
	{"sypd", {1, 0}},
	{"syfd", {1, 0}},
	{"sylpd", {1, 4}},
	{"syhgd", {1, 21}},
	{"syhpd", {1, 17}},
	{"syfl", {1, 5}},
	{"syfsd", {2, 0}},
	{"sypcd", {3, 0}},
	{"syphf", {3, 0}},
	{"sypcn", {6, 0}},
	{"sypcnh", {7, 0}},
	{"sypcnf", {7, 0}},
	{"sypcncd", {8, 0}},
	{"sypcncdhf", {10, 0}},
};

static const struct {
	int channels;
	struct layout layout;
} sizes[] = {
	{5, {1, 0}},
	{6, {2, 0}},
	{7, {3, 0}},
	{8, {4, 0}},
	{10, {6, 0}},
	{11, {7, 0}},
	{12, {8, 0}},
	{13, {1, 4}},
	{14, {10, 0}},
	{15, {1, 5}},
	{20, {1, 5}},
	{56, {1, 17}},
	{68, {1, 21}},
};

struct det_box *det_box_add(struct det_boxes *b)
{
	if (b->count == b->room) {
		b->room = b->room ? b->room * 2 : 32;
		b->box = realloc(b->box, b->room * sizeof(*b->box));
	}
	return &b->box[b->count++];
}

static void boxes_sort(struct det_box *box, int left, int right)
{
	float pivot = box[(left + right) / 2].score;
	int i = left, j = right;

	while (i <= j) {
		while (box[i].score > pivot)
			i++;
		while (box[j].score < pivot)
			j--;
		if (i <= j) {
			struct det_box tmp = box[i];

			box[i++] = box[j];
			box[j--] = tmp;
		}
	}
	if (left < j)
		boxes_sort(box, left, j);
	if (i < right)
		boxes_sort(box, i, right);
}

static float box_area(const struct det_box *b)
{
	return (b->x1 - b->x0 + 1.0f) * (b->y1 - b->y0 + 1.0f);
}

static float common_area(const struct det_box *a, const struct det_box *b)
{
	float w, h;

	if (a->label != b->label)
		return 0.0f;
	w = (b->x1 < a->x1 ? b->x1 : a->x1) - (a->x0 < b->x0 ? b->x0 : a->x0) + 1.0f;
	h = (b->y1 < a->y1 ? b->y1 : a->y1) - (a->y0 < b->y0 ? b->y0 : a->y0) + 1.0f;
	return (w <= 0.0f ? 0.0f : w) * (h <= 0.0f ? 0.0f : h);
}

/* Of boxes with the same label that cover each other the best one stays */
static void boxes_nms(struct det_boxes *b)
{
	int i, j, n;

	if (!b->count)
		return;
	boxes_sort(b->box, 0, b->count - 1);
	for (i = 0; i < b->count; i++) {
		float area = box_area(&b->box[i]);

		for (j = n = i + 1; j < b->count; j++) {
			float common = common_area(&b->box[i], &b->box[j]);

			if (common / (area + box_area(&b->box[j]) - common) < NMS_THRESHOLD)
				b->box[n++] = b->box[j];
		}
		b->count = n;
	}
}

static float sigmoid(float x)
{
	return 1.0f / (expf(-x) + 1.0f);
}

static float cell_value(const void *data, int format, float scale, int i)
{
	if (format == MI_IPU_FORMAT_FP32)
		return ((const float *)data)[i];
	return (float)((const short *)data)[i] * scale;
}

/* Channels of a cell: left, top, right, bottom, a score for every class, key points */
static void layer_decode(struct det_boxes *b, const void *data, int format, float scale, int rows, int cols, int channels,
			 int classes, double stride, float level)
{
	int size = channels * (format == MI_IPU_FORMAT_FP32 ? sizeof(float) : sizeof(short));
	const char *cell = data;
	int row, col, i;

	for (row = 0; row < rows; row++) {
		for (col = 0; col < cols; col++, cell += size) {
			float best = -INFINITY;
			struct det_box *box;
			float side[4];
			float cx, cy;
			int label = 0;

			for (i = 0; i < classes; i++) {
				float v = cell_value(cell, format, scale, 4 + i);

				if (v > best) {
					best = v;
					label = i;
				}
			}
			if (!(best > level))
				continue;
			for (i = 0; i < 4; i++) {
				double v = sigmoid(cell_value(cell, format, scale, i)) * 4.0f;

				side[i] = v * v * stride;
			}
			cx = (col + 0.5) * stride;
			cy = (row + 0.5) * stride;
			box = det_box_add(b);
			box->x0 = cx - side[0];
			box->y0 = cy - side[1];
			box->x1 = side[2] + cx;
			box->y1 = side[3] + cy;
			box->score = sigmoid(best);
			box->label = label;
			box->id = 0;
		}
	}
}

static void layers_decode(struct det_model *m, const struct layout *l)
{
	const MI_IPU_TensorDesc_t *out = m->desc.astMI_OutputTensorDescs;
	int width = m->desc.astMI_InputTensorDescs[0].u32TensorShape[2];
	int height = m->desc.astMI_InputTensorDescs[0].u32TensorShape[1];
	float level = log((double)m->threshold / (1.0 - (double)m->threshold));
	int format = out[0].eElmFormat;
	unsigned int i;

	for (i = 0; i < m->desc.u32OutputTensorCount; i++) {
		int rows = out[i].u32TensorShape[1];
		int cols = out[i].u32TensorShape[2];
		int channels = out[i].u32TensorShape[3];

		if (width % cols || height % rows || width / cols != height / rows) {
			ALGO_ERR(214, "Mismatch between input shape(%dx%d) and output shape(%dx%d)\n\n", width, height, cols,
				 rows);
			continue;
		}
		if (channels != l->classes + 4 + l->points * 3 && channels != l->classes + 4 + l->points * 2) {
			ALGO_ERR(228, "mismatch between out shape(%d) with num_classes(%d) and num_keypoints(%d)\n", channels,
				 l->classes, l->points);
			continue;
		}
		if (format != MI_IPU_FORMAT_FP32 && format != MI_IPU_FORMAT_INT16) {
			ALGO_ERR(477, "Not implemented out format: %s !\n", (const char *)(MI_VIRT)format);
			continue;
		}
		layer_decode(&m->found, m->out.astArrayTensors[i].ptTensorData[0], format, out[i].fScalar, rows, cols,
			     channels, l->classes, width / cols, level);
	}
	boxes_nms(&m->found);
}

static int rounded(float v)
{
	return (double)v + 0.5;
}

/*
 * Boxes that the IPU has decoded and sorted out by itself. Tensors: boxes,
 * labels or not, scores, key points or not, order, number of boxes.
 */
static void boxes_read(struct det_model *m)
{
	const MI_IPU_TensorDesc_t *out = m->desc.astMI_OutputTensorDescs;
	const float *data[MAX_OUTPUTS];
	const float *score, *label = NULL;
	int tensors = m->desc.u32OutputTensorCount;
	int stride = out[0].u32TensorShape[3];
	int points = out[2].u32TensorShape[3];
	int count, i;

	for (i = 0; i < tensors; i++)
		data[i] = m->out.astArrayTensors[i].ptTensorData[0];
	if (out[1].u32TensorShape[3] != 1 || (tensors == 4 ? points != 0 : points < 1)) {
		ALGO_ERR(636, "unknown output channel combinations: %d %d %d %d\n", out[0].u32TensorShape[3],
			 out[1].u32TensorShape[3], points, out[3].u32TensorShape[3]);
		return;
	}
	score = data[1];
	if (tensors == 5 && points == 1) {
		label = data[1];
		score = data[2];
	} else if (tensors == 5 && points != 8 && points != 10 && points != 12 && points != 15) {
		ALGO_ERR(631, " unknown keypoint tensor channel number %d\n", points);
	}
	count = rounded(data[tensors - 1][0]);
	for (i = 0; i < count; i++) {
		int at = rounded(data[tensors - 2][i]);
		const float *b = data[0] + at * stride;
		struct det_box *box;

		if (!(m->threshold <= score[at]))
			continue;
		box = det_box_add(&m->found);
		box->x0 = b[0];
		box->y0 = b[1];
		box->x1 = b[2];
		box->y1 = b[3];
		box->score = score[at];
		box->label = label ? rounded(label[at]) : 0;
		box->id = 0;
	}
	boxes_nms(&m->found);
}

static const struct layout *layout_by_name(const struct det_model *m)
{
	unsigned int i;
	int k;

	for (k = m->entries - 1; k >= 0; k--) {
		if (!strcmp(m->entry[k].key, "model_out"))
			break;
	}
	for (i = 0; k >= 0 && i < sizeof(names) / sizeof(names[0]); i++) {
		if (!strcmp(m->entry[k].value, names[i].name))
			return &names[i].layout;
	}
	return NULL;
}

static const struct layout *layout_by_size(int channels)
{
	unsigned int i;

	for (i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
		if (sizes[i].channels == channels)
			return &sizes[i].layout;
	}
	return NULL;
}

int det_decode(struct det_model *m)
{
	const MI_IPU_TensorDesc_t *out = m->desc.astMI_OutputTensorDescs;
	unsigned int tensors = m->desc.u32OutputTensorCount;
	const struct layout *layout;
	MI_U32 boxes = out[0].u32TensorShape[2];
	int i;

	if (tensors > MAX_OUTPUTS) {
		ALGO_ERR(228, "num output tensor channel should not be larger than %d\n", MAX_OUTPUTS);
		return 12;
	}
	if (!(tensors == 3 && out[0].u32TensorShape[3] == out[1].u32TensorShape[3] &&
	      out[0].u32TensorShape[3] == out[2].u32TensorShape[3]) &&
	    !(tensors == 4 && boxes == out[1].u32TensorShape[2] && boxes == out[2].u32TensorShape[1]) &&
	    !(tensors == 5 && boxes == out[1].u32TensorShape[2] && boxes == out[2].u32TensorShape[2] &&
	      boxes == out[3].u32TensorShape[1])) {
		ALGO_ERR(293, "shape of model output tensor might be wrong, please check!\n");
		return 12;
	}
	if (tensors == 3) {
		layout = layout_by_name(m);
		if (!layout)
			layout = layout_by_size(out[0].u32TensorShape[3]);
		if (!layout) {
			ALGO_ERR(315, "the detect class is wrong \n");
			return 12;
		}
		m->found.count = 0;
		layers_decode(m, layout);
	} else {
		m->found.count = 0;
		boxes_read(m);
	}
	for (i = 0; i < m->found.count; i++) {
		int k;

		for (k = 0; k < m->labels; k++) {
			if (m->label_map[k][0] == m->found.box[i].label) {
				m->found.box[i].label = m->label_map[k][1];
				break;
			}
		}
	}
	return 0;
}
