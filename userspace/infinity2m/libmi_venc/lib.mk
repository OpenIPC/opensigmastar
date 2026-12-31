I2M_LIBS += libmi_venc
I2M_CFLAGS_libmi_venc := $(call i2m_ver,20200312152015)
I2M_CFLAGS_libmi_venc += -DCAM_OS_API_2020 -DCAM_OS_LINUX_USER -I$(CURDIR)/infinity6e/libcam_os_wrapper
