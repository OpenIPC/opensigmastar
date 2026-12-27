#ifndef _HAL_VIF_WDMA_H_
#define _HAL_VIF_WDMA_H_


#include "cam_os_wrapper.h"
#include "drv_vif_datatype.h"
#include "hal_vif_datatype_pub.h"
#include "reg_isp_dmag.h"
#include "reg_sgdma.h"

typedef struct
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
    u32 wdma_current_time;
    u32 current_custom;
    u32 req_wait_cnt;
    u32 req_sent_cnt;
    u32 req_valid_cnt;
    u32 wptrm;
} VifIspDmaInfo_t;

typedef struct
{
    u32 sts_addr;
    u32 sts_time;
    union
    {
        u32 sts_misc_all;
        struct
        {
            u32 sts_custom : 8;
            u32 sts_eof_frame : 1;
            u32 sts_overwrite_frame : 1;
            u32 sts_double_frame : 1;
            u32 sts_q_skip : 1;
            u32 sts_eof_even : 1;
            u32 sts_overwrite_even : 1;
            u32 sts_double_even : 1;
            u32 : 1;
            u32 wptrm : 2;
            u32 rptrm : 2;
            u32 validcnt : 3;
            u32 sts2dst_rdy : 1;
            u32 basfeifo_validcnt_axi : 3;
            u32 q_skip : 1;
            u32 f_skip_eng : 1;
            u32 a_skip_eng : 1;
        };
    } sts_misc;
} VifIspDmaStsInfo_t;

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
        u32 cur_timer32;
    } baseinfo_sel6;
    struct
    {
        u32 cur_customer : 8;
    } baseinfo_sel7;
    struct
    {
        u32 idle_period : 1;
        u32 working_period : 1;
        u32 block_period : 1;
        u32 overwrite_mask : 1;
    } baseinfo_sel12;
    struct
    {
        u32 awdatacnt : 10;
        u32 dummy : 1;
        u32 wreq_down_cnt : 13;
        u32 linex_end : 1;
        u32 v_to_limit : 1;
        u32 eof_axi : 1;
        u32 axi_idle : 1;
        u32 wreq_rst : 1;
        u32 wreq_mask : 1;
        u32 wreq_end : 1;
        u32 wreq_set : 1;
    } baseinfo_sel21;
    struct
    {
        u32 line_cnt_roll : 16;
        u32 dummy : 6;
        u32 last_meet : 1;
        u32 thrd_meet : 1;
        u32 bvalidcnt : 8;
    } baseinfo_sel22;
} VIF_ISPWINFO_U;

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

typedef enum
{
    E_ISP_DATAPRECISION_8 = 0,
    E_ISP_DATAPRECISION_10 = 1,
    E_ISP_DATAPRECISION_16 = 2,
    E_ISP_DATAPRECISION_12 = 3,
    E_ISP_DATAPRECISION_1T4P_8 = 4,
    E_ISP_DATAPRECISION_1T4P_10 = 5,
    E_ISP_DATAPRECISION_1T4P_16 = 6,
    E_ISP_DATAPRECISION_1T4P_12 = 7,
    E_ISP_DATAPRECISION_1T4P_8_EXT = 8,
    E_ISP_DATAPRECISION_FBC_12 = 10,
    E_ISP_DATAPRECISION_CE = 11,
} VifIspDataPrecision_e;

typedef struct
{
    u32 u32Width;
    u32 u32Height;
    VifIspDataPrecision_e eIspDataPrecision;
    u32 nIsHeadTail;
    u32 nIsRawStoreAutoMode;
    u8 u8MiuReqThrd;
    u8 u8MiuReqMax;
} VifIspWdmaCfg_t;

volatile reg_isp_dmag *HAL_VIF_WdmaBase(u32 sgdma_id);

volatile reg_isp_sgdma *HAL_VIF_SgdmaBase(u32 sgdma_id);

int HAL_VIF_WdmaInit(void);

int HAL_VIF_WdmaDeinit(void);

int HAL_VIF_WdmaGetMiuReqParam(u32 sgdma_id, VifIspWdmaCfg_t *ptWdmaCfg, int width, int height, VifIspDataPrecision_e prec);

int HAL_VIF_WdmaSetHighPri(u32 sgdma_id, u8 enable);

int HAL_VIF_WdmaReqThd(u32 sgdma_id, int thd, u8 size);

int HAL_VIF_WdmaReqHighPriThd(u32 sgdma_id, int thd);

