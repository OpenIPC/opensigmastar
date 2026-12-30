#ifndef _CHIP_COMMON_ISP_DRV_INC_ISPLOG_H_
#define _CHIP_COMMON_ISP_DRV_INC_ISPLOG_H_


void IspLogSetEn(int id, int en);

unsigned int IspLogGetEn(void);

void IspLogPrintTimeStamp(char *msg);

#endif
