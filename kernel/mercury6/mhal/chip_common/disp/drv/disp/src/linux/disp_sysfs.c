#define _DISP_SYSFS_C_

#include <linux/platform_device.h>
#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/device.h>

#include "cam_sysfs.h"
#include "../../inc/linux/drv_disp_os_header.h"
#include "../../../../hal/pub/disp_debug.h"
#include "../../../../../../include/common/mhal_common.h"
#include "../../../../../../include/disp/mhal_disp_datatype.h"
#include "../../../../hal/pub/hal_disp_st.h"
#include "../../../../hal/mercury6/pub/hal_disp.h"
#include "../../inc/drv_disp_ctx.h"
#include "../../inc/drv_disp_os.h"
#include "../../../../hal/pub/hal_disp_if.h"
#include "cam_os_wrapper.h"
#include "../../pub/drv_disp_if.h"
#include "../../../../../../include/disp/mhal_disp.h"
#include "../../inc/linux/disp_sysfs.h"

#define HAL_DISP_DEVICE_MAX 2

#define HAL_DISP_CLK_NUM 4

#define HAL_DISP_CLK_GET_NAME(idx) \
    (idx == 0 ? "mop0" : idx == 1 ? "mop1" : idx == 2 ? "disp432" : "disp216")

#define HAL_DISP_CLK_GET_ON_SETTING(idx) \
    (idx == 0 ? 1 : idx == 1 ? 1 : idx == 2 ? 1 : 1)

#define HAL_DISP_CLK_GET_OFF_SETTING(idx) \
    (idx == 0 ? 0 : idx == 1 ? 0 : idx == 2 ? 0 : 0)

#define DISPSYSFS_PQ_TYPE_GET 0x112233

#define DISPSYSFS_SPRINTF_STRCAT(str, _fmt, _args...) \
    do                                                \
    {                                                 \
        char tmpstr[1024];                            \
        sprintf(tmpstr, _fmt, ##_args);               \
        strcat(str, tmpstr);                          \
    } while (0)

#define DISPSYSFS_SPRINTF(str, _fmt, _args...) sprintf(str, _fmt, ##_args)

MHAL_DISP_AllocPhyMem_t gstMemAlloc;

long unsigned int u32DispDbgmgLevel = 0;
unsigned char u8PtGenMode = 0;

inline void DispDbgmgStore(DrvDispOsStrConfig_t *pstStringCfg)
{
    int ret;
    long unsigned int u32Level;

    if (pstStringCfg->argc < 1)
    {
        return;
    }

    if (pstStringCfg->argc == 1)
    {
        ret = kstrtoul((char *)pstStringCfg->argv[0], 16, &u32Level);
    }
    else
    {
        DISP_MSG("dbgg [level] \n");
        DISP_MSG("DRV:       0x00000001 \n");
        DISP_MSG("HAL:       0x00000002 \n");
        DISP_MSG("IO:        0x00000004 \n");
        DISP_MSG("CTX:       0x00000008 \n");
        DISP_MSG("COLOR:     0x00000010 \n");
        DISP_MSG("IRQ:       0x00000020 \n");
        DISP_MSG("IRQ:       0x00000040 \n");
        DISP_MSG("Inter IRQ: 0x00000080 \n");
        DISP_MSG("CLK:       0x00000100 \n");
        return;
    }

    u32DispDbgmgLevel = u32Level;
    MHAL_DISP_DbgLevel((void *)&u32Level);
    printk("DbgLevel:%08lx\n", u32Level);
}

int DispDbgmgShow(char *DstBuf)
{
    int RetSprintf = -1;
    char *SrcBuf;
    unsigned char i;

    SrcBuf = (char *)DrvDispOsMemAlloc(1024 * 3);

    if (SrcBuf)
    {
        void *pDevCtx;

        DISPSYSFS_SPRINTF_STRCAT(SrcBuf, "dbglevle: %08x \n", (unsigned int)u32DispDbgmgLevel);

        for (i = 0; i < HAL_DISP_DEVICE_MAX; i++)
        {
            MHAL_DISP_DeviceGetInstance(i, &pDevCtx);
            if (pDevCtx)
            {
                HalDispQueryConfig_t stQueryCfg;
                HalDispDbgmgConfig_t stDbgmgCfg;

                memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));
                memset(&stDbgmgCfg, 0, sizeof(HalDispDbgmgConfig_t));

                stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DBGMG_GET;
                stQueryCfg.stInCfg.u32CfgSize = sizeof(HalDispDbgmgConfig_t);
                stQueryCfg.stInCfg.pInCfg = (void *)&stDbgmgCfg;

                stDbgmgCfg.pData = SrcBuf;

                if (HalDispIfQuery(pDevCtx, &stQueryCfg))
                {
                    if (stQueryCfg.stOutCfg.pSetFunc)
                    {
                        stQueryCfg.stOutCfg.pSetFunc(pDevCtx, stQueryCfg.stInCfg.pInCfg);
                    }
                }
            }

            RetSprintf = DISPSYSFS_SPRINTF(DstBuf, "%s", SrcBuf);
        }

        DrvDispOsMemRelease(SrcBuf);
    }

    return RetSprintf;
}

