#include <linux/kernel.h>
#include <linux/device.h>
#include <linux/fs.h>
#include "cam_sysfs.h"
#include "../../../../hal/common/inc/hal_scl_common_all.h"
#include "../../inc/linux/drv_scl_os.h"
#include "../../inc/scl_dbg.h"
#include "../../../../hal/common/inc/hal_scl_enum.h"
#include "../../inc/drv_scl_debug.h"
#include "cam_os_wrapper.h"

#define SCL_SYSFS_ARGV_SIZE   (sizeof(unsigned char *) * 320)
#define SCL_SYSFS_SRAM_SIZE   320

#define SCL_ERR(_fmt, _args...) CamOsPrintf(KERN_WARNING "\033[1;31m" _fmt "\033[m", ##_args)

void DrvSclIrqResetSclHistInts(void);

static ssize_t check_ptgen_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t check_ptgen_show(struct device *dev, struct device_attribute *attr, char *buf);
static inline ssize_t check_proc_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t check_proc_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t check_inst_show(struct device *dev, struct device_attribute *attr, char *buf);
static void _check_ints_store(const char *buf, unsigned int u32IsrType);
static ssize_t check_ints_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t check_ints_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t check_m2m_ints_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t check_m2m_ints_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t check_dip_ints_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t check_dip_ints_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t check_rot_ints_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t check_rot_ints_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t check_vif_ints_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t check_vif_ints_show(struct device *dev, struct device_attribute *attr, char *buf);
static inline ssize_t check_dbgmg_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t check_dbgmg_show(struct device *dev, struct device_attribute *attr, char *buf);
static inline ssize_t check_hvsp_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t check_hvsp_show(struct device *dev, struct device_attribute *attr, char *buf);
static inline ssize_t check_func_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t check_func_show(struct device *dev, struct device_attribute *attr, char *buf);
static inline ssize_t check_clk_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n);
static ssize_t check_clk_show(struct device *dev, struct device_attribute *attr, char *buf);
void DrvSclSysfsInit(void *device);

static ssize_t check_ptgen_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        DrvSclDebugSetPatgenEx((const unsigned char *)buf);
        return n;
    }
    return 0;
}

static ssize_t check_ptgen_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return CamOsSnprintf(buf, PAGE_SIZE,
                         "0:close\n1:all static\n2:all dynamic\n3:inst static\n4:inst dynamic\n5:all dynamic by sclself\n6:inst dynamic by sclself\n");
}

static DEVICE_ATTR(ptgen, 0644, check_ptgen_show, check_ptgen_store);

static inline ssize_t check_proc_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        unsigned int           u32Inst = 0;
        DrvSclOsStringConfig_t stStrCfg;
        unsigned char **       ppArgv;

        ppArgv = DrvSclOsMemalloc(SCL_SYSFS_ARGV_SIZE, 0);

        stStrCfg.argv = ppArgv;

        DrvSclOsSplitString((unsigned char *)buf, &stStrCfg);

        DrvSclOsStrToL(stStrCfg.argv[0], 10, &u32Inst);

        DrvSclDebugSetDbgInst(u32Inst);

        DrvSclOsMemFree(ppArgv);

        return n;
    }

    return 0;
}

static ssize_t check_proc_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return DrvSclDebugProcShow((unsigned char *)buf);
}

static DEVICE_ATTR(proc, 0644, check_proc_show, check_proc_store);

static ssize_t check_inst_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return DrvSclDebugInstStatisticShow((unsigned char *)buf);
}

static DEVICE_ATTR(inst, 0644, check_inst_show, check_proc_store);

static void _check_ints_store(const char *buf, unsigned int u32IsrType)
{
    unsigned int           u32Flag = 0;
    DrvSclOsStringConfig_t stStrCfg;
    unsigned char **       ppArgv;

    ppArgv = DrvSclOsMemalloc(SCL_SYSFS_ARGV_SIZE, 0);

    stStrCfg.argv = ppArgv;

    DrvSclOsSplitString((unsigned char *)buf, &stStrCfg);

    DrvSclDebugSetDbgIrqType(u32IsrType);

    DrvSclOsStrToL(stStrCfg.argv[0], 16, &u32Flag);

    if (u32Flag == 0)
    {
        DrvSclIrqResetSclHistInts();
    }

    DrvSclOsMemFree(ppArgv);
}

