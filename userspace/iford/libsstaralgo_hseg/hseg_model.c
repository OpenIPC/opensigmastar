#include <stdlib.h>
#include <string.h>

#include "hseg_internal.h"

#define SCORE_THRESHOLD 0.3f
#define NMS_THRESHOLD   0.45f
#define MASK_SIZE       (HSEG_WIDTH * HSEG_HEIGHT)
#define UV_MASK_SIZE    (MASK_SIZE / 4)

struct hseg_box {
	int x;
	int y;
	int w;
	int h;
	float score;
	float coef[HSEG_COEFS];
};

/* The path is not terminated when a shorter one follows a longer one in the same buffer */
static void model_path_set(struct hseg *h, const char *path)
{
	size_t len = strlen(path);

	if (h->model_size / 2 < len * 3 / 2) {
		free(h->model);
		h->model_size = len * 2;
		h->model = calloc(1, h->model_size);
	}
	if (len)
		memcpy(h->model, path, len);
}

MI_S32 hseg_model_size(struct hseg *h, const char *path)
{
	model_path_set(h, path);
	if (MI_IPU_GetOfflineModeStaticInfo(NULL, h->model, &h->info)) {
		ALGO_ERR(205, "get Detect_model variable buffer size failed!modelpath:%s\n", h->model);
		return -1;
	}
	return h->info.u32VariableBufferSize;
}

static void buffer_alloc(AlgoHsegInputInfo_t *buf, MI_S32 size)
{
	MI_SYS_MMA_Alloc(0, NULL, size, &buf->phy_tensor_addr[0]);
	MI_SYS_Mmap(buf->phy_tensor_addr[0], size, &buf->pt_tensor_data[0], 1);
	memset(buf->pt_tensor_data[0], 0, size);
	MI_SYS_FlushInvCache(buf->pt_tensor_data[0], size);
}

int hseg_model_load(struct hseg *h)
{
	MI_IPUChnAttr_t attr = {0};
	const MI_U32 *shape;
	int ret;
	int i;

	if (MI_IPU_CreateCHN(&h->chn, &attr, NULL, h->model)) {
		ALGO_ERR(224, "create ipu channel failed! \n");
		MI_IPU_DestroyDevice();
		return 4;
	}
	ret = MI_IPU_GetInOutTensorDesc(h->chn, &h->desc);
	if (ret) {
		printf("fail to get network description %d", ret);
		MI_IPU_DestroyCHN(h->chn);
		MI_IPU_DestroyDevice();
		return 4;
	}
	if (h->desc.u32OutputTensorCount != HSEG_OUTPUTS) {
		shape = h->desc.astMI_InputTensorDescs[1].u32TensorShape;
		h->state_size = shape[1] * shape[2] * shape[3] * sizeof(float);
		buffer_alloc(&h->state, h->state_size);
		return 0;
	}
	h->threshold = SCORE_THRESHOLD;
	for (i = 0; i < HSEG_OUTPUTS; i++) {
		shape = h->desc.astMI_OutputTensorDescs[i].u32TensorShape;
		if (i == HSEG_OUTPUTS - 1)
			shape++;
		h->out_size[i] = shape[0] * shape[1] * shape[2] * sizeof(float);
		buffer_alloc(&h->out[i], h->out_size[i]);
	}
	return 0;
}

static void buffer_free(AlgoHsegInputInfo_t *buf, MI_S32 size)
{
	MI_SYS_Munmap(buf->pt_tensor_data[0], size);
	MI_SYS_MMA_Free(0, buf->phy_tensor_addr[0]);
}

void hseg_model_unload(struct hseg *h)
{
	int i;

	if (h->desc.u32OutputTensorCount == HSEG_OUTPUTS) {
		for (i = 0; i < HSEG_OUTPUTS; i++)
			buffer_free(&h->out[i], h->out_size[i]);
	} else {
		buffer_free(&h->state, h->state_size);
	}
	MI_IPU_DestroyCHN(h->chn);
}

static int limit(int v, int max)
{
	if (v < 0)
		v = 0;
	return v < max ? v : max;
}

