#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/mman.h>
#include <sys/shm.h>
#include <sys/stat.h>
#include <unistd.h>

#include "iqserver_cali_func.h"
#include "mi_isp.h"

#define CALI_SHM_KEY 6000
#define CALI_FILE_MAX (1024 * 1024)

unsigned int mi_crc32(unsigned char *data, unsigned int len);

/* path of the calibration data base, shared by all processes */
typedef struct {
	char db_path[CALI_PATH_LEN];
} cali_shm_t;

static void *cali_shm_read(void)
{
	int shmid;
	void *shared_memory;

	if ((shmid = shmget(CALI_SHM_KEY, sizeof(cali_shm_t), 0666 | IPC_CREAT)) == -1)
		return NULL;
	if ((int)(shared_memory = shmat(shmid, NULL, 0)) == -1)
		return NULL;
	return shared_memory;
}

/* paths from a file: each must end inside its field */
static void end_paths(CaliDBInfo *calidb)
{
	char *path;

	for (path = (char *)calidb; path < (char *)(calidb + 1); path += CALI_PATH_LEN)
		path[CALI_PATH_LEN - 1] = '\0';
}

static int is_db(const CaliDBInfo *calidb)
{
	const char *path;

	for (path = (const char *)calidb; path < (const char *)(calidb + 1); path += CALI_PATH_LEN)
		if (path[CALI_PATH_LEN - 1] != '\0')
			return 0;
	return 1;
}

static int is_cali_data(char *data, S32 size)
{
	unsigned int checksum;

	if (size <= (S32)sizeof(checksum))
		return 0;
	memcpy(&checksum, data, sizeof(checksum));
	return checksum == mi_crc32((unsigned char *)data + sizeof(checksum), size - sizeof(checksum));
}

/*
 * A client names the files that are written. Only a new or an empty file, a data base (db) or a calibration file
 * may be written, so that no other file of the camera is lost. The file is checked and written through the same
 * descriptor: its name may point to another one meanwhile.
 */
static FILE *open_for_write(const char *path, int db)
{
	struct stat st;
	char *data;
	FILE *fp;
	int fd, ok = 0;

	fd = open(path, O_RDWR | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);
	if (fd < 0 && errno == ENOENT)
		fd = open(path, O_RDWR | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0666);
	if (fd < 0)
		return NULL;
	if (fstat(fd, &st) == 0 && S_ISREG(st.st_mode)) {
		if (st.st_size == 0) {
			ok = 1;
		} else if (db ? st.st_size == sizeof(CaliDBInfo) : st.st_size <= CALI_FILE_MAX) {
			data = malloc(st.st_size);
			if (data != NULL && pread(fd, data, st.st_size, 0) == st.st_size)
				ok = db ? is_db((CaliDBInfo *)data) : is_cali_data(data, st.st_size);
			free(data);
		}
	}
	if (!ok)
		printf("[%s] is not a calibration file, it is not overwritten\n", path);
	if (!ok || ftruncate(fd, 0) != 0 || (fp = fdopen(fd, "wb")) == NULL) {
		close(fd);
		return NULL;
	}
	return fp;
}

/* Writes all and closes the file; after an error it is left empty, which may be written again. */
static int write_and_close(FILE *fp, const void *data, size_t size)
{
	int ret = 0;

	if (fwrite(data, 1, size, fp) != size || fflush(fp) != 0) {
		if (ftruncate(fileno(fp), 0) != 0)
			printf("calibration file: cannot be emptied\n");
		ret = -1;
	}
	fclose(fp);
	return ret;
}

int IQSERVER_set_calibration_db_path(char *path)
{
	int ret = 0;
	FILE *fp;
	cali_shm_t *cali_shm;
	CaliDBInfo calidb;

	memset(&calidb, 0, sizeof(CaliDBInfo));
	if ((fp = open_for_write(path, 1)) == NULL) {
		printf("\n\n[%s(%d)]  Open File Failed!!!\n\n", __FUNCTION__, 42);
		return -1;
	}
	if (write_and_close(fp, &calidb, sizeof(CaliDBInfo)) != 0)
		return -1;
	cali_shm = cali_shm_read();
	if (cali_shm != NULL) {
		snprintf(cali_shm->db_path, CALI_PATH_LEN, "%s", path);
		shmdt(cali_shm);
	} else {
		ret = -1;
	}
	return ret;
}

