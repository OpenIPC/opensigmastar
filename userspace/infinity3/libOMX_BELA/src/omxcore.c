/**
  src/omxcore.c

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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <dlfcn.h>
#include <pthread.h>
#include <sys/ioctl.h>
#include <sys/mman.h>

#include "mdrv_msys_io.h"
#include "mdrv_msys_io_st.h"
#include "omxcore.h"
#include "omx_base_component.h"
#include "omx_reference_resource_manager.h"
#include "st_static_component_loader.h"
#include "content_pipe_inet.h"
#include "content_pipe_file.h"

CPresult file_pipe_Constructor(CP_PIPETYPE **ppPipe, CPstring szURI);
CPresult inet_pipe_Constructor(CP_PIPETYPE **ppPipe, CPstring szURI);

extern const char* OMX_BELA_version;

#define OMX_LIB_COUNT 12
#define BELA_PROC_COMP ((OMX_COMPONENTTYPE*)0x7f7f7f7f)

struct list_head {
  struct list_head *next, *prev;
};

#define LIST_POISON1 ((void*)0x00100100)
#define LIST_POISON2 ((void*)0x00200200)

#define list_entry(ptr, type, member) \
  ((type*)((char*)(ptr) - (unsigned long)(&((type*)0)->member)))
#define list_for_each_safe(pos, n, head) \
  for (pos = (head)->next, n = pos->next; pos != (head); pos = n, n = pos->next)

static inline void __list_del(struct list_head* prev, struct list_head* next)
{
  next->prev = prev;
  prev->next = next;
}

static inline void list_del(struct list_head* entry)
{
  __list_del(entry->prev, entry->next);
  entry->next = LIST_POISON1;
  entry->prev = LIST_POISON2;
}

static inline void INIT_LIST_HEAD(struct list_head* list)
{
  list->next = list;
  list->prev = list;
}

static inline void __list_add(struct list_head* new, struct list_head* prev, struct list_head* next)
{
  next->prev = new;
  new->next = next;
  new->prev = prev;
  prev->next = new;
}

static inline void list_add_tail(struct list_head* new, struct list_head* head)
{
  __list_add(new, head->prev, head);
}

typedef struct memory_list_t {
  struct list_head list;
  void* ptr;
  void* memifo_ptr;
  char* func;
  OMX_S32 line;
} memory_list_t;

typedef enum E_ComponentId {
  eAENC = 0,
  eADEC,
  eASRC,
  eASINK,
  eAEC,
  eASPL,
  eVMFE,
  eVVHE,
  eVSPL,
  eVSRC,
  eIJPE,
  eVJPE,
  eInvalidCmpId
} eOMXCompId;

/** The static field initialized is equal to 0 if the core is not initialized.
 * It is equal to 1 whether the OMX_Init has been called
 */
static int initialized;

/** Libraries of the components, closed again by OMX_Deinit */
extern void* handleLibList[];
static OMX_U32 numLib = 0;

static stLoaderComponentType* templateList[OMX_LIB_COUNT];

static int msysfd = 0;
static int memfd = 0;
static memory_list_t mem_list;
static pthread_mutex_t MemLock = PTHREAD_MUTEX_INITIALIZER;

static void* atLibHandle = NULL;
static int (*dlsym_property_get)(const char*, char*, const char*) = NULL;
static int (*dlsym_property_set)(const char*, const char*) = NULL;

unsigned long OmxDbgLogLevel = 0;
unsigned long ModuleDbgLogLevel = 0;

/** Which of the eight sub-encoders are taken, shared by the video encoders */
int gSubEncoderInstancePool[SubEncoderCount];
pthread_mutex_t gSubStreamLock = PTHREAD_MUTEX_INITIALIZER;

mmap_data_bela* pProcData;

OMX_ERRORTYPE OMX_InitDbgLogLevel(void);

OMX_ERRORTYPE OpenOmxLib(OMX_BOOL bOMXLibPathChange, OMX_STRING OMXLibFolder, OMX_STRING OMXLibName, OMX_PTR* OMXLibHandle)
{
  char OMXLibPath[128];

  if (bOMXLibPathChange == OMX_TRUE)
    sprintf(OMXLibPath, "%s/%s", OMXLibFolder, OMXLibName);
  else
    sprintf(OMXLibPath, "/lib/%s", OMXLibName);

  *OMXLibHandle = dlopen(OMXLibPath, RTLD_NOW);
  if (*OMXLibHandle == NULL) {
    sprintf(OMXLibPath, "/lib/%s", OMXLibName);
    *OMXLibHandle = dlopen(OMXLibPath, RTLD_NOW);
    if (*OMXLibHandle == NULL) {
      DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "Cannot open %s, error = %s\n", OMXLibPath, dlerror());
      return OMX_ErrorInsufficientResources;
    }
  }
  DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "Setup HandleLibList[%ld] = %s successful.\n", numLib, OMXLibName);
  handleLibList[numLib] = *OMXLibHandle;
  numLib++;
  return OMX_ErrorNone;
}

OMX_ERRORTYPE SetupTemplateList(OMX_PTR OMXLibHandle, eOMXCompId OMXCompId, char* ConstructorFuncName, char* CompName, OMX_U32 NumOfRoles)
{
  OMX_ERRORTYPE (*ConstructorFuncPtr)(OMX_COMPONENTTYPE*, OMX_STRING);
  OMX_U32 index;

  if (OMXLibHandle == NULL)
    return OMX_ErrorInsufficientResources;

  ConstructorFuncPtr = dlsym(OMXLibHandle, ConstructorFuncName);
  if (ConstructorFuncPtr == NULL) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "Cannot found %s, error = %s\n", ConstructorFuncName, dlerror());
    return OMX_ErrorInsufficientResources;
  }

  strcpy(templateList[OMXCompId]->name, CompName);
  templateList[OMXCompId]->constructor = ConstructorFuncPtr;
  templateList[OMXCompId]->name_specific_length = NumOfRoles;
  templateList[OMXCompId]->name_specific = _OMX_Calloc(NumOfRoles, sizeof(char*));
  templateList[OMXCompId]->role_specific = _OMX_Calloc(NumOfRoles, sizeof(char*));
  for (index = 0; index < NumOfRoles; index++) {
    templateList[OMXCompId]->name_specific[index] = _OMX_Calloc(1, OMX_MAX_STRINGNAME_SIZE);
    templateList[OMXCompId]->role_specific[index] = _OMX_Calloc(1, OMX_MAX_STRINGNAME_SIZE);
    if (templateList[OMXCompId]->name_specific[index] == NULL ||
        templateList[OMXCompId]->role_specific[index] == NULL)
      return OMX_ErrorInsufficientResources;
  }
  DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "Setup TemplateList[%d] successful.\n", OMXCompId);
  return OMX_ErrorNone;
}

