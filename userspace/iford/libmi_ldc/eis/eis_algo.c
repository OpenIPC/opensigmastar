#include <string.h>
#include "eis_algo.h"
#include "eis_debug.h"
#include "math-sll.h"

#define MAX(a, b) ((a) > (b) ? (a) : (b))

typedef struct
{
    unsigned char *buf;
    unsigned int size;
    unsigned int used;
} eis_buffer_t;

static int eis_buffer_malloc(eis_buffer_t *buffer, unsigned int size, void **ptr)
{
    unsigned char *addr = buffer->buf + buffer->used;

    buffer->used = (buffer->used + size + 3) & ~3u;
    if (buffer->size < buffer->used)
    {
        *ptr = NULL;
        return -1;
    }
    *ptr = addr;
    return 0;
}

void eis_algo_set_value(eis_handle_t *handle, MI_EIS_ALGO_INITPARAM_t *param)
{
    MI_EIS_ALGO_BOUND_INFO_t *bound = &param->m_boundrary_info;
    int off_x, off_y;

    EIS_LOG(mi_EIS_DEB_LEVL_DEB_FUN, "eis_algo_set_value\n");
    handle->reserved1 = 1;
    handle->rsc_enable = 1;
    handle->boundrary_enable = 1;
    handle->reserved2 = 0;
    handle->suspend_matrix = 0;
    handle->calib.running = 0;
    handle->gyro_ready = 0;
    handle->total_lines = param->u16TotalLines;
    handle->vb_lines = param->u16VbLines;
    handle->user_slice_cnt = param->u16UserSliceCnt;
    handle->in_w = param->u16InputWidth;
    handle->in_h = param->u16InputHeight;
    handle->out_w = param->u16OutputWidth;
    handle->out_h = param->u16OutputHeight;
    handle->row_time = param->u32RowTime;
    handle->binning_x = param->u16BinningX;
    handle->binning_y = param->u16BinningY;
    handle->sample_rate = param->m_gyro_info.u16Sample_rate;
    handle->phase_delay = param->m_gyro_info.u16Phs_dly;
    if (bound->min_y > 0 && bound->min_x > 0)
    {
        off_x = (bound->map_w - param->u16InputWidth) >> 1;
        off_y = (bound->map_h - param->u16InputHeight) >> 1;
        handle->bound_min_x = bound->min_x - off_x;
        handle->bound_max_x = bound->max_x - off_x;
        handle->bound_min_y = bound->min_y - off_y;
        handle->bound_max_y = bound->max_y - off_y;
    }
    else
    {
        handle->bound_min_x = bound->min_x;
        handle->bound_max_x = bound->max_x;
        handle->bound_min_y = bound->min_y;
        handle->bound_max_y = bound->max_y;
    }
    EIS_LOG(mi_EIS_DEB_LEVL_DEB_PARAM, "initial parameter:\ntotal line: %d, vbline: %d, sliceCnt: %d, RowTime: %d\n",
            param->u16TotalLines, param->u16VbLines, param->u16UserSliceCnt, param->u32RowTime);
    EIS_LOG(mi_EIS_DEB_LEVL_DEB_PARAM, "gyro sensitive: %d / %d, gyro sample rate: %d, gyro phydelay: %d\n",
            param->m_gyro_info.u16Num, param->m_gyro_info.u16Den, param->m_gyro_info.u16Sample_rate,
            param->m_gyro_info.u16Phs_dly);
    EIS_LOG(mi_EIS_DEB_LEVL_DEB_PARAM, "input size: (%d, %d), output size: (%d, %d)\n", param->u16InputWidth,
            param->u16InputHeight, param->u16OutputWidth, param->u16OutputHeight);
    EIS_LOG(mi_EIS_DEB_LEVL_DEB_PARAM, "boundrary set: (%d, %d, %d, %d)\n", handle->bound_min_y,
            handle->bound_max_y, handle->bound_min_x, handle->bound_max_x);
}

void eis_algo_varinit(eis_handle_t *handle)
{
    EIS_LOG(mi_EIS_DEB_LEVL_DEB_FUN, "eis_algo_varinit\n");
    handle->inited = 0;
    handle->frame_cnt = 0;
}

