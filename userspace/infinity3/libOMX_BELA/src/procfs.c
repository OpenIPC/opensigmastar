#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/mman.h>

#include "mdrv_msys_io.h"
#include "mdrv_msys_io_st.h"
#include "omxcore.h"

typedef struct OmxProcfsDevice {
  OMX_STRING cComponentName;
  char* DeviceName;
  unsigned long DeviceSize;
  OMX_COMPONENTTYPE* hOmxComp;
} OmxProcfsDevice;

#define MAX_PROCFS_DEVICE 31

#define OPEN_MSYS(error) \
  for (i = 1; i <= 3; i++) { \
    fd = open("/dev/msys", O_RDWR); \
    if (fd > 0) \
      break; \
    DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "%s: %d time to open /dev/msys failed with errno = %d\n", __func__, i, errno); \
  } \
  if (fd <= 0) \
    return error

MS_PROC_DEV OMX_Procfs_RequestDevice(MS_PROC_DEV hParent, char* name, unsigned long size)
{
  int i;
  int fd = 0;
  MSYS_PROC_DEVICE stProcDev;

  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);
  if (name == NULL || strlen(name) == 0 || strlen(name) >= sizeof(stProcDev.name)) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "%s: name argument is invalid\n", __func__);
    return NULL;
  }
  DEBUG(BELA_MESSAGES | DEB_LEV_SIMPLE_SEQ, "%s: hParent = %p, name = %s, size = %ld\n", __func__, hParent, name, size);

  OPEN_MSYS(NULL);
  memset(stProcDev.name, 0, sizeof(stProcDev.name));
  strcpy(stProcDev.name, name);
  stProcDev.size = size;
  stProcDev.parentHandle = hParent;
  ioctl(fd, IOCTL_MSYS_REQUEST_PROC_DEVICE, &stProcDev);
  close(fd);
  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s\n", __func__);
  return stProcDev.handle;
}

MS_PROC_CLASS OMX_Procfs_CreateClass(char* ClassName)
{
  return OMX_Procfs_RequestDevice(NULL, ClassName, 0);
}

MS_PROC_DEV OMX_Procfs_CreateDevice(MS_PROC_CLASS hClass, char* DeviceName, unsigned long DeviceSize)
{
  return OMX_Procfs_RequestDevice(hClass, DeviceName, DeviceSize);
}

MS_PROC_DEV OMX_Procfs_CreateSubDevice(MS_PROC_DEV hDevice, char* SubDevicesName)
{
  return OMX_Procfs_RequestDevice(hDevice, SubDevicesName, 0);
}

int OMX_Procfs_ReleaseDevice(MS_PROC_DEV hParent, char* name, unsigned long size)
{
  int i;
  int fd = 0;
  MSYS_PROC_DEVICE stProcDev;

  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);
  if (name == NULL || strlen(name) == 0 || strlen(name) >= sizeof(stProcDev.name)) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "%s: name argument is invalid\n", __func__);
    return -1;
  }
  DEBUG(BELA_MESSAGES | DEB_LEV_SIMPLE_SEQ, "%s: hParent = %p, name = %s, size = %ld\n", __func__, hParent, name, size);

  OPEN_MSYS(-1);
  memset(stProcDev.name, 0, sizeof(stProcDev.name));
  strcpy(stProcDev.name, name);
  stProcDev.size = size;
  stProcDev.parentHandle = hParent;
  ioctl(fd, IOCTL_MSYS_RELEASE_PROC_DEVICE, &stProcDev);
  close(fd);
  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s\n", __func__);
  return 0;
}

int OMX_Procfs_RemoveClass(char* ClassName)
{
  return OMX_Procfs_ReleaseDevice(NULL, ClassName, 0);
}

int OMX_Procfs_RemoveDevice(MS_PROC_CLASS hClass, char* DeviceName, unsigned long DeviceSize)
{
  return OMX_Procfs_ReleaseDevice(hClass, DeviceName, DeviceSize);
}

int OMX_Procfs_RemoveSubDevice(MS_PROC_DEV hDevice, char* SubDevicesName)
{
  return OMX_Procfs_ReleaseDevice(hDevice, SubDevicesName, 0);
}

int OMX_Procfs_CreateAttribute(MS_PROC_DEV hDevice, char* AttrName, unsigned int AttrOffset, MS_PROC_ATTR_ENUM AttrType)
{
  int i;
  int fd = 0;
  MSYS_PROC_ATTRIBUTE stProcAttr;

  if (AttrName == NULL || strlen(AttrName) == 0 || strlen(AttrName) >= sizeof(stProcAttr.name)) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "%s: name argument is invalid\n", __func__);
    return -1;
  }
  DEBUG(BELA_MESSAGES | DEB_LEV_SIMPLE_SEQ, "%s: hDevice = %p, AttrName = %s, AttrOffset = %d, AttrType = %d\n",
    __func__, hDevice, AttrName, AttrOffset, AttrType);

  OPEN_MSYS(-1);
  memset(stProcAttr.name, 0, sizeof(stProcAttr.name));
  strcpy(stProcAttr.name, AttrName);
  stProcAttr.handle = hDevice;
  stProcAttr.offset = AttrOffset;
  stProcAttr.type = AttrType;
  ioctl(fd, IOCTL_MSYS_REQUEST_PROC_ATTRIBUTE, &stProcAttr);
  close(fd);
  return 0;
}

