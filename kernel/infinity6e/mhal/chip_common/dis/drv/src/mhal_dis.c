#include <linux/module.h>
#include <linux/kernel.h>
#include "../pub/drv_dis.h"

#define DIS_DBG(fmt, args...) \
    do \
    { \
        if (DIS_DBG_ENABLE) \
            CamOsPrintf("\0017" fmt, ##args); \
    } while (0)

static u8 *g_pFifoData;
static struct gyro_arg_fifo_info g_stFifoInfo;
int DIS_DBG_ENABLE;
MHAL_DIS_GetPts_fp pDisFuncGetPts;
u8 dis_debug_flag[3];
static MHAL_DIS_InitParam_t g_stInitParam;
static MHAL_DIS_GyroRegisterHander_t *g_pstGyroHander;
static u64 g_u64InitPts;
CamOsMutex_t g_stDisMutex;
static int g_s32FirstFrameDone;
static struct gyro_arg_dev_mode g_stDevMode;
static struct gyro_arg_sensitivity g_stSensitivity;
static u16 g_gyroSampleRate;
static u64 g_u64LastUserPts;
static u64 g_u64LastGyroPts;
u16 flag_suspend;
int dis_gyro_buff_debug_count;
DisGyroDebug_t dis_gyro_buff_debug[DIS_DEBUG_FRAME_NUM];

static int g_s32GyroReady = 1;

int DIS_Simulate_fsync(int offset, u32 cnt, int size, s16 step)
{
    int i;
    int pos;
    u8 j;

    if (g_stFifoInfo.is_big_endian)
    {
        for (i = 0; i < size; i += g_stFifoInfo.bytes_pre_data)
            g_pFifoData[g_stFifoInfo.gx_end + i] &= ~0x1;
    }
    else
    {
        for (i = 0; i < size; i += g_stFifoInfo.bytes_pre_data)
            g_pFifoData[g_stFifoInfo.gx_start + i] &= ~0x1;
    }

    for (j = 0; j < cnt; j++)
    {
        pos = size - offset - (u16)(j * step);
        if (pos < 0)
        {
            DIS_DBG("fsync_offset[%d] < 0!!\n", pos);
            return pos;
        }
        DIS_DBG("fsync_offset[%d]\n", pos);
        if (g_stFifoInfo.is_big_endian)
            g_pFifoData[pos + g_stFifoInfo.gx_end] |= 0x1;
        else
            g_pFifoData[pos + g_stFifoInfo.gx_start] |= 0x1;
    }

    return 0;
}

int DIS_Get_SysCurPts(u64 *pu64Pts)
{
    u64 u64Pts = 0;

    if (pDisFuncGetPts == NULL)
        return -1;

    pDisFuncGetPts(&u64Pts);
    *pu64Pts = u64Pts;

    return 0;
}

void DIS_Debug_Dump(void)
{
    int i, j;

    if (dis_debug_flag[0])
    {
        DIS_INFO(">>> InitParam <<<\n");
        DIS_INFO("TotalLines is %hu\n", g_stInitParam.u16TotalLines);
        DIS_INFO("VbLines is %hu\n", g_stInitParam.u16VbLines);
        DIS_INFO("CellWidth is %hu\n", g_stInitParam.u16CellWidth);
        DIS_INFO("CellHeight is %hu\n", g_stInitParam.u16CellHeight);
        DIS_INFO("FocalLength_X is %hu\n", g_stInitParam.u32FocalLengthX);
        DIS_INFO("FocalLength_Y is %hu\n", g_stInitParam.u32FocalLengthY);
        dis_debug_flag[0] = 0;
    }

    if (dis_debug_flag[1])
    {
        for (i = 0; i < DIS_DEBUG_FRAME_NUM; i++)
        {
            DisGyroDebug_t *dbg = &dis_gyro_buff_debug[i];

            DIS_INFO("DIS DEBUG Frame[%d] user pts[%llu]us match id[%hu]\r\n", i, dbg->u64UserPts / 1000, dbg->u16MatchId);
            DIS_INFO(">>> Dis param <<<\n");
            DIS_INFO("Gyro Pts = %llu us\n", dbg->stParam.u64GyroPts / 1000);
            DIS_INFO("ShutterDuration = %lu\n", (unsigned long)dbg->stParam.u32ShutterDuration);
            DIS_INFO("FrameRate = %hu\n", dbg->stParam.u16FrameRate);
            DIS_INFO("InputWidth = %hu\n", dbg->stParam.u16InputWidth);
            DIS_INFO("InputHeight = %hu\n", dbg->stParam.u16InputHeight);
            DIS_INFO("OutputWidth = %hu\n", dbg->stParam.u16OutputWidth);
            DIS_INFO("OutputHeight = %hu\n", dbg->stParam.u16OutputHeight);
            DIS_INFO("OutputWidth = %hu\n", dbg->stParam.u16OutputWidth);
            DIS_INFO("MatrixOn = %hu\n", (u32)dbg->stParam.as32Matrix);
            for (j = 0; j < DIS_MATRIX_NUM; j++)
                DIS_INFO("%d\n", dbg->stParam.as32Matrix[j]);
        }
    }
}

int MHal_DIS_RegisterGyroHanderCallback(MHAL_DIS_GyroRegisterHander_t *pHander)
{
    if (!pHander->pGyroDisable || !pHander->pGyroEnable || !pHander->pGyroGetGyroRange || !pHander->pGyroGetAccelRange || !pHander->pGyroGetGyroSensitivity
        || !pHander->pGyroGetSampleRate || !pHander->pGyroReadAccelXyz || !pHander->pGyroReadFifocnt || !pHander->pGyroReadFifodata || !pHander->pGyroReadGyroXyz
        || !pHander->pGyroReadTemp || !pHander->pGyroResetFifo || !pHander->pGyroSetAccelRange || !pHander->pGyroSetDevMode || !pHander->pGyroSetGyroRange
        || !pHander->pGyroSetSampleRate || !pHander->pGyroGetAccelSensitivity)
    {
        DIS_ERR(350, "DRV_DIS_RegisterGyroHanderCallback Err found NULL pointer\r\n");
        return -1;
    }
    g_pstGyroHander = pHander;

    return 0;
}
EXPORT_SYMBOL(MHal_DIS_RegisterGyroHanderCallback);

int MHal_DIS_UnRegisterGyroHanderCallback(void)
{
    g_pstGyroHander = NULL;

    return 0;
}
EXPORT_SYMBOL(MHal_DIS_UnRegisterGyroHanderCallback);

int MHal_DIS_RegisterGetPtsCallback(MHAL_DIS_GetPts_fp pfnGetPts)
{
    pDisFuncGetPts = pfnGetPts;

    return 0;
}
EXPORT_SYMBOL(MHal_DIS_RegisterGetPtsCallback);

int MHAL_DIS_CreateDevice(u32 u32DevId, void **ppDevHandle)
{
    DrvDisDevice_t *pstDev;

    if (ppDevHandle == NULL)
    {
        DIS_ERR(391, "NULL Pointer\r\n");
        return 3;
    }

    *ppDevHandle = NULL;
    pstDev = CamOsMemAlloc(sizeof(DrvDisDevice_t));
    if (pstDev == NULL)
        return 3;

    pstDev->u32DevId = u32DevId;
    CamOsMutexInit(&pstDev->tLock);
    if (DRV_DIS_DevInitModule(pstDev))
    {
        DIS_ERR(408, "Init Module Fail\r\n");
        CamOsMemRelease(pstDev);
        return 3;
    }
    *ppDevHandle = pstDev;

    return 0;
}

int MHAL_DIS_DestroyDevice(void *pDevHandle)
{
    DrvDisDevice_t *pstDev = pDevHandle;

    if (pstDev == NULL)
        return 6;

    if (DRV_DIS_DevDeInitModule(pstDev))
        DIS_ERR(439, "DeInit Module Fail\r\n");
    CamOsMutexDestroy(&pstDev->tLock);
    CamOsMemRelease(pstDev);

    return 0;
}

int MHAL_DIS_Init(u32 u32DevId, int eDisType, MHAL_DIS_InitParam_t *pstInitParam, void **ppDevHandle)
{
    struct gyro_arg_sample_rate stSampleRate;

    if (g_pstGyroHander == NULL)
    {
        DIS_ERR(465, "Gyro hander not register\r\n");
        return 4;
    }
    if (MHAL_DIS_CreateDevice(u32DevId, ppDevHandle))
    {
        DIS_ERR(472, "MHAL_DIS_CreateDevice Fail\r\n");
        return 3;
    }
    if (DIS_Get_SysCurPts(&g_u64InitPts))
        DIS_ERR(477, "pFuncGetPts not register\r\n");
    if (pstInitParam == NULL)
    {
        DIS_ERR(482, "NULL Pointer\r\n");
        return 1;
    }

    dis_debug_flag[2] = 0;
    dis_debug_flag[0] = 0;
    dis_debug_flag[1] = 0;
    g_stInitParam = *pstInitParam;
    CamOsMutexInit(&g_stDisMutex);
    g_s32FirstFrameDone = 0;
    if (eDisType != 0)
    {
        DIS_INFO("!!!!!!!!!eDisType error init fail!!!\n");
        return 3;
    }

    g_stDevMode.fifo_mode = 1;
    g_stDevMode.fifo_type = GYROSENSOR_XG_FIFO_EN | GYROSENSOR_YG_FIFO_EN | GYROSENSOR_ZG_FIFO_EN;
    g_stSensitivity.num = 0;
    g_stSensitivity.den = 0;
    g_gyroSampleRate = 0;
    if (g_pstGyroHander->pGyroEnable())
    {
        DIS_INFO("!!!!!!!!!!!gyro_enable error!!\n");
        return 3;
    }
    if (g_pstGyroHander->pGyroGetGyroSensitivity(&g_stSensitivity))
    {
        DIS_INFO("!!!!!!!!!pGyroGetGyroSensitivity error!!!\n");
        return 3;
    }
    if (g_stSensitivity.den == 0)
    {
        DIS_INFO("!!!!!!!!!m_gyro_sensitivity.den error!!!\n");
        return 3;
    }
    if (g_pstGyroHander->pGyroGetSampleRate(&stSampleRate))
    {
        DIS_INFO("!!!!!!!!!pGyroGetSampleRateDiv error!!!\n");
        return 3;
    }
    g_gyroSampleRate = stSampleRate.rate;
    if (g_gyroSampleRate == 0)
    {
        DIS_INFO("!!!!!!!!!g_gyroSampleRate error!!!\n");
        return 3;
    }

    DRV_DIS_ALGO_Var_Init();
    DRV_DIS_ALGO_Logger_Init();
    DRV_DIS_ALGO_EIS_Param_Init(pstInitParam->u32FocalLengthX, pstInitParam->u32FocalLengthY, pstInitParam->u16CellWidth, pstInitParam->u16CellHeight,
                                g_stSensitivity.num, g_stSensitivity.den, g_gyroSampleRate);
    DRV_DIS_ALGO_Gyro_Param_Init();
    g_pstGyroHander->pGyroSetDevMode(g_stDevMode, &g_stFifoInfo);
    g_pFifoData = CamOsMemAlloc(g_stFifoInfo.max_fifo_cnt);
    if (g_pFifoData == NULL)
    {
        DIS_INFO("!!!!!!!!!CamOsMemAlloc fifo frame fail init fail!!!\n");
        return 3;
    }
    memset(g_pFifoData, 0, g_stFifoInfo.max_fifo_cnt);
    DIS_INFO("DIS Init Done max_fifo_cnt is %d per_data is %d gx start/end is [%d/%d], gy start/end is [%d/%d]\n", g_stFifoInfo.max_fifo_cnt, g_stFifoInfo.bytes_pre_data,
             g_stFifoInfo.gx_start, g_stFifoInfo.gx_end, g_stFifoInfo.gy_start, g_stFifoInfo.gy_end);

    return 0;
}
EXPORT_SYMBOL(MHAL_DIS_Init);

int MHAL_DIS_UpdateGyro(void *pDevHandle, MHAL_DIS_Param_t *pstParam)
{
    u16 u16FifoCnt = 0;
    u64 u64GyroPts = 0;
    int s32Interval = 0;
    int s32PtsDiff = 0;
    int s32DropFrame;
    int s32PtsDiffUs;
    u16 u16Offset, u16Step;
    int s32Fsync;
    int s32Ret = 0;

    if (g_pstGyroHander == NULL)
    {
        DIS_ERR(599, "Gyro hander not register\r\n");
        return 4;
    }

    CamOsMutexLock(&g_stDisMutex);
    if (g_pstGyroHander->pGyroReadFifocnt(&u16FifoCnt))
    {
        DIS_INFO("pGyroReadFifocnt fail\n");
        s32Ret = 1;
        goto EXIT;
    }
    if (u16FifoCnt > g_stFifoInfo.max_fifo_cnt - 10)
    {
        g_pstGyroHander->pGyroResetFifo();
        g_pstGyroHander->pGyroSetDevMode(g_stDevMode, &g_stFifoInfo);
        DIS_INFO("gyro fifo overflow reset gyro fifo, fifo_cnt_get=%d\n", u16FifoCnt);
        g_s32GyroReady = 0;
        g_u64LastUserPts = pstParam->u64GyroPts;
        g_u64LastGyroPts = 0;
        goto EXIT;
    }
    g_s32GyroReady = 1;
    if (u16FifoCnt % g_stFifoInfo.bytes_pre_data)
    {
        DIS_DBG(">>>>>>>>fifo count[%d] not multiples of [%d]!!!\n", u16FifoCnt, g_stFifoInfo.bytes_pre_data);
        if (g_pstGyroHander->pGyroReadFifocnt(&u16FifoCnt))
        {
            DIS_INFO("pGyroReadFifocnt fail\n");
            s32Ret = 1;
            goto EXIT;
        }
        DIS_DBG(">>>>>>>>fifo count new[%d]!!!\n", u16FifoCnt);
        if (u16FifoCnt > g_stFifoInfo.max_fifo_cnt - 10)
        {
            g_pstGyroHander->pGyroResetFifo();
            g_pstGyroHander->pGyroSetDevMode(g_stDevMode, &g_stFifoInfo);
            DIS_INFO("gyro fifo overflow reset gyro fifo, fifo_cnt_get=%d\n", u16FifoCnt);
            g_s32GyroReady = 0;
            g_u64LastUserPts = pstParam->u64GyroPts;
            g_u64LastGyroPts = 0;
            goto EXIT;
        }
        u16FifoCnt = u16FifoCnt / g_stFifoInfo.bytes_pre_data * g_stFifoInfo.bytes_pre_data;
    }

    if (g_s32FirstFrameDone == 0)
    {
        s32DropFrame = 1;
        g_s32FirstFrameDone = 1;
    }
    else
    {
        s64 s64Diff = pstParam->u64GyroPts - g_u64LastUserPts;

        if (s64Diff < 0)
            s64Diff = -s64Diff;
        s32PtsDiff = s64Diff / 1000;
        s32Interval = 1000 / pstParam->u16FrameRate;
        s32DropFrame = (s32PtsDiff + (s32Interval >> 1)) / s32Interval;
        if (s32DropFrame == 0)
            s32DropFrame = 1;
    }
    if (s32DropFrame * s32Interval * g_stFifoInfo.bytes_pre_data > g_stFifoInfo.max_fifo_cnt)
    {
        DIS_INFO("User pts err User PTS_diff[%d]ms drop_frame[%d]\n", s32PtsDiff, s32DropFrame);
        s32Ret = 3;
        goto EXIT;
    }
    if (DIS_Get_SysCurPts(&u64GyroPts))
    {
        DIS_INFO("DIS_Get_SysCurPts fail\n");
        s32Ret = 3;
        goto EXIT;
    }
    if (g_pstGyroHander->pGyroReadFifodata(g_pFifoData, u16FifoCnt))
    {
        DIS_INFO("pGyroReadFifodata fail\n");
        s32Ret = 1;
        goto EXIT;
    }
    if (u64GyroPts < pstParam->u64GyroPts)
    {
        DIS_INFO("ERR gyro_pts[%llu] smaller than user pts[%llu]\n", u64GyroPts, pstParam->u64GyroPts);
        s32Ret = 1;
        goto EXIT;
    }

    s32PtsDiffUs = u64GyroPts - pstParam->u64GyroPts;
    u16Offset = (s32PtsDiffUs * g_gyroSampleRate + 500000) / 1000000 * g_stFifoInfo.bytes_pre_data;
    u16Step = (u32)(s32Interval * g_gyroSampleRate) / 1000 * g_stFifoInfo.bytes_pre_data;
    DIS_DBG("gyro-pts is %llu user-pts is %llu gyro-pts diff [%llu]ms user-pts diff[%llu]ms\n", u64GyroPts, pstParam->u64GyroPts,
            (u64GyroPts - g_u64LastGyroPts) / 1000, (pstParam->u64GyroPts - g_u64LastUserPts) / 1000);
    DIS_DBG("Dis updata gyro index_offset[%d] fifo_cnt_get[%d] pts_diff_us[%d]\n", u16Offset, u16FifoCnt, s32PtsDiffUs);
    if (u16Offset > g_stFifoInfo.max_fifo_cnt)
    {
        DIS_INFO("frame lost to mutch index_offset[%d] max_fifo_cnt[%d]\n", u16Offset, g_stFifoInfo.max_fifo_cnt);
        u16Offset = g_stFifoInfo.max_fifo_cnt;
    }
    s32Fsync = DIS_Simulate_fsync(u16Offset, (u16)s32DropFrame, u16FifoCnt, u16Step);
    if (DRV_DIS_ALGO_Set_Gyro_Axis(pstParam->as32Matrix))
        DIS_INFO("UserMatrix is not correct, please check document!!\n");
    DRV_DIS_ALGO_Update_Logger_2(g_pFifoData, u16FifoCnt, 2, (u8)(s32DropFrame - 1), s32Fsync / g_stFifoInfo.bytes_pre_data, &g_stFifoInfo);
    g_u64LastUserPts = pstParam->u64GyroPts;
    g_u64LastGyroPts = u64GyroPts;

EXIT:
    CamOsMutexUnlock(&g_stDisMutex);

    return s32Ret;
}
EXPORT_SYMBOL(MHAL_DIS_UpdateGyro);

int MHAL_DIS_UpdateGME(void *pDevHandle, void *pstParam)
{
    DIS_ERR(742, "Not support GME!\r\n");

    return 0;
}
EXPORT_SYMBOL(MHAL_DIS_UpdateGME);

int MHAL_DIS_QuerySliceCnt(void *pDevHandle, MHAL_DIS_Param_t *pstParam, int s32UserSliceCnt, u16 *pu16RealSliceCnt)
{
    int i;
    int s32Range;
    int s32Cnt;
    u16 u16Height;

    if (g_pstGyroHander == NULL)
    {
        DIS_ERR(757, "Gyro hander not register\r\n");
        return 4;
    }
    if ((s32UserSliceCnt < 1) || (s32UserSliceCnt > DIS_MAX_SLICE_NUM))
    {
        DIS_ERR(763, "MHAL_DIS_QuerySliceCnt u16UserSliceCnt out of range\r\n");
        return 3;
    }

    s32Range = 1000 / pstParam->u16FrameRate;
    if (s32Range > DIS_MAX_SLICE_NUM)
        s32Range = DIS_MAX_SLICE_NUM;
    u16Height = (pstParam->u16InputHeight + 31) & ~31;
    for (i = 0; i != s32Range; i++)
    {
        s32Cnt = s32UserSliceCnt + i;
        if ((u32)s32Cnt <= DIS_MAX_SLICE_NUM)
        {
            if ((u16)((pstParam->u16InputHeight / s32Cnt + 31) & ~31) <= u16Height)
            {
                *pu16RealSliceCnt = s32Cnt;
                return 0;
            }
        }
        s32Cnt = s32UserSliceCnt - i;
        if (s32Cnt > 0)
        {
            if ((u16)((pstParam->u16InputHeight / s32Cnt + 31) & ~31) <= u16Height)
            {
                *pu16RealSliceCnt = s32Cnt;
                return 0;
            }
        }
    }
    DIS_ERR(796, "MHAL_DIS_QuerySliceCnt pu16RealSliceCnt match fail\r\n");

    return 3;
}
EXPORT_SYMBOL(MHAL_DIS_QuerySliceCnt);

int MHAL_DIS_CalMatrix(void *pDevHandle, MHAL_DIS_Param_t *pstParam, int s32SliceCnt, MHAL_DIS_Matrix_t *pstMatrix)
{
    int i;
    u32 u32RscStPtr;

    if (g_pstGyroHander == NULL)
    {
        DIS_ERR(811, "Gyro hander not register\r\n");
        return 4;
    }
    if (pstParam == NULL)
    {
        DIS_ERR(817, "NULL Pointer\r\n");
        return 1;
    }
    if (pstMatrix == NULL)
    {
        DIS_ERR(823, "NULL Pointer\r\n");
        return 1;
    }

    flag_suspend = pstParam->u16Suspend;
    if (g_s32GyroReady == 0)
    {
        CamOsPrintf("\0013\033[1;31m[%s @ %d]MHAL_DIS_CalMatrix gyro not ready!!!\n\033[m", __FUNCTION__, 844);
    }
    else if (flag_suspend == 0)
    {
        DIS_DBG("input(%d,%d) output(%d,%d) fps%d focal%d %d shutter%d\n", pstParam->u16InputWidth, pstParam->u16InputHeight, pstParam->u16OutputWidth, pstParam->u16OutputHeight,
                pstParam->u16FrameRate, pstParam->u32FocalLengthX, pstParam->u32FocalLengthY, pstParam->u32ShutterDuration);
        DRV_DIS_ALGO_Calc_Lim(g_stInitParam.u16TotalLines, s32SliceCnt, pstParam->u16InputWidth, pstParam->u16InputHeight, pstParam->u16OutputWidth, pstParam->u16OutputHeight);
        DRV_DIS_ALGO_Set_Frame_Rate(pstParam->u16FrameRate);
        DRV_DIS_ALGO_Set_Focal_Length(pstParam->u32FocalLengthX, pstParam->u32FocalLengthY);
        DRV_DIS_ALGO_Calc_Initial_Offset(&u32RscStPtr, g_stInitParam.u16VbLines, g_stInitParam.u32LineTime, pstParam->u32ShutterDuration, pstParam->u16InputHeight, pstParam->u16OutputHeight);
        DRV_DIS_ALGO_Calc_Rsc(u32RscStPtr, g_stInitParam.u16TotalLines, g_stInitParam.u32LineTime, s32SliceCnt);
        DIS_DBG("%s,resume\n", __FUNCTION__);
    }

    for (i = 0; i < s32SliceCnt; i++)
    {
        int m33[DIS_MATRIX_NUM];

        if (g_s32GyroReady)
        {
            DRV_DIS_ALGO_Calc_Matrix(i, m33, flag_suspend);
            m33[2] >>= 11;
            m33[5] >>= 11;
        }
        else
        {
            memset(m33, 0, sizeof(m33));
            m33[0] = 1 << 14;
            m33[4] = 1 << 14;
        }
        pstMatrix[i].as32Matrix[0] = m33[0];
        pstMatrix[i].as32Matrix[1] = m33[1];
        pstMatrix[i].as32Matrix[2] = m33[2];
        pstMatrix[i].as32Matrix[3] = m33[3];
        pstMatrix[i].as32Matrix[4] = m33[4];
        pstMatrix[i].as32Matrix[5] = m33[5];
        pstMatrix[i].as32Matrix[6] = m33[6];
        pstMatrix[i].as32Matrix[7] = m33[7];
        pstMatrix[i].as32Matrix[8] = m33[8];
    }

    if (dis_debug_flag[2])
    {
        memcpy(&dis_gyro_buff_debug[dis_gyro_buff_debug_count].stParam, pstParam, sizeof(MHAL_DIS_Param_t));
        dis_gyro_buff_debug_count++;
        if (dis_gyro_buff_debug_count >= DIS_DEBUG_FRAME_NUM)
            dis_gyro_buff_debug_count = 0;
        DIS_Debug_Dump();
    }

    return 0;
}
EXPORT_SYMBOL(MHAL_DIS_CalMatrix);

int MHAL_DIS_Deinit(void **ppDevHandle)
{
    if (g_pstGyroHander == NULL)
    {
        DIS_ERR(932, "Gyro hander not register\r\n");
        return 4;
    }

    CamOsMutexDestroy(&g_stDisMutex);
    g_pstGyroHander->pGyroDisable();
    if (MHAL_DIS_DestroyDevice(*ppDevHandle))
    {
        DIS_ERR(939, "MHAL_DIS_DestroyDevice Fail\r\n");
        return 3;
    }

    return 0;
}
EXPORT_SYMBOL(MHAL_DIS_Deinit);
