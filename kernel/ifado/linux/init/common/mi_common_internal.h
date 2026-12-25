#ifndef _LINUX_INIT_COMMON_MI_COMMON_INTERNAL_H_
#define _LINUX_INIT_COMMON_MI_COMMON_INTERNAL_H_

typedef int (*MI_MODULE_INIT_FUNC)(void);

typedef void (*MI_MODULE_EXIT_FUNC)(void);

#define MI_MODULE_DEFINE(name, init, exit)             \
    static MI_MODULE_INIT_FUNC mod_init_func = (init); \
    static MI_MODULE_EXIT_FUNC mod_exit_func = (exit); \
    int                        name##_mod_init(void);  \
    void                       name##_mod_exit(void);  \
    int name##_mod_init(void)                          \
    {                                                  \
        if (mod_init_func)                             \
        {                                              \
            return mod_init_func();                    \
        }                                              \
        return 0;                                      \
    }                                                  \
    void name##_mod_exit(void)                         \
    {                                                  \
        if (mod_exit_func)                             \
        {                                              \
            mod_exit_func();                           \
        }                                              \
    }

#endif
