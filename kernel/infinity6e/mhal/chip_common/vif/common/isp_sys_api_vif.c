#include "cam_os_wrapper.h"
#include "../hal/infinity6e/pub/hal_vif.h"
#include "../hal/infinity6e/pub/hal_vif_reg.h"

void *VifIspSysGetRegBase(void);
void *VifIspSysMalloc(int size);
void *VifIspSysCalloc(int num, int size);
void VifIspSysFree(void *ptr);

static long unsigned int g_uRegBase;

void *VifIspSysGetRegBase(void)
{
    if (!g_uRegBase)
    {
        g_uRegBase = HalVifGetHandle(VIF_HANDLE_RIUBASE);
    }
    return (void *)g_uRegBase;
}

static int g_malloc_count = 0;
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
