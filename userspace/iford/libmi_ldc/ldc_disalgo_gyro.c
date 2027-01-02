#include <sys/ioctl.h>

#include "ldc_print.h"

#include "cam_os_wrapper.h"
#include "gyro_ioctl.h"
#include "ldc_disalgo.h"
#include "ldc_genbin.h"
#include "mi_sys.h"

#define GYRO_FIFO_MARGIN   9
#define GYRO_READ_CNT_MAX  20
#define GYRO_PTS_DIFF_READ 500
#define GYRO_PTS_DIFF_LOOP 200
#define GYRO_PHASE_DELAY   2900

typedef struct LDC_DISALGO_GYRO_Dev_s
{
    MI_S32 gyro_is_ready;
    gyro_arg_dev_mode_info_t gyro_info;
    struct gyro_arg_sensitivity gyro_sensitivity;
    gyro_fifo_data_info_t gyro_fifo_frame;
    MI_U32 gyro_sample_rate;
    MI_U64 last_frame_pts;
    MI_S32 init_flag;
    MI_S32 drop_frame_num;
} LDC_DISALGO_GYRO_Dev_t;

static MI_BOOL g_bAlgoInited;

static MI_S32 _LDC_DISALGO_GYRO_GetSysCurPts(MI_U64 *pu64Pts)
{
    MI_U64 u64pts = 0;

    MI_SYS_GetCurPts(0, &u64pts);
    *pu64Pts = u64pts;
    return MI_SUCCESS;
}

static MI_S32 _LDC_DISALGO_GYRO_Register(LDC_DISALGO_Instance_t *pstInst)
{
    MI_S32 s32Ret;
    gyro_ioc_handle_t *pstGyroIoc = &pstInst->stGyroHandle;
    LDC_DISALGO_GYRO_Dev_t *pstGyroDev = pstInst->stGyroParam.pstGyroDevInfo;
    gyro_arg_sample_rate_t stGyroSampleRate = {0};

    pstGyroDev->gyro_info.dev_mode.fifo_mode = 1;
    pstGyroDev->gyro_info.dev_mode.fifo_type = GYROSENSOR_XG_FIFO_EN | GYROSENSOR_YG_FIFO_EN | GYROSENSOR_ZG_FIFO_EN;
    pstGyroDev->gyro_sensitivity.num = 0;
    pstGyroDev->gyro_sensitivity.den = 0;
    pstGyroDev->gyro_sample_rate = 0;

    if (pstGyroIoc->p_ioc_desc == NULL)
    {
        DBG_ERR("Gyro Hander Not Register\n");
        s32Ret = E_MI_ERR_UNEXIST;
        goto EXIT;
    }

    s32Ret = GYRO_IOC_CALL(pstGyroIoc, E_GYRO_IOC_GET_ACCEL_SENSITIVITY, &pstGyroDev->gyro_sensitivity);
    if (s32Ret != 0)
    {
        DBG_ERR("Gyro Get Sensitivity Fail\n");
        s32Ret = MI_ERR_LDC_FAIL;
        goto EXIT;
    }
    DBG_INFO("gyro_sensitivity.num=%d, gyro_sensitivity.den=%d\n", pstGyroDev->gyro_sensitivity.num,
             pstGyroDev->gyro_sensitivity.den);
    if (pstGyroDev->gyro_sensitivity.den == 0)
    {
        DBG_ERR("Catch Gyro Sensitivity Den = 0\n");
        s32Ret = MI_ERR_LDC_FAIL;
        goto EXIT;
    }

    s32Ret = GYRO_IOC_CALL(pstGyroIoc, E_GYRO_IOC_GET_SAMPLE_RATE, &stGyroSampleRate);
    if (s32Ret != 0)
    {
        DBG_ERR("Gyro Get Sample Rate Fail\n");
        s32Ret = MI_ERR_LDC_FAIL;
        goto EXIT;
    }
    pstGyroDev->gyro_sample_rate = stGyroSampleRate.rate;
    DBG_INFO("gyro_sample_rate=%d\n", pstGyroDev->gyro_sample_rate);
    if (pstGyroDev->gyro_sample_rate == 0)
    {
        DBG_ERR("Catch Gyro Sample Rate = 0\n");
        s32Ret = MI_ERR_LDC_FAIL;
        goto EXIT;
    }

    s32Ret = GYRO_IOC_CALL(pstGyroIoc, E_GYRO_IOC_SET_DEV_MODE, &pstGyroDev->gyro_info);
    if (s32Ret != 0)
    {
        DBG_ERR("Gyro Set Dev Mode Fail\n");
        s32Ret = MI_ERR_LDC_FAIL;
        goto EXIT;
    }
    if (pstGyroDev->gyro_info.fifo_info.max_fifo_cnt == 0)
    {
        DBG_ERR("Gyro setting value is ill: max_fifo_cnt[0]\n");
        s32Ret = MI_ERR_LDC_FAIL;
        goto EXIT;
    }

    pstGyroDev->gyro_fifo_frame.pfifo_data = CamOsMemAlloc(pstGyroDev->gyro_info.fifo_info.max_fifo_cnt);
    if (pstGyroDev->gyro_fifo_frame.pfifo_data == NULL)
    {
        s32Ret = MI_ERR_LDC_NOMEM;
        goto EXIT;
    }
    CamOsMemset(pstGyroDev->gyro_fifo_frame.pfifo_data, 0, pstGyroDev->gyro_info.fifo_info.max_fifo_cnt);
    return MI_SUCCESS;

EXIT:
    CamOsMemRelease(pstGyroDev);
    pstInst->stGyroParam.pstGyroDevInfo = NULL;
    return s32Ret;
}

