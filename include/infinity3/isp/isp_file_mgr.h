#ifndef _ISP_FILE_MGR_H_
#define _ISP_FILE_MGR_H_

#include "List.h"

typedef enum
{
    FILE_ID_MODULE = 0,
    FILE_ID_IQ = 1,
    FILE_ID_IQ_BIN = 2,
    FILE_ID_LDC_HORZ = 3,
    FILE_ID_LDC_VERT = 4,
    FILE_ID_LDC_DMA = 5,
    FILE_ID_SENSOR_DRV = 6,
    FILE_ID_AWB_TEMP_CFG = 7,
} ISP_FILE_ID;

typedef struct
{
    char file_path[128];
    struct list_head file_list;
} filemgr_handle;

extern filemgr_handle g_file_mgr;
int filemgr_init(filemgr_handle *);
int filemgr_release(filemgr_handle *);
const char *filemgr_get_file_name_ref(filemgr_handle *, ISP_FILE_ID);
int filemgr_get_file_path_name(filemgr_handle *, ISP_FILE_ID, char *);
int filemgr_set_file(filemgr_handle *, ISP_FILE_ID, const char *);
int filemgr_set_file_dir(filemgr_handle *, const char *);
void get_isp_cfg_path(char *);
int unmzToMem(const char *, void *);
int unmzGetSize(const char *);
int filemgr_get_file_name(filemgr_handle *, ISP_FILE_ID, char *);
int filemgr_del_file(filemgr_handle *, ISP_FILE_ID);
const char *filemgr_get_file_dir(filemgr_handle *);
int unmz(const char *, const char *);
int file_checksum(const char *, int *);

#endif
