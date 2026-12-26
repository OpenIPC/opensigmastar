#include <fcntl.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_device_attr.h"

MI_DBG_LEVEL_e _MI_PRINT_GetDebugLevel(mi_device_attr_t *pstDeviceAttr)
{
    struct stat stat;
    int         fd = __atomic_load_n(&pstDeviceAttr->debugFd, __ATOMIC_RELAXED);

    if (fd < 0)
    {
        char path[256];
        int  newFd;

        CamOsSnprintf(path, sizeof(path), "/proc/mi_modules/mi_%s/debug_level", pstDeviceAttr->moduleName);
        newFd = open(path, O_RDONLY);
        if (newFd < 0)
        {
            return MI_DBG_WRN;
        }
        if (__atomic_compare_exchange_n(&pstDeviceAttr->debugFd, &fd, newFd, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST))
        {
            fd = newFd;
        }
        else
        {
            close(newFd);
        }
    }

    fstat(fd, &stat);
    if (stat.st_mtime != pstDeviceAttr->debugModified)
    {
        char buf[32] = {0};

        if (lseek(fd, 0, SEEK_SET) == 0 && read(fd, buf, sizeof(buf)) > 0)
        {
            unsigned long level = strtoul(buf, NULL, 10);

            if (level <= MI_DBG_ALL)
            {
                pstDeviceAttr->debugLevel = level;
            }
        }
        pstDeviceAttr->debugModified = stat.st_mtime;
    }

    return pstDeviceAttr->debugLevel;
}
