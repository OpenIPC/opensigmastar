#include <stdio.h>

typedef enum
{
    VIDEO_STREAM_TYPE_H264 = 0,
    VIDEO_STREAM_TYPE_H265,
    VIDEO_STREAM_TYPE_JPEG,
    VIDEO_STREAM_TYPE_MAX
} VIDEO_STREAM_TYPE_e;

typedef enum
{
    HEVC_NAL_TRAIL_N = 0,
    HEVC_NAL_TRAIL_R = 1,
    HEVC_NAL_TSA_N = 2,
    HEVC_NAL_TSA_R = 3,
    HEVC_NAL_STSA_N = 4,
    HEVC_NAL_STSA_R = 5,
    HEVC_NAL_RADL_N = 6,
    HEVC_NAL_RADL_R = 7,
    HEVC_NAL_RASL_N = 8,
    HEVC_NAL_RASL_R = 9,
    HEVC_NAL_BLA_W_LP = 16,
    HEVC_NAL_BLA_W_RADL = 17,
    HEVC_NAL_BLA_N_LP = 18,
    HEVC_NAL_IDR_W_RADL = 19,
    HEVC_NAL_IDR_N_LP = 20,
    HEVC_NAL_CRA_NUT = 21,
    HEVC_NAL_VPS = 32,
    HEVC_NAL_SPS = 33,
    HEVC_NAL_PPS = 34,
    HEVC_NAL_AUD = 35,
    HEVC_NAL_EOS_NUT = 36,
    HEVC_NAL_EOB_NUT = 37,
    HEVC_NAL_FD_NUT = 38,
    HEVC_NAL_SEI_PREFIX = 39,
    HEVC_NAL_SEI_SUFFIX = 40,
    HEVC_NAL_UNIT_TYPE_MAX
} HEVC_NAL_UNIT_TYPE_e;

typedef enum
{
    AVC_NAL_PB = 1,
    AVC_NAL_IDR = 5,
    AVC_NAL_SPS = 7,
    AVC_NAL_PPS = 8,
    AVC_NAL_AUD = 9,
    AVC_NAL_MAX
} AVC_NAL_UNIT_TYPE_e;

#ifdef CHIP_IFORD
/* The library for this chip does not check the length, and takes two slice types only */
#define FRM_LEN_OK(n) 1
#else
#define FRM_LEN_OK(n) (u32FrmLen >= (n))
#endif

static long _frm_number = 0;

unsigned int get_next_frame_start_position(unsigned char *pu8FrmBuf, unsigned int u32FrmLen, unsigned char u8StreamType, unsigned char *pu8StartAlign)
{
    unsigned char *pu8CurPos = NULL;
    unsigned char *pu8EndPos = NULL;
    VIDEO_STREAM_TYPE_e eStreamType = (VIDEO_STREAM_TYPE_e)u8StreamType;

    if (VIDEO_STREAM_TYPE_H265 == eStreamType)
    {
        pu8EndPos = pu8FrmBuf + u32FrmLen - 5;
        *pu8StartAlign = (FRM_LEN_OK(4) && pu8FrmBuf[0] == 0x00 && pu8FrmBuf[1] == 0x00 && pu8FrmBuf[2] == 0x00 && pu8FrmBuf[3] == 0x01) ? 1 : 0;
    }
    else if (VIDEO_STREAM_TYPE_H264 == eStreamType)
    {
        pu8EndPos = pu8FrmBuf + u32FrmLen - 5;
        *pu8StartAlign = (FRM_LEN_OK(4) && pu8FrmBuf[0] == 0x00 && pu8FrmBuf[1] == 0x00 && pu8FrmBuf[2] == 0x00 && pu8FrmBuf[3] == 0x01) ? 1 : 0;
    }
    else if (VIDEO_STREAM_TYPE_JPEG == eStreamType)
    {
        pu8EndPos = pu8FrmBuf + u32FrmLen - 3;
        *pu8StartAlign = (FRM_LEN_OK(2) && pu8FrmBuf[0] == 0xFF && pu8FrmBuf[1] == 0xD8) ? 1 : 0;
    }

    pu8CurPos = pu8FrmBuf + 1;
    while (pu8CurPos < pu8EndPos)
    {
        if (VIDEO_STREAM_TYPE_H265 == eStreamType)
        {
            if (pu8CurPos[0] == 0x00 && pu8CurPos[1] == 0x00 && pu8CurPos[2] == 0x00 && pu8CurPos[3] == 0x01)
            {
                HEVC_NAL_UNIT_TYPE_e eType = (HEVC_NAL_UNIT_TYPE_e)((pu8CurPos[4] & 0x7E) >> 1);

#ifdef CHIP_IFORD
                if (HEVC_NAL_IDR_W_RADL == eType || HEVC_NAL_TRAIL_R == eType)
                {
                    _frm_number++;
                    return pu8CurPos - pu8FrmBuf;
                }
#else
                if (eType < HEVC_NAL_VPS)
                {
                    if (pu8CurPos + 6 < pu8FrmBuf + u32FrmLen && (pu8CurPos[6] & 0x80))
                    {
                        _frm_number++;
                        return pu8CurPos - pu8FrmBuf;
                    }
                }
#endif
                else if (HEVC_NAL_VPS == eType
                    || HEVC_NAL_SPS == eType
                    || HEVC_NAL_PPS == eType
                    || HEVC_NAL_AUD == eType)
                {
                    break;
                }
            }
        }
        else if (VIDEO_STREAM_TYPE_H264 == eStreamType)
        {
            if (pu8CurPos[0] == 0x00 && pu8CurPos[1] == 0x00 && pu8CurPos[2] == 0x00 && pu8CurPos[3] == 0x01)
            {
                AVC_NAL_UNIT_TYPE_e eType = (AVC_NAL_UNIT_TYPE_e)(pu8CurPos[4] & 0x1F);

                if (AVC_NAL_PB == eType || AVC_NAL_IDR == eType)
                {
                    _frm_number++;
                    return pu8CurPos - pu8FrmBuf;
                }
                else if (AVC_NAL_SPS == eType
                    || AVC_NAL_PPS == eType
                    || AVC_NAL_AUD == eType)
                {
                    break;
                }
            }
        }
        else if (VIDEO_STREAM_TYPE_JPEG == eStreamType)
        {
            if (pu8CurPos[0] == 0xFF && pu8CurPos[1] == 0xD8)
            {
                break;
            }
        }
        pu8CurPos++;
    }

    if (pu8CurPos < pu8EndPos)
    {
        return pu8CurPos - pu8FrmBuf;
    }

    return 0;
}
