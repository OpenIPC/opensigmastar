#include <math.h>
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "algo_common.h"
#include "fr_internal.h"

#define OVERLAP_MAX      0.45f
#define ALIGN_PIXELS     (FR_ALIGN_SIZE * FR_ALIGN_SIZE)

struct face_handle {
	struct fr_boxes now;
	struct fr_boxes last;
	struct fr_boxes found;
	struct fr_tracker *tracker;
	AlgoFrFilterParam_t param;
	MI_BOOL param_set;
};

static struct {
	MI_U8 mode;
	MI_BOOL device_shared;
	float attr_threshold;
	pthread_mutex_t detect_lock;
	pthread_mutex_t feature_lock;
	pthread_mutex_t attr_lock;
	struct fr_detector detector;
	struct fr_model feature;
	struct fr_model cos;
	struct fr_attr_net attr;
	struct fr_attr_net emotion;
	struct fr_model quality;
} fr;

static int fr_ready;

static struct face_handle *handle_get(MI_S64 id)
{
	return (struct face_handle *)(intptr_t)id;
}

static int device_create(const InitFrParam_t *p)
{
	MI_IPU_DevAttr_t dev = {0};
	MI_U32 size = 0;
	MI_U32 need = 0;

	fr.mode = p->fr_mode;
	if (fr.mode & FR_MODE_FACE_DET) {
		size = fr_model_size(&fr.detector.model, (const char *)p->det_model_path, 76, "Detect");
		need = max(need, size);
	}
	if (fr.mode & FR_MODE_FACE_RECOG) {
		size = fr_model_size(&fr.feature, (const char *)p->feature_model_path, 422, "FeatureNet");
		need = max(need, size);
		size = fr_model_size(&fr.cos, (const char *)p->cos_model_path, 543, "FeatureNet");
		need = max(need, size);
	}
	if (fr.mode & FR_MODE_FACE_ATTR) {
		fr_attr_size(&fr.attr, (const char *)p->attr_model_path, &size);
		need = max(need, size);
	}
	if (fr.mode & FR_MODE_FACE_EMOTION) {
		fr_attr_size(&fr.emotion, (const char *)p->emo_model_path, &size);
		need = max(need, size);
	}
	if (fr.mode & FR_MODE_FACE_QUANTILY) {
		fr_quality_size(&fr.quality, (const char *)p->quanlity_model_path, &size);
		need = max(need, size);
	}
	if (!need) {
		ALGO_ERR(88, "the MaxVariSize is %d,please check modelpath and fr_mode \n\n", need);
		return 5;
	}
	pthread_mutex_init(&fr.detect_lock, NULL);
	pthread_mutex_init(&fr.feature_lock, NULL);
	pthread_mutex_init(&fr.attr_lock, NULL);
	if (!p->had_create_device) {
		dev.u32MaxVariableBufSize = need;
		dev.u32YUV420_W_Pitch_Alignment = 16;
		dev.u32YUV420_H_Pitch_Alignment = 2;
		dev.u32XRGB_W_Pitch_Alignment = 16;
		if (MI_IPU_CreateDevice(&dev, NULL, (char *)p->ipu_firware_bin, 0)) {
			ALGO_ERR(104, "create ipu device failed! \n");
			return -1;
		}
	}
	fr.device_shared = p->had_create_device;
	return 0;
}

