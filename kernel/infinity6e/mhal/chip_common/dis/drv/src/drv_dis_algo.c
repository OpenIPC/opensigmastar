#include <linux/kernel.h>
#include "../pub/drv_dis.h"

#define DIS_FIX             14
#define DIS_NO_FSYNC        0xFFFFFFFF

int eis_strength_x = 100;
int eis_strength_y = 100;
DisEisObj_t G_eis_obj = {.eis_enable = 1, .rsc_enable = 1, .sample_rate = 1, .reserved3 = 8};
DisGyroInfo_t gyro_info = {.chan = {1, 0, 2}, .polar = {1, -1, 1}, .reserved = {16}, .delay = 2900};
int gbias_adj_weight = 13;
int rsc_limit_percentage = 40;
int gbias_adj_fast = 10;
int gbias_adj_slow = 13;

DisLogger_t eis_logger;
DisGyroParam_t gyro_param;
DisEisParam_t eis_param;
u32 focal_value_x;
u32 focal_value_y;
DisVector_t eis_lim_p;
DisVector_t eis_lim_n;
int DIS_ALGO_DBG_ENABLE;
DisVector_t cmv;
DisVector_t rsc_mv[DIS_MAX_SLICE_NUM];
DisVector_t rsc_amv[DIS_MAX_SLICE_NUM];
u32 ftime;
int extra_phase_offset;
DisVector_t amv;
int rsc_height[DIS_MAX_SLICE_NUM];
u32 ftime_sft;
int rsc_y_st[DIS_MAX_SLICE_NUM];
DisVector_t rsc_lim_p;
DisVector_t rsc_lim_n;
int curr_offset_x;
int global_offset_x;
int curr_offset_y;
int global_offset_y;
u32 eis_frate;
DisGyroParam_t gyro_param_bak;
DisEisParam_t def_eis_param;
int eis_log[DIS_LOGGER_CH_NUM][DIS_LOGGER_LEN];

static void _DisGyroBiasUpdate(int idx, int sft)
{
    eis_logger.buf[0][idx] <<= DIS_FIX;
    eis_logger.buf[1][idx] <<= DIS_FIX;
    gyro_param.bias_x = (((s64)gyro_param.bias_x << sft) - gyro_param.bias_x + eis_logger.buf[0][idx]) >> sft;
    gyro_param.bias_y = (((s64)gyro_param.bias_y << sft) - gyro_param.bias_y + eis_logger.buf[1][idx]) >> sft;
    eis_logger.buf[6][idx] = gyro_param.bias_x;
    eis_logger.buf[7][idx] = gyro_param.bias_y;
}

static int _DisGyroToPixel(int axis, int gyro, u32 time)
{
    u64 den;
    u64 val;
    u32 threshold, focal;
    s64 sum = gyro;
    int sign = 1;

    if (axis == 0)
    {
        den = eis_param.den_x;
        threshold = gyro_param.threshold_x;
        focal = focal_value_x;
    }
    else
    {
        den = eis_param.den_y;
        threshold = gyro_param.threshold_y;
        focal = focal_value_y;
    }

    if (gyro < 0)
    {
        sum = -gyro;
        sign = -1;
    }

    if ((u64)sum <= threshold)
        return 0;

    val = (((((u64)sum * eis_param.num) >> DIS_FIX) * time) >> DIS_FIX) * focal / den;
    if ((val >> DIS_FIX) == 0)
        return 0;

    return (sign == -1) ? -(int)val : (int)val;
}

static int _DisAccumulateMv(int axis, int mv, int *accu)
{
    int strength, lim_p, lim_n;
    int val;

    if (axis == 0)
    {
        strength = eis_strength_x;
        lim_p = eis_lim_p.x;
        lim_n = eis_lim_n.x;
    }
    else
    {
        strength = eis_strength_y;
        lim_p = eis_lim_p.y;
        lim_n = eis_lim_n.y;
    }

    val = (*accu * 99) / 100 + (mv * strength) / 100;
    if ((val > (lim_p >> 1)) || (val < -(lim_n >> 1)))
        val -= val >> 6;
    else
        val -= val >> 7;

    if (val > lim_p)
    {
        if (axis == 0)
            DIS_ALGO_DBG(">>>X over pos limit\n");
        else
            DIS_ALGO_DBG(">>>Y over pos limit\n");
        val = lim_p;
    }
    else if (val < -lim_n)
    {
        if (axis == 0)
            DIS_ALGO_DBG(">>>X over neg limit\n");
        else
            DIS_ALGO_DBG(">>>Y over neg limit\n");
        val = -lim_n;
    }
    *accu = val;

    return 0;
}

