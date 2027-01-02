#ifndef _I2M_DRV_JPE_DEV_H_
#define _I2M_DRV_JPE_DEV_H_

#include "cam_os_wrapper.h"
#include "drv_jpe_st.h"
#include "hal_jpe_defs.h"
#include "mhve_def.h"
#include <asm-generic/int-ll64.h>

int JpeDevRegister(JpeDev_t *pDev, JpeCtx_t *pCtx);

JPE_IOC_RET_STATUS_e JpeDevUnregister(JpeDev_t *pDev, JpeCtx_t *pCtx);

JPE_IOC_RET_STATUS_e JpeDevLockAndFire(JpeDev_t *pDev, JpeCtx_t *pCtxIn);

JPE_IOC_RET_STATUS_e JpeDevUnlockAfterEncDone(JpeDev_t *pDev, JpeCtx_t *pCtxIn);

codec_status_e JpeDevCheckIosStatus(JpeDev_t *pDev);

int JpeDevIsrFnx(JpeDev_t *pDev);

int JpeDevGetEngStatus(JpeDev_t *pDev, int *pStatus, u32 *phyInAddr, u32 *phyOutAddr, u32 *EncodeBufSize);

JPE_IOC_RET_STATUS_e JpeDevAddOutBuff(JpeDev_t *pDev, u32 phyOutAddr, u32 PhyOutSize);

JPE_IOC_RET_STATUS_e JpeDevEncodeCancel(JpeDev_t *pDev);

void JpeDevQuiet(JpeDev_t *pDev);

int JpeDevClkOn(JpeDev_t *mdev, int bOn);

int JpeDevClkInit(JpeDev_t *mdev, u32 uDevId);

int JpeDevClkDeinit(JpeDev_t *mdev);

int JpeDevGetResourceIrq(u32 uDevId, int *pIrq);

int jpe_dev_init(JpeDev_t *dev);

int jpe_dev_deinit(void);

#endif
