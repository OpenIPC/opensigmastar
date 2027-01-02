#include <stdlib.h>
#include <string.h>
#include "mi_eis_algo.h"
#include "eis_algo.h"
#include "eis_base_dyshutter.h"
#include "eis_debug.h"

#define SLICE_ALIGN(h) ((short)(((h) + 31) & ~31))

int mi_eis_algo_calMatrix(eis_handle_t *handle, MI_EIS_ALGO_RUNTIMEOUT_t *out)
{
    MI_EIS_ALGO_MATRIX_t *matrix = (MI_EIS_ALGO_MATRIX_t *)out->steisMatrixs_ptr;
    MI_EIS_ALGO_BLK_t *regions = (MI_EIS_ALGO_BLK_t *)out->strsc_regions_ptr;
    short slice_cnt = out->u16RealSliceCnt;
    short suspend;
    int m33[9];
    int rsc_start, ret, i, j;

    handle->frame_cnt++;
    if (matrix == NULL)
    {
        EIS_LOG(mi_EIS_DEB_LEVL_ERR, "[ERR]: %s, Null pointer detected\n", __func__);
        return MI_EIS_ERR_MEM_ACCESS;
    }
    suspend = handle->suspend_matrix;
    if (eis_algo_check_gyro_status(handle) == 0)
    {
        eis_algo_cal_slice_st(handle, handle->total_lines, slice_cnt, handle->out_w, handle->out_h);
        ret = eis_algo_set_region(handle, regions, slice_cnt);
        if (ret != MI_EIS_ERR_NONE)
            EIS_LOG(mi_EIS_DEB_LEVL_ERR, "[ERR]: %s fail!\n", __func__);
    }
    else if (suspend == 0)
    {
        eis_algo_set_framerate(handle, (short)handle->frame_rate);
        eis_algo_calc_lim(handle, slice_cnt);
        ret = eis_algo_set_region(handle, regions, slice_cnt);
        if (ret != MI_EIS_ERR_NONE)
        {
            EIS_LOG(mi_EIS_DEB_LEVL_ERR, "[ERR]: %s fail!\n", __func__);
            return ret;
        }
        ret = eis_algo_calc_initial_offset(handle, &rsc_start);
        if (ret != MI_EIS_ERR_NONE)
        {
            EIS_LOG(mi_EIS_DEB_LEVL_ERR, "[ERR]: %s fail!\n", __func__);
            return ret;
        }
        ret = eis_algo_calc_rsc(handle, rsc_start, out);
        if (ret != MI_EIS_ERR_NONE)
        {
            EIS_LOG(mi_EIS_DEB_LEVL_ERR, "[ERR]: %s fail!\n", __func__);
            return ret;
        }
    }
    for (i = 0; i < slice_cnt; i++)
    {
        if (eis_algo_check_gyro_status(handle) == 0)
        {
            memset(m33, 0, sizeof(m33));
            m33[0] = 0x4000;
            m33[4] = 0x4000;
            m33[8] = 0x8000;
        }
        else
            eis_algo_calc_matrix(handle, i, m33, suspend);
        for (j = 0; j < 9; j++)
            matrix[i].u32eisMatrix[j] = m33[j];
    }
    return MI_EIS_ERR_NONE;
}

int mi_eis_algo_simulate_fsync(MI_EIS_ALGO_RUNTIMEPARAM_t *param, int index_offset, unsigned short frames,
                               unsigned short fifo_cnt, unsigned short frame_size, int *vsync_offset)
{
    int offset;
    short i;

    if (param->m_gyro_fifo_info->u8Is_big_endian)
    {
        for (offset = 0; offset < fifo_cnt; offset += param->m_gyro_fifo_info->u8Bytes_pre_data)
            param->u8input_buf[param->m_gyro_fifo_info->u8Gx_end + offset] &= 0xfe;
    }
    else
    {
        for (offset = 0; offset < fifo_cnt; offset += param->m_gyro_fifo_info->u8Bytes_pre_data)
            param->u8input_buf[param->m_gyro_fifo_info->u8Gx_start + offset] &= 0xfe;
    }
    for (i = frames - 1; i >= 0; i--)
    {
        offset = fifo_cnt - index_offset - (unsigned short)(i * frame_size);
        if (offset < 0)
        {
            EIS_LOG(mi_EIS_DEB_LEVL_DEB_SIM_FSYNC, "fsync_offset[%d] < 0!!\n", offset);
            vsync_offset[0] = vsync_offset[1];
            vsync_offset[1] = offset;
        }
        else
        {
            EIS_LOG(mi_EIS_DEB_LEVL_DEB_SIM_FSYNC, "fsync_offset[%d]\n", offset);
            if (param->m_gyro_fifo_info->u8Is_big_endian)
                param->u8input_buf[offset + param->m_gyro_fifo_info->u8Gx_end] |= 1;
            else
                param->u8input_buf[offset + param->m_gyro_fifo_info->u8Gx_start] |= 1;
        }
    }
    return MI_EIS_ERR_NONE;
}

