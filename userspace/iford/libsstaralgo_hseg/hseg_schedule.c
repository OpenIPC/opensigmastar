#include <stdlib.h>
#include <string.h>

#include "hseg_internal.h"

#define WAIT_MS     100
#define QUEUE_FULL  2
#define MASK_SIZE   (HSEG_WIDTH * HSEG_HEIGHT)
#define ALIGN16(x)  (((x) + 15) & ~15)

struct waiter {
	struct CamOsListHead_t list;
	CamOsTsem_t sem;
};

static void queue_clear(struct hseg_queue *q)
{
	free(q->image);
	q->image = NULL;
	q->count = 0;
}

static void queue_push(struct hseg_queue *q, const MI_IVE_Image_t *image)
{
	q->image = realloc(q->image, (q->count + 1) * sizeof(*image));
	q->image[q->count++] = *image;
}

static void queue_pop(struct hseg_queue *q)
{
	memmove(q->image, q->image + 1, (q->count - 1) * sizeof(*q->image));
	q->count--;
}

static void image_free(MI_IVE_Image_t *image)
{
	MI_U32 size = image->u16Height * image->u16Width;

	MI_SYS_Munmap(image->apu8VirAddr[0], size);
	MI_SYS_MMA_Free(0, image->aphyPhyAddr[0]);
	if (image->eType == E_MI_IVE_IMAGE_TYPE_YUV420SP)
		size /= 2;
	else if (image->eType != E_MI_IVE_IMAGE_TYPE_YUV422_YUYV)
		return;
	MI_SYS_Munmap(image->apu8VirAddr[1], size);
	MI_SYS_MMA_Free(0, image->aphyPhyAddr[1]);
}

static void queue_free(struct hseg_queue *q)
{
	int i;

	for (i = 0; i < q->count; i++) {
		if (q->image[i].u16Width)
			image_free(&q->image[i]);
	}
	queue_clear(q);
}

int hseg_init(struct hseg *h, InitHsegParam_t *param)
{
	MI_IPU_DevAttr_t dev = {0};

	if (CamOsMutexInit(&h->lock)) {
		ALGO_ERR(21, "mutex init fail \n");
		return 5;
	}
	dev.u32MaxVariableBufSize = hseg_model_size(h, (char *)param->seg_model_path);
	dev.u32YUV420_W_Pitch_Alignment = 16;
	dev.u32YUV420_H_Pitch_Alignment = 2;
	dev.u32XRGB_W_Pitch_Alignment = 16;
	dev.u32VariableGroup = HSEG_GROUP;
	if (MI_IPU_CreateDevice(&dev, NULL, (char *)param->ipu_firware_bin, 0)) {
		ALGO_ERR(36, "create ipu device failed! \n");
		return -1;
	}
	if (hseg_model_load(h)) {
		ALGO_ERR(43, "seg load model fail \n");
		return 4;
	}
	if (MI_IVE_Create(h->ive)) {
		ALGO_ERR(49, "IVE handle create fail\n");
		return 3;
	}
	CamOsSpinInit(&h->waiters_lock);
	CAM_OS_INIT_LIST_HEAD(&h->waiters);
	queue_clear(&h->mask);
	queue_clear(&h->uv_mask);
	return 0;
}

static void mask_alloc(AlgoHsegInputInfo_t *mask, MI_U32 size)
{
	MI_SYS_MMA_Alloc(0, NULL, size, &mask->phy_tensor_addr[0]);
	MI_SYS_Mmap(mask->phy_tensor_addr[0], size, &mask->pt_tensor_data[0], 1);
}

static void image_set(MI_IVE_Image_t *image, const AlgoHsegInputInfo_t *info)
{
	memcpy(image->aphyPhyAddr, info->phy_tensor_addr, sizeof(image->aphyPhyAddr));
	memcpy(image->apu8VirAddr, info->pt_tensor_data, sizeof(image->apu8VirAddr));
	image->azu16Stride[0] = ALIGN16(info->width);
	image->u16Width = info->width;
	image->u16Height = info->height;
}

int hseg_mask_make(struct hseg *h, AlgoHsegInputInfo_t *in)
{
	AlgoHsegInputInfo_t mask = {0}, uv_mask = {0};
	MI_IVE_Image_t image = {0}, uv_image = {0};
	struct waiter *w;

	if (h->mask.count >= QUEUE_FULL) {
		ALGO_LOG("WARN", 149, "the queue is full,abandon this frame\n");
		CamOsMutexLock(&h->lock);
		queue_push(&h->mask, &image);
		queue_push(&h->uv_mask, &uv_image);
		CamOsMutexUnlock(&h->lock);
		return 0;
	}
	mask_alloc(&mask, MASK_SIZE);
	mask_alloc(&uv_mask, MASK_SIZE / 4);
	hseg_model_run(h, in, &mask, &uv_mask);
	image_set(&image, &mask);
	image_set(&uv_image, &uv_mask);
	CamOsMutexLock(&h->lock);
	queue_push(&h->mask, &image);
	queue_push(&h->uv_mask, &uv_image);
	CamOsSpinLockIrqSave(&h->waiters_lock);
	CAM_OS_LIST_FOR_EACH_ENTRY(w, &h->waiters, list)
		CamOsTsemUp(&w->sem);
	CamOsSpinUnlockIrqRestore(&h->waiters_lock);
	CamOsMutexUnlock(&h->lock);
	return 0;
}

