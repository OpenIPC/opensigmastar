#ifndef _MEMCPYFAST_H
#define _MEMCPYFAST_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

void *memcpy_fast(void *dst, const void *src, size_t size);

#ifdef __cplusplus
}
#endif

#endif
