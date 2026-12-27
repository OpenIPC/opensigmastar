#include <linux/string.h>

#include "cam_os_wrapper.h"
#include "mi_common_datatype.h"
#include "mi_common_internal.h"
#include "mi_common.h"
#include "mi_device.h"

MI_DEVICE_WrapperFunction_t MI_DEVICE_WrapperFunction_fb(int cmd);
long MI_FB_SysCallRoute(unsigned int _cmd, void *_p);

long MI_FB_SysCallRoute(unsigned int _cmd, void *_p)
{
    MI_S32                      _rval;
    MI_DEVICE_Context_t         _env;
    MI_COMMON_Client_t          _client;
    MI_DEVICE_WrapperFunction_t _func;

    memset(&_env, 0, sizeof(_env));
    memset(&_client, 0, sizeof(_client));
    _client.pid    = CamOsThreadGetPID();
    _func          = MI_DEVICE_WrapperFunction_fb(_cmd);
    _env.pstClient = &_client;
    _rval          = _func(&_env, _p);
    if (_env.pstRwsem)
    {
        if (_env.bRwsem)
        {
            CamOsRwsemUpWrite(_env.pstRwsem);
        }
        else
        {
            CamOsRwsemUpRead(_env.pstRwsem);
        }
    }
    return _rval;
}
