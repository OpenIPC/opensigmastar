#ifndef __AUDIO_LOG_H__
#define __AUDIO_LOG_H__

#include <stdio.h>

#define AUDIO_LOG_ERR 1u
#define AUDIO_LOG_WRN 2u
#define AUDIO_LOG_MSG 4u

#define AUDIO_LOG(level, name, fmt, ...)                         \
    do                                                           \
    {                                                            \
        if (audio_log_level() & (level))                         \
            printf("[ALGO_MSG_" name "] " fmt "\n", ##__VA_ARGS__); \
    } while (0)

#define ALGO_MSG(fmt, ...) AUDIO_LOG(AUDIO_LOG_MSG, "MSG", fmt, ##__VA_ARGS__)
#define ALGO_WRN(fmt, ...) AUDIO_LOG(AUDIO_LOG_WRN, "WRN", fmt, ##__VA_ARGS__)
#define ALGO_ERR(fmt, ...) AUDIO_LOG(AUDIO_LOG_ERR, "ERR", fmt, ##__VA_ARGS__)

#pragma GCC visibility push(hidden)

unsigned int audio_log_level(void);
void         audio_log_reload(void);

#pragma GCC visibility pop

#endif