int eis_algo_buffer_init(eis_handle_t *handle, unsigned int size)
{
    eis_buffer_t buffer;
    void *ptr;
    int ret = 0, i;

    EIS_LOG(mi_EIS_DEB_LEVL_DEB_FUN, "eis_algo_buffer_init\n");
    buffer.buf = (unsigned char *)handle;
    buffer.size = size;
    buffer.used = sizeof(eis_handle_t);
    EIS_LOG(mi_EIS_DEB_LEVL_DEB_INIT, "malloc logger ptr start: %p\n", handle);
    for (i = 0; i < EIS_LOGGER_CNT; i++)
    {
        ret |= eis_buffer_malloc(&buffer, EIS_LOGGER_SIZE * sizeof(int), &ptr);
        EIS_LOG(mi_EIS_DEB_LEVL_DEB_INIT, "alloc ptr: %p, size: %d\n", ptr, EIS_LOGGER_SIZE * sizeof(int));
        handle->logger.buffer[i] = ptr;
    }
    ret |= eis_buffer_malloc(&buffer, eis_base_integraler_get_info(0), &ptr);
    handle->integraler = ptr;
    ret |= eis_buffer_malloc(&buffer, eis_base_smoother_get_info(EIS_SMOOTHER_NON_LINEAR), &ptr);
    handle->smoother = ptr;
    if (ret != 0)
    {
        EIS_LOG(mi_EIS_DEB_LEVL_ERR, "Initial logger memory error\n");
        return MI_EIS_ERR_MEM_ACCESS;
    }
    return MI_EIS_ERR_NONE;
}

void eis_algo_loggerinit(eis_handle_t *handle)
{
    EIS_LOG(mi_EIS_DEB_LEVL_DEB_FUN, "eis_algo_loggerinit\n");
    handle->logger.size = EIS_LOGGER_SIZE;
    handle->logger.write_ptr = 0;
    handle->logger.last_ptr = 0;
    handle->logger.next_vsync = -1;
    handle->logger.last_high = 0;
    handle->logger.cur_vsync = 0;
    handle->logger.pre_vsync = 0;
    handle->logger.old_vsync = 0;
    handle->logger.buffer_cnt = EIS_LOGGER_CNT;
}

void eis_algo_gyro_paraminit(eis_handle_t *handle)
{
    EIS_LOG(mi_EIS_DEB_LEVL_DEB_FUN, "eis_algo_gyro_paraminit\n");
    memset(&handle->drift, 0, sizeof(handle->drift));
    handle->phase_offset = 0;
    memset(&handle->calib, 0, sizeof(handle->calib));
}

void eis_algo_eis_paraminit(eis_handle_t *handle)
{
    EIS_LOG(mi_EIS_DEB_LEVL_DEB_FUN, "eis_algo_eis_paraminit\n");
}

int eis_algo_calc_gyro_offset(eis_handle_t *handle)
{
    eis_logger_t *logger = &handle->logger;
    int ptr = logger->write_ptr;

    logger->buffer[0][ptr] <<= 14;
    logger->buffer[1][ptr] <<= 14;
    logger->buffer[2][ptr] <<= 14;
    logger->buffer[10][ptr] = handle->drift.x;
    logger->buffer[11][ptr] = handle->drift.y;
    logger->buffer[12][ptr] = handle->drift.z;
    return 0;
}

#define S64_MAX 0x7fffffffffffffffLL
#define S64_MIN (-S64_MAX - 1)

static int add_overflow(long long sum, long long value)
{
    if (sum >= 0)
        return S64_MAX - sum < value;
    return value < S64_MIN - sum;
}

int eis_algo_static_calibration(eis_handle_t *handle, int x, int y, int z)
{
    eis_calib_t *calib = &handle->calib;

    if (add_overflow(calib->sum_x, x))
    {
        EIS_LOG(mi_EIS_DEB_LEVL_ERR, "gyro_calib_x overflow\n");
        return -1;
    }
    calib->sum_x += x;
    if (add_overflow(calib->sum_y, y))
    {
        EIS_LOG(mi_EIS_DEB_LEVL_ERR, "gyro_calib_y overflow\n");
        return -1;
    }
    calib->sum_y += y;
    if (add_overflow(calib->sum_z, z))
    {
        EIS_LOG(mi_EIS_DEB_LEVL_ERR, "gyro_calib_z overflow\n");
        return -1;
    }
    calib->sum_z += z;
    if (S64_MAX - calib->sum_x2 < x * x)
    {
        EIS_LOG(mi_EIS_DEB_LEVL_ERR, "gyro_calib_x2 overflow\n");
        return -1;
    }
    calib->sum_x2 += x * x;
    if (S64_MAX - calib->sum_y2 < y * y)
    {
        EIS_LOG(mi_EIS_DEB_LEVL_ERR, "gyro_calib_y2 overflow\n");
        return -1;
    }
    calib->sum_y2 += y * y;
    if (S64_MAX - calib->sum_z2 < z * z)
    {
        EIS_LOG(mi_EIS_DEB_LEVL_ERR, "gyro_calib_z2 overflow\n");
        return -1;
    }
    calib->sum_z2 += z * z;
    calib->cnt++;
    EIS_LOG(mi_EIS_DEB_LEVL_DEB_CALIB, "%d,%d,%d,%lld,%lld,%lld,%lld,%lld,%lld,%lld\n", x, y, z, calib->sum_x,
            calib->sum_y, calib->sum_z, calib->sum_x2, calib->sum_y2, calib->sum_z2, calib->cnt);
    return 0;
}

