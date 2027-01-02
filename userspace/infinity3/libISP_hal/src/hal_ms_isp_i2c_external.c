#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include "drv_ms_clkpad.h"
#include "hal_ms_isp_i2c_external.h"
#include "isp_sys_api.h"

extern ISP_I2C cus_i2c_probe(void);

#define I2C_SLAVE_FORCE 0x0706
#define I2C_END 0xffff

int g_i2cFile;

int isp_external_i2c_open(i2c_handle_t *handle, app_i2c_cfg *cfg);
int isp_external_i2c_close(i2c_handle_t *handle);

void i2cSetAddress(int address)
{
	ioctl(g_i2cFile, I2C_SLAVE_FORCE, address);
}

int WriteRegisterPair(int slaveAddr, short reg, short value, ISP_I2C_FMT fmt)
{
	unsigned char data[4] = { 0 };
	int len;

	i2cSetAddress(slaveAddr >> 1);
	switch (fmt) {
	case I2C_FMT_A8D8:
		data[0] = reg;
		data[1] = value;
		len = 2;
		break;
	case I2C_FMT_A16D8:
		data[0] = reg >> 8;
		data[1] = reg;
		data[2] = value;
		len = 3;
		break;
	case I2C_FMT_A8D16:
		data[0] = reg;
		data[1] = value >> 8;
		data[2] = value;
		len = 3;
		break;
	case I2C_FMT_A16D16:
		data[0] = reg >> 8;
		data[1] = reg;
		data[2] = value >> 8;
		data[3] = value;
		len = 4;
		break;
	default:
		printf("not support I2C format\n");
		return 0;
	}
	if (write(g_i2cFile, data, len) != len) {
		perror("Write Register");
		return -1;
	}
	return 0;
}

int ReadRegisterPair(int slaveAddr, unsigned int reg, unsigned short *val, ISP_I2C_FMT fmt)
{
	unsigned char reg_addr[2] = { 0 };
	int addr_len;
	int len;

	i2cSetAddress(slaveAddr >> 1);
	switch (fmt) {
	case I2C_FMT_A8D8:
	case I2C_FMT_A8D16:
		reg_addr[0] = reg;
		addr_len = 1;
		break;
	case I2C_FMT_A16D8:
	case I2C_FMT_A16D16:
		reg_addr[0] = reg >> 8;
		reg_addr[1] = reg;
		addr_len = 2;
		break;
	default:
		printf("not support I2C format\n");
		return 0;
	}
	if (write(g_i2cFile, reg_addr, addr_len) != addr_len) {
		perror("Read RegisterPair set register");
		return -1;
	}
	len = fmt == I2C_FMT_A8D16 || fmt == I2C_FMT_A16D16 ? 2 : 1;
	if (read(g_i2cFile, val, len) != len) {
		perror("Read RegisterPair read value");
		return -1;
	}
	return 0;
}

int mstar_external_i2c_setspeed(i2c_handle_t *handle, int system, int target)
{
	return 0;
}

int mstar_external_i2c_setmode(i2c_handle_t *handle, ISP_I2C_MODE mode)
{
	return 0;
}

int mstar_external_i2c_setfmt(i2c_handle_t *handle, ISP_I2C_FMT fmt)
{
	return 0;
}

static inline u16 bus_order(u16 data, ISP_I2C_FMT fmt)
{
	if (fmt == I2C_FMT_A8D16 || fmt == I2C_FMT_A16D16)
		return data << 8 | data >> 8;
	return data & 0xff;
}

int mstar_external_i2c_tx(i2c_handle_t *handle, app_i2c_cfg cfg, short reg, short data)
{
	external_i2c_private_data *pdata = handle->pdata;
	int ret;

	pthread_mutex_lock(&pdata->i2c_mutex);
	ret = WriteRegisterPair(cfg.address, reg, data, cfg.fmt);
	pthread_mutex_unlock(&pdata->i2c_mutex);
	return ret;
}

