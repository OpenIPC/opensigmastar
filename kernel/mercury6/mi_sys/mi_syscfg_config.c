#include <linux/module.h>
#include <linux/kmod.h>
#include <linux/slab.h>
#include <linux/stddef.h>
#include <linux/string.h>

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_syscfg_datatype.h"
#include "mi_syscfg.h"
#include "mi_sys_debug.h"

typedef MI_S32 (*MI_SYSCFG_RawRead_fn)(char *, MI_U64, size_t);
typedef MI_S32 (*MI_SYSCFG_RawWrite_fn)(const char *, MI_U64, size_t);

extern char *default_config_path;
MI_S32 MI_COMMON_SetupDebugRawFile(const char *name, MI_S32 (*write)(const char *, MI_U64, size_t), MI_S32 (*read)(char *, MI_U64, size_t));
MI_S32 MI_COMMON_UnloadDebugRawFile(const char *name);

MI_U8 MI_SYSCFG_GetDLCTableCount(void);
inline PanelInfo_t *MI_SYSCFG_GetPanelInfo(MAPI_PNL_INTF_TYPE eIntfType, EN_DISPLAYTIMING_RES_TYPE eTiming);
MI_S32 MI_SYSCFG_ConfigGet(char *buf, MI_U64 off, MI_S32 v);
MI_S32 MI_SYSCFG_ConfigSet(const char *buf, MI_U64 off, MI_S32 v);
MI_U8 *MI_SYSCFG_GetPqTbl(MI_U32 *pu32TblSize);
static MI_S32 MI_SYSCFG_PQConfigGet(char *buf, MI_U64 off, MI_S32 v);
static MI_S32 MI_SYSCFG_PQConfigSet(const char *buf, MI_U64 off, MI_S32 v);
static MI_S32 MI_SYSCFG_PQNoiseTableGet(char *buf, MI_U64 off, MI_S32 v);
static MI_S32 MI_SYSCFG_PQNoiseTableSet(const char *buf, MI_U64 off, MI_S32 v);
static MI_S32 MI_SYSCFG_PQMotionTableGet(char *buf, MI_U64 off, MI_S32 v);
static MI_S32 MI_SYSCFG_PQMotionTableSet(const char *buf, MI_U64 off, MI_S32 v);
static MI_S32 MI_SYSCFG_PQMotionHdmiDtvTableGet(char *buf, MI_U64 off, MI_S32 v);
static MI_S32 MI_SYSCFG_PQMotionHdmiDtvTableSet(const char *buf, MI_U64 off, MI_S32 v);
static MI_S32 MI_SYSCFG_PQMotionCompPcTableGet(char *buf, MI_U64 off, MI_S32 v);
static MI_S32 MI_SYSCFG_PQMotionCompPcTableSet(const char *buf, MI_U64 off, MI_S32 v);
static MI_S32 MI_SYSCFG_PQMiscTableGet(char *buf, MI_U64 off, MI_S32 v);
static MI_S32 MI_SYSCFG_PQMiscTableSet(const char *buf, MI_U64 off, MI_S32 v);
static MI_S32 MI_SYSCFG_PQMiscLumaTableGet(char *buf, MI_U64 off, MI_S32 v);
static MI_S32 MI_SYSCFG_PQMiscLumaTableSet(const char *buf, MI_U64 off, MI_S32 v);
static MI_S32 MI_SYSCFG_PQMiscParamTableGet(char *buf, MI_U64 off, MI_S32 v);
static MI_S32 MI_SYSCFG_PQMiscParamTableSet(const char *buf, MI_U64 off, MI_S32 v);
static MI_S32 MI_SYSCFG_PQTableGet(char *buf, MI_U64 off, MI_S32 v);
static MI_S32 MI_SYSCFG_PQTableSet(const char *buf, MI_U64 off, MI_S32 v);
void MI_SYSCFG_SetupIniLoader(void);
void MI_SYSCFG_ReleaseIniLoader(void);

static MI_SYSCFG_Config_t g_stConfig;

static char *config_ini_path = "/misc/config.ini";
static char *config_pq_path = "/misc/PQConfig.ini";
module_param(config_ini_path, charp, S_IRUGO);
module_param(config_pq_path, charp, S_IRUGO);

