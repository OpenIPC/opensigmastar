#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/device.h>
#include <linux/string.h>
#include <linux/fcntl.h>
#include "cam_os_wrapper.h"
#include "../../../hal/common/pub/hal_ldc_def_all.h"
#include "../../pub/drv_ldc.h"
#include "../../../hal/infinity6e/pub/hal_ldc.h"
#include "cam_sysfs.h"
#include "cam_fs_wrapper.h"

extern uint32 m_u32LdcReTrigCnt[640];
extern void *m_pvLdcDevHandle;

void DRV_LDC_ModulePreSetClkRate(uint32 u32ClockRate);

typedef struct
{
    uint32 argc;
    char *argv[20];
} DrvLdcOsStringConfig_t;

static uint32 _DrvLdcOsSplit(char **arr, char *str, char *del);
void DrvLdcOsSplitString(char *str, DrvLdcOsStringConfig_t *pstStrCfg);
void DrvLdcOsStrToL(char *str, uint16 u16Base, uint32 *pu32Value);
static ssize_t check_clk_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t check_clk_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t check_wrok_clk_div_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t check_wrok_clk_div_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t check_idle_clk_div_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t check_idle_clk_div_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t check_inst_table_info_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t check_inst_table_info_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t check_inst_statistic_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t check_inst_statistic_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t check_retrig_statistic_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t check_retrig_statistic_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t check_dump_sram_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t check_dump_sram_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t check_dump_dbg_bus_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t check_dump_dbg_bus_show(struct device *dev, struct device_attribute *attr, char *buf);
void DRV_LDC_Init_Sysfs(void *pvDevice);

#define LDC_SYSFS_ARGV_MAX      20
#define LDC_SRAM_DUMP_FILE      "/mnt/sram_dump"
#define LDC_SRAM_DUMP_IDX_NUM   336
#define LDC_SRAM_DUMP_SEL_MAX   3

static uint32 m_u32LdcWorkClockDiv = 0;
static uint32 m_u32LdcIdleClockDiv = 0;
module_param(m_u32LdcWorkClockDiv, int, 0644);
module_param(m_u32LdcIdleClockDiv, int, 0644);

static uint32 m_u32LdcDebugInst;

static uint32 _DrvLdcOsSplit(char **arr, char *str, char *del)
{
    char *cur = str;
    char *token = NULL;
    uint32 cnt = 0;

    token = strsep(&cur, del);
    while (token)
    {
        arr[cnt] = token;
        token = strsep(&cur, del);
        cnt++;
    }

    return cnt;
}

void DrvLdcOsSplitString(char *str, DrvLdcOsStringConfig_t *pstStrCfg)
{
    char del[] = " ";
    uint32 len;

    pstStrCfg->argc = _DrvLdcOsSplit(pstStrCfg->argv, str, del);

    if (pstStrCfg->argc)
    {
        len = strlen(pstStrCfg->argv[pstStrCfg->argc - 1]);
        if (len)
            pstStrCfg->argv[pstStrCfg->argc - 1][len - 1] = '\0';
    }
}

void DrvLdcOsStrToL(char *str, uint16 u16Base, uint32 *pu32Value)
{
    if (pu32Value)
    {
        *pu32Value = CamOsStrtol(str, NULL, u16Base);
    }
}

static ssize_t check_clk_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        uint32 u32ClkRate = 0;
        DrvLdcOsStringConfig_t stStrCfg;

        DrvLdcOsSplitString((char *)buf, &stStrCfg);

        DrvLdcOsStrToL(stStrCfg.argv[0], 10, &u32ClkRate);

        if (u32ClkRate)
        {
            DRV_LDC_DevClkSetByRate(u32ClkRate, 1);
        }
        else
        {
            DRV_LDC_DevCloseClk(1);
        }

        return n;
    }

    return 0;
}

static ssize_t check_clk_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    str += CamOsSnprintf(str, end - str, "Current LDC clock [%d] Hz, Enable [%d]\n", DRV_LDC_DevClkGetRate(), DRV_LDC_DevClkGetEnable());

    return (str - buf);
}

static DEVICE_ATTR(clk, 0644, check_clk_show, check_clk_store);

static ssize_t check_wrok_clk_div_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        uint32 u32ClkDiv = 0;
        DrvLdcOsStringConfig_t stStrCfg;

        DrvLdcOsSplitString((char *)buf, &stStrCfg);

        DrvLdcOsStrToL(stStrCfg.argv[0], 10, &u32ClkDiv);

        m_u32LdcWorkClockDiv = u32ClkDiv;

        HAL_LDC_ShowAllClockDiv();
        HAL_LDC_SetWorkingClockDiv(u32ClkDiv);

        return n;
    }

    return 0;
}

static ssize_t check_wrok_clk_div_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    str += CamOsSnprintf(str, end - str, "LDC work clock div [%d]\n", m_u32LdcWorkClockDiv);

    return (str - buf);
}

static DEVICE_ATTR(work_clk_div, 0644, check_wrok_clk_div_show, check_wrok_clk_div_store);

