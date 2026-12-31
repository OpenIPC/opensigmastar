#include <stdlib.h>
#include <string.h>

#include "hgr_internal.h"

#define TRACK_OVERLAP  0.35
#define TRACK_VIEWS    3
#define TRACK_MISSES   3
#define TRACK_IDS      10000

void hgr_tracks_clear(struct hgr *h)
{
	int i;

	for (i = 0; i < h->tracks; i++)
		free(h->track[i].view);
	free(h->track);
	h->track = NULL;
	h->tracks = 0;
}

static int min(int a, int b)
{
	return a < b ? a : b;
}

static int max(int a, int b)
{
	return a > b ? a : b;
}

/* Common area as part of the smaller box */
static float box_overlap(const HgrBbox_t *a, const HgrBbox_t *b)
{
	int w = min(a->x + a->width, b->x + b->width) - max(a->x, b->x);
	int h = min(a->y + a->height, b->y + b->height) - max(a->y, b->y);
	int area = min(a->width * a->height, b->width * b->height);
	double div = 1e-6;

	if (area >= 0)
		div += (float)area;
	return (float)(max(w, 0) * max(h, 0)) / div;
}

static int id_listed(const int *list, int count, int id)
{
	int i;

	for (i = 0; i < count; i++) {
		if (list[i] == id)
			return 1;
	}
	return 0;
}

/* The track that covers the box best, better than *overlap */
struct hgr_track *hgr_track_find(struct hgr *h, const HgrBbox_t *box, const int *skip, int skips, float *overlap)
{
	struct hgr_track *best = NULL;
	int i;

	for (i = 0; i < h->tracks; i++) {
		struct hgr_track *t = &h->track[i];
		float cover;

		if (id_listed(skip, skips, t->id))
			continue;
		cover = box_overlap(box, &t->view[t->views - 1].box);
		if (cover > *overlap) {
			*overlap = cover;
			best = t;
		}
	}
	return best;
}

static void track_view_add(struct hgr_track *t, const HgrBbox_t *box)
{
	struct hgr_view view = {.box = *box};

	if (t->views == TRACK_VIEWS) {
		memmove(t->view, t->view + 1, (TRACK_VIEWS - 1) * sizeof(view));
		t->views--;
	}
	t->view[t->views++] = view;
	t->missed = 0;
}

static void track_add(struct hgr *h, const HgrBbox_t *box)
{
	struct hgr_track *t;

	h->track = realloc(h->track, (h->tracks + 1) * sizeof(*t));
	t = &h->track[h->tracks++];
	memset(t, 0, sizeof(*t));
	t->view = malloc(TRACK_VIEWS * sizeof(*t->view));
	t->id = h->next_id;
	h->next_id = (h->next_id + 1) % TRACK_IDS;
	track_view_add(t, box);
}

/*
 * A box without a track gets a new one, but it is the nearest old track that
 * is noted as seen then, so the new one starts with a miss.
 */
void hgr_tracks_update(struct hgr *h, const HgrBbox_t *box, int count)
{
	int *seen;
	int seens = 0;
	int i;

	if (!h->tracks) {
		for (i = 0; i < count; i++)
			track_add(h, &box[i]);
		return;
	}
	seen = count > 0 ? malloc(count * sizeof(*seen)) : NULL;
	for (i = 0; i < count; i++) {
		float overlap = 0.0f;
		struct hgr_track *t = hgr_track_find(h, &box[i], seen, seens, &overlap);

		if (t)
			seen[seens++] = t->id;
		if (overlap > TRACK_OVERLAP)
			track_view_add(t, &box[i]);
		else
			track_add(h, &box[i]);
	}
	for (i = 0; i < h->tracks;) {
		struct hgr_track *t = &h->track[i];

		if (id_listed(seen, seens, t->id) || ++t->missed < TRACK_MISSES) {
			i++;
			continue;
		}
		free(t->view);
		h->tracks--;
		memmove(t, t + 1, (h->tracks - i) * sizeof(*t));
	}
	free(seen);
}
