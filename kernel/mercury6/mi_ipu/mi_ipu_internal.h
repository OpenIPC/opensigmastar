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

struct MHAL_IPU_InitFirmware_Wrap_s
{
    unsigned long long phyFirmware;
    unsigned long long firmware_heap_start;
    unsigned long long firmware_heap_end;
    unsigned long long firmware_code_addr;
    unsigned long long firmware_data_addr;
    unsigned int firmware_code_size;
    unsigned int firmware_data_size;
};

typedef struct MHAL_IPU_InitFirmware_Wrap_s MHAL_IPU_InitFirmware_Wrap_t;

typedef unsigned int FreeRTOS_StackType_t;

typedef struct
{
    FreeRTOS_StackType_t *pxTopOfStack;
} FreeRTOS_TCB_t;

struct MI_IPU_FreeRTOS_Info_s
{
    MHAL_IPU_InitFirmware_Wrap_t stFWInfo;
    MI_U32 u32RiscPCReg;
    MI_U32 u32RiscLatestTargetReg;
    void *pVirAddr;
    MI_U32 TCBOffset;
    MI_U32 EndOfStackOffset;
    MI_U32 u32TopStack;
    FreeRTOS_TCB_t *pstTaskTCB;
    FreeRTOS_StackType_t *pxTopOfStack;
    FreeRTOS_StackType_t *pxEndOfStack;
    MI_U32 u32Showed;
};

typedef struct MI_IPU_FreeRTOS_Info_s MI_IPU_FreeRTOS_Info_t;

typedef struct
{
    char header_file_ver[48];
    char lib_ver[32];
} MI_IPU_LibVer_t;

#endif
