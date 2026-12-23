#ifndef _MHAL_CHIP_COMMON_ISPMID_PUB_LIBCAMERA_H_
#define _MHAL_CHIP_COMMON_ISPMID_PUB_LIBCAMERA_H_

#include "../../cmdq/drv/pub/mhal_cmdq.h"
#include "../../common/mhal_common.h"
#include "../../common/mhal_earlyinit_para.h"
#include "cam_os_wrapper.h"
#include "ms_platform.h"
#include <linux/types.h>

typedef enum
{
    E_CAMERA_DBG_LV_0 = 0,
    E_CAMERA_DBG_LV_1 = 1,
    E_CAMERA_DBG_LV_2 = 2,
    E_CAMERA_DBG_LV_3 = 3,
    E_CAMERA_DBG_LV_4 = 4,
    E_CAMERA_DBG_LV_5 = 5,
    E_CAMERA_DBG_LV_6 = 6,
    E_CAMERA_DBG_LV_7 = 7,
    E_CAMERA_DBG_LV_8 = 8,
    E_CAMERA_DBG_LV_9 = 9,
    E_CAMERA_DBG_LV_10 = 10,
    E_CAMERA_DBG_LV_11 = 11,
    E_CAMERA_DBG_LV_12 = 12,
    E_CAMERA_DBG_LV_13 = 13,
    E_CAMERA_DBG_LV_14 = 14,
    E_CAMERA_DBG_LV_15 = 15,
    E_CAMERA_DBG_LV_16 = 16,
    E_CAMERA_DBG_LV_17 = 17,
    E_CAMERA_DBG_LV_18 = 18,
    E_CAMERA_DBG_LV_19 = 19,
    E_CAMERA_DBG_LV_20 = 20,
    E_CAMERA_DBG_LV_21 = 21,
    E_CAMERA_DBG_LV_22 = 22,
    E_CAMERA_DBG_LV_23 = 23,
    E_CAMERA_DBG_LV_24 = 24,
    E_CAMERA_DBG_LV_25 = 25,
    E_CAMERA_DBG_LV_26 = 26,
    E_CAMERA_DBG_LV_27 = 27,
    E_CAMERA_DBG_LV_28 = 28,
    E_CAMERA_DBG_LV_29 = 29,
    E_CAMERA_DBG_LV_30 = 30,
    E_CAMERA_DBG_LV_31 = 31,
    E_CAMERA_DBG_LV_MAX = 32,
} CameraDbgLv_e;

typedef enum
{
    eRealTimeModeNoHDR = 0,
    eRealTimeModeHDR = 1,
    eFrameModeNoHDR = 2,
    eFrameModeHDR = 3,
    eRealTimeModeYUV = 4,
    eFrameModeYUV = 5,
    eDspModeNoHDR = 6,
    eDspModeHDR = 7,
    eRealTimeMultiCam = 8,
} CameraMode_e;

typedef enum
{
    E_CTRL_REALTIME_SINGLE = 0,
    E_CTRL_FRAME = 1,
    E_CTRL_REALTIME_MULTI = 2,
} CameraCtrlMode_e;

typedef enum
{
    eCameraHDRType_OFF = 0,
    eCameraHDRType_VC = 1,
    eCameraHDRType_DOL = 2,
    eCameraHDRType_EMB = 3,
    eCameraHDRType_LI = 4,
    eCameraHDRType_DCG = 5,
    eCameraHDRType_MAX = 6,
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
    eCameraPixelFormat_Bayer16BPP_Mode2 = 7,
    eCameraPixelFormat_ARGB8888 = 8,
    eCameraPixelFormat_RGB101010 = 9,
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
    eRawFetchNode_SEG0 = 2,
    eRawFetchNode_SEG2 = 3,
    eRawFetchNode_SEG3 = 4,
    eRawFetchNode_SEG4 = 5,
} CameraRawFetchNode_e;

typedef enum
{
    E_CAMERA_ISP_SEG_NONE = 0,
    E_CAMERA_ISP_SEG_1 = 1,
    E_CAMERA_ISP_SEG_2 = 2,
    E_CAMERA_ISP_SEG_3 = 3,
    E_CAMERA_ISP_SEG_4 = 4,
    E_CAMERA_ISP_SEG_MAX = 5,
} CameraIspSegPos_e;

typedef enum
{
    eYuv422To444_DUPLICATE = 0,
    eYuv422To444_AVG = 1,
    eYuv422To444_LPF7x3 = 2,
} CameraYuv422To444Mode;

typedef struct
{
    MS_BOOL bY2bEnable;
    MS_BOOL bDiEnable;
    MS_BOOL bSwapYC;
    MS_BOOL bSwapUV;
    CameraYuv422To444Mode eMode;
} CameraRawFetchY2bCfg_t;