MS_PROC_DATA OMX_Procfs_MmapDevice(char* DeviceName, unsigned long DeviceSize)
{
  int fd;
  char path[256];
  MS_PROC_DATA hData;

  sprintf(path, "/proc/mstar/OMX/%s/.mmap", DeviceName);
  fd = open(path, O_RDWR);
  if (fd <= 0) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "%s: open %s failed with errno = %d\n", __func__, path, errno);
    return NULL;
  }
  DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "%s: open %s Success\n", __func__, path);

  hData = mmap(0, DeviceSize, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
  if (hData == MAP_FAILED) {
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "%s: mmap failed with errno = %d\n", __func__, errno);
    close(fd);
    return NULL;
  }
  memset(hData, 0, DeviceSize);
  close(fd);
  return hData;
}

int OMX_Procfs_MunmapDevice(MS_PROC_DATA hData, unsigned long DeviceSize)
{
  int ret;

  memset(hData, 0, DeviceSize);
  ret = munmap(hData, DeviceSize);
  if (ret != 0)
    DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "%s: munmap failed with errno = %d\n", __func__, errno);
  return ret;
}

static OmxProcfsDevice OMXProcfsDeviceList[MAX_PROCFS_DEVICE] = {
  {"OMX.mstar.bela", "BELA", 4096, NULL},
  {"OMX.mstar.image_encoder.jpeg", "IJPE0", 4096, NULL},
  {"OMX.mstar.image_encoder.jpeg", "IJPE1", 4096, NULL},
  {"OMX.mstar.image_encoder.jpeg", "IJPE2", 4096, NULL},
  {"OMX.mstar.video_encoder.mjpeg", "VJPE0", 4096, NULL},
  {"OMX.mstar.video_encoder.mjpeg", "VJPE1", 4096, NULL},
  {"OMX.mstar.video_encoder.mjpeg", "VJPE2", 4096, NULL},
  {"OMX.mstar.mfe.h264", "VMFE0", 4096, NULL},
  {"OMX.mstar.mfe.h264", "VMFE1", 4096, NULL},
  {"OMX.mstar.mfe.h264", "VMFE2", 4096, NULL},
  {"OMX.mstar.mfe.h264", "VMFE3", 4096, NULL},
  {"OMX.mstar.vhe.h265", "VVHE0", 4096, NULL},
  {"OMX.mstar.vhe.h265", "VVHE1", 4096, NULL},
  {"OMX.mstar.vhe.h265", "VVHE2", 4096, NULL},
  {"OMX.mstar.vhe.h265", "VVHE3", 4096, NULL},
  {"OMX.mstar.video_src", "VSRC", 4096, NULL},
  {"OMX.mstar.video.splitter.video", "VSPL0", 4096, NULL},
  {"OMX.mstar.video.splitter.video", "VSPL1", 4096, NULL},
  {"OMX.mstar.video.splitter.image", "ISPL", 4096, NULL},
  {"OMX.mstar.alsa.alsasrc", "ASRC", 4096, NULL},
  {"OMX.mstar.alsa.alsasink", "ASINK", 4096, NULL},
  {"OMX.mstar.audio.vqe", "AVQE", 4096, NULL},
  {"OMX.mstar.audio.splitter", "ASPL", 4096, NULL},
  {"OMX.mstar.audio_decoder", "ADEC0", 4096, NULL},
  {"OMX.mstar.audio_decoder", "ADEC1", 4096, NULL},
  {"OMX.mstar.audio_decoder", "ADEC2", 4096, NULL},
  {"OMX.mstar.audio_decoder", "ADEC3", 4096, NULL},
  {"OMX.mstar.audio_encoder", "AENC0", 4096, NULL},
  {"OMX.mstar.audio_encoder", "AENC1", 4096, NULL},
  {"OMX.mstar.audio_encoder", "AENC2", 4096, NULL},
  {"OMX.mstar.audio_encoder", "AENC3", 4096, NULL},
};

