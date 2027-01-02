#include <stdlib.h>

#include "hpose_internal.h"

int hpose_debug;

MI_S32 ALGO_HPOSE_CreateHandle(MI_HPOSE_HANDLE *handle)
{
	*handle = calloc(1, sizeof(struct hpose));
	return 0;
}

static void tracks_clear(struct hpose *h)
{
	free(h->out_face.box);
	free(h->out_body.box);
	free(h->body);
	free(h->head);
	h->out_face.box = NULL;
	h->out_face.count = 0;
	h->out_body.box = NULL;
	h->out_body.count = 0;
	h->body = NULL;
	h->bodies = 0;
	h->head = NULL;
	h->heads = 0;
}

static MI_S32 max(MI_S32 a, MI_S32 b)
{
	return a > b ? a : b;
}

static int hpose_init(struct hpose *h, AlgoHposeInitParam_t *param)
{
	MI_IPU_DevAttr_t dev = {0};
	MI_S32 size = 0;
	MI_S32 need;

	if (!param) {
		ALGO_ERR(12, "the initparam is nullptr,please set the AlgoHposeInitParam_t\n");
		return -1;
	}
	h->crop = param->disp_area;
	h->det_threshold = param->det_threshold;
	hpose_model_size(&h->person.model, (char *)param->hdet_model, "facePersionDetect", &size);
	need = max(size, 0);
	hpose_model_size(&h->face.model, (char *)param->fdet_model, "faceDetect", &size);
	need = max(need, size);
	hpose_model_size(&h->body_pose, (char *)param->pose_model, "HumanPose", &size);
	need = max(need, size);
	hpose_model_size(&h->face_pose, (char *)param->angle_model, "FacePose", &size);
	need = max(need, size);
	printf("----------------the maxsize is %d -----------\n ", need);
	dev.u32MaxVariableBufSize = need;
	dev.u32YUV420_W_Pitch_Alignment = 16;
	dev.u32YUV420_H_Pitch_Alignment = 2;
	dev.u32XRGB_W_Pitch_Alignment = 16;
	if (MI_IPU_CreateDevice(&dev, NULL, (char *)param->ipu_firmware_path, 0)) {
		ALGO_ERR(54, "create ipu device failed! \n");
		return -1;
	}
	if (hpose_person_open(&h->person)) {
		ALGO_ERR(62, "Model load failed! \n");
		return 4;
	}
	if (hpose_face_open(&h->face)) {
		ALGO_ERR(68, "Model load failed! \n");
		return 4;
	}
	if (hpose_model_open(&h->body_pose, "CHumanPoseEstimate")) {
		ALGO_ERR(74, "Model load failed! \n");
		return 4;
	}
	if (hpose_model_open(&h->face_pose, "CFacePoseEstimate")) {
		ALGO_ERR(80, "Model load failed! \n");
		return 4;
	}
	h->yaw_threshold = param->yaw_threshold;
	h->pitch_threshold = param->pitch_threshold;
	tracks_clear(h);
	return 0;
}

MI_S32 ALGO_HPOSE_HandleInit(MI_HPOSE_HANDLE handle, AlgoHposeInitParam_t *initParam)
{
	hpose_debug = algo_env_int("ALGO_DEBUG");
	if (!handle) {
		ALGO_ERR(29, "the handle not create\n");
		return 1;
	}
	if (hpose_init(handle, initParam)) {
		ALGO_ERR(37, "the handle init failed\n");
		return 1;
	}
	return 0;
}

static int min(int a, int b)
{
	return a < b ? a : b;
}

/* Grows a body to the shape of its model's picture, 192x256, around the same centre and inside the picture */
static void body_box_grow(HposeBbox_t *b, const HposeCropInfo_t *crop)
{
	float w = b->width;
	float half_w = w * 0.5f;
	float half_h = (float)b->height * 0.5f;
	float cx = (float)b->x + half_w;
	float cy = (float)b->y + half_h;
	float need = (float)(b->height * 192) / 256.0f;
	float x, y;

	if (w > need)
		half_h = (float)(b->width * 256) / 192.0f * 0.5f;
	else
		half_w = need * 0.5f;
	x = cx - (float)max(cx - half_w, 0);
	if (x > (float)min(cx + half_w, crop->width) - cx)
		x = (float)min(cx + half_w, crop->width) - cx;
	y = cy - (float)max(cy - half_h, 0);
	if (y > (float)min(cy + half_h, crop->height) - cy)
		y = (float)min(cy + half_h, crop->height) - cy;
	b->width = x + x;
	b->height = y + y;
	b->x = cx - (float)(b->width / 2);
	b->y = cy - (float)(b->height / 2);
}

static void face_box_grow(HposeBbox_t *b, const HposeCropInfo_t *crop)
{
	float cx = (float)b->x + (float)b->width * 0.5f;
	float cy = (float)b->y + (float)b->height * 0.5f;
	float half_w = (float)b->width * 1.4f * 0.5f;
	float half_h = (float)b->height * 1.4f * 0.5f;

	b->x = max(cx - half_w, 0);
	b->y = max(cy - half_h, 0);
	b->width = min(cx + half_w, crop->width) - b->x;
	b->height = min(cy + half_h, crop->height) - b->y;
}

