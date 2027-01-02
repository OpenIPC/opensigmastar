#ifndef _BUFFER_H_
#define _BUFFER_H_


struct _buf_handle
{
    unsigned char *working_buf;
    unsigned int working_buf_len;
    unsigned int malloc_address_now;
};

typedef struct _buf_handle buf_handle;

int buffer_malloc(buf_handle *aptbuf_data, unsigned int size, unsigned char **addr);

#endif
