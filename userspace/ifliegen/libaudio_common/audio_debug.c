#include <dirent.h>
#include <stdlib.h>
#include <string.h>

#include "audio_debug.h"

#define ENV_PATH_MAX 38

void audio_debug_init(struct audio_debug *debug)
{
    memset(debug, 0, sizeof(*debug));
    strcpy(debug->path, "./");
}

int audio_debug_dump(const struct audio_debug *debug, const char *variable)
{
    const char *value = getenv(variable);

    return value ? atoi(value) : debug->dump;
}

int audio_debug_directory(const struct audio_debug *debug, char *directory)
{
    const char *path = getenv("AUDIO_DUMP_PATH");
    DIR *       dir;

    if (path && strlen(path) > ENV_PATH_MAX)
    {
        ALGO_WRN("[DebugDumpDataInit]Fail! Dump path is too long from env. Use default dump path at './'.");
        path = NULL;
    }
    snprintf(directory, AUDIO_DEBUG_PATH + 1, "%s", path ? path : debug->path);
    dir = opendir(directory);
    if (!dir)
    {
        ALGO_ERR("[DebugDumpDataInit]Fail! Dump path %s doesn't exist!", directory);
        return -1;
    }
    closedir(dir);
    return 0;
}

FILE *audio_debug_open(const char *directory, const char *signal, int id)
{
    char  name[64];
    FILE *file;

    snprintf(name, sizeof(name), "Audio_%s_data_%d.pcm", signal, id);
    file = audio_dump_open(directory, name, "wb");
    if (!file)
        ALGO_ERR("[DebugDumpDataInit]Fail! Dump file %s/%s can not open.", directory, name);
    return file;
}

static void read_path(const cJSON *json, char *path)
{
    const cJSON *found = cJSON_GetObjectItem(json, "AUDIO_DUMP_PATH");

    if (!cJSON_IsString(found) || !found->valuestring || !found->valuestring[0])
        return;
    if (strlen(found->valuestring) > AUDIO_DEBUG_PATH)
        ALGO_ERR("[ReadJson] dump path too long, must less than %d. %s.", AUDIO_DEBUG_PATH, found->valuestring);
    else
        strcpy(path, found->valuestring);
}

void audio_debug_get(struct audio_debug *debug, const cJSON *json, const char *dump_name, const char *bypass_name)
{
    const struct audio_json_item dump   = {dump_name, AUDIO_JSON_INT, &debug->dump, 1};
    const struct audio_json_item bypass = {bypass_name, AUDIO_JSON_INT, &debug->bypass, 1};

    audio_json_get(json, &dump);
    read_path(json, debug->path);
    audio_json_get(json, &bypass);
}

int audio_debug_read(struct audio_debug *debug, const char *module, char *buffer, const char *path,
                     unsigned int size, const char *dump_name, const char *bypass_name)
{
    cJSON *json = audio_json_open(module, buffer, path, size);

    if (!json)
        return -1;
    audio_debug_get(debug, json, dump_name, bypass_name);
    cJSON_Delete(json);
    ALGO_MSG("[%s] Read and Load json file %s successfully.", module, path);
    return 0;
}