MI_U8 MI_SYSCFG_GetDLCTableCount(void)
{
    return g_stConfig.m_u8DLCTableCount;
}
EXPORT_SYMBOL(MI_SYSCFG_GetDLCTableCount);

inline PanelInfo_t *MI_SYSCFG_GetPanelInfo(MAPI_PNL_INTF_TYPE eIntfType, EN_DISPLAYTIMING_RES_TYPE eTiming)
{
    MI_U8 u8PnlIdx;
    MI_BOOL bFound = FALSE;

    for (u8PnlIdx = 0; u8PnlIdx < g_stConfig.stPanelCfg.PanelCnt; u8PnlIdx++)
    {
        PanelInfo_t *pstPanelInfo = &g_stConfig.stPanelCfg.astPanelInfo[u8PnlIdx];

        if (eTiming == DISPLAYTIMING_USER)
        {
            if (pstPanelInfo->eIntfType == eIntfType)
            {
                bFound = TRUE;
                break;
            }
        }
        else if (pstPanelInfo->eDisplayTiming == eTiming)
        {
            bFound = TRUE;
            break;
        }
    }

    if (!bFound)
    {
        CamOsPrintf("[%s %d] eIntfType = %d eTiming = %d not found!!!\n", __FUNCTION__, 67, eIntfType, eTiming);
        return NULL;
    }
    return &g_stConfig.stPanelCfg.astPanelInfo[u8PnlIdx];
}
EXPORT_SYMBOL(MI_SYSCFG_GetPanelInfo);

MI_S32 MI_SYSCFG_ConfigGet(char *buf, MI_U64 off, MI_S32 v)
{
    if (v < 0)
        return -EINVAL;
    if (off >= sizeof(g_stConfig))
        return 0;
    if (v > sizeof(g_stConfig) - off)
        v = sizeof(g_stConfig) - off;
    memcpy(buf, (char *)&g_stConfig + off, v);
    return v;
}

MI_S32 MI_SYSCFG_ConfigSet(const char *buf, MI_U64 off, MI_S32 v)
{
    MI_U32 u32PnlIdx;

    if (v < 0 || off > sizeof(g_stConfig) || v > sizeof(g_stConfig) - off)
        return -EINVAL;

    for (u32PnlIdx = 0; u32PnlIdx < g_stConfig.stPanelCfg.PanelCnt; u32PnlIdx++)
    {
        PanelInfo_t *pstPanelInfo = &g_stConfig.stPanelCfg.astPanelInfo[u32PnlIdx];

        if (pstPanelInfo->stMipiDsiCfg.pu8CmdBuf)
        {
            CamOsMemRelease(pstPanelInfo->stMipiDsiCfg.pu8CmdBuf);
            pstPanelInfo->stMipiDsiCfg.pu8CmdBuf = NULL;
        }
        if (pstPanelInfo->stMcuCfg.stMcuAutoCmd.pu32CmdBuf)
        {
            CamOsMemRelease(pstPanelInfo->stMcuCfg.stMcuAutoCmd.pu32CmdBuf);
            pstPanelInfo->stMcuCfg.stMcuAutoCmd.pu32CmdBuf = NULL;
        }
        if (pstPanelInfo->stMcuCfg.stMcuInitCmd.pu32CmdBuf)
        {
            CamOsMemRelease(pstPanelInfo->stMcuCfg.stMcuInitCmd.pu32CmdBuf);
            pstPanelInfo->stMcuCfg.stMcuInitCmd.pu32CmdBuf = NULL;
        }
    }

    memcpy((char *)&g_stConfig + off, buf, v);

    for (u32PnlIdx = 0; u32PnlIdx < g_stConfig.stPanelCfg.PanelCnt; u32PnlIdx++)
    {
        PanelInfo_t *pstPanelInfo = &g_stConfig.stPanelCfg.astPanelInfo[u32PnlIdx];
        MI_U8 *pu8UserCmdBuf = pstPanelInfo->stMipiDsiCfg.pu8CmdBuf;
        MI_U32 *pu32UserAutoCmdBuf = pstPanelInfo->stMcuCfg.stMcuAutoCmd.pu32CmdBuf;
        MI_U32 *pu32UserInitCmdBuf = pstPanelInfo->stMcuCfg.stMcuInitCmd.pu32CmdBuf;

        if (pu8UserCmdBuf)
        {
            MI_U32 u32CmdBufSize = pstPanelInfo->stMipiDsiCfg.dwCmdBufSize;
            MI_U8 *pu8CmdBuf = CamOsMemAlloc(u32CmdBufSize);

            if (pu8CmdBuf)
            {
                CamOsCopyFromUpperLayer(pu8CmdBuf, pu8UserCmdBuf, u32CmdBufSize);
                pstPanelInfo->stMipiDsiCfg.pu8CmdBuf = pu8CmdBuf;
            }
        }
        if (pu32UserAutoCmdBuf)
        {
            MI_U32 u32CmdBufSize = pstPanelInfo->stMcuCfg.stMcuAutoCmd.u32CmdBufSize * sizeof(MI_U32);
            MI_U32 *pu32CmdBuf = CamOsMemAlloc(u32CmdBufSize);

            if (pu32CmdBuf)
            {
                CamOsCopyFromUpperLayer(pu32CmdBuf, pu32UserAutoCmdBuf, u32CmdBufSize);
                pstPanelInfo->stMcuCfg.stMcuAutoCmd.pu32CmdBuf = pu32CmdBuf;
            }
        }
        if (pu32UserInitCmdBuf)
        {
            MI_U32 u32CmdBufSize = pstPanelInfo->stMcuCfg.stMcuInitCmd.u32CmdBufSize * sizeof(MI_U32);
            MI_U32 *pu32CmdBuf = CamOsMemAlloc(u32CmdBufSize);

            if (pu32CmdBuf)
            {
                CamOsCopyFromUpperLayer(pu32CmdBuf, pu32UserInitCmdBuf, u32CmdBufSize);
                pstPanelInfo->stMcuCfg.stMcuInitCmd.pu32CmdBuf = pu32CmdBuf;
            }
        }
    }
    return v;
}

