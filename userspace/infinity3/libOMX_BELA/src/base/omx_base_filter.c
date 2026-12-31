/**
  src/base/omx_base_filter.c

  OpenMAX Base Filter component. This component does not perform any multimedia
  processing. It derives from base component and contains two ports. It can be used
  as a base class for codec and filter components.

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

#include <unistd.h>
#include <asm/unistd.h>
#include <omxcore.h>

#include "omx_base_filter.h"

OSCL_EXPORT_REF OMX_ERRORTYPE omx_base_filter_Constructor(OMX_COMPONENTTYPE *openmaxStandComp,OMX_STRING cComponentName) {
  OMX_ERRORTYPE err;
  omx_base_filter_PrivateType* omx_base_filter_Private;

  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s of component %p\n", __func__, openmaxStandComp);
  if (openmaxStandComp->pComponentPrivate) {
    omx_base_filter_Private = (omx_base_filter_PrivateType*)openmaxStandComp->pComponentPrivate;
  } else {
    omx_base_filter_Private = calloc(1,sizeof(omx_base_filter_PrivateType));
    if (!omx_base_filter_Private) {
    	DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "Insufficient memory in %s\n", __func__);
    	return OMX_ErrorInsufficientResources;
    }
    openmaxStandComp->pComponentPrivate=omx_base_filter_Private;
  }

  /* Call the base class constructor */
  err = omx_base_component_Constructor(openmaxStandComp,cComponentName);
  if (err != OMX_ErrorNone) {
	  DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "The base constructor failed in %s\n", __func__);
	  return err;
  }
  /* here we can override whatever defaults the base_component constructor set
  * e.g. we can override the function pointers in the private struct */
  omx_base_filter_Private = openmaxStandComp->pComponentPrivate;

  omx_base_filter_Private->BufferMgmtFunction = omx_base_filter_BufferMgmtFunction;

  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s of component %p\n", __func__, openmaxStandComp);
  return OMX_ErrorNone;
}

OSCL_EXPORT_REF OMX_ERRORTYPE omx_base_filter_Destructor(OMX_COMPONENTTYPE *openmaxStandComp) {
	OMX_ERRORTYPE err;
	  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s of component %p\n", __func__, openmaxStandComp);
	  err = omx_base_component_Destructor(openmaxStandComp);
	  if (err != OMX_ErrorNone) {
		  DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "The base component destructor failed\n");
		  return err;
	  }
	  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s of component %p\n", __func__, openmaxStandComp);
	  return OMX_ErrorNone;
}

/** This is the central function for component processing. It
  * is executed in a separate thread, is synchronized with
  * semaphores at each port, those are released each time a new buffer
  * is available on the given port.
  */
