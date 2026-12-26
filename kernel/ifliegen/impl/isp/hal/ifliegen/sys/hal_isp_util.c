#include "isp_macros.h"

int HAL_ISP_CeilLog2(int val)
{
    int ret;

    ret = 0;
    for (; val != 0; val >>= 1)
    {
        ret++;
    }
    return ret;
}

int HAL_ISP_CeilIsp(u32 val, int divider)
{
    if (divider == 0)
    {
        divider = 1;
    }
    return (val - 1 + divider) / (u32)divider;
}

void HAL_ISP_Putbits(int val, int size, u8 *buf, int *bit_count)
{
    int bitcntmod8;
    int bufidx;

    if (size > 32)
    {
        CamOsPrintf("error: HAL_ISP_Putbits supports max of 32 bits\n");
    }
    while (--size >= 0)
    {
        bitcntmod8 = *bit_count % 8;
        bufidx = *bit_count >> 3;
        if (bitcntmod8 == 0)
        {
            buf[bufidx] = 0;
        }
        if ((val >> size) & 1)
        {
            buf[bufidx] |= 1 << (7 - bitcntmod8);
        }
        (*bit_count)++;
    }
}

int HAL_ISP_Getbits(int size, u8 *buf, int *bit_count, int sign_extend)
{
    int i;
    int bit;
    int sign;
    int outval;

    if (size == 0)
    {
        return 0;
    }
    sign = 0;
    outval = 0;
    for (i = 0; i < size; i++)
    {
        bit = (buf[*bit_count >> 3] >> (7 - *bit_count % 8)) & 1;
        (*bit_count)++;
        if (i == 0)
        {
            sign = bit;
        }
        outval = (outval << 1) | bit;
    }
    if (sign_extend != 0 && sign != 0)
    {
        outval |= -1 << size;
    }
    return outval;
}

const int g_quantDivisor[17] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048, 0x1000, 0x2000, 0x4000, 0x8000, 0x10000};
const int g_quantOffset[17] = {0, 0, 1, 3, 7, 15, 31, 63, 127, 255, 511, 1023, 2047, 4095, 0x1fff, 0x3fff, 0x7fff};
int g_qlevelLuma8bpc[16] = {0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 5, 6, 7};
int g_qlevelChroma8bpc[16] = {0, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 8, 8, 8};
int g_qlevelLuma10bpc[20] = {0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 7, 8, 9};
int g_qlevelChroma10bpc[20] = {0, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 10, 10, 10};
int g_qlevelLuma12bpc[24] = {0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 9, 10, 11};
int g_qlevelChroma12bpc[24] = {0, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 12, 12, 12};
int g_qlevelLuma14bpc[28] = {0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 11, 12, 13};
int g_qlevelChroma14bpc[28] = {0, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 14, 14, 14};
int g_qlevelLuma16bpc[32] = {0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13, 13, 14, 15};
int g_qlevelChroma16bpc[32] = {0, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13, 14, 14, 15, 16, 16, 16};

int HAL_ISP_Qp2Qlevel(HAL_ISP_DscCfg_t *dsc_cfg, int qp, int cpnt)
{
    int qlevel;

    if (cpnt % 3 == 0 || (dsc_cfg->native_420 != 0 && cpnt == 1))
    {
        switch (dsc_cfg->bits_per_component)
        {
            case 8:
                qlevel = g_qlevelLuma8bpc[qp];
                break;
            default:
                qlevel = 0;
                break;
            case 10:
                qlevel = g_qlevelLuma10bpc[qp];
                break;
            case 12:
                qlevel = g_qlevelLuma12bpc[qp];
                break;
            case 14:
                qlevel = g_qlevelLuma14bpc[qp];
                break;
            case 16:
                qlevel = g_qlevelLuma16bpc[qp];
        }
        return qlevel;
    }
    switch (dsc_cfg->bits_per_component)
    {
        case 8:
            qlevel = g_qlevelChroma8bpc[qp];
            break;
        default:
            qlevel = 0;
            break;
        case 10:
            qlevel = g_qlevelChroma10bpc[qp];
            break;
        case 12:
            qlevel = g_qlevelChroma12bpc[qp];
            break;
        case 14:
            qlevel = g_qlevelChroma14bpc[qp];
            break;
        case 16:
            qlevel = g_qlevelChroma16bpc[qp];
    }
    if (dsc_cfg->dsc_version_minor == 2 && dsc_cfg->convert_rgb == 0)
    {
        qlevel = (qlevel - 1) & ~((qlevel - 1) >> 31);
    }
    return qlevel;
}

int HAL_ISP_ComputeOffset(HAL_ISP_DscCmdArgs_t *ptDscCmdArgs, HAL_ISP_DscCfg_t *dscCfg, int pixelsPerGroup, int groupsPerLine, int grpCnt)
{
    int offset;
    int grpcntId;

    grpcntId = HAL_ISP_CeilIsp(ptDscCmdArgs->initialDelay, pixelsPerGroup);
    if (grpCnt <= grpcntId)
    {
        offset = grpCnt * pixelsPerGroup * ptDscCmdArgs->bitsPerPixel;
    }
    else
    {
        offset = grpcntId * pixelsPerGroup * ptDscCmdArgs->bitsPerPixel - ((grpCnt - grpcntId) * dscCfg->slice_bpg_offset >> 11);
    }
    if (grpCnt <= groupsPerLine)
    {
        offset += grpCnt * ptDscCmdArgs->firstLineBpgOfs;
    }
    else
    {
        offset += groupsPerLine * ptDscCmdArgs->firstLineBpgOfs - ((grpCnt - groupsPerLine) * dscCfg->nfl_bpg_offset >> 11);
    }
    if (ptDscCmdArgs->native420 != 0)
    {
        if (grpCnt <= groupsPerLine)
        {
            offset -= grpCnt * dscCfg->nsl_bpg_offset >> 11;
        }
        else if (grpCnt <= groupsPerLine * 2)
        {
            offset += (grpCnt - groupsPerLine) * ptDscCmdArgs->secondLineBpgOfs - (groupsPerLine * dscCfg->nsl_bpg_offset >> 11);
        }
        else
        {
            offset += (grpCnt - groupsPerLine) * ptDscCmdArgs->secondLineBpgOfs - ((grpCnt - groupsPerLine) * dscCfg->nsl_bpg_offset >> 11);
        }
    }
    return offset;
}

