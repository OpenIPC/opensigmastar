#include <linux/device.h>
#include <linux/kernel.h>
#include <linux/string.h>
#include "../../pub/drv_dis.h"
#include "cam_sysfs.h"

void _DisSysFsHelp(void)
{
    DIS_INFO("echo store 1 > dump_dbg_bus to start store debug message\n");
    DIS_INFO("echo print init 1 > dump_dbg_bus to print init parameter\n");
    DIS_INFO("echo print parm 1 > dump_dbg_bus to print all parameter\n");
    DIS_INFO("echo enable [1/0] > dump_dbg_bus to enable/disable DIS\n");
    DIS_INFO("echo offset [number] > dump_dbg_bus to modify the timing offset of gyro samples\n");
    DIS_INFO("echo scale [number1] [number2] > dump_dbg_bus to modify the scale factor of motion vectors X and Y\n");
    DIS_INFO("echo debug [1/0] > dump_dbg_bus to enable/disable dis debug\n");
    DIS_INFO("echo algo_debug [1/0] > dump_dbg_bus to enable/disable dis_algo debug\n");
}

int _DisSysFsSplit(char **argv, char *str, const char *delim)
{
    char *token;
    int cnt = 0;

    token = strsep(&str, delim);
    while (token != NULL)
    {
        argv[cnt++] = token;
        token = strsep(&str, delim);
    }

    return cnt;
}

void _DisSysFsParsingString(char *str, DisSysFsArg_t *arg)
{
    char delim[2] = " ";
    char *last;

    arg->argc = _DisSysFsSplit(arg->argv, str, delim);
    last = arg->argv[arg->argc - 1];
    last[strlen(last) - 1] = '\0';
}

void _DisSysFsLocalPrint(void)
{
    int i, j;

    for (i = 0; i < DIS_DEBUG_FRAME_NUM; i++)
    {
        DisGyroDebug_t *dbg = &dis_gyro_buff_debug[i];

        DIS_INFO("DIS DEBUG Frame[%d] user pts[%llu]us match id[%hu]\r\n", i, dbg->u64UserPts / 1000, dbg->u16MatchId);
        DIS_INFO(">>> Dis param <<<\n");
        DIS_INFO("Gyro Pts = %llu us\n", dbg->stParam.u64GyroPts / 1000);
        DIS_INFO("ShutterDuration = %lu\n", (unsigned long)dbg->stParam.u32ShutterDuration);
        DIS_INFO("FrameRate = %hu\n", dbg->stParam.u16FrameRate);
        DIS_INFO("InputWidth = %hu\n", dbg->stParam.u16InputWidth);
        DIS_INFO("InputHeight = %hu\n", dbg->stParam.u16InputHeight);
        DIS_INFO("OutputWidth = %hu\n", dbg->stParam.u16OutputWidth);
        DIS_INFO("OutputHeight = %hu\n", dbg->stParam.u16OutputHeight);
        DIS_INFO("OutputWidth = %hu\n", dbg->stParam.u16OutputWidth);
        DIS_INFO("MatrixOn = %hu\n", (u32)dbg->stParam.as32Matrix);
        for (j = 0; j < DIS_MATRIX_NUM; j++)
            DIS_INFO("%d\n", dbg->stParam.as32Matrix[j]);
    }
}

void _DisSysFsPrint(DisSysFsArg_t *arg)
{
    if (strcmp(arg->argv[1], "init") == 0)
        dis_debug_flag[0] = simple_strtol(arg->argv[2], NULL, 10);
    else if (strcmp(arg->argv[1], "parm") == 0)
        dis_debug_flag[1] = simple_strtol(arg->argv[2], NULL, 10);
    else
        _DisSysFsHelp();
}

