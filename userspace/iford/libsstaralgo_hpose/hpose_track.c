#include <stdlib.h>
#include <string.h>

#include "hpose_internal.h"

#define BODY_OVERLAP  0.35
#define FACE_OVERLAP  0.7

static int min(int a, int b)
{
	return a < b ? a : b;
}

static int max(int a, int b)
{
	return a > b ? a : b;
}

static int common_area(const HposeBbox_t *a, const HposeBbox_t *b)
{
	int w = min(a->x + a->width, b->x + b->width) - max(a->x, b->x);
	int h = min(a->y + a->height, b->y + b->height) - max(a->y, b->y);

	return max(w, 0) * max(h, 0);
}

static int both_areas(const HposeBbox_t *a, const HposeBbox_t *b)
{
	return a->width * a->height + b->width * b->height;
}

static int listed(const int *list, int count, int v)
{
	int i;

	for (i = 0; i < count; i++) {
		if (list[i] == v)
			return 1;
	}
	return 0;
}

/* The unused new box that covers an old one best, or -1 */
static int box_match(const HposeBbox_t *old, const HposeBbox_t *box, int count, const int *used, int useds, double least)
{
	float best = -1.0f;
	int at = -1;
	int i;

	for (i = 0; i < count; i++) {
		float common, cover;

		if (listed(used, useds, i))
			continue;
		common = common_area(old, &box[i]);
		cover = (double)common / ((double)((float)max(both_areas(old, &box[i]), 0) - common) + 1e-6);
		if (cover > best) {
			best = cover;
			at = i;
		}
	}
	return best > least ? at : -1;
}

static void box_push(HposeBbox_t *list, int *boxes, const HposeBbox_t *box)
{
	if (*boxes == TRACK_BOXES) {
		memmove(list, list + 1, (TRACK_BOXES - 1) * sizeof(*list));
		--*boxes;
	}
	list[(*boxes)++] = *box;
}

void hpose_bodies_update(struct hpose *h, const HposeBbox_t *box, int count)
{
	int *used = malloc(h->bodies * sizeof(*used) + 1);
	int useds = 0;
	int i, at;

	for (i = 0; i < h->bodies;) {
		struct hpose_body_track *t = &h->body[i];

		at = box_match(&t->box[t->boxes - 1], box, count, used, useds, BODY_OVERLAP);
		if (at < 0) {
			h->bodies--;
			memmove(t, t + 1, (h->bodies - i) * sizeof(*t));
			continue;
		}
		box_push(t->box, &t->boxes, &box[at]);
		used[useds++] = at;
		i++;
	}
	h->body = realloc(h->body, (h->bodies + count) * sizeof(*h->body) + 1);
	for (i = 0; i < count; i++) {
		struct hpose_body_track *t = &h->body[h->bodies];

		if (listed(used, useds, i))
			continue;
		t->box[0] = box[i];
		t->boxes = 1;
		t->state = BODY_UNKNOWN;
		h->bodies++;
	}
	free(used);
}

void hpose_heads_update(struct hpose *h, const HposeBbox_t *box, int count)
{
	int *used = malloc(h->heads * sizeof(*used) + 1);
	int useds = 0;
	int i, at;

	for (i = 0; i < h->heads;) {
		struct hpose_face_track *t = &h->head[i];

		at = box_match(&t->box[t->boxes - 1], box, count, used, useds, FACE_OVERLAP);
		if (at < 0) {
			h->heads--;
			memmove(t, t + 1, (h->heads - i) * sizeof(*t));
			continue;
		}
		if (t->boxes == TRACK_BOXES)
			memmove(t->angle, t->angle + 1, (TRACK_BOXES - 1) * sizeof(*t->angle));
		box_push(t->box, &t->boxes, &box[at]);
		memset(&t->angle[t->boxes - 1], 0, sizeof(*t->angle));
		used[useds++] = at;
		i++;
	}
	h->head = realloc(h->head, (h->heads + count) * sizeof(*h->head) + 1);
	for (i = 0; i < count; i++) {
		struct hpose_face_track *t = &h->head[h->heads];

		if (listed(used, useds, i))
			continue;
		memset(t, 0, sizeof(*t));
		t->box[0] = box[i];
		t->boxes = 1;
		h->heads++;
	}
	free(used);
}

