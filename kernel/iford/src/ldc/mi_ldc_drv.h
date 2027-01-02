#ifndef _IMPL_LDC_MI_LDC_DRV_H_
#define _IMPL_LDC_MI_LDC_DRV_H_

#include "include/iford/mi_ldc_bin_cfg.h"
#include "include/mi_ldc_share_datatype.h"
#include "sys/mi_sys_internal.h"
#include "mi_common_datatype.h"
#include "mi_ldc_impl_datatype.h"
#include "mi_ldc_pass.h"
#include "mi_ldc_res_mgn.h"

MI_S32 MI_LDC_DRV_InBufClearPadding(mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_U32 u32Rgb888Color);

MI_S32 MI_LDC_DRV_OutBufClearPadding(MI_LDC_RES_ViewRes_t *pstLdcViewRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_U32 u32Rgb888Color);

MI_U8 MI_LDC_DRV_BinId2FrameId(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_BIN_Header_t *pstBinHead);

MI_S32 MI_LDC_DRV_LdcProcess(MI_LDC_IMPL_DevInfo_t *pstDevInfo, mi_sys_ChnInputTaskInfo_t *pstInputTask, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_LDC_PASS_ChnParam_t *pstChnParam);

MI_S32 MI_LDC_DRV_LDCParseTile(mi_ldc_MMaBuf_t *pstLdcViewInfo, mi_ldc_MMaBuf_t *pstLdcTileInfo, MI_U32 u32NumCams);

MI_S32 MI_LDC_DRV_RegisterIspCallBack(void) __attribute__((weak));

MI_S32 MI_LDC_DRV_UnRegisterIspCallBack(void) __attribute__((weak));
void MI_LDC_DRV_LdcIsr(MI_U32 nIrq, void *data);

#endif
