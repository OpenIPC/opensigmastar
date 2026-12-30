#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "mi_common_datatype.h"
#include "sensor/mi_sensor_internal.h"
#include "../../drv/inc/csi/drv_csi.h"
#include "../../drv/inc/csi/drv_csi_isr.h"
#include "../../drv/inc/sensorif/drv_sensor_if.h"
#include "../inc/mi_sensor_debug.h"

#define MI_SENSOR_MIPI_NUM 3

MI_U32 g_u32CsiIntEn = 0xff;

MI_U32 g_u32CsiInfoEn = 0xff;

MI_S32 MI_SENSOR_DEBUG_SetCsiClk(MI_U32 u32Id, MI_U32 u32ClkRate)
{
    DRV_CSI_SetClkPreRate(u32Id, u32ClkRate);
    DRV_CSI_SetClkRate(u32Id, u32ClkRate);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_DEBUG_GetCsiClk(MI_U32 u32Id, MI_U32 *pu32ClkRate, void *m)
{
    DRV_CSI_GetClkRate(u32Id, pu32ClkRate, m);

    return MI_SUCCESS;
}

MI_U32 MI_SENSOR_DEBUG_GetCsiClkRateByIdx(MI_U32 u32Id, MI_U32 idx)
{
    return DRV_CSI_GetRateByIdx(u32Id, idx);
}

MI_U32 MI_SENSOR_DEBUG_GetCsiClkDfs(MI_U32 u32Id, MI_U8 *u8ExtClkNumerator, MI_U8 *u8ExtClkDenominator)
{
    return DRV_CSI_GetClkDfs(u32Id, u8ExtClkNumerator, u8ExtClkDenominator);
}

MI_S32 MI_SENSOR_DEBUG_SetCsiDbgMask(MI_U32 u32SnrPad, MI_U32 u32Mask)
{
    DRV_CSI_DbgSetMask(u32SnrPad, u32Mask);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_DEBUG_GetCsiDbgMask(void *m)
{
    DRV_CSI_DbgGetMask(m);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_DEBUG_SetCsiRptMask(MI_U32 u32SnrPad, MI_U32 u32Mask)
{
    DRV_CSI_RptSetMask(u32SnrPad, u32Mask);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_DEBUG_GetCsiRptMask(void *m)
{
    DRV_CSI_RptGetMask(m);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_DEBUG_SetCsiInts(MI_U32 u32CsiIntEn)
{
    g_u32CsiIntEn = u32CsiIntEn;

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_DEBUG_GetCsiInts(void *m)
{
    MI_U32 u32SnrPad;

    for (u32SnrPad = 0; u32SnrPad < MI_SENSOR_MIPI_NUM; u32SnrPad++)
    {
        if (g_u32CsiIntEn & (1 << u32SnrPad))
        {
            CamProcSeqPrintf(m, "== MIPI pad%d err ints==\n", u32SnrPad);
            DRV_CSI_ISR_IntShow(u32SnrPad, m);
            CamProcSeqPrintf(m, "== MIPI pad%d rtp ints==\n", u32SnrPad);
            DRV_CSI_ISR_IntRptShow(u32SnrPad, m);
            CamProcSeqPrintf(m, "\n");
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_DEBUG_SetCsiInfo(MI_U32 u32CsiInfoEn)
{
    g_u32CsiInfoEn = u32CsiInfoEn;

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_DEBUG_GetCsiInfo(void *m)
{
    MI_U32 u32SnrPad;

    for (u32SnrPad = 0; u32SnrPad < MI_SENSOR_MIPI_NUM; u32SnrPad++)
    {
        if (g_u32CsiInfoEn & (1 << u32SnrPad))
        {
            CamProcSeqPrintf(m, "== MIPI pad%d info==\n", u32SnrPad);
            DRV_CSI_DbgShowRecvSize(u32SnrPad, m);
            CamProcSeqPrintf(m, "\n");
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_DEBUG_GetSensorInfo(void *m)
{
    DRV_SENSOR_IF_ShowInfo(m);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_DEBUG_IrControl(MI_U32 u32SnrPad, void *m)
{
    DRV_SENSOR_IF_IrControl(u32SnrPad, m);

    return MI_SUCCESS;
}
