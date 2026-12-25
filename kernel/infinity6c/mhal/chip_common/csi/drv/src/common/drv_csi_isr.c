#include "cam_os_wrapper.h"
#include "../../pub/drv_csi.h"
#include "../../../hal/infinity6c/inc/infinity6c_reg_csi2_mac_2lane.h"
#include "../../../hal/infinity6c/inc/infinity6c_reg_csi2_mac_4lane.h"
#include "../../../hal/infinity6c/inc/infinity6c_reg_dphy_ana_2lane.h"
#include "../../../hal/infinity6c/inc/infinity6c_reg_dphy_ana_4lane.h"
#include "../../../hal/infinity6c/inc/infinity6c_reg_dphy_dig_2lane.h"
#include "../../../hal/infinity6c/inc/infinity6c_reg_dphy_dig_4lane.h"
#include "../../../hal/infinity6c/inc/infinity6c_reg_csi2_mipi0.h"
#include "../../../hal/infinity6c/pub/hal_csi.h"

s32 DrvCsiIntShow(u32 nSnrPad, char *sBuf, unsigned int nStrLen);
s32 DrvCsiIsrHandler(u32 nSnrPad, void *para);

u32 csi_err_int_count[3][15];

u32 csi_rpt_int_count[3][7];

s32 DrvCsiIntShow(u32 nSnrPad, char *sBuf, unsigned int nStrLen)
{
    char *str = sBuf;

    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s\t: %d\n", "DT", csi_err_int_count[nSnrPad][0]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s\t: %d\n", "PA_LENS", csi_err_int_count[nSnrPad][1]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s\t: %d\n", "PH_LENS", csi_err_int_count[nSnrPad][2]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s\t: %d\n", "ECC_ONEBIT", csi_err_int_count[nSnrPad][3]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s\t: %d\n", "FRAME_START", csi_err_int_count[nSnrPad][4]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s\t: %d\n", "FRAME_END", csi_err_int_count[nSnrPad][5]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s\t: %d\n", "ECC_TWOBIT", csi_err_int_count[nSnrPad][6]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s\t: %d\n", "CRC", csi_err_int_count[nSnrPad][7]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s\t: %d\n", "PA_WC_EQ0", csi_err_int_count[nSnrPad][8]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s\t: %d\n", "RAW10_LENS", csi_err_int_count[nSnrPad][9]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s\t: %d\n", "CON_FE", csi_err_int_count[nSnrPad][10]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s\t: %d\n", "CON_FS", csi_err_int_count[nSnrPad][11]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s\t: %d\n", "LE", csi_err_int_count[nSnrPad][12]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s\t: %d\n", "LS", csi_err_int_count[nSnrPad][13]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s\t: %d\n", "OVERRUN", csi_err_int_count[nSnrPad][14]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s\t: %d\n", "LINE_NUM", csi_rpt_int_count[nSnrPad][0]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s\t: %d\n", "FRAME_NUM", csi_rpt_int_count[nSnrPad][1]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s\t: %d\n", "SHORT_PKT", csi_rpt_int_count[nSnrPad][2]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s\t: %d\n", "VC3_DONE", csi_rpt_int_count[nSnrPad][3]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s\t: %d\n", "VC2_DONE", csi_rpt_int_count[nSnrPad][4]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s\t: %d\n", "VC1_DONE", csi_rpt_int_count[nSnrPad][5]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s\t: %d\n", "VC0_DONE", csi_rpt_int_count[nSnrPad][6]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "\n");

    return (str - sBuf);
}

