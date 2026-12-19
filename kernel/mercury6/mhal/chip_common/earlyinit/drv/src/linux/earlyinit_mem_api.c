#include <linux/io.h>

unsigned long EarlyInitSysRegV2R(void *virt);
void *EarlyInitSysGetRegBase(void);

static unsigned long g_uRegBase;

unsigned long EarlyInitSysRegV2R(void *virt)
{
    return (unsigned long)virt - g_uRegBase;
}

void *EarlyInitSysGetRegBase(void)
{
    if (!g_uRegBase)
    {
        g_uRegBase = (unsigned long)ioremap(0x1F000000, 0x400000);
    }

    return (void *)g_uRegBase;
}
