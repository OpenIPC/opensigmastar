#ifndef __MI_PSPI_H__
#define __MI_PSPI_H__

#include "mi_common_datatype.h"
#include "mi_pspi_datatype.h"

#define PSPI_MAJOR_VERSION 2
#define PSPI_SUB_VERSION 0
#define MACRO_TO_STR(macro) #macro
#define PSPI_VERSION_STR(major, sub) \
    ((sub) >= 100 ? "mi_pspi_version_" MACRO_TO_STR(major) "." MACRO_TO_STR(sub) \
     : (sub) >= 10 ? "mi_pspi_version_" MACRO_TO_STR(major) ".0" MACRO_TO_STR(sub) \
                   : "mi_pspi_version_" MACRO_TO_STR(major) ".00" MACRO_TO_STR(sub))
#define MI_PSPI_API_VERSION PSPI_VERSION_STR(PSPI_MAJOR_VERSION, PSPI_SUB_VERSION)

#ifdef __cplusplus
extern "C" {
#endif

MI_S32 MI_PSPI_CreateDevice(MI_PSPI_DEV stPspiDev, MI_PSPI_Param_t *pstPspiParam);
MI_S32 MI_PSPI_DestroyDevice(MI_PSPI_DEV stPspiDev);
MI_S32 MI_PSPI_Transfer(MI_PSPI_DEV stPspiDev, MI_PSPI_Msg_t *pstMsg);
MI_S32 MI_PSPI_SetDevAttr(MI_PSPI_DEV stPspiDev, MI_PSPI_Param_t *pstPspiParam);
MI_S32 MI_PSPI_SetOutputAttr(MI_PSPI_DEV stPspiDev, MI_PSPI_OutputAttr_t *stOutputAttr);
MI_S32 MI_PSPI_Disable(MI_PSPI_DEV stPspiDev);
MI_S32 MI_PSPI_Enable(MI_PSPI_DEV stPspiDev);

#ifdef __cplusplus
}
#endif

#endif