static MI_SYSCFG_PQConfig_t _stPQConfig;
const int _pqBaseSize = offsetof(MI_SYSCFG_PQConfig_t, m_pu8tDynamicNRTbl_Noise);

MI_U8 *MI_SYSCFG_GetPqTbl(MI_U32 *pu32TblSize)
{
    if (_stPQConfig.m_u32PqTblSize)
    {
        *pu32TblSize = _stPQConfig.m_u32PqTblSize;
        return _stPQConfig.m_pu8PqTbl;
    }
    return NULL;
}
EXPORT_SYMBOL(MI_SYSCFG_GetPqTbl);

static MI_S32 MI_SYSCFG_PQConfigGet(char *buf, MI_U64 off, MI_S32 v)
{
    if (v < _pqBaseSize)
        return -EINVAL;
    memcpy(buf, &_stPQConfig, _pqBaseSize);
    return v;
}

static MI_S32 MI_SYSCFG_PQConfigSet(const char *buf, MI_U64 off, MI_S32 v)
{
    if (v < _pqBaseSize)
        return -EINVAL;
    memcpy(&_stPQConfig, buf, _pqBaseSize);
    return v;
}

static MI_S32 MI_SYSCFG_PQNoiseTableGet(char *buf, MI_U64 off, MI_S32 v)
{
    if (v != _stPQConfig.m_u8tDynamicNRTbl_Noise_rows * _stPQConfig.m_u8tDynamicNRTbl_Noise_cols)
        return -EINVAL;
    memcpy(buf, _stPQConfig.m_pu8tDynamicNRTbl_Noise, v);
    return v;
}

static MI_S32 MI_SYSCFG_PQNoiseTableSet(const char *buf, MI_U64 off, MI_S32 v)
{
    if (v != _stPQConfig.m_u8tDynamicNRTbl_Noise_rows * _stPQConfig.m_u8tDynamicNRTbl_Noise_cols)
        return -EINVAL;
    CamOsMemRelease(_stPQConfig.m_pu8tDynamicNRTbl_Noise);
    _stPQConfig.m_pu8tDynamicNRTbl_Noise = kmemdup(buf, v, GFP_KERNEL);
    return v;
}

