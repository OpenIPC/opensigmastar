#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "hal_ms_isp_i2c.h"
#include "isp_log.h"
#include "isp_sys_api.h"
#include "msiomap.h"

#define I2C_READY_POLLS 625000000
#define I2C_END 0xffff

int isp_i2c_open(i2c_handle_t *handle, app_i2c_cfg *cfg);
int isp_i2c_close(i2c_handle_t *handle);

static inline void _udelay(unsigned int us)
{
	volatile u32 loop = us * 970;

	while (loop)
		loop--;
}

static inline int mstar_i2c_ready(i2c_handle_t *handle, int ms)
{
	i2c_private_data *pdata = handle->pdata;
	int count = 0;

	while (pdata->i2c_cfg->reg_m2s_status) {
		if (++count == I2C_READY_POLLS) {
			ISP_ERR("%d: I2C Timeout!\n", ms);
			return -1;
		}
	}
	return 0;
}

int mstar_i2c_setspeed(i2c_handle_t *handle, int system, int target)
{
	i2c_private_data *pdata = handle->pdata;
	int prescale = system / (target * 4);

	pdata->i2c_cfg->reg_sen_prescale = prescale > 1024 ? 1023 : prescale - 1;
	return 0;
}

int mstar_i2c_setmode(i2c_handle_t *handle, ISP_I2C_MODE mode)
{
	i2c_private_data *pdata = handle->pdata;

	switch (mode) {
	case I2C_LEGACY_MODE:
		pdata->i2c_cfg->reg_sen_m2s_mode = 1;
		break;
	case I2C_NORMAL_MODE:
		pdata->i2c_cfg->reg_sen_m2s_mode = 0;
		break;
	}
	return 0;
}

int mstar_i2c_setfmt(i2c_handle_t *handle, ISP_I2C_FMT fmt)
{
	i2c_private_data *pdata = handle->pdata;
	volatile isp7_i2c_cfg_t *i2c_cfg = pdata->i2c_cfg;

	switch (fmt) {
	case I2C_FMT_A8D16:
		i2c_cfg->reg_sen_m2s_cmd_bl = 1;
		i2c_cfg->reg_sen_m2s_reg_adr_mode = 0;
		break;
	case I2C_FMT_A16D16:
		i2c_cfg->reg_sen_m2s_cmd_bl = 1;
		i2c_cfg->reg_sen_m2s_reg_adr_mode = 1;
		break;
	case I2C_FMT_A16D8:
		i2c_cfg->reg_sen_m2s_cmd_bl = 0;
		i2c_cfg->reg_sen_m2s_reg_adr_mode = 1;
		break;
	default:
		i2c_cfg->reg_sen_m2s_cmd_bl = 0;
		i2c_cfg->reg_sen_m2s_reg_adr_mode = 0;
		break;
	}
	return 0;
}

static inline void i2c_setup(i2c_handle_t *handle, const app_i2c_cfg *cfg)
{
	i2c_private_data *pdata = handle->pdata;

	pdata->i2c_setfmt(handle, cfg->fmt);
	pdata->i2c_setmode(handle, cfg->mode);
	pdata->i2c_setspeed(handle, pdata->u4ISPClk, cfg->speed);
}

/* Slave and register address; the write starts the transfer. */
static inline void i2c_start(volatile isp7_i2c_cfg_t *i2c_cfg, ISP_I2C_FMT fmt, u16 rw_addr, u16 reg)
{
	switch (fmt) {
	case I2C_FMT_A16D16:
	case I2C_FMT_A16D8:
		i2c_cfg->reg_sen_m2s_2nd_reg_adr = reg & 0xff;
		i2c_cfg->reg_sen_m2s_cmd = rw_addr | (reg & 0xff00);
		break;
	default:
		i2c_cfg->reg_sen_m2s_2nd_reg_adr = 0;
		i2c_cfg->reg_sen_m2s_cmd = rw_addr | (reg & 0xff) << 8;
		break;
	}
}

