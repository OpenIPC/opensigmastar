#ifndef __MI_PCIE_H__
#define __MI_PCIE_H__

#include "mi_common_datatype.h"
#include "mi_pcie_datatype.h"

#define PCIE_MAJOR_VERSION 3
#define PCIE_SUB_VERSION 0
#define MACRO_TO_STR(macro) #macro
#define PCIE_VERSION_STR(major, sub) \
    ((sub) >= 100 ? "mi_pcie_version_" MACRO_TO_STR(major) "." MACRO_TO_STR(sub) \
     : (sub) >= 10 ? "mi_pcie_version_" MACRO_TO_STR(major) ".0" MACRO_TO_STR(sub) \
                   : "mi_pcie_version_" MACRO_TO_STR(major) ".00" MACRO_TO_STR(sub))
#define MI_PCIE_API_VERSION PCIE_VERSION_STR(PCIE_MAJOR_VERSION, PCIE_SUB_VERSION)

#ifdef __cplusplus
extern "C" {
#endif

MI_S32 MI_PCIE_DmaTask(MI_PCIE_DEV devId, MI_PCIE_DmaTask_t *pstDmaTask);
MI_S32 MI_PCIE_CreateDevice(MI_PCIE_DEV devId, MI_PCIE_DevAttr_t *pstPcieDevAttr);
MI_S32 MI_PCIE_DestroyDevice(MI_PCIE_DEV devId);
MI_S32 MI_PCIE_CreateChannel(MI_PCIE_DEV devId, MI_PCIE_CHN chnId, MI_PCIE_ChnAttr_t *pstPcieChnAttr);
MI_S32 MI_PCIE_DestroyChannel(MI_PCIE_DEV devId, MI_PCIE_CHN chnId);
MI_S32 MI_PCIE_StartChannel(MI_PCIE_DEV devId, MI_PCIE_CHN chnId);
MI_S32 MI_PCIE_StopChannel(MI_PCIE_DEV devId, MI_PCIE_CHN chnId);

#ifdef __cplusplus
}
#endif

#endif
