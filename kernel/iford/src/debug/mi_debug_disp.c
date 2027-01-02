#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "cam_os_condition.h"
#include "internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "cam_proc_wrapper.h"
#include "mhal_cmdq.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "cam_device_wrapper.h"
#include "mi_disp_datatype.h"
#include "disp/mi_disp_impl_datatype.h"
#include "../disp/mi_disp_modparam.h"
#include "../disp/hal_common/disp_debug.h"
#include "../disp/mi_disp_common.h"
#include "mi_debug.h"

void HAL_DISP_DEBUG_Init(void);
void HAL_DISP_DEBUG_DeInit(void);
MI_S32 _MI_DISP_DEBUG_ShowPanelParam(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 _MI_DISP_DEBUG_SetVideoLayerPriority(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 _MI_DISP_DEBUG_SetStatDuration(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 _MI_DISP_DEBUG_SetBufExtraSize(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 _MI_DISP_DEBUG_SetDecompressMode(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 _MI_DISP_DEBUG_TraceOnOff(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 _MI_DISP_DEBUG_ClearInputPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 _MI_DISP_DEBUG_StepInputPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 _MI_DISP_DEBUG_ResumeInputPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 _MI_DISP_DEBUG_PauseInputPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 _MI_DISP_DEBUG_ShowInputPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 _MI_DISP_DEBUG_HideInputPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 _MI_DISP_DEBUG_SetInputPortCrop(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 _MI_DISP_DEBUG_SetRotateMode(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 _MI_DISP_DEBUG_SetColorTempInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 _MI_DISP_DEBUG_SetCsc(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 _MI_DISP_DEBUG_SetBgColor(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 _MI_DISP_DEBUG_StopGetInBuff(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 _MI_DISP_DEBUG_DumpFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);

MI_DISP_IMPL_ModRefOpsParam_t **g_ppstDispModRefOpsParam;

static mi_sys_ModuleDevProcDbgFsCmd_t g_astDispDbgFsCmds[19] = {
    {.pu8Cmd = "dumpframe", .fpExecCmd = _MI_DISP_DEBUG_DumpFrame},
    {.pu8Cmd = "stopgetbuff", .fpExecCmd = _MI_DISP_DEBUG_StopGetInBuff},
    {.pu8Cmd = "bgcolor", .fpExecCmd = _MI_DISP_DEBUG_SetBgColor},
    {.pu8Cmd = "csc", .fpExecCmd = _MI_DISP_DEBUG_SetCsc},
    {.pu8Cmd = "colortemp", .fpExecCmd = _MI_DISP_DEBUG_SetColorTempInfo},
    {.pu8Cmd = "rotate", .fpExecCmd = _MI_DISP_DEBUG_SetRotateMode},
    {.pu8Cmd = "crop", .fpExecCmd = _MI_DISP_DEBUG_SetInputPortCrop},
    {.pu8Cmd = "hide", .fpExecCmd = _MI_DISP_DEBUG_HideInputPort},
    {.pu8Cmd = "show", .fpExecCmd = _MI_DISP_DEBUG_ShowInputPort},
    {.pu8Cmd = "pause", .fpExecCmd = _MI_DISP_DEBUG_PauseInputPort},
    {.pu8Cmd = "resume", .fpExecCmd = _MI_DISP_DEBUG_ResumeInputPort},
    {.pu8Cmd = "step", .fpExecCmd = _MI_DISP_DEBUG_StepInputPort},
    {.pu8Cmd = "clear", .fpExecCmd = _MI_DISP_DEBUG_ClearInputPort},
    {.pu8Cmd = "trace", .fpExecCmd = _MI_DISP_DEBUG_TraceOnOff},
    {.pu8Cmd = "setdecompress", .fpExecCmd = _MI_DISP_DEBUG_SetDecompressMode},
    {.pu8Cmd = "setbufextra", .fpExecCmd = _MI_DISP_DEBUG_SetBufExtraSize},
    {.pu8Cmd = "setstatdut", .fpExecCmd = _MI_DISP_DEBUG_SetStatDuration},
    {.pu8Cmd = "setpriority", .fpExecCmd = _MI_DISP_DEBUG_SetVideoLayerPriority},
    {.pu8Cmd = "showpnlparam", .fpExecCmd = _MI_DISP_DEBUG_ShowPanelParam},
};

static __always_inline MI_U64 _MI_DISP_DEBUG_GetStatMs(MI_DISP_IMPL_PerfStatInfo_t *pstPerfStatInfo)
{
    return CamOsJiffiesToMs(pstPerfStatInfo->u64CntJiffiesDiff) > 1 ? CamOsJiffiesToMs(pstPerfStatInfo->u64CntJiffiesDiff) : 1;
}

static MI_BOOL _MI_DISP_DEBUG_GetVideoLayerTypeByLayerId(const MI_U32 u32LayerId, MI_U32 *pu32LayerType)
{
    MI_U32 u32Val;

    switch (u32LayerId)
    {
        case 0:
        case 2:
            *pu32LayerType = 1;
            return 1;
        case 1:
        case 3:
            u32Val = 0;
            break;
        default:
            DBG_ERR(57, "invalid :%d\n", u32LayerId);
            return 0;
        case 8:
        case 9:
            u32Val = 2;
            break;
        case 0xc:
        case 0xe:
            u32Val = 3;
            break;
        case 0xd:
        case 0xf:
            u32Val = 4;
    }
    *pu32LayerType = u32Val;
    return 1;
}

static __always_inline char *_MI_DISP_DEBUG_GetFormatName(MI_SYS_PixelFormat_e ePixelFormat)
{
    switch (ePixelFormat)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
            return "yuv422yuyv";
        case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
            return "yuv422yvyu";
        case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
            return "yuv422uyvy";
        case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
            return "yuv422vyuy";
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
            return "argb8888";
        case E_MI_SYS_PIXEL_FRAME_ABGR8888:
            return "abgr8888";
        case E_MI_SYS_PIXEL_FRAME_BGRA8888:
            return "bgra8888";
        case E_MI_SYS_PIXEL_FRAME_RGB565:
            return "rgb565";
        case E_MI_SYS_PIXEL_FRAME_ARGB1555:
            return "argb1555";
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
            return "yuv422sp";
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            return "yuv420sp";
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
            return "yuv420nv21";
        case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
            return "yuv422p";
        case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
            return "yuv420p";
        default:
            return "UNKNOWN";
    }
}

void _MI_DISP_DEBUG_DumpFrameFromChn(MI_SYS_BufInfo_t *pstBufInfo, MI_DISP_IMPL_InputChnRes_t *pstChnRes)
{
    MI_SYS_PixelFormat_e ePixelFormat = E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420;
    MI_U32               u32Stride    = 0;
    MI_U32               u32Height    = 0;
    MI_S8                s8FilePath[256];

    if (pstBufInfo->eBufType == E_MI_SYS_BUFDATA_FRAME)
    {
        ePixelFormat = pstBufInfo->stFrameData.ePixelFormat;
        u32Stride    = pstBufInfo->stFrameData.u32Stride[0];
        u32Height    = pstBufInfo->stFrameData.u16Height;
    }
    CamOsSprintf((char *)s8FilePath, "%s/dump_disp_layer%d_inport%d_size%u_%u_%s_frame%u.yuv", pstChnRes->pu8DumpFramePath,
                 pstChnRes->pstLayerRes->u32LayerId, pstChnRes->u16ChnId, u32Stride, u32Height, _MI_DISP_DEBUG_GetFormatName(ePixelFormat),
                 pstChnRes->u32DumpFrameSeq++);
    (*g_ppstDispModRefOpsParam)->stDispProcfsOps.DumpFrame(pstBufInfo, s8FilePath);
}

MI_S32 _MI_DISP_DEBUG_DumpFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 u32LayerId;
    MI_U32 u32PortId;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;

    MI_BUG_ON(105, !handle.OnPrintOut);
    if (argc != 4)
    {
        return MI_ERR_DISP_FAILED;
    }
    u32LayerId = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32PortId = CamOsStrtoul((char *)argv[2], NULL, 10);
    pstChnRes = (*g_ppstDispModRefOpsParam)->stDispProcfsOps.GetChnRes(u32LayerId, u32PortId);
    MI_BUG_ON(115, !pstChnRes);
    CamOsTsemDown(&pstChnRes->stChnResSem);
    if (!pstChnRes->pstOnScreenTask)
    {
        CamOsTsemUp(&pstChnRes->stChnResSem);
        return MI_ERR_DISP_FAILED;
    }
    CamOsStrncpy((char *)pstChnRes->pu8DumpFramePath, (char *)argv[3], 127);
    _MI_DISP_DEBUG_DumpFrameFromChn(pstChnRes->pstOnScreenTask->pastInputPortBufInfo[0], pstChnRes);
    CamOsTsemUp(&pstChnRes->stChnResSem);
    return 0;
}

MI_S32 _MI_DISP_DEBUG_StopGetInBuff(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_U8                       u8LayerId;
    MI_U32                      u32ChnId, u32StatDurationSec;

    MI_BUG_ON(145, !handle.OnPrintOut);
    if (argc < 4)
    {
        return MI_ERR_DISP_FAILED;
    }
    u8LayerId = CamOsStrtoul((char *)argv[1], NULL, 0);
    u32ChnId  = CamOsStrtoul((char *)argv[2], NULL, 0);
    pstChnRes = (*g_ppstDispModRefOpsParam)->stDispProcfsOps.GetChnRes(u8LayerId, u32ChnId);
    if (!pstChnRes)
    {
        return MI_ERR_DISP_FAILED;
    }
    if (!CamOsStrncasecmp((char *)argv[3], "ON", 2) || !CamOsStrncmp((char *)argv[3], "1", 1))
    {
        pstChnRes->bStopGetInBuf = TRUE;
    }
    else if (!CamOsStrncasecmp((char *)argv[3], "OFF", 3) || !CamOsStrncmp((char *)argv[3], "0", 1))
    {
        pstChnRes->bStopGetInBuf = FALSE;
    }
    u32StatDurationSec = pstChnRes->stPerfStatInfo.u64StatDurationSec;
    CamOsMemset(&pstChnRes->stPerfStatInfo, 0, sizeof(MI_DISP_IMPL_PerfStatInfo_t));
    pstChnRes->stPerfStatInfo.u64StatDurationSec = u32StatDurationSec;
    return 0;
}

MI_S32 _MI_DISP_DEBUG_SetBgColor(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    u32 u32Val2;
    MI_DISP_IMPL_DevRes_t *pstDevRes;

    if (argc > 2)
    {
        u32Val = CamOsStrtoul((char *)argv[1], NULL, 0);
        u32Val2 = CamOsStrtoul((char *)argv[2], NULL, 0x10);
        pstDevRes = (*g_ppstDispModRefOpsParam)->stDispProcfsOps.GetDevRes(u32Val);
        if ((pstDevRes) && (pstDevRes->pDispDevObj))
        {
            (*g_ppstDispModRefOpsParam)->stDispProcfsOps.SetBackGroundColor(pstDevRes->pDispDevObj, u32Val2);
            pstDevRes->stPubAttr.u32BgColor = u32Val2;
            return 0;
        }
    }
    return MI_ERR_DISP_FAILED;
}

MI_S32 _MI_DISP_DEBUG_SetCsc(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    MI_DISP_IMPL_DevRes_t *pstDevRes;
    MI_DISP_LcdParam_t stLcdParam;
    MI_DISP_CvbsParam_t stCvbsParam;
    MI_DISP_HdmiParam_t stHdmiParam;
    MI_DISP_VgaParam_t stVgaParam;

    MI_BUG_ON(222, !handle.OnPrintOut);
    if (argc > 8)
    {
        u32Val = CamOsStrtoul((char *)argv[1], NULL, 0);
        pstDevRes = (*g_ppstDispModRefOpsParam)->stDispProcfsOps.GetDevRes(u32Val);
        if (pstDevRes)
        {
            if (pstDevRes->u32Interface & 0x20)
            {
                (*g_ppstDispModRefOpsParam)->stDispProcfsOps.GetHdmiParam(u32Val, &stHdmiParam);
                stHdmiParam.stCsc.eCscMatrix = CamOsStrtoul((char *)argv[2], NULL, 0);
                stHdmiParam.stCsc.u32Contrast = CamOsStrtoul((char *)argv[3], NULL, 0);
                stHdmiParam.stCsc.u32Hue = CamOsStrtoul((char *)argv[4], NULL, 0);
                stHdmiParam.stCsc.u32Luma = CamOsStrtoul((char *)argv[5], NULL, 0);
                stHdmiParam.stCsc.u32Saturation = CamOsStrtoul((char *)argv[6], NULL, 0);
                stHdmiParam.u32Sharpness = CamOsStrtoul((char *)argv[7], NULL, 0);
                (*g_ppstDispModRefOpsParam)->stDispProcfsOps.SetHdmiParam(u32Val, &stHdmiParam);
            }
            if (pstDevRes->u32Interface & 0x40)
            {
                (*g_ppstDispModRefOpsParam)->stDispProcfsOps.GetLcdParam(u32Val, &stLcdParam);
                stLcdParam.stCsc.eCscMatrix = CamOsStrtoul((char *)argv[2], NULL, 0);
                stLcdParam.stCsc.u32Contrast = CamOsStrtoul((char *)argv[3], NULL, 0);
                stLcdParam.stCsc.u32Hue = CamOsStrtoul((char *)argv[4], NULL, 0);
                stLcdParam.stCsc.u32Luma = CamOsStrtoul((char *)argv[5], NULL, 0);
                stLcdParam.stCsc.u32Saturation = CamOsStrtoul((char *)argv[6], NULL, 0);
                stLcdParam.u32Sharpness = CamOsStrtoul((char *)argv[7], NULL, 0);
                (*g_ppstDispModRefOpsParam)->stDispProcfsOps.SetLcdParam(u32Val, &stLcdParam);
            }
            if (pstDevRes->u32Interface & 0x4)
            {
                (*g_ppstDispModRefOpsParam)->stDispProcfsOps.GetVgaParam(u32Val, &stVgaParam);
                stVgaParam.stCsc.eCscMatrix = CamOsStrtoul((char *)argv[2], NULL, 0);
                stVgaParam.stCsc.u32Contrast = CamOsStrtoul((char *)argv[3], NULL, 0);
                stVgaParam.stCsc.u32Hue = CamOsStrtoul((char *)argv[4], NULL, 0);
                stVgaParam.stCsc.u32Luma = CamOsStrtoul((char *)argv[5], NULL, 0);
                stVgaParam.stCsc.u32Saturation = CamOsStrtoul((char *)argv[6], NULL, 0);
                stVgaParam.u32Sharpness = CamOsStrtoul((char *)argv[7], NULL, 0);
                stVgaParam.u32Gain = CamOsStrtoul((char *)argv[8], NULL, 0);
                (*g_ppstDispModRefOpsParam)->stDispProcfsOps.SetVgaParam(u32Val, &stVgaParam);
            }
            if ((pstDevRes->u32Interface & 1) == 0)
            {
                return 0;
            }
            CamOsMemset(&stCvbsParam, 0, sizeof(stCvbsParam));
            (*g_ppstDispModRefOpsParam)->stDispProcfsOps.GetCvbsParam(u32Val, &stCvbsParam);
            stCvbsParam.stCsc.eCscMatrix = CamOsStrtoul((char *)argv[2], NULL, 0);
            stCvbsParam.stCsc.u32Contrast = CamOsStrtoul((char *)argv[3], NULL, 0);
            stCvbsParam.stCsc.u32Hue = CamOsStrtoul((char *)argv[4], NULL, 0);
            stCvbsParam.stCsc.u32Luma = CamOsStrtoul((char *)argv[5], NULL, 0);
            stCvbsParam.stCsc.u32Saturation = CamOsStrtoul((char *)argv[6], NULL, 0);
            stCvbsParam.u32Sharpness = CamOsStrtoul((char *)argv[7], NULL, 0);
            (*g_ppstDispModRefOpsParam)->stDispProcfsOps.SetCvbsParam(u32Val, &stCvbsParam);
            return 0;
        }
    }
    return MI_ERR_DISP_FAILED;
}

MI_S32 _MI_DISP_DEBUG_SetColorTempInfo(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    MI_DISP_ColorTemperature_t stColortTempInfo;

    CamOsMemset(&stColortTempInfo, 0, sizeof(stColortTempInfo));
    MI_BUG_ON(297, !handle.OnPrintOut);
    if (argc < 8)
    {
        return MI_ERR_DISP_FAILED;
    }
    u32Val = CamOsStrtoul((char *)argv[1], NULL, 0);
    stColortTempInfo.u16BlueOffset = CamOsStrtoul((char *)argv[2], NULL, 0);
    stColortTempInfo.u16GreenOffset = CamOsStrtoul((char *)argv[3], NULL, 0);
    stColortTempInfo.u16RedOffset = CamOsStrtoul((char *)argv[4], NULL, 0);
    stColortTempInfo.u16BlueColor = CamOsStrtoul((char *)argv[5], NULL, 0);
    stColortTempInfo.u16GreenColor = CamOsStrtoul((char *)argv[6], NULL, 0);
    stColortTempInfo.u16RedColor = CamOsStrtoul((char *)argv[7], NULL, 0);
    (*g_ppstDispModRefOpsParam)->stDispProcfsOps.SetDeviceColorTempeture(u32Val & 0xff, &stColortTempInfo);
    return 0;
}

MI_S32 _MI_DISP_DEBUG_SetRotateMode(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    MI_DISP_RotateConfig_t stRotateConfig;

    MI_BUG_ON(328, !handle.OnPrintOut);
    if (argc < 3)
    {
        return MI_ERR_DISP_FAILED;
    }
    u32Val = CamOsStrtoul((char *)argv[1], NULL, 0);
    stRotateConfig.eRotateMode = CamOsStrtoul((char *)argv[2], NULL, 0);
    (*g_ppstDispModRefOpsParam)->stDispProcfsOps.SetVideoLayerRotateMode(u32Val & 0xff, &stRotateConfig);
    return 0;
}

MI_S32 _MI_DISP_DEBUG_SetInputPortCrop(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    u32 u32Val2;
    MI_DISP_VidWinRect_t stCropWin;

    MI_BUG_ON(352, !handle.OnPrintOut);
    if (argc < 7)
    {
        return MI_ERR_DISP_FAILED;
    }
    u32Val = CamOsStrtoul((char *)argv[1], NULL, 0);
    u32Val2 = CamOsStrtoul((char *)argv[2], NULL, 0);
    stCropWin.u16X = CamOsStrtoul((char *)argv[3], NULL, 0);
    stCropWin.u16Y = CamOsStrtoul((char *)argv[4], NULL, 0);
    stCropWin.u16Width = CamOsStrtoul((char *)argv[5], NULL, 0);
    stCropWin.u16Height = CamOsStrtoul((char *)argv[6], NULL, 0);
    (*g_ppstDispModRefOpsParam)->stDispProcfsOps.SetInputPortCrop(u32Val & 0xff, u32Val2 & 0xff, &stCropWin);
    return 0;
}

MI_S32 _MI_DISP_DEBUG_HideInputPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    u32 u32Val2;

    MI_BUG_ON(380, !handle.OnPrintOut);
    if (argc < 3)
    {
        return MI_ERR_DISP_FAILED;
    }
    u32Val = CamOsStrtoul((char *)argv[1], NULL, 0);
    u32Val2 = CamOsStrtoul((char *)argv[2], NULL, 0);
    (*g_ppstDispModRefOpsParam)->stDispProcfsOps.SetInputPortHide(u32Val & 0xff, u32Val2 & 0xff);
    return 0;
}

MI_S32 _MI_DISP_DEBUG_ShowInputPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    u32 u32Val2;

    MI_BUG_ON(404, !handle.OnPrintOut);
    if (argc < 3)
    {
        return MI_ERR_DISP_FAILED;
    }
    u32Val = CamOsStrtoul((char *)argv[1], NULL, 0);
    u32Val2 = CamOsStrtoul((char *)argv[2], NULL, 0);
    (*g_ppstDispModRefOpsParam)->stDispProcfsOps.SetInputPortShow(u32Val & 0xff, u32Val2 & 0xff);
    return 0;
}

MI_S32 _MI_DISP_DEBUG_PauseInputPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    u32 u32Val2;

    MI_BUG_ON(428, !handle.OnPrintOut);
    if (argc < 3)
    {
        return MI_ERR_DISP_FAILED;
    }
    u32Val = CamOsStrtoul((char *)argv[1], NULL, 0);
    u32Val2 = CamOsStrtoul((char *)argv[2], NULL, 0);
    (*g_ppstDispModRefOpsParam)->stDispProcfsOps.SetInputPortPause(u32Val & 0xff, u32Val2 & 0xff);
    return 0;
}

MI_S32 _MI_DISP_DEBUG_ResumeInputPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    u32 u32Val2;

    MI_BUG_ON(452, !handle.OnPrintOut);
    if (argc < 3)
    {
        return MI_ERR_DISP_FAILED;
    }
    u32Val = CamOsStrtoul((char *)argv[1], NULL, 0);
    u32Val2 = CamOsStrtoul((char *)argv[2], NULL, 0);
    (*g_ppstDispModRefOpsParam)->stDispProcfsOps.SetInputPortResume(u32Val & 0xff, u32Val2 & 0xff);
    return 0;
}

MI_S32 _MI_DISP_DEBUG_StepInputPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    u32 u32Val2;

    MI_BUG_ON(476, !handle.OnPrintOut);
    if (argc < 3)
    {
        return MI_ERR_DISP_FAILED;
    }
    u32Val = CamOsStrtoul((char *)argv[1], NULL, 0);
    u32Val2 = CamOsStrtoul((char *)argv[2], NULL, 0);
    (*g_ppstDispModRefOpsParam)->stDispProcfsOps.SetInputPortStep(u32Val & 0xff, u32Val2 & 0xff);
    return 0;
}

MI_S32 _MI_DISP_DEBUG_ClearInputPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_DISP_IMPL_ModRes_t *     pstModRes = (*g_ppstDispModRefOpsParam)->pstModRes;
    MI_DISP_IMPL_DevRes_t *     pstDevRes;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_U32                      u32LayerId, u32ChnId;
    MI_U32                      i, j;

    MI_BUG_ON(504, !handle.OnPrintOut);
    if (argc < 3)
    {
        return MI_ERR_DISP_FAILED;
    }
    if (CamOsStrncasecmp((char *)argv[1], "all", 3))
    {
        u32LayerId = CamOsStrtoul((char *)argv[1], NULL, 0);
        u32ChnId   = CamOsStrtoul((char *)argv[2], NULL, 0);
        (*g_ppstDispModRefOpsParam)->stDispProcfsOps.SetInputPortClear(u32LayerId, u32ChnId, 0);
        return 0;
    }
    if (!CamOsStrncmp((char *)argv[2], "1", 1))
    {
        for (i = 0; i < pstModRes->stCapabilityCfg.u32DeviceCnt; i++)
        {
            pstDevRes = (*g_ppstDispModRefOpsParam)->stDispProcfsOps.GetDevRes(i);
            if (!pstDevRes)
            {
                continue;
            }
            for (j = 0; j < 66; j++)
            {
                pstChnRes = pstDevRes->apstInputChnRes[j];
                if (pstChnRes && pstChnRes->pstLayerRes)
                {
                    (*g_ppstDispModRefOpsParam)->stDispProcfsOps.SetInputPortDisable(pstDevRes, pstChnRes);
                }
            }
        }
    }
    else
    {
        for (i = 0; i < pstModRes->stCapabilityCfg.u32DeviceCnt; i++)
        {
            pstDevRes = (*g_ppstDispModRefOpsParam)->stDispProcfsOps.GetDevRes(i);
            if (!pstDevRes)
            {
                continue;
            }
            for (j = 0; j < 66; j++)
            {
                pstChnRes = pstDevRes->apstInputChnRes[j];
                if (pstChnRes && pstChnRes->pstLayerRes)
                {
                    (*g_ppstDispModRefOpsParam)->stDispProcfsOps.SetInputPortEnable(pstDevRes, pstChnRes);
                }
            }
        }
    }
    return 0;
}

MI_S32 _MI_DISP_DEBUG_TraceOnOff(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    int s32LayerId, s32Level;
    int i;

    if (argc < 3)
    {
        return MI_ERR_DISP_FAILED;
    }
    s32LayerId = CamOsStrtol((char *)argv[1], NULL, 0);
    s32Level   = CamOsStrtol((char *)argv[2], NULL, 0);
    if (s32LayerId < 0)
    {
        for (i = 0; i < 16; i++)
        {
            (*g_ppstDispModRefOpsParam)->pstModuleParam->au32LayerTraceLevel[i] = s32Level;
        }
    }
    else if (s32LayerId < 16)
    {
        (*g_ppstDispModRefOpsParam)->pstModuleParam->au32LayerTraceLevel[s32LayerId] = s32Level;
    }
    return 0;
}

MI_S32 _MI_DISP_DEBUG_SetDecompressMode(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_DISP_IMPL_LayerRes_t *    pstLayerRes;
    MI_DISP_IMPL_DevRes_t *      pstDevRes;
    MI_DISP_IMPL_InputChnRes_t * pstChnRes;
    MI_SYS_FrameBufExtraConfig_t stInputAlignment;
    MI_U8                        u8LayerId, u8Mode;
    MI_U32                       u32ChnId;

    CamOsMemset(&stInputAlignment, 0, sizeof(MI_SYS_FrameBufExtraConfig_t));
    MI_BUG_ON(611, !handle.OnPrintOut);
    if (argc < 4)
    {
        return MI_ERR_DISP_FAILED;
    }
    u8LayerId   = CamOsStrtoul((char *)argv[1], NULL, 0);
    u32ChnId    = CamOsStrtoul((char *)argv[2], NULL, 0);
    pstLayerRes = (*g_ppstDispModRefOpsParam)->stDispProcfsOps.GetLayerRes(u8LayerId);
    if (!pstLayerRes)
    {
        return MI_ERR_DISP_FAILED;
    }
    pstDevRes = pstLayerRes->pstDevRes;
    pstChnRes = (*g_ppstDispModRefOpsParam)->stDispProcfsOps.GetChnRes(u8LayerId, u32ChnId);
    if (!pstChnRes)
    {
        return MI_ERR_DISP_FAILED;
    }
    u8Mode = CamOsStrtoul((char *)argv[3], NULL, 0);
    if (u8Mode >= E_MI_SYS_COMPRESS_MODE_BUTT)
    {
        return MI_ERR_DISP_FAILED;
    }
    pstChnRes->stInputPortAttr.eDecompressMode = u8Mode;
    (*g_ppstDispModRefOpsParam)->stDispProcfsOps.GetInputPortBufConfig(pstChnRes, &stInputAlignment);
    g_mi_sys_internal_apis.mi_sys_SetInputPortBufExtConf(pstDevRes->hDevSysHandle, pstChnRes->u16ChnId, 0, 0, &stInputAlignment);
    return 0;
}

MI_S32 _MI_DISP_DEBUG_SetBufExtraSize(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_DISP_IMPL_ModRes_t *      pstModRes = (*g_ppstDispModRefOpsParam)->pstModRes;
    MI_DISP_IMPL_LayerRes_t *    pstLayerRes;
    MI_DISP_IMPL_InputChnRes_t * pstChnRes;
    MI_SYS_FrameBufExtraConfig_t stInputAlignment;
    MI_U16                       u16ChnId;
    MI_U8                        i;

    MI_BUG_ON(663, !handle.OnPrintOut);
    if (argc < 2)
    {
        return MI_ERR_DISP_FAILED;
    }
    (*g_ppstDispModRefOpsParam)->pstModuleParam->s32InBufExtraSize = CamOsStrtoul((char *)argv[1], NULL, 10);
    DBG_INFO(670, "BufExtraSize: %d\n", (*g_ppstDispModRefOpsParam)->pstModuleParam->s32InBufExtraSize);
    for (i = 0; i < pstModRes->stCapabilityCfg.u32LayerCnt; i++)
    {
        pstLayerRes = (*g_ppstDispModRefOpsParam)->stDispProcfsOps.GetLayerRes(i);
        if (!pstLayerRes || !pstLayerRes->pstDevRes)
        {
            continue;
        }
        CAM_OS_LIST_FOR_EACH_ENTRY(pstChnRes, &pstLayerRes->stLayerChnRefer, stLayerChnRefer)
        {
            if (pstChnRes->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_ENABLE)
            {
                u16ChnId = pstChnRes->u16ChnId;
                CamOsMemset(&stInputAlignment, 0, sizeof(MI_SYS_FrameBufExtraConfig_t));
                (*g_ppstDispModRefOpsParam)->stDispProcfsOps.GetInputPortBufConfig(pstChnRes, &stInputAlignment);
                g_mi_sys_internal_apis.mi_sys_SetInputPortBufExtConf(pstLayerRes->pstDevRes->hDevSysHandle, u16ChnId, 0, 0, &stInputAlignment);
            }
        }
    }
    return 0;
}

MI_S32 _MI_DISP_DEBUG_SetStatDuration(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_DISP_IMPL_ModRes_t *     pstModRes = (*g_ppstDispModRefOpsParam)->pstModRes;
    MI_DISP_IMPL_DevRes_t *     pstDevRes;
    MI_DISP_IMPL_LayerRes_t *   pstLayerRes;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes;
    MI_U32                      u32StatDurationSec;
    MI_U8                       i;

    MI_BUG_ON(709, !handle.OnPrintOut);
    if (argc < 2)
    {
        return MI_ERR_DISP_FAILED;
    }
    pstDevRes = (*g_ppstDispModRefOpsParam)->stDispProcfsOps.GetDevRes(u8DevId);
    MI_BUG_ON(717, !pstDevRes);
    u32StatDurationSec = CamOsStrtoul((char *)argv[1], NULL, 0);
    CamOsMemset(&pstDevRes->stPerfStatInfo, 0, sizeof(MI_DISP_IMPL_PerfStatInfo_t));
    pstDevRes->stPerfStatInfo.u64StatDurationSec = u32StatDurationSec;
    for (i = 0; i < pstModRes->stCapabilityCfg.u32LayerCnt; i++)
    {
        pstLayerRes = (*g_ppstDispModRefOpsParam)->stDispProcfsOps.GetLayerRes(i);
        if (!pstLayerRes || !pstLayerRes->pstDevRes)
        {
            continue;
        }
        CAM_OS_LIST_FOR_EACH_ENTRY(pstChnRes, &pstLayerRes->stLayerChnRefer, stLayerChnRefer)
        {
            if (pstChnRes->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_ENABLE)
            {
                CamOsMemset(&pstChnRes->stPerfStatInfo, 0, sizeof(MI_DISP_IMPL_PerfStatInfo_t));
                pstChnRes->stPerfStatInfo.u64StatDurationSec = u32StatDurationSec;
            }
        }
    }
    return 0;
}

MI_S32 _MI_DISP_DEBUG_SetVideoLayerPriority(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_DISP_IMPL_LayerRes_t *pstLayerRes;
    MI_U32                   u32LayerType = 0;
    MI_U32                   u32LayerId, u32Priority;

    MI_BUG_ON(754, !handle.OnPrintOut);
    MI_BUG_ON(755, !*g_ppstDispModRefOpsParam);
    if (argc < 3)
    {
        return MI_ERR_DISP_FAILED;
    }
    u32LayerId = CamOsStrtoul((char *)argv[1], NULL, 0);
    if (!_MI_DISP_DEBUG_GetVideoLayerTypeByLayerId(u32LayerId, &u32LayerType))
    {
        return MI_ERR_DISP_FAILED;
    }
    u32Priority = CamOsStrtoul((char *)argv[2], NULL, 0);
    pstLayerRes = (*g_ppstDispModRefOpsParam)->stDispProcfsOps.GetLayerRes(u32LayerId);
    if (pstLayerRes)
    {
        if (pstLayerRes->s32BindCnt == 0)
        {
            (*g_ppstDispModRefOpsParam)->stDispProcfsOps.SetBindVideoLayer(u32LayerId, u8DevId);
        }
        (*g_ppstDispModRefOpsParam)->stDispProcfsOps.SetVideoLayerPriority(pstLayerRes->pVideoLayerObj, u32Priority);
    }
    handle.OnPrintOut(handle, "Layer: %d, Priority: %d\n", u32LayerId, u32Priority);
    return 0;
}

MI_S32 _MI_DISP_DEBUG_ShowPanelParam(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_DISP_IMPL_DevRes_t *pstDevRes = pUsrData;

    if (pstDevRes->pstPanelInfo)
    {
        (*g_ppstDispModRefOpsParam)->stDispProcfsOps.ShowPanelInfo(pstDevRes->pstPanelInfo);
    }
    return 0;
}

MI_S32 _MI_DISP_DEBUG_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    DBG_INFO(804, "Dumpframe: echo dumpframe [layerid] [portid] [path] > /proc/mi_modules/mi_disp/mi_disp%d\n", u8DevId);
    DBG_INFO(805, "StopGetBuff: echo stopgetbuff [layerid] [portid] [ON/OFF] > /proc/mi_modules/mi_disp/mi_disp%d\n", u8DevId);
    DBG_INFO(807, "SetBgcolor: echo bgcolor [devid] [value] > /proc/mi_modules/mi_disp/mi_disp%d\n", u8DevId);
    DBG_INFO(808, "SetCsc: echo csc [devid] [CscMatrix] [Contrast] [Hue] [Luma] [Saturation] [Sharpness] [Gain] > /proc/mi_modules/mi_disp/mi_disp%d\n", u8DevId);
    DBG_INFO(812, "setcolortemp: echo colortemp [devid] [BlueOffset] [GreenOffset] [RedOffset] [BlueColor] [GreenColor] [RedColor] > /proc/mi_modules/mi_disp/mi_disp%d\n", u8DevId);
    DBG_INFO(816, "setrotatemode: echo rotate [layerid] [0/1/2] > /proc/mi_modules/mi_disp/mi_disp%d\n", u8DevId);
    DBG_INFO(817, "setcrop: echo crop [layerid] [portid] [x] [y] [width] [height] > /proc/mi_modules/mi_disp/mi_disp%d\n", u8DevId);
    DBG_INFO(819, "hideport: echo hide [layerid] [portid] > /proc/mi_modules/mi_disp/mi_disp%d\n", u8DevId);
    DBG_INFO(820, "showport: echo show [layerid] [portid] > /proc/mi_modules/mi_disp/mi_disp%d\n", u8DevId);
    DBG_INFO(821, "pauseport: echo pause [layerid] [portid] > /proc/mi_modules/mi_disp/mi_disp%d\n", u8DevId);
    DBG_INFO(822, "resumeport: echo resume [layerid] [portid] > /proc/mi_modules/mi_disp/mi_disp%d\n", u8DevId);
    DBG_INFO(823, "stepport: echo step [layerid] [portid] > /proc/mi_modules/mi_disp/mi_disp%d\n", u8DevId);
    DBG_INFO(824, "clearport: echo clear [layerid] [portid] > /proc/mi_modules/mi_disp/mi_disp%d\n", u8DevId);
    DBG_INFO(825, "SetDecompressMode: echo setdecompress [layerid] [portid] [mode] > /proc/mi_modules/mi_disp/mi_disp%d\n", u8DevId);
    return 0;
}

static MI_S32 _MI_DISP_Debug_OnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    int i;

    for (i = 0; i < 19; i++)
    {
        if (g_astDispDbgFsCmds[i].fpExecCmd
            && !CamOsStrncmp((char *)argv[0], g_astDispDbgFsCmds[i].pu8Cmd, CamOsStrlen(g_astDispDbgFsCmds[i].pu8Cmd + 1)))
        {
            g_astDispDbgFsCmds[i].fpExecCmd(handle, u8DevId, argc, argv, pUsrData);
            return 0;
        }
    }
    DBG_ERR(868, "no parsed cmd[%s]\n", argv[0]);
    _MI_DISP_DEBUG_OnHelp(handle, u8DevId, pUsrData);
    return 0;
}

