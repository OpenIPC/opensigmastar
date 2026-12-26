#include "isp_macros.h"

int IQ_SHADOW_RegSetOgo(iq_handle_t *handle, IQ_OGO_CFG *cfg);
int IQ_SHADOW_RegSetVifogoP1(iq_handle_t *handle);

#define IQ_SHD_REG(cfg, reg) (((u16 *)&(cfg))[(reg) * 2])

static u16 *_IQ_SHADOW_GetBankBase(HalIspRegShadow_t *handle, HalIspRegShadowPerFrame_t *handle1, u8 bank)
{
    switch (bank)
    {
        case 0x02:
            return (u16 *)handle;
        case 0x13:
            return (u16 *)handle1;
        case 0x11:
            return (u16 *)&handle->isp_decomp_cfg;
        case 0x14:
            return (u16 *)&handle->isp_fpn_cfg;
        case 0x15:
            return (u16 *)&handle1->isp_dobc0_cfg;
        case 0x16:
            return (u16 *)&handle->isp_dpc_cfg;
        case 0x17:
            return (u16 *)&handle->isp_ct_spk_cfg;
        case 0x19:
            return (u16 *)&handle->isp_lsc_cfg;
        case 0x1a:
            return (u16 *)&handle->isp_af_cfg;
        case 0x1b:
            return (u16 *)&handle->isp_sta_cfg;
        case 0x1c:
            return (u16 *)&handle->isp_af1_cfg;
        case 0x1d:
            return (u16 *)&handle->isp_alsc_cfg;
        case 0x1e:
            return (u16 *)&handle->isp_hdr_cfg;
        case 0x1f:
            return (u16 *)&handle->isp_hdr1_cfg;
        case 0x20:
            return (u16 *)&handle1->isp_log_cfg;
        case 0x21:
            return (u16 *)&handle1->isp_wdr0_cfg;
        case 0x22:
            return (u16 *)&handle1->isp_wdr1_cfg;
        case 0x23:
            return (u16 *)&handle1->isp_wdr2_cfg;
        case 0x25:
            return (u16 *)&handle->isp_ci_cfg;
        case 0x26:
            return (u16 *)&handle->isp_aibnr0_cfg;
        case 0x27:
            return (u16 *)&handle->isp_aibnr1_cfg;
        case 0x28:
            return (u16 *)&handle1->isp_3dnr0_cfg;
        case 0x29:
            return (u16 *)&handle1->isp_3dnr1_cfg;
        case 0x2a:
            return (u16 *)&handle1->isp_3dnr2_cfg;
        case 0x2b:
            return (u16 *)&handle->isp_3dnr3_cfg;
        case 0x30:
            return (u16 *)&handle1->isp_mlnr0_cfg;
        case 0x31:
            return (u16 *)&handle->isp_mlnr1_cfg;
        case 0x33:
            return (u16 *)&handle->isp_yee00_cfg;
        case 0x34:
            return (u16 *)&handle->isp_yee01_cfg;
        case 0x35:
            return (u16 *)&handle1->isp_yee02_cfg;
        case 0x38:
            return (u16 *)&handle->isp_pxl0_cfg;
        case 0x39:
            return (u16 *)&handle->isp_pxl1_cfg;
        case 0x3a:
            return (u16 *)&handle->isp_shp_cfg;
        case 0x3b:
            return (u16 *)&handle->isp_pxl2_cfg;
        case 0x3c:
            return (u16 *)&handle->isp_ee_cfg;
        case 0x3d:
            return (u16 *)&handle->isp_xnr_cfg;
        case 0x3e:
            return (u16 *)&handle->isp_yuv_cfg;
        case 0x44:
            return (u16 *)&handle->isp_yee10_cfg;
        case 0x45:
            return (u16 *)&handle->isp_yee11_cfg;
        case 0x46:
            return (u16 *)&handle1->isp_yee12_cfg;
        case 0x48:
            return (u16 *)&handle->isp_tnr_log_cfg;
        case 0x4a:
            return (u16 *)&handle->isp_decomp1_cfg;
        case 0x4b:
            return (u16 *)&handle1->isp_dobc1_cfg;
        case 0x75:
            return (u16 *)&handle->isp_tnr_cfg;
        default:
            return NULL;
    }
}

void IQ_SHADOW_WriteRegs(ISP_CFG_BUF_HANDLE iq_dbg, HalIspRegShadow_t *handle, HalIspRegShadowPerFrame_t *handle1, void *src, MS_U32 tag)
{
    const u8 *src8 = src;
    const u16 *src16 = src;
    const u32 *src32 = src;
    iq_cfg_info info;
    u16 *dst;
    u32 mask;
    u32 itemMask;
    u32 val;
    int itemBytes;
    int bit = 0;
    int bitInit = 0;
    int itemPerReg;
    int sizeFirst;
    int sizeGeneral;
    int sizeLast;
    int size;
    int reg = 0;
    int sft;
    int i;
    int j;

    mask = g_regmap[tag].mask;
    DRV_IQ_RWCFG_GetCfgInfoByEnum(iq_dbg, tag, NULL, &info);
    itemBytes = IQ_PARAMETER_TYPE(info.type);
    dst = _IQ_SHADOW_GetBankBase(handle, handle1, g_regmap[tag].bank);
    if (!dst)
    {
        return;
    }
    dst += g_regmap[tag].offset * 2;
    for (i = 0; i < 16; i++)
    {
        bit += (mask >> i) & 1;
    }
    while (bitInit < 16 && !((mask >> bitInit) & 1))
    {
        bitInit++;
    }
    itemPerReg = 16 / bit;
    sizeFirst = IQ_MIN((16 - bitInit) / bit, info.col);
    sizeGeneral = IQ_MIN(itemPerReg, info.col);
    sizeLast = (info.col - sizeFirst) % itemPerReg;
    for (i = 0; i < info.col;)
    {
        switch (tag)
        {
            case E_DBG_IQ_NR3D_NPF_NODE_DIST:
                if (i == 10)
                {
                    reg += 12;
                }
                dst[reg] = src8[i];
                i++;
                reg += 2;
                continue;
            case E_DBG_IQ_NR3D_LOG_OUT:
            case E_DBG_IQ_LOG_OUT:
                dst[reg] = (dst[reg] & 0xf000) | (src16[i] & 0xfff);
                i++;
                reg += 2;
                continue;
            case E_DBG_IQ_NR3D_LOG_S:
            case E_DBG_IQ_DELOG_S:
                dst[reg] = (dst[reg] & 0xfff) | (src8[i] << 12);
                i++;
                reg += 2;
                continue;
            case E_DBG_IQ_DELOG_OUT:
                dst[reg] = src32[i];
                dst[reg + 2] = (dst[reg + 2] & 0xf800) | ((src32[i] >> 16) & 0xf);
                reg += i == 19 ? 6 : 4;
                i++;
                continue;
            case E_DBG_IQ_LOG_S:
                dst[reg] = (dst[reg] & 0xf) | (src8[i] << 11);
                reg += i == 19 ? 6 : 4;
                i++;
                continue;
            case E_DBG_IQ_YEE_EE_STDV_GAIN_SFT_X:
            case E_DBG_IQ_YEE1_EE_STDV_GAIN_SFT_X:
                if (i == 0)
                {
                    dst[reg] = src8[0] & 0xf;
                    i = 1;
                }
                else if (i <= 3)
                {
                    dst[reg] = ((src8[i] & 0xf) << 4) | ((src8[i + 1] & 0xf) << 8) | ((src8[i + 2] & 0xf) << 12);
                    i += 3;
                }
                else
                {
                    dst[reg] = (src8[i] & 0xf) | ((src8[i + 1] & 0xf) << 4);
                    i += 2;
                }
                reg += 2;
                continue;
            case E_DBG_IQ_NR3D_HIST_UPDATE_PERIOD_M2S:
                if (i < 15)
                {
                    dst[reg] = (src8[i] & 7) | ((src8[i + 1] & 7) << 3) | ((src8[i + 2] & 7) << 6) | ((src8[i + 3] & 7) << 9) | ((src8[i + 4] & 7) << 12);
                    i += 5;
                }
                else
                {
                    dst[reg] = src8[i] & 7;
                    i += 2;
                }
                reg += 2;
                continue;
            default:
                break;
        }
        if (bit <= 8 && info.col > 1)
        {
            if (i == 0 && bitInit != 0)
            {
                size = sizeFirst;
                sft = bitInit;
            }
            else
            {
                size = i == info.col - sizeLast ? sizeLast : sizeGeneral;
                sft = 0;
            }
            for (j = 0; j < size; j++)
            {
                itemMask = ((1 << bit) - 1) << sft;
                dst[reg] = (dst[reg] & ~itemMask) | ((src8[i + j] << sft) & itemMask);
                sft += bit;
            }
            i += size;
            reg += 2;
        }
        else if (mask > 0xffff)
        {
            dst[reg] = src32[i];
            dst[reg + 2] = src32[i] >> 16;
            i++;
            reg += 4;
        }
        else
        {
            val = itemBytes == 1 ? src8[i] : itemBytes == 2 ? src16[i] : 0;
            dst[reg] = (dst[reg] & ~mask) | ((val << bitInit) & mask);
            i++;
            reg += 2;
        }
    }
}

static MS_U64 _IQ_SHADOW_MLoadPack5(const u8 *src, int num)
{
    MS_U64 line = 0;
    int i;

    for (i = 0; i < num; i++)
    {
        line |= (MS_U64)(src[i] & 0x1f) << i * 5;
    }
    return line;
}

static MS_U64 _IQ_SHADOW_MLoadPack12(const u16 *src, int num)
{
    MS_U64 line = 0;
    int i;

    for (i = 0; i < num; i++)
    {
        line |= (MS_U64)(src[i] & 0xfff) << i * 12;
    }
    return line;
}

static void _IQ_SHADOW_MLoadPackCurve(u16 *tbl, const u8 *shift, int num)
{
    MS_U64 line;

    line = _IQ_SHADOW_MLoadPack5(shift, 5) << 4;
    CamOsMemcpy(&tbl[1], &line, 6);
    line = _IQ_SHADOW_MLoadPack5(&shift[5], IQ_MIN(num, 14) - 5);
    CamOsMemcpy(&tbl[4], &line, 8);
    tbl[8] = num > 14 ? shift[14] & 0x1f : 0;
}

static void _IQ_SHADOW_MLoadPackValue(u16 *tbl, int first, const u8 *value, int num)
{
    const u16 *val16 = (const u16 *)value;
    int pos;
    int i;

    for (i = 0; i < num; i++)
    {
        pos = first + i + 1;
        tbl[8 + pos / 3 * 4 + pos % 3] = val16[i];
    }
}

static int _IQ_SHADOW_MLoadSetWdrloc(iq_handle_t *handle)
{
    IQ_WDRLOC_CFG *pSub = &handle->iq_sub.IQ_WDRLOC;
    ISP_MLoadMemLayout_t *mload = &handle->MloadShd->Shd;
    IqInput_t *pIqInput = handle->IqInput;
    bool ratioChanged = pIqInput->nCurHDRRatio[0] != pIqInput->nPreHDRRatio[0] || pIqInput->nCurHDRRatio[1] != pIqInput->nPreHDRRatio[1];
    const u8 *fbS;
    const u16 *fbV;
    const u32 *linearC = (const u32 *)&pSub->data[IQ_WDRLOC_LINEAR_C];
    const u16 *nonlinearC = (const u16 *)&pSub->data[IQ_WDRLOC_NONLINEAR_C];
    MS_U64 tmp_line;
    int i;

    _IQ_SHADOW_MLoadPackCurve(&mload->wdr_tbl0[0], &pSub->data[IQ_WDRLOC_NOS_S], 12);
    mload->wdr_tbl0[0] = IQCFG_U16(*pSub, IQ_WDRLOC_NOS_I);
    _IQ_SHADOW_MLoadPackValue(&mload->wdr_tbl0[0], 0, &pSub->data[IQ_WDRLOC_NOSR_VTH], 13);
    _IQ_SHADOW_MLoadPackValue(&mload->wdr_tbl0[0], 13, &pSub->data[IQ_WDRLOC_NOSR_VGN], 13);
    _IQ_SHADOW_MLoadPackCurve(&mload->wdr_tbl0[56], &pSub->data[IQ_WDRLOC_NOS_S], 12);
    _IQ_SHADOW_MLoadPackValue(&mload->wdr_tbl0[56], 0, &pSub->data[IQ_WDRLOC_NOSG_VTH], 13);
    _IQ_SHADOW_MLoadPackValue(&mload->wdr_tbl0[56], 13, &pSub->data[IQ_WDRLOC_NOSG_VGN], 13);
    _IQ_SHADOW_MLoadPackCurve(&mload->wdr_tbl0[112], &pSub->data[IQ_WDRLOC_NOS_S], 12);
    _IQ_SHADOW_MLoadPackValue(&mload->wdr_tbl0[112], 0, &pSub->data[IQ_WDRLOC_NOSB_VTH], 13);
    _IQ_SHADOW_MLoadPackValue(&mload->wdr_tbl0[112], 13, &pSub->data[IQ_WDRLOC_NOSB_VGN], 13);
    _IQ_SHADOW_MLoadPackCurve(&mload->wdr_tbl0[168], &pSub->data[IQ_WDRLOC_ALPHA_S], 15);
    mload->wdr_tbl0[168] = IQCFG_U16(*pSub, IQ_WDRLOC_ALPHA_I);
    _IQ_SHADOW_MLoadPackValue(&mload->wdr_tbl0[168], 0, &pSub->data[IQ_WDRLOC_ALPHA_V], 16);
    _IQ_SHADOW_MLoadPackCurve(&mload->wdr_tbl0[224], &pSub->data[IQ_WDRLOC_BG1_WS], 12);
    mload->wdr_tbl0[224] = IQCFG_U16(*pSub, IQ_WDRLOC_BG1_WI);
    _IQ_SHADOW_MLoadPackValue(&mload->wdr_tbl0[224], 0, &pSub->data[IQ_WDRLOC_BG1_WV], 13);
    _IQ_SHADOW_MLoadPackCurve(&mload->wdr_tbl0[280], &pSub->data[IQ_WDRLOC_BG2_WS], 12);
    mload->wdr_tbl0[280] = IQCFG_U16(*pSub, IQ_WDRLOC_BG2_WI);
    _IQ_SHADOW_MLoadPackValue(&mload->wdr_tbl0[280], 0, &pSub->data[IQ_WDRLOC_BG2_WV], 13);
    _IQ_SHADOW_MLoadPackCurve(&mload->wdr_tbl0[336], &pSub->data[IQ_WDRLOC_SAT_S], 15);
    mload->wdr_tbl0[336] = IQCFG_U16(*pSub, IQ_WDRLOC_SAT_I);
    _IQ_SHADOW_MLoadPackValue(&mload->wdr_tbl0[336], 0, &pSub->data[IQ_WDRLOC_SAT_CB], 16);
    _IQ_SHADOW_MLoadPackValue(&mload->wdr_tbl0[336], 16, &pSub->data[IQ_WDRLOC_SAT_CR], 16);
    _IQ_SHADOW_MLoadPackCurve(&mload->wdr_tbl0[504], &pSub->data[IQ_WDRLOC_BG2_LY1_WS], 12);
    mload->wdr_tbl0[504] = IQCFG_U16(*pSub, IQ_WDRLOC_BG2_LY1_WI);
    _IQ_SHADOW_MLoadPackValue(&mload->wdr_tbl0[504], 0, &pSub->data[IQ_WDRLOC_BG2_LY1_WV], 13);
    if (!ratioChanged)
    {
        for (i = 0; i < 92; i++)
        {
            mload->wdr_tbl1[i] = mload->wdr_tbl1[i + 92];
        }
    }
    if (pIqInput->nMode == IQ_MODE_HDR)
    {
        fbS = &pSub->data[IQ_WDRLOC_FB_S_HDR];
        fbV = (const u16 *)&pSub->data[IQ_WDRLOC_FB_V_HDR];
    }
    else
    {
        fbS = &pSub->data[IQ_WDRLOC_FB_S];
        fbV = (const u16 *)&pSub->data[IQ_WDRLOC_FB_V];
    }
    for (i = 0; i < 7; i++)
    {
        tmp_line = _IQ_SHADOW_MLoadPack5(&fbS[i * 9], 9);
        CamOsMemcpy(&mload->wdr_tbl1[92 + i * 4], &tmp_line, 8);
    }
    for (i = 0; i < 16; i++)
    {
        tmp_line = _IQ_SHADOW_MLoadPack12(&fbV[i * 4], 4);
        CamOsMemcpy(&mload->wdr_tbl1[120 + i * 4], &tmp_line, 8);
    }
    if (handle->frameCnt != 0 && ratioChanged)
    {
        for (i = 0; i < 92; i++)
        {
            mload->wdr_tbl1[i] = mload->wdr_tbl1[i + 92];
        }
    }
    for (i = 0; i < 17; i++)
    {
        tmp_line = linearC[i * 2] & 0xfffff;
        if (i != 16)
        {
            tmp_line |= (MS_U64)(linearC[i * 2 + 1] & 0xfffff) << 20;
        }
        CamOsMemcpy(&mload->wdr_tbl2[i * 4], &tmp_line, 8);
    }
    for (i = 0; i < 17; i++)
    {
        tmp_line = nonlinearC[i * 2] & 0xfff;
        if (i != 16)
        {
            tmp_line |= (u32)nonlinearC[i * 2 + 1] << 20;
        }
        CamOsMemcpy(&mload->wdr_tbl2[68 + i * 4], &tmp_line, 8);
    }
    handle->MloadShd->dirty |= (1 << E_ISP_MLOAD_SHAD_WDR_TBL0) | (1 << E_ISP_MLOAD_SHAD_WDR_TBL1) | (1 << E_ISP_MLOAD_SHAD_WDR_TBL2);
    return 0;
}

