#include <fcntl.h>
#include <pthread.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include "isp_log.h"
#include "isp_sys_api.h"
#include "msiomap.h"

#define MSYS_VERSION 0x4d530100
#define MSYS_REQUEST_DMEM _IO('S', 0x10)
#define MSYS_RELEASE_DMEM _IO('S', 0x11)
#define MSYS_FLUSH_CACHE _IO('S', 0x12)
#define MSYS_GET_RIU_MAP _IO('S', 0x15)

#define MEM_DEV "/dev/mem"
#define MSYS_DEV "/dev/msys"

static const bank_offset_t bank_offset_map[] = {
	{ RIUBASE_ISP_0, 0x1302 * 0x200 },
	{ RIUBASE_ISP_1, 0x1303 * 0x200 },
	{ RIUBASE_ISP_2, 0x1304 * 0x200 },
	{ RIUBASE_ISP_3, 0x1305 * 0x200 },
	{ RIUBASE_ISP_4, 0x1306 * 0x200 },
	{ RIUBASE_ISP_5, 0x1307 * 0x200 },
	{ RIUBASE_ISP_6, 0x1308 * 0x200 },
	{ RIUBASE_ISP_7, 0x1309 * 0x200 },
	{ RIUBASE_ISP_8, 0x130a * 0x200 },
	{ RIUBASE_ISP_9, 0x130b * 0x200 },
	{ RIUBASE_CHIPTOP, 0x101e * 0x200 },
	{ RIUBASE_CLKGEN, 0x1038 * 0x200 },
	{ RIUBASE_PADTOP, 0x103c * 0x200 },
	{ RIUBASE_CSI_MAC, 0x1204 * 0x200 },
	{ RIUBASE_DPHY_CSI_ANA, 0x1202 * 0x200 },
	{ RIUBASE_DPHY_CSI_DIG, 0x1203 * 0x200 },
	{ RIUBASE_DPHY_EFUSE, 0x20 * 0x200 },
};

unsigned int phyAddr;
static unsigned int ref;
static pthread_mutex_t init_lock = PTHREAD_MUTEX_INITIALIZER;
static MSYS_MMIO_INFO minfo;

int MsIoMapInit(void)
{
	int mem_fd, msys_fd;

	minfo.VerChk_Version = MSYS_VERSION;
	minfo.VerChk_Size = sizeof(minfo);
	pthread_mutex_lock(&init_lock);
	ref++;
	pthread_mutex_unlock(&init_lock);
	if (phyAddr != 0 && phyAddr != (unsigned int)MAP_FAILED) {
		pthread_mutex_unlock(&init_lock);
		return 0;
	}
	pthread_mutex_unlock(&init_lock);

	mem_fd = IspSysOpen(MEM_DEV, O_RDWR | O_SYNC);
	if (mem_fd < 0) {
		ISP_ERR("open %s device error\n", MEM_DEV);
		return 1;
	}
	msys_fd = IspSysOpen(MSYS_DEV, O_RDWR | O_SYNC);
	if (ioctl(msys_fd, MSYS_GET_RIU_MAP, &minfo)) {
		ISP_ERR("MIOMAP_IOC_GET_RIU_MAP failed!!\n");
		IspSysClose(msys_fd);
		IspSysClose(mem_fd);
		return 1;
	}
	phyAddr = (unsigned int)IspSysMmap(0, minfo.size, PROT_READ | PROT_WRITE, MAP_SHARED, mem_fd, minfo.addr);
	if (phyAddr == (unsigned int)MAP_FAILED) {
		ISP_ERR("mmap failed!!\n");
		IspSysClose(mem_fd);
		IspSysClose(msys_fd);
		return 1;
	}
	IspSysClose(msys_fd);
	IspSysClose(mem_fd);
	return 0;
}

int MsIoMapExit(void)
{
	int ret = 1;

	pthread_mutex_lock(&init_lock);
	if (ref == 0 || phyAddr == 0 || phyAddr == (unsigned int)MAP_FAILED) {
		pthread_mutex_unlock(&init_lock);
		return ret;
	}
	if (--ref != 0) {
		pthread_mutex_unlock(&init_lock);
		return -1;
	}
	ret = IspSysMunmap((void *)phyAddr, minfo.size);
	phyAddr = 0;
	pthread_mutex_unlock(&init_lock);
	return ret;
}

