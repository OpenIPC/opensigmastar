/**
  src/base/omx_base_port.c

  Base class for OpenMAX ports to be used in derived components.

  Copyright (C) 2007-2009 STMicroelectronics
  Copyright (C) 2007-2009 Nokia Corporation and/or its subsidiary(-ies).

  Changed for SigmaStar infinity3, see userspace/infinity3/libOMX_BELA/CHANGES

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

#include <string.h>
#include <unistd.h>
#include <sys/time.h>
#include <omxcore.h>
#include <OMX_Core.h>
#include <OMX_Component.h>

#include "omx_base_component.h"
#include "omx_base_port.h"
#include "omx_mst_private.h"

/** The default value for the number of needed buffers for each port. */
#define DEFAULT_NUMBER_BUFFERS_PER_PORT 2
/** The default value for the minimum number of needed buffers for each port. */
#define DEFAULT_MIN_NUMBER_BUFFERS_PER_PORT 2

#define NUM_VENC_DMEM_ID 64
#define NUM_BUFFER_TS_INFO 10
#define OMX_PROP_DEBUG_TS "mstar.OMX.debug.ts"

typedef struct OMX_BUFFER_TS_INFO {
  OMX_TICKS nTimeStamp;
  OMX_TICKS VSRC_ReturnTS;
  OMX_TICKS VSPL_SendTS;
  OMX_TICKS VSPL_ReturnTS[3];
  OMX_TICKS VENC_SendTS[4];
  OMX_TICKS VENC_ReturnTS[4];
} OMX_BUFFER_TS_INFO;

static pthread_mutex_t DMemNameLock = PTHREAD_MUTEX_INITIALIZER;
void *gVENCDmenId[NUM_VENC_DMEM_ID];
OMX_BUFFER_TS_INFO BufferTSInfo[NUM_BUFFER_TS_INFO];
OMX_U32 BufferTSIndex = 0;

/** Finds a free number for a buffer of direct memory and writes the name of that buffer.
 * Full HD inputs (MS) use all numbers, smaller ones (SS) start at 16,
 * encoder outputs start at 32 or, up to 640x720 bytes, at 48.
 */
static int get_encoder_input_dmem_name(OMX_U32 nBufferSize, char** DmemName) {
  int i;
  int start_id = 0;
  int dmem_id = -1;

  pthread_mutex_lock(&DMemNameLock);
  if (nBufferSize < 1280*720*3/2)
    start_id = 16;
  for (i = start_id; i < NUM_VENC_DMEM_ID; i++) {
    if (gVENCDmenId[i] == NULL) {
      dmem_id = i;
      break;
    }
  }
  pthread_mutex_unlock(&DMemNameLock);

  if (dmem_id >= 0) {
    if (nBufferSize < 1280*720*3/2)
      snprintf(*DmemName, 15, "SS-%.2d", dmem_id);
    else
      snprintf(*DmemName, 15, "MS-%.2d", dmem_id);
  }
  return dmem_id;
}

static int get_encoder_output_dmem_name(OMX_U32 nBufferSize, char** DmemName) {
  int i;
  int dmem_id = -1;

  pthread_mutex_lock(&DMemNameLock);
  if (nBufferSize > 640*720) {
    for (i = 32; i < NUM_VENC_DMEM_ID; i++) {
      if (gVENCDmenId[i] == NULL) {
        dmem_id = i;
        break;
      }
    }
  } else {
    for (i = 48; i < NUM_VENC_DMEM_ID; i++) {
      if (gVENCDmenId[i] == NULL) {
        dmem_id = i;
        break;
      }
    }
  }
  pthread_mutex_unlock(&DMemNameLock);

  if (dmem_id >= 0)
    snprintf(*DmemName, 15, "VENC-%.2d", dmem_id);
  return dmem_id;
}

static unsigned long long get_sys_time(void) {
  struct timeval tv;
  unsigned long long timestamp;

  gettimeofday(&tv, NULL);
  timestamp = (unsigned long long)tv.tv_sec * 1000000 + tv.tv_usec;
  return timestamp / 1000;
}

OMX_U32 GetBufferFlowIndex(OMX_TICKS nTimeStamp) {
  OMX_U32 nBufIndex;

  for (nBufIndex = 0; nBufIndex < NUM_BUFFER_TS_INFO; nBufIndex++) {
    if (BufferTSInfo[nBufIndex].nTimeStamp == nTimeStamp)
      return nBufIndex;
  }
  return -1;
}

OMX_ERRORTYPE UpdateSendBufferTS(omx_base_PortType *openmaxStandPort, OMX_BUFFERHEADERTYPE* pBuffer) {
  OMX_COMPONENTTYPE* omxComponent = openmaxStandPort->standCompContainer;
  omx_base_component_PrivateType* omx_base_component_Private = (omx_base_component_PrivateType*)omxComponent->pComponentPrivate;
  char PropKey[32] = OMX_PROP_DEBUG_TS;
  char PropValue[32] = {0};

  _OMX_PropertyGet(PropKey, PropValue, "0");
  if (strcmp(PropValue, "0") != 0 && pBuffer->nFilledLen != 0) {
    OMX_U32 nBufIndex = GetBufferFlowIndex(pBuffer->nTimeStamp);

    if (strncmp(omx_base_component_Private->name, "OMX.mstar.video.splitter", strlen("OMX.mstar.video.splitter")) == 0) {
      BufferTSInfo[nBufIndex].VSPL_SendTS = _OMX_GetSystemTime(OMX_SYSTIME_US);
    } else if (strcmp(omx_base_component_Private->name, "OMX.mstar.mfe.h264") == 0 ||
               strcmp(omx_base_component_Private->name, "OMX.mstar.vhe.h265") == 0 ||
               strcmp(omx_base_component_Private->name, "OMX.mstar.video_encoder.mjpeg") == 0) {
      omx_base_PortType *InputPort = omx_base_component_Private->ports[0];
      omx_base_component_PrivateType* pTunneledCompPriv = ((OMX_COMPONENTTYPE*)InputPort->hTunneledComponent)->pComponentPrivate;
      OMX_U32 nTunneledPort = InputPort->nTunneledPort;

      BufferTSInfo[nBufIndex].VENC_SendTS[nTunneledPort] = _OMX_GetSystemTime(OMX_SYSTIME_US);
      DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: pTunneledCompPriv = %s, nTunneledPort = %lu\n", __func__, __LINE__, pTunneledCompPriv->name, nTunneledPort);
    }
    DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: nBufIndex = %lu, TS = %lld, VSPL = %lld, VENC = %lld %lld %lld %lld\n", __func__, __LINE__,
        nBufIndex, BufferTSInfo[nBufIndex].nTimeStamp, BufferTSInfo[nBufIndex].VSPL_SendTS,
        BufferTSInfo[nBufIndex].VENC_SendTS[0], BufferTSInfo[nBufIndex].VENC_SendTS[1],
        BufferTSInfo[nBufIndex].VENC_SendTS[2], BufferTSInfo[nBufIndex].VENC_SendTS[3]);
  }
  return OMX_ErrorNone;
}

OMX_ERRORTYPE UpdateReturnBufferTS(omx_base_PortType *openmaxStandPort, OMX_BUFFERHEADERTYPE* pBuffer) {
  OMX_COMPONENTTYPE* omxComponent = openmaxStandPort->standCompContainer;
  omx_base_component_PrivateType* omx_base_component_Private = (omx_base_component_PrivateType*)omxComponent->pComponentPrivate;
  char PropKey[32] = OMX_PROP_DEBUG_TS;
  char PropValue[32] = {0};

  _OMX_PropertyGet(PropKey, PropValue, "0");
  if (strcmp(PropValue, "0") != 0 && pBuffer->nFilledLen != 0) {
    OMX_U32 nBufIndex = GetBufferFlowIndex(pBuffer->nTimeStamp);

    if (nBufIndex == -1) {
      nBufIndex = BufferTSIndex;
      DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "%s LINE %d: nBufIndex = %lu, TS = %lld, VSRC = %5lld, VSPL = %5lld %5lld %5lld, VENC = %5lld %5lld %5lld %5lld\n", __func__, __LINE__,
          nBufIndex, BufferTSInfo[nBufIndex].nTimeStamp, BufferTSInfo[nBufIndex].VSRC_ReturnTS,
          BufferTSInfo[nBufIndex].VSPL_ReturnTS[0], BufferTSInfo[nBufIndex].VSPL_ReturnTS[1], BufferTSInfo[nBufIndex].VSPL_ReturnTS[2],
          BufferTSInfo[nBufIndex].VENC_ReturnTS[0], BufferTSInfo[nBufIndex].VENC_ReturnTS[1],
          BufferTSInfo[nBufIndex].VENC_ReturnTS[2], BufferTSInfo[nBufIndex].VENC_ReturnTS[3]);

      memset(&BufferTSInfo[nBufIndex], 0, sizeof(OMX_BUFFER_TS_INFO));
      BufferTSInfo[nBufIndex].nTimeStamp = pBuffer->nTimeStamp;
      BufferTSIndex = (BufferTSIndex + 1) % NUM_BUFFER_TS_INFO;
      DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: nBufIndex = %lu, BufferTSIndex = %lu\n", __func__, __LINE__, nBufIndex, BufferTSIndex);
    }

    if (strncmp(omx_base_component_Private->name, "OMX.mstar.video_src", strlen("OMX.mstar.video_src")) == 0) {
      BufferTSInfo[nBufIndex].VSRC_ReturnTS = _OMX_GetSystemTime(OMX_SYSTIME_US) - BufferTSInfo[nBufIndex].nTimeStamp;
    } else if (strncmp(omx_base_component_Private->name, "OMX.mstar.video.splitter", strlen("OMX.mstar.video.splitter")) == 0) {
      OMX_U32 nPortIndex = openmaxStandPort->sPortParam.nPortIndex;

      BufferTSInfo[nBufIndex].VSPL_ReturnTS[nPortIndex - 1] = _OMX_GetSystemTime(OMX_SYSTIME_US) - BufferTSInfo[nBufIndex].VSPL_SendTS;
      if (nPortIndex == 2)
        BufferTSInfo[nBufIndex].VSPL_ReturnTS[1] -= BufferTSInfo[nBufIndex].VSPL_ReturnTS[0];
      else if (nPortIndex == 3)
        BufferTSInfo[nBufIndex].VSPL_ReturnTS[2] -= BufferTSInfo[nBufIndex].VSPL_ReturnTS[1] + BufferTSInfo[nBufIndex].VSPL_ReturnTS[0];
    } else if (strcmp(omx_base_component_Private->name, "OMX.mstar.mfe.h264") == 0 ||
               strcmp(omx_base_component_Private->name, "OMX.mstar.vhe.h265") == 0 ||
               strcmp(omx_base_component_Private->name, "OMX.mstar.video_encoder.mjpeg") == 0) {
      omx_base_PortType *InputPort = omx_base_component_Private->ports[0];
      omx_base_component_PrivateType* pTunneledCompPriv = ((OMX_COMPONENTTYPE*)InputPort->hTunneledComponent)->pComponentPrivate;
      OMX_U32 nTunneledPort = InputPort->nTunneledPort;

      BufferTSInfo[nBufIndex].VENC_ReturnTS[nTunneledPort] = _OMX_GetSystemTime(OMX_SYSTIME_US) - BufferTSInfo[nBufIndex].VENC_SendTS[nTunneledPort];
      DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: pTunneledCompPriv = %s, nTunneledPort = %lu\n", __func__, __LINE__, pTunneledCompPriv->name, nTunneledPort);
    }
  }
  return OMX_ErrorNone;
}

/**
  * @brief The base contructor for the generic OpenMAX ST port
  *
  * This function is executed by the component that uses a port.
  * The parameter contains the info about the component.
  * It takes care of constructing the instance of the port and
  * every object needed by the base port.
  *
  * @param openmaxStandComp in the component that holds the port
  * @param openmaxStandPort the ST port to be initialized
  * @param nPortIndex the index of the port
  * @param isInput specifies if the port is an input or an output
  *
  * @return OMX_ErrorInsufficientResources if a memory allocation fails
  */

