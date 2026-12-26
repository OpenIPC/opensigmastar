#include "mve_engine.h"

MI_S32 MI_IVE_BGBlur(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcYMask, MI_IVE_SrcImage_t *pstSrcUvMask,
                     MI_IVE_SrcImage_t *pstSrcOri, MI_IVE_SrcImage_t *pstSrcRepBg, MI_IVE_DstImage_t *pstDst,
                     MI_IVE_BgBlurCtrl_t *pstCtrl)
{
    MVE_LOG("this chip has no background blur");
    return MI_IVE_ERR_NOT_SUPPORT;
}
