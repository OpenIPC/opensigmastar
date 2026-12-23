#ifndef _MHAL_CHIP_COMMON_VCODEC_DRV_SSTAR_V2_INC_DRV_CODEC40_COMMON_H_
#define _MHAL_CHIP_COMMON_VCODEC_DRV_SSTAR_V2_INC_DRV_CODEC40_COMMON_H_

#include "../../../hal/common/inc/hal_vcodec_common.h"
#include "../../../hal/common/inc/mhve_def.h"
#include "../../../hal/i6c/fwVPU_if.h"
#include "../../../hal/i6c/mhve_ios.h"
#include "../../../hal/i6c/venc/inc/hal_venc_ios.h"
#include "../../../hal/i6c/venc/inc/hal_venc_ops.h"
#include "../../common/inc/drv_venc_module.h"
#include "../vdi/vdi.h"
#include "../vpuapi/vpuapi.h"
#include "cam_os_wrapper.h"

extern CamOsMutex_t g_stCodecDevMutex;

typedef struct MhalCodecDev_t MhalCodecDev;

typedef enum
{
    CODEC_ERR_NONE = 0,
    CODEC_ERR_ENC = 1,
    CODEC_ERR_DEC = 2,
    CODEC_ERR_MAX = 3,
} CODEC_ERR_STATE;

typedef enum
{
    CODEC_VENC_PRE_RESET = 0,
    CODEC_VDEC_PRE_RESET = 1,
    CODEC_VENC_RESET = 2,
    CODEC_VDEC_RESET = 3,
} CodecResetType_e;

typedef struct
{
    CamOsTimespec_t stUtilizationEnd;
    CamOsTimespec_t stStartTime;
    CamOsTimespec_t stIsrEndTime;
    ST_PerformanceStatic stDoneStart;
} ST_CtxStartEndTime;

typedef struct
{
    CamOsTimespec_t stRcCalcStart;
    uint64 u32TotalFrame;
    uint64 u64TotalIFrame;
    uint64 u64TotalPFrame;
    uint32 u32FpsX100;
    uint64 u64TotalTime;
    uint32 u32AvTimeMs;
    uint64 u64TotalFireTime;
    uint32 u32AvFireTimeMs;
    uint64 u64TotalIsrTime;
    uint32 u32AvIsrTimeMs;
    uint64 u64TotalIsrDoneTime;
    uint32 u64AvIsrDoneTime;
    uint64 u64TotalDoneTime;
    uint32 u32AvDoneTime;
    uint32 u64AvDoneStartTime;
    uint32 u32AvIIsrTimeMs;
    uint64 u64TotalIIsrDoneTime;
    uint32 u32AvPIsrTimeMs;
    uint64 u64TotalPIsrDoneTime;
    uint32 u32Kbps;
    uint32 u32TotalDropFrame;
    uint32 u32DropFps;
    uint64 u64GoByte;
    uint64 u64TotalByte;
} VcodecCtxStatic_t;

typedef struct
{
    uint32 uSeekTime;
    uint32 uParsingTime;
    uint32 uEncodingTime;
    uint32 uDecodingTime;
    uint32 uPackagingTime;
    uint32 uEncodingHwTime;
    uint32 uPackagingHwTime;
    uint32 uEncPacketTotalTime;
    uint32 u32VdecSeekHwTime;
    uint32 u32VdecParsingHwTime;
    uint32 u32VdecDecodingHwTime;
    uint32 uTotalTime;
    uint32 uTimeEncStartToPackStart;
    uint32 uTimeParseStartToDecStart;
} VcodecFWPerformance_t;

typedef struct
{
    uint64 u64VdecDecodingDone2StartTotal;
    uint32 u32VdecDecodingDone2StartAvg;
    CamOsTimespec_t stStatStartTime;
    uint32 u32DevFrmCnt;
} ST_VcodecDevFwStat;

typedef struct
{
    uint64 u64VdecDecDone2StartTotal;
    uint32 u32VdecDecDone2StartAvg;
    CamOsTimespec_t stVdecLastDecDoneTime;
    CamOsTimespec_t stStatStartTime;
    uint32 u32DevFrmCnt;
} ST_VcodecDevMhalStat;

struct MhalCodecDev_t
{
    int s32MagicNum;
    int s32Users;
    int instCnt;
    void *pCtx[64];
    uint32 bVpuInit;
    struct venc_device *pstVencDev;
    struct venc_device_node *pstVencDevNode;
    uint32 u32ResetNum[3];
    shm_dev_t *pShmDevInfo;
    CODEC_ERR_STATE enErrState;
    uint8 u8SpecCheckNeed;
    ST_VcodecDevFwStat stDevFwStat[2];
    ST_VcodecDevMhalStat stDevMhalStat[2];
    void (*ISR_CB)(int, void *);
    void (*RESET_CB)(int, void *);
};

