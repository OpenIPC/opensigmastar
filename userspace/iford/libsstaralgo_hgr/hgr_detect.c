#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "hgr_internal.h"

#define NMS_THRESHOLD  0.5f
#define SCORE_LIMIT    0.9999
#define FORMAT_FLOAT   MI_IPU_FORMAT_FP32
#define FORMAT_INT16   MI_IPU_FORMAT_INT16
#define BOX_MIN        10

struct box {
	float x0;
	float y0;
	float x1;
	float y1;
	float score;
	int label;
};

struct boxes {
	struct box *box;
	int count;
};

static const struct hgr_layer layers[HGR_LAYERS] = {
	{.stride = 8, .anchor = {{10, 10}, {16, 16}, {32, 32}}},
	{.stride = 16, .anchor = {{48, 48}, {64, 64}, {96, 96}}},
	{.stride = 32, .anchor = {{128, 128}, {196, 196}, {256, 256}}},
};

int hgr_detect_size(struct hgr_detect *d, const char *path, MI_U32 *size)
{
	if (hgr_model_size(&d->model, path, size)) {
		ALGO_ERR(235, "facePersionDetect  model variable buffer size failed!\n");
		return -1;
	}
	return 0;
}

int hgr_detect_open(struct hgr_detect *d)
{
	MI_IPUChnAttr_t attr = {.u32InputBufDepth = 0, .u32OutputBufDepth = 1};
	int i;

	if (MI_IPU_CreateCHN(&d->chn, &attr, NULL, d->model)) {
		ALGO_ERR(251, "facePersionDetect CreateCHN failed\n");
		return -1;
	}
	MI_IPU_GetInOutTensorDesc(d->chn, &d->desc);
	memcpy(d->layer, layers, sizeof(layers));
	for (i = 0; i < HGR_LAYERS; i++) {
		d->layer[i].rows = d->desc.astMI_OutputTensorDescs[i].u32TensorShape[2];
		d->layer[i].cols = d->desc.astMI_OutputTensorDescs[i].u32TensorShape[3];
	}
	return 0;
}

static float sigmoid(float x)
{
	return 1.0 / (exp(-x) + 1.0);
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
	if (format == FORMAT_FLOAT)
		return ((const float *)data)[i];
	return (float)((const short *)data)[i] * scale;
}

static void box_decode(struct box *b, const float *v, const struct hgr_layer *l, const int *anchor, int col, int row,
		       int width, int height)
{
	float cx = (sigmoid(v[0]) * 2.0f - 0.5f + (float)col) * (float)l->stride;
	float cy = (sigmoid(v[1]) * 2.0f - 0.5f + (float)row) * (float)l->stride;
	double sw = sigmoid(v[2]) * 2.0f;
	double sh = sigmoid(v[3]) * 2.0f;
	float half_w = (float)(anchor[0] * (sw * sw)) * 0.5f;
	float half_h = (float)(anchor[1] * (sh * sh)) * 0.5f;

	b->x0 = limit((cx - half_w) * (float)width / (float)width, width);
	b->y0 = limit((cy - half_h) * (float)height / (float)height, height);
	b->x1 = limit((cx + half_w) * (float)width / (float)width, width);
	b->y1 = limit((cy + half_h) * (float)height / (float)height, height);
	b->label = 0;
}

