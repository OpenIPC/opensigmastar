#ifndef _DRV_VENC50_COMMON_H_
#define _DRV_VENC50_COMMON_H_

typedef struct HAL_VCODEC_COMMON_MMACB_s HAL_VCODEC_COMMON_MMACB_t;

#include "cam_os_wrapper.h"
#include "hal_venc_common.h"
#include "mhve_def.h"

typedef enum
{
    E_DRV_INST_STATUS_CREATE = 0,
    E_DRV_INST_STATUS_STREAN_ON = 1,
    E_DRV_INST_STATUS_BUSY = 2,
    E_DRV_INST_STATUS_BUSY_WITH_BUF_FULL = 3,
    E_DRV_INST_STATUS_BUSY_WITH_SLICE_DONE = 3,
    E_DRV_INST_STATUS_HW_TIMEOUT = 4,
    E_DRV_INST_STATUS_RE_ENCODE = 5,
    E_DRV_INST_STATUS_MAX = 6,
} E_DRV_INST_STATUS;

typedef enum
{
    E_VENC_IFC_FILE_Y = 0,
    E_VENC_IFC_FILE_UV = 1,
    E_VENC_IFC_FILE_Y_HEADER = 2,
    E_VENC_IFC_FILE_UV_HEADER = 3,
    E_VENC_IFC_FILE_MAX = 4,
} E_VENC_IFC_FILE;

typedef struct
{
    uint8 u8MMAHeapName[64];
    uint8 bMiuProtectHeapValid;
    uint8 u8MiuProtectExecutedCnt;
    uint32 u32MaxMiuProtectHeapSize;
    uint32 u32VencMaxMiuProtectChn;
    uint32 u32VcodecMiuProtectChn;
    CamOsMutex_t stVencAttrMutex;
} DRV_VENC50_COMMON_MiuProtectAttr_t;

DRV_VENC50_COMMON_MiuProtectAttr_t *DRV_VENC50_COMMON_MmaGetStVencMiuProtectAttr(void);

void DRV_VENC50_COMMON_MmaAttrParametersInit(void);

void DRV_VENC50_COMMON_MmaAttrParametersDeinit(void);

int DRV_VENC50_COMMON_MmaMiuProtectEnable(HAL_VCODEC_COMMON_MMACB_t *pstMmaCb);

int DRV_VENC50_COMMON_MmaMiuProtectDisable(HAL_VCODEC_COMMON_MMACB_t *pstMmaCb);

E_CODEC_RET DRV_VENC50_COMMON_50AllocateBuf(void *pstDev, uint32 u32ChnId, ST_VENC_BUF *pBuf, uint8 *pMmaHeapName, char *pu8Name, uint8 u8NeedVmap);

E_CODEC_RET DRV_VENC50_COMMON_50FreeBuf(void *pstDev, uint32 u32ChnId, ST_VENC_BUF *pBuf, uint8 *pMmaHeapName);

void *DRV_VENC50_COMMON_Phy2VirMapping(void *pstDev, uint32 u32ChnId, uint64 u64PhyAddr);

#endif