int DRV_DIS_ALGO_Calc_Matrix(u16 slice, int *m33, int suspend)
{
    if (m33 == NULL)
    {
        DIS_INFO("m33 is null pointer\r\n");
        return -1;
    }

    memset(m33, 0, sizeof(int) * DIS_MATRIX_NUM);
    m33[0] = 1 << DIS_FIX;
    m33[4] = 1 << DIS_FIX;
    m33[8] = 1 << DIS_FIX;

    if (suspend)
    {
        m33[2] = cmv.x;
        m33[5] = cmv.y;
        DIS_ALGO_DBG("%s,suspend\n", __FUNCTION__);
    }
    else if (G_eis_obj.rsc_enable)
    {
        if (G_eis_obj.eis_enable)
        {
            m33[1] = rsc_mv[slice].x;
            m33[4] = rsc_mv[slice].y;
            rsc_amv[slice].x += cmv.x;
            rsc_amv[slice].y += cmv.y;
            m33[2] = rsc_amv[slice].x;
            m33[5] = rsc_amv[slice].y;
            DIS_ALGO_DBG("\0017%s,resume\n", __FUNCTION__);
        }
    }
    else if (G_eis_obj.eis_enable)
    {
        m33[2] = cmv.x;
        m33[5] = cmv.y;
    }

    return 0;
}

void DRV_DIS_ALGO_Gen_Fake_Fsync(int frame_cnt, int state)
{
    u32 st_ptr;

    if ((state == 1) || (frame_cnt != 0))
        return;

    eis_logger.pre_st_ptr = eis_logger.st_ptr;
    if (eis_logger.next_fsync == DIS_NO_FSYNC)
    {
        u32 offset = (eis_logger.frame_total - eis_logger.frame_left) * ftime + ftime;

        printk("\0017!!!!no fsync, gen fsync\n");
        st_ptr = eis_logger.pre_st_ptr + offset;
        if (st_ptr >= eis_logger.len)
            st_ptr -= eis_logger.len;
        if (st_ptr >= eis_logger.ptr)
            st_ptr = eis_logger.end_ptr;
        eis_logger.fsync_ptr = eis_logger.end_ptr;
        eis_logger.st_ptr = st_ptr;
    }
    else
    {
        eis_logger.st_ptr = eis_logger.next_fsync;
        eis_logger.next_fsync = DIS_NO_FSYNC;
    }
}

static inline __attribute__((always_inline)) int _DisLoggerCheckDrop(int frame_cnt)
{
    int state;

    if (frame_cnt)
    {
        if (eis_logger.frame_left == 0)
        {
            eis_logger.frame_total = frame_cnt;
            eis_logger.frame_left = frame_cnt;
        }
        if (eis_logger.next_fsync != DIS_NO_FSYNC)
        {
            printk("\0017drop case 1,%d,%d\n", frame_cnt, eis_logger.next_fsync);
            eis_logger.next_fsync = DIS_NO_FSYNC;
            eis_logger.frame_left--;
            state = -1;
        }
        else
            state = 0;
        if (eis_logger.frame_left && (eis_logger.fsync_ptr != eis_logger.end_ptr))
        {
            printk("\0017drop case 2\n");
            eis_logger.fsync_ptr = eis_logger.end_ptr;
            eis_logger.frame_left--;
        }
    }
    else
    {
        if (eis_logger.frame_left && (eis_logger.fsync_ptr != eis_logger.end_ptr))
        {
            printk("\0017drop case 3\n");
            eis_logger.fsync_ptr = eis_logger.end_ptr;
            eis_logger.frame_left--;
        }
        state = 0;
    }

    return state;
}

