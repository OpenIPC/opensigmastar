#ifndef _DRV_MS_RWCFG_H_
#define _DRV_MS_RWCFG_H_

#include "dbg_id.h"
#include "camera_info.h"

struct __iq_cfg_info
{
    int col;
    int row;
    int type;
    int offset;
};

typedef struct __iq_cfg_info iq_cfg_info;
file_t *cfg_open(const char *, const int);
void cfg_close(file_t *);
int cfg_getfieldstr(const char *, const char *, char *, int, int, file_t *);
int cfg_setcfgbyenum(DBG_TAG, void *);
int cfg_getcfgbyenum(DBG_TAG, void *);
int cfg_getcfg_info_byenum(DBG_TAG, void *, iq_cfg_info *);
int cfg_InitBinInfo(void *);
void cfg_ReleaseDBGInfo(void);

#endif
