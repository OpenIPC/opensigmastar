#ifndef DET_INTERNAL_H
#define DET_INTERNAL_H

#include <pthread.h>

#include "mi_common.h"
#include "mi_ipu.h"
#include "mi_sys.h"
#include "sstar_det_api.h"
#include "algo_common.h"

#define DET_TEXT 128

struct det_box {
	float x0;
	float y0;
	float x1;
	float y1;
	float score;
	int label;
	MI_U64 id;
};

struct det_boxes {
	struct det_box *box;
	int count;
	int room;
};

/* An entry of the text in front of a model: "key:value;" */
struct det_entry {
	char key[DET_TEXT];
	char value[DET_TEXT];
};

struct det_model {
	MI_IPU_CHN chn;
	MI_IPU_SubNet_InputOutputDesc_t desc;
	MI_IPU_TensorVector_t out;
	char path[MAX_DET_STRLEN];
	float threshold;
	struct det_entry *entry;
	int entries;
	struct det_boxes found;
	char *file;
	char *data;
	size_t file_size;
	const signed char (*label_map)[2];
	int labels;
};

struct det_static {
	char enable;
	float overlap;
	short pictures;
};

/* Strict mode: a person counts only when a part of the body was seen as well */
struct det_strict {
	char enable;
	int label;
	const signed char *part;
	int parts;
	float overlap;
	float threshold;
};

#define TRACK_BOXES 10

struct det_view {
	float x;
	float y;
	float width;
	float height;
	float score;
	int label;
};

struct det_track {
	struct det_view view[TRACK_BOXES];
	int views;
	float score;
	int id;
	int age;
	char moved;
	char moving;
	char checked;
	char confirmed;
};

struct det_tracks {
	struct det_track *track;
	int count;
};

struct det_tracker {
	char enable;
	char used;
	short min_views;
	short max_age;
	int next_id;
	struct det_tracks all;
	struct det_tracks shown;
};

struct det {
	DetectionInfo_t info;
	pthread_mutex_t lock;
	char ready;
	char stable;
	float stable_overlap;
	struct det_static still;
	struct det_strict strict;
	struct det_tracker tracker;
	struct det_boxes last;
	struct det_model model;
};

#pragma GCC visibility push(hidden)

struct det_box *det_box_add(struct det_boxes *b);

int det_model_size(struct det_model *m, const char *path, MI_U32 *size);
int det_model_open(struct det_model *m);
void det_model_close(struct det_model *m);
void det_model_free(struct det_model *m);
int det_model_run(struct det_model *m, MI_IPU_TensorVector_t *in, MI_U32 width, MI_U32 height);
void det_model_parts(struct det_model *m, struct det_strict *strict);

int det_decode(struct det_model *m);

void det_track(struct det_tracker *t, const struct det_boxes *b);
void det_tracker_free(struct det_tracker *t);
void det_still_mark(struct det_tracker *t, const struct det_static *s);
void det_strict_mark(struct det_tracker *t, const struct det_strict *s, const struct det_boxes *b);
void det_tracks_show(struct det *d, struct det_boxes *b);

#pragma GCC visibility pop

#endif