int IQ_SHADOW_RegSetInit(iq_handle_t *handle)
{
    static u32 s_u4DefaultH[129] = {
        0xfd369736, 0xfd369736, 0xfd379735, 0xfd379735, 0xfd389734, 0xfd389734, 0xfd399733, 0xfd399733, 0xfd3a9732, 0xfd3a9732, 0xfd3b9731, 0xfd3b9731,
        0xfd3c9730, 0xfc3d9730, 0xfc3e972f, 0xfc3e972f, 0xfc3f972e, 0xfc3f972e, 0xfd3f972d, 0xfd3f972d, 0xfd3f972d, 0xfd40972c, 0xfd40972c, 0xfd42962b,
        0xfd42962b, 0xfd43962a, 0xfd43962a, 0xfd449629, 0xfd449629, 0xfd459628, 0xfd459628, 0xfd459628, 0xfd469627, 0xfd479527, 0xfd489526, 0xfd489526,
        0xfd499525, 0xfd499525, 0xfd499525, 0xfd4a9524, 0xfd4b9424, 0xfd4c9423, 0xfd4c9423, 0xfd4d9422, 0xfd4d9422, 0xfd4d9422, 0xfd4f9321, 0xfd4f9321,
        0xfd509320, 0xfd509320, 0xfd509320, 0xfd51931f, 0xfd52921f, 0xfe52921e, 0xfe52921e, 0xfe52921e, 0xfe53921d, 0xfe54911d, 0xfe55911c, 0xfe55911c,
        0xfe55911c, 0xfe57901b, 0xfe57901b, 0xfe57901b, 0xfe58901a, 0xfe598f1a, 0xfe5a8f19, 0xfe5a8f19, 0xfe5a8f19, 0xff5b8e18, 0xff5b8e18, 0xff5b8e18,
        0xff5c8e17, 0xff5d8d17, 0xff5d8d17, 0xff5e8d16, 0xff5f8c16, 0xff5f8c16, 0x5f8c15, 0x608b15, 0x608b15, 0x618b14, 0x618b14, 0x628a14, 0x638a13, 0x638a13,
        0x648913, 0x1648912, 0x1648912, 0x1658812, 0x1668811, 0x1668811, 0x1678711, 0x1688710, 0x1688710, 0x2688610, 0x2688610, 0x26a850f, 0x26a850f,
        0x26a850f, 0x26c840e, 0x26c840e, 0x26c840e, 0x26d830e, 0x36d830d, 0x36e820d, 0x36e820d, 0x36d820c, 0x46f810c, 0x46f810c, 0x470800c, 0x471800b,
        0x471800b, 0x4727f0b, 0x4727f0b, 0x6727e0a, 0x5737e0a, 0x5747d0a, 0x5747d0a, 0x6747d09, 0x6757c09, 0x6757c09, 0x6767b09, 0x7767b08, 0x7777a08,
        0x7777a08, 0x7777a08, 0x7787908, 0x7787908,
    };
    static u32 s_u4DefaultV[129] = {
        0xfd369736, 0xfd369736, 0xfd379735, 0xfd379735, 0xfd389734, 0xfd389734, 0xfd399733, 0xfd399733, 0xfd3a9732, 0xfd3a9732, 0xfd3b9731, 0xfd3b9731,
        0xfd3c9730, 0xfc3d9730, 0xfc3e972f, 0xfc3e972f, 0xfc3f972e, 0xfc3f972e, 0xfd3f972d, 0xfd3f972d, 0xfd3f972d, 0xfd40972c, 0xfd40972c, 0xfd42962b,
        0xfd42962b, 0xfd43962a, 0xfd43962a, 0xfd449629, 0xfd449629, 0xfd459628, 0xfd459628, 0xfd459628, 0xfd469627, 0xfd479527, 0xfd489526, 0xfd489526,
        0xfd499525, 0xfd499525, 0xfd499525, 0xfd4a9524, 0xfd4b9424, 0xfd4c9423, 0xfd4c9423, 0xfd4d9422, 0xfd4d9422, 0xfd4d9422, 0xfd4f9321, 0xfd4f9321,
        0xfd509320, 0xfd509320, 0xfd509320, 0xfd51931f, 0xfd52921f, 0xfe52921e, 0xfe52921e, 0xfe52921e, 0xfe53921d, 0xfe54911d, 0xfe55911c, 0xfe55911c,
        0xfe55911c, 0xfe57901b, 0xfe57901b, 0xfe57901b, 0xfe58901a, 0xfe598f1a, 0xfe5a8f19, 0xfe5a8f19, 0xfe5a8f19, 0xff5b8e18, 0xff5b8e18, 0xff5b8e18,
        0xff5c8e17, 0xff5d8d17, 0xff5d8d17, 0xff5e8d16, 0xff5f8c16, 0xff5f8c16, 0x5f8c15, 0x608b15, 0x608b15, 0x618b14, 0x618b14, 0x628a14, 0x638a13, 0x638a13,
        0x648913, 0x1648912, 0x1648912, 0x1658812, 0x1668811, 0x1668811, 0x1678711, 0x1688710, 0x1688710, 0x2688610, 0x2688610, 0x26a850f, 0x26a850f,
        0x26a850f, 0x26c840e, 0x26c840e, 0x26c840e, 0x26d830e, 0x36d830d, 0x36e820d, 0x36e820d, 0x36f820c, 0x46f810c, 0x46f810c, 0x470800c, 0x471800b,
        0x471800b, 0x4727f0b, 0x4727f0b, 0x6727e0a, 0x5737e0a, 0x5747d0a, 0x5747d0a, 0x6747d09, 0x6757c09, 0x6757c09, 0x6767b09, 0x7767b08, 0x7777a08,
        0x7777a08, 0x7777a08, 0x7787908, 0x7787908,
    };
    MS_U32 item;
    int i;

    for (item = 0; item < 91; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &handle->iq.IQ_INIT[0].data[IQ_INIT_NR3D_DIFFBLUR_EN + g_iqInitOffset[item]], E_DBG_IQ_INIT_NR3D_DIFFBLUR_EN + item);
    }
    for (i = 0; i < 129; i++)
    {
        handle->MloadShd->Shd.alsc_h[i * 2] = s_u4DefaultH[i];
        handle->MloadShd->Shd.alsc_h[i * 2 + 1] = s_u4DefaultH[i] >> 16;
    }
    handle->MloadShd->dirty |= 1 << E_ISP_MLOAD_SHAD_ALSC_H;
    for (i = 0; i < 129; i++)
    {
        handle->MloadShd->Shd.alsc_v[i * 2] = s_u4DefaultV[i];
        handle->MloadShd->Shd.alsc_v[i * 2 + 1] = s_u4DefaultV[i] >> 16;
    }
    handle->MloadShd->dirty |= 1 << E_ISP_MLOAD_SHAD_ALSC_V;
    for (i = 0; i < 129; i++)
    {
        handle->MloadShd->Shd.fpn_df_h[i * 2] = s_u4DefaultH[i];
        handle->MloadShd->Shd.fpn_df_h[i * 2 + 1] = s_u4DefaultH[i] >> 16;
    }
    handle->MloadShd->dirty |= 1 << E_ISP_MLOAD_SHAD_FPN_DF_H;
    for (i = 0; i < 129; i++)
    {
        handle->MloadShd->Shd.fpn_df_v[i * 2] = s_u4DefaultV[i];
        handle->MloadShd->Shd.fpn_df_v[i * 2 + 1] = s_u4DefaultV[i] >> 16;
    }
    handle->MloadShd->dirty |= 1 << E_ISP_MLOAD_SHAD_FPN_DF_V;
    return 0;
}

int IQ_SHADOW_RegSetDecomp(iq_handle_t *handle, IQ_DECOMP_CFG *cfg)
{
    MS_U32 item;

    for (item = 0; item < 5; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_DECOMP_EN + g_iqDecompOffset[item]], E_DBG_IQ_DECOMP_EN + item);
    }
    handle->IspRegShd->dirty[E_SHAD_DECOMP] = 1;
    return 0;
}

int IQ_SHADOW_RegSetDecompP1(iq_handle_t *handle, IQ_DECOMP_P1_CFG *cfg)
{
    MS_U32 item;

    for (item = 0; item < 5; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_DECOMP_P1_EN + g_iqDecompP1Offset[item]], E_DBG_IQ_DECOMP_P1_EN + item);
    }
    handle->IspRegShd->dirty[E_SHAD_DECOMP_P1] = 1;
    return 0;
}

int IQ_SHADOW_RegSetBnr(iq_handle_t *handle, IQ_BNR_CFG *cfg)
{
    return 0;
}

#define DNR_REG_HISTW_LUT_M2S 0x31
#define DNR_REG_MOT_LUT 0x45

static void _IQ_SHADOW_Nr3dResetMotion(IQ_NR3D_CFG *cfg)
{
    int i;

    cfg->data[IQ_NR3D_SW_K1] = 0;
    cfg->data[IQ_NR3D_SW_K2] = 0;
    cfg->data[IQ_NR3D_SW_K2 + 1] = 0;
    cfg->data[IQ_NR3D_SW_K1_X] = 0;
    cfg->data[IQ_NR3D_SW_K2_X] = 0;
    cfg->data[IQ_NR3D_SW_K2_X + 1] = 0;
    cfg->data[IQ_NR3D_SW_K3] = 0;
    for (i = 0; i < 16; i++)
    {
        cfg->data[IQ_NR3D_MOTION_TH_BY_PREHIST + i] = 16;
        cfg->data[IQ_NR3D_MOTION_TH_X_BY_PREHIST + i] = 16;
        cfg->data[IQ_NR3D_MOTION_GAIN_BY_PREHIST + i] = 16;
        cfg->data[IQ_NR3D_MOTION_GAIN_X_BY_PREHIST + i] = 16;
        cfg->data[IQ_NR3D_MOTION_TH_BY_NBM + i] = 16;
        cfg->data[IQ_NR3D_MOTION_GAIN_BY_NBM + i] = 16;
    }
    for (i = 0; i < 5; i++)
    {
        cfg->data[IQ_NR3D_MOTION_TH_BY_EDGE + i] = 16;
        cfg->data[IQ_NR3D_MOTION_GAIN_BY_EDGE + i] = 16;
        cfg->data[IQ_NR3D_MOTION_TH_X_BY_EDGE + i] = 16;
        cfg->data[IQ_NR3D_MOTION_GAIN_X_BY_EDGE + i] = 16;
    }
    for (i = 0; i < 12; i++)
    {
        IQCFG_U16(*cfg, IQ_NR3D_MOTION_TH_X_R + i * 2) = 0;
        IQCFG_U16(*cfg, IQ_NR3D_MOTION_TH_X_G + i * 2) = 0;
        IQCFG_U16(*cfg, IQ_NR3D_MOTION_TH_X_B + i * 2) = 0;
        IQCFG_U16(*cfg, IQ_NR3D_MOTION_GAIN_X_R + i * 2) = 0x1000;
        IQCFG_U16(*cfg, IQ_NR3D_MOTION_GAIN_X_G + i * 2) = 0x1000;
        IQCFG_U16(*cfg, IQ_NR3D_MOTION_GAIN_X_B + i * 2) = 0x1000;
        IQCFG_U16(*cfg, IQ_NR3D_MOTION_TH_R + i * 2) = 0;
        IQCFG_U16(*cfg, IQ_NR3D_MOTION_TH_G + i * 2) = 0;
        IQCFG_U16(*cfg, IQ_NR3D_MOTION_TH_B + i * 2) = 0;
        IQCFG_U16(*cfg, IQ_NR3D_MOTION_GAIN_R + i * 2) = 0x1000;
        IQCFG_U16(*cfg, IQ_NR3D_MOTION_GAIN_G + i * 2) = 0x1000;
        IQCFG_U16(*cfg, IQ_NR3D_MOTION_GAIN_B + i * 2) = 0x1000;
    }
}

static void _IQ_SHADOW_Nr3dSetMotion(DrvIspShd_t *shd, MS_U32 th, MS_U32 gain)
{
    hal_reg_isp_dnr01 *dnr1 = &shd->ShdPerFrame.isp_3dnr1_cfg;
    hal_reg_isp_dnr02 *dnr2 = &shd->ShdPerFrame.isp_3dnr2_cfg;
    MS_U32 mdTh[12];
    MS_U32 mdGain[12];
    int i;

    for (i = 0; i < 12; i++)
    {
        mdTh[i] = th;
        mdGain[i] = gain;
    }
    for (i = 0; i < 3; i++)
    {
        CamOsMemcpy(&IQ_SHD_REG(*dnr2, g_regmap[E_DBG_IQ_NR3D_MOTION_TH_R + i].offset), mdTh, sizeof(mdTh));
        CamOsMemcpy(&IQ_SHD_REG(*dnr1, g_regmap[E_DBG_IQ_NR3D_MOTION_TH_X_R + i].offset), mdTh, sizeof(mdTh));
        CamOsMemcpy(&IQ_SHD_REG(*dnr2, g_regmap[E_DBG_IQ_NR3D_MOTION_GAIN_R + i].offset), mdGain, sizeof(mdGain));
        CamOsMemcpy(&IQ_SHD_REG(*dnr1, g_regmap[E_DBG_IQ_NR3D_MOTION_GAIN_X_R + i].offset), mdGain, sizeof(mdGain));
    }
}

static MS_S32 _IQ_SHADOW_CalcD3DStr(iq_handle_t *handle, MS_U32 str, int percent, int max)
{
    int strD3D = (int)(str * percent) / 100;

    return IQ_UTILITY_MinMaxNormalizationS32(handle->D3DCount, handle->D3DCounterThr, 1, IQ_CLIP(strD3D, 0, max), str);
}

