#ifndef _MDRV_MMFE_IO_H_
#define _MDRV_MMFE_IO_H_

#include <mdrv_mmfe_st.h>

#define MAGIC_MMFE ('m')

#define IOCTL_MMFE_VERSION _IOWR(MAGIC_MMFE, 0,unsigned int)

#define IOCTL_MMFE_S_PARM _IOWR(MAGIC_MMFE, 1,mmfe_parm)

#define IOCTL_MMFE_G_PARM _IOWR(MAGIC_MMFE, 2,mmfe_parm)

#define IOCTL_MMFE_STREAMON _IO(MAGIC_MMFE, 3)

#define IOCTL_MMFE_STREAMOFF _IO(MAGIC_MMFE, 4)

#define IOCTL_MMFE_S_CTRL _IOWR(MAGIC_MMFE, 5,mmfe_ctrl)

#define IOCTL_MMFE_G_CTRL _IOWR(MAGIC_MMFE, 6,mmfe_ctrl)

#define IOCTL_MMFE_S_PICT _IOWR(MAGIC_MMFE, 7,mmfe_buff)

#define IOCTL_MMFE_G_BITS _IOWR(MAGIC_MMFE, 8,mmfe_buff)

#define IOCTL_MMFE_ENCODE _IOWR(MAGIC_MMFE, 9,mmfe_buff[2])

#define IOCTL_MMFE_S_DATA _IOWR(MAGIC_MMFE,10,mmfe_buff)

#endif