static MI_S32 MI_SYSCFG_PQMotionTableGet(char *buf, MI_U64 off, MI_S32 v)
{
    if (v != _stPQConfig.m_u8tDynamicNRTbl_Motion_rows * _stPQConfig.m_u8tDynamicNRTbl_Motion_cols)
        return -EINVAL;
    memcpy(buf, _stPQConfig.m_pu8tDynamicNRTbl_Motion, v);
    return v;
}

static MI_S32 MI_SYSCFG_PQMotionTableSet(const char *buf, MI_U64 off, MI_S32 v)
{
    if (v != _stPQConfig.m_u8tDynamicNRTbl_Motion_rows * _stPQConfig.m_u8tDynamicNRTbl_Motion_cols)
        return -EINVAL;
    CamOsMemRelease(_stPQConfig.m_pu8tDynamicNRTbl_Motion);
    _stPQConfig.m_pu8tDynamicNRTbl_Motion = kmemdup(buf, v, GFP_KERNEL);
    return v;
}

static MI_S32 MI_SYSCFG_PQMotionHdmiDtvTableGet(char *buf, MI_U64 off, MI_S32 v)
{
    if (v != _stPQConfig.m_u8tDynamicNRTbl_Motion_HDMI_DTV_rows * _stPQConfig.m_u8tDynamicNRTbl_Motion_HDMI_DTV_cols)
        return -EINVAL;
    memcpy(buf, _stPQConfig.m_pu8tDynamicNRTbl_Motion_HDMI_DTV, v);
    return v;
}

static MI_S32 MI_SYSCFG_PQMotionHdmiDtvTableSet(const char *buf, MI_U64 off, MI_S32 v)
{
    if (v != _stPQConfig.m_u8tDynamicNRTbl_Motion_HDMI_DTV_rows * _stPQConfig.m_u8tDynamicNRTbl_Motion_HDMI_DTV_cols)
        return -EINVAL;
    CamOsMemRelease(_stPQConfig.m_pu8tDynamicNRTbl_Motion_HDMI_DTV);
    _stPQConfig.m_pu8tDynamicNRTbl_Motion_HDMI_DTV = kmemdup(buf, v, GFP_KERNEL);
    return v;
}

static MI_S32 MI_SYSCFG_PQMotionCompPcTableGet(char *buf, MI_U64 off, MI_S32 v)
{
    if (v != _stPQConfig.m_u8tDynamicNRTbl_Motion_COMP_PC_rows * _stPQConfig.m_u8tDynamicNRTbl_Motion_COMP_PC_cols)
        return -EINVAL;
    memcpy(buf, _stPQConfig.m_pu8tDynamicNRTbl_Motion_COMP_PC, v);
    return v;
}

static MI_S32 MI_SYSCFG_PQMotionCompPcTableSet(const char *buf, MI_U64 off, MI_S32 v)
{
    if (v != _stPQConfig.m_u8tDynamicNRTbl_Motion_COMP_PC_rows * _stPQConfig.m_u8tDynamicNRTbl_Motion_COMP_PC_cols)
        return -EINVAL;
    CamOsMemRelease(_stPQConfig.m_pu8tDynamicNRTbl_Motion_COMP_PC);
    _stPQConfig.m_pu8tDynamicNRTbl_Motion_COMP_PC = kmemdup(buf, v, GFP_KERNEL);
    return v;
}

static MI_S32 MI_SYSCFG_PQMiscTableGet(char *buf, MI_U64 off, MI_S32 v)
{
    if (v != _stPQConfig.m_u8tDynamicNR_MISC_Noise_rows * _stPQConfig.m_u8tDynamicNR_MISC_Noise_cols)
        return -EINVAL;
    memcpy(buf, _stPQConfig.tDynamicNR_MISC_Noise, v);
    return v;
}

static MI_S32 MI_SYSCFG_PQMiscTableSet(const char *buf, MI_U64 off, MI_S32 v)
{
    if (v != _stPQConfig.m_u8tDynamicNR_MISC_Noise_rows * _stPQConfig.m_u8tDynamicNR_MISC_Noise_cols)
        return -EINVAL;
    CamOsMemRelease(_stPQConfig.tDynamicNR_MISC_Noise);
    _stPQConfig.tDynamicNR_MISC_Noise = kmemdup(buf, v, GFP_KERNEL);
    return v;
}