static int models_load(void)
{
	int ret;

	if (fr.mode & FR_MODE_FACE_DET) {
		pthread_mutex_lock(&fr.detect_lock);
		ret = fr_detector_load(&fr.detector);
		pthread_mutex_unlock(&fr.detect_lock);
		if (ret) {
			ALGO_ERR(118, "DetectBySflnet load model fail \n");
			return 4;
		}
	}
	if (fr.mode & FR_MODE_FACE_RECOG) {
		pthread_mutex_lock(&fr.feature_lock);
		ret = fr_feature_load(&fr.feature);
		pthread_mutex_unlock(&fr.feature_lock);
		if (ret) {
			ALGO_ERR(130, "FeatureNet load model fail\n");
			return 4;
		}
		fr_cos_load(&fr.cos);
	}
	if (fr.mode & FR_MODE_FACE_ATTR && fr_attr_load(&fr.attr)) {
		ALGO_ERR(143, "FarNet load model fail\n");
		return 4;
	}
	if (fr.mode & FR_MODE_FACE_EMOTION && fr_attr_load(&fr.emotion)) {
		ALGO_ERR(155, "FarNet load model fail\n");
		return 4;
	}
	if (fr.mode & FR_MODE_FACE_QUANTILY && fr_quality_load(&fr.quality)) {
		ALGO_ERR(166, "FaceQuanlity load model fail \n");
		return 4;
	}
	return 0;
}

static int fr_init(const InitFrParam_t *p)
{
	int ret = device_create(p);

	if (!ret)
		ret = models_load();
	if (ret)
		return ret;
	fr.attr_threshold = p->attr_thredhold;
	fr.attr.threshold = p->attr_thredhold;
	fr.emotion.threshold = p->attr_thredhold;
	fr.detector.overlap = OVERLAP_MAX;
	fr.detector.threshold = p->det_thredhold;
	fr.detector.min_size = p->box_min_size;
	fr.detector.angle_ratio = p->filter_angle_ratio;
	fr.detector.eye_distance = p->eye_distance;
	return 0;
}

static void fr_exit(void)
{
	if (fr.mode & FR_MODE_FACE_DET) {
		pthread_mutex_lock(&fr.detect_lock);
		fr_detector_unload(&fr.detector);
		pthread_mutex_unlock(&fr.detect_lock);
	}
	if (fr.mode & FR_MODE_FACE_RECOG) {
		pthread_mutex_lock(&fr.feature_lock);
		fr_feature_unload(&fr.feature);
		pthread_mutex_unlock(&fr.feature_lock);
		fr_feature_unload(&fr.cos);
	}
	if (fr.mode & FR_MODE_FACE_ATTR) {
		pthread_mutex_lock(&fr.attr_lock);
		fr_attr_unload(&fr.attr);
		pthread_mutex_unlock(&fr.attr_lock);
	}
	if (fr.mode & FR_MODE_FACE_EMOTION) {
		pthread_mutex_lock(&fr.attr_lock);
		fr_attr_unload(&fr.emotion);
		pthread_mutex_unlock(&fr.attr_lock);
	}
	if (fr.mode & FR_MODE_FACE_QUANTILY)
		MI_IPU_DestroyCHN(fr.quality.chn);
	pthread_mutex_destroy(&fr.detect_lock);
	pthread_mutex_destroy(&fr.feature_lock);
	pthread_mutex_destroy(&fr.attr_lock);
	if (!fr.device_shared)
		MI_IPU_DestroyDevice();
}

MI_S32 ALGO_FR_Init(InitFrParam_t initParam)
{
	setenv("SS_ALGO_S", "0", 0);
	if (fr_ready) {
		ALGO_ERR(23, "The facerecognition has inited \n");
		return 0;
	}
	if (fr_init(&initParam)) {
		ALGO_ERR(32, "The FaceRecognition init failed \n");
		return 5;
	}
	fr_ready = 1;
	printf("%s \n", "sdk_version:2022_11_30_fr100" "commit_fr#a4f07");
	return 0;
}

MI_S32 ALGO_FR_CreateHandle(MI_S64 *detectorId)
{
	if (fr_ready != 1) {
		ALGO_ERR(46, "The FaceRecognitionSDK is not inited \n");
		return 6;
	}
	if (!detectorId) {
		ALGO_ERR(51, "the detectorID input is nullptr\n");
		return 1;
	}
	*detectorId = (intptr_t)calloc(1, sizeof(struct face_handle));
	return 0;
}

MI_S32 ALGO_FR_HandleResetParam(MI_S64 detectorID, AlgoFrFilterParam_t param)
{
	struct face_handle *h = handle_get(detectorID);

	if (fr_ready != 1) {
		ALGO_ERR(64, "The FaceRecognitionSDK is not inited \n");
		return 6;
	}
	h->param = param;
	h->param_set = TRUE;
	return 0;
}

