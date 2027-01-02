#include <stddef.h>

#include "vdec_framing.h"

typedef enum
{
    VIDEO_STREAM_TYPE_H264,
    VIDEO_STREAM_TYPE_H265,
    VIDEO_STREAM_TYPE_JPEG,
    VIDEO_STREAM_TYPE_MAX,
} VIDEO_STREAM_TYPE_e;

typedef enum
{
    HEVC_NAL_TRAIL_N,
    HEVC_NAL_TRAIL_R,
    HEVC_NAL_TSA_N,
    HEVC_NAL_TSA_R,
    HEVC_NAL_STSA_N,
    HEVC_NAL_STSA_R,
    HEVC_NAL_RADL_N,
    HEVC_NAL_RADL_R,
    HEVC_NAL_RASL_N,
    HEVC_NAL_RASL_R,
    HEVC_NAL_BLA_W_LP = 16,
    HEVC_NAL_BLA_W_RADL,
    HEVC_NAL_BLA_N_LP,
    HEVC_NAL_IDR_W_RADL,
    HEVC_NAL_IDR_N_LP,
    HEVC_NAL_CRA_NUT,
    HEVC_NAL_VPS = 32,
    HEVC_NAL_SPS,
    HEVC_NAL_PPS,
    HEVC_NAL_AUD,
    HEVC_NAL_EOS_NUT,
    HEVC_NAL_EOB_NUT,
    HEVC_NAL_FD_NUT,
    HEVC_NAL_SEI_PREFIX,
    HEVC_NAL_SEI_SUFFIX,
    HEVC_NAL_UNIT_TYPE_MAX,
} HEVC_NAL_UNIT_TYPE_e;

typedef enum
{
    AVC_NAL_PB = 1,
    AVC_NAL_IDR = 5,
    AVC_NAL_SPS = 7,
    AVC_NAL_PPS,
    AVC_NAL_AUD,
    AVC_NAL_MAX,
} AVC_NAL_UNIT_TYPE_e;

static long int _frm_number;

unsigned int get_next_frame_start_position(unsigned char *pu8FrmBuf, unsigned int u32FrmLen,
                                           unsigned char u8StreamType, unsigned char *pu8StartAlign)
{
    unsigned char *pu8CurPos = NULL;
    unsigned char *pu8EndPos = NULL;
    VIDEO_STREAM_TYPE_e eStreamType = u8StreamType;

    if (u32FrmLen < 5)
    {
        *pu8StartAlign = 0;
        return 0;
    }
    if (eStreamType == VIDEO_STREAM_TYPE_H265)
    {
        pu8EndPos = pu8FrmBuf + u32FrmLen - 5;
        *pu8StartAlign = pu8FrmBuf[0] == 0 && pu8FrmBuf[1] == 0 && pu8FrmBuf[2] == 0 && pu8FrmBuf[3] == 1;
    }
    else if (eStreamType == VIDEO_STREAM_TYPE_H264)
    {
        pu8EndPos = pu8FrmBuf + u32FrmLen - 5;
        *pu8StartAlign = pu8FrmBuf[0] == 0 && pu8FrmBuf[1] == 0 && pu8FrmBuf[2] == 0 && pu8FrmBuf[3] == 1;
    }
    else if (eStreamType == VIDEO_STREAM_TYPE_JPEG)
    {
        pu8EndPos = pu8FrmBuf + u32FrmLen - 3;
        *pu8StartAlign = pu8FrmBuf[0] == 0xff && pu8FrmBuf[1] == 0xd8;
    }
    pu8CurPos = pu8FrmBuf + 1;
    while (pu8CurPos < pu8EndPos)
    {
        if (eStreamType == VIDEO_STREAM_TYPE_H265)
        {
            HEVC_NAL_UNIT_TYPE_e eType = HEVC_NAL_UNIT_TYPE_MAX;

            if (pu8CurPos[0] != 0 || pu8CurPos[1] != 0 || pu8CurPos[2] != 0 || pu8CurPos[3] != 1)
            {
                pu8CurPos++;
                continue;
            }
            eType = (unsigned char)(pu8CurPos[4] >> 1) & 0x3f;
            if (eType == HEVC_NAL_IDR_W_RADL || eType == HEVC_NAL_TRAIL_R)
            {
                _frm_number++;
                return pu8CurPos - pu8FrmBuf;
            }
            else if (eType == HEVC_NAL_SPS || eType == HEVC_NAL_PPS || eType == HEVC_NAL_AUD || eType == HEVC_NAL_VPS)
            {
                return pu8CurPos - pu8FrmBuf;
            }
            pu8CurPos++;
        }
        else if (eStreamType == VIDEO_STREAM_TYPE_H264)
        {
            AVC_NAL_UNIT_TYPE_e eType = AVC_NAL_MAX;

            if (pu8CurPos[0] != 0 || pu8CurPos[1] != 0 || pu8CurPos[2] != 0 || pu8CurPos[3] != 1)
            {
                pu8CurPos++;
                continue;
            }
            eType = pu8CurPos[4] & 0x1f;
            if (eType == AVC_NAL_PB || eType == AVC_NAL_IDR)
            {
                _frm_number++;
                return pu8CurPos - pu8FrmBuf;
            }
            else if (eType == AVC_NAL_SPS || eType == AVC_NAL_PPS || eType == AVC_NAL_AUD)
            {
                return pu8CurPos - pu8FrmBuf;
            }
            pu8CurPos++;
        }
        else if (eStreamType == VIDEO_STREAM_TYPE_JPEG)
        {
            if (pu8CurPos[0] != 0xff || pu8CurPos[1] != 0xd8)
            {
                pu8CurPos++;
                continue;
            }
            return pu8CurPos - pu8FrmBuf;
        }
    }
    return 0;
}
