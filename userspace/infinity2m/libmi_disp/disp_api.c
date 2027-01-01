#define MI_MODULE_NAME "disp"

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_disp_datatype.h"
#include "mi_disp.h"
#include "mi_sys.h"
#include "mi_print.h"
#include "mi_syscall.h"
#include "disp_ioctl.h"

MI_MODULE_DEFINE()

MI_S32 mi_disp_GetOutputResolution(MI_DISP_GetOutputTiming_t *pstOutputtiming, MI_U32 *pu32Width, MI_U32 *pu32Height)
{
    MI_S32 s32Ret = 1;
    MI_U32 u32Width = 0;
    MI_U32 u32Height = 0;

    switch (pstOutputtiming->eOutputTiming)
    {
        case E_MI_DISP_OUTPUT_PAL:
            u32Width = 720;
            u32Height = 576;
            break;
        case E_MI_DISP_OUTPUT_NTSC:
            u32Width = 720;
            u32Height = 480;
            break;
        case E_MI_DISP_OUTPUT_960H_PAL:
            u32Width = 960;
            u32Height = 576;
            break;
        case E_MI_DISP_OUTPUT_960H_NTSC:
            u32Width = 960;
            u32Height = 480;
            break;
        case E_MI_DISP_OUTPUT_480i60:
        case E_MI_DISP_OUTPUT_480P60:
            u32Width = 720;
            u32Height = 480;
            break;
        case E_MI_DISP_OUTPUT_576i50:
        case E_MI_DISP_OUTPUT_576P50:
            u32Width = 720;
            u32Height = 576;
            break;
        case E_MI_DISP_OUTPUT_720P50:
        case E_MI_DISP_OUTPUT_720P60:
            u32Width = 1280;
            u32Height = 720;
            break;
        case E_MI_DISP_OUTPUT_1080P24:
        case E_MI_DISP_OUTPUT_1080P25:
        case E_MI_DISP_OUTPUT_1080P30:
        case E_MI_DISP_OUTPUT_1080I50:
        case E_MI_DISP_OUTPUT_1080I60:
        case E_MI_DISP_OUTPUT_1080P50:
        case E_MI_DISP_OUTPUT_1080P60:
            u32Width = 1920;
            u32Height = 1080;
            break;
        case E_MI_DISP_OUTPUT_640x480_60:
            u32Width = 640;
            u32Height = 480;
            break;
        case E_MI_DISP_OUTPUT_800x600_60:
            u32Width = 800;
            u32Height = 600;
            break;
        case E_MI_DISP_OUTPUT_1024x768_60:
            u32Width = 1024;
            u32Height = 768;
            break;
        case E_MI_DISP_OUTPUT_1280x1024_60:
            u32Width = 1280;
            u32Height = 1024;
            break;
        case E_MI_DISP_OUTPUT_1366x768_60:
            u32Width = 1366;
            u32Height = 768;
            break;
        case E_MI_DISP_OUTPUT_1440x900_60:
            u32Width = 1440;
            u32Height = 900;
            break;
        case E_MI_DISP_OUTPUT_1280x800_60:
            u32Width = 1280;
            u32Height = 800;
            break;
        case E_MI_DISP_OUTPUT_1680x1050_60:
            u32Width = 1680;
            u32Height = 1050;
            break;
        case E_MI_DISP_OUTPUT_1920x2160_30:
            u32Width = 1920;
            u32Height = 2160;
            break;
        case E_MI_DISP_OUTPUT_1600x1200_60:
            u32Width = 1600;
            u32Height = 1200;
            break;
        case E_MI_DISP_OUTPUT_1920x1200_60:
            u32Width = 1920;
            u32Height = 1200;
            break;
        case E_MI_DISP_OUTPUT_2560x1440_30:
            u32Width = 2560;
            u32Height = 1440;
            break;
        case E_MI_DISP_OUTPUT_2560x1600_60:
            u32Width = 2560;
            u32Height = 1600;
            break;
        case E_MI_DISP_OUTPUT_3840x2160_30:
        case E_MI_DISP_OUTPUT_3840x2160_60:
            u32Width = 3840;
            u32Height = 2160;
            break;
        case E_MI_DISP_OUTPUT_USER:
            u32Width = pstOutputtiming->stSyncInfo.u16Hpw;
            u32Height = pstOutputtiming->stSyncInfo.u16Vpw;
            break;
        default:
            u32Width = 0;
            u32Height = 0;
    }
    *pu32Width = u32Width;
    *pu32Height = u32Height;
    s32Ret = 0;
    return s32Ret;
}

