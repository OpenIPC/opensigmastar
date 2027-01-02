/*
 * The tracker in SigmaStar's library is made from ByteTrack (https://github.com/ifzhang/ByteTrack), its licence:
 *
 * MIT License
 *
 * Copyright (c) 2021 Yifu Zhang
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

/*
 * Tracker of the kind of ByteTrack: a Kalman filter per track, boxes and
 * tracks are matched in several rounds. Track numbers are counted over all
 * trackers of the process.
 */

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "algo_common.h"
#include "fr_internal.h"

#define SCORE_TRACK    0.45f
#define SCORE_HIGH     0.5f
#define FRAME_RATE     20
#define TRACK_BUFFER   12
#define REMOVED_KEPT   10
#define EDGE           12

#define STD_POSITION   0.05f
#define STD_VELOCITY   (1.0f / 70)

enum { TRACK_NEW, TRACK_TRACKED, TRACK_LOST, TRACK_REMOVED };
enum { X, Y, RATIO, HEIGHT, AXES };

/* Position, velocity and their covariance; the axes do not depend on each other */
struct axis {
	float p;
	float v;
	float pp;
	float pv;
	float vp;
	float vv;
};

struct track {
	int id;
	int state;
	int frame;
	int start;
	float score;
	float x;
	float y;
	float width;
	float height;
	float right;
	float bottom;
	struct fr_object found;
	struct axis axis[AXES];
};

struct tracks {
	struct track *t;
	int count;
	int size;
};

struct pool {
	struct track **t;
	int count;
};

struct fr_tracker {
	int frame;
	int lost_max;
	int width;
	int height;
	struct tracks tracked;
	struct tracks lost;
	struct tracks removed;
	struct fr_tracked *out;
};

typedef float (*cost_func)(const struct track *a, const struct track *b);

static int last_id;

static float minf(float a, float b)
{
	return a <= b ? a : b;
}

static float maxf(float a, float b)
{
	return a >= b ? a : b;
}

static float square(float v)
{
	return v * v;
}

static void tracks_add(struct tracks *l, const struct track *t)
{
	if (l->count == l->size) {
		l->size = l->size * 2 + 8;
		l->t = realloc(l->t, l->size * sizeof(*t));
	}
	l->t[l->count++] = *t;
}

static int tracks_have(const struct tracks *l, int id)
{
	int i;

	for (i = 0; i < l->count; i++) {
		if (l->t[i].id == id)
			return 1;
	}
	return 0;
}

/* Tracks of b with a number that a does not have yet */
static void tracks_join(struct tracks *a, const struct tracks *b)
{
	int i;

	for (i = 0; i < b->count; i++) {
		if (!tracks_have(a, b->t[i].id))
			tracks_add(a, &b->t[i]);
	}
}

static int by_id(const void *a, const void *b)
{
	return ((const struct track *)a)->id - ((const struct track *)b)->id;
}

/* What is left of a without the numbers of b, in the order of the numbers */
static void tracks_subtract(struct tracks *a, const struct tracks *b)
{
	struct tracks left = {0};
	int i;

	for (i = 0; i < a->count; i++) {
		if (!tracks_have(b, a->t[i].id) && !tracks_have(&left, a->t[i].id))
			tracks_add(&left, &a->t[i]);
	}
	if (left.count)
		qsort(left.t, left.count, sizeof(*left.t), by_id);
	free(a->t);
	*a = left;
}

static void axis_start(struct axis *a, float p, float std_p, float std_v)
{
	*a = (struct axis){.p = p, .pp = std_p * std_p, .vv = std_v * std_v};
}

static void axis_predict(struct axis *a, float std_p, float std_v)
{
	float pp = a->pp + a->vp;
	float pv = a->pv + a->vv;

	a->p += a->v;
	a->pp = pp + pv + std_p * std_p;
	a->pv = pv;
	a->vp = a->vp + a->vv;
	a->vv = a->vv + std_v * std_v;
}

static void axis_update(struct axis *a, float p, float std)
{
	float s = a->pp + std * std;
	float inverse = 1.0f / sqrtf(s);
	float gain_p = a->pp * inverse * inverse;
	float gain_v = a->vp * inverse * inverse;
	float diff = p - a->p;

	a->p += gain_p * diff;
	a->v += gain_v * diff;
	a->pp -= gain_p * s * gain_p;
	a->pv -= gain_p * s * gain_v;
	a->vp -= gain_v * s * gain_p;
	a->vv -= gain_v * s * gain_v;
}

