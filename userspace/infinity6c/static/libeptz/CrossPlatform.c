#include <fcntl.h>
#include <stdio.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <unistd.h>
#include "CrossPlatform.h"
#include "mdrv_msys_io_st.h"

#define MIOMAP_IOC_GET_RIU_MAP 0x5315
#define MSYS_MMIO_VERSION 0x4D530100
#define CHIP_ID_OFFSET 0x3C00
#define CHIP_ID 0xF9
#define ENCODE_KEY 0x3050305030503050ULL

static unsigned short get_chip_id(void)
{
    unsigned char *map_addr;
    int mem_fd;
    int msys_fd;
    unsigned short id;
    MSYS_MMIO_INFO minfo;

    minfo.VerChk_Version = MSYS_MMIO_VERSION;
    minfo.VerChk_Size = sizeof(MSYS_MMIO_INFO);
    mem_fd = open("/dev/mem", O_RDWR | O_SYNC);
    if (mem_fd < 0)
    {
        printf("[%s] %sopen %s device error.\n", "ALGO_MSG_ERR", "", "/dev/mem");
        return 0;
    }
    msys_fd = open("/dev/msys", O_RDWR | O_SYNC);
    if (msys_fd < 0)
    {
        printf("[%s] %sopen %s device error.\n", "ALGO_MSG_ERR", "", "/dev/msys");
        close(mem_fd);
        return 0;
    }
    if (ioctl(msys_fd, MIOMAP_IOC_GET_RIU_MAP, &minfo))
    {
        printf("[%s] %sMIOMAP_IOC_GET_RIU_MAP failed!!\n", "ALGO_MSG_ERR", "");
        close(msys_fd);
        close(mem_fd);
        return 0;
    }
    map_addr = mmap(NULL, minfo.size, PROT_READ | PROT_WRITE, MAP_SHARED, mem_fd, minfo.addr);
    if (map_addr == MAP_FAILED)
    {
        printf("[%s] %smmap failed!!\n", "ALGO_MSG_ERR", "");
        close(mem_fd);
        close(msys_fd);
        return 0;
    }
    id = *(unsigned short *)(map_addr + CHIP_ID_OFFSET);
    munmap(map_addr, minfo.size);
    close(msys_fd);
    close(mem_fd);

    return id;
}

int Platform_Check(void)
{
    static int isIcCheck = 0;
    static int isIcCheckPass = 0;
    unsigned short version;

    if (isIcCheck)
        return isIcCheckPass;
    version = get_chip_id();
    if (version == CHIP_ID)
    {
        isIcCheckPass = 1;
    }
    else
    {
        printf("[%s] %sUnexpected IC version\n", "ALGO_MSG_ERR", "");
        isIcCheckPass = 0;
    }
    isIcCheck = 1;

    return isIcCheckPass;
}

unsigned long long Platform_Get_Encode_Key(void)
{
    unsigned long long version;

    version = get_chip_id();

    return version + ENCODE_KEY;
}
