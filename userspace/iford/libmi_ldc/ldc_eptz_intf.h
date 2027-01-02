#ifndef _LDC_EPTZ_INTF_H_
#define _LDC_EPTZ_INTF_H_

#include "mi_common_datatype.h"
#include "mi_eptz_linux.h"
#include "mi_ldc_datatype.h"

struct LDC_EPTZ_LdcPara_s
{
    MI_U32 u32RegionIndex;
    MI_LDC_MountMode_e eMountMode;
    MI_LDC_SensorCalibInfo_t *pstCalibInfo;
    MI_LDC_RegionAttr_t *pstRegionAttr;
};

typedef struct LDC_EPTZ_LdcPara_s LDC_EPTZ_LdcPara_t;

struct LDC_EPTZ_PmfPara_s
{
    MI_S64 *pas64PMFCoef;
};

typedef struct LDC_EPTZ_PmfPara_s LDC_EPTZ_PmfPara_t;

struct LDC_EPTZ_RscPara_s
{
    MI_LDC_DISMode_e eDisMode;
    union
    {
        struct
        {
            MI_U32 u32FocalLengthX;
            MI_U32 u32FocalLengthY;
        } stFocalInfo;
    };
    MI_LDC_SensorCalibInfo_t stCalibInfo;
};

typedef struct LDC_EPTZ_RscPara_s LDC_EPTZ_RscPara_t;

MI_S32 LDC_EPTZ_LdcParaConfig(LDC_EPTZ_LdcPara_t *pstLdcPara, mi_eptz_para *pstEptzPara);

void LDC_EPTZ_LdcParaDeconf(mi_eptz_para *pstEptzPara);

MI_S32 LDC_EPTZ_LdcTransParaToAttr(LDC_EPTZ_LdcPara_t *pstLdcPara, mi_eptz_para *pstEptzPara);

MI_S32 LDC_EPTZ_PmfParaConfig(LDC_EPTZ_PmfPara_t *pstPmfPara, mi_eptz_para *pstEptzPara);

void LDC_EPTZ_PmfParaDeconf(mi_eptz_para *pstEptzPara);

MI_S32 LDC_EPTZ_PmfTransParaToAttr(LDC_EPTZ_PmfPara_t *pstPmfPara, mi_eptz_para *pstEptzPara);

MI_S32 LDC_EPTZ_RscParaConfig(LDC_EPTZ_RscPara_t *pstRscPara, mi_eptz_para *pstEptzPara);

void LDC_EPTZ_RscParaDeconf(mi_eptz_para *pstEptzPara);

MI_S32 LDC_EPTZ_RscTransParaToAttr(LDC_EPTZ_RscPara_t *pstRscPara, mi_eptz_para *pstEptzPara);

#endif
