#ifndef _MI_LDC_BLENDING_H_
#define _MI_LDC_BLENDING_H_

MI_BOOL MI_LDC_BLENDING_IsBlendBin(MI_LDC_BIN_Config_t *pstBin);
MI_BOOL MI_LDC_BLENDING_NeedBlend(MI_LDC_IMPL_ViewRes_t *pstViewRes);
MI_S32 MI_LDC_BLENDING_Init(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ViewRes_t *pstViewRes);
void MI_LDC_BLENDING_DeInit(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ViewRes_t *pstViewRes);
MI_S32 MI_LDC_BLENDING_Blend(MI_LDC_IMPL_ChnInfo_t *pstChnInfo, MI_LDC_IMPL_ViewRes_t *pstViewRes, MI_SYS_FrameData_t *pstFrame);

#endif