void* omx_base_filter_BufferMgmtFunction (void* param) {
  OMX_COMPONENTTYPE* openmaxStandComp = (OMX_COMPONENTTYPE*)param;
  omx_base_filter_PrivateType* omx_base_filter_Private = (omx_base_filter_PrivateType*)openmaxStandComp->pComponentPrivate;
  omx_base_PortType *pInPort=(omx_base_PortType *)omx_base_filter_Private->ports[OMX_BASE_FILTER_INPUTPORT_INDEX];
  omx_base_PortType *pOutPort=(omx_base_PortType *)omx_base_filter_Private->ports[OMX_BASE_FILTER_OUTPUTPORT_INDEX];
  tsem_t* pInputSem = pInPort->pBufferSem;
  tsem_t* pOutputSem = pOutPort->pBufferSem;
  tsem_t* pProcessedInputBufferSem = pInPort->pProcessedBufferSem;
  queue_t* pInputQueue = pInPort->pBufferQueue;
  queue_t* pOutputQueue = pOutPort->pBufferQueue;
  queue_t* pProcessedInputBufferQueue = pInPort->pProcessedBufferQueue;
  OMX_BUFFERHEADERTYPE* pOutputBuffer=NULL;
  OMX_BUFFERHEADERTYPE* pInputBuffer=NULL;
  OMX_BUFFERHEADERTYPE* pProcessedInputBuffer=NULL;
  OMX_BOOL isInputBufferNeeded=OMX_TRUE,isOutputBufferNeeded=OMX_TRUE;
  OMX_BOOL isBlockingMode=OMX_FALSE;
  PortInfo *hPortInfo;
  int inBufExchanged=0,outBufExchanged=0;
  int ret;
  unsigned int timeout;
  int i,nelem;

  omx_base_filter_Private->bellagioThreads->nThreadBufferMngtID = (long int)syscall(__NR_gettid);
  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s of component %p\n", __func__, openmaxStandComp);
  DEBUG(BELA_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s the thread ID is %i\n", __func__, (int)omx_base_filter_Private->bellagioThreads->nThreadBufferMngtID);

  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);
  if (strcmp(rindex(omx_base_filter_Private->name, '.') + 1, "vqe") == 0) {
    isBlockingMode = OMX_TRUE;
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "<%s> isBlockingMode<0x%x>\n", rindex(omx_base_filter_Private->name, '.') + 1, isBlockingMode);
  }
  /* checks if the component is in a state able to receive buffers */
  while(omx_base_filter_Private->state == OMX_StateIdle || omx_base_filter_Private->state == OMX_StateExecuting ||  omx_base_filter_Private->state == OMX_StatePause ||
    omx_base_filter_Private->transientState == OMX_TransStateLoadedToIdle){

    /*Wait till the ports are being flushed*/
    pthread_mutex_lock(&omx_base_filter_Private->flush_mutex);
    while( PORT_IS_BEING_FLUSHED(pInPort) ||
           PORT_IS_BEING_FLUSHED(pOutPort)) {
      pthread_mutex_unlock(&omx_base_filter_Private->flush_mutex);

      DEBUG(BELA_MESSAGES | DEB_LEV_FULL_SEQ, "In %s 1 signaling flush all cond iE=%d,iF=%d,oE=%d,oF=%d iSemVal=%d,oSemval=%d\n",
        __func__,inBufExchanged,isInputBufferNeeded,outBufExchanged,isOutputBufferNeeded,pInputSem->semval,pOutputSem->semval);

      if(isOutputBufferNeeded==OMX_FALSE && PORT_IS_BEING_FLUSHED(pOutPort)) {
        pOutPort->ReturnBufferFunction(pOutPort,pOutputBuffer);
        outBufExchanged--;
        pOutputBuffer=NULL;
        isOutputBufferNeeded=OMX_TRUE;
        DEBUG(BELA_MESSAGES | DEB_LEV_FULL_SEQ, "Ports are flushing,so returning output buffer\n");
      }

      if(isInputBufferNeeded==OMX_FALSE && PORT_IS_BEING_FLUSHED(pInPort)) {
        pInPort->ReturnBufferFunction(pInPort,pInputBuffer);
        inBufExchanged--;
        pInputBuffer=NULL;
        isInputBufferNeeded=OMX_TRUE;
        DEBUG(BELA_MESSAGES | DEB_LEV_FULL_SEQ, "Ports are flushing,so returning input buffer\n");
      }

      if(PORT_IS_BEING_FLUSHED(pInPort)) {
        while(getquenelem(pProcessedInputBufferQueue) > 0) {
          tsem_down(pProcessedInputBufferSem);
          pProcessedInputBuffer = dequeue(pProcessedInputBufferQueue);
          if(pProcessedInputBuffer == NULL) {
            DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "%s LINE %d: Dequeue ProcessedInputBufferQueue failed, semval=%d, nelem=%d\n", __func__, __LINE__,
                pProcessedInputBufferSem->semval, getquenelem(pProcessedInputBufferQueue));
            break;
          }
          DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: Dequeue ProcessedInputBufferQueue, semval=%d, nelem=%d\n", __func__, __LINE__,
              pProcessedInputBufferSem->semval, getquenelem(pProcessedInputBufferQueue));
          DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: Return input buffer = %p, Flag = 0x%lx, TS = %lld, FilledLen = %lu\n", __func__, __LINE__,
              pProcessedInputBuffer, pProcessedInputBuffer->nFlags, pProcessedInputBuffer->nTimeStamp, pProcessedInputBuffer->nFilledLen);
          outBufExchanged--;
          pInPort->ReturnBufferFunction(pInPort,pProcessedInputBuffer);
        }
      }

      DEBUG(BELA_MESSAGES | DEB_LEV_FULL_SEQ, "In %s 2 signaling flush all cond iE=%d,iF=%d,oE=%d,oF=%d iSemVal=%d,oSemval=%d\n",
        __func__,inBufExchanged,isInputBufferNeeded,outBufExchanged,isOutputBufferNeeded,pInputSem->semval,pOutputSem->semval);

      tsem_up(omx_base_filter_Private->flush_all_condition);
      tsem_down(omx_base_filter_Private->flush_condition);
      pthread_mutex_lock(&omx_base_filter_Private->flush_mutex);
    }
    pthread_mutex_unlock(&omx_base_filter_Private->flush_mutex);

    DEBUG(BELA_MESSAGES | DEB_LEV_FULL_SEQ, "LINE %d: [%s] bMgmtSem = %d, isInputBufferNeeded = %d, pInputSem = %d, isOutputBufferNeeded = %d, pOutputSem = %d\n", __LINE__,
        omx_base_filter_Private->name, omx_base_filter_Private->bMgmtSem->semval, isInputBufferNeeded, pInputSem->semval, isOutputBufferNeeded, pOutputSem->semval);

    /*No buffer to process. So wait here*/
    while(omx_base_filter_Private->state != OMX_StateLoaded && omx_base_filter_Private->state != OMX_StateInvalid) {
      if(PORT_IS_BEING_FLUSHED(pInPort) || PORT_IS_BEING_FLUSHED(pOutPort))
        break;
      if(isInputBufferNeeded != OMX_TRUE || pInputSem->semval != 0)
        break;

      //Signaled from EmptyThisBuffer or FillThisBuffer or some thing else
      do {
        timeout = 0;
        if(omx_base_filter_Private->state == OMX_StateExecuting) {
          if(omx_base_filter_Private->stTargetFramerate.nFmrateNum && omx_base_filter_Private->stTargetFramerate.nFmrateDen) {
            timeout = omx_base_filter_Private->stTargetFramerate.nFmrateNum / omx_base_filter_Private->stTargetFramerate.nFmrateDen;
            if(timeout)
              timeout = 5000 / (int)(timeout * 2);
          }
        }
        ret = tsem_timed_down(omx_base_filter_Private->bMgmtSem, timeout);
        if(ret != 0)
          DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "[%s] have no input buffer for %d ms\n", omx_base_filter_Private->name, timeout);
      } while(ret != 0);
    }
    if(omx_base_filter_Private->state == OMX_StateLoaded || omx_base_filter_Private->state == OMX_StateInvalid) {
      DEBUG(BELA_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s Buffer Management Thread is exiting\n",__func__);
      break;
    }
    if(isBlockingMode) {
      if((isOutputBufferNeeded==OMX_TRUE && pOutputSem->semval==0) &&
        (omx_base_filter_Private->state != OMX_StateLoaded && omx_base_filter_Private->state != OMX_StateInvalid) &&
         !(PORT_IS_BEING_FLUSHED(pInPort) || PORT_IS_BEING_FLUSHED(pOutPort))) {
        //Signaled from EmptyThisBuffer or FillThisBuffer or some thing else
        DEBUG(BELA_MESSAGES | DEB_LEV_FULL_SEQ, "Waiting for next output buffer\n");
        timeout = 1000;
        while(tsem_timed_down(omx_base_filter_Private->bMgmtSem, timeout) != 0) {
          DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "[%s] have no output buffer for %d ms\n", omx_base_filter_Private->name, timeout);
        }
      }
      if(omx_base_filter_Private->state == OMX_StateLoaded || omx_base_filter_Private->state == OMX_StateInvalid) {
        DEBUG(BELA_MESSAGES | DEB_LEV_SIMPLE_SEQ, "In %s Buffer Management Thread is exiting\n",__func__);
        break;
      }
    }

    DEBUG(BELA_MESSAGES | DEB_LEV_FULL_SEQ, "Waiting for input buffer semval=%d in %s\n",pInputSem->semval, __func__);
    if(pInputSem->semval>0 && isInputBufferNeeded==OMX_TRUE ) {
      tsem_down(pInputSem);
      if(pInputQueue->nelem>0){
        inBufExchanged++;
        isInputBufferNeeded=OMX_FALSE;
        pInputBuffer = dequeue(pInputQueue);
        if(pInputBuffer == NULL){
          DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "Had NULL input buffer!!\n");
          break;
        }
        hPortInfo = OMX_Procfs_GetPortInfoHandler(pInPort);
        if(hPortInfo)
          hPortInfo->BufferQueueSize = getquenelem(pInPort->pBufferQueue);
      }
    }
    /*When we have input buffer to process then get one output buffer*/
    if(pOutputSem->semval>0 && isOutputBufferNeeded==OMX_TRUE) {
      tsem_down(pOutputSem);
      if(pOutputQueue->nelem>0){
        outBufExchanged++;
        isOutputBufferNeeded=OMX_FALSE;
        pOutputBuffer = dequeue(pOutputQueue);
        if(pOutputBuffer == NULL){
          DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "Had NULL output buffer!! op is=%d,iq=%d\n",pOutputSem->semval,pOutputQueue->nelem);
          break;
        }
        hPortInfo = OMX_Procfs_GetPortInfoHandler(pOutPort);
        if(hPortInfo)
          hPortInfo->BufferQueueSize = getquenelem(pOutPort->pBufferQueue);
      }
    }

    if(isInputBufferNeeded==OMX_FALSE) {
      if(pInputBuffer->hMarkTargetComponent != NULL){
        if((OMX_COMPONENTTYPE*)pInputBuffer->hMarkTargetComponent ==(OMX_COMPONENTTYPE *)openmaxStandComp) {
          /*Clear the mark and generate an event*/
          (*(omx_base_filter_Private->callbacks->EventHandler))
            (openmaxStandComp,
            omx_base_filter_Private->callbackData,
            OMX_EventMark, /* The command was completed */
            1, /* The commands was a OMX_CommandStateSet */
            0, /* The state has been changed in message->messageParam2 */
            pInputBuffer->pMarkData);
        } else {
          /*If this is not the target component then pass the mark*/
          omx_base_filter_Private->pMark.hMarkTargetComponent = pInputBuffer->hMarkTargetComponent;
          omx_base_filter_Private->pMark.pMarkData            = pInputBuffer->pMarkData;
        }
        pInputBuffer->hMarkTargetComponent = NULL;
      }
    }

    if(isInputBufferNeeded==OMX_FALSE && isOutputBufferNeeded==OMX_FALSE) {

      if(omx_base_filter_Private->pMark.hMarkTargetComponent != NULL){
        pOutputBuffer->hMarkTargetComponent = omx_base_filter_Private->pMark.hMarkTargetComponent;
        pOutputBuffer->pMarkData            = omx_base_filter_Private->pMark.pMarkData;
        omx_base_filter_Private->pMark.hMarkTargetComponent = NULL;
        omx_base_filter_Private->pMark.pMarkData            = NULL;
      }

      pOutputBuffer->nTimeStamp = pInputBuffer->nTimeStamp;
      if((pInputBuffer->nFlags & OMX_BUFFERFLAG_STARTTIME) == OMX_BUFFERFLAG_STARTTIME) {
         DEBUG(BELA_MESSAGES | DEB_LEV_FULL_SEQ, "Detected  START TIME flag in the input buffer filled len=%d\n", (int)pInputBuffer->nFilledLen);
         pOutputBuffer->nFlags = pInputBuffer->nFlags;
         pInputBuffer->nFlags = 0;
      }

      if(omx_base_filter_Private->state == OMX_StateExecuting)  {
        if (omx_base_filter_Private->BufferMgmtCallback && pInputBuffer->nFilledLen > 0) {
          (*(omx_base_filter_Private->BufferMgmtCallback))(openmaxStandComp, pInputBuffer, pOutputBuffer);
        } else {
          /*It no buffer management call back the explicitly consume input buffer*/
          pInputBuffer->nFilledLen = 0;
        }
      } else if(!(PORT_IS_BEING_FLUSHED(pInPort) || PORT_IS_BEING_FLUSHED(pOutPort))) {
        DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s Received Buffer in non-Executing State(%x)\n", __func__, (int)omx_base_filter_Private->state);
      } else {
          pInputBuffer->nFilledLen = 0;
      }

      if((pInputBuffer->nFlags & OMX_BUFFERFLAG_EOS) == OMX_BUFFERFLAG_EOS && pInputBuffer->nFilledLen==0) {
        DEBUG(BELA_MESSAGES | DEB_LEV_FULL_SEQ, "Detected EOS flags in input buffer filled len=%d\n", (int)pInputBuffer->nFilledLen);
        pOutputBuffer->nFlags=pInputBuffer->nFlags;
        pInputBuffer->nFlags=0;
        (*(omx_base_filter_Private->callbacks->EventHandler))
          (openmaxStandComp,
          omx_base_filter_Private->callbackData,
          OMX_EventBufferFlag, /* The command was completed */
          1, /* The commands was a OMX_CommandStateSet */
          pOutputBuffer->nFlags, /* The state has been changed in message->messageParam2 */
          NULL);
        omx_base_filter_Private->bIsEOSReached = OMX_TRUE;
      }
      if(omx_base_filter_Private->state==OMX_StatePause && !(PORT_IS_BEING_FLUSHED(pInPort) || PORT_IS_BEING_FLUSHED(pOutPort))) {
        /*Waiting at paused state*/
        tsem_wait(omx_base_filter_Private->bStateSem);
      }

      /*If EOS and Input buffer Filled Len Zero then Return output buffer immediately*/
      if((pOutputBuffer->nFilledLen != 0) || ((pOutputBuffer->nFlags & OMX_BUFFERFLAG_EOS) == OMX_BUFFERFLAG_EOS) || (omx_base_filter_Private->bIsEOSReached == OMX_TRUE)) {
        pOutPort->ReturnBufferFunction(pOutPort,pOutputBuffer);
        outBufExchanged--;
        pOutputBuffer=NULL;
        isOutputBufferNeeded=OMX_TRUE;
      }
    } else if(isInputBufferNeeded==OMX_FALSE && !isBlockingMode) {
      /*No output buffer, so the input buffer is dropped*/
      pInputBuffer->nFilledLen = 0;
    }

    if(omx_base_filter_Private->state==OMX_StatePause && !(PORT_IS_BEING_FLUSHED(pInPort) || PORT_IS_BEING_FLUSHED(pOutPort))) {
      /*Waiting at paused state*/
      tsem_wait(omx_base_filter_Private->bStateSem);
    }

    /*Input Buffer has been completely consumed. So, return input buffer*/
    if((isInputBufferNeeded == OMX_FALSE) && (pInputBuffer->nFilledLen==0)) {
      DEBUG(BELA_MESSAGES | DEB_LEV_FULL_SEQ, "%s LINE %d: Has input buffer = %p, Flag = 0x%lx, TS = %lld, FilledLen = %lu\n", __func__, __LINE__,
          pInputBuffer, pInputBuffer->nFlags, pInputBuffer->nTimeStamp, pInputBuffer->nFilledLen);

      /*The encoder has finished with a buffer kept before*/
      if(pInputBuffer->nFlags & OMX_BUFFERFLAG_RETURN_PREV) {
        pInputBuffer->nFlags &= ~OMX_BUFFERFLAG_RETURN_PREV;
        if(getquenelem(pProcessedInputBufferQueue) > 0) {
          nelem = getquenelem(pProcessedInputBufferQueue);
          for(i = 0; i < nelem; i++) {
            if(pInputBuffer->pEncoderRetrunBuffer) {
              tsem_down(pProcessedInputBufferSem);
              pProcessedInputBuffer = dequeue(pProcessedInputBufferQueue);
              if(pProcessedInputBuffer == NULL) {
                DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "%s LINE %d: Dequeue ProcessedInputBufferQueue failed, semval=%d, nelem=%d\n", __func__, __LINE__,
                    pProcessedInputBufferSem->semval, getquenelem(pProcessedInputBufferQueue));
                break;
              }
              if(pProcessedInputBuffer->pBuffer == pInputBuffer->pEncoderRetrunBuffer) {
                pInPort->ReturnBufferFunction(pInPort,pProcessedInputBuffer);
                outBufExchanged--;
                pInputBuffer->pEncoderRetrunBuffer = NULL;
                break;
              }
              if(queue(pProcessedInputBufferQueue, pProcessedInputBuffer)) {
                DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "%s LINE %d: Queue ProcessedInputBufferQueue failed, semval=%d, nelem=%d\n", __func__, __LINE__,
                    pProcessedInputBufferSem->semval, getquenelem(pProcessedInputBufferQueue));
                break;
              }
              tsem_up(pProcessedInputBufferSem);
            }
          }
        }
      }

      /*The encoder still needs this buffer, so keep it*/
      if(pInputBuffer->nFlags & OMX_BUFFERFLAG_CACHED) {
        pInputBuffer->nFlags &= ~OMX_BUFFERFLAG_CACHED;
        if(queue(pProcessedInputBufferQueue, pInputBuffer)) {
          DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "%s LINE %d: Queue ProcessedInputBufferQueue failed, semval=%d, nelem=%d\n", __func__, __LINE__,
              pProcessedInputBufferSem->semval, getquenelem(pProcessedInputBufferQueue));
          break;
        }
        tsem_up(pProcessedInputBufferSem);
        DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: Queue ProcessedInputBufferQueue, semval=%d, nelem=%d\n", __func__, __LINE__,
            pProcessedInputBufferSem->semval, getquenelem(pProcessedInputBufferQueue));
        DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "%s LINE %d: Cache input buffer = %p, Flag = 0x%lx, TS = %lld, FilledLen = %lu\n", __func__, __LINE__,
            pInputBuffer, pInputBuffer->nFlags, pInputBuffer->nTimeStamp, pInputBuffer->nFilledLen);
      } else {
        pInPort->ReturnBufferFunction(pInPort,pInputBuffer);
        inBufExchanged--;
      }
      pInputBuffer=NULL;
      isInputBufferNeeded=OMX_TRUE;
    }
  }
  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s of component %p\n", __func__, openmaxStandComp);
  return NULL;
}
