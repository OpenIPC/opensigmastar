#ifndef HSEG_INTERNAL_H
#define HSEG_INTERNAL_H

#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_common.h"
#include "mi_ipu.h"
#include "mi_ive.h"
#include "mi_sys.h"
#include "algo_hseg_api.h"
#include "algo_common.h"

#define HSEG_WIDTH     640
#define HSEG_HEIGHT    360
#define HSEG_COEFS     8
#define HSEG_OUTPUTS   4
/* Variable group of the IPU device that this library creates and destroys */
#define HSEG_GROUP     0x56474e01

struct hseg_queue {
	MI_IVE_Image_t *image;
	int count;
};

struct hseg {
	MI_IPU_OfflineModelStaticInfo_t info;
	MI_IPU_CHN chn;
	MI_IPU_SubNet_InputOutputDesc_t desc;
	AlgoHsegInputInfo_t state;
	MI_S32 state_size;
	AlgoHsegInputInfo_t out[HSEG_OUTPUTS];
	MI_S32 out_size[HSEG_OUTPUTS];
	float threshold;
	char *model;
	size_t model_size;
	MI_IVE_HANDLE ive;
	struct hseg_queue mask;
	struct hseg_queue uv_mask;
	CamOsMutex_t lock;
	struct CamOsListHead_t waiters;
	CamOsSpinlock_t waiters_lock;
};

#pragma GCC visibility push(hidden)

MI_S32 hseg_model_size(struct hseg *h, const char *path);
int hseg_model_load(struct hseg *h);
int hseg_model_run(struct hseg *h, AlgoHsegInputInfo_t *in, AlgoHsegInputInfo_t *mask, AlgoHsegInputInfo_t *uv_mask);
void hseg_model_unload(struct hseg *h);

int hseg_init(struct hseg *h, InitHsegParam_t *param);
int hseg_mask_make(struct hseg *h, AlgoHsegInputInfo_t *in);
int hseg_blur(struct hseg *h, AlgoHsegInputInfo_t *src, AlgoHsegInputInfo_t *bg, AlgoHsegInputInfo_t *dst,
	      ALGO_HsegBgBlurCtrl_t *ctrl, MI_BOOL *result);
void hseg_deinit(struct hseg *h);

#pragma GCC visibility pop

#endif
