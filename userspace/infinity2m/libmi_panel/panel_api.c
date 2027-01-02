#define MI_MODULE_NAME "panel"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "mi_common_datatype.h"
#include "mi_disp.h"
#include "mi_panel_datatype.h"
#include "iniparser.h"
#include "mi_panel.h"
#include "mi_syscall.h"
#include "panel_ioctl.h"

#define ASCIILINESZ 3096
#define YUYV_BLACK 0x00800080

MI_MODULE_DEFINE()

#define PANEL_MSG(line, fmt, ...)                                            \
    do                                                                       \
    {                                                                        \
        printf("\033[32m");                                                  \
        printf("[%s][%d]" fmt, __FUNCTION__, line, ##__VA_ARGS__);           \
        printf("\033[0m");                                                   \
    } while (0)

static const char **ParserStringToArray(const char *inputStr, int *count)
{
    const char **strArray = NULL;
    int leftIndex = -1;
    int rightIndex = -2;
    int i;
    int len;
    const char *digit;

    for (i = 0; i < (int)strlen(inputStr); i++)
    {
        if (inputStr[i] == '{')
        {
            leftIndex = i + 1;
            break;
        }
    }
    for (i = strlen(inputStr) - 1; i >= 0; i--)
    {
        if (inputStr[i] == '}')
        {
            rightIndex = i - 1;
            break;
        }
    }
    if (leftIndex < 0 || leftIndex > rightIndex)
    {
        return NULL;
    }
    len = rightIndex - leftIndex + 1;
    *count = 0;
    digit = "0123456789xabcdefABCDEF";
    /* every value needs at least one character and a separator */
    strArray = calloc(1, (len / 2 + 2) * sizeof(char *) + len + 1);
    if (strArray != NULL)
    {
        char *str = (char *)(strArray + len / 2 + 2);

        memcpy(str, inputStr + leftIndex, len);
        str[len] = 0;

        char *pch = strtok(str, " ,\t");

        while (pch != NULL)
        {
            if (pch[strcspn(pch, digit)] != 0)
            {
                strArray[(*count)++] = pch;
            }
            pch = strtok(NULL, " ,\t");
        }
    }
    return strArray;
}

static MI_BOOL _MI_PANEL_ParseIniFile(char *PnlIniPath)
{
    dictionary *pdicPnlParamIni = NULL;
    MI_DISP_PubAttr_t stDispPubAttr;
    MI_PANEL_ParamConfig_t stParamCfg;
    MI_PANEL_MipiDsiConfig_t stMipiDsiCfg;

    pdicPnlParamIni = iniparser_load(PnlIniPath);
    if (pdicPnlParamIni != NULL)
    {
        char *CmdBuffStr = NULL;

        memset(&stParamCfg, 0, sizeof(MI_PANEL_ParamConfig_t));
        memset(&stMipiDsiCfg, 0, sizeof(MI_PANEL_MipiDsiConfig_t));
        memset(&stDispPubAttr, 0, sizeof(MI_DISP_PubAttr_t));

        snprintf((char *)stParamCfg.pPanelName, sizeof(stParamCfg.pPanelName), "%s",
                 iniparser_getstring(pdicPnlParamIni, "LCD:m_pPanelName", ""));
        stParamCfg.u8Dither = iniparser_getint(pdicPnlParamIni, "LCD:m_bPanelDither", 0);
        stParamCfg.eLinkType = iniparser_getint(pdicPnlParamIni, "LCD:m_ePanelLinkType", 0);
        stParamCfg.u8InvDCLK = iniparser_getint(pdicPnlParamIni, "LCD:m_bPanelInvDCLK", 0);
        stParamCfg.u8InvDE = iniparser_getint(pdicPnlParamIni, "LCD:m_bPanelInvDE", 0);
        stParamCfg.u8InvHSync = iniparser_getint(pdicPnlParamIni, "LCD:m_bPanelInvHSync", 0);
        stParamCfg.u8InvVSync = iniparser_getint(pdicPnlParamIni, "LCD:m_bPanelInvVSync", 0);
        stParamCfg.u16HSyncWidth = iniparser_getint(pdicPnlParamIni, "LCD:m_wPanelHSyncWidth", 0);
        stParamCfg.u16HSyncBackPorch = iniparser_getint(pdicPnlParamIni, "LCD:m_wPanelHSyncBackPorch", 0);
        stParamCfg.u16VSyncWidth = iniparser_getint(pdicPnlParamIni, "LCD:m_wPanelVSyncWidth", 0);
        stParamCfg.u16VSyncBackPorch = iniparser_getint(pdicPnlParamIni, "LCD:m_wPanelVBackPorch", 0);
        stParamCfg.u16HStart = iniparser_getint(pdicPnlParamIni, "LCD:m_wPanelHStart", 0);
        stParamCfg.u16VStart = iniparser_getint(pdicPnlParamIni, "LCD:m_wPanelVStart", 0);
        stParamCfg.u16Width = iniparser_getint(pdicPnlParamIni, "LCD:m_wPanelWidth", 0);
        stParamCfg.u16Height = iniparser_getint(pdicPnlParamIni, "LCD:m_wPanelHeight", 0);
        stParamCfg.u16MaxHTotal = iniparser_getint(pdicPnlParamIni, "LCD:m_wPanelMaxHTotal", 0);
        stParamCfg.u16HTotal = iniparser_getint(pdicPnlParamIni, "LCD:m_wPanelHTotal", 0);
        stParamCfg.u16MinHTotal = iniparser_getint(pdicPnlParamIni, "LCD:m_wPanelMinHTotal", 0);
        stParamCfg.u16MaxVTotal = iniparser_getint(pdicPnlParamIni, "LCD:m_wPanelMaxVTotal", 0);
        stParamCfg.u16VTotal = iniparser_getint(pdicPnlParamIni, "LCD:m_wPanelVTotal", 0);
        if (stParamCfg.u16HTotal == 0 || stParamCfg.u16VTotal == 0)
        {
            PANEL_MSG(158, "no m_wPanelHTotal or m_wPanelVTotal in %s\n", PnlIniPath);
            iniparser_freedict(pdicPnlParamIni);
            return FALSE;
        }
        stParamCfg.u16MinVTotal = iniparser_getint(pdicPnlParamIni, "LCD:m_wPanelMinVTotal", 0);
        stParamCfg.u16MaxDCLK = iniparser_getint(pdicPnlParamIni, "LCD:m_wPanelMaxDCLK", 0);
        stParamCfg.u16DCLK = iniparser_getint(pdicPnlParamIni, "LCD:m_wPanelDCLK", 0);
        stParamCfg.u16MinDCLK = iniparser_getint(pdicPnlParamIni, "LCD:m_wPanelMinDCLK", 0);
        stParamCfg.u16SpreadSpectrumStep = iniparser_getint(pdicPnlParamIni, "LCD:m_wSpreadSpectrumStep", 0);
        stParamCfg.u16SpreadSpectrumSpan = iniparser_getint(pdicPnlParamIni, "LCD:m_wSpreadSpectrumSpan", 0);
        stParamCfg.eOutputFormatBitMode = iniparser_getint(pdicPnlParamIni, "LCD:m_eOutputFormatBitMode", 0);
        stParamCfg.u8SwapOdd_RG = iniparser_getint(pdicPnlParamIni, "LCD:m_ucPanelSwapChnR", 0);
        stParamCfg.u8SwapEven_RG = iniparser_getint(pdicPnlParamIni, "LCD:m_ucPanelSwapChnG", 0);
        stParamCfg.u8SwapOdd_GB = iniparser_getint(pdicPnlParamIni, "LCD:m_ucPanelSwapChnB", 0);
        stParamCfg.u8SwapEven_GB = iniparser_getint(pdicPnlParamIni, "LCD:m_ucPanelSwapRgbML", 0);
        stParamCfg.eCh0 = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_eCh0", 2);
        stParamCfg.eCh1 = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_eCh1", 4);
        stParamCfg.eCh2 = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_eCh2", 3);
        stParamCfg.eCh3 = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_eCh3", 1);
        stParamCfg.eCh4 = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_eCh4", 0);
        if (stParamCfg.eLinkType == E_MI_PNL_LINK_MIPI_DSI)
        {
            stMipiDsiCfg.u8HsTrail = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_ucHsTrail", 0);
            stMipiDsiCfg.u8HsPrpr = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_ucHsPrpr", 0);
            stMipiDsiCfg.u8HsZero = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_ucHsZero", 0);
            stMipiDsiCfg.u8ClkHsPrpr = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_ucClkHsPrpr", 0);
            stMipiDsiCfg.u8ClkHsExit = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_ucClkHsExit", 0);
            stMipiDsiCfg.u8ClkTrail = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_ucClkTrail", 0);
            stMipiDsiCfg.u8ClkZero = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_ucClkZero", 0);
            stMipiDsiCfg.u8ClkHsPost = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_ucClkHsPost", 0);
            stMipiDsiCfg.u8DaHsExit = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_ucDaHsExit", 0);
            stMipiDsiCfg.u8ContDet = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_ucContDet", 0);
            stMipiDsiCfg.u8Lpx = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_ucLpx", 0);
            stMipiDsiCfg.u8TaGet = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_ucTaGet", 0);
            stMipiDsiCfg.u8TaSure = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_ucTaSure", 0);
            stMipiDsiCfg.u8TaGo = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_ucTaGo", 0);
            stMipiDsiCfg.u16Hactive = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_wHactive", 0);
            stMipiDsiCfg.u16Hpw = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_wHpw", 0);
            stMipiDsiCfg.u16Hbp = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_wHbp", 0);
            stMipiDsiCfg.u16Hfp = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_wHfp", 0);
            stMipiDsiCfg.u16Vactive = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_wVactive", 0);
            stMipiDsiCfg.u16Vpw = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_wVpw", 0);
            stMipiDsiCfg.u16Vbp = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_wVbp", 0);
            stMipiDsiCfg.u16Vfp = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_wVfp", 0);
            stMipiDsiCfg.u16Bllp = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_wBllp", 0);
            stMipiDsiCfg.u16Fps = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_wFps", 0);
            stMipiDsiCfg.enLaneNum = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_eLaneNum", 0);
            stMipiDsiCfg.enformat = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_eformat", 0);
            stMipiDsiCfg.enCtrl = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_eCtrl", 0);
            stMipiDsiCfg.u8SyncCalibrate = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_ucSyncCalibrate", 0);
            stMipiDsiCfg.u16VirHsyncSt = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_wVirHsyncSt", 0);
            stMipiDsiCfg.u16VirHsyncEnd = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_wVirHsyncEnd", 0);
            stMipiDsiCfg.u16VsyncRef = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_wVsyncRef", 0);
            stMipiDsiCfg.u16DataClkSkew = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_wDataClkSkew", 7);
            stMipiDsiCfg.u8PolCh0 = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_ucPolCh0", 0);
            stMipiDsiCfg.u8PolCh1 = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_ucPolCh1", 0);
            stMipiDsiCfg.u8PolCh2 = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_ucPolCh2", 0);
            stMipiDsiCfg.u8PolCh3 = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_ucPolCh3", 0);
            stMipiDsiCfg.u8PolCh4 = iniparser_getint(pdicPnlParamIni, "MIPI_DSI:m_ucPolCh4", 0);

            CmdBuffStr = iniparser_getstring(pdicPnlParamIni, "MIPI_DSI:m_pCmdBuff", NULL);
            if (CmdBuffStr != NULL)
            {
                MI_U8 *cmdbuff = NULL;
                const char **strArray = NULL;
                int len = 0;

                strArray = ParserStringToArray(CmdBuffStr, &len);
                if (strArray != NULL && len > 0)
                {
                    int i;

                    cmdbuff = calloc(1, len);
                    for (i = 0; i < len; i++)
                    {
                        int TmpVal = 0;

                        sscanf(strArray[i], "%x", &TmpVal);
                        cmdbuff[i] = TmpVal;
                    }
                }
                free(strArray);
                if (cmdbuff != NULL)
                {
                    stMipiDsiCfg.pu8CmdBuf = cmdbuff;
                    stMipiDsiCfg.u32CmdBufSize = len;
                }
                PANEL_MSG(235, "[cmdbuff:%p][len:%d]\n", cmdbuff, len);
            }
        }
        stDispPubAttr.stSyncInfo.u16Vact = stParamCfg.u16Height;
        stDispPubAttr.stSyncInfo.u16Vbb = stParamCfg.u16VSyncBackPorch;
        stDispPubAttr.stSyncInfo.u16Vfb = stParamCfg.u16VTotal -
            (stParamCfg.u16VSyncWidth + stParamCfg.u16Height + stParamCfg.u16VSyncBackPorch);
        stDispPubAttr.stSyncInfo.u16Hact = stParamCfg.u16Width;
        stDispPubAttr.stSyncInfo.u16Hbb = stParamCfg.u16HSyncBackPorch;
        stDispPubAttr.stSyncInfo.u16Hfb = stParamCfg.u16HTotal -
            (stParamCfg.u16HSyncWidth + stParamCfg.u16Width + stParamCfg.u16HSyncBackPorch);
        stDispPubAttr.stSyncInfo.u16Bvact = 0;
        stDispPubAttr.stSyncInfo.u16Bvbb = 0;
        stDispPubAttr.stSyncInfo.u16Bvfb = 0;
        stDispPubAttr.stSyncInfo.u16Hpw = stParamCfg.u16HSyncWidth;
        stDispPubAttr.stSyncInfo.u16Vpw = stParamCfg.u16VSyncWidth;
        stDispPubAttr.stSyncInfo.u32FrameRate = stParamCfg.u16DCLK * 1000000 /
            (stParamCfg.u16HTotal * stParamCfg.u16VTotal);
        stDispPubAttr.u32BgColor = YUYV_BLACK;
        stDispPubAttr.eIntfSync = E_MI_DISP_OUTPUT_USER;
        stDispPubAttr.eIntfType = E_MI_DISP_INTF_LCD;
        MI_DISP_SetPubAttr(0, &stDispPubAttr);
        MI_PANEL_SetPanelParam(&stParamCfg);
        if (stParamCfg.eLinkType == E_MI_PNL_LINK_MIPI_DSI)
        {
            MI_PANEL_SetMipiDsiConfig(&stMipiDsiCfg);
            if (stMipiDsiCfg.pu8CmdBuf != NULL)
            {
                free(stMipiDsiCfg.pu8CmdBuf);
                stMipiDsiCfg.pu8CmdBuf = NULL;
            }
        }
    }
    else
    {
        iniparser_freedict(pdicPnlParamIni);
        PANEL_MSG(271, "parse panel ini file:%s failed\n", PnlIniPath);
        return FALSE;
    }
    iniparser_freedict(pdicPnlParamIni);
    return TRUE;
}

static MI_BOOL _MI_PANEL_LoadLcmConfig(char *PnlName)
{
    dictionary *pdicLcmIni = NULL;

    pdicLcmIni = iniparser_load("/appconfigs/LCM.ini");
    if (pdicLcmIni != NULL)
    {
        char key[ASCIILINESZ + 1];
        char *val = NULL;
        snprintf(key, ASCIILINESZ + 1, "%s:%s", "LCM", PnlName);
        val = iniparser_getstring(pdicLcmIni, key, NULL);
        if (val != NULL)
        {
            _MI_PANEL_ParseIniFile(val);
        }
        else
        {
            PANEL_MSG(295, "not found panel:%s ini file\n", PnlName);
        }
    }
    else
    {
        PANEL_MSG(300, "parse lcm ini file:%s failed\n", "/appconfigs/LCM.ini");
    }
    iniparser_freedict(pdicLcmIni);
    return 1;
}

MI_S32 MI_PANEL_Init(MI_PANEL_LinkType_e eLinkType)
{
    MI_S32 s32Ret = 31;
    char *PnlName = NULL;

    s32Ret = MI_SYSCALL(MI_PANEL_INIT, &eLinkType);
    PnlName = getenv("LCD");
    if (PnlName != NULL)
    {
        if (_MI_PANEL_LoadLcmConfig(PnlName) != 1)
        {
            PANEL_MSG(320, "load panel:%s config failed\n", PnlName);
        }
    }
    else
    {
        PANEL_MSG(331, "LCD environment is Invalid\n");
    }
    return s32Ret;
}

MI_S32 MI_PANEL_DeInit(void)
{
    MI_S32 s32Ret = 31;

    s32Ret = MI_SYSCALL_VOID(MI_PANEL_DE_INIT);
    return s32Ret;
}

MI_S32 MI_PANEL_SetIndex(MI_PANEL_INDEX_e eIndex)
{
    MI_S32 s32Ret = 31;

    s32Ret = MI_SYSCALL(MI_PANEL_SET_INDEX, &eIndex);
    return s32Ret;
}

MI_S32 MI_PANEL_GetTotalNum(MI_U32 *pu32TotalNum)
{
    MI_S32 s32Ret = 31;
    MI_PANEL_GetTotalNum_t stGetTotalNum;

    s32Ret = MI_SYSCALL(MI_PANEL_GET_TOTAL_NUM, &stGetTotalNum);
    if (s32Ret == MI_SUCCESS)
    {
        *pu32TotalNum = stGetTotalNum.u32TotalNum;
    }
    return s32Ret;
}

MI_S32 MI_PANEL_SetPowerOn(MI_PANEL_PowerConfig_t *pstPowerCfg)
{
    MI_S32 s32Ret = 31;
    MI_PANEL_SetPowerOn_t stSetPowerOn;

    stSetPowerOn.stPowerCfg.bEn = pstPowerCfg->bEn;
    s32Ret = MI_SYSCALL(MI_PANEL_SET_POWER_ON, &stSetPowerOn);
    return s32Ret;
}

MI_S32 MI_PANEL_GetPowerOn(MI_PANEL_PowerConfig_t *pstPowerCfg)
{
    MI_S32 s32Ret = 31;
    MI_PANEL_GetPowerOn_t stGetPowerOn;

    s32Ret = MI_SYSCALL(MI_PANEL_GET_POWER_ON, &stGetPowerOn);
    if (s32Ret == MI_SUCCESS)
    {
        pstPowerCfg->bEn = stGetPowerOn.stPowerCfg.bEn;
    }
    return s32Ret;
}

MI_S32 MI_PANEL_SetBackLight(MI_PANEL_BackLightConfig_t *pstBackLightCfg)
{
    MI_S32 s32Ret = 31;
    MI_PANEL_SetBackLight_t stSetBackLight;

    memcpy(&stSetBackLight.stBackLightCfg, pstBackLightCfg, sizeof(MI_PANEL_BackLightConfig_t));
    s32Ret = MI_SYSCALL(MI_PANEL_SET_BACK_LIGHT, &stSetBackLight);
    return s32Ret;
}

MI_S32 MI_PANEL_GetBackLight(MI_PANEL_BackLightConfig_t *pstBackLightCfg)
{
    MI_S32 s32Ret = 31;
    MI_PANEL_GetBackLight_t stGetBackLight;

    s32Ret = MI_SYSCALL(MI_PANEL_GET_BACK_LIGHT, &stGetBackLight);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstBackLightCfg, &stGetBackLight.stBackLightCfg, sizeof(MI_PANEL_BackLightConfig_t));
    }
    return s32Ret;
}