int eis_algo_set_singleRegion(eis_handle_t *handle, MI_EIS_ALGO_BLK_t *region, int index)
{
    int y = handle->slice_start[index];
    int h = handle->slice_end[index] - y;

    if (h < 0 || y < 0)
    {
        EIS_LOG(mi_EIS_DEB_LEVL_ERR, "eis_debugger_seteptz_para ERROR: negative value\n");
        return MI_EIS_ERR_EPTZ_PARA;
    }
    region->s32x = 0;
    region->s32y = y;
    region->s32w = handle->out_w;
    region->s32h = h;
    return MI_EIS_ERR_NONE;
}

int eis_algo_set_region(eis_handle_t *handle, MI_EIS_ALGO_BLK_t *regions, int slice_cnt)
{
    int ret, i;

    for (i = 0; i < slice_cnt; i++)
    {
        ret = eis_algo_set_singleRegion(handle, &regions[i], i);
        if (ret != MI_EIS_ERR_NONE)
            return ret;
    }
    return MI_EIS_ERR_NONE;
}

static long long project_row(int *rotm, long long x, long long y)
{
    long long num = x * rotm[3] + y * rotm[4] + (rotm[5] << 14);
    long long den = ((x * rotm[6]) >> 14) + ((y * rotm[7]) >> 14) + rotm[8];

    return num / den;
}

void eis_algo_find_rsc_start(eis_handle_t *handle, int *rotm, int *offset)
{
    int fx, fy, cx, cy;
    long long left, right, y, row_l, row_r;

    EIS_LOG(mi_EIS_DEB_LEVL_DEB_FUN, "eis_algo_find_rsc_start\n");
    cx = handle->in_w << 13;
    cy = handle->in_h << 13;
    fx = handle->focal_x / 100;
    fy = handle->focal_y / 100;
    left = ((long long)((handle->in_w - handle->out_w) << 13) - cx) / fx;
    y = ((long long)((handle->in_h - handle->out_h) << 13) - cy) / fy;
    row_l = project_row(rotm, left, y) * fy + cy;
    right = ((long long)((handle->in_w + handle->out_w) << 13) - cx) / fx;
    row_r = project_row(rotm, right, y) * fy + cy;
    *offset = ((row_l + row_r) / 2 / (1000000000 / (handle->row_time * handle->sample_rate)) + 0x2000) >> 14;
}

void eis_algo_cal_slice_st(eis_handle_t *handle, short total_lines, int slice_cnt, short width, short height)
{
    int *start = handle->slice_start, *end = handle->slice_end;
    int slice_h, big_cnt, i;

    EIS_LOG(mi_EIS_DEB_LEVL_DEB_FUN, "eis_algo_cal_slice_st\n");
    slice_h = (height / slice_cnt + 31) & ~31;
    big_cnt = (height - (slice_h - 32) * slice_cnt) / 32;
    start[0] = 0;
    end[0] = slice_h;
    EIS_LOG(mi_EIS_DEB_LEVL_DEB_CAL_SLICE_H, "y[0]=%d,rsc_height[0]=%d\n", start[0], end[0]);
    for (i = 1; i < big_cnt; i++)
    {
        start[i] = end[i - 1];
        end[i] = start[i] + slice_h;
        EIS_LOG(mi_EIS_DEB_LEVL_DEB_CAL_SLICE_H, "y[%d]=%d,rsc_height[%d]=%d\n", i, start[i], i, end[i]);
    }
    for (i = big_cnt; i < slice_cnt; i++)
    {
        start[i] = end[i - 1];
        end[i] = start[i] + slice_h - 32;
        EIS_LOG(mi_EIS_DEB_LEVL_DEB_CAL_SLICE_H, "y[%d]=%d,rsc_height[%d]=%d\n", i, start[i], i, end[i]);
    }
}

