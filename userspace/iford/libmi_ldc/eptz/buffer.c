#include <stdlib.h>
#include "buffer.h"

int buffer_malloc(buf_handle *aptbuf_data, unsigned int size, void **addr)
{
    unsigned char *working_buf = aptbuf_data->working_buf;
    unsigned int working_buf_len = aptbuf_data->working_buf_len;
    unsigned int *malloc_address_now = &aptbuf_data->malloc_address_now;
    unsigned char *working_buf_sum;

    working_buf_sum = working_buf + *malloc_address_now;
    *malloc_address_now += size;
    *malloc_address_now = (*malloc_address_now + 15) & -16;
    if (working_buf_len < *malloc_address_now)
    {
        *addr = NULL;
        return -1;
    }
    *addr = working_buf_sum;
    return 0;
}
