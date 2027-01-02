/*
 * Tamper detection: the edges that stay for many pictures are the background. When a cell of the picture has lost
 * most of them, something covers the camera.
 */
#include <math.h>
#include "mi_mve.h"
#include "mi_od.h"
#include "mte_common.h"

#define VERSION 0x133c963
#define DISABLED_VERSION 0x133ce35

#define CELLS_MAX 9
#define SHARE_MAX 10
#define SHORT_PERIOD 0x80
#define HIST_BINS 256

struct od_profile_data
{
    char init_status[32];
    U32 working_buffer;
    char input_size[32];
    char window_size[32];
    U32 result;
};

struct od_cell
{
    U8 enable;
    S8 state;
    int visible;
    int background;
};

struct od
{
    MVE_HANDLE mve;
    int width;
    int height;

    MVE_IMAGE_S source;
    MVE_IMAGE_S scratch;
    MVE_IMAGE_S edges;
    MVE_IMAGE_S accumulator;
    MVE_IMAGE_S strong;
    MVE_IMAGE_S doubled;
    MVE_IMAGE_S background;
    MVE_IMAGE_S visible;
    MVE_MEM_INFO_S hist;
    U16 *average;

    int columns;
    int rows;
    struct od_cell cell[CELLS_MAX];
    int featureless;

    U32 frames;
    U32 accumulated;
    U8 learn;
    int counter;

    U8 tamper_share;
    U8 tamper_cells;
    U8 duration;
    U8 alpha;
    U16 period;
    U8 margin;
};

static struct profile profile;
static int profile_ready;
static enum mte_chip chip;

static const struct profile_attribute profile_attributes[] = {
    {10, "Init_status", offsetof(struct od_profile_data, init_status)},
    {1, "Working_buf", offsetof(struct od_profile_data, working_buffer)},
    {10, "Input_size", offsetof(struct od_profile_data, input_size)},
    {10, "Window_size", offsetof(struct od_profile_data, window_size)},
    {1, "Td_result", offsetof(struct od_profile_data, result)},
    {PROFILE_ATTRIBUTE_END},
};

static const struct profile_description profile_description = {"algorithm/TD", 0x1000, profile_attributes};

static struct od_profile_data *profile_data(void)
{
    return (struct od_profile_data *)profile.data;
}

static int allocate(struct od *od)
{
    struct
    {
        MVE_IMAGE_S *image;
        const char *name;
    } list[] = {
        {&od->source, "pstSrc"}, {&od->scratch, "dEdgeMask"}, {&od->edges, "dEdgeMaskDil"}, {NULL, NULL},
        {&od->accumulator, "dEdgeAccu"}, {&od->strong, "dStrongEdge"}, {&od->doubled, "dBgEdgeMask"},
        {&od->background, "dBgBinary"}, {&od->visible, "dFgAndBg"},
    };
    MI_RET ret;
    U32 i;

    for (i = 0; i < sizeof(list) / sizeof(list[0]); i++)
    {
        if (list[i].image)
            ret = MI_MVE_AllocateImage(od->mve, list[i].image, MVE_IMAGE_TYPE_U8C1, od->width, od->width, od->height, list[i].name, MVE_MEM_ALLOC_TYPE_PHYSICAL);
        else
            ret = MI_MVE_AllocateBuffer(od->mve, &od->hist, HIST_BINS * sizeof(U32), "dHistMaskDi", MVE_MEM_ALLOC_TYPE_PHYSICAL);
        if (ret)
            return -1;
    }
    memset(od->accumulator.pu8Addr[0], 0, od->width * od->height);
    od->average = calloc(od->width * od->height, sizeof(*od->average));
    return od->average ? 0 : -1;
}

static void release(struct od *od)
{
    MVE_IMAGE_S *images[] = {&od->source, &od->scratch, &od->edges, NULL, &od->accumulator, &od->strong, &od->doubled, &od->background, &od->visible};
    U32 i;

    for (i = 0; od->mve && i < sizeof(images) / sizeof(images[0]); i++)
        if (!images[i])
        {
            if (od->hist.pu8VirAddr)
                MI_MVE_FreeBuffer(od->mve, &od->hist);
        }
        else if (images[i]->pu8Addr[0])
            MI_MVE_FreeImage(od->mve, images[i]);
    if (od->mve)
        MI_MVE_Uninit(od->mve);
    free(od->average);
    free(od);
}

