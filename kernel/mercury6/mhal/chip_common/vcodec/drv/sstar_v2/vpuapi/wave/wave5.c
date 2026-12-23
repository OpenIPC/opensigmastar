#include "../../../../hal/m6/fwVPU_if.h"
#include "cam_os_wrapper.h"
#include "../../../common/inc/drv_venc_sys.h"
#include "../../../../hal/m6/common/inc/mhve_def.h"
#include "../../vdi/vdi.h"
#include "../vpuapi.h"
#include "../vpuapifunc.h"
#include "../product.h"
#include "wave5_regdefine.h"
#include "../../misc/mhal_venc_debug.h"
#include <linux/fs.h>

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
        VLOG_ERR("[%s:%u] RETURN ERR\n", __FUNCTION__, line);  \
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

inline void Wave5BitIssueCommand(CodecInst *instance, uint32 cmd)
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

static inline RetType SendQuery(CodecInst *instance, QUERY_OPT queryOpt)
{
    VpuWriteReg(instance->coreIdx, W5_QUERY_OPTION, queryOpt);
    VpuWriteReg(instance->coreIdx, W5_VPU_BUSY_STATUS, 1);
    Wave5BitIssueCommand(instance, W5_QUERY);
    if (codec3_wait_vpu_busy(instance->coreIdx, __VPU_BUSY_TIMEOUT, W5_VPU_BUSY_STATUS) == -1)
    {
        if (instance->logEnFlag)
            codec3_log(instance->coreIdx, W5_QUERY, 2);
        return RETCODE_VPU_RESPONSE_TIMEOUT;
    }

    if (VpuReadReg(instance->coreIdx, W5_RET_SUCCESS) == FALSE)
        return RETCODE_FAILURE;

    return RETCODE_SUCCESS;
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

static inline RetType SetupWave5Properties(uint32 coreIdx)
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
    vpuBuffer_t vbSram;
    uint32 i, regVal, remapSize;
    uint32 hwOption = 0;
    RetType ret = RETCODE_SUCCESS;
    uint32 vlc_size;
    uint32 cinfo_size;
    codec3_info_t *pcodec3_device = codec3_get_device_info(0);

    if (pcodec3_device->vpu_code_memory.size < size * 2)
    {
        VLOG_ERR("vpu_code_memory.size=0x%x, size=0x%x.\n", pcodec3_device->vpu_code_memory.size, size);
        return RETCODE_INSUFFICIENT_RESOURCE;
    }

    vlc_size = codec3_get_vlc_size(pcodec3_device->VencMaxSupportRes.Width, pcodec3_device->VencMaxSupportRes.Height);
    cinfo_size =
        codec3_get_cinfo_size(pcodec3_device->VencMaxSupportRes.Width, pcodec3_device->VencMaxSupportRes.Height);

    VLOG_INFO("VPU INIT Start!!!\n");

    {
        int nread;
        struct file *filp = (struct file *)firmware;

        nread = vfs_read(filp, (char *)pcodec3_device->vpu_code_memory.virt_addr, size * 2, &filp->f_pos);
        if (nread != size * 2)
        {
            VLOG_ERR("read fw bin failed.\n");
        }
    }

    if (pcodec3_device->VencMMACB.Flush)
        pcodec3_device->VencMMACB.Flush((void *)pcodec3_device->vpu_code_memory.virt_addr,
                                        pcodec3_device->vpu_code_memory.size);
    else if (pcodec3_device->VdecMMACB.Flush)
        pcodec3_device->VdecMMACB.Flush((void *)pcodec3_device->vpu_code_memory.virt_addr,
                                        pcodec3_device->vpu_code_memory.size);
    else
        CamOsMemFlush((void *)pcodec3_device->vpu_code_memory.virt_addr, pcodec3_device->vpu_code_memory.size);

    regVal = 0;
    VpuWriteReg(coreIdx, W5_PO_CONF, regVal);

    for (i = W5_CMD_REG_BASE; i < W5_CMD_REG_END; i += 4)
    {
        VpuWriteReg(coreIdx, i, 0x00);
    }

    VpuWriteReg(coreIdx, 0x164, pcodec3_device->eChipId);
    VpuWriteReg(coreIdx, 0x134, vlc_size);
    VpuWriteReg(coreIdx, 0x138, cinfo_size);
    VpuWriteReg(coreIdx, 0x158, pcodec3_device->vpu_vlc_cinfo_memory.phys_addr);
    VpuWriteReg(coreIdx, 0x15c, pcodec3_device->vpu_vlc_cinfo_memory.size);
    VpuWriteReg(coreIdx, 0x13c,
                (pcodec3_device->VencHwRingBlockOpt.skip_vlc_en << 4)
                    | (pcodec3_device->VencHwRingBlockOpt.cinfo_ring_en << 3)
                    | (pcodec3_device->VencHwRingBlockOpt.cinfo_block_en << 2)
                    | (pcodec3_device->VencHwRingBlockOpt.vlc_ring_en << 1)
                    | (pcodec3_device->VencHwRingBlockOpt.vlc_block_en << 0));
    VpuWriteReg(coreIdx, 0x148, pcodec3_device->ramlog_vdb.phys_addr);
    VpuWriteReg(coreIdx, 0x14c, pcodec3_device->ramlog_vdb.size);
    VpuWriteReg(coreIdx, 0x150, pcodec3_device->devshm_vdb.phys_addr);
    VpuWriteReg(coreIdx, 0x160, g_venc_clock_2ndpu / 100000);

    remapSize = (pcodec3_device->vpu_code_memory.size >> 12) & 0x1ff;
    regVal = 0x80000000 | (0 << 12) | (0 << 16) | (1 << 11) | remapSize;
    VpuWriteReg(coreIdx, W5_VPU_REMAP_CTRL, regVal);
    VpuWriteReg(coreIdx, W5_VPU_REMAP_VADDR, 0x00000000);
    VpuWriteReg(coreIdx, W5_VPU_REMAP_PADDR, pcodec3_device->vpu_code_memory.phys_addr);
    VpuWriteReg(coreIdx, W5_ADDR_CODE_BASE, pcodec3_device->vpu_code_memory.phys_addr);
    VpuWriteReg(coreIdx, W5_CODE_SIZE, pcodec3_device->vpu_code_memory.size);
    VpuWriteReg(coreIdx, W5_CODE_PARAM, 0);
    VpuWriteReg(coreIdx, W5_ADDR_TEMP_BASE, pcodec3_device->vpu_temp_memory.phys_addr);
    VpuWriteReg(coreIdx, W5_TEMP_SIZE, pcodec3_device->vpu_temp_memory.size);
    VpuWriteReg(coreIdx, W5_TIMEOUT_CNT, 0xffff);

    if (g_hw_uart_enable)
    {
        int divisor;
        int baudrate = 115200;
        int codec3_current_bclk;

        codec3_current_bclk = g_venc_clock_2ndpu / 1000000;
        divisor = ((codec3_current_bclk * 125000 + baudrate) * 8) / (baudrate * 16);
        hwOption = divisor << 16;
    }
    VpuWriteReg(coreIdx, W5_HW_OPTION, hwOption);

    regVal = 0xbd40;
    VpuWriteReg(coreIdx, W5_VPU_VINT_ENABLE, regVal);

    if (pcodec3_device->vdec_task_memory.size == 0)
    {
        VLOG_ERR("vdec_task_memory.size=0x%x phy=0x%lx.\n", pcodec3_device->vdec_task_memory.size,
                 pcodec3_device->vdec_task_memory.phys_addr);
        return RETCODE_INSUFFICIENT_RESOURCE;
    }
    VpuWriteReg(coreIdx, 0x140, 3);
    VpuWriteReg(coreIdx, 0x154, 0x18000);
    VpuWriteReg(coreIdx, 0x144, pcodec3_device->vdec_task_memory.phys_addr);

    regVal = VpuReadReg(coreIdx, W5_VPU_RET_VPU_CONFIG0);
    if (((regVal >> 16) & 1) == 1)
    {
        regVal = 0;
        codec3_fio_write_register(coreIdx, W5_BACKBONE_PROG_AXI_ID, regVal);
    }

    if (codec3_get_sram_memory(coreIdx, &vbSram) < 0)
        return RETCODE_INSUFFICIENT_RESOURCE;

    VpuWriteReg(coreIdx, W5_ADDR_SEC_AXI, vbSram.phys_addr);
    VpuWriteReg(coreIdx, W5_SEC_AXI_SIZE, vbSram.size);
    VpuWriteReg(coreIdx, W5_VPU_BUSY_STATUS, 1);
    VpuWriteReg(coreIdx, W5_COMMAND, W5_INIT_VPU);
    VpuWriteReg(coreIdx, W5_VPU_REMAP_CORE_START, 1);
    if (codec3_wait_vpu_busy(coreIdx, __VPU_BUSY_TIMEOUT, W5_VPU_BUSY_STATUS) == -1)
    {
        VLOG_ERR("VPU init(W5_VPU_REMAP_CORE_START) timeout\n");
        return RETCODE_VPU_RESPONSE_TIMEOUT;
    }

    regVal = VpuReadReg(coreIdx, W5_RET_SUCCESS);
    if (regVal == 0)
    {
        uint32 reasonCode = VpuReadReg(coreIdx, W5_RET_FAIL_REASON);
        VLOG_ERR("VPU init(W5_RET_SUCCESS) failed(%d) REASON CODE(%08x)\n", regVal, reasonCode);
        return RETCODE_FAILURE;
    }

    ret = SetupWave5Properties(coreIdx);
    return ret;
}

RetType Wave5VpuBuildUpDecParam(CodecInst *instance, DecOpenInfo *param)
{
    RetType ret = RETCODE_SUCCESS;
    DecInfo *pDecoderInfomation;
    VpuAttr *pAttr = &g_VpuCoreAttributes[instance->coreIdx];
    uint32 bsEndian = 0;
    codec3_info_t *pcodec3_device = codec3_get_device_info(0);

    pDecoderInfomation = &instance->CodecInfo->decInfo;

    pDecoderInfomation->streamReadAddrRegAddr = W5_RET_QUERY_DEC_BS_RD_PTR;
    pDecoderInfomation->streamWriteAddrRegAddr = W5_BS_WR_PTR;
    pDecoderInfomation->frmDisplayRegAddr = W5_RET_DEC_DISP_IDC;
    pDecoderInfomation->curPC = W5_VCPU_CUR_PC;
    pDecoderInfomation->inBusyFlagAddr = W5_VPU_BUSY_STATUS;

    if ((pAttr->supportDecoders & (1 << param->bitstreamFormat)) == 0)
        return RETCODE_NOT_SUPPORTED_FEATURE;

    switch (param->bitstreamFormat)
    {
        case STD_HEVC:
        case STD_AVS2:
        case STD_SVAC:
            pDecoderInfomation->seqChangeMask = SEQ_CHANGE_ENABLE_ALL_HEVC;
            break;
        case STD_VP9:
            pDecoderInfomation->seqChangeMask = SEQ_CHANGE_ENABLE_ALL_VP9;
            break;
        case STD_AVC:
            pDecoderInfomation->seqChangeMask = SEQ_CHANGE_ENABLE_ALL_AVC;
            break;
        default:
            return RETCODE_NOT_SUPPORTED_FEATURE;
    }

    pDecoderInfomation->scaleWidth = 0;
    pDecoderInfomation->scaleHeight = 0;
    pDecoderInfomation->targetSubLayerId =
        (param->bitstreamFormat == STD_AVS2) ? AVS2_MAX_SUB_LAYER_ID : HEVC_MAX_SUB_LAYER_ID;

    VpuWriteReg(instance->coreIdx, 0x130, pDecoderInfomation->customDisableFlag);

    pDecoderInfomation->vbTemp.phys_addr = pcodec3_device->vpu_temp_memory.phys_addr;
    pDecoderInfomation->vbTemp.size = pcodec3_device->vpu_temp_memory.size;

    VpuWriteReg(instance->coreIdx, W5_ADDR_WORK_BASE, pDecoderInfomation->vbWork.phys_addr);
    VpuWriteReg(instance->coreIdx, W5_WORK_SIZE, pDecoderInfomation->vbWork.size);
    VpuWriteReg(instance->coreIdx, W5_CMD_NUM_CQ_DEPTH_M1, 0);
    VpuWriteReg(instance->coreIdx, W5_CMD_DEC_BS_START_ADDR, pDecoderInfomation->startOfStreamBufAddr);
    VpuWriteReg(instance->coreIdx, W5_CMD_DEC_BS_SIZE, pDecoderInfomation->streamBufSize);

    bsEndian = codec3_convert_endian(instance->coreIdx, param->streamEndian);
    bsEndian = (~bsEndian & 0x0f);
    VpuWriteReg(instance->coreIdx, W5_CMD_BS_PARAM, bsEndian);

    VpuWriteReg(instance->coreIdx, W5_VPU_BUSY_STATUS, 1);
    VpuWriteReg(instance->coreIdx, W5_RET_SUCCESS, 0);

    Wave5BitIssueCommand(instance, W5_CREATE_INSTANCE);
    if (codec3_wait_vpu_busy(instance->coreIdx, __VPU_BUSY_TIMEOUT, W5_VPU_BUSY_STATUS) == -1)
    {
        if (instance->logEnFlag)
            codec3_log(instance->coreIdx, W5_CREATE_INSTANCE, 2);
        return RETCODE_VPU_RESPONSE_TIMEOUT;
    }

    if (VpuReadReg(instance->coreIdx, W5_RET_SUCCESS) == FALSE)
    {
        ret = RETCODE_FAILURE;
    }

    return ret;
}

RetType Wave5VpuDecInitSeq(CodecInst *instance)
{
    RetType ret = RETCODE_SUCCESS;
    DecInfo *pDecoderInfomation;
    uint32 cmdOption = INIT_SEQ_NORMAL, bsOption;
    uint32 regVal;

    if (instance == NULL)
        RETURN_ERR(475, RETCODE_UNKNOW_PARAM);

    pDecoderInfomation = &instance->CodecInfo->decInfo;
    if (pDecoderInfomation->thumbnailMode)
    {
        cmdOption = INIT_SEQ_W_THUMBNAIL;
    }

    bsOption = 0;
    switch (pDecoderInfomation->openInfo.bitstreamMode)
    {
        case BS_MODE_INTERRUPT:
            if (pDecoderInfomation->seqInitEscFlag == TRUE)
            {
                bsOption = BSOPTION_ENABLE_EXPLICIT_END;
            }
            break;
        case BS_MODE_PIC_END:
            bsOption = BSOPTION_ENABLE_EXPLICIT_END;
            break;
        default:
            RETURN_ERR(493, RETCODE_UNKNOW_PARAM);
    }

    if (pDecoderInfomation->endOfStream == 1)
        bsOption = 3;

    VpuWriteReg(instance->coreIdx, W5_BS_RD_PTR, pDecoderInfomation->streamReadAddr);
    VpuWriteReg(instance->coreIdx, W5_BS_WR_PTR, pDecoderInfomation->streamWriteAddr);

    pDecoderInfomation->rdPtrValidFlag = FALSE;

    VpuWriteReg(instance->coreIdx, W5_BS_OPTION, (1UL << 31) | bsOption);
    VpuWriteReg(instance->coreIdx, W5_COMMAND_OPTION, cmdOption);
    VpuWriteReg(instance->coreIdx, W5_CMD_DEC_USER_MASK, pDecoderInfomation->userDataEnFlag);

    Wave5BitIssueCommand(instance, W5_INIT_SEQ);
    if (codec3_wait_vpu_busy(instance->coreIdx, __VPU_BUSY_TIMEOUT, W5_VPU_BUSY_STATUS) == -1)
    {
        if (instance->logEnFlag)
            codec3_log(instance->coreIdx, W5_INIT_SEQ, 2);
        return RETCODE_VPU_RESPONSE_TIMEOUT;
    }

    regVal = VpuReadReg(instance->coreIdx, W5_RET_QUEUE_STATUS);
    pDecoderInfomation->instanceQueueCount = (regVal >> 16) & 0xff;
    pDecoderInfomation->totalQueueCount = (regVal & 0xffff);

    if (VpuReadReg(instance->coreIdx, W5_RET_SUCCESS) == FALSE)
    {
        regVal = VpuReadReg(instance->coreIdx, W5_RET_FAIL_REASON);
        if (regVal == WAVE5_SYSERR_QUEUEING_FAIL)
        {
            ret = RETCODE_QUEUEING_FAILURE;
        }
        else
        {
            VLOG_ERR("%s. FAIL_REASON = 0x%x\n", __FUNCTION__, regVal);
            if (regVal == WAVE5_SYSERR_ACCESS_VIOLATION_HW)
                ret = RETCODE_MEMORY_ACCESS_VIOLATION;
            else if (regVal == WAVE5_SYSERR_WATCHDOG_TIMEOUT)
                ret = RETCODE_VPU_RESPONSE_TIMEOUT;
            else if (regVal == WAVE5_SYSERR_VLC_BUF_FULL)
                ret = RETCODE_VLC_BUF_FULL;
            else if (regVal == WAVE5_SYSERR_TEMP_SEC_BUF_OVERFLOW)
                ret = RETCODE_ERROR_FW_FATAL;
            else
                ret = RETCODE_FAILURE;
        }
    }

    return ret;
}

static void GetDecSequenceResult(CodecInst *instance, DecInitParam *info)
{
    DecInfo *pDecoderInfomation = &instance->CodecInfo->decInfo;
    uint32 regVal;
    uint32 profileCompatibilityFlag;
    uint32 left, right, top, bottom;
    uint32 progressiveFlag, interlacedFlag, outputBitDepthMinus8;

    info->rdPtr = ProductVpuDecGetRdPtr(instance);
    pDecoderInfomation->streamReadAddr = info->rdPtr;

    pDecoderInfomation->frmDisplay = VpuReadReg(instance->coreIdx, W5_RET_DEC_DISP_IDC);

    regVal = VpuReadReg(instance->coreIdx, W5_RET_DEC_PIC_SIZE);
    info->picWidth = ((regVal >> 16) & 0xffff);
    info->picHeight = (regVal & 0xffff);
    info->minFrameBufferCount = VpuReadReg(instance->coreIdx, W5_RET_DEC_NUM_REQUIRED_FB);
    info->frameBufDelay = VpuReadReg(instance->coreIdx, W5_RET_DEC_NUM_REORDER_DELAY);

    regVal = VpuReadReg(instance->coreIdx, W5_RET_DEC_CROP_LEFT_RIGHT);
    left = (regVal >> 16) & 0xffff;
    right = regVal & 0xffff;
    regVal = VpuReadReg(instance->coreIdx, W5_RET_DEC_CROP_TOP_BOTTOM);
    top = (regVal >> 16) & 0xffff;
    bottom = regVal & 0xffff;

    info->picCropRect.left = left;
    info->picCropRect.right = info->picWidth - right;
    info->picCropRect.top = top;
    info->picCropRect.bottom = info->picHeight - bottom;

    regVal = VpuReadReg(instance->coreIdx, W5_RET_DEC_SEQ_PARAM);
    info->level = regVal & 0xff;
    profileCompatibilityFlag = (regVal >> 12) & 0xff;
    info->profile = (regVal >> 24) & 0x1f;
    info->tier = (regVal >> 29) & 0x01;
    info->maxSubLayers = (regVal >> 21) & 0x07;
    if (instance->codecMode == W_AVC_DEC)
    {
        info->constraint_set_flag[0] = (regVal >> 16) & 0x01;
        info->constraint_set_flag[1] = (regVal >> 17) & 0x01;
        info->constraint_set_flag[2] = (regVal >> 18) & 0x01;
        info->constraint_set_flag[3] = (regVal >> 19) & 0x01;
    }

    info->fRateNumerator = VpuReadReg(instance->coreIdx, W5_RET_DEC_FRAME_RATE_NR);
    info->fRateDenominator = VpuReadReg(instance->coreIdx, W5_RET_DEC_FRAME_RATE_DR);

    regVal = VpuReadReg(instance->coreIdx, W5_RET_DEC_COLOR_SAMPLE_INFO);
    info->lumaBitdepth = (regVal >> 0) & 0x0f;
    info->chromaBitdepth = (regVal >> 4) & 0x0f;
    info->chromaFormatIDC = (regVal >> 8) & 0x0f;
    info->aspectRateInfo = (regVal >> 16) & 0xff;
    info->isExtSAR = (info->aspectRateInfo == 255 ? TRUE : FALSE);
    if (info->isExtSAR == TRUE)
    {
        info->aspectRateInfo = VpuReadReg(instance->coreIdx, W5_RET_DEC_ASPECT_RATIO);
    }
    info->bitRate = VpuReadReg(instance->coreIdx, W5_RET_DEC_BIT_RATE);

    if (instance->codecMode == W_HEVC_DEC)
    {
        if (info->profile == 0)
        {
            if ((profileCompatibilityFlag & 0x06) == 0x06)
                info->profile = 1;
            else if ((profileCompatibilityFlag & 0x04) == 0x04)
                info->profile = 2;
            else if ((profileCompatibilityFlag & 0x08) == 0x08)
                info->profile = 3;
            else
                info->profile = 1;
        }

        progressiveFlag = (regVal >> 11) & 0x1;
        interlacedFlag = (regVal >> 10) & 0x1;
        if (progressiveFlag == 1 && interlacedFlag == 0)
            info->interlace = 0;
        else
            info->interlace = 1;
    }
    else if (instance->codecMode == W_AVS2_DEC)
    {
        outputBitDepthMinus8 = (regVal >> 30) & 0x3;
        if ((info->lumaBitdepth == 10) && (outputBitDepthMinus8 == 2))
            info->outputBitDepth = 10;
        else
            info->outputBitDepth = 8;

        progressiveFlag = (regVal >> 11) & 0x1;
        if (progressiveFlag == 1)
            info->interlace = 0;
        else
            info->interlace = 1;
    }
    else if (instance->codecMode == W_AVC_DEC)
    {
        info->interlace = 0;
    }
}

