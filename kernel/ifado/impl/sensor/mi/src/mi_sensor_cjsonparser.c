#include "cam_fs_wrapper.h"
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "../../../../interface/include/common/mi_common_cjson.h"
#include "../../../../interface/include/internal/kernel/mi_print.h"
#include "../../../../interface/include/sensor/mi_sensor_internal.h"
#include "../../drv/inc/sensorif/drv_sensor_if.h"
#include "../inc/mi_sensor_cjsonparser.h"
#include "../inc/mi_syscfg_sensor_datatype.h"

#define MI_PRINT_MATCH IS_PRINT_MATCH_sensor

#define MI_SENSOR_PAD_MAX        3
#define MI_SENSOR_EXTCFG_MAX     48
#define MI_SENSOR_PADMUX_MAX     18
#define MI_SENSOR_GPIO_MAX       1
#define MI_SENSOR_LANE_MAX       16
#define MI_SENSOR_PADMUX_NAMELEN 32

typedef enum
{
    E_MI_SENSOR_JSON_MODULE_SENSORIF,
    E_MI_SENSOR_JSON_MODULE_MAX,
} MI_SENSOR_JsonModule_e;

MI_BOOL IS_PRINT_MATCH_sensor(int level, const char *file, const char *func);

static const char *g_modulestr[] = {"SensorIF"};

static char g_custSensorCjsonPath[2][32] = {"/config/sensor_v3.json", "/config/model/sensor_v3.json"};

const char *g_snrPadmuxModeStr[MI_SENSOR_PADMUX_MAX] = {
    "mipi_mode",   "mipi_rst_id", "mipi_rst_mode", "mipi_mclk_id", "mipi_mclk_mode", "mipi_pdn_id",
    "mipi_pdn_mode", "mipi_i2c_id", "mipi_i2c_mode", "bt656_mode",   "bt1120_mode",    "par_mode",
    "lvds_rst_id", "lvds_rst_mode", "lvds_mclk_id", "lvds_mclk_mode", "lvds_i2c_id",   "lvds_i2c_mode",
};

const char *g_snrGpioModeStr[MI_SENSOR_GPIO_MAX] = {"vif_sr_gpio_puse_0"};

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
    char * pszList = _MI_SENSOR_CJSONPARSER_GetStringValueSafe(js);
    char * token;
    MI_S32 i;

    if (!pszList || !*pszList)
        return;

    for (i = 0; i < MI_SENSOR_LANE_MAX && (token = CamOsStrsep(&pszList, ",")) != NULL; i++)
        pu8Lane[i] = CamOsStrtol(token, NULL, 10);
}

