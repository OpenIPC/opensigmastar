#include "../../../hal/i6b0/common/inc/mhve_def.h"
#include "../vdi/vdi.h"
#include "../vpuapi/vpuapi.h"
#include "../vpuapi/vpuapifunc.h"
#include "../vpuapi/wave/wave5_regdefine.h"
#include "cam_os_wrapper.h"
#include "../../common/inc/drv_venc_sys.h"
#include "mhal_venc_debug.h"
#include "../vpuapi/product.h"

#define VEN_LOG_LEVEL_ERR  0
#define VEN_LOG_LEVEL_INFO 3

#define VLOG(level, tag, fmt, ...)                                                                    \
    do                                                                                                \
    {                                                                                                 \
        if (ven_log_filters[ven_log_tag].log_level >= VEN_LOG_LEVEL_##level)                         \
            CamOsPrintf("[ven-" tag "][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##__VA_ARGS__); \
    } while (0)

#define VLOG_ERR(fmt, ...)  VLOG(ERR, "e", fmt, ##__VA_ARGS__)
#define VLOG_INFO(fmt, ...) VLOG(INFO, "i", fmt, ##__VA_ARGS__)

#define API_VERSION_MAJOR 5
#define API_VERSION_MINOR 5
#define API_VERSION_PATCH 58

#define PRODUCT_ID_512 2
#define PRODUCT_ID_520 3
#define PRODUCT_ID_515 4
#define PRODUCT_ID_525 5
#define PRODUCT_ID_521 6
#define PRODUCT_ID_517 7
#define PRODUCT_ID_W_SERIES(x) (x == PRODUCT_ID_512 || x == PRODUCT_ID_520 || x == PRODUCT_ID_515 || x == PRODUCT_ID_525 \
                                || x == PRODUCT_ID_521 || x == PRODUCT_ID_517)

#define MAX_NUM_VPU_CORE 1

#define W5_VCORE_BASE 0x8000

#define W5_VCPU_CUR_PC        0x0004
#define W5_VPU_PDBG_CTRL      0x0014
#define W5_VPU_PDBG_RDATA_REG 0x001C
#define W5_CMD_INSTANCE_INFO  0x0110
#define W5_BS_OPTION          0x0120
#define W5_PRODUCT_NUMBER     0x1044

#define W5_INIT_VPU         0x0001
#define W5_WAKEUP_VPU       0x0002
#define W5_SLEEP_VPU        0x0004
#define W5_CREATE_INSTANCE  0x0008
#define W5_FLUSH_INSTANCE   0x0010
#define W5_DESTROY_INSTANCE 0x0020
#define W5_INIT_SEQ         0x0040
#define W5_SET_FB           0x0080
#define W5_DEC_PIC          0x0100
#define W5_ENC_SET_PARAM    0x0200
#define W5_QUERY            0x4000
#define W5_UPDATE_BS        0x8000
#define W5_RESET_VPU        0x10000

#define WAVE5_SPECERR_OVER_PICTURE_WIDTH_SIZE  0x00004000
#define WAVE5_SPECERR_OVER_PICTURE_HEIGHT_SIZE 0x00004001
#define WAVE5_SPECERR_OVER_CHROMA_FORMAT       0x00004002
#define WAVE5_SPECERR_OVER_BIT_DEPTH           0x00004003
#define WAVE5_ETCERR_INIT_SEQ_SPS_NOT_FOUND    0x00005000
#define WAVE5_SPECWARN_OVER_PROFILE            0x00100000
#define WAVE5_ETCWARN_INIT_SEQ_VCL_NOT_FOUND   0x00010000

#define VCORE_DBG_ADDR(__vCoreIdx)  (0x8000 + (0x1000 * __vCoreIdx) + 0x300)
#define VCORE_DBG_DATA(__vCoreIdx)  (0x8000 + (0x1000 * __vCoreIdx) + 0x304)
#define VCORE_DBG_READY(__vCoreIdx) (0x8000 + (0x1000 * __vCoreIdx) + 0x308)

void InitializeDebugEnv(uint32 options);
void ReleaseDebugEnv(void);
RetType PrintVpuProductInfo(uint32 coreIdx, VpuAttr *productInfo);
void codec3_irb_write_register(long unsigned int coreIdx, unsigned int vcore_idx, unsigned int irb_addr, unsigned int irb_data);
unsigned int codec3_irb_read_register(long unsigned int coreIdx, unsigned int vcore_idx, unsigned int irb_addr);
uint32 ReadRegVCE(uint32 coreIdx, uint32 vce_core_idx, uint32 vce_addr);
void WriteRegVCE(uint32 coreIdx, uint32 vce_core_idx, uint32 vce_addr, uint32 udata);
static inline void DisplayVceEncDebugCommon521(int coreIdx, int vcore_idx, int set_mode, int debug0, int debug1, int debug2);
static inline void DisplayVceEncDebugMode2(int core_idx, int vcore_idx, int set_mode, int *debug);
static inline void DisplayVceEncReadVCE(int coreIdx, int vcore_idx);
void PrintWave5xxDecSppStatus(uint32 coreIdx);
void PrintVpuStatus(uint32 coreIdx, uint32 productId);
void PrintDecVpuStatus(DecHandle handle);
void PrintEncVpuStatus(EncHandle handle);
void HandleEncoderError(EncHandle handle, uint32 encPicCnt, EncOutputInfo *outputInfo);
void HandleDecoderError(DecHandle handle, uint32 frameIdx, DecOutputInfo *outputInfo);
inline void PrintMemoryAccessViolationReason(uint32 coreIdx, void *outp);
int32 HandleDecInitSequenceError(DecHandle handle, uint32 productId, DecOpenInfo *openInfo, DecInitParam *seqInfo, RetType apiErrorCode);
void codec3_make_log(long unsigned int coreIdx, const char *str, int step);
void codec3_log(long unsigned int coreIdx, int cmd, int step);
void print_busy_timeout_status(uint32 coreIdx, uint32 product_code, uint32 pc);
void wave5xx_vcore_status(uint32 coreIdx);
void wave5xx_bpu_status(uint32 coreIdx);
void codec3_print_vpu_status_enc(long unsigned int coreIdx);
void codec3_print_vpu_status_dec(long unsigned int coreIdx);
void wave5xx_vcpu_status(long unsigned int coreIdx);
void codec3_print_vpu_status(long unsigned int coreIdx);
void ChekcAndPrintDebugInfo(VpuHandle handle, uint32 isEnc, RetType result);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_DEBUG;

void InitializeDebugEnv(uint32 options)
{
}

void ReleaseDebugEnv(void)
{
}

RetType PrintVpuProductInfo(uint32 coreIdx, VpuAttr *productInfo)
{
    RetType ret = RETCODE_SUCCESS;

    if ((ret = VPU_GetProductInfo(coreIdx, productInfo)) != RETCODE_SUCCESS)
    {
        PrintVpuStatus(coreIdx, productInfo->productId);
        return ret;
    }

    VLOG_INFO("VPU coreNum : [%d]\n", coreIdx);
    VLOG_INFO("Firmware : CustomerCode: %04x | version : rev.%d\n", productInfo->customerId, productInfo->fwVersion);
    VLOG_INFO("Hardware : %04x\n", productInfo->productId);
    VLOG_INFO("API      : %d.%d.%d\n\n", API_VERSION_MAJOR, API_VERSION_MINOR, API_VERSION_PATCH);
    if (PRODUCT_ID_W_SERIES(productInfo->productId))
    {
        VLOG_INFO("productId       : %08x\n", productInfo->productId);
        VLOG_INFO("fwVersion       : %08x(r%d)\n", productInfo->fwVersion, productInfo->fwVersion);
        VLOG_INFO("productName     : %s%4x\n", productInfo->productName, productInfo->productVersion);
        VLOG_INFO("==========================\n");
        VLOG_INFO("stdDef0          : %08x\n", productInfo->hwConfigDef0);
        VLOG_INFO("stdDef1          : %08x\n", productInfo->hwConfigDef1);
        VLOG_INFO("confFeature      : %08x\n", productInfo->hwConfigFeature);
        VLOG_INFO("configDate       : %08x\n", productInfo->hwConfigDate);
        VLOG_INFO("configRevision   : %08x\n", productInfo->hwConfigRev);
        VLOG_INFO("configType       : %08x\n", productInfo->hwConfigType);
        VLOG_INFO("==========================\n");
    }

    return ret;
}

void codec3_irb_write_register(long unsigned int coreIdx, unsigned int vcore_idx, unsigned int irb_addr, unsigned int irb_data)
{
    codec3_fio_write_register(coreIdx,vcore_idx * 0x1000 + 0x8078,irb_data);
    codec3_fio_write_register(coreIdx,vcore_idx * 0x1000 + 0x8074,irb_addr);
}

unsigned int codec3_irb_read_register(long unsigned int coreIdx, unsigned int vcore_idx, unsigned int irb_addr)
{
    u32 uVar1;

    codec3_fio_write_register(coreIdx,vcore_idx * 0x1000 + 0x8074,irb_addr | 0x110000);
    do
    {
        uVar1 = codec3_fio_read_register(coreIdx,vcore_idx * 0x1000 + 0x807c);
    } while ((uVar1 & 0x1) == 0);
    uVar1 = codec3_fio_read_register(coreIdx,vcore_idx * 0x1000 + 0x8078);
    return uVar1;
}

char dumpTime[200];

uint32 ReadRegVCE(uint32 coreIdx, uint32 vce_core_idx, uint32 vce_addr)
{
    u32 uVar1;
    int iVar2;

    iVar2 = (vce_core_idx + 8) * 0x1000;
    ClockGateEnable(coreIdx,1);
    codec3_fio_write_register(coreIdx,iVar2 + 0x308U,0);
    codec3_fio_write_register(coreIdx,iVar2 + 0x300,iVar2 + (vce_addr >> 2));
    uVar1 = codec3_fio_read_register(0,iVar2 + 0x308U);
    if (uVar1 == 1)
    {
        uVar1 = codec3_fio_read_register(0,iVar2 + 0x304);
    }
    else
    {
        if (-1 < ven_log_filters[0xb].log_level)
        {
            CamOsPrintf("[ven-e][%s] failed to read VCE register: %d, 0x%04x\n", ven_log_filters[0xb].tag_str,vce_core_idx,vce_addr);
        }
        uVar1 = 0xfffffffe;
    }
    ClockGateEnable(coreIdx,0);
    return uVar1;
}

void WriteRegVCE(uint32 coreIdx, uint32 vce_core_idx, uint32 vce_addr, uint32 udata)
{
    u32 uVar1;
    int iVar2;

    iVar2 = (vce_core_idx + 8) * 0x1000;
    ClockGateEnable(coreIdx,1);
    codec3_fio_write_register(coreIdx,iVar2 + 0x308U,0);
    codec3_fio_write_register(coreIdx,iVar2 + 0x304,udata);
    codec3_fio_write_register(coreIdx,iVar2 + 0x300,(vce_addr & 0x1ffff) >> 2);
    while (uVar1 = codec3_fio_read_register(0,iVar2 + 0x308U), uVar1 == 0xffffffff)
    {
        if (-1 < ven_log_filters[0xb].log_level)
            CamOsPrintf("[ven-e][%s] failed to write VCE register: 0x%04x\n", ven_log_filters[0xb].tag_str, vce_addr);
    }
    ClockGateEnable(coreIdx,0);
}

static inline void DisplayVceEncDebugCommon521(int coreIdx, int vcore_idx, int set_mode, int debug0, int debug1, int debug2)
{
    int reg_val;

    VLOG_ERR("---------------Common Debug INFO-----------------\n");

    WriteRegVCE(coreIdx, vcore_idx, set_mode, 0);

    reg_val = ReadRegVCE(coreIdx, vcore_idx, debug0);
    VLOG_ERR("\t- subblok_done    :  0x%x\n", (reg_val >> 23) & 0xff);
    VLOG_ERR("\t- pipe_on[4]      :  0x%x\n", (reg_val >> 20) & 0x1);
    VLOG_ERR("\t- cur_s2ime       :  0x%x\n", (reg_val >> 16) & 0xf);
    VLOG_ERR("\t- cur_pipe        :  0x%x\n", (reg_val >> 12) & 0xf);
    VLOG_ERR("\t- pipe_on[3:0]    :  0x%x\n", (reg_val >> 8) & 0xf);

    reg_val = ReadRegVCE(coreIdx, vcore_idx, debug1);
    VLOG_ERR("\t- i_avc_rdo_debug :  0x%x\n", (reg_val >> 31) & 0x1);
    VLOG_ERR("\t- curbuf_prp      :  0x%x\n", (reg_val >> 25) & 0xf);
    VLOG_ERR("\t- curbuf_s2       :  0x%x\n", (reg_val >> 21) & 0xf);
    VLOG_ERR("\t- curbuf_s0       :  0x%x\n", (reg_val >> 17) & 0xf);
    VLOG_ERR("\t- cur_s2ime_sel   :  0x%x\n", (reg_val >> 16) & 0x1);
    VLOG_ERR("\t- cur_mvp         :  0x%x\n", (reg_val >> 14) & 0x3);
    VLOG_ERR("\t- cmd_ready       :  0x%x\n", (reg_val >> 13) & 0x1);
    VLOG_ERR("\t- rc_ready        :  0x%x\n", (reg_val >> 12) & 0x1);
    VLOG_ERR("\t- pipe_cmd_cnt    :  0x%x\n", (reg_val >> 9) & 0x7);
    VLOG_ERR("\t- subblok_done    :  LF_PARAM 0x%x SFU 0x%x LF 0x%x RDO 0x%x IMD 0x%x FME 0x%x IME 0x%x\n",
             (reg_val >> 6) & 0x1, (reg_val >> 5) & 0x1, (reg_val >> 4) & 0x1, (reg_val >> 3) & 0x1,
             (reg_val >> 2) & 0x1, (reg_val >> 1) & 0x1, (reg_val >> 0) & 0x1);

    reg_val = ReadRegVCE(coreIdx, vcore_idx, debug2);
    VLOG_ERR("\t- cur_prp_dma_state :  0x%x\n", (reg_val >> 20) & 0x7);
    VLOG_ERR("\t- cur_prp_state     :  0x%x\n", (reg_val >> 18) & 0x3);
    VLOG_ERR("\t- main_ctu_xpos     :  0x%x\n", (reg_val >> 9) & 0x1ff);
    VLOG_ERR("\t- main_ctu_ypos     :  0x%x\n", (reg_val >> 0) & 0x1ff);
}

static inline void DisplayVceEncDebugMode2(int core_idx, int vcore_idx, int set_mode, int *debug)
{
    int reg_val;

    VLOG_ERR("----------- MODE 2 : ----------\n");

    WriteRegVCE(core_idx, vcore_idx, set_mode, 2);

    reg_val = ReadRegVCE(core_idx, vcore_idx, debug[7]);
    VLOG_ERR("\t- s2fme_info_full    :  0x%x\n", (reg_val >> 26) & 0x1);
    VLOG_ERR("\t- ime_cmd_ref_full   :  0x%x\n", (reg_val >> 25) & 0x1);
    VLOG_ERR("\t- ime_cmd_ctb_full   :  0x%x\n", (reg_val >> 24) & 0x1);
    VLOG_ERR("\t- ime_load_info_full :  0x%x\n", (reg_val >> 23) & 0x1);
    VLOG_ERR("\t- mvp_nb_info_full   :  0x%x\n", (reg_val >> 22) & 0x1);
    VLOG_ERR("\t- ime_final_mv_full  :  0x%x\n", (reg_val >> 21) & 0x1);
    VLOG_ERR("\t- ime_mv_full        :  0x%x\n", (reg_val >> 20) & 0x1);
    VLOG_ERR("\t- cur_fme_fsm[3:0]   :  0x%x\n", (reg_val >> 16) & 0xf);
    VLOG_ERR("\t- cur_s2me_fsm[3:0]  :  0x%x\n", (reg_val >> 12) & 0xf);
    VLOG_ERR("\t- cur_s2mvp_fsm[3:0] :  0x%x\n", (reg_val >> 8) & 0xf);
    VLOG_ERR("\t- cur_ime_fsm[3:0]   :  0x%x\n", (reg_val >> 4) & 0xf);
    VLOG_ERR("\t- cur_sam_fsm[3:0]   :  0x%x\n", (reg_val >> 0) & 0xf);
}

static inline void DisplayVceEncReadVCE(int coreIdx, int vcore_idx)
{
    int reg_val;

    VLOG_ERR("---------------DisplayVceEncReadVCE-----------------\n");
    reg_val = ReadRegVCE(coreIdx, vcore_idx, 0x0a6c);
    VLOG_ERR("\t- VCE_LF_PARAM             :  0x%x\n", reg_val);

    reg_val = ReadRegVCE(coreIdx, vcore_idx, 0x0b1c);
    VLOG_ERR("\t- VCE_BIN_WDMA_CUR_ADDR    :  0x%x\n", reg_val);
    reg_val = ReadRegVCE(coreIdx, vcore_idx, 0x0b20);
    VLOG_ERR("\t- VCE_BIN_PIC_PARAM        :  0x%x\n", reg_val);
    reg_val = ReadRegVCE(coreIdx, vcore_idx, 0x0b24);
    VLOG_ERR("\t- VCE_BIN_WDMA_BASE        :  0x%x\n", reg_val);
    reg_val = ReadRegVCE(coreIdx, vcore_idx, 0x0b28);
    VLOG_ERR("\t- VCE_BIN_WDMA_END         :  0x%x\n", reg_val);
}

void PrintWave5xxDecSppStatus(uint32 coreIdx)
{
    uint32 regVal;

    regVal = codec3_fio_read_register(coreIdx, 0x5000);
    VLOG_ERR("C_SDMA_LOAD_CMD    = 0x%x\n", regVal);
    regVal = codec3_fio_read_register(coreIdx, 0x5004);
    VLOG_ERR("C_SDMA_AUTO_MODE  = 0x%x\n", regVal);
    regVal = codec3_fio_read_register(coreIdx, 0x5008);
    VLOG_ERR("C_SDMA_START_ADDR  = 0x%x\n", regVal);
    regVal = codec3_fio_read_register(coreIdx, 0x500C);
    VLOG_ERR("C_SDMA_END_ADDR   = 0x%x\n", regVal);
    regVal = codec3_fio_read_register(coreIdx, 0x5010);
    VLOG_ERR("C_SDMA_ENDIAN     = 0x%x\n", regVal);
    regVal = codec3_fio_read_register(coreIdx, 0x5014);
    VLOG_ERR("C_SDMA_IRQ_CLEAR  = 0x%x\n", regVal);
    regVal = codec3_fio_read_register(coreIdx, 0x5018);
    VLOG_ERR("C_SDMA_BUSY       = 0x%x\n", regVal);
    regVal = codec3_fio_read_register(coreIdx, 0x501C);
    VLOG_ERR("C_SDMA_LAST_ADDR  = 0x%x\n", regVal);
    regVal = codec3_fio_read_register(coreIdx, 0x5020);
    VLOG_ERR("C_SDMA_SC_BASE_ADDR = 0x%x\n", regVal);

    regVal = codec3_fio_read_register(coreIdx, 0x5400);
    VLOG_ERR("C_SHU_INIT = 0x%x\n", regVal);
    regVal = codec3_fio_read_register(coreIdx, 0x5404);
    VLOG_ERR("C_SHU_SEEK_NXT_NAL = 0x%x\n", regVal);
    regVal = codec3_fio_read_register(coreIdx, 0x540C);
    VLOG_ERR("C_SHU_SATUS = 0x%x\n", regVal);
}

void PrintVpuStatus(uint32 coreIdx, uint32 productId)
{
}

void PrintDecVpuStatus(DecHandle handle)
{
    uint32 coreIdx;

    coreIdx = handle->coreIdx;
    ClockGateEnable(coreIdx,1);
    codec3_print_vpu_status(coreIdx);
    codec3_print_vpu_status_dec(coreIdx);
    ClockGateEnable(coreIdx,0);
}

void PrintEncVpuStatus(EncHandle handle)
{
    uint32 coreIdx;

    coreIdx = handle->coreIdx;
    ClockGateEnable(coreIdx,1);
    codec3_print_vpu_status(coreIdx);
    codec3_print_vpu_status_enc(coreIdx);
    ClockGateEnable(coreIdx,0);
}

void HandleEncoderError(EncHandle handle, uint32 encPicCnt, EncOutputInfo *outputInfo)
{
}

void HandleDecoderError(DecHandle handle, uint32 frameIdx, DecOutputInfo *outputInfo)
{
}

inline void PrintMemoryAccessViolationReason(uint32 coreIdx, void *outp)
{
}

int32 HandleDecInitSequenceError(DecHandle handle, uint32 productId, DecOpenInfo *openInfo, DecInitParam *seqInfo, RetType apiErrorCode)
{
    if (apiErrorCode == RETCODE_MEMORY_ACCESS_VIOLATION)
    {
        PrintMemoryAccessViolationReason(handle->coreIdx, NULL);
        return -1;
    }

    if (PRODUCT_ID_W_SERIES(productId))
    {
        if (seqInfo->seqInitErrReason == WAVE5_ETCERR_INIT_SEQ_SPS_NOT_FOUND)
        {
            return -2;
        }
        else
        {
            if (seqInfo->seqInitErrReason == WAVE5_SPECERR_OVER_PICTURE_WIDTH_SIZE)
            {
                VLOG_ERR("Not supported picture width: MAX_SIZE(8192): %d\n", seqInfo->picWidth);
            }
            if (seqInfo->seqInitErrReason == WAVE5_SPECERR_OVER_PICTURE_HEIGHT_SIZE)
            {
                VLOG_ERR("Not supported picture height: MAX_SIZE(8192): %d\n", seqInfo->picHeight);
            }
            if (seqInfo->seqInitErrReason == WAVE5_SPECERR_OVER_CHROMA_FORMAT)
            {
                VLOG_ERR("Not supported chroma idc: %d\n", seqInfo->chromaFormatIDC);
            }
            if (seqInfo->seqInitErrReason == WAVE5_SPECERR_OVER_BIT_DEPTH)
            {
                VLOG_ERR("Not supported Luma or Chroma bitdepth: L(%d), C(%d)\n", seqInfo->lumaBitdepth,
                         seqInfo->chromaBitdepth);
            }
            if (seqInfo->warnInfo == WAVE5_SPECWARN_OVER_PROFILE)
            {
                VLOG_INFO("SPEC over profile: %d\n", seqInfo->profile);
            }
            if (seqInfo->warnInfo == WAVE5_ETCWARN_INIT_SEQ_VCL_NOT_FOUND)
            {
                VLOG_INFO("VCL Not found : RD_PTR(0x%08x), WR_PTR(0x%08x)\n", seqInfo->rdPtr, seqInfo->wrPtr);
            }
            return -1;
        }
    }
    else
    {
        if (openInfo->bitstreamMode == BS_MODE_PIC_END && (seqInfo->seqInitErrReason & (1UL << 31)))
        {
            VLOG_ERR("SEQUENCE HEADER NOT FOUND\n");
            return -1;
        }
        else
        {
            return -1;
        }
    }
}

void codec3_make_log(long unsigned int coreIdx, const char *str, int step)
{
    uint32 val;

    val = codec3_read_register(coreIdx, W5_CMD_INSTANCE_INFO);
    val &= 0xffff;
    if (step == 1)
        VLOG_INFO("\n**%s start(%d)\n", str, val);
    else if (step == 2)
        VLOG_INFO("\n**%s timeout(%d)\n", str, val);
    else
        VLOG_INFO("\n**%s end(%d)\n", str, val);
}

void codec3_log(long unsigned int coreIdx, int cmd, int step)
{
    int i;
    int productId;

    if (coreIdx >= MAX_NUM_VPU_CORE)
        return;

    productId = VPU_GetProductId(coreIdx);

    if (PRODUCT_ID_W_SERIES(productId))
    {
        switch (cmd)
        {
            case W5_INIT_VPU:
                codec3_make_log(coreIdx, "INIT_VPU", step);
                break;
            case W5_ENC_SET_PARAM:
                codec3_make_log(coreIdx, "ENC_SET_PARAM", step);
                break;
            case W5_INIT_SEQ:
                codec3_make_log(coreIdx, "DEC INIT_SEQ", step);
                break;
            case W5_DESTROY_INSTANCE:
                codec3_make_log(coreIdx, "DESTROY_INSTANCE", step);
                break;
            case W5_DEC_PIC:
                codec3_make_log(coreIdx, "DEC_PIC(ENC_PIC)", step);
                break;
            case W5_SET_FB:
                codec3_make_log(coreIdx, "SET_FRAMEBUF", step);
                break;
            case W5_FLUSH_INSTANCE:
                codec3_make_log(coreIdx, "FLUSH INSTANCE", step);
                break;
            case W5_QUERY:
                codec3_make_log(coreIdx, "QUERY", step);
                break;
            case W5_SLEEP_VPU:
                codec3_make_log(coreIdx, "SLEEP_VPU", step);
                break;
            case W5_WAKEUP_VPU:
                codec3_make_log(coreIdx, "WAKEUP_VPU", step);
                break;
            case W5_UPDATE_BS:
                codec3_make_log(coreIdx, "UPDATE_BS", step);
                break;
            case W5_CREATE_INSTANCE:
                codec3_make_log(coreIdx, "CREATE_INSTANCE", step);
                break;
            default:
                codec3_make_log(coreIdx, "ANY_CMD", step);
                break;
        }
    }
    else
    {
        VLOG_ERR("Unknown product id : %08x\n", productId);
        return;
    }

    for (i = 0; i < 0x200; i = i + 16)
    {
        VLOG_INFO("0x%04xh: 0x%08x 0x%08x 0x%08x 0x%08x\n", i, codec3_read_register(coreIdx, i),
                  codec3_read_register(coreIdx, i + 4), codec3_read_register(coreIdx, i + 8),
                  codec3_read_register(coreIdx, i + 0xc));
    }

    if (PRODUCT_ID_W_SERIES(productId))
    {
        if (cmd == W5_INIT_VPU || cmd == W5_RESET_VPU || cmd == W5_CREATE_INSTANCE)
        {
            codec3_print_vpu_status(coreIdx);
        }
    }
    else
    {
        VLOG_ERR("Unknown product id : %08x\n", productId);
    }
}

void print_busy_timeout_status(uint32 coreIdx, uint32 product_code, uint32 pc)
{
    wave5xx_vcpu_status(coreIdx);
}

void wave5xx_vcore_status(uint32 coreIdx)
{
    uint32 i;
    uint32 temp;

    VLOG_INFO("[+] BPU REG Dump\n");
    for (i = 0; i < 20; i++)
    {
        temp = codec3_fio_read_register(coreIdx, (W5_VCORE_BASE + 0x18));
        VLOG_ERR("BITPC = 0x%08x\n", temp);
    }

    for (i = W5_VCORE_BASE; i < W5_VCORE_BASE + 0x100; i += 16)
    {
        VLOG_INFO("0x%04xh: 0x%08x 0x%08x 0x%08x 0x%08x\n", i, codec3_fio_read_register(coreIdx, i),
                  codec3_fio_read_register(coreIdx, i + 4), codec3_fio_read_register(coreIdx, i + 8),
                  codec3_fio_read_register(coreIdx, i + 0xc));
    }
    VLOG_INFO("[-] BPU REG Dump\n");

    VLOG_INFO("[+] MIB REG Dump\n");
    for (i = 0x110; i < 0x118; i++)
    {
        temp = codec3_irb_read_register(coreIdx, 0, i);
        VLOG_ERR("MIB 0x%08x Core0=0x%08x\n", i, temp);
    }
    VLOG_INFO("[-] MIB REG Dump\n");

    VLOG_INFO("[+] VCE REG Dump Core0\n");
    for (i = 0; i < 0x200; i += 16)
    {
        VLOG_INFO("0x%04xh: 0x%08x 0x%08x 0x%08x 0x%08x\n", i, ReadRegVCE(coreIdx, 0, i), ReadRegVCE(coreIdx, 0, i + 4),
                  ReadRegVCE(coreIdx, 0, i + 8), ReadRegVCE(coreIdx, 0, i + 0xc));
    }
    VLOG_INFO("[-] VCE REG Dump\n");
}

void wave5xx_bpu_status(uint32 coreIdx)
{
    uint32 i;
    uint32 temp;

    VLOG_INFO("[+] BPU REG Dump\n");
    for (i = 0; i < 20; i++)
    {
        temp = codec3_fio_read_register(coreIdx, (W5_VCORE_BASE + 0x18));
        VLOG_ERR("BITPC = 0x%08x\n", temp);
    }

    temp = codec3_fio_read_register(coreIdx, (W5_VCORE_BASE + 0x30));
    VLOG_ERR("BIT_BUSY Core0=0x%08x \n", temp);

    for (i = 0; i < 2; i++)
    {
        temp = codec3_fio_read_register(coreIdx, (W5_VCORE_BASE + 0x80 + (i * 4)));
        VLOG_ERR("stack[%d] Core0=0x%08x\n", temp);
    }

    VLOG_INFO("[-] BPU REG Dump\n");

    VLOG_INFO("[+] MIB REG Dump\n");
    for (i = 0x110; i < 0x118; i++)
    {
        temp = codec3_irb_read_register(coreIdx, 0, i);
        VLOG_ERR("MIB 0x%08x Core0=0x%08x\n", i, temp);
    }
    VLOG_INFO("[-] MIB REG Dump\n");

    VLOG_INFO("[+] VCE REG Dump Core0\n");
    for (i = 0; i < 0x200; i += 16)
    {
        VLOG_INFO("0x%04xh: 0x%08x 0x%08x 0x%08x 0x%08x\n", i, ReadRegVCE(coreIdx, 0, i), ReadRegVCE(coreIdx, 0, i + 4),
                  ReadRegVCE(coreIdx, 0, i + 8), ReadRegVCE(coreIdx, 0, i + 0xc));
    }
    VLOG_INFO("[-] VCE REG Dump\n");
}

void codec3_print_vpu_status_enc(long unsigned int coreIdx)
{
    int vce_enc_debug[12] = {0};
    int set_mode;
    int vcore_num, vcore_idx;
    int i;

    VLOG_INFO("-------------------------------------------------------------------------------\n");
    VLOG_INFO("------                           Encoder only                                                         -----\n");
    VLOG_INFO("-------------------------------------------------------------------------------\n");
    VLOG_ERR("BS_OPT: 0x%08x\n", codec3_read_register(coreIdx, W5_BS_OPTION));

    VLOG_ERR("[+] VCPU DMA Dump\n");
    for (i = 0x2000; i < 0x2020; i += 16)
    {
        VLOG_INFO("0x%04xh: 0x%08x 0x%08x 0x%08x 0x%08x\n", i, codec3_fio_read_register(coreIdx, i),
                  codec3_fio_read_register(coreIdx, i + 4), codec3_fio_read_register(coreIdx, i + 8),
                  codec3_fio_read_register(coreIdx, i + 0xc));
    }
    VLOG_ERR("[-] VCPU DMA Dump\n");

    VLOG_ERR("[+] VCPU HOST REG Dump\n");
    for (i = 0x3000; i < 0x3100; i += 16)
    {
        VLOG_INFO("0x%04xh: 0x%08x 0x%08x 0x%08x 0x%08x\n", i, codec3_fio_read_register(coreIdx, i),
                  codec3_fio_read_register(coreIdx, i + 4), codec3_fio_read_register(coreIdx, i + 8),
                  codec3_fio_read_register(coreIdx, i + 0xc));
    }
    VLOG_ERR("[-] VCPU HOST REG Dump\n");

    VLOG_ERR("[+] VCPU ENT ENC REG Dump\n");
    for (i = 0x6800; i < 0x7000; i += 16)
    {
        VLOG_INFO("0x%04xh: 0x%08x 0x%08x 0x%08x 0x%08x\n", i, codec3_fio_read_register(coreIdx, i),
                  codec3_fio_read_register(coreIdx, i + 4), codec3_fio_read_register(coreIdx, i + 8),
                  codec3_fio_read_register(coreIdx, i + 0xc));
    }
    VLOG_ERR("[-] VCPU ENT ENC REG Dump\n");

    VLOG_ERR("[+] VCPU HOST MEM Dump\n");
    for (i = 0x7000; i < 0x7100; i += 16)
    {
        VLOG_INFO("0x%04xh: 0x%08x 0x%08x 0x%08x 0x%08x\n", i, codec3_fio_read_register(coreIdx, i),
                  codec3_fio_read_register(coreIdx, i + 4), codec3_fio_read_register(coreIdx, i + 8),
                  codec3_fio_read_register(coreIdx, i + 0xc));
    }
    VLOG_ERR("[-] VCPU SPP Dump\n");

    VLOG_ERR("vce run flag = %d\n", codec3_read_register(coreIdx, 0x1E8));

    VLOG_ERR("-------------------------------------------------------------------------------\n");
    VLOG_ERR("------                            VCE DUMP(ENC)                           -----\n");
    VLOG_ERR("-------------------------------------------------------------------------------\n");
    vce_enc_debug[0] = 0x0ba0;
    vce_enc_debug[1] = 0x0ba4;
    vce_enc_debug[2] = 0x0ba8;
    vce_enc_debug[3] = 0x0bac;
    vce_enc_debug[4] = 0x0bb0;
    vce_enc_debug[5] = 0x0bb4;
    vce_enc_debug[6] = 0x0bb8;
    vce_enc_debug[7] = 0x0bbc;
    vce_enc_debug[8] = 0x0bc0;
    vce_enc_debug[9] = 0x0bc4;
    vce_enc_debug[10] = 0x0bc8;
    vce_enc_debug[11] = 0x0bcc;
    set_mode = 0x0ba0;
    vcore_num = 1;

    for (vcore_idx = 0; vcore_idx < vcore_num; vcore_idx++)
    {
        VLOG_ERR("==========================================\n");
        VLOG_ERR("[+] VCE REG Dump VCORE_IDX : %d\n", vcore_idx);
        VLOG_ERR("==========================================\n");
        DisplayVceEncReadVCE(coreIdx, vcore_idx);
        DisplayVceEncDebugCommon521(coreIdx, vcore_idx, set_mode, vce_enc_debug[0], vce_enc_debug[1], vce_enc_debug[2]);
        DisplayVceEncDebugMode2(coreIdx, vcore_idx, set_mode, vce_enc_debug);
    }
}

void codec3_print_vpu_status_dec(long unsigned int coreIdx)
{
    uint32 i;

    VLOG_INFO("-------------------------------------------------------------------------------\n");
    VLOG_INFO("------                           Decoder only                             -----\n");
    VLOG_INFO("-------------------------------------------------------------------------------\n");

    VLOG_INFO("[+] VCPU ENT DEC REG Dump\n");
    for (i = 0x6000; i < 0x6800; i += 16)
    {
        VLOG_INFO("0x%04xh: 0x%08x 0x%08x 0x%08x 0x%08x\n", i, codec3_fio_read_register(coreIdx, i),
                  codec3_fio_read_register(coreIdx, i + 4), codec3_fio_read_register(coreIdx, i + 8),
                  codec3_fio_read_register(coreIdx, i + 0xc));
    }
    VLOG_INFO("[-] VCPU ENT DEC REG Dump\n");
}

void wave5xx_vcpu_status(long unsigned int coreIdx)
{
    uint32 i;
    uint32 vcpu_reg[31] = {0};

    VLOG_INFO("-------------------------------------------------------------------------------\n");
    VLOG_INFO("------                            VCPU STATUS                                                     -----\n");
    VLOG_INFO("-------------------------------------------------------------------------------\n");

    VLOG_INFO("[+] VCPU REG Dump\n");
    for (i = 0; i < 25; i++)
    {
        codec3_write_register(coreIdx, W5_VPU_PDBG_CTRL, (1 << 9) | (i & 0xff));
        vcpu_reg[i] = codec3_read_register(coreIdx, W5_VPU_PDBG_RDATA_REG);

        if (i < 16)
        {
            VLOG_INFO("0x%08x\t", vcpu_reg[i]);
            if ((i % 4) == 3)
                VLOG_INFO("\n");
        }
        else
        {
            switch (i)
            {
                case 16:
                    VLOG_INFO("CR0: 0x%08x\t", vcpu_reg[i]);
                    break;
                case 17:
                    VLOG_INFO("CR1: 0x%08x\n", vcpu_reg[i]);
                    break;
                case 18:
                    VLOG_INFO("ML:  0x%08x\t", vcpu_reg[i]);
                    break;
                case 19:
                    VLOG_INFO("MH:  0x%08x\n", vcpu_reg[i]);
                    break;
                case 21:
                    VLOG_INFO("LR:  0x%08x\n", vcpu_reg[i]);
                    break;
                case 22:
                    VLOG_INFO("PC:  0x%08x\n", vcpu_reg[i]);
                    break;
                case 23:
                    VLOG_INFO("SR:  0x%08x\n", vcpu_reg[i]);
                    break;
                case 24:
                    VLOG_INFO("SSP: 0x%08x\n", vcpu_reg[i]);
                    break;
            }
        }
    }
    for (i = 0; i < 20; i++)
    {
        VLOG_ERR("PC=0x%x\n", codec3_read_register(coreIdx, W5_VCPU_CUR_PC));
    }
    VLOG_INFO("[-] VCPU REG Dump\n");
}

void codec3_print_vpu_status(long unsigned int coreIdx)
{
    uint32 productCode;

    productCode = codec3_read_register(coreIdx, W5_PRODUCT_NUMBER);

    wave5xx_vcpu_status(coreIdx);
    wave5xx_vcore_status(coreIdx);
    wave5xx_bpu_status(coreIdx);
    VLOG_INFO("-------------------------------------------------------------------------------\n");
}

void ChekcAndPrintDebugInfo(VpuHandle handle, uint32 isEnc, RetType result)
{
    if (result == RETCODE_VPU_RESPONSE_TIMEOUT || result == RETCODE_ERROR_FW_FATAL)
    {
        VPUDebugInfo DebugInfo;

        if (isEnc == 1)
            VPU_EncGiveCommand(handle, GET_DEBUG_INFORM, &DebugInfo);
        else
            VPU_GiveCmdDec(handle, GET_DEBUG_INFORM, &DebugInfo);

        VLOG_ERR("result=%x, priReason:%d \n", result, DebugInfo.priReason);
    }
}
