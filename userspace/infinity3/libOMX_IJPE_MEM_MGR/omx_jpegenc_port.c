/*
  Ports of the JPEG encoder: Bellagio's port functions with aligned or physical
  memory.

  Copyright (C) 2007-2011 STMicroelectronics
  Copyright (C) 2007-2011 Nokia Corporation and/or its subsidiary(-ies).

  Changed for SigmaStar infinity3

  This library is free software; you can redistribute it and/or modify it under
  the terms of the GNU Lesser General Public License as published by the Free
  Software Foundation; either version 2.1 of the License, or (at your option)
  any later version.

  This library is distributed in the hope that it will be useful, but WITHOUT
  ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
  FOR A PARTICULAR PURPOSE.  See the GNU Lesser General Public License for more
  details.

  You should have received a copy of the GNU Lesser General Public License
  along with this library; if not, write to the Free Software Foundation, Inc.,
  51 Franklin St, Fifth Floor, Boston, MA
  02110-1301  USA

*/
#include <malloc.h>
#include <stdlib.h>
#include <unistd.h>

#include "omx_base_component.h"
#include "omx_jpegenc_port.h"

/* the retries when the other component is not yet in the Loaded -> Idle state */
#define TUNNEL_USE_BUFFER_RETRY 20
#define TUNNEL_USE_BUFFER_RETRY_USLEEP_TIME 50000

OMX_ERRORTYPE jpegenc_align_port_AllocateBuffer(
  omx_base_PortType *openmaxStandPort,
  OMX_BUFFERHEADERTYPE** pBuffer,
  OMX_U32 nPortIndex,
  OMX_PTR pAppPrivate,
  OMX_U32 nSizeBytes) {

  OMX_U32 i;
  OMX_COMPONENTTYPE* omxComponent = openmaxStandPort->standCompContainer;
  omx_base_component_PrivateType* omx_base_component_Private = (omx_base_component_PrivateType*)omxComponent->pComponentPrivate;
  DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for port %p\n", __func__, openmaxStandPort);

  if (nPortIndex != openmaxStandPort->sPortParam.nPortIndex) {
    return OMX_ErrorBadPortIndex;
  }
  if (PORT_IS_TUNNELED_N_BUFFER_SUPPLIER(openmaxStandPort)) {
    return OMX_ErrorBadPortIndex;
  }

  if (omx_base_component_Private->transientState != OMX_TransStateLoadedToIdle) {
    if (!openmaxStandPort->bIsTransientToEnabled) {
      DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "%s: The port is not allowed to receive buffers\n", __func__);
      return OMX_ErrorIncorrectStateTransition;
    }
  }

  if(nSizeBytes < openmaxStandPort->sPortParam.nBufferSize) {
    DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "In %s: Requested Buffer Size %lu is less than Minimum Buffer Size %lu\n", __func__, nSizeBytes, openmaxStandPort->sPortParam.nBufferSize);
    return OMX_ErrorIncorrectStateTransition;
  }

  for(i=0; i < openmaxStandPort->sPortParam.nBufferCountActual; i++){
    if (openmaxStandPort->bBufferStateAllocated[i] == BUFFER_FREE) {
      openmaxStandPort->pInternalBufferStorage[i] = calloc(1,sizeof(OMX_BUFFERHEADERTYPE));
      if (!openmaxStandPort->pInternalBufferStorage[i]) {
        return OMX_ErrorInsufficientResources;
      }
      DEBUG(IJPE_MESSAGES | DEB_LEV_PARAMS, "%s()line-%d _OMX_Calloc: %p, size=%u\n", __func__, __LINE__, openmaxStandPort->pInternalBufferStorage[i], (unsigned int)sizeof(OMX_BUFFERHEADERTYPE));
      setHeader(openmaxStandPort->pInternalBufferStorage[i], sizeof(OMX_BUFFERHEADERTYPE));
      /* allocate the buffer */
      openmaxStandPort->pInternalBufferStorage[i]->pBuffer = memalign(16, nSizeBytes);
      if(openmaxStandPort->pInternalBufferStorage[i]->pBuffer==NULL) {
        return OMX_ErrorInsufficientResources;
      }
      DEBUG(IJPE_MESSAGES | DEB_LEV_PARAMS, "%s()line-%d malloc: %p, size=%lu\n", __func__, __LINE__, openmaxStandPort->pInternalBufferStorage[i]->pBuffer, nSizeBytes);
      openmaxStandPort->pInternalBufferStorage[i]->nAllocLen = nSizeBytes;
      openmaxStandPort->pInternalBufferStorage[i]->pPlatformPrivate = openmaxStandPort;
      openmaxStandPort->pInternalBufferStorage[i]->pAppPrivate = pAppPrivate;
      *pBuffer = openmaxStandPort->pInternalBufferStorage[i];
      openmaxStandPort->bBufferStateAllocated[i] = BUFFER_ALLOCATED;
      openmaxStandPort->bBufferStateAllocated[i] |= HEADER_ALLOCATED;
      if (openmaxStandPort->sPortParam.eDir == OMX_DirInput) {
        openmaxStandPort->pInternalBufferStorage[i]->nInputPortIndex = openmaxStandPort->sPortParam.nPortIndex;
      } else {
        openmaxStandPort->pInternalBufferStorage[i]->nOutputPortIndex = openmaxStandPort->sPortParam.nPortIndex;
      }
      openmaxStandPort->nNumAssignedBuffers++;
      DEBUG(IJPE_MESSAGES | DEB_LEV_PARAMS, "openmaxStandPort->nNumAssignedBuffers %i\n", (int)openmaxStandPort->nNumAssignedBuffers);

      if (openmaxStandPort->sPortParam.nBufferCountActual == openmaxStandPort->nNumAssignedBuffers) {
        openmaxStandPort->sPortParam.bPopulated = OMX_TRUE;
        openmaxStandPort->bIsFullOfBuffers = OMX_TRUE;
        DEBUG(IJPE_MESSAGES | DEB_LEV_SIMPLE_SEQ, "%s nPortIndex=%d\n",__func__,(int)nPortIndex);
        tsem_up(openmaxStandPort->pAllocSem);
      }
      DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s for port %p\n", __func__, openmaxStandPort);
      return OMX_ErrorNone;
    }
  }
  DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "Out of %s for port %p. Error: no available buffers\n",__func__, openmaxStandPort);
  return OMX_ErrorInsufficientResources;
}

