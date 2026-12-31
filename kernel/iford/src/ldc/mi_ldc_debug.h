#ifndef _IMPL_LDC_MI_LDC_DEBUG_H_
#define _IMPL_LDC_MI_LDC_DEBUG_H_

#include "sys/mi_sys_internal.h"
#include "sys/mi_sys_internal_rel.h"
#include "mi_ldc_impl_datatype.h"

extern mi_sys_ModuleDevProcfsOps_t g_stModuleProcfsOps;

void MI_LDC_DEBUG_PassGetBufCnt(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);

void MI_LDC_DEBUG_PassWriteInTaskFile(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, mi_sys_ChnInputTaskInfo_t *pstInputTask);

void MI_LDC_DEBUG_PassWriteOutTaskFile(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, mi_sys_ChnOutputTaskInfo_t *pstOutputTask);

#endif