RetType Wave5VpuDecGetSeqInfo(CodecInst *instance, DecInitParam *info)
{
    RetType ret = RETCODE_SUCCESS;
    uint32 regVal, i;
    DecInfo *pDecoderInfomation;

    pDecoderInfomation = &instance->CodecInfo->decInfo;

    VpuWriteReg(instance->coreIdx, W5_CMD_DEC_ADDR_REPORT_BASE, pDecoderInfomation->userDataBufAddr);
    VpuWriteReg(instance->coreIdx, W5_CMD_DEC_REPORT_SIZE, pDecoderInfomation->userDataBufferSize);
    VpuWriteReg(instance->coreIdx, W5_CMD_DEC_REPORT_PARAM, 0);

    ret = SendQuery(instance, GET_RESULT);
    if (ret != RETCODE_SUCCESS)
    {
        regVal = VpuReadReg(instance->coreIdx, W5_RET_FAIL_REASON);
        if (regVal != WAVE5_SYSERR_QUEUEING_FAIL)
        {
            if (regVal == WAVE5_SYSERR_RESULT_NOT_READY)
                return RETCODE_REPORT_NOT_READY;

            VLOG_ERR("%s. FAIL_REASON = 0x%x\n", __FUNCTION__, regVal);
            if (regVal == WAVE5_SYSERR_ACCESS_VIOLATION_HW)
                return RETCODE_MEMORY_ACCESS_VIOLATION;
            else if (regVal == WAVE5_SYSERR_WATCHDOG_TIMEOUT)
                return RETCODE_VPU_RESPONSE_TIMEOUT;
            else if (regVal == WAVE5_SYSERR_VLC_BUF_FULL)
                return RETCODE_VLC_BUF_FULL;
            else if (regVal == WAVE5_SYSERR_TEMP_SEC_BUF_OVERFLOW)
                return RETCODE_ERROR_FW_FATAL;
        }
        return RETCODE_QUERY_FAILURE;
    }

    if (instance->logEnFlag)
        codec3_log(instance->coreIdx, W5_INIT_SEQ, 0);

    regVal = VpuReadReg(instance->coreIdx, W5_RET_QUEUE_STATUS);
    pDecoderInfomation->instanceQueueCount = (regVal >> 16) & 0xff;
    pDecoderInfomation->totalQueueCount = (regVal & 0xffff);

    if (VpuReadReg(instance->coreIdx, W5_RET_DEC_DECODING_SUCCESS) != 1)
    {
        info->seqInitErrReason = VpuReadReg(instance->coreIdx, W5_RET_DEC_ERR_INFO);
        ret = RETCODE_DECODE_HEADER_STREAM_EMPTY;
    }
    else
    {
        info->warnInfo = VpuReadReg(instance->coreIdx, W5_RET_DEC_WARN_INFO);
    }

    info->userDataNum = 0;
    info->userDataSize = 0;
    info->userDataBufFull = 0;
    info->userDataHeader = VpuReadReg(instance->coreIdx, W5_RET_DEC_USERDATA_IDC);
    if (info->userDataHeader != 0)
    {
        regVal = info->userDataHeader;
        for (i = 0; i < 32; i++)
        {
            if (i == 1)
            {
                if (regVal & (1 << i))
                    info->userDataBufFull = 1;
            }
            else
            {
                if (regVal & (1 << i))
                    info->userDataNum++;
            }
        }
        info->userDataSize = pDecoderInfomation->userDataBufferSize;
    }

    if (instance->codecMode == W_SVAC_DEC)
    {
        regVal = VpuReadReg(instance->coreIdx, W5_RET_DEC_SUB_LAYER_INFO);
        info->spatialSvcEnable = (regVal >> 16) & 0x1;
        info->spatialSvcMode = (regVal >> 17) & 0x1;
    }

    GetDecSequenceResult(instance, info);

    return ret;
}

RetType Wave5VpuDecRegisterFramebuffer(CodecInst *inst, FrameBuffer_t *fbArr, TiledMapType mapType, uint32 count)
{
    RetType ret = RETCODE_SUCCESS;
    DecInfo *pDecoderInfomation = &inst->CodecInfo->decInfo;
    DecInitParam *sequenceInfo = &inst->CodecInfo->decInfo.InitParam;
    int32 q, j, i, remain, idx, svcBLbaseIdx = 0;
    int32 coreIdx, startNo, endNo;
    uint32 regVal, cbcrInterleave, nv21, picSize;
    uint32 endian, yuvFormat = 0;
    uint32 addrY, addrCb, addrCr;
    uint32 stride;
    uint32 colorFormat = 0;
    uint32 outputFormat = 0;
    uint32 axiID;
    uint32 initPicWidth = 0, initPicHeight = 0;
    int32 lumaSize = 0, chromaSize = 0;
    uint32 scalerFlag = 0;
    uint32 bwbFlag = 0;

    if (pDecoderInfomation->openInfo.inPlaceBufferMode && mapType == COMPRESSED_FRAME_MAP)
    {
        count = pDecoderInfomation->InitParam.minFrameBufferCount;
        VLOG_INFO("Wave5VpuDecRegisterFrameBuffer count=%d \n", count);
    }

    coreIdx = inst->coreIdx;
    axiID = pDecoderInfomation->openInfo.virtAxiID;
    cbcrInterleave = pDecoderInfomation->openInfo.cbcrInterleave;
    nv21 = pDecoderInfomation->openInfo.nv21;

    initPicWidth = pDecoderInfomation->InitParam.picWidth;
    initPicHeight = pDecoderInfomation->InitParam.picHeight;

    if (inst->codecMode == W_SVAC_DEC && mapType == COMPRESSED_FRAME_MAP_SVAC_SVC_BL)
    {
        initPicWidth = pDecoderInfomation->InitParam.picWidth >> 1;
        initPicHeight = pDecoderInfomation->InitParam.picHeight >> 1;
        svcBLbaseIdx = count;
    }

    if (mapType >= COMPRESSED_FRAME_MAP)
    {
        if (pDecoderInfomation->openInfo.inPlaceBufferMode && mapType == COMPRESSED_FRAME_MAP
            && (inst->codecMode == W_HEVC_DEC || inst->codecMode == W_AVC_DEC))
        {
            lumaSize = CalcLumaSize(inst, inst->productId, fbArr[0].stride, fbArr[0].height, fbArr[0].format,
                                    fbArr[0].cbcrInterleave, fbArr[0].mapType, NULL);
            chromaSize = CalcChromaSize(inst, inst->productId, fbArr[0].stride, fbArr[0].height, fbArr[0].format,
                                        fbArr[0].cbcrInterleave, fbArr[0].mapType, NULL);
        }
        picSize = (initPicWidth << 16) | (initPicHeight);
    }
    else
    {
        pDecoderInfomation->scalerEnable = TRUE;
        pDecoderInfomation->scaleWidth =
            (pDecoderInfomation->scaleWidth == 0) ? initPicWidth : pDecoderInfomation->scaleWidth;
        pDecoderInfomation->scaleHeight =
            (pDecoderInfomation->scaleHeight == 0) ? initPicHeight : pDecoderInfomation->scaleHeight;
        picSize = (pDecoderInfomation->scaleWidth << 16) | (pDecoderInfomation->scaleHeight);
    }

    endian = codec3_convert_endian(coreIdx, fbArr[0].endian);
    VpuWriteReg(coreIdx, W5_PIC_SIZE, picSize);
    VpuWriteReg(coreIdx, 0x1dc,
                (pDecoderInfomation->openInfo.maxVerticalMV << 16) | pDecoderInfomation->openInfo.inPlaceBufferMode);

    yuvFormat = 0;
    if (mapType == LINEAR_FRAME_MAP)
    {
        uint32 justified = WTL_RIGHT_JUSTIFIED;
        uint32 formatNo = WTL_PIXEL_8BIT;

        switch (pDecoderInfomation->wtlFormat)
        {
            case FORMAT_420_P10_16BIT_MSB:
            case FORMAT_422_P10_16BIT_MSB:
                justified = WTL_RIGHT_JUSTIFIED;
                formatNo = WTL_PIXEL_16BIT;
                break;
            case FORMAT_420_P10_16BIT_LSB:
            case FORMAT_422_P10_16BIT_LSB:
                justified = WTL_LEFT_JUSTIFIED;
                formatNo = WTL_PIXEL_16BIT;
                break;
            case FORMAT_420_P10_32BIT_MSB:
            case FORMAT_422_P10_32BIT_MSB:
                justified = WTL_RIGHT_JUSTIFIED;
                formatNo = WTL_PIXEL_32BIT;
                break;
            case FORMAT_420_P10_32BIT_LSB:
            case FORMAT_422_P10_32BIT_LSB:
                justified = WTL_LEFT_JUSTIFIED;
                formatNo = WTL_PIXEL_32BIT;
                break;
            default:
                break;
        }
        yuvFormat = justified << 2 | formatNo;
    }

    stride = fbArr[0].stride;
    if (mapType == COMPRESSED_FRAME_MAP)
    {
        if (pDecoderInfomation->chFbcFrmIndex != -1)
            stride = fbArr[pDecoderInfomation->chFbcFrmIndex].stride;
    }
    else
    {
        if (pDecoderInfomation->chBwbFrmIndex != -1)
            stride = fbArr[pDecoderInfomation->chBwbFrmIndex].stride;
    }

    if (mapType == LINEAR_FRAME_MAP)
    {
        scalerFlag = pDecoderInfomation->scalerEnable;
        bwbFlag = 1;
        outputFormat = (nv21 << 1) | cbcrInterleave;
        switch (pDecoderInfomation->wtlFormat)
        {
            case FORMAT_422:
            case FORMAT_422_P10_16BIT_MSB:
            case FORMAT_422_P10_16BIT_LSB:
            case FORMAT_422_P10_32BIT_MSB:
            case FORMAT_422_P10_32BIT_LSB:
                colorFormat = 1;
                break;
            default:
                colorFormat = 0;
                break;
        }
    }

    regVal = (scalerFlag << 29) | (bwbFlag << 28) | (axiID << 24) | (1 << 23) | (yuvFormat << 20) | (colorFormat << 19)
             | (outputFormat << 16) | (stride);
    VpuWriteReg(coreIdx, W5_COMMON_PIC_INFO, regVal);

    if (mapType == LINEAR_FRAME_MAP)
    {
        VpuWriteReg(coreIdx, W5_SFB_OPTION, (1 << 4) | (1 << 3));
        VpuWriteReg(coreIdx, W5_SET_FB_NUM, 0);
        Wave5BitIssueCommand(inst, W5_SET_FB);
        if (codec3_wait_vpu_busy(coreIdx, __VPU_BUSY_TIMEOUT, W5_VPU_BUSY_STATUS) == -1)
        {
            return RETCODE_VPU_RESPONSE_TIMEOUT;
        }
    }

    remain = count;
    q = (remain + 7) / 8;
    idx = 0;
    for (j = 0; j < q; j++)
    {
        regVal = (pDecoderInfomation->openInfo.bwOptimization << 26) | (sequenceInfo->spatialSvcEnable << 28)
                 | (endian << 16) | ((j == q - 1) << 4) | ((j == 0) << 3);
        if (sequenceInfo->spatialSvcEnable == TRUE)
        {
            regVal |= ((mapType == COMPRESSED_FRAME_MAP_SVAC_SVC_BL) ? 0 : 1) << 27;
        }
        VpuWriteReg(coreIdx, W5_SFB_OPTION, regVal);
        startNo = j * 8;
        endNo = startNo + ((remain >= 8) ? 8 : remain) - 1;

        VpuWriteReg(coreIdx, W5_SET_FB_NUM, (startNo << 8) | endNo);

        for (i = 0; i < 8 && i < remain; i++)
        {
            addrY = fbArr[i + startNo].bufY;
            addrCb = fbArr[i + startNo].bufCb;
            addrCr = fbArr[i + startNo].bufCr;
            if (mapType == LINEAR_FRAME_MAP && pDecoderInfomation->openInfo.cbcrOrder == 1)
            {
                addrCb = fbArr[i + startNo].bufCr;
                addrCr = fbArr[i + startNo].bufCb;
            }
            VpuWriteReg(coreIdx, W5_ADDR_LUMA_BASE0 + (i << 4), addrY);
            VpuWriteReg(coreIdx, W5_ADDR_CB_BASE0 + (i << 4), addrCb);
            if (i + startNo == 0)
            {
                if (pDecoderInfomation->openInfo.inPlaceBufferMode == INPLACE_MODE_SHORTTERM
                    || pDecoderInfomation->openInfo.inPlaceBufferMode == INPLACE_MODE_LONGTERM)
                {
                    VpuWriteReg(coreIdx, 0x1a4, addrY + lumaSize - 1);
                    VpuWriteReg(coreIdx, 0x1a8, addrCb + chromaSize - 1);
                }
            }
            else if (i + startNo == 1 && pDecoderInfomation->openInfo.inPlaceBufferMode == INPLACE_MODE_LONGTERM)
            {
                VpuWriteReg(coreIdx, 0x1ac, addrY + lumaSize - 1);
                VpuWriteReg(coreIdx, 0x1b0, addrCb + chromaSize - 1);
            }
            VLOG_DEBUG("REGISTER FB[%02d] Y(0x%08x), Cb(0x%08x) ", i, addrY, addrCb);
            if (mapType >= COMPRESSED_FRAME_MAP && mapType <= COMPRESSED_FRAME_MAP_SVAC_SVC_BL)
            {
                VpuWriteReg(coreIdx, W5_ADDR_FBC_Y_OFFSET0 + (i << 4),
                            pDecoderInfomation->vpuBufFbcYTbl[idx + svcBLbaseIdx].phys_addr);
                VpuWriteReg(coreIdx, W5_ADDR_FBC_C_OFFSET0 + (i << 4),
                            pDecoderInfomation->vpuBufFbcCTbl[idx + svcBLbaseIdx].phys_addr);
                VpuWriteReg(coreIdx, W5_ADDR_MV_COL0 + (i << 2),
                            pDecoderInfomation->vpuBufMV[idx + svcBLbaseIdx].phys_addr);
                VLOG_DEBUG("Yo(0x%08x) Co(0x%08x), Mv(0x%08x)\n", pDecoderInfomation->vpuBufFbcYTbl[idx].phys_addr,
                           pDecoderInfomation->vpuBufFbcCTbl[idx].phys_addr, pDecoderInfomation->vpuBufMV[idx].phys_addr);
            }
            else
            {
                VpuWriteReg(coreIdx, W5_ADDR_CR_BASE0 + (i << 4), addrCr);
                VpuWriteReg(coreIdx, W5_ADDR_FBC_C_OFFSET0 + (i << 4), 0);
                VpuWriteReg(coreIdx, W5_ADDR_MV_COL0 + (i << 2), 0);
                VLOG_DEBUG("Cr(0x%08x)\n", addrCr);
            }
            idx++;
        }
        remain -= i;

        Wave5BitIssueCommand(inst, W5_SET_FB);
        if (codec3_wait_vpu_busy(coreIdx, __VPU_BUSY_TIMEOUT, W5_VPU_BUSY_STATUS) == -1)
        {
            return RETCODE_VPU_RESPONSE_TIMEOUT;
        }
    }

    regVal = VpuReadReg(coreIdx, W5_RET_SUCCESS);
    if (regVal == 0)
    {
        return RETCODE_FAILURE;
    }

    if (ConfigSecAXIWave(coreIdx, inst->codecMode, &pDecoderInfomation->IMIBufferInfo, initPicWidth, initPicHeight,
                         sequenceInfo->profile, sequenceInfo->level, 0)
        == 0)
    {
        return RETCODE_INSUFFICIENT_RESOURCE;
    }

    return ret;
}

RetType Wave5UpdateLinearInfo(CodecInst *instance, DecParam *option)
{
    RetType ret = RETCODE_SUCCESS;
    uint32 regVal;
    DecInfo *pDecoderInfomation = &instance->CodecInfo->decInfo;

    VpuWriteReg(instance->coreIdx, 0x154, (option->scaleWidth << 16) | option->scaleHeight);
    VpuWriteReg(instance->coreIdx, 0x158, option->addrLinearBufY);
    VpuWriteReg(instance->coreIdx, 0x15c, option->addrLinearBufCb);
    VpuWriteReg(instance->coreIdx, 0x160, option->addrLinearBufCr);
    VpuWriteReg(instance->coreIdx, 0x164, option->linearLumaStride);

    if (option->crop_y_end && option->crop_x_end)
    {
        if (option->crop_x_end > option->scaleWidth || option->crop_y_end > option->scaleHeight)
        {
            VLOG_ERR("%s %d. invalid param crop %x %x %x %x, scl %x %x\n", __FUNCTION__, 975, option->crop_x_st,
                     option->crop_x_end, option->crop_y_st, option->crop_y_end, option->scaleWidth,
                     option->scaleHeight);
            RETURN_ERR(977, RETCODE_UNKNOW_PARAM);
        }
        VpuWriteReg(instance->coreIdx, 0x170, (option->crop_x_end << 16) | option->crop_x_st);
        VpuWriteReg(instance->coreIdx, 0x174, (option->crop_y_end << 16) | option->crop_y_st);
    }
    else
    {
        VpuWriteReg(instance->coreIdx, 0x170, 0);
        VpuWriteReg(instance->coreIdx, 0x174, 0);
    }
    VpuWriteReg(instance->coreIdx, 0x178, option->tile_mode);

    VpuWriteReg(instance->coreIdx, W5_USE_SEC_AXI,
                (pDecoderInfomation->IMIBufferInfo.u.wave.useLfRowEnable << 15)
                    | (pDecoderInfomation->IMIBufferInfo.u.wave.useIpEnable << 9)
                    | (pDecoderInfomation->IMIBufferInfo.u.wave.useSclEnable << 5)
                    | (pDecoderInfomation->IMIBufferInfo.u.wave.useBitEnable << 0));

    ret = SendQuery(instance, UPDATE_LINEAR_INFO);
    if (ret != RETCODE_SUCCESS)
    {
        regVal = VpuReadReg(instance->coreIdx, W5_RET_FAIL_REASON);
        VLOG_ERR("update linear buf info fail, 0x%x, reason=0x%x\n", ret, regVal);
        return RETCODE_QUERY_FAILURE;
    }

    return ret;
}

