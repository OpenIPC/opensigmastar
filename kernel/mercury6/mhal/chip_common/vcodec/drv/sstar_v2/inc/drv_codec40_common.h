#ifndef _CHIP_COMMON_VCODEC_DRV_SSTAR_V2_INC_DRV_CODEC40_COMMON_H_
#define _CHIP_COMMON_VCODEC_DRV_SSTAR_V2_INC_DRV_CODEC40_COMMON_H_

#include "../../../hal/m6/common/inc/mhve_def.h"
#include "../../../hal/m6/fwVPU_if.h"
#include "../../../hal/m6/mhve_ios.h"
#include "../../common/inc/drv_venc_module.h"
#include "../vdi/vdi.h"
#include "../vpuapi/vpuapi.h"
#include "cam_os_wrapper.h"

extern CamOsMutex_t g_codec_dev_mutex;

typedef struct MhalCodecDev_t MhalCodecDev;

typedef enum
{
    CODEC_STATE_NONE = 0,
    CODEC_STATE_READY = 1,
    CODEC_STATE_STREAM_ON = 2,
    CODEC_STATE_REGISTER_FB = 3,
    CODEC_STATE_INIT_SEQ = 4,
    CODEC_STATE_SEQ_CHANGE = 5,
    CODEC_STATE_STREAM_OFF = 6,
    CODEC_STATE_MAX = 7,
} CodecState;

typedef enum
{
    DEC_INT_STATUS_NONE = 0,
    DEC_INT_STATUS_EMPTY = 1,
    DEC_INT_STATUS_DONE = 2,
    DEC_INT_STATUS_TIMEOUT = 3,
    DEC_INT_STATUS_VLC_BUFFER = 4,
} DEC_INT_STATUS;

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
    CamOsTimespec_t utilization_end;
    CamOsTimespec_t encode_start_time;
    CamOsTimespec_t decode_start_time;
    CamOsTimespec_t isr_end_time;
    uint64 encode_total_ns0;
    uint64 decode_total_ns0;
    uint32 u32ResetNum[3];
} CodecDevStatic_t;

typedef struct
{
    CamOsTimespec_t rc_calc_start;
    uint64 total_frame;
    uint64 total_i_frame;
    uint64 total_p_frame;
    uint32 fps_x100;
    uint64 total_time;
    uint32 av_time_ms;
    uint64 total_fire_time;
    uint32 av_fire_time_ms;
    uint64 total_isr_time;
    uint32 av_isr_time_ms;
    uint64 total_isr_done_time;
    uint32 av_isr_done_time_ms;
    uint64 total_done_time;
    uint32 av_done_time_ms;
    uint32 av_done_start_time_ms;
    uint32 av_i_isr_time_ms;
    uint64 total_i_isr_done_time;
    uint32 av_p_isr_time_ms;
    uint64 total_p_isr_done_time;
    uint32 kbps;
    uint32 total_drop_frame;
    uint32 drop_fps;
    uint64 gop_byte;
    uint64 total_byte;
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
    uint32 uTotalTime;
    uint32 uTimeEncStartToPackStart;
    uint32 uTimeParseStartToDecStart;
} VcodecFWPerformance_t;

struct MhalCodecDev_t
{
    int i_users;
    int inst_cnt;
    void *p_mctx[32];
    uint32 b_vpuInit;
    struct venc_device *venc_dev;
    CodecDevStatic_t dev_stat;
    shm_dev_t *pshm_dev_info;
    CODEC_ERR_STATE enErrState;
    CamOsMutex_t mhal_dev_mutex;
    uint8 u8SpecCheckNeed;
    void (*ISR_CB)(int, void *);
    void (*RESET_CB)(int, void *);
};

struct ParamDecNeedFrameBufferNum
{
    uint32 linearNum;
    uint32 compressedNum;
};

typedef struct ParamDecNeedFrameBufferNum ParamDecNeedFrameBufferNum;

typedef enum
{
    VLC_BUFFER_STATE_FREE = 0,
    VLC_BUFFER_STATE_READY = 1,
    VLC_BUFFER_STATE_USING = 2,
} VlcBufState_e;

typedef struct
{
    vpuBuffer_t vb;
    VlcBufState_e state;
} VlcBuffer;

typedef struct
{
    MhalCodecDev *pDevHandle;
    DecOpenInfo *pDecOpenInfo;
    DecParam decParam;
    FormatFrmBuffer wtlFormat;
    ParamDecNeedFrameBufferNum fbCount;
    DecHandle pHandle;
    uint64 startTimeout;
    vpuBuffer_t vbUserData;
    uint8 doFlush;
    uint8 stateDoing;
    CodecState state;
    DecInitParam initialInfo;
    uint32 numDecoded;
    uint32 numOutput;
    PhyAddr decodedAddr;
    uint32 frameNumToStop;
    uint8 doReset;
    uint8 scenarioTest;
    uint32 cyclePerTick;
    uint8 enableScaler;
    FrameBuffer_t fbList[32];
    FrameBuffer_t *pAllocatedFb;
    uint32 scaleWidth;
    uint32 scaleHeight;
    uint32 fbListCount;
    uint8 u8CtxId;
    uint8 bEndOfDecode;
    uint32 maxRefNum;
    uint32 framebufStride;
    FrameBuffer_t pFrame[62];
    vpuBuffer_t pFbMem[62];
    uint32 u_fireincnt;
    uint32 u_firemidcnt;
    uint32 u_doneincnt;
    uint32 u_donemidcnt;
    uint32 u_firecnt;
    uint32 u_donecnt;
    uint32 u_isrcnt;
    uint32 u_done_isrCnt;
    uint32 u_hwerr_isrCnt;
    uint32 u_doneoutcnt;
    uint32 u_fireoutcnt;
    uint32 u_cancelcnt;
    uint32 u_seqinit_isrCnt;
    uint32 u_seqinitincnt;
    uint32 u_seqinitoutcnt;
    uint32 u_seqinitdoneincnt;
    uint32 u_seqinitdoneoutcnt;
    VcodecCtxStatic_t stDecStatics[4];
    VcodecFWPerformance_t stFWDecPfStat[9];
    uchar user_mode;
    codec_status_e eStatus;
    int (*pFlushCacheCb)(void *, unsigned int);
    shm_inst_t *pshm_inst_info;
    CODEC_ERR_STATE enCtxErrState;
    uint64 u64BSBufPhyAddr;
    uint32 u32BSBufVirAddr;
    uint32 u32BSBufSize;
    uint32 u32BSUpdateSize;
    uint32 u32DecCnt;
    uint32 u32DecErrCnt;
    uint32 u32DecWarnCnt;
    PicType ePicType;
    uint8 bMiuProtectBufFlag;
} MhalVdecCtx;