OMX_ERRORTYPE Init_OMXlib_Loader(void)
{
  OMX_BOOL bOMXLibPathChange = OMX_FALSE;
  OMX_PTR OMXLibHandle = NULL;
  OMX_STRING OMXLibPath = NULL;
  int i;

  DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "%s\n", OMX_BELA_version);

  OMXLibPath = getenv("OMX_LIB_PATH");
  if (OMXLibPath != NULL)
    bOMXLibPathChange = OMX_TRUE;

  for (i = 0; i < OMX_LIB_COUNT; i++) {
    templateList[i] = _OMX_Calloc(1, sizeof(stLoaderComponentType));
    templateList[i]->componentVersion.s.nVersionMajor = 1;
    templateList[i]->componentVersion.s.nVersionMinor = 1;
    templateList[i]->componentVersion.s.nRevision = 1;
    templateList[i]->componentVersion.s.nStep = 1;
    templateList[i]->name = _OMX_Calloc(1, OMX_MAX_STRINGNAME_SIZE);
    if (templateList[i]->name == NULL)
      return OMX_ErrorInsufficientResources;
  }

  if (OpenOmxLib(bOMXLibPathChange, OMXLibPath, "libOMX_ACODEC.so", &OMXLibHandle) == OMX_ErrorNone) {
    if (SetupTemplateList(OMXLibHandle, eAENC, "omx_audioenc_component_Constructor", "OMX.mstar.audio_encoder", 6) == OMX_ErrorNone) {
      strcpy(templateList[eAENC]->name_specific[0], "OMX.mstar.audio_encoder.adpcm");
      strcpy(templateList[eAENC]->name_specific[1], "OMX.mstar.audio_encoder.g726");
      strcpy(templateList[eAENC]->name_specific[2], "OMX.mstar.audio_encoder.g711");
      strcpy(templateList[eAENC]->name_specific[3], "OMX.mstar.audio_encoder.aac");
      strcpy(templateList[eAENC]->name_specific[4], "OMX.mstar.audio_encoder.amr");
      strcpy(templateList[eAENC]->name_specific[5], "OMX.mstar.audio_encoder.opus");
      strcpy(templateList[eAENC]->role_specific[0], "audio_encoder.adpcm");
      strcpy(templateList[eAENC]->role_specific[1], "audio_encoder.g726");
      strcpy(templateList[eAENC]->role_specific[2], "audio_encoder.g711");
      strcpy(templateList[eAENC]->role_specific[3], "audio_encoder.aac");
      strcpy(templateList[eAENC]->role_specific[4], "audio_encoder.amr");
      strcpy(templateList[eAENC]->role_specific[5], "audio_encoder.opus");
      DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "audio encoder component is loaded.\n");
    }
    if (SetupTemplateList(OMXLibHandle, eADEC, "omx_audiodec_component_Constructor", "OMX.mstar.audio_decoder", 5) == OMX_ErrorNone) {
      strcpy(templateList[eADEC]->name_specific[0], "OMX.mstar.audio_decoder.adpcm");
      strcpy(templateList[eADEC]->name_specific[1], "OMX.mstar.audio_decoder.g726");
      strcpy(templateList[eADEC]->name_specific[2], "OMX.mstar.audio_decoder.g711");
      strcpy(templateList[eADEC]->name_specific[3], "OMX.mstar.audio_decoder.amr");
      strcpy(templateList[eADEC]->name_specific[4], "OMX.mstar.audio_decoder.opus");
      strcpy(templateList[eADEC]->role_specific[0], "audio_decoder.adpcm");
      strcpy(templateList[eADEC]->role_specific[1], "audio_decoder.g726");
      strcpy(templateList[eADEC]->role_specific[2], "audio_decoder.g711");
      strcpy(templateList[eADEC]->role_specific[3], "audio_decoder.amr");
      strcpy(templateList[eADEC]->role_specific[4], "audio_decoder.opus");
      DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "audio decoder component is loaded.\n");
    }
  }
  if (OpenOmxLib(bOMXLibPathChange, OMXLibPath, "libOMX_ALSA.so", &OMXLibHandle) == OMX_ErrorNone) {
    if (SetupTemplateList(OMXLibHandle, eASRC, "omx_alsasrc_component_Constructor", "OMX.mstar.alsa.alsasrc", 1) == OMX_ErrorNone) {
      strcpy(templateList[eASRC]->name_specific[0], "OMX.mstar.alsa.alsasrc");
      strcpy(templateList[eASRC]->role_specific[0], "alsa.alsasrc");
      DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "audio source component is loaded.\n");
    }
    if (SetupTemplateList(OMXLibHandle, eASINK, "omx_alsasink_component_Constructor", "OMX.mstar.alsa.alsasink", 1) == OMX_ErrorNone) {
      strcpy(templateList[eASINK]->name_specific[0], "OMX.mstar.alsa.alsasink");
      strcpy(templateList[eASINK]->role_specific[0], "alsa.alsasink");
      DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "audio sink component is loaded.\n");
    }
  }
  if (OpenOmxLib(bOMXLibPathChange, OMXLibPath, "libOMX_AVQE_A.so", &OMXLibHandle) == OMX_ErrorNone) {
    if (SetupTemplateList(OMXLibHandle, eAEC, "omx_avqe_component_Constructor", "OMX.mstar.audio.vqe", 1) == OMX_ErrorNone) {
      strcpy(templateList[eAEC]->name_specific[0], "OMX.mstar.audio.vqe");
      strcpy(templateList[eAEC]->role_specific[0], "audio.vqe");
      DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "audio echo cancellation component is loaded.\n");
    }
  }
  if (OpenOmxLib(bOMXLibPathChange, OMXLibPath, "libOMX_ASPL.so", &OMXLibHandle) == OMX_ErrorNone) {
    if (SetupTemplateList(OMXLibHandle, eASPL, "omx_audiospl_component_Constructor", "OMX.mstar.audio.splitter", 1) == OMX_ErrorNone) {
      strcpy(templateList[eASPL]->name_specific[0], "OMX.mstar.audio.splitter");
      strcpy(templateList[eASPL]->role_specific[0], "audio.splitter");
      DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "audio splitter component is loaded.\n");
    }
  }
  if (OpenOmxLib(bOMXLibPathChange, OMXLibPath, "libOMX_VMFE.so", &OMXLibHandle) == OMX_ErrorNone) {
    if (SetupTemplateList(OMXLibHandle, eVMFE, "OMXMFE_Component_Constructor", "OMX.mstar.mfe", 1) == OMX_ErrorNone) {
      strcpy(templateList[eVMFE]->name_specific[0], "OMX.mstar.mfe.h264");
      strcpy(templateList[eVMFE]->role_specific[0], "mfe.h264");
      DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "MFE video encoder component is loaded.\n");
    }
  }
  if (OpenOmxLib(bOMXLibPathChange, OMXLibPath, "libOMX_VVHE.so", &OMXLibHandle) == OMX_ErrorNone) {
    if (SetupTemplateList(OMXLibHandle, eVVHE, "omx_vhe_component_Constructor", "OMX.mstar.vhe", 1) == OMX_ErrorNone) {
      strcpy(templateList[eVVHE]->name_specific[0], "OMX.mstar.vhe.h265");
      strcpy(templateList[eVVHE]->role_specific[0], "vhe.h265");
      DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "VHE video  encoder component is loaded.\n");
    }
  }
  if (OpenOmxLib(bOMXLibPathChange, OMXLibPath, "libOMX_VSPL.so", &OMXLibHandle) == OMX_ErrorNone) {
    if (SetupTemplateList(OMXLibHandle, eVSPL, "omx_videosplitter_component_Constructor", "OMX.mstar.video.splitter", 3) == OMX_ErrorNone) {
      strcpy(templateList[eVSPL]->name_specific[0], "OMX.mstar.video.splitter.video");
      strcpy(templateList[eVSPL]->name_specific[1], "OMX.mstar.video.splitter.image");
      strcpy(templateList[eVSPL]->name_specific[2], "OMX.mstar.video.splitter.image_shrink");
      strcpy(templateList[eVSPL]->role_specific[0], "video.splitter.video");
      strcpy(templateList[eVSPL]->role_specific[1], "video.splitter.image");
      strcpy(templateList[eVSPL]->role_specific[2], "video.splitter.image");
      DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "video splitter component is loaded.\n");
    }
  }
  if (OpenOmxLib(bOMXLibPathChange, OMXLibPath, "libOMX_VSRC.so", &OMXLibHandle) == OMX_ErrorNone) {
    if (SetupTemplateList(OMXLibHandle, eVSRC, "omx_videosrc_component_Constructor", "OMX.mstar.video_src", 8) == OMX_ErrorNone) {
      strcpy(templateList[eVSRC]->name_specific[0], "OMX.mstar.video_src");
      strcpy(templateList[eVSRC]->role_specific[0], "video_src");
      strcpy(templateList[eVSRC]->name_specific[1], "OMX.mstar.video_src.camera");
      strcpy(templateList[eVSRC]->role_specific[1], "video_src");
      strcpy(templateList[eVSRC]->name_specific[2], "OMX.mstar.video_src.vjpg");
      strcpy(templateList[eVSRC]->role_specific[2], "video_src");
      strcpy(templateList[eVSRC]->name_specific[3], "OMX.mstar.video_src.camera.vjpg");
      strcpy(templateList[eVSRC]->role_specific[3], "video_src");
      strcpy(templateList[eVSRC]->name_specific[4], "OMX.mstar.video_src.ivga");
      strcpy(templateList[eVSRC]->role_specific[4], "video_src");
      strcpy(templateList[eVSRC]->name_specific[5], "OMX.mstar.video_src.camera.ivga");
      strcpy(templateList[eVSRC]->role_specific[5], "video_src");
      strcpy(templateList[eVSRC]->name_specific[6], "OMX.mstar.video_src.camera.vcrop");
      strcpy(templateList[eVSRC]->role_specific[6], "video_src");
      strcpy(templateList[eVSRC]->name_specific[7], "OMX.mstar.video_src.camera.shrink");
      strcpy(templateList[eVSRC]->role_specific[7], "video_src");
      DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "video source component is loaded.\n");
    }
  }
  if (OpenOmxLib(bOMXLibPathChange, OMXLibPath, "libOMX_IJPE.so", &OMXLibHandle) == OMX_ErrorNone) {
    if (SetupTemplateList(OMXLibHandle, eIJPE, "omx_jpegenc_component_image_Constructor", "OMX.mstar.image_encoder.jpeg", 1) == OMX_ErrorNone) {
      strcpy(templateList[eIJPE]->name_specific[0], "OMX.mstar.image_encoder.jpeg");
      strcpy(templateList[eIJPE]->role_specific[0], "JPE");
      DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "JPEG image encoder component is loaded.\n");
    }
    if (SetupTemplateList(OMXLibHandle, eVJPE, "omx_jpegenc_component_video_Constructor", "OMX.mstar.video_encoder.mjpeg", 1) == OMX_ErrorNone) {
      strcpy(templateList[eVJPE]->name_specific[0], "OMX.mstar.video_encoder.mjpeg");
      strcpy(templateList[eVJPE]->role_specific[0], "MJE");
      DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "Jpeg video encoder component is loaded.\n");
    }
  }
  return OMX_ErrorNone;
}

