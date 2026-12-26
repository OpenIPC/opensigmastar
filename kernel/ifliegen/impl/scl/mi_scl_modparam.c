#include <linux/errno.h>
#include "cam_os_wrapper.h"
#include "cam_os_util_list.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_print.h"
#include "mhal_common.h"
#include "mi_sys_datatype.h"
#include "mi_scl_datatype.h"
#include "mhal_cmdq.h"
#include "mi_sys_internal_rel.h"
#include "mi_sys_internal.h"
#include "mi_common_modparam.h"
#include "mi_rgn_datatype_internal.h"
#include "mi_rgn_internal.h"
#include "hal_scl_platform.h"
#include "hal_scl_utility.h"
#include "hal_scl_irq.h"
#include "hal_scl_chip.h"
#include "mi_scl_impl_datatype.h"
#include "mi_scl_impl.h"
#include "mi_scl_trans.h"
#include "mi_scl_check.h"
#include "mi_scl_drvcfg.h"
#include "mi_scl_drvgetcfg.h"
#include "mi_scl_modparam.h"
#include "mi_scl_pass.h"
#include "scl_macros.h"

#define MI_SCL_MODPARAM_PATH_LEN 128

typedef struct MI_SCL_MODPARAM_DevParam_s
{
    MI_U16 u16CpuMaskAffinityArray[MI_SCL_DEV_MAX_NUM];
    MI_U32 u32threadPriorityArray[MI_SCL_DEV_MAX_NUM];
    MI_U32 u32CmdqSizeArray[MI_SCL_DEV_MAX_NUM];
    MI_BOOL bCmdqTimeOutDbgArray[MI_SCL_DEV_MAX_NUM];
    MI_U8 au8Param[162];
    MI_U32 u32PatMode[MI_SCL_DEV_MAX_NUM * 3];
    MI_BOOL bDoubleVsyncDropDbgArray[MI_SCL_DEV_MAX_NUM];
    MI_BOOL bEnable2LVScalingdown[MI_SCL_DEV_MAX_NUM];
} MI_SCL_MODPARAM_DevParam_t;