MI_S32 mi_disp_AdjustScreenFrameSize(MI_U32 *pu32Width, MI_U32 *pu32Height)
{
    MI_U32 u32TmpWidth = *pu32Width;
    MI_U32 u32TmpHeight = *pu32Height;

    u32TmpWidth = u32TmpWidth >= 1280 ? 1280 : u32TmpWidth;
    u32TmpHeight = u32TmpHeight >= 720 ? 720 : u32TmpHeight;
    *pu32Width = u32TmpWidth;
    *pu32Height = u32TmpHeight;
    return 0;
}

MI_S32 mi_disp_GetScreenFrameSize(MI_U32 *pu32Size, MI_U32 *pu32Width, MI_U32 *pu32Height, MI_U32 *pu32Stride)
{
    MI_S32 s32Ret = 1;
    MI_U32 u32Width = 0;
    MI_U32 u32Height = 0;
    MI_U32 u32Size = 0;
    MI_DISP_GetOutputTiming_t stOutputTiming;

    memset(&stOutputTiming, 0, sizeof(MI_DISP_GetOutputTiming_t));
    s32Ret = MI_SYSCALL(MI_DISP_GET_SCREEN_FRAME_SIZE, &stOutputTiming);
    if (s32Ret == MI_SUCCESS)
    {
        mi_disp_GetOutputResolution(&stOutputTiming, &u32Width, &u32Height);
        mi_disp_GetOutputResolution(&stOutputTiming, &u32Width, &u32Height);
        mi_disp_AdjustScreenFrameSize(&u32Width, &u32Height);
        u32Size = (u32Width * u32Height) * 2;
        u32Size = (u32Size + 31) & ~ 31;
        *pu32Size = u32Size;
        *pu32Width = u32Width;
        *pu32Height = u32Height;
        *pu32Stride = u32Width * 2;
        s32Ret = 0;
        goto out;
    }
out:
    return s32Ret;
}

MI_S32 _mi_disp_GetScreenFrame(MI_DISP_LAYER DispLayer, MI_DISP_VideoFrame_t *pstVFrame)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_GetScreenFrame_t stGetScreenFrame;
    MI_PHY phyCapFrame;
    void *pVirtualAddress = NULL;
    MI_U8 *mma_heap_name = (MI_U8 *)"mma_heap_name0";
    MI_U32 u32FrameSize = 0;

    if (DispLayer > 2)
    {
        DBG_ERR(238, "Invild Display Layer!!!\n");
        goto out;
    }

    memset(&stGetScreenFrame, 0, sizeof(MI_DISP_GetScreenFrame_t));
    stGetScreenFrame.DispLayer = DispLayer;
    if (mi_disp_GetScreenFrameSize(&u32FrameSize, &stGetScreenFrame.stVFrame.u32Width,
        &stGetScreenFrame.stVFrame.u32Height, &stGetScreenFrame.stVFrame.u32Stride) != 0)
    {
        s32Ret = 1;
        goto out;
    }
    stGetScreenFrame.stVFrame.u32Size = u32FrameSize;
    if (MI_SYS_MMA_Alloc(mma_heap_name, u32FrameSize, &phyCapFrame) != 0)
    {
        s32Ret = 1;
        goto out;
    }
    stGetScreenFrame.stVFrame.aphyAddr = phyCapFrame;
    stGetScreenFrame.DispLayer = DispLayer;
    s32Ret = MI_SYSCALL(MI_DISP_GET_SCREEN_FRAME, &stGetScreenFrame);
    if (s32Ret == MI_SUCCESS)
    {
        pstVFrame->aphyAddr = stGetScreenFrame.stVFrame.aphyAddr;
        pstVFrame->ePixelFormat = stGetScreenFrame.stVFrame.ePixelFormat;
        pstVFrame->pavirAddr = stGetScreenFrame.stVFrame.pavirAddr;
        pstVFrame->u32Height = stGetScreenFrame.stVFrame.u32Height;
        pstVFrame->u32PrivateData = stGetScreenFrame.stVFrame.u32PrivateData;
        pstVFrame->u32Size = stGetScreenFrame.stVFrame.u32Size;
        pstVFrame->u32Width = stGetScreenFrame.stVFrame.u32Width;
        pstVFrame->u32Stride = stGetScreenFrame.stVFrame.u32Stride;
        if (MI_SYS_Mmap(phyCapFrame, u32FrameSize, &pVirtualAddress, 0) != 0)
        {
            MI_SYS_MMA_Free(phyCapFrame);
            s32Ret = 1;
            goto out;
        }
        pstVFrame->pavirAddr = pVirtualAddress;
    }
    else
    {
        MI_SYS_MMA_Free(phyCapFrame);
    }
    goto out;

out:
    return s32Ret;
}