RetType Wave5VpuDecode(CodecInst *instance, DecParam *option)
{
    uint32 modeOption = DEC_PIC_NORMAL, bsOption, regVal;
    DecOpenInfo *pOpenParam;
    int32 forceLatency = -1;
    DecInfo *pDecoderInfomation = &instance->CodecInfo->decInfo;

    pOpenParam = &pDecoderInfomation->openInfo;

    if (pDecoderInfomation->thumbnailMode)
    {
        modeOption = DEC_PIC_W_THUMBNAIL;
    }
    else if (option->skipframeMode)
    {
        switch (option->skipframeMode)
        {
            case 1:
                modeOption = SKIP_NON_IRAP;
                forceLatency = 0;
                break;
            case 2:
                modeOption = SKIP_NON_REF_PIC;
                break;
            default:
                break;
        }
    }

    if (instance->codecMode == W_SVAC_DEC)
    {
        if (option->selSvacLayer == 1)
            modeOption |= (1 << 6);
        else if (option->selSvacLayer == 2)
            modeOption |= (1 << 5);
    }

    if (pDecoderInfomation->targetSubLayerId < (pDecoderInfomation->InitParam.maxSubLayers - 1))
    {
        modeOption = SKIP_TEMPORAL_LAYER;
    }
    if (option->craAsBlaFlag == TRUE)
    {
        modeOption |= (1 << 5);
    }
    if (option->u8IgnoreTid)
    {
        modeOption |= (1 << 7);
    }
    if (option->repeat_frame)
    {
        modeOption |= (1 << 16);
    }

    if (pDecoderInfomation->reorderEnable == FALSE)
    {
        forceLatency = 0;
    }

    bsOption = 0;
    switch (pOpenParam->bitstreamMode)
    {
        case BS_MODE_INTERRUPT:
            bsOption = 0;
            break;
        case BS_MODE_PIC_END:
            bsOption = BSOPTION_ENABLE_EXPLICIT_END;
            break;
        default:
            RETURN_ERR(1093, RETCODE_UNKNOW_PARAM);
    }

    VpuWriteReg(instance->coreIdx, W5_BS_RD_PTR, pDecoderInfomation->streamReadAddr);
    VpuWriteReg(instance->coreIdx, W5_BS_WR_PTR, pDecoderInfomation->streamWriteAddr);
    if (pDecoderInfomation->endOfStream == 1)
        bsOption = 3;
    if (pOpenParam->bitstreamMode == BS_MODE_PIC_END)
        bsOption |= (1UL << 31);
    VpuWriteReg(instance->coreIdx, W5_BS_OPTION, bsOption);

    pDecoderInfomation->rdPtrValidFlag = FALSE;

    if (!pDecoderInfomation->IMIBufferInfo.u.wave.useBitEnable || !pDecoderInfomation->IMIBufferInfo.u.wave.useIpEnable
        || !pDecoderInfomation->IMIBufferInfo.u.wave.useLfRowEnable
        || !pDecoderInfomation->IMIBufferInfo.u.wave.useSclEnable)
    {
        VLOG_WARN(
            "%s %d.Secondary AXI abnormal useBitEnable:%d useIpEnable:%d useLfRowEnable:%d useSclEnable:%d \n",
            __FUNCTION__, 1121, pDecoderInfomation->IMIBufferInfo.u.wave.useBitEnable,
            pDecoderInfomation->IMIBufferInfo.u.wave.useIpEnable, pDecoderInfomation->IMIBufferInfo.u.wave.useLfRowEnable,
            pDecoderInfomation->IMIBufferInfo.u.wave.useSclEnable);
    }

    VpuWriteReg(instance->coreIdx, W5_USE_SEC_AXI,
                (pDecoderInfomation->IMIBufferInfo.u.wave.useLfRowEnable << 15)
                    | (pDecoderInfomation->IMIBufferInfo.u.wave.useIpEnable << 9)
                    | (pDecoderInfomation->IMIBufferInfo.u.wave.useSclEnable << 5)
                    | (pDecoderInfomation->IMIBufferInfo.u.wave.useBitEnable << 0));

    if (pDecoderInfomation->IMIBufferInfo.eImiMode == E_CODEC3_IMI_MODE_DYNAMIC)
    {
        SecAxiSizeReg u32SecAxiSizeReg;

        u32SecAxiSizeReg.field.u32BufSize = pDecoderInfomation->IMIBufferInfo.bufSize;
        u32SecAxiSizeReg.field.u32ImiMode = E_CODEC3_IMI_MODE_DYNAMIC;
        VpuWriteReg(instance->coreIdx, 0x17c, pDecoderInfomation->IMIBufferInfo.bufBase);
        VpuWriteReg(instance->coreIdx, 0x180, u32SecAxiSizeReg.reg);
    }
    else
    {
        SecAxiSizeReg u32SecAxiSizeReg;

        u32SecAxiSizeReg.reg = 0;
        VpuWriteReg(instance->coreIdx, 0x17c, 0);
        VpuWriteReg(instance->coreIdx, 0x180, u32SecAxiSizeReg.reg);
    }

    if (pDecoderInfomation->customDisableFlag == 0)
    {
        if (pDecoderInfomation->scalerEnable == TRUE)
        {
            uint32 minScaleWidth, minScaleHeight;

            minScaleWidth = VPU_ALIGN2(pDecoderInfomation->InitParam.picWidth >> 3);
            if (minScaleWidth == 0)
                minScaleWidth = 8;
            minScaleHeight = VPU_ALIGN2(pDecoderInfomation->InitParam.picHeight >> 3);
            if (minScaleHeight == 0)
                minScaleHeight = 8;

            if (option->scaleWidth < minScaleWidth || option->scaleHeight < minScaleHeight)
                RETURN_ERR(1155, RETCODE_UNKNOW_PARAM);
            if (option->scaleWidth > VPU_ALIGN8(pDecoderInfomation->InitParam.picWidth))
                RETURN_ERR(1158, RETCODE_UNKNOW_PARAM);
            if (option->scaleHeight > VPU_ALIGN8(pDecoderInfomation->InitParam.picHeight))
                RETURN_ERR(1161, RETCODE_UNKNOW_PARAM);
        }

        if (option->crop_y_end && option->crop_x_end)
        {
            if (option->crop_x_end > option->scaleWidth || option->crop_y_end > option->scaleHeight)
            {
                VLOG_ERR("invalid param crop %x %x %x %x,scl %x %x\n", option->crop_x_st, option->crop_x_end,
                         option->crop_y_st, option->crop_y_end, option->scaleWidth, option->scaleHeight);
                RETURN_ERR(1168, RETCODE_UNKNOW_PARAM);
            }
            VpuWriteReg(instance->coreIdx, 0x170, (option->crop_x_end << 16) | option->crop_x_st);
            VpuWriteReg(instance->coreIdx, 0x174, (option->crop_y_end << 16) | option->crop_y_st);
        }
        else
        {
            VpuWriteReg(instance->coreIdx, 0x170, 0);
            VpuWriteReg(instance->coreIdx, 0x174, 0);
        }
        VpuWriteReg(instance->coreIdx, 0x178, option->tile_mode);

        VpuWriteReg(instance->coreIdx, 0x154, (option->scaleWidth << 16) | option->scaleHeight);
        VpuWriteReg(instance->coreIdx, 0x158, option->addrLinearBufY);
        VpuWriteReg(instance->coreIdx, 0x15c, option->addrLinearBufCb);
        VpuWriteReg(instance->coreIdx, 0x160, option->addrLinearBufCr);
        VpuWriteReg(instance->coreIdx, 0x164, option->linearLumaStride);
        pDecoderInfomation->scaleWidth = option->scaleWidth;
        pDecoderInfomation->scaleHeight = option->scaleHeight;
    }
    else if (pDecoderInfomation->scalerEnable == TRUE)
    {
        VpuWriteReg(instance->coreIdx, 0x154,
                    (pDecoderInfomation->scaleWidth << 16) | pDecoderInfomation->scaleHeight);
    }

    VpuWriteReg(instance->coreIdx, W5_CMD_DEC_USER_MASK, pDecoderInfomation->userDataEnFlag);
    VpuWriteReg(instance->coreIdx, 0x124, 1);
    VpuWriteReg(instance->coreIdx, 0x168, option->addrVlcBuf);
    VpuWriteReg(instance->coreIdx, 0x16c, option->vlcBufSize);
    VpuWriteReg(instance->coreIdx, W5_CMD_DEC_TEMPORAL_ID_PLUS1, pDecoderInfomation->targetSubLayerId + 1);
    VpuWriteReg(instance->coreIdx, W5_CMD_SEQ_CHANGE_ENABLE_FLAG, pDecoderInfomation->seqChangeMask);
    VpuWriteReg(instance->coreIdx, W5_CMD_DEC_FORCE_FB_LATENCY_PLUS1, forceLatency + 1);
    VpuWriteReg(instance->coreIdx, W5_COMMAND_OPTION, modeOption);

    Wave5BitIssueCommand(instance, W5_DEC_PIC);
    if (codec3_wait_vpu_busy(instance->coreIdx, __VPU_BUSY_TIMEOUT, W5_VPU_BUSY_STATUS) == -1)
    {
        if (instance->logEnFlag)
            codec3_log(instance->coreIdx, W5_DEC_PIC, 2);
        return RETCODE_VPU_RESPONSE_TIMEOUT;
    }

    regVal = VpuReadReg(instance->coreIdx, W5_RET_QUEUE_STATUS);
    pDecoderInfomation->instanceQueueCount = (regVal >> 16) & 0xff;
    pDecoderInfomation->totalQueueCount = (regVal & 0xffff);

    if (VpuReadReg(instance->coreIdx, W5_RET_SUCCESS) == FALSE)
    {
        regVal = VpuReadReg(instance->coreIdx, W5_RET_FAIL_REASON);
        if (regVal == WAVE5_SYSERR_QUEUEING_FAIL)
            return RETCODE_QUEUEING_FAILURE;

        VLOG_ERR("%s. FAIL_REASON = 0x%x\n", __FUNCTION__, regVal);
        if (regVal == WAVE5_SYSERR_ACCESS_VIOLATION_HW)
            return RETCODE_MEMORY_ACCESS_VIOLATION;
        else if (regVal == WAVE5_SYSERR_WATCHDOG_TIMEOUT)
            return RETCODE_VPU_RESPONSE_TIMEOUT;
        else if (regVal == WAVE5_SYSERR_VLC_BUF_FULL)
            return RETCODE_VLC_BUF_FULL;
        else if (regVal == WAVE5_SYSERR_TEMP_SEC_BUF_OVERFLOW)
            return RETCODE_ERROR_FW_FATAL;
        else
            return RETCODE_FAILURE;
    }

    return RETCODE_SUCCESS;
}

RetType Wave5VpuDecGetResult(CodecInst *instance, DecOutputInfo *result)
{
    RetType ret = RETCODE_SUCCESS;
    uint32 regVal, index, nalUnitType;
    DecInfo *pDecoderInfomation;

    pDecoderInfomation = &instance->CodecInfo->decInfo;

    VpuWriteReg(instance->coreIdx, W5_CMD_DEC_ADDR_REPORT_BASE, pDecoderInfomation->userDataBufAddr);
    VpuWriteReg(instance->coreIdx, W5_CMD_DEC_REPORT_SIZE, pDecoderInfomation->userDataBufferSize);
    VpuWriteReg(instance->coreIdx, W5_CMD_DEC_REPORT_PARAM, 0);

    result->VLCOutBufBase = 0;

    ret = SendQuery(instance, GET_RESULT);
    if (ret != RETCODE_SUCCESS)
    {
        regVal = VpuReadReg(instance->coreIdx, W5_RET_FAIL_REASON);
        if (regVal != WAVE5_SYSERR_QUEUEING_FAIL)
        {
            VLOG_ERR("%s. FAIL_REASON = 0x%x\n", __FUNCTION__, regVal);
            if (regVal == WAVE5_SYSERR_RESULT_NOT_READY)
                return RETCODE_REPORT_NOT_READY;
            else if (regVal == WAVE5_SYSERR_ACCESS_VIOLATION_HW)
                return RETCODE_MEMORY_ACCESS_VIOLATION;
            else if (regVal == WAVE5_SYSERR_WATCHDOG_TIMEOUT)
                return RETCODE_VPU_RESPONSE_TIMEOUT;
            else if (regVal == WAVE5_SYSERR_VLC_BUF_FULL)
                return RETCODE_VLC_BUF_FULL;
            else if (regVal == WAVE5_SYSERR_TEMP_SEC_BUF_OVERFLOW)
                return RETCODE_ERROR_FW_FATAL;
        }
        return RETCODE_QUERY_FAILURE;
    }

    if (instance->logEnFlag)
        codec3_log(instance->coreIdx, W5_DEC_PIC, 0);

    regVal = VpuReadReg(instance->coreIdx, W5_RET_QUEUE_STATUS);
    pDecoderInfomation->instanceQueueCount = (regVal >> 16) & 0xff;
    pDecoderInfomation->totalQueueCount = (regVal & 0xffff);

    result->decodingSuccess = VpuReadReg(instance->coreIdx, W5_RET_DEC_DECODING_SUCCESS);
    if (!result->decodingSuccess)
    {
        result->errorReason = VpuReadReg(instance->coreIdx, W5_RET_DEC_ERR_INFO);
    }
    else
    {
        result->warnInfo = VpuReadReg(instance->coreIdx, W5_RET_DEC_WARN_INFO);
    }

    result->decOutputExtData.userDataNum = 0;
    result->decOutputExtData.userDataSize = 0;
    result->decOutputExtData.userDataBufFull = 0;
    result->decOutputExtData.userDataHeader = VpuReadReg(instance->coreIdx, W5_RET_DEC_USERDATA_IDC);
    if (result->decOutputExtData.userDataHeader != 0)
    {
        regVal = result->decOutputExtData.userDataHeader;
        for (index = 0; index < 32; index++)
        {
            if (index == 1)
            {
                if (regVal & (1 << index))
                    result->decOutputExtData.userDataBufFull = 1;
            }
            else
            {
                if (regVal & (1 << index))
                    result->decOutputExtData.userDataNum++;
            }
        }
        result->decOutputExtData.userDataSize = pDecoderInfomation->userDataBufferSize;
    }

    result->decHostCmdTick = VpuReadReg(instance->coreIdx, W5_RET_DEC_HOST_CMD_TICK);
    result->decSeekStartTick = VpuReadReg(instance->coreIdx, W5_RET_DEC_SEEK_START_TICK);
    result->decSeekEndTick = VpuReadReg(instance->coreIdx, W5_RET_DEC_SEEK_END_TICK);
    result->decParseStartTick = VpuReadReg(instance->coreIdx, W5_RET_DEC_PARSING_START_TICK);
    result->decParseEndTick = VpuReadReg(instance->coreIdx, W5_RET_DEC_PARSING_END_TICK);
    result->decDecodeStartTick = VpuReadReg(instance->coreIdx, W5_RET_DEC_DECODING_START_TICK);
    result->decDecodeEndTick = VpuReadReg(instance->coreIdx, W5_RET_DEC_DECODING_ENC_TICK);

    regVal = VpuReadReg(instance->coreIdx, W5_RET_DEC_PIC_TYPE);

    if (instance->codecMode == W_VP9_DEC)
    {
        if (regVal & 0x01)
            result->picType = PIC_TYPE_I;
        else if (regVal & 0x02)
            result->picType = PIC_TYPE_P;
        else if (regVal & 0x04)
            result->picType = PIC_TYPE_REPEAT;
        else
            result->picType = PIC_TYPE_MAX;
    }
    else if (instance->codecMode == W_HEVC_DEC || instance->codecMode == W_AVC_DEC)
    {
        if (regVal & 0x04)
            result->picType = PIC_TYPE_B;
        else if (regVal & 0x02)
            result->picType = PIC_TYPE_P;
        else if (regVal & 0x01)
            result->picType = PIC_TYPE_I;
        else
            result->picType = PIC_TYPE_MAX;
    }
    else if (instance->codecMode == W_SVAC_DEC)
    {
        if (regVal & 0x01)
            result->picType = PIC_TYPE_I;
        else if (regVal & 0x02)
            result->picType = PIC_TYPE_P;
        else
            result->picType = PIC_TYPE_MAX;
    }
    else
    {
        switch (regVal & 0x07)
        {
            case 0:
                result->picType = PIC_TYPE_I;
                break;
            case 1:
                result->picType = PIC_TYPE_P;
                break;
            case 2:
                result->picType = PIC_TYPE_B;
                break;
            case 3:
                result->picType = PIC_TYPE_AVS2_F;
                break;
            case 4:
                result->picType = PIC_TYPE_AVS2_S;
                break;
            case 5:
                result->picType = PIC_TYPE_AVS2_G;
                break;
            case 6:
                result->picType = PIC_TYPE_AVS2_GB;
                break;
            default:
                result->picType = PIC_TYPE_MAX;
                break;
        }
    }
    result->outputFlag = (regVal >> 31) & 0x1;
    nalUnitType = (regVal & 0x3f0) >> 4;
    if ((nalUnitType == 19 || nalUnitType == 20) && result->picType == PIC_TYPE_I)
    {
        result->picType = PIC_TYPE_IDR;
    }
    result->nalType = nalUnitType;
    result->ctuSize = 16 << ((regVal >> 10) & 0x3);

    index = VpuReadReg(instance->coreIdx, W5_RET_DEC_DISPLAY_INDEX);
    result->indexFrameDisplay = index;
    result->indexFrameDisplayForTiled = index;
    index = VpuReadReg(instance->coreIdx, W5_RET_DEC_DECODED_INDEX);
    result->indexFrameDecoded = index;
    result->indexFrameDecodedForTiled = index;

    if (instance->codecMode == W_HEVC_DEC)
    {
        result->h265Info.decodedPOC = -1;
        result->h265Info.displayPOC = -1;
        if (result->indexFrameDecoded >= 0 || result->indexFrameDecoded == DECODED_IDX_FLAG_SKIP)
            result->h265Info.decodedPOC = VpuReadReg(instance->coreIdx, W5_RET_DEC_PIC_POC);
        result->h265Info.temporalId = VpuReadReg(instance->coreIdx, W5_RET_DEC_SUB_LAYER_INFO) & 0xff;
    }
    else if (instance->codecMode == W_SVAC_DEC)
    {
        regVal = VpuReadReg(instance->coreIdx, W5_RET_DEC_SUB_LAYER_INFO);
        result->svacInfo.temporalId = regVal & 0xff;
        result->svacInfo.maxTemporalId = (regVal >> 8) & 0xff;
        result->svacInfo.spatialSvcFlag = (regVal >> 16) & 0x1;
        result->svacInfo.spatialSvcMode = (regVal >> 17) & 0x1;
        result->svacInfo.spatialSvcLayer = (regVal >> 18) & 0x1;
    }
    else if (instance->codecMode == W_AVS2_DEC)
    {
        result->avs2Info.decodedPOI = -1;
        result->avs2Info.displayPOI = -1;
        if (result->indexFrameDecoded >= 0)
            result->avs2Info.decodedPOI = VpuReadReg(instance->coreIdx, W5_RET_DEC_PIC_POC);
        result->avs2Info.temporalId = VpuReadReg(instance->coreIdx, W5_RET_DEC_SUB_LAYER_INFO) & 0xff;
    }
    else if (instance->codecMode == W_AVC_DEC)
    {
        result->decodedPOC = -1;
        result->displayPOC = -1;
        if (result->indexFrameDecoded >= 0 || result->indexFrameDecoded == DECODED_IDX_FLAG_SKIP)
            result->decodedPOC = VpuReadReg(instance->coreIdx, W5_RET_DEC_PIC_POC);
        result->temporalId = VpuReadReg(instance->coreIdx, W5_RET_DEC_SUB_LAYER_INFO) & 0xff;
    }

    result->sequenceChanged = VpuReadReg(instance->coreIdx, W5_RET_DEC_NOTIFICATION);
    if (result->sequenceChanged == 0)
    {
        regVal = VpuReadReg(instance->coreIdx, W5_RET_DEC_PIC_SIZE);
        result->decPicWidth = regVal >> 16;
        result->decPicHeight = regVal & 0xffff;
    }
    else
    {
        if (result->indexFrameDecoded < 0)
        {
            result->decPicWidth = 0;
            result->decPicHeight = 0;
        }
        else
        {
            result->decPicWidth = pDecoderInfomation->InitParam.picWidth;
            result->decPicHeight = pDecoderInfomation->InitParam.picHeight;
        }

        if (instance->codecMode == W_VP9_DEC && (result->sequenceChanged & SEQ_CHANGE_INTER_RES_CHANGE))
        {
            regVal = VpuReadReg(instance->coreIdx, W5_RET_DEC_PIC_SIZE);
            result->decPicWidth = regVal >> 16;
            result->decPicHeight = regVal & 0xffff;
            result->indexInterFrameDecoded = VpuReadReg(instance->coreIdx, W5_RET_DEC_REALLOC_INDEX);
        }

        memcpy((void *)&pDecoderInfomation->newInitParam, (void *)&pDecoderInfomation->InitParam,
               sizeof(DecInitParam));
        GetDecSequenceResult(instance, &pDecoderInfomation->newInitParam);
    }

    result->numOfErrMBs = VpuReadReg(instance->coreIdx, W5_RET_DEC_ERR_CTB_NUM) >> 16;
    result->numOfTotMBs = VpuReadReg(instance->coreIdx, W5_RET_DEC_ERR_CTB_NUM) & 0xffff;
    result->bytePosFrameStart = VpuReadReg(instance->coreIdx, W5_RET_DEC_AU_START_POS);
    result->bytePosFrameEnd = VpuReadReg(instance->coreIdx, W5_RET_DEC_AU_END_POS);

    regVal = VpuReadReg(instance->coreIdx, W5_RET_DEC_RECOVERY_POINT);
    result->h265RpSei.recoveryPocCnt = regVal & 0xFFFF;
    result->h265RpSei.exactMatchFlag = (regVal >> 16) & 0x01;
    result->h265RpSei.brokenLinkFlag = (regVal >> 17) & 0x01;
    result->h265RpSei.exist = (regVal >> 18) & 0x01;
    if (result->h265RpSei.exist == 0)
    {
        result->h265RpSei.recoveryPocCnt = 0;
        result->h265RpSei.exactMatchFlag = 0;
        result->h265RpSei.brokenLinkFlag = 0;
    }

    if (result->sequenceChanged && instance->codecMode != W_VP9_DEC)
    {
        pDecoderInfomation->scaleWidth = pDecoderInfomation->newInitParam.picWidth;
        pDecoderInfomation->scaleHeight = pDecoderInfomation->newInitParam.picHeight;
    }

    result->VLCOutBufBase = VpuReadReg(instance->coreIdx, 0x1ac);
    result->refFlags = VpuReadReg(instance->coreIdx, 0x19c);

    if (pDecoderInfomation->customDisableFlag == 0
        && (pDecoderInfomation->openInfo.wtlEnFlag == TRUE || pDecoderInfomation->scalerEnable == TRUE))
    {
        result->dispFrame.bufY = VpuReadReg(instance->coreIdx, 0x188);
        result->dispFrame.bufCb = VpuReadReg(instance->coreIdx, 0x18c);
        result->dispFrame.bufCr = VpuReadReg(instance->coreIdx, 0x190);
    }

    if (pDecoderInfomation->openInfo.inPlaceBufferMode)
    {
        result->inplaceBufY = VpuReadReg(instance->coreIdx, 0x194);
        result->inplaceBufC = VpuReadReg(instance->coreIdx, 0x198);
    }

    result->decHostCmdTick = VpuReadReg(instance->coreIdx, W5_RET_DEC_HOST_CMD_TICK);
    result->decSeekStartTick = VpuReadReg(instance->coreIdx, W5_RET_DEC_SEEK_START_TICK);
    result->decSeekEndTick = VpuReadReg(instance->coreIdx, W5_RET_DEC_SEEK_END_TICK);
    result->decParseStartTick = VpuReadReg(instance->coreIdx, W5_RET_DEC_PARSING_START_TICK);
    result->decParseEndTick = VpuReadReg(instance->coreIdx, W5_RET_DEC_PARSING_END_TICK);
    result->decDecodeStartTick = VpuReadReg(instance->coreIdx, W5_RET_DEC_DECODING_START_TICK);
    result->decDecodeEndTick = VpuReadReg(instance->coreIdx, W5_RET_DEC_DECODING_ENC_TICK);

    if (pDecoderInfomation->firstCycleCheck == FALSE)
    {
        result->frameCycle = (result->decDecodeEndTick - result->decHostCmdTick) * pDecoderInfomation->cyclePerTick;
        pDecoderInfomation->PrevDecodeEndTick = result->decDecodeEndTick;
        pDecoderInfomation->firstCycleCheck = TRUE;
    }
    else
    {
        if (result->indexFrameDecodedForTiled != -1)
        {
            result->frameCycle =
                (result->decDecodeEndTick - pDecoderInfomation->PrevDecodeEndTick) * pDecoderInfomation->cyclePerTick;
            pDecoderInfomation->PrevDecodeEndTick = result->decDecodeEndTick;
            if (pDecoderInfomation->PrevDecodeEndTick < result->decHostCmdTick)
                result->frameCycle = (result->decDecodeEndTick - result->decHostCmdTick);
        }
    }
    result->seekCycle = (result->decSeekEndTick - result->decSeekStartTick) * pDecoderInfomation->cyclePerTick;
    result->parseCycle = (result->decParseEndTick - result->decParseStartTick) * pDecoderInfomation->cyclePerTick;
    result->DecodedCycle =
        (result->decDecodeEndTick - result->decDecodeStartTick) * pDecoderInfomation->cyclePerTick;

    if (0 == pDecoderInfomation->instanceQueueCount && 0 == pDecoderInfomation->totalQueueCount)
    {
        pDecoderInfomation->firstCycleCheck = FALSE;
    }

    return RETCODE_SUCCESS;
}

