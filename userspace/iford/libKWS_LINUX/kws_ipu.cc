#include <string.h>

#include <stdexcept>
#include <string>

#include "kws_internal.h"
#include "mi_ipu.h"
#include "mi_sys.h"

#define KWS_CACHE_SIZE 0x4000
#define KWS_CACHES 6

struct kws_model {
	std::string path;
	MI_IPUChnAttr_t attr;
	MI_IPU_CHN channel = 0;
	MI_IPU_SubNet_InputOutputDesc_t desc;
	MI_IPU_TensorVector_t in;
	MI_IPU_TensorVector_t out;
};

/* kws_ipu_run and the decoder use tensors of fixed sizes */
static bool kws_model_fits(const MI_IPU_SubNet_InputOutputDesc_t *desc)
{
	const MI_IPU_TensorDesc_t *in = desc->astMI_InputTensorDescs;
	const MI_IPU_TensorDesc_t *out = desc->astMI_OutputTensorDescs;
	int i;

	if (desc->u32InputTensorCount < 2 + KWS_CACHES || desc->u32OutputTensorCount < 2)
		return false;
	for (i = 0; i < KWS_CACHES; i++)
		if (in[2 + i].s32AlignedBufSize < KWS_CACHE_SIZE)
			return false;
	return in[0].s32AlignedBufSize >= (int)(KWS_CHUNK * KWS_MELS * sizeof(float)) &&
	       in[1].s32AlignedBufSize >= (int)sizeof(float) &&
	       out[0].s32AlignedBufSize >= KWS_CACHES * KWS_CACHE_SIZE &&
	       out[1].s32AlignedBufSize >= (int)(KWS_PROBS * KWS_UNITS * sizeof(float));
}

static int kws_model_init(struct kws_model *m, std::string path)
{
	MI_IPU_TensorDesc_t *desc;
	MI_U32 i;

	memset(&m->attr, 0, sizeof(m->attr));
	m->attr.u32SubNetId = 0;
	m->attr.u32OutputBufDepth = 1;
	m->attr.u32InputBufDepth = 1;
	if (MI_IPU_CreateCHN(&m->channel, &m->attr, NULL, (char *)path.c_str())) {
		KWS_ERR(141, "MI_IPU_CreateCHN faild\n");
		return 3;
	}
	KWS_INFO(145, " Create u32ChannelID %d\n", m->channel);
	if (MI_IPU_GetInputTensors(m->channel, &m->in)) {
		KWS_ERR(149, "MI_IPU_GetInputTensors faild\n");
		goto destroy;
	}
	if (MI_IPU_GetOutputTensors(m->channel, &m->out)) {
		KWS_ERR(156, "MI_IPU_GetOutputTensors faild\n");
		goto put_in;
	}
	if (MI_IPU_GetInOutTensorDesc(m->channel, &m->desc)) {
		KWS_ERR(163, "MI_IPU_GetOutputTensors faild\n");
		goto put_out;
	}
	if (!kws_model_fits(&m->desc)) {
		KWS_ERR(163, "%s is not a keyword model for this library\n", path.c_str());
		goto put_out;
	}
	for (i = 0; i < m->desc.u32InputTensorCount; i++) {
		desc = &m->desc.astMI_InputTensorDescs[i];
		KWS_INFO(169, "input tensor [%d], name: %s, shape %d %d %d %d\n", i, desc->name, desc->u32TensorShape[0],
			 desc->u32TensorShape[1], desc->u32TensorShape[2], desc->u32TensorShape[3]);
	}
	for (i = 0; i < m->desc.u32OutputTensorCount; i++) {
		desc = &m->desc.astMI_OutputTensorDescs[i];
		KWS_INFO(174, "output tensor [%d], name: %s, shape %d %d %d %d\n", i, desc->name, desc->u32TensorShape[0],
			 desc->u32TensorShape[1], desc->u32TensorShape[2], desc->u32TensorShape[3]);
	}
	memset(m->out.astArrayTensors[0].ptTensorData[0], 0, m->desc.astMI_OutputTensorDescs[0].s32AlignedBufSize);
	MI_SYS_FlushInvCache(m->out.astArrayTensors[0].ptTensorData[0],
			     m->desc.astMI_OutputTensorDescs[0].s32AlignedBufSize);
	return 0;

put_out:
	MI_IPU_PutOutputTensors(m->channel, &m->out);
put_in:
	MI_IPU_PutInputTensors(m->channel, &m->in);
destroy:
	MI_IPU_DestroyCHN(m->channel);
	return 3;
}

