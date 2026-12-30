#include "../../pub/bufptr.h"
#include "cam_os_wrapper.h"
#include "../../inc/vif_log.h"

static void BufPtrRelease(struct BufPtr_t *pThis);
static void BufPtrAddRef(struct BufPtr_t *pThis);
BufPtr_t *BufPtrInit(u64 pBuf, void (*fpFree)(struct BufPtr_t *));

static void BufPtrRelease(struct BufPtr_t *pThis)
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

BufPtr_t *BufPtrInit(u64 pBuf, void (*fpFree)(struct BufPtr_t *))
{
    BufPtr_t *p = CamOsMemAlloc(sizeof(BufPtr_t));

    p->nRefCount = 1;
    p->pBuf = pBuf;
    p->_Free = fpFree;
    p->Release = BufPtrRelease;
    p->AddRef = BufPtrAddRef;
    return p;
}