MI_S32 _mi_disp_ReleaseScreenFrame(MI_DISP_LAYER DispLayer, MI_DISP_VideoFrame_t *pstVFrame)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_ReleaseScreenFrame_t stReleaseScreenFrame;

    if (pstVFrame == NULL)
    {
        s32Ret = MI_ERR_DISP_NULL_PTR;
        goto out;
    }

    memset(&stReleaseScreenFrame, 0, sizeof(MI_DISP_ReleaseScreenFrame_t));
    stReleaseScreenFrame.DispLayer = DispLayer;
    memcpy(&stReleaseScreenFrame.stVFrame, pstVFrame, sizeof(MI_DISP_VideoFrame_t));
    s32Ret = MI_SYSCALL(MI_DISP_RELEASE_SCREEN_FRAME, &stReleaseScreenFrame);
    if (s32Ret == MI_SUCCESS)
    {
        if (MI_SYS_Munmap(pstVFrame->pavirAddr, pstVFrame->u32Size) != 0)
        {
            s32Ret = 1;
            goto out;
        }
        if (MI_SYS_MMA_Free(pstVFrame->aphyAddr) != 0)
        {
            s32Ret = 1;
            goto out;
        }
    }

out:
    return s32Ret;
}

MI_S32 MI_DISP_Enable(MI_DISP_DEV DispDev)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;

    s32Ret = MI_SYSCALL(MI_DISP_ENABLE, &DispDev);
    return s32Ret;
}

MI_S32 MI_DISP_Disable(MI_DISP_DEV DispDev)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;

    s32Ret = MI_SYSCALL(MI_DISP_DISABLE, &DispDev);
    return s32Ret;
}

MI_S32 MI_DISP_SetPubAttr(MI_DISP_DEV DispDev, const MI_DISP_PubAttr_t *pstPubAttr)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_SetPubAttr_t stSetPubAttr;

    memset(&stSetPubAttr, 0, sizeof(MI_DISP_SetPubAttr_t));
    stSetPubAttr.DispDev = DispDev;
    memcpy(&stSetPubAttr.stPubAttr, pstPubAttr, sizeof(MI_DISP_PubAttr_t));
    s32Ret = MI_SYSCALL(MI_DISP_SET_PUB_ATTR, &stSetPubAttr);
    return s32Ret;
}

MI_S32 MI_DISP_GetPubAttr(MI_DISP_DEV DispDev, MI_DISP_PubAttr_t *pstPubAttr)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_GetPubAttr_t stGetPubAttr;

    memset(&stGetPubAttr, 0, sizeof(MI_DISP_GetPubAttr_t));
    stGetPubAttr.DispDev = DispDev;
    s32Ret = MI_SYSCALL(MI_DISP_GET_PUB_ATTR, &stGetPubAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstPubAttr, &stGetPubAttr.stPubAttr, sizeof(MI_DISP_PubAttr_t));
    }
    return s32Ret;
}

MI_S32 MI_DISP_DeviceAttach(MI_DISP_DEV DispSrcDev, MI_DISP_DEV DispDstDev)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_DeviceAttach_t stDeviceAttach;

    memset(&stDeviceAttach, 0, sizeof(MI_DISP_DeviceAttach_t));
    stDeviceAttach.DispSrcDev = DispSrcDev;
    stDeviceAttach.DispDstDev = DispDstDev;
    s32Ret = MI_SYSCALL(MI_DISP_DEVICE_ATTACH, &stDeviceAttach);
    return s32Ret;
}

MI_S32 MI_DISP_DeviceDetach(MI_DISP_DEV DispSrcDev, MI_DISP_DEV DispDstDev)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_DeviceDetach_t stDeviceDetach;

    memset(&stDeviceDetach, 0, sizeof(MI_DISP_DeviceDetach_t));
    stDeviceDetach.DispDstDev = DispDstDev;
    stDeviceDetach.DispSrcDev = DispSrcDev;
    s32Ret = MI_SYSCALL(MI_DISP_DEVICE_DETACH, &stDeviceDetach);
    return s32Ret;
}

MI_S32 MI_DISP_EnableVideoLayer(MI_DISP_LAYER DispLayer)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;

    s32Ret = MI_SYSCALL(MI_DISP_ENABLE_VIDEO_LAYER, &DispLayer);
    return s32Ret;
}

MI_S32 MI_DISP_DisableVideoLayer(MI_DISP_LAYER DispLayer)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;

    s32Ret = MI_SYSCALL(MI_DISP_DISABLE_VIDEO_LAYER, &DispLayer);
    return s32Ret;
}