typedef enum
{
    ENCODER_STATE_NULL = 0,
    ENCODER_STATE_READY = 1,
    ENCODER_STATE_WORKBUF_READY = 2,
    ENCODER_STATE_OPEN = 3,
    ENCODER_STATE_INIT_SEQ = 4,
    ENCODER_STATE_REGISTER_FB = 5,
    ENCODER_STATE_STREAM_ON = 6,
    ENCODER_STATE_ENCODE_HEADER = 7,
    ENCODER_STATE_ENCODING = 8,
    ENCODER_STATE_MAX = 9,
} EncoderState;

struct ParamEncNeedFrameBufferNum
{
    uint32 reconFbNum;
    uint32 srcFbNum;
};

typedef struct ParamEncNeedFrameBufferNum ParamEncNeedFrameBufferNum;

typedef union
{
    struct
    {
        uchar mbQp : 6;
        uchar mbForceMode : 2;
    } field;
} AvcEncCustomMap;

typedef union
{
    struct
    {
        uint32 subCtuQp0 : 6;
        uint32 ctuForceMode : 2;
        uint32 subCtuQp1 : 6;
        uint32 ctuCoeffDrop : 1;
        uint32 reserved_0 : 1;
        uint32 subCtuQp2 : 6;
        uint32 reserved1 : 2;
        uint32 subCtuQp3 : 6;
        uint32 reserved2 : 2;
    } field;
} EncCustomMap;

struct RoiIdx_struct
{
    short int enable;
    short int u16RoiQp;
    short int u16PosX;
    short int u16PosY;
    short int u16RecW;
    short int u16RecH;
};

typedef struct RoiIdx_struct RoiIdx;

struct Bgfps_struct
{
    int s32SrcFrameRate;
    int s32DstFrameRate;
};

typedef struct Bgfps_struct Bgfps;

struct HostEncConfig_struct
{
    vpuBuffer_t vbHostMapBuf;
    int hostBufReset;
    int roiEnable;
    uint8 qpmapEnable;
    uint8 u8AbsQpmap;
    uint8 u8ForceModeEnable;
    RoiIdx roiIndex[16];
    RoiIdx roiIndexBackup[2][16];
    uint8 bgSkip;
    Bgfps bgFps;
    uint8 bSmartVideoCoding;
    uint8 u8StrengthI;
    uint8 u8StrengthP;
    uint8 bChangeRcModelForceIBackup;
    int preCusQpmapSumQp;
    int cusMapAddrStayeFraNum;
    int useAsLongtermPeriod;
    int refLongtermPeriod;
    int s32LongtermPredEnable;
    uint32 u32LambdaMapEnable;
    uint32 u32ModeMapFlag;
    uint32 u32WpParamFlag;
    uint32 cropX;
    uint32 cropY;
    uint32 resolutionW;
    uint32 resolutionH;
    unsigned char *pUsrData;
    short int iUsrTotalSize;
    short int iUsrSize;
    short int iUsrCnt;
    vpuBuffer_t vbUserDataBuf;
    SecAxiUse secAxiUse;
    vpuBuffer_t vbInstCommonBuf;
    vpuBuffer_t vbVuiBuf;
    vpuBuffer_t vbSeiMessageBuf;
    vpuBuffer_t stScalListBuf;
    uchar u8MdPercentage;
    uchar mdInfoPeriod;
    vpuBuffer_t vbSadResultBuf;
};

typedef struct HostEncConfig_struct HostEncConfig;

enum GOP_LAYER_e
{
    GOP_NORMAL_LAYER = 0,
    GOP_TWO_LAYER = 1,
    GOP_THREE_LAYER = 2,
};

typedef enum GOP_LAYER_e gop_layer_e;

