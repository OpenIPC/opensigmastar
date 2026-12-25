#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "buffer.h"
#include "eptz.h"

#define LDC_BIN_ALIGN(x) (((x) + 3) & ~3)
#define LDC_BIN_SPARE    16
#define LDC_BIN_ROUND(x) (((x) >= 0) ? ((x) + 0x4000) : ((x) - 0x4000))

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
    int buf_size = 0;

    buf_size += LDC_BIN_ALIGN(sizeof(MHAL_MI_LDC_BIN_header_T));
    buf_size += LDC_BIN_ALIGN(sizeof(MHAL_LDC_HEADER_T));
    buf_size += LDC_BIN_ALIGN(sizeof(MHAL_LDC_BLK_CONFIG_T) * blk_num);

    return buf_size;
}

int ldc_bin_write_eptz(unsigned char *aptldc_bin, int bin_len, int tilt, int rot, float zoom, int out_r, file_path_data *aptpath, int ldc_mode)
{
    int err_state = MI_EPTZ_ERR_NONE;
    static int frm_indx = 0;
    char *ldc_bin_path = aptpath->ldc_bin_path;
    char *folder_path = aptpath->out_folder_path;
    FILE *pFile;
    int written;

    if (folder_path[0] == '\0')
    {
        printf("ERROR: can't open out ldc bin\n");
        return MI_EPTZ_ERR_LDC_BIN_OUT_WRITE;
    }
    if (ldc_mode == LDC_MODE_STITCH || ldc_mode == LDC_MODE_ST_STITCH)
    {
        sprintf(ldc_bin_path, "%s/out_i%d.bin", folder_path, frm_indx);
    }
    else
    {
        sprintf(ldc_bin_path, "%s/out_i%d_t%d_r%d_z%4.2f_rot%d.bin", folder_path, frm_indx, tilt, rot, zoom, out_r);
    }
    pFile = fopen(ldc_bin_path, "wb");
    if (pFile == NULL)
    {
        printf("ERROR: can't open out ldc bin\n");
        return MI_EPTZ_ERR_LDC_BIN_OUT_WRITE;
    }
    written = fwrite(aptldc_bin, 1, bin_len, pFile) == (size_t)bin_len;
    written &= fclose(pFile) == 0;
    if (!written)
    {
        printf("ERROR: can't write out ldc bin, ldc_bin_path = %s\n", ldc_bin_path);
        return MI_EPTZ_ERR_LDC_BIN_OUT_WRITE;
    }
    frm_indx++;

    return err_state;
}

int ldc_bin_write(unsigned char *aptldc_bin, int bin_len, char *ldc_bin_path)
{
    int err_state = MI_EPTZ_ERR_NONE;
    FILE *pFile;
    int written;

    pFile = fopen(ldc_bin_path, "wb");
    if (pFile == NULL)
    {
        printf("ERROR: can't open out ldc bin\n");
        return MI_EPTZ_ERR_LDC_BIN_OUT_WRITE;
    }
    written = fwrite(aptldc_bin, 1, bin_len, pFile) == (size_t)bin_len;
    written &= fclose(pFile) == 0;
    if (!written)
    {
        printf("ERROR: can't write out ldc bin, ldc_bin_path = %s\n", ldc_bin_path);
        return MI_EPTZ_ERR_LDC_BIN_OUT_WRITE;
    }

    return err_state;
}

int ldc_bin_read(unsigned char *aptldc_bin, int bin_len, char *ldc_bin_path)
{
    int err_state = MI_EPTZ_ERR_NONE;
    FILE *pFile;

    pFile = fopen(ldc_bin_path, "rb");
    if (pFile == NULL)
    {
        printf("ERROR: can't open ldc bin\n");
        return MI_EPTZ_ERR_LDC_BIN_READ;
    }
    fread(aptldc_bin, 1, bin_len, pFile);
    fclose(pFile);

    return err_state;
}

