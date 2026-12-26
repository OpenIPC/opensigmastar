#include <linux/kernel.h>
#include "cam_os_wrapper.h"
#include "mi_sys_datatype.h"
#include "mi_sensor_datatype.h"
#include "../../interface/include/sys/mi_sys_internal.h"
#include "../../interface/include/internal/kernel/mi_common_internal.h"
#include "../../interface/include/sensor/mi_sensor_internal.h"
#include "../../interface/include/sensor/drv_ss_cus_sensor.h"
#include "../sensor/hal/pub/hal_sensor_if_pub.h"
#include "../sensor/hal/chip/ifado/inc/hal_sensor_if.h"
#include "../sensor/drv/inc/sensorif/drv_sensor_if.h"
#include "../sensor/mi/inc/mi_syscfg_sensor_datatype.h"
#include "../sensor/mi/inc/mi_sensor_impl_datatype.h"
#include "mi_debug.h"
#include "mi_debug_util.h"
#include "hal_debug.h"

#define CSI_CLK0_PAD 0
#define CSI_CLK1_PAD 2
#define CSI_PAD_MASK ((1 << CSI_CLK0_PAD) | (1 << CSI_CLK1_PAD))
#define CSI_LINE_LEN 64

extern MI_SENSOR_IMPL_ModDbgParams_t **g_pstSnrModDbgParam;

static MI_SENSOR_IMPL_ProcfsOps_t *_HAL_SENSOR_DEBUG_GetOps(void)
{
    if (!g_pstSnrModDbgParam || !*g_pstSnrModDbgParam || !(*g_pstSnrModDbgParam)->pstSensorProcfsOps)
    {
        CamOsPrintf("[SENSOR] the driver has no debug functions\n");
        return NULL;
    }
    return (*g_pstSnrModDbgParam)->pstSensorProcfsOps;
}

static void _HAL_SENSOR_DEBUG_Show(CamProcSeqFile_t *m, MI_S32 (*pfnShow)(void *))
{
    if (pfnShow)
    {
        pfnShow(m);
    }
}

static void _HAL_SENSOR_DEBUG_ClkShow(CamProcSeqFile_t *m, MI_U32 u32Pad)
{
    MI_SENSOR_IMPL_ProcfsOps_t *pstOps = _HAL_SENSOR_DEBUG_GetOps();
    MI_BOOL bExtend                    = TRUE;
    MI_U32 u32CurClk                   = 0;
    MI_U8 u8Mul                        = 0;
    MI_U8 u8Div                        = 0;
    MI_U32 u32Clk;
    MI_U32 i;

    if (!pstOps || !pstOps->OnSENSOR_DEBUG_GetCsiClk || !pstOps->OnSENSOR_DEBUG_GetCsiClkRateByIdx || !pstOps->OnSENSOR_DEBUG_GetCsiClkDfs)
    {
        return;
    }
    pstOps->OnSENSOR_DEBUG_GetCsiClk(u32Pad, &u32CurClk, NULL);
    for (i = 0; (u32Clk = pstOps->OnSENSOR_DEBUG_GetCsiClkRateByIdx(u32Pad, i)) != 0; i++)
    {
        CamProcSeqPrintf(m, "[%d] %u%s\n", i, u32Clk, u32Clk == u32CurClk ? " <--" : "");
        if (u32Clk == u32CurClk)
        {
            bExtend = FALSE;
        }
    }
    if (bExtend)
    {
        u32Clk = pstOps->OnSENSOR_DEBUG_GetCsiClkDfs(u32Pad, &u8Mul, &u8Div);
        CamProcSeqPrintf(m, "Extend CLK %u:%u * %d / %d\n", u32CurClk, u32Clk, u8Mul, u8Div);
        return;
    }
    CamProcSeqPrintf(m, "Current CLK:%u\n", u32CurClk);
}

static void _HAL_SENSOR_DEBUG_ClkWrite(char *pBuf, int nLen, MI_U32 u32Pad)
{
    MI_SENSOR_IMPL_ProcfsOps_t *pstOps = _HAL_SENSOR_DEBUG_GetOps();
    MI_U32 u32Clk;

    if (pstOps && pstOps->OnSENSOR_DEBUG_SetCsiClk && MI_DEBUG_ReadNum(pBuf, nLen, U32_MAX, &u32Clk))
    {
        pstOps->OnSENSOR_DEBUG_SetCsiClk(u32Pad, u32Clk);
    }
}