static inline __attribute__((always_inline)) void _DisLoggerPushFsync(u32 ptr)
{
    eis_logger.pre_st_ptr = eis_logger.st_ptr;
    if (eis_logger.next_fsync == DIS_NO_FSYNC)
    {
        eis_logger.st_ptr = ptr;
    }
    else
    {
        eis_logger.st_ptr = eis_logger.next_fsync;
        if (eis_logger.next_fsync2 == DIS_NO_FSYNC)
        {
            eis_logger.next_fsync = ptr;
        }
        else
        {
            eis_logger.next_fsync = eis_logger.next_fsync2;
            eis_logger.next_fsync2 = ptr;
        }
    }
}

static inline __attribute__((always_inline)) int _DisLoggerDropFsync(int state)
{
    if (eis_logger.frame_left)
    {
        eis_logger.frame_left--;
        return state;
    }
    if (eis_logger.next_fsync == DIS_NO_FSYNC)
        eis_logger.next_fsync = eis_logger.ptr;
    else
        printk("\0017@@@drop case 4\n");

    return 1;
}

void DRV_DIS_ALGO_Update_Logger(u8 *data, int size, int ch_num, int frame_cnt)
{
    int state;
    int i;
    int flag = 0;
    u32 diff, expect;

    state = _DisLoggerCheckDrop(frame_cnt);

    if (ch_num == 3)
    {
        CamOsPrintf("%s, currently not support!!\n", 348);
    }
    else if (ch_num == 2)
    {
        for (i = 0; i < size; i += 4)
        {
            s16 val = (data[0] << 8) | data[1];

            if (val & 0x1)
            {
                if (!flag)
                {
                    printk("\0017idx=%d,val=%d(%d)(%d)(%d)\n", i, val, eis_logger.ptr, eis_logger.frame_total, eis_logger.frame_left);
                    if (eis_logger.end_ptr == eis_logger.fsync_ptr)
                    {
                        if (frame_cnt && (eis_logger.next_fsync == DIS_NO_FSYNC))
                            state = -1;
                    }
                    else if (state == 1)
                    {
                        if (!frame_cnt)
                        {
                            if (eis_logger.next_fsync == DIS_NO_FSYNC)
                                eis_logger.next_fsync = eis_logger.ptr;
                            else
                                eis_logger.next_fsync2 = eis_logger.ptr;
                        }
                    }
                    else if (state == -1)
                    {
                        state = _DisLoggerDropFsync(state);
                    }
                    else
                    {
                        _DisLoggerPushFsync(eis_logger.ptr);
                        state = 1;
                    }
                    flag = 1;
                }
                eis_logger.fsync_ptr = eis_logger.ptr;
            }
            else
                flag = 0;

            eis_logger.buf[gyro_info.chan[0]][eis_logger.ptr] = val;
            eis_logger.buf[gyro_info.chan[1]][eis_logger.ptr] = (s16)((data[2] << 8) | data[3]);
            data += 4;
            _DisGyroBiasUpdate(eis_logger.ptr, gbias_adj_weight);
            eis_logger.end_ptr = eis_logger.ptr;
            eis_logger.ptr++;
            if (eis_logger.ptr == eis_logger.len)
                eis_logger.ptr = 0;
        }
    }
    else
    {
        CamOsPrintf("%s: gyro channel should be 2 or 3\n", __FUNCTION__);
    }

    DRV_DIS_ALGO_Gen_Fake_Fsync(frame_cnt, state);
    if (!frame_cnt)
    {
        eis_logger.frame_total = 0;
        eis_logger.frame_left = 0;
    }

    diff = (eis_logger.next_fsync > eis_logger.st_ptr) ? (eis_logger.next_fsync - eis_logger.st_ptr) : (eis_logger.next_fsync + DIS_LOGGER_LEN - eis_logger.st_ptr);
    expect = ftime * G_eis_obj.sample_rate / 1000;
    if ((diff == expect) || (diff == expect + 1))
        printk("\0017(%d,%d,%d,%d),%d,%d,%d\n", eis_logger.pre_st_ptr, eis_logger.st_ptr, eis_logger.next_fsync, eis_logger.next_fsync2, size, eis_logger.end_ptr, eis_logger.fsync_ptr);
    else
        printk("\0017!!!!!!!!!!(%d,%d,%d,%d),%d,%d,%d\n", eis_logger.pre_st_ptr, eis_logger.st_ptr, eis_logger.next_fsync, eis_logger.next_fsync2, size, eis_logger.end_ptr, eis_logger.fsync_ptr);
}

