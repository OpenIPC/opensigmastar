#include <stdio.h>
#include <string.h>
#include "eis_spliter.h"
#include "debug.h"
#include "ldc_split.h"
#include "mi_eptz_linux.h"

eis_split_node todoHead;
eis_split_node doneHead;

int clip_int(int value, int min, int max)
{
    if (value < min)
    {
        value = min;
    }
    if (value > max)
    {
        value = max;
    }
    return value;
}

double clip_double(double value, double min, double max)
{
    if (value < min)
    {
        value = min;
    }
    if (value > max)
    {
        value = max;
    }
    return value;
}

int up_align_double_to(double value, int align)
{
    int ret = 0;
    float value2;
    int ign_diff = 0;

    if (align < 0)
    {
        align = -align;
    }
    value2 = value;
    ret = value2 > (float)(int)value2 ? (int)value2 + 1 : (int)value2;
    if (value > 0.0)
    {
        ign_diff = (align - ret % align) % align;
    }
    else if (value < 0.0)
    {
        ign_diff = -ret % align;
    }
    else
    {
        ign_diff = 0;
    }
    ret += ign_diff;
    return ret;
}

int down_align_double_to(double value, int align)
{
    int ret = 0;
    float value2;
    int v8 = 0;

    if (align < 0)
    {
        align = -align;
    }
    value2 = value;
    ret = value2 < (float)(int)value2 ? (int)value2 - 1 : (int)value2;
    if (value > 0.0)
    {
        v8 = -ret % align;
    }
    else if (value < 0.0)
    {
        v8 = (-align - ret % align) % align;
    }
    else
    {
        v8 = 0;
    }
    ret += v8;
    return ret;
}