MI_S32 MI_DISP_SetVideoLayerAttr(MI_DISP_LAYER DispLayer, const MI_DISP_VideoLayerAttr_t *pstLayerAttr)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_SetVideoLayerAttr_t stSetVideoLayerAttr;

    memset(&stSetVideoLayerAttr, 0, sizeof(MI_DISP_SetVideoLayerAttr_t));
    stSetVideoLayerAttr.DispLayer = DispLayer;
    memcpy(&stSetVideoLayerAttr.stLayerAttr, pstLayerAttr, sizeof(MI_DISP_VideoLayerAttr_t));
    s32Ret = MI_SYSCALL(MI_DISP_SET_VIDEO_LAYER_ATTR, &stSetVideoLayerAttr);
    return s32Ret;
}

MI_S32 MI_DISP_GetVideoLayerAttr(MI_DISP_LAYER DispLayer, MI_DISP_VideoLayerAttr_t *pstLayerAttr)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_GetVideoLayerAttr_t stGetVideoLayerAttr;

    memset(&stGetVideoLayerAttr, 0, sizeof(MI_DISP_GetVideoLayerAttr_t));
    stGetVideoLayerAttr.DispLayer = DispLayer;
    s32Ret = MI_SYSCALL(MI_DISP_GET_VIDEO_LAYER_ATTR, &stGetVideoLayerAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstLayerAttr, &stGetVideoLayerAttr.stLayerAttr, sizeof(MI_DISP_VideoLayerAttr_t));
    }
    return s32Ret;
}

MI_S32 MI_DISP_BindVideoLayer(MI_DISP_LAYER DispLayer, MI_DISP_DEV DispDev)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_BindVideoLayer_t stBindVideoLayer;

    memset(&stBindVideoLayer, 0, sizeof(MI_DISP_BindVideoLayer_t));
    stBindVideoLayer.DispLayer = DispLayer;
    stBindVideoLayer.DispDev = DispDev;
    s32Ret = MI_SYSCALL(MI_DISP_BIND_VIDEO_LAYER, &stBindVideoLayer);
    return s32Ret;
}

MI_S32 MI_DISP_UnBindVideoLayer(MI_DISP_LAYER DispLayer, MI_DISP_DEV DispDev)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_UnBindVideoLayer_t stUnBindVideoLayer;

    memset(&stUnBindVideoLayer, 0, sizeof(MI_DISP_UnBindVideoLayer_t));
    stUnBindVideoLayer.DispLayer = DispLayer;
    stUnBindVideoLayer.DispDev = DispDev;
    s32Ret = MI_SYSCALL(MI_DISP_UN_BIND_VIDEO_LAYER, &stUnBindVideoLayer);
    return s32Ret;
}

MI_S32 MI_DISP_SetPlayToleration(MI_DISP_LAYER DispLayer, MI_U32 u32Toleration)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_SetPlayToleration_t stSetPlayToleration;

    memset(&stSetPlayToleration, 0, sizeof(MI_DISP_SetPlayToleration_t));
    stSetPlayToleration.DispLayer = DispLayer;
    stSetPlayToleration.u32Toleration = u32Toleration;
    s32Ret = MI_SYSCALL(MI_DISP_SET_PLAY_TOLERATION, &stSetPlayToleration);
    return s32Ret;
}

MI_S32 MI_DISP_GetPlayToleration(MI_DISP_LAYER DispLayer, MI_U32 *pu32Toleration)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_GetPlayToleration_t stGetPlayToleration;

    memset(&stGetPlayToleration, 0, sizeof(MI_DISP_GetPlayToleration_t));
    stGetPlayToleration.DispLayer = DispLayer;
    s32Ret = MI_SYSCALL(MI_DISP_GET_PLAY_TOLERATION, &stGetPlayToleration);
    if (s32Ret == MI_SUCCESS)
    {
        *pu32Toleration = stGetPlayToleration.u32Toleration;
    }
    return s32Ret;
}

MI_S32 MI_DISP_GetScreenFrame(MI_DISP_LAYER DispLayer, MI_DISP_VideoFrame_t *pstVFrame)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;

    s32Ret = _mi_disp_GetScreenFrame(DispLayer, pstVFrame);
    return s32Ret;
}

MI_S32 MI_DISP_ReleaseScreenFrame(MI_DISP_LAYER DispLayer, MI_DISP_VideoFrame_t *pstVFrame)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;

    s32Ret = _mi_disp_ReleaseScreenFrame(DispLayer, pstVFrame);
    return s32Ret;
}

MI_S32 MI_DISP_SetVideoLayerAttrBegin(MI_DISP_LAYER DispLayer)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;

    s32Ret = MI_SYSCALL(MI_DISP_SET_VIDEO_LAYER_ATTR_BEGIN, &DispLayer);
    return s32Ret;
}

