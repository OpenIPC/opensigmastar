#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "hpose_internal.h"

#define NMS_THRESHOLD 0.5f

static const struct algo_yolo_layer person_layers[ALGO_YOLO_LAYERS] = {
	{.stride = 8, .anchor = {{10, 13}, {16, 30}, {33, 23}}},
	{.stride = 16, .anchor = {{30, 61}, {62, 45}, {59, 119}}},
	{.stride = 32, .anchor = {{116, 90}, {164, 164}, {298, 256}}},
};

static const struct algo_yolo_layer face_layers[ALGO_YOLO_LAYERS] = {
	{.stride = 8, .anchor = {{10, 10}, {16, 16}, {32, 32}}},
	{.stride = 16, .anchor = {{48, 48}, {64, 64}, {96, 96}}},
	{.stride = 32, .anchor = {{128, 128}, {196, 196}, {256, 256}}},
};

static const unsigned char body_channels[HPOSE_POINTS] = {0, 1, 6, 7, 8, 9, 12, 13};

int hpose_model_size(struct hpose_model *m, const char *path, const char *error, MI_S32 *size)
{
	MI_IPU_OfflineModelStaticInfo_t info;

	free(m->path);
	m->path = strdup(path);
	if (MI_IPU_GetOfflineModeStaticInfo(NULL, m->path, &info)) {
		printf("%s  model variable buffer size failed!\n", error);
		return -1;
	}
	*size = info.u32VariableBufferSize;
	return 0;
}

int hpose_model_open(struct hpose_model *m, const char *error)
{
	MI_IPUChnAttr_t attr = {.u32InputBufDepth = 0, .u32OutputBufDepth = 1};

	if (MI_IPU_CreateCHN(&m->chn, &attr, NULL, m->path)) {
		printf("%s CreateCHN failed \n", error);
		return -1;
	}
	MI_IPU_GetInOutTensorDesc(m->chn, &m->desc);
	return 0;
}

int hpose_model_run(struct hpose_model *m, const AlgoHposeInputInfo_t *in, MI_IPU_TensorVector_t *out, const char *name,
		    const char *invoke_name)
{
	MI_IPU_TensorVector_t invec = {0};
	int ret;

	invec.u32TensorCount = m->desc.u32InputTensorCount;
	ret = MI_IPU_GetOutputTensors(m->chn, out);
	if (ret) {
		printf("get %s output tensor failed,ret:%x\n", name, ret);
		return -1;
	}
	invec.astArrayTensors[0].ptTensorData[0] = in->pt_tensor_data;
	invec.astArrayTensors[0].phyTensorAddr[0] = in->phy_tensor_addr;
	ret = MI_IPU_Invoke(m->chn, &invec, out);
	if (ret) {
		printf("%s Invoke error, ret[0x%x]\n", invoke_name, ret);
		MI_IPU_PutOutputTensors(m->chn, out);
		MI_IPU_PutInputTensors(m->chn, &invec);
		MI_IPU_DestroyCHN(m->chn);
		return -1;
	}
	return 0;
}

int hpose_person_open(struct hpose_detect *d)
{
	if (hpose_model_open(&d->model, "facePersionDetect"))
		return -1;
	algo_yolo_layers(d->layer, person_layers, &d->model.desc);
	return 0;
}

int hpose_face_open(struct hpose_detect *d)
{
	if (hpose_model_open(&d->model, "faceDetect"))
		return -1;
	algo_yolo_layers(d->layer, face_layers, &d->model.desc);
	return 0;
}

static struct algo_boxes boxes_find(struct hpose *h, struct hpose_detect *d, const MI_IPU_TensorVector_t *out)
{
	struct algo_boxes found = {0};

	algo_yolo_find(&found, &d->model.desc, out, d->layer, h->det_threshold, -INFINITY);
	algo_boxes_nms(&found, NMS_THRESHOLD);
	return found;
}

