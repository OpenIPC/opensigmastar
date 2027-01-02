#ifndef _IMPL_ISP_HAL_COMMON_LIBCAMERA_MODULE_H_
#define _IMPL_ISP_HAL_COMMON_LIBCAMERA_MODULE_H_

#include "mi_common_datatype.h"
#include "mhal_common.h"
#include "../cus3a/isp_cus3a_if.h"
#include "isp_cus3a_sync.h"

unsigned long LIBCAMERA_MODULE_IspGetRiuAddrBase(void);
u32 LIBCAMERA_MODULE_GetMiuSelBoundry(void);
const char *LIBCAMERA_MODULE_GetIspRootPath(void);
int LIBCAMERA_MODULE_CameraReadIqData(int nCh, void *pBuf, unsigned int nBufSize);
int LIBCAMERA_MODULE_DriverInit(void);
void LIBCAMERA_MODULE_DriverExit(void);
MS_S32 LIBCAMERA_PROXY_DriverInit(void);
MS_S32 LIBCAMERA_PROXY_DriverExit(void);
void _LIBCAMERA_POLL_IspmidFeLockInit(u32 nDev);
void _LIBCAMERA_POLL_IspmidFeLockRelease(u32 nDev);
void _LIBCAMERA_POLL_IspmidFeLock(u32 nDev);
void _LIBCAMERA_POLL_IspmidFeUnlock(u32 nDev);
void LIBCAMERA_POLL_IspAddFeNode(void);
void LIBCAMERA_POLL_IspRemoveFeNode(void);

#endif
