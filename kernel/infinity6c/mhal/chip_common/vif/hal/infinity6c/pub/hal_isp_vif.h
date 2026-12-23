#ifndef _MHAL_CHIP_COMMON_VIF_HAL_INFINITY6C_PUB_HAL_ISP_VIF_H_
#define _MHAL_CHIP_COMMON_VIF_HAL_INFINITY6C_PUB_HAL_ISP_VIF_H_

#include "../../../../../include/common/mhal_common.h"
#include "../../../common/drv_ms_isp_general_vif.h"
#include "cam_os_wrapper.h"
#include "ms_platform.h"

typedef enum
{
    E_ISP_PIPE_0 = 0,
    E_ISP_PIPE_1 = 1,
    E_ISP_PIPE_2 = 2,
    E_ISP_PIPE_MAX = 3,
} VifIspPipe_e;

typedef enum
{
    E_ISP_DMA_PIPE_0 = 0,
    E_ISP_DMA_PIPE_1 = 1,
    E_ISP_DMA_PIPE_2 = 2,
    E_ISP_DMA_PIPE_3 = 3,
    E_ISP_DMA_GENERAL = 4,
} VifIspWdmaId_e;

struct VifIspWdmaInfo_s
{
    u32 wdma_done_base;
    u32 wdma_dv_done_base;
    u32 wdma_finish_time;
    u32 valid_cnt;
    u32 double_vfield;
    u32 done_field;
    u32 f_skip;
    u32 a_skip;
    u32 wdma_busy;
    u32 q_addr;
};

typedef struct VifIspWdmaInfo_s IspDmaInfo_u;

typedef union
{
    u32 winfo;
    struct
    {
        u32 done_addr;
    } baseinfo_sel0;
    struct
    {
        u32 valid_cnt : 3;
        u32 dummy6 : 6;
        u32 done_field : 1;
        u32 double_vfield : 1;
        u32 field_sync : 1;
        u32 rptrm : 2;
        u32 wptrm : 2;
        u32 q_height : 16;
    } baseinfo_sel1;
    struct
    {
        u32 donefield : 1;
        u32 q_skip : 1;
        u32 f_skip : 1;
        u32 a_skip : 1;
        u32 q_rptrm : 2;
        u32 q_wptrm : 2;
        u32 e2d_almostempty : 1;
        u32 e2d_almostempty_org : 1;
        u32 dummy06 : 6;
        u32 q_width : 13;
    } baseinfo_sel2;
    struct
    {
        u32 dv_done_addr;
    } baseinfo_sel3;
    struct
    {
        u32 done_timer32;
    } baseinfo_sel4;
    struct
    {
        u32 q_addr;
    } baseinfo_sel5;
    struct
    {
        u32 idle_period : 1;
        u32 working_period : 1;
        u32 block_period : 1;
        u32 overwrite_mask : 1;
    } baseinfo_sel12;
} IspWinfo_u;

typedef enum
{
    E_VIF_ISP_WDMA_EVENT_LINEX_END_MEET = 1,
    E_VIF_ISP_WDMA_EVENT_ALMOST_EMPTY = 2,
    E_VIF_ISP_WDMA_EVENT_INITERROR_AXI = 16,
    E_VIF_ISP_WDMA_EVENT_INITERROR_ENG = 32,
    E_VIF_ISP_WDMA_EVENT_OVER_SIZE = 64,
    E_VIF_ISP_WDMA_EVENT_DOUBLE_VSYNC = 128,
    E_VIF_ISP_WDMA_EVENT_NONE = 32768,
} VifIspWdmaEvent_e;

typedef enum
{
    E_ISP_DMA_POSITION_HEAD = 0,
    E_ISP_DMA_POSITION_TAIL = 1,
} VifIspWdmaPosition_e;

typedef void *ISP_HAL_HANDLE;

int HalVifIspInit(ISP_HAL_HANDLE *p_handle);

int HalVifIspDeinit(ISP_HAL_HANDLE hnd);

