#include "ldc_bin.h"
#include "buffer.h"
#include "debug.h"
#include "eptz.h"
#include <linux/kernel.h>

#define LDC_BIN_PRE_HEADER_SIZE 0x20
#define LDC_BIN_HEADER_SIZE 0x40

static int frm_indx;

void ldc_bin_locate_buffer_ptr(unsigned char *apucbin_buf, ldc_bin_mi_cfg *ptldc_bin_cfg)
{
    ptldc_bin_cfg->pstheader = (MHAL_MI_LDC_BIN_header_T *)apucbin_buf;
    ptldc_bin_cfg->stldc_bin.header = (MHAL_LDC_HEADER_T *)(apucbin_buf + LDC_BIN_PRE_HEADER_SIZE);
    ptldc_bin_cfg->stldc_bin.blk_config = (MHAL_LDC_BLK_CONFIG_T *)(apucbin_buf + LDC_BIN_PRE_HEADER_SIZE + LDC_BIN_HEADER_SIZE);
}

int ldc_bin_get_buffer_ptr(unsigned char *apucWorking_buf_ptr, int alWorking_buf_len, int blk_num, ldc_bin_mi_cfg *ptldc_bin_cfg)
{
    int rval;
    unsigned char *address;
    int err_state = MI_EPTZ_ERR_NONE;
    buf_handle tldc_bin_buf;

    tldc_bin_buf.working_buf = apucWorking_buf_ptr;
    tldc_bin_buf.working_buf_len = alWorking_buf_len;
    tldc_bin_buf.malloc_address_now = 0;
    rval = buffer_malloc(&tldc_bin_buf, sizeof(MHAL_MI_LDC_BIN_header_T), &address);
    ptldc_bin_cfg->pstheader = (MHAL_MI_LDC_BIN_header_T *)address;
    rval |= buffer_malloc(&tldc_bin_buf, sizeof(MHAL_LDC_HEADER_T), &address);
    ptldc_bin_cfg->stldc_bin.header = (MHAL_LDC_HEADER_T *)address;
    rval |= buffer_malloc(&tldc_bin_buf, sizeof(MHAL_LDC_BLK_CONFIG_T) * blk_num, &address);
    ptldc_bin_cfg->stldc_bin.blk_config = (MHAL_LDC_BLK_CONFIG_T *)address;
    if (rval != 0)
    {
        err_state = MI_EPTZ_ERR_OUT_OF_MEMORY_BIN;
    }

    return err_state;
}

int ldc_bin_get_buffer_info(int blk_num)
{
    return eptz_bin_size_calculate(blk_num);
}

