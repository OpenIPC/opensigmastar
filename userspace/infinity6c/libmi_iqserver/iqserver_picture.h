#ifndef _IQSERVER_PICTURE_H_
#define _IQSERVER_PICTURE_H_

#include "iqserver_type.h"

#pragma GCC visibility push(hidden)

void ConvertOneLineTo16Bits(unsigned char *pbufin, unsigned short *pbufout, unsigned long ulinbufsize,
                            unsigned long uloutbufsize, unsigned short usbitwidth);
void ConvertRawImageTo16Bits(void *pBufin, void *pBufout, unsigned short u16Width, unsigned short u16Height,
                             MI_SYS_DataPrecision_e eBitDepth, MI_BOOL bReverse);
MI_S32 MI_IQSERVER_GetSclPortBindType(MI_U32 nSclDev, MI_U32 nSclChn, MI_U32 nSclPort,
                                      MI_IQSERVER_ModInfo_t *pVencModInfo);
void MI_IQSERVER_EnableScl(MI_U32 sclDevId, MI_U32 sclChn, MI_U32 sclPort, MI_IQSERVER_PictureType_e type);
MI_S32 MI_IQSERVER_GetResolution(MI_U32 type, MI_IQSERVER_ImageInfo_t *pImageInfo);
MI_U8 MI_IQSERVER_MultiPlaneGetVif(MI_U32 nSensorPad, MI_IQSERVER_VifDevStatus_t *vifStatus);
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

#pragma GCC visibility pop

#endif