RetType Wave5VpuDecFlush(CodecInst *instance, FramebufferIndex *framebufferIndexes, uint32 size)
{
    RetType ret = RETCODE_SUCCESS;

    Wave5BitIssueCommand(instance, W5_FLUSH_INSTANCE);
    if (codec3_wait_vpu_busy(instance->coreIdx, __VPU_BUSY_TIMEOUT, W5_VPU_BUSY_STATUS) == -1)
        return RETCODE_VPU_RESPONSE_TIMEOUT;

    if (VpuReadReg(instance->coreIdx, W5_RET_SUCCESS) == FALSE)
    {
        uint32 regVal;

        regVal = VpuReadReg(instance->coreIdx, W5_RET_FAIL_REASON);
        if (regVal != WAVE5_SYSERR_QUEUEING_FAIL)
        {
            VLOG_ERR("%s. FAIL_REASON = 0x%x\n", __FUNCTION__, regVal);
            if (regVal == WAVE5_SYSERR_VPU_STILL_RUNNING)
                return RETCODE_VPU_STILL_RUNNING;
            else if (regVal == WAVE5_SYSERR_ACCESS_VIOLATION_HW)
                return RETCODE_MEMORY_ACCESS_VIOLATION;
            else if (regVal == WAVE5_SYSERR_WATCHDOG_TIMEOUT)
                return RETCODE_VPU_RESPONSE_TIMEOUT;
            else if (regVal == WAVE5_SYSERR_VLC_BUF_FULL)
                return RETCODE_VLC_BUF_FULL;
            else if (regVal == WAVE5_SYSERR_TEMP_SEC_BUF_OVERFLOW)
                return RETCODE_ERROR_FW_FATAL;
        }
        return RETCODE_QUERY_FAILURE;
    }
    else
    {
        DecInfo *pDecoderInfomation = &instance->CodecInfo->decInfo;

        pDecoderInfomation->instanceQueueCount = 0;
        pDecoderInfomation->totalQueueCount = 0;
    }

    return ret;
}

RetType Wave5VpuDecGetVlcInfo(CodecInst *instance, VLCBufInfo *vlcInfo)
{
    RetType ret = RETCODE_SUCCESS;

    ret = SendQuery(instance, GET_VLC_INFO);
    if (ret != RETCODE_SUCCESS)
        return RETCODE_QUERY_FAILURE;

    vlcInfo->vlcBufBase = VpuReadReg(instance->coreIdx, RET_QUERY_DEC_VLC_BUF_BASE);
    vlcInfo->requiedVlcBufSize = VPU_ALIGN4096(VpuReadReg(instance->coreIdx, RET_QUERY_DEC_VLC_BUF_SIZE));

    return RETCODE_SUCCESS;
}

RetType Wave5VpuDecUpdateVlcInfo(CodecInst *instance, VLCBufInfo *vlcInfo)
{
    VpuWriteReg(instance->coreIdx, RET_QUERY_DEC_VLC_BUF_BASE, vlcInfo->vlcBufBase);
    VpuWriteReg(instance->coreIdx, RET_QUERY_DEC_VLC_BUF_SIZE, vlcInfo->requiedVlcBufSize);

    Wave5BitIssueCommand(instance, W5_UPDATE_VLC_BUF);
    if (codec3_wait_vpu_busy(instance->coreIdx, __VPU_BUSY_TIMEOUT, W5_VPU_BUSY_STATUS) == -1)
        return RETCODE_VPU_RESPONSE_TIMEOUT;

    if (VpuReadReg(instance->coreIdx, W5_RET_SUCCESS) == FALSE)
        return RETCODE_FAILURE;

    return RETCODE_SUCCESS;
}