void eis_algo_calc_lim(eis_handle_t *handle, int slice_cnt)
{
    handle->lim_top = handle->bound_min_y + 10;
    handle->lim_bottom = handle->bound_max_y - 10;
    handle->lim_left = handle->bound_min_x + 10;
    handle->lim_right = handle->bound_max_x - 10;
    handle->smoother->set_boundrary(handle->smoother, &handle->lim_top, &handle->lim_bottom, &handle->lim_right,
                                    &handle->lim_left);
    eis_algo_cal_slice_st(handle, handle->total_lines, slice_cnt, handle->out_w, handle->out_h);
}

void eis_algo_set_framerate(eis_handle_t *handle, int frame_rate)
{
    handle->frame_interval = 1000 / frame_rate;
}

void eis_algo_set_calibration_duration(eis_handle_t *handle, int time_ms)
{
    handle->calib.duration = (unsigned int)(time_ms * 1000 * 9) / 10;
}

static int calib_std(int mean, long long *square, long long cnt, int scale, const char *error)
{
    int std;

    *square /= cnt;
    std = *square - (long long)mean * mean / 10000;
    if (std < 0)
        EIS_LOG(mi_EIS_DEB_LEVL_ERR, error, mean, *square);
    else
        EIS_LOG(mi_EIS_DEB_LEVL_DEB_CALIB, "%d %lld %lld %d\n", mean, *square, (long long)mean * mean / 10000, std);
    return (int)(sllsqrt(int2sll(std)) >> 18) * scale / 100;
}

void eis_algo_set_calibration(eis_handle_t *handle, int start, int std_scale, int abort)
{
    eis_calib_t *calib = &handle->calib;
    eis_drift_t *drift = &handle->drift;

    if (start == 0)
    {
        if (calib->running != 0 && abort == 0)
        {
            EIS_LOG(mi_EIS_DEB_LEVL_ERR, "Calib before:%d,%d,%d,%d,%d,%d\n", drift->x, drift->y, drift->z,
                    drift->x_std, drift->y_std, drift->z_std);
            if (calib->cnt == 0)
            {
                drift->x = 0;
                drift->y = 0;
                drift->z = 0;
            }
            else
            {
                drift->x = calib->sum_x * 100 / calib->cnt;
                drift->y = calib->sum_y * 100 / calib->cnt;
                drift->z = calib->sum_z * 100 / calib->cnt;
            }
            drift->x_std = calib_std(drift->x, &calib->sum_x2, calib->cnt, std_scale,
                                     "compute X standard deviation error(%d,%lld)!!\n");
            drift->y_std = calib_std(drift->y, &calib->sum_y2, calib->cnt, std_scale,
                                     "compute Y standard deviation error(%d,%lld)!!\n");
            drift->z_std = calib_std(drift->z, &calib->sum_z2, calib->cnt, std_scale,
                                     "compute Z standard deviation error(%d,%lld)!!\n");
            drift->x = (drift->x << 14) / 100;
            drift->y = (drift->y << 14) / 100;
            drift->z = (drift->z << 14) / 100;
            EIS_LOG(mi_EIS_DEB_LEVL_ERR, "Calib after:%d,%d,%d,%d,%d,%d\n", drift->x, drift->y, drift->z,
                    drift->x_std, drift->y_std, drift->z_std);
        }
    }
    else
    {
        calib->sum_x = 0;
        calib->sum_y = 0;
        calib->sum_z = 0;
        calib->sum_x2 = 0;
        calib->sum_y2 = 0;
        calib->sum_z2 = 0;
        memset(calib->sum_acc, 0, sizeof(calib->sum_acc));
        calib->cnt = 0;
    }
    calib->running = start;
}

