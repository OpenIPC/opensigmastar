#include <linux/kernel.h>
#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_debug.h"
#include "internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "mhal_common.h"
#include "mhal_cmdq.h"
#include "sys/mi_sys_internal_rel.h"
#include "sys/mi_sys_internal.h"
#include "mi_vif_datatype.h"
#include "../vif/hal/pub/hal_vif_datatype_pub.h"
#include "../vif/hal/chip/iford/hal_vif_datatype.h"
#include "../vif/drv/pub/drv_vif_datatype.h"
#include "../vif/mi/mi_vif_impl_datatype.h"
#include "debug/mi_vif_debug.h"
#include "hal_debug.h"

#define VIF_DEV_RES(pstModRes, u32DevId) (&(pstModRes)->stGroupRes[(u32DevId) / MI_VIF_DEV_NUM_PER_GROUP].stDevRes[(u32DevId) % MI_VIF_DEV_NUM_PER_GROUP])

MI_S32 MI_VIF_DEBUG_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData);
MI_S32 MI_VIF_DEBUG_ProcDumpFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_VIF_DEBUG_SetDevInitAtom(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_VIF_DEBUG_EraseBuffer(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_VIF_DEBUG_ProcMaskVif(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_VIF_DEBUG_ProcEnVifPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_VIF_DEBUG_ProcCfgVifPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_VIF_DEBUG_ProcHwReset(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_VIF_DEBUG_ProcSetFpsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_VIF_DEBUG_ProcSetPtsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_VIF_DEBUG_ProcFroceFifoFullCallBack(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_VIF_DEBUG_ProcSetCrcMode(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_VIF_DEBUG_ProcSetDevDebugLv(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_VIF_DEBUG_ProcPatternGen(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_VIF_DEBUG_ProcDataGen(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_VIF_DEBUG_ProcForceDeque(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
MI_S32 MI_VIF_DEBUG_ProcChangeBuf(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);

MI_VIF_IMPL_ModDbgParams_t **g_pstVifModDbgParam;

static mi_sys_ModuleDevProcDbgFsCmd_t g_astVifDbgFsCmds[16] = {
    {.pu8Cmd = "dump", .fpExecCmd = MI_VIF_DEBUG_ProcDumpFrame},
    {.pu8Cmd = "initatom", .fpExecCmd = MI_VIF_DEBUG_SetDevInitAtom},
    {.pu8Cmd = "erasebuffer", .fpExecCmd = MI_VIF_DEBUG_EraseBuffer},
    {.pu8Cmd = "devmask", .fpExecCmd = MI_VIF_DEBUG_ProcMaskVif},
    {.pu8Cmd = "enport", .fpExecCmd = MI_VIF_DEBUG_ProcEnVifPort},
    {.pu8Cmd = "cfgport", .fpExecCmd = MI_VIF_DEBUG_ProcCfgVifPort},
    {.pu8Cmd = "resethw", .fpExecCmd = MI_VIF_DEBUG_ProcHwReset},
    {.pu8Cmd = "fpsth", .fpExecCmd = MI_VIF_DEBUG_ProcSetFpsThreshold},
    {.pu8Cmd = "ptsth", .fpExecCmd = MI_VIF_DEBUG_ProcSetPtsThreshold},
    {.pu8Cmd = "fifofull", .fpExecCmd = MI_VIF_DEBUG_ProcFroceFifoFullCallBack},
    {.pu8Cmd = "crc", .fpExecCmd = MI_VIF_DEBUG_ProcSetCrcMode},
    {.pu8Cmd = "patgen", .fpExecCmd = MI_VIF_DEBUG_ProcPatternGen},
    {.pu8Cmd = "datagen", .fpExecCmd = MI_VIF_DEBUG_ProcDataGen},
    {.pu8Cmd = "forcedeque", .fpExecCmd = MI_VIF_DEBUG_ProcForceDeque},
    {.pu8Cmd = "debuglv", .fpExecCmd = MI_VIF_DEBUG_ProcSetDevDebugLv},
    {.pu8Cmd = "changebuf", .fpExecCmd = MI_VIF_DEBUG_ProcChangeBuf},
};

MI_S32 MI_VIF_DEBUG_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    return 0;
}

MI_S32 MI_VIF_DEBUG_ProcFroceFifoFullCallBack(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    return 0;
}

MI_S32 MI_VIF_DEBUG_SetDevInitAtom(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VIF_DEV u32VifDev;
    MI_VIF_PORT u32PortIndex;
    MI_U16 u16InitAtom;

    MI_BUG_ON(444, !handle.OnPrintOut);
    u32VifDev = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32PortIndex = CamOsStrtoul((char *)argv[2], NULL, 10);
    u16InitAtom = CamOsStrtoul((char *)argv[3], NULL, 10);
    VIF_DEV_RES((*g_pstVifModDbgParam)->pstVifModRes, u32VifDev)->stPortRes[u32PortIndex].u16InitAtom = u16InitAtom;
    handle.OnPrintOut(handle, "Dev %d,port%d initatom %d \n", u32VifDev, u32PortIndex, u16InitAtom);
    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_EraseBuffer(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VIF_DEV u32VifDev;
    MI_VIF_PORT u32PortIndex;
    MI_BOOL bErase;

    MI_BUG_ON(502, !handle.OnPrintOut);
    u32VifDev = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32PortIndex = CamOsStrtoul((char *)argv[2], NULL, 10);
    bErase = CamOsStrtoul((char *)argv[3], NULL, 10);
    VIF_DEV_RES((*g_pstVifModDbgParam)->pstVifModRes, u32VifDev)->stPortRes[u32PortIndex].stPortDbgInfo.bEraseBuffer = bErase;
    handle.OnPrintOut(handle, "Dev %d,port%d EraseBuffer %d \n", u32VifDev, u32PortIndex, bErase);
    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_ProcMaskVif(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes;
    MI_VIF_DEV u32VifDev;
    MI_BOOL bMask;

    MI_BUG_ON(526, !handle.OnPrintOut);
    if (argc < 3)
    {
        handle.OnPrintOut(handle, "debug mask vif, argc %d < 3\n", argc);
        return MI_SUCCESS;
    }
    pstDevRes = &(*g_pstVifModDbgParam)->pstVifModRes->stGroupRes[0].stDevRes[0];
    u32VifDev = CamOsStrtoul((char *)argv[1], NULL, 10);
    bMask = CamOsStrtoul((char *)argv[2], NULL, 10);
    if (!bMask)
    {
        pstDevRes->bNeedVifUnmask = TRUE;
    }
    handle.OnPrintOut(handle, "Dev %d, set mask %d \n", u32VifDev, bMask);
    if (!(*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DRVCFG_InputStream)
    {
        DBG_ERR(549, "GET_VIF_CallBack()->OnVIF_DRVCFG_InputMask has not been registered\n");
        return E_MI_ERR_FAILED;
    }
    if ((*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DRVCFG_InputStream(u32VifDev, !bMask, 1) != MI_SUCCESS)
    {
        DBG_WRN(555, "vif DEV %d, mask %d fail\n", u32VifDev, bMask);
    }
    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_ProcEnVifPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VIF_IMPL_ProcfsOps_t *pstOps;
    MI_U32 u32DevId;
    MI_U32 u32PortId;
    MI_BOOL bEnable;

    MI_BUG_ON(565, !handle.OnPrintOut);
    if (argc < 4)
    {
        handle.OnPrintOut(handle, "debug enable vif port, argc %d < 4\n", argc);
        return MI_SUCCESS;
    }
    u32DevId = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32PortId = CamOsStrtoul((char *)argv[2], NULL, 10);
    bEnable = CamOsStrtoul((char *)argv[3], NULL, 10);
    handle.OnPrintOut(handle, "Dev %d,port %d set ben %d \n", u32DevId, u32PortId, bEnable);
    pstOps = (*g_pstVifModDbgParam)->pstVifProcfsOps;
    if (bEnable == TRUE)
    {
        if (!pstOps->OnVIF_IMPL_EnableOutputPort)
        {
            DBG_ERR(585, "GET_VIF_CallBack()->OnVIF_IMPL_EnableOutputPort has not been registered\n");
            return E_MI_ERR_FAILED;
        }
        pstOps->OnVIF_IMPL_EnableOutputPort(u32DevId, u32PortId);
    }
    else
    {
        if (!pstOps->OnVIF_IMPL_DisableOutputPort)
        {
            DBG_ERR(594, "GET_VIF_CallBack()->OnVIF_IMPL_DisableOutputPort has not been registered\n");
            return E_MI_ERR_FAILED;
        }
        pstOps->OnVIF_IMPL_DisableOutputPort(u32DevId, u32PortId);
    }
    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_ProcCfgVifPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 s32Res;
    u32 u32Val;
    u32 u32Val2;
    u32 u32Val3;
    MI_VIF_OutputPortAttr_t stVIFOutputPortAttr;

    CamOsMemset(&stVIFOutputPortAttr, 0, 0x18);
    MI_BUG_ON(610, !handle.OnPrintOut);
    if (argc < 11)
    {
        handle.OnPrintOut(handle, "debug cfg vif port, argc %d < %d\n", (u32)argc, 11);
    next:
        s32Res = 0;
    }
    else
    {
        u32Val = CamOsStrtoul((char *)argv[1], NULL, 10);
        u32Val2 = CamOsStrtoul((char *)argv[2], NULL, 10);
        u32Val3 = CamOsStrtoul((char *)argv[3], NULL, 10);
        stVIFOutputPortAttr.stCapRect.u16X = (MI_U16)u32Val3;
        u32Val3 = CamOsStrtoul((char *)argv[4], NULL, 10);
        stVIFOutputPortAttr.stCapRect.u16Y = (MI_U16)u32Val3;
        u32Val3 = CamOsStrtoul((char *)argv[5], NULL, 10);
        stVIFOutputPortAttr.stCapRect.u16Width = (MI_U16)u32Val3;
        u32Val3 = CamOsStrtoul((char *)argv[6], NULL, 10);
        stVIFOutputPortAttr.stCapRect.u16Height = (MI_U16)u32Val3;
        u32Val3 = CamOsStrtoul((char *)argv[7], NULL, 10);
        stVIFOutputPortAttr.stDestSize.u16Width = (MI_U16)u32Val3;
        u32Val3 = CamOsStrtoul((char *)argv[8], NULL, 10);
        stVIFOutputPortAttr.stDestSize.u16Height = (MI_U16)u32Val3;
        stVIFOutputPortAttr.ePixFormat = CamOsStrtoul((char *)argv[9], NULL, 10);
        stVIFOutputPortAttr.eCompressMode = CamOsStrtoul((char *)argv[10], NULL, 10);
        handle.OnPrintOut(handle, "Dev %d,port %d crop(%d,%d,%d,%d),dest(%d,%d) pixel %d compress %d\n", u32Val, u32Val2, (u32)stVIFOutputPortAttr.stCapRect.u16X, (u32)stVIFOutputPortAttr.stCapRect.u16Y, (u32)stVIFOutputPortAttr.stCapRect.u16Width, (u32)stVIFOutputPortAttr.stCapRect.u16Height, (u32)stVIFOutputPortAttr.stDestSize.u16Width, (u32)stVIFOutputPortAttr.stDestSize.u16Height, stVIFOutputPortAttr.ePixFormat, stVIFOutputPortAttr.eCompressMode);
        if ((*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_IMPL_DisableOutputPort == NULL)
        {
            DBG_ERR(640, "GET_VIF_CallBack()->OnVIF_IMPL_DisableOutputPort has not been registered\n");
        }
        else
        {
            (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_IMPL_DisableOutputPort(u32Val, u32Val2);
            if ((*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_IMPL_SetOutputPortAttr == NULL)
            {
                DBG_ERR(647, "GET_VIF_CallBack()->OnVIF_IMPL_SetOutputPortAttr has not been registered\n");
            }
            else
            {
                (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_IMPL_SetOutputPortAttr(u32Val, u32Val2, &stVIFOutputPortAttr);
                if ((*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_IMPL_EnableOutputPort != NULL)
                {
                    (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_IMPL_EnableOutputPort(u32Val, u32Val2);
                    goto next;
                }
                DBG_ERR(654, "GET_VIF_CallBack()->OnVIF_IMPL_EnableOutputPort has not been registered\n");
            }
        }
        s32Res = 0x1f;
    }
    return s32Res;
}

MI_S32 MI_VIF_DEBUG_ProcHwReset(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VIF_IMPL_DevRes_t *pstDevRes;
    MI_VIF_DEV u32VifDev;
    MI_U8 u8ResetPos;

    MI_BUG_ON(667, !handle.OnPrintOut);
    if (argc < 3)
    {
        handle.OnPrintOut(handle, "debug vif Hw reset, argc %d < 3\n", argc);
        return MI_SUCCESS;
    }
    u32VifDev = CamOsStrtoul((char *)argv[1], NULL, 10);
    u8ResetPos = CamOsStrtoul((char *)argv[2], NULL, 10);
    pstDevRes = VIF_DEV_RES((*g_pstVifModDbgParam)->pstVifModRes, u32VifDev);
    if (!(*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_IMPL_LockDev)
    {
        DBG_ERR(682, "GET_VIF_CallBack()->OnVIF_IMPL_LockDev has not been registered\n");
        return E_MI_ERR_FAILED;
    }
    (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_IMPL_LockDev(pstDevRes);
    handle.OnPrintOut(handle, "Dev %d, set reset pos %u \n", u32VifDev, u8ResetPos);
    if (!(*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_IMPL_UnLockDev)
    {
        DBG_ERR(739, "GET_VIF_CallBack()->OnVIF_IMPL_UnLockDev has not been registered\n");
        return E_MI_ERR_FAILED;
    }
    (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_IMPL_UnLockDev(pstDevRes);
    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_ProcSetFpsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VIF_IMPL_PortRes_t *pstPortRes;
    MI_VIF_DEV u32VifDev;
    MI_VIF_PORT u32VifPort;
    MI_U16 u16FpsTh;
    MI_U16 u16FpsFloatTh;

    MI_BUG_ON(752, !handle.OnPrintOut);
    if (argc < 5)
    {
        handle.OnPrintOut(handle, "debug setfpsth, argc %d < 5\n", argc);
        return MI_SUCCESS;
    }
    u32VifDev = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32VifPort = CamOsStrtoul((char *)argv[2], NULL, 10);
    u16FpsTh = CamOsStrtoul((char *)argv[3], NULL, 10);
    u16FpsFloatTh = CamOsStrtoul((char *)argv[4], NULL, 10);
    pstPortRes = &VIF_DEV_RES((*g_pstVifModDbgParam)->pstVifModRes, u32VifDev)->stPortRes[u32VifPort];
    pstPortRes->stPortDbgInfo.u16FpsTh = u16FpsTh;
    pstPortRes->stPortDbgInfo.u16FpsFloatTh = u16FpsFloatTh;
    handle.OnPrintOut(handle, "Dev %d, port %d set FpsTh %u FpsFloatTh %u\n", u32VifDev, u32VifPort, u16FpsTh, u16FpsFloatTh);
    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_ProcSetPtsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VIF_IMPL_PortDbgInfo_t *pstDbgInfo;
    MI_U32 u32DevId;
    MI_U32 u32PortId;
    MI_U32 u32Min;
    MI_U32 u32Max;

    MI_BUG_ON(785, !handle.OnPrintOut);
    if (argc < 5)
    {
        handle.OnPrintOut(handle, "debug set pts th, argc %d < 5\n", argc);
        return MI_SUCCESS;
    }
    u32DevId = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32PortId = CamOsStrtoul((char *)argv[2], NULL, 10);
    u32Min = CamOsStrtoul((char *)argv[3], NULL, 10);
    u32Max = CamOsStrtoul((char *)argv[4], NULL, 10);
    pstDbgInfo = &(*g_pstVifModDbgParam)->pstVifModRes->stGroupRes[u32DevId / 4].stDevRes[u32DevId % 4].stPortRes[u32PortId].stPortDbgInfo;
    pstDbgInfo->u64PtsIntervalMinUs = u32Min;
    pstDbgInfo->u64PtsIntervalMaxUs = u32Max;
    handle.OnPrintOut(handle, "Dev %d, port %d set pts max %llu, min %llu \n", u32DevId, u32PortId, pstDbgInfo->u64PtsIntervalMaxUs, pstDbgInfo->u64PtsIntervalMinUs);
    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_ProcSetCrcMode(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    u32 u32Val2;
    u32 u32Val3;

    MI_BUG_ON(845, !handle.OnPrintOut);
    if (argc < 4)
    {
        handle.OnPrintOut(handle, "debug set CRC enable, argc %d < 4\n", (u32)argc);
    }
    else
    {
        u32Val = CamOsStrtoul((char *)argv[1], NULL, 10);
        u32Val2 = CamOsStrtoul((char *)argv[2], NULL, 10);
        u32Val3 = CamOsStrtoul((char *)argv[3], NULL, 10);
        (*g_pstVifModDbgParam)->pstVifModRes->pstModuleCtlAttr->stGroupCtlAttr[u32Val >> 2].stDevCtlAttr[(int)(u32Val & 3)].stPortCtlAttr[u32Val2].bCrcEnable = (MI_BOOL)u32Val3;
        handle.OnPrintOut(handle, "Dev %d, port %d, set CRC enable %d \n", u32Val, u32Val2, u32Val3 & 0xff);
    }
    return 0;
}

MI_S32 MI_VIF_DEBUG_ProcSetDevDebugLv(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VIF_DEV u32VifDev;
    MI_U32 u32DebugLv;

    if (argc < 3)
    {
        handle.OnPrintOut(handle, "set dev debuglv, argc %d < 3\n", argc);
        return MI_SUCCESS;
    }
    u32VifDev = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32DebugLv = CamOsStrtoul((char *)argv[2], NULL, 10);
    (*g_pstVifModDbgParam)->pstVifModRes->pstModuleCtlAttr->stGroupCtlAttr[u32VifDev >> 2].stDevCtlAttr[u32VifDev & 3].u32DevDebugLevel = u32DebugLv;
    handle.OnPrintOut(handle, "Dev %u, set debuglv %u \n", u32VifDev, u32DebugLv);
    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_ProcDataGen(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VIF_GROUP u32GroupId;
    MI_BOOL bEn;

    MI_BUG_ON(971, !handle.OnPrintOut);
    if (argc < 2)
    {
        handle.OnPrintOut(handle, "debug set datagen, argc %d < 9\n", argc);
        return MI_SUCCESS;
    }
    u32GroupId = CamOsStrtoul((char *)argv[1], NULL, 10);
    bEn = CamOsStrtoul((char *)argv[2], NULL, 10);
    handle.OnPrintOut(handle, "Group %d, datagen bEn %d \n", u32GroupId, bEn);
    if (!(*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DRVCFG_Datagen)
    {
        DBG_ERR(987, "GET_VIF_CallBack()->OnVIF_DRVCFG_Datagen has not been registered\n");
        return E_MI_ERR_FAILED;
    }
    (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DRVCFG_Datagen(u32GroupId, bEn);
    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_ProcChangeBuf(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VIF_IMPL_PortCtlAttr_t *pstPortCtlAttr;
    MI_VIF_IMPL_ModRes_t *pstModRes;
    MI_VIF_IMPL_PortRes_t *pstPortRes;
    MI_VIF_IMPL_DevRes_t *pstDevRes;
    MI_U32 u32ChangeBufMode;
    MI_BOOL bNeeddump = FALSE;
    MI_U32 u32ChangeBufCnt;
    MI_VIF_PORT u32PortIndex;
    MI_VIF_DEV u32VifDev;

    MI_BUG_ON(1043, !handle.OnPrintOut);
    if (argc < 4)
    {
        handle.OnPrintOut(handle, "debug set Change buf, argc %d < 3\n", argc);
        return MI_SUCCESS;
    }
    u32VifDev = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32PortIndex = CamOsStrtoul((char *)argv[2], NULL, 10);
    u32ChangeBufCnt = CamOsStrtoul((char *)argv[3], NULL, 10);
    pstModRes = (*g_pstVifModDbgParam)->pstVifModRes;
    pstDevRes = VIF_DEV_RES(pstModRes, u32VifDev);
    pstPortRes = &pstDevRes->stPortRes[u32PortIndex];
    if (argc > 4)
    {
        pstPortCtlAttr = &pstModRes->pstModuleCtlAttr->stGroupCtlAttr[u32VifDev >> 2].stDevCtlAttr[u32VifDev & 3].stPortCtlAttr[u32PortIndex];
        bNeeddump = CamOsStrtoul((char *)argv[4], NULL, 10);
        handle.OnPrintOut(handle, "Dev %d, Port %d, set dump Change buf\n", u32VifDev, u32PortIndex);
        if (argc > 5)
        {
            u32ChangeBufMode = CamOsStrtoul((char *)argv[5], NULL, 10);
            pstPortCtlAttr->u8ChangeBufMode = u32ChangeBufMode;
            handle.OnPrintOut(handle, "Dev %d, Port %d, set Change buf mode:%d \n", u32VifDev, u32PortIndex, u32ChangeBufMode);
        }
    }
    if (!(*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_IMPL_LockDev)
    {
        DBG_ERR(1075, "GET_VIF_CallBack()->OnVIF_IMPL_LockDev has not been registered\n");
        return E_MI_ERR_FAILED;
    }
    (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_IMPL_LockDev(pstDevRes);
    pstPortRes->stPortDbgInfo.u32ChangeBufCnt = u32ChangeBufCnt;
    if (bNeeddump == TRUE)
    {
        pstPortRes->stPortDbgInfo.u32DumpCnt = u32ChangeBufCnt;
    }
    if (!(*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_IMPL_UnLockDev)
    {
        DBG_ERR(1084, "GET_VIF_CallBack()->OnVIF_IMPL_UnLockDev has not been registered\n");
        return E_MI_ERR_FAILED;
    }
    (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_IMPL_UnLockDev(pstDevRes);
    handle.OnPrintOut(handle, "Dev %d, Port %d, set Change buf cnt:%d \n", u32VifDev, u32PortIndex, u32ChangeBufCnt);
    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_ProcPatternGen(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VIF_IMPL_ModRes_t *pstModRes;
    MI_VIF_IMPL_ProcfsOps_t *pstOps;
    MI_VIF_IMPL_DevRes_t *pstDev;
    DRV_VIF_PatGenCfg_t stPatGen;
    MI_U32 u32GroupId;
    MI_U32 i;

    MI_BUG_ON(900, !handle.OnPrintOut);
    if (argc < 9)
    {
        handle.OnPrintOut(handle, "debug set pattern, argc %d < 9\n", argc);
        return MI_SUCCESS;
    }
    CamOsMemset(&stPatGen, 0, sizeof(stPatGen));
    u32GroupId = CamOsStrtoul((char *)argv[1], NULL, 10);
    stPatGen.nWidth = CamOsStrtoul((char *)argv[2], NULL, 10);
    stPatGen.nHeight = CamOsStrtoul((char *)argv[3], NULL, 10);
    stPatGen.nFps = CamOsStrtoul((char *)argv[4], NULL, 10);
    stPatGen.eInputFmt = CamOsStrtoul((char *)argv[5], NULL, 10);
    stPatGen.nChn = CamOsStrtoul((char *)argv[6], NULL, 10);
    stPatGen.nFieldModeEnable = CamOsStrtoul((char *)argv[7], NULL, 10);
    stPatGen.nEnable = CamOsStrtoul((char *)argv[8], NULL, 10);
    handle.OnPrintOut(handle, "Group %d, pattern wxh(%u %u) fps:%u, fmt:%u, chn:%hhu, fieldmode:%u, nEnable:%d \n", u32GroupId, stPatGen.nWidth, stPatGen.nHeight, stPatGen.nFps, stPatGen.eInputFmt, stPatGen.nChn, stPatGen.nFieldModeEnable, stPatGen.nEnable);
    pstModRes = (*g_pstVifModDbgParam)->pstVifModRes;
    pstOps = (*g_pstVifModDbgParam)->pstVifProcfsOps;
    CamOsMemcpy(&pstModRes->pstModuleCtlAttr->stGroupCtlAttr[u32GroupId].stOrigVifPatGen, &stPatGen, sizeof(stPatGen));
    if (!pstOps->OnVIF_DRVCFG_InputStream)
    {
        DBG_ERR(930, "GET_VIF_CallBack()->OnVIF_DRVCFG_InputStream has not been registered\n");
        return E_MI_ERR_FAILED;
    }
    for (i = 0; i < 4; i++)
    {
        if (pstModRes->stGroupRes[(u32GroupId * 4 + i) / 4].stDevRes[i].bEnable == TRUE)
        {
            pstOps->OnVIF_DRVCFG_InputStream(u32GroupId * 4 + i, FALSE, TRUE);
        }
    }
    if (!pstOps->OnVIF_DRVCFG_PatGen)
    {
        DBG_ERR(946, "GET_VIF_CallBack()->OnVIF_DRVCFG_PatGen has not been registered\n");
        return E_MI_ERR_FAILED;
    }
    pstOps->OnVIF_DRVCFG_PatGen(u32GroupId);
    for (i = 0; i < 4; i++)
    {
        pstDev = &pstModRes->stGroupRes[(u32GroupId * 4 + i) / 4].stDevRes[i];
        if (pstDev->bEnable == TRUE)
        {
            pstDev->bNeedVifUnmask = TRUE;
            pstOps->OnVIF_DRVCFG_InputStream(u32GroupId * 4 + i, TRUE, TRUE);
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_VIF_IMPL_GroupRes_t *pstGroupRes;
    MI_VIF_IMPL_DevRes_t *pstDevRes;
    MI_VIF_IMPL_InputNode_t *pstInput;
    MI_VIF_IMPL_ChnNode_t *pstChn;
    MI_VIF_DevAttr_t *pstDevAttr;
    MI_U32 u32VifDevIdx;
    MI_U32 u32GroupId;
    MI_S8 s8Pixel[128];
    const char *szName;

    CamOsMemset(s8Pixel, 0, sizeof(s8Pixel));
    MI_BUG_ON(63, !handle.OnPrintOut);

    handle.OnPrintOut(handle, "\n----------------------------------dump Group Attr--------------------------------------------------\n");
    handle.OnPrintOut(handle, "%9s%6s%6s%11s%9s%5s\n", "Group", "input", "Intf", "Work", "Clkedge", "Hdr");
    for (u32GroupId = 0; u32GroupId < MI_VIF_GROUP_NUM_MAX; u32GroupId++)
    {
        pstGroupRes = &(*g_pstVifModDbgParam)->pstVifModRes->stGroupRes[u32GroupId];
        if (pstGroupRes->bCreate != TRUE || CAM_OS_LIST_EMPTY(&pstGroupRes->stDrvInputListHead))
        {
            continue;
        }
        CAM_OS_LIST_FOR_EACH_ENTRY(pstInput, &pstGroupRes->stDrvInputListHead, stInputListNode)
        {
            handle.OnPrintOut(handle, "%9d", u32GroupId);
            handle.OnPrintOut(handle, "%6d", pstInput->stDrvInputRes->u32InputId);
            switch (pstGroupRes->stGroupAttr.eIntfMode)
            {
                case E_MI_VIF_MODE_BT656:
                    szName = "BT656";
                    break;
                case E_MI_VIF_MODE_DIGITAL_CAMERA:
                    szName = "DIG_CAM";
                    break;
                case E_MI_VIF_MODE_BT1120_STANDARD:
                    szName = "BT1120_ST";
                    break;
                case E_MI_VIF_MODE_BT1120_INTERLEAVED:
                    szName = "BT1120_INTE";
                    break;
                case E_MI_VIF_MODE_MIPI:
                    szName = "MIPI";
                    break;
                case E_MI_VIF_MODE_LVDS:
                    szName = "LVDS";
                    break;
                case E_MI_VIF_MODE_MAX:
                    szName = "MAX";
                    break;
                default:
                    szName = "ERROR";
                    break;
            }
            handle.OnPrintOut(handle, "%6s", szName);
            switch (pstGroupRes->stGroupAttr.eWorkMode)
            {
                case E_MI_VIF_WORK_MODE_1MULTIPLEX:
                    szName = "1MULTIPLEX";
                    break;
                case E_MI_VIF_WORK_MODE_2MULTIPLEX:
                    szName = "2MULTIPLEX";
                    break;
                case E_MI_VIF_WORK_MODE_4MULTIPLEX:
                    szName = "4MULTIPLEX";
                    break;
                case E_MI_VIF_WORK_MODE_MAX:
                    szName = "MAX";
                    break;
                default:
                    szName = "ERROR";
                    break;
            }
            handle.OnPrintOut(handle, "%11s", szName);
            handle.OnPrintOut(handle, "%9d", pstGroupRes->stGroupAttr.eClkEdge);
            handle.OnPrintOut(handle, "%5d\n", pstGroupRes->stGroupAttr.eHDRType);
        }
    }

    handle.OnPrintOut(handle, "\n----------------------------------dump Dev Attr--------------------------------------------------\n");
    handle.OnPrintOut(handle, "%5s%5s%7s%12s%7s%21s%12s%8s\n", "Dev", "Chn", "FsCnt", "FsInt", "FdCnt", "incrop", "infmt", "capsel");
    for (u32VifDevIdx = 0; u32VifDevIdx < MI_VIF_DEV_NUM_MAX; u32VifDevIdx++)
    {
        pstDevRes = VIF_DEV_RES((*g_pstVifModDbgParam)->pstVifModRes, u32VifDevIdx);
        if (!pstDevRes->bEnable)
        {
            continue;
        }
        pstDevAttr = &pstDevRes->stDevAttr;
        CAM_OS_LIST_FOR_EACH_ENTRY_REVERSE(pstChn, &pstDevRes->stDrvChnListHead, stChnListNode)
        {
            if (!(*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_TRANS_PixelToString)
            {
                DBG_ERR(110, "GET_VIF_CallBack()->OnVIF_TRANS_PixelToString has not been registered\n");
                return E_MI_ERR_FAILED;
            }
            (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_TRANS_PixelToString(pstDevAttr->eInputPixel, (char *)s8Pixel);
            handle.OnPrintOut(handle, "%5d", u32VifDevIdx);
            handle.OnPrintOut(handle, "%5d", pstChn->stDrvChnRes->u32ChnId);
            handle.OnPrintOut(handle, "%7d", pstChn->stDrvChnRes->u32FramestartNum);
            handle.OnPrintOut(handle, "%12d", pstChn->stDrvChnRes->u32FSInterval);
            handle.OnPrintOut(handle, "%7d", pstChn->stDrvChnRes->u32FramedoneNum);
            handle.OnPrintOut(handle, "(%4d,%4d,%4d,%4d)", pstDevAttr->stInputRect.u16X, pstDevAttr->stInputRect.u16Y, pstDevAttr->stInputRect.u16Width,
                              pstDevAttr->stInputRect.u16Height);
            handle.OnPrintOut(handle, "%12s", s8Pixel);
            handle.OnPrintOut(handle, "%8d\n", pstDevAttr->eField);
        }
    }

    handle.OnPrintOut(handle, "%5s%10s%8s%8s%10s%9s%9s\n", "Dev", "AsyncCnt", "EnqCnt", "BarCnt", "CheckCnt", "DequCnt", "DropCnt");
    for (u32VifDevIdx = 0; u32VifDevIdx < MI_VIF_DEV_NUM_MAX; u32VifDevIdx++)
    {
        pstDevRes = VIF_DEV_RES((*g_pstVifModDbgParam)->pstVifModRes, u32VifDevIdx);
        if (!pstDevRes->bEnable)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%5d", u32VifDevIdx);
        handle.OnPrintOut(handle, "%10d", pstDevRes->u32AsyncOutPutTaskCnt);
        handle.OnPrintOut(handle, "%8d", pstDevRes->u32EnqueCnt);
        handle.OnPrintOut(handle, "%8d", pstDevRes->u32BarrierCnt);
        handle.OnPrintOut(handle, "%10d", pstDevRes->u32CheckCnt);
        handle.OnPrintOut(handle, "%9d", pstDevRes->u32DequeCnt);
        handle.OnPrintOut(handle, "%9d\n", pstDevRes->u32DropTaskCnt);
    }
    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_VIF_IMPL_PortCtlAttr_t *pstPortCtlAttr;
    MI_VIF_IMPL_OutputNode_t *pstOutputNode;
    MI_VIF_IMPL_ModRes_t *pstModRes;
    MI_VIF_IMPL_DevRes_t *pstDevRes;
    MI_VIF_IMPL_PortRes_t *pPortCtx;
    MI_VIF_PORT u32PortIndex = 0;
    MI_S8 s8Pixel[MI_VIF_DEV_NUM_MAX][20];
    DRV_VIF_OutputStat_t stDrvPortStat;
    DRV_VIF_FrameInfo_t stDrvFrameInfo;
    MI_U8 u8VifDevIdx;

    CamOsMemset(s8Pixel, 0, sizeof(s8Pixel));
    MI_BUG_ON(215, !handle.OnPrintOut);

    handle.OnPrintOut(handle, "\n-------------------------------------dump outport attr-----------------------------------------------\n");
    handle.OnPrintOut(handle, "%5s%6s%8s%8s%12s%8s%10s%7s%7s\n", "Dev", "Port", "Ouptput", "FsNum", "FsInt", "LCNum", "DoneNum", "Dvcnt", "Oscnt");
    for (u8VifDevIdx = 0; u8VifDevIdx < MI_VIF_DEV_NUM_MAX; u8VifDevIdx++)
    {
        pstDevRes = VIF_DEV_RES((*g_pstVifModDbgParam)->pstVifModRes, u8VifDevIdx);
        pPortCtx = &pstDevRes->stPortRes[u32PortIndex];
        if (pPortCtx->bEnable != TRUE)
        {
            continue;
        }
        CAM_OS_LIST_FOR_EACH_ENTRY_REVERSE(pstOutputNode, &pPortCtx->stDrvOutputListHead, stOutputListNode)
        {
            handle.OnPrintOut(handle, "%5d%6d%8d", pstDevRes->u8DevId, u32PortIndex, pstOutputNode->stDrvOutputRes->u32OutputId);
            handle.OnPrintOut(handle, "%8d", pstOutputNode->stDrvOutputRes->u32EventCnt[0]);
            handle.OnPrintOut(handle, "%12d", pstOutputNode->stDrvOutputRes->u32FSInterval);
            handle.OnPrintOut(handle, "%8d", pstOutputNode->stDrvOutputRes->u32EventCnt[2]);
            handle.OnPrintOut(handle, "%10d", pstOutputNode->stDrvOutputRes->u32EventCnt[1]);
            handle.OnPrintOut(handle, "%7d", pstOutputNode->stDrvOutputRes->u32EventCnt[4]);
            handle.OnPrintOut(handle, "%7d", pstOutputNode->stDrvOutputRes->u32EventCnt[3]);
            handle.OnPrintOut(handle, "\n");
        }
    }

    handle.OnPrintOut(handle, "\n%5s%6s%15s%11s%10s%6s%5s%6s%15s%10s%10s%11s%14s%5s\n", "Dev", "Port", "Cap_size", "Dest_size", "Fmt", "Rate", "CRC", "Atom",
                      "MetaInfo", "OutCount", "Addr0Cnt", "FailCount", "EnqFailCount", "Fps");
    for (u8VifDevIdx = 0; u8VifDevIdx < MI_VIF_DEV_NUM_MAX; u8VifDevIdx++)
    {
        pstModRes = (*g_pstVifModDbgParam)->pstVifModRes;
        pstPortCtlAttr = &pstModRes->pstModuleCtlAttr->stGroupCtlAttr[u8VifDevIdx / MI_VIF_DEV_NUM_PER_GROUP]
                              .stDevCtlAttr[u8VifDevIdx % MI_VIF_DEV_NUM_PER_GROUP]
                              .stPortCtlAttr[u32PortIndex];
        pstDevRes = VIF_DEV_RES(pstModRes, u8VifDevIdx);
        pPortCtx = &pstDevRes->stPortRes[u32PortIndex];
        if (pPortCtx->bEnable != TRUE)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%5d%6d", pstDevRes->u8DevId, u32PortIndex);
        handle.OnPrintOut(handle, "(%u,%u,%4u,%4u)", pPortCtx->stOutputPortAttr.stCapRect.u16X, pPortCtx->stOutputPortAttr.stCapRect.u16Y,
                          pPortCtx->stOutputPortAttr.stCapRect.u16Width, pPortCtx->stOutputPortAttr.stCapRect.u16Height);
        handle.OnPrintOut(handle, "(%4u,%4u)", pPortCtx->stOutputPortAttr.stDestSize.u16Width, pPortCtx->stOutputPortAttr.stDestSize.u16Height);
        if (!(*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_TRANS_PixelToString)
        {
            DBG_ERR(273, "GET_VIF_CallBack()->OnVIF_TRANS_PixelToString has not been registered\n");
            return E_MI_ERR_FAILED;
        }
        (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_TRANS_PixelToString(pPortCtx->stOutputPortAttr.ePixFormat, (char *)s8Pixel[u8VifDevIdx]);
        handle.OnPrintOut(handle, "%10s", s8Pixel[u8VifDevIdx]);
        handle.OnPrintOut(handle, "%6d", pPortCtx->stOutputPortAttr.eFrameRate);
        handle.OnPrintOut(handle, "%5d", pstPortCtlAttr->bCrcEnable);
        handle.OnPrintOut(handle, "%6d", CamOsAtomicRead(&pPortCtx->stAtomTask));
        handle.OnPrintOut(handle, "%15llx", pPortCtx->u64MetaInfo);
        handle.OnPrintOut(handle, "%10u", pPortCtx->stPortDbgInfo.u32FinishCnt);
        handle.OnPrintOut(handle, "%10llu", pPortCtx->u64Addr0Cnt);
        handle.OnPrintOut(handle, "%11u", pPortCtx->stPortDbgInfo.u32GetFailCount);
        handle.OnPrintOut(handle, "%14u", pPortCtx->stPortDbgInfo.u32EnqFailCount);
        handle.OnPrintOut(handle, "%6d.%02d\n", pPortCtx->stPortDbgInfo.u16PortFps, pPortCtx->stPortDbgInfo.u16FloatFps);
    }

    handle.OnPrintOut(handle, "\n%5s%6s%6s%12s%12s%12s%11s%11s\n", "Dev", "Port", "Output", "Recv_size", "Out_size", "SubOut_size", "FifoDepth", "WInactive");
    for (u8VifDevIdx = 0; u8VifDevIdx < MI_VIF_DEV_NUM_MAX; u8VifDevIdx++)
    {
        pstDevRes = VIF_DEV_RES((*g_pstVifModDbgParam)->pstVifModRes, u8VifDevIdx);
        pPortCtx = &pstDevRes->stPortRes[u32PortIndex];
        if (CAM_OS_LIST_EMPTY(&pPortCtx->stDrvOutputListHead))
        {
            continue;
        }
        pstOutputNode = CAM_OS_LIST_FIRST_ENTRY(&pPortCtx->stDrvOutputListHead, MI_VIF_IMPL_OutputNode_t, stOutputListNode);
        if (!pstOutputNode || !pstOutputNode->stDrvOutputRes || pPortCtx->bEnable != TRUE)
        {
            continue;
        }
        CamOsMemset(&stDrvPortStat, 0, sizeof(stDrvPortStat));
        CamOsMemset(&stDrvFrameInfo, 0, sizeof(stDrvFrameInfo));
        if (pstOutputNode->stDrvOutputRes->u32OutputId >= MI_VIF_OUTPUT_NUM_MAX)
        {
            continue;
        }
        if (!(*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DRVCFG_PortStatQuery)
        {
            DBG_ERR(324, "GET_VIF_CallBack()->OnVIF_DRVCFG_PortStatQuery has not been registered\n");
            return E_MI_ERR_FAILED;
        }
        (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DRVCFG_PortStatQuery(pstOutputNode->stDrvOutputRes->u32OutputId, u32PortIndex, &stDrvPortStat);
        if (!(*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DRVCFG_QueryFrameInfo)
        {
            DBG_ERR(331, "GET_VIF_CallBack()->OnVIF_DRVCFG_QueryFrameInfo has not been registered\n");
            return E_MI_ERR_FAILED;
        }
        (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DRVCFG_QueryFrameInfo(u8VifDevIdx, pstOutputNode->stDrvOutputRes->u32OutputId, &stDrvFrameInfo);
        handle.OnPrintOut(handle, "%5d%6d%6d", pstDevRes->u8DevId, u32PortIndex, pstOutputNode->stDrvOutputRes->u32OutputId);
        handle.OnPrintOut(handle, "(%4u,%4u) ", stDrvPortStat.nReceiveWidth, stDrvPortStat.nReceiveHeight);
        handle.OnPrintOut(handle, "(%4u,%4u) ", stDrvPortStat.nOutputWidth, stDrvPortStat.nOutputHeight);
        handle.OnPrintOut(handle, "(%4u,%4u) ", stDrvPortStat.nSubOutputWidth, stDrvPortStat.nSubOutputHeight);
        handle.OnPrintOut(handle, "%10u", stDrvFrameInfo.u8ValidCnt);
        handle.OnPrintOut(handle, "%11u", stDrvFrameInfo.u8WdmaInactive);
        handle.OnPrintOut(handle, "\n");
    }
    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_BUG_ON(360, handle.OnPrintOut == NULL);
    handle.OnPrintOut(handle, "\r\n dump        \t[devid portid /path cnt DumpDrop];\n");
    handle.OnPrintOut(handle, "\r\n initatom    \t[devid InitAtom];\n");
    handle.OnPrintOut(handle, "\r\n erasebuffer \t[devid portid bEraseBuffer];\n");
    handle.OnPrintOut(handle, "\r\n devmask     \t[devid bMask];\n");
    handle.OnPrintOut(handle, "\r\n enport      \t[devid portid bEn];\n");
    handle.OnPrintOut(handle, "\r\n cfgport     \t[devid portid crop(x,y,width,height) dest(width,height) pixel];\n");
    handle.OnPrintOut(handle, "\r\n resethw     \t[devid eResetType(0:FIFO 1:wdma 2:AFIFO_WDMA_GROUP 3:FIFO_WDMA_DEV)];\n" );
    handle.OnPrintOut(handle, "\r\n fpsth     \t[devid portid FpsTh FpsFloatTh];\n");
    handle.OnPrintOut(handle, "\r\n ptsth     \t[devid portid ptsmax ptsmin];\n");
    handle.OnPrintOut(handle, "\r\n fifofull  \t[devid cnt];\n");
    handle.OnPrintOut(handle, "\r\n crc       \t[devid enable];\n");
    handle.OnPrintOut(handle, "\r\n patgen    \t[grouid w h fps fmt chn fieldEn En];\n");
    handle.OnPrintOut(handle, "\r\n datagen    \t[grouid En];\n");
    handle.OnPrintOut(handle, "\r\n forcedeque  \t[devid portid curwrite validcnt wdmainactive], curwrite !=0, will use validcnt/wdmainactive param;\n" );
    handle.OnPrintOut(handle, "\r\n debuglv    \t[devid level] buffer debug(0x1), check_loop(0x2), check_isr(0x4), check_flow(0x8), check_latency(0x80);\n" );
    handle.OnPrintOut(handle, "\r\n changebuf  \t[devid portid changecnt (bdump, mode) ];once(0), once_vfs_pps(1), constant(2), constant_vfs_pps(3) \n" );
    return 0;
}

MI_S32 MI_VIF_DEBUG_ProcOnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_U32 i;

    for (i = 0; i < ARRAY_SIZE(g_astVifDbgFsCmds); i++)
    {
        if (g_astVifDbgFsCmds[i].fpExecCmd
            && CamOsStrncmp((char *)argv[0], g_astVifDbgFsCmds[i].pu8Cmd, CamOsStrlen((char *)argv[0]) + 1) == 0)
        {
            g_astVifDbgFsCmds[i].fpExecCmd(handle, u32DevId, argc, argv, pUsrData);
            return MI_SUCCESS;
        }
    }
    DBG_ERR(1129, "no parsed cmd\n");
    MI_VIF_DEBUG_OnHelp(handle, u32DevId, argc, argv, pUsrData);
    return MI_SUCCESS;
}

void MI_DEBUG_VIF_Init(void)
{
    mi_sys_ModuleDevProcfsOps_t *pRegFunc;
    MI_S32 s32Res;

    pRegFunc = CamOsMemAlloc(0x20);
    if (pRegFunc == (mi_sys_ModuleDevProcfsOps_t *)0)
    {
        DBG_ERR(1144, "fail to alloc mem\n");
    }
    else
    {
        CamOsMemset(pRegFunc, 0, 0x20);
        pRegFunc->OnDumpDevAttr = MI_VIF_DEBUG_OnDumpDevAttr;
        pRegFunc->OnDumpChannelAttr = MI_VIF_DEBUG_OnDumpChannelAttr;
        pRegFunc->OnDumpInputPortAttr = MI_VIF_DEBUG_OnDumpInputPortAttr;
        pRegFunc->OnDumpOutPortAttr = MI_VIF_DEBUG_OnDumpOutPortAttr;
        pRegFunc->OnExecCmd = MI_VIF_DEBUG_ProcOnExecCmd;
        pRegFunc->OnDbgHalInit = HalVifProcInit;
        pRegFunc->OnDbgHalDeInit = HalVifProcDeInit;
        s32Res = MI_SYS_Proc_Debug_Register(E_MI_MODULE_ID_VIF, pRegFunc, (void ***)&g_pstVifModDbgParam);
        if (s32Res == 0)
        {
            CamOsMemRelease(pRegFunc);
            if (g_pstVifModDbgParam != (MI_VIF_IMPL_ModDbgParams_t **)0)
            {
                CamOsPrintf("mi vif debug init success\n");
                return;
            }
            DBG_ERR(1181, "vif debug param set fail\n");
        }
        else
        {
            CamOsMemRelease(pRegFunc);
            DBG_ERR(1174, "vif debug ops register fail\n");
        }
    }
}

void MI_DEBUG_VIF_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_VIF);
    CamOsPrintf("mi vif debug deinit success\n");
}

MI_S32 MI_VIF_DEBUG_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_VIF_IMPL_OutputNode_t *pstOutput;
    MI_VIF_IMPL_DevRes_t *pstDev;
    MI_U32 i;

    handle.OnPrintOut(handle, "\n-------------------------------------dump channel attr-----------------------------------------------\n");
    handle.OnPrintOut(handle, "%6s%6s%6s%8s%5s%21s%11s%7s%10s\n", "Dev", "Port", "Chn", "Output", "Hdn", "crop", "Dest", "Pixel", "Compress");
    for (i = 0; i < MI_VIF_DEV_NUM_MAX; i++)
    {
        pstDev = &(*g_pstVifModDbgParam)->pstVifModRes->stGroupRes[i / 4].stDevRes[i % 4];
        if (pstDev->stPortRes[0].bEnable != TRUE)
        {
            continue;
        }
        CAM_OS_LIST_FOR_EACH_ENTRY_REVERSE(pstOutput, &pstDev->stPortRes[0].stDrvOutputListHead, stOutputListNode)
        {
            handle.OnPrintOut(handle, "%6d", i);
            handle.OnPrintOut(handle, "%6d", 0);
            handle.OnPrintOut(handle, "%6d", pstOutput->stDrvOutputRes->u32BindChnId);
            handle.OnPrintOut(handle, "%8d", pstOutput->stDrvOutputRes->u32OutputId);
            handle.OnPrintOut(handle, "%5d", pstDev->stDevAttr.bEnH2T1PMode);
            handle.OnPrintOut(handle, "(%4d,%4d,%4d,%4d)", pstDev->stDevAttr.stInputRect.u16X, pstDev->stDevAttr.stInputRect.u16Y, pstDev->stDevAttr.stInputRect.u16Width, pstDev->stDevAttr.stInputRect.u16Height);
            handle.OnPrintOut(handle, "(%4dx%4d)", pstOutput->stDrvOutputRes->stOuputCfg.win.out_rect.u16Width, pstOutput->stDrvOutputRes->stOuputCfg.win.out_rect.u16Height);
            handle.OnPrintOut(handle, "%7d", pstOutput->stDrvOutputRes->stOuputCfg.win.out_pix_format);
            handle.OnPrintOut(handle, "%10d\n", pstOutput->stDrvOutputRes->stOuputCfg.compress_mode);
        }
    }
    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_ProcDumpFrame(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VIF_IMPL_PortDbgInfo_t *pstDbgInfo;
    MI_U32 u32DevId;
    MI_U32 u32PortId;

    MI_BUG_ON(395, !handle.OnPrintOut);
    if (argc < 4)
    {
        return MI_SUCCESS;
    }
    u32DevId = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32PortId = CamOsStrtoul((char *)argv[2], NULL, 10);
    pstDbgInfo = &(*g_pstVifModDbgParam)->pstVifModRes->stGroupRes[u32DevId / 4].stDevRes[u32DevId % 4].stPortRes[u32PortId].stPortDbgInfo;
    CamOsStrncpy((char *)pstDbgInfo->s8DumpPath, (char *)argv[3], CamOsStrlen((char *)argv[3]) + 1);
    pstDbgInfo->u32DumpCnt = argc == 4 ? 1 : CamOsStrtoul((char *)argv[4], NULL, 10);
    pstDbgInfo->bOnlyDumpDropFrame = argc > 5 ? CamOsStrtoul((char *)argv[5], NULL, 10) : FALSE;
    handle.OnPrintOut(handle, "dump dev%d port%d path:%s cnt:%d DumpDrop:%d\n", u32DevId, u32PortId, pstDbgInfo->s8DumpPath, pstDbgInfo->u32DumpCnt, pstDbgInfo->bOnlyDumpDropFrame);
    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_ProcForceDeque(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    DRV_VIF_FrameInfo_t stDrvFrameInfo;
    MI_VIF_DEV u32VifDev;
    MI_VIF_PORT u32PortIndex;

    CamOsMemset(&stDrvFrameInfo, 0, sizeof(stDrvFrameInfo));
    MI_BUG_ON(1005, !handle.OnPrintOut);
    if (argc < 5)
    {
        handle.OnPrintOut(handle, "debug set mhalframeinfo, argc %d < 5\n", argc);
        return MI_SUCCESS;
    }
    u32VifDev = CamOsStrtoul((char *)argv[1], NULL, 10);
    u32PortIndex = CamOsStrtoul((char *)argv[2], NULL, 10);
    stDrvFrameInfo.u64CurrentWrite = CamOsStrtoul((char *)argv[3], NULL, 10);
    stDrvFrameInfo.u8ValidCnt = CamOsStrtoul((char *)argv[4], NULL, 10);
    stDrvFrameInfo.u8WdmaInactive = CamOsStrtoul((char *)argv[5], NULL, 10);
    CamOsMemcpy(&VIF_DEV_RES((*g_pstVifModDbgParam)->pstVifModRes, u32VifDev)->stPortRes[u32PortIndex].stPortDbgInfo.stForceDrvFrameInfo, &stDrvFrameInfo,
                sizeof(stDrvFrameInfo));
    handle.OnPrintOut(handle, "Dev %d,port%d mhalframeinfo curwrite %lld, validcnt %d, wdmainactive %d \n", u32VifDev, u32PortIndex,
                      stDrvFrameInfo.u64CurrentWrite, stDrvFrameInfo.u8ValidCnt, stDrvFrameInfo.u8WdmaInactive);
    return MI_SUCCESS;
}
