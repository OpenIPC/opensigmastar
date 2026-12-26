#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_cjson.h"
#include "mi_print.h"
#include "mi_sensor_internal.h"
#include "drv_sensor_if.h"
#include "mi_sensor_cjsonparser.h"
#include "mi_syscfg_sensor_datatype.h"
#include "sensor_macros.h"

#ifndef KERN_CONT
#define KERN_CONT "\001" "c"
#endif

#define MI_SENSOR_PAD_MAX        3
#define MI_SENSOR_EXTCFG_MAX     48
#define MI_SENSOR_PADMUX_MAX     (sizeof(g_snrPadmuxModeStr) / sizeof(g_snrPadmuxModeStr[0]))
#define MI_SENSOR_LANE_MAX       16
#define MI_SENSOR_PADMUX_NAMELEN 32

typedef enum
{
    E_MI_SENSOR_JSON_MODULE_SENSORIF,
    E_MI_SENSOR_JSON_MODULE_MAX,
} MI_SENSOR_JsonModule_e;

static const char *g_modulestr[] = {"SensorIF"};

static char g_custSensorCjsonPath[2][32] = {"/config/sensor_v3.json", "/config/model/sensor_v3.json"};

const char *g_snrPadmuxModeStr[] = {
    "mipi_mode",     "mipi_rst_mode", "mipi_pdn_mode", "mipi_mclk_mode", "bt656_mode",
    "bt1120_mode",   "par_mode",      "lvds_rst_id",   "lvds_rst_mode",  "lvds_mclk_id",
    "lvds_mclk_mode", "lvds_i2c_id",  "lvds_i2c_mode", "rst_gpio",       "pdn_gpio",
};

static MI_S32 _MI_SENSOR_CJSONPARSER_GetIntValueSafe(cJSON *js)
{
    if (js)
        return js->valueint;

    return 0;
}

static void _MI_SENSOR_CJSONPARSER_StrncpySafe(char *desc, const char *src, int len)
{
    if (desc && src)
    {
        CamOsStrncpy(desc, src, len - 1);
        desc[len - 1] = '\0';
    }
}

static char *_MI_SENSOR_CJSONPARSER_GetStringValueSafe(cJSON *js)
{
    if (js)
        return js->valuestring;

    return NULL;
}

static void _MI_SENSOR_CJSONPARSER_GetLaneList(cJSON *js, MI_U8 *pu8Lane)
{
    char * pList = _MI_SENSOR_CJSONPARSER_GetStringValueSafe(js);
    char * token;
    MI_S32 i;

    if (!pList || !CamOsStrlen(pList))
        return;

    for (i = 0; i < MI_SENSOR_LANE_MAX && (token = CamOsStrsep(&pList, ",")) != NULL; i++)
        pu8Lane[i] = CamOsStrtol(token, NULL, 10);
}

static MI_U32 _MI_SENSOR_CJSONPARSER_GetHwclass(const char *str)
{
    MI_U32 u32Ret;

    if (!str || !CamOsStrlen(str))
        return E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_MAX;

    if (CamOsStrncmp("mipi", str, CamOsStrlen(str)) == 0)
        u32Ret = E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_MIPI;
    else if (CamOsStrncmp("i2c", str, CamOsStrlen(str)) == 0)
        u32Ret = E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_I2C;
    else if (CamOsStrncmp("clock", str, CamOsStrlen(str)) == 0)
        u32Ret = E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_CLOCK;
    else if (CamOsStrncmp("lvds", str, CamOsStrlen(str)) == 0)
        u32Ret = E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_LVDS;
    else if (CamOsStrncmp("padmux", str, CamOsStrlen(str)) == 0)
        u32Ret = E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_PADMUX;
    else if (CamOsStrncmp("gpio", str, CamOsStrlen(str)) != 0)
        u32Ret = E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_MAX;
    else
        u32Ret = E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_GPIO;

    return u32Ret;
}

