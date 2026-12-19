#ifndef _CHIP_COMMON_VIF_DRV_INC_DRV_VIF_FILE_IO_H_
#define _CHIP_COMMON_VIF_DRV_INC_DRV_VIF_FILE_IO_H_


typedef void *VIF_FILE_HANDLE;

VIF_FILE_HANDLE VifFileOpen(const char *path);

void VifFileClose(VIF_FILE_HANDLE fd);

int VifFileWrite(VIF_FILE_HANDLE fd, unsigned char *pData, unsigned int nLen);

int VifFileRead(VIF_FILE_HANDLE fd, unsigned char *pData, unsigned int nLen);

#endif