MI_S32 MI_PANEL_SetBackLightLevel(MI_PANEL_BackLightConfig_t *pstBackLightCfg)
{
    MI_S32 s32Ret = 31;
    MI_PANEL_SetBackLightLevel_t stSetBackLightLevel;

    memcpy(&stSetBackLightLevel.stBackLightCfg, pstBackLightCfg, sizeof(MI_PANEL_BackLightConfig_t));
    s32Ret = MI_SYSCALL(MI_PANEL_SET_BACK_LIGHT_LEVEL, &stSetBackLightLevel);
    return s32Ret;
}

MI_S32 MI_PANEL_GetBackLightLevel(MI_PANEL_BackLightConfig_t *pstBackLightCfg)
{
    MI_S32 s32Ret = 31;
    MI_PANEL_GetBackLightLevel_t stGetBackLightLevel;

    s32Ret = MI_SYSCALL(MI_PANEL_GET_BACK_LIGHT_LEVEL, &stGetBackLightLevel);
    if (s32Ret == MI_SUCCESS)
    {
        memcpy(pstBackLightCfg, &stGetBackLightLevel.stBackLightCfg, sizeof(MI_PANEL_BackLightConfig_t));
    }
    return s32Ret;
}

MI_S32 MI_PANEL_SetSscConfig(MI_PANEL_SscConfig_t *pstSscCfg)
{
    MI_S32 s32Ret = 31;
    MI_PANEL_SetSscConfig_t stSetSscConfig;

    memcpy(&stSetSscConfig.stSscCfg, pstSscCfg, sizeof(MI_PANEL_SscConfig_t));
    s32Ret = MI_SYSCALL(MI_PANEL_SET_SSC_CONFIG, &stSetSscConfig);
    return s32Ret;
}

