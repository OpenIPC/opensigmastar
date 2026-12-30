#include <linux/module.h>
#include "../../../hal/infinity6b0/inc/common/dbg_id.h"
#include "../../../hal/infinity6b0/pub/mi_isp_iq_datatype.h"
#include "../../../hal/infinity6b0/inc/camalgo/iq_regset.h"
#include "../../inc/camalgo/drv_cam_autoexposure.h"
#include "../../inc/camalgo/drv_cam_autowhitebalance.h"
#include "../../../hal/infinity6b0/inc/camalgo/iq_struct.h"
#include "../../common/ispalgo_types.h"
#include "../../pub/isp_3a_if.h"
#include "../../pub/mi_isp_3a_datatype.h"

MS_S32 DrvAlgo_IF_AE_SetFlicker(AeHandle hAe, MI_ISP_AE_FLICKER_TYPE_e *eFlicker);
int IspAlgoReadIqBinH(void *pIqBuf, int nIqSize);

EXPORT_SYMBOL(IqInit);
EXPORT_SYMBOL(DoIq);
EXPORT_SYMBOL(DoIqPerFrame);
EXPORT_SYMBOL(IqRelease);
EXPORT_SYMBOL(IspAlgoReadIqBinH);

EXPORT_SYMBOL(DrvAlgo_IF_ApiSet);
EXPORT_SYMBOL(DrvAlgo_IF_ApiGet);
EXPORT_SYMBOL(DrvAlgo_IF_IQ_ForceTrigIQ);
EXPORT_SYMBOL(DrvAlgo_IF_IQ_SetMirrorFlip);
EXPORT_SYMBOL(DrvAlgo_IF_AE_SetFlicker);

EXPORT_SYMBOL(AeInit);
EXPORT_SYMBOL(DoAe);
EXPORT_SYMBOL(AeRelease);
EXPORT_SYMBOL(AeInitParamConversion);

EXPORT_SYMBOL(AwbInit);
EXPORT_SYMBOL(DoAwb);
EXPORT_SYMBOL(AwbRelease);

EXPORT_SYMBOL(Cfg_InitDbgBuf);
EXPORT_SYMBOL(cfg_ReleaseDBGInfo);
EXPORT_SYMBOL(cfg_InitBinInfo);
EXPORT_SYMBOL(Cfg_GetDbgBufSize);
EXPORT_SYMBOL(cfg_setcfgbyenum);
