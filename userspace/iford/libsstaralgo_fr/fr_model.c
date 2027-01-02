#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "mi_sys.h"
#include "algo_common.h"
#include "algo_yolo.h"
#include "fr_internal.h"

#define FEATURE_BYTES    (FEATURE_LEN * sizeof(MI_S16))
#define FEATURE_SCALE    10
#define COMPARE_SCALE    5

static void path_set(struct fr_model *m, const char *path)
{
	size_t len = strlen(path);

	if (m->path_size / 2 < len * 3 / 2) {
		free(m->path);
		m->path_size = len * 2;
		m->path = calloc(1, m->path_size);
		if (!m->path)
			m->path_size = 0;
	}
	if (m->path)
		memcpy(m->path, path, len + 1);
}

MI_U32 fr_model_size(struct fr_model *m, const char *path, int line, const char *name)
{
	path_set(m, path);
	if (MI_IPU_GetOfflineModeStaticInfo(NULL, m->path, &m->info)) {
		ALGO_ERR(line, "get %s_model variable buffer size failed!modelpath:%s\n", name, m->path);
		return -1;
	}
	return m->info.u32VariableBufferSize;
}

int fr_model_open(struct fr_model *m, int in_depth)
{
	MI_IPUChnAttr_t attr = {.u32OutputBufDepth = 1, .u32InputBufDepth = in_depth};

	return MI_IPU_CreateCHN(&m->chn, &attr, NULL, m->path);
}

static int feature_open(struct fr_model *m, int line)
{
	if (m->loaded) {
		ALGO_ERR(line, "FeatureNet had load_model \n\n");
		return -1;
	}
	if (fr_model_open(m, 1)) {
		ALGO_ERR(line + 12, "FeatNet create ipu channel failed! \n\n");
		MI_IPU_DestroyDevice();
		return 4;
	}
	MI_IPU_GetInOutTensorDesc(m->chn, &m->desc);
	return 0;
}

static void feature_tensors_get(struct fr_model *m)
{
	MI_IPU_GetInputTensors(m->chn, &m->in);
	MI_IPU_GetOutputTensors(m->chn, &m->out);
	m->loaded = TRUE;
}

int fr_feature_load(struct fr_model *m)
{
	int ret = feature_open(m, 432);

	if (ret)
		return ret;
	printf("the featureModel input output format is %d %d \n", m->desc.astMI_InputTensorDescs[0].eElmFormat,
	       m->desc.astMI_OutputTensorDescs[0].eElmFormat);
	feature_tensors_get(m);
	return 0;
}

int fr_cos_load(struct fr_model *m)
{
	int ret = feature_open(m, 553);

	if (ret)
		return ret;
	feature_tensors_get(m);
	return 0;
}

void fr_feature_unload(struct fr_model *m)
{
	m->loaded = FALSE;
	MI_IPU_PutInputTensors(m->chn, &m->in);
	MI_IPU_PutOutputTensors(m->chn, &m->out);
	MI_IPU_DestroyCHN(m->chn);
}

static void input_copy(struct fr_model *m, int i, const void *data, MI_U32 size)
{
	void *tensor = m->in.astArrayTensors[i].ptTensorData[0];

	memcpy(tensor, data, size);
	MI_SYS_FlushInvCache(tensor, size);
}

static int output_length(const struct fr_model *m)
{
	return m->desc.astMI_OutputTensorDescs[0].u32TensorShape[1];
}

int fr_feature_run(struct fr_model *m, const MI_U8 *image, MI_S16 *feature)
{
	const MI_S16 *value;
	int i;

	if (!m->loaded) {
		ALGO_ERR(469, "FeatNet Please Load model first \n\n");
		return 6;
	}
	if (!image) {
		ALGO_ERR(475, "the FeatNet_infence input is nullptr \n\n");
		return 7;
	}
	input_copy(m, 0, image, FR_ALIGN_BYTES);
	if (MI_IPU_Invoke(m->chn, &m->in, &m->out)) {
		ALGO_ERR(489, "IPU FeatNet invoke failed!! \n\n");
		MI_IPU_DestroyCHN(m->chn);
		MI_IPU_DestroyDevice();
		return -1;
	}
	value = m->out.astArrayTensors[0].ptTensorData[0];
	for (i = 0; i < output_length(m); i++)
		feature[i] = value[i] / FEATURE_SCALE;
	return 0;
}

