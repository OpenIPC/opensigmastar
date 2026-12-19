#include <linux/stddef.h>
#include "buffer.h"

int buffer_malloc(buf_handle *aptbuf_data, unsigned int size, unsigned char **addr)
{
    unsigned int malloc_address_next;

    malloc_address_next = (aptbuf_data->malloc_address_now + size + 3) & ~3;

    if (malloc_address_next > aptbuf_data->working_buf_len)
    {
        *addr = NULL;
        aptbuf_data->malloc_address_now = malloc_address_next;
        return -1;
    }

    *addr = aptbuf_data->working_buf + aptbuf_data->malloc_address_now;
    aptbuf_data->malloc_address_now = malloc_address_next;

    return 0;
}
