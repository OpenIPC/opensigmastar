#ifndef _IMPL_SYS_MI_SYS_SRAM_H_
#define _IMPL_SYS_MI_SYS_SRAM_H_

#include "../../interface/include/sys/mi_sys_impl.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_common_datatype.h"

MI_S32 MI_SYS_Sram_FreeBuf(MI_SYS_ModDev_t *pCurModDev, MI_BOOL bLock);

MI_S32 MI_SYS_Sram_PreAllocBuf(MI_SYS_ModDev_t *pCurModDev, MI_U32 u32RamSize, MI_SYS_RamTypeConf_e eRamTypeCfg);

#endif
