#ifndef _MDRV_MVHE_ST_H_
#define _MDRV_MVHE_ST_H_

#define MVHEIF_MAJ 1
#define MVHEIF_MIN 2
#define MVHEIF_EXT 1

#define MVHEIF_VERSION_ID ((MVHEIF_MAJ<<22)|(MVHEIF_MIN<<12)|(MVHEIF_EXT))

#define MVHEIF_GET_VER(v) (((v)>>12))

#define MVHEIF_GET_MJR(v) (((v)>>22)&0x3FF)

#define MVHEIF_GET_MNR(v) (((v)>>12)&0x3FF)

#define MVHEIF_GET_EXT(v) (((v)>> 0)&0xFFF)

enum mvhe_pixfmt {
	MVHE_PIXFMT_NV12=0,
	MVHE_PIXFMT_NV21,
	MVHE_PIXFMT_YUYV,
	MVHE_PIXFMT_YVYU,
};

#define MVHE_HEVC_PROFILE_MAIN 1
#define MVHE_HEVC_PROFILE_MAIN10 2
#define MVHE_HEVC_LEVEL_1 30
#define MVHE_HEVC_LEVEL_2 60
#define MVHE_HEVC_LEVEL_2_1 63
#define MVHE_HEVC_LEVEL_3 90
#define MVHE_HEVC_LEVEL_3_1 93
#define MVHE_HEVC_LEVEL_4 120
#define MVHE_HEVC_LEVEL_4_1 124
#define MVHE_HEVC_LEVEL_5 150
#define MVHE_HEVC_LEVEL_5_1 153
#define MVHE_HEVC_LEVEL_5_2 156
#define MVHE_HEVC_LEVEL_6 180
#define MVHE_HEVC_LEVEL_6_1 183
#define MVHE_HEVC_LEVEL_6_2 186
#define MVHE_FLAGS_CMPRY (1<< 0)
#define MVHE_FLAGS_COMPR (MVHE_FLAGS_CMPRY)

typedef union mvhe_parm {
	enum mvhe_parm_e {
		MVHE_PARM_IDX=0,
		MVHE_PARM_RES,
		MVHE_PARM_FPS,
		MVHE_PARM_GOP,
		MVHE_PARM_BPS,
		MVHE_PARM_HEVC,
		MVHE_PARM_VUI,
		MVHE_PARM_LTR,
		MVHE_PARM_PEN,
	} type;

	struct mvhe_parm_idx {
		enum mvhe_parm_e i_type;
		unsigned int i_stream;
	} idx;

	struct mvhe_parm_res {
		enum mvhe_parm_e i_type;
		int i_pict_w;
		int i_pict_h;
		enum mvhe_pixfmt i_pixfmt;
		int i_outlen;
		int i_flags;
#define STREAM_ID_DEFAULT 0xFFFF
		int i_strid;
	} res;

	struct mvhe_parm_fps {
		enum mvhe_parm_e i_type;
		int i_num;
		int i_den;
	} fps;

	struct mvhe_parm_gop {
		enum mvhe_parm_e i_type;
		int i_pframes;
		int i_bframes;
	} gop;

	struct mvhe_parm_bps {
		enum mvhe_parm_e i_type;
		int i_method;
		int i_ref_qp;
		int i_bps;
	} bps;

	struct mvhe_parm_hevc {
		enum mvhe_parm_e i_type;
		unsigned short i_profile;
		unsigned short i_level;
		unsigned char i_log2_max_cb_size;
		unsigned char i_log2_min_cb_size;
		unsigned char i_log2_max_tr_size;
		unsigned char i_log2_min_tr_size;
		unsigned char i_tr_depth_intra;
		unsigned char i_tr_depth_inter;
		unsigned char b_scaling_list_enable;
		unsigned char b_ctu_qp_delta_enable;
		unsigned char b_sao_enable;
		signed char i_cqp_offset;
		unsigned char b_strong_intra_smoothing;
		unsigned char b_constrained_intra_pred;
		unsigned char b_deblocking_override_enable;
		unsigned char b_deblocking_disable;
		signed char i_tc_offset_div2;
		signed char i_beta_offset_div2;
	} hevc;

	struct mvhe_parm_vui {
		enum mvhe_parm_e i_type;
		int b_video_full_range;
		int b_timing_info_pres;
	} vui;

	struct mvhe_parm_ltr {
		enum mvhe_parm_e i_type;
		int b_long_term_reference;
		int b_enable_pred;
		int i_ltr_period;
	} ltr;

	unsigned char byte[64];
} mvhe_parm;

