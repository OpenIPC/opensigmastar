#ifndef _LDC_BIN_H_
#define _LDC_BIN_H_

#include "mhal_ldc_bin_cfg.h"
#include "ldc_split.h"
#include "q15.h"

typedef struct _eptz_data eptz_data;

struct _ldc_bin_cfg
{
    MHAL_LDC_HEADER_T *header;
    MHAL_LDC_BLK_CONFIG_T *blk_config;
    MHAL_LDC_DELTA_TBL_ENTRY_T *delta_tbl;
    MHAL_LDC_MASK_TBL_ENTRY_T *mask_tbl;
};

typedef struct _ldc_bin_cfg ldc_bin_cfg;

struct _ldc_bin_mi_cfg
{
    MHAL_MI_LDC_BIN_header_T *pstheader;
    ldc_bin_cfg stldc_bin;
};

typedef struct _ldc_bin_mi_cfg ldc_bin_mi_cfg;

typedef void *LDC_BIN_HANDLE;

void ldc_bin_locate_buffer_ptr(unsigned char *apucbin_buf, ldc_bin_mi_cfg *ptldc_bin_cfg);

int ldc_bin_get_buffer_ptr(unsigned char *apucWorking_buf_ptr, int alWorking_buf_len, ldc_split_tile *aptile, int blk_num, ldc_bin_mi_cfg *ptldc_bin_cfg, int eis_split);

int ldc_bin_get_buffer_info(ldc_split_tile *aptile, int blk_num, int eis_split);

int ldc_bin_concantenate(unsigned char **ppucbin_list, void **ppout_bin, int *pout_bin_size, int bin_num, int total_blk_num, char *path, int eis_split);

int ldc_bin_write_eptz(unsigned char *aptldc_bin, int bin_len, int tilt, int rot, float zoom, int out_r, void *aptpath);

int ldc_bin_write(unsigned char *aptldc_bin, int bin_len, char *ldc_bin_path);

int ldc_bin_read(unsigned char *aptldc_bin, int bin_len, char *ldc_bin_path);

int ldc_bin_read_downsample(float *apfldc_bin, char *ldc_bin_path, eptz_data *apterpData);

void ldc_bin_header_set(MHAL_LDC_HEADER_T *aptheader, eptz_data *apteptz_data);

void ldc_bin_DeltaYX_convert(MHAL_LDC_DELTA_TBL_ENTRY_T *aptDeltaTbl, int width, int height, ldc_split_handle *apldc_splitData, Q15 *delta_mapx_Q15, Q15 *delta_mapy_Q15);

void ldc_bin_delta_set(ldc_bin_mi_cfg *aptldc_bin, ldc_split_tile *aptile, ldc_split_handle *apldc_splitData);

int ldc_bin_block_set(MHAL_LDC_BLK_CONFIG_T *aptblk, ldc_split_tile *aptile, ldc_split_handle *apldc_splitData, eptz_data *apteptz_data);

int ldc_bin_gen(ldc_bin_mi_cfg *aptldc_bin, eptz_data *apteptz_data);

int ldc_bin_gen_with_ptr(ldc_bin_mi_cfg *aptldc_bin, eptz_data *apteptz_data, void *pbin_buf, int bin_size);

int ldc_bin_free(void **ppbin, int bin_num);

#endif