OMX_ERRORTYPE _OMX_DirectMem_Init(void)
{
  msysfd = open("/dev/msys", O_RDWR | O_SYNC);
  if (msysfd < 0) {
    msysfd = 0;
    memfd = 0;
    return OMX_ErrorNone;
  }
  memfd = open("/dev/mem", O_RDWR | O_SYNC);
  if (memfd < 0) {
    close(msysfd);
    msysfd = 0;
    memfd = 0;
    return OMX_ErrorInsufficientResources;
  }
  return OMX_ErrorNone;
}

void _OMX_DirectMem_Deinit(void)
{
  if (msysfd > 0) {
    close(msysfd);
    msysfd = 0;
  }
  if (memfd > 0) {
    close(memfd);
    memfd = 0;
  }
}

OMX_ERRORTYPE _OMX_Alloc_DMEM(const char* name, OMX_U32 size, void** ppUserPtr, void** ppPhys, const char* func, const OMX_S32 line)
{
  MSYS_DMEM_INFO* vpMsysMem = malloc(sizeof(MSYS_DMEM_INFO));
  OMX_U8* MmapPtr;
  memory_list_t* new_entry;

  vpMsysMem->VerChk_Version = 0x4d530100;
  vpMsysMem->VerChk_Size = sizeof(MSYS_DMEM_INFO);
  vpMsysMem->length = size;
  strcpy(vpMsysMem->name, name);
  vpMsysMem->phys = 0;

  ioctl(msysfd, IOCTL_MSYS_FIND_DMEM_BY_NAME, vpMsysMem);
  if (vpMsysMem->phys != 0) {
    memory_list_t* tmp;
    MSYS_DMEM_INFO* gpMsysMem;
    struct list_head *pos, *q;
    OMX_BOOL bSameDmemName = OMX_FALSE;

    pthread_mutex_lock(&MemLock);
    list_for_each_safe(pos, q, &mem_list.list) {
      tmp = list_entry(pos, memory_list_t, list);
      gpMsysMem = tmp->memifo_ptr;
      if (strncmp(gpMsysMem->name, vpMsysMem->name, 16) == 0) {
        bSameDmemName = OMX_TRUE;
        break;
      }
    }
    pthread_mutex_unlock(&MemLock);
    if (bSameDmemName) {
      DEBUG(ALL_MESS_SHOW, "Request Direct Memory Name [%s]already Exist!!\n", name);
      free(vpMsysMem);
      return OMX_ErrorInsufficientResources;
    }
    DEBUG(ALL_MESS_SHOW, "Reuse Direct Memory Name [%s] to alloc Dmem\n", name);
  }

  vpMsysMem->length = size;
  strcpy(vpMsysMem->name, name);
  vpMsysMem->phys = 0;
  if (ioctl(msysfd, IOCTL_MSYS_REQUEST_DMEM, vpMsysMem)) {
    vpMsysMem->length = 0;
    DEBUG(ALL_MESS_SHOW, "[%s][%d]Request Direct Memory Failed!!\n", name, (int)size);
    free(vpMsysMem);
    return OMX_ErrorInsufficientResources;
  }

  if (vpMsysMem->length < size) {
    ioctl(msysfd, IOCTL_MSYS_RELEASE_DMEM, vpMsysMem);
    DEBUG(ALL_MESS_SHOW, "[%s]Request Direct Memory Failed!! because dmem size <%d>smaller than <%d>\n",
      name, vpMsysMem->length, (int)size);
    free(vpMsysMem);
    return OMX_ErrorInsufficientResources;
  }

  *ppPhys = (void*)(unsigned long)vpMsysMem->phys;
  MmapPtr = mmap(0, vpMsysMem->length, PROT_READ | PROT_WRITE, MAP_SHARED, memfd, vpMsysMem->phys);
  if (MmapPtr == (OMX_U8*)-1) {
    ioctl(msysfd, IOCTL_MSYS_RELEASE_DMEM, vpMsysMem);
    DEBUG(ALL_MESS_SHOW, " OMX_Alloc_DMEM failed!! physAddr<0x%x> size<0x%x> errno<%d, %s> \r\n",
      (unsigned int)vpMsysMem->phys, vpMsysMem->length, errno, strerror(errno));
    free(vpMsysMem);
    return OMX_ErrorInsufficientResources;
  }
  *ppUserPtr = MmapPtr;
  DEBUG(ALL_MESS_SHOW, "OMX_Alloc_DMEM<%s> physAddr<0x%x> size<%d>  \r\n",
    name, (unsigned int)vpMsysMem->phys, vpMsysMem->length);

  pthread_mutex_lock(&MemLock);
  new_entry = malloc(sizeof(memory_list_t));
  new_entry->ptr = MmapPtr;
  new_entry->memifo_ptr = vpMsysMem;
  new_entry->func = strdup(func);
  new_entry->line = line;
  list_add_tail(&new_entry->list, &mem_list.list);
  pthread_mutex_unlock(&MemLock);
  return OMX_ErrorNone;
}

