#ifndef _CHIP_COMMON_ISPMID_PUB_ISPMID_IO_H_
#define _CHIP_COMMON_ISPMID_PUB_ISPMID_IO_H_

#include "int-ll64.h"

typedef enum
{
    eCamIoctlIspRealTimeModeNoHDR = 0,
    eCamIoctlIspRealTimeModeHDR = 1,
    eCamIoctlIspFrameModeNoHDR = 2,
    eCamIoctlIspFrameModeHDR = 3,
    eCamIoctlIspRealTimeModeYUV = 4,
    eCamIoctlIspFrameModeYUV = 5,
} CamIoctlIspMode_e;

typedef struct
{
    CamIoctlIspMode_e eMode;
} CameraCtrl_t;

typedef enum
{
    eCamIoctlBayerID_Invalid = -1,
    eCamIoctlBayerID_RG = 0,
    eCamIoctlBayerID_GR = 1,
    eCamIoctlBayerID_BG = 2,
    eCamIoctlBayerID_GB = 3,
    eCamIoctlRGBIRID_R0 = 4,
    eCamIoctlRGBIRID_G0 = 5,
    eCamIoctlRGBIRID_B0 = 6,
    eCamIoctlRGBIRID_G1 = 7,
    eCamIoctlRGBIRID_G2 = 8,
    eCamIoctlRGBIRID_I0 = 9,
    eCamIoctlRGBIRID_G3 = 10,
    eCamIoctlRGBIRID_I1 = 11,
} CamIoctlBayerID_e;

typedef enum
{
    eCamIoctlPixelFormat_Invalid = -1,
    eCamIoctlPixelFormat_Bayer8BPP = 0,
    eCamIoctlPixelFormat_Bayer10BPP = 1,
    eCamIoctlPixelFormat_Bayer12BPP = 2,
    eCamIoctlPixelFormat_Bayer16BPP = 3,
    eCamIoctlPixelFormat_YUYV = 4,
    eCamIoctlPixelFormat_NV12 = 5,
    eCamIoctlPixelFormat_BayerFbc12 = 6,
} CamIoctlPixelFormat_e;

typedef enum
{
    eCamIoctlRawFetchNode_P0HEAD = 0,
    eCamIoctlRawFetchNode_P1HEAD = 1,
} CamIoctlRawFetchNode_e;

typedef enum
{
    eCamIoctlHDRType_OFF = 0,
    eCamIoctlHDRType_VC = 1,
    eCamIoctlHDRType_DOL = 2,
    eCamIoctlHDRType_EMB = 3,
    eCamIoctlHDRType_LI = 4,
    eCamIoctlHDRType_MAX = 5,
} CamIoctlHDRType_e;

typedef struct
{
    CamIoctlRawFetchNode_e eCh;
    u32 nPitch;
    u32 nWidth;
    u32 nHeight;
    u32 nSrcPhysAddr;
    CamIoctlPixelFormat_e ePixelFmt;
    CamIoctlBayerID_e eBayerID;
    unsigned int nIsRawFetchAutoMode;
    unsigned int nIsRawFetchRingMode;
} CamIoctlRawFetchCtrl_t;

typedef enum
{
    eCamIoctlRawStoreNode_P0HEAD = 0,
    eCamIoctlRawStoreNode_P1HEAD = 1,
    eCamIoctlRawStoreNode_P0TAIL = 2,
    eCamIoctlRawStoreNode_P1TAIL = 3,
    eCamIoctlRawStoreNode_ISPOUT = 4,
    eCamIoctlRawStoreNode_VDOS = 5,
    eCamIoctlRawStoreNode_ISPOUT_BEFORE_YEE = 6,
} CamIoctlRawStoreNode_e;

typedef enum
{
    E_CAMIOCTL_DOMAIN_YUV422_PACK = 0,
    E_CAMIOCTL_DOMAIN_YUV422_SEMI_PLANNER = 1,
    E_CAMIOCTL_DOMAIN_YUV_422_PLANNER = 2,
    E_CAMIOCTL_DOMAIN_YUV420_SEMI_PLANNER = 3,
    E_CAMIOCTL_DOMAIN_YUV_420_PLANNER = 4,
    E_CAMIOCTL_DOMAIN_ARGB444_PACK = 5,
} CamIoctlExtWdmaFmtDomainMode;

