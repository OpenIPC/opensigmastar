#include "cam_os_wrapper.h"
#include "../../../../drv/common/inc/drv_venc_sys.h"
#include "../inc/hal_venc_ios.h"
#include "../inc/hal_venc_ops.h"

#define VEN_ERR(fmt, args...) CamOsPrintf("[ven-e][%s] " fmt, g_stVenLogFilters[ven_log_tag].tagStr, ##args)

#define VEN_MEM_CALLOC(ptr, size)      \
    do                                 \
    {                                  \
        g_s32VenMemAllcReleaseCnt++;   \
        ptr = CamOsMemCalloc(1, size); \
        if (ptr)                       \
            memset(ptr, 0, size);      \
    } while (0)

#define VENC_CMDQ_BUF_SIZE      (1024 * sizeof(uint64))

#define VENC_SAD_BLOCK_PIXEL    64
#define VENC_HVSD_RATIO_MID     0x14A529
#define VENC_HVSD_RATIO_HIGH    0x199999

#define IFC_ALIGN(x, a)         (((x) + (a)-1) & ~((a)-1))

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_OPS;

static inline uint8 _HalVencOpsGetFixCoefModeY(EncHvsdSubInfo *pstHvsdInfo)
{
    uint8 u8FixCoefMode = 0;

    if (pstHvsdInfo->eFilterMode == E_VENC_HVSD_BICUBIC
        && pstHvsdInfo->eFilterSource == E_VENC_HVSD_FILTER_FROM_FIXED_LUT)
    {
        if (pstHvsdInfo->u32Ratio > VENC_HVSD_RATIO_HIGH)
            u8FixCoefMode = 7;
        else if (pstHvsdInfo->u32Ratio > VENC_HVSD_RATIO_MID)
            u8FixCoefMode = 6;
        else if (pstHvsdInfo->u32Ratio)
            u8FixCoefMode = 5;
    }

    return u8FixCoefMode;
}

static inline uint8 _HalVencOpsGetFixCoefModeC(EncHvsdSubInfo *pstHvsdInfo)
{
    uint8 u8FixCoefMode = 0;

    if (pstHvsdInfo->eFilterMode == E_VENC_HVSD_BICUBIC)
    {
        if (pstHvsdInfo->u32Ratio > VENC_HVSD_RATIO_HIGH)
            u8FixCoefMode = 7;
        else if (pstHvsdInfo->u32Ratio > VENC_HVSD_RATIO_MID)
            u8FixCoefMode = 6;
        else if (pstHvsdInfo->u32Ratio)
            u8FixCoefMode = 5;
    }

    return u8FixCoefMode;
}

static inline uint8 _HalVencOpsGetFixCoefSelY(EncHvsdSubInfo *pstHvsdInfo)
{
    uint8 u8FixCoefSel = 0;

    if (pstHvsdInfo->eFilterMode == E_VENC_HVSD_BICUBIC)
        u8FixCoefSel = (pstHvsdInfo->eFilterSource == E_VENC_HVSD_FILTER_FROM_FIXED_LUT);

    return u8FixCoefSel;
}

static inline uint8 _HalVencOpsGetFixCoefSelC(EncHvsdSubInfo *pstHvsdInfo)
{
    uint8 u8FixCoefSel = 0;

    if (pstHvsdInfo->eFilterMode == E_VENC_HVSD_BICUBIC)
        u8FixCoefSel = 1;

    return u8FixCoefSel;
}

static inline uint8 _HalVencOpsTransScaleToRegValue(E_VENC_SAD_ScaleDown eSclDownRatio)
{
    uint8 u8Value;

    switch (eSclDownRatio)
    {
        case E_VENC_SCALE_DOWN_2:
            u8Value = 1;
            break;
        case E_VENC_SCALE_DOWN_4:
            u8Value = 2;
            break;
        case E_VENC_SCALE_DOWN_8:
            u8Value = 3;
            break;
        case E_VENC_SCALE_DOWN_1:
        default:
            u8Value = 0;
            break;
    }

    return u8Value;
}

static inline uint8 _HalVencOpsCalcFactor(uint8 u8BasePixel, uint8 u8RemainPixel)
{
    uint8 u8Factor;
    uint8 u8Left;
    uint8 u8Decimal;
    int i;

    if (u8RemainPixel == 0)
        return 16;

    if (u8RemainPixel <= 4)
        return 0xFF;

    u8Factor = (u8BasePixel / u8RemainPixel) << 4;
    u8Left = u8BasePixel % u8RemainPixel;
    u8Decimal = 0;

    for (i = 3; i >= 0; i--)
    {
        u8Left <<= 1;
        if (u8Left >= u8RemainPixel)
        {
            u8Decimal += 1 << i;
            u8Left -= u8RemainPixel;
        }
    }

    return u8Factor + u8Decimal;
}

