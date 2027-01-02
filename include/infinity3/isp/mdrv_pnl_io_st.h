#ifndef _MDRV_PNL_IO_ST_H_
#define _MDRV_PNL_IO_ST_H_

typedef struct
{
    unsigned int VerChk_Version;
    unsigned short u16Vsync_St;
    unsigned short u16Vsync_End;
    unsigned short u16Vde_St;
    unsigned short u16Vde_End;
    unsigned short u16Vfde_St;
    unsigned short u16Vfde_End;
    unsigned short u16Vtt;
    unsigned short u16Hsync_St;
    unsigned short u16Hsync_End;
    unsigned short u16Hde_St;
    unsigned short u16Hde_End;
    unsigned short u16Hfde_St;
    unsigned short u16Hfde_End;
    unsigned short u16Htt;
    unsigned short u16VFreqx10;
    unsigned int VerChk_Size;
} __attribute__((packed, aligned(2))) ST_IOCLT_PNL_TIMING_CONFIG;

#endif
