#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "gpio.h"
#include "isp_log.h"
#include "isp_sys_api.h"

static int init_gpio_out(int gpio)
{
	char buf[64];
	int fd;

	fd = IspSysOpen("/sys/class/gpio/export", O_WRONLY);
	if (fd < 0)
		goto fail;
	sprintf(buf, "%d", gpio);
	write(fd, buf, strlen(buf));
	IspSysClose(fd);

	sprintf(buf, "/sys/class/gpio/gpio%d/direction", gpio);
	fd = IspSysOpen(buf, O_WRONLY);
	if (fd < 0)
		goto fail;
	sprintf(buf, "out");
	write(fd, buf, strlen(buf));
	IspSysClose(fd);
	return 0;
fail:
	ISP_ERR("failed to init gpio.\n");
	return -1;
}

static int uninit_gpio(int gpio)
{
	char buf[64];
	int fd = IspSysOpen("/sys/class/gpio/unexport", O_WRONLY);

	sprintf(buf, "%d", gpio);
	write(fd, buf, strlen(buf));
	IspSysClose(fd);
	return 0;
}

static int set_gpio(int gpio, int val)
{
	char buf[64];
	int fd;

	sprintf(buf, "/sys/class/gpio/gpio%d/value", gpio);
	fd = IspSysOpen(buf, O_WRONLY);
	if (fd < 0) {
		ISP_ERR("failed to init gpio.\n");
		return -1;
	}
	sprintf(buf, "%d", val);
	write(fd, buf, strlen(buf));
	IspSysClose(fd);
	return 0;
}

GPIO_HANDLE gpio_ircut_init(int model)
{
	isp_gpio_handle *gpio;

	switch (model) {
	case 0:
		init_gpio_out(69);
		init_gpio_out(70);
		break;
	case 1:
		init_gpio_out(88);
		init_gpio_out(89);
		break;
	}
	gpio = IspSysMalloc(sizeof(*gpio));
	gpio->model = model;
	return gpio;
}

void gpio_ircut_uninit(GPIO_HANDLE handle)
{
	isp_gpio_handle *gpio = handle;

	switch (gpio->model) {
	case 0:
		uninit_gpio(69);
		uninit_gpio(70);
		break;
	case 1:
		uninit_gpio(88);
		uninit_gpio(89);
		break;
	}
	IspSysFree(gpio);
}

int gpio_ircut_set_position(GPIO_HANDLE handle, int pos)
{
	isp_gpio_handle *gpio = handle;

	switch (gpio->model) {
	case 0:
		if (pos == 1) {
			set_gpio(69, 1);
			set_gpio(70, 0);
		} else {
			set_gpio(69, 0);
			set_gpio(70, 1);
		}
		break;
	case 1:
		if (pos == 1) {
			set_gpio(88, 1);
			set_gpio(89, 0);
		} else {
			set_gpio(88, 0);
			set_gpio(89, 1);
		}
		break;
	}
	return 0;
}
