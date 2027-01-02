#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "vdisp_customer_allocator_usermap.h"

void *MI_VDISP_GetCurUserMapCtx(void);




static CamOsMutex_t g_usrmaprcdHashtblMtx;


static struct CamOsHListHead_t usrmaprcd_hashtbl[256];

static VDISP_USER_MAP_CTX _VDISP_CUSTOMER_ALLOCATOR_AllocationGetCurUserMapCtx(void)
{
    VDISP_USER_MAP_CTX pvVar1;

    pvVar1 = (VDISP_USER_MAP_CTX)MI_VDISP_GetCurUserMapCtx();
    return pvVar1;
}

static void _VDISP_CUSTOMER_ALLOCATOR_AddRecord(vdisp_user_map_record_t *rcd)
{
    u32 uVar1;

    uVar1 = CAM_OS_HASH_32((u32)rcd->phy, 8);
    CAM_OS_HLIST_ADD_HEAD(&rcd->node,usrmaprcd_hashtbl + uVar1);
}

static void _VDISP_CUSTOMER_ALLOCATOR_RemoveRecord(vdisp_user_map_record_t *rcd)
{
    CAM_OS_HASH_DEL(&rcd->node);
}

static vdisp_user_map_record_t *_VDISP_CUSTOMER_ALLOCATOR_FindRecord(MI_PHY phys)
{
    u32 uVar1;
    VDISP_USER_MAP_CTX pvVar2;
    vdisp_user_map_record_t *pvVar3;
    VDISP_USER_MAP_CTX pvVar4;

    uVar1 = CAM_OS_HASH_32((u32)phys, 8);
    pvVar3 = (vdisp_user_map_record_t *)usrmaprcd_hashtbl[uVar1].pFirst;
    while ( 1 )
    {
        if (pvVar3 == NULL)
            return NULL;
        if ((phys == pvVar3->phy) && (pvVar4 = pvVar3->usr_process_ctx, pvVar2 = _VDISP_CUSTOMER_ALLOCATOR_AllocationGetCurUserMapCtx(), pvVar4 == pvVar2))
            break;
        pvVar3 = (vdisp_user_map_record_t *)pvVar3->node.pNext;
    }
    return pvVar3;
}

void *VDISP_CUSTOMER_ALLOCATOR_MapUsr(MI_PHY phy, long unsigned int len)
{
    u32 uVar1;
    vdisp_user_map_record_t *pvVar2;
    VDISP_USER_MAP_CTX pvVar3;
    void *pvVar4;
    u32 uVar5;
    u32 p1;

    uVar1 = (u32)phy;
    uVar5 = uVar1 & 0xfffff000;
    CamOsMutexLock(&g_usrmaprcdHashtblMtx);
    pvVar2 = _VDISP_CUSTOMER_ALLOCATOR_FindRecord(phy & 0xfffffffffffff000);
    if (pvVar2 == NULL)
    {
        pvVar2 = CamOsMemAlloc(0x20);
        pvVar4 = NULL;
        if (pvVar2 != NULL)
        {
            *(u32 *)&pvVar2->phy = uVar5;
            *(int *)((int)&pvVar2->phy + 4) = (int)(phy >> 0x20);
            p1 = (len + uVar1) - uVar5;
            pvVar2->len = p1;
            pvVar3 = _VDISP_CUSTOMER_ALLOCATOR_AllocationGetCurUserMapCtx();
            pvVar2->usr_process_ctx = pvVar3;
            pvVar4 = CamOsMemMap(pvVar2->phy,p1,0);
            if (pvVar4 < (void *)0xfffff001)
            {
                pvVar2->user_va = pvVar4;
                pvVar2->refcnt = 1;
                _VDISP_CUSTOMER_ALLOCATOR_AddRecord(pvVar2);
                pvVar4 = (void *)((uVar1 - uVar5) + (int)pvVar4);
            }
            else
            {
                CamOsMemRelease(pvVar2);
                pvVar4 = NULL;
            }
        }
    }
    else
    {
        pvVar4 = (void *)((int)pvVar2->user_va + (uVar1 - uVar5));
        pvVar2->refcnt = pvVar2->refcnt + 1;
    }
    CamOsMutexUnlock(&g_usrmaprcdHashtblMtx);
    return pvVar4;
}

int VDISP_CUSTOMER_ALLOCATOR_UnmapUsr(MI_PHY phy)
{
    vdisp_user_map_record_t *rcd;
    int iVar1;

    CamOsMutexLock(&g_usrmaprcdHashtblMtx);
    rcd = _VDISP_CUSTOMER_ALLOCATOR_FindRecord(phy & 0xfffffffffffff000);
    if ((rcd != NULL) && (iVar1 = rcd->refcnt + -1, rcd->refcnt = iVar1, iVar1 < 1))
    {
        CamOsMemUnmap(rcd->user_va,rcd->len);
        _VDISP_CUSTOMER_ALLOCATOR_RemoveRecord(rcd);
        CamOsMemRelease(rcd);
    }
    CamOsMutexUnlock(&g_usrmaprcdHashtblMtx);
    return -1;
}