OMX_ERRORTYPE jpegenc_align_port_AllocateTunnelBuffer(
		omx_base_PortType *openmaxStandPort,
		OMX_U32 nPortIndex)
{
  OMX_U32 i;
  OMX_COMPONENTTYPE* omxComponent = openmaxStandPort->standCompContainer;
  omx_base_component_PrivateType* omx_base_component_Private = (omx_base_component_PrivateType*)omxComponent->pComponentPrivate;
  OMX_U8* pBuffer=NULL;
  OMX_ERRORTYPE eError=OMX_ErrorNone,err;
  int errQue;
  OMX_U32 numRetry=0,nBufferSize;
  OMX_PARAM_PORTDEFINITIONTYPE sPortDef;
  OMX_U32 nLocalBufferCountActual;

  DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for port %p\n", __func__, openmaxStandPort);

  if (nPortIndex != openmaxStandPort->sPortParam.nPortIndex) {
    DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "%s: Bad Port Index\n", __func__);
    return OMX_ErrorBadPortIndex;
  }
  if (! PORT_IS_TUNNELED_N_BUFFER_SUPPLIER(openmaxStandPort)) {
    DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "%s: Port is not tunneled Flag=%x\n", __func__, (int)openmaxStandPort->nTunnelFlags);
    return OMX_ErrorBadPortIndex;
  }

  if (omx_base_component_Private->transientState != OMX_TransStateLoadedToIdle) {
    if (!openmaxStandPort->bIsTransientToEnabled) {
      DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "%s: The port is not allowed to receive buffers\n", __func__);
      return OMX_ErrorIncorrectStateTransition;
    }
  }
  /*Get nBufferSize of the peer port and allocate which one is bigger*/
  nBufferSize = openmaxStandPort->sPortParam.nBufferSize;
  setHeader(&sPortDef, sizeof(OMX_PARAM_PORTDEFINITIONTYPE));
  sPortDef.nPortIndex = openmaxStandPort->nTunneledPort;
  err = OMX_GetParameter(openmaxStandPort->hTunneledComponent, OMX_IndexParamPortDefinition, &sPortDef);
  if(err == OMX_ErrorNone) {
	  nBufferSize = (sPortDef.nBufferSize > openmaxStandPort->sPortParam.nBufferSize) ? sPortDef.nBufferSize: openmaxStandPort->sPortParam.nBufferSize;
  } else {
	  return OMX_ErrorPortsNotCompatible;
  }
  /* set the number of buffer needed getting the max nBufferCountActual of the two components
   * On the one with the minor nBufferCountActual a setParam should be called to normalize the value,
   * if possible.
   */
  nLocalBufferCountActual = openmaxStandPort->sPortParam.nBufferCountActual;
  if (nLocalBufferCountActual < sPortDef.nBufferCountActual) {
	  nLocalBufferCountActual = sPortDef.nBufferCountActual;
	  openmaxStandPort->sPortParam.nBufferCountActual = nLocalBufferCountActual;
  } else if (sPortDef.nBufferCountActual < nLocalBufferCountActual){
	  sPortDef.nBufferCountActual = nLocalBufferCountActual;
	  err = OMX_SetParameter(openmaxStandPort->hTunneledComponent, OMX_IndexParamPortDefinition, &sPortDef);
	  if(err != OMX_ErrorNone) {
		  /* for some reasons undetected during negotiation the tunnel cannot be established.
		   */
		  return OMX_ErrorPortsNotCompatible;
	  }
  }
  if (openmaxStandPort->sPortParam.nBufferCountActual == 0) {
      openmaxStandPort->sPortParam.bPopulated = OMX_TRUE;
      openmaxStandPort->bIsFullOfBuffers = OMX_TRUE;
      DEBUG(IJPE_MESSAGES | DEB_LEV_ERR, "%s Allocated nothing\n",__func__);
      return OMX_ErrorNone;
  }
  for(i=0; i < openmaxStandPort->sPortParam.nBufferCountActual; i++){
    if (openmaxStandPort->bBufferStateAllocated[i] == BUFFER_FREE) {
      pBuffer = memalign(16, nBufferSize);
      if(pBuffer==NULL) {
        return OMX_ErrorInsufficientResources;
      }
      DEBUG(IJPE_MESSAGES | DEB_LEV_PARAMS, "%s()line-%d malloc: %p, size=%lu\n", __func__, __LINE__, pBuffer, nBufferSize);
      /*Retry more than once, if the tunneled component is not in Loaded->Idle State*/
      while(numRetry <TUNNEL_USE_BUFFER_RETRY) {
        eError=OMX_UseBuffer(openmaxStandPort->hTunneledComponent,&openmaxStandPort->pInternalBufferStorage[i],
                             openmaxStandPort->nTunneledPort,NULL,nBufferSize,pBuffer);
        if(eError!=OMX_ErrorNone) {
          DEBUG(IJPE_MESSAGES | DEB_LEV_FULL_SEQ,"Tunneled Component Couldn't Use buffer %lu From Comp=%s Retry=%d\n",
          i,omx_base_component_Private->name,(int)numRetry);

          if((eError ==  OMX_ErrorIncorrectStateTransition) && numRetry<TUNNEL_USE_BUFFER_RETRY) {
            DEBUG(IJPE_MESSAGES | DEB_LEV_FULL_SEQ,"Waiting for next try %i \n",(int)numRetry);
            usleep(TUNNEL_USE_BUFFER_RETRY_USLEEP_TIME);
            numRetry++;
            continue;
          }
          free(pBuffer);
          DEBUG(IJPE_MESSAGES | DEB_LEV_PARAMS, "%s() free: %p\n", __func__, pBuffer);
          pBuffer = NULL;
          return eError;
        }
        else {
        	if(openmaxStandPort->sPortParam.eDir == OMX_DirInput) {
        		openmaxStandPort->pInternalBufferStorage[i]->nInputPortIndex  = openmaxStandPort->sPortParam.nPortIndex;
        		openmaxStandPort->pInternalBufferStorage[i]->nOutputPortIndex = openmaxStandPort->nTunneledPort;
        	} else {
        		openmaxStandPort->pInternalBufferStorage[i]->nInputPortIndex  = openmaxStandPort->nTunneledPort;
        		openmaxStandPort->pInternalBufferStorage[i]->nOutputPortIndex = openmaxStandPort->sPortParam.nPortIndex;
        	}
        	break;
        }
      }
      if(eError!=OMX_ErrorNone) {
        free(pBuffer);
        DEBUG(IJPE_MESSAGES | DEB_LEV_PARAMS, "%s() free: %p\n", __func__, pBuffer);
        pBuffer = NULL;
        DEBUG(IJPE_MESSAGES | DEB_LEV_ERR,"%s Tunneled Component Couldn't Use Buffer err = %x \n",__func__,(int)eError);
        return eError;
      }
      openmaxStandPort->bBufferStateAllocated[i] = BUFFER_ALLOCATED;
      openmaxStandPort->nNumAssignedBuffers++;
      DEBUG(IJPE_MESSAGES | DEB_LEV_PARAMS, "openmaxStandPort->nNumAssignedBuffers %i\n", (int)openmaxStandPort->nNumAssignedBuffers);

      if (openmaxStandPort->sPortParam.nBufferCountActual == openmaxStandPort->nNumAssignedBuffers) {
        openmaxStandPort->sPortParam.bPopulated = OMX_TRUE;
        openmaxStandPort->bIsFullOfBuffers = OMX_TRUE;
        DEBUG(IJPE_MESSAGES | DEB_LEV_SIMPLE_SEQ, "%s nPortIndex=%d\n",__func__, (int)nPortIndex);
      }
      errQue = queue(openmaxStandPort->pBufferQueue, openmaxStandPort->pInternalBufferStorage[i]);
      if (errQue) {
    	  /* /TODO the queue is full. This can be handled in a fine way with
    	   * some retrials, or other checking. For the moment this is a critical error
    	   * and simply causes the failure of this call
    	   */
    	  return OMX_ErrorInsufficientResources;
      }
    }
  }
  DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s for port %p. Allocated all the buffers\n", __func__, openmaxStandPort);
  return OMX_ErrorNone;
}