static MI_S32 _LDC_DISALGO_GYRO_UnRegister(LDC_DISALGO_Instance_t *pstInst)
{
    LDC_DISALGO_GYRO_Dev_t *pstGyroDev = pstInst->stGyroParam.pstGyroDevInfo;

    if (pstGyroDev->gyro_fifo_frame.pfifo_data != NULL)
    {
        CamOsMemRelease(pstGyroDev->gyro_fifo_frame.pfifo_data);
        pstGyroDev->gyro_fifo_frame.pfifo_data = NULL;
    }
    return gyro_ioc_deinit(&pstInst->stGyroHandle);
}

static MI_S32 _LDC_DISALGO_GYRO_SetParam(LDC_DISALGO_Instance_t *pstInst, mi_ldc_DisAlgoAttr_t *pstDisAlgoAttr)
{
    MI_S32 s32Ret;
    MI_EIS_ALGO_INITPARAM_t *pstAlgoInitParam = &pstInst->stGyroParam.stAlgoInitParam;
    LDC_DISALGO_GYRO_Dev_t *pstGyroDev = pstInst->stGyroParam.pstGyroDevInfo;
    MI_LDC_BoundaryParam_t stBoundaryParam = {0};

    s32Ret = LDC_GENBIN_GetBoundaryParam(pstInst->pstChnInfo, &stBoundaryParam);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }

    pstAlgoInitParam->u16TotalLines = pstDisAlgoAttr->stEisAlgoAttr.u16TotalLines;
    pstAlgoInitParam->u16VbLines = pstDisAlgoAttr->stEisAlgoAttr.u16VbLines;
    pstAlgoInitParam->u16UserSliceCnt = pstDisAlgoAttr->stEisAlgoAttr.u32UserSliceNum;
    pstAlgoInitParam->u16InputWidth = pstDisAlgoAttr->stEisAlgoAttr.u16InputWidth;
    pstAlgoInitParam->u16InputHeight = pstDisAlgoAttr->stEisAlgoAttr.u16InputHeight;
    pstAlgoInitParam->u16OutputWidth = pstDisAlgoAttr->stEisAlgoAttr.u16OutputWidth;
    pstAlgoInitParam->u16OutputHeight = pstDisAlgoAttr->stEisAlgoAttr.u16OutputHeight;
    pstAlgoInitParam->u32RowTime = pstDisAlgoAttr->stEisAlgoAttr.u32RowTime;
    pstAlgoInitParam->u16BinningX = 1;
    pstAlgoInitParam->u16BinningY = 1;
    pstAlgoInitParam->eDebug_lv = mi_EIS_DEB_LEVL_ERR;
    pstAlgoInitParam->m_boundrary_info.max_x = stBoundaryParam.s32BoundaryRight;
    pstAlgoInitParam->m_boundrary_info.max_y = stBoundaryParam.s32BoundaryDown;
    pstAlgoInitParam->m_boundrary_info.min_x = stBoundaryParam.s32BoundaryLeft;
    pstAlgoInitParam->m_boundrary_info.min_y = stBoundaryParam.s32BoundaryUp;
    pstAlgoInitParam->m_boundrary_info.map_w = stBoundaryParam.s32BoundaryWidth;
    pstAlgoInitParam->m_boundrary_info.map_h = stBoundaryParam.s32BoundaryHeight;
    pstGyroDev->last_frame_pts = 0;
    pstGyroDev->init_flag = 0;
    pstGyroDev->drop_frame_num = 0;
    DBG_INFO("initParam:u16TotalLines[%hu], u16VbLines[%hu], u16UserSliceCnt[%hu], u16InputWidth[%hu], "
             "u16InputHeight[%hu], u16OutputWidth[%hu], u16OutputHeight[%hu], u32RowTime[%u], "
             "m_boundrary_info(min_x:%u min_y:%u max_x:%u max_y:%u map_w:%u map_h:%u)\n",
             pstAlgoInitParam->u16TotalLines, pstAlgoInitParam->u16VbLines, pstAlgoInitParam->u16UserSliceCnt,
             pstAlgoInitParam->u16InputWidth, pstAlgoInitParam->u16InputHeight, pstAlgoInitParam->u16OutputWidth,
             pstAlgoInitParam->u16OutputHeight, pstAlgoInitParam->u32RowTime, pstAlgoInitParam->m_boundrary_info.min_x,
             pstAlgoInitParam->m_boundrary_info.min_y, pstAlgoInitParam->m_boundrary_info.max_x,
             pstAlgoInitParam->m_boundrary_info.max_y, pstAlgoInitParam->m_boundrary_info.map_w,
             pstAlgoInitParam->m_boundrary_info.map_h);

    pstInst->stGyroParam.u32NeedBufSize = MI_EIS_ALGO_GetInfo(pstAlgoInitParam);
    if (pstInst->stGyroParam.u32NeedBufSize == 0)
    {
        DBG_ERR("fail to get valid buf size\n");
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    pstInst->stGyroParam.pBuf = CamOsMemAlloc(pstInst->stGyroParam.u32NeedBufSize);
    LDC_ASSERT(pstInst->stGyroParam.pBuf != NULL);

    pstInst->pEisAlgoHandle = MI_EIS_ALGO_Init(pstInst->stGyroParam.pBuf, pstInst->stGyroParam.u32NeedBufSize, pstAlgoInitParam);
    if (pstInst->pEisAlgoHandle == NULL)
    {
        DBG_ERR("Eis algo lib init fail\n");
        CamOsMemRelease(pstInst->stGyroParam.pBuf);
        pstInst->stGyroParam.pBuf = NULL;
        return MI_ERR_LDC_NULL_PTR;
    }
    pstInst->s32IMUCalibType = 0;
    pstInst->pstChnInfo->pstDisalgoInstance = pstInst;
    DBG_INFO("handle[%px]\n", pstInst->pEisAlgoHandle);
    return MI_SUCCESS;
}

