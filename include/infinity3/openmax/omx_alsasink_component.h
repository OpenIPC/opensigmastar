/**
  src/omx_alsasink_component.h

  OpenMAX ALSA sink component. This component is an audio sink that uses ALSA library.

  Copyright (C) 2007-2009 STMicroelectronics
  Copyright (C) 2007-2009 Nokia Corporation and/or its subsidiary(-ies).

  Changed for SigmaStar infinity3: tinyalsa, mixer controls, procfs entries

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

#ifndef _OMX_ALSASINK_COMPONENT_H_
#define _OMX_ALSASINK_COMPONENT_H_

#include <pthread.h>
#include "tsemaphore.h"
#include "queue.h"
#include "omx_base_port.h"
#include "omx_base_sink.h"
#include "extension_struct.h"
#include "OMX_Types.h"
#include "OMX_Other.h"
#include "OMX_Core.h"
#include "OMX_Component.h"
#include "OMX_Audio.h"

struct ALSASINK_PROCFS_PORTPARAM
{
    OMX_U32 nBufferCountActual;
    OMX_U32 nBufferSize;
    OMX_U32 nChannels;
    OMX_U32 nSamplingRate;
};

typedef struct ALSASINK_PROCFS_PORTPARAM ALSASINK_PROCFS_PORTPARAM;

struct OMX_CONFIG_PROCFS_ALSASINK
{
    OMX_U32 bActive;
    OMX_U32 nPeriodSize;
    OMX_U32 nPeriodCount;
    OMX_U32 nStartThreshold;
    OMX_U32 nFrameCount;
    OMX_U32 nSwVolume;
    OMX_U32 nHwVolume;
    OMX_U32 bMute;
    ALSASINK_PROCFS_PORTPARAM sSubDevPorts;
};

typedef struct OMX_CONFIG_PROCFS_ALSASINK OMX_CONFIG_PROCFS_ALSASINK;

struct omx_alsasink_component_PrivateType
{
    omx_base_sink_PrivateType_FIELDS
    OMX_AUDIO_PARAM_PCMMODETYPE sPCMModeParam;
    char AudioPCMConfigured;
    OMX_S32 xScale;
    OMX_TIME_CLOCKSTATE eState;
    char mute[2];
    float gain[2];
    float masterGain;
    OMX_BOOL bMute;
    struct pcm *pcm;
    struct mixer *mixer;
    struct mixer_ctl *main_playback_volume;
    OMX_TICKS mediaTimeBase;
    OMX_CONFIG_PROCFS_ALSASINK *pProcfsDevData;
};

typedef struct omx_alsasink_component_PrivateType omx_alsasink_component_PrivateType;

#endif