RetType Wave5VpuReInit(uint32 coreIdx, void *firmware, uint32 size)
{
    vpuBuffer_t vb;
    PhyAddr codeBase;
    PhyAddr oldCodeBase;
    uint32 codeSize;
    uint32 regVal, remapSize;
    codec3_info_t *pcodec3_device = codec3_get_device_info(0);

    codeSize = pcodec3_device->vpu_code_memory.size;
    if (codeSize < size * 2)
    {
        return RETCODE_INSUFFICIENT_RESOURCE;
    }
    codeBase = pcodec3_device->vpu_code_memory.phys_addr;

    oldCodeBase = VpuReadReg(coreIdx, W5_VPU_REMAP_PADDR);

    if (oldCodeBase != codeBase)
    {
        codec3_write_memory(coreIdx, pcodec3_device->vpu_code_memory, (unsigned char *)firmware, size * 2,
                            CODEC3_128BIT_LITTLE_ENDIAN);

        regVal = 0;
        VpuWriteReg(coreIdx, W5_PO_CONF, regVal);

        if (g_VpuCoreAttributes[coreIdx].supportBackbone == TRUE)
        {
            if (g_VpuCoreAttributes[coreIdx].supportDualCore == TRUE)
            {
                codec3_fio_write_register(coreIdx, W5_BACKBONE_BUS_CTRL_VCORE0, 0x4);
                if (codec3_wait_bus_busy(coreIdx, __VPU_BUSY_TIMEOUT, W5_BACKBONE_BUS_STATUS_VCORE0) == -1)
                {
                    codec3_fio_write_register(coreIdx, W5_BACKBONE_BUS_CTRL_VCORE0, 0x00);
                    return RETCODE_VPU_RESPONSE_TIMEOUT;
                }

                codec3_fio_write_register(coreIdx, W5_BACKBONE_BUS_CTRL_VCORE1, 0x4);
                if (codec3_wait_bus_busy(coreIdx, __VPU_BUSY_TIMEOUT, W5_BACKBONE_BUS_STATUS_VCORE1) == -1)
                {
                    codec3_fio_write_register(coreIdx, W5_BACKBONE_BUS_CTRL_VCORE1, 0x00);
                    return RETCODE_VPU_RESPONSE_TIMEOUT;
                }
            }
            else
            {
                codec3_fio_write_register(coreIdx, W5_COMBINED_BACKBONE_BUS_CTRL, 0x4);
                if (codec3_wait_bus_busy(coreIdx, __VPU_BUSY_TIMEOUT, W5_COMBINED_BACKBONE_BUS_STATUS) == -1)
                {
                    codec3_fio_write_register(coreIdx, W5_COMBINED_BACKBONE_BUS_CTRL, 0x00);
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
                return RETCODE_VPU_RESPONSE_TIMEOUT;
            }
        }

        if (codec3_wait_vcpu_bus_busy(coreIdx, __VPU_BUSY_TIMEOUT, W5_VPU_VCPU_STATUS) == -1)
        {
            return RETCODE_VPU_RESPONSE_TIMEOUT;
        }

        regVal = 0x7ffffff;
        VpuWriteReg(coreIdx, W5_VPU_RESET_REQ, regVal);
        if (codec3_wait_vpu_busy(coreIdx, __VPU_BUSY_TIMEOUT, W5_VPU_RESET_STATUS) == -1)
        {
            VpuWriteReg(coreIdx, W5_VPU_RESET_REQ, 0);
            return RETCODE_VPU_RESPONSE_TIMEOUT;
        }
        VpuWriteReg(coreIdx, W5_VPU_RESET_REQ, 0);

        if (g_VpuCoreAttributes[coreIdx].supportBackbone == TRUE)
        {
            if (g_VpuCoreAttributes[coreIdx].supportDualCore == TRUE)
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

        remapSize = (codeSize >> 12) & 0x1ff;
        regVal = 0x80000000 | (0 << 12) | (0 << 16) | (1 << 11) | remapSize;
        VpuWriteReg(coreIdx, W5_VPU_REMAP_CTRL, regVal);
        VpuWriteReg(coreIdx, W5_VPU_REMAP_VADDR, 0x00000000);
        VpuWriteReg(coreIdx, W5_VPU_REMAP_PADDR, codeBase);
        VpuWriteReg(coreIdx, W5_ADDR_CODE_BASE, codeBase);
        VpuWriteReg(coreIdx, W5_CODE_SIZE, codeSize);
        VpuWriteReg(coreIdx, W5_CODE_PARAM, 0);
        VpuWriteReg(coreIdx, W5_ADDR_TEMP_BASE, pcodec3_device->vpu_temp_memory.phys_addr);
        VpuWriteReg(coreIdx, W5_TEMP_SIZE, pcodec3_device->vpu_temp_memory.size);
        VpuWriteReg(coreIdx, W5_TIMEOUT_CNT, 0);

        VpuWriteReg(coreIdx, W5_HW_OPTION, 0);

        regVal = 0x8140;
        VpuWriteReg(coreIdx, W5_VPU_VINT_ENABLE, regVal);

        regVal = 0;
        codec3_fio_write_register(coreIdx, W5_BACKBONE_PROG_AXI_ID, regVal);

        if (codec3_get_sram_memory(coreIdx, &vb) < 0)
            return RETCODE_INSUFFICIENT_RESOURCE;

        VpuWriteReg(coreIdx, W5_ADDR_SEC_AXI, vb.phys_addr);
        VpuWriteReg(coreIdx, W5_SEC_AXI_SIZE, vb.size);
        VpuWriteReg(coreIdx, W5_VPU_BUSY_STATUS, 1);
        VpuWriteReg(coreIdx, W5_COMMAND, W5_INIT_VPU);
        VpuWriteReg(coreIdx, W5_VPU_HOST_INT_REQ, 1);
        VpuWriteReg(coreIdx, W5_VPU_REMAP_CORE_START, 1);

        if (codec3_wait_vpu_busy(coreIdx, __VPU_BUSY_TIMEOUT, W5_VPU_BUSY_STATUS) == -1)
        {
            return RETCODE_VPU_RESPONSE_TIMEOUT;
        }

        regVal = VpuReadReg(coreIdx, W5_RET_SUCCESS);
        if (regVal == 0)
        {
            return RETCODE_FAILURE;
        }
    }
    SetupWave5Properties(coreIdx);

    return RETCODE_SUCCESS;
}

RetType Wave5VpuSleepWake(uint32 coreIdx, int iSleepWake, const ushort *code, uint32 size, uint32 reset)
{
    uint32 regVal;
    vpuBuffer_t vb;
    PhyAddr codeBase;
    uint32 codeSize;
    uint32 remapSize;
    codec3_info_t *pcodec3_device = codec3_get_device_info(0);

    if (iSleepWake == 1)
    {
        if (codec3_wait_vpu_busy(coreIdx, __VPU_BUSY_TIMEOUT, W5_VPU_BUSY_STATUS) == -1)
        {
            return RETCODE_VPU_RESPONSE_TIMEOUT;
        }

        VpuWriteReg(coreIdx, W5_VPU_BUSY_STATUS, 1);
        VpuWriteReg(coreIdx, W5_COMMAND, W5_SLEEP_VPU);
        VpuWriteReg(coreIdx, W5_VPU_HOST_INT_REQ, 1);

        if (codec3_wait_vpu_busy(coreIdx, __VPU_BUSY_TIMEOUT, W5_VPU_BUSY_STATUS) == -1)
        {
            return RETCODE_VPU_RESPONSE_TIMEOUT;
        }

        regVal = VpuReadReg(coreIdx, W5_RET_SUCCESS);
        if (regVal == 0)
        {
            VLOG_DEBUG("SLEEP_VPU failed [0x%x]", VpuReadReg(coreIdx, W5_RET_FAIL_REASON));
            return RETCODE_FAILURE;
        }
    }
    else
    {
        uint32 hwOption = 0;
        uint32 vlc_size;
        uint32 cinfo_size;

        codeSize = pcodec3_device->vpu_code_memory.size;
        if (codeSize < size * 2)
        {
            return RETCODE_INSUFFICIENT_RESOURCE;
        }
        codeBase = pcodec3_device->vpu_code_memory.phys_addr;

        vlc_size =
            codec3_get_vlc_size(pcodec3_device->VencMaxSupportRes.Width, pcodec3_device->VencMaxSupportRes.Height);
        cinfo_size =
            codec3_get_cinfo_size(pcodec3_device->VencMaxSupportRes.Width, pcodec3_device->VencMaxSupportRes.Height);

        regVal = 0;
        VpuWriteReg(coreIdx, W5_PO_CONF, regVal);

        regVal = 0xfffffff;
        VpuWriteReg(coreIdx, W5_VPU_RESET_REQ, regVal);
        if (codec3_wait_vpu_busy(coreIdx, __VPU_BUSY_TIMEOUT, W5_VPU_RESET_STATUS) == -1)
        {
            VpuWriteReg(coreIdx, W5_VPU_RESET_REQ, 0);
            return RETCODE_VPU_RESPONSE_TIMEOUT;
        }
        VpuWriteReg(coreIdx, W5_VPU_RESET_REQ, 0);

        VpuWriteReg(coreIdx, 0x134, vlc_size);
        VpuWriteReg(coreIdx, 0x138, cinfo_size);
        VpuWriteReg(coreIdx, 0x158, pcodec3_device->vpu_vlc_cinfo_memory.phys_addr);
        VpuWriteReg(coreIdx, 0x15c, pcodec3_device->vpu_vlc_cinfo_memory.size);
        VpuWriteReg(coreIdx, 0x13c,
                    (pcodec3_device->VencHwRingBlockOpt.skip_vlc_en << 4)
                        | (pcodec3_device->VencHwRingBlockOpt.cinfo_ring_en << 3)
                        | (pcodec3_device->VencHwRingBlockOpt.cinfo_block_en << 2)
                        | (pcodec3_device->VencHwRingBlockOpt.vlc_ring_en << 1)
                        | (pcodec3_device->VencHwRingBlockOpt.vlc_block_en << 0));
        VpuWriteReg(coreIdx, 0x148, pcodec3_device->ramlog_vdb.phys_addr);
        VpuWriteReg(coreIdx, 0x14c, pcodec3_device->ramlog_vdb.size);

        remapSize = (codeSize >> 12) & 0x1ff;
        regVal = 0x80000000 | (0 << 12) | (0 << 16) | (1 << 11) | remapSize;
        VpuWriteReg(coreIdx, W5_VPU_REMAP_CTRL, regVal);
        VpuWriteReg(coreIdx, W5_VPU_REMAP_VADDR, 0x00000000);
        VpuWriteReg(coreIdx, W5_VPU_REMAP_PADDR, codeBase);
        VpuWriteReg(coreIdx, W5_ADDR_CODE_BASE, codeBase);
        VpuWriteReg(coreIdx, W5_CODE_SIZE, codeSize);
        VpuWriteReg(coreIdx, W5_CODE_PARAM, 0);
        VpuWriteReg(coreIdx, W5_ADDR_TEMP_BASE, pcodec3_device->vpu_temp_memory.phys_addr);
        VpuWriteReg(coreIdx, W5_TEMP_SIZE, pcodec3_device->vpu_temp_memory.size);
        VpuWriteReg(coreIdx, W5_TIMEOUT_CNT, 0);

        if (g_hw_uart_enable)
        {
            int divisor;
            int baudrate = 115200;
            int codec3_current_bclk;

            codec3_current_bclk = g_venc_clock_2ndpu / 1000000;
            divisor = ((codec3_current_bclk * 125000 + baudrate) * 8) / (baudrate * 16);
            hwOption = divisor << 16;
        }
        VpuWriteReg(coreIdx, W5_HW_OPTION, hwOption);

        regVal = 0xbd40;
        VpuWriteReg(coreIdx, W5_VPU_VINT_ENABLE, regVal);

        regVal = 0;
        codec3_fio_write_register(coreIdx, W5_BACKBONE_PROG_AXI_ID, regVal);

        if (codec3_get_sram_memory(coreIdx, &vb) < 0)
            return RETCODE_INSUFFICIENT_RESOURCE;

        VpuWriteReg(coreIdx, W5_ADDR_SEC_AXI, vb.phys_addr);
        VpuWriteReg(coreIdx, W5_SEC_AXI_SIZE, vb.size);
        VpuWriteReg(coreIdx, W5_VPU_BUSY_STATUS, 1);
        VpuWriteReg(coreIdx, W5_COMMAND, W5_WAKEUP_VPU);
        VpuWriteReg(coreIdx, W5_VPU_REMAP_CORE_START, 1);

        if (codec3_wait_vpu_busy(coreIdx, __VPU_BUSY_TIMEOUT, W5_VPU_BUSY_STATUS) == -1)
        {
            return RETCODE_VPU_RESPONSE_TIMEOUT;
        }

        regVal = VpuReadReg(coreIdx, W5_RET_SUCCESS);
        if (regVal == 0)
        {
            return RETCODE_FAILURE;
        }

        VpuWriteReg(coreIdx, W5_VPU_VINT_REASON_CLR, 0xffff);
        VpuWriteReg(coreIdx, W5_VPU_VINT_REASON_USR, 0);
        VpuWriteReg(coreIdx, W5_VPU_VINT_CLEAR, 0x1);
    }

    return RETCODE_SUCCESS;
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

    if (resetMode == SW_RESET_SAFETY || resetMode == SW_RESET_FORCE)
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
    RetType ret = RETCODE_SUCCESS;

    Wave5BitIssueCommand(instance, W5_DESTROY_INSTANCE);
    if (codec3_wait_vpu_busy(instance->coreIdx, __VPU_BUSY_TIMEOUT, W5_VPU_BUSY_STATUS) == -1)
        return RETCODE_VPU_RESPONSE_TIMEOUT;

    if (VpuReadReg(instance->coreIdx, W5_RET_SUCCESS) == FALSE)
    {
        uint32 regVal;

        regVal = VpuReadReg(instance->coreIdx, W5_RET_FAIL_REASON);
        if (regVal != WAVE5_SYSERR_QUEUEING_FAIL)
        {
            if (regVal == WAVE5_SYSERR_VPU_STILL_RUNNING)
                return RETCODE_VPU_STILL_RUNNING;

            VLOG_ERR("%s. FAIL_REASON = 0x%x\n", __FUNCTION__, regVal);
            if (regVal == WAVE5_SYSERR_ACCESS_VIOLATION_HW)
                return RETCODE_MEMORY_ACCESS_VIOLATION;
            else if (regVal == WAVE5_SYSERR_WATCHDOG_TIMEOUT)
                return RETCODE_VPU_RESPONSE_TIMEOUT;
            else if (regVal == WAVE5_SYSERR_VLC_BUF_FULL)
                return RETCODE_VLC_BUF_FULL;
            else if (regVal == WAVE5_SYSERR_TEMP_SEC_BUF_OVERFLOW)
                return RETCODE_ERROR_FW_FATAL;
        }
        ret = RETCODE_FAILURE;
    }

    return ret;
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
    RetType ret = RETCODE_SUCCESS;
    DecInfo *pDecoderInfomation;

    pDecoderInfomation = &instance->CodecInfo->decInfo;

    VpuWriteReg(instance->coreIdx, W5_CMD_DEC_CLR_DISP_IDC, (1 << index));
    VpuWriteReg(instance->coreIdx, W5_CMD_DEC_SET_DISP_IDC, 0);
    ret = SendQuery(instance, UPDATE_DISP_FLAG);

    if (ret != RETCODE_SUCCESS)
    {
        VLOG_ERR("Wave5DecClrDispFlag QUERY FAILURE\n");
        return RETCODE_QUERY_FAILURE;
    }

    pDecoderInfomation->frmDisplay = VpuReadReg(instance->coreIdx, pDecoderInfomation->frmDisplayRegAddr);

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

RetType Wave5VpuDecSetRdPtr(CodecInst *instance, PhyAddr rdPtr)
{
    RetType ret = RETCODE_SUCCESS;

    VpuWriteReg(instance->coreIdx, W5_RET_QUERY_DEC_SET_BS_RD_PTR, rdPtr);

    ret = SendQuery(instance, GET_BS_SET_RD_PTR);

    if (ret != RETCODE_SUCCESS)
        return RETCODE_QUERY_FAILURE;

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
    EncInfo *pEncInfo;
    int32 coreIdx;
    uint32 regVal = 0, bsEndian;
    EncOpenInfo *pOpenParam;

    pEncInfo = &instance->CodecInfo->encInfo;
    pOpenParam = pEncInfo->openInfo;
    coreIdx = instance->coreIdx;

    bsEndian = codec3_convert_endian(coreIdx, pOpenParam->streamEndian);
    bsEndian = (~bsEndian & 0x0f);

    VpuWriteReg(coreIdx, W5_CMD_ENC_BS_START_ADDR, pEncInfo->streamReadAddr);
    VpuWriteReg(coreIdx, W5_CMD_ENC_BS_SIZE, pEncInfo->streamBufSize);
    regVal = (pEncInfo->lineBufIntEnFlag << 6) | bsEndian;
    VpuWriteReg(coreIdx, W5_BS_OPTION, regVal);

    Wave5BitIssueCommand(instance, W5_UPDATE_BS);
    if (codec3_wait_vpu_busy(instance->coreIdx, __VPU_BUSY_TIMEOUT, W5_VPU_BUSY_STATUS) == -1)
    {
        return RETCODE_VPU_RESPONSE_TIMEOUT;
    }

    if (VpuReadReg(instance->coreIdx, W5_RET_SUCCESS) == FALSE)
    {
        return RETCODE_FAILURE;
    }

    return RETCODE_SUCCESS;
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
    RetType ret = RETCODE_SUCCESS;
    EncInfo *pEncInfo;
    VpuAttr *pAttr = &g_VpuCoreAttributes[instance->coreIdx];
    vpuBuffer_t vb;
    uint32 regVal = 0, bsEndian;

    pEncInfo = &instance->CodecInfo->encInfo;

    pEncInfo->streamReadAddrReg = W5_RET_ENC_RD_PTR;
    pEncInfo->streamWriteAddrReg = W5_RET_ENC_WR_PTR;
    pEncInfo->curPC = W5_VCPU_CUR_PC;
    pEncInfo->inBusyFlagAddr = W5_VPU_BUSY_STATUS;

    if ((pAttr->supportEncoders & (1 << param->bitstreamFormat)) == 0)
        return RETCODE_NOT_SUPPORTED_FEATURE;

    if (param->bitstreamFormat == STD_HEVC)
        instance->codecMode = W_HEVC_ENC;
    else if (param->bitstreamFormat == STD_SVAC)
        instance->codecMode = W_SVAC_ENC;
    else if (param->bitstreamFormat == STD_AVC)
        instance->codecMode = W_AVC_ENC;

    pEncInfo->vbTemp.size = 0;
    pEncInfo->vbTemp.phys_addr = 0;
    pEncInfo->vbTemp.virt_addr = 0;

    VpuWriteReg(instance->coreIdx, W5_ADDR_WORK_BASE, pEncInfo->vbWork.phys_addr);
    VpuWriteReg(instance->coreIdx, W5_WORK_SIZE, pEncInfo->vbWork.size);
    VpuWriteReg(instance->coreIdx, 0x130, 0);

    bsEndian = codec3_convert_endian(instance->coreIdx, param->streamEndian);
    bsEndian = (~bsEndian & 0x0f);
    regVal = (param->lineBufIntEnFlag << 6) | bsEndian;
    VpuWriteReg(instance->coreIdx, W5_CMD_BS_PARAM, regVal);
    VpuWriteReg(instance->coreIdx, W5_CMD_NUM_CQ_DEPTH_M1, 2);
    VpuWriteReg(instance->coreIdx, 0x148, param->subFrameSyncMode);
    VpuWriteReg(instance->coreIdx, 0x128, (param->srcReleaseIntEnable << 2) | param->subFrameSyncEnable);

    if (codec3_get_sram_memory(instance->coreIdx, &vb) < 0)
        return RETCODE_INSUFFICIENT_RESOURCE;

    VpuWriteReg(instance->coreIdx, 0x140, vb.phys_addr);
    VpuWriteReg(instance->coreIdx, 0x144, vb.size);

    VpuWriteReg(instance->coreIdx, W5_VPU_BUSY_STATUS, 1);
    VpuWriteReg(instance->coreIdx, W5_RET_SUCCESS, 0);
    VpuWriteReg(instance->coreIdx, W5_CMD_ENC_VCORE_INFO, 1);

    Wave5BitIssueCommand(instance, W5_CREATE_INSTANCE);
    if (codec3_wait_vpu_busy(instance->coreIdx, __VPU_BUSY_TIMEOUT, W5_VPU_BUSY_STATUS) == -1)
    {
        if (instance->logEnFlag)
            codec3_log(instance->coreIdx, W5_CREATE_INSTANCE, 2);
        return RETCODE_VPU_RESPONSE_TIMEOUT;
    }

    if (VpuReadReg(instance->coreIdx, W5_RET_SUCCESS) == FALSE)
    {
        regVal = VpuReadReg(instance->coreIdx, W5_RET_FAIL_REASON);
        if (regVal != WAVE5_SYSERR_QUEUEING_FAIL)
        {
            VLOG_ERR("%s FAIL_REASON = 0x%x\n", __FUNCTION__, regVal);
            if (regVal == WAVE5_SYSERR_INVALID_SFS_INSTANCE)
                ret = RETCODE_INVALID_SFS_INSTANCE;
            else if (regVal == WAVE5_SYSERR_WATCHDOG_TIMEOUT)
                ret = RETCODE_VPU_RESPONSE_TIMEOUT;
            else if (regVal == WAVE5_SYSERR_TEMP_SEC_BUF_OVERFLOW)
                ret = RETCODE_ERROR_FW_FATAL;
            else
                ret = RETCODE_FAILURE;
        }
        else
        {
            ret = RETCODE_FAILURE;
        }
    }

    pEncInfo->streamReadAddr = param->bitstreamBuffer;
    pEncInfo->streamWriteAddr = param->bitstreamBuffer;
    pEncInfo->lineBufIntEnFlag = param->lineBufIntEnFlag;
    pEncInfo->startOfStreamBufAddr = param->bitstreamBuffer;
    pEncInfo->streamBufSize = param->bitstreamBufferSize;
    pEncInfo->endOfStreamBufAddr = param->bitstreamBuffer + param->bitstreamBufferSize;
    pEncInfo->streamBufTobeReadStartAddr = param->bitstreamBuffer;
    pEncInfo->streamBufTobeReadSize = param->bitstreamBufferSize;
    pEncInfo->streamBufTobeReadEndAddr = param->bitstreamBuffer + param->bitstreamBufferSize;
    pEncInfo->stride = 0;
    pEncInfo->vpuBufFrame.size = 0;
    pEncInfo->vpuBufPPU.size = 0;
    pEncInfo->frmAllocateExt = 0;
    pEncInfo->ppuAllocateExt = 0;
    pEncInfo->InitObtainedInfo = 0;
    pEncInfo->productCode = VpuReadReg(instance->coreIdx, W5_PRODUCT_NUMBER);

    return ret;
}

RetType Wave5VpuEncInitSeq(CodecInst *instance)
{
    int32 coreIdx, alignedWidth = 0, alignedHeight = 0;
    uint32 regVal = 0, rotMirMode;
    EncInfo *pEncInfo;
    EncOpenInfo *pOpenParam;
    EncWaveParam *pParam;

    coreIdx = instance->coreIdx;
    pEncInfo = &instance->CodecInfo->encInfo;
    pOpenParam = pEncInfo->openInfo;
    pParam = &pOpenParam->EncStdParam.waveParam;

    if (pParam->gopPresetIdx == 0)
    {
        int i = 0, j = 0;

        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_SET_PARAM_OPTION, 1);
        VpuWriteReg(coreIdx, W5_CMD_ENC_CUSTOM_GOP_PARAM, pParam->gopParam.customGopSize);
        for (i = 0; i < pParam->gopParam.customGopSize; i++)
        {
            VpuWriteReg(coreIdx, W5_CMD_ENC_CUSTOM_GOP_PIC_PARAM_0 + (i * 4),
                        (pParam->gopParam.picParam[i].picType << 0) | (pParam->gopParam.picParam[i].pocOffset << 2)
                            | (pParam->gopParam.picParam[i].picQp << 6)
                            | (pParam->gopParam.picParam[i].numRefPicL0 << 12)
                            | ((pParam->gopParam.picParam[i].refPocL0 & 0x1F) << 14)
                            | ((pParam->gopParam.picParam[i].refPocL1 & 0x1F) << 19)
                            | (pParam->gopParam.picParam[i].temporalId << 24));
        }

        for (j = i; j < MAX_GOP_NUM; j++)
        {
            VpuWriteReg(coreIdx, W5_CMD_ENC_CUSTOM_GOP_PIC_PARAM_0 + (j * 4), 0);
        }

        Wave5BitIssueCommand(instance, W5_ENC_SET_PARAM);
        if (codec3_wait_vpu_busy(coreIdx, __VPU_BUSY_TIMEOUT, W5_VPU_BUSY_STATUS) == -1)
        {
            if (instance->logEnFlag)
                codec3_log(coreIdx, W5_ENC_SET_PARAM, 2);
            return RETCODE_VPU_RESPONSE_TIMEOUT;
        }
    }

    rotMirMode = 0;
    if (pEncInfo->rotatEnFlag == TRUE)
    {
        switch (pEncInfo->rotatAngle)
        {
            case 0:
                rotMirMode |= 0x0;
                break;
            case 90:
                rotMirMode |= 0x3;
                break;
            case 180:
                rotMirMode |= 0x5;
                break;
            case 270:
                rotMirMode |= 0x7;
                break;
        }
    }

    if (pEncInfo->mirrorEnFlag == TRUE)
    {
        switch (pEncInfo->mirrorDirectInfo)
        {
            case MIRDIR_NONE:
                rotMirMode |= 0x0;
                break;
            case MIRDIR_VER:
                rotMirMode |= 0x9;
                break;
            case MIRDIR_HOR:
                rotMirMode |= 0x11;
                break;
            case MIRDIR_HOR_VER:
                rotMirMode |= 0x19;
                break;
        }
    }

    if (instance->codecMode == W_AVC_ENC)
    {
        alignedWidth = VPU_ALIGN16(pOpenParam->picWidth);
        alignedHeight = VPU_ALIGN16(pOpenParam->picHeight);
    }
    else
    {
        alignedWidth = VPU_ALIGN32(pOpenParam->picWidth);
        alignedHeight = VPU_ALIGN32(pOpenParam->picHeight);
    }

    if (rotMirMode != 0 && !(pEncInfo->rotatAngle == 180 && pEncInfo->mirrorDirectInfo == MIRDIR_HOR_VER))
    {
        if (alignedWidth != pOpenParam->picWidth || alignedHeight != pOpenParam->picHeight)
            CalcEncCropInfo(instance, pParam, rotMirMode, pOpenParam->picWidth, pOpenParam->picHeight);
    }

    VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_SET_PARAM_OPTION, 0);
    VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_SRC_SIZE, pOpenParam->picHeight << 16 | pOpenParam->picWidth);
    VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_CUSTOM_MAP_ENDIAN, 0);

    if (instance->codecMode == W_HEVC_ENC)
    {
        VpuWriteReg(coreIdx, 0x1c4,
                    ((pParam->s2SearchRangeYDiv4 & 0x7f) << 16) | (pParam->s2SearchRangeXDiv4 & 0x7f));
    }

    if (instance->codecMode == W_AVC_ENC)
    {
        regVal = (pParam->profile << 0) | (pParam->level << 3) | (pParam->internalBitDepth << 14)
                 | (pParam->useLongTerm << 21) | (pParam->scalingListEnable << 22);
    }
    else
    {
        regVal = (pParam->profile << 0) | (pParam->level << 3) | (pParam->tier << 12)
                 | (pParam->internalBitDepth << 14) | (pParam->useLongTerm << 21) | (pParam->scalingListEnable << 22)
                 | (pParam->tmvpEnable << 23) | (pParam->saoEnable << 24) | (pParam->skipIntraTrans << 25)
                 | (pParam->strongIntraSmoothEnable << 27) | (pParam->enStillPicture << 30);
    }
    VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_SPS_PARAM, regVal);

    regVal = (pParam->losslessEnable) | (pParam->constIntraPredFlag << 1) | (pParam->lfCrossSliceBoundaryEnable << 2)
             | ((pParam->weightPredEnable & 1) << 3) | (pParam->wppEnable << 4) | (pParam->disableDeblk << 5)
             | ((pParam->betaOffsetDiv2 & 0xF) << 6) | ((pParam->tcOffsetDiv2 & 0xF) << 10)
             | ((pParam->chromaCbQpOffset & 0x1F) << 14) | ((pParam->chromaCrQpOffset & 0x1F) << 19)
             | (pParam->transform8x8Enable << 29) | (pParam->entropyCodingMode << 30);
    VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_PPS_PARAM, regVal);

    VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_GOP_PARAM, pParam->gopPresetIdx);

    VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_INTRA_PARAM,
                (pParam->decodingRefreshType << 0) | (pParam->intraQP << 3) | (pParam->pframeQP << 9)
                    | (pParam->intraPeriod << 16));

    regVal = (pParam->useRecommendEncParam) | (pParam->rdoSkip << 2) | (pParam->lambdaScalingEnable << 3)
             | (pParam->coefClearDisable << 4) | (pParam->cuSizeMode << 5) | (pParam->intraNxNEnable << 8)
             | (pParam->maxNumMerge << 18) | (pParam->customMDEnable << 20) | (pParam->customLambdaEnable << 21)
             | (pParam->monochromeEnable << 22);
    VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_RDO_PARAM, regVal);

    if (instance->codecMode == W_AVC_ENC)
        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_INTRA_REFRESH,
                    pParam->intraMbRefreshArg << 16 | pParam->intraMbRefreshMode);
    else
        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_INTRA_REFRESH, pParam->intraRefreshArg << 16 | pParam->intraRefreshMode);

    VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_RC_FRAME_RATE, pOpenParam->frameRateInfo);
    VpuWriteReg(coreIdx, 0x1c8, pOpenParam->u32RealtimeFps);
    VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_RC_TARGET_RATE, pOpenParam->bitRate);
    VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_RC_WEIGHT_PARAM,
                ((uint8)pOpenParam->s8IQpDelta) | ((pOpenParam->bitrateChangePosition & 0x7f) << 8)
                    | ((pOpenParam->u32MaxIPProp & 0xff) << 15) | ((pOpenParam->u32MinStillPercent & 0x7f) << 23)
                    | (pOpenParam->u8GradientLevel << 30));
    VpuWriteReg(coreIdx, 0x1bc, pOpenParam->u32MaxIFrmSize);
    VpuWriteReg(coreIdx, 0x1c0, pOpenParam->u32MaxPFrmSize);
    VpuWriteReg(coreIdx, 0x180, pOpenParam->u32IFrmSizeThr);
    VpuWriteReg(coreIdx, 0x1b8, pOpenParam->u32PFrmSizeThr);

    if (instance->codecMode == W_AVC_ENC)
    {
        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_RC_PARAM,
                    (pOpenParam->rcEnable << 0) | (pParam->mbLevelRcEnable << 1) | (pParam->hvsQPEnable << 2)
                        | (pParam->hvsQpScale << 4) | (pParam->bitAllocMode << 8) | ((pOpenParam->rcMode & 0xf) << 9)
                        | (pParam->roiEnable << 13) | ((pParam->initialRcQp & 0x3F) << 14)
                        | ((pOpenParam->vbvBufferSize / 10) << 20));
    }
    else
    {
        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_RC_PARAM,
                    (pOpenParam->rcEnable << 0) | (pParam->cuLevelRCEnable << 1) | (pParam->hvsQPEnable << 2)
                        | (pParam->hvsQpScale << 4) | (pParam->bitAllocMode << 8) | ((pOpenParam->rcMode & 0xf) << 9)
                        | (pParam->roiEnable << 13) | ((pParam->initialRcQp & 0x3F) << 14)
                        | ((pOpenParam->vbvBufferSize / 10) << 20));
    }

    VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_RC_MIN_MAX_QP,
                (pParam->minQpI << 0) | (pParam->maxQpI << 6) | (pParam->maxDeltaQp << 12)
                    | (pOpenParam->u32MotionSensitivity << 18) | (pOpenParam->u8MotionResponseLevel << 26));
    VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_RC_INTER_MIN_MAX_QP,
                (pParam->minQpP << 0) | (pParam->maxQpP << 6) | (pParam->minQpB << 12) | (pParam->maxQpB << 18)
                    | (pOpenParam->u8MdDownSpeedRatio << 24) | (pOpenParam->u8StillBitrateCompensate << 28));
    VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_RC_BIT_RATIO_LAYER_0_3,
                (pParam->fixedBitRatio[0] << 0) | (pParam->fixedBitRatio[1] << 8) | (pParam->fixedBitRatio[2] << 16)
                    | (pParam->fixedBitRatio[3] << 24));
    VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_RC_BIT_RATIO_LAYER_4_7,
                (pParam->fixedBitRatio[4] << 0) | (pParam->fixedBitRatio[5] << 8) | (pParam->fixedBitRatio[6] << 16)
                    | (pParam->fixedBitRatio[7] << 24));

    VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_ROT_PARAM, rotMirMode);

    VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_BG_PARAM,
                (pParam->bgDetectEnable) | (pParam->bgThrDiff << 1) | (pParam->bgThrMeanDiff << 10)
                    | (pParam->bgLambdaQp << 18) | ((pParam->bgDeltaQp & 0x1F) << 24)
                    | (instance->codecMode == W_AVC_ENC ? pParam->s2fmeDisable << 29 : 0));

    if (instance->codecMode == W_HEVC_ENC || instance->codecMode == W_AVC_ENC)
    {
        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_CUSTOM_LAMBDA_ADDR, pParam->customLambdaAddr);

        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_CONF_WIN_TOP_BOT, pParam->confWinBot << 16 | pParam->confWinTop);
        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_CONF_WIN_LEFT_RIGHT, pParam->confWinRight << 16 | pParam->confWinLeft);

        if (instance->codecMode == W_AVC_ENC)
            VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_INDEPENDENT_SLICE, pParam->avcSliceArg << 16 | pParam->avcSliceMode);
        else
            VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_INDEPENDENT_SLICE,
                        pParam->independSliceModeArg << 16 | pParam->independSliceMode);

        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_USER_SCALING_LIST_ADDR, pParam->userScalingListAddr);
        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_NUM_UNITS_IN_TICK, pParam->numUnitsInTick);
        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_TIME_SCALE, pParam->timeScale);
        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_NUM_TICKS_POC_DIFF_ONE, pParam->numTicksPocDiffOne);
    }

    if (instance->codecMode == W_HEVC_ENC || instance->codecMode == W_AVC_ENC)
    {
        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_CUSTOM_MD_PU08, 0);
        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_CUSTOM_MD_PU16, 0);

        if (instance->codecMode == W_HEVC_ENC)
        {
            VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_CUSTOM_MD_PU04,
                        (pParam->pu04DeltaRate & 0xFF) | ((pParam->pu04IntraPlanarDeltaRate & 0xFF) << 8)
                            | ((pParam->pu04IntraDcDeltaRate & 0xFF) << 16) | (pParam->pu04IntraAngleDeltaRate << 24));
            VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_CUSTOM_MD_PU32,
                        (pParam->pu32DeltaRate & 0xFF) | ((pParam->pu32IntraPlanarDeltaRate & 0xFF) << 8)
                            | ((pParam->pu32IntraDcDeltaRate & 0xFF) << 16) | (pParam->pu32IntraAngleDeltaRate << 24));
            VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_CUSTOM_MD_CU08,
                        (pParam->cu08IntraDeltaRate & 0xFF) | ((pParam->cu08InterDeltaRate & 0xFF) << 8)
                            | ((pParam->cu08MergeDeltaRate & 0xFF) << 16));
            VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_CUSTOM_MD_CU16,
                        (pParam->cu16IntraDeltaRate & 0xFF) | ((pParam->cu16InterDeltaRate & 0xFF) << 8)
                            | ((pParam->cu16MergeDeltaRate & 0xFF) << 16));
            VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_CUSTOM_MD_CU32,
                        (pParam->cu32IntraDeltaRate & 0xFF) | ((pParam->cu32InterDeltaRate & 0xFF) << 8)
                            | ((pParam->cu32MergeDeltaRate & 0xFF) << 16));

            VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_DEPENDENT_SLICE,
                        pParam->dependSliceModeArg << 16 | pParam->dependSliceMode);

            VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_NR_PARAM,
                        (pParam->nrYEnable << 0) | (pParam->nrCbEnable << 1) | (pParam->nrCrEnable << 2)
                            | (pParam->nrNoiseEstEnable << 3) | (pParam->nrNoiseSigmaY << 4)
                            | (pParam->nrNoiseSigmaCb << 12) | (pParam->nrNoiseSigmaCr << 20));

            VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_NR_WEIGHT,
                        (pParam->nrIntraWeightY << 0) | (pParam->nrIntraWeightCb << 5) | (pParam->nrIntraWeightCr << 10)
                            | (pParam->nrInterWeightY << 15) | (pParam->nrInterWeightCb << 20)
                            | (pParam->nrInterWeightCr << 25));
        }
    }

    Wave5BitIssueCommand(instance, W5_ENC_SET_PARAM);
    if (codec3_wait_vpu_busy(coreIdx, __VPU_BUSY_TIMEOUT, W5_VPU_BUSY_STATUS) == -1)
    {
        if (instance->logEnFlag)
            codec3_log(coreIdx, W5_ENC_SET_PARAM, 2);
        return RETCODE_VPU_RESPONSE_TIMEOUT;
    }

    if (VpuReadReg(coreIdx, W5_RET_SUCCESS) == FALSE)
    {
        regVal = VpuReadReg(instance->coreIdx, W5_RET_FAIL_REASON);
        if (regVal == WAVE5_SYSERR_QUEUEING_FAIL)
            return RETCODE_QUEUEING_FAILURE;

        VLOG_ERR("%s FAIL_REASON = 0x%x\n", __FUNCTION__, regVal);
        if (regVal == WAVE5_SYSERR_ACCESS_VIOLATION_HW)
            return RETCODE_MEMORY_ACCESS_VIOLATION;
        else if (regVal == WAVE5_SYSERR_WATCHDOG_TIMEOUT)
            return RETCODE_VPU_RESPONSE_TIMEOUT;
        else if (regVal == WAVE5_SYSERR_TEMP_SEC_BUF_OVERFLOW)
            return RETCODE_ERROR_FW_FATAL;
        else
            return RETCODE_FAILURE;
    }

    return RETCODE_SUCCESS;
}