int ldc_bin_concantenate(unsigned char **ppucbin_list, void **ppout_bin, int *pout_bin_size, int bin_num, int total_blk_num)
{
    unsigned int *pheight_list = CamOsMemAlloc((bin_num + 1) * 4);
    int bin_size = eptz_bin_size_calculate(total_blk_num);
    buf_handle tldc_bin_buf;
    unsigned char *pre_header, *address;
    MHAL_LDC_HEADER_T *ptheader;
    MHAL_LDC_BLK_CONFIG_T *ptblk;
    MHAL_LDC_HEADER_T *ptsrc_header;
    unsigned char *psrc_bin;
    int blk_index;
    int rval0, rval1, rval2;
    int i, j, k;
    short sum;

    tldc_bin_buf.working_buf = CamOsMemAlloc(bin_size);
    tldc_bin_buf.malloc_address_now = 0;
    tldc_bin_buf.working_buf_len = bin_size;
    rval0 = buffer_malloc(&tldc_bin_buf, LDC_BIN_PRE_HEADER_SIZE, &pre_header);
    rval1 = buffer_malloc(&tldc_bin_buf, LDC_BIN_HEADER_SIZE, &address);
    ptheader = (MHAL_LDC_HEADER_T *)address;
    rval2 = buffer_malloc(&tldc_bin_buf, total_blk_num * sizeof(MHAL_LDC_BLK_CONFIG_T), &address);
    ptblk = (MHAL_LDC_BLK_CONFIG_T *)address;
    if (rval0 != 0 || rval1 != 0 || rval2 != 0)
    {
        return MI_EPTZ_ERR_OUT_OF_MEMORY_BIN;
    }

    *ppout_bin = pre_header;
    psrc_bin = ppucbin_list[0];
    *pout_bin_size = bin_size;
    memcpy(pre_header, psrc_bin, LDC_BIN_PRE_HEADER_SIZE);
    ptsrc_header = (MHAL_LDC_HEADER_T *)(psrc_bin + LDC_BIN_PRE_HEADER_SIZE);
    memcpy(ptheader, ptsrc_header, ptsrc_header->u32NumRuns * sizeof(MHAL_LDC_BLK_CONFIG_T) + LDC_BIN_HEADER_SIZE);
    pheight_list[0] = ptheader->stLdcInImage.u16Height;
    blk_index = ptheader->u32NumRuns;
    ptheader->u32NumRuns = total_blk_num;

    for (i = 1; i <= bin_num && i <= bin_num * 2; i++)
    {
        MHAL_LDC_BLK_CONFIG_T *ptdst_blk;

        psrc_bin = ppucbin_list[i];
        ptsrc_header = (MHAL_LDC_HEADER_T *)(psrc_bin + LDC_BIN_PRE_HEADER_SIZE);
        ptdst_blk = memcpy(&ptblk[blk_index], psrc_bin + LDC_BIN_PRE_HEADER_SIZE + LDC_BIN_HEADER_SIZE,
                           ptsrc_header->u32NumRuns * sizeof(MHAL_LDC_BLK_CONFIG_T));
        pheight_list[i] = ptsrc_header->stLdcInImage.u16Height;
        ptheader->stLdcInImage.u16Height += ptsrc_header->stLdcInImage.u16Height;
        for (j = 0; j < ptsrc_header->u32NumRuns; j++)
        {
            sum = ptdst_blk[j].stInBlock.u16StartY;
            for (k = 0; k < i; k++)
                sum += (short)pheight_list[k];
            ptdst_blk[j].stInBlock.u16StartY = sum;
        }
        blk_index += ptsrc_header->u32NumRuns;
        ptheader->stLdcOutImage.u16Width += ptsrc_header->stLdcOutImage.u16Width;
    }
    for (; i <= bin_num * 2; i++)
    {
        MHAL_LDC_BLK_CONFIG_T *ptdst_blk;

        psrc_bin = ppucbin_list[i];
        ptsrc_header = (MHAL_LDC_HEADER_T *)(psrc_bin + LDC_BIN_PRE_HEADER_SIZE);
        ptdst_blk = memcpy(&ptblk[blk_index], psrc_bin + LDC_BIN_PRE_HEADER_SIZE + LDC_BIN_HEADER_SIZE,
                           ptsrc_header->u32NumRuns * sizeof(MHAL_LDC_BLK_CONFIG_T));
        blk_index += ptsrc_header->u32NumRuns;
        for (j = 0; j < ptsrc_header->u32NumRuns; j++)
        {
            sum = ptdst_blk[j].stInBlock.u16StartY;
            for (k = 0; k < i - bin_num; k++)
                sum += (short)pheight_list[k];
            ptdst_blk[j].stInBlock.u16StartY = sum;
        }
        ptheader->stLdcOutImage.u16Width += ptsrc_header->stLdcOutImage.u16Width;
    }
    CamOsMemRelease(pheight_list);

    return MI_EPTZ_ERR_NONE;
}