int mi_eis_algo_query_sliceCnt(eis_handle_t *handle, unsigned short *slice_cnt)
{
    int user_cnt = handle->user_slice_cnt;
    int height = handle->in_h;
    short max_h = SLICE_ALIGN(height);
    int range, i;

    if (user_cnt < 1 || user_cnt > EIS_MAX_SLICE)
    {
        EIS_LOG(mi_EIS_DEB_LEVL_ERR, "[ERR]: [%s @ %d] MHAL_DIS_QuerySliceCnt u16UserSliceCnt out of range\r\n",
                __func__, 157);
        return MI_EIS_ERR_USER_SLICE_NUM;
    }
    range = handle->sample_rate / handle->frame_rate;
    if (range > EIS_MAX_SLICE)
        range = EIS_MAX_SLICE;
    for (i = 0; i < range; i++)
    {
        if (user_cnt + i <= EIS_MAX_SLICE && SLICE_ALIGN(height / (user_cnt + i)) <= max_h)
        {
            *slice_cnt = user_cnt + i;
            return MI_EIS_ERR_NONE;
        }
        if (user_cnt - i > 0 && SLICE_ALIGN(height / (user_cnt - i)) <= max_h)
        {
            *slice_cnt = user_cnt - i;
            return MI_EIS_ERR_NONE;
        }
    }
    EIS_LOG(mi_EIS_DEB_LEVL_ERR, "[ERR]:[%s @ %d] MHAL_DIS_QuerySliceCnt pu16RealSliceCnt match fail\r\n", __func__,
            187);
    return MI_EIS_ERR_USER_SLICE_MATCH;
}

unsigned int MI_EIS_ALGO_GetInfo(MI_EIS_ALGO_INITPARAM_t *pstInitParam)
{
    EIS_LOG(mi_EIS_DEB_LEVL_DEB_FUN, "MI_EIS_ALGO_GetInfo\n");
    return sizeof(eis_handle_t) + EIS_LOGGER_CNT * EIS_LOGGER_SIZE * sizeof(int) + eis_base_integraler_get_info(0)
           + eis_base_smoother_get_info(EIS_SMOOTHER_NON_LINEAR);
}

MI_EIS_ALGO_HANDLE MI_EIS_ALGO_Init(unsigned char *pBuf, unsigned int u32BufSize,
                                    MI_EIS_ALGO_INITPARAM_t *pstInitParam)
{
    eis_handle_t *handle = (eis_handle_t *)pBuf;

    EIS_DEB_MSG_LEVL = pstInitParam->eDebug_lv;
    if (EIS_DEB_MSG_LEVL == 0)
        EIS_DEB_MSG_LEVL = mi_EIS_DEB_LEVL_ERR;
    EIS_LOG(mi_EIS_DEB_LEVL_DEB_FUN, "MI_EIS_ALGO_Init\n");
    if (pBuf == NULL)
    {
        EIS_LOG(mi_EIS_DEB_LEVL_ERR, "WorkingBuffer pointer is null pointer!\n");
        return NULL;
    }
    if (u32BufSize == 0)
    {
        EIS_LOG(mi_EIS_DEB_LEVL_ERR, "WorkingBuffer length error!\n");
        return NULL;
    }
    memset(pBuf, 0, u32BufSize);
    if (eis_algo_buffer_init(handle, u32BufSize) != MI_EIS_ERR_NONE)
        return NULL;
    eis_algo_varinit(handle);
    eis_algo_loggerinit(handle);
    eis_algo_eis_paraminit(handle);
    eis_algo_gyro_paraminit(handle);
    eis_algo_set_value(handle, pstInitParam);
    eis_base_integraler_init(handle->integraler, pstInitParam, 0);
    eis_base_smoother_init(handle->smoother, pstInitParam, &handle->boundrary_enable, EIS_SMOOTHER_NON_LINEAR);
    return handle;
}

int MI_EIS_GET_CALIB_STATUS(MI_EIS_ALGO_HANDLE handle)
{
    return ((eis_handle_t *)handle)->calib.status;
}

MI_EIS_ALGO_ERR MI_EIS_ABORT_CALIB(MI_EIS_ALGO_HANDLE handle)
{
    eis_algo_set_calibration(handle, 0, 3, 1);
    EIS_LOG(mi_EIS_DEB_LEVL_ERR, "Abort calibration done!!\n");
    return MI_EIS_ERR_NONE;
}