int IQ_SHADOW_RegSetNr3d(iq_handle_t *handle, IQ_NR3D_CFG *cfg)
{
    static const MS_U32 nodeTblObc[11] = {6, 3, 3, 3, 4, 4, 4, 4, 4, 5, 5};
    DrvIspShd_t *pIspRegShd;
    hal_reg_isp_dnr00 *dnr0;
    IQ_DOBC_CFG *pObc = &handle->iq_sub.IQ_DOBC;
    IQ_NR3D_CFG *pSub = &handle->iq_sub.IQ_NR3D;
    MI_ISP_IQ_DummyExType_t *dummy = &handle->IQAPI20.DUMMY_EX;
    MS_U32 tmpHistwM2S[16];
    MS_U32 motLut[8];
    MS_U32 item;
    u8 motLutVal;
    int lastNode;
    int obcEn;
    int i;

    if (handle->bIsRetrigger == 1)
    {
        _IQ_SHADOW_Nr3dResetMotion(pSub);
        handle->pIQ_IQTrigger(handle, IQ_PA_SEL, E_NR3D);
        handle->bIsRetrigger = 0;
    }
    for (item = 0; item < 106; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_NR3D_EN + g_iqNr3dOffset[item]], E_DBG_IQ_NR3D_EN + item);
    }
    handle->IspRegShd->dirty[E_SHAD_NR3D] = 1;
    pIspRegShd = handle->IspRegShd;
    dnr0 = &pIspRegShd->ShdPerFrame.isp_3dnr0_cfg;
    if (handle->IqInput->nBayerIIREn == E_MS_TRUE)
    {
        dnr0->reg_histw_lut_m2s_00 = 0;
    }
    if (handle->doIP1st[E_NR3D] == 0 && cfg->data[IQ_NR3D_STR] != 0)
    {
        dnr0->reg_1st_frame = 1;
        handle->doIP1st[E_NR3D] = 1;
        handle->pIQ_IQTrigger(handle, IQ_PA_SEL, E_NR3D);
    }
    else
    {
        dnr0->reg_1st_frame = 0;
    }
    dnr0->reg_manual_frame_count_en = 1;
    dnr0->reg_manual_frame_count = handle->IqInput->nFrameCount;
    if (handle->IqInput->nMode == IQ_MODE_HDR)
    {
        dnr0->reg_ob_r = 0;
        dnr0->reg_ob_gr = 0;
        dnr0->reg_ob_gb = 0;
        dnr0->reg_ob_b = 0;
    }
    else
    {
        obcEn = dummy->bEnable == E_SS_IQ_TRUE ? dummy->stManual.stParaAPI.s16DummyEx3 : 0;
        if (handle->IqInput->nAibnrMode == 1 || obcEn >= 2)
        {
            dnr0->reg_ob_r = (IQCFG_U32(*pObc, IQ_DOBC_R_OFST) >> 2) * 7 / 10;
            dnr0->reg_ob_gr = (IQCFG_U32(*pObc, IQ_DOBC_GR_OFST) >> 2) * 7 / 10;
            dnr0->reg_ob_gb = (IQCFG_U32(*pObc, IQ_DOBC_GB_OFST) >> 2) * 7 / 10;
            dnr0->reg_ob_b = (IQCFG_U32(*pObc, IQ_DOBC_B_OFST) >> 2) * 7 / 10;
        }
        else
        {
            dnr0->reg_ob_r = 0;
            dnr0->reg_ob_gr = 0;
            dnr0->reg_ob_gb = 0;
            dnr0->reg_ob_b = 0;
            if (obcEn == 1)
            {
                CamOsMemcpy(&IQ_SHD_REG(pIspRegShd->ShdPerFrame.isp_3dnr2_cfg, g_regmap[E_DBG_IQ_NR3D_NPF_NODE_DIST].offset), nodeTblObc, 10 * sizeof(nodeTblObc[0]));
                pIspRegShd->ShdPerFrame.isp_3dnr2_cfg.reg_npf_node_dist_10 = nodeTblObc[10];
            }
        }
    }
    if (handle->D3DCount != 0)
    {
        pIspRegShd->dirty[E_SHAD_YEE] = 1;
        pIspRegShd->dirty[E_SHAD_YEE1] = 1;
        pIspRegShd->dirty[E_SHAD_GNR] = 1;
        pIspRegShd->ShdPerFrame.isp_yee02_cfg.reg_yee_edge_gain = _IQ_SHADOW_CalcD3DStr(handle, IQCFG_U16(handle->iq_sub.IQ_YEE, IQ_YEE_EDGE_GAIN), 100 - handle->D3DPercentValue, 1023);
        pIspRegShd->ShdPerFrame.isp_yee12_cfg.reg_yee_edge_gain = _IQ_SHADOW_CalcD3DStr(handle, IQCFG_U16(handle->iq_sub.IQ_YEE1, IQ_YEE1_EDGE_GAIN), 100 - handle->D3DPercentValue, 1023);
        pIspRegShd->ShdPerFrame.isp_mlnr0_cfg.reg_mlnr_nrstr0 = _IQ_SHADOW_CalcD3DStr(handle, IQCFG_U16(handle->iq_sub.IQ_GNR, IQ_GNR_NRSTR), handle->D3DPercentValue + 100, 256);
        pIspRegShd->ShdPerFrame.isp_mlnr0_cfg.reg_mlnr_nrstr1 = _IQ_SHADOW_CalcD3DStr(handle, IQCFG_U16(handle->iq_sub.IQ_GNR, IQ_GNR_NRSTR + 2), handle->D3DPercentValue + 100, 256);
        if (handle->D3DCount == 1)
        {
            handle->pIQ_IQTrigger(handle, IQ_PA_SEL, E_YEE);
            handle->pIQ_IQTrigger(handle, IQ_PA_SEL, E_YEE1);
            handle->pIQ_IQTrigger(handle, IQ_PA_SEL, E_GNR);
        }
        else if (handle->D3DCounterThr == handle->D3DCount)
        {
            _IQ_SHADOW_Nr3dSetMotion(handle->IspRegShd, 0, 0x1000);
            memset(motLut, 0, sizeof(motLut));
            CamOsMemcpy(&IQ_SHD_REG(handle->IspRegShd->ShdPerFrame.isp_3dnr0_cfg, g_regmap[E_DBG_IQ_NR3D_MOT_LUT].offset), motLut, sizeof(motLut));
        }
    }
    if ((int)handle->uTNRIncreaseCnt == (int)handle->uTNRIncreaseCntThr || (int)handle->uTNRIncreaseCnt == handle->uTNRIncreaseCntThr - 1)
    {
        _IQ_SHADOW_Nr3dSetMotion(handle->IspRegShd, 0x3fff, 0);
    }
    if (handle->uTNRMotLutIncreaseCnt + 1 == (int)handle->uTNRMotLutIncreaseCntThr)
    {
        CamOsMemcpy(handle->u4HistwM2S, &IQ_SHD_REG(handle->IspRegShd->ShdPerFrame.isp_3dnr0_cfg, g_regmap[E_DBG_IQ_NR3D_HISTW_LUT_M2S].offset), sizeof(handle->u4HistwM2S));
        handle->uHistwM2SSmoCnt = 16;
    }
    if (handle->uHistwM2SSmoCnt > 0)
    {
        lastNode = IQ_MIN(handle->uHistwM2SSmoCnt - 1, 15);
        handle->uHistwM2SSmoCnt = lastNode;
        for (i = 0; i < 16; i++)
        {
            tmpHistwM2S[i] = handle->u4HistwM2S[i < lastNode ? lastNode : i];
        }
        dnr0 = &handle->IspRegShd->ShdPerFrame.isp_3dnr0_cfg;
        CamOsMemcpy(&IQ_SHD_REG(*dnr0, g_regmap[E_DBG_IQ_NR3D_HISTW_LUT_M2S].offset), tmpHistwM2S, sizeof(tmpHistwM2S));
        if (handle->bEnTNRIncreaseDebugMsg == 1)
        {
            for (i = 0; i < 15; i++)
            {
                motLutVal = IQ_SHD_REG(*dnr0, DNR_REG_MOT_LUT + i / 2) >> i % 2 * 8;
                CamOsPrintf("3DNR - MotLut Cnt = %3d / %3d, mot_lut[%2d] = %3u, histw_lut_m2s[%2d] = %4u \r\n", (int)handle->uHistwM2SSmoCnt + 1, 16, i, motLutVal, i, IQ_SHD_REG(*dnr0, DNR_REG_HISTW_LUT_M2S + i) & 0xfff);
            }
            CamOsPrintf("3DNR - MotLut Cnt = %3d / %3d,                  , histw_lut_m2s[%2d] = %4u \r\n\n", (int)handle->uHistwM2SSmoCnt + 1, 16, 15, dnr0->reg_histw_lut_m2s_15);
        }
    }
    if (handle->uTNRIncreaseCnt < 0)
    {
        return 0;
    }
    handle->IspRegShd->Shd.isp_tnr_cfg.reg_tnr_str_y = IQ_UTILITY_MinMaxNormalizationS32(handle->uTNRIncreaseCnt + 1, handle->uTNRIncreaseCntThr, 0, 127, pSub->data[IQ_NR3D_TNR_STR_Y]);
    handle->IspRegShd->Shd.isp_tnr_cfg.reg_tnr_str_c = IQ_UTILITY_MinMaxNormalizationS32(handle->uTNRIncreaseCnt + 1, handle->uTNRIncreaseCntThr, 0, 127, pSub->data[IQ_NR3D_TNR_STR_C]);
    if (handle->bEnTNRIncreaseDebugMsg == 1)
    {
        CamOsPrintf("3DNR - IncreaseCnt = %3hhu / %3hhu, Str Y/C = %4u / %4u \r\n", (int)handle->uTNRIncreaseCnt + 1, handle->uTNRIncreaseCntThr, handle->IspRegShd->Shd.isp_tnr_cfg.reg_tnr_str_y, handle->IspRegShd->Shd.isp_tnr_cfg.reg_tnr_str_c);
    }
    return 0;
}

int IQ_SHADOW_RegSetNr3dP1(iq_handle_t *handle, IQ_NR3D_P1_CFG *cfg)
{
    return 0;
}

int IQ_SHADOW_RegSetFpn(iq_handle_t *handle, IQ_FPN_CFG *cfg)
{
    IQ_FPN_CFG *pSub = &handle->iq_sub.IQ_FPN;
    ISP_MLoadMemLayout_t *mload = &handle->MloadShd->Shd;
    MS_U32 item;
    int i;

    for (item = 0; item < 35; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_FPN_EN + g_iqFpnOffset[item]], E_DBG_IQ_FPN_EN + item);
    }
    handle->IspRegShd->dirty[E_SHAD_FPN] = 1;
    if (cfg->data[IQ_FPN_EN] != 1)
    {
        return 0;
    }
    if (cfg->data[IQ_FPN_DF_EN] == 1)
    {
        for (i = 0; i < 459; i++)
        {
            mload->fpn_df[i * 4] = IQCFG_U16(*pSub, IQ_FPN_DF_R_TABLE + i * 2);
            mload->fpn_df[i * 4 + 1] = IQCFG_U16(*pSub, IQ_FPN_DF_G_TABLE + i * 2);
            mload->fpn_df[i * 4 + 2] = IQCFG_U16(*pSub, IQ_FPN_DF_B_TABLE + i * 2);
            mload->fpn_df[i * 4 + 3] = 0;
        }
        handle->MloadShd->dirty |= 1 << E_ISP_MLOAD_SHAD_FPN_DF;
    }
    if (cfg->data[IQ_FPN_FP_EN] != 1)
    {
        return 0;
    }
    for (i = 0; i < 1920; i++)
    {
        mload->fpn[i] = IQCFG_U16(*pSub, IQ_FPN_FP_TABLE + i * 2);
    }
    handle->MloadShd->dirty |= 1 << E_ISP_MLOAD_SHAD_FPN;
    return 0;
}

int IQ_SHADOW_RegSetFpnP1(iq_handle_t *handle, IQ_FPN_P1_CFG *cfg)
{
    return 0;
}

int IQ_SHADOW_RegSetAibnr(iq_handle_t *handle, IQ_AIBNR_CFG *cfg)
{
    hal_reg_isp_aibnr0 *pIsp_aibnr0_cfg;
    int nAibnrMode;
    MS_U32 item;

    for (item = 0; item < 41; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_AIBNR_ANF_EN + g_iqAibnrOffset[item]], E_DBG_IQ_AIBNR_ANF_EN + item);
    }
    handle->IspRegShd->dirty[E_SHAD_AIBNR] = 1;
    nAibnrMode = handle->IqInput->nAibnrMode;
    if (nAibnrMode > 0 && (nAibnrMode == 1 || nAibnrMode == 2))
    {
        pIsp_aibnr0_cfg = &handle->IspRegShd->Shd.isp_aibnr0_cfg;
        pIsp_aibnr0_cfg->reg_anf_mot_sel = 1;
        pIsp_aibnr0_cfg->reg_anf_pos_sel = 0;
    }
    return 0;
}

void IQ_SHADOW_RegSetObcStaPipe(iq_handle_t *handle)
{
    IQ_DOBC_CFG *pSub = &handle->iq_sub.IQ_DOBC;
    hal_reg_isp_vif_gain *vifGain = &handle->IspRegShd->ShdPerFrame.vif_gain_cfg;

    if (handle->IqInput->nAibnrMode == 1)
    {
        vifGain->reg_isp_obc0_r_ofst = handle->u16AIBNR_OB_OFST >> 6;
        vifGain->reg_isp_obc0_gr_ofst = handle->u16AIBNR_OB_OFST >> 6;
        vifGain->reg_isp_obc0_gb_ofst = handle->u16AIBNR_OB_OFST >> 6;
        vifGain->reg_isp_obc0_b_ofst = handle->u16AIBNR_OB_OFST >> 6;
        if (pSub->data[IQ_DOBC_EN] == 0)
        {
            vifGain->reg_isp_obc0_r_gain = 0x400;
            vifGain->reg_isp_obc0_gr_gain = 0x400;
            vifGain->reg_isp_obc0_gb_gain = 0x400;
            vifGain->reg_isp_obc0_b_gain = 0x400;
        }
        else
        {
            if (pSub->data[IQ_DOBC_BY_LUMA_EN] != 0)
            {
                vifGain->reg_isp_obc0_r_ofst = IQCFG_U16(*pSub, IQ_DOBC_LUMA_OFST_R + 29) >> 2;
                vifGain->reg_isp_obc0_gr_ofst = IQCFG_U16(*pSub, IQ_DOBC_LUMA_OFST_G + 29) >> 2;
                vifGain->reg_isp_obc0_gb_ofst = IQCFG_U16(*pSub, IQ_DOBC_LUMA_OFST_G + 29) >> 2;
                vifGain->reg_isp_obc0_b_ofst = IQCFG_U16(*pSub, IQ_DOBC_LUMA_OFST_B + 29) >> 2;
            }
            vifGain->reg_isp_obc0_r_gain = IQCFG_U16(*pSub, IQ_DOBC_R_GAIN);
            vifGain->reg_isp_obc0_gr_gain = IQCFG_U16(*pSub, IQ_DOBC_GR_GAIN);
            vifGain->reg_isp_obc0_gb_gain = IQCFG_U16(*pSub, IQ_DOBC_GB_GAIN);
            vifGain->reg_isp_obc0_b_gain = IQCFG_U16(*pSub, IQ_DOBC_B_GAIN);
        }
        vifGain->reg_isp_ae0_gain_0 = handle->nPostGain;
        vifGain->reg_isp_ae0_gain_1 = handle->nPostGain >> 16;
        vifGain->reg_isp_ae0_en_0 = 1;
        vifGain->reg_isp_obc0_en = 1;
    }
    else
    {
        vifGain->reg_isp_obc0_en = 0;
        vifGain->reg_isp_ae0_en_0 = 0;
    }
    handle->IspRegShd->dirty[E_SHAD_OBC_STA_PIPE] = 1;
}

#define DOBC_REG_LUMA_OFST_R 0x10
#define DOBC_REG_LUMA_OFST_G 0x20
#define DOBC_REG_LUMA_OFST_B 0x30

static void _IQ_SHADOW_SplitObcOfst(MS_U32 ispGain, MS_U32 ofst, MS_U32 *ofstBef, MS_U32 *ofstAft)
{
    MS_U32 ofstTotal = ispGain * ofst >> 10;

    if (ofstTotal <= 0x400)
    {
        *ofstBef = 0;
        *ofstAft = ofstTotal;
    }
    else
    {
        *ofstBef = (ofstTotal - 0x400) * 0x400 / ispGain;
        *ofstAft = ofstTotal - (ispGain * *ofstBef >> 10);
    }
}

static void _IQ_SHADOW_SetLumaOfst(void *dobc, u8 firstReg, const MS_U32 *ofst)
{
    u16 *reg = (u16 *)dobc + firstReg * 2;
    int i;

    for (i = 0; i < 8; i++)
    {
        reg[i * 4] = ofst[i];
        reg[i * 4 + 2] = (reg[i * 4 + 2] & ~0xf) | ((ofst[i] >> 16) & 0xf);
    }
}

