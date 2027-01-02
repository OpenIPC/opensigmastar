#ifndef _IPU_IOCTL_H_
#define _IPU_IOCTL_H_

#include <sys/ioctl.h>



#define MI_IPU_INIT_FIRMWARE         _IOWR('i', 2, MI_IPU_InitFirmware_t)
#define MI_IPU_DESTROY_DEVICE        _IO('i', 3)
#define MI_IPU_INVOKE                _IOWR('i', 6, MI_IPU_InOutTensorVector_t)
#define MI_IPU_GET_CHANNEL_ID        _IOWR('i', 7, MI_IPU_CHN)
#define MI_IPU_PUT_CHANNEL_ID        _IOWR('i', 8, MI_IPU_CHN)
#define MI_IPU_CREATE_CHANNEL        _IOWR('i', 9, IPU_info_t)
#define MI_IPU_DESTROY_CHN           _IOWR('i', 10, IPU_info_t)
#define MI_IPU_SET_IPU_PARAMETER     _IOWR('i', 12, IPU_info_t)
#define MI_IPU_DEVICE_LOCK           _IO('i', 13)
#define MI_IPU_DEVICE_UNLOCK         _IO('i', 14)
#define MI_IPU_DEVICE_IS_ALIVE       _IO('i', 15)
#define MI_IPU_CREATE_DEVICE_RECORD  _IO('i', 16)
#define MI_IPU_DESTROY_DEVICE_RECORD _IO('i', 17)
#define MI_IPU_SET_FIRMWARE_MEM      _IOWR('i', 18, MI_IPU_FirmwareAttr_t)
#define MI_IPU_GET_FIRMWARE_MEM      _IOWR('i', 19, MI_IPU_FirmwareAttr_t)
#define MI_IPU_GET_IPU_VERSION       _IOWR('i', 20, MI_IPU_Version_t)
#define MI_IPU_GET_MMA_NAME          _IOWR('i', 21, MI_IPU_MmaName_t)
#define MI_IPU_GET_FIRMWARE_INFO     _IOWR('i', 22, MI_IPU_FirmwareSize_t)
#define MI_IPU_SEND_VER2_DRV         _IOWR('i', 23, MI_IPU_LibVer_t)

#endif
