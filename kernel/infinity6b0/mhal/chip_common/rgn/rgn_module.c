#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/init.h>
#include "hal/infinity6b0/inc/rgn_capdef.h"

static int rgn_init(void);
static void rgn_exit(void);

module_param(geGopOsdFlag, ulong, 0644);

static int rgn_init(void)
{
    return 0;
}

static void rgn_exit(void)
{
}

module_init(rgn_init);
module_exit(rgn_exit);