OMX_ERRORTYPE OMX_Release_DMEM(OMX_U8* UserPtr, OMX_U32 size)
{
  int err;
  MSYS_DMEM_INFO* pMsysMem = NULL;
  struct list_head *pos, *q;
  memory_list_t* tmp;

  pthread_mutex_lock(&MemLock);
  list_for_each_safe(pos, q, &mem_list.list) {
    tmp = list_entry(pos, memory_list_t, list);
    if (tmp->ptr == UserPtr) {
      pMsysMem = tmp->memifo_ptr;
      break;
    }
  }
  pthread_mutex_unlock(&MemLock);

  if (pMsysMem == NULL) {
    DEBUG(ALL_MESS_SHOW, "OMX_Release_DMEM find Msys_DMEM_Info node failed!! <%p>  \r\n", UserPtr);
    return OMX_ErrorResourcesLost;
  }

  if (pMsysMem->length == size) {
    err = munmap(UserPtr, size);
    if (err)
      DEBUG(ALL_MESS_SHOW, "_OMX_Release_DMEM munmap failed!! <%p> size<%d> err<%d> errno<%d, %s> \r\n",
        UserPtr, (int)size, err, errno, strerror(errno));
  } else {
    err = munmap(UserPtr, pMsysMem->length);
    if (err)
      DEBUG(ALL_MESS_SHOW, "_OMX_Release_DMEM munmap failed!! <%p> size<%d> err<%d> errno<%d, %s> \r\n",
        UserPtr, pMsysMem->length, err, errno, strerror(errno));
  }
  if (ioctl(msysfd, IOCTL_MSYS_RELEASE_DMEM, pMsysMem))
    DEBUG(ALL_MESS_SHOW, "_OMX_Release_DMEM : IOCTL_MSYS_RELEASE_DMEM error physAddr<0x%x>\n",
      (unsigned int)pMsysMem->phys);
  free(pMsysMem);

  pthread_mutex_lock(&MemLock);
  list_for_each_safe(pos, q, &mem_list.list) {
    tmp = list_entry(pos, memory_list_t, list);
    if (tmp->ptr == UserPtr) {
      if (tmp->func)
        free(tmp->func);
      list_del(pos);
      free(tmp);
    }
  }
  pthread_mutex_unlock(&MemLock);
  return OMX_ErrorNone;
}

void _OMX_MemCheck_Init(void)
{
  DEBUG(ALL_MESS_SHOW, "enable memory leak check!\n");
  memset(&mem_list, 0, sizeof(mem_list));
  INIT_LIST_HEAD(&mem_list.list);
}

void _OMX_MemCheck_Deinit(void)
{
  struct list_head *pos, *q;
  memory_list_t* tmp;

  list_for_each_safe(pos, q, &mem_list.list) {
    tmp = list_entry(pos, memory_list_t, list);
    if (tmp->ptr)
      DEBUG(ALL_MESS_SHOW, "memory leak %p %s %d\n", tmp->ptr, tmp->func, (int)tmp->line);
  }
}

void* _OMX_Malloc_Debug(OMX_U32 size, const char* func, const OMX_S32 line)
{
  void* ret = malloc(size);
  memory_list_t* new_entry;

  if (ret == NULL) {
    DEBUG(ALL_MESS_SHOW, "[%s %d] malloc(%u) fail\n", func, (int)line, (unsigned int)size);
    return NULL;
  }
  memset(ret, 0, size);
  pthread_mutex_lock(&MemLock);
  new_entry = malloc(sizeof(memory_list_t));
  new_entry->ptr = ret;
  new_entry->memifo_ptr = NULL;
  new_entry->func = strdup(func);
  new_entry->line = line;
  list_add_tail(&new_entry->list, &mem_list.list);
  pthread_mutex_unlock(&MemLock);
  return ret;
}

void* _OMX_Calloc_Debug(const OMX_U32 num, OMX_U32 size, const char* func, const OMX_S32 line)
{
  void* ret = calloc(num, size);
  memory_list_t* new_entry;

  if (ret == NULL) {
    DEBUG(ALL_MESS_SHOW, "[%s %d] malloc(%u) fail\n", func, (int)line, (unsigned int)size);
    return NULL;
  }
  pthread_mutex_lock(&MemLock);
  new_entry = malloc(sizeof(memory_list_t));
  new_entry->ptr = ret;
  new_entry->memifo_ptr = NULL;
  new_entry->func = strdup(func);
  new_entry->line = line;
  list_add_tail(&new_entry->list, &mem_list.list);
  pthread_mutex_unlock(&MemLock);
  return ret;
}

