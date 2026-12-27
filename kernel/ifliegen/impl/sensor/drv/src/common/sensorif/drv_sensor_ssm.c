#include "cam_os_wrapper.h"
#include "mi_sensor_datatype.h"
#include "hal_sensor_if_pub.h"
#include "drv_sensor_if.h"
#include "sensorif_log.h"
#include "sensor_macros.h"

s32 DRV_SENSOR_IfSsmSnrPadToSsmId(u32 nSNRPadID, u32 *pSsmId)
{
    return 0;
}

s32 DRV_SENSOR_IfSetSlaveParam(u32 uPad, u32 uMode, u32 uClk, SsmTimingParam_t *pXvs, SsmTimingParam_t *pXhs)
{
    MI_SNR_Res_t pSnrRes;
    MI_U8 uIndex = 0;

    CamOsMemset(&pSnrRes, 0, sizeof(pSnrRes));
    if (DRV_SENSOR_IfGetCurRes(uPad, &uIndex, &pSnrRes) != 0)
    {
        SNR_LOG(SNR_LOG_ERR, "[%s] sensor get current resolution error!\n", __FUNCTION__);
        return -1;
    }

    pXhs->uLoSt = 0;
    pXhs->uLoEnd = 64;
    pXhs->uPeriod = pSnrRes.stOutputSize.u16Width;
    pXvs->uLoSt = 16;
    pXvs->uLoEnd = 16;
    pXvs->uPeriod = uClk / (pSnrRes.stOutputSize.u16Width * pSnrRes.u32MaxFps);

    return 0;
}

s32 DRV_SENSOR_IfSsmSlaveModeCtrl(u32 uPad, CUS_SLAVE_MODE_CTRL_ID_e eCtlId, void *pParam)
{
    s32 nRet = 0;

    return nRet;
}

s32 DRV_SENSOR_IfSsmInit(u32 nSNRPadID, u32 uMode, u32 uTrigger, CUS_MCLK_FREQ eMclk, CUS_SSM_TIMING_CFG *pXvs, CUS_SSM_TIMING_CFG *pXhs)
{
    return 0;
}

s32 DRV_SENSOR_IfSsmDeinit(u32 nSNRPadID)
{
    return 0;
}

s32 DRV_SENSOR_IfSsmEnableXvs(u32 nSNRPadID, u8 bEn)
{
    return 0;
}

s32 DRV_SENSOR_IfSsmSetXvs(u32 nSNRPadID, CUS_SSM_TIMING_CFG *pXvs)
{
    return 0;
}

s32 DRV_SENSOR_IfSsmSetXhs(u32 nSNRPadID, CUS_SSM_TIMING_CFG *pXhs)
{
    return 0;
}

s32 DRV_SENSOR_IfSsmReset(u32 nSNRPadID)
{
    return 0;
}