static __always_inline char *_MI_DISP_DEBUG_GetIntfName(MI_U8 u8IntfType)
{
    switch (u8IntfType)
    {
        case 0:
            return "CVBS";
        case 2:
            return "VGA";
        case 3:
            return "BT656";
        case 0xf:
            return "BT601";
        case 4:
            return "BT1120";
        case 0x10:
            return "BT1120_DDR";
        case 0xd:
            return "MCU";
        case 0xe:
            return "MCU_NOFLM";
        case 5:
            return "HDMI";
        case 6:
            return "LCD";
        case 9:
            return "TTL";
        case 10:
            return "MIPI_DSI";
        case 0x14:
            return "MIPI_DSI1";
        case 0xb:
            return "TTL_SPI";
        case 0xc:
            return "SRGB";
        case 0x11:
            return "LVDS";
        case 0x12:
            return "LVDS1";
        case 0x13:
            return "DUAL_LVDS";
        default:
            return "UNKNOWN";
    }
}

static __always_inline char *_MI_DISP_DEBUG_GetTimingName(MI_DISP_OutputTiming_e eIntfSync)
{
    switch (eIntfSync)
    {
        case E_MI_DISP_OUTPUT_PAL:
            return "PAL";
        case E_MI_DISP_OUTPUT_NTSC:
            return "NTSC";
        case E_MI_DISP_OUTPUT_480i60:
            return "480I60";
        case E_MI_DISP_OUTPUT_576i50:
            return "576I50";
        case E_MI_DISP_OUTPUT_480P60:
            return "480P60";
        case E_MI_DISP_OUTPUT_576P50:
            return "576P50";
        case E_MI_DISP_OUTPUT_720P50:
            return "720P50";
        case E_MI_DISP_OUTPUT_720I50:
            return "720I50";
        case E_MI_DISP_OUTPUT_720P60:
            return "720P60";
        case E_MI_DISP_OUTPUT_720I60:
            return "720I60";
        case E_MI_DISP_OUTPUT_1080P24:
            return "1080P24";
        case E_MI_DISP_OUTPUT_1080P25:
            return "1080P25";
        case E_MI_DISP_OUTPUT_1080P30:
            return "1080P30";
        case E_MI_DISP_OUTPUT_1080I25:
            return "1080I25";
        case E_MI_DISP_OUTPUT_1080I30:
            return "1080I30";
        case E_MI_DISP_OUTPUT_1080I50:
            return "1080I50";
        case E_MI_DISP_OUTPUT_1080I60:
            return "1080I60";
        case E_MI_DISP_OUTPUT_1080P50:
            return "1080P50";
        case E_MI_DISP_OUTPUT_1080P60:
            return "1080P60";
        case E_MI_DISP_OUTPUT_640x480_60:
            return "640x480P60";
        case E_MI_DISP_OUTPUT_800x600_60:
            return "800x600P60";
        case E_MI_DISP_OUTPUT_1024x768_60:
            return "1024x768P60";
        case E_MI_DISP_OUTPUT_1280x1024_60:
            return "1280x1024P60";
        case E_MI_DISP_OUTPUT_1366x768_60:
            return "1366x768P60";
        case E_MI_DISP_OUTPUT_1440x900_60:
            return "1440x900P60";
        case E_MI_DISP_OUTPUT_1280x800_60:
            return "1280x800P60";
        case E_MI_DISP_OUTPUT_1680x1050_60:
            return "1680x1050P60";
        case E_MI_DISP_OUTPUT_1920x2160_30:
            return "1920x2160P30";
        case E_MI_DISP_OUTPUT_1600x1200_60:
            return "1600x1200P60";
        case E_MI_DISP_OUTPUT_1920x1200_60:
            return "1920x1200P60";
        case E_MI_DISP_OUTPUT_2560x1440_30:
            return "2560x1440P30";
        case E_MI_DISP_OUTPUT_2560x1600_60:
            return "2560x1600P60";
        case E_MI_DISP_OUTPUT_3840x2160_30:
            return "3840x2160P30";
        case E_MI_DISP_OUTPUT_3840x2160_60:
            return "3840x2160P60";
        case E_MI_DISP_OUTPUT_1920x1080_5994:
            return "1920x1080P59.94";
        case E_MI_DISP_OUTPUT_1920x1080_2997:
            return "1920x1080P29.97";
        case E_MI_DISP_OUTPUT_1280x720_5994:
            return "1280x720P59.94";
        case E_MI_DISP_OUTPUT_1280x720_2997:
            return "1280x720P29.97";
        case E_MI_DISP_OUTPUT_720P24:
            return "720P24";
        case E_MI_DISP_OUTPUT_720P25:
            return "720P25";
        case E_MI_DISP_OUTPUT_720I25:
            return "720I25";
        case E_MI_DISP_OUTPUT_720P30:
            return "720P30";
        case E_MI_DISP_OUTPUT_720I30:
            return "720I30";
        case E_MI_DISP_OUTPUT_1920x1080_2398:
            return "1920x1080@23.98";
        case E_MI_DISP_OUTPUT_2560x1440_50:
            return "2560x1440@50";
        case E_MI_DISP_OUTPUT_2560x1440_60:
            return "2560x1440@60";
        case E_MI_DISP_OUTPUt_3840x2160_24:
            return "3840x2160@24";
        case E_MI_DISP_OUTPUT_3840x2160_25:
            return "3840x2160@25";
        case E_MI_DISP_OUTPUT_3840x2160_2997:
            return "3840x2160@29.97";
        case E_MI_DISP_OUTPUT_848x480_60:
            return "848x480@60";
        case E_MI_DISP_OUTPUT_1280x768_60:
            return "1280x768@60";
        case E_MI_DISP_OUTPUT_1280x960_60:
            return "1280x960@60";
        case E_MI_DISP_OUTPUT_1360x768_60:
            return "1360x768@60";
        case E_MI_DISP_OUTPUT_1400x1050_60:
            return "1400x1050@60";
        case E_MI_DISP_OUTPUT_1600x900_60:
            return "1600x900@60";
        case E_MI_DISP_OUTPUT_1920x1440_60:
            return "1920x1440@60";
        case E_MI_DISP_OUTPUT_USER:
            return "user";
        default:
            return "UNKNOWN";
    }
}

