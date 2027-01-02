#ifndef _VDEC_FRAMING_H_
#define _VDEC_FRAMING_H_

unsigned int get_next_frame_start_position(unsigned char *pu8FrmBuf, unsigned int u32FrmLen, unsigned char u8StreamType,
                                           unsigned char *pu8StartAlign);

#endif