void DRV_DIS_ALGO_Update_Logger_2(u8 *data, int size, int ch_num, int frame_cnt, s8 shift, struct gyro_arg_fifo_info *info)
{
    int gx_start = info->gx_start, gx_end = info->gx_end;
    int gy_start = info->gy_start, gy_end = info->gy_end;
    int gz_start = info->gz_start, gz_end = info->gz_end;
    int bytes = info->bytes_pre_data;
    int msb_sft = (gx_end - gx_start) * 8;
    int gx_msb, gy_msb, gz_msb;
    int lsb_sft, step;
    int state;
    int flag = 0;
    u8 *ptr;
    u32 diff, expect;

    if (info->is_big_endian)
    {
        gx_msb = gx_start++;
        gy_msb = gy_start++;
        gz_msb = gz_start++;
        lsb_sft = msb_sft - 8;
        step = -8;
    }
    else
    {
        gx_msb = gx_end--;
        gy_msb = gy_end--;
        gz_msb = gz_end--;
        lsb_sft = 0;
        step = 8;
    }

    state = _DisLoggerCheckDrop(frame_cnt);

    if (shift)
    {
        int idx = shift + eis_logger.ptr;

        if (idx < 0)
            idx += eis_logger.len;
        else if (idx >= eis_logger.len)
            idx -= eis_logger.len;
        DIS_ALGO_DBG("idx=%d,val=%d,head=%d\n", idx, eis_logger.buf[gyro_info.chan[0]][idx], eis_logger.ptr);
        _DisLoggerPushFsync(idx);
    }

    for (ptr = data; ptr - data < size; ptr += bytes)
    {
        int val, i, sft;
        int fsync;

        val = (s8)ptr[gx_msb] << msb_sft;
        for (i = gx_start, sft = lsb_sft; i <= gx_end; i++, sft += step)
            val |= ptr[i] << sft;
        fsync = val & 0x1;
        if (fsync)
        {
            if (flag == 0)
            {
                DIS_ALGO_DBG("idx=%d,val=%d(%d)(%d)(%d)\n", (int)(ptr - data), val, eis_logger.ptr, eis_logger.frame_total, eis_logger.frame_left);
                if (state == -1)
                {
                    state = _DisLoggerDropFsync(state);
                }
                else
                {
                    _DisLoggerPushFsync(eis_logger.ptr);
                    state = 1;
                }
            }
            eis_logger.fsync_ptr = eis_logger.ptr;
        }
        flag = fsync;
        eis_logger.buf[gyro_info.chan[0]][eis_logger.ptr] = val;

        val = (s8)ptr[gy_msb] << msb_sft;
        for (i = gy_start, sft = lsb_sft; i <= gy_end; i++, sft += step)
            val |= ptr[i] << sft;
        eis_logger.buf[gyro_info.chan[1]][eis_logger.ptr] = val;

        val = (s8)ptr[gz_msb] << msb_sft;
        for (i = gz_start, sft = lsb_sft; i <= gz_end; i++, sft += step)
            val |= ptr[i] << sft;
        eis_logger.buf[gyro_info.chan[2]][eis_logger.ptr] = val;

        DIS_ALGO_DBG("Gyro raw: %d %d %d\n", eis_logger.buf[gyro_info.chan[0]][eis_logger.ptr], eis_logger.buf[gyro_info.chan[1]][eis_logger.ptr], eis_logger.buf[gyro_info.chan[2]][eis_logger.ptr]);
        _DisGyroBiasUpdate(eis_logger.ptr, gbias_adj_weight);
        eis_logger.end_ptr = eis_logger.ptr;
        eis_logger.ptr++;
        if (eis_logger.ptr == eis_logger.len)
            eis_logger.ptr = 0;
    }

    if (!frame_cnt)
    {
        eis_logger.frame_total = 0;
        eis_logger.frame_left = 0;
    }

    diff = (eis_logger.next_fsync > eis_logger.st_ptr) ? (eis_logger.next_fsync - eis_logger.st_ptr) : (eis_logger.next_fsync + DIS_LOGGER_LEN - eis_logger.st_ptr);
    expect = ftime * G_eis_obj.sample_rate / 1000;
    if ((diff == expect) || (diff == expect + 1))
        DIS_ALGO_DBG("(%d,%d,%d,%d),%d,%d,%d\n", eis_logger.pre_st_ptr, eis_logger.st_ptr, eis_logger.next_fsync, eis_logger.next_fsync2, size, eis_logger.end_ptr, eis_logger.fsync_ptr);
    else
        DIS_ALGO_DBG("!!!!!!!!!!(%d,%d,%d,%d),%d,%d,%d\n", eis_logger.pre_st_ptr, eis_logger.st_ptr, eis_logger.next_fsync, eis_logger.next_fsync2, size, eis_logger.end_ptr, eis_logger.fsync_ptr);
}

