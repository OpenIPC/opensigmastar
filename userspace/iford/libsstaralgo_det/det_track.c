#include <stdlib.h>
#include <string.h>

#include "det_internal.h"

#define TRACK_OVERLAP  0.3f
#define TRACK_SCORE    0.2f

static float minf(float a, float b)
{
	return a < b ? a : b;
}

static float maxf(float a, float b)
{
	return a <= b ? b : a;
}

static int views_touch(const struct det_view *a, const struct det_view *b)
{
	return !(a->x > b->x + b->width) && !(a->x + a->width < b->x) && !(a->y > b->y + b->height) &&
	       !(a->y + a->height < b->y);
}

static float common_area(const struct det_view *a, const struct det_view *b)
{
	return (minf(a->y + a->height, b->y + b->height) - maxf(a->y, b->y)) *
	       (minf(a->x + a->width, b->x + b->width) - maxf(a->x, b->x));
}

/* The area from the edges, as they were rounded */
static float view_area(const struct det_view *v)
{
	return (v->x + v->width - v->x) * (v->y + v->height - v->y);
}

static float overlap(const struct det_view *a, const struct det_view *b)
{
	float common;

	if (a->label != b->label || !views_touch(a, b))
		return 0.0f;
	common = common_area(a, b);
	return common / (view_area(b) + view_area(a) - common);
}

static struct det_view view_get(const struct det_box *b)
{
	struct det_view v = {b->x0, b->y0, b->x1 - b->x0, b->y1 - b->y0, b->score, b->label};

	return v;
}

static void track_push(struct det_track *t, const struct det_view *v)
{
	if (t->views == TRACK_BOXES) {
		memmove(t->view, t->view + 1, (TRACK_BOXES - 1) * sizeof(*v));
		t->views--;
	}
	t->view[t->views++] = *v;
	if (t->score < v->score)
		t->score = v->score;
	t->age = 0;
}

/* Gives a track the box that covers its last one best; without one it grows older and is dropped in the end */
void det_track(struct det_tracker *t, const struct det_boxes *b)
{
	struct det_view *view = malloc(b->count * sizeof(*view) + 1);
	int views = 0;
	int i, k, at;

	t->used = 1;
	for (i = 0; i < b->count; i++) {
		if (b->box[i].label >= 0)
			view[views++] = view_get(&b->box[i]);
	}
	for (i = 0; i < t->all.count;) {
		struct det_track *track = &t->all.track[i];
		const struct det_view *last = &track->view[track->views - 1];
		float best = 0.0f;

		at = -1;
		for (k = 0; k < views; k++) {
			float v = overlap(last, &view[k]);

			if (v >= best) {
				best = v;
				at = k;
			}
		}
		if (at >= 0 && best > TRACK_OVERLAP) {
			track_push(track, &view[at]);
			views--;
			memmove(&view[at], &view[at + 1], (views - at) * sizeof(*view));
			i++;
		} else if (++track->age > t->max_age) {
			t->all.count--;
			memmove(track, track + 1, (t->all.count - i) * sizeof(*track));
		} else {
			i++;
		}
	}
	t->all.track = realloc(t->all.track, (t->all.count + views) * sizeof(*t->all.track) + 1);
	for (i = 0; i < views; i++) {
		struct det_track *track = &t->all.track[t->all.count++];

		memset(track, 0, sizeof(*track));
		track->view[0] = view[i];
		track->views = 1;
		track->score = view[i].score;
		track->id = t->next_id++;
	}
	free(view);
	t->shown.track = realloc(t->shown.track, t->all.count * sizeof(*t->shown.track) + 1);
	t->shown.count = 0;
	for (i = 0; i < t->all.count; i++) {
		const struct det_track *track = &t->all.track[i];

		if (track->score > TRACK_SCORE && !track->age && (float)track->views >= (float)t->min_views)
			t->shown.track[t->shown.count++] = *track;
	}
}

void det_tracker_free(struct det_tracker *t)
{
	free(t->all.track);
	free(t->shown.track);
	memset(&t->all, 0, sizeof(t->all));
	memset(&t->shown, 0, sizeof(t->shown));
	t->next_id = 1;
}

/* Looks through as many tracks as are shown, so one behind them keeps its old marks */
static struct det_track *track_by_id(struct det_tracker *t, int id)
{
	int i;

	for (i = 0; i < t->shown.count; i++) {
		if (t->all.track[i].id == id)
			return &t->all.track[i];
	}
	return NULL;
}

/* A track moves when its box covers too little of the one some pictures ago */
void det_still_mark(struct det_tracker *t, const struct det_static *s)
{
	int i;

	for (i = 0; i < t->shown.count; i++) {
		struct det_track *shown = &t->shown.track[i];
		struct det_track *track = track_by_id(t, shown->id);

		if ((unsigned int)s->pictures <= (unsigned int)shown->views) {
			const struct det_view *v = &shown->view[shown->views];

			shown->moving = !(s->overlap <= overlap(&v[-1], &v[-s->pictures]));
			if (shown->moving)
				shown->moved = 1;
		}
		if (track) {
			track->moved = shown->moved;
			track->moving = shown->moving;
		}
	}
}

static int part_seen(const struct det_strict *s, const struct det_view *whole, const struct det_boxes *b)
{
	int i, k;

	for (i = 0; i < b->count; i++) {
		struct det_view part = view_get(&b->box[i]);
		float common;

		for (k = 0; k < s->parts && s->part[k] != part.label; k++)
			;
		if (k == s->parts || part.score < s->threshold)
			continue;
		common = views_touch(whole, &part) ? common_area(whole, &part) : 0.0f;
		if (s->overlap <= common / (part.width * part.height))
			return 1;
	}
	return 0;
}

/* Tracks that never moved are shown only once a part of the body was seen in them */
void det_strict_mark(struct det_tracker *t, const struct det_strict *s, const struct det_boxes *b)
{
	int i;

	for (i = 0; i < t->shown.count; i++) {
		struct det_track *shown = &t->shown.track[i];
		const struct det_view *last = &shown->view[shown->views - 1];
		struct det_track *track;

		shown->checked = 0;
		if (shown->confirmed || shown->moved || last->label != s->label)
			continue;
		shown->checked = 1;
		if (part_seen(s, last, b))
			shown->confirmed = 1;
		track = track_by_id(t, shown->id);
		if (track) {
			track->confirmed = shown->confirmed;
			track->checked = shown->checked;
		}
	}
}

/* Replaces the boxes by those of the tracks */
void det_tracks_show(struct det *d, struct det_boxes *b)
{
	int i;

	b->count = 0;
	for (i = 0; i < d->tracker.shown.count; i++) {
		const struct det_track *t = &d->tracker.shown.track[i];
		const struct det_view *v = &t->view[t->views - 1];
		struct det_box *box;

		if ((d->still.enable && !t->moving) || (d->strict.enable && t->checked && !t->confirmed))
			continue;
		box = det_box_add(b);
		box->x0 = v->x;
		box->y0 = v->y;
		box->x1 = v->width + v->x;
		box->y1 = v->height + v->y;
		box->score = v->score;
		box->label = v->label;
		box->id = t->id;
	}
}
