#ifndef _HAL_ISP_DATATYPE_H_
#define _HAL_ISP_DATATYPE_H_


#include "isp_sys_common.h"
#include <asm-generic/int-ll64.h>

typedef void *HAL_ISP_HANDLE;

void *HAL_ISP_SysGetRegBase(void);

#define ISP_BANK(bank, offset) ((void *)((u8 *)HAL_ISP_SysGetRegBase() + (bank) * 0x200 + (offset)))
#define ISP_BANK_REG(addr, reg) (((volatile u16 *)(addr))[(reg) * 2])

u32 HAL_ISP_SysRegV2R(volatile void *virt);

typedef enum
{
    E_ISP_PIPE_MODULE_WDMA = 0,
    E_ISP_PIPE_MODULE_RDMA = 1,
    E_ISP_PIPE_MODULE_FPN = 2,
    E_ISP_PIPE_MODULE_MIRROR = 3,
    E_ISP_PIPE_MODULE_BAY = 4,
    E_ISP_PIPE_MODULE_PXL = 5,
    E_ISP_PIPE_MODULE_HDR = 6,
    E_ISP_PIPE_MODULE_ROT = 7,
    E_ISP_PIPE_MODULE_DNR = 8,
    E_ISP_PIPE_MODULE_DPC = 9,
    E_ISP_PIPE_MODULE_WDR = 10,
    E_ISP_PIPE_MODULE_LSC = 11,
    E_ISP_PIPE_MODULE_CI = 12,
    E_ISP_PIPE_MODULE_SHP = 13,
    E_ISP_PIPE_MODULE_YUV = 14,
    E_ISP_PIPE_MODULE_TNR = 15,
    E_ISP_PIPE_MODULE_DSC = 16,
    E_ISP_PIPE_MODULE_LDC = 17,
    E_ISP_PIPE_MODULE_DMA420 = 18,
    E_ISP_PIPE_MODULE_MLOAD = 19,
    E_ISP_PIPE_MODULE_STATS = 20,
    E_ISP_PIPE_MODULE_RGBIR = 21,
    E_ISP_PIPE_MODULE_LDCAFIFO = 22,
    E_ISP_PIPE_MODULE_SCAFIFO = 23,
    E_ISP_PIPE_MODULE_AI_RDMA = 24,
    E_ISP_PIPE_MODULE_AI_WDMA = 25,
    E_ISP_PIPE_MODULE_FROT = 26,
    E_ISP_PIPE_MODULE_MAX = 27,
} ISP_PipeModule_e;

typedef enum
{
    E_ISP_DNR_BIT_DEPTH_0 = 0,
    E_ISP_DNR_BIT_DEPTH_6 = 1,
    E_ISP_DNR_BIT_DEPTH_8 = 2,
    E_ISP_DNR_BIT_DEPTH_10 = 3,
    E_ISP_DNR_BIT_DEPTH_12 = 4,
    E_ISP_DNR_BIT_DEPTH_DSC_6PP = 60,
    E_ISP_DNR_BIT_DEPTH_DSC_7PP = 75,
    E_ISP_DNR_BIT_DEPTH_DSC_8PP = 80,
    E_ISP_DNR_BIT_DEPTH_DSC_9PP = 90,
    E_ISP_DNR_BIT_DEPTH_DSC_10PP = 100,
    E_ISP_DNR_BIT_DEPTH_DSC_12PP = 120,
    E_ISP_DNR_BIT_DEPTH_MAX = 121,
} ISP_DnrBitDepth_e;

typedef enum
{
    E_ISP_YUV_FORMAT_422 = 0,
    E_ISP_YUV_FORMAT_420 = 1,
} ISP_YuvFormat_e;

typedef enum
{
    E_ISP_YUV_MODE_NONE = 0,
    E_ISP_YUV_MODE_420_SEMI_PLANER = 1,
    E_ISP_YUV_MODE_420_PLANER = 2,
    E_ISP_YUV_MODE_422_PACK = 4,
    E_ISP_YUV_MODE_422_SEMI_PLANER = 8,
    E_ISP_YUV_MODE_422_PLANER = 16,
    E_ISP_YUV_MODE_444_PACK = 32,
    E_ISP_YUV_MODE_ARGB = 64,
    E_ISP_YUV_MODE_ABGR = 128,
    E_ISP_YUV_MODE_BGRA = 256,
    E_ISP_YUV_MODE_MAX = 257,
} ISP_YuvMode_e;

typedef struct
{
    u16 offset;
    u16 mask;
} ISP_RegIndexTableWM_t;

typedef struct
{
    u16 offset;
    u16 mask;
    u16 val;
} ISP_RegValueTableWM_t;

typedef struct
{
    u8 group;
    u8 chn;
} ISP_PipeDmaInfo_t;

#endif
