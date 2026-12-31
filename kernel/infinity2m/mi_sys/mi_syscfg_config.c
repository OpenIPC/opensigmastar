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

MI_U8 MI_SYSCFG_GetDLCTableCount(void);
static MI_S32 MI_SYSCFG_ConfigGet(char *buf, MI_U64 off, MI_S32 v);
static MI_S32 MI_SYSCFG_ConfigSet(const char *buf, MI_U64 off, MI_S32 v);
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
void MI_SYSCFG_SetupIniLoader(void);

static MI_SYSCFG_Config_t _stConfig;

MI_U8 MI_SYSCFG_GetDLCTableCount(void)
{
    return _stConfig.m_u8DLCTableCount;
}
EXPORT_SYMBOL(MI_SYSCFG_GetDLCTableCount);

PanelInfo_t *MI_SYSCFG_GetPanelInfo(EN_DISPLAYTIMING_RES_TYPE eTiming, MI_BOOL bHdmiTx)
{
    MI_U8 u8Count;

    for (u8Count = 0; u8Count < _stConfig.m_PanelConf.nSize; u8Count++)
    {
        if (_stConfig.m_pPanelInfo[u8Count].eTiming == eTiming)
        {
            CamOsPrintf("[%s %d] eTiming = %d, hdmiTx = %d [%s]\n", __FUNCTION__, 41, eTiming,
                        _stConfig.m_pPanelInfo[u8Count].bHdmiTx == TRUE, _stConfig.m_pPanelInfo[u8Count].PanelAttr.pPanelName);
            return &_stConfig.m_pPanelInfo[u8Count];
        }
    }

    CamOsPrintf("[%s %d] eTiming = %d, hdmiTx = %d  Not Fund!!!\n", __FUNCTION__, 49, eTiming, bHdmiTx);
    return NULL;
}
EXPORT_SYMBOL(MI_SYSCFG_GetPanelInfo);

static MI_S32 MI_SYSCFG_ConfigGet(char *buf, MI_U64 off, MI_S32 v)
{
    memcpy(buf, (char *)&_stConfig + off, v);
    return v;
}

static MI_S32 MI_SYSCFG_ConfigSet(const char *buf, MI_U64 off, MI_S32 v)
{
    memcpy((char *)&_stConfig + off, buf, v);
    return v;
}

static MI_SYSCFG_PQConfig_t _stPQConfig;
const int _pqBaseSize = offsetof(MI_SYSCFG_PQConfig_t, m_pu8tDynamicNRTbl_Noise);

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

void MI_SYSCFG_SetupIniLoader(void)
{
    char *argv[2] = {NULL};
    char *envp[1] = {NULL};
    char argv0[50] = {0};
    char strPath[50] = {0};

    argv[0] = argv0;
    MI_COMMON_SetupDebugRawFile("config_info", (MI_SYSCFG_RawWrite_fn)MI_SYSCFG_ConfigSet, (MI_SYSCFG_RawRead_fn)MI_SYSCFG_ConfigGet);
    MI_COMMON_SetupDebugRawFile("pq_info", (MI_SYSCFG_RawWrite_fn)MI_SYSCFG_PQConfigSet, (MI_SYSCFG_RawRead_fn)MI_SYSCFG_PQConfigGet);
    MI_COMMON_SetupDebugRawFile("noise_table", (MI_SYSCFG_RawWrite_fn)MI_SYSCFG_PQNoiseTableSet, (MI_SYSCFG_RawRead_fn)MI_SYSCFG_PQNoiseTableGet);
    MI_COMMON_SetupDebugRawFile("motion_table", (MI_SYSCFG_RawWrite_fn)MI_SYSCFG_PQMotionTableSet, (MI_SYSCFG_RawRead_fn)MI_SYSCFG_PQMotionTableGet);
    MI_COMMON_SetupDebugRawFile("motion_hdmi_dtv_table", (MI_SYSCFG_RawWrite_fn)MI_SYSCFG_PQMotionHdmiDtvTableSet, (MI_SYSCFG_RawRead_fn)MI_SYSCFG_PQMotionHdmiDtvTableGet);
    MI_COMMON_SetupDebugRawFile("motion_comp_pc_table", (MI_SYSCFG_RawWrite_fn)MI_SYSCFG_PQMotionCompPcTableSet, (MI_SYSCFG_RawRead_fn)MI_SYSCFG_PQMotionCompPcTableGet);
    MI_COMMON_SetupDebugRawFile("misc_table", (MI_SYSCFG_RawWrite_fn)MI_SYSCFG_PQMiscTableSet, (MI_SYSCFG_RawRead_fn)MI_SYSCFG_PQMiscTableGet);
    MI_COMMON_SetupDebugRawFile("misc_luma_table", (MI_SYSCFG_RawWrite_fn)MI_SYSCFG_PQMiscLumaTableSet, (MI_SYSCFG_RawRead_fn)MI_SYSCFG_PQMiscLumaTableGet);
    MI_COMMON_SetupDebugRawFile("misc_param_table", (MI_SYSCFG_RawWrite_fn)MI_SYSCFG_PQMiscParamTableSet, (MI_SYSCFG_RawRead_fn)MI_SYSCFG_PQMiscParamTableGet);

    if (strcmp(default_config_path, "ABABABABABABABABABAB"))
        memcpy(strPath, default_config_path, strlen(default_config_path) + 1);
    else
        memcpy(strPath, "/config", strlen("/config") + 1);
    memcpy(argv0, strPath, strlen(strPath) + 1);
    strcat(argv0, "/load_config");
    strcat(strPath, "/config_tool");

    printk("config...... strPath:%s, argv0:%s\n", strPath, argv[0]);
    call_usermodehelper(strPath, argv, envp, UMH_WAIT_PROC);
}

