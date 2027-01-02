#include <stdlib.h>
#include <string.h>

#include "mi_ipu.h"
#include "mi_sys.h"
#include "sed_internal.h"

struct sed_model {
	MI_IPU_CHN chn;
	MI_IPU_SubNet_InputOutputDesc_t desc;
	MI_IPU_TensorVector_t in;
	MI_IPU_TensorVector_t out;
};

static int model_init(struct sed_model *m, const char *path)
{
	MI_IPUChnAttr_t attr = { .u32OutputBufDepth = 1, .u32InputBufDepth = 1 };
	int ret;

	ret = MI_IPU_CreateCHN(&m->chn, &attr, NULL, (char *)path);
	if (ret) {
		SED_ERR(92, "MI_IPU_CreateCHN faild, error code: %d\n", ret);
		return 3;
	}
	SED_DBG(96, " Create u32ChannelID %d\n", m->chn);
	ret = MI_IPU_GetInputTensors(m->chn, &m->in);
	if (ret) {
		SED_ERR(99, "MI_IPU_GetInputTensors faild, error code: %d\n", ret);
		return 3;
	}
	ret = MI_IPU_GetOutputTensors(m->chn, &m->out);
	if (ret) {
		SED_ERR(105, "MI_IPU_GetOutputTensors faild, error code: %d\n", ret);
		return 3;
	}
	ret = MI_IPU_GetInOutTensorDesc(m->chn, &m->desc);
	if (ret) {
		SED_ERR(111, "MI_IPU_GetOutputTensors faild, error code: %d\n", ret);
		return 3;
	}
	return 0;
}

/* An error leaves the device and the channel as they are */
void *sed_ipu_init(const char *path, int max_size, int has_device)
{
	MI_IPU_OfflineModelStaticInfo_t info;
	MI_IPU_DevAttr_t attr = { .u32YUV420_W_Pitch_Alignment = 16, .u32YUV420_H_Pitch_Alignment = 2,
				  .u32XRGB_W_Pitch_Alignment = 16 };
	struct sed_model *m;
	int ret;

	MI_SYS_Init(0);
	SED_DBG(129, "Get model info\n");
	ret = MI_IPU_GetOfflineModeStaticInfo(NULL, (char *)path, &info);
	if (ret) {
		SED_ERR(134, "MI_IPU_GetOfflineModeStaticInfo faild, error :%d\n", ret);
		return NULL;
	}
	if (info.u32VariableBufferSize < (uint32_t)max_size) {
		attr.u32MaxVariableBufSize = max_size;
		SED_DBG(141, "Create device with customer variable buffer size: %d\n", max_size);
	} else {
		attr.u32MaxVariableBufSize = info.u32VariableBufferSize;
		SED_DBG(145, "Create device with default variable buffer size: %d\n", info.u32VariableBufferSize);
	}
	if (!has_device) {
		ret = MI_IPU_CreateDevice(&attr, NULL, NULL, 0);
		if (ret) {
			SED_ERR(158, "MI_IPU_CreateDevice faild, error code: %d\n", ret);
			return NULL;
		}
	} else {
		SED_WARN(163, "IPU device has not been created in SED\n");
	}

	SED_DBG(166, "Init SED IPU model\n");
	m = calloc(1, sizeof(*m));
	if (!m)
		return NULL;
	if (model_init(m, path)) {
		SED_ERR(171, "model init faild\n");
		free(m);
		return NULL;
	}
	return m;
}

void sed_ipu_run(void *model, uint32_t index, const void *data, int size, float **out, uint32_t *count)
{
	struct sed_model *m = model;
	int ret;

	if (index >= m->desc.u32InputTensorCount) {
		SED_ERR(50, "set_input faild\n");
	} else if (m->desc.astMI_InputTensorDescs[index].s32AlignedBufSize < size) {
		SED_ERR(54, "set_input faild\n");
	} else {
		memcpy(m->in.astArrayTensors[index].ptTensorData[0], data, size);
		MI_SYS_FlushInvCache(m->in.astArrayTensors[index].ptTensorData[0], size);
	}
	ret = MI_IPU_Invoke(m->chn, &m->in, &m->out);
	if (ret)
		SED_ERR(42, "MI_IPU_Invoke faild %d\n", ret);
	if (index >= m->desc.u32OutputTensorCount) {
		SED_ERR(64, "set_input faild\n");
		return;
	}
	*count = m->desc.astMI_OutputTensorDescs[index].u32TensorShape[1];
	*out = m->out.astArrayTensors[index].ptTensorData[0];
}

void sed_ipu_free(void *model, int has_device)
{
	struct sed_model *m = model;

	MI_IPU_PutInputTensors(m->chn, &m->in);
	MI_IPU_PutOutputTensors(m->chn, &m->out);
	MI_IPU_DestroyCHN(m->chn);
	SED_DBG(192, "Free SED IPU model\n");
	free(m);
	if (!has_device) {
		SED_DBG(196, "Destory IPU device\n");
		MI_IPU_DestroyDevice();
	}
}
