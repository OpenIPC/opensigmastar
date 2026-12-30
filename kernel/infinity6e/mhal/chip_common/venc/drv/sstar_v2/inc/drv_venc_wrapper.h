#ifndef _CHIP_COMMON_VENC_DRV_SSTAR_V2_INC_DRV_VENC_WRAPPER_H_
#define _CHIP_COMMON_VENC_DRV_SSTAR_V2_INC_DRV_VENC_WRAPPER_H_

#include "../../../../../include/common/mhal_common.h"
#include "../../../hal/i6e/common/inc/mhve_def.h"
#include "../../../hal/i6e/fwVPU_if.h"
#include "../../common/inc/drv_venc_module.h"
#include "../../pub/mhal_venc.h"
#include "../vdi/vdi.h"
#include "../vpuapi/vpuapi.h"
#include "cam_os_wrapper.h"
#include <linux/types.h>

typedef struct MhalVencDev_t MhalVencDev;

extern MhalVencDev *g_sstar_v2_venc_dev;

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
    ENCODER_STATE_OPEN = 2,
    ENCODER_STATE_INIT_SEQ = 3,
    ENCODER_STATE_REGISTER_FB = 4,
    ENCODER_STATE_STREAM_ON = 5,
    ENCODER_STATE_ENCODE_HEADER = 6,
    ENCODER_STATE_ENCODING = 7,
    ENCODER_STATE_MAX = 8,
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
    bool qpmap_enable;
    bool force_mode_enable;
    RoiIdx roiIndex[16];
    bool bgSkip;
    Bgfps bgFps;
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
    CamOsTimespec_t rc_calc_start;
    uint64 total_byte;
    uint64 total_frame;
    uint64 total_i_frame;
    uint64 total_p_frame;
    uint32 total_drop_frame;
    uint32 drop_fps;
    uint32 kbps;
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
    uint64 gop_byte;
} VencCtxStatic_t;

typedef struct
{
    uint32 uSeekTime;
    uint32 uEncodingTime;
    uint32 uPackagingTime;
    uint32 uTotalTime;
    uint32 uTimeEncStartToPackStart;
} VencFWPerformance_t;

typedef struct
{
    CamOsTimespec_t utilization_end;
    CamOsTimespec_t encode_start_time;
    CamOsTimespec_t isr_end_time;
    uint64 encode_total_ns0;
    uint32 u32ResetNum[2];
} VencDevStatic_t;

typedef struct
{
    EncHandle pHandle;
    MhalVencDev *pDevHandle;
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
    int intraPeriod;
    uint32 recRefRingEnable;
    MHAL_VENC_RCMode_e eRcMode;
    int (*pFlushCacheCb)(void *, unsigned int);
    uint32 u32MbsW;
    uint32 u32MbsH;
    int8 s8QpOffset;
    uchar u8CtxId;
    EncWaveParam *pWaveParam;
    uint32 u32EncCnt;
    MHAL_VENC_REF_TYPE_e eRefType;
    uint32 u32EncSize;
    uchar u8Qp;
    uchar user_mode;
    VencCtxStatic_t rc_stat[5];
    VencFWPerformance_t FWPfStat[9];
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
    bool bMiuProtectBufFlag;
    bool bMiuProtectTaskBufFlag;
} MhalVencCtx;

extern EncMMACB g_VencMMACB;

struct MhalVencDev_t
{
    int i_users;
    int inst_cnt;
    MhalVencCtx *p_mctx[16];
    uint32 b_vpuInit;
    struct venc_device *venc_dev;
    VencDevStatic_t dev_stat;
    shm_dev_t *pshm_dev_info;
    uchar u8MMAHeapName[64];
    bool bMiuProtectHeapValid;
};

MhalVencDev *MHAL_VENC_Get_GDev(void);

void MHAL_VENC_Release_GDev(void);

MS_S32 MHAL_VENC_Wrapper_CreateDevice(MS_U32 u32DevId, MHAL_VENC_DEV_HANDLE *phDev);

MS_S32 MHAL_VENC_Wrapper_DestroyDevice(MHAL_VENC_DEV_HANDLE hDev);

MS_S32 MHAL_VENC_Wrapper_SetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);

MS_S32 MHAL_VENC_Wrapper_GetDevConfig(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);

MS_S32 MHAL_VENC_Wrapper_CreateInstance(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_INST_HANDLE *phInst, MHAL_VENC_ModeType_e eCodecType);

MS_S32 MHAL_VENC_Wrapper_DestoryInstance(MHAL_VENC_INST_HANDLE hInst);

MS_S32 MHAL_VENC_Wrapper_SetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);

MS_S32 MHAL_VENC_Wrapper_GetParam(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_IDX eType, MHAL_VENC_Param_t *pstParam);

MS_S32 MHAL_VENC_Wrapper_EncodeOneFrame(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InOutBuf_t *pstInOutBuf);

MS_S32 MHAL_VENC_Wrapper_EncodeFrameDone(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_EncResult_t *pstEncRet);

MS_S32 MHAL_VENC_Wrapper_QueryBufSize(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InternalBuf_t *pstParam);

MS_S32 MHAL_VENC_Wrapper_GetEngStatus(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_EncStatus_t *pstParam);

MS_S32 MHAL_VENC_Wrapper_EncodeAddOutBuff(MHAL_VENC_DEV_HANDLE hDev, MHAL_VENC_AddOutBuf_t *pstAddOutBuf);

MS_S32 MHAL_VENC_Wrapper_EncodeCancel(MHAL_VENC_INST_HANDLE hInst);

MS_S32 MHAL_VENC_Wrapper_CheckInstanceStatus(MHAL_VENC_INST_HANDLE hInst, MHAL_VENC_InstanceStatus_e *penStatus);

#endif