static MI_S32 _MI_DISP_DEBUG_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_DISP_IMPL_DevRes_t *pstDevRes;
    MI_U32                 u32Ips, u32IpsFrac;
    MI_U32                 i;

    MI_BUG_ON(883, !*g_ppstDispModRefOpsParam);
    pstDevRes = (*g_ppstDispModRefOpsParam)->stDispProcfsOps.GetDevRes(u8DevId);
    if (!pstDevRes)
    {
        return MI_ERR_DISP_FAILED;
    }
    handle.OnPrintOut(handle, "----------------------------------------disp dev%d info----------------------------------------\n", u8DevId);
    handle.OnPrintOut(handle, "%10s%15s%15s%17s%7s%15s%10s\n", "EnableCnt", "IrqNum", "IrqCnt", "IrqCnt/Ms", "Ips", "MaxIv/MinIv", "BgColor");
    handle.OnPrintOut(handle, "%10d", pstDevRes->s32EnableCnt);
    handle.OnPrintOut(handle, "%15d", pstDevRes->stDevIrqInfo.u32IrqNum);
    handle.OnPrintOut(handle, "%15lld", pstDevRes->stDevIrqInfo.u64IrqCnt);
    handle.OnPrintOut(handle, "%10lld/%lld", pstDevRes->stPerfStatInfo.u64CntDiff, CamOsJiffiesToMs(pstDevRes->stPerfStatInfo.u64CntJiffiesDiff));
    u32Ips     = pstDevRes->stPerfStatInfo.u64CntDiff * 1000 / _MI_DISP_DEBUG_GetStatMs(&pstDevRes->stPerfStatInfo);
    u32IpsFrac = pstDevRes->stPerfStatInfo.u64CntDiff * 100000 / _MI_DISP_DEBUG_GetStatMs(&pstDevRes->stPerfStatInfo);
    handle.OnPrintOut(handle, "%8d.%02d", u32Ips, u32IpsFrac % 100);
    handle.OnPrintOut(handle, "%7d/%7d", pstDevRes->stPerfStatInfo.au32MaxIntervalUs[0], pstDevRes->stPerfStatInfo.au32MinIntervalUs[0]);
    handle.OnPrintOut(handle, "%10x", pstDevRes->stPubAttr.u32BgColor);
    handle.OnPrintOut(handle, "\n");
    for (i = 0; i < 21; i++)
    {
        if (!(pstDevRes->u32Interface & (1 << i)))
        {
            continue;
        }
        handle.OnPrintOut(handle, "%10s%20s%12s%12s%12s%12s%12s%12s%12s\n", "Interface", "DevTiming", "CscMatrix", "Luma", "Contrast", "Hue",
                          "Saturation", "Sharpness", "Gain");
        handle.OnPrintOut(handle, "%10s", _MI_DISP_DEBUG_GetIntfName(i));
        handle.OnPrintOut(handle, "%20s", _MI_DISP_DEBUG_GetTimingName(pstDevRes->stPubAttr.eIntfSync));
        handle.OnPrintOut(handle, "%12d", pstDevRes->astCscParam[i].eCscMatrix);
        handle.OnPrintOut(handle, "%12d", pstDevRes->astCscParam[i].u32Luma);
        handle.OnPrintOut(handle, "%12d", pstDevRes->astCscParam[i].u32Contrast);
        handle.OnPrintOut(handle, "%12d", pstDevRes->astCscParam[i].u32Hue);
        handle.OnPrintOut(handle, "%12d", pstDevRes->astCscParam[i].u32Saturation);
        handle.OnPrintOut(handle, "%12d", pstDevRes->au32Sharpness[i]);
        handle.OnPrintOut(handle, "%12d\n", pstDevRes->au32Gain[i]);
    }
    return 0;
}