MI_S32 MI_PANEL_SetMipiDsiConfig(MI_PANEL_MipiDsiConfig_t *pstMipiDsiCfg)
{
    MI_S32 s32Ret = 31;
    MI_PANEL_SetMipiDsiConfig_t stSetMipiDsiConfig;

    memcpy(&stSetMipiDsiConfig, pstMipiDsiCfg, sizeof(MI_PANEL_SetMipiDsiConfig_t));
    s32Ret = MI_SYSCALL(MI_PANEL_SET_MIPI_DSI_CONFIG, &stSetMipiDsiConfig);
    return s32Ret;
}

MI_S32 MI_PANEL_SetTimingConfig(MI_PANEL_TimingConfig_t *pstTimingCfg)
{
    MI_S32 s32Ret = 31;
    MI_PANEL_SetTimingConfig_t stSetTimingConfig;

    memcpy(&stSetTimingConfig, pstTimingCfg, sizeof(MI_PANEL_SetTimingConfig_t));
    s32Ret = MI_SYSCALL(MI_PANEL_SET_TIMING_CONFIG, &stSetTimingConfig);
    return s32Ret;
}

MI_S32 MI_PANEL_SetDrvCurrentConfig(MI_PANEL_DrvCurrentConfig_t *pstDrvCurrentCfg)
{
    MI_S32 s32Ret = 31;
    MI_PANEL_SetDrvCurrentConfig_t stSetDrvCurrentConfig;

    memcpy(&stSetDrvCurrentConfig.stDrvCurrentCfg, pstDrvCurrentCfg, sizeof(MI_PANEL_DrvCurrentConfig_t));
    s32Ret = MI_SYSCALL(MI_PANEL_SET_DRV_CURRENT_CONFIG, &stSetDrvCurrentConfig);
    return s32Ret;
}

