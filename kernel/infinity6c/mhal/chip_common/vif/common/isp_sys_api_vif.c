#include "cam_os_wrapper.h"
#include "../hal/infinity6c/pub/hal_vif_reg.h"
#include "../hal/infinity6c/pub/hal_vif.h"

void *VifIspSysGetRegBase(void);
void *VifIspSysMalloc(int size);
void *VifIspSysCalloc(int num, int size);
void VifIspSysFree(void *ptr);

static uintptr_t g_uRegBase;

void *VifIspSysGetRegBase(void)
{
    if (!g_uRegBase)
    {
        g_uRegBase = HalVifGetHandle(E_VIF_HANDLE_RIUBASE);
    }
    return (void *)g_uRegBase;
}

static int g_malloc_count;

void *VifIspSysMalloc(int size)
{
    void *ptr = CamOsMemAlloc(size);
    if (ptr)
        g_malloc_count++;
    return ptr;
}

void *VifIspSysCalloc(int num, int size)
{
    void *ptr = CamOsMemCalloc(num, size);
    if (ptr)
        g_malloc_count++;
    return ptr;
}

void VifIspSysFree(void *ptr)
{
    g_malloc_count--;
    CamOsMemRelease(ptr);
}