MI_EIS_ALGO_ERR MI_EIS_START_CALIB(MI_EIS_ALGO_HANDLE handle, int time_ms)
{
    eis_algo_set_calibration_duration(handle, time_ms);
    eis_algo_set_calibration(handle, 1, 3, 0);
    EIS_LOG(mi_EIS_DEB_LEVL_ERR, "Calibration Start!!\n");
    return MI_EIS_ERR_NONE;
}

MI_EIS_ALGO_ERR MI_EIS_SET_GYRODRIFT(MI_EIS_ALGO_HANDLE handle, MI_EIS_GYRO_DRIFT_t *pstDrift)
{
    eis_drift_t *drift = &((eis_handle_t *)handle)->drift;

    EIS_LOG(mi_EIS_DEB_LEVL_ERR, "Set Gyro Offset before:%d, %d, %d\n", drift->x, drift->y, drift->z);
    drift->x = pstDrift->Offset_gx;
    drift->y = pstDrift->Offset_gy;
    drift->z = pstDrift->Offset_gz;
    EIS_LOG(mi_EIS_DEB_LEVL_ERR, "Set Gyro Offset after:%d, %d, %d\n", drift->x, drift->y, drift->z);
    return MI_EIS_ERR_NONE;
}

MI_EIS_ALGO_ERR MI_EIS_GET_GYRODRIFT(MI_EIS_ALGO_HANDLE handle, MI_EIS_GYRO_DRIFT_t *pstDrift)
{
    eis_drift_t *drift = &((eis_handle_t *)handle)->drift;

    if (pstDrift == NULL)
    {
        EIS_LOG(mi_EIS_DEB_LEVL_ERR, "Input Gyro drift is null pointer!\n");
        return MI_EIS_ERR_MEM_ACCESS;
    }
    pstDrift->Offset_gx = drift->x;
    pstDrift->Offset_gy = drift->y;
    pstDrift->Offset_gz = drift->z;
    EIS_LOG(mi_EIS_DEB_LEVL_ERR, "Get Gyro Offset: %d, %d, %d\n", drift->x, drift->y, drift->z);
    return MI_EIS_ERR_NONE;
}

MI_EIS_ALGO_FIFO_STATE MI_EIS_CHECK_FIFO(MI_EIS_ALGO_HANDLE handle, MI_EIS_ALGO_RUNTIMEPARAM_t *pstRunParam)
{
    eis_handle_t *eis = handle;
    unsigned int diff = 0, interval = 0;

    if (eis->inited == 0)
    {
        eis->frame_step = 1;
        eis->inited = 1;
    }
    else
    {
        diff = abs((int)(pstRunParam->u64frame_pts - pstRunParam->u64last_frame_pts));
        interval = 1000 / pstRunParam->u16FrameRate;
        diff /= 1000;
        eis->frame_step = (diff + (interval >> 1)) / interval;
        if (eis->frame_step == 0)
            eis->frame_step = 1;
    }
    EIS_LOG(mi_EIS_DEB_LEVL_DEB_SIM_FSYNC,
            "frame pts: %llu, lst frame pts: %llu, gyro pts: %llu, drop number: %d\n", pstRunParam->u64frame_pts,
            pstRunParam->u64last_frame_pts, pstRunParam->u64gyro_pts, eis->frame_step);
    if ((int)(interval * eis->frame_step * eis->sample_rate * pstRunParam->m_gyro_fifo_info->u8Bytes_pre_data) / 1000
        > pstRunParam->m_gyro_fifo_info->u16Max_fifo_cnt)
    {
        EIS_LOG(mi_EIS_DEB_LEVL_ERR, "User pts err User PTS_diff[%d]ms drop_frame[%d]\n", diff, eis->frame_step);
        return MI_EIS_FIFO_FULL;
    }
    return MI_EIS_FIFO_NORMAL;
}