static MI_S32 _LDC_DISALGO_GYRO_ResPrepare(LDC_DISALGO_GYRO_Param_t *pstGyroParam)
{
    LDC_DISALGO_GYRO_Dev_t *pstGyroDev = pstGyroParam->pstGyroDevInfo;

    pstGyroParam->stAlgoInitParam.m_gyro_info.u16Num = pstGyroDev->gyro_sensitivity.num;
    pstGyroParam->stAlgoInitParam.m_gyro_info.u16Den = pstGyroDev->gyro_sensitivity.den;
    pstGyroParam->stAlgoInitParam.m_gyro_info.u16Sample_rate = pstGyroDev->gyro_sample_rate;
    pstGyroParam->stAlgoInitParam.m_gyro_info.u16Phs_dly = GYRO_PHASE_DELAY;
    pstGyroParam->stAlgoRunParam.u8input_buf = pstGyroDev->gyro_fifo_frame.pfifo_data;
    pstGyroParam->stAlgoRunParam.m_gyro_fifo_info = (MI_EIS_ALGO_GYRO_ARG_FIFO_INFO_t *)&pstGyroDev->gyro_info.fifo_info;
    g_bAlgoInited = FALSE;
    return MI_SUCCESS;
}

static MI_EIS_DEB_LEVEL _LDC_DISALGO_GYRO_SetLogLevel(MI_EIS_DEB_LEVEL eLogLevel)
{
    static MI_EIS_DEB_LEVEL s_eLogLevel = mi_EIS_DEB_LEVL_ERR;

    if (s_eLogLevel != eLogLevel)
    {
        s_eLogLevel = eLogLevel;
    }
    return s_eLogLevel;
}