static float box_cover(const HposeBbox_t *a, const HposeBbox_t *b)
{
	float common = common_area(a, b);
	float rest = (float)both_areas(a, b) - common;
	double div = 1e-9;

	if (rest >= 0.0f)
		div += rest;
	return common / div;
}

static int turned(float before, float v, float after)
{
	return (v > before && v > after) || (v < before && v < after);
}

/* A head that turned back within the last pictures */
static void head_motion(struct hpose *h, const struct hpose_face_track *t, HposeHeadResult_t *result)
{
	const FaceAngle_t *a = t->angle;
	float yaw_max = -180.0f, yaw_min = 180.0f;
	float pitch_max = -180.0f, pitch_min = 180.0f;
	int shake, nod;
	int i;

	for (i = 0; i < t->boxes; i++) {
		if (a[i].yaw > yaw_max)
			yaw_max = a[i].yaw;
		if (a[i].yaw < yaw_min)
			yaw_min = a[i].yaw;
		if (a[i].pitch > pitch_max)
			pitch_max = a[i].pitch;
		if (a[i].pitch < pitch_min)
			pitch_min = a[i].pitch;
	}
	shake = turned(a[4].yaw, a[5].yaw, a[6].yaw) && yaw_max - yaw_min > h->yaw_threshold;
	nod = turned(a[4].pitch, a[5].pitch, a[6].pitch) && pitch_max - pitch_min > h->pitch_threshold;
	if (shake && nod) {
		if ((double)(yaw_max - yaw_min) > (double)(pitch_max - pitch_min) * 1.5)
			nod = 0;
		else
			shake = 0;
	}
	result->shake_head = shake;
	result->nod_head = nod;
}

void hpose_head_judge(struct hpose *h, const HposeBbox_t *box, const FaceAngle_t *angle, HposeHeadResult_t *result)
{
	struct hpose_face_track *t = NULL;
	float best = -1.0f;
	int i;

	for (i = 0; i < h->heads; i++) {
		float cover = box_cover(&h->head[i].box[h->head[i].boxes - 1], box);

		if (cover > best) {
			best = cover;
			t = &h->head[i];
		}
	}
	result->shake_head = 0;
	result->nod_head = 0;
	if (best > 0.35) {
		t->angle[t->boxes - 1] = *angle;
		if (t->boxes == TRACK_BOXES)
			head_motion(h, t, result);
	}
	result->box = *box;
}

static float middle(float a, float b)
{
	return (a + b) * 0.5f;
}

void hpose_body_judge(struct hpose *h, const HposeBbox_t *box, const HposePoint_t *p, HposeBodyResult_t *result)
{
	float hip = middle(p[HIP_LEFT].y, p[HIP_RIGHT].y);
	float upper = hip - middle(p[SHOULDER_LEFT].y, p[SHOULDER_RIGHT].y);
	float lower = middle(p[KNEE_LEFT].y, p[KNEE_RIGHT].y) - hip;
	int stand = p[KNEE_LEFT].score >= 0.25f || p[KNEE_RIGHT].score >= 0.25f;
	int lie = p[KNEE_LEFT].score >= 0.1 && p[KNEE_RIGHT].score >= 0.1;
	struct hpose_body_track *t = NULL;
	const HposeBbox_t *last;
	float best = -1.0f;
	int across;
	int i;

	for (i = 0; i < h->bodies; i++) {
		float cover = box_cover(&h->body[i].box[h->body[i].boxes - 1], box);

		if (cover > best) {
			best = cover;
			t = &h->body[i];
		}
	}
	stand = stand && lower > upper * 0.55 && lower < upper * 0.8;
	result->box = *box;
	result->stand = stand;
	result->lie = 0;
	result->status = 0;
	if (!(best > 0.15))
		return;
	across = middle(p[KNEE_LEFT].x, p[KNEE_RIGHT].x) - middle(p[SHOULDER_LEFT].x, p[SHOULDER_RIGHT].x);
	last = &t->box[t->boxes - 1];
	if (lie && (lower + upper) + (lower + upper) < (float)abs(across) &&
	    (float)last->width > (float)(last->height * 1.35)) {
		result->stand = 0;
		result->lie = 1;
		if (t->state == BODY_STAND)
			result->status = 1;
		t->state = BODY_LIE;
	} else if (stand) {
		if (t->state == BODY_LIE)
			result->status = 2;
		t->state = BODY_STAND;
	}
}
