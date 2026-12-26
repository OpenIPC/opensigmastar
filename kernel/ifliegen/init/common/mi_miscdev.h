#ifndef _MI_MISCDEV_H_
#define _MI_MISCDEV_H_

#include <linux/err.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/mm.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/string.h>
#include <linux/uaccess.h>

static inline ssize_t mi_miscdev_read(struct file *file, char __user *buf, size_t size, loff_t *pos)
{
    return 0;
}

static inline ssize_t mi_miscdev_command(const char *name, const char __user *buf, size_t size,
                                         void (*run)(const char *command))
{
    const char *word;
    char *      command;

    if (size > PAGE_SIZE)
        return -EINVAL;
    command = memdup_user_nul(buf, size);
    if (IS_ERR(command))
        return PTR_ERR(command);
    word = skip_spaces(command);
    if (*word)
    {
        printk("[%s] CMD : %.*s\n", name, (int)strcspn(word, " \t\r\n"), word);
        run(command);
    }
    kfree(command);
    return size;
}

static inline int mi_miscdev_register(struct miscdevice *misc, const char *name, const struct file_operations *fops,
                                      struct device *parent)
{
    misc->minor  = MISC_DYNAMIC_MINOR;
    misc->name   = name;
    misc->fops   = fops;
    misc->parent = parent;
    return misc_register(misc);
}

#endif
