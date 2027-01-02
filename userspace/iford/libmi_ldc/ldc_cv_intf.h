#ifndef _LDC_CV_INTF_H_
#define _LDC_CV_INTF_H_

#include "mi_common_datatype.h"
#include "mi_ldc_datatype.h"
#include "mi_ldc_share_datatype.h"

struct LDC_CV_Para_s
{
    MI_BOOL bCropEn;
    MI_S32 s32DistortionRatio;
    MI_S32 s32Distance;
    MI_LDC_ProjectionMode_e eProjType;
    MI_LDC_CalibConfig_t *pstCvLibCalInfo;
};

typedef struct LDC_CV_Para_s LDC_CV_Para_t;

extern __attribute__((weak)) void LDC_CV_StitchParaDeconf(mi_ldc_CvPara_t *pstCvPara);

extern __attribute__((weak)) void LDC_CV_LdcHorParaDeconf(mi_ldc_CvPara_t *pstCvPara);

#endif
