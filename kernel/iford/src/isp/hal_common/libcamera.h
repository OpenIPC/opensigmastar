#ifndef _IMPL_ISP_HAL_COMMON_LIBCAMERA_H_
#define _IMPL_ISP_HAL_COMMON_LIBCAMERA_H_

#include "isp/mhal_vpe_isp.h"
#include "mhal_common.h"
#include "cam_os_wrapper.h"
#include "mi_isp_hw_dep_datatype.h"
#include "mi_sys_datatype.h"
#include "ms_platform.h"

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
    eRunModeMax = 8,
} CameraMode_e;

typedef enum
{
    eCameraHDRType_OFF = 0,
    eCameraHDRType_VC = 1,
    eCameraHDRType_DOL = 2,
    eCameraHDRType_EMB = 3,
    eCameraHDRType_LI = 4,
    eCameraHDRType_DCG = 5,
    eCameraHDRType_MAX = 6,
} CameraHdrType_e;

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
    eCameraPixelFmtDomain_Invalid = -1,
    eCameraPixelFmtDomain_Bayer8BPP = 0,
    eCameraPixelFmtDomain_Bayer10BPP = 1,
    eCameraPixelFmtDomain_Bayer12BPP = 2,
    eCameraPixelFmtDomain_Bayer16BPP = 3,
    eCameraPixelFmtDomain_YUYV = 4,
    eCameraPixelFmtDomain_NV12 = 5,
    eCameraPixelFmtDomain_BayerFbc12 = 6,
    eCameraPixelFmtDomain_Bayer16BPP_Mode2 = 7,
    eCameraPixelFmtDomain_ARGB8888 = 8,
    eCameraPixelFmtDomain_RGB101010 = 9,
    eCameraPixelFmtDomain_GRAY8 = 10,
} CameraPixelFmtDomain_e;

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
    eRawFetchNode_P2HEAD = 2,
    eRawFetchNode_SEG0 = 3,
    eRawFetchNode_SEG2 = 4,
    eRawFetchNode_SEG3 = 5,
    eRawFetchNode_SEG4 = 6,
} CameraRawFetchNode_e;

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
    CameraPixelFmtDomain_e ePixelFmt;
    CameraBayerID_e eBayerID;
    CameraYuvOrder_e eYuvOrder;
    ss_miu_addr_t nPhysAddr;
    unsigned int nIsRawFetchAutoMode;
    unsigned int nIsRawFetchRingMode;
    CameraHdrType_e eHdrType;
    CameraRawFetchY2bCfg_t tY2bCfg;
    MI_SYS_CompressMode_e eCompressMode;
    MHalVpeIspCrcMode_e eCrcMode;
    u16 u16CapHdrRawEnable;
} CameraRawFetchCfg_t;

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
    E_CAMERA_DOMAIN_ABGR8888_PACK = 13,
    E_CAMERA_DOMAIN_BGRA8888_PACK = 14,
    E_CAMERA_DOMAIN_GRAY_8 = 15,
} CameraExtWdmaFmtDomainMode;

typedef struct
{
    unsigned int x;
    unsigned int y;
    unsigned int width;
    unsigned int height;
} CameraWdmaCropWin;

typedef enum
{
    E_CAMERA_WDMA_TYPE_NORMAL = 0,
    E_CAMERA_WDMA_TYPE_HANDSHAKE_HW_AUTOSYNC = 1,
    E_CAMERA_WDMA_TYPE_MAX = 2,
} CameraWDMAType_e;