int IQ_SHADOW_RegSetDobc(iq_handle_t *handle, IQ_DOBC_CFG *cfg)
{
    IQ_DOBC_CFG *pSub = &handle->iq_sub.IQ_DOBC;
    MI_ISP_IQ_DummyExType_t *dummy = &handle->IQAPI20.DUMMY_EX;
    IqInput_t *pIqInput;
    hal_reg_isp_dobc *dobc0;
    hal_reg_isp_dobc1 *dobc1;
    MS_U32 obcOffsetBef[4];
    MS_U32 obcOffsetAft[4];
    MS_U32 obc0LumaOfstR[8];
    MS_U32 obc0LumaOfstG[8];
    MS_U32 obc0LumaOfstB[8];
    MS_U32 obc1LumaOfstR[8];
    MS_U32 obc1LumaOfstG[8];
    MS_U32 obc1LumaOfstB[8];
    MS_U16 aibnrOfst;
    MS_U32 item;
    int i;

    for (item = 0; item < 17; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_DOBC_EN + g_iqDobcOffset[item]], E_DBG_IQ_DOBC_EN + item);
    }
    handle->IspRegShd->dirty[E_SHAD_DOBC0] = 1;
    handle->IspRegShd->dirty[E_SHAD_DOBC1] = 1;
    IQ_SHADOW_RegSetVifogoP1(handle);
    if (handle->IqInput->nAibnrMode == 1 || handle->IqInput->nAibnrMode == 3)
    {
        IQ_SHADOW_RegSetObcStaPipe(handle);
    }
    dobc0 = &handle->IspRegShd->ShdPerFrame.isp_dobc0_cfg;
    dobc1 = &handle->IspRegShd->ShdPerFrame.isp_dobc1_cfg;
    CamOsMemcpy(dobc1, dobc0, sizeof(*dobc1));
    pIqInput = handle->IqInput;
    if (pIqInput->nAibnrMode == 1)
    {
        aibnrOfst = handle->u16AIBNR_OB_OFST;
        dobc1->reg_dobc_ofst_r_0 = aibnrOfst << 4;
        dobc1->reg_dobc_ofst_r_1 = aibnrOfst >> 12;
        dobc1->reg_dobc_ofst_gr_0 = aibnrOfst << 4;
        dobc1->reg_dobc_ofst_gr_1 = aibnrOfst >> 12;
        dobc1->reg_dobc_ofst_gb_0 = aibnrOfst << 4;
        dobc1->reg_dobc_ofst_gb_1 = aibnrOfst >> 12;
        dobc1->reg_dobc_ofst_b_0 = aibnrOfst << 4;
        dobc1->reg_dobc_ofst_b_1 = aibnrOfst >> 12;
        dobc1->reg_dobc_en = 1;
        dobc0->reg_dobc_en = 0;
        dobc1->reg_dobc_gain_r = 0x400;
        dobc1->reg_dobc_gain_gr = 0x400;
        dobc1->reg_dobc_gain_gb = 0x400;
        dobc1->reg_dobc_gain_b = 0x400;
        if (pSub->data[IQ_DOBC_EN] != 0 && pSub->data[IQ_DOBC_BY_LUMA_EN] != 0)
        {
            for (i = 0; i < 8; i++)
            {
                obc0LumaOfstR[i] = IQCFG_U32(*pSub, IQ_DOBC_LUMA_OFST_R + i * 4);
                obc0LumaOfstG[i] = IQCFG_U32(*pSub, IQ_DOBC_LUMA_OFST_G + i * 4);
                obc0LumaOfstB[i] = IQCFG_U32(*pSub, IQ_DOBC_LUMA_OFST_B + i * 4);
            }
            _IQ_SHADOW_SetLumaOfst(dobc1, DOBC_REG_LUMA_OFST_R, obc0LumaOfstR);
            _IQ_SHADOW_SetLumaOfst(dobc1, DOBC_REG_LUMA_OFST_G, obc0LumaOfstG);
            _IQ_SHADOW_SetLumaOfst(dobc1, DOBC_REG_LUMA_OFST_B, obc0LumaOfstB);
        }
        IQ_SHADOW_RegSetOgo(handle, &handle->iq_sub.IQ_OGO);
        return 0;
    }
    if (pIqInput->nMode >= IQ_MODE_HDR && pIqInput->nMode <= IQ_MODE_RGBIR)
    {
        dobc0->reg_dobc_ofst_r_0 = IQCFG_U16(*pSub, IQ_DOBC_R_OFST) << 4;
        dobc0->reg_dobc_ofst_r_1 = IQCFG_U16(*pSub, IQ_DOBC_R_OFST) >> 12;
        dobc0->reg_dobc_ofst_gr_0 = IQCFG_U16(*pSub, IQ_DOBC_GR_OFST) << 4;
        dobc0->reg_dobc_ofst_gr_1 = IQCFG_U16(*pSub, IQ_DOBC_GR_OFST) >> 12;
        dobc0->reg_dobc_ofst_gb_0 = IQCFG_U16(*pSub, IQ_DOBC_GB_OFST) << 4;
        dobc0->reg_dobc_ofst_gb_1 = IQCFG_U16(*pSub, IQ_DOBC_GB_OFST) >> 12;
        dobc0->reg_dobc_ofst_b_0 = IQCFG_U16(*pSub, IQ_DOBC_B_OFST) << 4;
        dobc0->reg_dobc_ofst_b_1 = IQCFG_U16(*pSub, IQ_DOBC_B_OFST) >> 12;
        dobc1->reg_dobc_gain_r = 0x400;
        dobc1->reg_dobc_gain_gr = 0x400;
        dobc1->reg_dobc_gain_gb = 0x400;
        dobc1->reg_dobc_gain_b = 0x400;
        if (pSub->data[IQ_DOBC_BY_LUMA_EN] != 0 && (pIqInput->nMode == IQ_MODE_HDR || pIqInput->nMode == IQ_MODE_HDR_EMBED))
        {
            dobc1->reg_dobc_by_luma_en = 1;
            dobc0->reg_dobc_by_luma_en = 0;
        }
        else
        {
            dobc1->reg_dobc_en = 0;
        }
        return 0;
    }
    if (pIqInput->nMode != IQ_MODE_NORMAL)
    {
        return 0;
    }
    if (dummy->bEnable == E_SS_IQ_TRUE && dummy->stManual.stParaAPI.s16DummyEx3 > 0)
    {
        dobc0->reg_dobc_en = 0;
        dobc1->reg_dobc_en = pSub->data[IQ_DOBC_EN];
        dobc1->reg_dobc_ofst_r_0 = IQCFG_U16(*pSub, IQ_DOBC_R_OFST) << 4;
        dobc1->reg_dobc_ofst_r_1 = IQCFG_U16(*pSub, IQ_DOBC_R_OFST) >> 12;
        dobc1->reg_dobc_ofst_gr_0 = IQCFG_U16(*pSub, IQ_DOBC_GR_OFST) << 4;
        dobc1->reg_dobc_ofst_gr_1 = IQCFG_U16(*pSub, IQ_DOBC_GR_OFST) >> 12;
        dobc1->reg_dobc_ofst_gb_0 = IQCFG_U16(*pSub, IQ_DOBC_GB_OFST) << 4;
        dobc1->reg_dobc_ofst_gb_1 = IQCFG_U16(*pSub, IQ_DOBC_GB_OFST) >> 12;
        dobc1->reg_dobc_ofst_b_0 = IQCFG_U16(*pSub, IQ_DOBC_B_OFST) << 4;
        dobc1->reg_dobc_ofst_b_1 = IQCFG_U16(*pSub, IQ_DOBC_B_OFST) >> 12;
        dobc1->reg_dobc_gain_r = IQCFG_U16(*pSub, IQ_DOBC_R_GAIN);
        dobc1->reg_dobc_gain_gr = IQCFG_U16(*pSub, IQ_DOBC_GR_GAIN);
        dobc1->reg_dobc_gain_gb = IQCFG_U16(*pSub, IQ_DOBC_GB_GAIN);
        dobc1->reg_dobc_gain_b = IQCFG_U16(*pSub, IQ_DOBC_B_GAIN);
    }
    else
    {
        dobc0->reg_dobc_en = pSub->data[IQ_DOBC_EN] != 0;
        dobc1->reg_dobc_en = pSub->data[IQ_DOBC_EN] != 0;
        dobc0->reg_dobc_gain_r = 0x400;
        dobc0->reg_dobc_gain_gr = 0x400;
        dobc0->reg_dobc_gain_gb = 0x400;
        dobc0->reg_dobc_gain_b = 0x400;
        dobc1->reg_dobc_gain_r = IQCFG_U16(*pSub, IQ_DOBC_R_GAIN);
        dobc1->reg_dobc_gain_gr = IQCFG_U16(*pSub, IQ_DOBC_GR_GAIN);
        dobc1->reg_dobc_gain_gb = IQCFG_U16(*pSub, IQ_DOBC_GB_GAIN);
        dobc1->reg_dobc_gain_b = IQCFG_U16(*pSub, IQ_DOBC_B_GAIN);
        if (pSub->data[IQ_DOBC_BY_LUMA_EN] == 0)
        {
            _IQ_SHADOW_SplitObcOfst(pIqInput->nIspGain, IQCFG_U16(*pSub, IQ_DOBC_R_OFST), &obcOffsetBef[0], &obcOffsetAft[0]);
            _IQ_SHADOW_SplitObcOfst(pIqInput->nIspGain, IQCFG_U16(*pSub, IQ_DOBC_GR_OFST), &obcOffsetBef[1], &obcOffsetAft[1]);
            _IQ_SHADOW_SplitObcOfst(pIqInput->nIspGain, IQCFG_U16(*pSub, IQ_DOBC_GB_OFST), &obcOffsetBef[2], &obcOffsetAft[2]);
            _IQ_SHADOW_SplitObcOfst(pIqInput->nIspGain, IQCFG_U16(*pSub, IQ_DOBC_B_OFST), &obcOffsetBef[3], &obcOffsetAft[3]);
            dobc0->reg_dobc_ofst_r_0 = obcOffsetBef[0] << 4;
            dobc0->reg_dobc_ofst_r_1 = obcOffsetBef[0] >> 12;
            dobc0->reg_dobc_ofst_gr_0 = obcOffsetBef[1] << 4;
            dobc0->reg_dobc_ofst_gr_1 = obcOffsetBef[1] >> 12;
            dobc0->reg_dobc_ofst_gb_0 = obcOffsetBef[2] << 4;
            dobc0->reg_dobc_ofst_gb_1 = obcOffsetBef[2] >> 12;
            dobc0->reg_dobc_ofst_b_0 = obcOffsetBef[3] << 4;
            dobc0->reg_dobc_ofst_b_1 = obcOffsetBef[3] >> 12;
            dobc1->reg_dobc_ofst_r_0 = obcOffsetAft[0] << 4;
            dobc1->reg_dobc_ofst_r_1 = obcOffsetAft[0] >> 12;
            dobc1->reg_dobc_ofst_gr_0 = obcOffsetAft[1] << 4;
            dobc1->reg_dobc_ofst_gr_1 = obcOffsetAft[1] >> 12;
            dobc1->reg_dobc_ofst_gb_0 = obcOffsetAft[2] << 4;
            dobc1->reg_dobc_ofst_gb_1 = obcOffsetAft[2] >> 12;
            dobc1->reg_dobc_ofst_b_0 = obcOffsetAft[3] << 4;
            dobc1->reg_dobc_ofst_b_1 = obcOffsetAft[3] >> 12;
        }
        else
        {
            for (i = 0; i < 8; i++)
            {
                _IQ_SHADOW_SplitObcOfst(pIqInput->nIspGain, IQCFG_U32(*pSub, IQ_DOBC_LUMA_OFST_R + i * 4) >> 4, &obc0LumaOfstR[i], &obc1LumaOfstR[i]);
                _IQ_SHADOW_SplitObcOfst(pIqInput->nIspGain, IQCFG_U32(*pSub, IQ_DOBC_LUMA_OFST_G + i * 4) >> 4, &obc0LumaOfstG[i], &obc1LumaOfstG[i]);
                _IQ_SHADOW_SplitObcOfst(pIqInput->nIspGain, IQCFG_U32(*pSub, IQ_DOBC_LUMA_OFST_B + i * 4) >> 4, &obc0LumaOfstB[i], &obc1LumaOfstB[i]);
                obc0LumaOfstR[i] <<= 4;
                obc0LumaOfstG[i] <<= 4;
                obc0LumaOfstB[i] <<= 4;
                obc1LumaOfstR[i] <<= 4;
                obc1LumaOfstG[i] <<= 4;
                obc1LumaOfstB[i] <<= 4;
            }
            _IQ_SHADOW_SetLumaOfst(dobc0, DOBC_REG_LUMA_OFST_R, obc0LumaOfstR);
            _IQ_SHADOW_SetLumaOfst(dobc0, DOBC_REG_LUMA_OFST_G, obc0LumaOfstG);
            _IQ_SHADOW_SetLumaOfst(dobc0, DOBC_REG_LUMA_OFST_B, obc0LumaOfstB);
            _IQ_SHADOW_SetLumaOfst(dobc1, DOBC_REG_LUMA_OFST_R, obc1LumaOfstR);
            _IQ_SHADOW_SetLumaOfst(dobc1, DOBC_REG_LUMA_OFST_G, obc1LumaOfstG);
            _IQ_SHADOW_SetLumaOfst(dobc1, DOBC_REG_LUMA_OFST_B, obc1LumaOfstB);
        }
    }
    handle->pIQ_IQTrigger(handle, IQ_PA_SEL, E_NR3D);
    return 0;
}

int IQ_SHADOW_RegSetOgo(iq_handle_t *handle, IQ_OGO_CFG *cfg)
{
    IQ_DOBC_CFG *pObc = &handle->iq_sub.IQ_DOBC;
    hal_reg_isp_dobc *dobc0;
    MS_U16 postOfst;
    MS_U32 item;

    for (item = 0; item < 14; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_OGO_EN + g_iqOgoOffset[item]], E_DBG_IQ_OGO_EN + item);
    }
    handle->IspRegShd->dirty[E_SHAD_OGO] = 1;
    dobc0 = &handle->IspRegShd->ShdPerFrame.isp_dobc0_cfg;
    if (handle->IqInput->nAibnrMode != 1)
    {
        dobc0->reg_ogo_en = 0;
        return 0;
    }
    postOfst = handle->u16AIBNR_OB_OFST;
    dobc0->reg_ogo_r_ofst_0 = IQCFG_U16(*pObc, IQ_DOBC_R_OFST) << 4;
    dobc0->reg_ogo_r_ofst_1 = IQCFG_U16(*pObc, IQ_DOBC_R_OFST) >> 12;
    dobc0->reg_ogo_r_ofst_post_0 = postOfst << 4;
    dobc0->reg_ogo_r_ofst_post_1 = postOfst >> 12;
    dobc0->reg_ogo_r_gain = ((u32)IQCFG_U16(*pObc, IQ_DOBC_R_GAIN) * handle->nPreGain + 512) >> 10;
    dobc0->reg_ogo_gr_ofst_0 = IQCFG_U16(*pObc, IQ_DOBC_GR_OFST) << 4;
    dobc0->reg_ogo_gr_ofst_1 = IQCFG_U16(*pObc, IQ_DOBC_GR_OFST) >> 12;
    dobc0->reg_ogo_gr_ofst_post_0 = postOfst << 4;
    dobc0->reg_ogo_gr_ofst_post_1 = postOfst >> 12;
    dobc0->reg_ogo_gr_gain = ((u32)IQCFG_U16(*pObc, IQ_DOBC_GR_GAIN) * handle->nPreGain + 512) >> 10;
    dobc0->reg_ogo_gb_ofst_0 = IQCFG_U16(*pObc, IQ_DOBC_GB_OFST) << 4;
    dobc0->reg_ogo_gb_ofst_1 = IQCFG_U16(*pObc, IQ_DOBC_GB_OFST) >> 12;
    dobc0->reg_ogo_gb_ofst_post_0 = postOfst << 4;
    dobc0->reg_ogo_gb_ofst_post_1 = postOfst >> 12;
    dobc0->reg_ogo_gb_gain = ((u32)IQCFG_U16(*pObc, IQ_DOBC_GB_GAIN) * handle->nPreGain + 512) >> 10;
    dobc0->reg_ogo_b_ofst_0 = IQCFG_U16(*pObc, IQ_DOBC_B_OFST) << 4;
    dobc0->reg_ogo_b_ofst_1 = IQCFG_U16(*pObc, IQ_DOBC_B_OFST) >> 12;
    dobc0->reg_ogo_b_ofst_post_0 = postOfst << 4;
    dobc0->reg_ogo_b_ofst_post_1 = postOfst >> 12;
    dobc0->reg_ogo_b_gain = ((u32)IQCFG_U16(*pObc, IQ_DOBC_B_GAIN) * handle->nPreGain + 512) >> 10;
    dobc0->reg_ogo_en = 1;
    return 0;
}

int IQ_SHADOW_RegSetVifOgo(iq_handle_t *handle)
{
    DrvIspShd_t *pIspRegShd;

    pIspRegShd = handle->IspRegShd;
    pIspRegShd->ShdPerFrame.vif_ogo_cfg.ogo_en = 0;
    pIspRegShd->ShdPerFrame.vif_aeg_cfg.aeg_en = 0;
    handle->IspRegShd->dirty[E_SHAD_VIF_OGO] = 1;
    return 0;
}

int IQ_SHADOW_RegSetVifogoP1(iq_handle_t *handle)
{
    u16 ofst;
    u16 rOfst;
    u16 grOfst;
    u16 gbOfst;
    u16 bOfst;
    u16 bGain;
    DrvIspShd_t *pIspRegShd;
    IQ_DOBC_CFG *pSub;
    IQ_OBC_P1_CFG *pSub2;

    pSub = &handle->iq_sub.IQ_DOBC;
    pSub2 = &handle->iq_sub.IQ_OBC_P1;
    pIspRegShd = handle->IspRegShd;
    if (handle->IqInput->nAibnrMode == 1)
    {
        if (pSub->data[IQ_DOBC_EN] != 0)
        {
            pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.r_ofst = IQCFG_U16(*pSub, IQ_DOBC_R_OFST) >> 4;
            pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.gr_ofst = IQCFG_U16(*pSub, IQ_DOBC_GR_OFST) >> 4;
            pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.gb_ofst = IQCFG_U16(*pSub, IQ_DOBC_GB_OFST) >> 4;
            pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.b_ofst = IQCFG_U16(*pSub, IQ_DOBC_B_OFST) >> 4;
            pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.r_gain = IQCFG_U16(*pSub, IQ_DOBC_R_GAIN);
            pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.gr_gain = IQCFG_U16(*pSub, IQ_DOBC_GR_GAIN);
            pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.gb_gain = IQCFG_U16(*pSub, IQ_DOBC_GB_GAIN);
            pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.b_gain = IQCFG_U16(*pSub, IQ_DOBC_B_GAIN);
            pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.r_ofst_post = 0;
            pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.gr_ofst_post = 0;
            pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.gb_ofst_post = 0;
            pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.b_ofst_post = 0;
        }
    }
    else
    {
        if (handle->IqInput->nMode != IQ_MODE_NORMAL)
        {
            rOfst = IQCFG_U16(*pSub2, IQ_OBC_P1_R_OFST);
            grOfst = IQCFG_U16(*pSub2, IQ_OBC_P1_GR_OFST);
            gbOfst = IQCFG_U16(*pSub2, IQ_OBC_P1_GB_OFST);
            bOfst = IQCFG_U16(*pSub2, IQ_OBC_P1_B_OFST);
            pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.ogo_en = pSub2->data[IQ_OBC_P1_EN];
            pIspRegShd->ShdPerFrame.vif_aeg_p1_cfg.dgain = handle->IqInput->nIspGain;
            pIspRegShd->ShdPerFrame.vif_aeg_p1_cfg.aeg_en = 1;
            if (pSub2->data[IQ_OBC_P1_EN] != 0)
            {
                pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.r_gain = IQCFG_U16(*pSub2, IQ_OBC_P1_R_GAIN);
                pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.gr_gain = IQCFG_U16(*pSub2, IQ_OBC_P1_GR_GAIN);
                pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.gb_gain = IQCFG_U16(*pSub2, IQ_OBC_P1_GB_GAIN);
                bGain = IQCFG_U16(*pSub2, IQ_OBC_P1_B_GAIN);
                pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.b_ofst = bOfst >> 4;
                pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.r_ofst_post = 0;
                pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.b_gain = bGain;
                pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.gr_ofst_post = 0;
                pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.r_ofst = rOfst >> 4;
                pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.gb_ofst_post = 0;
                pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.gr_ofst = grOfst >> 4;
                pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.b_ofst_post = 0;
                pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.gb_ofst = gbOfst >> 4;
            }
            handle->IspRegShd->dirty[E_SHAD_VIF_OGO_P1] = 1;
            return 0;
        }
        if (pSub->data[IQ_DOBC_EN] != 0)
        {
            if (pSub->data[IQ_DOBC_BY_LUMA_EN] == 0)
            {
                pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.r_ofst = IQCFG_U16(*pSub, IQ_DOBC_R_OFST) >> 4;
                pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.gr_ofst = IQCFG_U16(*pSub, IQ_DOBC_GR_OFST) >> 4;
                pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.gb_ofst = IQCFG_U16(*pSub, IQ_DOBC_GB_OFST) >> 4;
                ofst = IQCFG_U16(*pSub, IQ_DOBC_B_OFST) >> 4;
            }
            else
            {
                pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.r_ofst = IQCFG_U32(*pSub, IQ_DOBC_LUMA_OFST_R + 28) >> 8;
                pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.gr_ofst = IQCFG_U32(*pSub, IQ_DOBC_LUMA_OFST_G + 28) >> 8;
                pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.gb_ofst = IQCFG_U32(*pSub, IQ_DOBC_LUMA_OFST_G + 28) >> 8;
                ofst = IQCFG_U32(*pSub, IQ_DOBC_LUMA_OFST_B + 28) >> 8;
            }
            pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.b_ofst = ofst;
            pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.r_gain = IQCFG_U16(*pSub, IQ_DOBC_R_GAIN);
            pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.gr_gain = IQCFG_U16(*pSub, IQ_DOBC_GR_GAIN);
            pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.gb_gain = IQCFG_U16(*pSub, IQ_DOBC_GB_GAIN);
            pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.b_gain = IQCFG_U16(*pSub, IQ_DOBC_B_GAIN);
            pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.r_ofst_post = 0;
            pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.gr_ofst_post = 0;
            pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.gb_ofst_post = 0;
            pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.b_ofst_post = 0;
        }
    }
    pIspRegShd->ShdPerFrame.vif_aeg_p1_cfg.dgain = handle->IqInput->nIspGain;
    pIspRegShd->ShdPerFrame.vif_aeg_p1_cfg.aeg_en = 1;
    pIspRegShd->ShdPerFrame.vif_ogo_p1_cfg.ogo_en = pSub->data[IQ_DOBC_EN];
    handle->IspRegShd->dirty[E_SHAD_VIF_OGO_P1] = 1;
    return 0;
}

