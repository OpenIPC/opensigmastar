#include <string.h>
#include "eis_spliter.h"
#include "debug.h"

eis_split_node todoHead = {0};
eis_split_node doneHead = {0};

int clip_int(int value, int min, int max)
{
    if (value < min)
        value = min;
    if (value >= max)
        value = max;

    return value;
}

double clip_double(double value, double min, double max)
{
    if (value < min)
        value = min;

    return value < max ? value : max;
}

int up_align_double_to(double value, int align)
{
    float fvalue = value;
    int ivalue = (int)fvalue;

    if (align < 0)
        align = -align;
    if (fvalue > (float)ivalue)
        ivalue++;
    if (value > 0)
        return ivalue + (align - ivalue % align) % align;
    if (value < 0)
        return ivalue - ivalue % align;

    return ivalue;
}

int down_align_double_to(double value, int align)
{
    float fvalue = value;
    int ivalue = (int)fvalue;

    if (align < 0)
        align = -align;
    if (fvalue < (float)ivalue)
        ivalue--;
    if (value > 0)
        return ivalue - ivalue % align;
    if (value < 0)
        return ivalue + (-align - ivalue % align) % align;

    return ivalue;
}

int generate_rectangle_box(int iMinX, int iMinY, int iMaxX, int iMaxY, eis_rect_box *pstBox)
{
    memset(pstBox, 0, sizeof(eis_rect_box));
    EPTZ_PRINT(DEB_LEVEL_EIS, "func: %s, iMinX: %d\n", __FUNCTION__, iMinX);
    EPTZ_PRINT(DEB_LEVEL_EIS, "func: %s, iMaxX: %d\n", __FUNCTION__, iMaxX);
    EPTZ_PRINT(DEB_LEVEL_EIS, "func: %s, iMinY: %d\n", __FUNCTION__, iMinY);
    EPTZ_PRINT(DEB_LEVEL_EIS, "func: %s, iMaxY: %d\n", __FUNCTION__, iMaxY);

    if (iMinY >= iMaxY || iMinX >= iMaxX)
    {
        EPTZ_ERR("func: %s, line: %d, invalid parameter.\n", __FUNCTION__, 126);
        return -1;
    }

    pstBox->astPoint[0].iX = iMinX;
    pstBox->astPoint[0].iY = iMinY;
    pstBox->astPoint[1].iX = iMinX;
    pstBox->astPoint[1].iY = iMaxY;
    pstBox->astPoint[2].iX = iMaxX;
    pstBox->astPoint[2].iY = iMinY;
    pstBox->astPoint[3].iX = iMaxX;
    pstBox->astPoint[3].iY = iMaxY;

    return 0;
}