OMX_ERRORTYPE base_port_Constructor(OMX_COMPONENTTYPE *openmaxStandComp,omx_base_PortType **openmaxStandPort,OMX_U32 nPortIndex, OMX_BOOL isInput) {

	DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for component %p\n", __func__, openmaxStandComp);

  // create ports, but only if the subclass hasn't done it
  if (!(*openmaxStandPort)) {
    *openmaxStandPort = calloc(1,sizeof (omx_base_PortType));
  }

  if (!(*openmaxStandPort)) {
		DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "Out of %s for component %p for a lack of resources\n", __func__, openmaxStandComp);
		return OMX_ErrorInsufficientResources;
  }

  (*openmaxStandPort)->hTunneledComponent = NULL;
  (*openmaxStandPort)->nTunnelFlags=0;
  (*openmaxStandPort)->nTunneledPort=0;
  (*openmaxStandPort)->eBufferSupplier=OMX_BufferSupplyUnspecified;
  (*openmaxStandPort)->nNumTunnelBuffer=0;

  if((*openmaxStandPort)->pAllocSem==NULL) {
    (*openmaxStandPort)->pAllocSem = calloc(1,sizeof(tsem_t));
    if((*openmaxStandPort)->pAllocSem==NULL) {
      return OMX_ErrorInsufficientResources;
    }
    tsem_init((*openmaxStandPort)->pAllocSem, 0);
  }
  (*openmaxStandPort)->nNumBufferFlushed=0;
  (*openmaxStandPort)->bIsPortFlushed=OMX_FALSE;
  /** Allocate and initialize buffer queue */
  if(!(*openmaxStandPort)->pBufferQueue) {
    (*openmaxStandPort)->pBufferQueue = calloc(1,sizeof(queue_t));
    if((*openmaxStandPort)->pBufferQueue==NULL) return OMX_ErrorInsufficientResources;
    queue_init((*openmaxStandPort)->pBufferQueue);
  }
  /*Allocate and initialise port semaphores*/
  if(!(*openmaxStandPort)->pBufferSem) {
    (*openmaxStandPort)->pBufferSem = calloc(1,sizeof(tsem_t));
    if((*openmaxStandPort)->pBufferSem==NULL) return OMX_ErrorInsufficientResources;
    tsem_init((*openmaxStandPort)->pBufferSem, 0);
  }

  if(!(*openmaxStandPort)->pProcessedBufferQueue) {
    (*openmaxStandPort)->pProcessedBufferQueue = calloc(1,sizeof(queue_t));
    if((*openmaxStandPort)->pProcessedBufferQueue==NULL) return OMX_ErrorInsufficientResources;
    queue_init((*openmaxStandPort)->pProcessedBufferQueue);
  }
  if(!(*openmaxStandPort)->pProcessedBufferSem) {
    (*openmaxStandPort)->pProcessedBufferSem = calloc(1,sizeof(tsem_t));
    if((*openmaxStandPort)->pProcessedBufferSem==NULL) return OMX_ErrorInsufficientResources;
    tsem_init((*openmaxStandPort)->pProcessedBufferSem, 0);
  }

  (*openmaxStandPort)->nNumAssignedBuffers=0;
  setHeader(&(*openmaxStandPort)->sPortParam, sizeof (OMX_PARAM_PORTDEFINITIONTYPE));
  (*openmaxStandPort)->sPortParam.nPortIndex = nPortIndex;
  (*openmaxStandPort)->sPortParam.nBufferCountActual = DEFAULT_NUMBER_BUFFERS_PER_PORT;
  (*openmaxStandPort)->sPortParam.nBufferCountMin = DEFAULT_MIN_NUMBER_BUFFERS_PER_PORT;
  (*openmaxStandPort)->sPortParam.bEnabled = OMX_TRUE;
  (*openmaxStandPort)->sPortParam.bPopulated = OMX_FALSE;
  (*openmaxStandPort)->sPortParam.eDir  =  (isInput == OMX_TRUE)?OMX_DirInput:OMX_DirOutput;

  (*openmaxStandPort)->standCompContainer=openmaxStandComp;
  (*openmaxStandPort)->bIsTransientToEnabled=OMX_FALSE;
  (*openmaxStandPort)->bIsTransientToDisabled=OMX_FALSE;
  (*openmaxStandPort)->bIsFullOfBuffers=OMX_FALSE;
  (*openmaxStandPort)->bIsEmptyOfBuffers=OMX_FALSE;
  (*openmaxStandPort)->bBufferStateAllocated = NULL;
  (*openmaxStandPort)->pInternalBufferStorage = NULL;

  (*openmaxStandPort)->PortDestructor = &base_port_Destructor;
  (*openmaxStandPort)->Port_AllocateBuffer = &base_port_AllocateBuffer;
  (*openmaxStandPort)->Port_UseBuffer = &base_port_UseBuffer;
  (*openmaxStandPort)->Port_FreeBuffer = &base_port_FreeBuffer;
  (*openmaxStandPort)->Port_DisablePort = &base_port_DisablePort;
  (*openmaxStandPort)->Port_EnablePort = &base_port_EnablePort;
  (*openmaxStandPort)->Port_SendBufferFunction = &base_port_SendBufferFunction;
  (*openmaxStandPort)->FlushProcessingBuffers = &base_port_FlushProcessingBuffers;
  (*openmaxStandPort)->ReturnBufferFunction = &base_port_ReturnBufferFunction;
  (*openmaxStandPort)->ComponentTunnelRequest = &base_port_ComponentTunnelRequest;
  (*openmaxStandPort)->Port_AllocateTunnelBuffer = &base_port_AllocateTunnelBuffer;
  (*openmaxStandPort)->Port_FreeTunnelBuffer = &base_port_FreeTunnelBuffer;
  (*openmaxStandPort)->bIsDestroying = OMX_FALSE;
  (*openmaxStandPort)->fps_duration = 0;
  (*openmaxStandPort)->fps_framecounts = 0;
  (*openmaxStandPort)->last_frame_time = 0;
  (*openmaxStandPort)->max_frame_duration = 0;
  (*openmaxStandPort)->out_fps_duration = 0;
  (*openmaxStandPort)->out_fps_framecounts = 0;
  (*openmaxStandPort)->out_last_frame_time = 0;
  (*openmaxStandPort)->out_max_frame_duration = 0;
  (*openmaxStandPort)->nBufProcessTime = 0;
  pthread_mutex_init(&((*openmaxStandPort)->exitMutex), NULL);


  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s for component %p\n", __func__, openmaxStandComp);
  return OMX_ErrorNone;
}

OMX_ERRORTYPE base_port_Destructor(omx_base_PortType *openmaxStandPort){
	DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for port %p\n", __func__, openmaxStandPort);

	if(openmaxStandPort->pAllocSem) {
		pthread_mutex_lock(&openmaxStandPort->exitMutex);
		openmaxStandPort->bIsDestroying = OMX_TRUE;
		pthread_mutex_unlock(&openmaxStandPort->exitMutex);
/** TODO This semaphore, if activated, can cause memory leaks.
 * It can be necessary to avoid to wait forever if the other component in tunnel
 * doesn't perform required actions. This operation can be timed but can cause problems.
 * Currently it is left commented for reference.
//		tsem_up(openmaxStandPort->pAllocSem);
 */
		tsem_deinit(openmaxStandPort->pAllocSem);
		free(openmaxStandPort->pAllocSem);
		openmaxStandPort->pAllocSem=NULL;
	}
	/** Allocate and initialize buffer queue */
	if(openmaxStandPort->pBufferQueue) {
		queue_deinit(openmaxStandPort->pBufferQueue);
		free(openmaxStandPort->pBufferQueue);
		openmaxStandPort->pBufferQueue=NULL;
	}
	/*Allocate and initialize port semaphores*/
	if(openmaxStandPort->pBufferSem) {
		tsem_deinit(openmaxStandPort->pBufferSem);
		free(openmaxStandPort->pBufferSem);
		openmaxStandPort->pBufferSem=NULL;
	}

	if(openmaxStandPort->pProcessedBufferQueue) {
		queue_deinit(openmaxStandPort->pProcessedBufferQueue);
		free(openmaxStandPort->pProcessedBufferQueue);
		openmaxStandPort->pProcessedBufferQueue=NULL;
	}
	if(openmaxStandPort->pProcessedBufferSem) {
		tsem_deinit(openmaxStandPort->pProcessedBufferSem);
		free(openmaxStandPort->pProcessedBufferSem);
		openmaxStandPort->pProcessedBufferSem=NULL;
	}

	pthread_mutex_destroy(&openmaxStandPort->exitMutex);

	free(openmaxStandPort);
	openmaxStandPort = NULL;
	DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s for port %p\n", __func__, openmaxStandPort);
	return OMX_ErrorNone;
}

/** @brief Releases buffers under processing.
 * This function must be implemented in the derived classes, for the
 * specific processing
 */
OMX_ERRORTYPE base_port_FlushProcessingBuffers(omx_base_PortType *openmaxStandPort) {
  omx_base_component_PrivateType* omx_base_component_Private;
  OMX_BUFFERHEADERTYPE* pBuffer;
  int errQue;

	DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for port %p\n", __func__, openmaxStandPort);
  omx_base_component_Private = (omx_base_component_PrivateType*)openmaxStandPort->standCompContainer->pComponentPrivate;
  DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "%s LINE %d: E Comp = %s(%p), PortIndex = %ld, Flag = %ld, Dir = %d\n", __func__, __LINE__,
      omx_base_component_Private->name, omx_base_component_Private,
      openmaxStandPort->sPortParam.nPortIndex, openmaxStandPort->nTunnelFlags, openmaxStandPort->sPortParam.eDir);

  if(openmaxStandPort->sPortParam.eDomain!=OMX_PortDomainOther) { /* clock buffers not used in the clients buffer managment function */
    pthread_mutex_lock(&omx_base_component_Private->flush_mutex);
    openmaxStandPort->bIsPortFlushed=OMX_TRUE;
    /*Signal the buffer management thread of port flush,if it is waiting for buffers*/
    if(omx_base_component_Private->bMgmtSem->semval==0) {
      tsem_up(omx_base_component_Private->bMgmtSem);
    }

    if(omx_base_component_Private->state != OMX_StateExecuting ) {
      /*Waiting at paused state*/
      tsem_signal(omx_base_component_Private->bStateSem);
    }
    DEBUG(BELA_MESSAGES | DEB_LEV_FULL_SEQ, "In %s waiting for flush all condition port index =%d\n", __func__,(int)openmaxStandPort->sPortParam.nPortIndex);
    /* Wait until flush is completed */
    pthread_mutex_unlock(&omx_base_component_Private->flush_mutex);
    tsem_down(omx_base_component_Private->flush_all_condition);
  }
DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s flushed all the buffers under processing\n", __func__);

  tsem_reset(omx_base_component_Private->bMgmtSem);

  /* Flush all the buffers not under processing */
  while (openmaxStandPort->pBufferSem->semval > 0) {
    DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "In %s TFlag=%x Flusing Port=%d,Semval=%d Qelem=%d\n",
    __func__,(int)openmaxStandPort->nTunnelFlags,(int)openmaxStandPort->sPortParam.nPortIndex,
    (int)openmaxStandPort->pBufferSem->semval,(int)openmaxStandPort->pBufferQueue->nelem);

    tsem_down(openmaxStandPort->pBufferSem);
    pBuffer = dequeue(openmaxStandPort->pBufferQueue);
    if (pBuffer == NULL) {
      DEBUG(ALL_MESS_SHOW, "In %s Discard NULL Buffer LINE %d:\n", __func__, __LINE__);
      continue;
    }
    if (PORT_IS_TUNNELED(openmaxStandPort) && !PORT_IS_BUFFER_SUPPLIER(openmaxStandPort)) {
      DEBUG(BELA_MESSAGES | DEB_LEV_FULL_SEQ, "In %s: Comp %s is returning io:%d buffer\n",
        __func__,omx_base_component_Private->name,(int)openmaxStandPort->sPortParam.nPortIndex);
      if (openmaxStandPort->sPortParam.eDir == OMX_DirInput) {
        ((OMX_COMPONENTTYPE*)(openmaxStandPort->hTunneledComponent))->FillThisBuffer(openmaxStandPort->hTunneledComponent, pBuffer);
      } else {
        ((OMX_COMPONENTTYPE*)(openmaxStandPort->hTunneledComponent))->EmptyThisBuffer(openmaxStandPort->hTunneledComponent, pBuffer);
      }
    } else if (PORT_IS_TUNNELED_N_BUFFER_SUPPLIER(openmaxStandPort)) {
        errQue = queue(openmaxStandPort->pBufferQueue,pBuffer);
        if (errQue) {
      	  /* /TODO the queue is full. This can be handled in a fine way with
      	   * some retrials, or other checking. For the moment this is a critical error
      	   * and simply causes the failure of this call
      	   */
      	  return OMX_ErrorInsufficientResources;
        }
    } else {
      (*(openmaxStandPort->BufferProcessedCallback))(
        openmaxStandPort->standCompContainer,
        omx_base_component_Private->callbackData,
        pBuffer);
    }
  }
  /*Port is tunneled and supplier and didn't received all it's buffer then wait for the buffers*/
  if (PORT_IS_TUNNELED_N_BUFFER_SUPPLIER(openmaxStandPort)) {
    while(openmaxStandPort->pBufferQueue->nelem!= openmaxStandPort->nNumAssignedBuffers){
      DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "In %s buffer qelem = %d < %lu, waiting for all buffer return.\n",__func__,
          openmaxStandPort->pBufferQueue->nelem, openmaxStandPort->nNumAssignedBuffers);
      tsem_down(openmaxStandPort->pBufferSem);
    }
    tsem_reset(openmaxStandPort->pBufferSem);
  }

  pthread_mutex_lock(&omx_base_component_Private->flush_mutex);
  openmaxStandPort->bIsPortFlushed=OMX_FALSE;
  pthread_mutex_unlock(&omx_base_component_Private->flush_mutex);

  tsem_up(omx_base_component_Private->flush_condition);

  DEBUG(BELA_MESSAGES | DEB_LEV_FULL_SEQ, "Out %s Port Index=%d bIsPortFlushed=%d Component %s\n", __func__,
    (int)openmaxStandPort->sPortParam.nPortIndex,(int)openmaxStandPort->bIsPortFlushed,omx_base_component_Private->name);

  DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "In %s TFlag=%x Qelem=%d BSem=%d bMgmtsem=%d component=%s\n", __func__,
    (int)openmaxStandPort->nTunnelFlags,
    (int)openmaxStandPort->pBufferQueue->nelem,
    (int)openmaxStandPort->pBufferSem->semval,
    (int)omx_base_component_Private->bMgmtSem->semval,
    omx_base_component_Private->name);

  DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "%s LINE %d: X Comp = %s(%p), PortIndex = %ld, Flag = %ld, Dir = %d\n", __func__, __LINE__,
      omx_base_component_Private->name, omx_base_component_Private,
      openmaxStandPort->sPortParam.nPortIndex, openmaxStandPort->nTunnelFlags, openmaxStandPort->sPortParam.eDir);
  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s Port %p Index=%d\n", __func__, openmaxStandPort, (int)openmaxStandPort->sPortParam.nPortIndex);
  return OMX_ErrorNone;
}

