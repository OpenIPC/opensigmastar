#include "omx_comp_debug_levels.h"
#include "omx_mst_private.h"
#include "omx_videosrc_camera.h"
#include "omx_videosrc_component.h"

/* 16.16 */
#define SENSOR_FRAMERATE_MIN (10 << 16)
#define SENSOR_FRAMERATE_MAX (30 << 16)

OMX_ERRORTYPE omx_camera_get_stat_motion(OMX_CAM_MOTION_STAT *pMotion, OMX_U16 nLength, OMX_U8 nFrameId);
OMX_ERRORTYPE omx_camera_get_stat_edge(OMX_CAM_AF_STAT *pAfStat, OMX_U16 nLength, OMX_U8 nFrameId);

OMX_ERRORTYPE CheckSupportedSensorFrameRate(OMX_U32 nUserFrameRate)
{
    if (nUserFrameRate < SENSOR_FRAMERATE_MIN || nUserFrameRate > SENSOR_FRAMERATE_MAX)
        return OMX_ErrorUnsupportedSetting;

    return OMX_ErrorNone;
}

OMX_ERRORTYPE CheckSupportedRotationDegree(OMX_S32 nRotation)
{
    switch (nRotation)
    {
    case 0:
    case 90:
    case 180:
    case 270:
        return OMX_ErrorNone;
    default:
        return OMX_ErrorUnsupportedSetting;
    }
}

OMX_ERRORTYPE omx_camera_open(OMX_BOOL *pbCameraOpened, OMX_U16 nSensorFrameRate)
{
    int cam_err;

    if (*pbCameraOpened)
        return OMX_ErrorNone;

    *pbCameraOpened = OMX_TRUE;
    if (nSensorFrameRate)
        cam_err = cameraOpenEX(0, 0, nSensorFrameRate, 0);
    else
        cam_err = cameraOpen();
    if (cam_err != 0)
    {
        *pbCameraOpened = OMX_FALSE;
        return OMX_ErrorHardware;
    }

    return OMX_ErrorNone;
}

OMX_ERRORTYPE omx_camera_get_resolution(OMX_U8 index, OMX_U32 *pWidth, OMX_U32 *pHeight, OMX_U16 *pVFreQ)
{
    u32 u4Width, u4Height;
    u16 u2FPS;

    if (pWidth == NULL || pHeight == NULL)
        return OMX_ErrorBadParameter;

    if (cameraGetResolution(&u4Width, &u4Height, &u2FPS, index) != 0)
    {
        *pWidth = 0;
        *pHeight = 0;
        if (pVFreQ)
            *pVFreQ = 0;
        return OMX_ErrorHardware;
    }

    *pWidth = u4Width;
    *pHeight = u4Height;
    if (pVFreQ)
        *pVFreQ = u2FPS;

    return OMX_ErrorNone;
}

OMX_ERRORTYPE omx_camera_close(OMX_BOOL *pbCameraOpened)
{
    if (*pbCameraOpened == OMX_TRUE)
    {
        cameraClose();
        *pbCameraOpened = OMX_FALSE;
    }

    return OMX_ErrorNone;
}

OMX_ERRORTYPE omx_camera_start_preview(OMX_BOOL *pbCameraOpened)
{
    if (*pbCameraOpened != OMX_TRUE)
        return OMX_ErrorUndefined;

    return cameraPreview(1) ? OMX_ErrorHardware : OMX_ErrorNone;
}

OMX_ERRORTYPE omx_camera_stop_preview(OMX_BOOL *pbCameraOpened)
{
    if (*pbCameraOpened != OMX_TRUE)
        return OMX_ErrorUndefined;

    return cameraPreview(0) ? OMX_ErrorHardware : OMX_ErrorNone;
}

OMX_ERRORTYPE omx_camera_set_fps(OMX_U16 nSensorFrameRate)
{
    if (nSensorFrameRate == 0)
        return OMX_ErrorUndefined;

    return cameraSetFPS(nSensorFrameRate) ? OMX_ErrorHardware : OMX_ErrorNone;
}

