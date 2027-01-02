#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <unistd.h>

#include "md_internal.h"

#ifdef MD_LIGHT_SWITCH
#define IC_VERSION      0xf2
#else
#define IC_VERSION      0xf1
#endif
#define IC_VERSION_REG  0x3c00
#define MSYS_MAP_ID     0x4d530100
#define MSYS_GET_RIUMAP 0x5315

struct msys_riu_map
{
    uint32_t id;
    uint32_t base;
    uint32_t reserved;
    uint32_t size;
    uint32_t length;
};

static int open_device(const char *path)
{
    int fd = open(path, O_RDWR | O_DSYNC);

    if (fd < 0)
        ALGO_ERR("open %s device error.", path);
    return fd;
}

static int read_register(int mem, int msys, unsigned int reg)
{
    struct msys_riu_map map = {.id = MSYS_MAP_ID, .length = sizeof(map)};
    void *              riu;
    int                 value;

    if (ioctl(msys, MSYS_GET_RIUMAP, &map))
    {
        ALGO_ERR("MIOMAP_IOC_GET_RIU_MAP failed!!");
        return 0;
    }
    riu = (void *)syscall(SYS_mmap2, NULL, map.size, PROT_READ | PROT_WRITE, MAP_SHARED, mem, map.base >> 12);
    if (riu == MAP_FAILED)
    {
        ALGO_ERR("mmap failed!!");
        return 0;
    }
    value = *(volatile uint16_t *)((uint8_t *)riu + reg);
    munmap(riu, map.size);
    return value;
}

static int read_ic_version(void)
{
    int version = 0;
    int mem, msys;

    mem = open_device("/dev/mem");
    if (mem < 0)
        return 0;
    msys = open_device("/dev/msys");
    if (msys >= 0)
    {
        version = read_register(mem, msys, IC_VERSION_REG);
        close(msys);
    }
    close(mem);
    return version;
}

int md_check_ic(void)
{
    static int checked, supported;

    if (!checked)
    {
        supported = read_ic_version() == IC_VERSION;
        if (!supported)
            ALGO_ERR("Unexpected IC version");
        checked = 1;
    }
    return supported;
}
