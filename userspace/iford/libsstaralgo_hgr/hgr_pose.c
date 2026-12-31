#include <stdlib.h>
#include <string.h>

#include "hgr_internal.h"

int hgr_model_size(char **model, const char *path, MI_U32 *size)
{
	MI_IPU_OfflineModelStaticInfo_t info;

	free(*model);
	*model = strdup(path);
	if (MI_IPU_GetOfflineModeStaticInfo(NULL, *model, &info))
		return -1;
	*size = info.u32VariableBufferSize;
	return 0;
}

int hgr_pose_size(struct hgr_pose *p, const char *path, MI_U32 *size)
{
	if (hgr_model_size(&p->model, path, size)) {
		ALGO_ERR(376, "HumanPose  model variable buffer size failed!\n");
		return 4;
	}
	return 0;
}

int hgr_pose_open(struct hgr_pose *p)
{
	MI_IPUChnAttr_t attr = {.u32InputBufDepth = 0, .u32OutputBufDepth = 1};

	if (MI_IPU_CreateCHN(&p->chn, &attr, NULL, p->model)) {
		ALGO_ERR(392, "CHandPoseEstimate CreateCHN failed\n");
		return 4;
	}
	MI_IPU_GetInOutTensorDesc(p->chn, &p->desc);
	return 0;
}

/* The point is where its heat map is highest, moved one step towards the higher neighbours */
static HgrPoint_t point_get(const float *map, int width, int height, int step)
{
	HgrPoint_t p = {0.0f, 0.0f};
	float best = 0.0f;
	int x, y;

	for (y = 0; y < height; y++) {
		for (x = 0; x < width; x++) {
			float v = map[(y * width + x) * step];

			if (best < v) {
				best = v;
				p.x = x;
				p.y = y;
			}
		}
	}
	x = p.x;
	y = p.y;
	if (x > 1 && x < width - 1 && y > 1 && y < height - 1) {
		const float *v = &map[(y * width + x) * step];

		p.x += v[step] - v[-step] > 0.0f ? 1.0f : 0.0f;
		p.y += v[width * step] - v[-width * step] > 0.0f ? 1.0f : 0.0f;
	}
	return p;
}

static void points_decode(struct hgr_pose *p, const float *map, const HgrBbox_t *box)
{
	const MI_U32 *shape = p->desc.astMI_OutputTensorDescs[0].u32TensorShape;
	int height = shape[1];
	int width = shape[2];
	int i;

	p->point = malloc(HGR_POINTS * sizeof(*p->point));
	for (i = 0; i < HGR_POINTS; i++) {
		HgrPoint_t at = point_get(map + i, width, height, shape[3]);

		p->point[i].x = (float)box->width * at.x / (float)width + (float)box->x;
		p->point[i].y = (float)box->height * at.y / (float)height + (float)box->y;
	}
	p->points = HGR_POINTS;
}

int hgr_pose_run(struct hgr_pose *p, const AlgoHgrInputInfo_t *in, const HgrBbox_t *box, HgrPoint_t **point,
		 MI_S32 *count)
{
	MI_IPU_TensorVector_t invec = {0}, outvec;
	int ret;

	invec.u32TensorCount = p->desc.u32InputTensorCount;
	ret = MI_IPU_GetOutputTensors(p->chn, &outvec);
	if (ret) {
		ALGO_ERR(466, "get CHandPoseEstimate output tensor failed,ret:%x\n", ret);
		return -1;
	}
	invec.astArrayTensors[0].ptTensorData[0] = in->pt_tensor_data;
	invec.astArrayTensors[0].phyTensorAddr[0] = in->phy_tensor_addr;
	ret = MI_IPU_Invoke(p->chn, &invec, &outvec);
	if (ret) {
		ALGO_ERR(476, "CFaceDetect Invoke error, ret[0x%x]\n", ret);
		MI_IPU_PutOutputTensors(p->chn, &outvec);
		MI_IPU_PutInputTensors(p->chn, &invec);
		MI_IPU_DestroyCHN(p->chn);
		return -1;
	}
	free(p->point);
	points_decode(p, outvec.astArrayTensors[0].ptTensorData[0], box);
	*point = p->point;
	*count = p->points;
	if (MI_IPU_PutOutputTensors(p->chn, &outvec))
		ALGO_ERR(507, "CHandPoseEstimate input buffer put failed\n");
	return 0;
}
