/*
 * What the audio codec components need of FFmpeg's (libavcodec 55, libavutil 52, libswresample 0) interface,
 * as built into the libffmpeg.so the firmware ships. The names and structures are FFmpeg's:
 * LGPL 2.1 or later, https://ffmpeg.org.
 */
#ifndef FFMPEG_API_H
#define FFMPEG_API_H

#include <stdint.h>

enum AVCodecID {
    AV_CODEC_ID_NONE = 0,
    AV_CODEC_ID_FIRST_AUDIO = 0x10000,
    AV_CODEC_ID_PCM_MULAW = 0x10006,
    AV_CODEC_ID_PCM_ALAW = 0x10007,
    AV_CODEC_ID_ADPCM_IMA_WAV = 0x11001,
    AV_CODEC_ID_ADPCM_G726 = 0x1100b,
    AV_CODEC_ID_AMR_NB = 0x12000,
    AV_CODEC_ID_AMR_WB = 0x12001,
    AV_CODEC_ID_AAC = 0x15002,
    AV_CODEC_ID_OPUS = 0x4f505553,
};

enum AVSampleFormat {
    AV_SAMPLE_FMT_NONE = -1,
    AV_SAMPLE_FMT_U8 = 0,
    AV_SAMPLE_FMT_S16 = 1,
    AV_SAMPLE_FMT_S32 = 2,
    AV_SAMPLE_FMT_FLT = 3,
    AV_SAMPLE_FMT_DBL = 4,
    AV_SAMPLE_FMT_U8P = 5,
    AV_SAMPLE_FMT_S16P = 6,
    AV_SAMPLE_FMT_S32P = 7,
    AV_SAMPLE_FMT_FLTP = 8,
    AV_SAMPLE_FMT_DBLP = 9,
    AV_SAMPLE_FMT_NB = 10,
};

struct AVCodecInternal;
struct AVHWAccel;
struct AVPanScan;
typedef struct AVClass AVClass;
typedef struct AVBufferRef AVBufferRef;
typedef struct AVCodecDescriptor AVCodecDescriptor;
typedef struct AVDictionary AVDictionary;
typedef struct AVFrameSideData AVFrameSideData;
typedef struct AVCodec AVCodec;
typedef struct RcOverride RcOverride;
typedef struct SwrContext SwrContext;

struct AVRational {
    int num;
    int den;
};
typedef struct AVRational AVRational;

struct AVDictionaryEntry {
    char *key;
    char *value;
};
typedef struct AVDictionaryEntry AVDictionaryEntry;

struct AVPacket {
    AVBufferRef *buf;
    int64_t pts;
    int64_t dts;
    uint8_t *data;
    int size;
    int stream_index;
    int flags;
    void *side_data;
    int side_data_elems;
    int duration;
    void (*destruct)(struct AVPacket *);
    void *priv;
    int64_t pos;
    int64_t convergence_duration;
};
typedef struct AVPacket AVPacket;

struct AVFrame {
    uint8_t *data[8];
    int linesize[8];
    uint8_t **extended_data;
    int width;
    int height;
    int nb_samples;
    int format;
    int key_frame;
    int pict_type;
    uint8_t *base[8];
    AVRational sample_aspect_ratio;
    int64_t pts;
    int64_t pkt_pts;
    int64_t pkt_dts;
    int coded_picture_number;
    int display_picture_number;
    int quality;
    int reference;
    int8_t *qscale_table;
    int qstride;
    int qscale_type;
    uint8_t *mbskip_table;
    int16_t (*motion_val[2])[2];
    uint32_t *mb_type;
    short *dct_coeff;
    int8_t *ref_index[2];
    void *opaque;
    uint64_t error[8];
    int type;
    int repeat_pict;
    int interlaced_frame;
    int top_field_first;
    int palette_has_changed;
    int buffer_hints;
    struct AVPanScan *pan_scan;
    int64_t reordered_opaque;
    void *hwaccel_picture_private;
    struct AVCodecContext *owner;
    void *thread_opaque;
    uint8_t motion_subsample_log2;
    int sample_rate;
    uint64_t channel_layout;
    AVBufferRef *buf[8];
    AVBufferRef **extended_buf;
    int nb_extended_buf;
    AVFrameSideData **side_data;
    int nb_side_data;
    int64_t best_effort_timestamp;
    int64_t pkt_pos;
    int64_t pkt_duration;
    AVDictionary *metadata;
    int decode_error_flags;
    int channels;
    int pkt_size;
    AVBufferRef *qp_table_buf;
};
typedef struct AVFrame AVFrame;