static MI_S32 MI_SYSCFG_PQMiscLumaTableGet(char *buf, MI_U64 off, MI_S32 v)
{
    if (v != _stPQConfig.m_u8tDynamicNRTbl_MISC_Luma_rows * _stPQConfig.m_u8tDynamicNRTbl_MISC_Luma_cols)
        return -EINVAL;
    memcpy(buf, _stPQConfig.tDynamicNRTbl_MISC_Luma, v);
    return v;
}

static MI_S32 MI_SYSCFG_PQMiscLumaTableSet(const char *buf, MI_U64 off, MI_S32 v)
{
    if (v != _stPQConfig.m_u8tDynamicNRTbl_MISC_Luma_rows * _stPQConfig.m_u8tDynamicNRTbl_MISC_Luma_cols)
        return -EINVAL;
    CamOsMemRelease(_stPQConfig.tDynamicNRTbl_MISC_Luma);
    _stPQConfig.tDynamicNRTbl_MISC_Luma = kmemdup(buf, v, GFP_KERNEL);
    return v;
}

static MI_S32 MI_SYSCFG_PQMiscParamTableGet(char *buf, MI_U64 off, MI_S32 v)
{
    if (v != _stPQConfig.m_u8tDynamicNRTbl_MISC_Param_rows * _stPQConfig.m_u8tDynamicNRTbl_MISC_Param_cols)
        return -EINVAL;
    memcpy(buf, _stPQConfig.tDynamicNRTbl_MISC_Param, v);
    return v;
}

static MI_S32 MI_SYSCFG_PQMiscParamTableSet(const char *buf, MI_U64 off, MI_S32 v)
{
    if (v != _stPQConfig.m_u8tDynamicNRTbl_MISC_Param_rows * _stPQConfig.m_u8tDynamicNRTbl_MISC_Param_cols)
        return -EINVAL;
    CamOsMemRelease(_stPQConfig.tDynamicNRTbl_MISC_Param);
    _stPQConfig.tDynamicNRTbl_MISC_Param = kmemdup(buf, v, GFP_KERNEL);
    return v;
}

static MI_S32 MI_SYSCFG_PQTableGet(char *buf, MI_U64 off, MI_S32 v)
{
    if (v != _stPQConfig.m_u32PqTblSize)
        return -EINVAL;
    memcpy(buf, _stPQConfig.m_pu8PqTbl, v);
    return v;
}

static MI_S32 MI_SYSCFG_PQTableSet(const char *buf, MI_U64 off, MI_S32 v)
{
    if (v != _stPQConfig.m_u32PqTblSize)
        return -EINVAL;
    CamOsMemRelease(_stPQConfig.m_pu8PqTbl);
    _stPQConfig.m_pu8PqTbl = kmemdup(buf, v, GFP_KERNEL);
    return v;
}