typedef struct
{
    EncHandle pHandle;
    MhalCodecDev *pDevHandle;
    EncOpenInfo *pOpenInfo;
    HostEncConfig hostEncConfig;
    ParamEncNeedFrameBufferNum fbCount;
    uint32 frameIdx;
    uint32 stateDoing;
    EncoderState state;
    codec_status_e eStatus;
    uint32 uEncodedSize;
    EncInitInfo stInitParam;
    uint64 startTimeout;
    EncSubFrameSyncConfig subFrameSyncCfg;
    uint32 cyclePerTick;
    EncParam encParam;
    FrameBuffer_t stReconFb[5];
    vpuBuffer_t stReconBufInfo[5];
    uint32 recRefRingEnable;
    RcMode eRcMode;
    int (*pFlushCacheCb)(void *, unsigned int);
    uint32 u32SliceRowCount;
    uint32 u32MbsW;
    uint32 u32MbsH;
    int8 s8QpOffset;
    uchar u8CtxId;
    EncWaveParam *pWaveParam;
    uint32 u32EncCnt;
    int eRefType;
    uint32 u32EncSize;
    uchar u8Qp;
    uchar u8UserMode;
    uchar u8SeiEnable;
    VcodecCtxStatic_t stRcStat[5];
    VcodecFWPerformance_t stFwPfStat[9];
    uint32 u32IfcSize[4][2];
    uint32 u32FireinCnt;
    uint32 u32FiremidCnt;
    uint32 u32DoneinCnt;
    uint32 u32DonemidCnt;
    uint32 u32FireCnt;
    uint32 u32DoneCnt;
    uint32 u32IsrCnt;
    uint32 u32DoneIsrCnt;
    uint32 u32HwErrIsrCnt;
    uint32 u32DoneoutCnt;
    uint32 u32FireoutCnt;
    uint32 u32CancelCnt;
    gop_layer_e eRefLayerMode;
    union
    {
        h264_vui_t stAvcVuiInfo;
        h265_vui_t stHevcVuiInfo;
    };
    union
    {
        h264_sei_mesage_t stH264SeiMessage;
        h265_sei_mesage_t stH265SeiMessage;
    };
    union
    {
        avc_enc_sl_t stH264ScalList;
        sl_t stH265ScalList;
    };
    shm_inst_t *pShmInstInfo;
    vpuBuffer_t stMiuProtectBuf;
    uint8 bMiuProtectBufFlag;
    uint8 bMiuProtectTaskBufFlag;
    CODEC_ERR_STATE enCtxErrState;
    vpuBuffer_t vbSadPicBase;
    E_INPUT_COMPRESS_MODE eInputCompressMode;
    int s32CmdqBuffUsed;
    uint32 u32CmdqBank;
    EncOpsPara stEncOpsPara;
    VencReg_t stVencReg;
    ST_CtxStartEndTime stVencStat;
    void *pstPrevCtx;
    void *pstNextCtx;
    void *pstMemCmdq;
    uint8 bChangeRcModelForceI;
} MhalVencCtx;

typedef struct
{
    uchar u8MMAHeapName[64];
    uint8 bMiuProtectHeapValid;
    uint8 u8MiuProtectExecutedCnt;
    uint32 u32MaxMiuProtectHeapSize;
    uint32 u32VencMaxMiuProtectChn;
    uint32 u32VdecMaxMiuProtectChn;
    uint32 u32VcodecMiuProtectChn;
    CamOsMutex_t vcodecNodeMutex;
    uint32 u32VenpllUsed;
    uint32 u32VenpllClk;
    uint8 *pau8VencHvsdFilterTable[2][2];
    uint16 au16Ratio[2];
} MhalVcodecAttr;

extern char g_u8CodecFwPath[128];

MhalVcodecAttr *DrvVcodec40GetMhalVcodecAttr(void);

void DrvVcodec40CodecAttrParametersInit(void);

void DrvVcodec40CodecAttrParametersDeinit(void);

int DrvVcodec40CodecMiuProtectEnable(EncMMACB *pstMmaCb);

int DrvVcodec40CodecMiuProtectDisable(EncMMACB *pstMmaCb);

int DrvVcodec40CodecDevPreset(uint32 u32InternalCodec3DevId);

int DrvVcodec40CodecLoadFirmware(uint32 u32InternalCodec3DevId);

void *DrvVcodec40CodecDevGetRegVirt(E_DTS_REG_BANK_IDX eIdx, struct venc_device *pstVencDev);

uint32 DrvVcodec40MhalDevId2CodecDevId(uint32 u32DevId, uint8 bIsVdecModule);

uint32 DrvVcodec40CodecDevId2MhalDevId(uint32 u32InternalCodec3DevId, uint8 bIsVdecModule);

uint32 DrvVcodec40MhalDevHandle2DevId(void *pDev, uint8 bIsVdecModule);

MhalCodecDev *DrvVcodec40InternalDevId2MhalDevHandle(uint32 u32InternalDevId);

uint32 DrvVcodec40IrqNum2InternalDevId(int s32Irq, MhalCodecDev **ppstMhalVencDev, MhalCodecDev **ppstMhalVdecDev);

#endif
