#ifndef __MI_MD_H__
#define __MI_MD_H__

#include <stdint.h>

enum
{
    MI_MD_RET_SUCCESS           = 0,
    MI_MD_RET_INIT_ERROR        = 0x10000401,
    MI_MD_RET_IC_CHECK_ERROR    = 0x10000402,
    MI_MD_RET_INVALID_HANDLE    = 0x10000403,
    MI_MD_RET_INVALID_PARAMETER = 0x10000404,
    MI_MD_RET_MALLOC_ERROR      = 0x10000405,
};

typedef void *MD_HANDLE;

typedef enum
{
    MDMB_MODE_MB_4x4,
    MDMB_MODE_MB_8x8,
    MDMB_MODE_MB_16x16,
    MDMB_MODE_BUTT
} MDMB_MODE_e;

typedef enum
{
    MDSAD_OUT_CTRL_16BIT_SAD,
    MDSAD_OUT_CTRL_8BIT_SAD,
    MDSAD_OUT_CTRL_BUTT
} MDSAD_OUT_CTRL_e;

typedef enum
{
    MDALG_MODE_FG,
    MDALG_MODE_SAD,
    MDALG_MODE_FRAMEDIFF,
    MDALG_MODE_BUTT
} MDALG_MODE_e;

typedef struct
{
    uint16_t u16InitAreaThr;
    uint16_t u16Step;
} MDCCL_ctrl_t;

typedef struct
{
    uint16_t u16Md_rgn_size;
    uint16_t u16Align;
} MDPreproc_ctrl_t;

typedef struct
{
    uint16_t st_x;
    uint16_t st_y;
    uint16_t end_x;
    uint16_t end_y;
} MDblock_info_t;

typedef struct
{
    uint16_t x;
    uint16_t y;
} MDPoint_t;

typedef struct
{
    uint8_t   num;
    MDPoint_t pnt[8];
} MDROI_t;

typedef struct
{
    void *           paddr;
    uint32_t         stride;
    MDSAD_OUT_CTRL_e enOutCtrl;
} MDSAD_DATA_t;

typedef struct
{
    uint32_t u32Area;
    uint16_t u16Left;
    uint16_t u16Right;
    uint16_t u16Top;
    uint16_t u16Bottom;
} MDOBJ_t;

typedef struct
{
    uint8_t  u8RegionNum;
    MDOBJ_t *astRegion;
    uint8_t  indexofmaxobj;
    uint32_t areaofmaxobj;
    uint32_t areaoftotalobj;
} MDOBJ_DATA_t;

typedef struct
{
    void *   pu32PhyAddr;
    uint8_t *pu8VirAddr;
} MI_MD_IMG_t;

typedef struct
{
    uint64_t u64PhyAddr;
    uint8_t *pu8VirAddr;
} MI_MD_IMG64_t;

typedef struct
{
    uint16_t         width;
    uint16_t         height;
    uint8_t          color;
    uint32_t         stride;
    MDMB_MODE_e      mb_size;
    MDSAD_OUT_CTRL_e sad_out_ctrl;
    MDROI_t          roi_md;
    MDALG_MODE_e     md_alg_mode;
} MI_MD_static_param_t;

typedef struct
{
    uint8_t  sensitivity;
    uint16_t learn_rate;
    uint32_t md_thr;
    uint32_t obj_num_max;
    uint8_t  LSD_open;
} MI_MD_param_t;

uint32_t  MI_MD_GetLibVersion(void);
MD_HANDLE MI_MD_Init(MI_MD_static_param_t *static_param, MI_MD_param_t *param);
void      MI_MD_Uninit(MD_HANDLE handle);
int32_t   MI_MD_Run(MD_HANDLE handle, const MI_MD_IMG_t *image);
int32_t   MI_MD_Run64(MD_HANDLE handle, const MI_MD_IMG64_t *image);
int32_t   MI_MD_Preproc(MD_HANDLE handle, const MI_MD_IMG_t *image, const MI_MD_IMG_t *background,
                        MDPreproc_ctrl_t *ctrl, MDSAD_DATA_t *sad_data, MDblock_info_t *region);
int32_t   MI_MD_SetParam(MD_HANDLE handle, MI_MD_param_t *param);
int32_t   MI_MD_GetParam(MD_HANDLE handle, MI_MD_param_t *param);
int32_t   MI_MD_GetMBResult(MD_HANDLE handle, uint8_t *result_img, uint32_t *result_len);
int32_t   MI_MD_ComputeImageSAD(MD_HANDLE handle, const MI_MD_IMG_t *image, MDSAD_DATA_t *sad_data);
int32_t   MI_MD_ComputeImageSAD64(MD_HANDLE handle, const MI_MD_IMG64_t *image, MDSAD_DATA_t *sad_data);
int32_t   MI_MD_CCL(MD_HANDLE handle, MDCCL_ctrl_t *ccl_ctrl, MDOBJ_DATA_t *objects);
int32_t   MI_MD_GetMotionCnt(MD_HANDLE handle, uint32_t *count);
int32_t   MI_MD_LightSwitchDetect(MD_HANDLE handle, const MI_MD_IMG_t *image, MDOBJ_DATA_t *objects);
int32_t   MI_MD_LightSwitchDetect64(MD_HANDLE handle, const MI_MD_IMG64_t *image, MDOBJ_DATA_t *objects);
void      MI_MD_SetTime(MD_HANDLE handle, uint32_t time_diff);

#endif
