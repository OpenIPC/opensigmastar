#include "md.h"

#define VERSION 0x133c842
#define DISABLED_VERSION 0x133cd14

#define COLUMNS_MAX 44
#define ROWS_MAX 36
#define CELL_MIN 8
#define GRAY 1
#define ALIGN4(size) (((size) + 3) & ~3u)

struct md md = {.regions = 1};

static struct profile profile;
static int profile_ready;
static enum mte_chip chip;

/* May be set before MI_MD_Init(). */
static U32 frame_time;

static const struct profile_attribute profile_attributes[] = {
    {10, "Init_status", offsetof(struct md_profile_data, init_status)},
    {1, "Working_buf", offsetof(struct md_profile_data, working_buffer)},
    {10, "Input_size", offsetof(struct md_profile_data, input_size)},
    {1, "Region_size", offsetof(struct md_profile_data, regions)},
    {10, "Window_size", offsetof(struct md_profile_data, window_size)},
    {1, "Md_result", offsetof(struct md_profile_data, result)},
    {PROFILE_ATTRIBUTE_END},
};

static const struct profile_description profile_description = {"algorithm/MD", 0x1000, profile_attributes};

static const MDParamsIn_t default_params = {1, 2, 100, 70, 1000};

static struct md_profile_data *profile_data(void)
{
    return (struct md_profile_data *)profile.data;
}

U32 MI_MD_GetLibVersion(void)
{
    return VERSION;
}

/* The memory needed for the cells and for the model of the whole picture. */
static U32 memory_size(int width, int height, U8 color, int columns, int rows)
{
    if (columns > COLUMNS_MAX)
    {
        columns = COLUMNS_MAX;
        ALGO_WRN("Width division can't over %d, force to %d\n", COLUMNS_MAX, COLUMNS_MAX);
    }
    if (rows > ROWS_MAX)
    {
        rows = ROWS_MAX;
        ALGO_WRN("Height division can't over %d, force to %d\n", ROWS_MAX, ROWS_MAX);
    }
    if (color != GRAY)
        return 0;
    return width * height * MD_MODES * sizeof(struct md_mode) + columns * rows * (sizeof(struct md_limits) + sizeof(MDParamsOut_t)) +
           ALIGN4(columns * rows * sizeof(MDParamsIn_t));
}

static void *take(struct md_memory *memory, U32 size)
{
    U8 *data = memory->data + memory->used;

    if (memory == &md.memory)
        ALGO_DBG("Call %s, size = %d , now used %d\n", memory->name, size, memory->used);
    else
        ALGO_ERR("Call %s, size = %d , now used %d\n", memory->name, size, memory->used);
    memory->used = ALIGN4(memory->used + size);
    if (memory->used <= memory->size)
        return data;
    ALGO_ERR("Error!  %s exceed working buffer size now!!! \n", memory->name);
    return NULL;
}

static int start(U32 size, int width, int height, U8 color)
{
    if (!mte_chip_ok(&chip, 1))
    {
        ALGO_WRN("****************** Warning!! IC version check wrong, disable MD Lib **********************0x%d \r\n", DISABLED_VERSION);
        return -1;
    }
    ALGO_MSG("IC version check pass, MD Lib ver %d \r\n", VERSION);
    if (!profile_ready)
    {
        ALGO_DBG("Seperated profile path: %s, %s\n", "algorithm", "MD");
        profile_ready = !profile_create(&profile, &profile_description);
    }
    if (profile_data())
    {
        profile_data()->working_buffer = size;
        sprintf(profile_data()->input_size, "width = %d, height = %d", width, height);
    }
    if (!width || !height || color != GRAY)
    {
        ALGO_ERR("MD_init WRONG!!!\n");
        if (profile_data())
            strcpy(profile_data()->init_status, "MD init error");
        return -1;
    }

    memset(&md, 0, sizeof(md));
    md.width = width;
    md.height = height;
    md.regions = 1;
    md.memory.name = "MD_malloc";
    md.region_memory.name = "MD_region_malloc";
    md.memory.size = size;
    md.memory.data = calloc(1, size);
    if (!md.memory.data)
        return -1;
    ALGO_DBG("MD_working_buf=0x%x, length=%d\n", (U32)md.memory.data, size);
    md.ready = 1;
    if (profile_data())
        strcpy(profile_data()->init_status, "MD init success");
    return 0;
}

MD_HANDLE MI_MD_Init(U16 width, U16 height, U8 color, U8 w_div, U8 h_div)
{
    U32 size;

    if (md.ready)
    {
        ALGO_ERR("[mi] Can not be initialized twice.\n");
        return NULL;
    }
    size = memory_size(width, height, color, w_div, h_div);
    if (start(size, width, height, color))
    {
        ALGO_ERR("[mi] MD initialize failed \n");
        return NULL;
    }
    return &md;
}