MI_S32 MI_DISP_SetVideoLayerAttrEnd(MI_DISP_LAYER DispLayer)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;

    s32Ret = MI_SYSCALL(MI_DISP_SET_VIDEO_LAYER_ATTR_END, &DispLayer);
    return s32Ret;
}

MI_S32 MI_DISP_SetInputPortAttr(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort,
                                const MI_DISP_InputPortAttr_t *pstInputPortAttr)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_SetInputPortAttr_t stSetInputPortAttr;

    memset(&stSetInputPortAttr, 0, sizeof(MI_DISP_SetInputPortAttr_t));
    stSetInputPortAttr.DispLayer = DispLayer;
    stSetInputPortAttr.LayerInputPort = LayerInputPort;
    memcpy(&stSetInputPortAttr.stInputPortAttr, pstInputPortAttr, sizeof(MI_DISP_InputPortAttr_t));
    s32Ret = MI_SYSCALL(MI_DISP_SET_INPUT_PORT_ATTR, &stSetInputPortAttr);
    return s32Ret;
}

MI_S32 MI_DISP_GetInputPortAttr(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort,
                                MI_DISP_InputPortAttr_t *pstInputPortAttr)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_GetInputPortAttr_t stGetInputPortAttr;

    memset(&stGetInputPortAttr, 0, sizeof(MI_DISP_GetInputPortAttr_t));
    stGetInputPortAttr.DispLayer = DispLayer;
    stGetInputPortAttr.LayerInputPort = LayerInputPort;
    s32Ret = MI_SYSCALL(MI_DISP_GET_INPUT_PORT_ATTR, &stGetInputPortAttr);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstInputPortAttr, &stGetInputPortAttr.stInputPortAttr, sizeof(MI_DISP_InputPortAttr_t));
    }
    return s32Ret;
}

MI_S32 MI_DISP_EnableInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_EnableInputPort_t stEnableInputPort;

    memset(&stEnableInputPort, 0, sizeof(MI_DISP_EnableInputPort_t));
    stEnableInputPort.DispLayer = DispLayer;
    stEnableInputPort.LayerInputPort = LayerInputPort;
    s32Ret = MI_SYSCALL(MI_DISP_ENABLE_INPUT_PORT, &stEnableInputPort);
    return s32Ret;
}

MI_S32 MI_DISP_DisableInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_DisableInputPort_t stDisableInputPort;

    memset(&stDisableInputPort, 0, sizeof(MI_DISP_DisableInputPort_t));
    stDisableInputPort.DispLayer = DispLayer;
    stDisableInputPort.LayerInputPort = LayerInputPort;
    s32Ret = MI_SYSCALL(MI_DISP_DISABLE_INPUT_PORT, &stDisableInputPort);
    return s32Ret;
}

MI_S32 MI_DISP_SetInputPortDispPos(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort,
                                   const MI_DISP_Position_t *pstDispPos)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_SetInputPortDispPos_t stSetInputPortDispPos;

    memset(&stSetInputPortDispPos, 0, sizeof(MI_DISP_SetInputPortDispPos_t));
    stSetInputPortDispPos.DispLayer = DispLayer;
    stSetInputPortDispPos.LayerInputPort = LayerInputPort;
    memcpy(&stSetInputPortDispPos.stDispPos, pstDispPos, sizeof(MI_DISP_Position_t));
    s32Ret = MI_SYSCALL(MI_DISP_SET_INPUT_PORT_DISP_POS, &stSetInputPortDispPos);
    return s32Ret;
}

MI_S32 MI_DISP_GetInputPortDispPos(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort,
                                   MI_DISP_Position_t *pstDispPos)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_GetInputPortDispPos_t stGetInputPortDispPos;

    memset(&stGetInputPortDispPos, 0, sizeof(MI_DISP_GetInputPortDispPos_t));
    stGetInputPortDispPos.DispLayer = DispLayer;
    stGetInputPortDispPos.LayerInputPort = LayerInputPort;
    s32Ret = MI_SYSCALL(MI_DISP_GET_INPUT_PORT_DISP_POS, &stGetInputPortDispPos);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstDispPos, &stGetInputPortDispPos.stDispPos, sizeof(MI_DISP_Position_t));
    }
    return s32Ret;
}

MI_S32 MI_DISP_PauseInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_PauseInputPort_t stPauseInputPort;

    memset(&stPauseInputPort, 0, sizeof(MI_DISP_PauseInputPort_t));
    stPauseInputPort.DispLayer = DispLayer;
    stPauseInputPort.LayerInputPort = LayerInputPort;
    s32Ret = MI_SYSCALL(MI_DISP_PAUSE_INPUT_PORT, &stPauseInputPort);
    return s32Ret;
}

