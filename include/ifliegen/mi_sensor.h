#ifndef _MI_SENSOR_H_
#define _MI_SENSOR_H_

#include "mi_sensor_datatype.h"

#define SENSOR_MAJOR_VERSION 3
#define SENSOR_SUB_VERSION 3
#define MACRO_TO_STR(macro) #macro
#define SENSOR_VERSION_STR(major, sub) \
    ((sub) >= 100 ? "mi_sensor_version_" MACRO_TO_STR(major) "." MACRO_TO_STR(sub) \
     : (sub) >= 10 ? "mi_sensor_version_" MACRO_TO_STR(major) ".0" MACRO_TO_STR(sub) \
                   : "mi_sensor_version_" MACRO_TO_STR(major) ".00" MACRO_TO_STR(sub))
#define MI_SENSOR_API_VERSION SENSOR_VERSION_STR(SENSOR_MAJOR_VERSION, SENSOR_SUB_VERSION)

#ifdef __cplusplus
extern "C" {
#endif

MI_S32 MI_SNR_Enable(MI_SNR_PADID ePADId);
MI_S32 MI_SNR_Disable(MI_SNR_PADID ePADId);
MI_S32 MI_SNR_GetPadInfo(MI_SNR_PADID ePADId, MI_SNR_PADInfo_t *pstPadInfo);
MI_S32 MI_SNR_GetPlaneInfo(MI_SNR_PADID ePADId, MI_U32 u32PlaneID, MI_SNR_PlaneInfo_t *pstPlaneInfo);
MI_S32 MI_SNR_GetFps(MI_SNR_PADID ePADId, MI_U32 *pFps);
MI_S32 MI_SNR_SetFps(MI_SNR_PADID ePADId, MI_U32 u32Fps);
MI_S32 MI_SNR_SetAnadecSrcAttr(MI_SNR_PADID ePADId, MI_U32 u32PlaneID, MI_SNR_Anadec_SrcAttr_t *pstSrcAttr);
MI_S32 MI_SNR_GetAnadecSrcAttr(MI_SNR_PADID ePADId, MI_U32 u32PlaneID, MI_SNR_Anadec_SrcAttr_t *pstSrcAttr);
MI_S32 MI_SNR_QueryResCount(MI_SNR_PADID ePADId, MI_U32 *pu32ResCount);
MI_S32 MI_SNR_GetRes(MI_SNR_PADID ePADId, MI_U8 u8ResIdx, MI_SNR_Res_t *pstRes);
MI_S32 MI_SNR_GetCurRes(MI_SNR_PADID ePADId, MI_U8 *pu8CurResIdx, MI_SNR_Res_t *pstCurRes);
MI_S32 MI_SNR_SetRes(MI_SNR_PADID ePADId, MI_U8 u8ResIdx);
MI_S32 MI_SNR_SetOrien(MI_SNR_PADID ePADId, MI_BOOL bMirror, MI_BOOL bFlip);
MI_S32 MI_SNR_GetOrien(MI_SNR_PADID ePADId, MI_BOOL *bMirror, MI_BOOL *bFlip);
MI_S32 MI_SNR_SetPlaneMode(MI_SNR_PADID ePADId, MI_BOOL bEnable);
MI_S32 MI_SNR_GetPlaneMode(MI_SNR_PADID ePADId, MI_BOOL *pbEnable);
MI_S32 MI_SNR_GetHdrCap(MI_SNR_PADID ePADId, MI_U32 *pu32HdrCap);
MI_S32 MI_SNR_SetHdrType(MI_SNR_PADID ePADId, MI_SNR_HDRType_e eHdrType);
MI_S32 MI_SNR_CustFunction(MI_SNR_PADID ePADId, MI_U32 u32CmdId, MI_U32 u32DataSize, void *pCustData,
                           MI_SNR_CUST_DIR_e eDir);
MI_S32 MI_SNR_InitDev(MI_SNR_InitParam_t *pstInitParam);
MI_S32 MI_SNR_DeInitDev(void);

#ifdef __cplusplus
}
#endif

#endif
