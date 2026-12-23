#ifndef _CHIP_COMMON_VCODEC_HAL_M6_FWVPU_IF_H_
#define _CHIP_COMMON_VCODEC_HAL_M6_FWVPU_IF_H_


typedef enum
{
    CHIP_ID_NONE = 0,
    CHIP_ID_I6E = 1,
    CHIP_ID_I6B0 = 2,
    CHIP_ID_M6 = 3,
    CHIP_ID_I7 = 4,
    CHIP_ID_MAX = 5,
} chip_id_t;

typedef enum
{
    STATE_PREPARE = 0,
    STATE_PREPARE_DONE = 1,
    STATE_INIT = 2,
    STATE_RUN = 3,
    STATE_DONE = 4,
    STATE_INVALID = 5,
} hw_state_t;

typedef struct
{
    short unsigned int minqp_scaling;
    short unsigned int rc_scene_recover;
    short unsigned int rc_bitrate_tolerance;
    unsigned char u8ChangeRcForceI;
} shm_in_param_t;

typedef struct
{
    short unsigned int id;
    short unsigned int u16Reserve0;
    int num_processed_mb;
    int runStage;
    int doneStage;
    int status;
    int cmd;
    int frame_num;
    hw_state_t state;
    int reason;
    int num_subframe_dropped;
    int num_subframe_force_off;
    short unsigned int u16RepeortRetryCnt;
    short unsigned int u16RepeortErrorCnt;
    short unsigned int u16CmdNextStageFixCnt;
    short unsigned int u16CmdTimeoutCnt;
    shm_in_param_t in_param;
} shm_inst_t;

typedef struct
{
    unsigned int vpu_clk;
    char critical_msg[128];
    unsigned int u32DumpLogCnt;
} shm_dev_t;

struct h264_hrd
{
    int nal_hrd_parameters_present_flag;
    int nal_cpb_cnt_minus1;
    int nal_bit_rate_scale;
    int nal_cpb_size_scale;
    int nal_bit_rate_value_minus1[4];
    int nal_cpb_size_value_minus1[4];
    int nal_vbr_cbr_flag[4];
    int nal_initial_cpb_removal_delay_length_minus1;
    int nal_cpb_removal_delay_length_minus1;
    int nal_dpb_output_delay_length_minus1;
    int nal_time_offset_length;
};

typedef struct h264_hrd h264_hrd_t;

struct h264_bit_restric
{
    int bitstream_restriction_flag;
    int motion_vectors_over_pic_boundaries_flag;
    int max_bytes_per_pic_denom;
    int max_bits_per_mb_denom;
    int log2_max_mv_length_vertical;
    int log2_max_mv_length_horizontal;
    int num_reorder_frames;
    int max_dec_frame_buffering;
};

typedef struct h264_bit_restric h264_bit_restric_t;

struct h264_buffering_period
{
    unsigned char b_enable;
    int i_initial_cpb_removal_delay[4];
    int i_initial_cpb_removal_delay_offset[4];
};

typedef struct h264_buffering_period h264_buffering_priod_t;

struct h264_pic_timing
{
    unsigned char b_enable;
    int i_cpb_removal_delay;
    int i_dpb_output_delay;
    int i_pic_struct;
};

typedef struct h264_pic_timing h264_pic_timing_t;

struct h264_sei_message
{
    int i_sps_id;
    h264_buffering_priod_t buffering_priod;
    h264_pic_timing_t pic_timing;
    int i_NumClockTS;
};

typedef struct h264_sei_message h264_sei_mesage_t;

struct aspect_ration_info
{
    int b_aspect_ratio_info_present_flag;
    int i_aspect_ratio_idc;
    int i_sar_w;
    int i_sar_h;
};

typedef struct aspect_ration_info aspect_ration_info_t;

struct overscan_info
{
    int b_overscan_info_present_flag;
    int b_overscan_appropriate_flag;
};

typedef struct overscan_info overscan_info_t;

struct video_signal
{
    int b_video_signal_pres;
    int i_video_format;
    int b_video_full_range;
    int b_colour_desc_pres;
    int i_colour_primaries;
    int i_transf_character;
    int i_matrix_coeffs;
};

typedef struct video_signal video_signal_t;

struct timing_info
{
    int b_timing_info_pres;
    unsigned int i_num_units_in_tick;
    unsigned int i_time_scale;
    union
    {
        int b_fixed_frame_rate;
        int i_num_ticks_poc_diff_one_minus1;
    };
    unsigned char poc_proportional_to_timing_flag;
    unsigned char b_hrd_parameters_pres;
};

typedef struct timing_info st_timing_info_t;

struct h264_vui
{
    aspect_ration_info_t st_aspect_ratio_info;
    overscan_info_t st_overscan_info;
    video_signal_t st_video_signal;
    st_timing_info_t st_timing_info;
    h264_hrd_t st_nal_hrd;
    h264_hrd_t st_vcl_hrd;
    int low_delay_hrd_flag;
    int pic_struct_present_flag;
    h264_bit_restric_t st_bit_restric;
};

typedef struct h264_vui h264_vui_t;