int generate_rectangle_box(int iMinX, int iMinY, int iMaxX, int iMaxY, eis_rect_box *pstBox)
{
    memset(pstBox, 0, 32);
    if (DEB_MSG_LEVL & 8)
    {
        printf("func: %s, iMinX: %d\n", __FUNCTION__, iMinX);
    }
    if (DEB_MSG_LEVL & 8)
    {
        printf("func: %s, iMaxX: %d\n", __FUNCTION__, iMaxX);
    }
    if (DEB_MSG_LEVL & 8)
    {
        printf("func: %s, iMinY: %d\n", __FUNCTION__, iMinY);
    }
    if (DEB_MSG_LEVL & 8)
    {
        printf("func: %s, iMaxY: %d\n", __FUNCTION__, iMaxY);
    }
    if (!pstBox || iMinX >= iMaxX || iMinY >= iMaxY)
    {
        if (DEB_MSG_LEVL & 1)
        {
            printf("func: %s, line: %d, invalid parameter.\n", __FUNCTION__, 126);
        }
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

int eis_evenly_split_tiles(eis_even_split_info *pstEvenSplitInfo, eis_split_cfg *pstCfg, int iBlockSize)
{
    int j;
    int i;
    int v24;
    int v28 = 512;
    int iMinBlockSize = pstCfg->iMinBlockSize;
    int iStartX = pstCfg->iStartX;
    int iStartY = pstCfg->iStartY;
    int iTableWidth = pstCfg->iTableWidth;
    int iTableHeight = pstCfg->iTableHeight;
    int iTableWidth_sum;
    int iTableHeight_sum;
    int iBlockSize_ratio;
    int max2;
    int max3;
    eis_split_tile *astTile;

    iBlockSize = clip_int(iBlockSize, pstCfg->iMinBlockSize, pstCfg->iMaxBlockSize);
    iBlockSize = up_align_double_to(iBlockSize, iMinBlockSize);
    iTableWidth_sum = (iTableWidth + iBlockSize - 1) / iBlockSize;
    iTableHeight_sum = (iTableHeight + iBlockSize - 1) / iBlockSize;
    if (iTableWidth_sum * iTableHeight_sum > 650)
    {
        if (DEB_MSG_LEVL & 1)
        {
            puts("Eis split tile error : too many tiles.");
        }
        v28 = 568;
        pstEvenSplitInfo->iSplitNum = iTableWidth_sum * iTableHeight_sum;
        return v28;
    }
    iBlockSize_ratio = iBlockSize / iMinBlockSize;
    max2 = pstCfg->pteptzData->ldc_splitData.var.TABLE_WIDTH_SUBSAMPLE;
    max3 = pstCfg->pteptzData->ldc_splitData.var.TABLE_HEIGHT_SUBSAMPLE;
    v24 = 0;
    for (i = 0; i < iTableHeight_sum; i++)
    {
        for (j = 0; j < iTableWidth_sum; j++)
        {
            astTile = &pstEvenSplitInfo->astTile[v24];
            astTile->stTile.astPoint[0].iX = j * iBlockSize_ratio + iStartX;
            astTile->stTile.astPoint[0].iY = i * iBlockSize_ratio + iStartY;
            astTile->stTile.astPoint[0].iX = clip_int(astTile->stTile.astPoint[0].iX, 0, max2);
            astTile->stTile.astPoint[0].iY = clip_int(astTile->stTile.astPoint[0].iY, 0, max3);
            astTile->stTile.astPoint[3].iX = astTile->stTile.astPoint[0].iX + iBlockSize_ratio + 1;
            astTile->stTile.astPoint[3].iY = astTile->stTile.astPoint[0].iY + iBlockSize_ratio + 1;
            astTile->stTile.astPoint[3].iX = clip_int(astTile->stTile.astPoint[3].iX, 0, max2);
            astTile->stTile.astPoint[3].iY = clip_int(astTile->stTile.astPoint[3].iY, 0, max3);
            generate_rectangle_box(astTile->stTile.astPoint[0].iX, astTile->stTile.astPoint[0].iY, astTile->stTile.astPoint[3].iX, astTile->stTile.astPoint[3].iY, &astTile->stTile);
            v24++;
        }
    }
    pstEvenSplitInfo->iSplitNum = v24;
    if (DEB_MSG_LEVL & 8)
    {
        printf("func: %s, pstEvenSplitInfo->iSplitNum: %d\n", __FUNCTION__, pstEvenSplitInfo->iSplitNum);
    }
    if (DEB_MSG_LEVL & 8)
    {
        printf("func: %s, iBlockNumY: %d\n", __FUNCTION__, iTableHeight_sum);
    }
    if (DEB_MSG_LEVL & 8)
    {
        printf("func: %s, iBlockNumX: %d\n", __FUNCTION__, iTableWidth_sum);
    }
    return MI_EPTZ_ERR_NONE;
}

int cal_bounding_box(eis_split_tile *pstTile, eis_split_cfg *pstCfg, int iIndex)
{
    ldc_split_bbox_func bbox_func;
    ldc_split_yshift_func yshift_func;
    int bboxH_max;
    int tileH_max;
    int v24;
    ldc_split_handle *ldc_split_data = &pstCfg->pteptzData->ldc_splitData;
    eis_split_tile *tile = pstTile;
    eis_rect_box *stBoundingBox = &pstTile->stBoundingBox;
    Q15 *mapx_Q15;
    Q15 *mapy_Q15;
    int v56;
    int v60;
    int w_mul;
    int connect_type;
    int x;
    int y;
    int x_sum;
    int y_sum;
    ldc_split_tile_out ile;
    ldc_split_bb buf_136;
    unsigned char buf_137;

    bbox_func = ldc_get_split_bbox_func(ldc_split_data->var.split_mode);
    yshift_func = ldc_get_split_yshift_func(ldc_split_data->var.split_mode);
    mapx_Q15 = pstCfg->pteptzData->mapx_Q15;
    mapy_Q15 = pstCfg->pteptzData->mapy_Q15;
    ldc_split_crop(tile->stTile.astPoint[0].iX, tile->stTile.astPoint[2].iX - 1, tile->stTile.astPoint[0].iY, tile->stTile.astPoint[1].iY - 1, &ile);
    bbox_func(ldc_split_data, mapx_Q15, mapy_Q15, &ile, &buf_136);
    v56 = yshift_func(ldc_split_data, mapx_Q15, mapy_Q15, &ile, &buf_136, &buf_137);
    v60 = ldc_split_data->var.OUT_LIMIT_WIDTH;
    w_mul = ile.w * ldc_split_data->var.STEPMODNUM;
    bboxH_max = 200;
    tileH_max = 200;
    connect_type = ldc_split_data->var.connect_type;
    if (ldc_split_data->var.connect_type == 2)
    {
        bboxH_max = ldc_split_data->var.bboxH_max;
        tileH_max = ldc_split_data->var.tileH_max;
    }
    v24 = 0;
    if (connect_type == 2)
    {
        v24 = ((buf_136.w + 31) & -32) * v56 > 32704 || buf_136.h >= 4096 || tileH_max < ile.h * ldc_split_data->var.STEPMODNUM || v56 > bboxH_max || ile.w >= 320 || w_mul >= v60;
    }
    else
    {
        v24 = ((buf_136.w + 31) & -32) * v56 > 32704 || buf_136.h >= 4096 || ile.w >= 320 || w_mul >= v60 || v60 < ile.h * ldc_split_data->var.STEPMODNUM || (buf_137 == 1 && ((buf_136.w + 31) & -32) * buf_136.h > 32704);
    }
    if (v24)
    {
        return -1;
    }
    x = buf_136.x;
    y = buf_136.y;
    x_sum = buf_136.x + buf_136.w;
    y_sum = buf_136.y + buf_136.h;
    if (!buf_137)
    {
        pstTile->iMaxYShift = v56;
    }
    else
    {
        pstTile->iMaxYShift = buf_136.h;
    }
    generate_rectangle_box(x, y, x_sum, y_sum, stBoundingBox);
    return 0;
}

void eis_evenly_split_method(eis_even_split_info *pstEvenSplitInfo, eis_split_cfg *pstCfg)
{
    int i;
    int ret = 512;
    int iSplitNum = 0;
    int iMaxBlockSize = pstCfg->iMaxBlockSize;
    eis_even_split_info *evenSplitInfo = pstEvenSplitInfo;

    if (iMaxBlockSize < pstCfg->iMinBlockSize)
    {
        iMaxBlockSize = pstCfg->iMinBlockSize;
    }
    while (iMaxBlockSize >= pstCfg->iMinBlockSize)
    {
        ret = eis_evenly_split_tiles(evenSplitInfo, pstCfg, iMaxBlockSize);
        if (ret != 512)
        {
            break;
        }
        iSplitNum = evenSplitInfo->iSplitNum;
        for (i = 0; i < iSplitNum; i++)
        {
            if (cal_bounding_box(&evenSplitInfo->astTile[i], pstCfg, i) == -1)
            {
                break;
            }
        }
        if (i < iSplitNum)
        {
            iMaxBlockSize = iMaxBlockSize / 2;
            continue;
        }
        if (DEB_MSG_LEVL & 8)
        {
            printf("Tile number is: %d, block size is: %d\n", iSplitNum, iMaxBlockSize);
        }
        break;
    }
}

int single_point_perspective_transform(eis_point *pstPoint, double *pdOut, double *pdMatrix, int iUnused)
{
    double v12;
    double v20;
    double v28;

    v12 = *pdMatrix * pstPoint->iX + pdMatrix[1] * pstPoint->iY + pdMatrix[2];
    v20 = pdMatrix[3] * pstPoint->iX + pdMatrix[4] * pstPoint->iY + pdMatrix[5];
    v28 = pdMatrix[6] * pstPoint->iX + pdMatrix[7] * pstPoint->iY + pdMatrix[8];
    if (v28 == 0.0)
    {
        if (DEB_MSG_LEVL & 1)
        {
            printf("func:%s, line:%d, v is zero.\n", __FUNCTION__, 376);
        }
        return -1;
    }
    v12 = v12 / v28;
    v20 = v20 / v28;
    *pdOut = v12;
    pdOut[1] = v20;
    return 0;
}

void init_eis_split_cfg(eis_split_cfg *pstCfg)
{
    eptz_data *pteptz_data = pstCfg->pteptzData;

    pstCfg->iInHeight = pteptz_data->para.tconfig_para.in_height;
    pstCfg->iInWidth = pteptz_data->para.tconfig_para.in_width;
    pstCfg->iTableHeight = (pstCfg->pteptzData->out_tile.out_height_tile - 1) * pstCfg->pteptzData->out_tile.tile_size;
    pstCfg->iTableWidth = (pstCfg->pteptzData->out_tile.out_width_tile - 1) * pstCfg->pteptzData->out_tile.tile_size;
    pstCfg->iMinBlockSize = pteptz_data->para.tconfig_para.grid_size;
    pstCfg->iMaxBlockSize = 2048;
    pstCfg->iStartX = 0;
    pstCfg->iStartY = 0;
}

void result_statistic_info(eis_even_split_info *pstEvenSplitInfo, eis_split_cfg *pstCfg, int iUnused, eis_split_statistic *pstStatistic)
{
    int i;
    int v20 = 0;
    int v12 = 0;
    int v24 = 0;
    int v16 = 0;
    eis_even_split_info *evenSplitInfo = pstEvenSplitInfo;
    int iSplitNum = evenSplitInfo->iSplitNum;
    int v36;
    int v40;
    int v44;
    int v48;

    for (i = 0; i < iSplitNum; i++)
    {
        v36 = evenSplitInfo->astTile[i].stBoundingBox.astPoint[3].iX - evenSplitInfo->astTile[i].stBoundingBox.astPoint[1].iX;
        v40 = evenSplitInfo->astTile[i].stBoundingBox.astPoint[3].iY - evenSplitInfo->astTile[i].stBoundingBox.astPoint[2].iY;
        v44 = evenSplitInfo->astTile[i].stTile.astPoint[3].iX - evenSplitInfo->astTile[i].stTile.astPoint[1].iX;
        v48 = evenSplitInfo->astTile[i].stTile.astPoint[3].iY - evenSplitInfo->astTile[i].stTile.astPoint[2].iY;
        v24 = v44 * v48;
        v20 = v36 * v40;
        v12 += v20;
        v16 += v24;
    }
    pstStatistic->iSplitNum = iSplitNum;
    pstStatistic->iTileNum = iSplitNum;
    pstStatistic->iTableArea = pstCfg->iTableWidth * pstCfg->iTableHeight;
    pstStatistic->iInArea = pstCfg->iInWidth * pstCfg->iInHeight;
    pstStatistic->iTileArea = v16;
    pstStatistic->iBoundingBoxArea = v12;
    pstStatistic->dCoverRatio = (double)pstStatistic->iBoundingBoxArea / (double)pstStatistic->iInArea;
}

int ldc_split_bbox(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, int HW_LIMIT_Y_SHIFT, int VERTICAL_SECTION, ldc_split_tile *aptile)
{
    ldc_split_bbox_func bbox_func;
    ldc_split_yshift_func yshift_func;
    int j;
    int v20;
    int v24;
    int j___2;
    int j__;
    unsigned char buf_133 = 0;
    ldc_split_bb buf_152;
    ldc_split_tile_out ile2;
    unsigned char ret = 0;
    int v44 = 0;
    int v48 = 0;
    int v52 = 0;
    int v56 = 0;
    int v60 = 0;
    int v64 = 0;
    int v68 = VERTICAL_SECTION;
    int v72 = 0;
    int i = 0;
    ldc_split_handle *split_data = aptldc_split_data;
    ldc_split_tile *ile = aptile;
    int i_start;
    int j___;
    int j_start2;
    int j_end2;
    int v108;
    int v112;
    int j_;
    int j___2_;
    int j_start;
    int j_end;
    int v132;

    bbox_func = ldc_get_split_bbox_func(split_data->var.split_mode);
    yshift_func = ldc_get_split_yshift_func(split_data->var.split_mode);
    v56 = split_data->var.TABLE_WIDTH_SUBSAMPLE;
    v60 = split_data->var.TABLE_HEIGHT_SUBSAMPLE;
    v64 = split_data->var.STEPMODNUM;
    i_start = 0;
    j___ = 0;
    j_start2 = 0;
    j_end2 = 0;
    v44 = split_data->var.HW_LIMIT_WIDTH;
    v48 = split_data->var.OUT_LIMIT_WIDTH;
    v20 = 0;
    v108 = 0;
    v24 = v60 - 1;
    j___2 = 0;
    v72 = (v60 - 1) / v68;
    for (i = 0; i < v68; i++)
    {
        v112 = v72 * (i + 1);
        v108 = v112 - v72;
        v24 = v112;
        j___2 = 0;
        if (i == v68 - 1)
        {
            v24 = v60 - 1;
        }
        for (j = 1; j < v56; j++)
        {
            j_ = j;
            j___2_ = j___2;
            j__ = j_;
            j_start = v108;
            j_end = v24;
            ldc_split_crop(j___2_, j__, j_start, j_end, &ile2);
            bbox_func(split_data, disp_mapx_Q15, disp_mapy_Q15, &ile2, &buf_152);
            v52 = yshift_func(split_data, disp_mapx_Q15, disp_mapy_Q15, &ile2, &buf_152, &buf_133);
            v132 = v64 * (j__ - j___2_);
            if (v44 < buf_152.w || v52 > HW_LIMIT_Y_SHIFT || v132 >= v48 || j_ == v56 - 1 || (buf_133 == 1 && HW_LIMIT_Y_SHIFT < buf_152.h))
            {
                if (j_ == v56 - 1)
                {
                    if (v44 < buf_152.w || v52 > HW_LIMIT_Y_SHIFT || v132 >= v48 || (buf_133 == 1 && HW_LIMIT_Y_SHIFT < buf_152.h))
                    {
                        j__--;
                        j--;
                    }
                    else
                    {
                        j__ = v56 - 1;
                    }
                }
                else
                {
                    j__--;
                    j--;
                }
                j___2 = j__;
                j___ = j__;
                i_start = j___2_;
                j_start2 = j_start;
                j_end2 = j_end;
                if (i_start == j___ || i_start > j___)
                {
                    ret = 1;
                    return ret;
                }
                ldc_split_crop(i_start, j___, j_start2, j_end2, &ile2);
                bbox_func(split_data, disp_mapx_Q15, disp_mapy_Q15, &ile2, &buf_152);
                v52 = yshift_func(split_data, disp_mapx_Q15, disp_mapy_Q15, &ile2, &buf_152, &buf_133);
                v132 = v64 * (j___ - i_start);
                if (v44 < buf_152.w || v52 > HW_LIMIT_Y_SHIFT || v132 >= v48 || (buf_133 == 1 && HW_LIMIT_Y_SHIFT < buf_152.h))
                {
                    ret = 1;
                    return ret;
                }
                ile[v20].tile.x0 = i_start;
                ile[v20].tile.y0 = j_start2;
                ile[v20].tile.x1 = j___;
                ile[v20].tile.y1 = j_end2;
                ile[v20].tile.w = ile[v20].tile.x1 - ile[v20].tile.x0 + 1;
                ile[v20].tile.h = ile[v20].tile.y1 - ile[v20].tile.y0 + 1;
                ile[v20].bb = buf_152;
                ile[v20].max_y_shift = v52;
                v20++;
                if (v20 > 649)
                {
                    if (DEB_MSG_LEVL & 1)
                    {
                        puts("Over max tile number");
                    }
                    ret = 2;
                    return ret;
                }
            }
        }
    }
    split_data->tile_num = v20;
    return ret;
}
