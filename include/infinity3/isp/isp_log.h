#ifndef _ISP_LOG_H_
#define _ISP_LOG_H_

#include <stdio.h>
#include <android/log.h>

#define ISP_ERR(...) __android_log_print(ANDROID_LOG_ERROR, NULL, __VA_ARGS__)
#define ISP_DBG(...) __android_log_print(ANDROID_LOG_DEBUG, NULL, __VA_ARGS__)

#define ISP_VERBOSE(...) __android_log_print(ANDROID_LOG_VERBOSE, NULL, __VA_ARGS__)

extern FILE *g_log_fd;

#define ISP_LOG(...) do { \
	if (g_log_fd) { \
		fprintf(g_log_fd, __VA_ARGS__); \
		fflush(g_log_fd); \
	} else { \
		fprintf(stdout, __VA_ARGS__); \
	} \
} while (0)

#endif