static MI_S32 _MI_DISP_DEBUG_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    return 0;
}

static __always_inline char *_MI_DISP_DEBUG_RotateToStr(MI_DISP_RotateMode_e eType)
{
    switch (eType)
    {
        case E_MI_DISP_ROTATE_NONE:
            return "0";
        case E_MI_DISP_ROTATE_90:
            return "90";
        case E_MI_DISP_ROTATE_180:
            return "180";
        case E_MI_DISP_ROTATE_270:
            return "270";
        default:
            return "UNKNOWN";
    }
}

static __always_inline char *_MI_DISP_DEBUG_PortStatusToStr(MI_DISP_InputPortStatus_e eType)
{
    switch (eType)
    {
        case E_MI_LAYER_INPUTPORT_STATUS_INVALID:
            return "invalid";
        case E_MI_LAYER_INPUTPORT_STATUS_PAUSE:
            return "pause";
        case E_MI_LAYER_INPUTPORT_STATUS_RESUME:
            return "resume";
        case E_MI_LAYER_INPUTPORT_STATUS_STEP:
            return "step";
        case E_MI_LAYER_INPUTPORT_STATUS_REFRESH:
            return "refresh";
        case E_MI_LAYER_INPUTPORT_STATUS_SHOW:
            return "show";
        case E_MI_LAYER_INPUTPORT_STATUS_HIDE:
            return "hide";
        default:
            return "UNKNOWN";
    }
}

