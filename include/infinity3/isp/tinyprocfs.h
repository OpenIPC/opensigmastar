#ifndef _TINYPROCFS_H_
#define _TINYPROCFS_H_

typedef enum
{
    MS_PROC_ATTR_CHAR = 0,
    MS_PROC_ATTR_UINT = 1,
    MS_PROC_ATTR_INT = 2,
    MS_PROC_ATTR_XINT = 3,
    MS_PROC_ATTR_ULONG = 4,
    MS_PROC_ATTR_LONG = 5,
    MS_PROC_ATTR_XLONG = 6,
    MS_PROC_ATTR_ULLONG = 7,
    MS_PROC_ATTR_LLONG = 8,
    MS_PROC_ATTR_XLLONG = 9,
    MS_PROC_ATTR_STRING = 10,
} MS_PROC_ATTR_ENUM;

typedef void *MS_PROC_CLASS;
typedef void *MS_PROC_DEV;
MS_PROC_CLASS ms_proc_new_class(char *name);
MS_PROC_DEV ms_proc_new_device(char *name, unsigned long size, MS_PROC_CLASS class);
unsigned int ms_proc_new_attribute(MS_PROC_DEV device, char *name, unsigned int offset, MS_PROC_ATTR_ENUM type);
void *ms_proc_mmap_device(MS_PROC_DEV device);
int ms_proc_munmap_device(MS_PROC_DEV device);

#endif
