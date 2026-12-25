/*
 *  Copyright (c) 2011 The WebRTC project authors. All Rights Reserved.
 *
 *  Use of this source code is governed by a BSD-style license
 *  that can be found in the LICENSE file in the root of the source
 *  tree. An additional intellectual property rights grant can be found
 *  in the file PATENTS.  All contributing project authors may
 *  be found in the AUTHORS file in the root of the source tree.
 */

#ifndef WEBRTC_SPL_H_
#define WEBRTC_SPL_H_

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define WEBRTC_SPL_WORD16_MAX 32767
#define WEBRTC_SPL_MUL(a, b) ((int32_t)((int32_t)(a) * (int32_t)(b)))

#define RTC_DCHECK(condition) ((void)0)
#define RTC_DCHECK_GT(a, b) ((void)0)
#define RTC_DCHECK_LE(a, b) ((void)0)
#define RTC_DCHECK_LT(a, b) ((void)0)

static __inline int WebRtcSpl_CountLeadingZeros32(uint32_t n) {
  return n == 0 ? 32 : __builtin_clz(n);
}

static __inline int16_t WebRtcSpl_GetSizeInBits(uint32_t n) {
  return 32 - WebRtcSpl_CountLeadingZeros32(n);
}

static __inline int16_t WebRtcSpl_NormW32(int32_t a) {
  return a == 0 ? 0 : WebRtcSpl_CountLeadingZeros32(a < 0 ? ~a : a) - 1;
}

static __inline int16_t WebRtcSpl_NormU32(uint32_t a) {
  return a == 0 ? 0 : WebRtcSpl_CountLeadingZeros32(a);
}

static __inline int32_t WebRtcSpl_DivW32W16(int32_t num, int16_t den) {
  // Guard against division with 0
  if (den != 0) {
    return (int32_t)(num / den);
  } else {
    return (int32_t)0x7FFFFFFF;
  }
}

static __inline int16_t WebRtcSpl_GetScalingSquare(int16_t* in_vector,
                                                   size_t in_vector_length,
                                                   size_t times) {
  int16_t nbits = WebRtcSpl_GetSizeInBits((uint32_t)times);
  size_t i;
  int16_t smax = -1;
  int16_t sabs;
  int16_t *sptr = in_vector;
  int16_t t;
  size_t looptimes = in_vector_length;

  for (i = looptimes; i > 0; i--) {
    sabs = (*sptr > 0 ? *sptr++ : -*sptr++);
    smax = (sabs > smax ? sabs : smax);
  }
  t = WebRtcSpl_NormW32(WEBRTC_SPL_MUL(smax, smax));

  if (smax == 0) {
    return 0;  // Since norm(0) returns 0
  } else {
    return (t > nbits) ? 0 : nbits - t;
  }
}

static __inline int32_t WebRtcSpl_Energy(int16_t* vector,
                                         size_t vector_length,
                                         int* scale_factor) {
  int32_t en = 0;
  size_t i;
  int scaling =
      WebRtcSpl_GetScalingSquare(vector, vector_length, vector_length);
  size_t looptimes = vector_length;
  int16_t *vectorptr = vector;

  for (i = 0; i < looptimes; i++) {
    en += (*vectorptr * *vectorptr) >> scaling;
    vectorptr++;
  }
  *scale_factor = scaling;

  return en;
}

#endif  // WEBRTC_SPL_H_
