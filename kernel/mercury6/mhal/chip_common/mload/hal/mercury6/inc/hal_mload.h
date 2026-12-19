#ifndef _CHIP_COMMON_MLOAD_HAL_MERCURY6_INC_HAL_MLOAD_H_
#define _CHIP_COMMON_MLOAD_HAL_MERCURY6_INC_HAL_MLOAD_H_

#include "../../../drv/inc/mload_common.h"
#include "cam_os_wrapper.h"

typedef struct
{
    u16 m6_alsc_h[258];
    u16 m6_alsc_v[258] __attribute__((aligned(16)));
    u16 m6_alsc_p0[1836] __attribute__((aligned(16)));
    u16 m6_yuv_gm[1024] __attribute__((aligned(16)));
    u16 m6_yuv_gm_reserved[8];
    u16 m6_roi_gm[1024] __attribute__((aligned(16)));
    u16 m6_roi_gm_reserved[8];
    u16 m6_def[512] __attribute__((aligned(16)));
    u16 m6_def_reserved[8];
    u16 m6_non_linear[34] __attribute__((aligned(16)));
    u16 m6_linear[34] __attribute__((aligned(16)));
    u16 m6_wdr_lpf[1024] __attribute__((aligned(16)));
    u16 m6_wdr_lpf_reserved[8];
    u16 m6_wdr_fmap_back[32] __attribute__((aligned(16)));
    u16 m6_wdr_fmap_back_reserved[8];
    u16 m6_wdr_fmap_fore[32] __attribute__((aligned(16)));
    u16 m6_wdr_fmap_fore_reserved[8];
    u16 m6_wdr_alpha[34] __attribute__((aligned(16)));
    u16 m6_wdr_sat[34] __attribute__((aligned(16)));
    u16 m6_gm12to10[1024] __attribute__((aligned(16)));
    u16 m6_gm12to10_reserved[8];
} M6_MLoadLayout_t;

typedef struct
{
    u16 m6_alsc_h[258];
    u16 m6_alsc_v[258] __attribute__((aligned(16)));
    u16 m6_alsc_p0[1836] __attribute__((aligned(16)));
    u16 m6_yuv_gm[1024] __attribute__((aligned(16)));
    u16 m6_yuv_gm_reserved[8];
    u16 m6_roi_gm[1024] __attribute__((aligned(16)));
    u16 m6_roi_gm_reserved[8];
    u16 m6_def[512] __attribute__((aligned(16)));
    u16 m6_def_reserved[8];
    u16 m6_non_linear[34] __attribute__((aligned(16)));
    u16 m6_linear[34] __attribute__((aligned(16)));
    u16 m6_wdr_lpf[1024] __attribute__((aligned(16)));
    u16 m6_wdr_lpf_reserved[8];
    u16 m6_wdr_fmap_back[32] __attribute__((aligned(16)));
    u16 m6_wdr_fmap_back_reserved[8];
    u16 m6_wdr_fmap_fore[32] __attribute__((aligned(16)));
    u16 m6_wdr_fmap_fore_reserved[8];
    u16 m6_wdr_alpha[34] __attribute__((aligned(16)));
    u16 m6_wdr_sat[34] __attribute__((aligned(16)));
    u16 m6_gm12to10[1024] __attribute__((aligned(16)));
    u16 m6_gm12to10_reserved[8];
} M6_MLoadLayout;

typedef M6_MLoadLayout_t MLoadLoayut_t;

typedef enum
{
    M6_MLOAD_ID_ALSC_H = 0,
    M6_MLOAD_ID_ALSC_V = 1,
    M6_MLOAD_ID_ALSC_P0 = 2,
    M6_MLOAD_ID_YUV_GM = 3,
    M6_MLOAD_ID_ROI_GM = 4,
    M6_MLOAD_ID_DEF = 6,
    M6_MLOAD_ID_NON_LINEAR = 9,
    M6_MLOAD_ID_LINEAR = 10,
    M6_MLOAD_ID_WDR_LPF = 11,
    M6_MLOAD_ID_WDR_FMAP_BACK = 12,
    M6_MLOAD_ID_WDR_FMAP_FORE = 13,
    M6_MLOAD_ID_WDR_ALPHA = 14,
    M6_MLOAD_ID_WDR_SAT = 15,
    M6_MLOAD_ID_GM12TO10 = 17,
    M6_MAX_MLOAD_ID_NUM = 18,
} M6_IspMloadID_e;

