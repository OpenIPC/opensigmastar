#ifndef _MI_SCL_DRVGETCFG_H_
#define _MI_SCL_DRVGETCFG_H_

typedef struct MI_SCL_IMPL_ChnRes_s MI_SCL_IMPL_ChnRes_t;

#include "mhal_scl.h"

void MI_SCL_DRVGETCFG_GetDdaCfg(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstChnRes);

void MI_SCL_DRVGETCFG_GetHvspCfg(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstChnRes);

void MI_SCL_DRVGETCFG_GetBufCfg(MHalSclDmaPort_e enPortId, MI_SCL_IMPL_ChnRes_t *pstChnRes);

#endif
