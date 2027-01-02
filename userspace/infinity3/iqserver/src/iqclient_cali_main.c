#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include "iqclient.h"

int save_calibration_data(char *pData, S32 data_size, char *filepath)
{
	int ret = 0;
	FILE *fd;
	char filename[CALI_PATH_LEN];
	unsigned long write_filelen;
	unsigned long write_len;

	snprintf(filename, sizeof(filename), "%s", filepath);
	fd = fopen(filename, "w");
	if (fd == NULL) {
		printf("open file[%s] failed\n", filename);
		return -1;
	}
	write_filelen = data_size;
	while (write_filelen > 0) {
		write_len = fwrite(pData, 1, write_filelen, fd);
		if (write_len == 0) {
			printf("write file[%s] failed\n", filename);
			fclose(fd);
			return -1;
		}
		write_filelen -= write_len;
	}
	fclose(fd);
	return ret;
}

int load_calibration_data(char **pData, S32 *data_size, char *filepath)
{
	int ret = 0;
	int fd_from;

	if (access(filepath, F_OK) == 0) {
		char *cali_data_buf;
		struct stat stat_p;

		if ((fd_from = open(filepath, O_RDONLY)) == -1) {
			printf("Unable to open file:%s\n", filepath);
			ret = -1;
			goto exit;
		}
		if (stat(filepath, &stat_p) == -1) {
			printf("file: stat error\n");
			close(fd_from);
			ret = -1;
			goto exit;
		}
		cali_data_buf = mmap(NULL, stat_p.st_size, PROT_READ, MAP_SHARED, fd_from, 0);
		if (cali_data_buf == MAP_FAILED) {
			printf("mmap error\n");
			close(fd_from);
			ret = -1;
			goto exit;
		}
		*pData = malloc(stat_p.st_size);
		if (*pData == NULL) {
			munmap(cali_data_buf, stat_p.st_size);
			close(fd_from);
			ret = -1;
			goto exit;
		}
		*data_size = stat_p.st_size;
		memcpy(*pData, cali_data_buf, stat_p.st_size);
		munmap(cali_data_buf, stat_p.st_size);
		close(fd_from);
	}
exit:
	return ret;
}

CaliItem transfer_cali_item_string(char *cali_string)
{
	if (strcmp(cali_string, "AWB") == 0)
		return CALI_ITEN_AWB;
	if (strcmp(cali_string, "AE") == 0)
		return CALI_ITEN_AE;
	if (strcmp(cali_string, "OBC") == 0)
		return CALI_ITEN_OBC;
	if (strcmp(cali_string, "MINGAIN") == 0)
		return CALI_ITEN_MINGAIN;
	if (strcmp(cali_string, "SHUTTER") == 0)
		return CALI_ITEN_SHUTTERLINEARITY;
	if (strcmp(cali_string, "GAIN") == 0)
		return CALI_ITEN_GAINLINEARITY;
	if (strcmp(cali_string, "DPC") == 0)
		return CALI_ITEN_DPC;
	if (strcmp(cali_string, "ALSC") == 0)
		return CALI_ITEN_ALSC;
	if (strcmp(cali_string, "FPN") == 0)
		return CALI_ITEN_FPN;
	return -1;
}

static int set_calibration_db_path(char *path)
{
	IPC_ISP_Handle fd = NULL;
	int ret;
	CaliDBPath db_path;

	IPC_ISP_Init(&fd);
	memset(&db_path, 0, sizeof(CaliDBPath));
	snprintf(db_path.path, sizeof(db_path.path), "%s", path);
	ret = IPC_ISP_SetDBPath(fd, db_path);
	IPC_ISP_Deinit(fd);
	return ret;
}

static int get_calibration_db_path(char *path)
{
	IPC_ISP_Handle fd = NULL;
	int ret;
	CaliDBPath db_path;

	IPC_ISP_Init(&fd);
	memset(&db_path, 0, sizeof(CaliDBPath));
	ret = IPC_ISP_GetDBPath(fd, &db_path);
	db_path.path[sizeof(db_path.path) - 1] = '\0';
	strcpy(path, db_path.path);
	IPC_ISP_Deinit(fd);
	return ret;
}

