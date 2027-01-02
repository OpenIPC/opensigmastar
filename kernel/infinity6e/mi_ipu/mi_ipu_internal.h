#ifndef _MI_IPU_INTERNAL_H_
#define _MI_IPU_INTERNAL_H_

#include "mi_common_datatype.h"
#include "mi_ipu_datatype.h"

struct MI_IPU_FW_s
{
    MI_U8 *pcharFWName;
    MI_U8 *pcharFWVersion;
    MI_U32 u32FWSize;
    MI_PHY pFWBuf;
    void *pVirAddrFW;
    char charURL[128];
    SerializedReadFunc pFileReader;
    MI_PHY variableTensorBufPhyAddr;
    MI_PHY heap_start;
    MI_PHY heap_end;
    char aIpuSdkVer[128];
};

typedef struct MI_IPU_FW_s MI_IPU_FW_t;

struct MI_IPU_FirmwareAttr_s
{
    MI_IPU_FW_t stFW;
    MI_IPU_DevAttr_t stDevAttr;
};

typedef struct MI_IPU_FirmwareAttr_s MI_IPU_FirmwareAttr_t;

struct IPU_info_s
{
    int count;
    unsigned int info[8];
};

typedef struct IPU_info_s IPU_info_t;

struct MI_IPU_FirmwareSize_s
{
    MI_U32 codeSize;
    MI_U32 dataSize;
    MI_U32 heapSize;
};

typedef struct MI_IPU_FirmwareSize_s MI_IPU_FirmwareSize_t;

struct MI_IPU_InitFirmware_s
{
    MI_PHY phyFirmware;
    MI_PHY firmware_heap_start;
    MI_PHY firmware_heap_end;
};

typedef struct MI_IPU_InitFirmware_s MI_IPU_InitFirmware_t;

typedef struct
{
    void *virAddr;
    MI_PHY phyAddr;
    MI_U32 size;
} MI_IPU_Version_t;

typedef struct
{
    MI_U8 name[64];
} MI_IPU_MmaName_t;

typedef struct
{
    char header_file_ver[48];
    char lib_ver[32];
} MI_IPU_LibVer_t;

#endif