OMX_ERRORTYPE jpegenc_image_port_Constructor(OMX_COMPONENTTYPE *openmaxStandComp, omx_base_PortType **openmaxStandPort, OMX_U32 nPortIndex, OMX_BOOL isInput)
{
  DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for port %p\n", __func__, openmaxStandPort);
  if (!(*openmaxStandPort))
    *openmaxStandPort = calloc(1, sizeof(omx_base_image_PortType));
  if (!(*openmaxStandPort)) {
    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s for port %p, Insufficient Resources\n", __func__, openmaxStandPort);
    return OMX_ErrorInsufficientResources;
  }
  DEBUG(IJPE_MESSAGES | DEB_LEV_PARAMS, "%s()line-%d _OMX_Calloc: %p, size=%u\n", __func__, __LINE__, *openmaxStandPort, (unsigned int)sizeof(omx_base_image_PortType));

  base_image_port_Constructor(openmaxStandComp, openmaxStandPort, nPortIndex, isInput);

  (*openmaxStandPort)->PortDestructor = jpegenc_image_port_Destructor;
  (*openmaxStandPort)->Port_AllocateBuffer = base_port_AllocateDmemBuffer;
  (*openmaxStandPort)->Port_UseBuffer = base_port_UseDmemBuffer;
  (*openmaxStandPort)->Port_FreeBuffer = base_port_FreeDmemBuffer;
  (*openmaxStandPort)->Port_AllocateTunnelBuffer = base_port_AllocateTunnelDmemBuffer;
  (*openmaxStandPort)->Port_FreeTunnelBuffer = base_port_FreeTunnelDmemBuffer;

  DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s for port %p\n", __func__, openmaxStandPort);
  return OMX_ErrorNone;
}

