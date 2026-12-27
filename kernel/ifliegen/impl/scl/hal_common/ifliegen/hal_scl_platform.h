#ifndef _HAL_SCL_PLATFORM_H_
#define _HAL_SCL_PLATFORM_H_

typedef struct MI_SCL_DevAttr_s MI_SCL_DevAttr_t;
typedef struct MI_SYS_WindowSize_s MI_SYS_WindowSize_t;

#include "mhal_scl.h"
#include "mi_common_datatype.h"
#include "mi_scl_datatype.h"
#include "mi_sys_datatype.h"

typedef enum
{
    E_HAL_SCL_RAM_TYPE_EMI = 0,
    E_HAL_SCL_RAM_TYPE_IMI = 1,
    E_HAL_SCL_RAM_TYPE_MAX = 2,
} HAL_SCL_CHIP_RamType_e;

MI_BOOL HAL_SCL_PLATFORM_SupportRdmaCrop(MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_U32 u32BindMode, MI_SYS_CompressMode_e eCompressMode);

MI_BOOL HAL_SCL_PLATFORM_SupportOutputCrop(MI_SCL_IMPL_SourceSelect_e eSrcSelect);

MI_BOOL HAL_SCL_PLATFORM_DevSupportRot(MI_U32 u32SclSrcMask);

MI_BOOL HAL_SCL_PLATFORM_DevSupportInputCE(MI_U32 u32SclSrcMask, MI_SYS_CompressMode_e eCompressMode);

MI_BOOL HAL_SCL_PLATFORM_SupportInputCE(MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_SYS_CompressMode_e eCompressMode);

MI_BOOL HAL_SCL_PLATFORM_SupportOutputCE(MI_SYS_CompressMode_e eCompressMode);

MI_BOOL HAL_SCL_PLATFORM_SupportInputBufferConfig(MI_SCL_IMPL_SourceSelect_e eSrcSelect);

MI_BOOL HAL_SCL_PLATFORM_SupportInputImiEmiMode(MI_SCL_IMPL_SourceSelect_e eSrcSelect);

MI_BOOL HAL_SCL_PLATFORM_SupportInputIspRealTime(MI_SCL_IMPL_SourceSelect_e eSrcSelect);

MI_BOOL HAL_SCL_PLATFORM_SupportInputHvpRealTime(MI_SCL_IMPL_SourceSelect_e eSrcSelect);

MI_BOOL HAL_SCL_PLATFORM_SupportInputYuvRealTime(MI_SCL_IMPL_SourceSelect_e eSrcSelect);

MI_BOOL HAL_SCL_PLATFORM_SupportInputRingMode(MI_SCL_IMPL_SourceSelect_e eSrcSelect);

MI_BOOL HAL_SCL_PLATFORM_SupportInputLowlatency(MI_SCL_IMPL_SourceSelect_e eSrcSelect);

MI_BOOL HAL_SCL_PLATFORM_SupportMirrorPixel(MI_BOOL bMirror, MI_SYS_PixelFormat_e ePixelFormat);

MI_BOOL HAL_SCL_PLATFORM_SupportInputPixel(MI_SCL_DEV devId, MI_SYS_Rotate_e eRotate, MI_SYS_CompressMode_e eCompressMode, MI_SYS_PixelFormat_e ePixelFormat);

MI_BOOL HAL_SCL_PLATFORM_SupportOutputPixel(MI_SCL_HWSclId_e eHWSclId, MI_SYS_CompressMode_e eCompressMode, MI_SYS_PixelFormat_e ePixelFormat);

MI_BOOL HAL_SCL_PLATFORM_SupportClk(MI_SCL_IMPL_ClkType_e enClk);

MI_S32 HAL_SCL_PLATFORM_GetOutputByteWriteAlign(MI_SYS_PixelFormat_e ePixelFormat, MI_U32 *pHwLimitByteAlign);

MI_BOOL HAL_SCL_PLATFORM_SupportOutputRing(MHalSclDmaPort_e eSclId);

MI_BOOL HAL_SCL_PLATFORM_MultiDevIdSupport(MI_SCL_DEV MultiDevId);

MI_BOOL HAL_SCL_PLATFORM_SupportJpeRealTimePixel(MI_SYS_PixelFormat_e eLockPixel, MI_SYS_PixelFormat_e eJpePixel);

MI_S32 HAL_SCL_PLATFORM_GetOsdHwLimitStride(MI_U32 *pOsdHwLimitStride);

MI_S32 HAL_SCL_PLATFORM_GetFrameIndex(MHalSclWDMAType_e enWdmaType, MI_U32 u32SequenceNumber, MI_U32 *pu32FrameIndex);