static int set_calibration_data_path(CaliDataPath cali_data_path)
{
	IPC_ISP_Handle fd = NULL;
	int ret;

	IPC_ISP_Init(&fd);
	ret = IPC_ISP_SetCaliPath(fd, cali_data_path);
	IPC_ISP_Deinit(fd);
	return ret;
}

static int get_calibration_data_path(CaliDataPath *cali_data_path)
{
	IPC_ISP_Handle fd = NULL;
	int ret;

	IPC_ISP_Init(&fd);
	ret = IPC_ISP_GetCaliPath(fd, cali_data_path);
	cali_data_path->filepath[sizeof(cali_data_path->filepath) - 1] = '\0';
	IPC_ISP_Deinit(fd);
	return ret;
}

static int check_calibration_data_exist(CalibrationINFO *cali_info)
{
	IPC_ISP_Handle fd = NULL;
	int ret;

	IPC_ISP_Init(&fd);
	ret = IPC_ISP_GetCaliInfo(fd, cali_info);
	IPC_ISP_Deinit(fd);
	return ret;
}

static int do_calibration(CaliItem cali_item)
{
	IPC_ISP_Handle fd = NULL;
	int ret = 0;

	IPC_ISP_Init(&fd);
	if (cali_item == CALI_ITEN_AE) {
		AeCaliCtrl_t ae_Ctrl;

		ae_Ctrl.Ret = 0;
		ae_Ctrl.Item = 0;
		ae_Ctrl.u4LVx10 = 100;
		ae_Ctrl.u4FNumx10 = 18;
		ae_Ctrl.u4AvIdx = 0;
		ret = IPC_ISP_CaliBVAV(fd, &ae_Ctrl);
	}
	IPC_ISP_Deinit(fd);
	return ret;
}

static int apply_calibration_data(CaliItem cali_item)
{
	IPC_ISP_Handle fd = NULL;
	int ret;

	IPC_ISP_Init(&fd);
	ret = IPC_ISP_CaliBVAV_Apply(fd, cali_item);
	IPC_ISP_Deinit(fd);
	return ret;
}

static int upload_local_calibration_data(CaliDataPath cali_data)
{
	IPC_ISP_Handle fd = NULL;
	int ret;
	char *pData = NULL;
	S32 data_size;

	IPC_ISP_Init(&fd);
	if (cali_data.filepath[0] == '\0') {
		IPC_ISP_Deinit(fd);
		return -1;
	}
	ret = load_calibration_data(&pData, &data_size, cali_data.filepath);
	if (ret == 0)
		ret = IPC_ISP_SetCaliData(fd, cali_data.item, pData, data_size);
	if (pData != NULL)
		free(pData);
	IPC_ISP_Deinit(fd);
	return ret;
}

static int download_remote_calibration_data(CaliDataPath cali_data)
{
	IPC_ISP_Handle fd = NULL;
	int ret;
	char *pData = NULL;
	S32 pDataSize;

	IPC_ISP_Init(&fd);
	if (cali_data.filepath[0] == '\0') {
		IPC_ISP_Deinit(fd);
		return -1;
	}
	ret = IPC_ISP_GetCaliData(fd, cali_data.item, &pData, &pDataSize);
	if (pData != NULL) {
		ret = save_calibration_data(pData, pDataSize, cali_data.filepath);
		free(pData);
	}
	IPC_ISP_Deinit(fd);
	return ret;
}

