#ifndef _MDRV_MMFE_ST_H_
#define _MDRV_MMFE_ST_H_

#define MMFEIF_MAJ 1
#define MMFEIF_MIN 2
#define MMFEIF_EXT 1

#define MMFEIF_VERSION_ID ((MMFEIF_MAJ<<22)|(MMFEIF_MIN<<12)|(MMFEIF_EXT))

#define MMFEIF_GET_VER(v) (((v)>>12))

#define MMFEIF_GET_MJR(v) (((v)>>22)&0x3FF)

#define MMFEIF_GET_MNR(v) (((v)>>12)&0x3FF)

#define MMFEIF_GET_EXT(v) (((v)>> 0)&0xFFF)

enum mmfe_pixfmt {
	MMFE_PIXFMT_NV12=0,
	MMFE_PIXFMT_NV21,
	MMFE_PIXFMT_YUYV,
	MMFE_PIXFMT_YVYU,
};

enum mmfe_subpel {
	MMFE_SUBPEL_INT=0,
	MMFE_SUBPEL_HALF,
	MMFE_SUBPEL_QUATER,
};

#define MMFE_MVBLK_4x4 (1<<0)
#define MMFE_MVBLK_8x4 (1<<1)
#define MMFE_MVBLK_4x8 (1<<2)
#define MMFE_MVBLK_8x8 (1<<3)
#define MMFE_MVBLK_16x8 (1<<4)
#define MMFE_MVBLK_8x16 (1<<5)
#define MMFE_MVBLK_16x16 (1<<6)
#define MMFE_MVBLK_SKIP (1<<7)
#define MMFE_AVC_PROFILE_BP 66
#define MMFE_AVC_PROFILE_MP 77
#define MMFE_AVC_LEVEL_3 30
#define MMFE_AVC_LEVEL_31 31
#define MMFE_AVC_LEVEL_32 32
#define MMFE_AVC_LEVEL_4 40

typedef union mmfe_parm {
	enum mmfe_parm_e {
		MMFE_PARM_IDX = 0,
		MMFE_PARM_RES,
		MMFE_PARM_FPS,
		MMFE_PARM_GOP,
		MMFE_PARM_BPS,
		MMFE_PARM_MOT,
		MMFE_PARM_AVC,
		MMFE_PARM_VUI,
		MMFE_PARM_LTR,
	} type;

	struct mmfe_parm_idx {
		enum mmfe_parm_e i_type;
		int i_stream;
	} idx;

	struct mmfe_parm_res {
		enum mmfe_parm_e i_type;
		int i_pict_w;
		int i_pict_h;
		enum mmfe_pixfmt i_pixfmt;
		int i_outlen;
		int i_flags;
#define STREAM_ID_DEFAULT 0xFFFF
		int i_strid;
	} res;

	struct mmfe_parm_fps {
		enum mmfe_parm_e i_type;
		int i_num;
		int i_den;
	} fps;

	struct mmfe_parm_mot {
		enum mmfe_parm_e i_type;
		int i_dmv_x;
		int i_dmv_y;
		enum mmfe_subpel i_subpel;
		unsigned int i_mvblks[2];
	} mot;

	struct mmfe_parm_gop {
		enum mmfe_parm_e i_type;
		int i_pframes;
		int i_bframes;
	} gop;

	struct mmfe_parm_bps {
		enum mmfe_parm_e i_type;
		int i_method;
		int i_ref_qp;
		int i_bps;
	} bps;

	struct mmfe_parm_avc {
		enum mmfe_parm_e i_type;
		unsigned short i_profile;
		unsigned short i_level;
		unsigned char i_num_ref_frames;
		unsigned char i_poc_type;
		unsigned char b_cabac;
		unsigned char b_constrained_intra_pred;
		unsigned char b_deblock_filter_control;
		unsigned char i_disable_deblocking_idc;
		signed char i_alpha_c0_offset;
		signed char i_beta_offset;
	} avc;

	struct mmfe_parm_vui {
		enum mmfe_parm_e i_type;
		int b_video_full_range;
		int b_timing_info_pres;
	} vui;

	struct mmfe_parm_ltr {
		enum mmfe_parm_e i_type;
		int b_long_term_reference;
		int b_enable_pred;
		int i_ltr_period;
	} ltr;

	unsigned char byte[64];
} mmfe_parm;

typedef union mmfe_ctrl {
	enum mmfe_ctrl_e {
		MMFE_CTRL_SEQ = 0,
		MMFE_CTRL_AVC,
		MMFE_CTRL_ROI,
		MMFE_CTRL_SPL,
		MMFE_CTRL_LTR,
	} type;

	struct mmfe_ctrl_seq {
		enum mmfe_ctrl_e i_type;
		enum mmfe_pixfmt i_pixfmt;
		short i_pixelw;
		short i_pixelh;
		short n_fps;
		short d_fps;
	} seq;

	struct mmfe_ctrl_avc {
		enum mmfe_ctrl_e i_type;
		unsigned short i_profile;
		unsigned short i_level;
		unsigned char i_num_ref_frames;
		unsigned char i_poc_type;
		unsigned char b_cabac;
		unsigned char b_constrained_intra_pred;
		unsigned char b_deblock_filter_control;
		unsigned char i_disable_deblocking_idc;
		signed char i_alpha_c0_offset;
		signed char i_beta_offset;
	} avc;

	struct mmfe_ctrl_roi {
		enum mmfe_ctrl_e i_type;
		short i_index;
		short i_dqp;
		unsigned short i_mbx;
		unsigned short i_mby;
		unsigned short i_mbw;
		unsigned short i_mbh;
	} roi;

	struct mmfe_ctrl_spl {
		enum mmfe_ctrl_e i_type;
		int i_rows;
		int i_bits;
	} spl;

	struct mmfe_ctrl_ltr {
		enum mmfe_ctrl_e i_type;
		int b_enable_pred;
		int i_ltr_period;
	} ltr;

	unsigned char byte[64];
} mmfe_ctrl;

#define MMFE_FLAGS_IDR (1<< 0)
#define MMFE_FLAGS_DISPOSABLE (1<< 1)
#define MMFE_FLAGS_NIGHT_MODE (1<< 2)
#define MMFE_FLAGS_LTR_PFRAME (1<< 4)
#define MMFE_FLAGS_SOP (1<<30)
#define MMFE_FLAGS_EOP (1<<31)
#define MMFE_MEMORY_USER (0)
#define MMFE_MEMORY_MMAP (1)

typedef struct mmfe_buff {
	int i_index;
	int i_flags;
	short i_memory;
	short i_width;
	short i_height;
	short i_stride;
	long long i_timecode;
	int reserved;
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
} mmfe_buff;

#endif
