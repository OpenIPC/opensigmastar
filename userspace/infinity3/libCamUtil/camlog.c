#include <cutils/properties.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "camlog.h"
#include "isp_sys_api.h"

typedef struct _global_info {
	isp_hal_handle_t *isp;
	int prev_fcount;
	u64 fcount;
} global_info;

static global_info g_info;
FILE *g_log_fd;
int g_log_level;

void init_isp_log(void)
{
	g_log_level = property_get_int("isp.dbg.output.dest", 0);
	if (g_log_level > 0)
		g_log_fd = IspSysFOpen("/tmp/isp_log.log", "a+t");
}

void uninit_isp_log(void)
{
	if (g_log_fd)
		IspSysFClose(g_log_fd);
	g_log_fd = NULL;
}

int property_get_int(char *name, int def)
{
	char prop[64];

	property_get(name, prop, "NA");
	if (strcmp(prop, "NA") == 0)
		return def;
	return atoi(prop);
}

int property_set_int(char *name, int val)
{
	char strVal[64];

	sprintf(strVal, "%d", val);
	property_set(name, strVal);
	return val;
}

void init_global_info(isp_hal_handle_t *pIspHalHandle)
{
	g_info.isp = pIspHalHandle;
	g_info.prev_fcount = 0;
	g_info.fcount = 0;
}

void uninit_global_info(void)
{
	g_info.isp = NULL;
	g_info.prev_fcount = 0;
	g_info.fcount = 0;
}

void update_global_info(void)
{
	u32 k_fcount;

	if (!g_info.isp)
		return;
	k_fcount = g_info.isp->FrameState->u4FrameCnt;
	g_info.fcount += k_fcount - g_info.prev_fcount;
	g_info.prev_fcount = k_fcount;
}

u64 get_global_fcount(void)
{
	return g_info.fcount;
}

void print_kmsg(const char *txt)
{
}