void* _OMX_Realloc_Debug(void* pData, OMX_U32 newsize, const char* func, const OMX_S32 line)
{
  void* ret = realloc(pData, newsize);
  struct list_head *pos, *q;
  memory_list_t* tmp;
  memory_list_t* new_entry;

  if (ret == NULL) {
    DEBUG(ALL_MESS_SHOW, "[%s %d] realloc(%u) fail\n", func, (int)line, (unsigned int)newsize);
    return NULL;
  }
  pthread_mutex_lock(&MemLock);
  list_for_each_safe(pos, q, &mem_list.list) {
    tmp = list_entry(pos, memory_list_t, list);
    if (tmp->ptr == pData) {
      if (tmp->func)
        free(tmp->func);
      list_del(pos);
      free(tmp);
    }
  }
  new_entry = malloc(sizeof(memory_list_t));
  new_entry->ptr = ret;
  new_entry->memifo_ptr = NULL;
  new_entry->func = strdup(func);
  new_entry->line = line;
  list_add_tail(&new_entry->list, &mem_list.list);
  pthread_mutex_unlock(&MemLock);
  return ret;
}

void _OMX_Free_Debug(void* pData)
{
  struct list_head *pos, *q;
  memory_list_t* tmp;

  if (pData) {
    pthread_mutex_lock(&MemLock);
    list_for_each_safe(pos, q, &mem_list.list) {
      tmp = list_entry(pos, memory_list_t, list);
      if (tmp->ptr == pData) {
        if (tmp->func)
          free(tmp->func);
        list_del(pos);
        free(tmp);
      }
    }
    pthread_mutex_unlock(&MemLock);
    free(pData);
  }
}

int _OMX_PropertyGet(const char* key, char* value, const char* default_value)
{
  if (dlsym_property_get == NULL) {
    if (atLibHandle == NULL) {
      atLibHandle = dlopen("libat.so", RTLD_NOW);
      if (atLibHandle == NULL) {
        DEBUG(BELA_MESSAGES | DEB_LEV_ERR, " %s: load libat.so error \n", __FUNCTION__);
        return 0;
      }
    }
    dlsym_property_get = dlsym(atLibHandle, "property_get");
    if (dlsym_property_get == NULL) {
      DEBUG(BELA_MESSAGES | DEB_LEV_ERR, " %s: dlsym property_get failed, %s\n", __FUNCTION__, dlerror());
      return 0;
    }
  }
  return dlsym_property_get(key, value, default_value);
}

int _OMX_PropertySet(const char* key, const char* value)
{
  if (dlsym_property_set == NULL) {
    if (atLibHandle == NULL) {
      atLibHandle = dlopen("libat.so", RTLD_NOW);
      if (atLibHandle == NULL) {
        DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, " %s: load libat.so error \n", __FUNCTION__);
        return 0;
      }
    }
    dlsym_property_set = dlsym(atLibHandle, "property_set");
    if (dlsym_property_set == NULL) {
      DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, " %s: dlsym property_set failed, %s\n", __FUNCTION__, dlerror());
      return 0;
    }
  }
  return dlsym_property_set(key, value);
}

#define PORT_ATTRIBUTES(port, info) \
  do { \
    OMX_Procfs_CreateAttribute(port, "SendBufferFps", offsetof(mmap_data_bela, info.SendBufferFps), MS_PROC_ATTR_STRING); \
    OMX_Procfs_CreateAttribute(port, "ReturnBufferFps", offsetof(mmap_data_bela, info.ReturnBufferFps), MS_PROC_ATTR_STRING); \
    OMX_Procfs_CreateAttribute(port, "BufferQueueSize", offsetof(mmap_data_bela, info.BufferQueueSize), MS_PROC_ATTR_ULONG); \
  } while (0)

OMX_ERRORTYPE OMX_Procfs_CreateSubDeviceAndAttribute(MS_PROC_DEV hDevice)
{
  int i, j;
  char name[32];
  MS_PROC_DEV VMFE_PORT[4][2];
  MS_PROC_DEV VVHE_PORT[4][2];
  MS_PROC_DEV VSRC_PORT[4];
  MS_PROC_DEV VSPL_PORT[2][4];
  MS_PROC_DEV ISPL_PORT[4];
  MS_PROC_DEV IJPE_PORT[2];
  MS_PROC_DEV VJPE_PORT[2];
  MS_PROC_DEV ASRC_PORT[1];
  MS_PROC_DEV ASINK_PORT[1];
  MS_PROC_DEV AVQE_PORT[2];
  MS_PROC_DEV ASPL_PORT[5];
  MS_PROC_DEV ADEC_PORT[4][2];
  MS_PROC_DEV AENC_PORT[4][2];

  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __FUNCTION__);
  for (i = 0; i < 4; i++) {
    for (j = 0; j < 2; j++) {
      sprintf(name, "VMFE_%d_PORT_%d", i, j);
      VMFE_PORT[i][j] = OMX_Procfs_CreateSubDevice(hDevice, name);
      PORT_ATTRIBUTES(VMFE_PORT[i][j], VMFE_PortInfo[i][j]);
    }
  }
  for (i = 0; i < 4; i++) {
    for (j = 0; j < 2; j++) {
      sprintf(name, "VVHE_%d_PORT_%d", i, j);
      VVHE_PORT[i][j] = OMX_Procfs_CreateSubDevice(hDevice, name);
      PORT_ATTRIBUTES(VVHE_PORT[i][j], VVHE_PortInfo[i][j]);
    }
  }
  for (i = 0; i < 4; i++) {
    sprintf(name, "VSRC_PORT_%d", i);
    VSRC_PORT[i] = OMX_Procfs_CreateSubDevice(hDevice, name);
    PORT_ATTRIBUTES(VSRC_PORT[i], VSRC_PortInfo[i]);
  }
  for (i = 0; i < 2; i++) {
    for (j = 0; j < 4; j++) {
      sprintf(name, "VSPL_%d_PORT_%d", i, j);
      VSPL_PORT[i][j] = OMX_Procfs_CreateSubDevice(hDevice, name);
      PORT_ATTRIBUTES(VSPL_PORT[i][j], VSPL_PortInfo[i][j]);
    }
  }
  for (i = 0; i < 4; i++) {
    sprintf(name, "ISPL_PORT_%d", i);
    ISPL_PORT[i] = OMX_Procfs_CreateSubDevice(hDevice, name);
    PORT_ATTRIBUTES(ISPL_PORT[i], ISPL_PortInfo[i]);
  }
  for (i = 0; i < 2; i++) {
    sprintf(name, "IJPE_PORT_%d", i);
    IJPE_PORT[i] = OMX_Procfs_CreateSubDevice(hDevice, name);
    PORT_ATTRIBUTES(IJPE_PORT[i], IJPE_PortInfo[i]);
  }
  for (i = 0; i < 2; i++) {
    sprintf(name, "VJPE_PORT_%d", i);
    VJPE_PORT[i] = OMX_Procfs_CreateSubDevice(hDevice, name);
    PORT_ATTRIBUTES(VJPE_PORT[i], VJPE_PortInfo[i]);
  }
  for (i = 0; i < 1; i++) {
    sprintf(name, "ASRC_PORT_%d", i);
    ASRC_PORT[i] = OMX_Procfs_CreateSubDevice(hDevice, name);
    PORT_ATTRIBUTES(ASRC_PORT[i], ASRC_PortInfo[i]);
  }
  for (i = 0; i < 1; i++) {
    sprintf(name, "ASINK_PORT_%d", i);
    ASINK_PORT[i] = OMX_Procfs_CreateSubDevice(hDevice, name);
    PORT_ATTRIBUTES(ASINK_PORT[i], ASINK_PortInfo[i]);
  }
  for (i = 0; i < 2; i++) {
    sprintf(name, "AVQE_PORT_%d", i);
    AVQE_PORT[i] = OMX_Procfs_CreateSubDevice(hDevice, name);
    PORT_ATTRIBUTES(AVQE_PORT[i], AVQE_PortInfo[i]);
  }
  for (i = 0; i < 5; i++) {
    sprintf(name, "ASPL_PORT_%d", i);
    ASPL_PORT[i] = OMX_Procfs_CreateSubDevice(hDevice, name);
    PORT_ATTRIBUTES(ASPL_PORT[i], ASPL_PortInfo[i]);
  }
  for (i = 0; i < 4; i++) {
    for (j = 0; j < 2; j++) {
      sprintf(name, "ADEC_%d_PORT_%d", i, j);
      ADEC_PORT[i][j] = OMX_Procfs_CreateSubDevice(hDevice, name);
      PORT_ATTRIBUTES(ADEC_PORT[i][j], ADEC_PortInfo[i][j]);
    }
  }
  for (i = 0; i < 4; i++) {
    for (j = 0; j < 2; j++) {
      sprintf(name, "AENC_%d_PORT_%d", i, j);
      AENC_PORT[i][j] = OMX_Procfs_CreateSubDevice(hDevice, name);
      PORT_ATTRIBUTES(AENC_PORT[i][j], AENC_PortInfo[i][j]);
    }
  }
  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s\n", __FUNCTION__);
  return OMX_ErrorNone;
}

