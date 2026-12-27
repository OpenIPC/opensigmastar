#include "mi_module.h"

extern int g_eventCmd;
extern int g_cmdqtimeoutGap;

module_param(g_eventCmd, int, 0644);
module_param(g_cmdqtimeoutGap, int, 0644);

MI_MODULE(dummy);