static ssize_t check_ints_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        unsigned int u32IsrType = E_HAL_SCL_IRQ_RT;

        _check_ints_store(buf, u32IsrType);
        return n;
    }

    return 0;
}

static ssize_t check_ints_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    DrvSclDebugSetDbgIrqType(E_HAL_SCL_IRQ_RT);
    return DrvSclDebugStatisticShow((unsigned char *)buf);
}

static DEVICE_ATTR(ints, 0644, check_ints_show, check_ints_store);

static ssize_t check_m2m_ints_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        unsigned int u32IsrType = E_HAL_SCL_IRQ_M2M;

        _check_ints_store(buf, u32IsrType);
        return n;
    }

    return 0;
}

static ssize_t check_m2m_ints_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    DrvSclDebugSetDbgIrqType(E_HAL_SCL_IRQ_M2M);
    return DrvSclDebugStatisticShow((unsigned char *)buf);
}

static DEVICE_ATTR(m2m_ints, 0644, check_m2m_ints_show, check_m2m_ints_store);

static ssize_t check_dip_ints_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        unsigned int u32IsrType = E_HAL_SCL_IRQ_DIP;

        _check_ints_store(buf, u32IsrType);
        return n;
    }

    return 0;
}

static ssize_t check_dip_ints_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    DrvSclDebugSetDbgIrqType(E_HAL_SCL_IRQ_DIP);
    return DrvSclDebugStatisticShow((unsigned char *)buf);
}

static DEVICE_ATTR(dip_ints, 0644, check_dip_ints_show, check_dip_ints_store);

static ssize_t check_rot_ints_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        unsigned int u32IsrType = E_HAL_SCL_IRQ_ROT;

        _check_ints_store(buf, u32IsrType);
        return n;
    }

    return 0;
}

static ssize_t check_rot_ints_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    DrvSclDebugSetDbgIrqType(E_HAL_SCL_IRQ_ROT);
    return DrvSclDebugStatisticShow((unsigned char *)buf);
}

static DEVICE_ATTR(rot_ints, 0644, check_rot_ints_show, check_rot_ints_store);

static ssize_t check_vif_ints_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        unsigned int u32IsrType = E_HAL_SCL_IRQ_VIF;

        _check_ints_store(buf, u32IsrType);
        return n;
    }

    return 0;
}

static ssize_t check_vif_ints_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    DrvSclDebugSetDbgIrqType(E_HAL_SCL_IRQ_VIF);
    return DrvSclDebugStatisticShow((unsigned char *)buf);
}

static DEVICE_ATTR(vif_ints, 0644, check_vif_ints_show, check_vif_ints_store);

static inline ssize_t check_dbgmg_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        unsigned int           u32level = 0;
        unsigned char *        ps8DbgType;
        DrvSclOsStringConfig_t stStrCfg;
        unsigned char **       ppArgv;

        ppArgv = DrvSclOsMemalloc(SCL_SYSFS_ARGV_SIZE, 0);

        stStrCfg.argv = ppArgv;

        DrvSclOsSplitString((unsigned char *)buf, &stStrCfg);

        ps8DbgType = stStrCfg.argv[0];
        DrvSclOsStrToL(stStrCfg.argv[1], 16, &u32level);

        DrvSclDebugSetMsgDbgLevel(ps8DbgType, u32level);

        DrvSclOsMemFree(ppArgv);

        return n;
    }

    return 0;
}

static ssize_t check_dbgmg_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return DrvSclDebugGetMsgDbgLevel((unsigned char *)buf);
}

static DEVICE_ATTR(dbgmg, 0644, check_dbgmg_show, check_dbgmg_store);

