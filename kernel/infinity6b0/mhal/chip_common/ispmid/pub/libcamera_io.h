#ifndef _MHAL_CHIP_COMMON_ISPMID_PUB_LIBCAMERA_IO_H_
#define _MHAL_CHIP_COMMON_ISPMID_PUB_LIBCAMERA_IO_H_


int MS_CAM_IspApiSet(unsigned int nChannel, unsigned int nCtlID, unsigned int nSize, void *pData);

int MS_CAM_IspApiGet(unsigned int nChannel, unsigned int nCtlID, unsigned int nSize, void *pData);

typedef struct
{
    int (*fpIspApiSet)(unsigned int, unsigned int, unsigned int, void *);
    int (*fpIspApiGet)(unsigned int, unsigned int, unsigned int, void *);
} IspCmdFilter_t;

#endif
