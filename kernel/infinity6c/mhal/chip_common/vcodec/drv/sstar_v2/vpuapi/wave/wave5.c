#include "cam_os_wrapper.h"
#include "cam_fs_wrapper.h"
#include "../../../common/inc/drv_venc_sys.h"
#include "../../../../hal/common/inc/mhve_def.h"
#include "../../../../hal/i6c/fwVPU_if.h"
#include "../../../../hal/i6c/mhve_ios.h"
#include "../../vdi/vdi.h"
#include "../vpuapi.h"
#include "../vpuapifunc.h"
#include "../product.h"
#include "../../inc/drv_codec40_common.h"
#include "wave5_regdefine.h"
#include "wave5.h"

#define VEN_ERR(fmt, args...) CamOsPrintf("[ven-e][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)
#define VEN_MSG(fmt, args...) CamOsPrintf("[ven-m][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)

#define W_HEVC_ENC 0x01
#define W_AVC_ENC 0x03
#define PRODUCT_ID_521 6
#define PRODUCT_ID_517 7
#define W5_INIT_VPU 0x0001
#define W5_WAKEUP_VPU 0x0002
#define W5_SLEEP_VPU 0x0004
#define W5_CREATE_INSTANCE 0x0008
#define W5_DESTROY_INSTANCE 0x0020
#define W5_SET_FB 0x0080
#define W5_ENC_PIC 0x0100
#define W5_ENC_SET_PARAM 0x0200
#define W5_QUERY 0x4000
#define W5_UPDATE_BS 0x8000
#define WAVE5_SYSERR_QUEUEING_FAIL 0x00000001
#define WAVE5_SYSERR_ACCESS_VIOLATION_HW 0x00000040
#define WAVE5_SYSERR_RESULT_NOT_READY 0x00000800
#define WAVE5_SYSERR_VPU_STILL_RUNNING 0x00001000
#define WAVE5_SYSERR_WATCHDOG_TIMEOUT 0x00020000
#define WAVE5_SYSERR_TEMP_SEC_BUF_OVERFLOW 0x00200000
#define WAVE5_SYSERR_ENC_VLC_BUF_FULL 0x00000100
#define WAVE5_SYSERR_INVALID_SFS_INSTANCE 0x00000002
#define W5_PO_CONF 0x0000
#define W5_VCPU_CUR_PC 0x0004
#define W5_VPU_VINT_REASON_USR 0x0030
#define W5_VPU_VINT_REASON_CLR 0x0034
#define W5_VPU_HOST_INT_REQ 0x0038
#define W5_VPU_VINT_CLEAR 0x003C
#define W5_VPU_VINT_ENABLE 0x0048
#define W5_VPU_RESET_REQ 0x0050
#define W5_VPU_RESET_STATUS 0x0054
#define W5_VPU_REMAP_CTRL 0x0060
#define W5_VPU_REMAP_VADDR 0x0064
#define W5_VPU_REMAP_PADDR 0x0068
#define W5_VPU_REMAP_CORE_START 0x006C
#define W5_VPU_BUSY_STATUS 0x0070
#define W5_VPU_RET_VPU_CONFIG0 0x0098
#define W5_VPU_RET_VPU_CONFIG1 0x009C
#define W5_CMD_REG_BASE 0x0100
#define W5_CMD_REG_END 0x0200
#define W5_COMMAND 0x0100
#define W5_QUERY_OPTION 0x0104
#define W5_SFB_OPTION 0x0104
#define W5_RET_SUCCESS 0x0108
#define W5_RET_FAIL_REASON 0x010C
#define W5_CMD_INSTANCE_INFO 0x0110
#define W5_RET_QUEUE_STATUS 0x01E0
#define W5_PRODUCT_NUMBER 0x1044
#define W5_GDI_BUS_CTRL 0x88F0
#define W5_GDI_BUS_STATUS 0x88F4
#define W5_BACKBONE_BUS_CTRL_VCORE0 0x8E10
#define W5_BACKBONE_BUS_STATUS_VCORE0 0x8E14
#define W5_BACKBONE_BUS_CTRL_VCORE1 0x9E10
#define W5_BACKBONE_BUS_STATUS_VCORE1 0x9E14
#define W5_BACKBONE_PROG_AXI_ID 0xFE0C
#define W5_COMBINED_BACKBONE_BUS_CTRL 0xFE10
#define W5_COMBINED_BACKBONE_BUS_STATUS 0xFE14
#define W5_ADDR_CODE_BASE 0x0110
#define W5_CODE_SIZE 0x0114
#define W5_CODE_PARAM 0x0118
#define W5_ADDR_TEMP_BASE 0x011C
#define W5_TEMP_SIZE 0x0120
#define W5_ADDR_SEC_AXI 0x0124
#define W5_SEC_AXI_SIZE 0x0128
#define W5_HW_OPTION 0x012C
#define W5_TIMEOUT_CNT 0x0130
#define W5_RET_FW_VERSION 0x0118
#define W5_RET_PRODUCT_NAME 0x011C
#define W5_RET_PRODUCT_VERSION 0x0120
#define W5_RET_STD_DEF0 0x0124
#define W5_RET_STD_DEF1 0x0128
#define W5_RET_CONF_FEATURE 0x012C
#define W5_RET_CONF_DATE 0x0130
#define W5_RET_CONF_REVISION 0x0134
#define W5_RET_CONF_TYPE 0x0138
#define W5_RET_CUSTOMER_ID 0x0140
#define W5_ADDR_WORK_BASE 0x0114
#define W5_WORK_SIZE 0x0118
#define W5_CMD_BS_PARAM 0x0124
#define W5_CMD_NUM_CQ_DEPTH_M1 0x013C
#define W5_BS_RD_PTR 0x0118
#define W5_BS_WR_PTR 0x011C
#define W5_BS_OPTION 0x0120
#define W5_COMMON_PIC_INFO 0x0118
#define W5_PIC_SIZE 0x011C
#define W5_SET_FB_NUM 0x0120
#define W5_ADDR_LUMA_BASE0 0x0134
#define W5_ADDR_CB_BASE0 0x0138
#define W5_ADDR_CR_BASE0 0x013C
#define W5_ADDR_FBC_Y_OFFSET0 0x013C
#define W5_ADDR_FBC_C_OFFSET0 0x0140
#define W5_ADDR_MV_COL0 0x01B4
#define W5_CMD_SET_FB_ADDR_TASK_BUF 0x01D4
#define W5_CMD_SET_FB_TASK_BUF_SIZE 0x01D8
#define W5_CMD_ENC_SEQ_SET_PARAM_OPTION 0x0104
#define W5_CMD_ENC_SEQ_SET_PARAM_ENABLE 0x0118
#define W5_CMD_ENC_SEQ_SRC_SIZE 0x011C
#define W5_CMD_ENC_SEQ_CUSTOM_MAP_ENDIAN 0x0120
#define W5_CMD_ENC_SEQ_SPS_PARAM 0x0124
#define W5_CMD_ENC_SEQ_PPS_PARAM 0x0128
#define W5_CMD_ENC_SEQ_GOP_PARAM 0x012C
#define W5_CMD_ENC_SEQ_INTRA_PARAM 0x0130
#define W5_CMD_ENC_SEQ_CONF_WIN_TOP_BOT 0x0134
#define W5_CMD_ENC_SEQ_CONF_WIN_LEFT_RIGHT 0x0138
#define W5_CMD_ENC_SEQ_RDO_PARAM 0x013C
#define W5_CMD_ENC_SEQ_INDEPENDENT_SLICE 0x0140
#define W5_CMD_ENC_SEQ_DEPENDENT_SLICE 0x0144
#define W5_CMD_ENC_SEQ_INTRA_REFRESH 0x0148
#define W5_CMD_ENC_SEQ_RC_FRAME_RATE 0x0150
#define W5_CMD_ENC_SEQ_RC_TARGET_RATE 0x0154
#define W5_CMD_ENC_SEQ_RC_PARAM 0x0158
#define W5_CMD_ENC_SEQ_RC_MIN_MAX_QP 0x015C
#define W5_CMD_ENC_SEQ_RC_BIT_RATIO_LAYER_0_3 0x0160
#define W5_CMD_ENC_SEQ_RC_BIT_RATIO_LAYER_4_7 0x0164
#define W5_CMD_ENC_SEQ_RC_INTER_MIN_MAX_QP 0x0168
#define W5_CMD_ENC_SEQ_RC_WEIGHT_PARAM 0x016C
#define W5_CMD_ENC_SEQ_ROT_PARAM 0x0170
#define W5_CMD_ENC_SEQ_NUM_UNITS_IN_TICK 0x0174
#define W5_CMD_ENC_SEQ_TIME_SCALE 0x0178
#define W5_CMD_ENC_SEQ_NUM_TICKS_POC_DIFF_ONE 0x017C
#define W5_CMD_ENC_SEQ_CUSTOM_MD_PU04 0x0184
#define W5_CMD_ENC_SEQ_CUSTOM_MD_PU08 0x0188
#define W5_CMD_ENC_SEQ_CUSTOM_MD_PU16 0x018C
#define W5_CMD_ENC_SEQ_CUSTOM_MD_PU32 0x0190
#define W5_CMD_ENC_SEQ_CUSTOM_MD_CU08 0x0194
#define W5_CMD_ENC_SEQ_CUSTOM_MD_CU16 0x0198
#define W5_CMD_ENC_SEQ_CUSTOM_MD_CU32 0x019C
#define W5_CMD_ENC_SEQ_NR_PARAM 0x01A0
#define W5_CMD_ENC_SEQ_NR_WEIGHT 0x01A4
#define W5_CMD_ENC_SEQ_BG_PARAM 0x01A8
#define W5_CMD_ENC_SEQ_CUSTOM_LAMBDA_ADDR 0x01AC
#define W5_CMD_ENC_SEQ_USER_SCALING_LIST_ADDR 0x01B0
#define W5_CMD_ENC_CUSTOM_GOP_PARAM 0x011C
#define W5_CMD_ENC_CUSTOM_GOP_PIC_PARAM_0 0x0120
#define W5_CMD_ENC_VCORE_INFO 0x0194
#define W5_CMD_ENC_BS_START_ADDR 0x0118
#define W5_CMD_ENC_BS_SIZE 0x011C
#define W5_CMD_ENC_PIC_USE_SEC_AXI 0x0124
#define W5_CMD_ENC_PIC_REPORT_PARAM 0x0128
#define W5_CMD_ENC_PIC_CUSTOM_MAP_OPTION_PARAM 0x0138
#define W5_CMD_ENC_PIC_CUSTOM_MAP_OPTION_ADDR 0x013C
#define W5_CMD_ENC_PIC_SRC_PIC_IDX 0x0144
#define W5_CMD_ENC_PIC_SRC_ADDR_Y 0x0148
#define W5_CMD_ENC_PIC_SRC_ADDR_U 0x014C
#define W5_CMD_ENC_PIC_SRC_ADDR_V 0x0150
#define W5_CMD_ENC_PIC_SRC_STRIDE 0x0154
#define W5_CMD_ENC_PIC_SRC_FORMAT 0x0158
#define W5_CMD_ENC_PIC_CODE_OPTION 0x0164
#define W5_CMD_ENC_PIC_PIC_PARAM 0x0168
#define W5_CMD_ENC_PIC_LONGTERM_PIC 0x016C
#define W5_CMD_ENC_PIC_WP_PIXEL_SIGMA_Y 0x0170
#define W5_CMD_ENC_PIC_WP_PIXEL_SIGMA_C 0x0174
#define W5_CMD_ENC_PIC_WP_PIXEL_MEAN_Y 0x0178
#define W5_CMD_ENC_PIC_WP_PIXEL_MEAN_C 0x017C
#define W5_CMD_ENC_PIC_PREFIX_SEI_NAL_ADDR 0x0180
#define W5_CMD_ENC_PIC_PREFIX_SEI_INFO 0x0184
#define W5_RET_ENC_NUM_REQUIRED_FB 0x011C
#define W5_RET_ENC_MIN_SRC_BUF_NUM 0x0120
#define W5_RET_ENC_PIC_TYPE 0x0124
#define W5_RET_ENC_PIC_POC 0x0128
#define W5_RET_ENC_PIC_IDX 0x012C
#define W5_RET_ENC_PIC_SLICE_NUM 0x0130
#define W5_RET_ENC_PIC_SKIP 0x0134
#define W5_RET_ENC_PIC_NUM_INTRA 0x0138
#define W5_RET_ENC_PIC_NUM_MERGE 0x013C
#define W5_RET_ENC_PIC_NUM_SKIP 0x0144
#define W5_RET_ENC_PIC_AVG_CTU_QP 0x0148
#define W5_RET_ENC_PIC_BYTE 0x014C
#define W5_RET_ENC_GOP_PIC_IDX 0x0150
#define W5_RET_ENC_USED_SRC_IDX 0x0154
#define W5_RET_ENC_PIC_NUM 0x0158
#define W5_RET_ENC_VCL_NUT 0x015C
#define W5_RET_ENC_PIC_DIST_LOW 0x0164
#define W5_RET_ENC_PIC_DIST_HIGH 0x0168
#define W5_RET_ENC_PIC_MAX_LATENCY_PICS 0x016C
#define W5_RET_ENC_SVC_LAYER 0x0170
#define W5_RET_ENC_SRC_BUF_FLAG 0x018C
#define W5_RET_VLC_BUF_SIZE 0x01B0
#define W5_RET_PARAM_BUF_SIZE 0x01B4
#define W5_RET_ENC_HOST_CMD_TICK 0x01B8
#define W5_RET_ENC_PREPARE_START_TICK 0x01BC
#define W5_RET_ENC_PREPARE_END_TICK 0x01C0
#define W5_RET_ENC_PROCESSING_START_TICK 0x01C4
#define W5_RET_ENC_PROCESSING_END_TICK 0x01C8
#define W5_RET_ENC_ENCODING_START_TICK 0x01CC
#define W5_RET_ENC_ENCODING_END_TICK 0x01D0
#define W5_RET_ENC_WARN_INFO 0x01D4
#define W5_RET_ENC_ERR_INFO 0x01D8
#define W5_RET_ENC_ENCODING_SUCCESS 0x01DC
#define W5_RET_ENC_RD_PTR 0x0114
#define W5_RET_ENC_WR_PTR 0x0118
#define W5_CMD_ENC_REASON_SEL 0x011C
#define W5_ENC_PIC_SUB_FRAME_SYNC_IF 0x0300
#define MAX_GOP_NUM 8
#define VPU_ALIGN4(_x) (((_x) + 0x03) & ~0x03)
#define VPU_ALIGN8(_x) (((_x) + 0x07) & ~0x07)
#define VPU_ALIGN16(_x) (((_x) + 0x0f) & ~0x0f)
#define VPU_ALIGN32(_x) (((_x) + 0x1f) & ~0x1f)
#define VPU_ALIGN64(_x) (((_x) + 0x3f) & ~0x3f)
#define VPU_ALIGN256(_x) (((_x) + 0xff) & ~0xff)
#define W5_CMD_ENC_SEQ_ME_RANGE     0x01C4
#define W5_CMD_ENC_SEQ_REALTIME_FPS 0x01C8
#define W5_CMD_ENC_SEQ_SRC_COMPRESS 0x014C
#define W5_CMD_BUF_RD_IDX           0x01F4
#define W5_CMD_BUF_WR_IDX           0x01F8

#define VPU_CMD_BUF_NUM    16
#define VPU_CMD_BUF_SIZE   0x100
#define VPU_DUMP_REG_SIZE  0x100
#define VPU_MAX_FB_PER_SET 7

#define FW_VERSION_OFFSET 0x1008
#define DRV_FW_VERSION    0x3931313132313332ULL

#define VPU_SLEEP_RETRY_CNT 100
#define VPU_WAKE_RETRY_CNT  5

#define VPU_WRITE_ADDR(core, addr, data) \
    DrvVcodecVdiWriteRegister(core, addr, (data)-DrvVcodecVdiGetBaseAddr(core))
#define VPU_WRITE_CMD_ADDR(core, addr, data) \
    DrvVcodecVdiWriteCmd(core, addr, (data)-DrvVcodecVdiGetBaseAddr(core))

#define VPU_FLUSH(pstDev, ptr, size)              \
    do                                            \
    {                                             \
        if ((pstDev)->stVencMmaCb.Flush)          \
            (pstDev)->stVencMmaCb.Flush(ptr, size); \
        else if ((pstDev)->stVdecMmaCb.Flush)     \
            (pstDev)->stVdecMmaCb.Flush(ptr, size); \
        else                                      \
            CamOsMemFlush(ptr, size);             \
    } while (0)

RetType DrvVcodecWave5VpuGetVersion(uint32 u32CoreIdx, uint32 *pu32VersionInfo, uint32 *pu32Revision);
RetType DrvVcodecWave5VpuSleepWake(uint32 u32CoreIdx, int s32SleepWake, const uint16 *pu16Code, uint32 u32Size,
                                   uint32 u32Reset);
RetType DrvVcodecWave5VpuEncGetRdWrPtrByDumpreg(CodecInst *pstInst, PhyAddr *pu64RdPtr, PhyAddr *pu64WrPtr,
                                                uint8 bGetFromDumpReg);