static __always_inline char *_MI_DISP_DEBUG_CompressToStr(MI_SYS_CompressMode_e eType)
{
    switch (eType)
    {
        case E_MI_SYS_COMPRESS_MODE_NONE:
            return "none";
        case E_MI_SYS_COMPRESS_MODE_TO_6BIT:
            return "to6bit";
        default:
            return "UNKNOWN";
    }
}

static __always_inline char *_MI_DISP_DEBUG_PixelToStr(MI_SYS_PixelFormat_e eType)
{
    switch (eType)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
            return "yuv422yuyv";
        case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
            return "yuv422yvyu";
        case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
            return "yuv422uyvy";
        case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
            return "yuv422vyuy";
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
            return "argb8888";
        case E_MI_SYS_PIXEL_FRAME_ABGR8888:
            return "abgr8888";
        case E_MI_SYS_PIXEL_FRAME_BGRA8888:
            return "bgra8888";
        case E_MI_SYS_PIXEL_FRAME_RGB565:
            return "rgb565";
        case E_MI_SYS_PIXEL_FRAME_ARGB1555:
            return "argb1555";
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
            return "yuv422sp";
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            return "yuv420sp";
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420_NV21:
            return "yuv420nv21";
        case E_MI_SYS_PIXEL_FRAME_YUV422_PLANAR:
            return "yuv422p";
        case E_MI_SYS_PIXEL_FRAME_YUV420_PLANAR:
            return "yuv420p";
        default:
            return "UNKNOWN";
    }
}