static void track_edges(struct track *t)
{
	t->right = t->width + t->x;
	t->bottom = t->height + t->y;
}

static void track_place(struct track *t)
{
	t->height = t->axis[HEIGHT].p;
	t->width = t->axis[RATIO].p * t->height;
	t->x = t->axis[X].p - t->width * 0.5f;
	t->y = t->axis[Y].p - t->height * 0.5f;
	track_edges(t);
}

static void track_axes(const struct track *t, float *p)
{
	p[X] = t->x + t->width * 0.5f;
	p[Y] = t->y + t->height * 0.5f;
	p[RATIO] = t->width / t->height;
	p[HEIGHT] = t->height;
}

static void track_init(struct track *t, const struct fr_object *o)
{
	memset(t, 0, sizeof(*t));
	t->x = o->x;
	t->y = o->y;
	t->width = o->x + o->width - o->x;
	t->height = o->y + o->height - o->y;
	t->score = o->score;
	t->found = (struct fr_object){t->x, t->y, t->width, t->height, o->score};
	track_edges(t);
}

static void track_start(struct track *t, int frame)
{
	float height = t->height;
	float position = STD_POSITION * 2.5 * height;
	float velocity = STD_VELOCITY * 10.0f * height;
	float p[AXES];

	track_axes(t, p);
	axis_start(&t->axis[X], p[X], position, velocity);
	axis_start(&t->axis[Y], p[Y], position, velocity);
	axis_start(&t->axis[RATIO], p[RATIO], 0.01f, 1e-5f);
	axis_start(&t->axis[HEIGHT], p[HEIGHT], STD_POSITION * 5.0f * height, STD_VELOCITY * 5.0f * height);
	t->id = ++last_id;
	t->frame = frame;
	t->start = frame;
	t->state = TRACK_TRACKED;
}

static void track_predict(struct track *t)
{
	float height = t->axis[HEIGHT].p;
	float position = height * STD_POSITION;
	float velocity = height * STD_VELOCITY;

	if (t->state != TRACK_TRACKED)
		t->axis[HEIGHT].v = 0.0f;
	axis_predict(&t->axis[X], position, velocity);
	axis_predict(&t->axis[Y], position, velocity);
	axis_predict(&t->axis[RATIO], 0.01f, 1e-5f);
	axis_predict(&t->axis[HEIGHT], position, STD_VELOCITY * 0.5f * height);
	track_place(t);
}

static void track_update(struct track *t, const struct track *found, int frame)
{
	float height = t->axis[HEIGHT].p;
	float position = STD_POSITION * height;
	float p[AXES];

	track_axes(found, p);
	axis_update(&t->axis[X], p[X], position);
	axis_update(&t->axis[Y], p[Y], position);
	axis_update(&t->axis[RATIO], p[RATIO], 0.1f);
	axis_update(&t->axis[HEIGHT], p[HEIGHT], STD_POSITION * 0.5f * height);
	t->state = TRACK_TRACKED;
	track_place(t);
	t->frame = frame;
	t->score = found->score;
	t->found = found->found;
}

static float track_area(const struct track *t)
{
	return (t->right - t->x + 1.0f) * (t->bottom - t->y + 1.0f);
}

/* 1 - overlap, and more the further apart the centres are */
static float overlap_cost(const struct track *a, const struct track *b)
{
	float width = maxf(minf(a->right, b->right) - maxf(a->x, b->x) + 1.0f, 0.0f);
	float height = maxf(minf(a->bottom, b->bottom) - maxf(a->y, b->y) + 1.0f, 0.0f);
	float common = width * height;
	float value = common / (track_area(b) + track_area(a) - common);
	float all_width = maxf(a->right, b->right) - minf(a->x, b->x);
	float all_height = maxf(a->bottom, b->bottom) - minf(a->y, b->y);
	float diagonal = square(all_height) + square(all_width);
	float distance = square(a->bottom + a->y - b->y - b->bottom) + square(a->x + a->right - b->x - b->right);

	value -= distance * 0.25f / (float)(diagonal + 1e-7);
	return 1.0f - value;
}

/* 1 - the part of the common frame that the two boxes fill */
static float enclose_cost(const struct track *a, const struct track *b)
{
	float width = maxf(a->right, b->right) - minf(a->x, b->x) + 1.0f;
	float height = maxf(a->bottom, b->bottom) - minf(a->y, b->y) + 1.0f;

	return 1.0f - (track_area(b) + track_area(a)) / (width * height);
}

