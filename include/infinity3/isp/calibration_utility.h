#ifndef _CALIBRATION_UTILITY_H_
#define _CALIBRATION_UTILITY_H_

#include "MsTypes.h"
#include "calibration_api.h"

unsigned int crc32(unsigned char *data, unsigned int len);
u32 encap_cali_data(char *cali_data_buf, u32 data_type, u32 data_len, char *encap_data_buf);
u32 extract_cali_data(char *encap_data_buf, CaliDataHeader *header, char **cali_data_buf);

#endif
