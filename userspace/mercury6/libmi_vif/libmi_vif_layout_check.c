#include <stddef.h>
#include "mi_syscall.h"
#include "vif_ioctl.h"
#define CHECK_SIZE(t, n) typedef char __attribute__((unused)) LC_CONCAT(sz_, __LINE__)[(sizeof(t) == (n)) ? 1 : -1]
#define CHECK_OFF(t, m, n) typedef char __attribute__((unused)) LC_CONCAT(of_, __LINE__)[(offsetof(t, m) == (n)) ? 1 : -1]
#define LC_CONCAT(a, b) LC_CONCAT2(a, b)
#define LC_CONCAT2(a, b) a##b
static inline void __layoutcheck(void) {
CHECK_SIZE(struct mi_device_attr_s, 8);
CHECK_OFF(struct mi_device_attr_s, midev_fd, 0);
CHECK_OFF(struct mi_device_attr_s, mipid, 4);
CHECK_SIZE(mi_device_attr_t, 8);
CHECK_OFF(mi_device_attr_t, midev_fd, 0);
CHECK_OFF(mi_device_attr_t, mipid, 4);
CHECK_SIZE(struct MI_VIF_GroupDevAttr_s, 32);
CHECK_OFF(struct MI_VIF_GroupDevAttr_s, GroupId, 0);
CHECK_OFF(struct MI_VIF_GroupDevAttr_s, stGroupAttr, 4);
CHECK_SIZE(MI_VIF_GroupDevAttr_t, 32);
CHECK_OFF(MI_VIF_GroupDevAttr_t, GroupId, 0);
CHECK_OFF(MI_VIF_GroupDevAttr_t, stGroupAttr, 4);
CHECK_SIZE(struct MI_VIF_GroupDevExtAttr_s, 52);
CHECK_OFF(struct MI_VIF_GroupDevExtAttr_s, GroupId, 0);
CHECK_OFF(struct MI_VIF_GroupDevExtAttr_s, stGroupAttr, 4);
CHECK_OFF(struct MI_VIF_GroupDevExtAttr_s, stGroupExtAttr, 32);
CHECK_SIZE(MI_VIF_GroupDevExtAttr_t, 52);
CHECK_OFF(MI_VIF_GroupDevExtAttr_t, GroupId, 0);
CHECK_OFF(MI_VIF_GroupDevExtAttr_t, stGroupAttr, 4);
CHECK_OFF(MI_VIF_GroupDevExtAttr_t, stGroupExtAttr, 32);
CHECK_SIZE(struct MI_VIF_DestroyGroup_s, 4);
CHECK_OFF(struct MI_VIF_DestroyGroup_s, GroupId, 0);
CHECK_SIZE(MI_VIF_DestroyGroup_t, 4);
CHECK_OFF(MI_VIF_DestroyGroup_t, GroupId, 0);
CHECK_SIZE(struct MI_VIF_SetDevAttr_s, 24);
CHECK_OFF(struct MI_VIF_SetDevAttr_s, u32VifDev, 0);
CHECK_OFF(struct MI_VIF_SetDevAttr_s, stDevAttr, 4);
CHECK_SIZE(MI_VIF_SetDevAttr_t, 24);
CHECK_OFF(MI_VIF_SetDevAttr_t, u32VifDev, 0);
CHECK_OFF(MI_VIF_SetDevAttr_t, stDevAttr, 4);
CHECK_SIZE(struct MI_VIF_GetDevAttr_s, 24);
CHECK_OFF(struct MI_VIF_GetDevAttr_s, u32VifDev, 0);
CHECK_OFF(struct MI_VIF_GetDevAttr_s, stDevAttr, 4);
CHECK_SIZE(MI_VIF_GetDevAttr_t, 24);
CHECK_OFF(MI_VIF_GetDevAttr_t, u32VifDev, 0);
CHECK_OFF(MI_VIF_GetDevAttr_t, stDevAttr, 4);
CHECK_SIZE(struct MI_VIF_EnableDev_s, 4);
CHECK_OFF(struct MI_VIF_EnableDev_s, u32VifDev, 0);
CHECK_SIZE(MI_VIF_EnableDev_t, 4);
CHECK_OFF(MI_VIF_EnableDev_t, u32VifDev, 0);
CHECK_SIZE(struct MI_VIF_DisableDev_s, 4);
CHECK_OFF(struct MI_VIF_DisableDev_s, u32VifDev, 0);
CHECK_SIZE(MI_VIF_DisableDev_t, 4);
CHECK_OFF(MI_VIF_DisableDev_t, u32VifDev, 0);
CHECK_SIZE(struct MI_VIF_IoctlOutputPortAttr_s, 28);
CHECK_OFF(struct MI_VIF_IoctlOutputPortAttr_s, u32VifDev, 0);
CHECK_OFF(struct MI_VIF_IoctlOutputPortAttr_s, u32PortId, 4);
CHECK_OFF(struct MI_VIF_IoctlOutputPortAttr_s, stAttr, 8);
CHECK_SIZE(MI_VIF_IoctlOutputPortAttr_t, 28);
CHECK_OFF(MI_VIF_IoctlOutputPortAttr_t, u32VifDev, 0);
CHECK_OFF(MI_VIF_IoctlOutputPortAttr_t, u32PortId, 4);
CHECK_OFF(MI_VIF_IoctlOutputPortAttr_t, stAttr, 8);
CHECK_SIZE(struct MI_VIF_DevPort_s, 8);
CHECK_OFF(struct MI_VIF_DevPort_s, u32VifDev, 0);
CHECK_OFF(struct MI_VIF_DevPort_s, u32ChnPort, 4);
CHECK_SIZE(MI_VIF_DevPort_t, 8);
CHECK_OFF(MI_VIF_DevPort_t, u32VifDev, 0);
CHECK_OFF(MI_VIF_DevPort_t, u32ChnPort, 4);
CHECK_SIZE(struct MI_VIF_Query_s, 36);
CHECK_OFF(struct MI_VIF_Query_s, u32VifDev, 0);
CHECK_OFF(struct MI_VIF_Query_s, u32ChnPort, 4);
CHECK_OFF(struct MI_VIF_Query_s, stStat, 8);
CHECK_SIZE(MI_VIF_Query_t, 36);
CHECK_OFF(MI_VIF_Query_t, u32VifDev, 0);
CHECK_OFF(MI_VIF_Query_t, u32ChnPort, 4);
CHECK_OFF(MI_VIF_Query_t, stStat, 8);
CHECK_SIZE(struct MI_VIF_GetDevStatus_s, 24);
CHECK_OFF(struct MI_VIF_GetDevStatus_s, u32Vifdev, 0);
CHECK_OFF(struct MI_VIF_GetDevStatus_s, pstVifDevStatus, 4);
CHECK_SIZE(MI_VIF_GetDevStatus_t, 24);
CHECK_OFF(MI_VIF_GetDevStatus_t, u32Vifdev, 0);
CHECK_OFF(MI_VIF_GetDevStatus_t, pstVifDevStatus, 4);
CHECK_SIZE(struct MI_VIF_Ioctl_ModuleAttr_s, 2);
CHECK_OFF(struct MI_VIF_Ioctl_ModuleAttr_s, u16GroupUseCnt, 0);
CHECK_SIZE(MI_VIF_Ioctl_ModuleAttr_t, 2);
CHECK_OFF(MI_VIF_Ioctl_ModuleAttr_t, u16GroupUseCnt, 0);
}
