#ifndef _MI_DIVP_H_
#define _MI_DIVP_H_

#include "mi_divp_datatype.h"

#define DIVP_MAJOR_VERSION 2
#define DIVP_SUB_VERSION 4
#define MACRO_TO_STR(macro) #macro
#define DIVP_VERSION_STR(major_version,sub_version) ({char *tmp = sub_version/100 ? "mi_divp_version_" MACRO_TO_STR(major_version)"." MACRO_TO_STR(sub_version) : sub_version/10 ? "mi_divp_version_" MACRO_TO_STR(major_version)".0" MACRO_TO_STR(sub_version) : "mi_divp_version_" MACRO_TO_STR(major_version)".00" MACRO_TO_STR(sub_version);tmp;})
#define MI_DIVP_API_VERSION DIVP_VERSION_STR(DIVP_MAJOR_VERSION,DIVP_SUB_VERSION)

#ifdef __cplusplus
extern "C" {
#endif

MI_S32 MI_DIVP_CreateChn(MI_DIVP_CHN DivpChn, MI_DIVP_ChnAttr_t *pstAttr);

MI_S32 MI_DIVP_DestroyChn(MI_DIVP_CHN DivpChn);

MI_S32 MI_DIVP_SetChnAttr(MI_DIVP_CHN DivpChn, MI_DIVP_ChnAttr_t *pstAttr);

MI_S32 MI_DIVP_GetChnAttr(MI_DIVP_CHN DivpChn, MI_DIVP_ChnAttr_t *pstAttr);

MI_S32 MI_DIVP_StartChn(MI_DIVP_CHN DivpChn);

MI_S32 MI_DIVP_StopChn(MI_DIVP_CHN DivpChn);

MI_S32 MI_DIVP_SetOutputPortAttr(MI_DIVP_CHN DivpChn, MI_DIVP_OutputPortAttr_t *pstOutputPortAttr);

MI_S32 MI_DIVP_GetOutputPortAttr(MI_DIVP_CHN DivpChn, MI_DIVP_OutputPortAttr_t *pstOutputPortAttr);

MI_S32 MI_DIVP_RefreshChn(MI_DIVP_CHN DivpChn);

MI_S32 MI_DIVP_StretchBuf(MI_DIVP_DirectBuf_t *pstSrcBuf, MI_SYS_WindowRect_t *pstSrcCrop,
                          MI_DIVP_DirectBuf_t *pstDstBuf);

MI_S32 MI_DIVP_InitDev(MI_DIVP_InitParam_t *pstInitParam);

MI_S32 MI_DIVP_DeInitDev(void);

#ifdef __cplusplus
}
#endif

#endif