int IQ_SHADOW_RegSetObcP1(iq_handle_t *handle, IQ_OBC_P1_CFG *cfg)
{
    IQMode_e nMode;
    MS_U32 item;

    for (item = 0; item < 10; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_OBC_P1_EN + g_iqObcP1Offset[item]], E_DBG_IQ_OBC_P1_EN + item);
    }
    handle->IspRegShd->dirty[E_SHAD_OBC_P1] = 1;
    nMode = handle->IqInput->nMode;
    if (nMode == IQ_MODE_AIHDR || nMode == IQ_MODE_HDR)
    {
        IQ_SHADOW_RegSetVifogoP1(handle);
    }
    return 0;
}

int IQ_SHADOW_RegSetObcP2(iq_handle_t *handle, IQ_OBC_P2_CFG *cfg)
{
    return 0;
}

int IQ_SHADOW_RegSetGama16to16isp(iq_handle_t *handle, IQ_GAMA_16TO16_ISP_CFG *cfg)
{
    return 0;
}

int IQ_SHADOW_RegSetGamac2cP1isp(iq_handle_t *handle, IQ_GAMA_C2C_P1_ISP_CFG *cfg)
{
    return 0;
}

int IQ_SHADOW_RegSetLsc(iq_handle_t *handle, IQ_LSC_CFG *cfg)
{
    int dx;
    int dy;
    int distance;
    int log2Distance;
    DrvIspShd_t *pIspRegShd;
    u8 lsc_shift;
    MS_U32 item;

    for (item = 0; item < 11; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_LSC_EN + g_iqLscOffset[item]], E_DBG_IQ_LSC_EN + item);
    }
    handle->IspRegShd->dirty[E_SHAD_LSC] = 1;
    if (handle->iq_sub.IQ_LSC.data[IQ_LSC_SHIFT] != 0)
    {
        return 0;
    }
    dx = (int)handle->IqInput->nCropSizeW / 2;
    dy = (int)handle->IqInput->nCropSizeH / 2;
    log2Distance = 0;
    for (distance = dx * dx + dy * dy; distance > 1; distance >>= 1)
    {
        log2Distance++;
    }
    pIspRegShd = handle->IspRegShd;
    log2Distance -= 8;
    pIspRegShd->Shd.isp_lsc_cfg.reg_isp_lsc_center_x = (int)handle->IqInput->nCropSizeW / 2;
    pIspRegShd->Shd.isp_lsc_cfg.reg_isp_lsc_center_y = (int)handle->IqInput->nCropSizeH / 2;
    if (log2Distance < 0)
    {
        lsc_shift = 0;
    }
    else
    {
        if (log2Distance > 30)
        {
            log2Distance = 31;
        }
        lsc_shift = (u8)log2Distance & 0x1f;
    }
    pIspRegShd->Shd.isp_lsc_cfg.reg_isp_lsc_shift = lsc_shift;
    return 0;
}

int IQ_SHADOW_RegSetLscP1(iq_handle_t *handle, IQ_LSC_P1_CFG *cfg)
{
    return 0;
}

int IQ_SHADOW_RegSetAlscMirrorFlipTbl(MS_U16 *src, MS_U16 *dst, IQ_ORIT orit_cur, MS_U8 tblW, MS_U8 tblH)
{
    MS_U16 *pS = src;
    MS_U16 *pD = dst;
    MS_U16 *swap;
    int i;
    int j;

    if ((orit_cur & ~E_IQ_ORIT_M0F1R1) == E_IQ_ORIT_M1F0R0)
    {
        for (i = 0; i < tblH; i++)
        {
            for (j = 0; j < tblW; j++)
            {
                pD[i * tblW + j] = pS[i * tblW + tblW - 1 - j];
            }
        }
        swap = pS;
        pS = pD;
        pD = swap;
    }
    if ((orit_cur & ~E_IQ_ORIT_M1F0R1) == E_IQ_ORIT_M0F1R0)
    {
        for (i = 0; i < tblH; i++)
        {
            for (j = 0; j < tblW; j++)
            {
                pD[i * tblW + j] = pS[tblW * (tblH - 1 - i) + j];
            }
        }
        swap = pS;
        pS = pD;
        pD = swap;
    }
    if (orit_cur >= E_IQ_ORIT_M0F0R1 && orit_cur <= E_IQ_ORIT_M1F1R1)
    {
        for (i = 0; i < tblH; i++)
        {
            for (j = 0; j < tblW; j++)
            {
                pD[j * tblH + i] = pS[i * tblW + j];
            }
        }
        pS = pD;
    }
    if (pS != dst)
    {
        CamOsMemcpy(dst, pS, tblW * tblH * sizeof(*dst));
    }
    return 0;
}

MS_S32 IQ_SHADOW_RegSetAlscMirrorFlip(iq_handle_t *handle, char MirrorFlip)
{
    static const MS_U16 tblOfst[3] = {IQ_ALSC_R_GAIN_TABLE, IQ_ALSC_G_GAIN_TABLE, IQ_ALSC_B_GAIN_TABLE};
    IQ_ALSC_CFG *pSub = &handle->iq_sub.IQ_ALSC;
    MS_U16 *paraArrSrc;
    MS_U16 *dst;
    int i;

    paraArrSrc = ISP_SYS_MemCalloc((u32)handle->uALSCTblH * (u32)handle->uALSCTblW, 2);
    dst = ISP_SYS_MemCalloc((u32)handle->uALSCTblH * (u32)handle->uALSCTblW, 2);
    if (paraArrSrc == NULL || dst == NULL)
    {
        ISP_SYS_MemRelease(&paraArrSrc);
        ISP_SYS_MemRelease(&dst);
        return -1;
    }
    if (MirrorFlip != E_IQ_ORIT_M0F0R0)
    {
        for (i = 0; i < 3; i++)
        {
            CamOsMemcpy(paraArrSrc, &pSub->data[tblOfst[i]], handle->uALSCTblW * handle->uALSCTblH * 2);
            IQ_SHADOW_RegSetAlscMirrorFlipTbl(paraArrSrc, dst, MirrorFlip, handle->uALSCTblW, handle->uALSCTblH);
            CamOsMemcpy(&pSub->data[tblOfst[i]], dst, handle->uALSCTblW * handle->uALSCTblH * 2);
        }
    }
    ISP_SYS_MemRelease(&paraArrSrc);
    ISP_SYS_MemRelease(&dst);
    return 0;
}

#define ALSC_REG_EN 0x40

static MS_U32 _IQ_SHADOW_SumAlscLut(const MS_U8 *lut, int cnt)
{
    MS_U32 sum = 0;
    int i;

    for (i = 0; i < cnt; i++)
    {
        sum += lut[i] * 16;
    }
    return sum;
}

int IQ_SHADOW_RegSetAlsc(iq_handle_t *handle, IQ_ALSC_CFG *cfg)
{
    HalIspRegShadow_t *pShd;
    MS_U32 scaleTblW;
    MS_U32 scaleTblH;
    MS_U32 item;
    int i;

    if (cfg->data[IQ_ALSC_EN] == 1 && handle->orit_cur != E_IQ_ORIT_M0F0R0)
    {
        if (IQ_SHADOW_RegSetAlscMirrorFlip(handle, handle->orit_cur) != 0)
        {
            return -1;
        }
    }
    for (item = 0; item < 16; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_ALSC_EN + g_iqAlscOffset[item]], E_DBG_IQ_ALSC_EN + item);
    }
    handle->IspRegShd->dirty[E_SHAD_ALSC] = 1;
    if (cfg->data[IQ_ALSC_EN] == 1)
    {
        for (i = 0; i < handle->uALSCTblW * handle->uALSCTblH; i++)
        {
            handle->MloadShd->Shd.alsc_p0[i * 4] = IQCFG_U16(handle->iq_sub.IQ_ALSC, IQ_ALSC_R_GAIN_TABLE + i * 2);
            handle->MloadShd->Shd.alsc_p0[i * 4 + 1] = IQCFG_U16(handle->iq_sub.IQ_ALSC, IQ_ALSC_G_GAIN_TABLE + i * 2);
            handle->MloadShd->Shd.alsc_p0[i * 4 + 2] = IQCFG_U16(handle->iq_sub.IQ_ALSC, IQ_ALSC_B_GAIN_TABLE + i * 2);
            handle->MloadShd->Shd.alsc_p0[i * 4 + 3] = 0;
        }
        handle->MloadShd->dirty |= 1 << E_ISP_MLOAD_SHAD_ALSC_P0;
    }
    pShd = &handle->IspRegShd->Shd;
    if (handle->orit_cur >= E_IQ_ORIT_M0F0R1 && handle->orit_cur <= E_IQ_ORIT_M1F1R1)
    {
        pShd->isp_alsc_cfg.reg_alsc_portrait_en = 1;
        pShd->isp_alsc_cfg.reg_alsc_gtbl_width_m1 = handle->uALSCTblH - 1;
        pShd->isp_alsc_cfg.reg_alsc_gtbl_height_m1 = handle->uALSCTblW - 1;
        pShd->isp_alsc_cfg.reg_alsc_gtbl_pitch = handle->uALSCTblH;
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_ALSC_DEL_X_LUT], E_DBG_IQ_ALSC_DEL_Y_LUT);
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_ALSC_DEL_Y_LUT], E_DBG_IQ_ALSC_DEL_X_LUT);
        scaleTblW = _IQ_SHADOW_SumAlscLut(&cfg->data[IQ_ALSC_DEL_Y_LUT], pShd->isp_alsc_cfg.reg_alsc_gtbl_width_m1);
        scaleTblH = _IQ_SHADOW_SumAlscLut(&cfg->data[IQ_ALSC_DEL_X_LUT], pShd->isp_alsc_cfg.reg_alsc_gtbl_height_m1);
    }
    else
    {
        pShd->isp_alsc_cfg.reg_alsc_portrait_en = 0;
        pShd->isp_alsc_cfg.reg_alsc_gtbl_width_m1 = handle->uALSCTblW - 1;
        pShd->isp_alsc_cfg.reg_alsc_gtbl_height_m1 = handle->uALSCTblH - 1;
        pShd->isp_alsc_cfg.reg_alsc_gtbl_pitch = handle->uALSCTblW;
        scaleTblW = _IQ_SHADOW_SumAlscLut(&cfg->data[IQ_ALSC_DEL_X_LUT], (MS_U8)(handle->uALSCTblW - 1));
        scaleTblH = _IQ_SHADOW_SumAlscLut(&cfg->data[IQ_ALSC_DEL_Y_LUT], (MS_U8)(handle->uALSCTblH - 1));
    }
    pShd->isp_alsc_cfg.reg_asymlsc_scale_x = (scaleTblW << 10) / handle->IqInput->nCropSizeW;
    pShd->isp_alsc_cfg.reg_asymlsc_scale_y = (scaleTblH << 10) / handle->IqInput->nCropSizeH;
    if (handle->IqInput->nAibnrMode != 1 && handle->IqInput->nAibnrMode != 3 && handle->IqInput->nMode != IQ_MODE_AIHDR)
    {
        return 0;
    }
    CamOsMemcpy(&IQ_SHD_REG(handle->IspRegShd->ShdPerFrame.vif_gain_cfg, ALSC_REG_EN), &IQ_SHD_REG(pShd->isp_alsc_cfg, ALSC_REG_EN), 178);
    handle->IspRegShd->dirty[E_SHAD_ALSC_STA_PIPE] = 1;
    if (cfg->data[IQ_ALSC_EN] != 1)
    {
        return 0;
    }
    CamOsMemcpy(handle->MloadShd->Shd.alsc_sta_p0, handle->MloadShd->Shd.alsc_p0, handle->uALSCTblW * handle->uALSCTblH * 8);
    handle->MloadShd->dirty |= 1 << E_ISP_MLOAD_SHAD_ALSC_STA_P0;
    CamOsMemcpy(handle->MloadShd->Shd.alsc_sta_h, handle->MloadShd->Shd.alsc_h, sizeof(handle->MloadShd->Shd.alsc_sta_h));
    handle->MloadShd->dirty |= 1 << E_ISP_MLOAD_SHAD_ALSC_STA_H;
    CamOsMemcpy(handle->MloadShd->Shd.alsc_sta_v, handle->MloadShd->Shd.alsc_v, sizeof(handle->MloadShd->Shd.alsc_sta_v));
    handle->MloadShd->dirty |= 1 << E_ISP_MLOAD_SHAD_ALSC_STA_V;
    return 0;
}

int IQ_SHADOW_RegSetAlscP1(iq_handle_t *handle, IQ_ALSC_P1_CFG *cfg)
{
    return 0;
}

int IQ_SHADOW_RegSetUvm(iq_handle_t *handle, IQ_UVM_CFG *cfg)
{
    return 0;
}

int IQ_SHADOW_RegSetDarkshading(iq_handle_t *handle, IQ_DARK_SHADING_CFG *cfg)
{
    MS_U32 i;
    DrvIspShd_t *pIspRegShd;

    pIspRegShd = handle->IspRegShd;
    for (i = 1316; i < 1326; i++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_DARK_SHADING_EN + g_iqDarkshadingOffset[i - 1316]], i);
    }
    pIspRegShd->Shd.isp_ee_cfg.reg_ee_dark_shading_center_x = handle->IqInput->nCropSizeW >> 1;
    pIspRegShd->Shd.isp_ee_cfg.reg_ee_dark_shading_center_y = handle->IqInput->nCropSizeH >> 1;
    pIspRegShd->Shd.isp_ee_cfg.reg_ee_dark_shading_y_val = 0;
    handle->IspRegShd->dirty[E_SHAD_DARKSHADING] = 1;
    return 0;
}

int IQ_SHADOW_RegSetDefog(iq_handle_t *handle, IQ_DEFOG_CFG *cfg)
{
    IQ_DEFOG_CFG *pSub = &handle->iq_sub.IQ_DEFOG;
    u16 *dcmTbl = &handle->MloadShd->Shd.wdr_tbl0[560];
    MS_U32 item;

    for (item = 0; item < 8; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_DEFOG_EN + g_iqDefogOffset[item]], E_DBG_IQ_DEFOG_EN + item);
    }
    if (cfg->data[IQ_DEFOG_EN] == 1)
    {
        _IQ_SHADOW_MLoadPackCurve(dcmTbl, &pSub->data[IQ_DEFOG_DCM_S], 6);
        dcmTbl[0] = IQCFG_U16(*pSub, IQ_DEFOG_DCM_I);
        _IQ_SHADOW_MLoadPackValue(dcmTbl, 0, &pSub->data[IQ_DEFOG_DCM_V], 7);
        handle->MloadShd->dirty |= 1 << E_ISP_MLOAD_SHAD_WDR_TBL0;
    }
    handle->IspRegShd->dirty[E_SHAD_DEFOG] = 1;
    return 0;
}

int IQ_SHADOW_RegSetYcct(iq_handle_t *handle, IQ_YC_CT_CFG *cfg)
{
    MS_U32 item;

    for (item = 0; item < 16; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_YC_CT_YUV422IN_EN + g_iqYcctOffset[item]], E_DBG_IQ_YC_CT_YUV422IN_EN + item);
    }
    handle->IspRegShd->dirty[E_SHAD_YCCT] = 1;
    return 0;
}

static void _IQ_SHADOW_HdrFillAlignGain(MS_U16 *alignGain, MS_U16 hdrRatio)
{
    MS_U32 nextGain = 0;
    u8 left;
    int i;
    int j;

    if (alignGain[0] == 0)
    {
        for (i = 1; i < 16 && alignGain[i] == 0; i++)
        {
        }
        alignGain[0] = i < 16 ? alignGain[i] : hdrRatio;
    }
    if (alignGain[0] == 0)
    {
        return;
    }
    if (alignGain[15] == 0)
    {
        for (i = 14; i >= 0; i--)
        {
            if (alignGain[i] != 0)
            {
                alignGain[15] = alignGain[i];
                break;
            }
        }
    }
    for (i = 1; i < 15; i++)
    {
        if (alignGain[i] != 0)
        {
            continue;
        }
        left = i;
        do
        {
            left--;
        } while (alignGain[left] == 0);
        for (j = i + 1; j < 16; j++)
        {
            if (alignGain[j] != 0)
            {
                nextGain = alignGain[j];
                break;
            }
        }
        alignGain[i] = (alignGain[left] + 1 + nextGain) >> 1;
    }
}

#define HDR_REG_DYN_RATIO 0x0d