static void logger_new_vsync(eis_logger_t *logger, int offset)
{
    int ptr = offset + logger->write_ptr;
    int last;

    if (ptr < 0)
        ptr += logger->size;
    else if (ptr >= logger->size)
        ptr -= logger->size;
    EIS_LOG(mi_EIS_DEB_LEVL_DEB_UPDATE_LOGGER, "idx=%d,val=%d,head=%d\n", ptr, logger->buffer[0][ptr],
            logger->write_ptr);
    last = logger->cur_vsync;
    logger->cur_vsync = ptr;
    if (last != -1)
        logger->pre_vsync = last;
}

typedef struct
{
    int first;
    int last;
    int high;
} eis_byte_range_t;

static eis_byte_range_t sample_range(unsigned char start, unsigned char end, int big_endian)
{
    eis_byte_range_t range;

    if (big_endian)
    {
        range.first = start + 1;
        range.last = end;
        range.high = start;
    }
    else
    {
        range.first = start;
        range.last = end - 1;
        range.high = end;
    }
    return range;
}

static int sample_read(unsigned char *data, eis_byte_range_t *range, int bits, int shift, int step)
{
    int value = (signed char)data[range->high] << bits;
    int i;

    for (i = range->first; i <= range->last; i++)
    {
        value |= data[i] << shift;
        shift += step;
    }
    return value;
}

