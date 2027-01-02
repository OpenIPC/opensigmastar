#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "algo_common.h"
#include "algo_yolo.h"
#include "fr_internal.h"

#define LAYERS      3
#define SIZE_LEAST  5.0f

struct layer {
	int stride;
	float anchor[ALGO_YOLO_ANCHORS][2];
};

static const struct layer layers[LAYERS] = {
	{8, {{8, 8}, {16, 16}, {32, 32}}},
	{16, {{48, 48}, {64, 64}, {96, 96}}},
	{32, {{128, 128}, {196, 196}, {256, 256}}},
};

int fr_detector_load(struct fr_detector *d)
{
	struct fr_model *m = &d->model;
	int ret;

	if (m->loaded) {
		ALGO_LOG("WARN", 95, "the model had load \n");
		return 0;
	}
	if (fr_model_open(m, 0)) {
		ALGO_LOG("ERROR", 113, "create ipu channel failed! \n");
		MI_IPU_DestroyDevice();
		return 4;
	}
	ret = MI_IPU_GetInOutTensorDesc(m->chn, &m->desc);
	if (ret) {
		printf("fail to get network description %d", ret);
		MI_IPU_DestroyCHN(m->chn);
		MI_IPU_DestroyDevice();
		return 4;
	}
	printf("the detectModel input output format is %d %d \n", m->desc.astMI_InputTensorDescs[0].eElmFormat,
	       m->desc.astMI_OutputTensorDescs[0].eElmFormat);
	MI_IPU_GetOutputTensors(m->chn, &m->out);
	m->loaded = TRUE;
	return 0;
}

int fr_detector_unload(struct fr_detector *d)
{
	d->model.loaded = FALSE;
	MI_IPU_PutOutputTensors(d->model.chn, &d->model.out);
	MI_IPU_DestroyCHN(d->model.chn);
	return 0;
}

static void boxes_add(struct fr_boxes *l, int *size, const DetectBox_t *b)
{
	if (l->count == *size) {
		*size = *size * 2 + 16;
		l->box = realloc(l->box, *size * sizeof(*b));
	}
	l->box[l->count++] = *b;
}

static int cell_decode(DetectBox_t *b, const MI_S16 *q, float scale, float score, int x, int y, int stride,
		       const float *anchor)
{
	float cx, cy, width, height;
	double size;
	int i;

	cy = (algo_sigmoid(scale * q[1]) * 2.0f - 0.5f + y) * stride;
	size = algo_sigmoid(scale * q[3]) * 2.0f;
	height = (float)(size * size * anchor[1]) * 0.5f;
	b->y1 = cy - height;
	b->y2 = cy + height;
	if (b->y2 - b->y1 < SIZE_LEAST)
		return 0;
	cx = (algo_sigmoid(scale * q[0]) * 2.0f - 0.5f + x) * stride;
	size = algo_sigmoid(scale * q[2]) * 2.0f;
	width = (float)(size * size * anchor[0]) * 0.5f;
	b->x1 = cx - width;
	b->x2 = cx + width;
	if (b->x2 - b->x1 < SIZE_LEAST)
		return 0;
	b->score = algo_sigmoid(score);
	for (i = 0; i < FR_POINT_LEN; i++) {
		b->landmark[i].x = (float)(x * stride) + q[5 + 2 * i] * scale * anchor[0];
		b->landmark[i].y = (float)(y * stride) + q[6 + 2 * i] * scale * anchor[1];
	}
	b->face_id = 0;
	b->befiltered = 0;
	b->move = 0;
	return 1;
}

static void layer_decode(struct fr_boxes *out, int *size, const struct fr_model *m, int i, float limit)
{
	const MI_IPU_TensorDesc_t *desc = &m->desc.astMI_OutputTensorDescs[i];
	const MI_S16 *q = m->out.astArrayTensors[i].ptTensorData[0];
	const struct layer *l = &layers[i];
	int anchors = desc->u32TensorShape[1];
	int rows = desc->u32TensorShape[2];
	int cols = desc->u32TensorShape[3];
	int step = desc->u32TensorShape[4];
	DetectBox_t b;
	int a, x, y;

	for (a = 0; a < anchors; a++) {
		for (y = 0; y < rows; y++) {
			for (x = 0; x < cols; x++, q += step) {
				float score = q[4] * desc->fScalar;

				if (score >= limit &&
				    cell_decode(&b, q, desc->fScalar, score, x, y, l->stride, l->anchor[a]))
					boxes_add(out, size, &b);
			}
		}
	}
}

/* Half the passes only: the upper half is in order */
static void boxes_sort(struct fr_boxes *l)
{
	int i, j;

	for (i = 0; i < l->count / 2; i++) {
		for (j = l->count - 1; j > 0; j--) {
			if (l->box[j - 1].score < l->box[j].score) {
				DetectBox_t b = l->box[j];

				l->box[j] = l->box[j - 1];
				l->box[j - 1] = b;
			}
		}
	}
}

static float box_area(const DetectBox_t *b)
{
	return (b->x2 - b->x1 + 1.0f) * (b->y2 - b->y1 + 1.0f);
}