int ldc_bin_write_eptz(unsigned char *aptldc_bin, int bin_len, int tilt, int rot, float zoom, int out_r, void *aptpath)
{
    file_path_data *ptpath = aptpath;
    char *folder_path = ptpath->out_folder_path;
    char *ldc_bin_path = ptpath->ldc_bin_path;
    CamFsFd fd;

    if (folder_path[0] == '\0')
    {
        EPTZ_ERR("ERROR: can't open out ldc bin, folder path = %s\n", folder_path);
        return MI_EPTZ_ERR_LDC_BIN_OUT_WRITE;
    }

    sprintf(ldc_bin_path, "%s/out_i%d_t%d_r%d_z%4.2f_rot%d.bin", folder_path, frm_indx, tilt, rot, zoom, out_r);
    if (CamFsOpen(&fd, ldc_bin_path, 1, 0777) != CAM_FS_OK)
    {
        EPTZ_ERR("ERROR: can't open out ldc bin, ldc_bin_path = %s\n", ldc_bin_path);
        return MI_EPTZ_ERR_LDC_BIN_OUT_WRITE;
    }
    CamFsWrite(fd, aptldc_bin, bin_len);
    CamFsClose(fd);
    frm_indx++;

    return MI_EPTZ_ERR_NONE;
}

int ldc_bin_write(unsigned char *aptldc_bin, int bin_len, char *ldc_bin_path)
{
    CamFsFd fd;

    if (CamFsOpen(&fd, ldc_bin_path, 1, 0777) != CAM_FS_OK)
    {
        EPTZ_ERR("ERROR: can't open out ldc bin\n");
        return MI_EPTZ_ERR_LDC_BIN_OUT_WRITE;
    }
    CamFsWrite(fd, aptldc_bin, bin_len);
    CamFsClose(fd);

    return MI_EPTZ_ERR_NONE;
}

int ldc_bin_read(unsigned char *aptldc_bin, int bin_len, char *ldc_bin_path)
{
    CamFsFd fd;

    if (CamFsOpen(&fd, ldc_bin_path, 0, 0777) != CAM_FS_OK)
    {
        EPTZ_ERR("ERROR: can't open ldc bin\n");
        return MI_EPTZ_ERR_LDC_BIN_READ;
    }
    CamFsRead(fd, aptldc_bin, bin_len);
    CamFsClose(fd);

    return MI_EPTZ_ERR_NONE;
}

int ldc_bin_read_downsample(float *apfldc_bin, char *ldc_bin_path, void *apterpData)
{
    eptz_data *pterpData = apterpData;
    int out_width_tile = pterpData->out_tile.out_width_tile;
    int out_height_tile = pterpData->out_tile.out_height_tile;
    int out_width = pterpData->out_table.ulwidth;
    int out_height = pterpData->out_table.ulheight;
    int tile_size = pterpData->out_tile.tile_size;
    int i, j, i_out, j_out;
    int byte_len;
    int cnt = 0;
    CamFsFd fd;

    if (CamFsOpen(&fd, ldc_bin_path, 0, 0777) != CAM_FS_OK)
    {
        EPTZ_ERR("ERROR: can't open ldc bin\n");
        return MI_EPTZ_ERR_LDC_BIN_READ;
    }

    j_out = 0;
    for (j = 0; j < out_height_tile; j++)
    {
        byte_len = out_width * (j_out < out_height - 1 ? j_out : out_height - 1) * 4;
        CamFsSeek(fd, byte_len, 0);
        i_out = 0;
        for (i = 0; i < out_width_tile; i++)
        {
            CamFsSeek(fd, byte_len + (i_out < out_width - 1 ? i_out : out_width - 1) * 4, 0);
            i_out += tile_size;
            CamFsRead(fd, &apfldc_bin[cnt++], 4);
        }
        j_out += tile_size;
    }
    CamFsClose(fd);

    return MI_EPTZ_ERR_NONE;
}

