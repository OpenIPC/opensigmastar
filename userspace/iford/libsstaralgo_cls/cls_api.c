#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>

#include "mi_ipu.h"
#include "sstar_cls_api.h"
#include "algo_common.h"

#define CLS_VERSION "cls#a02561"
#define LOG_DEBUG   3

struct cls {
	MI_IPU_CHN chn;
	MI_IPU_SubNet_InputOutputDesc_t desc;
	char firmware[MAX_CLS_STRLEN];
	char model[MAX_CLS_STRLEN];
	float threshold;
};

static int log_level;
static int dump;
static const char *dump_ini;

MI_S32 ALGO_CLS_CreateHandle(void **handle)
{
	*handle = malloc(sizeof(struct cls));
	return 0;
}

MI_S32 ALGO_CLS_InitHandle(void *handle, InitInfo_t *initInfo)
{
	MI_IPU_OfflineModelStaticInfo_t info;
	MI_IPU_DevAttr_t dev = {0};
	MI_IPUChnAttr_t attr = {0};
	struct cls *cls = handle;
	int ret;

	printf("libsstar_cls.a release version: %s\n", CLS_VERSION);
	if (!initInfo) {
		ALGO_ERR(155, "param invaild.\n\n");
		return 5;
	}
	memset(cls->firmware, 0, sizeof(cls->firmware) + sizeof(cls->model) + sizeof(cls->threshold));
	snprintf(cls->firmware, sizeof(cls->firmware), "%s", initInfo->ipu_firmware_path[0] ? initInfo->ipu_firmware_path : ALGO_FIRMWARE);
	if (!initInfo->model[0]) {
		ALGO_ERR(179, "model path invalid.\n\n");
		return 7;
	}
	snprintf(cls->model, sizeof(cls->model), "%s", initInfo->model);
	cls->threshold = initInfo->threshold;

	log_level = algo_env_int("ALGO_DEBUG");
	dump = algo_env_int("ALGO_DUMP");
	setenv("ALGO_DUMP_INI_PATH", "0", 0);
	dump_ini = getenv("ALGO_DUMP_INI_PATH");

	cls->chn = 0;
	memset(&cls->desc, 0, sizeof(cls->desc));
	ret = MI_IPU_GetOfflineModeStaticInfo(NULL, cls->model, &info);
	if (ret) {
		ALGO_ERR(212, "get model variable buffer size failed, ret:%d\n\n", ret);
		return 4;
	}
	dev.u32MaxVariableBufSize = info.u32VariableBufferSize;
	dev.u32YUV420_W_Pitch_Alignment = 16;
	dev.u32YUV420_H_Pitch_Alignment = 2;
	dev.u32XRGB_W_Pitch_Alignment = 16;
	ret = MI_IPU_CreateDevice(&dev, NULL, NULL, 0);
	if (ret) {
		ALGO_ERR(221, "create ipu device failed, ret:%d\n\n", ret);
		return 3;
	}
	attr.u32OutputBufDepth = 1;
	attr.u32InputBufDepth = 1;
	ret = MI_IPU_CreateCHN(&cls->chn, &attr, NULL, cls->model);
	if (ret) {
		MI_IPU_DestroyDevice();
		ALGO_ERR(236, "create Classify ipu channel failed, ret:%d\n\n", ret);
		return 3;
	}
	ret = MI_IPU_GetInOutTensorDesc(cls->chn, &cls->desc);
	if (ret) {
		MI_IPU_DestroyCHN(cls->chn);
		MI_IPU_DestroyDevice();
		ALGO_ERR(246, "get tensor desc failed, ret:%d\n\n", ret);
		return 4;
	}
	return 0;
}

MI_S32 ALGO_CLS_GetInputAttr(void *handle, InputAttr_t *inputInfo)
{
	const MI_IPU_TensorDesc_t *in = &((struct cls *)handle)->desc.astMI_InputTensorDescs[0];

	inputInfo->format = in->eElmFormat;
	inputInfo->width = in->u32TensorShape[2];
	inputInfo->height = in->u32TensorShape[1];
	return 0;
}

