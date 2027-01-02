#ifndef _OMX_JPEGENC_COMPONENT_UTILITY_H_
#define _OMX_JPEGENC_COMPONENT_UTILITY_H_

#include "OMX_Types.h"
#include "OMX_Component.h"

OMX_BOOL omx_jpegenc_component_utility_EncoderLoad(OMX_COMPONENTTYPE *pOmxStandComp);
void omx_jpegenc_component_utility_EncoderRelease(OMX_COMPONENTTYPE *pOmxStandComp);
int omx_jpegenc_component_utility_Quality2Scaling(int quality);
int omx_jpegenc_component_utility_Scaling2Quality(int scaling);

#endif
