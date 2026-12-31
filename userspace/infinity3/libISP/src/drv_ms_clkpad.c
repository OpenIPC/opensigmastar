#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>
#include "camlog.h"
#include "drv_ms_clkpad.h"
#include "infinity3e_reg_isp0.h"
#include "isp_log.h"
#include "isp_sys_api.h"
#include "mdrv_pnl_io_st.h"
#include "msiomap.h"

#define MPNL_DEV "/dev/mpnl"
#define IOCTL_PNL_SET_TIMING_CONFIG 0x3800
#define IOCTL_PNL_VERSION 0x4d530100

/* The vendor's own build stamp; it only appears in the verbose log. */
#define BUILD_INFO "Build Info:Nov 29 2017|15:58:32|src/drv_ms_clkpad.c"

ISP_BOARD_CFG board_config = {
	.data_pin = BOARD_DATAPIN_0TO7,
	.share_rst_pin = FALSE,
	.pm_enable = FALSE,
	.pm_state = CAM_STS_POWER_OFF,
	.libidx = { -1, -1, -1, -1, -1, -1 },
};

volatile csimac_cfg_t *csimac_cfg;
volatile csidphy_cfg_t *csidphy_cfg;

char *pm_state[3] = { "poweroff", "poweron", "powerdown" };

void ISP_DumpRegs(void)
{
}

void ISP_SetTCap(ISP_TCAP tcap, long usec)
{
	unsigned long long time;
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	time = (long long)ts.tv_sec * 1000000 + ts.tv_nsec / 1000;
	board_config.tcap[tcap] = time + usec;
}

unsigned long long ISP_GetTCap(ISP_TCAP tcap)
{
	return board_config.tcap[tcap];
}

void ISP_WaitOpeningTCap(ISP_TCAP tcap)
{
	unsigned long long time;
	struct timespec ts;

	clock_gettime(CLOCK_MONOTONIC, &ts);
	time = (long long)ts.tv_sec * 1000000 + ts.tv_nsec / 1000;
	if (time < board_config.tcap[tcap]) {
		ISP_VERBOSE("[%s] tcap %d need sleep %lu usec, target %lu, cur %lu\n", __FUNCTION__, tcap,
			    (unsigned long)(board_config.tcap[tcap] - time),
			    (unsigned long)board_config.tcap[tcap], (unsigned long)time);
		usleep(board_config.tcap[tcap] - time);
	}
}

BOARD_DATAPIN_CFG ISP_IOCLK_GetDataPinCfg(void)
{
	switch (board_config.data_pin) {
	case BOARD_DATAPIN_0TO9:
		ISP_VERBOSE("[%s] BOARD_DATAPIN_0TO9\n", __FUNCTION__);
		break;
	case BOARD_DATAPIN_2TO9:
		ISP_VERBOSE("[%s] BOARD_DATAPIN_2TO9\n", __FUNCTION__);
		break;
	case BOARD_DATAPIN_0TO7:
		ISP_VERBOSE("[%s] BOARD_DATAPIN_0TO7\n", __FUNCTION__);
		break;
	}
	return board_config.data_pin;
}

void ISP_IOCLK_SetPMEnable(bool enable)
{
	board_config.pm_enable = enable;
}

bool ISP_IOCLK_GetPMEnable(void)
{
	return board_config.pm_enable;
}

void ISP_IOCLK_SetShareRST(bool enable)
{
	board_config.share_rst_pin = enable;
}

bool ISP_IOCLK_GetShareRST(void)
{
	return board_config.share_rst_pin;
}

void ISP_IOCLK_SetLibIdx(int camera_id, int idx)
{
	board_config.libidx[camera_id] = idx;
}

int ISP_IOCLK_GetLibIdx(int camera_id)
{
	return board_config.libidx[camera_id];
}

void ISP_IOCLK_SetPMState(char *state)
{
	if (strncmp(pm_state[0], state, strlen(pm_state[0])) == 0)
		board_config.pm_state = CAM_STS_POWER_OFF;
	else if (strncmp(pm_state[1], state, strlen(pm_state[1])) == 0)
		board_config.pm_state = CAM_STS_POWER_ON;
	else
		board_config.pm_state = CAM_STS_POWER_DOWN;
	ISP_VERBOSE("[%s] state %s, val %d\n", __FUNCTION__, state, board_config.pm_state);
}

CAMSENSOR_STATE ISP_IOCLK_GetPMState(void)
{
	return board_config.pm_state;
}

