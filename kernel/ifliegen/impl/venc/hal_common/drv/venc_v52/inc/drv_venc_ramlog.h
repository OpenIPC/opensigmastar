#ifndef _DRV_VENC_RAMLOG_H_
#define _DRV_VENC_RAMLOG_H_

typedef struct DRV_VENC_DEV_S_s DRV_VENC_DEV_S_t;

#include "hal_venc_common.h"
#include "mhve_def.h"

E_CODEC_RET DRV_VENC_RAMLOG_Regist(DRV_VENC_DEV_S_t *pstDrvVencDev);

E_CODEC_RET DRV_VENC_RAMLOG_UnRegist(DRV_VENC_DEV_S_t *pstDrvVencDev);

E_CODEC_RET DRV_VENC_RAMLOG_Init(void);

E_CODEC_RET DRV_VENC_RAMLOG_DeInit(void);

E_CODEC_RET DRV_VENC_RAMLOG_Thread(uint8 *u8Path);

void DRV_VENC_RAMLOG_StopThread(void);

void DRV_VENC_RAMLOG_DumplogCtrl(uint8 u8UartEn, uint8 u8DumpLogEn);

E_CODEC_RET DRV_VENC_RAMLOG_DumplogInit(DRV_VENC_DEV_S_t *pstDrvVencDev, ST_VENC_BUF *pstTopRiscDumpLogBuf);

E_CODEC_RET DRV_VENC_RAMLOG_DumplogDeInit(void);

#endif