void DispClkStore(DrvDispOsStrConfig_t *pstStringCfg)
{
    int ret, idx;
    long Enable = 0;
    long ClkRate = 0;
    DrvDispCtxConfig_t stDispCtx;
    char *ClkName = NULL;
    unsigned char *pbClkEn = NULL;
    long unsigned int *pu32ClkRate = NULL;
    long unsigned int i;
    unsigned char bParamSet = 1;

    if (pstStringCfg->argc < 1)
    {
        return;
    }

    pbClkEn = DrvDispOsMemAlloc(sizeof(unsigned char) * HAL_DISP_CLK_NUM);
    pu32ClkRate = DrvDispOsMemAlloc(sizeof(long unsigned int) * HAL_DISP_CLK_NUM);

    if (pstStringCfg->argc == HAL_DISP_CLK_NUM + 2)
    {
        ClkName = (char *)pstStringCfg->argv[0];
        ret = kstrtol((char *)pstStringCfg->argv[1], 10, &Enable);
        for (i = 0; i < HAL_DISP_CLK_NUM; i++)
        {
            ret = kstrtol((char *)pstStringCfg->argv[i + 2], 10, &ClkRate);
            pu32ClkRate[i] = ClkRate;
        }
    }
    else if (pstStringCfg->argc == 3)
    {
        ClkName = (char *)pstStringCfg->argv[0];
        ret = kstrtol((char *)pstStringCfg->argv[1], 10, &Enable);
        ret = kstrtol((char *)pstStringCfg->argv[2], 10, &ClkRate);
    }
    else
    {
        char *SrcBuf;

        SrcBuf = (char *)CamOsMemAlloc(1024 * 3);
        DISPSYSFS_SPRINTF_STRCAT(SrcBuf, "----------------- CLK TREE  -----------------\n");
        DISPSYSFS_SPRINTF_STRCAT(SrcBuf, "clktree [En] [Value0 ~ %d]\n", HAL_DISP_CLK_NUM - 1);
        DISPSYSFS_SPRINTF_STRCAT(SrcBuf, "----------------- DRV Update -----------------\n");
        DISPSYSFS_SPRINTF_STRCAT(SrcBuf, "[CLK Type] [En] [Value]\n");
        DISPSYSFS_SPRINTF_STRCAT(SrcBuf, "----------------- CLK Type ----------------- \n");
        for (i = 0; i < HAL_DISP_CLK_NUM; i++)
        {
            DISPSYSFS_SPRINTF_STRCAT(SrcBuf, "%s, %s\n", HAL_DISP_CLK_GET_NAME(i), "ClkRate");
        }
        DISP_MSG("%s\n", SrcBuf);
        CamOsMemRelease(SrcBuf);
        bParamSet = 0;
    }

    if (bParamSet)
    {
        if (strcmp(ClkName, "clktree") == 0)
        {
            if (Enable)
            {
                for (i = 0; i < HAL_DISP_CLK_NUM; i++)
                {
                    pbClkEn[i] = HAL_DISP_CLK_GET_OFF_SETTING(i);
                }

                if (DrvDispOsSetClkOn(pbClkEn, pu32ClkRate, HAL_DISP_CLK_NUM) == 0)
                {
                    DISP_ERR("%s %d, Set Clk On Fail\n", __FUNCTION__, 236);
                }
            }
            else
            {
                for (i = 0; i < HAL_DISP_CLK_NUM; i++)
                {
                    pbClkEn[i] = HAL_DISP_CLK_GET_ON_SETTING(i);
                }

                if (DrvDispOsSetClkOff(pbClkEn, pu32ClkRate, HAL_DISP_CLK_NUM) == 0)
                {
                    DISP_ERR("%s %d, Set Clk Off Fail\n", __FUNCTION__, 247);
                }
            }
        }
        else
        {
            if (DrvDispIfGetClk((void *)&stDispCtx, pbClkEn, pu32ClkRate, HAL_DISP_CLK_NUM) == 0)
            {
                DISP_ERR("%s %d, Get Clk Fail\n", __FUNCTION__, 255);
            }
            else
            {
                for (idx = 0; idx < HAL_DISP_CLK_NUM; idx++)
                {
                    if (strcmp(ClkName, HAL_DISP_CLK_GET_NAME(idx)) == 0)
                    {
                        pbClkEn[idx] = Enable;
                        pu32ClkRate[idx] = ClkRate;
                        if (DrvDispIfSetClk((void *)&stDispCtx, pbClkEn, pu32ClkRate, HAL_DISP_CLK_NUM) == 0)
                        {
                            DISP_ERR("%s %d, Set Clk Fail\n", __FUNCTION__, 267);
                        }
                        break;
                    }
                }

                if (idx == HAL_DISP_CLK_NUM)
                {
                    DISP_ERR("%s %d, ClkName (%s) is not correct\n", __FUNCTION__, 275, ClkName);
                }
            }
        }
    }

    if (pbClkEn)
    {
        DrvDispOsMemRelease(pbClkEn);
    }

    if (pu32ClkRate)
    {
        DrvDispOsMemRelease(pu32ClkRate);
    }
}