MI_S32 MI_SCL_MODPARAM_HWSclDbgParamInit(MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr)
{
    MI_S32 s32Ret                                = MI_SUCCESS;
    MI_U8 u8HwSclId                              = 0;
    MI_U32 u32ParamNum                           = MI_SCL_HWSCL_MAX_NUM;
    MI_BOOL bEnableTileModeArray[MI_SCL_HWSCL_MAX_NUM] = {0};
    MI_U16 u16ByteWriteArray[MI_SCL_HWSCL_MAX_NUM];
    MI_U16 u16FilterTypeArray[MI_SCL_HWSCL_MAX_NUM]  = {0};
    MI_U16 u16RingLineCntArray[MI_SCL_HWSCL_MAX_NUM] = {0};
    MI_U16 u16RingMaxWidthArray[MI_SCL_HWSCL_MAX_NUM] = {0};
    MI_BOOL bUp                                  = FALSE;
    MI_U8 *pu8TmptablePath                       = NULL;
    MI_S8 au8KeyName[32];
    MI_U16 u16TblIdx = 0;
    MI_U8 u8TblID    = 0;
    MI_BOOL bTblEn   = FALSE;

    CamOsMemset(bEnableTileModeArray, 0, sizeof(bEnableTileModeArray));
    CamOsMemset(u16ByteWriteArray, 0, sizeof(u16ByteWriteArray));
    CamOsMemset(u16FilterTypeArray, 0, sizeof(u16FilterTypeArray));
    CamOsMemset(u16RingLineCntArray, 0, sizeof(u16RingLineCntArray));
    CamOsMemset(u16RingMaxWidthArray, 0, sizeof(u16RingMaxWidthArray));
    for (u8HwSclId = 0; u8HwSclId < MI_SCL_HWSCL_MAX_NUM; u8HwSclId++)
    {
        u16ByteWriteArray[u8HwSclId]    = 0xffff;
        u16RingLineCntArray[u8HwSclId]  = 0xffff;
        u16RingMaxWidthArray[u8HwSclId] = 0xffff;
    }
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "bEnableTileModeArray", E_MI_MODPARAMTYPE_MI_BOOL, MI_SCL_HWSCL_MAX_NUM, bEnableTileModeArray,
                                &u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "u16ByteWriteArray", E_MI_MODPARAMTYPE_MI_U16, MI_SCL_HWSCL_MAX_NUM, u16ByteWriteArray,
                                &u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "u16FilterTypeArray", E_MI_MODPARAMTYPE_MI_U16, MI_SCL_HWSCL_MAX_NUM, u16FilterTypeArray,
                                &u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "u16RingLineCntArray", E_MI_MODPARAMTYPE_MI_U16, MI_SCL_HWSCL_MAX_NUM, u16RingLineCntArray,
                                &u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "u16RingMaxWidthArray", E_MI_MODPARAMTYPE_MI_U16, MI_SCL_HWSCL_MAX_NUM, u16RingMaxWidthArray,
                                &u32ParamNum);
    pu8TmptablePath = CamOsMemAlloc(MI_SCL_MODPARAM_PATH_LEN);
    for (u8HwSclId = 0; u8HwSclId < MI_SCL_HWSCL_MAX_NUM; u8HwSclId++)
    {
        MI_SCL_IMPL_HWSclDbgAttr_t *pstHWSclDbgAttr = &pstModuleDbgAttr->stHWSclDbgAttr[u8HwSclId];

        if (u16ByteWriteArray[u8HwSclId] == 0xffff)
        {
            pstHWSclDbgAttr->stByteWriteInstall.u8Enable       = 0xff;
            pstHWSclDbgAttr->stByteWriteInstall.u16PixelOffset = 0;
        }
        else if (u16ByteWriteArray[u8HwSclId] == 0)
        {
            pstHWSclDbgAttr->stByteWriteInstall.u8Enable       = FALSE;
            pstHWSclDbgAttr->stByteWriteInstall.u16PixelOffset = 0;
        }
        else
        {
            pstHWSclDbgAttr->stByteWriteInstall.u8Enable       = TRUE;
            pstHWSclDbgAttr->stByteWriteInstall.u16PixelOffset = u16ByteWriteArray[u8HwSclId];
        }
        pstHWSclDbgAttr->bEnableTileMode = bEnableTileModeArray[u8HwSclId];
        pstHWSclDbgAttr->eMhalFilterType = u16FilterTypeArray[u8HwSclId];
        pstHWSclDbgAttr->u16RingLineCnt  = u16RingLineCntArray[u8HwSclId];
        pstHWSclDbgAttr->u16RingMaxWidth = u16RingMaxWidthArray[u8HwSclId];
        if (pu8TmptablePath)
        {
            CamOsSnprintf(au8KeyName, sizeof(au8KeyName), "bHvsp%dUp", u8HwSclId);
            bUp = FALSE;
            MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_SCL", au8KeyName, E_MI_MODPARAMTYPE_MI_BOOL, &bUp);
            pstHWSclDbgAttr->bUp = bUp;
            for (u8TblID = 0; u8TblID < MI_SCL_FILTER_TABLE_NUM; u8TblID++)
            {
                bTblEn = FALSE;
                CamOsSnprintf(au8KeyName, sizeof(au8KeyName), "bHvsp%dTable%dEn", u8HwSclId, u8TblID);
                MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_SCL", au8KeyName, E_MI_MODPARAMTYPE_MI_BOOL, &bTblEn);
                pstHWSclDbgAttr->abTableEn[u8TblID] = bTblEn;
                if (bTblEn != TRUE)
                {
                    continue;
                }
                for (u16TblIdx = 0; u16TblIdx < 2; u16TblIdx++)
                {
                    if (pstHWSclDbgAttr->pu8HVsptablePath[u8TblID][u16TblIdx])
                    {
                        CamOsMemRelease(pstHWSclDbgAttr->pu8HVsptablePath[u8TblID][u16TblIdx]);
                        pstHWSclDbgAttr->pu8HVsptablePath[u8TblID][u16TblIdx] = NULL;
                    }
                    CamOsSnprintf(au8KeyName, sizeof(au8KeyName), "au8Hvsp%dTable%dFilePath%s", u8HwSclId, u8TblID, u16TblIdx ? "V" : "H");
                    pu8TmptablePath[0] = '\0';
                    MI_COMMON_MODPARAM_GETSTRING("E_MI_MODULE_ID_SCL", au8KeyName, MI_SCL_MODPARAM_PATH_LEN, pu8TmptablePath);
                    if (pu8TmptablePath[0])
                    {
                        pstHWSclDbgAttr->pu8HVsptablePath[u8TblID][u16TblIdx] = CamOsMemAlloc(MI_SCL_MODPARAM_PATH_LEN);
                        if (pstHWSclDbgAttr->pu8HVsptablePath[u8TblID][u16TblIdx])
                        {
                            CamOsStrncpy(pstHWSclDbgAttr->pu8HVsptablePath[u8TblID][u16TblIdx], pu8TmptablePath, CamOsStrlen(pu8TmptablePath) + 1);
                        }
                    }
                }
            }
        }
    }
    if (pu8TmptablePath)
    {
        CamOsMemRelease(pu8TmptablePath);
    }

    return s32Ret;
}

