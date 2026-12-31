#include <linux/ctype.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/string.h>

#include "iniparser.h"

enum _State
{
    STAT_NONE = 0,
    STAT_GROUP,
    STAT_KEY,
    STAT_VALUE,
};

static void *_malloc(size_t size)
{
    return kmalloc(size, GFP_KERNEL);
}

/* cuts white space and double quotes off both ends, in place */
static const char *strtrim(char *str)
{
    char *p = str + strlen(str) - 1;

    while (p != str && (isspace(*p) || *p == '"'))
    {
        *p = '\0';
        p--;
    }
    p = str;
    while (*p != '\0' && (isspace(*p) || *p == '"'))
        p++;
    if (p != str)
    {
        char *d = str;
        char *s = p;

        while (*s != '\0')
        {
            *d = *s;
            d++;
            s++;
        }
        *d = '\0';
    }
    return str;
}

/* splits the text at p in place; the tree points into it */
int alloc_and_init_ini_tree(IniSectionNode **root, char *p)
{
    enum _State state = STAT_NONE;
    char *group_start = p;
    char *key_start = p;
    char *val_start = p;
    IniSectionNode *current_section = NULL;
    IniKeyNode *current_key = NULL;

    for (; *p != '\0'; p++)
    {
        if (*p == '#' || *p == ';')
        {
            while (*p != '\0' && *p != '\n')
            {
                *p = '\0';
                p++;
            }
            if (*p == '\0')
                break;
        }
        switch (state)
        {
            case STAT_NONE:
                if (*p == '[')
                {
                    state = STAT_GROUP;
                    group_start = p + 1;
                    if (!current_section)
                    {
                        current_section = _malloc(sizeof(IniSectionNode));
                        if (!current_section)
                        {
                            printk("return on OOM!\n");
                            return -1;
                        }
                        memset(current_section, 0, sizeof(IniSectionNode));
                        *root = current_section;
                    }
                    else
                    {
                        current_section->next = _malloc(sizeof(IniSectionNode));
                        if (!current_section->next)
                        {
                            printk("return on OOM!\n");
                            return -1;
                        }
                        memset(current_section->next, 0, sizeof(IniSectionNode));
                        current_section = current_section->next;
                    }
                }
                else if (!isspace(*p))
                {
                    state = STAT_KEY;
                    key_start = p;
                    if (!current_key)
                    {
                        current_key = _malloc(sizeof(IniKeyNode));
                        if (!current_key)
                        {
                            printk("return on OOM!\n");
                            return -1;
                        }
                        memset(current_key, 0, sizeof(IniKeyNode));
                        if (!current_section)
                        {
                            current_section = _malloc(sizeof(IniSectionNode));
                            if (!current_section)
                            {
                                printk("return on OOM!\n");
                                kfree(current_key);
                                return -1;
                            }
                            memset(current_section, 0, sizeof(IniSectionNode));
                            *root = current_section;
                        }
                        current_section->keys = current_key;
                    }
                    else
                    {
                        current_key->next = _malloc(sizeof(IniKeyNode));
                        if (!current_key->next)
                        {
                            printk("return on OOM!\n");
                            return -1;
                        }
                        memset(current_key->next, 0, sizeof(IniKeyNode));
                        current_key = current_key->next;
                    }
                }
                break;
            case STAT_GROUP:
                if (*p == ']')
                {
                    state = STAT_NONE;
                    *p = '\0';
                    current_key = NULL;
                    current_section->name = strtrim(group_start);
                }
                break;
            case STAT_KEY:
                if (*p == '=')
                {
                    state = STAT_VALUE;
                    *p = '\0';
                    val_start = p + 1;
                    current_key->name = strtrim(key_start);
                }
                break;
            case STAT_VALUE:
                if (*p == '\n' || *p == '#' || *p == ';')
                {
                    if (*p != '\n')
                    {
                        while (*p != '\0' && *p != '\n')
                        {
                            *p = '\0';
                            p++;
                        }
                    }
                    *p = '\0';
                    state = STAT_NONE;
                    current_key->value = strtrim(val_start);
                }
                break;
        }
    }
    if (state == STAT_VALUE)
        current_key->value = strtrim(val_start);
    return 0;
}
EXPORT_SYMBOL(alloc_and_init_ini_tree);

void release_ini_tree(IniSectionNode *root)
{
    IniSectionNode *current_section = root;
    IniKeyNode *current_key = NULL;
    IniSectionNode *last_section = NULL;
    IniKeyNode *last_key = NULL;

    while (current_section)
    {
        current_key = current_section->keys;
        while (current_key)
        {
            last_key = current_key;
            current_key = current_key->next;
            kfree(last_key);
        }
        last_section = current_section;
        current_section = current_section->next;
        kfree(last_section);
    }
}
EXPORT_SYMBOL(release_ini_tree);

IniSectionNode *get_section(IniSectionNode *root, const char *name)
{
    IniSectionNode *current_section;

    for (current_section = root; current_section; current_section = current_section->next)
    {
        if (!strcmp(name, current_section->name))
            return current_section;
    }
    return NULL;
}
EXPORT_SYMBOL(get_section);

size_t get_section_num(IniSectionNode *root)
{
    size_t i = 0;
    IniSectionNode *current_section;

    for (current_section = root; current_section; current_section = current_section->next)
        i++;
    return i;
}
EXPORT_SYMBOL(get_section_num);

void foreach_section(IniSectionNode *root, void (*fun)(IniSectionNode *, IniSectionNode *, const char *))
{
    IniSectionNode *current_section;

    for (current_section = root; current_section; current_section = current_section->next)
        fun(root, current_section, current_section->name);
}
EXPORT_SYMBOL(foreach_section);

void foreach_key(IniSectionNode *root, IniSectionNode *node, void (*fun)(IniSectionNode *, const char *, const char *))
{
    IniKeyNode *current_key;

    if (!node || !node->keys)
        return;
    for (current_key = node->keys; current_key; current_key = current_key->next)
        fun(root, current_key->name, current_key->value);
}
EXPORT_SYMBOL(foreach_key);

const char *get_key_value(IniSectionNode *node, const char *name)
{
    IniKeyNode *current_key;

    if (!node || !node->keys)
        return NULL;
    for (current_key = node->keys; current_key; current_key = current_key->next)
    {
        if (!strcmp(current_key->name, name))
            return current_key->value;
    }
    return NULL;
}
EXPORT_SYMBOL(get_key_value);

size_t get_key_num(IniSectionNode *node)
{
    size_t i = 0;
    IniKeyNode *current_key;

    if (!node || !node->keys)
        return 0;
    for (current_key = node->keys; current_key; current_key = current_key->next)
        i++;
    return i;
}
EXPORT_SYMBOL(get_key_num);

static void print_key_value(IniSectionNode *root, const char *name, const char *value)
{
    printk(KERN_DEBUG "%s=%s\n", name, value);
}

static void print_section(IniSectionNode *root, IniSectionNode *node, const char *name)
{
    printk(KERN_DEBUG "[%s]\n", name);
    foreach_key(root, node, print_key_value);
}

void dump_ini(IniSectionNode *root)
{
    foreach_section(root, print_section);
}
EXPORT_SYMBOL(dump_ini);
