#ifndef _MHAL_CHIP_COMMON_ISPMID_PUB_LIBCAMERA_H_
#define _MHAL_CHIP_COMMON_ISPMID_PUB_LIBCAMERA_H_

#include "../../cmdq_service/drv/pub/mhal_cmdq.h"
#include "../../common/mhal_earlyinit_para.h"

typedef enum
{
    eRealTimeModeNoHDR = 0,
    eRealTimeModeHDR = 1,
    eFrameModeNoHDR = 2,
    eFrameModeHDR = 3,
    eRealTimeModeYUV = 4,
    eFrameModeYUV = 5,
} CameraMode_e;

typedef enum
{
    eCameraHDRType_OFF = 0,
    eCameraHDRType_VC = 1,
    eCameraHDRType_DOL = 2,
    eCameraHDRType_EMB = 3,
    eCameraHDRType_LI = 4,
    eCameraHDRType_MAX = 5,
} CameraHDRType_e;

typedef enum
{
    eCamerBayerID_Invalid = -1,
    eCamerBayerID_RG = 0,
    eCamerBayerID_GR = 1,
    eCamerBayerID_BG = 2,
    eCamerBayerID_GB = 3,
    eCameraRGBIRID_R0 = 4,
    eCameraRGBIRID_G0 = 5,
    eCameraRGBIRID_B0 = 6,
    eCameraRGBIRID_G1 = 7,
    eCameraRGBIRID_G2 = 8,
    eCameraRGBIRID_I0 = 9,
    eCameraRGBIRID_G3 = 10,
    eCameraRGBIRID_I1 = 11,
} CameraBayerID_e;

typedef enum
{
    eCameraPixelFormat_Invalid = -1,
    eCameraPixelFormat_Bayer8BPP = 0,
    eCameraPixelFormat_Bayer10BPP = 1,
    eCameraPixelFormat_Bayer12BPP = 2,
    eCameraPixelFormat_Bayer16BPP = 3,
    eCameraPixelFormat_YUYV = 4,
    eCameraPixelFormat_NV12 = 5,
    eCameraPixelFormat_BayerFbc12 = 6,
} CameraPixelFormat_e;

typedef enum
{
    E_CAMERA_YUV422_YUYV = 0,
    E_CAMERA_YUV422_UYVY = 1,
    E_CAMERA_YUV422_YVYU = 2,
    E_CAMERA_YUV422_VYUY = 3,
} CameraYuvOrder_e;

typedef enum
{
    eRawFetchNode_P0HEAD = 0,
    eRawFetchNode_P1HEAD = 1,
} CameraRawFetchNode_e;

typedef struct
{
    unsigned int nPitch;
    unsigned int nWidth;
    unsigned int nHeight;
    unsigned int nStartX;
    CameraPixelFormat_e ePixelFmt;
    CameraBayerID_e eBayerID;
    CameraYuvOrder_e eYuvOrder;
    unsigned int nPhysAddr;
    unsigned int nIsRawFetchAutoMode;
    unsigned int nIsRawFetchRingMode;
    CameraHDRType_e eHdrType;
} CameraRawFetchCfg_t;

typedef enum
{
    eRawStoreNode_P0HEAD = 0,
    eRawStoreNode_P1HEAD = 1,
    eRawStoreNode_P0TAIL = 2,
    eRawStoreNode_P1TAIL = 3,
    eRawStoreNode_ISPOUT = 4,
    eRawStoreNode_VDOS = 5,
    eRawStoreNode_ISPOUT_BEFORE_YEE = 6,
    eRawStoreNode_RGBIR_IR_ONLY = 7,
    eRawStoreNode_ISPOUT_CROP = 8,
} CameraRawStoreNode_e;

typedef enum
{
    E_CAMERA_DOMAIN_YUV422_PACK = 0,
    E_CAMERA_DOMAIN_YUV422_SEMI_PLANNER = 1,
    E_CAMERA_DOMAIN_YUV_422_PLANNER = 2,
    E_CAMERA_DOMAIN_YUV420_SEMI_PLANNER = 3,
    E_CAMERA_DOMAIN_YUV_420_PLANNER = 4,
    E_CAMERA_DOMAIN_ARGB444_PACK = 5,
} CameraExtWdmaFmtDomainMode;

typedef enum
{
    E_CAMERA_IRQ_WDMA420 = 1,
    E_CAMERA_IRQ_BUSY_FALLING = 2,
} CameraIrqMode_e;

typedef enum
{
    E_CAMERA_IRQ_NONE = 0,
    E_CAMERA_IRQ_FRAMEDONE = 1,
    E_CAMERA_IRQ_FRAMEDROP = 2,
    E_CAMERA_IRQ_VSYNC = 4,
} CameraIrqStatus_e;

typedef struct
{
    unsigned int x;
    unsigned int y;
    unsigned int width;
    unsigned int height;
} CameraWdmaCropWin;

typedef struct
{
    unsigned int nPitch[2];
    unsigned int nWidth;
    unsigned int nHeight;
    CameraPixelFormat_e ePixelFmt;
    CameraBayerID_e eBayerID;
    unsigned int nPhysAddr[2];
    unsigned int nIsRawStoreAutoMode;
    unsigned int nIsRawStoreRingMode;
    unsigned int eIspDataPrecision;
    short unsigned int u16DmaEn;
    CameraExtWdmaFmtDomainMode eExtWdmaFmtDomainMode;
    short unsigned int u16CropEn;
    CameraWdmaCropWin tExtWdmaCrop;
} CameraRawStoreCfg_t;