int IQSERVER_get_calibration_db_path(char *path)
{
	cali_shm_t *cali_shm = cali_shm_read();

	if (cali_shm == NULL) {
		strcpy(path, DEFAULT_CALI_DB_PATH);
		return 0;
	}
	if (cali_shm->db_path[0] != '\0') {
		snprintf(path, CALI_PATH_LEN, "%s", cali_shm->db_path);
	} else {
		strcpy(cali_shm->db_path, DEFAULT_CALI_DB_PATH);
		strcpy(path, DEFAULT_CALI_DB_PATH);
	}
	shmdt(cali_shm);
	return 0;
}

int IQSERVER_init_calibration_db(char *db_path, CaliDBInfo *calidb)
{
	FILE *fp;
	int ret = 0;

	memset(calidb, 0, sizeof(CaliDBInfo));
	strcpy(calidb->awb_path, "/data/cfg/awb_cali.data");
	strcpy(calidb->ae_path, "/data/cfg/ae_cali.data");
	strcpy(calidb->obc_path, "/data/cfg/obc_cali.data");
	strcpy(calidb->mingain_path, "/data/cfg/mingain_cali.data");
	strcpy(calidb->shutter_path, "/data/cfg/shutter_cali.data");
	strcpy(calidb->gain_path, "/data/cfg/gain_cali.data");
	strcpy(calidb->dpc_path, "/data/cfg/dpc_cali.data");
	strcpy(calidb->alsc_path, "/data/cfg/alsc_cali.data");
	strcpy(calidb->fpn_path, "/data/cfg/fpn_cali.data");

	if ((fp = open_for_write(db_path, 1)) == NULL) {
		printf("\n\n  [%d]  Open File Failed!!!\n\n", 87);
		return -1;
	}
	ret = write_and_close(fp, calidb, sizeof(CaliDBInfo));
	return ret;
}

int IQSERVER_read_calibration_db(CaliDBInfo *calidb)
{
	FILE *fp;
	int ret = 0;
	char cali_db_path[CALI_PATH_LEN];

	memset(cali_db_path, 0, sizeof(cali_db_path));
	IQSERVER_get_calibration_db_path(cali_db_path);
	printf("\n\n[%s->%d]:cali_db_path=%s\n", __FUNCTION__, 106, cali_db_path);

	memset(calidb, 0, sizeof(CaliDBInfo));
	if (access(cali_db_path, F_OK) == 0) {
		if ((fp = fopen(cali_db_path, "rb")) == NULL) {
			printf("\n\n [%d] Open File Failed!!!\n\n", 110);
			ret = -1;
			goto exit;
		}
		fread(calidb, sizeof(CaliDBInfo), 1, fp);
		fclose(fp);
		end_paths(calidb);
	} else {
		ret = IQSERVER_init_calibration_db(cali_db_path, calidb);
	}
exit:
	return ret;
}

int IQSERVER_read_user_calibration_db(CaliDBInfo *calidb, char *db_path)
{
	FILE *fp;
	int ret = 0;

	memset(calidb, 0, sizeof(CaliDBInfo));
	if (access(db_path, F_OK) == 0) {
		if ((fp = fopen(db_path, "rb")) == NULL) {
			printf("\n\n [%d] Open File Failed!!!\n\n", 130);
			ret = -1;
			goto exit;
		}
		fread(calidb, sizeof(CaliDBInfo), 1, fp);
		fclose(fp);
		end_paths(calidb);
	} else {
		ret = -1;
	}
exit:
	return ret;
}