static void layer_decode(struct boxes *out, const void *data, int format, float scale, const struct hgr_layer *l,
			 float threshold, int width, int height)
{
	int size = format == FORMAT_FLOAT ? sizeof(float) : sizeof(short);
	int plane = l->rows * l->cols * 6 * size;
	struct box *old = out->box;
	struct box *box;
	float level;
	int count = 0;
	int row, col, a, i;

	if (threshold == 1.0f)
		return;
	level = log((double)threshold / (1.0 - (double)threshold));
	box = NULL;
	for (row = 0; row < l->rows; row++) {
		for (col = 0; col < l->cols; col++) {
			for (a = 0; a < HGR_ANCHORS; a++) {
				const char *cell = (const char *)data + a * plane + (row * l->cols + col) * 6 * size;
				float score = cell_value(cell, format, scale, 4);
				float v[4];

				if (level > score)
					continue;
				score = sigmoid(score);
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
		memcpy(box + count, old, out->count * sizeof(*box));
	free(old);
	out->box = box;
	out->count += count;
}

/* Half of the passes a full sort needs: the first half ends up in order */
static void boxes_sort(struct box *box, int count)
{
	struct box tmp;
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

static float box_area(const struct box *b)
{
	return (b->x1 - b->x0 + 1.0f) * (b->y1 - b->y0 + 1.0f);
}

static float box_overlap(const struct box *a, const struct box *b)
{
	float w = fminf(a->x1, b->x1) - fmaxf(a->x0, b->x0) + 1.0f;
	float h = fminf(a->y1, b->y1) - fmaxf(a->y0, b->y0) + 1.0f;
	float inter;

	w = w <= 0.0f ? 0.0f : w;
	h = h <= 0.0f ? 0.0f : h;
	inter = w * h;
	return inter / (box_area(a) + box_area(b) - inter);
}

static void boxes_nms(struct boxes *b)
{
	int i, j, left;

	boxes_sort(b->box, b->count);
	for (i = 0; i < b->count; i++) {
		left = i + 1;
		for (j = i + 1; j < b->count; j++) {
			if (!(NMS_THRESHOLD <= box_overlap(&b->box[i], &b->box[j])))
				b->box[left++] = b->box[j];
		}
		if (left < b->count)
			b->count = left;
	}
}

static int min(int a, int b)
{
	return a < b ? a : b;
}

/* A square around the hand, a quarter larger than the box, inside the picture */
static int box_convert(const HgrCropInfo_t *crop, const struct box *b, int width, int height, HgrBbox_t *out)
{
	int w = (b->x1 - b->x0) * (float)crop->width / (float)width;
	int h = (b->y1 - b->y0) * (float)crop->height / (float)height;
	int cx, cy, side;
	float size;

	if (w <= BOX_MIN || h <= BOX_MIN)
		return 0;
	size = (w < h ? h : w) * 1.25;
	cx = (int)(b->x0 * (float)crop->width / (float)width + (float)crop->x) + (w >> 1);
	cy = (int)(b->y0 * (float)crop->height / (float)height + (float)crop->y) + (h >> 1);
	out->x = (double)((float)cx - size * 0.5f) + 0.5;
	out->y = (double)(float)cy - (double)size * 0.5 + 0.5;
	side = (double)size + 0.5;
	if (out->x < 0)
		out->x = 0;
	if (out->y < 0)
		out->y = 0;
	out->width = min(crop->width - out->x, side);
	out->height = min(crop->height - out->y, side);
	out->score = b->score;
	out->label = b->label;
	return 1;
}

int hgr_detect_run(struct hgr_detect *d, AlgoHgrInputInfo_t *in, HgrBbox_t **box, MI_S32 *count)
{
	const MI_IPU_TensorDesc_t *desc = d->desc.astMI_OutputTensorDescs;
	int height = d->desc.astMI_InputTensorDescs[0].u32TensorShape[1];
	int width = d->desc.astMI_InputTensorDescs[0].u32TensorShape[2];
	MI_IPU_TensorVector_t invec = {0}, outvec;
	struct boxes found = {0};
	int ret;
	int i;

	invec.u32TensorCount = d->desc.u32InputTensorCount;
	ret = MI_IPU_GetOutputTensors(d->chn, &outvec);
	if (ret) {
		ALGO_ERR(279, "get HandDetectModel output tensor failed,ret:%d\n", ret);
		return 3;
	}
	invec.astArrayTensors[0].ptTensorData[0] = in->pt_tensor_data;
	invec.astArrayTensors[0].phyTensorAddr[0] = in->phy_tensor_addr;
	ret = MI_IPU_Invoke(d->chn, &invec, &outvec);
	if (ret) {
		ALGO_ERR(290, "HandDetectModel Invoke error, ret[0x%x]\n", ret);
		MI_IPU_PutOutputTensors(d->chn, &outvec);
		MI_IPU_PutInputTensors(d->chn, &invec);
		MI_IPU_DestroyCHN(d->chn);
		return -1;
	}
	if (desc[0].eElmFormat == FORMAT_FLOAT || desc[0].eElmFormat == FORMAT_INT16) {
		for (i = 0; i < HGR_LAYERS; i++)
			layer_decode(&found, outvec.astArrayTensors[i].ptTensorData[0], desc[0].eElmFormat, desc[i].fScalar,
				     &d->layer[i], d->threshold, width, height);
		boxes_nms(&found);
	}
	free(d->result.box);
	d->result.box = found.count ? malloc(found.count * sizeof(*d->result.box)) : NULL;
	d->result.count = 0;
	for (i = 0; i < found.count; i++)
		d->result.count += box_convert(&d->crop, &found.box[i], width, height, &d->result.box[d->result.count]);
	free(found.box);
	*box = d->result.count ? d->result.box : NULL;
	*count = d->result.count;
	if (MI_IPU_PutOutputTensors(d->chn, &outvec))
		ALGO_ERR(356, "Traffic input buffer put failed\n");
	return 0;
}