static inline __attribute__((always_inline)) s64 _DisGyroSumToPixel(s64 sum, u32 time, int cnt, u32 threshold, u32 focal, u64 den)
{
    u64 val;
    int sign = 1;

    if (sum < 0)
    {
        sum = -sum;
        sign = -1;
    }

    if ((u64)sum <= threshold * cnt)
    {
        val = 0;
        sign = 0;
    }
    else
        val = (((((u64)sum * eis_param.num) >> DIS_FIX) * time) >> DIS_FIX) * focal / den;

    if (((val / (u32)cnt) >> DIS_FIX) == 0)
        return 0;

    return (sign == -1) ? -val : val;
}

int DRV_DIS_ALGO_Calc_Initial_Offset(u32 *rsc_st_ptr, int vb_lines, int line_time, u32 shutter, u16 in_h, u16 out_h)
{
    int st_ptr = eis_logger.st_ptr;
    int pre_st_ptr = eis_logger.pre_st_ptr;
    int lines, time, adj, start, end, cnt, i;
    s64 graw_x = 0, graw_y = 0;
    s64 mv_x, mv_y;

    DIS_ALGO_DBG("[%d] pre_st_ptr=%d,st_ptr=%d,end_ptr=%d\n", 795, pre_st_ptr, st_ptr, eis_logger.end_ptr);

    if (G_eis_obj.rsc_enable)
        lines = vb_lines + (in_h - out_h) / 2;
    else
        lines = vb_lines + in_h / 2;
    time = line_time * lines + (gyro_info.delay - (shutter >> 1)) * 1000;
    time = (s64)G_eis_obj.sample_rate * time / 1000;

    adj = time / 1000000;
    if (time >= adj * 1000000 + 500000)
        adj++;
    else if (time <= adj * 1000000 - 500000)
        adj--;
    DIS_ALGO_DBG("adj_st_ptr=%d,extra_phase_offset=%d\n", adj, extra_phase_offset);
    adj += extra_phase_offset;

    start = pre_st_ptr + adj;
    if (start < 0)
        start += eis_logger.len;
    else if (start >= eis_logger.len)
        start -= eis_logger.len;

    end = st_ptr;
    if (pre_st_ptr > st_ptr)
        end += eis_logger.len;
    cnt = end + 1 - pre_st_ptr;
    DIS_ALGO_DBG("[%d] spf=%d\n", 826, cnt);

    for (i = start; i - start < cnt; i++)
    {
        int idx = (i >= eis_logger.len) ? i - eis_logger.len : i;

        graw_x += eis_logger.buf[0][idx] - eis_logger.buf[6][idx];
        graw_y += eis_logger.buf[1][idx] - eis_logger.buf[7][idx];
    }
    DIS_ALGO_DBG("[%d] graw_64=%lld,graw_64=%lld\n", 839, graw_x, graw_y);

    time = ((cnt * 1000) << DIS_FIX) / G_eis_obj.sample_rate;
    mv_x = _DisGyroSumToPixel(graw_x, time, cnt, gyro_param.threshold_x, focal_value_x, eis_param.den_x);
    mv_y = _DisGyroSumToPixel(graw_y, time, cnt, gyro_param.threshold_y, focal_value_y, eis_param.den_y);
    DIS_ALGO_DBG("[%d] graw_64=%lld,graw_64=%lld\n", 844, mv_x, mv_y);

    mv_x = mv_x / cnt;
    mv_y = mv_y / cnt;
    DIS_ALGO_DBG("[%d] graw_64=%lld,graw_64=%lld\n", 849, mv_x, mv_y);

    mv_x = gyro_info.polar[0] * mv_x;
    mv_y = gyro_info.polar[1] * mv_y;
    _DisAccumulateMv(0, mv_x, &amv.x);
    _DisAccumulateMv(1, mv_y, &amv.y);
    cmv.x = amv.x;
    cmv.y = amv.y;
    DIS_ALGO_DBG("[%d] cmv_x=%d,cmv_y=%d\n", 860, cmv.x, cmv.y);

    start = st_ptr + adj;
    if (start < 0)
        start += eis_logger.len;
    else if (start >= eis_logger.len)
        start -= eis_logger.len;
    *rsc_st_ptr = start;
    DIS_ALGO_DBG("[%d] *rsc_st_ptr=%d\n", 870, start);

    return 0;
}

