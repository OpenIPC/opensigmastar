#include <linux/string.h>
#include <linux/kernel.h>
#include "cam_fs_wrapper.h"
#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"
#include "mi_sensor_datatype.h"
#include "mi_debug.h"
#include "../../interface/include/internal/kernel/mi_print.h"
#include "../common/hal_common/mhal_common.h"
#include "../sys/hal_common/mhal_cmdq.h"
#include "../../interface/include/sys/mi_sys_internal_rel.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../sensor/mi/inc/mi_syscfg_sensor_datatype.h"
#include "../../interface/include/sensor/drv_ss_cus_sensor.h"
#include "../sensor/hal/pub/hal_sensor_if_pub.h"
#include "../sensor/hal/chip/ifado/inc/hal_sensor_if.h"
#include "../sensor/drv/inc/sensorif/drv_sensor_if.h"
#include "../../interface/include/sensor/mi_sensor_internal.h"
#include "../sensor/mi/inc/mi_sensor_impl_datatype.h"
#include "../../interface/include/internal/kernel/mi_common_internal.h"
#include "hal_debug.h"

extern MI_SENSOR_IMPL_ModDbgParams_t **g_pstSnrModDbgParam;

static void _HAL_SENSOR_DEBUG_CsiClkGet(CamProcSeqFile_t *m, int id);
static void _HAL_SENSOR_DEBUG_CsiClkSet(char *u8Buf, int nLen, int id);
static void _HAL_SENSOR_DEBUG_CsiClk0Show(CamProcSeqFile_t *m, void *v);
static void _HAL_SENSOR_DEBUG_CsiClk0Store(char *u8Buf, int nLen, void *v);
static void _HAL_SENSOR_DEBUG_CsiClk1Show(CamProcSeqFile_t *m, void *v);
static void _HAL_SENSOR_DEBUG_CsiClk1Store(char *u8Buf, int nLen, void *v);
static void _HAL_SENSOR_DEBUG_CsiDbgMaskShow(CamProcSeqFile_t *m, void *v);
static void _HAL_SENSOR_DEBUG_CsiDbgMaskStore(char *u8Buf, int nLen, void *v);
static void _HAL_SENSOR_DEBUG_CsiRptMaskShow(CamProcSeqFile_t *m, void *v);
static void _HAL_SENSOR_DEBUG_CsiRptMaskStore(char *u8Buf, int nLen, void *v);
static void _HAL_SENSOR_DEBUG_CsiIntsShow(CamProcSeqFile_t *m, void *v);
static void _HAL_SENSOR_DEBUG_CsiIntsStore(char *u8Buf, int nLen, void *v);
static void _HAL_SENSOR_DEBUG_CsiInfoShow(CamProcSeqFile_t *m, void *v);
static void _HAL_SENSOR_DEBUG_CsiInfoStore(char *u8Buf, int nLen, void *v);
static void _HAL_SENSOR_DEBUG_SensorInfoShow(CamProcSeqFile_t *m, void *v);

MI_U32 g_initHalSensorProc;

CamProcEntry_t *g_pRootSensorHalDir;

