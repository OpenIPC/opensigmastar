#include <math.h>

#include "hgr_internal.h"

/*
 * Points of a hand: 0 the wrist, 1..4 the thumb, then four for each finger
 * from the knuckle to the tip.
 */
enum {
	THUMB = 1,
	INDEX = 5,
	MIDDLE = 9,
	RING = 13,
	LITTLE = 17,
};

struct finger {
	HgrPoint_t p[4];
	float straight;
};

/* Square of the correlation of x and y of the four points */
static float finger_straight(const HgrPoint_t *p)
{
	float x = p[3].x + (p[2].x + (p[1].x + (p[0].x + 0.0f)));
	float y = p[3].y + (p[2].y + (p[1].y + (p[0].y + 0.0f)));
	float xy = 0.0f, xx = 0.0f, yy = 0.0f;
	float r;
	int i;

	x *= 0.25f;
	y *= 0.25f;
	for (i = 0; i < 4; i++) {
		float dx = p[i].x - x;
		float dy = p[i].y - y;

		xx += dx * dx;
		yy += dy * dy;
		xy += dx * dy;
	}
	r = sqrtf(xx) * sqrtf(yy);
	r = r == 0.0f ? 1.0f : xy / r;
	return r * r;
}

static struct finger finger_get(const HgrPoint_t *p)
{
	struct finger f;
	int i;

	for (i = 0; i < 4; i++)
		f.p[i] = p[i];
	f.straight = finger_straight(p);
	return f;
}

/* How far apart the ends of two fingers are, against their knuckles */
static float finger_gap(const struct finger *a, const struct finger *b)
{
	float tip_x = fabsf(a->p[3].x - b->p[3].x);
	float mid_x = fabsf(a->p[2].x - b->p[2].x);
	float tip_y = fabsf(a->p[3].y - b->p[3].y);
	float mid_y = fabsf(a->p[2].y - b->p[2].y);
	float gap;

	if (mid_x < tip_x)
		tip_x = mid_x;
	if (tip_y > mid_y)
		tip_y = mid_y;
	gap = (double)tip_x + (double)tip_y * 0.25;
	return gap / (float)((double)fabsf(a->p[0].x - b->p[0].x) + 1e-7);
}

static float distance(const HgrPoint_t *a, const HgrPoint_t *b)
{
	float dx = a->x - b->x;
	float dy = a->y - b->y;

	return sqrtf(dy * dy + dx * dx);
}

static float ratio(float a, float b, double add)
{
	return (double)a / ((double)b + add);
}

/* Puts the outer half of a finger onto its knuckle */
static void finger_bend(HgrPoint_t *p)
{
	p[2] = p[0];
	p[3] = p[0];
}

/* Whether the end of the finger is above its middle and that above its lower part, by the given part of its length */
static int finger_up(const HgrPoint_t *p, double part)
{
	float step = (double)fabsf(p[1].y - p[0].y) * part;

	return p[2].y < p[1].y - step && p[3].y < p[2].y - step;
}

static int index_up(const HgrPoint_t *p)
{
	float step = (double)fabsf(p[1].y - p[0].y) * 0.35;

	return p[2].y < p[1].y - step && p[2].y > p[3].y;
}

static int hand_upright(const HgrPoint_t *p, const HgrBbox_t *box)
{
	double part = (double)box->width * 0.1;
	int up = p[0].y > p[MIDDLE + 3].y && p[0].y > p[LITTLE + 3].y && fabsf(p[INDEX].x - p[LITTLE].x) > part;

	if (p[0].x < (double)box->x + part && p[0].y < (double)box->y + (double)box->height * 0.1)
		up = 1;
	return up;
}

static int index_folded(const HgrPoint_t *p)
{
	return p[RING + 2].y < p[RING + 1].y && p[RING + 2].y > p[RING + 3].y && p[LITTLE + 2].y < p[LITTLE].y &&
	       p[LITTLE + 2].y > p[LITTLE + 3].y;
}

