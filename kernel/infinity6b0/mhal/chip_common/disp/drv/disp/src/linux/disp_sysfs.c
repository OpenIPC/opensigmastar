#include <linux/platform_device.h>
#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/device.h>
#include "../../inc/linux/drv_disp_os_header.h"
#include "../../../../../../include/common/mhal_common.h"
#include "../../../../../../include/disp/mhal_disp_datatype.h"
#include "../../../../hal/pub/hal_disp_st.h"
#include "../../../../hal/infinity6b0/pub/hal_disp.h"
#include "../../inc/drv_disp_ctx.h"
#include "../../../../../../include/disp/mhal_disp.h"
#include "cam_os_wrapper.h"
#include "../../../../hal/pub/hal_disp_if.h"
#include "../../inc/drv_disp_os.h"
#include "../../pub/drv_disp_if.h"
#include "../../../../hal/pub/disp_debug.h"
#include "cam_sysfs.h"
#include "../../inc/linux/disp_sysfs.h"

void DispDbgmgStore(DrvDispOsStrConfig_t *pstStringCfg);
int DispDbgmgShow(char *DstBuf);
void DispClkStore(DrvDispOsStrConfig_t *pstStringCfg);
int DispClkShow(char *DstBuf);
void DispPqStore(DrvDispOsStrConfig_t *pstStringCfg);
int DispPqShow(char *DstBuf);
void DispTurnDrvStore(DrvDispOsStrConfig_t *pstStringCfg);
int DispTurnDrvShow(char *DstBuf);
void _DispSysFsParsingCommand(char *str, DrvDispOsStrConfig_t *pstStrCfg);
ssize_t check_dispdbgmg_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
ssize_t check_dispdbgmg_show(struct device *dev, struct device_attribute *attr, char *buf);
ssize_t check_disppq_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
ssize_t check_disppq_show(struct device *dev, struct device_attribute *attr, char *buf);
ssize_t check_dispclk_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
ssize_t check_dispclk_show(struct device *dev, struct device_attribute *attr, char *buf);
ssize_t check_dispturndrv_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
ssize_t check_dispturndrv_show(struct device *dev, struct device_attribute *attr, char *buf);
void DrvDispSysfsInit(struct device *device);
#define _DISP_SYSFS_C_

#define HAL_DISP_CLK_NUM 1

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

long unsigned int u32DispDbgmgLevel;
unsigned char u8PtGenMode;

void DispDbgmgStore(DrvDispOsStrConfig_t *pstStringCfg)
{
    unsigned long local_c;

    if (0 < pstStringCfg->argc)
    {
        if (pstStringCfg->argc == 1)
        {
            _kstrtol(pstStringCfg->argv[0],0x10,&local_c);
            u32DispDbgmgLevel = local_c;
            MHAL_DISP_DbgLevel(&local_c);
            printk("DbgLevel:%08lx\n", local_c);
        }
        else
        {
            CamOsPrintf("\x1b[1;32mdbgg [level] \n\x1b[m");
            CamOsPrintf("\x1b[1;32mDRV:       0x00000001 \n\x1b[m");
            CamOsPrintf("\x1b[1;32mHAL:       0x00000002 \n\x1b[m");
            CamOsPrintf("\x1b[1;32mIO:        0x00000004 \n\x1b[m");
            CamOsPrintf("\x1b[1;32mCTX:       0x00000008 \n\x1b[m");
            CamOsPrintf("\x1b[1;32mCOLOR:     0x00000010 \n\x1b[m");
            CamOsPrintf("\x1b[1;32mIRQ:       0x00000020 \n\x1b[m");
            CamOsPrintf("\x1b[1;32mIRQ:       0x00000040 \n\x1b[m");
            CamOsPrintf("\x1b[1;32mInter IRQ: 0x00000080 \n\x1b[m");
            CamOsPrintf("\x1b[1;32mCLK:       0x00000100 \n\x1b[m");
        }
    }
}

int DispDbgmgShow(char *DstBuf)
{
    u8 uVar2;
    void *p0;
    int iVar3;
    void *local_43c;
    HalDispDbgmgConfig_t stDbgmgCfg;
    HalDispQueryConfig_t stQueryCfg;
    char tmpstr[1024];

    p0 = DrvDispOsMemAlloc(0xc00);
    if (p0 == NULL)
    {
        iVar3 = -1;
    }
    else
    {
        sprintf(tmpstr,"dbglevle: %08x \n",u32DispDbgmgLevel);
        strcat(p0,tmpstr);
        MHAL_DISP_DeviceGetInstance(0,&local_43c);
        if (local_43c != NULL)
        {
            __memzero(&stQueryCfg,0x14);
            __memzero(&stDbgmgCfg,8);
            stQueryCfg.stInCfg.enQueryType = E_HAL_DISP_QUERY_DBGMG_GET;
            stQueryCfg.stInCfg.u32CfgSize = 8;
            stDbgmgCfg.pData = p0;
            stQueryCfg.stInCfg.pInCfg = &stDbgmgCfg;
            uVar2 = HalDispIfQuery(local_43c,&stQueryCfg);
            if ((uVar2 != 0) && (stQueryCfg.stOutCfg.pSetFunc != NULL))
            {
                (*stQueryCfg.stOutCfg.pSetFunc)(local_43c,stQueryCfg.stInCfg.pInCfg);
            }
        }
        iVar3 = sprintf(DstBuf,"%s",p0);
        DrvDispOsMemRelease(p0);
    }
    if (0)
    {
    }
    return iVar3;
}