MI_S32 MI_DISP_ResumeInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_ResumeInputPort_t stResumeInputPort;

    memset(&stResumeInputPort, 0, sizeof(MI_DISP_ResumeInputPort_t));
    stResumeInputPort.DispLayer = DispLayer;
    stResumeInputPort.LayerInputPort = LayerInputPort;
    s32Ret = MI_SYSCALL(MI_DISP_RESUME_INPUT_PORT, &stResumeInputPort);
    return s32Ret;
}

MI_S32 MI_DISP_StepInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_StepInputPort_t stStepInputPort;

    memset(&stStepInputPort, 0, sizeof(MI_DISP_StepInputPort_t));
    stStepInputPort.DispLayer = DispLayer;
    stStepInputPort.LayerInputPort = LayerInputPort;
    s32Ret = MI_SYSCALL(MI_DISP_STEP_INPUT_PORT, &stStepInputPort);
    return s32Ret;
}

MI_S32 MI_DISP_ShowInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_ShowInputPort_t stShowInputPort;

    memset(&stShowInputPort, 0, sizeof(MI_DISP_ShowInputPort_t));
    stShowInputPort.DispLayer = DispLayer;
    stShowInputPort.LayerInputPort = LayerInputPort;
    s32Ret = MI_SYSCALL(MI_DISP_SHOW_INPUT_PORT, &stShowInputPort);
    return s32Ret;
}

MI_S32 MI_DISP_HideInputPort(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_HideInputPort_t stHideInputPort;

    memset(&stHideInputPort, 0, sizeof(MI_DISP_HideInputPort_t));
    stHideInputPort.DispLayer = DispLayer;
    stHideInputPort.LayerInputPort = LayerInputPort;
    s32Ret = MI_SYSCALL(MI_DISP_HIDE_INPUT_PORT, &stHideInputPort);
    return s32Ret;
}

MI_S32 MI_DISP_SetInputPortSyncMode(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_DISP_SyncMode_e eMode)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_SetInputPortSyncMode_t stSetInputPortSyncMode;

    memset(&stSetInputPortSyncMode, 0, sizeof(MI_DISP_SetInputPortSyncMode_t));
    stSetInputPortSyncMode.DispLayer = DispLayer;
    stSetInputPortSyncMode.LayerInputPort = LayerInputPort;
    stSetInputPortSyncMode.eMode = eMode;
    s32Ret = MI_SYSCALL(MI_DISP_SET_INPUT_PORT_SYNC_MODE, &stSetInputPortSyncMode);
    return s32Ret;
}

MI_S32 MI_DISP_QueryInputPortStat(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort,
                                  MI_DISP_QueryChannelStatus_t *pstStatus)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_QueryInputPortStat_t stQueryInputPortStat;

    memset(&stQueryInputPortStat, 0, sizeof(MI_DISP_QueryInputPortStat_t));
    stQueryInputPortStat.DispLayer = DispLayer;
    stQueryInputPortStat.LayerInputPort = LayerInputPort;
    s32Ret = MI_SYSCALL(MI_DISP_QUERY_INPUT_PORT_STAT, &stQueryInputPortStat);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstStatus, &stQueryInputPortStat.stStatus, sizeof(MI_DISP_QueryChannelStatus_t));
    }
    return s32Ret;
}

MI_S32 MI_DISP_SetZoomInWindow(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort,
                               MI_DISP_VidWinRect_t *pstZoomRect)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_SetZoomInWindow_t stZoomWindowInfo;

    memset(&stZoomWindowInfo, 0, sizeof(MI_DISP_SetZoomInWindow_t));
    stZoomWindowInfo.DispLayer = DispLayer;
    stZoomWindowInfo.LayerInputPort = LayerInputPort;
    stZoomWindowInfo.stCropWin = *pstZoomRect;
    s32Ret = MI_SYSCALL(MI_DISP_SET_ZOOM_IN_WINDOW, &stZoomWindowInfo);
    return s32Ret;
}

MI_S32 MI_DISP_GetVgaParam(MI_DISP_DEV DispDev, MI_DISP_VgaParam_t *pstVgaParam)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_GetVgaParam_t stGetVgaParam;

    memset(&stGetVgaParam, 0, sizeof(MI_DISP_GetVgaParam_t));
    stGetVgaParam.DispDev = DispDev;
    s32Ret = MI_SYSCALL(MI_DISP_GET_VGA_PARAM, &stGetVgaParam);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstVgaParam, &stGetVgaParam.stVgaParam, sizeof(MI_DISP_VgaParam_t));
    }
    return s32Ret;
}

