#ifndef ALGO_COMMON_H
#define ALGO_COMMON_H

#include <stdio.h>

#pragma GCC visibility push(hidden)

#define ALGO_FIRMWARE "/config/dla/ipu_firmware.bin"

#define ALGO_LOG(level, line, ...) (algo_log_prefix(level ":", line), printf(__VA_ARGS__))
#define ALGO_ERR(line, ...) ALGO_LOG("ERROR", line, __VA_ARGS__)

void algo_log_prefix(const char *level, int line);
int algo_env_int(const char *name);
float algo_fast_sigmoid(float x);
int algo_ini_get(const char *section, const char *key, const char *file, char *value);
int algo_buffer_save(const void *buf, size_t size, const char *dir, const char *name);

#pragma GCC visibility pop

#endif