static inline void i2c_put_data(volatile isp7_i2c_cfg_t *i2c_cfg, ISP_I2C_FMT fmt, u16 data)
{
	if (fmt == I2C_FMT_A8D16 || fmt == I2C_FMT_A16D16)
		i2c_cfg->reg_sen_m2s_rw_d = data >> 8 | (data & 0xff) << 8;
	else
		i2c_cfg->reg_sen_m2s_rw_d = data & 0xff;
}

static inline u16 i2c_get_data(volatile isp7_i2c_cfg_t *i2c_cfg, ISP_I2C_FMT fmt)
{
	u16 data = i2c_cfg->reg_sen_rd;

	if (fmt == I2C_FMT_A8D16 || fmt == I2C_FMT_A16D16)
		return data >> 8 | data << 8;
	return data & 0xff;
}

int mstar_i2c_tx(i2c_handle_t *handle, app_i2c_cfg cfg, short reg, short data)
{
	i2c_private_data *pdata = handle->pdata;
	volatile isp7_i2c_cfg_t *i2c_cfg = pdata->i2c_cfg;

	pthread_mutex_lock(&pdata->i2c_mutex);
	i2c_setup(handle, &cfg);
	i2c_put_data(i2c_cfg, cfg.fmt, data);
	i2c_start(i2c_cfg, cfg.fmt, cfg.address, reg);
	mstar_i2c_ready(handle, pdata->timeout);
	pthread_mutex_unlock(&pdata->i2c_mutex);
	return 0;
}

int mstar_i2c_rx(i2c_handle_t *handle, app_i2c_cfg cfg, short reg, volatile short *data)
{
	i2c_private_data *pdata = handle->pdata;
	volatile isp7_i2c_cfg_t *i2c_cfg = pdata->i2c_cfg;

	pthread_mutex_lock(&pdata->i2c_mutex);
	i2c_setup(handle, &cfg);
	i2c_start(i2c_cfg, cfg.fmt, cfg.address | 1, reg);
	if (mstar_i2c_ready(handle, pdata->timeout)) {
		*data = -1;
		ISP_ERR("[%s]I2C read timeout!\n", __FUNCTION__);
		pdata->i2c_reset(handle);
		pdata->i2c_enable(handle, 0);
		pthread_mutex_unlock(&pdata->i2c_mutex);
		return -1;
	}
	*data = i2c_get_data(pdata->i2c_cfg, cfg.fmt);
	pthread_mutex_unlock(&pdata->i2c_mutex);
	return 0;
}

int mstar_i2c_array_tx(i2c_handle_t *handle, app_i2c_cfg cfg, I2C_ARRAY *pdata, int len)
{
	i2c_private_data *private_data = handle->pdata;
	volatile isp7_i2c_cfg_t *i2c_cfg = private_data->i2c_cfg;
	unsigned short i;

	pthread_mutex_lock(&private_data->i2c_mutex);
	i2c_setup(handle, &cfg);
	for (i = 0; i < len; i++) {
		i2c_put_data(i2c_cfg, cfg.fmt, pdata[i].data);
		i2c_start(i2c_cfg, cfg.fmt, cfg.address, pdata[i].reg);
		if (mstar_i2c_ready(handle, private_data->timeout))
			ISP_ERR("I2C ready time out!\n");
	}
	pthread_mutex_unlock(&private_data->i2c_mutex);
	return 0;
}

int mstar_i2c_array_tx2(i2c_handle_t *handle, app_i2c_cfg cfg, I2C_ARRAY *pdata)
{
	i2c_private_data *private_data = handle->pdata;
	volatile isp7_i2c_cfg_t *i2c_cfg = private_data->i2c_cfg;
	unsigned short i;

	pthread_mutex_lock(&private_data->i2c_mutex);
	for (i = 0; pdata[i].reg != I2C_END && pdata[i].data != I2C_END; i++) {
		i2c_put_data(i2c_cfg, cfg.fmt, pdata[i].data);
		i2c_start(i2c_cfg, cfg.fmt, cfg.address, pdata[i].reg);
		if (mstar_i2c_ready(handle, private_data->timeout))
			ISP_ERR("I2C ready time out!\n");
	}
	pthread_mutex_unlock(&private_data->i2c_mutex);
	return 0;
}