typedef struct
{
    int (*alloc)(unsigned char *, unsigned int, long long unsigned int *);
    int (*free)(long long unsigned int);
    void *(*map)(long long unsigned int, unsigned int, unsigned char);
    void (*unmap)(void *);
    int (*flush_cache)(void *, unsigned int);
} CameraMemAlloctor_t;

typedef enum
{
    E_CAMERA_ROTATION_OFF = 0,
    E_CAMERA_ROTATION_90 = 1,
    E_CAMERA_ROTATION_180 = 2,
    E_CAMERA_ROTATION_270 = 3,
    E_CAMERA_ROTATION_MIRROR = 4,
    E_CAMERA_ROTATION_FLIP = 5,
    E_CAMERA_ROTATION_90_MIRROR = 6,
    E_CAMERA_ROTATION_270_MIRROR = 7,
    E_CAMERA_ROTATION_TYPE = 8,
} CameraRotationType_e;

typedef enum
{
    E_ISP_CMDQIF_CB_NULL = 0,
    E_ISP_CMDQIF_CB_CMDQ_MODE = 1,
    E_ISP_CMDQIF_CB_CMDQ_BUF_MODE = 2,
    E_ISP_CMDQIF_CB_MAX = 3,
} IspCmdqIfCbMode_e;

typedef struct
{
    unsigned int nCropX;
    unsigned int nCropY;
    unsigned int nCropWidth;
    unsigned int nCropHeight;
    CameraPixelFormat_e ePixelFmt;
    CameraBayerID_e eBayerID;
    CameraMode_e eMode;
    CameraHDRType_e eHdrType;
    CameraYuvOrder_e eYuvOrder;
    CameraMemAlloctor_t *ptMemAlloc;
    unsigned int nSerialCh;
    unsigned int nOutWidth;
    unsigned int nOutHeight;
    unsigned int nOutCropX;
    unsigned int nOutCropY;
    unsigned int nOutCropWidth;
    unsigned int nOutCropHeight;
    unsigned int nHdrBufAddrByMI;
    unsigned int nSensorID;
    unsigned int n3DNRLevel;
    CameraRotationType_e eRotationType;
    unsigned char u8ForceIspSclAckEnable;
    IspSensorEarlyInitParam_t tIspSnrEarlyInitParam;
} CameraOpenAttr_t;

typedef struct
{
    long long unsigned int u64NextPTS;
    struct MHAL_CMDQ_CmdqInterface_s *pTempMhalCmdQ;
} CameraSetFramePts_t;

typedef enum
{
    eCameraAfRoiMode_Normal = 0,
    eCameraAfRoiMode_Matrix = 1,
} CameraAfRoiMode_e;

typedef struct
{
    unsigned int start_x;
    unsigned int start_y;
    unsigned int end_x;
    unsigned int end_y;
} CameraAfWin_t;

typedef struct
{
    short unsigned int MetadataType;
    CameraAfRoiMode_e eWinLayout;
    short unsigned int u16WinBlockNumX;
    short unsigned int u16WinBlockNumY;
    CameraAfWin_t stWinPos[16];
    unsigned char MetaVal[0];
} CameraMetadataBufferInfo_t;

void CameraSetSCL2TTL(int ispmid_scl_ttl_1920x1080_800x480_en);

int MhalCameraOpen(CameraOpenAttr_t *pOpenAttr);

void MhalCameraClose(unsigned int nSerialCh);

int CameraContextSwitch(unsigned int nSerialCh, long long unsigned int nMetaInfo);

int CameraRawFetch(unsigned int nSerialCh, CameraRawFetchNode_e eRawFetchNode, CameraRawFetchCfg_t *ptRawFetchCfg);

int CameraRawFetchTrigger(unsigned int nSerialCh, CameraRawFetchNode_e eNode);

int CameraRawStore(unsigned int nSerialCh, CameraRawStoreNode_e eNode, CameraRawStoreCfg_t *ptRawStoreCfg);

int CameraCapture3AStatistic(unsigned int u32BufType, unsigned int u32VirAddr);

int CameraIsp_SetNextFramePTS(CameraSetFramePts_t *ptSetFramePts);

int CameraIspAssignMetadataBuffer(unsigned int nSerialCh, CameraMetadataBufferInfo_t *pstMetaBuffer);

int CameraIspEnableIrq(CameraIrqMode_e eMode, unsigned int u32Enable);

int CameraIspCheckIrq(CameraIrqMode_e eMode, CameraIrqStatus_e *eStatus);

int CameraIsp_GetIrqNum(unsigned int *pIrqNum);

int CameraInit(void);

void CameraDeInit(void);

unsigned char CameraIspCheckExtDmaRequestFromTool(unsigned int nCh, unsigned int *pAddr);

int CameraCheckExtWdma420(void);

MHAL_CMDQ_CmdqInterface_t *CameraChangeMhalCmdqIF(MHAL_CMDQ_CmdqInterface_t *pNew, unsigned char bCmdQBufEn);

void CameraOS_MutexLock(void);

void CameraOS_MutexUnlock(void);

void CameraDebugSetSensorFPS(int nCh, unsigned int nFps);

void CameraDebugSetControlFlag(int nCh, unsigned int nItem, unsigned char bEn);

int CameraDebugShowInfo(unsigned int nCh, char *sBuf, unsigned int nMaxLen);

void CameraDebugAE(int nCh, int cmd, int val);

void CameraDebugAWB(int nCh, int cmd, int val);

void CameraDebugAF(int nCh, int cmd, int val);

void CameraDebugIQ(int nCh, int cmd, int val);

void CameraIspSetCus3ABypass(int mode, int bypass);

#endif
