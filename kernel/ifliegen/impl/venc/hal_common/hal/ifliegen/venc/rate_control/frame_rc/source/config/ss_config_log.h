#ifndef _SS_CONFIG_LOG_H_
#define _SS_CONFIG_LOG_H_

typedef struct FWRISCVIF_HalVencHwReg_s FWRISCVIF_HalVencHwReg_t;
typedef struct _frame_param_ frame_param_t;

#include "mhve_def.h"

int ss_config_show_ven_para_info(PROC_PRINT pFunc, void *handle, venc_rc_seq_param_t *p_seq_reg_param, FWRISCVIF_HalVencHwReg_t *p_hw_reg, frame_param_t *p_frame_param);

#endif