int IQSERVER_write_calibration_db(CaliDataPath cali_data)
{
	FILE *fp;
	int ret = 0;
	CaliDBInfo calidb;
	char cali_db_path[CALI_PATH_LEN];

	memset(cali_db_path, 0, sizeof(cali_db_path));
	memset(&calidb, 0, sizeof(CaliDBInfo));
	IQSERVER_get_calibration_db_path(cali_db_path);
	printf("\n\n[%s->%d]:cali_db_path=%s\n", __FUNCTION__, 152, cali_db_path);

	if (access(cali_db_path, F_OK) == 0) {
		if ((fp = fopen(cali_db_path, "rb")) == NULL) {
			printf("\n\n [%d] Open File Failed!!!\n\n", 155);
			return -1;
		}
		fread(&calidb, sizeof(CaliDBInfo), 1, fp);
		fclose(fp);
		end_paths(&calidb);
	}

	if (cali_data.item == CALI_ITEN_AWB)
		strcpy(calidb.awb_path, cali_data.filepath);
	else if (cali_data.item == CALI_ITEN_AE)
		strcpy(calidb.ae_path, cali_data.filepath);
	else if (cali_data.item == CALI_ITEN_OBC)
		strcpy(calidb.obc_path, cali_data.filepath);
	else if (cali_data.item == CALI_ITEN_MINGAIN)
		strcpy(calidb.mingain_path, cali_data.filepath);
	else if (cali_data.item == CALI_ITEN_SHUTTERLINEARITY)
		strcpy(calidb.shutter_path, cali_data.filepath);
	else if (cali_data.item == CALI_ITEN_GAINLINEARITY)
		strcpy(calidb.gain_path, cali_data.filepath);
	else if (cali_data.item == CALI_ITEN_DPC)
		strcpy(calidb.dpc_path, cali_data.filepath);
	else if (cali_data.item == CALI_ITEN_ALSC)
		strcpy(calidb.alsc_path, cali_data.filepath);
	else if (cali_data.item == CALI_ITEN_FPN)
		strcpy(calidb.fpn_path, cali_data.filepath);

	if ((fp = open_for_write(cali_db_path, 1)) == NULL) {
		printf("\n\n  [%d]  Open File Failed!!!\n\n", 196);
		return -1;
	}
	ret = write_and_close(fp, &calidb, sizeof(CaliDBInfo));
	return ret;
}

int IQSERVER_save_calibration_data(char *pData, S32 data_size, CaliDataPath cali_data)
{
	int ret = 0;
	FILE *fd;
	char filename[CALI_PATH_LEN];

	snprintf(filename, sizeof(filename), "%s", cali_data.filepath);
	printf("cali_data.filepath=%s\n", cali_data.filepath);
	if (!is_cali_data(pData, data_size)) {
		printf("calibration data: checksum failed\n");
		return -1;
	}
	fd = open_for_write(filename, 0);
	if (fd == NULL) {
		printf("open file[%s] failed\n", filename);
		return -1;
	}
	if (write_and_close(fd, pData, data_size) != 0) {
		printf("write file[%s] failed\n", filename);
		return -1;
	}
	ret = IQSERVER_write_calibration_db(cali_data);
	return ret;
}

int IQSERVER_get_cali_data_path(CaliDataPath *cali_data)
{
	int ret = 0;
	CaliDBInfo cali_db;

	if (IQSERVER_read_calibration_db(&cali_db) != 0) {
		printf("cali db do not exist!!\n");
		return -1;
	}
	if (cali_data->item == CALI_ITEN_AWB)
		strcpy(cali_data->filepath, cali_db.awb_path);
	if (cali_data->item == CALI_ITEN_AE)
		strcpy(cali_data->filepath, cali_db.ae_path);
	if (cali_data->item == CALI_ITEN_OBC)
		strcpy(cali_data->filepath, cali_db.obc_path);
	if (cali_data->item == CALI_ITEN_MINGAIN)
		strcpy(cali_data->filepath, cali_db.mingain_path);
	if (cali_data->item == CALI_ITEN_SHUTTERLINEARITY)
		strcpy(cali_data->filepath, cali_db.shutter_path);
	if (cali_data->item == CALI_ITEN_GAINLINEARITY)
		strcpy(cali_data->filepath, cali_db.gain_path);
	if (cali_data->item == CALI_ITEN_DPC)
		strcpy(cali_data->filepath, cali_db.dpc_path);
	if (cali_data->item == CALI_ITEN_ALSC)
		strcpy(cali_data->filepath, cali_db.alsc_path);
	if (cali_data->item == CALI_ITEN_FPN)
		strcpy(cali_data->filepath, cali_db.fpn_path);
	return ret;
}

