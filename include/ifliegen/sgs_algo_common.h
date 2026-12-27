#ifndef __SGS_ALGO_COMMON_H__
#define __SGS_ALGO_COMMON_H__

#include "mi_common_datatype.h"

typedef enum
{
    E_PD_PERSON,
} Label_PD_Person_e;

typedef enum
{
    E_FD_FACE,
} Label_FD_Face_e;

typedef enum
{
    E_PCN_PERSON,
    E_PCN_BICYCLE,
    E_PCN_CAR,
    E_PCN_MOTOCYCLE,
    E_PCN_BUS,
    E_PCN_TRUCK,
} Label_PCN_e;

typedef enum
{
    E_PCD_PERSON,
    E_PCD_CAT,
    E_PCD_DOG,
} Label_PCD_e;

typedef enum
{
    E_FSD_FIRE,
    E_FSD_SMOKE,
} Label_FSD_e;

typedef enum
{
    E_SD_PERSON,
    E_SD_BICYCLE,
    E_SD_CAR,
    E_SD_MOTOCYCLE,
    E_SD_BUS,
    E_SD_TRUCK,
    E_SD_CAT,
    E_SD_DOG,
    E_SD_HEAD,
    E_SD_FACE,
} LABEL_SD_e;

typedef enum
{
    E_SPD_PERSON,
    E_SPD_HEAD,
    E_SPD_FACE,
} LABEL_SPD_e;

typedef enum
{
    E_BD_BAG,
} LABEL_BD_e;

#endif