int HAL_VIF_WdmaReqBustNum(u32 sgdma_id, int num);

int HAL_VIF_WdmaStatusClear(u32 sgdma_id);

int HAL_VIF_WdmaBaseAddr(u32 sgdma_id, ss_miu_addr_t addr, u8 u8Skip);

int HAL_VIF_WdmaBase1Addr(u32 sgdma_id, ss_miu_addr_t addr, u8 u8Skip);

void HAL_VIF_WdmaFifoPush(u32 sgdma_id);

int HAL_VIF_WdmaDataPrecision(u32 sgdma_id, VifIspDataPrecision_e prec);

int HAL_VIF_WdmaSetPitchDirect(u32 sgdma_id, int width, int height, int widthpixels);

int HAL_VIF_WdmaSetLineCntHit(u32 sgdma_id, int LineCnt);

int HAL_VIF_WdmaSetPitch(u32 sgdma_id, int width, int height, VifIspDataPrecision_e prec);

int HAL_VIF_WdmaUpdatePitch(u32 sgdma_id, unsigned int pitch);
int HAL_VIF_SenDataPrecision(u32 sgdma_id, VifIspDataPrecision_e fmt);

int HAL_VIF_WdmaEnable(u32 sgdma_id, u8 enable);

int HAL_VIF_Wdmanofifoemptyirq(u32 sgdma_id, u8 enable);

int HAL_VIF_4PixelDataPakAtMsbToWdma(u32 sgdma_id, u8 enable);

int HAL_VIF_WdmaSetCrcMode(u32 sgdma_id, VifNewCrcMode_e CrcMode);

int HAL_VIF_WdmaFbcEnable(u32 sgdma_id, u8 enable);

int HAL_VIF_WdmaFbcWidth(u32 sgdma_id, u32 Width);

int HAL_VIF_WdmaGetInfo(u32 sgdma_id, u8 sel, VifIspDmaInfo_t *info);

int HAL_VIF_GetWdmaStsReady(u32 wdma_id, VifIspDmaStsInfo_t *sts_info);

int HAL_VIF_GetWdmaStsInfo(u32 wdma_id, VifIspDmaStsInfo_t *sts_info);

int HAL_VIF_WInfoPop(u32 sgdma_id);

int HAL_VIF_WinfoPopMode(u32 sgdma_id, u32 mode);

int HAL_VIF_WdmaTimerEnable(u32 sgdma_id, u8 enable);

int HAL_VIF_Wdma2FieldTrigEnable(u32 sgdma_id, u8 enable, u8 irq);

int HAL_VIF_WdmaGetEvent(u32 sgdma_id, u8 *event);

int HAL_VIF_WdmaEventClr(u32 sgdma_id, VifIspWdmaEvent_e event);

int HAL_VIF_WdmaFifoBaseClr(u32 sgdma_id);

int HAL_VIF_GetFristWdmaIdbyGroup(u32 wdma_grp_id, u32 *wdmaId);

int HAL_VIF_GetWdmaWffNum(u32 u32WdmaGroupID, u32 *u32FifoNum);

int HAL_VIF_GetWdmaWffMaxSize(u32 u32WdmaGroupID, u32 *u32MaxSize);

int HAL_VIF_SetWdmaWffStart(u32 sgdma_id, u16 u16WffStart);

int HAL_VIF_SetWdmaWffSize(u32 sgdma_id, u16 u16WffSize);

int HAL_VIF_WdmaCusFrameId(u32 sgdma_id, u8 u8CusFrameId);

void HAL_VIF_WdmaGetSizeInfo(u32 sgdma_id, VifWdmaInfo_t *info);

int HAL_VIF_WdmaPipeClkEn(u32 sgdma_id, u8 bEn);

int HAL_VIF_WdmaGateClkEn(u32 sgdma_id, u8 bEn);

int HAL_VIF_WdmaIrqClkEn(u8 bEn);

int HAL_VIF_SetWdmaWffNum(u32 sgdma_id, u8 fifo_num);

int HAL_VIF_SetWffMode(u32 sgdma_id, u32 mode);

int HAL_VIF_SetWdmaSkipMd(u32 sgdma_id, u8 en);

void HAL_VIF_StaWdmaCfgInit(u32 sgdma_id);

void HAL_VIF_IfStaWdmaDeInit(void);

int HAL_VIF_MultiPushSet(VIF_MultiPush_t cfg);

#endif
