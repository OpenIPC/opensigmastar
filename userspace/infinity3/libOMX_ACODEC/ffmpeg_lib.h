/*
  FFmpeg functions of the audio components, looked up at run time

  Copyright (C) 2007-2011 STMicroelectronics
  Copyright (C) 2007-2011 Nokia Corporation and/or its subsidiary(-ies).

  Changed for SigmaStar infinity3

  This library is free software; you can redistribute it and/or modify it under
  the terms of the GNU Lesser General Public License as published by the Free
  Software Foundation; either version 2.1 of the License, or (at your option)
  any later version.

  This library is distributed in the hope that it will be useful, but WITHOUT
  ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
  FOR A PARTICULAR PURPOSE.  See the GNU Lesser General Public License for more
  details.

  You should have received a copy of the GNU Lesser General Public License
  along with this library; if not, write to the Free Software Foundation, Inc.,
  51 Franklin St, Fifth Floor, Boston, MA
  02110-1301  USA

*/

#ifndef __FFMPEG_LIB_H__
#define __FFMPEG_LIB_H__

#include "ffmpeg_api.h"
#include "omxcore.h"

#pragma GCC visibility push(hidden)
extern void (*ff_avcodec_register_all)(void);
extern AVCodec *(*ff_avcodec_find_decoder)(enum AVCodecID id);
extern AVCodecContext *(*ff_avcodec_alloc_context3)(const AVCodec *codec);
extern int (*ff_avcodec_open2)(AVCodecContext *avctx, const AVCodec *codec, AVDictionary **options);
extern int (*ff_avcodec_close)(AVCodecContext *avctx);
extern void (*ff_avcodec_get_frame_defaults)(AVFrame *frame);
extern int (*ff_avcodec_decode_audio4)(AVCodecContext *avctx, AVFrame *frame, int *got_frame_ptr, const AVPacket *avpkt);
extern void (*ff_av_init_packet)(AVPacket *pkt);
extern int (*ff_av_samples_get_buffer_size)(int *linesize, int nb_channels, int nb_samples, enum AVSampleFormat sample_fmt, int align);
extern int64_t (*ff_av_get_default_channel_layout)(int nb_channels);
extern void (*ff_av_free)(void *ptr);
extern void (*ff_av_register_all)(void);
extern void (*ff_swr_free)(SwrContext **s);
extern SwrContext *(*ff_swr_alloc_set_opts)(SwrContext *s, int64_t out_ch_layout, enum AVSampleFormat out_sample_fmt, int out_sample_rate, int64_t in_ch_layout, enum AVSampleFormat in_sample_fmt, int in_sample_rate, int log_offset, void *log_ctx);
extern int (*ff_swr_init)(SwrContext *s);
extern int (*ff_swr_convert)(SwrContext *s, uint8_t **out, int out_count, const uint8_t **in, int in_count);
extern void (*ff_version_print)(void);
extern AVCodec *(*ff_avcodec_find_encoder)(enum AVCodecID id);
extern int (*ff_avcodec_fill_audio_frame)(AVFrame *frame, int nb_channels, enum AVSampleFormat sample_fmt, const uint8_t *buf, int buf_size, int align);
extern int (*ff_avcodec_encode_audio2)(AVCodecContext *avctx, AVPacket *avpkt, const AVFrame *frame, int *got_packet_ptr);
extern int (*ff_av_sample_fmt_is_planar)(enum AVSampleFormat sample_fmt);
extern int (*ff_av_get_bytes_per_sample)(enum AVSampleFormat sample_fmt);
extern enum AVSampleFormat (*ff_av_get_packed_sample_fmt)(enum AVSampleFormat sample_fmt);
extern void (*ff_av_dict_free)(AVDictionary **m);
extern int (*ff_av_dict_set)(AVDictionary **pm, const char *key, const char *value, int flags);
extern AVDictionaryEntry *(*ff_av_dict_get)(AVDictionary *m, const char *key, const AVDictionaryEntry *prev, int flags);

OMX_ERRORTYPE OMX_ffmpegDecLibLoad(OMX_COMPONENTTYPE *openmaxStandComp);
OMX_ERRORTYPE OMX_ffmpegDecLibUnload(OMX_COMPONENTTYPE *openmaxStandComp);
OMX_ERRORTYPE OMX_ffmpegEncLibLoad(OMX_COMPONENTTYPE *openmaxStandComp);
OMX_ERRORTYPE OMX_ffmpegEncLibUnload(OMX_COMPONENTTYPE *openmaxStandComp);
#pragma GCC visibility pop

#endif
