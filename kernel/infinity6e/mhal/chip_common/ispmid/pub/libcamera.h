#ifndef _CHIP_COMMON_ISPMID_PUB_LIBCAMERA_H_
#define _CHIP_COMMON_ISPMID_PUB_LIBCAMERA_H_

#include "../../cmdq_service/drv/pub/mhal_cmdq.h"
#include "../../common/mhal_common.h"
#include "../../common/mhal_earlyinit_para.h"
#include "cam_os_wrapper.h"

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
    u32 nPitch;
    u32 nWidth;
    u32 nHeight;
    u32 nStartX;
    CameraPixelFormat_e ePixelFmt;
    CameraBayerID_e eBayerID;
    CameraYuvOrder_e eYuvOrder;
    u32 nPhysAddr;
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
    u32 nPitch[2];
    u32 nWidth;
    u32 nHeight;
    CameraPixelFormat_e ePixelFmt;
    CameraBayerID_e eBayerID;
    u32 nPhysAddr[2];
    unsigned int nIsRawStoreAutoMode;
    unsigned int nIsRawStoreRingMode;
    unsigned int eIspDataPrecision;
    u16 u16DmaEn;
    CameraExtWdmaFmtDomainMode eExtWdmaFmtDomainMode;
    u16 u16CropEn;
    CameraWdmaCropWin tExtWdmaCrop;
} CameraRawStoreCfg_t;

typedef struct
{
    s32 (*alloc)(u8 *, u32, u64 *);
    s32 (*free)(u64);
    void *(*map)(u64, u32, u8);
    void (*unmap)(void *);
    s32 (*flush_cache)(void *, u32);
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
    E_CAMERA_GROUP_NONE = 0,
    E_CAMERA_GROUP_ID0 = 1,
    E_CAMERA_GROUP_ID1 = 2,
    E_CAMERA_GROUP_ID2 = 3,
    E_CAMERA_GROUP_ID3 = 4,
    E_CAMERA_GROUP_MAX = 5,
} CameraChGroup_e;

typedef enum
{
    E_CAMERA_SYNC3A_TYPE_NONE = 0,
    E_CAMERA_SYNC3A_TYPE_AE = 1,
    E_CAMERA_SYNC3A_TYPE_AWB = 2,
    E_CAMERA_SYNC3A_TYPE_IQ = 4,
} CameraSync3AType_e;

typedef enum
{
    E_ISP_CMDQIF_CB_NULL = 0,
    E_ISP_CMDQIF_CB_CMDQ_MODE = 1,
    E_ISP_CMDQIF_CB_CMDQ_BUF_MODE = 2,
    E_ISP_CMDQIF_CB_MAX = 3,
} IspCmdqIfCbMode_e;

typedef enum
{
    E_CAMERA_HDR_FRAME_TYPE_NONE = 0,
    E_CAMERA_HDR_FRAME_TYPE_SEF = 1,
    E_CAMERA_HDR_FRAME_TYPE_LEF = 2,
    E_CAMERA_HDR_FRAME_TYPE_MAX = 3,
} CameraHdrFrameType_e;

typedef struct
{
    u32 nCropX;
    u32 nCropY;
    u32 nCropWidth;
    u32 nCropHeight;
    CameraPixelFormat_e ePixelFmt;
    CameraBayerID_e eBayerID;
    CameraMode_e eMode;
    CameraHDRType_e eHdrType;
    CameraYuvOrder_e eYuvOrder;
    CameraMemAlloctor_t *ptMemAlloc;
    u32 nSerialCh;
    u32 nOutWidth;
    u32 nOutHeight;
    u32 nOutCropX;
    u32 nOutCropY;
    u32 nOutCropWidth;
    u32 nOutCropHeight;
    u32 nHdrBufAddrByMI;
    u32 nSensorID;
    u32 n3DNRLevel;
    CameraRotationType_e eRotationType;
    u8 u8ForceIspSclAckEnable;
    CameraChGroup_e eChGroupID;
    CameraSync3AType_e eChSync3AType;
    IspSensorEarlyInitParam_t tIspSnrEarlyInitParam;
    u32 bHdrDivModeEn;
    CameraHdrFrameType_e eHdrDivFrameType;
} CameraOpenAttr_t;

typedef struct
{
    u64 u64NextPTS;
    struct MHAL_CMDQ_CmdqInterface_s *pTempMhalCmdQ;
} CameraSetFramePts_t;

typedef enum
{
    eCameraAfRoiMode_Normal = 0,
    eCameraAfRoiMode_Matrix = 1,
} CameraAfRoiMode_e;

typedef struct
{
    u32 start_x;
    u32 start_y;
    u32 end_x;
    u32 end_y;
} CameraAfWin_t;

typedef struct
{
    u16 MetadataType;
    CameraAfRoiMode_e eWinLayout;
    u16 u16WinBlockNumX;
    u16 u16WinBlockNumY;
    CameraAfWin_t stWinPos[16];
    u8 MetaVal[0];
} CameraMetadataBufferInfo_t;

void CameraSetSCL2TTL(int ispmid_scl_ttl_1920x1080_800x480_en);

int MhalCameraOpen(CameraOpenAttr_t *pOpenAttr);

void MhalCameraClose(u32 nSerialCh);

int CameraContextSwitch(u32 nSerialCh, u64 nMetaInfo);

int CameraRawFetch(u32 nSerialCh, CameraRawFetchNode_e eRawFetchNode, CameraRawFetchCfg_t *ptRawFetchCfg);

int CameraRawFetchTrigger(u32 nSerialCh, CameraRawFetchNode_e eNode);

int CameraRawStore(u32 nSerialCh, CameraRawStoreNode_e eNode, CameraRawStoreCfg_t *ptRawStoreCfg);

int CameraCapture3AStatistic(u32 u32BufType, u32 u32VirAddr);

int CameraIsp_SetNextFramePTS(CameraSetFramePts_t *ptSetFramePts);

int CameraIspAssignMetadataBuffer(u32 nSerialCh, CameraMetadataBufferInfo_t *pstMetaBuffer);

int CameraIspEnableIrq(CameraIrqMode_e eMode, u32 u32Enable);

int CameraIspCheckIrq(CameraIrqMode_e eMode, CameraIrqStatus_e *eStatus);

int CameraIsp_GetIrqNum(u32 *pIrqNum);

int CameraInit(void);

void CameraDeInit(void);

MS_BOOL CameraIspCheckExtDmaRequestFromTool(u32 nCh, u32 *pAddr);

int CameraCheckExtWdma420(void);

MHAL_CMDQ_CmdqInterface_t *CameraChangeMhalCmdqIF(MHAL_CMDQ_CmdqInterface_t *pNew, u8 bCmdQBufEn);

void CameraOS_MutexLock(void);

void CameraOS_MutexUnlock(void);

void CameraDebugSetSensorFPS(int nCh, unsigned int nFps);

void CameraDebugSetControlFlag(int nCh, u32 nItem, unsigned char bEn);

int CameraDebugShowInfo(u32 nCh, char *sBuf, u32 nMaxLen);

void CameraDebugAE(int nCh, int cmd, int val);

void CameraDebugAWB(int nCh, int cmd, int val);

void CameraDebugAF(int nCh, int cmd, int val);

void CameraDebugIQ(int nCh, int cmd, int val);

void CameraIspSetCus3ABypass(int mode, int bypass);

void CameraIspSetHdrRingDivider(u32 nDiv);

#endif