/* what the camera library saves for a raw colour format: 0 Bayer, 1 after the ISP */
static int GetCameraOutput(OMX_COLOR_FORMATTYPE eOmxColorFormat, unsigned int *pCamOut)
{
    switch (eOmxColorFormat)
    {
    case OMX_COLOR_FormatMstarSensor16bitRaw:
        *pCamOut = 0;
        return 0;
    case OMX_COLOR_FormatMstarSensor16bitYC:
        *pCamOut = 1;
        return 0;
    default:
        return -1;
    }
}

OMX_ERRORTYPE omx_camera_get_rawsize(OMX_COLOR_FORMATTYPE eOmxColorFormat, OMX_U32 *pImageSize)
{
    unsigned int cam_out;
    u32 rawsize;
    int cam_err;

    if (pImageSize == NULL)
        return OMX_ErrorBadParameter;
    if (GetCameraOutput(eOmxColorFormat, &cam_out) != 0)
        return OMX_ErrorUnsupportedSetting;

    cam_err = cameraGetRawSize(cam_out, &rawsize);
    if (cam_err != 0)
    {
        DEBUG(DEB_LEV_SIMPLE_SEQ, "Get raw size failed cam_err=0x%x rawsize=%u !! \r\n", cam_err, rawsize);
        *pImageSize = 0;
        return OMX_ErrorHardware;
    }
    *pImageSize = rawsize;

    return OMX_ErrorNone;
}

OMX_ERRORTYPE omx_camera_get_rawdata(OMX_COLOR_FORMATTYPE eOmxColorFormat, unsigned long u32OutPhyBufAddr, unsigned int u32OutPhyBufSize)
{
    unsigned int nWritesize = 0;
    OMX_ERRORTYPE err = OMX_ErrorNone;
    unsigned int cam_out;
    int cam_err;

    if (GetCameraOutput(eOmxColorFormat, &cam_out) != 0)
        return OMX_ErrorUnsupportedSetting;

    cam_err = cameraSaveEX(cam_out, (void *)u32OutPhyBufAddr, NULL, NULL, u32OutPhyBufSize, &nWritesize);
    if (cam_err != 0)
    {
        err = OMX_ErrorHardware;
    }
    else if (nWritesize != u32OutPhyBufSize)
    {
        DEBUG(DEB_LEV_ERR, "Unmatched output size %u !! \r\n", nWritesize);
        err = OMX_ErrorHardware;
    }
    DEBUG(DEB_LEV_SIMPLE_SEQ, "In %s cameraSaveEX err=0x%x cam_out=0x%x bufsize=%u nWrite=%u \r\n", __func__, cam_err, cam_out, u32OutPhyBufSize, nWritesize);

    return err;
}

void omx_camera_notify_callback(void *pCallbackData, unsigned int nFilledLen)
{
    omx_videosrc_PortType *omx_videosrc_port = pCallbackData;
    omx_videosrc_component_PrivateType *omx_videosrc_Private;
    OMX_BUFFERHEADERTYPE *pBuffer;
    MST_KMA *pKmaInfo;

    if (omx_videosrc_port == NULL)
    {
        DEBUG(DEB_LEV_ERR, "%s (%d) Had null pvData !!!\r\n", __func__, __LINE__);
        return;
    }

    omx_videosrc_Private = omx_videosrc_port->standCompContainer->pComponentPrivate;
    pBuffer = dequeue(omx_videosrc_port->pProcessedBufferQueue);
    if (pBuffer)
    {
        pKmaInfo = pBuffer->pAppPrivate;
        pBuffer->nTimeStamp = 0;
        omx_videosrc_port->nFlags &= ~1;
        if (pKmaInfo->mem_size == nFilledLen)
            pBuffer->nTimeStamp = _OMX_GetSystemTime(OMX_SYSTIME_US);
        else
            omx_videosrc_port->nFlags |= 1;

        queue(omx_videosrc_port->pBufferQueue, pBuffer);
        tsem_up(omx_videosrc_port->pBufferSem);
        tsem_up(omx_videosrc_Private->bMgmtSem);
        DEBUG(VSRC_MESSAGES | DEB_LEV_PARAMS, "<VSRC>[%ld] omx_camera_notify_callback done\r\n", pBuffer->nOutputPortIndex);
    }
    tsem_up(omx_videosrc_port->pDipTrigSem);
}

