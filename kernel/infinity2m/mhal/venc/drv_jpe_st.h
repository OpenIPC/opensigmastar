#ifndef _I2M_DRV_JPE_ST_H_
#define _I2M_DRV_JPE_ST_H_

#include "cam_os_wrapper.h"
#include "hal_jpe_st.h"
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/platform_device.h>

typedef struct JpeDev_t JpeDev_t;

typedef struct JpeCtx_t JpeCtx_t;

typedef struct
{
    CamOsTimespec_t rc_calc_start;
    u64 total_byte;
    u64 total_frame;
    u32 kbps;
    u32 fps_x100;
    u64 total_time;
    u32 av_time_ms;
    u64 total_fire_time;
    u32 av_fire_time_ms;
    u64 total_isr_time;
    u32 av_isr_time_ms;
    u64 total_isr_done_time;
    u32 av_isr_done_time_ms;
    u64 total_done_time;
    u32 av_done_time_ms;
    u32 av_done_start_time_ms;
} JpeCtxRC_t;

struct JpeCtx_t
{
    void (*release)(void *);
    CamOsTsem_t m_stream;
    JpeCfg_t tJpeCfg;
    JpeEncOutbuf_t tEncOutBuf;
    JpeDev_t *p_device;
    void *p_handle;
    int i_state;
    int i_index;
    short unsigned int nClkSelect;
    unsigned int i_threshold;
    int user_mode;
    JpeCtxRC_t rc_stat[5];
};

struct JpeDevUser_t
{
    struct JpeCtx_t *pCtx;
};

typedef struct JpeDevUser_t JpeDevUser_t;

struct JpeDev_t
{
    struct platform_device *pPlatformDev;
    struct cdev tCharDev;
    struct device tDevice;
    struct device *pDevice;
    struct clk *pClock[6];
    int nClockIdx;
    int nClockRate;
    int nRefCount;
    unsigned int irq;
    unsigned int clk_enabled;
    CamOsMutex_t m_mutex;
    CamOsTsem_t tGetBitsSem;
    JpeDevUser_t user[16];
    void *p_asicip;
    int i_state;
    int i_users;
    int i_usersidx;
    int i_counts[16][5];
    int i_thresh;
    u32 u_firecnt;
    u32 u_donecnt;
    u32 u_isrcnt;
    u32 u_done_isrCnt;
    u32 u_fireincnt;
    u32 u_doneincnt;
    u32 u_fireoutcnt;
    u32 u_doneoutcnt;
    u32 u_cancelcnt;
    CamOsTimespec_t utilization_calc_start;
    CamOsTimespec_t utilization_calc_end;
    CamOsTimespec_t encode_start_time;
    CamOsTimespec_t isr_end_time;
    CamOsAtomic_t tPendingFrmCnt;
    u64 encode_total_ns;
};

#endif
