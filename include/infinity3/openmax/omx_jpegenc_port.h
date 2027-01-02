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
#ifndef __OMX_JPEGENC_PORT_H__
#define __OMX_JPEGENC_PORT_H__

#include "omx_base_image_port.h"
#include "omx_base_video_port.h"

OMX_ERRORTYPE jpegenc_align_port_AllocateBuffer( omx_base_PortType *openmaxStandPort, OMX_BUFFERHEADERTYPE** pBuffer, OMX_U32 nPortIndex, OMX_PTR pAppPrivate, OMX_U32 nSizeBytes);
OMX_ERRORTYPE jpegenc_align_port_AllocateTunnelBuffer( omx_base_PortType *openmaxStandPort, OMX_U32 nPortIndex);
OMX_ERRORTYPE jpegenc_image_port_Constructor(OMX_COMPONENTTYPE *openmaxStandComp, omx_base_PortType **openmaxStandPort, OMX_U32 nPortIndex, OMX_BOOL isInput);
OMX_ERRORTYPE jpegenc_align_image_port_Constructor(OMX_COMPONENTTYPE *openmaxStandComp, omx_base_PortType **openmaxStandPort, OMX_U32 nPortIndex, OMX_BOOL isInput);
OMX_ERRORTYPE jpegenc_image_port_Destructor(omx_base_PortType *openmaxStandPort);
OMX_ERRORTYPE jpegenc_video_port_Constructor(OMX_COMPONENTTYPE *openmaxStandComp, omx_base_PortType **openmaxStandPort, OMX_U32 nPortIndex, OMX_BOOL isInput);
OMX_ERRORTYPE jpegenc_video_port_Destructor(omx_base_PortType *openmaxStandPort);

#endif