int DRV_DIS_ALGO_Calc_Rsc(int st_ptr, int total_lines, u32 line_time, int slice_cnt)
{
    int i;
    int accu_x = 0, accu_y = 0;

    if (!G_eis_obj.rsc_enable)
        return 0;

    rsc_amv[0].x = 0;
    rsc_amv[0].y = 0;
    for (i = 0; i < slice_cnt; i++)
    {
        int height, dist, lim;
        int mv_x, mv_y, gyro_x, gyro_y;
        u32 idx;
        s64 time;

        if (i == 0)
        {
            height = rsc_height[0];
            time = (s64)(height / 2) * G_eis_obj.sample_rate * line_time;
        }
        else
        {
            height = rsc_height[i] - rsc_height[i - 1];
            time = ((s64)rsc_height[i - 1] + height / 2) * ((u64)G_eis_obj.sample_rate * line_time);
        }
        time = time / 1000;
        time = (time + 500000) / 1000000;
        idx = (int)time + st_ptr;
        if (idx >= eis_logger.len)
            idx -= eis_logger.len;

        gyro_x = eis_logger.buf[0][idx] - eis_logger.buf[6][idx];
        gyro_y = eis_logger.buf[1][idx] - eis_logger.buf[7][idx];
        mv_x = _DisGyroToPixel(0, gyro_x, ftime_sft);
        mv_y = _DisGyroToPixel(1, gyro_y, ftime_sft);
        mv_x = gyro_info.polar[0] * mv_x / total_lines;
        mv_y = gyro_info.polar[1] * mv_y / total_lines;

        dist = rsc_height[slice_cnt - 1] - rsc_y_st[i];
        lim = rsc_lim_p.x + eis_lim_p.x - cmv.x - accu_x;
        if (dist * mv_x > lim)
        {
            mv_x = lim / dist;
            DIS_ALGO_DBG(">>>slice=%d,RSC x over pos limit!!!\n", i);
        }
        else
        {
            lim = -(rsc_lim_n.x + cmv.x + eis_lim_n.x + accu_x);
            if (dist * mv_x < lim)
            {
                mv_x = lim / dist;
                DIS_ALGO_DBG(">>>slice=%d,RSC x over neg limit!!!\n", i);
            }
        }

        lim = rsc_lim_p.y + eis_lim_p.y - cmv.y - accu_y;
        if (dist * mv_y > lim)
        {
            mv_y = lim / dist;
            DIS_ALGO_DBG(">>>slice=%d,RSC y over pos limit!!!\n", i);
        }
        else
        {
            lim = -(eis_lim_p.y + cmv.y + rsc_lim_n.y + accu_y);
            if (dist * mv_y < lim)
            {
                mv_y = lim / dist;
                DIS_ALGO_DBG(">>>slice=%d,RSC y over neg limit!!!\n", i);
            }
        }

        accu_x += mv_x * height;
        accu_y += mv_y * height;
        rsc_mv[i].x = mv_x;
        rsc_mv[i].y = mv_y + (1 << DIS_FIX);
        rsc_amv[i + 1].x = accu_x;
        rsc_amv[i + 1].y = accu_y + (rsc_height[i] << DIS_FIX);
        rsc_amv[i].x += mv_x;
        rsc_amv[i].y += mv_y;
        if (i != 0)
        {
            rsc_amv[i].x -= mv_x * rsc_height[i - 1];
            rsc_amv[i].y -= rsc_height[i - 1] * (mv_y + (1 << DIS_FIX));
        }
    }

    return 0;
}