/** @brief Disables the port.
 *
 * This function is called due to a request by the IL client
 *
 * @param openmaxStandPort the reference to the port
 *
 */
OMX_ERRORTYPE base_port_DisablePort(omx_base_PortType *openmaxStandPort) {
  omx_base_component_PrivateType* omx_base_component_Private;
  OMX_ERRORTYPE err=OMX_ErrorNone;

  omx_base_component_Private = (omx_base_component_PrivateType*)openmaxStandPort->standCompContainer->pComponentPrivate;

  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s Port %p Index=%d\n", __func__, openmaxStandPort, (int)openmaxStandPort->sPortParam.nPortIndex);
  DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "%s LINE %d: E Comp = %s(%p), PortIndex = %ld, Flag = %ld, Dir = %d\n", __func__, __LINE__,
      omx_base_component_Private->name, omx_base_component_Private,
      openmaxStandPort->sPortParam.nPortIndex, openmaxStandPort->nTunnelFlags, openmaxStandPort->sPortParam.eDir);
  if (! PORT_IS_ENABLED(openmaxStandPort)) {
    return OMX_ErrorNone;
  }

  if(omx_base_component_Private->state!=OMX_StateLoaded) {
    if(!PORT_IS_BUFFER_SUPPLIER(openmaxStandPort)) {
      /*Signal Buffer Mgmt Thread if it's holding any buffer*/
      if(omx_base_component_Private->bMgmtSem->semval==0) {
        tsem_up(omx_base_component_Private->bMgmtSem);
      }
      /*Wait till all buffers are freed*/
      tsem_down(openmaxStandPort->pAllocSem);
      tsem_reset(omx_base_component_Private->bMgmtSem);
    } else {
      /*Since port is being disabled then remove buffers from the queue*/
      while(openmaxStandPort->pBufferQueue->nelem > 0) {
        DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "%s LINE %d: Comp = %s, nPortIndex = %ld, nelem = %d\n", __func__, __LINE__,
            omx_base_component_Private->name, openmaxStandPort->sPortParam.nPortIndex, getquenelem(openmaxStandPort->pBufferQueue));
        if (dequeue(openmaxStandPort->pBufferQueue) == NULL) {
          DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "Dequeue BufferQueue failed.\n");
          queue_deinit(openmaxStandPort->pBufferQueue);
          queue_init(openmaxStandPort->pBufferQueue);
          DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "Reset BufferQueue!!\n");
          break;
        }
      }

      err = openmaxStandPort->Port_FreeTunnelBuffer(openmaxStandPort,openmaxStandPort->sPortParam.nPortIndex);
      if(err!=OMX_ErrorNone) {
        DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s Freeing Tunnel Buffer Error=%x\n",__func__,err);
      }
      DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "In %s Qelem=%d\n", __func__,openmaxStandPort->pBufferQueue->nelem);
    }
  }

  DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "In %s TFlag=%x Qelem=%d BSem=%d bMgmtsem=%d component=%s\n", __func__,
    (int)openmaxStandPort->nTunnelFlags,
    (int)openmaxStandPort->pBufferQueue->nelem,
    (int)openmaxStandPort->pBufferSem->semval,
    (int)omx_base_component_Private->bMgmtSem->semval,
    omx_base_component_Private->name);
  openmaxStandPort->bIsTransientToDisabled = OMX_FALSE;
  openmaxStandPort->sPortParam.bEnabled = OMX_FALSE;
  DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "%s LINE %d: X Comp = %s(%p), PortIndex = %ld, Flag = %ld, Dir = %d\n", __func__, __LINE__,
      omx_base_component_Private->name, omx_base_component_Private,
      openmaxStandPort->sPortParam.nPortIndex, openmaxStandPort->nTunnelFlags, openmaxStandPort->sPortParam.eDir);
  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s Port Index=%d isEnabled=%d\n", __func__,
    (int)openmaxStandPort->sPortParam.nPortIndex,
    (int)openmaxStandPort->sPortParam.bEnabled);
  return err;
}

/** @brief Enables the port.
 *
 * This function is called due to a request by the IL client
 *
 * @param openmaxStandPort the reference to the port
 *
 */
OMX_ERRORTYPE base_port_EnablePort(omx_base_PortType *openmaxStandPort) {
  omx_base_component_PrivateType* omx_base_component_Private;
  OMX_ERRORTYPE err=OMX_ErrorNone;

  omx_base_component_Private = (omx_base_component_PrivateType*)openmaxStandPort->standCompContainer->pComponentPrivate;

  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s Port %p Index=%d\n", __func__, openmaxStandPort, (int)openmaxStandPort->sPortParam.nPortIndex);
  DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: Comp = %s(%p), PortIndex = %ld, Flag = %ld, Dir = %d\n", __func__, __LINE__,
      omx_base_component_Private->name, omx_base_component_Private,
      openmaxStandPort->sPortParam.nPortIndex, openmaxStandPort->nTunnelFlags, openmaxStandPort->sPortParam.eDir);
  if (PORT_IS_ENABLED(openmaxStandPort)) {
	  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s for port %p\n", __func__, openmaxStandPort);
    return OMX_ErrorNone;
  }

  openmaxStandPort->sPortParam.bEnabled = OMX_TRUE;

  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s port T flag=%x popu=%d state=%x\n", __func__,
    (int)openmaxStandPort->nTunnelFlags,
    (int)openmaxStandPort->sPortParam.bPopulated,
    (int)omx_base_component_Private->state);


  if (!PORT_IS_BUFFER_SUPPLIER(openmaxStandPort)) {
    /*Wait Till All buffers are allocated if the component state is not Loaded*/
    if (omx_base_component_Private->state!=OMX_StateLoaded && omx_base_component_Private->state!=OMX_StateWaitForResources)  {
      tsem_down(openmaxStandPort->pAllocSem);
      openmaxStandPort->sPortParam.bPopulated = OMX_TRUE;
    }
  } else { //Port Tunneled and supplier. Then allocate tunnel buffers
    err= openmaxStandPort->Port_AllocateTunnelBuffer(openmaxStandPort, openmaxStandPort->sPortParam.nPortIndex);
    if(err!=OMX_ErrorNone) {
      DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s Allocating Tunnel Buffer Error=%x\n",__func__,err);
      return err;
    }
    openmaxStandPort->sPortParam.bPopulated = OMX_TRUE;
    DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "In %s Qelem=%d BSem=%d\n", __func__,openmaxStandPort->pBufferQueue->nelem,openmaxStandPort->pBufferSem->semval);
  }

  openmaxStandPort->bIsTransientToEnabled = OMX_FALSE;

  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s for port %p\n", __func__, openmaxStandPort);
  return OMX_ErrorNone;
}

/** @brief Called by the standard allocate buffer, it implements a base functionality.
 *
 * This function can be overriden if the allocation of the buffer is not a simply alloc call.
 * The parameters are the same as the standard function, except for the handle of the port
 * instead of the handler of the component
 * When the buffers needed by this port are all assigned or allocated, the variable
 * bIsFullOfBuffers becomes equal to OMX_TRUE
 */
OMX_ERRORTYPE base_port_AllocateBuffer(
  omx_base_PortType *openmaxStandPort,
  OMX_BUFFERHEADERTYPE** pBuffer,
  OMX_U32 nPortIndex,
  OMX_PTR pAppPrivate,
  OMX_U32 nSizeBytes) {

  unsigned int i;
  OMX_COMPONENTTYPE* omxComponent = openmaxStandPort->standCompContainer;
  omx_base_component_PrivateType* omx_base_component_Private = (omx_base_component_PrivateType*)omxComponent->pComponentPrivate;
  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for port %p\n", __func__, openmaxStandPort);

  if (nPortIndex != openmaxStandPort->sPortParam.nPortIndex) {
    return OMX_ErrorBadPortIndex;
  }
  if (PORT_IS_TUNNELED_N_BUFFER_SUPPLIER(openmaxStandPort)) {
    return OMX_ErrorBadPortIndex;
  }

  if (omx_base_component_Private->transientState != OMX_TransStateLoadedToIdle) {
    if (!openmaxStandPort->bIsTransientToEnabled) {
      DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s: The port is not allowed to receive buffers\n", __func__);
      return OMX_ErrorIncorrectStateTransition;
    }
  }

  if(nSizeBytes < openmaxStandPort->sPortParam.nBufferSize) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s: Requested Buffer Size %lu is less than Minimum Buffer Size %lu\n", __func__, nSizeBytes, openmaxStandPort->sPortParam.nBufferSize);
    return OMX_ErrorIncorrectStateTransition;
  }

  for(i=0; i < openmaxStandPort->sPortParam.nBufferCountActual; i++){
    if (openmaxStandPort->bBufferStateAllocated[i] == BUFFER_FREE) {
      openmaxStandPort->pInternalBufferStorage[i] = calloc(1,sizeof(OMX_BUFFERHEADERTYPE));
      if (!openmaxStandPort->pInternalBufferStorage[i]) {
        return OMX_ErrorInsufficientResources;
      }
      setHeader(openmaxStandPort->pInternalBufferStorage[i], sizeof(OMX_BUFFERHEADERTYPE));
      /* allocate the buffer */
      openmaxStandPort->pInternalBufferStorage[i]->pBuffer = calloc(1,nSizeBytes);
      if(openmaxStandPort->pInternalBufferStorage[i]->pBuffer==NULL) {
        return OMX_ErrorInsufficientResources;
      }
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
      DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "openmaxStandPort->nNumAssignedBuffers %i\n", (int)openmaxStandPort->nNumAssignedBuffers);

      if (openmaxStandPort->sPortParam.nBufferCountActual == openmaxStandPort->nNumAssignedBuffers) {
        openmaxStandPort->sPortParam.bPopulated = OMX_TRUE;
        openmaxStandPort->bIsFullOfBuffers = OMX_TRUE;
        DEBUG(BELA_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s nPortIndex=%d\n",__func__,(int)nPortIndex);
        tsem_up(openmaxStandPort->pAllocSem);
      }
      DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s for port %p\n", __func__, openmaxStandPort);
      return OMX_ErrorNone;
    }
  }
  DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "Out of %s for port %p. Error: no available buffers\n",__func__, openmaxStandPort);
  return OMX_ErrorInsufficientResources;
}

/** @brief Called by the standard use buffer, it implements a base functionality.
 *
 * This function can be overriden if the use buffer implicate more complicated operations.
 * The parameters are the same as the standard function, except for the handle of the port
 * instead of the handler of the component.
 * When the buffers needed by this port are all assigned or allocated, the variable
 * bIsFullOfBuffers becomes equal to OMX_TRUE
 */
OMX_ERRORTYPE base_port_UseBuffer(
  omx_base_PortType *openmaxStandPort,
  OMX_BUFFERHEADERTYPE** ppBufferHdr,
  OMX_U32 nPortIndex,
  OMX_PTR pAppPrivate,
  OMX_U32 nSizeBytes,
  OMX_U8* pBuffer) {

  unsigned int i;
  OMX_BUFFERHEADERTYPE* returnBufferHeader;
  OMX_COMPONENTTYPE* omxComponent = openmaxStandPort->standCompContainer;
  omx_base_component_PrivateType* omx_base_component_Private = (omx_base_component_PrivateType*)omxComponent->pComponentPrivate;
  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for port %p\n", __func__, openmaxStandPort);
  if (nPortIndex != openmaxStandPort->sPortParam.nPortIndex) {
    return OMX_ErrorBadPortIndex;
  }
  if (PORT_IS_TUNNELED_N_BUFFER_SUPPLIER(openmaxStandPort)) {
    return OMX_ErrorBadPortIndex;
  }

  if (omx_base_component_Private->transientState != OMX_TransStateLoadedToIdle) {
    if (!openmaxStandPort->bIsTransientToEnabled) {
      DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s: The port of Comp %s is not allowed to receive buffers\n", __func__,omx_base_component_Private->name);
      return OMX_ErrorIncorrectStateTransition;
    }
  }

  if(nSizeBytes < openmaxStandPort->sPortParam.nBufferSize) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s: Port %d Given Buffer Size %u is less than Minimum Buffer Size %u\n", __func__, (int)nPortIndex, (int)nSizeBytes, (int)openmaxStandPort->sPortParam.nBufferSize);
    return OMX_ErrorIncorrectStateTransition;
  }

  for(i=0; i < openmaxStandPort->sPortParam.nBufferCountActual; i++){
    if (openmaxStandPort->bBufferStateAllocated[i] == BUFFER_FREE) {
      openmaxStandPort->pInternalBufferStorage[i] = calloc(1,sizeof(OMX_BUFFERHEADERTYPE));
      if (!openmaxStandPort->pInternalBufferStorage[i]) {
        return OMX_ErrorInsufficientResources;
      }
      openmaxStandPort->bIsEmptyOfBuffers = OMX_FALSE;
      setHeader(openmaxStandPort->pInternalBufferStorage[i], sizeof(OMX_BUFFERHEADERTYPE));

      openmaxStandPort->pInternalBufferStorage[i]->pBuffer = pBuffer;
      openmaxStandPort->pInternalBufferStorage[i]->nAllocLen = nSizeBytes;
      openmaxStandPort->pInternalBufferStorage[i]->pPlatformPrivate = openmaxStandPort;
      openmaxStandPort->pInternalBufferStorage[i]->pAppPrivate = pAppPrivate;
      openmaxStandPort->bBufferStateAllocated[i] = BUFFER_ASSIGNED;
      openmaxStandPort->bBufferStateAllocated[i] |= HEADER_ALLOCATED;
      returnBufferHeader = calloc(1,sizeof(OMX_BUFFERHEADERTYPE));
      if (!returnBufferHeader) {
        return OMX_ErrorInsufficientResources;
      }
      setHeader(returnBufferHeader, sizeof(OMX_BUFFERHEADERTYPE));
      returnBufferHeader->pBuffer = pBuffer;
      returnBufferHeader->nAllocLen = nSizeBytes;
      returnBufferHeader->pPlatformPrivate = openmaxStandPort;
      returnBufferHeader->pAppPrivate = pAppPrivate;
      if (openmaxStandPort->sPortParam.eDir == OMX_DirInput) {
        openmaxStandPort->pInternalBufferStorage[i]->nInputPortIndex = openmaxStandPort->sPortParam.nPortIndex;
        returnBufferHeader->nInputPortIndex = openmaxStandPort->sPortParam.nPortIndex;
      } else {
        openmaxStandPort->pInternalBufferStorage[i]->nOutputPortIndex = openmaxStandPort->sPortParam.nPortIndex;
        returnBufferHeader->nOutputPortIndex = openmaxStandPort->sPortParam.nPortIndex;
      }
      *ppBufferHdr = returnBufferHeader;
      openmaxStandPort->nNumAssignedBuffers++;
      DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "openmaxStandPort->nNumAssignedBuffers %i\n", (int)openmaxStandPort->nNumAssignedBuffers);

      if (openmaxStandPort->sPortParam.nBufferCountActual == openmaxStandPort->nNumAssignedBuffers) {
        openmaxStandPort->sPortParam.bPopulated = OMX_TRUE;
        openmaxStandPort->bIsFullOfBuffers = OMX_TRUE;
        tsem_up(openmaxStandPort->pAllocSem);
      }
      DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s for port %p\n", __func__, openmaxStandPort);
      return OMX_ErrorNone;
    }
  }
  DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s Error: no available buffers CompName=%s\n",__func__,omx_base_component_Private->name);
  return OMX_ErrorInsufficientResources;
}

