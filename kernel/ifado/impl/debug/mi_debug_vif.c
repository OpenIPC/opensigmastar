#include <linux/kernel.h>
#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_debug.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "mi_sys_datatype.h"
#include "../common/hal_common/mhal_common.h"
#include "../sys/hal_common/mhal_cmdq.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "mi_vif_datatype.h"
#include "../vif/hal/pub/hal_vif_datatype_pub.h"
#include "../vif/hal/chip/ifado/hal_vif_datatype.h"
#include "../vif/drv/pub/drv_vif_datatype.h"
#include "../vif/mi/mi_vif_impl_datatype.h"
#include "../../interface/include/debug/mi_vif_debug.h"
#include "hal_debug.h"

MI_S32 MI_VIF_DEBUG_TRANS_PixelToString(MI_SYS_PixelFormat_e ePixel, MI_U8 *pu8Str);
MI_S32 MI_VIF_DEBUG_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData);
MI_S32 MI_VIF_DEBUG_OnDumpChannelAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData);
MI_S32 MI_VIF_DEBUG_OnDumpInputPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData);
MI_S32 MI_VIF_DEBUG_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData);
MI_S32 MI_VIF_DEBUG_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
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
MI_S32 MI_VIF_DEBUG_ProcOnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData);
void MI_DEBUG_VIF_Init(void);
void MI_DEBUG_VIF_DeInit(void);
static const char *_MI_VIF_DEBUG_IntfModeName(MI_VIF_IntfMode_e eIntfMode);
static const char *_MI_VIF_DEBUG_WorkModeName(MI_VIF_WorkMode_e eWorkMode);

MI_VIF_IMPL_ModDbgParams_t **g_pstVifModDbgParam;

static mi_sys_ModuleDevProcDbgFsCmd_t g_astVifDbgFsCmds[] = {
    {"dump", MI_VIF_DEBUG_ProcDumpFrame},
    {"initatom", MI_VIF_DEBUG_SetDevInitAtom},
    {"erasebuffer", MI_VIF_DEBUG_EraseBuffer},
    {"devmask", MI_VIF_DEBUG_ProcMaskVif},
    {"enport", MI_VIF_DEBUG_ProcEnVifPort},
    {"cfgport", MI_VIF_DEBUG_ProcCfgVifPort},
    {"resethw", MI_VIF_DEBUG_ProcHwReset},
    {"fpsth", MI_VIF_DEBUG_ProcSetFpsThreshold},
    {"ptsth", MI_VIF_DEBUG_ProcSetPtsThreshold},
    {"fifofull", MI_VIF_DEBUG_ProcFroceFifoFullCallBack},
    {"crc", MI_VIF_DEBUG_ProcSetCrcMode},
    {"patgen", MI_VIF_DEBUG_ProcPatternGen},
    {"datagen", MI_VIF_DEBUG_ProcDataGen},
    {"debuglv", MI_VIF_DEBUG_ProcSetDevDebugLv},
    {"changebuf", MI_VIF_DEBUG_ProcChangeBuf},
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
    u32 u32Val;
    u32 u32Val2;
    u32 u32Val3;
    char *pcVal;

    MI_BUG_ON(494, !handle.OnPrintOut);
    u32Val = CamOsStrtoul((char *)argv[1], (char **)0, 10);
    u32Val2 = CamOsStrtoul((char *)argv[2], (char **)0, 10);
    u32Val3 = CamOsStrtoul((char *)argv[3], (char **)0, 10);
    pcVal = (char *)(u32Val2 * 0x1c0 + (u32Val >> 2) * 0x5950);
    *(s16 *)(pcVal + (int)&(*g_pstVifModDbgParam)->pstVifModRes->stGroupRes[0].stDevRes[u32Val & 3].stPortRes[0].u16InitAtom) = (s16)u32Val3;
    handle.OnPrintOut(handle, "Dev %d,port%d initatom %d \n", u32Val, u32Val2, u32Val3 & 0xffff);
    return 0;
}

MI_S32 MI_VIF_DEBUG_EraseBuffer(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    u32 u32Val2;
    u32 u32Val3;
    char *pcVal;

    MI_BUG_ON(552, !handle.OnPrintOut);
    u32Val = CamOsStrtoul((char *)argv[1], (char **)0, 10);
    u32Val2 = CamOsStrtoul((char *)argv[2], (char **)0, 10);
    u32Val3 = CamOsStrtoul((char *)argv[3], (char **)0, 10);
    pcVal = (char *)(u32Val2 * 0x1c0 + (u32Val >> 2) * 0x5950);
    pcVal[(int)&(*g_pstVifModDbgParam)->pstVifModRes->stGroupRes[0].stDevRes[u32Val & 3].stPortRes[0].stPortDbgInfo.bEraseBuffer] = (char)u32Val3;
    handle.OnPrintOut(handle, "Dev %d,port%d EraseBuffer %d \n", u32Val, u32Val2, u32Val3 & 0xff);
    return 0;
}

