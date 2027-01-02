/**
  src/omxcore.h

  OpenMAX Integration Layer Core. This library implements the OpenMAX core
  responsible for environment setup, components tunneling and communication.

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

#ifndef __ST_OMXCORE_H__
#define __ST_OMXCORE_H__

#include <OMX_Component.h>
#include <OMX_Types.h>
#include <pthread.h>

#include "utils.h"
#include "procfs.h"
#include "rate_control.h"
#include "component_loader.h"
#include "omx_comp_debug_levels.h"
#ifdef ANDROID_COMPILATION
#include <oscl_base_macros.h>
#else
#define OSCL_IMPORT_REF
#define OSCL_EXPORT_REF
#endif

//forward decl
struct BOSA_COMPONENTLOADER;

typedef struct PortInfo {
	char SendBufferFps[32];
	char ReturnBufferFps[32];
	OMX_U32 BufferQueueSize;
}PortInfo;

typedef struct mmap_data_bela
{
	char DevName[32];
	PortInfo VMFE_PortInfo[3][2];
	PortInfo VVHE_PortInfo[3][2];
	PortInfo VSRC_PortInfo[4];
	PortInfo VSPL_PortInfo[2][4];
	PortInfo ISPL_PortInfo[4];
	PortInfo IJPE_PortInfo[2];
	PortInfo VJPE_PortInfo[2];
	PortInfo ASRC_PortInfo[1];
	PortInfo ASINK_PortInfo[1];
	PortInfo AVQE_PortInfo[2];
	PortInfo ASPL_PortInfo[5];
	PortInfo ADEC_PortInfo[4][2];
	PortInfo AENC_PortInfo[4][2];
}mmap_data_bela;

extern mmap_data_bela* pProcData;

OMX_ERRORTYPE BOSA_AddComponentLoader(struct BOSA_COMPONENTLOADER *pLoader);
int _OMX_PropertyGet(const char *key, char *value, const char *default_value);
int _OMX_PropertySet(const char *key, const char *value);
void* _OMX_Malloc_Debug(OMX_U32 size, const char* func, const OMX_S32 line);
void* _OMX_Realloc_Debug(void* pData , OMX_U32 newsize, const char* func,const OMX_S32 line);
void* _OMX_Calloc_Debug(const OMX_U32 num, OMX_U32 size, const char* func, const OMX_S32 line);
void _OMX_Free_Debug(void* pData);
OMX_ERRORTYPE _OMX_Alloc_DMEM(const char* name, OMX_U32 size, void** ppUserPtr, void** pPhysAddr, const char* func, const OMX_S32 line);

#define OMX_Alloc_DMEM(name, size, ppUserPtr, ppPhys) _OMX_Alloc_DMEM(name,size,ppUserPtr,ppPhys, __FUNCTION__, __LINE__)
OMX_ERRORTYPE OMX_Release_DMEM(OMX_U8* UserPtr,OMX_U32 size);
#define _OMX_Malloc(size) malloc(size)
#define _OMX_Calloc(num,size) calloc(num,size)
#define _OMX_Realloc(ptr, size) realloc(ptr, size)
#define _OMX_Free(pData) free(pData)

#define SubEncoderCount 8
#define SubEncoderIdStart 1


/** Defines the major version of the core */
#define SPECVERSIONMAJOR  1
/** Defines the minor version of the core */
#define SPECVERSIONMINOR  1
/** Defines the revision of the core */
#define SPECREVISION      0
/** Defines the step version of the core */
#define SPECSTEP          0

#endif
