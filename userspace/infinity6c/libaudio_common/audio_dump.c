#include <dirent.h>
#include <stdlib.h>

#include "audio_common.h"

int audio_dump_level(const char *variable)
{
    const char *value = getenv(variable);

    return value ? atoi(value) : 0;
}

int audio_dump_directory(char *directory, size_t size)
{
    const char *path = getenv("AUDIO_DUMP_PATH");
    DIR *       dir;

    snprintf(directory, size, "%s", path ? path : ".");
    dir = opendir(directory);
    if (!dir)
    {
        ALGO_ERR("[DebugDumpDataInit]Fail! Dump path %s doesn't exist!", directory);
        return -1;
    }
    closedir(dir);
    return 0;
}

FILE *audio_dump_open(const char *directory, const char *name, const char *mode)
{
    char path[256];

    snprintf(path, sizeof(path), "%s/%s", directory, name);
    return fopen(path, mode);
}

void audio_dump_close(FILE **file)
{
    if (*file)
        fclose(*file);
    *file = NULL;
}