OMX_ERRORTYPE jpegenc_align_image_port_Constructor(OMX_COMPONENTTYPE *openmaxStandComp, omx_base_PortType **openmaxStandPort, OMX_U32 nPortIndex, OMX_BOOL isInput)
{
  DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for port %p\n", __func__, openmaxStandPort);
  if (!(*openmaxStandPort)) {
    *openmaxStandPort = calloc(1, sizeof(omx_base_image_PortType));
    DEBUG(IJPE_MESSAGES | DEB_LEV_PARAMS, "%s()line-%d _OMX_Calloc: %p, size=%u\n", __func__, __LINE__, *openmaxStandPort, (unsigned int)sizeof(omx_base_image_PortType));
  }
  if (!(*openmaxStandPort)) {
    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s for port %p, Insufficient Resources\n", __func__, openmaxStandPort);
    return OMX_ErrorInsufficientResources;
  }

  base_image_port_Constructor(openmaxStandComp, openmaxStandPort, nPortIndex, isInput);

  (*openmaxStandPort)->PortDestructor = base_port_Destructor;
  (*openmaxStandPort)->Port_AllocateBuffer = jpegenc_align_port_AllocateBuffer;
  (*openmaxStandPort)->Port_UseBuffer = base_port_UseBuffer;
  (*openmaxStandPort)->Port_FreeBuffer = base_port_FreeBuffer;
  (*openmaxStandPort)->Port_AllocateTunnelBuffer = jpegenc_align_port_AllocateTunnelBuffer;
  (*openmaxStandPort)->Port_FreeTunnelBuffer = base_port_FreeTunnelBuffer;

  DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s for port %p\n", __func__, openmaxStandPort);
  return OMX_ErrorNone;
}

