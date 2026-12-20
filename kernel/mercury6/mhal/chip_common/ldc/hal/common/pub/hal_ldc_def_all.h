#ifndef _CHIP_COMMON_LDC_HAL_COMMON_PUB_HAL_LDC_DEF_ALL_H_
#define _CHIP_COMMON_LDC_HAL_COMMON_PUB_HAL_LDC_DEF_ALL_H_


typedef short unsigned int uint16;

typedef unsigned int uint32;

typedef long long unsigned int uint64;

typedef int int32;

#define LDC_ERR(line, fmt, args...) CamOsPrintf("\0014\033[1;31m[%s @ %d] " fmt "\033[m", __FUNCTION__, line, ##args)
#define LDC_MSG(line, fmt, args...) CamOsPrintf("\0014\033[1;33m[%s @ %d]" fmt "\033[m", __FUNCTION__, line, ##args)

enum _LDC_ERR
{
    LDC_ERR_NONE = 0,
    LDC_ERR_PARAM = 1,
    LDC_ERR_INT_STS = 2,
    LDC_ERR_INIT_CLK_FAIL = 3,
    LDC_ERR_GET_BANK_ADDR_FAIL = 4,
    LDC_ERR_GET_IRQ_NUM_FAIL = 5,
    LDC_ERR_INVALID_ADDR = 6,
    LDC_ERR_NULL_POINTER = 7,
    LDC_ERR_NUM = 8,
};

typedef struct
{
    uint32 u32ClkSpeed;
    uint32 u32ClkIdx;
} HalLdcClk_t;

#endif
