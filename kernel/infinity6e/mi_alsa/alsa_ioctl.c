#include <linux/module.h>
#include <linux/ioctl.h>
#include <linux/kernel.h>
#include <linux/list.h>
#include <linux/proc_fs.h>
#include <linux/string.h>

#include "mi_common_datatype.h"
#include "cam_os_wrapper.h"
#include "mi_common_internal.h"
#include "mi_module.h"
#include "mi_print.h"
#include "mi_alsa_impl.h"

static DEFINE_MUTEX(mutex);

static MI_DEVICE_WrapperFunction_t ioctl_table[] = {
};

static void mi_alsa_insmod(const char *name)
{
    MI_COMMON_Print("module [%s] init\n", name);
    mi_alsa_impl_init();
}

static void mi_alsa_process_init(MI_COMMON_Client_t *client)
{
    MI_COMMON_Print("client [%d] connected, module:%s\n", client->pid, client->pstDevice->name);
}

static void mi_alsa_process_exit(MI_COMMON_Client_t *client)
{
    MI_COMMON_Print("client [%d] disconnected, module:%s\n", client->pid, client->pstDevice->name);
}

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Sigmastar");

MI_MODULE_DECLARE(alsa, "20210913182236", ioctl_table, ARRAY_SIZE(ioctl_table), mi_alsa_insmod, mi_alsa_process_init, mi_alsa_process_exit, NULL, NULL);
