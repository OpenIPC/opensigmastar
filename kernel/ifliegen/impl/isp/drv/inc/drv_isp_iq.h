#ifndef _DRV_ISP_IQ_H_
#define _DRV_ISP_IQ_H_


#include "isp_3a_if.h"

typedef struct
{
    IqCfgHandle hIq;
    IqOutput_t tIqOutput __attribute__((aligned(64)));
    IQDEBUG_t tIqDbg;
} __attribute__((aligned(64))) IqInfo_t;

#endif