struct h265_buffering_period
{
    unsigned char b_enable;
    unsigned char irap_cpb_params_present_flag;
    unsigned int cpb_delay_offset;
    unsigned int dpb_delay_offset;
    unsigned char concatenation_flag;
    unsigned int au_cpb_removal_delay_delta_minus1;
    unsigned int nal_initial_cpb_removal_delay[4];
    unsigned int nal_initial_cpb_removal_offset[4];
    unsigned int nal_initial_alt_cpb_removal_delay[4];
    unsigned int nal_initial_alt_cpb_removal_offset[4];
    unsigned int vcl_initial_cpb_removal_delay[4];
    unsigned int vcl_initial_cpb_removal_offset[4];
    unsigned int vcl_initial_alt_cpb_removal_delay[4];
    unsigned int vcl_initial_alt_cpb_removal_offset[4];
    unsigned char use_alt_cpb_params_flag;
};

typedef struct h265_buffering_period h265_buffering_priod_t;

struct h265_pic_timing
{
    unsigned char b_enable;
    unsigned char pic_struct;
    unsigned char source_scan_type;
    unsigned char duplicate_flag;
    unsigned int au_cpb_removal_delay_minus1;
    unsigned int pic_dpb_output_delay;
    unsigned int pic_dpb_output_du_delay;
    unsigned int num_decoding_units_minus1;
    unsigned char du_common_cpb_removal_delay_flag;
    unsigned int du_common_cpb_removal_delay_increment_minus1;
    unsigned int num_nalus_in_du_minus1[4];
    unsigned int du_cpb_removal_delay_increment_minus1[4];
};

typedef struct h265_pic_timing h265_pic_timing_t;

struct h265_sei_message
{
    int bp_seq_parameter_set_id;
    h265_buffering_priod_t buffering_priod;
    h265_pic_timing_t pic_timing;
};

typedef struct h265_sei_message h265_sei_mesage_t;

struct h265_bit_restric
{
    unsigned char bitstream_restriction_flag;
    unsigned char tiles_fixed_structure_flag;
    unsigned char motion_vectors_over_pic_boundaries_flag;
    unsigned char restricted_ref_pic_lists_flag;
    unsigned int min_spatial_segmentation_idc;
    int max_bytes_per_pic_denom;
    int max_bits_per_mb_denom;
    int log2_max_mv_length_horizontal;
    int log2_max_mv_length_vertical;
};

typedef struct h265_bit_restric h265_bit_restric_t;

struct h265_sublayer_hrd
{
    unsigned int bit_rate_value_minus1[4];
    unsigned int cpb_size_value_minus1[4];
    unsigned int cpb_size_du_value_minus1[4];
    unsigned int bit_rate_du_value_minus1[4];
    unsigned char cbr_flag[4];
};

typedef struct h265_sublayer_hrd h265_sublayer_hrd_t;

struct h265_vui_hrd
{
    unsigned char nal_hrd_parameters_present_flag;
    unsigned char vcl_hrd_parameters_present_flag;
    unsigned char sub_pic_hrd_params_present_flag;
    unsigned int tick_divisor_minus2;
    unsigned int du_cpb_removal_delay_increment_length_minus1;
    unsigned char sub_pic_cpb_params_in_pic_timing_sei_flag;
    unsigned int dpb_output_delay_du_length_minus1;
    unsigned int bit_rate_scale;
    unsigned int cpb_size_scale;
    unsigned int cpb_size_du_scale;
    unsigned int initial_cpb_removal_delay_length_minus1;
    unsigned int au_cpb_removal_delay_length_minus1;
    unsigned int dpb_output_delay_length_minus1;
    unsigned char fixed_pic_rate_general_flag[4];
    unsigned char fixed_pic_rate_within_cvs_flag[4];
    unsigned int elemental_duration_in_tc_minus1[4];
    unsigned char low_delay_hrd_flag[4];
    unsigned int cpb_cnt_minus1[4];
    h265_sublayer_hrd_t st_sublayer_nal_hrd;
    h265_sublayer_hrd_t st_sublayer_vcl_hrd;
};

typedef struct h265_vui_hrd h265_vui_hrd_t;

struct h265_vui_chroma_loc_info
{
    unsigned char chroma_loc_info_present_flag;
    unsigned int chroma_sample_loc_type_top_field;
    unsigned int chroma_sample_loc_type_bottom_field;
};

typedef struct h265_vui_chroma_loc_info h265_vui_chroma_loc_info_t;

struct h265_vui_disp_win
{
    unsigned char default_display_window_flag;
    unsigned int def_disp_win_left_offset;
    unsigned int def_disp_win_right_offset;
    unsigned int def_disp_win_top_offset;
    unsigned int def_disp_win_bottom_offset;
};

typedef struct h265_vui_disp_win h265_vui_disp_win_t;

struct h265_vui
{
    aspect_ration_info_t st_aspect_ratio_info;
    overscan_info_t st_overscan_info;
    video_signal_t st_video_signal;
    st_timing_info_t st_timing_info;
    h265_vui_chroma_loc_info_t st_chroma_loc_info;
    unsigned char neutral_chroma_indication_flag;
    unsigned char field_seq_flag;
    unsigned char frame_field_info_present_flag;
    h265_vui_disp_win_t st_disp_win;
    h265_vui_hrd_t st_hrd;
    h265_bit_restric_t st_bit_restric;
};

typedef struct h265_vui h265_vui_t;

typedef struct
{
    union
    {
        h264_sei_mesage_t stH264SeiMessage;
        h265_sei_mesage_t stH265SeiMessage;
    };
} SeiMessage;

typedef enum
{
    E_RING_BUF_ONE = 0,
    E_RING_BUF_HALF = 1,
    E_RING_BUF_TWO = 2,
    E_RING_BUF_AUTO = 3,
} RingBufMode;

#endif
