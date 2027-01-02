#ifndef _OMX_VIDEOSRC_CAMERA_H_
#define _OMX_VIDEOSRC_CAMERA_H_

#include "MsTypes.h"
#include "libcamera.h"
#include "OMX_Types.h"
#include "OMX_IVCommon.h"
#include "OMX_Core.h"

struct MS_SENSOR_FRAMERATE
{
    OMX_U16 nSensorId;
    OMX_U32 nLowest;
    OMX_U32 nHighest;
};

typedef struct MS_SENSOR_FRAMERATE MS_SENSOR_FRAMERATE;

OMX_ERRORTYPE omx_camera_open(OMX_BOOL *pbCameraOpened, OMX_U16 nSensorFrameRate);
OMX_ERRORTYPE omx_camera_get_resolution(OMX_U8 index, OMX_U32 *pWidth, OMX_U32 *pHeight, OMX_U16 *pVFreQ);
OMX_ERRORTYPE omx_camera_close(OMX_BOOL *pbCameraOpened);
OMX_ERRORTYPE omx_camera_start_preview(OMX_BOOL *pbCameraOpened);
OMX_ERRORTYPE omx_camera_stop_preview(OMX_BOOL *pbCameraOpened);
OMX_ERRORTYPE omx_camera_set_fps(OMX_U16 nSensorFrameRate);
OMX_ERRORTYPE omx_camera_get_rawsize(OMX_COLOR_FORMATTYPE eOmxColorFormat, OMX_U32 *pImageSize);
OMX_ERRORTYPE omx_camera_get_rawdata_async(OMX_COLOR_FORMATTYPE eOmxColorFormat, unsigned long u32OutPhyBufAddr, unsigned int u32OutPhyBufSize, cameraSaveCB pCbfCameraSaveNotify, void *pCallbackData);
OMX_ERRORTYPE omx_camera_get_debuginfo_size(OMX_U32 *pDebugInfoSize);
OMX_ERRORTYPE omx_camera_get_debuginfo_data(OMX_U32 nFrame, OMX_PTR pvOutBufAddr, OMX_U32 nOutBufSize);
OMX_ERRORTYPE omx_camera_get_stat_ae(void *pBuffer, MS_CAM_U32 nBufSize);
OMX_BOOL omx_camera_is_sensor_debugging_image(OMX_COLOR_FORMATTYPE eOmxColorFmt);

#endif
