#ifndef HGR_INTERNAL_H
#define HGR_INTERNAL_H

#include "mi_common.h"
#include "mi_ipu.h"
#include "algo_hgr_api.h"
#include "algo_common.h"

#define HGR_LAYERS   3
#define HGR_ANCHORS  3
#define HGR_POINTS   21

struct hgr_layer {
	int stride;
	int rows;
	int cols;
	int anchor[HGR_ANCHORS][2];
};

struct hgr_boxes {
	HgrBbox_t *box;
	int count;
};

struct hgr_detect {
	HgrCropInfo_t crop;
	float threshold;
	MI_IPU_CHN chn;
	MI_IPU_SubNet_InputOutputDesc_t desc;
	char *model;
	struct hgr_boxes result;
	struct hgr_layer layer[HGR_LAYERS];
};

struct hgr_pose {
	MI_IPU_CHN chn;
	MI_IPU_SubNet_InputOutputDesc_t desc;
	char *model;
	HgrPoint_t *point;
	int points;
};

/* What was seen of a hand in one picture */
struct hgr_view {
	unsigned char ok;
	unsigned char l_sign;
	unsigned char yes;
	unsigned char stop;
	HgrBbox_t box;
};

struct hgr_track {
	struct hgr_view *view;
	int views;
	int id;
	int missed;
};

struct hgr {
	struct hgr_detect detect;
	struct hgr_pose pose;
	struct hgr_track *track;
	int tracks;
	int next_id;
};

#pragma GCC visibility push(hidden)

int hgr_model_size(char **model, const char *path, MI_U32 *size);

int hgr_detect_size(struct hgr_detect *d, const char *path, MI_U32 *size);
int hgr_detect_open(struct hgr_detect *d);
int hgr_detect_run(struct hgr_detect *d, AlgoHgrInputInfo_t *in, HgrBbox_t **box, MI_S32 *count);

int hgr_pose_size(struct hgr_pose *p, const char *path, MI_U32 *size);
int hgr_pose_open(struct hgr_pose *p);
int hgr_pose_run(struct hgr_pose *p, const AlgoHgrInputInfo_t *in, const HgrBbox_t *box, HgrPoint_t **point,
		 MI_S32 *count);

void hgr_tracks_clear(struct hgr *h);
void hgr_tracks_update(struct hgr *h, const HgrBbox_t *box, int count);
struct hgr_track *hgr_track_find(struct hgr *h, const HgrBbox_t *box, const int *skip, int skips, float *overlap);

void hgr_gesture(HgrPoint_t *p, const HgrBbox_t *box, struct hgr_view *view);

#pragma GCC visibility pop

#endif