void eis_evenly_split_tiles(eis_even_split_info *pstEvenSplitInfo, eis_split_cfg *pstCfg, int iBlockSize)
{
    ldc_split_var *ptvar = &pstCfg->pteptzData->ldc_splitData.var;
    int iMaxX = ptvar->TABLE_WIDTH_SUBSAMPLE;
    int iMaxY = ptvar->TABLE_HEIGHT_SUBSAMPLE;
    int iBlockNumX, iBlockNumY, iStep;
    int iPosX, iPosY;
    int i, j;
    int iSplitNum = 0;

    if (iBlockSize < pstCfg->iMinBlockSize)
        iBlockSize = pstCfg->iMinBlockSize;
    if (iBlockSize >= pstCfg->iMaxBlockSize)
        iBlockSize = pstCfg->iMaxBlockSize;
    iBlockSize = up_align_double_to(iBlockSize, pstCfg->iMinBlockSize);
    iBlockNumY = (pstCfg->iTableHeight + iBlockSize - 1) / iBlockSize;
    iBlockNumX = (pstCfg->iTableWidth + iBlockSize - 1) / iBlockSize;
    iStep = iBlockSize / pstCfg->iMinBlockSize;

    iPosY = pstCfg->iStartY;
    for (j = 0; j < iBlockNumY; j++)
    {
        iPosX = pstCfg->iStartX;
        for (i = 0; i < iBlockNumX; i++)
        {
            eis_split_tile *pstTile = &pstEvenSplitInfo->astTile[iSplitNum++];
            int iMinX = clip_int(iPosX, 0, iMaxX);
            int iMinY = clip_int(iPosY, 0, iMaxY);
            int iEndX = clip_int(iMinX + iStep + 1, 0, iMaxX);
            int iEndY = clip_int(iMinY + iStep + 1, 0, iMaxY);

            generate_rectangle_box(iMinX, iMinY, iEndX, clip_int(iEndY, 0, iMaxY), &pstTile->stTile);
            iPosX += iStep;
        }
        iPosY += iStep;
    }

    pstEvenSplitInfo->iSplitNum = iSplitNum;
    EPTZ_PRINT(DEB_LEVEL_EIS, "func: %s, pstEvenSplitInfo->iSplitNum: %d\n", __FUNCTION__, pstEvenSplitInfo->iSplitNum);
    EPTZ_PRINT(DEB_LEVEL_EIS, "func: %s, iBlockNumY: %d\n", __FUNCTION__, iBlockNumY);
    EPTZ_PRINT(DEB_LEVEL_EIS, "func: %s, iBlockNumX: %d\n", __FUNCTION__, iBlockNumX);
}

int cal_bounding_box(eis_split_tile *pstTile, eis_split_cfg *pstCfg)
{
    eptz_data *pteptzData = pstCfg->pteptzData;
    ldc_split_handle *ldc_data = &pteptzData->ldc_splitData;
    Q15 *mapx_Q15 = pteptzData->mapx_Q15;
    Q15 *mapy_Q15 = pteptzData->mapy_Q15;
    ldc_split_tile_out tile;
    ldc_split_bb bb;
    int max_y_shift;
    int inv_y_direction_f;
    int HW_LIMIT_Y_SHIFT;

    ldc_split_crop(pstTile->stTile.astPoint[0].iX, pstTile->stTile.astPoint[2].iX - 1, pstTile->stTile.astPoint[0].iY,
                   pstTile->stTile.astPoint[1].iY - 1, &tile);
    ldc_split_bounding_box(ldc_data, mapx_Q15, mapy_Q15, &tile, &bb);
    max_y_shift = ldc_split_yshift(ldc_data, mapx_Q15, mapy_Q15, &tile, &bb);
    inv_y_direction_f = ldc_split_inv_y_direction_check(ldc_data, mapy_Q15, ldc_data->var.TABLE_WIDTH_SUBSAMPLE, &tile);
    HW_LIMIT_Y_SHIFT = ldc_data->var.reg_in_buf_deep - 1;

    if (bb.w > ldc_data->var.HW_LIMIT_WIDTH || max_y_shift > HW_LIMIT_Y_SHIFT
        || ldc_data->var.STEPMODNUM * tile.w >= ldc_data->var.OUT_LIMIT_WIDTH)
        return -1;

    if (inv_y_direction_f == 1)
    {
        if (bb.h > HW_LIMIT_Y_SHIFT)
            return -1;
        max_y_shift = bb.h;
    }
    else if (inv_y_direction_f != 0)
    {
        max_y_shift = bb.h;
    }
    pstTile->iMaxYShift = max_y_shift;
    generate_rectangle_box(bb.x, bb.y, bb.w + bb.x, bb.h + bb.y, &pstTile->stBoundingBox);

    return 0;
}

