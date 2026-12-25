#ifndef _IMPL_ISP_HAL_COMMON_IFADO_HAL_MLOAD_H_
#define _IMPL_ISP_HAL_COMMON_IFADO_HAL_MLOAD_H_

#include "../mload_common.h"
#include "cam_os_wrapper.h"

struct I6DCMLoadLayout_s
{
    u16 i6dc_alsc_h[258] __attribute__((aligned(16)));
    u16 i6dc_alsc_v[258] __attribute__((aligned(16)));
    u16 i6dc_alsc_p0[1836] __attribute__((aligned(16)));
    u16 i6dc_yuv_gm[1024] __attribute__((aligned(16)));
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    u16 i6dc_roi_gm[1024] __attribute__((aligned(16)));
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    u16 i6dc_wdr_loc[1024] __attribute__((aligned(16)));
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    u16 i6dc_wdr_tbl0[280] __attribute__((aligned(16)));
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    u16 i6dc_wdr_tbl1[44] __attribute__((aligned(16)));
    u16 i6dc_wdr_tbl2[176] __attribute__((aligned(16)));
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    u16 i6dc_gm12to10[1024] __attribute__((aligned(16)));
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
    unsigned int : 32;
} __attribute__((aligned(16)));

typedef struct I6DCMLoadLayout_s I6DCMLoadLayout_t;

typedef I6DCMLoadLayout_t MLoadLoayut_t;

typedef enum
{
    E_I6DC_MLOAD_ID_ALSC_H = 0,
    E_I6DC_MLOAD_ID_ALSC_V = 1,
    E_I6DC_MLOAD_ID_ALSC_P0 = 2,
    E_I6DC_MLOAD_ID_YUV_GM = 3,
    E_I6DC_MLOAD_ID_ROI_GM = 4,
    E_I6DC_MLOAD_ID_WDR_LOC = 8,
    E_I6DC_MLOAD_ID_WDR_TBL0 = 9,
    E_I6DC_MLOAD_ID_WDR_TBL1 = 10,
    E_I6DC_MLOAD_ID_WDR_TBL2 = 11,
    E_I6DC_MLOAD_ID_GM12TO10 = 17,
    E_I6DC_MAX_MLOAD_ID_NUM = 18,
} I6DC_IspMloadID_e;

typedef enum
{
    E_SHAD_MLOAD_ALSC_H = 0,
    E_SHAD_MLOAD_ALSC_V = 1,
    E_SHAD_MLOAD_ALSC_P0 = 2,
    E_SHAD_MLOAD_YUV_GM = 3,
    E_SHAD_MLOAD_ROI_GM = 4,
    E_SHAD_MLOAD_WDR_LOC = 5,
    E_SHAD_MLOAD_WDR_TBL0 = 6,
    E_SHAD_MLOAD_WDR_TBL1 = 7,
    E_SHAD_MLOAD_WDR_TBL2 = 8,
    E_SHAD_MLOAD_GM12TO10 = 9,
    E_SHAD_MLOAD_MAX = 10,
} I6DC_MloadShadEnum_e;

typedef struct
{
    I6DCMLoadLayout_t tShd __attribute__((aligned(16)));
    u8 iDirty[10];
} __attribute__((aligned(16))) I6DC_tDrvMloadShd_t;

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

int HalMloadLayoutGetSize(I6DC_IspMloadID_e eIds);

I6DC_IspMloadID_e HalMloadConvertIDs(I6DC_MloadShadEnum_e eMloadShdEnumId);

void *HalMloadLayoutConvertBuffAddr(I6DC_IspMloadID_e eIds, I6DCMLoadLayout_t *pMloadLayoutShd);

int HalIspMloadTableShadSet(MLOAD_IQ_MEM *mload_mem_cfg, I6DC_tDrvMloadShd_t *pMloadShd, u32 nMloadIdActType);

int HalSclMloadTableShadSet(MLOAD_IQ_MEM *mload_mem_cfg, I6DC_tDrvMloadShd_t *pMloadShd, u32 nMloadIdActType);

int HalMloadTableSet(I6DC_IspMloadID_e idx, const u16 *table, MLOAD_IQ_MEM *mload_mem_cfg);

const u16 *HalMloadTableGet(I6DC_IspMloadID_e idx, MLOAD_IQ_MEM *mload_mem_cfg);

int HalMloadGetMaxShdNum(void);

int HalIspMloadApply(u32 nDevId, MloadCmdqIf_t *pCmqInterface_t, MLOAD_IQ_MEM *mload_mem_cfg);

int HalSclMloadApply(MloadCmdqIf_t *pCmqInterface_t, MLOAD_IQ_MEM *mload_mem_cfg);

int HalSclWaitMloadIdle(MloadCmdqIf_t *pCmqInterface_t, u32 timeout);

int HalMloadRead(u32 nDevId, u16 nRegBase, int nDataWidth, int id, int sram_offset, ISP_MLOAD_OUTPUT *output);

int HalMloadGetIdTableAmount(MLOAD_IQ_MEM *mload_mem_cfg, int id);

int HalMloadGetWdrSize(void);

int HalMloadUtInitShdContent(I6DC_tDrvMloadShd_t *pMloadShd, char cPattern);

#endif
