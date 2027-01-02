#ifndef _OMX_WRAPER_H_
#define _OMX_WRAPER_H_

#include "OMX_Core.h"
#include "OMX_Types.h"

OMX_ERRORTYPE OMX_Wraper_Init(void);
OMX_ERRORTYPE OMX_Wraper_Deinit(void);
OMX_ERRORTYPE OMX_Wraper_GetHandle(OMX_HANDLETYPE *pHandle, OMX_STRING cComponentName, OMX_PTR pAppData, OMX_CALLBACKTYPE *pCallBacks);
OMX_ERRORTYPE OMX_Wraper_FreeHandle(OMX_HANDLETYPE hComponent);
OMX_ERRORTYPE OMX_Wraper_SetupTunnel(OMX_HANDLETYPE hOutput, OMX_U32 nPortOutput, OMX_HANDLETYPE hInput, OMX_U32 nPortInput);
void Wraper_Deinit();

#endif