static MI_S32 _LDC_DISALGO_GYRO_UpdateData(LDC_DISALGO_Instance_t *pstInst, mi_ldc_DisEventData_t *pstDisData,
                                           mi_ldc_DisAlgoAttr_t *pstDisAlgoAttr)
{
    MI_S32 s32Ret;
    MI_EIS_ALGO_ERR eAlgoRet;
    MI_U16 u16FifoCntGet = 0;
    MI_U16 u16FifoCntGetOld;
    MI_S32 s32i;
    MI_U32 u32RefFps;
    MI_EIS_ALGO_FIFO_STATE eFifoState;
    MI_U64 u64GyroPts;
    MI_U64 u64GyroPtsOld = 0;
    MI_U64 u64GyroPts2;
    MI_U64 u64GyroPts2Old = 0;
    MI_U16 u16AlignFifoCnt;
    gyro_ioc_handle_t *pstGyroIoc = &pstInst->stGyroHandle;
    LDC_DISALGO_GYRO_Param_t *pstGyroParam = &pstInst->stGyroParam;
    LDC_DISALGO_GYRO_Dev_t *pstGyroDev = pstGyroParam->pstGyroDevInfo;
    mi_ldcEisAlgoAttr_t *pstEisAttr = &pstDisAlgoAttr->stEisAlgoAttr;

    pstGyroParam->stAlgoRunParam.u64frame_pts = pstDisData->u64Pts;
    pstGyroParam->stAlgoRunParam.u16FrameRate = pstEisAttr->u16FrameRate;
    pstGyroParam->stAlgoRunParam.u32FocalLengthX_pix = pstEisAttr->u32FocalLength_X;
    pstGyroParam->stAlgoRunParam.u32FocalLengthY_pix = pstEisAttr->u32FocalLength_Y;
    pstGyroParam->stAlgoRunParam.u32ShutterDuration = pstEisAttr->u32ShutterDuration;
    pstGyroParam->stAlgoRunParam.eDebug_lv = _LDC_DISALGO_GYRO_SetLogLevel(pstDisAlgoAttr->s32EisLogLevel);
    CamOsMemcpy(pstGyroParam->stAlgoRunParam.s32UserMatrix, pstEisAttr->as32UserMatrix,
                sizeof(pstGyroParam->stAlgoRunParam.s32UserMatrix));
    DBG_INFO("runParam:u16SuspendMatrix[%u], u16FrameRate[%u], u32FocalLengthX_pix[%u], u32FocalLengthY_pix[%u], "
             "u32ShutterDuration[%u], userMatrix[0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x]\n",
             pstGyroParam->stAlgoRunParam.u16SuspendMatrix, pstGyroParam->stAlgoRunParam.u16FrameRate,
             pstGyroParam->stAlgoRunParam.u32FocalLengthX_pix, pstGyroParam->stAlgoRunParam.u32FocalLengthY_pix,
             pstGyroParam->stAlgoRunParam.u32ShutterDuration, pstGyroParam->stAlgoRunParam.s32UserMatrix[0],
             pstGyroParam->stAlgoRunParam.s32UserMatrix[1], pstGyroParam->stAlgoRunParam.s32UserMatrix[2],
             pstGyroParam->stAlgoRunParam.s32UserMatrix[3], pstGyroParam->stAlgoRunParam.s32UserMatrix[4],
             pstGyroParam->stAlgoRunParam.s32UserMatrix[5], pstGyroParam->stAlgoRunParam.s32UserMatrix[6],
             pstGyroParam->stAlgoRunParam.s32UserMatrix[7], pstGyroParam->stAlgoRunParam.s32UserMatrix[8]);

    if (pstGyroParam->stAlgoRunParam.u32ShutterDuration == 0 || pstGyroParam->stAlgoInitParam.u32RowTime == 0
        || pstGyroParam->stAlgoInitParam.u16TotalLines == 0)
    {
        DBG_ERR("SensorInfo get failed!!! Current: u32ShutterDuration[%u], u32RowTime[%u], u16TotalLines[%u]\n",
                pstGyroParam->stAlgoRunParam.u32ShutterDuration, pstGyroParam->stAlgoInitParam.u32RowTime,
                pstGyroParam->stAlgoInitParam.u16TotalLines);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }
    u32RefFps = 1000000000 / (pstGyroParam->stAlgoInitParam.u32RowTime * pstGyroParam->stAlgoInitParam.u16TotalLines);
    if (u32RefFps > (MI_U32)pstGyroParam->stAlgoRunParam.u16FrameRate * 11 / 10
        || u32RefFps < (MI_U32)pstGyroParam->stAlgoRunParam.u16FrameRate * 9 / 10)
    {
        DBG_ERR("Current SensorInfo do not match standards. Rowtime: %u TotalLines: %d VbLines: %d Fps: %d\n",
                pstGyroParam->stAlgoInitParam.u32RowTime, pstGyroParam->stAlgoInitParam.u16TotalLines,
                pstGyroParam->stAlgoInitParam.u16VbLines, pstGyroParam->stAlgoRunParam.u16FrameRate);
        return MI_ERR_LDC_ILLEGAL_PARAM;
    }

    pstGyroParam->stAlgoRunParam.u16GyroIsReady = 0;
    s32Ret = GYRO_IOC_CALL(pstGyroIoc, E_GYRO_IOC_READ_FIFOCNT, &u16FifoCntGet);
    if (s32Ret != 0)
    {
        DBG_ERR("pGyroReadFifocnt fail\n");
        goto NOT_READY;
    }
    DBG_INFO("u16FifoCntGet=%d\n", u16FifoCntGet);

    /* Wait until one whole sample has just come in, so that its time is known */
    u16FifoCntGetOld = u16FifoCntGet;
    for (s32i = 0; s32i < GYRO_READ_CNT_MAX; s32i++)
    {
        _LDC_DISALGO_GYRO_GetSysCurPts(&u64GyroPts);
        s32Ret |= GYRO_IOC_CALL(pstGyroIoc, E_GYRO_IOC_READ_FIFOCNT, &u16FifoCntGet);
        _LDC_DISALGO_GYRO_GetSysCurPts(&u64GyroPts2);
        if (u16FifoCntGet >= pstGyroDev->gyro_info.fifo_info.max_fifo_cnt - GYRO_FIFO_MARGIN)
        {
            break;
        }
        if (u16FifoCntGet % pstGyroDev->gyro_info.fifo_info.bytes_pre_data == 0
            && u16FifoCntGet - u16FifoCntGetOld == pstGyroDev->gyro_info.fifo_info.bytes_pre_data
            && u64GyroPts2 - u64GyroPts <= GYRO_PTS_DIFF_READ && u64GyroPts2Old - u64GyroPtsOld <= GYRO_PTS_DIFF_READ
            && u64GyroPts - u64GyroPts2Old <= GYRO_PTS_DIFF_LOOP)
        {
            DBG_INFO("loop_cnt=%d,success=%d,fifo=%u,old_fifo=%u,diff=%d,pts=%llu,pts2=%llu\n", s32i, 1, u16FifoCntGet,
                     u16FifoCntGetOld, u16FifoCntGet - u16FifoCntGetOld, u64GyroPts, u64GyroPts2);
            break;
        }
        DBG_INFO("loop_cnt=%d,success=%d,fifo=%u,old_fifo=%u,diff=%d,pts=%llu,pts2=%llu,pts_old=%llu,pts2_old=%llu\n", s32i,
                 0, u16FifoCntGet, u16FifoCntGetOld, u16FifoCntGet - u16FifoCntGetOld, u64GyroPts, u64GyroPts2,
                 u64GyroPtsOld, u64GyroPts2Old);
        u16FifoCntGetOld = u16FifoCntGet;
        u64GyroPtsOld = u64GyroPts;
        u64GyroPts2Old = u64GyroPts2;
    }

    u16AlignFifoCnt = u16FifoCntGet;
    if (u16FifoCntGet % pstGyroDev->gyro_info.fifo_info.bytes_pre_data != 0)
    {
        _LDC_DISALGO_GYRO_GetSysCurPts(&u64GyroPts2);
        u16AlignFifoCnt = u16FifoCntGet / pstGyroDev->gyro_info.fifo_info.bytes_pre_data
                          * pstGyroDev->gyro_info.fifo_info.bytes_pre_data;
        DBG_INFO("fifocnt[%u] not align [%u], will force align as[%u]\n", u16FifoCntGet,
                 pstGyroDev->gyro_info.fifo_info.bytes_pre_data, u16AlignFifoCnt);
    }
    pstGyroDev->gyro_fifo_frame.data_cnt = u16AlignFifoCnt;
    pstGyroParam->stAlgoRunParam.u64gyro_pts = u64GyroPts2;

    if (u16AlignFifoCnt >= pstGyroDev->gyro_info.fifo_info.max_fifo_cnt - GYRO_FIFO_MARGIN)
    {
        GYRO_IOC_CALL(pstGyroIoc, E_GYRO_IOC_RESET_FIFO, 0);
        GYRO_IOC_CALL(pstGyroIoc, E_GYRO_IOC_SET_DEV_MODE, &pstGyroDev->gyro_info);
        pstGyroParam->stAlgoRunParam.u16GyroIsReady = 0;
        pstGyroParam->stAlgoRunParam.u64last_frame_pts = pstGyroParam->stAlgoRunParam.u64frame_pts;
        DBG_WRN("gyro fifo overflow reset gyro fifo, u16FifoCntGet=%d, max_fifo_cnt=%d\n", u16AlignFifoCnt,
                pstGyroDev->gyro_info.fifo_info.max_fifo_cnt);
        goto UPDATE;
    }

    pstGyroParam->stAlgoRunParam.u16GyroIsReady = 1;
    eFifoState = MI_EIS_CHECK_FIFO(pstInst->pEisAlgoHandle, &pstGyroParam->stAlgoRunParam);
    if (eFifoState == MI_EIS_FIFO_FULL)
    {
        DBG_ERR("MI_EIS_CHECK_FIFO fail\n");
        goto NOT_READY;
    }
    pstGyroParam->stAlgoRunParam.u16fifo_cnt_get = u16AlignFifoCnt;
    s32Ret |= GYRO_IOC_CALL(pstGyroIoc, E_GYRO_IOC_READ_FIFODATA, &pstGyroDev->gyro_fifo_frame);
    if (s32Ret != 0)
    {
        DBG_ERR("pGyroReadFifodata fail\n");
        goto NOT_READY;
    }
    if (pstGyroParam->stAlgoRunParam.u64gyro_pts < pstGyroParam->stAlgoRunParam.u64frame_pts)
    {
        DBG_ERR("ERR gyro_pts[%llu] smaller than user pts[%llu]\n", pstGyroParam->stAlgoRunParam.u64gyro_pts,
                pstGyroParam->stAlgoRunParam.u64frame_pts);
        goto NOT_READY;
    }
    goto UPDATE;

NOT_READY:
    pstGyroParam->stAlgoRunParam.u16GyroIsReady = 0;
UPDATE:
    eAlgoRet = MI_EIS_UPDATE_GYRO(pstInst->pEisAlgoHandle, &pstGyroParam->stAlgoRunParam);
    if (pstGyroParam->stAlgoRunParam.u16GyroIsReady == 1)
    {
        pstGyroParam->stAlgoRunParam.u64last_frame_pts = pstGyroParam->stAlgoRunParam.u64frame_pts;
        pstGyroDev->last_frame_pts = pstGyroParam->stAlgoRunParam.u64frame_pts;
    }
    if (eAlgoRet == MI_EIS_ERR_NONE)
    {
        return MI_SUCCESS;
    }
    return eAlgoRet;
}

