#include <stdlib.h>
#include <string.h>

#include "sed_internal.h"

void sed_history_clear(struct sed *s)
{
	uint32_t i;

	for (i = 0; i < s->history_count; i++)
		free(s->history[i]);
	free(s->history);
	s->history = NULL;
	s->history_count = 0;
	s->history_size = 0;
}

static int history_add(struct sed *s)
{
	uint32_t size = s->score.count * sizeof(float);
	float **history, *copy;

	if (s->history_count == s->history_size) {
		history = realloc(s->history, (s->history_size * 2 + 2) * sizeof(*history));
		if (!history)
			return -1;
		s->history = history;
		s->history_size = s->history_size * 2 + 2;
	}
	copy = malloc(size);
	if (!copy)
		return -1;
	memcpy(copy, s->score.v, size);
	s->history[s->history_count++] = copy;
	return 0;
}

static int scores_resize(struct sed_scores *s, uint32_t count)
{
	float *v;

	if (count > s->count) {
		v = realloc(s->v, count * sizeof(float));
		if (!v)
			return -1;
		memset(v + s->count, 0, (count - s->count) * sizeof(float));
		s->v = v;
	}
	s->count = count;
	return 0;
}

static uint32_t best(const struct sed_scores *s)
{
	uint32_t i, index = 0;
	float max = 0;

	for (i = 1; i < s->count; i++)
		if (s->v[i] >= max) {
			max = s->v[i];
			index = i;
		}
	return index;
}

/* SigmaStar's library compares a class after the second with the bytes behind its two thresholds, which are close to 0 */
static int is_event(const struct sed *s, const struct sed_scores *from, uint32_t index)
{
	return index && from->v[index] >= (index <= SED_MAX_EVENT_NUM ? s->threshold[index - 1] : 0);
}

static int detect(struct sed *s)
{
	float peak = -1, *out = NULL;
	uint32_t i, count = ~0u;

	for (i = 0; i < SED_BLOCKS; i++)
		if (s->peak[i] > peak)
			peak = s->peak[i];
	if (peak == 0)
		memset(s->input, 0, sizeof(s->input));
	else
		for (i = 0; i < SED_SAMPLES; i++)
			s->input[i] = (float)(s->pcm[i] * 0.95 / peak);

	sed_ipu_run(s->ipu, 0, s->input, sizeof(s->input), &out, &count);
	if (count != s->score.count && (scores_resize(&s->score, count) || scores_resize(&s->smoothed, count) ||
					scores_resize(&s->sum, count)))
		return -1;
	memcpy(s->score.v, out, count * sizeof(float));
	s->runs++;
	return 0;
}

static void smooth(struct sed *s)
{
	uint32_t i, index;
	int start;
	double scale;

	SED_DBG(238, "smooth ENTER\n");
	start = (uint32_t)(s->runs + 1) - s->smooth_length;
	if (s->runs + 1 == (uint64_t)s->smooth_length)
		start = 1;
	if (s->runs > (uint64_t)s->smooth_length && s->history_count) {
		for (i = 0; i < s->sum.count; i++)
			s->sum.v[i] -= s->history[0][i];
		free(s->history[0]);
		s->history_count--;
		memmove(s->history, s->history + 1, s->history_count * sizeof(*s->history));
	}
	if (history_add(s))
		return;
	for (i = 0; i < s->sum.count; i++)
		s->sum.v[i] += s->score.v[i];

	scale = 1.0 / (double)(s->runs + 1 - (uint64_t)start);
	for (i = 0; i < s->score.count; i++)
		s->smoothed.v[i] = (float)(s->sum.v[i] * scale);

	index = best(&s->smoothed);
	SED_DBG(259, "class:[%d] score:[%f]\n", index, s->score.v[index]);
	if (index == 2 && s->smoothed.v[2] < s->score.v[1])
		index = 1;
	s->result = is_event(s, &s->smoothed, index) ? index : 0;
	SED_DBG(299, "smooth LEAVE\n");
}

static void print_scores(const char *name, const struct sed_scores *from)
{
	uint32_t i;

	printf("%s", name);
	for (i = 0; i < from->count; i++)
		printf("%g ", from->v[i]);
	printf("\n");
	fflush(stdout);
}

void sed_process(struct sed *s)
{
	uint32_t index;
	int seconds;

	if (detect(s))
		return;
	index = best(&s->score);
	s->result = is_event(s, &s->score, index) ? index : 0;
	if (s->mode == IAA_ROBUST_MODE && s->smooth_length)
		smooth(s);
	if (!s->result)
		return;

	seconds = (int)((float)s->blocks * (float)SED_BLOCK / (float)s->init.sampleRate);
	SED_INFO(343, "time:%d:%02d\n", seconds / 60, seconds % 60);
	if (!g_sed_flag)
		return;
	if (s->mode == IAA_SENSTITVE_MODE)
		print_scores("event score: ", &s->score);
	else
		print_scores("event smooth score: ", &s->smoothed);
}
