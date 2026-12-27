#include "cam_os_wrapper.h"
#include "drv_csi.h"
#include "drv_csi_isr.h"
#include "drv_csi_os.h"
#include "reg_csi2_mac_common.h"
#include "reg_dphy_ana_common.h"
#include "reg_dphy_dig_common.h"
#include "reg_csi2_mipi0.h"
#include "hal_csi_pub.h"
#include "hal_csi.h"
#include "sensor_macros.h"

#define BANK_TO_ADDR32(b) ((b) << 9)
#define CSI_BANK_SIZE     0x200
#define CSI_1LANE_GROUP_NUM 0
#define CSI_2LANE_GROUP_NUM 1
#define CSI_4LANE_GROUP_NUM 1
#define CSI_GROUP_NUM     (CSI_1LANE_GROUP_NUM + CSI_2LANE_GROUP_NUM + CSI_4LANE_GROUP_NUM)

void DRV_CSI_DeInitBank(void)
{
    u32 iloop;

    for (iloop = 0; iloop < CSI_GROUP_NUM; iloop++)
    {
        DRV_CSI_SensorIoUnmap((void *)g_ptAna[iloop]);
        DRV_CSI_SensorIoUnmap((void *)g_ptDig[iloop]);
        DRV_CSI_SensorIoUnmap((void *)g_ptMac[iloop]);
    }

    DRV_CSI_SensorIoUnmap((void *)g_ptMipiAtop[0]);
}

void DRV_CSI_InitBank(u32 u32IoPhyBase)
{
    u32 iloop;
    u32 u4Bank;
    u32 uPid;

    for (iloop = 0, u4Bank = 0; iloop < CSI_GROUP_NUM; iloop++)
    {
        uPid = u32IoPhyBase + BANK_TO_ADDR32(g_au32CsiBanks[u4Bank]);
        g_ptAna[iloop] = DRV_CSI_SensorIoremap(uPid, CSI_BANK_SIZE);
        u4Bank++;
        uPid = u32IoPhyBase + BANK_TO_ADDR32(g_au32CsiBanks[u4Bank]);
        g_ptDig[iloop] = DRV_CSI_SensorIoremap(uPid, CSI_BANK_SIZE);
        u4Bank++;
        uPid = u32IoPhyBase + BANK_TO_ADDR32(g_au32CsiBanks[u4Bank]);
        g_ptMac[iloop] = DRV_CSI_SensorIoremap(uPid, CSI_BANK_SIZE);
        u4Bank++;
    }

    uPid = u32IoPhyBase + BANK_TO_ADDR32(g_au32CsiAtopBanks[0]);
    g_ptMipiAtop[0] = DRV_CSI_SensorIoremap(uPid, CSI_BANK_SIZE);
}

void DRV_CSI_Isr(void)
{
    u32 nSnrPad;

    for (nSnrPad = 0; nSnrPad < CSI_PAD_NUM; nSnrPad++)
        DRV_CSI_IsrHandler(nSnrPad, NULL);
}

unsigned int DRV_CSI_Get1LaneGroupNum(void)
{
    return CSI_1LANE_GROUP_NUM;
}

unsigned int DRV_CSI_Get2LaneGroupNum(void)
{
    return CSI_2LANE_GROUP_NUM;
}

unsigned int DRV_CSI_Get4LaneGroupNum(void)
{
    return CSI_4LANE_GROUP_NUM;
}

unsigned int DRV_CSI_GetCsiMaxSensorNum(void)
{
    return CSI_PAD_NUM;
}

u32 *DRV_CSI_GetAnaLaneSwap(unsigned int num)
{
    return g_au32CsiAnaLaneSelect[num];
}

u32 *DRV_CSI_GetAnaPnSwap(unsigned int num)
{
    return g_au32CsiAnaLanePnSwap[num];
}