RetType DrvVcodecWave5VpuEncGetHeader(EncHandle pstEncHandle, EncHeaderParam *pstEncHeaderParam);
RetType DrvVcodecWave5VpuGetSrcBufFlag(CodecInst *pstInst, uint32 *pu32Flag);
RetType DrvVcodecWave5VpuFlush(uint32 u32InternalCodec3DevId);
RetType DrvVcodecWave5VpuQueryStatus(uint32 u32InternalCodec3DevId);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_WAVE5;

static uint8 _DrvVcodecWave5CheckCmdBufferValid(uint32 u32CoreIdx)
{
    codec3_info_t *pstCodec3Device = DrvVcodecVdiGetDeviceInfo(u32CoreIdx);
    uint32         u32RdPtr;
    uint32         u32NextWrPtr;

    u32RdPtr     = DrvVcodecVdiReadRegister(u32CoreIdx, W5_CMD_BUF_RD_IDX);
    u32NextWrPtr = pstCodec3Device->u8CmdBufferWrPtr + 1;
    if (u32NextWrPtr == VPU_CMD_BUF_NUM)
        u32NextWrPtr = 0;

    return (u32NextWrPtr != u32RdPtr) ? 1 : 0;
}

static void _DrvVcodecWave5UpdateCmdBufferWrPtr(uint32 u32CoreIdx)
{
    codec3_info_t *pstCodec3Device = DrvVcodecVdiGetDeviceInfo(u32CoreIdx);

    VPU_FLUSH(pstCodec3Device,
              pstCodec3Device->stCmdBuffer.pVirtAddr + pstCodec3Device->u8CmdBufferWrPtr * VPU_CMD_BUF_SIZE,
              VPU_CMD_BUF_SIZE);

    pstCodec3Device->u8CmdBufferWrPtr++;
    if (pstCodec3Device->u8CmdBufferWrPtr == VPU_CMD_BUF_NUM)
        pstCodec3Device->u8CmdBufferWrPtr = 0;

    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_BUF_WR_IDX, pstCodec3Device->u8CmdBufferWrPtr);
}

static uint32 _DrvVcodecWave5VpuReadDumpReg(CodecInst *pstInst, uint32 u32Offset)
{
    if (pstInst->isDecoder)
    {
        DecInfo *pstDecInfo = &pstInst->CodecInfo->decInfo;

        if (!pstDecInfo || !pstDecInfo->vbDumpReg.pVirtAddr)
        {
            VEN_ERR("%s:%d %d-%d pstDecInfo=%p vbDumpReg.pVirtAddr is null.\n", __FUNCTION__, 95, pstInst->coreIdx,
                    pstInst->instIndex, pstDecInfo);
            return 0;
        }

        return *(uint32 *)(pstDecInfo->vbDumpReg.pVirtAddr + (u32Offset - W5_CMD_REG_BASE)
                           + (pstDecInfo->stEnqueTask.au32FireIdx[0] % 3) * VPU_DUMP_REG_SIZE);
    }
    else
    {
        EncInfo *pstEncInfo = &pstInst->CodecInfo->encInfo;

        if (!pstEncInfo || !pstEncInfo->vbDumpReg.pVirtAddr)
        {
            VEN_ERR("%s:%d %d-%d pstEncInfo=%p vbDumpReg.pVirtAddr is null.\n", __FUNCTION__, 109, pstInst->coreIdx,
                    pstInst->instIndex, pstEncInfo);
            return 0;
        }

        return *(uint32 *)(pstEncInfo->vbDumpReg.pVirtAddr + (u32Offset - W5_CMD_REG_BASE));
    }
}

int32 DrvVcodecWave5VpuGetProductId(uint32 u32CoreIdx);
void  DrvVcodecWave5BitIssueCommand(CodecInst *pstInst, uint32 u32Cmd);

static inline RetType _DrvVcodecWave5SetupProperties(uint32 u32CoreIdx)
{
    VpuAttr *pstAttr = &g_stVpuCoreAttributes[u32CoreIdx];
    uint32   u32RegVal;
    uint8 *  pu8Str;
    RetType  eRet = RETCODE_SUCCESS;

    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_QUERY_OPTION, GET_VPU_INFO);
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_VPU_BUSY_STATUS, 1);
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_COMMAND, W5_QUERY);
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_VPU_HOST_INT_REQ, 1);
    if (DrvVcodecVdiWaitVpuBusy(u32CoreIdx, g_u32VpuBusyTimeout, W5_VPU_BUSY_STATUS) == -1)
        return RETCODE_VPU_RESPONSE_TIMEOUT;

    if (DrvVcodecVdiReadRegister(u32CoreIdx, W5_RET_SUCCESS) == 0)
    {
        eRet = RETCODE_QUERY_FAILURE;
    }
    else
    {
        u32RegVal               = DrvVcodecVdiReadRegister(u32CoreIdx, W5_RET_PRODUCT_NAME);
        pu8Str                  = (uint8 *)&u32RegVal;
        pstAttr->productName[0] = pu8Str[3];
        pstAttr->productName[1] = pu8Str[2];
        pstAttr->productName[2] = pu8Str[1];
        pstAttr->productName[3] = pu8Str[0];
        pstAttr->productName[4] = 0;

        pstAttr->productId       = DrvVcodecWave5VpuGetProductId(u32CoreIdx);
        pstAttr->productVersion  = DrvVcodecVdiReadRegister(u32CoreIdx, W5_RET_PRODUCT_VERSION);
        pstAttr->fwVersion       = DrvVcodecVdiReadRegister(u32CoreIdx, W5_RET_FW_VERSION);
        pstAttr->customerId      = DrvVcodecVdiReadRegister(u32CoreIdx, W5_RET_CUSTOMER_ID);
        pstAttr->hwConfigDef0    = DrvVcodecVdiReadRegister(u32CoreIdx, W5_RET_STD_DEF0);
        pstAttr->hwConfigDef1    = DrvVcodecVdiReadRegister(u32CoreIdx, W5_RET_STD_DEF1);
        pstAttr->hwConfigFeature = DrvVcodecVdiReadRegister(u32CoreIdx, W5_RET_CONF_FEATURE);
        pstAttr->hwConfigDate    = DrvVcodecVdiReadRegister(u32CoreIdx, W5_RET_CONF_DATE);
        pstAttr->hwConfigRev     = DrvVcodecVdiReadRegister(u32CoreIdx, W5_RET_CONF_REVISION);
        pstAttr->hwConfigType    = DrvVcodecVdiReadRegister(u32CoreIdx, W5_RET_CONF_TYPE);

        pstAttr->supportHEVC10bitEnc = (pstAttr->hwConfigFeature >> 3) & 1;
        if (pstAttr->hwConfigRev > 167455)
            pstAttr->supportAVC10bitEnc = (pstAttr->hwConfigFeature >> 11) & 1;
        else
            pstAttr->supportAVC10bitEnc = pstAttr->supportHEVC10bitEnc;

        pstAttr->supportGDIHW    = 1;
        pstAttr->supportDecoders = (1 << STD_HEVC);
        pstAttr->supportEncoders = 0;
        if (pstAttr->productId == PRODUCT_ID_521)
        {
            pstAttr->supportDecoders |= (1 << STD_AVC);
            pstAttr->supportEncoders = (1 << STD_HEVC) | (1 << STD_AVC);
            pstAttr->supportBackbone = 1;
        }
        if (pstAttr->productId == PRODUCT_ID_517)
        {
            pstAttr->supportDecoders |= (1 << STD_AVC);
            if ((pstAttr->hwConfigDef0 >> 16) & 1)
                pstAttr->supportBackbone = 1;
        }

        pstAttr->supportFBCBWOptimization = (pstAttr->hwConfigDef1 >> 15) & 1;
        pstAttr->supportDualCore          = (pstAttr->hwConfigDef1 >> 26) & 1;
        pstAttr->support2AlignScaler      = (pstAttr->hwConfigDef0 >> 23) & 1;
        pstAttr->supportNewTimer          = (pstAttr->hwConfigDef1 >> 27) & 1;
        pstAttr->supportCommandQueue      = 1;
        pstAttr->supportWTL               = 1;
        pstAttr->support128bitBus         = 1;
        pstAttr->supportThumbnailMode     = 1;
        pstAttr->supportEndianMask        = 0xffff000f;
        pstAttr->maxNumVcores             = 1;
        pstAttr->supportTiled2Linear      = 0;
        pstAttr->supportMapTypes          = 0;
        pstAttr->supportBitstreamMode     = 5;
        pstAttr->framebufferCacheType     = 0;
        pstAttr->bitstreamBufferMargin    = 0;
        pstAttr->numberOfMemProtectRgns   = 10;
    }

    return eRet;
}

static RetType _DrvVcodecWave5VpuInitCommonRegs(uint32 u32CoreIdx)
{
    codec3_info_t *pstCodec3Device = DrvVcodecVdiGetDeviceInfo(u32CoreIdx);
    vpuBuffer_t    stVpuSram;
    uint32         u32VlcSize;
    uint32         u32CinfoSize;
    uint32         u32RemapSize;
    uint32         u32HwOption = 0;

    u32VlcSize   = DrvVcodecVdiGetVlcSize(pstCodec3Device->stVencMaxSupportRes.s32Width,
                                        pstCodec3Device->stVencMaxSupportRes.s32Height,
                                        pstCodec3Device->stVencHwRingBlockOpt.s32SkipVlcEn);
    u32CinfoSize = DrvVcodecVdiGetCinfoSize(pstCodec3Device->stVencMaxSupportRes.s32Width,
                                            pstCodec3Device->stVencMaxSupportRes.s32Height,
                                            pstCodec3Device->stVencHwRingBlockOpt.s32SkipVlcEn);
    DrvVcodecVdiWriteRegister(u32CoreIdx, 0x134, u32VlcSize);
    DrvVcodecVdiWriteRegister(u32CoreIdx, 0x138, u32CinfoSize);
    VPU_WRITE_ADDR(u32CoreIdx, 0x158, pstCodec3Device->stVpuVlcCinfoMemory.u64PhysAddr);
    DrvVcodecVdiWriteRegister(u32CoreIdx, 0x15c, pstCodec3Device->stVpuVlcCinfoMemory.size);
    DrvVcodecVdiWriteRegister(u32CoreIdx, 0x13c,
                              ((pstCodec3Device->stVencHwRingBlockOpt.s32SkipVlcEn & 1) << 4)
                                  | ((pstCodec3Device->stVencHwRingBlockOpt.s32CinfoRingEn & 1) << 3)
                                  | ((pstCodec3Device->stVencHwRingBlockOpt.s32CinfoBlockEn & 1) << 2)
                                  | ((pstCodec3Device->stVencHwRingBlockOpt.s32VlcRingEn & 1) << 1)
                                  | (pstCodec3Device->stVencHwRingBlockOpt.s32VlcBlockEn & 1));

    u32RemapSize = (pstCodec3Device->stVpuCodeMemory.size >> 12) & 0x1ff;
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_VPU_REMAP_CTRL, 0x80000000 | (1 << 11) | u32RemapSize);
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_VPU_REMAP_VADDR, 0);
    VPU_WRITE_ADDR(u32CoreIdx, W5_VPU_REMAP_PADDR, pstCodec3Device->stVpuCodeMemory.u64PhysAddr);
    VPU_WRITE_ADDR(u32CoreIdx, W5_ADDR_CODE_BASE, pstCodec3Device->stVpuCodeMemory.u64PhysAddr);
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CODE_SIZE, pstCodec3Device->stVpuCodeMemory.size);
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CODE_PARAM, 0);
    VPU_WRITE_ADDR(u32CoreIdx, W5_ADDR_TEMP_BASE, pstCodec3Device->stVpuTempMemory.u64PhysAddr);
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_TEMP_SIZE, pstCodec3Device->stVpuTempMemory.size);
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_TIMEOUT_CNT, 0xffff);

    DrvVcodecVdiWriteRegister(u32CoreIdx, 0x164, pstCodec3Device->eChipId);
    DrvVcodecVdiWriteRegister(u32CoreIdx, 0x168, pstCodec3Device->coreIdx);
    DrvVcodecVdiWriteRegister(u32CoreIdx, 0x174, 0);
    VPU_WRITE_ADDR(u32CoreIdx, 0x16c, pstCodec3Device->stCmdBuffer.u64PhysAddr);
    DrvVcodecVdiWriteRegister(u32CoreIdx, 0x170, pstCodec3Device->stCmdBuffer.size);
    DrvVcodecVdiWriteRegister(u32CoreIdx, 0x178, 0x168b);

    if (pstCodec3Device->u32VencHwUartEnable)
    {
        uint32 u32Baudrate = 115200;
        uint32 u32Bclk     = pstCodec3Device->u32VencClock2ndpu / 1000000;

        u32HwOption = (((u32Bclk * 125000 + u32Baudrate) * 8) / (u32Baudrate * 16)) << 16;
    }
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_HW_OPTION, u32HwOption);

    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_VPU_VINT_ENABLE, 0xbd40);

    if (DrvVcodecVdiGetSramMemory(u32CoreIdx, &stVpuSram) < 0)
        return RETCODE_INSUFFICIENT_RESOURCE;

    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_ADDR_SEC_AXI, stVpuSram.u64PhysAddr);
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_SEC_AXI_SIZE, stVpuSram.size);

    return RETCODE_SUCCESS;
}

static RetType _DrvVcodecWave5SendQuery(CodecInst *pstInst, QUERY_OPT eQueryOpt)
{
    DrvVcodecVdiWriteRegister(pstInst->coreIdx, W5_QUERY_OPTION, eQueryOpt);
    DrvVcodecVdiWriteRegister(pstInst->coreIdx, W5_VPU_BUSY_STATUS, 1);
    DrvVcodecWave5BitIssueCommand(pstInst, W5_QUERY);
    if (DrvVcodecVdiWaitVpuBusy(pstInst->coreIdx, g_u32VpuBusyTimeout, W5_VPU_BUSY_STATUS) == -1)
        return RETCODE_VPU_RESPONSE_TIMEOUT;

    if (DrvVcodecVdiReadRegister(pstInst->coreIdx, W5_RET_SUCCESS) == 0)
        return RETCODE_FAILURE;

    return RETCODE_SUCCESS;
}

static RetType _DrvVcodecWave5VpuQueryDebug(uint32 u32InternalCodec3DevId, QUERY_OPT eOpt)
{
    RetType eRet = RETCODE_SUCCESS;

    DrvVcodecVdiWriteRegister(u32InternalCodec3DevId, W5_QUERY_OPTION, eOpt);
    DrvVcodecVdiWriteRegister(u32InternalCodec3DevId, W5_VPU_BUSY_STATUS, 1);
    DrvVcodecVdiWriteRegister(u32InternalCodec3DevId, W5_CMD_INSTANCE_INFO, 0);
    DrvVcodecVdiWriteRegister(u32InternalCodec3DevId, W5_VPU_BUSY_STATUS, 1);
    DrvVcodecVdiWriteRegister(u32InternalCodec3DevId, W5_COMMAND, W5_QUERY);
    DrvVcodecVdiWriteRegister(u32InternalCodec3DevId, W5_VPU_HOST_INT_REQ, 1);
    if (DrvVcodecVdiWaitVpuBusy(u32InternalCodec3DevId, g_u32VpuBusyTimeout, W5_VPU_BUSY_STATUS) == -1)
    {
        eRet = RETCODE_VPU_RESPONSE_TIMEOUT;
        goto _query_fail;
    }

    if (DrvVcodecVdiReadRegister(u32InternalCodec3DevId, W5_RET_SUCCESS) == 0)
    {
        eRet = RETCODE_FAILURE;
        goto _query_fail;
    }

    return RETCODE_SUCCESS;

_query_fail:
    VEN_ERR("%s:%d error eRet=0x%x.\n", __FUNCTION__, 487, eRet);
    return eRet;
}

static inline uint64 _DrvVcodecWave5ExtractFwVersionNum(uint64 u64Ver)
{
    uint64 u64VerTemp  = u64Ver & 0x0F0F0F0F0F0F0F0FULL;
    uint64 u64VerTemp2 = ~u64VerTemp;
    uint64 u64Num      = 0;

    do
    {
        u64Num = (u64Num << 4) | (u64VerTemp & 0xf);
        u64VerTemp >>= 8;
        u64VerTemp2 >>= 8;
    } while (u64VerTemp | u64VerTemp2);

    return u64Num;
}

static inline RetType _DrvVcodecWave5FwVersionCheck(uint32 u32CoreIdx)
{
    codec3_info_t *pstCodec3Device = DrvVcodecVdiGetDeviceInfo(u32CoreIdx);
    uint64         u64DrvVer       = DRV_FW_VERSION;
    uint64         u64FwVer;

    if (!pstCodec3Device->stVpuCodeMemory.pVirtAddr)
    {
        VEN_ERR("%s:%d fw virtual addr is NULL\n", __FUNCTION__, 535);
        return RETCODE_ERROR_FW_FATAL;
    }

    u64FwVer = *(uint64 *)(pstCodec3Device->stVpuCodeMemory.pVirtAddr + FW_VERSION_OFFSET);
    if (u64FwVer != u64DrvVer)
    {
        VEN_ERR(
            "fw ver:%llx mismatch driver:%llx, pls check fwVPU_if.h and chagall.bin/chagall.h in folder "
            "mhal/chip_commom/vcodec/hal/xxx/\n",
            _DrvVcodecWave5ExtractFwVersionNum(u64FwVer), _DrvVcodecWave5ExtractFwVersionNum(u64DrvVer));
        return RETCODE_ERROR_FW_FATAL;
    }

    pstCodec3Device->u64FwVer = _DrvVcodecWave5ExtractFwVersionNum(u64DrvVer);

    return RETCODE_SUCCESS;
}