static void _IQ_SHADOW_HdrSmoothDynRatio(hal_reg_isp_hdr *hdr, const MS_U16 *alignGain)
{
    u16 *dynRatio;
    int i;

    hdr->reg_hdr_dyn_ratio0 = (alignGain[0] + hdr->reg_hdr_dyn_ratio0) >> 1;
    hdr->reg_hdr_dyn_ratio15 = (alignGain[15] + hdr->reg_hdr_dyn_ratio15) >> 1;
    for (i = 1; i < 15; i++)
    {
        dynRatio = &IQ_SHD_REG(*hdr, HDR_REG_DYN_RATIO + i);
        *dynRatio = (u16)(*dynRatio + ((alignGain[i - 1] + alignGain[i] * 2 + alignGain[i + 1]) >> 2)) >> 1;
    }
}

int IQ_SHADOW_RegSetHdr(iq_handle_t *handle, IQ_HDR_CFG *cfg)
{
    IQ_HDR_CFG *pSub = &handle->iq_sub.IQ_HDR;
    MI_ISP_IQ_DummyExType_t *dummy = &handle->IQAPI20.DUMMY_EX;
    IqInput_t *pIqInput;
    hal_reg_isp_hdr *hdr;
    hal_reg_isp_hdr1 *hdr1;
    MS_U32 swHdrSensorExpRatio;
    MS_U64 nRemainder = 0;
    u32 longClipUb;
    u32 valScaling;
    u32 binTh1;
    u32 binTh2;
    u32 binWidth;
    MS_U32 item;
    int forceBlend;
    int i;

    if (dummy->bEnable != E_SS_IQ_FALSE && dummy->stManual.stParaAPI.s16DummyEx0[E_FORCE_HDR_BLEND] >= 0)
    {
        forceBlend = IQ_MIN(dummy->stManual.stParaAPI.s16DummyEx0[E_FORCE_HDR_BLEND], 256);
        for (i = 0; i < 7; i++)
        {
            IQCFG_U16(*pSub, IQ_HDR_MOTIONL_ADJ_Y + i * 2) = 256;
            IQCFG_U16(*pSub, IQ_HDR_BLEND_RATIO_Y + i * 2) = 256;
            IQCFG_S16(*pSub, IQ_HDR_MOTIONP_ADJ_Y + i * 2) = forceBlend;
            IQCFG_S16(*pSub, IQ_HDR_MOTIONN_ADJ_Y + i * 2) = forceBlend;
        }
    }
    for (item = 0; item < 94; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_HDR_EN + g_iqHdrOffset[item]], E_DBG_IQ_HDR_EN + item);
    }
    handle->IspRegShd->dirty[E_SHAD_HDR] = 1;
    pIqInput = handle->IqInput;
    hdr = &handle->IspRegShd->Shd.isp_hdr_cfg;
    hdr1 = &handle->IspRegShd->Shd.isp_hdr1_cfg;
    swHdrSensorExpRatio = pIqInput->nCurHDRRatio[pIqInput->bHdrDcgVsMode == 1 ? 1 : 0];
    valScaling = swHdrSensorExpRatio > 0x1000000 ? 1 : IQ_MIN(0x1000000 / swHdrSensorExpRatio, 0xfffff);
    hdr->reg_hdr_l_val_scaling_0 = valScaling;
    hdr->reg_hdr_l_val_scaling_1 = valScaling >> 16;
    binTh1 = valScaling * 10 >> 6;
    binTh2 = IQ_MIN(valScaling * 1000 >> 6, 0x3ffff);
    hdr->reg_hdr_bin_x_th1_0 = binTh1;
    hdr->reg_hdr_bin_x_th1_1 = binTh1 >> 16;
    hdr->reg_hdr_bin_x_th2_0 = binTh2;
    hdr->reg_hdr_bin_x_th2_1 = binTh2 >> 16;
    binWidth = (15 - binTh1 + binTh2) >> 4;
    if (binWidth == 0)
    {
        binWidth = 1;
    }
    hdr->reg_hdr_bin_width_norm = IQ_CLIP(0x10000 / (binWidth & 0xffff), 4, 0xffff);
    _IQ_SHADOW_HdrFillAlignGain(pIqInput->pHDRDyn->nalignGain, hdr->reg_hdr_ratio);
    _IQ_SHADOW_HdrSmoothDynRatio(hdr, pIqInput->pHDRDyn->nalignGain);
    hdr1->reg_hdr_ywt_norm = IQ_MIN(0x10000 / IQ_MAX((int)(hdr1->reg_hdr_ywt_th2 - hdr1->reg_hdr_ywt_th1), 1), 0xffff);
    hdr1->reg_hdr_ywt_nr_norm = IQ_MIN(0x10000 / IQ_MAX((int)(hdr1->reg_hdr_ywt_nr_th2 - hdr1->reg_hdr_ywt_nr_th1), 1), 0xffff);
    hdr->reg_hdr_exp_ratio = IQ_CLIP((swHdrSensorExpRatio & 0x3ffffff) >> 4, 1, 0x8000);
    hdr->reg_hdr_long_obc_en = 0;
    hdr->reg_hdr_short_wbg_en = 0;
    hdr->reg_hdr_short_obc_en = 0;
    hdr->reg_hdr_long_wbg_en = 0;
    hdr->reg_hdr_ob_add_oft_r_0 = 0;
    hdr->reg_hdr_ob_add_oft_r_1 = 0;
    hdr->reg_hdr_ob_add_oft_gr_0 = 0;
    hdr->reg_hdr_ob_add_oft_gr_1 = 0;
    hdr->reg_hdr_ob_add_oft_gb_0 = 0;
    hdr->reg_hdr_ob_add_oft_gb_1 = 0;
    hdr->reg_hdr_ob_add_oft_b_0 = 0;
    hdr->reg_hdr_ob_add_oft_b_1 = 0;
    hdr->reg_hdr_luma_ob_minus_oft_r_0 = 0;
    hdr->reg_hdr_luma_ob_minus_oft_r_1 = 0;
    hdr->reg_hdr_luma_ob_minus_oft_gr_0 = 0;
    hdr->reg_hdr_luma_ob_minus_oft_gr_1 = 0;
    hdr->reg_hdr_luma_ob_minus_oft_gb_0 = 0;
    hdr->reg_hdr_luma_ob_minus_oft_gb_1 = 0;
    hdr->reg_hdr_luma_ob_minus_oft_b_0 = 0;
    hdr->reg_hdr_luma_ob_minus_oft_b_1 = 0;
    hdr->reg_hdr_long_wbg_gain_r = pIqInput->nAwbRx1024;
    hdr->reg_hdr_long_wbg_gain_gr = pIqInput->nAwbGx1024;
    hdr->reg_hdr_long_wbg_gain_gb = pIqInput->nAwbGx1024;
    hdr->reg_hdr_long_wbg_gain_b = pIqInput->nAwbBx1024;
    hdr1->reg_hdr_short_wbg_gain_r = pIqInput->nAwbRx1024;
    hdr1->reg_hdr_short_wbg_gain_gr = pIqInput->nAwbGx1024;
    hdr1->reg_hdr_short_wbg_gain_gb = pIqInput->nAwbGx1024;
    hdr1->reg_hdr_short_wbg_gain_b = pIqInput->nAwbBx1024;
    hdr->reg_hdr_short_yc_up = 0x3ffc00 / swHdrSensorExpRatio;
    longClipUb = CamOsMathDivU64((u64)valScaling * 0xffff + 512, 0x400, (u64 *)&nRemainder);
    hdr->reg_hdr_long_clip_ub_r_0 = longClipUb;
    hdr->reg_hdr_long_clip_ub_gr_0 = longClipUb;
    hdr->reg_hdr_long_clip_ub_gb_0 = longClipUb;
    hdr->reg_hdr_long_clip_ub_b_0 = longClipUb;
    hdr->reg_hdr_long_clip_ub_r_1 = longClipUb >> 16;
    hdr->reg_hdr_long_clip_ub_gr_1 = longClipUb >> 16;
    hdr->reg_hdr_long_clip_ub_gb_1 = longClipUb >> 16;
    hdr->reg_hdr_long_clip_ub_b_1 = longClipUb >> 16;
    hdr1->reg_hdr_short_clip_ub_r = 0xfff;
    hdr1->reg_hdr_short_clip_ub_gr = 0xfff;
    hdr1->reg_hdr_short_clip_ub_gb = 0xfff;
    hdr1->reg_hdr_short_clip_ub_b = 0xfff;
    hdr->reg_hdr_l_trunc_en = pIqInput->bHdrDcgVsMode != 1;
    return 0;
}

int IQ_SHADOW_RegSetGama16to12(iq_handle_t *handle, IQ_GAMA_16TO12_CFG *cfg)
{
    return 0;
}

int IQ_SHADOW_RegSetDpc(iq_handle_t *handle, IQ_DPC_CFG *cfg)
{
    MS_U32 item;

    for (item = 0; item < 31; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_DPC_EN + g_iqDpcOffset[item]], E_DBG_IQ_DPC_EN + item);
    }
    handle->IspRegShd->dirty[E_SHAD_DPC] = 1;
    return 0;
}

int IQ_SHADOW_RegSetGe(iq_handle_t *handle, IQ_GE_CFG *cfg)
{
    return 0;
}

int IQ_SHADOW_RegSetAntict(iq_handle_t *handle, IQ_ANTICT_CFG *cfg)
{
    MS_U32 item;

    for (item = 0; item < 16; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_ANTICT_EN + g_iqAntictOffset[item]], E_DBG_IQ_ANTICT_EN + item);
    }
    handle->IspRegShd->dirty[E_SHAD_ANTICT] = 1;
    return 0;
}

int IQ_SHADOW_RegSetRgbir(iq_handle_t *handle, IQ_RGBIR_CFG *cfg)
{
    return 0;
}

int IQ_SHADOW_RegSetLog(iq_handle_t *handle, IQ_LOG_CFG *cfg)
{
    MS_U32 item;

    for (item = 0; item < 8; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_LOG_EN + g_iqLogOffset[item]], E_DBG_IQ_LOG_EN + item);
    }
    handle->IspRegShd->dirty[E_SHAD_LOG] = 1;
    return 0;
}

int IQ_SHADOW_RegSetGama12to16(iq_handle_t *handle, IQ_GAMA_12TO16_CFG *cfg)
{
    return 0;
}

static void _IQ_SHADOW_CalcWdrLocalSizeEX(HalIspRegShadowPerFrame_t *handle, u16 u16Width, u16 u16Height, u16 u16Bg1Num, u8 u8Bg2Num, u8 u8Bg2Ly3Num, u8 *u8Bg1NumW, u8 *u8Bg1NumH, u8 *u8Bg2Ly2NumW, u8 *u8Bg2Ly2NumH, u8 *u8Bg2Ly3NumW, u8 *u8Bg2Ly3NumH)
{
    static const u16 bg1NumSet[3][4] = {
        {16, 21, 24, 28},
        {12, 16, 20, 24},
        {10, 12, 15, 18},
    };
    hal_reg_isp_wdr1 *wdr1 = &handle->isp_wdr1_cfg;
    hal_reg_isp_wdr2 *wdr2 = &handle->isp_wdr2_cfg;
    bool isPortrait = u16Width < u16Height;
    u32 longSide = isPortrait ? u16Height : u16Width;
    u32 shortSide = isPortrait ? u16Width : u16Height;
    u32 numIdx = u16Bg1Num ? IQ_MIN(u16Bg1Num, 4) - 1 : 0;
    u32 aspect = (shortSide << 4) / longSide & 0xffff;
    u16 longNum;
    u16 shortNum;
    u16 boxSize;
    u32 boxHalf;
    bool isValid;
    u32 ly2Shift;
    u32 ly3Shift;
    u32 ly03Shift;
    u16 ly2NumW;
    u16 ly2NumH;
    int maxShift;
    int numW;
    int numH;
    u32 size;

    longNum = bg1NumSet[aspect < 10 ? 0 : aspect < 13 ? 1 : 2][numIdx];
    boxSize = (longSide - 1 + longNum) / longNum;
    boxHalf = boxSize >> 1;
    isValid = boxSize >= 9 && boxSize >= (u16Width >> 5) && boxSize <= u16Width * 2 / 11 && boxSize >= (u16Height >> 5) && boxSize <= u16Height * 2 / 11 && longSide >= 640;
    if (isValid)
    {
        while ((int)boxHalf < (int)(boxSize * longNum - longSide))
        {
            longNum--;
        }
    }
    shortNum = (shortSide + boxHalf) / boxSize;
    wdr1->reg_wdr_bg1_boxw = boxSize;
    wdr1->reg_wdr_bg1_boxh = boxSize;
    wdr1->reg_wdr_bg1_xnum_m1 = (isPortrait ? shortNum : longNum) - 1;
    wdr1->reg_wdr_bg1_ynum_m1 = (isPortrait ? longNum : shortNum) - 1;
    wdr1->reg_wdr_bg1_reci_mw = 0x10000 / wdr1->reg_wdr_bg1_boxw;
    wdr1->reg_wdr_bg1_reci_mh = 0x10000 / wdr1->reg_wdr_bg1_boxh;
    if (shortSide < 24)
    {
        isValid = false;
    }
    else
    {
        size = ((shortSide & 0x7fff) << 1) / 3;
        for (ly2Shift = 0; ly2Shift < 8 && size >= 2; ly2Shift++)
        {
            size >>= 1;
        }
        maxShift = 9 - u8Bg2Num;
        ly2Shift = maxShift < 4 ? 4 : IQ_MIN((int)ly2Shift, maxShift);
        ly2NumW = (u16Width + ((1 << ly2Shift) >> 1)) >> ly2Shift;
        ly2NumH = (u16Height + ((1 << ly2Shift) >> 1)) >> ly2Shift;
        wdr2->reg_wdr_bg2_ly2_s = ly2Shift;
        wdr2->reg_wdr_bg2_ly2_wm1 = (1 << ly2Shift) - 1;
        wdr2->reg_wdr_bg2_ly2_xm1 = ly2NumW - 1;
        wdr2->reg_wdr_bg2_ly2_ym1 = ly2NumH - 1;
        wdr2->reg_wdr_bg2_ly2_reci = (1 << (ly2Shift + 10)) / ((1 << ly2Shift) + 1);
        size = (IQ_MIN(ly2NumW, ly2NumH) & 0x7fff) * 2;
        ly3Shift = size < 6 ? 0 : size < 12 ? 1 : size < 24 ? 2 : 3;
        maxShift = 4 - u8Bg2Ly3Num;
        ly3Shift = maxShift < 0 ? 0 : IQ_MIN((int)ly3Shift, maxShift);
        ly03Shift = IQ_MAX(ly2Shift + ly3Shift, 4);
        wdr2->reg_wdr_bg2_ly3_s = ly3Shift;
        wdr2->reg_wdr_bg2_ly3_wm1 = (1 << ly3Shift) - 1;
        wdr2->reg_wdr_bg2_ly3_xm1 = ((ly2NumW + ((1 << ly3Shift) >> 1)) >> ly3Shift) - 1;
        wdr2->reg_wdr_bg2_ly3_ym1 = ((ly2NumH + ((1 << ly3Shift) >> 1)) >> ly3Shift) - 1;
        wdr2->reg_wdr_bg2_ly03_s = ly03Shift;
        wdr2->reg_wdr_bg2_ly03_wm1 = (1 << ly03Shift) - 1;
        wdr2->reg_wdr_bg2_ly3_reci = (1 << (ly3Shift + 10)) / ((1 << ly3Shift) + 1);
    }
    numW = wdr1->reg_wdr_bg1_xnum_m1 + 1;
    numH = wdr1->reg_wdr_bg1_ynum_m1 + 1;
    if (numW * numH > 512 || numW > numH * 3 || numH > numW * 3 || numW < 6 || numH < 6)
    {
        isValid = false;
    }
    *u8Bg1NumW = numW;
    *u8Bg1NumH = numH;
    *u8Bg2Ly2NumW = wdr2->reg_wdr_bg2_ly2_xm1 + 1;
    *u8Bg2Ly2NumH = wdr2->reg_wdr_bg2_ly2_ym1 + 1;
    *u8Bg2Ly3NumW = wdr2->reg_wdr_bg2_ly3_xm1 + 1;
    *u8Bg2Ly3NumH = wdr2->reg_wdr_bg2_ly3_ym1 + 1;
    if (!isValid)
    {
        handle->isp_wdr0_cfg.reg_wdr_en = 0;
    }
}

static int _IQ_SHADOW_FloorDiv(int val, int div)
{
    if (val < 0)
    {
        val -= div - 1;
    }
    return val / div;
}

