#include "isp_cus3a_if_private.h"
#include "isp_sigma3a_ext.h"
#include "isp/mi_isp_api_id.h"

MI_S32 Cus3A_SetIspApiData(MI_ISP_IQApiHeader_t *pCmd, void *pstData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_U32 u32CtrlID = pCmd->u32CtrlID;
    MI_U32 u32Chn = pCmd->u32Channel;
    MI_CUS3A_CtrlCmd_t tCus3aCtrlCmd;

    tCus3aCtrlCmd.u32Dir = 0;
    tCus3aCtrlCmd.stApiHeader.u32HeadSize = sizeof(MI_ISP_IQApiHeader_t);
    tCus3aCtrlCmd.stApiHeader.u32DataLen = pCmd->u32DataLen;
    tCus3aCtrlCmd.stApiHeader.u32CtrlID = pCmd->u32CtrlID;
    tCus3aCtrlCmd.stApiHeader.u32Channel = pCmd->u32Channel;
    tCus3aCtrlCmd.stApiHeader.s32Ret = 0;
    tCus3aCtrlCmd.pData = pstData;

    if ((u32CtrlID >= ID_API_ISP_AE_BASE && u32CtrlID <= ID_API_ISP_AF_END)
        || (u32CtrlID >= ID_API_CALIBRATION_20_BASE && u32CtrlID <= ID_API_CALIBRATION_20_END)
        || (u32CtrlID >= ID_API_PLUGIN_BASE && u32CtrlID <= ID_API_PLUGIN_END)
        || (u32CtrlID >= ID_API_DEBUG_LEVEL_BASE && u32CtrlID <= ID_API_DEBUG_LEVEL_END))
    {
        if (u32CtrlID >= ID_API_ISP_AE_BASE && u32CtrlID <= ID_API_ISP_AE_END)
        {
            if (Cus3A_ProcAeCtrl(pCmd->u32DevId, u32Chn, u32CtrlID, &tCus3aCtrlCmd) < 0)
                s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        }
        else if (u32CtrlID >= ID_API_ISP_AWB_BASE && u32CtrlID <= ID_API_ISP_AWB_END)
        {
            if (Cus3A_ProcAwbCtrl(pCmd->u32DevId, u32Chn, u32CtrlID, &tCus3aCtrlCmd) < 0)
                s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        }
        else if (u32CtrlID >= ID_API_ISP_AF_BASE && u32CtrlID <= ID_API_ISP_AF_END)
        {
            if (Cus3A_ProcAfCtrl(pCmd->u32DevId, u32Chn, u32CtrlID, &tCus3aCtrlCmd) < 0)
                s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        }
        else if ((u32CtrlID >= ID_API_CALIBRATION_20_BASE && u32CtrlID <= ID_API_CALIBRATION_20_END)
                 || (u32CtrlID >= ID_API_PLUGIN_BASE && u32CtrlID <= ID_API_PLUGIN_END))
        {
            switch (u32CtrlID)
            {
                case ID_API_CALIBRATION_30_ApplyAWB:
                case ID_API_PLUGIN_WBCT:
                case ID_API_PLUGIN_AWBCTStats:
                case ID_API_PLUGIN_AWBHWStats:
                case ID_API_PLUGIN_CUR_WBCT:
                    if (Cus3A_ProcAwbCtrl(pCmd->u32DevId, u32Chn, u32CtrlID, &tCus3aCtrlCmd) < 0)
                        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
                    break;
                default:
                    s32Ret = MI_ERR_ISP_NOT_SUPPORT;
                    break;
            }
        }
        else if (u32CtrlID >= ID_API_DEBUG_LEVEL_BASE && u32CtrlID <= ID_API_DEBUG_LEVEL_END)
        {
            switch (u32CtrlID)
            {
                case ID_API_ISP_DeBugLevel_AE:
                    if (Cus3A_ProcAeCtrl(pCmd->u32DevId, u32Chn, u32CtrlID, &tCus3aCtrlCmd) < 0)
                        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
                    break;
                case ID_API_ISP_DeBugLevel_AWB:
                    if (Cus3A_ProcAwbCtrl(pCmd->u32DevId, u32Chn, u32CtrlID, &tCus3aCtrlCmd) < 0)
                        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
                    break;
                case ID_API_ISP_DeBugLevel_AF:
                    if (Cus3A_ProcAfCtrl(pCmd->u32DevId, u32Chn, u32CtrlID, &tCus3aCtrlCmd) < 0)
                        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
                    break;
                default:
                    break;
            }
        }
    }
    else
    {
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
    }

    return s32Ret;
}