MI_S32 ALGO_FR_ReleaseHandle(MI_S64 detectorId)
{
	struct face_handle *h = handle_get(detectorId);

	if (fr_ready != 1) {
		ALGO_ERR(345, "The FaceRecognitionSDK is not inited \n");
		return 6;
	}
	if (!h)
		return 0;
	fr_tracker_free(h->tracker);
	free(h->found.box);
	free(h->last.box);
	free(h->now.box);
	free(h);
	return 0;
}

MI_S32 ALGO_FR_Cleanup(void)
{
	if (fr_ready != 1) {
		ALGO_ERR(365, "The FaceRecognitionSDK is not inited \n");
		return 6;
	}
	fr_exit();
	fr_ready = 0;
	return 0;
}

static float face_area(const DetectBox_t *b)
{
	return (b->x2 - b->x1) * (b->y2 - b->y1);
}

/* The largest first; half the passes only, the other half is not in order */
static void faces_sort(DetectBox_t *box, int count)
{
	int i, j;

	for (i = 0; i < count / 2; i++) {
		for (j = count - 1; j > 0; j--) {
			if (face_area(&box[j - 1]) < face_area(&box[j])) {
				DetectBox_t b = box[j];

				box[j] = box[j - 1];
				box[j - 1] = b;
			}
		}
	}
}

static int faces_detect(struct face_handle *h, const AlgoFrInputInfo_t *in, int width, int height, int type,
			struct fr_boxes *out)
{
	struct fr_boxes found = {0};
	int ret;
	int i;

	if (!in || width <= 0 || height <= 0) {
		ALGO_ERR(349, "The FR_DETECT input is nullptr \n");
		return 7;
	}
	pthread_mutex_lock(&fr.detect_lock);
	ret = fr_detector_run(&fr.detector, in, width, height, h->param_set ? &h->param : NULL, &found);
	pthread_mutex_unlock(&fr.detect_lock);
	if (ret) {
		ALGO_ERR(371, "The Detect_inference is failed \n\n");
		return ret;
	}
	free(h->found.box);
	h->found.count = found.count;
	h->found.box = found.count ? malloc(found.count * sizeof(*found.box)) : NULL;
	for (i = 0; i < found.count; i++) {
		h->found.box[i] = found.box[i];
		h->found.box[i].face_id = -1;
		h->found.box[i].move = 0.0f;
	}
	faces_sort(h->found.box, found.count);
	*out = h->found;
	if (type == 0 && out->count)
		out->count = 1;
	return 0;
}

static int track_box_find(const struct fr_object *o, const struct fr_boxes *found)
{
	int x1 = o->x;
	int y1 = o->y;
	int x2 = o->x + o->width;
	int y2 = o->y + o->height;
	float best = -1.0f;
	int place = 0;
	int i;

	for (i = 0; i < found->count; i++) {
		const DetectBox_t *b = &found->box[i];
		int width = min(x2, (int)b->x2) - max(x1, (int)b->x1);
		int height = min(y2, (int)b->y2) - max(y1, (int)b->y1);
		float common = max(width, 0) * max(height, 0);
		float area = fminf(o->width * o->height, face_area(b));
		float part;

		area = area < 0.1f ? 0.1 + 1e-6 : area + 1e-6;
		part = common / area;
		if (part > best) {
			best = part;
			place = i;
		}
	}
	return best > 0.45 ? place : -1;
}

/* 1: did not move, less the further the centre went for its width */
static float face_moved(const DetectBox_t *b, const struct fr_boxes *last)
{
	float x = (b->x1 + b->x2) * 0.5f;
	float y = (b->y1 + b->y2) * 0.5f;
	float move = 0.99999f;
	int i;

	for (i = 0; i < last->count; i++) {
		const DetectBox_t *p = &last->box[i];
		float way;

		if (p->face_id != b->face_id)
			continue;
		way = fabsf(y - (p->y1 + p->y2) * 0.5f) + fabsf(x - (p->x1 + p->x2) * 0.5f);
		way = way / (p->x2 - p->x1 + 1e-6);
		move = way < 1.0f ? 1.0f - way : 0.0f;
	}
	return move;
}