RetType Wave5VpuEncGetSeqInfo(CodecInst *instance, EncInitInfo *info)
{
    RetType ret = RETCODE_SUCCESS;
    uint32 regVal;
    EncInfo *pEncInfo;

    pEncInfo = &instance->CodecInfo->encInfo;

    ret = SendQuery(instance, GET_SEQ_INFO);
    if (ret != RETCODE_SUCCESS)
    {
        regVal = VpuReadReg(instance->coreIdx, W5_RET_FAIL_REASON);
        if (regVal == WAVE5_SYSERR_RESULT_NOT_READY)
            ret = RETCODE_REPORT_NOT_READY;
        else if (regVal == WAVE5_SYSERR_ACCESS_VIOLATION_HW)
            ret = RETCODE_MEMORY_ACCESS_VIOLATION;
        else if (regVal == WAVE5_SYSERR_WATCHDOG_TIMEOUT)
            ret = RETCODE_VPU_RESPONSE_TIMEOUT;
        else if (regVal == WAVE5_SYSERR_TEMP_SEC_BUF_OVERFLOW)
            ret = RETCODE_ERROR_FW_FATAL;
        else
            ret = RETCODE_QUERY_FAILURE;
        return ret;
    }

    if (instance->logEnFlag)
        codec3_log(instance->coreIdx, W5_INIT_SEQ, 0);

    regVal = VpuReadReg(instance->coreIdx, W5_RET_QUEUE_STATUS);
    pEncInfo->instanceQueueCount = (regVal >> 16) & 0xff;
    pEncInfo->reportQueueCount = (regVal & 0xffff);

    if (VpuReadReg(instance->coreIdx, W5_RET_ENC_ENCODING_SUCCESS) != 1)
    {
        info->seqInitErrReason = VpuReadReg(instance->coreIdx, W5_RET_ENC_ERR_INFO);
        ret = RETCODE_FAILURE;
    }
    else
    {
        info->warnInfo = VpuReadReg(instance->coreIdx, W5_RET_ENC_WARN_INFO);
    }

    info->minFrameBufferCount = VpuReadReg(instance->coreIdx, W5_RET_ENC_NUM_REQUIRED_FB);
    info->minSrcFrameCount = VpuReadReg(instance->coreIdx, W5_RET_ENC_MIN_SRC_BUF_NUM);
    info->maxLatencyPictures = VpuReadReg(instance->coreIdx, W5_RET_ENC_PIC_MAX_LATENCY_PICS);
    info->vlcBufSize = VpuReadReg(instance->coreIdx, W5_RET_VLC_BUF_SIZE);
    info->paramBufSize = VpuReadReg(instance->coreIdx, W5_RET_PARAM_BUF_SIZE);
    pEncInfo->vlcBufSize = info->vlcBufSize;
    pEncInfo->paramBufSize = info->paramBufSize;

    return ret;
}

RetType Wave5VpuEncRegisterFramebuffer(void *pMhalHanle, CodecInst *inst, FrameBuffer_t *fbArr, TiledMapType mapType,
                                       uint32 count)
{
    RetType ret = RETCODE_SUCCESS;
    int32 q, j, i, remain, idx, coreIdx, startNo, endNo, stride;
    uint32 regVal = 0, picSize = 0, mvColSize, fbcYTblSize, fbcCTblSize, subSampledSize;
    uint32 endian, cbcrInterleave = 0, lumaStride, chromaStride, bufHeight = 0, bufWidth = 0;
    uint32 addrY, addrCb, addrCr;
    EncOpenInfo *pOpenParam;
    EncInfo *pEncInfo;
    int32 lumaSize, chromaSize, bwbFlag;

    pEncInfo = &inst->CodecInfo->encInfo;
    pOpenParam = pEncInfo->openInfo;
    mvColSize = fbcYTblSize = fbcCTblSize = subSampledSize = 0;
    coreIdx = inst->coreIdx;

    if (inst->codecMode == W_AVC_ENC)
    {
        bufWidth = VPU_ALIGN16(pOpenParam->picWidth);
        bufHeight = VPU_ALIGN16(pOpenParam->picHeight);

        if (pEncInfo->rotatAngle == 90 || pEncInfo->rotatAngle == 270)
        {
            bufWidth = VPU_ALIGN16(pOpenParam->picHeight);
            bufHeight = VPU_ALIGN16(pOpenParam->picWidth);
        }
    }
    else
    {
        bufWidth = VPU_ALIGN8(pOpenParam->picWidth);
        bufHeight = VPU_ALIGN8(pOpenParam->picHeight);

        if ((pEncInfo->rotatAngle != 0 || pEncInfo->mirrorDirectInfo != MIRDIR_NONE)
            && !(pEncInfo->rotatAngle == 180 && pEncInfo->mirrorDirectInfo == MIRDIR_HOR_VER))
        {
            bufWidth = VPU_ALIGN32(pOpenParam->picWidth);
            bufHeight = VPU_ALIGN32(pOpenParam->picHeight);

            if (pEncInfo->rotatAngle == 90 || pEncInfo->rotatAngle == 270)
            {
                bufWidth = VPU_ALIGN32(pOpenParam->picHeight);
                bufHeight = VPU_ALIGN32(pOpenParam->picWidth);
            }
        }
    }

    if (mapType == COMPRESSED_FRAME_MAP_SVAC_SVC_BL)
    {
        bufWidth = pOpenParam->picWidthBL;
        bufHeight = pOpenParam->picHeightBL;
    }

    picSize = (bufWidth << 16) | bufHeight;

    if (mapType >= COMPRESSED_FRAME_MAP)
    {
        if (inst->codecMode == W_HEVC_ENC)
            mvColSize = ((bufWidth + 63) / 64) * ((bufHeight + 63) / 64) * 128;
        else if (inst->codecMode == W_AVC_ENC)
            mvColSize = (VPU_ALIGN64(bufWidth) * VPU_ALIGN64(bufHeight)) / 32;

        fbcYTblSize = (VPU_ALIGN16(bufHeight) * VPU_ALIGN256(bufWidth)) / 32;
        fbcCTblSize = (VPU_ALIGN16(bufHeight) * VPU_ALIGN256(bufWidth / 2)) / 32;

        if (pOpenParam->bitstreamFormat == STD_AVC)
            subSampledSize = VPU_ALIGN32(bufWidth / 4) * VPU_ALIGN4(bufHeight / 4);
        else
            subSampledSize = VPU_ALIGN16(bufWidth / 4) * VPU_ALIGN8(bufHeight / 4);
    }

    VpuWriteReg(coreIdx, W5_CMD_SET_FB_ADDR_TASK_BUF, pEncInfo->vbTask.phys_addr);
    VpuWriteReg(coreIdx, W5_CMD_SET_FB_TASK_BUF_SIZE, pEncInfo->vbTask.size);
    VpuWriteReg(coreIdx, 0x12c, pEncInfo->vbSubSamBuf.phys_addr);
    VpuWriteReg(coreIdx, 0x130, subSampledSize);

    endian = codec3_convert_endian(coreIdx, fbArr[0].endian);

    VpuWriteReg(coreIdx, W5_PIC_SIZE, picSize);
    VpuWriteReg(coreIdx, 0x1dc, (1 << 24) | pOpenParam->inPlaceBufferMode);

    if ((pEncInfo->rotatAngle != 0 || pEncInfo->mirrorDirectInfo != MIRDIR_NONE)
        && !(pEncInfo->rotatAngle == 180 && pEncInfo->mirrorDirectInfo == MIRDIR_HOR_VER))
    {
        lumaStride = VPU_ALIGN32(bufWidth) * (pOpenParam->EncStdParam.waveParam.internalBitDepth > 8 ? 5 : 4);
        lumaStride = VPU_ALIGN32(lumaStride);
        chromaStride = VPU_ALIGN16(bufWidth / 2) * (pOpenParam->EncStdParam.waveParam.internalBitDepth > 8 ? 5 : 4);
        chromaStride = VPU_ALIGN32(chromaStride);
    }
    else
    {
        lumaStride = VPU_ALIGN16((mapType == COMPRESSED_FRAME_MAP_SVAC_SVC_BL) ? pOpenParam->picWidthBL
                                                                              : pOpenParam->picWidth)
                     * (pOpenParam->EncStdParam.waveParam.internalBitDepth > 8 ? 5 : 4);
        lumaStride = VPU_ALIGN32(lumaStride);
        chromaStride = VPU_ALIGN16(((mapType == COMPRESSED_FRAME_MAP_SVAC_SVC_BL) ? pOpenParam->picWidthBL
                                                                                 : pOpenParam->picWidth)
                                   / 2)
                       * (pOpenParam->EncStdParam.waveParam.internalBitDepth > 8 ? 5 : 4);
        chromaStride = VPU_ALIGN32(chromaStride);
    }
    VpuWriteReg(coreIdx, 0x128, lumaStride << 16 | chromaStride);

    stride = pEncInfo->stride;
    if (mapType == COMPRESSED_FRAME_MAP_SVAC_SVC_BL)
    {
        stride = VPU_ALIGN32(VPU_ALIGN32(VPU_ALIGN16(pOpenParam->picWidthBL) * 5) / 4);
    }

    cbcrInterleave = pOpenParam->cbcrInterleave;
    bwbFlag = (mapType == LINEAR_FRAME_MAP) ? 1 : 0;
    VpuWriteReg(coreIdx, W5_COMMON_PIC_INFO, (bwbFlag << 28) | (cbcrInterleave << 16) | stride);

    if (pOpenParam->inPlaceBufferMode != INPLACE_MODE_OFF && mapType == COMPRESSED_FRAME_MAP
        && (inst->codecMode == W_HEVC_ENC || inst->codecMode == W_AVC_ENC))
    {
        lumaSize = CalcLumaSize(inst, inst->productId, fbArr[0].stride, fbArr[0].height, fbArr[0].format,
                                fbArr[0].cbcrInterleave, fbArr[0].mapType, NULL);
        chromaSize = CalcChromaSize(inst, inst->productId, fbArr[0].stride, fbArr[0].height, fbArr[0].format,
                                    fbArr[0].cbcrInterleave, fbArr[0].mapType, NULL);
    }
    else
    {
        lumaSize = 0;
        chromaSize = 0;
    }

    remain = count;
    q = (remain + 6) / 7;
    idx = 0;
    for (j = 0; j < q; j++)
    {
        regVal = (pOpenParam->enableNonRefFbcWrite << 26) | (endian << 16) | ((j == q - 1) << 4) | ((j == 0) << 3);
        if (pOpenParam->EncStdParam.waveParam.svcEnable == TRUE)
        {
            regVal |= ((mapType == COMPRESSED_FRAME_MAP_SVAC_SVC_BL) ? 0 : 1) << 27;
        }
        VpuWriteReg(coreIdx, W5_SFB_OPTION, regVal);

        startNo = j * 7;
        endNo = startNo + ((remain >= 7) ? 7 : remain) - 1;

        VpuWriteReg(coreIdx, W5_SET_FB_NUM, (startNo << 8) | endNo);

        for (i = 0; i < 7 && i < remain; i++)
        {
            addrY = fbArr[i + startNo].bufY;
            addrCb = fbArr[i + startNo].bufCb;
            addrCr = fbArr[i + startNo].bufCr;
            if (mapType == LINEAR_FRAME_MAP && pEncInfo->openInfo->cbcrOrder == 1)
            {
                addrCb = fbArr[i + startNo].bufCr;
                addrCr = fbArr[i + startNo].bufCb;
            }
            VpuWriteReg(coreIdx, W5_ADDR_LUMA_BASE0 + (i << 4), addrY);
            VpuWriteReg(coreIdx, W5_ADDR_CB_BASE0 + (i << 4), addrCb);
            VLOG_DEBUG("REGISTER FB[%02d] Y(0x%08x), Cb(0x%08x) ", i, addrY, addrCb);
            if (i + startNo == 0)
            {
                if (pOpenParam->inPlaceBufferMode == INPLACE_MODE_SHORTTERM
                    || pOpenParam->inPlaceBufferMode == INPLACE_MODE_LONGTERM)
                {
                    VpuWriteReg(coreIdx, 0x1a4, addrY + lumaSize - 1);
                    VpuWriteReg(coreIdx, 0x1a8, addrCb + chromaSize - 1);
                }
            }
            else if (i + startNo == 1 && pOpenParam->inPlaceBufferMode == INPLACE_MODE_LONGTERM)
            {
                VpuWriteReg(coreIdx, 0x1ac, addrY + lumaSize - 1);
                VpuWriteReg(coreIdx, 0x1b0, addrCb + chromaSize - 1);
            }

            if (mapType >= COMPRESSED_FRAME_MAP)
            {
                VpuWriteReg(coreIdx, W5_ADDR_FBC_Y_OFFSET0 + (i << 4),
                            pEncInfo->vpuBufFbcYTbl.phys_addr + idx * fbcYTblSize);
                VpuWriteReg(coreIdx, W5_ADDR_FBC_C_OFFSET0 + (i << 4),
                            pEncInfo->vpuBufFbcCTbl.phys_addr + idx * fbcCTblSize);
                VpuWriteReg(coreIdx, W5_ADDR_MV_COL0 + (i << 2), pEncInfo->vpuBufMV.phys_addr + idx * mvColSize);
                VLOG_DEBUG("Yo(0x%08x) Co(0x%08x), Mv(0x%08x)\n", pEncInfo->vpuBufFbcYTbl.phys_addr + idx * fbcYTblSize,
                           pEncInfo->vpuBufFbcCTbl.phys_addr + idx * fbcCTblSize,
                           pEncInfo->vpuBufMV.phys_addr + idx * mvColSize);
            }
            else
            {
                VpuWriteReg(coreIdx, W5_ADDR_CR_BASE0 + (i << 4), addrCr);
                VpuWriteReg(coreIdx, W5_ADDR_FBC_C_OFFSET0 + (i << 4), 0);
                VpuWriteReg(coreIdx, W5_ADDR_MV_COL0 + (i << 2), 0);
                VLOG_DEBUG("Cr(0x%08x)\n", addrCr);
            }
            idx++;
        }
        remain -= i;

        Wave5BitIssueCommand(inst, W5_SET_FB);
        if (codec3_wait_vpu_busy(coreIdx, __VPU_BUSY_TIMEOUT, W5_VPU_BUSY_STATUS) == -1)
        {
            return RETCODE_VPU_RESPONSE_TIMEOUT;
        }
    }

    regVal = VpuReadReg(coreIdx, W5_RET_SUCCESS);
    if (regVal == 0)
    {
        return RETCODE_FAILURE;
    }

    if (ConfigSecAXIWave(coreIdx, inst->codecMode, &pEncInfo->IMIBufferInfo, pOpenParam->picWidth,
                         pOpenParam->picHeight, pOpenParam->EncStdParam.waveParam.profile,
                         pOpenParam->EncStdParam.waveParam.level, 0)
        == 0)
    {
        return RETCODE_INSUFFICIENT_RESOURCE;
    }

    return ret;
}

