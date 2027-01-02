#include <linux/stddef.h>
#include <linux/module.h>
#include "mi_shadow_datatype.h"
#include "shadow_ioctl.h"
#define CHECK_SIZE(t, n) typedef char __attribute__((unused)) __CONCAT(sz_, __LINE__)[(sizeof(t) == (n)) ? 1 : -1]
#define CHECK_OFF(t, m, n) typedef char __attribute__((unused)) __CONCAT(of_, __LINE__)[(offsetof(t, m) == (n)) ? 1 : -1]
#undef __CONCAT
#define __CONCAT(a, b) __CONCAT2(a, b)
#define __CONCAT2(a, b) a##b
static inline void __layoutcheck(void)
{
    CHECK_SIZE(struct MI_SHADOW_ModuleDevInfo_s, 20);
    CHECK_OFF(struct MI_SHADOW_ModuleDevInfo_s, eModuleId, 0);
    CHECK_OFF(struct MI_SHADOW_ModuleDevInfo_s, u32DevId, 4);
    CHECK_OFF(struct MI_SHADOW_ModuleDevInfo_s, u32InputPortNum, 8);
    CHECK_OFF(struct MI_SHADOW_ModuleDevInfo_s, u32OutputPortNum, 12);
    CHECK_OFF(struct MI_SHADOW_ModuleDevInfo_s, u32DevChnNum, 16);
    CHECK_SIZE(MI_SHADOW_ModuleDevInfo_t, 20);
    CHECK_OFF(MI_SHADOW_ModuleDevInfo_t, eModuleId, 0);
    CHECK_OFF(MI_SHADOW_ModuleDevInfo_t, u32DevId, 4);
    CHECK_OFF(MI_SHADOW_ModuleDevInfo_t, u32InputPortNum, 8);
    CHECK_OFF(MI_SHADOW_ModuleDevInfo_t, u32OutputPortNum, 12);
    CHECK_OFF(MI_SHADOW_ModuleDevInfo_t, u32DevChnNum, 16);
    CHECK_SIZE(struct MI_SHADOW_RegisterDev_s, 24);
    CHECK_OFF(struct MI_SHADOW_RegisterDev_s, stModDevInfo, 0);
    CHECK_OFF(struct MI_SHADOW_RegisterDev_s, hShadow, 20);
    CHECK_SIZE(MI_SHADOW_RegisterDev_t, 24);
    CHECK_OFF(MI_SHADOW_RegisterDev_t, stModDevInfo, 0);
    CHECK_OFF(MI_SHADOW_RegisterDev_t, hShadow, 20);
    CHECK_SIZE(struct MI_SHADOW_GetPortBuf_s, 296);
    CHECK_OFF(struct MI_SHADOW_GetPortBuf_s, hShadow, 0);
    CHECK_OFF(struct MI_SHADOW_GetPortBuf_s, u32ChnId, 4);
    CHECK_OFF(struct MI_SHADOW_GetPortBuf_s, u32PortId, 8);
    CHECK_OFF(struct MI_SHADOW_GetPortBuf_s, stBufInfo, 16);
    CHECK_OFF(struct MI_SHADOW_GetPortBuf_s, hBufHandle, 288);
    CHECK_SIZE(MI_SHADOW_GetPortBuf_t, 296);
    CHECK_OFF(MI_SHADOW_GetPortBuf_t, hShadow, 0);
    CHECK_OFF(MI_SHADOW_GetPortBuf_t, u32ChnId, 4);
    CHECK_OFF(MI_SHADOW_GetPortBuf_t, u32PortId, 8);
    CHECK_OFF(MI_SHADOW_GetPortBuf_t, stBufInfo, 16);
    CHECK_OFF(MI_SHADOW_GetPortBuf_t, hBufHandle, 288);
    CHECK_SIZE(struct MI_SHADOW_GetOutputPortBuf_s, 352);
    CHECK_OFF(struct MI_SHADOW_GetOutputPortBuf_s, stGetPortBuf, 0);
    CHECK_OFF(struct MI_SHADOW_GetOutputPortBuf_s, stBufCfg, 296);
    CHECK_OFF(struct MI_SHADOW_GetOutputPortBuf_s, bBlockedByRateCtrl, 344);
    CHECK_SIZE(MI_SHADOW_GetOutputPortBuf_t, 352);
    CHECK_OFF(MI_SHADOW_GetOutputPortBuf_t, stGetPortBuf, 0);
    CHECK_OFF(MI_SHADOW_GetOutputPortBuf_t, stBufCfg, 296);
    CHECK_OFF(MI_SHADOW_GetOutputPortBuf_t, bBlockedByRateCtrl, 344);
    CHECK_SIZE(struct MI_SHADOW_FinishBuf_s, 8);
    CHECK_OFF(struct MI_SHADOW_FinishBuf_s, hShadow, 0);
    CHECK_OFF(struct MI_SHADOW_FinishBuf_s, hBufHandle, 4);
    CHECK_SIZE(MI_SHADOW_FinishBuf_t, 8);
    CHECK_OFF(MI_SHADOW_FinishBuf_t, hShadow, 0);
    CHECK_OFF(MI_SHADOW_FinishBuf_t, hBufHandle, 4);
    CHECK_SIZE(struct MI_SHADOW_WaitOnInputTaskAvailable_s, 8);
    CHECK_OFF(struct MI_SHADOW_WaitOnInputTaskAvailable_s, hShadow, 0);
    CHECK_OFF(struct MI_SHADOW_WaitOnInputTaskAvailable_s, u32TimeOutMs, 4);
    CHECK_SIZE(MI_SHADOW_WaitOnInputTaskAvailable_t, 8);
    CHECK_OFF(MI_SHADOW_WaitOnInputTaskAvailable_t, hShadow, 0);
    CHECK_OFF(MI_SHADOW_WaitOnInputTaskAvailable_t, u32TimeOutMs, 4);
    CHECK_SIZE(struct MI_SHADOW_CallbackInfo_s, 132);
    CHECK_OFF(struct MI_SHADOW_CallbackInfo_s, hShadow, 0);
    CHECK_OFF(struct MI_SHADOW_CallbackInfo_s, u32DevId, 4);
    CHECK_OFF(struct MI_SHADOW_CallbackInfo_s, eCallbackEvent, 8);
    CHECK_OFF(struct MI_SHADOW_CallbackInfo_s, stChnCurryPort, 12);
    CHECK_OFF(struct MI_SHADOW_CallbackInfo_s, stChnPeerPort, 28);
    CHECK_OFF(struct MI_SHADOW_CallbackInfo_s, argc, 44);
    CHECK_OFF(struct MI_SHADOW_CallbackInfo_s, argv, 48);
    CHECK_OFF(struct MI_SHADOW_CallbackInfo_s, s32TimeOutMs, 128);
    CHECK_SIZE(MI_SHADOW_CallbackInfo_t, 132);
    CHECK_OFF(MI_SHADOW_CallbackInfo_t, hShadow, 0);
    CHECK_OFF(MI_SHADOW_CallbackInfo_t, u32DevId, 4);
    CHECK_OFF(MI_SHADOW_CallbackInfo_t, eCallbackEvent, 8);
    CHECK_OFF(MI_SHADOW_CallbackInfo_t, stChnCurryPort, 12);
    CHECK_OFF(MI_SHADOW_CallbackInfo_t, stChnPeerPort, 28);
    CHECK_OFF(MI_SHADOW_CallbackInfo_t, argc, 44);
    CHECK_OFF(MI_SHADOW_CallbackInfo_t, argv, 48);
    CHECK_OFF(MI_SHADOW_CallbackInfo_t, s32TimeOutMs, 128);
    CHECK_SIZE(struct MI_SHADOW_SetCallbackResult_s, 8);
    CHECK_OFF(struct MI_SHADOW_SetCallbackResult_s, hShadow, 0);
    CHECK_OFF(struct MI_SHADOW_SetCallbackResult_s, s32Result, 4);
    CHECK_SIZE(MI_SHADOW_SetCallbackResult_t, 8);
    CHECK_OFF(MI_SHADOW_SetCallbackResult_t, hShadow, 0);
    CHECK_OFF(MI_SHADOW_SetCallbackResult_t, s32Result, 4);
    CHECK_SIZE(struct MI_SHADOW_UnRegisterDev_s, 4);
    CHECK_OFF(struct MI_SHADOW_UnRegisterDev_s, hShadow, 0);
    CHECK_SIZE(MI_SHADOW_UnRegisterDev_t, 4);
    CHECK_OFF(MI_SHADOW_UnRegisterDev_t, hShadow, 0);
    CHECK_SIZE(struct MI_SHADOW_SetChannelStatus_s, 16);
    CHECK_OFF(struct MI_SHADOW_SetChannelStatus_s, hShadow, 0);
    CHECK_OFF(struct MI_SHADOW_SetChannelStatus_s, u32ChnId, 4);
    CHECK_OFF(struct MI_SHADOW_SetChannelStatus_s, u32PortId, 8);
    CHECK_OFF(struct MI_SHADOW_SetChannelStatus_s, bEnable, 12);
    CHECK_OFF(struct MI_SHADOW_SetChannelStatus_s, bChn, 13);
    CHECK_OFF(struct MI_SHADOW_SetChannelStatus_s, bInputPort, 14);
    CHECK_SIZE(MI_SHADOW_SetChannelStatus_t, 16);
    CHECK_OFF(MI_SHADOW_SetChannelStatus_t, hShadow, 0);
    CHECK_OFF(MI_SHADOW_SetChannelStatus_t, u32ChnId, 4);
    CHECK_OFF(MI_SHADOW_SetChannelStatus_t, u32PortId, 8);
    CHECK_OFF(MI_SHADOW_SetChannelStatus_t, bEnable, 12);
    CHECK_OFF(MI_SHADOW_SetChannelStatus_t, bChn, 13);
    CHECK_OFF(MI_SHADOW_SetChannelStatus_t, bInputPort, 14);
    CHECK_SIZE(struct MI_SHADOW_SetPortExtraConf_s, 20);
    CHECK_OFF(struct MI_SHADOW_SetPortExtraConf_s, hShadow, 0);
    CHECK_OFF(struct MI_SHADOW_SetPortExtraConf_s, u32ChnId, 4);
    CHECK_OFF(struct MI_SHADOW_SetPortExtraConf_s, u32PortId, 8);
    CHECK_OFF(struct MI_SHADOW_SetPortExtraConf_s, stBufExtraConf, 12);
    CHECK_SIZE(MI_SHADOW_SetPortExtraConf_t, 20);
    CHECK_OFF(MI_SHADOW_SetPortExtraConf_t, hShadow, 0);
    CHECK_OFF(MI_SHADOW_SetPortExtraConf_t, u32ChnId, 4);
    CHECK_OFF(MI_SHADOW_SetPortExtraConf_t, u32PortId, 8);
    CHECK_OFF(MI_SHADOW_SetPortExtraConf_t, stBufExtraConf, 12);
    CHECK_SIZE(struct MI_SHADOW_CopyDumpBufFromUser_s, 8);
    CHECK_OFF(struct MI_SHADOW_CopyDumpBufFromUser_s, hShadow, 0);
    CHECK_OFF(struct MI_SHADOW_CopyDumpBufFromUser_s, pDumpBuf, 4);
    CHECK_SIZE(MI_SHADOW_CopyDumpBufFromUser_t, 8);
    CHECK_OFF(MI_SHADOW_CopyDumpBufFromUser_t, hShadow, 0);
    CHECK_OFF(MI_SHADOW_CopyDumpBufFromUser_t, pDumpBuf, 4);
}
