#ifndef _DISP_DEBUG_H_
#define _DISP_DEBUG_H_


#include "mi_common_datatype.h"

extern MI_U32 g_u32DispDbgLevel;

typedef struct
{
    MI_U8 (*SetClk)(MI_U8 *, MI_U32, MI_U32, MI_U32 *);
    MI_U8 (*GetClk)(MI_U8 *, MI_U32 *);
    MI_U8 (*SetDbgmgFlag)(MI_U32);
    MI_U8 (*GetDbgmgFlag)(void *);
    MI_U8 (*SetFunc)(MI_U8 *, MI_U32, MI_U32);
    MI_U8 (*GetFunc)(MI_U8, void *);
    MI_U8 (*SetTurnDrv)(MI_U32, MI_U8 *, MI_U16 *);
    MI_U8 (*GetTurnDrv)(void);
    MI_U8 (*GetIrqHist)(void *);
    MI_U8 (*GetDeviceInstance)(MI_U32, void **);
} DRV_DISP_DEBUG_ProcfsOps_t;

#endif
