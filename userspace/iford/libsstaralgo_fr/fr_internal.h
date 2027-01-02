#ifndef FR_INTERNAL_H
#define FR_INTERNAL_H

#include <stddef.h>

#include "mi_common.h"
#include "mi_ipu.h"
#include "algo_fr_api.h"

#define FR_ALIGN_SIZE     112
#define FR_ALIGN_BYTES    (FR_ALIGN_SIZE * FR_ALIGN_SIZE * 4)
#define FR_BATCH          256

#ifndef max
#define max(a, b)         ((a) > (b) ? (a) : (b))
#define min(a, b)         ((a) < (b) ? (a) : (b))
#endif

struct fr_model {
	MI_IPU_CHN chn;
	MI_IPU_SubNet_InputOutputDesc_t desc;
	MI_IPU_TensorVector_t in;
	MI_IPU_TensorVector_t out;
	MI_IPU_OfflineModelStaticInfo_t info;
	char *path;
	size_t path_size;
	MI_BOOL loaded;
};

struct fr_boxes {
	DetectBox_t *box;
	int count;
};

struct fr_detector {
	struct fr_model model;
	float overlap;
	float threshold;
	int min_size;
	float angle_ratio;
	float eye_distance;
	struct fr_boxes result;
};

struct fr_label {
	int label;
	float score;
	float mean;
};

struct fr_attr_net {
	struct fr_model model;
	float threshold;
	struct fr_label *label;
};

struct fr_object {
	float x;
	float y;
	float width;
	float height;
	float score;
};

struct fr_tracked {
	int id;
	struct fr_object object;
};

struct fr_tracker;

#pragma GCC visibility push(hidden)

MI_U32 fr_model_size(struct fr_model *m, const char *path, int line, const char *name);
int fr_model_open(struct fr_model *m, int in_depth);

int fr_detector_load(struct fr_detector *d);
int fr_detector_unload(struct fr_detector *d);
int fr_detector_run(struct fr_detector *d, const AlgoFrInputInfo_t *in, int width, int height,
		    const AlgoFrFilterParam_t *param, struct fr_boxes *out);

int fr_feature_load(struct fr_model *m);
int fr_cos_load(struct fr_model *m);
void fr_feature_unload(struct fr_model *m);
int fr_feature_run(struct fr_model *m, const MI_U8 *image, MI_S16 *feature);
int fr_cos_run(struct fr_model *m, const MI_S16 *feature, const MI_S16 *batch, float *similarity);
int fr_cos_run_phy(struct fr_model *m, const AlgoFrInputInfo_t *feature, const MI_IPU_Tensor_t *batch, float *similarity);
void fr_feature_compare(const MI_S16 *a, const MI_S16 *b, int length, float *similarity);

int fr_quality_size(struct fr_model *m, const char *path, MI_U32 *size);
int fr_quality_load(struct fr_model *m);
int fr_quality_run(struct fr_model *m, const AlgoFrInputInfo_t *in, FaceQuanlityAngle_t *angle);

int fr_attr_size(struct fr_attr_net *n, const char *path, MI_U32 *size);
int fr_attr_load(struct fr_attr_net *n);
void fr_attr_unload(struct fr_attr_net *n);
int fr_attr_run(struct fr_attr_net *n, const AlgoFrInputInfo_t *in, const struct fr_label **label);

void fr_affine_get(const float *from, const float *to, int points, float *tm);
void fr_warp(const MI_U8 *src, int src_width, int src_height, MI_U8 *dst, int width, int height, int channels,
	     const float *tm);

struct fr_tracker *fr_tracker_create(int width, int height);
void fr_tracker_free(struct fr_tracker *t);
int fr_tracker_update(struct fr_tracker *t, const struct fr_object *object, int count, struct fr_tracked **out);

int fr_lapjv(unsigned int n, const double *cost, int *x, int *y);

#pragma GCC visibility pop

#endif