MI_S32 MI_VIF_DEBUG_ProcMaskVif(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    char *pcVal;
    MI_S32 stS32;
    u32 u32Val2;
    MI_VIF_IMPL_ModRes_t *pVal;

    MI_BUG_ON(576, !handle.OnPrintOut);
    if (argc < 3)
    {
        handle.OnPrintOut(handle, "debug mask vif, argc %d < 3\n", (u32)argc);
    }
    else
    {
        pVal = (*g_pstVifModDbgParam)->pstVifModRes;
        u32Val = CamOsStrtoul((char *)argv[1], (char **)0, 10);
        pcVal = (char *)CamOsStrtoul((char *)argv[2], (char **)0, 10);
        u32Val2 = (u32)pcVal & 0xff;
        if (u32Val2 == 0)
        {
            pVal->stGroupRes[0].stDevRes[0].bNeedVifUnmask = 0x01;
        }
        handle.OnPrintOut(handle, "Dev %d, set mask %d \n", u32Val, u32Val2);
        if ((*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DRVCFG_InputStream == NULL)
        {
            DBG_ERR(599, "GET_VIF_CallBack()->OnVIF_DRVCFG_InputMask has not been registered\n");
            return 0x1f;
        }
        stS32 = (*(*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DRVCFG_InputStream)(u32Val, u32Val2 == 0, 0x01);
        if (stS32 == 0)
        {
            return 0;
        }
        DBG_WRN(605, "vif DEV %d, mask %d fail\n", u32Val, u32Val2);
    }
    return 0;
}

MI_S32 MI_VIF_DEBUG_ProcEnVifPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VIF_IMPL_ProcfsOps_t *pstOps;
    MI_U32 u32DevId;
    MI_U32 u32PortId;
    MI_BOOL bEnable;

    MI_BUG_ON(615, !handle.OnPrintOut);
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
            DBG_ERR(635, "GET_VIF_CallBack()->OnVIF_IMPL_EnableOutputPort has not been registered\n");
            return E_MI_ERR_FAILED;
        }
        pstOps->OnVIF_IMPL_EnableOutputPort(u32DevId, u32PortId);
    }
    else
    {
        if (!pstOps->OnVIF_IMPL_DisableOutputPort)
        {
            DBG_ERR(644, "GET_VIF_CallBack()->OnVIF_IMPL_DisableOutputPort has not been registered\n");
            return E_MI_ERR_FAILED;
        }
        pstOps->OnVIF_IMPL_DisableOutputPort(u32DevId, u32PortId);
    }
    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_ProcCfgVifPort(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 stS32;
    u32 u32Val;
    u32 u32Val2;
    u32 u32Val3;
    MI_VIF_OutputPortAttr_t stVIFOutputPortAttr;

    CamOsMemset(&stVIFOutputPortAttr, 0, 0x18);
    MI_BUG_ON(660, !handle.OnPrintOut);
    if (argc < 11)
    {
        handle.OnPrintOut(handle, "debug cfg vif port, argc %d < %d\n", (u32)argc, 11);
    next:
        stS32 = 0;
    }
    else
    {
        u32Val = CamOsStrtoul((char *)argv[1], (char **)0, 10);
        u32Val2 = CamOsStrtoul((char *)argv[2], (char **)0, 10);
        u32Val3 = CamOsStrtoul((char *)argv[3], (char **)0, 10);
        stVIFOutputPortAttr.stCapRect.u16X = (MI_U16)u32Val3;
        u32Val3 = CamOsStrtoul((char *)argv[4], (char **)0, 10);
        stVIFOutputPortAttr.stCapRect.u16Y = (MI_U16)u32Val3;
        u32Val3 = CamOsStrtoul((char *)argv[5], (char **)0, 10);
        stVIFOutputPortAttr.stCapRect.u16Width = (MI_U16)u32Val3;
        u32Val3 = CamOsStrtoul((char *)argv[6], (char **)0, 10);
        stVIFOutputPortAttr.stCapRect.u16Height = (MI_U16)u32Val3;
        u32Val3 = CamOsStrtoul((char *)argv[7], (char **)0, 10);
        stVIFOutputPortAttr.stDestSize.u16Width = (MI_U16)u32Val3;
        u32Val3 = CamOsStrtoul((char *)argv[8], (char **)0, 10);
        stVIFOutputPortAttr.stDestSize.u16Height = (MI_U16)u32Val3;
        stVIFOutputPortAttr.ePixFormat = CamOsStrtoul((char *)argv[9], (char **)0, 10);
        stVIFOutputPortAttr.eCompressMode = CamOsStrtoul((char *)argv[10], (char **)0, 10);
        handle.OnPrintOut(handle, "Dev %d,port %d crop(%d,%d,%d,%d),dest(%d,%d) pixel %d compress %d\n", u32Val, u32Val2, (u32)stVIFOutputPortAttr.stCapRect.u16X, (u32)stVIFOutputPortAttr.stCapRect.u16Y, (u32)stVIFOutputPortAttr.stCapRect.u16Width, (u32)stVIFOutputPortAttr.stCapRect.u16Height, (u32)stVIFOutputPortAttr.stDestSize.u16Width, (u32)stVIFOutputPortAttr.stDestSize.u16Height, stVIFOutputPortAttr.ePixFormat, stVIFOutputPortAttr.eCompressMode);
        if ((*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_IMPL_DisableOutputPort == NULL)
        {
            DBG_ERR(690, "GET_VIF_CallBack()->OnVIF_IMPL_DisableOutputPort has not been registered\n");
        }
        else
        {
            (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_IMPL_DisableOutputPort(u32Val, u32Val2);
            if ((*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_IMPL_SetOutputPortAttr == NULL)
            {
                DBG_ERR(697, "GET_VIF_CallBack()->OnVIF_IMPL_SetOutputPortAttr has not been registered\n");
            }
            else
            {
                (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_IMPL_SetOutputPortAttr(u32Val, u32Val2, &stVIFOutputPortAttr);
                if ((*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_IMPL_EnableOutputPort != NULL)
                {
                    (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_IMPL_EnableOutputPort(u32Val, u32Val2);
                    goto next;
                }
                DBG_ERR(704, "GET_VIF_CallBack()->OnVIF_IMPL_EnableOutputPort has not been registered\n");
            }
        }
        stS32 = 0x1f;
    }
    return stS32;
}

MI_S32 MI_VIF_DEBUG_ProcHwReset(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 stS32;
    u32 u32Val;
    MI_VIF_IMPL_DevRes_t *pVal;

    MI_BUG_ON(717, !handle.OnPrintOut);
    if (argc < 2)
    {
        handle.OnPrintOut(handle, "debug vif Hw reset, argc %d < 3\n", (u32)argc);
    next:
        stS32 = 0;
    }
    else
    {
        u32Val = CamOsStrtoul((char *)argv[1], (char **)0, 10);
        pVal = (*g_pstVifModDbgParam)->pstVifModRes->stGroupRes[u32Val >> 2].stDevRes +
               (int)(u32Val & 3);
        if ((*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_IMPL_LockDev == NULL)
        {
            DBG_ERR(731, "GET_VIF_CallBack()->OnVIF_IMPL_LockDev has not been registered\n");
        }
        else
        {
            (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_IMPL_LockDev(pVal);
            handle.OnPrintOut(handle, "Dev %d, set reset pos %u \n", u32Val, 0xff);
            if ((*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DEBUG_HWReset == NULL)
            {
                DBG_ERR(737, "GET_VIF_CallBack()->OnVIF_DRVCFG_DevReset has not been registered\n");
            }
            else
            {
                (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DEBUG_HWReset(u32Val);
            }
            if ((*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_IMPL_UnLockDev != NULL)
            {
                (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_IMPL_UnLockDev(pVal);
                goto next;
            }
            DBG_ERR(744, "GET_VIF_CallBack()->OnVIF_IMPL_UnLockDev has not been registered\n");
        }
        stS32 = 0x1f;
    }
    return stS32;
}




MI_S32 MI_VIF_DEBUG_ProcSetFpsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    u32 u32Val2;
    u32 u32Val3;
    u32 u32Val4;
    char *pcVal;
    MI_VIF_IMPL_ModRes_t *pVal;

    MI_BUG_ON(757, !handle.OnPrintOut);
    if (argc < 5)
    {
        handle.OnPrintOut(handle, "debug setfpsth, argc %d < 5\n", (u32)argc);
    }
    else
    {
        u32Val = CamOsStrtoul((char *)argv[1], (char **)0, 10);
        u32Val2 = CamOsStrtoul((char *)argv[2], (char **)0, 10);
        u32Val3 = CamOsStrtoul((char *)argv[3], (char **)0, 10);
        u32Val4 = CamOsStrtoul((char *)argv[4], (char **)0, 10);
        pVal = (*g_pstVifModDbgParam)->pstVifModRes;
        pcVal = (char *)(u32Val2 * 0x1c0 + (u32Val >> 2) * 0x5950);
        *(s16 *)(pcVal + (int)&pVal->stGroupRes[0].stDevRes[u32Val & 3].stPortRes[0].stPortDbgInfo.u16FpsTh) = (s16)u32Val3;
        *(s16 *)(pcVal + (int)&pVal->stGroupRes[0].stDevRes[u32Val & 3].stPortRes[0].stPortDbgInfo.u16FpsFloatTh) = (s16)u32Val4;
        handle.OnPrintOut(handle, "Dev %d, port %d set FpsTh %u FpsFloatTh %u\n", u32Val, u32Val2, u32Val3 & 0xffff, u32Val4 & 0xffff);
    }
    return 0;
}

MI_S32 MI_VIF_DEBUG_ProcSetPtsThreshold(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VIF_IMPL_PortDbgInfo_t *pstDbgInfo;
    MI_U32 u32DevId;
    MI_U32 u32PortId;
    MI_U32 u32Min;
    MI_U32 u32Max;

    MI_BUG_ON(790, !handle.OnPrintOut);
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

    MI_BUG_ON(850, !handle.OnPrintOut);
    if (argc < 4)
    {
        handle.OnPrintOut(handle, "debug set CRC enable, argc %d < 4\n", (u32)argc);
    }
    else
    {
        u32Val = CamOsStrtoul((char *)argv[1], (char **)0, 10);
        u32Val2 = CamOsStrtoul((char *)argv[2], (char **)0, 10);
        u32Val3 = CamOsStrtoul((char *)argv[3], (char **)0, 10);
        (*g_pstVifModDbgParam)->pstVifModRes->pstModuleCtlAttr->stGroupCtlAttr[u32Val >> 2].stDevCtlAttr[(int)(u32Val & 3)].stPortCtlAttr[u32Val2].bCrcEnable = (MI_BOOL)u32Val3;
        handle.OnPrintOut(handle, "Dev %d, port %d, set CRC enable %d \n", u32Val, u32Val2, u32Val3 & 0xff);
    }
    return 0;
}

MI_S32 MI_VIF_DEBUG_ProcSetDevDebugLv(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    char *pcVal;

    if (argc < 3)
    {
        handle.OnPrintOut(handle, "set dev debuglv, argc %d < 3\n", argc);
    }
    else
    {
        u32Val = CamOsStrtoul((char *)argv[1], (char **)0, 10);
        pcVal = (char *)CamOsStrtoul((char *)argv[2], (char **)0, 10);
        (*g_pstVifModDbgParam)->pstVifModRes->pstModuleCtlAttr->stGroupCtlAttr[u32Val >> 2].stDevCtlAttr[u32Val & 3].u32DevDebugLevel = (MI_U32)pcVal;
        handle.OnPrintOut(handle, "Dev %u, set debuglv %u \n", u32Val, pcVal);
    }
    return 0;
}

MI_S32 MI_VIF_DEBUG_ProcDataGen(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    u32 u32Val;
    char *pcVal;

    MI_BUG_ON(976, !handle.OnPrintOut);
    if (argc < 2)
    {
        handle.OnPrintOut(handle, "debug set datagen, argc %d < 9\n", (u32)argc);
    }
    else
    {
        u32Val = CamOsStrtoul((char *)argv[1], (char **)0, 10);
        pcVal = (char *)CamOsStrtoul((char *)argv[2], (char **)0, 10);
        handle.OnPrintOut(handle, "Group %d, datagen bEn %d \n", u32Val, (u32)pcVal & 0xff);
        if ((*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DRVCFG_Datagen == NULL)
        {
            DBG_ERR(992, "GET_VIF_CallBack()->OnVIF_DRVCFG_Datagen has not been registered\n");
            return 0x1f;
        }
        (*(*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DRVCFG_Datagen)(u32Val, (MI_BOOL)pcVal);
    }
    return 0;
}

MI_S32 MI_VIF_DEBUG_ProcChangeBuf(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_S32 stS32;
    u32 u32Val;
    u32 u32Val2;
    char *pcVal;
    char *pcVal2;
    void *pVal;
    u32 u32Val3;
    MI_VIF_IMPL_ModRes_t *pVal2;
    MI_VIF_IMPL_ModuleCtlAttr_t *pVal3;
    MI_VIF_IMPL_DevRes_t *pVal4;
    u32 u32Val4;
    u32 u32Val5;
    u32 u32Val6;

    pVal = handle.file;
    u32Val3 = (u32)argc;
    MI_BUG_ON(1011, !handle.OnPrintOut);
    if (u32Val3 < 4)
    {
        handle.OnPrintOut(handle, "debug set Change buf, argc %d < 3\n", u32Val3);
    next:
        stS32 = 0;
    }
    else
    {
        u32Val = CamOsStrtoul((char *)argv[1], (char **)0, 10);
        u32Val2 = CamOsStrtoul((char *)argv[2], (char **)0, 10);
        u32Val4 = u32Val & 3;
        u32Val5 = u32Val >> 2;
        pcVal = (char *)CamOsStrtoul((char *)argv[3], (char **)0, 10);
        pVal2 = (*g_pstVifModDbgParam)->pstVifModRes;
        pVal4 = pVal2->stGroupRes[u32Val5].stDevRes + u32Val4;
        if (u32Val3 == 4)
        {
            u32Val6 = 0;
            pcVal2 = pcVal;
        }
        else
        {
            pVal3 = pVal2->pstModuleCtlAttr;
            pcVal2 = (char *)CamOsStrtoul((char *)argv[4], (char **)0, 10);
            u32Val6 = (u32)pcVal2 & 0xff;
            handle.OnPrintOut(handle, "Dev %d, Port %d, set dump Change buf\n", u32Val, u32Val2);
            if (u32Val3 != 5)
            {
                pcVal2 = (char *)CamOsStrtoul((char *)argv[5], (char **)0, 10);
                pVal3->stGroupCtlAttr[u32Val5].stDevCtlAttr[u32Val4].stPortCtlAttr[u32Val2].u8ChangeBufMode = (MI_U8)pcVal2;
                handle.OnPrintOut(handle, "Dev %d, Port %d, set Change buf mode:%d \n", u32Val, u32Val2, pcVal2);
            }
        }
        if ((*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_IMPL_LockDev == NULL)
        {
            DBG_ERR(1043, "GET_VIF_CallBack()->OnVIF_IMPL_LockDev has not been registered\n");
        }
        else
        {
            (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_IMPL_LockDev(pVal4);
            pVal2->stGroupRes[u32Val5].stDevRes[u32Val4].stPortRes[u32Val2].stPortDbgInfo.u32ChangeBufCnt = (MI_U32)pcVal;
            if (u32Val6 == 1)
            {
                pVal2->stGroupRes[u32Val5].stDevRes[u32Val4].stPortRes[u32Val2].stPortDbgInfo.u32DumpCnt = (MI_U32)pcVal;
            }
            if ((*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_IMPL_UnLockDev != NULL)
            {
                (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_IMPL_UnLockDev(pVal4);
                handle.OnPrintOut(handle, "Dev %d, Port %d, set Change buf cnt:%d \n", u32Val, u32Val2, pcVal);
                goto next;
            }
            DBG_ERR(1052, "GET_VIF_CallBack()->OnVIF_IMPL_UnLockDev has not been registered\n");
        }
        stS32 = 0x1f;
    }
    return stS32;
}


MI_S32 MI_VIF_DEBUG_ProcPatternGen(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    MI_VIF_IMPL_ModRes_t *pstModRes;
    MI_VIF_IMPL_ProcfsOps_t *pstOps;
    MI_VIF_IMPL_DevRes_t *pstDev;
    DRV_VIF_PatGenCfg_t stPatGen;
    MI_U32 u32GroupId;
    MI_U32 i;

    MI_BUG_ON(905, !handle.OnPrintOut);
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
        DBG_ERR(935, "GET_VIF_CallBack()->OnVIF_DRVCFG_InputStream has not been registered\n");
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
        DBG_ERR(951, "GET_VIF_CallBack()->OnVIF_DRVCFG_PatGen has not been registered\n");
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

MI_S32 MI_VIF_DEBUG_TRANS_PixelToString(MI_SYS_PixelFormat_e ePixel, MI_U8 *pu8Str)
{
    static const char *const apcBayer[] = {"RG", "GR", "BG", "GB", "R0", "G0", "B0", "G1", "G2", "I0", "G3", "I1"};
    static const char *const apcPrec[] = {"8BPP", "10BPP", "12BPP", "14BPP", "16BPP"};
    const char *pcName;
    const char *pcPrec;
    MI_U32 u32Bayer;

    switch (ePixel)
    {
        case E_MI_SYS_PIXEL_FRAME_YUV422_YUYV:
            pcName = "YUV422YUYV";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_UYVY:
            pcName = "YUV422UYVY";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_YVYU:
            pcName = "YUV422YVYU";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV422_VYUY:
            pcName = "YUV422VYUY";
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB8888:
            pcName = "ARGB8888";
            break;
        case E_MI_SYS_PIXEL_FRAME_ABGR8888:
            pcName = "ABGR8888";
            break;
        case E_MI_SYS_PIXEL_FRAME_BGRA8888:
            pcName = "BGRA8888";
            break;
        case E_MI_SYS_PIXEL_FRAME_RGB565:
            pcName = "RGB565";
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB1555:
            pcName = "ARGB1555";
            break;
        case E_MI_SYS_PIXEL_FRAME_ARGB4444:
            pcName = "ARGB4444";
            break;
        case E_MI_SYS_PIXEL_FRAME_I2:
            pcName = "I2";
            break;
        case E_MI_SYS_PIXEL_FRAME_I4:
            pcName = "I4";
            break;
        case E_MI_SYS_PIXEL_FRAME_I8:
            pcName = "I8";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_422:
            pcName = "YUV422SP";
            break;
        case E_MI_SYS_PIXEL_FRAME_YUV_SEMIPLANAR_420:
            pcName = "YUV420SP";
            break;
        case E_MI_SYS_PIXEL_FRAME_FORMAT_MAX:
            pcName = "MAX";
            break;
        default:
            u32Bayer = ePixel - E_MI_SYS_PIXEL_FRAME_RGB_BAYER_BASE;
            if (u32Bayer < 60)
            {
                pcPrec = apcPrec[u32Bayer / 12];
            }
            else
            {
                pcPrec = u32Bayer < 72 ? "MAX" : "ERROR";
            }
            CamOsSprintf((char *)pu8Str, "%s_%s", apcBayer[u32Bayer % 12], pcPrec);
            return MI_SUCCESS;
    }
    CamOsSprintf((char *)pu8Str, "%s", pcName);
    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_OnDumpDevAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_VIF_IMPL_InputNode_t *pstInput;
    MI_VIF_IMPL_ChnNode_t *pstChn;
    MI_VIF_IMPL_GroupRes_t *pstGroup;
    MI_VIF_IMPL_DevRes_t *pstDev;
    MI_U8 au8Pixel[128];
    MI_U32 i;

    CamOsMemset(au8Pixel, 0, sizeof(au8Pixel));
    MI_BUG_ON(130, !handle.OnPrintOut);
    handle.OnPrintOut(handle, "\n----------------------------------dump Group Attr--------------------------------------------------\n");
    handle.OnPrintOut(handle, "%9s%6s%6s%11s%9s%5s\n", "Group", "input", "Intf", "Work", "Clkedge", "Hdr");
    for (i = 0; i < MI_VIF_GROUP_NUM_MAX; i++)
    {
        pstGroup = &(*g_pstVifModDbgParam)->pstVifModRes->stGroupRes[i];
        if (pstGroup->bCreate != TRUE)
        {
            continue;
        }
        CAM_OS_LIST_FOR_EACH_ENTRY_REVERSE(pstInput, &pstGroup->stDrvInputListHead, stInputListNode)
        {
            handle.OnPrintOut(handle, "%9d", i);
            handle.OnPrintOut(handle, "%6d", pstInput->stDrvInputRes->u32InputId);
            handle.OnPrintOut(handle, "%6s", _MI_VIF_DEBUG_IntfModeName(pstGroup->stGroupAttr.eIntfMode));
            handle.OnPrintOut(handle, "%11s", _MI_VIF_DEBUG_WorkModeName(pstGroup->stGroupAttr.eWorkMode));
            handle.OnPrintOut(handle, "%9d", pstGroup->stGroupAttr.eClkEdge);
            handle.OnPrintOut(handle, "%5d\n", pstGroup->stGroupAttr.eHDRType);
        }
    }
    handle.OnPrintOut(handle, "\n----------------------------------dump Dev Attr--------------------------------------------------\n");
    handle.OnPrintOut(handle, "%5s%5s%7s%8s%8s%7s%21s%12s%8s\n", "Dev", "Chn", "FsCnt", "FsInt", "Active", "FdCnt", "incrop", "infmt", "capsel");
    for (i = 0; i < MI_VIF_DEV_NUM_MAX; i++)
    {
        pstDev = &(*g_pstVifModDbgParam)->pstVifModRes->stGroupRes[i / 4].stDevRes[i % 4];
        if (!pstDev->bEnable)
        {
            continue;
        }
        CAM_OS_LIST_FOR_EACH_ENTRY_REVERSE(pstChn, &pstDev->stDrvChnListHead, stChnListNode)
        {
            MI_VIF_DEBUG_TRANS_PixelToString(pstDev->stDevAttr.eInputPixel, au8Pixel);
            handle.OnPrintOut(handle, "%5d", i);
            handle.OnPrintOut(handle, "%5d", pstChn->stDrvChnRes->u32ChnId);
            handle.OnPrintOut(handle, "%7d", pstChn->stDrvChnRes->u32FramestartNum);
            handle.OnPrintOut(handle, "%8d", pstChn->stDrvChnRes->u32FSInterval);
            handle.OnPrintOut(handle, "%8d", pstChn->stDrvChnRes->u32FrameActive);
            handle.OnPrintOut(handle, "%7d", pstChn->stDrvChnRes->u32FramedoneNum);
            handle.OnPrintOut(handle, "(%4d,%4d,%4d,%4d)", pstDev->stDevAttr.stInputRect.u16X, pstDev->stDevAttr.stInputRect.u16Y, pstDev->stDevAttr.stInputRect.u16Width, pstDev->stDevAttr.stInputRect.u16Height);
            handle.OnPrintOut(handle, "%12s", au8Pixel);
            handle.OnPrintOut(handle, "%8d\n", pstDev->stDevAttr.eField);
        }
    }
    handle.OnPrintOut(handle, "%5s%10s%8s%8s%10s%9s%9s\n", "Dev", "AsyncCnt", "EnqCnt", "BarCnt", "CheckCnt", "DequCnt", "DropCnt");
    for (i = 0; i < MI_VIF_DEV_NUM_MAX; i++)
    {
        pstDev = &(*g_pstVifModDbgParam)->pstVifModRes->stGroupRes[i / 4].stDevRes[i % 4];
        if (!pstDev->bEnable)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%5d", i);
        handle.OnPrintOut(handle, "%10d", pstDev->u32AsyncOutPutTaskCnt);
        handle.OnPrintOut(handle, "%8d", pstDev->u32EnqueCnt);
        handle.OnPrintOut(handle, "%8d", pstDev->u32BarrierCnt);
        handle.OnPrintOut(handle, "%10d", pstDev->u32CheckCnt);
        handle.OnPrintOut(handle, "%9d", pstDev->u32DequeCnt);
        handle.OnPrintOut(handle, "%9d\n", pstDev->u32DropTaskCnt);
    }
    return MI_SUCCESS;
}

MI_S32 MI_VIF_DEBUG_OnDumpOutPortAttr(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, void *pUsrData)
{
    MI_VIF_IMPL_OutputNode_t *pstOutput;
    MI_VIF_IMPL_DevRes_t *pstDev;
    MI_VIF_IMPL_PortRes_t *pstPort;
    MI_VIF_IMPL_PortCtlAttr_t *pstCtl;
    DRV_VIF_OutputStat_t stStat;
    MI_U8 aau8Pixel[MI_VIF_DEV_NUM_MAX][20];
    MI_U32 u32OutputId;
    MI_U32 i;

    CamOsMemset(aau8Pixel, 0, sizeof(aau8Pixel));
    MI_BUG_ON(278, !handle.OnPrintOut);
    handle.OnPrintOut(handle, "\n-------------------------------------dump outport attr-----------------------------------------------\n");
    handle.OnPrintOut(handle, "%5s%6s%8s%8s%8s%8s%10s%7s%7s\n", "Dev", "Port", "Ouptput", "FsNum", "FsInt", "LCNum", "DoneNum", "Dvcnt", "Oscnt");
    for (i = 0; i < MI_VIF_DEV_NUM_MAX; i++)
    {
        pstDev = &(*g_pstVifModDbgParam)->pstVifModRes->stGroupRes[i / 4].stDevRes[i % 4];
        if (pstDev->stPortRes[0].bEnable != TRUE)
        {
            continue;
        }
        CAM_OS_LIST_FOR_EACH_ENTRY_REVERSE(pstOutput, &pstDev->stPortRes[0].stDrvOutputListHead, stOutputListNode)
        {
            handle.OnPrintOut(handle, "%5d%6d%8d", pstDev->u8DevId, 0, pstOutput->stDrvOutputRes->u32OutputId);
            handle.OnPrintOut(handle, "%8d", pstOutput->stDrvOutputRes->u32EventCnt[0]);
            handle.OnPrintOut(handle, "%8d", pstOutput->stDrvOutputRes->u32FSInterval);
            handle.OnPrintOut(handle, "%8d", pstOutput->stDrvOutputRes->u32EventCnt[2]);
            handle.OnPrintOut(handle, "%10d", pstOutput->stDrvOutputRes->u32EventCnt[1]);
            handle.OnPrintOut(handle, "%7d", pstOutput->stDrvOutputRes->u32EventCnt[4]);
            handle.OnPrintOut(handle, "%7d", pstOutput->stDrvOutputRes->u32EventCnt[3]);
            handle.OnPrintOut(handle, "\n");
        }
    }
    handle.OnPrintOut(handle, "\n%5s%6s%15s%11s%10s%6s%5s%6s%15s%10s%10s%11s%14s%5s\n", "Dev", "Port", "Cap_size", "Dest_size", "Fmt", "Rate", "CRC", "Atom", "MetaInfo", "OutCount", "Addr0Cnt", "FailCount", "EnqFailCount", "Fps");
    for (i = 0; i < MI_VIF_DEV_NUM_MAX; i++)
    {
        pstDev = &(*g_pstVifModDbgParam)->pstVifModRes->stGroupRes[i / 4].stDevRes[i % 4];
        pstCtl = &(*g_pstVifModDbgParam)->pstVifModRes->pstModuleCtlAttr->stGroupCtlAttr[i / 4].stDevCtlAttr[i % 4].stPortCtlAttr[0];
        pstPort = &pstDev->stPortRes[0];
        if (pstPort->bEnable != TRUE)
        {
            continue;
        }
        handle.OnPrintOut(handle, "%5d%6d", pstDev->u8DevId, 0);
        handle.OnPrintOut(handle, "(%u,%u,%4u,%4u)", pstPort->stOutputPortAttr.stCapRect.u16X, pstPort->stOutputPortAttr.stCapRect.u16Y, pstPort->stOutputPortAttr.stCapRect.u16Width, pstPort->stOutputPortAttr.stCapRect.u16Height);
        handle.OnPrintOut(handle, "(%4u,%4u)", pstPort->stOutputPortAttr.stDestSize.u16Width, pstPort->stOutputPortAttr.stDestSize.u16Height);
        MI_VIF_DEBUG_TRANS_PixelToString(pstPort->stOutputPortAttr.ePixFormat, aau8Pixel[i]);
        handle.OnPrintOut(handle, "%10s", aau8Pixel[i]);
        handle.OnPrintOut(handle, "%6d", pstPort->stOutputPortAttr.eFrameRate);
        handle.OnPrintOut(handle, "%5d", pstCtl->bCrcEnable);
        handle.OnPrintOut(handle, "%6d", CamOsAtomicRead(&pstPort->stAtomTask));
        handle.OnPrintOut(handle, "%15llx", pstPort->u64MetaInfo);
        handle.OnPrintOut(handle, "%10u", pstPort->stPortDbgInfo.u32FinishCnt);
        handle.OnPrintOut(handle, "%10llu", pstPort->u64Addr0Cnt);
        handle.OnPrintOut(handle, "%11u", pstPort->stPortDbgInfo.u32GetFailCount);
        handle.OnPrintOut(handle, "%14u", pstPort->stPortDbgInfo.u32EnqFailCount);
        handle.OnPrintOut(handle, "%6d.%02d\n", pstPort->stPortDbgInfo.u16PortFps, pstPort->stPortDbgInfo.u16FloatFps);
    }
    handle.OnPrintOut(handle, "\n%5s%6s%6s%12s%12s%12s%11s%11s\n", "Dev", "Port", "Output", "Recv_size", "Out_size", "SubOut_size", "FifoDepth", "WInactive");
    for (i = 0; i < MI_VIF_DEV_NUM_MAX; i++)
    {
        pstDev = &(*g_pstVifModDbgParam)->pstVifModRes->stGroupRes[i / 4].stDevRes[i % 4];
        pstPort = &pstDev->stPortRes[0];
        if (CAM_OS_LIST_EMPTY(&pstPort->stDrvOutputListHead))
        {
            continue;
        }
        pstOutput = CAM_OS_LIST_FIRST_ENTRY(&pstPort->stDrvOutputListHead, MI_VIF_IMPL_OutputNode_t, stOutputListNode);
        if (!pstOutput || !pstOutput->stDrvOutputRes || pstPort->bEnable != TRUE)
        {
            continue;
        }
        CamOsMemset(&stStat, 0, sizeof(stStat));
        u32OutputId = pstOutput->stDrvOutputRes->u32OutputId;
        if (u32OutputId >= 5)
        {
            continue;
        }
        if (!(*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DRVCFG_PortStatQuery)
        {
            DBG_ERR(381, "GET_VIF_CallBack()->OnVIF_DRVCFG_PortStatQuery has not been registered\n");
            return E_MI_ERR_FAILED;
        }
        (*g_pstVifModDbgParam)->pstVifProcfsOps->OnVIF_DRVCFG_PortStatQuery(u32OutputId, 0, &stStat);
        handle.OnPrintOut(handle, "%5d%6d%6d", pstDev->u8DevId, 0, pstOutput->stDrvOutputRes->u32OutputId);
        handle.OnPrintOut(handle, "(%4u,%4u) ", stStat.nReceiveWidth, stStat.nReceiveHeight);
        handle.OnPrintOut(handle, "(%4u,%4u) ", stStat.nOutputWidth, stStat.nOutputHeight);
        handle.OnPrintOut(handle, "(%4u,%4u) ", stStat.nSubOutputWidth, stStat.nSubOutputHeight);
        handle.OnPrintOut(handle, "%11u", stStat.u8WdmaActive);
        handle.OnPrintOut(handle, "%11u", stStat.u8ValidCnt);
        handle.OnPrintOut(handle, "\n");
    }
    return MI_SUCCESS;
}




MI_S32 MI_VIF_DEBUG_OnHelp(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u8DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{

    MI_BUG_ON(410, !handle.OnPrintOut);
    handle.OnPrintOut(handle, "\r\n dump        \t[devid portid /path cnt DumpDrop];\n");
    handle.OnPrintOut(handle, "\r\n initatom    \t[devid InitAtom];\n");
    handle.OnPrintOut(handle, "\r\n erasebuffer \t[devid portid bEraseBuffer];\n");
    handle.OnPrintOut(handle, "\r\n devmask     \t[devid bMask];\n");
    handle.OnPrintOut(handle, "\r\n enport      \t[devid portid bEn];\n");
    handle.OnPrintOut(handle, "\r\n cfgport     \t[devid portid crop(x,y,width,height) dest(width,height) pixel];\n");
    handle.OnPrintOut(handle, "\r\n resethw     \t[devid eResetType(0:FIFO 1:wdma 2:AFIFO_WDMA_GROUP 3:FIFO_WDMA_DEV)];\n");
    handle.OnPrintOut(handle, "\r\n fpsth     \t[devid portid FpsTh FpsFloatTh];\n");
    handle.OnPrintOut(handle, "\r\n ptsth     \t[devid portid ptsmax ptsmin];\n");
    handle.OnPrintOut(handle, "\r\n fifofull  \t[devid cnt];\n");
    handle.OnPrintOut(handle, "\r\n crc       \t[devid enable];\n");
    handle.OnPrintOut(handle, "\r\n patgen    \t[grouid w h fps fmt chn fieldEn En];\n");
    handle.OnPrintOut(handle, "\r\n datagen    \t[grouid En];\n");
    handle.OnPrintOut(handle, "\r\n forcedeque  \t[devid portid curwrite validcnt wdmainactive], curwrite !=0, will use validcnt/wdmainactive param;\n");
    handle.OnPrintOut(handle, "\r\n debuglv    \t[devid level] buffer debug(1), check_loop(2), check_isr(4), check_flow(8), check_latency(0x80);\n");
    handle.OnPrintOut(handle, "\r\n changebuf  \t[devid portid changecnt (bdump, mode) ];once(0), once_vfs_pps(1), constant(2), constant_vfs_pps(3) \n");
    return 0;
}

MI_S32 MI_VIF_DEBUG_ProcOnExecCmd(MI_SYS_DEBUG_HANDLE_t handle, MI_U8 u32DevId, MI_U8 argc, MI_U8 **argv, void *pUsrData)
{
    s32 sts32;
    char *str2;
    mi_sys_ModuleDevProcDbgFsCmd_t *pVal;
    int s32Val;
    MI_U8 *str;

    pVal = g_astVifDbgFsCmds;
    s32Val = 0;
    do
    {
        if (pVal->fpExecCmd != NULL)
        {
            str = *argv;
            str2 = pVal->pu8Cmd;
            sts32 = CamOsStrlen((char *)str);
            sts32 = CamOsStrncmp((char *)str, str2, sts32 + 1);
            if (sts32 == 0)
            {
                (*pVal->fpExecCmd)(handle, u32DevId, argc, argv, pUsrData);
                return 0;
            }
        }
        s32Val++;
        pVal++;
    } while (s32Val != 15);
    DBG_ERR(1097, "no parsed cmd\n");
    MI_VIF_DEBUG_OnHelp(handle, u32DevId, argc, argv, pUsrData);
    return 0;
}

void MI_DEBUG_VIF_Init(void)
{
    mi_sys_ModuleDevProcfsOps_t *pRegFunc;
    MI_S32 stS32;

    pRegFunc = CamOsMemAlloc(0x20);
    if (pRegFunc == (mi_sys_ModuleDevProcfsOps_t *)0)
    {
        DBG_ERR(1112, "fail to alloc mem\n");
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
        stS32 = MI_SYS_Proc_Debug_Register(E_MI_MODULE_ID_VIF, pRegFunc, (void ***)&g_pstVifModDbgParam);
        if (stS32 == 0)
        {
            CamOsMemRelease(pRegFunc);
            if (g_pstVifModDbgParam != (MI_VIF_IMPL_ModDbgParams_t **)0)
            {
                CamOsPrintf("mi vif debug init success\n");
                return;
            }
            DBG_ERR(1149, "vif debug param set fail\n");
        }
        else
        {
            CamOsMemRelease(pRegFunc);
            DBG_ERR(1142, "vif debug ops register fail\n");
        }
    }
    return;
}

void MI_DEBUG_VIF_DeInit(void)
{
    MI_SYS_Proc_Debug_UnRegister(E_MI_MODULE_ID_VIF);
    CamOsPrintf("mi vif debug deinit success\n");
    return;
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

    MI_BUG_ON(445, !handle.OnPrintOut);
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

static const char *_MI_VIF_DEBUG_IntfModeName(MI_VIF_IntfMode_e eIntfMode)
{
    switch (eIntfMode)
    {
        case E_MI_VIF_MODE_BT656:
            return "BT656";
        case E_MI_VIF_MODE_DIGITAL_CAMERA:
            return "DIG_CAM";
        case E_MI_VIF_MODE_BT1120_STANDARD:
            return "BT1120_ST";
        case E_MI_VIF_MODE_BT1120_INTERLEAVED:
            return "BT1120_INTE";
        case E_MI_VIF_MODE_MIPI:
            return "MIPI";
        case E_MI_VIF_MODE_LVDS:
            return "LVDS";
        case E_MI_VIF_MODE_MAX:
            return "MAX";
        default:
            return "ERROR";
    }
}

static const char *_MI_VIF_DEBUG_WorkModeName(MI_VIF_WorkMode_e eWorkMode)
{
    switch (eWorkMode)
    {
        case E_MI_VIF_WORK_MODE_1MULTIPLEX:
            return "1MULTIPLEX";
        case E_MI_VIF_WORK_MODE_2MULTIPLEX:
            return "2MULTIPLEX";
        case E_MI_VIF_WORK_MODE_4MULTIPLEX:
            return "4MULTIPLEX";
        case E_MI_VIF_WORK_MODE_MAX:
            return "MAX";
        default:
            return "ERROR";
    }
}