/* The found box of each track or -1; the costs are padded so that leaving a pair out costs the limit */
static void tracks_assign(const struct pool *a, const struct tracks *b, float limit, cost_func cost, int *match)
{
	int rows = a->count;
	int cols = b->count;
	int n = rows + cols;
	double *matrix;
	int *x;
	int i, j;

	for (i = 0; i < rows; i++)
		match[i] = -1;
	if (!rows || !cols)
		return;
	matrix = malloc(n * n * sizeof(*matrix));
	x = malloc(2 * n * sizeof(*x));
	for (i = 0; i < n; i++) {
		for (j = 0; j < n; j++) {
			double *c = &matrix[i * n + j];

			if (i < rows && j < cols)
				*c = cost(a->t[i], &b->t[j]);
			else
				*c = i >= rows && j >= cols ? 0.0f : limit * 0.5f;
		}
	}
	if (fr_lapjv(n, matrix, x, x + n)) {
		puts("Calculate Wrong!");
		exit(0);
	}
	for (i = 0; i < rows; i++)
		match[i] = x[i] < cols ? x[i] : -1;
	free(matrix);
	free(x);
}

/* Matched tracks go to the active or, when they were lost, to the found list; the rest stays */
static void matches_apply(struct fr_tracker *tr, struct pool *a, struct tracks *b, const int *match,
			  struct tracks *active, struct tracks *found_again)
{
	char used[b->count + 1];
	int count = 0;
	int i;

	memset(used, 0, sizeof(used));
	for (i = 0; i < a->count; i++) {
		struct track *t = a->t[i];
		struct tracks *list = t->state == TRACK_TRACKED ? active : found_again;

		if (match[i] < 0) {
			a->t[count++] = t;
			continue;
		}
		used[match[i]] = 1;
		track_update(t, &b->t[match[i]], tr->frame);
		tracks_add(list, t);
	}
	a->count = count;
	count = 0;
	for (i = 0; i < b->count; i++) {
		if (!used[i])
			b->t[count++] = b->t[i];
	}
	b->count = count;
}

static void tracks_match(struct fr_tracker *tr, struct pool *a, struct tracks *b, float limit, cost_func cost,
			 struct tracks *active, struct tracks *found_again)
{
	int match[a->count + 1];

	tracks_assign(a, b, limit, cost, match);
	matches_apply(tr, a, b, match, active, found_again);
}

/* How far two boxes are apart: the gap between them and the height difference by the distance of the centres */
static float side_distance(const struct track *t, const struct track *found)
{
	float right = found->x + found->width;
	float bottom = found->y + found->height;
	float gap = maxf(found->x, t->x) - minf(right, t->x + t->width);
	float dx = fabsf((found->x + right) * 0.5f - t->x - t->width * 0.5f);
	float dy = fabsf((found->y + bottom) * 0.5f - t->y - t->height * 0.5f);

	return (float)((gap < 0.0f ? 0.0 : gap) + dy * 0.25) / (float)(dx + 1e-6);
}

/* The space between a track and a box beside it is taken by an active track */
static int gap_filled(const struct track *t, const struct track *found, const struct tracks *active)
{
	float right = t->x + t->width;
	float found_right = found->x + found->width;
	float to = maxf(t->x, found->x);
	float from = minf(right, found_right);
	float y = (t->y + t->height + t->y) * 0.5f;
	float found_y = (found->y + found->height + found->y) * 0.5f;
	int filled = 0;
	int i;

	if (from >= to)
		return 0;
	for (i = 0; i < active->count; i++) {
		const struct track *a = &active->t[i];
		float top = a->y - a->height * 0.2;
		float bottom = a->y + a->height * 1.2;
		float distance, start, end;

		if (y <= top || y >= bottom || found_y <= top || found_y >= bottom)
			continue;
		distance = fabsf((t->x + right) * 0.5f - (found->x + found_right) * 0.5f);
		start = minf(maxf(a->x, from), to);
		end = maxf(minf(a->x + a->width, to), from);
		distance = (to - from - (end - start)) / (float)(distance + 1e-6);
		if (distance < 0.25f)
			filled = 1;
	}
	return filled;
}

