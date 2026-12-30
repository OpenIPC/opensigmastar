#include <linux/platform_device.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/string.h>
#include <linux/device.h>
#include "../../../../hal/pub/pnl_debug.h"
#include "../../../mipnl/pub/mhal_pnl_datatype.h"
#include "../../inc/drv_pnl_os.h"
#include "../../pub/drv_pnl_if.h"
#include "cam_os_wrapper.h"
#include "../../../mipnl/pub/mhal_pnl.h"
#include "../../../../hal/pub/hal_pnl_st.h"
#include "../../inc/drv_pnl_ctx.h"
#include "../../inc/linux/pnl_sysfs.h"
#include "cam_sysfs.h"
#define _PNL_SYSFS_C_

#define HAL_PNL_CLK_NUM                     1
#define CLK_MHZ(x)                          (x * 1000000)
#define HAL_PNL_CLK_MIPI_TX_DSI_RATE        CLK_MHZ(0)
#define HAL_PNL_CLK_GET_OFF_SETTING(x)      (x == 0 ? 0 : 0)
#define HAL_PNL_CLK_GET_RATE_OFF_SETTING(x) (x == 0 ? HAL_PNL_CLK_MIPI_TX_DSI_RATE : 0)
#define HAL_PNL_CLK_GET_MUX_ATTR(x)         (x == 0 ? 1 : 1)
#define HAL_PNL_CLK_GET_NAME(x)             (x == 0 ? "mipitxdsi" : "mipitxdsi")

