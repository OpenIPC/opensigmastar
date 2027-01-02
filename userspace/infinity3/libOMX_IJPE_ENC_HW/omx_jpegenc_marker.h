#ifndef _OMX_JPEGENC_MARKER_H_
#define _OMX_JPEGENC_MARKER_H_

#include <stdbool.h>
#include <linux/types.h>
#include "list.h"

typedef enum
{
    JPEG_MARKER_SOF0 = 0xffc0,
    JPEG_MARKER_SOF1 = 0xffc1,
    JPEG_MARKER_SOF2 = 0xffc2,
    JPEG_MARKER_SOF3 = 0xffc3,
    JPEG_MARKER_SOF5 = 0xffc5,
    JPEG_MARKER_SOF6 = 0xffc6,
    JPEG_MARKER_SOF7 = 0xffc7,
    JPEG_MARKER_JPG = 0xffc8,
    JPEG_MARKER_SOF9 = 0xffc9,
    JPEG_MARKER_SOF10 = 0xffca,
    JPEG_MARKER_SOF11 = 0xffcb,
    JPEG_MARKER_SOF13 = 0xffcd,
    JPEG_MARKER_SOF14 = 0xffce,
    JPEG_MARKER_SOF15 = 0xffcf,
    JPEG_MARKER_DHT = 0xffc4,
    JPEG_MARKER_DAC = 0xffcc,
    JPEG_MARKER_RST0 = 0xffd0,
    JPEG_MARKER_RST1 = 0xffd1,
    JPEG_MARKER_RST2 = 0xffd2,
    JPEG_MARKER_RST3 = 0xffd3,
    JPEG_MARKER_RST4 = 0xffd4,
    JPEG_MARKER_RST5 = 0xffd5,
    JPEG_MARKER_RST6 = 0xffd6,
    JPEG_MARKER_RST7 = 0xffd7,
    JPEG_MARKER_SOI = 0xffd8,
    JPEG_MARKER_EOI = 0xffd9,
    JPEG_MARKER_SOS = 0xffda,
    JPEG_MARKER_DQT = 0xffdb,
    JPEG_MARKER_DNL = 0xffdc,
    JPEG_MARKER_DRI = 0xffdd,
    JPEG_MARKER_DHP = 0xffde,
    JPEG_MARKER_EXP = 0xffdf,
    JPEG_MARKER_APP0 = 0xffe0,
    JPEG_MARKER_APP1 = 0xffe1,
    JPEG_MARKER_APP2 = 0xffe2,
    JPEG_MARKER_APP3 = 0xffe3,
    JPEG_MARKER_APP4 = 0xffe4,
    JPEG_MARKER_APP5 = 0xffe5,
    JPEG_MARKER_APP6 = 0xffe6,
    JPEG_MARKER_APP7 = 0xffe7,
    JPEG_MARKER_APP8 = 0xffe8,
    JPEG_MARKER_APP9 = 0xffe9,
    JPEG_MARKER_APP10 = 0xffea,
    JPEG_MARKER_APP11 = 0xffeb,
    JPEG_MARKER_APP12 = 0xffec,
    JPEG_MARKER_APP13 = 0xffed,
    JPEG_MARKER_APP14 = 0xffee,
    JPEG_MARKER_APP15 = 0xffef,
    JPEG_MARKER_JPG0 = 0xfff0,
    JPEG_MARKER_JPG8 = 0xfff8,
    JPEG_MARKER_JPG13 = 0xfffd,
    JPEG_MARKER_COM = 0xfffe,
} JPEG_MARKER_TYPE;

void omx_jpegenc_marker_init(struct list_head *head);
void omx_jpegenc_marker_release(struct list_head *head);
void *omx_jpegenc_marker_create_app_n(struct list_head *head, JPEG_MARKER_TYPE type, __u16 size);
int omx_jpegenc_marker_size(struct list_head *head);
int omx_jpegenc_marker_dump(struct list_head *head, __u8 *data);
bool omx_jpegenc_marker_create_baseline(struct list_head *head, bool yuv422, __u16 width, __u16 height, __u16 *dqt_table_y, __u16 *dqt_table_c, __u16 dqt_scale);

#endif