void eis_algo_update_logger_2(eis_handle_t *handle, int drop_cnt, int *vsync_offset,
                              MI_EIS_ALGO_RUNTIMEPARAM_t *param)
{
    MI_EIS_ALGO_GYRO_ARG_FIFO_INFO_t *info = param->m_gyro_fifo_info;
    eis_logger_t *logger = &handle->logger;
    unsigned char *data = param->u8input_buf;
    int sample_size = info->u8Bytes_pre_data;
    int bits = (info->u8Gx_end - info->u8Gx_start) * 8;
    eis_byte_range_t x, y, z;
    int shift, step, offset, i, vsync = 0, last_vsync = 0, value;
    unsigned int diff, samples;

    EIS_LOG(mi_EIS_DEB_LEVL_DEB_FUN, "eis_algo_update_logger_2\n");
    if (handle->calib.running != 0)
    {
        if (handle->calib.status == 0)
        {
            handle->calib.start_time = param->u64frame_pts;
            handle->calib.status = 1;
        }
        diff = (unsigned int)param->u64frame_pts - handle->calib.start_time;
        EIS_LOG(mi_EIS_DEB_LEVL_ERR, "diff: %d / duration: %d\n", diff, handle->calib.duration);
        if (diff > handle->calib.duration)
        {
            eis_algo_set_calibration(handle, 0, 3, 0);
            handle->calib.status = 0;
            EIS_LOG(mi_EIS_DEB_LEVL_ERR, "Calibration done!\n");
        }
    }

    x = sample_range(info->u8Gx_start, info->u8Gx_end, info->u8Is_big_endian);
    y = sample_range(info->u8Gy_start, info->u8Gy_end, info->u8Is_big_endian);
    z = sample_range(info->u8Gz_start, info->u8Gz_end, info->u8Is_big_endian);
    shift = info->u8Is_big_endian ? bits - 8 : 0;
    step = info->u8Is_big_endian ? -8 : 8;

    if (drop_cnt == 0)
    {
        if (logger->drop_left != 0 && logger->last_high != logger->last_ptr)
        {
            EIS_LOG(mi_EIS_DEB_LEVL_DEB_UPDATE_LOGGER, "drop case 3\n");
            logger->last_high = logger->last_ptr;
            logger->drop_left--;
        }
    }
    else
    {
        if (logger->drop_left == 0)
        {
            logger->drop_cnt = drop_cnt;
            logger->drop_left = drop_cnt;
        }
        if (logger->cur_vsync != -1)
        {
            EIS_LOG(mi_EIS_DEB_LEVL_DEB_UPDATE_LOGGER, "drop case 1,%d,%d\n", drop_cnt, logger->cur_vsync);
            logger->cur_vsync = -1;
            logger->drop_left--;
        }
        if (logger->drop_left != 0 && logger->last_high != logger->last_ptr)
        {
            EIS_LOG(mi_EIS_DEB_LEVL_DEB_UPDATE_LOGGER, "drop case 2\n");
            logger->last_high = logger->last_ptr;
            logger->drop_left--;
        }
    }

    logger->old_vsync = logger->pre_vsync;
    for (i = 0; i < 2; i++)
    {
        if (vsync_offset[i] != 0)
            logger_new_vsync(logger, vsync_offset[i] / param->m_gyro_fifo_info->u8Bytes_pre_data);
    }

    for (offset = 0; offset < param->u16fifo_cnt_get; offset += sample_size)
    {
        value = sample_read(data + offset, &x, bits, shift, step);
        vsync = value & 1;
        if (vsync == 1 && last_vsync == 0)
        {
            EIS_LOG(mi_EIS_DEB_LEVL_DEB_UPDATE_LOGGER, "idx=%d,val=%d(%d)(%d)(%d)\n", offset, value,
                    logger->write_ptr, logger->drop_cnt, logger->drop_left);
            if (logger->cur_vsync == -1)
                logger->cur_vsync = logger->write_ptr;
            else
            {
                logger->pre_vsync = logger->cur_vsync;
                if (logger->next_vsync == -1)
                    logger->cur_vsync = logger->write_ptr;
                else
                {
                    logger->cur_vsync = logger->next_vsync;
                    logger->next_vsync = logger->write_ptr;
                }
            }
            logger->last_high = logger->write_ptr;
        }
        else if (vsync == 1 && last_vsync == 1)
            logger->last_high = logger->write_ptr;
        last_vsync = vsync;

        logger->buffer[0][logger->write_ptr] = value;
        logger->buffer[1][logger->write_ptr] = sample_read(data + offset, &y, bits, shift, step);
        logger->buffer[2][logger->write_ptr] = sample_read(data + offset, &z, bits, shift, step);
        handle->last_gyro[0] = logger->buffer[0][logger->write_ptr];
        handle->last_gyro[1] = logger->buffer[1][logger->write_ptr];
        handle->last_gyro[2] = logger->buffer[2][logger->write_ptr];
        EIS_LOG(mi_EIS_DEB_LEVL_DEB_UPDATE_LOGGER, "Gyro raw[%d]: %d %d %d\n", logger->write_ptr,
                logger->buffer[0][logger->write_ptr], logger->buffer[1][logger->write_ptr],
                logger->buffer[2][logger->write_ptr]);
        if (handle->calib.running != 0
            && eis_algo_static_calibration(handle, logger->buffer[0][logger->write_ptr],
                                           logger->buffer[1][logger->write_ptr],
                                           logger->buffer[2][logger->write_ptr])
                   != 0)
        {
            EIS_LOG(mi_EIS_DEB_LEVL_ERR, "[ERR]: static calibration overflow\n");
            handle->calib.running = 0;
        }
        eis_algo_calc_gyro_offset(handle);
        logger->last_ptr = logger->write_ptr;
        logger->write_ptr++;
        if (logger->write_ptr == logger->size)
            logger->write_ptr = 0;
    }

    if (drop_cnt == 0)
    {
        logger->drop_cnt = 0;
        logger->drop_left = 0;
    }
    if ((unsigned int)logger->cur_vsync > (unsigned int)logger->pre_vsync)
        samples = logger->cur_vsync - logger->pre_vsync;
    else
        samples = logger->cur_vsync + EIS_LOGGER_SIZE - logger->pre_vsync;
    diff = (unsigned int)(handle->frame_interval * handle->sample_rate) / 1000;
    if (samples == diff || samples == diff + 1)
        EIS_LOG(mi_EIS_DEB_LEVL_DEB_UPDATE_LOGGER, "(%d,%d,%d,%d),%d,%d,%d\n", logger->old_vsync, logger->pre_vsync,
                logger->cur_vsync, logger->next_vsync, param->u16fifo_cnt_get, logger->last_ptr, logger->last_high);
    else
        EIS_LOG(mi_EIS_DEB_LEVL_DEB_UPDATE_LOGGER, "!!!!!!!!!!(%d,%d,%d,%d),%d,%d,%d\n", logger->old_vsync,
                logger->pre_vsync, logger->cur_vsync, logger->next_vsync, param->u16fifo_cnt_get, logger->last_ptr,
                logger->last_high);
}

vec3_fixpt_t eis_algo_gyro2imgcoord(eis_handle_t *handle, vec3_fixpt_t *rod)
{
    int *m = handle->user_matrix;
    vec3_fixpt_t out;

    out.x = rod->x * m[0] + rod->y * m[1] + rod->z * m[2];
    out.y = rod->x * m[3] + rod->y * m[4] + rod->z * m[5];
    out.z = rod->x * m[6] + rod->y * m[7] + rod->z * m[8];
    return out;
}

int eis_algo_calc_gyrophase(int lines, int row_time, int delay)
{
    return lines * row_time + delay * 1000;
}

