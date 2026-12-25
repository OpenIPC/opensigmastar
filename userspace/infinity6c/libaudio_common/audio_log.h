#ifndef __AUDIO_LOG_H__
#define __AUDIO_LOG_H__

#include <stdio.h>

#define ALGO_MSG(fmt, ...) printf("[ALGO_MSG_MSG] " fmt "\n", ##__VA_ARGS__)
#define ALGO_WRN(fmt, ...) printf("[ALGO_MSG_WRN] " fmt "\n", ##__VA_ARGS__)
#define ALGO_ERR(fmt, ...) printf("[ALGO_MSG_ERR] " fmt "\n", ##__VA_ARGS__)

#endif
