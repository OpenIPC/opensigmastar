#ifndef _MDIV_MVHE_IO_H_
#define _MDIV_MVHE_IO_H_

#include "mdrv_mvhe_st.h"

#define MAGIC_MVHE ('v')

#define IOCTL_MVHE_VERSION _IOWR(MAGIC_MVHE, 0,unsigned int)

#define IOCTL_MVHE_S_PARM _IOWR(MAGIC_MVHE, 1,mvhe_parm)

#define IOCTL_MVHE_G_PARM _IOWR(MAGIC_MVHE, 2,mvhe_parm)

#define IOCTL_MVHE_STREAMON _IO(MAGIC_MVHE, 3)

#define IOCTL_MVHE_STREAMOFF _IO(MAGIC_MVHE, 4)

#define IOCTL_MVHE_S_CTRL _IOWR(MAGIC_MVHE, 5,mvhe_ctrl)

#define IOCTL_MVHE_G_CTRL _IOWR(MAGIC_MVHE, 6,mvhe_ctrl)

#define IOCTL_MVHE_S_PICT _IOWR(MAGIC_MVHE, 7,mvhe_buff)

#define IOCTL_MVHE_G_BITS _IOWR(MAGIC_MVHE, 8,mvhe_buff)

#define IOCTL_MVHE_ENCODE _IOWR(MAGIC_MVHE, 9,mvhe_buff[2])

#define IOCTL_MVHE_S_DATA _IOWR(MAGIC_MVHE,10,mvhe_buff)

#endif