void MI_SYSCFG_SetupIniLoader(void)
{
    int argc;
    char param[3][50] = {{0}};
    char *argv[4] = {param[0], param[1], param[2], NULL};
    char cmdpath[50] = "";
    static char *envp[] = {"HOME=/", "TERM=linux", "PATH=/sbin:/usr/sbin:/bin:/usr/bin", "LD_LIBRARY_PATH=/lib:/config/lib", NULL};

    MI_COMMON_SetupDebugRawFile("config_info", (MI_SYSCFG_RawWrite_fn)MI_SYSCFG_ConfigSet, (MI_SYSCFG_RawRead_fn)MI_SYSCFG_ConfigGet);
    MI_COMMON_SetupDebugRawFile("pq_info", (MI_SYSCFG_RawWrite_fn)MI_SYSCFG_PQConfigSet, (MI_SYSCFG_RawRead_fn)MI_SYSCFG_PQConfigGet);
    MI_COMMON_SetupDebugRawFile("noise_table", (MI_SYSCFG_RawWrite_fn)MI_SYSCFG_PQNoiseTableSet, (MI_SYSCFG_RawRead_fn)MI_SYSCFG_PQNoiseTableGet);
    MI_COMMON_SetupDebugRawFile("motion_table", (MI_SYSCFG_RawWrite_fn)MI_SYSCFG_PQMotionTableSet, (MI_SYSCFG_RawRead_fn)MI_SYSCFG_PQMotionTableGet);
    MI_COMMON_SetupDebugRawFile("motion_hdmi_dtv_table", (MI_SYSCFG_RawWrite_fn)MI_SYSCFG_PQMotionHdmiDtvTableSet, (MI_SYSCFG_RawRead_fn)MI_SYSCFG_PQMotionHdmiDtvTableGet);
    MI_COMMON_SetupDebugRawFile("motion_comp_pc_table", (MI_SYSCFG_RawWrite_fn)MI_SYSCFG_PQMotionCompPcTableSet, (MI_SYSCFG_RawRead_fn)MI_SYSCFG_PQMotionCompPcTableGet);
    MI_COMMON_SetupDebugRawFile("misc_table", (MI_SYSCFG_RawWrite_fn)MI_SYSCFG_PQMiscTableSet, (MI_SYSCFG_RawRead_fn)MI_SYSCFG_PQMiscTableGet);
    MI_COMMON_SetupDebugRawFile("misc_luma_table", (MI_SYSCFG_RawWrite_fn)MI_SYSCFG_PQMiscLumaTableSet, (MI_SYSCFG_RawRead_fn)MI_SYSCFG_PQMiscLumaTableGet);
    MI_COMMON_SetupDebugRawFile("misc_param_table", (MI_SYSCFG_RawWrite_fn)MI_SYSCFG_PQMiscParamTableSet, (MI_SYSCFG_RawRead_fn)MI_SYSCFG_PQMiscParamTableGet);
    MI_COMMON_SetupDebugRawFile("pq_table", (MI_SYSCFG_RawWrite_fn)MI_SYSCFG_PQTableSet, (MI_SYSCFG_RawRead_fn)MI_SYSCFG_PQTableGet);

    if (!strcmp(default_config_path, "ABABABABABABABABABAB"))
    {
        snprintf(cmdpath, sizeof(cmdpath), "%s/config_tool", "/config");
        snprintf(param[0], sizeof(param[0]), "%s/load_config", "/config");
    }
    else
    {
        snprintf(cmdpath, sizeof(cmdpath), "%s/config_tool", default_config_path);
        snprintf(param[0], sizeof(param[0]), "%s/load_config", default_config_path);
    }

    if (!strcmp(config_ini_path, "ABABABABABABABABABAB"))
        strncpy(param[1], "/config/model/config.ini", sizeof(param[1]) - 1);
    else
        strncpy(param[1], config_ini_path, sizeof(param[1]) - 1);

    if (!strcmp(config_pq_path, "ABABABABABABABABABAB"))
        strncpy(param[2], "/config/model/PQConfig.ini", sizeof(param[2]) - 1);
    else
        strncpy(param[2], config_pq_path, sizeof(param[2]) - 1);

    for (argc = 0; argc < 4; argc++)
        CamOsPrintf("config...... cmdpath:%s, argv%d:%s\n", cmdpath, argc, argv[argc]);

    call_usermodehelper(cmdpath, argv, envp, UMH_WAIT_PROC);
}

void MI_SYSCFG_ReleaseIniLoader(void)
{
    MI_COMMON_UnloadDebugRawFile("config_info");
    MI_COMMON_UnloadDebugRawFile("pq_info");
    MI_COMMON_UnloadDebugRawFile("noise_table");
    MI_COMMON_UnloadDebugRawFile("motion_table");
    MI_COMMON_UnloadDebugRawFile("motion_hdmi_dtv_table");
    MI_COMMON_UnloadDebugRawFile("motion_comp_pc_table");
    MI_COMMON_UnloadDebugRawFile("misc_table");
    MI_COMMON_UnloadDebugRawFile("misc_luma_table");
    MI_COMMON_UnloadDebugRawFile("misc_param_table");
    MI_COMMON_UnloadDebugRawFile("pq_table");
}