int DispClkShow(char *DstBuf)
{
    unsigned char *pbClkEn = NULL;
    long unsigned int *pu32ClkRate = NULL;
    int RetSprintf = -1;
    char *SrcBuf;
    DrvDispCtxConfig_t stDispCtx;
    long unsigned int i;

    SrcBuf = (char *)DrvDispOsMemAlloc(1024 * 3);
    pbClkEn = DrvDispOsMemAlloc(sizeof(unsigned char) * HAL_DISP_CLK_NUM);
    pu32ClkRate = DrvDispOsMemAlloc(sizeof(long unsigned int) * HAL_DISP_CLK_NUM);

    if (SrcBuf)
    {
        if (pbClkEn && pu32ClkRate)
        {
            if (DrvDispIfGetClk((void *)&stDispCtx, pbClkEn, pu32ClkRate, HAL_DISP_CLK_NUM) == 0)
            {
                DISP_ERR("%s %d, Get Clk Fail\n", __FUNCTION__, 311);
            }

            for (i = 0; i < HAL_DISP_CLK_NUM; i++)
            {
                DISPSYSFS_SPRINTF_STRCAT(SrcBuf, "CLK_%-15s: En:%d, ClkRate:%ld \n", HAL_DISP_CLK_GET_NAME(i),
                                         pbClkEn[i], pu32ClkRate[i]);
            }

            RetSprintf = DISPSYSFS_SPRINTF(DstBuf, "%s", SrcBuf);
        }

        DrvDispOsMemRelease(SrcBuf);
    }

    if (pbClkEn)
    {
        DrvDispOsMemRelease(pbClkEn);
    }

    if (pu32ClkRate)
    {
        DrvDispOsMemRelease(pu32ClkRate);
    }

    return RetSprintf;
}

