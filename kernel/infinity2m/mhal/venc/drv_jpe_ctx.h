#ifndef _I2M_DRV_JPE_CTX_H_
#define _I2M_DRV_JPE_CTX_H_

#include "drv_jpe_st.h"
#include "hal_jpe_defs.h"
#include "hal_jpe_st.h"
#include "mhve_def.h"

JpeCtx_t *JpeCtxAcquire(JpeDev_t *pDev);

JPE_IOC_RET_STATUS_e JpeCtxEncFireAndReturn(JpeCtx_t *pCtxIn);

JPE_IOC_RET_STATUS_e JpeCtxEncPostProc(JpeCtx_t *pCtxIn, JpeBitstreamInfo_t *pStreamInfo);

JPE_IOC_RET_STATUS_e JpeCtxStreamOn(JpeCtx_t *pCtxIn, int on);

JPE_IOC_RET_STATUS_e _JpeCtxIoctlInit(JpeCtx_t *pCtxIn, JpeCfg_t *pJpeCfg);

codec_status_e JpeCtxCheckInstanceStatus(void *pCtxIn);

#endif
