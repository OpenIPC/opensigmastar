#ifndef _IMPL_IVE_HAL_COMMON_DRV_IVE_SYS_H_
#define _IMPL_IVE_HAL_COMMON_DRV_IVE_SYS_H_

#include "cam_proc_wrapper.h"

void DrvSysIveAxiGet(CamProcSeqFile_t *m, void *v);

void DrvSysIveAxiSet(char *u8Buf, int nLen, void *v);

void DrvSysIveClkGet(CamProcSeqFile_t *m, void *v);

void DrvSysIveClkSet(char *u8Buf, int nLen, void *v);

#endif
