#include <linux/clk.h>
#include <linux/clk-provider.h>
#include <linux/kernel.h>
#include <linux/kobject.h>
#include <linux/string.h>
#include <linux/sysfs.h>
#include "cam_clkgen.h"
#include "cam_sysfs.h"
#include "drv_jpe_dev.h"
#include "drv_jpe_module.h"
#include "drv_venc_sys.h"

static const ven_tag_e ven_log_tag = VEN_LOG_TAG_JPE;

static CamOsMutex_t jpe_sys_mutex;
static unsigned char jpe_user_count;

static ssize_t jpe_clock_get(struct kobject *kobj, struct kobj_attribute *kobj_attr, char *buf)
{
    ssize_t ret = 0;
    int i = 0;
    int rate;
    venc_attribute *venc_attr = container_of(kobj_attr, venc_attribute, attr);
    JpeDev_t *jpeg_dev = ((struct jpe_device *)venc_attr->dev)->mjpe_dev;
    struct clk *clock = jpeg_dev->pClock[0];
    struct clk *clk = clock;
    struct clk_hw *clk_hw = __CamClkGetHw(clk);
    ssize_t byte_w;

    if (!venc_attr || !jpeg_dev || !clock || !clk_hw)
    {
        return 0;
    }

    CamOsTsemDown(&jpeg_dev->tGetBitsSem);
    while (1)
    {
        char cur1_mark[8] = {0};
        struct clk_hw *parent;

        parent = CamClkGetParentByIndex(clk_hw, i);
        if (!parent)
            break;
        clk = parent->clk;
        if (!clk)
            break;
        rate = CamClkGetRate(clk);
        if (rate > 1)
        {
            if (jpeg_dev->nClockRate == rate)
                CamOsSnprintf(cur1_mark, 8, " <--");
            byte_w = sprintf(buf, " %d%s\n", rate, cur1_mark);
            ret += byte_w;
            buf += byte_w;
        }
        i++;
    }
    CamOsTsemUp(&jpeg_dev->tGetBitsSem);

    return ret;
}

static ssize_t jpe_clock_set(struct kobject *kobj, struct kobj_attribute *kobj_attr, const char *buf, size_t count)
{
    venc_attribute *venc_attr = container_of(kobj_attr, venc_attribute, attr);
    JpeDev_t *jpeg_dev = ((struct jpe_device *)venc_attr->dev)->mjpe_dev;
    long int rate;

    if (!kstrtol(buf, 10, &rate))
    {
        struct clk *clock = jpeg_dev->pClock[0];
        struct clk *clk;
        int i, best = 0, r;

        CamOsTsemDown(&jpeg_dev->tGetBitsSem);
        if (rate <= 0)
            rate = 1;
        for (i = 0; i < 4; i++)
        {
            clk = CamClkGetParentByIndex(__CamClkGetHw(clock), i)->clk;
            if (!clk)
                break;
            r = CamClkGetRate(clk);
            VEN_DBG("clksource[%d] rate: %d\n", i, r);
            if (rate > best && r > best)
                best = r;
            if (rate < best && r >= rate && r <= best)
                best = r;
        }
        rate = best;
        if (!CamClkSetRate(clock, rate))
        {
            jpeg_dev->nClockRate = rate;
        }
        CamOsTsemUp(&jpeg_dev->tGetBitsSem);
    }

    return count;
}

venc_attribute jpeclk_attr = {
    .attr = __ATTR(jpe_clock, 0600, jpe_clock_get, jpe_clock_set),
};

static const struct attribute *jpeg_attrs[] = {
    &jpeclk_attr.attr.attr,
    NULL,
};

static struct kobject *jpeg_sys;

void jpe_sys_init(void *dev, const char *type)
{
    CamOsMutexLock(&jpe_sys_mutex);
    if (!jpeg_sys)
    {
        jpeg_sys = CamKobjectCreateAndAdd("jpeg", NULL);
    }

    if (!strcmp(type, "jpe"))
    {
        jpeclk_attr.dev = dev;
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