static ssize_t check_idle_clk_div_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        uint32 u32ClkDiv = 0;
        DrvLdcOsStringConfig_t stStrCfg;

        DrvLdcOsSplitString((char *)buf, &stStrCfg);

        DrvLdcOsStrToL(stStrCfg.argv[0], 10, &u32ClkDiv);

        m_u32LdcIdleClockDiv = u32ClkDiv;

        HAL_LDC_ShowAllClockDiv();
        HAL_LDC_SetIdleClockDiv(u32ClkDiv);

        return n;
    }

    return 0;
}

static ssize_t check_idle_clk_div_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    str += CamOsSnprintf(str, end - str, "LDC idle clock div [%d]\n", m_u32LdcIdleClockDiv);

    return (str - buf);
}

static DEVICE_ATTR(idle_clk_div, 0644, check_idle_clk_div_show, check_idle_clk_div_store);

static ssize_t check_inst_table_info_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        uint32 u32InstId = 0;
        DrvLdcOsStringConfig_t stStrCfg;

        DrvLdcOsSplitString((char *)buf, &stStrCfg);

        DrvLdcOsStrToL(stStrCfg.argv[0], 10, &u32InstId);

        m_u32LdcDebugInst = u32InstId;

        return n;
    }

    return 0;
}

static ssize_t check_inst_table_info_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;
    LdcDev_t *pstDev = (LdcDev_t *)m_pvLdcDevHandle;
    LdcInst_t *pstInst;

    if (pstDev == NULL)
    {
        return 0;
    }

    pstInst = pstDev->pstInsts[m_u32LdcDebugInst];

    str += CamOsSnprintf(str, end - str, "Inst Table Info\n");
    str += CamOsSnprintf(str, end - str, "==============\n");
    str += CamOsSnprintf(str, end - str, "InFmt  (0:NV12, 1:I420)                       [%d]\n", pstInst->stTblInfo.u32InputFmt);
    str += CamOsSnprintf(str, end - str, "FbMode (0:2048, 1:1024, 2:512, 3:256, 4:128)  [%d]\n", pstInst->stTblInfo.u32FbWidthMode);
    str += CamOsSnprintf(str, end - str, "MaskEn     [%d]\n", pstInst->stTblInfo.bMaskTblEn);
    str += CamOsSnprintf(str, end - str, "OutFmt (0:NV12, 1:I420, 2:422Pack, 3:422Semi, 4:422Planar, 5:ARGB8888, 6:BGRA8888) [%d]\n", pstInst->stTblInfo.u32WdmaOutFmt);
    str += CamOsSnprintf(str, end - str, "HMirrorEn  [%d]\n", pstInst->stTblInfo.u32HMirrorEn);
    str += CamOsSnprintf(str, end - str, "VFlipEn    [%d]\n", pstInst->stTblInfo.u32VFlipEn);

    return (str - buf);
}

static DEVICE_ATTR(inst_table_info, 0644, check_inst_table_info_show, check_inst_table_info_store);

static ssize_t check_inst_statistic_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        uint32 u32InstId = 0;
        DrvLdcOsStringConfig_t stStrCfg;

        DrvLdcOsSplitString((char *)buf, &stStrCfg);

        DrvLdcOsStrToL(stStrCfg.argv[0], 10, &u32InstId);

        m_u32LdcDebugInst = u32InstId;

        return n;
    }

    return 0;
}

static ssize_t check_inst_statistic_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;
    LdcDev_t *pstDev = (LdcDev_t *)m_pvLdcDevHandle;
    LdcInst_t *pstInst;

    if (pstDev == NULL)
    {
        return 0;
    }

    pstInst = pstDev->pstInsts[m_u32LdcDebugInst];

    str += CamOsSnprintf(str, end - str, "Inst Statistic\n");
    str += CamOsSnprintf(str, end - str, "==================\n");
    str += CamOsSnprintf(str, end - str, "Index         [%d]\n", pstInst->iInstIdx);
    str += CamOsSnprintf(str, end - str, "State         [%d]\n", pstInst->iState);
    str += CamOsSnprintf(str, end - str, "CmdLen        [%d]\n", pstInst->u32CurCmdLen);
    str += CamOsSnprintf(str, end - str, "CurViewBlkCnt [%d]\n", pstInst->u32CurViewBlockCnt);
    str += CamOsSnprintf(str, end - str, "TotalBlkCnt   [%d]\n", pstInst->u32TotalBlockCnt);
    str += CamOsSnprintf(str, end - str, "PreMiFrmInCnt [%d]\n", pstInst->u32PreMiFrmInCnt);
    str += CamOsSnprintf(str, end - str, "FrmInCnt      [%d]\n", pstInst->u32FrmInCnt);
    str += CamOsSnprintf(str, end - str, "FrmDoneCnt    [%d]\n", pstInst->u32FrmDoneCnt);
    str += CamOsSnprintf(str, end - str, "BlkDoneCnt    [%d]\n", pstInst->u32BlkDoneCnt);
    str += CamOsSnprintf(str, end - str, "BlkErrCnt     [%d]\n", pstInst->u32BlkErrCnt);
    str += CamOsSnprintf(str, end - str, "IsrDoneCnt    [%d]\n", pstInst->u32IsrDoneCnt);
    str += CamOsSnprintf(str, end - str, "IsrErrCnt     [%d]\n", pstInst->u32IsrErrCnt);
    str += CamOsSnprintf(str, end - str, "BlkFence      [%d]\n", pstInst->u32BlkFence);

    return (str - buf);
}