void ldc_bin_header_set(MHAL_LDC_HEADER_T *apheader, void *apteptz)
{
    eptz_data *apteptz_data = apteptz;
    ldc_split_handle *pldc_data = &apteptz_data->ldc_splitData;
    eptz_image_data *psrc_img = &apteptz_data->src_img;
    eptz_image_data *pdst_img = &apteptz_data->dst_img;
    eptz_image_data *pout_table = &apteptz_data->out_table;
    unsigned int flip_mode = apteptz_data->out_tile.flip_mode;
    int view_index = apteptz_data->para.view_index;

    apheader->u32Id = view_index;
    apheader->u32NumRuns = pldc_data->tile_num;
    apheader->eImgFmt = pldc_data->var.IMAGE_FORMAT;
    if (pldc_data->var.reg_fb_mode == 0)
    {
        apheader->eOpMode = MHAL_LDC_OP_MODE_2048PIX;
    }
    else if (pldc_data->var.reg_fb_mode == 1)
    {
        apheader->eOpMode = MHAL_LDC_OP_MODE_1024PIX;
    }
    else if (pldc_data->var.reg_fb_mode == 2)
    {
        apheader->eOpMode = MHAL_LDC_OP_MODE_512PIX;
    }
    else if (pldc_data->var.reg_fb_mode == 3)
    {
        apheader->eOpMode = MHAL_LDC_OP_MODE_256PIX;
    }
    else if (pldc_data->var.reg_fb_mode == 4)
    {
        apheader->eOpMode = MHAL_LDC_OP_MODE_128PIX;
    }
    else
    {
        apheader->eOpMode = MHAL_LDC_OP_MODE_NUM;
    }
    apheader->eFlipMode = flip_mode;
    apheader->stLdcInImage.u16StartX = psrc_img->ulx_start;
    apheader->stLdcInImage.u16StartY = psrc_img->uly_start;
    apheader->stLdcInImage.u16Width = psrc_img->ulwidth;
    apheader->stLdcInImage.u16Height = psrc_img->ulheight;
    apheader->stLdcOutImage.u16StartX = pdst_img->ulx_start + pout_table->ulx_start;
    apheader->stLdcOutImage.u16StartY = pdst_img->uly_start + pout_table->uly_start;
    apheader->stLdcOutImage.u16Width = pout_table->ulwidth;
    apheader->stLdcOutImage.u16Height = pout_table->ulheight;
    apheader->stSclOutImage.u16StartX = pdst_img->ulx_start;
    apheader->stSclOutImage.u16StartY = pdst_img->uly_start;
    apheader->stSclOutImage.u16Width = pdst_img->ulwidth;
    apheader->stSclOutImage.u16Height = pdst_img->ulheight;
}

static short ldc_bin_delta_round(Q15 delta_Q15, int base)
{
    Q15 shift_Q15 = delta_Q15 << base;

    if (shift_Q15 < 0)
        shift_Q15 -= 0x4000;
    else
        shift_Q15 += 0x4000;

    return Q15toQn(shift_Q15);
}

