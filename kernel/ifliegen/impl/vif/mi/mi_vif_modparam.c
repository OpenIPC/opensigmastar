#include "mi_common_cjson.h"
#include "mi_common_modparam.h"
#include "drv_gpio_io.h"
#include "drv_vif_virt.h"
#include "mi_vif_impl_datatype.h"
#include "mi_vif_impl.h"
#include "mi_vif_modparam.h"
#include "vif_macros.h"

#define MI_VIF_PATGEN_PARAM_NUM 9
#define MI_VIF_THREAD_PRIORITY  98
#define MI_VIF_MONITOR_TIMER_MS 1500
#define MI_VIF_PARAM_INVALID    0xff

#define MI_VIF_PARAM_MOD      "E_MI_MODULE_ID_VIF"
#define MI_VIF_ATTR_PRINT(fmt, args...) \
    MI_SYS_PROC_Print(4, 0, "\001" "c" "\001" "7", "\x1b[1;37m", fmt, IS_PRINT_MATCH_vif, "", "", "", ##args)

extern MI_VIF_IMPL_ModRes_t *gp_stVifModRes;

cJSON *MI_COMMON_MODPARAM_GetCjsonObjectItem(const char *const modid, const char *const val_name);

extern char g_pVifExternalConfig[MI_VIF_EXTERNAL_CONFIG_LEN];

void MI_VIF_MODPARAM_ModuleCtlAttrPrint(void)
{
    MI_VIF_GROUP                 u32GroupId;
    MI_VIF_DEV                   u32DevId;
    MI_VIF_PORT                  u32PortId;
    MI_VIF_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr = gp_stVifModRes->pstModuleCtlAttr;

    MI_VIF_ATTR_PRINT("\n\r--------------------- start dump vif Module Control Attr -----------------------\n");
    MI_VIF_ATTR_PRINT("\n\r%10s%13s%11s%15s%19s%20s\n", "ModuleId", "bSupportIrq", "bUseReset", "bUseHWTimer", "u32threadPriority",
                      "u32CpuMaskAffinity", "vif_clk");
    MI_VIF_ATTR_PRINT("\r");
    MI_VIF_ATTR_PRINT("%10d", E_MI_MODULE_ID_VIF);
    MI_VIF_ATTR_PRINT("%13d", pstModuleCtlAttr->bSupportIrq);
    MI_VIF_ATTR_PRINT("%11d", pstModuleCtlAttr->bUseReset);
    MI_VIF_ATTR_PRINT("%15d", pstModuleCtlAttr->bUseHWTimer);
    MI_VIF_ATTR_PRINT("%19d", pstModuleCtlAttr->u32threadPriority);
    MI_VIF_ATTR_PRINT("%20d", pstModuleCtlAttr->u32CpuMaskAffinity);
    MI_VIF_ATTR_PRINT("%19d", pstModuleCtlAttr->u32VifClkRate);
    MI_VIF_ATTR_PRINT("\n");

    MI_VIF_ATTR_PRINT("\n\r%9s%22s\n", "GroupId", "patgen(w,h,fps,fieldEn,chn,En,fmt)");
    for (u32GroupId = 0; u32GroupId < MI_VIF_GROUP_NUM_MAX; u32GroupId++)
    {
        MI_VIF_IMPL_GroupCtlAttr_t *pstGroupCtlAttr = &gp_stVifModRes->pstModuleCtlAttr->stGroupCtlAttr[u32GroupId];

        MI_VIF_ATTR_PRINT("\r");
        MI_VIF_ATTR_PRINT("%7d", u32GroupId);
        MI_VIF_ATTR_PRINT("%5d%5d%3d%2d%2d%2d%3d", pstGroupCtlAttr->stVifPatGen.nWidth, pstGroupCtlAttr->stVifPatGen.nHeight,
                          pstGroupCtlAttr->stVifPatGen.nFps, pstGroupCtlAttr->stVifPatGen.nFieldModeEnable, pstGroupCtlAttr->stVifPatGen.nChn,
                          pstGroupCtlAttr->stVifPatGen.nEnable, pstGroupCtlAttr->stVifPatGen.eInputFmt);
        MI_VIF_ATTR_PRINT("\n");
    }

    MI_VIF_ATTR_PRINT("\n\r%7s%15s%18s\n", "DevId", "DevDebugLevel", "ChnNeedUseOutputId");
    for (u32DevId = 0; u32DevId < MI_VIF_DEV_NUM_MAX; u32DevId++)
    {
        MI_VIF_IMPL_DevCtlAttr_t *pstDevCtlAttr =
            &gp_stVifModRes->pstModuleCtlAttr->stGroupCtlAttr[MI_VIF_GROUP_OF(u32DevId)].stDevCtlAttr[MI_VIF_DEV_OF(u32DevId)];

        MI_VIF_ATTR_PRINT("\r");
        MI_VIF_ATTR_PRINT("%7d", u32DevId);
        MI_VIF_ATTR_PRINT("%15d", pstDevCtlAttr->u32DevDebugLevel);
        MI_VIF_ATTR_PRINT("%18d", pstModuleCtlAttr->stDrvChnCtlAttr[u32DevId].u32ChnNeedUseOutputId);
        MI_VIF_ATTR_PRINT("\n");
    }

    MI_VIF_ATTR_PRINT("\n\r%7s%15s\n", "DevId", "bDevEnableFrameStartPts");
    for (u32DevId = 0; u32DevId < MI_VIF_DEV_NUM_MAX; u32DevId++)
    {
        MI_VIF_IMPL_DevCtlAttr_t *pstDevCtlAttr =
            &gp_stVifModRes->pstModuleCtlAttr->stGroupCtlAttr[MI_VIF_GROUP_OF(u32DevId)].stDevCtlAttr[MI_VIF_DEV_OF(u32DevId)];

        MI_VIF_ATTR_PRINT("\r");
        MI_VIF_ATTR_PRINT("%7d", u32DevId);
        MI_VIF_ATTR_PRINT("%15d", pstDevCtlAttr->bDevEnableFrameStartPts);
        MI_VIF_ATTR_PRINT("\n");
    }

    MI_VIF_ATTR_PRINT("\n\r%7s%8s%11s%14s%15s\n", "DevId", "PortId", "CrcEnable", "CompressMode", "ChangeBufMode");
    for (u32DevId = 0; u32DevId < MI_VIF_DEV_NUM_MAX; u32DevId++)
    {
        for (u32PortId = 0; u32PortId < MI_VIF_PORT_NUM_MAX; u32PortId++)
        {
            MI_VIF_IMPL_PortCtlAttr_t *pstPortCtlAttr = &gp_stVifModRes->pstModuleCtlAttr->stGroupCtlAttr[MI_VIF_GROUP_OF(u32DevId)]
                                                             .stDevCtlAttr[MI_VIF_DEV_OF(u32DevId)]
                                                             .stPortCtlAttr[u32PortId];

            MI_VIF_ATTR_PRINT("\r");
            MI_VIF_ATTR_PRINT("%7d", u32DevId);
            MI_VIF_ATTR_PRINT("%8d", u32PortId);
            MI_VIF_ATTR_PRINT("%11d", pstPortCtlAttr->bCrcEnable);
            MI_VIF_ATTR_PRINT("%14d", pstPortCtlAttr->u8CompressMode);
            MI_VIF_ATTR_PRINT("%15d", pstPortCtlAttr->u8ChangeBufMode);
            MI_VIF_ATTR_PRINT("\n");
        }
    }
    MI_VIF_ATTR_PRINT("\n\r--------------------- End dump vif Module Control Attr -----------------------\n");
}

MI_S32 MI_VIF_MODPARAM_PortCtlAttrInit(void)
{
    MI_U32                     u32DevId    = 0;
    MI_U32                     u32PortId   = 0;
    MI_U32                     u32ParamId  = 0;
    MI_S32                     s32Ret      = MI_SUCCESS;
    MI_U32                     u32ParamNum = MI_VIF_DEV_NUM_MAX * MI_VIF_PORT_NUM_MAX;
    MI_U8                      u8CompressMode[MI_VIF_DEV_NUM_MAX * MI_VIF_PORT_NUM_MAX]  = {MI_VIF_PARAM_INVALID};
    MI_BOOL                    bCrcEnable[MI_VIF_DEV_NUM_MAX * MI_VIF_PORT_NUM_MAX]      = {0};
    MI_U8                      u8ChangeBufMode[MI_VIF_DEV_NUM_MAX * MI_VIF_PORT_NUM_MAX] = {0};
    MI_VIF_IMPL_PortCtlAttr_t *pstPortCtlAttr;

    for (u32ParamId = 0; u32ParamId < MI_VIF_DEV_NUM_MAX * MI_VIF_PORT_NUM_MAX; u32ParamId++)
    {
        u8CompressMode[u32ParamId] = MI_VIF_PARAM_INVALID;
    }
    MI_COMMON_MODPARAM_GETARRAY(MI_VIF_PARAM_MOD, "bCrcEnable", E_MI_MODPARAMTYPE_MI_BOOL, MI_VIF_DEV_NUM_MAX * MI_VIF_PORT_NUM_MAX, bCrcEnable,
                                &u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY(MI_VIF_PARAM_MOD, "u8CompressMode", E_MI_MODPARAMTYPE_MI_U8, MI_VIF_DEV_NUM_MAX * MI_VIF_PORT_NUM_MAX,
                                u8CompressMode, &u32ParamNum);
    MI_COMMON_MODPARAM_GETARRAY(MI_VIF_PARAM_MOD, "u8ChangeBufMode", E_MI_MODPARAMTYPE_MI_U8, MI_VIF_DEV_NUM_MAX * MI_VIF_PORT_NUM_MAX,
                                u8ChangeBufMode, &u32ParamNum);

    for (u32DevId = 0; u32DevId < MI_VIF_DEV_NUM_MAX; u32DevId++)
    {
        for (u32PortId = 0; u32PortId < MI_VIF_PORT_NUM_MAX; u32PortId++)
        {
            u32ParamId     = u32DevId * MI_VIF_PORT_NUM_MAX + u32PortId;
            pstPortCtlAttr = &gp_stVifModRes->pstModuleCtlAttr->stGroupCtlAttr[MI_VIF_GROUP_OF(u32DevId)]
                                  .stDevCtlAttr[MI_VIF_DEV_OF(u32DevId)]
                                  .stPortCtlAttr[u32PortId];
            pstPortCtlAttr->u8CompressMode  = u8CompressMode[u32ParamId];
            pstPortCtlAttr->bCrcEnable      = bCrcEnable[u32ParamId];
            pstPortCtlAttr->u8ChangeBufMode = u8ChangeBufMode[u32ParamId];
        }
    }
    return s32Ret;
}

MI_S32 MI_VIF_MODPARAM_DevCtlAttrInit(void)
{
    MI_U32                       u32Id          = 0;
    MI_S32                       s32Ret         = MI_SUCCESS;
    MI_U32                       u32DevParamNum = MI_VIF_DEV_NUM_MAX;
    MI_U32                       u32ChnParamNum = VIF_VIRT_CHN_MAX;
    MI_U32                       u32DevDebugLevel[MI_VIF_DEV_NUM_MAX]        = {0};
    MI_BOOL                      bDevEnableFrameStartPts[MI_VIF_DEV_NUM_MAX] = {0};
    MI_U8                        u32ChnNeedUseOutputId[VIF_VIRT_CHN_MAX]     = {MI_VIF_PARAM_INVALID};
    MI_VIF_IMPL_DevCtlAttr_t    *pstDevCtlAttr;
    MI_VIF_IMPL_DrvChnCtlAttr_t *pstDrvChnCtlAttr;

    CamOsMemset(u32ChnNeedUseOutputId, MI_VIF_PARAM_INVALID, sizeof(u32ChnNeedUseOutputId));
    MI_COMMON_MODPARAM_GETARRAY(MI_VIF_PARAM_MOD, "u32DevDebugLevel", E_MI_MODPARAMTYPE_MI_U32, MI_VIF_DEV_NUM_MAX, u32DevDebugLevel,
                                &u32DevParamNum);
    MI_COMMON_MODPARAM_GETARRAY(MI_VIF_PARAM_MOD, "bDevEnableFrameStartPts", E_MI_MODPARAMTYPE_MI_BOOL, MI_VIF_DEV_NUM_MAX,
                                bDevEnableFrameStartPts, &u32DevParamNum);
    MI_COMMON_MODPARAM_GETARRAY(MI_VIF_PARAM_MOD, "u32ChnNeedUseOuputId", E_MI_MODPARAMTYPE_MI_U8, VIF_VIRT_CHN_MAX, u32ChnNeedUseOutputId,
                                &u32ChnParamNum);

    for (u32Id = 0; u32Id < MI_VIF_DEV_NUM_MAX; u32Id++)
    {
        pstDevCtlAttr = &gp_stVifModRes->pstModuleCtlAttr->stGroupCtlAttr[MI_VIF_GROUP_OF(u32Id)].stDevCtlAttr[MI_VIF_DEV_OF(u32Id)];
        pstDevCtlAttr->u32DevDebugLevel        = u32DevDebugLevel[u32Id];
        pstDevCtlAttr->bDevEnableFrameStartPts = bDevEnableFrameStartPts[u32Id];
    }
    for (u32Id = 0; u32Id < VIF_VIRT_CHN_MAX; u32Id++)
    {
        pstDrvChnCtlAttr                       = &gp_stVifModRes->pstModuleCtlAttr->stDrvChnCtlAttr[u32Id];
        pstDrvChnCtlAttr->u32ChnNeedUseOutputId = u32ChnNeedUseOutputId[u32Id];
    }
    return s32Ret;
}

static void _MI_VIF_MODPARAM_GpioRequest(MI_VIF_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr, MI_U32 u32GroupId, MI_U32 u32Gpio)
{
    MI_U32 index = 0;

    for (index = 0; index < MI_VIF_GROUP_NUM_MAX; index++)
    {
        if (pstModuleCtlAttr->u8VifGpio[index] == u32Gpio)
        {
            return;
        }
    }
    if (camdriver_gpio_request(NULL, u32Gpio))
    {
        DBG_WRN(238, "group %d gpio %d request fail\n", u32GroupId, u32Gpio);
        return;
    }
    pstModuleCtlAttr->u8VifGpio[u32GroupId] = u32Gpio;
}

MI_S32 MI_VIF_MODPARAM_MulSnrRtCtlAttrInit(void)
{
    MI_S32                       s32Ret                                         = MI_SUCCESS;
    MI_U8                        u8MulSnrRtVifGroupCnt                          = 0;
    MI_U32                       u8MulSnrRtVifGroupPhyMapParamNum               = 0;
    MI_U8                        u8MulSnrRtVifGroupPhyMap[MI_VIF_GROUP_NUM_MAX];
    cJSON                       *u8MulSnrRtVifGroupPhyMapArrary                 = NULL;
    MI_VIF_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr                               = gp_stVifModRes->pstModuleCtlAttr;

    CamOsMemset(u8MulSnrRtVifGroupPhyMap, MI_VIF_PARAM_INVALID, sizeof(u8MulSnrRtVifGroupPhyMap));
    MI_COMMON_MODPARAM_GETVALUE(MI_VIF_PARAM_MOD, "u8MulSnrRtVifGroupCnt", E_MI_MODPARAMTYPE_MI_U8, &u8MulSnrRtVifGroupCnt);
    MI_COMMON_MODPARAM_GETARRAY(MI_VIF_PARAM_MOD, "u8MulSnrRtVifGroupPhyMap", E_MI_MODPARAMTYPE_MI_U8, MI_VIF_GROUP_NUM_MAX,
                                u8MulSnrRtVifGroupPhyMap, &u8MulSnrRtVifGroupPhyMapParamNum);
    u8MulSnrRtVifGroupPhyMapArrary = MI_COMMON_MODPARAM_GetCjsonObjectItem(MI_VIF_PARAM_MOD, "VifGroupSensorSelect");
    if (u8MulSnrRtVifGroupCnt && u8MulSnrRtVifGroupPhyMapArrary)
    {
        MI_U32 maxCount;
        MI_U32 index;
        cJSON *arrayItem;
        cJSON *gpioItem;
        cJSON *gpioArray;
        MI_U32 gpioNum;
        MI_U32 gpioValue;

        maxCount = u8MulSnrRtVifGroupCnt > u8MulSnrRtVifGroupPhyMapParamNum ? u8MulSnrRtVifGroupCnt : u8MulSnrRtVifGroupPhyMapParamNum;
        maxCount = maxCount > MI_VIF_GROUP_NUM_MAX ? MI_VIF_GROUP_NUM_MAX : maxCount;
        MI_VIF_ATTR_PRINT("VIF MulSnrRtVifGroupPhyMap:\n");
        for (index = 0; index < maxCount; index++)
        {
            if (u8MulSnrRtVifGroupPhyMap[index] == MI_VIF_PARAM_INVALID)
            {
                continue;
            }
            if (DRV_VIF_VirtAddInputMapItem(index, u8MulSnrRtVifGroupPhyMap[index])
                && u8MulSnrRtVifGroupPhyMap[index] < VIF_PHY_INPUT_MAX)
            {
                s32Ret = MI_ERR_VIF_NOMEM;
            }
            MI_VIF_ATTR_PRINT("VIF VirtGroup:%d mapping to Phy:%d \n", index, u8MulSnrRtVifGroupPhyMap[index]);

            arrayItem = MI_COMMON_CJSON_GetArrayItem(u8MulSnrRtVifGroupPhyMapArrary, index);
            if (arrayItem)
            {
                gpioArray = MI_COMMON_CJSON_GetObjectItem(arrayItem, "gpio");
                gpioNum   = MI_VIF_PARAM_INVALID;
                gpioValue = MI_VIF_PARAM_INVALID;
                if (gpioArray)
                {
                    gpioItem = MI_COMMON_CJSON_GetArrayItem(gpioArray, 0);
                    if (gpioItem && MI_COMMON_CJSON_GetObjectItem(gpioItem, "no") && MI_COMMON_CJSON_GetObjectItem(gpioItem, "pol"))
                    {
                        gpioNum   = MI_COMMON_CJSON_GetObjectItem(gpioItem, "no")->valueint;
                        gpioValue = MI_COMMON_CJSON_GetObjectItem(gpioItem, "pol")->valueint;
                    }
                }
                if (DRV_VIF_VirtAddGpioSwitchItem(DRV_VIF_INPUT_CHN(index), gpioNum, gpioValue))
                {
                    s32Ret = MI_ERR_VIF_NOMEM;
                }
                if (gpioNum == MI_VIF_PARAM_INVALID)
                {
                    continue;
                }
                _MI_VIF_MODPARAM_GpioRequest(pstModuleCtlAttr, index, gpioNum);
                camdriver_gpio_direction_output(NULL, gpioNum, gpioValue);
                MI_VIF_ATTR_PRINT("VIF VirtGroup:%d gpio:%d pol:%d\n", index, gpioNum, gpioValue);
            }
        }
        pstModuleCtlAttr->u32MulSnrRtValidCnt = u8MulSnrRtVifGroupCnt;
    }
    return s32Ret;
}

MI_S32 MI_VIF_MODPARAM_GroupCtlAttrInit(void)
{
    MI_S32                      s32Ret                                                    = MI_SUCCESS;
    MI_U32                      u32PatGen[MI_VIF_GROUP_NUM_MAX * MI_VIF_PATGEN_PARAM_NUM] = {0};
    MI_U8                       i                                                         = 0;
    MI_U8                       u8GroupNum                                                = 0;
    MI_U32                      u32ParamNum                                               = MI_VIF_GROUP_NUM_MAX;
    MI_VIF_IMPL_GroupCtlAttr_t *pstGroupCtlAttr                                           = NULL;
    MI_U32                      u32GroupId                                                = 0;

    for (u32GroupId = 0; u32GroupId < MI_VIF_GROUP_NUM_MAX; u32GroupId++)
    {
        pstGroupCtlAttr = &gp_stVifModRes->pstModuleCtlAttr->stGroupCtlAttr[u32GroupId];
        CamOsMemset(&pstGroupCtlAttr->stVifPatGen, 0, sizeof(VifPatGenCfg_t));
    }
    MI_COMMON_MODPARAM_GETARRAY(MI_VIF_PARAM_MOD, "u32PatGen", E_MI_MODPARAMTYPE_MI_U32, MI_VIF_GROUP_NUM_MAX * MI_VIF_PATGEN_PARAM_NUM, u32PatGen,
                                &u32ParamNum);
    u8GroupNum = u32ParamNum / MI_VIF_PATGEN_PARAM_NUM;
    for (i = 0; i < u8GroupNum; i++)
    {
        u32GroupId = u32PatGen[i * MI_VIF_PATGEN_PARAM_NUM];
        if (u32GroupId < MI_VIF_GROUP_NUM_MAX)
        {
            pstGroupCtlAttr                               = &gp_stVifModRes->pstModuleCtlAttr->stGroupCtlAttr[u32GroupId];
            pstGroupCtlAttr->stVifPatGen.nWidth           = u32PatGen[i * MI_VIF_PATGEN_PARAM_NUM + 1];
            pstGroupCtlAttr->stVifPatGen.nHeight          = u32PatGen[i * MI_VIF_PATGEN_PARAM_NUM + 2];
            pstGroupCtlAttr->stVifPatGen.nFps             = u32PatGen[i * MI_VIF_PATGEN_PARAM_NUM + 3];
            pstGroupCtlAttr->stVifPatGen.eInputFmt        = u32PatGen[i * MI_VIF_PATGEN_PARAM_NUM + 4];
            pstGroupCtlAttr->stVifPatGen.nChn             = u32PatGen[i * MI_VIF_PATGEN_PARAM_NUM + 5];
            pstGroupCtlAttr->stVifPatGen.nFieldModeEnable = u32PatGen[i * MI_VIF_PATGEN_PARAM_NUM + 6];
            pstGroupCtlAttr->stVifPatGen.nHdrMode         = u32PatGen[i * MI_VIF_PATGEN_PARAM_NUM + 7];
            pstGroupCtlAttr->stVifPatGen.nEnable          = u32PatGen[i * MI_VIF_PATGEN_PARAM_NUM + 8];
        }
        else
        {
            DBG_ERR(289, "Groupid %d overrange %d \n", u32GroupId, MI_VIF_GROUP_NUM_MAX);
            s32Ret = MI_ERR_VIF_NOT_SUPPORT;
            return s32Ret;
        }
    }
    return s32Ret;
}

MI_S32 MI_VIF_MODPARAM_ModuleCtlAttrInit(void)
{
    MI_S32                       s32Ret           = MI_SUCCESS;
    MI_VIF_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr = gp_stVifModRes->pstModuleCtlAttr;

    pstModuleCtlAttr->bSupportIrq           = TRUE;
    pstModuleCtlAttr->bUseReset             = TRUE;
    pstModuleCtlAttr->u32threadPriority     = MI_VIF_THREAD_PRIORITY;
    pstModuleCtlAttr->u32CpuMaskAffinity    = 0;
    pstModuleCtlAttr->bSensorMonitor        = FALSE;
    pstModuleCtlAttr->u32SensorMonitorTimer = MI_VIF_MONITOR_TIMER_MS;
    CamOsMemset(pstModuleCtlAttr->u8VifGpio, MI_VIF_PARAM_INVALID, sizeof(pstModuleCtlAttr->u8VifGpio));

    MI_COMMON_MODPARAM_GETVALUE(MI_VIF_PARAM_MOD, "bSupportIrq", E_MI_MODPARAMTYPE_MI_BOOL, &pstModuleCtlAttr->bSupportIrq);
    MI_COMMON_MODPARAM_GETVALUE(MI_VIF_PARAM_MOD, "bUseReset", E_MI_MODPARAMTYPE_MI_BOOL, &pstModuleCtlAttr->bUseReset);
    MI_COMMON_MODPARAM_GETVALUE(MI_VIF_PARAM_MOD, "bUseHWTimer", E_MI_MODPARAMTYPE_MI_BOOL, &pstModuleCtlAttr->bUseHWTimer);
    MI_COMMON_MODPARAM_GETVALUE(MI_VIF_PARAM_MOD, "u32threadPriority", E_MI_MODPARAMTYPE_MI_U32, &pstModuleCtlAttr->u32threadPriority);
    MI_COMMON_MODPARAM_GETVALUE(MI_VIF_PARAM_MOD, "bUseFixedOutput", E_MI_MODPARAMTYPE_MI_BOOL, &pstModuleCtlAttr->bUseFixedOutput);
    MI_COMMON_MODPARAM_GETVALUE(MI_VIF_PARAM_MOD, "vif_clk", E_MI_MODPARAMTYPE_MI_U32, &pstModuleCtlAttr->u32VifClkRate);
    MI_COMMON_MODPARAM_GETVALUE(MI_VIF_PARAM_MOD, "bSensorMonitor", E_MI_MODPARAMTYPE_MI_BOOL, &pstModuleCtlAttr->bSensorMonitor);
    MI_COMMON_MODPARAM_GETVALUE(MI_VIF_PARAM_MOD, "u32CpuMaskAffinity", E_MI_MODPARAMTYPE_MI_U32, &pstModuleCtlAttr->u32CpuMaskAffinity);

    MI_VIF_MODPARAM_GroupCtlAttrInit();
    MI_VIF_MODPARAM_DevCtlAttrInit();
    MI_VIF_MODPARAM_PortCtlAttrInit();
    s32Ret = MI_VIF_MODPARAM_MulSnrRtCtlAttrInit();
    return s32Ret;
}

MI_S32 MI_VIF_MODPARAM_ModuleCtlInit(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    gp_stVifModRes->pstModuleCtlAttr = CamOsMemAlloc(sizeof(MI_VIF_IMPL_ModuleCtlAttr_t));
    if (gp_stVifModRes->pstModuleCtlAttr == NULL)
    {
        DBG_ERR(355, "VIF alloc Module Control Attr fail \n");
        s32Ret = MI_ERR_VIF_NOMEM;
        return s32Ret;
    }
    s32Ret = MI_VIF_MODPARAM_ModuleCtlAttrInit();
    MI_VIF_MODPARAM_ModuleCtlAttrPrint();
    return s32Ret;
}

MI_S32 MI_VIF_MODPARAM_ModuleCtlDeInit(void)
{
    MI_S32 s32Ret = MI_SUCCESS;
    u8     index;

    for (index = 0; gp_stVifModRes->pstModuleCtlAttr && index < MI_VIF_GROUP_NUM_MAX; index++)
    {
        u8 gpioNum = gp_stVifModRes->pstModuleCtlAttr->u8VifGpio[index];

        if (gpioNum != MI_VIF_PARAM_INVALID)
        {
            camdriver_gpio_free(NULL, gpioNum);
        }
    }
    if (gp_stVifModRes->pstModuleCtlAttr)
    {
        CamOsMemRelease(gp_stVifModRes->pstModuleCtlAttr);
        gp_stVifModRes->pstModuleCtlAttr = NULL;
    }
    return s32Ret;
}

MI_S32 MI_VIF_MODPARAM_InitExtraCtlParam(void)
{
    MI_S32 s32Ret = MI_SUCCESS;

    CamOsSprintf(g_pVifExternalConfig, "/config/sensor_v3.json");
    MI_COMMON_MODPARAM_GETSTRING(MI_VIF_PARAM_MOD, "VifExternalConfig", MI_VIF_EXTERNAL_CONFIG_LEN, g_pVifExternalConfig);
    MI_SYS_PROC_Print(1, 0, "\001" "7", "\x1b[0;37m", "g_pVifExternalConfig: %s \n", IS_PRINT_MATCH_vif, "", "", "", g_pVifExternalConfig);
    return s32Ret;
}