static __always_inline char *_MI_DISP_DEBUG_SyncModeToStr(MI_DISP_SyncMode_e eType)
{
    switch (eType)
    {
        case E_MI_DISP_SYNC_MODE_INVALID:
            return "Invalid";
        case E_MI_DISP_SYNC_MODE_CHECK_PTS:
            return "CheckPts";
        case E_MI_DISP_SYNC_MODE_FREE_RUN:
            return "FreeRun";
        default:
            return "UNKNOWN";
    }
}

static MI_S32 _MI_DISP_DEBUG_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_DISP_IMPL_DevRes_t *     pstDevRes;
    MI_DISP_IMPL_LayerRes_t *   pstLayerRes, *pstNextLayer;
    MI_DISP_IMPL_InputChnRes_t *pstChnRes, *pstNextChn;
    MI_U32                      u32Fps, u32FpsFrac;

    MI_BUG_ON(944, !*g_ppstDispModRefOpsParam);
    pstDevRes = (*g_ppstDispModRefOpsParam)->stDispProcfsOps.GetDevRes(u8DevId);
    if (!pstDevRes)
    {
        return MI_ERR_DISP_FAILED;
    }
    if (CAM_OS_LIST_EMPTY(&pstDevRes->stBindedLayer))
    {
        return MI_SUCCESS;
    }
    CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstLayerRes, pstNextLayer, &pstDevRes->stBindedLayer, stLayerNode)
    {
        handle.OnPrintOut(handle, "----------------------------------------disp layer Info----------------------------------------\n");
        handle.OnPrintOut(handle, "%10s%15s%15s%15s\n", "LayerId", "BindedDevID", "LayerWidth", "LayerHeight");
        if (pstLayerRes->s32EnableCnt)
        {
            handle.OnPrintOut(handle, "%10d", (MI_U8)pstLayerRes->u32LayerId);
            handle.OnPrintOut(handle, "%15d", pstLayerRes->u32BindDispId);
            handle.OnPrintOut(handle, "%15d", pstLayerRes->stVideoLayerAttr.stVidLayerSize.u16Width);
            handle.OnPrintOut(handle, "%15d\n", pstLayerRes->stVideoLayerAttr.stVidLayerSize.u16Height);
        }
        handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s\n", "LayerId", "LayDispWidth", "LayDispHeight", "Toleration", "rotatemode");
        if (pstLayerRes->s32EnableCnt)
        {
            handle.OnPrintOut(handle, "%10d", (MI_U8)pstLayerRes->u32LayerId);
            handle.OnPrintOut(handle, "%15d", pstLayerRes->stVideoLayerAttr.stVidLayerDispWin.u16Width);
            handle.OnPrintOut(handle, "%15d", pstLayerRes->stVideoLayerAttr.stVidLayerDispWin.u16Height);
            handle.OnPrintOut(handle, "%15d", pstLayerRes->u32Toleration);
            handle.OnPrintOut(handle, "%15s\n", _MI_DISP_DEBUG_RotateToStr(pstLayerRes->stRotateConfig.eRotateMode));
        }
        handle.OnPrintOut(handle, "%10s%10s%15s%10s%10s%10s%10s%10s%10s%10s%10s%10s%10s%10s\n", "PortId", "enable", "CurStatus", "src_w",
                          "src_h", "crop_x", "crop_y", "crop_w", "crop_h", "show_x", "show_y", "show_w", "show_h", "Decom");
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstChnRes, pstNextChn, &pstLayerRes->stLayerChnRefer, stLayerChnRefer)
        {
            if (!(pstChnRes->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_ENABLE))
            {
                continue;
            }
            handle.OnPrintOut(handle, "%10d", pstChnRes->u8PortId);
            handle.OnPrintOut(handle, "%10d", (pstChnRes->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_ENABLE) ? 1 : 0);
            handle.OnPrintOut(handle, "%15s", _MI_DISP_DEBUG_PortStatusToStr(pstChnRes->eStatus));
            handle.OnPrintOut(handle, "%10d", pstChnRes->stInputPortAttr.u16SrcWidth);
            handle.OnPrintOut(handle, "%10d", pstChnRes->stInputPortAttr.u16SrcHeight);
            handle.OnPrintOut(handle, "%10d", pstChnRes->stCropWin.u16X);
            handle.OnPrintOut(handle, "%10d", pstChnRes->stCropWin.u16Y);
            handle.OnPrintOut(handle, "%10d", pstChnRes->stCropWin.u16Width);
            handle.OnPrintOut(handle, "%10d", pstChnRes->stCropWin.u16Height);
            handle.OnPrintOut(handle, "%10d", pstChnRes->stInputPortAttr.stDispWin.u16X);
            handle.OnPrintOut(handle, "%10d", pstChnRes->stInputPortAttr.stDispWin.u16Y);
            handle.OnPrintOut(handle, "%10d", pstChnRes->stInputPortAttr.stDispWin.u16Width);
            handle.OnPrintOut(handle, "%10d", pstChnRes->stInputPortAttr.stDispWin.u16Height);
            handle.OnPrintOut(handle, "%10s\n", _MI_DISP_DEBUG_CompressToStr(pstChnRes->stInputPortAttr.eDecompressMode));
        }
        handle.OnPrintOut(handle, "%10s%15s%15s%15s%15s%15s%15s%15s%15s%15s\n", "PortId", "RecvBufCnt", "RecvBuf_W", "RecvBuf_H", "Content_W",
                          "Content_H", "RecvBufStride", "PixFmt", "syncmode", "RecvBufCom");
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstChnRes, pstNextChn, &pstLayerRes->stLayerChnRefer, stLayerChnRefer)
        {
            if (!(pstChnRes->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_ENABLE))
            {
                continue;
            }
            handle.OnPrintOut(handle, "%10d", pstChnRes->u8PortId);
            handle.OnPrintOut(handle, "%15d", pstChnRes->stDispCheckBuffInfo.u32InportRecvBufCnt);
            handle.OnPrintOut(handle, "%15d", pstChnRes->stDispCheckBuffInfo.u32RecvBufWidth);
            handle.OnPrintOut(handle, "%15d", pstChnRes->stDispCheckBuffInfo.u32RecvBufHeight);
            handle.OnPrintOut(handle, "%15d", pstChnRes->stDispCheckBuffInfo.u32ContentWidth);
            handle.OnPrintOut(handle, "%15d", pstChnRes->stDispCheckBuffInfo.u32ContentHeight);
            handle.OnPrintOut(handle, "%15d", pstChnRes->stDispCheckBuffInfo.u32RecvBufStride);
            handle.OnPrintOut(handle, "%15s", _MI_DISP_DEBUG_PixelToStr(pstChnRes->stDispCheckBuffInfo.ePixFormat));
            handle.OnPrintOut(handle, "%15s", _MI_DISP_DEBUG_SyncModeToStr(pstChnRes->eSyncMode));
            handle.OnPrintOut(handle, "%15s\n", _MI_DISP_DEBUG_CompressToStr(pstChnRes->stDispCheckBuffInfo.eCompressMode));
        }
        handle.OnPrintOut(handle, "%10s%20s%20s%15s%17s%7s%15s", "PortId", "OnScreenTask", "FiredTask", "bClearAllTask", "FinishCnt/Ms", "fps",
                          "MaxIv/MinIv");
        handle.OnPrintOut(handle, "\n");
        CAM_OS_LIST_FOR_EACH_ENTRY_SAFE(pstChnRes, pstNextChn, &pstLayerRes->stLayerChnRefer, stLayerChnRefer)
        {
            if (!(pstChnRes->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_ENABLE))
            {
                continue;
            }
            handle.OnPrintOut(handle, "%10d", pstChnRes->u8PortId);
            handle.OnPrintOut(handle, "%20px", pstChnRes->pstOnScreenTask);
            handle.OnPrintOut(handle, "%20px", pstChnRes->pstFiredTask);
            handle.OnPrintOut(handle, "%15d", (pstChnRes->eChnStatus & E_MI_DISP_IMPL_CHNSTATUS_STOP) ? 1 : 0);
            handle.OnPrintOut(handle, "%10lld/%lld", pstChnRes->stPerfStatInfo.u64CntDiff, CamOsJiffiesToMs(pstChnRes->stPerfStatInfo.u64CntJiffiesDiff));
            u32Fps     = pstChnRes->stPerfStatInfo.u64CntDiff * 1000 / _MI_DISP_DEBUG_GetStatMs(&pstChnRes->stPerfStatInfo);
            u32FpsFrac = pstChnRes->stPerfStatInfo.u64CntDiff * 100000 / _MI_DISP_DEBUG_GetStatMs(&pstChnRes->stPerfStatInfo);
            handle.OnPrintOut(handle, "%8d.%02d", u32Fps, u32FpsFrac % 100);
            handle.OnPrintOut(handle, "%7d/%7d", pstChnRes->stPerfStatInfo.au32MaxIntervalUs[0], pstChnRes->stPerfStatInfo.au32MinIntervalUs[0]);
            handle.OnPrintOut(handle, "\n");
        }
    }
    return MI_SUCCESS;
}

