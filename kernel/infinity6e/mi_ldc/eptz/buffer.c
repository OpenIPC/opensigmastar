#include <linux/stddef.h>
#include "buffer.h"

int buffer_malloc(buf_handle *aptbuf_data, unsigned int size, unsigned char **addr)
{
    unsigned char *working_buf = aptbuf_data->working_buf;
    unsigned int working_buf_len = aptbuf_data->working_buf_len;
    unsigned int *plmalloc_address_now = &aptbuf_data->malloc_address_now;
    unsigned char *out_ptr = working_buf + *plmalloc_address_now;

    *plmalloc_address_now = (*plmalloc_address_now + size + 3) & ~3;
    if (*plmalloc_address_now > working_buf_len)
    {
        *addr = NULL;
        return -1;
    }
    *addr = out_ptr;

    return 0;
}