typedef enum
{
    ENC_INT_STATUS_NONE = 0,
    ENC_INT_STATUS_FULL = 1,
    ENC_INT_STATUS_DONE = 2,
    ENC_INT_STATUS_LOW_LATENCY = 3,
    ENC_INT_STATUS_TIMEOUT = 4,
    ENC_INT_STATUS_SRC_RELEASED = 5,
} ENC_INT_STATUS;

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
        uchar mb_qp : 6;
        uchar mb_force_mode : 2;
    } field;
} AvcEncCustomMap;

typedef union
{
    struct
    {
        uint32 sub_ctu_qp_0 : 6;
        uint32 ctu_force_mode : 2;
        uint32 sub_ctu_qp_1 : 6;
        uint32 ctu_coeff_drop : 1;
        uint32 reserved_0 : 1;
        uint32 sub_ctu_qp_2 : 6;
        uint32 reserved_1 : 2;
        uint32 sub_ctu_qp_3 : 6;
        uint32 reserved_2 : 2;
    } field;
} EncCustomMap;

struct RoiIdx_struct
{
    short int enable;
    short int roiqp;
    short int posx;
    short int posy;
    short int recw;
    short int rech;
};

typedef struct RoiIdx_struct RoiIdx;

struct Bgfps_struct
{
    int i_src_frame_rate;
    int i_dst_frame_rate;
};

typedef struct Bgfps_struct Bgfps;

struct HostEncConfig_struct
{
    vpuBuffer_t vbHostMapBuf;
    int hostBufReset;
    int roi_enable;
    uint8 qpmap_enable;
    uint8 abs_qpmap;
    uint8 force_mode_enable;
    RoiIdx roiIndex[16];
    uint8 bgSkip;
    Bgfps bgFps;
    int preCusQpmapSumQp;
    int cusMapAddrStayeFraNum;
    int useAsLongtermPeriod;
    int refLongtermPeriod;
    int longterm_pred_enable;
    uint32 lambda_map_enable;
    uint32 mode_map_flag;
    uint32 wp_param_flag;
    uint32 crop_x;
    uint32 crop_y;
    uint32 resolution_w;
    uint32 resolution_h;
    unsigned char *p_usr_data;
    short int i_usr_total_size;
    short int i_usr_size;
    short int i_usr_cnt;
    vpuBuffer_t vbUserDataBuf;
    SecAxiUse secAxiUse;
    vpuBuffer_t vbInstCommonBuf;
    vpuBuffer_t vbVuiBuf;
    vpuBuffer_t vbSeiMessageBuf;
    uchar md_percentage;
    uchar md_info_period;
};

typedef struct HostEncConfig_struct HostEncConfig;

enum _gop_layer_e
{
    GOP_NORMAL_LAYER = 0,
    GOP_TWO_LAYER = 1,
    GOP_THREE_LAYER = 2,
};

typedef enum _gop_layer_e gop_layer_e;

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
    EncInitInfo InitParam;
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
    uchar user_mode;
    VcodecCtxStatic_t rc_stat[5];
    VcodecFWPerformance_t FWPfStat[9];
    uint32 u_fireincnt;
    uint32 u_firemidcnt;
    uint32 u_doneincnt;
    uint32 u_donemidcnt;
    uint32 u_firecnt;
    uint32 u_donecnt;
    uint32 u_isrcnt;
    uint32 u_done_isrCnt;
    uint32 u_hwerr_isrCnt;
    uint32 u_doneoutcnt;
    uint32 u_fireoutcnt;
    uint32 u_cancelcnt;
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
    shm_inst_t *pshm_inst_info;
    vpuBuffer_t stMiuProtectBuf;
    uint8 bMiuProtectBufFlag;
    uint8 bMiuProtectTaskBufFlag;
    CODEC_ERR_STATE enCtxErrState;
} MhalVencCtx;

typedef struct
{
    uchar u8MMAHeapName[64];
    uint8 bMiuProtectHeapValid;
    uint32 u32MaxMiuProtectHeapSize;
    uint32 u32VencMaxMiuProtectChn;
    uint32 u32VdecMaxMiuProtectChn;
    uint32 u32VcodecMiuProtectChn;
    CamOsMutex_t VcodecNodeMutex;
} MhalVcodecAttr;

extern char g_codec_fw_path[128];

MhalVcodecAttr *GetMhalVcodecAttr(void);

void codec_attr_parameters_init(void);

void codec_attr_parameters_deinit(void);

int codec_miu_protect_enable(EncMMACB *pfnMmaCb);

int codec_miu_protect_disable(EncMMACB *pfnMmaCb);

int codec_dev_preset(void);

int codec_load_firmware(void);

uint32 CodecDevGetRegVirt(E_DTS_REG_BANK_IDX eIdx);

#endif
