#include <stdio.h>
#include <string.h>

#include "iqclient.h"

/*
 * Started as "cali_client" the calibration commands, else a check of the server: the
 * white balance is written and read back.
 */
int main(int argc, char **argv)
{
	IPC_ISP_Handle fd;
	WBAttr_t wb_attr;
	WBAttr_t wb_attr_res;

	if (strstr(argv[0], "cali_client") != NULL) {
		calibration_test(argc, argv);
		return 0;
	}

	fd = NULL;
	memset(&wb_attr, 0, sizeof(WBAttr_t));
	memset(&wb_attr_res, 0, sizeof(WBAttr_t));
	wb_attr.eMode = OP_TYPE_MANUAL;
	wb_attr.Manual.u2Rgain = 1021;
	wb_attr.Manual.u2Grgain = 1022;
	wb_attr.Manual.u2Bgain = 1023;
	wb_attr.Manual.u2Gbgain = 1020;

	if (IPC_ISP_Init(&fd) != 0)
		return -1;
	IPC_ISP_SetWhiteBalanceAttr(fd, wb_attr);
	IPC_ISP_GetWhiteBalanceAttr(fd, &wb_attr_res);
	printf("wb_attr_res.eMode=%d\n", wb_attr_res.eMode);
	printf("wb_attr_res.Manual.u2Rgain=%d\n", wb_attr_res.Manual.u2Rgain);
	printf("wb_attr_res.Manual.u2Grgain=%d\n", wb_attr_res.Manual.u2Grgain);
	printf("wb_attr_res.Manual.u2Bgain=%d\n", wb_attr_res.Manual.u2Bgain);
	printf("wb_attr_res.Manual.u2Gbgain=%d\n", wb_attr_res.Manual.u2Gbgain);
	IPC_ISP_Deinit(fd);
	return 0;
}