void *MsIoMapGetRiuBase(mem_bank_index mem_bank)
{
	if (phyAddr == 0 || phyAddr == (unsigned int)MAP_FAILED)
		return (void *)-1;
	if (bank_offset_map[mem_bank].bank != mem_bank) {
		ISP_ERR("MsIoMapGetRiuBase Error: (in) %d, (mapped) %d\n", mem_bank, bank_offset_map[mem_bank].bank);
		return (void *)-1;
	}
	return (void *)(phyAddr + bank_offset_map[mem_bank].bank_offset);
}

unsigned int MsInitPhyVirBuffer(DMA_MEM_INFO *pInfo)
{
	MSYS_DMEM_INFO *pMeminfo = &pInfo->meminfo;
	unsigned int vir_base;
	int fd_msys, fd_mem;

	pMeminfo->VerChk_Version = MSYS_VERSION;
	pMeminfo->VerChk_Size = sizeof(*pMeminfo);
	fd_msys = IspSysOpen(MSYS_DEV, O_RDWR);
	if (fd_msys < 0) {
		ISP_ERR("%s[%d] Open %s Failed\n", __FUNCTION__, 182, MSYS_DEV);
		return -1;
	}
	fd_mem = IspSysOpen(MEM_DEV, O_RDWR | O_SYNC);
	if (fd_mem < 0) {
		ISP_ERR("%s[%d] Open %s Failed\n", __FUNCTION__, 190, MEM_DEV);
		IspSysClose(fd_msys);
		return -1;
	}
	if (ioctl(fd_msys, MSYS_REQUEST_DMEM, pMeminfo) < 0) {
		IspSysClose(fd_msys);
		IspSysClose(fd_mem);
		return -1;
	}
	vir_base = (unsigned int)IspSysMmap(0, pMeminfo->length, PROT_READ | PROT_WRITE, MAP_SHARED, fd_mem, pMeminfo->phys);
	if (vir_base == (unsigned int)MAP_FAILED) {
		ISP_ERR("%s[%d] vir_base Failed\n", __FUNCTION__, 211);
		IspSysClose(fd_msys);
		IspSysClose(fd_mem);
		return -1;
	}
	IspSysClose(fd_msys);
	IspSysClose(fd_mem);
	pInfo->pPhyAddr = pMeminfo->phys;
	pInfo->pVirAddr = vir_base;
	return 0;
}

unsigned int MsFreePhyVirBuffer(DMA_MEM_INFO *pInfo)
{
	MSYS_DMEM_INFO *pMeminfo = &pInfo->meminfo;
	int fd_msys;

	pMeminfo->VerChk_Version = MSYS_VERSION;
	pMeminfo->VerChk_Size = sizeof(*pMeminfo);
	fd_msys = IspSysOpen(MSYS_DEV, O_RDWR);
	if (fd_msys < 0) {
		ISP_ERR("%s[%d] Open %s Failed\n", __FUNCTION__, 234, MSYS_DEV);
		return -1;
	}
	IspSysMunmap((void *)pInfo->pVirAddr, pMeminfo->length);
	if (ioctl(fd_msys, MSYS_RELEASE_DMEM, pMeminfo)) {
		ISP_ERR("free failed!!\n");
		IspSysClose(fd_msys);
		return -1;
	}
	IspSysClose(fd_msys);
	return 0;
}

unsigned int get_PIU_tick_count(void)
{
	return *(volatile unsigned short *)(phyAddr + 0x6050) + (*(volatile unsigned short *)(phyAddr + 0x6054) << 16);
}

int MsIoFlushCache(void)
{
	MSYS_DUMMY_INFO param;
	int msys_fd = IspSysOpen(MSYS_DEV, O_RDWR | O_SYNC);

	if (msys_fd < 0)
		return -1;
	param.VerChk_Version = MSYS_VERSION;
	param.VerChk_Size = sizeof(param);
	if (ioctl(msys_fd, MSYS_FLUSH_CACHE, &param))
		ISP_ERR("IOCTL_MSYS_FLUSH_CACHE failed!!\n");
	IspSysClose(msys_fd);
	return 1;
}
