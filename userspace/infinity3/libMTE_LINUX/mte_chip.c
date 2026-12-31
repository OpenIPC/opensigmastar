#include "mte_common.h"
#include "mdrv_msys_io.h"
#include "mdrv_msys_io_st.h"

static int read_chip_id(U16 *id, int verbose)
{
    MSYS_MMIO_INFO map = {.VerChk_Version = 0x4d530100, .VerChk_Size = sizeof(map)};
    int mem, msys, ok = 0;
    U8 *registers;

    mem = open("/dev/mem", O_RDWR | O_SYNC);
    if (mem < 0)
    {
        ALGO_ERR("open %s device error.\n", "/dev/mem");
        return 0;
    }
    msys = open("/dev/msys", O_RDWR | O_SYNC);
    if (msys < 0)
    {
        ALGO_ERR("open %s device error.\n", "/dev/msys");
        close(mem);
        return 0;
    }
    if (ioctl(msys, IOCTL_MSYS_GET_RIU_MAP, &map))
        ALGO_ERR("MIOMAP_IOC_GET_RIU_MAP failed!!\n");
    else
    {
        if (verbose)
            ALGO_DBG("MIOMAP_IOC_SET_MAP success!! START=0x%08X, LENGTH=0x%08X\n", (U32)map.addr, (U32)map.size);
        registers = mmap(NULL, map.size, PROT_READ | PROT_WRITE, MAP_SHARED, mem, map.addr);
        if (registers == MAP_FAILED)
            ALGO_ERR("mmap failed!!\n");
        else
        {
            *id = *(volatile U16 *)(registers + MTE_CHIP_ID_OFFSET);
            if (verbose)
                ALGO_DBG("Chip ID=0x%X\n", *id);
            munmap(registers, map.size);
            ok = 1;
        }
    }
    close(msys);
    close(mem);
    return ok;
}

int mte_chip_ok(enum mte_chip *known, int verbose)
{
    U16 id;

    if (*known == MTE_CHIP_UNKNOWN)
    {
        *known = MTE_CHIP_OK;
        if (!read_chip_id(&id, verbose) || id != MTE_CHIP_ID_INFINITY3)
        {
            ALGO_ERR("Unexpected IC version\n");
            *known = MTE_CHIP_WRONG;
        }
    }
    return *known == MTE_CHIP_OK;
}
