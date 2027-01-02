#ifndef ALGO_LOG_H
#define ALGO_LOG_H

#include <stdio.h>

#define ALGO_LOG(level, line, ...) (algo_log_prefix(level ":", line), printf(__VA_ARGS__))
#define ALGO_ERR(line, ...) ALGO_LOG("ERROR", line, __VA_ARGS__)

void __attribute__((visibility("hidden"))) algo_log_prefix(const char *level, int line);

#endif
