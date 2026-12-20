#include "cam_os_wrapper.h"
#include "../../pub/drv_csi.h"
#include "../../../hal/mercury6/inc/Mercury6_reg_csi2_mac_2lane.h"
#include "../../../hal/mercury6/inc/Mercury6_reg_csi2_mac_4lane.h"
#include "../../../hal/mercury6/inc/Mercury6_reg_dphy_ana_2lane.h"
#include "../../../hal/mercury6/inc/Mercury6_reg_dphy_ana_4lane.h"
#include "../../../hal/mercury6/inc/Mercury6_reg_dphy_dig_2lane.h"
#include "../../../hal/mercury6/inc/Mercury6_reg_dphy_dig_4lane.h"
#include "../../../hal/mercury6/inc/Mercury6_reg_csi2_mipi0.h"
#include "../../../hal/mercury6/pub/hal_csi.h"
#include "../../inc/drv_csi_isr.h"

u32 csi_err_int_count[4][15];

s32 Drv_CSIIntShow(u32 nSnrPad, char *sBuf, unsigned int nStrLen)
{
    char *str = sBuf;

    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s            : %d\n", "ERR_INT_DT", csi_err_int_count[nSnrPad][0]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s            : %d\n", "ERR_INT_PA_LENS", csi_err_int_count[nSnrPad][1]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s            : %d\n", "ERR_INT_PH_LENS", csi_err_int_count[nSnrPad][2]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s            : %d\n", "ERR_INT_ECC_ONEBIT", csi_err_int_count[nSnrPad][3]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s            : %d\n", "ERR_INT_FRAME_START", csi_err_int_count[nSnrPad][4]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s            : %d\n", "ERR_INT_FRAME_END", csi_err_int_count[nSnrPad][5]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s            : %d\n", "ERR_INT_ECC_TWOBIT", csi_err_int_count[nSnrPad][6]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s            : %d\n", "ERR_INT_CRC", csi_err_int_count[nSnrPad][7]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s            : %d\n", "ERR_INT_PA_WC_EQ0", csi_err_int_count[nSnrPad][8]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s            : %d\n", "ERR_INT_RAW10_LENS", csi_err_int_count[nSnrPad][9]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s            : %d\n", "ERR_INT_CON_FE", csi_err_int_count[nSnrPad][10]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s            : %d\n", "ERR_INT_CON_FS", csi_err_int_count[nSnrPad][11]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s            : %d\n", "ERR_INT_LE", csi_err_int_count[nSnrPad][12]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s            : %d\n", "ERR_INT_LS", csi_err_int_count[nSnrPad][13]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "%s            : %d\n", "ERR_INT_OVERRUN", csi_err_int_count[nSnrPad][14]);
    str += CamOsSnprintf(str, nStrLen - (str - sBuf), "\n");

    return (str - sBuf);
}

s32 Drv_CSIISR(u32 nSnrPad, void *para)
{
    u32 err_status = 0;
    u32 err_clear = 0;

    switch (nSnrPad)
    {
    case 0:
        err_status = HalCsiMac4Lane_GetErrorIntStatus(0);
        HalCsiMac4Lane_MaskErrorInt(0, err_status);
        break;
    case 1:
        err_status = HalCsiMac4Lane_GetErrorIntStatus(1);
        HalCsiMac4Lane_MaskErrorInt(1, err_status);
        break;
    case 2:
        err_status = HalCsiMac_GetErrorIntStatus(0);
        HalCsiMac_MaskErrorInt(0, err_status);
        break;
    case 3:
        err_status = HalCsiMac_GetErrorIntStatus(1);
        HalCsiMac_MaskErrorInt(1, err_status);
        break;
    default:
        break;
    }

    if (err_status)
    {
        if (err_status & (0x1 << 0))
        {
            err_clear |= (0x1 << 0);
            csi_err_int_count[nSnrPad][0]++;
        }
        if (err_status & (0x1 << 1))
        {
            err_clear |= (0x1 << 1);
            csi_err_int_count[nSnrPad][1]++;
        }
        if (err_status & (0x1 << 2))
        {
            err_clear |= (0x1 << 2);
            csi_err_int_count[nSnrPad][2]++;
        }
        if (err_status & (0x1 << 3))
        {
            err_clear |= (0x1 << 3);
            csi_err_int_count[nSnrPad][3]++;
        }
        if (err_status & (0x1 << 4))
        {
            err_clear |= (0x1 << 4);
            csi_err_int_count[nSnrPad][4]++;
        }
        if (err_status & (0x1 << 5))
        {
            err_clear |= (0x1 << 5);
            csi_err_int_count[nSnrPad][5]++;
        }
        if (err_status & (0x1 << 6))
        {
            err_clear |= (0x1 << 6);
            csi_err_int_count[nSnrPad][6]++;
        }
        if (err_status & (0x1 << 7))
        {
            err_clear |= (0x1 << 7);
            csi_err_int_count[nSnrPad][7]++;
        }
        if (err_status & (0x1 << 8))
        {
            err_clear |= (0x1 << 8);
            csi_err_int_count[nSnrPad][8]++;
        }
        if (err_status & (0x1 << 9))
        {
            err_clear |= (0x1 << 9);
            csi_err_int_count[nSnrPad][9]++;
        }
        if (err_status & (0x1 << 10))
        {
            err_clear |= (0x1 << 10);
            csi_err_int_count[nSnrPad][10]++;
        }
        if (err_status & (0x1 << 11))
        {
            err_clear |= (0x1 << 11);
            csi_err_int_count[nSnrPad][11]++;
        }
        if (err_status & (0x1 << 12))
        {
            err_clear |= (0x1 << 12);
            csi_err_int_count[nSnrPad][12]++;
        }
        if (err_status & (0x1 << 13))
        {
            err_clear |= (0x1 << 13);
            csi_err_int_count[nSnrPad][13]++;
        }
        if (err_status & (0x1 << 14))
        {
            err_clear |= (0x1 << 14);
            csi_err_int_count[nSnrPad][14]++;
        }
    }

    switch (nSnrPad)
    {
    case 0:
        HalCsiMac4Lane_ClearErrorInt(0, err_clear);
        break;
    case 1:
        HalCsiMac4Lane_ClearErrorInt(1, err_clear);
        break;
    case 2:
        HalCsiMac_ClearErrorInt(0, err_clear);
        break;
    case 3:
        HalCsiMac_ClearErrorInt(1, err_clear);
        break;
    default:
        break;
    }

    return 0;
}
