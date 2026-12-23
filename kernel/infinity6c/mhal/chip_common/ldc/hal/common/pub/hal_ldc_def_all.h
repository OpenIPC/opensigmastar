#ifndef _MHAL_CHIP_COMMON_LDC_HAL_COMMON_PUB_HAL_LDC_DEF_ALL_H_
#define _MHAL_CHIP_COMMON_LDC_HAL_COMMON_PUB_HAL_LDC_DEF_ALL_H_

#include "../../../../../include/common/mhal_common.h"

typedef MS_PHY LDC_PHY;

typedef unsigned char UINT8;

typedef short unsigned int UINT16;

typedef unsigned int UINT32;

typedef long long unsigned int UINT64;

typedef int INT32;

#define LDC_ERR(line, fmt, args...) CamOsPrintf("\0014\033[1;31m[%s @ %d] " fmt "\033[m", __FUNCTION__, line, ##args)
#define LDC_MSG(line, fmt, args...) CamOsPrintf("\0014\033[1;33m[%s @ %d]" fmt "\033[m", __FUNCTION__, line, ##args)

#define LDC_ERR_NONE               0
#define LDC_ERR_INT_STS            2
#define LDC_ERR_GET_BANK_ADDR_FAIL 4
#define LDC_ERR_GET_IRQ_NUM_FAIL   5
#define LDC_ERR_INVALID_ADDR       6
#define LDC_ERR_NULL_POINTER       7
#define LDC_ERR_RESET_TIMEOUT      8

#endif
