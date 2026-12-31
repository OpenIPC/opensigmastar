/* the Wi-Fi functions of this SDK; two of them have other parameters in include/infinity2m/mi_wlan.h */
#ifndef _MI_WLAN_H_
#define _MI_WLAN_H_

#include "mi_wlan_datatype.h"

#ifdef __cplusplus
extern "C" {
#endif

MI_RESULT MI_WLAN_Init(MI_WLAN_InitParams_t *pstInitParams);
MI_RESULT MI_WLAN_DeInit(void);
MI_RESULT MI_WLAN_Open(MI_WLAN_OpenParams_t *pstParam);
MI_RESULT MI_WLAN_Close(void);
MI_RESULT MI_WLAN_Connect(WLAN_HANDLE *hWLan, MI_WLAN_ConnectParam_t *pstConnectParam);
MI_RESULT MI_WLAN_Disconnect(WLAN_HANDLE hWLan);
MI_RESULT MI_WLAN_Scan(MI_WLAN_ScanParam_t *pstParam, MI_WLAN_ScanResult_t *pstResult);
MI_RESULT MI_WLAN_GetStatus(MI_WLAN_Status_t *status);
MI_RESULT MI_WLAN_GetWlanChipVersion(MI_U8 *ChipVersion);

#ifdef __cplusplus
}
#endif

#endif
