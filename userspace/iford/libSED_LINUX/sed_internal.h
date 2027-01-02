#ifndef SED_INTERNAL_H
#define SED_INTERNAL_H

#include <stdint.h>
#include <stdio.h>

#include "AudioSedProcess.h"

#define SED_BLOCK        256
#define SED_BLOCKS       128
#define SED_SAMPLES      (SED_BLOCK * SED_BLOCKS)
#define SED_RUN_BLOCKS   64
#define SED_BUFFER_SIZE  0x40280

struct sed_scores {
	float *v;
	uint32_t count;
};

struct sed {
	AudioSedInit_t init;
	char *model_path;
	int result;
	uint64_t blocks;
	uint64_t runs;
	AudioSedMode_e mode;
	int smooth_length;
	float vad_threshold;
	float threshold[SED_MAX_EVENT_NUM];
	void *ipu;
	struct sed_scores score;
	struct sed_scores smoothed;
	struct sed_scores sum;
	float **history;
	uint32_t history_count;
	uint32_t history_size;
	float peak[SED_BLOCKS];
	float pcm[SED_SAMPLES];
	float input[SED_SAMPLES];
};

#pragma GCC visibility push(hidden)

extern int g_sed_flag;

void sed_log_prefix(const char *level, int line);

#define SED_LOG(level, line, ...) (sed_log_prefix("DLA_" level ":", line), printf(__VA_ARGS__))
#define SED_ERR(line, ...) SED_LOG("ERROR", line, __VA_ARGS__)
#define SED_WARN(line, ...) SED_LOG("WARN", line, __VA_ARGS__)
#define SED_INFO(line, ...) do { if (g_sed_flag > 1) SED_LOG("INFO", line, __VA_ARGS__); } while (0)
#define SED_DBG(line, ...) do { if (g_sed_flag > 2) SED_LOG("DEBUG", line, __VA_ARGS__); } while (0)

void sed_history_clear(struct sed *s);
void sed_process(struct sed *s);

void *sed_ipu_init(const char *path, int max_size, int has_device);
void sed_ipu_run(void *model, uint32_t index, const void *data, int size, float **out, uint32_t *count);
void sed_ipu_free(void *model, int has_device);

#pragma GCC visibility pop

#endif
