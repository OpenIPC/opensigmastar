#ifndef __VG_LOG_H__
#define __VG_LOG_H__

#include <stdio.h>

#define ALGO_MSG(fmt, ...) printf("[ALGO_MSG_MSG] " fmt "\n", ##__VA_ARGS__)
#define ALGO_ERR(fmt, ...) printf("[ALGO_MSG_ERR] " fmt "\n", ##__VA_ARGS__)

#endif