static int faces_track(struct face_handle *h, const AlgoFrInputInfo_t *in, int width, int height, int type,
		       struct fr_boxes *out)
{
	struct fr_boxes found = {0};
	struct fr_object *object;
	struct fr_tracked *track;
	int count;
	int ret;
	int i;

	if (!in || width <= 0 || height <= 0) {
		ALGO_ERR(480, "FR_DetectAndTrack input is nullptr \n\n");
		return 7;
	}
	ret = faces_detect(h, in, width, height, type, &found);
	if (ret) {
		ALGO_ERR(492, "FR_DetectAndTrack detect failed \n\n");
		return ret;
	}
	object = malloc((found.count + 1) * sizeof(*object));
	for (i = 0; i < found.count; i++) {
		const DetectBox_t *b = &found.box[i];

		object[i] = (struct fr_object){b->x1, b->y1, b->x2 - b->x1, b->y2 - b->y1, b->score};
	}
	count = fr_tracker_update(h->tracker, object, found.count, &track);
	free(object);

	free(h->last.box);
	h->last = h->now;
	h->now.box = count ? malloc(count * sizeof(*h->now.box)) : NULL;
	h->now.count = 0;
	for (i = 0; i < count; i++) {
		int place = track_box_find(&track[i].object, &found);
		DetectBox_t *b;

		if (place < 0)
			continue;
		b = &h->now.box[h->now.count++];
		*b = found.box[place];
		b->face_id = track[i].id;
		b->move = face_moved(b, &h->last);
		if (h->param.motion_sensitive > b->move)
			b->befiltered = 1;
	}
	*out = h->now;
	return 0;
}

static int image_detect(struct face_handle *h, const AlgoFrInputInfo_t *in, int width, int height, const ParamDet_t *param,
			struct fr_boxes *out)
{
	int ret;

	if (!in || width <= 0 || height <= 0) {
		ALGO_ERR(285, "The FR_image_detect input is nullptr\n");
		return 8;
	}
	if (!param) {
		ALGO_ERR(290, "The datatype param is invalid\n");
		return 2;
	}
	if (!(fr.mode & FR_MODE_FACE_DET)) {
		ALGO_ERR(295, "The fr_mode not set detect\n");
		return 2;
	}
	if (!h->tracker && param->datatype > 1)
		h->tracker = fr_tracker_create(width, height);
	switch (param->datatype) {
	case 0:
	case 1:
		ret = faces_detect(h, in, width, height, param->datatype, out);
		if (ret)
			ALGO_ERR(316, "FR_Detect failed \n\n");
		return ret;
	case 2:
		ret = faces_track(h, in, width, height, 0, out);
		if (ret)
			ALGO_ERR(325, "FR_DetectAndTrack failed\n");
		return ret;
	case 3:
		ret = faces_track(h, in, width, height, 1, out);
		if (ret)
			ALGO_ERR(334, "FR_DetectAndTrack failed \n");
		return ret;
	default:
		ALGO_ERR(340, "the paramDet datatype is wrong\n");
		return 2;
	}
}

MI_S32 ALGO_FR_Detect(MI_S64 detectId, AlgoFrInputInfo_t *stBufInfo, MI_S32 width, MI_S32 height, ParamDet_t *params,
		      DetectBox_t **detectOut, MI_S32 *faceCount)
{
	struct fr_boxes out = {0};
	int ret;

	if (fr_ready != 1) {
		ALGO_ERR(91, "The FaceRecognitionSDK is not inited \n");
		return 6;
	}
	if (!stBufInfo || width <= 0 || !params) {
		ALGO_ERR(96, "The input params is invalid \n\n");
		return 2;
	}
	ret = image_detect(handle_get(detectId), stBufInfo, width, height, params, &out);
	if (ret) {
		ALGO_ERR(106, "FR_Detect is failed \n");
		return ret;
	}
	*detectOut = out.count ? out.box : NULL;
	*faceCount = out.count;
	return 0;
}

