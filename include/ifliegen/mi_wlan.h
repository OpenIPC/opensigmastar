#ifndef _MI_WLAN_H_
#define _MI_WLAN_H_

#include "mi_wlan_datatype.h"

#define WLAN_MAJOR_VERSION 2
#define WLAN_SUB_VERSION 1
#define MACRO_TO_STR(macro) #macro
#define WLAN_VERSION_STR(major, sub) \
    ((sub) >= 100 ? "mi_wlan_version_" MACRO_TO_STR(major) "." MACRO_TO_STR(sub) \
     : (sub) >= 10 ? "mi_wlan_version_" MACRO_TO_STR(major) ".0" MACRO_TO_STR(sub) \
                   : "mi_wlan_version_" MACRO_TO_STR(major) ".00" MACRO_TO_STR(sub))
#define MI_WLAN_API_VERSION WLAN_VERSION_STR(WLAN_MAJOR_VERSION, WLAN_SUB_VERSION)

#ifdef __cplusplus
extern "C" {
#endif

extern WLAN_HANDLE AP_HANDLE;
MI_S32 MI_WLAN_Init(MI_WLAN_InitParams_t *pstInitParams);
MI_S32 MI_WLAN_DeInit(void);
MI_S32 MI_WLAN_Open(MI_WLAN_OpenParams_t *pstParam);
MI_S32 MI_WLAN_Close(MI_WLAN_OpenParams_t *pstParam);
MI_S32 MI_WLAN_Connect(WLAN_HANDLE *hWLan, MI_WLAN_ConnectParam_t *pstConnectParam);
MI_S32 MI_WLAN_Disconnect(WLAN_HANDLE hWLan);
MI_S32 MI_WLAN_Scan(MI_WLAN_ScanParam_t *pstParam, MI_WLAN_ScanResult_t *pstResult);
MI_S32 MI_WLAN_GetStatus(WLAN_HANDLE hWLan, MI_WLAN_Status_t *status);
MI_S32 MI_WLAN_GetWlanChipVersion(MI_U8 *ChipVersion);

#ifdef __cplusplus
}
#endif

#endif
