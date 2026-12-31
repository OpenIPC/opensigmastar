I2M_LIBS += libmi_ai
I2M_CFLAGS_libmi_ai := $(call i2m_ver,20200312151927) -DCAM_OS_LINUX_USER -DCAM_OS_API_2020 -Wno-pointer-sign \
	-I$(CURDIR)/infinity6b0/libmi_ai -I$(CURDIR)/infinity6e/libmi_ai -I$(CURDIR)/infinity6e/include -I$(CURDIR)/infinity6b0/include \
	-I$(CURDIR)/infinity6e/libcam_os_wrapper