int ISP_IOCLK_SetSRVol(SR_VOL vol)
{
	ISP_VERBOSE(BUILD_INFO);
	return 0;
}

void ISP_MotorGPIOMapping(int camera_id, int *ch)
{
}

void ISP_MotorGPIOUnMapping(int camera_id, int ch)
{
}

void ISP_MotorPwdn(int ch, ISP_SR_LEVEL level)
{
}

void ISP_SrPwdn(ISP_SR_PWDN ch, ISP_SR_LEVEL level)
{
	infinity3e_reg_isp0 *isp0 = MsIoMapGetRiuBase(RIUBASE_ISP_0);

	switch (ch) {
	case ISP_SR_PWDN_0:
		isp0->reg_sensor1_pwrdn = level;
		break;
	case ISP_SR_PWDN_1:
	case ISP_SR_PWDN_2:
		isp0->reg_sensor2_pwrdn = level;
		break;
	default:
		break;
	}
}

void ISP_SrRst(ISP_SR_RST ch, ISP_SR_LEVEL level)
{
	infinity3e_reg_isp0 *isp0 = MsIoMapGetRiuBase(RIUBASE_ISP_0);

	switch (ch) {
	case ISP_SR_RST_0:
		isp0->reg_sensor1_rst = level;
		break;
	case ISP_SR_RST_1:
	case ISP_SR_RST_2:
		isp0->reg_sensor2_rst = level;
		break;
	default:
		break;
	}
}

void Set_ISP_Pwr(bool b3DEnable)
{
	ISP_VERBOSE(BUILD_INFO);
}

#define CLKGEN(type, offset) ((type *)((char *)MsIoMapGetRiuBase(RIUBASE_CLKGEN) + (offset)))
#define CHIPTOP(type, offset) ((type *)((char *)MsIoMapGetRiuBase(RIUBASE_CHIPTOP) + (offset)))

void Set_ISP_Clk(ISP_CLK clk)
{
	clk_isp *isp = CLKGEN(clk_isp, 0x184);

	switch (clk) {
	case ISP_CLK_123P4M:
		isp->reg_ckg_icp_invert = 0;
		isp->reg_ckg_icp = 4;
		break;
	case ISP_CLK_OFF:
		isp->reg_ckg_icp_en = 1;
		return;
	default:
		isp->reg_ckg_icp_invert = 0;
		isp->reg_ckg_icp = clk;
		break;
	}
	isp->reg_ckg_icp_en = 0;
}

void Set_ISP_Clk_Invert(void)
{
	clk_isp *isp = CLKGEN(clk_isp, 0x184);

	isp->reg_ckg_icp_invert = ~isp->reg_ckg_icp_invert;
}

void Set_SR_MCLK_FROM_SCL(u8 bONOFF, u8 mclk_speed)
{
	static int fd;
	ST_IOCLT_PNL_TIMING_CONFIG stPnlCfg;

	stPnlCfg.VerChk_Version = IOCTL_PNL_VERSION;
	stPnlCfg.VerChk_Size = sizeof(stPnlCfg);
	ISP_LOG("Sensor MCLK from SCL.\n");

	if (!bONOFF) {
		if (fd)
			IspSysClose(fd);
		fd = 0;
		return;
	}

	if (!fd)
		fd = IspSysOpen(MPNL_DEV, 2);
	if (fd == -1)
		ISP_ERR("[%s] DEVICE_NAME_MPNL Open Fail \n", __FUNCTION__);

#define PNL_TIMING(htt, vtt, freq) do { \
		stPnlCfg.u16Vsync_St = 0; \
		stPnlCfg.u16Vsync_End = 3; \
		stPnlCfg.u16Vde_St = 16; \
		stPnlCfg.u16Vde_End = 1095; \
		stPnlCfg.u16Vfde_St = 16; \
		stPnlCfg.u16Vfde_End = 1095; \
		stPnlCfg.u16Vtt = vtt; \
		stPnlCfg.u16Hsync_St = 0; \
		stPnlCfg.u16Hsync_End = 48; \
		stPnlCfg.u16Hde_St = 88; \
		stPnlCfg.u16Hde_End = 2007; \
		stPnlCfg.u16Hfde_St = 88; \
		stPnlCfg.u16Hfde_End = 2007; \
		stPnlCfg.u16Htt = htt; \
		stPnlCfg.u16VFreqx10 = freq; \
	} while (0)

	switch (mclk_speed) {
	case 0x81:
		PNL_TIMING(1000, 1000, 360);
		break;
	case 0x82:
		PNL_TIMING(900, 500, 600);
		break;
	case 0x83:
		PNL_TIMING(1000, 1125, 330);
		break;
	case 0x84:
		PNL_TIMING(1000, 1000, 330);
		break;
	case 0x85:
		PNL_TIMING(1000, 1000, 340);
		break;
	case 0x86:
		PNL_TIMING(1445, 1000, 250);
		break;
	case 0x87:
		PNL_TIMING(720, 500, 600);
		break;
	default:
		break;
	}
	ioctl(fd, IOCTL_PNL_SET_TIMING_CONFIG, &stPnlCfg);
}

