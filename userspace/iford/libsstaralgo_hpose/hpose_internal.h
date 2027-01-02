#ifndef HPOSE_INTERNAL_H
#define HPOSE_INTERNAL_H

#include "mi_common.h"
#include "mi_ipu.h"
#include "algo_hpose_api.h"
#include "algo_common.h"
#include "algo_yolo.h"

#define HPOSE_POINTS  8

struct hpose_model {
	MI_IPU_CHN chn;
	MI_IPU_SubNet_InputOutputDesc_t desc;
	char *path;
};

struct hpose_boxes {
	HposeBbox_t *box;
	int count;
};

/* Finds persons or faces */
struct hpose_detect {
	struct hpose_model model;
	struct algo_yolo_layer layer[ALGO_YOLO_LAYERS];
	struct hpose_boxes result;
};

/* Order of the points that the body model is asked for */
enum {
	SHOULDER_LEFT,
	SHOULDER_RIGHT,
	HIP_LEFT,
	HIP_RIGHT,
	KNEE_LEFT,
	KNEE_RIGHT,
};

enum {
	BODY_UNKNOWN,
	BODY_STAND,
	BODY_LIE,
};

#define TRACK_BOXES 7

struct hpose_body_track {
	HposeBbox_t box[TRACK_BOXES];
	int boxes;
	int state;
};

struct hpose_face_track {
	HposeBbox_t box[TRACK_BOXES];
	FaceAngle_t angle[TRACK_BOXES];
	int boxes;
};

struct hpose {
	HposeCropInfo_t crop;
	float det_threshold;
	float pitch_threshold;
	float yaw_threshold;
	struct hpose_detect person;
	struct hpose_detect face;
	struct hpose_model body_pose;
	struct hpose_model face_pose;
	struct hpose_body_track *body;
	int bodies;
	struct hpose_face_track *head;
	int heads;
	struct hpose_boxes out_face;
	struct hpose_boxes out_body;
};

#pragma GCC visibility push(hidden)

extern int hpose_debug;

int hpose_model_size(struct hpose_model *m, const char *path, const char *error, MI_S32 *size);
int hpose_model_open(struct hpose_model *m, const char *error);
int hpose_model_run(struct hpose_model *m, const AlgoHposeInputInfo_t *in, MI_IPU_TensorVector_t *out, const char *name,
		    const char *invoke_name);

int hpose_person_open(struct hpose_detect *d);
int hpose_face_open(struct hpose_detect *d);
int hpose_person_find(struct hpose *h, const AlgoHposeInputInfo_t *in);
int hpose_face_find(struct hpose *h, const AlgoHposeInputInfo_t *in);

int hpose_body_points(struct hpose *h, const AlgoHposeInputInfo_t *in, const HposeBbox_t *box, HposePoint_t *point);
int hpose_face_angle(struct hpose *h, const AlgoHposeInputInfo_t *in, FaceAngle_t *angle);

void hpose_bodies_update(struct hpose *h, const HposeBbox_t *box, int count);
void hpose_heads_update(struct hpose *h, const HposeBbox_t *box, int count);
void hpose_body_judge(struct hpose *h, const HposeBbox_t *box, const HposePoint_t *p, HposeBodyResult_t *result);
void hpose_head_judge(struct hpose *h, const HposeBbox_t *box, const FaceAngle_t *angle, HposeHeadResult_t *result);

#pragma GCC visibility pop

#endif