MI_S32 MI_DISP_SetVgaParam(MI_DISP_DEV DispDev, MI_DISP_VgaParam_t *pstVgaParam)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_SetVgaParam_t stSetVgaParam;

    memset(&stSetVgaParam, 0, sizeof(MI_DISP_SetVgaParam_t));
    stSetVgaParam.DispDev = DispDev;
    memcpy(&stSetVgaParam.stVgaParam, pstVgaParam, sizeof(MI_DISP_VgaParam_t));
    s32Ret = MI_SYSCALL(MI_DISP_SET_VGA_PARAM, &stSetVgaParam);
    return s32Ret;
}

MI_S32 MI_DISP_GetHdmiParam(MI_DISP_DEV DispDev, MI_DISP_HdmiParam_t *pstHdmiParam)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_GetHdmiParam_t stGetHdmiParam;

    memset(&stGetHdmiParam, 0, sizeof(MI_DISP_GetHdmiParam_t));
    stGetHdmiParam.DispDev = DispDev;
    s32Ret = MI_SYSCALL(MI_DISP_GET_HDMI_PARAM, &stGetHdmiParam);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstHdmiParam, &stGetHdmiParam.stHdmiParam, sizeof(MI_DISP_HdmiParam_t));
    }
    return s32Ret;
}

MI_S32 MI_DISP_SetHdmiParam(MI_DISP_DEV DispDev, MI_DISP_HdmiParam_t *pstHdmiParam)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_SetHdmiParam_t stSetHdmiParam;

    memset(&stSetHdmiParam, 0, sizeof(MI_DISP_SetHdmiParam_t));
    stSetHdmiParam.DispDev = DispDev;
    memcpy(&stSetHdmiParam.stHdmiParam, pstHdmiParam, sizeof(MI_DISP_HdmiParam_t));
    s32Ret = MI_SYSCALL(MI_DISP_SET_HDMI_PARAM, &stSetHdmiParam);
    return s32Ret;
}

MI_S32 MI_DISP_GetLcdParam(MI_DISP_DEV DispDev, MI_DISP_LcdParam_t *pstLcdParam)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_GetLcdParam_t stGetLcdParam;

    memset(&stGetLcdParam, 0, sizeof(MI_DISP_GetLcdParam_t));
    stGetLcdParam.DispDev = DispDev;
    s32Ret = MI_SYSCALL(MI_DISP_GET_LCD_PARAM, &stGetLcdParam);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstLcdParam, &stGetLcdParam.stLcdParam, sizeof(MI_DISP_LcdParam_t));
    }
    return s32Ret;
}

MI_S32 MI_DISP_SetLcdParam(MI_DISP_DEV DispDev, MI_DISP_LcdParam_t *pstLcdParam)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_SetLcdParam_t stSetLcdParam;

    memset(&stSetLcdParam, 0, sizeof(MI_DISP_SetLcdParam_t));
    stSetLcdParam.DispDev = DispDev;
    memcpy(&stSetLcdParam.stLcdParam, pstLcdParam, sizeof(MI_DISP_LcdParam_t));
    s32Ret = MI_SYSCALL(MI_DISP_SET_LCD_PARAM, &stSetLcdParam);
    return s32Ret;
}

MI_S32 MI_DISP_GetCvbsParam(MI_DISP_DEV DispDev, MI_DISP_CvbsParam_t *pstCvbsParam)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_GetCvbsParam_t stGetCvbsParam;

    memset(&stGetCvbsParam, 0, sizeof(MI_DISP_GetCvbsParam_t));
    stGetCvbsParam.DispDev = DispDev;
    s32Ret = MI_SYSCALL(MI_DISP_GET_CVBS_PARAM, &stGetCvbsParam);
    if (s32Ret == MI_SUCCESS)
    {
        pstCvbsParam->bEnable = stGetCvbsParam.stCvbsParam.bEnable;
    }
    return s32Ret;
}

MI_S32 MI_DISP_SetCvbsParam(MI_DISP_DEV DispDev, MI_DISP_CvbsParam_t *pstCvbsParam)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_SetCvbsParam_t stSetCvbsParam;

    memset(&stSetCvbsParam, 0, sizeof(MI_DISP_SetCvbsParam_t));
    stSetCvbsParam.DispDev = DispDev;
    stSetCvbsParam.stCvbsParam.bEnable = pstCvbsParam->bEnable;
    s32Ret = MI_SYSCALL(MI_DISP_SET_CVBS_PARAM, &stSetCvbsParam);
    return s32Ret;
}