MI_S32 ALGO_CLS_SetThreshold(void *handle, MI_FLOAT threshold)
{
	if (threshold < 0.0f)
		return -1;
	((struct cls *)handle)->threshold = threshold;
	return 0;
}

MI_S32 ALGO_CLS_Run(void *handle, const ALGO_Input_t *algoBufInfo, OutputInfo_t results[NUM_OUTPUS], MI_S32 *outputCount)
{
	MI_IPU_TensorVector_t in = {0}, out;
	struct timeval start, end;
	struct cls *cls = handle;
	const MI_IPU_TensorDesc_t *desc = &cls->desc.astMI_OutputTensorDescs[0];
	float scale = desc->fScalar;
	float best = 0.0f;
	char dir[256];
	const MI_S16 *data;
	int classes, boxes;
	int count = 0;
	int ret;
	int i, j;

	in.u32TensorCount = cls->desc.u32InputTensorCount;
	ret = MI_IPU_GetOutputTensors(cls->chn, &out);
	if (ret) {
		ALGO_ERR(299, "get Classify output tensor failed, ret:%d\n\n", ret);
		return 3;
	}
	in.astArrayTensors[0].ptTensorData[0] = algoBufInfo->p_vir_addr;
	in.astArrayTensors[0].phyTensorAddr[0] = algoBufInfo->phy_addr;
	gettimeofday(&start, NULL);
	if (MI_IPU_Invoke(cls->chn, &in, &out)) {
		MI_IPU_PutOutputTensors(cls->chn, &out);
		MI_IPU_PutInputTensors(cls->chn, &in);
		MI_IPU_DestroyCHN(cls->chn);
		MI_IPU_DestroyDevice();
		return 3;
	}
	ret = MI_IPU_PutOutputTensors(cls->chn, &out);
	if (ret)
		ALGO_ERR(323, "Classify input buffer put failed, ret:%d\n\n", ret);

	data = out.astArrayTensors[0].ptTensorData[0];
	classes = desc->u32TensorShape[1];
	boxes = desc->u32TensorShape[2];
	for (i = 0; i < classes; i++, data += boxes) {
		int hit = 0;

		if (log_level >= LOG_DEBUG)
			ALGO_LOG("DEBUG", 339, "the output data : [%d, %d, %d, %d] \n\n", data[0], data[1], data[2], data[3]);
		for (j = 0; j < boxes; j++) {
			float limit = log((double)cls->threshold / (1.0 - (double)cls->threshold));
			float value = data[j] * scale;
			float score;

			if (value < limit)
				continue;
			score = algo_fast_sigmoid(value);
			if (cls->threshold <= score) {
				best = score;
				hit = 1;
			}
		}
		if (!hit)
			continue;
		if (count < NUM_OUTPUS) {
			results[count].class_id = i;
			results[count].score = best;
			results[count].pts = algoBufInfo->pts;
			count++;
		}
	}
	*outputCount = count;
	gettimeofday(&end, NULL);
	if (log_level >= LOG_DEBUG)
		ALGO_LOG("DEBUG", 383, "time Classify : %d ms --> inference\n\n",
			 (int)(end.tv_sec - start.tv_sec) * 1000 + (int)(end.tv_usec - start.tv_usec) / 1000);
	if (dump && !algo_ini_get("SET_ENV", "SS_ALGO_I", dump_ini, dir, sizeof(dir)))
		algo_buffer_save(algoBufInfo->p_vir_addr, algoBufInfo->buf_size, dir, "algo");
	return 0;
}

MI_S32 ALGO_CLS_DeInitHandle(void *handle)
{
	MI_IPU_DestroyCHN(((struct cls *)handle)->chn);
	MI_IPU_DestroyDevice();
	return 0;
}

MI_S32 ALGO_CLS_ReleaseHandle(void *handle)
{
	free(handle);
	return 0;
}