int eis_algo_check_gyro_status(eis_handle_t *handle)
{
    if (handle->gyro_ready == 0)
    {
        EIS_LOG(mi_EIS_DEB_LEVL_ERR, "[Warn]: Gyro not ready!!!\n");
        return 0;
    }
    return 1;
}

void eis_algo_set_intrinsic(eis_handle_t *handle, MI_EIS_ALGO_RUNTIMEPARAM_t *param)
{
    eis_base_smoother_t *smoother = handle->smoother;

    smoother->intrinsic[0] = (unsigned int)handle->focal_x / 100;
    smoother->intrinsic[2] = handle->in_w / 2;
    smoother->intrinsic[4] = (unsigned int)handle->focal_y / 100;
    smoother->intrinsic[5] = handle->in_h / 2;
    smoother->intrinsic[8] = 1;
}

void eis_algo_set_runtimeparam(eis_handle_t *handle, MI_EIS_ALGO_RUNTIMEPARAM_t *param)
{
    int i;

    EIS_DEB_MSG_LEVL = param->eDebug_lv;
    if (EIS_DEB_MSG_LEVL == 0)
        EIS_DEB_MSG_LEVL = mi_EIS_DEB_LEVL_ERR;
    EIS_LOG(mi_EIS_DEB_LEVL_DEB_FUN, "eis_algo_set_runtimeparam\n");
    for (i = 0; i < 9; i++)
        handle->user_matrix[i] = param->s32UserMatrix[i];
    handle->suspend_matrix = param->u16SuspendMatrix;
    handle->frame_rate = param->u16FrameRate;
    handle->focal_x = param->u32FocalLengthX_pix / handle->binning_x;
    handle->focal_y = param->u32FocalLengthY_pix / handle->binning_y;
    handle->shutter = param->u32ShutterDuration;
    handle->gyro_ready = param->u16GyroIsReady;
    handle->frame_pts = param->u64frame_pts;
    eis_algo_set_intrinsic(handle, param);
    EIS_LOG(mi_EIS_DEB_LEVL_DEB_PARAM,
            "runtime parameter:\n frameRate: %d, SuspendMatrix: %d, focal: %d, %d, u32ShutterDuration: %d, gyro "
            "ready: %d\n",
            param->u16FrameRate, param->u16SuspendMatrix, param->u32FocalLengthX_pix, param->u32FocalLengthY_pix,
            param->u32ShutterDuration, param->u16GyroIsReady);
}

static int logger_wrap(eis_handle_t *handle, int ptr)
{
    if (ptr < 0)
        return ptr + handle->logger.size;
    if (ptr >= handle->logger.size)
        return ptr - handle->logger.size;
    return ptr;
}

int eis_algo_calc_initial_offset(eis_handle_t *handle, int *rsc_start)
{
    eis_base_integraler_t *integraler = handle->integraler;
    eis_base_smoother_t *smoother = handle->smoother;
    int start, end;
    unsigned int lines;
    int phase, adjust;
    vec3_fixpt_t rod;
    quat_fixpt_t quat;

    EIS_LOG(mi_EIS_DEB_LEVL_DEB_FUN, "eis_algo_calc_initial_offset\n");
    start = handle->logger.old_vsync;
    end = handle->logger.pre_vsync;
    EIS_LOG(mi_EIS_DEB_LEVL_DEB_INIT_OFFSET, "[%s] [%d] pre_st_ptr=%d,st_ptr=%d,end_ptr=%d\n", __func__, 925, start,
            end, handle->logger.last_ptr);
    lines = handle->in_h - (handle->rsc_enable ? handle->out_h : 0);
    phase = (long long)eis_algo_calc_gyrophase(handle->vb_lines + (lines >> 1), handle->row_time,
                                               handle->phase_delay - (handle->shutter >> 1))
            * handle->sample_rate / 1000;
    adjust = phase / 1000000;
    if (phase > adjust * 1000000 + 499999)
        adjust++;
    else if (phase < adjust * 1000000 - 499999)
        adjust--;
    EIS_LOG(mi_EIS_DEB_LEVL_DEB_INIT_OFFSET, "adj_st_ptr=%d,extra_phase_offset=%d\n", adjust, handle->phase_offset);
    start = logger_wrap(handle, start + adjust + handle->phase_offset);
    end = logger_wrap(handle, end + adjust + handle->phase_offset);
    rod = integraler->accum(integraler, start, end, &handle->logger);
    rod = eis_algo_gyro2imgcoord(handle, &rod);
    rod2quat_fixpt(&rod, &quat);
    smoother->acc_pose(smoother, &quat);
    *rsc_start = end;
    EIS_LOG(mi_EIS_DEB_LEVL_DEB_INIT_OFFSET, "[%d] *rsc_st_ptr=%d\n", 987, *rsc_start);
    return MI_EIS_ERR_NONE;
}