static int start(struct od *od)
{
    MVE_IMG_INFO info = {od->width, od->height};
    U32 size = od->width * od->height * 4 + 0x1a4 + od->columns * od->rows * 16;

    if (!mte_chip_ok(&chip, 0))
    {
        ALGO_WRN("****************** Warning!! IC version check wrong, disable TD Lib **********************0x%d \r\n", DISABLED_VERSION);
        if (profile_data())
            strcpy(profile_data()->init_status, "IC check error");
        return -1;
    }
    ALGO_MSG("IC version check pass, TD Library version %d \r\n", VERSION);
    if (!profile_ready)
        profile_ready = !profile_create(&profile, &profile_description);
    if (profile_data())
    {
        profile_data()->working_buffer = size;
        sprintf(profile_data()->input_size, "width = %d, height = %d", od->width, od->height);
    }

    od->mve = MI_MVE_Init(&info);
    if (!od->mve)
    {
        ALGO_ERR("[MVE] Could not create MVE handle\n");
        return -1;
    }
    if (!od->width || !od->height)
    {
        ALGO_ERR("Tamper_init WRONG!!!\n");
        if (profile_data())
            strcpy(profile_data()->init_status, "TD init error");
        return -1;
    }
    ALGO_MSG("td_handle->Tamper_working_buf=%p, length=%d\n", od, size);
    if (allocate(od))
        return -1;
    if (profile_data())
    {
        strcpy(profile_data()->init_status, "TD init success");
        sprintf(profile_data()->window_size, "w_div = %d, h_div = %d", od->columns, od->rows);
    }
    return 0;
}

OD_HANDLE MI_OD_Init(S32 inImgW, S32 inImgH, ODColor_e nClrType, ODWindow_e div)
{
    struct od *od;
    int i;

    if ((U32)div >= OD_WINDOW_MAX)
    {
        fprintf(stderr, "Unsupported Windows larger than 3x3\n");
        return NULL;
    }
    if (nClrType != OD_Y)
        return NULL;
    od = calloc(1, sizeof(*od));
    if (!od)
        return NULL;
    od->width = (U16)inImgW;
    od->height = (U16)inImgH;
    od->columns = od->rows = div + 1;
    od->learn = 1;
    od->tamper_share = 3;
    od->tamper_cells = 1;
    od->duration = 15;
    od->alpha = 2;
    od->period = 120;
    for (i = 0; i < od->columns * od->rows; i++)
        od->cell[i].enable = 1;
    if (start(od))
    {
        release(od);
        ALGO_ERR("[mi] Error of IvaTD_Init failed \n");
        return NULL;
    }
    if (od->width == 1)
        ALGO_WRN("Waring: end x is equal to or smaller than start x, reset to full size!!!\n");
    if (od->height == 1)
        ALGO_WRN("Waring: end y is equal to or smaller than start y, reset to full size!!!\n");
    return od;
}

void MI_OD_Uninit(OD_HANDLE odHandle)
{
    if (!odHandle)
        return;
    release(odHandle);
    profile_ready = 0;
    profile_destroy(&profile, &profile_description);
}

MI_RET MI_OD_SetAttr(OD_HANDLE odHandle, S32 thd_tamper, S32 tamper_blk_thd, S32 min_duration, S32 alpha, S32 M)
{
    struct od *od = odHandle;
    int cells;

    if (!od)
        return MI_OD_RET_INVALID_HANDLE;
    /* The period is kept in 16 bits; with 0 nothing is ever learned. */
    if (M <= 0 || M > 0xffff)
        return MI_OD_RET_INVALID_PARAMETER;
    cells = od->columns * od->rows;
    od->tamper_share = (U8)thd_tamper > SHARE_MAX ? SHARE_MAX : thd_tamper;
    od->tamper_cells = (U8)tamper_blk_thd > cells ? cells : tamper_blk_thd;
    od->duration = min_duration;
    od->alpha = (U8)alpha > SHARE_MAX ? SHARE_MAX : alpha;
    od->period = M;
    return MI_RET_SUCCESS;
}

static struct od_cell *find_cell(struct od *od, U8 column, U8 row)
{
    return column < od->columns && row < od->rows ? &od->cell[row * od->columns + column] : NULL;
}

/* A wrong cell is not reported. */
MI_RET MI_OD_SetWindowEnable(OD_HANDLE odHandle, S32 col, S32 row, S32 bEnable)
{
    struct od_cell *cell;

    if (!odHandle)
        return MI_OD_RET_INVALID_HANDLE;
    cell = find_cell(odHandle, col, row);
    if (!cell)
        return MI_RET_SUCCESS;
    if (!(U8)bEnable)
        memset(cell, 0, sizeof(*cell));
    cell->enable = bEnable;
    return MI_RET_SUCCESS;
}

MI_OD_WIN_STATE MI_OD_GetWindowResult(OD_HANDLE odHandle, S32 col, S32 row)
{
    const struct od_cell *cell;

    if (!odHandle)
        return MI_OD_WIN_STATE_FAIL;
    cell = find_cell(odHandle, col, row);
    if (!cell)
    {
        ALGO_ERR("ERROR, can't get parameter because of wrong index!!!\n");
        return MI_OD_WIN_STATE_FAIL;
    }
    return cell->state < 0 ? MI_OD_WIN_STATE_NO_FEATURE : cell->state;
}