static float box_overlap(const DetectBox_t *a, const DetectBox_t *b)
{
	float width = fminf(a->x2, b->x2) - fmaxf(a->x1, b->x1) + 1.0f;
	float height = fminf(a->y2, b->y2) - fmaxf(a->y1, b->y1) + 1.0f;

	if (width <= 0.0f)
		width = 0.0f;
	if (height <= 0.0f)
		height = 0.0f;
	return height * width / (box_area(b) + box_area(a) - height * width);
}

static void boxes_thin(struct fr_boxes *l, float overlap)
{
	int count = 0;
	int i, k;

	for (i = 0; i < l->count; i++) {
		for (k = 0; k < count; k++) {
			if (box_overlap(&l->box[k], &l->box[i]) >= overlap)
				break;
		}
		if (k == count)
			l->box[count++] = l->box[i];
	}
	l->count = count;
}

static float limit(float v, float max)
{
	if (v < 0.0f)
		v = 0.0f;
	return v > max ? max : v;
}

/* A face seen from the side, tilted or with the eyes too close together */
static int face_turned(const FrPoint_t *p, float angle_ratio, float eye_distance)
{
	float eyes = p[1].x - p[0].x;
	float right = p[1].x - p[2].x;
	float left = p[2].x - p[0].x;
	float eye_y = (p[0].y + p[1].y) * 0.5f;
	float mouth_y = (p[3].y + p[4].y) * 0.5f;
	double height = (double)(mouth_y - eye_y) + 1e-7;

	if (right > left)
		right = left;
	return eyes < (int)eye_distance || (float)(right / (fabsf(eyes) + 1e-7)) < angle_ratio ||
	       (float)((mouth_y - p[2].y) / height) < angle_ratio || (float)((p[2].y - eye_y) / height) < angle_ratio ||
	       (float)(fabsf(p[1].y - p[0].y) / (eyes + 1e-7)) > 0.5f;
}

static int box_place(DetectBox_t *b, const struct fr_model *m, float width, float height, int min_size)
{
	float net_width = (int)m->desc.astMI_InputTensorDescs[0].u32TensorShape[2];
	float net_height = (int)m->desc.astMI_InputTensorDescs[0].u32TensorShape[1];
	int i;

	b->x1 = limit(width * b->x1 / net_width, width - 1.0f);
	b->y1 = limit(height * b->y1 / net_height, height - 1.0f);
	b->x2 = limit(width * b->x2 / net_width, width - 1.0f);
	b->y2 = limit(height * b->y2 / net_height, height - 1.0f);
	if ((int)(b->x2 - b->x1) < min_size || (int)(b->y2 - b->y1) < min_size)
		return 0;
	for (i = 0; i < FR_POINT_LEN; i++) {
		b->landmark[i].x = limit(width * b->landmark[i].x / net_width, width - 1.0f);
		b->landmark[i].y = limit(height * b->landmark[i].y / net_height, height - 1.0f);
	}
	return 1;
}

int fr_detector_run(struct fr_detector *d, const AlgoFrInputInfo_t *in, int width, int height,
		    const AlgoFrFilterParam_t *param, struct fr_boxes *out)
{
	float threshold = param ? param->det_thredhold : d->threshold;
	int min_size = param ? param->box_min_size : d->min_size;
	float angle_ratio = param ? param->filter_angle_ratio : d->angle_ratio;
	float eye_distance = param ? param->eye_distance : d->eye_distance;
	struct fr_model *m = &d->model;
	struct fr_boxes found = {0};
	MI_IPU_TensorVector_t tensors;
	int size = 0;
	int ret;
	int i;

	memset(&tensors, 0, sizeof(tensors));
	tensors.u32TensorCount = m->desc.u32InputTensorCount;
	tensors.astArrayTensors[0].ptTensorData[0] = in->pt_tensor_data;
	tensors.astArrayTensors[0].phyTensorAddr[0] = in->phy_tensor_addr;
	ret = MI_IPU_Invoke(m->chn, &tensors, &m->out);
	if (ret) {
		printf("MI_IPU_Invoke error, ret[0x%x]\n", ret);
		MI_IPU_PutOutputTensors(m->chn, &m->out);
		MI_IPU_PutInputTensors(m->chn, &tensors);
		MI_IPU_DestroyCHN(m->chn);
		MI_IPU_DestroyDevice();
		return ret;
	}
	if (d->threshold != 1.0f) {
		float score = log((double)threshold / (1.0 - (double)threshold));

		for (i = 0; i < LAYERS; i++)
			layer_decode(&found, &size, m, i, score);
	}
	boxes_sort(&found);
	boxes_thin(&found, d->overlap);

	free(d->result.box);
	d->result.box = found.box;
	d->result.count = 0;
	for (i = 0; i < found.count; i++) {
		DetectBox_t b = found.box[i];

		if (!box_place(&b, m, width, height, min_size))
			continue;
		b.befiltered = face_turned(b.landmark, angle_ratio, eye_distance);
		d->result.box[d->result.count++] = b;
	}
	out->box = d->result.count ? d->result.box : NULL;
	out->count = d->result.count;
	return 0;
}
