#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/string.h>
#include "cam_sysfs.h"
#include "drv_jpe_module.h"
#include "drv_venc_sys.h"
#include "mhve_def.h"

unsigned int clk_gating = 1;
module_param(clk_gating, uint, 0644);

int ven_reg_log_on;
int ven_mem_allc_release_cnt;

ven_tag_entry ven_log_filters[VEN_LOG_TAG_MAX_NUM] = {
    {VEN_LOG_TAG_MHE_DEFAULT, "mhe", 1},
    {VEN_LOG_TAG_MHE_IOS, "ios5", 1},
    {VEN_LOG_TAG_MHE_OPS, "ops5", 1},
    {VEN_LOG_TAG_MHE_CTX, "ctx5", 1},
    {VEN_LOG_TAG_MHE_RQC, "rqc5", 1},
    {VEN_LOG_TAG_MHE_PMBR, "pmbr5", 1},
    {VEN_LOG_TAG_MHE_HAL, "hal5", 1},
    {VEN_LOG_TAG_MHE_ENC, "enc5", 1},
    {VEN_LOG_TAG_MFE_DEFAULT, "mfe", 1},
    {VEN_LOG_TAG_MFE_IOS, "ios4", 1},
    {VEN_LOG_TAG_MFE_OPS, "ops4", 1},
    {VEN_LOG_TAG_MFE_CTX, "ctx4", 1},
    {VEN_LOG_TAG_MFE_RQC, "rqc4", 1},
    {VEN_LOG_TAG_MFE_PMBR, "pmbr4", 1},
    {VEN_LOG_TAG_MFE_HAL, "hal4", 1},
    {VEN_LOG_TAG_MFE_ENC, "enc4", 1},
    {VEN_LOG_TAG_SYS, "sys", 1},
    {VEN_LOG_TAG_JPE, "jpeg", 1},
};

bool mhal_mode;

static int codec_probe(struct platform_device *pdev)
{
    int err;

    if (strstr(pdev->name, "jpe"))
    {
        err = jpe_probe(pdev);
    }
    else
    {
        CamOsPrintf("unknow hardware device\n");
        err = -EINVAL;
    }

    return err;
}

static int codec_remove(struct platform_device *pdev)
{
    int err;

    if (strstr(pdev->name, "jpe"))
    {
        err = jpe_remove(pdev);
    }
    else
    {
        CamOsPrintf("unknow hardware device\n");
        err = -EINVAL;
    }

    return err;
}

static const struct of_device_id codec_match_table[] = {
    {.compatible = "sstar,cedric-jpe"},
    {},
};

struct platform_driver venc_drv = {
    .probe = codec_probe,
    .remove = codec_remove,
    .driver = {
        .name = "venc",
        .of_match_table = codec_match_table,
    },
};

int drv_venc_init(void)
{
    mhal_mode = 1;
    CamPlatformDriverRegister(&venc_drv);

    return 0;
}

void drv_venc_exit(void)
{
    CamPlatformDriverUnregister(&venc_drv);
    mhal_mode = 0;
}

EXPORT_SYMBOL(drv_venc_init);
EXPORT_SYMBOL(drv_venc_exit);
