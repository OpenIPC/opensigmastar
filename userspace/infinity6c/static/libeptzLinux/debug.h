#ifndef _DEBUG_H_
#define _DEBUG_H_

#include "cam_os_wrapper.h"
#include "mi_eptz_linux.h"

#define DEB_LEVEL_ERR   0x1
#define DEB_LEVEL_DEBUG 0x2
#define DEB_LEVEL_PARA  0x4
#define DEB_LEVEL_EIS   0x8
#define DEB_LEVEL_FUNC  0x10
#define DEB_LEVEL_SPLIT 0x20
#define DEB_LEVEL_TILE  0x40
#define DEB_LEVEL_INFO  0x80
#define DEB_LEVEL_MAP   0x200
#define DEB_LEVEL_JSON  0x400
#define DEB_LEVEL_ERP   0x800

#define EPTZ_ERR(fmt, args...)                 \
    do                                         \
    {                                          \
        if (DEB_MSG_LEVL & DEB_LEVEL_ERR)      \
            CamOsPrintf(fmt, ##args);          \
    } while (0)

#define EPTZ_DBG(fmt, args...)                 \
    do                                         \
    {                                          \
        if (DEB_MSG_LEVL & DEB_LEVEL_DEBUG)    \
            CamOsPrintf(fmt, ##args);          \
    } while (0)

#define EPTZ_INFO(fmt, args...)                    do                                             {                                                  if (DEB_MSG_LEVL & DEB_LEVEL_INFO)                 CamOsPrintf(fmt, ##args);              } while (0)

#define EPTZ_PRINT(level, fmt, args...)            do                                             {                                                  if (DEB_MSG_LEVL & (level))                        CamOsPrintf(fmt, ##args);              } while (0)

extern int DEB_MSG_LEVL;

void debug_mi_eptz_config_param(mi_eptz_config_param *config);

void debug_mi_eptz_para(mi_eptz_para *para);

#endif