static void _HAL_SENSOR_DEBUG_CsiClk0Show(CamProcSeqFile_t *m, void *pPrivData)
{
    _HAL_SENSOR_DEBUG_ClkShow(m, CSI_CLK0_PAD);
}

static void _HAL_SENSOR_DEBUG_CsiClk0Write(char *pBuf, int nLen, void *pPrivData)
{
    _HAL_SENSOR_DEBUG_ClkWrite(pBuf, nLen, CSI_CLK0_PAD);
}

static void _HAL_SENSOR_DEBUG_CsiClk1Show(CamProcSeqFile_t *m, void *pPrivData)
{
    _HAL_SENSOR_DEBUG_ClkShow(m, CSI_CLK1_PAD);
}

static void _HAL_SENSOR_DEBUG_CsiClk1Write(char *pBuf, int nLen, void *pPrivData)
{
    _HAL_SENSOR_DEBUG_ClkWrite(pBuf, nLen, CSI_CLK1_PAD);
}

static MI_BOOL _HAL_SENSOR_DEBUG_ParseMask(const char *pBuf, int nLen, MI_U32 *pu32Pad, MI_U32 *pu32Mask)
{
    char szLine[CSI_LINE_LEN];
    char *apcArg[2];

    MI_DEBUG_CopyLine(szLine, sizeof(szLine), pBuf, nLen);
    if (MI_DEBUG_SplitLine(szLine, apcArg, ARRAY_SIZE(apcArg)) != ARRAY_SIZE(apcArg) || !MI_DEBUG_ParseNum(apcArg[0], CSI_CLK1_PAD, pu32Pad)
        || !MI_DEBUG_ParseHex(apcArg[1], U32_MAX, pu32Mask) || !((1 << *pu32Pad) & CSI_PAD_MASK))
    {
        CamOsPrintf("[SENSOR] echo [pad %d or %d] [mask in hex]\n", CSI_CLK0_PAD, CSI_CLK1_PAD);
        return FALSE;
    }
    CamOsPrintf("SensorPad: %d, NewMask: 0x%X\n", *pu32Pad, *pu32Mask);
    return TRUE;
}

static void _HAL_SENSOR_DEBUG_CsiDbgMaskShow(CamProcSeqFile_t *m, void *pPrivData)
{
    MI_SENSOR_IMPL_ProcfsOps_t *pstOps = _HAL_SENSOR_DEBUG_GetOps();

    _HAL_SENSOR_DEBUG_Show(m, pstOps ? pstOps->OnSENSOR_DEBUG_GetCsiDbgMask : NULL);
}

static void _HAL_SENSOR_DEBUG_CsiDbgMaskWrite(char *pBuf, int nLen, void *pPrivData)
{
    MI_SENSOR_IMPL_ProcfsOps_t *pstOps = _HAL_SENSOR_DEBUG_GetOps();
    MI_U32 u32Mask;
    MI_U32 u32Pad;

    if (pstOps && pstOps->OnSENSOR_DEBUG_SetCsiDbgMask && _HAL_SENSOR_DEBUG_ParseMask(pBuf, nLen, &u32Pad, &u32Mask))
    {
        pstOps->OnSENSOR_DEBUG_SetCsiDbgMask(u32Pad, u32Mask);
    }
}

static void _HAL_SENSOR_DEBUG_CsiRptMaskShow(CamProcSeqFile_t *m, void *pPrivData)
{
    MI_SENSOR_IMPL_ProcfsOps_t *pstOps = _HAL_SENSOR_DEBUG_GetOps();

    _HAL_SENSOR_DEBUG_Show(m, pstOps ? pstOps->OnSENSOR_DEBUG_GetCsiRptMask : NULL);
}

static void _HAL_SENSOR_DEBUG_CsiRptMaskWrite(char *pBuf, int nLen, void *pPrivData)
{
    MI_SENSOR_IMPL_ProcfsOps_t *pstOps = _HAL_SENSOR_DEBUG_GetOps();
    MI_U32 u32Mask;
    MI_U32 u32Pad;

    if (pstOps && pstOps->OnSENSOR_DEBUG_SetCsiRptMask && _HAL_SENSOR_DEBUG_ParseMask(pBuf, nLen, &u32Pad, &u32Mask))
    {
        pstOps->OnSENSOR_DEBUG_SetCsiRptMask(u32Pad, u32Mask);
    }
}

