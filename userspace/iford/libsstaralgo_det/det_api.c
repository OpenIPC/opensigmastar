#include <stdlib.h>
#include <string.h>

#include "det_internal.h"

#define DET_VERSION    "det#a02561"
#define STILL_OVERLAP  0.85f
#define STILL_PICTURES 5
#define STABLE_OVERLAP 0.63f
#define MAX_AGE        10

MI_S32 ALGO_DET_CreateHandle(void **handle)
{
	struct det *d = calloc(1, sizeof(*d));

	d->stable_overlap = STABLE_OVERLAP;
	d->still.overlap = STILL_OVERLAP;
	d->still.pictures = STILL_PICTURES;
	d->strict.label = -1;
	d->strict.overlap = 0.5f;
	d->strict.threshold = 0.5f;
	d->tracker.min_views = 1;
	d->tracker.max_age = MAX_AGE;
	d->tracker.next_id = 1;
	*handle = d;
	return 0;
}

/* The handle is freed by ALGO_DET_DeinitHandle */
MI_S32 ALGO_DET_ReleaseHandle(void *handle)
{
	return 0;
}

static int det_ready(const struct det *d)
{
	if (d->ready)
		return 1;
	ALGO_ERR(33, "det handle is not inited or deinit already!!!\n");
	return 0;
}

static void det_lock(struct det *d)
{
	int ret = pthread_mutex_lock(&d->lock);

	if (ret)
		ALGO_ERR(95, "lock mutex failed(return %d)\n", ret);
}

static void det_unlock(struct det *d)
{
	int ret = pthread_mutex_unlock(&d->lock);

	if (ret)
		ALGO_ERR(116, "unlock mutex failed(return %d)\n", ret);
}

MI_S32 ALGO_DET_GetInputAttr(void *handle, InputAttr_t *input_attr)
{
	struct det *d = handle;

	if (det_ready(d)) {
		const MI_IPU_TensorDesc_t *in = &d->model.desc.astMI_InputTensorDescs[0];

		input_attr->width = in->u32TensorShape[2];
		input_attr->height = in->u32TensorShape[1];
		input_attr->format = in->eElmFormat;
	}
	return 0;
}

static void stable_set(struct det *d, int enable, float overlap)
{
	if (det_ready(d)) {
		d->stable = enable;
		d->stable_overlap = overlap;
	}
}

static void still_set(struct det *d, int enable, float overlap)
{
	if (det_ready(d)) {
		d->still.enable = enable;
		d->still.overlap = overlap;
		d->still.pictures = STILL_PICTURES;
	}
}

/* Settings made before the tracker is first used are lost */
static void tracker_set(struct det *d, int enable, int min_views)
{
	if (det_ready(d)) {
		d->tracker.enable = enable;
		if (enable || d->tracker.used) {
			d->tracker.used = 1;
			d->tracker.min_views = min_views;
		}
	}
}

MI_S32 ALGO_DET_SetStableBox(void *handle, MI_BOOL stable)
{
	stable_set(handle, stable, STABLE_OVERLAP);
	return 0;
}

static int det_init(struct det *d, const DetectionInfo_t *info)
{
	MI_IPU_DevAttr_t dev = {0};
	MI_U32 size = 0;
	int ret;

	d->info = *info;
	ret = pthread_mutex_init(&d->lock, NULL);
	if (ret)
		ALGO_ERR(53, "init mutex failed(return %d)\n", ret);
	det_lock(d);
	det_model_size(&d->model, info->model, &size);
	d->model.threshold = d->info.threshold;
	dev.u32MaxVariableBufSize = size;
	dev.u32YUV420_W_Pitch_Alignment = 16;
	dev.u32YUV420_H_Pitch_Alignment = 2;
	dev.u32XRGB_W_Pitch_Alignment = 16;
	if (!d->info.had_create_device) {
		ret = MI_IPU_CreateDevice(&dev, NULL, d->info.ipu_firmware_path, 0);
		if (ret) {
			ALGO_ERR(162, "MI_IPU_CreateDevice failed(error code = %d)\n", ret);
			det_unlock(d);
			return ret;
		}
	}
	ret = det_model_open(&d->model);
	if (ret) {
		ALGO_ERR(170, "det model %s load failed(%d)!\n", d->info.model, ret);
		det_unlock(d);
		return 3;
	}
	det_unlock(d);
	d->ready = 1;
	return 0;
}

