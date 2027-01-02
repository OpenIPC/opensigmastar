#ifndef _CAMERA_INFO_H_
#define _CAMERA_INFO_H_

#include <stdio.h>
#include <stdint.h>
#include <sys/epoll.h>
#include "mdrv_msys_io_st.h"
#include "isp_i2c_api.h"
#include "hal_ms_isp.h"
#include "drv_ms_isp_hal.h"
#include "drv_ms_isp_general.h"
#include "drv_ms_camera_sensor.h"
#include "drv_cam_iq.h"
#include "drv_cam_autowhitebalance.h"
#include "drv_cam_autofocus.h"
#include "drv_cam_autoexposure.h"
#include "dbg_info.h"
#include "calibration.h"
#include "MsTypes.h"

struct file_s
{
    int fd;
    int offset;
    int mmap_fd;
    int mmap_size;
    void *mmap_ptr;
    FILE *fs;
};

typedef struct file_s file_t;
typedef struct
{
    u32 dev_fd;
    u32 poll_fd;
    struct epoll_event event;
    struct epoll_event *events;
} pollHandle;

typedef struct
{
    int sysfd;
    MSYS_DMEM_INFO strMemMapInfo;
    u32 u4BuffChunkSize;
    uintptr_t pPhyBuffer[5];
    uintptr_t pVirBuffer[5];
    u32 u4DeviceID;
    u32 uNumRes;
    const camsensor_res *pSupportRes;
    ISP_CROP_RANGE strCurResolution;
    isp_hal_handle_t *pIspHalHandle;
    isp_handle_t *pIspHandle;
    i2c_handle_t *pI2cHandle;
    cam_ae_handle_t *pAeHandle;
    cam_af_handle_t *pAfHandle;
    cam_awb_handle_t *pAwbHandle;
    camsensor_handle_t *pCamsensorHandle;
    iq_handle_t *pIqHandle;
    calibration_handle_t *pCalibrationHandle;
    DBG_ITEM *pDbgItems;
    u8 *pDbgBuf;
    u32 u4DbgBufSize;
    u32 frame_count;
    u32 Afwin_start_x[10];
    u32 Afwin_start_y[10];
    u32 Afwin_end_x[10];
    u32 Afwin_end_y[10];
    pollHandle PollHandle;
} __attribute__((packed, aligned(4))) *PCameraInfo_t;

typedef struct
{
    int sysfd;
    MSYS_DMEM_INFO strMemMapInfo;
    u32 u4BuffChunkSize;
    uintptr_t pPhyBuffer[5];
    uintptr_t pVirBuffer[5];
    u32 u4DeviceID;
    u32 uNumRes;
    const camsensor_res *pSupportRes;
    ISP_CROP_RANGE strCurResolution;
    isp_hal_handle_t *pIspHalHandle;
    isp_handle_t *pIspHandle;
    i2c_handle_t *pI2cHandle;
    cam_ae_handle_t *pAeHandle;
    cam_af_handle_t *pAfHandle;
    cam_awb_handle_t *pAwbHandle;
    camsensor_handle_t *pCamsensorHandle;
    iq_handle_t *pIqHandle;
    calibration_handle_t *pCalibrationHandle;
    DBG_ITEM *pDbgItems;
    u8 *pDbgBuf;
    u32 u4DbgBufSize;
    u32 frame_count;
    u32 Afwin_start_x[10];
    u32 Afwin_start_y[10];
    u32 Afwin_end_x[10];
    u32 Afwin_end_y[10];
    pollHandle PollHandle;
} __attribute__((packed, aligned(4))) CameraInfo_t;

typedef struct
{
    int checksum;
    int cfg_checksum;
} CfgBinHeader;

typedef struct
{
    int format;
    int vendor;
    int major;
    int minor;
} CAM_IQ_XML_VERSION;

PCameraInfo_t libcamera_GetCameraInfo(unsigned long *max_size);

#endif