void _IQ_SHADOW_CalcWdrEisLocalSize(iq_handle_t *handle)
{
    hal_reg_isp_wdr1 *wdr1 = &handle->IspRegShd->ShdPerFrame.isp_wdr1_cfg;
    hal_reg_isp_wdr2 *wdr2 = &handle->IspRegShd->ShdPerFrame.isp_wdr2_cfg;
    IqInput_t *pIqInput = handle->IqInput;
    int ofsX = pIqInput->eis_ofsx;
    int ofsY = pIqInput->eis_ofsy;
    int boxW = wdr1->reg_wdr_bg1_boxw;
    int boxH = wdr1->reg_wdr_bg1_boxh;
    int shift;
    int boxHalf;
    u32 lastX;
    u32 lastY;

    wdr1->reg_wdr_eis_bg1_m = _IQ_SHADOW_FloorDiv(ofsX - (boxW >> 1), boxW);
    wdr1->reg_wdr_eis_bg1_n = _IQ_SHADOW_FloorDiv(ofsY - (boxH >> 1), boxH);
    wdr1->reg_wdr_eis_bg1_ofsx = ofsX + ((boxW + 1) >> 1) - (wdr1->reg_wdr_eis_bg1_m + 1) * boxW;
    wdr1->reg_wdr_eis_bg1_ofsy = ofsY + ((boxH + 1) >> 1) - (wdr1->reg_wdr_eis_bg1_n + 1) * boxH;
    lastX = (pIqInput->nCropSizeW - 1 + ofsX - (boxW >> 1)) / boxW + 1;
    lastY = (pIqInput->nCropSizeH - 1 + ofsY - (boxH >> 1)) / boxH + 1;
    wdr1->reg_wdr_eis_bg1_xm1 = IQ_MIN(lastX, wdr1->reg_wdr_bg1_xnum_m1) - wdr1->reg_wdr_eis_bg1_m;
    wdr1->reg_wdr_eis_bg1_ym1 = IQ_MIN(lastY, wdr1->reg_wdr_bg1_ynum_m1) - wdr1->reg_wdr_eis_bg1_n;
    shift = wdr2->reg_wdr_bg2_ly2_s;
    boxHalf = wdr2->reg_wdr_bg2_ly2_wm1 >> 1;
    wdr2->reg_wdr_eis_bg2ly2_m = (ofsX >> shift) - 1;
    wdr2->reg_wdr_eis_bg2ly2_n = (ofsY >> shift) - 1;
    wdr2->reg_wdr_eis_bg2ly2_ofsx = ofsX - 1 - boxHalf - ((ofsX >> shift) << shift);
    wdr2->reg_wdr_eis_bg2ly2_ofsy = ofsY - 1 - boxHalf - ((ofsY >> shift) << shift);
    lastX = ((pIqInput->nCropSizeW - 1 + ofsX) >> shift) + 1;
    lastY = ((pIqInput->nCropSizeH - 1 + ofsY) >> shift) + 1;
    wdr2->reg_wdr_eis_bg2ly2_xm1 = IQ_MIN(lastX, wdr2->reg_wdr_bg2_ly2_xm1) - wdr2->reg_wdr_eis_bg2ly2_m;
    wdr2->reg_wdr_eis_bg2ly2_ym1 = IQ_MIN(lastY, wdr2->reg_wdr_bg2_ly2_ym1) - wdr2->reg_wdr_eis_bg2ly2_n;
    shift = wdr2->reg_wdr_bg2_ly03_s;
    boxHalf = wdr2->reg_wdr_bg2_ly03_wm1 >> 1;
    wdr2->reg_wdr_eis_bg2ly3_m = (ofsX >> shift) - 1;
    wdr2->reg_wdr_eis_bg2ly3_n = (ofsY >> shift) - 1;
    wdr2->reg_wdr_eis_bg2ly3_ofsx = ofsX - 1 - boxHalf - ((ofsX >> shift) << shift);
    wdr2->reg_wdr_eis_bg2ly3_ofsy = ofsY - 1 - boxHalf - ((ofsY >> shift) << shift);
    lastX = ((pIqInput->nCropSizeW - 1 + ofsX) >> shift) + 1;
    lastY = ((pIqInput->nCropSizeH - 1 + ofsY) >> shift) + 1;
    wdr2->reg_wdr_eis_bg2ly3_xm1 = IQ_MIN(lastX, wdr2->reg_wdr_bg2_ly3_xm1) - wdr2->reg_wdr_eis_bg2ly3_m;
    wdr2->reg_wdr_eis_bg2ly3_ym1 = IQ_MIN(lastY, wdr2->reg_wdr_bg2_ly3_ym1) - wdr2->reg_wdr_eis_bg2ly3_n;
}

static void _IQ_SHADOW_SetWdrlocDefault(iq_handle_t *handle, IQ_WDRLOC_CFG *cfg)
{
    u8 satShift[15];
    IqInput_t *pIqInput = handle->IqInput;
    hal_reg_isp_wdr0 *wdr0 = &handle->IspRegShd->ShdPerFrame.isp_wdr0_cfg;
    u16 *satTbl = &handle->MloadShd->Shd.wdr_tbl0[336];
    int pos;

    wdr0->reg_wdr_en = 1;
    wdr0->reg_wdr_nr_en = 0;
    wdr0->reg_wdr_strength = 0;
    wdr0->reg_wdr_blend_gamma = 0;
    wdr0->reg_wdr_blend_f = 0;
    wdr0->reg_wdr_cigdgn = 32;
    wdr0->reg_wdr_cirblimit = 0;
    wdr0->reg_wdr_sat_hgain = 0;
    _IQ_SHADOW_CalcWdrLocalSizeEX(&handle->IspRegShd->ShdPerFrame, pIqInput->nCropSizeW, pIqInput->nCropSizeH, cfg->data[IQ_WDRLOC_BG1_BOXNUM], cfg->data[IQ_WDRLOC_BG2_BOXNUM], cfg->data[IQ_WDRLOC_BG2_LY3_BOXNUM], &handle->uWDRBg1NumW, &handle->uWDRBg1NumH, &handle->uWDRBg2Ly2NumW, &handle->uWDRBg2Ly2NumH, &handle->uWDRBg2Ly3NumW, &handle->uWDRBg2Ly3NumH);
    wdr0->reg_wdr_eis_offset_en = 0;
    _IQ_SHADOW_MLoadSetWdrloc(handle);
    if (handle->frameCnt == 0)
    {
        if (handle->doIP1st[E_WDRLOC] == 0 && cfg->data[IQ_WDRLOC_EN] == 1)
        {
            wdr0->reg_wdr_frame_1st_en = 1;
        }
    }
    else
    {
        handle->doIP1st[E_WDRLOC] = cfg->data[IQ_WDRLOC_EN];
        wdr0->reg_wdr_frame_1st_en = 0;
    }
    memset(satShift, 1, sizeof(satShift));
    _IQ_SHADOW_MLoadPackCurve(satTbl, satShift, 15);
    satTbl[0] = 0;
    for (pos = 1; pos <= 32; pos++)
    {
        satTbl[8 + pos / 3 * 4 + pos % 3] = 128;
    }
    handle->MloadShd->dirty |= 1 << E_ISP_MLOAD_SHAD_WDR_TBL0;
}

static u8 _IQ_SHADOW_CalcExpRatio(u64 expNum, u64 expDen, MS_U32 *ratio)
{
    MS_U64 nRemainder = 0;
    u8 base;

    *ratio = CamOsMathDivU64(expNum * 0x400, expDen ? expDen : 1, (u64 *)&nRemainder);
    base = *ratio < 0x1000 ? 0 : *ratio < 0x2000 ? 1 : *ratio < 0x4000 ? 2 : 3;
    *ratio = IQ_MIN(*ratio >> base, 0xfff);
    return base;
}

int IQ_SHADOW_RegSetWdrloc(iq_handle_t *handle, IQ_WDRLOC_CFG *cfg)
{
    IQ_WDRLOC_CFG *pSub = &handle->iq_sub.IQ_WDRLOC;
    MI_ISP_IQ_DummyExType_t *dummy = &handle->IQAPI20.DUMMY_EX;
    IqInput_t *pIqInput = handle->IqInput;
    DrvIspShd_t *pIspRegShd = handle->IspRegShd;
    hal_reg_isp_wdr0 *wdr0 = &pIspRegShd->ShdPerFrame.isp_wdr0_cfg;
    hal_reg_isp_wdr1 *wdr1 = &pIspRegShd->ShdPerFrame.isp_wdr1_cfg;
    hal_reg_isp_wdr2 *wdr2 = &pIspRegShd->ShdPerFrame.isp_wdr2_cfg;
    u64 exposure;
    u64 preExposure;
    MS_U32 efRatio;
    MS_U32 item;
    bool resetExpRatio;
    int i;

    if (handle->D3DCount != 0)
    {
        for (i = 0; i < 4; i++)
        {
            IQCFG_U16(*pSub, IQ_WDRLOC_SYN_C2 + i * 2) = _IQ_SHADOW_CalcD3DStr(handle, IQCFG_U16(*pSub, IQ_WDRLOC_SYN_C2 + i * 2), 100 - handle->D3DPercentValue, 0x7ff);
        }
    }
    for (item = 0; item < 132; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_WDRLOC_DEFAULT + g_iqWdrlocOffset[item]], E_DBG_IQ_WDRLOC_DEFAULT + item);
    }
    if (cfg->data[IQ_WDRLOC_DEFAULT] == 1)
    {
        _IQ_SHADOW_SetWdrlocDefault(handle, cfg);
        pIspRegShd->dirty[E_SHAD_WDRLOC] = 1;
        return 0;
    }
    if (cfg->data[IQ_WDRLOC_EN] != 1 || cfg->data[IQ_WDRLOC_DEFAULT] != 0)
    {
        pIspRegShd->dirty[E_SHAD_WDRLOC] = 1;
        return 0;
    }
    _IQ_SHADOW_MLoadSetWdrloc(handle);
    if (pIqInput->nMode == IQ_MODE_HDR || pIqInput->nMode == IQ_MODE_HDR_EMBED)
    {
        wdr0->reg_wdr_trunc_en = ((IQ_CLIP(pIqInput->nCurHDRRatio[0], 0x400, 0x80000) + 512) >> 10) > 16 ? 2 : 0;
    }
    else
    {
        wdr0->reg_wdr_trunc_en = 1;
    }
    _IQ_SHADOW_CalcWdrLocalSizeEX(&handle->IspRegShd->ShdPerFrame, pIqInput->nCropSizeW, pIqInput->nCropSizeH, cfg->data[IQ_WDRLOC_BG1_BOXNUM], cfg->data[IQ_WDRLOC_BG2_BOXNUM], cfg->data[IQ_WDRLOC_BG2_LY3_BOXNUM], &handle->uWDRBg1NumW, &handle->uWDRBg1NumH, &handle->uWDRBg2Ly2NumW, &handle->uWDRBg2Ly2NumH, &handle->uWDRBg2Ly3NumW, &handle->uWDRBg2Ly3NumH);
    if (wdr0->reg_wdr_eis_offset_en)
    {
        _IQ_SHADOW_CalcWdrEisLocalSize(handle);
    }
    if (handle->bg1_boxnum != wdr1->reg_wdr_bg1_xnum_m1 || handle->bg2_ly2boxnum != wdr2->reg_wdr_bg2_ly2_wm1 || handle->bg2_ly3boxnum != wdr2->reg_wdr_bg2_ly3_wm1)
    {
        if (handle->bg1_boxnum != 0)
        {
            pIspRegShd->dirty[E_SHAD_NR3D] = 1;
            pIspRegShd->Shd.isp_tnr_cfg.reg_tnr_str_y = 127;
            pIspRegShd->Shd.isp_tnr_cfg.reg_tnr_str_c = 127;
            wdr0->reg_wdr_syn_c1_1 = 0;
            wdr0->reg_wdr_syn_c1_2 = 0;
            wdr0->reg_wdr_syn_c1_3 = 0;
            wdr0->reg_wdr_syn_c1_4 = 0;
            wdr0->reg_wdr_syn_c2_1 = 0;
            wdr0->reg_wdr_syn_c2_2 = 0;
            wdr0->reg_wdr_syn_c2_3 = 0;
            wdr0->reg_wdr_syn_c2_4 = 0;
            handle->pIQ_IQTrigger(handle, IQ_PA_SEL, E_NR3D);
            handle->pIQ_IQTrigger(handle, IQ_PA_SEL, E_WDRLOC);
        }
        handle->bg1_boxnum = wdr1->reg_wdr_bg1_xnum_m1;
        handle->bg2_ly2boxnum = wdr2->reg_wdr_bg2_ly2_wm1;
        handle->bg2_ly3boxnum = wdr2->reg_wdr_bg2_ly3_wm1;
    }
    if (handle->frameCnt == 0 || pIqInput->n1stFrame != E_MS_FALSE)
    {
        if (handle->doIP1st[E_WDRLOC] == 0 && cfg->data[IQ_WDRLOC_EN] == 1)
        {
            wdr0->reg_wdr_frame_1st_en = 1;
        }
        resetExpRatio = true;
    }
    else
    {
        handle->doIP1st[E_WDRLOC] = cfg->data[IQ_WDRLOC_EN];
        wdr0->reg_wdr_frame_1st_en = 0;
        resetExpRatio = (pIqInput->nTotalGain == handle->PreTotalGain && pIqInput->nShutter == handle->PreShutter) || (dummy->stManual.stParaAPI.s16DummyEx1[E_WDR_EFRATIO_DISABLE] >= 0 && dummy->bEnable == E_SS_IQ_TRUE) || handle->frameCnt < 11;
    }
    if (resetExpRatio)
    {
        wdr0->reg_wdr_ef_ratio = 0x400;
        wdr0->reg_wdr_ef_base = 0;
        wdr0->reg_wdr_efr_ratio = 0x400;
        wdr0->reg_wdr_efr_base = 0;
    }
    else
    {
        pIspRegShd->ShdPerFrame.isp_3dnr0_cfg.reg_histw_lut_m2s_01 = 0;
        preExposure = (u64)handle->PreTotalGain * handle->PreShutter;
        exposure = (u64)pIqInput->nTotalGain * pIqInput->nShutter;
        wdr0->reg_wdr_ef_base = _IQ_SHADOW_CalcExpRatio(preExposure, exposure, &efRatio);
        wdr0->reg_wdr_ef_ratio = efRatio;
        wdr0->reg_wdr_efr_base = _IQ_SHADOW_CalcExpRatio(exposure, preExposure, &efRatio);
        wdr0->reg_wdr_efr_ratio = efRatio;
    }
    handle->PreTotalGain = pIqInput->nTotalGain;
    handle->PreShutter = pIqInput->nShutter;
    pIspRegShd->dirty[E_SHAD_WDRLOC] = 1;
    return 0;
}

int IQ_SHADOW_RegSetSpikenr(iq_handle_t *handle, IQ_SPIKENR_CFG *cfg)
{
    MS_U32 item;

    for (item = 0; item < 14; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_SPIKENR_EN + g_iqSpikenrOffset[item]], E_DBG_IQ_SPIKENR_EN + item);
    }
    handle->IspRegShd->dirty[E_SHAD_SPIKENR] = 1;
    return 0;
}

int IQ_SHADOW_RegSetSdc(iq_handle_t *handle, IQ_SDC_CFG *cfg)
{
    return 0;
}

int IQ_SHADOW_RegSetDm(iq_handle_t *handle, IQ_DM_CFG *cfg)
{
    MS_U32 item;

    for (item = 0; item < 32; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_DM_EN + g_iqDmOffset[item]], E_DBG_IQ_DM_EN + item);
    }
    handle->IspRegShd->dirty[E_SHAD_DM] = 1;
    return 0;
}

int IQ_SHADOW_RegSetCcm(iq_handle_t *handle, IQ_CCM_CFG *cfg)
{
    MS_U32 item;

    for (item = 0; item < 7; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_CCM_EN + g_iqCcmOffset[item]], E_DBG_IQ_CCM_EN + item);
    }
    handle->IspRegShd->dirty[E_SHAD_CCM] = 1;
    return 0;
}

int IQ_SHADOW_RegSetHsv(iq_handle_t *handle, IQ_HSV_CFG *cfg)
{
    MS_U32 item;

    for (item = 0; item < 23; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_HSV_EN + g_iqHsvOffset[item]], E_DBG_IQ_HSV_EN + item);
    }
    handle->IspRegShd->dirty[E_SHAD_HSV] = 1;
    return 0;
}

int IQ_SHADOW_RegSetGamac2aisp(iq_handle_t *handle, IQ_GAMA_C2A_ISP_CFG *cfg)
{
    MS_U32 item;
    int i;

    for (item = 0; item < 7; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_GAMA_C2A_ISP_EN + g_iqGamac2aispOffset[item]], E_DBG_IQ_GAMA_C2A_ISP_EN + item);
    }
    handle->IspRegShd->dirty[E_SHAD_GAMA_C2A_ISP] = 1;
    if (cfg->data[IQ_GAMA_C2A_ISP_EN] != 1)
    {
        return 0;
    }
    for (i = 0; i < 256; i++)
    {
        handle->MloadShd->Shd.gm12to10[i * 4] = IQCFG_U16(handle->iq_sub.IQ_GAMA_C2A_ISP, IQ_GAMA_C2A_ISP_LUT_R + i * 2);
        handle->MloadShd->Shd.gm12to10[i * 4 + 1] = IQCFG_U16(handle->iq_sub.IQ_GAMA_C2A_ISP, IQ_GAMA_C2A_ISP_LUT_G + i * 2);
        handle->MloadShd->Shd.gm12to10[i * 4 + 2] = IQCFG_U16(handle->iq_sub.IQ_GAMA_C2A_ISP, IQ_GAMA_C2A_ISP_LUT_B + i * 2);
        handle->MloadShd->Shd.gm12to10[i * 4 + 3] = 0;
    }
    handle->MloadShd->dirty |= 1 << E_ISP_MLOAD_SHAD_GM12TO10;
    return 0;
}

int IQ_SHADOW_RegSetR2y(iq_handle_t *handle, IQ_R2Y_CFG *cfg)
{
    MS_U32 item;

    for (item = 0; item < 3; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_R2Y_EN + g_iqR2yOffset[item]], E_DBG_IQ_R2Y_EN + item);
    }
    handle->IspRegShd->dirty[E_SHAD_R2Y] = 1;
    return 0;
}

int IQ_SHADOW_RegSetNlm(iq_handle_t *handle, IQ_NLM_CFG *cfg)
{
    return 0;
}

int IQ_SHADOW_RegSetXnr(iq_handle_t *handle, IQ_XNR_CFG *cfg)
{
    MS_U32 item;

    for (item = 0; item < 21; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_XNR_EN + g_iqXnrOffset[item]], E_DBG_IQ_XNR_EN + item);
    }
    handle->IspRegShd->dirty[E_SHAD_XNR] = 1;
    return 0;
}

