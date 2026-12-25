#ifndef _MVE_IOCTL_H_
#define _MVE_IOCTL_H_

#include <stdint.h>
#include <sys/ioctl.h>

enum ive_ioc_error
{
    IVE_IOC_ERROR_IN_OUT_SIZE_DIFFERENT = 0x1000,
    IVE_IOC_ERROR_IMG_TOO_SMALL,
    IVE_IOC_ERROR_PROC_CONFIG,
    IVE_IOC_ERROR_BUSY,
    IVE_IOC_ERROR_MEMORY_FAILURE,
    IVE_IOC_ERROR_CLK,
};

enum ive_ioc_op
{
    IVE_IOC_OP_FILTER           = 0x00,
    IVE_IOC_OP_CSC              = 0x01,
    IVE_IOC_OP_FILTER_AND_CSC   = 0x02,
    IVE_IOC_OP_SOBEL            = 0x03,
    IVE_IOC_OP_MAG_AND_ANG      = 0x04,
    IVE_IOC_OP_ORD_STAT_FILTER  = 0x05,
    IVE_IOC_OP_BERNSEN          = 0x06,
    IVE_IOC_OP_DILATE           = 0x07,
    IVE_IOC_OP_ERODE            = 0x08,
    IVE_IOC_OP_THRESH           = 0x09,
    IVE_IOC_OP_THRESH_S16       = 0x0a,
    IVE_IOC_OP_THRESH_U16       = 0x0b,
    IVE_IOC_OP_AND              = 0x0c,
    IVE_IOC_OP_OR               = 0x0d,
    IVE_IOC_OP_XOR              = 0x0e,
    IVE_IOC_OP_ADD              = 0x0f,
    IVE_IOC_OP_SUB              = 0x10,
    IVE_IOC_OP_16BIT_TO_8BIT    = 0x11,
    IVE_IOC_OP_MAP              = 0x12,
    IVE_IOC_OP_HISTOGRAM        = 0x13,
    IVE_IOC_OP_INTEGRAL         = 0x14,
    IVE_IOC_OP_SAD              = 0x15,
    IVE_IOC_OP_NCC              = 0x16,
    IVE_IOC_OP_LBP              = 0x18,
    IVE_IOC_OP_BAT              = 0x19,
    IVE_IOC_OP_ADP_THRESH       = 0x1a,
    IVE_IOC_OP_MATRIX_TRANSFORM = 0x1f,
    IVE_IOC_OP_IMAGE_DOT        = 0x20,
    IVE_IOC_OP_ALPHA_BLENDING   = 0x21,
};

enum ive_ioc_format
{
    IVE_IOC_FORMAT_B8C1        = 0x00,
    IVE_IOC_FORMAT_B8C3_PLANAR = 0x02,
    IVE_IOC_FORMAT_B16C1       = 0x03,
    IVE_IOC_FORMAT_B8C3_PACKED = 0x04,
    IVE_IOC_FORMAT_YUV420SP    = 0x05,
    IVE_IOC_FORMAT_YUV422SP    = 0x06,
    IVE_IOC_FORMAT_B32C1       = 0x80,
    IVE_IOC_FORMAT_B64C1       = 0x81,
};

enum ive_ioc_bernsen_mode
{
    IVE_IOC_BERNSEN_NORMAL_3X3,
    IVE_IOC_BERNSEN_NORMAL_5X5,
    IVE_IOC_BERNSEN_THRESH_3X3,
    IVE_IOC_BERNSEN_THRESH_5X5,
};

struct ive_ioc_image
{
    uint32_t format;
    uint16_t width;
    uint16_t height;
    uint64_t address[3];
    uint16_t stride[3];
};

struct ive_ioc_filter
{
    int8_t  mask[25];
    uint8_t shift;
};

struct ive_ioc_csc
{
    uint16_t coeff[9];
    uint16_t offset[3];
    struct
    {
        uint8_t low;
        uint8_t high;
    } clamp[3];
};

struct ive_ioc_config
{
    uint32_t             op;
    struct ive_ioc_image input;
    struct ive_ioc_image output;
    union
    {
        struct ive_ioc_filter filter;
        struct ive_ioc_csc    csc;
        struct
        {
            struct ive_ioc_filter filter;
            struct ive_ioc_csc    csc;
        } filter_and_csc;
        struct
        {
            uint32_t mode;
            int8_t   mask[25];
        } sobel;
        struct
        {
            uint32_t mode;
            int8_t   mask[25];
            uint16_t thresh;
        } mag_and_ang;
        struct
        {
            uint32_t mode;
        } ord_stat_filter;
        struct
        {
            uint32_t mode;
            uint16_t thresh;
        } bernsen;
        struct
        {
            uint8_t mask[25];
        } morph;
        struct
        {
            uint32_t mode;
            uint16_t low;
            uint16_t high;
            uint8_t  min;
            uint8_t  mid;
            uint8_t  max;
        } thresh;
        struct
        {
            uint32_t mode;
            uint16_t weight_x;
            uint16_t weight_y;
        } add;
        struct
        {
            uint32_t mode;
        } sub;
        struct
        {
            uint32_t mode;
            uint16_t denominator;
            uint8_t  numerator;
            int8_t   bias;
        } to_8bit;
        struct
        {
            uint64_t table;
        } map;
        struct
        {
            uint32_t mode;
        } integral;
        struct
        {
            uint32_t block_mode;
            uint32_t out_mode;
            uint16_t thresh;
            uint8_t  min;
            uint8_t  max;
        } sad;
        struct
        {
            uint64_t result;
        } ncc;
        struct
        {
            uint32_t mode;
            uint32_t channels;
            uint16_t thresh;
        } lbp;
        struct
        {
            uint16_t hor_times;
            uint16_t ver_times;
        } bat;
        struct
        {
            uint8_t rate;
            uint8_t half_mask_x;
            uint8_t half_mask_y;
            int8_t  offset;
            uint8_t value;
        } adp_thresh;
        struct
        {
            uint32_t channels;
            uint32_t mode;
            int32_t  matrix[9];
        } matrix;
        struct
        {
            uint32_t mode;
        } image_dot;
        uint8_t size[56];
    };
};

struct ive_ioc_ncc_result
{
    uint64_t numerator;
    uint64_t quad_sum1;
    uint64_t quad_sum2;
};

_Static_assert(sizeof(struct ive_ioc_image) == 40, "ive_ioc_image");
_Static_assert(sizeof(struct ive_ioc_csc) == 30, "ive_ioc_csc");
_Static_assert(sizeof(struct ive_ioc_config) == 144, "ive_ioc_config");

#define IVE_IOC_PROCESS _IOW('I', 1, struct ive_ioc_config *)

#endif