int HalVifIspGetDmaIspPipeIdByCh(unsigned int nCh, VifIspWdmaId_e *peIspDmaId, VifIspPipe_e *peIspPipeId);

int HalVifIspItuWdmaInit(ISP_HAL_HANDLE hnd);

int HalVifIspWdmaGetMiuReqParam(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, IspWdmaCfg_t *ptWdmaCfg, int width, int height, ISP_DATAPRECISION prec);

int HalVifIspWdmaSetHighPri(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, MS_BOOL enable);

int HalVifIspWdmaReqThd(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, int thd);

int HalVifIspWdmaGetReqThd(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, int *thd);

int HalVifIspWdmaReqHighPriThd(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, int thd);

int HalVifIspWdmaReqBustNum(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, int num);

int HalVifIspWdmaGetReqBustNum(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, int *num);

int HalVifIspWdmaStatusClear(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id);

int HalVifIspWdmaBaseAddr(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, ss_miu_addr_t addr, u8 u8Skip);

int HalVifIspWdmaBase1Addr(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, ss_miu_addr_t addr, u8 u8Skip);

void HalVifIspWdmaFifoPush(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id);

int HalVifIspWdmaDataPrecision(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, ISP_DATAPRECISION prec);

int HalVifIspWdmaFBCVsyncSel(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id);

int HalVifIspWdmaSetLineCntHit(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, int LineCnt);

int HalVifIspWdmaSetPitch(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, int width, int height, ISP_DATAPRECISION prec);

int HalVifIspWdmaUpdatePitch(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, unsigned int pitch);

int HalVifIspSenDataPrecision(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, ISP_DATAPRECISION fmt);

int HalVifIspWdmaReset(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id);

int HalVifIspAffReset(ISP_HAL_HANDLE hnd, unsigned int nAffId);

int HalVifIspAffClkEnable(ISP_HAL_HANDLE hnd, u8 nAffId, u8 nEnable);

int HalVifIspWdmaEnable(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, MS_BOOL enable);

int HalVifIspWdmanofifoemptyirq(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, MS_BOOL enable);

int HalVifIspRawStoreMode(ISP_HAL_HANDLE hnd, VifIspWdmaId_e isp_dma_id, VifIspWdmaPosition_e isp_dma_pos, u32 ulmode);

int HalVifIsp4PixelDataPakAtMsbToWdma(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, MS_BOOL enable);

int HalVifIspWdmaSetFrameIndexMode(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, u16 frame_index_mode);

int HalVifIspWdmaSetCrcMode(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, MHalCrcMode_e CrcMode);

int HalVifIspWdmaFbcEnable(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, MS_BOOL enable);

int HalVifIspWdmaFbcWidth(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, u32 Width);

int HalVifIspWdmaGetInfo(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, u8 sel, IspDmaInfo_u *info);

int HalVifIspWdmaTimerEnable(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, MS_BOOL enable);

int HalVifIspWdmaBaseUpmodeEnable(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, MS_BOOL enable);

int HalVifIspWdma2FieldTrigEnable(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, MS_BOOL enable, MS_BOOL irq);

int HalVifIspWdmaGetEvent(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, u8 *event);

int HalVifIspWdmaEventClr(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, VifIspWdmaEvent_e event);

int HalVifIspWdmaFieldModeConfig(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, u8 field_mode, u8 field_nums);

int HalVifIspWdmaSetFifoStart(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id);

int HalVifIspWdmaFifoBaseClr(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id);

int HalVifIspWdmaWffStart(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, u16 u16WffStart);

int HalVifIspWdmaWffGetStart(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, u16 *u16WffStart);

int HalVifIspWdmaWffSize(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, u16 u16WffSize);

int HalVifIspWdmaWffGetSize(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, u16 *u16WffSize);

typedef struct
{
    u32 uWidth;
    u32 uHeight;
} WdmaInfo_t;

void HalVifIspGetDmaInfo(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, WdmaInfo_t *info);

void HalVifIspGetSubDmaInfo(ISP_HAL_HANDLE hnd, VifIspWdmaId_e id, WdmaInfo_t *info);

#endif