MI_S32 ALGO_DET_InitHandle(void *handle, DetectionInfo_t *init_info)
{
	DetectionInfo_t info;
	int ret;

	if (!handle) {
		ALGO_ERR(100, "the handle not create\n");
		return 1;
	}
	printf("libsstar_det release version: %s\n", DET_VERSION);
	if (!init_info) {
		ALGO_ERR(109, "params `init_info` should not be NULL\n");
		return 7;
	}
	memset(&info, 0, sizeof(info));
	strcpy(info.ipu_firmware_path, init_info->ipu_firmware_path[0] ? init_info->ipu_firmware_path : ALGO_FIRMWARE);
	strcpy(info.model, init_info->model);
	info.threshold = init_info->threshold;
	info.disp_size = init_info->disp_size;
	info.had_create_device = init_info->had_create_device;
	ret = det_init(handle, &info);
	if (ret)
		ALGO_ERR(136, "the handle init failed\n");
	return ret;
}

MI_S32 ALGO_DET_SetTracker(void *handle, MI_S32 tk_type, MI_S32 md_type)
{
	struct det *d = handle;

	if (tk_type != 0 && tk_type != 1) {
		ALGO_ERR(154, "invalid parameter tk_type = %d, should be 0 or 1!\n", tk_type);
		return 2;
	}
	if (md_type != 0 && md_type != 1) {
		ALGO_ERR(158, "invalid parameter md_type = %d, should be 0 or 1!\n", md_type);
		return 2;
	}
	if (!tk_type && md_type) {
		ALGO_ERR(162, "invalid parameter combination: tk_type = %d, md_type = %d!\n", tk_type, md_type);
		return 2;
	}
	tracker_set(d, tk_type || d->strict.enable, 1);
	still_set(d, md_type, STILL_OVERLAP);
	return 0;
}

MI_S32 ALGO_DET_SetTracker2(void *handle, DetTrackParams_t track_params)
{
	int min_views = track_params.ignore_frame_number;
	float still = track_params.static_sensitive;

	tracker_set(handle, track_params.enable, min_views ? min_views : 1);
	still_set(handle, track_params.ignore_static_objects, still != 0.0f ? still : STILL_OVERLAP);
	stable_set(handle, track_params.stable_bbox, track_params.stable_sensitive);
	return 0;
}

MI_S32 ALGO_DET_SetThreshold(void *handle, MI_FLOAT threshold)
{
	struct det *d = handle;

	if (!d) {
		ALGO_ERR(242, "the handle not create\n");
		return 1;
	}
	if (threshold < 0.0f || threshold > 1.0f)
		return 2;
	if (det_ready(d)) {
		d->info.threshold = threshold;
		d->model.threshold = threshold;
	}
	return 0;
}

static int det_find(struct det *d, const ALGO_Input_t *in, struct det_boxes *b)
{
	MI_IPU_TensorVector_t invec = {0};
	int ret;

	if (!det_ready(d))
		return 6;
	invec.astArrayTensors[0].ptTensorData[0] = in->p_vir_addr;
	invec.astArrayTensors[0].phyTensorAddr[0] = in->phy_addr;
	MI_SYS_FlushInvCache(in->p_vir_addr, in->buf_size);
	det_lock(d);
	ret = det_model_run(&d->model, &invec, d->info.disp_size.width, d->info.disp_size.height);
	det_unlock(d);
	if (ret) {
		ALGO_ERR(318, "model invoke is failed\n");
		return ret;
	}
	b->count = b->room = d->model.found.count;
	b->box = malloc(b->count * sizeof(*b->box) + 1);
	memcpy(b->box, d->model.found.box, b->count * sizeof(*b->box));
	return 0;
}

static MI_U32 minu(MI_U32 a, MI_U32 b)
{
	return a < b ? a : b;
}