static uint32 DrvVcodecWave5VpuReadRegV2(CodecInst *pstInst, uint32 u32Offset, uint8 bGetFromDumpReg)
{
    if (bGetFromDumpReg)
        return _DrvVcodecWave5VpuReadDumpReg(pstInst, u32Offset);

    return DrvVcodecVdiReadRegister(pstInst->coreIdx, u32Offset);
}

uint32 DrvVcodecWave5VpuIsInit(uint32 u32CoreIdx)
{
    return DrvVcodecVdiReadRegister(u32CoreIdx, W5_VCPU_CUR_PC);
}

inline int32 DrvVcodecWave5VpuGetProductId(uint32 u32CoreIdx)
{
    return PRODUCT_ID_521;
}

inline void DrvVcodecWave5BitIssueCommand(CodecInst *pstInst, uint32 u32Cmd)
{
    uint32 u32InstIdx;
    uint32 u32CodecMode;
    uint32 u32CoreIdx;

    if (!pstInst)
        return;

    u32InstIdx   = pstInst->instIndex;
    u32CodecMode = pstInst->codecMode;
    u32CoreIdx   = pstInst->coreIdx;

    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_INSTANCE_INFO, (u32CodecMode << 16) | (u32InstIdx & 0xffff));
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_VPU_BUSY_STATUS, 1);
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_COMMAND, u32Cmd);
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_VPU_HOST_INT_REQ, 1);
}

RetType DrvVcodecWave5VpuEncGiveCommand(CodecInst *pstInst, CodecCommand eCmd, void *pParam)
{
    EncSubFrameSyncState *pstSyncState;
    RetType               eRet = RETCODE_SUCCESS;

    switch (eCmd)
    {
        case ENC_SET_SUB_FRAME_SYNC:
            if (pstInst->productId != PRODUCT_ID_521)
                return RETCODE_UNKNOW_COMMAND;
            pstSyncState = (EncSubFrameSyncState *)pParam;
            if (!pstSyncState)
                return RETCODE_UNKNOW_PARAM;
            DrvVcodecVdiWriteRegister(pstInst->coreIdx, W5_ENC_PIC_SUB_FRAME_SYNC_IF,
                                      (pstSyncState->ipuCurFrameIndex << 2) | ((pstSyncState->ipuNewFrame & 1) << 1)
                                          | (pstSyncState->ipuEndOfRow & 1));
            break;
        default:
            eRet = RETCODE_NOT_SUPPORTED_FEATURE;
            break;
    }

    return eRet;
}

RetType DrvVcodecWave5VpuGetVersion(uint32 u32CoreIdx, uint32 *pu32VersionInfo, uint32 *pu32Revision)
{
    uint32 u32RegVal;

    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_QUERY_OPTION, GET_VPU_INFO);
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_VPU_BUSY_STATUS, 1);
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_COMMAND, W5_QUERY);
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_VPU_HOST_INT_REQ, 1);
    if (DrvVcodecVdiWaitVpuBusy(u32CoreIdx, g_u32VpuBusyTimeout, W5_VPU_BUSY_STATUS) == -1)
    {
        VEN_ERR("Wave5VpuGetVersion timeout\n");
        return RETCODE_VPU_RESPONSE_TIMEOUT;
    }

    if (DrvVcodecVdiReadRegister(u32CoreIdx, W5_RET_SUCCESS) == 0)
    {
        VEN_ERR("Wave5VpuGetVersion false\n");
        return RETCODE_QUERY_FAILURE;
    }

    u32RegVal = DrvVcodecVdiReadRegister(u32CoreIdx, W5_RET_FW_VERSION);
    if (pu32VersionInfo)
        *pu32VersionInfo = 0;
    if (pu32Revision)
        *pu32Revision = u32RegVal;

    return RETCODE_SUCCESS;
}

RetType DrvVcodecWave5VpuInit(uint32 u32CoreIdx, void *pFirmware, uint32 u32Size)
{
    codec3_info_t *pstCodec3Device = DrvVcodecVdiGetDeviceInfo(u32CoreIdx);
    uint32         i;
    uint32         u32RegVal;
    uint32         u32ReasonCode;
    RetType        eRet;

    if (pstCodec3Device->stVpuCodeMemory.size < u32Size * 2)
    {
        VEN_ERR("stVpuCodeMemory.size=0x%x, size=0x%x.\n", pstCodec3Device->stVpuCodeMemory.size, u32Size);
        return RETCODE_INSUFFICIENT_RESOURCE;
    }

    if (CamFsRead(pFirmware, pstCodec3Device->stVpuCodeMemory.pVirtAddr, u32Size * 2) != u32Size * 2)
    {
        VEN_ERR("read fw bin failed.\n");
        return RETCODE_ERROR_FW_FATAL;
    }

    VPU_FLUSH(pstCodec3Device, pstCodec3Device->stVpuCodeMemory.pVirtAddr, pstCodec3Device->stVpuCodeMemory.size);

    eRet = _DrvVcodecWave5FwVersionCheck(u32CoreIdx);
    if (eRet != RETCODE_SUCCESS)
        return eRet;

    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_PO_CONF, 0);
    for (i = W5_CMD_REG_BASE; i < W5_CMD_REG_END; i += 4)
        DrvVcodecVdiWriteRegister(u32CoreIdx, i, 0);

    if (_DrvVcodecWave5VpuInitCommonRegs(u32CoreIdx) != RETCODE_SUCCESS)
        return RETCODE_INSUFFICIENT_RESOURCE;

    VPU_WRITE_ADDR(u32CoreIdx, 0x148, pstCodec3Device->stRamlogVdb.u64PhysAddr);
    DrvVcodecVdiWriteRegister(u32CoreIdx, 0x14c, pstCodec3Device->stRamlogVdb.size);
    VPU_WRITE_ADDR(u32CoreIdx, 0x150, pstCodec3Device->stDevShmVdb.u64PhysAddr);
    DrvVcodecVdiWriteRegister(u32CoreIdx, 0x160, pstCodec3Device->u32VencClock2ndpu / 100000);
    DrvVcodecVdiWriteRegister(u32CoreIdx, 0x140, 0);
    DrvVcodecVdiWriteRegister(u32CoreIdx, 0x154, 0);
    DrvVcodecVdiWriteRegister(u32CoreIdx, 0x144, 0);

    u32RegVal = DrvVcodecVdiReadRegister(u32CoreIdx, W5_VPU_RET_VPU_CONFIG0);
    if ((u32RegVal >> 16) & 1)
        DrvVcodecVdiFioWriteRegister(u32CoreIdx, W5_BACKBONE_PROG_AXI_ID, 0);

    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_VPU_BUSY_STATUS, 1);
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_COMMAND, W5_INIT_VPU);
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_VPU_REMAP_CORE_START, 1);
    if (DrvVcodecVdiWaitVpuBusy(u32CoreIdx, g_u32VpuBusyTimeout, W5_VPU_BUSY_STATUS) == -1)
    {
        VEN_ERR("VPU init(W5_VPU_REMAP_CORE_START) timeout\n");
        return RETCODE_VPU_RESPONSE_TIMEOUT;
    }

    u32RegVal = DrvVcodecVdiReadRegister(u32CoreIdx, W5_RET_SUCCESS);
    if (u32RegVal == 0)
    {
        u32ReasonCode = DrvVcodecVdiReadRegister(u32CoreIdx, W5_RET_FAIL_REASON);
        VEN_ERR("VPU init(W5_RET_SUCCESS) failed(%d) REASON CODE(%08x)\n", u32RegVal, u32ReasonCode);
        return RETCODE_FAILURE;
    }

    return _DrvVcodecWave5SetupProperties(u32CoreIdx);
}

RetType DrvVcodecWave5VpuSleepWake(uint32 u32CoreIdx, int s32SleepWake, const uint16 *pu16Code, uint32 u32Size,
                                   uint32 u32Reset)
{
    codec3_info_t *pstCodec3Device = DrvVcodecVdiGetDeviceInfo(u32CoreIdx);

    if (s32SleepWake == 1)
    {
        if (DrvVcodecVdiWaitVpuBusy(u32CoreIdx, g_u32VpuBusyTimeout, W5_VPU_BUSY_STATUS) == -1)
            return RETCODE_VPU_RESPONSE_TIMEOUT;

        DrvVcodecVdiWriteRegister(u32CoreIdx, W5_VPU_BUSY_STATUS, 1);
        DrvVcodecVdiWriteRegister(u32CoreIdx, W5_COMMAND, W5_SLEEP_VPU);
        DrvVcodecVdiWriteRegister(u32CoreIdx, W5_VPU_HOST_INT_REQ, 1);
        if (DrvVcodecVdiWaitVpuBusy(u32CoreIdx, g_u32VpuBusyTimeout, W5_VPU_BUSY_STATUS) == -1)
            return RETCODE_VPU_RESPONSE_TIMEOUT;

        if (DrvVcodecVdiReadRegister(u32CoreIdx, W5_RET_SUCCESS) == 0)
            return RETCODE_FAILURE;
    }
    else
    {
        if (pstCodec3Device->stVpuCodeMemory.size < u32Size * 2)
            return RETCODE_INSUFFICIENT_RESOURCE;

        DrvVcodecVdiWriteRegister(u32CoreIdx, W5_PO_CONF, 0);
        DrvVcodecVdiWriteRegister(u32CoreIdx, W5_VPU_RESET_REQ, 0x0fffffff);
        if (DrvVcodecVdiWaitVpuBusy(u32CoreIdx, g_u32VpuBusyTimeout, W5_VPU_RESET_STATUS) == -1)
        {
            DrvVcodecVdiWriteRegister(u32CoreIdx, W5_VPU_RESET_REQ, 0);
            return RETCODE_VPU_RESPONSE_TIMEOUT;
        }
        DrvVcodecVdiWriteRegister(u32CoreIdx, W5_VPU_RESET_REQ, 0);

        if (_DrvVcodecWave5VpuInitCommonRegs(u32CoreIdx) != RETCODE_SUCCESS)
            return RETCODE_INSUFFICIENT_RESOURCE;

        DrvVcodecVdiFioWriteRegister(u32CoreIdx, W5_BACKBONE_PROG_AXI_ID, 0);
        DrvVcodecVdiWriteRegister(u32CoreIdx, W5_VPU_VINT_REASON_CLR, 0xffff);
        DrvVcodecVdiWriteRegister(u32CoreIdx, W5_VPU_VINT_REASON_USR, 0);
        DrvVcodecVdiWriteRegister(u32CoreIdx, W5_VPU_VINT_CLEAR, 1);
        DrvVcodecVdiWriteRegister(u32CoreIdx, W5_VPU_BUSY_STATUS, 1);
        DrvVcodecVdiWriteRegister(u32CoreIdx, W5_COMMAND, W5_WAKEUP_VPU);
        DrvVcodecVdiWriteRegister(u32CoreIdx, W5_VPU_REMAP_CORE_START, 1);
        if (DrvVcodecVdiWaitVpuBusy(u32CoreIdx, g_u32VpuBusyTimeout, W5_VPU_BUSY_STATUS) == -1)
            return RETCODE_VPU_RESPONSE_TIMEOUT;

        if (DrvVcodecVdiReadRegister(u32CoreIdx, W5_RET_SUCCESS) == 0)
            return RETCODE_FAILURE;
    }

    return RETCODE_SUCCESS;
}

RetType DrvVcodecWave5VpuReset(uint32 u32CoreIdx, ModeOfSWReset eResetMode)
{
    RetType eRet = RETCODE_SUCCESS;
    int32   s32Retry;

    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_VPU_BUSY_STATUS, 0);
    if ((DrvVcodecVdiReadRegister(u32CoreIdx, W5_VPU_RET_VPU_CONFIG0) >> 16) & 1)
        g_stVpuCoreAttributes[u32CoreIdx].supportBackbone = 1;
    if ((DrvVcodecVdiReadRegister(u32CoreIdx, W5_VPU_RET_VPU_CONFIG1) >> 26) & 1)
        g_stVpuCoreAttributes[u32CoreIdx].supportDualCore = 1;

    if (eResetMode == SW_RESET_SAFETY)
    {
        s32Retry = VPU_SLEEP_RETRY_CNT;
        while ((eRet = DrvVcodecWave5VpuSleepWake(u32CoreIdx, 1, NULL, 0, 1)) != RETCODE_SUCCESS)
        {
            if (--s32Retry == 0)
            {
                VEN_ERR("sleep time out\n");
                return eRet;
            }
            CamOsMsDelay(10);
        }
    }

    if (g_stVpuCoreAttributes[u32CoreIdx].supportBackbone == 1)
    {
        if (g_stVpuCoreAttributes[u32CoreIdx].supportDualCore == 1)
        {
            DrvVcodecVdiFioWriteRegister(u32CoreIdx, W5_BACKBONE_BUS_CTRL_VCORE0, 7);
            if (DrvVcodecVdiWaitBusBusy(u32CoreIdx, g_u32VpuBusyTimeout, W5_BACKBONE_BUS_STATUS_VCORE0) == -1)
            {
                DrvVcodecVdiFioWriteRegister(u32CoreIdx, W5_BACKBONE_BUS_CTRL_VCORE0, 0);
                return RETCODE_VPU_RESPONSE_TIMEOUT;
            }
            DrvVcodecVdiFioWriteRegister(u32CoreIdx, W5_BACKBONE_BUS_CTRL_VCORE1, 7);
            if (DrvVcodecVdiWaitBusBusy(u32CoreIdx, g_u32VpuBusyTimeout, W5_BACKBONE_BUS_STATUS_VCORE1) == -1)
            {
                DrvVcodecVdiFioWriteRegister(u32CoreIdx, W5_BACKBONE_BUS_CTRL_VCORE1, 0);
                return RETCODE_VPU_RESPONSE_TIMEOUT;
            }
        }
        else
        {
            DrvVcodecVdiFioWriteRegister(u32CoreIdx, W5_COMBINED_BACKBONE_BUS_CTRL, 7);
            if (DrvVcodecVdiWaitBusBusy(u32CoreIdx, g_u32VpuBusyTimeout, W5_COMBINED_BACKBONE_BUS_STATUS) == -1)
            {
                DrvVcodecVdiFioWriteRegister(u32CoreIdx, W5_COMBINED_BACKBONE_BUS_CTRL, 0);
                VEN_ERR("VpuReset Error = %d\n", g_stVpuCoreAttributes[u32CoreIdx].supportBackbone);
                return RETCODE_VPU_RESPONSE_TIMEOUT;
            }
        }
    }
    else
    {
        DrvVcodecVdiFioWriteRegister(u32CoreIdx, W5_GDI_BUS_CTRL, 0x100);
        if (DrvVcodecVdiWaitBusBusy(u32CoreIdx, g_u32VpuBusyTimeout, W5_GDI_BUS_STATUS) == -1)
        {
            DrvVcodecVdiFioWriteRegister(u32CoreIdx, W5_GDI_BUS_CTRL, 0);
            VEN_ERR("VpuReset Error = %d\n", g_stVpuCoreAttributes[u32CoreIdx].supportBackbone);
            return RETCODE_VPU_RESPONSE_TIMEOUT;
        }
    }

    switch (eResetMode)
    {
        case SW_RESET_SAFETY:
        case SW_RESET_FORCE:
        case SW_RESET_ON_BOOT:
            break;
        default:
            VEN_ERR("[%s:%u] RETURN ERR\n", __FUNCTION__, 2320);
            return RETCODE_UNKNOW_PARAM;
    }

    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_VPU_RESET_REQ, 0x0fffffff);
    if (DrvVcodecVdiWaitVpuBusy(u32CoreIdx, g_u32VpuBusyTimeout, W5_VPU_RESET_STATUS) == -1)
    {
        DrvVcodecVdiWriteRegister(u32CoreIdx, W5_VPU_RESET_REQ, 0);
        return RETCODE_VPU_RESPONSE_TIMEOUT;
    }
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_VPU_RESET_REQ, 0);

    if (g_stVpuCoreAttributes[u32CoreIdx].supportBackbone == 1)
    {
        if (g_stVpuCoreAttributes[u32CoreIdx].supportDualCore == 1)
        {
            DrvVcodecVdiFioWriteRegister(u32CoreIdx, W5_BACKBONE_BUS_CTRL_VCORE0, 0);
            DrvVcodecVdiFioWriteRegister(u32CoreIdx, W5_BACKBONE_BUS_CTRL_VCORE1, 0);
        }
        else
        {
            DrvVcodecVdiFioWriteRegister(u32CoreIdx, W5_COMBINED_BACKBONE_BUS_CTRL, 0);
        }
    }
    else
    {
        DrvVcodecVdiFioWriteRegister(u32CoreIdx, W5_GDI_BUS_CTRL, 0);
    }

    if (eResetMode == SW_RESET_SAFETY || eResetMode == SW_RESET_FORCE)
    {
        s32Retry = VPU_WAKE_RETRY_CNT;
        while ((eRet = DrvVcodecWave5VpuSleepWake(u32CoreIdx, 0, NULL, 0, 1)) != RETCODE_SUCCESS)
        {
            if (--s32Retry == 0)
            {
                VEN_ERR("wake up time out\n");
                return eRet;
            }
            CamOsMsDelay(10);
        }
    }

    return RETCODE_SUCCESS;
}