#define PNLSYSFS_SPRINTF_STRCAT(str, _fmt, _args...) \
    do                                               \
    {                                                \
        char tmpstr[1024];                           \
        sprintf(tmpstr, _fmt, ##_args);              \
        strcat(str, tmpstr);                         \
    } while (0)

#define PNLSYSFS_SPRINTF(str, _fmt, _args...) sprintf(str, _fmt, ##_args)

#define PNLSYSFS_DBG(_fmt, _args...)                        \
    do                                                      \
    {                                                       \
        CamOsPrintf(PRINT_GREEN _fmt PRINT_NONE, ##_args);  \
    } while (0)

typedef struct
{
    int argc;
    char *argv[200];
} PnlSysFsStrConfig_t;

int _PnlSysFsSplit(char **arr, char *str, char *del);
void _PnlSysFsParsingString(char *str, PnlSysFsStrConfig_t *pstStrCfg);
void _PnlDbgmgStore(PnlSysFsStrConfig_t *pstStringCfg);
int _PnlDbgmgShow(char *DstBuf);
void _PnlClkStore(PnlSysFsStrConfig_t *pstStringCfg);
int _PnlClkShow(char *DstBuf);
ssize_t check_pnldbgmg_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
ssize_t check_pnldbgmg_show(struct device *dev, struct device_attribute *attr, char *buf);
ssize_t check_pnlclk_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
ssize_t check_pnlclk_show(struct device *dev, struct device_attribute *attr, char *buf);
void DrvPnlSysfsInit(struct device *device);

long unsigned int gu32DbgLevel = 0;

int _PnlSysFsSplit(char **arr, char *str, char *del)
{
    char *cur = str;
    char *token = NULL;
    int cnt = 0;

    token = strsep(&cur, del);
    while (token)
    {
        arr[cnt] = token;
        token = strsep(&cur, del);
        cnt++;
    }
    return cnt;
}

void _PnlSysFsParsingString(char *str, PnlSysFsStrConfig_t *pstStrCfg)
{
    char del[] = " ";
    int len;

    pstStrCfg->argc = _PnlSysFsSplit(pstStrCfg->argv, (char *)str, del);
    len = strlen(pstStrCfg->argv[pstStrCfg->argc - 1]);
    pstStrCfg->argv[pstStrCfg->argc - 1][len - 1] = '\0';
}

void _PnlDbgmgStore(PnlSysFsStrConfig_t *pstStringCfg)
{
    int ret;
    unsigned char bParamSet = 0;

    if (pstStringCfg->argc == 1)
    {
        ret = kstrtol(pstStringCfg->argv[0], 16, (long *)&gu32DbgLevel);
        bParamSet = 1;
    }

    if (bParamSet)
    {
        MhalPnlSetDebugLevel((void *)&gu32DbgLevel);
        printk("dbg level=%lx\n", gu32DbgLevel);
    }
    else
    {
        PNLSYSFS_DBG("[LEVEL]\n");
    }
}

int _PnlDbgmgShow(char *DstBuf)
{
    int RetSprintf = -1;
    char *SrcBuf;

    SrcBuf = (char *)DrvPnlOsMemAlloc(1024 * 3);

    if (SrcBuf)
    {
        PNLSYSFS_SPRINTF_STRCAT(SrcBuf, "------------------- PNL DBGMG ------------------- \n");
        PNLSYSFS_SPRINTF_STRCAT(SrcBuf, "DbgLvl: 0x%08lx\n", gu32DbgLevel);
        PNLSYSFS_SPRINTF_STRCAT(SrcBuf, "  NONE:   0x00000000\n");
        PNLSYSFS_SPRINTF_STRCAT(SrcBuf, "   DRV:   0x00000001\n");
        PNLSYSFS_SPRINTF_STRCAT(SrcBuf, "   HAL:   0x00000002\n");
        PNLSYSFS_SPRINTF_STRCAT(SrcBuf, "MODULE:   0x00000004\n");
        PNLSYSFS_SPRINTF_STRCAT(SrcBuf, "  CTX :   0x00000008\n");

        RetSprintf = PNLSYSFS_SPRINTF(DstBuf, "%s", SrcBuf);
        DrvPnlOsMemRelease(SrcBuf);
    }
    return RetSprintf;
}

void _PnlClkStore(PnlSysFsStrConfig_t *pstStringCfg)
{
    u8 *puVar4;
    unsigned long *puVar5;
    u32 uVar6;
    char *__s1;
    long lEn;
    u8 local_1e;
    u8 abEn;
    unsigned long local_1c;
    unsigned long au32ClkRate;
    void * local_14;

    __s1 = pstStringCfg->argv[0];
    lEn = 0;
    local_1e = 0;
    local_1c = 0;
    abEn = 0;
    au32ClkRate = 0;
    local_14 = NULL;
    if (strcmp(__s1,"clktree") == 0)
    {
        _kstrtol(pstStringCfg->argv[1],10,&lEn);
        local_1e = lEn;
        puVar5 = &au32ClkRate;
    }
    else
    {
        if (pstStringCfg->argc != 3)
        {
            CamOsPrintf("\x1b[1;32m----------------- CLK TREE  -----------------\n\x1b[m");
            CamOsPrintf("\x1b[1;32mclktree [En] [hdmi] [dac] [scpix] [mipidis] [mipidsiabp] \n\x1b[m");
            CamOsPrintf("\x1b[1;32m----------------- DRV Update -----------------\n\x1b[m");
            CamOsPrintf("\x1b[1;32m[CLK Type] [En] [CLK Rate]\n\x1b[m");
            CamOsPrintf("\x1b[1;32mCLK Type: hdmi, dac, scpix, mipidis, mipidsiabp\n\x1b[m");
            return;
        }
        _kstrtol(pstStringCfg->argv[1],10,&lEn);
        local_1e = lEn;
        puVar5 = &local_1c;
    }
    _kstrtol(pstStringCfg->argv[2],10,puVar5);
    if (strcmp(__s1,"clktree") == 0)
    {
        if (local_1e != 0)
        {
            if (DrvPnlOsSetClkOn(&au32ClkRate,1))
                return;
            uVar6 = 0xcb;
            puVar4 = "\x1b[1;31m%s %d Set Clk Tree On Fail\n\x1b[m";
        }
        else
        {
            if (DrvPnlOsSetClkOff())
                return;
            uVar6 = 0xd2;
            puVar4 = "\x1b[1;31m%s %d Set Clk Tree Off Fail\n\x1b[m";
        }
    }
    else
    {
        if ((DrvPnlIfGetInstance(&local_14,E_MHAL_PNL_LINK_TTL,0) == 0) && DrvPnlIfGetInstance(&local_14,E_MHAL_PNL_LINK_TTL,1) == 0)
            DrvPnlIfCreateInstance(&local_14,E_MHAL_PNL_LINK_TTL,1);
        if (local_14 == NULL)
        {
            uVar6 = 0xff;
            puVar4 = "\x1b[1;31m%s %d, No Instance\n\x1b[m";
        }
        else
        {
            if (DrvPnlIfGetClkConfig(local_14,&abEn,&au32ClkRate,1) == 0)
                CamOsPrintf("\x1b[1;31m%s %d, Get Clk Fail\n\x1b[m", __FUNCTION__, 0xe5);
            if (strcmp(__s1,"hdmi") != 0)
            {
                CamOsPrintf("\x1b[1;31m%s %d, Unknown clk type: %s\n\x1b[m", __FUNCTION__, 0xfa, __s1);
                return;
            }
            abEn = local_1e;
            au32ClkRate = local_1c;
            if (DrvPnlIfSetClkConfig(local_14,&abEn,&au32ClkRate,1) != 0)
                return;
            uVar6 = 0xf5;
            puVar4 = "\x1b[1;31m%s %d, Set Clk Fail\n\x1b[m";
        }
    }
    CamOsPrintf(puVar4,"_PnlClkStore",uVar6);
}

int _PnlClkShow(char *DstBuf)
{
    unsigned char abEn[HAL_PNL_CLK_NUM] = {0};
    long unsigned int au32ClkRate[HAL_PNL_CLK_NUM] = {0};
    unsigned char au8ClkName[HAL_PNL_CLK_NUM][20] = {"CLK_odclk"};
    void *pPnlCtx = NULL;
    char *SrcBuf;
    int RetSprintf = -1;
    unsigned char i;

    SrcBuf = (char *)DrvPnlOsMemAlloc(1024 * 3);
    if (SrcBuf)
    {
        if (DrvPnlIfGetInstance(&pPnlCtx, E_MHAL_PNL_LINK_TTL, 0) == 0)
        {
            if (DrvPnlIfGetInstance(&pPnlCtx, E_MHAL_PNL_LINK_TTL, 1) == 0)
                DrvPnlIfCreateInstance(&pPnlCtx, E_MHAL_PNL_LINK_TTL, 1);
        }

        if (pPnlCtx)
        {
            if (DrvPnlIfGetClkConfig(pPnlCtx, abEn, au32ClkRate, HAL_PNL_CLK_NUM) == 0)
                PNL_ERR("%s %d, Get Clk Fail\n", __FUNCTION__, 288);

            for (i = 0; i < HAL_PNL_CLK_NUM; i++)
                PNLSYSFS_SPRINTF_STRCAT(SrcBuf, "%-20s: %d %ld\n", au8ClkName[i], abEn[i], au32ClkRate[i]);

            RetSprintf = PNLSYSFS_SPRINTF(DstBuf, "%s", SrcBuf);
        }
        else
        {
            PNL_ERR("%s %d, No Instance\n", __FUNCTION__, 300);
        }
        DrvPnlOsMemRelease(SrcBuf);
    }
    return RetSprintf;
}


ssize_t check_pnldbgmg_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        PnlSysFsStrConfig_t stStrCfg;

        _PnlSysFsParsingString((char *)buf, &stStrCfg);
        _PnlDbgmgStore(&stStrCfg);
        return n;
    }
    return 0;
}

ssize_t check_pnldbgmg_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return _PnlDbgmgShow(buf);
}

static DEVICE_ATTR(dbgmg, 0644, check_pnldbgmg_show, check_pnldbgmg_store);

ssize_t check_pnlclk_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        PnlSysFsStrConfig_t stStrCfg;

        _PnlSysFsParsingString((char *)buf, &stStrCfg);
        _PnlClkStore(&stStrCfg);
        return n;
    }
    return 0;
}

ssize_t check_pnlclk_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return _PnlClkShow(buf);
}

static DEVICE_ATTR(clk, 0644, check_pnlclk_show, check_pnlclk_store);

void DrvPnlSysfsInit(struct device *device)
{
    CamDeviceCreateFile(device, &dev_attr_dbgmg);
    CamDeviceCreateFile(device, &dev_attr_clk);
}