typedef struct
{
    u32 nPitch;
    u32 nWidth;
    u32 nHeight;
    u32 nStartX;
    CameraPixelFormat_e ePixelFmt;
    CameraBayerID_e eBayerID;
    CameraYuvOrder_e eYuvOrder;
    ss_miu_addr_t nPhysAddr;
    unsigned int nIsRawFetchAutoMode;
    unsigned int nIsRawFetchRingMode;
    CameraHDRType_e eHdrType;
    CameraRawFetchY2bCfg_t tY2bCfg;
    MHalPixelCompressMode_e eCompressMode;
    MHalCrcMode_e eCrcMode;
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
    eRawStoreNode_ISP1OUT = 9,
    eRawStoreNode_WDMA_PIPE = 10,
    eRawStoreNode_EXT_WDMA_HDROUT = 11,
    eRawStoreNode_EXT_WDMA_BF_3DNR = 12,
    eRawStoreNode_EXT_WDMA_BF_WDR = 13,
    eRawStoreNode_EXT_WDMA_BF_RGB2YUV = 14,
    eRawStoreNode_EXT_DMA_PATH0 = 15,
    eRawStoreNode_WDMA_NONE = 16,
} CameraRawStoreNode_e;

typedef enum
{
    E_CAMERA_DOMAIN_YUV422_PACK = 0,
    E_CAMERA_DOMAIN_YUV422_SEMI_PLANNER = 1,
    E_CAMERA_DOMAIN_YUV_422_PLANNER = 2,
    E_CAMERA_DOMAIN_YUV420_SEMI_PLANNER = 3,
    E_CAMERA_DOMAIN_YUV_420_PLANNER = 4,
    E_CAMERA_DOMAIN_ARGB444_PACK = 5,
    E_CAMERA_DOMAIN_ARGB8888_PACK = 6,
    E_CAMERA_DOMAIN_RGB101010_PACK = 7,
    E_CAMERA_DOMAIN_BAYER_16_MODE1 = 8,
    E_CAMERA_DOMAIN_BAYER_16_MODE2 = 9,
    E_CAMERA_DOMAIN_BAYER_12 = 10,
    E_CAMERA_DOMAIN_BAYER_10 = 11,
    E_CAMERA_DOMAIN_BAYER_8 = 12,
} CameraExtWdmaFmtDomainMode;

typedef enum
{
    E_CAMERA_IRQ_WDMA420 = 1,
    E_CAMERA_IRQ_DSP_SEG1 = 2,
    E_CAMERA_IRQ_DSP_SEG2 = 4,
    E_CAMERA_IRQ_DSP_SEG3 = 8,
    E_CAMERA_IRQ_DSP_SEG4 = 16,
} CameraIrqMode_e;

typedef enum
{
    E_CAMERA_IRQ_NONE = 0,
    E_CAMERA_IRQ_FRAMEDONE = 1,
    E_CAMERA_IRQ_FRAMEDROP = 2,
    E_CAMERA_IRQ_VSYNC = 4,
    E_CAMERA_IRQ_CRC_FAIL = 16,
    E_CAMERA_IRQ_RDMADSC_FAIL = 32,
    E_CAMERA_IRQ_3DNRDSC_FAIL = 64,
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
    u32 nPitch[3];
    u32 nWidth;
    u32 nHeight;
    CameraPixelFormat_e ePixelFmt;
    CameraBayerID_e eBayerID;
    ss_miu_addr_t nPhysAddr[3];
    unsigned int nIsRawStoreAutoMode;
    unsigned int nIsRawStoreRingMode;
    unsigned int eIspDataPrecision;
    u16 u16DmaEn;
    CameraExtWdmaFmtDomainMode eExtWdmaFmtDomainMode;
    u16 u16CropEn;
    CameraWdmaCropWin tExtWdmaCrop;
    u32 nWdmaPipeId;
    CameraYuvOrder_e eYuvOrder;
    MHalPixelCompressMode_e eCompressMode;
    MHalCrcMode_e eCrcMode;
} CameraRawStoreCfg_t;

typedef struct
{
    s32 (*alloc)(u32, u8 *, u32, u64 *);
    s32 (*free)(u32, u64);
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
    E_ISP_CMDQIF_CB_NULL = 0,
    E_ISP_CMDQIF_CB_CMDQ_MODE = 1,
    E_ISP_CMDQIF_CB_CMDQ_BUF_MODE = 2,
    E_ISP_CMDQIF_CB_MAX = 3,
} IspCmdqIfCbMode_e;

typedef struct
{
    u32 nDevId;
    u32 nIspCh;
    u32 nSensorId;
} CameraCreate_t;