RetType DrvVcodecWave5VpuEncUpdateBS(CodecInst *pstInst, uint32 u32UpdateNewBsbuf)
{
    EncInfo *pstEncInfo = &pstInst->CodecInfo->encInfo;
    uint32   u32CoreIdx = pstInst->coreIdx;
    uint32   u32Endian;

    u32Endian = DrvVcodecVdiConvertEndian(u32CoreIdx, pstEncInfo->openInfo->streamEndian);
    u32Endian = ~u32Endian & 0xf;

    VPU_WRITE_ADDR(u32CoreIdx, W5_BS_RD_PTR, pstEncInfo->streamReadAddr);
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_BS_WR_PTR, pstEncInfo->streamBufSize);
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_BS_OPTION, (pstEncInfo->lineBufIntEnFlag << 6) | u32Endian);
    DrvVcodecWave5BitIssueCommand(pstInst, W5_UPDATE_BS);
    if (DrvVcodecVdiWaitVpuBusy(pstInst->coreIdx, g_u32VpuBusyTimeout, W5_VPU_BUSY_STATUS) == -1)
        return RETCODE_VPU_RESPONSE_TIMEOUT;

    if (DrvVcodecVdiReadRegister(pstInst->coreIdx, W5_RET_SUCCESS) == 0)
        return RETCODE_FAILURE;

    return RETCODE_SUCCESS;
}

RetType DrvVcodecWave5VpuEncGetRdWrPtrByDumpreg(CodecInst *pstInst, PhyAddr *pu64RdPtr, PhyAddr *pu64WrPtr,
                                                uint8 bGetFromDumpReg)
{
    EncInfo *      pstEncInfo      = &pstInst->CodecInfo->encInfo;
    codec3_info_t *pstCodec3Device = DrvVcodecVdiGetDeviceInfo(pstInst->coreIdx);

    VPU_FLUSH(pstCodec3Device, pstEncInfo->vbDumpReg.pVirtAddr, VPU_DUMP_REG_SIZE);

    if (DrvVcodecWave5VpuReadRegV2(pstInst, W5_CMD_ENC_REASON_SEL, bGetFromDumpReg) != pstEncInfo->encWrPtrSel)
    {
        VEN_ERR("%s:%d encWrPtrSel=0x%x, 0x%x.\n", __FUNCTION__, 2684,
                DrvVcodecWave5VpuReadRegV2(pstInst, W5_CMD_ENC_REASON_SEL, bGetFromDumpReg), pstEncInfo->encWrPtrSel);
    }

    *pu64RdPtr = DrvVcodecWave5VpuReadRegV2(pstInst, W5_RET_ENC_RD_PTR, bGetFromDumpReg)
                 + DrvVcodecVdiGetBaseAddr(pstInst->coreIdx);
    *pu64WrPtr = DrvVcodecWave5VpuReadRegV2(pstInst, W5_RET_ENC_WR_PTR, bGetFromDumpReg)
                 + DrvVcodecVdiGetBaseAddr(pstInst->coreIdx);

    return RETCODE_SUCCESS;
}

RetType DrvVcodecWave5VpuEncGetRdWrPtr(CodecInst *pstInst, PhyAddr *pu64RdPtr, PhyAddr *pu64WrPtr,
                                       uint8 bGetFromDumpReg)
{
    EncInfo *pstEncInfo = &pstInst->CodecInfo->encInfo;

    if (bGetFromDumpReg)
        return DrvVcodecWave5VpuEncGetRdWrPtrByDumpreg(pstInst, pu64RdPtr, pu64WrPtr, bGetFromDumpReg);

    DrvVcodecVdiWriteRegister(pstInst->coreIdx, W5_CMD_ENC_REASON_SEL, pstEncInfo->encWrPtrSel);
    if (_DrvVcodecWave5SendQuery(pstInst, GET_BS_WR_PTR) != RETCODE_SUCCESS)
        return RETCODE_QUERY_FAILURE;

    *pu64RdPtr = DrvVcodecVdiReadRegister(pstInst->coreIdx, W5_RET_ENC_RD_PTR)
                 + DrvVcodecVdiGetBaseAddr(pstInst->coreIdx);
    *pu64WrPtr = DrvVcodecVdiReadRegister(pstInst->coreIdx, W5_RET_ENC_WR_PTR)
                 + DrvVcodecVdiGetBaseAddr(pstInst->coreIdx);

    return RETCODE_SUCCESS;
}

RetType DrvVcodecWave5VpuBuildUpEncParam(CodecInst *pstInst, EncOpenInfo *pstEncOpenInfo)
{
    EncInfo *   pstEncInfo = &pstInst->CodecInfo->encInfo;
    VpuAttr *   pstAttr    = &g_stVpuCoreAttributes[pstInst->coreIdx];
    vpuBuffer_t stVpuBuff;
    uint32      u32RegVal;
    uint32      u32Endian;
    RetType     eRet = RETCODE_SUCCESS;

    pstEncInfo->streamReadAddrReg  = W5_RET_ENC_RD_PTR;
    pstEncInfo->streamWriteAddrReg = W5_RET_ENC_WR_PTR;
    pstEncInfo->curPC              = W5_VCPU_CUR_PC;
    pstEncInfo->inBusyFlagAddr     = W5_VPU_BUSY_STATUS;

    if ((pstAttr->supportEncoders & (1 << pstEncOpenInfo->bitstreamFormat)) == 0)
        return RETCODE_NOT_SUPPORTED_FEATURE;

    if (pstEncOpenInfo->bitstreamFormat == STD_HEVC)
        pstInst->codecMode = W_HEVC_ENC;
    else if (pstEncOpenInfo->bitstreamFormat == STD_AVC)
        pstInst->codecMode = W_AVC_ENC;

    memset(&pstEncInfo->vbTemp, 0, sizeof(vpuBuffer_t));

    VPU_WRITE_ADDR(pstInst->coreIdx, W5_ADDR_WORK_BASE, pstEncInfo->vbWork.u64PhysAddr);
    DrvVcodecVdiWriteRegister(pstInst->coreIdx, W5_WORK_SIZE, pstEncInfo->vbWork.size - 0x1000);
    DrvVcodecVdiWriteRegister(pstInst->coreIdx, 0x130, 0);

    u32Endian = DrvVcodecVdiConvertEndian(pstInst->coreIdx, pstEncOpenInfo->streamEndian);
    u32Endian = ~u32Endian & 0xf;
    DrvVcodecVdiWriteRegister(pstInst->coreIdx, W5_CMD_BS_PARAM,
                              ((pstEncOpenInfo->lineBufIntEnFlag & 1) << 6) | u32Endian);
    DrvVcodecVdiWriteRegister(pstInst->coreIdx, W5_CMD_NUM_CQ_DEPTH_M1, 2);
    DrvVcodecVdiWriteRegister(pstInst->coreIdx, 0x148, pstEncOpenInfo->subFrameSyncMode);
    DrvVcodecVdiWriteRegister(pstInst->coreIdx, 0x128,
                              ((pstEncOpenInfo->srcReleaseIntEnable & 1) << 2)
                                  | (pstEncOpenInfo->subFrameSyncEnable & 3));

    if (DrvVcodecVdiGetSramMemory(pstInst->coreIdx, &stVpuBuff) < 0)
        return RETCODE_INSUFFICIENT_RESOURCE;

    DrvVcodecVdiWriteRegister(pstInst->coreIdx, 0x140, stVpuBuff.u64PhysAddr);
    DrvVcodecVdiWriteRegister(pstInst->coreIdx, 0x144, stVpuBuff.size);
    DrvVcodecVdiWriteRegister(pstInst->coreIdx, W5_VPU_BUSY_STATUS, 1);
    DrvVcodecVdiWriteRegister(pstInst->coreIdx, W5_RET_SUCCESS, 0);
    DrvVcodecVdiWriteRegister(pstInst->coreIdx, W5_CMD_ENC_VCORE_INFO, 1);
    VPU_WRITE_ADDR(pstInst->coreIdx, 0x14c, pstEncInfo->vbDumpReg.u64PhysAddr);
    DrvVcodecVdiWriteRegister(pstInst->coreIdx, 0x150, pstEncInfo->vbDumpReg.size);

    DrvVcodecWave5BitIssueCommand(pstInst, W5_CREATE_INSTANCE);
    if (DrvVcodecVdiWaitVpuBusy(pstInst->coreIdx, g_u32VpuBusyTimeout, W5_VPU_BUSY_STATUS) == -1)
        return RETCODE_VPU_RESPONSE_TIMEOUT;

    if (DrvVcodecVdiReadRegister(pstInst->coreIdx, W5_RET_SUCCESS) == 0)
    {
        u32RegVal = DrvVcodecVdiReadRegister(pstInst->coreIdx, W5_RET_FAIL_REASON);
        if (u32RegVal != WAVE5_SYSERR_QUEUEING_FAIL)
            VEN_ERR("%s FAIL_REASON = 0x%x\n", __FUNCTION__, u32RegVal);

        if (u32RegVal == WAVE5_SYSERR_INVALID_SFS_INSTANCE)
            eRet = RETCODE_INVALID_SFS_INSTANCE;
        else if (u32RegVal == WAVE5_SYSERR_WATCHDOG_TIMEOUT)
            eRet = RETCODE_VPU_RESPONSE_TIMEOUT;
        else if (u32RegVal == WAVE5_SYSERR_TEMP_SEC_BUF_OVERFLOW)
            eRet = RETCODE_ERROR_FW_FATAL;
        else
            eRet = RETCODE_FAILURE;
    }

    pstEncInfo->streamReadAddr       = pstEncOpenInfo->bitstreamBuffer;
    pstEncInfo->streamWriteAddr      = pstEncOpenInfo->bitstreamBuffer;
    pstEncInfo->lineBufIntEnFlag     = pstEncOpenInfo->lineBufIntEnFlag;
    pstEncInfo->startOfStreamBufAddr = pstEncOpenInfo->bitstreamBuffer;
    pstEncInfo->streamBufSize        = pstEncOpenInfo->bitstreamBufferSize;
    pstEncInfo->endOfStreamBufAddr   = pstEncOpenInfo->bitstreamBuffer + pstEncOpenInfo->bitstreamBufferSize;

    pstEncInfo->streamBufTobeReadStartAddr = pstEncOpenInfo->bitstreamBuffer;
    pstEncInfo->streamBufTobeReadSize      = pstEncOpenInfo->bitstreamBufferSize;
    pstEncInfo->streamBufTobeReadEndAddr   = pstEncOpenInfo->bitstreamBuffer + pstEncOpenInfo->bitstreamBufferSize;

    pstEncInfo->stride           = 0;
    pstEncInfo->vpuBufFrame.size = 0;
    pstEncInfo->vpuBufPPU.size   = 0;
    pstEncInfo->frmAllocateExt   = 0;
    pstEncInfo->ppuAllocateExt   = 0;
    pstEncInfo->initObtainedInfo = 0;
    pstEncInfo->productCode      = DrvVcodecVdiReadRegister(pstInst->coreIdx, W5_PRODUCT_NUMBER);

    return eRet;
}

