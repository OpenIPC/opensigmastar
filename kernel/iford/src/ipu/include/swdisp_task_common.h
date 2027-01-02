#ifndef _INTERFACE_INCLUDE_IPU_SWDISP_TASK_COMMON_H_
#define _INTERFACE_INCLUDE_IPU_SWDISP_TASK_COMMON_H_

#include "ipu_std_datatype.h"

typedef struct
{
    union
    {
        struct
        {
            unsigned int cr16_param : 16;
            unsigned int shift_div : 5;
            unsigned int data_format : 2;
            unsigned int rc_mode : 1;
            unsigned int mask_pol : 1;
            unsigned int roi_en : 1;
            unsigned int shift_acc : 5;
            unsigned int second_out_en : 1;
        };
        struct
        {
            unsigned int roi_start_width : 8;
            unsigned int roi_end_width : 8;
            unsigned int dummy_0_0 : 16;
        };
        unsigned int vp1_0;
    };
    union
    {
        struct
        {
            unsigned int roi_start_index_width : 4;
            unsigned int roi_end_index_width : 4;
            unsigned int roi_start_index_height : 4;
            unsigned int dummy_1_1 : 1;
            unsigned int waddr : 14;
            unsigned int roi_end_index_height : 4;
            unsigned int dummy_1_2 : 1;
        };
        unsigned int vp1_1;
    };
    union
    {
        struct
        {
            unsigned int raddr0 : 14;
            unsigned int length0 : 16;
            unsigned int mean_en : 1;
            unsigned int fixpoint_en : 1;
        };
        unsigned int vp1_2;
    };
    union
    {
        struct
        {
            unsigned int image_num : 14;
            unsigned int dummy_3_2 : 1;
            unsigned int dummy_3_3 : 1;
            unsigned int roi_start_height : 8;
            unsigned int roi_end_height : 8;
        };
        unsigned int vp1_3;
    };
    union
    {
        struct
        {
            unsigned int image_width : 16;
            unsigned int image_height : 16;
        };
        unsigned int vp1_4;
    };
    union
    {
        struct
        {
            unsigned int roi_stride_width : 16;
            unsigned int roi_stride_height : 16;
        };
        unsigned int vp1_5;
    };
    union
    {
        struct
        {
            unsigned int roi_pooling_done_width : 8;
            unsigned int roi_pooling_done_height : 8;
            unsigned int roi_avg_width : 8;
            unsigned int roi_avg_height : 8;
        };
        unsigned int vp1_6;
    };
    union
    {
        struct
        {
            unsigned int roi_inc_width : 16;
            unsigned int roi_inc_height : 16;
        };
        unsigned int vp1_7;
    };
} ST_IPU_RoiPoolingParam_t;

void *Swdisp_Pa2Va(uint32_t u32DevId, uint64_t PhyAddr);

int Set_SR256_Value(uint32_t coreIndex, uint32_t srBufId, void *sr_array);

#endif
