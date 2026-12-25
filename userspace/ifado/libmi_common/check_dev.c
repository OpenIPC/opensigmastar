#include <stdio.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include "mi_common_datatype.h"

MI_U32 MI_COMMON_CheckDevNum(const char *au8ModuleName)
{
    static const char *const apszSysfsFmt[] = {"/sys/class/mi/%s/dev", "/sys/class/dualos-adaptor/%s/dev"};
    char                     szPath[128];
    struct stat              stFileStat;
    FILE *                   fp;
    MI_U32                   u32Major;
    MI_U32                   u32Minor;
    MI_U32                   i;
    int                      num;

    if (!au8ModuleName)
    {
        return -1;
    }
    snprintf(szPath, sizeof(szPath), "/dev/%s", au8ModuleName);
    if (stat(szPath, &stFileStat))
    {
        return -1;
    }

    for (i = 0; i < sizeof(apszSysfsFmt) / sizeof(apszSysfsFmt[0]); i++)
    {
        snprintf(szPath, sizeof(szPath), apszSysfsFmt[i], au8ModuleName);
        fp = fopen(szPath, "r");
        if (!fp)
        {
            continue;
        }
        num = fscanf(fp, "%u:%u", &u32Major, &u32Minor);
        fclose(fp);
        if (num == 2 && u32Major == major(stFileStat.st_rdev) && u32Minor == minor(stFileStat.st_rdev))
        {
            return MI_SUCCESS;
        }
        if (num == 2)
        {
            printf("device number does not match u32DevMajor:%u, u32SysfsMajor=%u, u32DevMinor:%u, u32SysfsMinor=%u\n",
                   major(stFileStat.st_rdev), u32Major, minor(stFileStat.st_rdev), u32Minor);
        }
        break;
    }

    return -1;
}
