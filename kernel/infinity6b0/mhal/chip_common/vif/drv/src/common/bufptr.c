#include "../../pub/bufptr.h"
#include "cam_os_wrapper.h"
#include "../../inc/vif_log.h"

static inline void BufPtrRelease(struct BufPtr_t *pThis);
static void BufPtrAddRef(struct BufPtr_t *pThis);
BufPtr_t *BufPtrInit(long long unsigned int pBuf, void (*fpFree)(struct BufPtr_t *));

static inline void BufPtrRelease(struct BufPtr_t *pThis)
{
    if (!pThis->pBuf || pThis->nRefCount < 0)
    {
        VIFLOG(VIF_LOG_LV_ERR, "%s double free\n", __FUNCTION__);
        return;
    }

    pThis->nRefCount--;
    if (pThis->nRefCount == 0)
    {
        pThis->_Free(pThis);
        CamOsMemRelease(pThis);
    }
}

static void BufPtrAddRef(struct BufPtr_t *pThis)
{
    pThis->nRefCount++;
}

BufPtr_t *BufPtrInit(long long unsigned int pBuf, void (*fpFree)(struct BufPtr_t *))
{
    BufPtr_t *p0;

    p0 = CamOsMemAlloc(0x18);
    __memzero(p0,0x18);
    p0->nRefCount = 1;
    p0->pBuf = pBuf;
    p0->_Free = fpFree;
    p0->Release = BufPtrRelease;
    p0->AddRef = BufPtrAddRef;
    return p0;
}