void DispClkStore(DrvDispOsStrConfig_t *pstStringCfg)
{
    u8 *puVar4;
    u32 uVar5;
    u32 *puVar6;
    u32 *puVar7;
    u8 *p0;
    char *pcVar8;
    u8 abClkEn;
    long local_44;
    unsigned long local_40;
    unsigned long au32ClkRate;
    DrvDispCtxConfig_t stDispCtx;
    char au8ClkName[1][20] = {"mop"};

    local_44 = 0;
    local_40 = 0;
    abClkEn = 1;
    au32ClkRate = 320000000;
    if (0 < pstStringCfg->argc)
    {
        if (pstStringCfg->argc != 3)
        {
            CamOsPrintf("\x1b[1;32m----------------- CLK TREE -----------------\n\x1b[m");
            CamOsPrintf("\x1b[1;32mclktree [EN] [mop] [hdmi] [dac] [dsip432] [disp216]\n\x1b[m");
            CamOsPrintf("\x1b[1;32m--------------- DRV UPDATE ----------\n\x1b[m");
            CamOsPrintf("\x1b[1;32m[Clk Type] [En] [ClkRate] \n\x1b[m");
            CamOsPrintf("\x1b[1;32mClk Tyep: mop, hdmi, dac disp432, disp216 \n\x1b[m");
        }
        else
        {
            p0 = pstStringCfg->argv[0];
            _kstrtol(pstStringCfg->argv[1],10,&local_44);
            _kstrtol(pstStringCfg->argv[2],10,&local_40);
            au32ClkRate = local_40;
            if (strcmp(p0,"clktree") == 0)
            {
                if (local_44 != 0)
                {
                    if (DrvDispOsSetClkOn(&au32ClkRate,1))
                        return;
                    uVar5 = 0xd8;
                    puVar4 = "\033[1;31m%s %d, Set Clk On Fail\n\033[m";
                }
                else
                {
                    if (DrvDispOsSetClkOff())
                        return;
                    uVar5 = 0xdf;
                    puVar4 = "\033[1;31m%s %d, Set Clk Off Fail\n\033[m";
                }
            }
            else if (DrvDispIfGetClk(&stDispCtx,&abClkEn,&au32ClkRate,1) == 0)
            {
                uVar5 = 0xe8;
                puVar4 = "\x1b[1;31m%s %d, Get Clk Fail\n\x1b[m";
            }
            else
            {
                if (strcmp(p0,au8ClkName[0]) != 0)
                {
                    CamOsPrintf("\x1b[1;31m%s %d, ClkName (%s) is not correct\n\x1b[m", __FUNCTION__, 0xfc, p0);
                    return;
                }
                abClkEn = local_44;
                au32ClkRate = local_40;
                if (DrvDispIfSetClk(&stDispCtx,&abClkEn,&au32ClkRate,1) != 0)
                    return;
                uVar5 = 0xf4;
                puVar4 = "\x1b[1;31m%s %d, Set Clk Fail\n\x1b[m";
            }
            CamOsPrintf(puVar4,__FUNCTION__,uVar5);
        }
    }
}

int DispClkShow(char *DstBuf)
{
    void *p0;
    int iVar2;
    u32 *puVar4;
    u32 *puVar5;
    char *pcVar6;
    u8 abEn;
    unsigned long au32ClkRate;
    DrvDispCtxConfig_t stDispCtx;
    char aClkName[1][20] = {"mop"};
    char tmpstr[1024];

    p0 = DrvDispOsMemAlloc(0xc00);
    if (p0 == NULL)
        return -1;
    if (DrvDispIfGetClk(&stDispCtx,&abEn,&au32ClkRate,1) == 0)
        CamOsPrintf("\x1b[1;31m%s %d, Get Clk Fail\n\x1b[m", __FUNCTION__, 0x111);
    sprintf(tmpstr, "CLK_%-15s: En:%d, ClkRate:%ld \n", aClkName, abEn, au32ClkRate);
    strcat(p0,tmpstr);
    iVar2 = sprintf(DstBuf, "%s", p0);
    DrvDispOsMemRelease(p0);
    return iVar2;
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

ssize_t check_dispdbgmg_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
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

ssize_t check_disppq_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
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

ssize_t check_dispclk_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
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

ssize_t check_dispturndrv_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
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