MI_RET MI_OD_SetMotionSensitivity(OD_HANDLE odHandle, U8 level)
{
    struct od *od = odHandle;

    if (!od)
        return MI_OD_RET_INVALID_HANDLE;
    if (level > 100)
        return MI_OD_RET_INVALID_PARAMETER;
    od->margin = 10 - (int)ceilf(level / 10.0f);
    return MI_RET_SUCCESS;
}

/* The edges at the border of the picture do not count. */
static void clear_border(struct od *od, MVE_IMAGE_S *image)
{
    U8 *line = image->pu8Addr[0];
    int y;

    memset(line, 0, od->width);
    memset(line + (od->height - 1) * od->width, 0, od->width);
    for (y = 0; y < od->height; y++, line += od->width)
        line[0] = line[od->width - 1] = 0;
}

/* The sum of the pixels of one cell; the pixels are 0 or 1. */
static int count_pixels(struct od *od, const MVE_IMAGE_S *image, int column, int row)
{
    const U32 *hist = (const U32 *)od->hist.pu8VirAddr;
    int width = od->width / od->columns, height = od->height / od->rows, offset = row * height * od->width + column * width;
    MVE_IMAGE_S part = *image;
    U32 i, sum = 0;

    part.pu8Addr[0] += offset;
    part.pu32PhyAddr[0] = (U8 *)part.pu32PhyAddr[0] + offset;
    part.u16Width = width;
    part.u16Height = height;
    MI_MVE_Hist(od->mve, &part, &od->hist, 1);
    for (i = 1; i < HIST_BINS; i++)
        sum += i * hist[i];
    return sum;
}

/* A cell needs edges on 1 percent of its pixels. */
static int cell_minimum(const struct od *od)
{
    return (od->width / od->columns) * (od->height / od->rows) / 100;
}

static void count_background(struct od *od)
{
    int i;

    clear_border(od, &od->background);
    od->featureless = 0;
    for (i = 0; i < od->columns * od->rows; i++)
        if (od->cell[i].enable)
        {
            od->cell[i].background = count_pixels(od, &od->background, i % od->columns, i / od->columns);
            if (od->cell[i].background < cell_minimum(od))
            {
                od->cell[i].state = -1;
                od->featureless++;
            }
        }
}

static void threshold(struct od *od, MVE_IMAGE_S *source, MVE_IMAGE_S *out, U8 level)
{
    MVE_THRESH_CTRL_S ctrl = {.enMode = MVE_THRESH_MODE_BINARY, .u8LowThr = level, .u8MaxVal = 1};

    MI_MVE_Thresh(od->mve, source, out, &ctrl, 1);
}

/* The squares are summed from 32-bit products, which is too small when many pixels are bright. */
static U8 edge_level(const U32 *hist, int pixels)
{
    U64 sum = 0, squares = 0, mean, variance;
    U32 i;
    U8 deviation;

    for (i = 1; i < HIST_BINS; i++)
    {
        sum += i * hist[i];
        squares += i * i * hist[i];
    }
    mean = sum / pixels;
    variance = squares / pixels - mean * mean;
    deviation = (U32)sqrt((double)variance);
    return mean + (deviation < 5 ? 4 : deviation * 2);
}

static void find_edges(struct od *od, const U8 *picture)
{
    MVE_ORD_STAT_FILTER_CTRL_S brightest = {MVE_ORD_STAT_FILTER_MODE_MAX}, darkest = {MVE_ORD_STAT_FILTER_MODE_MIN};
    MVE_SUB_CTRL_S distance = {MVE_SUB_MODE_ABS};
    int y;

    memcpy(od->source.pu8Addr[0], picture, od->width * od->height);
    MI_MVE_OrdStatFilter(od->mve, &od->source, &od->scratch, &brightest, 1);
    MI_MVE_OrdStatFilter(od->mve, &od->source, &od->edges, &darkest, 1);
    MI_MVE_Sub(od->mve, &od->scratch, &od->edges, &od->edges, &distance, 1);

    /* The columns are cleared in the background and not in the edges. */
    memset(od->edges.pu8Addr[0], 0, od->width);
    memset(od->edges.pu8Addr[0] + (od->height - 1) * od->width, 0, od->width);
    for (y = 1; y < od->height - 1; y++)
        od->background.pu8Addr[0][y * od->width] = od->background.pu8Addr[0][(y + 1) * od->width - 1] = 0;

    MI_MVE_Hist(od->mve, &od->edges, &od->hist, 1);
    threshold(od, &od->edges, &od->edges, edge_level((const U32 *)od->hist.pu8VirAddr, od->width * od->height));
}

