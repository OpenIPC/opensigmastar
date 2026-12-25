#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "../../hal_common/drv_isp.h"
#include "../../hal_common/drv_isp_private.h"
#include "../../hal_common/drv_isp_work_pool.h"
#include "../../hal_common/ifado/hal_isp.h"
#include "../../hal_common/isplog.h"

static DRV_ISP_HANDLE g_pDrvIspHandle[1];

MS_S32 DRV_ISP_PROXY_TopIsp0Isr(int num, void *priv)
{
    IspIrqStatus_e eStatus = E_ISP_IRQ_NONE;

    if (!g_pDrvIspHandle[0])
    {
        return -1;
    }
    return DRV_ISP_ISR_Isr(0, g_pDrvIspHandle[0], 0, &eStatus) ? -1 : 0;
}

MS_S32 DRV_ISP_PROXY_Isp0Probe(MS_U32 u32DevId)
{
    g_pDrvIspHandle[u32DevId] = DRV_ISP_Open(u32DevId);
    ISPMID_DBG("[%s] Dev=%d, pHnd=0x%x\n", __FUNCTION__, u32DevId, g_pDrvIspHandle[u32DevId]);
    return 0;
}

MS_S32 DRV_ISP_PROXY_Isp0Remove(MS_U32 u32DevId)
{
    if (!g_pDrvIspHandle[u32DevId])
    {
        return -1;
    }
    DRV_ISP_Close(u32DevId, g_pDrvIspHandle[u32DevId]);
    g_pDrvIspHandle[u32DevId] = NULL;
    ISPMID_DBG("[%s], DrvIsp_Closed\n", __FUNCTION__);
    return 0;
}

MS_S32 DRV_ISP_PROXY_DriverInit(MS_U32 u32DevId)
{
    DRV_ISP_WORK_EarlyInit(u32DevId);
    return 0;
}

MS_S32 DRV_ISP_PROXY_DriverExit(MS_U32 u32DevId)
{
    DRV_ISP_WORK_FinalRelease(u32DevId);
    return 0;
}

MS_S32 DRV_ISP_PROXY_Isp0Suspend(MS_U32 u32DevId)
{
    HalIspDeinitSwIfWdma(((DrvIspHandle_t *)g_pDrvIspHandle[u32DevId])->hHalIspHnd);
    return 0;
}

MS_S32 DRV_ISP_PROXY_Isp0Resume(MS_U32 u32DevId)
{
    HalIspInitSwIfWdma(((DrvIspHandle_t *)g_pDrvIspHandle[u32DevId])->hHalIspHnd);
    return 0;
}