static int covered(const struct track *t, const struct tracks *active)
{
	int i;

	for (i = 0; i < active->count; i++) {
		const struct track *a = &active->t[i];
		float width = minf(t->x + t->width, a->x + a->width) - maxf(t->x, a->x);
		float height = minf(t->y + t->height, a->y + a->height) - maxf(t->y, a->y);

		if (width >= 0.0f && height >= 0.0f && width * height > 1.0f)
			return 1;
	}
	return 0;
}

/* A track that others hide: match it with a box that comes out beside it */
static void hidden_match(struct fr_tracker *tr, struct pool *a, struct tracks *b, struct tracks *active,
			 struct tracks *found_again)
{
	struct tracks seen = {0};
	int match[a->count + 1];
	int beside[a->count + 1];
	float ratio[a->count + 1];
	int i, k;

	for (i = 0; i < a->count; i++)
		match[i] = beside[i] = -1;
	for (i = 0; i < active->count; i++)
		tracks_add(&seen, &active->t[i]);
	for (i = 0; i < found_again->count; i++)
		tracks_add(&seen, &found_again->t[i]);
	for (k = 0; seen.count && k < b->count; k++) {
		float best = 100.0f;
		int track = -1;

		for (i = 0; i < a->count; i++) {
			float distance = side_distance(a->t[i], &b->t[k]);

			if (distance < best) {
				best = distance;
				track = i;
			}
		}
		if (track < 0)
			continue;
		if (best < 0.15) {
			if (match[track] < 0 || best < ratio[track]) {
				match[track] = k;
				ratio[track] = best;
			}
		} else if (beside[track] < 0) {
			beside[track] = k;
		}
	}
	for (i = 0; i < a->count; i++) {
		if (beside[i] >= 0 && match[i] < 0 && gap_filled(a->t[i], &b->t[beside[i]], &seen))
			match[i] = beside[i];
		if (match[i] >= 0 && !covered(a->t[i], &seen) && !covered(&b->t[match[i]], &seen))
			match[i] = -1;
	}
	matches_apply(tr, a, b, match, active, found_again);
	free(seen.t);
}

/* Lost tracks end after a while, at the edge of the picture sooner */
static int track_ended(const struct fr_tracker *tr, const struct track *t)
{
	int age = tr->frame - t->frame;

	if (age > tr->lost_max)
		return 1;
	if (age <= tr->lost_max / 4 || age >= tr->lost_max)
		return 0;
	return (int)t->x <= EDGE || (int)t->y <= EDGE || (int)(t->x + t->width) >= tr->width - EDGE ||
	       (int)(t->y + t->height) >= tr->height - EDGE;
}

/* The oldest go; the place moves on with every one taken out, behind the end the last one goes */
static void removed_trim(struct tracks *l)
{
	int extra = l->count - REMOVED_KEPT;
	int i;

	for (i = 0; i < extra; i++) {
		l->count--;
		if (i < l->count)
			memmove(&l->t[i], &l->t[i + 1], (l->count - i) * sizeof(*l->t));
	}
}

/* Of a tracked and a lost track in the same place the older one stays */
static void doubles_remove(struct tracks *a, struct tracks *b)
{
	char drop_a[a->count + 1];
	char drop_b[b->count + 1];
	int count;
	int i, j;

	memset(drop_a, 0, sizeof(drop_a));
	memset(drop_b, 0, sizeof(drop_b));
	for (i = 0; i < a->count; i++) {
		for (j = 0; j < b->count; j++) {
			const struct track *p = &a->t[i];
			const struct track *q = &b->t[j];

			if (!(overlap_cost(p, q) < 0.15))
				continue;
			if (p->frame - p->start > q->frame - q->start)
				drop_b[j] = 1;
			else
				drop_a[i] = 1;
		}
	}
	for (i = 0, count = 0; i < a->count; i++) {
		if (!drop_a[i])
			a->t[count++] = a->t[i];
	}
	a->count = count;
	for (i = 0, count = 0; i < b->count; i++) {
		if (!drop_b[i])
			b->t[count++] = b->t[i];
	}
	b->count = count;
}

static void track_lose(struct track *t, struct tracks *lost)
{
	t->state = TRACK_LOST;
	tracks_add(lost, t);
}