void eis_evenly_split_method(eis_even_split_info *pstEvenSplitInfo, eis_split_cfg *pstCfg)
{
    int iBlockSize = pstCfg->iMinBlockSize < pstCfg->iMaxBlockSize ? pstCfg->iMaxBlockSize : pstCfg->iMinBlockSize;
    int i;

    while (iBlockSize >= pstCfg->iMinBlockSize)
    {
        eis_evenly_split_tiles(pstEvenSplitInfo, pstCfg, iBlockSize);
        for (i = 0; i < pstEvenSplitInfo->iSplitNum; i++)
        {
            if (cal_bounding_box(&pstEvenSplitInfo->astTile[i], pstCfg) == -1)
                break;
        }
        if (i >= pstEvenSplitInfo->iSplitNum)
        {
            EPTZ_PRINT(DEB_LEVEL_EIS, "Tile number is: %d, block size is: %d\n", pstEvenSplitInfo->iSplitNum, iBlockSize);
            return;
        }
        iBlockSize /= 2;
    }
}

int single_point_perspective_transform(eis_point *pstPoint, double *pdOut, double *pdMatrix, int iUnused)
{
    double x = pstPoint->iX;
    double y = pstPoint->iY;
    double w = y * pdMatrix[7] + x * pdMatrix[6] + pdMatrix[8];

    if (w == 0)
    {
        EPTZ_ERR("func:%s, line:%d, v is zero.\n", __FUNCTION__, 316);
        return -1;
    }

    pdOut[0] = (y * pdMatrix[1] + x * pdMatrix[0] + pdMatrix[2]) / w;
    pdOut[1] = (y * pdMatrix[4] + x * pdMatrix[3] + pdMatrix[5]) / w;

    return 0;
}

void init_eis_split_cfg(eis_split_cfg *pstCfg)
{
    eptz_data *pteptzData = pstCfg->pteptzData;

    pstCfg->iInWidth = pteptzData->para.tconfig_para.in_width;
    pstCfg->iInHeight = pteptzData->para.tconfig_para.in_height;
    pstCfg->iTableWidth = (pteptzData->out_tile.out_width_tile - 1) * pteptzData->out_tile.tile_size;
    pstCfg->iTableHeight = (pteptzData->out_tile.out_height_tile - 1) * pteptzData->out_tile.tile_size;
    pstCfg->iStartX = 0;
    pstCfg->iStartY = 0;
    pstCfg->iMinBlockSize = pteptzData->para.tconfig_para.grid_size;
    pstCfg->iMaxBlockSize = 0x800;
}

void result_statistic_info(eis_even_split_info *pstEvenSplitInfo, eis_split_cfg *pstCfg, int iUnused, eis_split_statistic *pstStatistic)
{
    int iTileArea = 0;
    int iBoundingBoxArea = 0;
    int iSplitNum = pstEvenSplitInfo->iSplitNum;
    int i;

    for (i = 0; i < iSplitNum; i++)
    {
        eis_split_tile *pstTile = &pstEvenSplitInfo->astTile[i];

        iBoundingBoxArea += (pstTile->stBoundingBox.astPoint[3].iY - pstTile->stBoundingBox.astPoint[2].iY)
                            * (pstTile->stBoundingBox.astPoint[3].iX - pstTile->stBoundingBox.astPoint[1].iX);
        iTileArea += (pstTile->stTile.astPoint[3].iY - pstTile->stTile.astPoint[2].iY)
                     * (pstTile->stTile.astPoint[3].iX - pstTile->stTile.astPoint[1].iX);
    }

    pstStatistic->iTileNum = iSplitNum;
    pstStatistic->iSplitNum = iSplitNum;
    pstStatistic->iTileArea = iTileArea;
    pstStatistic->iBoundingBoxArea = iBoundingBoxArea;
    pstStatistic->iInArea = pstCfg->iInWidth * pstCfg->iInHeight;
    pstStatistic->iTableArea = pstCfg->iTableWidth * pstCfg->iTableHeight;
    pstStatistic->dCoverRatio = (double)iBoundingBoxArea / (double)pstStatistic->iInArea;
}