int HAL_ISP_ComputeRcParameters(HAL_ISP_DscCmdArgs_t *ptDscCmdArgs, HAL_ISP_DscCfg_t *dscCfg, int pixelsPerGroup, int numSsps)
{
    int ret = 0;
    int sliceWidth;
    int sliceBits;
    int groupsPerLine;
    int uncompressedBpgRate;
    int maxBpgOfs;
    int bpgOfs;
    int numExtraMuxBits;
    int finalValue;
    int finalScale;
    int maxOffset;
    int offset;
    int rbsMin;
    int hrdDelay;

    sliceWidth = dscCfg->slice_width >> (ptDscCmdArgs->native420 != 0 || ptDscCmdArgs->native422 != 0);
    if (ptDscCmdArgs->native422 != 0)
    {
        uncompressedBpgRate = ptDscCmdArgs->bitsPerComponent * 3 * 4;
    }
    else
    {
        uncompressedBpgRate = (ptDscCmdArgs->bitsPerComponent * 3 + (ptDscCmdArgs->useYuvInput != 0 ? 0 : 2)) * 3;
    }
    if (ptDscCmdArgs->firstLineBpgOfs < 0)
    {
        if (dscCfg->slice_height >= 8)
        {
            bpgOfs = 12 + 9 * IQ_MIN(34, dscCfg->slice_height - 8) / 100;
        }
        else
        {
            bpgOfs = 2 * (dscCfg->slice_height - 1);
        }
        maxBpgOfs = uncompressedBpgRate - 3 * ptDscCmdArgs->bitsPerPixel;
        ptDscCmdArgs->firstLineBpgOfs = bpgOfs > maxBpgOfs ? maxBpgOfs : IQ_MAX(bpgOfs, 0);
    }
    if (ptDscCmdArgs->secondLineBpgOfs < 0)
    {
        bpgOfs = ptDscCmdArgs->native420 != 0 ? 12 : 0;
        maxBpgOfs = uncompressedBpgRate - 3 * ptDscCmdArgs->bitsPerPixel;
        ptDscCmdArgs->secondLineBpgOfs = IQ_MIN(bpgOfs, maxBpgOfs);
    }
    dscCfg->first_line_bpg_ofs = ptDscCmdArgs->firstLineBpgOfs;
    dscCfg->second_line_bpg_ofs = ptDscCmdArgs->secondLineBpgOfs;
    groupsPerLine = (sliceWidth + pixelsPerGroup - 1) / pixelsPerGroup;
    dscCfg->chunk_size = ((u32)(sliceWidth * ptDscCmdArgs->bitsPerPixel) + 7) >> 3;
    if (dscCfg->convert_rgb != 0)
    {
        numExtraMuxBits = numSsps * (ptDscCmdArgs->muxWordSize + 4 * ptDscCmdArgs->bitsPerComponent + 4 - 2);
    }
    else if (dscCfg->native_422 == 0)
    {
        numExtraMuxBits = numSsps * ptDscCmdArgs->muxWordSize + (4 * ptDscCmdArgs->bitsPerComponent + 4) + 2 * (4 * ptDscCmdArgs->bitsPerComponent) - 2;
    }
    else
    {
        numExtraMuxBits = numSsps * ptDscCmdArgs->muxWordSize + (4 * ptDscCmdArgs->bitsPerComponent + 4) + 3 * (4 * ptDscCmdArgs->bitsPerComponent) - 2;
    }
    sliceBits = 8 * dscCfg->chunk_size * dscCfg->slice_height;
    while (numExtraMuxBits > 0 && (sliceBits - numExtraMuxBits) % ptDscCmdArgs->muxWordSize != 0)
    {
        numExtraMuxBits--;
    }
    if (groupsPerLine < dscCfg->initial_scale_value - 8)
    {
        dscCfg->initial_scale_value = groupsPerLine + 8;
    }
    if (dscCfg->initial_scale_value > 8)
    {
        dscCfg->scale_decrement_interval = groupsPerLine / (dscCfg->initial_scale_value - 8);
    }
    else
    {
        dscCfg->scale_decrement_interval = 4095;
    }
    finalValue = dscCfg->rc_model_size - ((dscCfg->initial_xmit_delay * dscCfg->bits_per_pixel + 8) >> 4) + numExtraMuxBits;
    dscCfg->final_offset = finalValue;
    if (finalValue >= dscCfg->rc_model_size)
    {
        CamOsPrintf("The final_offset must be less than the rc_model_size.  Try increasing initial_xmit_delay.\n");
    }
    finalScale = 8 * dscCfg->rc_model_size / (dscCfg->rc_model_size - finalValue);
    if (dscCfg->slice_height > 1)
    {
        dscCfg->nfl_bpg_offset = HAL_ISP_CeilIsp(dscCfg->first_line_bpg_ofs << 11, dscCfg->slice_height - 1);
    }
    else
    {
        dscCfg->nfl_bpg_offset = 0;
    }
    if (dscCfg->slice_height > 2)
    {
        dscCfg->nsl_bpg_offset = HAL_ISP_CeilIsp(dscCfg->second_line_bpg_ofs << 11, dscCfg->slice_height - 1);
    }
    else
    {
        dscCfg->nsl_bpg_offset = 0;
    }
    if (dscCfg->nfl_bpg_offset > 65535 || dscCfg->nsl_bpg_offset > 65535)
    {
        ret = 1;
    }
    dscCfg->slice_bpg_offset = HAL_ISP_CeilIsp((dscCfg->rc_model_size - dscCfg->initial_offset + numExtraMuxBits) << 11, groupsPerLine * dscCfg->slice_height);
    if (dscCfg->slice_height == 1)
    {
        if (dscCfg->first_line_bpg_ofs > 0)
        {
            CamOsPrintf("For slice_height == 1, the FIRST_LINE_BPG_OFFSET must be 0\n");
        }
    }
    else if (pixelsPerGroup * ptDscCmdArgs->bitsPerPixel - ((u32)(dscCfg->slice_bpg_offset + dscCfg->nfl_bpg_offset) >> 11) < (u32)(1 + 5 * pixelsPerGroup))
    {
        CamOsPrintf("The bits/pixel allocation for non-first lines is too low (<5.33bpp).\nConsider decreasing FIRST_LINE_BPG_OFFSET.");
    }
    if (finalScale > 9)
    {
        dscCfg->scale_increment_interval = (u32)(dscCfg->final_offset << 11) / (u32)((finalScale - 9) * (dscCfg->nfl_bpg_offset + dscCfg->slice_bpg_offset + dscCfg->nsl_bpg_offset));
        if (dscCfg->scale_increment_interval > 65535)
        {
            ret = 1;
        }
    }
    else
    {
        dscCfg->scale_increment_interval = 0;
    }
    rbsMin = dscCfg->rc_model_size - ptDscCmdArgs->initialFullnessOfs;
    if (dscCfg->dsc_version_minor == 2 && (dscCfg->native_420 != 0 || dscCfg->native_422 != 0))
    {
        maxOffset = HAL_ISP_ComputeOffset(ptDscCmdArgs, dscCfg, pixelsPerGroup, groupsPerLine, HAL_ISP_CeilIsp(ptDscCmdArgs->initialDelay, pixelsPerGroup));
        offset = HAL_ISP_ComputeOffset(ptDscCmdArgs, dscCfg, pixelsPerGroup, groupsPerLine, groupsPerLine);
        maxOffset = IQ_MAX(maxOffset, offset);
        offset = HAL_ISP_ComputeOffset(ptDscCmdArgs, dscCfg, pixelsPerGroup, groupsPerLine, groupsPerLine * 2);
        maxOffset = IQ_MAX(maxOffset, offset);
        rbsMin += maxOffset;
    }
    else
    {
        rbsMin += ptDscCmdArgs->initialDelay * ptDscCmdArgs->bitsPerPixel + groupsPerLine * ptDscCmdArgs->firstLineBpgOfs;
    }
    hrdDelay = HAL_ISP_CeilIsp(rbsMin, ptDscCmdArgs->bitsPerPixel);
    dscCfg->rcb_bits = hrdDelay * ptDscCmdArgs->bitsPerPixel;
    dscCfg->initial_dec_delay = hrdDelay - dscCfg->initial_xmit_delay;
    return ret;
}