int mstar_external_i2c_rx(i2c_handle_t *handle, app_i2c_cfg cfg, short reg, volatile short *data)
{
	external_i2c_private_data *pdata = handle->pdata;
	unsigned short tmp_data;
	int ret;

	pthread_mutex_lock(&pdata->i2c_mutex);
	ret = ReadRegisterPair(cfg.address, reg, &tmp_data, cfg.fmt);
	if (ret != -1)
		*data = bus_order(tmp_data, cfg.fmt);
	pthread_mutex_unlock(&pdata->i2c_mutex);
	return ret;
}

int mstar_external_i2c_array_tx(i2c_handle_t *handle, app_i2c_cfg cfg, I2C_ARRAY *pdata, int len)
{
	external_i2c_private_data *private_data = handle->pdata;
	unsigned short i;
	int ret = 0;
	int retry;

	pthread_mutex_lock(&private_data->i2c_mutex);
	for (i = 0; i < len; i++) {
		for (retry = 5; retry > 0; retry--) {
			ret = WriteRegisterPair(cfg.address, pdata[i].reg, pdata[i].data, cfg.fmt);
			if (ret == 0)
				break;
		}
		if (ret == -1) {
			pthread_mutex_unlock(&private_data->i2c_mutex);
			return -1;
		}
	}
	pthread_mutex_unlock(&private_data->i2c_mutex);
	return 0;
}

int mstar_external_i2c_array_tx2(i2c_handle_t *handle, app_i2c_cfg cfg, I2C_ARRAY *pdata)
{
	external_i2c_private_data *private_data = handle->pdata;
	unsigned short i;

	pthread_mutex_lock(&private_data->i2c_mutex);
	for (i = 0; pdata[i].reg != I2C_END && pdata[i].data != I2C_END; i++) {
		if (WriteRegisterPair(cfg.address, pdata[i].reg, pdata[i].data, cfg.fmt) == -1) {
			pthread_mutex_unlock(&private_data->i2c_mutex);
			return -1;
		}
	}
	pthread_mutex_unlock(&private_data->i2c_mutex);
	return 0;
}

int mstar_external_i2c_array_rx(i2c_handle_t *handle, app_i2c_cfg cfg, I2C_ARRAY *pdata, int len)
{
	external_i2c_private_data *private_data = handle->pdata;
	unsigned short tmp_data;
	int i;

	pthread_mutex_lock(&private_data->i2c_mutex);
	for (i = 0; i < len; i++) {
		if (ReadRegisterPair(cfg.address, pdata[i].reg, &tmp_data, cfg.fmt) == -1) {
			pthread_mutex_unlock(&private_data->i2c_mutex);
			return -1;
		}
		pdata[i].data = bus_order(tmp_data, cfg.fmt);
	}
	pthread_mutex_unlock(&private_data->i2c_mutex);
	return 0;
}

int mstar_external_i2c_array_rx2(i2c_handle_t *handle, app_i2c_cfg cfg, I2C_ARRAY *pdata)
{
	external_i2c_private_data *private_data = handle->pdata;
	unsigned short tmp_data;
	int i;

	pthread_mutex_lock(&private_data->i2c_mutex);
	for (i = 0; pdata[i].reg != I2C_END && pdata[i].data != I2C_END; i++) {
		ReadRegisterPair(cfg.address, pdata[i].reg, &tmp_data, cfg.fmt);
		pdata[i].data = bus_order(tmp_data, cfg.fmt);
	}
	pthread_mutex_unlock(&private_data->i2c_mutex);
	return 0;
}

int mstar_external_i2c_get_status(i2c_handle_t *handle, short *status)
{
	return 0;
}

int mstar_external_i2c_reset(i2c_handle_t *handle)
{
	return 0;
}

int mstar_external_i2c_enable(i2c_handle_t *handle, bool enable)
{
	return 0;
}

int mstar_external_i2c_settimeout(i2c_handle_t *handle, int timeout)
{
	return 0;
}

int isp_external_i2c_release(i2c_handle_t *handle)
{
	external_i2c_private_data *pdata = handle->pdata;

	pthread_mutex_destroy(&pdata->i2c_mutex);
	IspSysFree(handle);
	IspSysFree(handle->pdata);
	close(g_i2cFile);
	return 0;
}

