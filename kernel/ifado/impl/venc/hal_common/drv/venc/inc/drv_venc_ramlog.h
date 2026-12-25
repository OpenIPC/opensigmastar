#ifndef _IMPL_VENC_HAL_COMMON_DRV_VENC_INC_DRV_VENC_RAMLOG_H_
#define _IMPL_VENC_HAL_COMMON_DRV_VENC_INC_DRV_VENC_RAMLOG_H_

#include "../../../hal/common/inc/mhve_def.h"
#include "cam_fs_wrapper.h"
#include "drv_venc_dev.h"

#define DRV_VENC_RAMLOG_USER_MAX 1

typedef enum
{
    E_DRV_RAMLOG_STATUS_INIT = 0,
    E_DRV_RAMLOG_STATUS_RUNING = 1,
    E_DRV_RAMLOG_STATUS_JOIN = 2,
    E_DRV_RAMLOG_STATUS_DEINIT = 3,
} E_DRV_RAMLOG_STATUS;

typedef enum
{
    E_DRV_RAMLOG_PARAM_SIZE_NONE = 0,
    E_DRV_RAMLOG_PARAM_SIZE_4BYTE = 4,
    E_DRV_RAMLOG_PARAM_SIZE_8BYTE = 8,
    E_DRV_RAMLOG_PARAM_SIZE_STRING = 255,
} E_DRV_RAMLOG_PARAM_SIZE;

typedef struct
{
    uint8 u8DevId;
    uint16 u16LastLogCnt;
    void *pStartAddr;
    void *pEndAddr;
    uint32 u32Size;
    void *pCurAddr;
    EncMMACB *pstMmaCb;
} ST_DrvVencRamlogUser;

typedef struct
{
    E_DRV_RAMLOG_STATUS eRamlogRun;
    uint8 u8RamlogUserCnt;
    CamOsThread stCheckStatusThread;
    CamOsMutex_t stRamlogMutex;
    ST_DrvVencRamlogUser stDrvVencRamlogUser[DRV_VENC_RAMLOG_USER_MAX];
    CamFsFd pu8Fd;
    uint8 u8DumpRamlog;
} ST_DrvVencRamlog;

E_CODEC_RET DrvVencRamlogRegist(ST_DrvVencDev *pstDrvVencDev);

E_CODEC_RET DrvVencRamlogUnRegist(ST_DrvVencDev *pstDrvVencDev);

E_CODEC_RET DrvVencRamlogInit(void);

E_CODEC_RET DrvVencRamlogDeInit(void);

E_CODEC_RET DrvVencStarRamlogthread(uint8 *u8Path);

void DrvVencStopRamlogthread(void);

#endif
