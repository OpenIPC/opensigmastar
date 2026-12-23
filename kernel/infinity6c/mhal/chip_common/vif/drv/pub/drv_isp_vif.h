#ifndef _MHAL_CHIP_COMMON_VIF_DRV_PUB_DRV_ISP_VIF_H_
#define _MHAL_CHIP_COMMON_VIF_DRV_PUB_DRV_ISP_VIF_H_

#include "../../../../include/common/mhal_common.h"
#include "../../common/drv_ms_isp_general_vif.h"
#include "../../hal/infinity6c/pub/hal_isp_vif.h"
#include "cam_os_wrapper.h"
#include "ms_platform.h"

typedef void *ISP_DRV_HANDLE;

typedef struct
{
    u32 uX;
    u32 uY;
    u32 uW;
    u32 uH;
} WdmaCropParam_t;

typedef enum
{
    E_VIF_ISP_WDMA_STRIDE_0 = 0,
    E_VIF_ISP_WDMA_INTERLOCK_01 = 1,
    E_VIF_ISP_WDMA_RESERVER = 2,
    E_VIF_ISP_WDMA_EX_FIELD_INFO = 3,
} VifIspWdmaFrameIndex_e;

ISP_DRV_HANDLE DrvVifIspOpen(void);

void DrvVifIspClose(ISP_DRV_HANDLE handle);

ISP_DRV_HANDLE DrvVifIspGetHandle(void);

int DrvVifIspWdmaDisable(ISP_DRV_HANDLE handle, unsigned int channel);

int DrvVifIspWdmaUpdateAddr(ISP_DRV_HANDLE handle, unsigned int channel, ss_miu_addr_t raw_addr, u8 u8Skip);

int DrvVifIspWdmaUpdateFieldAddr(ISP_DRV_HANDLE handle, unsigned int channel, ss_miu_addr_t raw_addr, u8 u8Skip);

void DrvVifIspWdmaFifoPush(ISP_DRV_HANDLE handle, unsigned int channel);

int DrvVifIspWdmaSetFrameIndexMode(ISP_DRV_HANDLE handle, unsigned int channel, VifIspWdmaFrameIndex_e frame_index_mode);

void DrvVifIspWdmaInit(ISP_DRV_HANDLE handle);

s32 DrvVifIspWdmaConfig(ISP_DRV_HANDLE handle, u32 channel, u32 width, u32 height, ISP_DATAPRECISION in_prec, ss_miu_addr_t raw_addr);

s32 DrvVifIspWdmaEnable(ISP_DRV_HANDLE handle, u32 channel, u8 enable);

s32 DrvVifIspWdmaUpdatePitch(ISP_DRV_HANDLE handle, u32 channel, u32 pitch);

s32 DrvVifIspGetWdmaInfo(ISP_DRV_HANDLE handle, u32 channel, WdmaInfo_t *info);

s32 DrvVifIspGetSubWdmaInfo(ISP_DRV_HANDLE handle, u32 channel, WdmaInfo_t *info);

int DrvVifIspWdmaFbcEnable(ISP_DRV_HANDLE handle, unsigned int channel, MS_BOOL bEn);

int DrvVifIspWdmaReset(ISP_DRV_HANDLE handle, unsigned int channel);

int DrvVifIspAfifoWdmaReset(ISP_DRV_HANDLE handle, unsigned int channel);

int DrvVifIspAfifoReset(ISP_DRV_HANDLE handle, unsigned int channel);

int DrvVifIspAfifoClkEnable(ISP_DRV_HANDLE handle, unsigned int channel, unsigned int enable);

int DrvVifIspWdmaFbcConfig(ISP_DRV_HANDLE handle, u32 channel, u32 Width);

int DrvVifIspWdmaGetInfo(ISP_DRV_HANDLE handle, u32 channel, u8 sel, IspDmaInfo_u *info);

int DrvVifIspWdmaBaseUpModeEnable(ISP_DRV_HANDLE handle, u32 channel, MS_BOOL bEn);

int DrvVifIspWdma2FieldTrigEnable(ISP_DRV_HANDLE handle, u32 channel, MS_BOOL bEn, MS_BOOL bIrqEn);

int DrvVifIspWdmaGetEvent(ISP_DRV_HANDLE handle, u32 channel, u8 *event);

int DrvVifIspWdmaEventClr(ISP_DRV_HANDLE handle, u32 channel, VifIspWdmaEvent_e event);

int DrvVifIspWdmaSetCrcMode(ISP_DRV_HANDLE handle, u32 channel, MHalCrcMode_e CrcMode);

int DrvVifIsp_WDMASetLineCntHit(ISP_DRV_HANDLE handle, u32 channel, u32 LineCnt);

int DrvVifIspWdmaWffStart(ISP_DRV_HANDLE handle, u32 channel, u16 u16WffStart);

int DrvVifIspWdmaWffSize(ISP_DRV_HANDLE handle, unsigned int channel, u16 u16WffSize);

int DrvVifIspWdmaWffAlloc(ISP_DRV_HANDLE handle, u32 u32Pipe, u16 u16WffSize, u16 *u16WffStart);

#endif
