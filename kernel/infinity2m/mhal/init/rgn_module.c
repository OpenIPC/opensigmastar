/*
 * GOP to OSD binding, one bit per OSD, as a module parameter
 */
#include <linux/module.h>

extern unsigned long geGopOsdFlag;
module_param(geGopOsdFlag, ulong, 0644);