int isp_external_i2c_init(i2c_handle_t **handle, volatile void *mem)
{
	i2c_handle_t *i2c_handle;
	external_i2c_private_data *pdata = NULL;
	char devname[32] = { 0 };
	ISP_I2C pad;

	if (!handle)
		return -1;
	i2c_handle = IspSysCalloc(1, sizeof(i2c_handle_t));
	if (!i2c_handle) {
		printf("[%s] i2c_handle calloc fail\n", __FUNCTION__);
		goto fail;
	}
	pdata = IspSysCalloc(1, sizeof(external_i2c_private_data));
	if (!pdata) {
		printf("[%s] pdata calloc fail\n", __FUNCTION__);
		goto fail;
	}
	pad = cus_i2c_probe();
	if (pad == ISP_I2C_EXTERNAL_0)
		strcpy(devname, "/dev/i2c-0");
	else if (pad == ISP_I2C_EXTERNAL_1)
		strcpy(devname, "/dev/i2c-1");
	g_i2cFile = open(devname, O_RDWR | O_NONBLOCK);
	if (g_i2cFile < 0) {
		perror("i2c Open");
		goto fail;
	}
	i2c_handle->i2c_open = isp_external_i2c_open;
	i2c_handle->i2c_close = isp_external_i2c_close;
	pdata->i2c_setmode = mstar_external_i2c_setmode;
	pdata->i2c_setfmt = mstar_external_i2c_setfmt;
	pdata->i2c_setspeed = mstar_external_i2c_setspeed;
	i2c_handle->i2c_tx = mstar_external_i2c_tx;
	i2c_handle->i2c_rx = mstar_external_i2c_rx;
	i2c_handle->i2c_array_tx = mstar_external_i2c_array_tx;
	i2c_handle->i2c_array_rx = mstar_external_i2c_array_rx;
	pdata->i2c_get_status = mstar_external_i2c_get_status;
	pdata->i2c_reset = mstar_external_i2c_reset;
	pdata->i2c_enable = mstar_external_i2c_enable;
	i2c_handle->pdata = pdata;
	pthread_mutex_init(&pdata->i2c_mutex, NULL);
	*handle = i2c_handle;
	return 0;

fail:
	if (i2c_handle)
		free(i2c_handle);
	if (pdata)
		free(pdata);
	return -1;
}

int isp_external_i2c_open(i2c_handle_t *handle, app_i2c_cfg *cfg)
{
	return 0;
}

int isp_external_i2c_close(i2c_handle_t *handle)
{
	return 0;
}

static inline void i2c_fill_cfg(app_i2c_cfg *cfg, u32 SlaveAddr, u32 AddrWidth, u32 DataWidth, u32 I2CSpeed)
{
	cfg->address = SlaveAddr;
	cfg->speed = I2CSpeed;
	cfg->mode = I2C_NORMAL_MODE;
	if (AddrWidth == 8)
		cfg->fmt = DataWidth == 8 ? I2C_FMT_A8D8 : I2C_FMT_A8D16;
	else if (AddrWidth == 16)
		cfg->fmt = DataWidth == 8 ? I2C_FMT_A16D8 : I2C_FMT_A16D16;
}

int externalWriteI2C(i2c_handle_t *handle, u32 SlaveAddr, u32 AddrWidth, u32 DataWidth, u32 I2CSpeed,
		     u32 Addr, u32 Data)
{
	app_i2c_cfg cfg;

	i2c_fill_cfg(&cfg, SlaveAddr, AddrWidth, DataWidth, I2CSpeed);
	mstar_external_i2c_setfmt(handle, cfg.fmt);
	return mstar_external_i2c_tx(handle, cfg, Addr, Data);
}

int externalReadI2C(i2c_handle_t *handle, u32 SlaveAddr, u32 AddrWidth, u32 DataWidth, u32 I2CSpeed,
		    u32 Addr, u32 *data)
{
	int ret;
	u16 d;
	app_i2c_cfg cfg;

	i2c_fill_cfg(&cfg, SlaveAddr, AddrWidth, DataWidth, I2CSpeed);
	mstar_external_i2c_setfmt(handle, cfg.fmt);
	ret = mstar_external_i2c_rx(handle, cfg, Addr, (short *)&d);
	*data = d;
	return ret;
}