RetType DrvVcodecWave5VpuEncInitSeq(CodecInst *pstInst)
{
    uint32        u32CoreIdx  = pstInst->coreIdx;
    EncInfo *     pstEncInfo  = &pstInst->CodecInfo->encInfo;
    EncOpenInfo * pstOpenInfo = pstEncInfo->openInfo;
    EncWaveParam *pstParam    = &pstOpenInfo->EncStdParam.waveParam;
    uint32        u32RegVal;

    if (pstParam->gopPresetIdx == 0)
    {
        int i, j;

        DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_SET_PARAM_OPTION, 1);
        DrvVcodecVdiWriteRegister(
            u32CoreIdx, W5_CMD_ENC_CUSTOM_GOP_PARAM,
            ((pstParam->u32PrefixNalEn & 1) << 5) | (pstParam->gopParam.customGopSize & 0x1f));
        for (i = 0; i < pstParam->gopParam.customGopSize; i++)
        {
            CustomGopPicParam *pstPic = &pstParam->gopParam.picParam[i];

            DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_CUSTOM_GOP_PIC_PARAM_0 + (i * 4),
                                      (pstPic->picType & 3) | ((pstPic->pocOffset & 0xf) << 2)
                                          | ((pstPic->picQp & 0x3f) << 6) | ((pstPic->numRefPicL0 & 3) << 12)
                                          | ((pstPic->refPocL0 & 0x1f) << 14) | ((pstPic->refPocL1 & 0x1f) << 19)
                                          | ((pstPic->temporalId & 0xf) << 24));
        }
        for (j = i; j < MAX_GOP_NUM; j++)
            DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_CUSTOM_GOP_PIC_PARAM_0 + (j * 4), 0);

        DrvVcodecWave5BitIssueCommand(pstInst, W5_ENC_SET_PARAM);
        if (DrvVcodecVdiWaitVpuBusy(u32CoreIdx, g_u32VpuBusyTimeout, W5_VPU_BUSY_STATUS) == -1)
            return RETCODE_VPU_RESPONSE_TIMEOUT;
    }

    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_SET_PARAM_OPTION, 0);
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_SRC_SIZE,
                              (pstOpenInfo->picHeight << 16) | (pstOpenInfo->picWidth & 0xffff));
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_CUSTOM_MAP_ENDIAN, 0);

    if (pstInst->codecMode == W_HEVC_ENC)
        DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_ME_RANGE,
                                  ((pstParam->s2SearchRangeYDiv4 & 0x7f) << 16)
                                      | (pstParam->s2SearchRangeXDiv4 & 0x7f));

    if (pstInst->codecMode == W_AVC_ENC)
        u32RegVal = (pstParam->profile & 7) | ((pstParam->level & 0x1ff) << 3)
                    | ((pstParam->internalBitDepth & 0x1f) << 14) | ((pstParam->useLongTerm & 1) << 21)
                    | ((pstParam->scalingListEnable & 1) << 22);
    else
        u32RegVal = (pstParam->profile & 7) | ((pstParam->level & 0x1ff) << 3) | ((pstParam->tier & 3) << 12)
                    | ((pstParam->internalBitDepth & 0x1f) << 14) | ((pstParam->useLongTerm & 1) << 21)
                    | ((pstParam->scalingListEnable & 1) << 22) | ((pstParam->tmvpEnable & 1) << 23)
                    | ((pstParam->saoEnable & 1) << 24) | ((pstParam->skipIntraTrans & 3) << 25)
                    | ((pstParam->strongIntraSmoothEnable & 1) << 27) | ((pstParam->enStillPicture & 1) << 30);
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_SPS_PARAM, u32RegVal);

    DrvVcodecVdiWriteRegister(
        u32CoreIdx, W5_CMD_ENC_SEQ_PPS_PARAM,
        (pstParam->losslessEnable & 1) | ((pstParam->constIntraPredFlag & 1) << 1)
            | ((pstParam->lfCrossSliceBoundaryEnable & 1) << 2) | ((pstParam->weightPredEnable & 1) << 3)
            | ((pstParam->wppEnable & 1) << 4) | ((pstParam->disableDeblk & 1) << 5)
            | ((pstParam->betaOffsetDiv2 & 0xf) << 6) | ((pstParam->tcOffsetDiv2 & 0xf) << 10)
            | ((pstParam->chromaCbQpOffset & 0x1f) << 14) | ((pstParam->chromaCrQpOffset & 0x1f) << 19)
            | ((pstParam->transform8x8Enable & 1) << 29) | ((pstParam->entropyCodingMode & 1) << 30));

    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_GOP_PARAM, pstParam->gopPresetIdx);

    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_INTRA_PARAM,
                              pstParam->decodingRefreshType | (pstParam->intraQP << 3) | (pstParam->pframeQP << 9)
                                  | (pstParam->intraPeriod << 16));

    DrvVcodecVdiWriteRegister(
        u32CoreIdx, W5_CMD_ENC_SEQ_RDO_PARAM,
        (pstParam->useRecommendEncParam & 3) | ((pstParam->rdoSkip & 1) << 2)
            | ((pstParam->lambdaScalingEnable & 1) << 3) | ((pstParam->coefClearDisable & 1) << 4)
            | ((pstParam->cuSizeMode & 7) << 5) | ((pstParam->intraNxNEnable & 1) << 8)
            | ((pstParam->maxNumMerge & 3) << 18) | ((pstParam->customMDEnable & 1) << 20)
            | ((pstParam->customLambdaEnable & 1) << 21) | ((pstParam->monochromeEnable & 1) << 22));

    if (pstInst->codecMode == W_AVC_ENC)
        DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_INTRA_REFRESH,
                                  (pstParam->intraMbRefreshArg << 16) | (pstParam->intraMbRefreshMode & 7));
    else
        DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_INTRA_REFRESH,
                                  (pstParam->intraRefreshArg << 16) | (pstParam->intraRefreshMode & 7));

    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_SRC_COMPRESS,
                              ((pstParam->eDeCompressMode == E_INPUT_COMPRESS_MODE_IFC) ? 1 : 0) << 21);
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_RC_FRAME_RATE, pstOpenInfo->frameRateInfo);
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_REALTIME_FPS, pstOpenInfo->u32RealtimeFps);
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_RC_TARGET_RATE, pstOpenInfo->bitRate);
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_RC_WEIGHT_PARAM,
                              ((uint8)pstOpenInfo->s8IQpDelta) | ((pstOpenInfo->bitrateChangePosition & 0x7f) << 8)
                                  | ((pstOpenInfo->u32MaxIPProp & 0xff) << 15)
                                  | ((pstOpenInfo->u32MinStillPercent & 0x7f) << 23)
                                  | (pstOpenInfo->u8GradientLevel << 30));
    DrvVcodecVdiWriteRegister(u32CoreIdx, 0x1bc, pstOpenInfo->u32MaxIFrmSize);
    DrvVcodecVdiWriteRegister(u32CoreIdx, 0x1c0, pstOpenInfo->u32MaxPFrmSize);
    DrvVcodecVdiWriteRegister(u32CoreIdx, 0x180, pstOpenInfo->u32IFrmSizeThr);
    DrvVcodecVdiWriteRegister(u32CoreIdx, 0x1b8, pstOpenInfo->u32PFrmSizeThr);

    if (pstInst->codecMode == W_AVC_ENC)
        u32RegVal = pstParam->mbLevelRcEnable;
    else
        u32RegVal = pstParam->cuLevelRCEnable;
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_RC_PARAM,
                              (pstOpenInfo->rcEnable & 1) | ((u32RegVal & 1) << 1)
                                  | ((pstParam->hvsQPEnable & 1) << 2) | ((pstParam->hvsQpScale & 0xf) << 4)
                                  | ((pstParam->bitAllocMode & 1) << 8) | ((pstOpenInfo->rcMode & 0xf) << 9)
                                  | ((pstParam->roiEnable & 1) << 13) | ((pstParam->initialRcQp & 0x3f) << 14)
                                  | ((pstOpenInfo->vbvBufferSize / 10) << 20));

    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_RC_MIN_MAX_QP,
                              (pstParam->minQpI & 0x3f) | ((pstParam->maxQpI & 0x3f) << 6)
                                  | ((pstParam->maxDeltaQp & 0x3f) << 12)
                                  | ((pstOpenInfo->u32MotionSensitivity & 0xff) << 18)
                                  | (pstOpenInfo->u8MotionResponseLevel << 26));
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_RC_INTER_MIN_MAX_QP,
                              (pstParam->minQpP & 0x3f) | ((pstParam->maxQpP & 0x3f) << 6)
                                  | ((pstParam->minQpB & 0x3f) << 12) | ((pstParam->maxQpB & 0x3f) << 18)
                                  | ((pstOpenInfo->u8MdDownSpeedRatio & 0xf) << 24)
                                  | (pstOpenInfo->u8StillBitrateCompensate << 28));
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_RC_BIT_RATIO_LAYER_0_3,
                              (pstParam->fixedBitRatio[0] & 0xff) | ((pstParam->fixedBitRatio[1] & 0xff) << 8)
                                  | ((pstParam->fixedBitRatio[2] & 0xff) << 16) | (pstParam->fixedBitRatio[3] << 24));
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_RC_BIT_RATIO_LAYER_4_7,
                              (pstParam->fixedBitRatio[4] & 0xff) | ((pstParam->fixedBitRatio[5] & 0xff) << 8)
                                  | ((pstParam->fixedBitRatio[6] & 0xff) << 16) | (pstParam->fixedBitRatio[7] << 24));
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_ROT_PARAM, (pstOpenInfo->u8MaxStillQp & 0x3f) << 5);
    DrvVcodecVdiWriteRegister(
        u32CoreIdx, W5_CMD_ENC_SEQ_BG_PARAM,
        (pstParam->bgDetectEnable & 1) | ((pstParam->bgThrDiff & 0x1ff) << 1) | ((pstParam->bgThrMeanDiff & 0xff) << 10)
            | ((pstParam->bgLambdaQp & 0x3f) << 18) | ((pstParam->bgDeltaQp & 0x1f) << 24)
            | ((pstInst->codecMode == W_AVC_ENC) ? ((pstParam->s2fmeDisable & 1) << 29) : 0));

    if (pstInst->codecMode == W_HEVC_ENC || pstInst->codecMode == W_AVC_ENC)
    {
        DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_CUSTOM_LAMBDA_ADDR,
                                  pstParam->customLambdaAddr - DrvVcodecVdiGetBaseAddr(pstInst->coreIdx));
        DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_CONF_WIN_TOP_BOT,
                                  (pstParam->confWinBot << 16) | (pstParam->confWinTop & 0xffff));
        DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_CONF_WIN_LEFT_RIGHT,
                                  (pstParam->confWinRight << 16) | (pstParam->confWinLeft & 0xffff));

        if (pstInst->codecMode == W_AVC_ENC)
            DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_INDEPENDENT_SLICE,
                                      (pstParam->avcSliceArg << 16) | (pstParam->avcSliceMode & 7));
        else
            DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_INDEPENDENT_SLICE,
                                      (pstParam->independSliceModeArg << 16) | (pstParam->independSliceMode & 7));

        DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_USER_SCALING_LIST_ADDR,
                                  pstParam->userScalingListAddr - DrvVcodecVdiGetBaseAddr(pstInst->coreIdx));
        DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_NUM_UNITS_IN_TICK, pstParam->numUnitsInTick);
        DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_TIME_SCALE, pstParam->timeScale);
        DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_NUM_TICKS_POC_DIFF_ONE, pstParam->numTicksPocDiffOne);
    }

    if (pstInst->codecMode == W_HEVC_ENC || pstInst->codecMode == W_AVC_ENC)
    {
        DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_CUSTOM_MD_PU08, 0);
        DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_CUSTOM_MD_PU16, 0);

        if (pstInst->codecMode == W_HEVC_ENC)
        {
            DrvVcodecVdiWriteRegister(
                u32CoreIdx, W5_CMD_ENC_SEQ_CUSTOM_MD_PU04,
                (pstParam->pu04DeltaRate & 0xff) | ((pstParam->pu04IntraPlanarDeltaRate & 0xff) << 8)
                    | ((pstParam->pu04IntraDcDeltaRate & 0xff) << 16) | (pstParam->pu04IntraAngleDeltaRate << 24));
            DrvVcodecVdiWriteRegister(
                u32CoreIdx, W5_CMD_ENC_SEQ_CUSTOM_MD_PU32,
                (pstParam->pu32DeltaRate & 0xff) | ((pstParam->pu32IntraPlanarDeltaRate & 0xff) << 8)
                    | ((pstParam->pu32IntraDcDeltaRate & 0xff) << 16) | (pstParam->pu32IntraAngleDeltaRate << 24));
            DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_CUSTOM_MD_CU08,
                                      (pstParam->cu08IntraDeltaRate & 0xff)
                                          | ((pstParam->cu08InterDeltaRate & 0xff) << 8)
                                          | ((pstParam->cu08MergeDeltaRate & 0xff) << 16));
            DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_CUSTOM_MD_CU16,
                                      (pstParam->cu16IntraDeltaRate & 0xff)
                                          | ((pstParam->cu16InterDeltaRate & 0xff) << 8)
                                          | ((pstParam->cu16MergeDeltaRate & 0xff) << 16));
            DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_CUSTOM_MD_CU32,
                                      (pstParam->cu32IntraDeltaRate & 0xff)
                                          | ((pstParam->cu32InterDeltaRate & 0xff) << 8)
                                          | ((pstParam->cu32MergeDeltaRate & 0xff) << 16));
            DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_SEQ_DEPENDENT_SLICE,
                                      (pstParam->dependSliceModeArg << 16) | (pstParam->dependSliceMode & 7));
            DrvVcodecVdiWriteRegister(
                u32CoreIdx, W5_CMD_ENC_SEQ_NR_PARAM,
                (pstParam->nrYEnable & 1) | ((pstParam->nrCbEnable & 1) << 1) | ((pstParam->nrCrEnable & 1) << 2)
                    | ((pstParam->nrNoiseEstEnable & 1) << 3) | ((pstParam->nrNoiseSigmaY & 0xff) << 4)
                    | ((pstParam->nrNoiseSigmaCb & 0xff) << 12) | ((pstParam->nrNoiseSigmaCr & 0xff) << 20));
            DrvVcodecVdiWriteRegister(
                u32CoreIdx, W5_CMD_ENC_SEQ_NR_WEIGHT,
                (pstParam->nrIntraWeightY & 0x1f) | ((pstParam->nrIntraWeightCb & 0x1f) << 5)
                    | ((pstParam->nrIntraWeightCr & 0x1f) << 10) | ((pstParam->nrInterWeightY & 0x1f) << 15)
                    | ((pstParam->nrInterWeightCb & 0x1f) << 20) | ((pstParam->nrInterWeightCr & 0x1f) << 25));
        }
    }

    DrvVcodecWave5BitIssueCommand(pstInst, W5_ENC_SET_PARAM);
    if (DrvVcodecVdiWaitVpuBusy(u32CoreIdx, g_u32VpuBusyTimeout, W5_VPU_BUSY_STATUS) == -1)
        return RETCODE_VPU_RESPONSE_TIMEOUT;

    if (DrvVcodecVdiReadRegister(u32CoreIdx, W5_RET_SUCCESS) == 0)
    {
        u32RegVal = DrvVcodecVdiReadRegister(pstInst->coreIdx, W5_RET_FAIL_REASON);
        if (u32RegVal == WAVE5_SYSERR_QUEUEING_FAIL)
            return RETCODE_QUEUEING_FAILURE;

        VEN_ERR("%s FAIL_REASON = 0x%x\n", __FUNCTION__, u32RegVal);
        if (u32RegVal == WAVE5_SYSERR_ACCESS_VIOLATION_HW)
            return RETCODE_MEMORY_ACCESS_VIOLATION;
        else if (u32RegVal == WAVE5_SYSERR_WATCHDOG_TIMEOUT)
            return RETCODE_VPU_RESPONSE_TIMEOUT;
        else if (u32RegVal == WAVE5_SYSERR_TEMP_SEC_BUF_OVERFLOW)
            return RETCODE_ERROR_FW_FATAL;
        else
            return RETCODE_FAILURE;
    }

    return RETCODE_SUCCESS;
}

RetType DrvVcodecWave5VpuEncGetSeqInfo(CodecInst *pstInst, EncInitInfo *pstEncInitInfo)
{
    EncInfo *pstEncInfo = &pstInst->CodecInfo->encInfo;
    RetType  eRet;
    uint32   u32RegVal;

    eRet = _DrvVcodecWave5SendQuery(pstInst, GET_SEQ_INFO);
    if (eRet != RETCODE_SUCCESS)
    {
        u32RegVal = DrvVcodecVdiReadRegister(pstInst->coreIdx, W5_RET_FAIL_REASON);
        if (u32RegVal == WAVE5_SYSERR_RESULT_NOT_READY)
            return RETCODE_REPORT_NOT_READY;
        else if (u32RegVal == WAVE5_SYSERR_ACCESS_VIOLATION_HW)
            return RETCODE_MEMORY_ACCESS_VIOLATION;
        else if (u32RegVal == WAVE5_SYSERR_WATCHDOG_TIMEOUT)
            return RETCODE_VPU_RESPONSE_TIMEOUT;
        else if (u32RegVal == WAVE5_SYSERR_TEMP_SEC_BUF_OVERFLOW)
            return RETCODE_ERROR_FW_FATAL;
        else
            return RETCODE_QUERY_FAILURE;
    }

    u32RegVal                      = DrvVcodecVdiReadRegister(pstInst->coreIdx, W5_RET_QUEUE_STATUS);
    pstEncInfo->instanceQueueCount = (u32RegVal >> 16) & 0xff;
    pstEncInfo->reportQueueCount   = u32RegVal & 0xffff;

    if (DrvVcodecVdiReadRegister(pstInst->coreIdx, W5_RET_ENC_ENCODING_SUCCESS) != 1)
    {
        eRet                             = RETCODE_FAILURE;
        pstEncInitInfo->seqInitErrReason = DrvVcodecVdiReadRegister(pstInst->coreIdx, W5_RET_ENC_ERR_INFO);
    }
    else
    {
        pstEncInitInfo->warnInfo = DrvVcodecVdiReadRegister(pstInst->coreIdx, W5_RET_ENC_WARN_INFO);
    }

    pstEncInitInfo->minFrameBufferCount = DrvVcodecVdiReadRegister(pstInst->coreIdx, W5_RET_ENC_NUM_REQUIRED_FB);
    pstEncInitInfo->minSrcFrameCount    = DrvVcodecVdiReadRegister(pstInst->coreIdx, W5_RET_ENC_MIN_SRC_BUF_NUM);
    pstEncInitInfo->maxLatencyPictures  = DrvVcodecVdiReadRegister(pstInst->coreIdx, W5_RET_ENC_PIC_MAX_LATENCY_PICS);
    pstEncInitInfo->vlcBufSize          = DrvVcodecVdiReadRegister(pstInst->coreIdx, W5_RET_VLC_BUF_SIZE);
    pstEncInitInfo->paramBufSize        = DrvVcodecVdiReadRegister(pstInst->coreIdx, W5_RET_PARAM_BUF_SIZE);
    pstEncInfo->vlcBufSize              = pstEncInitInfo->vlcBufSize;
    pstEncInfo->paramBufSize            = pstEncInitInfo->paramBufSize;

    return eRet;
}

