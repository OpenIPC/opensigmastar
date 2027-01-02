#include <stdlib.h>

#include "hseg_internal.h"

#define HSEG_VERSION "seg20230629_v101hseg#a02561"

MI_S32 ALGO_HSEG_CreateHandle(MI_HSEG_HANDLE *handle)
{
	printf("the g_hseg_version is %s \n", HSEG_VERSION);
	*handle = calloc(1, sizeof(struct hseg));
	return 0;
}

MI_S32 ALGO_HSEG_Init(MI_HSEG_HANDLE handle, InitHsegParam_t initParam)
{
	if (!handle) {
		ALGO_ERR(21, "the handle not create\n");
		return 1;
	}
	if (hseg_init(handle, &initParam)) {
		ALGO_ERR(30, "the schedule init failed\n");
		return 5;
	}
	return 0;
}

MI_S32 ALGO_HSEG_DeInit(MI_HSEG_HANDLE handle)
{
	if (!handle) {
		ALGO_ERR(42, "the handle not create\n");
		return 1;
	}
	hseg_deinit(handle);
	return 0;
}

MI_S32 ALGO_HSEG_SendInput(MI_HSEG_HANDLE handle, AlgoHsegInputInfo_t *stModelBufInfo)
{
	if (!handle) {
		ALGO_ERR(61, "the handle not create\n");
		return 1;
	}
	if (!stModelBufInfo->pt_tensor_data[0]) {
		ALGO_ERR(66, "the stModelBufInfo is nullptr\n");
		return 7;
	}
	return hseg_mask_make(handle, stModelBufInfo);
}

MI_S32 ALGO_HSEG_SegmentAndBlurBackgroud(MI_HSEG_HANDLE handle, AlgoHsegInputInfo_t *stSrcOri, AlgoHsegInputInfo_t *stSrcRepBg,
					 AlgoHsegInputInfo_t *stDst, ALGO_HsegBgBlurCtrl_t ctrl, MI_BOOL *s32ResultFlag)
{
	int ret;

	if (!handle) {
		ALGO_ERR(88, "the handle not create\n");
		return 1;
	}
	if (!stSrcOri->pt_tensor_data[0] || !stSrcOri->pt_tensor_data[1]) {
		ALGO_ERR(93, "the stSrcOri is nullptr\n");
		return 7;
	}
	if (!stSrcRepBg->pt_tensor_data[0] || !stSrcRepBg->pt_tensor_data[1]) {
		ALGO_ERR(98, "the stSrcRepBg is nullptr\n");
		return 7;
	}
	if (!stDst->pt_tensor_data[0] || !stDst->pt_tensor_data[1]) {
		ALGO_ERR(103, "the stDst is nullptr\n");
		return 7;
	}
	ret = hseg_blur(handle, stSrcOri, stSrcRepBg, stDst, &ctrl, s32ResultFlag);
	if (ret && ret != -1)
		ALGO_ERR(113, "the schedule segAndBlurBackGround failed\n");
	return ret;
}

MI_S32 ALGO_HSEG_ReleaseHandle(MI_HSEG_HANDLE handle)
{
	struct hseg *h = handle;

	if (h) {
		free(h->uv_mask.image);
		free(h->mask.image);
		free(h->model);
		free(h);
	}
	return 0;
}