typedef union mvhe_ctrl {
	enum mvhe_ctrl_e {
		MVHE_CTRL_SEQ=0,
		MVHE_CTRL_HEVC,
		MVHE_CTRL_ROI,
		MVHE_CTRL_SPL,
		MVHE_CTRL_DBK,
		MVHE_CTRL_BAC,
		MVHE_CTRL_LTR,
	} type;

	struct mvhe_ctrl_seq {
		enum mvhe_ctrl_e i_type;
		enum mvhe_pixfmt i_pixfmt;
		short i_pixelw;
		short i_pixelh;
		short n_fps;
		short d_fps;
	} seq;

	struct mvhe_ctrl_hevc {
		enum mvhe_ctrl_e i_type;
		unsigned short i_profile;
		unsigned short i_level;
		unsigned char i_log2_max_cb_size;
		unsigned char i_log2_min_cb_size;
		unsigned char i_log2_max_tr_size;
		unsigned char i_log2_min_tr_size;
		unsigned char i_tr_depth_intra;
		unsigned char i_tr_depth_inter;
		unsigned char b_scaling_list_enable;
		unsigned char b_ctu_qp_delta_enable;
		unsigned char b_sao_enable;
		signed char i_cqp_offset;
		unsigned char b_strong_intra_smoothing;
		unsigned char b_constrained_intra_pred;
		unsigned char b_deblocking_override_enable;
		unsigned char b_deblocking_disable;
		signed char i_tc_offset_div2;
		signed char i_beta_offset_div2;
	} hevc;

	struct mvhe_ctrl_roi {
		enum mvhe_ctrl_e i_type;
		short i_index;
		short i_dqp;
		unsigned short i_cbx;
		unsigned short i_cby;
		unsigned short i_cbw;
		unsigned short i_cbh;
	} roi;

	struct mvhe_ctrl_spl {
		enum mvhe_ctrl_e i_type;
		int i_rows;
		int i_bits;
	} spl;

	struct mvhe_ctrl_dbk {
		enum mvhe_ctrl_e i_type;
		unsigned char b_override;
		unsigned char b_disable;
		signed char i_tc_offset_div2;
		signed char i_beta_offset_div2;
	} dbk;

	struct mvhe_ctrl_bac {
		enum mvhe_ctrl_e i_type;
		int b_init;
	} bac;

	struct mvhe_ctrl_ltr {
		enum mvhe_ctrl_e i_type;
		int b_enable_pred;
		int i_ltr_period;
	} ltr;

	unsigned char byte[64];
} mvhe_ctrl;

#define MVHE_FLAGS_IDR (1<< 0)
#define MVHE_FLAGS_DISPOSABLE (1<< 1)
#define MVHE_FLAGS_NIGHT_MODE (1<< 2)
#define MVHE_FLAGS_LTR_PFRAME (1<< 4)
#define MVHE_FLAGS_SOP (1<<30)
#define MVHE_FLAGS_EOP (1<<31)
#define MVHE_MEMORY_USER (0)
#define MVHE_MEMORY_MMAP (1)

typedef struct mvhe_buff {
	int i_index;
	int i_flags;
	short i_memory;
	short i_width;
	short i_height;
	short i_stride;
	long long i_timecode;
	struct {
		unsigned char b_override;
		unsigned char b_disable;
		signed char i_tc_offset_div2;
		signed char i_beta_offset_div2;
	} deblock;
	int i_motion;
	int i_others;
	int i_planes;
	struct {
		union {
			unsigned long long phys;
			void* uptr;
		} mem;
		int i_bias;
		int i_size;
		int i_used;
	} planes[2];
} mvhe_buff;

#endif
