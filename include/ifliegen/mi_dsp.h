#ifndef _MI_DSP_H_
#define _MI_DSP_H_

#include "mi_dsp_datatype.h"

#define DSP_MAJOR_VERSION 3
#define DSP_SUB_VERSION 2
#define MACRO_TO_STR(macro) #macro
#define DSP_VERSION_STR(major, sub) \
    ((sub) >= 100 ? "mi_dsp_version_" MACRO_TO_STR(major) "." MACRO_TO_STR(sub) \
     : (sub) >= 10 ? "mi_dsp_version_" MACRO_TO_STR(major) ".0" MACRO_TO_STR(sub) \
                   : "mi_dsp_version_" MACRO_TO_STR(major) ".00" MACRO_TO_STR(sub))
#define MI_DSP_API_VERSION DSP_VERSION_STR(DSP_MAJOR_VERSION, DSP_SUB_VERSION)

#ifdef __cplusplus
extern "C" {
#endif

MI_S32 MI_DSP_CreateDev(MI_DSP_DEV_e eDspDev, MI_DSP_DevAttr_t *pstDspDevAttr, CUST_READ_FUNC pReadFunc, char *pCtx,
                        MI_U32 fwSize);
MI_S32 MI_DSP_DestroyDev(MI_DSP_DEV_e eDspDev);
MI_S32 MI_DSP_Invoke(MI_DSP_DEV_e eDspDev, MI_DSP_BufVector_t *pstInputBuf, MI_DSP_BufVector_t *pstOutputBuf,
                     MI_DSP_PARAM_t *pstParam, MI_DSP_PRI_e ePri, MI_U16 u16TimeOutMs);
MI_S32 MI_DSP_InvokeAsync(MI_DSP_DEV_e eDspDev, MI_DSP_BufVector_t *pstInputBuf, MI_DSP_BufVector_t *pstOutputBuf,
                          MI_DSP_PARAM_t *pstParam, MI_DSP_PRI_e ePri, MI_U32 *u32Fence);
MI_S32 MI_DSP_WaitDone(MI_DSP_DEV_e eDspDev, MI_DSP_PRI_e ePri, MI_U32 u32Fence, MI_U32 u32TimeOutMs);

#ifdef __cplusplus
}
#endif

#endif