/** @brief Called by the standard function.
 *
 * It frees the buffer header and in case also the buffer itself, if needed.
 * When all the buffers are done, the variable bIsEmptyOfBuffers is set to OMX_TRUE
 */
OMX_ERRORTYPE base_port_FreeBuffer(
  omx_base_PortType *openmaxStandPort,
  OMX_U32 nPortIndex,
  OMX_BUFFERHEADERTYPE* pBuffer) {

  unsigned int i;
  OMX_COMPONENTTYPE* omxComponent = openmaxStandPort->standCompContainer;
  omx_base_component_PrivateType* omx_base_component_Private = (omx_base_component_PrivateType*)omxComponent->pComponentPrivate;
  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for port %p\n", __func__, openmaxStandPort);

  if (nPortIndex != openmaxStandPort->sPortParam.nPortIndex) {
    return OMX_ErrorBadPortIndex;
  }
  if (PORT_IS_TUNNELED_N_BUFFER_SUPPLIER(openmaxStandPort)) {
    return OMX_ErrorBadPortIndex;
  }

  if (omx_base_component_Private->transientState != OMX_TransStateIdleToLoaded) {
    if (!openmaxStandPort->bIsTransientToDisabled) {
      DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s: %s port %ld is enabled and not allowed to free the buffers.\n", __func__,
          omx_base_component_Private->name, openmaxStandPort->sPortParam.nPortIndex);
      (*(omx_base_component_Private->callbacks->EventHandler))
        (omxComponent,
        omx_base_component_Private->callbackData,
        OMX_EventError, /* The command was completed */
        OMX_ErrorPortUnpopulated, /* The commands was a OMX_CommandStateSet */
        nPortIndex, /* The state has been changed in message->messageParam2 */
        NULL);
      return OMX_ErrorIncorrectStateTransition;
    }
  }

  for(i=0; i < openmaxStandPort->sPortParam.nBufferCountActual; i++){
    if (openmaxStandPort->bBufferStateAllocated[i] & (BUFFER_ASSIGNED | BUFFER_ALLOCATED)) {

      openmaxStandPort->bIsFullOfBuffers = OMX_FALSE;
      if (openmaxStandPort->bBufferStateAllocated[i] & BUFFER_ALLOCATED) {
        if(openmaxStandPort->pInternalBufferStorage[i]->pBuffer){
          DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "In %s freeing %i pBuffer=%p\n",__func__, (int)i, openmaxStandPort->pInternalBufferStorage[i]->pBuffer);
          free(openmaxStandPort->pInternalBufferStorage[i]->pBuffer);
          openmaxStandPort->pInternalBufferStorage[i]->pBuffer=NULL;
        }
      } else if (openmaxStandPort->bBufferStateAllocated[i] & BUFFER_ASSIGNED) {
        free(pBuffer);
      }
      if(openmaxStandPort->bBufferStateAllocated[i] & HEADER_ALLOCATED) {
        free(openmaxStandPort->pInternalBufferStorage[i]);
        openmaxStandPort->pInternalBufferStorage[i]=NULL;
      }

      openmaxStandPort->bBufferStateAllocated[i] = BUFFER_FREE;

      openmaxStandPort->nNumAssignedBuffers--;
      DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "openmaxStandPort->nNumAssignedBuffers %i\n", (int)openmaxStandPort->nNumAssignedBuffers);

      if (openmaxStandPort->nNumAssignedBuffers == 0) {
        openmaxStandPort->sPortParam.bPopulated = OMX_FALSE;
        openmaxStandPort->bIsEmptyOfBuffers = OMX_TRUE;
        tsem_up(openmaxStandPort->pAllocSem);
      }
      DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s for port %p\n", __func__, openmaxStandPort);
      return OMX_ErrorNone;
    }
  }
  DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "Out of %s for port %p with OMX_ErrorInsufficientResources\n", __func__, openmaxStandPort);
  return OMX_ErrorInsufficientResources;
}

OMX_ERRORTYPE base_port_AllocateTunnelBuffer(
		omx_base_PortType *openmaxStandPort,
		OMX_U32 nPortIndex)
{
  unsigned int i;
  OMX_COMPONENTTYPE* omxComponent = openmaxStandPort->standCompContainer;
  omx_base_component_PrivateType* omx_base_component_Private = (omx_base_component_PrivateType*)omxComponent->pComponentPrivate;
  OMX_U8* pBuffer=NULL;
  OMX_ERRORTYPE eError=OMX_ErrorNone,err;
  int errQue;
  OMX_U32 numRetry=0,nBufferSize;
  OMX_PARAM_PORTDEFINITIONTYPE sPortDef;
  OMX_U32 nLocalBufferCountActual;

  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for port %p\n", __func__, openmaxStandPort);

  if (nPortIndex != openmaxStandPort->sPortParam.nPortIndex) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s: Bad Port Index\n", __func__);
    return OMX_ErrorBadPortIndex;
  }
  if (! PORT_IS_TUNNELED_N_BUFFER_SUPPLIER(openmaxStandPort)) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s: Port is not tunneled Flag=%x\n", __func__, (int)openmaxStandPort->nTunnelFlags);
    return OMX_ErrorBadPortIndex;
  }

  if (omx_base_component_Private->transientState != OMX_TransStateLoadedToIdle) {
    if (!openmaxStandPort->bIsTransientToEnabled) {
      DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s: The port is not allowed to receive buffers\n", __func__);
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
      DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s Allocated nothing\n",__func__);
      return OMX_ErrorNone;
  }
  for(i=0; i < openmaxStandPort->sPortParam.nBufferCountActual; i++){
    if (openmaxStandPort->bBufferStateAllocated[i] == BUFFER_FREE) {
      pBuffer = calloc(1,nBufferSize);
      if(pBuffer==NULL) {
        return OMX_ErrorInsufficientResources;
      }
      /*Retry more than once, if the tunneled component is not in Loaded->Idle State*/
      while(numRetry <TUNNEL_USE_BUFFER_RETRY) {
        eError=OMX_UseBuffer(openmaxStandPort->hTunneledComponent,&openmaxStandPort->pInternalBufferStorage[i],
                             openmaxStandPort->nTunneledPort,NULL,nBufferSize,pBuffer);
        if(eError!=OMX_ErrorNone) {
          DEBUG(BELA_MESSAGES | DEB_LEV_FULL_SEQ,"Tunneled Component Couldn't Use buffer %i From Comp=%s Retry=%d\n",
          i,omx_base_component_Private->name,(int)numRetry);

          if((eError ==  OMX_ErrorIncorrectStateTransition) && numRetry<TUNNEL_USE_BUFFER_RETRY) {
            DEBUG(BELA_MESSAGES | DEB_LEV_FULL_SEQ,"Waiting for next try %i \n",(int)numRetry);
            usleep(TUNNEL_USE_BUFFER_RETRY_USLEEP_TIME);
            numRetry++;
            continue;
          }
          free(pBuffer);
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
        pBuffer = NULL;
        DEBUG(BELA_MESSAGES | DEB_LEV_ERR,"In %s Tunneled Component Couldn't Use Buffer err = %x \n",__func__,(int)eError);
        return eError;
      }
      openmaxStandPort->bBufferStateAllocated[i] = BUFFER_ALLOCATED;
      openmaxStandPort->nNumAssignedBuffers++;
      DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "openmaxStandPort->nNumAssignedBuffers %i\n", (int)openmaxStandPort->nNumAssignedBuffers);

      if (openmaxStandPort->sPortParam.nBufferCountActual == openmaxStandPort->nNumAssignedBuffers) {
        openmaxStandPort->sPortParam.bPopulated = OMX_TRUE;
        openmaxStandPort->bIsFullOfBuffers = OMX_TRUE;
        DEBUG(BELA_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s nPortIndex=%d\n",__func__, (int)nPortIndex);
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
  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s for port %p. Allocated all the buffers\n", __func__, openmaxStandPort);
  return OMX_ErrorNone;
}

OMX_ERRORTYPE base_port_FreeTunnelBuffer(omx_base_PortType *openmaxStandPort,OMX_U32 nPortIndex)
{
  unsigned int i;
  OMX_COMPONENTTYPE* omxComponent = openmaxStandPort->standCompContainer;
  omx_base_component_PrivateType* omx_base_component_Private = (omx_base_component_PrivateType*)omxComponent->pComponentPrivate;
  OMX_ERRORTYPE eError=OMX_ErrorNone;
  OMX_U32 numRetry=0;
  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for port %p\n", __func__, openmaxStandPort);

  if (nPortIndex != openmaxStandPort->sPortParam.nPortIndex) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s: Bad Port Index\n", __func__);
    return OMX_ErrorBadPortIndex;
  }
  if (! PORT_IS_TUNNELED_N_BUFFER_SUPPLIER(openmaxStandPort)) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s: Port is not tunneled\n", __func__);
    return OMX_ErrorBadPortIndex;
  }

  if (omx_base_component_Private->transientState != OMX_TransStateIdleToLoaded) {
    if (!openmaxStandPort->bIsTransientToDisabled) {
      DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s: %s port %ld is enabled and not allowed to free the buffers.\n", __func__,
          omx_base_component_Private->name, openmaxStandPort->sPortParam.nPortIndex);
      (*(omx_base_component_Private->callbacks->EventHandler))
        (omxComponent,
        omx_base_component_Private->callbackData,
        OMX_EventError, /* The command was completed */
        OMX_ErrorPortUnpopulated, /* The commands was a OMX_CommandStateSet */
        nPortIndex, /* The state has been changed in message->messageParam2 */
        NULL);
      return OMX_ErrorIncorrectStateTransition;
    }
  }

  for(i=0; i < openmaxStandPort->sPortParam.nBufferCountActual; i++){
    if (openmaxStandPort->bBufferStateAllocated[i] & (BUFFER_ASSIGNED | BUFFER_ALLOCATED)) {

      openmaxStandPort->bIsFullOfBuffers = OMX_FALSE;
      if (openmaxStandPort->bBufferStateAllocated[i] & BUFFER_ALLOCATED) {
        free(openmaxStandPort->pInternalBufferStorage[i]->pBuffer);
        openmaxStandPort->pInternalBufferStorage[i]->pBuffer = NULL;
      }
      /*Retry more than once, if the tunneled component is not in Idle->Loaded State*/
      while(numRetry <TUNNEL_USE_BUFFER_RETRY) {
        eError=OMX_FreeBuffer(openmaxStandPort->hTunneledComponent,openmaxStandPort->nTunneledPort,openmaxStandPort->pInternalBufferStorage[i]);
        if(eError!=OMX_ErrorNone) {
          DEBUG(BELA_MESSAGES | DEB_LEV_ERR,"Tunneled Component Couldn't free buffer %i \n",i);
          if((eError ==  OMX_ErrorIncorrectStateTransition) && numRetry<TUNNEL_USE_BUFFER_RETRY) {
            DEBUG(BELA_MESSAGES | DEB_LEV_ERR,"Waiting for next try %i \n",(int)numRetry);
            usleep(TUNNEL_USE_BUFFER_RETRY_USLEEP_TIME);
            numRetry++;
            continue;
          }
          return eError;
        } else {
          break;
        }
      }
      openmaxStandPort->bBufferStateAllocated[i] = BUFFER_FREE;

      openmaxStandPort->nNumAssignedBuffers--;
      DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "openmaxStandPort->nNumAssignedBuffers %i\n", (int)openmaxStandPort->nNumAssignedBuffers);

      if (openmaxStandPort->nNumAssignedBuffers == 0) {
        openmaxStandPort->sPortParam.bPopulated = OMX_FALSE;
        openmaxStandPort->bIsEmptyOfBuffers = OMX_TRUE;
        //tsem_up(openmaxStandPort->pAllocSem);
      }
    }
  }
  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s for port %p Qelem=%d BSem=%d\n", __func__, openmaxStandPort,
							  openmaxStandPort->pBufferQueue->nelem, openmaxStandPort->pBufferSem->semval);
  return OMX_ErrorNone;
}