s32 DrvCsiIsrHandler(u32 nSnrPad, void *para)
{
    u32 u32ErrClear = 0;
    u32 u32ErrStatus = 0;
    u32 u32RptClear = 0;
    u32 u32RptStatus = 0;

    switch (nSnrPad)
    {
    case 0:
        u32ErrStatus = HalCsiMac4LaneGetErrorIntStatus(0);
        HalCsiMac4LaneMaskErrorInt(0, u32ErrStatus);
        u32RptStatus = HalCsiMac4LaneGetRptIntStatus(0);
        HalCsiMac4LaneMaskRptInt(0, u32RptStatus);
        break;
    case 2:
        u32ErrStatus = HalCsiMacGetErrorIntStatus(0);
        HalCsiMacMaskErrorInt(0, u32ErrStatus);
        u32RptStatus = HalCsiMacGetRptIntStatus(0);
        HalCsiMacMaskRptInt(0, u32RptStatus);
        break;
    default:
        return 0;
    }

    if (u32ErrStatus)
    {
        if (u32ErrStatus & (0x1 << 0))
        {
            u32ErrClear |= (0x1 << 0);
            csi_err_int_count[nSnrPad][0]++;
        }
        if (u32ErrStatus & (0x1 << 1))
        {
            u32ErrClear |= (0x1 << 1);
            csi_err_int_count[nSnrPad][1]++;
        }
        if (u32ErrStatus & (0x1 << 2))
        {
            u32ErrClear |= (0x1 << 2);
            csi_err_int_count[nSnrPad][2]++;
        }
        if (u32ErrStatus & (0x1 << 3))
        {
            u32ErrClear |= (0x1 << 3);
            csi_err_int_count[nSnrPad][3]++;
        }
        if (u32ErrStatus & (0x1 << 4))
        {
            u32ErrClear |= (0x1 << 4);
            csi_err_int_count[nSnrPad][4]++;
        }
        if (u32ErrStatus & (0x1 << 5))
        {
            u32ErrClear |= (0x1 << 5);
            csi_err_int_count[nSnrPad][5]++;
        }
        if (u32ErrStatus & (0x1 << 6))
        {
            u32ErrClear |= (0x1 << 6);
            csi_err_int_count[nSnrPad][6]++;
        }
        if (u32ErrStatus & (0x1 << 7))
        {
            u32ErrClear |= (0x1 << 7);
            csi_err_int_count[nSnrPad][7]++;
        }
        if (u32ErrStatus & (0x1 << 8))
        {
            u32ErrClear |= (0x1 << 8);
            csi_err_int_count[nSnrPad][8]++;
        }
        if (u32ErrStatus & (0x1 << 9))
        {
            u32ErrClear |= (0x1 << 9);
            csi_err_int_count[nSnrPad][9]++;
        }
        if (u32ErrStatus & (0x1 << 10))
        {
            u32ErrClear |= (0x1 << 10);
            csi_err_int_count[nSnrPad][10]++;
        }
        if (u32ErrStatus & (0x1 << 11))
        {
            u32ErrClear |= (0x1 << 11);
            csi_err_int_count[nSnrPad][11]++;
        }
        if (u32ErrStatus & (0x1 << 12))
        {
            u32ErrClear |= (0x1 << 12);
            csi_err_int_count[nSnrPad][12]++;
        }
        if (u32ErrStatus & (0x1 << 13))
        {
            u32ErrClear |= (0x1 << 13);
            csi_err_int_count[nSnrPad][13]++;
        }
        if (u32ErrStatus & (0x1 << 14))
        {
            u32ErrClear |= (0x1 << 14);
            csi_err_int_count[nSnrPad][14]++;
        }
    }

    if (u32RptStatus)
    {
        if (u32RptStatus & (0x1 << 0))
        {
            u32RptClear |= (0x1 << 0);
            csi_rpt_int_count[nSnrPad][0]++;
        }
        if (u32RptStatus & (0x1 << 1))
        {
            u32RptClear |= (0x1 << 1);
            csi_rpt_int_count[nSnrPad][1]++;
            DrvCsiDbgChkRecvSize(nSnrPad);
        }
        if (u32RptStatus & (0x1 << 2))
        {
            u32RptClear |= (0x1 << 2);
            csi_rpt_int_count[nSnrPad][2]++;
        }
        if (u32RptStatus & (0x1 << 3))
        {
            u32RptClear |= (0x1 << 3);
            csi_rpt_int_count[nSnrPad][3]++;
        }
        if (u32RptStatus & (0x1 << 4))
        {
            u32RptClear |= (0x1 << 4);
            csi_rpt_int_count[nSnrPad][4]++;
        }
        if (u32RptStatus & (0x1 << 5))
        {
            u32RptClear |= (0x1 << 5);
            csi_rpt_int_count[nSnrPad][5]++;
        }
        if (u32RptStatus & (0x1 << 6))
        {
            u32RptClear |= (0x1 << 6);
            csi_rpt_int_count[nSnrPad][6]++;
        }
    }

    switch (nSnrPad)
    {
    case 0:
        HalCsiMac4LaneClearErrorInt(0, u32ErrClear);
        HalCsiMac4LaneClearRptInt(0, u32RptClear);
        break;
    case 2:
        HalCsiMacClearErrorInt(0, u32ErrClear);
        HalCsiMacClearRptInt(0, u32RptClear);
        break;
    default:
        break;
    }

    return 0;
}
