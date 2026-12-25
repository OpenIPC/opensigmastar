#ifndef _IMPL_VENC_HAL_COMMON_DRV_VENC_INC_DRV_VENC50_COMMON_H_
#define _IMPL_VENC_HAL_COMMON_DRV_VENC_INC_DRV_VENC50_COMMON_H_

#include "../../../hal/common/inc/hal_vcodec_common.h"
#include "../../../hal/common/inc/mhve_def.h"
#include "../../../hal/ifado/venc/sstar_v5/venc/inc/hal_venc_common.h"
#include "cam_os_wrapper.h"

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
    uchar u8MMAHeapName[64];
    uint8 bMiuProtectHeapValid;
    uint8 u8MiuProtectExecutedCnt;
    uint32 u32MaxMiuProtectHeapSize;
    uint32 u32VencMaxMiuProtectChn;
    uint32 u32VcodecMiuProtectChn;
    CamOsMutex_t stVencAttrMutex;
} ST_VencMiuProtectAttr;

ST_VencMiuProtectAttr *DrvVenc50MmaGetST_VencMiuProtectAttr(void);

void DrvVenc50MmaAttrParametersInit(void);

void DrvVenc50MmaAttrParametersDeinit(void);

int DrvVenc50MmaMiuProtectEnable(EncMMACB *pstMmaCb);

int DrvVenc50MmaMiuProtectDisable(EncMMACB *pstMmaCb);

E_CODEC_RET DrvVenc50AllocateBuf(void *pstDev, uint32 u32ChnId, ST_VencBuf *pBuf, uint8 *pMmaHeapName, char *pu8Name, uint8 u8NeedVmap);

E_CODEC_RET DrvVenc50FreeBuf(void *pstDev, uint32 u32ChnId, ST_VencBuf *pBuf, uint8 *pMmaHeapName);

#endif
