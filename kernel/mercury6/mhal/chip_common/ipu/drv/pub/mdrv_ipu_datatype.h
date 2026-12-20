#ifndef _CHIP_COMMON_IPU_DRV_PUB_MDRV_IPU_DATATYPE_H_
#define _CHIP_COMMON_IPU_DRV_PUB_MDRV_IPU_DATATYPE_H_


struct MHAL_IPU_FirmwareSize_s
{
    unsigned int codeSize;
    unsigned int dataSize;
    unsigned int heapSize;
};

typedef struct MHAL_IPU_FirmwareSize_s MHAL_IPU_FirmwareSize_t;

struct MHAL_IPU_InitFirmware_s
{
    long long unsigned int phyFirmware;
    long long unsigned int firmware_heap_start;
    long long unsigned int firmware_heap_end;
    long long unsigned int firmware_code_addr;
    long long unsigned int firmware_data_addr;
    unsigned int firmware_code_size;
    unsigned int firmware_data_size;
};

typedef struct MHAL_IPU_InitFirmware_s MHAL_IPU_InitFirmware_t;

struct MHAL_Freq_Vol_s
{
    unsigned int freq_mhz;
    unsigned int voltage_mv;
};

typedef struct MHAL_Freq_Vol_s MHAL_Freq_Vol_t;

typedef enum
{
    SCALE_2_MIN_FREQ = 0,
    SCALE_2_MAX_FREQ = 1,
} SCALING_IPU_FREQ_TYPE;

#endif