static double angle_part(float angle)
{
	return exp(-(angle * angle) / 400.0f);
}

/* 1: seen from the front */
static float angle_quality(const FaceQuanlityAngle_t *a)
{
	float pitch = fabsf(a->pitch);
	float yaw = fabsf(a->yaw);
	float roll = fabsf(a->roll);

	if (pitch > 30.0f || yaw > 30.0f || roll > 30.0f)
		return angle_part(fmaxf(fmaxf(pitch, yaw), roll));
	if (yaw + pitch > 40.0f)
		return angle_part(roll) * 0.2 + angle_part(yaw + pitch) * 0.8;
	if (yaw + pitch > 20.0f && roll > 15.0f)
		return angle_part(roll) * 0.5 + angle_part(yaw + pitch) * 0.5;
	return angle_part(roll) * 0.2 + (angle_part(pitch) + angle_part(yaw)) * 0.4;
}

static int face_quality(const AlgoFrInputInfo_t *in, DetectBox_t *box, float threshold, FaceQuanlityAngle_t *out)
{
	FaceQuanlityAngle_t angle = {0};
	int ret;

	if (!in || !box) {
		ALGO_ERR(697, "face_quanlity input data is nullptr\n");
		return 7;
	}
	if (!(fr.mode & FR_MODE_FACE_QUANTILY)) {
		ALGO_ERR(703, "The fr_mode not set FR_MODE_FACE_QUANTILY\n");
		return 2;
	}
	ret = fr_quality_run(&fr.quality, in, &angle);
	if (ret) {
		ALGO_ERR(713, "FaceAngleInfer failed %d\n\n", ret);
		return ret;
	}
	*out = angle;
	if (box->landmark[1].x - box->landmark[0].x > 10.0f)
		out->quanlity = angle_quality(&angle);
	else
		out->quanlity = 0.0f;
	if (threshold > out->quanlity)
		box->befiltered = 1;
	return 0;
}

MI_S32 ALGO_FR_FaceQuanlity(MI_S64 detectId, AlgoFrInputInfo_t *stBufInfo, DetectBox_t *box, AlgoFaceQuanlityParam_t param,
			    FaceQuanlityAngle_t *angle)
{
	int ret;

	if (fr_ready != 1) {
		ALGO_ERR(118, "The SSTAR_FaceRecegnition is not inited \n");
		return 6;
	}
	if (!stBufInfo) {
		ALGO_ERR(123, "The input params is invalid \n\n");
		return 2;
	}
	ret = face_quality(stBufInfo, box, param.thredhold, angle);
	if (ret)
		ALGO_ERR(133, "ALGO_FR_FaceQuanlity is failed \n");
	return ret;
}

static MI_U8 color_limit(int v)
{
	return v < 0 ? 0 : v > 255 ? 255 : v;
}

/* NV12 to BGR with a zero as the fourth byte */
static void color_convert(const MI_U8 *y, MI_U8 *out)
{
	const MI_U8 *uv = y + ALIGN_PIXELS;
	int row, col;

	for (row = 0; row < FR_ALIGN_SIZE; row++) {
		for (col = 0; col < FR_ALIGN_SIZE; col++, out += 4) {
			const MI_U8 *c = &uv[row / 2 * FR_ALIGN_SIZE + (col & ~1)];
			int luma = *y++ * 64;
			int u = c[0] - 128;
			int v = c[1] - 128;

			out[0] = color_limit((luma + 113 * u) >> 6);
			out[1] = color_limit((luma - 46 * v - 22 * u) >> 6);
			out[2] = color_limit((luma + 90 * v) >> 6);
			out[3] = 0;
		}
	}
}