static int cos_invoke(struct fr_model *m, float *similarity, int line)
{
	const float *product, *norm;
	int i;

	if (MI_IPU_Invoke(m->chn, &m->in, &m->out)) {
		ALGO_ERR(line, "IPU cosnet_infence invoke failed!! \n\n");
		MI_IPU_DestroyCHN(m->chn);
		MI_IPU_DestroyDevice();
		return -1;
	}
	product = m->out.astArrayTensors[0].ptTensorData[0];
	norm = m->out.astArrayTensors[1].ptTensorData[0];
	for (i = 0; i < output_length(m); i++)
		similarity[i] = product[i] / norm[i];
	return 0;
}

static int cos_check(const struct fr_model *m, const void *a, const void *b, int line)
{
	if (!m->loaded) {
		ALGO_ERR(line, "cosnet_infence Please Load model first \n\n");
		return 6;
	}
	if (!a || !b) {
		ALGO_ERR(line + 6, "the CosNet_infence input is nullptr \n\n");
		return 7;
	}
	return 0;
}

int fr_cos_run(struct fr_model *m, const MI_S16 *feature, const MI_S16 *batch, float *similarity)
{
	int ret = cos_check(m, feature, batch, 587);

	if (ret)
		return ret;
	input_copy(m, 0, feature, FEATURE_BYTES);
	input_copy(m, 1, batch, FR_BATCH * FEATURE_BYTES);
	return cos_invoke(m, similarity, 609);
}

/* The tensors of the caller take the place of the own ones for this run */
int fr_cos_run_phy(struct fr_model *m, const AlgoFrInputInfo_t *feature, const MI_IPU_Tensor_t *batch, float *similarity)
{
	MI_IPU_TensorVector_t own = m->in;
	int ret = cos_check(m, feature, batch, 634);

	if (ret)
		return ret;
	m->in.astArrayTensors[0].ptTensorData[0] = feature->pt_tensor_data;
	m->in.astArrayTensors[0].phyTensorAddr[0] = feature->phy_tensor_addr;
	m->in.astArrayTensors[1].ptTensorData[0] = batch->ptTensorData[0];
	m->in.astArrayTensors[1].phyTensorAddr[0] = batch->phyTensorAddr[0];
	ret = cos_invoke(m, similarity, 655);
	m->in = own;
	return ret;
}

/* Whole groups of eight, also for a length in between */
void fr_feature_compare(const MI_S16 *a, const MI_S16 *b, int length, float *similarity)
{
	int aa = 0, ab = 0, bb = 0;
	float norm;
	int i;

	if (!a || !b) {
		ALGO_ERR(15, "the feature is nullptr to compare \n\n");
		return;
	}
	if (length > 2) {
		for (i = 0; i < ((length - 3) / 8 + 1) * 8; i++) {
			MI_S16 p = a[i] / COMPARE_SCALE;
			MI_S16 q = b[i] / COMPARE_SCALE;

			aa += p * p;
			ab += p * q;
			bb += q * q;
		}
	}
	norm = (float)sqrt(bb) * (float)sqrt(aa);
	*similarity = (double)ab / (double)norm;
}

int fr_quality_size(struct fr_model *m, const char *path, MI_U32 *size)
{
	path_set(m, path);
	if (MI_IPU_GetOfflineModeStaticInfo(NULL, m->path, &m->info)) {
		printf("FacePose  model variable buffer size failed:%s!\n", path);
		return -1;
	}
	*size = m->info.u32VariableBufferSize;
	return 0;
}

int fr_quality_load(struct fr_model *m)
{
	if (fr_model_open(m, 0)) {
		puts("FaceAngleNet CreateCHN failed ");
		return -1;
	}
	MI_IPU_GetInOutTensorDesc(m->chn, &m->desc);
	return 0;
}

int fr_quality_run(struct fr_model *m, const AlgoFrInputInfo_t *in, FaceQuanlityAngle_t *angle)
{
	MI_IPU_TensorVector_t tensors;
	MI_IPU_TensorVector_t out;
	int ret;

	memset(&tensors, 0, sizeof(tensors));
	tensors.u32TensorCount = m->desc.u32InputTensorCount;
	ret = MI_IPU_GetOutputTensors(m->chn, &out);
	if (ret) {
		printf("get FaceAngleNet output tensor failed,ret:%x\n", ret);
		return -1;
	}
	tensors.astArrayTensors[0].ptTensorData[0] = in->pt_tensor_data;
	tensors.astArrayTensors[0].phyTensorAddr[0] = in->phy_tensor_addr;
	ret = MI_IPU_Invoke(m->chn, &tensors, &out);
	if (ret) {
		printf("CFaceDetect Invoke error, ret[0x%x]\n", ret);
		MI_IPU_PutOutputTensors(m->chn, &out);
		MI_IPU_PutInputTensors(m->chn, &tensors);
		MI_IPU_DestroyCHN(m->chn);
		return -1;
	}
	angle->yaw = algo_face_angle(&out, 0);
	angle->pitch = algo_face_angle(&out, 1);
	angle->roll = algo_face_angle(&out, 2);
	if (MI_IPU_PutOutputTensors(m->chn, &out))
		puts("CHumanPoseEstimate input buffer put failed");
	return 0;
}

