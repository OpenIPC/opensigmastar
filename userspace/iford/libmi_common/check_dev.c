#include <stdio.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <unistd.h>
#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"

MI_U32 MI_COMMON_CheckDevNum(const char *au8ModuleName)
{
    char        au8DevPath[64];
    char        au8SysfsMiPath[128];
    char        au8SysfsAdapPath[128];
    const char *pau8SysfsPath;
    struct stat stFileStat;
    FILE *      fp;
    MI_U32      u32DevMajor, u32DevMinor;
    MI_U32      u32SysfsMajor, u32SysfsMinor;
    int         num;

    if (!au8ModuleName)
        return -1;

    CamOsSprintf(au8DevPath, "/dev/%s", au8ModuleName);
    CamOsSprintf(au8SysfsMiPath, "/sys/class/mi/%s/dev", au8ModuleName);
    CamOsSprintf(au8SysfsAdapPath, "/sys/class/dualos-adaptor/%s/dev", au8ModuleName);
    if (access(au8DevPath, F_OK))
        return -1;
    if (!access(au8SysfsMiPath, F_OK))
        pau8SysfsPath = au8SysfsMiPath;
    else if (!access(au8SysfsAdapPath, F_OK))
        pau8SysfsPath = au8SysfsAdapPath;
    else
        return -1;

    if (stat(au8DevPath, &stFileStat))
        return -1;
    fp = fopen(pau8SysfsPath, "r");
    if (!fp)
        return -1;
    num = fscanf(fp, "%u:%u", &u32SysfsMajor, &u32SysfsMinor);
    fclose(fp);
    if (num != 2)
        return -1;

    u32DevMajor = major(stFileStat.st_rdev);
    u32DevMinor = minor(stFileStat.st_rdev);
    if (u32DevMajor != u32SysfsMajor || u32DevMinor != u32SysfsMinor)
    {
        printf("device number does not match u32DevMajor:%u, u32SysfsMajor=%u, u32DevMinor:%u, u32SysfsMinor=%u\n",
               u32DevMajor, u32SysfsMajor, u32DevMinor, u32SysfsMinor);
        return -1;
    }

    return MI_SUCCESS;
}