int ldc_bin_read_downsample(float *apfldc_bin, char *ldc_bin_path, void *apterpData)
{
    int err_state = MI_EPTZ_ERR_NONE;
    FILE *pFile;
    int i, j, i_out, j_out;
    eptz_data *pterpData = (eptz_data *)apterpData;
    int out_width_tile = pterpData->out_tile.out_width_tile;
    int out_height_tile = pterpData->out_tile.out_height_tile;
    int out_width = pterpData->out_table.ulwidth;
    int out_height = pterpData->out_table.ulheight;
    int tile_size = pterpData->out_tile.tile_size;
    int byte_len;
    int cnt = 0;

    pFile = fopen(ldc_bin_path, "rb");
    if (pFile == NULL)
    {
        printf("ERROR: can't open ldc bin\n");
        return MI_EPTZ_ERR_LDC_BIN_READ;
    }
    for (j = 0; j < out_height_tile; j++)
    {
        j_out = (j * tile_size >= out_height - 1) ? out_height - 1 : j * tile_size;
        byte_len = j_out * out_width * sizeof(float);
        fseek(pFile, byte_len, SEEK_SET);
        for (i = 0; i < out_width_tile; i++)
        {
            i_out = (i * tile_size >= out_width - 1) ? out_width - 1 : i * tile_size;
            fseek(pFile, byte_len + i_out * sizeof(float), SEEK_SET);
            fread(&apfldc_bin[cnt], sizeof(float), 1, pFile);
            cnt++;
        }
    }
    fclose(pFile);

    return err_state;
}

void ldc_bin_header_set(MHAL_LDC_HEADER_T *apheader, eptz_data *apteptz_data)
{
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

void ldc_bin_DeltaYX_convert(MHAL_LDC_DELTA_TBL_ENTRY_T *aptDeltaTbl, ldc_split_handle *apldc_splitData, Q15 *delta_mapx_Q15, Q15 *delta_mapy_Q15)
{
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
    int DeltaTbl_len = X_SHIFTTABLEORI_LEN * Y_SHIFTTABLEORI_LEN * sizeof(MHAL_LDC_DELTA_TBL_ENTRY_T);

    dumpbank = (short *)malloc(DeltaTbl_len);
    if (dumpbank == NULL)
    {
        printf("ERROR: can't allocate memory\n");
        memset(aptDeltaTbl, 0, DeltaTbl_len);
        return;
    }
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
                dumpbank[i * 8 + 6] = Q15toQn(LDC_BIN_ROUND(pfdelta_mapy_Q15[j_dumpbank_width + i_x_shift_table_ori_len] << DeltaX_base));
                dumpbank[i * 8 + 7] = Q15toQn(LDC_BIN_ROUND(pfdelta_mapx_Q15[j_dumpbank_width + i_x_shift_table_ori_len] << DeltaX_base));
                dumpbank[i * 8 + 4] = Q15toQn(LDC_BIN_ROUND(pfdelta_mapy_Q15[j_dumpbank_width + i_x_shift_table_ori_len + 1] << DeltaY_base));
                dumpbank[i * 8 + 5] = Q15toQn(LDC_BIN_ROUND(pfdelta_mapx_Q15[j_dumpbank_width + i_x_shift_table_ori_len + 1] << DeltaX_base));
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
                dumpbank[i * 8 + 2] = Q15toQn(LDC_BIN_ROUND(pfdelta_mapy_Q15[j_dumpbank_width + i_x_shift_table_ori_len] << DeltaY_base));
                dumpbank[i * 8 + 3] = Q15toQn(LDC_BIN_ROUND(pfdelta_mapx_Q15[j_dumpbank_width + i_x_shift_table_ori_len] << DeltaY_base));
                dumpbank[i * 8 + 0] = Q15toQn(LDC_BIN_ROUND(pfdelta_mapy_Q15[j_dumpbank_width + i_x_shift_table_ori_len + 1] << DeltaY_base));
                dumpbank[i * 8 + 1] = Q15toQn(LDC_BIN_ROUND(pfdelta_mapx_Q15[j_dumpbank_width + i_x_shift_table_ori_len + 1] << DeltaY_base));
                i_x_shift_table_ori_len += 2;
            }
        }
        j_dumpbank_width += X_SHIFTTABLEORI_LEN;
    }
    memcpy(aptDeltaTbl, dumpbank, DeltaTbl_len);
    free(dumpbank);
}

