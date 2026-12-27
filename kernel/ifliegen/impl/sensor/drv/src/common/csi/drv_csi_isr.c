#include "cam_os_wrapper.h"
#include "cam_proc_wrapper.h"
#include "drv_csi.h"
#include "drv_csi_isr.h"
#include "hal_csi_pub.h"
#include "sensor_macros.h"

u32 g_csiErrIntCount[3][15];

u32 g_csiRptIntCount[3][7];

s32 DRV_CSI_IsrIntRptShow(u32 nSnrPad, void *m)
{
    if (nSnrPad >= CSI_PAD_NUM)
        return -1;

    CamProcSeqPrintf(m, "%s\t: %d\n", "LINE_NUM", g_csiRptIntCount[nSnrPad][0]);
    CamProcSeqPrintf(m, "%s\t: %d\n", "FRAME_NUM", g_csiRptIntCount[nSnrPad][1]);
    CamProcSeqPrintf(m, "%s\t: %d\n", "SHORT_PKT", g_csiRptIntCount[nSnrPad][2]);
    CamProcSeqPrintf(m, "%s\t: %d\n", "VC3_DONE", g_csiRptIntCount[nSnrPad][3]);
    CamProcSeqPrintf(m, "%s\t: %d\n", "VC2_DONE", g_csiRptIntCount[nSnrPad][4]);
    CamProcSeqPrintf(m, "%s\t: %d\n", "VC1_DONE", g_csiRptIntCount[nSnrPad][5]);
    CamProcSeqPrintf(m, "%s\t: %d\n", "VC0_DONE", g_csiRptIntCount[nSnrPad][6]);
    CamProcSeqPrintf(m, "\n");

    return 0;
}

s32 DRV_CSI_IsrIntShow(u32 nSnrPad, void *m)
{
    if (nSnrPad >= CSI_PAD_NUM)
        return -1;

    CamProcSeqPrintf(m, "%s\t: %d\n", "DT", g_csiErrIntCount[nSnrPad][0]);
    CamProcSeqPrintf(m, "%s\t: %d\n", "PA_LENS", g_csiErrIntCount[nSnrPad][1]);
    CamProcSeqPrintf(m, "%s\t: %d\n", "PH_LENS", g_csiErrIntCount[nSnrPad][2]);
    CamProcSeqPrintf(m, "%s\t: %d\n", "ECC_ONEBIT", g_csiErrIntCount[nSnrPad][3]);
    CamProcSeqPrintf(m, "%s\t: %d\n", "FRAME_START", g_csiErrIntCount[nSnrPad][4]);
    CamProcSeqPrintf(m, "%s\t: %d\n", "FRAME_END", g_csiErrIntCount[nSnrPad][5]);
    CamProcSeqPrintf(m, "%s\t: %d\n", "ECC_TWOBIT", g_csiErrIntCount[nSnrPad][6]);
    CamProcSeqPrintf(m, "%s\t: %d\n", "CRC", g_csiErrIntCount[nSnrPad][7]);
    CamProcSeqPrintf(m, "%s\t: %d\n", "PA_WC_EQ0", g_csiErrIntCount[nSnrPad][8]);
    CamProcSeqPrintf(m, "%s\t: %d\n", "RAW10_LENS", g_csiErrIntCount[nSnrPad][9]);
    CamProcSeqPrintf(m, "%s\t: %d\n", "CON_FE", g_csiErrIntCount[nSnrPad][10]);
    CamProcSeqPrintf(m, "%s\t: %d\n", "CON_FS", g_csiErrIntCount[nSnrPad][11]);
    CamProcSeqPrintf(m, "%s\t: %d\n", "LE", g_csiErrIntCount[nSnrPad][12]);
    CamProcSeqPrintf(m, "%s\t: %d\n", "LS", g_csiErrIntCount[nSnrPad][13]);
    CamProcSeqPrintf(m, "%s\t: %d\n", "OVERRUN", g_csiErrIntCount[nSnrPad][14]);

    return 0;
}

