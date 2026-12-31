#ifndef _ISP_PROCFS_H_
#define _ISP_PROCFS_H_

#include "tinyprocfs.h"

typedef enum
{
    ISP_DEVINFO = 0,
    ISP_SENSORINFO = 1,
    ISP_AE = 2,
    ISP_AWB = 3,
    ISP_IQ = 4,
    ISP_MAXIMUM_CLASSES = 5,
} ISP_CLASS;

struct ISPProcDev
{
    char *name;
    unsigned long size;
    MS_PROC_DEV dev;
};

struct ISP_PROCFS_HANDLE
{
    int update;
    struct ISPProcDev procDev;
    int (*setValue)(void *, int, MS_PROC_ATTR_ENUM);
};

typedef struct ISP_PROCFS_HANDLE ISP_PROCFS_HANDLE;
struct devinfo_mmap
{
    unsigned int FrameNumber;
    unsigned int FrameInterval;
    unsigned int IntCount;
    unsigned int RawCropX;
    unsigned int RawCropY;
    unsigned int RawCropWidth;
    unsigned int RawCropHeight;
    unsigned int RawPixelWidth;
    unsigned int Rotation;
};

struct sensorinfo_mmap
{
    char ModuleName[48];
    unsigned int MinExpTime;
    unsigned int MaxExpTime;
    unsigned int MinGain;
    unsigned int MaxGain;
    unsigned int Gain;
    unsigned int Shutter;
    unsigned int Fps;
};

struct ae_mmap
{
    unsigned int IspGain;
    unsigned int IntTime;
    unsigned int AntiFlicker;
    unsigned int ISO;
    unsigned int Exp;
};

struct awb_mmap
{
    unsigned int GainR;
    unsigned int GainGr;
    unsigned int GainGb;
    unsigned int GainB;
    unsigned int ColorTmp;
};

struct iq_mmap
{
    unsigned int IQIndex;
};

struct mmap_handle
{
    struct devinfo_mmap *devinfo_mmap_handle;
    struct sensorinfo_mmap *sensorinfo_mmap_handle;
    struct ae_mmap *ae_mmap_handle;
    struct awb_mmap *awb_mmap_handle;
    struct iq_mmap *iq_mmp_handle;
};

extern struct ISP_PROCFS_HANDLE isp_procfs[5];
int ispSetProcfsAttr(struct ISP_PROCFS_HANDLE *, void *, int, MS_PROC_ATTR_ENUM);
int ispProcfsInit();
int ispProcfsUninit();

#endif
