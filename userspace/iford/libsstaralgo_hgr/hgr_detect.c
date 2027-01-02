#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "hgr_internal.h"

#define NMS_THRESHOLD  0.5f
#define BOX_MIN        10

static const struct algo_yolo_layer layers[ALGO_YOLO_LAYERS] = {
	{.stride = 8, .anchor = {{10, 10}, {16, 16}, {32, 32}}},
	{.stride = 16, .anchor = {{48, 48}, {64, 64}, {96, 96}}},
	{.stride = 32, .anchor = {{128, 128}, {196, 196}, {256, 256}}},
};

int hgr_detect_size(struct hgr_detect *d, const char *path, MI_U32 *size)
{
	if (hgr_model_size(&d->model, path, size)) {
		ALGO_ERR(235, "facePersionDetect  model variable buffer size failed!\n");
		return -1;
	}
	return 0;
}

int hgr_detect_open(struct hgr_detect *d)
{
	MI_IPUChnAttr_t attr = {.u32InputBufDepth = 0, .u32OutputBufDepth = 1};

	if (MI_IPU_CreateCHN(&d->chn, &attr, NULL, d->model)) {
		ALGO_ERR(251, "facePersionDetect CreateCHN failed\n");
		return -1;
	}
	MI_IPU_GetInOutTensorDesc(d->chn, &d->desc);
	algo_yolo_layers(d->layer, layers, &d->desc);
	return 0;
}

static int min(int a, int b)
{
	return a < b ? a : b;
}

/* A square around the hand, a quarter larger than the box, inside the picture */
static int box_convert(const HgrCropInfo_t *crop, const struct algo_box *b, int width, int height, HgrBbox_t *out)
{
	int w = (b->x1 - b->x0) * (float)crop->width / (float)width;
	int h = (b->y1 - b->y0) * (float)crop->height / (float)height;
	int cx, cy, side;
	float size;

	if (w <= BOX_MIN || h <= BOX_MIN)
		return 0;
	size = (w < h ? h : w) * 1.25;
	cx = (int)(b->x0 * (float)crop->width / (float)width + (float)crop->x) + (w >> 1);
	cy = (int)(b->y0 * (float)crop->height / (float)height + (float)crop->y) + (h >> 1);
	out->x = (double)((float)cx - size * 0.5f) + 0.5;
	out->y = (double)(float)cy - (double)size * 0.5 + 0.5;
	side = (double)size + 0.5;
	if (out->x < 0)
		out->x = 0;
	if (out->y < 0)
		out->y = 0;
	out->width = min(crop->width - out->x, side);
	out->height = min(crop->height - out->y, side);
	out->score = b->score;
	out->label = b->label;
	return 1;
}

int hgr_detect_run(struct hgr_detect *d, AlgoHgrInputInfo_t *in, HgrBbox_t **box, MI_S32 *count)
{
	int height = d->desc.astMI_InputTensorDescs[0].u32TensorShape[1];
	int width = d->desc.astMI_InputTensorDescs[0].u32TensorShape[2];
	MI_IPU_TensorVector_t invec = {0}, outvec;
	struct algo_boxes found = {0};
	int ret;
	int i;

	invec.u32TensorCount = d->desc.u32InputTensorCount;
	ret = MI_IPU_GetOutputTensors(d->chn, &outvec);
	if (ret) {
		ALGO_ERR(279, "get HandDetectModel output tensor failed,ret:%d\n", ret);
		return 3;
	}
	invec.astArrayTensors[0].ptTensorData[0] = in->pt_tensor_data;
	invec.astArrayTensors[0].phyTensorAddr[0] = in->phy_tensor_addr;
	ret = MI_IPU_Invoke(d->chn, &invec, &outvec);
	if (ret) {
		ALGO_ERR(290, "HandDetectModel Invoke error, ret[0x%x]\n", ret);
		MI_IPU_PutOutputTensors(d->chn, &outvec);
		MI_IPU_PutInputTensors(d->chn, &invec);
		MI_IPU_DestroyCHN(d->chn);
		return -1;
	}
	if (d->threshold != 1.0f) {
		algo_yolo_find(&found, &d->desc, &outvec, d->layer, d->threshold,
			       log((double)d->threshold / (1.0 - (double)d->threshold)));
		algo_boxes_nms(&found, NMS_THRESHOLD);
	}
	free(d->result.box);
	d->result.box = found.count ? malloc(found.count * sizeof(*d->result.box)) : NULL;
	d->result.count = 0;
	for (i = 0; i < found.count; i++)
		d->result.count += box_convert(&d->crop, &found.box[i], width, height, &d->result.box[d->result.count]);
	free(found.box);
	*box = d->result.count ? d->result.box : NULL;
	*count = d->result.count;
	if (MI_IPU_PutOutputTensors(d->chn, &outvec))
		ALGO_ERR(356, "Traffic input buffer put failed\n");
	return 0;
}
