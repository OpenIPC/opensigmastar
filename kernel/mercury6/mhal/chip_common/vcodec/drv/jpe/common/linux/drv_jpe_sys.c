#include "../../../common/inc/drv_venc_sys.h"
#include "cam_os_wrapper.h"
#include "../../../../hal/m6/common/inc/mhve_def.h"
#include "../../../../hal/m6/jpe/sstar_v2/inc/hal_jpe_defs.h"
#include "../../../sstar_v2/inc/drv_codec40_common.h"
#include "../../../common/inc/drv_vcodec_common.h"
#include "../../../../hal/m6/jpe/sstar_v2/inc/hal_jpe_ios.h"
#include "../../../../hal/m6/jpe/sstar_v2/inc/jpe_rc_util.h"
#include "../../../../hal/m6/jpe/sstar_v2/inc/jpe_enc_rc.h"
#include "../../../../hal/m6/jpe/sstar_v2/inc/hal_jpe_ops.h"
#include "../../sstar_v2/inc/drv_jpe_ctx.h"
#include "../../sstar_v2/inc/drv_jpe_dev.h"
#include "../inc/drv_jpe_module.h"
#include "cam_clkgen.h"
#include "cam_sysfs.h"
#include <linux/kernel.h>
#include <linux/kobject.h>
#include <linux/sysfs.h>
#include <linux/clk.h>
#include <linux/clk-provider.h>
#include <linux/string.h>

