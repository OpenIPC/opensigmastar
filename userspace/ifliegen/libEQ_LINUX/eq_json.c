#include <string.h>

#include "eq_internal.h"

static void read_design(struct eq_design *design, const cJSON *json)
{
    const struct audio_json_item items[] = {
        {"filter_design_id", AUDIO_JSON_INT, &design->id, 1},
        {"filter_design_q_factor", AUDIO_JSON_INT, &design->config.q_factor, 1},
        {"filter_design_f0", AUDIO_JSON_INT, &design->config.f0, 1},
        {"filter_design_type", AUDIO_JSON_INT, &design->config.type, 1},
        {"filter_design_gain", AUDIO_JSON_INT, &design->config.gain, 1},
    };
    unsigned int i;

    for (i = 0; i < AUDIO_JSON_COUNT(items); i++)
        audio_json_get(json, &items[i]);
}

int eq_read_designs(struct eq_design *designs, int *number, char *buffer, const char *path, unsigned int size)
{
    const struct audio_json_item count = {"eq_filter_design_filter_number", AUDIO_JSON_INT, number, 1};
    cJSON *                      json  = audio_json_open("FilterDesignReadFromJson", buffer, path, size);
    const cJSON *                found;
    int                          i;

    if (!json)
        return -1;
    *number = 0;
    memset(designs, 0, EQ_FILTERS * sizeof(*designs));
    audio_json_get(json, &count);
    found = cJSON_GetObjectItem(json, "eq_filter_design");
    if (cJSON_IsArray(found))
    {
        if (cJSON_GetArraySize(found) != *number)
            ALGO_WRN("[FilterDesignReadFromJson]Warning! _filter_number and number of AudioEqFilterDesign is "
                     "inconsistent.");
        for (i = 0, found = found->child; found && i < EQ_FILTERS; i++, found = found->next)
            read_design(&designs[i], found);
    }
    cJSON_Delete(json);
    ALGO_MSG("[FilterDesignReadFromJson] Read and Load json file %s successfully.", path);
    return 0;
}