/** @brief the entry point for sending buffers to the port
 *
 * This function can be called by the EmptyThisBuffer or FillThisBuffer. It depends on
 * the nature of the port, that can be an input or output port.
 */
OMX_ERRORTYPE base_port_SendBufferFunction(
  omx_base_PortType *openmaxStandPort,
  OMX_BUFFERHEADERTYPE* pBuffer) {

  OMX_ERRORTYPE err;
  int errQue;
  float SendBufferFps = 0;
  unsigned long long frame_duration;
  PortInfo *hPortInfo = NULL;
  OMX_U32 portIndex;
  unsigned long long get_frametime;
  OMX_COMPONENTTYPE* omxComponent = openmaxStandPort->standCompContainer;
  omx_base_component_PrivateType* omx_base_component_Private = (omx_base_component_PrivateType*)omxComponent->pComponentPrivate;
  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for port %p\n", __func__, openmaxStandPort);
  DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: Comp = %s(%p), PortIndex = %ld, Flag = %ld, Dir = %d\n", __func__, __LINE__,
      omx_base_component_Private->name, omx_base_component_Private,
      openmaxStandPort->sPortParam.nPortIndex, openmaxStandPort->nTunnelFlags, openmaxStandPort->sPortParam.eDir);
  DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: Buffer = %p, Flag = 0x%lx, TS = %lld, FilledLen = %lu\n", __func__, __LINE__,
      pBuffer, pBuffer->nFlags, pBuffer->nTimeStamp, pBuffer->nFilledLen);

  UpdateSendBufferTS(openmaxStandPort, pBuffer);

  portIndex = (openmaxStandPort->sPortParam.eDir == OMX_DirInput)?pBuffer->nInputPortIndex:pBuffer->nOutputPortIndex;
  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s portIndex %lu\n", __func__, portIndex);

  if (portIndex != openmaxStandPort->sPortParam.nPortIndex) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s: wrong port for this operation portIndex=%d port->portIndex=%d\n", __func__, (int)portIndex, (int)openmaxStandPort->sPortParam.nPortIndex);
    return OMX_ErrorBadPortIndex;
  }

  if(omx_base_component_Private->state == OMX_StateInvalid) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s: we are in OMX_StateInvalid\n", __func__);
    return OMX_ErrorInvalidState;
  }

  if(omx_base_component_Private->state != OMX_StateExecuting &&
    omx_base_component_Private->state != OMX_StatePause &&
    omx_base_component_Private->state != OMX_StateIdle) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s: we are not in executing/paused/idle state, but in %d\n", __func__, omx_base_component_Private->state);
    return OMX_ErrorIncorrectStateOperation;
  }
  if (!PORT_IS_ENABLED(openmaxStandPort) || (PORT_IS_BEING_DISABLED(openmaxStandPort) && !PORT_IS_TUNNELED_N_BUFFER_SUPPLIER(openmaxStandPort)) ||
      ((omx_base_component_Private->transientState == OMX_TransStateExecutingToIdle || 
	  	omx_base_component_Private->transientState == OMX_TransStatePauseToIdle) &&
      (PORT_IS_TUNNELED(openmaxStandPort) && !PORT_IS_BUFFER_SUPPLIER(openmaxStandPort)))) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s: Port %d is disabled comp = %s \n", __func__, (int)portIndex,omx_base_component_Private->name);
    return OMX_ErrorIncorrectStateOperation;
  }

  if ((err = checkHeader(pBuffer, sizeof(OMX_BUFFERHEADERTYPE))) != OMX_ErrorNone) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s: received wrong buffer header on input port\n", __func__);
    return err;
  }

  pthread_mutex_lock(&omx_base_component_Private->flush_mutex);
  /* And notify the buffer management thread we have a fresh new buffer to manage */
  if(!PORT_IS_BEING_FLUSHED(openmaxStandPort) && !(PORT_IS_BEING_DISABLED(openmaxStandPort) && PORT_IS_TUNNELED_N_BUFFER_SUPPLIER(openmaxStandPort))){
      get_frametime = get_sys_time();
      if (openmaxStandPort->out_fps_framecounts == 0) {
        openmaxStandPort->out_fps_framecounts++;
        openmaxStandPort->out_last_frame_time = get_frametime;
        openmaxStandPort->out_fps_duration = 0;
        openmaxStandPort->out_max_frame_duration = 0;
      } else {
        openmaxStandPort->out_fps_framecounts++;
        frame_duration = get_frametime - openmaxStandPort->out_last_frame_time;
        openmaxStandPort->out_last_frame_time = get_frametime;
        openmaxStandPort->out_fps_duration += frame_duration;
        if (frame_duration > openmaxStandPort->out_max_frame_duration)
          openmaxStandPort->out_max_frame_duration = frame_duration;

        if (openmaxStandPort->out_fps_duration && openmaxStandPort->out_fps_framecounts) {
          SendBufferFps = 1000.0f / (openmaxStandPort->out_fps_duration / openmaxStandPort->out_fps_framecounts);
          hPortInfo = OMX_Procfs_GetPortInfoHandler(openmaxStandPort);
          if (hPortInfo)
            sprintf(hPortInfo->SendBufferFps, "%0.2f fps", SendBufferFps);
        }

        if (portIndex == 0 && openmaxStandPort->eBufferSupplier != OMX_BufferSupplyUnspecified && pBuffer->nTickCount != 0) {
          openmaxStandPort->nBufProcessTime += (OMX_U32)get_frametime - pBuffer->nTickCount;
          openmaxStandPort->nBufProcessCounts++;
          pBuffer->nTickCount = 0;
        }

        if (openmaxStandPort->out_fps_framecounts % 50 == 49) {
          DEBUG(BELA_MESSAGES | DEB_LEV_FULL_SEQ, "%s: Comp = %s, nFlag = %ld, eDir = %d, PortIndex = %ld, max_frame_duration = %lld, fps_duration = %lld, fps_framecounts = %ld, SendBufferFps = %0.2f\n",
              __func__, omx_base_component_Private->name, openmaxStandPort->nTunnelFlags, openmaxStandPort->sPortParam.eDir,
              openmaxStandPort->sPortParam.nPortIndex, openmaxStandPort->out_max_frame_duration, openmaxStandPort->out_fps_duration,
              openmaxStandPort->out_fps_framecounts, SendBufferFps);
          if (portIndex == 0 && openmaxStandPort->eBufferSupplier != OMX_BufferSupplyUnspecified &&
              openmaxStandPort->sPortParam.eDomain == OMX_PortDomainVideo) {
            DEBUG(BELA_MESSAGES | DEB_LEV_FULL_SEQ, "OMX<%p> VENC AVG use <%0.2f>ms\n", omxComponent,
                (float)openmaxStandPort->nBufProcessTime / (float)openmaxStandPort->nBufProcessCounts);
            openmaxStandPort->nBufProcessTime = 0;
            openmaxStandPort->nBufProcessCounts = 0;
          }
          openmaxStandPort->out_fps_framecounts = 0;
        }
      }

      errQue = queue(openmaxStandPort->pBufferQueue, pBuffer);
      if (errQue) {
    	  /* /TODO the queue is full. This can be handled in a fine way with
    	   * some retrials, or other checking. For the moment this is a critical error
    	   * and simply causes the failure of this call
    	   */
    	  pthread_mutex_unlock(&omx_base_component_Private->flush_mutex);
    	  return OMX_ErrorInsufficientResources;
      }
      hPortInfo = OMX_Procfs_GetPortInfoHandler(openmaxStandPort);
      if (hPortInfo)
        hPortInfo->BufferQueueSize = getquenelem(openmaxStandPort->pBufferQueue);
      tsem_up(openmaxStandPort->pBufferSem);
      DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "In %s Signalling bMgmtSem Port Index=%d\n",__func__, (int)portIndex);
      tsem_up(omx_base_component_Private->bMgmtSem);
  }else if(PORT_IS_BUFFER_SUPPLIER(openmaxStandPort)){
    DEBUG(BELA_MESSAGES | DEB_LEV_FULL_SEQ, "In %s: Comp %s received io:%d buffer\n",
        __func__,omx_base_component_Private->name,(int)openmaxStandPort->sPortParam.nPortIndex);
    errQue = queue(openmaxStandPort->pBufferQueue, pBuffer);
    if (errQue) {
  	  /* /TODO the queue is full. This can be handled in a fine way with
  	   * some retrials, or other checking. For the moment this is a critical error
  	   * and simply causes the failure of this call
  	   */
  	  pthread_mutex_unlock(&omx_base_component_Private->flush_mutex);
  	  return OMX_ErrorInsufficientResources;
    }
    hPortInfo = OMX_Procfs_GetPortInfoHandler(openmaxStandPort);
    if (hPortInfo)
      hPortInfo->BufferQueueSize = getquenelem(openmaxStandPort->pBufferQueue);
    tsem_up(openmaxStandPort->pBufferSem);
  }
  else { // If port being flushed and not tunneled then return error
    DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "%s LINE %d: Non-supplier %s port %ld being flushed or disabled doesn't allow to send buffer\n", __func__, __LINE__,
        omx_base_component_Private->name, portIndex);
    pthread_mutex_unlock(&omx_base_component_Private->flush_mutex);
    return OMX_ErrorIncorrectStateOperation;
  }
  pthread_mutex_unlock(&omx_base_component_Private->flush_mutex);
  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s for port %p\n", __func__, openmaxStandPort);
  return OMX_ErrorNone;
}

/**
 * Returns Input/Output Buffer to the IL client or Tunneled Component
 */
OMX_ERRORTYPE base_port_ReturnBufferFunction(omx_base_PortType* openmaxStandPort,OMX_BUFFERHEADERTYPE* pBuffer){
  omx_base_component_PrivateType* omx_base_component_Private=openmaxStandPort->standCompContainer->pComponentPrivate;
  queue_t* pQueue = openmaxStandPort->pBufferQueue;
  tsem_t* pSem = openmaxStandPort->pBufferSem;
  OMX_ERRORTYPE eError = OMX_ErrorNone;
  int errQue;
  unsigned long long get_frametime;
  unsigned long long frame_duration;
  float ReturnBufferFps = 0;
  PortInfo *hPortInfo = NULL;

  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for port %p\n", __func__, openmaxStandPort);
  DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: Comp = %s(%p), PortIndex = %ld, Flag = %ld, Dir = %d\n", __func__, __LINE__,
      omx_base_component_Private->name, omx_base_component_Private,
      openmaxStandPort->sPortParam.nPortIndex, openmaxStandPort->nTunnelFlags, openmaxStandPort->sPortParam.eDir);
  DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: Buffer = %p, Flag = 0x%lx, TS = %lld, FilledLen = %lu\n", __func__, __LINE__,
      pBuffer, pBuffer->nFlags, pBuffer->nTimeStamp, pBuffer->nFilledLen);

  UpdateReturnBufferTS(openmaxStandPort, pBuffer);

  get_frametime = get_sys_time();
  if (pBuffer && pBuffer->nTimeStamp) {
    if (openmaxStandPort->fps_framecounts == 0) {
      openmaxStandPort->fps_framecounts++;
      openmaxStandPort->last_frame_time = get_frametime;
      openmaxStandPort->fps_duration = 0;
      openmaxStandPort->max_frame_duration = 0;
    } else {
      openmaxStandPort->fps_framecounts++;
      frame_duration = get_frametime - openmaxStandPort->last_frame_time;
      openmaxStandPort->last_frame_time = get_frametime;
      openmaxStandPort->fps_duration += frame_duration;
      if (frame_duration > openmaxStandPort->max_frame_duration)
        openmaxStandPort->max_frame_duration = frame_duration;

      if (openmaxStandPort->fps_duration && openmaxStandPort->fps_framecounts) {
        ReturnBufferFps = 1000.0f / (openmaxStandPort->fps_duration / openmaxStandPort->fps_framecounts);
        hPortInfo = OMX_Procfs_GetPortInfoHandler(openmaxStandPort);
        if (hPortInfo)
          sprintf(hPortInfo->ReturnBufferFps, "%0.2f fps", ReturnBufferFps);
      }

      if (openmaxStandPort->fps_framecounts % 50 == 49) {
        DEBUG(BELA_MESSAGES | DEB_LEV_FULL_SEQ, "%s: Comp = %s, nFlag = %ld, eDir = %d, PortIndex = %ld, max_frame_duration = %lld, fps_duration = %lld, fps_framecounts = %ld, ReturnBufferFps = %0.2f\n",
            __func__, omx_base_component_Private->name, openmaxStandPort->nTunnelFlags, openmaxStandPort->sPortParam.eDir,
            openmaxStandPort->sPortParam.nPortIndex, openmaxStandPort->max_frame_duration, openmaxStandPort->fps_duration,
            openmaxStandPort->fps_framecounts, ReturnBufferFps);
        openmaxStandPort->fps_framecounts = 0;
      }
    }
  }

  if (PORT_IS_TUNNELED(openmaxStandPort) &&
    ! PORT_IS_BUFFER_SUPPLIER(openmaxStandPort)) {
    if (openmaxStandPort->sPortParam.eDir == OMX_DirInput) {
      pBuffer->nOutputPortIndex = openmaxStandPort->nTunneledPort;
      pBuffer->nInputPortIndex = openmaxStandPort->sPortParam.nPortIndex;
      eError = ((OMX_COMPONENTTYPE*)(openmaxStandPort->hTunneledComponent))->FillThisBuffer(openmaxStandPort->hTunneledComponent, pBuffer);
    } else {
      pBuffer->nInputPortIndex = openmaxStandPort->nTunneledPort;
      pBuffer->nOutputPortIndex = openmaxStandPort->sPortParam.nPortIndex;
      if (pBuffer->nTimeStamp && pBuffer->nFilledLen)
        pBuffer->nTickCount = (OMX_U32)get_frametime;
      eError = ((OMX_COMPONENTTYPE*)(openmaxStandPort->hTunneledComponent))->EmptyThisBuffer(openmaxStandPort->hTunneledComponent, pBuffer);
    }
    if(eError != OMX_ErrorNone) {
      DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s eError %08x in %s from Component %s Non-Supplier\n",
        __func__, eError, (openmaxStandPort->sPortParam.eDir == OMX_DirInput) ? "FillThisBuffer" : "EmptyThisBuffer", omx_base_component_Private->name);
    }
  } else if (PORT_IS_TUNNELED_N_BUFFER_SUPPLIER(openmaxStandPort) &&
            !PORT_IS_BEING_FLUSHED(openmaxStandPort)) {
    if (openmaxStandPort->sPortParam.eDir == OMX_DirInput) {
      eError = ((OMX_COMPONENTTYPE*)(openmaxStandPort->hTunneledComponent))->FillThisBuffer(openmaxStandPort->hTunneledComponent, pBuffer);
    } else {
      eError = ((OMX_COMPONENTTYPE*)(openmaxStandPort->hTunneledComponent))->EmptyThisBuffer(openmaxStandPort->hTunneledComponent, pBuffer);
    }
    if(eError != OMX_ErrorNone) {
      DEBUG(BELA_MESSAGES | DEB_LEV_FULL_SEQ, "In %s eError %08x in %s from Component %s Supplier\n",
        __func__, eError, (openmaxStandPort->sPortParam.eDir == OMX_DirInput) ? "FillThisBuffer" : "EmptyThisBuffer", omx_base_component_Private->name);
      /*If Error Occured then queue the buffer*/
      errQue = queue(pQueue, pBuffer);
      if (errQue) {
        return OMX_ErrorInsufficientResources;
      }
      hPortInfo = OMX_Procfs_GetPortInfoHandler(openmaxStandPort);
      if (hPortInfo)
        hPortInfo->BufferQueueSize = getquenelem(openmaxStandPort->pBufferQueue);
      tsem_up(pSem);
    }
  } else if (!PORT_IS_TUNNELED(openmaxStandPort)){
    (*(openmaxStandPort->BufferProcessedCallback))(
      openmaxStandPort->standCompContainer,
      omx_base_component_Private->callbackData,
      pBuffer);
  } else {
    errQue = queue(pQueue, pBuffer);
    if (errQue) {
      return OMX_ErrorInsufficientResources;
    }
    hPortInfo = OMX_Procfs_GetPortInfoHandler(openmaxStandPort);
    if (hPortInfo)
      hPortInfo->BufferQueueSize = getquenelem(openmaxStandPort->pBufferQueue);
    tsem_up(pSem);
    openmaxStandPort->nNumBufferFlushed++;
  }

  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s for port %p\n", __func__, openmaxStandPort);
  return OMX_ErrorNone;
}


