#ifndef _MHAL_CHIP_COMMON_MLOAD_HAL_INFINITY6C_INC_HAL_MLOAD_H_
#define _MHAL_CHIP_COMMON_MLOAD_HAL_INFINITY6C_INC_HAL_MLOAD_H_

#include "../../../drv/inc/mload_common.h"
#include "cam_os_wrapper.h"
#include "ms_platform.h"

struct I6cMLoadLayout_s
{
    u16 i6c_alsc_p0[1836] __attribute__((aligned(16)));
    u16 i6c_yuv_gm[1024] __attribute__((aligned(16)));
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    u16 i6c_roi_gm[1024] __attribute__((aligned(16)));
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    u16 i6c_def[512] __attribute__((aligned(16)));
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    u16 i6c_wdr_tbl0[192] __attribute__((aligned(16)));
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    u16 i6c_wdr_tbl1[88] __attribute__((aligned(16)));
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    u16 i6c_wdr_tbl2[220] __attribute__((aligned(16)));
    u16 i6c_fpn[1920] __attribute__((aligned(16)));
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    u16 i6c_fpn_df[1836] __attribute__((aligned(16)));
    u16 i6c_fpn_df_h[258] __attribute__((aligned(16)));
    u16 i6c_fpn_df_v[258] __attribute__((aligned(16)));
    u16 i6c_gm12to10[1024] __attribute__((aligned(16)));
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
} __attribute__((aligned(16)));

typedef struct I6cMLoadLayout_s I6cMLoadLayout_t;

typedef I6cMLoadLayout_t MLoadLoayut_t;

typedef enum
{
    E_I6C_MLOAD_ID_ALSC_P0 = 2,
    E_I6C_MLOAD_ID_YUV_GM = 3,
    E_I6C_MLOAD_ID_ROI_GM = 4,
    E_I6C_MLOAD_ID_DEF = 6,
    E_I6C_MLOAD_ID_WDR_TBL0 = 9,
    E_I6C_MLOAD_ID_WDR_TBL1 = 10,
    E_I6C_MLOAD_ID_WDR_TBL2 = 11,
    E_I6C_MLOAD_ID_FPN = 12,
    E_I6C_MLOAD_ID_FPN_DF = 13,
    E_I6C_MLOAD_ID_FPN_DF_H = 14,
    E_I6C_MLOAD_ID_FPN_DF_V = 15,
    E_I6C_MLOAD_ID_GM12TO10 = 17,
    E_I6C_MAX_MLOAD_ID_NUM = 18,
} I6C_IspMloadID_e;

typedef enum
{
    E_SHAD_MLOAD_ALSC_P0 = 0,
    E_SHAD_MLOAD_YUV_GM = 1,
    E_SHAD_MLOAD_ROI_GM = 2,
    E_SHAD_MLOAD_DEF = 3,
    E_SHAD_MLOAD_WDR_TBL0 = 4,
    E_SHAD_MLOAD_WDR_TBL1 = 5,
    E_SHAD_MLOAD_WDR_TBL2 = 6,
    E_SHAD_MLOAD_FPN = 7,
    E_SHAD_MLOAD_FPN_DF = 8,
    E_SHAD_MLOAD_FPN_DF_H = 9,
    E_SHAD_MLOAD_FPN_DF_V = 10,
    E_SHAD_MLOAD_GM12TO10 = 11,
    E_SHAD_MLOAD_MAX = 12,
} I6C_MloadShadEnum_e;

typedef struct
{
    I6cMLoadLayout_t tShd __attribute__((aligned(16)));
    u8 iDirty[12];
} __attribute__((aligned(16))) I6C_tDrvMloadShd_t;

typedef struct
{
    int bSkipWaitHwNotBusy;
    u32 length;
    void *pVirAddr;
    ss_miu_addr_t u32physAddr;
    u32 bDirty[18];
    u32 tblOffset[18];
    u32 tblRealSize[18];
    u32 tblSramWidth[18];
} MLOAD_IQ_MEM;

typedef struct
{
    short int mload_rdata[3];
} ISP_MLOAD_OUTPUT;

void HalMloadPatchDomain(MloadCmdqIf_t *pCmqInterface_t);

void HalMloadRefreshCfgContent(MLOAD_IQ_MEM *mload_mem_cfg, void *pTempVirAddr, ss_miu_addr_t u32TempPhyAddr);

int HalMloadGetMaxShdId(void);

int HalMloadLayoutGetSize(I6C_IspMloadID_e eIds);

I6C_IspMloadID_e HalMloadConvertIDs(I6C_MloadShadEnum_e eMloadShdEnumId);

void *HalMloadLayoutConvertBuffAddr(I6C_IspMloadID_e eIds, I6cMLoadLayout_t *pMloadLayoutShd);

int HalIspMloadTableShadSet(MLOAD_IQ_MEM *mload_mem_cfg, I6C_tDrvMloadShd_t *pMloadShd, u32 nMloadIdActType);

int HalSclMloadTableShadSet(MLOAD_IQ_MEM *mload_mem_cfg, I6C_tDrvMloadShd_t *pMloadShd, u32 nMloadIdActType);

int HalMloadTableSet(I6C_IspMloadID_e idx, const u16 *table, MLOAD_IQ_MEM *mload_mem_cfg);

const u16 *HalMloadTableGet(I6C_IspMloadID_e idx, MLOAD_IQ_MEM *mload_mem_cfg);

int HalMloadGetMaxShdNum(void);

int HalIspMloadApply(u32 nDevId, MloadCmdqIf_t *pCmqInterface_t, MLOAD_IQ_MEM *mload_mem_cfg);

int HalSclMloadApply(MloadCmdqIf_t *pCmqInterface_t, MLOAD_IQ_MEM *mload_mem_cfg);

int HalSclWaitMloadIdle(MloadCmdqIf_t *pCmqInterface_t, u32 timeout);

int HalMloadRead(u32 nDevId, u16 nRegBase, int nDataWidth, int id, int sram_offset, ISP_MLOAD_OUTPUT *output);

int HalMloadGetIdTableAmount(MLOAD_IQ_MEM *mload_mem_cfg, int id);

int HalMloadGetWdrSize(void);

int HalMloadUtInitShdContent(I6C_tDrvMloadShd_t *pMloadShd, char cPattern);

#endif
