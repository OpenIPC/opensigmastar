#include <fcntl.h>
#include <sys/ioctl.h>
#include "isp_ioctl.h"
#include "isp_log.h"
#include "isp_sys_api.h"
#include "mdrv_isp_io_st.h"

#define ISP_DEV "/dev/isp"
#define IOCTL_ISP_CLOCK_CTL _IO('I', 0x1)
#define IOCTL_ISP_GET_ISP_FLAG _IO('I', 0x4)

int isp_clock_ctl(unsigned int id, unsigned int rate, bool enable)
{
	isp_ioctl_clock_ctl ctl = { .id = id, .rate = rate, .enable = enable };
	int fd = IspSysOpen(ISP_DEV, O_RDWR);
	int ret;

	if (fd < 0) {
		/* the descriptor for a %s: kept from SigmaStar's library */
		ISP_ERR("Failed to open device %s\n", (char *)fd);
		return -1;
	}
	ret = ioctl(fd, IOCTL_ISP_CLOCK_CTL, &ctl);
	IspSysClose(fd);
	return ret;
}

u32 isp_ioctl_get_isp_flag(void)
{
	isp_ioctl_isp_flag ctl;
	int fd = IspSysOpen(ISP_DEV, O_RDWR);

	if (fd < 0)
		return -1;
	ctl.flag = 3;
	ioctl(fd, IOCTL_ISP_GET_ISP_FLAG, &ctl);
	IspSysClose(fd);
	return ctl.flag;
}

int IspIoctl(int ctl, void *data)
{
	int fd = IspSysOpen(ISP_DEV, O_RDWR);
	int ret = ioctl(fd, ctl, data);

	IspSysClose(fd);
	return ret;
}
