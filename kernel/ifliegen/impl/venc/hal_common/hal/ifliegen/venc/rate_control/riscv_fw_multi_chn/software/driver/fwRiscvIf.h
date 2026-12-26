#ifndef _FWRISCVIF_H_
#define _FWRISCVIF_H_

typedef struct FWRISCVIF_AlgFwFrameDump_s FWRISCVIF_AlgFwFrameDump_t;
typedef struct FWRISCVIF_HalVencHwReg_s FWRISCVIF_HalVencHwReg_t;
typedef struct _reg_reg_ge_ reg_reg_ge;
typedef struct _reg_reg_preloadwp_ reg_reg_preloadwp;
typedef struct _reg_reg_ringwp_ reg_reg_ringwp;
typedef struct _reg_reg_ven0_ reg_reg_ven0;
typedef struct _reg_reg_ven1_ reg_reg_ven1;
typedef struct _reg_reg_ven2_0_ reg_reg_ven2_0;
typedef struct _reg_reg_ven2_1_ reg_reg_ven2_1;
typedef struct _reg_reg_ven2_2_ reg_reg_ven2_2;

#include "hw_reg_define.h"
#include "reg_ge.h"
#include "reg_preloadwp.h"
#include "reg_ringwp.h"
#include "reg_ven0.h"
#include "reg_ven1.h"
#include "reg_ven2_0.h"
#include "reg_ven2_1.h"
#include "reg_ven2_2.h"

struct FWRISCVIF_AlgFwFrameDump_s
{
    short unsigned int u16GradHistQuantile1;
    short unsigned int u16GradHistQuantile3;
    unsigned char u8Reserved0[4];
    unsigned int u32Gradexbyyex;
    int s32AccDeltaQpCu32;
    int s32AccDeltaQpCu16;
    short unsigned int u16PicLuma;
    unsigned char u8ReservedDumpInfo[40];
} __attribute__((aligned(4)));

typedef struct FWRISCVIF_AlgFwFrameDump_s FWRISCVIF_AlgFwFrameDump_t;

struct FWRISCVIF_HalVencHwReg_s
{
    reg_reg_ringwp stRegRingWp __attribute__((aligned(16)));
    reg_reg_ven0 stRegVen0 __attribute__((aligned(16)));
    reg_reg_preloadwp stRegPreLoadWp __attribute__((aligned(16)));
    reg_reg_ven1 stRegVen1 __attribute__((aligned(16)));
    union
    {
        reg_reg_ven2_0 stRegVen2_0 __attribute__((aligned(16)));
        reg_reg_ven2_1 stRegVen2_1 __attribute__((aligned(16)));
        reg_reg_ven2_2 stRegVen2_2 __attribute__((aligned(16)));
        reg_reg_ven2 stRegVen2 __attribute__((aligned(16)));
    } __attribute__((aligned(16))) __attribute__((aligned(16)));
    reg_reg_ge stRegGe;
} __attribute__((aligned(16)));

typedef struct FWRISCVIF_HalVencHwReg_s FWRISCVIF_HalVencHwReg_t;

#endif