OMX_ERRORTYPE omx_camera_get_rawdata_async(OMX_COLOR_FORMATTYPE eOmxColorFormat, unsigned long u32OutPhyBufAddr, unsigned int u32OutPhyBufSize, cameraSaveCB pCbfCameraSaveNotify, void *pCallbackData)
{
    unsigned int cam_out;
    int cam_err;

    if (GetCameraOutput(eOmxColorFormat, &cam_out) != 0)
        return OMX_ErrorUnsupportedSetting;

    cam_err = cameraSaveAsync(cam_out, (void *)u32OutPhyBufAddr, NULL, u32OutPhyBufSize, pCbfCameraSaveNotify, pCallbackData);
    DEBUG(DEB_LEV_SIMPLE_SEQ, "%s (line %d) cam_err<0x%x> cam_out<0x%x> @ %llu \r\n", __func__, __LINE__, cam_err, cam_out, _OMX_GetSystemTime(OMX_SYSTIME_US));

    return cam_err ? OMX_ErrorHardware : OMX_ErrorNone;
}

OMX_ERRORTYPE omx_camera_get_debuginfo_size(OMX_U32 *pDebugInfoSize)
{
    int cam_err;

    if (pDebugInfoSize == NULL)
        return OMX_ErrorBadParameter;

    cam_err = cameraGetIQDbgInfoSize(pDebugInfoSize);
    if (cam_err != 0)
    {
        DEBUG(DEB_LEV_ERR, "Get IQDbgInfo size failed cam_err=0x%x iq_size=0x%lx \r\n", cam_err, *pDebugInfoSize);
        return OMX_ErrorHardware;
    }
    if (*pDebugInfoSize == 0)
    {
        DEBUG(DEB_LEV_ERR, "Get IQDbgInfo size failed bad iq_size=0x%lx \r\n", *pDebugInfoSize);
        return OMX_ErrorHardware;
    }

    return OMX_ErrorNone;
}

OMX_ERRORTYPE omx_camera_get_debuginfo_data(OMX_U32 nFrame, OMX_PTR pvOutBufAddr, OMX_U32 nOutBufSize)
{
    u32 nSizeUsed = 0xff;
    int cam_err;

    if (pvOutBufAddr == NULL)
        return OMX_ErrorBadParameter;

    cam_err = cameraGetIQDbgInfo(pvOutBufAddr, nOutBufSize, &nSizeUsed);
    if (cam_err != 0)
    {
        DEBUG(DEB_LEV_ERR, "Get IQDbgInfo failed cam_err=0x%x \r\n", cam_err);
        return OMX_ErrorHardware;
    }
    if (nSizeUsed != nOutBufSize)
    {
        DEBUG(DEB_LEV_ERR, "Get IQDbgInfo failed unmatched output size %u \r\n", nSizeUsed);
        return OMX_ErrorHardware;
    }

    return OMX_ErrorNone;
}

OMX_BOOL omx_camera_is_sensor_debugging_image(OMX_COLOR_FORMATTYPE eOmxColorFmt)
{
    return eOmxColorFmt == OMX_COLOR_FormatMstarSensor16bitYC || eOmxColorFmt == OMX_COLOR_FormatMstarSensor16bitRaw;
}