static void boxes_give(struct hpose *h, struct hpose_boxes *out, const struct hpose_boxes *in,
		       void (*grow)(HposeBbox_t *b, const HposeCropInfo_t *crop), HposeBbox_t **box, MI_S32 *count)
{
	int i;

	free(out->box);
	out->box = in->count ? malloc(in->count * sizeof(*out->box)) : NULL;
	out->count = in->count;
	for (i = 0; i < in->count; i++) {
		out->box[i] = in->box[i];
		grow(&out->box[i], &h->crop);
	}
	*box = out->box;
	*count = out->count;
}

static int hpose_find(struct hpose *h, AlgoHposeInputInfo_t *in, HposeBbox_t **face, MI_S32 *faces, HposeBbox_t **body,
		      MI_S32 *bodies)
{
	int ret;

	if (!in) {
		ALGO_ERR(331, "the input of Schdule_FacePersionDetect is nullptr\n");
		return 7;
	}
	ret = hpose_person_find(h, in);
	if (ret) {
		ALGO_ERR(341, "person detect failed\n");
		return ret;
	}
	hpose_bodies_update(h, h->person.result.box, h->person.result.count);
	ret = hpose_face_find(h, in);
	if (ret) {
		ALGO_ERR(354, "face detect failed\n");
		return ret;
	}
	hpose_heads_update(h, h->face.result.box, h->face.result.count);
	boxes_give(h, &h->out_body, &h->person.result, body_box_grow, body, bodies);
	boxes_give(h, &h->out_face, &h->face.result, face_box_grow, face, faces);
	return 0;
}

MI_S32 ALGO_HPOSE_FacePersonDetect(MI_HPOSE_HANDLE handle, AlgoHposeInputInfo_t *stBufInfo, HposeBbox_t **faceBox,
				   MI_S32 *faceCount, HposeBbox_t **bodyBox, MI_S32 *bodyCount)
{
	int ret;

	if (!handle) {
		ALGO_ERR(47, "the handle not create \n");
		return 1;
	}
	ret = hpose_find(handle, stBufInfo, faceBox, faceCount, bodyBox, bodyCount);
	if (ret)
		ALGO_ERR(55, "the Schdule_FacePersionDetect failed\n");
	return ret;
}

static int head_recognize(struct hpose *h, AlgoHposeInputInfo_t *in, const HposeBbox_t *box, HposeHeadResult_t *result)
{
	FaceAngle_t angle;
	int ret;

	if (!in) {
		ALGO_ERR(412, "Schdule_PoseRecognition the input is nullptr \n");
		return 7;
	}
	ret = hpose_face_angle(h, in, &angle);
	if (ret) {
		ALGO_ERR(419, "fpose model infer failed\n");
		return ret;
	}
	hpose_head_judge(h, box, &angle, result);
	return 0;
}

MI_S32 ALGO_HPOSE_HeadPoseRecognition(MI_HPOSE_HANDLE handle, AlgoHposeInputInfo_t *stBufInfo, HposeBbox_t detBox,
				      HposeHeadResult_t *result)
{
	int ret;

	if (!handle) {
		ALGO_ERR(65, "the handle not create \n");
		return 1;
	}
	ret = head_recognize(handle, stBufInfo, &detBox, result);
	if (ret)
		ALGO_ERR(73, "the Schdule_PoseRecognition failed \n");
	return ret;
}

static int body_recognize(struct hpose *h, AlgoHposeInputInfo_t *in, const HposeBbox_t *box, HposeBodyResult_t *result)
{
	HposePoint_t point[HPOSE_POINTS];
	int ret;

	if (!in) {
		printf("[%s][%d]Schdule_PoseRecognition the input is nullptr \n", "Schdule_BodyPoseRecognition", 534);
		return -1;
	}
	ret = hpose_body_points(h, in, box, point);
	if (ret) {
		ALGO_ERR(542, "hpose model infer failed\n");
		return ret;
	}
	hpose_body_judge(h, box, point, result);
	return 0;
}

MI_S32 ALGO_HPOSE_BodyPoseRecognition(MI_HPOSE_HANDLE handle, AlgoHposeInputInfo_t *stBufInfo, HposeBbox_t detBox,
				      HposeBodyResult_t *result)
{
	int ret;

	if (!handle) {
		ALGO_ERR(83, " the handle not create \n");
		return 1;
	}
	ret = body_recognize(handle, stBufInfo, &detBox, result);
	if (ret)
		ALGO_ERR(91, "the Schdule_PoseRecognition failed \n");
	return ret;
}

MI_S32 ALGO_HPOSE_HandleDeinit(MI_HPOSE_HANDLE handle)
{
	struct hpose *h = handle;

	if (!h) {
		ALGO_ERR(101, " the handle not create \n");
		return 1;
	}
	tracks_clear(h);
	MI_IPU_DestroyCHN(h->person.model.chn);
	MI_IPU_DestroyCHN(h->face.model.chn);
	MI_IPU_DestroyCHN(h->body_pose.chn);
	MI_IPU_DestroyCHN(h->face_pose.chn);
	MI_IPU_DestroyDevice();
	return 0;
}

MI_S32 ALGO_HPOSE_ReleaseHandle(MI_HPOSE_HANDLE handle)
{
	struct hpose *h = handle;

	if (h) {
		tracks_clear(h);
		free(h->person.result.box);
		free(h->face.result.box);
		free(h->person.model.path);
		free(h->face.model.path);
		free(h->body_pose.path);
		free(h->face_pose.path);
		free(h);
	}
	return 0;
}
