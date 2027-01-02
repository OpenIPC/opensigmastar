#ifndef ALGO_COMMON_H
#define ALGO_COMMON_H

#include <stdio.h>

#include "algo_log.h"

#pragma GCC visibility push(hidden)

#define ALGO_FIRMWARE "/config/dla/ipu_firmware.bin"

int algo_env_int(const char *name);
float algo_fast_sigmoid(float x);
int algo_ini_get(const char *section, const char *key, const char *file, char *value, size_t room);
int algo_buffer_save(const void *buf, size_t size, const char *dir, const char *name);

#pragma GCC visibility pop

#endif
