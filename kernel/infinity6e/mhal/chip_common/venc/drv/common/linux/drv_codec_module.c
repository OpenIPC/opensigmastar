#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/init.h>
#include <linux/of.h>
#include <linux/platform_device.h>
#include <linux/string.h>
#include "cam_os_wrapper.h"
#include "../inc/drv_venc_sys.h"
#include "../../../hal/i6e/common/inc/mhve_def.h"
#include "../../pub/mhal_venc.h"
#include "../inc/drv_codec_module.h"
#include "../../../hal/i6e/jpe/sstar_v2/inc/jpe_enc_rc.h"
#include "../inc/drv_venc_module.h"
#include "../../../hal/i6e/fwVPU_if.h"
#include "../../sstar_v2/vdi/vdi.h"
#include "../../sstar_v2/vpuapi/vpuapi.h"
#include "../../../hal/i6e/mhve_ios.h"
#include "../../sstar_v2/inc/drv_venc_wrapper.h"
#include "../../jpe/common/inc/drv_jpe_module.h"
#include "../../../../../include/common/mhal_common.h"
#include "../inc/drv_venc_clk.h"
#include "cam_sysfs.h"

#define VEN_LOG_LEVEL ven_log_filters[ven_log_tag].log_level
#define VEN_LOG_TAG   ven_log_filters[ven_log_tag].tag_str

#define VEN_ERR(fmt, args...)                                     \
    do                                                            \
    {                                                             \
        if (VEN_LOG_LEVEL >= 0)                                   \
            CamOsPrintf("[ven-e][%s] " fmt, VEN_LOG_TAG, ##args); \
    } while (0)

#define VEN_WRN(fmt, args...)                                     \
    do                                                            \
    {                                                             \
        if (VEN_LOG_LEVEL > 0)                                    \
            CamOsPrintf("[ven-w][%s] " fmt, VEN_LOG_TAG, ##args); \
    } while (0)

#define VEN_KMSG(fmt, args...)                                         \
    do                                                                 \
    {                                                                  \
        if (VEN_LOG_LEVEL > 1)                                         \
            CamOsPrintf("[ven-w][%s] " fmt, VEN_LOG_TAG, ##args);      \
        else if (VEN_LOG_LEVEL == 1)                                   \
            CamOsPrintf("\0017[ven-k][%s] " fmt, VEN_LOG_TAG, ##args); \
    } while (0)

#define VEN_DBG(fmt, args...)                                     \
    do                                                            \
    {                                                             \
        if (VEN_LOG_LEVEL > 3)                                    \
            CamOsPrintf("[ven-d][%s] " fmt, VEN_LOG_TAG, ##args); \
    } while (0)

#define VEN_ASSERT(cond, line, msg)                                     \
    do                                                                  \
    {                                                                   \
        if (!(cond))                                                    \
            VEN_ERR("[%s %d] assert !!:%s\n", __FUNCTION__, line, msg); \
    } while (0)

static int codec_probe(struct platform_device *pdev);
static int codec_remove(struct platform_device *pdev);
int drv_venc_init(void);
void drv_venc_exit(void);

volatile unsigned int imi_commom_addr_used;

volatile unsigned int imi_commom_addr_priority;

int ven_reg_log_on;

unsigned char u8ForceOneChannel = 255;

unsigned int clk_gating = 1;

module_param(clk_gating, uint, 0644);

int ven_mem_allc_release_cnt;
ven_tag_entry ven_log_filters[17] = {
    {VEN_LOG_TAG_MHE_DEFAULT, "mhe", 1},
    {VEN_LOG_TAG_MFE_DEFAULT, "mfe", 1},
    {VEN_LOG_TAG_SYS, "sys", 1},
    {VEN_LOG_TAG_JPE_DEFAULT, "jpeg", 1},
    {VEN_LOG_TAG_JPE, "jpeg", 1},
    {VEN_LOG_TAG_JPE_IOS, "jios", 1},
    {VEN_LOG_TAG_JPE_OPS, "jops", 1},
    {VEN_LOG_TAG_JPE_DEV, "jdev", 1},
    {VEN_LOG_TAG_JPE_CTX, "jctx", 1},
    {VEN_LOG_TAG_JPE_ENC, "jenc", 1},
    {VEN_LOG_TAG_WRAPPER, "wrap", 1},
    {VEN_LOG_TAG_VPUAPI, "dbg", 1},
    {VEN_LOG_TAG_VPUAPI, "vapi", 1},
    {VEN_LOG_TAG_VPUFUN, "vfun", 1},
    {VEN_LOG_TAG_WAVE5, "waves", 1},
    {VEN_LOG_TAG_PRODUCT, "prod", 1},
    {VEN_LOG_TAG_VDI, "vdi", 1},
};

bool mhal_mode;

static int codec_probe(struct platform_device *pdev)
{
    int err;

    if (strstr(pdev->name, "jpe"))
    {
        err = jpe_probe(pdev);
    }
    else if (strstr(pdev->name, "venc"))
    {
        err = venc_probe(pdev);
    }
    else
    {
        CamOsPrintf("unknow hardware device\n");
        err = -EINVAL;
    }

    u8ForceOneChannel = 0;

    return err;
}

static int codec_remove(struct platform_device *pdev)
{
    int err;

    if (strstr(pdev->name, "jpe"))
    {
        err = jpe_remove(pdev);
        return err;
    }

    if (strstr(pdev->name, "venc"))
    {
        err = venc_remove(pdev);
        return err;
    }

    CamOsPrintf("unknow hardware device\n");

    return -EINVAL;
}

static const struct of_device_id codec_match_table[3] = {{"", "", "sstar,cedric-jpe"}, {"", "", "sstar,venc"}};

struct platform_driver venc_drv = {codec_probe, codec_remove, NULL, NULL, NULL, {"venc", NULL, NULL, NULL, 0, PROBE_DEFAULT_STRATEGY, codec_match_table}};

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
module_init(drv_venc_init);
module_exit(drv_venc_exit);