/* Boxes in the size of the picture; the small ones are left out */
static void boxes_convert(struct hpose *h, struct hpose_detect *d, struct algo_boxes *found, int min_width, int min_height)
{
	const MI_U32 *shape = d->model.desc.astMI_InputTensorDescs[0].u32TensorShape;
	float height = (int)shape[1];
	float width = (int)shape[2];
	HposeBbox_t *out;
	int i;

	free(d->result.box);
	d->result.box = found->count ? malloc(found->count * sizeof(*out)) : NULL;
	d->result.count = 0;
	for (i = 0; i < found->count; i++) {
		const struct algo_box *b = &found->box[i];

		out = &d->result.box[d->result.count];
		out->x = b->x0 * (float)h->crop.width / width + (float)h->crop.x;
		out->y = b->y0 * (float)h->crop.height / height + (float)h->crop.y;
		out->width = (b->x1 - b->x0) * (float)h->crop.width / width;
		out->height = (b->y1 - b->y0) * (float)h->crop.height / height;
		out->score = b->score;
		out->label = b->label;
		out->id = 0;
		if (out->width > min_width && out->height > min_height)
			d->result.count++;
	}
	free(found->box);
}

int hpose_person_find(struct hpose *h, const AlgoHposeInputInfo_t *in)
{
	struct hpose_detect *d = &h->person;
	MI_IPU_TensorVector_t out;
	struct algo_boxes found;

	if (hpose_model_run(&d->model, in, &out, "CPersionDetect", "CPersionDetect"))
		return -1;
	found = boxes_find(h, d, &out);
	if (hpose_debug > 2)
		ALGO_LOG("DEBUG", 302, "person num is %d\n", found.count);
	boxes_convert(h, d, &found, 60, 80);
	if (MI_IPU_PutOutputTensors(d->model.chn, &out))
		puts("Traffic input buffer put failed");
	return 0;
}

int hpose_face_find(struct hpose *h, const AlgoHposeInputInfo_t *in)
{
	struct hpose_detect *d = &h->face;
	MI_IPU_TensorVector_t out;
	struct algo_boxes found;

	if (hpose_model_run(&d->model, in, &out, "CFaceDetect", "CFaceDetect"))
		return -1;
	found = boxes_find(h, d, &out);
	if (hpose_debug > 2)
		ALGO_LOG("DEBUG", 447, "face num is %d\n", found.count);
	boxes_convert(h, d, &found, 40, 40);
	if (MI_IPU_PutOutputTensors(d->model.chn, &out))
		puts("CFaceDetect input buffer put failed");
	return 0;
}

int hpose_body_points(struct hpose *h, const AlgoHposeInputInfo_t *in, const HposeBbox_t *box, HposePoint_t *point)
{
	struct hpose_model *m = &h->body_pose;
	const MI_U32 *shape = m->desc.astMI_OutputTensorDescs[0].u32TensorShape;
	MI_IPU_TensorVector_t out;
	const float *map;
	int height, width;
	int i;

	if (hpose_model_run(m, in, &out, "CHumanPoseEstimate", "CFaceDetect"))
		return -1;
	map = out.astArrayTensors[0].ptTensorData[0];
	height = shape[1];
	width = shape[2];
	for (i = 0; i < HPOSE_POINTS; i++) {
		float x, y;

		point[i].score = algo_heat_point(map + body_channels[i], width, height, shape[3], &x, &y);
		point[i].x = (float)box->width * x / (float)width + (float)box->x;
		point[i].y = (float)box->height * y / (float)height + (float)box->y;
	}
	if (MI_IPU_PutOutputTensors(m->chn, &out))
		puts("CHumanPoseEstimate input buffer put failed");
	return 0;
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
static float angle_get(const MI_IPU_TensorVector_t *out, int i)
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

int hpose_face_angle(struct hpose *h, const AlgoHposeInputInfo_t *in, FaceAngle_t *angle)
{
	struct hpose_model *m = &h->face_pose;
	MI_IPU_TensorVector_t out;

	if (hpose_model_run(m, in, &out, "CFacePoseEstimate", "CFaceDetect"))
		return -1;
	angle->yaw = angle_get(&out, 0);
	angle->pitch = angle_get(&out, 1);
	angle->roll = angle_get(&out, 2);
	if (MI_IPU_PutOutputTensors(m->chn, &out))
		puts("CHumanPoseEstimate input buffer put failed");
	return 0;
}