int fr_tracker_update(struct fr_tracker *tr, const struct fr_object *object, int objects, struct fr_tracked **out)
{
	struct tracks high = {0}, low = {0}, active = {0}, found_again = {0}, lost = {0}, removed = {0};
	struct track *place[2 * (tr->tracked.count + tr->lost.count) + 1];
	struct pool sure = {place, 0};
	struct pool unsure = {place + tr->tracked.count + tr->lost.count, 0};
	struct track t;
	int count;
	int i;

	tr->frame++;
	for (i = 0; i < objects; i++) {
		track_init(&t, &object[i]);
		tracks_add(t.score >= SCORE_TRACK ? &high : &low, &t);
	}
	for (i = 0; i < tr->tracked.count + tr->lost.count; i++) {
		struct track *p = &tr->tracked.t[i];
		struct pool *pool;

		if (i >= tr->tracked.count) {
			p = &tr->lost.t[i - tr->tracked.count];
			if (tracks_have(&tr->tracked, p->id))
				continue;
		}
		pool = p->score < SCORE_HIGH || p->state == TRACK_LOST ? &unsure : &sure;
		pool->t[pool->count++] = p;
	}
	for (i = 0; i < sure.count; i++)
		track_predict(sure.t[i]);
	for (i = 0; i < unsure.count; i++)
		track_predict(unsure.t[i]);

	tracks_match(tr, &sure, &high, 0.9f, overlap_cost, &active, &found_again);
	tracks_match(tr, &unsure, &high, 0.98f, overlap_cost, &active, &found_again);
	for (i = 0; i < unsure.count; i++)
		sure.t[sure.count++] = unsure.t[i];
	hidden_match(tr, &sure, &high, &active, &found_again);
	for (i = 0, count = 0; i < sure.count; i++) {
		if (sure.t[i]->state == TRACK_TRACKED)
			sure.t[count++] = sure.t[i];
	}
	sure.count = count;

	tracks_match(tr, &sure, &low, 0.85f, overlap_cost, &active, &found_again);
	for (i = 0, count = 0; i < sure.count; i++) {
		if (sure.t[i]->score < SCORE_HIGH)
			track_lose(sure.t[i], &lost);
		else
			sure.t[count++] = sure.t[i];
	}
	sure.count = count;
	tracks_match(tr, &sure, &high, 0.45f, enclose_cost, &active, &found_again);
	for (i = 0; i < sure.count; i++)
		track_lose(sure.t[i], &lost);
	for (i = 0; i < high.count; i++) {
		if (high.t[i].score >= SCORE_HIGH) {
			track_start(&high.t[i], tr->frame);
			tracks_add(&active, &high.t[i]);
		}
	}

	for (i = 0; i < tr->lost.count; i++) {
		if (track_ended(tr, &tr->lost.t[i])) {
			tr->lost.t[i].state = TRACK_REMOVED;
			tracks_add(&removed, &tr->lost.t[i]);
		}
	}
	for (i = 0, count = 0; i < tr->tracked.count; i++) {
		if (tr->tracked.t[i].state == TRACK_TRACKED)
			tr->tracked.t[count++] = tr->tracked.t[i];
	}
	tr->tracked.count = count;
	tracks_join(&tr->tracked, &active);
	tracks_join(&tr->tracked, &found_again);
	tracks_subtract(&tr->lost, &tr->tracked);
	for (i = 0; i < lost.count; i++)
		tracks_add(&tr->lost, &lost.t[i]);
	tracks_subtract(&tr->lost, &tr->removed);
	for (i = 0; i < removed.count; i++)
		tracks_add(&tr->removed, &removed.t[i]);
	removed_trim(&tr->removed);
	doubles_remove(&tr->tracked, &tr->lost);

	free(high.t);
	free(low.t);
	free(active.t);
	free(found_again.t);
	free(lost.t);
	free(removed.t);
	free(tr->out);
	tr->out = malloc((tr->tracked.count + 1) * sizeof(*tr->out));
	for (i = 0; i < tr->tracked.count; i++)
		tr->out[i] = (struct fr_tracked){tr->tracked.t[i].id, tr->tracked.t[i].found};
	*out = tr->out;
	return tr->tracked.count;
}

struct fr_tracker *fr_tracker_create(int width, int height)
{
	struct fr_tracker *t = calloc(1, sizeof(*t));

	t->lost_max = FRAME_RATE / 30.0 * TRACK_BUFFER;
	t->width = width;
	t->height = height;
	return t;
}

void fr_tracker_free(struct fr_tracker *t)
{
	if (!t)
		return;
	free(t->tracked.t);
	free(t->lost.t);
	free(t->removed.t);
	free(t->out);
	free(t);
}