OMX_ERRORTYPE jpegenc_image_port_Destructor(omx_base_PortType *openmaxStandPort)
{
  DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for port %p\n", __func__, openmaxStandPort);
  return base_image_port_Destructor(openmaxStandPort);
}

OMX_ERRORTYPE jpegenc_video_port_Constructor(OMX_COMPONENTTYPE *openmaxStandComp, omx_base_PortType **openmaxStandPort, OMX_U32 nPortIndex, OMX_BOOL isInput)
{
  DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for port %p\n", __func__, openmaxStandPort);
  if (!(*openmaxStandPort))
    *openmaxStandPort = calloc(1, sizeof(omx_base_video_PortType));
  if (!(*openmaxStandPort)) {
    DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s for port %p, Insufficient Resources\n", __func__, openmaxStandPort);
    return OMX_ErrorInsufficientResources;
  }
  DEBUG(IJPE_MESSAGES | DEB_LEV_PARAMS, "%s()line-%d _OMX_Calloc: %p, size=%u\n", __func__, __LINE__, *openmaxStandPort, (unsigned int)sizeof(omx_base_video_PortType));

  base_video_port_Constructor(openmaxStandComp, openmaxStandPort, nPortIndex, isInput);

  (*openmaxStandPort)->PortDestructor = jpegenc_video_port_Destructor;
  (*openmaxStandPort)->Port_AllocateBuffer = base_port_AllocateDmemBuffer;
  (*openmaxStandPort)->Port_UseBuffer = base_port_UseDmemBuffer;
  (*openmaxStandPort)->Port_FreeBuffer = base_port_FreeDmemBuffer;
  (*openmaxStandPort)->Port_AllocateTunnelBuffer = base_port_AllocateTunnelDmemBuffer;
  (*openmaxStandPort)->Port_FreeTunnelBuffer = base_port_FreeTunnelDmemBuffer;

  DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s for port %p\n", __func__, openmaxStandPort);
  return OMX_ErrorNone;
}

OMX_ERRORTYPE jpegenc_video_port_Destructor(omx_base_PortType *openmaxStandPort)
{
  DEBUG(IJPE_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for port %p\n", __func__, openmaxStandPort);
  return base_video_port_Destructor(openmaxStandPort);
}
