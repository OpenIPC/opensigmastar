#ifndef _MHAL_CHIP_COMMON_VIF_DRV_PUB_BUFPTR_H_
#define _MHAL_CHIP_COMMON_VIF_DRV_PUB_BUFPTR_H_


struct BufPtr_t
{
    long long unsigned int pBuf;
    int nRefCount;
    void (*_Free)(struct BufPtr_t *);
    void (*Release)(struct BufPtr_t *);
    void (*AddRef)(struct BufPtr_t *);
};

typedef struct BufPtr_t BufPtr_t;

#endif