OMX_ERRORTYPE base_port_ComponentTunnelRequest(omx_base_PortType* openmaxStandPort, OMX_HANDLETYPE hTunneledComp, OMX_U32 nTunneledPort, OMX_TUNNELSETUPTYPE* pTunnelSetup) {
  OMX_ERRORTYPE err = OMX_ErrorNone;
  OMX_PARAM_PORTDEFINITIONTYPE param;
  OMX_PARAM_BUFFERSUPPLIERTYPE pSupplier;

  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for port %p\n", __func__, openmaxStandPort);
  if (pTunnelSetup == NULL || hTunneledComp == 0) {
    /* cancel previous tunnel */
    openmaxStandPort->hTunneledComponent = 0;
    openmaxStandPort->nTunneledPort = 0;
    openmaxStandPort->nTunnelFlags = 0;
    openmaxStandPort->eBufferSupplier=OMX_BufferSupplyUnspecified;
    return OMX_ErrorNone;
  }

  if (openmaxStandPort->sPortParam.eDir == OMX_DirInput) {
    /* Get Port Definition of the Tunnelled Component*/
    param.nPortIndex=nTunneledPort;
    setHeader(&param, sizeof(OMX_PARAM_PORTDEFINITIONTYPE));
    err = OMX_GetParameter(hTunneledComp, OMX_IndexParamPortDefinition, &param);
    /// \todo insert here a detailed comparison with the OMX_AUDIO_PORTDEFINITIONTYPE
    if (err != OMX_ErrorNone) {
      DEBUG(BELA_MESSAGES | DEB_LEV_ERR,"In %s Tunneled Port Definition error=0x%08x Line=%d\n",__func__,err,__LINE__);
      // compatibility not reached
      return OMX_ErrorPortsNotCompatible;
    }
    openmaxStandPort->nNumTunnelBuffer = param.nBufferCountActual;
    if(param.eDomain!=openmaxStandPort->sPortParam.eDomain) {
      return OMX_ErrorPortsNotCompatible;
    }
    if(param.eDomain==OMX_PortDomainAudio) {
      if(param.format.audio.eEncoding == OMX_AUDIO_CodingMax) {
        return OMX_ErrorPortsNotCompatible;
      }
    } else if(param.eDomain==OMX_PortDomainVideo) {
      if(param.format.video.eCompressionFormat == OMX_VIDEO_CodingMax) {
        return OMX_ErrorPortsNotCompatible;
      }
    } else if(param.eDomain==OMX_PortDomainImage) {
      if(param.format.image.eCompressionFormat == OMX_IMAGE_CodingMax) {
        return OMX_ErrorPortsNotCompatible;
      }
    } else if(param.eDomain==OMX_PortDomainOther) {
      if(param.format.other.eFormat == OMX_OTHER_FormatMax) {
        return OMX_ErrorPortsNotCompatible;
      }
    }

    /* Get Buffer Supplier type of the Tunneled Component*/
    pSupplier.nPortIndex=nTunneledPort;
    setHeader(&pSupplier, sizeof(OMX_PARAM_BUFFERSUPPLIERTYPE));
    err = OMX_GetParameter(hTunneledComp, OMX_IndexParamCompBufferSupplier, &pSupplier);
    if (err != OMX_ErrorNone) {
      // compatibility not reached
      DEBUG(BELA_MESSAGES | DEB_LEV_ERR,"In %s Tunneled Buffer Supplier error=0x%08x Line=%d\n",__func__,err,__LINE__);
      return OMX_ErrorPortsNotCompatible;
    } else {
      DEBUG(BELA_MESSAGES | DEB_LEV_FULL_SEQ,"Tunneled Port eBufferSupplier=%x\n", pSupplier.eBufferSupplier);
    }

    // store the current callbacks, if defined
    openmaxStandPort->hTunneledComponent = hTunneledComp;
    openmaxStandPort->nTunneledPort = nTunneledPort;

    /*Check for and set proprietary communication flag.
      In case a component support Deep Tunneling should set it's tunnel flag to PROPRIETARY_COMMUNICATION_ESTABLISHED */
    if(PORT_IS_DEEP_TUNNELED(openmaxStandPort)) {
      OMX_VENDOR_PROP_TUNNELSETUPTYPE pPropTunnelSetup;
      pPropTunnelSetup.nPortIndex = nTunneledPort;

      err = OMX_GetParameter(hTunneledComp, OMX_IndexVendorCompPropTunnelFlags, &pPropTunnelSetup);
      if (err != OMX_ErrorNone) {
        // compatibility not reached
        DEBUG(BELA_MESSAGES | DEB_LEV_ERR,"In %s Proprietary Tunneled Buffer Supplier nTunneledPort=%d error=0x%08x Line=%d \n",
          __func__,(int)pPropTunnelSetup.nPortIndex,err,__LINE__);
        openmaxStandPort->nTunnelFlags = 0;
      } else {
        openmaxStandPort->nTunnelFlags = PROPRIETARY_COMMUNICATION_ESTABLISHED;
      }
    } else {
      openmaxStandPort->nTunnelFlags = 0;
    }

    // Negotiation
    if (pTunnelSetup->nTunnelFlags & OMX_PORTTUNNELFLAG_READONLY) {
      // the buffer provider MUST be the output port provider
      pTunnelSetup->eSupplier = OMX_BufferSupplyInput;
      openmaxStandPort->nTunnelFlags |= TUNNEL_IS_SUPPLIER;
      openmaxStandPort->eBufferSupplier=OMX_BufferSupplyInput;
    } else {
      if (pTunnelSetup->eSupplier == OMX_BufferSupplyInput) {
        openmaxStandPort->nTunnelFlags |= TUNNEL_IS_SUPPLIER;
        openmaxStandPort->eBufferSupplier=OMX_BufferSupplyInput;
      } else if (pTunnelSetup->eSupplier == OMX_BufferSupplyUnspecified) {
        pTunnelSetup->eSupplier = OMX_BufferSupplyInput;
        openmaxStandPort->nTunnelFlags |= TUNNEL_IS_SUPPLIER;
        openmaxStandPort->eBufferSupplier=OMX_BufferSupplyInput;
      }
    }
    openmaxStandPort->nTunnelFlags |= TUNNEL_ESTABLISHED;

    /* Set Buffer Supplier type of the Tunnelled Component after final negotiation*/
    pSupplier.nPortIndex=nTunneledPort;
    pSupplier.eBufferSupplier=openmaxStandPort->eBufferSupplier;
    err = OMX_SetParameter(hTunneledComp, OMX_IndexParamCompBufferSupplier, &pSupplier);
    if (err != OMX_ErrorNone) {
      // compatibility not reached
      DEBUG(BELA_MESSAGES | DEB_LEV_ERR,"In %s Tunneled Buffer Supplier error=0x%08x Line=%d\n",__func__,err,__LINE__);
      openmaxStandPort->nTunnelFlags=0;
      return OMX_ErrorPortsNotCompatible;
    }
  } else {
    // output port
    // all the consistency checks are under other component responsibility

    /* Get Port Definition of the Tunnelled Component*/
    param.nPortIndex=nTunneledPort;
    setHeader(&param, sizeof(OMX_PARAM_PORTDEFINITIONTYPE));
    err = OMX_GetParameter(hTunneledComp, OMX_IndexParamPortDefinition, &param);
    if (err != OMX_ErrorNone) {
      DEBUG(BELA_MESSAGES | DEB_LEV_ERR,"In %s Tunneled Port Definition error=0x%08x Line=%d\n",__func__,err,__LINE__);
      // compatibility not reached
      return OMX_ErrorPortsNotCompatible;
    }
    if(param.eDomain!=openmaxStandPort->sPortParam.eDomain) {
      return OMX_ErrorPortsNotCompatible;
    }

    if(param.eDomain==OMX_PortDomainAudio) {
      if(param.format.audio.eEncoding == OMX_AUDIO_CodingMax) {
        return OMX_ErrorPortsNotCompatible;
      }
    } else if(param.eDomain==OMX_PortDomainVideo) {
      if(param.format.video.eCompressionFormat == OMX_VIDEO_CodingMax) {
        return OMX_ErrorPortsNotCompatible;
      }
    } else if(param.eDomain==OMX_PortDomainImage) {
      if(param.format.image.eCompressionFormat == OMX_IMAGE_CodingMax) {
        return OMX_ErrorPortsNotCompatible;
      }
    } else if(param.eDomain==OMX_PortDomainOther) {
      if(param.format.other.eFormat == OMX_OTHER_FormatMax) {
        return OMX_ErrorPortsNotCompatible;
      }
    }

    /*Check for and set proprietary communication flag*/
    if(PORT_IS_DEEP_TUNNELED(openmaxStandPort)) {
      OMX_VENDOR_PROP_TUNNELSETUPTYPE pPropTunnelSetup;
      pPropTunnelSetup.nPortIndex = nTunneledPort;

      err = OMX_GetParameter(hTunneledComp, OMX_IndexVendorCompPropTunnelFlags, &pPropTunnelSetup);
      if (err != OMX_ErrorNone) {
        // compatibility not reached
        DEBUG(BELA_MESSAGES | DEB_LEV_ERR,"In %s Proprietary Tunneled Buffer Supplier nTunneledPort=%d error=0x%08x Line=%d \n",
          __func__,(int)pPropTunnelSetup.nPortIndex,err,__LINE__);
        openmaxStandPort->nTunnelFlags = 0;
      } else {
        openmaxStandPort->nTunnelFlags = PROPRIETARY_COMMUNICATION_ESTABLISHED;
      }
    } else {
      openmaxStandPort->nTunnelFlags = 0;
    }

    openmaxStandPort->nNumTunnelBuffer=param.nBufferCountActual;

    openmaxStandPort->hTunneledComponent = hTunneledComp;
    openmaxStandPort->nTunneledPort = nTunneledPort;
    pTunnelSetup->eSupplier = OMX_BufferSupplyOutput;
    openmaxStandPort->nTunnelFlags |= TUNNEL_IS_SUPPLIER;
    openmaxStandPort->nTunnelFlags |= TUNNEL_ESTABLISHED;

    openmaxStandPort->eBufferSupplier=OMX_BufferSupplyOutput;
  }

  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s for port %p\n", __func__, openmaxStandPort);
  return OMX_ErrorNone;
}

