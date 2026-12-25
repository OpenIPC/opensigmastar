#ifndef _MI_PSPI_H_
#define _MI_PSPI_H_

#include "mi_common.h"
#include "mi_pspi_datatype.h"

#ifdef __cplusplus
extern "C" {
#endif

MI_S32 MI_PSPI_CreateDevice(MI_PSPI_DEV stPspiDev, MI_PSPI_Param_t *stSpiParam);
MI_S32 MI_PSPI_DestroyDevice(MI_PSPI_DEV stPspiDev);
MI_S32 MI_PSPI_Transfer(MI_PSPI_DEV stPspiDev, MI_PSPI_Msg_t *pstParam);
MI_S32 MI_PSPI_SetDevAttr(MI_PSPI_DEV stPspiDev, MI_PSPI_Param_t *stSpiParam);
MI_S32 MI_PSPI_Enable(MI_PSPI_DEV stPspiDev);
MI_S32 MI_PSPI_Disable(MI_PSPI_DEV stPspiDev);
MI_S32 MI_PSPI_SetOutputAttr(MI_PSPI_OutputAttr_t *stOutputAttr);

#ifdef __cplusplus
}
#endif

#endif