void DisTestStore(DisSysFsArg_t *arg)
{
    char *cmd;

    if (arg->argc <= 1)
    {
        _DisSysFsHelp();
        return;
    }

    cmd = arg->argv[0];
    if (strcmp(cmd, "print") == 0)
    {
        _DisSysFsPrint(arg);
    }
    else if (strcmp(cmd, "store") == 0)
    {
        dis_debug_flag[2] = simple_strtol(arg->argv[1], NULL, 10);
    }
    else if (strcmp(cmd, "local") == 0)
    {
        _DisSysFsLocalPrint();
    }
    else if (strcmp(cmd, "offset") == 0)
    {
        extra_phase_offset = simple_strtol(arg->argv[1], NULL, 10);
        DIS_INFO("debug extra_phase_offset is %d\n", extra_phase_offset);
    }
    else if (strcmp(cmd, "scale") == 0)
    {
        int scale_x = simple_strtol(arg->argv[1], NULL, 10);
        int scale_y = simple_strtol(arg->argv[2], NULL, 10);

        DRV_DIS_ALGO_EIS_Param_Runtime_Update((u16)scale_x, (u16)scale_y);
        DIS_INFO("debug DRV_DIS_ALGO_EIS_Param_Runtime_Update num is %d %d\n", scale_x, scale_y);
    }
    else if (strcmp(cmd, "enable") == 0)
    {
        if (simple_strtol(arg->argv[1], NULL, 10) == 0)
        {
            G_eis_obj.rsc_enable = 0;
            G_eis_obj.eis_enable = 0;
            DIS_INFO("debug eis disable\n");
        }
        else
        {
            G_eis_obj.rsc_enable = 1;
            G_eis_obj.eis_enable = 1;
            DRV_DIS_ALGO_Var_Init();
            DIS_INFO("debug eis enable\n");
        }
    }
    else if (strcmp(cmd, "rsc_enable") == 0)
    {
        if ((u8)simple_strtol(arg->argv[1], NULL, 10))
        {
            G_eis_obj.rsc_enable = 1;
            DIS_INFO("debug rsc enable\n");
        }
        else
        {
            G_eis_obj.rsc_enable = 0;
            DIS_INFO("debug rsc disable\n");
        }
    }
    else if (strcmp(cmd, "debug") == 0)
    {
        if (simple_strtol(arg->argv[1], NULL, 10) == 0)
        {
            DIS_DBG_ENABLE = 0;
            DIS_INFO("disable dis log\n");
        }
        else
        {
            DIS_DBG_ENABLE = 1;
            DIS_INFO("enable dis log\n");
        }
    }
    else if (strcmp(cmd, "algo_debug") == 0)
    {
        if (simple_strtol(arg->argv[1], NULL, 10) == 0)
        {
            DIS_ALGO_DBG_ENABLE = 0;
            DIS_INFO("disable algo_debug log\n");
        }
        else
        {
            DIS_ALGO_DBG_ENABLE = 1;
            DIS_INFO("enable algo_debug log\n");
        }
    }
    else
    {
        _DisSysFsHelp();
    }
}

static ssize_t check_dump_dbg_bus_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t n)
{
    if (NULL != buf)
    {
        DisSysFsArg_t arg;

        _DisSysFsParsingString((char *)buf, &arg);
        DisTestStore(&arg);
        return n;
    }

    return 0;
}

static ssize_t check_dump_dbg_bus_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    char *str = buf;
    char *end = buf + PAGE_SIZE;
    u8 init_print = dis_debug_flag[0];
    u8 parm_print = dis_debug_flag[1];
    u8 store_parm = dis_debug_flag[2];

    str += CamOsSnprintf(str, end - str, "Dump Debug Flag\n");
    str += CamOsSnprintf(str, end - str, "init_print=[%hhu],parm_print=[%hhu], store_parm[%hhu]\n", init_print, parm_print, store_parm);

    return (str - buf);
}

static DEVICE_ATTR(dump_dbg_bus, 0644, check_dump_dbg_bus_show, check_dump_dbg_bus_store);

void DRV_DIS_Init_Sysfs(void *pvDevice)
{
    CamDeviceCreateFile(pvDevice, &dev_attr_dump_dbg_bus);
}
