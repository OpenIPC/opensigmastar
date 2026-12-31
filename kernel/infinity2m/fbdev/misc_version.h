#ifndef _MISC_VERSION_H_
#define _MISC_VERSION_H_

#include <linux/moduleparam.h>

#define MISC_MODULE_VERSION(build)                                                                                         \
    static char *misc_module_version = "Sigmastar Module version: project_commit.63bd14f sdk_commit.e39ce17 build_time." build; \
    module_param(misc_module_version, charp, S_IRUGO)

#endif