static MI_U32 _MI_SENSOR_CJSONPARSER_GetHwclass(const char *str)
{
    MI_U32 u32Ret;

    if (!str || !*str)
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
    DRV_SENSOR_IF_SetExternalConfig(stMiExternalConfig.u32SensorPadId, stMiExternalConfig.eHwClass, &stMiExternalConfig);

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
    MI_SYSCFG_SENSOR_ExternalConfigData_t *pstSnrExtCfgData;

    pstSnrExtCfgData = CamOsMemAlloc(sizeof(MI_SYSCFG_SENSOR_ExternalConfigData_t));
    if (!pstSnrExtCfgData)
    {
        DBG_WRN(158, "alloc memory faill !\n");
        return -1;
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
            goto EXIT_FREE;
        }
        strPath = g_custSensorCjsonPath[pathIdx];
    }

    pJson = mi_common_CjsonLoad(strPath);
    if (!pJson)
    {
        DBG_WRN(186, "getCustomerCjson fail !!\n");
        s32Ret = -1;
        goto EXIT_FREE;
    }

    if (!mi_common_CjsonHasObjectItem(pJson, g_modulestr[E_MI_SENSOR_JSON_MODULE_SENSORIF]))
    {
        DBG_WRN(193, "failed to parse cjson g_modulestr:[%s], %s:%d\n", g_modulestr[E_MI_SENSOR_JSON_MODULE_SENSORIF], __FUNCTION__, 193);
        s32Ret = -1;
        goto EXIT;
    }

    jsArray                     = mi_common_CjsonGetObjectItem(pJson, g_modulestr[E_MI_SENSOR_JSON_MODULE_SENSORIF]);
    arraySize                   = mi_common_CjsonGetArraySize(jsArray);
    pstSnrExtCfgData->u32SnrCnt = arraySize;
    CamOsPrintf("arraySize=%d\n", arraySize);
    if (arraySize > MI_SENSOR_EXTCFG_MAX)
    {
        DBG_WRN(204, "parse sensor jason get num %d over range %d \n", arraySize, MI_SENSOR_EXTCFG_MAX);
        arraySize                   = MI_SENSOR_EXTCFG_MAX;
        pstSnrExtCfgData->u32SnrCnt = arraySize;
    }

    for (snrIdx = 0; snrIdx < arraySize; snrIdx++)
    {
        MI_SYSCFG_SENSOR_ExternalConfig_t *pstSnrCfg = &pstSnrExtCfgData->stSnrExtCfg[snrIdx];

        pstSnrCfg->eModuleId      = E_MI_MODULE_ID_SNR;
        jsArrayObj                = mi_common_CjsonGetArrayItem(jsArray, snrIdx);
        jsObj                     = mi_common_CjsonGetObjectItem(jsArrayObj, "sensorPad");
        pstSnrCfg->u32SensorPadId = _MI_SENSOR_CJSONPARSER_GetIntValueSafe(jsObj);
        jsObj                     = mi_common_CjsonGetObjectItem(jsArrayObj, "hwClass");
        pstSnrCfg->eHwClass       = _MI_SENSOR_CJSONPARSER_GetHwclass(_MI_SENSOR_CJSONPARSER_GetStringValueSafe(jsObj));

        jsObj = mi_common_CjsonGetObjectItem(jsArrayObj, "content");
        if (!jsObj)
            continue;

        if (pstSnrCfg->eHwClass == E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_PADMUX)
        {
            MI_S32 i;
            cJSON *jsSubArray;
            MI_S32 subarraySize;

            if (!mi_common_CjsonHasObjectItem(jsObj, "groupinfo"))
                continue;
            jsSubArray   = mi_common_CjsonGetObjectItem(jsObj, "groupinfo");
            subarraySize = mi_common_CjsonGetArraySize(jsSubArray);
            if (subarraySize == 0)
                continue;
            if (subarraySize > MI_SENSOR_PADMUX_MAX)
            {
                DBG_WRN(244, "parse vif padmux groupinfo get num %d over range %d \n", subarraySize, MI_SENSOR_PADMUX_MAX);
                subarraySize = MI_SENSOR_PADMUX_MAX;
            }
            pstSnrCfg->uExternalConfig.tExtCfgPadmux.u32ConfigGroupNum = subarraySize;
            DBG_WRN(250, "PADMUX subarraySize = %d\n", subarraySize);

            for (i = 0; i < subarraySize; i++)
            {
                char snrpadmux[MI_SENSOR_PADMUX_NAMELEN] = {0};

                CamOsSprintf(snrpadmux, "snr_sr%d_%s", pstSnrCfg->u32SensorPadId, g_snrPadmuxModeStr[i]);
                jsSubObj = mi_common_CjsonGetArrayItem(jsSubArray, i);
                jsSubObj = mi_common_CjsonGetObjectItem(jsSubObj, snrpadmux);
                _MI_SENSOR_CJSONPARSER_StrncpySafe(pstSnrCfg->uExternalConfig.tExtCfgPadmux.stPadMuxConfig[i].cName, snrpadmux,
                                                   CamOsStrlen(snrpadmux) + 1);
                pstSnrCfg->uExternalConfig.tExtCfgPadmux.stPadMuxConfig[i].s32Value = _MI_SENSOR_CJSONPARSER_GetIntValueSafe(jsSubObj);
            }
        }
        else if (pstSnrCfg->eHwClass == E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_GPIO)
        {
            MI_S32 i;
            cJSON *jsSubArray;
            MI_S32 subarraySize;

            if (!mi_common_CjsonHasObjectItem(jsObj, "groupinfo"))
                continue;
            jsSubArray   = mi_common_CjsonGetObjectItem(jsObj, "groupinfo");
            subarraySize = mi_common_CjsonGetArraySize(jsSubArray);
            if (subarraySize == 0)
                continue;
            DBG_WRN(284, "GPIO subarraySize = %d\n", subarraySize);
            CamOsPrintf("sensor pad %d: gpio settings in the json file are not used, see the device tree\n", pstSnrCfg->u32SensorPadId);
            if (subarraySize > MI_SENSOR_GPIO_MAX)
            {
                DBG_WRN(288, "parse vif GPIO groupinfo get num %d over range %d \n", subarraySize, MI_SENSOR_GPIO_MAX);
                subarraySize = MI_SENSOR_GPIO_MAX;
            }
            pstSnrCfg->uExternalConfig.tExtCfgGpio.u32ConfigGroupNum = subarraySize;

            for (i = 0; i < subarraySize; i++)
            {
                jsSubObj = mi_common_CjsonGetArrayItem(jsSubArray, i);
                jsSubObj = mi_common_CjsonGetObjectItem(jsSubObj, g_snrGpioModeStr[i]);
                _MI_SENSOR_CJSONPARSER_StrncpySafe(pstSnrCfg->uExternalConfig.tExtCfgGpio.stGpioConfig[i].cName, g_snrGpioModeStr[i],
                                                   CamOsStrlen(g_snrGpioModeStr[i]) + 1);
                pstSnrCfg->uExternalConfig.tExtCfgGpio.stGpioConfig[i].s32Value = _MI_SENSOR_CJSONPARSER_GetIntValueSafe(jsSubObj);
            }
        }
        else if (pstSnrCfg->eHwClass == E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_MIPI)
        {
            jsSubObj                                             = mi_common_CjsonGetObjectItem(jsObj, "lane_number");
            pstSnrCfg->uExternalConfig.tExtCfgMipi.u8LaneNum    = _MI_SENSOR_CJSONPARSER_GetIntValueSafe(jsSubObj);
            jsSubObj                                             = mi_common_CjsonGetObjectItem(jsObj, "hdr_lane_number");
            pstSnrCfg->uExternalConfig.tExtCfgMipi.u8HdrLaneNum = _MI_SENSOR_CJSONPARSER_GetIntValueSafe(jsSubObj);

            if (!mi_common_CjsonHasObjectItem(jsObj, "lane_select"))
            {
                DBG_WRN(317, "failed to parse cjson g_modulestr:[%s], %s:%d\n", "lane_select", __FUNCTION__, 317);
                s32Ret = -1;
                goto EXIT;
            }

            _MI_SENSOR_CJSONPARSER_GetLaneList(mi_common_CjsonGetObjectItem(jsObj, "lane_select"),
                                               pstSnrCfg->uExternalConfig.tExtCfgMipi.u8LaneSelect);

            _MI_SENSOR_CJSONPARSER_GetLaneList(mi_common_CjsonGetObjectItem(jsObj, "lane_swap"),
                                               pstSnrCfg->uExternalConfig.tExtCfgMipi.u8LaneSwap);
        }
        else if (pstSnrCfg->eHwClass == E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_I2C)
        {
            const char *pszSlaveId;

            jsSubObj   = mi_common_CjsonGetObjectItem(jsObj, "slave_id");
            pszSlaveId = _MI_SENSOR_CJSONPARSER_GetStringValueSafe(jsSubObj);
            if (pszSlaveId)
                pstSnrCfg->uExternalConfig.tExtCfgI2c.u8SlaveId = CamOsStrtol(pszSlaveId, NULL, 0);
            jsSubObj                                          = mi_common_CjsonGetObjectItem(jsObj, "bit_rate");
            pstSnrCfg->uExternalConfig.tExtCfgI2c.u32BitRate  = _MI_SENSOR_CJSONPARSER_GetIntValueSafe(jsSubObj);
            jsSubObj                                          = mi_common_CjsonGetObjectItem(jsObj, "bus_master");
            pstSnrCfg->uExternalConfig.tExtCfgI2c.u8BusMaster = _MI_SENSOR_CJSONPARSER_GetIntValueSafe(jsSubObj);
            if (mi_common_CjsonHasObjectItem(jsObj, "bit_rate") || mi_common_CjsonHasObjectItem(jsObj, "bus_master"))
                CamOsPrintf("sensor pad %d: bit_rate and bus_master in the json file are not used, see the device tree\n", pstSnrCfg->u32SensorPadId);
        }
        else if (pstSnrCfg->eHwClass == E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_CLOCK)
        {
            jsSubObj                                        = mi_common_CjsonGetObjectItem(jsObj, "mclk");
            pstSnrCfg->uExternalConfig.tExtCfgClock.u32Mclk = _MI_SENSOR_CJSONPARSER_GetIntValueSafe(jsSubObj);
        }
        else if (pstSnrCfg->eHwClass == E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_LVDS)
        {
            jsSubObj                                             = mi_common_CjsonGetObjectItem(jsObj, "lane_number");
            pstSnrCfg->uExternalConfig.tExtCfgLvds.u8LaneNum    = _MI_SENSOR_CJSONPARSER_GetIntValueSafe(jsSubObj);
            jsSubObj                                             = mi_common_CjsonGetObjectItem(jsObj, "hdr_lane_number");
            pstSnrCfg->uExternalConfig.tExtCfgLvds.u8HdrLaneNum = _MI_SENSOR_CJSONPARSER_GetIntValueSafe(jsSubObj);

            if (!mi_common_CjsonHasObjectItem(jsObj, "lane_select"))
            {
                DBG_WRN(379, "failed to parse cjson g_modulestr:[%s], %s:%d\n", "lane_select", __FUNCTION__, 379);
                s32Ret = -1;
                goto EXIT;
            }

            _MI_SENSOR_CJSONPARSER_GetLaneList(mi_common_CjsonGetObjectItem(jsObj, "lane_select"),
                                               pstSnrCfg->uExternalConfig.tExtCfgLvds.u8LaneSelect);

            _MI_SENSOR_CJSONPARSER_GetLaneList(mi_common_CjsonGetObjectItem(jsObj, "lane_swap"),
                                               pstSnrCfg->uExternalConfig.tExtCfgLvds.u8LaneSwap);
        }
    }

    CamOsPrintf(">>>>>>>>>>>>>>>>>load sensor exter config groupcnt %d \n", pstSnrExtCfgData->u32SnrCnt);
    for (i = 0; i < pstSnrExtCfgData->u32SnrCnt; i++)
    {
        if (pstSnrExtCfgData->stSnrExtCfg[i].eModuleId != E_MI_MODULE_ID_SNR)
        {
            DBG_ERR(415, "get sensor extconfig %d moduleid %d err not sensor %d \n", i, pstSnrExtCfgData->stSnrExtCfg[i].eModuleId,
                    E_MI_MODULE_ID_SNR);
            continue;
        }
        if (pstSnrExtCfgData->stSnrExtCfg[i].u32SensorPadId >= MI_SENSOR_PAD_MAX)
        {
            DBG_ERR(422, "sensor extrcofng %d, sensor pad %d over ranage %d \n ", i, pstSnrExtCfgData->stSnrExtCfg[i].u32SensorPadId,
                    MI_SENSOR_PAD_MAX);
            continue;
        }

        if (pstSnrExtCfgData->stSnrExtCfg[i].eHwClass == E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_PADMUX)
        {
            MI_U8                                    j;
            MI_SYSCFG_SENSOR_ExternalPadMuxConfig_t *pstExtCfgPadMux = &pstSnrExtCfgData->stSnrExtCfg[i].uExternalConfig.tExtCfgPadmux;

            CamOsPrintf("padmux: \n");
            for (j = 0; j < pstExtCfgPadMux->u32ConfigGroupNum; j++)
            {
                CamOsPrintf("%s:%d \n", pstExtCfgPadMux->stPadMuxConfig[j].cName, pstExtCfgPadMux->stPadMuxConfig[j].s32Value);
            }
        }
        else if (pstSnrExtCfgData->stSnrExtCfg[i].eHwClass == E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_GPIO)
        {
            MI_U8                                  j;
            MI_SYSCFG_SENSOR_ExternalGpioConfig_t *pstGpioConfig = &pstSnrExtCfgData->stSnrExtCfg[i].uExternalConfig.tExtCfgGpio;

            CamOsPrintf("Gpio config: \n");
            for (j = 0; j < pstGpioConfig->u32ConfigGroupNum; j++)
            {
                CamOsPrintf("%s:%d \n", pstGpioConfig->stGpioConfig[j].cName, pstGpioConfig->stGpioConfig[j].s32Value);
            }
        }
        else if (pstSnrExtCfgData->stSnrExtCfg[i].eHwClass == E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_MIPI)
        {
            MI_U8                                  j;
            MI_SYSCFG_SENSOR_ExternalConfigMipi_t *pstMipiConfig = &pstSnrExtCfgData->stSnrExtCfg[i].uExternalConfig.tExtCfgMipi;

            CamOsPrintf("mipi lane num %d, hdr lane num %d\n", pstMipiConfig->u8LaneNum, pstMipiConfig->u8HdrLaneNum);
            CamOsPrintf("lane_select:");
            for (j = 0; j < MI_SENSOR_LANE_MAX; j++)
            {
                CamOsPrintf(KERN_CONT "%d ", pstMipiConfig->u8LaneSelect[j]);
            }
            CamOsPrintf("\n");
            CamOsPrintf("lane_swap:");
            for (j = 0; j < MI_SENSOR_LANE_MAX; j++)
            {
                CamOsPrintf(KERN_CONT "%d ", pstMipiConfig->u8LaneSwap[j]);
            }
            CamOsPrintf("\n");
        }
        else if (pstSnrExtCfgData->stSnrExtCfg[i].eHwClass == E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_I2C)
        {
            MI_SYSCFG_SENSOR_ExternalConfigI2c_t *pstI2cConfig = &pstSnrExtCfgData->stSnrExtCfg[i].uExternalConfig.tExtCfgI2c;

            CamOsPrintf("I2C bitrate %d, slaveid %d busmaster %d \n", pstI2cConfig->u32BitRate, pstI2cConfig->u8SlaveId,
                        pstI2cConfig->u8BusMaster);
        }
        else if (pstSnrExtCfgData->stSnrExtCfg[i].eHwClass == E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_CLOCK)
        {
            MI_SYSCFG_SENSOR_ExternalConfigClock_t *pstClockConfig = &pstSnrExtCfgData->stSnrExtCfg[i].uExternalConfig.tExtCfgClock;

            CamOsPrintf("Mclk %d \n", pstClockConfig->u32Mclk);
        }
        else if (pstSnrExtCfgData->stSnrExtCfg[i].eHwClass == E_MI_SNR_EXTERNAL_CONFIG_HW_CLASS_LVDS)
        {
            MI_U8                                  j;
            MI_SYSCFG_SENSOR_ExternalConfigLvds_t *pstLvdsConfig = &pstSnrExtCfgData->stSnrExtCfg[i].uExternalConfig.tExtCfgLvds;

            CamOsPrintf("lvds lane num %d, hdr lane num %d\n", pstLvdsConfig->u8LaneNum, pstLvdsConfig->u8HdrLaneNum);
            CamOsPrintf("lane_select:");
            for (j = 0; j < MI_SENSOR_LANE_MAX; j++)
            {
                CamOsPrintf(KERN_CONT "%d ", pstLvdsConfig->u8LaneSelect[j]);
            }
            CamOsPrintf("\n");
            CamOsPrintf("lane_swap:");
            for (j = 0; j < MI_SENSOR_LANE_MAX; j++)
            {
                CamOsPrintf(KERN_CONT "%d ", pstLvdsConfig->u8LaneSwap[j]);
            }
            CamOsPrintf("\n");
        }
        else
        {
            DBG_WRN(508, "sensor extrcofng %d, hw class %d overrage %d\n ", i, pstSnrExtCfgData->stSnrExtCfg[i].eHwClass,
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
    mi_common_CjsonDelete(pJson);
EXIT_FREE:
    CamOsMemRelease(pstSnrExtCfgData);

    return s32Ret;
}