static void add_edges(struct od *od)
{
    MVE_ACC_CTRL_S add = {MVE_ACC_MODE_ADD};

    MI_MVE_Acc(od->mve, &od->accumulator, &od->edges, &add, 1);
    od->accumulated++;
}

/* The background has the edges that were there in more than half of the pictures. */
static void take_edges(struct od *od, U8 pictures)
{
    int i;

    for (i = 0; i < od->width * od->height; i++)
        od->doubled.pu8Addr[0][i] = od->strong.pu8Addr[0][i] * 2;
    threshold(od, &od->doubled, &od->background, pictures);
}

/* The same with 16 bits, for a long period. */
static void average_edges(struct od *od, int first)
{
    int keep = ((SHARE_MAX - od->alpha) << 8) / SHARE_MAX, add = (od->alpha << 8) / SHARE_MAX, x, y;
    U16 limit = SHORT_PERIOD * (first ? od->accumulated : od->period);

    for (y = 1; y < od->height - 1; y++)
        for (x = 1; x < od->width - 1; x++)
        {
            int i = y * od->width + x, count = od->accumulator.pu8Addr[0][i];

            od->average[i] = first ? count << 8 : (keep * od->average[i] >> 8) + count * add;
            od->background.pu8Addr[0][i] = od->average[i] > limit;
        }
}

static void clear_accumulator(struct od *od)
{
    memset(od->accumulator.pu8Addr[0], 0, od->width * od->height);
    od->accumulated = 0;
}

/* Makes the edges of the background wider, so that a small movement of the camera is not a change. */
static void widen_background(struct od *od)
{
    MVE_DILATE_CTRL_S square = {{0, 0, 0, 0, 0, 0, 255, 255, 255, 0, 0, 255, 255, 255, 0, 0, 255, 255, 255, 0, 0, 0, 0, 0, 0}};
    int i;

    for (i = 0; i < od->margin / 2; i++)
    {
        MI_MVE_Dilate(od->mve, &od->background, &od->scratch, &square, 1);
        MI_MVE_Dilate(od->mve, &od->scratch, &od->background, &square, 1);
    }
}

/* With a single cell the limit is 0, so learning starts again with every picture. */
static void learn_background(struct od *od)
{
    if (od->period < SHORT_PERIOD)
    {
        memcpy(od->strong.pu8Addr[0], od->accumulator.pu8Addr[0], od->width * od->height);
        take_edges(od, od->accumulated);
    }
    else
        average_edges(od, 1);
    count_background(od);

    if (od->featureless >= od->columns * od->rows * 2 / 3)
    {
        od->frames = 0;
        clear_accumulator(od);
    }
    if (od->accumulated == od->period)
    {
        clear_accumulator(od);
        widen_background(od);
    }
}

static void refresh_background(struct od *od)
{
    MVE_ADD_CTRL_S blend = {0x3333, 0xcccd};

    if (od->learn)
    {
        if (od->period < SHORT_PERIOD)
        {
            MI_MVE_Add(od->mve, &od->accumulator, &od->strong, &od->strong, &blend, 1);
            take_edges(od, od->period);
        }
        else
            average_edges(od, 0);
    }
    count_background(od);
    clear_accumulator(od);
    widen_background(od);
}

static int count_covered(struct od *od)
{
    int i, covered = 0;

    MI_MVE_And(od->mve, &od->background, &od->edges, &od->visible, 1);
    clear_border(od, &od->visible);
    for (i = 0; i < od->columns * od->rows; i++)
    {
        struct od_cell *cell = &od->cell[i];

        if (!cell->enable)
            continue;
        cell->visible = count_pixels(od, &od->visible, i % od->columns, i / od->columns);
        if (cell->background < cell_minimum(od))
            cell->state = -1;
        else
            cell->state = cell->visible < cell->background * od->tamper_share / 10;
        covered += cell->state > 0;
    }
    return covered;
}

static int judge(struct od *od, int covered)
{
    int alarm;

    od->counter += covered < od->tamper_cells && covered + od->featureless != od->columns * od->rows ? -1 : 1;
    if (od->counter < 0)
    {
        od->counter = 0;
        alarm = !od->duration;
    }
    else
    {
        if (od->counter > od->duration * 2)
            od->counter = od->duration * 2;
        alarm = od->counter >= od->duration;
    }
    od->learn = !alarm && !od->counter;
    if (profile_data() && (alarm || od->learn))
        profile_data()->result = alarm;
    return alarm;
}

S32 MI_OD_Run(OD_HANDLE odHandle, const U8 *yImage)
{
    struct od *od = odHandle;

    if (!od)
        return -1;
    od->frames++;
    find_edges(od, yImage);
    add_edges(od);
    if (od->frames <= od->period)
        learn_background(od);
    else if (od->accumulated == od->period)
        refresh_background(od);
    return judge(od, count_covered(od));
}
