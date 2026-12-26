#ifndef _MI_VIF_MODPARAM_H_
#define _MI_VIF_MODPARAM_H_


#include "mi_common_datatype.h"

MI_S32 MI_VIF_MODPARAM_ModuleCtlInit(void);

MI_S32 MI_VIF_MODPARAM_ModuleCtlDeInit(void);

MI_S32 MI_VIF_MODPARAM_InitExtraCtlParam(void);

MI_S32 MI_VIF_MODPARAM_MulSnrRtCtlAttrInit(void);

void MI_VIF_MODPARAM_ModuleCtlAttrPrint(void);

MI_S32 MI_VIF_MODPARAM_PortCtlAttrInit(void);

MI_S32 MI_VIF_MODPARAM_DevCtlAttrInit(void);

MI_S32 MI_VIF_MODPARAM_GroupCtlAttrInit(void);

MI_S32 MI_VIF_MODPARAM_ModuleCtlAttrInit(void);

#endif