OMX_ERRORTYPE base_port_AllocateDmemBuffer(
  omx_base_PortType *openmaxStandPort,
  OMX_BUFFERHEADERTYPE** pBuffer,
  OMX_U32 nPortIndex,
  OMX_PTR pAppPrivate,
  OMX_U32 nSizeBytes) {
  int i;
  int dmem_id;
  MST_KMA* pKMA;
  OMX_COMPONENTTYPE* omxComponent = openmaxStandPort->standCompContainer;
  omx_base_component_PrivateType* omx_base_component_Private = (omx_base_component_PrivateType*)omxComponent->pComponentPrivate;
  char* DMemName = NULL;

  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for port %p\n", __func__, openmaxStandPort);
  if (nPortIndex != openmaxStandPort->sPortParam.nPortIndex) {
    return OMX_ErrorBadPortIndex;
  }
  if (PORT_IS_TUNNELED_N_BUFFER_SUPPLIER(openmaxStandPort)) {
    return OMX_ErrorBadPortIndex;
  }

  if (omx_base_component_Private->transientState != OMX_TransStateLoadedToIdle) {
    if (!openmaxStandPort->bIsTransientToEnabled) {
      DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s: The port is not allowed to receive buffers\n", __func__);
      return OMX_ErrorIncorrectStateTransition;
    }
  }

  if(nSizeBytes < openmaxStandPort->sPortParam.nBufferSize) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s: Requested Buffer Size %lu is less than Minimum Buffer Size %lu\n", __func__, nSizeBytes, openmaxStandPort->sPortParam.nBufferSize);
    return OMX_ErrorIncorrectStateTransition;
  }

  DMemName = calloc(1, 16);
  for(i=0; i < openmaxStandPort->sPortParam.nBufferCountActual; i++){
    if (openmaxStandPort->bBufferStateAllocated[i] == BUFFER_FREE) {
      pKMA = calloc(1, sizeof(MST_KMA));
      if (pKMA == NULL)
        return OMX_ErrorInsufficientResources;

      openmaxStandPort->pInternalBufferStorage[i] = calloc(1,sizeof(OMX_BUFFERHEADERTYPE));
      if (!openmaxStandPort->pInternalBufferStorage[i]) {
        free(pKMA);
        return OMX_ErrorInsufficientResources;
      }
      setHeader(openmaxStandPort->pInternalBufferStorage[i], sizeof(OMX_BUFFERHEADERTYPE));

      if (nPortIndex != 0) {
        dmem_id = get_encoder_output_dmem_name(nSizeBytes, &DMemName);
        if (strncmp(omx_base_component_Private->name, "OMX.mstar.video_src", strlen("OMX.mstar.video_src")) == 0)
          strncpy(DMemName, "IMAGE-BUF0", 12);
      } else {
        dmem_id = get_encoder_input_dmem_name(nSizeBytes, &DMemName);
      }

      if (dmem_id >= 0) {
        if (_OMX_Alloc_DMEM(DMemName, nSizeBytes, &pKMA->pUser, &pKMA->pPhys, __func__, __LINE__) != OMX_ErrorNone) {
          free(openmaxStandPort->pInternalBufferStorage[i]);
          free(pKMA);
          free(DMemName);
          return OMX_ErrorInsufficientResources;
        }
        pthread_mutex_lock(&DMemNameLock);
        gVENCDmenId[dmem_id] = pKMA->pUser;
        pthread_mutex_unlock(&DMemNameLock);
        DEBUG(ALL_MESS_SHOW, "OMX DMemName:<%s> userptr<%p>\n", DMemName, gVENCDmenId[dmem_id]);
      } else {
        free(openmaxStandPort->pInternalBufferStorage[i]);
        free(pKMA);
        free(DMemName);
        DEBUG(ALL_MESS_SHOW, "gVENCOutDmenId is full ,cant alloc demen\n");
        return OMX_ErrorInsufficientResources;
      }

      openmaxStandPort->pInternalBufferStorage[i]->pBuffer = pKMA->pUser;
      openmaxStandPort->pInternalBufferStorage[i]->nAllocLen = nSizeBytes;
      openmaxStandPort->pInternalBufferStorage[i]->pPlatformPrivate = openmaxStandPort;
      openmaxStandPort->pInternalBufferStorage[i]->pAppPrivate = pAppPrivate;
      pKMA->mem_size = nSizeBytes;
      openmaxStandPort->pInternalBufferStorage[i]->pAppPrivate = pKMA;
      *pBuffer = openmaxStandPort->pInternalBufferStorage[i];
      openmaxStandPort->bBufferStateAllocated[i] = BUFFER_ALLOCATED;
      openmaxStandPort->bBufferStateAllocated[i] |= HEADER_ALLOCATED;
      if (openmaxStandPort->sPortParam.eDir == OMX_DirInput) {
        openmaxStandPort->pInternalBufferStorage[i]->nInputPortIndex = openmaxStandPort->sPortParam.nPortIndex;
      } else {
        openmaxStandPort->pInternalBufferStorage[i]->nOutputPortIndex = openmaxStandPort->sPortParam.nPortIndex;
      }
      openmaxStandPort->nNumAssignedBuffers++;
      if (openmaxStandPort->sPortParam.nBufferCountActual == openmaxStandPort->nNumAssignedBuffers) {
        openmaxStandPort->sPortParam.bPopulated = OMX_TRUE;
        openmaxStandPort->bIsFullOfBuffers = OMX_TRUE;
        tsem_up(openmaxStandPort->pAllocSem);
      }
      free(DMemName);
      return OMX_ErrorNone;
    }
  }
  return OMX_ErrorInsufficientResources;
}

OMX_ERRORTYPE base_port_FreeDmemBuffer(
  omx_base_PortType *openmaxStandPort,
  OMX_U32 nPortIndex,
  OMX_BUFFERHEADERTYPE* pBuffer) {
  OMX_U32 i, j;
  OMX_COMPONENTTYPE* omxComponent = openmaxStandPort->standCompContainer;
  omx_base_component_PrivateType* omx_base_component_Private = (omx_base_component_PrivateType*)omxComponent->pComponentPrivate;

  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for port %p\n", __func__, openmaxStandPort);
  if (nPortIndex != openmaxStandPort->sPortParam.nPortIndex) {
    return OMX_ErrorBadPortIndex;
  }
  if (PORT_IS_TUNNELED_N_BUFFER_SUPPLIER(openmaxStandPort)) {
    return OMX_ErrorBadPortIndex;
  }

  if (omx_base_component_Private->transientState != OMX_TransStateIdleToLoaded) {
    if (!openmaxStandPort->bIsTransientToDisabled) {
      DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s: %s port %ld is enabled and not allowed to free the buffers.\n", __func__,
          omx_base_component_Private->name, openmaxStandPort->sPortParam.nPortIndex);
      (*(omx_base_component_Private->callbacks->EventHandler))
        (omxComponent,
        omx_base_component_Private->callbackData,
        OMX_EventError,
        OMX_ErrorPortUnpopulated,
        nPortIndex,
        NULL);
      return OMX_ErrorIncorrectStateTransition;
    }
  }

  for(i=0; i < openmaxStandPort->sPortParam.nBufferCountActual; i++){
    if (openmaxStandPort->bBufferStateAllocated[i] & (BUFFER_ASSIGNED | BUFFER_ALLOCATED)) {
      openmaxStandPort->bIsFullOfBuffers = OMX_FALSE;
      if (openmaxStandPort->bBufferStateAllocated[i] & BUFFER_ALLOCATED) {
        MST_KMA* pKMA = openmaxStandPort->pInternalBufferStorage[i]->pAppPrivate;
        OMX_BOOL bReleaseId = OMX_FALSE;

        pthread_mutex_lock(&DMemNameLock);
        for (j = 0; j < NUM_VENC_DMEM_ID; j++) {
          if (gVENCDmenId[j] == pKMA->pUser) {
            gVENCDmenId[j] = NULL;
            bReleaseId = OMX_TRUE;
            break;
          }
        }
        pthread_mutex_unlock(&DMemNameLock);
        if (!bReleaseId)
          DEBUG(ALL_MESS_SHOW, "can't release demen id\n");
        OMX_Release_DMEM(pKMA->pUser, pKMA->mem_size);
        free(pKMA);
        openmaxStandPort->pInternalBufferStorage[i]->pAppPrivate = NULL;
        openmaxStandPort->pInternalBufferStorage[i]->pBuffer = NULL;
      } else if (openmaxStandPort->bBufferStateAllocated[i] & BUFFER_ASSIGNED) {
        free(pBuffer);
      }
      if(openmaxStandPort->bBufferStateAllocated[i] & HEADER_ALLOCATED) {
        free(openmaxStandPort->pInternalBufferStorage[i]);
        openmaxStandPort->pInternalBufferStorage[i]=NULL;
      }

      openmaxStandPort->bBufferStateAllocated[i] = BUFFER_FREE;
      openmaxStandPort->nNumAssignedBuffers--;
      if (openmaxStandPort->nNumAssignedBuffers == 0) {
        openmaxStandPort->sPortParam.bPopulated = OMX_FALSE;
        openmaxStandPort->bIsEmptyOfBuffers = OMX_TRUE;
        tsem_up(openmaxStandPort->pAllocSem);
      }
      return OMX_ErrorNone;
    }
  }
  return OMX_ErrorInsufficientResources;
}

OMX_ERRORTYPE base_port_AllocateTunnelDmemBuffer(
  omx_base_PortType *openmaxStandPort,
  OMX_U32 nPortIndex) {
  int i;
  OMX_COMPONENTTYPE* omxComponent = openmaxStandPort->standCompContainer;
  omx_base_component_PrivateType* omx_base_component_Private = (omx_base_component_PrivateType*)omxComponent->pComponentPrivate;
  OMX_ERRORTYPE eError=OMX_ErrorNone;
  OMX_U32 numRetry=0,nBufferSize;
  OMX_PARAM_PORTDEFINITIONTYPE sPortDef;
  OMX_U32 nLocalBufferCountActual;
  char* DMemName = NULL;
  MST_KMA* pKMA;
  int dmem_id;

  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for port %p\n", __func__, openmaxStandPort);
  if (nPortIndex != openmaxStandPort->sPortParam.nPortIndex) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s: Bad Port Index\n", __func__);
    return OMX_ErrorBadPortIndex;
  }
  if (! PORT_IS_TUNNELED_N_BUFFER_SUPPLIER(openmaxStandPort)) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s: Port is not tunneled Flag=%x\n", __func__, (int)openmaxStandPort->nTunnelFlags);
    return OMX_ErrorBadPortIndex;
  }

  if (omx_base_component_Private->transientState != OMX_TransStateLoadedToIdle) {
    if (!openmaxStandPort->bIsTransientToEnabled) {
      DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s: The port is not allowed to receive buffers\n", __func__);
      return OMX_ErrorIncorrectStateTransition;
    }
  }

  if (openmaxStandPort->sPortParam.eDomain == OMX_PortDomainVideo) {
    setHeader(&sPortDef, sizeof(OMX_PARAM_PORTDEFINITIONTYPE));
    sPortDef.nPortIndex = openmaxStandPort->nTunneledPort;
    sPortDef.format.video.eColorFormat = OMX_COLOR_FormatYUV420SemiPlanar;
    if (OMX_GetParameter(openmaxStandPort->hTunneledComponent, OMX_IndexParamPortDefinition, &sPortDef) != OMX_ErrorNone)
      return OMX_ErrorPortsNotCompatible;
  } else if (openmaxStandPort->sPortParam.eDomain == OMX_PortDomainImage) {
    setHeader(&sPortDef, sizeof(OMX_PARAM_PORTDEFINITIONTYPE));
    sPortDef.nPortIndex = openmaxStandPort->nTunneledPort;
    sPortDef.format.video.eColorFormat = OMX_COLOR_FormatYCbYCr;
    if (OMX_GetParameter(openmaxStandPort->hTunneledComponent, OMX_IndexParamPortDefinition, &sPortDef) != OMX_ErrorNone)
      return OMX_ErrorPortsNotCompatible;
  }

  nBufferSize = (sPortDef.nBufferSize > openmaxStandPort->sPortParam.nBufferSize) ? sPortDef.nBufferSize : openmaxStandPort->sPortParam.nBufferSize;
  if (sPortDef.format.video.nFrameWidth != openmaxStandPort->sPortParam.format.video.nFrameWidth ||
      sPortDef.format.video.nFrameHeight != openmaxStandPort->sPortParam.format.video.nFrameHeight)
    return OMX_ErrorPortsNotCompatible;

  nLocalBufferCountActual = openmaxStandPort->sPortParam.nBufferCountActual;
  if (nLocalBufferCountActual < sPortDef.nBufferCountActual) {
    nLocalBufferCountActual = sPortDef.nBufferCountActual;
    openmaxStandPort->sPortParam.nBufferCountActual = nLocalBufferCountActual;
  } else if (sPortDef.nBufferCountActual < nLocalBufferCountActual) {
    sPortDef.nBufferCountActual = nLocalBufferCountActual;
    if (OMX_SetParameter(openmaxStandPort->hTunneledComponent, OMX_IndexParamPortDefinition, &sPortDef) != OMX_ErrorNone)
      return OMX_ErrorPortsNotCompatible;
  }
  if (openmaxStandPort->sPortParam.nBufferCountActual == 0) {
    openmaxStandPort->sPortParam.bPopulated = OMX_TRUE;
    openmaxStandPort->bIsFullOfBuffers = OMX_TRUE;
    return OMX_ErrorNone;
  }

  DMemName = calloc(1, 16);
  for(i=0; i < openmaxStandPort->sPortParam.nBufferCountActual; i++){
    if (openmaxStandPort->bBufferStateAllocated[i] == BUFFER_FREE) {
      pKMA = calloc(1, sizeof(MST_KMA));
      if (pKMA == NULL) {
        free(DMemName);
        return OMX_ErrorInsufficientResources;
      }
      pKMA->sCameraStat[MST_CAMINFO_INDEX_MOTION].pData = calloc(1, sizeof(OMX_CAM_MOTION_STAT));
      if (pKMA->sCameraStat[MST_CAMINFO_INDEX_MOTION].pData == NULL) {
        free(DMemName);
        free(pKMA);
        return OMX_ErrorInsufficientResources;
      }
      pKMA->sCameraStat[MST_CAMINFO_INDEX_MOTION].nLength = sizeof(OMX_CAM_MOTION_STAT);
      pKMA->sCameraStat[MST_CAMINFO_INDEX_EDGE].pData = calloc(1, sizeof(OMX_CAM_AF_STAT));
      if (pKMA->sCameraStat[MST_CAMINFO_INDEX_EDGE].pData == NULL) {
        free(DMemName);
        free(pKMA->sCameraStat[MST_CAMINFO_INDEX_MOTION].pData);
        free(pKMA);
        return OMX_ErrorInsufficientResources;
      }
      pKMA->sCameraStat[MST_CAMINFO_INDEX_EDGE].nLength = sizeof(OMX_CAM_AF_STAT);

      dmem_id = get_encoder_input_dmem_name(nBufferSize, &DMemName);
      if (dmem_id < 0) {
        free(DMemName);
        free(pKMA->sCameraStat[MST_CAMINFO_INDEX_MOTION].pData);
        free(pKMA->sCameraStat[MST_CAMINFO_INDEX_EDGE].pData);
        free(pKMA);
        return OMX_ErrorInsufficientResources;
      }
      DEBUG(ALL_MESS_SHOW, "OMX DMemName:<%s> [%d]\n", DMemName, dmem_id);
      if (_OMX_Alloc_DMEM(DMemName, nBufferSize, &pKMA->pUser, &pKMA->pPhys, __func__, __LINE__) != OMX_ErrorNone) {
        free(pKMA->sCameraStat[MST_CAMINFO_INDEX_MOTION].pData);
        free(pKMA->sCameraStat[MST_CAMINFO_INDEX_EDGE].pData);
        free(pKMA);
        break;
      }
      pthread_mutex_lock(&DMemNameLock);
      gVENCDmenId[dmem_id] = pKMA->pUser;
      pthread_mutex_unlock(&DMemNameLock);

      pKMA->mem_size = nBufferSize;
      if (sPortDef.nBufferAddrOffset || openmaxStandPort->sPortParam.nBufferAddrOffset) {
        pKMA->offset = sPortDef.nBufferAddrOffset ? sPortDef.nBufferAddrOffset : openmaxStandPort->sPortParam.nBufferAddrOffset;
        DEBUG(ALL_MESS_SHOW, "pKMA->offset:<%d>\n", (int)pKMA->offset);
      }

      /*Retry more than once, if the tunneled component is not in Loaded->Idle State*/
      while(numRetry <TUNNEL_USE_BUFFER_RETRY) {
        eError=OMX_UseBuffer(openmaxStandPort->hTunneledComponent,&openmaxStandPort->pInternalBufferStorage[i],
                             openmaxStandPort->nTunneledPort,pKMA,nBufferSize,pKMA->pUser);
        if(eError!=OMX_ErrorNone) {
          if((eError ==  OMX_ErrorIncorrectStateTransition) && numRetry<TUNNEL_USE_BUFFER_RETRY) {
            usleep(TUNNEL_USE_BUFFER_RETRY_USLEEP_TIME);
            numRetry++;
            continue;
          }
          break;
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
        OMX_Release_DMEM(pKMA->pUser, pKMA->mem_size);
        free(pKMA->sCameraStat[MST_CAMINFO_INDEX_MOTION].pData);
        free(pKMA->sCameraStat[MST_CAMINFO_INDEX_EDGE].pData);
        free(pKMA);
        free(DMemName);
        return eError;
      }
      openmaxStandPort->bBufferStateAllocated[i] = BUFFER_ALLOCATED;
      openmaxStandPort->nNumAssignedBuffers++;
      if (openmaxStandPort->sPortParam.nBufferCountActual == openmaxStandPort->nNumAssignedBuffers) {
        openmaxStandPort->sPortParam.bPopulated = OMX_TRUE;
        openmaxStandPort->bIsFullOfBuffers = OMX_TRUE;
      }
      if (queue(openmaxStandPort->pBufferQueue, openmaxStandPort->pInternalBufferStorage[i]))
        return OMX_ErrorInsufficientResources;
    }
  }
  free(DMemName);
  return OMX_ErrorNone;
}

