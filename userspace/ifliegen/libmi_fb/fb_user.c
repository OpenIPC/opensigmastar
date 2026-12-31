#define MI_MODULE_NAME "fb"

#include "fb_ioctl.h"
#include "mi_syscall.h"

#if defined(CHIP_IFORD) && !defined(_IOC_SIZE)
#define _IOC_SIZE(nr) (((nr) >> 16) & 0x3FFF)
#endif

MI_MODULE_DEFINE()

#ifdef CHIP_IFORD
__attribute__((visibility("hidden")))
#endif
long MI_FB_SysCallRoute(unsigned int _cmd, void *_p)
{
    struct
    {
        MI_U16 __soc;
        int    __len;
        MI_U64 __ptr;
    } __tr;

    __tr.__soc = 0;
    __tr.__len = _IOC_SIZE(_cmd);
    __tr.__ptr = (MI_U64)(unsigned long)_p;

    return _MI_SYSCALL(_cmd, &__tr);
}