void ldc_bin_DeltaYX_convert(MHAL_LDC_DELTA_TBL_ENTRY_T *aptDeltaTbl, void *apldc_split, Q15 *delta_mapx_Q15, Q15 *delta_mapy_Q15)
{
    ldc_split_handle *apldc_splitData = apldc_split;
    int i, j;
    int i_x_shift_table_ori_len;
    int j_dumpbank_width = 0;
    int oddcount = 0;
    int evencount = 0;
    int interval = 21;
    int st, ed;
    short *dumpbank;
    Q15 *pfdelta_mapx_Q15 = delta_mapx_Q15;
    Q15 *pfdelta_mapy_Q15 = delta_mapy_Q15;
    int DeltaX_base = apldc_splitData->var.DeltaX_base;
    int DeltaY_base = apldc_splitData->var.DeltaY_base;
    int X_SHIFTTABLEORI_LEN = apldc_splitData->var.X_SHIFTTABLEORI_LEN;
    int Y_SHIFTTABLEORI_LEN = apldc_splitData->var.Y_SHIFTTABLEORI_LEN;

    dumpbank = (short *)aptDeltaTbl;
    for (j = 0; j < Y_SHIFTTABLEORI_LEN; j++)
    {
        i_x_shift_table_ori_len = 0;
        if (j % 2 == 0)
        {
            evencount++;
            if (evencount == 1)
            {
                st = 0;
                ed = interval;
            }
            else
            {
                st = (evencount - 1) * interval;
                ed = evencount * interval;
            }
            for (i = st; i < ed; i++)
            {
                dumpbank[i * 8 + 6] = ldc_bin_delta_round(pfdelta_mapy_Q15[j_dumpbank_width + i_x_shift_table_ori_len], DeltaX_base);
                dumpbank[i * 8 + 7] = ldc_bin_delta_round(pfdelta_mapx_Q15[j_dumpbank_width + i_x_shift_table_ori_len], DeltaX_base);
                dumpbank[i * 8 + 4] = ldc_bin_delta_round(pfdelta_mapy_Q15[j_dumpbank_width + i_x_shift_table_ori_len + 1], DeltaY_base);
                dumpbank[i * 8 + 5] = ldc_bin_delta_round(pfdelta_mapx_Q15[j_dumpbank_width + i_x_shift_table_ori_len + 1], DeltaX_base);
                i_x_shift_table_ori_len += 2;
            }
        }
        else
        {
            oddcount++;
            if (oddcount == 1)
            {
                st = 0;
                ed = interval;
            }
            else
            {
                st = (evencount - 1) * interval;
                ed = oddcount * interval;
            }
            for (i = st; i < ed; i++)
            {
                dumpbank[i * 8 + 2] = ldc_bin_delta_round(pfdelta_mapy_Q15[j_dumpbank_width + i_x_shift_table_ori_len], DeltaY_base);
                dumpbank[i * 8 + 3] = ldc_bin_delta_round(pfdelta_mapx_Q15[j_dumpbank_width + i_x_shift_table_ori_len], DeltaY_base);
                dumpbank[i * 8 + 0] = ldc_bin_delta_round(pfdelta_mapy_Q15[j_dumpbank_width + i_x_shift_table_ori_len + 1], DeltaY_base);
                dumpbank[i * 8 + 1] = ldc_bin_delta_round(pfdelta_mapx_Q15[j_dumpbank_width + i_x_shift_table_ori_len + 1], DeltaY_base);
                i_x_shift_table_ori_len += 2;
            }
        }
        j_dumpbank_width += X_SHIFTTABLEORI_LEN;
    }
}

void ldc_bin_block_set(MHAL_LDC_BLK_CONFIG_T *aptblk, void *aptile, void *apldc_splitData)
{
    ldc_split_tile *ptile = aptile;
    ldc_split_handle *ldc_data = apldc_splitData;
    int STEPMODNUM = ldc_data->var.STEPMODNUM;
    int STEPMODNUM_H = ldc_data->var.STEPMODNUM_H;

    aptblk->stScale.u8XScale = ptile->scale_x > 0 ? (int)ptile->scale_x : 0;
    aptblk->stScale.u8YScale = ptile->scale_y > 0 ? (int)ptile->scale_y : 0;
    aptblk->stDeltaBase.u8DeltaBaseX = ldc_data->var.DeltaX_base;
    aptblk->stDeltaBase.u8DeltaBaseY = ldc_data->var.DeltaY_base;
    aptblk->stInBlock.u16StartX = ptile->bb.x;
    aptblk->stInBlock.u16StartY = ptile->bb.y;
    aptblk->stInBlock.u16Width = ptile->bb.w;
    aptblk->stInBlock.u16Height = ptile->bb.h;
    aptblk->stOutBlock.u16StartX = 0;
    aptblk->stOutBlock.u16StartY = 0;
    aptblk->stOutBlock.u16Width = (ptile->scale_tile.w - 1) * STEPMODNUM;
    aptblk->stOutBlock.u16Height = (ptile->scale_tile.h - 1) * STEPMODNUM_H;
    aptblk->stSclBlock.u16StartX = ptile->tile.x0 * STEPMODNUM;
    aptblk->stSclBlock.u16StartY = ptile->tile.y0 * STEPMODNUM_H;
    aptblk->stSclBlock.u16Width = (ptile->tile.w - 1) * STEPMODNUM;
    aptblk->stSclBlock.u16Height = (ptile->tile.h - 1) * STEPMODNUM_H;
    aptblk->bOutCropEn = ldc_data->var.ldc_outcrop_en;
    memcpy(aptblk->stPosXTbl, ptile->posi_mapx, sizeof(aptblk->stPosXTbl));
    memset(aptblk->stXPosTablePadding, 0xff, sizeof(aptblk->stXPosTablePadding));
    memcpy(aptblk->stPosYTbl, ptile->posi_mapy, sizeof(aptblk->stPosYTbl));
    ldc_bin_DeltaYX_convert(aptblk->stDeltaTbl, ldc_data, ptile->delta_mapx_Q15, ptile->delta_mapy_Q15);
    memset(aptblk->stMaskTbl, 0, sizeof(aptblk->stMaskTbl));
}

