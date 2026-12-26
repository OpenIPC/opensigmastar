#ifndef _IQSERVER_COMMON_H_
#define _IQSERVER_COMMON_H_

#include <stdio.h>

#include "iqserver_type.h"

#define IQSERVER_ERR(fmt, args...)                                        \
    do                                                                    \
    {                                                                     \
        printf("\033[1;31m[iqsvr err]:%s[%d]: ", __FUNCTION__, __LINE__); \
        printf(fmt, ##args);                                              \
        printf("\033[0m");                                                \
    } while (0)

#define IQSERVER_WARN(fmt, args...)                                        \
    do                                                                     \
    {                                                                      \
        printf("\033[1;33m[iqsvr warn]:%s[%d]: ", __FUNCTION__, __LINE__); \
        printf(fmt, ##args);                                               \
        printf("\033[0m");                                                 \
    } while (0)

#define IQSERVER_INFO(fmt, args...)                              \
    do                                                           \
    {                                                            \
        printf("[iqsvr info]:%s[%d]: ", __FUNCTION__, __LINE__); \
        printf(fmt, ##args);                                     \
        printf("\033[0m");                                       \
    } while (0)

#define IQSERVER_VIF_INFO_NUM 3

extern MI_U32 g_vencDev;
extern MI_U32 g_usbBufSize;
extern MI_IQSERVER_VifInfo_t g_stVifInfo[IQSERVER_VIF_INFO_NUM];

MI_U8 MI_IQSERVER_GetUartDebugEnable(void);
MI_S32 MI_IQSERVER_GetFileSize(char *filename);
MI_S32 MI_IQSERVER_GetOneFrame(MI_S32 fd, char *pData, MI_U32 u32Size);
MI_S32 MI_IQSERVER_GetOneFrameFromFile(char *file, char *pData, MI_U32 u32Size);
void MI_IQSERVER_SetUartDebugEnable(MI_U8 u8Enable);
char *MI_IQSERVER_GetIQDataPath(void);
MI_S32 MI_IQSERVER_SetIQDataPath(char *path);
MI_U32 MI_IQSERVER_GetIspDevice(void);
MI_U32 MI_IQSERVER_GetIspChannel(void);
void MI_IQSERVER_SetIspDevice(MI_U32 u32Dev);
void MI_IQSERVER_SetIspChannel(MI_U32 u32Chn);
MI_U32 MI_IQSERVER_GetSensorPad(void);
void MI_IQSERVER_SetSensorPad(MI_U32 u32SensorPad);
MI_U32 MI_IQSERVER_GetVencChannel(void);
void MI_IQSERVER_SetVencChannel(MI_U32 u32VencChn);
MI_U32 MI_IQSERVER_GetExposureMode(void);
void MI_IQSERVER_SetExposureMode(MI_U32 u32Mode);
MI_U32 MI_IQSERVER_GetProtocolType(void);
void MI_IQSERVER_SetProtocolType(MI_U32 u32Type);
MI_U32 MI_IQSERVER_GetRawCount(void);
void MI_IQSERVER_SetRawCount(MI_U32 u32Count);
MI_U32 MI_IQSERVER_GetRawComprocess(void);
void MI_IQSERVER_SetRawComprocess(MI_U32 u32Compress);
MI_U8 MI_IQSERVER_GetRawInputExitFlag(void);
void MI_IQSERVER_SetRawInputExitFlag(MI_U8 u8ExitFlag);
MI_IQSERVER_RawLocation_e MI_IQSERVER_GetRawLocation(void);
void MI_IQSERVER_SetRawLocation(MI_IQSERVER_RawLocation_e type, char *path);
void MI_IQSERVER_GetRawInfo(MI_IQSERVER_RawDataInfo_t *pRawInfo);
void MI_IQSERVER_GetSclModInfo(MI_IQSERVER_ModInfo_t *pModInfo);
void MI_IQSERVER_GetCapturePictureInfo(MI_IQSERVER_ImageInfo_t *pImageInfo);
void MI_IQSERVER_SetRawInfo(MI_U32 u32Width, MI_U32 u32Height, MI_U32 u32PixelFormat);
void MI_IQSERVER_SetSclModInfo(MI_U32 u32Dev, MI_U32 u32Chn, MI_U32 u32Port);
void MI_IQSERVER_SetCapturePictureInfo(MI_IQSERVER_ImageInfo_t *pImageInfo);
void MI_IQSERVER_GetDepth(MI_BOOL hdrMode, MI_U32 *pUserDepth, MI_U32 *pSysDepth);
void MI_IQSERVER_GetVifInfo(void);
MI_U32 MI_IQSERVER_GetHdrMode(MI_U8 *u8HDRExposureMask, MI_U8 *u8HDRFusionTpye);
MI_S32 MI_IQSERVER_GetVifBySensorPadID(MI_U32 nSensorPad, MI_U32 *vifDevId, MI_U32 *vifGroupId);
MI_S32 MI_IQSERVER_GetBayerIdAndPixPrecision(MI_U32 pixel_format, MI_U32 *pBayerid, MI_U32 *pDataPrecision);
MI_S32 MI_IQSERVER_GetPictureMemType(MI_U32 size);
MI_S32 MI_IQSERVER_CheckBuffSize(MI_IQSERVER_BuffArray_t *pbuff, MI_U32 data_size);
MI_S32 MI_IQSERVER_FreeDmaBuffer(MI_PHY u64MiuAddr, void *pVirtAddr, MI_U32 u32FreeSize);
void *MI_IQSERVER_pAllocDmaBuffer(MI_U32 nReqSize, MI_PHY *pPhysAddr, MI_PHY *pMiuAddr, MI_U8 bCache);
void *MI_IQSERVER_PutIspRawDataThread(void *args);
MI_S32 MI_IQSERVER_PutRawData(void);

#endif