OMX_ERRORTYPE DeInit_OMXlib_Loader(void)
{
  int err;
  int i, j;

  for (i = 0; i < OMX_LIB_COUNT; i++) {
    if (templateList[i]->name)
      _OMX_Free(templateList[i]->name);
    if (templateList[i]->name_requested)
      _OMX_Free(templateList[i]->name_requested);
    for (j = 0; j < templateList[i]->name_specific_length; j++) {
      if (templateList[i]->name_specific[j])
        _OMX_Free(templateList[i]->name_specific[j]);
      if (templateList[i]->role_specific[j])
        _OMX_Free(templateList[i]->role_specific[j]);
    }
    if (templateList[i]->name_specific)
      _OMX_Free(templateList[i]->name_specific);
    if (templateList[i]->role_specific)
      _OMX_Free(templateList[i]->role_specific);
    if (templateList[i])
      _OMX_Free(templateList[i]);
  }
  for (i = 0; i < numLib; i++) {
    err = dlclose(handleLibList[i]);
    if (err != 0)
      DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "In %s Error %d in dlclose of lib %i\n", __func__, err, i);
  }
  numLib = 0;
  return OMX_ErrorNone;
}

OMX_ERRORTYPE OMX_InitDbgLogLevel(void)
{
  int ret_prop;
  char strProp[32];
  char PropKey[32];
  unsigned int filter;

  _OMX_PropertyGet("mstar.omx.log.level", strProp, "9999");
  OmxDbgLogLevel = atoi(strProp);
  if (OmxDbgLogLevel == 9999) {
    sprintf(PropKey, "%d", 1);
    ret_prop = _OMX_PropertySet("mstar.omx.log.level", PropKey);
    if (ret_prop < 0) {
      DEBUG(ALL_MESS_SHOW, "_OMX_PropertySet Error <%d>\n", ret_prop);
      return OMX_ErrorNone;
    }
  }
  _OMX_PropertyGet("mstar.omx.log.level", strProp, "0");
  OmxDbgLogLevel = atoi(strProp);
  DEBUG(ALL_MESS_SHOW, "OMX log level:%ld\n", OmxDbgLogLevel);

  _OMX_PropertyGet("mstar.omx.log.filter.vsrc", strProp, "0");
  filter = atoi(strProp);
  if (filter)
    ModuleDbgLogLevel += VSRC_MESSAGES;

  _OMX_PropertyGet("mstar.omx.log.filter.vspl", strProp, "0");
  filter = atoi(strProp);
  if (filter)
    ModuleDbgLogLevel += VSPL_MESSAGES;

  _OMX_PropertyGet("mstar.omx.log.filter.vmfe", strProp, "0");
  filter = atoi(strProp);
  if (filter)
    ModuleDbgLogLevel += VMFE_MESSAGES;

  _OMX_PropertyGet("mstar.omx.log.filter.vvhe", strProp, "0");
  filter = atoi(strProp);
  if (filter)
    ModuleDbgLogLevel += VVHE_MESSAGES;

  _OMX_PropertyGet("mstar.omx.log.filter.ijpe", strProp, "0");
  filter = atoi(strProp);
  if (filter)
    ModuleDbgLogLevel += IJPE_MESSAGES;

  _OMX_PropertyGet("mstar.omx.log.filter.adec", strProp, "0");
  filter = atoi(strProp);
  if (filter)
    ModuleDbgLogLevel += ADEC_MESSAGES;

  _OMX_PropertyGet("mstar.omx.log.filter.aenc", strProp, "0");
  filter = atoi(strProp);
  if (filter)
    ModuleDbgLogLevel += AENC_MESSAGES;

  _OMX_PropertyGet("mstar.omx.log.filter.asin", strProp, "0");
  filter = atoi(strProp);
  if (filter)
    ModuleDbgLogLevel += ASIN_MESSAGES;

  _OMX_PropertyGet("mstar.omx.log.filter.avqe", strProp, "0");
  filter = atoi(strProp);
  if (filter)
    ModuleDbgLogLevel += AVQE_MESSAGES;

  _OMX_PropertyGet("mstar.omx.log.filter.aspl", strProp, "0");
  filter = atoi(strProp);
  if (filter)
    ModuleDbgLogLevel += ASPL_MESSAGES;

  _OMX_PropertyGet("mstar.omx.log.filter.asrc", strProp, "0");
  filter = atoi(strProp);
  if (filter)
    ModuleDbgLogLevel += ASRC_MESSAGES;

  _OMX_PropertyGet("mstar.omx.log.filter.bela", strProp, "0");
  filter = atoi(strProp);
  if (filter)
    ModuleDbgLogLevel += BELA_MESSAGES;
  DEBUG(ALL_MESS_SHOW, "OMX log modularfilter :%ld\n", ModuleDbgLogLevel);
  return OMX_ErrorNone;
}

/** @brief The OMX_Init standard function
 *
 * Reads the log settings, creates the core's procfs entries and opens the
 * libraries of the components.
 *
 * @return OMX_ErrorNone
 */
