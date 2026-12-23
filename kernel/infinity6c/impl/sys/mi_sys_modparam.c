#include "mi_sys_modparam.h"
#include "mi_sys_datatype.h"
#include <linux/kernel.h>
#include <linux/moduleparam.h>

void MI_SYS_ModParam_Init(void);

static int entrySize;
module_param(entrySize, int, 0644);
MODULE_PARM_DESC(entrySize, "hw_mmu entry size");

static bool bEnableMmu = true;
module_param(bEnableMmu, bool, 0644);
MODULE_PARM_DESC(bEnableMmu, "enable/disable multi step scaling func");

int cmdQBufSize = 400;
module_param(cmdQBufSize, int, 0644);
MODULE_PARM_DESC(cmdQBufSize, "allocate cmdq buffer size");

bool bEnableCmdqReset = false;
module_param(bEnableCmdqReset, bool, 0644);
MODULE_PARM_DESC(bEnableCmdqReset, "enable/disable cmdq reset");

bool g_bEnableMiuProtect = true;
module_param(g_bEnableMiuProtect, bool, 0644);
MODULE_PARM_DESC(g_bEnableMiuProtect, "enable/disable cmdq reset");

MI_SYS_ModParam_t gstMiSysModParam = {
    .bEnableMmu          = true,
    .entrySize           = 0,
    .debugMmu            = false,
    .gMmuStartPfn        = 0,
    .config_ini_path     = "/misc/config.ini",
    .cmdQBufSize         = 400,
    .bEnableCmdqReset    = false,
    .mmu_vpa_length      = "0x0",
    .default_config_path = "ABABABABABABABABABAB",
    .g_bEnableMiuProtect = true,
    .g_memAllocAlignSize = 64,
};

void MI_SYS_ModParam_Init(void)
{
    gstMiSysModParam.bEnableMmu          = bEnableMmu;
    gstMiSysModParam.entrySize           = entrySize;
    gstMiSysModParam.cmdQBufSize         = cmdQBufSize;
    gstMiSysModParam.bEnableCmdqReset    = bEnableCmdqReset;
    gstMiSysModParam.g_bEnableMiuProtect = g_bEnableMiuProtect;
}
