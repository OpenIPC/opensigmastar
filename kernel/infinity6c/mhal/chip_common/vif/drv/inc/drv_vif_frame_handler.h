#ifndef _MHAL_CHIP_COMMON_VIF_DRV_INC_DRV_VIF_FRAME_HANDLER_H_
#define _MHAL_CHIP_COMMON_VIF_DRV_INC_DRV_VIF_FRAME_HANDLER_H_

#include "cam_os_wrapper.h"

s32 DrvVifFrameHandlerInit(void);

s32 DrvVifFrameStartHandler(u32 u32Pipe);

s32 DrvVifFrameGetValidCnt(u32 u32Pipe, u8 *u8ValidCnt);

s32 DrvVifFrameGetCurWriteAddr(u32 u32Pipe, u32 *u32CurrentWrite);

s32 DrvVifFrameGetDoneBase(u32 u32Pipe, u32 *u32DoneBase);

s32 DrvVifFrameGetFinishTime(u32 u32Pipe, u32 *u32FinishTime);

s32 DrvVifFrameHdrInsertCheck(u32 u32Pipe, u32 u32Height);

s32 DrvVifFrameGetWdmaInactive(u32 u32Pipe, u8 *u8WdmaInactive);

u64 DrvVifFrameGetPtsValue(u32 u32Pipe);

#endif