void HAL_ISP_CheckQpForOverflow(HAL_ISP_DscCmdArgs_t *ptDscCmdArgs, HAL_ISP_DscCfg_t *dscCfg, int pixelsPerGroup)
{
}

void HAL_ISP_WritePps(u8 *buf, HAL_ISP_DscCfg_t *dsc_cfg)
{
    int nbits;
    int i;

    nbits = 0;
    HAL_ISP_Putbits(1, 4, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->dsc_version_minor, 4, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->pps_identifier, 8, buf, &nbits);
    HAL_ISP_Putbits(0, 8, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->bits_per_component, 4, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->linebuf_depth, 4, buf, &nbits);
    HAL_ISP_Putbits(0, 2, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->block_pred_enable, 1, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->convert_rgb, 1, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->simple_422, 1, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->vbr_enable, 1, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->bits_per_pixel, 10, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->pic_height, 16, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->pic_width, 16, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->slice_height, 16, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->slice_width, 16, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->chunk_size, 16, buf, &nbits);
    HAL_ISP_Putbits(0, 6, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->initial_xmit_delay, 10, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->initial_dec_delay, 16, buf, &nbits);
    HAL_ISP_Putbits(0, 10, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->initial_scale_value, 6, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->scale_increment_interval, 16, buf, &nbits);
    HAL_ISP_Putbits(0, 4, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->scale_decrement_interval, 12, buf, &nbits);
    HAL_ISP_Putbits(0, 11, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->first_line_bpg_ofs, 5, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->nfl_bpg_offset, 16, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->slice_bpg_offset, 16, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->initial_offset, 16, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->final_offset, 16, buf, &nbits);
    HAL_ISP_Putbits(0, 3, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->flatness_min_qp, 5, buf, &nbits);
    HAL_ISP_Putbits(0, 3, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->flatness_max_qp, 5, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->rc_model_size, 16, buf, &nbits);
    HAL_ISP_Putbits(0, 4, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->rc_edge_factor, 4, buf, &nbits);
    HAL_ISP_Putbits(0, 3, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->rc_quant_incr_limit0, 5, buf, &nbits);
    HAL_ISP_Putbits(0, 3, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->rc_quant_incr_limit1, 5, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->rc_tgt_offset_hi, 4, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->rc_tgt_offset_lo, 4, buf, &nbits);
    for (i = 0; i < 14; i++)
    {
        HAL_ISP_Putbits(dsc_cfg->rc_buf_thresh[i] >> 6, 8, buf, &nbits);
    }
    for (i = 0; i < 15; i++)
    {
        HAL_ISP_Putbits(dsc_cfg->rc_range_parameters[i].range_min_qp, 5, buf, &nbits);
        HAL_ISP_Putbits(dsc_cfg->rc_range_parameters[i].range_max_qp, 5, buf, &nbits);
        HAL_ISP_Putbits(dsc_cfg->rc_range_parameters[i].range_bpg_offset, 6, buf, &nbits);
    }
    if (dsc_cfg->dsc_version_minor != 2)
    {
        return;
    }
    HAL_ISP_Putbits(0, 6, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->native_420, 1, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->native_422, 1, buf, &nbits);
    HAL_ISP_Putbits(0, 3, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->second_line_bpg_ofs, 5, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->nsl_bpg_offset, 16, buf, &nbits);
    HAL_ISP_Putbits(dsc_cfg->second_line_ofs_adj, 16, buf, &nbits);
}