OMX_ERRORTYPE omx_camera_get_stat(MST_CAMINFO *pCamAppData, OMX_U8 nFrameId)
{
    OMX_ERRORTYPE err;
    OMX_U8 i;

    if (pCamAppData == NULL)
        return OMX_ErrorBadParameter;

    for (i = 0; i < NUM_MST_CAMINFO; i++)
    {
        switch (i)
        {
        case MST_CAMINFO_INDEX_MOTION:
            err = omx_camera_get_stat_motion((OMX_CAM_MOTION_STAT *)pCamAppData[i].pData, pCamAppData[i].nLength, nFrameId);
            break;
        case MST_CAMINFO_INDEX_EDGE:
            err = omx_camera_get_stat_edge((OMX_CAM_AF_STAT *)pCamAppData[i].pData, pCamAppData[i].nLength, nFrameId);
            break;
        default:
            return OMX_ErrorUndefined;
        }
        if (err != OMX_ErrorNone)
            return err;
    }

    return OMX_ErrorNone;
}

OMX_ERRORTYPE omx_camera_get_stat_motion(OMX_CAM_MOTION_STAT *pMotion, OMX_U16 nLength, OMX_U8 nFrameId)
{
    OMX_ERRORTYPE err;
    int cam_err;

    if (pMotion == NULL || nLength != sizeof(OMX_CAM_MOTION_STAT))
        return OMX_ErrorBadParameter;

    cam_err = MS_CAM_GetMotionStat((void *)pMotion, nFrameId);
    err = cam_err ? OMX_ErrorHardware : OMX_ErrorNone;
    DEBUG(DEB_LEV_FULL_SEQ, " %s err<0x%x>(0x%x) pMotion<0x%x> frmIdx<%d> SAD[0]<0x%x>\r\n", __func__, err, cam_err, (unsigned int)pMotion, nFrameId, (unsigned int)pMotion->mv[0].u4SAD);

    return err;
}

OMX_ERRORTYPE omx_camera_get_stat_edge(OMX_CAM_AF_STAT *pAfStat, OMX_U16 nLength, OMX_U8 nFrameId)
{
    OMX_ERRORTYPE err;
    int cam_err;

    if (pAfStat == NULL || nLength != sizeof(OMX_CAM_AF_STAT))
        return OMX_ErrorBadParameter;

    cam_err = MS_CAM_GetAfStat((void *)pAfStat, nFrameId);
    err = cam_err ? OMX_ErrorHardware : OMX_ErrorNone;
    DEBUG(DEB_LEV_FULL_SEQ, " %s   err<0x%x>(0x%x) pAfStat<0x%x> frmIdx<%d> Af<0x%x> \r\n", __func__, err, cam_err, (unsigned int)pAfStat, nFrameId, (unsigned int)pAfStat->data);

    return err;
}

OMX_ERRORTYPE omx_camera_get_stat_ae(void *pBuffer, MS_CAM_U32 nBufSize)
{
    OMX_ERRORTYPE err;
    int cam_err;

    if (pBuffer == NULL)
        return OMX_ErrorBadParameter;

    cam_err = MS_CAM_ISP_GetAEHWStats(pBuffer, nBufSize);
    err = cam_err ? OMX_ErrorHardware : OMX_ErrorNone;
    DEBUG(DEB_LEV_FULL_SEQ, " %s   err<0x%x>(0x%x), pBuffer = %p, u4BuffSize = %d\n", __func__, err, cam_err, pBuffer, (int)nBufSize);

    return err;
}

OMX_ERRORTYPE omx_camera_set_rotation(OMX_S32 nRotation)
{
    MS_CAM_ROTATIONTYPE sCamRotation;
    OMX_ERRORTYPE err;

    err = CheckSupportedRotationDegree(nRotation);
    if (err != OMX_ErrorNone)
        return err;

    sCamRotation.nRotation = nRotation;

    return MS_CAM_SetRotate(&sCamRotation) ? OMX_ErrorHardware : OMX_ErrorNone;
}

OMX_ERRORTYPE omx_camera_get_rotation(OMX_S32 *pnRotation)
{
    MS_CAM_ROTATIONTYPE sCamRotation;

    if (pnRotation == NULL)
        return OMX_ErrorBadParameter;

    if (MS_CAM_GetRotate(&sCamRotation) != 0)
    {
        *pnRotation = 0;
        return OMX_ErrorHardware;
    }
    *pnRotation = sCamRotation.nRotation;

    return OMX_ErrorNone;
}
