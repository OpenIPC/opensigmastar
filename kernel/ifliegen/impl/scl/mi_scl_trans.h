#ifndef _MI_SCL_TRANS_H_
#define _MI_SCL_TRANS_H_

typedef struct MI_SCL_IMPL_ChnRes_s MI_SCL_IMPL_ChnRes_t;
typedef struct MI_SCL_IMPL_CommonBuffInfo_s MI_SCL_IMPL_CommonBuffInfo_t;
typedef struct MI_SCL_IMPL_OutputRes_s MI_SCL_IMPL_OutputRes_t;
typedef struct MI_SYS_FrameBufExtraConfig_s MI_SYS_FrameBufExtraConfig_t;
typedef struct MI_SYS_WindowSize_s MI_SYS_WindowSize_t;
typedef struct mi_sys_BindChnPort_s mi_sys_BindChnPort_t;
typedef struct mi_sys_ChnInputTaskInfo_s mi_sys_ChnInputTaskInfo_t;
typedef struct mi_sys_ChnOutputTaskInfo_s mi_sys_ChnOutputTaskInfo_t;

#include "mhal_scl.h"
#include "mi_common_datatype.h"
#include "mi_scl_datatype.h"
#include "mi_scl_impl_datatype.h"
#include "mi_sys_datatype.h"

MI_S32 MI_SCL_TRANS_GetSclRamSize(MI_U16 u16RingLineCnt, MI_SYS_PixelFormat_e ePixelFormat, MI_SYS_WindowSize_t *pstSCLOutputSize, MI_U32 u32InputStride, MI_SYS_FrameBufExtraConfig_t *pstOutputSizeBufAlign, MI_U32 *pu32RamSize);

MI_S32 MI_SCL_TRANS_PixelStorage(MI_SYS_PixelFormat_e ePixelFormat, MI_SCL_IMPL_PixelStorageType_e *pePixelStorageType);

MI_S32 MI_SCL_TRANS_ByteWritePixelOffsetByte(MI_SYS_PixelFormat_e ePixelFormat, MI_U16 *pPixelOffsetByte);

MI_S32 MI_SCL_TRANS_PixelToBit(MI_SYS_PixelFormat_e ePixel, MI_U32 u32Width, MI_U32 *pu32Bit);

MI_S32 MI_SCL_TRANS_GetInputBufferValidStride(const MI_SCL_IMPL_CommonBuffInfo_t *const pstInputBuffInfo, MI_U32 *pu32Stride);

MI_S32 MI_SCL_TRANS_MISclIdToMhalDmaPort(MI_SCL_HWSclId_e eMISclId, MHalSclDmaPort_e *peMhalDmaPort);

MI_S32 MI_SCL_TRANS_MhalDmaPortToRgnSclId(MHalSclDmaPort_e eDmaPort, MI_S32 *ps32RgnSclId);

MI_S32 MI_SCL_TRANS_LayOutToBindMode(MI_SYS_FrameData_PhySignalType ePhylayoutType, MI_U32 *pu32BindMode);

MI_S32 MI_SCL_TRANS_BindModeToDmaType(MI_U32 u32BindMode, mi_sys_BindChnPort_t *pstBindModeInfo, MI_U32 u32LowLatenyParam, MI_SYS_FrameData_PhySignalType ePhylayoutType, MI_SYS_BufDataType_e eBufType, MHalSclWDMAType_e *peDmaType);

MHalSclEncDevice_e MI_SCL_TRANS_BindModuleDevidToMhalDevId(MI_U32 u8DevId, MI_ModuleId_e eModId);

MI_S32 MI_SCL_TRANS_SysInputTaskToCommonBufferInfo(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnInputTaskInfo_t *pstInputTask, MI_SCL_IMPL_CommonBuffInfo_t *pstInputBuffInfo);

MI_S32 MI_SCL_TRANS_SysOutputTaskToCommonBufferInfo(MI_SCL_IMPL_ChnRes_t *pstChnRes, mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_SCL_IMPL_OutputRes_t *pstOutputPortRes);

MI_S32 MI_SCL_TRANS_SclSrcSelectToRgnSrcType(MI_SCL_IMPL_SourceSelect_e eSrcSelect, void *ptr);

MI_S32 MI_SCL_TRANS_SysPixelToRgnPixel(MI_SYS_PixelFormat_e eSysPixel, void *ptr);

MI_S32 MI_SCL_TRANS_MIFiltertypeToMhal(MI_SCL_FilterType_e eMiFilterType, MHalSclFilter_e *peMhalFilterType);

MI_S32 MI_SCL_TRANS_GetPlaneNum(MI_SYS_PixelFormat_e enFmt, MI_SYS_CompressMode_e enComp, MI_U16 *pu16PlaneNum);

#endif
