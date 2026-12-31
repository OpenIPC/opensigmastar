#ifndef _IMPL_SCL_HAL_COMMON_IFORD_HAL_SCL_PLATFORM_H_
#define _IMPL_SCL_HAL_COMMON_IFORD_HAL_SCL_PLATFORM_H_

#include "sys/mi_sys_internal.h"
#include "../mhal_vpe.h"
#include "mi_common_datatype.h"
#include "mi_scl_datatype.h"
#include "mi_sys_datatype.h"

typedef enum
{
    E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_V = 0,
    E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_1_V = 1,
    E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_2_V = 2,
    E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_3_V = 3,
    E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_0_H = 4,
    E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_1_H = 5,
    E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_2_H = 6,
    E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_3_H = 7,
    E_HAL_SCL_CHIP_HVSP_SRAM_DUMP_MAX = 8,
} HAL_SCL_CHIP_HvspSramDumpType_e;

typedef enum
{
    E_MI_SCL_SRC_FROM_INVALID = 0,
    E_MI_SCL_SRC_FROM_ISP_REALTIME = 1,
    E_MI_SCL_SRC_FROM_RDMA0 = 2,
    E_MI_SCL_SRC_FROM_YUV_REALTIME = 3,
    E_MI_SCL_SRC_FROM_RDMA1 = 4,
    E_MI_SCL_SRC_FROM_RDMA_ROT = 5,
    E_MI_SCL_SRC_FROM_RDMA_MAP = 6,
    E_MI_SCL_SRC_FROM_ISP_REALTIME1 = 7,
    E_MI_SCL_SRC_FROM_RDMA2 = 8,
    E_MI_SCL_SRC_FROM_YUV_REALTIME1 = 9,
    E_MI_SCL_SRC_FROM_HVP_REALTIME0 = 10,
    E_MI_SCL_SRC_FROM_MAX = 11,
} MI_SCL_IMPL_SourceSelect_e;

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

MI_S32 HAL_SCL_PLATFORM_GetOutputByteWriteAlign(MI_SYS_PixelFormat_e ePixelFormat, MI_U32 *pHwLimitByteAlign);

MI_BOOL HAL_SCL_PLATFORM_SupportOutputRing(MHalVpeDmaPort_e eSclId);

MI_BOOL HAL_SCL_PLATFORM_MultiDevIdSupport(MI_SCL_DEV MultiDevId);

MI_BOOL HAL_SCL_PLATFORM_SupportJpeRealTimePixel(MI_SYS_PixelFormat_e eLockPixel, MI_SYS_PixelFormat_e eJpePixel);

MI_S32 HAL_SCL_PLATFORM_GetOsdHwLimitStride(MI_U32 *pOsdHwLimitStride);

MI_S32 HAL_SCL_PLATFORM_GetFrameIndex(MHalVpeWDMAType_e enWdmaType, MI_U32 u32SequenceNumber, MI_U32 *pu32FrameIndex);

MI_S32 HAL_SCL_PLATFORM_GetInputWHAlign(MI_SYS_BindType_e eBindType, MI_SYS_PixelFormat_e ePixelFormat, MI_SYS_CompressMode_e eCompressMode, MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_SYS_WindowSize_t *pstWinAlign);

MI_S32 HAL_SCL_PLATFORM_GetBufferWinAlign(MI_SYS_BindType_e eBindType, MI_SYS_PixelFormat_e ePixelFormat, MI_SYS_CompressMode_e eCompressMode, MI_SYS_WindowSize_t *pstBufferWinAlign);

MI_S32 HAL_SCL_PLATFORM_GetDevSrcSelectMask(MI_SCL_DEV devId, MI_U32 *pu32SrcSelectMask);

MI_U32 HAL_SCL_PLATFORM_CalcSubDevSclHw(MI_U32 u32SubDevIndex, MI_SCL_DevAttr_t *pstOrgSclDevAttr, MI_SCL_DevAttr_t *pstSubDevSclDevAttr);

MI_S32 HAL_SCL_PLATFORM_GetInputMaxWidth(MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_U16 *pu16InputMaxWidth);

MI_S32 HAL_SCL_PLATFORM_GetOutputMaxWidth(MI_SCL_HWSclId_e eHWSclId, MI_SYS_CompressMode_e eCompressMode, MI_U16 *pu16OutputMaxWidth);

MI_S32 HAL_SCL_PLATFORM_GetOutPutRealTimeRamType(MI_SYS_RAM_e *peRam);

MI_BOOL HAL_SCL_PLATFORM_SupportDDALineBufMd(void);

MI_BOOL HAL_SCL_PLATFORM_SupportMultiRing(void);

MI_BOOL HAL_SCL_PLATFORM_SupportDfsClk(void);

MI_BOOL HAL_SCL_PLATFORM_SupportMultiRingMirror(MI_BOOL bMirror);

MI_BOOL HAL_SCL_PLATFORM_SupportMultiRingFlip(MI_BOOL bFlip);

MI_BOOL HAL_SCL_PLATFORM_SupportMultiRingPixel(MI_SYS_PixelFormat_e ePixelFormat);

MI_S32 HAL_SCL_PLATFORM_GetHvspInWidthPixelAlign(MI_U16 *u16WAlign);

MI_BOOL HAL_SCL_PLATFORM_SupportOutputTileMode(MI_SCL_HWSclId_e eHWSclId);

MI_BOOL HAL_SCL_PLATFORM_SupportInputPixel(MI_SCL_DEV devId, MI_SYS_Rotate_e eRot, MI_SYS_CompressMode_e eCompressMode, MI_SYS_PixelFormat_e ePixelFormat);

MI_BOOL HAL_SCL_PLATFORM_SupportOutputPixel(MI_SCL_HWSclId_e eHWSclId, MI_SYS_CompressMode_e eCompressMode, MI_SYS_PixelFormat_e ePixelFormat);

MI_BOOL HAL_SCL_PLATFORM_SupportClk(MI_U32 u32ClkIdx);

MI_S32 HAL_SCL_PLATFORM_GetInWidthPixelAlign(MI_SYS_BindType_e eBindType, MI_SYS_PixelFormat_e ePixelFormat, MI_SYS_CompressMode_e eCompressMode, MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_SYS_WindowSize_t *pstWinAlign);

MI_S32 HAL_SCL_PLATFORM_GetOutWidthPixelAlign(MI_SCL_HWSclId_e eHWSclId, MI_SYS_PixelFormat_e ePixelFormat, MI_U16 *pu16WidthAlign);

MI_S32 HAL_SCL_PLATFORM_GetScalingdownMaxMultiples(MI_U16 *pu16Multiples);

MI_S32 HAL_SCL_PLATFORM_GetInputMinSize(MI_U16 *pu16Width, MI_U16 *pu16Height);

MI_S32 HAL_SCL_PLATFORM_GetOutputMinSize(MI_U16 *pu16Width, MI_U16 *pu16Height);

#endif
