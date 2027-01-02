/*
 * After AudioCompress, whose notice is:
 *
 *  Compressor logic
 *
 *  (c)2002-2007 busybee (http://beesbuzz.biz/
 *  Licensed under the terms of the LGPL. See the file COPYING for details.
 *
 * COPYING there is the GNU Lesser General Public License, version 2.1.
 */
#include <stdlib.h>

#include "se.h"

#define GAIN_ONE 1024
#define GAIN_LIMIT (32 * GAIN_ONE)
#define SAMPLE_MAX 32767
#define SAMPLE_MIN (-32768)

/* Raises quiet sound to a target peak. The gain follows the highest peak of the last frames, all gains are in 1/1024. */
struct se_level {
	int target;
	int smooth;
	int peak[SE_LEVEL_HISTORY];
	int gain;
	unsigned int slot;
};

struct se_level *se_level_init(int target, int smooth)
{
	struct se_level *l = calloc(1, sizeof(*l));

	if (l) {
		l->target = target;
		l->smooth = smooth;
	}
	return l;
}

void se_level_free(struct se_level *l)
{
	free(l);
}

static short amplify(int sample, int gain)
{
	sample = sample * gain >> 10;
	if (sample > SAMPLE_MAX)
		return SAMPLE_MAX;
	return sample < SAMPLE_MIN ? SAMPLE_MIN : sample;
}

/* Highest sample of the frame or of the frames before; *where is its place, 0 if it is an older one */
static int find_peak(struct se_level *l, const short *data, int count, int *where)
{
	int peak = 1;
	int i;

	*where = 0;
	for (i = 0; i < count; i++) {
		if (abs(data[i]) > peak) {
			peak = abs(data[i]);
			*where = i;
		}
	}
	l->peak[l->slot] = peak;
	for (i = 0; i < SE_LEVEL_HISTORY; i++) {
		if (l->peak[i] > peak) {
			peak = l->peak[i];
			*where = 0;
		}
	}
	return peak;
}

void se_level_run(struct se_level *l, short *data, int count)
{
	int from = l->gain;
	int steps = count;
	int where;
	int peak;
	int step;
	int to;
	int i;

	l->slot = (l->slot + 1) % SE_LEVEL_HISTORY;
	peak = find_peak(l, data, count, &where);
	to = (from * ((1 << l->smooth) - 1) + l->target * GAIN_ONE / peak) >> l->smooth;
	if (to > GAIN_LIMIT)
		to = GAIN_LIMIT;
	if (to < GAIN_ONE)
		to = GAIN_ONE;
	if (peak * to >> 10 > SAMPLE_MAX) {
		to = SAMPLE_MAX * GAIN_ONE / peak;
		steps = where;
	}
	l->gain = to;
	if (!steps)
		steps = 1;
	if (!from)
		from = GAIN_ONE;
	step = (to - from) / steps;
	for (i = 0; i < count; i++) {
		data[i] = amplify(data[i], from);
		from = i < steps ? from + step : to;
	}
}
