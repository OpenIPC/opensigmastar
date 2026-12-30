#ifndef _MHAL_CHIP_COMMON_MLOAD_HAL_INFINITY6B0_INC_HAL_MLOAD_H_
#define _MHAL_CHIP_COMMON_MLOAD_HAL_INFINITY6B0_INC_HAL_MLOAD_H_

#include "../../../drv/inc/mload_common.h"

typedef struct
{
    short unsigned int i6b0_gain_alsc[1840];
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    short unsigned int i6b0_yuv_gma[1024];
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    short unsigned int i6b0_sdc[512];
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    short unsigned int i6b0_wdr_lpf_buf[1024];
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    short unsigned int i6b0_wdr_fmap[256];
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    short unsigned int i6b0_gma12to10[1024];
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
} I6B0_MLoadLayout;

typedef struct
{
    short unsigned int i6b0_gain_alsc[1840];
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    short unsigned int i6b0_yuv_gma[1024];
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    short unsigned int i6b0_sdc[512];
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    short unsigned int i6b0_wdr_lpf_buf[1024];
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    short unsigned int i6b0_wdr_fmap[256];
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    short unsigned int i6b0_gma12to10[1024];
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
} I6B0_MLoadLayout_t;

typedef I6B0_MLoadLayout_t MLoadLoayut_t;

typedef enum
{
    I6B0_MLOAD_ID_GAIN_ALSC = 2,
    I6B0_MLOAD_ID_YUV_GMA = 3,
    I6B0_MLOAD_ID_SDC = 6,
    I6B0_MLOAD_ID_WDR_LPF_BUF = 11,
    I6B0_MLOAD_ID_WDR_FMAP = 12,
    I6B0_MLOAD_ID_GMA12TO10 = 17,
    I6B0_MAX_MLOAD_ID_NUM = 18,
} I6B0_IspMloadID_e;

typedef enum
{
    eSHAD_MLOAD_GAIN_ALSC = 0,
    eSHAD_MLOAD_YUV_GMA = 1,
    eSHAD_MLOAD_SDC = 2,
    eSHAD_MLOAD_WDR_LPF_BUF = 3,
    eSHAD_MLOAD_WDR_FMAP = 4,
    eSHAD_MLOAD_GMA12TO10 = 5,
    eSHAD_MLOAD_MAX = 6,
} I6B0_eMLOAD_SHAD_ENUM;

typedef struct
{
    I6B0_MLoadLayout_t tShd __attribute__((aligned(16)));
    unsigned char iDirty[6];
} I6B0_tDrvMloadShd_t;

typedef struct
{
    I6B0_MLoadLayout_t tShd __attribute__((aligned(16)));
    unsigned char iDirty[6];
} tDrvMloadShd_t;

typedef enum
{
    IC_MLOAD_ID_ACT_FRAME_ACTIVE = 1,
    IC_MLOAD_ID_ACT_FRAME_BLANK = 2,
    IC_MLOAD_ID_ACT_SKIP_WAIT_HW_NOT_BUSY = 64,
    IC_MLOAD_ID_ACT_FORCE = 128,
} IC_MLOAD_ID_ACT_ENUM;

typedef struct
{
    int bSkipWaitHwNotBusy;
    unsigned int length;
    void *pVirAddr;
    unsigned int u32physAddr;
    unsigned int bDirty[18];
    unsigned int tblOffset[18];
    unsigned int tblRealSize[18];
    unsigned int tblSramWidth[18];
} MLOAD_IQ_MEM;

typedef struct
{
    short int mload_rdata[3];
} ISP_MLOAD_OUTPUT;

void ISP_MLoadPatchDomain(MloadCmdqIf_t *pCmqInterface_t);

void ISP_MLoadRefreshCfgContent(MLOAD_IQ_MEM *mload_mem_cfg, void *pTempVirAddr, unsigned int u32TempPhyAddr);

int _IspMloadGetMaxShdId(void);

int _IspMloadLayoutGetSize(I6B0_IspMloadID_e eIds);

I6B0_IspMloadID_e _IspMloadConvertIDs(I6B0_eMLOAD_SHAD_ENUM eMloadShdEnumId);

void *_IspMloadLayoutConvertBuffAddr(I6B0_IspMloadID_e eIds, I6B0_MLoadLayout *pMloadLayoutShd);

int ISP_MLoadTableShadSet(MLOAD_IQ_MEM *mload_mem_cfg, I6B0_tDrvMloadShd_t *pMloadShd, IC_MLOAD_ID_ACT_ENUM eMloadIdActType);

int SCL_MLoadTableShadSet(MLOAD_IQ_MEM *mload_mem_cfg, I6B0_tDrvMloadShd_t *pMloadShd, IC_MLOAD_ID_ACT_ENUM eMloadIdActType);

int ISP_MLoadTableSet(I6B0_IspMloadID_e idx, const short unsigned int *table, MLOAD_IQ_MEM *mload_mem_cfg);

const short unsigned int *ISP_MLoadTableGet(I6B0_IspMloadID_e idx, MLOAD_IQ_MEM *mload_mem_cfg);

int ISP_MLoadGetMaxShdNum(void);

int ISP_MLoadApply(MloadCmdqIf_t *pCmqInterface_t, MLOAD_IQ_MEM *mload_mem_cfg);

int SCL_MLoadApply(MloadCmdqIf_t *pCmqInterface_t, MLOAD_IQ_MEM *mload_mem_cfg);

int SCL_WaitMloadIdle(MloadCmdqIf_t *pCmqInterface_t, unsigned int timeout);

int MLoadRead(short unsigned int nRegBase, int nDataWidth, int id, int sram_offset, ISP_MLOAD_OUTPUT *output);

int ISP_MLoadGetIdTableAmount(MLOAD_IQ_MEM *mload_mem_cfg, int id);

int ISP_MLoadGetWdrSize(void);

int ISP_MLoadUT_InitShdContent(I6B0_tDrvMloadShd_t *pMloadShd, char cPattern);

#endif