void MI_MD_Uninit(MD_HANDLE handle)
{
    if (!md.ready || handle != &md)
    {
        ALGO_ERR("[mi] The handle is inconsistent.\n");
        return;
    }
    ALGO_DBG("[mi] mdHandle=%p\n", handle);
    profile_ready = 0;
    profile_destroy(&profile, &profile_description);
    md_sad_free();
    free(md.memory.data);
    free(md.region_memory.data);
    memset(&md, 0, sizeof(md));
    md.regions = 1;
}

/* With several regions every region has one cell. */
static int cells_of_regions(U8 *column, U8 *row)
{
    if (md.regions > 1)
        *column = *row = 0;
    return md.regions;
}

static U32 clamp(U32 value, U32 low, U32 high)
{
    return value < low ? low : value > high ? high : value;
}

static void set_cell(struct md_region *region, int cell, const MDParamsIn_t *wanted)
{
    MDParamsIn_t *params = &region->params[cell];
    struct md_limits *limits = &region->limits[cell];
    int pixels = region->width * region->height;

    if (wanted->enable != params->enable && md.frames)
    {
        memset(region->model, 0, pixels * region->columns * region->rows * MD_MODES * sizeof(struct md_mode));
        md.frames = 0;
    }
    *params = *wanted;
    if (params->size_perct_thd_min > 99)
        params->size_perct_thd_min = 99;
    if (params->size_perct_thd_max <= params->size_perct_thd_min)
        params->size_perct_thd_max = params->size_perct_thd_min + 1;
    else if (params->size_perct_thd_max > 100)
        params->size_perct_thd_max = 100;
    /* From here on a small value is a high sensitivity. */
    if (params->sensitivity > 100)
        params->sensitivity = 5;
    else if (params->sensitivity < 10)
        params->sensitivity = 50;
    else
        params->sensitivity = (100 - params->sensitivity) / 2 + 5;
    params->learn_rate = clamp(params->learn_rate, 1000, 30000);

    limits->threshold = params->sensitivity * params->sensitivity / 100.0 * 256;
    limits->min_pixels = pixels * params->size_perct_thd_min / 100;
    limits->max_pixels = pixels * params->size_perct_thd_max / 100;
    md.last_mean_time = 0;
}