OMX_ERRORTYPE OMX_Procfs_SetOmxComp(OMX_COMPONENTTYPE* hOmxComp, OMX_STRING cComponentName)
{
  int i;

  for (i = 0; i < MAX_PROCFS_DEVICE; i++) {
    if (!strncmp(cComponentName, OMXProcfsDeviceList[i].cComponentName, strlen(OMXProcfsDeviceList[i].cComponentName)) &&
        OMXProcfsDeviceList[i].hOmxComp == NULL) {
      OMXProcfsDeviceList[i].hOmxComp = hOmxComp;
      return OMX_ErrorNone;
    }
  }
  DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "%s: Cannot find empty device slot for %p\n", __func__, hOmxComp);
  return OMX_ErrorInsufficientResources;
}

OMX_ERRORTYPE OMX_Procfs_ClearOmxComp(OMX_COMPONENTTYPE* hOmxComp)
{
  int i;

  for (i = 0; i < MAX_PROCFS_DEVICE; i++) {
    if (OMXProcfsDeviceList[i].hOmxComp == hOmxComp) {
      OMXProcfsDeviceList[i].hOmxComp = NULL;
      return OMX_ErrorNone;
    }
  }
  DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "%s: Cannot find device slot of %p\n", __func__, hOmxComp);
  return OMX_ErrorInsufficientResources;
}

char* OMX_Procfs_GetDeviceName(OMX_COMPONENTTYPE* hOmxComp)
{
  int i;

  for (i = 0; i < MAX_PROCFS_DEVICE; i++) {
    if (OMXProcfsDeviceList[i].hOmxComp == hOmxComp)
      return OMXProcfsDeviceList[i].DeviceName;
  }
  DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "%s: Cannot find device name for %p\n", __func__, hOmxComp);
  return NULL;
}

int OMX_Procfs_GetDeviceSize(OMX_COMPONENTTYPE* hOmxComp)
{
  int i;

  for (i = 0; i < MAX_PROCFS_DEVICE; i++) {
    if (OMXProcfsDeviceList[i].hOmxComp == hOmxComp)
      return OMXProcfsDeviceList[i].DeviceSize;
  }
  DEBUG(BELA_MESSAGES | DEB_LEV_ERR, "%s: Cannot find device size for %p\n", __func__, hOmxComp);
  return -1;
}

MS_PROC_DATA OMX_Procfs_Init(OMX_COMPONENTTYPE* hOmxComp, int DataSize, CreateSubDeviceAndAttribute CallbackFunc)
{
  char* DeviceName;
  int DeviceSize;
  MS_PROC_CLASS hClass;
  MS_PROC_DEV hDevice;
  MS_PROC_DATA hData;
  char sKey[32] = "mstar.proc.OMX.disable";
  char sValue[32] = "";

  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);
  DeviceName = OMX_Procfs_GetDeviceName(hOmxComp);
  DeviceSize = OMX_Procfs_GetDeviceSize(hOmxComp);

  _OMX_PropertyGet(sKey, sValue, "0");
  if (strcmp(sValue, "1") == 0) {
    DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "%s: Skip since Profcs is disabled\n", __func__);
    return NULL;
  }
  if (DeviceName == NULL || DeviceSize < 0 || DeviceSize < DataSize || CallbackFunc == NULL) {
    DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "%s: Skip since argument is invalid, hOmxComp = %p, DataSize = %d, DeviceSize = %d, CallbackFunc = %p \n",
      __func__, hOmxComp, DataSize, DeviceSize, CallbackFunc);
    return NULL;
  }

  hClass = OMX_Procfs_CreateClass("OMX");
  DEBUG(BELA_MESSAGES | DEB_LEV_SIMPLE_SEQ, "%s: Create OMX Class = %p\n", __func__, hClass);
  hDevice = OMX_Procfs_CreateDevice(hClass, DeviceName, DeviceSize);
  DEBUG(BELA_MESSAGES | DEB_LEV_SIMPLE_SEQ, "%s: Create %s Device = %p, Size = %d\n", __func__, DeviceName, hDevice, DeviceSize);
  CallbackFunc(hDevice);
  DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "%s: Create SubDevice & Attribute for %s Device = %p\n", __func__, DeviceName, hDevice);
  hData = OMX_Procfs_MmapDevice(DeviceName, DeviceSize);
  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s\n", __func__);
  return hData;
}

OMX_ERRORTYPE OMX_Procfs_Deinit(OMX_COMPONENTTYPE* hOmxComp, MS_PROC_DATA hData)
{
  int DeviceSize;

  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "In %s\n", __func__);
  if (hData != NULL) {
    DeviceSize = OMX_Procfs_GetDeviceSize(hOmxComp);
    OMX_Procfs_MunmapDevice(hData, DeviceSize);
  } else {
    DEBUG(BELA_MESSAGES | DEFAULT_MESSAGES, "%s: Skip munmap procfs since DeviceData is NULL\n", __func__);
  }
  DEBUG(BELA_MESSAGES | DEB_LEV_FUNCTION_NAME, "Out %s\n", __func__);
  return OMX_ErrorNone;
}