MI_S32 ALGO_FR_Align(MI_U8 *imageData, MI_S32 width, MI_S32 height, MI_S32 type, DetectBox_t detectOut, MI_U8 *outData)
{
	static const float place[FR_POINT_LEN * 2] = {
		38.2946f, 51.6963f, 73.5318f, 51.5014f, 56.0252f, 71.7366f, 41.5493f, 92.3655f, 70.729904f, 92.2041f,
	};
	MI_U8 aligned[ALIGN_PIXELS * 3 / 2];
	float half[6];
	float tm[6];

	fr_affine_get(place, &detectOut.landmark[0].x, FR_POINT_LEN, tm);
	if (type != 1) {
		fr_warp(imageData, width, height, outData, FR_ALIGN_SIZE, FR_ALIGN_SIZE, 4, tm);
		return 0;
	}
	memcpy(half, tm, sizeof(half));
	half[2] /= 2;
	half[5] /= 2;
	fr_warp(imageData, width, height, aligned, FR_ALIGN_SIZE, FR_ALIGN_SIZE, 1, tm);
	fr_warp(imageData + width * height, width / 2, height / 2, aligned + ALIGN_PIXELS, FR_ALIGN_SIZE / 2,
		FR_ALIGN_SIZE / 2, 2, half);
	color_convert(aligned, outData);
	return 0;
}

static int feature_extract(const MI_U8 *image, MI_S16 *feature)
{
	int ret;

	if (!image) {
		ALGO_ERR(740, "FR_FeatureExtract input is nullptr \n\n");
		return 7;
	}
	if (!(fr.mode & FR_MODE_FACE_RECOG)) {
		ALGO_ERR(745, "The fr_mode not set recog\n");
		return 2;
	}
	pthread_mutex_lock(&fr.feature_lock);
	ret = fr_feature_run(&fr.feature, image, feature);
	pthread_mutex_unlock(&fr.feature_lock);
	if (ret)
		ALGO_ERR(756, "Feature_infer failed \n\n");
	return ret;
}

MI_S32 ALGO_FR_FeatureExtract(MI_S64 detectId, MI_U8 *imageData, MI_S16 *featureOut)
{
	int ret;

	if (fr_ready != 1) {
		ALGO_ERR(236, "The SSTAR_FaceRecegnition_FeatureExtract is not inited \n");
		return 6;
	}
	if (!imageData) {
		ALGO_ERR(241, "The SSTAR_FaceRecegnition_FeatureExtract input params is invalid \n");
		return 2;
	}
	ret = feature_extract(imageData, featureOut);
	if (ret)
		ALGO_ERR(251, "FR_FeatureExtract is failed \n");
	return ret;
}

/* When the last net fails its results are those of the one before it */
static int face_attributes(struct face_handle *h, const AlgoFrInputInfo_t *in, FaceAttr_t *out)
{
	const struct fr_label *label = NULL;
	float threshold;
	int ret = 0;

	if (!in) {
		ALGO_ERR(767, "FR_DetectAndTrack input is nullptr \n\n");
		return 7;
	}
	if (!(fr.mode & FR_MODE_FACE_ATTR)) {
		ALGO_ERR(772, "The fr_mode not set attr\n");
		return 2;
	}
	pthread_mutex_lock(&fr.attr_lock);
	threshold = h->param_set ? h->param.attr_thredhold : fr.attr_threshold;
	fr.attr.threshold = threshold;
	fr.emotion.threshold = threshold;
	ret = fr_attr_run(&fr.attr, in, &label);
	if (ret) {
		pthread_mutex_unlock(&fr.attr_lock);
		ALGO_ERR(817, "Far_infer failed \n\n");
		return ret;
	}
	out->eye_glass = label[0].label;
	out->male = label[1].label;
	out->mask = label[2].label;
	out->mustache = label[3].label;
	out->age = label[4].mean;
	if (fr.mode & FR_MODE_FACE_EMOTION) {
		ret = fr_attr_run(&fr.emotion, in, &label);
		if (!ret)
			out->emotion = label[0].label;
	}
	pthread_mutex_unlock(&fr.attr_lock);
	if (ret)
		ALGO_ERR(817, "Far_infer failed \n\n");
	return ret;
}