static DEVICE_ATTR(inst_statistic, 0644, check_inst_statistic_show, check_inst_statistic_store);

static ssize_t check_retrig_statistic_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        return n;
    }

    return 0;
}

static ssize_t check_retrig_statistic_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    int i;
    char *str = buf;
    char *end = buf + PAGE_SIZE;

    str += CamOsSnprintf(str, end - str, "Re-Trigger Statistic\n");
    str += CamOsSnprintf(str, end - str, "====================\n");

    for (i = 0; i < 640; i++)
    {
        if (m_u32LdcReTrigCnt[i])
        {
            str += CamOsSnprintf(str, end - str, "Blk [%d] Cnt [%d]\n", i, m_u32LdcReTrigCnt[i]);
        }
    }

    return (str - buf);
}

static DEVICE_ATTR(retrig_statistic, 0644, check_retrig_statistic_show, check_retrig_statistic_store);

static ssize_t check_dump_sram_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        return n;
    }

    return 0;
}

static ssize_t check_dump_sram_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    u32 uVar1;
    uint32 u32SramIdx;
    uint32 u32SramSel;
    bool bVar2;
    uint16 local_44;
    uint16 local_42;
    void *local_40;
    char temp_str[32];

    u32SramIdx = 0;
    local_44 = 0;
    local_42 = 0;
    local_40 = NULL;
    uVar1 = CamFsOpen(&local_40,"/mnt/sram_dump",0x41,0x1a4);
    if (uVar1 != 0xffffffff)
    {
        HAL_LDC_GetBlockFence(&local_44,&local_42);
        CamOsSnprintf(temp_str,0x20,"Dump Block Idx [%d][%d]\r\n",local_44,local_42);
        uVar1 = strlen(temp_str);
        CamFsWrite(local_40,temp_str,uVar1);
        CamOsSnprintf(temp_str,0x20,"=========================\r\n");
        uVar1 = strlen(temp_str);
        CamFsWrite(local_40,temp_str,uVar1);
        CamOsSnprintf(temp_str,0x20,"Selec\tIndex\tData0\tData1\r\n");
        uVar1 = strlen(temp_str);
        CamFsWrite(local_40,temp_str,uVar1);
        do
        {
            u32SramSel = 3;
            do
            {
                HAL_LDC_DumpSram(u32SramSel,u32SramIdx,0x20,&local_44,&local_42);
                CamOsSnprintf(temp_str,0x20,"[%04d]\t[%04d]\t[%04x]\t[%04x]\r\n",u32SramSel,u32SramIdx, local_44,local_42);
                uVar1 = strlen(temp_str);
                CamFsWrite(local_40,temp_str,uVar1);
                bVar2 = u32SramSel != 0;
                u32SramSel = u32SramSel - 1;
            } while (bVar2);
            u32SramIdx = u32SramIdx + 1;
        } while (u32SramIdx != 0x150);
        CamFsClose(local_40);
    }
    return 0;
}

static DEVICE_ATTR(dump_sram, 0644, check_dump_sram_show, check_dump_sram_store);

static ssize_t check_dump_dbg_bus_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        return n;
    }

    return 0;
}

static ssize_t check_dump_dbg_bus_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;
    uint16 u16Data0 = 0, u16Data1 = 0, u16Data2 = 0, u16Data3 = 0;

    str += CamOsSnprintf(str, end - str, "Dump Debug Bus\n");

    HAL_LDC_ProbeDebugBus(&u16Data0, &u16Data1, &u16Data2, &u16Data3);

    str += CamOsSnprintf(str, end - str, "Data [%x][%x][%x][%x]\n", u16Data0, u16Data1, u16Data2, u16Data3);

    return (str - buf);
}

static DEVICE_ATTR(dump_dbg_bus, 0644, check_dump_dbg_bus_show, check_dump_dbg_bus_store);

void DRV_LDC_Init_Sysfs(void *pvDevice)
{
    CamDeviceCreateFile(pvDevice, &dev_attr_clk);
    CamDeviceCreateFile(pvDevice, &dev_attr_work_clk_div);
    CamDeviceCreateFile(pvDevice, &dev_attr_idle_clk_div);
    CamDeviceCreateFile(pvDevice, &dev_attr_inst_table_info);
    CamDeviceCreateFile(pvDevice, &dev_attr_inst_statistic);
    CamDeviceCreateFile(pvDevice, &dev_attr_retrig_statistic);
    CamDeviceCreateFile(pvDevice, &dev_attr_dump_sram);
    CamDeviceCreateFile(pvDevice, &dev_attr_dump_dbg_bus);
}