int eis_algo_calc_matrix(eis_handle_t *handle, short index, int *m33, short suspend)
{
    quat_fixpt_t *quat = &handle->quats[index];

    EIS_LOG(mi_EIS_DEB_LEVL_DEB_FUN, "eis_algo_calc_matrix\n");
    if (m33 == NULL)
    {
        EIS_LOG(mi_EIS_DEB_LEVL_ERR, "[ERR]: m33 is null pointer\r\n");
        return -1;
    }
    memset(m33, 0, 9 * sizeof(int));
    if (suspend == 0)
    {
        /* the slice's first and last rotation */
        m33[0] = quat[0].w / 16384;
        m33[1] = quat[0].x / 16384;
        m33[2] = quat[0].y / 16384;
        m33[3] = quat[0].z / 16384;
        m33[4] = quat[1].w / 16384;
        m33[5] = quat[1].x / 16384;
        m33[6] = quat[1].y / 16384;
        m33[7] = quat[1].z / 16384;
    }
    else
    {
        m33[0] = 0x4000;
        m33[4] = 0x4000;
    }
    m33[8] = 0x8000;
    EIS_LOG(mi_EIS_DEB_LEVL_DEB_CAL_MAT, "m33: %d, %d, %d, %d, %d, %d, %d, %d, %d\n", m33[0], m33[1], m33[2], m33[3],
            m33[4], m33[5], m33[6], m33[7], m33[8]);
    return 0;
}

int eis_algo_calc_rsc(eis_handle_t *handle, int rsc_start, MI_EIS_ALGO_RUNTIMEOUT_t *out)
{
    eis_base_integraler_t *integraler = handle->integraler;
    eis_base_smoother_t *smoother = handle->smoother;
    int slice_cnt = out->u16RealSliceCnt;
    long long row_time = handle->row_time;
    quat_fixpt_t quats[EIS_MAX_SLICE + 1], step;
    vec3_fixpt_t rod;
    unsigned long long from, to;
    int start, end, outside, i;

    EIS_LOG(mi_EIS_DEB_LEVL_DEB_FUN, "eis_algo_calc_rsc\n");
    smoother->get_plan_diff(smoother, &quats[0]);
    if (handle->rsc_enable)
    {
        for (i = 0; i < slice_cnt; i++)
        {
            from = i == 0 ? 0 : row_time * handle->slice_end[i - 1];
            to = row_time * handle->slice_end[i];
            EIS_LOG(mi_EIS_DEB_LEVL_DEB_RSC, "[%d] m=%llu,n=%llu\n", 1072, from, to);
            start = (from * handle->sample_rate / 1000 + 500000) / 1000000;
            end = (to * handle->sample_rate / 1000 + 500000) / 1000000;
            EIS_LOG(mi_EIS_DEB_LEVL_DEB_RSC, "[%d] st_ptr=%d,end_ptr=%d,spf=%d\n", i, start, end, end - start + 1);
            start += rsc_start;
            end += rsc_start;
            if (start >= handle->logger.size)
                start -= handle->logger.size;
            if (end >= handle->logger.size)
                end -= handle->logger.size;
            rod = integraler->accum(integraler, start, end, &handle->logger);
            rod = eis_algo_gyro2imgcoord(handle, &rod);
            rod2quat_fixpt(&rod, &step);
            quats[i + 1] = quat_multiply_fixpt(&quats[i], &step);
        }
    }
    else
    {
        for (i = 0; i < slice_cnt; i++)
            quats[i + 1] = quats[0];
    }
    outside = smoother->boundrary_control(smoother, quats, *out->strsc_regions_ptr, slice_cnt);
    smoother->update(smoother, &outside, quats, slice_cnt);
    for (i = 0; i <= slice_cnt; i++)
        handle->quats[i] = inv_quat_fixpt(&quats[i]);
    return MI_EIS_ERR_NONE;
}
