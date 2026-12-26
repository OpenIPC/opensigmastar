#include <linux/mm.h>
#include "cam_os_wrapper.h"
#include "mi_module.h"

MI_U32 MI_Debug_FreeReservedArea(ss_phys_addr_t start, ss_phys_addr_t end, int poison, char *s);

MI_U32 MI_Debug_FreeReservedArea(ss_phys_addr_t start, ss_phys_addr_t end, int poison, char *s)
{
    if (pfn_valid(__phys_to_pfn(start)))
        return free_reserved_area(__va(start), __va(end), poison, s);
    CamOsPrintf("%s: 0x%llx is not in the kernel's memory map (mma_memblock_remove=1?)\n", s,
                (unsigned long long)start);
    return -1;
}

MI_MODULE(debug);
