#ifndef _IMPL_LDC_MI_LDC_MODPARAM_H_
#define _IMPL_LDC_MI_LDC_MODPARAM_H_

#include "mi_common_datatype.h"

struct MI_LDC_ModParam_s
{
    MI_BOOL bPatternGenEn;
    MI_U32 bByPassMode[3];
    MI_BOOL bOverFrame;
    MI_U32 au32CmdqBuffSize[3];
    char *regionPath;
    MI_BOOL bStitchFromFile;
    MI_BOOL bCropBlendingArea;
    MI_U32 threadPriority;
    MI_BOOL bClearInputPadding;
    char *firmwarePath;
    MI_U32 u32FrmIdxBase;
    MI_BOOL bStitchGain2Ldc;
    MI_U32 ldc_clock;
    MI_BOOL bDisDumpExcpTask;
    char *pDisDumpPath;
};

typedef struct MI_LDC_ModParam_s MI_LDC_ModParam_t;

extern MI_LDC_ModParam_t g_stModParam;

MI_S32 MI_LDC_MODPARAM_ModparamInit(void);

MI_S32 MI_LDC_MODPARAM_ModparamDeinit(void);

#endif
