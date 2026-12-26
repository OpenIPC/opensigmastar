#ifndef __AUDIO_JSON_H__
#define __AUDIO_JSON_H__

#include "audio_log.h"
#include "cJSON.h"

enum audio_json_type
{
    AUDIO_JSON_INT,
    AUDIO_JSON_UINT,
    AUDIO_JSON_SHORT,
    AUDIO_JSON_USHORT,
    AUDIO_JSON_FLOAT,
};

struct audio_json_item
{
    const char *         name;
    enum audio_json_type type;
    void *               value;
    unsigned int         count;
};

#define AUDIO_JSON_COUNT(array) (sizeof(array) / sizeof((array)[0]))

#pragma GCC visibility push(hidden)

unsigned int audio_json_file_size(const char *path);
unsigned int audio_json_check_size(const char *module, const char *path);
cJSON *      audio_json_open(const char *module, char *buffer, const char *path, unsigned int size);
void         audio_json_get(const cJSON *json, const struct audio_json_item *item);
int          audio_json_read(const char *module, char *buffer, const char *path, unsigned int size,
                             const struct audio_json_item *items, unsigned int count);

#pragma GCC visibility pop

#endif