typedef struct
{
    unsigned int x;
    unsigned int y;
    unsigned int width;
    unsigned int height;
} CamIoctlWdmaCropWin;

typedef struct
{
    CamIoctlRawStoreNode_e eCh;
    u32 nPitch[2];
    u32 nWidth;
    u32 nHeight;
    u32 nDestPhysAddr[2];
    CamIoctlPixelFormat_e ePixelFmt;
    CamIoctlBayerID_e eBayerID;
    unsigned int nIsRawStoreAutoMode;
    unsigned int nIsRawStoreRingMode;
    u16 u16DmaEn;
    CamIoctlExtWdmaFmtDomainMode eExtWdmaFmtDomainMode;
    u16 u16CropEn;
    CamIoctlWdmaCropWin tExtWdmaCrop;
} CamIoctlRawStoreCtrl_t;

typedef enum
{
    E_CAMERAIOCTL_ROTATION_OFF = 0,
    E_CAMERAIOCTL_ROTATION_90 = 1,
    E_CAMERAIOCTL_ROTATION_180 = 2,
    E_CAMERAIOCTL_ROTATION_270 = 3,
    E_CAMERAIOCTL_ROTATION_MIRROR = 4,
    E_CAMERAIOCTL_ROTATION_FLIP = 5,
    E_CAMERAIOCTL_ROTATION_TYPE = 6,
} CameraIoctlRotationType_e;

typedef struct
{
    u32 nCtl;
} CamIoctlCmdqCtrl_t;

typedef struct
{
    u32 nCh;
    u32 nCropX;
    u32 nCropY;
    u32 nCropWidth;
    u32 nCropHeight;
    CamIoctlPixelFormat_e ePixelFmt;
    CamIoctlBayerID_e eBayerID;
    CamIoctlIspMode_e eMode;
    CamIoctlHDRType_e eHdrType;
    void *ptMemAlloc;
    u32 n3DNRLevel;
    CameraIoctlRotationType_e eRotationType;
    u8 u8ForceIspSclAckEnable;
} CamIoctlOpenAttr_t;

typedef struct
{
    u32 nCh;
} CamIoctlCtxSwCtrl_t;

typedef struct
{
    u32 nBufType;
    u32 nDestPhysAddr;
    u32 nDestVirtAddr;
} CamIoctl3AStatistic_t;

#define IOCTL_ISPMID_MAGIC              ('I')
#define IOCTL_ISPMID_CAMERA_OPEN        _IOW(IOCTL_ISPMID_MAGIC, 0x01, CameraCtrl_t)
#define IOCTL_ISPMID_CAMERA_CLOSE       _IOW(IOCTL_ISPMID_MAGIC, 0x02, CameraCtrl_t)
#define IOCTL_ISPMID_RAW_FETCH_CTL      _IOW(IOCTL_ISPMID_MAGIC, 0x03, CamIoctlRawFetchCtrl_t)
#define IOCTL_ISPMID_RAW_STORE_CTL      _IOW(IOCTL_ISPMID_MAGIC, 0x04, CamIoctlRawStoreCtrl_t)
#define IOCTL_ISPMID_CMDQ_CTL           _IOW(IOCTL_ISPMID_MAGIC, 0x05, CamIoctlCmdqCtrl_t)
#define IOCTL_ISPMID_CAMERA_OPEN_EX     _IOW(IOCTL_ISPMID_MAGIC, 0x06, CamIoctlOpenAttr_t)
#define IOCTL_ISPMID_CAMERA_CTX_SW      _IOW(IOCTL_ISPMID_MAGIC, 0x07, CamIoctlCtxSwCtrl_t)
#define IOCTL_ISPMID_GET_3A_STATISTIC   _IOW(IOCTL_ISPMID_MAGIC, 0x08, CamIoctl3AStatistic_t)

#endif
