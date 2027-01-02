#include <stdlib.h>
#include <string.h>

#include "hgr_internal.h"

MI_S32 ALGO_HGR_CreateHandle(MI_HGR_HANDLE *handle)
{
	*handle = calloc(1, sizeof(struct hgr));
	return 0;
}

static int hgr_init(struct hgr *h, AlgoHgrInitParam_t *param)
{
	MI_IPU_DevAttr_t dev = {0};
	MI_U32 size = 0;
	MI_S32 max;

	h->detect.crop = param->disp_area;
	h->detect.threshold = param->thredhold;
	hgr_detect_size(&h->detect, (char *)param->det_model, &size);
	max = size;
	hgr_pose_size(&h->pose, (char *)param->land_model, &size);
	if (max < (MI_S32)size)
		max = size;
	dev.u32MaxVariableBufSize = max < 0 ? -1 : max;
	dev.u32YUV420_W_Pitch_Alignment = 16;
	dev.u32YUV420_H_Pitch_Alignment = 2;
	dev.u32XRGB_W_Pitch_Alignment = 16;
	if (MI_IPU_CreateDevice(&dev, NULL, (char *)param->ipu_firmware_path, 0)) {
		ALGO_ERR(34, "create ipu device failed! \n");
		return -1;
	}
	hgr_detect_open(&h->detect);
	hgr_pose_open(&h->pose);
	hgr_tracks_clear(h);
	h->next_id = 0;
	return 0;
}

MI_S32 ALGO_HGR_HandleInit(MI_HGR_HANDLE handle, AlgoHgrInitParam_t *initParam)
{
	if (!initParam) {
		ALGO_ERR(19, "the input param is nullptr \n");
		return 2;
	}
	hgr_init(handle, initParam);
	printf("HGR Init SUCCESS");
	return 0;
}

MI_S32 ALGO_HGR_HandPersonDetect(MI_HGR_HANDLE handle, AlgoHgrInputInfo_t *stBufInfo, HgrBbox_t **detBox, MI_S32 *count)
{
	struct hgr *h = handle;

	if (!h || !stBufInfo) {
		ALGO_ERR(34, "the hand gesture recognition  handle or stBufInfo is nullptr\n");
		return 1;
	}
	if (hgr_detect_run(&h->detect, stBufInfo, detBox, count)) {
		printf("the detect model infer is failed %s %d \n", "Schdule_HandDetect", 172);
		ALGO_ERR(41, "the schedule hand detect failed\n");
		return -1;
	}
	hgr_tracks_update(h, *detBox, *count);
	return 0;
}

/* A gesture is reported when it was seen in more than one of the last pictures of the hand */
static void gesture_vote(const struct hgr_track *t, AlgoHgrResult_t *result)
{
	int ok = 0, l_sign = 0, yes = 0, stop = 0;
	int i;

	for (i = 0; i < t->views; i++) {
		ok += t->view[i].ok != 0;
		l_sign += t->view[i].l_sign != 0;
		yes += t->view[i].yes != 0;
		stop += t->view[i].stop != 0;
	}
	if (l_sign > 1)
		result->hg_L = 1;
	if (ok > 1)
		result->hg_ok = 1;
	if (stop > 1)
		result->hg_stop = 1;
	if (yes > 1)
		result->hg_yes = 1;
}

MI_S32 ALGO_HGR_HandPoseRecognition(MI_HGR_HANDLE handle, AlgoHgrInputInfo_t *stBufInfo, HgrBbox_t detBox,
				    HgrPoint_t **output, MI_S32 *count, AlgoHgrResult_t *hgrResult)
{
	struct hgr *h = handle;
	struct hgr_track *track;
	struct hgr_view view = {0};
	struct hgr_view *last;
	float overlap = -1.0f;

	if (!h || !stBufInfo) {
		ALGO_ERR(51, "the hand gesture recognition  handle is nullptr\n");
		return 1;
	}
	if (hgr_pose_run(&h->pose, stBufInfo, &detBox, output, count))
		return 3;
	hgr_gesture(*output, &detBox, &view);
	hgrResult->bbox = detBox;
	track = hgr_track_find(h, &detBox, NULL, 0, &overlap);
	if (track && overlap > 0.5f) {
		last = &track->view[track->views - 1];
		last->ok = view.ok;
		last->l_sign = view.l_sign;
		last->yes = view.yes;
		last->stop = view.stop;
		if (track->views > 2) {
			gesture_vote(track, hgrResult);
			return 0;
		}
	}
	hgrResult->hg_ok = 0;
	hgrResult->hg_L = 0;
	hgrResult->hg_yes = 0;
	hgrResult->hg_stop = 0;
	return 0;
}

MI_S32 ALGO_HGR_HandleDeinit(MI_HGR_HANDLE handle)
{
	struct hgr *h = handle;

	if (!h) {
		ALGO_ERR(70, "the hand gesture recognition  handle is nullptr\n");
		return 1;
	}
	MI_IPU_DestroyCHN(h->detect.chn);
	MI_IPU_DestroyCHN(h->pose.chn);
	MI_IPU_DestroyDevice();
	return 0;
}

MI_S32 ALGO_HGR_ReleaseHandle(MI_HGR_HANDLE handle)
{
	struct hgr *h = handle;

	if (!h) {
		ALGO_ERR(83, "the hand gesture recognition  handle is nullptr\n");
		return 1;
	}
	hgr_tracks_clear(h);
	free(h->pose.point);
	free(h->pose.model);
	free(h->detect.result.box);
	free(h->detect.model);
	free(h);
	return 0;
}
