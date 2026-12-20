#define __KERNEL__
#include "mi_common_datatype.h"
#undef __KERNEL__
#include <stddef.h>
#include "gfx_ioctl.h"
#include "mi_print.h"
#include "mi_syscall.h"
#define CHECK_SIZE(t, n) typedef char __attribute__((unused)) __CONCAT(sz_, __LINE__)[(sizeof(t) == (n)) ? 1 : -1]
#define CHECK_OFF(t, m, n) typedef char __attribute__((unused)) __CONCAT(of_, __LINE__)[(offsetof(t, m) == (n)) ? 1 : -1]
#undef __CONCAT
#define __CONCAT(a, b) __CONCAT2(a, b)
#define __CONCAT2(a, b) a##b
static inline void __layoutcheck(void) {
CHECK_SIZE(struct mi_device_attr_s, 8);
CHECK_OFF(struct mi_device_attr_s, midev_fd, 0);
CHECK_OFF(struct mi_device_attr_s, mipid, 4);
CHECK_SIZE(mi_device_attr_t, 8);
CHECK_OFF(mi_device_attr_t, midev_fd, 0);
CHECK_OFF(mi_device_attr_t, mipid, 4);
CHECK_SIZE(struct MI_GFX_WaitAllDone_s, 4);
CHECK_OFF(struct MI_GFX_WaitAllDone_s, bWaitAllDone, 0);
CHECK_OFF(struct MI_GFX_WaitAllDone_s, u16TargetFence, 2);
CHECK_SIZE(MI_GFX_WaitAllDone_t, 4);
CHECK_OFF(MI_GFX_WaitAllDone_t, bWaitAllDone, 0);
CHECK_OFF(MI_GFX_WaitAllDone_t, u16TargetFence, 2);
CHECK_SIZE(struct MI_GFX_QuickFill_s, 48);
CHECK_OFF(struct MI_GFX_QuickFill_s, stDst, 0);
CHECK_OFF(struct MI_GFX_QuickFill_s, stDstRect, 24);
CHECK_OFF(struct MI_GFX_QuickFill_s, u32ColorVal, 40);
CHECK_OFF(struct MI_GFX_QuickFill_s, u16Fence, 44);
CHECK_SIZE(MI_GFX_QuickFill_t, 48);
CHECK_OFF(MI_GFX_QuickFill_t, stDst, 0);
CHECK_OFF(MI_GFX_QuickFill_t, stDstRect, 24);
CHECK_OFF(MI_GFX_QuickFill_t, u32ColorVal, 40);
CHECK_OFF(MI_GFX_QuickFill_t, u16Fence, 44);
CHECK_SIZE(struct MI_GFX_IOCTL_DrawLine_s, 48);
CHECK_OFF(struct MI_GFX_IOCTL_DrawLine_s, stDst, 0);
CHECK_OFF(struct MI_GFX_IOCTL_DrawLine_s, stLine, 24);
CHECK_OFF(struct MI_GFX_IOCTL_DrawLine_s, u16Fence, 44);
CHECK_SIZE(MI_GFX_IOCTL_DrawLine_t, 48);
CHECK_OFF(MI_GFX_IOCTL_DrawLine_t, stDst, 0);
CHECK_OFF(MI_GFX_IOCTL_DrawLine_t, stLine, 24);
CHECK_OFF(MI_GFX_IOCTL_DrawLine_t, u16Fence, 44);
CHECK_SIZE(struct MI_GFX_BitBlit_s, 168);
CHECK_OFF(struct MI_GFX_BitBlit_s, stSrc, 0);
CHECK_OFF(struct MI_GFX_BitBlit_s, stSrcRect, 24);
CHECK_OFF(struct MI_GFX_BitBlit_s, stDst, 40);
CHECK_OFF(struct MI_GFX_BitBlit_s, stDstRect, 64);
CHECK_OFF(struct MI_GFX_BitBlit_s, stOpt, 80);
CHECK_OFF(struct MI_GFX_BitBlit_s, u16Fence, 164);
CHECK_SIZE(MI_GFX_BitBlit_t, 168);
CHECK_OFF(MI_GFX_BitBlit_t, stSrc, 0);
CHECK_OFF(MI_GFX_BitBlit_t, stSrcRect, 24);
CHECK_OFF(MI_GFX_BitBlit_t, stDst, 40);
CHECK_OFF(MI_GFX_BitBlit_t, stDstRect, 64);
CHECK_OFF(MI_GFX_BitBlit_t, stOpt, 80);
CHECK_OFF(MI_GFX_BitBlit_t, u16Fence, 164);
CHECK_SIZE(struct MI_GFX_IOCTL_Palette_s, 1032);
CHECK_OFF(struct MI_GFX_IOCTL_Palette_s, stPalette, 0);
CHECK_OFF(struct MI_GFX_IOCTL_Palette_s, eColorFmt, 1028);
CHECK_SIZE(MI_GFX_IOCTL_Palette_t, 1032);
CHECK_OFF(MI_GFX_IOCTL_Palette_t, stPalette, 0);
CHECK_OFF(MI_GFX_IOCTL_Palette_t, eColorFmt, 1028);
}
