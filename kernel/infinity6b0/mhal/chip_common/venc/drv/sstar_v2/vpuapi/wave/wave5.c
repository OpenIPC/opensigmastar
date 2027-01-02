#include <linux/fs.h>
#include "cam_os_wrapper.h"
#include "../../../../hal/i6b0/common/inc/mhve_def.h"
#include "../../vdi/vdi.h"
#include "../vpuapi.h"
#include "../vpuapifunc.h"
#include "../product.h"
#include "wave5_regdefine.h"
#include "../../../common/inc/drv_venc_sys.h"
#include "../../inc/drv_venc_wrapper.h"
#include "../../misc/mhal_venc_debug.h"
#include "../../../../hal/i6b0/fwVPU_if.h"
#include "../../../pub/mhal_venc.h"
#include "../../../../hal/i6b0/mhve_ios.h"
#include "../../../common/inc/drv_codec_module.h"
#include "../../../common/inc/drv_venc_module.h"

extern EncMMACB g_VencMMACB;
extern EncResolution g_VencMaxSupportRes;
extern EncRingBlockOption g_VencHwRingBlockOpt;
extern vpuBuffer_t g_ramlog_vdb;
extern vpuBuffer_t g_devshm_vdb;
extern uint8 u8VencDevReset;

uint32 Wave5VpuIsInit(uint32 coreIdx);
int32 Wave5VpuIsBusy(uint32 coreIdx);
inline int32 WaveVpuGetProductId(uint32 coreIdx);
void Wave5BitIssueCommand(CodecInst *instance, uint32 cmd);
static RetType SendQuery(CodecInst *instance, QUERY_OPT queryOpt);
RetType Wave5VpuEncGiveCommand(CodecInst *pInstance, CodecCommand cmd, void *param);
static RetType SetupWave5Properties(uint32 coreIdx);
RetType Wave5VpuGetVersion(uint32 coreIdx, uint32 *versionInfo, uint32 *revision);
RetType Wave5VpuInit(uint32 coreIdx, void *firmware, uint32 size);
RetType Wave5VpuBuildUpDecParam(CodecInst *instance, DecOpenInfo *param);
RetType Wave5VpuDecInitSeq(CodecInst *instance);
static void GetDecSequenceResult(CodecInst *instance, DecInitParam *info);
RetType Wave5VpuDecGetSeqInfo(CodecInst *instance, DecInitParam *info);
RetType Wave5VpuDecRegisterFramebuffer(CodecInst *inst, FrameBuffer_t *fbArr, TiledMapType mapType, uint32 count);
RetType Wave5VpuDecUpdateFramebuffer(CodecInst *inst, FrameBuffer_t *fbcFb, FrameBuffer_t *linearFb, int32 mvIndex, int32 picWidth, int32 picHeight);
RetType Wave5VpuDecode(CodecInst *instance, DecParam *option);
RetType Wave5VpuDecGetResult(CodecInst *instance, DecOutputInfo *result);
RetType Wave5VpuDecFlush(CodecInst *instance, FramebufferIndex *framebufferIndexes, uint32 size);
RetType Wave5VpuReInit(uint32 coreIdx, void *firmware, uint32 size);
RetType Wave5VpuSleepWake(uint32 coreIdx, int iSleepWake, const short unsigned int *code, uint32 size, uint32 reset);
RetType Wave5VpuReset(uint32 coreIdx, ModeOfSWReset resetMode);
RetType Wave5VpuDecFiniSeq(CodecInst *instance);
RetType Wave5VpuDecSetBitstreamFlag(CodecInst *instance, uint32 running, uint32 eos, uint32 explictEnd);
RetType Wave5DecClrDispFlag(CodecInst *instance, uint32 index);
RetType Wave5DecSetDispFlag(CodecInst *instance, uint32 index);
int32 Wave5VpuWaitInterrupt(CodecInst *instance, int32 timeout, uint32 pending);
RetType Wave5VpuClearInterrupt(uint32 coreIdx, uint32 flags);
RetType Wave5VpuDecGetRdPtr(CodecInst *instance, PhyAddr *rdPtr);
RetType Wave5VpuGetBwReport(CodecInst *instance, VPUBWData *bwMon);
RetType Wave5VpuGetDebugInfo(CodecInst *instance, VPUDebugInfo *info);
RetType Wave5VpuEncUpdateBS(CodecInst *instance, uint32 updateNewBsbuf);
RetType Wave5VpuEncGetRdWrPtr(CodecInst *instance, PhyAddr *rdPtr, PhyAddr *wrPtr);
RetType Wave5VpuBuildUpEncParam(void *pmhalHandle, CodecInst *instance, EncOpenInfo *param);
RetType Wave5VpuEncInitSeq(CodecInst *instance);
RetType Wave5VpuEncGetSeqInfo(CodecInst *instance, EncInitInfo *info);
RetType Wave5VpuEncRegisterFramebuffer(void *pMhalHanle, CodecInst *inst, FrameBuffer_t *fbArr, TiledMapType mapType, uint32 count);
RetType Wave5VpuEncode(CodecInst *instance, EncParam *option);
RetType Wave5VpuEncGetResult(CodecInst *instance, EncOutputInfo *result);
RetType Wave5VpuEncGetHeader(EncHandle instance, EncHeaderParam *encHeaderParam);
RetType Wave5VpuEncFiniSeq(CodecInst *instance);
RetType Wave5VpuEncParaChange(EncHandle instance, EncOpenInfo *pOpenParam);
RetType Wave5VpuGetSrcBufFlag(CodecInst *instance, uint32 *flag);
RetType CheckEncCommonParamValid(EncOpenInfo *pOpenInfo);
RetType CheckEncRcParamValid(EncOpenInfo *pOpenInfo);
RetType CheckEncCustomGopParamValid(EncOpenInfo *pOpenInfo);

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#define VEN_LOG_LEVEL_ERR   0
#define VEN_LOG_LEVEL_WARN  1
#define VEN_LOG_LEVEL_INFO  3
#define VEN_LOG_LEVEL_DEBUG 4