MI_S32 Cus3A_GetIspApiData(MI_ISP_IQApiHeader_t *pCmd, void *pstData)
{
    MI_S32 s32Ret = MI_SUCCESS;

    MI_U32 u32CtrlID = pCmd->u32CtrlID;
    MI_U32 u32Chn = pCmd->u32Channel;
    MI_CUS3A_CtrlCmd_t tCus3aCtrlCmd;

    tCus3aCtrlCmd.u32Dir = 1;
    tCus3aCtrlCmd.stApiHeader.u32HeadSize = sizeof(MI_ISP_IQApiHeader_t);
    tCus3aCtrlCmd.stApiHeader.u32DataLen = pCmd->u32DataLen;
    tCus3aCtrlCmd.stApiHeader.u32CtrlID = pCmd->u32CtrlID;
    tCus3aCtrlCmd.stApiHeader.u32Channel = pCmd->u32Channel;
    tCus3aCtrlCmd.stApiHeader.s32Ret = 0;
    tCus3aCtrlCmd.pData = pstData;

    if ((u32CtrlID >= ID_API_ISP_AE_BASE && u32CtrlID <= ID_API_ISP_AF_END)
        || (u32CtrlID >= ID_API_CALIBRATION_20_BASE && u32CtrlID <= ID_API_CALIBRATION_20_END)
        || (u32CtrlID >= ID_API_PLUGIN_BASE && u32CtrlID <= ID_API_PLUGIN_END)
        || (u32CtrlID >= ID_API_DEBUG_LEVEL_BASE && u32CtrlID <= ID_API_DEBUG_LEVEL_END))
    {
        if (u32CtrlID >= ID_API_ISP_AE_BASE && u32CtrlID <= ID_API_ISP_AE_END)
        {
            if (Cus3A_ProcAeCtrl(pCmd->u32DevId, u32Chn, u32CtrlID, &tCus3aCtrlCmd) < 0)
                s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        }
        else if (u32CtrlID >= ID_API_ISP_AWB_BASE && u32CtrlID <= ID_API_ISP_AWB_END)
        {
            if (Cus3A_ProcAwbCtrl(pCmd->u32DevId, u32Chn, u32CtrlID, &tCus3aCtrlCmd) < 0)
                s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        }
        else if (u32CtrlID >= ID_API_ISP_AF_BASE && u32CtrlID <= ID_API_ISP_AF_END)
        {
            if (Cus3A_ProcAfCtrl(pCmd->u32DevId, u32Chn, u32CtrlID, &tCus3aCtrlCmd) < 0)
                s32Ret = MI_ERR_ISP_NOT_SUPPORT;
        }
        else if ((u32CtrlID >= ID_API_CALIBRATION_20_BASE && u32CtrlID <= ID_API_CALIBRATION_20_END)
                 || (u32CtrlID >= ID_API_PLUGIN_BASE && u32CtrlID <= ID_API_PLUGIN_END))
        {
            switch (u32CtrlID)
            {
                case ID_API_CALIBRATION_30_ApplyAWB:
                case ID_API_PLUGIN_WBCT:
                case ID_API_PLUGIN_AWBCTStats:
                case ID_API_PLUGIN_AWBHWStats:
                case ID_API_PLUGIN_CUR_WBCT:
                    if (Cus3A_ProcAwbCtrl(pCmd->u32DevId, u32Chn, u32CtrlID, &tCus3aCtrlCmd) < 0)
                        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
                    break;
                default:
                    s32Ret = MI_ERR_ISP_NOT_SUPPORT;
                    break;
            }
        }
        else if (u32CtrlID >= ID_API_DEBUG_LEVEL_BASE && u32CtrlID <= ID_API_DEBUG_LEVEL_END)
        {
            switch (u32CtrlID)
            {
                case ID_API_ISP_DeBugLevel_AE:
                    if (Cus3A_ProcAeCtrl(pCmd->u32DevId, u32Chn, u32CtrlID, &tCus3aCtrlCmd) < 0)
                        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
                    break;
                case ID_API_ISP_DeBugLevel_AWB:
                    if (Cus3A_ProcAwbCtrl(pCmd->u32DevId, u32Chn, u32CtrlID, &tCus3aCtrlCmd) < 0)
                        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
                    break;
                case ID_API_ISP_DeBugLevel_AF:
                    if (Cus3A_ProcAfCtrl(pCmd->u32DevId, u32Chn, u32CtrlID, &tCus3aCtrlCmd) < 0)
                        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
                    break;
                default:
                    break;
            }
        }
    }
    else
    {
        s32Ret = MI_ERR_ISP_NOT_SUPPORT;
    }

    return s32Ret;
}
