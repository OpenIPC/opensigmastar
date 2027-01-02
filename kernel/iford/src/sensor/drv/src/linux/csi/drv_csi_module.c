#include "cam_os_wrapper.h"
#include "../../../inc/csi/drv_csi.h"
#include "../../../inc/csi/drv_csi_isr.h"
#include "../../../inc/csi/drv_csi_os.h"
#include "../../../inc/sensorif/drv_sensor_os.h"
#include "../../../../hal/pub/hal_csi_pub.h"
#include "../../../../hal/chip/iford/inc/hal_csi.h"

#define CSI_BANK_SIZE              0x200
#define CSI_BANK_TO_PHYS(base, bk) ((base) + ((bk) << 9))

void DrvCsiDeInitBank(void)
{
    u32 i;

    for (i = 0; i < 2; i++)
    {
        SensorIoUnmap((void *)g_ptAna[i]);
        SensorIoUnmap((void *)g_ptDig[i]);
        SensorIoUnmap((void *)g_ptMac[i]);
    }

    SensorIoUnmap((void *)g_ptMipiAtop[0]);
}

void DrvCsiInitBank(u32 u32IoPhyBase)
{
    u32 i;
    u32 u32Idx = 0;

    for (i = 0; i < 2; i++)
    {
        g_ptAna[i] = SensorIoremap(CSI_BANK_TO_PHYS(u32IoPhyBase, g_au32CsiBanks[u32Idx++]), CSI_BANK_SIZE);
        g_ptDig[i] = SensorIoremap(CSI_BANK_TO_PHYS(u32IoPhyBase, g_au32CsiBanks[u32Idx++]), CSI_BANK_SIZE);
        g_ptMac[i] = SensorIoremap(CSI_BANK_TO_PHYS(u32IoPhyBase, g_au32CsiBanks[u32Idx++]), CSI_BANK_SIZE);
    }

    g_ptMipiAtop[0] = SensorIoremap(CSI_BANK_TO_PHYS(u32IoPhyBase, g_au32CsiAtopBanks[0]), CSI_BANK_SIZE);
}

void Csi_ISR(void)
{
    DRV_CSI_ISR_IsrHandler(0, NULL);
    DRV_CSI_ISR_IsrHandler(1, NULL);
    DRV_CSI_ISR_IsrHandler(2, NULL);
}

unsigned int Get1LaneGroupNum(void)
{
    return 0;
}

unsigned int Get2LaneGroupNum(void)
{
    return 1;
}

unsigned int Get4LaneGroupNum(void)
{
    return 1;
}

unsigned int GetCsiMaxSensorNum(void)
{
    return CSI_PAD_NUM;
}

u32 *GetAnaLaneSwap(unsigned int num)
{
    return g_au32CsiAnaLaneSelect[num];
}

u32 *GetAnaPnSwap(unsigned int num)
{
    return g_au32CsiAnaLanePnSwap[num];
}