int ldc_split_bbox(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, int HW_LIMIT_Y_SHIFT, int VERTICAL_SECTION, ldc_split_tile *aptile)
{
    ldc_split_handle *ldc_data = aptldc_split_data;
    int grid_x_size = ldc_data->var.STEPMODNUM;
    int table_height_grid = ldc_data->var.TABLE_HEIGHT_SUBSAMPLE;
    int HW_LIMIT_WIDTH = ldc_data->var.HW_LIMIT_WIDTH;
    int OUT_LIMIT_WIDTH = ldc_data->var.OUT_LIMIT_WIDTH;
    int table_width_grid = ldc_data->var.TABLE_WIDTH_SUBSAMPLE;
    int vertical_section;
    int y_str = 0, y_end, y_next;
    int i_start, i_end, i_last;
    int k = 0;
    int max_y_shift;
    int inv_y_direction_f;
    ldc_split_tile_out tile;
    ldc_split_bb bb;

    for (vertical_section = 0; vertical_section < VERTICAL_SECTION; vertical_section++)
    {
        y_next = (table_height_grid - 1) / VERTICAL_SECTION + y_str;
        y_end = vertical_section == VERTICAL_SECTION - 1 ? table_height_grid - 1 : y_next;
        if (table_width_grid > 1)
        {
            i_start = 0;
            i_end = 1;
            while (1)
            {
                ldc_split_crop(i_start, i_end, y_str, y_end, &tile);
                ldc_split_bounding_box(ldc_data, disp_mapx_Q15, disp_mapy_Q15, &tile, &bb);
                max_y_shift = ldc_split_yshift(ldc_data, disp_mapx_Q15, disp_mapy_Q15, &tile, &bb);
                inv_y_direction_f = ldc_split_inv_y_direction_check(ldc_data, disp_mapy_Q15, table_width_grid, &tile);
                if (bb.w > HW_LIMIT_WIDTH || grid_x_size * (i_end - i_start) >= OUT_LIMIT_WIDTH || max_y_shift > HW_LIMIT_Y_SHIFT)
                {
                    i_last = i_end - 1;
                }
                else if (i_end == table_width_grid - 1)
                {
                    i_last = i_end;
                    if (inv_y_direction_f == 1 && bb.h > HW_LIMIT_Y_SHIFT)
                        i_last = i_end - 1;
                }
                else if (inv_y_direction_f == 1 && bb.h > HW_LIMIT_Y_SHIFT)
                {
                    i_last = i_end - 1;
                }
                else
                {
                    i_end++;
                    if (i_end < table_width_grid)
                        continue;
                    break;
                }

                if (i_start >= i_last)
                    return 1;
                ldc_split_crop(i_start, i_last, y_str, y_end, &tile);
                ldc_split_bounding_box(ldc_data, disp_mapx_Q15, disp_mapy_Q15, &tile, &bb);
                max_y_shift = ldc_split_yshift(ldc_data, disp_mapx_Q15, disp_mapy_Q15, &tile, &bb);
                inv_y_direction_f = ldc_split_inv_y_direction_check(ldc_data, disp_mapy_Q15, table_width_grid, &tile);
                if (bb.w > HW_LIMIT_WIDTH || max_y_shift > HW_LIMIT_Y_SHIFT || OUT_LIMIT_WIDTH <= grid_x_size * (i_last - i_start)
                    || (inv_y_direction_f == 1 && bb.h > HW_LIMIT_Y_SHIFT))
                    return 1;

                aptile[k].tile.x0 = i_start;
                aptile[k].tile.y0 = y_str;
                aptile[k].tile.x1 = i_last;
                aptile[k].tile.y1 = y_end;
                aptile[k].tile.w = i_last - i_start + 1;
                aptile[k].tile.h = y_end - y_str + 1;
                aptile[k].bb = bb;
                aptile[k].max_y_shift = max_y_shift;
                k++;
                if (k > LDC_SPLIT_MAX_TILE - 1)
                {
                    EPTZ_ERR("Over max tile number\n");
                    return 2;
                }
                i_end = i_last + 1;
                i_start = i_last;
                if (i_end >= table_width_grid)
                    break;
            }
        }
        y_str = y_next;
    }
    ldc_data->tile_num = k;

    return 0;
}