void DispPqStore(DrvDispOsStrConfig_t *pstStringCfg)
{
    char *pFileName = NULL;
    DrvDispOsTextConfig_t stTxtCfg;
    HalDispQueryConfig_t stQueryCfg;
    HalDispPqConfig_t stPqCfg;
    DrvDispCtxConfig_t stDispCtx;
    long PqType;
    int ret;

    if (pstStringCfg->argc < 1)
    {
        return;
    }

    if (pstStringCfg->argc == 2)
    {
        pFileName = (char *)pstStringCfg->argv[0];

        ret = kstrtol((char *)pstStringCfg->argv[1], 16, &PqType);
    }
    else
    {
        PqType = DISPSYSFS_PQ_TYPE_GET;
    }

    if (PqType == DISPSYSFS_PQ_TYPE_GET)
    {
        char *SrcBuf;

        SrcBuf = (char *)DrvDispOsMemAlloc(1024 * 10);
        if (SrcBuf)
        {
            memset(&stPqCfg, 0, sizeof(HalDispPqConfig_t));
            memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

            stPqCfg.pData = (void *)SrcBuf;
            stPqCfg.u32PqFlags = DISPSYSFS_PQ_TYPE_GET;
            stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_PQ_GET;
            stQueryCfg.stInCfg.u32CfgSize = sizeof(HalDispPqConfig_t);
            stQueryCfg.stInCfg.pInCfg = (void *)&stPqCfg;

            HalDispIfInit();
            if (HalDispIfQuery((void *)&stDispCtx, &stQueryCfg))
            {
                if (stQueryCfg.stOutCfg.pSetFunc)
                {
                    stQueryCfg.stOutCfg.pSetFunc((void *)&stDispCtx, stQueryCfg.stInCfg.pInCfg);
                }
            }

            DISP_MSG("%s", SrcBuf);
            DrvDispOsMemRelease(SrcBuf);
        }
    }
    else
    {
        DrvDispOsParsingTxt((u8 *)pFileName, &stTxtCfg);

        memset(&stPqCfg, 0, sizeof(HalDispPqConfig_t));
        memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

        stPqCfg.pData = (void *)&stTxtCfg;
        stPqCfg.u32PqFlags = PqType;

        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_PQ_SET;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(HalDispPqConfig_t);
        stQueryCfg.stInCfg.pInCfg = (void *)&stPqCfg;

        HalDispIfInit();

        if (HalDispIfQuery((void *)&stDispCtx, &stQueryCfg))
        {
            if (stQueryCfg.stOutCfg.pSetFunc)
            {
                stQueryCfg.stOutCfg.pSetFunc((void *)&stDispCtx, stQueryCfg.stInCfg.pInCfg);
            }
        }

        CamOsMemRelease(stTxtCfg.pstItem);
    }
}

int DispPqShow(char *DstBuf)
{
    HalDispQueryConfig_t stQueryCfg;
    HalDispPqConfig_t stPqCfg;
    DrvDispCtxConfig_t stDispCtx;
    int RetSprintf = -1;
    char *SrcBuf;

    SrcBuf = (char *)DrvDispOsMemAlloc(1024 * 10);

    if (SrcBuf)
    {
        memset(&stPqCfg, 0, sizeof(HalDispPqConfig_t));
        memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

        stPqCfg.pData = (void *)SrcBuf;

        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_PQ_GET;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(HalDispPqConfig_t);
        stQueryCfg.stInCfg.pInCfg = (void *)&stPqCfg;

        HalDispIfInit();
        if (HalDispIfQuery((void *)&stDispCtx, &stQueryCfg))
        {
            if (stQueryCfg.stOutCfg.pSetFunc)
            {
                stQueryCfg.stOutCfg.pSetFunc((void *)&stDispCtx, stQueryCfg.stInCfg.pInCfg);
            }
        }

        RetSprintf = DISPSYSFS_SPRINTF(DstBuf, "%s", SrcBuf);
        DrvDispOsMemRelease(SrcBuf);
    }

    return RetSprintf;
}

void DispTurnDrvStore(DrvDispOsStrConfig_t *pstStringCfg)
{
    int ret;
    long val;
    HalDispQueryConfig_t stQueryCfg;
    HalDispDrvTurningConfig_t stDacTrimCfg;
    DrvDispCtxConfig_t stDispCtx;

    memset(&stDacTrimCfg, 0, sizeof(HalDispDrvTurningConfig_t));
    memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

    if (pstStringCfg->argc == 2 && strcmp((char *)pstStringCfg->argv[0], "vga_drv") == 0)
    {
        ret = kstrtol((char *)pstStringCfg->argv[1], 10, &val);
        stDacTrimCfg.enType = E_HAL_DISP_DRV_TURNING_RGB;
        stDacTrimCfg.u16Trim[0] = val;
        stDacTrimCfg.u16Trim[1] = val;
        stDacTrimCfg.u16Trim[2] = val;
    }
    else
    {
        DISP_MSG("vga_drv [value] \n");
        return;
    }

    stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DRVTURNING_SET;
    stQueryCfg.stInCfg.u32CfgSize = sizeof(HalDispDrvTurningConfig_t);
    stQueryCfg.stInCfg.pInCfg = (void *)&stDacTrimCfg;

    HalDispIfInit();

    if (HalDispIfQuery((void *)&stDispCtx, &stQueryCfg))
    {
        if (stQueryCfg.stOutCfg.pSetFunc)
        {
            stQueryCfg.stOutCfg.pSetFunc((void *)&stDispCtx, stQueryCfg.stInCfg.pInCfg);
        }
    }
}