void HAL_ISP_SetDefaultsIqTunning(HAL_ISP_DscCmdArgs_t *ptDscCmdArgs, u16 uBpp, u16 uIsYuv420)
{
    int defaultMinQp[15];
    int defaultMaxQp[15];
    int defaultRcoFs[15];
    int i;

    uBpp /= 10;
    if (uBpp == 6)
    {
        if (uIsYuv420 == 0)
        {
            return;
        }
        ptDscCmdArgs->rcModelSize = 16000;
        ptDscCmdArgs->initialFullnessOfs = 0x800;
        ptDscCmdArgs->initialDelay = 666;
        ptDscCmdArgs->firstLineBpgOfs = -1;
        ptDscCmdArgs->dpxWDatumOrder = 0;
        ptDscCmdArgs->dpxWForcePacking = 1;
        ptDscCmdArgs->native422 = 0;
        ptDscCmdArgs->native420 = 1;
        ptDscCmdArgs->useYuvInput = 1;
        ptDscCmdArgs->function = 1;
        ptDscCmdArgs->secondLineBpgOfs = 7;
        ptDscCmdArgs->secondLineOfsAdj = 16;
        ptDscCmdArgs->flatnessMinQp = 7;
        ptDscCmdArgs->flatnessMaxQp = 16;
        ptDscCmdArgs->bitsPerComponent = 10;
        ptDscCmdArgs->enable422 = 0;
        ptDscCmdArgs->simple422 = 0;
        ptDscCmdArgs->bpEnable = 0;
        ptDscCmdArgs->rbSwap = 0;
        ptDscCmdArgs->rbSwapOut = 0;
        ptDscCmdArgs->lineBufferBpc = 8;
        ptDscCmdArgs->dpxRForceBe = 0;
        ptDscCmdArgs->dpxRDatumOrder = 0;
        ptDscCmdArgs->dpxRPadEnds = 0;
        ptDscCmdArgs->dpxWPadEnds = 0;
        ptDscCmdArgs->enableVbr = 0;
        ptDscCmdArgs->dscVersionMinor = 2;
        ptDscCmdArgs->rcEdgeFactor = 6;
        ptDscCmdArgs->tgtOffsetHi = 3;
        ptDscCmdArgs->tgtOffsetLo = 3;
        ptDscCmdArgs->quantIncrLimit0 = 15;
        ptDscCmdArgs->quantIncrLimit1 = 15;
        ptDscCmdArgs->flatnessDetThresh = 8;
        ptDscCmdArgs->fullIchErrPrecision = 0;
        ptDscCmdArgs->muxWordSize = 0;
        defaultMinQp[0] = 0;
        defaultMinQp[1] = 4;
        defaultMinQp[2] = 5;
        defaultMinQp[3] = 5;
        defaultMinQp[4] = 7;
        defaultMinQp[5] = 7;
        defaultMinQp[6] = 7;
        defaultMinQp[7] = 7;
        defaultMinQp[8] = 7;
        defaultMinQp[9] = 7;
        defaultMinQp[10] = 9;
        defaultMinQp[11] = 9;
        defaultMinQp[12] = 9;
        defaultMinQp[13] = 13;
        defaultMinQp[14] = 16;
        defaultMaxQp[0] = 8;
        defaultMaxQp[1] = 8;
        defaultMaxQp[2] = 9;
        defaultMaxQp[3] = 10;
        defaultMaxQp[4] = 11;
        defaultMaxQp[5] = 11;
        defaultMaxQp[6] = 11;
        defaultMaxQp[7] = 12;
        defaultMaxQp[8] = 13;
        defaultMaxQp[9] = 14;
        defaultMaxQp[10] = 14;
        defaultMaxQp[11] = 15;
        defaultMaxQp[12] = 15;
        defaultMaxQp[13] = 16;
        defaultMaxQp[14] = 17;
        defaultRcoFs[0] = 2;
        defaultRcoFs[1] = 0;
        defaultRcoFs[2] = 0;
        defaultRcoFs[3] = -2;
        defaultRcoFs[4] = -4;
        defaultRcoFs[5] = -6;
        defaultRcoFs[6] = -8;
        defaultRcoFs[7] = -8;
        defaultRcoFs[8] = -8;
        defaultRcoFs[9] = -10;
        defaultRcoFs[10] = -10;
        defaultRcoFs[11] = -12;
        defaultRcoFs[12] = -12;
        defaultRcoFs[13] = -12;
        defaultRcoFs[14] = -12;
        for (i = 0; i < 15; i++)
        {
            ptDscCmdArgs->rcOffset[i] = defaultRcoFs[i];
            ptDscCmdArgs->rcMinQp[i] = defaultMinQp[i];
            ptDscCmdArgs->rcMaxQp[i] = defaultMaxQp[i];
        }
        return;
    }
    if (uBpp == 7)
    {
        if (uIsYuv420 == 0)
        {
            return;
        }
        ptDscCmdArgs->flatnessMinQp = 7;
        ptDscCmdArgs->rcModelSize = 16000;
        ptDscCmdArgs->initialFullnessOfs = 0x1000;
        ptDscCmdArgs->bitsPerComponent = 10;
        ptDscCmdArgs->enable422 = 0;
        ptDscCmdArgs->simple422 = 0;
        ptDscCmdArgs->bpEnable = 0;
        ptDscCmdArgs->initialDelay = 410;
        ptDscCmdArgs->rbSwap = 0;
        ptDscCmdArgs->rbSwapOut = 0;
        ptDscCmdArgs->lineBufferBpc = 8;
        ptDscCmdArgs->firstLineBpgOfs = -1;
        ptDscCmdArgs->dpxRForceBe = 0;
        ptDscCmdArgs->dpxRDatumOrder = 0;
        ptDscCmdArgs->dpxWDatumOrder = 0;
        ptDscCmdArgs->dpxWForcePacking = 1;
        ptDscCmdArgs->native422 = 0;
        ptDscCmdArgs->native420 = 1;
        ptDscCmdArgs->useYuvInput = 1;
        ptDscCmdArgs->function = 1;
        ptDscCmdArgs->dpxRPadEnds = 0;
        ptDscCmdArgs->dpxWPadEnds = 0;
        ptDscCmdArgs->enableVbr = 0;
        ptDscCmdArgs->secondLineBpgOfs = 12;
        ptDscCmdArgs->secondLineOfsAdj = 512;
        ptDscCmdArgs->dscVersionMinor = 2;
        ptDscCmdArgs->tgtOffsetHi = 3;
        ptDscCmdArgs->tgtOffsetLo = 3;
        ptDscCmdArgs->rcEdgeFactor = 6;
        ptDscCmdArgs->quantIncrLimit0 = 15;
        ptDscCmdArgs->quantIncrLimit1 = 15;
        ptDscCmdArgs->flatnessMaxQp = 16;
        ptDscCmdArgs->flatnessDetThresh = 8;
        ptDscCmdArgs->fullIchErrPrecision = 0;
        ptDscCmdArgs->muxWordSize = 0;
        defaultMinQp[0] = 0;
        defaultMinQp[1] = 2;
        defaultMinQp[2] = 3;
        defaultMinQp[3] = 4;
        defaultMinQp[4] = 6;
        defaultMinQp[5] = 7;
        defaultMinQp[6] = 7;
        defaultMinQp[7] = 7;
        defaultMinQp[8] = 7;
        defaultMinQp[9] = 7;
        defaultMinQp[10] = 9;
        defaultMinQp[11] = 9;
        defaultMinQp[12] = 9;
        defaultMinQp[13] = 11;
        defaultMinQp[14] = 15;
        defaultMaxQp[0] = 5;
        defaultMaxQp[1] = 6;
        defaultMaxQp[2] = 8;
        defaultMaxQp[3] = 9;
        defaultMaxQp[4] = 10;
        defaultMaxQp[5] = 11;
        defaultMaxQp[6] = 11;
        defaultMaxQp[7] = 12;
        defaultMaxQp[8] = 13;
        defaultMaxQp[9] = 13;
        defaultMaxQp[10] = 14;
        defaultMaxQp[11] = 14;
        defaultMaxQp[12] = 15;
        defaultMaxQp[13] = 15;
        defaultMaxQp[14] = 16;
        defaultRcoFs[0] = 2;
        defaultRcoFs[1] = 0;
        defaultRcoFs[2] = 0;
        defaultRcoFs[3] = -2;
        defaultRcoFs[4] = -4;
        defaultRcoFs[5] = -6;
        defaultRcoFs[6] = -8;
        defaultRcoFs[7] = -8;
        defaultRcoFs[8] = -8;
        defaultRcoFs[9] = -10;
        defaultRcoFs[10] = -10;
        defaultRcoFs[11] = -10;
        defaultRcoFs[12] = -12;
        defaultRcoFs[13] = -12;
        defaultRcoFs[14] = -12;
        for (i = 0; i < 15; i++)
        {
            ptDscCmdArgs->rcOffset[i] = defaultRcoFs[i];
            ptDscCmdArgs->rcMinQp[i] = defaultMinQp[i];
            ptDscCmdArgs->rcMaxQp[i] = defaultMaxQp[i];
        }
        return;
    }
    if (uBpp != 12 || uIsYuv420 != 0)
    {
        return;
    }
    ptDscCmdArgs->dscVersionMinor = 2;
    ptDscCmdArgs->tgtOffsetHi = 3;
    ptDscCmdArgs->tgtOffsetLo = 3;
    ptDscCmdArgs->rcEdgeFactor = 6;
    ptDscCmdArgs->quantIncrLimit0 = 19;
    ptDscCmdArgs->quantIncrLimit1 = 19;
    ptDscCmdArgs->simple422 = 0;
    ptDscCmdArgs->rcModelSize = 16000;
    ptDscCmdArgs->bpEnable = 0;
    ptDscCmdArgs->bitsPerComponent = 10;
    ptDscCmdArgs->enable422 = 0;
    ptDscCmdArgs->rbSwap = 0;
    ptDscCmdArgs->rbSwapOut = 0;
    ptDscCmdArgs->initialFullnessOfs = 0x1800;
    ptDscCmdArgs->lineBufferBpc = 8;
    ptDscCmdArgs->initialDelay = 273;
    ptDscCmdArgs->dpxRForceBe = 0;
    ptDscCmdArgs->dpxRDatumOrder = 0;
    ptDscCmdArgs->firstLineBpgOfs = -1;
    ptDscCmdArgs->dpxRPadEnds = 0;
    ptDscCmdArgs->dpxWPadEnds = 0;
    ptDscCmdArgs->dpxWDatumOrder = 0;
    ptDscCmdArgs->dpxWForcePacking = 1;
    ptDscCmdArgs->native422 = 1;
    ptDscCmdArgs->native420 = 0;
    ptDscCmdArgs->useYuvInput = 1;
    ptDscCmdArgs->function = 1;
    ptDscCmdArgs->enableVbr = 0;
    ptDscCmdArgs->secondLineBpgOfs = 7;
    ptDscCmdArgs->secondLineOfsAdj = 16;
    ptDscCmdArgs->flatnessMinQp = 7;
    ptDscCmdArgs->flatnessMaxQp = 16;
    ptDscCmdArgs->flatnessDetThresh = 8;
    ptDscCmdArgs->fullIchErrPrecision = 0;
    ptDscCmdArgs->muxWordSize = 0;
    defaultMinQp[0] = 0;
    defaultMinQp[1] = 2;
    defaultMinQp[2] = 3;
    defaultMinQp[3] = 4;
    defaultMinQp[4] = 5;
    defaultMinQp[5] = 5;
    defaultMinQp[6] = 5;
    defaultMinQp[7] = 6;
    defaultMinQp[8] = 6;
    defaultMinQp[9] = 7;
    defaultMinQp[10] = 8;
    defaultMinQp[11] = 8;
    defaultMinQp[12] = 9;
    defaultMinQp[13] = 11;
    defaultMinQp[14] = 12;
    defaultMaxQp[0] = 2;
    defaultMaxQp[1] = 5;
    defaultMaxQp[2] = 5;
    defaultMaxQp[3] = 6;
    defaultMaxQp[4] = 6;
    defaultMaxQp[5] = 7;
    defaultMaxQp[6] = 7;
    defaultMaxQp[7] = 8;
    defaultMaxQp[8] = 9;
    defaultMaxQp[9] = 9;
    defaultMaxQp[10] = 10;
    defaultMaxQp[11] = 11;
    defaultMaxQp[12] = 11;
    defaultMaxQp[13] = 12;
    defaultMaxQp[14] = 13;
    defaultRcoFs[0] = 12;
    defaultRcoFs[1] = 10;
    defaultRcoFs[2] = 8;
    defaultRcoFs[3] = 6;
    defaultRcoFs[4] = 4;
    defaultRcoFs[5] = 2;
    defaultRcoFs[6] = 0;
    defaultRcoFs[7] = -2;
    defaultRcoFs[8] = -4;
    defaultRcoFs[9] = -6;
    defaultRcoFs[10] = -8;
    defaultRcoFs[11] = -10;
    defaultRcoFs[12] = -10;
    defaultRcoFs[13] = -12;
    defaultRcoFs[14] = -12;
    for (i = 0; i < 15; i++)
    {
        ptDscCmdArgs->rcOffset[i] = defaultRcoFs[i];
        ptDscCmdArgs->rcMinQp[i] = defaultMinQp[i];
        ptDscCmdArgs->rcMaxQp[i] = defaultMaxQp[i];
    }
}

