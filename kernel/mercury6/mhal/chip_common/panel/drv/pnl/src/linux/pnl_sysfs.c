#define _PNL_SYSFS_C_

#include <linux/platform_device.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/string.h>
#include <linux/device.h>
#include "../../../../hal/pub/pnl_debug.h"
#include "../../../../hal/pub/hal_pnl_st.h"
#include "../../inc/drv_pnl_ctx.h"
#include "../../inc/drv_pnl_os.h"
#include "../../inc/linux/pnl_sysfs.h"
#include "../../pub/drv_pnl_if.h"
#include "../../../mipnl/pub/mhal_pnl.h"
#include "cam_os_wrapper.h"
#include "cam_sysfs.h"

#define HAL_PNL_CLK_NUM                     0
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
inline void _PnlDbgmgStore(PnlSysFsStrConfig_t *pstStringCfg);
int _PnlDbgmgShow(char *DstBuf);
inline void _PnlClkStore(PnlSysFsStrConfig_t *pstStringCfg);
inline int _PnlClkShow(char *DstBuf);
inline ssize_t check_pnldbgmg_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
ssize_t check_pnldbgmg_show(struct device *dev, struct device_attribute *attr, char *buf);
ssize_t check_pnlclk_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
ssize_t check_pnlclk_show(struct device *dev, struct device_attribute *attr, char *buf);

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

inline void _PnlDbgmgStore(PnlSysFsStrConfig_t *pstStringCfg)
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

inline void _PnlClkStore(PnlSysFsStrConfig_t *pstStringCfg)
{
    int ret, idx;
    char *pClkName = NULL;
    long bEn = 0;
    long u32ClkRate = 0;
    unsigned char bParamSet = 0;
    DrvPnlCtxConfig_t stPnlCtxCfg;
    unsigned char *pbClkEn = NULL;
    long unsigned int *pu32ClkRate = NULL;
    unsigned char i;

    if (HAL_PNL_CLK_NUM)
    {
        pbClkEn = DrvPnlOsMemAlloc(sizeof(unsigned char) * HAL_PNL_CLK_NUM);
        pu32ClkRate = DrvPnlOsMemAlloc(sizeof(long unsigned int) * HAL_PNL_CLK_NUM);

        if (pbClkEn == NULL || pu32ClkRate == NULL)
        {
            PNL_ERR("%s %d, Allocate Memory Fail\n", __FUNCTION__, 174);
        }
        else
        {
            for (i = 0; i < HAL_PNL_CLK_NUM; i++)
            {
                pbClkEn[i] = HAL_PNL_CLK_GET_OFF_SETTING(i);
                pu32ClkRate[i] = HAL_PNL_CLK_GET_RATE_OFF_SETTING(i);
            }

            if (strcmp(pstStringCfg->argv[0], "clktree") == 0)
            {
                pClkName = pstStringCfg->argv[0];
                ret = kstrtol(pstStringCfg->argv[1], 10, &bEn);
                for (i = 0; i < HAL_PNL_CLK_NUM; i++)
                {
                    ret = kstrtol(pstStringCfg->argv[2 + i], 10, &u32ClkRate);
                    pu32ClkRate[i] = u32ClkRate;
                }
                bParamSet = 1;
            }
            else if (pstStringCfg->argc == 3)
            {
                pClkName = pstStringCfg->argv[0];
                ret = kstrtol(pstStringCfg->argv[1], 10, &bEn);
                ret = kstrtol(pstStringCfg->argv[2], 10, &u32ClkRate);
                bParamSet = 1;
            }
            else
            {
                char *SrcBuf = NULL;
                SrcBuf = (char *)DrvPnlOsMemAlloc(1024 * 3);
                PNLSYSFS_SPRINTF_STRCAT(SrcBuf, "----------------- CLK TREE  -----------------\n");
                PNLSYSFS_SPRINTF_STRCAT(SrcBuf, "clktree [En] [VALUE0 ~ %d]\n", HAL_PNL_CLK_NUM - 1);
                PNLSYSFS_SPRINTF_STRCAT(SrcBuf, "----------------- DRV Update -----------------\n");
                PNLSYSFS_SPRINTF_STRCAT(SrcBuf, "[CLK Type] [En] [VALUE]\n");
                PNLSYSFS_SPRINTF_STRCAT(SrcBuf, "----------------- CLK Type ----------------- \n");
                for (i = 0; i < HAL_PNL_CLK_NUM; i++)
                {
                    PNLSYSFS_SPRINTF_STRCAT(SrcBuf, "%s, %s\n", HAL_PNL_CLK_GET_NAME(i),
                                            HAL_PNL_CLK_GET_MUX_ATTR(i) ? "CLKIdx" : "ClkRate");
                }
                PNLSYSFS_DBG("%s\n", SrcBuf);
                DrvPnlOsMemRelease(SrcBuf);
            }

            if (bParamSet)
            {
                if (strcmp(pClkName, "clktree") == 0)
                {
                    if (bEn)
                    {
                        if (DrvPnlOsSetClkOn(pbClkEn, pu32ClkRate, HAL_PNL_CLK_NUM) == 0)
                        {
                            PNL_ERR("%s %d Set Clk Tree On Fail\n", __FUNCTION__, 238);
                        }
                    }
                    else
                    {
                        if (DrvPnlOsSetClkOff(pbClkEn, pu32ClkRate, HAL_PNL_CLK_NUM) == 0)
                        {
                            PNL_ERR("%s %d Set Clk Tree Off Fail\n", __FUNCTION__, 245);
                        }
                    }
                }
                else
                {
                    if (DrvPnlIfGetClkConfig((void *)&stPnlCtxCfg, pbClkEn, pu32ClkRate, HAL_PNL_CLK_NUM) == 0)
                    {
                        PNL_ERR("%s %d, Get Clk Fail\n", __FUNCTION__, 253);
                    }

                    for (idx = 0; idx < HAL_PNL_CLK_NUM; idx++)
                    {
                        if (strcmp(pClkName, HAL_PNL_CLK_GET_NAME(idx)) == 0)
                        {
                            pbClkEn[idx] = bEn ? 1 : 0;
                            pu32ClkRate[idx] = u32ClkRate;
                            if (DrvPnlIfSetClkConfig((void *)&stPnlCtxCfg, pbClkEn, pu32ClkRate, HAL_PNL_CLK_NUM) == 0)
                            {
                                PNL_ERR("%s %d, Set Clk Fail\n", __FUNCTION__, 264);
                            }
                            break;
                        }
                    }

                    if (idx == HAL_PNL_CLK_NUM)
                    {
                        PNL_ERR("%s %d, Unknown clk type: %s\n", __FUNCTION__, 272, pClkName);
                    }
                }
            }
        }

        if (pbClkEn)
        {
            DrvPnlOsMemRelease(pbClkEn);
        }

        if (pu32ClkRate)
        {
            DrvPnlOsMemRelease(pu32ClkRate);
        }
    }
}