RetType DrvVcodecWave5VpuEncRegisterFramebuffer(CodecInst *pstInst, FrameBuffer_t *parrstFrameBuff,
                                                TiledMapType eMapType, uint32 u32Count)
{
    EncInfo *    pstEncInfo  = &pstInst->CodecInfo->encInfo;
    EncOpenInfo *pstOpenInfo = pstEncInfo->openInfo;
    uint32       u32CoreIdx  = pstInst->coreIdx;
    int32        i, j, q;
    int32        s32Idx, s32StartNo, s32EndNo;
    uint32       u32Remain;
    uint32       u32BufWidth, u32BufHeight;
    uint32       u32MvColSize, u32FbcYTblSize, u32FbcCTblSize, u32SubSampledSize;
    uint32       u32Endian, u32LumaStride, u32ChromaStride, u32RegVal;
    int32        s32LumaSize = 0, s32ChromaSize = 0;

    u32MvColSize = u32FbcYTblSize = u32FbcCTblSize = u32SubSampledSize = 0;

    if (pstInst->codecMode == W_AVC_ENC)
    {
        u32BufWidth  = VPU_ALIGN16(pstOpenInfo->picWidth);
        u32BufHeight = VPU_ALIGN16(pstOpenInfo->picHeight);
    }
    else
    {
        u32BufWidth  = VPU_ALIGN8(pstOpenInfo->picWidth);
        u32BufHeight = VPU_ALIGN8(pstOpenInfo->picHeight);
    }

    if (eMapType >= COMPRESSED_FRAME_MAP)
    {
        if (pstInst->codecMode == W_HEVC_ENC)
            u32MvColSize = ((u32BufWidth + 63) / 64) * ((u32BufHeight + 63) / 64) * 128;
        else if (pstInst->codecMode == W_AVC_ENC)
            u32MvColSize = (VPU_ALIGN64(u32BufWidth) * VPU_ALIGN64(u32BufHeight)) / 32;

        u32FbcYTblSize = (VPU_ALIGN16(u32BufHeight) * VPU_ALIGN256(u32BufWidth)) / 32;
        u32FbcCTblSize = (VPU_ALIGN16(u32BufHeight) * VPU_ALIGN256(u32BufWidth / 2)) / 32;

        if (pstOpenInfo->bitstreamFormat == STD_AVC)
            u32SubSampledSize = VPU_ALIGN32(u32BufWidth / 4) * VPU_ALIGN4(u32BufHeight / 4);
        else
            u32SubSampledSize = VPU_ALIGN16(u32BufWidth / 4) * VPU_ALIGN8(u32BufHeight / 4);
    }

    VPU_WRITE_ADDR(u32CoreIdx, W5_CMD_SET_FB_ADDR_TASK_BUF, pstEncInfo->vbTask.u64PhysAddr);
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_SET_FB_TASK_BUF_SIZE, pstEncInfo->vbTask.size);
    VPU_WRITE_ADDR(u32CoreIdx, 0x12c, pstEncInfo->vbSubSamBuf.u64PhysAddr);
    DrvVcodecVdiWriteRegister(u32CoreIdx, 0x130, u32SubSampledSize);

    u32Endian = DrvVcodecVdiConvertEndian(u32CoreIdx, parrstFrameBuff[0].endian);

    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_PIC_SIZE, (u32BufWidth << 16) | u32BufHeight);
    DrvVcodecVdiWriteRegister(u32CoreIdx, 0x1dc,
                              (pstOpenInfo->u8DramSizeRefineFlag ? 0xa00000 : 0x1000000)
                                  | pstOpenInfo->inPlaceBufferMode);

    u32LumaStride   = VPU_ALIGN16(pstOpenInfo->picWidth)
                    * (pstOpenInfo->EncStdParam.waveParam.internalBitDepth > 8 ? 5 : 4);
    u32LumaStride   = VPU_ALIGN32(u32LumaStride);
    u32ChromaStride = VPU_ALIGN16(pstOpenInfo->picWidth / 2)
                      * (pstOpenInfo->EncStdParam.waveParam.internalBitDepth > 8 ? 5 : 4);
    u32ChromaStride = VPU_ALIGN32(u32ChromaStride);
    DrvVcodecVdiWriteRegister(u32CoreIdx, 0x128, (u32LumaStride << 16) | (u32ChromaStride & 0xffff));

    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_COMMON_PIC_INFO,
                              ((eMapType == LINEAR_FRAME_MAP ? 1 : 0) << 28)
                                  | ((pstOpenInfo->cbcrInterleave & 1) << 16) | (pstEncInfo->stride & 0xffff));

    u32Remain = u32Count;
    q         = (int32)(u32Count + VPU_MAX_FB_PER_SET - 1) / VPU_MAX_FB_PER_SET * VPU_MAX_FB_PER_SET / VPU_MAX_FB_PER_SET;
    s32Idx    = 0;
    for (j = 0; j < q; j++)
    {
        FrameBuffer_t *pstFb;

        u32RegVal = ((pstOpenInfo->enableNonRefFbcWrite & 1) << 26) | ((u32Endian & 0xf) << 16) | ((j == q - 1) << 4)
                    | ((j == 0) << 3);
        if (pstOpenInfo->EncStdParam.waveParam.svcEnable == 1)
            u32RegVal |= ((eMapType == COMPRESSED_FRAME_MAP_SVAC_SVC_BL) ? 0 : 1) << 27;
        DrvVcodecVdiWriteRegister(u32CoreIdx, W5_SFB_OPTION, u32RegVal);

        s32StartNo = j * VPU_MAX_FB_PER_SET;
        s32EndNo   = s32StartNo + ((u32Remain >= 8) ? VPU_MAX_FB_PER_SET : u32Remain) - 1;
        DrvVcodecVdiWriteRegister(u32CoreIdx, W5_SET_FB_NUM, ((s32StartNo & 0xff) << 8) | (s32EndNo & 0xff));

        for (i = 0; i < VPU_MAX_FB_PER_SET && i < u32Remain; i++)
        {
            uint32 u32AddrY, u32AddrCb, u32AddrCr;

            pstFb     = &parrstFrameBuff[i + s32StartNo];
            u32AddrY  = pstFb->bufY;
            u32AddrCb = pstFb->bufCb;
            u32AddrCr = pstFb->bufCr;
            if (eMapType == LINEAR_FRAME_MAP && pstEncInfo->openInfo->cbcrOrder == 1)
            {
                u32AddrCb = pstFb->bufCr;
                u32AddrCr = pstFb->bufCb;
            }
            VPU_WRITE_ADDR(u32CoreIdx, W5_ADDR_LUMA_BASE0 + (i << 4), u32AddrY);
            VPU_WRITE_ADDR(u32CoreIdx, W5_ADDR_CB_BASE0 + (i << 4), u32AddrCb);

            if (pstOpenInfo->inPlaceBufferMode != INPLACE_MODE_OFF && eMapType == COMPRESSED_FRAME_MAP
                && (pstInst->codecMode == W_HEVC_ENC || pstInst->codecMode == W_AVC_ENC))
            {
                s32LumaSize   = DrvVcodecVpuFuncCalcLumaSize(NULL, 0, pstFb->stride, pstFb->height, FORMAT_420, 0,
                                                           pstFb->mapType, NULL);
                s32ChromaSize = DrvVcodecVpuFuncCalcChromaSize(NULL, 0, pstFb->stride, pstFb->height, FORMAT_420, 0,
                                                               pstFb->mapType, NULL);
            }

            if (i + s32StartNo == 0)
            {
                if (pstOpenInfo->inPlaceBufferMode == INPLACE_MODE_SHORTTERM
                    || pstOpenInfo->inPlaceBufferMode == INPLACE_MODE_LONGTERM)
                {
                    VPU_WRITE_ADDR(u32CoreIdx, 0x1a4, u32AddrY + s32LumaSize - 1);
                    VPU_WRITE_ADDR(u32CoreIdx, 0x1a8, u32AddrCb + s32ChromaSize - 1);
                }
            }
            else if (i + s32StartNo == 1 && pstOpenInfo->inPlaceBufferMode == INPLACE_MODE_LONGTERM)
            {
                VPU_WRITE_ADDR(u32CoreIdx, 0x1ac, u32AddrY + s32LumaSize - 1);
                VPU_WRITE_ADDR(u32CoreIdx, 0x1b0, u32AddrCb + s32ChromaSize - 1);
            }

            if (eMapType >= COMPRESSED_FRAME_MAP)
            {
                VPU_WRITE_ADDR(u32CoreIdx, W5_ADDR_FBC_Y_OFFSET0 + (i << 4),
                               pstEncInfo->vpuBufFbcYTbl.u64PhysAddr + s32Idx * u32FbcYTblSize);
                VPU_WRITE_ADDR(u32CoreIdx, W5_ADDR_FBC_C_OFFSET0 + (i << 4),
                               pstEncInfo->vpuBufFbcCTbl.u64PhysAddr + s32Idx * u32FbcCTblSize);
                VPU_WRITE_ADDR(u32CoreIdx, W5_ADDR_MV_COL0 + (i << 2),
                               pstEncInfo->vpuBufMV.u64PhysAddr
                                   + (pstOpenInfo->u8DramSizeRefineFlag ? 0 : s32Idx * u32MvColSize));
            }
            else
            {
                VPU_WRITE_ADDR(u32CoreIdx, W5_ADDR_CR_BASE0 + (i << 4), u32AddrCr);
                DrvVcodecVdiWriteRegister(u32CoreIdx, W5_ADDR_FBC_C_OFFSET0 + (i << 4), 0);
                DrvVcodecVdiWriteRegister(u32CoreIdx, W5_ADDR_MV_COL0 + (i << 2), 0);
            }
            s32Idx++;
        }
        u32Remain -= i;

        DrvVcodecWave5BitIssueCommand(pstInst, W5_SET_FB);
        if (DrvVcodecVdiWaitVpuBusy(u32CoreIdx, g_u32VpuBusyTimeout, W5_VPU_BUSY_STATUS) == -1)
            return RETCODE_VPU_RESPONSE_TIMEOUT;
    }

    if (DrvVcodecVdiReadRegister(u32CoreIdx, W5_RET_SUCCESS) == 0)
        return RETCODE_FAILURE;

    if (DrvVcodecVpuFuncConfigSecAXIWave(u32CoreIdx, pstInst->codecMode, &pstEncInfo->stImiBufferInfo,
                                         pstOpenInfo->picWidth, pstOpenInfo->picHeight,
                                         pstOpenInfo->EncStdParam.waveParam.profile,
                                         pstOpenInfo->EncStdParam.waveParam.level, 0)
        == 0)
        return RETCODE_INSUFFICIENT_RESOURCE;

    return RETCODE_SUCCESS;
}

RetType DrvVcodecWave5VpuEncode(CodecInst *pstInst, EncParam *pstEncParam)
{
    uint32         u32CoreIdx  = pstInst->coreIdx;
    EncInfo *      pstEncInfo  = &pstInst->CodecInfo->encInfo;
    FrameBuffer_t *pstSrcFrame = pstEncParam->sourceFrame;
    EncOpenInfo *  pstOpenInfo = pstEncInfo->openInfo;
    int32          s32SrcFrameFormat;
    int32          s32PackedFormat;
    uint32         u32RegVal;
    uint32         u32CodeOption;
    uint32         u32SrcStrideC;
    uint32         u32Endian;
    uint64         u64InPutYuvAddrBase;
    uint64         u64YAddrOffset;
    uint64         u64CAddrOffset;
    SecAxiSizeReg  uSecAxiSizeReg;

    if (!_DrvVcodecWave5CheckCmdBufferValid(u32CoreIdx))
        return RETCODE_QUEUEING_FAILURE;

    s32PackedFormat   = (pstOpenInfo->packedFormat > 0) ? 1 : 0;
    s32SrcFrameFormat = (pstOpenInfo->cbcrInterleave << 1) | pstOpenInfo->nv21;

    DrvVcodecVdiWriteCmd(u32CoreIdx, 0x120,
                         ((pstEncParam->lowlantencyen ? 1 : 0) << 7)
                             | ((pstEncParam->vcpuHostLowLatencyEn ? 1 : 0) << 8));
    DrvVcodecVdiWriteCmd(u32CoreIdx, 0x198,
                         (pstEncParam->u16RingBufStartLine << 16) | pstEncParam->u16RingBufHeight);
    VPU_WRITE_CMD_ADDR(u32CoreIdx, W5_CMD_ENC_BS_START_ADDR, pstEncParam->picStreamBufferAddr);
    DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_BS_SIZE, pstEncParam->picStreamBufferSize);
    pstEncInfo->startOfStreamBufAddr = pstEncParam->picStreamBufferAddr;
    pstEncInfo->streamBufSize        = pstEncParam->picStreamBufferSize;
    pstEncInfo->endOfStreamBufAddr   = pstEncParam->picStreamBufferAddr + pstEncParam->picStreamBufferSize;

    DrvVcodecVdiWriteCmd(u32CoreIdx, 0x160, 0);
    DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_PIC_USE_SEC_AXI,
                         (pstEncInfo->stImiBufferInfo.u.wave.useEncRdoEnable << 11)
                             | (pstEncInfo->stImiBufferInfo.u.wave.useEncLfEnable << 15));
    if (pstEncInfo->stImiBufferInfo.eImiMode == E_CODEC3_IMI_MODE_DYNAMIC)
    {
        uSecAxiSizeReg.field.u32BufSize = pstEncInfo->stImiBufferInfo.bufSize;
        uSecAxiSizeReg.field.u32ImiMode = 1;
        DrvVcodecVdiWriteCmd(pstInst->coreIdx, 0x1a0, pstEncInfo->stImiBufferInfo.bufBase);
        DrvVcodecVdiWriteCmd(pstInst->coreIdx, 0x1a4, uSecAxiSizeReg.reg);
    }
    else
    {
        DrvVcodecVdiWriteCmd(pstInst->coreIdx, 0x1a0, 0);
        DrvVcodecVdiWriteCmd(pstInst->coreIdx, 0x1a4, 0);
    }

    DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_PIC_REPORT_PARAM,
                         pstOpenInfo->EncStdParam.waveParam.enReportMvHisto << 1);
    if (pstOpenInfo->EncStdParam.waveParam.enReportMvHisto == 1)
        DrvVcodecVdiWriteCmd(u32CoreIdx, 0x130,
                             (pstOpenInfo->EncStdParam.waveParam.reportMvHistoThreshold0 << 24)
                                 | ((pstOpenInfo->EncStdParam.waveParam.reportMvHistoThreshold1 & 0xff) << 16)
                                 | ((pstOpenInfo->EncStdParam.waveParam.reportMvHistoThreshold2 & 0xff) << 8)
                                 | (pstOpenInfo->EncStdParam.waveParam.reportMvHistoThreshold3 & 0xff));

    if (pstInst->codecMode == W_HEVC_ENC)
        DrvVcodecVdiWriteCmd(u32CoreIdx, 0x140,
                             ((pstOpenInfo->EncStdParam.waveParam.s2SearchCenterEnable & 1) << 16)
                                 | ((pstOpenInfo->EncStdParam.waveParam.s2SearchCenterYDiv4 & 0xff) << 8)
                                 | (pstOpenInfo->EncStdParam.waveParam.s2SearchCenterXDiv4 & 0xff));

    DrvVcodecVdiWriteCmd(u32CoreIdx, 0x134, (pstEncParam->u32PicTargetBits >> 4) & 0xffffff);
    DrvVcodecVdiWriteCmd(u32CoreIdx, 0x12c, 0x10);

    if (pstEncParam->codeOption.implicitHeaderEncode == 1)
        u32CodeOption = 0x3 | ((pstEncParam->codeOption.encodeAUD & 1) << 5)
                        | ((pstEncParam->codeOption.encodeEOS & 1) << 6)
                        | ((pstEncParam->codeOption.encodeEOB & 1) << 7);
    else
        u32CodeOption = (pstEncParam->codeOption.implicitHeaderEncode & 1)
                        | ((pstEncParam->codeOption.encodeVCL & 1) << 1)
                        | ((pstEncParam->codeOption.encodeVPS & 1) << 2)
                        | ((pstEncParam->codeOption.encodeSPS & 1) << 3)
                        | ((pstEncParam->codeOption.encodePPS & 1) << 4)
                        | ((pstEncParam->codeOption.encodeAUD & 1) << 5)
                        | ((pstEncParam->codeOption.encodeEOS & 1) << 6)
                        | ((pstEncParam->codeOption.encodeEOB & 1) << 7)
                        | ((pstEncParam->codeOption.encodeFiller & 1) << 8);
    DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_PIC_CODE_OPTION, u32CodeOption);

    DrvVcodecVdiWriteCmd(
        u32CoreIdx, W5_CMD_ENC_PIC_PIC_PARAM,
        (pstEncParam->skipPicture & 1) | ((pstEncParam->forcePicQpEnable & 1) << 1)
            | ((pstEncParam->forcePicQpI & 0x3f) << 2) | ((pstEncParam->forcePicQpP & 0x3f) << 8)
            | ((pstEncParam->forcePicQpB & 0x3f) << 14) | ((pstEncParam->forcePicTypeEnable & 1) << 20)
            | ((pstEncParam->forcePicType & 7) << 21) | ((pstEncParam->forceAllCtuCoefDropEnable & 1) << 24)
            | ((pstEncParam->enSkipCtu & 1) << 25) | ((pstEncParam->u8OutputEs & 1) << 26)
            | ((pstEncParam->u8OutputYuv & 1) << 27) | ((pstEncParam->u8ChangeRcModelForceI & 1) << 28));

    if (pstEncParam->srcEndFlag == 1)
        DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_PIC_SRC_PIC_IDX, 0xffffffff);
    else
        DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_PIC_SRC_PIC_IDX,
                             (pstEncParam->u8PrevCtxId << 24) | (pstEncParam->u8NextCtxId << 16)
                                 | (pstEncParam->srcIdx & 0xffff));

    u64InPutYuvAddrBase = pstSrcFrame->bufY & 0xffffffff00000000ULL;
    u64YAddrOffset      = pstSrcFrame->bufY & 0xffffffffULL;
    u64CAddrOffset      = pstSrcFrame->bufCb & 0xffffffffULL;
    if (u64InPutYuvAddrBase > 0xffff00000ULL)
    {
        VEN_ERR("input addr is out of 32bit range YAddr:0x%llx CAddr:0x%llx InBase:0x%llx\n", u64YAddrOffset,
                u64CAddrOffset, u64InPutYuvAddrBase);
        return RETCODE_FAILURE;
    }
    DrvVcodecVdiWriteCmd(u32CoreIdx, 0x1a8, u64InPutYuvAddrBase >> 20);

    DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_PIC_SRC_ADDR_Y, pstSrcFrame->bufY);
    if (pstOpenInfo->cbcrOrder == 0)
    {
        DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_PIC_SRC_ADDR_U, pstSrcFrame->bufCb);
        DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_PIC_SRC_ADDR_V, pstSrcFrame->bufCr);
    }
    else
    {
        DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_PIC_SRC_ADDR_U, pstSrcFrame->bufCr);
        DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_PIC_SRC_ADDR_V, pstSrcFrame->bufCb);
    }
    DrvVcodecVdiWriteCmd(u32CoreIdx, 0x1c8, pstEncParam->stInputCompressHeaderBuf[0].u64phyAddress);
    DrvVcodecVdiWriteCmd(u32CoreIdx, 0x1cc, pstEncParam->stInputCompressHeaderBuf[1].u64phyAddress);

    if (pstSrcFrame->cbcrInterleave == 1)
        u32SrcStrideC = pstSrcFrame->stride;
    else
        u32SrcStrideC = pstSrcFrame->stride >> 1;
    DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_PIC_SRC_STRIDE,
                         (pstSrcFrame->stride << 16) | (u32SrcStrideC & 0xffff));

    u32Endian = DrvVcodecVdiConvertEndian(u32CoreIdx, pstOpenInfo->sourceEndian);
    u32Endian = ~u32Endian & 0xf;
    DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_PIC_SRC_FORMAT,
                         (s32SrcFrameFormat & 7) | (s32PackedFormat << 2) | (1 << 5) | (u32Endian << 6));

    VPU_WRITE_CMD_ADDR(u32CoreIdx, W5_CMD_ENC_PIC_CUSTOM_MAP_OPTION_ADDR, pstEncParam->customMapOpt.addrCustomMap);
    DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_PIC_CUSTOM_MAP_OPTION_PARAM,
                         (pstEncParam->customMapOpt.customRoiMapEnable & 1)
                             | ((pstEncParam->customMapOpt.roiAvgQp & 0x7f) << 1)
                             | ((pstEncParam->customMapOpt.customLambdaMapEnable & 1) << 8)
                             | ((pstEncParam->customMapOpt.customModeMapEnable & 1) << 9)
                             | ((pstEncParam->customMapOpt.customCoefDropEnable & 1) << 10)
                             | ((pstEncParam->customMapOpt.bCustomSmartVideoCodingEnable & 1) << 11));
    DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_PIC_LONGTERM_PIC,
                         (pstEncParam->useCurSrcAsLongtermPic & 1) | ((pstEncParam->useLongtermRef & 1) << 1)
                             | ((uint8)pstEncParam->s8QpOffset << 2));

    if (pstInst->codecMode == W_HEVC_ENC || pstInst->codecMode == W_AVC_ENC)
    {
        DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_PIC_WP_PIXEL_SIGMA_Y, pstEncParam->wpPixSigmaY & 0xffff);
        DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_PIC_WP_PIXEL_SIGMA_C,
                             (pstEncParam->wpPixSigmaCr << 16) | (pstEncParam->wpPixSigmaCb & 0xffff));
        DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_PIC_WP_PIXEL_MEAN_Y, pstEncParam->wpPixMeanY & 0xffff);
        DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_PIC_WP_PIXEL_MEAN_C,
                             (pstEncParam->wpPixMeanCr << 16) | (pstEncParam->wpPixMeanCb & 0xffff));
        VPU_WRITE_CMD_ADDR(u32CoreIdx, W5_CMD_ENC_PIC_PREFIX_SEI_NAL_ADDR, pstEncParam->prefix_sei_in.u64SeiDataAddr);
        DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_PIC_PREFIX_SEI_INFO, pstEncParam->prefix_sei_in.seiDataInfo.data);
        VPU_WRITE_CMD_ADDR(u32CoreIdx, 0x190, pstEncParam->prefix_sei_message.u64SeiDataAddr);
        DrvVcodecVdiWriteCmd(u32CoreIdx, 0x194, pstEncParam->prefix_sei_message.seiDataInfo.data);
        DrvVcodecVdiWriteCmd(u32CoreIdx, 0x19c, (pstEncParam->u16Gradient << 8) | pstEncParam->u8MdPercentage);
    }

    DrvVcodecVdiWriteCmd(u32CoreIdx, 0x1b0, pstEncParam->u32CmdqBuffMiuAddrStart);
    DrvVcodecVdiWriteCmd(u32CoreIdx, 0x1b4, pstEncParam->u32CmdqBuffMiuAddrEnd);
    DrvVcodecVdiWriteCmd(u32CoreIdx, 0x1b8, pstEncParam->u32CmdqRegBank);

    if (pstOpenInfo->EncStdParam.waveParam.eDeCompressMode == E_INPUT_COMPRESS_MODE_VFC)
        u32RegVal = (pstSrcFrame->u32DeCompressStride & 0x3ff) << 16;
    else
        u32RegVal = 1;
    DrvVcodecVdiWriteCmd(u32CoreIdx, 0x1bc, u32RegVal);

    DrvVcodecVdiWriteCmd(pstInst->coreIdx, 0x1c0, pstEncParam->u32FireIdx);
    DrvVcodecVdiWriteCmd(pstInst->coreIdx, 0x1c4, pstEncParam->u32DumpRegIdx);
    pstEncInfo->u32FireIdx = pstEncParam->u32FireIdx;

    DrvVcodecVdiWriteCmd(pstInst->coreIdx, W5_CMD_INSTANCE_INFO,
                         (pstInst->codecMode << 16) | (pstInst->instIndex & 0xffff));
    DrvVcodecVdiWriteCmd(pstInst->coreIdx, W5_COMMAND, W5_ENC_PIC);
    _DrvVcodecWave5UpdateCmdBufferWrPtr(pstInst->coreIdx);

    return RETCODE_SUCCESS;
}