void HAL_ISP_SetDefaults(HAL_ISP_DscCmdArgs_t *ptDscCmdArgs, u16 uWidth, u16 uHeight, u16 uBpp, u16 uIsYuv420)
{
    int i;
    int defaultRcoFs[15] = {2, 0, 0, -2, -4, -6, -8, -8, -8, -10, -10, -10, -12, -12, -12};
    int defaultMinQp[15] = {0, 2, 3, 4, 6, 7, 7, 7, 7, 7, 9, 9, 9, 11, 15};
    int defaultMaxQp[15] = {5, 6, 8, 9, 10, 11, 11, 12, 13, 13, 14, 14, 15, 15, 16};
    int defaultThreshold[14] = {896, 1792, 2688, 3584, 4480, 5376, 6272, 6720, 7168, 7616, 7744, 7872, 8000, 8064};

    ptDscCmdArgs->rcModelSize = 0x2000;
    ptDscCmdArgs->initialFullnessOfs = 0x1000;
    ptDscCmdArgs->initialDelay = 410;
    ptDscCmdArgs->bitsPerPixel = (u64)uBpp * 2 / 10;
    ptDscCmdArgs->bitsPerComponent = 10;
    ptDscCmdArgs->enable422 = 0;
    ptDscCmdArgs->firstLineBpgOfs = -1;
    ptDscCmdArgs->bpEnable = 1;
    ptDscCmdArgs->simple422 = 0;
    ptDscCmdArgs->sliceWidth = uWidth;
    ptDscCmdArgs->sliceHeight = uHeight;
    ptDscCmdArgs->useYuvInput = 1;
    ptDscCmdArgs->function = 1;
    ptDscCmdArgs->dpxWDatumOrder = 0;
    ptDscCmdArgs->dpxWForcePacking = 1;
    ptDscCmdArgs->lineBufferBpc = 8;
    ptDscCmdArgs->native420 = uIsYuv420 != 0;
    ptDscCmdArgs->flatnessDetThresh = 8;
    ptDscCmdArgs->native422 = uIsYuv420 == 0;
    ptDscCmdArgs->secondLineBpgOfs = 12;
    ptDscCmdArgs->secondLineOfsAdj = 512;
    ptDscCmdArgs->dscVersionMinor = 2;
    ptDscCmdArgs->tgtOffsetHi = 3;
    ptDscCmdArgs->tgtOffsetLo = 3;
    ptDscCmdArgs->rcEdgeFactor = 6;
    ptDscCmdArgs->quantIncrLimit0 = 15;
    ptDscCmdArgs->quantIncrLimit1 = 15;
    ptDscCmdArgs->flatnessMinQp = 7;
    ptDscCmdArgs->flatnessMaxQp = 16;
    ptDscCmdArgs->rbSwap = 0;
    ptDscCmdArgs->rbSwapOut = 0;
    ptDscCmdArgs->dpxRForceBe = 0;
    ptDscCmdArgs->dpxRDatumOrder = 0;
    ptDscCmdArgs->dpxRPadEnds = 0;
    ptDscCmdArgs->dpxWPadEnds = 0;
    ptDscCmdArgs->enableVbr = 0;
    ptDscCmdArgs->fullIchErrPrecision = 0;
    ptDscCmdArgs->muxWordSize = 0;
    ptDscCmdArgs->picWidth = uWidth;
    ptDscCmdArgs->picHeight = uHeight;
    for (i = 0; i < 15; i++)
    {
        ptDscCmdArgs->rcOffset[i] = defaultRcoFs[i];
        ptDscCmdArgs->rcMinQp[i] = defaultMinQp[i];
        ptDscCmdArgs->rcMaxQp[i] = defaultMaxQp[i];
        if (i != 14)
        {
            (&ptDscCmdArgs->rcOffset[i])[45] = defaultThreshold[i];
        }
    }
    HAL_ISP_SetDefaultsIqTunning(ptDscCmdArgs, uBpp, uIsYuv420);
}

