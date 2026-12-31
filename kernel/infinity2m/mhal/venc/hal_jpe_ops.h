#ifndef _I2M_HAL_JPE_OPS_H_
#define _I2M_HAL_JPE_OPS_H_

#include "cam_os_wrapper.h"
#include "hal_jpe_defs.h"
#include "hal_jpe_ios.h"
#include "hal_jpe_st.h"
#include "mhve_def.h"
#include <linux/types.h>

typedef struct
{
    int index;
    int nHistQFactor[90];
    int nHistEncBit[90];
} JpeHalHistQBit;

typedef struct
{
    int nLastFactor;
    u32 nLastEncBit;
    JpeHalHistQBit tHistQBit;
} JpeHalRCEncParam;

typedef struct
{
    u32 nBaseAddr;
    u32 nSize;
    JpeReg_t tJpeReg;
    input_mode_e nInBufMode;
    JpeRawFormat_e nRawFormat;
    u32 nWidth;
    u32 nHeight;
    u32 nPitchWidth;
    u16 nRestartInterval;
    bool bHeaderRemove;
    bool bHeaderEncodeFlag;
    JpeRCCfg_t tRCCfg;
    u32 nFrameNum;
    JpeHalRCEncParam tRCEncParam;
    void *pJpeHeader;
    u32 nHeaderOffset;
    u8 miuidx;
    JpeInBufCfg_t tJpeHalInBufCfg;
    JpeOutBufCfg_t tJpeHalOutBufCfg;
    int (*pFlushCache)(void *, u32);
} JpeHalHandle_t;

typedef struct JpeOpsCB_t JpeOpsCB_t;

struct JpeOpsCB_t
{
    char jpename[16];
    void *(*jpe_job)(JpeOpsCB_t *);
    JPE_IOC_RET_STATUS_e (*init)(JpeOpsCB_t *, JpeCfg_t *);
    JPE_IOC_RET_STATUS_e (*set_conf)(JpeOpsCB_t *, JpeCfg_t *);
    JPE_IOC_RET_STATUS_e (*get_conf)(JpeOpsCB_t *, JpeCfg_t *);
    JPE_IOC_RET_STATUS_e (*enc_buff)(JpeOpsCB_t *);
    JPE_IOC_RET_STATUS_e (*enc_done)(JpeOpsCB_t *, JpeEncOutbuf_t *);
    JPE_IOC_RET_STATUS_e (*enc_init)(JpeOpsCB_t *);
    void (*release)(JpeOpsCB_t *);
};

struct JpeOps_t
{
    JpeOpsCB_t ops;
    JpeEncOutbuf_t *pEncOutBuf;
    JpeHalHandle_t tJpeHalHandle;
    short unsigned int nClkSelect;
};

typedef struct JpeOps_t JpeOps_t;

JpeOpsCB_t *JpeOpsAcquire(int id);

#endif
