I2M_LIBS += libmi_ipu
I2M_SRC_libmi_ipu := $(CURDIR)/infinity6b0/libmi_ipu/ipu_api.c
I2M_CFLAGS_libmi_ipu := $(call i2m_ver,20200312151932) -DIPU_API_2019 -DCAM_OS_API_2019 -DCAM_OS_API_2020 -DCAM_OS_LINUX_USER -Wno-unused-function -Wno-uninitialized -Wno-unused-value \
	-I$(CURDIR)/infinity6e/libcam_os_wrapper -I$(CURDIR)/infinity6e/libcam_fs_wrapper
