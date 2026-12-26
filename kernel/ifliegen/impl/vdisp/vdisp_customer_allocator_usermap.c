#include "cam_os_wrapper.h"
#include "cam_os_util_hash.h"
#include "mi_common_datatype.h"
#include "mi_sys_internal.h"
#include "vdisp_customer_allocator_usermap.h"

#define VDISP_PAGE_MASK 0xfffUL

extern void *MI_VDISP_GetCurUserMapCtx(void);

static CamOsMutex_t gp_usrmaprcdHashtblMtx;
static CAM_OS_DEFINE_HASHTABLE(usrmaprcd_hashtbl, 8);

static vdisp_user_map_record_t *_VDISP_CUSTOMER_ALLOCATOR_FindRecord(MI_PHY phys, unsigned long len,
                                                                     VDISP_USER_MAP_CTX ctx)
{
    vdisp_user_map_record_t *rcd;

    CAM_OS_HASH_FOR_EACH_POSSIBLE(usrmaprcd_hashtbl, rcd, node, phys)
    {
        if (phys == rcd->phy && len <= rcd->len && rcd->usr_process_ctx == ctx)
            return rcd;
    }

    return NULL;
}

void VDISP_CUSTOMER_ALLOCATOR_Init(void)
{
    CAM_OS_HASH_INIT(usrmaprcd_hashtbl);
    CamOsMutexInit(&gp_usrmaprcdHashtblMtx);
}

void VDISP_CUSTOMER_ALLOCATOR_Deinit(void)
{
    CamOsMutexDestroy(&gp_usrmaprcdHashtblMtx);
}

vdisp_user_map_record_t *VDISP_CUSTOMER_ALLOCATOR_MapUsr(MI_PHY phy, unsigned long len, void **ppVa)
{
    vdisp_user_map_record_t *pmaprecd;
    VDISP_USER_MAP_CTX       ctx    = MI_VDISP_GetCurUserMapCtx();
    unsigned long            offset = (unsigned long)phy & VDISP_PAGE_MASK;

    if (!ctx)
        return NULL;

    phy -= offset;
    len = (len + offset + VDISP_PAGE_MASK) & ~VDISP_PAGE_MASK;
    CamOsMutexLock(&gp_usrmaprcdHashtblMtx);
    pmaprecd = _VDISP_CUSTOMER_ALLOCATOR_FindRecord(phy, len, ctx);
    if (!pmaprecd)
    {
        pmaprecd = CamOsMemAlloc(sizeof(*pmaprecd));
        if (!pmaprecd)
            goto EXIT;
        CamOsMemset(pmaprecd, 0, sizeof(*pmaprecd));
        if (g_miSysInternalApis.mi_sys_Mmap(phy, len, &pmaprecd->user_va, FALSE) != MI_SUCCESS)
        {
            CamOsMemRelease(pmaprecd);
            pmaprecd = NULL;
            goto EXIT;
        }
        pmaprecd->phy             = phy;
        pmaprecd->len             = len;
        pmaprecd->usr_process_ctx = ctx;
        CAM_OS_HASH_ADD(usrmaprcd_hashtbl, &pmaprecd->node, pmaprecd->phy);
    }
    pmaprecd->refcnt++;
    *ppVa = (char *)pmaprecd->user_va + offset;

EXIT:
    CamOsMutexUnlock(&gp_usrmaprcdHashtblMtx);

    return pmaprecd;
}

void VDISP_CUSTOMER_ALLOCATOR_UnmapUsr(vdisp_user_map_record_t *pmaprecd)
{
    CamOsMutexLock(&gp_usrmaprcdHashtblMtx);
    if (--pmaprecd->refcnt <= 0)
    {
        if (pmaprecd->usr_process_ctx == MI_VDISP_GetCurUserMapCtx())
            g_miSysInternalApis.mi_sys_Munmap(pmaprecd->user_va, pmaprecd->len);
        CAM_OS_HASH_DEL(&pmaprecd->node);
        CamOsMemRelease(pmaprecd);
    }
    CamOsMutexUnlock(&gp_usrmaprcdHashtblMtx);
}
