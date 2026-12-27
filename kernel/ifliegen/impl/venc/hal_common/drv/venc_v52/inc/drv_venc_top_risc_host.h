#ifndef _DRV_VENC_TOP_RISC_HOST_H_
#define _DRV_VENC_TOP_RISC_HOST_H_


#include "mhve_def.h"

void DRV_VENC_TOP_RiscHostSendMbx(void);

E_CODEC_RET DRV_VENC_TOP_RiscHostFwInit(void *pDevPtr, uint8 u8Resume);

E_CODEC_RET DRV_VENC_TOP_RiscHostFwDeInit(void);

E_CODEC_RET DRV_VENC_TOP_RiscHostFwSuspend(void);

void DRV_VENC_TOP_RiscHostReciveMbx(u32 irq, void *data);

#endif