static inline ssize_t check_hvsp_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        DrvSclOsStringConfig_t stStrCfg;
        unsigned char **       ppArgv;

        ppArgv = DrvSclOsMemalloc(SCL_SYSFS_ARGV_SIZE, 0);

        stStrCfg.argv = ppArgv;

        DrvSclOsSplitString((unsigned char *)buf, &stStrCfg);

        if (stStrCfg.argc >= 4)
        {
            DrvSclOsStringConfig_t stSramStr;
            struct file *          pstReadFile;
            unsigned int           u32Value = 0;
            unsigned int           u32FileSize;
            unsigned int           i;
            unsigned char *        pBuf;
            unsigned char *        pHvspId;
            unsigned char *        pHvspMod;
            unsigned char *        pFileName;
            unsigned char *        pvbuf = NULL;
            unsigned char **       ppSramArgv;

            ppSramArgv = DrvSclOsMemalloc(SCL_SYSFS_ARGV_SIZE, 0);

            pHvspId = stStrCfg.argv[0];

            pHvspMod  = stStrCfg.argv[1];
            pFileName = stStrCfg.argv[2];

            stSramStr.argv = ppSramArgv;

            pstReadFile = DrvSclFsOpenFile(pFileName, O_RDONLY, 0);

            if (pstReadFile)
            {
                u32FileSize = DrvSclFsGetSize(pstReadFile);
                pBuf        = DrvSclOsMemalloc(u32FileSize + 1, 0);
                DrvSclFsReadFile(pstReadFile, pBuf, u32FileSize);
                DrvSclFsCloseFile(pstReadFile);
                pBuf[u32FileSize] = '\0';

                DrvSclOsSplitString(pBuf, &stSramStr);
                CamOsPrintf(KERN_DEBUG "[%s @ %d] VTable entry cnt [%d]\n", __FUNCTION__, 331, stSramStr.argc);
                DrvSclDebugGetHvspSramDataBuffer(pHvspMod, pHvspId, (void **)&pvbuf, 0);
                if (pvbuf)
                {
                    for (i = 0; i < SCL_SYSFS_SRAM_SIZE; i++)
                    {
                        if (DrvSclOsStrcmp(stSramStr.argv[i], (const unsigned char *)"") == 0)
                        {
                            CamOsPrintf(KERN_DEBUG "NULL pointer at [%d]\n", i);
                        }
                        else
                        {
                            DrvSclOsStrToL(stSramStr.argv[i], 16, &u32Value);
                            CamOsPrintf(KERN_DEBUG "[%s @ %d] Arg_%d [%s]\n", __FUNCTION__, 344, i, stSramStr.argv[i]);
                            pvbuf[i] = u32Value;
                            CamOsPrintf(KERN_DEBUG "[%s @ %d] VSRAM %s  [0x%x]\n", __FUNCTION__, 346, pHvspMod, pvbuf[i]);
                        }
                    }
                }
                else
                {
                    SCL_ERR("[%s] [%s @ %d] Allocate Buffer Fail [%s]\n", "DRV_SCL_SYSFS", __FUNCTION__, 351, pFileName);
                }
                DrvSclOsMemFree(pBuf);
            }
            else
            {
                SCL_ERR("[%s] [%s @ %d] Open File Fail [%s]\n", "DRV_SCL_SYSFS", __FUNCTION__, 358, pFileName);
            }

            pFileName   = stStrCfg.argv[3];
            pstReadFile = DrvSclFsOpenFile(pFileName, O_RDONLY, 0);

            if (pstReadFile)
            {
                u32FileSize = DrvSclFsGetSize(pstReadFile);
                pBuf        = DrvSclOsMemalloc(u32FileSize + 1, 0);
                DrvSclFsReadFile(pstReadFile, pBuf, u32FileSize);
                DrvSclFsCloseFile(pstReadFile);
                pBuf[u32FileSize] = '\0';

                DrvSclOsSplitString(pBuf, &stSramStr);
                CamOsPrintf(KERN_DEBUG "[%s @ %d] HTable entry cnt [%d]\n", __FUNCTION__, 373, stSramStr.argc);
                DrvSclDebugGetHvspSramDataBuffer(pHvspMod, pHvspId, (void **)&pvbuf, 1);
                if (pvbuf)
                {
                    for (i = 0; i < SCL_SYSFS_SRAM_SIZE; i++)
                    {
                        if (DrvSclOsStrcmp(stSramStr.argv[i], (const unsigned char *)"") == 0)
                        {
                            CamOsPrintf(KERN_DEBUG "NULL pointer at [%d]\n", i);
                        }
                        else
                        {
                            DrvSclOsStrToL(stSramStr.argv[i], 16, &u32Value);
                            CamOsPrintf(KERN_DEBUG "[%s @ %d] Arg_%d [%s]\n", __FUNCTION__, 386, i, stSramStr.argv[i]);
                            pvbuf[i] = u32Value;
                            CamOsPrintf(KERN_DEBUG "[%s @ %d] HSRAM %s  [0x%x]\n", __FUNCTION__, 388, pHvspMod, pvbuf[i]);
                        }
                    }
                }
                else
                {
                    SCL_ERR("[%s] [%s @ %d] Allocate Buffer Fail [%s]\n", "DRV_SCL_SYSFS", __FUNCTION__, 393, pFileName);
                }
                DrvSclOsMemFree(pBuf);
            }
            else
            {
                SCL_ERR("[%s] [%s @ %d] Open File Fail [%s]\n", "DRV_SCL_SYSFS", __FUNCTION__, 399, pFileName);
            }

            DrvSclDebugDumpHvspSramData(pHvspMod, pHvspId);

            DrvSclOsMemFree(ppSramArgv);
        }
        else
        {
            SCL_ERR("[%s] [%s @ %d] echo [hvspId] [up/down] [file_path_v] [file_path_h]\n", "DRV_SCL_SYSFS", __FUNCTION__, 407);
        }
        DrvSclOsMemFree(ppArgv);

        return n;
    }

    return 0;
}

