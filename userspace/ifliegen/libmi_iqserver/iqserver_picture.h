#ifndef _IQSERVER_PICTURE_H_
#define _IQSERVER_PICTURE_H_

#include "iqserver_type.h"

void MI_IQSERVER_ConvertRawImageTo16Bits(void *pBufin, void *pBufout, unsigned short u16Width, unsigned short u16Height,
                                         MI_SYS_DataPrecision_e eBitDepth, MI_BOOL bReverse);
MI_S32 MI_IQSERVER_GetHdrImageCount(MI_U32 u32HDRExposureMask);
MI_S32 MI_IQSERVER_GetResolution(MI_U32 type, MI_IQSERVER_ImageInfo_t *pImageInfo);
MI_S32 MI_IQSERVER_GetRawDataCommon(MI_U32 u32SensorPad, MI_U32 u32IspDev, MI_U32 u32IspChn,
                                    MI_IQSERVER_Buff_t *pGetBuf);
MI_S32 MI_IQSERVER_GetISPOutput(MI_U32 u32SensorPad, MI_U32 u32IspDev, MI_U32 u32IspChn, MI_U32 u32Port,
                                MI_IQSERVER_Buff_t *pGetBuf);
MI_S32 MI_IQSERVER_GetJpeg(MI_U32 u32IspDev, MI_U32 u32IspChn, MI_IQSERVER_Buff_t *pGetBuf);
MI_S32 MI_IQSERVER_GetSCLOutput(MI_U32 u32SclDev, MI_U32 u32SclChn, MI_U32 u32SclPort, MI_IQSERVER_Buff_t *pGetBuf);
MI_S32 MI_IQSERVER_GetRawStreamCommon(MI_U32 u32SensorPad, MI_U32 u32IspDev, MI_U32 u32IspChn,
                                      MI_IQSERVER_Buff_t *pGetBuf);
MI_S32 MI_IQSERVER_GetPicture(MI_U32 u32IspDev, MI_U32 u32IspChn, MI_IQSERVER_Buff_t *pCmdBuf, MI_U32 u32CmdLen,
                              MI_IQSERVER_Buff_t *pGetBuf);

#endif
