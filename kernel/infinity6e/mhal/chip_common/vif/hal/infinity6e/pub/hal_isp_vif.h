#ifndef _CHIP_COMMON_VIF_HAL_INFINITY6E_PUB_HAL_ISP_VIF_H_
#define _CHIP_COMMON_VIF_HAL_INFINITY6E_PUB_HAL_ISP_VIF_H_

#include "../../../../../include/common/mhal_common.h"
#include "../../../common/drv_ms_isp_general_vif.h"
#include "cam_os_wrapper.h"

typedef enum
{
    SEN_DATATYPE_YUV = 0,
    SEN_DATATYPE_BAYER = 1,
} SEN_DATATYPE;

typedef enum
{
    SEN_YCODR_CY = 0,
    SEN_YCODR_YC = 1,
} SEN_YC_ORDER;

typedef enum
{
    ISP_PIPE_0 = 0,
    ISP_PIPE_1 = 1,
    ISP_PIPE_2 = 2,
} ISP_PIPE_e;

typedef enum
{
    ISP_DMA_PIPE0 = 0,
    ISP_DMA_PIPE1 = 1,
    ISP_DMA_PIPE2 = 2,
    ISP_DMA_GENERAL = 3,
} IspDmaId_e;

typedef enum
{
    ISP_DMA_POSITION_HEAD = 0,
    ISP_DMA_POSITION_TAIL = 1,
} ISP_DMA_POSITION_e;

typedef void *ISP_HAL_HANDLE;

int HalVifIsp_Init(ISP_HAL_HANDLE *p_handle);

int HalVifIsp_Deinit(ISP_HAL_HANDLE hnd);

int VifIsp_WDMAAuto(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);

int VifIsp_WDMASwTrig(ISP_HAL_HANDLE hnd, IspDmaId_e id);

int VifIsp_WDMASetHighPri(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);

int VifIsp_WDMAReqThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd);

int VifIsp_WDMAReqHighPriThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd);

int VifIsp_WDMAReqBustNum(ISP_HAL_HANDLE hnd, IspDmaId_e id, int num);

int VifIsp_WDMAStatusClear(ISP_HAL_HANDLE hnd, IspDmaId_e id);

int VifIsp_WDMABaseAddr(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int addr);

int VifIsp_WDMADataPrecision(ISP_HAL_HANDLE hnd, IspDmaId_e id, ISP_DATAPRECISION prec);

int VifIsp_WDMASetPitch(ISP_HAL_HANDLE hnd, IspDmaId_e id, int width, int height, ISP_DATAPRECISION isp_data_prec);

int VifIsp_RawStorePipeUpdatePitch(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int pitch);

int VifIsp_SenDataType(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_DATATYPE type);

int VifIsp_SenDataPrecision(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, ISP_DATAPRECISION fmt);

int VifIsp_SenYCOrder(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_YC_ORDER order);

int VifIsp_EnableISP(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);

int VifIsp_SWReset(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);

int VifIsp_WDMAReset(ISP_HAL_HANDLE hnd, IspDmaId_e id);

int VifIsp_WdmaEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);

int VifIsp_RAW_Store_Mode(ISP_HAL_HANDLE hnd, IspDmaId_e isp_dma_id, ISP_DMA_POSITION_e isp_dma_pos, u32 ulmode);

int VifIsp_4Pixel_Data_Pak_AtMsb_To_Wdma(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);

int VifIsp_WDMAMiuSel(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 wdma_miu_sel);

int VifIsp_DmaCompressEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int VifIsp_DmaFbcEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);

int VifIsp_DmaWFFStart(ISP_HAL_HANDLE hnd, IspDmaId_e id, u8 wff_start);

int VifIsp_DmaWFFSize(ISP_HAL_HANDLE hnd, IspDmaId_e id, u8 wff_size);

typedef struct
{
    u32 uWidth;
    u32 uHeight;
} WdmaInfo_t;

void HalVifIsp_GetDmaInfo(ISP_HAL_HANDLE hnd, IspDmaId_e id, WdmaInfo_t *info);

void HalVifIsp_GetSubDmaInfo(ISP_HAL_HANDLE hnd, IspDmaId_e id, WdmaInfo_t *info);

#endif
