#ifndef _DRV_IVE_SYS_H_
#define _DRV_IVE_SYS_H_


#include "cam_proc_wrapper.h"

void DRV_IVE_SYS_AxiGet(CamProcSeqFile_t *m, void *v);

void DRV_IVE_SYS_AxiSet(char *u8Buf, int nLen, void *v);

void DRV_IVE_SYS_ClkGet(CamProcSeqFile_t *m, void *v);

void DRV_IVE_SYS_ClkSet(char *u8Buf, int nLen, void *v);

#endif