int HalVencOpsCalcSADFactor(uint32 u32SclWidth, uint32 u32SclHeight, uint8 *pu8RightFactor, uint8 *pu8BottomFactor,
                            uint8 *pu8LastFactor)
{
    u32SclWidth &= 7;
    u32SclHeight &= 7;

    *pu8RightFactor = _HalVencOpsCalcFactor(VENC_SAD_BLOCK_PIXEL, u32SclWidth * 8);
    *pu8BottomFactor = _HalVencOpsCalcFactor(VENC_SAD_BLOCK_PIXEL, u32SclHeight * 8);

    if (u32SclWidth && u32SclHeight)
        *pu8LastFactor = _HalVencOpsCalcFactor(VENC_SAD_BLOCK_PIXEL, u32SclWidth * u32SclHeight);
    else if (u32SclWidth)
        *pu8LastFactor = *pu8RightFactor;
    else if (u32SclHeight)
        *pu8LastFactor = *pu8BottomFactor;
    else
        *pu8LastFactor = 16;

    return 0;
}

int HalVencOpsEncRegConfig(EncOpsPara *pstVencPara, VencReg_t *pstVencReg)
{
    uint64 u64PhyAddr;
    uint32 u32Size;

    pstVencReg->stVencSadTable.tReg00.reg_venc_sad_en = pstVencPara->stSadInfo.u8CurFrmSADEn;
    pstVencReg->stVencSadTable.tReg00.reg_sad_pre_frm_en = pstVencPara->stSadInfo.u8FrmCalcSADEn;
    pstVencReg->stVencSadTable.tReg00.reg_sad_pic_size_sel = 0;
    pstVencReg->stVencSadTable.tReg00.reg_sad_h_sc_mode =
        _HalVencOpsTransScaleToRegValue(pstVencPara->stSadInfo.eHScaleDownRatio);
    pstVencReg->stVencSadTable.tReg00.reg_sad_v_sc_mode =
        _HalVencOpsTransScaleToRegValue(pstVencPara->stSadInfo.eVScaleDownRatio);
    pstVencReg->stVencSadTable.tReg03.reg_hlast_blk_factor = pstVencPara->stSadInfo.u8RightFactor;
    pstVencReg->stVencSadTable.tReg03.reg_vlast_blk_factor = pstVencPara->stSadInfo.u8BottomFactor;
    pstVencReg->stVencSadTable.tReg04.reg_flast_blk_factor = pstVencPara->stSadInfo.u8RightBottomFactor;

    u64PhyAddr = pstVencPara->stSadInfo.stSadPicBaseBuf.u64phyAddress;
    pstVencReg->stVencSadTable.tReg06.reg_sad_pic_base_adr_low = u64PhyAddr >> 4;
    pstVencReg->stVencSadTable.tReg07.reg_sad_pic_base_adr_high = u64PhyAddr >> 20;
    u64PhyAddr = pstVencPara->stSadInfo.stSadResultBuf.u64phyAddress;
    pstVencReg->stVencSadTable.tReg08.reg_sad_info_base_adr_low = u64PhyAddr >> 4;
    pstVencReg->stVencSadTable.tReg09.reg_sad_info_base_adr_high = u64PhyAddr >> 20;

    pstVencReg->stVencSadTable.tReg10.reg_fbcd_dec_enable = (pstVencPara->stFbcdInfo.u8FbcdEnable == 1);
    pstVencReg->stVencSadTable.tReg10.reg_max_offset_chk_en = (pstVencPara->stFbcdInfo.u8FbcdEnable == 1);
    pstVencReg->stVencSadTable.tReg50.reg_ring_entry_mode = (pstVencPara->u8UdmaRingEn == 1);

    u64PhyAddr = pstVencPara->stFbcdInfo.stHeaderBuf[0].u64phyAddress + pstVencPara->stFbcdInfo.stHeaderBuf[0].u32Size - 1;
    pstVencReg->stVencSadTable.tReg14.reg_header_yenda_low = u64PhyAddr >> 4;
    pstVencReg->stVencSadTable.tReg15.reg_header_yenda_high = u64PhyAddr >> 20;
    u32Size = pstVencPara->stFbcdInfo.stHeaderBuf[0].u32Size;
    pstVencReg->stVencSadTable.tReg16.reg_header_ybufsize_low = u32Size >> 4;
    pstVencReg->stVencSadTable.tReg17.reg_header_ybufsize_high = u32Size >> 20;

    u64PhyAddr = pstVencPara->stFbcdInfo.stHeaderBuf[1].u64phyAddress + pstVencPara->stFbcdInfo.stHeaderBuf[1].u32Size - 1;
    pstVencReg->stVencSadTable.tReg1a.reg_header_cenda_low = u64PhyAddr >> 4;
    pstVencReg->stVencSadTable.tReg1b.reg_header_cenda_high = u64PhyAddr >> 20;
    u32Size = pstVencPara->stFbcdInfo.stHeaderBuf[1].u32Size;
    pstVencReg->stVencSadTable.tReg1c.reg_header_cbufsize_low = u32Size >> 4;
    pstVencReg->stVencSadTable.tReg1d.reg_header_cbufsize_high = u32Size >> 20;

    u64PhyAddr = pstVencPara->stFbcdInfo.stPayloadBuf[0].u64phyAddress + pstVencPara->stFbcdInfo.stPayloadBuf[0].u32Size - 1;
    pstVencReg->stVencSadTable.tReg22.reg_payload_yenda_low = u64PhyAddr >> 4;
    pstVencReg->stVencSadTable.tReg23.reg_payload_yenda_high = u64PhyAddr >> 20;
    u32Size = pstVencPara->stFbcdInfo.stPayloadBuf[0].u32Size;
    pstVencReg->stVencSadTable.tReg24.reg_payload_ybufsize_low = u32Size >> 4;
    pstVencReg->stVencSadTable.tReg25.reg_payload_ybufsize_high = u32Size >> 20;

    u64PhyAddr = pstVencPara->stFbcdInfo.stPayloadBuf[1].u64phyAddress + pstVencPara->stFbcdInfo.stPayloadBuf[1].u32Size - 1;
    pstVencReg->stVencSadTable.tReg2a.reg_payload_cenda_low = u64PhyAddr >> 4;
    pstVencReg->stVencSadTable.tReg2b.reg_payload_cenda_high = u64PhyAddr >> 20;
    u32Size = pstVencPara->stFbcdInfo.stPayloadBuf[1].u32Size;
    pstVencReg->stVencSadTable.tReg2c.reg_payload_cbufsize_low = u32Size >> 4;
    pstVencReg->stVencSadTable.tReg2d.reg_payload_cbufsize_high = u32Size >> 20;

    u32Size = pstVencPara->stFbcdInfo.u32MaxOffsetY;
    pstVencReg->stVencSadTable.tReg30.reg_max_offset_yaddr_low = u32Size >> 4;
    pstVencReg->stVencSadTable.tReg31.reg_max_offset_yaddr_high = u32Size >> 20;
    u32Size = pstVencPara->stFbcdInfo.u32MaxOffsetC;
    pstVencReg->stVencSadTable.tReg32.reg_max_offset_caddr_low = u32Size >> 4;
    pstVencReg->stVencSadTable.tReg33.reg_max_offset_caddr_high = u32Size >> 20;

#define SCDN_REG  pstVencReg->stVencScdnTable
#define SCDN_INFO pstVencPara->stScdnInfo
#define HSD_INFO  pstVencPara->stScdnInfo.stHvsdInfo.stHsdInfo
#define VSD_INFO  pstVencPara->stScdnInfo.stHvsdInfo.stVsdInfo

    SCDN_REG.stReg00.reg_dda_h_enable = (SCDN_INFO.stDdaInfo.u16DdaHsclRatio != 0);
    SCDN_REG.stReg01.reg_dda_h_ratio = SCDN_INFO.stDdaInfo.u16DdaHsclRatio;
    SCDN_REG.stReg00.reg_dda_v_enable = (SCDN_INFO.stDdaInfo.u16DdaVsclRatio != 0);
    SCDN_REG.stReg02.reg_dda_v_ratio = SCDN_INFO.stDdaInfo.u16DdaVsclRatio;
    SCDN_REG.stReg03.reg_dda_out_width = SCDN_INFO.stDdaInfo.u16DdaOutWidth;
    SCDN_REG.stReg04.reg_dda_out_height = SCDN_INFO.stDdaInfo.u16DdaOutHeight;

    SCDN_REG.stReg10.reg_hsd_enable = (HSD_INFO.u32Ratio != 0);
    SCDN_REG.stReg11.reg_h_factor_ini_low = 0;
    SCDN_REG.stReg12.reg_h_factor_ini_high = 0;
    SCDN_REG.stReg13.reg_h_factor_low = HSD_INFO.u32Ratio;
    SCDN_REG.stReg14.reg_h_factor_high = HSD_INFO.u32Ratio >> 16;

    SCDN_REG.stReg15.reg_h_ram_coef_en_y = (HSD_INFO.eFilterMode == E_VENC_HVSD_BICUBIC);
    SCDN_REG.stReg15.reg_h_ram_off_mode_y = (HSD_INFO.eFilterMode == E_VENC_HVSD_BILINEAR);
    SCDN_REG.stReg15.reg_h_fix_coef_mod_y = _HalVencOpsGetFixCoefModeY(&HSD_INFO);
    SCDN_REG.stReg15.reg_h_fix_coef_en_y = _HalVencOpsGetFixCoefSelY(&HSD_INFO);
    SCDN_REG.stReg15.reg_h_coring_th_y = 0;
    SCDN_REG.stReg15.reg_h_coring_en_y = 1;

    SCDN_REG.stReg16.reg_h_ram_coef_en_c = (HSD_INFO.eFilterMode == E_VENC_HVSD_BICUBIC);
    SCDN_REG.stReg16.reg_h_ram_off_mode_c = (HSD_INFO.eFilterMode == E_VENC_HVSD_BILINEAR);
    SCDN_REG.stReg16.reg_h_fix_coef_mod_c = _HalVencOpsGetFixCoefModeC(&HSD_INFO);
    SCDN_REG.stReg16.reg_h_fix_coef_en_c = _HalVencOpsGetFixCoefSelC(&HSD_INFO);
    SCDN_REG.stReg16.reg_h_coring_th_c = 0;
    SCDN_REG.stReg16.reg_h_coring_en_c = 1;

    SCDN_REG.stReg18.reg_vsd_enable = (VSD_INFO.u32Ratio != 0);
    SCDN_REG.stReg19.reg_v_factor_ini_low = 0;
    SCDN_REG.stReg1a.reg_v_factor_ini_high = 0;
    SCDN_REG.stReg1b.reg_v_factor_low = VSD_INFO.u32Ratio;
    SCDN_REG.stReg1c.reg_v_factor_high = VSD_INFO.u32Ratio >> 16;

    SCDN_REG.stReg1d.reg_v_ram_coef_en_y = (VSD_INFO.eFilterMode == E_VENC_HVSD_BICUBIC);
    SCDN_REG.stReg1d.reg_v_ram_off_mode_y = (VSD_INFO.eFilterMode == E_VENC_HVSD_BILINEAR);
    SCDN_REG.stReg1d.reg_v_fix_coef_mod_y = _HalVencOpsGetFixCoefModeY(&VSD_INFO);
    SCDN_REG.stReg1d.reg_v_fix_coef_en_y = _HalVencOpsGetFixCoefSelY(&VSD_INFO);
    SCDN_REG.stReg1d.reg_v_coring_th_y = 0;
    SCDN_REG.stReg1d.reg_v_coring_en_y = 1;

    SCDN_REG.stReg1e.reg_v_ram_coef_en_c = (VSD_INFO.eFilterMode == E_VENC_HVSD_BICUBIC);
    SCDN_REG.stReg1e.reg_v_ram_off_mode_c = (VSD_INFO.eFilterMode == E_VENC_HVSD_BILINEAR);
    SCDN_REG.stReg1e.reg_v_fix_coef_mod_c = _HalVencOpsGetFixCoefModeC(&VSD_INFO);
    SCDN_REG.stReg1e.reg_v_fix_coef_en_c = _HalVencOpsGetFixCoefSelC(&VSD_INFO);
    SCDN_REG.stReg1e.reg_v_coring_th_c = 0;
    SCDN_REG.stReg1e.reg_v_coring_en_c = 1;

    SCDN_REG.stReg00.reg_avg_444to420 = SCDN_INFO.u8Avg444To420;
    SCDN_REG.stReg00.reg_scdn_bypass = SCDN_INFO.u8ByPassMode;

    SCDN_REG.stReg26.reg_hvsd_out_width = HSD_INFO.u16OutSize;
    SCDN_REG.stReg27.reg_hvsd_out_height = VSD_INFO.u16OutSize;
    SCDN_REG.stReg28.reg_scdn_y_stride = SCDN_INFO.u16OutputBuffStrideY;
    SCDN_REG.stReg29.reg_scdn_c_stride = SCDN_INFO.u16OutputBuffStrideC;
    SCDN_REG.stReg2a.reg_scdn_y_base_low = SCDN_INFO.u32OutputBuffBaseY;
    SCDN_REG.stReg2b.reg_scdn_y_base_high = SCDN_INFO.u32OutputBuffBaseY >> 16;
    SCDN_REG.stReg2c.reg_scdn_c_base_low = SCDN_INFO.u32OutputBuffBaseC;
    SCDN_REG.stReg2d.reg_scdn_c_base_high = SCDN_INFO.u32OutputBuffBaseC >> 16;

    SCDN_REG.pu8ScdnFilterTable[0] = HSD_INFO.pu8Table;
    SCDN_REG.pu8ScdnFilterTable[1] = VSD_INFO.pu8Table;

    SCDN_REG.stReg2f.reg_scdn_wbound_en = 1;
    SCDN_REG.stReg2f.reg_scdn_wreq_thrd = 2;
    SCDN_REG.stReg30.reg_scdn_lbound_yadr_low = SCDN_INFO.u32OutputBuffBaseY;
    SCDN_REG.stReg31.reg_scdn_lbound_yadr_high = SCDN_INFO.u32OutputBuffBaseY >> 16;
    SCDN_REG.stReg32.reg_scdn_ubound_yadr_low =
        SCDN_INFO.u32OutputBuffBaseY + ((SCDN_INFO.u16OutputBuffStrideY * SCDN_INFO.u16OutputHeight) >> 4);
    SCDN_REG.stReg33.reg_scdn_ubound_yadr_high =
        (SCDN_INFO.u32OutputBuffBaseY + ((SCDN_INFO.u16OutputBuffStrideY * SCDN_INFO.u16OutputHeight) >> 4)) >> 16;
    SCDN_REG.stReg34.reg_scdn_lbound_cadr_low = SCDN_INFO.u32OutputBuffBaseC;
    SCDN_REG.stReg35.reg_scdn_lbound_cadr_high = SCDN_INFO.u32OutputBuffBaseC >> 16;
    SCDN_REG.stReg36.reg_scdn_ubound_cadr_low =
        SCDN_INFO.u32OutputBuffBaseC + ((SCDN_INFO.u16OutputBuffStrideY * SCDN_INFO.u16OutputHeight / 2) >> 4);
    SCDN_REG.stReg37.reg_scdn_ubound_cadr_high =
        (SCDN_INFO.u32OutputBuffBaseC + ((SCDN_INFO.u16OutputBuffStrideY * SCDN_INFO.u16OutputHeight / 2) >> 4)) >> 16;

    return 0;
}