typedef struct
{
    u32 nPitch[3];
    u32 nWidth;
    u32 nHeight;
    CameraPixelFmtDomain_e ePixelFmt;
    CameraBayerID_e eBayerID;
    CameraYuvOrder_e eYuvOrder;
    unsigned int eIspDataPrecision;
    ss_miu_addr_t nPhysAddr[3];
    unsigned int nIsRawStoreAutoMode;
    unsigned int nIsRawStoreRingMode;
    u16 u16DmaEn;
    CameraExtWdmaFmtDomainMode eExtWdmaFmtDomainMode;
    u16 u16CropEn;
    CameraWdmaCropWin tExtWdmaCrop;
    u32 nWdmaPipeId;
    MI_SYS_CompressMode_e eCompressMode;
    MHalVpeIspCrcMode_e eCrcMode;
    MS_U32 u32FrameIdx;
    CameraWDMAType_e eWdmaType;
    u16 u16CapHdrRawEnable;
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
    E_CAMERA_SYNC3A_TYPE_SINGLE_SNR = 16,
} CameraSync3AType_e;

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
} CameraFrameMetaDataInfoBuffer_t;

typedef enum
{
    E_CAMERA_AE_STATS_PP_TYPE_MERGE_AVG = 0,
    E_CAMERA_AE_STATS_PP_TYPE_SEP = 1,
    E_CAMERA_AE_STATS_PP_TYPE_MAX = 2,
} CameraAeStatsPostProcessing_e;

typedef enum
{
    E_CAMERA_AWB_STATS_PP_TYPE_MERGE_LINE_INTERLEAVE = 0,
    E_CAMERA_AWB_STATS_PP_TYPE_SEP = 1,
    E_CAMERA_AWB_STATS_PP_TYPE_MAX = 2,
} CameraAwbStatsPostProcessing_e;

int LIBCAMERA_CameraIspRawFetch(u32 nDevId, u32 nSerialCh, CameraRawFetchNode_e eRawFetchNode, CameraRawFetchCfg_t *ptRawFetchCfg);

int LIBCAMERA_CameraIspRawFetchTrigger(u32 nDevId, u32 nSerialCh, CameraRawFetchNode_e eRawFetchNode);

int LIBCAMERA_CameraIspRawStore(u32 nDevId, u32 nSerialCh, CameraRawStoreNode_e eNode, CameraRawStoreCfg_t *ptRawStoreCfg);

int LIBCAMERA_CameraIspGetAeCurStatus(u32 nDevId, int nCh, CusAEInfo_t *pStatus);

int LIBCAMERA_CameraIspAlgoLoadIqFile(u32 nDevId, u32 nCh, void **hnd);

void LIBCAMERA_CameraIspAlgoUnloadIqFile(u32 nDevId, u32 nSensorId, void **hnd);

void CameraOS_MutexLock(u32 nDevId);

void CameraOS_MutexUnlock(u32 nDevId);

MS_U32 COMMON_ISP_GetBypassCus3A(u32 nDevId, u32 nCh);

u32 LIBCAMERA_IspMidGetHdrRingDivider(u32 nDevId);
void CameraDebugSetControlFlag(u32 nDevId, int nCh, u32 nItem, unsigned char bEn);
void LIBCAMERA_CmdqBufModeRegW(unsigned int nDevId, struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal);
void LIBCAMERA_CmdqBufModeRegWM(unsigned int nDevId, struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal, short unsigned int nMask);
unsigned int LIBCAMERA_CmdqBufModeRegWMaskMulti(unsigned int nDevId, struct IspCmdqIf_t *pThis, void *pMultiCmdBufAddr, short unsigned int u16Size);
void LIBCAMERA_CmdqDelay(unsigned int nDevId, struct IspCmdqIf_t *pThis, unsigned int uTimeNs);
int LIBCAMERA_CmdqPollWait(unsigned int nDevId, struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal, short unsigned int uMask, unsigned int u32TimeNs);
void LIBCAMERA_CmdqRegW(unsigned int nDevId, struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal);
void LIBCAMERA_CmdqRegWM(unsigned int nDevId, struct IspCmdqIf_t *pThis, unsigned int uRiuAddr, short unsigned int uVal, short unsigned int nMask);
unsigned int LIBCAMERA_CmdqRegWMaskMulti(unsigned int nDevId, struct IspCmdqIf_t *pThis, void *pMultiCmdBufAddr, short unsigned int u16Size);
void LIBCAMERA_IspMidSetHdrRingDivider(u32 nDevId, u32 nDiv);

#endif