static ssize_t check_hvsp_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return CamOsSnprintf(buf, PAGE_SIZE, "echo [hvspId] [up/down] [file_path_v] [file_path_h]\n");
}

static DEVICE_ATTR(hvsp, 0644, check_hvsp_show, check_hvsp_store);

static inline ssize_t check_func_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        unsigned int           bEnable = 0;
        unsigned char *        ps8FuncType;
        DrvSclOsStringConfig_t stStrCfg;
        unsigned char **       ppArgv;

        ppArgv = DrvSclOsMemalloc(SCL_SYSFS_ARGV_SIZE, 0);

        stStrCfg.argv = ppArgv;

        DrvSclOsSplitString((unsigned char *)buf, &stStrCfg);

        ps8FuncType = stStrCfg.argv[0];
        DrvSclOsStrToL(stStrCfg.argv[1], 10, &bEnable);

        DrvSclDebugFuncEnable(ps8FuncType, bEnable);

        DrvSclOsMemFree(ppArgv);

        return n;
    }

    return 0;
}

static ssize_t check_func_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return DrvSclDebugFuncShow((unsigned char *)buf);
}

static DEVICE_ATTR(func, 0644, check_func_show, check_func_store);

static inline ssize_t check_clk_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        unsigned int           u32ClkRate = 0;
        DrvSclOsStringConfig_t stStrCfg;
        unsigned char **       ppArgv;

        ppArgv = DrvSclOsMemalloc(SCL_SYSFS_ARGV_SIZE, 0);

        stStrCfg.argv = ppArgv;

        DrvSclOsSplitString((unsigned char *)buf, &stStrCfg);

        DrvSclOsStrToL(stStrCfg.argv[0], 10, &u32ClkRate);

        DrvSclDebugShowAllFclk1Clock();

        CamOsPrintf(KERN_DEBUG "[%s] Set clock [%d]\n", __FUNCTION__, u32ClkRate);

        if (u32ClkRate)
        {
            DrvSclOsSetFclk1(NULL, u32ClkRate);
            DrvSclModulePreSetClkRate(u32ClkRate);
        }
        else
        {
            DrvSclOsCloseFclk1(NULL);
        }

        DrvSclOsMemFree(ppArgv);

        return n;
    }

    return 0;
}

static ssize_t check_clk_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    return CamOsSnprintf(buf, PAGE_SIZE, "%u\n", DrvSclModuleGetClk());
}

static DEVICE_ATTR(clk, 0644, check_clk_show, check_clk_store);

void DrvSclSysfsInit(void *device)
{
    DrvSclDebugInit();
    CamDeviceCreateFile(device, &dev_attr_ptgen);
    CamDeviceCreateFile(device, &dev_attr_proc);
    CamDeviceCreateFile(device, &dev_attr_inst);
    CamDeviceCreateFile(device, &dev_attr_ints);
    CamDeviceCreateFile(device, &dev_attr_rot_ints);
    CamDeviceCreateFile(device, &dev_attr_dip_ints);
    CamDeviceCreateFile(device, &dev_attr_m2m_ints);
    CamDeviceCreateFile(device, &dev_attr_vif_ints);
    CamDeviceCreateFile(device, &dev_attr_dbgmg);
    CamDeviceCreateFile(device, &dev_attr_hvsp);
    CamDeviceCreateFile(device, &dev_attr_func);
    CamDeviceCreateFile(device, &dev_attr_clk);
}
