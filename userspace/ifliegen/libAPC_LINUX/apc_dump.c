#include "apc_internal.h"

static const char *const dump_variable[APC_DUMP_COUNT] = {"AUDIO_APC_DUMP", "AUDIO_ANR_DUMP", "AUDIO_EQ_DUMP",
                                                          "AUDIO_AGC_DUMP"};

static int switch_dump(struct apc_object *apc, int i, int level)
{
    static const char *const input[APC_DUMP_FILES]  = {"APC_input", NULL, NULL, NULL, "IIR_input"};
    static const char *const output[APC_DUMP_FILES] = {"APC_output", "ANR_output", "EQ_output", "AGC_output",
                                                       "IIR_output"};
    char directory[AUDIO_DEBUG_PATH + 1];

    if (level == apc->dump[i])
        return 0;
    apc->dump[i] = level;
    audio_dump_close(&apc->dump_in[i]);
    audio_dump_close(&apc->dump_out[i]);
    if (level == 0)
        return 0;
    if (level != 1)
    {
        ALGO_ERR("[APC_DebugDumpDataInit]Fail! Dump %s export error.", output[i]);
        return -1;
    }
    if (audio_debug_directory(&apc->debug[APC_DUMP], directory))
        return -1;
    if (input[i])
        apc->dump_in[i] = audio_debug_open(directory, input[i], apc->handle_id);
    apc->dump_out[i] = audio_debug_open(directory, output[i], apc->handle_id);
    return apc->dump_out[i] && (!input[i] || apc->dump_in[i]) ? 0 : -1;
}

int apc_update_dumps(struct apc_object *apc)
{
    int level[APC_DUMP_COUNT];
    int i;

    for (i = 0; i < APC_DUMP_COUNT; i++)
        level[i] = audio_debug_dump(&apc->debug[i], dump_variable[i]);
    if (!level[APC_DUMP] && (level[APC_DUMP_ANR] == 1 || level[APC_DUMP_EQ] == 1 || level[APC_DUMP_AGC] == 1))
    {
        ALGO_ERR("[APC_DebugDumpDataInit]Fail! Dump export error. Need export AUDIO_APC_DUMP=1.");
        return -1;
    }
    for (i = 0; i < APC_DUMP_COUNT; i++)
        if (switch_dump(apc, i, level[i]))
            return -1;
    return apc->designed ? switch_dump(apc, APC_DUMP_FILTER, level[APC_DUMP_EQ]) : 0;
}

void apc_close_dumps(struct apc_object *apc)
{
    int i;

    for (i = 0; i < APC_DUMP_FILES; i++)
    {
        audio_dump_close(&apc->dump_in[i]);
        audio_dump_close(&apc->dump_out[i]);
    }
}

void apc_write_dump(const struct apc_object *apc, FILE *file, const short *audio)
{
    if (file)
        fwrite(audio, sizeof(*audio), APC_POINTS * apc->init.channel, file);
}