#define VEN_ERR(fmt, args...)                                                              \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level >= 0)                                   \
            CamOsPrintf("[ven-e][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define VEN_WRN(fmt, args...)                                                              \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level > 0)                                    \
            CamOsPrintf("[ven-w][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define VEN_INFO(fmt, args...)                                                             \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level > 2)                                    \
            CamOsPrintf("[ven-i][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

#define VEN_DBG(fmt, args...)                                                              \
    do                                                                                     \
    {                                                                                      \
        if (ven_log_filters[ven_log_tag].log_level > 3)                                    \
            CamOsPrintf("[ven-d][%s] " fmt, ven_log_filters[ven_log_tag].tag_str, ##args); \
    } while (0)

extern unsigned int jpe_clock;
extern JpeDev_t *g_jpe_dev;

static ssize_t jpe_clock_get(struct kobject *kobj, struct kobj_attribute *kobj_attr, char *buf);
static ssize_t jpe_clock_set(struct kobject *kobj, struct kobj_attribute *kobj_attr, const char *buf, size_t count);
static ssize_t jpe_rc_attr_get(struct kobject *kobj, struct kobj_attribute *kobj_attr, char *buf);
static ssize_t jpe_rc_attr_set(struct kobject *kobj, struct kobj_attribute *kobj_attr, const char *buf, size_t count);
void jpe_sys_init(void *dev, const char *type);
void jpe_sys_deinit(void *dev, const char *type);

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE_DEFAULT;

static CamOsMutex_t jpe_sys_mutex;
static unsigned char jpe_user_count;

static ssize_t jpe_clock_get(struct kobject *kobj, struct kobj_attribute *kobj_attr, char *buf)
{
    int i;
    int rate;
    ssize_t ret = 0;
    venc_attribute *venc_attr = container_of(kobj_attr, venc_attribute, attr);
    JpeDev_t *pJpeDev = ((struct jpe_device *)venc_attr->dev)->pJpeDev;
    struct clk *clock = pJpeDev->pClock[0];
    struct clk *clk;
    struct clk_hw *clk_hw = __CamClkGetHw(clock);
    ssize_t byte_w;

    if (!venc_attr || !pJpeDev || !clock || !clk_hw)
    {
        return 0;
    }

    CamOsMutexLock(&pJpeDev->m_stream);

    for (i = 0;; i++)
    {
        char cur1_mark[8] = {0};
        struct clk_hw *parent = CamClkGetParentByIndex(clk_hw, i);
        if (!parent)
            break;
        clk = parent->clk;
        if (!clk)
            break;
        rate = CamClkGetRate(clk);
        if (rate > 1 && !vcodec_clock_special_source_disable(rate))
        {
            if (pJpeDev->nClockRate == rate || (pJpeDev->nClockRate == 0 && rate == jpe_clock))
                CamOsSnprintf(cur1_mark, sizeof(cur1_mark), " <--");

            byte_w = sprintf(buf, " %d%s\n", rate, cur1_mark);
            ret += byte_w;
            buf += byte_w;
        }
    }

    CamOsMutexUnlock(&pJpeDev->m_stream);

    return ret;
}

static ssize_t jpe_clock_set(struct kobject *kobj, struct kobj_attribute *kobj_attr, const char *buf, size_t count)
{
    venc_attribute *venc_attr = container_of(kobj_attr, venc_attribute, attr);
    JpeDev_t *pJpeDev = ((struct jpe_device *)venc_attr->dev)->pJpeDev;
    long rate;

    if (!kstrtol(buf, 10, &rate))
    {
        struct clk *clock = pJpeDev->pClock[0];
        struct clk *clk;

        CamOsMutexLock(&pJpeDev->m_stream);
        if (rate <= 0)
            rate = 1;

        {
            int i, best = 0, r;

            for (i = 0; i < 6; i++)
            {
                clk = CamClkGetParentByIndex(__CamClkGetHw(clock), i)->clk;
                if (!clk)
                    break;

                r = CamClkGetRate(clk);

                if (vcodec_clock_special_source_disable(r))
                    continue;

                VEN_DBG("clksource[%d] rate: %d\n", i, r);

                if (best < rate && r > best)
                    best = r;
                if (best > rate && r >= rate && r <= best)
                    best = r;
            }
            rate = best;
        }

        if (!CamClkSetRate(clock, rate))
        {
            pJpeDev->nClockRate = rate;
        }

        CamOsMutexUnlock(&pJpeDev->m_stream);
    }

    return count;
}

static ssize_t jpe_rc_attr_get(struct kobject *kobj, struct kobj_attribute *kobj_attr, char *buf)
{
    JpeDev_t *pDev = g_jpe_dev;
    JpeCtx_t *pCtx;
    JpeOps_t *pJpeOps;
    JpeRC_t *pJpeRC;
    JpeRCEncParam *pRCEncParams;
    int i;
    ssize_t byte_w, ret = 0;

    if (!pDev)
    {
        VEN_ERR("jpe rc with NULL device\n");
        return ret;
    }

    byte_w = sprintf(buf, "\n/****dev rc param****/\n");
    ret += byte_w;
    buf += byte_w;

    for (i = 0; i < 16; i++)
    {
        pCtx = pDev->pJpeCtx[i];
        if (pCtx)
        {
            pJpeOps = (JpeOps_t *)pCtx->pJpeOpsCB;
            pJpeRC = &pJpeOps->tRCCfg;
            pRCEncParams = &pJpeOps->tRCEncParam;

            if (pJpeRC->eRCMod == JPE_RCMOD_CBR)
            {
                byte_w = sprintf(buf, "\n[ctx]_[bitrate]_[initial_delay]_[init_qfactor]_[min_qfactor]_[max_qfactor]_[buf_level]\n");
                ret += byte_w;
                buf += byte_w;
                byte_w = sprintf(buf, "%d_%u_%d_%d_%d_%d_%d\n", i, pRCEncParams->tSeq.target_rate, pRCEncParams->tSeq.initial_delay,
                                 pRCEncParams->tSeq.rc_init_qp, pRCEncParams->tSeq.min_qp, pRCEncParams->tSeq.max_qp, pJpeRC->nBufLevel);
            }
            else
            {
                byte_w = sprintf(buf, "ctx %d rc mod isn't cbr\n", i);
            }
            ret += byte_w;
            buf += byte_w;
        }
    }

    return ret;
}

static ssize_t jpe_rc_attr_set(struct kobject *kobj, struct kobj_attribute *kobj_attr, const char *buf, size_t count)
{
    JpeDev_t *pDev = g_jpe_dev;
    JpeCtx_t *pCtx;
    JpeOps_t *pJpeOps;
    JpeRC_t *pRCCfg;
    JpeRCEncParam *pRCEncParams;
    int32 ctx = 0;
    uint32 bitrate = 0;
    int32 initial_delay = 0;
    int32 init_qp = 0;
    int32 minqp = 0;
    int32 maxqp = 0;
    int32 buf_level = 0;

    if (!pDev)
    {
        VEN_ERR("jpe rc with NULL device\n");
        return 0;
    }

    if (0 == sscanf(buf, "%d_%u_%d_%d_%d_%d_%d", &ctx, &bitrate, &initial_delay, &init_qp, &minqp, &maxqp, &buf_level))
    {
        VEN_ERR("rc params format error\n");
        VEN_ERR("rc set fromat : [ctx]_[bitrate]_[initial_delay]_[init_qfactor]_[min_qfactor]_[max_qfactor]_[buf_level]\n");
        VEN_ERR("Eg: %d_%u_%d_%d_%d_%d_%d\n", 0, 20000000, 1000, 30, 1, 99, 8);
        return 0;
    }

    pCtx = pDev->pJpeCtx[ctx];
    if (!pCtx)
        return count;

    CamOsMutexLock(&pCtx->m_mutex);

    pJpeOps = (JpeOps_t *)pCtx->pJpeOpsCB;
    pRCCfg = &pJpeOps->tRCCfg;
    pRCEncParams = &pJpeOps->tRCEncParam;

    if (pRCCfg->eRCMod != JPE_RCMOD_CBR)
    {
        VEN_ERR("ctx %d rc mod isn't cbr\n", ctx);
        return count;
    }

    pRCCfg->nInitialDelay = initial_delay;
    pRCCfg->nBufLevel = buf_level;
    pRCCfg->uBitRate = bitrate;

    if (init_qp > 0 && init_qp < 100)
        pRCCfg->uQFactor = init_qp;

    if (maxqp > 0 && maxqp < 100)
        pRCCfg->uMaxQFactor = maxqp;

    if (minqp > 0 && minqp < 100)
        pRCCfg->uMinQFactor = minqp;

    pRCEncParams->nChangeRcParams = 1;

    CamOsMutexUnlock(&pCtx->m_mutex);

    return count;
}

venc_attribute jpeclk_attr = {
    .attr = __ATTR(jpe_clock, 0600, jpe_clock_get, jpe_clock_set),
};

venc_attribute jpe_rc_attr = {
    .attr = __ATTR(jpe_rc, 0600, jpe_rc_attr_get, jpe_rc_attr_set),
};

static const struct attribute *jpeg_attrs[] = {
    &jpeclk_attr.attr.attr,
    &jpe_rc_attr.attr.attr,
    NULL,
};

static struct kobject *jpeg_sys;

void jpe_sys_init(void *dev, const char *type)
{
    CamOsMutexLock(&jpe_sys_mutex);

    if (!jpeg_sys)
        jpeg_sys = CamKobjectCreateAndAdd("jpeg", NULL);

    if (!strcmp(type, "jpe"))
    {
        jpeclk_attr.dev = dev;
        jpe_rc_attr.dev = dev;
        if (jpeg_sys && CamSysfsCreateFiles(jpeg_sys, jpeg_attrs))
        {
            VEN_ERR("sysfs_create_files jpe fail\n");
        }
    }

    jpe_user_count++;
    CamOsMutexUnlock(&jpe_sys_mutex);
}

void jpe_sys_deinit(void *dev, const char *type)
{
    CamOsMutexLock(&jpe_sys_mutex);
    jpe_user_count--;

    if (!strcmp(type, "jpe") && jpeg_sys)
    {
        CamSysfsRemoveFiles(jpeg_sys, jpeg_attrs);
    }

    if (!jpe_user_count && jpeg_sys)
    {
        kobject_put(jpeg_sys);
        jpeg_sys = NULL;
    }

    CamOsMutexUnlock(&jpe_sys_mutex);
}