static int mask_wait(struct hseg *h)
{
	unsigned int end = CamOsGetTimeInMs() + WAIT_MS;
	volatile int *count = &h->uv_mask.count;
	unsigned int left = WAIT_MS;
	struct waiter w;

	CAM_OS_INIT_LIST_HEAD(&w.list);
	CamOsTsemInit(&w.sem, 0);
	CamOsSpinLockIrqSave(&h->waiters_lock);
	CAM_OS_LIST_ADD_TAIL(&w.list, &h->waiters);
	CamOsSpinUnlockIrqRestore(&h->waiters_lock);
	while (*count <= 0) {
		if (CamOsTsemTimedDown(&w.sem, left) == CAM_OS_TIMEOUT || (left = end - (unsigned int)CamOsGetTimeInMs()) > WAIT_MS) {
			left = *count > 0;
			break;
		}
	}
	CamOsSpinLockIrqSave(&h->waiters_lock);
	CAM_OS_LIST_DEL(&w.list);
	CamOsTsemDeinit(&w.sem);
	CamOsSpinUnlockIrqRestore(&h->waiters_lock);
	return left;
}

static void source_set(MI_IVE_Image_t *image, const AlgoHsegInputInfo_t *info)
{
	image_set(image, info);
	image->eType = info->data_type == E_ALOG_YUV420SP ? E_MI_IVE_IMAGE_TYPE_YUV420SP : E_MI_IVE_IMAGE_TYPE_YUV422_YUYV;
	if (image->eType == E_MI_IVE_IMAGE_TYPE_YUV420SP)
		image->azu16Stride[1] = image->azu16Stride[0];
}

static void queues_pop(struct hseg *h)
{
	queue_pop(&h->uv_mask);
	queue_pop(&h->mask);
}

int hseg_blur(struct hseg *h, AlgoHsegInputInfo_t *src, AlgoHsegInputInfo_t *bg, AlgoHsegInputInfo_t *dst,
	      ALGO_HsegBgBlurCtrl_t *ctrl, MI_BOOL *result)
{
	MI_IVE_Image_t src_image = {0}, bg_image = {0}, dst_image = {0};
	MI_IVE_Image_t mask, uv_mask;
	MI_IVE_BgBlurCtrl_t blur = {0};
	int ret;

	if (!mask_wait(h)) {
		ALGO_LOG("WARN", 217, "the mask fifo is [empty] waited 100 ms\n");
		return -1;
	}
	mask = h->mask.image[0];
	uv_mask = h->uv_mask.image[0];
	if (!mask.u16Width) {
		CamOsMutexLock(&h->lock);
		queues_pop(h);
		CamOsMutexUnlock(&h->lock);
		*result = 0;
		return 0;
	}
	source_set(&src_image, src);
	source_set(&bg_image, bg);
	source_set(&dst_image, dst);
	blur.eBgBlurMode = (MI_IVE_BgBlurMode_e)ctrl->bgblur_mode;
	blur.u8MaskThr = ctrl->mask_thredhold;
	blur.u8BlurLv = ctrl->blur_level;
	blur.u8ScalingStage = ctrl->scaling_stage;
	blur.eBgBlurMaskOp = (MI_IVE_BgBlurMaskOp_e)ctrl->maskOp;
	ret = MI_IVE_BGBlur(h->ive, &mask, &uv_mask, &src_image, &bg_image, &dst_image, &blur);
	if (ret) {
		*result = 0;
		ALGO_ERR(309, "MI_IVE_BGBlur failed\n");
		return ret;
	}
	CamOsMutexLock(&h->lock);
	image_free(&h->mask.image[0]);
	image_free(&h->uv_mask.image[0]);
	queues_pop(h);
	CamOsMutexUnlock(&h->lock);
	*result = 1;
	return 0;
}

void hseg_deinit(struct hseg *h)
{
	MI_IPU_DevAttr_t dev = {0};

	CamOsMutexDestroy(&h->lock);
	CamOsSpinDeinit(&h->waiters_lock);
	queue_free(&h->uv_mask);
	queue_free(&h->mask);
	hseg_model_unload(h);
	MI_IVE_Destroy(h->ive);
	dev.u32VariableGroup = HSEG_GROUP;
	MI_IPU_DestroyDeviceExt(&dev);
}