static MI_S32 _MI_DISP_DEBUG_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    return MI_SUCCESS;
}

void MI_DEBUG_Disp_Init(void)
{
    mi_sys_ModuleDevProcfsOps_t *pstProcfsOps;

    pstProcfsOps = CamOsMemAlloc(sizeof(mi_sys_ModuleDevProcfsOps_t));
    if (!pstProcfsOps)
    {
        DBG_ERR(1073, "fail to alloc mem\n");
        return;
    }
    CamOsMemset(pstProcfsOps, 0, sizeof(mi_sys_ModuleDevProcfsOps_t));
    pstProcfsOps->OnDumpDevAttr       = _MI_DISP_DEBUG_OnDumpDevAttr;
    pstProcfsOps->OnDumpChannelAttr   = _MI_DISP_DEBUG_OnDumpChannelAttr;
    pstProcfsOps->OnDumpInputPortAttr = _MI_DISP_DEBUG_OnDumpInputPortAttr;
    pstProcfsOps->OnDumpOutPortAttr   = _MI_DISP_DEBUG_OnDumpOutPortAttr;
    pstProcfsOps->OnExecCmd           = _MI_DISP_Debug_OnExecCmd;
    pstProcfsOps->OnDbgHalInit        = HAL_DISP_DEBUG_Init;
    pstProcfsOps->OnDbgHalDeInit      = HAL_DISP_DEBUG_DeInit;
    if (MI_SYS_Proc_Debug_Register(E_MI_MODULE_ID_DISP, pstProcfsOps, (void ***)&g_ppstDispModRefOpsParam))
    {
        CamOsMemRelease(pstProcfsOps);
        DBG_ERR(1100, "disp debug ops register fail\n");
        return;
    }
    if (!g_ppstDispModRefOpsParam)
    {
        CamOsMemRelease(pstProcfsOps);
        DBG_ERR(1106, "Set Disp ModRefOpsParam fail\n");
        return;
    }
    CamOsMemRelease(pstProcfsOps);
    CamOsPrintf("mi disp debug init success\n");
}

void MI_DEBUG_Disp_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_DISP);
    CamOsPrintf("mi disp debug deinit success\n");
}