void DRV_DIS_ALGO_Calc_Lim(int total_lines, u32 slice_cnt, int in_w, int in_h, u16 out_w, u16 out_h)
{
    int lim_x, lim_y;
    int height, num, i;

    curr_offset_x = global_offset_x = (in_w - out_w) >> 1;
    curr_offset_y = global_offset_y = (in_h - out_h) >> 1;
    lim_x = (curr_offset_x > 10) ? (curr_offset_x - 10) << DIS_FIX : 0;
    lim_y = (curr_offset_y > 10) ? (curr_offset_y - 10) << DIS_FIX : 0;
    eis_lim_p.x = eis_lim_n.x = lim_x;
    eis_lim_p.y = eis_lim_n.y = lim_y;
    if (G_eis_obj.rsc_enable)
    {
        rsc_limit_percentage = out_h * 100 / (total_lines + out_h);
        rsc_lim_p.x = rsc_lim_n.x = lim_x * rsc_limit_percentage / 100;
        rsc_lim_p.y = rsc_lim_n.y = lim_y * rsc_limit_percentage / 100;
        eis_lim_p.x = eis_lim_n.x = lim_x - rsc_lim_p.x;
        eis_lim_p.y = lim_y - rsc_lim_p.y;
    }
    DIS_ALGO_DBG("eis_lim_p=[%d,%d],rsc_lim_p=[%d,%d]\n", eis_lim_p.x, eis_lim_p.y, rsc_lim_p.x, rsc_lim_p.y);

    height = (u16)(out_h / slice_cnt);
    height = (height + 31) & ~31;
    num = (int)(out_h - (height - 32) * slice_cnt) / 32;
    rsc_y_st[0] = 0;
    rsc_height[0] = height;
    DIS_ALGO_DBG("y[0]=%d,rsc_height[0]=%d\n", rsc_y_st[0], rsc_height[0]);
    for (i = 1; i < num; i++)
    {
        rsc_height[i] = rsc_height[i - 1] + height;
        rsc_y_st[i] = rsc_height[i - 1];
        DIS_ALGO_DBG("y[%d]=%d,rsc_height[%d]=%d\n", i, rsc_y_st[i], i, rsc_height[i]);
    }
    for (i = num; i < (int)slice_cnt; i++)
    {
        rsc_height[i] = rsc_height[i - 1] + (height - 32);
        rsc_y_st[i] = rsc_height[i - 1];
        DIS_ALGO_DBG("y[%d]=%d,rsc_height[%d]=%d\n", i, rsc_y_st[i], i, rsc_height[i]);
    }
}

void DRV_DIS_ALGO_Set_Frame_Rate(u32 frate)
{
    eis_frate = frate;
    ftime = 1000 / frate;
    ftime_sft = (1000 << DIS_FIX) / frate;
}

void DRV_DIS_ALGO_Logger_Init(void)
{
    eis_logger.ch_num = DIS_LOGGER_CH_NUM;
    eis_logger.len = DIS_LOGGER_LEN;
    eis_logger.ptr = 0;
    eis_logger.next_fsync2 = DIS_NO_FSYNC;
    eis_logger.buf[0] = eis_log[0];
    eis_logger.buf[1] = eis_log[1];
    eis_logger.buf[2] = eis_log[2];
    eis_logger.buf[3] = eis_log[3];
    eis_logger.buf[4] = eis_log[4];
    eis_logger.buf[5] = eis_log[5];
    eis_logger.buf[6] = eis_log[6];
    eis_logger.buf[7] = eis_log[7];
    eis_logger.buf[8] = eis_log[8];
    eis_logger.buf[9] = eis_log[9];
    eis_logger.buf[10] = eis_log[10];
    eis_logger.buf[11] = eis_log[11];
    eis_logger.end_ptr = 0;
    eis_logger.st_ptr = 0;
    eis_logger.pre_st_ptr = 0;
    eis_logger.fsync_ptr = 0;
    eis_logger.next_fsync = 0;
    memset(eis_log, 0, sizeof(eis_log));
}

void DRV_DIS_ALGO_Gyro_Param_Init(void)
{
    gyro_param.bias_x = -350 * (1 << DIS_FIX);
    gyro_param.bias_y = -80 * (1 << DIS_FIX);
    gyro_param.threshold_x = 0;
    gyro_param.threshold_y = 0;
    gyro_param_bak = gyro_param;
}