OSCL_EXPORT_REF OMX_ERRORTYPE OMX_Init(void)
{
  OMX_ERRORTYPE err;
  int i;

  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);
  if (initialized == 0) {
    initialized = 1;

    pthread_mutex_lock(&gSubStreamLock);
    for (i = 1; i < SubEncoderCount; i++)
      gSubEncoderInstancePool[i] = 0;
    pthread_mutex_unlock(&gSubStreamLock);

    OMX_InitDbgLogLevel();
    _OMX_MemCheck_Init();
    OMX_Procfs_SetOmxComp(BELA_PROC_COMP, "OMX.mstar.bela");
    pProcData = OMX_Procfs_Init(BELA_PROC_COMP, sizeof(mmap_data_bela), OMX_Procfs_CreateSubDeviceAndAttribute);

    err = Init_OMXlib_Loader();
    if (err != OMX_ErrorNone) {
      DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "OMX Init  fails. Exiting\n");
      return OMX_ErrorInsufficientResources;
    }
    RM_Init();
    _OMX_DirectMem_Init();
  }
  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s\n", __func__);
  return OMX_ErrorNone;
}

/** @brief The OMX_Deinit standard function
 *
 * Closes the libraries of the components and releases what OMX_Init took
 */
OSCL_EXPORT_REF OMX_ERRORTYPE OMX_Deinit(void)
{
  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);
  if (initialized == 1) {
    DeInit_OMXlib_Loader();
    OMX_Procfs_Deinit(BELA_PROC_COMP, pProcData);
    OMX_Procfs_ClearOmxComp(BELA_PROC_COMP);
    if (atLibHandle) {
      dlclose(atLibHandle);
      atLibHandle = NULL;
      dlsym_property_get = NULL;
      dlsym_property_set = NULL;
    }
  }
  initialized = 0;
  RM_Deinit();
  _OMX_MemCheck_Deinit();
  _OMX_DirectMem_Deinit();
  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s\n", __func__);
  return OMX_ErrorNone;
}

/** @brief the OMX_GetHandle standard function
 *
 * Searches the component by its general or one of its specific names and
 * constructs it.
 *
 * @return OMX_ErrorNone if a component has been found
 *         OMX_ErrorComponentNotFound if the requested component has not been found
 */
OSCL_EXPORT_REF OMX_ERRORTYPE OMX_GetHandle(OMX_HANDLETYPE* pHandle,
  OMX_STRING cComponentName,
  OMX_PTR pAppData,
  OMX_CALLBACKTYPE* pCallBacks)
{
  OMX_ERRORTYPE err = OMX_ErrorNone;
  int i;
  unsigned int j;
  int componentPosition = -1;
  OMX_COMPONENTTYPE* openmaxStandComp;

  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for %s\n", __func__, cComponentName);

  for (i = 0; i < OMX_LIB_COUNT; i++) {
    if (!strcmp(templateList[i]->name, cComponentName)) {
      componentPosition = i;
      break;
    }
    for (j = 0; j < templateList[i]->name_specific_length; j++) {
      if (!strcmp(templateList[i]->name_specific[j], cComponentName)) {
        componentPosition = i;
        break;
      }
    }
    if (componentPosition != -1)
      break;
  }
  if (componentPosition == -1) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "Component not found with current ST static component loader.\n");
    return OMX_ErrorComponentNotFound;
  }
  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "CompId<%d> for %s\n", componentPosition, cComponentName);
  DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "Found base requested template %s\n", cComponentName);

  if (templateList[componentPosition]->name_requested == NULL)
    templateList[componentPosition]->name_requested = strndup(cComponentName, OMX_MAX_STRINGNAME_SIZE);

  openmaxStandComp = _OMX_Calloc(1, sizeof(OMX_COMPONENTTYPE));
  if (!openmaxStandComp)
    return OMX_ErrorInsufficientResources;

  OMX_Procfs_SetOmxComp(openmaxStandComp, cComponentName);

  err = templateList[componentPosition]->constructor(openmaxStandComp, cComponentName);
  if (err != OMX_ErrorNone) {
    /* without private data the constructor has freed everything itself */
    if (err == OMX_ErrorInsufficientResources && openmaxStandComp->pComponentPrivate)
      return OMX_ErrorInsufficientResources;
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "Error during component construction <%x> for comp name <%s>\n", err, cComponentName);
    if (openmaxStandComp->pComponentPrivate)
      openmaxStandComp->ComponentDeInit(openmaxStandComp);
    OMX_Procfs_ClearOmxComp(openmaxStandComp);
    _OMX_Free(openmaxStandComp);
    return err;
  }

  *pHandle = openmaxStandComp;
  ((OMX_COMPONENTTYPE*)*pHandle)->SetCallbacks(*pHandle, pCallBacks, pAppData);
  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s\n", __func__);
  return OMX_ErrorNone;
}

/** @brief The OMX_FreeHandle standard function
 *
 * @param hComponent the component handle to be freed
 *
 * @return The error of the component's ComponentDeInit
 */
OSCL_EXPORT_REF OMX_ERRORTYPE OMX_FreeHandle(OMX_HANDLETYPE hComponent)
{
  OMX_ERRORTYPE err;

  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s for %p\n", __func__, hComponent);
  err = ((OMX_COMPONENTTYPE*)hComponent)->ComponentDeInit(hComponent);
  OMX_Procfs_ClearOmxComp(hComponent);
  _OMX_Free(hComponent);
  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s\n", __func__);
  return err;
}

/** Name number nIndex of the list that has, for each component, its general
 * name followed by its specific names
 */
OMX_ERRORTYPE OMX_GetComponentsName(
  OMX_STRING cComponentName,
  OMX_U32 nNameLength,
  OMX_U32 nIndex)
{
  int i;
  unsigned int j;
  unsigned int index = 0;
  int found = 0;

  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);
  for (i = 0; i < OMX_LIB_COUNT; i++) {
    if (!templateList[i])
      break;
    if (index == nIndex) {
      strncpy(cComponentName, templateList[i]->name, nNameLength);
      found = 1;
      break;
    }
    index++;
    for (j = 0; j < templateList[i]->name_specific_length; j++) {
      if (index == nIndex) {
        strncpy(cComponentName, templateList[i]->name_specific[j], nNameLength);
        found = 1;
        break;
      }
      index++;
    }
    if (found)
      break;
  }
  if (!found) {
    DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s with OMX_ErrorNoMore\n", __func__);
    return OMX_ErrorNoMore;
  }
  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s\n", __func__);
  return OMX_ErrorNone;
}

/** @brief the OMX_ComponentNameEnum standard function
 */
OSCL_EXPORT_REF OMX_ERRORTYPE OMX_ComponentNameEnum(
  OMX_STRING cComponentName,
  OMX_U32 nNameLength,
  OMX_U32 nIndex)
{
  OMX_ERRORTYPE err = OMX_ErrorNone;
  int index = 0;
  int offset = 0;

  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);
  while ((err = OMX_GetComponentsName(cComponentName, nNameLength, offset)) != OMX_ErrorNoMore) {
    if (index == nIndex)
      return err;
    offset++;
    index++;
  }
  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s\n", __func__);
  return OMX_ErrorNoMore;
}