RetType Wave5VpuEncode(CodecInst *instance, EncParam *option)
{
    int32 coreIdx, srcFrameFormat, srcPixelFormat, packedFormat;
    uint32 regVal = 0, bsEndian;
    uint32 srcStrideC = 0;
    EncInfo *pEncInfo;
    FrameBuffer_t *pSrcFrame;
    EncOpenInfo *pOpenParam;
    uint32 justified = WTL_RIGHT_JUSTIFIED;
    uint32 formatNo = WTL_PIXEL_8BIT;
    EncWaveParam *pParam;

    pEncInfo = &instance->CodecInfo->encInfo;
    pOpenParam = pEncInfo->openInfo;
    pParam = &pOpenParam->EncStdParam.waveParam;

    switch (pOpenParam->srcFormat)
    {
        case FORMAT_420:
        case FORMAT_YUYV:
        case FORMAT_YVYU:
        case FORMAT_UYVY:
        case FORMAT_VYUY:
            justified = WTL_LEFT_JUSTIFIED;
            formatNo = WTL_PIXEL_8BIT;
            break;
        default:
            VLOG_ERR("srcFoermat(%d) not support\n", pOpenParam->srcFormat);
            return RETCODE_FAILURE;
    }

    packedFormat = (pOpenParam->packedFormat >= 1) ? 1 : 0;

    srcFrameFormat = packedFormat << 2 | pOpenParam->cbcrInterleave << 1 | pOpenParam->nv21;

    switch (pOpenParam->packedFormat)
    {
        case PACKED_YVYU:
            srcFrameFormat = 0x5;
            break;
        case PACKED_UYVY:
            srcFrameFormat = 0x6;
            break;
        case PACKED_VYUY:
            srcFrameFormat = 0x7;
            break;
        default:
            break;
    }

    coreIdx = instance->coreIdx;
    pSrcFrame = option->sourceFrame;

    regVal = VpuReadReg(coreIdx, W5_BS_OPTION);
    regVal |= (option->lowlantencyen ? (1 << 7) : 0) | (option->vcpuHostLowLatencyEn ? (1 << 8) : 0);
    VpuWriteReg(coreIdx, W5_BS_OPTION, regVal);
    VpuWriteReg(coreIdx, 0x198, (option->u16RingBufStartLine << 16) | option->u16RingBufHeight);

    VpuWriteReg(coreIdx, W5_CMD_ENC_BS_START_ADDR, option->picStreamBufferAddr);
    VpuWriteReg(coreIdx, W5_CMD_ENC_BS_SIZE, option->picStreamBufferSize);
    pEncInfo->startOfStreamBufAddr = option->picStreamBufferAddr;
    pEncInfo->streamBufSize = option->picStreamBufferSize;
    pEncInfo->endOfStreamBufAddr = option->picStreamBufferAddr + option->picStreamBufferSize;

    VpuWriteReg(coreIdx, 0x160, 0);
    VpuWriteReg(coreIdx, W5_CMD_ENC_PIC_USE_SEC_AXI,
                (pEncInfo->IMIBufferInfo.u.wave.useEncRdoEnable << 11)
                    | (pEncInfo->IMIBufferInfo.u.wave.useEncLfEnable << 15));

    if (pEncInfo->IMIBufferInfo.eImiMode == E_CODEC3_IMI_MODE_DYNAMIC)
    {
        SecAxiSizeReg u32SecAxiSizeReg;

        u32SecAxiSizeReg.field.u32BufSize = pEncInfo->IMIBufferInfo.bufSize;
        u32SecAxiSizeReg.field.u32ImiMode = E_CODEC3_IMI_MODE_DYNAMIC;
        VpuWriteReg(instance->coreIdx, 0x1a0, pEncInfo->IMIBufferInfo.bufBase);
        VpuWriteReg(instance->coreIdx, 0x1a4, u32SecAxiSizeReg.reg);
    }
    else
    {
        SecAxiSizeReg u32SecAxiSizeReg;

        u32SecAxiSizeReg.reg = 0;
        VpuWriteReg(instance->coreIdx, 0x1a0, 0);
        VpuWriteReg(instance->coreIdx, 0x1a4, u32SecAxiSizeReg.reg);
    }

    VpuWriteReg(coreIdx, W5_CMD_ENC_PIC_REPORT_PARAM, pParam->enReportMvHisto << 1);
    if (pParam->enReportMvHisto == 1)
    {
        VpuWriteReg(coreIdx, 0x130,
                    (pParam->reportMvHistoThreshold0 << 24) | (pParam->reportMvHistoThreshold1 << 16)
                        | (pParam->reportMvHistoThreshold2 << 8) | (pParam->reportMvHistoThreshold3));
    }
    if (instance->codecMode == W_HEVC_ENC)
    {
        VpuWriteReg(coreIdx, 0x140,
                    (pParam->s2SearchCenterEnable << 16) | ((pParam->s2SearchCenterYDiv4 & 0xff) << 8)
                        | (pParam->s2SearchCenterXDiv4 & 0xff));
    }
    VpuWriteReg(coreIdx, 0x134, (option->u32PicTargetBits >> 4) & 0xffffff);
    VpuWriteReg(coreIdx, 0x12c, 0x10);

    if (option->codeOption.implicitHeaderEncode == 1)
    {
        VpuWriteReg(coreIdx, W5_CMD_ENC_PIC_CODE_OPTION,
                    (1 << 0) | (1 << 1) | (option->codeOption.encodeAUD << 5) | (option->codeOption.encodeEOS << 6)
                        | (option->codeOption.encodeEOB << 7));
    }
    else
    {
        VpuWriteReg(coreIdx, W5_CMD_ENC_PIC_CODE_OPTION,
                    (option->codeOption.implicitHeaderEncode << 0) | (option->codeOption.encodeVCL << 1)
                        | (option->codeOption.encodeVPS << 2) | (option->codeOption.encodeSPS << 3)
                        | (option->codeOption.encodePPS << 4) | (option->codeOption.encodeAUD << 5)
                        | (option->codeOption.encodeEOS << 6) | (option->codeOption.encodeEOB << 7)
                        | (option->codeOption.encodeFiller << 8));
    }

    VpuWriteReg(coreIdx, W5_CMD_ENC_PIC_PIC_PARAM,
                (option->skipPicture << 0) | (option->forcePicQpEnable << 1) | (option->forcePicQpI << 2)
                    | (option->forcePicQpP << 8) | (option->forcePicQpB << 14) | (option->forcePicTypeEnable << 20)
                    | (option->forcePicType << 21) | (option->forceAllCtuCoefDropEnable << 24)
                    | (option->enSkipCtu << 25));

    if (option->srcEndFlag == 1)
        VpuWriteReg(coreIdx, W5_CMD_ENC_PIC_SRC_PIC_IDX, 0xFFFFFFFF);
    else
        VpuWriteReg(coreIdx, W5_CMD_ENC_PIC_SRC_PIC_IDX, option->srcIdx);

    if (pOpenParam->subFrameSyncEnable == 1 && pOpenParam->subFrameSyncMode == 3)
        VpuWriteReg(coreIdx, 0x15c, option->u32FrmSeqNum & 0xffff);
    else
        VpuWriteReg(coreIdx, 0x15c, 0);

    VpuWriteReg(coreIdx, W5_CMD_ENC_PIC_SRC_ADDR_Y, pSrcFrame->bufY);
    if (pOpenParam->cbcrOrder == 0)
    {
        VpuWriteReg(coreIdx, W5_CMD_ENC_PIC_SRC_ADDR_U, pSrcFrame->bufCb);
        VpuWriteReg(coreIdx, W5_CMD_ENC_PIC_SRC_ADDR_V, pSrcFrame->bufCr);
    }
    else
    {
        VpuWriteReg(coreIdx, W5_CMD_ENC_PIC_SRC_ADDR_U, pSrcFrame->bufCr);
        VpuWriteReg(coreIdx, W5_CMD_ENC_PIC_SRC_ADDR_V, pSrcFrame->bufCb);
    }

    srcStrideC = (pSrcFrame->cbcrInterleave == 1) ? pSrcFrame->stride : (pSrcFrame->stride >> 1);
    VpuWriteReg(coreIdx, W5_CMD_ENC_PIC_SRC_STRIDE, (pSrcFrame->stride << 16) | srcStrideC);

    bsEndian = codec3_convert_endian(coreIdx, pOpenParam->sourceEndian);
    bsEndian = (~bsEndian & 0x0f);
    srcPixelFormat = justified << 2 | formatNo;

    VpuWriteReg(coreIdx, W5_CMD_ENC_PIC_SRC_FORMAT, (srcFrameFormat << 0) | (srcPixelFormat << 3) | (bsEndian << 6));

    VpuWriteReg(coreIdx, W5_CMD_ENC_PIC_CUSTOM_MAP_OPTION_ADDR, option->customMapOpt.addrCustomMap);

    VpuWriteReg(coreIdx, W5_CMD_ENC_PIC_CUSTOM_MAP_OPTION_PARAM,
                (option->customMapOpt.customRoiMapEnable << 0) | (option->customMapOpt.roiAvgQp << 1)
                    | (option->customMapOpt.customLambdaMapEnable << 8)
                    | (option->customMapOpt.customModeMapEnable << 9)
                    | (option->customMapOpt.customCoefDropEnable << 10));

    VpuWriteReg(coreIdx, W5_CMD_ENC_PIC_LONGTERM_PIC,
                (option->useCurSrcAsLongtermPic << 0) | (option->useLongtermRef << 1) | ((uint8)option->s8QpOffset << 2));

    if (instance->codecMode == W_HEVC_ENC || instance->codecMode == W_AVC_ENC)
    {
        VpuWriteReg(coreIdx, W5_CMD_ENC_PIC_WP_PIXEL_SIGMA_Y, option->wpPixSigmaY);
        VpuWriteReg(coreIdx, W5_CMD_ENC_PIC_WP_PIXEL_SIGMA_C, (option->wpPixSigmaCr << 16) | option->wpPixSigmaCb);
        VpuWriteReg(coreIdx, W5_CMD_ENC_PIC_WP_PIXEL_MEAN_Y, option->wpPixMeanY);
        VpuWriteReg(coreIdx, W5_CMD_ENC_PIC_WP_PIXEL_MEAN_C, (option->wpPixMeanCr << 16) | (option->wpPixMeanCb));
        VpuWriteReg(coreIdx, W5_CMD_ENC_PIC_PREFIX_SEI_NAL_ADDR, option->prefix_sei_in.sei_data_addr);
        VpuWriteReg(coreIdx, W5_CMD_ENC_PIC_PREFIX_SEI_INFO, option->prefix_sei_in.sei_data_info.data);
        VpuWriteReg(coreIdx, 0x190, option->prefix_sei_message.sei_data_addr);
        VpuWriteReg(coreIdx, 0x194, option->prefix_sei_message.sei_data_info.data);
        VpuWriteReg(coreIdx, 0x19c, (option->u16Gradient << 8) | option->md_percentage);
    }

    Wave5BitIssueCommand(instance, W5_ENC_PIC);

    if (codec3_wait_vpu_busy(instance->coreIdx, __VPU_BUSY_TIMEOUT, W5_VPU_BUSY_STATUS) == -1)
    {
        if (instance->logEnFlag)
            codec3_log(instance->coreIdx, W5_ENC_PIC, 2);
        return RETCODE_VPU_RESPONSE_TIMEOUT;
    }

    regVal = VpuReadReg(instance->coreIdx, W5_RET_QUEUE_STATUS);
    pEncInfo->instanceQueueCount = (regVal >> 16) & 0xff;
    pEncInfo->reportQueueCount = (regVal & 0xffff);

    if (VpuReadReg(instance->coreIdx, W5_RET_SUCCESS) == FALSE)
    {
        regVal = VpuReadReg(instance->coreIdx, W5_RET_FAIL_REASON);
        if (regVal == WAVE5_SYSERR_QUEUEING_FAIL)
            return RETCODE_QUEUEING_FAILURE;

        VLOG_ERR("%s FAIL_REASON = 0x%x\n", __FUNCTION__, regVal);
        if (regVal == WAVE5_SYSERR_WATCHDOG_TIMEOUT)
            return RETCODE_VPU_RESPONSE_TIMEOUT;
        else if (regVal == WAVE5_SYSERR_TEMP_SEC_BUF_OVERFLOW)
            return RETCODE_ERROR_FW_FATAL;
        else
            return RETCODE_FAILURE;
    }

    return RETCODE_SUCCESS;
}

