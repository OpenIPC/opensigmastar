#ifndef _LDC_BIN_H_
#define _LDC_BIN_H_

#include "ldc_split.h"
#include "mhal_ldc_bin_cfg.h"
#include "mi_eptz.h"

struct _ldc_bin_cfg
{
    MHAL_LDC_HEADER_T *header;
    MHAL_LDC_BLK_CONFIG_T *blk_config;
};

typedef struct _ldc_bin_cfg ldc_bin_cfg;

struct _ldc_bin_mi_cfg
{
    MHAL_MI_LDC_BIN_header_T *pstheader;
    ldc_bin_cfg stldc_bin;
};

typedef struct _ldc_bin_mi_cfg ldc_bin_mi_cfg;

int ldc_bin_gen(ldc_bin_mi_cfg *aptldc_bin, void *apteptz_data);

int ldc_bin_read(unsigned char *aptldc_bin, int bin_len, char *ldc_bin_path);

int ldc_bin_get_buffer_ptr(unsigned char *apucWorking_buf_ptr, int alWorking_buf_len, int blk_num, ldc_bin_mi_cfg *ptldc_bin_cfg);

int ldc_bin_get_buffer_info(int blk_num);

int ldc_bin_write_eptz(unsigned char *aptldc_bin, int bin_len, int tilt, int rot, float zoom, int out_r, file_path_data *aptpath, int ldc_mode);

int ldc_bin_write(unsigned char *aptldc_bin, int bin_len, char *ldc_bin_path);

int ldc_bin_read_downsample(float *apfldc_bin, char *ldc_bin_path, void *apterpData);

void ldc_bin_DeltaYX_convert(MHAL_LDC_DELTA_TBL_ENTRY_T *aptDeltaTbl, ldc_split_handle *apldc_splitData, Q15 *delta_mapx_Q15, Q15 *delta_mapy_Q15);

void ldc_bin_block_set(MHAL_LDC_BLK_CONFIG_T *aptblk_config, ldc_split_tile *aptile, ldc_split_handle *apldc_splitData);

#endif