OMX_ERRORTYPE base_port_FreeTunnelDmemBuffer(
  omx_base_PortType *openmaxStandPort,
  OMX_U32 nPortIndex) {
  OMX_U32 i, ite, j;
  OMX_COMPONENTTYPE* omxComponent = openmaxStandPort->standCompContainer;
  omx_base_component_PrivateType* omx_base_component_Private = (omx_base_component_PrivateType*)omxComponent->pComponentPrivate;
  OMX_ERRORTYPE eError=OMX_ErrorNone;
  OMX_U32 numRetry=0;
  MST_KMA* pKMA;

  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for port %p\n", __func__, openmaxStandPort);
  if (nPortIndex != openmaxStandPort->sPortParam.nPortIndex) {
    return OMX_ErrorBadPortIndex;
  }
  if (! PORT_IS_TUNNELED_N_BUFFER_SUPPLIER(openmaxStandPort)) {
    return OMX_ErrorBadPortIndex;
  }

  if (omx_base_component_Private->transientState != OMX_TransStateIdleToLoaded) {
    if (!openmaxStandPort->bIsTransientToDisabled) {
      DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s: %s port %ld is enabled and not allowed to free the buffers.\n", __func__,
          omx_base_component_Private->name, openmaxStandPort->sPortParam.nPortIndex);
      (*(omx_base_component_Private->callbacks->EventHandler))
        (omxComponent,
        omx_base_component_Private->callbackData,
        OMX_EventError,
        OMX_ErrorPortUnpopulated,
        nPortIndex,
        NULL);
      return OMX_ErrorIncorrectStateTransition;
    }
  }

  for(i=0; i < openmaxStandPort->sPortParam.nBufferCountActual; i++){
    if (openmaxStandPort->bBufferStateAllocated[i] & (BUFFER_ASSIGNED | BUFFER_ALLOCATED)) {
      OMX_BOOL bReleaseId = OMX_FALSE;

      openmaxStandPort->bIsFullOfBuffers = OMX_FALSE;
      if (openmaxStandPort->bBufferStateAllocated[i] & BUFFER_ALLOCATED)
        openmaxStandPort->pInternalBufferStorage[i]->pBuffer = NULL;
      pKMA = openmaxStandPort->pInternalBufferStorage[i]->pAppPrivate;

      pthread_mutex_lock(&DMemNameLock);
      for (j = 0; j < NUM_VENC_DMEM_ID; j++) {
        if (gVENCDmenId[j] == pKMA->pUser) {
          gVENCDmenId[j] = NULL;
          bReleaseId = OMX_TRUE;
          break;
        }
      }
      pthread_mutex_unlock(&DMemNameLock);
      if (!bReleaseId)
        DEBUG(ALL_MESS_SHOW, "can't release demen id\n");
      OMX_Release_DMEM(pKMA->pUser, pKMA->mem_size);

      /*Retry more than once, if the tunneled component is not in Idle->Loaded State*/
      while(numRetry <TUNNEL_USE_BUFFER_RETRY) {
        eError=OMX_FreeBuffer(openmaxStandPort->hTunneledComponent,openmaxStandPort->nTunneledPort,openmaxStandPort->pInternalBufferStorage[i]);
        if(eError!=OMX_ErrorNone) {
          if((eError ==  OMX_ErrorIncorrectStateTransition) && numRetry<TUNNEL_USE_BUFFER_RETRY) {
            usleep(TUNNEL_USE_BUFFER_RETRY_USLEEP_TIME);
            numRetry++;
            continue;
          }
          return eError;
        } else {
          break;
        }
      }
      openmaxStandPort->bBufferStateAllocated[i] = BUFFER_FREE;
      openmaxStandPort->nNumAssignedBuffers--;

      for (ite = 0; ite < NUM_MST_CAMINFO; ite++) {
        if (pKMA->sCameraStat[ite].pData)
          free(pKMA->sCameraStat[ite].pData);
      }
      free(pKMA);

      if (openmaxStandPort->nNumAssignedBuffers == 0) {
        openmaxStandPort->sPortParam.bPopulated = OMX_FALSE;
        openmaxStandPort->bIsEmptyOfBuffers = OMX_TRUE;
      }
    }
  }
  DEBUG(VVHE_MESSAGES | DEB_LEV_FUNCTION_NAME, "[-] %s\n", __func__);
  return OMX_ErrorNone;
}

OMX_ERRORTYPE base_port_UseDmemBuffer(
  omx_base_PortType *openmaxStandPort,
  OMX_BUFFERHEADERTYPE** ppBufferHdr,
  OMX_U32 nPortIndex,
  OMX_PTR pAppPrivate,
  OMX_U32 nSizeBytes,
  OMX_U8* pBuffer) {

  unsigned int i;
  OMX_BUFFERHEADERTYPE* returnBufferHeader;
  OMX_COMPONENTTYPE* omxComponent = openmaxStandPort->standCompContainer;
  omx_base_component_PrivateType* omx_base_component_Private = (omx_base_component_PrivateType*)omxComponent->pComponentPrivate;
  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for port %p\n", __func__, openmaxStandPort);
  if (nPortIndex != openmaxStandPort->sPortParam.nPortIndex) {
    return OMX_ErrorBadPortIndex;
  }
  if (PORT_IS_TUNNELED_N_BUFFER_SUPPLIER(openmaxStandPort)) {
    return OMX_ErrorBadPortIndex;
  }

  if (omx_base_component_Private->transientState != OMX_TransStateLoadedToIdle) {
    if (!openmaxStandPort->bIsTransientToEnabled) {
      DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s: The port of Comp %s is not allowed to receive buffers\n", __func__,omx_base_component_Private->name);
      return OMX_ErrorIncorrectStateTransition;
    }
  }

  if(nSizeBytes < openmaxStandPort->sPortParam.nBufferSize) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s: Port %d Given Buffer Size %u is less than Minimum Buffer Size %u\n", __func__, (int)nPortIndex, (int)nSizeBytes, (int)openmaxStandPort->sPortParam.nBufferSize);
    return OMX_ErrorIncorrectStateTransition;
  }

  for(i=0; i < openmaxStandPort->sPortParam.nBufferCountActual; i++){
    if (openmaxStandPort->bBufferStateAllocated[i] == BUFFER_FREE) {
      openmaxStandPort->pInternalBufferStorage[i] = calloc(1,sizeof(OMX_BUFFERHEADERTYPE));
      if (!openmaxStandPort->pInternalBufferStorage[i]) {
        return OMX_ErrorInsufficientResources;
      }
      openmaxStandPort->bIsEmptyOfBuffers = OMX_FALSE;
      setHeader(openmaxStandPort->pInternalBufferStorage[i], sizeof(OMX_BUFFERHEADERTYPE));

      openmaxStandPort->pInternalBufferStorage[i]->pBuffer = pBuffer;
      openmaxStandPort->pInternalBufferStorage[i]->nAllocLen = nSizeBytes;
      openmaxStandPort->pInternalBufferStorage[i]->pPlatformPrivate = openmaxStandPort;
      openmaxStandPort->pInternalBufferStorage[i]->pAppPrivate = pAppPrivate;
      openmaxStandPort->bBufferStateAllocated[i] = BUFFER_ASSIGNED;
      openmaxStandPort->bBufferStateAllocated[i] |= HEADER_ALLOCATED;
      returnBufferHeader = calloc(1,sizeof(OMX_BUFFERHEADERTYPE));
      if (!returnBufferHeader) {
        return OMX_ErrorInsufficientResources;
      }
      setHeader(returnBufferHeader, sizeof(OMX_BUFFERHEADERTYPE));
      returnBufferHeader->pBuffer = pBuffer;
      returnBufferHeader->nAllocLen = nSizeBytes;
      returnBufferHeader->pPlatformPrivate = openmaxStandPort;
      returnBufferHeader->pAppPrivate = pAppPrivate;
      *ppBufferHdr = returnBufferHeader;
      if (openmaxStandPort->sPortParam.eDir == OMX_DirInput) {
        openmaxStandPort->pInternalBufferStorage[i]->nInputPortIndex = openmaxStandPort->sPortParam.nPortIndex;
        returnBufferHeader->nInputPortIndex = openmaxStandPort->sPortParam.nPortIndex;
      } else {
        openmaxStandPort->pInternalBufferStorage[i]->nOutputPortIndex = openmaxStandPort->sPortParam.nPortIndex;
        returnBufferHeader->nOutputPortIndex = openmaxStandPort->sPortParam.nPortIndex;
      }
      *ppBufferHdr = returnBufferHeader;
      openmaxStandPort->nNumAssignedBuffers++;
      DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "openmaxStandPort->nNumAssignedBuffers %i\n", (int)openmaxStandPort->nNumAssignedBuffers);

      if (openmaxStandPort->sPortParam.nBufferCountActual == openmaxStandPort->nNumAssignedBuffers) {
        openmaxStandPort->sPortParam.bPopulated = OMX_TRUE;
        openmaxStandPort->bIsFullOfBuffers = OMX_TRUE;
        tsem_up(openmaxStandPort->pAllocSem);
      }
      DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s for port %p\n", __func__, openmaxStandPort);
      return OMX_ErrorNone;
    }
  }
  DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s Error: no available buffers CompName=%s\n",__func__,omx_base_component_Private->name);
  return OMX_ErrorInsufficientResources;
}