void calibration_test_usage(void)
{
	printf("\n\nUsage: cali_client [action] [option 1] [option 2] [option 3]\n");
	printf("\t [action]:set_cali_db_path\n");
	printf("\t\t cali_client  set_cali_db_path[Data Path] \n");
	printf("\t [action]get_cali_db_path\n");
	printf("\t\t cali_client  get_cali_db_path \n");
	printf("\t [action]set_cali_data_path\n");
	printf("\t\t cali_client  set_cali_data_path [Calibration Item] [Data Path] \n");
	printf("\t\t\t [Calibration Item]: AWB / AE / OBC / MINGAIN / DPC / ALSC \n");
	printf("\t [action]get_cali_data_path\n");
	printf("\t\t cali_client  get_cali_data_path [Calibration Item]  \n");
	printf("\t\t\t [Calibration Item]: AWB / AE / OBC / MINGAIN / DPC / ALSC \n");
	printf("\t [action]check_cali_data_exist\n");
	printf("\t\t\t cali_client  check_cali_data_exist \n");
	printf("\t [action]do_calibration\n");
	printf("\t\t cali_client  do_calibration  [Calibration Item] \n");
	printf("\t\t\t [Calibration Item]: AWB / AE / OBC / MINGAIN / DPC / ALSC \n");
	printf("\t [action]apply_calibration\n");
	printf("\t\t cali_client  apply_calibration  [Calibration Item] \n");
	printf("\t\t\t  [Calibration Item]: AWB / AE / OBC / MINGAIN / DPC / ALSC\n");
	printf("\t [action]download_data\n");
	printf("\t\t cali_client  download_data  [Calibration Item] [Data Path] \n");
	printf("\t\t\t  [Calibration Item]: AWB / AE / OBC / MINGAIN / DPC / ALSC\n");
	printf("\t [action]upload_data\n");
	printf("\t\t cali_client  upload_data  [Calibration Item] [Data Path]  \n");
	printf("\t\t\t  [Calibration Item]: AWB / AE / OBC / MINGAIN / DPC / ALSC\n");
}