static MI_S32 _LDC_DISALGO_GYRO_CalMatrix(LDC_DISALGO_Instance_t *pstInst, mi_ldc_DisEventData_t *pstDisData)
{
    MI_EIS_ALGO_ERR eAlgoErr;
    LDC_DISALGO_GYRO_Param_t *pstGyroParam = &pstInst->stGyroParam;

    CamOsMemset(pstDisData->as32Matrix, 0, sizeof(pstDisData->as32Matrix));
    CamOsMemset(pstDisData->stDisBlk, 0, sizeof(pstDisData->stDisBlk));
    pstGyroParam->stAlgoRunOutParam.steisMatrixs_ptr = (void *)pstDisData->as32Matrix;
    pstGyroParam->stAlgoRunOutParam.strsc_regions_ptr = (void *)pstDisData->stDisBlk;
    eAlgoErr = MI_EIS_ALGO_Run(pstInst->pEisAlgoHandle, &pstGyroParam->stAlgoRunOutParam);
    pstDisData->u32SliceNum = pstGyroParam->stAlgoRunOutParam.u16RealSliceCnt;
    if (eAlgoErr != MI_EIS_ERR_NONE && eAlgoErr != 0)
    {
        return MI_ERR_LDC_FAIL;
    }
    return MI_SUCCESS;
}