struct AVCodecContext {
    const AVClass *av_class;
    int log_level_offset;
    int codec_type;
    const struct AVCodec *codec;
    char codec_name[32];
    enum AVCodecID codec_id;
    unsigned int codec_tag;
    unsigned int stream_codec_tag;
    void *priv_data;
    struct AVCodecInternal *internal;
    void *opaque;
    int bit_rate;
    int bit_rate_tolerance;
    int global_quality;
    int compression_level;
    int flags;
    int flags2;
    uint8_t *extradata;
    int extradata_size;
    AVRational time_base;
    int ticks_per_frame;
    int delay;
    int width;
    int height;
    int coded_width;
    int coded_height;
    int gop_size;
    int pix_fmt;
    int me_method;
    void (*draw_horiz_band)(struct AVCodecContext *, const AVFrame *, int *, int, int, int);
    int (*get_format)(struct AVCodecContext *, const int *);
    int max_b_frames;
    float b_quant_factor;
    int rc_strategy;
    int b_frame_strategy;
    float b_quant_offset;
    int has_b_frames;
    int mpeg_quant;
    float i_quant_factor;
    float i_quant_offset;
    float lumi_masking;
    float temporal_cplx_masking;
    float spatial_cplx_masking;
    float p_masking;
    float dark_masking;
    int slice_count;
    int prediction_method;
    int *slice_offset;
    AVRational sample_aspect_ratio;
    int me_cmp;
    int me_sub_cmp;
    int mb_cmp;
    int ildct_cmp;
    int dia_size;
    int last_predictor_count;
    int pre_me;
    int me_pre_cmp;
    int pre_dia_size;
    int me_subpel_quality;
    int dtg_active_format;
    int me_range;
    int intra_quant_bias;
    int inter_quant_bias;
    int slice_flags;
    int xvmc_acceleration;
    int mb_decision;
    uint16_t *intra_matrix;
    uint16_t *inter_matrix;
    int scenechange_threshold;
    int noise_reduction;
    int me_threshold;
    int mb_threshold;
    int intra_dc_precision;
    int skip_top;
    int skip_bottom;
    float border_masking;
    int mb_lmin;
    int mb_lmax;
    int me_penalty_compensation;
    int bidir_refine;
    int brd_scale;
    int keyint_min;
    int refs;
    int chromaoffset;
    int scenechange_factor;
    int mv0_threshold;
    int b_sensitivity;
    int color_primaries;
    int color_trc;
    int colorspace;
    int color_range;
    int chroma_sample_location;
    int slices;
    int field_order;
    int sample_rate;
    int channels;
    enum AVSampleFormat sample_fmt;
    int frame_size;
    int frame_number;
    int block_align;
    int cutoff;
    int request_channels;
    uint64_t channel_layout;
    uint64_t request_channel_layout;
    int audio_service_type;
    enum AVSampleFormat request_sample_fmt;
    int (*get_buffer)(struct AVCodecContext *, AVFrame *);
    void (*release_buffer)(struct AVCodecContext *, AVFrame *);
    int (*reget_buffer)(struct AVCodecContext *, AVFrame *);
    int (*get_buffer2)(struct AVCodecContext *, AVFrame *, int);
    int refcounted_frames;
    float qcompress;
    float qblur;
    int qmin;
    int qmax;
    int max_qdiff;
    float rc_qsquish;
    float rc_qmod_amp;
    int rc_qmod_freq;
    int rc_buffer_size;
    int rc_override_count;
    RcOverride *rc_override;
    const char *rc_eq;
    int rc_max_rate;
    int rc_min_rate;
    float rc_buffer_aggressivity;
    float rc_initial_cplx;
    float rc_max_available_vbv_use;
    float rc_min_vbv_overflow_use;
    int rc_initial_buffer_occupancy;
    int coder_type;
    int context_model;
    int lmin;
    int lmax;
    int frame_skip_threshold;
    int frame_skip_factor;
    int frame_skip_exp;
    int frame_skip_cmp;
    int trellis;
    int min_prediction_order;
    int max_prediction_order;
    int64_t timecode_frame_start;
    void (*rtp_callback)(struct AVCodecContext *, void *, int, int);
    int rtp_payload_size;
    int mv_bits;
    int header_bits;
    int i_tex_bits;
    int p_tex_bits;
    int i_count;
    int p_count;
    int skip_count;
    int misc_bits;
    int frame_bits;
    char *stats_out;
    char *stats_in;
    int workaround_bugs;
    int strict_std_compliance;
    int error_concealment;
    int debug;
    int debug_mv;
    int err_recognition;
    int64_t reordered_opaque;
    struct AVHWAccel *hwaccel;
    void *hwaccel_context;
    uint64_t error[8];
    int dct_algo;
    int idct_algo;
    int bits_per_coded_sample;
    int bits_per_raw_sample;
    int lowres;
    AVFrame *coded_frame;
    int thread_count;
    int thread_type;
    int active_thread_type;
    int thread_safe_callbacks;
    int (*execute)(struct AVCodecContext *, int (*)(struct AVCodecContext *, void *), void *, int *, int, int);
    int (*execute2)(struct AVCodecContext *, int (*)(struct AVCodecContext *, void *, int, int), void *, int *, int);
    void *thread_opaque;
    int nsse_weight;
    int profile;
    int level;
    int skip_loop_filter;
    int skip_idct;
    int skip_frame;
    uint8_t *subtitle_header;
    int subtitle_header_size;
    int error_rate;
    AVPacket *pkt;
    uint64_t vbv_delay;
    AVRational pkt_timebase;
    const AVCodecDescriptor *codec_descriptor;
    int64_t pts_correction_num_faulty_pts;
    int64_t pts_correction_num_faulty_dts;
    int64_t pts_correction_last_pts;
    int64_t pts_correction_last_dts;
    char *sub_charenc;
    int sub_charenc_mode;
};
typedef struct AVCodecContext AVCodecContext;

#define CODEC_FLAG_EMU_EDGE 0x4000
#define CODEC_FLAG_GLOBAL_HEADER 0x00400000
#define FF_BUG_AUTODETECT 1
#define FF_COMPLIANCE_STRICT 1
#define AV_PKT_FLAG_KEY 1

#endif
