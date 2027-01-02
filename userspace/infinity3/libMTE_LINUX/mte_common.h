#ifndef MTE_COMMON_H
#define MTE_COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mi_common.h"

#pragma GCC visibility push(hidden)

#define ALGO_LOG(level, format, ...) printf("[%s] %s" format, "ALGO_MSG_" level, "", ##__VA_ARGS__)
#define ALGO_ERR(...) ALGO_LOG("ERR", __VA_ARGS__)
#define ALGO_WRN(...) ALGO_LOG("WRN", __VA_ARGS__)
#define ALGO_MSG(...) ALGO_LOG("MSG", __VA_ARGS__)
#define ALGO_DBG(...) ALGO_LOG("DBG", __VA_ARGS__)

#define MTE_CHIP_ID_OFFSET 0x3c00
#define MTE_CHIP_ID_INFINITY3 0xc2

enum mte_chip
{
    MTE_CHIP_UNKNOWN,
    MTE_CHIP_OK,
    MTE_CHIP_WRONG,
};

#define PROFILE_NAME_MAX 128
#define PROFILE_MAGIC 0x41475046

/* The values shown under /proc/mstar/algorithm/. */
struct profile_data
{
    U32 work_buffer;
    U32 call_count;
    U32 failed_count;
    char last_call[256];
    char last_fail_call[256];
    U32 last_fail_return;
};

struct profile
{
    void *root;
    void *entry;
    struct profile_data *data;
    char name[PROFILE_NAME_MAX];
    U32 magic;
};

struct profile_attribute
{
    U32 type;
    const char *name;
    U32 offset;
};

#define PROFILE_ATTRIBUTE_END 0xff

struct profile_description
{
    const char *path;
    U32 size;
    const struct profile_attribute *attributes;
};

int mte_chip_ok(enum mte_chip *known, int verbose);
int profile_create(struct profile *profile, const struct profile_description *description);
void profile_destroy(struct profile *profile, const struct profile_description *description);

#pragma GCC visibility pop

#endif