int HalVencOpsCmdqConfig(VencReg_t *pstVencReg)
{
    int s32Error = 0;

    pstVencReg->cmdqEnable = 1;
    pstVencReg->cmdqCount = 0;
    pstVencReg->u8UseMemCmdq = 1;
    if (!pstVencReg->cmdqBuf)
    {
        VEN_MEM_CALLOC(pstVencReg->cmdqBuf, VENC_CMDQ_BUF_SIZE);
        if (!pstVencReg->cmdqBuf)
        {
            VEN_ERR("[%s]alloc cmdq buf fail\n", __FUNCTION__);
            s32Error = -1;
        }
    }

    return s32Error;
}

uint32_t HalVencOpsGetIfcSize(uint32_t u32Width, uint32_t u32Height, E_VENC_IFC_FILE eIfcFile)
{
    uint32_t u32Size = 0;

    switch (eIfcFile)
    {
        case E_VENC_IFC_FILE_Y:
            u32Size = IFC_ALIGN(u32Width, 128) * IFC_ALIGN(u32Height, 8);
            break;
        case E_VENC_IFC_FILE_UV:
            u32Size = IFC_ALIGN(u32Width, 128) * IFC_ALIGN(u32Height, 8) / 2;
            break;
        case E_VENC_IFC_FILE_Y_HEADER:
            u32Size = IFC_ALIGN(u32Width, 128) * IFC_ALIGN(u32Height, 8) * 16 / 256;
            break;
        case E_VENC_IFC_FILE_UV_HEADER:
            u32Size = IFC_ALIGN(u32Width, 128) * IFC_ALIGN(u32Height, 8) * 16 / 1024;
            break;
        default:
            VEN_ERR("%s %d. error eIfcFile=%d.\n", __FUNCTION__, 422, eIfcFile);
            break;
    }

    return u32Size;
}