static void ldc_bin_blocks_set(ldc_bin_mi_cfg *aptldc_bin, eptz_data *pteptzData, int blk_num)
{
    int i;

    for (i = 0; i < blk_num; i++)
    {
        MHAL_LDC_BLK_CONFIG_T *ptblk = &aptldc_bin->stldc_bin.blk_config[i];

        ldc_bin_block_set(ptblk, &pteptzData->ldc_splitData.ptile[i], &pteptzData->ldc_splitData);
        ptblk->stSclBlock.u16StartY += pteptzData->out_table.uly_start;
        ptblk->stSclBlock.u16StartX += pteptzData->out_table.ulx_start;
    }
}

int ldc_bin_gen(ldc_bin_mi_cfg *aptldc_bin, void *apteptz_data)
{
    eptz_data *pteptzData = apteptz_data;
    int blk_num = pteptzData->ldc_splitData.tile_num;
    int bin_size = eptz_bin_size_calculate(blk_num);
    int err_state;

    err_state = ldc_bin_get_buffer_ptr(CamOsMemAlloc(bin_size), bin_size, blk_num, aptldc_bin);
    if (err_state != MI_EPTZ_ERR_NONE)
        return err_state;

    aptldc_bin->pstheader->mode = pteptzData->para.tconfig_para.ldc_mode;
    ldc_bin_header_set(aptldc_bin->stldc_bin.header, pteptzData);
    ldc_bin_blocks_set(aptldc_bin, pteptzData, blk_num);

    return MI_EPTZ_ERR_NONE;
}

int ldc_bin_gen_with_ptr(ldc_bin_mi_cfg *aptldc_bin, void *apteptz_data, void *pbin_buf, int bin_size)
{
    eptz_data *pteptzData = apteptz_data;
    int blk_num = pteptzData->ldc_splitData.tile_num;
    int err_state;

    err_state = ldc_bin_get_buffer_ptr(pbin_buf, bin_size, blk_num, aptldc_bin);
    if (err_state != MI_EPTZ_ERR_NONE)
        return err_state;

    aptldc_bin->pstheader->mode = pteptzData->para.tconfig_para.ldc_mode;
    ldc_bin_header_set(aptldc_bin->stldc_bin.header, pteptzData);
    ldc_bin_blocks_set(aptldc_bin, pteptzData, blk_num);

    return MI_EPTZ_ERR_NONE;
}

int ldc_bin_free(void **ppbin, int bin_num)
{
    int i;

    if (ppbin == NULL)
        return MI_EPTZ_ERR_MEM_FREE_FAIL;

    for (i = 0; i < bin_num; i++)
        CamOsMemRelease(ppbin[i]);

    return MI_EPTZ_ERR_NONE;
}