int mstar_i2c_array_rx(i2c_handle_t *handle, app_i2c_cfg cfg, I2C_ARRAY *pdata, int len)
{
	i2c_private_data *private_data = handle->pdata;
	volatile isp7_i2c_cfg_t *i2c_cfg = private_data->i2c_cfg;
	int i;

	pthread_mutex_lock(&private_data->i2c_mutex);
	for (i = 0; i < len; i++) {
		i2c_cfg->reg_sen_m2s_rw_d = 0;
		i2c_start(i2c_cfg, cfg.fmt, cfg.address | 1, pdata[i].reg);
		if (mstar_i2c_ready(handle, private_data->timeout)) {
			ISP_ERR("[%s] I2C read timeout!\n", __FUNCTION__);
			private_data->i2c_reset(handle);
			private_data->i2c_enable(handle, 0);
			pthread_mutex_unlock(&private_data->i2c_mutex);
			return -1;
		}
		pdata[i].data = i2c_get_data(i2c_cfg, cfg.fmt);
	}
	pthread_mutex_unlock(&private_data->i2c_mutex);
	return 0;
}

int mstar_i2c_array_rx2(i2c_handle_t *handle, app_i2c_cfg cfg, I2C_ARRAY *pdata)
{
	i2c_private_data *private_data = handle->pdata;
	volatile isp7_i2c_cfg_t *i2c_cfg = private_data->i2c_cfg;
	int i;

	pthread_mutex_lock(&private_data->i2c_mutex);
	for (i = 0; pdata[i].reg != I2C_END && pdata[i].data != I2C_END; i++) {
		i2c_start(i2c_cfg, cfg.fmt, cfg.address | 1, pdata[i].reg);
		if (mstar_i2c_ready(handle, private_data->timeout)) {
			ISP_ERR("[%s] I2C read timeout!\n", __FUNCTION__);
			private_data->i2c_reset(handle);
			private_data->i2c_enable(handle, 0);
			pthread_mutex_unlock(&private_data->i2c_mutex);
			return -1;
		}
		pdata[i].data = i2c_get_data(i2c_cfg, cfg.fmt);
	}
	pthread_mutex_unlock(&private_data->i2c_mutex);
	return 0;
}

int mstar_i2c_array_rw(i2c_handle_t *handle, app_i2c_cfg cfg, I2C_CPX_ARRAY *pdata, int len)
{
	i2c_private_data *private_data = handle->pdata;
	volatile isp7_i2c_cfg_t *i2c_cfg = private_data->i2c_cfg;
	int i;

	pthread_mutex_lock(&private_data->i2c_mutex);
	for (i = 0; i < len; i++) {
		if (pdata[i].rw == I2C_RW_R) {
			i2c_start(i2c_cfg, cfg.fmt, cfg.address | 1, pdata[i].reg);
			if (mstar_i2c_ready(handle, private_data->timeout)) {
				pdata[i].data = 0xffff;
				ISP_ERR("[%s]I2C read timeout!\n", __FUNCTION__);
				private_data->i2c_reset(handle);
				private_data->i2c_enable(handle, 0);
				pthread_mutex_unlock(&private_data->i2c_mutex);
				return -1;
			}
			pdata[i].data = i2c_get_data(i2c_cfg, cfg.fmt);
		} else {
			i2c_put_data(i2c_cfg, cfg.fmt, pdata[i].data);
			i2c_start(i2c_cfg, cfg.fmt, cfg.address, pdata[i].reg);
			if (mstar_i2c_ready(handle, private_data->timeout))
				ISP_ERR("I2C ready time out!\n");
		}
	}
	pthread_mutex_unlock(&private_data->i2c_mutex);
	return 0;
}

