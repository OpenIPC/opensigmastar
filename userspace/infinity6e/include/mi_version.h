#ifndef _MI_VERSION_H_
#define _MI_VERSION_H_

#define MI_VERSION_TEXT(version)   #version
#define MI_VERSION_STRING(version) MI_VERSION_TEXT(version)

__attribute__((weak)) char sstar_mi_so_version_string[] = MI_VERSION_STRING(SIGMASTAR_MODULE_VERSION);

#endif