typedef struct
{
    u32 nDevId;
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
    ss_miu_addr_t nHdrBufAddrByMI;
    u32 nWdmaID;
    u32 n3DNRLevel;
    CameraRotationType_e eRotationType;
    u8 u8ForceIspSclAckEnable;
    u8 bForce3AEnable;
    CameraRawFetchY2bCfg_t tRdmaY2bCfg;
    IspSensorEarlyInitParam_t tIspSnrEarlyInitParam;
    u32 u32MhalRotMaxFps;
    MS_BOOL bMhalRotExtraEn;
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

u8 IspmidLogFlagEnabled(u32 u32CheckFlagBit);

void CameraSetSCL2TTL(int ispmid_scl_ttl_1920x1080_800x480_en);

int CameraCreateIspInstance(CameraCreate_t *pstCreateCfg);

int MhalCameraOpen(u32 nDevId, CameraOpenAttr_t *pOpenAttr);

int MhalCameraClose(u32 nDevId, u32 nSerialCh);

int CameraContextSwitch(u32 nDevId, u32 nSerialCh, u64 nMetaInfo, u16 nDspStartSeg, u16 nDspEndSeg);

int CameraRawFetch(u32 nDevId, u32 nSerialCh, CameraRawFetchNode_e eRawFetchNode, CameraRawFetchCfg_t *ptRawFetchCfg);

int CameraRawFetchTrigger(u32 nDevId, u32 nSerialCh, CameraRawFetchNode_e eNode, u16 nDspStartSeg, u16 nDspEndSeg);

int CameraRawFetchWaitDone(u32 nDevId, u32 nSerialCh, CameraRawFetchNode_e eNode, u16 nDspStartSeg, u16 nDspEndSeg, u16 u16IsMutextLock);

int CameraRawStore(u32 nDevId, u32 nSerialCh, CameraRawStoreNode_e eNode, CameraRawStoreCfg_t *ptRawStoreCfg);

int CameraRawStoreWaitDone(u32 nDevId, u32 nSerialCh, CameraRawStoreNode_e eNode);

int CameraCapture3AStatistic(u32 nDevId, u32 nCh, u32 u32BufType, void *pVirAddr);

int CameraIsp_SetNextFramePTS(u32 nDevId, u32 nSerialCh, CameraSetFramePts_t *ptSetFramePts);

int CameraIspAssignMetadataBuffer(u32 nDevId, u32 nSerialCh, CameraMetadataBufferInfo_t *pstMetaBuffer);

int CameraIspEnableIrq(u32 nDevId, CameraIrqMode_e eMode, u32 u32Enable);

int CameraIspCheckIrq(u32 nDevId, CameraIrqMode_e eMode, CameraIrqStatus_e *eStatus);

int CameraIsp_GetIrqNum(u32 nDevId, u32 *pIrqNum);

int CameraInit(u32 nDevId);

void CameraDeInit(u32 nDevId);

int CameraIspConfigAckTie1(u32 nDevId, u32 nSerialCh, u8 bEn);

MS_BOOL CameraIspCheckExtDmaRequestFromTool(u32 nDevId, u32 nCh, ss_miu_addr_t *pAddr);

int CameraCheckExtWdma420(void);

MHAL_CMDQ_CmdqInterface_t *CameraChangeMhalCmdqIF(u32 nDevId, MHAL_CMDQ_CmdqInterface_t *pNew, u8 bCmdQBufEn);

void CameraOS_MutexLock(u32 nDevId);

void CameraOS_MutexUnlock(u32 nDevId);

void CameraDebugSetSensorFPS(u32 nSnrId, u32 nVifCh, unsigned int nFps);

void CameraDebugSetControlFlag(u32 nDevId, int nCh, u32 nItem, unsigned char bEn);

int CameraDebugShowInfo(u32 nDevId, char *sBuf, u32 nMaxLen);

void CameraDebugAE(u32 nDevId, int nCh, int cmd, int val);

void CameraDebugAWB(u32 nDevId, int nCh, int cmd, int val);

void CameraDebugAF(int nCh, int cmd, int val);

void CameraDebugIQ(u32 nDevId, int nCh, int cmd, int val);

void CameraSetChDebugLevel(u32 nDevId, u32 nCh, u32 nLevel, u32 nEn);

int CameraCheckChDbgLv(u32 nDevId, u32 nCh, CameraDbgLv_e eDbgLv);

void CameraIspSetCus3ABypass(u32 nDevId, u32 nCh, int mode, int bypass);

void CameraIspSetHdrRingDivider(u32 nDevId, u32 nDiv);

u32 CameraIspGetHdrRingDivider(u32 nDevId);

void CameraIspSetRotParam(u32 nDevId, u32 u32SliceRatio, MS_BOOL bExtraEn, u32 u32ClockRatioBeta);

#endif