MI_S32 MI_DISP_ClearInputPortBuffer(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_BOOL bClrAll)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_ClearInportBuff_t stClearInportbuff;

    memset(&stClearInportbuff, 0, sizeof(MI_DISP_ClearInportBuff_t));
    stClearInportbuff.DispLayer = DispLayer;
    stClearInportbuff.LayerInputPort = LayerInputPort;
    stClearInportbuff.bClrAll = bClrAll;
    s32Ret = MI_SYSCALL(MI_DISP_CLEAR_INPUT_PORT_BUFFER, &stClearInportbuff);
    return s32Ret;
}

MI_S32 MI_DISP_SetVideoLayerRotateMode(MI_DISP_LAYER DispLayer, MI_DISP_RotateConfig_t *pstRotateConfig)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_SetRotateConfig_t stSetRotateConfig;

    memset(&stSetRotateConfig, 0, sizeof(MI_DISP_SetRotateConfig_t));
    stSetRotateConfig.DispLayer = DispLayer;
    stSetRotateConfig.stRotateConfig.eRotateMode = pstRotateConfig->eRotateMode;
    s32Ret = MI_SYSCALL(MI_DISP_SET_VIDEO_LAYER_ROTATE_MODE, &stSetRotateConfig);
    return s32Ret;
}

MI_S32 MI_DISP_DeviceGetColorTempeture(MI_DISP_DEV DispDev, MI_DISP_ColorTemperature_t *pstColorTempInfo)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_GetColorTempInfo_t stGetColorTempInfo;

    memset(&stGetColorTempInfo, 0, sizeof(MI_DISP_GetColorTempInfo_t));
    stGetColorTempInfo.DispDev = DispDev;
    s32Ret = MI_SYSCALL(MI_DISP_DEVICE_GET_COLOR_TEMPETURE, &stGetColorTempInfo);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstColorTempInfo, &stGetColorTempInfo.stColorTempInfo, sizeof(MI_DISP_ColorTemperature_t));
    }
    return s32Ret;
}

MI_S32 MI_DISP_DeviceSetColorTempeture(MI_DISP_DEV DispDev, MI_DISP_ColorTemperature_t *pstColorTempInfo)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_SetColorTempInfo_t stSetColorTempInfo;

    memset(&stSetColorTempInfo, 0, sizeof(MI_DISP_SetColorTempInfo_t));
    stSetColorTempInfo.DispDev = DispDev;
    memcpy(&stSetColorTempInfo.stColorTempInfo, pstColorTempInfo, sizeof(MI_DISP_ColorTemperature_t));
    s32Ret = MI_SYSCALL(MI_DISP_DEVICE_SET_COLOR_TEMPETURE, &stSetColorTempInfo);
    return s32Ret;
}

MI_S32 MI_DISP_DeviceSetGammaParam(MI_DISP_DEV DispDev, MI_DISP_GammaParam_t *pstGammaParam)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_SetGammaParam_t stSetGammaParam;

    memset(&stSetGammaParam, 0, sizeof(MI_DISP_SetGammaParam_t));
    stSetGammaParam.DispDev = DispDev;
    memcpy(&stSetGammaParam.stGammaParam, pstGammaParam, sizeof(MI_DISP_GammaParam_t));
    s32Ret = MI_SYSCALL(MI_DISP_DEVICE_SET_GAMMA_PARAM, &stSetGammaParam);
    return s32Ret;
}

MI_S32 MI_DISP_GetInputPortPts(MI_DISP_LAYER DispLayer, MI_DISP_INPUTPORT LayerInputPort, MI_U64 *pu64Pts)
{
    MI_S32 s32Ret = MI_ERR_DISP_BUSY;
    MI_DISP_GetInputPortPts_t stGetPts;

    if (!pu64Pts)
    {
        return MI_ERR_DISP_NULL_PTR;
    }
    memset(&stGetPts, 0, sizeof(MI_DISP_GetInputPortPts_t));
    stGetPts.DispLayer = DispLayer;
    stGetPts.LayerInputPort = LayerInputPort;
    s32Ret = MI_SYSCALL(MI_DISP_GET_INPUT_PORT_PTS, &stGetPts);
    if (s32Ret == MI_SUCCESS)
    {
        *pu64Pts = stGetPts.u64Pts;
    }
    return s32Ret;
}

MI_S32 MI_DISP_DeviceSetPqConfig(MI_DISP_DEV DispDev, MI_U32 u32PqId)
{
    MI_DISP_SetPqConfig_t stSetPqConfig;

    memset(&stSetPqConfig, 0, sizeof(MI_DISP_SetPqConfig_t));
    stSetPqConfig.DispDev = DispDev;
    stSetPqConfig.u32PqId = u32PqId;
    return MI_SYSCALL(MI_DISP_DEVICE_SET_PQ_CONFIG, &stSetPqConfig);
}