void Set_SR_MCLK(u8 bONOFF, u8 mclk_speed)
{
	clk_sensor *sensor;

	if (mclk_speed & 0x80) {
		Set_SR_MCLK_FROM_SCL(bONOFF, mclk_speed);
		return;
	}

	sensor = CLKGEN(clk_sensor, 0x188);
	switch (mclk_speed) {
	case 0:
		sensor->reg_ckg_sr_mclk_select_clock_source = 3;
		break;
	case 1:
		sensor->reg_ckg_sr_mclk_select_clock_source = 2;
		break;
	case 2:
		sensor->reg_ckg_sr_mclk_select_clock_source = 1;
		break;
	case 3:
		sensor->reg_ckg_sr_mclk_select_clock_source = 0;
		break;
	case 4:
		sensor->reg_ckg_sr_mclk_select_clock_source = 4;
		break;
	case 6:
		sensor->reg_ckg_sr_mclk_select_clock_source = 5;
		break;
	case 7:
		sensor->reg_ckg_sr_mclk_select_clock_source = 7;
		break;
	default:
		break;
	}
	if (bONOFF)
		sensor->reg_ckg_sr_mclk_disable_clock = 0;
	else
		sensor->reg_ckg_sr_mclk_disable_clock = 1;
}

void Set_SR_PCLK(u8 pclk_source)
{
	clk_sensor *sensor = CLKGEN(clk_sensor, 0x188);

	switch (pclk_source) {
	case 1:
		sensor->reg_ckg_sr_select_clock_source = 0;
		break;
	case 2:
		sensor->reg_ckg_sr_select_clock_source = 1;
		break;
	case 3:
		sensor->reg_ckg_sr_select_clock_source = 2;
		break;
	case 4:
		sensor->reg_ckg_sr_select_clock_source = 3;
		break;
	default:
		break;
	}
	if (pclk_source)
		sensor->reg_ckg_sr_disable_clock = 0;
	else
		sensor->reg_ckg_sr_disable_clock = 1;
}

int ISP_IOCLK_SetI2C(ISP_I2C i2c)
{
	chiptop_sensor_mode *sensor_mode = CHIPTOP(chiptop_sensor_mode, 0x18);
	u32 *i2c0_mode = CHIPTOP(u32, 0x24);

	ISP_DBG("## ISP_I2C: %#x \n", i2c);
	switch (i2c) {
	case ISP_I2C_OFF:
	case ISP_I2C_EXTERNAL_0:
	case ISP_I2C_EXTERNAL_1:
		sensor_mode->reg_sr_mode = 0;
		sensor_mode->reg_sr_i2c_mode = 0;
		break;
	case ISP_I2C_0:
		sensor_mode->reg_sr_mode = 1;
		sensor_mode->reg_sr_i2c_mode = 1;
		*i2c0_mode &= 0xfffc;
		break;
	case ISP_I2C_1:
		sensor_mode->reg_sr_mode = 1;
		sensor_mode->reg_sr_i2c_mode = 2;
		*i2c0_mode &= 0xffcf;
		break;
	default:
		return -1;
	}
	return 0;
}

void Select_SR_I2CPad(u8 i2c_sel)
{
	ISP_IOCLK_SetI2C(i2c_sel);
}

void Select_SR_IOPad(SR_PAD_CFG cfg)
{
	chiptop_sensor_mode *sensor_mode = CHIPTOP(chiptop_sensor_mode, 0x18);

	sensor_mode->reg_sr_mode = cfg;
}

void Set_csi_lane(u16 lane)
{
	volatile csimac_cfg_t *MAC_address = MsIoMapGetRiuBase(RIUBASE_CSI_MAC);

	if (lane == 1)
		MAC_address->reg_csimac_00 = 0x246;
	else if (lane == 2)
		MAC_address->reg_csimac_00 = 0x1e4e;
}