static MI_S32 _LDC_DISALGO_GYRO_InitAlgo(LDC_DISALGO_Instance_t *pstInst)
{
    MI_S32 s32Ret;

    pstInst->stGyroParam.pstGyroDevInfo = CamOsMemAlloc(sizeof(LDC_DISALGO_GYRO_Dev_t));
    LDC_ASSERT(pstInst->stGyroParam.pstGyroDevInfo != NULL);
    s32Ret = gyro_ioc_init(&pstInst->stGyroHandle);
    s32Ret |= _LDC_DISALGO_GYRO_Register(pstInst);
    DBG_INFO("Eisalgo init success\n");
    return s32Ret;
}

static void _LDC_DISALGO_GYRO_DeInitAlgo(LDC_DISALGO_Instance_t *pstInst)
{
    if (pstInst != NULL)
    {
        if (pstInst->stGyroParam.pstGyroDevInfo != NULL)
        {
            _LDC_DISALGO_GYRO_UnRegister(pstInst);
            CamOsMemRelease(pstInst->stGyroParam.pstGyroDevInfo);
            pstInst->stGyroParam.pstGyroDevInfo = NULL;
        }
        if (pstInst->stGyroParam.pBuf != NULL)
        {
            CamOsMemRelease(pstInst->stGyroParam.pBuf);
            pstInst->stGyroParam.pBuf = NULL;
            pstInst->pEisAlgoHandle = NULL;
        }
    }
    DBG_INFO("Eisalgo deinit\n");
}

