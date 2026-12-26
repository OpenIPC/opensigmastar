#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"
#include "mi_vif_datatype.h"
#include "../../../interface/include/common/cjson.h"
#include "../../../interface/include/common/mi_common_cjson.h"
#include "../../../interface/include/common/mi_common_modparam.h"
#include "../../../interface/include/internal/kernel/mi_common_internal.h"
#include "../../../interface/include/internal/kernel/mi_print.h"
#include "../../../interface/include/sys/mi_sys_internal.h"
#include "../drv/inc/drv_vif_virtual.h"
#include "mi_vif_impl.h"
#include "mi_vif_impl_datatype.h"
#include "mi_vif_local.h"

#define MI_VIF_PATGEN_PARAM_NUM   8
#define MI_VIF_PATGEN_GROUP_NUM   3
#define MI_VIF_THREAD_PRIORITY    98
#define MI_VIF_GPIO_INVALID       0xff

#define MI_VIF_GROUP_OF(dev) ((dev) / MI_VIF_DEV_NUM_PER_GROUP)
#define MI_VIF_DEV_OF(dev)   ((dev) % MI_VIF_DEV_NUM_PER_GROUP)

#define MI_VIF_ATTR_PRINT(fmt, args...) \
    MI_SYS_Proc_Print(4, 0, "\001" "c" "\001" "7", "\x1b[1;37m", fmt, IS_PRINT_MATCH_vif, "", "", "", ##args)

char g_pVifExternalConfig[MI_VIF_EXTERNAL_CONFIG_LEN];

void MI_VIF_MODPARAM_ModuleCtlAttrPrint(void)
{
    MI_VIF_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr = gp_stVifModRes->pstModuleCtlAttr;
    MI_VIF_IMPL_GroupCtlAttr_t *pstGroupCtlAttr;
    MI_VIF_IMPL_DevCtlAttr_t *pstDevCtlAttr;
    MI_VIF_IMPL_PortCtlAttr_t *pstPortCtlAttr;
    MI_VIF_GROUP GroupId;
    MI_VIF_DEV DevId;
    MI_VIF_PORT PortId = 0;

    MI_VIF_ATTR_PRINT("\n\r--------------------- start dump vif Module Control Attr -----------------------\n");
    MI_VIF_ATTR_PRINT("\n\r%10s%13s%11s%19s%20s\n", "ModuleId", "bSupportIrq", "bUseReset", "u32threadPriority", "u32CpuMaskAffinity");
    MI_VIF_ATTR_PRINT("\r");
    MI_VIF_ATTR_PRINT("%10d", E_MI_MODULE_ID_VIF);
    MI_VIF_ATTR_PRINT("%13d", pstModuleCtlAttr->bSupportIrq);
    MI_VIF_ATTR_PRINT("%11d", pstModuleCtlAttr->bUseReset);
    MI_VIF_ATTR_PRINT("%19d", pstModuleCtlAttr->u32threadPriority);
    MI_VIF_ATTR_PRINT("%20d", pstModuleCtlAttr->u32CpuMaskAffinity);
    MI_VIF_ATTR_PRINT("\n");

    MI_VIF_ATTR_PRINT("\n\r%9s%22s\n", "GroupId", "patgen(w,h,fps,fieldEn,chn,En,fmt)");
    for (GroupId = 0; GroupId < MI_VIF_GROUP_NUM_MAX; GroupId++)
    {
        pstGroupCtlAttr = &gp_stVifModRes->pstModuleCtlAttr->stGroupCtlAttr[GroupId];
        MI_VIF_ATTR_PRINT("\r");
        MI_VIF_ATTR_PRINT("%7d", GroupId);
        MI_VIF_ATTR_PRINT("%5d%5d%3d%2d%2d%2d%3d", pstGroupCtlAttr->stOrigVifPatGen.nWidth, pstGroupCtlAttr->stOrigVifPatGen.nHeight,
                          pstGroupCtlAttr->stOrigVifPatGen.nFps, pstGroupCtlAttr->stOrigVifPatGen.nFieldModeEnable, pstGroupCtlAttr->stOrigVifPatGen.nChn,
                          pstGroupCtlAttr->stOrigVifPatGen.nEnable, pstGroupCtlAttr->stOrigVifPatGen.eInputFmt);
        MI_VIF_ATTR_PRINT("\n");
    }

    MI_VIF_ATTR_PRINT("\n\r%7s%15s%18s\n", "DevId", "DevDebugLevel", "ChnNeedUseOutputId");
    for (DevId = 0; DevId < MI_VIF_DEV_NUM_MAX; DevId++)
    {
        pstDevCtlAttr = &gp_stVifModRes->pstModuleCtlAttr->stGroupCtlAttr[MI_VIF_GROUP_OF(DevId)].stDevCtlAttr[MI_VIF_DEV_OF(DevId)];
        MI_VIF_ATTR_PRINT("\r");
        MI_VIF_ATTR_PRINT("%7d", DevId);
        MI_VIF_ATTR_PRINT("%15d", pstDevCtlAttr->u32DevDebugLevel);
        MI_VIF_ATTR_PRINT("%18d", pstModuleCtlAttr->stDrvChnCtlAttr[DevId].u32ChnNeedUseOutputId);
        MI_VIF_ATTR_PRINT("\n");
    }

    MI_VIF_ATTR_PRINT("\n\r%7s%8s%11s%14s%15s\n", "DevId", "PortId", "CrcEnable", "CompressMode", "ChangeBufMode");
    for (DevId = 0; DevId < MI_VIF_DEV_NUM_MAX; DevId++)
    {
        pstPortCtlAttr = &gp_stVifModRes->pstModuleCtlAttr->stGroupCtlAttr[MI_VIF_GROUP_OF(DevId)].stDevCtlAttr[MI_VIF_DEV_OF(DevId)].stPortCtlAttr[PortId];
        MI_VIF_ATTR_PRINT("\r");
        MI_VIF_ATTR_PRINT("%7d", DevId);
        MI_VIF_ATTR_PRINT("%8d", PortId);
        MI_VIF_ATTR_PRINT("%11d", pstPortCtlAttr->bCrcEnable);
        MI_VIF_ATTR_PRINT("%14d", pstPortCtlAttr->u8CompressMode);
        MI_VIF_ATTR_PRINT("%15d", pstPortCtlAttr->u8ChangeBufMode);
        MI_VIF_ATTR_PRINT("\n");
    }
    MI_VIF_ATTR_PRINT("\n\r--------------------- End dump vif Module Control Attr -----------------------\n");
}

MI_S32 MI_VIF_MODPARAM_PortCtlAttrInit(void)
{
    MI_U32 u32RealSize = MI_VIF_DEV_NUM_MAX;
    MI_U8 au8CompressMode[MI_VIF_DEV_NUM_MAX] = {0xff};
    MI_BOOL abCrcEnable[MI_VIF_DEV_NUM_MAX] = {0};
    MI_U8 au8ChangeBufMode[MI_VIF_DEV_NUM_MAX] = {0};
    MI_VIF_IMPL_PortCtlAttr_t *pstPortCtlAttr;
    MI_U32 i;

    for (i = 0; i < MI_VIF_DEV_NUM_MAX; i++)
    {
        au8CompressMode[i] = 0xff;
    }

    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_VIF", "bCrcEnable", E_MI_MODPARAMTYPE_MI_BOOL, MI_VIF_DEV_NUM_MAX, abCrcEnable, &u32RealSize);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_VIF", "u8CompressMode", E_MI_MODPARAMTYPE_MI_U8, MI_VIF_DEV_NUM_MAX, au8CompressMode, &u32RealSize);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_VIF", "u8ChangeBufMode", E_MI_MODPARAMTYPE_MI_U8, MI_VIF_DEV_NUM_MAX, au8ChangeBufMode, &u32RealSize);

    for (i = 0; i < MI_VIF_DEV_NUM_MAX; i++)
    {
        pstPortCtlAttr = &gp_stVifModRes->pstModuleCtlAttr->stGroupCtlAttr[MI_VIF_GROUP_OF(i)].stDevCtlAttr[MI_VIF_DEV_OF(i)].stPortCtlAttr[0];
        pstPortCtlAttr->u8CompressMode = au8CompressMode[i];
        pstPortCtlAttr->bCrcEnable = abCrcEnable[i];
        pstPortCtlAttr->u8ChangeBufMode = au8ChangeBufMode[i];
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_MODPARAM_DevCtlAttrInit(void)
{
    MI_U32 u32DebugSize = MI_VIF_DEV_NUM_MAX;
    MI_U32 u32OutputSize = MI_VIF_DEV_NUM_MAX;
    MI_U32 au32DevDebugLevel[MI_VIF_DEV_NUM_MAX] = {0};
    MI_U8 au8ChnNeedUseOutputId[MI_VIF_DEV_NUM_MAX] = {0xff};
    MI_U32 i;

    CamOsMemset(au8ChnNeedUseOutputId, 0xff, sizeof(au8ChnNeedUseOutputId));
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_VIF", "u32DevDebugLevel", E_MI_MODPARAMTYPE_MI_U32, MI_VIF_DEV_NUM_MAX, au32DevDebugLevel, &u32DebugSize);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_VIF", "u32ChnNeedUseOutputId", E_MI_MODPARAMTYPE_MI_U8, MI_VIF_DEV_NUM_MAX, au8ChnNeedUseOutputId,
                                &u32OutputSize);

    for (i = 0; i < MI_VIF_DEV_NUM_MAX; i++)
    {
        gp_stVifModRes->pstModuleCtlAttr->stGroupCtlAttr[MI_VIF_GROUP_OF(i)].stDevCtlAttr[MI_VIF_DEV_OF(i)].u32DevDebugLevel = au32DevDebugLevel[i];
    }
    for (i = 0; i < MI_VIF_DEV_NUM_MAX; i++)
    {
        gp_stVifModRes->pstModuleCtlAttr->stDrvChnCtlAttr[i].u32ChnNeedUseOutputId = au8ChnNeedUseOutputId[i];
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_MODPARAM_MulSnrRtCtlAttrInit(void)
{
    MI_U8 u8GroupCnt = 0;
    MI_U8 au8GroupPhyMap[MI_VIF_GROUP_NUM_MAX] = {0};
    MI_U32 u32RealSize = 0;
    MI_U32 u32Num;
    cJSON *pstArray;
    cJSON *pstItem;
    cJSON *pstGpio;
    MI_U32 u32Gpio;
    MI_U32 u32Pol;
    MI_U32 i;

    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VIF", "u8MulSnrRtVifGroupCnt", E_MI_MODPARAMTYPE_MI_U8, &u8GroupCnt);
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_VIF", "u8MulSnrRtVifGroupPhyMap", E_MI_MODPARAMTYPE_MI_U8, MI_VIF_GROUP_NUM_MAX, au8GroupPhyMap,
                                &u32RealSize);
    pstArray = mi_common_ModParamGetCjsonObjectItem("E_MI_MODULE_ID_VIF", "VifGroupSensorSelect");
    if (!u8GroupCnt || !pstArray)
    {
        return MI_SUCCESS;
    }

    u32Num = u8GroupCnt < u32RealSize ? u8GroupCnt : u32RealSize;
    CamOsPrintf("VIF MulSnrRtVifGroupPhyMap:\n");
    for (i = 0; i < u32Num; i++)
    {
        DRV_VIF_VirtAddInputMapItem(i, au8GroupPhyMap[i]);
        CamOsPrintf("VIF VirtGroup:%d mapping to Phy:%d \n", i, au8GroupPhyMap[i]);
        pstItem = mi_common_CjsonGetArrayItem(pstArray, i);
        if (pstItem)
        {
            u32Gpio = MI_VIF_GPIO_INVALID;
            u32Pol = MI_VIF_GPIO_INVALID;
            pstGpio = mi_common_CjsonGetObjectItem(pstItem, "gpio");
            if (pstGpio)
            {
                pstGpio = mi_common_CjsonGetArrayItem(pstGpio, 0);
                if (pstGpio && mi_common_CjsonGetObjectItem(pstGpio, "no") && mi_common_CjsonGetObjectItem(pstGpio, "pol"))
                {
                    u32Gpio = mi_common_CjsonGetObjectItem(pstGpio, "no")->valueint;
                    u32Pol = mi_common_CjsonGetObjectItem(pstGpio, "pol")->valueint;
                }
            }
            DRV_VIF_VirtAddGpioSwitchItem(i * MI_VIF_DEV_NUM_PER_GROUP, u32Gpio, u32Pol);
            CamOsPrintf("VIF VirtGroup:%d gpio:%d pol:%d\n", i, u32Gpio, u32Pol);
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_MODPARAM_GroupCtlAttrInit(void)
{
    MI_U32 u32RealSize = 0;
    MI_U32 au32PatGen[MI_VIF_PATGEN_GROUP_NUM][MI_VIF_PATGEN_PARAM_NUM] = {{0}};
    DRV_VIF_PatGenCfg_t *pstPatGen;
    MI_U32 u32GroupId;
    MI_U8 u8Num;
    MI_U8 i;

    for (u32GroupId = 0; u32GroupId < MI_VIF_GROUP_NUM_MAX; u32GroupId++)
    {
        CamOsMemset(&gp_stVifModRes->pstModuleCtlAttr->stGroupCtlAttr[u32GroupId].stOrigVifPatGen, 0, sizeof(DRV_VIF_PatGenCfg_t));
    }
    MI_COMMON_MODPARAM_GETARRAY("E_MI_MODULE_ID_VIF", "u32PatGen", E_MI_MODPARAMTYPE_MI_U32, MI_VIF_PATGEN_GROUP_NUM * MI_VIF_PATGEN_PARAM_NUM, au32PatGen, &u32RealSize);

    u8Num = u32RealSize / MI_VIF_PATGEN_PARAM_NUM;
    for (i = 0; i < u8Num; i++)
    {
        u32GroupId = au32PatGen[i][0];
        if (u32GroupId < MI_VIF_GROUP_NUM_MAX)
        {
            pstPatGen = &gp_stVifModRes->pstModuleCtlAttr->stGroupCtlAttr[u32GroupId].stOrigVifPatGen;
            pstPatGen->nWidth = au32PatGen[i][1];
            pstPatGen->nHeight = au32PatGen[i][2];
            pstPatGen->nFps = au32PatGen[i][3];
            pstPatGen->eInputFmt = au32PatGen[i][4];
            pstPatGen->nChn = au32PatGen[i][5];
            pstPatGen->nFieldModeEnable = au32PatGen[i][6];
            pstPatGen->nEnable = au32PatGen[i][7];
        }
        else
        {
            DBG_ERR(253, "Groupid %d overrange %d \n", u32GroupId, MI_VIF_GROUP_NUM_MAX);
            return MI_ERR_VIF_NOT_SUPPORT;
        }
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_MODPARAM_ModuleCtlAttrInit(void)
{
    MI_VIF_IMPL_ModuleCtlAttr_t *pstModuleCtlAttr = gp_stVifModRes->pstModuleCtlAttr;

    pstModuleCtlAttr->bSupportIrq = TRUE;
    pstModuleCtlAttr->bUseReset = TRUE;
    pstModuleCtlAttr->u32threadPriority = MI_VIF_THREAD_PRIORITY;
    pstModuleCtlAttr->u32CpuMaskAffinity = 0;
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VIF", "bSupportIrq", E_MI_MODPARAMTYPE_MI_BOOL, &pstModuleCtlAttr->bSupportIrq);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VIF", "bUseReset", E_MI_MODPARAMTYPE_MI_BOOL, &pstModuleCtlAttr->bUseReset);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VIF", "u32threadPriority", E_MI_MODPARAMTYPE_MI_U32, &pstModuleCtlAttr->u32threadPriority);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VIF", "bUseFixedOutput", E_MI_MODPARAMTYPE_MI_BOOL, &pstModuleCtlAttr->bUseFixedOutput);
    MI_COMMON_MODPARAM_GETVALUE("E_MI_MODULE_ID_VIF", "u32CpuMaskAffinity", E_MI_MODPARAMTYPE_MI_U32, &pstModuleCtlAttr->u32CpuMaskAffinity);
    MI_VIF_MODPARAM_GroupCtlAttrInit();
    MI_VIF_MODPARAM_DevCtlAttrInit();
    MI_VIF_MODPARAM_PortCtlAttrInit();
    MI_VIF_MODPARAM_MulSnrRtCtlAttrInit();

    return MI_SUCCESS;
}

MI_S32 MI_VIF_MODPARAM_ModuleCtlInit(void)
{
    gp_stVifModRes->pstModuleCtlAttr = CamOsMemAlloc(sizeof(MI_VIF_IMPL_ModuleCtlAttr_t));
    if (!gp_stVifModRes->pstModuleCtlAttr)
    {
        DBG_ERR(310, "VIF alloc Module Control Attr fail \n");
        return MI_ERR_VIF_NOMEM;
    }
    MI_VIF_MODPARAM_ModuleCtlAttrInit();
    MI_VIF_MODPARAM_ModuleCtlAttrPrint();

    return MI_SUCCESS;
}

MI_S32 MI_VIF_MODPARAM_ModuleCtlDeInit(void)
{
    if (gp_stVifModRes->pstModuleCtlAttr)
    {
        CamOsMemRelease(gp_stVifModRes->pstModuleCtlAttr);
        gp_stVifModRes->pstModuleCtlAttr = NULL;
    }

    return MI_SUCCESS;
}

MI_S32 MI_VIF_MODPARAM_InitExtraCtlParam(void)
{
    CamOsSnprintf(g_pVifExternalConfig, sizeof(g_pVifExternalConfig), "/config/sensor_v3.json");
    MI_COMMON_MODPARAM_GETSTRING("E_MI_MODULE_ID_VIF", "VifExternalConfig", MI_VIF_EXTERNAL_CONFIG_LEN, g_pVifExternalConfig);
    MI_SYS_Proc_Print(1, 0, "\001" "7", "\x1b[0;37m", "g_pVifExternalConfig: %s \n", IS_PRINT_MATCH_vif, "", "", "", g_pVifExternalConfig);

    return MI_SUCCESS;
}
