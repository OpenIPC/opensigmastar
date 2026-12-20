#ifndef _CHIP_COMMON_VIF_HAL_MERCURY6_PUB_HAL_ISP_VIF_H_
#define _CHIP_COMMON_VIF_HAL_MERCURY6_PUB_HAL_ISP_VIF_H_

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
    ISP_PIPE_MAX = 3,
} ISP_PIPE_e;

typedef enum
{
    ISP_DMA_PIPE0 = 0,
    ISP_DMA_PIPE1 = 1,
    ISP_DMA_PIPE2 = 2,
    ISP_DMA_PIPE3 = 3,
    ISP_DMA_PIPE4 = 4,
    ISP_DMA_PIPE5 = 5,
    ISP_DMA_PIPE6 = 6,
    ISP_DMA_PIPE7 = 7,
    ISP_DMA_PIPE8 = 8,
    ISP_DMA_PIPE9 = 9,
    ISP_DMA_PIPE10 = 10,
    ISP_DMA_PIPE11 = 11,
    ISP_DMA_PIPE12 = 12,
    ISP_DMA_PIPE13 = 13,
    ISP_DMA_PIPE14 = 14,
    ISP_DMA_PIPE15 = 15,
    ISP_DMA_GENERAL = 16,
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

int VifIsp_WDMAReqThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd, int width, int height, ISP_DATAPRECISION pitch);

int VifIsp_WDMAReqHighPriThd(ISP_HAL_HANDLE hnd, IspDmaId_e id, int thd);

int VifIsp_WDMAReqBustNum(ISP_HAL_HANDLE hnd, IspDmaId_e id, int num, int width, int height, ISP_DATAPRECISION pitch);

int VifIsp_WDMAStatusClear(ISP_HAL_HANDLE hnd, IspDmaId_e id);

int VifIsp_WDMABaseAddr(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int addr);

int VifIsp_WDMABase1Addr(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int addr);

int VifIsp_RawStorePipeUpdateLimit(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int addr);

int VifIsp_WDMADataPrecision(ISP_HAL_HANDLE hnd, IspDmaId_e id, ISP_DATAPRECISION prec);

int VifIsp_WDMASetPitch(ISP_HAL_HANDLE hnd, IspDmaId_e id, int width, int height, ISP_DATAPRECISION pitch);

int VifIsp_RawStorePipeUpdatePitch(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int pitch);

int VifIsp_SenDataType(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_DATATYPE type);

int VifIsp_SenDataPrecision(ISP_HAL_HANDLE hnd, IspDmaId_e isp_dma_pipe, ISP_DATAPRECISION fmt);

int VifIsp_SenYCOrder(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, SEN_YC_ORDER order);

int VifIsp_SWReset(ISP_HAL_HANDLE hnd, ISP_PIPE_e isp_pipe, MS_BOOL enable);

int VifIsp_WDMAReset(ISP_HAL_HANDLE hnd, IspDmaId_e id);

int VifIsp_AffReset(ISP_HAL_HANDLE hnd, unsigned int nAffId);

int VifIsp_WdmaEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);

int VifIsp_RAW_Store_Mode(ISP_HAL_HANDLE hnd, IspDmaId_e isp_dma_id, ISP_DMA_POSITION_e isp_dma_pos, u32 ulmode);

int VifIsp_4Pixel_Data_Pak_AtMsb_To_Wdma(ISP_HAL_HANDLE hnd, IspDmaId_e isp_dma_id, MS_BOOL enable);

int VifIsp_WDMAMiuSel(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 wdma_miu_sel);

int VifIsp_WDMASetFrameIndexMode(ISP_HAL_HANDLE hnd, IspDmaId_e id, u16 frame_index_mode);

int VifIsp_DmaCompressEnable(ISP_HAL_HANDLE hnd, MS_BOOL enable);

int VifIsp_DmaFbcEnable(ISP_HAL_HANDLE hnd, IspDmaId_e id, MS_BOOL enable);

int VifIsp_DmaFbcWidth(ISP_HAL_HANDLE hnd, IspDmaId_e id, u32 width);

int VifIsp_DmaGetPushRdy(ISP_HAL_HANDLE hnd, IspDmaId_e id);

int VifIsp_DmaGetPopRdy(ISP_HAL_HANDLE hnd, IspDmaId_e id);

int VifIsp_DmaGetDoneBase(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int *done_addr);

int VifIsp_DmaGetDoneBase_1(ISP_HAL_HANDLE hnd, IspDmaId_e id, unsigned int *done_addr);

int VifIsp_DmaSetFenceId(ISP_HAL_HANDLE hnd, IspDmaId_e group_id, IspDmaId_e id, unsigned int fence_id);

int VifIsp_DmaGetFenceId(ISP_HAL_HANDLE hnd, IspDmaId_e group_id, IspDmaId_e id, unsigned int *fence_id);

typedef struct
{
    u32 uWidth;
    u32 uHeight;
} WdmaInfo_t;

void HalVifIsp_GetDmaInfo(ISP_HAL_HANDLE hnd, IspDmaId_e id, WdmaInfo_t *info);

void HalVifIsp_GetSubDmaInfo(ISP_HAL_HANDLE hnd, IspDmaId_e id, WdmaInfo_t *info);

#endif