static int _MI_SENSOR_CJSONPARSER_CheckCjson(const char *const strPath)
{
    MI_S32  ret;
    CamFsFd fd;

    ret = CamFsOpen(&fd, strPath, CAM_FS_O_RDONLY, 0644);
    if (ret)
    {
        CamOsPrintf(KERN_DEBUG "Open %s Faild  \n", strPath);
        return -1;
    }
    CamFsClose(fd);

    return ret;
}

static MI_S32 _MI_SENSOR_CJSONPARSER_TransMIExternalConfigToMhal(MI_SYSCFG_SENSOR_ExternalConfig_t stMiExternalConfig)
{
    MI_U32 u32SnrPadId = stMiExternalConfig.u32SensorPadId;
    int    eHWClass    = stMiExternalConfig.eHwClass;

    DRV_SENSOR_IfSetExternalConfig(u32SnrPadId, eHWClass, &stMiExternalConfig);

    return MI_SUCCESS;
}

MI_S32 MI_SENSOR_CJSONPARSER_LoadExtrnalConfig(char *strPath)
{
    MI_U8                                  i;
    MI_S32                                 arraySize;
    MI_S32                                 s32Ret = MI_SUCCESS;
    MI_S32                                 snrIdx;
    cJSON *                                pJson = NULL;
    cJSON *                                jsArray;
    cJSON *                                jsArrayObj;
    cJSON *                                jsObj;
    cJSON *                                jsSubObj;
    MI_SYSCFG_SENSOR_ExternalConfigData_t *pstSnrExtCfgData = NULL;

    pstSnrExtCfgData = CamOsMemAlloc(sizeof(MI_SYSCFG_SENSOR_ExternalConfigData_t));
    if (!pstSnrExtCfgData)
    {
        DBG_WRN(158, "alloc memory faill !\n");
        s32Ret = -1;
        goto EXIT;
    }
    CamOsMemset(pstSnrExtCfgData, 0, sizeof(MI_SYSCFG_SENSOR_ExternalConfigData_t));

    if (_MI_SENSOR_CJSONPARSER_CheckCjson(strPath) < 0)
    {
        MI_S32 pathIdx;
        MI_S32 s32FileRet = 0;

        for (pathIdx = 0; pathIdx < 2; pathIdx++)
        {
            s32FileRet = _MI_SENSOR_CJSONPARSER_CheckCjson(g_custSensorCjsonPath[pathIdx]);
            if (s32FileRet == 0)
                break;
        }
        if (s32FileRet != 0)
        {
            s32Ret = MI_SUCCESS;
            goto EXIT;
        }
        strPath = g_custSensorCjsonPath[pathIdx];
    }

    pJson = MI_COMMON_CJSON_Load(strPath);
    if (!pJson)
    {
        DBG_WRN(186, "getCustomerCjson fail !!\n");
        s32Ret = -1;
        goto EXIT;
    }

    if (!MI_COMMON_CJSON_HasObjectItem(pJson, g_modulestr[E_MI_SENSOR_JSON_MODULE_SENSORIF]))
    {
        DBG_WRN(193, "failed to parse cjson g_modulestr:[%s], %s:%d\n", g_modulestr[E_MI_SENSOR_JSON_MODULE_SENSORIF], __FUNCTION__, 193);
        s32Ret = -1;
        goto EXIT;
    }

    jsArray                     = MI_COMMON_CJSON_GetObjectItem(pJson, g_modulestr[E_MI_SENSOR_JSON_MODULE_SENSORIF]);
    arraySize                   = MI_COMMON_CJSON_GetArraySize(jsArray);
    CamOsPrintf(KERN_DEBUG "arraySize=%d\n", arraySize);
    if (arraySize > MI_SENSOR_EXTCFG_MAX)
    {
        DBG_WRN(204, "parse sensor jason get num %d over range %d \n", arraySize, MI_SENSOR_EXTCFG_MAX);
        arraySize = MI_SENSOR_EXTCFG_MAX;
    }
    pstSnrExtCfgData->u32SnrCnt = arraySize;

    for (snrIdx = 0; snrIdx < arraySize; snrIdx++)
    {
        MI_SYSCFG_SENSOR_ExternalConfig_t *pstSnrCfg = &pstSnrExtCfgData->stSnrExtCfg[snrIdx];

        pstSnrCfg->eModuleId      = E_MI_MODULE_ID_SNR;
        jsArrayObj                = MI_COMMON_CJSON_GetArrayItem(jsArray, snrIdx);
        jsObj                     = MI_COMMON_CJSON_GetObjectItem(jsArrayObj, "sensorPad");
        pstSnrCfg->u32SensorPadId = _MI_SENSOR_CJSONPARSER_GetIntValueSafe(jsObj);
        jsObj                     = MI_COMMON_CJSON_GetObjectItem(jsArrayObj, "hwClass");
        pstSnrCfg->eHwClass       = _MI_SENSOR_CJSONPARSER_GetHwclass(_MI_SENSOR_CJSONPARSER_GetStringValueSafe(jsObj));

        jsObj = MI_COMMON_CJSON_GetObjectItem(jsArrayObj, "content");
        if (!jsObj || pstSnrCfg->u32SensorPadId >= MI_SENSOR_PAD_MAX)
            continue;

        if (pstSnrCfg->eHwClass == E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_PADMUX)
        {
            MI_S32 i;
            cJSON *jsSubArray;
            MI_S32 subarraySize;

            if (!MI_COMMON_CJSON_HasObjectItem(jsObj, "groupinfo"))
                continue;
            jsSubArray   = MI_COMMON_CJSON_GetObjectItem(jsObj, "groupinfo");
            subarraySize = MI_COMMON_CJSON_GetArraySize(jsSubArray);
            if (subarraySize == 0)
                continue;
            if (subarraySize > (MI_S32)MI_SENSOR_PADMUX_MAX)
            {
                DBG_WRN(243, "parse vif padmux groupinfo get num %d over range %d \n", subarraySize, (MI_S32)MI_SENSOR_PADMUX_MAX);
                subarraySize = MI_SENSOR_PADMUX_MAX;
            }
            pstSnrCfg->uExternalConfig.tExtCfgPadmux.u32ConfigGroupNum = subarraySize;
            CamOsPrintf(KERN_DEBUG "PADMUX subarraySize = %d\n", subarraySize);

            for (i = 0; i < subarraySize; i++)
            {
                char snrpadmux[MI_SENSOR_PADMUX_NAMELEN] = {0};

                CamOsSprintf(snrpadmux, "snr_sr%d_%s", pstSnrCfg->u32SensorPadId, g_snrPadmuxModeStr[i]);
                jsSubObj = MI_COMMON_CJSON_GetArrayItem(jsSubArray, i);
                jsSubObj = MI_COMMON_CJSON_GetObjectItem(jsSubObj, snrpadmux);
                _MI_SENSOR_CJSONPARSER_StrncpySafe((pstSnrCfg->uExternalConfig.tExtCfgPadmux.stPadMuxConfig + i)->cName, snrpadmux,
                                                   CamOsStrlen(snrpadmux) + 1);
                (pstSnrCfg->uExternalConfig.tExtCfgPadmux.stPadMuxConfig + i)->s32Value = _MI_SENSOR_CJSONPARSER_GetIntValueSafe(jsSubObj);
            }
        }
        else if (pstSnrCfg->eHwClass == E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_GPIO)
        {
            jsSubObj                                           = MI_COMMON_CJSON_GetObjectItem(jsObj, "rst_gpio");
            pstSnrCfg->uExternalConfig.tExtCfgGpio.s16RstGpio = _MI_SENSOR_CJSONPARSER_GetIntValueSafe(jsSubObj);
            jsSubObj                                           = MI_COMMON_CJSON_GetObjectItem(jsObj, "pdn_gpio");
            pstSnrCfg->uExternalConfig.tExtCfgGpio.s16PdnGpio = _MI_SENSOR_CJSONPARSER_GetIntValueSafe(jsSubObj);
        }
        else if (pstSnrCfg->eHwClass == E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_MIPI)
        {
            jsSubObj                                             = MI_COMMON_CJSON_GetObjectItem(jsObj, "lane_number");
            pstSnrCfg->uExternalConfig.tExtCfgMipi.u8LaneNum    = _MI_SENSOR_CJSONPARSER_GetIntValueSafe(jsSubObj);
            jsSubObj                                             = MI_COMMON_CJSON_GetObjectItem(jsObj, "hdr_lane_number");
            pstSnrCfg->uExternalConfig.tExtCfgMipi.u8HdrLaneNum = _MI_SENSOR_CJSONPARSER_GetIntValueSafe(jsSubObj);

            if (!MI_COMMON_CJSON_HasObjectItem(jsObj, "lane_select"))
            {
                DBG_WRN(285, "failed to parse cjson g_modulestr:[%s], %s:%d\n", "lane_select", __FUNCTION__, 285);
                s32Ret = -1;
                goto EXIT;
            }

            jsSubObj = MI_COMMON_CJSON_GetObjectItem(jsObj, "lane_select");
            _MI_SENSOR_CJSONPARSER_GetLaneList(jsSubObj, pstSnrCfg->uExternalConfig.tExtCfgMipi.u8LaneSelect);

            jsSubObj = MI_COMMON_CJSON_GetObjectItem(jsObj, "lane_swap");
            _MI_SENSOR_CJSONPARSER_GetLaneList(jsSubObj, pstSnrCfg->uExternalConfig.tExtCfgMipi.u8LaneSwap);
        }
        else if (pstSnrCfg->eHwClass == E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_I2C)
        {
            char *pSlaveId;

            jsSubObj = MI_COMMON_CJSON_GetObjectItem(jsObj, "slave_id");
            pSlaveId = _MI_SENSOR_CJSONPARSER_GetStringValueSafe(jsSubObj);
            pstSnrCfg->uExternalConfig.tExtCfgI2c.u8SlaveId   = pSlaveId ? CamOsStrtol(pSlaveId, NULL, 0) : 0;
            jsSubObj                                          = MI_COMMON_CJSON_GetObjectItem(jsObj, "bit_rate");
            pstSnrCfg->uExternalConfig.tExtCfgI2c.u32BitRate  = _MI_SENSOR_CJSONPARSER_GetIntValueSafe(jsSubObj);
            jsSubObj                                          = MI_COMMON_CJSON_GetObjectItem(jsObj, "bus_master");
            pstSnrCfg->uExternalConfig.tExtCfgI2c.u8BusMaster = _MI_SENSOR_CJSONPARSER_GetIntValueSafe(jsSubObj);
        }
        else if (pstSnrCfg->eHwClass == E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_CLOCK)
        {
            jsSubObj                                        = MI_COMMON_CJSON_GetObjectItem(jsObj, "mclk");
            pstSnrCfg->uExternalConfig.tExtCfgClock.u32Mclk = _MI_SENSOR_CJSONPARSER_GetIntValueSafe(jsSubObj);
        }
        else if (pstSnrCfg->eHwClass == E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_LVDS)
        {
            jsSubObj                                             = MI_COMMON_CJSON_GetObjectItem(jsObj, "lane_number");
            pstSnrCfg->uExternalConfig.tExtCfgLvds.u8LaneNum    = _MI_SENSOR_CJSONPARSER_GetIntValueSafe(jsSubObj);
            jsSubObj                                             = MI_COMMON_CJSON_GetObjectItem(jsObj, "hdr_lane_number");
            pstSnrCfg->uExternalConfig.tExtCfgLvds.u8HdrLaneNum = _MI_SENSOR_CJSONPARSER_GetIntValueSafe(jsSubObj);

            if (!MI_COMMON_CJSON_HasObjectItem(jsObj, "lane_select"))
            {
                DBG_WRN(347, "failed to parse cjson g_modulestr:[%s], %s:%d\n", "lane_select", __FUNCTION__, 347);
                s32Ret = -1;
                goto EXIT;
            }

            jsSubObj = MI_COMMON_CJSON_GetObjectItem(jsObj, "lane_select");
            _MI_SENSOR_CJSONPARSER_GetLaneList(jsSubObj, pstSnrCfg->uExternalConfig.tExtCfgLvds.u8LaneSelect);

            jsSubObj = MI_COMMON_CJSON_GetObjectItem(jsObj, "lane_swap");
            _MI_SENSOR_CJSONPARSER_GetLaneList(jsSubObj, pstSnrCfg->uExternalConfig.tExtCfgLvds.u8LaneSwap);
        }
    }

    CamOsPrintf(KERN_DEBUG ">>>>>>>>>>>>>>>>>load sensor exter config groupcnt %d \n", pstSnrExtCfgData->u32SnrCnt);
    for (i = 0; i < pstSnrExtCfgData->u32SnrCnt; i++)
    {
        if (pstSnrExtCfgData->stSnrExtCfg[i].eModuleId != E_MI_MODULE_ID_SNR)
        {
            DBG_ERR(383, "get sensor extconfig %d moduleid %d err not sensor %d \n", i, pstSnrExtCfgData->stSnrExtCfg[i].eModuleId,
                    E_MI_MODULE_ID_SNR);
            continue;
        }
        if (pstSnrExtCfgData->stSnrExtCfg[i].u32SensorPadId >= MI_SENSOR_PAD_MAX)
        {
            DBG_ERR(390, "sensor extrcofng %d, sensor pad %d over ranage %d \n ", i, pstSnrExtCfgData->stSnrExtCfg[i].u32SensorPadId,
                    MI_SENSOR_PAD_MAX);
            continue;
        }

        if (pstSnrExtCfgData->stSnrExtCfg[i].eHwClass == E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_PADMUX)
        {
            MI_U8                                    j;
            MI_SYSCFG_SENSOR_ExternalPadMuxConfig_t *pstExtCfgPadMux = &pstSnrExtCfgData->stSnrExtCfg[i].uExternalConfig.tExtCfgPadmux;

            CamOsPrintf(KERN_DEBUG "padmux: \n");
            for (j = 0; j < pstExtCfgPadMux->u32ConfigGroupNum; j++)
            {
                CamOsPrintf(KERN_DEBUG "%s:%d \n", pstExtCfgPadMux->stPadMuxConfig[j].cName, pstExtCfgPadMux->stPadMuxConfig[j].s32Value);
            }
        }
        else if (pstSnrExtCfgData->stSnrExtCfg[i].eHwClass == E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_GPIO)
        {
            MI_SYSCFG_SENSOR_ExternalGpioConfig_t *pstGpioConfig = &pstSnrExtCfgData->stSnrExtCfg[i].uExternalConfig.tExtCfgGpio;

            CamOsPrintf(KERN_DEBUG "[GPIO CONFIG]\nsnr%d rst_gpio:%d pdn_gpio:%d\n", pstSnrExtCfgData->stSnrExtCfg[i].u32SensorPadId,
                        pstGpioConfig->s16RstGpio, pstGpioConfig->s16PdnGpio);
            CamOsPrintf(KERN_DEBUG "\n");
        }
        else if (pstSnrExtCfgData->stSnrExtCfg[i].eHwClass == E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_MIPI)
        {
            MI_U8                                  j;
            MI_SYSCFG_SENSOR_ExternalConfigMipi_t *pstMipiConfig = &pstSnrExtCfgData->stSnrExtCfg[i].uExternalConfig.tExtCfgMipi;

            CamOsPrintf(KERN_DEBUG "mipi lane num %d, hdr lane num %d\n", pstMipiConfig->u8LaneNum, pstMipiConfig->u8HdrLaneNum);
            CamOsPrintf(KERN_DEBUG "lane_select:");
            for (j = 0; j < MI_SENSOR_LANE_MAX; j++)
            {
                CamOsPrintf(KERN_DEBUG "%d ", pstMipiConfig->u8LaneSelect[j]);
            }
            CamOsPrintf(KERN_DEBUG "\n");
            CamOsPrintf(KERN_DEBUG "lane_swap:");
            for (j = 0; j < MI_SENSOR_LANE_MAX; j++)
            {
                CamOsPrintf(KERN_CONT "%d ", pstMipiConfig->u8LaneSwap[j]);
            }
            CamOsPrintf(KERN_DEBUG "\n");
        }
        else if (pstSnrExtCfgData->stSnrExtCfg[i].eHwClass == E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_I2C)
        {
            MI_SYSCFG_SENSOR_ExternalConfigI2c_t *pstI2cConfig = &pstSnrExtCfgData->stSnrExtCfg[i].uExternalConfig.tExtCfgI2c;

            CamOsPrintf(KERN_DEBUG "I2C bitrate %d, slaveid %d busmaster %d \n", pstI2cConfig->u32BitRate, pstI2cConfig->u8SlaveId,
                        pstI2cConfig->u8BusMaster);
        }
        else if (pstSnrExtCfgData->stSnrExtCfg[i].eHwClass == E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_CLOCK)
        {
            MI_SYSCFG_SENSOR_ExternalConfigClock_t *pstClockConfig = &pstSnrExtCfgData->stSnrExtCfg[i].uExternalConfig.tExtCfgClock;

            CamOsPrintf(KERN_DEBUG "Mclk %d \n", pstClockConfig->u32Mclk);
        }
        else if (pstSnrExtCfgData->stSnrExtCfg[i].eHwClass == E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_LVDS)
        {
            MI_U8                                  j;
            MI_SYSCFG_SENSOR_ExternalConfigLvds_t *pstLvdsConfig = &pstSnrExtCfgData->stSnrExtCfg[i].uExternalConfig.tExtCfgLvds;

            CamOsPrintf(KERN_DEBUG "lvds lane num %d, hdr lane num %d\n", pstLvdsConfig->u8LaneNum, pstLvdsConfig->u8HdrLaneNum);
            CamOsPrintf(KERN_DEBUG "lane_select:");
            for (j = 0; j < MI_SENSOR_LANE_MAX; j++)
            {
                CamOsPrintf(KERN_DEBUG "%d ", pstLvdsConfig->u8LaneSelect[j]);
            }
            CamOsPrintf(KERN_DEBUG "\n");
            CamOsPrintf(KERN_DEBUG "lane_swap:");
            for (j = 0; j < MI_SENSOR_LANE_MAX; j++)
            {
                CamOsPrintf(KERN_CONT "%d ", pstLvdsConfig->u8LaneSwap[j]);
            }
            CamOsPrintf(KERN_DEBUG "\n");
        }
        else
        {
            DBG_WRN(476, "sensor extrcofng %d, hw class %d overrage %d\n ", i, pstSnrExtCfgData->stSnrExtCfg[i].eHwClass,
                    E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_MAX);
        }
    }

    for (i = 0; i < pstSnrExtCfgData->u32SnrCnt; i++)
    {
        if (pstSnrExtCfgData->stSnrExtCfg[i].u32SensorPadId >= MI_SENSOR_PAD_MAX)
            continue;

        _MI_SENSOR_CJSONPARSER_TransMIExternalConfigToMhal(pstSnrExtCfgData->stSnrExtCfg[i]);
    }

EXIT:
    if (pJson)
        MI_COMMON_CJSON_Delete(pJson);
    if (pstSnrExtCfgData)
        CamOsMemRelease(pstSnrExtCfgData);

    return s32Ret;
}