int IQSERVER_load_calibration_data(char **pData, S32 *data_size, CaliItem cali_item)
{
	int ret = 0;
	CaliDataPath cali_data;
	int fd_from;
	char *cali_data_buf;
	struct stat stat_p;

	cali_data.item = cali_item;
	cali_data.filepath[0] = '\0';
	ret = IQSERVER_get_cali_data_path(&cali_data);
	if (ret != 0) {
		printf("can't get file path!!\n");
		return -1;
	}
	printf("cali data .path=%s\n\n", cali_data.filepath);

	if (access(cali_data.filepath, F_OK) == 0) {
		if ((fd_from = open(cali_data.filepath, O_RDONLY)) == -1) {
			printf("Unable to open file:%s\n", cali_data.filepath);
			return -1;
		}
		if (stat(cali_data.filepath, &stat_p) == -1) {
			printf("file: stat error\n");
			close(fd_from);
			return -1;
		}
		cali_data_buf = mmap(NULL, stat_p.st_size, PROT_READ, MAP_SHARED, fd_from, 0);
		if (cali_data_buf == MAP_FAILED) {
			printf("mmap error\n");
			close(fd_from);
			return -1;
		}
		*pData = malloc(stat_p.st_size);
		if (*pData == NULL) {
			munmap(cali_data_buf, stat_p.st_size);
			close(fd_from);
			return -1;
		}
		*data_size = stat_p.st_size;
		printf("[%s]:data_size=%d\n", __FUNCTION__, *data_size);
		memcpy(*pData, cali_data_buf, stat_p.st_size);
		munmap(cali_data_buf, stat_p.st_size);
		close(fd_from);
	} else {
		return -1;
	}
	return ret;
}

int load_whole_calibration_data(char **pData, S32 *data_size, CaliItem cali_item)
{
	static MI_RET (*const item_size[])(U32, S32 *) = {
		[CALI_ITEN_AWB] = MI_ISP_CaliAWBDataSize,
		[CALI_ITEN_AE] = MI_ISP_CaliBVAVDataSize,
		[CALI_ITEN_OBC] = MI_ISP_CaliOBDataSize,
		[CALI_ITEN_MINGAIN] = MI_ISP_CaliMinGainDataSize,
		[CALI_ITEN_SHUTTERLINEARITY] = MI_ISP_CaliShutterLinearityDataSize,
		[CALI_ITEN_GAINLINEARITY] = MI_ISP_CaliGainLinearityDataSize,
		[CALI_ITEN_DPC] = MI_ISP_CaliSDCDataSize,
		[CALI_ITEN_ALSC] = MI_ISP_CaliALSCDataSize,
		[CALI_ITEN_FPN] = MI_ISP_CaliFPNDataSize,
	};
	S32 size = 0;

	if ((U32)cali_item >= sizeof(item_size) / sizeof(item_size[0]))
		return -1;
	if (IQSERVER_load_calibration_data(pData, data_size, cali_item) != 0)
		return -1;
	if (item_size[cali_item](0, &size) != 0 || *data_size < size) {
		printf("calibration data is too short: %d, %d needed\n", *data_size, size);
		free(*pData);
		*pData = NULL;
		return -1;
	}
	return 0;
}

int IQSERVER_load_xml_data(char **pData, S32 *data_size)
{
	int ret = 0;
	int fd_from;
	char filepath[CALI_PATH_LEN] = "/data/cfg/I3_isp_api.xml";
	char *xml_data_buf;
	struct stat stat_p;

	printf("ISP_API_XML .path=%s\n\n", filepath);

	if (access(filepath, F_OK) == 0) {
		if ((fd_from = open(filepath, O_RDONLY)) == -1) {
			printf("Unable to open file:%s\n", filepath);
			return -1;
		}
		if (stat(filepath, &stat_p) == -1) {
			printf("file: stat error\n");
			close(fd_from);
			return -1;
		}
		xml_data_buf = mmap(NULL, stat_p.st_size, PROT_READ, MAP_SHARED, fd_from, 0);
		if (xml_data_buf == MAP_FAILED) {
			printf("mmap error\n");
			close(fd_from);
			return -1;
		}
		*pData = malloc(stat_p.st_size);
		if (*pData == NULL) {
			munmap(xml_data_buf, stat_p.st_size);
			close(fd_from);
			return -1;
		}
		*data_size = stat_p.st_size;
		printf("[%s]:data_size=%d\n", __FUNCTION__, *data_size);
		memcpy(*pData, xml_data_buf, stat_p.st_size);
		munmap(xml_data_buf, stat_p.st_size);
		close(fd_from);
	} else {
		return -1;
	}
	return ret;
}