int calibration_test(int argc, char **argv)
{
	if (argc < 2) {
		calibration_test_usage();
		return 0;
	}

	if (strcmp(argv[1], "set_cali_db_path") == 0) {
		printf("set_cali_db_path:%s\n\n", argv[2] ? argv[2] : "(null)");
		if (argv[2] == NULL || argv[2][0] == '\0') {
			printf("Please input db path!\n\n");
			return 0;
		}
		if (set_calibration_db_path(argv[2]) != 0)
			printf("Failed!! set_calibration_db_path(%s)\n", argv[2]);
		else
			printf("SUCC!! set_calibration_db_path(%s)\n", argv[2]);
	}
	if (strcmp(argv[1], "get_cali_db_path") == 0) {
		CaliDBPath db_path;

		memset(&db_path, 0, sizeof(CaliDBPath));
		if (get_calibration_db_path(db_path.path) != 0)
			printf("Failed!! get_calibration_db_path()\n");
		else
			printf("SUCC!![%s(%d)]db_path=%s\n", __FUNCTION__, 291, db_path.path);
	}
	if (strcmp(argv[1], "set_cali_data_path") == 0) {
		CaliDataPath cali_data_path;

		memset(&cali_data_path, 0, sizeof(CaliDataPath));
		if (argv[2] == NULL || argv[2][0] == '\0') {
			printf("Please input  [Calibration Item] !\n\n");
			return 0;
		}
		if (argv[3] == NULL || argv[3][0] == '\0') {
			printf("Please input  [Data Path] !\n\n");
			return 0;
		}
		cali_data_path.item = transfer_cali_item_string(argv[2]);
		if (cali_data_path.item == -1) {
			printf("Input Wrong [Calibration Item]:%s\n", argv[2]);
			return 0;
		}
		snprintf(cali_data_path.filepath, sizeof(cali_data_path.filepath), "%s", argv[3]);
		if (set_calibration_data_path(cali_data_path) != 0)
			printf("Failed!! set_calibration_data_path()\n");
		else
			printf("SUCC!! set_calibration_data_path(%s)\n", cali_data_path.filepath);
	}
	if (strcmp(argv[1], "get_cali_data_path") == 0) {
		CaliDataPath cali_data_path;

		memset(&cali_data_path, 0, sizeof(CaliDataPath));
		if (argv[2] == NULL || argv[2][0] == '\0') {
			printf("Please input  [Calibration Item] !\n\n");
			return 0;
		}
		cali_data_path.item = transfer_cali_item_string(argv[2]);
		if (cali_data_path.item == -1) {
			printf("Input Wrong [Calibration Item]:%s\n", argv[2]);
			return 0;
		}
		if (get_calibration_data_path(&cali_data_path) != 0)
			printf("Failed!! get_calibration_data_path()\n");
		else
			printf("SUCC!! get_calibration_data_path(%s)\n", cali_data_path.filepath);
	}
	if (strcmp(argv[1], "check_cali_data_exist") == 0) {
		CalibrationINFO cali_info = {0};

		if (check_calibration_data_exist(&cali_info) == 0) {
			printf("\n\n cali_info.bAE=%d\n", cali_info.bAE);
			printf("\n\n cali_info.bAWB=%d\n", cali_info.bAWB);
			printf("\n\n cali_info.bOBC=%d\n", cali_info.bOBC);
			printf("\n\n cali_info.bMINGAIN=%d\n", cali_info.bMINGAIN);
			printf("\n\n cali_info.bSHUTTER=%d\n", cali_info.bSHUTTER);
			printf("\n\n cali_info.bGAIN=%d\n", cali_info.bGAIN);
			printf("\n\n cali_info.bDPC=%d\n", cali_info.bDPC);
			printf("\n\n cali_info.bALSC=%d\n", cali_info.bALSC);
			printf("\n\n cali_info.bFPN=%d\n", cali_info.bFPN);
		} else {
			printf("Failed!! check_calibration_data_exist()\n");
		}
	}
	if (strcmp(argv[1], "do_calibration") == 0) {
		CaliItem cali_item;

		if (argv[2] == NULL || argv[2][0] == '\0') {
			printf("Please input  [Calibration Item] !\n\n");
			return 0;
		}
		cali_item = transfer_cali_item_string(argv[2]);
		if (cali_item == -1) {
			printf("Input Wrong [Calibration Item]:%s\n", argv[2]);
			return 0;
		}
		if (do_calibration(cali_item) == 0)
			printf("SUCC!! do_calibration(%s)\n", argv[2]);
		else
			printf("Failed!! do_calibration(%s)\n", argv[2]);
	}
	if (strcmp(argv[1], "apply_calibration") == 0) {
		CaliItem cali_item;

		if (argv[2] == NULL || argv[2][0] == '\0') {
			printf("Please input  [Calibration Item] !\n\n");
			return 0;
		}
		cali_item = transfer_cali_item_string(argv[2]);
		if (cali_item == -1) {
			printf("Input Wrong [Calibration Item]:%s\n", argv[2]);
			return 0;
		}
		if (apply_calibration_data(cali_item) != 0)
			printf("Failed!! apply_calibration_data(%s)\n", argv[2]);
		else
			printf("SUCC!! apply_calibration_data(%s)\n", argv[2]);
	}
	if (strcmp(argv[1], "download_data") == 0) {
		CaliDataPath cali_data_path;

		memset(&cali_data_path, 0, sizeof(CaliDataPath));
		if (argv[2] == NULL || argv[2][0] == '\0') {
			printf("Please input  [Calibration Item] !\n\n");
			return 0;
		}
		if (argv[3] == NULL || argv[3][0] == '\0') {
			printf("Please input  [Data Path] !\n\n");
			return 0;
		}
		cali_data_path.item = transfer_cali_item_string(argv[2]);
		if (cali_data_path.item == -1) {
			printf("Input Wrong [Calibration Item]:%s\n", argv[2]);
			return 0;
		}
		snprintf(cali_data_path.filepath, sizeof(cali_data_path.filepath), "%s", argv[3]);
		if (download_remote_calibration_data(cali_data_path) == 0)
			printf("SUCC!! download_remote_calibration_data(%s)\n", argv[2]);
		else
			printf("Failed!! download_remote_calibration_data(%s)\n", argv[2]);
	}
	if (strcmp(argv[1], "upload_data") == 0) {
		CaliDataPath cali_data_path;

		memset(&cali_data_path, 0, sizeof(CaliDataPath));
		if (argv[2] == NULL || argv[2][0] == '\0') {
			printf("Please input  [Calibration Item] !\n\n");
			return 0;
		}
		if (argv[3] == NULL || argv[3][0] == '\0') {
			printf("Please input  [Data Path] !\n\n");
			return 0;
		}
		cali_data_path.item = transfer_cali_item_string(argv[2]);
		if (cali_data_path.item == -1) {
			printf("Input Wrong [Calibration Item]:%s\n", argv[2]);
			return 0;
		}
		snprintf(cali_data_path.filepath, sizeof(cali_data_path.filepath), "%s", argv[3]);
		if (upload_local_calibration_data(cali_data_path) == 0)
			printf("SUCC!! upload_local_calibration_data(%s)\n", argv[2]);
		else
			printf("Failed!! upload_local_calibration_data(%s)\n", argv[2]);
	}
	return 0;
}
