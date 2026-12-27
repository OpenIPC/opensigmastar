#ifndef _MI_SCL_CHECK_H_
#define _MI_SCL_CHECK_H_

typedef struct MI_SCL_ChannelAttr_s MI_SCL_ChannelAttr_t;
typedef struct MI_SCL_ChnParam_s MI_SCL_ChnParam_t;
typedef struct MI_SCL_DevAttr_s MI_SCL_DevAttr_t;
typedef struct MI_SCL_DirectBuf_s MI_SCL_DirectBuf_t;
typedef struct MI_SCL_DirectOsdBuf_s MI_SCL_DirectOsdBuf_t;
typedef struct MI_SCL_IMPL_ChnRes_s MI_SCL_IMPL_ChnRes_t;
typedef struct MI_SCL_IMPL_CommonBuffInfo_s MI_SCL_IMPL_CommonBuffInfo_t;
typedef struct MI_SCL_IMPL_DevRes_s MI_SCL_IMPL_DevRes_t;
typedef struct MI_SCL_IMPL_MultiRingInfoRes_s MI_SCL_IMPL_MultiRingInfoRes_t;
typedef struct MI_SCL_IMPL_OutputRes_s MI_SCL_IMPL_OutputRes_t;
typedef struct MI_SCL_OutPortParam_s MI_SCL_OutPortParam_t;
typedef struct MI_SYS_WindowRect_s MI_SYS_WindowRect_t;
typedef struct mi_sys_BindChnPort_s mi_sys_BindChnPort_t;
typedef struct mi_sys_ChnOutputTaskInfo_s mi_sys_ChnOutputTaskInfo_t;

#include "mhal_scl.h"
#include "mi_common_datatype.h"
#include "mi_scl_datatype.h"
#include "mi_sys_datatype.h"

MI_BOOL MI_SCL_CHECK_IsOutputRealTimeJpeg(MI_U32 u32BindMode, mi_sys_BindChnPort_t *pstBindModeInfo);

MI_BOOL MI_SCL_CHECK_IsOutputHWRingH26x(MI_U32 u32BindMode, mi_sys_BindChnPort_t *pstBindModeInfo);

MI_BOOL MI_SCL_CHECK_IsOutputRealtimeH26x(MI_U32 u32BindMode, mi_sys_BindChnPort_t *pstBindModeInfo);

MI_BOOL MI_SCL_CHECK_IsExternChn(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId);

MI_BOOL MI_SCL_CHECK_DoOsdStridePatch(MI_SCL_DirectOsdBuf_t *pstSrcOsdBuf);

MI_S32 MI_SCL_CHECK_GetPixelPlaneNum(MI_SYS_PixelFormat_e ePixelFormat, MI_U8 *pu8PlaneNum);

MI_BOOL MI_SCL_CHECK_AddrValid(MI_SYS_PixelFormat_e ePixelFormat, MI_PHY *phyBufferAddr, MI_U8 u8AddrPlaneNum, MI_BOOL bOutputAddr);

MI_S32 MI_SCL_CHECK_CropValid(MI_SYS_WindowRect_t *pstCropRect, MI_SYS_WindowRect_t *pstSrcBuffRect);

MI_S32 MI_SCL_CHECK_DevChnCreate(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId);

MI_S32 MI_SCL_CHECK_DevChnCreateOutPortSupport(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT PortId);

MI_S32 MI_SCL_CHECK_DevAttr(MI_SCL_DEV DevId, MI_SCL_DevAttr_t *pstSclDevAttr);

MI_S32 MI_SCL_CHECK_ChnAttr(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_ChannelAttr_t *pstChnAttr);

MI_S32 MI_SCL_CHECK_ChnParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_ChnParam_t *pstChnParam);

MI_S32 MI_SCL_CHECK_OutputParam(MI_SCL_DEV DevId, MI_SCL_CHANNEL ChnId, MI_SCL_PORT portId, MI_SCL_OutPortParam_t *pstOutPortParam);