/* The common area is counted in whole points and wraps around for boxes that do not touch */
static float overlap(const struct det_box *a, const struct det_box *b)
{
	MI_U32 x0 = a->x0 <= b->x0 ? b->x0 : a->x0;
	MI_U32 y0 = a->y0 <= b->y0 ? b->y0 : a->y0;
	MI_U32 x1 = minu(a->x1, b->x1);
	MI_U32 y1 = minu(a->y1, b->y1);
	float common = (x1 - x0) * (y1 - y0);
	float all = (a->x1 - a->x0) * (a->y1 - a->y0) + (b->x1 - b->x0) * (b->y1 - b->y0) - common;

	return common / (float)((double)all + 1e-6);
}

/* A box that is nearly where one of the last picture was takes its place */
static void boxes_hold(struct det *d, struct det_boxes *b)
{
	int i, k;

	for (i = 0; i < b->count; i++) {
		float best = 0.0f;
		int at = -1;

		for (k = 0; k < d->last.count; k++) {
			float v = overlap(&b->box[i], &d->last.box[k]);

			if (v > best) {
				best = v;
				at = k;
			}
		}
		if (best > d->stable_overlap && at >= 0)
			b->box[i] = d->last.box[at];
	}
}

static int boxes_filter(struct det *d, struct det_boxes *b)
{
	if (d->tracker.enable) {
		det_track(&d->tracker, b);
		if (d->still.enable || d->strict.enable) {
			det_still_mark(&d->tracker, &d->still);
			if (d->strict.enable)
				det_strict_mark(&d->tracker, &d->strict, b);
		}
		det_tracks_show(d, b);
	} else if (d->strict.enable) {
		ALGO_ERR(286, "tracker should be enable in strict mode!\n");
		return 2;
	}
	if (d->stable)
		boxes_hold(d, b);
	return 0;
}

MI_S32 ALGO_DET_Run(void *handle, const ALGO_Input_t *algo_input, Box_t bboxes[MAX_DET_OBJECT], MI_S32 *num_bboxes)
{
	struct det *d = handle;
	struct det_boxes b = {0};
	int ret, i;

	ret = det_find(d, algo_input, &b);
	if (ret) {
		ALGO_ERR(280, "detect error (error code = %d)\n", ret);
		return ret;
	}
	ret = boxes_filter(d, &b);
	if (ret) {
		free(b.box);
		return ret;
	}
	free(d->last.box);
	d->last = b;
	*num_bboxes = 0;
	for (i = 0; i < b.count && i < MAX_DET_OBJECT; i++) {
		Box_t *out = &bboxes[*num_bboxes];

		if (b.box[i].label < 0)
			continue;
		out->x = b.box[i].x0;
		out->y = b.box[i].y0;
		out->width = b.box[i].x1 - b.box[i].x0;
		out->height = b.box[i].y1 - b.box[i].y0;
		out->class_id = b.box[i].label;
		out->score = b.box[i].score;
		out->pts = algo_input->pts;
		++*num_bboxes;
	}
	return 0;
}

static void det_deinit(struct det *d)
{
	int ret;

	if (!d->ready) {
		ALGO_ERR(183, "no need to deinit handle: det handle is not inited or already deinited!\n");
		return;
	}
	d->ready = 0;
	det_lock(d);
	det_model_close(&d->model);
	det_tracker_free(&d->tracker);
	if (!d->info.had_create_device)
		MI_IPU_DestroyDevice();
	det_unlock(d);
	ret = pthread_mutex_destroy(&d->lock);
	if (ret)
		ALGO_ERR(74, "destroy mutex failed(return %d)\n", ret);
}

MI_S32 ALGO_DET_DeinitHandle(void *handle)
{
	struct det *d = handle;

	if (!d) {
		ALGO_ERR(356, "the handle not create\n");
		return 1;
	}
	det_deinit(d);
	det_tracker_free(&d->tracker);
	det_model_free(&d->model);
	free(d->last.box);
	free(d);
	return 0;
}

MI_S32 ALGO_DET_SetStrictMode(void *handle, DetStrictModeParams_t params)
{
	struct det *d = handle;

	if (!d) {
		ALGO_ERR(380, "the handle not create\n");
		return 1;
	}
	if (det_ready(d)) {
		d->strict.enable = params.enable;
		det_model_parts(&d->model, &d->strict);
		if (d->strict.enable)
			d->tracker.enable = 1;
	}
	return 0;
}