MI_S32 MI_SCL_MODPARAM_DevDbgParamInit(MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr)
{
    MI_S32 s32Ret                                   = MI_SUCCESS;
    MI_SCL_DEV devId                                = 0;
    MI_U32 u32ParamNum                              = MI_SCL_DEV_MAX_NUM;
    MI_SCL_MODPARAM_DevParam_t *pstModparamDevparam = NULL;

    pstModparamDevparam = CamOsMemAlloc(sizeof(MI_SCL_MODPARAM_DevParam_t));
    if (!pstModparamDevparam)
    {
        DBG_ERR(225, "pstModparamDevparam ptr alloc fail!\n");
        return s32Ret;
    }
    CamOsMemset(pstModparamDevparam, 0, sizeof(MI_SCL_MODPARAM_DevParam_t));
    for (devId = 0; devId < MI_SCL_DEV_MAX_NUM; devId++)
    {
        pstModparamDevparam->u32threadPriorityArray[devId] = 98;
        pstModparamDevparam->u32CmdqSizeArray[devId]       = 0x16400;
        pstModparamDevparam->bCmdqTimeOutDbgArray[devId]   = TRUE;
        pstModparamDevparam->bEnable2LVScalingdown[devId]  = FALSE;
    }
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "bCmdqTimeOutDbgArray", E_MI_MODPARAMTYPE_MI_BOOL, MI_SCL_DEV_MAX_NUM,
                                pstModparamDevparam->bCmdqTimeOutDbgArray, &u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "u16CpuMaskAffinityArray", E_MI_MODPARAMTYPE_MI_U16, MI_SCL_DEV_MAX_NUM,
                                pstModparamDevparam->u16CpuMaskAffinityArray, &u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "u32threadPriorityArray", E_MI_MODPARAMTYPE_MI_U32, MI_SCL_DEV_MAX_NUM,
                                pstModparamDevparam->u32threadPriorityArray, &u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "u32CmdqSizeArray", E_MI_MODPARAMTYPE_MI_U32, MI_SCL_DEV_MAX_NUM,
                                pstModparamDevparam->u32CmdqSizeArray, &u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "u32PatMode", E_MI_MODPARAMTYPE_MI_U32, MI_SCL_DEV_MAX_NUM * 3, pstModparamDevparam->u32PatMode,
                                &u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "bDoubleVsyncDropDbgArray", E_MI_MODPARAMTYPE_MI_BOOL, MI_SCL_DEV_MAX_NUM,
                                pstModparamDevparam->bDoubleVsyncDropDbgArray, &u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "bEnable2LVScalingdown", E_MI_MODPARAMTYPE_MI_BOOL, MI_SCL_DEV_MAX_NUM,
                                pstModparamDevparam->bEnable2LVScalingdown, &u32ParamNum);
    for (devId = 0; devId < MI_SCL_DEV_MAX_NUM; devId++)
    {
        MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr             = &pstModuleDbgAttr->stDevDbgAttr[devId];
        MI_SCL_IMPL_CallusermodeCfg_t *pstCmdqTimeoutDbgCfg = &pstDevDbgAttr->stCmdqTimeoutDbgCfg[0];
        MI_SCL_CHANNEL chnId                                = 0;

        pstDevDbgAttr->u32Dbglev             = 0;
        pstDevDbgAttr->u32IrqMode            = 0;
        pstCmdqTimeoutDbgCfg->bEnable        = pstModparamDevparam->bCmdqTimeOutDbgArray[devId];
        pstDevDbgAttr->u16CpuMaskAffinity    = pstModparamDevparam->u16CpuMaskAffinityArray[devId];
        pstDevDbgAttr->u32threadPriority     = pstModparamDevparam->u32threadPriorityArray[devId];
        pstDevDbgAttr->u32CMDQ_SIZE          = pstModparamDevparam->u32CmdqSizeArray[devId];
        pstDevDbgAttr->bUseHwReset           = TRUE;
        pstDevDbgAttr->bDoubleVsyncDrop      = pstModparamDevparam->bDoubleVsyncDropDbgArray[devId];
        pstDevDbgAttr->bUseCmdq              = TRUE;
        pstDevDbgAttr->eSclLevelMode         = E_MHAL_SCL_OUTPUT_MODE_SCALING_1LEVEL_NONE_MODE;
        pstDevDbgAttr->bEnable2LVScalingdown = pstModparamDevparam->bEnable2LVScalingdown[devId];
        for (chnId = 0; chnId < MI_SCL_USER_CHN_NUM + 2; chnId++)
        {
            pstDevDbgAttr->u8ChnDbgLv[chnId][0]     = 0xff;
            pstDevDbgAttr->u8ChnDbgLv[chnId][1]     = 0;
            pstDevDbgAttr->au8ChnMaxEnqTasks[chnId] = 2;
        }
        pstDevDbgAttr->stPatternCfg.bEnable   = FALSE;
        pstDevDbgAttr->stPatternCfg.u16Width  = pstModparamDevparam->u32PatMode[devId * 3];
        pstDevDbgAttr->stPatternCfg.u16Height = pstModparamDevparam->u32PatMode[devId * 3 + 1];
        pstDevDbgAttr->stPatternCfg.eType     = pstModparamDevparam->u32PatMode[devId * 3 + 2];
        if (pstDevDbgAttr->stPatternCfg.u16Width && pstDevDbgAttr->stPatternCfg.u16Height)
        {
            pstDevDbgAttr->stPatternCfg.bEnable = TRUE;
        }
    }
    u32ParamNum = 0;
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "u32DevDbgLv", E_MI_MODPARAMTYPE_MI_U8, sizeof(pstModparamDevparam->au8Param),
                                pstModparamDevparam->au8Param, &u32ParamNum);
    if (u32ParamNum && u32ParamNum % 2 == 0)
    {
        MI_U32 u32Count  = u32ParamNum / 2;
        MI_U32 u32Cursor = 0;

        for (u32Cursor = 0; u32Cursor < u32Count; u32Cursor++)
        {
            MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = NULL;

            devId = pstModparamDevparam->au8Param[u32Cursor * 2];
            if (devId < MI_SCL_DEV_MAX_NUM)
            {
                pstDevDbgAttr            = &pstModuleDbgAttr->stDevDbgAttr[devId];
                pstDevDbgAttr->u32Dbglev = pstModparamDevparam->au8Param[u32Cursor * 2 + 1];
            }
        }
    }
    u32ParamNum = 0;
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "u8ChnDbgLv", E_MI_MODPARAMTYPE_MI_U8, sizeof(pstModparamDevparam->au8Param),
                                pstModparamDevparam->au8Param, &u32ParamNum);
    if (u32ParamNum && u32ParamNum % 3 == 0)
    {
        MI_U32 u32Count                         = u32ParamNum / 3;
        MI_U32 u32Cursor                        = 0;
        MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = NULL;
        MI_SCL_CHANNEL chnId                    = 0;

        for (u32Cursor = 0; u32Cursor < u32Count; u32Cursor++)
        {
            devId                               = pstModparamDevparam->au8Param[u32Cursor * 3];
            chnId                               = pstModparamDevparam->au8Param[u32Cursor * 3 + 1];
            if (devId >= MI_SCL_DEV_MAX_NUM || chnId >= MI_SCL_USER_CHN_NUM + 2)
            {
                continue;
            }
            pstDevDbgAttr                       = &pstModuleDbgAttr->stDevDbgAttr[devId];
            pstDevDbgAttr->u8ChnDbgLv[chnId][0] = chnId;
            pstDevDbgAttr->u8ChnDbgLv[chnId][1] = pstModparamDevparam->au8Param[u32Cursor * 3 + 2];
        }
    }
    u32ParamNum = 0;
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_SCL", "au8ChnMaxEnqTasks", E_MI_MODPARAMTYPE_MI_U8, sizeof(pstModparamDevparam->au8Param),
                                pstModparamDevparam->au8Param, &u32ParamNum);
    if (u32ParamNum && u32ParamNum % 3 == 0)
    {
        MI_U32 u32Count                         = u32ParamNum / 3;
        MI_U32 u32Cursor                        = 0;
        MI_SCL_IMPL_DevDbgAttr_t *pstDevDbgAttr = NULL;
        MI_SCL_CHANNEL chnId                    = 0;

        for (u32Cursor = 0; u32Cursor < u32Count; u32Cursor++)
        {
            devId                                   = pstModparamDevparam->au8Param[u32Cursor * 3];
            chnId                                   = pstModparamDevparam->au8Param[u32Cursor * 3 + 1];
            if (devId >= MI_SCL_DEV_MAX_NUM || chnId >= MI_SCL_USER_CHN_NUM + 2)
            {
                continue;
            }
            pstDevDbgAttr                           = &pstModuleDbgAttr->stDevDbgAttr[devId];
            pstDevDbgAttr->au8ChnMaxEnqTasks[chnId] = pstModparamDevparam->au8Param[u32Cursor * 3 + 2];
        }
    }
    CamOsMemRelease(pstModparamDevparam);

    return s32Ret;
}