int IQSERVER_load_all_calibration_data(char *db_path)
{
	int ret = 0;
	CaliDBInfo calidb;
	char *pData = NULL;
	U32 channel = 0;
	S32 data_size;

	printf("db_path=%s\n", db_path);
	ret = IQSERVER_read_user_calibration_db(&calidb, db_path);
	if (ret != 0) {
		printf("cali db do not exist!!\n");
		ret = -1;
		goto exit;
	}

	if (calidb.ae_path[0] != '\0') {
		printf("APPLY AE Cali Data\n\n");
		ret = load_whole_calibration_data(&pData, &data_size, CALI_ITEN_AE);
		if (ret == 0) {
			ret = MI_ISP_CaliBVAVApply(channel, pData);
			printf("ret=%d\n", ret);
		}
		if (pData != NULL) {
			free(pData);
			pData = NULL;
		}
	}

	if (calidb.awb_path[0] != '\0') {
		printf("APPLY AWB Cali Data\n\n");
		ret = load_whole_calibration_data(&pData, &data_size, CALI_ITEN_AWB);
		if (ret == 0) {
			ret = MI_ISP_CaliAWBApply(channel, pData);
			printf("ret=%d\n", ret);
		}
		if (pData != NULL) {
			free(pData);
			pData = NULL;
		}
	}

	if (calidb.dpc_path[0] != '\0') {
		printf("APPLY DPC Cali Data\n\n");
		ret = load_whole_calibration_data(&pData, &data_size, CALI_ITEN_DPC);
		if (ret == 0) {
			ret = MI_ISP_CaliSDCApply(channel, pData);
			printf("ret=%d\n", ret);
		}
		if (pData != NULL) {
			free(pData);
			pData = NULL;
		}
	}

	if (calidb.obc_path[0] != '\0') {
		printf("APPLY OBC Cali Data\n\n");
		ret = load_whole_calibration_data(&pData, &data_size, CALI_ITEN_OBC);
		if (ret == 0) {
			ret = MI_ISP_CaliOBApply(channel, pData);
			printf("ret=%d\n", ret);
		}
		if (pData != NULL) {
			free(pData);
			pData = NULL;
		}
	}

	if (calidb.mingain_path[0] != '\0') {
		printf("APPLY MINGAIN Cali Data\n\n");
		ret = load_whole_calibration_data(&pData, &data_size, CALI_ITEN_MINGAIN);
		if (ret == 0) {
			ret = MI_ISP_CaliMinGainApply(channel, pData);
			printf("ret=%d\n", ret);
		}
		if (pData != NULL) {
			free(pData);
			pData = NULL;
		}
	}

	if (calidb.alsc_path[0] != '\0') {
		printf("APPLY ALSC Cali Data\n\n");
		ret = load_whole_calibration_data(&pData, &data_size, CALI_ITEN_ALSC);
		if (ret == 0) {
			ret = MI_ISP_CaliALSCApply(channel, pData);
			printf("ret=%d\n", ret);
		}
		if (pData != NULL) {
			free(pData);
			pData = NULL;
		}
	}

	if (calidb.shutter_path[0] != '\0') {
		printf("APPLY SHUTTERLINEARITY Cali Data\n\n");
		ret = load_whole_calibration_data(&pData, &data_size, CALI_ITEN_SHUTTERLINEARITY);
		if (ret == 0) {
			ret = MI_ISP_CaliShutterLinearityApply(channel, pData);
			printf("ret=%d\n", ret);
		}
		if (pData != NULL) {
			free(pData);
			pData = NULL;
		}
	}

	if (calidb.gain_path[0] != '\0') {
		printf("APPLY GAINLINEARITY Cali Data\n\n");
		ret = load_whole_calibration_data(&pData, &data_size, CALI_ITEN_GAINLINEARITY);
		if (ret == 0) {
			ret = MI_ISP_CaliGainLinearityApply(channel, pData);
			printf("ret=%d\n", ret);
		}
		if (pData != NULL) {
			free(pData);
			pData = NULL;
		}
	}

	if (calidb.fpn_path[0] != '\0') {
		printf("APPLY FPN Cali Data\n\n");
		ret = load_whole_calibration_data(&pData, &data_size, CALI_ITEN_FPN);
		if (ret == 0) {
			ret = MI_ISP_CaliFPNApply(channel, pData);
			printf("ret=%d\n", ret);
		}
		if (pData != NULL) {
			free(pData);
			pData = NULL;
		}
	}

exit:
	return ret;
}