void DRV_DIS_ALGO_EIS_Param_Init(u32 focal_x, u32 focal_y, int cell_w, int cell_h, u16 sens_num, u16 sens_den, u16 sample_rate)
{
    if (cell_w == 0)
        cell_w = 2000;
    if (cell_h == 0)
        cell_h = 2000;
    cell_w <<= DIS_FIX;
    cell_h <<= DIS_FIX;

    def_eis_param.cell_x = cell_w;
    def_eis_param.cell_y = cell_h;
    def_eis_param.den_x = (u64)sens_num * 180 * cell_w / sens_den / 1000;
    def_eis_param.den_y = (u64)sens_num * 180 * cell_h / sens_den / 1000;
    def_eis_param.num = 51471;
    eis_param.num = def_eis_param.num;
    eis_param.den_x = def_eis_param.den_x;
    eis_param.den_y = def_eis_param.den_y;
    eis_param.cell_x = def_eis_param.cell_x;
    eis_param.cell_y = def_eis_param.cell_y;
    G_eis_obj.sample_rate = sample_rate;
    CamOsPrintf("\0017INIT:cell_size=(%u,%u),num=%u,den=(%llu,%llu),sample_rate=%u\r\n", eis_param.cell_x, eis_param.cell_y, eis_param.num, eis_param.den_x, eis_param.den_y, sample_rate);

    focal_value_x = (u64)focal_x * eis_param.cell_x / 100000000;
    focal_value_y = (u64)focal_y * eis_param.cell_y / 100000000;
    CamOsPrintf("\0017INIT:focal_value_x=%u,focal_value_y=%u\n", focal_value_x, focal_value_y);
}

void DRV_DIS_ALGO_EIS_Param_Runtime_Update(u32 scale_x, u32 scale_y)
{
    CamOsPrintf("bef:%d,%d\r\n", eis_param.den_x, eis_param.den_y);
    eis_param.den_x = def_eis_param.den_x * scale_x / 100;
    eis_param.den_y = def_eis_param.den_y * scale_y / 100;
    CamOsPrintf("aft:%d,%d\r\n", eis_param.den_x, eis_param.den_y);
}

void DRV_DIS_ALGO_Var_Init(void)
{
    memset(rsc_mv, 0, sizeof(rsc_mv));
    memset(rsc_amv, 0, sizeof(rsc_amv));
    cmv.x = 0;
    cmv.y = 0;
    amv.x = 0;
    amv.y = 0;
    G_eis_obj.initialized = 1;
    DIS_ALGO_DBG(">>>>>>gyro_enable success!! RSC_enable=%d\n", G_eis_obj.rsc_enable);
}

int DRV_DIS_ALGO_Set_Gyro_Axis(int *matrix)
{
    int i;
    int cnt = 0;

    for (i = 0; i < 3; i++)
    {
        if (matrix[i])
        {
            gyro_info.chan[0] = i;
            gyro_info.polar[0] = (matrix[i] > 0) ? 1 : -1;
            cnt++;
        }
    }
    for (i = 3; i < 6; i++)
    {
        if (matrix[i])
        {
            gyro_info.chan[1] = i - 3;
            gyro_info.polar[1] = (matrix[i] > 0) ? 1 : -1;
            cnt++;
        }
    }
    for (i = 6; i < 9; i++)
    {
        if (matrix[i])
        {
            gyro_info.chan[2] = i - 6;
            gyro_info.polar[2] = (matrix[i] > 0) ? 1 : -1;
            cnt++;
        }
    }
    DIS_ALGO_DBG("gyro x_chan[%d] y_chan[%d] z_chan[%d], x_polar[%d] y_polar[%d] z_polar[%d]\n", gyro_info.chan[0], gyro_info.chan[1], gyro_info.chan[2], gyro_info.polar[0], gyro_info.polar[1], gyro_info.polar[2]);

    return (cnt == 3) ? 0 : -1;
}

void DRV_DIS_ALGO_Set_Focal_Length(u32 focal_x, u32 focal_y)
{
    focal_value_x = (u64)focal_x * eis_param.cell_x / 100000000;
    focal_value_y = (u64)focal_y * eis_param.cell_y / 100000000;
    DIS_ALGO_DBG("focal_value_x=%d,focal_value_y=%d\n", focal_value_x, focal_value_y);
}
