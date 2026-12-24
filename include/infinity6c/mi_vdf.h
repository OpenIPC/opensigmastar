#ifndef _MI_VDF_H_
#define _MI_VDF_H_

#include "mi_common.h"
#include "mi_vdf_datatype.h"

#define VDF_MAJOR_VERSION 2
#define VDF_SUB_VERSION 09
#define MACRO_TO_STR(macro) #macro
#define VDF_VERSION_STR(major, sub) \
    ((sub) >= 100 ? "mi_vdf_version_" MACRO_TO_STR(major) "." MACRO_TO_STR(sub) \
     : (sub) >= 10 ? "mi_vdf_version_" MACRO_TO_STR(major) ".0" MACRO_TO_STR(sub) \
                   : "mi_vdf_version_" MACRO_TO_STR(major) ".00" MACRO_TO_STR(sub))
#define MI_VDF_API_VERSION VDF_VERSION_STR(VDF_MAJOR_VERSION, VDF_SUB_VERSION)

#ifdef __cplusplus
extern "C" {
#endif

MI_S32 MI_VDF_OnDumpVdfAllAttr(MI_HANDLE hShadow, MI_U32 u32DevId, void *pUsrData);
MI_S32 MI_VDF_OnDumpDevAttr(MI_HANDLE hShadow, MI_U32 u32DevId, void *pUsrData);
MI_S32 MI_VDF_OnDumpChannelAttr(MI_HANDLE hShadow, MI_U32 u32DevId, void *pUsrData);
MI_S32 MI_VDF_OnDumpInputPortAttr(MI_HANDLE hShadow, MI_U32 u32DevId, void *pUsrData);
MI_S32 MI_VDF_OnDumpOutPortAttr(MI_HANDLE hShadow, MI_U32 u32DevId, void *pUsrData);
MI_S32 MI_VDF_OnHelp(MI_HANDLE hShadow, MI_U32 u32DevId, void *pUsrData);
MI_S32 MI_VDF_CmdDebugLevel(MI_HANDLE handle, MI_U32 u32DevId, MI_U8 argc, MI_S8 **argv, void *pUsrData);
MI_S32 MI_VDF_CmdCheckPoint(MI_HANDLE handle, MI_U32 u32DevId, MI_U8 argc, MI_S8 **argv, void *pUsrData);
MI_S32 MI_VDF_CmdSelfChecking(MI_HANDLE handle, MI_U32 u32DevId, MI_U8 argc, MI_S8 **argv, void *pUsrData);
MI_S32 MI_VDF_CmdWorkModeEnable(MI_HANDLE handle, MI_U32 u32DevId, MI_U8 argc, MI_S8 **argv, void *pUsrData);
MI_S32 MI_VDF_CmdChnEnable(MI_HANDLE handle, MI_U32 u32DevId, MI_U8 argc, MI_S8 **argv, void *pUsrData);
MI_S32 MI_VDF_CmdDumpAllEnable(MI_HANDLE handle, MI_U32 u32DevId, MI_U8 argc, MI_S8 **argv, void *pUsrData);
MI_S32 MI_VDF_CmdDumpImage(MI_HANDLE handle, MI_U32 u32DevId, MI_U8 argc, MI_S8 **argv, void *pUsrData);
MI_S32 MI_VDF_GetLibVersionInternalCall(MI_VDF_CHANNEL VdfChn, MI_U32 *u32VDFVersion);
void *MI_VDF_GetYuvImageTask(void *argu);
void *MI_VDF_VdfCalcRstTask(void *argu);
MI_S32 MI_VDF_Init(void);
MI_S32 MI_VDF_Uninit(void);
MI_S32 MI_VDF_CreateChn(MI_VDF_CHANNEL VdfChn, const MI_VDF_ChnAttr_t *pstAttr);
MI_S32 MI_VDF_DestroyChn(MI_VDF_CHANNEL VdfChn);
MI_S32 MI_VDF_SetChnAttr(MI_VDF_CHANNEL VdfChn, const MI_VDF_ChnAttr_t *pstAttr);
MI_S32 MI_VDF_GetChnAttr(MI_VDF_CHANNEL VdfChn, MI_VDF_ChnAttr_t *pstAttr);
MI_S32 MI_VDF_EnableSubWindow(MI_VDF_CHANNEL VdfChn, MI_U8 u8Col, MI_U8 u8Row, MI_U8 u8Enable);
MI_S32 MI_VDF_Run(MI_VDF_WorkMode_e enWorkMode);
MI_S32 MI_VDF_Stop(MI_VDF_WorkMode_e enWorkMode);
MI_S32 MI_VDF_GetResult(MI_VDF_CHANNEL VdfChn, MI_VDF_Result_t *pstVdfResult, MI_S32 s32MilliSec);
MI_S32 MI_VDF_PutResult(MI_VDF_CHANNEL VdfChn, MI_VDF_Result_t *pstVdfResult);
MI_S32 MI_VDF_GetLibVersion(MI_VDF_CHANNEL VdfChn, MI_U32 *u32VDFVersion);
MI_S32 MI_VDF_GetDebugInfo(MI_VDF_CHANNEL VdfChn, MI_VDF_DebugInfo_t *pstDebugInfo);

#ifdef __cplusplus
}
#endif

#endif