static int boxes_get(struct hseg *h, const float *pos, const float *score, const float *coef, struct hseg_box *box)
{
	const MI_U32 *shape = h->desc.astMI_OutputTensorDescs[0].u32TensorShape;
	int num = shape[1];
	int step = shape[2];
	int count = 0;
	int i;

	for (i = 0; i < num; i++, pos += step) {
		struct hseg_box *b = &box[count];

		if (!(score[i] > h->threshold))
			continue;
		b->x = limit(pos[0] * (float)HSEG_WIDTH, 0x7fffffff);
		b->y = limit(pos[1] * (float)HSEG_HEIGHT, 0x7fffffff);
		b->w = limit(pos[2] * (float)HSEG_WIDTH - b->x, HSEG_WIDTH - b->x);
		b->h = limit(pos[3] * (float)HSEG_HEIGHT - b->y, HSEG_HEIGHT - b->y);
		b->score = score[i];
		memcpy(b->coef, &coef[i * HSEG_COEFS], sizeof(b->coef));
		count++;
	}
	return count;
}

/* Half of the passes a full sort needs: the first half ends up in order */
static void boxes_sort(struct hseg_box *box, int count)
{
	struct hseg_box tmp;
	int i, j;

	for (i = 0; i < count / 2; i++) {
		for (j = count - 1; j > 0; j--) {
			if (box[j].score > box[j - 1].score) {
				tmp = box[j];
				box[j] = box[j - 1];
				box[j - 1] = tmp;
			}
		}
	}
}

static float box_area(const struct hseg_box *b)
{
	return (b->w + 1) * (b->h + 1);
}

static float box_overlap(const struct hseg_box *a, const struct hseg_box *b)
{
	int x0 = a->x > b->x ? a->x : b->x;
	int y0 = a->y > b->y ? a->y : b->y;
	int x1 = a->x + a->w < b->x + b->w ? a->x + a->w : b->x + b->w;
	int y1 = a->y + a->h < b->y + b->h ? a->y + a->h : b->y + b->h;
	float w = (float)x1 - (float)x0 + 1.0f;
	float h = (float)y1 - (float)y0 + 1.0f;
	float inter;

	w = w <= 0.0f ? 0.0f : w;
	h = h <= 0.0f ? 0.0f : h;
	inter = h * w;
	return inter / (box_area(a) + box_area(b) - inter);
}

/* Of the boxes left by the overlap test, the one nearest to the centre */
static const struct hseg_box *box_select(struct hseg_box *box, int count)
{
	const struct hseg_box *best = NULL;
	float best_dist = 10000.0f;
	int *keep = malloc(count * sizeof(*keep));
	int kept = 0;
	int i, j;

	boxes_sort(box, count);
	for (i = 0; i < count; i++) {
		int ok = 1;

		for (j = 0; j < kept; j++) {
			if (NMS_THRESHOLD <= box_overlap(&box[i], &box[keep[j]]))
				ok = 0;
		}
		if (ok)
			keep[kept++] = i;
	}
	for (i = 0; i < kept; i++) {
		const struct hseg_box *b = &box[keep[i]];
		float dist = abs(b->x + b->w / 2 - HSEG_WIDTH / 2) + abs(b->y + b->h / 2 - HSEG_HEIGHT / 2);

		if (best_dist > dist) {
			best_dist = dist;
			best = b;
		}
	}
	free(keep);
	return best;
}

static unsigned char mask_level(float x)
{
	union {
		unsigned int u;
		float f;
	} e;

	e.u = (long long)((-x * 1.4426950409 + 126.93490600585938) * 8388608.0);
	return (int)(1.0f / (e.f + 1.0f) * 255.0f);
}

/* The mask planes are stored by columns */
static void mask_draw(const struct hseg_box *b, const float *plane, unsigned char *mask)
{
	int x, y, k;

	for (x = b->x; x < b->x + b->w; x++) {
		for (y = b->y; y < b->y + b->h; y++) {
			const float *p = plane + x * HSEG_COEFS * HSEG_HEIGHT + y;
			float sum = 0.0f;

			for (k = 0; k < HSEG_COEFS; k++)
				sum += b->coef[k] * p[k * HSEG_HEIGHT];
			mask[y * HSEG_WIDTH + x] = mask_level(sum);
		}
	}
}