MI_S32 MI_SCL_CHECK_StretchParam(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_DirectBuf_t *pstSrcBuf, MI_SCL_DirectBuf_t *pstDstBuf, MI_SYS_WindowRect_t *pstSrcCrop, MI_SYS_BindType_e eInBindType, MI_SYS_CompressMode_e eInCompreass, MI_SYS_CompressMode_e eOutCompreass);

MI_S32 MI_SCL_CHECK_InputBufferInfo(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_CommonBuffInfo_t *const pstInputBuffInfo);

MI_S32 MI_SCL_CHECK_OutputBufferInfo(mi_sys_ChnOutputTaskInfo_t *pstOutputTask, MI_SCL_IMPL_DevRes_t *pstDevRes, MI_SCL_IMPL_ChnRes_t *pstChnRes);

MI_S32 MI_SCL_CHECK_InputSizeValid(MI_SCL_IMPL_ChnRes_t *pstCurChnRes, MI_SCL_IMPL_SourceSelect_e eSrcSelect, MI_SYS_PixelFormat_e ePixelFormat, MI_SYS_WindowRect_t *pstInputRect);

MI_S32 MI_SCL_CHECK_DestroyDev(MI_SCL_DEV DevId);

MI_S32 MI_SCL_CHECK_OutputTaskAllRewind(mi_sys_ChnOutputTaskInfo_t *pstOutputTask);

MI_S32 MI_SCL_CHECK_OutputSizeAlign(MI_SCL_IMPL_OutputRes_t *pstSclPortRes, MI_U16 u16WidthAlign, MI_U16 u16HeightAlign);

MI_S32 MI_SCL_CHECK_LockJpeRealTimePixel(MI_U8 u8SclId, MI_SYS_PixelFormat_e eJpePixel);

MI_S32 MI_SCL_CHECK_UnLockJpeRealTimePixel(MI_U8 u8SclId);

MI_S32 MI_SCL_CHECK_ScalingDownMultiples(MI_SCL_IMPL_ChnRes_t *pstChnRes);

MI_S32 MI_SCL_CHECK_OutWidthPixelAlign(MI_SCL_IMPL_ChnRes_t *pstChnRes);

MI_S32 MI_SCL_CHECK_InputOuputPixelCorresponding(MI_SCL_IMPL_ChnRes_t *pstChnRes, MI_SCL_IMPL_CommonBuffInfo_t *const pstInputBuffInfo);

MI_S32 MI_SCL_CHECK_BlockbaseMode(MI_SCL_IMPL_ChnRes_t *pstChnRes);

MI_BOOL MI_SCL_CHECK_AddrRangeValid(MI_SYS_PixelFormat_e ePixelFormat, MI_PHY *phyBufferAddr, MI_U8 u8AddrPlaneNum, MI_U32 u32Stride, MI_U32 u32Height);

MI_BOOL MI_SCL_CHECK_IsNeedReAttachScl(MI_SCL_DEV DevId, MI_SYS_Rotate_e eRot, MI_SCL_IMPL_SourceSelect_e eSrcSelect);

MI_S32 MI_SCL_CHECK_MultiRingInfo(MI_U32 u32Dbglev, MI_SCL_IMPL_MultiRingInfoRes_t *pstMultRingInfo);

MI_BOOL MI_SCL_CHECK_RingLineCntValid(mi_sys_BindChnPort_t *pstBindModeInfo, MI_U32 u32RingLineCnt);

MI_BOOL MI_SCL_CHECK_RingMaxWidthValid(MI_SCL_IMPL_OutputRes_t *pstOutputPortRes, MI_U32 u32RingMaxWidth);

MI_BOOL MI_SCL_CHECK_RdmaZoomCropSupport(MI_SCL_IMPL_ChnRes_t *pstChnRes);

#endif