MI_S32 MI_PANEL_SetOutputPattern(MI_PANEL_TestPatternConfig_t *pstTestPatternCfg)
{
    MI_S32 s32Ret = 31;
    MI_PANEL_SetOutputPattern_t stSetOutputPattern;

    memcpy(&stSetOutputPattern.stTestPatternCfg, pstTestPatternCfg, sizeof(MI_PANEL_TestPatternConfig_t));
    s32Ret = MI_SYSCALL(MI_PANEL_SET_OUTPUT_PATTERN, &stSetOutputPattern);
    return s32Ret;
}

MI_S32 MI_PANEL_SetPanelParam(MI_PANEL_ParamConfig_t *pstParamCfg)
{
    MI_S32 s32Ret = 31;
    MI_PANEL_SetParamConfig_t stSetParamConfig;

    memcpy(&stSetParamConfig, pstParamCfg, sizeof(MI_PANEL_SetParamConfig_t));
    s32Ret = MI_SYSCALL(MI_PANEL_SET_PANEL_PARAM, &stSetParamConfig);
    return s32Ret;
}

MI_S32 MI_PANEL_GPIO_Init(MI_PANEL_GpioConfig_t *pstGpioCfg)
{
    MI_S32 s32Ret = 31;
    MI_PANEL_SetGpioConfig_t stSetGpioConfig;

    memcpy(&stSetGpioConfig, pstGpioCfg, sizeof(MI_PANEL_SetGpioConfig_t));
    s32Ret = MI_SYSCALL(MI_PANEL_GPIO_INIT, &stSetGpioConfig);
    return s32Ret;
}