int fr_attr_size(struct fr_attr_net *n, const char *path, MI_U32 *size)
{
	struct fr_model *m = &n->model;

	path_set(m, path);
	if (MI_IPU_GetOfflineModeStaticInfo(NULL, m->path, &m->info)) {
		ALGO_ERR(10, "get Model variable buffer size failed! modelpath:%s\n", m->path);
		return -1;
	}
	*size = m->info.u32VariableBufferSize;
	return 0;
}

int fr_attr_load(struct fr_attr_net *n)
{
	struct fr_model *m = &n->model;
	int ret;

	if (fr_model_open(m, 0)) {
		ALGO_ERR(31, "create ipu channel failed! \n");
		MI_IPU_DestroyDevice();
		return 4;
	}
	ret = MI_IPU_GetInOutTensorDesc(m->chn, &m->desc);
	if (ret) {
		ALGO_ERR(39, "fail to get network description %d\n", ret);
		MI_IPU_DestroyCHN(m->chn);
		MI_IPU_DestroyDevice();
		return 4;
	}
	memset(&m->out, 0, sizeof(m->out));
	MI_IPU_GetOutputTensors(m->chn, &m->out);
	return 0;
}

void fr_attr_unload(struct fr_attr_net *n)
{
	MI_IPU_PutOutputTensors(n->model.chn, &n->model.out);
	MI_IPU_DestroyCHN(n->model.chn);
}

/*
 * One value: a number in hundredths, the mean stays that of the output before.
 * Two: yes or no. More: the class with the highest score.
 */
static struct fr_label label_get(const MI_S16 *q, int count, float scale, float threshold, float mean)
{
	struct fr_label l = {.mean = mean};
	float *p;
	float sum = 0.0f;
	int best = 0;
	int i;

	if (count == 1) {
		l.label = q[0] * scale * 100.0f;
		return l;
	}
	l.mean = 0.0f;
	p = malloc(count * sizeof(*p));
	for (i = 0; i < count; i++) {
		double e = exp(q[i] * scale);

		p[i] = e;
		sum = sum + e;
	}
	for (i = 0; i < count; i++) {
		p[i] = p[i] / sum;
		if (p[i] > p[best])
			best = i;
		l.mean += (float)i * p[i];
	}
	if (count < 3)
		best = p[1] > threshold;
	l.score = p[best];
	l.label = count > 2 && !(p[best] > threshold) ? -1 : best;
	free(p);
	return l;
}

int fr_attr_run(struct fr_attr_net *n, const AlgoFrInputInfo_t *in, const struct fr_label **label)
{
	struct fr_model *m = &n->model;
	MI_IPU_TensorVector_t tensors;
	int count = m->desc.u32OutputTensorCount;
	float mean = 0.0f;
	int ret;
	int i;

	memset(&tensors, 0, sizeof(tensors));
	tensors.u32TensorCount = m->desc.u32InputTensorCount;
	tensors.astArrayTensors[0].ptTensorData[0] = in->pt_tensor_data;
	tensors.astArrayTensors[0].phyTensorAddr[0] = in->phy_tensor_addr;
	ret = MI_IPU_Invoke(m->chn, &tensors, &m->out);
	if (ret) {
		ALGO_ERR(143, "MI_IPU_Invoke error, ret[0x%x]\n\n", ret);
		MI_IPU_DestroyCHN(m->chn);
		return ret;
	}
	free(n->label);
	n->label = count > 0 ? malloc(count * sizeof(*n->label)) : NULL;
	for (i = 0; i < count; i++) {
		const MI_IPU_TensorDesc_t *desc = &m->desc.astMI_OutputTensorDescs[i];

		n->label[i] = label_get(m->out.astArrayTensors[i].ptTensorData[0], desc->u32TensorShape[1],
					desc->fScalar, n->threshold, mean);
		mean = n->label[i].mean;
	}
	*label = n->label;
	return 0;
}
