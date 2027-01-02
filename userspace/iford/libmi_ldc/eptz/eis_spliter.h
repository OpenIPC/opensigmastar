#ifndef _EIS_SPLITER_H_
#define _EIS_SPLITER_H_

#include "eptz.h"

#define EIS_SPLIT_MAX_TILE 1024

struct _eis_point
{
    int iX;
    int iY;
};

typedef struct _eis_point eis_point;

struct _eis_rect_box
{
    eis_point astPoint[4];
};

typedef struct _eis_rect_box eis_rect_box;

struct _eis_split_tile
{
    eis_rect_box stTile;
    eis_rect_box stBoundingBox;
    int iMaxYShift;
};

typedef struct _eis_split_tile eis_split_tile;

struct _eis_split_node
{
    eis_split_tile stTile;
    struct _eis_split_node *pstPrev;
    struct _eis_split_node *pstNext;
};

typedef struct _eis_split_node eis_split_node;

struct _eis_even_split_info
{
    eis_split_tile astTile[EIS_SPLIT_MAX_TILE];
    int iSplitNum;
};

typedef struct _eis_even_split_info eis_even_split_info;

struct _eis_split_cfg
{
    int iStartX;
    int iStartY;
    int iInWidth;
    int iInHeight;
    int iTableWidth;
    int iTableHeight;
    int iMinBlockSize;
    int iMaxBlockSize;
    eptz_data *pteptzData;
};

typedef struct _eis_split_cfg eis_split_cfg;

struct _eis_split_statistic
{
    int iTileNum;
    int iSplitNum;
    int iTileArea;
    int iBoundingBoxArea;
    double dCoverRatio;
    int iInArea;
    int iTableArea;
};

typedef struct _eis_split_statistic eis_split_statistic;

extern eis_split_node todoHead;

extern eis_split_node doneHead;

int clip_int(int value, int min, int max);

double clip_double(double value, double min, double max);

int up_align_double_to(double value, int align);

int down_align_double_to(double value, int align);

int generate_rectangle_box(int iMinX, int iMinY, int iMaxX, int iMaxY, eis_rect_box *pstBox);

int eis_evenly_split_tiles(eis_even_split_info *pstEvenSplitInfo, eis_split_cfg *pstCfg, int iBlockSize);

int cal_bounding_box(eis_split_tile *pstTile, eis_split_cfg *pstCfg, int iIndex);

void eis_evenly_split_method(eis_even_split_info *pstEvenSplitInfo, eis_split_cfg *pstCfg);

int single_point_perspective_transform(eis_point *pstPoint, double *pdOut, double *pdMatrix, int iUnused);

void init_eis_split_cfg(eis_split_cfg *pstCfg);

void result_statistic_info(eis_even_split_info *pstEvenSplitInfo, eis_split_cfg *pstCfg, int iUnused, eis_split_statistic *pstStatistic);

int ldc_split_bbox(ldc_split_handle *aptldc_split_data, Q15 *disp_mapx_Q15, Q15 *disp_mapy_Q15, int HW_LIMIT_Y_SHIFT, int VERTICAL_SECTION, ldc_split_tile *aptile);

#endif
