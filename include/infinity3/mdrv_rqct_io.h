#ifndef _MDRV_RQCT_IO_H_
#define _MDRV_RQCT_IO_H_

#include "mdrv_rqct_st.h"

#define MAGIC_RQCT ('q')

#define IOCTL_RQCT_VERSION _IOWR(MAGIC_RQCT, 0,unsigned int)

#define IOCTL_RQCT_S_CONF _IOWR(MAGIC_RQCT, 1,rqct_conf)

#define IOCTL_RQCT_G_CONF _IOWR(MAGIC_RQCT, 2,rqct_conf)

#endif
