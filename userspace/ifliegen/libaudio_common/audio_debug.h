#ifndef __AUDIO_DEBUG_H__
#define __AUDIO_DEBUG_H__

#include "audio_common.h"
#include "audio_json.h"

#define AUDIO_DEBUG_PATH 40

struct audio_debug
{
    int  dump;
    char path[AUDIO_DEBUG_PATH + 1];
    int  bypass;
};

#pragma GCC visibility push(hidden)

void  audio_debug_init(struct audio_debug *debug);
int   audio_debug_dump(const struct audio_debug *debug, const char *variable);
int   audio_debug_directory(const struct audio_debug *debug, char *directory);
FILE *audio_debug_open(const char *directory, const char *signal, int id);
void  audio_debug_get(struct audio_debug *debug, const cJSON *json, const char *dump_name, const char *bypass_name);
int   audio_debug_read(struct audio_debug *debug, const char *module, char *buffer, const char *path,
                       unsigned int size, const char *dump_name, const char *bypass_name);

#pragma GCC visibility pop

#endif