static void mask_halve(const unsigned char *src, unsigned char *dst)
{
	int x, y;

	for (y = 0; y < HSEG_HEIGHT; y += 2, src += 2 * HSEG_WIDTH) {
		for (x = 0; x < HSEG_WIDTH; x += 2)
			*dst++ = (src[x] + src[x + 1] + src[x + HSEG_WIDTH] + src[x + HSEG_WIDTH + 1] + 2) >> 2;
	}
}

static void mask_size_set(AlgoHsegInputInfo_t *mask, MI_U32 width, MI_U32 height)
{
	mask->width = width;
	mask->height = height;
}

static void tensor_set(MI_IPU_TensorVector_t *v, int i, const AlgoHsegInputInfo_t *buf)
{
	v->astArrayTensors[i].ptTensorData[0] = buf->pt_tensor_data[0];
	v->astArrayTensors[i].phyTensorAddr[0] = buf->phy_tensor_addr[0];
}

int hseg_model_run(struct hseg *h, AlgoHsegInputInfo_t *in, AlgoHsegInputInfo_t *mask, AlgoHsegInputInfo_t *uv_mask)
{
	const MI_IPU_TensorDesc_t *desc = h->desc.astMI_OutputTensorDescs;
	MI_IPU_TensorVector_t invec = {0}, outvec = {0};
	const struct hseg_box *best = NULL;
	struct hseg_box *box;
	int count;
	int ret;
	int i;

	invec.u32TensorCount = h->desc.u32InputTensorCount;
	outvec.u32TensorCount = h->desc.u32OutputTensorCount;
	tensor_set(&invec, 0, in);
	if (invec.u32TensorCount > 1)
		tensor_set(&invec, 1, &h->state);
	if (outvec.u32TensorCount == HSEG_OUTPUTS) {
		for (i = 0; i < HSEG_OUTPUTS; i++)
			tensor_set(&outvec, i, &h->out[i]);
	} else {
		mask_size_set(mask, desc[0].u32TensorShape[2], desc[0].u32TensorShape[1]);
		tensor_set(&outvec, 0, mask);
		mask_size_set(uv_mask, desc[1].u32TensorShape[2], desc[1].u32TensorShape[1]);
		tensor_set(&outvec, 1, uv_mask);
		if (outvec.u32TensorCount == 3)
			tensor_set(&outvec, 2, &h->state);
	}
	ret = MI_IPU_Invoke(h->chn, &invec, &outvec);
	if (ret) {
		printf("MI_IPU_Invoke error, ret[0x%x]\n", ret);
		MI_IPU_DestroyCHN(h->chn);
		MI_IPU_DestroyDevice();
		return ret;
	}
	if (outvec.u32TensorCount != HSEG_OUTPUTS)
		return 0;

	box = malloc((desc[0].u32TensorShape[1] + 1) * sizeof(*box));
	count = boxes_get(h, h->out[0].pt_tensor_data[0], h->out[1].pt_tensor_data[0], h->out[2].pt_tensor_data[0], box);
	if (count)
		best = box_select(box, count);
	mask_size_set(mask, HSEG_WIDTH, HSEG_HEIGHT);
	mask_size_set(uv_mask, HSEG_WIDTH / 2, HSEG_HEIGHT / 2);
	memset(mask->pt_tensor_data[0], 0, MASK_SIZE);
	if (best) {
		mask_draw(best, h->out[3].pt_tensor_data[0], mask->pt_tensor_data[0]);
		MI_SYS_FlushInvCache(mask->pt_tensor_data[0], MASK_SIZE);
		mask_halve(mask->pt_tensor_data[0], uv_mask->pt_tensor_data[0]);
	} else {
		MI_SYS_FlushInvCache(mask->pt_tensor_data[0], MASK_SIZE);
		memset(uv_mask->pt_tensor_data[0], 0, UV_MASK_SIZE);
	}
	MI_SYS_FlushInvCache(uv_mask->pt_tensor_data[0], UV_MASK_SIZE);
	free(box);
	return 0;
}