void Set_csi_vc0_hs_mode(u16 vc0_hs_mode)
{
	volatile csimac_cfg_t *MAC_address = MsIoMapGetRiuBase(RIUBASE_CSI_MAC);

	MAC_address->reg_csimac_01 = (MAC_address->reg_csimac_01 & 3) & vc0_hs_mode;
}

void Set_csi_long_packet(u64 ctl_cfg)
{
	volatile csimac_cfg_t *MAC_address = MsIoMapGetRiuBase(RIUBASE_CSI_MAC);

	MAC_address->reg_csimac_1D = ctl_cfg & 0xffff;
	MAC_address->reg_csimac_1E = (ctl_cfg >> 16) & 0xffff;
	MAC_address->reg_csimac_1F = (ctl_cfg >> 32) & 0xffff;
}

void Set_csi_clk_data_skip(u8 rx_clk_skip_ns, u8 rx_data_skip_ns)
{
	volatile csidphy_cfg_t *DPHY_address = MsIoMapGetRiuBase(RIUBASE_DPHY_CSI_ANA);

	DPHY_address->reg_csidphy_16 = rx_clk_skip_ns | (rx_data_skip_ns << 7);
}

void Set_csi_ckg_ns(u8 ckg_ns)
{
	volatile csimac_cfg_t *MAC_address = MsIoMapGetRiuBase(RIUBASE_CSI_MAC);

	MAC_address->reg_csimac_19 = ckg_ns;
}

