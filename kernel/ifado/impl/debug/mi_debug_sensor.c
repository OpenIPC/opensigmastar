#include <linux/kernel.h>
#include "cam_fs_wrapper.h"
#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_debug.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "../common/hal_common/mhal_common.h"
#include "../sys/hal_common/mhal_cmdq.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_sensor_datatype.h"
#include "../sensor/mi/inc/mi_syscfg_sensor_datatype.h"
#include "../../interface/include/sensor/drv_ss_cus_sensor.h"
#include "../sensor/hal/pub/hal_sensor_if_pub.h"
#include "../sensor/hal/chip/ifado/inc/hal_sensor_if.h"
#include "../sensor/drv/inc/sensorif/drv_sensor_if.h"
#include "../../interface/include/sensor/mi_sensor_internal.h"
#include "../sensor/mi/inc/mi_sensor_impl_datatype.h"
#include "hal_debug.h"

static MI_S32 _MI_SENSOR_DEBUG_ProcOnDumpPadAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData);
static MI_S32 _MI_SENSOR_DEBUG_ProcOnDumpPlaneAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData);
static MI_S32 _MI_SENSOR_DEBUG_ProcOnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_SENSOR_DEBUG_ProcSetIr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_SENSOR_DEBUG_ProcSetMirrorFlip(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 _MI_SENSOR_DEBUG_ProcSetFps(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
static MI_S32 MI_SNR_DEBUG_ProcOnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
void MI_DEBUG_Sensor_Init(void);
void MI_DEBUG_Sensor_DeInit(void);

MI_SENSOR_IMPL_ModDbgParams_t **g_pstSnrModDbgParam;

MI_SYS_DRV_HANDLE g_miSensorDeBugHandle;

static mi_sys_ModuleDevProcDbgFsCmd_t g_astSnrDbgFsCmds[] = {
    {"setmirrorflip", _MI_SENSOR_DEBUG_ProcSetMirrorFlip},
    {"setfps", _MI_SENSOR_DEBUG_ProcSetFps},
};

static MI_S32 _MI_SENSOR_DEBUG_ProcSetFps(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    char *pcVal;
    MI_S32 stS32;
    void *pVal;
    char *pcVal2;

    pVal = handle.file;
    u32Val = CamOsStrtoul((char *)argv[1], (char **)0, 10);
    pcVal = (char *)CamOsStrtoul((char *)argv[2], (char **)0, 10);
    if (u32Val < 3)
    {
        if ((*(*g_pstSnrModDbgParam)->pstSensorPadInfo)[u32Val].bEnable == 0)
        {
            handle.OnPrintOut(handle, "eSnrPadId %d, not enable\n", u32Val);
            stS32 = -0x5fe4dfff;
        }
        else
        {
            if ((*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_SetFps == (void *)0)
            {
                DBG_ERR(368, "GET_SNR_CallBack()->OnSENSOR_IMPL_SetFps has not been registered\n");
                stS32 = 0x1f;
            }
            else
            {
                pcVal2 = (char *)(*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_SetFps(u32Val, (MI_U32)pcVal);
                stS32 = 0;
                if (pcVal2 != (char *)0)
                {
                    handle.OnPrintOut(handle, "eSnrPadId %d, setfps %d fail\n", u32Val, pcVal);
                    stS32 = -0x5fe4dfe1;
                }
            }
        }
    }
    else
    {
        handle.OnPrintOut(handle, "not support Padid %d\n", u32Val);
        stS32 = -0x5fe4dff8;
    }
    return stS32;
}

static MI_S32 _MI_SENSOR_DEBUG_ProcSetMirrorFlip(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    u32 u32Val2;
    char *pcVal;
    MI_S32 stS32;

    MI_SENSOR_IMPL_PadInfo_t(*paMVar6)[3];
    u32 uVar9;
    MI_BOOL local_22;
    MI_BOOL local_21[5];
    local_22 = 0;
    local_21[0] = 0;
    u32Val = CamOsStrtoul((char *)argv[1], (char **)0, 10);
    u32Val2 = CamOsStrtoul((char *)argv[2], (char **)0, 10);
    pcVal = (char *)CamOsStrtoul((char *)argv[3], (char **)0, 10);
    if (u32Val < 3)
    {
        paMVar6 = (*g_pstSnrModDbgParam)->pstSensorPadInfo;
        if ((*paMVar6)[u32Val].bEnable == 0)
        {
            handle.OnPrintOut(handle, "eSnrPadId %d, not enable\n", u32Val);
            stS32 = -0x5fe4dfff;
        }
        else
        {
            if ((*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_SetOrien == (void *)0)
            {
                DBG_ERR(315, "GET_SNR_CallBack()->OnSENSOR_IMPL_SetOrien has not been registered\n");
            }
            else
            {
                stS32 = (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_SetOrien(u32Val, (MI_BOOL)u32Val2, (MI_BOOL)pcVal);
                if (stS32 != 0)
                {
                    DBG_ERR(321, "Dev %d, Set Mirror %d, Flip %d, Fail\n", u32Val, u32Val2, (MI_U32)pcVal);
                }
                if ((*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_GetOrien != (void *)0)
                {
                    stS32 = (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_GetOrien(u32Val, &local_22, local_21);
                    if (stS32 != 0)
                    {
                        DBG_ERR(331, "Dev %d. getMirror Fail \n", u32Val);
                    }
                    (*paMVar6)[u32Val].bMirror = local_22;
                    (*paMVar6)[u32Val].bFlip = local_21[0];
                    return 0;
                }
                DBG_ERR(325, "GET_SNR_CallBack()->OnSENSOR_IMPL_GetOrien has not been registered\n");
            }
            stS32 = 0x1f;
        }
    }
    else
    {
        handle.OnPrintOut(handle, "not support Padid %d\n", u32Val);
        stS32 = -0x5fe4dff8;
    }
    return stS32;
}

static MI_S32 _MI_SENSOR_DEBUG_ProcOnDumpPlaneAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    void *pVal;
    char *pcVal;
    MI_SNR_PADID stSNRPADID;
    MI_U32 stU32;
    MI_SNR_PlaneInfo_t stSNRPlaneInfo;

    pVal = handle.file;
    MI_BUG_ON(223, !handle.OnPrintOut);
    stSNRPADID = 0;
    handle.OnPrintOut(handle, "\r\n-------------------------- start dump plane info --------------------------------\n");
    handle.OnPrintOut(handle, "%7s%9s%20s%9s%10s%9s%7s%7s%7s%7s\n", "Padid", "Planeid", "SnrName", "BayerId", "ePixPrec", "eHdrSrc", "CropX", "CropY", "CropW", "CropH");
    do
    {
        if ((*(*g_pstSnrModDbgParam)->pstSensorPadInfo)[stSNRPADID].bEnable == 0x01)
        {
            stU32 = 0;
            do
            {
                CamOsMemset(&stSNRPlaneInfo, 0, 0x48);
                if ((*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_GetPlaneInfo == (void *)0)
                {
                    DBG_ERR(244, "GET_SNR_CallBack()->OnSENSOR_IMPL_GetPlaneInfo has not been registered\n");
                    return 0x1f;
                }
                (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_GetPlaneInfo(stSNRPADID, stU32, &stSNRPlaneInfo);
                handle.OnPrintOut(handle, "%7d", stSNRPADID);
                handle.OnPrintOut(handle, "%9d", stSNRPlaneInfo.u32PlaneID);
                handle.OnPrintOut(handle, "%20s", stSNRPlaneInfo.s8SensorName);
                if (stSNRPlaneInfo.eBayerId == E_MI_SYS_PIXEL_BAYERID_RG)
                {
                    pcVal = "RG";
                }
                else if (stSNRPlaneInfo.eBayerId == E_MI_SYS_PIXEL_BAYERID_GR)
                {
                    pcVal = "GR";
                }
                else if (stSNRPlaneInfo.eBayerId == E_MI_SYS_PIXEL_BAYERID_BG)
                {
                    pcVal = "BG";
                }
                else if (stSNRPlaneInfo.eBayerId == E_MI_SYS_PIXEL_BAYERID_GB)
                {
                    pcVal = "GB";
                }
                else if (stSNRPlaneInfo.eBayerId == E_MI_SYS_PIXEL_RGBIR_R0)
                {
                    pcVal = "R0";
                }
                else if (stSNRPlaneInfo.eBayerId == E_MI_SYS_PIXEL_RGBIR_G0)
                {
                    pcVal = "G0";
                }
                else if (stSNRPlaneInfo.eBayerId == E_MI_SYS_PIXEL_RGBIR_B0)
                {
                    pcVal = "B0";
                }
                else if (stSNRPlaneInfo.eBayerId == E_MI_SYS_PIXEL_RGBIR_G1)
                {
                    pcVal = "G1";
                }
                else if (stSNRPlaneInfo.eBayerId == E_MI_SYS_PIXEL_RGBIR_G2)
                {
                    pcVal = "G2";
                }
                else if (stSNRPlaneInfo.eBayerId == E_MI_SYS_PIXEL_RGBIR_I0)
                {
                    pcVal = "I0";
                }
                else if (stSNRPlaneInfo.eBayerId == E_MI_SYS_PIXEL_RGBIR_G3)
                {
                    pcVal = "G3";
                }
                else if (stSNRPlaneInfo.eBayerId == E_MI_SYS_PIXEL_RGBIR_I1)
                {
                    pcVal = "I1";
                }
                else
                {
                    pcVal = "MAX";
                    if (stSNRPlaneInfo.eBayerId != E_MI_SYS_PIXEL_BAYERID_MAX)
                    {
                        pcVal = "ERROR";
                    }
                }
                handle.OnPrintOut(handle, "%9s", pcVal);
                if (stSNRPlaneInfo.ePixPrecision == E_MI_SYS_DATA_PRECISION_8BPP)
                {
                    pcVal = "8BPP";
                }
                else if (stSNRPlaneInfo.ePixPrecision == E_MI_SYS_DATA_PRECISION_10BPP)
                {
                    pcVal = "10BPP";
                }
                else if (stSNRPlaneInfo.ePixPrecision == E_MI_SYS_DATA_PRECISION_12BPP)
                {
                    pcVal = "12BPP";
                }
                else if (stSNRPlaneInfo.ePixPrecision == E_MI_SYS_DATA_PRECISION_14BPP)
                {
                    pcVal = "14BPP";
                }
                else if (stSNRPlaneInfo.ePixPrecision == E_MI_SYS_DATA_PRECISION_16BPP)
                {
                    pcVal = "16BPP";
                }
                else
                {
                    pcVal = "MAX";
                    if (stSNRPlaneInfo.ePixPrecision != E_MI_SYS_DATA_PRECISION_MAX)
                    {
                        pcVal = "ERROR";
                    }
                }
                stU32++;
                handle.OnPrintOut(handle, "%10s", pcVal);
                handle.OnPrintOut(handle, "%9d", stSNRPlaneInfo.eHdrSrc);
                handle.OnPrintOut(handle, "%7d", (u32)stSNRPlaneInfo.stCapRect.u16X);
                handle.OnPrintOut(handle, "%7d", (u32)stSNRPlaneInfo.stCapRect.u16Y);
                handle.OnPrintOut(handle, "%7d", (u32)stSNRPlaneInfo.stCapRect.u16Width);
                handle.OnPrintOut(handle, "%7d\n", (u32)stSNRPlaneInfo.stCapRect.u16Height);
            } while (stU32 != 3);
        }
        stSNRPADID++;
    } while (stSNRPADID != 3);
    return 0;
}

static MI_S32 _MI_SENSOR_DEBUG_ProcOnDumpPadAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    void *pVal;
    MI_S32 stS32;
    MI_SNR_HDRType_e stSNRHDRTypee;
    MI_SNR_HDRFusionType_e stSNRHDRFusionTypee;
    char *pcVal;
    MI_U32 stU32;
    MI_SNR_PADID stSNRPADID;

    MI_SENSOR_IMPL_PadInfo_t(*paMVar14)[3];
    char *pcVar15;
    char *pcVar16;
    char *pcVar17;
    u32 uVar18;
    char *pcVar19;
    u8 *puVar20;
    u8 *puVar21;
    char *pcVar22;
    char *pcVar23;
    u8 local_d7;
    MI_BOOL local_d6[2];
    MI_U32 local_d4;
    MI_U32 local_d0;
    MI_SNR_PADInfo_t MStack_cc;
    MI_SNR_Res_t local_94;
    MI_SNR_Res_t local_60;
    u8 *local_2c;
    pVal = handle.file;
    local_d4 = 0;
    local_d0 = 0;
    local_d7 = 0;
    local_d6[0] = 0;
    local_d6[1] = 0;
    MI_BUG_ON(59, !handle.OnPrintOut);
    CamOsMemset(&MStack_cc, 0, 0x38);
    CamOsMemset(&local_94, 0, 0x34);
    CamOsMemset(&local_60, 0, 0x34);
    stSNRPADID = 0;
    handle.OnPrintOut(handle, "\r\n-------------------------- start dump Pad info --------------------------------\n");
    do
    {
        paMVar14 = (*g_pstSnrModDbgParam)->pstSensorPadInfo;
        if ((*paMVar14)[stSNRPADID].bEnable == 0x01)
        {
            if ((*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_GetPadInfo == (void *)0)
            {
                DBG_ERR(73, "GET_SNR_CallBack()->OnSENSOR_IMPL_GetPadInfo has not been registered\n");
            }
            else
            {
                (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_GetPadInfo(stSNRPADID, &MStack_cc);
                if ((*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_GetFps == (void *)0)
                {
                    DBG_ERR(80, "GET_SNR_CallBack()->OnSENSOR_IMPL_GetFps has not been registered\n");
                }
                else
                {
                    (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_GetFps(stSNRPADID, &local_d4);
                    if ((*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_QueryResCount == (void *)0)
                    {
                        DBG_ERR(87, "GET_SNR_CallBack()->OnSENSOR_IMPL_QueryResCount has not been registered\n");
                    }
                    else
                    {
                        (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_QueryResCount(stSNRPADID, &local_d0);
                        if ((*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_GetOrien == (void *)0)
                        {
                            DBG_ERR(94, "GET_SNR_CallBack()->OnSENSOR_IMPL_GetOrien has not been registered\n");
                        }
                        else
                        {
                            (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_GetOrien(stSNRPADID, local_d6, local_d6 + 1);
                            handle.OnPrintOut(handle, "%7s%11s%9s%9s%7s%5s%8s%10s%9s%11s%10s\n", "PadId", "PlaneMode", "bEnable", "bmirror", "bflip", "fps", "ResCnt", "intfmode", "hdrmode", "hdrFusion", "planecnt");
                            handle.OnPrintOut(handle, "%7d", stSNRPADID);
                            handle.OnPrintOut(handle, "%11d", (u32)(*paMVar14)[stSNRPADID].bPlaneMode);
                            handle.OnPrintOut(handle, "%9d", (u32)(*paMVar14)[stSNRPADID].bEnable);
                            handle.OnPrintOut(handle, "%9d", (u32)(*paMVar14)[stSNRPADID].bMirror);
                            handle.OnPrintOut(handle, "%7d", (u32)(*paMVar14)[stSNRPADID].bFlip);
                            handle.OnPrintOut(handle, "%5d", (*paMVar14)[stSNRPADID].u32Fps);
                            handle.OnPrintOut(handle, "%8d", (*paMVar14)[stSNRPADID].u32ResCount);
                            if (MStack_cc.eIntfMode == E_MI_SNR_MODE_BT656)
                            {
                                pcVal = "BT656";
                            }
                            else if (MStack_cc.eIntfMode == E_MI_SNR_MODE_DIGITAL_CAMERA)
                            {
                                pcVal = "DIG_CAM";
                            }
                            else if (MStack_cc.eIntfMode == E_MI_SNR_MODE_BT1120_STANDARD)
                            {
                                pcVal = "BT1120_ST";
                            }
                            else if (MStack_cc.eIntfMode == E_MI_SNR_MODE_BT1120_INTERLEAVED)
                            {
                                pcVal = "BT1120_INTE";
                            }
                            else if (MStack_cc.eIntfMode == E_MI_SNR_MODE_MIPI)
                            {
                                pcVal = "MIPI";
                            }
                            else if (MStack_cc.eIntfMode == E_MI_SNR_MODE_LVDS)
                            {
                                pcVal = "LVDS";
                            }
                            else
                            {
                                pcVal = "MAX";
                                if (MStack_cc.eIntfMode != E_MI_SNR_MODE_MAX)
                                {
                                    pcVal = "ERROR";
                                }
                            }
                            handle.OnPrintOut(handle, "%10s", pcVal);
                            stSNRHDRTypee = (*paMVar14)[stSNRPADID].stPadInfo.eHDRMode;
                            if (stSNRHDRTypee == E_MI_SNR_HDR_TYPE_OFF)
                            {
                                pcVal = "OFF";
                            }
                            else if (stSNRHDRTypee == E_MI_SNR_HDR_TYPE_VC)
                            {
                                pcVal = "VC";
                            }
                            else if (stSNRHDRTypee == E_MI_SNR_HDR_TYPE_DOL)
                            {
                                pcVal = "DOL";
                            }
                            else if (stSNRHDRTypee == E_MI_SNR_HDR_TYPE_LI)
                            {
                                pcVal = "LI";
                            }
                            else if (stSNRHDRTypee == E_MI_SNR_HDR_TYPE_COMPVS)
                            {
                                pcVal = "COMP_VS";
                            }
                            else if (stSNRHDRTypee == E_MI_SNR_HDR_TYPE_DCG)
                            {
                                pcVal = "DCG";
                            }
                            else
                            {
                                pcVal = "MAX";
                                if (stSNRHDRTypee != E_MI_SNR_HDR_TYPE_MAX)
                                {
                                    pcVal = "ERROR";
                                }
                            }
                            handle.OnPrintOut(handle, "%9s", pcVal);
                            stSNRHDRFusionTypee = (*paMVar14)[stSNRPADID].stPadInfo.eHDRFusionType;
                            if (stSNRHDRFusionTypee == E_MI_SNR_HDR_FUSION_TYPE_NONE)
                            {
                                pcVal = "NONE";
                            }
                            else if (stSNRHDRFusionTypee == E_MI_SNR_HDR_FUSION_TYPE_2T1)
                            {
                                pcVal = "2T1";
                            }
                            else if (stSNRHDRFusionTypee == E_MI_SNR_HDR_FUSION_TYPE_3T1)
                            {
                                pcVal = "3T1";
                            }
                            else
                            {
                                pcVal = "MAX";
                                if (stSNRHDRFusionTypee != E_MI_SNR_HDR_FUSION_TYPE_MAX)
                                {
                                    pcVal = "ERROR";
                                }
                            }
                            handle.OnPrintOut(handle, "%11s", pcVal);
                            handle.OnPrintOut(handle, "%10d\n", (*paMVar14)[stSNRPADID].stPadInfo.u32PlaneCount);
                            if (MStack_cc.eIntfMode == E_MI_SNR_MODE_MIPI)
                            {
                                handle.OnPrintOut(handle, "%15s%9s%11s%9s%10s\n", "MipiAttr", "DataFmt", "HsyncMode", "LaneNum", "samDelay");
                                handle.OnPrintOut(handle, "%24d", (*paMVar14)[stSNRPADID].stPadInfo.unIntfAttr.stParallelAttr.stSyncAttr.eHsyncPolarity);
                                handle.OnPrintOut(handle, "%11d", (*paMVar14)[stSNRPADID].stPadInfo.unIntfAttr.stParallelAttr.stSyncAttr.ePclkPolarity);
                                handle.OnPrintOut(handle, "%9d", (*paMVar14)[stSNRPADID].stPadInfo.unIntfAttr.stParallelAttr.stSyncAttr.eVsyncPolarity);
                                stU32 = (*paMVar14)[stSNRPADID].stPadInfo.unIntfAttr.stParallelAttr.stSyncAttr.VsyncDelay;
                            next:
                                pcVal = "%10d\n";
                            }
                            else
                            {
                                if (MStack_cc.eIntfMode == E_MI_SNR_MODE_BT656)
                                {
                                    handle.OnPrintOut(handle, "%16s%9s%9s%10s%6s%7s%6s%8s%8s%9s\n", "BT656Attr", "BitSwap", "ClkEdge", "Multinum", "HPol", "PcPol", "VPol", "HDelay", "VDelay", "PcDelay");
                                    handle.OnPrintOut(handle, "%25d", (*paMVar14)[stSNRPADID].stPadInfo.unIntfAttr.stBt656Attr.eBitSwap);
                                    handle.OnPrintOut(handle, "%9d", (*paMVar14)[stSNRPADID].stPadInfo.unIntfAttr.stBt656Attr.eClkEdge);
                                    handle.OnPrintOut(handle, "%10d", (*paMVar14)[stSNRPADID].stPadInfo.unIntfAttr.stParallelAttr.stSyncAttr.eVsyncPolarity);
                                    handle.OnPrintOut(handle, "%6d", (*paMVar14)[stSNRPADID].stPadInfo.unIntfAttr.stParallelAttr.stSyncAttr.ePclkPolarity);
                                    handle.OnPrintOut(handle, "%7d", (*paMVar14)[stSNRPADID].stPadInfo.unIntfAttr.stParallelAttr.stSyncAttr.VsyncDelay);
                                    handle.OnPrintOut(handle, "%6d", (*paMVar14)[stSNRPADID].stPadInfo.unIntfAttr.stParallelAttr.stSyncAttr.eHsyncPolarity);
                                    handle.OnPrintOut(handle, "%8d", (*paMVar14)[stSNRPADID].stPadInfo.unIntfAttr.stParallelAttr.stSyncAttr.PclkDelay);
                                    handle.OnPrintOut(handle, "%8d", (*paMVar14)[stSNRPADID].stPadInfo.unIntfAttr.stParallelAttr.stSyncAttr.HsyncDelay);
                                    stU32 = (*paMVar14)[stSNRPADID].stPadInfo.unIntfAttr.stMipiAttr.u32Long_packet_type
                                                [1];
                                }
                                else
                                {
                                    if (MStack_cc.eIntfMode == E_MI_SNR_MODE_LVDS)
                                    {
                                        handle.OnPrintOut(handle, "%15s%9s%11s%11s%9s%10s\n", "LvdsAttr", "DataFmt", "HdrVchNum", "HsyncMode", "LaneNum", "SamDelay");
                                        handle.OnPrintOut(handle, "%24d", (*paMVar14)[stSNRPADID].stPadInfoImpl.unIntfAttr.stLvdsAttr.u32DataFormat);
                                        handle.OnPrintOut(handle, "%11d", (*paMVar14)[stSNRPADID].stPadInfoImpl.unIntfAttr.stLvdsAttr.u32HdrVirChnNum);
                                        handle.OnPrintOut(handle, "%11d", (*paMVar14)[stSNRPADID].stPadInfoImpl.unIntfAttr.stLvdsAttr.u32HsyncMode);
                                        handle.OnPrintOut(handle, "%9d", (*paMVar14)[stSNRPADID].stPadInfoImpl.unIntfAttr.stLvdsAttr.u32LaneNum);
                                        stU32 = (*paMVar14)[stSNRPADID].stPadInfoImpl.unIntfAttr.stLvdsAttr.u32SamplingDelay;
                                        goto next;
                                    }
                                    handle.OnPrintOut(handle, "%19s%6s%7s%6s%8s%8s%9s\n", "ParallelAttr", "HPol", "PcPol", "VPol", "HDelay", "VDelay", "PcDelay");
                                    handle.OnPrintOut(handle, "%25d", (*paMVar14)[stSNRPADID].stPadInfo.unIntfAttr.stParallelAttr.stSyncAttr.eHsyncPolarity);
                                    handle.OnPrintOut(handle, "%7d", (*paMVar14)[stSNRPADID].stPadInfo.unIntfAttr.stParallelAttr.stSyncAttr.ePclkPolarity);
                                    handle.OnPrintOut(handle, "%6d", (*paMVar14)[stSNRPADID].stPadInfo.unIntfAttr.stParallelAttr.stSyncAttr.eVsyncPolarity);
                                    handle.OnPrintOut(handle, "%8d", (*paMVar14)[stSNRPADID].stPadInfo.unIntfAttr.stParallelAttr.stSyncAttr.HsyncDelay);
                                    handle.OnPrintOut(handle, "%8d", (*paMVar14)[stSNRPADID].stPadInfo.unIntfAttr.stParallelAttr.stSyncAttr.VsyncDelay);
                                    stU32 = (*paMVar14)[stSNRPADID].stPadInfo.unIntfAttr.stParallelAttr.stSyncAttr.PclkDelay;
                                }
                                pcVal = "%9d\n";
                            }
                            handle.OnPrintOut(handle, pcVal, stU32);
                            pcVar23 = "MinFps";
                            pcVar22 = "MaxFps";
                            puVar21 = "OutH";
                            puVar20 = "OutW";
                            pcVar19 = "CropH";
                            pcVar17 = "CropW";
                            pcVar16 = "CropY";
                            pcVar15 = "CropX";
                            pcVal = "strResDesc";
                            handle.OnPrintOut(handle, "%10s%18s%7s%7s%7s%7s%6s%6s%8s%8s\n", "Res", "strResDesc", "CropX", "CropY", "CropW", "CropH", "OutW", "OutH", "MaxFps", "MinFps");
                            local_d7 = 0;
                            while (true)
                            {
                                if (local_d0 <= local_d7)
                                    break;
                                if ((*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_GetRes == (void *)0)
                                {
                                    DBG_ERR(uVar18, pcVal);
                                    stS32 = 0x1f;
                                    DBG_ERR(178, "GET_SNR_CallBack()->OnSENSOR_IMPL_GetRes has not been registered\n");
                                    return stS32;
                                }
                                (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_GetRes(stSNRPADID, local_d7, &local_94);
                                handle.OnPrintOut(handle, "%28s", local_94.strResDesc);
                                handle.OnPrintOut(handle, "%7d", (u32)local_94.stCropRect.u16X);
                                handle.OnPrintOut(handle, "%7d", (u32)local_94.stCropRect.u16Y);
                                handle.OnPrintOut(handle, "%7d", (u32)local_94.stCropRect.u16Width);
                                handle.OnPrintOut(handle, "%7d", (u32)local_94.stCropRect.u16Height);
                                handle.OnPrintOut(handle, "%6d", (u32)local_94.stOutputSize.u16Width);
                                handle.OnPrintOut(handle, "%6d", (u32)local_94.stOutputSize.u16Height);
                                handle.OnPrintOut(handle, "%8d", local_94.u32MaxFps);
                                handle.OnPrintOut(handle, "%8d\n", local_94.u32MinFps);
                                local_d7++;
                            }
                            if ((*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_GetCurRes != (void *)0)
                            {
                                (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_IMPL_GetCurRes(stSNRPADID, &local_d7, &local_60);
                                handle.OnPrintOut(handle, "%10s%18s", "Cur", local_60.strResDesc);
                                handle.OnPrintOut(handle, "%7d", (u32)local_60.stCropRect.u16X);
                                handle.OnPrintOut(handle, "%7d", (u32)local_60.stCropRect.u16Y);
                                handle.OnPrintOut(handle, "%7d", (u32)local_60.stCropRect.u16Width);
                                handle.OnPrintOut(handle, "%7d", (u32)local_60.stCropRect.u16Height);
                                handle.OnPrintOut(handle, "%6d", (u32)local_60.stOutputSize.u16Width);
                                handle.OnPrintOut(handle, "%6d", (u32)local_60.stOutputSize.u16Height);
                                handle.OnPrintOut(handle, "%8d", local_60.u32MaxFps);
                                handle.OnPrintOut(handle, "%8d\n", local_60.u32MinFps);
                                goto next2;
                            }
                            DBG_ERR(194, "GET_SNR_CallBack()->OnSENSOR_IMPL_GetCurRes has not been registered\n");
                        }
                    }
                }
            }
            return 0x1f;
        }
    next2:
        stSNRPADID++;
    } while (stSNRPADID != 3);
    handle.OnPrintOut(handle, "-------------------------- End dump Pad  info --------------------------------\n");
    return 0;
}

static MI_S32 _MI_SENSOR_DEBUG_ProcOnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_BUG_ON(276, !handle.OnPrintOut);
    handle.OnPrintOut(handle, "\r\n setmirrorflip      [PadId, bMirror, bFlip];\n");
    handle.OnPrintOut(handle, "\r\n setfps             [Padid, fps];\n");
    return 0;
}


void MI_DEBUG_Sensor_Init(void)
{
    mi_sys_ModuleDevProcfsOps_t *pRegFunc;
    MI_S32 stS32;

    pRegFunc = CamOsMemAlloc(0x20);
    if (pRegFunc == (mi_sys_ModuleDevProcfsOps_t *)0)
    {
        DBG_ERR(419, "fail to alloc mem\n");
    }
    else
    {
        CamOsMemset(pRegFunc, 0, 0x20);
        pRegFunc->OnDumpDevAttr = _MI_SENSOR_DEBUG_ProcOnDumpPadAttr;
        pRegFunc->OnDumpChannelAttr = _MI_SENSOR_DEBUG_ProcOnDumpPlaneAttr;
        pRegFunc->OnDumpInputPortAttr = (void *)0;
        pRegFunc->OnDumpOutPortAttr = (void *)0;
        pRegFunc->OnExecCmd = MI_SNR_DEBUG_ProcOnExecCmd;
        pRegFunc->OnDbgHalInit = HalSensorProcInit;
        pRegFunc->OnDbgHalDeInit = HalSensorProcDeInit;
        stS32 = MI_SYS_Proc_Debug_Register(E_MI_MODULE_ID_SNR, pRegFunc, (void ***)&g_pstSnrModDbgParam);
        if (stS32 == 0)
        {
            CamOsMemRelease(pRegFunc);
            if (g_pstSnrModDbgParam != (MI_SENSOR_IMPL_ModDbgParams_t **)0)
            {
                CamOsPrintf("mi sensor debug init success\n");
                return;
            }
            DBG_ERR(457, "sensor debug param set fail\n");
        }
        else
        {
            CamOsMemRelease(pRegFunc);
            DBG_ERR(449, "sensor debug ops register fail\n");
        }
    }
    return;
}

void MI_DEBUG_Sensor_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_SNR);
    CamOsPrintf("mi sensor debug deinit success\n");
    return;
}

static MI_S32 MI_SNR_DEBUG_ProcOnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    int i;

    for (i = 0; i < sizeof(g_astSnrDbgFsCmds) / sizeof(g_astSnrDbgFsCmds[0]); i++)
    {
        if (CamOsStrncmp((char *)argv[0], g_astSnrDbgFsCmds[i].pu8Cmd, CamOsStrlen(g_astSnrDbgFsCmds[i].pu8Cmd) + 1) == 0)
        {
            g_astSnrDbgFsCmds[i].fpExecCmd(handle, u8DevId, argc, argv, pUsrData);
            return MI_SUCCESS;
        }
    }
    DBG_ERR(404, "no parsed cmd\n");
    _MI_SENSOR_DEBUG_ProcOnHelp(handle, u8DevId, argc, argv, pUsrData);
    return MI_SUCCESS;
}