MI_EIS_ALGO_ERR MI_EIS_UPDATE_GYRO(MI_EIS_ALGO_HANDLE handle, MI_EIS_ALGO_RUNTIMEPARAM_t *pstRunParam)
{
    eis_handle_t *eis = handle;
    unsigned int frame_step;
    unsigned short index_offset;
    int vsync_offset[2] = {0, 0};
    int ret;

    EIS_LOG(mi_EIS_DEB_LEVL_DEB_FUN, "MI_EIS_UPDATE_GYRO\n");
    frame_step = eis->frame_step;
    eis_algo_set_runtimeparam(eis, pstRunParam);
    if (eis_algo_check_gyro_status(eis) == 0)
        return MI_EIS_ERR_NONE;
    index_offset = (short)((int)((unsigned int)(pstRunParam->u64gyro_pts - pstRunParam->u64frame_pts)
                                     * eis->sample_rate
                                 + 500000)
                           / 1000000)
                   * pstRunParam->m_gyro_fifo_info->u8Bytes_pre_data;
    if (index_offset > pstRunParam->m_gyro_fifo_info->u16Max_fifo_cnt)
    {
        printf("[%s] %sframe lost to mutch index_offset[%d] max_fifo_cnt[%d]\n", "ALGO_MSG_ERR", "", index_offset,
               pstRunParam->m_gyro_fifo_info->u16Max_fifo_cnt);
        index_offset = pstRunParam->m_gyro_fifo_info->u16Max_fifo_cnt;
    }
    ret = mi_eis_algo_simulate_fsync(pstRunParam, index_offset, frame_step, pstRunParam->u16fifo_cnt_get,
                                     1000 / pstRunParam->u16FrameRate * eis->sample_rate / 1000
                                         * pstRunParam->m_gyro_fifo_info->u8Bytes_pre_data,
                                     vsync_offset);
    if (ret == MI_EIS_ERR_NONE)
        eis_algo_update_logger_2(eis, (unsigned char)(frame_step - 1), vsync_offset, pstRunParam);
    return ret;
}

MI_EIS_ALGO_ERR MI_EIS_ALGO_Run(MI_EIS_ALGO_HANDLE handle, MI_EIS_ALGO_RUNTIMEOUT_t *pstRunOut)
{
    unsigned short slice_cnt;
    int ret;

    ret = mi_eis_algo_query_sliceCnt(handle, &slice_cnt);
    if (ret != MI_EIS_ERR_NONE)
        return ret;
    pstRunOut->u16RealSliceCnt = slice_cnt;
    return mi_eis_algo_calMatrix(handle, pstRunOut);
}

MI_EIS_ALGO_ERR MI_EIS_CALCULATE_SHUTTER(MI_EIS_ALGO_HANDLE handle, unsigned int *pu32Interval,
                                         MI_EIS_SHUTTER_OUT_t *pstOut)
{
    static eis_dyshutter_t dyshutter;
    eis_handle_t *eis = handle;
    int ret;

    EIS_LOG(mi_EIS_DEB_LEVL_DEB_FUN, "MI_EIS_CALCULATE_SHUTTER\n");
    eis_base_dyshutter_param_parsing(eis, &dyshutter);
    if (dyshutter.inited == 0)
    {
        dyshutter.start_pts = eis->frame_pts;
        dyshutter.shutter = dyshutter.max_shutter;
        dyshutter.inited = 1;
        pstOut->u8Valid = 0;
        EIS_LOG(mi_EIS_DEB_LEVL_ERR, "[%s]u8ShutterInit %d u32DyShutterStartPts: %llu\n", __func__, dyshutter.inited,
                dyshutter.start_pts);
        pstOut->u32Shutter = dyshutter.shutter;
        return MI_EIS_ERR_NONE;
    }
    if (dyshutter.start_pts > eis->frame_pts)
    {
        EIS_LOG(mi_EIS_DEB_LEVL_ERR,
                "[%s]Overflow! u64DyShutterStartPts %llu > aptRuntimeParam->u64frame_pts %llu\n", __func__,
                dyshutter.start_pts, dyshutter.start_pts);
        dyshutter.start_pts = eis->frame_pts;
        dyshutter.shutter = dyshutter.max_shutter;
        dyshutter.inited = 0;
        pstOut->u8Valid = 0;
        pstOut->u32Shutter = dyshutter.shutter;
        return MI_EIS_ERR_NONE;
    }
    pstOut->u8Valid = 0;
    ret = eis_base_dyshutter_update_curMaxGyro(&dyshutter);
    if (ret != MI_EIS_ERR_NONE)
    {
        EIS_LOG(mi_EIS_DEB_LEVL_ERR, "[%s %d] Failed, ret:%d\n", __func__, 439, ret);
        return ret;
    }
    if (*pu32Interval != 0)
        dyshutter.interval = *pu32Interval;
    if ((unsigned int)eis->frame_pts - dyshutter.start_pts >= dyshutter.interval)
    {
        ret = eis_base_dyshutter_calculate_shutter(&dyshutter, pstOut);
        if (ret != MI_EIS_ERR_NONE)
        {
            EIS_LOG(mi_EIS_DEB_LEVL_ERR, "[%s %d] Failed, ret:%d\n", __func__, 456, ret);
            return ret;
        }
        dyshutter.start_pts = eis->frame_pts;
        dyshutter.max_gyro = 0;
    }
    pstOut->u32Shutter = dyshutter.shutter;
    return MI_EIS_ERR_NONE;
}