MI_S32 ALGO_FR_Attr(MI_S64 detectId, AlgoFrInputInfo_t *stBufInfo, FaceAttr_t *results)
{
	int ret;

	if (fr_ready != 1) {
		ALGO_ERR(263, "The SSTAR_FaceRecegnition_FeatureExtract is not inited \n");
		return 6;
	}
	if (!stBufInfo) {
		ALGO_ERR(268, "The input params is invalid \n\n");
		return 2;
	}
	ret = face_attributes(handle_get(detectId), stBufInfo, results);
	if (ret)
		ALGO_ERR(278, "FR_Attr is failed \n");
	return ret;
}

MI_S32 ALGO_FR_FeatureCompare(MI_S16 *feature1, MI_S16 *feature2, MI_S32 length, MI_FLOAT *simility)
{
	if (!feature1 || !feature2) {
		ALGO_ERR(290, "the features is nullptr \n");
		return 2;
	}
	fr_feature_compare(feature1, feature2, length, simility);
	return 0;
}

static int batch_check(const void *a, const void *b, int line)
{
	if (!a || !b) {
		ALGO_ERR(line, "the feature input is nullptr\n");
		return 1;
	}
	if (!(fr.mode & FR_MODE_FACE_RECOG)) {
		ALGO_ERR(line + 6, "The fr_mode not set recog\n");
		return 2;
	}
	return 0;
}

static void rest_compare(const MI_S16 *feature, const MI_S16 *batch, int from, int count, float *similarity)
{
	int i;

	for (i = from; i < count; i++)
		fr_feature_compare(feature, batch + i * FEATURE_LEN, FEATURE_LEN, &similarity[i]);
}

/* The net compares 256 at a time, the rest is done here */
MI_S32 ALGO_FR_BatchFeatureCompare(MI_S64 detectId, MI_S16 *feature1, MI_S16 *feature2, MI_S32 batch, MI_FLOAT *simility)
{
	int blocks = batch / FR_BATCH;
	int ret;
	int i;

	if (!feature1 || !feature2) {
		ALGO_ERR(303, "the features is nullptr \n");
		return 2;
	}
	ret = batch_check(feature1, feature2, 609);
	if (ret) {
		ret = ret == 1 ? 0 : ret;
	} else {
		for (i = 0; i < blocks; i++)
			fr_cos_run(&fr.cos, feature1, feature2 + i * FR_BATCH * FEATURE_LEN, simility + i * FR_BATCH);
		rest_compare(feature1, feature2, blocks * FR_BATCH, batch, simility);
	}
	if (ret)
		ALGO_ERR(313, "batch compare is failed \n");
	return ret;
}

MI_S32 ALGO_FR_BatchFeatureCompareV2(MI_S64 detectId, AlgoFrInputInfo_t *feature1, AlgoFrInputInfo_t *batchFeature,
				     MI_S32 batch, MI_FLOAT *simility)
{
	const MI_U32 block_size = FR_BATCH * FEATURE_LEN * sizeof(MI_S16);
	int blocks = batch / FR_BATCH;
	int ret;
	int i;

	if (!feature1 || !batchFeature) {
		ALGO_ERR(324, "the features is nullptr \n");
		return 2;
	}
	ret = batch_check(feature1, batchFeature, 638);
	if (ret) {
		ret = ret == 1 ? 0 : ret;
	} else {
		for (i = 0; i < blocks; i++) {
			MI_IPU_Tensor_t block = {0};

			block.ptTensorData[0] = (MI_U8 *)batchFeature->pt_tensor_data + i * block_size;
			block.phyTensorAddr[0] = batchFeature->phy_tensor_addr + i * block_size;
			fr_cos_run_phy(&fr.cos, feature1, &block, simility + i * FR_BATCH);
		}
		rest_compare(feature1->pt_tensor_data, batchFeature->pt_tensor_data, blocks * FR_BATCH, batch, simility);
	}
	if (ret)
		ALGO_ERR(334, "batch compare is failed \n");
	return ret;
}