RetType Wave5VpuEncGetResult(CodecInst *instance, EncOutputInfo *result)
{
    RetType ret = RETCODE_SUCCESS;
    uint32 encodingSuccess;
    uint32 regVal;
    int32 coreIdx;
    EncInfo *pEncInfo = &instance->CodecInfo->encInfo;

    coreIdx = instance->coreIdx;

    ret = SendQuery(instance, GET_RESULT);
    if (ret != RETCODE_SUCCESS)
    {
        regVal = VpuReadReg(instance->coreIdx, W5_RET_FAIL_REASON);
        if (regVal != WAVE5_SYSERR_QUEUEING_FAIL)
        {
            VLOG_ERR("%s FAIL_REASON = 0x%x\n", __FUNCTION__, regVal);
            if (regVal == WAVE5_SYSERR_RESULT_NOT_READY)
                return RETCODE_REPORT_NOT_READY;
            else if (regVal == WAVE5_SYSERR_ACCESS_VIOLATION_HW)
                return RETCODE_MEMORY_ACCESS_VIOLATION;
            else if (regVal == WAVE5_SYSERR_WATCHDOG_TIMEOUT)
                return RETCODE_VPU_RESPONSE_TIMEOUT;
            else if (regVal == WAVE5_SYSERR_TEMP_SEC_BUF_OVERFLOW)
                return RETCODE_ERROR_FW_FATAL;
        }
        return RETCODE_QUERY_FAILURE;
    }

    if (instance->logEnFlag)
        codec3_log(coreIdx, W5_ENC_PIC, 0);

    regVal = VpuReadReg(coreIdx, W5_RET_QUEUE_STATUS);
    pEncInfo->instanceQueueCount = (regVal >> 16) & 0xff;
    pEncInfo->reportQueueCount = (regVal & 0xffff);

    encodingSuccess = VpuReadReg(coreIdx, W5_RET_ENC_ENCODING_SUCCESS);
    if (encodingSuccess == FALSE)
    {
        result->errorReason = VpuReadReg(coreIdx, W5_RET_ENC_ERR_INFO);
        if (result->errorReason == WAVE5_SYSERR_ENC_VLC_BUF_FULL)
        {
            return RETCODE_VLC_BUF_FULL;
        }
        return RETCODE_FAILURE;
    }
    else
    {
        result->warnInfo = VpuReadReg(instance->coreIdx, W5_RET_ENC_WARN_INFO);
    }

    result->drop_cnt = VpuReadReg(coreIdx, 0x190);
    result->encPicCnt = VpuReadReg(coreIdx, W5_RET_ENC_PIC_NUM);
    regVal = VpuReadReg(coreIdx, W5_RET_ENC_PIC_TYPE);
    result->picType = regVal & 0xFFFF;

    result->encNuts = VpuReadReg(coreIdx, W5_RET_ENC_VCL_NUT);
    result->encNuts1 = VpuReadReg(coreIdx, 0x160);
    result->reconFrameIndex = VpuReadReg(coreIdx, W5_RET_ENC_PIC_IDX);

    if (result->reconFrameIndex >= 0)
        result->reconFrame = pEncInfo->frameBufPool[result->reconFrameIndex];

    result->isSvcLayerEL = VpuReadReg(coreIdx, W5_RET_ENC_SVC_LAYER);
    if (pEncInfo->openInfo->EncStdParam.waveParam.svcEnable == TRUE && result->isSvcLayerEL == FALSE
        && result->reconFrameIndex >= 0)
        result->reconFrame = pEncInfo->frameBufPool[result->reconFrameIndex + pEncInfo->FrmBuffersNum];

    result->numOfSlices = VpuReadReg(coreIdx, W5_RET_ENC_PIC_SLICE_NUM);
    result->picSkipped = VpuReadReg(coreIdx, W5_RET_ENC_PIC_SKIP);
    result->numOfIntra = VpuReadReg(coreIdx, W5_RET_ENC_PIC_NUM_INTRA);
    result->numOfMerge = VpuReadReg(coreIdx, W5_RET_ENC_PIC_NUM_MERGE);
    result->numOfSkipBlock = VpuReadReg(coreIdx, W5_RET_ENC_PIC_NUM_SKIP);
    result->bitstreamWrapAround = 0;

    result->avgCtuQp = VpuReadReg(coreIdx, W5_RET_ENC_PIC_AVG_CTU_QP);
    result->encPicByte = VpuReadReg(coreIdx, W5_RET_ENC_PIC_BYTE);
    result->encGopPicIdx = VpuReadReg(coreIdx, W5_RET_ENC_GOP_PIC_IDX);
    result->encPicPoc = VpuReadReg(coreIdx, W5_RET_ENC_PIC_POC);
    result->encSrcIdx = VpuReadReg(coreIdx, W5_RET_ENC_USED_SRC_IDX);
    result->releaseSrcFlag = VpuReadReg(coreIdx, W5_RET_ENC_SRC_BUF_FLAG);
    pEncInfo->streamWriteAddr = VpuReadReg(coreIdx, pEncInfo->streamWriteAddrReg);
    pEncInfo->streamReadAddr = VpuReadReg(coreIdx, pEncInfo->streamReadAddrReg);

    result->picDistortionLow = VpuReadReg(coreIdx, W5_RET_ENC_PIC_DIST_LOW);
    result->picDistortionHigh = VpuReadReg(coreIdx, W5_RET_ENC_PIC_DIST_HIGH);

    result->bitstreamBuffer = VpuReadReg(coreIdx, pEncInfo->streamReadAddrReg);
    result->rdPtr = pEncInfo->streamReadAddr;
    result->wrPtr = pEncInfo->streamWriteAddr;

    if (result->reconFrameIndex == -3 || result->reconFrameIndex >= 0)
        result->bitstreamSize = result->encPicByte;
    else
        result->bitstreamSize = 0;

    result->encHostCmdTick = VpuReadReg(coreIdx, W5_RET_ENC_HOST_CMD_TICK);
    result->encPrepareStartTick = VpuReadReg(coreIdx, W5_RET_ENC_PREPARE_START_TICK);
    result->encPrepareEndTick = VpuReadReg(coreIdx, W5_RET_ENC_PREPARE_END_TICK);
    result->encProcessingStartTick = VpuReadReg(coreIdx, W5_RET_ENC_PROCESSING_START_TICK);
    result->encProcessingEndTick = VpuReadReg(coreIdx, W5_RET_ENC_PROCESSING_END_TICK);
    result->encEncodeStartTick = VpuReadReg(coreIdx, W5_RET_ENC_ENCODING_START_TICK);
    result->encEncodeEndTick = VpuReadReg(coreIdx, W5_RET_ENC_ENCODING_END_TICK);
    result->encVceSppHwTickLow = VpuReadReg(coreIdx, 0x160);
    result->encVceSppHwTickHigh = VpuReadReg(coreIdx, 0x140);

    if (pEncInfo->firstCycleCheck == FALSE)
    {
        result->frameCycle = (result->encEncodeEndTick - result->encHostCmdTick) * pEncInfo->cyclePerTick;
        pEncInfo->firstCycleCheck = TRUE;
    }
    else
    {
        result->frameCycle = (result->encEncodeEndTick - pEncInfo->PrevEncodeEndTick) * pEncInfo->cyclePerTick;
        if (pEncInfo->PrevEncodeEndTick < result->encHostCmdTick)
            result->frameCycle = (result->encEncodeEndTick - result->encHostCmdTick) * pEncInfo->cyclePerTick;
    }
    pEncInfo->PrevEncodeEndTick = result->encEncodeEndTick;
    result->prepareCycle = (result->encPrepareEndTick - result->encPrepareStartTick) * pEncInfo->cyclePerTick;
    result->processing = (result->encProcessingEndTick - result->encProcessingStartTick) * pEncInfo->cyclePerTick;
    result->EncodedCycle = (result->encEncodeEndTick - result->encEncodeStartTick) * pEncInfo->cyclePerTick;

    return RETCODE_SUCCESS;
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
    int32 coreIdx;
    uint32 regVal = 0;
    EncInfo *pEncInfo;
    EncWaveParam *pWaveParam;

    coreIdx = instance->coreIdx;
    pEncInfo = &instance->CodecInfo->encInfo;
    pWaveParam = &pOpenParam->EncStdParam.waveParam;

    LockCore(coreIdx);

    VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_SET_PARAM_OPTION, 0x10);
    VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_SET_PARAM_ENABLE, pOpenParam->enable_option);

    if (pOpenParam->enable_option & (1 << 0))
    {
        regVal = (pWaveParam->constIntraPredFlag << 1) | (pWaveParam->lfCrossSliceBoundaryEnable << 2)
                 | ((pWaveParam->weightPredEnable & 1) << 3) | (pWaveParam->disableDeblk << 5)
                 | ((pWaveParam->betaOffsetDiv2 & 0xF) << 6) | ((pWaveParam->tcOffsetDiv2 & 0xF) << 10)
                 | ((pWaveParam->chromaCbQpOffset & 0x1F) << 14) | ((pWaveParam->chromaCrQpOffset & 0x1F) << 19)
                 | (pWaveParam->transform8x8Enable << 29) | (pWaveParam->entropyCodingMode << 30);
        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_PPS_PARAM, regVal);
    }

    if (pOpenParam->enable_option & (1 << 1))
    {
        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_INTRA_PARAM,
                    (pWaveParam->intraQP << 3) | (pWaveParam->pframeQP << 9) | (pWaveParam->intraPeriod << 16));
    }

    if (pOpenParam->enable_option & (1 << 2))
    {
        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_RC_FRAME_RATE, pOpenParam->frameRateInfo);
    }

    if (pOpenParam->enable_option & (1 << 7))
    {
        VpuWriteReg(coreIdx, 0x1c8, pOpenParam->u32RealtimeFps);
    }

    if (pOpenParam->enable_option & (1 << 3))
    {
        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_SPS_PARAM, pWaveParam->profile);
    }

    if (pOpenParam->encodeVuiRbsp && (pOpenParam->enable_option & (1 << 5)))
    {
        VpuWriteReg(coreIdx, 0x188, pOpenParam->vuiRbspDataAddr);
        VpuWriteReg(coreIdx, 0x18c, pOpenParam->vuiRbspDataSize);
    }
    else
    {
        VpuWriteReg(coreIdx, 0x188, 0);
        VpuWriteReg(coreIdx, 0x18c, 0);
    }

    if (pOpenParam->enable_option & (1 << 4))
    {
        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_RC_WEIGHT_PARAM,
                    ((uint8)pOpenParam->s8IQpDelta) | ((pOpenParam->bitrateChangePosition & 0x7f) << 8)
                        | ((pOpenParam->u32MaxIPProp & 0xff) << 15) | ((pOpenParam->u32MinStillPercent & 0x7f) << 23)
                        | (pOpenParam->u8GradientLevel << 30));
        VpuWriteReg(coreIdx, 0x1bc, pOpenParam->u32MaxIFrmSize);
        VpuWriteReg(coreIdx, 0x1c0, pOpenParam->u32MaxPFrmSize);
        VpuWriteReg(coreIdx, 0x180, pOpenParam->u32IFrmSizeThr);
        VpuWriteReg(coreIdx, 0x1b8, pOpenParam->u32PFrmSizeThr);
    }

    if (pOpenParam->enable_option & (1 << 8))
    {
        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_RC_TARGET_RATE, pOpenParam->bitRate);
    }

    if (pOpenParam->enable_option & (1 << 9))
    {
        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_RC_PARAM,
                    (pOpenParam->rcEnable << 0)
                        | ((instance->codecMode == W_AVC_ENC ? pWaveParam->mbLevelRcEnable : pWaveParam->cuLevelRCEnable)
                           << 1)
                        | (pWaveParam->hvsQPEnable << 2) | (pWaveParam->hvsQpScale << 4)
                        | (pWaveParam->bitAllocMode << 8) | ((pOpenParam->rcMode & 0xf) << 9) | (pWaveParam->roiEnable << 13)
                        | ((pWaveParam->initialRcQp & 0x3F) << 14) | ((pOpenParam->vbvBufferSize / 10) << 20));
    }

    if (pOpenParam->enable_option & (1 << 10))
    {
        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_RC_MIN_MAX_QP,
                    (pWaveParam->minQpI << 0) | (pWaveParam->maxQpI << 6) | (pWaveParam->maxDeltaQp << 12)
                        | (pOpenParam->u32MotionSensitivity << 18) | (pOpenParam->u8MotionResponseLevel << 26));
        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_RC_INTER_MIN_MAX_QP,
                    (pWaveParam->minQpP << 0) | (pWaveParam->maxQpP << 6) | (pWaveParam->minQpB << 12)
                        | (pWaveParam->maxQpB << 18) | (pOpenParam->u8MdDownSpeedRatio << 24)
                        | (pOpenParam->u8StillBitrateCompensate << 28));
    }

    if (pOpenParam->enable_option & (1 << 11))
    {
        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_RC_BIT_RATIO_LAYER_0_3,
                    (pWaveParam->fixedBitRatio[0] << 0) | (pWaveParam->fixedBitRatio[1] << 8)
                        | (pWaveParam->fixedBitRatio[2] << 16) | (pWaveParam->fixedBitRatio[3] << 24));
        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_RC_BIT_RATIO_LAYER_4_7,
                    (pWaveParam->fixedBitRatio[4] << 0) | (pWaveParam->fixedBitRatio[5] << 8)
                        | (pWaveParam->fixedBitRatio[6] << 16) | (pWaveParam->fixedBitRatio[7] << 24));
    }

    if (pOpenParam->enable_option & (1 << 18))
    {
        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_RDO_PARAM,
                    (pWaveParam->rdoSkip << 2) | (pWaveParam->lambdaScalingEnable << 3)
                        | (pWaveParam->coefClearDisable << 4) | (pWaveParam->cuSizeMode << 5)
                        | (pWaveParam->intraNxNEnable << 8) | (pWaveParam->maxNumMerge << 18)
                        | (pWaveParam->customMDEnable << 20) | (pWaveParam->customLambdaEnable << 21));
    }

    if (pOpenParam->enable_option & (1 << 6))
    {
        if (instance->codecMode == W_AVC_ENC)
            VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_INTRA_REFRESH,
                        pWaveParam->intraMbRefreshArg << 16 | pWaveParam->intraMbRefreshMode);
        else
            VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_INTRA_REFRESH,
                        pWaveParam->intraRefreshArg << 16 | pWaveParam->intraRefreshMode);
    }

    if (pOpenParam->enable_option & (1 << 16))
    {
        if (instance->codecMode == W_HEVC_ENC)
            VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_INDEPENDENT_SLICE,
                        pWaveParam->independSliceModeArg << 16 | pWaveParam->independSliceMode);
        else if (instance->codecMode == W_AVC_ENC)
            VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_INDEPENDENT_SLICE,
                        pWaveParam->avcSliceArg << 16 | pWaveParam->avcSliceMode);
    }

    if (instance->codecMode == W_HEVC_ENC && (pOpenParam->enable_option & (1 << 17)))
    {
        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_DEPENDENT_SLICE,
                    pWaveParam->dependSliceModeArg << 16 | pWaveParam->dependSliceMode);
    }

    if (instance->codecMode == W_HEVC_ENC && (pOpenParam->enable_option & (1 << 19)))
    {
        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_NR_PARAM,
                    (pWaveParam->nrYEnable << 0) | (pWaveParam->nrCbEnable << 1) | (pWaveParam->nrCrEnable << 2)
                        | (pWaveParam->nrNoiseEstEnable << 3) | (pWaveParam->nrNoiseSigmaY << 4)
                        | (pWaveParam->nrNoiseSigmaCb << 12) | (pWaveParam->nrNoiseSigmaCr << 20));
        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_NR_WEIGHT,
                    (pWaveParam->nrIntraWeightY << 0) | (pWaveParam->nrIntraWeightCb << 5)
                        | (pWaveParam->nrIntraWeightCr << 10) | (pWaveParam->nrInterWeightY << 15)
                        | (pWaveParam->nrInterWeightCb << 20) | (pWaveParam->nrInterWeightCr << 25));
    }

    if (pOpenParam->enable_option & (1 << 20))
    {
        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_BG_PARAM,
                    (pWaveParam->bgThrDiff << 1) | (pWaveParam->bgThrMeanDiff << 10) | (pWaveParam->bgLambdaQp << 18)
                        | ((pWaveParam->bgDeltaQp & 0x1F) << 24)
                        | (instance->codecMode == W_AVC_ENC ? pWaveParam->s2fmeDisable << 29 : 0));
    }

    if (instance->codecMode == W_HEVC_ENC && (pOpenParam->enable_option & (1 << 21)))
    {
        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_CUSTOM_MD_PU04,
                    (pWaveParam->pu04DeltaRate & 0xFF) | ((pWaveParam->pu04IntraPlanarDeltaRate & 0xFF) << 8)
                        | ((pWaveParam->pu04IntraDcDeltaRate & 0xFF) << 16) | (pWaveParam->pu04IntraAngleDeltaRate << 24));
        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_CUSTOM_MD_PU32,
                    (pWaveParam->pu32DeltaRate & 0xFF) | ((pWaveParam->pu32IntraPlanarDeltaRate & 0xFF) << 8)
                        | ((pWaveParam->pu32IntraDcDeltaRate & 0xFF) << 16) | (pWaveParam->pu32IntraAngleDeltaRate << 24));
        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_CUSTOM_MD_CU08,
                    (pWaveParam->cu08IntraDeltaRate & 0xFF) | ((pWaveParam->cu08InterDeltaRate & 0xFF) << 8)
                        | ((pWaveParam->cu08MergeDeltaRate & 0xFF) << 16));
        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_CUSTOM_MD_CU16,
                    (pWaveParam->cu16IntraDeltaRate & 0xFF) | ((pWaveParam->cu16InterDeltaRate & 0xFF) << 8)
                        | ((pWaveParam->cu16MergeDeltaRate & 0xFF) << 16));
        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_CUSTOM_MD_CU32,
                    (pWaveParam->cu32IntraDeltaRate & 0xFF) | ((pWaveParam->cu32InterDeltaRate & 0xFF) << 8)
                        | ((pWaveParam->cu32MergeDeltaRate & 0xFF) << 16));
    }

    if (instance->codecMode == W_HEVC_ENC && (pOpenParam->enable_option & (1 << 22)))
    {
        VpuWriteReg(coreIdx, W5_CMD_ENC_SEQ_CUSTOM_LAMBDA_ADDR, pWaveParam->customLambdaAddr);
    }

    Wave5BitIssueCommand(instance, W5_ENC_SET_PARAM);
    if (codec3_wait_vpu_busy(coreIdx, __VPU_BUSY_TIMEOUT, W5_VPU_BUSY_STATUS) == -1)
    {
        if (instance->logEnFlag)
            codec3_log(coreIdx, W5_ENC_SET_PARAM, 2);
        UnlockCore(coreIdx);
        return RETCODE_VPU_RESPONSE_TIMEOUT;
    }

    regVal = VpuReadReg(coreIdx, W5_RET_QUEUE_STATUS);
    pEncInfo->instanceQueueCount = (regVal >> 16) & 0xff;
    pEncInfo->reportQueueCount = (regVal & 0xffff);

    if (VpuReadReg(coreIdx, W5_RET_SUCCESS) == FALSE)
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
                else
                    minVal = param->gopParam.picParam[i].pocOffset;
            }
        }
    }
    else if (param->gopPresetIdx == 1 || param->gopPresetIdx == 2 || param->gopPresetIdx == 3
             || param->gopPresetIdx == 6 || param->gopPresetIdx == 7)
        low_delay = 1;

    if (low_delay)
    {
        intra_period_gop_step_size = 1;
    }
    else
    {
        if (param->gopPresetIdx == 0)
        {
            intra_period_gop_step_size = param->gopParam.customGopSize;
        }
        else
        {
            intra_period_gop_step_size = presetGopSize[param->gopPresetIdx];
        }
    }

    if (pOpenInfo->bitstreamFormat == STD_HEVC)
    {
        if (!low_delay && (param->intraPeriod != 0) && (param->decodingRefreshType != 0)
            && (intra_period_gop_step_size != 0) && (param->intraPeriod % intra_period_gop_step_size) != 0)
        {
            VLOG_ERR("CFG FAIL : Not support intra period[%d] for the gop structure\n", param->intraPeriod);
            VLOG_ERR("RECOMMEND CONFIG PARAMETER : Intra period = %d\n",
                     intra_period_gop_step_size * (param->intraPeriod / intra_period_gop_step_size));
            ret = RETCODE_FAILURE;
        }
    }
    else if (pOpenInfo->bitstreamFormat == STD_SVAC)
    {
        if (!low_delay && (param->intraPeriod != 0) && (intra_period_gop_step_size != 0)
            && (param->intraPeriod % intra_period_gop_step_size) != 1)
        {
            VLOG_ERR("CFG FAIL : Not support intra period[%d] for the gop structure\n", param->intraPeriod);
            VLOG_ERR("RECOMMEND CONFIG PARAMETER : Intra period = %d\n",
                     intra_period_gop_step_size * (param->intraPeriod / intra_period_gop_step_size));
            ret = RETCODE_FAILURE;
        }
    }

    if (!low_delay && (param->intraPeriod != 0) && (intra_period_gop_step_size != 0)
        && ((param->intraPeriod % intra_period_gop_step_size) == 1) && param->decodingRefreshType == 0)
    {
        VLOG_ERR("CFG FAIL : Not support decoding refresh type[%d] for closed gop structure\n",
                 param->decodingRefreshType);
        VLOG_ERR("RECOMMEND CONFIG PARAMETER : Decoding refresh type = IDR\n");
        ret = RETCODE_FAILURE;
    }

    if (param->gopPresetIdx == 0)
    {
        for (i = 0; i < param->gopParam.customGopSize; i++)
        {
            if (param->gopParam.picParam[i].temporalId >= MAX_NUM_TEMPORAL_LAYER)
            {
                VLOG_ERR("CFG FAIL : temporalId %d exceeds MAX_NUM_TEMPORAL_LAYER\n",
                         param->gopParam.picParam[i].temporalId);
                VLOG_ERR(
                    "RECOMMEND CONFIG PARAMETER : Adjust temporal ID under MAX_NUM_TEMPORAL_LAYER(7) in GOP structure\n");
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
            VLOG_ERR(
                "CFG FAIL : Picture width and height must be aligned with 8 pixels when enable CU8x8 of cuSizeMode \n");
            VLOG_ERR("RECOMMEND CONFIG PARAMETER : cuSizeMode |= 0x1 (CU8x8)\n");
            ret = RETCODE_FAILURE;
        }
        else if (((param->cuSizeMode & 0x1) == 0) && ((param->cuSizeMode & 0x2) == 0)
                 && ((align_16_width_flag != 0) || (align_16_height_flag != 0)))
        {
            VLOG_ERR(
                "CFG FAIL : Picture width and height must be aligned with 16 pixels when enable CU16x16 of "
                "cuSizeMode\n");
            VLOG_ERR("RECOMMEND CONFIG PARAMETER : cuSizeMode |= 0x2 (CU16x16)\n");
            ret = RETCODE_FAILURE;
        }
        else if (((param->cuSizeMode & 0x1) == 0) && ((param->cuSizeMode & 0x2) == 0)
                 && ((param->cuSizeMode & 0x4) == 0) && ((align_32_width_flag != 0) || (align_32_height_flag != 0)))
        {
            VLOG_ERR(
                "CFG FAIL : Picture width and height must be aligned with 32 pixels when enable CU32x32 of "
                "cuSizeMode\n");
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
                VLOG_ERR(
                    "CFG FAIL : If WaveFrontSynchro(WPP) '1', the number of IndeSliceArg(ctb_num) must be multiple of "
                    "num_ctb_in_width\n");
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
            VLOG_ERR(
                "CFG FAIL : If independSliceMode & dependSliceMode is both '1' (multi-slice with ctu count), must be "
                "independSliceModeArg >= dependSliceModeArg\n");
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
        VLOG_ERR("CFG FAIL : conf_win_top : %d value is not available. The value should be equal to multiple of 2.\n",
                 param->confWinTop);
        ret = RETCODE_FAILURE;
    }

    if (param->confWinBot % 2)
    {
        VLOG_ERR("CFG FAIL : conf_win_bot : %d value is not available. The value should be equal to multiple of 2.\n",
                 param->confWinBot);
        ret = RETCODE_FAILURE;
    }

    if (param->confWinLeft % 2)
    {
        VLOG_ERR("CFG FAIL : conf_win_left : %d value is not available. The value should be equal to multiple of 2.\n",
                 param->confWinLeft);
        ret = RETCODE_FAILURE;
    }

    if (param->confWinRight % 2)
    {
        VLOG_ERR(
            "CFG FAIL : conf_win_right : %d value is not available. The value should be equal to multiple of 2.\n",
            param->confWinRight);
        ret = RETCODE_FAILURE;
    }

    if (param->cuSizeMode == 0)
    {
        VLOG_ERR("CFG FAIL :  EnCu8x8, EnCu16x16, and EnCu32x32 must be equal to 1 respectively.\n");
        ret = RETCODE_FAILURE;
    }

    if (param->losslessEnable && (param->nrYEnable || param->nrCbEnable || param->nrCrEnable))
    {
        VLOG_ERR(
            "CFG FAIL : LosslessCoding and NoiseReduction (EnNrY, EnNrCb, and EnNrCr) cannot be used "
            "simultaneously.\n");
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
        u8 u8IntraRefreshVaild;
        int32 num_ctu_row;
        int32 num_ctu_col;

        if (pOpenInfo->bitstreamFormat == STD_HEVC)
        {
            num_ctu_row = (pOpenInfo->picHeight + 63) / 64;
            num_ctu_col = (pOpenInfo->picWidth + 63) / 64;
        }
        else
        {
            num_ctu_row = (pOpenInfo->picHeight + 15) / 16;
            num_ctu_col = (pOpenInfo->picWidth + 15) / 16;
        }

        if (param->intraRefreshMode != 0)
        {
            u8IntraRefreshVaild = (param->intraRefreshArg > 0);
            switch (param->intraRefreshMode)
            {
                case 1:
                    if (param->intraRefreshArg > num_ctu_row)
                        u8IntraRefreshVaild = 0;
                    break;
                case 2:
                    if (param->intraRefreshArg > num_ctu_col)
                        u8IntraRefreshVaild = 0;
                    break;
                case 3:
                    if (param->intraRefreshArg > num_ctu_row * num_ctu_col)
                        u8IntraRefreshVaild = 0;
                    break;
                case 4:
                    if (param->intraRefreshArg > num_ctu_row * num_ctu_col || param->losslessEnable
                        || param->roiEnable)
                        u8IntraRefreshVaild = 0;
                    break;
                default:
                    break;
            }

            if (!u8IntraRefreshVaild)
            {
                VLOG_WARN(
                    "CFG fail:force off gdr. mode 0x%x, arg 0x%x, width 0x%x, height 0x%x, lossless 0x%x, roi 0x%x\n",
                    param->intraRefreshMode, param->intraRefreshArg, pOpenInfo->picWidth, pOpenInfo->picHeight,
                    param->losslessEnable, param->roiEnable);
                param->intraRefreshMode = 0;
                param->intraRefreshArg = 0;
            }
        }
    }

    if (pOpenInfo->u32SliceRowCount)
    {
        int i32SliceRowInBlock;
        int sliceArg;
        u32 u32MbsW, u32MbsH;

        if (pOpenInfo->bitstreamFormat == STD_AVC)
        {
            u32MbsW = (pOpenInfo->picWidth + 15) >> 4;
            u32MbsH = (pOpenInfo->picHeight + 15) >> 4;
            i32SliceRowInBlock = pOpenInfo->u32SliceRowCount;
        }
        else
        {
            u32MbsW = (pOpenInfo->picWidth + 63) >> 6;
            u32MbsH = (pOpenInfo->picHeight + 63) >> 6;
            i32SliceRowInBlock = (pOpenInfo->u32SliceRowCount + 1) >> 1;
        }

        if (i32SliceRowInBlock > u32MbsH)
        {
            VLOG_WARN("CFG fail:force off muti slice. sliceRow 0x%x, width 0x%x, height 0x%x\n",
                      pOpenInfo->u32SliceRowCount, pOpenInfo->picWidth, pOpenInfo->picHeight);
            pOpenInfo->u32SliceRowCount = 0;
            param->avcSliceMode = 0;
            param->avcSliceArg = 0;
            param->independSliceMode = 0;
            param->independSliceModeArg = 0;
        }
        else
        {
            sliceArg = i32SliceRowInBlock * u32MbsW;
            param->avcSliceArg = sliceArg;
            param->independSliceModeArg = sliceArg;
        }
    }

    return ret;
}

RetType CheckEncRcParamValid(EncOpenInfo *pOpenInfo)
{
    RetType ret = RETCODE_SUCCESS;
    EncWaveParam *param = &pOpenInfo->EncStdParam.waveParam;

    if (pOpenInfo->rcEnable == 1)
    {
        if ((param->minQpI > param->maxQpI) || (param->minQpP > param->maxQpP) || (param->minQpB > param->maxQpB))
        {
            VLOG_ERR("CFG FAIL : Not allowed MinQP > MaxQP\n");
            VLOG_ERR("RECOMMEND CONFIG PARAMETER : MinQP = MaxQP\n");
            ret = RETCODE_FAILURE;
        }

        if (pOpenInfo->bitRate
            <= pOpenInfo->frameRateInfoV2.frameRateInfoNum / (pOpenInfo->frameRateInfoV2.frameRateInfoDen + 1))
        {
            VLOG_ERR("CFG FAIL : Not allowed EncBitRate <= FrameRate\n");
            VLOG_ERR("RECOMMEND CONFIG PARAMETER : EncBitRate = FrameRate * 10000\n");
            ret = RETCODE_FAILURE;
        }
    }

    return ret;
}

RetType CheckEncCustomGopParamValid(EncOpenInfo *pOpenInfo)
{
    RetType ret = RETCODE_SUCCESS;
    CustomGopParam *gopParam;
    CustomGopPicParam *gopPicParam;
    CustomGopPicParam new_gop[MAX_GOP_NUM * 2 + 1];
    int32 curr_poc, i, ei, gi, gop_size;
    int32 enc_tid[MAX_GOP_NUM * 2 + 1];

    gopParam = &(pOpenInfo->EncStdParam.waveParam.gopParam);
    gop_size = gopParam->customGopSize;

    new_gop[0].pocOffset = 0;
    new_gop[0].temporalId = 0;
    new_gop[0].picType = PIC_TYPE_I;
    new_gop[0].numRefPicL0 = 0;
    enc_tid[0] = 0;

    for (i = 0; i < gop_size * 2; i++)
    {
        ei = i % gop_size;
        gi = i / gop_size;
        gopPicParam = &gopParam->picParam[ei];

        curr_poc = gi * gop_size + gopPicParam->pocOffset;
        new_gop[i + 1].pocOffset = curr_poc;
        new_gop[i + 1].temporalId = gopPicParam->temporalId;
        new_gop[i + 1].picType = gopPicParam->picType;
        new_gop[i + 1].refPocL0 = gopPicParam->refPocL0 + gi * gop_size;
        new_gop[i + 1].refPocL1 = gopPicParam->refPocL1 + gi * gop_size;
        new_gop[i + 1].numRefPicL0 = gopPicParam->numRefPicL0;
        enc_tid[i + 1] = -1;
    }

    for (i = 0; i < gop_size; i++)
    {
        gopPicParam = &gopParam->picParam[ei];

        if (gopPicParam->pocOffset <= 0)
        {
            VLOG_ERR("CFG FAIL : the POC of the %d-th picture must be greater then -1\n", i + 1);
            ret = RETCODE_FAILURE;
        }
        if (gopPicParam->pocOffset > gop_size)
        {
            VLOG_ERR("CFG FAIL : the POC of the %d-th picture must be less then GopSize + 1\n", i + 1);
            ret = RETCODE_FAILURE;
        }
        if (gopPicParam->temporalId < 0)
        {
            VLOG_ERR("CFG FAIL : the temporal_id of the %d-th picture must be greater than -1\n", i + 1);
            ret = RETCODE_FAILURE;
        }
    }

    for (ei = 1; ei < gop_size * 2 + 1; ei++)
    {
        CustomGopPicParam *cur_pic = &new_gop[ei];

        if (ei <= gop_size)
        {
            enc_tid[cur_pic->pocOffset] = cur_pic->temporalId;
            continue;
        }

        if (new_gop[ei].picType != PIC_TYPE_I)
        {
            int32 ref_poc = cur_pic->refPocL0;

            if (enc_tid[ref_poc] < 0)
            {
                VLOG_ERR(
                    "CFG FAIL : the 1st reference picture cannot be used as the reference of the picture (POC %d) in "
                    "encoding order\n",
                    cur_pic->pocOffset - gop_size);
                ret = RETCODE_FAILURE;
            }

            if (enc_tid[ref_poc] > cur_pic->temporalId)
            {
                VLOG_ERR("CFG FAIL : the temporal_id of the picture (POC %d) is wrong\n", cur_pic->pocOffset - gop_size);
                ret = RETCODE_FAILURE;
            }

            if (ref_poc >= cur_pic->pocOffset)
            {
                VLOG_ERR("CFG FAIL : the POC of the 1st reference picture of %d-th picture is wrong\n",
                         cur_pic->pocOffset - gop_size);
                ret = RETCODE_FAILURE;
            }
        }
        if (new_gop[ei].picType != PIC_TYPE_P)
        {
            int32 ref_poc = cur_pic->refPocL1;

            if (enc_tid[ref_poc] < 0)
            {
                VLOG_ERR(
                    "CFG FAIL : the 2nd reference picture cannot be used as the reference of the picture (POC %d) in "
                    "encoding order\n",
                    cur_pic->pocOffset - gop_size);
                ret = RETCODE_FAILURE;
            }

            if (enc_tid[ref_poc] > cur_pic->temporalId)
            {
                VLOG_ERR("CFG FAIL : the temporal_id of %d-th picture is wrong\n", cur_pic->pocOffset - gop_size);
                ret = RETCODE_FAILURE;
            }

            if (ref_poc == cur_pic->pocOffset)
            {
                VLOG_ERR("CFG FAIL : the POC of the 2nd reference picture of %d-th picture is wrong\n",
                         cur_pic->pocOffset - gop_size);
                ret = RETCODE_FAILURE;
            }
        }
        curr_poc = cur_pic->pocOffset;
        enc_tid[curr_poc] = cur_pic->temporalId;
    }

    return ret;
}

static RetType Wave5VpuQueryDebug(int32 coreIdx, QUERY_OPT opt)
{
    RetType ret = RETCODE_SUCCESS;

    VpuWriteReg(coreIdx, W5_QUERY_OPTION, opt);
    VpuWriteReg(coreIdx, W5_VPU_BUSY_STATUS, 1);
    VpuWriteReg(coreIdx, W5_CMD_INSTANCE_INFO, 0);
    VpuWriteReg(coreIdx, W5_VPU_BUSY_STATUS, 1);
    VpuWriteReg(coreIdx, W5_COMMAND, W5_QUERY);
    VpuWriteReg(coreIdx, W5_VPU_HOST_INT_REQ, 1);

    if (codec3_wait_vpu_busy(coreIdx, __VPU_BUSY_TIMEOUT, W5_VPU_BUSY_STATUS) == -1)
    {
        ret = RETCODE_VPU_RESPONSE_TIMEOUT;
    }
    else if (VpuReadReg(coreIdx, W5_RET_SUCCESS) == FALSE)
    {
        ret = RETCODE_FAILURE;
    }

    if (ret != RETCODE_SUCCESS)
        VLOG_ERR("%s:%d error ret=0x%x.\n", __FUNCTION__, 4164, ret);

    return ret;
}

RetType Wave5VpuFlush(int32 coreIdx)
{
    VLOG_MSG("%s:%d .\n", __FUNCTION__, 4171);
    Wave5VpuQueryDebug(coreIdx, QUERY_FLUSH_CACHE);

    return RETCODE_SUCCESS;
}

RetType Wave5VpuQueryStatus(int32 coreIdx)
{
    VLOG_MSG("%s:%d .\n", __FUNCTION__, 4179);
    Wave5VpuQueryDebug(coreIdx, QUERY_GET_VPU_STATUS);

    return RETCODE_SUCCESS;
}
