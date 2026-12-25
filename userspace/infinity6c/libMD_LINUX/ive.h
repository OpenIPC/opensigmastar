#ifndef __IVE_H__
#define __IVE_H__

#include <stddef.h>
#include <stdint.h>

#include "mi_common_datatype.h"

enum
{
    IVE_ERR_ILLEGAL_PARAMETER = 0x10000104,
    IVE_ERR_UNSUPPORTED       = 0x10000106,
    IVE_ERR_TIMEOUT           = 0x10000107,
    IVE_ERR_IOCTL             = 0x10000108,
    IVE_ERR_BUSY              = 0x10000109,
    IVE_ERR_MEMORY            = 0x1000010b,
};

enum ive_image_type
{
    IVE_IMAGE_U8C1  = 0,
    IVE_IMAGE_U16C1 = 9,
};

enum ive_owner
{
    IVE_OWNER_NONE,
    IVE_OWNER_CPU,
    IVE_OWNER_HW,
};

struct ive_image
{
    uint32_t type;
    MI_PHY   phys[3];
    uint8_t *virt[3];
    uint16_t stride[3];
    uint16_t width;
    uint16_t height;
    uint16_t owner;
};

struct ive_mem
{
    MI_PHY   phys;
    uint8_t *virt;
    uint32_t size;
};

enum ive_thresh_mode
{
    IVE_THRESH_BINARY = 0,
    IVE_THRESH_TRUNC  = 1,
};

struct ive_thresh_ctrl
{
    uint32_t mode;
    uint8_t  low;
    uint8_t  high;
    uint8_t  min;
    uint8_t  mid;
    uint8_t  max;
};

enum ive_thresh_u16_mode
{
    IVE_THRESH_U16_MIN_MID_MAX,
    IVE_THRESH_U16_MIN_ORI_MAX,
};

struct ive_thresh_u16_ctrl
{
    uint32_t mode;
    uint16_t low;
    uint16_t high;
    uint8_t  min;
    uint8_t  mid;
    uint8_t  max;
};

enum ive_add_mode
{
    IVE_ADD_ROUNDING,
    IVE_ADD_TRUNCATING,
    IVE_ADD_TRUNCATING_UP,
};

struct ive_add_ctrl
{
    uint32_t mode;
    uint16_t x;
    uint16_t y;
};

enum ive_sub_mode
{
    IVE_SUB_ABS,
};

struct ive_sub_ctrl
{
    uint32_t mode;
};

enum ive_mag_ang_mode
{
    IVE_MAG_ONLY,
    IVE_MAG_AND_ANG,
};

struct ive_mag_ang_ctrl
{
    uint32_t mode;
    uint16_t thresh;
    int8_t   mask[25];
};

enum ive_sad_block
{
    IVE_SAD_BLOCK_4X4,
    IVE_SAD_BLOCK_8X8,
    IVE_SAD_BLOCK_16X16,
};

enum ive_sad_out
{
    IVE_SAD_OUT_16BIT_BOTH,
    IVE_SAD_OUT_8BIT_BOTH,
    IVE_SAD_OUT_16BIT_SAD,
    IVE_SAD_OUT_8BIT_SAD,
};

struct ive_sad_ctrl
{
    uint32_t block;
    uint32_t out;
    uint16_t thresh;
    uint8_t  min;
    uint8_t  max;
};

struct ive_ccl_ctrl
{
    uint16_t init_area;
    uint16_t area_step;
};

#define IVE_CCL_BLOBS 255

struct ive_ccl_blob
{
    uint32_t area;
    uint16_t left;
    uint16_t right;
    uint16_t top;
    uint16_t bottom;
};

struct ive_ccl_result
{
    uint16_t            area_thresh;
    int8_t              overflow;
    uint8_t             count;
    struct ive_ccl_blob blob[IVE_CCL_BLOBS];
};

struct ive_handle
{
    int      fd;
    int      busy;
    void *   work;
    uint32_t work_size;
};

#pragma GCC visibility push(hidden)

struct ive_handle *ive_open(void);
void               ive_close(struct ive_handle *ive);

int  ive_alloc_image(struct ive_image *img, enum ive_image_type type, uint16_t stride, uint16_t width, uint16_t height,
                     const char *name);
int  ive_malloc_image(struct ive_image *img, enum ive_image_type type, uint16_t stride, uint16_t width, uint16_t height);
void ive_free_image(struct ive_image *img);
int  ive_alloc_mem(struct ive_mem *mem, uint32_t size, const char *name);
void ive_free_mem(struct ive_mem *mem);
void ive_sync_image(struct ive_image *img, enum ive_owner user);

int ive_thresh(struct ive_handle *ive, struct ive_image *src, struct ive_image *dst, const struct ive_thresh_ctrl *ctrl);
int ive_thresh_u16(struct ive_handle *ive, struct ive_image *src, struct ive_image *dst,
                   const struct ive_thresh_u16_ctrl *ctrl);
int ive_add(struct ive_handle *ive, struct ive_image *src1, struct ive_image *src2, struct ive_image *dst,
            const struct ive_add_ctrl *ctrl);
int ive_sub(struct ive_handle *ive, struct ive_image *src1, struct ive_image *src2, struct ive_image *dst,
            const struct ive_sub_ctrl *ctrl);
int ive_and(struct ive_handle *ive, struct ive_image *src1, struct ive_image *src2, struct ive_image *dst);
int ive_or(struct ive_handle *ive, struct ive_image *src1, struct ive_image *src2, struct ive_image *dst);
int ive_mag_and_ang(struct ive_handle *ive, struct ive_image *src, struct ive_image *mag, struct ive_image *ang,
                    const struct ive_mag_ang_ctrl *ctrl);
int ive_hist(struct ive_handle *ive, struct ive_image *src, struct ive_mem *dst);
int ive_sad(struct ive_handle *ive, struct ive_image *src1, struct ive_image *src2, struct ive_image *sad,
            struct ive_image *thresh, const struct ive_sad_ctrl *ctrl);
int ive_ccl(struct ive_handle *ive, struct ive_image *img, struct ive_ccl_result *result,
            const struct ive_ccl_ctrl *ctrl);

int ive_soft_thresh(const struct ive_image *src, struct ive_image *dst, const struct ive_thresh_ctrl *ctrl);
int ive_soft_thresh_u16(const struct ive_image *src, struct ive_image *dst, const struct ive_thresh_u16_ctrl *ctrl);
int ive_soft_combine(int op, const struct ive_image *src1, const struct ive_image *src2, struct ive_image *dst);
int ive_soft_mag_and_ang(const struct ive_image *src, struct ive_image *mag, struct ive_image *ang,
                         const struct ive_mag_ang_ctrl *ctrl);
int ive_soft_hist(const struct ive_image *src, struct ive_mem *dst);
int ive_soft_sad(const struct ive_image *src1, const struct ive_image *src2, struct ive_image *sad,
                 struct ive_image *thresh, const struct ive_sad_ctrl *ctrl);

int ive_add_software(const struct ive_image *src1, const struct ive_image *src2, struct ive_image *dst,
                     const struct ive_add_ctrl *ctrl);

#pragma GCC visibility pop

#endif