void Set_csi_if(bool enable, CSI_CLK clk)
{
	volatile csimac_cfg_t *MAC_address;
	volatile csidphy_cfg_t *DPHY_address;
	volatile csidphy_cfg_t *DIG_address;
	volatile clk_mac *CLKGEN_address;
	volatile clk_sensor *CLKGEN_Sensor_address;
	volatile chiptop_sensor_pad_control *CHIPTOP_address;
	int _clk = property_get_int("isp.dbg.csimac.clk", 0);

	switch (_clk) {
	case 108:
		clk = CSI_CLK_108M;
		break;
	case 144:
		clk = CSI_CLK_144M;
		break;
	case 86:
		clk = CSI_CLK_86M;
		break;
	}
	if (_clk)
		ISP_LOG("CSI MAC Clock %d MHz\n", _clk);

	if (enable == TRUE) {
		MAC_address = MsIoMapGetRiuBase(RIUBASE_CSI_MAC);
		DPHY_address = MsIoMapGetRiuBase(RIUBASE_DPHY_CSI_ANA);
		DIG_address = MsIoMapGetRiuBase(RIUBASE_DPHY_CSI_DIG);
		CLKGEN_address = CLKGEN(clk_mac, 0x1ac);
		CLKGEN_Sensor_address = CLKGEN(clk_sensor, 0x188);
		CHIPTOP_address = CHIPTOP(chiptop_sensor_pad_control, 0x90);
		ISP_DBG("Set_csi_if\r\n");

		MAC_address->reg_csimac_20 |= 3;
		MAC_address->reg_csimac_20 &= ~3;
		DPHY_address->reg_csidphy_17 = 0;
		DPHY_address->reg_csidphy_18 = 0;
		DPHY_address->reg_csidphy_00 = 0x41;
		DPHY_address->reg_csidphy_01 = 0x1000;
		DPHY_address->reg_csidphy_03 = 1;
		MAC_address->reg_csimac_19 = 0;
		MAC_address->reg_csimac_02 = 0x1000;
		MAC_address->reg_csimac_00 = 0x246;
		MAC_address->reg_csimac_21 = (MAC_address->reg_csimac_21 & ~0xff) | 0x1c;
		MAC_address->reg_csimac_01 = 3;
		DIG_address->reg_csidphy_46 = 0x1000;
		DPHY_address->reg_csidphy_0C = 0xf;
		DPHY_address->reg_csidphy_19 = 0x84;
		DPHY_address->reg_csidphy_06 = 0x1000;
		DPHY_address->reg_csidphy_0A = 0x2000;
		DPHY_address->reg_csidphy_0E = 0;
		DIG_address->reg_csidphy_40 = 0x521;
		CLKGEN_address->reg_ckg_csi_mac = 0xc;

		switch (clk) {
		case CSI_CLK_108M:
			MAC_address->reg_csimac_18 = 0x1004;
			CLKGEN_address->reg_ckg_csi_mac = 4;
			break;
		case CSI_CLK_86M:
			MAC_address->reg_csimac_18 = 0x1000;
			CLKGEN_address->reg_ckg_csi_mac = 0x14;
			break;
		case CSI_CLK_172M:
			MAC_address->reg_csimac_18 = 0x1000;
			CLKGEN_address->reg_ckg_csi_mac = 0xc;
			break;
		case CSI_CLK_216M:
			MAC_address->reg_csimac_18 = 0x1000;
			CLKGEN_address->reg_ckg_csi_mac = 4;
			break;
		case CSI_CLK_288M:
			MAC_address->reg_csimac_18 = 0x1000;
			CLKGEN_address->reg_ckg_csi_mac = 8;
			break;
		case CSI_CLK_144M:
		default:
			MAC_address->reg_csimac_18 = 0x1004;
			CLKGEN_address->reg_ckg_csi_mac = 8;
			break;
		}

		CLKGEN_address->reg_ckg_mac_lptx = 4;
		CLKGEN_address->reg_ckg_ns = 4;
		DPHY_address->reg_csidphy_09 &= ~0xff00;
		CHIPTOP_address->reg_sr_ie |= 0x3f;
		CHIPTOP_address->reg_sr_pe |= 0x3f;
		CHIPTOP_address->reg_sr_ps |= 0x3f;
		DPHY_address->reg_csidphy_16 = 0x1313;
		DPHY_address->reg_csidphy_1D = 0;
		CLKGEN_Sensor_address->reg_ckg_sr_select_clock_source = 1;
		MAC_address->reg_csimac_20 |= 2;
	} else {
		MAC_address = MsIoMapGetRiuBase(RIUBASE_CSI_MAC);
		DPHY_address = MsIoMapGetRiuBase(RIUBASE_DPHY_CSI_ANA);
		DIG_address = MsIoMapGetRiuBase(RIUBASE_DPHY_CSI_DIG);
		CLKGEN_address = CLKGEN(clk_mac, 0x1ac);
		CLKGEN_Sensor_address = CLKGEN(clk_sensor, 0x188);
		CHIPTOP_address = CHIPTOP(chiptop_sensor_pad_control, 0x90);
		ISP_DBG("Set parallel interface\r\n");

		DPHY_address->reg_csidphy_18 = 0x111;
		DPHY_address->reg_csidphy_00 = 0x43;
		DPHY_address->reg_csidphy_1D = 0;
		DPHY_address->reg_csidphy_01 = 0x1003;
		DPHY_address->reg_csidphy_03 = 0xf00;
		MAC_address->reg_csimac_18 = 0x1001;
		MAC_address->reg_csimac_19 = 8;
		MAC_address->reg_csimac_02 = 3;
		MAC_address->reg_csimac_00 = 0x224c;
		MAC_address->reg_csimac_21 = (MAC_address->reg_csimac_21 & ~0xff) | 0xc;
		MAC_address->reg_csimac_01 = 3;
		DIG_address->reg_csidphy_46 = 0;
		DPHY_address->reg_csidphy_0C = 0xf;
		DPHY_address->reg_csidphy_19 = 0x111;
		DPHY_address->reg_csidphy_06 = 0x1004;
		DPHY_address->reg_csidphy_0A = 0;
		DPHY_address->reg_csidphy_0E = 0x2008;
		DIG_address->reg_csidphy_40 = 0x521;
		CLKGEN_address->reg_ckg_csi_mac = 0;
		CLKGEN_address->reg_ckg_mac_lptx = 0;
		CLKGEN_address->reg_ckg_ns = 0;
		DPHY_address->reg_csidphy_09 &= ~0xff00;
		CHIPTOP_address->reg_sr_ie |= 0x3f;
		CHIPTOP_address->reg_sr_pe |= 0x3f;
		CHIPTOP_address->reg_sr_ps |= 0x3f;
		DPHY_address->reg_csidphy_16 = 0x2014;
		CLKGEN_Sensor_address->reg_ckg_sr_select_clock_source = 0;
		MAC_address->reg_csimac_20 |= 1;
	}
}

void Set_csi_sot_clk_data_skip(u8 rx_clk_skip_ns, u8 rx_data_skip_ns)
{
	volatile csimac_cfg_t *MAC_address = MsIoMapGetRiuBase(RIUBASE_CSI_MAC);
	volatile csidphy_cfg_t *DPHY_address = MsIoMapGetRiuBase(RIUBASE_DPHY_CSI_ANA);

	MAC_address->reg_csimac_19 = 0;
	DPHY_address->reg_csidphy_1D = 0;
	DPHY_address->reg_csidphy_16 = rx_clk_skip_ns | (rx_data_skip_ns << 8);
}