static MI_RET set_params(U8 column, U8 row, const MDParamsIn_t *param, int step)
{
    int count = cells_of_regions(&column, &row), i;

    for (i = 0; i < count; i++, param += step)
    {
        struct md_region *region = &md.region[i];

        if (!region->ready)
        {
            ALGO_ERR("Please set detect window of region %d first!!!\n", i);
            return MI_MD_RET_REGION_INIT_ERROR;
        }
        if (!param)
        {
            ALGO_ERR("Parameter is null!!!\n");
            return MI_MD_RET_INVALID_PARAMETER;
        }
        if (column >= region->columns)
            ALGO_ERR("ERROR, region %d can't set params because of wrong width index(%d), max width index(%d)!!!\n", i, column, region->columns - 1);
        if (row >= region->rows)
            ALGO_ERR("ERROR, region %d can't set params because of wrong height index(%d), max height index(%d)!!!\n", i, row, region->rows - 1);
        if (column >= region->columns || row >= region->rows)
            return MI_MD_RET_INVALID_PARAMETER;
        set_cell(region, row * region->columns + column, param);
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_MD_SetWindowParamsIn(U8 w_num, U8 h_num, const MDParamsIn_t *param)
{
    return set_params(w_num, h_num, param, 1);
}

static int find_cell(const struct md_region *region, int column, int row, const char *action)
{
    if (column >= region->columns)
        ALGO_ERR("ERROR, can't %s params because of wrong width index(%d), max width index(%d)!!!\n", action, column, region->columns - 1);
    if (row >= region->rows)
        ALGO_ERR("ERROR, can't %s params because of wrong height index(%d), max height index(%d)!!!\n", action, row, region->rows - 1);
    return column < region->columns && row < region->rows ? row * region->columns + column : -1;
}

/* The sensitivity comes back in the scale of the user, but not always as the value that was set. */
MI_RET MI_MD_GetWindowParamsIn(U8 w_num, U8 h_num, MDParamsIn_t *param)
{
    int count = cells_of_regions(&w_num, &h_num), i, cell;

    for (i = 0; i < count; i++, param++)
    {
        cell = find_cell(&md.region[i], w_num, h_num, "get");
        if (cell < 0)
            return MI_MD_RET_INVALID_PARAMETER;
        *param = md.region[i].params[cell];
        param->enable &= 1;
        param->sensitivity = 110 - param->sensitivity * 2;
    }
    return MI_RET_SUCCESS;
}

MI_RET MI_MD_GetWindowParamsOut(U8 w_num, U8 h_num, MDParamsOut_t *param)
{
    int count = cells_of_regions(&w_num, &h_num), i, cell;

    for (i = 0; i < count; i++, param++)
    {
        if (!md.region[i].ready)
        {
            ALGO_ERR("Please set region%d detect window first!!!\n", i);
            return MI_MD_RET_REGION_INIT_ERROR;
        }
        cell = find_cell(&md.region[i], w_num, h_num, "set");
        if (cell < 0)
            return MI_MD_RET_INVALID_PARAMETER;
        *param = md.region[i].results[cell];
    }
    return MI_RET_SUCCESS;
}

static int cells_of_side(int length, int cells, int max, const char *side, const char *name)
{
    if (cells > max)
        cells = max;
    if (cells && length / cells >= CELL_MIN)
        return cells;
    cells = (length / CELL_MIN) & 0xff;
    ALGO_WRN("Because %s_div make each division of %s less than %d, %s division force to %d\n", side, name, CELL_MIN, name, cells);
    return cells ? cells : 1;
}

/* The part of the picture from "first" to "last", divided into cells; the whole side when there is no such part. */
static void set_side(U16 first, U16 last, int length, int cells, char axis, U16 *start, U16 *size)
{
    if (first < last)
    {
        *start = first;
        *size = (last - first + 1) / cells;
        return;
    }
    ALGO_WRN("Waring: end %c is equal to or smaller than start %c, reset to full size!!!\n", axis, axis);
    *start = 0;
    *size = length / cells;
}

static int outside_picture(const struct md_region *region)
{
    int right = region->x + region->width * region->columns, bottom = region->y + region->height * region->rows;

    return right && bottom && (bottom - 1) * md.width + right > md.width * md.height;
}

static int take_cells(struct md_region *region, struct md_memory *memory)
{
    int cells = region->columns * region->rows;

    region->params = take(memory, cells * sizeof(*region->params));
    region->limits = take(memory, cells * sizeof(*region->limits));
    region->results = take(memory, cells * sizeof(*region->results));
    return region->params && region->limits && region->results ? 0 : -1;
}

static int take_model(struct md_region *region, struct md_memory *memory)
{
    U32 size = region->columns * region->rows * region->width * region->height * MD_MODES * sizeof(struct md_mode);

    region->model = take(memory, size);
    if (!region->model)
        return -1;
    memset(region->model, 0, size);
    memset(region->results, 0, region->columns * region->rows * sizeof(*region->results));
    region->ready = 1;
    return 0;
}

/* A second window is put behind the first in the memory; when that is full, it starts again at the beginning. */
static void make_room(const struct md_region *region)
{
    int cells = region->columns * region->rows;
    U32 size = ALIGN4(cells * sizeof(MDParamsIn_t)) + cells * (sizeof(struct md_limits) + sizeof(MDParamsOut_t)) +
               ALIGN4(cells * region->width * region->height * MD_MODES * sizeof(struct md_mode));

    if (md.memory.used + size > md.memory.size)
        md.memory.used = 0;
}

static MI_RET set_window(U16 lt_x, U16 lt_y, U16 rb_x, U16 rb_y, int columns, int rows)
{
    struct md_region *region = &md.region[0];
    int column, row;

    region->ready = 0;
    region->columns = columns = cells_of_side(md.width, columns, COLUMNS_MAX, "w", "width");
    region->rows = rows = cells_of_side(md.height, rows, ROWS_MAX, "h", "height");
    if (profile_data())
        sprintf(profile_data()->window_size, "w_div = %d, h_div = %d", columns, rows);
    set_side(lt_x, rb_x, md.width, columns, 'x', &region->x, &region->width);
    set_side(lt_y, rb_y, md.height, rows, 'y', &region->y, &region->height);
    if (outside_picture(region))
        return MI_MD_RET_INVALID_PARAMETER;
    make_room(region);
    if (take_cells(region, &md.memory) || take_model(region, &md.memory))
        return MI_MD_RET_MALLOC_ERROR;
    md.frames = 0;
    for (row = 0; row < rows; row++)
        for (column = 0; column < columns; column++)
            set_params(column, row, &default_params, 0);
    return MI_RET_SUCCESS;
}

static MI_RET set_regions(void)
{
    int i;

    md.region[0].ready = 0;
    for (i = 0; i < md.regions; i++)
    {
        const MDBlockInfo_t *block = &md.block[i];
        struct md_region *region = &md.region[i];
        struct md_memory *memory = i ? &md.region_memory : &md.memory;

        region->columns = region->rows = 1;
        if (block->st_x >= block->end_x || block->st_y >= block->end_y)
        {
            ALGO_ERR("Error: end x is equal to or smaller than start x!!!\n");
            break;
        }
        region->x = block->st_x;
        region->y = block->st_y;
        region->width = block->end_x - block->st_x + 1;
        region->height = block->end_y - block->st_y + 1;
        if (outside_picture(region))
            break;
        if (!i)
            make_room(region);
        if (take_cells(region, memory))
            break;
        printf("region %d pix_width=%d, pix_height=%d\n ", i, region->width, region->height);
        if (take_model(region, memory))
            break;
    }
    if (i < md.regions)
    {
        md.region[0].ready = 0;
        return MI_MD_RET_REGION_INIT_ERROR;
    }
    md.frames = 0;
    set_params(0, 0, &default_params, 0);
    return MI_RET_SUCCESS;
}

/* After MI_MD_SetRegionInfo() the arguments are not used; the regions are set up again. */
MI_RET MI_MD_SetDetectWindow(U16 lt_x, U16 lt_y, U16 rb_x, U16 rb_y, U8 w_div, U8 h_div)
{
    if (!md.ready)
    {
        ALGO_ERR("Please init MD first!!!\n");
        return MI_MD_RET_INIT_ERROR;
    }
    return md.regions == 1 ? set_window(lt_x, lt_y, rb_x, rb_y, w_div, h_div) : set_regions();
}

MI_RET MI_MD_GetDetectWindowSize(U16 *st_x, U16 *st_y, U16 *div_w, U16 *div_h)
{
    const struct md_region *region = &md.region[0];

    if (md.regions > 1)
        return MI_MD_RET_INVALID_PARAMETER;
    if (!region->ready)
    {
        ALGO_ERR("Please set region%d detect window first!!!\n", 0);
        return MI_MD_RET_REGION_INIT_ERROR;
    }
    *st_x = region->x;
    *st_y = region->y;
    *div_w = region->width;
    *div_h = region->height;
    return MI_RET_SUCCESS;
}

/* The answer does not tell whether the regions could be set up. */
MI_RET MI_MD_SetRegionInfo(U8 num, MDBlockInfo_t *blk_info)
{
    U32 size = (num - 1) * (ALIGN4(sizeof(MDParamsIn_t)) + sizeof(struct md_limits) + sizeof(MDParamsOut_t));
    void *memory;
    int i;

    if (num < 2 || num > MD_REGIONS_MAX)
    {
        ALGO_ERR("ERROR, num must be 2-%d\n", MD_REGIONS_MAX);
        if (profile_data())
            profile_data()->regions = -1;
        return MI_MD_RET_REGION_INIT_ERROR;
    }
    if (!md.ready)
        return MI_MD_RET_REGION_INIT_ERROR;
    for (i = 1; i < num; i++)
        size += (blk_info[i].end_x - blk_info[i].st_x + 1) * (blk_info[i].end_y - blk_info[i].st_y + 1) * (MD_MODES * sizeof(struct md_mode) + 2);
    memory = malloc(size);
    if (!memory)
        return MI_MD_RET_REGION_INIT_ERROR;
    if (profile_data())
        profile_data()->regions = num;
    memcpy(md.block, blk_info, num * sizeof(*blk_info));
    md.regions = num;

    free(md.region_memory.data);
    md.region_memory.data = memory;
    md.region_memory.size = size;
    md.region_memory.used = 0;
    ALGO_DBG("MD_region_working_buf=0x%x, length=%d\n", (U32)memory, size);
    MI_MD_SetDetectWindow(0, 0, 0, 0, 1, 1);
    return MI_RET_SUCCESS;
}

void MI_MD_SetTime(U32 time_diff)
{
    frame_time = time_diff;
}

void MI_MD_GetYMean(U32 *mean)
{
    *mean = md.ready ? md.luma_sum / md.width / md.height : 0;
}

/* The answer is the number of cells with motion. */
S32 MI_MD_Run(const U8 *pImage)
{
    int found, i;

    if (!md.ready || !md.region[0].ready)
        return -1;

    md.frames++;
    if (md.frames < 2)
        md.time_count = md.time_sum = md.mean_time = 0;
    else
    {
        md.time_count++;
        md.time_sum += frame_time;
    }
    if (md.time_count == MD_HISTORY)
    {
        md.mean_time = md.time_sum / MD_HISTORY;
        md.time_count = md.time_sum = 0;
    }

    md.luma_sum = 0;
    for (i = 0; i < md.width * md.height; i++)
        md.luma_sum += pImage[i];

    if (!md_quick())
        found = md_model_run(pImage);
    else if (md.frames > 1)
        found = md_model_run_quick(pImage);
    else
    {
        md_model_start(pImage);
        found = 0;
    }
    md.last_mean_time = md.mean_time;
    if (profile_data())
        profile_data()->result = found;
    return found;
}