MI_S32 HAL_SCL_PLATFORM_GetInCropXYPixelAlign(MI_SYS_BindType_e eBindType, MI_SYS_PixelFormat_e ePixelFormat, MI_SYS_CompressMode_e eCompressMode, MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_SYS_WindowSize_t *pstWinAlign);

MI_S32 HAL_SCL_PLATFORM_GetInWidthPixelAlign(MI_SYS_BindType_e eBindType, MI_SYS_PixelFormat_e ePixelFormat, MI_SYS_CompressMode_e eCompressMode, MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_SYS_WindowSize_t *pstWinAlign);

MI_S32 HAL_SCL_PLATFORM_GetBufferWinAlign(MI_SYS_BindType_e eBindType, MI_SYS_PixelFormat_e ePixelFormat, MI_SYS_CompressMode_e eCompressMode, MI_SYS_WindowSize_t *pstBufferWinAlign);

MI_S32 HAL_SCL_PLATFORM_GetDevSrcSelectMask(MI_SCL_DEV devId, MI_U32 *pu32SrcSelectMask);

MI_U32 HAL_SCL_PLATFORM_CalcSubDevSclHw(MI_U32 u32SubDevIndex, MI_SCL_DevAttr_t *pstOrgSclDevAttr, MI_SCL_DevAttr_t *pstSubDevSclDevAttr);

MI_S32 HAL_SCL_PLATFORM_GetInputMaxWidth(MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_U16 *pu16InputMaxWidth);

MI_S32 HAL_SCL_PLATFORM_GetOutputMaxWidth(MI_SCL_HWSclId_e eHWSclId, MI_SYS_CompressMode_e eCompressMode, MI_U16 *pu16OutputMaxWidth);

HAL_SCL_CHIP_RamType_e HAL_SCL_PLATFORM_SupportEmiImi(void);

MI_BOOL HAL_SCL_PLATFORM_SupportDDALineBufMd(MHalSclDdaHvspConfig_t *pstSize, MI_U16 u16Linebuf);

MI_BOOL HAL_SCL_PLATFORM_SupportMultiRing(void);

MI_S32 HAL_SCL_PLATFORM_GetScalingdownMaxMultiples(MI_U16 *u16MaxMultiples);

MI_S32 HAL_SCL_PLATFORM_GetOutputMinSize(MI_SCL_HWSclId_e eHWSclId, MI_U16 *pu16OutputMinWidth, MI_U16 *pu16OutputMinHeight);

MI_S32 HAL_SCL_PLATFORM_GetOutWidthPixelAlign(MI_SCL_HWSclId_e eHwSclId, MI_SYS_PixelFormat_e ePixelFormat, MI_U16 *u16WAlign);

MI_S32 HAL_SCL_PLATFORM_GetHvspInWidthPixelAlign(MI_U16 *u16WAlign);

MI_S32 HAL_SCL_PLATFORM_GetYOnlyPixelFmtPlaneNum(void);

MI_BOOL HAL_SCL_PLATFORM_SupportDfsClk(void);

MI_BOOL HAL_SCL_PLATFORM_DevSupportPort(MI_SCL_DEV DevId, MI_U32 u32NeedUseHWOutPortMask);

MI_BOOL HAL_SCL_PLATFORM_SupportRotReAttach(void);

MI_BOOL HAL_SCL_PLATFORM_SupportMultiRingMirror(MI_BOOL bMirror);

MI_BOOL HAL_SCL_PLATFORM_SupportMultiRingFlip(MI_BOOL bFlip);

MI_BOOL HAL_SCL_PLATFORM_SupportMultiRingPixel(MI_SYS_PixelFormat_e ePixelFormat);

MI_BOOL HAL_SCL_PLATFORM_SupportPtsFifo(void);

MI_BOOL HAL_SCL_PLATFORM_SupportVencEntryPts(void);

MI_BOOL HAL_SCL_PLATFORM_RdmaLimitWidth(MI_U16 u16InputWidth);

MI_BOOL HAL_SCL_PLATFORM_SupportBlockBase(void);

MI_BOOL HAL_SCL_PLATFORM_SupportRdmaSetPixfmtMinAlign(void);

MI_BOOL HAL_SCL_PLATFORM_SupportRealtimeH26x(void);

MI_S32 HAL_SCL_PLATFORM_GetInputMaxHeight(MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_U16 *pu16InputMaxHeight);
MI_S32 HAL_SCL_PLATFORM_GetOutputMaxHeight(MI_SCL_HWSclId_e eHWSclId, MI_SYS_CompressMode_e eCompressMode, MI_U16 *pu16OutputMaxHeight);
MI_S32 HAL_SCL_PLATFORM_GetSourcePatternDev(MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_U32 *pu32PatDevId);
#endif