void hgr_gesture(HgrPoint_t *p, const HgrBbox_t *box, struct hgr_view *view)
{
	struct finger index = finger_get(&p[INDEX]);
	struct finger middle = finger_get(&p[MIDDLE]);
	struct finger ring = finger_get(&p[RING]);
	struct finger little = finger_get(&p[LITTLE]);
	float palm = distance(&p[MIDDLE], &p[LITTLE]);
	float tips = distance(&p[MIDDLE + 3], &p[LITTLE + 3]);
	float index_end = distance(&p[INDEX + 2], &p[INDEX + 3]);
	float index_mid = distance(&p[INDEX + 2], &p[INDEX + 1]);
	float index_low = distance(&p[INDEX], &p[INDEX + 1]);
	float spread = ratio(tips, palm, 1e-6);
	float spread_x = ratio(fabsf(p[MIDDLE + 3].x - p[LITTLE + 3].x), fabsf(p[MIDDLE].x - p[LITTLE].x), 1e-6);
	float index_bend = ratio(index_mid, index_low, 1e-7);
	float knuckles = fabsf(p[INDEX].x - p[LITTLE].x);
	float tips_x = fabsf(p[INDEX + 3].x - p[LITTLE + 3].x);
	int upright = hand_upright(p, box);
	int thumb_side, thumb_out, index_ok, middle_ok, ring_ok, little_ok, middle_top;
	float gap, gap_x;
	int check;

	gap = finger_gap(&index, &middle);
	if (gap < 0.38 && spread_x > 1.1f) {
		check = 2;
		if (index.straight < middle.straight || (spread > 1.55 && gap < 0.55))
			check = 1;
	} else {
		check = spread > 1.55 && gap < 0.55;
	}
	if (check)
		finger_bend(&p[check == 1 && index_folded(p) ? INDEX : MIDDLE]);
	if (finger_gap(&index, &little) < 0.35)
		finger_bend(&p[index.straight < little.straight ? INDEX : LITTLE]);
	if (finger_gap(&middle, &ring) < 0.35)
		finger_bend(&p[middle.straight < ring.straight ? MIDDLE : RING]);

	gap_x = fabsf(p[INDEX + 3].x - p[MIDDLE + 3].x);
	if (fabsf(p[MIDDLE + 3].x - p[RING + 3].x) <= gap_x)
		gap_x = fabsf(p[MIDDLE + 3].x - p[RING + 3].x);
	if (p[INDEX].x > p[LITTLE].x)
		thumb_side = p[THUMB + 2].x > p[THUMB + 1].x && p[THUMB + 3].x > p[THUMB + 1].x;
	else
		thumb_side = p[THUMB + 2].x < p[THUMB + 1].x && p[THUMB + 3].x < p[THUMB + 1].x;
	thumb_out = thumb_side || (p[THUMB + 2].y < p[THUMB + 1].y && p[THUMB + 3].y < p[THUMB + 2].y);
	index_ok = upright && index_up(&p[INDEX]);
	middle_ok = upright && finger_up(&p[MIDDLE], 0.3);
	ring_ok = upright && finger_up(&p[RING], 0.3);
	little_ok = upright && finger_up(&p[LITTLE], 0.1);
	middle_top = p[MIDDLE + 3].y < p[INDEX + 3].y && p[MIDDLE + 3].y < p[RING + 3].y;

	if (thumb_out && middle_ok && index_ok && ring_ok && little_ok) {
		view->stop = ratio(tips_x, knuckles, 1e-6) < 1.4 &&
			     ratio(gap_x, fabsf(p[MIDDLE].x - p[RING].x), 1e-5) < 1.4 && spread_x < 1.45 &&
			     ratio(fabsf(p[INDEX + 2].x - p[MIDDLE + 2].x), fabsf(p[MIDDLE + 2].x - p[RING + 2].x),
				   1e-7) > 0.55 &&
			     middle_top && index_bend < 3.5f;
	} else if (thumb_side && index_ok && !(middle_ok && index_ok)) {
		view->l_sign = !ring_ok && !little_ok;
	} else {
		view->yes = index_ok && !thumb_side && middle_ok && !ring_ok && !little_ok;
	}
	if (!(spread > 1.9 && ratio(index_end, index_mid, 1e-6) < 0.51) && index_bend <= 3.5f)
		middle_ok = middle_ok && !index_ok;
	if (middle_ok && ring_ok && little_ok && spread > 1.35) {
		view->ok = 1;
		view->stop = 0;
	}
}
