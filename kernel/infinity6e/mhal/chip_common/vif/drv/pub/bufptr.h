#ifndef _CHIP_COMMON_VIF_DRV_PUB_BUFPTR_H_
#define _CHIP_COMMON_VIF_DRV_PUB_BUFPTR_H_

#include "cam_os_wrapper.h"

struct BufPtr_t
{
    u64 pBuf;
    int nRefCount;
    void (*_Free)(struct BufPtr_t *);
    void (*Release)(struct BufPtr_t *);
    void (*AddRef)(struct BufPtr_t *);
};

typedef struct BufPtr_t BufPtr_t;

#endif