MI_S32 MI_SCL_MODPARAM_ModuleDbgParamInit(MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr)
{
    MI_S32 s32Ret = MI_SUCCESS;

    pstModuleDbgAttr->bEnableMultiRing            = HAL_SCL_PLATFORM_SupportMultiRing();
    pstModuleDbgAttr->bMultiCheck                 = TRUE;
    pstModuleDbgAttr->u32MaxChnNum                = 16;
    pstModuleDbgAttr->stFclk1Cfg.u32CurClkRateHz  = 0;
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_SCL", "scl_clk", E_MI_MODPARAMTYPE_MI_U32, &pstModuleDbgAttr->stFclk1Cfg.u32CurClkRateHz);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_SCL", "u32MaxChnNum", E_MI_MODPARAMTYPE_MI_U32, &pstModuleDbgAttr->u32MaxChnNum);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_SCL", "u8HvspBypassEn", E_MI_MODPARAMTYPE_MI_U8, &pstModuleDbgAttr->au8Func[8]);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_SCL", "bMultiCheck", E_MI_MODPARAMTYPE_MI_BOOL, &pstModuleDbgAttr->bMultiCheck);
    MI_SCL_MODPARAM_DevDbgParamInit(pstModuleDbgAttr);
    MI_SCL_MODPARAM_HWSclDbgParamInit(pstModuleDbgAttr);

    return s32Ret;
}