typedef enum
{
    eSHAD_MLOAD_ALSC_H = 0,
    eSHAD_MLOAD_ALSC_V = 1,
    eSHAD_MLOAD_ALSC_P0 = 2,
    eSHAD_MLOAD_YUV_GM = 3,
    eSHAD_MLOAD_ROI_GM = 4,
    eSHAD_MLOAD_DEF = 5,
    eSHAD_MLOAD_NON_LINEAR = 6,
    eSHAD_MLOAD_LINEAR = 7,
    eSHAD_MLOAD_WDR_LPF = 8,
    eSHAD_MLOAD_WDR_FMAP_BACK = 9,
    eSHAD_MLOAD_WDR_FMAP_FORE = 10,
    eSHAD_MLOAD_WDR_ALPHA = 11,
    eSHAD_MLOAD_WDR_SAT = 12,
    eSHAD_MLOAD_GM12TO10 = 13,
    eSHAD_MLOAD_MAX = 14,
} M6_eMLOAD_SHAD_ENUM;

typedef struct
{
    M6_MLoadLayout_t tShd;
    u8 iDirty[14];
} __attribute__((aligned(4))) tDrvMloadShd_t;

typedef struct
{
    M6_MLoadLayout_t tShd;
    u8 iDirty[14];
} __attribute__((aligned(4))) M6_tDrvMloadShd_t;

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
    u32 length;
    void *pVirAddr;
    u32 u32physAddr;
    u32 bDirty[18];
    u32 tblOffset[18];
    u32 tblRealSize[18];
    u32 tblSramWidth[18];
} MLOAD_IQ_MEM;

typedef struct
{
    short int mload_rdata[3];
} ISP_MLOAD_OUTPUT;

void ISP_MLoadPatchDomain(MloadCmdqIf_t *pCmqInterface_t);

void ISP_MLoadRefreshCfgContent(MLOAD_IQ_MEM *mload_mem_cfg, void *pTempVirAddr, u32 u32TempPhyAddr);

int _IspMloadGetMaxShdId(void);

int _IspMloadLayoutGetSize(M6_IspMloadID_e eIds);

M6_IspMloadID_e _IspMloadConvertIDs(M6_eMLOAD_SHAD_ENUM eMloadShdEnumId);

void *_IspMloadLayoutConvertBuffAddr(M6_IspMloadID_e eIds, M6_MLoadLayout *pMloadLayoutShd);

int ISP_MLoadTableShadSet(MLOAD_IQ_MEM *mload_mem_cfg, M6_tDrvMloadShd_t *pMloadShd, IC_MLOAD_ID_ACT_ENUM eMloadIdActType);

int SCL_MLoadTableShadSet(MLOAD_IQ_MEM *mload_mem_cfg, M6_tDrvMloadShd_t *pMloadShd, IC_MLOAD_ID_ACT_ENUM eMloadIdActType);

int ISP_MLoadTableSet(M6_IspMloadID_e idx, const u16 *table, MLOAD_IQ_MEM *mload_mem_cfg);

const u16 *ISP_MLoadTableGet(M6_IspMloadID_e idx, MLOAD_IQ_MEM *mload_mem_cfg);

int ISP_MLoadGetMaxShdNum(void);

int ISP_MLoadApply(MloadCmdqIf_t *pCmqInterface_t, MLOAD_IQ_MEM *mload_mem_cfg);

int SCL_MLoadApply(MloadCmdqIf_t *pCmqInterface_t, MLOAD_IQ_MEM *mload_mem_cfg);

int SCL_WaitMloadIdle(MloadCmdqIf_t *pCmqInterface_t, u32 timeout);

int MLoadRead(u16 nRegBase, int nDataWidth, int id, int sram_offset, ISP_MLOAD_OUTPUT *output);

int ISP_MLoadGetIdTableAmount(MLOAD_IQ_MEM *mload_mem_cfg, int id);

int ISP_MLoadGetWdrSize(void);

int ISP_MLoadUT_InitShdContent(M6_tDrvMloadShd_t *pMloadShd, char cPattern);

#endif
