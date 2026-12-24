#ifndef _MI_PSPI_DATATYPE_H_
#define _MI_PSPI_DATATYPE_H_

#include "mi_common_datatype.h"
#include "mi_sys_datatype.h"

#define E_MI_MODULE_ID_PSPI 43
#define MI_ERR_PSPI_NULL_PTR MI_DEF_ERR(E_MI_MODULE_ID_PSPI, E_MI_ERR_LEVEL_ERROR, E_MI_ERR_NULL_PTR)

typedef struct
{
    MI_U16 u16TxSize;
    MI_U16 u16RxSize;
    MI_U8 u8TxBitCount;
    MI_U8 u8RxBitCount;
    MI_U16 au16TxBuf[8];
    MI_U16 au16RxBuf[8];
} MI_PSPI_Msg_t;

typedef MI_S32 MI_PSPI_DEV;

typedef struct
{
    MI_SYS_PixelFormat_e ePixelFormat;
    MI_U16 u16Width;
    MI_U16 u16Height;
} MI_PSPI_OutputAttr_t;

typedef struct
{
    MI_U32 u32MaxSpeedHz;
    MI_U16 u16DelayCycle;
    MI_U16 u16WaitCycle;
    MI_U16 u16PspiMode;
    MI_U8 u8DataLane;
    MI_U8 u8BitsPerWord;
    MI_U8 u8RgbSwap;
    MI_U8 u8TeMode;
    MI_U8 u8ChipSelect;
} MI_PSPI_Param_t;

#endif