int mstar_i2c_array_rw2(i2c_handle_t *handle, app_i2c_cfg cfg, I2C_CPX_ARRAY *pdata)
{
	i2c_private_data *private_data = handle->pdata;
	volatile isp7_i2c_cfg_t *i2c_cfg = private_data->i2c_cfg;
	int i;

	for (i = 0; pdata[i].reg != I2C_END && pdata[i].data != I2C_END; i++) {
		if (pdata[i].rw == I2C_RW_R) {
			i2c_start(i2c_cfg, cfg.fmt, cfg.address | 1, pdata[i].reg);
			if (mstar_i2c_ready(handle, private_data->timeout)) {
				pdata[i].data = 0xffff;
				ISP_ERR("[%s]I2C read timeout!\n", __FUNCTION__);
				private_data->i2c_reset(handle);
				private_data->i2c_enable(handle, 0);
				pthread_mutex_unlock(&private_data->i2c_mutex);
				return -1;
			}
			pdata[i].data = i2c_get_data(i2c_cfg, cfg.fmt);
		} else {
			i2c_put_data(i2c_cfg, cfg.fmt, pdata[i].data);
			i2c_start(i2c_cfg, cfg.fmt, cfg.address, pdata[i].reg);
			if (mstar_i2c_ready(handle, private_data->timeout))
				ISP_ERR("I2C ready time out!\n");
		}
	}
	pthread_mutex_unlock(&private_data->i2c_mutex);
	return 0;
}

int mstar_i2c_get_status(i2c_handle_t *handle, short *status)
{
	i2c_private_data *pdata = handle->pdata;

	*status = pdata->i2c_cfg->reg_m2s_status;
	return 0;
}

int mstar_i2c_reset(i2c_handle_t *handle)
{
	i2c_private_data *pdata = handle->pdata;

	pdata->i2c_enable(handle, 1);
	pdata->i2c_cfg->reg_i2c_rstz = 0;
	_udelay(1);
	pdata->i2c_cfg->reg_i2c_rstz = 1;
	pdata->i2c_enable(handle, 0);
	return 0;
}

int mstar_i2c_enable(i2c_handle_t *handle, bool enable)
{
	i2c_private_data *pdata = handle->pdata;

	pdata->i2c_cfg->reg_i2c_en = enable;
	return 0;
}

int mstar_i2c_settimeout(i2c_handle_t *handle, int timeout)
{
	i2c_private_data *pdata = handle->pdata;

	pdata->timeout = timeout;
	return 0;
}

int isp_i2c_release(i2c_handle_t *handle)
{
	i2c_private_data *pdata = handle->pdata;

	pthread_mutex_destroy(&pdata->i2c_mutex);
	pdata->i2c_reset(handle);
	IspSysFree(handle);
	IspSysFree(handle->pdata);
	return 0;
}

