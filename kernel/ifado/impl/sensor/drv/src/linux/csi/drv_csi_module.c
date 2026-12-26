#include "cam_os_wrapper.h"
#include "../../../inc/csi/drv_csi.h"
#include "../../../inc/csi/drv_csi_isr.h"
#include "../../../inc/csi/drv_csi_os.h"
#include "../../../../hal/pub/hal_csi_pub.h"
#include "../../../../hal/chip/ifado/inc/hal_csi.h"

#define CSI_IRQ_NUM 2

typedef struct
{
    u8 u8InitCnt;
    void *pHalHandle;
    int irq[CSI_IRQ_NUM];
} CsiDevData_t;

static CsiDevData_t g_stCsiDevData;

void DRV_CSI_ISR(int irq)
{
    DRV_CSI_ISR_IsrHandler(0, NULL);
    DRV_CSI_ISR_IsrHandler(2, NULL);
}

static void _DRV_CSI_MODULE_FreeIrq(void)
{
    u32 i;

    for (i = 0; i < CSI_IRQ_NUM; i++)
    {
        if (!g_stCsiDevData.irq[i])
            break;

        csi_free_irq(g_stCsiDevData.irq[i], &g_stCsiDevData);
        g_stCsiDevData.irq[i] = 0;
    }
}

int DRV_CSI_MODULE_Init(void)
{
    int ret = 0;
    u32 u32LaneNum = 0;
    char name[32];
    u32 i;
    u32 j;

    if (g_stCsiDevData.u8InitCnt)
        return 0;

    g_stCsiDevData.u8InitCnt++;

    ret = csi_devnode_init();
    if (ret)
        goto fail;

    CamOsPrintf(KERN_DEBUG "[CSI] sensor num:%u\n", CSI_PAD_NUM);

    for (i = 0; i < CSI_PAD_NUM; i++)
    {
        CamOsSnprintf(name, sizeof(name), "csi_sr%d_lane_num", i);
        ret = csi_of_property_read_u32(name, &u32LaneNum);
        if (ret)
            continue;
        if (u32LaneNum >= CSI_LANE_NUM)
        {
            CamOsPrintf("[CSI] %s %u is too big\n", name, u32LaneNum);
            continue;
        }

        HalCsiSetLaneNum(i, u32LaneNum);
        CamOsPrintf(KERN_DEBUG "[CSI] lane num:%hhu\n", (u8)u32LaneNum);

        CamOsSnprintf(name, sizeof(name), "csi_sr%d_lane_select", i);
        ret = csi_of_property_read_u32_array(name, g_au32CsiAnaLaneSelect[i], u32LaneNum + 1);
        if (!ret)
        {
            for (j = 0; j < u32LaneNum + 1; j++)
                CamOsPrintf(KERN_DEBUG "[CSI] %s:%u\n", name, g_au32CsiAnaLaneSelect[i][j]);
        }

        CamOsSnprintf(name, sizeof(name), "csi_sr%d_lane_pn_swap", i);
        ret = csi_of_property_read_u32_array(name, g_au32CsiAnaLanePnSwap[i], u32LaneNum + 1);
        if (!ret)
        {
            for (j = 0; j < u32LaneNum + 1; j++)
                CamOsPrintf(KERN_DEBUG "[CSI] %s:%u\n", name, g_au32CsiAnaLanePnSwap[i][j]);
        }
    }

    DRV_CSI_Init();

    for (i = 0; i < CSI_IRQ_NUM; i++)
    {
        g_stCsiDevData.irq[i] = csi_irq_of_parse_and_map(i);
        if (!g_stCsiDevData.irq[i])
            break;

        ret = csi_request_irq(g_stCsiDevData.irq[i], "CSI interrupt", &g_stCsiDevData);
        if (ret)
        {
            CamOsPrintf("Failed to request IRQ[%d]#%d\n", i, g_stCsiDevData.irq[i]);
            g_stCsiDevData.irq[i] = 0;
            goto fail_irq;
        }
    }

    ret = csi_register_misc_device();
    if (ret)
        goto fail_irq;

    return ret;

fail_irq:
    _DRV_CSI_MODULE_FreeIrq();
    DRV_CSI_Deinit();
fail:
    g_stCsiDevData.u8InitCnt--;
    return -1;
}

void DRV_CSI_MODULE_Deinit(void)
{
    if (!g_stCsiDevData.u8InitCnt)
        return;

    g_stCsiDevData.u8InitCnt--;

    csi_unregister_misc_device();
    _DRV_CSI_MODULE_FreeIrq();
    DRV_CSI_Deinit();
}
