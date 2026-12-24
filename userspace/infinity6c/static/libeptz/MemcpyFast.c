#include <string.h>
#include "MemcpyFast.h"

void *memcpy_fast(void *destination, const void *source, size_t num)
{
    return memcpy(destination, source, num);
}
