#include <limits.h>
#include <math.h>
#include <string.h>

#include "audio_json.h"
#include "cam_fs_wrapper.h"

static int open_file(CamFsFd *file, const char *path)
{
    return CamFsOpen(file, path, CAM_FS_O_RDONLY, 0644);
}

unsigned int audio_json_file_size(const char *path)
{
    CamFsFd file;
    s32     size;

    if (open_file(&file, path))
        return 0;
    size = CamFsSeek(file, 0, CAM_FS_SEEK_END);
    CamFsClose(file);
    return size > 0 ? size : 0;
}

unsigned int audio_json_check_size(const char *module, const char *path)
{
    unsigned int size;

    if (!path)
    {
        ALGO_ERR("[%s]Fail! The path of the json file is invalid.", module);
        return 0;
    }
    size = audio_json_file_size(path);
    if (!size)
        ALGO_ERR("[%s]Fail! Unable to open json file.", module);
    return size;
}

static int read_file(char *buffer, const char *path, unsigned int size)
{
    CamFsFd file;
    s32     count;

    if (!size || size > INT_MAX || open_file(&file, path))
        return -1;
    count = CamFsRead(file, buffer, size);
    CamFsClose(file);
    return count == (s32)size ? 0 : -1;
}

static int is_finite(const cJSON *json)
{
    for (; json; json = json->next)
        if ((cJSON_IsNumber(json) && isinf(json->valuedouble)) || !is_finite(json->child))
            return 0;
    return 1;
}

cJSON *audio_json_open(const char *module, char *buffer, const char *path, unsigned int size)
{
    cJSON *json;

    if (!buffer || !path)
    {
        ALGO_ERR("[%s]Fail! The json buffer or the path of the json file is NULL.", module);
        return NULL;
    }
    if (read_file(buffer, path, size))
    {
        if (module)
            ALGO_ERR("[%s]Fail! fread json file is inconsistent with api of _GetJsonFileSize.", module);
        return NULL;
    }
    json = cJSON_ParseWithLength(buffer, strnlen(buffer, size));
    if (json && !is_finite(json))
    {
        cJSON_Delete(json);
        json = NULL;
    }
    if (!json && module)
        ALGO_ERR("[%s]Fail! read json buffer is error.", module);
    return json;
}

static int in_range(const cJSON *json, enum audio_json_type type)
{
    switch (type)
    {
        case AUDIO_JSON_UINT:
            return json->valueint >= 0;
        case AUDIO_JSON_SHORT:
            return json->valueint >= SHRT_MIN && json->valueint <= SHRT_MAX;
        case AUDIO_JSON_USHORT:
            return json->valueint >= 0 && json->valueint <= USHRT_MAX;
        default:
            return 1;
    }
}

static int store(const struct audio_json_item *item, unsigned int index, const cJSON *json)
{
    if (!in_range(json, item->type))
        return -1;
    switch (item->type)
    {
        case AUDIO_JSON_SHORT:
        case AUDIO_JSON_USHORT:
            ((short *)item->value)[index] = (short)json->valueint;
            break;
        case AUDIO_JSON_FLOAT:
            ((float *)item->value)[index] = (float)json->valuedouble;
            break;
        default:
            ((int *)item->value)[index] = json->valueint;
            break;
    }
    return 0;
}

void audio_json_get(const cJSON *json, const struct audio_json_item *item)
{
    const cJSON *found = cJSON_GetObjectItem(json, item->name);
    unsigned int i;

    if (!found)
        ALGO_ERR("[CheckLoadJsonParams]  %s is not in the json file.", item->name);
    else if (cJSON_IsNumber(found))
        store(item, 0, found);
    else if (cJSON_IsArray(found))
        for (i = 0, found = found->child; found && i < item->count; i++, found = found->next)
            if (store(item, i, found))
                break;
}

int audio_json_read(const char *module, char *buffer, const char *path, unsigned int size,
                    const struct audio_json_item *items, unsigned int count)
{
    cJSON *      json = audio_json_open(module, buffer, path, size);
    unsigned int i;

    if (!json)
        return -1;
    for (i = 0; i < count; i++)
        audio_json_get(json, &items[i]);
    cJSON_Delete(json);
    ALGO_MSG("[%s] Read and Load json file %s successfully.", module, path);
    return 0;
}