#define VLOG(level, tag, fmt, ...)                                                                    \
    do                                                                                                \
    {                                                                                                 \
        if (ven_log_filters[ven_log_tag].log_level >= VEN_LOG_LEVEL_##level)                         \
            CamOsPrintf("[ven-" tag "][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##__VA_ARGS__); \
    } while (0)

#define VLOG_ERR(fmt, ...)   VLOG(ERR, "e", fmt, ##__VA_ARGS__)
#define VLOG_WARN(fmt, ...)  VLOG(WARN, "w", fmt, ##__VA_ARGS__)
#define VLOG_INFO(fmt, ...)  VLOG(INFO, "i", fmt, ##__VA_ARGS__)
#define VLOG_DEBUG(fmt, ...) VLOG(DEBUG, "d", fmt, ##__VA_ARGS__)
#define VLOG_MSG(fmt, ...)   CamOsPrintf("[ven-m][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##__VA_ARGS__)

#define RETURN_ERR(line, ret)                                   \
    do                                                          \
    {                                                           \
        return ret;                                             \
    } while (0)

#define VpuWriteReg(CORE, ADDR, DATA) codec3_write_register(CORE, ADDR, DATA)
#define VpuReadReg(CORE, ADDR)        codec3_read_register(CORE, ADDR)

#define W_HEVC_DEC 0x00
#define W_HEVC_ENC 0x01
#define W_AVC_DEC  0x02
#define W_AVC_ENC  0x03
#define W_VP9_DEC  0x16
#define W_AVS2_DEC 0x18
#define W_SVAC_DEC 0x20
#define W_SVAC_ENC 0x21

#define PRODUCT_ID_512 2
#define PRODUCT_ID_515 4
#define PRODUCT_ID_521 6
#define PRODUCT_ID_517 7

#define W5_INIT_VPU         0x0001
#define W5_WAKEUP_VPU       0x0002
#define W5_SLEEP_VPU        0x0004
#define W5_CREATE_INSTANCE  0x0008
#define W5_FLUSH_INSTANCE   0x0010
#define W5_DESTROY_INSTANCE 0x0020
#define W5_INIT_SEQ         0x0040
#define W5_SET_FB           0x0080
#define W5_DEC_PIC          0x0100
#define W5_ENC_PIC          0x0100
#define W5_ENC_SET_PARAM    0x0200
#define W5_UPDATE_VLC_BUF   0x0800
#define W5_QUERY            0x4000
#define W5_UPDATE_BS        0x8000
#define W5_RESET_VPU        0x10000

#define WAVE5_SYSERR_QUEUEING_FAIL          0x00000001
#define WAVE5_SYSERR_ACCESS_VIOLATION_HW    0x00000040
#define WAVE5_SYSERR_RESULT_NOT_READY       0x00000800
#define WAVE5_SYSERR_VPU_STILL_RUNNING      0x00001000
#define WAVE5_SYSERR_VLC_BUF_FULL           0x00010000
#define WAVE5_SYSERR_WATCHDOG_TIMEOUT       0x00020000
#define WAVE5_SYSERR_TEMP_SEC_BUF_OVERFLOW  0x00200000
#define WAVE5_SYSERR_ENC_VLC_BUF_FULL       0x00000100
#define WAVE5_SYSERR_INVALID_SFS_INSTANCE   0x00000002

#define W5_PO_CONF                      0x0000
#define W5_VCPU_CUR_PC                  0x0004
#define W5_VPU_VINT_REASON_USR          0x0030
#define W5_VPU_VINT_REASON_CLR          0x0034
#define W5_VPU_HOST_INT_REQ             0x0038
#define W5_VPU_VINT_CLEAR               0x003C
#define W5_VPU_VINT_ENABLE              0x0048
#define W5_VPU_RESET_REQ                0x0050
#define W5_VPU_RESET_STATUS             0x0054
#define W5_VPU_REMAP_CTRL               0x0060
#define W5_VPU_REMAP_VADDR              0x0064
#define W5_VPU_REMAP_PADDR              0x0068
#define W5_VPU_REMAP_CORE_START         0x006C
#define W5_VPU_BUSY_STATUS              0x0070
#define W5_VPU_VCPU_STATUS              0x0078
#define W5_VPU_RET_VPU_CONFIG0          0x0098
#define W5_VPU_RET_VPU_CONFIG1          0x009C
#define W5_CMD_REG_BASE                 0x0100
#define W5_CMD_REG_END                  0x0200
#define W5_COMMAND                      0x0100
#define W5_COMMAND_OPTION               0x0104
#define W5_QUERY_OPTION                 0x0104
#define W5_SFB_OPTION                   0x0104
#define W5_RET_SUCCESS                  0x0108
#define W5_RET_FAIL_REASON              0x010C
#define W5_CMD_INSTANCE_INFO            0x0110
#define W5_RET_QUEUE_STATUS             0x01E0
#define W5_PRODUCT_NUMBER               0x1044
#define W5_GDI_BUS_CTRL                 0x88F0
#define W5_GDI_BUS_STATUS               0x88F4
#define W5_BACKBONE_BUS_CTRL_VCORE0     0x8E10
#define W5_BACKBONE_BUS_STATUS_VCORE0   0x8E14
#define W5_BACKBONE_BUS_CTRL_VCORE1     0x9E10
#define W5_BACKBONE_BUS_STATUS_VCORE1   0x9E14
#define W5_BACKBONE_PROG_AXI_ID         0xFE0C
#define W5_COMBINED_BACKBONE_BUS_CTRL   0xFE10
#define W5_COMBINED_BACKBONE_BUS_STATUS 0xFE14

#define W5_ADDR_CODE_BASE 0x0110
#define W5_CODE_SIZE      0x0114
#define W5_CODE_PARAM     0x0118
#define W5_ADDR_TEMP_BASE 0x011C
#define W5_TEMP_SIZE      0x0120
#define W5_ADDR_SEC_AXI   0x0124
#define W5_SEC_AXI_SIZE   0x0128
#define W5_HW_OPTION      0x012C
#define W5_TIMEOUT_CNT    0x0130

#define W5_RET_FW_VERSION      0x0118
#define W5_RET_PRODUCT_NAME    0x011C
#define W5_RET_PRODUCT_VERSION 0x0120
#define W5_RET_STD_DEF0        0x0124
#define W5_RET_STD_DEF1        0x0128
#define W5_RET_CONF_FEATURE    0x012C
#define W5_RET_CONF_DATE       0x0130
#define W5_RET_CONF_REVISION   0x0134
#define W5_RET_CONF_TYPE       0x0138
#define W5_RET_CUSTOMER_ID     0x0140

#define W5_ADDR_WORK_BASE        0x0114
#define W5_WORK_SIZE             0x0118
#define W5_CMD_DEC_BS_START_ADDR 0x011C
#define W5_CMD_DEC_BS_SIZE       0x0120
#define W5_CMD_BS_PARAM          0x0124
#define W5_CMD_NUM_CQ_DEPTH_M1   0x013C

#define W5_BS_RD_PTR                      0x0118
#define W5_BS_WR_PTR                      0x011C
#define W5_BS_OPTION                      0x0120
#define W5_CMD_SEQ_CHANGE_ENABLE_FLAG     0x0128
#define W5_CMD_DEC_USER_MASK              0x012C
#define W5_CMD_DEC_TEMPORAL_ID_PLUS1      0x0130
#define W5_CMD_DEC_FORCE_FB_LATENCY_PLUS1 0x0134
#define W5_USE_SEC_AXI                    0x0150

#define W5_COMMON_PIC_INFO    0x0118
#define W5_PIC_SIZE           0x011C
#define W5_SET_FB_NUM         0x0120
#define W5_ADDR_LUMA_BASE0    0x0134
#define W5_ADDR_CB_BASE0      0x0138
#define W5_ADDR_CR_BASE0      0x013C
#define W5_ADDR_FBC_Y_OFFSET0 0x013C
#define W5_ADDR_FBC_C_OFFSET0 0x0140
#define W5_ADDR_MV_COL0       0x01B4
#define W5_CMD_SET_FB_ADDR_TASK_BUF 0x01D4
#define W5_CMD_SET_FB_TASK_BUF_SIZE 0x01D8

#define W5_CMD_DEC_ADDR_REPORT_BASE 0x0114
#define W5_CMD_DEC_REPORT_SIZE      0x0118
#define W5_CMD_DEC_REPORT_PARAM     0x011C

#define W5_RET_DEC_SEQ_PARAM         0x0120
#define W5_RET_DEC_COLOR_SAMPLE_INFO 0x0124
#define W5_RET_DEC_ASPECT_RATIO      0x0128
#define W5_RET_DEC_BIT_RATE          0x012C
#define W5_RET_DEC_FRAME_RATE_NR     0x0130
#define W5_RET_DEC_FRAME_RATE_DR     0x0134
#define W5_RET_DEC_NUM_REQUIRED_FB   0x0138
#define W5_RET_DEC_NUM_REORDER_DELAY 0x013C
#define W5_RET_DEC_SUB_LAYER_INFO    0x0140
#define W5_RET_DEC_NOTIFICATION      0x0144
#define W5_RET_DEC_USERDATA_IDC      0x0148
#define W5_RET_DEC_PIC_SIZE          0x014C
#define W5_RET_DEC_CROP_TOP_BOTTOM   0x0150
#define W5_RET_DEC_CROP_LEFT_RIGHT   0x0154
#define W5_RET_DEC_AU_START_POS      0x0158
#define W5_RET_DEC_AU_END_POS        0x015C
#define W5_RET_DEC_PIC_TYPE          0x0160
#define W5_RET_DEC_PIC_POC           0x0164
#define W5_RET_DEC_RECOVERY_POINT    0x0168
#define W5_RET_DEC_DECODED_INDEX     0x0170
#define W5_RET_DEC_DISPLAY_INDEX     0x0174
#define W5_RET_DEC_REALLOC_INDEX     0x0178
#define W5_RET_DEC_DISP_IDC          0x017C
#define W5_RET_DEC_ERR_CTB_NUM       0x0180
#define W5_RET_DEC_HOST_CMD_TICK     0x01B8
#define W5_RET_DEC_SEEK_START_TICK   0x01BC
#define W5_RET_DEC_SEEK_END_TICK     0x01C0
#define W5_RET_DEC_PARSING_START_TICK 0x01C4
#define W5_RET_DEC_PARSING_END_TICK  0x01C8
#define W5_RET_DEC_DECODING_START_TICK 0x01CC
#define W5_RET_DEC_DECODING_ENC_TICK 0x01D0
#define W5_RET_DEC_WARN_INFO         0x01D4
#define W5_RET_DEC_ERR_INFO          0x01D8
#define W5_RET_DEC_DECODING_SUCCESS  0x01DC

#define W5_CMD_DEC_SET_DISP_IDC        0x0118
#define W5_CMD_DEC_CLR_DISP_IDC        0x011C
#define W5_RET_QUERY_DEC_SET_BS_RD_PTR 0x011C
#define W5_RET_QUERY_DEC_BS_RD_PTR     0x011C
#define W5_RET_QUERY_DEBUG_PRI_REASON  0x0114

#define W5_CMD_ENC_SEQ_SET_PARAM_OPTION       0x0104
#define W5_CMD_ENC_SEQ_SET_PARAM_ENABLE       0x0118
#define W5_CMD_ENC_SEQ_SRC_SIZE               0x011C
#define W5_CMD_ENC_SEQ_CUSTOM_MAP_ENDIAN      0x0120
#define W5_CMD_ENC_SEQ_SPS_PARAM              0x0124
#define W5_CMD_ENC_SEQ_PPS_PARAM              0x0128
#define W5_CMD_ENC_SEQ_GOP_PARAM              0x012C
#define W5_CMD_ENC_SEQ_INTRA_PARAM            0x0130
#define W5_CMD_ENC_SEQ_CONF_WIN_TOP_BOT       0x0134
#define W5_CMD_ENC_SEQ_CONF_WIN_LEFT_RIGHT    0x0138
#define W5_CMD_ENC_SEQ_RDO_PARAM              0x013C
#define W5_CMD_ENC_SEQ_INDEPENDENT_SLICE      0x0140
#define W5_CMD_ENC_SEQ_DEPENDENT_SLICE        0x0144
#define W5_CMD_ENC_SEQ_INTRA_REFRESH          0x0148
#define W5_CMD_ENC_SEQ_RC_FRAME_RATE          0x0150
#define W5_CMD_ENC_SEQ_RC_TARGET_RATE         0x0154
#define W5_CMD_ENC_SEQ_RC_PARAM               0x0158
#define W5_CMD_ENC_SEQ_RC_MIN_MAX_QP          0x015C
#define W5_CMD_ENC_SEQ_RC_BIT_RATIO_LAYER_0_3 0x0160
#define W5_CMD_ENC_SEQ_RC_BIT_RATIO_LAYER_4_7 0x0164
#define W5_CMD_ENC_SEQ_RC_INTER_MIN_MAX_QP    0x0168
#define W5_CMD_ENC_SEQ_RC_WEIGHT_PARAM        0x016C
#define W5_CMD_ENC_SEQ_ROT_PARAM              0x0170
#define W5_CMD_ENC_SEQ_NUM_UNITS_IN_TICK      0x0174
#define W5_CMD_ENC_SEQ_TIME_SCALE             0x0178
#define W5_CMD_ENC_SEQ_NUM_TICKS_POC_DIFF_ONE 0x017C
#define W5_CMD_ENC_SEQ_CUSTOM_MD_PU04         0x0184
#define W5_CMD_ENC_SEQ_CUSTOM_MD_PU08         0x0188
#define W5_CMD_ENC_SEQ_CUSTOM_MD_PU16         0x018C
#define W5_CMD_ENC_SEQ_CUSTOM_MD_PU32         0x0190
#define W5_CMD_ENC_SEQ_CUSTOM_MD_CU08         0x0194
#define W5_CMD_ENC_SEQ_CUSTOM_MD_CU16         0x0198
#define W5_CMD_ENC_SEQ_CUSTOM_MD_CU32         0x019C
#define W5_CMD_ENC_SEQ_NR_PARAM               0x01A0
#define W5_CMD_ENC_SEQ_NR_WEIGHT              0x01A4
#define W5_CMD_ENC_SEQ_BG_PARAM               0x01A8
#define W5_CMD_ENC_SEQ_CUSTOM_LAMBDA_ADDR     0x01AC
#define W5_CMD_ENC_SEQ_USER_SCALING_LIST_ADDR 0x01B0

#define W5_CMD_ENC_CUSTOM_GOP_PARAM       0x011C
#define W5_CMD_ENC_CUSTOM_GOP_PIC_PARAM_0 0x0120

#define W5_CMD_ENC_VCORE_INFO 0x0194

#define W5_CMD_ENC_BS_START_ADDR               0x0118
#define W5_CMD_ENC_BS_SIZE                     0x011C
#define W5_CMD_ENC_PIC_USE_SEC_AXI             0x0124
#define W5_CMD_ENC_PIC_REPORT_PARAM            0x0128
#define W5_CMD_ENC_PIC_CUSTOM_MAP_OPTION_PARAM 0x0138
#define W5_CMD_ENC_PIC_CUSTOM_MAP_OPTION_ADDR  0x013C
#define W5_CMD_ENC_PIC_SRC_PIC_IDX             0x0144
#define W5_CMD_ENC_PIC_SRC_ADDR_Y              0x0148
#define W5_CMD_ENC_PIC_SRC_ADDR_U              0x014C
#define W5_CMD_ENC_PIC_SRC_ADDR_V              0x0150
#define W5_CMD_ENC_PIC_SRC_STRIDE              0x0154
#define W5_CMD_ENC_PIC_SRC_FORMAT              0x0158
#define W5_CMD_ENC_PIC_CODE_OPTION             0x0164
#define W5_CMD_ENC_PIC_PIC_PARAM               0x0168
#define W5_CMD_ENC_PIC_LONGTERM_PIC            0x016C
#define W5_CMD_ENC_PIC_WP_PIXEL_SIGMA_Y        0x0170
#define W5_CMD_ENC_PIC_WP_PIXEL_SIGMA_C        0x0174
#define W5_CMD_ENC_PIC_WP_PIXEL_MEAN_Y         0x0178
#define W5_CMD_ENC_PIC_WP_PIXEL_MEAN_C         0x017C
#define W5_CMD_ENC_PIC_PREFIX_SEI_NAL_ADDR     0x0180
#define W5_CMD_ENC_PIC_PREFIX_SEI_INFO         0x0184

#define W5_RET_ENC_NUM_REQUIRED_FB       0x011C
#define W5_RET_ENC_MIN_SRC_BUF_NUM       0x0120
#define W5_RET_ENC_PIC_TYPE              0x0124
#define W5_RET_ENC_PIC_POC               0x0128
#define W5_RET_ENC_PIC_IDX               0x012C
#define W5_RET_ENC_PIC_SLICE_NUM         0x0130
#define W5_RET_ENC_PIC_SKIP              0x0134
#define W5_RET_ENC_PIC_NUM_INTRA         0x0138
#define W5_RET_ENC_PIC_NUM_MERGE         0x013C
#define W5_RET_ENC_PIC_NUM_SKIP          0x0144
#define W5_RET_ENC_PIC_AVG_CTU_QP        0x0148
#define W5_RET_ENC_PIC_BYTE              0x014C
#define W5_RET_ENC_GOP_PIC_IDX           0x0150
#define W5_RET_ENC_USED_SRC_IDX          0x0154
#define W5_RET_ENC_PIC_NUM               0x0158
#define W5_RET_ENC_VCL_NUT               0x015C
#define W5_RET_ENC_PIC_DIST_LOW          0x0164
#define W5_RET_ENC_PIC_DIST_HIGH         0x0168
#define W5_RET_ENC_PIC_MAX_LATENCY_PICS  0x016C
#define W5_RET_ENC_SVC_LAYER             0x0170
#define W5_RET_ENC_SRC_BUF_FLAG          0x018C
#define W5_RET_VLC_BUF_SIZE              0x01B0
#define W5_RET_PARAM_BUF_SIZE            0x01B4
#define W5_RET_ENC_HOST_CMD_TICK         0x01B8
#define W5_RET_ENC_PREPARE_START_TICK    0x01BC
#define W5_RET_ENC_PREPARE_END_TICK      0x01C0
#define W5_RET_ENC_PROCESSING_START_TICK 0x01C4
#define W5_RET_ENC_PROCESSING_END_TICK   0x01C8
#define W5_RET_ENC_ENCODING_START_TICK   0x01CC
#define W5_RET_ENC_ENCODING_END_TICK     0x01D0
#define W5_RET_ENC_WARN_INFO             0x01D4
#define W5_RET_ENC_ERR_INFO              0x01D8
#define W5_RET_ENC_ENCODING_SUCCESS      0x01DC
#define W5_RET_ENC_RD_PTR                0x0114
#define W5_RET_ENC_WR_PTR                0x0118
#define W5_CMD_ENC_REASON_SEL            0x011C
#define W5_ENC_PIC_SUB_FRAME_SYNC_IF     0x0300

#define RET_QUERY_BW_PRP_AXI_READ   0x0118
#define RET_QUERY_BW_PRP_AXI_WRITE  0x011C
#define RET_QUERY_BW_FBD_Y_AXI_READ 0x0120
#define RET_QUERY_BW_FBC_Y_AXI_WRITE 0x0124
#define RET_QUERY_BW_FBD_C_AXI_READ 0x0128
#define RET_QUERY_BW_FBC_C_AXI_WRITE 0x012C
#define RET_QUERY_BW_PRI_AXI_READ   0x0130
#define RET_QUERY_BW_PRI_AXI_WRITE  0x0134
#define RET_QUERY_BW_SEC_AXI_READ   0x0138
#define RET_QUERY_BW_SEC_AXI_WRITE  0x013C
#define RET_QUERY_BW_PROC_AXI_READ  0x0140
#define RET_QUERY_BW_PROC_AXI_WRITE 0x0144

#define RET_QUERY_DEC_VLC_BUF_BASE 0x011C
#define RET_QUERY_DEC_VLC_BUF_SIZE 0x0120

#define SEQ_CHANGE_ENABLE_ALL_HEVC 0xD0020
#define SEQ_CHANGE_ENABLE_ALL_AVC  0xD0000
#define SEQ_CHANGE_ENABLE_ALL_VP9  0xF0020
#define SEQ_CHANGE_INTER_RES_CHANGE (1 << 17)

#define HEVC_MAX_SUB_LAYER_ID 6
#define AVS2_MAX_SUB_LAYER_ID 7

#define INIT_SEQ_NORMAL      0x01
#define INIT_SEQ_W_THUMBNAIL 0x11

#define DEC_PIC_NORMAL      0x00
#define DEC_PIC_W_THUMBNAIL 0x10
#define SKIP_NON_IRAP       0x11
#define SKIP_NON_REF_PIC    0x13
#define SKIP_TEMPORAL_LAYER 0x14

#define BSOPTION_ENABLE_EXPLICIT_END (1 << 0)

#define WTL_RIGHT_JUSTIFIED 0
#define WTL_LEFT_JUSTIFIED  1
#define WTL_PIXEL_8BIT      0
#define WTL_PIXEL_16BIT     1
#define WTL_PIXEL_32BIT     2

#define DECODED_IDX_FLAG_SKIP (-2)

#define PACKED_YUYV 1
#define PACKED_YVYU 2
#define PACKED_UYVY 3
#define PACKED_VYUY 4

#define MAX_NUM_TEMPORAL_LAYER 7
#define MAX_GOP_NUM            8

#define VPU_ALIGN2(_x)    (((_x) + 0x01) & ~0x01)
#define VPU_ALIGN4(_x)    (((_x) + 0x03) & ~0x03)
#define VPU_ALIGN8(_x)    (((_x) + 0x07) & ~0x07)
#define VPU_ALIGN16(_x)   (((_x) + 0x0f) & ~0x0f)
#define VPU_ALIGN32(_x)   (((_x) + 0x1f) & ~0x1f)
#define VPU_ALIGN64(_x)   (((_x) + 0x3f) & ~0x3f)
#define VPU_ALIGN256(_x)  (((_x) + 0xff) & ~0xff)
#define VPU_ALIGN4096(_x) (((_x) + 0xfff) & ~0xfff)

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_WAVE5;

uint32 Wave5VpuIsInit(uint32 coreIdx)
{
    uint32 pc;

    pc = (uint32)VpuReadReg(coreIdx, W5_VCPU_CUR_PC);

    return pc;
}

int32 Wave5VpuIsBusy(uint32 coreIdx)
{
    return VpuReadReg(coreIdx, W5_VPU_BUSY_STATUS);
}

inline int32 WaveVpuGetProductId(uint32 coreIdx)
{
    return PRODUCT_ID_521;
}

void Wave5BitIssueCommand(CodecInst *instance, uint32 cmd)
{
    uint32 instanceIndex = 0;
    uint32 codecMode = 0;
    uint32 coreIdx;

    if (instance == NULL)
        return;

    instanceIndex = instance->instIndex;
    codecMode = instance->codecMode;
    coreIdx = instance->coreIdx;

    VpuWriteReg(coreIdx, W5_CMD_INSTANCE_INFO, (codecMode << 16) | (instanceIndex & 0xffff));
    VpuWriteReg(coreIdx, W5_VPU_BUSY_STATUS, 1);
    VpuWriteReg(coreIdx, W5_COMMAND, cmd);

    if (instance->logEnFlag)
        codec3_log(coreIdx, cmd, 1);

    VpuWriteReg(coreIdx, W5_VPU_HOST_INT_REQ, 1);
}

static RetType SendQuery(CodecInst *instance, QUERY_OPT queryOpt)
{
    int iVar1;
    u32 uVar2;

    codec3_write_register(instance->coreIdx,0x104,queryOpt);
    codec3_write_register(instance->coreIdx,0x70,1);
    Wave5BitIssueCommand(instance,0x4000);
    iVar1 = codec3_wait_vpu_busy(instance->coreIdx,__VPU_BUSY_TIMEOUT,0x70);
    if (iVar1 == -1)
    {
        if (instance->logEnFlag != 0)
        {
            codec3_log(instance->coreIdx,0x4000,2);
        }
        return RETCODE_VPU_RESPONSE_TIMEOUT;
    }
    uVar2 = codec3_read_register(instance->coreIdx,0x108);
    return (u32)(uVar2 == 0);
}

RetType Wave5VpuEncGiveCommand(CodecInst *pInstance, CodecCommand cmd, void *param)
{
    RetType ret = RETCODE_SUCCESS;

    switch (cmd)
    {
        case ENC_SET_SUB_FRAME_SYNC:
        {
            EncSubFrameSyncState *pSubFrameSyncState;

            if (pInstance->productId != PRODUCT_ID_521)
                return RETCODE_UNKNOW_COMMAND;
            if (param == NULL)
                return RETCODE_UNKNOW_PARAM;
            pSubFrameSyncState = (EncSubFrameSyncState *)param;
            VpuWriteReg(pInstance->coreIdx, W5_ENC_PIC_SUB_FRAME_SYNC_IF,
                        ((pSubFrameSyncState->ipuCurFrameIndex) << 2) | ((pSubFrameSyncState->ipuNewFrame & 0x1) << 1)
                            | (pSubFrameSyncState->ipuEndOfRow & 0x1));
        }
        break;
        default:
            ret = RETCODE_NOT_SUPPORTED_FEATURE;
            break;
    }

    return ret;
}

static RetType SetupWave5Properties(uint32 coreIdx)
{
    VpuAttr *pAttr = &g_VpuCoreAttributes[coreIdx];
    uint32 regVal;
    uchar *str;
    RetType ret = RETCODE_SUCCESS;

    VpuWriteReg(coreIdx, W5_QUERY_OPTION, GET_VPU_INFO);
    VpuWriteReg(coreIdx, W5_VPU_BUSY_STATUS, 1);
    VpuWriteReg(coreIdx, W5_COMMAND, W5_QUERY);
    VpuWriteReg(coreIdx, W5_VPU_HOST_INT_REQ, 1);
    if (codec3_wait_vpu_busy(coreIdx, __VPU_BUSY_TIMEOUT, W5_VPU_BUSY_STATUS) == -1)
    {
        return RETCODE_VPU_RESPONSE_TIMEOUT;
    }

    if (VpuReadReg(coreIdx, W5_RET_SUCCESS) == FALSE)
    {
        ret = RETCODE_QUERY_FAILURE;
    }
    else
    {
        regVal = VpuReadReg(coreIdx, W5_RET_PRODUCT_NAME);
        str = (uchar *)&regVal;
        pAttr->productName[0] = str[3];
        pAttr->productName[1] = str[2];
        pAttr->productName[2] = str[1];
        pAttr->productName[3] = str[0];
        pAttr->productName[4] = 0;

        pAttr->productId = WaveVpuGetProductId(coreIdx);
        pAttr->productVersion = VpuReadReg(coreIdx, W5_RET_PRODUCT_VERSION);
        pAttr->fwVersion = VpuReadReg(coreIdx, W5_RET_FW_VERSION);
        pAttr->customerId = VpuReadReg(coreIdx, W5_RET_CUSTOMER_ID);
        pAttr->hwConfigDef0 = VpuReadReg(coreIdx, W5_RET_STD_DEF0);
        pAttr->hwConfigDef1 = VpuReadReg(coreIdx, W5_RET_STD_DEF1);
        pAttr->hwConfigFeature = VpuReadReg(coreIdx, W5_RET_CONF_FEATURE);
        pAttr->hwConfigDate = VpuReadReg(coreIdx, W5_RET_CONF_DATE);
        pAttr->hwConfigRev = VpuReadReg(coreIdx, W5_RET_CONF_REVISION);
        pAttr->hwConfigType = VpuReadReg(coreIdx, W5_RET_CONF_TYPE);

        pAttr->supportHEVC10bitEnc = (pAttr->hwConfigFeature >> 3) & 1;
        if (pAttr->hwConfigRev > 167455)
            pAttr->supportAVC10bitEnc = (pAttr->hwConfigFeature >> 11) & 1;
        else
            pAttr->supportAVC10bitEnc = pAttr->supportHEVC10bitEnc;

        pAttr->supportGDIHW = TRUE;
        pAttr->supportDecoders = (1 << STD_HEVC);
        if (pAttr->productId == PRODUCT_ID_512)
            pAttr->supportDecoders |= (1 << STD_VP9);
        if (pAttr->productId == PRODUCT_ID_515)
            pAttr->supportDecoders = (1 << STD_HEVC) | (1 << STD_VP9) | (1 << STD_AVS2);
        pAttr->supportEncoders = 0;
        if (pAttr->productId == PRODUCT_ID_521)
        {
            pAttr->supportDecoders |= (1 << STD_AVC);
            pAttr->supportEncoders = (1 << STD_HEVC) | (1 << STD_AVC);
            pAttr->supportBackbone = TRUE;
        }
        if (pAttr->productId == PRODUCT_ID_517)
        {
            pAttr->supportDecoders |= (1 << STD_AVC);
            if ((pAttr->hwConfigDef0 >> 16) & 1)
                pAttr->supportBackbone = TRUE;
        }

        pAttr->supportFBCBWOptimization = (pAttr->hwConfigDef1 >> 15) & 0x01;
        pAttr->supportDualCore = (pAttr->hwConfigDef1 >> 26) & 0x01;
        pAttr->support2AlignScaler = (pAttr->hwConfigDef0 >> 23) & 0x01;
        pAttr->supportNewTimer = (pAttr->hwConfigDef1 >> 27) & 0x01;
        pAttr->supportCommandQueue = TRUE;
        pAttr->supportWTL = TRUE;
        pAttr->support128bitBus = TRUE;
        pAttr->supportThumbnailMode = TRUE;
        pAttr->supportEndianMask = 0xffff000f;
        pAttr->maxNumVcores = 1;
        pAttr->supportTiled2Linear = FALSE;
        pAttr->supportMapTypes = FALSE;
        pAttr->supportBitstreamMode = (1 << BS_MODE_INTERRUPT) | (1 << BS_MODE_PIC_END);
        pAttr->framebufferCacheType = 0;
        pAttr->bitstreamBufferMargin = 0;
        pAttr->numberOfMemProtectRgns = 10;
    }

    return ret;
}

RetType Wave5VpuGetVersion(uint32 coreIdx, uint32 *versionInfo, uint32 *revision)
{
    uint32 regVal;

    VpuWriteReg(coreIdx, W5_QUERY_OPTION, GET_VPU_INFO);
    VpuWriteReg(coreIdx, W5_VPU_BUSY_STATUS, 1);
    VpuWriteReg(coreIdx, W5_COMMAND, W5_QUERY);
    VpuWriteReg(coreIdx, W5_VPU_HOST_INT_REQ, 1);
    if (codec3_wait_vpu_busy(coreIdx, __VPU_BUSY_TIMEOUT, W5_VPU_BUSY_STATUS) == -1)
    {
        VLOG_ERR("Wave5VpuGetVersion timeout\n");
        return RETCODE_VPU_RESPONSE_TIMEOUT;
    }

    if (VpuReadReg(coreIdx, W5_RET_SUCCESS) == FALSE)
    {
        VLOG_ERR("Wave5VpuGetVersion false\n");
        return RETCODE_QUERY_FAILURE;
    }

    regVal = VpuReadReg(coreIdx, W5_RET_FW_VERSION);
    if (versionInfo != NULL)
    {
        *versionInfo = 0;
    }
    if (revision != NULL)
    {
        *revision = regVal;
    }

    return RETCODE_SUCCESS;
}

RetType Wave5VpuInit(uint32 coreIdx, void *firmware, uint32 size)
{
    codec3_info_t *pcVar1;
    u32 uVar2;
    u32 data;
    u32 uVar3;
    void *p0;
    int iVar4;
    RetType RVar5;
    u32 uVar6;
    vpuBuffer_t vb;

    vb.size = coreIdx;
    vb.phys_addr = (unsigned long)firmware;
    vb.base = size;
    pcVar1 = codec3_get_device_info(0);
    uVar2 = codec3_get_vlc_size(g_VencMaxSupportRes.Width,g_VencMaxSupportRes.Height);
    data = codec3_get_cinfo_size(g_VencMaxSupportRes.Width,g_VencMaxSupportRes.Height);
    if (2 < ven_log_filters[0xe].log_level)
    {
        CamOsPrintf("[ven-i][%s] VPU INIT Start!!!\n",ven_log_filters[0xe].tag_str);
    }
    uVar3 = vfs_read(firmware,(void *)(pcVar1->vpu_code_memory).virt_addr,size * 2, (void *)((int)firmware + 0x58));
    if ((uVar3 != size * 2) && (-1 < ven_log_filters[0xe].log_level))
    {
        CamOsPrintf("[ven-e][%s] read fw bin failed.\n",ven_log_filters[0xe].tag_str);
    }
    p0 = (void *)(pcVar1->vpu_code_memory).virt_addr;
    uVar3 = (pcVar1->vpu_code_memory).size;
    if (g_VencMMACB.Flush == NULL)
    {
        CamOsMemFlush(p0,uVar3);
    }
    else
    {
        (*g_VencMMACB.Flush)(p0,uVar3);
    }
    codec3_set_bit_firmware_to_pm(coreIdx,firmware);
    codec3_write_register(coreIdx,0,0);
    uVar3 = 0x100;
    do
    {
        uVar6 = uVar3 + 4;
        codec3_write_register(coreIdx,uVar3,0);
        uVar3 = uVar6;
    } while (uVar6 != 0x200);
    codec3_write_register(coreIdx,0x134,uVar2);
    codec3_write_register(coreIdx,0x138,data);
    codec3_write_register (coreIdx,0x13c, g_VencHwRingBlockOpt.cinfo_block_en << 2 | g_VencHwRingBlockOpt.cinfo_ring_en << 3 | g_VencHwRingBlockOpt.vlc_block_en | g_VencHwRingBlockOpt.vlc_ring_en << 1);
    codec3_write_register(coreIdx,0x148,g_ramlog_vdb.phys_addr);
    codec3_write_register(coreIdx,0x14c,g_ramlog_vdb.size);
    codec3_write_register(coreIdx,0x150,g_devshm_vdb.phys_addr);
    codec3_write_register(coreIdx,0x160,g_venc_clock_2ndpu / 100000);
    codec3_write_register (coreIdx,0x60,((pcVar1->vpu_code_memory).size & 0x1fffff) >> 0xc | 0x80000800);
    codec3_write_register(coreIdx,100,0);
    codec3_write_register(coreIdx,0x68,(pcVar1->vpu_code_memory).phys_addr);
    codec3_write_register(coreIdx,0x110,(pcVar1->vpu_code_memory).phys_addr);
    codec3_write_register(coreIdx,0x114,(pcVar1->vpu_code_memory).size);
    codec3_write_register(coreIdx,0x118,0);
    codec3_write_register(coreIdx,0x11c,(pcVar1->vpu_temp_memory).phys_addr);
    codec3_write_register(coreIdx,0x120,(pcVar1->vpu_temp_memory).size);
    codec3_write_register(coreIdx,0x130,0xffff);
    if (g_hw_uart_enable == 0)
    {
        uVar2 = 0;
    }
    else
    {
        uVar2 = 0x70000;
    }
    codec3_write_register(coreIdx,300,uVar2);
    codec3_write_register(coreIdx,0x48,0xbd40);
    uVar2 = codec3_read_register(coreIdx,0x98);
    if ((int)(uVar2 << 0xf) < 0)
    {
        codec3_fio_write_register(coreIdx,0xfe0c,0);
    }
    iVar4 = codec3_get_sram_memory(coreIdx,&vb);
    if (iVar4 < 0)
    {
        RVar5 = RETCODE_INSUFFICIENT_RESOURCE;
    }
    else
    {
        codec3_write_register(coreIdx,0x124,vb.phys_addr);
        codec3_write_register(coreIdx,0x128,vb.size);
        codec3_write_register(coreIdx,0x70,1);
        codec3_write_register(coreIdx,0x100,1);
        codec3_write_register(coreIdx,0x6c,1);
        iVar4 = codec3_wait_vpu_busy(coreIdx,__VPU_BUSY_TIMEOUT,0x70);
        if (iVar4 == -1)
        {
            if (-1 < ven_log_filters[0xe].log_level)
            {
                CamOsPrintf("[ven-e][%s] VPU init(W5_VPU_REMAP_CORE_START) timeout\n", ven_log_filters[0xe].tag_str);
            }
            RVar5 = RETCODE_VPU_RESPONSE_TIMEOUT;
        }
        else
        {
            uVar2 = codec3_read_register(coreIdx,0x108);
            if (uVar2 == 0)
            {
                uVar2 = codec3_read_register(coreIdx,0x10c);
                if (-1 < ven_log_filters[0xe].log_level)
                {
                    CamOsPrintf("[ven-e][%s] VPU init(W5_RET_SUCCESS) failed(%d) REASON CODE(%08x)\n", ven_log_filters[0xe].tag_str,0,uVar2);
                }
                RVar5 = RETCODE_FAILURE;
            }
            else
            {
                RVar5 = SetupWave5Properties(coreIdx);
            }
        }
    }
    return RVar5;
}

RetType Wave5VpuBuildUpDecParam(CodecInst *instance, DecOpenInfo *param)
{
    int iVar1;
    u32 uVar2;
    RetType RVar3;
    unsigned long uVar4;
    u32 uVar5;
    unsigned long uVar6;
    uint32 uVar7;
    unsigned long uVar8;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar9;
    vpuBuffer_t *vb_00;
    unsigned long *puVar10;
    vpuBuffer_t vb;
    paVar9 = instance->CodecInfo;
    iVar1 = instance->coreIdx;
    (paVar9->encInfo).frameBufPool[7].sourceLBurstEn = 0x11c;
    (paVar9->encInfo).frameBufPool[7].format = 0x11c;
    (paVar9->encInfo).frameBufPool[8].bufY = 0x17c;
    (paVar9->encInfo).frameBufPool[8].bufCb = 4;
    (paVar9->encInfo).frameBufPool[8].bufCr = 0x70;
    if ((1 << (param->bitstreamFormat & 0xff) & g_VpuCoreAttributes[iVar1].supportDecoders) == 0)
    {
LAB_0006a798:
        return RETCODE_NOT_SUPPORTED_FEATURE;
    }
    switch(param->bitstreamFormat)
    {
        case STD_AVC:
        uVar5 = 0xd0000;
        break;
        default:
        goto LAB_0006a798;
        case STD_HEVC:
        case STD_AVS2:
        case STD_SVAC:
        uVar5 = 0xd0020;
        break;
        case STD_VP9:
        uVar5 = 0xf0020;
    }
    (paVar9->decInfo).seqChangeMask = uVar5;
    vb_00 = &(paVar9->decInfo).vbWork;
    puVar10 = &(paVar9->decInfo).vbWork.phys_addr;
    if ((param->vbWork).size != 0)
    {
        uVar4 = (param->vbWork).phys_addr;
        uVar6 = (param->vbWork).base;
        uVar8 = (param->vbWork).virt_addr;
        vb_00->size = (param->vbWork).size;
        (paVar9->decInfo).vbWork.phys_addr = uVar4;
        (paVar9->decInfo).vbWork.base = uVar6;
        (paVar9->decInfo).vbWork.virt_addr = uVar8;
        (paVar9->decInfo).workBufferAllocExt = 1;
        codec3_attach_dma_memory(instance->coreIdx,&param->vbWork);
        goto LAB_0006a680;
    }
    iVar1 = instance->productId;
    if ((iVar1 == 2) || (iVar1 == 4))
    {
        uVar7 = 0x200000;
LAB_0006a636:
        (paVar9->decInfo).vbWork.size = uVar7;
    }
    else if ((iVar1 == 6) || (iVar1 == 7))
    {
        uVar7 = 0x180000;
        goto LAB_0006a636;
    }
    (paVar9->decInfo).workBufferAllocExt = 0;
    if (3 < ven_log_filters[0xe].log_level)
    {
        CamOsPrintf("[ven-d][%s] ALLOC MEM - WORK\n",ven_log_filters[0xe].tag_str);
    }
    iVar1 = codec3_allocate_dma_memory(NULL,instance->coreIdx,vb_00,"venc_work");
    if (iVar1 < 0)
    {
        (paVar9->decInfo).vbWork.base = 0;
        *puVar10 = 0;
        (paVar9->decInfo).vbWork.size = 0;
        (paVar9->decInfo).vbWork.virt_addr = 0;
        return RETCODE_INSUFFICIENT_RESOURCE;
    }
LAB_0006a680:
    codec3_write_register(instance->coreIdx,0x194,1);
    codec3_write_register(instance->coreIdx,0x13c,3);
    codec3_get_common_memory(instance->coreIdx,&vb);
    (paVar9->decInfo).vbTemp.phys_addr = vb.phys_addr + 0x80000;
    (paVar9->decInfo).vbTemp.size = 0x10000;
    codec3_clear_memory(instance->coreIdx,*puVar10,(paVar9->decInfo).vbWork.size,0,0);
    codec3_write_register(instance->coreIdx,0x114,*puVar10);
    codec3_write_register(instance->coreIdx,0x118,(paVar9->decInfo).vbWork.size);
    codec3_write_register(instance->coreIdx,0x11c,(paVar9->encInfo).frameBufPool[7].sequenceNo);
    codec3_write_register(instance->coreIdx,0x120,(paVar9->encInfo).mapCfg.xy2axiChrMap[0x1f]);
    uVar2 = codec3_convert_endian(instance->coreIdx,param->streamEndian);
    codec3_write_register(instance->coreIdx,0x124,~uVar2 & 0xf);
    codec3_write_register(instance->coreIdx,0x70,1);
    codec3_write_register(instance->coreIdx,0x108,0);
    Wave5BitIssueCommand(instance,8);
    iVar1 = codec3_wait_vpu_busy(instance->coreIdx,__VPU_BUSY_TIMEOUT,0x70);
    if (iVar1 == -1)
    {
        if (instance->logEnFlag != 0)
        {
            codec3_log(instance->coreIdx,8,2);
        }
        codec3_free_dma_memory(NULL,instance->coreIdx,vb_00);
        RVar3 = RETCODE_VPU_RESPONSE_TIMEOUT;
    }
    else
    {
        uVar2 = codec3_read_register(instance->coreIdx,0x108);
        if (uVar2 == 0)
        {
            codec3_free_dma_memory(NULL,instance->coreIdx,vb_00);
        }
        RVar3 = (RetType)(uVar2 == 0);
        uVar2 = codec3_read_register(instance->coreIdx,0x1044);
        (paVar9->decInfo).productCode = uVar2;
    }
    return RVar3;
}

RetType Wave5VpuDecInitSeq(CodecInst *instance)
{
    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar2;
    u32 uVar3;
    u32 uVar4;
    if (instance != NULL)
    {
        paVar2 = instance->CodecInfo;
        uVar4 = ((paVar2->decInfo).thumbnailMode == 0) ? 1 : 0x11;
        if ((paVar2->encInfo).inBusyFlagAddr == 0)
        {
            uVar3 = ((paVar2->decInfo).seqInitEscFlag == 1);
        }
        else
        {
            if ((paVar2->encInfo).inBusyFlagAddr != 2)
                return RETCODE_UNKNOW_PARAM;
            uVar3 = 1;
        }
        if ((paVar2->encInfo).frameBufPool[7].height == 1)
            uVar3 = 3;
        codec3_write_register(instance->coreIdx,0x118,(paVar2->encInfo).frameBufPool[7].stride);
        codec3_write_register(instance->coreIdx,0x11c,(paVar2->encInfo).frameBufPool[7].mapType);
        codec3_write_register(instance->coreIdx,0x120,uVar3 | 0x80000000);
        codec3_write_register(instance->coreIdx,0x104,uVar4);
        codec3_write_register(instance->coreIdx,300,(paVar2->decInfo).userDataEnFlag);
        Wave5BitIssueCommand(instance,0x40);
        if (codec3_wait_vpu_busy(instance->coreIdx,__VPU_BUSY_TIMEOUT,0x70) == -1)
        {
            if (instance->logEnFlag != 0)
                codec3_log(instance->coreIdx,0x40,2);
        }
        else
        {
            uVar4 = codec3_read_register(instance->coreIdx,0x1e0);
            (paVar2->decInfo).instanceQueueCount = (uVar4 & 0xffffff) >> 0x10;
            (paVar2->decInfo).reportQueueCount = uVar4 & 0xffff;
            uVar4 = codec3_read_register(instance->coreIdx,0x108);
            if (uVar4 != 0)
                return RETCODE_SUCCESS;
            uVar4 = codec3_read_register(instance->coreIdx,0x10c);
            if (uVar4 == 1)
                return RETCODE_QUEUEING_FAILURE;
            if (-1 < ven_log_filters[0xe].log_level)
                CamOsPrintf("[ven-e][%s] FAIL_REASON = 0x%x\n", ven_log_filters[0xe].tag_str, uVar4);
            if (uVar4 == 0x40)
                return RETCODE_MEMORY_ACCESS_VIOLATION;
            if (uVar4 != 0x20000)
            {
                if (uVar4 == 0x10000)
                    return RETCODE_VLC_BUF_FULL;
                if (uVar4 == 0x200000)
                    return RETCODE_ERROR_FW_FATAL;
                return RETCODE_FAILURE;
            }
        }
        return RETCODE_VPU_RESPONSE_TIMEOUT;
    }
    return RETCODE_UNKNOW_PARAM;
}

static void GetDecSequenceResult(CodecInst *instance, DecInitParam *info)
{
    PhyAddr PVar1;
    u32 uVar2;
    u32 uVar3;
    u32 uVar4;
    int32 iVar6;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar8;
    paVar8 = instance->CodecInfo;
    PVar1 = ProductVpuDecGetRdPtr(instance);
    info->rdPtr = PVar1;
    (paVar8->encInfo).frameBufPool[7].stride = PVar1;
    uVar2 = codec3_read_register(instance->coreIdx,0x17c);
    (paVar8->encInfo).frameBufPool[7].size = uVar2;
    uVar2 = codec3_read_register(instance->coreIdx,0x14c);
    info->picWidth = uVar2 >> 0x10;
    info->picHeight = uVar2 & 0xffff;
    uVar2 = codec3_read_register(instance->coreIdx,0x138);
    info->minFrameBufferCount = uVar2;
    uVar2 = codec3_read_register(instance->coreIdx,0x13c);
    info->frameBufDelay = uVar2;
    uVar2 = codec3_read_register(instance->coreIdx,0x154);
    uVar3 = codec3_read_register(instance->coreIdx,0x150);
    (info->picCropRect).left = uVar2 >> 0x10;
    (info->picCropRect).right = info->picWidth - (uVar2 & 0xffff);
    (info->picCropRect).top = uVar3 >> 0x10;
    (info->picCropRect).bottom = info->picHeight - (uVar3 & 0xffff);
    uVar2 = codec3_read_register(instance->coreIdx,0x120);
    info->level = uVar2 & 0xff;
    info->profile = (uVar2 & 0x1fffffff) >> 0x18;
    info->tier = (uVar2 & 0x3fffffff) >> 0x1d;
    if (instance->codecMode == 2)
    {
        info->constraint_set_flag[0] = (uVar2 & 0x1ffff) >> 0x10;
        info->constraint_set_flag[1] = (uVar2 & 0x3ffff) >> 0x11;
        info->constraint_set_flag[2] = (uVar2 & 0x7ffff) >> 0x12;
        info->constraint_set_flag[3] = (uVar2 & 0xfffff) >> 0x13;
    }
    uVar3 = codec3_read_register(instance->coreIdx,0x130);
    info->fRateNumerator = uVar3;
    uVar3 = codec3_read_register(instance->coreIdx,0x134);
    info->fRateDenominator = uVar3;
    uVar3 = codec3_read_register(instance->coreIdx,0x124);
    info->lumaBitdepth = uVar3 & 0xf;
    info->chromaBitdepth = (uVar3 & 0xff) >> 4;
    uVar4 = (uVar3 & 0xffffff) >> 0x10;
    info->chromaFormatIDC = (uVar3 & 0xfff) >> 8;
    info->aspectRateInfo = uVar4;
    info->isExtSAR = (u32)(uVar4 == 0xff);
    if (uVar4 == 0xff)
    {
        uVar3 = codec3_read_register(instance->coreIdx,0x128);
        info->aspectRateInfo = uVar3;
    }
    uVar3 = codec3_read_register(instance->coreIdx,300);
    info->bitRate = uVar3;
    uVar3 = codec3_read_register(instance->coreIdx,0x140);
    info->maxSubLayers = (uVar3 & 0xffff) >> 8;
    if (instance->codecMode == 0)
    {
        if (info->profile == 0)
        {
            uVar3 = uVar2 >> 0xc;
            if ((uVar3 & 6) == 6)
            {
            LAB_000732b4:
                iVar6 = 1;
            }
            else if (!(uVar3 & 0x4))
            {
                if (!(uVar3 & 0x8))
                    goto LAB_000732b4;
                iVar6 = 3;
            }
            else
                iVar6 = 2;
            info->profile = iVar6;
        }
        if (((uVar2 & 0x800) != 0) && ((uVar2 & 0x400) == 0))
            goto LAB_000732c2;
    LAB_0007332a:
        iVar6 = 1;
    }
    else
    {
        if (instance->codecMode == 0x18)
        {
            info->outputBitDepth = (info->lumaBitdepth != 10) ? 8 : (uVar2 >> 0x1e == 2) ? 10 : 8;
            if (!(uVar2 & 0x800))
                goto LAB_0007332a;
        }
        else if (instance->codecMode != 2)
            goto LAB_000732c6;
    LAB_000732c2:
        iVar6 = 0;
    }
    info->interlace = iVar6;
LAB_000732c6:
    uVar2 = codec3_read_register(instance->coreIdx,0x1b0);
    info->vlcBufSize = uVar2;
    uVar2 = codec3_read_register(instance->coreIdx,0x1b4);
    info->paramBufSize = uVar2;
    (paVar8->decInfo).vlcBufSize = info->vlcBufSize;
    (paVar8->decInfo).paramBufSize = info->paramBufSize;
}

RetType Wave5VpuDecGetSeqInfo(CodecInst *instance, DecInitParam *info)
{
    u32 uVar2;
    u32 uVar3;
    u32 uVar4;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar5;
    paVar5 = instance->CodecInfo;
    codec3_write_register(instance->coreIdx,0x114,(paVar5->decInfo).userDataBufAddr);
    codec3_write_register(instance->coreIdx,0x118,(paVar5->decInfo).userDataBufferSize);
    codec3_write_register(instance->coreIdx,0x11c,0);
    if (SendQuery(instance,GET_RESULT) == RETCODE_SUCCESS)
    {
        if (instance->logEnFlag != 0)
            codec3_log(instance->coreIdx,0x40,0);
        uVar2 = codec3_read_register(instance->coreIdx,0x1e0);
        (paVar5->decInfo).instanceQueueCount = (uVar2 & 0xffffff) >> 0x10;
        (paVar5->decInfo).reportQueueCount = uVar2 & 0xffff;
        uVar2 = codec3_read_register(instance->coreIdx,0x1dc);
        if (uVar2 != 1)
        {
            uVar3 = codec3_read_register(instance->coreIdx,0x1d8);
            info->seqInitErrReason = uVar3;
        }
        else
        {
            uVar3 = codec3_read_register(instance->coreIdx,0x1d4);
            info->warnInfo = uVar3;
        }
        info->userDataNum = 0;
        info->userDataSize = 0;
        info->userDataBufFull = 0;
        uVar3 = codec3_read_register(instance->coreIdx,0x148);
        info->userDataHeader = uVar3;
        if (uVar3 != 0)
        {
            for (uVar4 = 0; uVar4 < 0x20; uVar4++)
            {
                if (uVar4 == 1)
                {
                    if ((uVar3 & 2) != 0)
                        info->userDataBufFull = 1;
                }
                else if ((1 << (uVar4 & 0xff) & uVar3) != 0)
                    info->userDataNum = info->userDataNum + 1;
            }
            info->userDataSize = (paVar5->decInfo).userDataBufferSize;
        }
        codec3_read_register(instance->coreIdx,0x1fc);
        if (instance->codecMode == 0x20)
        {
            uVar3 = codec3_read_register(instance->coreIdx,0x140);
            info->spatialSvcEnable = (uVar3 & 0x1ffff) >> 0x10;
            info->spatialSvcMode = (uVar3 & 0x3ffff) >> 0x11;
            GetDecSequenceResult(instance,info);
            return (uVar2 != 1);
        }
        GetDecSequenceResult(instance,info);
        return (uVar2 != 1);
    }
    uVar2 = codec3_read_register(instance->coreIdx,0x10c);
    if (uVar2 == 1)
        return RETCODE_QUERY_FAILURE;
    if (-1 < ven_log_filters[0xe].log_level)
        CamOsPrintf("[ven-e][%s] FAIL_REASON = 0x%x\n", ven_log_filters[0xe].tag_str, uVar2);
    if (uVar2 == 0x800)
        return RETCODE_REPORT_NOT_READY;
    if (uVar2 == 0x40)
        return RETCODE_MEMORY_ACCESS_VIOLATION;
    if (uVar2 == 0x20000)
        return RETCODE_VPU_RESPONSE_TIMEOUT;
    if (uVar2 == 0x10000)
        return RETCODE_VLC_BUF_FULL;
    if (uVar2 == 0x200000)
        return RETCODE_ERROR_FW_FATAL;
    return RETCODE_QUERY_FAILURE;
}

RetType Wave5VpuDecRegisterFramebuffer(CodecInst *inst, FrameBuffer_t *fbArr, TiledMapType mapType, uint32 count)
{
    static const u8 au8Tbl131[] = {0, 1, 0, 1};
    static const u8 au8Tbl132[] = {1, 1, 2, 2};
    int32 iVar1;
    u32 uVar2;
    u32 uVar3;
    PhyAddr PVar4;
    int iVar5;
    PhyAddr PVar6;
    u32 uVar7;
    FormatFrmBuffer FVar8;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar9;
    uint32 height;
    uint32 width;
    unsigned long coreIdx;
    FrameBuffer_t *pFVar10;
    vpuBuffer_t *pvVar11;
    int iVar12;
    int iVar13;
    int iVar14;
    uint32 uVar15;
    u32 *puVar16;
    uint32 *puVar17;
    uint32 local_6c;
    int local_68;
    uint32 local_64;
    u32 *local_60;
    int local_5c;
    u32 local_50;
    vpuBuffer_t vbBuffer;
    paVar9 = inst->CodecInfo;
    uVar2 = inst->codecMode;
    PVar6 = (paVar9->encInfo).frameBufPool[0].bufY;
    coreIdx = inst->coreIdx;
    PVar4 = (paVar9->encInfo).streamReadAddrReg;
    uVar7 = (paVar9->decInfo).openInfo.cbcrInterleave;
    width = (paVar9->encInfo).frameBufPool[0].bufYBot;
    height = (paVar9->encInfo).frameBufPool[0].bufCbBot;
    if (uVar2 == 0x20)
    {
        if (mapType == COMPRESSED_FRAME_MAP_SVAC_SVC_BL)
        {
            width = (int)width >> 1;
            height = (int)height >> 1;
            uVar7 = 0;
            local_6c = count;
        }
        else
        {
            if (mapType < COMPRESSED_FRAME_MAP) goto LAB_0006aeba;
            uVar7 = 0;
            local_6c = 0;
        }
LAB_0006ab60:
        vbBuffer.phys_addr = 0;
        if ((((uVar2 & 0xfffffffd) == 0) || (uVar2 == 0x18)) || (uVar2 == 0x16))
        {
            vbBuffer.size = (uVar7 + 0xfff & 0xfffff000) + 0x1000;
            if (3 < ven_log_filters[0xe].log_level)
            {
                CamOsPrintf("[ven-d][%s] ALLOC MEM - MV\n",ven_log_filters[0xe].tag_str);
            }
            pvVar11 = (paVar9->decInfo).vpuBufMV;
            for (uVar15 = 0; uVar15 != count; uVar15 = uVar15 + 1)
            {
                if (pvVar11->size == 0)
                {
                    iVar14 = codec3_allocate_dma_memory(NULL,inst->coreIdx,&vbBuffer,"venc_mv");
                    if (iVar14 < 0)
                    {
                        return RETCODE_INSUFFICIENT_RESOURCE;
                    }
                    pvVar11->size = vbBuffer.size;
                    pvVar11->phys_addr = vbBuffer.phys_addr;
                    pvVar11->base = vbBuffer.base;
                    pvVar11->virt_addr = vbBuffer.virt_addr;
                }
                pvVar11 = pvVar11 + 1;
            }
        }
        if ((paVar9->decInfo).productCode == 0x521d)
        {
            iVar14 = (paVar9->decInfo).InitParam.lumaBitdepth;
            if (iVar14 < 9)
            {
                uVar7 = 0x200;
            }
            else
            {
                uVar7 = 0x100;
            }
            uVar7 = ((u32)(0x4000) / (u32)(uVar7));
            if (iVar14 < 9)
            {
                uVar2 = 1;
            }
            else
            {
                uVar2 = 2;
            }
            uVar7 = ((u32)(uVar7) / (u32)(uVar2));
            uVar7 = (((width + 0xf & 0xfffffff0) + 0x40f & 0xfffffc03) >> 3) * (((-uVar7 & uVar7 + (height + 0xf & 0xfffffff0) + 3) + 0x1f & 0xffffffe0) >> 2);
        }
        else
        {
            iVar14 = inst->codecMode;
            if (iVar14 == 0x16)
            {
                uVar7 = (width + 0x3f & 0xffffffc0) + 0xff & 0xffffff00;
                uVar2 = height + 0x3f & 0xffffffc0;
            }
            else
            {
                if (iVar14 < 0x17)
                {
                    if ((iVar14 != 0) && (iVar14 != 2))
                    {
                        return RETCODE_NOT_SUPPORTED_FEATURE;
                    }
                }
                else if (iVar14 != 0x18)
                {
                    if (iVar14 != 0x20)
                    {
                        return RETCODE_NOT_SUPPORTED_FEATURE;
                    }
                    uVar7 = (width + 0x7f & 0xffffff80) + 0xff & 0xffffff00;
                    uVar2 = height + 0x7f & 0xffffff80;
                    goto LAB_0006aca0;
                }
                uVar7 = width + 0xff & 0xffffff00;
                uVar2 = height + 0xf & 0xfffffff0;
            }
LAB_0006aca0:
            uVar7 = uVar7 * uVar2 >> 5;
        }
        vbBuffer.phys_addr = 0;
        vbBuffer.size = (uVar7 + 0xfff & 0xfffff000) + 0x1000;
        if (3 < ven_log_filters[0xe].log_level)
        {
            CamOsPrintf("[ven-d][%s] ALLOC MEM - FBC Y TBL\n",ven_log_filters[0xe].tag_str);
        }
        for (uVar15 = 0; uVar15 != count; uVar15 = uVar15 + 1)
        {
            iVar14 = uVar15 * 0x10 + 0x1b70;
            puVar17 = (uint32 *)((int)paVar9 + iVar14 + local_6c * 0x10);
            if (*(int *)((int)paVar9 + iVar14 + local_6c * 0x10) == 0)
            {
                iVar14 = codec3_allocate_dma_memory(NULL,inst->coreIdx,&vbBuffer,"venc_fbcty");
                if (iVar14 < 0)
                {
                    return RETCODE_INSUFFICIENT_RESOURCE;
                }
                *puVar17 = vbBuffer.size;
                puVar17[1] = vbBuffer.phys_addr;
                puVar17[2] = vbBuffer.base;
                puVar17[3] = vbBuffer.virt_addr;
            }
        }
        if ((paVar9->decInfo).productCode == 0x521d)
        {
            iVar14 = (paVar9->decInfo).InitParam.chromaBitdepth;
            if (iVar14 < 9)
            {
                uVar7 = 0x200;
            }
            else
            {
                uVar7 = 0x100;
            }
            uVar7 = ((u32)(0x4000) / (u32)(uVar7));
            if (iVar14 < 9)
            {
                uVar2 = 1;
            }
            else
            {
                uVar2 = 2;
            }
            uVar7 = ((u32)(uVar7) / (u32)(uVar2));
            uVar7 = (((((width + 0xf & 0xfffffff0) >> 1) + 0xf & 0xfffffff0) + 0x40f & 0xfffffc03) >> 3) * (((-uVar7 & uVar7 + (height + 0xf & 0xfffffff0) + 3) + 0x1f & 0xffffffe0) >> 2);
        }
        else
        {
            iVar14 = inst->codecMode;
            if (iVar14 == 0x16)
            {
LAB_0006adb0:
                uVar7 = width + 0x3f & 0xffffffc0;
                uVar2 = height + 0x3f & 0xffffffc0;
            }
            else
            {
                if (iVar14 < 0x17)
                {
                    if ((iVar14 != 0) && (iVar14 != 2))
                    {
                        return RETCODE_NOT_SUPPORTED_FEATURE;
                    }
                }
                else if (iVar14 != 0x18)
                {
                    if (iVar14 != 0x20)
                    {
                        return RETCODE_NOT_SUPPORTED_FEATURE;
                    }
                    goto LAB_0006adb0;
                }
                uVar2 = height + 0xf & 0xfffffff0;
                uVar7 = width;
            }
            uVar7 = ((uVar7 >> 1) + 0xff & 0xffffff00) * uVar2 >> 5;
        }
        vbBuffer.phys_addr = 0;
        vbBuffer.size = (uVar7 + 0xfff & 0xfffff000) + 0x1000;
        if (3 < ven_log_filters[0xe].log_level)
        {
            CamOsPrintf("[ven-d][%s] ALLOC MEM - FBC C TBL\n",ven_log_filters[0xe].tag_str);
        }
        for (uVar15 = 0; uVar15 != count; uVar15 = uVar15 + 1)
        {
            iVar14 = uVar15 * 0x10 + 0x1f50;
            puVar17 = (uint32 *)((int)paVar9 + iVar14 + local_6c * 0x10);
            if (*(int *)((int)paVar9 + iVar14 + local_6c * 0x10) == 0)
            {
                iVar14 = codec3_allocate_dma_memory(NULL,inst->coreIdx,&vbBuffer,"venc_fbctc");
                if (iVar14 < 0)
                {
                    return RETCODE_INSUFFICIENT_RESOURCE;
                }
                *puVar17 = vbBuffer.size;
                puVar17[1] = vbBuffer.phys_addr;
                puVar17[2] = vbBuffer.base;
                puVar17[3] = vbBuffer.virt_addr;
            }
        }
        uVar7 = 0;
        vbBuffer.phys_addr = 0;
        vbBuffer.size = (paVar9->decInfo).vlcBufSize * 3 + (paVar9->decInfo).paramBufSize * 4;
        iVar14 = codec3_allocate_dma_memory(NULL,inst->coreIdx,&vbBuffer,"venc_task");
        if (iVar14 < 0)
        {
            return RETCODE_INSUFFICIENT_RESOURCE;
        }
        uVar2 = height | width << 0x10;
        (paVar9->decInfo).vbTask.size = vbBuffer.size;
        (paVar9->decInfo).vbTask.phys_addr = vbBuffer.phys_addr;
        (paVar9->decInfo).vbTask.base = vbBuffer.base;
        (paVar9->decInfo).vbTask.virt_addr = vbBuffer.virt_addr;
        codec3_write_register(coreIdx,0x1d4,(paVar9->decInfo).vbTask.phys_addr);
        codec3_write_register(coreIdx,0x1d8,vbBuffer.size);
        PVar4 = 0;
    }
    else
    {
        if (COMPRESSED_FRAME_MAP_V50_LOSSY_422 < mapType)
        {
            if (uVar2 == 2)
            {
                uVar7 = ((width + 0xff & 0xffffff00) >> 4) * (height + 0xf >> 4) * 0x50 + 0x500;
            }
            else
            {
                if ((int)uVar2 < 3)
                {
                    if (uVar2 != 0)
                    {
                        return RETCODE_NOT_SUPPORTED_FEATURE;
                    }
                    uVar7 = (width + 0x3f >> 6) * (height + 0x3f >> 6) * 0x100 + 0x40;
                    local_6c = 0;
                    goto LAB_0006ab60;
                }
                if (uVar2 == 0x16)
                {
                    uVar7 = (height + 0x3f & 0xffffffc0) * (width + 0x3f & 0xffffffc0) >> 2;
                }
                else
                {
                    if (uVar2 != 0x18)
                    {
                        return RETCODE_NOT_SUPPORTED_FEATURE;
                    }
                    uVar7 = (height + 0x3f & 0xffffffc0) * (width + 0x3f & 0xffffffc0) >> 5;
                }
            }
            local_6c = 0;
            goto LAB_0006ab60;
        }
LAB_0006aeba:
        uVar2 = height | width << 0x10;
        local_6c = 0;
    }
    iVar14 = codec3_convert_endian(coreIdx,fbArr->endian);
    codec3_write_register(coreIdx,0x11c,uVar2);
    if (mapType == LINEAR_FRAME_MAP)
    {
        FVar8 = (paVar9->decInfo).wtlFormat;
        if ((u32)(FVar8 + ~FORMAT_400) < 4)
        {
            uVar3 = (u32)(u8)au8Tbl131[FVar8 - FORMAT_420_P10_16BIT_MSB];
            uVar2 = (u32)(u8)au8Tbl132[FVar8 - FORMAT_420_P10_16BIT_MSB];
        }
        else
        {
            uVar2 = 0;
            uVar3 = 0;
        }
        uVar2 = uVar2 | uVar3 << 2;
    }
    else
    {
        uVar2 = 0;
    }
    uVar3 = fbArr->stride;
    if (mapType < COMPRESSED_FRAME_MAP)
    {
        if ((paVar9->decInfo).chBwbFrmIndex != -1)
        {
            uVar3 = fbArr[(paVar9->decInfo).chBwbFrmIndex].stride;
        }
        if (mapType == LINEAR_FRAME_MAP)
        {
            uVar7 = uVar7 | PVar4 << 1;
            iVar13 = 1;
            goto LAB_0006af80;
        }
    }
    else if ((paVar9->decInfo).chFbcFrmIndex != -1)
    {
        uVar3 = fbArr[(paVar9->decInfo).chFbcFrmIndex].stride;
    }
    uVar7 = 0;
    iVar13 = 0;
LAB_0006af80:
    codec3_write_register (coreIdx,0x118, PVar6 << 0x18 | 0x800000 | uVar2 << 0x14 | uVar3 | iVar13 << 0x1c | uVar7 << 0x10);
    iVar13 = count + 7;
    if (iVar13 < 0)
    {
        iVar13 = count + 0xe;
    }
    local_5c = 0;
    local_68 = 0;
    local_64 = count;
    do
    {
        if (iVar13 >> 3 <= local_68)
        {
            uVar7 = codec3_read_register(coreIdx,0x108);
            if (uVar7 == 0)
            {
                return RETCODE_FAILURE;
            }
            iVar1 = ConfigSecAXIWave(coreIdx,inst->codecMode,&(paVar9->decInfo).IMIBufferInfo,width,height ,(paVar9->encInfo).frameBufPool[0].updateFbInfo, (paVar9->encInfo).frameBufPool[1].bufY);
            if (iVar1 == 0)
            {
                return RETCODE_INSUFFICIENT_RESOURCE;
            }
            return RETCODE_SUCCESS;
        }
        iVar5 = (paVar9->encInfo).frameBufPool[3].width;
        if (local_68 == (iVar13 >> 3) + -1)
        {
            uVar7 = 0x10;
        }
        else
        {
            uVar7 = 0;
        }
        if (local_68 == 0)
        {
            uVar2 = 8;
        }
        else
        {
            uVar2 = 0;
        }
        if (iVar5 == 1)
        {
            if (mapType == COMPRESSED_FRAME_MAP_SVAC_SVC_BL)
            {
                uVar3 = 0;
            }
            else
            {
                uVar3 = 0x8000000;
            }
        }
        else
        {
            uVar3 = 0;
        }
        iVar12 = 0;
        codec3_write_register (coreIdx,0x104, (paVar9->encInfo).frameBufPool[0].bufCb << 0x1a | iVar5 << 0x1c | iVar14 << 0x10 | uVar7 | uVar2 | uVar3);
        uVar15 = local_64;
        if (7 < (int)local_64)
        {
            uVar15 = 8;
        }
        codec3_write_register(coreIdx,0x120,(uVar15 + local_68 * 8) - 1 | local_68 << 0xb);
        puVar16 = (u32 *)((int)paVar9 + local_5c * 0x10 + 0x1794);
        pFVar10 = fbArr + local_68 * 8;
        local_60 = (u32 *)((int)paVar9 + (local_5c + local_6c) * 0x10 + 0x1b74);
        do
        {
            if ((int)local_64 <= iVar12) break;
            if ((mapType == LINEAR_FRAME_MAP) && ((paVar9->encInfo).streamWriteAddrReg == 1))
            {
                local_50 = pFVar10->bufCr;
                uVar2 = pFVar10->bufY;
                uVar7 = pFVar10->bufCb;
            }
            else
            {
                local_50 = pFVar10->bufCb;
                uVar2 = pFVar10->bufY;
                uVar7 = pFVar10->bufCr;
            }
            iVar5 = iVar12 * 0x10;
            codec3_write_register(coreIdx,iVar5 + 0x134,uVar2);
            codec3_write_register(coreIdx,iVar5 + 0x138,local_50);
            if (3 < ven_log_filters[0xe].log_level)
            {
                CamOsPrintf("[ven-d][%s] REGISTER FB[%02d] Y(0x%08x), Cb(0x%08x) ", ven_log_filters[0xe].tag_str,iVar12,uVar2,local_50);
            }
            if (mapType < COMPRESSED_FRAME_MAP)
            {
                codec3_write_register(coreIdx,iVar5 + 0x13cU,uVar7);
                codec3_write_register(coreIdx,iVar5 + 0x140U,0);
                codec3_write_register(coreIdx,iVar12 * 4 + 0x1b4,0);
                if (3 < ven_log_filters[0xe].log_level)
                {
                    CamOsPrintf("[ven-d][%s] Cr(0x%08x)\n",ven_log_filters[0xe].tag_str,uVar7);
                }
            }
            else
            {
                codec3_write_register(coreIdx,iVar5 + 0x13cU,*local_60);
                codec3_write_register(coreIdx,iVar5 + 0x140U,local_60[0xf8]);
                codec3_write_register(coreIdx,iVar12 * 4 + 0x1b4,puVar16[local_6c * 4]);
                if (3 < ven_log_filters[0xe].log_level)
                {
                    CamOsPrintf("[ven-d][%s] Yo(0x%08x) Co(0x%08x), Mv(0x%08x)\n",ven_log_filters[0xe].tag_str ,puVar16[0xf8],puVar16[0x1f0],*puVar16);
                }
            }
            iVar12 = iVar12 + 1;
            puVar16 = puVar16 + 4;
            local_5c = local_5c + 1;
            pFVar10 = pFVar10 + 1;
            local_60 = local_60 + 4;
        } while (iVar12 != 8);
        local_64 = local_64 - iVar12;
        Wave5BitIssueCommand(inst,0x80);
        iVar5 = codec3_wait_vpu_busy(coreIdx,__VPU_BUSY_TIMEOUT,0x70);
        if (iVar5 == -1)
        {
            return RETCODE_VPU_RESPONSE_TIMEOUT;
        }
        local_68 = local_68 + 1;
    } while( true );
}

RetType Wave5VpuDecUpdateFramebuffer(CodecInst *inst, FrameBuffer_t *fbcFb, FrameBuffer_t *linearFb, int32 mvIndex, int32 picWidth, int32 picHeight)
{
    int32 iVar1;
    int iVar2;
    u32 uVar3;
    vpuBuffer_t *pvVar4;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar5;
    unsigned long coreIdx;
    u8 bVar6;
    u32 uVar7;
    u32 data;
    u32 uVar8;
    int iVar9;
    vpuBuffer_t *local_40;
    s8 local_38;
    paVar5 = inst->CodecInfo;
    coreIdx = inst->coreIdx;
    if (linearFb == NULL)
    {
        uVar3 = 0xff;
    }
    else
    {
        uVar3 = linearFb->myIndex - (paVar5->decInfo).fbsForDecNum & 0xff;
    }
    if (fbcFb == NULL)
    {
        bVar6 = 0xff;
    }
    else
    {
        bVar6 = (u8)fbcFb->myIndex;
    }
    if ((paVar5->encInfo).openInfo != (EncOpenInfo *)0xd)
    {
        return RETCODE_NOT_SUPPORTED_FEATURE;
    }
    uVar8 = picWidth + 0x3fU & 0xffffffc0;
    uVar7 = picHeight + 0x3fU & 0xffffffc0;
    if ((fbcFb != NULL) && (-1 < (s8)bVar6))
    {
        memcpy((void *)((int)paVar5 + (s8)bVar6 * 0x54 + 0x304),fbcFb,0x54);
    }
    local_38 = (s8)uVar3;
    if ((linearFb != NULL) && (-1 < local_38))
    {
        memcpy((void *)((int)paVar5 + ((int)local_38 + (paVar5->decInfo).fbsForDecNum) * 0x54 + 0x304), linearFb,0x54);
    }
    if (mvIndex < 0)
    {
        local_40 = NULL;
    }
    else
    {
        iVar9 = (mvIndex + 0x179) * 0x10;
        local_40 = (vpuBuffer_t *)((int)paVar5 + iVar9);
        codec3_free_dma_memory(NULL,inst->coreIdx,local_40);
        *(u32 *)((int)paVar5 + iVar9) = (((int)(uVar7 * uVar8) >> 2) + 0xfffU & 0xfffff000) + 0x1000;
        iVar9 = codec3_allocate_dma_memory(NULL,inst->coreIdx,local_40,"venc_mv");
        if (iVar9 < 0)
        {
            return RETCODE_INSUFFICIENT_RESOURCE;
        }
    }
    iVar9 = (int)(s8)bVar6;
    if (iVar9 < 0)
    {
        data = 0;
        uVar7 = 0;
    }
    else
    {
        pvVar4 = (vpuBuffer_t *)((int)paVar5 + (iVar9 + 0x1b7) * 0x10);
        codec3_free_dma_memory(NULL,inst->coreIdx,pvVar4);
        *(u32 *)((int)paVar5 + iVar9 * 0x10 + 0x1b74) = 0;
        iVar2 = uVar7 * (uVar8 + 0xff & 0xffffff00);
        if (iVar2 < 0)
        {
            iVar2 = iVar2 + 0x1f;
        }
        *(u32 *)((int)paVar5 + iVar9 * 0x10 + 0x1b70) = ((iVar2 >> 5) + 0xfffU & 0xfffff000) + 0x1000;
        iVar2 = codec3_allocate_dma_memory(NULL,inst->coreIdx,pvVar4,"venc_fbcoy");
        if (iVar2 < 0)
        {
            return RETCODE_INSUFFICIENT_RESOURCE;
        }
        iVar2 = (int)(s8)bVar6;
        data = *(u32 *)((int)paVar5 + iVar9 * 0x10 + 0x1b74);
        pvVar4 = (vpuBuffer_t *)((int)paVar5 + (iVar2 + 0x1f5) * 0x10);
        codec3_free_dma_memory(NULL,inst->coreIdx,pvVar4);
        *(u32 *)((int)paVar5 + iVar2 * 0x10 + 0x1f54) = 0;
        iVar9 = uVar7 * (((int)uVar8 >> 1) + 0xffU & 0xffffff00);
        if (iVar9 < 0)
        {
            iVar9 = iVar9 + 0x1f;
        }
        *(u32 *)((int)paVar5 + iVar2 * 0x10 + 0x1f50) = ((iVar9 >> 5) + 0xfffU & 0xfffff000) + 0x1000;
        iVar9 = codec3_allocate_dma_memory(NULL,inst->coreIdx,pvVar4,"venc_fbcoc");
        if (iVar9 < 0)
        {
            return RETCODE_INSUFFICIENT_RESOURCE;
        }
        uVar7 = *(u32 *)((int)paVar5 + iVar2 * 0x10 + 0x1f54);
    }
    if (linearFb == NULL)
    {
        iVar9 = 0;
    }
    else
    {
        iVar9 = linearFb->stride;
    }
    if (fbcFb == NULL)
    {
        uVar8 = 0;
    }
    else
    {
        uVar8 = fbcFb->stride;
    }
    codec3_write_register(coreIdx,0x118,uVar8 | iVar9 << 0x10);
    codec3_write_register(coreIdx,0x11c,picHeight | picWidth << 0x10);
    if (2 < ven_log_filters[0xe].log_level)
    {
        CamOsPrintf("[ven-i][%s] fbcIndex(%d), linearIndex(%d), mvIndex(%d)\n", ven_log_filters[0xe].tag_str,(int)(s8)bVar6,(int)local_38,mvIndex);
    }
    codec3_write_register(coreIdx,0x120,uVar3 << 8 | (mvIndex & 0xffU) << 0x10 | (u32)bVar6);
    if (linearFb == NULL)
    {
        uVar3 = 0;
    }
    else
    {
        uVar3 = linearFb->bufY;
    }
    codec3_write_register(coreIdx,0x134,uVar3);
    if (linearFb == NULL)
    {
        uVar3 = 0;
    }
    else
    {
        uVar3 = linearFb->bufCb;
    }
    codec3_write_register(coreIdx,0x138,uVar3);
    if (linearFb == NULL)
    {
        uVar3 = 0;
    }
    else
    {
        uVar3 = linearFb->bufCr;
    }
    codec3_write_register(coreIdx,0x13c,uVar3);
    if (local_40 == NULL)
    {
        uVar3 = 0;
    }
    else
    {
        uVar3 = local_40->phys_addr;
    }
    codec3_write_register(coreIdx,0x140,uVar3);
    if (fbcFb == NULL)
    {
        uVar3 = 0;
    }
    else
    {
        uVar3 = fbcFb->bufY;
    }
    codec3_write_register(coreIdx,0x144,uVar3);
    if (fbcFb == NULL)
    {
        uVar3 = 0;
    }
    else
    {
        uVar3 = fbcFb->bufCb;
    }
    codec3_write_register(coreIdx,0x148,uVar3);
    codec3_write_register(coreIdx,0x14c,data);
    codec3_write_register(coreIdx,0x150,uVar7);
    codec3_write_register(coreIdx,0x104,1);
    Wave5BitIssueCommand(inst,0x80);
    iVar9 = codec3_wait_vpu_busy(coreIdx,__VPU_BUSY_TIMEOUT,0x70);
    if (iVar9 == -1)
    {
        return RETCODE_VPU_RESPONSE_TIMEOUT;
    }
    uVar3 = codec3_read_register(coreIdx,0x108);
    if (uVar3 == 0)
    {
        return RETCODE_FAILURE;
    }
    iVar1 = ConfigSecAXIWave(coreIdx,inst->codecMode,&(paVar5->decInfo).IMIBufferInfo, (paVar5->encInfo).frameBufPool[0].bufYBot, (paVar5->encInfo).frameBufPool[0].bufCbBot, (paVar5->encInfo).frameBufPool[0].updateFbInfo, (paVar5->encInfo).frameBufPool[1].bufY);
    if (iVar1 == 0)
    {
        return RETCODE_INSUFFICIENT_RESOURCE;
    }
    return RETCODE_SUCCESS;
}

RetType Wave5VpuDecode(CodecInst *instance, DecParam *option)
{
    u32 uVar1;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar2;
    int iVar3;
    u32 uVar4;
    int iVar5;
    u32 uVar6;
    paVar2 = instance->CodecInfo;
    if ((paVar2->decInfo).thumbnailMode == 0)
    {
        iVar3 = option->skipframeMode;
        if (iVar3 == 0)
        {
            iVar5 = -1;
            uVar4 = 0;
        }
        else if (iVar3 == 1)
        {
            uVar4 = 0x11;
            iVar5 = 0;
        }
        else
        {
            iVar5 = -1;
            uVar4 = (iVar3 == 2) ? 0x13 : 0;
        }
    }
    else
    {
        iVar5 = -1;
        uVar4 = 0x10;
    }
    if (instance->codecMode == 0x20)
    {
        if (option->selSvacLayer != 1)
        {
            if (option->selSvacLayer == 2)
                uVar4 = uVar4 | 0x20;
        }
        else
            uVar4 = uVar4 | 0x40;
    }
    if (option->craAsBlaFlag == 1)
        uVar4 = uVar4 | 0x20;
    if ((paVar2->decInfo).reorderEnable == 0)
        iVar5 = 0;
    uVar6 = 0;
    if ((paVar2->encInfo).inBusyFlagAddr != 0)
    {
        if ((paVar2->encInfo).inBusyFlagAddr != 2)
            return RETCODE_UNKNOW_PARAM;
        uVar6 = 1;
    }
    codec3_write_register(instance->coreIdx,0x118,(paVar2->encInfo).frameBufPool[7].stride);
    codec3_write_register(instance->coreIdx,0x11c,(paVar2->encInfo).frameBufPool[7].mapType);
    if ((paVar2->encInfo).frameBufPool[7].height == 1)
        uVar6 = 3;
    uVar1 = ((paVar2->encInfo).inBusyFlagAddr == 2) ? 1 : ((paVar2->decInfo).rdPtrValidFlag == 1);
    codec3_write_register(instance->coreIdx,0x120,uVar6 | uVar1 << 0x1f);
    (paVar2->decInfo).rdPtrValidFlag = 0;
    codec3_write_register (instance->coreIdx,0x150, (paVar2->decInfo).IMIBufferInfo.u.coda9.useDbkYEnable | (paVar2->decInfo).IMIBufferInfo.u.coda9.useIpEnable << 0xf | (paVar2->decInfo).IMIBufferInfo.u.coda9.useBitEnable << 9);
    codec3_write_register(instance->coreIdx,300,(paVar2->decInfo).userDataEnFlag);
    uVar6 = ((paVar2->decInfo).tempIdSelectMode == 0) ? (paVar2->decInfo).targetSubLayerId + 1 : (paVar2->decInfo).relTargetLayerId | (paVar2->decInfo).tempIdSelectMode << 8;
    codec3_write_register(instance->coreIdx,0x130,uVar6);
    codec3_write_register(instance->coreIdx,0x128,(paVar2->decInfo).seqChangeMask);
    codec3_write_register(instance->coreIdx,0x134,iVar5 + 1);
    codec3_write_register(instance->coreIdx,0x104,uVar4);
    Wave5BitIssueCommand(instance,0x100);
    iVar5 = codec3_wait_vpu_busy(instance->coreIdx,__VPU_BUSY_TIMEOUT,0x70);
    if (iVar5 == -1)
    {
        if (instance->logEnFlag != 0)
            codec3_log(instance->coreIdx,0x100,2);
    }
    else
    {
        uVar4 = codec3_read_register(instance->coreIdx,0x1e0);
        (paVar2->decInfo).instanceQueueCount = (uVar4 & 0xffffff) >> 0x10;
        (paVar2->decInfo).reportQueueCount = uVar4 & 0xffff;
        uVar4 = codec3_read_register(instance->coreIdx,0x108);
        if (uVar4 != 0)
            return RETCODE_SUCCESS;
        uVar4 = codec3_read_register(instance->coreIdx,0x10c);
        if (uVar4 == 1)
            return RETCODE_QUEUEING_FAILURE;
        if (-1 < ven_log_filters[0xe].log_level)
            CamOsPrintf("[ven-e][%s] FAIL_REASON = 0x%x\n", ven_log_filters[0xe].tag_str, uVar4);
        if (uVar4 == 0x40)
            return RETCODE_MEMORY_ACCESS_VIOLATION;
        if (uVar4 != 0x20000)
        {
            if (uVar4 != 0x10000)
            {
                if (uVar4 == 0x200000)
                    return RETCODE_ERROR_FW_FATAL;
                return RETCODE_FAILURE;
            }
            return RETCODE_VLC_BUF_FULL;
        }
    }
    return RETCODE_VPU_RESPONSE_TIMEOUT;
}

RetType Wave5VpuDecGetResult(CodecInst *instance, DecOutputInfo *result)
{
    RetType RVar1;
    u32 uVar2;
    DecInitParam *info;
    u32 uVar3;
    int iVar4;
    PhyAddr PVar5;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar6;
    paVar6 = instance->CodecInfo;
    codec3_write_register(instance->coreIdx,0x114,(paVar6->decInfo).userDataBufAddr);
    codec3_write_register(instance->coreIdx,0x118,(paVar6->decInfo).userDataBufferSize);
    codec3_write_register(instance->coreIdx,0x11c,0);
    RVar1 = SendQuery(instance,GET_RESULT);
    if (RVar1 != RETCODE_SUCCESS)
    {
        uVar2 = codec3_read_register(instance->coreIdx,0x10c);
        if (uVar2 == 1)
        {
            return RETCODE_QUERY_FAILURE;
        }
        if (-1 < ven_log_filters[0xe].log_level)
        {
            CamOsPrintf("[ven-e][%s] FAIL_REASON = 0x%x\n",ven_log_filters[0xe].tag_str,uVar2);
        }
        if (uVar2 == 0x800)
        {
            return RETCODE_REPORT_NOT_READY;
        }
        if (uVar2 == 0x40)
        {
            return RETCODE_MEMORY_ACCESS_VIOLATION;
        }
        if (uVar2 != 0x20000)
        {
            if (uVar2 != 0x10000)
            {
                if (uVar2 == 0x200000)
                {
                    RVar1 = RETCODE_ERROR_FW_FATAL;
                }
                else
                {
                    RVar1 = RETCODE_QUERY_FAILURE;
                }
                return RVar1;
            }
            return RETCODE_VLC_BUF_FULL;
        }
        return RETCODE_VPU_RESPONSE_TIMEOUT;
    }
    if (instance->logEnFlag != 0)
    {
        codec3_log(instance->coreIdx,0x100,0);
    }
    uVar2 = codec3_read_register(instance->coreIdx,0x1e0);
    (paVar6->decInfo).instanceQueueCount = (uVar2 & 0xffffff) >> 0x10;
    (paVar6->decInfo).reportQueueCount = uVar2 & 0xffff;
    uVar2 = codec3_read_register(instance->coreIdx,0x1dc);
    result->decodingSuccess = uVar2;
    if (uVar2 == 0)
    {
        uVar2 = codec3_read_register(instance->coreIdx,0x1d8);
        result->errorReason = uVar2;
    }
    else
    {
        uVar2 = codec3_read_register(instance->coreIdx,0x1d4);
        result->warnInfo = uVar2;
    }
    (result->decOutputExtData).userDataSize = 0;
    (result->decOutputExtData).userDataNum = 0;
    (result->decOutputExtData).userDataBufFull = 0;
    uVar2 = codec3_read_register(instance->coreIdx,0x148);
    (result->decOutputExtData).userDataHeader = uVar2;
    if (uVar2 != 0)
    {
        uVar3 = 0;
        do
        {
            if (uVar3 == 1)
            {
                if ((uVar2 & 2) != 0)
                {
                    (result->decOutputExtData).userDataBufFull = 1;
                }
            }
            else if ((1 << (uVar3 & 0xff) & uVar2) != 0)
            {
                (result->decOutputExtData).userDataNum = (result->decOutputExtData).userDataNum + 1;
            }
            uVar3++;
        } while (uVar3 != 0x20);
        (result->decOutputExtData).userDataSize = (paVar6->decInfo).userDataBufferSize;
    }
    uVar2 = codec3_read_register(instance->coreIdx,0x160);
    iVar4 = instance->codecMode;
    if (iVar4 == 0x16)
    {
        if (uVar2 & 0x1) goto LAB_0006b948;
        if (uVar2 & 0x2) goto LAB_0006b94c;
        if (-1 < (int)(uVar2 << 0x1d)) goto LAB_0006b964;
LAB_0006b950:
        iVar4 = 2;
    }
    else
    {
        if ((iVar4 == 0) || (iVar4 == 2))
        {
            if (-1 < (int)(uVar2 << 0x1d))
            {
                if (uVar2 & 0x2) goto LAB_0006b94c;
                if (uVar2 & 0x1) goto LAB_0006b948;
                goto LAB_0006b964;
            }
            goto LAB_0006b950;
        }
        if (iVar4 == 0x20)
        {
            if (uVar2 & 0x1)
            {
LAB_0006b948:
                iVar4 = 0;
            }
            else
            {
                if (uVar2 & 0x2) goto LAB_0006b94c;
LAB_0006b964:
                iVar4 = 7;
            }
        }
        else
        {
            switch(uVar2 & 7)
            {
                case 0:
                goto LAB_0006b948;
                case 1:
LAB_0006b94c:
                iVar4 = 1;
                break;
                case 2:
                goto LAB_0006b950;
                case 3:
                iVar4 = 3;
                break;
                case 4:
                iVar4 = 4;
                break;
                case 5:
                iVar4 = 5;
                break;
                case 6:
                iVar4 = 6;
                break;
                default:
                goto LAB_0006b964;
            }
        }
    }
    result->picType = iVar4;
    result->outputFlag = uVar2 >> 0x1f;
    uVar3 = (uVar2 & 0x3ff) >> 4;
    if ((uVar3 - 0x13 < 2) && (result->picType == 0))
    {
        result->picType = 5;
    }
    result->nalType = uVar3;
    result->ctuSize = 0x10 << ((uVar2 & 0xfff) >> 10);
    uVar2 = codec3_read_register(instance->coreIdx,0x174);
    result->indexFrameDisplay = uVar2;
    result->indexFrameDisplayForTiled = uVar2;
    uVar2 = codec3_read_register(instance->coreIdx,0x170);
    result->indexFrameDecoded = uVar2;
    result->indexFrameDecodedForTiled = uVar2;
    iVar4 = instance->codecMode;
    if (iVar4 == 0)
    {
LAB_0006ba06:
        result->decodedPOC = -1;
        result->displayPOC = -1;
        if ((-1 < (int)uVar2) || (uVar2 == 0xfffffffe))
        {
            uVar2 = codec3_read_register(instance->coreIdx,0x164);
            result->decodedPOC = uVar2;
        }
    }
    else
    {
        if (iVar4 == 0x20)
        {
            uVar2 = codec3_read_register(instance->coreIdx,0x140);
            result->temporalId = uVar2 & 0xff;
            (result->svacInfo).spatialSvcFlag = (uVar2 & 0x1ffff) >> 0x10;
            (result->svacInfo).spatialSvcMode = (uVar2 & 0x3ffff) >> 0x11;
            (result->svacInfo).spatialSvcLayer = (uVar2 & 0x7ffff) >> 0x12;
            goto LAB_0006ba38;
        }
        if (iVar4 != 0x18)
        {
            if (iVar4 != 2) goto LAB_0006ba38;
            goto LAB_0006ba06;
        }
        (result->avs2Info).decodedPOI = -1;
        (result->avs2Info).displayPOI = -1;
        if (-1 < (int)uVar2)
        {
            uVar2 = codec3_read_register(instance->coreIdx,0x164);
            (result->avs2Info).decodedPOI = uVar2;
        }
    }
    uVar2 = codec3_read_register(instance->coreIdx,0x140);
    result->temporalId = uVar2 & 0xff;
LAB_0006ba38:
    uVar2 = codec3_read_register(instance->coreIdx,0x144);
    result->sequenceChanged = uVar2;
    if (uVar2 == 0)
    {
        uVar2 = codec3_read_register(instance->coreIdx,0x14c);
        result->decPicWidth = uVar2 >> 0x10;
        result->decPicHeight = uVar2 & 0xffff;
    }
    else
    {
        if (result->indexFrameDecoded < 0)
        {
            PVar5 = 0;
            result->decPicWidth = 0;
        }
        else
        {
            result->decPicWidth = (paVar6->encInfo).frameBufPool[0].bufYBot;
            PVar5 = (paVar6->encInfo).frameBufPool[0].bufCbBot;
        }
        result->decPicHeight = PVar5;
        if ((instance->codecMode == 0x16) && (result->sequenceChanged << 0xe < 0))
        {
            uVar2 = codec3_read_register(instance->coreIdx,0x14c);
            result->decPicWidth = uVar2 >> 0x10;
            result->decPicHeight = uVar2 & 0xffff;
            uVar2 = codec3_read_register(instance->coreIdx,0x178);
            result->indexInterFrameDecoded = uVar2;
        }
        info = memcpy(&(paVar6->encInfo).frameBufPool[3].format, &(paVar6->encInfo).frameBufPool[0].bufYBot,0x134);
        GetDecSequenceResult(instance,info);
    }
    uVar2 = codec3_read_register(instance->coreIdx,0x180);
    result->numOfErrMBs = uVar2 >> 0x10;
    uVar2 = codec3_read_register(instance->coreIdx,0x180);
    result->numOfTotMBs = uVar2 & 0xffff;
    uVar2 = codec3_read_register(instance->coreIdx,0x158);
    result->bytePosFrameStart = uVar2;
    uVar2 = codec3_read_register(instance->coreIdx,0x15c);
    result->bytePosFrameEnd = uVar2;
    (paVar6->decInfo).prevFrameEndPos = uVar2;
    uVar2 = codec3_read_register(instance->coreIdx,0x168);
    (result->h265RpSei).recoveryPocCnt = uVar2 & 0xffff;
    (result->h265RpSei).exactMatchFlag = (uVar2 & 0x1ffff) >> 0x10;
    uVar3 = -((int)(uVar2 << 0xd) >> 0x1f);
    (result->h265RpSei).brokenLinkFlag = (uVar2 & 0x3ffff) >> 0x11;
    (result->h265RpSei).exist = uVar3;
    if (uVar3 == 0)
    {
        (result->h265RpSei).recoveryPocCnt = 0;
        (result->h265RpSei).exactMatchFlag = 0;
        (result->h265RpSei).brokenLinkFlag = 0;
    }
    uVar2 = codec3_read_register(instance->coreIdx,0x1b8);
    result->decHostCmdTick = uVar2;
    uVar2 = codec3_read_register(instance->coreIdx,0x1bc);
    result->decSeekStartTick = uVar2;
    uVar2 = codec3_read_register(instance->coreIdx,0x1c0);
    result->decSeekEndTick = uVar2;
    uVar2 = codec3_read_register(instance->coreIdx,0x1c4);
    result->decParseStartTick = uVar2;
    uVar2 = codec3_read_register(instance->coreIdx,0x1c8);
    result->decParseEndTick = uVar2;
    uVar2 = codec3_read_register(instance->coreIdx,0x1cc);
    result->decDecodeStartTick = uVar2;
    uVar2 = codec3_read_register(instance->coreIdx,0x1d0);
    result->decDecodeEndTick = uVar2;
    if ((paVar6->decInfo).firstCycleCheck == 0)
    {
        result->frameCycle = (uVar2 - result->decHostCmdTick) * (paVar6->decInfo).cyclePerTick;
        (paVar6->decInfo).PrevDecodeEndTick = uVar2;
        (paVar6->decInfo).firstCycleCheck = 1;
    }
    else if (result->indexFrameDecodedForTiled != -1)
    {
        result->frameCycle = (uVar2 - (paVar6->decInfo).PrevDecodeEndTick) * (paVar6->decInfo).cyclePerTick;
        (paVar6->decInfo).PrevDecodeEndTick = uVar2;
        if (uVar2 < result->decHostCmdTick)
        {
            result->frameCycle = result->decDecodeEndTick - result->decHostCmdTick;
        }
    }
    result->seekCycle = (result->decSeekEndTick - result->decSeekStartTick) * (paVar6->decInfo).cyclePerTick;
    result->parseCycle = (result->decParseEndTick - result->decParseStartTick) * (paVar6->decInfo).cyclePerTick;
    result->DecodedCycle = (result->decDecodeEndTick - result->decDecodeStartTick) * (paVar6->decInfo).cyclePerTick;
    if ((paVar6->decInfo).instanceQueueCount == 0)
    {
        if ((paVar6->decInfo).reportQueueCount == 0)
        {
            (paVar6->decInfo).firstCycleCheck = 0;
            return RETCODE_SUCCESS;
        }
        return RETCODE_SUCCESS;
    }
    return RETCODE_SUCCESS;
}

RetType Wave5VpuDecFlush(CodecInst *instance, FramebufferIndex *framebufferIndexes, uint32 size)
{
    u32 uVar3;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar4;
    Wave5BitIssueCommand(instance,0x10);
    if (codec3_wait_vpu_busy(instance->coreIdx,__VPU_BUSY_TIMEOUT,0x70) == -1)
        return RETCODE_VPU_RESPONSE_TIMEOUT;
    uVar3 = codec3_read_register(instance->coreIdx,0x108);
    if (uVar3 == 0)
    {
        uVar3 = codec3_read_register(instance->coreIdx,0x10c);
        if (uVar3 == 1)
            return RETCODE_QUERY_FAILURE;
        if (-1 < ven_log_filters[0xe].log_level)
            CamOsPrintf("[ven-e][%s] FAIL_REASON = 0x%x\n", ven_log_filters[0xe].tag_str, uVar3);
        if (uVar3 == 0x1000)
            return RETCODE_VPU_STILL_RUNNING;
        if (uVar3 == 0x40)
            return RETCODE_MEMORY_ACCESS_VIOLATION;
        if (uVar3 == 0x20000)
            return RETCODE_VPU_RESPONSE_TIMEOUT;
        if (uVar3 != 0x10000)
        {
            if (uVar3 == 0x200000)
                return RETCODE_ERROR_FW_FATAL;
            return RETCODE_QUERY_FAILURE;
        }
        return RETCODE_VLC_BUF_FULL;
    }
    paVar4 = instance->CodecInfo;
    (paVar4->decInfo).instanceQueueCount = 0;
    (paVar4->decInfo).reportQueueCount = 0;
    return RETCODE_SUCCESS;
}

RetType Wave5VpuReInit(uint32 coreIdx, void *firmware, uint32 size)
{
    codec3_info_t *pcVar1;
    u32 uVar2;
    int iVar3;
    vpuBuffer_t vb;

    pcVar1 = codec3_get_device_info(0);
    uVar2 = codec3_read_register(coreIdx,0x68);
    if (uVar2 != (pcVar1->vpu_code_memory).phys_addr)
    {
        codec3_write_memory(coreIdx,(pcVar1->vpu_code_memory).virt_addr,firmware,size << 1,0x10);
        codec3_set_bit_firmware_to_pm(coreIdx,firmware);
        codec3_write_register(coreIdx,0,0);
        if (g_VpuCoreAttributes[coreIdx].supportBackbone == 1)
        {
            if (g_VpuCoreAttributes[coreIdx].supportDualCore == 1)
            {
                codec3_fio_write_register(coreIdx,0x8e10,4);
                iVar3 = codec3_wait_bus_busy(coreIdx,__VPU_BUSY_TIMEOUT,0x8e14);
                if (iVar3 == -1)
                {
                    uVar2 = 0x8e10;
LAB_0006bdae:
                    codec3_fio_write_register(coreIdx,uVar2,0);
                    return RETCODE_VPU_RESPONSE_TIMEOUT;
                }
                codec3_fio_write_register(coreIdx,0x9e10,4);
                iVar3 = codec3_wait_bus_busy(coreIdx,__VPU_BUSY_TIMEOUT,0x9e14);
                if (iVar3 == -1)
                {
                    uVar2 = 0x9e10;
                    goto LAB_0006bdae;
                }
            }
            else
            {
                codec3_fio_write_register(coreIdx,0xfe10,4);
                iVar3 = codec3_wait_bus_busy(coreIdx,__VPU_BUSY_TIMEOUT,0xfe14);
                if (iVar3 == -1)
                {
                    uVar2 = 0xfe10;
                    goto LAB_0006bdae;
                }
            }
        }
        else
        {
            codec3_fio_write_register(coreIdx,0x88f0,0x100);
            iVar3 = codec3_wait_bus_busy(coreIdx,__VPU_BUSY_TIMEOUT,0x88f4);
            if (iVar3 == -1)
            {
                uVar2 = 0x88f0;
                goto LAB_0006bdae;
            }
        }
        iVar3 = codec3_wait_vcpu_bus_busy(coreIdx,__VPU_BUSY_TIMEOUT,0x78);
        if (iVar3 == -1)
        {
            return RETCODE_VPU_RESPONSE_TIMEOUT;
        }
        codec3_write_register(coreIdx,0x50,0x7ffffff);
        iVar3 = codec3_wait_vpu_busy(coreIdx,__VPU_BUSY_TIMEOUT,0x54);
        if (iVar3 == -1)
        {
            codec3_write_register(coreIdx,0x50,0);
            return RETCODE_VPU_RESPONSE_TIMEOUT;
        }
        codec3_write_register(coreIdx,0x50,0);
        if (g_VpuCoreAttributes[coreIdx].supportBackbone == 1)
        {
            if (g_VpuCoreAttributes[coreIdx].supportDualCore == 1)
            {
                codec3_fio_write_register(coreIdx,0x8e10,0);
                uVar2 = 0x9e10;
            }
            else
            {
                uVar2 = 0xfe10;
            }
        }
        else
        {
            uVar2 = 0x88f0;
        }
        codec3_fio_write_register(coreIdx,uVar2,0);
        codec3_write_register (coreIdx,0x60,((pcVar1->vpu_code_memory).size & 0x1fffff) >> 0xc | 0x80000800);
        codec3_write_register(coreIdx,100,0);
        codec3_write_register(coreIdx,0x68,(pcVar1->vpu_code_memory).phys_addr);
        codec3_write_register(coreIdx,0x110,(pcVar1->vpu_code_memory).phys_addr);
        codec3_write_register(coreIdx,0x114,(pcVar1->vpu_code_memory).size);
        codec3_write_register(coreIdx,0x118,0);
        codec3_write_register(coreIdx,0x11c,(pcVar1->vpu_temp_memory).phys_addr);
        codec3_write_register(coreIdx,0x120,(pcVar1->vpu_temp_memory).size);
        codec3_write_register(coreIdx,0x130,0);
        codec3_write_register(coreIdx,300,0);
        codec3_write_register(coreIdx,0x48,0x8140);
        codec3_fio_write_register(coreIdx,0xfe0c,0);
        iVar3 = codec3_get_sram_memory(coreIdx,&vb);
        if (iVar3 < 0)
        {
            return RETCODE_INSUFFICIENT_RESOURCE;
        }
        codec3_write_register(coreIdx,0x124,vb.phys_addr);
        codec3_write_register(coreIdx,0x128,vb.size);
        codec3_write_register(coreIdx,0x70,1);
        codec3_write_register(coreIdx,0x100,1);
        codec3_write_register(coreIdx,0x38,1);
        codec3_write_register(coreIdx,0x6c,1);
        iVar3 = codec3_wait_vpu_busy(coreIdx,__VPU_BUSY_TIMEOUT,0x70);
        if (iVar3 == -1)
        {
            return RETCODE_VPU_RESPONSE_TIMEOUT;
        }
        uVar2 = codec3_read_register(coreIdx,0x108);
        if (uVar2 == 0)
        {
            return RETCODE_FAILURE;
        }
    }
    SetupWave5Properties(coreIdx);
    return RETCODE_SUCCESS;
}

RetType Wave5VpuSleepWake(uint32 coreIdx, int iSleepWake, const short unsigned int *code, uint32 size, uint32 reset)
{
    char *pcVar1;
    codec3_info_t *pcVar2;
    int iVar3;
    u32 uVar4;
    u32 data;
    vpuBuffer_t vb;

    vb.size = coreIdx;
    vb.phys_addr = iSleepWake;
    vb.base = (unsigned long)code;
    vb.virt_addr = size;
    pcVar2 = codec3_get_device_info(0);
    if (iSleepWake == 1)
    {
        iVar3 = codec3_wait_vpu_busy(coreIdx,__VPU_BUSY_TIMEOUT,0x70);
        if (iVar3 != -1)
        {
            codec3_write_register(coreIdx,0x70,1);
            codec3_write_register(coreIdx,0x100,4);
            codec3_write_register(coreIdx,0x38,1);
            iVar3 = codec3_wait_vpu_busy(coreIdx,__VPU_BUSY_TIMEOUT,0x70);
            if (iVar3 != -1)
            {
                uVar4 = codec3_read_register(coreIdx,0x108);
                pcVar1 = ven_log_filters[0xe].tag_str;
                if (uVar4 == 0)
                {
                    if (3 < ven_log_filters[0xe].log_level)
                    {
                        uVar4 = codec3_read_register(coreIdx,0x10c);
                        CamOsPrintf("[ven-d][%s] SLEEP_VPU failed [0x%x]",pcVar1,uVar4);
                    }
                    return RETCODE_FAILURE;
                }
                return RETCODE_SUCCESS;
            }
        }
    }
    else
    {
        uVar4 = codec3_get_vlc_size(g_VencMaxSupportRes.Width,g_VencMaxSupportRes.Height);
        data = codec3_get_cinfo_size(g_VencMaxSupportRes.Width,g_VencMaxSupportRes.Height);
        codec3_write_register(coreIdx,0,0);
        codec3_write_register(coreIdx,0x50,0xfffffff);
        iVar3 = codec3_wait_vpu_busy(coreIdx,__VPU_BUSY_TIMEOUT,0x54);
        if (iVar3 == -1)
        {
            codec3_write_register(coreIdx,0x50,0);
        }
        else
        {
            codec3_write_register(coreIdx,0x50,0);
            codec3_write_register(coreIdx,0x134,uVar4);
            codec3_write_register(coreIdx,0x138,data);
            codec3_write_register (coreIdx,0x13c, g_VencHwRingBlockOpt.cinfo_block_en << 2 | g_VencHwRingBlockOpt.cinfo_ring_en << 3 | g_VencHwRingBlockOpt.vlc_block_en | g_VencHwRingBlockOpt.vlc_ring_en << 1);
            codec3_write_register(coreIdx,0x148,g_ramlog_vdb.phys_addr);
            codec3_write_register(coreIdx,0x14c,g_ramlog_vdb.size);
            codec3_write_register (coreIdx,0x60,((pcVar2->vpu_code_memory).size & 0x1fffff) >> 0xc | 0x80000800);
            codec3_write_register(coreIdx,100,0);
            codec3_write_register(coreIdx,0x68,(pcVar2->vpu_code_memory).phys_addr);
            codec3_write_register(coreIdx,0x110,(pcVar2->vpu_code_memory).phys_addr);
            codec3_write_register(coreIdx,0x114,(pcVar2->vpu_code_memory).size);
            codec3_write_register(coreIdx,0x118,0);
            codec3_write_register(coreIdx,0x11c,(pcVar2->vpu_temp_memory).phys_addr);
            codec3_write_register(coreIdx,0x120,(pcVar2->vpu_temp_memory).size);
            codec3_write_register(coreIdx,0x130,0);
            codec3_write_register(coreIdx,300,0);
            codec3_write_register(coreIdx,0x48,0xbd40);
            codec3_fio_write_register(coreIdx,0xfe0c,0);
            iVar3 = codec3_get_sram_memory(coreIdx,&vb);
            if (iVar3 < 0)
            {
                return RETCODE_INSUFFICIENT_RESOURCE;
            }
            codec3_write_register(coreIdx,0x124,vb.phys_addr);
            codec3_write_register(coreIdx,0x128,vb.size);
            codec3_write_register(coreIdx,0x70,1);
            codec3_write_register(coreIdx,0x100,2);
            codec3_write_register(coreIdx,0x6c,1);
            iVar3 = codec3_wait_vpu_busy(coreIdx,__VPU_BUSY_TIMEOUT,0x70);
            if (iVar3 != -1)
            {
                uVar4 = codec3_read_register(coreIdx,0x108);
                if (uVar4 == 0)
                {
                    return RETCODE_FAILURE;
                }
                codec3_write_register(coreIdx,0x34,0xffff);
                codec3_write_register(coreIdx,0x30,0);
                codec3_write_register(coreIdx,0x3c,1);
                return RETCODE_SUCCESS;
            }
        }
    }
    return RETCODE_VPU_RESPONSE_TIMEOUT;
}

RetType Wave5VpuReset(uint32 coreIdx, ModeOfSWReset resetMode)
{
    uint32 val = 0;
    RetType ret = RETCODE_SUCCESS;
    VpuAttr *pAttr = &g_VpuCoreAttributes[coreIdx];

    VpuWriteReg(coreIdx, W5_VPU_BUSY_STATUS, 0);

    val = VpuReadReg(coreIdx, W5_VPU_RET_VPU_CONFIG0);
    if (((val >> 16) & 0x1) == 0x01)
    {
        pAttr->supportBackbone = TRUE;
    }
    val = VpuReadReg(coreIdx, W5_VPU_RET_VPU_CONFIG1);
    if (((val >> 26) & 0x1) == 0x01)
    {
        pAttr->supportDualCore = TRUE;
    }

    if (resetMode == SW_RESET_SAFETY)
    {
        val = 100;
        while ((ret = Wave5VpuSleepWake(coreIdx, TRUE, NULL, 0, TRUE)) != RETCODE_SUCCESS)
        {
            if (--val == 0)
            {
                VLOG_ERR("sleep time out\n");
                return ret;
            }
            CamOsMsDelay(10);
        }
    }

    if (pAttr->supportBackbone == TRUE)
    {
        if (pAttr->supportDualCore == TRUE)
        {
            codec3_fio_write_register(coreIdx, W5_BACKBONE_BUS_CTRL_VCORE0, 0x7);
            if (codec3_wait_bus_busy(coreIdx, __VPU_BUSY_TIMEOUT, W5_BACKBONE_BUS_STATUS_VCORE0) == -1)
            {
                codec3_fio_write_register(coreIdx, W5_BACKBONE_BUS_CTRL_VCORE0, 0x00);
                return RETCODE_VPU_RESPONSE_TIMEOUT;
            }

            codec3_fio_write_register(coreIdx, W5_BACKBONE_BUS_CTRL_VCORE1, 0x7);
            if (codec3_wait_bus_busy(coreIdx, __VPU_BUSY_TIMEOUT, W5_BACKBONE_BUS_STATUS_VCORE1) == -1)
            {
                codec3_fio_write_register(coreIdx, W5_BACKBONE_BUS_CTRL_VCORE1, 0x00);
                return RETCODE_VPU_RESPONSE_TIMEOUT;
            }
        }
        else
        {
            codec3_fio_write_register(coreIdx, W5_COMBINED_BACKBONE_BUS_CTRL, 0x7);
            if (codec3_wait_bus_busy(coreIdx, __VPU_BUSY_TIMEOUT, W5_COMBINED_BACKBONE_BUS_STATUS) == -1)
            {
                codec3_fio_write_register(coreIdx, W5_COMBINED_BACKBONE_BUS_CTRL, 0x00);
                VLOG_ERR("VpuReset Error = %d\n", pAttr->supportBackbone);
                return RETCODE_VPU_RESPONSE_TIMEOUT;
            }
        }
    }
    else
    {
        codec3_fio_write_register(coreIdx, W5_GDI_BUS_CTRL, 0x100);
        if (codec3_wait_bus_busy(coreIdx, __VPU_BUSY_TIMEOUT, W5_GDI_BUS_STATUS) == -1)
        {
            codec3_fio_write_register(coreIdx, W5_GDI_BUS_CTRL, 0x00);
            VLOG_ERR("VpuReset Error = %d\n", pAttr->supportBackbone);
            return RETCODE_VPU_RESPONSE_TIMEOUT;
        }
    }

    switch (resetMode)
    {
        case SW_RESET_ON_BOOT:
        case SW_RESET_FORCE:
        case SW_RESET_SAFETY:
            val = 0xfffffff;
            break;
        default:
            RETURN_ERR(1975, RETCODE_UNKNOW_PARAM);
    }

    if (val)
    {
        VpuWriteReg(coreIdx, W5_VPU_RESET_REQ, val);
        if (codec3_wait_vpu_busy(coreIdx, __VPU_BUSY_TIMEOUT, W5_VPU_RESET_STATUS) == -1)
        {
            VpuWriteReg(coreIdx, W5_VPU_RESET_REQ, 0);
            codec3_log(coreIdx, W5_RESET_VPU, 2);
            return RETCODE_VPU_RESPONSE_TIMEOUT;
        }
        VpuWriteReg(coreIdx, W5_VPU_RESET_REQ, 0);
    }

    if (pAttr->supportBackbone == TRUE)
    {
        if (pAttr->supportDualCore == TRUE)
        {
            codec3_fio_write_register(coreIdx, W5_BACKBONE_BUS_CTRL_VCORE0, 0x00);
            codec3_fio_write_register(coreIdx, W5_BACKBONE_BUS_CTRL_VCORE1, 0x00);
        }
        else
        {
            codec3_fio_write_register(coreIdx, W5_COMBINED_BACKBONE_BUS_CTRL, 0x00);
        }
    }
    else
    {
        codec3_fio_write_register(coreIdx, W5_GDI_BUS_CTRL, 0x00);
    }

    if (resetMode != SW_RESET_ON_BOOT)
    {
        val = 5;
        while ((ret = Wave5VpuSleepWake(coreIdx, FALSE, NULL, 0, TRUE)) != RETCODE_SUCCESS)
        {
            if (--val == 0)
            {
                VLOG_ERR("wake up time out\n");
                return ret;
            }
            CamOsMsDelay(10);
        }
    }

    return ret;
}

RetType Wave5VpuDecFiniSeq(CodecInst *instance)
{
    u32 uVar3;

    Wave5BitIssueCommand(instance,0x20);
    if (codec3_wait_vpu_busy(instance->coreIdx,__VPU_BUSY_TIMEOUT,0x70) != -1)
    {
        uVar3 = codec3_read_register(instance->coreIdx,0x108);
        if (uVar3 == 0)
        {
            uVar3 = codec3_read_register(instance->coreIdx,0x10c);
            if (uVar3 == 1)
                return RETCODE_FAILURE;
            if (uVar3 == 0x1000)
                return RETCODE_VPU_STILL_RUNNING;
            if (-1 < ven_log_filters[0xe].log_level)
                CamOsPrintf("[ven-e][%s] FAIL_REASON = 0x%x\n", ven_log_filters[0xe].tag_str, uVar3);
            if (uVar3 == 0x40)
                return RETCODE_MEMORY_ACCESS_VIOLATION;
            if (uVar3 == 0x20000)
                return RETCODE_VPU_RESPONSE_TIMEOUT;
            if (uVar3 != 0x10000)
            {
                if (uVar3 == 0x200000)
                    return RETCODE_ERROR_FW_FATAL;
                return RETCODE_FAILURE;
            }
            return RETCODE_VLC_BUF_FULL;
        }
        return RETCODE_SUCCESS;
    }
    return RETCODE_VPU_RESPONSE_TIMEOUT;
}

RetType Wave5VpuDecSetBitstreamFlag(CodecInst *instance, uint32 running, uint32 eos, uint32 explictEnd)
{
    DecInfo *pDecoderInfomation = &instance->CodecInfo->decInfo;
    BitStreamMode bsMode = (BitStreamMode)pDecoderInfomation->openInfo.bitstreamMode;

    pDecoderInfomation->endOfStream = (eos == 1) ? TRUE : FALSE;

    if (bsMode == BS_MODE_INTERRUPT)
    {
        if (pDecoderInfomation->endOfStream == TRUE)
            explictEnd = TRUE;

        VpuWriteReg(instance->coreIdx, W5_BS_OPTION, (pDecoderInfomation->endOfStream << 1) | explictEnd);
        VpuWriteReg(instance->coreIdx, W5_BS_WR_PTR, pDecoderInfomation->streamWriteAddr);

        Wave5BitIssueCommand(instance, W5_UPDATE_BS);
        if (codec3_wait_vpu_busy(instance->coreIdx, __VPU_BUSY_TIMEOUT, W5_VPU_BUSY_STATUS) == -1)
        {
            return RETCODE_VPU_RESPONSE_TIMEOUT;
        }

        if (VpuReadReg(instance->coreIdx, W5_RET_SUCCESS) == FALSE)
        {
            return RETCODE_FAILURE;
        }
    }

    return RETCODE_SUCCESS;
}

RetType Wave5DecClrDispFlag(CodecInst *instance, uint32 index)
{
    RetType RVar1;
    u32 uVar2;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar3;
    paVar3 = instance->CodecInfo;
    codec3_write_register(instance->coreIdx,0x11c,1 << (index & 0xff));
    codec3_write_register(instance->coreIdx,0x118,0);
    RVar1 = SendQuery(instance,UPDATE_DISP_FLAG);
    if (RVar1 != RETCODE_SUCCESS)
    {
        if (-1 < ven_log_filters[0xe].log_level)
        {
            CamOsPrintf("[ven-e][%s] Wave5DecClrDispFlag QUERY FAILURE\n",ven_log_filters[0xe].tag_str);
        }
        return RETCODE_QUERY_FAILURE;
    }
    uVar2 = codec3_read_register(instance->coreIdx,(paVar3->encInfo).frameBufPool[8].bufY);
    (paVar3->encInfo).frameBufPool[7].size = uVar2;
    return RETCODE_SUCCESS;
}

RetType Wave5DecSetDispFlag(CodecInst *instance, uint32 index)
{
    RetType ret = RETCODE_SUCCESS;

    VpuWriteReg(instance->coreIdx, W5_CMD_DEC_CLR_DISP_IDC, 0);
    VpuWriteReg(instance->coreIdx, W5_CMD_DEC_SET_DISP_IDC, (1 << index));
    ret = SendQuery(instance, UPDATE_DISP_FLAG);

    return ret;
}

int32 Wave5VpuWaitInterrupt(CodecInst *instance, int32 timeout, uint32 pending)
{
    int32 reason = -1;

    reason = codec3_wait_interrupt(instance->coreIdx, instance->instIndex, timeout);

    return reason;
}

RetType Wave5VpuClearInterrupt(uint32 coreIdx, uint32 flags)
{
    uint32 interruptReason;

    interruptReason = VpuReadReg(coreIdx, W5_VPU_VINT_REASON_USR);
    interruptReason &= ~flags;
    VpuWriteReg(coreIdx, W5_VPU_VINT_REASON_USR, interruptReason);

    return RETCODE_SUCCESS;
}

RetType Wave5VpuDecGetRdPtr(CodecInst *instance, PhyAddr *rdPtr)
{
    RetType ret = RETCODE_SUCCESS;

    ret = SendQuery(instance, GET_BS_RD_PTR);

    if (ret != RETCODE_SUCCESS)
        return RETCODE_QUERY_FAILURE;

    *rdPtr = VpuReadReg(instance->coreIdx, W5_RET_QUERY_DEC_BS_RD_PTR);

    return RETCODE_SUCCESS;
}

RetType Wave5VpuGetBwReport(CodecInst *instance, VPUBWData *bwMon)
{
    RetType ret = RETCODE_SUCCESS;
    int32 coreIdx;

    coreIdx = instance->coreIdx;

    ret = SendQuery(instance, GET_BW_REPORT);
    if (ret != RETCODE_SUCCESS)
    {
        if (VpuReadReg(coreIdx, W5_RET_FAIL_REASON) == WAVE5_SYSERR_RESULT_NOT_READY)
            return RETCODE_REPORT_NOT_READY;
        else
            return RETCODE_QUERY_FAILURE;
    }

    bwMon->prpBwRead = VpuReadReg(coreIdx, RET_QUERY_BW_PRP_AXI_READ) * 16;
    bwMon->prpBwWrite = VpuReadReg(coreIdx, RET_QUERY_BW_PRP_AXI_WRITE) * 16;
    bwMon->fbdYRead = VpuReadReg(coreIdx, RET_QUERY_BW_FBD_Y_AXI_READ) * 16;
    bwMon->fbcYWrite = VpuReadReg(coreIdx, RET_QUERY_BW_FBC_Y_AXI_WRITE) * 16;
    bwMon->fbdCRead = VpuReadReg(coreIdx, RET_QUERY_BW_FBD_C_AXI_READ) * 16;
    bwMon->fbcCWrite = VpuReadReg(coreIdx, RET_QUERY_BW_FBC_C_AXI_WRITE) * 16;
    bwMon->priBwRead = VpuReadReg(coreIdx, RET_QUERY_BW_PRI_AXI_READ) * 16;
    bwMon->priBwWrite = VpuReadReg(coreIdx, RET_QUERY_BW_PRI_AXI_WRITE) * 16;
    bwMon->secBwRead = VpuReadReg(coreIdx, RET_QUERY_BW_SEC_AXI_READ) * 16;
    bwMon->secBwWrite = VpuReadReg(coreIdx, RET_QUERY_BW_SEC_AXI_WRITE) * 16;
    bwMon->procBwRead = VpuReadReg(coreIdx, RET_QUERY_BW_PROC_AXI_READ) * 16;
    bwMon->procBwWrite = VpuReadReg(coreIdx, RET_QUERY_BW_PROC_AXI_WRITE) * 16;

    return RETCODE_SUCCESS;
}

RetType Wave5VpuGetDebugInfo(CodecInst *instance, VPUDebugInfo *info)
{
    RetType ret = RETCODE_SUCCESS;
    int32 coreIdx;

    coreIdx = instance->coreIdx;

    ret = SendQuery(instance, GET_DEBUG_INFO);
    if (ret != RETCODE_SUCCESS)
    {
        if (VpuReadReg(coreIdx, W5_RET_FAIL_REASON) == WAVE5_SYSERR_RESULT_NOT_READY)
            return RETCODE_REPORT_NOT_READY;
        else
            return RETCODE_QUERY_FAILURE;
    }

    info->priReason = VpuReadReg(coreIdx, W5_RET_QUERY_DEBUG_PRI_REASON);

    return RETCODE_SUCCESS;
}

RetType Wave5VpuEncUpdateBS(CodecInst *instance, uint32 updateNewBsbuf)
{
    u32 uVar1;
    unsigned long coreIdx;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar4;
    paVar4 = instance->CodecInfo;
    coreIdx = instance->coreIdx;
    uVar1 = codec3_convert_endian(coreIdx,((paVar4->encInfo).openInfo)->streamEndian);
    codec3_write_register(coreIdx,0x118,(paVar4->encInfo).streamReadAddr);
    codec3_write_register(coreIdx,0x11c,(paVar4->decInfo).openInfo.coreIdx);
    codec3_write_register(coreIdx,0x120,~uVar1 & 0xf | (paVar4->decInfo).frameBufPool[0x38].size << 6) ;
    Wave5BitIssueCommand(instance,0x8000);
    if (codec3_wait_vpu_busy(instance->coreIdx,__VPU_BUSY_TIMEOUT,0x70) == -1)
        return RETCODE_VPU_RESPONSE_TIMEOUT;
    uVar1 = codec3_read_register(instance->coreIdx,0x108);
    return (RetType)(uVar1 == 0);
}

RetType Wave5VpuEncGetRdWrPtr(CodecInst *instance, PhyAddr *rdPtr, PhyAddr *wrPtr)
{
    EncInfo *pEncInfo = &instance->CodecInfo->encInfo;
    RetType ret = RETCODE_SUCCESS;

    VpuWriteReg(instance->coreIdx, W5_CMD_ENC_REASON_SEL, pEncInfo->encWrPtrSel);
    ret = SendQuery(instance, GET_BS_WR_PTR);

    if (ret != RETCODE_SUCCESS)
        return RETCODE_QUERY_FAILURE;

    *rdPtr = VpuReadReg(instance->coreIdx, W5_RET_ENC_RD_PTR);
    *wrPtr = VpuReadReg(instance->coreIdx, W5_RET_ENC_WR_PTR);

    return RETCODE_SUCCESS;
}

RetType Wave5VpuBuildUpEncParam(void *pmhalHandle, CodecInst *instance, EncOpenInfo *param)
{
    u32 uVar1;
    int iVar2;
    int32 iVar4;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar6;
    RetType RVar7;
    vpuBuffer_t vb;
    paVar6 = instance->CodecInfo;
    iVar2 = instance->coreIdx;
    (paVar6->encInfo).streamReadAddrReg = 0x114;
    (paVar6->encInfo).streamWriteAddrReg = 0x118;
    (paVar6->encInfo).curPC = 4;
    (paVar6->encInfo).inBusyFlagAddr = 0x70;
    if ((1 << (param->bitstreamFormat & 0xff) & g_VpuCoreAttributes[iVar2].supportEncoders) == 0)
        return RETCODE_NOT_SUPPORTED_FEATURE;
    if (param->bitstreamFormat == STD_HEVC)
    {
        instance->codecMode = 1;
    }
    else
    {
        if (param->bitstreamFormat != STD_SVAC)
        {
            if (param->bitstreamFormat != STD_AVC)
                goto LAB_00075ca0;
            iVar4 = 3;
        }
        else
            iVar4 = 0x21;
        instance->codecMode = iVar4;
    }
LAB_00075ca0:
    vb.size = (uint32)pmhalHandle;
    vb.phys_addr = (unsigned long)instance;
    vb.base = (unsigned long)param;
    memset(&(paVar6->encInfo).vbTemp,0,0x10);
    codec3_write_register(instance->coreIdx,0x114,(paVar6->encInfo).vbWork.phys_addr);
    codec3_write_register(instance->coreIdx,0x118,0x20000);
    uVar1 = codec3_convert_endian(instance->coreIdx,param->streamEndian);
    codec3_write_register (instance->coreIdx,0x124, param->lineBufIntEnFlag << 6 | param->lowLatencyMode << 7 | ~uVar1 & 0xf);
    codec3_write_register(instance->coreIdx,0x13c,3);
    uVar1 = param->srcReleaseIntEnable << 2;
    if (instance->productId == 6)
    {
        codec3_write_register(instance->coreIdx,0x148,param->subFrameSyncMode >> 1);
        uVar1 = uVar1 | (param->subFrameSyncMode & 1U) << 1 | param->subFrameSyncEnable;
    }
    codec3_write_register(instance->coreIdx,0x128,uVar1);
    iVar2 = codec3_get_sram_memory(instance->coreIdx,&vb);
    if (iVar2 < 0)
        return RETCODE_INSUFFICIENT_RESOURCE;
    codec3_write_register(instance->coreIdx,0x140,vb.phys_addr);
    codec3_write_register(instance->coreIdx,0x144,vb.size);
    codec3_write_register(instance->coreIdx,0x70,1);
    codec3_write_register(instance->coreIdx,0x108,0);
    codec3_write_register(instance->coreIdx,0x194,1);
    Wave5BitIssueCommand(instance,8);
    iVar2 = codec3_wait_vpu_busy(instance->coreIdx,__VPU_BUSY_TIMEOUT,0x70);
    if (iVar2 == -1)
    {
        if (instance->logEnFlag != 0)
            codec3_log(instance->coreIdx,8,2);
        codec3_free_dma_memory(pmhalHandle,instance->coreIdx,&(paVar6->encInfo).vbWork);
        return RETCODE_VPU_RESPONSE_TIMEOUT;
    }
    uVar1 = codec3_read_register(instance->coreIdx,0x108);
    if (uVar1 != 0)
    {
        RVar7 = RETCODE_SUCCESS;
        goto LAB_00075e02;
    }
    codec3_free_dma_memory(pmhalHandle,instance->coreIdx,&(paVar6->encInfo).vbWork);
    uVar1 = codec3_read_register(instance->coreIdx,0x10c);
    if (uVar1 != 1)
    {
        if (-1 < ven_log_filters[0xe].log_level)
            CamOsPrintf("[ven-e][%s] %s FAIL_REASON = 0x%x\n", ven_log_filters[0xe].tag_str, __FUNCTION__, uVar1);
        if (uVar1 == 2)
        {
            RVar7 = RETCODE_INVALID_SFS_INSTANCE;
            goto LAB_00075e02;
        }
        if (uVar1 == 0x20000)
        {
            RVar7 = RETCODE_VPU_RESPONSE_TIMEOUT;
            goto LAB_00075e02;
        }
        if (uVar1 == 0x200000)
        {
            RVar7 = RETCODE_ERROR_FW_FATAL;
            goto LAB_00075e02;
        }
    }
    RVar7 = RETCODE_FAILURE;
LAB_00075e02:
    (paVar6->encInfo).streamReadAddr = param->bitstreamBuffer;
    (paVar6->encInfo).streamWriteAddr = param->bitstreamBuffer;
    (paVar6->encInfo).lineBufIntEnFlag = param->lineBufIntEnFlag;
    (paVar6->encInfo).startOfStreamBufAddr = param->bitstreamBuffer;
    (paVar6->encInfo).streamBufSize = param->bitstreamBufferSize;
    (paVar6->encInfo).endOfStreamBufAddr = param->bitstreamBuffer + param->bitstreamBufferSize;
    (paVar6->encInfo).streamBufTobeReadStartAddr = param->bitstreamBuffer;
    (paVar6->encInfo).streamBufTobeReadSize = param->bitstreamBufferSize;
    (paVar6->encInfo).streamBufTobeReadEndAddr = param->bitstreamBuffer + param->bitstreamBufferSize;
    (paVar6->encInfo).stride = 0;
    (paVar6->encInfo).vpuBufFrame.size = 0;
    (paVar6->encInfo).vpuBufPPU.size = 0;
    (paVar6->encInfo).frmAllocateExt = 0;
    (paVar6->encInfo).ppuAllocateExt = 0;
    (paVar6->encInfo).InitObtainedInfo = 0;
    uVar1 = codec3_read_register(instance->coreIdx,0x1044);
    (paVar6->encInfo).productCode = uVar1;
    (paVar6->encInfo).subFrameSyncConfig.subFrameSyncMode = param->subFrameSyncMode;
    (paVar6->encInfo).subFrameSyncConfig.subFrameSyncOn = param->subFrameSyncEnable;
    return RVar7;
}

RetType Wave5VpuEncInitSeq(CodecInst *instance)
{
    u32 uVar1;
    int iVar2;
    u32 uVar3;
    u32 uVar4;
    MirrorDirectType MVar5;
    u32 uVar6;
    uint32 uVar7;
    EncOpenInfo *pEVar8;
    unsigned long coreIdx;
    int iVar9;
    RcMode RVar10;
    CustomGopPicParam *pCVar11;
    u32 uVar12;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar13;
    int iVar14;
    int iVar15;
    bool bVar16;
    paVar13 = instance->CodecInfo;
    coreIdx = instance->coreIdx;
    pEVar8 = (paVar13->encInfo).openInfo;
    if ((pEVar8->EncStdParam).avcParam.frameCropLeft == 0)
    {
        codec3_write_register(coreIdx,0x104,1);
        codec3_write_register(coreIdx,0x11c,(pEVar8->EncStdParam).waveParam.gopParam.customGopSize);
        iVar9 = 0;
        pCVar11 = (pEVar8->EncStdParam).waveParam.gopParam.picParam;
        while( true )
        {
            iVar2 = iVar9 + 0x48;
            if ((pEVar8->EncStdParam).waveParam.gopParam.customGopSize <= iVar9) break;
            iVar9 = iVar9 + 1;
            codec3_write_register (coreIdx,iVar2 * 4, pCVar11->picType | pCVar11->picQp << 6 | pCVar11->pocOffset << 2 | pCVar11->numRefPicL0 << 0xc | pCVar11->temporalId << 0x18 | (pCVar11->refPocL0 & 0x1fU) << 0xe | (pCVar11->refPocL1 & 0x1fU) << 0x13);
            pCVar11 = pCVar11 + 1;
        }
        uVar12 = iVar2 * 4;
        for (; iVar9 < 8; iVar9 = iVar9 + 1)
        {
            codec3_write_register(coreIdx,uVar12,0);
            uVar12 = uVar12 + 4;
        }
        Wave5BitIssueCommand(instance,0x200);
        iVar9 = codec3_wait_vpu_busy(coreIdx,__VPU_BUSY_TIMEOUT,0x70);
        if (iVar9 == -1) goto LAB_0006d25e;
    }
    if ((paVar13->encInfo).rotatEnFlag == 1)
    {
        iVar9 = (paVar13->encInfo).rotatAngle;
        if (iVar9 == 0xb4)
        {
            uVar12 = 5;
        }
        else if (iVar9 == 0x10e)
        {
            uVar12 = 7;
        }
        else if (iVar9 == 0x5a)
        {
            uVar12 = 3;
        }
        else
        {
            uVar12 = 0;
        }
    }
    else
    {
        uVar12 = 0;
    }
    if ((paVar13->encInfo).mirrorEnFlag == 1)
    {
        MVar5 = (paVar13->encInfo).mirrorDirectInfo;
        if (MVar5 == MIRDIR_HOR)
        {
            uVar12 = uVar12 | 0x11;
        }
        else if (MVar5 == MIRDIR_HOR_VER)
        {
            uVar12 = uVar12 | 0x19;
        }
        else if (MVar5 == MIRDIR_VER)
        {
            uVar12 = uVar12 | 9;
        }
    }
    uVar1 = pEVar8->picHeight;
    uVar6 = pEVar8->picWidth;
    if (instance->codecMode == 3)
    {
        uVar3 = uVar6 + 0xf & 0xfffffff0;
        uVar4 = uVar1 + 0xf & 0xfffffff0;
    }
    else
    {
        uVar3 = uVar6 + 0x1f & 0xffffffe0;
        uVar4 = uVar1 + 0x1f & 0xffffffe0;
    }
    if (((uVar12 != 0) && (((paVar13->encInfo).rotatAngle != 0xb4 || ((paVar13->encInfo).mirrorDirectInfo != MIRDIR_HOR_VER)))) && ((uVar6 != uVar3 || (uVar1 != uVar4))))
    {
        CalcEncCropInfo(instance,&(pEVar8->EncStdParam).waveParam,uVar12,uVar6,uVar1);
    }
    codec3_write_register(coreIdx,0x104,0);
    codec3_write_register(coreIdx,0x11c,pEVar8->picWidth | pEVar8->picHeight << 0x10);
    codec3_write_register(coreIdx,0x120,0);
    uVar7 = (pEVar8->EncStdParam).waveParam.useLongTerm;
    iVar2 = (pEVar8->EncStdParam).mp4Param.mp4IntraDcVlcThr;
    iVar9 = (pEVar8->EncStdParam).mp4Param.mp4Verid;
    uVar1 = (pEVar8->EncStdParam).mp4Param.mp4DataPartitionEnable;
    if (instance->codecMode == 0x21)
    {
        uVar1 = iVar9 << 0xe | iVar2 << 3 | uVar1 | (pEVar8->EncStdParam).waveParam.svcEnable << 0x1c | (pEVar8->EncStdParam).waveParam.saoEnable << 0x18 | uVar7 << 0x15 | (pEVar8->EncStdParam).waveParam.svcMode << 0x1d;
    }
    else
    {
        iVar14 = (pEVar8->EncStdParam).waveParam.scalingListEnable;
        if (instance->codecMode == 3)
        {
            uVar6 = uVar7 << 0x15 | iVar14 << 0x16;
            uVar1 = iVar9 << 0xe | iVar2 << 3 | uVar1;
        }
        else
        {
            uVar6 = uVar7 << 0x15 | (pEVar8->EncStdParam).waveParam.strongIntraSmoothEnable << 0x1b | iVar14 << 0x16 | (pEVar8->EncStdParam).waveParam.tmvpEnable << 0x17 | (pEVar8->EncStdParam).waveParam.saoEnable << 0x18 | (pEVar8->EncStdParam).waveParam.skipIntraTrans << 0x19 | (pEVar8->EncStdParam).mp4Param.mp4ReversibleVlcEnable << 0x1e;
            uVar1 = (pEVar8->EncStdParam).mp4Param.mp4HecEnable << 0xc | iVar2 << 3 | uVar1 | iVar9 << 0xe ;
        }
        uVar1 = uVar1 | uVar6;
    }
    codec3_write_register(coreIdx,0x124,uVar1);
    iVar9 = (pEVar8->EncStdParam).waveParam.disableDeblk;
    if (instance->codecMode == 0x21)
    {
        uVar1 = ((pEVar8->EncStdParam).waveParam.chromaAcQpOffset & 0x1fU) << 0x13 | ((pEVar8->EncStdParam).waveParam.chromaDcQpOffset & 0x1fU) << 0xe | iVar9 << 5 | ((pEVar8->EncStdParam).waveParam.lumaDcQpOffset & 0x1fU) << 0x18;
    }
    else
    {
        uVar1 = (pEVar8->EncStdParam).avcParam.audEnable | (pEVar8->EncStdParam).waveParam.lfCrossSliceBoundaryEnable << 2 | (pEVar8->EncStdParam).avcParam.frameCroppingFlag << 1 | ((pEVar8->EncStdParam).waveParam.weightPredEnable & 1) << 3 | (pEVar8->EncStdParam).waveParam.wppEnable << 4 | iVar9 << 5 | (pEVar8->EncStdParam).waveParam.transform8x8Enable << 0x1d | (pEVar8->EncStdParam).waveParam.entropyCodingMode << 0x1e | ((pEVar8->EncStdParam).waveParam.betaOffsetDiv2 & 0xfU) << 6 | ((pEVar8->EncStdParam).waveParam.tcOffsetDiv2 & 0xfU) << 10 | ((pEVar8->EncStdParam).waveParam.chromaCbQpOffset & 0x1fU) << 0xe | ((pEVar8->EncStdParam).waveParam.chromaCrQpOffset & 0x1fU) << 0x13;
    }
    codec3_write_register(coreIdx,0x128,uVar1);
    codec3_write_register(coreIdx,300,(pEVar8->EncStdParam).avcParam.frameCropLeft);
    codec3_write_register (coreIdx,0x130, (pEVar8->EncStdParam).avcParam.level << 9 | (pEVar8->EncStdParam).avcParam.frameCropTop << 3 | (pEVar8->EncStdParam).avcParam.frameCropRight | (pEVar8->EncStdParam).avcParam.frameCropBottom << 0x10);
    codec3_write_register (coreIdx,0x13c, (pEVar8->EncStdParam).waveParam.customMDEnable << 0x14 | (pEVar8->EncStdParam).waveParam.customLambdaEnable << 0x15 | (pEVar8->EncStdParam).waveParam.monochromeEnable << 0x16 | (pEVar8->EncStdParam).waveParam.useRecommendEncParam | (pEVar8->EncStdParam).waveParam.lambdaScalingEnable << 3 | (pEVar8->EncStdParam).waveParam.rdoSkip << 2 | (pEVar8->EncStdParam).waveParam.coefClearDisable << 4 | (pEVar8->EncStdParam).waveParam.cuSizeMode << 5 | (pEVar8->EncStdParam).waveParam.intraNxNEnable << 8 | (pEVar8->EncStdParam).waveParam.maxNumMerge << 0x12);
    if (instance->codecMode == 3)
    {
        iVar9 = (pEVar8->EncStdParam).waveParam.intraMbRefreshArg;
        uVar1 = (pEVar8->EncStdParam).waveParam.intraMbRefreshMode;
    }
    else
    {
        iVar9 = (pEVar8->EncStdParam).waveParam.intraRefreshArg;
        uVar1 = (pEVar8->EncStdParam).waveParam.intraRefreshMode;
    }
    codec3_write_register(coreIdx,0x148,uVar1 | iVar9 << 0x10);
    codec3_write_register(coreIdx,0x150,pEVar8->frameRateInfo);
    codec3_write_register(coreIdx,0x154,pEVar8->bitRate);
    codec3_write_register (coreIdx,0x16c, (u32)(u8)pEVar8->s8IQpDelta | (pEVar8->bitrateChangePosition & 0x7fU) << 8 | (u32)(u8)pEVar8->u32MaxIPProp << 0xf | (pEVar8->u32MinStillPercent & 0x7f) << 0x17 | (u32)pEVar8->u8GradientLevel << 0x1e);
    codec3_write_register(coreIdx,0x1c4,pEVar8->u32MaxIFrmSize);
    codec3_write_register(coreIdx,0x1c8,pEVar8->u32MaxPFrmSize);
    codec3_write_register(coreIdx,0x180,pEVar8->u32IFrmSizeThr);
    codec3_write_register(coreIdx,0x1b8,pEVar8->u32PFrmSizeThr);
    iVar9 = (pEVar8->EncStdParam).waveParam.hvsQpScale;
    bVar16 = instance->codecMode == 3;
    if (bVar16)
    {
        iVar2 = (pEVar8->EncStdParam).waveParam.mbLevelRcEnable;
    }
    else
    {
        iVar2 = (pEVar8->EncStdParam).waveParam.cuLevelRCEnable;
    }
    uVar6 = (pEVar8->EncStdParam).waveParam.hvsQPEnable << 2;
    iVar15 = (pEVar8->EncStdParam).waveParam.bitAllocMode;
    RVar10 = pEVar8->rcMode;
    iVar14 = (pEVar8->EncStdParam).waveParam.roiEnable;
    uVar1 = (pEVar8->EncStdParam).waveParam.initialRcQp;
    if (bVar16)
    {
        uVar6 = pEVar8->rcEnable | uVar6 | iVar2 << 1 | iVar9 << 4;
    }
    else
    {
        uVar6 = uVar6 | iVar2 << 1 | pEVar8->rcEnable | iVar9 << 4;
    }
    iVar9 = ((int)(pEVar8->vbvBufferSize) / (int)(10));
    codec3_write_register (coreIdx,0x158, uVar6 | iVar15 << 8 | RVar10 << 9 | iVar14 << 0xd | (uVar1 & 0x3f) << 0xe | iVar9 << 0x14);
    codec3_write_register (coreIdx,0x15c, (pEVar8->EncStdParam).waveParam.minQpI | (pEVar8->EncStdParam).waveParam.maxDeltaQp << 0xc | (pEVar8->EncStdParam).waveParam.maxQpI << 6 | pEVar8->u32MotionSensitivity << 0x12 | (u32)pEVar8->u8MotionResponseLevel << 0x1a);
    codec3_write_register (coreIdx,0x168, (pEVar8->EncStdParam).waveParam.minQpP | (pEVar8->EncStdParam).waveParam.minQpB << 0xc | (pEVar8->EncStdParam).waveParam.maxQpP << 6 | (pEVar8->EncStdParam).waveParam.maxQpB << 0x12 | (u32)pEVar8->u8MdDownSpeedRatio << 0x18 | (u32)pEVar8->u8StillBitrateCompensate << 0x1c);
    codec3_write_register (coreIdx,0x160, (pEVar8->EncStdParam).waveParam.fixedBitRatio[2] << 0x10 | (pEVar8->EncStdParam).waveParam.fixedBitRatio[1] << 8 | (pEVar8->EncStdParam).waveParam.fixedBitRatio[0] | (pEVar8->EncStdParam).waveParam.fixedBitRatio[3] << 0x18);
    codec3_write_register (coreIdx,0x164, (pEVar8->EncStdParam).waveParam.fixedBitRatio[6] << 0x10 | (pEVar8->EncStdParam).waveParam.fixedBitRatio[5] << 8 | (pEVar8->EncStdParam).waveParam.fixedBitRatio[4] | (pEVar8->EncStdParam).waveParam.fixedBitRatio[7] << 0x18);
    codec3_write_register(coreIdx,0x170,uVar12);
    uVar12 = instance->codecMode;
    bVar16 = uVar12 != 3;
    if (bVar16)
    {
        uVar12 = 0;
    }
    if (!bVar16)
    {
        uVar12 = (pEVar8->EncStdParam).waveParam.s2fmeDisable;
    }
    if (!bVar16)
    {
        uVar12 = uVar12 << 0x1d;
    }
    codec3_write_register (coreIdx,0x1a8, uVar12 | (pEVar8->EncStdParam).waveParam.bgDetectEnable | (pEVar8->EncStdParam).waveParam.bgThrMeanDiff << 10 | (pEVar8->EncStdParam).waveParam.bgThrDiff << 1 | (pEVar8->EncStdParam).waveParam.bgLambdaQp << 0x12 | ((pEVar8->EncStdParam).waveParam.bgDeltaQp & 0x1fU) << 0x18);
    if ((instance->codecMode & 0xfffffffdU) == 1)
    {
        codec3_write_register(coreIdx,0x1ac,(pEVar8->EncStdParam).waveParam.customLambdaAddr);
        codec3_write_register (coreIdx,0x134, (pEVar8->EncStdParam).avcParam.profile | (pEVar8->EncStdParam).waveParam.confWinBot << 0x10);
        codec3_write_register (coreIdx,0x138, (pEVar8->EncStdParam).waveParam.confWinLeft | (pEVar8->EncStdParam).waveParam.confWinRight << 0x10);
        if (instance->codecMode == 3)
        {
            iVar9 = (pEVar8->EncStdParam).waveParam.avcSliceArg;
            uVar12 = (pEVar8->EncStdParam).waveParam.avcSliceMode;
        }
        else
        {
            iVar9 = (pEVar8->EncStdParam).waveParam.independSliceModeArg;
            uVar12 = (pEVar8->EncStdParam).waveParam.independSliceMode;
        }
        codec3_write_register(coreIdx,0x140,uVar12 | iVar9 << 0x10);
        codec3_write_register(coreIdx,0x1b0,(pEVar8->EncStdParam).waveParam.userScalingListAddr);
        codec3_write_register(coreIdx,0x174,(pEVar8->EncStdParam).waveParam.numUnitsInTick);
        codec3_write_register(coreIdx,0x178,(pEVar8->EncStdParam).waveParam.timeScale);
        codec3_write_register(coreIdx,0x17c,(pEVar8->EncStdParam).waveParam.numTicksPocDiffOne);
    }
    if (instance->codecMode == 1)
    {
        codec3_write_register (coreIdx,0x184, ((pEVar8->EncStdParam).waveParam.pu04IntraPlanarDeltaRate & 0xffU) << 8 | (u32)*(u8 *)((int)&pEVar8->EncStdParam + 0x220) | (pEVar8->EncStdParam).waveParam.pu04IntraAngleDeltaRate << 0x18 | (u32)*(u8 *)((int)&pEVar8->EncStdParam + 0x234) << 0x10);
        codec3_write_register (coreIdx,0x188, ((pEVar8->EncStdParam).waveParam.pu08IntraPlanarDeltaRate & 0xffU) << 8 | (u32)*(u8 *)((int)&pEVar8->EncStdParam + 0x224) | (pEVar8->EncStdParam).waveParam.pu08IntraAngleDeltaRate << 0x18 | (u32)*(u8 *)((int)&pEVar8->EncStdParam + 0x240) << 0x10);
        codec3_write_register (coreIdx,0x18c, ((pEVar8->EncStdParam).waveParam.pu16IntraPlanarDeltaRate & 0xffU) << 8 | (u32)*(u8 *)((int)&pEVar8->EncStdParam + 0x228) | (pEVar8->EncStdParam).waveParam.pu16IntraAngleDeltaRate << 0x18 | (u32)*(u8 *)((int)&pEVar8->EncStdParam + 0x24c) << 0x10);
        codec3_write_register (coreIdx,400, ((pEVar8->EncStdParam).waveParam.pu32IntraPlanarDeltaRate & 0xffU) << 8 | (u32)*(u8 *)((int)&pEVar8->EncStdParam + 0x22c) | (pEVar8->EncStdParam).waveParam.pu32IntraAngleDeltaRate << 0x18 | (u32)*(u8 *)((int)&pEVar8->EncStdParam + 600) << 0x10);
        codec3_write_register (coreIdx,0x194, ((pEVar8->EncStdParam).waveParam.cu08InterDeltaRate & 0xffU) << 8 | (u32)*(u8 *)((int)&pEVar8->EncStdParam + 0x268) << 0x10 | (u32)*(u8 *)((int)&pEVar8->EncStdParam + 0x260));
        codec3_write_register (coreIdx,0x198, ((pEVar8->EncStdParam).waveParam.cu16InterDeltaRate & 0xffU) << 8 | (u32)*(u8 *)((int)&pEVar8->EncStdParam + 0x274) << 0x10 | (u32)*(u8 *)((int)&pEVar8->EncStdParam + 0x26c));
        codec3_write_register (coreIdx,0x19c, ((pEVar8->EncStdParam).waveParam.cu32InterDeltaRate & 0xffU) << 8 | (u32)*(u8 *)((int)&pEVar8->EncStdParam + 0x280) << 0x10 | (u32)*(u8 *)((int)&pEVar8->EncStdParam + 0x278));
        codec3_write_register (coreIdx,0x144, (pEVar8->EncStdParam).waveParam.dependSliceMode | (pEVar8->EncStdParam).waveParam.dependSliceModeArg << 0x10);
        codec3_write_register (coreIdx,0x1a0, (pEVar8->EncStdParam).waveParam.nrYEnable | (pEVar8->EncStdParam).waveParam.nrCrEnable << 2 | (pEVar8->EncStdParam).waveParam.nrCbEnable << 1 | (pEVar8->EncStdParam).waveParam.nrNoiseEstEnable << 3 | (pEVar8->EncStdParam).waveParam.nrNoiseSigmaY << 4 | (pEVar8->EncStdParam).waveParam.nrNoiseSigmaCb << 0xc | (pEVar8->EncStdParam).waveParam.nrNoiseSigmaCr << 0x14);
        codec3_write_register (coreIdx,0x1a4, (pEVar8->EncStdParam).waveParam.nrIntraWeightY | (pEVar8->EncStdParam).waveParam.nrIntraWeightCr << 10 | (pEVar8->EncStdParam).waveParam.nrIntraWeightCb << 5 | (pEVar8->EncStdParam).waveParam.nrInterWeightY << 0xf | (pEVar8->EncStdParam).waveParam.nrInterWeightCb << 0x14 | (pEVar8->EncStdParam).waveParam.nrInterWeightCr << 0x19);
    }
    Wave5BitIssueCommand(instance,0x200);
    iVar9 = codec3_wait_vpu_busy(coreIdx,__VPU_BUSY_TIMEOUT,0x70);
    if (iVar9 != -1)
    {
        uVar12 = codec3_read_register(coreIdx,0x108);
        if (uVar12 != 0)
        {
            return RETCODE_SUCCESS;
        }
        uVar12 = codec3_read_register(instance->coreIdx,0x10c);
        if (uVar12 == 1)
        {
            return RETCODE_QUEUEING_FAILURE;
        }
        if (-1 < ven_log_filters[0xe].log_level)
        {
            CamOsPrintf("[ven-e][%s] %s FAIL_REASON = 0x%x\n",ven_log_filters[0xe].tag_str, __FUNCTION__,uVar12);
        }
        if (uVar12 == 0x40)
        {
            return RETCODE_MEMORY_ACCESS_VIOLATION;
        }
        if (uVar12 == 0x20000)
        {
            return RETCODE_VPU_RESPONSE_TIMEOUT;
        }
        if (uVar12 == 0x200000)
        {
            return RETCODE_ERROR_FW_FATAL;
        }
        return RETCODE_FAILURE;
    }
LAB_0006d25e:
    if (instance->logEnFlag != 0)
    {
        codec3_log(coreIdx,0x200,2);
    }
    return RETCODE_VPU_RESPONSE_TIMEOUT;
}

RetType Wave5VpuEncGetSeqInfo(CodecInst *instance, EncInitInfo *info)
{
    RetType RVar1;
    u32 uVar2;
    u32 uVar3;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar4;
    paVar4 = instance->CodecInfo;
    RVar1 = SendQuery(instance,GET_SEQ_INFO);
    if (RVar1 != RETCODE_SUCCESS)
    {
        uVar2 = codec3_read_register(instance->coreIdx,0x10c);
        if (uVar2 == 0x800)
            return RETCODE_REPORT_NOT_READY;
        if (uVar2 == 0x40)
            return RETCODE_MEMORY_ACCESS_VIOLATION;
        if (uVar2 != 0x20000)
        {
            if (uVar2 == 0x200000)
                return RETCODE_ERROR_FW_FATAL;
            return RETCODE_QUERY_FAILURE;
        }
        return RETCODE_VPU_RESPONSE_TIMEOUT;
    }
    if (instance->logEnFlag != 0)
        codec3_log(instance->coreIdx,0x40,0);
    uVar2 = codec3_read_register(instance->coreIdx,0x1e0);
    (paVar4->encInfo).instanceQueueCount = (uVar2 & 0xffffff) >> 0x10;
    (paVar4->encInfo).reportQueueCount = uVar2 & 0xffff;
    uVar2 = codec3_read_register(instance->coreIdx,0x1dc);
    if (uVar2 != 1)
    {
        uVar3 = codec3_read_register(instance->coreIdx,0x1d8);
        info->seqInitErrReason = uVar3;
    }
    else
    {
        uVar3 = codec3_read_register(instance->coreIdx,0x1d4);
        info->warnInfo = uVar3;
    }
    RVar1 = (RetType)(uVar2 != 1);
    codec3_read_register(instance->coreIdx,0x1fc);
    uVar2 = codec3_read_register(instance->coreIdx,0x11c);
    info->minFrameBufferCount = uVar2;
    uVar2 = codec3_read_register(instance->coreIdx,0x120);
    info->minSrcFrameCount = uVar2;
    uVar2 = codec3_read_register(instance->coreIdx,0x16c);
    info->maxLatencyPictures = uVar2;
    uVar2 = codec3_read_register(instance->coreIdx,0x1b0);
    info->vlcBufSize = uVar2;
    uVar2 = codec3_read_register(instance->coreIdx,0x1b4);
    info->paramBufSize = uVar2;
    (paVar4->encInfo).vlcBufSize = info->vlcBufSize;
    (paVar4->encInfo).paramBufSize = info->paramBufSize;
    return RVar1;
}

RetType Wave5VpuEncRegisterFramebuffer(void *pMhalHanle, CodecInst *inst, FrameBuffer_t *fbArr, TiledMapType mapType, uint32 count)
{
    int iVar1;
    int32 iVar2;
    RetType RVar3;
    int iVar4;
    int iVar5;
    int iVar6;
    u32 uVar7;
    unsigned long uVar8;
    u32 uVar9;
    u32 uVar10;
    int iVar11;
    unsigned long *puVar12;
    unsigned long coreIdx;
    EncOpenInfo *pEVar13;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar14;
    u32 uVar15;
    unsigned long *puVar16;
    unsigned long *puVar17;
    u32 uVar18;
    int local_7c;
    int local_78;
    FrameBuffer_t *local_74;
    int local_6c;
    uint32 local_68;
    u32 local_64;
    int local_60;
    int local_5c;
    int local_58;
    int local_48;
    u32 local_44;
    u32 local_40;
    paVar14 = inst->CodecInfo;
    iVar1 = inst->codecMode;
    coreIdx = inst->coreIdx;
    pEVar13 = (paVar14->encInfo).openInfo;
    iVar6 = pEVar13->picWidth;
    iVar4 = pEVar13->picHeight;
    if (iVar1 == 3)
    {
        uVar9 = iVar6 + 0xfU & 0xfffffff0;
        uVar15 = iVar4 + 0xfU & 0xfffffff0;
        uVar10 = uVar9;
        if (((paVar14->encInfo).rotatAngle != 0x5a) && ((paVar14->encInfo).rotatAngle != 0x10e))
        {
            uVar10 = uVar15;
            uVar15 = uVar9;
        }
    }
    else
    {
        iVar5 = (paVar14->encInfo).rotatAngle;
        uVar15 = iVar6 + 7U & 0xfffffff8;
        uVar10 = iVar4 + 7U & 0xfffffff8;
        if (iVar5 == 0)
        {
            if ((paVar14->encInfo).mirrorDirectInfo != MIRDIR_NONE) goto LAB_0006d45c;
        }
        else
        {
            if (iVar5 == 0xb4)
            {
                if ((paVar14->encInfo).mirrorDirectInfo == MIRDIR_HOR_VER) goto LAB_0006d482;
LAB_0006d45c:
                uVar15 = iVar6 + 0x1fU & 0xffffffe0;
                uVar10 = iVar4 + 0x1fU & 0xffffffe0;
                if (iVar5 != 0x10e) goto LAB_0006d482;
            }
            else if (iVar5 != 0x5a) goto LAB_0006d45c;
            uVar15 = iVar4 + 0x1fU & 0xffffffe0;
            uVar10 = iVar6 + 0x1fU & 0xffffffe0;
        }
    }
LAB_0006d482:
    if (mapType == COMPRESSED_FRAME_MAP_SVAC_SVC_BL)
    {
        uVar15 = pEVar13->picWidthBL;
        uVar10 = pEVar13->picHeightBL;
    }
    uVar18 = uVar10 + 0x3f & 0xffffffc0;
    uVar9 = uVar18 * (uVar15 + 0x3f >> 6) >> 6;
    uVar7 = uVar9 * 0x80;
    if (mapType < COMPRESSED_FRAME_MAP)
    {
        uVar9 = 0;
        local_40 = 0;
        local_44 = 0;
        local_64 = 0;
    }
    else
    {
        if (iVar1 == 0x21)
        {
            local_64 = uVar9 * 0x280;
        }
        else
        {
            local_64 = uVar7;
            if (iVar1 != 1)
            {
                if (iVar1 == 3)
                {
                    local_64 = (uVar15 + 0x3f & 0xffffffc0) * uVar18 >> 5;
                }
                else
                {
                    local_64 = 0;
                }
            }
        }
        uVar9 = uVar10 + 0xf & 0xfffffff0;
        local_44 = uVar9 * (uVar15 + 0xff & 0xffffff00) >> 5;
        local_40 = ((uVar15 >> 1) + 0xff & 0xffffff00) * uVar9 >> 5;
        if (pEVar13->bitstreamFormat == STD_AVC)
        {
            uVar18 = (uVar10 >> 2) + 3 & 0xfffffffc;
            uVar9 = (uVar15 >> 2) + 0x1f & 0xffffffe0;
        }
        else
        {
            uVar18 = (uVar10 >> 2) + 7 & 0xfffffff8;
            uVar9 = (uVar15 >> 2) + 0xf & 0xfffffff0;
        }
        uVar9 = uVar9 * uVar18;
    }
    codec3_write_register(coreIdx,0x1d4,(paVar14->encInfo).vbTask.phys_addr);
    codec3_write_register(coreIdx,0x1d8,(paVar14->encInfo).vbTask.size);
    codec3_write_register(coreIdx,300,(paVar14->encInfo).vbSubSamBuf.phys_addr);
    codec3_write_register(coreIdx,0x130,uVar9);
    iVar1 = codec3_convert_endian(coreIdx,fbArr->endian);
    codec3_write_register(coreIdx,0x11c,uVar10 | uVar15 << 0x10);
    codec3_write_register(coreIdx,0x1dc,pEVar13->inPlaceBufferMode | 0xa00000);
    if ((paVar14->encInfo).rotatAngle == 0)
    {
        if ((paVar14->encInfo).mirrorDirectInfo != MIRDIR_NONE)
        {
LAB_0006d5c2:
            if ((pEVar13->EncStdParam).mp4Param.mp4Verid < 9)
            {
                iVar4 = 4;
            }
            else
            {
                iVar4 = 5;
            }
            uVar10 = iVar4 * (uVar15 + 0x1f & 0xffffffe0);
            iVar4 = ((uVar15 >> 1) + 0xf & 0xfffffff0) * iVar4;
            goto LAB_0006d620;
        }
    }
    else if (((paVar14->encInfo).rotatAngle != 0xb4) || ((paVar14->encInfo).mirrorDirectInfo != MIRDIR_HOR_VER)) goto LAB_0006d5c2;
    if (mapType == COMPRESSED_FRAME_MAP_SVAC_SVC_BL)
    {
        iVar6 = pEVar13->picWidthBL;
    }
    else
    {
        iVar6 = pEVar13->picWidth;
    }
    if ((pEVar13->EncStdParam).mp4Param.mp4Verid < 9)
    {
        iVar5 = 4;
    }
    else
    {
        iVar5 = 5;
    }
    iVar4 = iVar5 * (iVar6 / 2 + 0xfU & 0xfffffff0);
    uVar10 = iVar5 * (iVar6 + 0xfU & 0xfffffff0) + 0x1f & 0xffffffe0;
LAB_0006d620:
    codec3_write_register(coreIdx,0x128,iVar4 + 0x1fU & 0xffffffe0 | uVar10 << 0x10);
    uVar15 = (paVar14->decInfo).frameBufPool[0x36].chromaBitDepth;
    if (mapType == COMPRESSED_FRAME_MAP_SVAC_SVC_BL)
    {
        uVar15 = (pEVar13->picWidthBL + 0xfU & 0xfffffff0) * 5 + 0x1f & 0xffffffe0;
        if ((int)uVar15 < 0)
        {
            uVar15 = uVar15 + 3;
        }
        uVar15 = ((int)uVar15 >> 2) + 0x1fU & 0xffffffe0;
    }
    codec3_write_register (coreIdx,0x118, pEVar13->cbcrInterleave << 0x10 | (u32)(mapType == LINEAR_FRAME_MAP) << 0x1c | uVar15) ;
    if (((pEVar13->inPlaceBufferMode == INPLACE_MODE_OFF) || (mapType != COMPRESSED_FRAME_MAP)) || ((inst->codecMode & 0xfffffffdU) != 1))
    {
        local_78 = 0;
        local_60 = local_78;
    }
    else
    {
        local_60 = CalcLumaSize(inst,inst->productId,fbArr->stride,fbArr->height,fbArr->format, fbArr->cbcrInterleave,fbArr->mapType,NULL);
        local_78 = CalcChromaSize(inst,inst->productId,fbArr->stride,fbArr->height,fbArr->format, fbArr->cbcrInterleave,fbArr->mapType,NULL);
    }
    local_68 = count;
    iVar4 = count + 7;
    if (iVar4 < 0)
    {
        iVar4 = count + 0xe;
    }
    local_6c = 0;
    local_7c = 0;
    do
    {
        if (iVar4 >> 3 <= local_7c)
        {
            uVar15 = codec3_read_register(coreIdx,0x108);
            if (uVar15 == 0)
            {
                RVar3 = RETCODE_FAILURE;
            }
            else
            {
                iVar2 = ConfigSecAXIWave(coreIdx,inst->codecMode,&(paVar14->encInfo).IMIBufferInfo, pEVar13->picWidth,pEVar13->picHeight, (pEVar13->EncStdParam).mp4Param.mp4DataPartitionEnable, (pEVar13->EncStdParam).mp4Param.mp4IntraDcVlcThr);
                if (iVar2 == 0)
                {
                    RVar3 = RETCODE_INSUFFICIENT_RESOURCE;
                }
                else
                {
                    RVar3 = RETCODE_SUCCESS;
                }
            }
            return RVar3;
        }
        if (local_7c == (iVar4 >> 3) + -1)
        {
            uVar15 = 0x10;
        }
        else
        {
            uVar15 = 0;
        }
        if (local_7c == 0)
        {
            uVar10 = 8;
        }
        else
        {
            uVar10 = 0;
        }
        if ((pEVar13->EncStdParam).waveParam.svcEnable == 1)
        {
            if (mapType == COMPRESSED_FRAME_MAP_SVAC_SVC_BL)
            {
                uVar9 = 0;
            }
            else
            {
                uVar9 = 0x8000000;
            }
        }
        else
        {
            uVar9 = 0;
        }
        iVar5 = 0;
        codec3_write_register (coreIdx,0x104, uVar9 | iVar1 << 0x10 | pEVar13->enableNonRefFbcWrite << 0x1a | uVar15 | uVar10);
        iVar6 = local_7c * 8;
        if ((int)local_68 < 9)
        {
            iVar11 = iVar6 + local_68;
        }
        else
        {
            iVar11 = iVar6 + 8;
        }
        codec3_write_register(coreIdx,0x120,iVar11 - 1U | local_7c << 0xb);
        local_58 = local_6c * local_44;
        local_5c = local_6c * local_40;
        local_48 = local_6c * local_64;
        local_74 = fbArr + local_7c * 8;
        do
        {
            if ((int)local_68 <= iVar5) break;
            if (((mapType == LINEAR_FRAME_MAP) == 0) || (((paVar14->encInfo).openInfo)->cbcrOrder != 1))
            {
                uVar9 = local_74->bufY;
                uVar10 = local_74->bufCb;
                uVar15 = local_74->bufCr;
            }
            else
            {
                uVar9 = local_74->bufY;
                uVar10 = local_74->bufCr;
                uVar15 = local_74->bufCb;
            }
            iVar11 = iVar5 * 0x10;
            codec3_write_register(coreIdx,iVar11 + 0x134,uVar9);
            codec3_write_register(coreIdx,iVar11 + 0x138,uVar10);
            if (3 < ven_log_filters[0xe].log_level)
            {
                CamOsPrintf("[ven-d][%s] REGISTER FB[%02d] Y(0x%08x), Cb(0x%08x) ", ven_log_filters[0xe].tag_str,iVar5,uVar9,uVar10);
            }
            if (iVar5 + iVar6 == 0)
            {
                if (pEVar13->inPlaceBufferMode - INPLACE_MODE_SHORTTERM < 2)
                {
                    codec3_write_register(coreIdx,0x1a4,local_60 + -1 + uVar9);
                    uVar9 = 0x1a8;
LAB_0006d874:
                    codec3_write_register(coreIdx,uVar9,local_78 + -1 + uVar10);
                }
            }
            else if ((iVar5 + iVar6 == 1) && (pEVar13->inPlaceBufferMode == INPLACE_MODE_LONGTERM))
            {
                codec3_write_register(coreIdx,0x1ac,local_60 + -1 + uVar9);
                uVar9 = 0x1b0;
                goto LAB_0006d874;
            }
            if (mapType < COMPRESSED_FRAME_MAP)
            {
                codec3_write_register(coreIdx,iVar11 + 0x13cU,uVar15);
                codec3_write_register(coreIdx,iVar11 + 0x140U,0);
                codec3_write_register(coreIdx,iVar5 * 4 + 0x1b4,0);
                if (3 < ven_log_filters[0xe].log_level)
                {
                    CamOsPrintf("[ven-d][%s] Cr(0x%08x)\n",ven_log_filters[0xe].tag_str,uVar15);
                }
            }
            else
            {
                puVar12 = &(paVar14->encInfo).vpuBufFbcYTbl.phys_addr;
                codec3_write_register(coreIdx,iVar11 + 0x13cU,*puVar12 + local_58);
                puVar17 = &(paVar14->encInfo).vpuBufFbcCTbl.phys_addr;
                codec3_write_register (coreIdx,iVar11 + 0x140U,(paVar14->encInfo).vpuBufFbcCTbl.phys_addr + local_5c);
                if (inst->codecMode == 0x21)
                {
                    if (local_6c == 0)
                    {
                        puVar16 = &(paVar14->encInfo).vpuBufMV.phys_addr;
                        codec3_write_register(coreIdx,0x1b4,(paVar14->encInfo).vpuBufMV.phys_addr);
                        codec3_write_register(coreIdx,0x1b8,*puVar16 + uVar7);
                        if (3 < ven_log_filters[0xe].log_level)
                        {
                            uVar8 = *puVar16;
                            CamOsPrintf("[ven-d][%s] Yo(0x%08x) Co(0x%08x), Mv(0x%08x), Mv1(0x%8x)\n", ven_log_filters[0xe].tag_str,*puVar12,*puVar17,uVar8,uVar8 + uVar7);
                        }
                    }
                    else if (3 < ven_log_filters[0xe].log_level)
                    {
                        CamOsPrintf("[ven-d][%s] Yo(0x%08x) Co(0x%08x)\n",ven_log_filters[0xe].tag_str, *puVar12 + local_58,local_5c + *puVar17);
                    }
                }
                else
                {
                    codec3_write_register (coreIdx,iVar5 * 4 + 0x1b4,(paVar14->encInfo).vpuBufMV.phys_addr + local_48);
                    if (3 < ven_log_filters[0xe].log_level)
                    {
                        CamOsPrintf("[ven-d][%s] Yo(0x%08x) Co(0x%08x), Mv(0x%08x)\n", ven_log_filters[0xe].tag_str,*puVar12 + local_58,local_5c + *puVar17, (paVar14->encInfo).vpuBufMV.phys_addr + local_48);
                    }
                }
            }
            iVar5 = iVar5 + 1;
            local_6c = local_6c + 1;
            local_58 = local_58 + local_44;
            local_5c = local_5c + local_40;
            local_48 = local_48 + local_64;
            local_74 = local_74 + 1;
        } while (iVar5 != 8);
        local_68 = local_68 - iVar5;
        Wave5BitIssueCommand(inst,0x80);
        iVar6 = codec3_wait_vpu_busy(coreIdx,__VPU_BUSY_TIMEOUT,0x70);
        if (iVar6 == -1)
        {
            return RETCODE_VPU_RESPONSE_TIMEOUT;
        }
        local_7c = local_7c + 1;
    } while( true );
}

RetType Wave5VpuEncode(CodecInst *instance, EncParam *option)
{
    u32 uVar1;
    u32 uVar2;
    u32 uVar3;
    u32 uVar4;
    FrameBuffer_t *pFVar5;
    int iVar6;
    unsigned long coreIdx;
    int iVar7;
    u32 uVar8;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar9;
    int iVar10;
    EncOpenInfo *pEVar11;
    paVar9 = instance->CodecInfo;
    pFVar5 = option->sourceFrame;
    pEVar11 = (paVar9->encInfo).openInfo;
    coreIdx = instance->coreIdx;
    switch (pEVar11->srcFormat)
    {
        case FORMAT_420:
        case FORMAT_YUYV:
        case FORMAT_YVYU:
        case FORMAT_UYVY:
        case FORMAT_VYUY:
            uVar3 = 0;
            break;
        case FORMAT_420_P10_16BIT_MSB:
        case FORMAT_YUYV_P10_16BIT_MSB:
        case FORMAT_YVYU_P10_16BIT_MSB:
        case FORMAT_UYVY_P10_16BIT_MSB:
        case FORMAT_VYUY_P10_16BIT_MSB:
            uVar3 = 1;
            iVar10 = 0;
            goto LAB_00076f68;
        case FORMAT_420_P10_16BIT_LSB:
        case FORMAT_YUYV_P10_16BIT_LSB:
        case FORMAT_YVYU_P10_16BIT_LSB:
        case FORMAT_UYVY_P10_16BIT_LSB:
        case FORMAT_VYUY_P10_16BIT_LSB:
            uVar3 = 1;
            break;
        case FORMAT_420_P10_32BIT_MSB:
        case FORMAT_YUYV_P10_32BIT_MSB:
        case FORMAT_YVYU_P10_32BIT_MSB:
        case FORMAT_UYVY_P10_32BIT_MSB:
        case FORMAT_VYUY_P10_32BIT_MSB:
            uVar3 = 2;
            iVar10 = 0;
            goto LAB_00076f68;
        case FORMAT_420_P10_32BIT_LSB:
        case FORMAT_YUYV_P10_32BIT_LSB:
        case FORMAT_YVYU_P10_32BIT_LSB:
        case FORMAT_UYVY_P10_32BIT_LSB:
        case FORMAT_VYUY_P10_32BIT_LSB:
            uVar3 = 2;
            break;
        default:
            return RETCODE_FAILURE;
    }
    iVar10 = 1;
LAB_00076f68:
    iVar7 = pEVar11->packedFormat;
    uVar8 = (iVar7 - 2U >= 3) ? pEVar11->nv21 | pEVar11->cbcrInterleave << 1 | (0 < iVar7) << 2 : iVar7 + 3;
    uVar1 = codec3_read_register(coreIdx,0x120);
    uVar4 = (option->lowlantencyen != 0) ? 0x80 : 0;
    uVar2 = (option->vcpuHostLowLatencyEn != 0) ? 0x100 : 0;
    codec3_write_register(coreIdx,0x120,uVar4 | uVar1 | uVar2);
    codec3_write_register(coreIdx,0x198,option->input_ring_param);
    codec3_write_register(coreIdx,0x118,option->picStreamBufferAddr);
    codec3_write_register(coreIdx,0x11c,option->picStreamBufferSize);
    (paVar9->encInfo).startOfStreamBufAddr = option->picStreamBufferAddr;
    iVar7 = option->picStreamBufferSize;
    (paVar9->encInfo).streamBufSize = iVar7;
    (paVar9->encInfo).endOfStreamBufAddr = option->picStreamBufferAddr + iVar7;
    codec3_write_register(coreIdx,0x160,0);
    codec3_write_register (coreIdx,0x124, (paVar9->decInfo).frameBufPool[0x37].stride << 0xf | (paVar9->decInfo).frameBufPool[0x37].mapType << 0xb);
    codec3_write_register(coreIdx,300,0x10);
    uVar1 = (option->codeOption).implicitHeaderEncode;
    iVar6 = (option->codeOption).encodeAUD;
    iVar7 = (option->codeOption).encodeEOB;
    uVar1 = (uVar1 == 1) ? iVar7 << 7 | iVar6 << 5 | (option->codeOption).encodeEOS << 6 | 3 : uVar1 | (option->codeOption).encodeVPS << 2 | (option->codeOption).encodeVCL << 1 | (option->codeOption).encodeSPS << 3 | (option->codeOption).encodePPS << 4 | iVar6 << 5 | (option->codeOption).encodeEOS << 6 | iVar7 << 7 | (option->codeOption).encodeFiller << 8;
    codec3_write_register(coreIdx,0x164,uVar1);
    codec3_write_register (coreIdx,0x168, option->enSkipCtu << 0x19 | option->forceAllCtuCoefDropEnable << 0x18 | option->forcePicQpI << 2 | option->forcePicQpEnable << 1 | option->skipPicture | option->forcePicQpP << 8 | option->forcePicQpB << 0xe | option->forcePicTypeEnable << 0x14 | option->forcePicType << 0x15);
    uVar1 = (option->srcEndFlag == 1) ? 0xffffffff : option->srcIdx;
    codec3_write_register(coreIdx,0x144,uVar1);
    codec3_write_register(coreIdx,0x148,pFVar5->bufY);
    if (pEVar11->cbcrOrder == 0)
    {
        codec3_write_register(coreIdx,0x14c,pFVar5->bufCb);
        uVar1 = pFVar5->bufCr;
    }
    else
    {
        codec3_write_register(coreIdx,0x14c,pFVar5->bufCr);
        uVar1 = pFVar5->bufCb;
    }
    codec3_write_register(coreIdx,0x150,uVar1);
    uVar2 = pFVar5->cbcrInterleave;
    uVar4 = pFVar5->stride;
    uVar1 = uVar4;
    if (uVar3 == 2)
    {
        if (uVar2 != 1)
            uVar1 = ((int)uVar4 / 2 + 0xfU & 0xfffffff0) << (uVar2 & 0xff);
    }
    else if (uVar2 != 1)
        uVar1 = (int)uVar4 >> 1;
    codec3_write_register(coreIdx,0x154,uVar1 | uVar4 << 0x10);
    uVar1 = codec3_convert_endian(coreIdx,pEVar11->sourceEndian);
    codec3_write_register(coreIdx,0x158,uVar8 | (uVar3 | iVar10 << 2) << 3 | (~uVar1 & 0xf) << 6);
    codec3_write_register(coreIdx,0x13c,(option->customMapOpt).addrCustomMap);
    codec3_write_register (coreIdx,0x138, (option->customMapOpt).customLambdaMapEnable << 8 | (option->customMapOpt).roiAvgQp << 1 | (option->customMapOpt).customRoiMapEnable | (option->customMapOpt).customModeMapEnable << 9 | (option->customMapOpt).customCoefDropEnable << 10);
    codec3_write_register (coreIdx,0x16c, option->useCurSrcAsLongtermPic | option->useLongtermRef << 1 | option->s8QpOffset << 2);
    if ((instance->codecMode & 0xfffffffdU) == 1)
    {
        codec3_write_register(coreIdx,0x170,option->wpPixSigmaY);
        codec3_write_register(coreIdx,0x174,option->wpPixSigmaCb | option->wpPixSigmaCr << 0x10);
        codec3_write_register(coreIdx,0x178,option->wpPixMeanY);
        codec3_write_register(coreIdx,0x17c,option->wpPixMeanCb | option->wpPixMeanCr << 0x10);
        codec3_write_register(coreIdx,0x180,(option->prefix_sei_in).sei_data_addr);
        codec3_write_register(coreIdx,0x184,(option->prefix_sei_in).sei_data_info.data);
        codec3_write_register(coreIdx,400,(option->prefix_sei_message).sei_data_addr);
        codec3_write_register(coreIdx,0x194,(option->prefix_sei_message).sei_data_info.data);
        uVar3 = 0x19c;
        uVar8 = (((u16)(option->u16Gardient) << 8) | (u8)(option->md_percentage));
    }
    else
    {
        if (instance->codecMode != 0x21)
            goto LAB_00077240;
        codec3_write_register (coreIdx,0x180, (option->lfModeDelta & 0x7fU) << 0x15 | option->lfRefDeltaIntra & 0x7fU | option->sharpLevel << 0x1c | (option->lfRefDeltaRef0 & 0x7fU) << 7 | (option->lfRefDeltaRef1 & 0x7fU) << 0xe);
        uVar3 = 0x184;
        uVar8 = (option->lfFilterLevel & 0x3fU) << 1 | option->userFilterLevelEnable;
    }
    codec3_write_register(coreIdx,uVar3,uVar8);
LAB_00077240:
    Wave5BitIssueCommand(instance,0x100);
    iVar10 = codec3_wait_vpu_busy(instance->coreIdx,__VPU_BUSY_TIMEOUT,0x70);
    if (iVar10 == -1)
    {
        if (instance->logEnFlag != 0)
            codec3_log(instance->coreIdx,0x100,2);
    }
    else
    {
        uVar3 = codec3_read_register(instance->coreIdx,0x1e0);
        (paVar9->encInfo).instanceQueueCount = (uVar3 & 0xffffff) >> 0x10;
        (paVar9->encInfo).reportQueueCount = uVar3 & 0xffff;
        uVar3 = codec3_read_register(instance->coreIdx,0x108);
        if (uVar3 != 0)
            return RETCODE_SUCCESS;
        uVar3 = codec3_read_register(instance->coreIdx,0x10c);
        if (uVar3 == 1)
            return RETCODE_QUEUEING_FAILURE;
        if (-1 < ven_log_filters[0xe].log_level)
            CamOsPrintf("[ven-e][%s] %s FAIL_REASON = 0x%x\n", ven_log_filters[0xe].tag_str, __FUNCTION__, uVar3);
        if (uVar3 != 0x20000)
        {
            if (uVar3 == 0x200000)
                return RETCODE_ERROR_FW_FATAL;
            return RETCODE_FAILURE;
        }
    }
    return RETCODE_VPU_RESPONSE_TIMEOUT;
}

RetType Wave5VpuEncGetResult(CodecInst *instance, EncOutputInfo *result)
{
    u32 uVar2;
    unsigned long coreIdx;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar5;
    paVar5 = instance->CodecInfo;
    coreIdx = instance->coreIdx;
    if (SendQuery(instance,GET_RESULT) == RETCODE_SUCCESS)
    {
        if (instance->logEnFlag != 0)
            codec3_log(coreIdx,0x100,0);
        uVar2 = codec3_read_register(coreIdx,0x1e0);
        (paVar5->encInfo).instanceQueueCount = (uVar2 & 0xffffff) >> 0x10;
        (paVar5->encInfo).reportQueueCount = uVar2 & 0xffff;
        uVar2 = codec3_read_register(coreIdx,0x1dc);
        if (uVar2 == 0)
        {
            uVar2 = codec3_read_register(coreIdx,0x1d8);
            result->errorReason = uVar2;
            if (uVar2 == 0x100)
                return RETCODE_VLC_BUF_FULL;
            return RETCODE_FAILURE;
        }
        uVar2 = codec3_read_register(instance->coreIdx,0x1d4);
        result->warnInfo = uVar2;
        uVar2 = codec3_read_register(coreIdx,400);
        result->drop_cnt = uVar2;
        uVar2 = codec3_read_register(coreIdx,0x158);
        result->encPicCnt = uVar2;
        uVar2 = codec3_read_register(coreIdx,0x124);
        result->picType = uVar2 & 0xffff;
        uVar2 = codec3_read_register(coreIdx,0x15c);
        result->encNuts = uVar2;
        uVar2 = codec3_read_register(coreIdx,0x160);
        result->encNuts1 = uVar2;
        uVar2 = codec3_read_register(coreIdx,300);
        result->reconFrameIndex = uVar2;
        if (-1 < (int)uVar2)
            memcpy(&result->reconFrame,(void *)((int)paVar5 + uVar2 * 0x54 + 0x58),0x54);
        uVar2 = codec3_read_register(coreIdx,0x170);
        result->isSvcLayerEL = uVar2;
        if ((((((paVar5->encInfo).openInfo)->EncStdParam).waveParam.svcEnable == 1) && (uVar2 == 0)) && (-1 < result->reconFrameIndex))
            memcpy(&result->reconFrame, (void *)((int)paVar5 + (result->reconFrameIndex + (paVar5->encInfo).FrmBuffersNum) * 0x54 + 0x58),0x54 );
        uVar2 = codec3_read_register(coreIdx,0x130);
        result->numOfSlices = uVar2;
        uVar2 = codec3_read_register(coreIdx,0x134);
        result->picSkipped = uVar2;
        uVar2 = codec3_read_register(coreIdx,0x138);
        result->numOfIntra = uVar2;
        uVar2 = codec3_read_register(coreIdx,0x13c);
        result->numOfMerge = uVar2;
        uVar2 = codec3_read_register(coreIdx,0x144);
        result->numOfSkipBlock = uVar2;
        result->bitstreamWrapAround = 0;
        uVar2 = codec3_read_register(coreIdx,0x148);
        result->avgCtuQp = uVar2;
        uVar2 = codec3_read_register(coreIdx,0x14c);
        result->encPicByte = uVar2;
        uVar2 = codec3_read_register(coreIdx,0x150);
        result->encGopPicIdx = uVar2;
        uVar2 = codec3_read_register(coreIdx,0x128);
        result->encPicPoc = uVar2;
        uVar2 = codec3_read_register(coreIdx,0x154);
        result->encSrcIdx = uVar2;
        uVar2 = codec3_read_register(coreIdx,0x18c);
        result->releaseSrcFlag = uVar2;
        uVar2 = codec3_read_register(coreIdx,(paVar5->encInfo).streamWriteAddrReg);
        (paVar5->encInfo).streamWriteAddr = uVar2;
        uVar2 = codec3_read_register(coreIdx,(paVar5->encInfo).streamReadAddrReg);
        (paVar5->encInfo).streamReadAddr = uVar2;
        uVar2 = codec3_read_register(coreIdx,0x164);
        result->picDistortionLow = uVar2;
        uVar2 = codec3_read_register(coreIdx,0x168);
        result->picDistortionHigh = uVar2;
        uVar2 = codec3_read_register(coreIdx,(paVar5->encInfo).streamReadAddrReg);
        result->bitstreamBuffer = uVar2;
        result->rdPtr = (paVar5->encInfo).streamReadAddr;
        result->wrPtr = (paVar5->encInfo).streamWriteAddr;
        result->bitstreamSize = ((result->reconFrameIndex == -3) || (-1 < result->reconFrameIndex)) ? result->encPicByte : 0;
        uVar2 = codec3_read_register(coreIdx,0x1b8);
        result->encHostCmdTick = uVar2;
        uVar2 = codec3_read_register(coreIdx,0x1bc);
        result->encPrepareStartTick = uVar2;
        uVar2 = codec3_read_register(coreIdx,0x1c0);
        result->encPrepareEndTick = uVar2;
        uVar2 = codec3_read_register(coreIdx,0x1c4);
        result->encProcessingStartTick = uVar2;
        uVar2 = codec3_read_register(coreIdx,0x1c8);
        result->encProcessingEndTick = uVar2;
        uVar2 = codec3_read_register(coreIdx,0x1cc);
        result->encEncodeStartTick = uVar2;
        uVar2 = codec3_read_register(coreIdx,0x1d0);
        result->encEncodeEndTick = uVar2;
        if ((paVar5->encInfo).firstCycleCheck == 0)
        {
            result->frameCycle = (paVar5->encInfo).cyclePerTick * (uVar2 - result->encHostCmdTick);
            (paVar5->encInfo).firstCycleCheck = 1;
        }
        else
        {
            result->frameCycle = (uVar2 - (paVar5->encInfo).PrevEncodeEndTick) * (paVar5->encInfo).cyclePerTick;
            if ((paVar5->encInfo).PrevEncodeEndTick < result->encHostCmdTick)
                result->frameCycle = (paVar5->encInfo).cyclePerTick * (uVar2 - result->encHostCmdTick);
        }
        (paVar5->encInfo).PrevEncodeEndTick = result->encEncodeEndTick;
        result->prepareCycle = (result->encPrepareEndTick - result->encPrepareStartTick) * (paVar5->encInfo).cyclePerTick;
        result->processing = (result->encProcessingEndTick - result->encProcessingStartTick) * (paVar5->encInfo).cyclePerTick;
        result->EncodedCycle = (paVar5->encInfo).cyclePerTick * (result->encEncodeEndTick - result->encEncodeStartTick);
        return RETCODE_SUCCESS;
    }
    uVar2 = codec3_read_register(instance->coreIdx,0x10c);
    if (uVar2 == 1)
        return RETCODE_QUERY_FAILURE;
    if (-1 < ven_log_filters[0xe].log_level)
        CamOsPrintf("[ven-e][%s] %s FAIL_REASON = 0x%x\n", ven_log_filters[0xe].tag_str, __FUNCTION__, uVar2);
    if (uVar2 == 0x800)
        return RETCODE_REPORT_NOT_READY;
    if (uVar2 == 0x40)
        return RETCODE_MEMORY_ACCESS_VIOLATION;
    if (uVar2 == 0x20000)
        return RETCODE_VPU_RESPONSE_TIMEOUT;
    if (uVar2 == 0x200000)
        return RETCODE_ERROR_FW_FATAL;
    return RETCODE_QUERY_FAILURE;
}

RetType Wave5VpuEncGetHeader(EncHandle instance, EncHeaderParam *encHeaderParam)
{
    int32 coreIdx;
    uint32 regVal = 0;
    EncInfo *pEncInfo;

    coreIdx = instance->coreIdx;
    pEncInfo = &instance->CodecInfo->encInfo;

    LockCore(coreIdx);

    VpuWriteReg(coreIdx, W5_CMD_ENC_BS_START_ADDR, encHeaderParam->buf);
    VpuWriteReg(coreIdx, W5_CMD_ENC_BS_SIZE, encHeaderParam->size);
    pEncInfo->streamReadAddr = encHeaderParam->buf;
    pEncInfo->streamWriteAddr = encHeaderParam->buf;
    pEncInfo->startOfStreamBufAddr = encHeaderParam->buf;
    pEncInfo->streamBufSize = encHeaderParam->size;
    pEncInfo->endOfStreamBufAddr = encHeaderParam->buf + encHeaderParam->size;

    VpuWriteReg(coreIdx, W5_CMD_ENC_PIC_USE_SEC_AXI,
                (pEncInfo->IMIBufferInfo.u.wave.useEncImdEnable << 9)
                    | (pEncInfo->IMIBufferInfo.u.wave.useEncRdoEnable << 11)
                    | (pEncInfo->IMIBufferInfo.u.wave.useEncLfEnable << 15));
    VpuWriteReg(coreIdx, W5_CMD_ENC_PIC_CODE_OPTION, encHeaderParam->headerType);
    VpuWriteReg(coreIdx, W5_CMD_ENC_PIC_SRC_PIC_IDX, 0);

    Wave5BitIssueCommand(instance, W5_ENC_PIC);

    if (codec3_wait_vpu_busy(instance->coreIdx, __VPU_BUSY_TIMEOUT, W5_VPU_BUSY_STATUS) == -1)
    {
        if (instance->logEnFlag)
            codec3_log(instance->coreIdx, W5_ENC_PIC, 2);
        UnlockCore(coreIdx);
        return RETCODE_VPU_RESPONSE_TIMEOUT;
    }

    regVal = VpuReadReg(instance->coreIdx, W5_RET_QUEUE_STATUS);
    pEncInfo->instanceQueueCount = (regVal >> 16) & 0xff;
    pEncInfo->reportQueueCount = (regVal & 0xffff);

    if (VpuReadReg(instance->coreIdx, W5_RET_SUCCESS) == FALSE)
    {
        regVal = VpuReadReg(instance->coreIdx, W5_RET_FAIL_REASON);
        if (regVal != WAVE5_SYSERR_QUEUEING_FAIL)
            VLOG_ERR("%s FAIL_REASON = 0x%x\n", __FUNCTION__, regVal);

        UnlockCore(coreIdx);
        if (regVal == WAVE5_SYSERR_QUEUEING_FAIL)
            return RETCODE_QUEUEING_FAILURE;
        else if (regVal == WAVE5_SYSERR_ACCESS_VIOLATION_HW)
            return RETCODE_MEMORY_ACCESS_VIOLATION;
        else if (regVal == WAVE5_SYSERR_WATCHDOG_TIMEOUT)
            return RETCODE_VPU_RESPONSE_TIMEOUT;
        else if (regVal == WAVE5_SYSERR_TEMP_SEC_BUF_OVERFLOW)
            return RETCODE_ERROR_FW_FATAL;
        else
            return RETCODE_FAILURE;
    }

    UnlockCore(coreIdx);

    return RETCODE_SUCCESS;
}

RetType Wave5VpuEncFiniSeq(CodecInst *instance)
{
    RetType ret = RETCODE_SUCCESS;

    Wave5BitIssueCommand(instance, W5_DESTROY_INSTANCE);
    if (codec3_wait_vpu_busy(instance->coreIdx, __VPU_BUSY_TIMEOUT, W5_VPU_BUSY_STATUS) == -1)
        return RETCODE_VPU_RESPONSE_TIMEOUT;

    if (VpuReadReg(instance->coreIdx, W5_RET_SUCCESS) == FALSE)
    {
        if (VpuReadReg(instance->coreIdx, W5_RET_FAIL_REASON) == WAVE5_SYSERR_VPU_STILL_RUNNING)
        {
            ret = RETCODE_VPU_STILL_RUNNING;
        }
        else
        {
            ret = RETCODE_FAILURE;
        }
    }

    return ret;
}

RetType Wave5VpuEncParaChange(EncHandle instance, EncOpenInfo *pOpenParam)
{
    u32 uVar1;
    RetType RVar2;
    int iVar3;
    u32 uVar4;
    int iVar5;
    uint32 coreIdx;

    __typeof__(*((CodecInst *)0)->CodecInfo) *paVar6;
    int iVar7;
    RcMode RVar8;
    bool bVar9;
    coreIdx = instance->coreIdx;
    paVar6 = instance->CodecInfo;
    LockCore(coreIdx);
    codec3_write_register(coreIdx,0x104,0x10);
    codec3_write_register(coreIdx,0x118,pOpenParam->enable_option);
    if (pOpenParam->enable_option << 0x1f < 0)
    {
        iVar3 = (pOpenParam->EncStdParam).waveParam.disableDeblk;
        if (instance->codecMode == 0x21)
        {
            uVar4 = ((pOpenParam->EncStdParam).waveParam.chromaAcQpOffset & 0x1fU) << 0x13 | ((pOpenParam->EncStdParam).waveParam.chromaDcQpOffset & 0x1fU) << 0xe | iVar3 << 5 | ((pOpenParam->EncStdParam).waveParam.lumaDcQpOffset & 0x1fU) << 0x18;
        }
        else
        {
            uVar4 = ((pOpenParam->EncStdParam).waveParam.weightPredEnable & 1) << 3 | iVar3 << 5 | (pOpenParam->EncStdParam).waveParam.transform8x8Enable << 0x1d | (pOpenParam->EncStdParam).waveParam.entropyCodingMode << 0x1e | (pOpenParam->EncStdParam).avcParam.frameCroppingFlag << 1 | (pOpenParam->EncStdParam).waveParam.lfCrossSliceBoundaryEnable << 2 | ((pOpenParam->EncStdParam).waveParam.betaOffsetDiv2 & 0xfU) << 6 | ((pOpenParam->EncStdParam).waveParam.tcOffsetDiv2 & 0xfU) << 10 | ((pOpenParam->EncStdParam).waveParam.chromaCbQpOffset & 0x1fU) << 0xe | ((pOpenParam->EncStdParam).waveParam.chromaCrQpOffset & 0x1fU) << 0x13;
        }
        codec3_write_register(coreIdx,0x128,uVar4);
    }
    if (pOpenParam->enable_option << 0x1e < 0)
    {
        codec3_write_register (coreIdx,0x130, (pOpenParam->EncStdParam).avcParam.frameCropTop << 3 | (pOpenParam->EncStdParam).avcParam.level << 9 | (pOpenParam->EncStdParam).avcParam.frameCropBottom << 0x10);
    }
    if (pOpenParam->enable_option << 0x1d < 0)
    {
        codec3_write_register(coreIdx,0x150,pOpenParam->frameRateInfo);
    }
    if (pOpenParam->enable_option << 0x1c < 0)
    {
        codec3_write_register(coreIdx,0x124,(pOpenParam->EncStdParam).mp4Param.mp4DataPartitionEnable);
    }
    if ((pOpenParam->encodeVuiRbsp == 0) || (-1 < pOpenParam->enable_option << 0x1a))
    {
        codec3_write_register(coreIdx,0x188,0);
        uVar4 = 0;
    }
    else
    {
        codec3_write_register(coreIdx,0x188,pOpenParam->vuiRbspDataAddr);
        uVar4 = pOpenParam->vuiRbspDataSize;
    }
    codec3_write_register(coreIdx,0x18c,uVar4);
    if (pOpenParam->enable_option << 0x1b < 0)
    {
        codec3_write_register (coreIdx,0x16c, (u32)(u8)pOpenParam->s8IQpDelta | (pOpenParam->bitrateChangePosition & 0x7fU) << 8 | (u32)(u8)pOpenParam->u32MaxIPProp << 0xf | (pOpenParam->u32MinStillPercent & 0x7f) << 0x17 | (u32)pOpenParam->u8GradientLevel << 0x1e);
        codec3_write_register(coreIdx,0x1c4,pOpenParam->u32MaxIFrmSize);
        codec3_write_register(coreIdx,0x1c8,pOpenParam->u32MaxPFrmSize);
        codec3_write_register(coreIdx,0x180,pOpenParam->u32IFrmSizeThr);
        codec3_write_register(coreIdx,0x1b8,pOpenParam->u32PFrmSizeThr);
    }
    if (pOpenParam->enable_option << 0x17 < 0)
    {
        codec3_write_register(coreIdx,0x154,pOpenParam->bitRate);
    }
    if (pOpenParam->enable_option << 0x16 < 0)
    {
        bVar9 = instance->codecMode == 3;
        iVar3 = (pOpenParam->EncStdParam).waveParam.hvsQpScale;
        if (bVar9)
        {
            iVar5 = (pOpenParam->EncStdParam).waveParam.mbLevelRcEnable;
        }
        else
        {
            iVar5 = (pOpenParam->EncStdParam).waveParam.cuLevelRCEnable;
        }
        uVar4 = (pOpenParam->EncStdParam).waveParam.hvsQPEnable << 2;
        iVar7 = (pOpenParam->EncStdParam).waveParam.bitAllocMode;
        if (bVar9)
        {
            uVar4 = uVar4 | iVar5 << 1;
        }
        RVar8 = pOpenParam->rcMode;
        if (bVar9)
        {
            uVar4 = pOpenParam->rcEnable | uVar4 | iVar3 << 4;
        }
        else
        {
            uVar4 = uVar4 | iVar5 << 1 | pOpenParam->rcEnable | iVar3 << 4;
        }
        iVar5 = (pOpenParam->EncStdParam).waveParam.roiEnable;
        uVar1 = (pOpenParam->EncStdParam).waveParam.initialRcQp;
        iVar3 = ((int)(pOpenParam->vbvBufferSize) / (int)(10));
        codec3_write_register (coreIdx,0x158, uVar4 | iVar7 << 8 | RVar8 << 9 | iVar5 << 0xd | (uVar1 & 0x3f) << 0xe | iVar3 << 0x14);
    }
    if (pOpenParam->enable_option << 0x15 < 0)
    {
        codec3_write_register (coreIdx,0x15c, (pOpenParam->EncStdParam).waveParam.minQpI | (pOpenParam->EncStdParam).waveParam.maxDeltaQp << 0xc | (pOpenParam->EncStdParam).waveParam.maxQpI << 6 | pOpenParam->u32MotionSensitivity << 0x12 | (u32)pOpenParam->u8MotionResponseLevel << 0x1a);
        codec3_write_register (coreIdx,0x168, (pOpenParam->EncStdParam).waveParam.minQpP | (pOpenParam->EncStdParam).waveParam.minQpB << 0xc | (pOpenParam->EncStdParam).waveParam.maxQpP << 6 | (pOpenParam->EncStdParam).waveParam.maxQpB << 0x12 | (u32)pOpenParam->u8MdDownSpeedRatio << 0x18 | (u32)pOpenParam->u8StillBitrateCompensate << 0x1c);
    }
    if (pOpenParam->enable_option << 0x14 < 0)
    {
        codec3_write_register (coreIdx,0x160, (pOpenParam->EncStdParam).waveParam.fixedBitRatio[2] << 0x10 | (pOpenParam->EncStdParam).waveParam.fixedBitRatio[1] << 8 | (pOpenParam->EncStdParam).waveParam.fixedBitRatio[0] | (pOpenParam->EncStdParam).waveParam.fixedBitRatio[3] << 0x18);
        codec3_write_register (coreIdx,0x164, (pOpenParam->EncStdParam).waveParam.fixedBitRatio[6] << 0x10 | (pOpenParam->EncStdParam).waveParam.fixedBitRatio[5] << 8 | (pOpenParam->EncStdParam).waveParam.fixedBitRatio[4] | (pOpenParam->EncStdParam).waveParam.fixedBitRatio[7] << 0x18);
    }
    if (pOpenParam->enable_option << 0xd < 0)
    {
        codec3_write_register (coreIdx,0x13c, (pOpenParam->EncStdParam).waveParam.customMDEnable << 0x14 | (pOpenParam->EncStdParam).waveParam.customLambdaEnable << 0x15 | (pOpenParam->EncStdParam).waveParam.rdoSkip << 2 | (pOpenParam->EncStdParam).waveParam.lambdaScalingEnable << 3 | (pOpenParam->EncStdParam).waveParam.coefClearDisable << 4 | (pOpenParam->EncStdParam).waveParam.cuSizeMode << 5 | (pOpenParam->EncStdParam).waveParam.intraNxNEnable << 8 | (pOpenParam->EncStdParam).waveParam.maxNumMerge << 0x12);
    }
    if (pOpenParam->enable_option << 0x19 < 0)
    {
        if (instance->codecMode == 3)
        {
            iVar3 = (pOpenParam->EncStdParam).waveParam.intraMbRefreshArg;
            uVar4 = (pOpenParam->EncStdParam).waveParam.intraMbRefreshMode;
        }
        else
        {
            iVar3 = (pOpenParam->EncStdParam).waveParam.intraRefreshArg;
            uVar4 = (pOpenParam->EncStdParam).waveParam.intraRefreshMode;
        }
        codec3_write_register(coreIdx,0x148,uVar4 | iVar3 << 0x10);
    }
    if (pOpenParam->enable_option << 0xf < 0)
    {
        if (instance->codecMode == 1)
        {
            iVar3 = (pOpenParam->EncStdParam).waveParam.independSliceModeArg;
            uVar4 = (pOpenParam->EncStdParam).waveParam.independSliceMode;
        }
        else
        {
            if (instance->codecMode != 3) goto LAB_0006e830;
            iVar3 = (pOpenParam->EncStdParam).waveParam.avcSliceArg;
            uVar4 = (pOpenParam->EncStdParam).waveParam.avcSliceMode;
        }
        codec3_write_register(coreIdx,0x140,uVar4 | iVar3 << 0x10);
    }
LAB_0006e830:
    if ((instance->codecMode == 1) && (pOpenParam->enable_option << 0xe < 0))
    {
        codec3_write_register (coreIdx,0x144, (pOpenParam->EncStdParam).waveParam.dependSliceMode | (pOpenParam->EncStdParam).waveParam.dependSliceModeArg << 0x10);
    }
    if ((instance->codecMode == 1) && (pOpenParam->enable_option << 0xc < 0))
    {
        codec3_write_register (coreIdx,0x1a0, (pOpenParam->EncStdParam).waveParam.nrYEnable | (pOpenParam->EncStdParam).waveParam.nrCrEnable << 2 | (pOpenParam->EncStdParam).waveParam.nrCbEnable << 1 | (pOpenParam->EncStdParam).waveParam.nrNoiseEstEnable << 3 | (pOpenParam->EncStdParam).waveParam.nrNoiseSigmaY << 4 | (pOpenParam->EncStdParam).waveParam.nrNoiseSigmaCb << 0xc | (pOpenParam->EncStdParam).waveParam.nrNoiseSigmaCr << 0x14);
        codec3_write_register (coreIdx,0x1a4, (pOpenParam->EncStdParam).waveParam.nrIntraWeightY | (pOpenParam->EncStdParam).waveParam.nrIntraWeightCr << 10 | (pOpenParam->EncStdParam).waveParam.nrIntraWeightCb << 5 | (pOpenParam->EncStdParam).waveParam.nrInterWeightY << 0xf | (pOpenParam->EncStdParam).waveParam.nrInterWeightCb << 0x14 | (pOpenParam->EncStdParam).waveParam.nrInterWeightCr << 0x19);
    }
    if (pOpenParam->enable_option << 0xb < 0)
    {
        uVar4 = instance->codecMode;
        bVar9 = uVar4 != 3;
        if (bVar9)
        {
            uVar4 = 0;
        }
        if (!bVar9)
        {
            uVar4 = (pOpenParam->EncStdParam).waveParam.s2fmeDisable;
        }
        if (!bVar9)
        {
            uVar4 = uVar4 << 0x1d;
        }
        codec3_write_register (coreIdx,0x1a8, uVar4 | (pOpenParam->EncStdParam).waveParam.bgThrDiff << 1 | (pOpenParam->EncStdParam).waveParam.bgThrMeanDiff << 10 | (pOpenParam->EncStdParam).waveParam.bgLambdaQp << 0x12 | ((pOpenParam->EncStdParam).waveParam.bgDeltaQp & 0x1fU) << 0x18);
    }
    if ((instance->codecMode == 1) && (pOpenParam->enable_option << 10 < 0))
    {
        codec3_write_register (coreIdx,0x184, ((pOpenParam->EncStdParam).waveParam.pu04IntraPlanarDeltaRate & 0xffU) << 8 | (u32)*(u8 *)((int)&pOpenParam->EncStdParam + 0x220) | (pOpenParam->EncStdParam).waveParam.pu04IntraAngleDeltaRate << 0x18 | (u32)*(u8 *)((int)&pOpenParam->EncStdParam + 0x234) << 0x10);
        codec3_write_register (coreIdx,0x188, ((pOpenParam->EncStdParam).waveParam.pu08IntraPlanarDeltaRate & 0xffU) << 8 | (u32)*(u8 *)((int)&pOpenParam->EncStdParam + 0x224) | (pOpenParam->EncStdParam).waveParam.pu08IntraAngleDeltaRate << 0x18 | (u32)*(u8 *)((int)&pOpenParam->EncStdParam + 0x240) << 0x10);
        codec3_write_register (coreIdx,0x18c, ((pOpenParam->EncStdParam).waveParam.pu16IntraPlanarDeltaRate & 0xffU) << 8 | (u32)*(u8 *)((int)&pOpenParam->EncStdParam + 0x228) | (pOpenParam->EncStdParam).waveParam.pu16IntraAngleDeltaRate << 0x18 | (u32)*(u8 *)((int)&pOpenParam->EncStdParam + 0x24c) << 0x10);
        codec3_write_register (coreIdx,400, ((pOpenParam->EncStdParam).waveParam.pu32IntraPlanarDeltaRate & 0xffU) << 8 | (u32)*(u8 *)((int)&pOpenParam->EncStdParam + 0x22c) | (pOpenParam->EncStdParam).waveParam.pu32IntraAngleDeltaRate << 0x18 | (u32)*(u8 *)((int)&pOpenParam->EncStdParam + 600) << 0x10);
        codec3_write_register (coreIdx,0x194, ((pOpenParam->EncStdParam).waveParam.cu08InterDeltaRate & 0xffU) << 8 | (u32)*(u8 *)((int)&pOpenParam->EncStdParam + 0x268) << 0x10 | (u32)*(u8 *)((int)&pOpenParam->EncStdParam + 0x260));
        codec3_write_register (coreIdx,0x198, ((pOpenParam->EncStdParam).waveParam.cu16InterDeltaRate & 0xffU) << 8 | (u32)*(u8 *)((int)&pOpenParam->EncStdParam + 0x274) << 0x10 | (u32)*(u8 *)((int)&pOpenParam->EncStdParam + 0x26c));
        codec3_write_register (coreIdx,0x19c, ((pOpenParam->EncStdParam).waveParam.cu32InterDeltaRate & 0xffU) << 8 | (u32)*(u8 *)((int)&pOpenParam->EncStdParam + 0x280) << 0x10 | (u32)*(u8 *)((int)&pOpenParam->EncStdParam + 0x278));
    }
    if ((instance->codecMode == 1) && (pOpenParam->enable_option << 9 < 0))
    {
        codec3_write_register(coreIdx,0x1ac,(pOpenParam->EncStdParam).waveParam.customLambdaAddr);
    }
    Wave5BitIssueCommand(instance,0x200);
    iVar3 = codec3_wait_vpu_busy(coreIdx,__VPU_BUSY_TIMEOUT,0x70);
    if (iVar3 == -1)
    {
        if (instance->logEnFlag != 0)
        {
            codec3_log(coreIdx,0x200,2);
        }
    }
    else
    {
        uVar4 = codec3_read_register(coreIdx,0x1e0);
        (paVar6->encInfo).instanceQueueCount = (uVar4 & 0xffffff) >> 0x10;
        (paVar6->encInfo).reportQueueCount = uVar4 & 0xffff;
        uVar4 = codec3_read_register(coreIdx,0x108);
        if (uVar4 != 0)
        {
            UnlockCore(coreIdx);
            return RETCODE_SUCCESS;
        }
        uVar4 = codec3_read_register(instance->coreIdx,0x10c);
        if ((uVar4 != 1) && (-1 < ven_log_filters[0xe].log_level))
        {
            CamOsPrintf("[ven-e][%s] %s FAIL_REASON = 0x%x\n",ven_log_filters[0xe].tag_str, __FUNCTION__,uVar4);
        }
        UnlockCore(coreIdx);
        if (uVar4 == 1)
        {
            return RETCODE_QUEUEING_FAILURE;
        }
        if (uVar4 == 0x40)
        {
            return RETCODE_MEMORY_ACCESS_VIOLATION;
        }
        if (uVar4 != 0x20000)
        {
            if (uVar4 == 0x200000)
            {
                RVar2 = RETCODE_ERROR_FW_FATAL;
            }
            else
            {
                RVar2 = RETCODE_FAILURE;
            }
            return RVar2;
        }
    }
    return RETCODE_VPU_RESPONSE_TIMEOUT;
}

RetType Wave5VpuGetSrcBufFlag(CodecInst *instance, uint32 *flag)
{
    RetType ret = RETCODE_SUCCESS;

    ret = SendQuery(instance, GET_SRC_BUF_FLAG);

    if (ret != RETCODE_SUCCESS)
        return RETCODE_QUERY_FAILURE;

    *flag = VpuReadReg(instance->coreIdx, W5_RET_ENC_SRC_BUF_FLAG);

    return RETCODE_SUCCESS;
}

static const uint32 presetGopSize[9] = {1, 1, 1, 1, 2, 4, 4, 4, 8};
RetType CheckEncCommonParamValid(EncOpenInfo *pOpenInfo)
{
    RetType ret = RETCODE_SUCCESS;
    int32 low_delay = 0;
    int32 intra_period_gop_step_size;
    int32 i;
    EncWaveParam *param = &pOpenInfo->EncStdParam.waveParam;

    if (param->gopPresetIdx == 0)
    {
        int32 minVal = 0;
        if (param->gopParam.customGopSize > 1)
        {
            minVal = param->gopParam.picParam[0].pocOffset;
            low_delay = 1;
            for (i = 1; i < param->gopParam.customGopSize; i++)
            {
                if (minVal > param->gopParam.picParam[i].pocOffset)
                {
                    low_delay = 0;
                    break;
                }
                minVal = param->gopParam.picParam[i].pocOffset;
            }
        }
    }
    else if (param->gopPresetIdx == 1 || param->gopPresetIdx == 2 || param->gopPresetIdx == 3 || param->gopPresetIdx == 6 || param->gopPresetIdx == 7)
        low_delay = 1;
    intra_period_gop_step_size = low_delay ? 1 : (param->gopPresetIdx == 0) ? param->gopParam.customGopSize : presetGopSize[param->gopPresetIdx];
    if (pOpenInfo->bitstreamFormat == STD_HEVC)
    {
        if (!low_delay && (param->intraPeriod != 0) && (param->decodingRefreshType != 0) && (intra_period_gop_step_size != 0) && (param->intraPeriod % intra_period_gop_step_size) != 0)
        {
            VLOG_ERR("CFG FAIL : Not support intra period[%d] for the gop structure\n", param->intraPeriod);
            VLOG_ERR("RECOMMEND CONFIG PARAMETER : Intra period = %d\n", intra_period_gop_step_size * (param->intraPeriod / intra_period_gop_step_size));
            ret = RETCODE_FAILURE;
        }
    }
    else if (pOpenInfo->bitstreamFormat == STD_SVAC)
    {
        if (!low_delay && (param->intraPeriod != 0) && (intra_period_gop_step_size != 0) && (param->intraPeriod % intra_period_gop_step_size) != 1)
        {
            VLOG_ERR("CFG FAIL : Not support intra period[%d] for the gop structure\n", param->intraPeriod);
            VLOG_ERR("RECOMMEND CONFIG PARAMETER : Intra period = %d\n", intra_period_gop_step_size * (param->intraPeriod / intra_period_gop_step_size));
            ret = RETCODE_FAILURE;
        }
    }
    if (!low_delay && (param->intraPeriod != 0) && (intra_period_gop_step_size != 0) && ((param->intraPeriod % intra_period_gop_step_size) == 1) && param->decodingRefreshType == 0)
    {
        VLOG_ERR("CFG FAIL : Not support decoding refresh type[%d] for closed gop structure\n", param->decodingRefreshType);
        VLOG_ERR("RECOMMEND CONFIG PARAMETER : Decoding refresh type = IDR\n");
        ret = RETCODE_FAILURE;
    }
    if (param->gopPresetIdx == 0)
    {
        for (i = 0; i < param->gopParam.customGopSize; i++)
        {
            if (param->gopParam.picParam[i].temporalId >= MAX_NUM_TEMPORAL_LAYER)
            {
                VLOG_ERR("CFG FAIL : temporalId %d exceeds MAX_NUM_TEMPORAL_LAYER\n", param->gopParam.picParam[i].temporalId);
                VLOG_ERR( "RECOMMEND CONFIG PARAMETER : Adjust temporal ID under MAX_NUM_TEMPORAL_LAYER(7) in GOP structure\n");
                ret = RETCODE_FAILURE;
            }
            if (param->gopParam.picParam[i].temporalId < 0)
            {
                VLOG_ERR("CFG FAIL : Must be %d-th temporal_id >= 0\n", param->gopParam.picParam[i].temporalId);
                VLOG_ERR("RECOMMEND CONFIG PARAMETER : Adjust temporal layer above '0' in GOP structure\n");
                ret = RETCODE_FAILURE;
            }
        }
    }
    if (param->useRecommendEncParam == 0)
    {
        int align_32_width_flag = pOpenInfo->picWidth % 32;
        int align_16_width_flag = pOpenInfo->picWidth % 16;
        int align_8_width_flag = pOpenInfo->picWidth % 8;
        int align_32_height_flag = pOpenInfo->picHeight % 32;
        int align_16_height_flag = pOpenInfo->picHeight % 16;
        int align_8_height_flag = pOpenInfo->picHeight % 8;
        if (((param->cuSizeMode & 0x1) == 0) && ((align_8_width_flag != 0) || (align_8_height_flag != 0)))
        {
            VLOG_ERR( "CFG FAIL : Picture width and height must be aligned with 8 pixels when enable CU8x8 of cuSizeMode \n");
            VLOG_ERR("RECOMMEND CONFIG PARAMETER : cuSizeMode |= 0x1 (CU8x8)\n");
            ret = RETCODE_FAILURE;
        }
        else if (((param->cuSizeMode & 0x1) == 0) && ((param->cuSizeMode & 0x2) == 0) && ((align_16_width_flag != 0) || (align_16_height_flag != 0)))
        {
            VLOG_ERR( "CFG FAIL : Picture width and height must be aligned with 16 pixels when enable CU16x16 of " "cuSizeMode\n");
            VLOG_ERR("RECOMMEND CONFIG PARAMETER : cuSizeMode |= 0x2 (CU16x16)\n");
            ret = RETCODE_FAILURE;
        }
        else if (((param->cuSizeMode & 0x1) == 0) && ((param->cuSizeMode & 0x2) == 0) && ((param->cuSizeMode & 0x4) == 0) && ((align_32_width_flag != 0) || (align_32_height_flag != 0)))
        {
            VLOG_ERR( "CFG FAIL : Picture width and height must be aligned with 32 pixels when enable CU32x32 of " "cuSizeMode\n");
            VLOG_ERR("RECOMMEND CONFIG PARAMETER : cuSizeMode |= 0x4 (CU32x32)\n");
            ret = RETCODE_FAILURE;
        }
    }
    {
        int num_ctb_in_width = VPU_ALIGN64(pOpenInfo->picWidth) >> 6;
        if (param->wppEnable == 1 && param->independSliceMode == 1)
        {
            if (param->independSliceModeArg % num_ctb_in_width)
            {
                VLOG_ERR( "CFG FAIL : If WaveFrontSynchro(WPP) '1', the number of IndeSliceArg(ctb_num) must be multiple of " "num_ctb_in_width\n");
                VLOG_ERR("RECOMMEND CONFIG PARAMETER : IndeSliceArg = num_ctb_in_width * a\n");
                ret = RETCODE_FAILURE;
            }
        }
    }
    if (param->wppEnable == 1 && param->dependSliceMode != 0)
    {
        VLOG_ERR("CFG FAIL : If WaveFrontSynchro(WPP) '1', the option of multi-slice must be '0'\n");
        VLOG_ERR("RECOMMEND CONFIG PARAMETER : independSliceMode = 0, dependSliceMode = 0\n");
        ret = RETCODE_FAILURE;
    }
    if (param->independSliceMode == 0 && param->dependSliceMode != 0)
    {
        VLOG_ERR("CFG FAIL : If independSliceMode is '0', dependSliceMode must be '0'\n");
        VLOG_ERR("RECOMMEND CONFIG PARAMETER : independSliceMode = 1, independSliceModeArg = TotalCtuNum\n");
        ret = RETCODE_FAILURE;
    }
    else if ((param->independSliceMode == 1) && (param->dependSliceMode == 1))
    {
        if (param->independSliceModeArg < param->dependSliceModeArg)
        {
            VLOG_ERR( "CFG FAIL : If independSliceMode & dependSliceMode is both '1' (multi-slice with ctu count), must be " "independSliceModeArg >= dependSliceModeArg\n");
            VLOG_ERR("RECOMMEND CONFIG PARAMETER : dependSliceMode = 0\n");
            ret = RETCODE_FAILURE;
        }
    }
    if (param->independSliceMode != 0)
    {
        if (param->independSliceModeArg > 65535)
        {
            VLOG_ERR("CFG FAIL : If independSliceMode is not 0, must be independSliceModeArg <= 0xFFFF\n");
            ret = RETCODE_FAILURE;
        }
    }
    if (param->dependSliceMode != 0)
    {
        if (param->dependSliceModeArg > 65535)
        {
            VLOG_ERR("CFG FAIL : If dependSliceMode is not 0, must be dependSliceModeArg <= 0xFFFF\n");
            ret = RETCODE_FAILURE;
        }
    }
    if (param->confWinTop % 2)
    {
        VLOG_ERR("CFG FAIL : conf_win_top : %d value is not available. The value should be equal to multiple of 2.\n", param->confWinTop);
        ret = RETCODE_FAILURE;
    }
    if (param->confWinBot % 2)
    {
        VLOG_ERR("CFG FAIL : conf_win_bot : %d value is not available. The value should be equal to multiple of 2.\n", param->confWinBot);
        ret = RETCODE_FAILURE;
    }
    if (param->confWinLeft % 2)
    {
        VLOG_ERR("CFG FAIL : conf_win_left : %d value is not available. The value should be equal to multiple of 2.\n", param->confWinLeft);
        ret = RETCODE_FAILURE;
    }
    if (param->confWinRight % 2)
    {
        VLOG_ERR( "CFG FAIL : conf_win_right : %d value is not available. The value should be equal to multiple of 2.\n", param->confWinRight);
        ret = RETCODE_FAILURE;
    }
    if (param->cuSizeMode == 0)
    {
        VLOG_ERR("CFG FAIL :  EnCu8x8, EnCu16x16, and EnCu32x32 must be equal to 1 respectively.\n");
        ret = RETCODE_FAILURE;
    }
    if (param->losslessEnable && (param->nrYEnable || param->nrCbEnable || param->nrCrEnable))
    {
        VLOG_ERR( "CFG FAIL : LosslessCoding and NoiseReduction (EnNrY, EnNrCb, and EnNrCr) cannot be used " "simultaneously.\n");
        ret = RETCODE_FAILURE;
    }
    if (param->losslessEnable && param->bgDetectEnable)
    {
        VLOG_ERR("CFG FAIL : LosslessCoding and BgDetect cannot be used simultaneously.\n");
        ret = RETCODE_FAILURE;
    }
    if (param->losslessEnable && pOpenInfo->rcEnable)
    {
        VLOG_ERR("CFG FAIL : osslessCoding and RateControl cannot be used simultaneously.\n");
        ret = RETCODE_FAILURE;
    }
    if (param->losslessEnable && param->roiEnable)
    {
        VLOG_ERR("CFG FAIL : LosslessCoding and Roi cannot be used simultaneously.\n");
        ret = RETCODE_FAILURE;
    }
    if (param->losslessEnable && !param->skipIntraTrans)
    {
        VLOG_ERR("CFG FAIL : IntraTransSkip must be enabled when LosslessCoding is enabled.\n");
        ret = RETCODE_FAILURE;
    }
    {
        int32 num_ctu_row = (pOpenInfo->picHeight + 63) / 64;
        int32 num_ctu_col = (pOpenInfo->picWidth + 63) / 64;
        if (param->intraRefreshMode != 0 && param->intraRefreshArg <= 0)
        {
            VLOG_ERR("CFG FAIL : IntraCtuRefreshArg must be greater then 0 when IntraCtuRefreshMode is enabled.\n");
            ret = RETCODE_FAILURE;
        }
        if (param->intraRefreshMode == 1 && param->intraRefreshArg > num_ctu_row)
        {
            VLOG_ERR("CFG FAIL : IntraCtuRefreshArg must be less then the number of CTUs in a row when IntraCtuRefreshMode is equal to 1.\n");
            ret = RETCODE_FAILURE;
        }
        if (param->intraRefreshMode == 2 && param->intraRefreshArg > num_ctu_col)
        {
            VLOG_ERR("CFG FAIL : IntraCtuRefreshArg must be less then the number of CTUs in a column when IntraCtuRefreshMode is equal to 2.\n");
            ret = RETCODE_FAILURE;
        }
        if (param->intraRefreshMode == 3 && param->intraRefreshArg > num_ctu_row * num_ctu_col)
        {
            VLOG_ERR("CFG FAIL : IntraCtuRefreshArg must be less then the number of CTUs in a picture when IntraCtuRefreshMode is equal to 3.\n");
            ret = RETCODE_FAILURE;
        }
        if (param->intraRefreshMode == 4 && param->intraRefreshArg > num_ctu_row * num_ctu_col)
        {
            VLOG_ERR("CFG FAIL : IntraCtuRefreshArg must be less then the number of CTUs in a picture when IntraCtuRefreshMode is equal to 4.\n");
            ret = RETCODE_FAILURE;
        }
        if (param->intraRefreshMode == 4 && param->losslessEnable)
        {
            VLOG_ERR("CFG FAIL : LosslessCoding and IntraCtuRefreshMode (4) cannot be used simultaneously.\n");
            ret = RETCODE_FAILURE;
        }
        if (param->intraRefreshMode == 4 && param->roiEnable)
        {
            VLOG_ERR("CFG FAIL : Roi and IntraCtuRefreshMode (4) cannot be used simultaneously.\n");
            ret = RETCODE_FAILURE;
        }
    }
    return ret;
}

RetType CheckEncRcParamValid(EncOpenInfo *pOpenInfo)
{
    RetType RVar1;

    if (pOpenInfo->rcEnable == 1)
    {
        if ((((pOpenInfo->EncStdParam).waveParam.maxQpI < (pOpenInfo->EncStdParam).waveParam.minQpI) || ((pOpenInfo->EncStdParam).waveParam.maxQpP < (pOpenInfo->EncStdParam).waveParam.minQpP)) || ((pOpenInfo->EncStdParam).waveParam.maxQpB < (pOpenInfo->EncStdParam).waveParam.minQpB))
        {
            if (-1 < ven_log_filters[0xe].log_level)
            {
                CamOsPrintf("[ven-e][%s] CFG FAIL : Not allowed MinQP > MaxQP\n", ven_log_filters[0xe].tag_str);
            }
            if (-1 < ven_log_filters[0xe].log_level)
            {
                CamOsPrintf("[ven-e][%s] RECOMMEND CONFIG PARAMETER : MinQP = MaxQP\n", ven_log_filters[0xe].tag_str);
            }
            RVar1 = RETCODE_FAILURE;
        }
        else
        {
            RVar1 = RETCODE_SUCCESS;
        }
        if ((int)((u32)pOpenInfo->frameRateInfoV2.frameRateInfoDen * pOpenInfo->bitRate + pOpenInfo->bitRate) <= (int)(u32)pOpenInfo->frameRateInfoV2.frameRateInfoNum )
        {
            if (-1 < ven_log_filters[0xe].log_level)
            {
                CamOsPrintf("[ven-e][%s] CFG FAIL : Not allowed EncBitRate <= FrameRate\n", ven_log_filters[0xe].tag_str);
            }
            if (-1 < ven_log_filters[0xe].log_level)
            {
                CamOsPrintf("[ven-e][%s] RECOMMEND CONFIG PARAMETER : EncBitRate = FrameRate * 10000\n", ven_log_filters[0xe].tag_str);
            }
            RVar1 = RETCODE_FAILURE;
        }
        return RVar1;
    }
    return RETCODE_SUCCESS;
}

RetType CheckEncCustomGopParamValid(EncOpenInfo *pOpenInfo)
{
    CustomGopPicParam *pCVar1;
    int iVar2;
    RetType RVar3;
    int iVar4;
    CustomGopPicParam *pCVar5;
    int b;
    int iVar6;
    CustomGopPicParam *pCVar7;
    int iVar8;
    u64 uVar9;
    int32 enc_tid[17];
    CustomGopPicParam new_gop[17];

    b = (pOpenInfo->EncStdParam).waveParam.gopParam.customGopSize;
    iVar6 = 0;
    pCVar5 = new_gop;
    new_gop[0].pocOffset = 0;
    new_gop[0].temporalId = 0;
    new_gop[0].picType = 0;
    enc_tid[0] = 0;
    pCVar7 = pCVar5;
    iVar8 = 0;
    while (iVar8 < b * 2)
    {
        uVar9 = (((u64)(u32)((int)(iVar8) % (int)(b)) << 32) | (u32)((int)(iVar8) / (int)(b)));
        iVar6 = (int)(uVar9 >> 0x20);
        iVar2 = ((int)(iVar8) / (int)(b));
        iVar2 = b * iVar2;
        pCVar7[1].pocOffset = *(int *)((int)&pOpenInfo->EncStdParam + iVar6 * 0x1c + 200) + iVar2;
        pCVar7[1].temporalId = *(int *)((int)&pOpenInfo->EncStdParam + iVar6 * 0x1c + 0xdc);
        pCVar7[1].picType = *(int *)((int)&pOpenInfo->EncStdParam + iVar6 * 0x1c + 0xc4);
        iVar4 = *(int *)((int)&pOpenInfo->EncStdParam + iVar6 * 0x1c + 0xd8);
        pCVar7[1].refPocL0 = *(int *)((int)&pOpenInfo->EncStdParam + iVar6 * 0x1c + 0xd4) + iVar2;
        pCVar7[1].refPocL1 = iVar2 + iVar4;
        enc_tid[iVar8 + 1] = -1;
        pCVar7 = pCVar7 + 1;
        iVar8 = iVar8 + 1;
    }
    RVar3 = RETCODE_SUCCESS;
    for (iVar8 = 1; iVar8 + -1 < b; iVar8 = iVar8 + 1)
    {
        if (*(int *)((int)&pOpenInfo->EncStdParam + iVar6 * 0x1c + 200) < 1)
        {
            if (-1 < ven_log_filters[0xe].log_level)
            {
                CamOsPrintf("[ven-e][%s] CFG FAIL : the POC of the %d-th picture must be greater then -1\n", ven_log_filters[0xe].tag_str,iVar8);
            }
            RVar3 = RETCODE_FAILURE;
        }
        if (b < *(int *)((int)&pOpenInfo->EncStdParam + iVar6 * 0x1c + 200))
        {
            if (-1 < ven_log_filters[0xe].log_level)
            {
                CamOsPrintf("[ven-e][%s] CFG FAIL : the POC of the %d-th picture must be less then GopSize + 1\n" ,ven_log_filters[0xe].tag_str,iVar8);
            }
            RVar3 = RETCODE_FAILURE;
        }
        if (*(int *)((int)&pOpenInfo->EncStdParam + iVar6 * 0x1c + 0xdc) < 0)
        {
            if (-1 < ven_log_filters[0xe].log_level)
            {
                CamOsPrintf("[ven-e][%s] CFG FAIL : the temporal_id of the %d-th picture must be greater than -1\n" ,ven_log_filters[0xe].tag_str,iVar8);
            }
            RVar3 = RETCODE_FAILURE;
        }
    }
    iVar8 = 1;
    do
    {
        if (b * 2 + 1 <= iVar8)
        {
            return RVar3;
        }
        if (b < iVar8)
        {
            iVar6 = pCVar5[1].picType;
            if (iVar6 != 0)
            {
                iVar2 = pCVar5[1].refPocL0;
                iVar4 = enc_tid[iVar2];
                if (iVar4 < 0)
                {
                    if (-1 < ven_log_filters[0xe].log_level)
                    {
                        CamOsPrintf("[ven-e][%s] CFG FAIL : the 1st reference picture cannot be used as the reference of the picture (POC %d) in encoding order\n" ,ven_log_filters[0xe].tag_str,pCVar5[1].pocOffset - b);
                    }
                    RVar3 = RETCODE_FAILURE;
                }
                if (pCVar5[1].temporalId < iVar4)
                {
                    if (-1 < ven_log_filters[0xe].log_level)
                    {
                        CamOsPrintf("[ven-e][%s] CFG FAIL : the temporal_id of the picture (POC %d) is wrong\n", ven_log_filters[0xe].tag_str,pCVar5[1].pocOffset - b);
                    }
                    RVar3 = RETCODE_FAILURE;
                }
                if (pCVar5[1].pocOffset <= iVar2)
                {
                    if (-1 < ven_log_filters[0xe].log_level)
                    {
                        CamOsPrintf("[ven-e][%s] CFG FAIL : the POC of the 1st reference picture of %d-th picture is wrong\n" ,ven_log_filters[0xe].tag_str,pCVar5[1].pocOffset - b);
                    }
                    RVar3 = RETCODE_FAILURE;
                }
                if (iVar6 == 1) goto LAB_0006f4de;
            }
            iVar6 = pCVar5[1].refPocL1;
            iVar2 = enc_tid[iVar6];
            if (iVar2 < 0)
            {
                if (-1 < ven_log_filters[0xe].log_level)
                {
                    CamOsPrintf("[ven-e][%s] CFG FAIL : the 2nd reference picture cannot be used as the reference of the picture (POC %d) in encoding order\n" ,ven_log_filters[0xe].tag_str,pCVar5[1].pocOffset - b);
                }
                RVar3 = RETCODE_FAILURE;
            }
            if (pCVar5[1].temporalId < iVar2)
            {
                if (-1 < ven_log_filters[0xe].log_level)
                {
                    CamOsPrintf("[ven-e][%s] CFG FAIL : the temporal_id of %d-th picture is wrong\n", ven_log_filters[0xe].tag_str,pCVar5[1].pocOffset - b);
                }
                RVar3 = RETCODE_FAILURE;
            }
            if (iVar6 == pCVar5[1].pocOffset)
            {
                if (-1 < ven_log_filters[0xe].log_level)
                {
                    CamOsPrintf("[ven-e][%s] CFG FAIL : the POC of the 2nd reference picture of %d-th picture is wrong\n" ,ven_log_filters[0xe].tag_str,iVar6 - b);
                }
                RVar3 = RETCODE_FAILURE;
            }
        }
LAB_0006f4de:
        pCVar7 = pCVar5 + 1;
        iVar8 = iVar8 + 1;
        pCVar1 = pCVar5 + 1;
        pCVar5 = pCVar5 + 1;
        enc_tid[pCVar7->pocOffset] = pCVar1->temporalId;
    } while( true );
}