MI_S32 MI_SCL_MODPARAM_UpdateModuleDbg(void)
{
    MI_S32 s32Ret                                  = MI_SUCCESS;
    MI_SCL_IMPL_ModuleDbglAttr_t *pstModuleDbgAttr = gp_stSclModDbgParams->pstModuleDbgAttr;

    HAL_SCL_CHIP_ModuResParamCfg();
    MI_SCL_MODPARAM_ModuleDbgParamInit(pstModuleDbgAttr);

    return s32Ret;
}

MI_S32 MI_SCL_MODPARAM_AllocModuleDbg(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    if (gp_stSclModDbgParams && !gp_stSclModDbgParams->pstModuleDbgAttr)
    {
        gp_stSclModDbgParams->pstModuleDbgAttr = CamOsMemAlloc(sizeof(MI_SCL_IMPL_ModuleDbglAttr_t));
        if (!gp_stSclModDbgParams->pstModuleDbgAttr)
        {
            DBG_ERR(418, "SCL alloc module Debug install fail \n");
            s32Ret = MI_ERR_SCL_NOMEM;
        }
    }

    return s32Ret;
}

MI_S32 MI_SCL_MODPARAM_ReleaseModuleDbg(void)
{
    MI_S32 s32Ret    = MI_SUCCESS;
    MI_U8 u8HwSclId  = 0;
    MI_U16 u16TblIdx = 0;
    MI_U16 u16TblId  = 0;

    if (gp_stSclModDbgParams && gp_stSclModDbgParams->pstModuleDbgAttr)
    {
        for (u8HwSclId = 0; u8HwSclId < MI_SCL_HWSCL_MAX_NUM; u8HwSclId++)
        {
            MI_SCL_IMPL_HWSclDbgAttr_t *pstHWSclDbgAttr = &gp_stSclModDbgParams->pstModuleDbgAttr->stHWSclDbgAttr[u8HwSclId];

            for (u16TblId = 0; u16TblId < MI_SCL_FILTER_TABLE_NUM; u16TblId++)
            {
                for (u16TblIdx = 0; u16TblIdx < 2; u16TblIdx++)
                {
                    if (pstHWSclDbgAttr->pu8HVsptablePath[u16TblId][u16TblIdx])
                    {
                        CamOsMemRelease(pstHWSclDbgAttr->pu8HVsptablePath[u16TblId][u16TblIdx]);
                        pstHWSclDbgAttr->pu8HVsptablePath[u16TblId][u16TblIdx] = NULL;
                    }
                }
            }
        }
        CamOsMemRelease(gp_stSclModDbgParams->pstModuleDbgAttr);
        gp_stSclModDbgParams->pstModuleDbgAttr = NULL;
    }

    return s32Ret;
}