#define YEE_FLT_SIZE 27
typedef struct
{
    MS_U16 tag;
    MS_U8 pos;
    MS_U8 size;
} YeeFltPart_t;

#define YEE_FLT_SAVE_GAIN(flt, cfg, band) \
    do \
    { \
        (flt)[19] = (cfg).reg_yee_flt_##band##_vh_sft; \
        (flt)[20] = (cfg).reg_yee_flt_##band##_vh_gain; \
        (flt)[21] = (cfg).reg_yee_flt_##band##_nz_sft; \
        (flt)[22] = (cfg).reg_yee_flt_##band##_nz_gain; \
        (flt)[23] = (cfg).reg_yee_flt_##band##_ei_sft; \
        (flt)[24] = (cfg).reg_yee_flt_##band##_ei_gain; \
        (flt)[25] = (cfg).reg_yee_flt_##band##_all_sft; \
        (flt)[26] = (cfg).reg_yee_flt_##band##_all_gain; \
    } while (0)
#define YEE_FLT_LOAD_GAIN(cfg, band, flt) \
    do \
    { \
        (cfg).reg_yee_flt_##band##_vh_sft = (flt)[19]; \
        (cfg).reg_yee_flt_##band##_vh_gain = (flt)[20]; \
        (cfg).reg_yee_flt_##band##_nz_sft = (flt)[21]; \
        (cfg).reg_yee_flt_##band##_nz_gain = (flt)[22]; \
        (cfg).reg_yee_flt_##band##_ei_sft = (flt)[23]; \
        (cfg).reg_yee_flt_##band##_ei_gain = (flt)[24]; \
        (cfg).reg_yee_flt_##band##_all_sft = (flt)[25]; \
        (cfg).reg_yee_flt_##band##_all_gain = (flt)[26]; \
    } while (0)

int IQ_SHADOW_RegSetYee(iq_handle_t *handle, IQ_YEE_CFG *cfg)
{
    static const YeeFltPart_t fltPart[3][4] = {
        {{E_DBG_IQ_INIT_YEE_FLT_H_VH_CEN, 0, 8}, {E_DBG_IQ_INIT_YEE_FLT_H_VH, 2, 44}, {E_DBG_IQ_INIT_YEE_FLT_H_EI, 13, 24}},
        {{E_DBG_IQ_INIT_YEE_FLT_M_VH_CEN, 0, 8}, {E_DBG_IQ_INIT_YEE_FLT_M_VH, 2, 44}, {E_DBG_IQ_INIT_YEE_FLT_M_EI, 13, 24}},
        {{E_DBG_IQ_INIT_YEE_FLT_ML_VH_CEN, 0, 8}, {E_DBG_IQ_INIT_YEE_FLT_ML_VH, 2, 32}, {E_DBG_IQ_INIT_YEE_FLT_ML_ALL, 10, 12}, {E_DBG_IQ_INIT_YEE_FLT_ML_EI, 13, 24}},
    };
    static const MS_U8 remapIdx[3] = {E_YEE_FREQ_H_REMAP, E_YEE_FREQ_M_REMAP, E_YEE_FREQ_ML_REMAP};
    IQ_YEE_CFG *pSub = &handle->iq_sub.IQ_YEE;
    MI_ISP_IQ_DummyExAttr_t *pManual = &handle->IQAPI20.DUMMY_EX.stManual.stParaAPI;
    HalIspRegShadow_t *pShd;
    MS_U32 *flt;
    MS_U32 item;
    MS_U16 remap[3];
    MS_S16 debugMode = pManual->s16DummyEx1[E_YEE_DEBUGMAP_SEL];
    int band;
    int i;

    if (pSub->data[IQ_YEE_EE_DBG_EN] == 1 && debugMode > 0)
    {
        pSub->data[IQ_YEE_DEBUG_MODE] = IQ_MIN(debugMode, 3);
        for (i = 0; i < 7; i++)
        {
            pSub->data[IQ_YEE_EE_STDV_GAIN + i] = 128;
        }
        for (i = 0; i < 24; i++)
        {
            pSub->data[IQ_YEE_EE_ADJBYHUE + i] = 64;
        }
    }
    for (item = 0; item < 67; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_YEE_EN + g_iqYeeOffset[item]], E_DBG_IQ_YEE_EN + item);
    }
    pShd = &handle->IspRegShd->Shd;
    if (handle->YEE_Copied == 0)
    {
        for (band = 0; band < 3; band++)
        {
            flt = &handle->YEE_FLT[band * YEE_FLT_SIZE];
            for (i = 0; i < 4 && fltPart[band][i].size != 0; i++)
            {
                CamOsMemcpy(&flt[fltPart[band][i].pos], &IQ_SHD_REG(pShd->isp_yee00_cfg, g_regmap[fltPart[band][i].tag].offset), fltPart[band][i].size);
            }
        }
        YEE_FLT_SAVE_GAIN(&handle->YEE_FLT[0], pShd->isp_yee00_cfg, h);
        YEE_FLT_SAVE_GAIN(&handle->YEE_FLT[YEE_FLT_SIZE], pShd->isp_yee00_cfg, m);
        YEE_FLT_SAVE_GAIN(&handle->YEE_FLT[YEE_FLT_SIZE * 2], pShd->isp_yee00_cfg, ml);
        handle->YEE_Copied = 1;
    }
    for (band = 0; band < 3; band++)
    {
        remap[band] = band;
        if (handle->IQAPI20.DUMMY_EX.bEnable == E_SS_IQ_TRUE && (MS_U16)pManual->s16DummyEx0[remapIdx[band]] < 3)
        {
            remap[band] = pManual->s16DummyEx0[remapIdx[band]];
        }
        flt = &handle->YEE_FLT[remap[band] * YEE_FLT_SIZE];
        for (i = 0; i < 4 && fltPart[band][i].size != 0; i++)
        {
            CamOsMemcpy(&IQ_SHD_REG(pShd->isp_yee00_cfg, g_regmap[fltPart[band][i].tag].offset), &flt[fltPart[band][i].pos], fltPart[band][i].size);
        }
    }
    YEE_FLT_LOAD_GAIN(pShd->isp_yee00_cfg, h, &handle->YEE_FLT[remap[0] * YEE_FLT_SIZE]);
    YEE_FLT_LOAD_GAIN(pShd->isp_yee00_cfg, m, &handle->YEE_FLT[remap[1] * YEE_FLT_SIZE]);
    YEE_FLT_LOAD_GAIN(pShd->isp_yee00_cfg, ml, &handle->YEE_FLT[remap[2] * YEE_FLT_SIZE]);
    handle->IspRegShd->dirty[E_SHAD_YEE] = 1;
    pShd->isp_ee_cfg.reg_ee_sat_slope = 0x1000 / IQ_MAX((int)(pShd->isp_ee_cfg.reg_ee_sat_th2 - pShd->isp_ee_cfg.reg_ee_sat_th1), 1);
    return 0;
}

int IQ_SHADOW_RegSetYee1(iq_handle_t *handle, IQ_YEE1_CFG *cfg)
{
    s16 debugMap;
    DrvIspShd_t *pIspRegShd;
    MS_U32 item;
    int i;
    IQ_YEE1_CFG *pSub;

    pSub = &handle->iq_sub.IQ_YEE1;
    debugMap = handle->IQAPI20.DUMMY_EX.stManual.stParaAPI.s16DummyEx1[E_YEE1_DEBUGMAP_SEL];
    if (pSub->data[IQ_YEE1_EE_DBG_EN] == 1 && debugMap > 0)
    {
        pSub->data[IQ_YEE1_DEBUG_MODE] = IQ_MIN(debugMap, 2);
        for (i = 0; i < 7; i++)
        {
            pSub->data[IQ_YEE1_EE_STDV_GAIN + i] = 128;
        }
        for (i = 0; i < 24; i++)
        {
            pSub->data[IQ_YEE1_EE_ADJBYHUE + i] = 64;
        }
    }
    for (item = 0; item < 50; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_YEE1_EN + g_iqYee1Offset[item]], E_DBG_IQ_YEE1_EN + item);
    }
    handle->IspRegShd->dirty[E_SHAD_YEE1] = 1;
    pIspRegShd = handle->IspRegShd;
    pIspRegShd->Shd.isp_ee_cfg.reg_ee_sat_slope_1 = 0x1000 / IQ_MAX((int)(pIspRegShd->Shd.isp_ee_cfg.reg_ee_sat_th2_1 - pIspRegShd->Shd.isp_ee_cfg.reg_ee_sat_th1_1), 1);
    return 0;
}

int IQ_SHADOW_RegSetSiir(iq_handle_t *handle, IQ_SIIR_CFG *cfg)
{
    MS_U32 item;

    for (item = 0; item < 18; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_SIIR_EN + g_iqSiirOffset[item]], E_DBG_IQ_SIIR_EN + item);
    }
    handle->IspRegShd->dirty[E_SHAD_SIIR] = 1;
    return 0;
}

int IQ_SHADOW_RegSetAclut(iq_handle_t *handle, IQ_ACLUT_CFG *cfg)
{
    return 0;
}

int IQ_SHADOW_RegSetPfc(iq_handle_t *handle, IQ_PFC_CFG *cfg)
{
    IQ_PFC_CFG *pSub = &handle->iq_sub.IQ_PFC;
    ISP_MLoadMemLayout_t *mload = &handle->MloadShd->Shd;
    MS_U64 tmp_line;
    MS_U32 item;
    int i;

    for (item = 0; item < 28; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_PFC_EN + g_iqPfcOffset[item]], E_DBG_IQ_PFC_EN + item);
    }
    if (cfg->data[IQ_PFC_EN] == 1)
    {
        _IQ_SHADOW_MLoadPackCurve(&mload->wdr_tbl0[392], &pSub->data[IQ_PFC_VARL_S], 12);
        mload->wdr_tbl0[392] = IQCFG_U16(*pSub, IQ_PFC_VARL_I);
        _IQ_SHADOW_MLoadPackValue(&mload->wdr_tbl0[392], 0, &pSub->data[IQ_PFC_VARL_V], 13);
        _IQ_SHADOW_MLoadPackValue(&mload->wdr_tbl0[392], 13, &pSub->data[IQ_PFC_VARL_V2], 13);
        _IQ_SHADOW_MLoadPackCurve(&mload->wdr_tbl0[448], &pSub->data[IQ_PFC_DR_S], 8);
        mload->wdr_tbl0[448] = IQCFG_U16(*pSub, IQ_PFC_DR_I);
        _IQ_SHADOW_MLoadPackValue(&mload->wdr_tbl0[448], 0, &pSub->data[IQ_PFC_DR_V], 9);
        _IQ_SHADOW_MLoadPackValue(&mload->wdr_tbl0[448], 9, &pSub->data[IQ_PFC_DR_V2], 9);
        for (i = 0; i < 16; i++)
        {
            tmp_line = (pSub->data[IQ_PFC_HUE_STR + i * 2 + 1] << 20) | pSub->data[IQ_PFC_HUE_STR + i * 2];
            CamOsMemcpy(&mload->wdr_tbl2[136 + i * 4], &tmp_line, 8);
        }
        for (i = 0; i < 16; i++)
        {
            tmp_line = (pSub->data[IQ_PFC_HUE_STR2 + i * 2 + 1] << 20) | pSub->data[IQ_PFC_HUE_STR2 + i * 2];
            CamOsMemcpy(&mload->wdr_tbl2[204 + i * 4], &tmp_line, 8);
        }
        handle->MloadShd->dirty |= (1 << E_ISP_MLOAD_SHAD_WDR_TBL0) | (1 << E_ISP_MLOAD_SHAD_WDR_TBL2);
    }
    handle->IspRegShd->dirty[E_SHAD_PFC] = 1;
    return 0;
}

int IQ_SHADOW_RegSetGnr(iq_handle_t *handle, IQ_GNR_CFG *cfg)
{
    hal_reg_isp_mlnr0 *mlnr0;
    u32 centerX;
    u32 centerY;
    MS_U32 item;
    int satRange;

    for (item = 0; item < 81; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_GNR_EN + g_iqGnrOffset[item]], E_DBG_IQ_GNR_EN + item);
    }
    handle->IspRegShd->dirty[E_SHAD_GNR] = 1;
    mlnr0 = &handle->IspRegShd->ShdPerFrame.isp_mlnr0_cfg;
    centerX = handle->IqInput->nCropSizeW >> 1;
    centerY = handle->IqInput->nCropSizeH >> 1;
    mlnr0->reg_mlnr_cen_x = centerX;
    mlnr0->reg_mlnr_cen_y = centerY;
    mlnr0->reg_mlnr_dist_sft = IQ_UTILITY_CeilLog2(centerX * centerX + centerY * centerY) - 10;
    satRange = mlnr0->reg_mlnr_str_by_sat_th2 - mlnr0->reg_mlnr_str_by_sat_th1;
    mlnr0->reg_mlnr_str_by_sat_slope = 0x1000 / IQ_MAX(satRange, 1);
    return 0;
}

int IQ_SHADOW_RegSetWdrgbl(iq_handle_t *handle, IQ_WDRGBL_CFG *cfg)
{
    return 0;
}

int IQ_SHADOW_RegSetLce(iq_handle_t *handle, IQ_LCE_CFG *cfg)
{
    return 0;
}

int IQ_SHADOW_RegSetDlc(iq_handle_t *handle, IQ_DLC_CFG *cfg)
{
    return 0;
}

int IQ_SHADOW_RegSetUvc(iq_handle_t *handle, IQ_UVC_CFG *cfg)
{
    return 0;
}

int IQ_SHADOW_RegSetIxc(iq_handle_t *handle, IQ_IXC_CFG *cfg)
{
    return 0;
}

int IQ_SHADOW_RegSetFcc(iq_handle_t *handle, IQ_FCC_CFG *cfg)
{
    return 0;
}

int IQ_SHADOW_RegSetAck(iq_handle_t *handle, IQ_ACK_CFG *cfg)
{
    return 0;
}

int IQ_SHADOW_RegSetAdjuv(iq_handle_t *handle, IQ_ADJUV_CFG *cfg)
{
    MS_U32 item;

    for (item = 0; item < 10; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_ADJUV_UV_BY_Y_EN + g_iqAdjuvOffset[item]], E_DBG_IQ_ADJUV_UV_BY_Y_EN + item);
    }
    handle->IspRegShd->dirty[E_SHAD_ADJUV] = 1;
    return 0;
}

int IQ_SHADOW_RegSetMxnr(iq_handle_t *handle, IQ_MXNR_CFG *cfg)
{
    return 0;
}

int IQ_SHADOW_RegSetYuvgama(iq_handle_t *handle, IQ_YUVGAMA_CFG *cfg)
{
    MS_U32 item;
    int i;
    IQ_YUVGAMA_CFG *pSub;

    pSub = &handle->iq_sub.IQ_YUVGAMA;
    for (item = 0; item < 9; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_YUVGAMA_EN + g_iqYuvgamaOffset[item]], E_DBG_IQ_YUVGAMA_EN + item);
    }
    handle->IspRegShd->dirty[E_SHAD_YUVGAMA] = 1;
    if (cfg->data[IQ_YUVGAMA_EN] != 1)
    {
        return 0;
    }
    for (i = 0; i < 256; i++)
    {
        handle->MloadShd->Shd.yuv_gm[i * 4 + 2] = IQCFG_U16(*pSub, IQ_YUVGAMA_LUT_Y + i * 2);
        handle->MloadShd->Shd.yuv_gm[i * 4 + 3] = 0;
    }
    for (i = 0; i < 128; i++)
    {
        handle->MloadShd->Shd.yuv_gm[i * 4] = IQCFG_U16(*pSub, IQ_YUVGAMA_LUT_U + i * 2);
        handle->MloadShd->Shd.yuv_gm[i * 4 + 1] = IQCFG_U16(*pSub, IQ_YUVGAMA_LUT_V + i * 2);
        handle->MloadShd->Shd.yuv_gm[i * 4 + 512] = IQCFG_U16(*pSub, IQ_YUVGAMA_LUT_U + i * 2);
        handle->MloadShd->Shd.yuv_gm[i * 4 + 513] = IQCFG_U16(*pSub, IQ_YUVGAMA_LUT_V + i * 2);
    }
    handle->MloadShd->dirty |= 1 << E_ISP_MLOAD_SHAD_YUV_GM;
    return 0;
}

int IQ_SHADOW_RegSetYcuvm10(iq_handle_t *handle, IQ_YCUVM10_CFG *cfg)
{
    MS_U32 item;

    for (item = 0; item < 5; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_YC10_EN + g_iqYcuvm10Offset[item]], E_DBG_IQ_YC10_EN + item);
    }
    handle->IspRegShd->dirty[E_SHAD_YCUVM10] = 1;
    return 0;
}

int IQ_SHADOW_RegSetRoi(iq_handle_t *handle)
{
    return 0;
}

int IQ_SHADOW_RegSetColortrans(iq_handle_t *handle, IQ_COLORTRANS_CFG *cfg)
{
    MS_U32 item;

    for (item = 0; item < 11; item++)
    {
        IQ_SHADOW_WriteRegs(handle->IqDbgBuf, &handle->IspRegShd->Shd, &handle->IspRegShd->ShdPerFrame, &cfg->data[IQ_COLORTRANS_MIX_EN + g_iqColortransOffset[item]], E_DBG_IQ_COLORTRANS_MIX_EN + item);
    }
    handle->pIQ_IQTrigger(handle, IQ_PA_SEL, E_YCUVM10);
    handle->IspRegShd->dirty[E_SHAD_COLORTRANS] = 1;
    return 0;
}