/** @brief the OMX_SetupTunnel standard function
 *
 * The implementation of this function is described in the OpenMAX spec
 *
 * @param hOutput component handler that controls the output port of the tunnel
 * @param nPortOutput index of the output port of the tunnel
 * @param hInput component handler that controls the input port of the tunnel
 * @param nPortInput index of the input port of the tunnel
 *
 * @return OMX_ErrorBadParameter, OMX_ErrorPortsNotCompatible, tunnel rejected by a component
 * or OMX_ErrorNone if the tunnel has been established
 */
OSCL_EXPORT_REF OMX_ERRORTYPE OMX_SetupTunnel(
  OMX_HANDLETYPE hOutput,
  OMX_U32 nPortOutput,
  OMX_HANDLETYPE hInput,
  OMX_U32 nPortInput) {

  OMX_ERRORTYPE err;
  OMX_COMPONENTTYPE* component;
  OMX_TUNNELSETUPTYPE* tunnelSetup;

  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s the output port is:%p/%i, the input port is %p/%i\n",
		  __func__, hOutput, (int)nPortOutput, hInput, (int)nPortInput);
  tunnelSetup = malloc(sizeof(OMX_TUNNELSETUPTYPE));
  component = (OMX_COMPONENTTYPE*)hOutput;
  tunnelSetup->nTunnelFlags = 0;
  tunnelSetup->eSupplier = OMX_BufferSupplyUnspecified;

  if (hOutput == NULL && hInput == NULL)
        return OMX_ErrorBadParameter;
  if (hOutput){
    err = (component->ComponentTunnelRequest)(hOutput, nPortOutput, hInput, nPortInput, tunnelSetup);
    if (err != OMX_ErrorNone) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "Tunneling failed: output port rejects it - err = %x\n", err);
    free(tunnelSetup);
    tunnelSetup = NULL;
    return err;
    }
  }
  DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "First stage of tunneling acheived:\n");
  DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "       - supplier proposed = %i\n", tunnelSetup->eSupplier);
  DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "       - flags             = %i\n", (int)tunnelSetup->nTunnelFlags);

  component = (OMX_COMPONENTTYPE*)hInput;
  if (hInput) {
    err = (component->ComponentTunnelRequest)(hInput, nPortInput, hOutput, nPortOutput, tunnelSetup);
    if (err != OMX_ErrorNone) {
      DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "Tunneling failed: input port rejects it - err = %08x\n", err);
      // the second stage fails. the tunnel on poutput port has to be removed
      component = (OMX_COMPONENTTYPE*)hOutput;
      err = (component->ComponentTunnelRequest)(hOutput, nPortOutput, NULL, 0, tunnelSetup);
      if (err != OMX_ErrorNone) {
        // This error should never happen. It is critical, and not recoverable
        free(tunnelSetup);
        tunnelSetup = NULL;
        DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s with OMX_ErrorUndefined\n", __func__);
        return OMX_ErrorUndefined;
      }
      free(tunnelSetup);
      tunnelSetup = NULL;
      DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s with OMX_ErrorPortsNotCompatible\n", __func__);
      return OMX_ErrorPortsNotCompatible;
    }
  }
  DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "Second stage of tunneling acheived:\n");
  DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "       - supplier proposed = %i\n", (int)tunnelSetup->eSupplier);
  DEBUG(BELA_MESSAGES | DEB_LEV_PARAMS, "       - flags             = %i\n", (int)tunnelSetup->nTunnelFlags);
  free(tunnelSetup);
  tunnelSetup = NULL;
  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s\n", __func__);
  return OMX_ErrorNone;
}

/** @brief the OMX_GetRolesOfComponent standard function
 */
OSCL_EXPORT_REF OMX_ERRORTYPE OMX_GetRolesOfComponent(
  OMX_STRING CompName,
  OMX_U32* pNumRoles,
  OMX_U8** roles)
{
  unsigned int j;
  unsigned int index;
  unsigned int i = 0;
  unsigned int max_roles = *pNumRoles;
  int found = 0;

  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);
  for (index = 0; index < OMX_LIB_COUNT; index++) {
    if (!strcmp(templateList[index]->name, CompName)) {
      DEBUG(BELA_MESSAGES | DEB_LEV_SIMPLE_SEQ, "Found requested template %s IN GENERAL COMPONENT\n", CompName);
      *pNumRoles = templateList[index]->name_specific_length;
      if (roles == NULL)
        return OMX_ErrorNone;
      for (i = 0; i < templateList[index]->name_specific_length; i++) {
        if (i < max_roles)
          strcpy((char*)roles[i], templateList[index]->role_specific[i]);
      }
      found = 1;
      break;
    }
    for (j = 0; j < templateList[index]->name_specific_length; j++) {
      if (!strcmp(templateList[index]->name_specific[j], CompName)) {
        DEBUG(BELA_MESSAGES | DEB_LEV_SIMPLE_SEQ, "Found requested component %s IN SPECIFIC COMPONENT \n", CompName);
        *pNumRoles = 1;
        if (roles == NULL)
          return OMX_ErrorNone;
        if (max_roles > 0)
          strcpy((char*)roles[0], templateList[index]->role_specific[j]);
        found = 1;
      }
    }
  }
  if (!found) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "no component match in whole template list has been found\n");
    *pNumRoles = 0;
    return OMX_ErrorComponentNotFound;
  }
  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s\n", __func__);
  return OMX_ErrorNone;
}

/** @brief the OMX_GetComponentsOfRole standard function
 *
 * This function searches any component supporting the requested role
 *
 * @param role See spec
 * @param pNumComps See spec
 * @param compNames See spec
 *
 */
OSCL_EXPORT_REF OMX_ERRORTYPE OMX_GetComponentsOfRole(
  OMX_STRING role,
  OMX_U32* pNumComps,
  OMX_U8** compNames)
{
  int i = 0;
  unsigned int j;
  int num_comp = 0;
  int max_entries = *pNumComps;

  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);
  while (templateList[i]) {
    for (j = 0; j < templateList[i]->name_specific_length; j++) {
      if (!strcmp(templateList[i]->role_specific[j], role)) {
        if (compNames != NULL) {
          if (num_comp < max_entries)
            strcpy((char*)compNames[num_comp], templateList[i]->name);
        }
        num_comp++;
      }
    }
    i++;
  }
  *pNumComps = num_comp;
  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s\n", __func__);
  return OMX_ErrorNone;
}

OSCL_EXPORT_REF OMX_ERRORTYPE OMX_GetContentPipe(
    OMX_HANDLETYPE *hPipe,
    OMX_STRING szURI) {
	  OMX_ERRORTYPE err = OMX_ErrorContentPipeCreationFailed;
	  CPresult res;
	  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);

	  if(strncmp(szURI, "file", 4) == 0) {
	    res = file_pipe_Constructor((CP_PIPETYPE**) hPipe, szURI);
	    if(res == 0x00000000)
	      err = OMX_ErrorNone;
	  }

	  else if(strncmp(szURI, "inet", 4) == 0) {
	    res = inet_pipe_Constructor((CP_PIPETYPE**) hPipe, szURI);
	    if(res == 0x00000000)
	      err = OMX_ErrorNone;
	  }
	  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out of %s\n", __func__);
	  return err;
}
