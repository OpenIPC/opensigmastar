#ifndef _IVE_COMMON_H_
#define _IVE_COMMON_H_

#define MI_MODULE_NAME "ive"

#include <pthread.h>

#include "cam_os_wrapper.h"
#include "mve.h"
#include "mve_extra.h"
#include "ive_ioctl.h"
#include "mi_ive_debug_interspace.h"
#include "mi_print.h"

#define IVE_HANDLE_MAX   256
#define IVE_PLANE_MAX    3
#define IVE_VERSION_TEXT "openipc"

#define IVE_BUF_BY_CPU 1
#define IVE_BUF_BY_HW  2

typedef struct
{
    MI_S32                  s32MiPollFd[IVE_HANDLE_MAX];
    MI_IVE_UserDebugInfo_t *pDebugInfo[IVE_HANDLE_MAX];
    struct mve_handle      *pstMveHandle[IVE_HANDLE_MAX];
    CamOsAtomic_t           stHandleStatus[IVE_HANDLE_MAX];
    MI_PHY                  u64BbglurMidPhy[IVE_HANDLE_MAX];
    MI_U32                  u32BbglurMemSize[IVE_HANDLE_MAX];
} MI_IVE_WrapperData_t;

#define IVE_COUNT(hHandle, op, field)                                                       \
    do                                                                                      \
    {                                                                                       \
        MI_IVE_UserDebugInfo_t *pstInfo = g_stWrapperData.pDebugInfo[hHandle];              \
        if (pstInfo)                                                                        \
            pstInfo->field[MI_IVE_DEBUG_GetOpRecordIdx(hHandle, MI_IVE_DEBUG_OP_##op)]++;   \
    } while (0)

MI_S32 _MI_IVE_GetPlaneSize(MI_IVE_Image_t *pstImage, MI_U32 *pu32Size);

#pragma GCC visibility push(default)

extern MI_IVE_WrapperData_t g_stWrapperData;
extern pthread_mutex_t      g_stHandleMutex;

MI_U8  MI_IVE_DEBUG_GetOpRecordIdx(MI_IVE_HANDLE hHandle, MI_IVE_DEBUG_Op_e eOp);
void   MI_IVE_DEBUG_InitUsrDbgInfo(MI_IVE_HANDLE hHandle, void *pDebugMemUsrVa);
void   MI_IVE_DEBUG_DeinitUsrDbgInfo(MI_IVE_HANDLE hHandle);
MI_S32 MI_IVE_API_ENTER(MI_IVE_HANDLE hHandle, MI_IVE_DEBUG_Op_e eOp, MI_U16 u16CurWidth, MI_U16 u16CurHeight);
MI_S32 MI_IVE_API_EXIT(MI_IVE_HANDLE hHandle, MI_IVE_DEBUG_Op_e eOp);
MI_S32 MI_IVE_ConvertMveReturn(MI_S32 s32MveRet);
void   MI_IVE_AssginMveImage(MI_IVE_Image_t *pstMveImage, MI_IVE_Image_t *pstIveImage);
void   MI_IVE_AssginMveBuffer(MI_IVE_MemInfo_t *pstMveBuf, MI_IVE_MemInfo_t *pstIveBuf);
MI_S32 MI_IVE_FlushExternalMem(void *pFlushVA, MI_U32 u32FlushSize);
MI_S32 MI_IVE_FlushInput(MI_IVE_Image_t *pstImage, MI_S8 bUseHw);
void   MI_IVE_FlushSetOutput(MI_IVE_Image_t *pstImage, MI_IVE_Image_t *pstImage1, MI_IVE_Image_t *pstImage2, MI_S8 bUseHw);
MI_S32 _MI_IVE_CreateInit(MI_IVE_HANDLE hHandle);

MI_S32 MI_IVE_CheckHandle(MI_IVE_HANDLE hHandle);
MI_S32 MI_IVE_CheckHwFilter(MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_FilterCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckFilter(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                          MI_IVE_FilterCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckHwCSC(MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_CscCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckCSC(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                       MI_IVE_CscCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckHwFilterAndCSC(MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                                  MI_IVE_FilterAndCscCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckFilterAndCSC(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                                MI_IVE_FilterAndCscCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckHwSobel(MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstH, MI_IVE_DstImage_t *pstDstV,
                           MI_IVE_SobelCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckSobel(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstH,
                         MI_IVE_DstImage_t *pstDstV, MI_IVE_SobelCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckHwMagAndAng(MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstMag, MI_IVE_DstImage_t *pstDstAng,
                               MI_IVE_MagAndAngCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckMagAndAng(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstMag,
                             MI_IVE_DstImage_t *pstDstAng, MI_IVE_MagAndAngCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckHwDilate(MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_DilateCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckDilate(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                          MI_IVE_DilateCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckHwErode(MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_ErodeCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckErode(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                         MI_IVE_ErodeCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckHwThresh(MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_ThreshCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckThresh(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                          MI_IVE_ThreshCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckHwAnd(MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst);
MI_S32 MI_IVE_CheckAnd(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                       MI_IVE_DstImage_t *pstDst);
MI_S32 MI_IVE_CheckHwSub(MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst,
                         MI_IVE_SubCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckSub(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                       MI_IVE_DstImage_t *pstDst, MI_IVE_SubCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckHwOr(MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst);
MI_S32 MI_IVE_CheckOr(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                      MI_IVE_DstImage_t *pstDst);
MI_S32 MI_IVE_CheckHwInteg(MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_IntegCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckInteg(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                         MI_IVE_IntegCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckHwHist(MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstMemInfo_t *pstDst);
MI_S32 MI_IVE_CheckHist(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstMemInfo_t *pstDst);
MI_S32 MI_IVE_CheckHwThreshS16(MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_ThreshS16Ctrl_t *pstCtrl);
MI_S32 MI_IVE_CheckThreshS16(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                             MI_IVE_ThreshS16Ctrl_t *pstCtrl);
MI_S32 MI_IVE_CheckHwThreshU16(MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_ThreshU16Ctrl_t *pstCtrl);
MI_S32 MI_IVE_CheckThreshU16(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                             MI_IVE_ThreshU16Ctrl_t *pstCtrl);
MI_S32 MI_IVE_CheckHw16To8Bit(MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MI_IVE_16bitTo8BitCtrl_t *pstCtrl);
MI_S32 MI_IVE_Check16To8Bit(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                            MI_IVE_16bitTo8BitCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckHwOrdStatFilter(MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                                   MI_IVE_OrdStatFilter_t *pstCtrl);
MI_S32 MI_IVE_CheckOrdStatFilter(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                                 MI_IVE_OrdStatFilter_t *pstCtrl);
MI_S32 MI_IVE_CheckHwMap(MI_IVE_SrcImage_t *pstSrc, MI_IVE_SrcMemInfo_t *pstMap, MI_IVE_DstImage_t *pstDst);
MI_S32 MI_IVE_CheckMap(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_SrcMemInfo_t *pstMap,
                       MI_IVE_DstImage_t *pstDst);
MI_S32 MI_IVE_CheckEqualizeHist(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                                MI_IVE_EqualizeHistCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckHwAdd(MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst,
                         MI_IVE_AddCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckAdd(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                       MI_IVE_DstImage_t *pstDst, MI_IVE_AddCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckHwXor(MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst);
MI_S32 MI_IVE_CheckXor(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                       MI_IVE_DstImage_t *pstDst);
MI_S32 MI_IVE_CheckHwNcc(MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstMemInfo_t *pstDst);
MI_S32 MI_IVE_CheckNcc(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                       MI_IVE_DstMemInfo_t *pstDst);
MI_S32 MI_IVE_CheckCcl(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcDst, MI_IVE_DstMemInfo_t *pstBlob,
                       MI_IVE_CclCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckGmm(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstFg,
                       MI_IVE_DstImage_t *pstBg, MI_IVE_MemInfo_t *pstModel, MI_IVE_GmmCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckCannyHysEdge(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstEdge,
                                MI_IVE_DstMemInfo_t *pstStack, MI_IVE_CannyHysEdgeCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckCannyEdge(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstEdge, MI_IVE_MemInfo_t *pstStack);
MI_S32 MI_IVE_CheckHwLbp(MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst,
                         MI_IVE_LbpCtrrl_t *pstCtrl);
MI_S32 MI_IVE_CheckLbp(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                       MI_IVE_DstImage_t *pstDst, MI_IVE_LbpCtrrl_t *pstCtrl);
MI_S32 MI_IVE_CheckNormGrad(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDstH,
                            MI_IVE_DstImage_t *pstDstV, MI_IVE_DstImage_t *pstDstHV, MI_IVE_NormGradCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckLkOpticalFlow(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcPre, MI_IVE_SrcImage_t *pstSrcCur,
                                 MI_IVE_SrcMemInfo_t *pstPoint, MI_IVE_MemInfo_t *pstMv,
                                 MI_IVE_LkOpticalFlowCtrl_t *pstLCtrl);
MI_S32 MI_IVE_CheckHwSad(MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstSad,
                         MI_IVE_DstImage_t *pstThr, MI_IVE_SadCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckSad(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                       MI_IVE_DstImage_t *pstSad, MI_IVE_DstImage_t *pstThr, MI_IVE_SadCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckResize(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                          MVE_IVE_ResizeCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckHwBernsen(MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst, MVE_IVE_BernsenCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckBernsen(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                           MVE_IVE_BernsenCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckHwAdpThresh(MI_IVE_SrcImage_t *pstSrc, MI_IVE_SrcImage_t *pstInteg, MI_IVE_DstImage_t *pstDst,
                               MVE_IVE_AdpThreshCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckAdpThresh(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_SrcImage_t *pstInteg,
                             MI_IVE_DstImage_t *pstDst, MVE_IVE_AdpThreshCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckLineFilterHor(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcDst,
                                 MVE_IVE_LineFilterHorCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckLineFilterVer(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcDst,
                                 MVE_IVE_LineFilterVerCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckNoiseRemoveHor(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcDst,
                                  MVE_IVE_NoiseRemoveHorCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckNoiseRemoveVer(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcDst,
                                  MVE_IVE_NoiseRemoveVerCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckAcc(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc0, MI_IVE_SrcImage_t *pstSrc1,
                       MI_IVE_DstImage_t *pstDst, MVE_IVE_AccCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckHwBat(MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstMemInfo_t *pstDstH, MI_IVE_DstMemInfo_t *pstDstV,
                         MVE_IVE_BatCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckBat(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstMemInfo_t *pstDstH,
                       MI_IVE_DstMemInfo_t *pstDstV, MVE_IVE_BatCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckHwMatrixTransform(MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_SrcImage_t *pstSrc3,
                                     MI_IVE_DstImage_t *pstDst1, MI_IVE_DstImage_t *pstDst2, MI_IVE_DstImage_t *pstDst3,
                                     MI_IVE_MatrTranfCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckMatrixTransform(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                                   MI_IVE_SrcImage_t *pstSrc3, MI_IVE_DstImage_t *pstDst1, MI_IVE_DstImage_t *pstDst2,
                                   MI_IVE_DstImage_t *pstDst3, MI_IVE_MatrTranfCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckHwImageDot(MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_DstImage_t *pstDst);
MI_S32 MI_IVE_CheckImageDot(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                            MI_IVE_DstImage_t *pstDst);
MI_S32 MI_IVE_CheckHwAlphaBlending(MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2, MI_IVE_SrcImage_t *pstAlpha,
                                   MI_IVE_DstImage_t *pstDst);
MI_S32 MI_IVE_CheckAlphaBlending(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                                 MI_IVE_SrcImage_t *pstAlpha, MI_IVE_DstImage_t *pstDst);
MI_S32 MI_IVE_CheckShiftDetector(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc1, MI_IVE_SrcImage_t *pstSrc2,
                                 MI_IVE_DstImage_t *pstDstX, MI_IVE_DstImage_t *pstDstY,
                                 MI_IVE_SHIFT_DETECT_CTRL_t *pstCtrl);
MI_S32 MI_IVE_CheckHwBGBlur(MI_IVE_SrcImage_t *pstSrcYMask, MI_IVE_SrcImage_t *pstSrcUvMask,
                            MI_IVE_SrcImage_t *pstSrcOri, MI_IVE_SrcImage_t *pstSrcRepBg, MI_IVE_DstImage_t *pstDst,
                            MI_IVE_BgBlurCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckBGBlur(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrcYMask, MI_IVE_SrcImage_t *pstSrcUvMask,
                          MI_IVE_SrcImage_t *pstSrcOri, MI_IVE_SrcImage_t *pstSrcRepBg, MI_IVE_DstImage_t *pstDst,
                          MI_IVE_BgBlurCtrl_t *pstCtrl);
MI_S32 MI_IVE_CheckMedianFilter(MI_IVE_HANDLE hHandle, MI_IVE_SrcImage_t *pstSrc, MI_IVE_DstImage_t *pstDst,
                                MI_IVE_MedianFilterCtrl_t *pstCtrl);

#pragma GCC visibility pop

#endif
