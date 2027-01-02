#ifndef _IQSERVER_CALI_FUNC_H_
#define _IQSERVER_CALI_FUNC_H_

#include "mi_common.h"

#define CALI_PATH_LEN 128
#define DEFAULT_CALI_DB_PATH "/data/cfg/calibration.db"

typedef enum {
	CALI_ITEN_AWB = 0,
	CALI_ITEN_AE = 1,
	CALI_ITEN_OBC = 2,
	CALI_ITEN_MINGAIN = 3,
	CALI_ITEN_SHUTTERLINEARITY = 4,
	CALI_ITEN_GAINLINEARITY = 5,
	CALI_ITEN_DPC = 6,
	CALI_ITEN_ALSC = 7,
	CALI_ITEN_FPN = 8,
} CaliItem;

/* which calibration files exist */
typedef struct {
	BOOL bAWB;
	BOOL bAE;
	BOOL bOBC;
	BOOL bMINGAIN;
	BOOL bSHUTTER;
	BOOL bGAIN;
	BOOL bDPC;
	BOOL bALSC;
	BOOL bFPN;
} CalibrationINFO;

typedef struct {
	CaliItem item;
	char filepath[CALI_PATH_LEN];
} CaliDataPath;

typedef struct {
	char path[CALI_PATH_LEN];
} CaliDBPath;

/* the calibration data base: a file with the paths of the calibration files */
typedef struct {
	char awb_path[CALI_PATH_LEN];
	char ae_path[CALI_PATH_LEN];
	char obc_path[CALI_PATH_LEN];
	char mingain_path[CALI_PATH_LEN];
	char shutter_path[CALI_PATH_LEN];
	char gain_path[CALI_PATH_LEN];
	char dpc_path[CALI_PATH_LEN];
	char alsc_path[CALI_PATH_LEN];
	char fpn_path[CALI_PATH_LEN];
} CaliDBInfo;

int IQSERVER_set_calibration_db_path(char *path);
int IQSERVER_get_calibration_db_path(char *path);
int IQSERVER_init_calibration_db(char *db_path, CaliDBInfo *calidb);
int IQSERVER_read_calibration_db(CaliDBInfo *calidb);
int IQSERVER_read_user_calibration_db(CaliDBInfo *calidb, char *db_path);
int IQSERVER_write_calibration_db(CaliDataPath cali_data);
int IQSERVER_save_calibration_data(char *pData, S32 data_size, CaliDataPath cali_data);
int IQSERVER_get_cali_data_path(CaliDataPath *cali_data);
int IQSERVER_load_calibration_data(char **pData, S32 *data_size, CaliItem cali_item);
/* the same, but fails when the file is shorter than what libmi_isp reads and writes */
__attribute__((visibility("hidden"))) int load_whole_calibration_data(char **pData, S32 *data_size, CaliItem cali_item);
int IQSERVER_load_xml_data(char **pData, S32 *data_size);
int IQSERVER_load_all_calibration_data(char *db_path);

#endif