MI_S32 MI_PANEL_SetGpioStatus(MI_U16 u16GpioNum, MI_BOOL bValue)
{
    MI_S32 s32Ret = 31;
    MI_PANEL_SetGpioStatus_t stSetGpioStatus;

    stSetGpioStatus.u16GpioNum = u16GpioNum;
    stSetGpioStatus.bValue = bValue;
    s32Ret = MI_SYSCALL(MI_PANEL_SET_GPIO_STATUS, &stSetGpioStatus);
    return s32Ret;
}

MI_S32 MI_PANEL_SetCmd(MI_U32 u32Value, MI_U8 u8Bits)
{
    MI_S32 s32Ret = 31;
    MI_PANEL_SetCmd_t stSetCmd;

    stSetCmd.u32Value = u32Value;
    stSetCmd.u8Bits = u8Bits;
    s32Ret = MI_SYSCALL(MI_PANEL_SET_CMD, &stSetCmd);
    return s32Ret;
}

MI_S32 MI_PANEL_PWM_Init(MI_PANEL_PwmConfig_t *pstPwmCfg)
{
    MI_S32 s32Ret = 31;
    MI_PANEL_PwmConfig_t stPwmInit;

    memcpy(&stPwmInit, pstPwmCfg, sizeof(MI_PANEL_PwmConfig_t));
    s32Ret = MI_SYSCALL(MI_PANEL_PWM_INIT, &stPwmInit);
    return s32Ret;
}