RetType DrvVcodecWave5VpuEncGetResult(CodecInst *pstInst, EncOutputInfo *pstEncOutputInfo)
{
    EncInfo *      pstEncInfo      = &pstInst->CodecInfo->encInfo;
    codec3_info_t *pstCodec3Device = DrvVcodecVdiGetDeviceInfo(pstInst->coreIdx);
    uint32         u32RegVal;

    VPU_FLUSH(pstCodec3Device, pstEncInfo->vbDumpReg.pVirtAddr, VPU_DUMP_REG_SIZE);

    if (pstEncInfo->u32FireIdx != _DrvVcodecWave5VpuReadDumpReg(pstInst, 0x100)
        || (_DrvVcodecWave5VpuReadDumpReg(pstInst, 0x104) & 0xff) != 0)
    {
        VEN_ERR("%s:%d u32FireIdx=0x%x,0x%x u32DumpRegIndex=0x%X.\n", __FUNCTION__, 3797, pstEncInfo->u32FireIdx,
                _DrvVcodecWave5VpuReadDumpReg(pstInst, 0x100), _DrvVcodecWave5VpuReadDumpReg(pstInst, 0x104));
        return RETCODE_FAILURE;
    }

    if (_DrvVcodecWave5VpuReadDumpReg(pstInst, W5_RET_SUCCESS) == 0)
    {
        u32RegVal = _DrvVcodecWave5VpuReadDumpReg(pstInst, W5_RET_FAIL_REASON);
        if (u32RegVal == WAVE5_SYSERR_QUEUEING_FAIL)
            return RETCODE_QUERY_FAILURE;

        VEN_ERR("%s FAIL_REASON = 0x%x\n", __FUNCTION__, u32RegVal);
        if (u32RegVal == WAVE5_SYSERR_RESULT_NOT_READY)
            return RETCODE_REPORT_NOT_READY;
        else if (u32RegVal == WAVE5_SYSERR_ACCESS_VIOLATION_HW)
            return RETCODE_MEMORY_ACCESS_VIOLATION;
        else if (u32RegVal == WAVE5_SYSERR_WATCHDOG_TIMEOUT)
            return RETCODE_VPU_RESPONSE_TIMEOUT;
        else if (u32RegVal == WAVE5_SYSERR_TEMP_SEC_BUF_OVERFLOW)
            return RETCODE_ERROR_FW_FATAL;
        else
            return RETCODE_QUERY_FAILURE;
    }

    u32RegVal                      = _DrvVcodecWave5VpuReadDumpReg(pstInst, W5_RET_QUEUE_STATUS);
    pstEncInfo->instanceQueueCount = (u32RegVal >> 16) & 0xff;
    pstEncInfo->reportQueueCount   = u32RegVal & 0xffff;

    if (_DrvVcodecWave5VpuReadDumpReg(pstInst, W5_RET_ENC_ENCODING_SUCCESS) == 0)
    {
        pstEncOutputInfo->errorReason = _DrvVcodecWave5VpuReadDumpReg(pstInst, W5_RET_ENC_ERR_INFO);
        if (pstEncOutputInfo->errorReason == WAVE5_SYSERR_ENC_VLC_BUF_FULL)
            return RETCODE_VLC_BUF_FULL;
        else
            return RETCODE_FAILURE;
    }

    pstEncOutputInfo->warnInfo        = _DrvVcodecWave5VpuReadDumpReg(pstInst, W5_RET_ENC_WARN_INFO);
    pstEncOutputInfo->dropCnt         = _DrvVcodecWave5VpuReadDumpReg(pstInst, 0x190);
    pstEncOutputInfo->u8SclFrmIdx     = _DrvVcodecWave5VpuReadDumpReg(pstInst, 0x1a8);
    pstEncOutputInfo->eOverflowStatus = _DrvVcodecWave5VpuReadDumpReg(pstInst, 0x1ac);
    pstEncOutputInfo->encPicCnt       = _DrvVcodecWave5VpuReadDumpReg(pstInst, W5_RET_ENC_PIC_NUM);
    pstEncOutputInfo->picType         = _DrvVcodecWave5VpuReadDumpReg(pstInst, W5_RET_ENC_PIC_TYPE) & 0xffff;
    pstEncOutputInfo->encNuts         = _DrvVcodecWave5VpuReadDumpReg(pstInst, W5_RET_ENC_VCL_NUT);
    pstEncOutputInfo->encNuts1        = _DrvVcodecWave5VpuReadDumpReg(pstInst, 0x160);
    pstEncOutputInfo->reconFrameIndex = _DrvVcodecWave5VpuReadDumpReg(pstInst, W5_RET_ENC_PIC_IDX);
    if (pstEncOutputInfo->reconFrameIndex >= 0 && pstEncOutputInfo->reconFrameIndex < ARRAY_SIZE(pstEncInfo->frameBufPool))
        pstEncOutputInfo->reconFrame = pstEncInfo->frameBufPool[pstEncOutputInfo->reconFrameIndex];

    pstEncOutputInfo->isSvcLayerEL = _DrvVcodecWave5VpuReadDumpReg(pstInst, W5_RET_ENC_SVC_LAYER);
    if (pstEncInfo->openInfo->EncStdParam.waveParam.svcEnable == 1 && pstEncOutputInfo->isSvcLayerEL == 0)
    {
        if (pstEncOutputInfo->reconFrameIndex >= 0
            && pstEncOutputInfo->reconFrameIndex + pstEncInfo->frmBuffersNum < ARRAY_SIZE(pstEncInfo->frameBufPool))
            pstEncOutputInfo->reconFrame =
                pstEncInfo->frameBufPool[pstEncOutputInfo->reconFrameIndex + pstEncInfo->frmBuffersNum];
    }

    pstEncOutputInfo->numOfSlices         = _DrvVcodecWave5VpuReadDumpReg(pstInst, W5_RET_ENC_PIC_SLICE_NUM);
    pstEncOutputInfo->picSkipped          = _DrvVcodecWave5VpuReadDumpReg(pstInst, W5_RET_ENC_PIC_SKIP);
    pstEncOutputInfo->numOfIntra          = _DrvVcodecWave5VpuReadDumpReg(pstInst, W5_RET_ENC_PIC_NUM_INTRA);
    pstEncOutputInfo->numOfMerge          = _DrvVcodecWave5VpuReadDumpReg(pstInst, W5_RET_ENC_PIC_NUM_MERGE);
    pstEncOutputInfo->numOfSkipBlock      = _DrvVcodecWave5VpuReadDumpReg(pstInst, W5_RET_ENC_PIC_NUM_SKIP);
    pstEncOutputInfo->bitstreamWrapAround = 0;

    pstEncOutputInfo->avgCtuQp       = _DrvVcodecWave5VpuReadDumpReg(pstInst, W5_RET_ENC_PIC_AVG_CTU_QP);
    pstEncOutputInfo->encPicByte     = _DrvVcodecWave5VpuReadDumpReg(pstInst, W5_RET_ENC_PIC_BYTE);
    pstEncOutputInfo->encGopPicIdx   = _DrvVcodecWave5VpuReadDumpReg(pstInst, W5_RET_ENC_GOP_PIC_IDX);
    pstEncOutputInfo->encPicPoc      = _DrvVcodecWave5VpuReadDumpReg(pstInst, W5_RET_ENC_PIC_POC);
    pstEncOutputInfo->encSrcIdx      = _DrvVcodecWave5VpuReadDumpReg(pstInst, W5_RET_ENC_USED_SRC_IDX);
    pstEncOutputInfo->releaseSrcFlag = _DrvVcodecWave5VpuReadDumpReg(pstInst, W5_RET_ENC_SRC_BUF_FLAG);

    pstEncInfo->streamWriteAddr = _DrvVcodecWave5VpuReadDumpReg(pstInst, pstEncInfo->streamWriteAddrReg)
                                  + DrvVcodecVdiGetBaseAddr(pstInst->coreIdx);
    pstEncInfo->streamReadAddr = _DrvVcodecWave5VpuReadDumpReg(pstInst, pstEncInfo->streamReadAddrReg)
                                 + DrvVcodecVdiGetBaseAddr(pstInst->coreIdx);

    pstEncOutputInfo->picDistortionLow  = _DrvVcodecWave5VpuReadDumpReg(pstInst, W5_RET_ENC_PIC_DIST_LOW);
    pstEncOutputInfo->picDistortionHigh = _DrvVcodecWave5VpuReadDumpReg(pstInst, W5_RET_ENC_PIC_DIST_HIGH);

    pstEncOutputInfo->bitstreamBuffer = _DrvVcodecWave5VpuReadDumpReg(pstInst, pstEncInfo->streamReadAddrReg)
                                        + DrvVcodecVdiGetBaseAddr(pstInst->coreIdx);
    pstEncOutputInfo->rdPtr = pstEncInfo->streamReadAddr;
    pstEncOutputInfo->wrPtr = pstEncInfo->streamWriteAddr;

    if (pstEncOutputInfo->reconFrameIndex >= 0 || pstEncOutputInfo->reconFrameIndex == -3)
        pstEncOutputInfo->bitstreamSize = pstEncOutputInfo->encPicByte;
    else
        pstEncOutputInfo->bitstreamSize = 0;

    pstEncOutputInfo->encHostCmdTick      = _DrvVcodecWave5VpuReadDumpReg(pstInst, W5_RET_ENC_HOST_CMD_TICK);
    pstEncOutputInfo->encPrepareStartTick = _DrvVcodecWave5VpuReadDumpReg(pstInst, W5_RET_ENC_PREPARE_START_TICK);
    pstEncOutputInfo->encPrepareEndTick   = _DrvVcodecWave5VpuReadDumpReg(pstInst, W5_RET_ENC_PREPARE_END_TICK);
    pstEncOutputInfo->encProcessingStartTick =
        _DrvVcodecWave5VpuReadDumpReg(pstInst, W5_RET_ENC_PROCESSING_START_TICK);
    pstEncOutputInfo->encProcessingEndTick = _DrvVcodecWave5VpuReadDumpReg(pstInst, W5_RET_ENC_PROCESSING_END_TICK);
    pstEncOutputInfo->encEncodeStartTick   = _DrvVcodecWave5VpuReadDumpReg(pstInst, W5_RET_ENC_ENCODING_START_TICK);
    pstEncOutputInfo->encEncodeEndTick     = _DrvVcodecWave5VpuReadDumpReg(pstInst, W5_RET_ENC_ENCODING_END_TICK);
    pstEncOutputInfo->encVceSppHwTickLow   = _DrvVcodecWave5VpuReadDumpReg(pstInst, 0x160);
    pstEncOutputInfo->encVceSppHwTickHigh  = _DrvVcodecWave5VpuReadDumpReg(pstInst, 0x140);

    if (pstEncInfo->firstCycleCheck == 0)
    {
        pstEncOutputInfo->frameCycle =
            (pstEncOutputInfo->encEncodeEndTick - pstEncOutputInfo->encHostCmdTick) * pstEncInfo->cyclePerTick;
        pstEncInfo->firstCycleCheck = 1;
    }
    else
    {
        pstEncOutputInfo->frameCycle =
            (pstEncOutputInfo->encEncodeEndTick - pstEncInfo->PrevEncodeEndTick) * pstEncInfo->cyclePerTick;
        if (pstEncInfo->PrevEncodeEndTick < pstEncOutputInfo->encHostCmdTick)
            pstEncOutputInfo->frameCycle =
                (pstEncOutputInfo->encEncodeEndTick - pstEncOutputInfo->encHostCmdTick) * pstEncInfo->cyclePerTick;
    }
    pstEncInfo->PrevEncodeEndTick = pstEncOutputInfo->encEncodeEndTick;
    pstEncOutputInfo->prepareCycle =
        (pstEncOutputInfo->encPrepareEndTick - pstEncOutputInfo->encPrepareStartTick) * pstEncInfo->cyclePerTick;
    pstEncOutputInfo->processing =
        (pstEncOutputInfo->encProcessingEndTick - pstEncOutputInfo->encProcessingStartTick) * pstEncInfo->cyclePerTick;
    pstEncOutputInfo->encodedCycle =
        (pstEncOutputInfo->encEncodeEndTick - pstEncOutputInfo->encEncodeStartTick) * pstEncInfo->cyclePerTick;

    return RETCODE_SUCCESS;
}

RetType DrvVcodecWave5VpuEncGetHeader(EncHandle pstEncHandle, EncHeaderParam *pstEncHeaderParam)
{
    uint32   u32CoreIdx = pstEncHandle->coreIdx;
    EncInfo *pstEncInfo = &pstEncHandle->CodecInfo->encInfo;
    uint32   u32RegVal;

    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_BS_START_ADDR, pstEncHeaderParam->buf);
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_BS_SIZE, pstEncHeaderParam->size);

    pstEncInfo->streamReadAddr       = pstEncHeaderParam->buf;
    pstEncInfo->streamWriteAddr      = pstEncHeaderParam->buf;
    pstEncInfo->startOfStreamBufAddr = pstEncHeaderParam->buf;
    pstEncInfo->streamBufSize        = pstEncHeaderParam->size;
    pstEncInfo->endOfStreamBufAddr   = pstEncHeaderParam->buf + pstEncHeaderParam->size;

    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_PIC_USE_SEC_AXI,
                              (pstEncInfo->stImiBufferInfo.u.wave.useEncImdEnable << 9)
                                  | (pstEncInfo->stImiBufferInfo.u.wave.useEncRdoEnable << 11)
                                  | (pstEncInfo->stImiBufferInfo.u.wave.useEncLfEnable << 15));
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_PIC_CODE_OPTION, pstEncHeaderParam->headerType);
    DrvVcodecVdiWriteRegister(u32CoreIdx, W5_CMD_ENC_PIC_SRC_PIC_IDX, 0);

    DrvVcodecWave5BitIssueCommand(pstEncHandle, W5_ENC_PIC);
    if (DrvVcodecVdiWaitVpuBusy(pstEncHandle->coreIdx, g_u32VpuBusyTimeout, W5_VPU_BUSY_STATUS) == -1)
        return RETCODE_VPU_RESPONSE_TIMEOUT;

    u32RegVal                      = DrvVcodecVdiReadRegister(pstEncHandle->coreIdx, W5_RET_QUEUE_STATUS);
    pstEncInfo->instanceQueueCount = (u32RegVal >> 16) & 0xff;
    pstEncInfo->reportQueueCount   = u32RegVal & 0xffff;

    if (DrvVcodecVdiReadRegister(pstEncHandle->coreIdx, W5_RET_SUCCESS) == 0)
    {
        u32RegVal = DrvVcodecVdiReadRegister(pstEncHandle->coreIdx, W5_RET_FAIL_REASON);
        if (u32RegVal == WAVE5_SYSERR_QUEUEING_FAIL)
            return RETCODE_QUEUEING_FAILURE;

        VEN_ERR("%s FAIL_REASON = 0x%x\n", __FUNCTION__, u32RegVal);
        if (u32RegVal == WAVE5_SYSERR_ACCESS_VIOLATION_HW)
            return RETCODE_MEMORY_ACCESS_VIOLATION;
        else if (u32RegVal == WAVE5_SYSERR_WATCHDOG_TIMEOUT)
            return RETCODE_VPU_RESPONSE_TIMEOUT;
        else if (u32RegVal == WAVE5_SYSERR_TEMP_SEC_BUF_OVERFLOW)
            return RETCODE_ERROR_FW_FATAL;
        else
            return RETCODE_FAILURE;
    }

    return RETCODE_SUCCESS;
}