int DispTurnDrvShow(char *DstBuf)
{
    HalDispQueryConfig_t stQueryCfg;
    HalDispDrvTurningConfig_t stDacTrimCfg;
    DrvDispCtxConfig_t stDispCtx;
    int RetSprintf = -1;
    char *SrcBuf;

    SrcBuf = (char *)DrvDispOsMemAlloc(1024 * 10);

    if (SrcBuf)
    {
        memset(&stDacTrimCfg, 0, sizeof(HalDispDrvTurningConfig_t));
        memset(&stQueryCfg, 0, sizeof(HalDispQueryConfig_t));

        stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DRVTURNING_GET;
        stQueryCfg.stInCfg.u32CfgSize = sizeof(HalDispDrvTurningConfig_t);
        stQueryCfg.stInCfg.pInCfg = (void *)&stDacTrimCfg;

        HalDispIfInit();
        if (HalDispIfQuery((void *)&stDispCtx, &stQueryCfg))
        {
            if (stQueryCfg.stOutCfg.pSetFunc)
            {
                stQueryCfg.stOutCfg.pSetFunc((void *)&stDispCtx, stQueryCfg.stInCfg.pInCfg);
            }
        }

        DISPSYSFS_SPRINTF_STRCAT(SrcBuf, "Vga Drv: 0x%02x 0x%02x 0x%02x \n", stDacTrimCfg.u16Trim[0],
                                 stDacTrimCfg.u16Trim[1], stDacTrimCfg.u16Trim[2]);

        RetSprintf = DISPSYSFS_SPRINTF(DstBuf, "%s", SrcBuf);
        DrvDispOsMemRelease(SrcBuf);
    }

    return RetSprintf;
}

void _DispSysFsParsingCommand(char *str, DrvDispOsStrConfig_t *pstStrCfg)
{
    char del[] = " ";
    int len;

    pstStrCfg->argc = DrvDispOsSplit(pstStrCfg->argv, (u8 *)str, (u8 *)del);
    len = strlen((char *)pstStrCfg->argv[pstStrCfg->argc - 1]);
    pstStrCfg->argv[pstStrCfg->argc - 1][len - 1] = '\0';
}

inline ssize_t check_dispdbgmg_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        DrvDispOsStrConfig_t stStringCfg;

        _DispSysFsParsingCommand((char *)buf, &stStringCfg);
        DispDbgmgStore(&stStringCfg);
        return n;
    }
    return 0;
}

ssize_t check_dispdbgmg_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return DispDbgmgShow(buf);
}

static DEVICE_ATTR(dbgmg, 0644, check_dispdbgmg_show, check_dispdbgmg_store);

inline ssize_t check_disppq_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        DrvDispOsStrConfig_t stStringCfg;

        _DispSysFsParsingCommand((char *)buf, &stStringCfg);

        DispPqStore(&stStringCfg);

        return n;
    }
    return 0;
}

ssize_t check_disppq_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return DispPqShow(buf);
}

static DEVICE_ATTR(pq, 0644, check_disppq_show, check_disppq_store);

inline ssize_t check_dispclk_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        DrvDispOsStrConfig_t stStringCfg;

        _DispSysFsParsingCommand((char *)buf, &stStringCfg);
        DispClkStore(&stStringCfg);
        return n;
    }
    return 0;
}

ssize_t check_dispclk_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return DispClkShow(buf);
}

static DEVICE_ATTR(clk, 0644, check_dispclk_show, check_dispclk_store);

inline ssize_t check_dispturndrv_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        DrvDispOsStrConfig_t stStringCfg;

        _DispSysFsParsingCommand((char *)buf, &stStringCfg);
        DispTurnDrvStore(&stStringCfg);
        return n;
    }
    return 0;
}

ssize_t check_dispturndrv_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return DispTurnDrvShow(buf);
}

static DEVICE_ATTR(turndrv, 0644, check_dispturndrv_show, check_dispturndrv_store);

void DrvDispSysfsInit(struct device *device)
{
    CamDeviceCreateFile(device, &dev_attr_dbgmg);
    CamDeviceCreateFile(device, &dev_attr_pq);
    CamDeviceCreateFile(device, &dev_attr_clk);
    CamDeviceCreateFile(device, &dev_attr_turndrv);
}