inline int _PnlClkShow(char *DstBuf)
{
    unsigned char *pbClkEn = NULL;
    long unsigned int *pu32ClkRate = NULL;
    int RetSprintf = -1;
    char *SrcBuf = NULL;
    DrvPnlCtxConfig_t stPnlCtxCfg;
    unsigned char i;

    if (HAL_PNL_CLK_NUM)
    {
        pbClkEn = DrvPnlOsMemAlloc(sizeof(unsigned char) * HAL_PNL_CLK_NUM);
        pu32ClkRate = DrvPnlOsMemAlloc(sizeof(long unsigned int) * HAL_PNL_CLK_NUM);
        SrcBuf = (char *)DrvPnlOsMemAlloc(1024 * 3);

        if (SrcBuf && pbClkEn && pu32ClkRate)
        {
            if (DrvPnlIfGetClkConfig((void *)&stPnlCtxCfg, pbClkEn, pu32ClkRate, HAL_PNL_CLK_NUM) == 0)
            {
                PNL_ERR("%s %d, Get Clk Fail\n", __FUNCTION__, 304);
            }

            for (i = 0; i < HAL_PNL_CLK_NUM; i++)
            {
                PNLSYSFS_SPRINTF_STRCAT(SrcBuf, "%-20s: En:%d %s:%ld\n", HAL_PNL_CLK_GET_NAME(i), pbClkEn[i],
                                        HAL_PNL_CLK_GET_MUX_ATTR(i) ? "ClkIdx" : "ClkRate", pu32ClkRate[i]);
            }

            RetSprintf = PNLSYSFS_SPRINTF(DstBuf, "%s", SrcBuf);
        }

        if (SrcBuf)
        {
            DrvPnlOsMemRelease(SrcBuf);
        }

        if (pbClkEn)
        {
            DrvPnlOsMemRelease(pbClkEn);
        }

        if (pu32ClkRate)
        {
            DrvPnlOsMemRelease(pu32ClkRate);
        }
    }
    return RetSprintf;
}

inline ssize_t check_pnldbgmg_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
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