s32 DRV_CSI_IsrHandler(u32 nSnrPad, void *para)
{
    u32 u32ErrClear = 0;
    u32 u32ErrStatus = 0;
    u32 u32RptClear = 0;
    u32 u32RptStatus = 0;

    if (!HAL_CSI_IsValidPad(nSnrPad))
        return 0;

    u32ErrStatus = HAL_CSI_MacGetErrorIntStatus(nSnrPad);
    u32RptStatus = HAL_CSI_MacGetRptIntStatus(nSnrPad);

    if (u32ErrStatus)
    {
        if (u32ErrStatus & (0x1 << 0))
        {
            u32ErrClear |= (0x1 << 0);
            g_csiErrIntCount[nSnrPad][0]++;
        }
        if (u32ErrStatus & (0x1 << 1))
        {
            u32ErrClear |= (0x1 << 1);
            g_csiErrIntCount[nSnrPad][1]++;
        }
        if (u32ErrStatus & (0x1 << 2))
        {
            u32ErrClear |= (0x1 << 2);
            g_csiErrIntCount[nSnrPad][2]++;
        }
        if (u32ErrStatus & (0x1 << 3))
        {
            u32ErrClear |= (0x1 << 3);
            g_csiErrIntCount[nSnrPad][3]++;
        }
        if (u32ErrStatus & (0x1 << 4))
        {
            u32ErrClear |= (0x1 << 4);
            g_csiErrIntCount[nSnrPad][4]++;
        }
        if (u32ErrStatus & (0x1 << 5))
        {
            u32ErrClear |= (0x1 << 5);
            g_csiErrIntCount[nSnrPad][5]++;
        }
        if (u32ErrStatus & (0x1 << 6))
        {
            u32ErrClear |= (0x1 << 6);
            g_csiErrIntCount[nSnrPad][6]++;
        }
        if (u32ErrStatus & (0x1 << 7))
        {
            u32ErrClear |= (0x1 << 7);
            g_csiErrIntCount[nSnrPad][7]++;
        }
        if (u32ErrStatus & (0x1 << 8))
        {
            u32ErrClear |= (0x1 << 8);
            g_csiErrIntCount[nSnrPad][8]++;
        }
        if (u32ErrStatus & (0x1 << 9))
        {
            u32ErrClear |= (0x1 << 9);
            g_csiErrIntCount[nSnrPad][9]++;
        }
        if (u32ErrStatus & (0x1 << 10))
        {
            u32ErrClear |= (0x1 << 10);
            g_csiErrIntCount[nSnrPad][10]++;
        }
        if (u32ErrStatus & (0x1 << 11))
        {
            u32ErrClear |= (0x1 << 11);
            g_csiErrIntCount[nSnrPad][11]++;
        }
        if (u32ErrStatus & (0x1 << 12))
        {
            u32ErrClear |= (0x1 << 12);
            g_csiErrIntCount[nSnrPad][12]++;
        }
        if (u32ErrStatus & (0x1 << 13))
        {
            u32ErrClear |= (0x1 << 13);
            g_csiErrIntCount[nSnrPad][13]++;
        }
        if (u32ErrStatus & (0x1 << 14))
        {
            u32ErrClear |= (0x1 << 14);
            g_csiErrIntCount[nSnrPad][14]++;
        }
    }

    if (u32RptStatus)
    {
        if (u32RptStatus & (0x1 << 0))
        {
            u32RptClear |= (0x1 << 0);
            g_csiRptIntCount[nSnrPad][0]++;
        }
        if (u32RptStatus & (0x1 << 1))
        {
            u32RptClear |= (0x1 << 1);
            g_csiRptIntCount[nSnrPad][1]++;
            DRV_CSI_DbgChkRecvSize(nSnrPad);
        }
        if (u32RptStatus & (0x1 << 2))
        {
            u32RptClear |= (0x1 << 2);
            g_csiRptIntCount[nSnrPad][2]++;
        }
        if (u32RptStatus & (0x1 << 3))
        {
            u32RptClear |= (0x1 << 3);
            g_csiRptIntCount[nSnrPad][3]++;
        }
        if (u32RptStatus & (0x1 << 4))
        {
            u32RptClear |= (0x1 << 4);
            g_csiRptIntCount[nSnrPad][4]++;
        }
        if (u32RptStatus & (0x1 << 5))
        {
            u32RptClear |= (0x1 << 5);
            g_csiRptIntCount[nSnrPad][5]++;
        }
        if (u32RptStatus & (0x1 << 6))
        {
            u32RptClear |= (0x1 << 6);
            g_csiRptIntCount[nSnrPad][6]++;
        }
    }

    HAL_CSI_MacClearErrorInt(nSnrPad, u32ErrClear);
    HAL_CSI_MacClearRptInt(nSnrPad, u32RptClear);

    return 0;
}