int isp_i2c_init(i2c_handle_t **handle, volatile void *mem)
{
	i2c_handle_t *i2c_handle;
	i2c_private_data *pdata;

	if (!handle)
		return -1;
	i2c_handle = IspSysCalloc(1, sizeof(i2c_handle_t));
	pdata = IspSysCalloc(1, sizeof(i2c_private_data));
	if (!i2c_handle) {
		ISP_ERR("[%s] i2c_handle is NULL\n", __FUNCTION__);
		return -1;
	}
	i2c_handle->i2c_open = isp_i2c_open;
	i2c_handle->i2c_close = isp_i2c_close;
	pdata->i2c_setmode = mstar_i2c_setmode;
	pdata->i2c_setfmt = mstar_i2c_setfmt;
	pdata->i2c_setspeed = mstar_i2c_setspeed;
	i2c_handle->i2c_tx = mstar_i2c_tx;
	i2c_handle->i2c_rx = mstar_i2c_rx;
	i2c_handle->i2c_array_tx = mstar_i2c_array_tx;
	i2c_handle->i2c_array_rx = mstar_i2c_array_rx;
	pdata->i2c_get_status = mstar_i2c_get_status;
	pdata->i2c_reset = mstar_i2c_reset;
	pdata->i2c_enable = mstar_i2c_enable;
	i2c_handle->pdata = pdata;

	if (!mem) {
		if (MsIoMapInit() != 0) {
			ISP_ERR("[%s]MsIoMapInit fail\n", __FUNCTION__);
			IspSysFree(i2c_handle);
			IspSysFree(pdata);
			return -1;
		}
		pdata->i2c_cfg = (volatile isp7_i2c_cfg_t *)((char *)MsIoMapGetRiuBase(RIUBASE_ISP_7) + 0x1e0);
	} else {
		pdata->i2c_cfg = mem;
	}
	if ((intptr_t)pdata->i2c_cfg == -1) {
		ISP_ERR("[%s]MsIoMapGetRiuBase fail\n", __FUNCTION__);
		IspSysFree(i2c_handle);
		IspSysFree(pdata);
		return 1;
	}
	pthread_mutex_init(&pdata->i2c_mutex, NULL);
	pdata->i2c_enable(i2c_handle, 1);
	pdata->i2c_cfg->reg_sen_m2s_sw_ctrl = 0;
	pdata->i2c_cfg->reg_sen_m2s_mode = 0;
	pdata->i2c_cfg->reg_sen_m2s_reg_adr_mode = 1;
	pdata->i2c_cfg->reg_sen_m2s_cmd_bl = 1;
	pdata->u4ISPClk = 86400000;
	pdata->timeout = 200;
	pdata->i2c_reset(i2c_handle);
	pdata->i2c_enable(i2c_handle, 0);
	pdata->i2c_setspeed(i2c_handle, pdata->u4ISPClk, 100000);
	*handle = i2c_handle;
	return 0;
}

int isp_i2c_setISPClk(i2c_handle_t *handle, u32 u4Clk)
{
	i2c_private_data *pdata = handle->pdata;

	pdata->u4ISPClk = u4Clk;
	return 0;
}

int isp_i2c_open(i2c_handle_t *handle, app_i2c_cfg *cfg)
{
	i2c_private_data *pdata = handle->pdata;

	pdata->i2c_enable(handle, 0);
	pdata->i2c_reset(handle);
	pdata->i2c_setfmt(handle, cfg->fmt);
	pdata->i2c_setmode(handle, cfg->mode);
	pdata->i2c_setspeed(handle, pdata->u4ISPClk, cfg->speed);
	pdata->i2c_enable(handle, 1);
	return 0;
}

int isp_i2c_close(i2c_handle_t *handle)
{
	i2c_private_data *pdata = handle->pdata;

	return pdata->i2c_enable(handle, 0);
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

int WriteI2C(i2c_handle_t *handle, u32 SlaveAddr, u32 AddrWidth, u32 DataWidth, u32 I2CSpeed, u32 Addr,
	     u32 Data)
{
	app_i2c_cfg cfg;

	IspSysCalloc(1, sizeof(i2c_private_data));
	i2c_fill_cfg(&cfg, SlaveAddr, AddrWidth, DataWidth, I2CSpeed);
	mstar_i2c_setfmt(handle, cfg.fmt);
	return mstar_i2c_tx(handle, cfg, Addr, Data);
}

int ReadI2C(i2c_handle_t *handle, u32 SlaveAddr, u32 AddrWidth, u32 DataWidth, u32 I2CSpeed, u32 Addr,
	    u32 *data)
{
	int ret;
	u16 d;
	app_i2c_cfg cfg;

	IspSysCalloc(1, sizeof(i2c_private_data));
	i2c_fill_cfg(&cfg, SlaveAddr, AddrWidth, DataWidth, I2CSpeed);
	mstar_i2c_setfmt(handle, cfg.fmt);
	ret = mstar_i2c_rx(handle, cfg, Addr, (short *)&d);
	*data = d;
	return ret;
}