void ldc_bin_block_set(MHAL_LDC_BLK_CONFIG_T *aptblk_config, ldc_split_tile *aptile, ldc_split_handle *apldc_splitData)
{
    int STEPMODNUM = apldc_splitData->var.STEPMODNUM;

    aptblk_config->stInBlock.u16StartX = aptile->bb.x;
    aptblk_config->stInBlock.u16StartY = aptile->bb.y;
    aptblk_config->stInBlock.u16Width = aptile->bb.w;
    aptblk_config->stInBlock.u16Height = aptile->bb.h;
    aptblk_config->stOutBlock.u16StartX = 0;
    aptblk_config->stOutBlock.u16StartY = 0;
    aptblk_config->stOutBlock.u16Width = (aptile->scale_tile.w - 1) * STEPMODNUM;
    aptblk_config->stOutBlock.u16Height = (aptile->scale_tile.h - 1) * STEPMODNUM;
    aptblk_config->stSclBlock.u16StartX = aptile->tile.x0 * STEPMODNUM;
    aptblk_config->stSclBlock.u16StartY = aptile->tile.y0 * STEPMODNUM;
    aptblk_config->stSclBlock.u16Width = (aptile->tile.w - 1) * STEPMODNUM;
    aptblk_config->stSclBlock.u16Height = (aptile->tile.h - 1) * STEPMODNUM;
    aptblk_config->stScale.u8XScale = aptile->scale_x;
    aptblk_config->stScale.u8YScale = aptile->scale_y;
    aptblk_config->stDeltaBase.u8DeltaBaseX = apldc_splitData->var.DeltaX_base;
    aptblk_config->stDeltaBase.u8DeltaBaseY = apldc_splitData->var.DeltaY_base;
    aptblk_config->bOutCropEn = apldc_splitData->var.ldc_outcrop_en;
    memcpy(aptblk_config->stPosXTbl, aptile->posi_mapx, sizeof(aptblk_config->stPosXTbl));
    memset(aptblk_config->stXPosTablePadding, 0xFF, sizeof(aptblk_config->stXPosTablePadding));
    memcpy(aptblk_config->stPosYTbl, aptile->posi_mapy, sizeof(aptblk_config->stPosYTbl));
    ldc_bin_DeltaYX_convert(aptblk_config->stDeltaTbl, apldc_splitData, aptile->delta_mapx_Q15, aptile->delta_mapy_Q15);
    memset(aptblk_config->stMaskTbl, 0, sizeof(aptblk_config->stMaskTbl));
}

int ldc_bin_gen(ldc_bin_mi_cfg *aptldc_bin, void *apteptz_data)
{
    int i;
    int ldc_block_num;
    MHAL_LDC_BLK_CONFIG_T *ptblk_config;
    ldc_split_tile *ptile;
    ldc_split_handle *pldc_splitData;
    int working_buf_len;
    int bin_len;
    unsigned char *pWorkingBuffer;
    int err_state;
    eptz_data *teptz_data = (eptz_data *)apteptz_data;

    pldc_splitData = &teptz_data->ldc_splitData;
    ldc_block_num = pldc_splitData->tile_num;
    working_buf_len = ldc_bin_get_buffer_info(ldc_block_num);
    pWorkingBuffer = (unsigned char *)malloc(working_buf_len + LDC_BIN_SPARE);
    if (pWorkingBuffer == NULL)
    {
        return MI_EPTZ_ERR_OUT_OF_MEMORY_BIN;
    }
    bin_len = sizeof(MHAL_MI_LDC_BIN_header_T) + sizeof(MHAL_LDC_HEADER_T) + ldc_block_num * sizeof(MHAL_LDC_BLK_CONFIG_T);
    memset(pWorkingBuffer + bin_len, 0, working_buf_len + LDC_BIN_SPARE - bin_len);
    err_state = ldc_bin_get_buffer_ptr(pWorkingBuffer, working_buf_len, ldc_block_num, aptldc_bin);
    if (err_state != MI_EPTZ_ERR_NONE)
    {
        return err_state;
    }
    aptldc_bin->pstheader->mode = (unsigned short)teptz_data->para.ptconfig_para->ldc_mode;
    ldc_bin_header_set(aptldc_bin->stldc_bin.header, teptz_data);
    for (i = 0; i < ldc_block_num; i++)
    {
        ptblk_config = &aptldc_bin->stldc_bin.blk_config[i];
        ptile = &pldc_splitData->ptile[i];
        ldc_bin_block_set(ptblk_config, ptile, pldc_splitData);
        ptblk_config->stSclBlock.u16StartX += teptz_data->out_table.ulx_start;
        ptblk_config->stSclBlock.u16StartY += teptz_data->out_table.uly_start;
    }

    return err_state;
}