static void kws_model_free(struct kws_model *m)
{
	MI_IPU_PutInputTensors(m->channel, &m->in);
	MI_IPU_PutOutputTensors(m->channel, &m->out);
	MI_IPU_DestroyCHN(m->channel);
}

void *kws_ipu_init(std::string path, int max_size)
{
	MI_IPU_OfflineModelStaticInfo_t info;
	MI_IPU_DevAttr_t attr;
	struct kws_model *m;
	MI_S32 ret;

	MI_SYS_Init(0);
	KWS_INFO(197, "Get model info from %s\n", path.c_str());
	ret = MI_IPU_GetOfflineModeStaticInfo(NULL, (char *)path.c_str(), &info);
	if (ret)
		throw std::runtime_error("MI_IPU_GetOfflineModeStaticInfo(" + path + ") failed: " + std::to_string(ret) + "\n");
	if (max_size > (int)info.u32VariableBufferSize) {
		attr.u32MaxVariableBufSize = max_size;
		KWS_INFO(210, "Create device with customer variable buffer size: %d\n", max_size);
	} else {
		attr.u32MaxVariableBufSize = info.u32VariableBufferSize;
		KWS_INFO(214, "Create device with default variable buffer size: %d\n", info.u32VariableBufferSize);
	}
	ret = MI_IPU_CreateDevice(&attr, NULL, NULL, 0);
	if (ret)
		throw std::runtime_error("MI_IPU_CreateDevice(" + std::to_string(info.u32VariableBufferSize) + ") failed: " +
					 std::to_string(ret) + "\n");
	KWS_INFO(226, "Init KWS IPU model\n");
	m = new kws_model;
	if (kws_model_init(m, path)) {
		KWS_ERR(231, "model init faild\n");
		delete m;
		MI_IPU_DestroyDevice();
		return NULL;
	}
	return m;
}

/* Inputs: features, offset and the six caches that the run before left in the first output */
int kws_ipu_run(void *handle, void *chunk, void *offset, void **out, int *out_size)
{
	struct kws_model *m = (struct kws_model *)handle;
	MI_IPU_Tensor_t *in = m->in.astArrayTensors;
	MI_S32 ret;
	int i;

	memcpy(in[0].ptTensorData[0], chunk, KWS_CHUNK * KWS_MELS * sizeof(float));
	MI_SYS_FlushInvCache(in[0].ptTensorData[0], KWS_CHUNK * KWS_MELS * sizeof(float));
	memcpy(in[1].ptTensorData[0], offset, sizeof(float));
	MI_SYS_FlushInvCache(in[1].ptTensorData[0], sizeof(float));
	for (i = 0; i < KWS_CACHES; i++) {
		memcpy(in[2 + i].ptTensorData[0], (char *)m->out.astArrayTensors[0].ptTensorData[0] + i * KWS_CACHE_SIZE,
		       KWS_CACHE_SIZE);
		MI_SYS_FlushInvCache(in[2 + i].ptTensorData[0], KWS_CACHE_SIZE);
	}
	ret = MI_IPU_Invoke(m->channel, &m->in, &m->out);
	if (ret)
		KWS_ERR(50, "MI_IPU_Invoke faild %d\n", ret);
	*out = m->out.astArrayTensors[1].ptTensorData[0];
	*out_size = m->desc.astMI_OutputTensorDescs[1].s32AlignedBufSize;
	return ret;
}

void kws_ipu_free(void *handle)
{
	struct kws_model *m = (struct kws_model *)handle;

	kws_model_free(m);
	KWS_INFO(252, "Free KWS IPU model\n");
	delete m;
	MI_IPU_DestroyDevice();
}
