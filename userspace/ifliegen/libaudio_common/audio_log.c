#include <stdlib.h>
#include <string.h>

#include "audio_json.h"

#define DEFAULT_PATH  "/config/audioAlgo.json"
#define DEFAULT_LEVEL (AUDIO_LOG_ERR | AUDIO_LOG_WRN | AUDIO_LOG_MSG)
#define PATH_SIZE     127

static unsigned int current_level;

static const char *config_path(void)
{
    const char *path = getenv("DML_PATH");

    return path && *path && strlen(path) < PATH_SIZE ? path : DEFAULT_PATH;
}

static int is_valid_level(int level)
{
    return level == 1 || level == 3 || level == 7 || level == 15;
}

static unsigned int read_level(const char *path)
{
    unsigned int size  = audio_json_file_size(path);
    unsigned int level = DEFAULT_LEVEL;
    char *       buffer;
    cJSON *      json;

    if (!size)
        return level;
    buffer = malloc(size);
    if (!buffer)
        return level;
    json = audio_json_open(NULL, buffer, path, size);
    if (json)
    {
        const cJSON *item = cJSON_GetObjectItem(json, "debug_level");

        if (item && is_valid_level(item->valueint))
            level = item->valueint;
        cJSON_Delete(json);
    }
    free(buffer);
    return level;
}

void audio_log_reload(void)
{
    current_level = read_level(config_path());
}

unsigned int audio_log_level(void)
{
    if (!current_level)
        audio_log_reload();
    return current_level;
}