void HAL_ISP_DumpDsc(HAL_ISP_DscCfg_t *dsc_cfg)
{
}

void HAL_ISP_InitDsc(u16 uWidth, u16 uHeight, u16 uBpp, u16 uIsYuv420, HAL_ISP_DscCmdArgs_t *ptDscCmdArgs, HAL_ISP_DscCfg_t *ptDscCodec)
{
    int i;
    int maxQp;
    int numSsps;
    int sliceHeight;
    u8 pps[128];

    CamOsMemset(ptDscCmdArgs, 0, sizeof(HAL_ISP_DscCmdArgs_t));
    HAL_ISP_SetDefaults(ptDscCmdArgs, uWidth, uHeight, uBpp, uIsYuv420);
    CamOsMemset(ptDscCodec, 0, sizeof(HAL_ISP_DscCfg_t));
    CamOsMemset(pps, 0, sizeof(pps));
    ptDscCodec->native_422 = ptDscCmdArgs->native422;
    ptDscCodec->native_420 = ptDscCmdArgs->native420;
    if (ptDscCmdArgs->function != 0 && ptDscCmdArgs->function != 1)
    {
        return;
    }
    if (ptDscCmdArgs->dscVersionMinor == 1)
    {
        ptDscCmdArgs->secondLineOfsAdj = 0;
    }
    ptDscCodec->dsc_version_minor = ptDscCmdArgs->dscVersionMinor;
    ptDscCodec->full_ich_err_precision = ptDscCmdArgs->fullIchErrPrecision;
    if (ptDscCmdArgs->dscVersionMinor == 1 && ptDscCmdArgs->fullIchErrPrecision != 0)
    {
        CamOsPrintf("ERROR: Alternate ICH selection only supported in DSC 1.2 mode\n");
    }
    ptDscCodec->pic_width = uWidth;
    ptDscCodec->pic_height = uHeight;
    ptDscCodec->second_line_ofs_adj = ptDscCmdArgs->secondLineOfsAdj;
    ptDscCodec->simple_422 = ptDscCmdArgs->simple422;
    ptDscCodec->rcb_bits = 0;
    ptDscCodec->bits_per_component = ptDscCmdArgs->bitsPerComponent;
    ptDscCodec->linebuf_depth = ptDscCmdArgs->lineBufferBpc;
    if (ptDscCmdArgs->dscVersionMinor == 1)
    {
        if (ptDscCmdArgs->bitsPerComponent != 8 && ptDscCmdArgs->bitsPerComponent != 10 && ptDscCmdArgs->bitsPerComponent != 12)
        {
            CamOsPrintf("bits_per_component must be either 8, 10, or 12\n");
        }
    }
    else if (ptDscCmdArgs->bitsPerComponent != 8 && ptDscCmdArgs->bitsPerComponent != 10 && ptDscCmdArgs->bitsPerComponent != 12 && ptDscCmdArgs->bitsPerComponent != 14 && ptDscCmdArgs->bitsPerComponent != 16)
    {
        CamOsPrintf("bits_per_component must be either 8, 10, 12, 14, or 16\n");
    }
    ptDscCodec->very_flat_qp = 1 + 2 * (ptDscCodec->bits_per_component - 8);
    ptDscCodec->somewhat_flat_qp_thresh = 7 + 2 * (ptDscCodec->bits_per_component - 8);
    ptDscCodec->somewhat_flat_qp_delta = 4;
    if (ptDscCmdArgs->muxWordSize == 0)
    {
        ptDscCmdArgs->muxWordSize = ptDscCodec->bits_per_component <= 10 ? 48 : 64;
    }
    ptDscCodec->mux_word_size = ptDscCmdArgs->muxWordSize;
    ptDscCodec->convert_rgb = ptDscCmdArgs->useYuvInput == 0;
    ptDscCodec->rc_tgt_offset_hi = ptDscCmdArgs->tgtOffsetHi;
    ptDscCodec->rc_tgt_offset_lo = ptDscCmdArgs->tgtOffsetLo;
    ptDscCodec->bits_per_pixel = ptDscCmdArgs->bitsPerPixel << 4;
    ptDscCodec->rc_edge_factor = ptDscCmdArgs->rcEdgeFactor;
    ptDscCodec->rc_quant_incr_limit1 = ptDscCmdArgs->quantIncrLimit1;
    ptDscCodec->rc_quant_incr_limit0 = ptDscCmdArgs->quantIncrLimit0;
    for (i = 0; i < 15; i++)
    {
        ptDscCodec->rc_range_parameters[i].range_bpg_offset = ptDscCmdArgs->rcOffset[i];
        ptDscCodec->rc_range_parameters[i].range_max_qp = ptDscCmdArgs->rcMaxQp[i];
        if (ptDscCmdArgs->dscVersionMinor == 1 && ptDscCmdArgs->useYuvInput == 1)
        {
            maxQp = 2 * (ptDscCmdArgs->bitsPerComponent - 2);
            if (ptDscCmdArgs->rcMaxQp[i] > maxQp)
            {
                CamOsPrintf("ERROR: In DSC 1.1 mode with YCbCr, the max QP for range %d must be less than %d\n", i, maxQp);
            }
        }
        ptDscCodec->rc_range_parameters[i].range_min_qp = ptDscCmdArgs->rcMinQp[i];
        if (i < 14)
        {
            ptDscCodec->rc_buf_thresh[i] = ptDscCmdArgs->rcBufThresh[i];
            if (ptDscCodec->rc_buf_thresh[i] & 0x3f)
            {
                CamOsPrintf("All rc_buf_thresh must be evenly divisible by 64");
            }
        }
    }
    ptDscCodec->rc_model_size = ptDscCmdArgs->rcModelSize;
    ptDscCodec->initial_xmit_delay = ptDscCmdArgs->initialDelay;
    ptDscCodec->block_pred_enable = ptDscCmdArgs->bpEnable;
    ptDscCodec->xstart = 0;
    ptDscCodec->ystart = 0;
    ptDscCodec->initial_offset = ptDscCmdArgs->initialFullnessOfs;
    ptDscCodec->flatness_min_qp = ptDscCmdArgs->flatnessMinQp;
    ptDscCodec->flatness_max_qp = ptDscCmdArgs->flatnessMaxQp;
    ptDscCodec->flatness_det_thresh = ptDscCmdArgs->flatnessDetThresh;
    if (ptDscCodec->initial_offset >= ptDscCodec->rc_model_size)
    {
        CamOsPrintf("INITIAL_OFFSET must be less than RC_MODEL_SIZE\n");
    }
    ptDscCodec->initial_scale_value = 8 * ptDscCodec->rc_model_size / (ptDscCodec->rc_model_size - ptDscCodec->initial_offset);
    ptDscCodec->vbr_enable = ptDscCmdArgs->enableVbr;
    numSsps = ptDscCodec->native_422 != 0 ? 4 : 3;
    sliceHeight = ptDscCmdArgs->sliceHeight != 0 ? ptDscCmdArgs->sliceHeight : uHeight;
    ptDscCodec->slice_width = ptDscCmdArgs->sliceWidth != 0 ? ptDscCmdArgs->sliceWidth : ptDscCodec->pic_width;
    ptDscCodec->slice_height = sliceHeight;
    if (ptDscCmdArgs->sliceHeight != 0)
    {
        if (HAL_ISP_ComputeRcParameters(ptDscCmdArgs, ptDscCodec, 3, numSsps) != 0)
        {
            CamOsPrintf("One or more PPS parameters exceeded their allowed bit depth.");
        }
    }
    else
    {
        while (sliceHeight != 0 && HAL_ISP_ComputeRcParameters(ptDscCmdArgs, ptDscCodec, 3, numSsps) != 0)
        {
            sliceHeight = (sliceHeight + 1) >> 1;
            if (ptDscCmdArgs->native420 != 0)
            {
                sliceHeight = (sliceHeight + 1) & ~1;
            }
            ptDscCodec->slice_height = sliceHeight;
        }
        if (sliceHeight == 0)
        {
            CamOsPrintf("Could not find valid PPS for any slice height.");
        }
    }
    if (ptDscCmdArgs->function == 1)
    {
        HAL_ISP_WritePps(pps, ptDscCodec);
    }
}

int HAL_ISP_IntToTwosComplement(int in, int in_unsign, int in_bit, int out_bit)
{
    int inHalfRange = 1 << (in_bit - 1);
    int outHalfRange = 1 << (out_bit - 1);

    if (in_unsign == 1 && in > inHalfRange)
    {
        in = inHalfRange - in;
    }
    if (in < 0)
    {
        in = (in & (outHalfRange - 1)) + outHalfRange;
    }
    return in;
}