RetType DrvVcodecWave5VpuEncFiniSeq(CodecInst *pstInst)
{
    DrvVcodecWave5BitIssueCommand(pstInst, W5_DESTROY_INSTANCE);
    if (DrvVcodecVdiWaitVpuBusy(pstInst->coreIdx, g_u32VpuBusyTimeout, W5_VPU_BUSY_STATUS) == -1)
        return RETCODE_VPU_RESPONSE_TIMEOUT;

    if (DrvVcodecVdiReadRegister(pstInst->coreIdx, W5_RET_SUCCESS) == 0)
    {
        if (DrvVcodecVdiReadRegister(pstInst->coreIdx, W5_RET_FAIL_REASON) == WAVE5_SYSERR_VPU_STILL_RUNNING)
            return RETCODE_VPU_STILL_RUNNING;
        else
            return RETCODE_FAILURE;
    }

    return RETCODE_SUCCESS;
}

RetType DrvVcodecWave5VpuEncParaChange(EncHandle pstEncHandle, EncOpenInfo *pstEncOpenInfo)
{
    uint32        u32CoreIdx = pstEncHandle->coreIdx;
    EncWaveParam *pstParam   = &pstEncOpenInfo->EncStdParam.waveParam;
    uint32        u32RegVal;

    if (!_DrvVcodecWave5CheckCmdBufferValid(u32CoreIdx))
        return RETCODE_QUEUEING_FAILURE;

    DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_SEQ_SET_PARAM_OPTION, 0x10);
    DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_SEQ_SET_PARAM_ENABLE, pstEncOpenInfo->u32EnableOption);

    if (pstEncOpenInfo->u32EnableOption & (1 << 0))
        DrvVcodecVdiWriteCmd(
            u32CoreIdx, W5_CMD_ENC_SEQ_PPS_PARAM,
            ((pstParam->constIntraPredFlag & 1) << 1) | ((pstParam->lfCrossSliceBoundaryEnable & 1) << 2)
                | ((pstParam->weightPredEnable & 1) << 3) | ((pstParam->disableDeblk & 1) << 5)
                | ((pstParam->betaOffsetDiv2 & 0xf) << 6) | ((pstParam->tcOffsetDiv2 & 0xf) << 10)
                | ((pstParam->chromaCbQpOffset & 0x1f) << 14) | ((pstParam->chromaCrQpOffset & 0x1f) << 19)
                | ((pstParam->transform8x8Enable & 1) << 29) | ((pstParam->entropyCodingMode & 1) << 30));

    if (pstEncOpenInfo->u32EnableOption & (1 << 1))
        DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_SEQ_INTRA_PARAM,
                             ((pstParam->intraQP & 0x3f) << 3) | ((pstParam->pframeQP & 0x3f) << 9)
                                 | (pstParam->intraPeriod << 16));

    if (pstEncOpenInfo->u32EnableOption & (1 << 2))
        DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_SEQ_RC_FRAME_RATE, pstEncOpenInfo->frameRateInfo);

    if (pstEncOpenInfo->u32EnableOption & (1 << 7))
        DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_SEQ_REALTIME_FPS, pstEncOpenInfo->u32RealtimeFps);

    if (pstEncOpenInfo->u32EnableOption & (1 << 3))
        DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_SEQ_SPS_PARAM, pstParam->profile);

    if (pstEncOpenInfo->encodeVuiRbsp && (pstEncOpenInfo->u32EnableOption & (1 << 5))
        && pstEncOpenInfo->vuiRbspDataAddr && pstEncOpenInfo->vuiRbspDataSize)
    {
        VPU_WRITE_CMD_ADDR(u32CoreIdx, 0x188, pstEncOpenInfo->vuiRbspDataAddr);
        DrvVcodecVdiWriteCmd(u32CoreIdx, 0x18c, pstEncOpenInfo->vuiRbspDataSize);
    }
    else
    {
        DrvVcodecVdiWriteCmd(u32CoreIdx, 0x188, 0);
        DrvVcodecVdiWriteCmd(u32CoreIdx, 0x18c, 0);
    }

    if (pstEncOpenInfo->u32EnableOption & (1 << 4))
    {
        DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_SEQ_RC_WEIGHT_PARAM,
                             ((uint8)pstEncOpenInfo->s8IQpDelta)
                                 | ((pstEncOpenInfo->bitrateChangePosition & 0x7f) << 8)
                                 | ((pstEncOpenInfo->u32MaxIPProp & 0xff) << 15)
                                 | ((pstEncOpenInfo->u32MinStillPercent & 0x7f) << 23)
                                 | (pstEncOpenInfo->u8GradientLevel << 30));
        DrvVcodecVdiWriteCmd(u32CoreIdx, 0x1bc, pstEncOpenInfo->u32MaxIFrmSize);
        DrvVcodecVdiWriteCmd(u32CoreIdx, 0x1c0, pstEncOpenInfo->u32MaxPFrmSize);
        DrvVcodecVdiWriteCmd(u32CoreIdx, 0x180, pstEncOpenInfo->u32IFrmSizeThr);
        DrvVcodecVdiWriteCmd(u32CoreIdx, 0x1b8, pstEncOpenInfo->u32PFrmSizeThr);
        DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_SEQ_ROT_PARAM, (pstEncOpenInfo->u8MaxStillQp & 0x3f) << 5);
    }

    if (pstEncOpenInfo->u32EnableOption & (1 << 8))
    {
        if (pstEncOpenInfo->bSmartVideoCodingEnable)
            DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_SEQ_RC_TARGET_RATE, pstEncOpenInfo->u32SmartVideoCodingBitRate);
        else
            DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_SEQ_RC_TARGET_RATE, pstEncOpenInfo->bitRate);
    }

    if (pstEncOpenInfo->u32EnableOption & (1 << 9))
    {
        if (pstEncHandle->codecMode == W_AVC_ENC)
            u32RegVal = pstParam->mbLevelRcEnable;
        else
            u32RegVal = pstParam->cuLevelRCEnable;
        DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_SEQ_RC_PARAM,
                             (pstEncOpenInfo->rcEnable & 1) | ((u32RegVal & 1) << 1)
                                 | ((pstParam->hvsQPEnable & 1) << 2) | ((pstParam->hvsQpScale & 0xf) << 4)
                                 | ((pstParam->bitAllocMode & 1) << 8) | ((pstEncOpenInfo->rcMode & 0xf) << 9)
                                 | ((pstParam->roiEnable & 1) << 13) | ((pstParam->initialRcQp & 0x3f) << 14)
                                 | ((pstEncOpenInfo->vbvBufferSize / 10) << 20));
    }

    if (pstEncOpenInfo->u32EnableOption & (1 << 10))
    {
        DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_SEQ_RC_MIN_MAX_QP,
                             (pstParam->minQpI & 0x3f) | ((pstParam->maxQpI & 0x3f) << 6)
                                 | ((pstParam->maxDeltaQp & 0x3f) << 12)
                                 | ((pstEncOpenInfo->u32MotionSensitivity & 0xff) << 18)
                                 | (pstEncOpenInfo->u8MotionResponseLevel << 26));
        DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_SEQ_RC_INTER_MIN_MAX_QP,
                             (pstParam->minQpP & 0x3f) | ((pstParam->maxQpP & 0x3f) << 6)
                                 | ((pstParam->minQpB & 0x3f) << 12) | ((pstParam->maxQpB & 0x3f) << 18)
                                 | ((pstEncOpenInfo->u8MdDownSpeedRatio & 0xf) << 24)
                                 | (pstEncOpenInfo->u8StillBitrateCompensate << 28));
    }

    if (pstEncOpenInfo->u32EnableOption & (1 << 11))
    {
        DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_SEQ_RC_BIT_RATIO_LAYER_0_3,
                             (pstParam->fixedBitRatio[0] & 0xff) | ((pstParam->fixedBitRatio[1] & 0xff) << 8)
                                 | ((pstParam->fixedBitRatio[2] & 0xff) << 16) | (pstParam->fixedBitRatio[3] << 24));
        DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_SEQ_RC_BIT_RATIO_LAYER_4_7,
                             (pstParam->fixedBitRatio[4] & 0xff) | ((pstParam->fixedBitRatio[5] & 0xff) << 8)
                                 | ((pstParam->fixedBitRatio[6] & 0xff) << 16) | (pstParam->fixedBitRatio[7] << 24));
    }

    if (pstEncOpenInfo->u32EnableOption & (1 << 18))
        DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_SEQ_RDO_PARAM,
                             ((pstParam->rdoSkip & 1) << 2) | ((pstParam->lambdaScalingEnable & 1) << 3)
                                 | ((pstParam->coefClearDisable & 1) << 4) | ((pstParam->cuSizeMode & 7) << 5)
                                 | ((pstParam->intraNxNEnable & 1) << 8) | ((pstParam->maxNumMerge & 3) << 18)
                                 | ((pstParam->customMDEnable & 1) << 20) | ((pstParam->customLambdaEnable & 1) << 21));

    if (pstEncOpenInfo->u32EnableOption & (1 << 6))
    {
        if (pstEncHandle->codecMode == W_AVC_ENC)
            DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_SEQ_INTRA_REFRESH,
                                 (pstParam->intraMbRefreshArg << 16) | (pstParam->intraMbRefreshMode & 7));
        else
            DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_SEQ_INTRA_REFRESH,
                                 (pstParam->intraRefreshArg << 16) | (pstParam->intraRefreshMode & 7));
    }

    if (pstEncOpenInfo->u32EnableOption & (1 << 16))
    {
        if (pstEncHandle->codecMode == W_HEVC_ENC)
            DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_SEQ_INDEPENDENT_SLICE,
                                 (pstParam->independSliceModeArg << 16) | (pstParam->independSliceMode & 7));
        else if (pstEncHandle->codecMode == W_AVC_ENC)
            DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_SEQ_INDEPENDENT_SLICE,
                                 (pstParam->avcSliceArg << 16) | (pstParam->avcSliceMode & 7));
    }

    if (pstEncHandle->codecMode == W_HEVC_ENC && (pstEncOpenInfo->u32EnableOption & (1 << 17)))
        DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_SEQ_DEPENDENT_SLICE,
                             (pstParam->dependSliceModeArg << 16) | (pstParam->dependSliceMode & 7));

    if (pstEncHandle->codecMode == W_HEVC_ENC && (pstEncOpenInfo->u32EnableOption & (1 << 19)))
    {
        DrvVcodecVdiWriteCmd(
            u32CoreIdx, W5_CMD_ENC_SEQ_NR_PARAM,
            (pstParam->nrYEnable & 1) | ((pstParam->nrCbEnable & 1) << 1) | ((pstParam->nrCrEnable & 1) << 2)
                | ((pstParam->nrNoiseEstEnable & 1) << 3) | ((pstParam->nrNoiseSigmaY & 0xff) << 4)
                | ((pstParam->nrNoiseSigmaCb & 0xff) << 12) | ((pstParam->nrNoiseSigmaCr & 0xff) << 20));
        DrvVcodecVdiWriteCmd(
            u32CoreIdx, W5_CMD_ENC_SEQ_NR_WEIGHT,
            (pstParam->nrIntraWeightY & 0x1f) | ((pstParam->nrIntraWeightCb & 0x1f) << 5)
                | ((pstParam->nrIntraWeightCr & 0x1f) << 10) | ((pstParam->nrInterWeightY & 0x1f) << 15)
                | ((pstParam->nrInterWeightCb & 0x1f) << 20) | ((pstParam->nrInterWeightCr & 0x1f) << 25));
    }

    if (pstEncOpenInfo->u32EnableOption & (1 << 20))
        DrvVcodecVdiWriteCmd(
            u32CoreIdx, W5_CMD_ENC_SEQ_BG_PARAM,
            ((pstParam->bgThrDiff & 0x1ff) << 1) | ((pstParam->bgThrMeanDiff & 0xff) << 10)
                | ((pstParam->bgLambdaQp & 0x3f) << 18) | ((pstParam->bgDeltaQp & 0x1f) << 24)
                | ((pstEncHandle->codecMode == W_AVC_ENC) ? ((pstParam->s2fmeDisable & 1) << 29) : 0));

    if (pstEncHandle->codecMode == W_HEVC_ENC && (pstEncOpenInfo->u32EnableOption & (1 << 21)))
    {
        DrvVcodecVdiWriteCmd(
            u32CoreIdx, W5_CMD_ENC_SEQ_CUSTOM_MD_PU04,
            (pstParam->pu04DeltaRate & 0xff) | ((pstParam->pu04IntraPlanarDeltaRate & 0xff) << 8)
                | ((pstParam->pu04IntraDcDeltaRate & 0xff) << 16) | (pstParam->pu04IntraAngleDeltaRate << 24));
        DrvVcodecVdiWriteCmd(
            u32CoreIdx, W5_CMD_ENC_SEQ_CUSTOM_MD_PU32,
            (pstParam->pu32DeltaRate & 0xff) | ((pstParam->pu32IntraPlanarDeltaRate & 0xff) << 8)
                | ((pstParam->pu32IntraDcDeltaRate & 0xff) << 16) | (pstParam->pu32IntraAngleDeltaRate << 24));
        DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_SEQ_CUSTOM_MD_CU08,
                             (pstParam->cu08IntraDeltaRate & 0xff) | ((pstParam->cu08InterDeltaRate & 0xff) << 8)
                                 | ((pstParam->cu08MergeDeltaRate & 0xff) << 16));
        DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_SEQ_CUSTOM_MD_CU16,
                             (pstParam->cu16IntraDeltaRate & 0xff) | ((pstParam->cu16InterDeltaRate & 0xff) << 8)
                                 | ((pstParam->cu16MergeDeltaRate & 0xff) << 16));
        DrvVcodecVdiWriteCmd(u32CoreIdx, W5_CMD_ENC_SEQ_CUSTOM_MD_CU32,
                             (pstParam->cu32IntraDeltaRate & 0xff) | ((pstParam->cu32InterDeltaRate & 0xff) << 8)
                                 | ((pstParam->cu32MergeDeltaRate & 0xff) << 16));
    }

    if (pstEncHandle->codecMode == W_HEVC_ENC && (pstEncOpenInfo->u32EnableOption & (1 << 22)))
        VPU_WRITE_CMD_ADDR(u32CoreIdx, W5_CMD_ENC_SEQ_CUSTOM_LAMBDA_ADDR, pstParam->customLambdaAddr);

    DrvVcodecVdiWriteCmd(pstEncHandle->coreIdx, W5_CMD_INSTANCE_INFO,
                         (pstEncHandle->codecMode << 16) | (pstEncHandle->instIndex & 0xffff));
    DrvVcodecVdiWriteCmd(pstEncHandle->coreIdx, W5_COMMAND, W5_ENC_SET_PARAM);
    _DrvVcodecWave5UpdateCmdBufferWrPtr(pstEncHandle->coreIdx);

    return RETCODE_SUCCESS;
}

RetType DrvVcodecWave5VpuGetSrcBufFlag(CodecInst *pstInst, uint32 *pu32Flag)
{
    if (_DrvVcodecWave5SendQuery(pstInst, GET_SRC_BUF_FLAG) != RETCODE_SUCCESS)
        return RETCODE_QUERY_FAILURE;

    *pu32Flag = DrvVcodecVdiReadRegister(pstInst->coreIdx, W5_RET_ENC_SRC_BUF_FLAG);

    return RETCODE_SUCCESS;
}

RetType DrvVcodecWave5VpuFlush(uint32 u32InternalCodec3DevId)
{
    VEN_MSG("%s:%d .\n", __FUNCTION__, 4880);
    _DrvVcodecWave5VpuQueryDebug(u32InternalCodec3DevId, QUERY_FLUSH_CACHE);

    return RETCODE_SUCCESS;
}

RetType DrvVcodecWave5VpuQueryStatus(uint32 u32InternalCodec3DevId)
{
    VEN_MSG("%s:%d .\n", __FUNCTION__, 4888);
    _DrvVcodecWave5VpuQueryDebug(u32InternalCodec3DevId, QUERY_GET_VPU_STATUS);

    return RETCODE_SUCCESS;
}