MI_S32 LDC_DISALGO_GYRO_StartAlgo(LDC_DISALGO_Instance_t *pstInst, mi_ldc_DisAlgoAttr_t *pstDisalgoAttr)
{
    MI_S32 s32Ret;

    s32Ret = _LDC_DISALGO_GYRO_InitAlgo(pstInst);
    if (s32Ret != MI_SUCCESS)
    {
        return s32Ret;
    }
    _LDC_DISALGO_GYRO_ResPrepare(&pstInst->stGyroParam);
    DBG_INFO("Eisalgo start ops, dis type[%u]\n", pstInst->eDisMode);
    return MI_SUCCESS;
}

void LDC_DISALGO_GYRO_StopAlgo(LDC_DISALGO_Instance_t *pstInst)
{
    _LDC_DISALGO_GYRO_DeInitAlgo(pstInst);
    DBG_INFO("Eisalgo stop ops\n");
}

MI_S32 LDC_DISALGO_GYRO_CalMatrix(LDC_DISALGO_Instance_t *pstInst, mi_ldc_DisEventData_t *pstDisData,
                                  mi_ldc_DisAlgoAttr_t *pstDisAlgoAttr)
{
    MI_S32 s32Ret;

    if (g_bAlgoInited != TRUE)
    {
        s32Ret = _LDC_DISALGO_GYRO_SetParam(pstInst, pstDisAlgoAttr);
        if (s32Ret != MI_SUCCESS)
        {
            DBG_ERR("failed to _LDC_DISALGO_GYRO_SetParam, ret[0x%x]\n", s32Ret);
            return MI_ERR_LDC_FAIL;
        }
        g_bAlgoInited = TRUE;
    }
    s32Ret = _LDC_DISALGO_GYRO_UpdateData(pstInst, pstDisData, pstDisAlgoAttr);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("failed to LDC_EISALGO_UpdateGyro, ret[0x%x]\n", s32Ret);
        return MI_ERR_LDC_FAIL;
    }
    s32Ret = _LDC_DISALGO_GYRO_CalMatrix(pstInst, pstDisData);
    if (s32Ret != MI_SUCCESS)
    {
        DBG_ERR("failed to LDC_EISALGO_CalMatrix, ret[0x%x]\n", s32Ret);
        return MI_ERR_LDC_FAIL;
    }
    return MI_SUCCESS;
}
