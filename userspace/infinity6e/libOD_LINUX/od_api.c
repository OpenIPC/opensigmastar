#include <stdlib.h>
#include <string.h>

#include "od_internal.h"

uint32_t MI_OD_GetLibVersion(void)
{
    return OD_VERSION;
}

OD_HANDLE MI_OD_Init(MI_OD_static_param_t *static_param, MI_OD_param_t *param)
{
    struct od_object *od;

    (void)param; /* as SigmaStar: only MI_OD_SetAttr sets them */
    if (!static_param)
        return NULL;
    if (static_param->div < OD_WINDOW_1X1 || static_param->div > OD_WINDOW_3X3)
    {
        ALGO_ERR("Unsupported Windows larger than 3x3");
        return NULL;
    }
    if (static_param->nClrType != OD_Y)
        return NULL;

    od = od_create(static_param, static_param->div + 1);
    if (!od)
    {
        ALGO_ERR("[mi] Init failed ");
        return NULL;
    }
    od_set_window(od, static_param->roi_od.pnt[0].x, static_param->roi_od.pnt[0].y, static_param->roi_od.pnt[2].x,
                  static_param->roi_od.pnt[2].y);
    return od;
}

void MI_OD_Uninit(OD_HANDLE odHandle)
{
    if (odHandle)
        od_destroy(odHandle);
}

int32_t MI_OD_Run(OD_HANDLE odHandle, const MI_OD_IMG_t *yImage)
{
    if (!odHandle || !yImage || !yImage->pu8VirAddr)
        return -1;
    return od_run(odHandle, (uintptr_t)yImage->pu32PhyAddr, yImage->pu8VirAddr);
}

/* a negative value counts as the largest */
static int limit(uint32_t value, int top)
{
    return value > (uint32_t)top ? top : (int)value;
}

MI_OD_RET MI_OD_SetAttr(OD_HANDLE odHandle, MI_OD_param_t *param)
{
    struct od_object *od = odHandle;
    int               blocks;

    if (!od)
        return MI_OD_RET_INVALID_HANDLE;
    if (!param)
        return MI_OD_RET_INVALID_PARAMETER;
    blocks            = od->grid_width * od->grid_height;
    od->tamper_thd    = limit(param->thd_tamper, 10);
    od->tamper_blocks = limit(param->tamper_blk_thd, blocks);
    od->duration      = limit(param->min_duration, 255);
    return MI_OD_RET_SUCCESS;
}

MI_OD_RET MI_OD_GetAttr(OD_HANDLE odHandle, MI_OD_param_t *param)
{
    const struct od_object *od = odHandle;

    if (!od)
        return MI_OD_RET_INVALID_HANDLE;
    if (!param)
        return MI_OD_RET_INVALID_PARAMETER;
    param->thd_tamper     = od->tamper_thd;
    param->tamper_blk_thd = od->tamper_blocks;
    param->min_duration   = od->duration;
    return MI_OD_RET_SUCCESS;
}

MI_OD_WIN_STATE MI_OD_GetWindowResult(OD_HANDLE odHandle, uint8_t col, uint8_t row)
{
    const struct od_object *od = odHandle;

    if (!od)
        return MI_OD_RET_INVALID_HANDLE;
    if (col >= od->grid_width || row >= od->grid_height)
    {
        ALGO_ERR("ERROR, can't get parameter because of wrong index!!!");
        return MI_OD_WIN_STATE_FAIL;
    }
    switch (od->block[row * od->grid_width + col].state)
    {
        case OD_BLOCK_NO_FEATURE:
            return MI_OD_WIN_STATE_NO_FEATURE;
        case OD_BLOCK_COVERED:
            return MI_OD_WIN_STATE_TAMPER;
        default:
            return MI_OD_WIN_STATE_NON_TAMPER;
    }
}

MI_OD_RET MI_OD_GetDetectWindowSize(OD_HANDLE odHandle, uint16_t *st_x, uint16_t *st_y, uint16_t *div_w,
                                    uint16_t *div_h)
{
    const struct od_object *od = odHandle;

    if (!od)
        return MI_OD_RET_INVALID_HANDLE;
    if (!st_x || !st_y || !div_w || !div_h)
        return MI_OD_RET_INVALID_PARAMETER;
    *st_x  = od->window_x;
    *st_y  = od->window_y;
    *div_w = od->block_width;
    *div_h = od->block_height;
    return MI_OD_RET_SUCCESS;
}