static void _HAL_SENSOR_DEBUG_CsiIntsShow(CamProcSeqFile_t *m, void *pPrivData)
{
    MI_SENSOR_IMPL_ProcfsOps_t *pstOps = _HAL_SENSOR_DEBUG_GetOps();

    _HAL_SENSOR_DEBUG_Show(m, pstOps ? pstOps->OnSENSOR_DEBUG_GetCsiInts : NULL);
}

static void _HAL_SENSOR_DEBUG_CsiIntsWrite(char *pBuf, int nLen, void *pPrivData)
{
    MI_SENSOR_IMPL_ProcfsOps_t *pstOps = _HAL_SENSOR_DEBUG_GetOps();
    MI_U32 u32PadMask;

    if (pstOps && pstOps->OnSENSOR_DEBUG_SetCsiInts && MI_DEBUG_ReadNum(pBuf, nLen, U32_MAX, &u32PadMask))
    {
        pstOps->OnSENSOR_DEBUG_SetCsiInts(u32PadMask);
    }
}

static void _HAL_SENSOR_DEBUG_CsiInfoShow(CamProcSeqFile_t *m, void *pPrivData)
{
    MI_SENSOR_IMPL_ProcfsOps_t *pstOps = _HAL_SENSOR_DEBUG_GetOps();

    _HAL_SENSOR_DEBUG_Show(m, pstOps ? pstOps->OnSENSOR_DEBUG_GetCsiInfo : NULL);
}

static void _HAL_SENSOR_DEBUG_CsiInfoWrite(char *pBuf, int nLen, void *pPrivData)
{
    MI_SENSOR_IMPL_ProcfsOps_t *pstOps = _HAL_SENSOR_DEBUG_GetOps();
    MI_U32 u32PadMask;

    if (pstOps && pstOps->OnSENSOR_DEBUG_SetCsiInfo && MI_DEBUG_ReadNum(pBuf, nLen, U32_MAX, &u32PadMask))
    {
        pstOps->OnSENSOR_DEBUG_SetCsiInfo(u32PadMask);
    }
}

static void _HAL_SENSOR_DEBUG_SensorInfoShow(CamProcSeqFile_t *m, void *pPrivData)
{
    MI_SENSOR_IMPL_ProcfsOps_t *pstOps = _HAL_SENSOR_DEBUG_GetOps();

    _HAL_SENSOR_DEBUG_Show(m, pstOps ? pstOps->OnSENSOR_DEBUG_GetSensorInfo : NULL);
}

static const MI_DEBUG_ProcFile_t g_astSensorFile[] = {
    {"csi_clk0", _HAL_SENSOR_DEBUG_CsiClk0Show, _HAL_SENSOR_DEBUG_CsiClk0Write},
    {"csi_clk1", _HAL_SENSOR_DEBUG_CsiClk1Show, _HAL_SENSOR_DEBUG_CsiClk1Write},
    {"csi_dbg_mask", _HAL_SENSOR_DEBUG_CsiDbgMaskShow, _HAL_SENSOR_DEBUG_CsiDbgMaskWrite},
    {"csi_rpt_mask", _HAL_SENSOR_DEBUG_CsiRptMaskShow, _HAL_SENSOR_DEBUG_CsiRptMaskWrite},
    {"csi_ints", _HAL_SENSOR_DEBUG_CsiIntsShow, _HAL_SENSOR_DEBUG_CsiIntsWrite},
    {"csi_info", _HAL_SENSOR_DEBUG_CsiInfoShow, _HAL_SENSOR_DEBUG_CsiInfoWrite},
    {"sensor_info", _HAL_SENSOR_DEBUG_SensorInfoShow, NULL},
};

static MI_DEBUG_ProcDir_t g_stSensorDir = MI_DEBUG_PROC_DIR(g_astSensorFile);

void HalSensorProcInit(void)
{
    MI_DEBUG_CreateFiles(&g_stSensorDir, MI_DEVICE_GetProcHalDir_Tag(E_MI_MODULE_ID_SNR));
}

void HalSensorProcDeInit(void)
{
    MI_DEBUG_RemoveFiles(&g_stSensorDir);
}
