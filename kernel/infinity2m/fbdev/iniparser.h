#ifndef _INIPARSER_H_
#define _INIPARSER_H_


struct _IniKeyNode_List
{
    const char *name;
    const char *value;
    struct _IniKeyNode_List *next;
};

typedef struct _IniKeyNode_List IniKeyNode;

struct _IniSectionNode_List
{
    const char *name;
    IniKeyNode *keys;
    struct _IniSectionNode_List *next;
};

typedef struct _IniSectionNode_List IniSectionNode;

int alloc_and_init_ini_tree(IniSectionNode **root, char *p);

void release_ini_tree(IniSectionNode *root);

IniSectionNode *get_section(IniSectionNode *root, const char *name);

void foreach_section(IniSectionNode *root, void (*fun)(IniSectionNode *, IniSectionNode *, const char *));

const char *get_key_value(IniSectionNode *node, const char *name);

void dump_ini(IniSectionNode *root);

#endif