static void _HAL_SENSOR_DEBUG_SensorInfoShow(CamProcSeqFile_t *m, void *v)
{
    if ((*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_GetSensorInfo == (void *)0)
    {
        DBG_ERR(268, "MI_SENSOR_DEBUG_GetSensorInfo %p err \n", (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_GetSensorInfo);
    }
    (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_GetSensorInfo(m);
    return;
}

static void _HAL_SENSOR_DEBUG_CsiInfoShow(CamProcSeqFile_t *m, void *v)
{
    if ((*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_GetCsiInfo == (void *)0)
    {
        DBG_ERR(235, "MI_SENSOR_DEBUG_GetCsiInfo %p err \n", (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_GetCsiInfo);
    }
    (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_GetCsiInfo(m);
    return;
}

static void _HAL_SENSOR_DEBUG_CsiIntsShow(CamProcSeqFile_t *m, void *v)
{
    if ((*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_GetCsiInts == (void *)0)
    {
        DBG_ERR(202, "MI_SENSOR_DEBUG_GetCsiInts %p err \n", (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_GetCsiInts);
    }
    (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_GetCsiInts(m);
    return;
}

static void _HAL_SENSOR_DEBUG_CsiRptMaskShow(CamProcSeqFile_t *m, void *v)
{
    if ((*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_GetCsiRptMask == (void *)0)
    {
        DBG_ERR(167, "MI_SENSOR_DEBUG_GetCsiRptMask %p err \n", (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_GetCsiRptMask);
    }
    (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_GetCsiRptMask(m);
    return;
}

static void _HAL_SENSOR_DEBUG_CsiDbgMaskShow(CamProcSeqFile_t *m, void *v)
{
    if ((*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_GetCsiDbgMask == (void *)0)
    {
        DBG_ERR(132, "MI_SENSOR_DEBUG_GetCsiDbgMask %p err \n", (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_GetCsiDbgMask);
    }
    (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_GetCsiDbgMask(m);
    return;
}

static void _HAL_SENSOR_DEBUG_CsiInfoStore(char *u8Buf, int nLen, void *v)
{
    s32 sts32;
    MI_U32 stU32;
    char cVals[128];

    cVals[0] = 0;
    cVals[1] = 0;
    cVals[2] = 0;
    cVals[3] = 0;
    memset(cVals + 4, 0, 0x7c);
    if (nLen > 0x7e)
    {
        nLen = 0x7f;
    }
    stU32 = 0xff;
    CamOsMemcpy(cVals, u8Buf, nLen);
    cVals[nLen] = 0;
    sts32 = CamOsSscanf(cVals, "%u", &stU32);
    if (sts32 == 1)
    {
        if ((*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_SetCsiInfo == (void *)0)
        {
            DBG_ERR(257, "MI_SENSOR_DEBUG_SetCsiInfo %p err\n", (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_SetCsiInfo);
        }
        else
        {
            (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_SetCsiInfo(stU32);
        }
    }
    else
    {
        CamOsPrintf(": %s is not in hex or decimal form.\n", cVals);
    }
    return;
}

static void _HAL_SENSOR_DEBUG_CsiIntsStore(char *u8Buf, int nLen, void *v)
{
    s32 sts32;
    MI_U32 stU32;
    char cVals[128];

    cVals[0] = 0;
    cVals[1] = 0;
    cVals[2] = 0;
    cVals[3] = 0;
    memset(cVals + 4, 0, 0x7c);
    if (nLen > 0x7e)
    {
        nLen = 0x7f;
    }
    stU32 = 0xff;
    CamOsMemcpy(cVals, u8Buf, nLen);
    cVals[nLen] = 0;
    sts32 = CamOsSscanf(cVals, "%u", &stU32);
    if (sts32 == 1)
    {
        if ((*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_SetCsiInts == (void *)0)
        {
            DBG_ERR(224, "MI_SENSOR_DEBUG_SetCsiInts %p err\n", (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_SetCsiInts);
        }
        else
        {
            (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_SetCsiInts(stU32);
        }
    }
    else
    {
        CamOsPrintf(": %s is not in hex or decimal form.\n", cVals);
    }
    return;
}

static void _HAL_SENSOR_DEBUG_CsiRptMaskStore(char *u8Buf, int nLen, void *v)
{
    s32 sts32;
    MI_U32 stU32;
    MI_U32 stU322;
    char cVals[128];

    cVals[0] = 0;
    cVals[1] = 0;
    cVals[2] = 0;
    cVals[3] = 0;
    memset(cVals + 4, 0, 0x7c);
    if (nLen > 0x7e)
    {
        nLen = 0x7f;
    }
    stU322 = 0xffff;
    stU32 = 0;
    CamOsMemcpy(cVals, u8Buf, nLen);
    cVals[nLen] = 0;
    sts32 = CamOsSscanf(cVals, "%d %x", &stU32, &stU322);
    if (sts32 == 2)
    {
        CamOsPrintf("SensorPad: %d, NewMask: 0x%X\n", stU32, stU322);
        if ((*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_SetCsiRptMask == (void *)0)
        {
            DBG_ERR(191, "MI_SENSOR_DEBUG_SetCsiRptMask %p err\n", (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_SetCsiRptMask);
        }
        else
        {
            (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_SetCsiRptMask(stU32, stU322);
        }
    }
    else
    {
        CamOsPrintf(": %s is not in hex or decimal form.\n", cVals);
    }
    return;
}

static void _HAL_SENSOR_DEBUG_CsiDbgMaskStore(char *u8Buf, int nLen, void *v)
{
    s32 sts32;
    MI_U32 stU32;
    MI_U32 stU322;
    char cVals[128];

    cVals[0] = 0;
    cVals[1] = 0;
    cVals[2] = 0;
    cVals[3] = 0;
    memset(cVals + 4, 0, 0x7c);
    if (nLen > 0x7e)
    {
        nLen = 0x7f;
    }
    stU322 = 0xffff;
    stU32 = 0;
    CamOsMemcpy(cVals, u8Buf, nLen);
    cVals[nLen] = 0;
    sts32 = CamOsSscanf(cVals, "%d %x", &stU32, &stU322);
    if (sts32 == 2)
    {
        CamOsPrintf("SensorPad: %d, NewMask: 0x%X\n", stU32, stU322);
        if ((*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_SetCsiDbgMask == (void *)0)
        {
            DBG_ERR(156, "MI_SENSOR_DEBUG_SetCsiDbgMask %p err\n", (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_SetCsiDbgMask);
        }
        else
        {
            (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_SetCsiDbgMask(stU32, stU322);
        }
    }
    else
    {
        CamOsPrintf(": %s is not in hex or decimal form.\n", cVals);
    }
    return;
}

static void _HAL_SENSOR_DEBUG_CsiClkSet(char *u8Buf, int nLen, int id)
{
    MI_SENSOR_IMPL_ProcfsOps_t *pstOps;
    char szLine[128] = {0};
    MI_U32 u32Clk;

    if (nLen > (int)sizeof(szLine) - 1)
        nLen = sizeof(szLine) - 1;
    CamOsMemcpy(szLine, u8Buf, nLen);
    szLine[nLen] = '\0';
    if (CamOsSscanf(szLine, "%u", &u32Clk) != 1)
    {
        CamOsPrintf(": %s is not in hex or decimal form.\n", szLine);
        return;
    }
    pstOps = (*g_pstSnrModDbgParam)->pstSensorProcfsOps;
    if (pstOps->OnSENSOR_DEBUG_SetCsiClk)
        pstOps->OnSENSOR_DEBUG_SetCsiClk(id, u32Clk);
    else
        DBG_ERR(101, "DRV_VIF_MODULE_SetClkRate %p err\n", pstOps->OnSENSOR_DEBUG_SetCsiClk);
}

static void _HAL_SENSOR_DEBUG_CsiClk0Store(char *u8Buf, int nLen, void *v)
{
    _HAL_SENSOR_DEBUG_CsiClkSet(u8Buf, nLen, 0);
}

static void _HAL_SENSOR_DEBUG_CsiClk1Store(char *u8Buf, int nLen, void *v)
{
    _HAL_SENSOR_DEBUG_CsiClkSet(u8Buf, nLen, 2);
}

void HalSensorProcInit(void)
{
    CamProcEntry_t *pVal;

    g_pRootSensorHalDir = MI_DEVICE_GetProcHalDir_Tag(0x1b);
    if ((g_initHalSensorProc != 0) || (g_pRootSensorHalDir == (CamProcEntry_t *)0))
    {
        return;
    }
    pVal = CamProcCreate("csi_clk0", g_pRootSensorHalDir, _HAL_SENSOR_DEBUG_CsiClk0Show, _HAL_SENSOR_DEBUG_CsiClk0Store, (void *)0);
    if (pVal == (CamProcEntry_t *)0)
    {
        CamOsPrintf("%s L:%d, Create entry fail in CamProcCreate\n", __FUNCTION__, 0x11f);
        CamProcRemoveEntry("csi_clk0", g_pRootSensorHalDir);
        CamProcRemoveEntry("csi_dbg_mask", g_pRootSensorHalDir);
        CamProcRemoveEntry("csi_rpt_mask", g_pRootSensorHalDir);
        CamProcRemoveEntry("csi_ints", g_pRootSensorHalDir);
    }
    else
    {
        pVal = CamProcCreate("csi_clk1", g_pRootSensorHalDir, _HAL_SENSOR_DEBUG_CsiClk1Show, _HAL_SENSOR_DEBUG_CsiClk1Store, (void *)0);
        if (pVal == (CamProcEntry_t *)0)
        {
            CamOsPrintf("%s L:%d, Create entry fail in CamProcCreate\n", __FUNCTION__, 0x126);
            CamProcRemoveEntry("csi_clk1", g_pRootSensorHalDir);
            CamProcRemoveEntry("csi_clk0", g_pRootSensorHalDir);
            CamProcRemoveEntry("csi_dbg_mask", g_pRootSensorHalDir);
            CamProcRemoveEntry("csi_rpt_mask", g_pRootSensorHalDir);
            CamProcRemoveEntry("csi_ints", g_pRootSensorHalDir);
            CamProcRemoveEntry("csi_info", g_pRootSensorHalDir);
            CamProcRemoveEntry("sensor_info", g_pRootSensorHalDir);
            return;
        }
        pVal = CamProcCreate("csi_dbg_mask", g_pRootSensorHalDir, _HAL_SENSOR_DEBUG_CsiDbgMaskShow, _HAL_SENSOR_DEBUG_CsiDbgMaskStore, (void *)0);
        if (pVal == (CamProcEntry_t *)0)
        {
            CamOsPrintf("%s L:%d, Create entry fail in CamProcCreate\n", __FUNCTION__, 0x12d);
            CamProcRemoveEntry("csi_dbg_mask", g_pRootSensorHalDir);
            CamProcRemoveEntry("csi_rpt_mask", g_pRootSensorHalDir);
            CamProcRemoveEntry("csi_ints", g_pRootSensorHalDir);
            CamProcRemoveEntry("csi_info", g_pRootSensorHalDir);
            CamProcRemoveEntry("sensor_info", g_pRootSensorHalDir);
            return;
        }
        pVal = CamProcCreate("csi_rpt_mask", g_pRootSensorHalDir, _HAL_SENSOR_DEBUG_CsiRptMaskShow, _HAL_SENSOR_DEBUG_CsiRptMaskStore, (void *)0);
        if (pVal == (CamProcEntry_t *)0)
        {
            CamOsPrintf("%s L:%d, Create entry fail in CamProcCreate\n", __FUNCTION__, 0x134);
            CamProcRemoveEntry("csi_rpt_mask", g_pRootSensorHalDir);
            CamProcRemoveEntry("csi_ints", g_pRootSensorHalDir);
            CamProcRemoveEntry("csi_info", g_pRootSensorHalDir);
            CamProcRemoveEntry("sensor_info", g_pRootSensorHalDir);
            return;
        }
        pVal = CamProcCreate("csi_ints", g_pRootSensorHalDir, _HAL_SENSOR_DEBUG_CsiIntsShow, _HAL_SENSOR_DEBUG_CsiIntsStore, (void *)0);
        if (pVal == (CamProcEntry_t *)0)
        {
            CamOsPrintf("%s L:%d, Create entry fail in CamProcCreate\n", __FUNCTION__, 0x13b);
            CamProcRemoveEntry("csi_ints", g_pRootSensorHalDir);
            CamProcRemoveEntry("csi_info", g_pRootSensorHalDir);
            CamProcRemoveEntry("sensor_info", g_pRootSensorHalDir);
            return;
        }
        pVal = CamProcCreate("csi_info", g_pRootSensorHalDir, _HAL_SENSOR_DEBUG_CsiInfoShow, _HAL_SENSOR_DEBUG_CsiInfoStore, (void *)0);
        if (pVal != (CamProcEntry_t *)0)
        {
            pVal = CamProcCreate("sensor_info", g_pRootSensorHalDir, _HAL_SENSOR_DEBUG_SensorInfoShow, (CamProcWriteCb)0, (void *)0);
            if (pVal != (CamProcEntry_t *)0)
            {
                g_initHalSensorProc = 1;
                return;
            }
            CamOsPrintf("%s L:%d, Create entry fail in CamProcCreate\n", __FUNCTION__, 0x149);
            CamProcRemoveEntry("sensor_info", g_pRootSensorHalDir);
            return;
        }
        CamOsPrintf("%s L:%d, Create entry fail in CamProcCreate\n", __FUNCTION__, 0x142);
    }
    CamProcRemoveEntry("csi_info", g_pRootSensorHalDir);
    CamProcRemoveEntry("sensor_info", g_pRootSensorHalDir);
    return;
}

void HalSensorProcDeInit(void)
{
    if (g_initHalSensorProc != 0)
    {
        CamProcRemoveEntry("csi_clk0", g_pRootSensorHalDir);
        CamProcRemoveEntry("csi_clk1", g_pRootSensorHalDir);
        CamProcRemoveEntry("csi_dbg_mask", g_pRootSensorHalDir);
        CamProcRemoveEntry("csi_rpt_mask", g_pRootSensorHalDir);
        CamProcRemoveEntry("csi_ints", g_pRootSensorHalDir);
        CamProcRemoveEntry("csi_info", g_pRootSensorHalDir);
        CamProcRemoveEntry("sensor_info", g_pRootSensorHalDir);
        g_initHalSensorProc = 0;
    }
    return;
}

static void _HAL_SENSOR_DEBUG_CsiClkGet(CamProcSeqFile_t *m, int id)
{
    MI_U32 u32CurClk = 0;
    MI_U32 u32Clk;
    MI_U32 i;
    MI_U8 u8Mul;
    MI_U8 u8Div;
    MI_BOOL bExtend = TRUE;

    if (!(*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_GetCsiClk)
    {
        DBG_ERR(48, "DRV_SENSOR_MODULE_GetCsiClkRate %p err \n", (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_GetCsiClk);
    }
    (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_GetCsiClk(id, &u32CurClk, NULL);
    for (i = 0; (u32Clk = (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_GetCsiClkRateByIdx(id, i)) != 0; i++)
    {
        if (u32CurClk == u32Clk)
        {
            bExtend = FALSE;
            CamProcSeqPrintf(m, "[%d] %lu <--\n", i, u32Clk);
        }
        else
        {
            CamProcSeqPrintf(m, "[%d] %lu\n", i, u32Clk);
        }
    }
    if (bExtend)
    {
        u32Clk = (*g_pstSnrModDbgParam)->pstSensorProcfsOps->OnSENSOR_DEBUG_GetCsiClkDfs(id, &u8Mul, &u8Div);
        CamProcSeqPrintf(m, "Extend CLK %lu:%lu * %d / %d\n", u32CurClk, u32Clk, u8Mul, u8Div);
    }
    else
    {
        CamProcSeqPrintf(m, "Current CLK:%lu\n", u32CurClk);
    }
}

static void _HAL_SENSOR_DEBUG_CsiClk0Show(CamProcSeqFile_t *m, void *v)
{
    _HAL_SENSOR_DEBUG_CsiClkGet(m, 0);
}

static void _HAL_SENSOR_DEBUG_CsiClk1Show(CamProcSeqFile_t *m, void *v)
{
    _HAL_SENSOR_DEBUG_CsiClkGet(m, 2);
}
